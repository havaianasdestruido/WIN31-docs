;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: UPBRUSH.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with uploading the brush    ;
;  to the 340.  The following routines are defined here:                 ;
;                                                                        ;
;  upload_brush() - upload brush to 340                                  ;
;------------------------------------------------------------------------;
;  04/10/91 - Extracted from output.asm into this module - JGL           ;
;  04/10/91 - Actual colors used when 1bpp dest          - MAD           ;
;  12/31/91 - 1 level deep brush cache added             - JGL           ;
;------------------------------------------------------------------------;
break_symdeb    equ     0
.286c
;
.xlist
incOutput       equ     0ffh                    ;for GDIDEFS inclusion
incDrawMode     equ     1
include         debug.inc
include         cmacros.inc
incLogical equ  1
include         gdidefs.inc
include         tiga.inc
include         externs.inc
.list

TRANSPARENT     equ     1

sBegin  Data
        externD   GspPatternBuff
        externB   PaletteModified
        globalW   eBrushCached,0
sEnd    Data

        externFP TranslateBrush         ;'on-the-fly' translation of brush
        externFP TranslatePen           ;'on-the-fly' translation of pen
        externFP TranslateTextColor     ;'on-the-fly' translation of textcol
;

sBegin   Code
assumes  cs,Code
assumes  ds,Data
externB  BitSwapTable                    
externW  _cstods                         
;
;------------------------------------------------------------------------;
;  upload_brush                                                          ;
;                                                                        ;
;  Called with:                                                          ;
;       DS:SI --> Brush                                                  ;
;       ES:DI --> lpDstDevice                                            ;
;       CX      = DrawMode TextColor                                     ;
;       DX      = DrawMode Background Color                              ;
;                                                                        ;
;  Function:                                                             ;
;       Uploads brush to Gsp @ GspPatternBuf                             ;
;                                                                        ;
;  Returns:                                                              ;
;       BL      = Brush Type                                             ;
;       CX      = Foreground Color                                       ;
;       DX      = Background Color                                       ;
;                                                                        ;
;------------------------------------------------------------------------;
;  Structure for a physical (realized) BRUSH                             ;
;------------------------------------------------------------------------;
;PhysBrush   struc
;  pbStyle           db  0           ;brush style (solid, hollow, dashed..)
;PhysBrush   ends
;
;PhysSBrush  struc
;  pbsStyle      db  0           ;style (0=solid,1=hollow)
;  pbsColor      dw  0           ;Closest match color index
;  pbsFlags      db  0           ;1=color is exact match
;  pbsCPatn      db  64 dup (?)  ;color brush dither pattern
;  pbsMPatn      db  8  dup (?)  ;mono pattern version of brush
;  pbsReserved   db  2  dup (?)  ;reserved
;PhysSBrush      ends
;
;PhysPBrush  struc
;  pbpStyle      db  0           ;style (2=mono,3=hatch,4=color)
;  pbpMPatn      db  8  dup (?)  ;mono pattern version of brush
;  pbpBColor     dw  0           ;Background color (hatched only)
;  pbpFColor     dw  0           ;Foreground color (hatched only)
;  pbpReserved   db  0           ;reserved
;  pbpCPatn      db  64 dup (?)  ;color brush pattern
;PhysPBrush      ends

public  upload_brush
upload_brush    proc    near
        push    bp
        mov     bp,dx                           ; BP = Dx
        mov     ax,ds:[si].pbsMagic             ;get brush magic
        push    ds
        mov     ds,cs:_cstods
        mov     bx,ds:eBrushCached
        or      bx,bx
        jz      notcached
        cmp     ax,bx
        jnz     notcached
        mov     bl,1                    ;indicate cached
        jmp     short cachedetectdone
notcached:
        mov     ds:eBrushCached,ax
        xor     bl,bl
cachedetectdone:
        mov     dl,ds:ePSize
        pop     ds
        mov     bh,ds:[si].pbStyle
        or      bh,bh
        jz      is_solid
        cmp     bh,1
        jnz     not_hollow
        jmp     hollow_brush
not_hollow:
        cmp     bh,2
        jnz     not_bmono
        jmp     is_mono_pattern
