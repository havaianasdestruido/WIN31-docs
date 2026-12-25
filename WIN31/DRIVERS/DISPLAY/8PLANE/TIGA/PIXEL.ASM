;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: PIXEL.ASM                                                       ;
;                                                                        ;
;  This module contains functions associated with graphics output.       ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  Pixel()      - get or set pixel                                       ;
;------------------------------------------------------------------------;
;  03/18/91 - Fixed dx portion of return value in ScreenGetPixel    WSE  ;
;  03/27/91 - Scrapped OUTPUT segment                               MAD  ;
;  04/02/91 - Fixed color value for monochrome case                 mda  ;
;  08/19/91 - Operation flag set for call optomization              JGL  ;
;  09/09/91 - Fixed 4bpp memory masking case                        GBS  ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0
debug_dta       equ     0

.286c
.xlist
include         cmacros.inc
include         tiga.inc
include         externs.inc
include         debug.inc
.list

externFP 	TranslateTextColor     ; 'on-the-fly' translation of textcol
;
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
externW         DrawModeTbl            ;in DRAWMODE.ASM
externB         Rop2TranslateTable     ;in OUTPUT.ASM
;
public  RotatingBitTable
RotatingBitTable        label   byte
                db      10000000b
                db      01000000b
                db      00100000b
                db      00010000b
                db      00001000b
                db      00000100b
                db      00000010b
                db      00000001b

;
;------------------------------------------------------------------------;
;  Pixel() - get or set pixel on screen or in mem bitmap                 ;
;------------------------------------------------------------------------;
cProc Pixel,<FAR,PUBLIC>,<si,di>
        parmD   lpDstDev
        parmW   X
        parmW   Y
        parmD   Colour
        parmD   lpDrawMode
;
        localD  PixelAddress
        localB  BitmapColourFormat
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_pixel
        int     10h
        pop     ax
endif
if      break_wdeb386
        int     1
endif
        mov     eLastOp,OP_PIXEL
        cmp     PaletteModified,0ffh    ; was the palette modified ?
        jnz     no_translation_needed
;
        push    ds                      ; save
        lds     si,lpDstDev             ; load the device
        lodsw                           ; load the type
        pop     ds                      ; restore own segment
        or      ax,ax                   ; is it a physical device ?
        jz      no_translation_needed   ; no, so no translation
;
        arg     lpDrawMode
        cCall   TranslateTextColor      ; translate foreground/background cols
        mov     seg_lpDrawMode,dx
        mov     off_lpDrawMode,ax       ; load the local pen pointer
;
no_translation_needed:
        lds     si,lpDstDev             ;
        assumes ds,nothing
        mov     cl,[si+9]               ;save the colour format locally
        mov     BitmapColourFormat,cl   ;
        mov     cl,[si+1]               ;get bitmap type (non-zero if on board)
        or      cl,cl                   ;is it main memory?
        jz      PixelMainMemory         ;yes, continue
        jmp     PixelScreen             ;it's on board
;
public  PixelMainMemory
PixelMainMemory:
;
;Before we dispatch, we must make sure that the X & Y coordinates lie on
;the boundry of the bitmap.
;
        mov     cx,X                    ;
        cmp     cx,[si+2]               ;are we OK in X?
        jae     PixelBadExit            ;nope, better leave
        mov     ax,Y                    ;
        cmp     ax,[si+4]               ;are we OK in Y?
        jb      PixelCalcyAddress       ;yes
;
public  PixelBadExit
PixelBadExit:
        xor     ax,ax                   ;
        mov     dx,8000h                ;return out of bounds error
        jmp     PixelExit               ;nope, better leave
;
PixelCalcyAddress:
;
;Now, let's calculate the address of the line containing our pixel.  We
;take into account huge bitmaps of course!
;
;At this point:
;       AX contains the Y-coordinate.
;
        xor     bx,bx                   ;assume this is not a > 64K bitmap
        mov     cx,[si+22]              ;is this a huge bitmap?
        jcxz    PixelCalcStartLineAddr  ;nope, continue
;
;We have a huge bitmap.  Correct for it:
;
        mov     dx,[si+24]              ;Get # scans per segment
