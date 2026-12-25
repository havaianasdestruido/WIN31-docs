;---------------------------------------------------------------------------;
;  MS-Windows Driver         Copyright (c) 1988,1992 Texas Instruments, Inc ;
;---------------------------------------------------------------------------;
;  FILE: PALETTE.ASM                                                        ;
;                                                                           ;
; This module contains functions associated with the palette manager.       ;
; The following routines are defined here:                                  ;
;                                                                           ;
; SetPaletteTranslate - Sets the translate table                            ;
; GetPaletteTranslate - Gets the current translate table                    ;
; TranslateBrush      - Tranlates indices in a brush                        ;
; TranslateTextColor  - Translates color in DRAWMODE                        ;
; TranslatePen        - Translates indices in a pen                         ;
; UpdateColor         - Translate a rect on the screen                      ;
; SetPalette          - set values in palette ramdac                        ;
; GetPalette          - get values from palette ramdac                      ;
;                                                                           ;
; History:                                                                  ;
; 12/18/90 - Modified to set palette from host side - JGL                   ;
; 02/15/91 - J.ORT                                                          ;
; 02/18/91 - Equates for trace characters - JGL                             ;
; 02/19/91 - Intensity only set in tiga palette, not system - J.Ort         ;
; 03/09/91 - Removed new_brush references - JGL                             ;
; 09/10/91 - Fixed UpdateColors to always alloc even count from stack  MAD  ;
; 09/12/91 - Fixed UpdateColors to patch stack correctly               MAD  ;
; 01/14/92 - Fixed SetPalet & removed DIV for each entry               MAD  ;
; 01/17/92 - RLM SetPalette no longer called                           JGL  ;
; 01/20/92 - hook_set_pal support, setpalentry for single entry        JGL  ;
; 01/20/92 - Entry 7 not intensified (needs real fix still)            JGL  ;
; 02/05/92 - 80->C0 palette xlate removed                              JGL  ;
;---------------------------------------------------------------------------;
break_wdeb386   equ     0
.286c
        public  TranslateBrush
        public  TranslateTextColor
        public  TranslatePen
;
incDrawMode = 1                         ; include the drawmode definitions
;
        .xlist
        include TIGA.inc
        include debug.INC
        include cmacros.inc
        include macros.mac
        include gdidefs.inc
        include display.inc
        include externs.inc
        .list
;
sBegin  Data
        externB PaletteTranslationTable
        externB PaletteIndexTable
        externB PaletteModified
        externB TextColorXlated
        externB device_local_brush
        externB device_local_drawmode
        externB device_local_pen
        externB SystemPaletteColors
        globalB HardwarePaletteRead,0
sEnd    Data
;
createSeg _PALETTE,PaletteSeg,word,public,CODE
;
sBegin  PaletteSeg
        assumes cs,PaletteSeg
        assumes ds,nothing
        assumes es,nothing
;
;------------------------------------------------------------------------;
;  SetPaletteTranslate() - Sets up the palette translation table for     ;
;  use by subsequent draw calls.                                         ;
;                                                                        ;
;  Entry: wNumEntries: Number of entries in table                        ;
;         lpTranslate: long ptr to translate table. A null ptr indicates ;
;                      an identity table is to be initialized.           ;  
;   Exit: AX=0:        success                                           ;  
;------------------------------------------------------------------------;
cProc   SetPaletteTranslate,<FAR,PUBLIC,WIN,PASCAL>,<si,di,es>
        assumes ds,Data
        assumes es,nothing
        parmD   lpTranslate     ; long pointer to color translate table
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_setxlate
        int     10h
        pop     ax
endif

if      break_wdeb386
        int     1
endif
        cld
;-----------------------------------------------------------------------;
; get a pointer to the translate table in our own data segment in ES:DI ;
;-----------------------------------------------------------------------;
        mov     di,ds                   ; get our own data segment
        mov     es,di
        assumes es,Data
        mov     di,DataOFFSET PaletteTranslationTable
; ES:DI now points to the translation table to be used by the driver
        mov     cx,NumberOfColors
        lds     si,lpTranslate          ; load the translation table pointer
        assumes ds,nothing
;
; DS:SI = 0 means that the translation table has to be initialised
;
        sub     bx,bx                   ; zero base to palettetranslationtable
        mov     ax,ds
        or      ax,si           
        jz      initialize_translate_table
