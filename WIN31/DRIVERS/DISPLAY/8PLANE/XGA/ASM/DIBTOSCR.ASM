page            ,132
TITLE  DIBTOSCR.ASM
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*  DibToScr
;/* Description:
;/*  Code to draw DIBs out directly onto the screen
;/* Entry Points:
;/*  None
;/* Publics:
;/*  DIBToScr           - Copy DIB to the screen: called from DIBENTRY
;/* Externals:
;/*  All data structures used by memory memory DIB code
;/* Assumptions:
;/*   This code is based VERY heavily upon the 8514 Memory to Memory DIB code.
;/*   I am not happy that this will remain static, and thus have tried to
;/*   change as little as possible to just get it working OK. Performance will
;/*   suffer!!
;/*   That the memory to memory Microsoft code works
;/*   That I can use the VramBuffer area for temporary storage
;/*   That the mapc can be used by this routine
;/*   DIBFRAME.ASM has its data tables set up for public access
;/*   Clipping performed in DIBENTRY.ASM is correct
;/* Strategy:
;/*   Use the memory to memory code to copy one FULL line of DIB into
;/*   the offscreen buffer, (expand it up and everything), then BLIT the
;/*   result to the screen.
;/* Modifier:    G.Thulbourn
;/* Date:        13/3/90
;/* Version:     1.2
;/* Change Activity:
;/*  <01<  GT              - Some of changes made from Memory to Memory code
;/*  <14<  GT   17/04/90   - Move to latest Microsoft code version
;/*  <P137< GT  03/07/90   - Get >640 wide DIBs working on 640 monitor
;/***************************************************************************




include         xmac.inc        ; <01<


.286
.xlist
include     cmacros.inc
include     gditype.inc
include     gdibitm.inc
include     dibdefs.inc
include     xequ.inc            ; <01<
include     xdata.inc           ; <14<
.list

tagDWord    struc
    lo  dw  0
    hi  dw  0
tagDWord    ends




sBegin  Data
        externB szGDI
sEnd



createSeg   _DIB, DIBSeg, word, public, CODE
sBegin      DIBSeg
.386                                    ; <14<

        assumes cs, DIBSeg
        assumes ds, Data
        assumes es, nothing

extrn   __AHIncr:ABS                    ; imported from kernel for prot. mode
externFP    GetModuleHandle
externFP    GetProcAddress


externNP    BuildColorInfo              ; <01< Shared with DIBFRAME.ASM
externNP    MakeColorTable8             ; <01<  "      "      "      "
externNP    MakeColorTable4             ; <01<  "      "      "      "

externW ModuleFixupTable                ; <01< In DIBFRAME.ASM
externW PartialTransferTable            ; <01< In DIBFRAME.ASM
externW ColorTableFunctionTable         ; <01< In DIBFRAME.ASM





cProc   DIBToScreen, <NEAR, PUBLIC, WIN, PASCAL>,  <si,di>

        parmD   lpPDevice               ; physical device
        parmW   DestX                   ; Destination X (on screen)
        parmW   DestY                   ; Destination Y (on screen)
        parmW   DExtX                   ; Extent in X direction
        parmW   DExtY                   ; Extent in Y direction
        parmW   SrcX                    ; Source X (in DIBitmap)
        parmW   SrcY                    ; Source Y (in DIBitmap)
        parmW   iStart                  ; the current line lpBits points to
        parmD   lpBits                  ; long pointer to DIBitmap Bits
        parmD   lpInfoBlock             ; long pointer to DIBitmap info Block
        parmD   lpConversionInfo        ; stuff to convert 24 b/p DIBs->indices


; <14< NB. You must keep these local variables the same as those
; <14<     in the file DIBFRAME.INC, since this code shares lower
; <14<     level routines, (in DIBFRAME.ASM) which access these local
; <14<     variables directly...

        localD  pDest                   ; pointer to our bmp
        localD  lpPalette
        localD  lpDeviceColorMatch
        localW  wTmpSrc
        localW  wTmpDst
        localW  wTranslate              ; pointer to the pixels translate rout.
        localW  ColorTableFunction
        localW  nColors                 ; number of colors in DIBmp
        localW  wDIByteScanline         ; # bytes/scanline of DIBmp
        localW  wBmByteScanline         ; # bytes/scan of int. Bmp
        localW  nDIBitsPixel            ; number of bits per pixel of DIBmp
        localW  nWidth                  ; width of bmp to process
        localW  nLinesDone              ; want to return this value
        localW  nFill
        localW  nSegIndex
        localW  oCount
        localW  wStackTop
        localW  pdwIndexToRGB
        localW  wTranslatePartial
        localB  iCount
        localB  bRem
        localB  bShiftCount
        localB  bMask                   ; Pixel mask
        localB  bLast
        localB  bType24                 ; nonzero if 24 bit bmp involved
        localB  oRed
        localB  oGreen
        localV  bColorTable,256         ; color translation table


cBegin
        push    ds                      ; <01< Keep access to data segment
        pop     fs                      ; <01<
        lea     ax, Palette             ;get a far pointer to our hardware
        mov     seg_lpPalette, ds       ;palette. (only used for 4 plane mode)
        mov     off_lpPalette, ax
        mov     al, [WriteEnable]
        inc     al
        mov     bLast, al
        push    ds
        les     di, lpPdevice
        xor     ax, ax
        lds     si, lpInfoBlock         ; ds:si -> lpInfoBlock
        cmp     [si].biPlanes, 1        ; Must be 1, else error exit ax=0
        jne     SetDIBmpErrorNode
        mov     cx, [si].biBitCount     ; Must be in {1, 4, 8, 24}
        mov     nDIBitsPixel, cx        ; keep it on local stack
        mov     dx, 1
        cmp     cx, dx
        jne     NextTry4
        jmp     short OkayCount
NextTry4:
        cmp     cx, 4
        jne     NextTry8
        jmp     short OkayCount
NextTry8:
        cmp     cx, 8
        jne     NextTry24
        jmp     short OkayCount
SetDIBmpErrorNode:
        xor     ax, ax
        jmp     SetDIBmpError
NextTry24:
        cmp     cx, 24
        jne     SetDIBmpErrorNode
        sub     cx, cx                  ; make cx=0 in this case so that we can
OkayCount:                              ; still use the build color table code.
        shl     dx, cl                  ; if cx = 1, 4, 8 then dx = 2**cx
        push    cx                      ; i.e., dx = # of colors
        mov     cx, nDIBitsPixel
        mov     nColors, dx
        mov     ax, word ptr [si].biWidth ;compute the number of bytes/scanline
        mul     cx                      ; dx:ax -> #of bits per scanline
        add     ax, 01fh                ; allign # of bits/pixel to DWORD size
        adc     dx, 0
        and     ax, 0ffe0h
        shr     dx, 1                   ; now divide dx:ax by 8 (ByteSize)
        rcr     ax, 1
        shr     dx, 1
        rcr     ax, 1
        shr     dx, 1
        rcr     ax, 1                   ; now one word can hold bytes/scanline
        mov     wDIByteScanline, ax     ; save on local stack
        mov     ax, es:[di].bmWidthBytes
        mov     wBmByteScanline, ax     ; ditto for our bitmap
        mov     al, es:[di].bmBitsPixel
        mov     bMask, al               ;store bmp bits/pixel temporarily
        pop     cx                      ; if 24 bits/pixel cx=0

public  ScrDIBDoFixup                   ; <01<
ScrDIBDoFixup:                          ; <01<
        sub     bx, bx                  ;use BX as flag accumulator (init. 0)
        cmp     bx, cx                  ;now its time to determine which
        pushf                           ;transfer function to use.  Make BX an
        adc     bx, bx                  ;index into a transfer function table.
        shl     bx, 1                   ;If the following bits are set then:
        popf                            ;D0 -> monochrome bitmap
        cmc                             ;D1 -> not a 24 bit/pixel DIB
        adc     dh, dh                  ;D2 -> Get DI bits to Bitmap
        mov     bType24, dh             ;D3 -> 4 plane device
        and     al, 01h                 ;The bType24 flag is set to one if 24
        or      bl, al                  ;bit/pixel DIB, else its zero.
        mov     al, bLast               ;[WriteEnable]+1 was stored in bLast
        shr     al, 1
        or      bl, al
        xor     cx, cx                  ; <01< ALWAYS SET data pixels
        sub     dx, dx
        cmp     dx, cx
        adc     dx, dx
        shl     dx, 2
        or      bx, dx
        shl     bx, 1
        mov     ax, cs:[bx].ModuleFixupTable
        mov     wTranslate, ax
        mov     ax, cs:[bx].PartialTransferTable
        mov     wTranslatePartial, ax
        shr     bx, 3
        shl     bx, 1
        mov     ax, cs:[bx].ColorTableFunctionTable
        mov     ColorTableFunction, ax

; All the nitty-gritty stuff has been taken care of. Now its time to compute
; segment:offset of the corresponding starting line in the PDevice buffer. If
; the number of lines to be tranlated is greater than the height of our bitmap
; only as many lines as there is room for will be translated.  The number of
; lines successfully translated will be returned by this function.
; At this point es:di -> lpDevice, ds:si -> lpInfoBlock

; <01<       Change this code to allow entry point to specify y offset too!!
; <01<       mov     ax, [si].biHeight.lo
; <01<       mov     wTmpSrc, ax

        mov     ax, es:[di].bmHeight    ; <01< set DExtY to min(bmHeight,
        cmp     DExtY, ax                ; <01< DExtY) and store the result if
        jb      NumScansOkay            ; neccessary
        mov     DExtY, ax                ; <01< DExtY will be our line counter
NumScansOkay:
        mov     ax, DExtY               ; <14< ???!!!!
        mov     nLinesDone, ax          ; <14< ???!!!!
        mov     ax, [si].biWidth.lo     ; now do the same for the width

; <P137< cmp     es:[di].bmWidth, ax     ; store the min. width of the two bmps
; <P137< jg      WidthOkay               ; on the local stack for later use
; <P137< mov     ax, es:[di].bmWidth
WidthOkay:
        mov     nWidth, ax
        mov     ax, es:[di].bmFillBytes
        mov     nFill, ax               ; save for later use


; now is a good time to build the color table.  Note, it is not needed in the
; case of 24 bits/pixel bmps. At this point ds:si -> lpInfoBlock

DIBDoColorTableStuff:
        add     si, word ptr [si].biSize; put pointer to color table in ds:si
        mov     cx, nColors             ; get the number of actual colors
        call    ColorTableFunction


; at this point ds:si points to the location corresponding to lpBits.  Now,
; depending on the number of bits per pixel and number of planes, get the
; pixels from the DIBmp, translate them using the colortable (which has to be
; translated to a color format that the 8514 can understand), and write them
; into the destination bitmap.  DANGER, DANGER, DANGER!!! The DIBmp is so
; densely packed that segment crossings may occur within a scanline.  Now let's
; set up the parameters for the transfer call.

public  ScrComputeParameters               ;wrt DI bitmap
ScrComputeParameters:
        mov     wStackTop, sp           ;keep current SP, we may change SP
        cmp     bType24, 0
        jnz     Type24Param
        mov     ax, nDIBitsPixel
        mov     bx, ax                  ; keep in bx for further use
        and     al, 07h
        mov     bShiftCount, al
        mov     ax, bx
;        xor     dx, dx
        mul     nWidth
        mov     cx, ax
        and     ax, 07h
        div     bl                      ;bl is never zero at this point
        mov     bRem, al
        shr     cx, 3
        mov     ax, cx
        cmp     bMask, 1                ;bMask=bmp bits/pixel
        jne     DFStoreOCount



        mov     ax, nWidth
        mov     cx, 8
        div     cx
;        div     nDIBitsPixel
        mov     bRem, dl
DFStoreOCount:
        mov     oCount, ax
        mov     ax, 8                   ;AH must be zero for divide ahead
        div     bl
        mov     iCount, al
        mov     ax, nColors
        dec     ax
        mov     bMask, al
        jmp     Short Bypass0
Type24Param:
        cmp     bLast, 0                ;8 bit/pixel mode?
        jne     Type24Param_20          ;no.  Bypass the stuff that follows

; <01<        This code removed because to screen DIBs don't GET pixels!!
; <01<        cmp     bMask, 1
; <01<        je      Type24Param_10

Type24Param_10:
        mov     ax, DataBASE
        mov     ds, ax
        mov     ax, DataOFFSET szGDI    ;name string must be in fixed segment
        cCall   GetModuleHandle, <ds, ax>
        sub     dx, dx
        mov     bx, 449                 ;ord. # of DeviceColorMatch in GDI
        cCall   GetProcAddress, <ax, dx, bx>
        mov     seg_lpDeviceColorMatch, dx
        mov     off_lpDeviceColorMatch, ax
Type24Param_20:
        mov     ax, nWidth              ; get the number of pixels/scanline
        mov     oCount, ax              ; this will be our outer loop count
        sub     al, al                  ; The bMask field is used as a flag
        mov     bRem, al                ; whether an incomplete pixel is to be
        mov     bMask, al               ; or not.  Usually bMask=0 (complete)
Bypass0:

; at this point all parameters for a normal transfer call are set up.  Only if
; a segment boundary of the source pointer is about to be crossed in the next
; scanline transfer, bRem and oCount will be different and two subsequent calls
; to the transfer routine will be made instead of just one.

        cmp     seg_lpBits, 0
        jne     DIBSetupPointers
SetDIBmpErrorNode2:
        jmp     SetDIBmpErrorNode

DIBSetupPointers:
        lds     ax, lpBits              ; <01< setup source pointer
        mov     wTmpSrc, ax             ; <01<


          ; <01< The following block of code comes from the OLD DIBTOSCR.asm
        mov     ax, SrcY                ; <01< offset initial pointer by SrcY
        sub     ax, iStart              ; <01< minus iStart lines into bitmap
        mul     wDIByteScanline         ; <01< DX=# of segments to advance
        add     wTmpSrc, ax             ; <01< AX=offset to pixles
        mov     ax, dx                  ; <01<
        mov     cx, __AHIncr            ; <01<
        mul     cx                      ; <01<
        mov     dx, ds                  ; <01<
        add     dx, ax                  ; <01<
        mov     ds, dx                  ; <01<


          ; <01< Get the Eway window ready
        push    ds                              ; <01< Get access to data
        mov     ax, fs                          ; <01<
        mov     ds, ax                          ; <01<
        MemRegBase                              ; <01< Get access to Eway
        Waitshort                               ; <01<
        mov     al, [CardBitsPixel]             ; <01<
        or      al, motorola                    ; <01<
        ioregwrite mem_access_mode, al          ; <01<
        mov     al, byte ptr [VramBufferWindow] ; <01<
        ioregwrite pc_vram_indx, al             ; <01<
        pop     ds                              ; <01<

          ; <01< Set up DestY to point to current line in destination
        mov     ax, DestY               ; <01<
        add     ax, DExtY               ; <01<
        dec     ax                      ; <01<
        mov     DestY, ax               ; <01< Point to first dest line



          ; <01< Set up the hardware ready to perform line blits
        memregwrite pi_map_index, mapc          ; <01<

        mov     eax, fs:[VramBufferBase]        ; <01<
        memregwrite pi_map_base_ptr, eax        ; <01<

        memregwrite pi_map_width, max_width-1   ; <01< Only using one line!
        memregwrite pi_map_height, 0            ; <01<  ""    ""  "    ""

        mov     al, fs:[CardBitsPixel]          ; <01<
        memregwrite pi_map_format, al           ; <01<

        mov     ax, DExtX                       ; <01<
        dec     ax                              ; <01<
        memregwrite Dim1, ax                    ; <01<
        memregwrite Dim2, 0                     ; <01< One line

        memregwrite mix.foreground, overpaint_mix    ; <01<



        mov     ax, fs:[VramWindow]     ; <01< Get segment of our window
        mov     es, ax                  ; <01<



TransferLoop:
        mov     si, wTmpSrc             ;DS:SI-->next line in DIB
        xor     di, di                  ;ES:DI-->next line in BMP
                                        ; <01< ALWAYS start of VramBuffer
        mov     bl, bRem
        mov     cl, bShiftCount
        mov     ch, iCount
        mov     dx, oCount
        mov     ax, si                  ; get current source offset
        add     ax, wDIByteScanline     ; are we about to cross a seg. boundary
        mov     wTmpSrc, ax             ; pre-update source pointer
        mov     ah, bMask
        jz      UpdateAfterTransfer
        jnc     SourceOkay              ;no carry? go transfer scanline

        cCall   wTranslatePartial
        or      si, si                  ;has the segment been updated?
        jns     CheckLineCount          ;yes. Keep going
GoToNextSegment:
        cmp     DExtY, 1                ; <14< was it the last scan??
        je      CheckLineCount          ; <14< yes-don't touch any sel.
        mov     si, ds                  ;no!  Better do it now!
        add     si, __AHIncr
        mov     ds, si
        jmp     short CheckLineCount

UpdateAfterTransfer:
        call    wTranslate              ;transfer DIB<-->Bmp
        jmp     short GoToNextSegment

SourceOkay:
        call    wTranslate              ; transfer yet another line
CheckLineCount:

          ; <01< There is one FULL line in the buffer & now it has to be
          ; <01< blitted onto the screen


;        memregbase                              ; <01<
        lgs     bx, fs:[MemRegBaseAddr]         ; <01< Get access to Eway
        waitshort                               ; <01<

        mov     ax, SrcX
        memregwrite src_map.xcoord, ax          ; <01<
        memregwrite src_map.ycoord, 0           ; <01<
        mov     ax, DestX
        memregwrite dest_map.xcoord, ax         ; <01<
        mov     ax, DestY
        memregwrite dest_map.ycoord, ax         ; <01<

        memregwrite pixel_op, 028318000h        ; <01< Copy line onto screen


        dec     DestY                    ; <01< Move UP a line
        dec     DExtY                    ; <01< check if we're done yet

        jnz     TransferLoop

        mov     ax, nLinesDone          ; get return value
SetDIBmpError:
        mov     sp, wStackTop
        pop     ds
cEnd



sEnd    DIBSeg
end