;
PixelHugeBitmapSegmentLoop:
        add     bx,cx                   ;add segment-to-segment increment
        sub     ax,dx                   ;if AX becomes negative, we
                                        ;have reached the proper segment
        jns     PixelHugeBitmapSegmentLoop
                                        ;Not in current segment, try next
        add     ax,dx                   ;AX will now have Y-coordinate
                                        ;within our segment
        sub     bx,cx                   ;and BX will have adder to
                                        ;correct segment
;
public  PixelCalcStartLineAddr
PixelCalcStartLineAddr:
;
;At this point:
;       AX has the scanline containing pixel offset from correct segment.
;       BX contains the adder, which when added to the bitmap's starting
;               segment, will give the segment containing pixel.
;
        mov     dx,[si+6]               ;get bytes per line in bitmap
        mul     dx                      ;now AX has Y's address in bitmap
        mov     di,[si+10]              ;get start address of bitmap
        add     di,ax                   ;save this for X calc
        mov     ax,[si+12]              ;get starting address of bitmap
        add     ax,bx                   ;bump to proper segment
        mov     seg_PixelAddress,ax     ;
;
public  PixelCalcX
PixelCalcX:
;
;At this point:
;       DI contains the address of start of line containing our pixel.
;
        mov     ax,X                    ;
        cmp     BitmapColourFormat,8    ;are we 8 BPP?
        je      PCXAddXOffset           ;yes, we have byte offset of X
        cmp     BitmapColourFormat,1    ;are we monochrome?
        je      PixelCalcXMono          ;yes, continue
        mov     bl,0fh                  ;assume X is even
        shr     ax,1                    ;get byte offset
        jnc     PCXAddXOffset           ;if no carry, nibble mask is OK
        not     bl                      ;set nibble mask to high nibble
        jmp     short PCXAddXOffset     ;
;
PixelCalcXMono:
;
;Our bitmap is monochrome.  The pixel's X location is described by a byte
;offset and a bit offset which we calculate here.
;
        mov     bl,al                   ;get this for bit offset calc
        shr     ax,3                    ;now AX has X byte offset
        and     bl,07h                  ;and BL has the bit offset of X
;
PCXAddXOffset:
        add     di,ax                   ;now DI has byte address of pixel
        mov     off_PixelAddress,di     ;save it
;
public  PixelDispatch
PixelDispatch:
        cmp     BitmapColourFormat,1    ;is it monochrome?
        jne     UseColor
public UseMono
UseMono:
        mov     al,byte ptr Colour      ;get the pixel colour
        shr     al,1
        sbb     al,al
        mov     byte ptr Colour,al
UseColor:
        mov     cl,bl                   ;get bit offset in case we're 1
                                        ;(this is a mask for 4 bpp)
        cmp     seg_lpDrawMode,0        ;do we want to do a GetPixel?
        je      MemoryGetPixel          ;yes, go do it
;
subttl          Set A Pixel Into the Bitmap
page +
public  MemorySetPixel
MemorySetPixel:
;
;At this point:
;       CL contains the bit offset of our pixel (if mono bitmap).
;       CL contains the mask if we're 4 bpp.
;
        lds     si,lpDrawMode           ;get the Rop2
        les     di,PixelAddress         ;now ES:DI --> byte containing pixel
        lodsw                           ;
        dec     ax                      ;
        shl     ax,1                    ;entries are each a word long
        mov     bx,OFFSET DrawModeTbl
        add     bx,ax                   ;
        mov     bx,cs:[bx]              ;now BX has address of Rop2 routine
        mov     al,byte ptr Colour      ;get the pixel colour
        mov     ah,es:[di]              ;get byte containing destination
        call    bx                      ;perform the Rop2
        cmp     BitmapColourFormat,8    ;do we need to mask?
        je      SPStoreByte             ;nope, just do the store
        cmp     BitmapColourFormat,1    ;is it monochrome?
        je      SPMaskMono              ;yes, get monochrome mask
        xchg    al,cl                   ;swap the mask and color for common masking
        jmp     short SPMaskColr        ;no, mask is already in cl
