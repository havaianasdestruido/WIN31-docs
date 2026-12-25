;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: SET.ASM                                                         ;
;                                                                        ;
;  This module contains functions associated with cursor. The following  ;
;  routines are defined here:                                            ;
;                                                                        ;
;  SetCursor() - Set the cursor shape and hotspot                        ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  03/12/91 - Saved CursorShape into mem. for sswitch restore.   D. Pike ;
;  04/18/91 - removed cursor save stuff                          JGL     ;
;  12/17/91 - Hotspot sanity check                               MAD     ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0
page            ,132
title           Define the TIGA Hardware Cursor
.286c
;
.xlist
include         debug.INC
include         CMACROS.INC
include         TIGA.INC
include         EXTERNS.INC
.list
;
CURSORSHAPE    STRUC
csHotX          DW      0
csHotY          DW      0
csWidth         DW      0
csHeight        DW      0
csWidthBytes    DW      0
csColor         DW      0
    ; Beginning of an array of bytes that contain the bits for the AND and
    ; XOR masks.  The first csHeight * csWidthBytes bytes contain the bits
    ; for the AND mask and the next csHeight * csWidthBytes bytes contain
    ; the bits for the XOR mask.
csBits          DB  2*(32*(32/8)) DUP (?)       ; 32x32 pixel cursor(2 masks)
CURSORSHAPE     ENDS

sBegin Data

public TigaCursorFlag
;public TigaCursorShape
TigaCursorFlag      dw      0;      0 cursor is off, <> 0 cursor is on
;TigaCursorShape     db  (size CURSORSHAPE)      dup(?)

sEnd Data
;
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
externW         _cstods                         ;in BITBLT.ASM
;
cProc           SetCursor,<FAR,PUBLIC>,<si,di>
;
        parmD   lpCursorShape
;
cBegin
;
;First, turn off the cursor:
;
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_setcur
        int     10h
        pop     ax
endif

if      break_wdeb386
        int     1
endif

        push    0                               ;
        push    EraseCursor                     ;
        cCall   _dm_cmd                         ;call the engine
        add     sp,4                            ;fix the stack

        mov     ax,seg_lpCursorShape
        mov     TigaCursorFlag,ax
        and     ax,ax                           ; Q: NULL segment ?
        jz      SCEnd                           ; Y: we're done
;
SCDrawACursor:
        cld                                     ; better have this!
        mov     dx,ds                           ;make ES --> Data
        mov     es,dx                           ;
        assumes es,Data

        lds     si,lpCursorShape                ;DS:SI points at our cursor

        mov     cx,(size CURSORSHAPE)/2         ; save the cursor in memory
        .errnz  (size CURSORSHAPE AND 01)
        mov     si,off_lpCursorShape            ; restore source offset

        assumes ds,nothing
        lodsw                                   ;get X HotSpot
        mov     bx,ax                           ;into BX
        lodsw                                   ;get the Y HotSpot
        mov     cx,ax                           ;into CX
        lodsw                                   ;get the cursor size in AX
        cmp     bx,32
        jg      cursor_error
        cmp     bx,-32
        jl      cursor_error
        cmp     cx,32
        jg      cursor_error
        cmp     cx,-32
        jl      cursor_error
        push    ax                              ;put cursor size and hot spots
        push    cx                              ;onto stack for later call
        push    bx                              ;to TIGA
        mov     ah,al                           ;get cursor size into AH
        inc     si                              ;point at the width in bytes
        inc     si                              ;
        lodsb                                   ;get the width in bytes in AL
        mul     ah                              ;now AX has the total nbr of
                                                ;bytes in one mask
        shl     ax,1                            ;a cursor has two masks
        inc     si                              ;
        inc     si                              ;
        inc     si                              ;point DS:SI at cursor bits
;
;Now AX has the total number of bytes to send to the board and DS:SI
;points at the AND cursor bitmap:
;
        push    es                              ;save ES --> Data
        push    1                               ;we need to bit reverse
        push    ax                              ;push nbr of bytes to send
        push    word ptr es:OffScreenAddr+2     ;send target address for send
        push    word ptr es:OffScreenAddr       ;
        push    ds                              ;send address of bitmaps
        push    si                              ;
        call    _synchronize                    ;make sure GSP is done with
                                                ;off-screen memory
        cCall   _host2gsp                       ;send the bitmaps
        add     sp,12                           ;fix the stack
;
;The cursor bitmaps are on board.  Now install the cursor in the engine.
;NOTE: Since we pushed the cursor size and hot spots above, we don't have to
;re-push them.  They're already in the correct place on the stack!
;
        pop     ds                              ;restore DS --> Data
        assumes ds,Data
        assumes es,nothing
        push    word ptr OffScreenAddr+2        ;send target address for send
        push    word ptr OffScreenAddr          ;
        push    5                               ;send length of arguments = 5
        push    SetupCursorShape                ;
        cCall   _dm_ret                         ;go do the install
        add     sp,14                           ;fix the stack
        jmp     short SCEnd

;
cursor_error:
        xor     ax,ax
        mov     TigaCursorFlag,ax
SCEnd:
        mov     ax,1                            ;return success code
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
;
cEnd
;
;
sEnd            Code
end
