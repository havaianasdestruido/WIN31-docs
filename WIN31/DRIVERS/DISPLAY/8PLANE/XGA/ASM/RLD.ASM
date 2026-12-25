page            ,132
TITLE  RLD.ASM
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*  RLD
;/* Description:
;/*  Encode and decode screen or PC bitmap to/from RLE bitmap
;/* Entry Points:
;/*  None
;/* Publics:
;/*  RLEBitmap          - Handle a RLE bitmap (called from DIBENTRY.asm)
;/* Externals:
;/*  BuildColorInfo4    - Build colour info for RLE
;/*  BuildColorTable_4  - Build colour table for RLE
;/* Local Routines:
;/* Programmer:  Microsoft base for code
;/* Date:        27/5/90
;/* Version:     1.0
;/* Change Activity:
;/*  <01<   GT             - Original changes to Microsoft's code for encode
;/*  <02<   RJN            - Original changes to Microsoft's code for decode
;/*  <03<   GT             - Initial bug fixes for the above
;/*  <P137< GT  03/07/90   - Get >640 wide DIBs working on 640 monitor
;/*  <04<  KNF  02/04/92   - Fix for Multimedia ap., "Desert Storm" trap.
;/***************************************************************************

;*******************************Module*Header**********************************
;RLE (run length encoded bitmaps) stuff.
;RLEs have the following format: |count|index|...
;Where count is the length of the run and index is (are) the pixel value(s) that
;is (are) count times to be put into the output stream, i.e., on the screen.
;This is done on a per scanline basis.  There are special escapes to indicate
;the end of a line, the end of the RLE encoded bitmap and some special modes
;explained below.  Here is a summary of all escapes:
;Count=0:       Next byte
;                   0           End of Line escape
;                   1           End of Bitmap escape
;                   2           Delta encoding.  Next 2 bytes are unsigned
;                               offsets off the current position.  Resume at
;                               new position
;                   3+          Absolute Run Mode.  This number is a count of
;                               pixels that are to be used face value rather
;                               than being interpreted as count|index.
;
;There are two RLE formats: an 8 bit/pixel and a 4 bit/pixel.  In the 8 b/p
;format one color index occupies one byte.  In the 4 b/p format the byte
;following the count contains 2 color indices.  The high nibble contains pixel
;one and the low nibble pixel 2.  When outputting a run encoded in 4 b/p
;format, the output routine needs to alternate between the 2 pixels when
;writing to the output stream, starting with the pixel stored in the high
;nibble.  A total of count pixels are to be written.  If the count is one, the
;2nd pixel is a `don't care'.
;
;
;All code in this module will work in 4 plane as well as in 8 plane mode of
;the 8514 display driver.  The source and/or destination DC can be either a
;memory of a screen DC (a total of 4 combinations).  At the API level, however,
;only MemDC to MemDC and MemDC (source) to Screen DC (destination) transfers
;are enabled.
;
;[History]
;   Summer '89:     8 b/p code written and debugged by GunterZ [Gunter Zieber]
;   Oct 19 '89:     4 b/p code finished and debugged (works like a champ!)
;                   by GunterZ
;   March 16 '90:   completely re-wrote RLE decoding to fix bugs and greatly
;                   enhance performance --by-- GunterZ
;******************************************************************************

.286
.xlist
include cmacros.inc                                                   ; <02<
include rlebitm.inc                                                   ; <02<
include xequ.inc                                                      ; <02<
include xmac.inc                                                      ; <02<
include xgdidefs.inc                                                  ; <02<
include xdata.inc                                                     ; <02<
.list

stack_top           equ     000Ah

LongPtr struc
    off dw  ?
    sel dw  ?
LongPtr ends

DoubleWord  struc
    lo  dw  ?
    hi  dw  ?
DoubleWord  ends


externA     __AHIncr
;externFP    SetScreenClipFar            ;in routines.asm                 <02<
;externFP    CursorExclude               ; ditto                          <02<
;externFP    CursorUnExclude             ; ditto                          <02<
;externFP    BoardBltFar                 ;in boardblt.asm                 <02<

createSeg   _DIB, DIBSeg, word, public, CODE
sBegin  DIBSeg

        .386                                                            ; <02<
        assumes cs, DIBSeg
        assumes ds, Data
        assumes es, nothing

externNP    BuildColorInfo4
externNP    BuildColorTable_4

ColorTableFunction  label   word
        dw      SetColorTable8
        dw      SetColorTable4
        dw      GetColorTable8
        dw      GetColorTable4

RLEFunction label   word
        dw      DecodeMemory
        dw      EncodeRLE                                               ; <01<
        dw      PhysicalRLE
        dw      EncodeRLE                                               ; <01<

DumpToBmpTable  label word
        dw      DumpToBmp1
        dw      DumpToBmp4
        dw      DumpToBmp8

DecodeFunction  label   word
        dw      DecodeRLE8
        dw      DecodeRLE4

EncodeFunction  label   word
        dw      EncodeRLE8
        dw      EncodeRLE4


; The mask/shifts to extract a bit of data from a source byte           <01<
                                ; Mask =     Shift =                    <01<
BitExtractTable label   word                                          ; <03<
                dw 08001h       ; 10000000b     1                       <01<
                dw 0f004h       ; 11110000b     4                       <01<
                dw 0ff00h       ; 11111111b     0                       <01<


;********************************Public*Routine********************************
;RLEBitmap() is the entry point to all RLE functions that are supported in the
;8514 display driver.
;
;Entry:
;       ES:DI-->lpRLEInfo
;
;Exit:
;on GET DX:AX   size of RLE bitmap needed to store RLE bits
;******************************************************************************

cProc   RLEBitmap, <NEAR, PUBLIC, WIN, PASCAL>, <si, di>

        parmD   lpPDevice
        parmW   DestX
        parmW   DestY
        parmW   ExtX
        parmW   ExtY
        parmW   wSetGet
        parmD   lpClipRect
        parmD   lpDrawMode
        parmD   lpRLEInfo
        parmD   lpRLEBits
        parmD   lpConversionInfo

        localB  bCurrentCount
        localW  wScreenCurrentX
        localW  wScreenCurrentY
        localW  pfnStorePixel1
        localW  pfnStorePixel2
        localW  wRLEtype

        localB  bFirstMask
        localB  bLastMask
        localB  bLastShift
        localW  wStackTop
        localW  pfnDumpBuffer
        localW  wBytesScan
        localW  wScansSeg
        localW  wFillBytes
        localW  wScansLeft
        localW  wLastY
        localW  wSegmentIndex
        localD  lpBmpBits

        localD  dwRLESize
        localD  lpPrevDest
        localV  LocalClipRect, %(size RECT)
        localV  bColorTable, 256


          ; New local variables for RLE code                            <01<
        localB  sSrceMask       ; Mask out relevant data from the srce  <01<
        localB  sSrceStartMask  ; Mask to use for start of a line       <01<
        localB  sMaskShift      ; Shift mask by this to get to next pel <01<
                                                                      ; <01<
        localB  sSrceIsScreen   ; Is data source the screen?            <01<
        localW  sCurrentY       ; Current Y offset in source bitmap     <01<
        localW  sSrceOffset     ; Offset of current data byte           <01<
        localW  sLineStartOffset; Offset of start of current line       <01<
                                                                      ; <01<
        localW  sbmWidthBytes   ; Width of the bitmap area in bytes     <01<


cBegin
        assumes ds, Data

        cld                             ; Clear this to move up
        mov     ax, word ptr es:[di].biStyle
        and     ax, 02h                 ;4 b/p (D1=1) or 8 b/p (D0=1) RLE?
        mov     wRLEtype, ax            ;store what we found out
        mov     al, WriteEnable
        sub     bx, bx
        mov     dwRLESize.lo, bx
        mov     dwRLESize.hi, bx
        cmp     bx, wSetGet             ;select the appropriate Color table
        sbb     bl, bl                  ;function
        and     bl, 04h                 ;D2=1 --> Get RLE bits
        inc     al
        shr     al, 3                   ;D1=1 --> Four plane device
        or      bl, al
        mov     ax, cs:[bx].ColorTableFunction
        push    ds                      ;save DS around the color table call
        call    ax                      ;go execute the color table function
        pop     ds
        les     di, lpPDevice           ;get pointer to physical device
        mov     ax, es:[di]             ;memory or screen?
        shr     ah, 2                   ;D3=1 --> Screen Device
        or      bl, ah
        shr     bl, 1
        and     bl, 0feh                ;D1->Get RLE, D2->Screen device
        mov     ax, cs:[bx].RLEFunction
        call    ax
        cmp     wSetGet, 1              ;always store the length of the RLE on
        jne     RLEEnd                  ;a `get' bits
        mov     ax, dwRLESize.lo
        mov     dx, dwRLESize.hi
        lds     si, lpRLEInfo
        mov     [si].biSizeImage.lo, ax
        mov     [si].biSizeImage.hi, dx
RLEEnd:
cEnd




;******************************Private*Routine*********************************
;On entry: es:di lpPDevice == Screen/PC Bitmap
;No clipping rectangle is used for GETTING a RLE.  ROP2 is ignored
;******************************************************************************

cProc   EncodeRLE, <NEAR, PUBLIC>
cBegin
        assumes cs, DIBSeg
          ; Encode a screen/PC bitmap into RLE format
        mov     ax, ExtX                ; Check that request given to   <01<
        add     ax, DestX               ; us does not overlie RH edge   <01<
        cmp     ax, es:[di].bmWidth     ; of bitmap                     <01<
        ja      EMExit                                                ; <01<

        mov     ax, ExtY                ; Check that request given to   <01<
        add     ax, DestY               ; us does not overlie bottom    <01<
        cmp     ax, es:[di].bmHeight    ; of bitmap                     <01<
        ja      EMExit                                                ; <01<


          ; Eway initialisation for screen OR bitmap as source             <01<
        movzx   si, es:[di].bmBitsPixel         ; Get bpp of source        <01<
        and     si, 0fh                         ; <03< Make sure size is limited
        shr     si, 1                           ; Convert into an index    <01<
        mov     dx, cs:[si].BitExtractTable     ; Get bit mask and shifter <01<
        mov     sMaskShift, dl                                           ; <01<
        mov     cx, ShiftMaskTable[si]          ; Get alignment data       <01<
                                                                         ; <01<
        mov     ax, DestX                       ; Get srce X coord         <01<
        and     al, ch                          ; Calc offset within byte  <01<
        mov     cl, al                                                   ; <01<
                                                                         ; <01<
        mov     al, dh                          ; Copy bit mask (need dh later)
        shr     al, cl                          ; Put mask in start position
        mov     sSrceMask, al                   ; Store results            <01<
        mov     sSrceStartMask, al                                       ; <01<
                                                                         ; <01<
                                                                         ; <01<
          ; Generate the y coord of the first (bottom) line                <01<
        mov     ax, DestY                       ; Fetch srce Y coord       <01<
        add     ax, ExtY                        ; Generate coord of bottom row
        dec     ax                                                       ; <01<
        mov     sCurrentY, ax                                            ; <01<
                                                                         ; <01<
                                                                         ; <01<
          ; Deal with screen srce=screen or PC                             <01<
        les     di, lpPDevice           ; Get pointer to bitmap descriptor <01<
        cmp     es:[di].bmType, PCBITMAP; Check type of dest,0 => PC  >0 => VRAM
        setne   sSrceIsScreen                                            ; <01<
        je      PCBitmapInit                                             ; <01<
                                                                         ; <01<
                                                                         ; <01<
                                                                         ; <01<
public EncodeScreenRLE                                                   ; <01<
EncodeScreenRLE:                                                         ; <01<
ScreenInit:                                                              ; <01<
          ; Screen is source                                               <01<
                                                                         ; <01<
          ; The data resulting after blitting is byte aligned: left align mask
        mov     sSrceMask, dh                   ; Store results            <01<
        mov     sSrceStartMask, dh                                       ; <01<
                                                                         ; <01<
                                                                         ; <01<
          ; Set up the hardware ready to perform line blits                <01<
        Memregbase                              ; Get access to Eway       <01<
        waitshort                                                        ; <01<
                                                                         ; <01<
        mov     al, [CardBitsPixel]             ; Set Eway access mode     <01<
        or      al, motorola                                             ; <01<
        ioregwrite mem_access_mode, al                                   ; <01<
                                                                         ; <01<
                                                                         ; <01<
        memregwrite pi_map_index, mapc          ; Set up map to buffer area<01<
                                                                         ; <01<
                                                                         ; <01<
        mov     eax, [VramBufferBase]           ; Set base address of buffer
        memregwrite pi_map_base_ptr, eax                                 ; <01<
        mov     al, byte ptr [VramBufferWindow] ; Set VRAM window          <01<
        ioregwrite pc_vram_indx, al                                      ; <01<
                                                                         ; <01<
                                                                         ; <01<
        memregwrite pi_map_width, max_width-1   ; Only using one line!     <01<
        memregwrite pi_map_height, 0            ;  ""    ""  "    ""       <01<
                                                                         ; <01<
        mov     al, [CardBitsPixel]             ; Fetch from the screen    <01<
        memregwrite pi_map_format, al                                    ; <01<
                                                                         ; <01<
        mov     ax, ExtX                        ; One line of source data  <01<
        dec     ax                                                       ; <01<
        memregwrite Dim1, ax                                             ; <01<
        memregwrite Dim2, 0                     ; One line                 <01<
                                                                         ; <01<
        memregwrite mix.foreground, overpaint_mix                          <01<
                                                                         ; <01<
                                                                         ; <01<
                                                                         ; <01<
          ; Load up offset of start of line:-                              <01<
        mov     ax, [VramWindow]        ; Get segment of our window        <01<
        mov     fs, ax                                                   ; <01<
        xor     ax, ax                                                   ; <01<
        mov     sSrceOffset, ax         ; fs:sSrceOffset -> data buffer    <01<
                                                                         ; <01<
        jmp     FinishInit                                               ; <01<
                                                                         ; <01<
                                                                         ; <01<
Public EncodePCRLE                                                       ; <01<
EncodePCRLE:                                                             ; <01<
PCBitmapInit:                                                            ; <01<
          ; PC bitmap is the source                                        <01<
          ; NB. This code is also called from the end of line handling code<01<
          ; when it has moved into a different segment                     <01<
                                                                         ; <01<
; Calculate the Segment:offset of the first byte we want to work on:       <01<
;                                                                          <01<
; Segment = ( mod( Y/bmScanSegment ) *  bmSegmentIndex ) + bmBits.Segment  <01<
;                                                                          <01<
; Offset  = ( rem( Y/bmScanSegment ) *  bmWidthBytes ) + bmBits.Offset     <01<
;                                                                          <01<
; This assumes that there are always bmScanSegment scanlines in each segment
; of the bitmap, even the first one.                                       <01<
                                                                         ; <01<
        les     di, lpPDevice           ; Get pointer to bitmap descriptor <01<
                                                                         ; <01<
        mov     ax, es:[di].bmSegmentIndex                               ; <01<
        or      ax, ax                  ; IF bitmap > 64K long             <01<
        jz      SetUpSmallBMap          ; THEN                             <01<
                                                                         ; <01<
        mov     ax, sCurrentY           ; Fetch current Y coord (see above)<01<
        mov     bx, es:[di].bmScanSegment                                ; <01<
        cmp     ax, bx                  ; IF Y coord in first chunk of bitmap
        jl      SetUpSmallBMap          ; THEN                             <01<
                                                                         ; <01<
        xor     dx, dx                  ; Prepare for divide               <01<
        div     bx                      ; Segment  = ycoord/lines per segment
                                                                         ; <01<
        mov     cx, dx                  ; Y offset = Save remaining lines  <01<
                                                                         ; <01<
        mov     bx, es:[di].bmSegmentIndex      ; Generate segment number  <01<
        mul     bx                                                       ; <01<
        add     ax, word ptr es:[di].bmBits+2   ; Add initial segment number
                                                                         ; <01<
        xor     bx, bx                          ; No offset after first segment
                                                                         ; <01<
        jmp     SetUpOffset                                              ; <01<
                                                                         ; <01<
SetUpSmallBMap:                                                          ; <01<
        mov     ax, word ptr es:[di].bmBits+2   ; Fetch initial segment number
                                                                         ; <01<
        mov     cx, sCurrentY                                            ; <01<
        mov     bx, word ptr es:[di].bmBits                              ; <01<
                                                                         ; <01<
                                                                         ; <01<
                                                                         ; <01<
SetUpOffset:                                                             ; <01<
; Now we need to add the xOrg onto the Offset                              <01<
;                                                                          <01<
; Offset = Offset + ( ( xOrg*Bpp ) / 8 )                                   <01<
;                                                                          <01<
; cx = Y offset within the selected segment of the bitmap                  <01<
; bx = absolute offset (for first segment of the bitmap, 0 otherwise)      <01<
        push    ax                                                       ; <01<
        pop     fs                              ; Load fs with segment     <01<
                                                                         ; <01<
        mov     ax, es:[di].bmWidthBytes        ; Take bitmap width in bytes
        mov     sbmWidthBytes, ax                                        ; <01<
        mul     cx                              ; Byte width * Y offset    <01<
        add     ax, bx                          ; Add in offset            <01<
                                                                         ; <01<
        movzx   ebx, DestX                      ; Fetch X coord            <01<
        xor     dh, dh                                                   ; <01<
        mov     dl, es:[di].bmBitsPixel         ; Fetch srce bpp           <01<
        bsf     cx, dx                          ; Convert to shift factor  <01<
        shl     ebx, cl                         ; Calc byte offset of X    <01<
        shr     ebx, 3                                                   ; <01<
        add     ax, bx                          ; X byte offset + Y byte offset
                                                                         ; <01<
        mov     sSrceOffset, ax                 ; = offset from start of seg
        mov     sLineStartOffset, ax            ; Save offset of start of line
                                                                         ; <01<
                                                                         ; <01<
                                                                         ; <01<
FinishInit:                                                              ; <01<


        call    InitLocalXY             ; Initialise for dumping to bitmap
        mov     ax, DestY               ; use top and right of clip rect to
        mov     LocalClipRect.top, ax   ; indicate the end of a scanline
        mov     ax, DestX               ; Keep these for now...
        add     ax, ExtX
        mov     LocalClipRect.right, ax




;now we'that re done preprocessing, encode the bitmap

        lea     ax, AccumulateLength
        lea     bx, FakeInsertAbsCount
        cmp     lpRLEBits.sel, 0
        je      SaveFixup
        lea     ax, StorePixel
        lea     bx, InsertAbsCount
        les     di, lpRLEBits           ;establish ptr to dest bmp
SaveFixup:
        mov     pfnStorePixel1, ax
        mov     pfnStorePixel2, bx



        mov     bx, wRLEtype
        mov     ax, cs:[bx].EncodeFunction
        call    ax

EMExit:
cEnd




;On entry: ES:DI --> lpPDevice (Bitmap) DS=Data

cProc   DecodeMemory, <NEAR, PUBLIC>
cBegin
        mov     LocalClipRect.top, 0
        mov     ax, DestX               ;first verify that the passed dest.
        add     ax, ExtX                ;and extents lie completely inside the
        mov     cx, es:[di].bmWidth     ;the passed in bitmap.  If they don't,
        cmp     ax, cx                  ;abort the decoding process
        ja      DMExit
        mov     ax, DestY
        add     ax, ExtY
        mov     bx, es:[di].bmHeight
        cmp     ax, bx
        ja      DMExit
        mov     LocalClipRect.bottom, bx
        mov     ax, sp                  ;now see if there is enough room on the
        sub     ax, cx                  ; stack to hold one scanline of pixels
        cmp     ax, ss:stack_top        ;If there is not enough room exit now.
        jb      DMExit
        mov     wLastY, -1              ;causes correct Sel:Off comp. later
        mov     ax, es:[di].bmWidthBytes;copy the # of bytes per scanline to
        mov     wBytesScan, ax          ;local variable frame
        mov     ax, es:[di].bmScanSegment   ;copy the # of scans per segment
        mov     wScansSeg, ax           ;assuming a huge bitmap
        mov     ax, es:[di].bmFillBytes
        mov     wFillBytes, ax
        mov     ax, es:[di].bmSegmentIndex
        mov     wSegmentIndex, ax
        neg     ax                      ;set carry if huge bmp
        jc      DMHugeBmp
        mov     wScansSeg, -1
DMHugeBmp:
        mov     ax, es:[di].bmBits.off
        mov     lpBmpBits.off, ax
        mov     ax, es:[di].bmBits.sel
        mov     lpBmpBits.sel, ax
        sub     bx, bx                  ;determine which function to use to
        mov     bl, es:[di].bmBitsPixel ;copy pixels to dest bmp. 0-->mono
        shr     bx, 1                   ;2-->color (4 plane), 4-->color (8 pl.)
        mov     ax, cs:[bx].DumpToBmpTable
        mov     pfnDumpBuffer, ax
        call    InitLocalXY
        lds     si, lpRLEBits           ;DS:SI --> RLE bitmap
        mov     bx, wRLEtype
        mov     ax, cs:[bx].DecodeFunction
        call    ax                      ;go and do the work
DMExit:
cEnd

cProc   SetColorTable8, <NEAR, PUBLIC>
; Read the colour table from the RLE header and store locally on the stack
cBegin
        mov     cx, 16
        test    wRLEtype, 02h
        jnz     SCTCountOkay
        mov     cx, 256
SCTCountOkay:
        lds     si, lpRLEInfo           ;DS:SI-->array of indices (words) that
        add     si, [si]                ;map logical colors to physical colors
        push    ss
        pop     es
        lea     di, bColorTable
SCTLoop:
        lodsw
        stosb
        loop    SCTLoop
cEnd



cProc   GetColorTable8, <NEAR, PUBLIC>
; Read the colour table from the conversion info supplied
cBegin
        test    wRLEtype, 02h           ;4 b/p RLE?
        jz      GCT8Exit                ;no. don't need to do anything.
        push    ss
        pop     es
        lds     si, lpConversionInfo
        lea     di, bColorTable
        mov     cx, 128
        rep     movsw
GCT8Exit:
cEnd


ColorToMonoMap  label   byte
        db      0, 0, 0, 0, 0, 0, 0, 1
        db      0, 0, 1, 1, 0, 1, 1, 1



cProc   SetColorTable4, <NEAR, PUBLIC>
cBegin
        assumes ds, Data
        mov     ax, ds
        lds     si, lpRLEInfo           ;match RLE's colors to system colors
        mov     cx, 16                  ;lie to other routines
        test    wRLEtype, 02h
        jnz     SCT4CountOkay
        mov     cx, 256
SCT4CountOkay:
        add     si, [si]                ;move ptr to RLE bitmap color table
        push    ss
        pop     es
        lea     di, bColorTable
        lea     dx, Palette             ;AX:DX-->Palette of system colors
        push    cx                      ;save CX
        cCall   BuildColorTable_4, <ax, dx>
        pop     cx                      ;restore CX
        les     di, lpPDevice
        cmp     word ptr es:[di], 0     ;bitmap or screen?
        jnz     SCT4Done                ;screen.  We're done
        cmp     es:[di].bmBitsPixel, 1  ;mono bitmap?
        jne     SCT4Done                ;no.  We're done
        lea     si, bColorTable         ;SS:SI-->color table
        push    bx                      ;don't trash BX
        mov     bx, DIBSegOFFSET ColorToMonoMap
SCT4ColorToMonoLoop:
        lods    byte ptr ss:[si]
        xlatb   cs:[bx]
        mov     ss:[si][-1], al
        loop    SCT4ColorToMonoLoop
        pop     bx
SCT4Done:
cEnd



cProc   GetColorTable4, <NEAR, PUBLIC>
cBegin
        lds     si, lpRLEInfo
        mov     cx, 16                  ;for now; should be read out of rleinfo
        add     si, [si]                ;move ptr to RLE bitmap color table
        lea     ax, bColorTable         ;get offset to local color table
        cCall   BuildColorInfo4, <ss, ax>
cEnd





cProc   ReadPixel, <NEAR, PUBLIC>                                        ; <01<
; Read the next pel in sequence from the source                            <01<
; Assumes fs points to segment containing that data                        <01<
; Assumes someone else deals with the end of line addressing problems      <01<
cBegin                                                                   ; <01<
                                                                         ; <01<
          ; Preserve ALL registers except ax and fs                        <01<
        push    bx                                                       ; <01<
        push    cx                                                       ; <01<
        push    si                                                       ; <01<
                                                                         ; <01<
          ; Get current source byte                                        <01<
        mov     si, sSrceOffset         ; Get offset of current byte       <01<
        mov     al, fs:[si]             ; Get the current byte of data     <01<
                                                                         ; <01<
          ; Extract the data and push down to lsb of result byte           <01<
        movzx   bx, sSrceMask           ; Fetch current mask               <01<
        and     ax, bx                  ; Remove data around current area  <01<
        bsf     cx, bx                  ; Work out shift to justify data   <01<
        shr     al, cl                  ; And justify the data             <01<
                                                                         ; <01<
          ; Move mask onto next value                                      <01<
        mov     cl, sMaskShift          ; Fetch mask shift amount          <01<
        ror     bl, cl                  ; Move mask to next position       <03<
        mov     sSrceMask, bl           ; And save for next time           <03<
                                                                         ; <01<
          ; Handle address calculation for next byte                       <01<
        jnc     DontMoveByByte          ; IF next pel is in next byte      <01<
        inc     si                      ; Move to next byte address        <01<
        mov     sSrceOffset, si         ; NB. NO SEGMENT CROSSING          <01<
                                                                         ; <01<
                                                                         ; <01<
DontMoveByByte:                                                          ; <01<
          ; Restore ALL registers except ax and fs                         <01<
        pop     si                                                       ; <01<
        pop     cx                                                       ; <01<
        pop     bx                                                       ; <01<

cEnd



public  StorePixel
StorePixel  proc near
        add     dwRLESize.lo, 1         ;update size of RLE
        adc     dwRLESize.hi, 0
        stosb                           ;store that pixel
        or      di, di                  ;need new selector?
        jz      SPNewSegment
        ret
SPNewSegment:
        mov     di, es                  ;advance to new selector
        add     di, __AHIncr
        mov     es, di
        sub     di, di
        ret
StorePixel  endp

AccumulateLength    proc near
        add     dwRLESize.lo, 1
        adc     dwRLESize.hi, 0
        ret
AccumulateLength    endp

FakeInsertAbsCount  proc near
        cmp     wRLEtype, 2             ;is it RLE4 type?
        je      FIACWordAligned         ;yes, byte count is okay as is!
        test    cl, 1                   ;make sure we stay word aligned after
        jz      FIACWordAligned         ;finishing an absolute run
        call    AccumulateLength
FIACWordAligned:
        ret
FakeInsertAbsCount  endp

public  InsertAbsCount
InsertAbsCount  proc near
        push    di                      ;put absolute run count into its place
        push    es
        les     di, lpPrevDest          ;get offset to put count
        mov     es:[di], cl             ;and store count
        pop     es
        pop     di                      ;restore dest ptr to next run
        cmp     wRLEtype, 2             ;is it RLE4 type?
        je      IACWordAligned          ;yes, don't even touch the dest ptr.
        test    cl, 1                   ;at this point we need to check that
        jz      IACWordAligned          ; the absolute run we just finished
        call    StorePixel              ; will end up being word aligned
IACWordAligned:
        ret
InsertAbsCount  endp



public  DoNormalEOLStuff
DoNormalEOLStuff    proc near
        sub     bx, bx                  ;reset current X extent
        sub     dh, dh                  ;dh: end of bitmap flag
        dec     ExtY
        jz      DNESEndOfBitmap


          ; New code added...........                                      <01<
        push    ax                                                       ; <01<
        push    bx                                                       ; <01<
                                                                         ; <01<
          ; Reset mask value to that at the start of a line                <01<
        mov     al, sSrceStartMask                                       ; <01<
        mov     sSrceMask, al                                            ; <01<
                                                                         ; <01<
          ; Move up by one line                                            <01<
        mov     ax, sCurrentY                   ; Fetch source current Y   <01<
        dec     ax                                                       ; <01<
        mov     sCurrentY, ax                   ; Move up by one line      <01<
                                                                         ; <01<
                                                                         ; <01<
                                                                         ; <01<
          ; Branch depending upon the source type                          <01<
        cmp     sSrceIsScreen, TRUE                                      ; <01<
        je      NextScreenLine                                           ; <01<
                                                                         ; <01<
                                                                         ; <01<
                                                                         ; <01<
          ; Deal with next line in a PC bitmap                             <01<
NextPCLine:                                                              ; <01<
        mov     ax, sLineStartOffset    ; Take offset of start of this line<01<
        sub     ax, sbmWidthBytes       ; Offset of previous line          <01<
        mov     sSrceOffset, ax         ; Save away                        <01<
        mov     sLineStartOffset,ax     ; Save offset of start of line     <01<
        jnc     ExitDoNormalEOLStuff    ; IF segment has changed           <01<
                                        ; THEN regenerate address          <01<
                                                                         ; <01<
                                                                         ; <01<
                                                                         ; <01<
          ; Generate a new segment and offset                              <01<
        push    di                                                       ; <01<
        push    es                                                       ; <01<
        les     di, lpPDevice           ; Get pointer to bitmap descriptor <01<
                                                                         ; <01<
          ; Move back one segment                                          <01<
        mov     ax, fs                                                   ; <01<
        sub     ax, es:[di].bmSegmentIndex                               ; <01<
        mov     fs, ax                                                   ; <01<
                                                                         ; <01<
          ; Generate new offset                                            <01<
        xor     ax, ax                  ; Set offset to zero               <01<
        sub     ax, es:[di].bmFillBytes ; Point to one byte AFTER last line<01<
        sub     ax, sbmWidthBytes       ; Point to start of previous line  <01<
        mov     sSrceOffset, ax         ; = offset from start of seg       <01<
        mov     sLineStartOffset, ax    ; Save offset of start of line     <01<
                                                                         ; <01<
        pop     es                                                       ; <01<
        pop     di                                                       ; <01<
                                                                         ; <01<
                                                                         ; <01<
        jmp     ExitDoNormalEOLStuff                                     ; <01<
                                                                         ; <01<
                                                                         ; <01<
                                                                         ; <01<
          ; Deal with next line in a screen bitmap                         <01<
NextScreenLine:                                                          ; <01<
          ; Assume the VRAM window register is set correctly               <01<
          ; Assume segment in fs is A000, (don't change it)                <01<
                                                                         ; <01<
          ; Set up various variables for next line                         <01<
        xor     ax, ax                                                   ; <01<
        mov     sSrceOffset, ax         ; Offset of first byte within line <01<
                                                                         ; <01<
                                                                         ; <01<
        push    ds                                                       ; <01<
        mov     ax, Seg MemRegBaseAddr          ; Get access to data segment
        mov     ds, ax                                                   ; <01<
        memregbase                              ; Get access to Eway       <01<
        waitshort                                                        ; <01<
                                                                         ; <01<
        mov     ax, DestX                       ; Fetch source X start     <01<
        memregwrite src_map.xcoord, ax                                   ; <01<
        mov     ax, sCurrentY                   ; Fetch current line       <01<
        memregwrite src_map.ycoord, ax                                   ; <01<
                                                                         ; <01<
        memregwrite dest_map.xcoord, 0          ; Blit into buffer         <01<
        memregwrite dest_map.ycoord, 0                                   ; <01<
                                                                         ; <01<
        memregwrite pixel_op, 028138000h        ; Copy line from screen    <01<
                                                                         ; <01<
                                                                         ; <01<
          ; NB. Wait until data is transfered before trying to use it      <01<
        waitshort                                                        ; <01<
        pop     ds                                                       ; <01<
                                                                         ; <01<
                                                                         ; <01<
ExitDoNormalEOLStuff:                                                    ; <01<
        pop     bx                                                       ; <01<
        pop     ax                                                       ; <01<
        ret


DNESEndOfBitmap:
        dec     dh                      ;signal end of bitmap
        ret
DoNormalEOLStuff    endp



public  StoreCountAndIndex
StoreCountAndIndex  proc near
        mov     al, cl
        call    pfnStorePixel1          ;store run length
        mov     al, dl
        call    pfnStorePixel1          ;store color index
        ret
StoreCountAndIndex  endp


cProc   EncodeRLE8, <NEAR, PUBLIC>
; Encode a bitmap into an 8bpp RLE
cBegin
        sub     bx, bx                  ;relative X position; initially = 0
        sub     cx, cx                  ;accumulate run length in cx

public  GPMainLoop
GPMainLoop:
        call    ReadPixel               ;get first index in new run
        mov     dl, al                  ;save it for later comparison in DL
        inc     bx                      ;update current X extent
        inc     cx                      ;update run length (now CX=1)
        cmp     bx, ExtX                ;end of scanline?
        jae     GPEndOfLine             ;yes, go finish current scanline

public  GPSubsequentPixel
GPSubsequentPixel:
        call    ReadPixel               ;get subsequent pixel
        cmp     al, dl                  ;are both pixels of same color?
        jne     GPAbsolute              ;no, may have to enter absolute mode
public  GPNextRun
GPNextRun:
        inc     cx                      ;update run length
        inc     bx                      ;update X extent
        cmp     bx, ExtX                ;be sure to test for end of scan BEFORE
        jae     GPEndOfLine             ; testing end of run
        cmp     cl, 0ffh                ;cl >= 2 at this point if not GPNextRun
        je      GPRunComplete
        jmp     short GPSubsequentPixel ;do next pixel

GPExitNode:
        jmp     GPDone

;At this point we decide whether to enter absolute mode or not.  If the pixel
;count in the current run is not equal to 1, just finish the current run and
;start a new one.  If the pixel count is equal to 1, make sure that there are
;at least 3 pixels left to be encoded in the current scanline.  If this is
;the case, enter absolute run mode, else finish the current scanline using
;run(s) of length one and/or two.  BX, the number of pixels fetched in the
;current scanline, is one behind.

public  GPAbsolute
GPAbsolute:
        cmp     cl, 1                   ;only one pixel of this color?
        jne     GPStoreCurrentRun       ;Y->enter abs mode N->complete run first
        push    bx                      ;in order to enter absolute mode we
        inc     bx                      ;need to make sure that there are at
        inc     bx                      ;three more pixels in the current
        cmp     bx, ExtX                ;scanline.  If not, finish the line
        pop     bx                      ;using runs of length 1 and 2
        jbe     GPEnterAbsolute
GPStoreCurrentRun:
        push    ax                      ;save latest color value
        call    StoreCountAndIndex      ;finish last run.  Trashes AL
        sub     cx, cx                  ;cx=0
        pop     ax                      ;restore current pixel
        mov     dl, al                  ;save current pixel
        jmp     short GPNextRun         ;next run: update X, and run length

public  GPEndOfLine
GPEndOfLine:
        call    DoNormalEOLStuff        ;check end of bmp, reset BX
        call    StoreCountAndIndex
GPEOL:
        sub     cx, cx
        sub     dl, dl
        call    StoreCountAndIndex      ;store EOL escape, init CX for next run
        or      dh, dh                  ;end of bitmap?
        jz      GPMainLoop              ;nope, keep going

public  GPEndOfBitmap
GPEndOfBitmap:
        call    pfnStorePixel1          ;write end of bitmap escape, AL=0 here
        inc     ax
        call    pfnStorePixel1
        jmp     short GPDone            ;and exit! We're done

public  GPRunComplete
GPRunComplete:
        call    StoreCountAndIndex      ;pixel value in dl, rep-count in cl
        sub     cx, cx                  ;CX=0 reset run length
        jmp     short GPMainLoop        ;back into main loop for next run

public  GPEnterAbsolute
GPEnterAbsolute:                        ;cl=1, al=2nd pixel, dl=first pixel
        mov     dh, al                  ;save 2nd pixel in DH
        sub     al, al                  ;al=0: 1st part of Abs mode escape
        call    pfnStorePixel1          ;can always store that
        mov     lpPrevDest.off, di      ;this is where we need to put the count
        mov     lpPrevDest.sel, es
        call    pfnStorePixel1          ;now: ES:DI --> absolute indices
        mov     al, dh                  ;AL=2nd pixel
        mov     dh, dl                  ;store first absolute pixel now (in DH)
        dec     cx                      ;prepare for loop (cx=0 now); we're one

public  GPAAbsoluteModeLoop
GPAAbsoluteModeLoop:                    ;pixel behind in this loop
        xchg    al, dh                  ;put most recent pixel in DH
        call    pfnStorePixel1          ;store second most recent pixel (in AL)
        inc     bx                      ;update current X position
        inc     cx                      ;update abs. pixel count
        cmp     bx, ExtX                ;EOL?
        jae     GPAEndOfLine            ;we've hit the end of the scanline
        cmp     cl, 0feh                ;is this run full?
        je      GPARunComplete          ;yes, go finish it up
        call    ReadPixel               ;get next pixel into AL
        cmp     al, dh                  ;are these two pixels of diff. color?
        jne     GPAAbsoluteModeLoop     ;yes, continue absolute mode
        cmp     cl, 2                   ;an absolute run is at least length=3
        jbe     GPAAbsoluteModeLoop

        call    pfnStorePixel2          ;nope, exit abs mode al=dh; store count
        mov     cl, 2                   ;already have two pixels of that color
        mov     dl, dh                  ;be consistent with normal run mode
        inc     bx                      ;update X position
        cmp     bx, ExtX                ;are we at the end of a line?
        jae     GPEndOfLine             ;do EOL stuff, back into GPMainLoop
        jmp     GPSubsequentPixel       ;enter normal run mode

public  GPARunComplete
GPARunComplete:
        mov     al, dh                  ;make sure we store the last pixel too
        call    pfnStorePixel1
        inc     cx                      ;CL=0ffh now if !EOS
        call    pfnStorePixel2
        sub     cx, cx
GPMainLoopNode:
        jmp     GPMainLoop              ;now it's time to start a new run

public  GPAEndOfLine
GPAEndOfLine:
        mov     dl, dh                  ;save current pixel value in DL
        call    DoNormalEOLStuff        ;update line count; BX=0, trashes DH
        mov     al, dl                  ;store last pixel in abs run
        call    pfnStorePixel1
        inc     cx                      ;update counter
        call    pfnStorePixel2          ;insert abs run length in last run
        jmp     short GPEOL

public  GPDone
GPDone:
cEnd

;******************************************************************************
;******************************************************************************
;The following routines deal with decoding a RLE bitmap
;******************************************************************************
;******************************************************************************

ReadRLE proc near
        lodsb
        or      si, si
        jz      RRUpdateSegment
        ret
RRUpdateSegment:
        mov     si, ds
        add     si, __AHIncr
        mov     ds, si
        sub     si, si
        ret
ReadRLE endp

cProc   VerifyDestAndCnt, <NEAR, PUBLIC>
cBegin
        jcxz    VCDExit                 ;first verify dest coordinates and cnt
        mov     si, wScreenCurrentY     ;SI: current Y position
        cmp     si, LocalClipRect.top
        jl      VCDExit
        cmp     si, LocalClipRect.bottom
        jge     VCDExit
        clc
        ret
VCDExit:
        stc
cEnd

cProc   BmpComputeY, <NEAR, PUBLIC>
cBegin
        inc     si                      ;SI: previous scanline
        cmp     si, wLastY
        jne     BCYCheckIfDeltaX

        dec     wLastY
        sub     di, wBytesScan          ;ES:DI-->start of dest scanline
        ret

BCYCheckIfDeltaX:
        dec     si                      ;SI: current Y position
        mov     ax, wScansLeft          ;if the two are equal then ES has just
        cmp     ax, wScansSeg           ; been bumped down to the prev. sel.
        je      BCYComputeTheHardWay    ; and needs to be re-computed
        inc     wScansLeft              ;assume we are--make up for prev. dec
        cmp     si, wLastY              ;are we still in the same scanline?
        je      BCYDone                 ;yes.  No need to recompute ES:DI
BCYComputeTheHardWay:
        mov     wLastY, si
        sub     dx, dx                  ;for divide
        mov     ax, si
        div     wScansSeg               ;AX: # of segments to advance
        mov     si, dx                  ;SI: # of scanlines to advance
        inc     dx                      ;DX: # of scans left in segment
        mov     wScansLeft, dx          ;save # of scans left locally for later
        mov     di, wSegmentIndex
        mul     di                      ;AX: selector offset from top of bmp
        add     ax, lpBmpBits.sel
        mov     es, ax
        mov     ax, si
        mul     wBytesScan
        mov     di, ax
        add     di, lpBmpBits.off       ;ES:DI-->beginning of dest scanline
BCYDone:
cEnd

cProc   PreviousSegment, <NEAR, PUBLIC>
cBegin
        mov     ax, wScansSeg           ;first reset the scans left counter
        mov     wScansLeft, ax
        mov     ax, es                  ;now bump ES one selector down
        sub     ax, wSegmentIndex
        mov     es, ax
        sub     di, di                  ;finally reset DI and skip over the
        sub     di, wFillBytes          ; fill bytes
cEnd

cProc   DumpToBmp8, <NEAR, PUBLIC>, <si>
cBegin
        cCall   VerifyDestAndCnt        ;first verify dest coordinates and cnt
        jc      DB8Exit
        cCall   BmpComputeY             ;makes ES:DI-->start of dest scanline
        mov     dx, di                  ;save DI in DX
        add     di, wScreenCurrentX     ;ES:DI-->where to put pixels
        mov     si, wStackTop
        dec     si
        dec     si                      ;SS:SI-->accumulated pixels
        shr     cx, 1                   ;sets carry if CX was odd
        jcxz    DB8DoRemainder
DB8PixelTransferLoop:
        std                             ;want to decrement SI
        lods    word ptr ss:[si]        ;fetch 2 source pixels
        cld                             ;want to increment DI
        stosw                           ;save the two pixels
        loop    DB8PixelTransferLoop

DB8DoRemainder:
        jnc     DB8TransferDone
        lods    word ptr ss:[si]        ;AL: last pixel to store
        stosb                           ;put it into the bitmap

DB8TransferDone:
        mov     di, dx                  ;restore initial DI
        dec     wScansLeft              ;one more scan done in this segment
        jnz     DB8Exit                 ;it wasn't the last scan

        cCall   PreviousSegment
DB8Exit:
cEnd

cProc   DumpToBmp4, <NEAR, PUBLIC>, <si>
cBegin
        cCall   VerifyDestAndCnt
        jc      DB4Exit
        cCall   BmpComputeY
        mov     si, wStackTop
        dec     si
        dec     si                      ;SS:SI-->accumulated pixels on stack
        push    di                      ;save offset to start of scanline
        mov     ax, wScreenCurrentX
        shr     ax, 1
        jnc     DB4EvenStart
        add     di, ax                  ;ES:DI-->1st byte of destination
        std                             ;decrement SI
        lods    word ptr ss:[si]        ;AL: 1st pixel, AH: 2nd pixel
        mov     dl, es:[di]             ;load existing pixels
        and     dl, 0f0h                ;get rid of 2nd pixel in dest
        or      al, dl                  ;merge the two pixels
        cld                             ;increment DI
        stosb                           ;store the new pixel
        dec     cx                      ;account for the pixel just saved
        jcxz    DB4Done                 ;if no pixels left, exit
        shr     cx, 1                   ;do 2 pixels at a time in main loop
        rcl     dh, 1                   ;if CX was odd, set D0 bit in DH
        jcxz    DB4OddDoRemainder

DB4OddPixelSaveLoop:
        shl     ah, 4                   ;this is the 1st pixel in next byte
        mov     dl, ah
        std                             ;decrement SI
        lods    word ptr ss:[si]        ;AL: 1st pixel, AH: 2nd pixel
        or      al, dl                  ;merge the two pixels
        cld                             ;increment DI
        stosb                           ;store the new pixel
        loop    DB4OddPixelSaveLoop

DB4OddDoRemainder:
        test    dh, 01h                 ;was count odd?
        jz      DB4Done                 ;no.  We're done
        shl     ah, 4
        mov     al, es:[di]
        and     al, 0fh                 ;keep 2nd pixel of destination
        or      al, ah
        stosb
        jmp     short DB4Done

DB4EvenStart:
        add     di, ax                  ;ES:DI-->1st byte of destination
        shr     cx, 1                   ;do 2 pixels at a time in main loop
        rcl     dh, 1                   ;if CX was odd, set D0 bit in DH
        jcxz    DB4EvenDoRemainder

DB4EvenPixelSaveLoop:
        std                             ;decrement SI
        lods    word ptr ss:[si]        ;AL: 1st pixel, AH: 2nd pixel
        shl     al, 4                   ;put 1st pixel in high nibble
        or      al, ah                  ;pack both pixels into one byte
        cld                             ;increment DI
        stosb                           ;save the two pixels
        loop    DB4EvenPixelSaveLoop

DB4EvenDoRemainder:
        test    dh, 01h                 ;was count odd?
        jz      DB4Done                 ;no.  We're done
        std                             ;decrement SI
        lods    word ptr ss:[si]        ;AL: 1st pixel, AH: 2nd pixel
        shl     al, 4                   ;put 1st pixel in high nibble
        mov     ah, es:[di]             ;AH: current 2 dest. pixels
        and     ah, 0fh                 ;keep the 2nd pixel in dest
        or      al, ah
        stosb

DB4Done:
        pop     di
        cld
        dec     wScansLeft              ;one more scan done in this segment
        jnz     DB4Exit                 ;it wasn't the last scan
        cCall   PreviousSegment
DB4Exit:
cEnd

MonoPhaseTable  label   byte
        db      80h
        db      40h
        db      20h
        db      10h
        db      08h
        db      04h
        db      02h
        db      01h

MonoMaskTable   label   byte
        db      0
        db      080h
        db      0c0h
        db      0e0h
        db      0f0h
        db      0f8h
        db      0fch
        db      0feh

MonoShiftTable  label   byte
        db      0
        db      7
        db      6
        db      5
        db      4
        db      3
        db      2
        db      1

cProc   DumpToBmp1, <NEAR, PUBLIC>, <si>
cBegin
        cCall   VerifyDestAndCnt        ;make sure we're not clipped in Y
        jc      DB1Exit_10
        cCall   BmpComputeY             ;get ES:DI-->start of current scanline
        push    di                      ;save offset to start of scanline
        mov     ax, wScreenCurrentX     ;now compute byte offset and phase for
        mov     si, ax                  ; current X position, as well as first
        shr     ax, 3                   ; and last byte masks and shift count
        add     di, ax                  ;ES:DI-->1st byte of destination
        mov     ax, si
        and     si, 07h
        mov     dl, cs:[si].MonoPhaseTable
        mov     dh, cs:[si].MonoMaskTable
        mov     bFirstMask, dh
        add     ax, cx
        and     ax, 7
        mov     si, ax
        mov     al, cs:[si].MonoMaskTable
        not     al
        mov     bLastMask, al
        mov     al, cs:[si].MonoShiftTable
        mov     bLastShift, al
        mov     si, wStackTop
        dec     si
        dec     si                      ;SS:SI-->accumulated pixels
        sub     dh, dh                  ;accumulate pixels in DH
        std                             ;decrement SI
        cmp     dl, 080h                ;are we already phase aligned?
        je      DB1MainLoop             ;yes.  no need to mess with 1st byte

DB1FirstByteProc:
        lods    word ptr ss:[si]        ;AX: first two pixels
        shr     al, 1                   ;put color in carry
        rcl     dh, 1                   ;accumulate pixels in DH
        ror     dl, 1                   ;update current phase
        jc      DB1SaveFirstByte1
        dec     cx                      ;update pixel count
        jcxz    DB1SpecialLastPixelProc
        shr     ah, 1                   ;color of 2nd pixel in carry
        rcl     dh, 1                   ;accumulate in DH
        ror     dl, 1                   ;update phase
        jc      DB1SaveFirstByte2
        loop    DB1FirstByteProc

DB1SpecialLastPixelProc:
        mov     al, es:[di]
        mov     ah, al
        and     al, bFirstMask
        and     ah, bLastMask
        mov     cl, bLastShift
        shl     dh, cl
        or      al, ah
        or      al, dh
        stosb
        jmp     short DB1Exit

DB1Exit_10:
        jmp     short DB1Done

DB1SaveFirstByte1:
        mov     al, es:[di]
        and     al, bFirstMask
        or      al, dh
        jmp     short DB1FirstPixelEntry

DB1SaveFirstByte2:
        mov     al, es:[di]
        and     al, bFirstMask
        or      al, dh
        jmp     short DB1SecondPixelEntry

DB1MainLoop:
        lods    word ptr ss:[si]        ;next two pixels in AL and AH
        shr     al, 1                   ;put color in carry
        rcl     dh, 1                   ;accumulate pixels in DH
        ror     dl, 1                   ;update current phase
        jnc     DB1SecondPixel
        mov     al, dh
DB1FirstPixelEntry:
        cld                             ;increment DI
        stosb                           ;save pixels in AL
        std                             ;decrement SI
DB1SecondPixel:
        dec     cx                      ;update pixel count
        jcxz    DB1LastPixelProc        ;was this the last pixel?
        shr     ah, 1
        rcl     dh, 1
        ror     dl, 1
        jc      DB1SavePixels
        loop    DB1MainLoop

DB1LastPixelProc:
        cmp     dl, 080h                ;are there any pixels to save?
        je      DB1Exit                 ;no.
        mov     ah, es:[di]
        and     ah, bLastMask
        mov     cl, bLastShift
        jcxz    DB1IgnoreLastPixels
        shl     dh, cl
        or      dh, ah                  ;merge with pixels already there
DB1IgnoreLastPixels:
        mov     al, dh
        stosb
        jmp     short DB1Exit

DB1SavePixels:
        mov     al, dh                  ;copy Pixels into AL
DB1SecondPixelEntry:
        cld                             ;increment DI
        stosb                           ;save pixels in AL
        std                             ;decrement SI
        loop    DB1MainLoop             ;if CX becomes 0 now, no partial byte
DB1Exit:
        pop     di                      ;restore offset of start of scanline
        dec     wScansLeft              ;account for one more scanline done
        jnz     DB1Done                 ;if zero, bump down to prev selector
        cCall   PreviousSegment
DB1Done:
        cld                             ;count UP by default
cEnd



cProc   DumpToScreen, <NEAR, PUBLIC>, <si>                              ; <02<
cBegin                                                                  ; <02<
        push    bx                                                      ; <02<
        cCall   VerifyDestAndCnt        ;first verify dest coordinates and cnt
        jc      DSExit                  ;if Carry, nothing to draw
                                                                        ; <02<
Public DumpIt                                                           ; <02<
DumpIt:                                                                 ; <02<
        lgs     bx,fs:[MemRegBaseAddr]                                  ; <02<
        waitshort                                                       ; <02<
        mov     ax, wScreenCurrentX                                     ; <02<
        memregwrite dest_map.xcoord,ax                                  ; <02<
        memregwrite dest_map.ycoord,si          ; Set in VerifyDestAndCnt
        mov     ax, cx                          ; <03<                  ; <02<
        dec     ax                              ; <03< Pels to dump out ; <02<
        memregwrite dim1, ax                                            ; <02<
        memregwrite src_map,0                   ; From x=0 y=0          ; <02<
                                                                        ; <02<
        mov     ax, word ptr fs:[VramWindow]                            ; <02<
        mov     es, ax                                                  ; <02<
        mov     di,0                                                    ; <02<
                                                                        ; <02<
        mov     si, wStackTop           ;SS:SI-->pixels to send to board
        dec     si                                                      ; <02<
        dec     si                                                      ; <02<
        shr     cx, 1                   ;these two lines imply always   ; <02<
        adc     cx, 0                   ;have whole words ???????       ; <02<
                                                                        ; <02<
        cmp     fs:[BitsPixel],4        ;use 4bpp version if necessary  ; <02<
        je      DumpScreen4                                             ; <02<
                                                                        ; <02<
DumpScreen8:                                                            ; <02<
        std                             ;decrement SI                   ; <02<
        lods    word ptr ss:[si]        ;AL: 1st pixel, AH: 2nd pixel   ; <02<
        cld                             ;increment DI                   ; <02<
        stosw                           ;save the two pixels            ; <02<
        loop    DumpScreen8                                             ; <02<
        jmp     DumpScreenBlit                                          ; <02<
                                                                        ; <02<
Public DumpScreen4
DumpScreen4:                                                            ; <02<
        std                             ;decrement SI                   ; <02<
        lods    word ptr ss:[si]        ;AL: 1st pixel, AH: 2nd pixel   ; <02<
        shl     al, 4                   ;put 1st pixel in high nibble   ; <02<
        or      al, ah                  ;pack both pixels into one byte ; <02<
        cld                             ;increment DI                   ; <02<
        stosb                           ;save the two pixels            ; <02<
        loop    DumpScreen4                                             ; <02<
                                                                        ; <02<
DumpScreenBlit:                                                         ; <02<
                                                                        ; <02<
        mov     eax, 28318000h              ;blit from mapC to mapA     ; <02<
        or      eax, fs:[ScissorEnable]                                 ; <02<
        memregwrite pixel_op, eax           ;blit to correct place on screen
                                                                        ; <02<
DSExit:                                                                 ; <02<
        pop     bx                                                      ; <02<
cEnd                                                                    ; <02<




InitLocalXY proc near
        mov     ax, DestY               ;get the position where we'll start to
        add     ax, ExtY                ;draw. Start at bottom left hand corner
        dec     ax
        mov     wScreenCurrentY, ax     ;we'll change that variable a lot
        mov     ax, DestX               ;kept current for delta encoding
        mov     wScreenCurrentX, ax
        ret
InitLocalXY endp

;******************************Private*Routine*********************************
;This routine decodes an 8 bit/pixel RLE.  Translated pixels are accumulated
;on the stack.  The save routine specified in pfnDumpBuffer copies the
;pixels to the screen or to a bitmap.
;On Entry:  DS:SI-->RLEBits
;
;Calls:     pfnDumpBuffer to save accumulated pixels
;******************************************************************************

cProc   DecodeRLE8, <NEAR, PUBLIC>
cBegin
        lea     bx, bColorTable         ;now ss:bx --> DIB translate table
        mov     wStackTop, sp           ;save current SP
DecodeRLEMainLoop:
        sub     cx, cx                  ;accumulate length of scan in CX
DRLEDataLoop:
        sub     ah, ah
        cCall   ReadRLE                 ;AL: count or escape (0)
        or      al, al                  ;is it an escape?
        jz      DRLEMaybeEscape         ;yes, escape or absolute run

        mov     dh, al                  ;DH: run length
        cCall   ReadRLE                 ;AL: color index
        xlatb   ss:[bx]                 ;AL: index to use
        xchg    al, dh                  ;AX: count, DH: new color index
        test    cl, 1                   ;is there a leftover pixel in DL?
        jz      DRLEEvenCountStart      ;no. we're all set to go
        push    dx                      ;save prev. pixel and new pixel
        inc     cx                      ;add this pixel to total count
        dec     ax                      ;mark this pixel as already saved
        jz      DRLEDataLoop            ;if no pixel left to do, re-enter loop

DRLEEvenCountStart:
        mov     dl, dh                  ;copy pixel index into DL
        add     cx, ax                  ;update total pixel count
        shr     ax, 1                   ;determine # of WORDS to save
        jz      DRLEDataLoop            ;nothing left to do here
        xchg    ax, cx
DRLESaveRunDataLoop:
        push    dx                      ;save pixels on stack
        loop    DRLESaveRunDataLoop
        xchg    ax, cx
        jmp     short DRLEDataLoop

DRLEMaybeEscape:
        cCall   ReadRLE                 ;AL: type of escape
        cmp     al, 3                   ;is it an absolute run?
        jb      DRLEEscapeCode          ;no.

        mov     bCurrentCount, al       ;save current run length
        test    cl, 1                   ;leftover pixel in DL?
        jz      DRLEEvenAbsStart        ;no.  We're ready to go
        mov     dh, al                  ;save count in DH
        cCall   ReadRLE                 ;AL: next pixel
        xlatb   ss:[bx]                 ;convert it
        xchg    al, dh                  ;AX: count, DH: new pixel
        push    dx                      ;save new and remaining prev. pixel
        inc     cx                      ;update total pixel count
        dec     ax                      ;update run length (left to do count)
DRLEEvenAbsStart:
        add     cx, ax                  ;update total pixel count
        mov     ah, al                  ;AH: loop count
DRLESaveAbsDataLoop:
        cCall   ReadRLE                 ;AL: new pixel
        xlatb   ss:[bx]                 ;convert it
        mov     dl, al
        dec     ah
        jz      DRLESaveAbsDataDone
        cCall   ReadRLE
        xlatb   ss:[bx]
        mov     dh, al
        push    dx
        dec     ah
        jnz     DRLESaveAbsDataLoop

DRLESaveAbsDataDone:
        test    bCurrentCount, 1        ;are we WORD aligned?
        jz      DRLEDataLoop            ;yes
        cCall   ReadRLE                 ;force WORD alignment--read dummy byte
        jmp     short DRLEDataLoop

DRLEEscapeCode:
        jcxz    DRLEDoEscape            ;count==0 --> no need to save anything
        test    cl, 1                   ;is there one more pixel to be pushed?
        jz      DRLEPixelsCollected
        push    dx                      ;save last pixel
DRLEPixelsCollected:
        push    ax                      ;save escape type
        push    cx                      ;save accumulated pixel count
        cCall   pfnDumpBuffer           ;dump accumulated pixels to screen/bmp
        pop     cx
        pop     ax
        add     wScreenCurrentX, cx     ;update current X position
        mov     sp, wStackTop           ;restore stack ptr

DRLEDoEscape:
        or      al, al                  ;end of line?
        jz      DRLEEndOfLine
        cmp     al, 1                   ;end of bitmap?
        je      DRLEDone

        call    ReadRLE                 ;get delta X (unsigned)
        add     wScreenCurrentX, ax     ;update our X position
        call    ReadRLE                 ;get delta Y (unsigned)
        sub     wScreenCurrentY, ax     ;update Y. We're upside down because
        jmp     DecodeRLEMainLoop       ;of @#$%! PM

DRLEEndOfLine:
        mov     ax, DestX               ;kept current for delta encoding
        mov     wScreenCurrentX, ax
        dec     wScreenCurrentY         ;Update Y position as well!
        jmp     DecodeRLEMainLoop
DRLEDone:
cEnd


;******************************Private*Routine*********************************
;This routine decodes an 4 bit/pixel RLE.  Translated pixels are accumulated
;on the stack.  The save routine specified in pfnDumpBuffer copies the
;pixels to the screen or to a bitmap.
;On Entry:  DS:SI-->RLEBits
;
;Calls:     pfnDumpBuffer to save accumulated pixels
;******************************************************************************

cProc   DecodeRLE4, <NEAR, PUBLIC>
cBegin
        lea     bx, bColorTable         ;now ss:bx --> DIB translate table
        mov     wStackTop, sp           ;save current SP
DecodeRLE4MainLoop:
        sub     cx, cx                  ;accumulate length of scan in CX
DRLE4DataLoop:
        sub     ah, ah
        cCall   ReadRLE                 ;AL: count or escape (0)
        or      al, al                  ;is it an escape?
        jz      DRLE4MaybeEscape        ;yes, escape or absolute run

        mov     dh, al                  ;DH: run length
        cCall   ReadRLE                 ;AL: color indices
        mov     ah, al                  ;separate indices into AL and AH
        shr     ah, 4                   ;AH: first pixel
        and     al, 0fh                 ;AL: second pixel
        xlatb   ss:[bx]
        xchg    al, ah
        xlatb   ss:[bx]                 ;AL: first pixel, AH: second pixel
        test    cl, 1                   ;is there a leftover pixel in DL?
        jz      DRLE4EvenCountStart     ;no. we're all set to go
        xchg    al, dh                  ;AL: count, DH: first pixel
        push    dx                      ;save prev. pixel and new pixel
        mov     dl, ah                  ;DL: second pixel
        sub     ah, ah                  ;clear AH
        inc     cx                      ;add this pixel to total count
        dec     ax                      ;mark this pixel as already saved
        jz      DRLE4DataLoop           ;if no pixel left to do, re-enter loop
        jmp     short DRLE4SetupForLoop

DRLE4EvenCountStart:
        xchg    ax, dx                  ;DL 1st pixel, DH 2nd pixel
        mov     al, ah
        sub     ah, ah                  ;AX: run length

DRLE4SetupForLoop:
        add     cx, ax                  ;update total pixel count
        shr     ax, 1                   ;determine # of WORDS to save
        jz      DRLE4DataLoop           ;nothing left to do here
        xchg    ax, cx
DRLE4SaveRunDataLoop:
        push    dx                      ;save pixels on stack
        loop    DRLE4SaveRunDataLoop
        xchg    ax, cx
        jmp     short DRLE4DataLoop

DRLE4MaybeEscape:
        cCall   ReadRLE                 ;AL: type of escape
        cmp     al, 3                   ;is it an absolute run?
        jb      DRLE4EscapeCode         ;no.

        mov     bCurrentCount, al       ;save current run length
        test    cl, 1                   ;leftover pixel in DL?
        jz      DRLE4EvenAbsStart       ;no.  We're ready to go
        add     cx, ax                  ;update total pixel count
        mov     ah, al                  ;AH: current loop counter
        cCall   ReadRLE                 ;AL: next pixel
        mov     dh, al                  ;separate indices into AL and DH
        shr     al, 4                   ;AL: first pixel
        and     dh, 0fh                 ;DH: second pixel
        xlatb   ss:[bx]
        xchg    al, dh
        xlatb   ss:[bx]                 ;DH: first pixel, AL: second pixel
        push    dx                      ;save new and remaining prev. pixel
        mov     dl, al                  ;now: most recent pixel in DL
        dec     ah                      ;update run length (left to do count)
        shr     ah, 1                   ;process pixels in sets of 2
DRLE4OddAbsLoop:
        cCall   ReadRLE                 ;AL: next pixel
        mov     dh, al                  ;separate indices into AL and DH
        shr     al, 4                   ;AL: first pixel
        and     dh, 0fh                 ;DH: second pixel
        xlatb   ss:[bx]
        xchg    al, dh
        xlatb   ss:[bx]                 ;DH: first pixel, AL: second pixel
        push    dx                      ;save new and remaining prev. pixel
        mov     dl, al                  ;now: most recent pixel in DL
        dec     ah                      ;update run length (left to do count)
        jnz     DRLE4OddAbsLoop
        jmp     short DRLE4SaveAbsDataDone

DRLE4EvenAbsStart:                      ;CX is even at this point
        add     cx, ax                  ;update total pixel count
        shr     al, 1                   ;divide run length by 2, round up if odd
        adc     al, 0
        mov     ah, al                  ;AH: loop count
DRLE4EvenAbsLoop:
        cCall   ReadRLE                 ;AL: new pixel
        mov     dh, al
        and     al, 0fh                 ;AL: 2nd index
        xlatb   ss:[bx]                 ;convert it
        shr     dh, 4                   ;DH: 1st index
        xchg    al, dh
        xlatb   ss:[bx]                 ;AL: 1st pixel, DH: 2nd pixel
        mov     dl, al                  ;DH: 1st pixel
        push    dx
        dec     ah
        jnz     DRLE4EvenAbsLoop

        test    cl, 1                   ;if CX is now odd, remove last pixel
        jz      DRLE4SaveAbsDataDone    ; from stack back into DL
        pop     dx

DRLE4SaveAbsDataDone:
        mov     al, bCurrentCount       ;are we WORD aligned?
        shr     al, 1
        adc     al, 0
        test    al, 1
        jz      DRLE4DataLoop_10        ;yes
        cCall   ReadRLE                 ;force WORD alignment--read dummy byte
DRLE4DataLoop_10:
        jmp     DRLE4DataLoop

DRLE4EscapeCode:
        jcxz    DRLE4DoEscape           ;count==0 --> no need to save anything
        test    cl, 1                   ;is there one more pixel to be pushed?
        jz      DRLE4PixelsCollected
        push    dx                      ;save last pixel
DRLE4PixelsCollected:
        push    ax                      ;save escape type
        push    cx                      ;save accumulated pixel count
        cCall   pfnDumpBuffer           ;dump accumulated pixels to screen/bmp
        pop     cx
        pop     ax
        add     wScreenCurrentX, cx     ;update current X position
        mov     sp, wStackTop           ;restore stack ptr

DRLE4DoEscape:
        or      al, al                  ;end of line?
        jz      DRLE4EndOfLine
        cmp     al, 1                   ;end of bitmap?
        je      DRLE4Done

        call    ReadRLE                 ;get delta X (unsigned)
        add     wScreenCurrentX, ax     ;update our X position
        call    ReadRLE                 ;get delta Y (unsigned)
        sub     wScreenCurrentY, ax     ;update Y. We're upside down because
        jmp     DecodeRLE4MainLoop      ;of @#$%! PM

DRLE4EndOfLine:
        mov     ax, DestX               ;kept current for delta encoding
        mov     wScreenCurrentX, ax
        dec     wScreenCurrentY         ;Update Y position as well!
        jmp     DecodeRLE4MainLoop

DRLE4Done:
cEnd

;******************************Private*Routine*********************************
;PhysicalRLE is called when we need to write to the screen.  This routine does
; - Setting/restoring the clipping rectangle
; - Calls DecodeRLE to do the actual work
;On entry: DS= Data
;******************************************************************************
public  PhysicalRLE
PhysicalRLE proc near
        call    InitLocalXY                                             ; <02<
        mov     ax,ds                   ;get access to our data segment ; <02<
        mov     fs,ax                   ;                               ; <02<
        mov     [ScissorEnable], 0      ;initialise scissor flag        ; <02<
        cmp     seg_lpClipRect, 0       ;we want to use the hardware scissors
        jz      NoClipRect              ;of the 8514 to do the clipping for us


          ; Set local copy of clip rect                                 ; <03<
        push    ds                      ; Save DS access                  <03<
                                                                        ; <03<
        lds     si, lpClipRect          ; ds:si -> global clip rect       <03<
                                                                        ; <03<
        push    ss                      ; es:di -> local clip rect        <03<
        pop     es                                                      ; <03<
        lea     di, LocalClipRect                                       ; <03<
                                                                        ; <03<
        mov     cx, 2                   ; Copy the clip rect              <03<
        rep     movsd                                                   ; <03<
                                                                        ; <03<
        pop     ds                      ; Restore ds access               <03<


        les     di, lpClipRect          ;if we didn't get a clip region, set
CallClipProc:                                                           ; <02<
        cCall   SetCardClip             ;corrupts ax,cx,si,dx,bx, needs fs=data
        jc      PhysicalRLEEnd          ;if CY -> zero visible region -> exit

ClipRectSet:
                                        ;we have done memregbase & waitshort
        memregwrite pi_map_index, mapc  ; Set up MapC to one line buffer
                                                                        ; <02<
        mov     eax, [VramBufferBase]                                   ; <02<
        memregwrite pi_map_base_ptr, eax                                ; <02<
                                                                        ; <02<
        memregwrite pi_map_width, max_width-1   ; Only using one line!  <P137<
                                                                        ; <02<
        memregwrite pi_map_height, 0    ;Height of 1                    ; <02<
        memregwrite Dim2, 0             ;Blit always 1 line             ; <02<
                                                                        ; <02<
        memregwrite mix.foreground, overpaint_mix                       ; <02<
                                                                        ; <02<
        mov     al, [CardBitsPixel]                                     ; <02<
        memregwrite pi_map_format, al   ; Screen bpp                    ; <02<
        or      al,motorola             ; Set window access to motorola ; <02<
        ioregwrite mem_access_mode,al   ; format                        ; <02<
                                                                        ; <02<
        ; Set VRAM window over buffered data                            ; <02<
        mov     al, byte ptr [VramBufferWindow]                         ; <02<
        ioregwrite pc_vram_indx, al                                     ; <02<
                                                                        ; <02<
        mov     ax, DIBSegOFFSET DumpToScreen                           ; <02<
        mov     pfnDumpBuffer, ax       ;unload pixels to the screen    ; <02<
        lds     si, lpRLEBits           ;DS:SI --> RLE bitmap           ; <02<
        mov     bx, wRLEtype                                            ; <02<
        mov     ax, cs:[bx].DecodeFunction                              ; <02<
        call    ax                      ;go and do the work             ; <02<
                                                                        ; <02<
PhysicalRLEEnd:                                                         ; <02<
        mov     fs:[ScissorEnable], 0   ;re-initialise scissor flag     ; <02<
        ret                                                             ; <02<


NoClipRect:                                                             ; <03<
          ; Set local copy of clip rect to the screen                   ; <03<
        xor     ax, ax                                                  ; <03<
        mov     LocalClipRect.top, ax                                   ; <03<
        mov     LocalClipRect.left, ax                                  ; <03<
        mov     ax, fs:[ScreenWidth]                                    ; <03<
        mov     LocalClipRect.right, ax                                 ; <03<
        mov     ax, fs:[ScreenHeight]                                   ; <03<
        mov     LocalClipRect.bottom, ax                                ; <03<
        jmp     ClipRectSet                                             ; <03<


PhysicalRLE endp                                                        ; <02<

;******************************************************************************
;******************************************************************************
;This are the routines needed to do 4 bit per pixel RLE encoding.
;
;******************************************************************************
;******************************************************************************

cProc   StoreCountAndIndex4, <NEAR, PUBLIC>
cBegin
        mov     al, cl
        call    pfnStorePixel1          ;store run length
        mov     al, ch
        test    cl, 1                   ;are pixels in CH already alligned
        jnz     SCIPixelsAlligned
        ror     al, 4                   ;transpose pixels order
SCIPixelsAlligned:
        call    pfnStorePixel1          ;store both color indices
cEnd



cProc   ReadPixel4, <NEAR, PUBLIC>, <bx>
cBegin
        call    ReadPixel
        lea     bx, bColorTable
        xlatb   ss:[bx]                 ;GDI provides 256->16 color xlate table
cEnd



;******************************Private*Routine*********************************
;This is the 4 bit/pixel RLE encoding routine.
;On entry: es:di lpPDevice == Screen (will not be needed any more)
;No clipping rectangle is used for getting a RLE.  ROP2 is ignored
;******************************************************************************

cProc   EncodeRLE4, <NEAR, PUBLIC>
; Encode a bitmap into an 4bpp RLE
cBegin
        sub     bx, bx                  ;relative X position; initially = 0
        sub     cx, cx                  ;accumulate run length in cx

public  GP4MainLoop
GP4MainLoop:                            ;here we start a new run (CL=0)
        call    ReadPixel4              ;get first index in new run
GPFetch2ndPixel:
        mov     ch, al                  ;store new pixel in low nibble of CH
        inc     bx                      ;update current X extent
        inc     cx                      ;update run length (now CL=1)
        cmp     bx, ExtX                ;end of scanline?
        jae     GP4EndOfLine            ;yes, go finish current scanline
        call    ReadPixel4              ;get second pixel (-> high nibble)
        shl     al, 4                   ;put the second pixel in the high
        or      ch, al                  ;nibble of CH
        inc     bx                      ;update current X extent
        inc     cx                      ;update run length (now CL=2)
        cmp     bx, ExtX                ;end of scanline?
        jae     GP4EndOfLine            ;yes, go finish current scanline

public  GP4SubsequentPixel
GP4SubsequentPixel:
        call    ReadPixel4              ;get subsequent pixel (low nibble AL)
        mov     dl, ch                  ;now: AL Nth pixel
        and     dl, 0fh                 ;DL N-2nd pixel
        cmp     al, dl                  ;are both pixels of same color?
        jne     GP4Absolute             ;no, may have to enter absolute mode

        ror     ch, 4                   ;transpose order of pixels
        inc     cx                      ;update run length
        inc     bx                      ;update X extent
        cmp     bx, ExtX
        jae     GP4EndOfLine            ;be sure to test EOL BEFORE end of run
        cmp     cl, 0ffh                ;CL >= 2 at this point if not GPNextRun
        jb      GP4SubsequentPixel      ;do the next pixel

public  GP4RunComplete
GP4RunComplete:
        call    StoreCountAndIndex4     ;pixel value in CH, rep-count in CL
        sub     cx, cx                  ;CL=0 reset run length
        jmp     short GP4MainLoop       ;back into main loop for next run

public  GP4EndOfLine
GP4EndOfLine:
        cmp     cl, 1
        jne     GP4PixelsLinedUp
        ror     ch, 4
GP4PixelsLinedUp:
        call    StoreCountAndIndex4     ;store this run's count and pixels
GP4EOL:
        call    DoNormalEOLStuff        ;check end of bmp, reset BX
        sub     cx, cx                  ;reset run length
        call    StoreCountAndIndex4     ;store EOL escape, init CX for next run
        or      dh, dh                  ;end of bitmap?
        jz      GP4MainLoop             ;nope, keep going

public  GP4EndOfBitmap
GP4EndOfBitmap:
        call    pfnStorePixel1          ;write end of bitmap escape, AL=0 here
        inc     ax
        call    pfnStorePixel1
        jmp     GP4Done                 ;and exit! We're done

public  GP4Absolute
GP4Absolute:
        cmp     cl, 2                   ;only two pixels of this color?
        je      GP4EnterAbsolute        ;then enter absolute mode

public  GP4StoreCurrentRun
GP4StoreCurrentRun:                     ;AL: newest pixel (low nibble)
        push    ax                      ;save latest color value
        cCall   StoreCountAndIndex4     ;finish last run
        sub     cx, cx                  ;reset run length CL=0
        pop     ax                      ;restore current pixel
        jmp     short GPFetch2ndPixel

public  GPA4EndOfLineNode
GPA4EndOfLineNode:
        jmp     short GP4EndOfLine

public  GP4EnterAbsolute                ;CL better be 2 at this point
GP4EnterAbsolute:                       ;CL=2, AL=3rd pixel, CH=Pixels 2, 1
        mov     dh, al                  ;save 3rd pixel in DH
        sub     al, al                  ;AL=0: 1st part of Abs mode escape
        call    pfnStorePixel1          ;can always store that
        mov     lpPrevDest.off, di      ;this is where we need to put the count
        mov     lpPrevDest.sel, es      ;dummy store where abs count will go
        call    pfnStorePixel1          ;now: ES:DI --> absolute indices

        mov     al, ch                  ;we can store first 2 pixels now
        ror     al, 4                   ;transpose order of pixels
        cCall   pfnStorePixel1          ;store the first two pixels
        shl     al, 4
        or      al, dh                  ;AL: high: 2nd pixel, low: 3rd pixel
        mov     ch, al                  ;CH: high: 2nd pixel, low: 3rd pixel

public  GPA4AbsoluteModeLoop
GPA4AbsoluteModeLoop:                   ;count one pixel behind in this loop
        inc     cx                      ;update loop count CL >= 3 now
        inc     bx                      ;update X position
        cmp     bx, ExtX                ;end of scanline?
        jae     GPA4EndOfLine           ;then go finish this puppy off.
        cmp     cl, 0ffh                ;have we hit the end of this run?
        je      GPA4RunComplete         ;yes, store what we have left
        cCall   ReadPixel4              ;next pixel in al
        mov     ah, ch
        shr     ah, 4
        cmp     al, ah                  ;is the new pixel equal to the 2nd to
        je      GPAEndAbsolute          ;last one? If so, exit abs. mode
GPA4ResumeAbsolute:
        mov     ah, al                  ;save latest pixel in AH
        test    cl, 1                   ;is it time to store the pixels?
        jnz     GPANoStore              ;CL odd? --> yes, keep going
        mov     al, ch                  ;put the 2 pixels into AL
        cCall   pfnStorePixel1          ;go store the pixels
GPANoStore:
        shl     ch, 4                   ;update pixel register
        or      ch, ah                  ;put latest pixel into CH
        jmp     short GPA4AbsoluteModeLoop

public  GPAEndAbsolute
GPAEndAbsolute:

;At his point: AL: new pixel==high nibble of CH.  This means the high nibble
;has the latest pixel and the low nibble the 2nd to latest pixel.  This
;format is directly compatible to what is expected at GPSubsequent pixel.
;CL, the absolute run length count, is up to date at this point.  So is BX,
;the current X position.  But because of the need to back patch, both are by two
;ahead of what is already stored as an absolute run.  If CL has to be greater
;than 4 to guaranty an absolute run of length 3 or greater.  Since the pixels
;are compared before anything is written into the output data stream, it is
;never necessary to modify the destination pointer.

        cmp     cl, 5                   ;is back-patched run at least length 3?
        jb      GPA4ResumeAbsolute      ;no, keep going in abs mode loop
        sub     cl, 2                   ;back patch loop count
        cCall   pfnStorePixel2          ;insert modified absolute run count
        inc     cx                      ;check whether the number of pixels
        shr     cl, 1                   ;stored needs to be word alligned
        mov     al, cl
        inc     ax
        and     al, 0feh
        cmp     al, cl
        je      GPA4WordAlligned
        cCall   pfnStorePixel1
GPA4WordAlligned:
        mov     cl, 3
        inc     bx                      ;update X position
        cmp     bx, ExtX                ;are we at the end of a line?
        jae     GPA4EndOfLineNode       ;do EOL stuff, back into GPMainLoop
        jmp     GP4SubsequentPixel      ;enter normal run mode

public  GPA4EndOfLine
GPA4EndOfLine:

;If CL, the absolute run length, is even at this point, all but the last one
;or two pixels have been
;stored already.  If it is odd, the last pixel needs to be stored.  Lastly,
;the run length (in bytes) needs to be word alligned.

        cCall   pfnStorePixel2          ;insert absolute count
        mov     al, ch
        test    cl, 1                   ;have to store last pixel.  count odd?
        jz      GPA4PixelStored         ;no.  Skip pixel allignment
        shl     al, 4                   ;only one pixel to store
GPA4PixelStored:
        cCall   pfnStorePixel1          ;put it into the RLE bmp
        inc     cx                      ;now word allign the absolute run's
        shr     cl, 1                   ;length in bytes
        mov     al, cl
        inc     ax
        and     al, 0feh
        cmp     al, cl                  ;are we already word alligned?
        je      GP4EOLNode              ;yes, we're don with this run
        cCall   pfnStorePixel1          ;write a dummy pixel
GP4EOLNode:
        jmp     GP4EOL


public  GPA4RunComplete
GPA4RunComplete:

;0FFh pixels have been read from the source.  7Fh bytes have been written so
;far, and the last pixel is yet to be written, thus making the total number
;of bytes stored 80h, which is even.

        cCall   pfnStorePixel2          ;insert absolute count
        mov     al, ch
        shl     al, 4
        cCall   pfnStorePixel1          ;store last pixel
        sub     cx, cx
GP4MainLoopNode:
        jmp     GP4MainLoop             ;now it's time to start a new run

public  GP4Done
GP4Done:
cEnd



cProc           SetCardClip,<NEAR,PUBLIC>                               ; <02<
cBegin                                                                  ; <02<
        mov     bx, 0                      ;Initialise flag             ; <02<
        mov     ax, es:[di].left           ;Get left edge of scissor rect.
        cmp     ax, 0                      ;Compare with lh side of screen
        jg      short SC1                  ;                            ; <02<
        mov     ax, 0                      ;Maximise starting X coord.  ; <02<
        or      bx, 0001b                  ;Set to indicate lhs of clip = screen
                                           ;                            ; <02<
SC1:                                                                    ; <02<
        mov     cx, es:[di].right          ;Get right edge of scissor rect.
        cmp     cx, [ScreenWidth]          ;Compare with rhs of screen  ; <02<
        jl      short SC2                  ;                            ; <02<
        mov     cx, [ScreenWidth]          ;Minimise ending X coord.    ; <02<
        or      bx, 0010b                  ;Set to indicate rhs of clip = screen
                                           ;                            ; <02<
SC2:                                                                    ; <02<
        sub     cx, ax                     ;Is ending X <= starting X ? ; <02<
        jle     short SCBadExit            ;yes so get out setting carry flag
                                           ;                            ; <02<
        mov     si, es:[di].top            ;Get top edge of scissor rect.
        cmp     si, 0                      ;Compare with top of screen  ; <02<
        jg      short SC3                  ;                            ; <02<
        mov     si, 0                      ;Maximise starting Y coord.  ; <02<
        or      bx, 0100b                  ;Set to indicate top of clip = screen
                                           ;                            ; <02<
SC3:                                                                    ; <02<
        mov     dx, es:[di].bottom         ;Get bottom edge of scissor rect.
        cmp     dx, [ScreenHeight]         ;Compare with bottom of screen
        jl      short SC4                  ;                            ; <02<
        mov     dx, [ScreenHeight]         ;Minimise ending Y coord.    ; <02<
        or      bx, 1000b                  ;Set to indicate bot. of clip= screen
                                           ;                            ; <02<
SC4:                                                                    ; <02<
        sub     dx, si                     ;Is ending Y <= starting Y ? ; <02<
        jle     short SCBadExit            ;yes so get out setting carry flag

        memregbase                         ; <04<
        waitshort                          ;Wait for h/w not busy ; <02< <04<
        clc                                ; <04<

        cmp     bx, 0Fh                    ;Does clip rect = screen ?   ; <02<
        je      short SCExit               ;Yes so no need to set extra h/w clip
                                           ;                            ; <02<
        dec     cx                         ;Knock one off the X and Y extents
        dec     dx                         ;to keep Expressway happy.   ; <02<
                                           ;                            ; <02<
;<04<        memregbase                                                      ; <02<
;<04<        waitshort                          ;Wait for h/w not busy       ; <02<

        memregwrite  pi_map_index, maskmap ;Set to map D                ; <02<
        memregwrite  pi_map_base_ptr, 0    ;Don't need base address as no data
        memregwrite  mask_org.xcoord, ax   ;Set mask map X coord        ; <02<
        memregwrite  pi_map_width, cx      ;Set mask map width          ; <02<
        memregwrite  mask_org.ycoord, si   ;Set mask map Y coord        ; <02<
        memregwrite  pi_map_height, dx     ;Set mask map height         ; <02<
        mov     [ScissorEnable], boundary_enabled ;Set scissor flag (DWORD)
        clc                                ;Clear the carry flag        ; <02<
                                           ;                            ; <02<
        jmp     short SCExit               ;and return                  ; <02<
                                           ;                            ; <02<
SCBadExit:                                                              ; <02<
        stc                                ;set the carry flag for error
                                           ;                            ; <02<
SCExit:                                                                 ; <02<

cEnd




sEnd    DIBSeg
end