;
; GDI has passed in a valid translate table, simply copy it into own segment
;
;
sepatr_05:
        lodsw                                   ; move the byte
        stosb
        xchg    ax,bx                           ; place the base index in ax
        mov     es:PaletteIndexTable[bx],al     ; save the reverse index
        xchg    ax,bx
        inc     bx                              ; move to the next entry
        loop    sepatr_05
;
; now set the palette modified flag 
;
        mov     ax,es
        mov     ds,ax                   ; get back own data segment
;
        assumes ds,Data
;
        mov     PaletteModified,0ffh    ; palette has been modified
        jmp     short SetPaletteTranslate_Ret
;
initialize_translate_table:
;
; Currently the registers are:
;       ds:si ==> NULL pointer
;       es:di ==> PaletteTranslationTable
;       ax = zero
;
initialize_table_loop:
        stosb
        mov     es:PaletteIndexTable[bx],al
        inc     bx
        inc     ax                              ; value for the next register
        loop    initialize_table_loop
;
;-------------------------------------------------------------------------;
; after initialization we will reset the ModifiedPalette flag so that the ;
; output routines will not do the 'on-the-fly' brush re-realization       ;
;-------------------------------------------------------------------------;
;
        mov     ax,es
        mov     ds,ax                   ; get back own data segment
        assumes ds,Data
;
        mov     PaletteModified,0       ; reset
;
;  Now, use a dummy call with zero addresses to indicate an identity table.
;  Since the identity still takes up time to execute, this call will disable
;  the translate function.
;
        call    _synchronize    ;Wait for a free buffer.

        xor     ax,ax           ;Get a Zero

        push    ax              ;Push zero for all parameters to turn off
        push    ax              ;  the translate function.
        push    ax              ;
        push    ax              ;

        push    4               ;Length of parameters (not including these),
        push    TSetTranslateTable      ;  and Command ID.

        call    _dm_cmd         ;Execute
        add     sp,12           ;Fix the stack

        jmp     short SetTranslateExit  ;Leave cleanly.

SetPaletteTranslate_Ret:

        mov     cx,NumberOfColors
        shl     cx,1            ;send twice as many, now we have an Inverse.

        mov     di,DataOFFSET PaletteTranslationTable   ;Get ES:DI --> Trans.

        push    es              ;Save original DS, now in ES.

        push    0               ;No bit reverse.
        push    cx              ;Number of bytes to move.

        mov     dx,OffScreenAddr+2      ;Target Data Address
        push    dx                      ;
        mov     dx,OffScreenAddr        ;
        push    dx                      ;

        push    es              ;Source Data Address
        push    di              ;

        call    _synchronize    ;_synchronize
        call    _host2gsp       ;Download

        add     sp,12           ;Fix the stack

        pop     ds              ;Get back original data segment.

        mov     cx,NumberOfColors

        push    0               ;Start at first index
        push    cx              ;Do all indicies

        mov     dx,OffScreenAddr+2      ;Target data address
        push    dx                      ;
        mov     dx,OffScreenAddr        ;
        push    dx                      ;

        push    4               ;Length of parameters (not including these),
        push    TSetTranslateTable      ;  and Command ID.

        call    _dm_cmd         ;Execute
        add     sp,12           ;Fix the stack

SetTranslateExit:

        xor     ax,ax                   ; set the success code
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
        assumes ds,nothing
        assumes es,nothing

cEnd
;
;------------------------------------------------------------------------;
;  GetPaletteTranslate() - Return the drivers palette translation table. ;
;                                                                        ;
;  Entry: lpTranslate: long ptr to destination buffer where translate    ;
;                      table is to be copied.                            ;  
;   Exit: AX=0:        success                                           ;  
;         AX=FFh       if identity table copied in response to nullptr   ;
;------------------------------------------------------------------------;
cProc   GetPaletteTranslate,<FAR,PUBLIC,WIN,PASCAL>,<si,di,es>
        assumes ds,Data
        assumes es,nothing
        parmD   lpTranslate     ; long pointer to translate table 
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_getxlate
        int     10h
        pop     ax
endif
        cld
        les     di,lpTranslate  ; ES:DI points to GDI buffer
        mov     ax,es
        or      ax,di           ; A NULL ptr is invalid
        jz      GetPaletteTranslate_Ret
;
; DS is already our own segment, set SI to point to the translation table
;
        mov     si,DataOFFSET PaletteTranslationTable
;
; now copy the indices
;
        mov     cx,NumberOfColors

        sub     ah,ah
;
gepatr_05:
        lodsb                   ; read bytes
        stosw                   ; write words
        loop    gepatr_05