;
SPMaskMono:
;                        
;Mask the proper pixel in the byte.
;
        mov     bx,OFFSET RotatingBitTable
        xchg    al,cl                   ;get the bit number of our pixel in AL
                                        ;save the Rop2'd colour in CL
        xlat    cs:RotatingBitTable     ;now AL has the proper bitmask
SPMaskColr:
        mov     ch,al                   ;get a protect mask in CH
        not     ch                      ;
        and     al,cl                   ;now AL has the bit to be set in source
        and     ah,ch                   ;now AH has the protect mask'd dest
        or      al,ah                   ;
;
public  SPStoreByte
SPStoreByte:
        stosb                           ;the pixel is set!
        jmp     SetPixelGoodExit        ;
;
;
subttl          Get A Pixel From the Bitmap
page +
public  MemoryGetPixel
MemoryGetPixel:
;
;At this point:
;       CL contains the bit offset of our pixel (if mono bitmap).
;       CL contains the mask if we're 4 bpp.
;
        lds     si,PixelAddress         ;now DS:SI --> byte containing pixel
        lodsb                           ;get byte containing pixel
        cmp     BitmapColourFormat,8    ;are we 8 bpp?
        je      PixelGoodExit           ;yes, we have the colour
        cmp     BitmapColourFormat,1    ;do we have to mask for monochrome?
        je      GPMaskIt                ;yes
        or      cl, cl
        js      pixel_201
        and     al, cl
        jmp     short PixelGoodExit
pixel_201:
        shr     al, 4
        jmp     short PixelGoodExit     ;and we're done!
;
public  GPMaskIt
GPMaskIt:
        xchg    cl,al                   ;save byte containing pixel in CL
                                        ;get bitmask in AL
        mov     bx,OFFSET RotatingBitTable
        xlat    cs:RotatingBitTable     ;get the bitmask in AL
        xor     ah,ah
        mov     dx,2000h
        and     al,cl                   ;colour is black if result is 0
        jz      PixelExit               ;
        mov     ax,-1                   ;colour is white
        mov     dx,3fffh
        jmp     short PixelExit         ;
;
;
subttl          Pixel Support for Screen
page +
public  PixelScreen
PixelScreen:
;
;Now see whether we are to set or get a pixel:
;
        assumes ds,nothing
        cmp     seg_lpDrawMode,0        ;is DrawMode null?
        jne     ScreenSetPixel          ;nope, go set a pixel on board
;
public  ScreenGetPixel
ScreenGetPixel:
        push    Y                       ;
        push    X                       ;
        push    2                       ;
        push    GetPixel                ;
        cCall   _dm_ret                 ;
        add     sp,8                    ;fix the stack
        cmp     BitmapColourFormat,1
        jne     PixelGoodExit           ;returned colour is in AL
        mov     dx,2000h
        or      ax,ax
        jz      PixelExit
        mov     ax,-1
        mov     dx,3fffh
        jmp     short PixelExit         ;returned color is in AX
public  ScreenSetPixel
ScreenSetPixel:
        les     di,lpDrawMode           ;get pointer to DRAWMODE into ES:DI
        mov     al,es:[di+0]            ;get ROP2 value into AL
        mov     cx,off_Colour           ;get physical colour into CX
;
;Now translate the MS-WINDOWS Rop2 code into the GSP function:
;
        dec     al                      ;make Rop2 offset from 0
        mov     bx,OFFSET Rop2TranslateTable
        xlat    cs:Rop2TranslateTable   ;now AL has the GSP function
        push    Y                       ;
        push    X                       ;
        push    cx                      ;send the colour
        push    ax                      ;send the Rop2
        push    4                       ;send nbr of arguments
        push    SetPixel                ;
        cCall   _dm_cmd                 ;
        add     sp,12                   ;fix the stack
;
public  SetPixelGoodExit
SetPixelGoodExit:
        mov     al,1
;       xor     al,al                   ;make sure this is 0 for return
;
public  PixelGoodExit
PixelGoodExit:
        xor     ah,ah                   ;make return value 0
        mov     bx,ax
        cwd                             
;
public  PixelExit
PixelExit:
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd
sEnd            Code
end