not_bmono:
        cmp     bh,3
        jnz     not_hatch
        jmp     is_hatch_pattern
not_hatch:
        cmp     bh,4
        jnz     not_bcolor
        jmp     is_color_pattern
not_bcolor:
        mov     bh,1                          ; Make style HOLLOW
        jmp     pass_style                    ; And upload it
is_solid:
        cmp     es:[di].bmBitsPixel,1         ;If we have a color dest
        jnz     color_solid                   ;    then we'll use the color
        test    byte ptr [si].pbsFlags,1      ;If brush is not exact,
        jz      mono_dither                   ;    then use mono dither
        mov     ax,[si].pbsColor
        or      ax,ax                         ; If we're pure black
        jz      color_solid                   ;     then use the color index
        inc     ax                            ; Else is we're pure white
        jz      color_solid                   ;     then use the color index
mono_dither:
        mov     bh,2                          ; Set brush style to mono
        add     si,pbsMPatn                   ; Set si --> mono pattern
        jmp     short mono_transfer

color_solid:
        sub     sp,2                          ; index past Backgnd Color
        push    [si].pbsColor                 ; Save the Text color index
        test    byte ptr [si].pbsFlags,1      ; If brush is not exact,
        jz      is_a_dither                   ;    then its a dither
use_solid:
        jmp     pass_style
is_a_dither:
        mov     bh,4                          ; Else set the color pattern flag
        add     si,pbsCPatn                   ; Point si to the color pattern
        jmp     short color_transfer


is_mono_pattern:
        add     si,pbpMPatn                   ; Set si --> mono pattern
        cmp     es:[di].bmBitsPixel,dl        ;If we have a mono  dest
        jnz     mono_transfer                 ;     then send the mono brush
        push    bp                            ; BackgroundColour
        push    cx                            ; ForegroundColour
        jmp     short mono_expand_transfer


is_hatch_pattern:
        mov     bp,[si].pbpBColor             ;get brush background color
        mov     cx,[si].pbpFColor             ;get brush foreground color
        add     si,pbpMPatn                   ; Set si --> mono pattern
        cmp     es:[di].bmBitsPixel,dl        ;If we have a mono  dest
        jnz     mono_transfer                 ;     then send the mono brush
        push    bp                            ;save background
        push    cx                            ;save foreground
        jmp     short mono_expand_transfer


is_color_pattern:
        cmp     es:[di].bmBitsPixel,1         ;If we have a color dest
        jnz     real_color_patn               ;    then we'll use the color
        mov     bh,2                          ; Set brush style to mono
        add     si,pbpMPatn
        jmp     short mono_transfer
real_color_patn:
        sub     sp,4                          ; index past both colors
        add     si,pbpCPatn                   ; Point si to the color pattern
        jmp     short color_transfer


mono_transfer:
        push    -1                            ; Mono Brushes are always B&W
        push    0
mono_expand_transfer:
        mov     cx,8
        mov     ax,1                          ; Swizzle Flag
        jmp     short send_brush
color_transfer:
        mov     bh,4                          ; Set brush style to color
        xor     ch,ch
        mov     cl,es:[di].bmBitsPixel        ; CL = PSize (bytes/8 pix line)
        shl     cx,3                          ; multiply times 8 lines in brush
        xor     ax,ax                         ; Swizzle Flag
        dec     dl
        jnz     send_brush
        inc     ax
send_brush:
        or      bl,bl                         ;q: brush patn cached?
        jnz     pass_style                    ;y: skip upload
        push    es
        push    bx                            ;save gsp flags
        push    ax                            ;send bit reverse flag
        push    cx                            ;push nbr of bytes to send
        mov     ax,ds
        mov     ds,cs:_cstods
        push    word ptr ds:GspPatternBuff+2  ;send target address for send
        push    word ptr ds:GspPatternBuff
        mov     ds,ax
        push    ds                            ;send address of bitmaps
        push    si
        cCall   _synchronize                  ;make sure GSP is done with
        cCall   _host2gsp                     ;send the bitmaps
        add     sp,12
        pop     bx
        pop     es
pass_style:
        pop     cx
        pop     dx
hollow_brush:
        shr     bx,8
        pop     bp
        ret
upload_brush    endp
sEnd    Code
end