;
        mov     ax,1            ; will be turned to zero below
;
GetPaletteTranslate_Ret:
        dec     ax              ; set success/failure code
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif

        assumes ds,nothing
cEnd
;
;------------------------------------------------------------------------;
;  TranslateBrush() - Creates a translated copy of the specified brush 	 ;
;                     in the local data segment.                         ;
;                                                                        ;
;  Entry: lpBrush: ptr to brush structure                                ;
;   Exit:   DX:AX: ptr to translated copy of brush                       ;  
;------------------------------------------------------------------------;
cProc   TranslateBrush,<FAR,PUBLIC,WIN,PASCAL>,<es,si,di,bx,cx>
        parmD   lpBrush                 ; pointer to the brush
cBegin
        mov     ax,off_lpBrush
        mov     dx,seg_lpBrush
        or      ax,dx
        jz      translate_brush_exit
;
; es:di points to the brush area where we will put the translated bits
;
        mov     ax,ds
        mov     es,ax                   ; get our own segment in es
        assumes es,Data
        mov     di,DataOFFSET device_local_brush
;
        lds     si,lpBrush              ; DS:SI ==> to realized brush pattern
        assumes ds,nothing

;copy whole brush to our temp

        mov     cx,78/2
        rep     movsw
;
; reset di to beginning of brush
        mov     si,off_lpBrush              ; DS:SI ==> to realized brush pattern
        mov     di,DataOFFSET device_local_brush
        mov     al,byte ptr es:[di]
        cmp     al,1    ; is brush solid or hollow
        ja      pattern_brush           ; no - go do other brush format
        je      point_local_brush       ; if hollow we're done

        cmp     byte ptr es:[di+3],1    ;is brush dithered
        je      xlate_solid             ;no ? xlate solid color
        add     si,4
        add     di,4
        mov     cx,64      ;clr patn size?
        jmp     short xlate_common

xlate_solid:     
        inc     si
        inc     di
        lodsw                           ;get the real or closest match
        mov     bl,al
        cCall   TranslateColor          ;go translate it 
        mov     al,dh                   ;recover new index
        stosb
        stosb                           ;save two copies of it
        jmp     short point_local_brush ;exit

pattern_brush:
        cmp     al,3
        jb      point_local_brush       ;no xlate if mono
        ja      is_color_pattern
        add     si,9                    ;point to hatched brush's colors
        add     di,9
        mov     cx,4                    ;xlate them
        jmp     short xlate_common

is_color_pattern:
        add     si,14
        add     di,14
        mov     cx,64

xlate_common:

        lodsb
        mov     bl,al
        cCall   TranslateColor
        mov     al,dh
        stosb
        loop    xlate_common
;
; set up DX:AX to point to the structure in local memory
;
point_local_brush:
        mov     dx,es
        mov     ax,DataOFFSET device_local_brush
translate_brush_exit:
        assumes ds,nothing
        assumes es,nothing
cEnd
;
;------------------------------------------------------------------------;
;  TranslateTextColor() - Translate text foreground/background colors in ;
;  drawmode and set flag indicating such. The flag will be reset when a  ;
;  set fg or bg call is made next.                                       ;
;                                                                        ;
;  Entry: lpDrawMode: ptr to drawmode structure                          ;
;   Exit: DX:AX:      translated drawmode, TextColorXlated =1            ;  
;------------------------------------------------------------------------;
cProc   TranslateTextColor,<FAR,PUBLIC,WIN,PASCAL>,<es,si,di,bx,cx>
        assumes ds,Data
        parmD   lpDrawMode              ; pointer to the drawmode structure
cBegin
        mov     ax,off_lpDrawMode
        mov     dx,seg_lpDrawMode
        or      ax,dx
        jz      translate_text_color_exit
;
        mov     ax,ds
        mov     es,ax                   ; get our own segment in es
        assumes es,Data
;
        mov     di,DataOFFSET device_local_drawmode
;
        lds     si,lpDrawMode           ; get the drawmode structure
        assumes ds,nothing
;
; first make a complete local copy
;
        push    di
        push    si                      ; save the pointers
        mov     cx, (SIZE DRAWMODE)/2
        rep     movsw
        errnz  <(SIZE DRAWMODE) AND 1>
        pop     si
        pop     di
;
; now translate the colors
;
        xor     bx,bx
        mov     bl,[si].bkColor.pcol_Clr
        cCall   TranslateColor
        mov     es:[di].bkColor.pcol_Clr,dh ; save the translated index
        mov     es:[di].bkColor.pcol_fb,dh  ; twice
