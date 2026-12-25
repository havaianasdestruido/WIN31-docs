;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: CHARWDTH.ASM                                                    ;
;                                                                        ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  GetCharWidth() - Return width of string as if rendered                ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  03/01/91 - Trace entries disabled (caused problems w/powerpoint)- JGL ;
;  06/14/91 - >64K font support                                      JOrt
;------------------------------------------------------------------------;
break_wdeb386   equ     0
        page    ,132
.286c
        .xlist
        include cmacros.inc
        include gdidefs.inc
        include macros.mac
        include fontseg.inc
        include debug.inc
        .list

sBegin  code
assumes cs,code
page
;--------------------------Exported-Routine-----------------------------;
; GetCharWidth
;
;   Get Widths of a Range of Character
;
;   The widths of characters within the given range are returned to
;   the caller.  Characters outside of the font's range will be given
;   the width of the default character.
;
;
; Entry:
;       None
; Returns:
;       AX = 1 if success
; Error Returns:
;       AX = 0 if error
; Registers Preserved:
;       SI,DI,DS,BP
; Registers Destroyed:
;       AX,BX,CX,DX,ES,FLAGS
; Calls:
;       None
; History:
;       Thu 30-Apr-1987 20:40:21 -by-  Walt Moore [waltm]
;       Created.
;-----------------------------------------------------------------------;


;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;


assumes ds,code
assumes es,nothing



cProc   GetCharWidth,<FAR,PUBLIC,WIN,PASCAL>,<si,di>

        parmD   lp_device
        parmD   lp_buffer
        parmW   first_char
        parmW   last_char
        parmD   lp_phys_font
        parmD   lp_draw_mode
        parmD   lp_font_trans
       
        localB  BigFont
cBegin

;if      trace_entries
;        push    ax
;        mov     ax,0e00h+techar_charwdth  
;        int     10
;        pop     ax
;endif

if      break_wdeb386
        int     1
endif

        xor     cx,cx                   ;0 = error return code
        mov     si,first_char           ;Keep first character in si
        mov     ax,last_char            ;Compute number of widths to return
        sub     ax,si
        jl      cwbridge      ;Negative range, treat as an error
        inc     ax                      ;Inclusive of the last character
        cld
        les     di,lp_buffer            ;Widths will be returned here
        assumes es,nothing

        mov     ds,seg_lp_phys_font     ;Width table is here
        assumes ds,FontSeg
        mov     cx,fsVersion
        cmp     cx,0300h
        jne     oldstuff
        mov     BigFont,1
        jmp     newest
oldstuff:
        mov     BigFont,0
newest:
        mov     cx,fsPixWidth           ;If width field is non-zero, then
        jcxz    get_prop_widths         ;  this is a fixed pitch font
        xchg    ax,cx                   ;CX = # widths, AX = width
        jmp     rep_store_and_exit
cwbridge:
        jmp     exit_get_widths

get_prop_widths:
        xor     bx,bx                   ;Get the width of the default character
        mov     bl,fsDefaultChar
        cmp     BigFont,0
        jz      Not64K
                                  
        push    ax                ;multiply by 6
        shl     bx,1
        mov     ax,bx
        shl     bx,1
        add     bx,ax
        pop     ax
        jmp     Is64k
Not64K:
        shiftl  bx,2                    ;Width table consists of dwords
        sub     bx,30
Is64K:
        mov     cx,wptr fsCharOffset[bx][0]
        xchg    ax,bx                   ;Save buffer size/count in BX


;       Compute the number of characters outside the range of the first
;       character and return the default character's width for them.

first_default_widths:
        xor     ax,ax
        mov     al,fsFirstChar          ;If caller is asking for characters
        sub     si,ax                   ;  before first valid character, then
        jge     proceess_valid_chars    ;  give him that many default widths
        xor     ax,ax                   ;First real char will be index 0
        xchg    ax,si                   ;Get number of default widths to
        neg     ax                      ;  return
        min_ax  bx
        sub     bx,ax                   ;Update room left in buffer
        xchg    ax,cx                   ;AX = default width, CX = count
        rep     stosw
        xchg    ax,cx                   ;CX = default width


;       Compute the number of characters which reside in the font
;       that are to be returned to the caller, and return them.

proceess_valid_chars:
        xor     ax,ax                   ;The number of valid widths is
        mov     al,fsLastChar           ;  whatever remains in the font or
        sub     ax,si                   ;  however much room is left in the
        jl      last_default_widths     ;  buffer
        inc     ax                      ;Inclusive of last character
        min_ax  bx
        sub     bx,ax                   ;Set number of last defaults
        xchg    ax,cx                   ;CX = # to move, AX = default width
        jcxz    done_with_valid_widths
        cmp     BigFont,0
        jz      OldStruct
        push    ax
        shl     si,1
        mov     ax,si
        shl     si,1
        add     si,ax
        pop     ax
        jmp     NewStruct
OldStruct:
        shiftl  si,2
        sub     si,30
NewStruct:
        add     si,offset fsCharOffset

get_widths_loop:
        movsw                           ;Move next width
        cmp     BigFont,0
        jz      OldStruct1
        add     si,4
        jmp     NewStruct1
OldStruct1:
        inc     si
        inc     si
NewStruct1:
        loop    get_widths_loop

done_with_valid_widths:
        xchg    ax,cx

last_default_widths:
        xchg    ax,cx                   ;AX = default width
        mov     cx,bx                   ;Set remaining buffer slots

rep_store_and_exit:
        rep     stosw                   ;Leaves CX = 0
        inc     cx                      ;CX = 1 to show success

exit_get_widths:
        xchg    ax,cx                   ;Return code was in CX

;if      trace_entries
;        push    ax
;        mov     ax,0e00h+techar_exit
;        int     10h
;        pop     ax
;endif

cEnd

sEnd    code
end