;
; now do a similar translation on the foreground color
;
        xor     bx,bx
        mov     bl,[si].TextColor.pcol_Clr
        cCall   TranslateColor
        mov     es:[di].TextColor.pcol_Clr,dh   ; save the translated index
        mov     es:[di].TextColor.pcol_fb,dh    ;twice
; return local structure in DX:AX
        mov     es:TextColorXlated,0ffh
        mov     ax,di
        mov     dx,es
translate_text_color_exit:
        assumes ds,nothing
        assumes es,nothing
cEnd
;
;
;------------------------------------------------------------------------;
;  TranslatePen() - Creates a translated copy of the specified pen 	 ;
;                   in the local data segment.                           ;
;                                                                        ;
;  Entry: lpPen: ptr to pen structure                                    ;
;   Exit: DX:AX: ptr to translated copy of pen                           ;  
;------------------------------------------------------------------------;
cProc   TranslatePen,<FAR,PUBLIC,WIN,PASCAL>,<es,si,di,bx,cx>
        parmD   lpPen                   ; a pointer to a pen color
cBegin
        mov     ax,off_lpPen
        mov     dx,seg_lpPen
        or      ax,dx
        jz      translate_pen_exit
;
        mov     ax,ds
        mov     es,ax                   ; get our own segment in es
        assumes es,Data
;
        mov     di,DataOFFSET device_local_pen
        push    di
;
        lds     si,lpPen                ; point to the pen structure
        assumes ds,nothing
        movsb                           ;copy the style

        mov     bl,[si]                 ; get the byte with the index in it
;
; call a routine which does the translation as done for TextColors
;
        cCall   TranslateColor
        mov     al,dh                   ; the translated index
        stosb
        stosb                           ;and store it twice
;
; finally return a pointer to the local pen structure in DX:AX
;
        mov     dx,es
        pop     ax
translate_pen_exit:
        assumes ds,nothing
        assumes es,nothing
cEnd

;------------------------------------------------------------------------;
;  TranslateColor() -                                                    ;
;                                                                        ;
;                                                                        ;
;  Entry: BL: index                                                      ;
;         ES: own data segment                                           ;
;   Exit: BL: 0                                                          ;  
;         DH: translated index                                           ;  
;         DL: blue                                                       ;  
;         AH: green                                                      ;  
;         AL: red                                                        ;  
;------------------------------------------------------------------------;
cProc   TranslateColor,<NEAR,PUBLIC>
;       assumes es,Data
cBegin
        sub     bh,bh                               ; make it 16 bits for
        mov     bl,es:PaletteTranslationTable[bx]   ; get the translated index
        mov     dh,bl                               ; save new index
;
; we assume that the index is in the LOBYTE and we ignore the high byte
;
        shl     bx,1                                ; index into dword
        shl     bx,1

        mov     ax,word ptr es:[bx][TIGAPalette]      ; get the red+green color
        mov     dl,byte ptr es:[bx][TIGAPalette+2]    ; blue color

; now get the accelarators

        sub     bh,bh
	xor	bl,bl	     				
        assumes es,nothing
cEnd
;

;------------------------------------------------------------------------;
;  UpdateColor() - Translate pixels in the specified screen rectangle    ;
;  based on the passed color table.                                      ;
;------------------------------------------------------------------------;
cProc   UpdateColors,<FAR,PUBLIC,WIN,PASCAL>,<es,si,di>
        parmW   wStartX
        parmW   wStartY
        parmW   wExtX
        parmW   wExtY
        parmD   lpTranslate
cBegin
        assumes ds,Data

if      trace_entries
        push    ax
        mov     ax,0e00h+techar_upcolors
        int     10h
        pop     ax
endif
        mov     cx,NumberOfColors       ;fetch vars before trashing ds
        mov     bx,OffScreenAddr
        mov     dx,OffScreenAddr+2

        cld
        lds     si,lpTranslate
        assumes ds,nothing

        mov     ax,cx
        inc     ax
        and     ax,NOT 1
        sub     sp,ax           ;copy bytes from word table to stack
        mov     di,sp
        push    cx              ;save for call
        push    ss
        pop     es

copy_indices:
        lodsw
        stosb
        loop    copy_indices

        pop     cx
        push    cx              ;save stack adjust
        push    0               ;no bit reverse
        push    cx              ;number of bytes to move
        push    dx              ;Target Address
        push    bx              ;
        push    es              ;Source Address
        sub     di,cx           ;point to byte table on stack
        push    di              ;

        call    _synchronize    ;_synchronize
        call    _host2gsp       ;Download
        add     sp,4            ;Fix stack. Leave some parms for next call
;
        push    wExtY
        push    wExtX
        push    wStartY
        push    wStartX 
        push    6               ;still using pushed dx,bx from host2gsp call
        push    TUpdateColors
        call    _dm_cmd
        add     sp,20
;
        pop     cx              ;Pop stack adjust
        add     cx,1
        and     cx,NOT 1
        add     sp,cx           ;and throw away temp stack table

if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif

cEnd


;------------------------------------------------------------------------;
;  settigadac() - initialize tiga palette to specified values. This      ;
;  function should only be called from SetPalette.                       ;
;                                                                        ;
;  Entry: ax = start entry, cx=cnt, ds:si -> TIGAPalette                 ;
;                                                                        ;
;------------------------------------------------------------------------;
public  settigadac
settigadac      proc    far
        assumes ds,Data
        push    ds
        push    cx
        push    ax
;------------------------------------------------------------------------;
;  Call TIGA core primitive to program the palette                       ;
;------------------------------------------------------------------------;
        cmp     cx,1
        jnz     std_multiple
public  std_single
std_single:
        mov     bx,ax
        push    si
        xor     ah,ah
        mov     al,ds:[si].tpcI
        push    ax                      
        mov     al,ds:[si].tpcB
        push    ax                      
        mov     al,ds:[si].tpcG
        push    ax
        mov     al,ds:[si].tpcR
        push    ax
        push    0
        push    bx
        push    6
        push    TSetPaletteEntry
        call    _hook_set_pal_e
        add     sp,16
        pop     si
        jmp     short std_paletteset
std_multiple:
;  Push pointer to palette 
        push    ds              ;push long ptr to palette
        push    si
        mov     bx,cx
        shiftl  bx,2
        push    bx              ;push size in bytes
        push    1               ;push 'BYTE_PTR' indicator
;   Push index
        push    0               
        push    ax              
        push    4               ;push 'sizeof(long)'
        push    0
;   Push count 
        push    0               
        push    cx              
        push    4
        push    0
;
        push    3               ;push parm count 
        push    SetPaletteCmd
        call    _hook_set_pal
        add     sp,28
std_paletteset:
        pop     ax
        pop     cx
        pop     ds
;------------------------------------------------------------------------;
;  Download palette to 340. It uses these when creating DIBS.            ;
;------------------------------------------------------------------------;
        push    ds
        shiftl  cx,2            ;n bytes to download
        shiftl  ax,2
        add     si,ax
        shiftl  ax,3
        mov     bx,GLogpal+2
        mov     dx,GLogpal
        add     dx,ax
        jno     std_gaddrok
        inc     bx                       
std_gaddrok:
        push    0               ;no bit reverse
        push    cx              ;number of bytes to move
        push    bx              ;push msw target 340 address
        push    dx              ;push lsw target 340 address
        push    ds              ;Source Address
        push    si              ;
        call    _host2gsp       ;Download
        add     sp,12           ;Fix the stack
        pop     ds              ;Get back original data segment.
        ret                             ;
        assumes ds,nothing
settigadac      endp


;------------------------------------------------------------------------;
;  SetPalette() - Set palette entries                                    ;
;------------------------------------------------------------------------;
cProc   SetPalette,<FAR,PUBLIC,WIN,PASCAL>,<si,di,es>
        parmW   wStartIndex             ;starting palette index              
        parmW   wNumEntries             ;# indexes to program    
        parmD   lpPalette               ;ptr to palette data 
;
        assumes ds,Data
        assumes es,nothing
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_setpal
        int     10h
        pop     ax
endif
        mov     bx,ds                   
        mov     es,bx
        assumes es,Data                 ;ES -> Data
        lds     si,lpPalette            ;get pointer to new table
        assumes ds,nothing
        mov     bx,ds                   
        or      bx,si                   ;q: palette pointer valid?
        jnz     sp_pptrok               ;y: continue
        jmp     sp_exit                 ;n: skip it
sp_pptrok:
;------------------------------------------------------------------------;
;  Move palette values to TIGAPalette. Average an intensity value for    ;
;  each entry during this process.                                       ;   
;------------------------------------------------------------------------;
        mov     di,wStartIndex
        shiftl  di,2                    
        add     di,DataOFFSET TIGAPalette
        mov     cx,wNumEntries
loop1:
        push    cx
        xor     bx,bx                       ; clear these registers
        xor     cx,cx
        xor     ah,ah
        mov     al, byte ptr ds:[si]        ; move in RGB values
        mov     cl, byte ptr ds:[si+1]
        mov     bl, byte ptr ds:[si+2]
        add     ax,bx                       ; add them up
        add     ax,cx
        mov     bx,ax
        shr     bx,1
        shr     bx,1
        add     ax,bx
        shr     ax,1
        shr     ax,1                        ; ax = (r+g+b)/3
        movsw                               ; move palette to TIGAPalette
        movsb
        stosb                               ; store intensity
        inc     si
        pop     cx
        loop    loop1
;
        mov     cx,es
        mov     ds,cx
        assumes ds,Data
;------------------------------------------------------------------------;
;  update palette. If any of the first 8 entries are being programmed,   ;
;  we translate 80h gun values to C0h.                                   ;
;------------------------------------------------------------------------;
        mov     si,DataOFFSET TIGAPalette 
        mov     ax,wStartIndex          ;first index
        mov     cx,wNumEntries          ; number of entries to program
        mov     bx,ax
        shl     bx,2
        add     si,bx
        call    settigadac
sp_exit:
        xor     ax,ax                   ; show success
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
        assumes ds,nothing
        assumes es,nothing
cEnd


;------------------------------------------------------------------------;
;  GetPalette() - Get physical colors                                    ;
;------------------------------------------------------------------------;
cProc   GetPalette, <FAR,PUBLIC,WIN,PASCAL>,<si,di>
        parmW   nStartIndex
        parmW   nNumEntries
        parmD   lpPalette
cBegin
        assumes ds, Data
        cmp     seg_lpPalette,0         ;is there really a palette?
        je      EndGetPalette           ;no.  Just don't GP fault
        mov     cx,nStartIndex          ;CX: 1st color index to fetch RGB from
        mov     bx,nNumEntries          ;BX: # of consecutive RGBQuads to get
        les     di,lpPalette            ;ES:DI-->where to put RGB quads
        assumes es, nothing
        cmp     [HardwarePaletteRead],2 ;is it time to get the real colors?
        je      DoNormalGetPaletteRGB   ;indeed it is!
        mov     al, [SystemPaletteColors]
        shr     al, 1                   ;AL: # of reserved system colors/2
        cbw                             ;expand to word in AX
        cmp     bx, ax                  ;is that the # of entries to read?
        jne     DoNormalGetPaletteRGB   ;no.  Keep going
        inc     [HardwarePaletteRead]   ;anticipate GETSYSTEMCOLOR RGBs
        jcxz    DoNormalGetPaletteRGB   ;no modifications necessary for 1st set
        neg     ax
        add     ax, 256                 ;AX=256-(# of system colors/2)
        cmp     cx, ax                  ;get upper 10 system colors
        je      GetUpperSystemColors    ;yes, go do it!
        dec     [HardwarePaletteRead]   ;just a normal read

DoNormalGetPaletteRGB:
        add     bx, cx
        mov     si,cx                   ; point to current color palette
        shiftl  si,2                    ; *4
        add     si,DataOFFSET TIGAPalette
GetPaletteLoop:
        movsw                           ; copy blue and green
        movsb                           ; copy red
        inc     si                      ;skip flag byte
        inc     di                      ;skip over flags
        inc     cx                      ;update loop counter
        cmp     cx, bx
        jb      GetPaletteLoop
EndGetPalette:
cEnd

GetUpperSystemColors:
        mov     si, DataOFFSET Palette
        mov     cx, bx                  ;CX: loop counter
        shl     bx, 1                   ;multiply by 3
        add     bx, cx                  ;BX: offset into palette
        add     si, bx                  ;DS:SI-->1st RGB triple to copy
CopySystemPaletteColorsLoop:
        movsw                           ;copy red and green
        movsb                           ;copy blue
        inc     di                      ;skip over flags
        loop    CopySystemPaletteColorsLoop
        jmp     short EndGetPalette     ;we're done!

GetLowerSystemColors:
        mov     si, DataOFFSET Palette
        mov     cx, bx                  ;CX: loop counter
CopyLowerSystemPaletteColorsLoop:
        movsw                           ;copy red and green
        movsb                           ;copy blue
        inc     di                      ;skip over flags
        loop    CopyLowerSystemPaletteColorsLoop
        jmp     short EndGetPalette     ;we're done!

        assumes ds,nothing
sEnd    PaletteSeg
;

END
