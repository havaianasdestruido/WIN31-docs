page 55,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: StrMem
;
; Entry Points: MemoryStrBlt
;
; Publics:
;
; Externals: None
;
; Local Routines: MSBDrawOpaqueRectangle
;                 MSBFillRectOneBit
;                 MSBFillRectFourBits
;                 MSBFillRectEightBits
;                 MSBMapColour               <P092<
;
; Programmer: P.R.Hardman
;
; Version: 2.02
;
; Date: 15 March 1990
;
; Change Activity:
;     <P092< PRH 12/7/90 Code altered to used passed colours for mono, and
;                       to approximate colours if not black & white
;     <P141< PRH 13/7/90 Point ES:EDI to .dfCharTable for GetStringxExtent
;    <jtg01< jtg 14/6/91 Made MSBMapColour a FAR function; also changed
;                        calls to FAR calls
;
;   <1BPP> 10/31/91 TA  Problem on TextOut to 1bpp bitmap. The subroutine
;                       MSBMapColour is used to convert FG or BG colour to
;                       00 or FF value. This subloutine uses AX register to
;                       pass the colour value, but cProc macro destroy the AX
;                       register at the entry point!
;   <MOH1210 12/10/91   Fix at MSBTiny for small rectangles. Write 3.1 problem
;
;******************************************************************************

.286                            ;make 16-bit segments
.xlist
include cmacros.inc
include xmac.inc
include xequ.inc
include xdata.inc
include xgdidefs.inc
.list


createSeg   _ETOCODE, tCode, word, public, CODE
sBegin  tCode

externNP        GetStringxExtent
externNP        AdapterStrBlt

assumes cs,tCode
assumes ds,Data

;******************************************************************************
;This routine exists so that we set up a stack frame which is correct for
;our common ExtTextOut stack frame.  It's never called but allows us to make
;references to stuff on the stack frame.
cProc   ExtTextOutDummy,<FAR>
.xlist
include textout.inc                     ;contains stack definitions
.list
cBegin  <nogen>
cEnd    <nogen>

.386                                    ;allow use of 80386 register set

page
;******************************************************************************
;
; Routine Name: MemoryStrBlt
;
; Routine Type: Public
;
; Purpose: This routine does a string blit to a bitmap in PC memory.
;          An approach is used which makes use of the adapter hardware to do
;          things such as colour expansion and clipping for us.
;          The method is:-
;          1) If we are asked to do draw the opaque rectangle the draw it
;             directly to the PC bitmap.
;          2) Calculate the smallest rectangle which will contain the string,
;             and compensate for negative origins if necessary.
;          3) See if this rectangle will fit in the buffer, and if not then
;             indicate banding and calculate the largest rectangle which will
;             fit. Adjust this rectangle to start on a byte boundary, and
;             calculate how many extra bytes are needed to get the Expressway
;             map to end on a doubleword boundary.
;          4) Blit the rectangle to the buffer
;          5) Call AdapterStrBlt to blit the string to the buffer
;          6) Blit the rectangle back to the PC bitmap
;          7) If banding is required then repeat steps 3-6 until all the string
;             has been blitted out.
;
; Variables: VramBufferBase
;            VramBufferWindow
;            WritEnable           <P092<
;
; Stack Variables: sPixelExt
;                  sPixelOrg
;                  sBlitExt
;                  sBlitOrg
;                  sScanLineAdder
;                  sPattyExt
;                  sBanding
;                  slpBitMap
;                  sWidthBytes
;                  sSegmentIndex
;                  sBitsPixel
;                  sOurClipRect
;                  sOurOpaqueRect
;                  sBackgroundColour
;                  sForegroundColour   <P092<
;
; Assumptions:
;
; Entry: ES:EDI -> FONTINFO data structure
;
;******************************************************************************


cProc   MemoryStrBlt,<NEAR,PUBLIC>

cBegin
        assumes ds,Data                 ;DS points to our data segment

;==============================================================================
; <P092< Part 0.5:
; <P092< Ensure that for a mono bitmap the colour indices are always '00' and
; <P092< 'FF'. If the indices are not already set to these values then the
; <P092< weighted average of the RGB corresponding to the passed index is used
; <P092< to set the index (FF if ave >= 128, 00 if ave < 128).
; <P092> We must combine the colour index with WriteEnable in order to ensure
; <P092> that everything works at 4bpp.

MSBVerifyIndices:
        cmp     sBitsPixel,0            ;<P092< are we at 1bpp?
        jne     short MSBTestOpaqueRect ;<P092< no, leave indices alone

        mov     ax,sForegroundColour    ;<P092< get the FG index
        or      al,al                   ;<P092< is the FG Black?
        jz      short MSBVITestBG       ;<P092< yes, check the BG
        cmp     WriteEnable,al          ;<P092< is the FG White?
        je      short MSBVITestBG       ;<P092< yes, check the BG
        cCall   <FAR PTR MSBMapColour>  ;<P092< map the FG colour;
                                        ;<jtg01< above call was NEAR
        mov     sForegroundColour,ax    ;<P092< and save the new index

MSBVITestBG:
        mov     ax,sBackgroundColour    ;<P092< get the BG index
        or      al,al                   ;<P092< is the BG Black?
        jz      short MSBTestOpaqueRect ;<P092< yes, then continue
        cmp     WriteEnable,al          ;<P092< is the BG White?
        je      short MSBTestOpaqueRect ;<P092< yes, then continue
        cCall   <FAR PTR MSBMapColour>  ;<P092< map the BG colour
                                        ;<jtg01< above call was NEAR
        mov     sBackgroundColour,ax    ;<P092< and save the new index

;==============================================================================
; Part 1:
; See if there is an Opaque Rectangle to draw, and if so then draw it directly
; to the PC memory bitmap. We must always check the count in case StrPrep
; found an error and turned off Options 2.
;

MSBTestOpaqueRect:
        test    Options,02h             ;do we need to draw an opaque rectangle?
        jz      short MSBDoneOpaque     ;no, we've done this bit

        cCall   MSBDrawOpaqueRectangle  ;else draw the rectangle

        cmp     Count,0                 ;is that all we have to do?
        je      MSBGoodExit             ;yes, get out now

        les     di,lpFont               ;reload ES:EDI
        and     Options.low_word,0fdh   ;clear Options 2 so AdapterStrBlt
                                        ;won't try to draw the opaque rectangle
MSBDoneOpaque:

;==============================================================================
; Part 2
; Make sure the y-extent is not bigger than 4096 - the biggest Eway can handle.
;

MSBCheckyExtent:
        cmp     sPattyExt,4096          ;is the y-extent too big for Eway?
        jg      MSBGoodExit             ;yes, get out now - I can't believe
                                        ;anyone really has a font that big!

;==============================================================================
; Part 3:
; Calculate the start address of the first scan line in the PC bitmap. We save
; the results of this calculation in slpBitMap for the blits to and from the
; PC bitmap. Then we set the DestyOrg - the offset from the first scan line -
; to zero for AdapterStrBlt.
;

MSBGetBitMapPointer:
        mov     ax,DestyOrg
        cmp     sSegmentIndex,0           ;is this a 'huge' bitmap?
        je      short MSBGetPointerOffset ;no, just get the offset

        xor     dx,dx                   ;(y-org / scanlines_per_segment)
        div     sScanSegment            ; = segment number of y-org
        mov     bx,dx                   ;save remainder (y-org_in_segment)
        mul     sSegmentIndex           ;get the segment address
        add     seg_slpBitMap,ax        ;increment segment pointer
        mov     ax,bx                   ;retrieve y-org_in_segment

MSBGetPointerOffset:
        mul     sWidthBytes             ;Yoffs = y-org_in_segment * WidthBytes
        add     off_slpBitMap,ax        ;increment pointer offset

        mov     DestyOrg,0              ;we've done with the real DestyOrg. Set
                                        ;it to zero, which is the offset into
                                        ;the rectangle we blit to VRAM


;==============================================================================
; Part 4:
; We now need to calculate the X coordinates of the minimum rectangle which
; will accomodate the string we have to draw, taking account of clipping and
; any possible negative x-origin (DestxOrg).
; The rectangle will be defined by 'pixel_origin' and 'pixel_extent'.
; 'Pixel_origin' will be set to the rightmost of the cliprect left edge and
; DestxOrg, 'pixel_extent' is set to the smaller of the string extent and
; the cliprect extent after these have been adjusted for the pixel_origin.
; DestxOrg is then adjusted for AdapterStrBlt so that it has the correct
; relationship to pixel_origin.
;

MSBGetMaxExtent:
        push    sBreakErr               ;we need to preserve this for the blit

        add     di,dfCharTable          ;<P141< ES:EDI -> FONTINFO.dfCharTable
        add     di,CharTableDelta       ;<P141< adjust DI for >64K/64K fonts

        cCall   GetStringxExtent        ;get the x-extent of the string to BX
        pop     sBreakErr
        or      bx,bx                   ;is the x-extent zero?
        jz      MSBGoodExit             ;yes, then there's nothing to draw

;-----------------------------------------------------------------------------
; Start by assuming that the string origin (DestxOrg) is within the cliprect.
; Then sPixelOrg = DestxOrg and we can set DestxOrg to 0 for AdapterStrBlt.
;
; BX = pixel_extent

MSBGetPixelCoords:
        mov     dx,DestxOrg             ;pixel_origin = DestxOrg
        mov     DestxOrg,0              ;set DestxOrg to zero for AdapterStrBlt
        mov     ax,dx                   ;copy pixel_origin to AX for the extent
                                        ;algorithm

        sub     ax,sOurClipRect.left    ;was DestxOrg inside the cliprect?
        jge     short MSBMinimiseExtent ;yes, then our assumption was right

        mov     DestxOrg,ax             ;DestxOrg will be calculated neg offset
        add     bx,ax                   ;shorten pixel extent by offset
        jle     MSBGoodExit             ;get out if extent now negative or zero
        mov     dx,sOurClipRect.left    ;set new pixel_origin

MSBMinimiseExtent:
        mov     sPixelOrg,dx            ;save the pixel_origin

        mov     ax,sOurClipRect.right
        sub     ax,dx                   ;clip_extent = clip.right - pixel_origin
        cmp     bx,ax                   ;is pixel_extent < clip_extent?
        jle     short MSBGotPixelCoords ;yes, then use pixel_extent as it is
        mov     bx,ax                   ;else use clip_extent

MSBGotPixelCoords:
        mov     sPixelExt,bx            ;save the pixel_extent


;******************************************************************************
; Code from here on will be part of a loop if banding is required.
;
; Part 5:
; We have the pixel extents and origins of the minimum rectangle we need
; to blit to the adapter. However, except for the eight bit per pixel case the
; origin and extent will not be byte aligned. As we can only move bytes to and
; from the adapter we will adjust 'pixel_origin' and 'pixel-extent' so as to
; get them onto byte boundaries, setting the cliprect left and right edges so
; that AdapterStrBlt will still only blit to the correct pixels.
; From now on we will need the X-coordinates in terms of bytes, so we convert
; them to 'blit-origin' and 'blit-extent'.
; We must then find out whether we need to band the blit so as not to overrun
; the VRAM buffer. If banding is required then we calculate the biggest
; rectangle that we can blit and adjust the cliprect right edge as before.
; The byte x-extent of the Expressway bitmap must fall on a doubleword
; boundary. Rather than add these bytes to the blit out and in we calculate an
; adder for each scan line to adjust the Expressway VRAM  address to the
; correct boundary.
;
; This part is special cased for each of the three pixel sizes. Part 5A
; caters for one bit per pixel, Part 5B for four bits per pixel, and Part 5C
; for eight bits per pixel.
;
; AX = old_pixel_extent (zero if not banding)
; BX = pixel_extent
; DX = pixel_origin = sPixelOrg
;

MSBBlitLoopStart:
        mov     sBanding,FALSE          ;assume we don't need to do banding

MSBSwitchOnBPP:
        cmp     sBitsPixel,0            ;are we one bit per pixel?
        je      MSBOneBPPAdjust

        cmp     sBitsPixel,2            ;are we four bits per pixel?
        je      short MSBFourBPPAdjust

;==============================================================================
; Part 5A
; Adjust to byte boundaries and do banding for the eight bit per pixel case.
; This algorithm is based on the assumption that we won't have to band, and
; therefore that case has the fast path.
;
; There is no adjustnment to do for this case, so just set the cliprect edges
; and get the scan line adder.
;
; BX = pixel_extent
; DX = pixel_origin = sPixelOrg
;

MSBEightBPPAdjust:
        mov     sBlitOrg,dx             ;save blit_origin

        mov     sOurClipRect.right,bx   ;clip.right = pixel_extent
        mov     sOurClipRect.left,0     ;clip.left = origin_offset = 0


        mov     ax,bx
        neg     ax                      ;calculate how many extra bytes we
        and     ax,3                    ;need to get a D/W boundary
        mov     sScanLineAdder,ax       ;and save it

        add     ax,bx                   ;get eway_extent in AX

;------------------------------------------------------------------------------
; Now perform the banding algorithm to get the blit extent for this blit.
;
; AX = eway_extent
; BX = blit_extent
; CX = scratch
; DX = scratch

        cmp     ax,4096                 ;is the extent too big for Eway?
        jle     short MSB8CheckFit      ;no, go to see if it fits the buffer

        mov     sBanding,TRUE           ;else we will have to band this blit
        mov     ax,4096                 ;set the Eway maximum extent
        mov     bx,ax                   ;blit_extent = eway_extent
        mov     sScanLineAdder,0
        mov     sOurClipRect.right,bx   ;set clip.right to new blit_extent

MSB8CheckFit:
        mul     sPattyExt               ;is (Y * X)  < 64K?
        jnc     short MSB8BlitFits      ;yes, we can use the extent as is

        mov     sBanding,TRUE           ;indicate we have to do banding
        mov     ax,0FFFFh
        xor     dx,dx                   ;DX:AX = 64K
        div     sPattyExt               ;eway_extent = (64K / Y) bytes
        mov     bx,ax                   ;blit_extent = eway_extent
        mov     sOurClipRect.right,bx   ;set clip.right to new blit_extent
        neg     ax                      ;calculate how many extra bytes we
        and     ax,3                    ;need to get a D/W boundary
        mov     sScanLineAdder,ax       ;and save it

MSB8BlitFits:
        mov     sBlitExt,bx             ;save blit_extent
        jmp     MSBBlitOut              ; and go on to do the blit

;==============================================================================
; Part 5B
; Adjust to byte boundaries and do banding for the four bits per pixel case.
; This algorithm is based on the assumption that we won't have to band, and
; therefore that case has the fast path.
;
; First adjust the origin and extent to byte boundaries and convert them to
; byte origin and extents for the blit.
;
; BX = pixel_extent
; DX = pixel_origin = sPixelOrg
;

MSBFourBPPAdjust:
        mov     ax,dx
        shr     dx,1                    ;compute blit_origin
        mov     sBlitOrg,dx             ;save blit_origin

        and     ax,1                    ;compute origin_offset
        add     DestxOrg,ax             ;adjust DestxOrg
        add     bx,ax                   ;adjust pixel_extent for the blit
        mov     sOurClipRect.right,bx   ;clip.right = pixel_extent
        mov     sOurClipRect.left,ax    ;clip.left = origin_offset


        add     bx,1                    ;compute blit_extent from pixel_extent
        shr     bx,1
        mov     ax,bx
        neg     ax                      ;calculate how many extra bytes we
        and     ax,3                    ;need to get a D/W boundary
        mov     sScanLineAdder,ax       ;and save it

        add     ax,bx                   ;get eway_extent in AX

;------------------------------------------------------------------------------
; Now perform the banding algorithm to get the blit extent for this blit.
;
; AX = eway_extent
; BX = blit_extent
; CX = scratch
; DX = scratch

        cmp     ax,2048                 ;is the extent too big for Eway?
        jle     short MSB4CheckFit      ;no, go to see if it fits the buffer

        mov     sBanding,TRUE           ;else we will have to band this blit
        mov     ax,2048                 ;set the Eway maximum extent
        mov     bx,ax                   ;blit_extent = eway_extent
        mov     sScanLineAdder,0
        mov     cx,bx
        shl     cx,1
        mov     sOurClipRect.right,cx   ;adjust clip.right for new blit_extent

MSB4CheckFit:
        mul     sPattyExt               ;is (Y * X)  < 64K?
        jnc     short MSB4BlitFits      ;yes, we can use the extent as is

        mov     sBanding,TRUE           ;indicate we have to do banding
        mov     ax,0FFFFh
        xor     dx,dx                   ;DX:AX = 64K
        div     sPattyExt               ;eway_extent = (64K / Y) bytes
        mov     bx,ax                   ;blit_extent = eway_extent
        mov     cx,ax
        shl     cx,1
        mov     sOurClipRect.right,cx   ;adjust clip.right for new blit_extent
        neg     ax                      ;calculate how many extra bytes we
        and     ax,3                    ;need to get a D/W boundary
        mov     sScanLineAdder,ax       ;and save it

MSB4BlitFits:
        mov     sBlitExt,bx             ;save blit_extent
        jmp     short MSBBlitOut        ; and go on to do the blit

;==============================================================================
; Part 5C
; Adjust to byte boundaries and do banding for the one bit per pixel case.
; This algorithm is based on the assumption that we won't have to band, and
; therefore that case has the fast path.
; We must also set the background and foreground colours to the Windows
; convention of '1' and '0' for AdapterStrBlt.
;
; First adjust the origin and extent to byte boundaries and convert them to
; byte origin and extents for the blit.
;
; BX = pixel_extent
; DX = pixel_origin = sPixelOrg
;

MSBOneBPPAdjust:
        mov     ax,dx
        shr     dx,3                    ;compute blit_origin
        mov     sBlitOrg,dx             ;save blit_origin

        and     ax,7                    ;compute origin_offset
        add     DestxOrg,ax             ;adjust DestxOrg
        add     bx,ax                   ;adjust pixel_extent for the blit
        mov     sOurClipRect.right,bx   ;clip.right = pixel_extent
        mov     sOurClipRect.left,ax    ;clip.left = origin_offset


        add     bx,7                    ;compute blit_extent from pixel_extent
        shr     bx,3
        mov     ax,bx
        neg     ax                      ;calculate how many extra bytes we
        and     ax,3                    ;need to get a D/W boundary
        mov     sScanLineAdder,ax       ;and save it

        add     ax,bx                   ;get eway_extent in AX

;------------------------------------------------------------------------------
; Now perform the banding algorithm to get the blit extent for this blit.
;
; AX = eway_extent
; BX = blit_extent
; CX = scratch
; DX = scratch

        cmp     ax,512                  ;is the extent too big for Eway?
        jle     short MSB1CheckFit      ;no, go to see if it fits the buffer

        mov     sBanding,TRUE           ;else we will have to band this blit
        mov     ax,512                  ;set the Eway maximum extent
        mov     bx,ax                   ;blit_extent = eway_extent
        mov     sScanLineAdder,0
        mov     cx,bx
        shl     cx,3
        mov     sOurClipRect.right,cx   ;adjust clip.right for new blit_extent

MSB1CheckFit:
        mul     sPattyExt               ;is (Y * X)  < 64K?
        jnc     short MSB1BlitFits      ;yes, we can use the extent as is

        mov     sBanding,TRUE           ;indicate we have to do banding
        mov     ax,0FFFFh
        xor     dx,dx                   ;DX:AX = 64K
        div     sPattyExt               ;eway_extent = (64K / Y) bytes
        mov     bx,ax                   ;blit_extent = eway_extent
        mov     cx,ax
        shl     cx,3
        mov     sOurClipRect.right,cx   ;adjust clip.right for new blit_extent
        neg     ax                      ;calculate how many extra bytes we
        and     ax,3                    ;need to get a D/W boundary
        mov     sScanLineAdder,ax       ;and save it

MSB1BlitFits:
        mov     sBlitExt,bx             ;save blit_extent

;==============================================================================
; Part 6:
; Set up the adapter for the blit out then do the blit. We move as much data as
; possible in doublewords, the rest being moved in bytes (REP takes care of
; CX=0 for us). We'll use FS instead of DS to save having to save/restore DS.
;

MSBBlitOut:
        memregbase                      ;load up GS:BX

        waitshort                       ;make sure the adapter isn't busy

        push    bx                      ;save BX for the adapter blit

        mov     al,VramBufferWindow     ;set the buffer window
        ioregwrite   pc_vram_indx,al

        mov     al,sBitsPixel           ;get our bits/pixel
        or      al,motorola             ;we want motorola format

        ioregwrite   mem_access_mode,al ;set the card memory access bits/pixel


        mov     es,VramWindow           ;ES:DI -> start of VRAM buffer
        xor     di,di

        lfs     si,slpBitMap            ;get start of first line of rectangle
        add     si,sBlitOrg             ;point to first byte of the blit rect
        add     si,sBlitExt             ;point to end of rectangle for the loop
        mov     dx,sPattyExt            ;get the line count
        mov     bx,sScanLineAdder       ;get the Eway address adder
        mov     ax,sWidthBytes          ;get bitmap line increment

MSBBOLoop:
        movzx   ecx,sBlitExt            ;get the byte count
        sub     si,cx                   ;point back to start of rectangle
        ror     ecx,2                   ;convert CX to d/w count
rep     movs    dword ptr [di],dword ptr fs:[si]  ;blit out the doublewords

        rol     ecx,2                   ;get the byte count back
rep     movs    byte ptr [di],byte ptr fs:[si]   ;blit out the bytes

        dec     dx                      ;have we done all the lines?
        jz      short MSBBODone         ;yes, then we've done the blit out

        add     di,bx                   ;bump Eway VRAM address
        add     si,ax                   ;add bitmap WidthBytes
        jc      short MSBBOHugeInc      ;update segment if overflow
        cmp     sSegmentEnd,si          ;is last byte of next line in bitmap?
        jae     short MSBBOLoop         ;yes, then blit it out

MSBBOHugeInc:
        mov     si,fs                   ;increment FS to next segment
        add     si,sSegmentIndex        ;(don't need SI any more)
        mov     fs,si                   ;set up selector
        mov     si,sBlitOrg             ;point to start of top line
        add     si,sBlitExt             ;point to end of rectangle for the loop
        jmp     short MSBBOLoop         ;and do next line

MSBBODone:                              ;the blit out is done
        pop     bx                      ;recover BX for the adapter

;==============================================================================
; Part 7:
; Set up the adapter map B for the string blit and then call AdapterStrBlt to
; blit the string onto Map C.

MSBInitialiseAdapter:
        waitshort                       ;check the adapter is not busy

        memregwrite  pi_map_index,mapb  ;we'll use Map B for the string blit

        mov     eax,VramBufferBase      ;set the map base address
        memregwrite  pi_map_base_ptr,eax

        mov     cl,sBitsPixel           ;get our bits/pixel
        mov     al,cl
        or      al,motorola             ;we want motorola format
        memregwrite  pi_map_format,al   ;set the map format

        mov     ax,sPattyExt            ;get the map height
        dec     ax
        memregwrite  pi_map_height,ax   ;set the map height for this blit

        mov     ax,sScanLineAdder       ;get the Eway address adder
        add     ax,sBlitExt             ;calculate actual map width in bytes
        shl     ax,3                    ;convert to pixels
        shr     ax,cl
        dec     ax                      ;adjust for Eway
        memregwrite  pi_map_width,ax    ;set the map width for this blit


        les     di,lpFont               ;restore ES:EDI for AdapterStrBlt

        cCall   AdapterStrBlt
        or      dx,dx                   ;is the return code non-zero?
        jnz     MSBExit                 ;yes, then the text blit failed

;==============================================================================
; Part 8:
; Blit the destination rectangle back into the PC bitmap - we need to set up
; the VRAM window in case the cache manager altered it.
; We'll use FS instead of DS to save having to save/restore DS.

MSBBlitIn:
        waitshort                       ;make sure the adapter isn't busy
        mov     al,VramBufferWindow     ;set the buffer window
        ioregwrite   pc_vram_indx,al

        mov     al,sBitsPixel           ;get our bits/pixel
        or      al,motorola             ;we want motorola format
        ioregwrite   mem_access_mode,al ;set the card memory access bits/pixel

        mov     fs,VramWindow           ;FS:SI -> start of VRAM buffer
        xor     si,si

        les     di,slpBitMap            ;get start of first line of rectangle
        add     di,sBlitOrg             ;point to first byte of the blit rect
        add     di,sBlitExt             ;point to end of rectangle for the loop
        mov     dx,sPattyExt            ;get the line count
        mov     bx,sScanLineAdder       ;get the Eway address adder
        mov     ax,sWidthBytes          ;make AX = bitmap line increment

MSBBILoop:
        movzx   ecx,sBlitExt            ;get the byte count
        sub     di,cx                   ;point back to start of rectangle
        ror     ecx,2                   ;convert CX to d/w count
rep     movs    dword ptr [di],dword ptr fs:[si]  ;blit in the doublewords

        rol     ecx,2                   ;get the byte count back
rep     movs    byte ptr [di],byte ptr fs:[si]   ;blit in the bytes

        dec     dx                      ;have we done all the lines?
        jz      short MSBBIDone         ;yes, then we've done the blit in

        add     si,bx                   ;bump Eway VRAM address
        add     di,ax                   ;increment the PC bitmap line address
        jc      short MSBBIHugeInc      ;update segment if overflow
        cmp     sSegmentEnd,di          ;is last byte of next line in bitmap?
        jae     short MSBBILoop         ;yes, then blit it out

MSBBIHugeInc:
        mov     di,es                   ;increment ES to next segment
        add     di,sSegmentIndex        ;(don't need DI any more)
        mov     es,di                   ;set up selector
        mov     di,sBlitOrg             ;point to start of top line
        add     di,sBlitExt             ;point to end of rectangle for the loop
        jmp     short MSBBILoop         ;and do next line

MSBBIDone:                              ;the blit in is done

;==============================================================================
; Part 9:
; If we are banding then we have to adjust the lpString parameter
; from AdapterStrBlt and go round again, otherwise we are done.
;

MSBTestForBanding:
        cmp     sBanding,FALSE          ;are we banding?
        je      short MSBGoodExit       ;no, then we've done

        dec     off_lpString
        mov     ax,DestxOrg
        sub     ax,sOurClipRect.left    ;subtract the last origin_offset

        mov     dx,sPixelOrg
        add     dx,ax                   ;adjust pixel_origin for the last blit
        mov     sPixelOrg,dx            ;save new pixel_origin

        mov     bx,sPixelExt
        sub     bx,ax                   ;adjust pixel_extent for the last blit
        mov     sPixelExt,bx            ;save new pixel_extent

        mov     DestxOrg,0              ;initial DestxOrg is zero
        jmp     MSBBlitLoopStart

;==============================================================================
; Exit points
;
MSBFontError:
        jmp     short MSBExit           ; and exit with return code from ASB

MSBGoodExit:
        xor     ax,ax                   ;set zero return code
        cwd

MSBExit:
cEnd


;******************************************************************************
;
; Routine Name: MSBDrawOpaqueRectangle
;
; Routine Type: Local
;
; Purpose: Draw the Opaqueing rectangle pointed to by OurOpaqueRect to the PC
;          memory bitmap. The three cases of 1-bit, 4-bit and 8-bit pixels are
;          handled separately.
;          All registers except DS, GS, FS are destroyed
;
; Variables:
;
; Stack Variables: sOurClipRect
;                  sSegmentIndex
;                  sWidthBytes
;                  sBitsPixel
;                  slpBitMap
;                  sBackgroundColour
;
; Assumptions: 1) Raster lines in the PC memory bitmap will never cross a 64K
;                 segment boundary.
;              2) We can do SEGMENT ARITHMETIC!!!!!
;
; Exit: All registers destroyed except DS, FS, GS.
;
;******************************************************************************

cProc MSBDrawOpaqueRectangle
cBegin


;------------------------------------------------------------------------------
; Generate a pointer to the rectangle to draw to in PC memory
; The segment 'arithmetic' we do here is allowable because Windows makes sure
; that the real segments are consecutive.
; We don't save ES:EDI as it is better to reload them in the main-line when
; they are required.

MSBDGetBitMapPointer:
        les     di,slpBitMap            ;we mustn't alter the bitmap pointer

        mov     ax,sOurOpaqueRect.top      ;get the y-origin
        cmp     sSegmentIndex,0            ;is this a 'huge' bitmap?
        je      short MSBDGetPointerOffset ;no, then just get the offset

        xor     dx,dx                   ;(y-org / scanlines_per_segment)
        div     sScanSegment            ; = segment number of y-org
        mov     bx,dx                   ;save remainder (y-org_in_segment)
        mul     sSegmentIndex           ;get the segment address
        mov     dx,es
        add     dx,ax
        mov     es,dx                   ;increment segment pointer
        mov     ax,bx                   ;retrieve y-org_in_segment

MSBDGetPointerOffset:
        mul     sWidthBytes             ;Yoffs = y-org_in_segment * WidthBytes
        add     di,ax                   ;increment pointer offset

        mov     si,sOurOpaqueRect.bottom  ;get line_count for blit loops

;------------------------------------------------------------------------------
; Call the appropriate routine to do the draw - either 1, 4 or 8 bits per pixel
; <P092< get bg colour before testing for 1bpp, which now needs the colour

        mov     ax,sBackgroundColour    ;get the background colour

        cmp     sBitsPixel,0            ;if bitmap is 1 bit per pixel
        je      MSBDFillRectOneBit      ; then do that

        cmp     sBitsPixel,2            ;if bitmap is 4 bits per pixel
        je      short MSBDFillRectFourBits  ; then do that

                                        ;else it's an eight bits per pixel
                                        ;bitmap

;==============================================================================
; Part 2C
; Fill the rectangle pointed to by OurOpaqueRect with the background colour at
; eight bits per pixel.
; First preprocess to align to byte boundaries and build masks for leading and
; trailing pixels.
;

MSBDFillRectEightBits:
        mov     ah,al                   ;fill the accumulator with the colour,
        mov     bx,ax
        shl     eax,16
        mov     ax,bx


        mov     cx,sOurOpaqueRect.left  ;get rectangle pixel_origin
        mov     sBlitOrg,cx             ;save byte_origin
        add     di,cx                   ;point to start of rectangle in X

        mov     bx,sOurOpaqueRect.right ;get rectangle pixel_extent
        add     di,bx                   ;adjust offset for the loop

        mov     dx,sWidthBytes          ;get bitmap width for loop

;------------------------------------------------------------------------------
; Now draw the opaque rectangle.
;
; EAX = colour
; BX  = pixel_count = byte_extent
; ECX = will be used for pixel count in the loop
; DX  = bitmap width
; SI  = line_count
; ES:DI -> bitmap

MSBD8Loop:
        sub     di,bx                   ;point back to the rectangle start

MSBD8ByteFill:
        movzx   ecx,bx                  ;refresh the main pixel count
        ror     ecx,2                   ;convert CX to doublewords
rep     stosd                           ;fill the doublewords if any
        rol     ecx,2                   ;recover byte count to CX
rep     stosb                           ;fill the bytes if any

MSBD8DoneLine:
        dec     si                      ;have we done all the lines?
        jz      MSBDDone                ;yes, then get out
        add     di,dx                   ;will next line cross segment boundary?
        jc      short MSBD8HugeInc      ;update segment if overflow
        cmp     sSegmentEnd,di          ;is last byte of next line in bitmap?
        jae     short MSBD8Loop         ;yes, then blit it out

MSBD8HugeInc:
        mov     di,es                   ;increment ES to next segment
        add     di,sSegmentIndex        ;(don't need DI any more)
        mov     es,di                   ;set up selector
        mov     di,sBlitOrg             ;point to start of top line
        add     di,bx                   ;point to end of rectangle for the blit
        jmp     short MSBD8Loop         ;and do next line


;==============================================================================
; Part 2B
; Fill the rectangle pointed to by OurOpaqueRect with the background colour at
; four bits per pixel.
; First preprocess to align to byte boundaries and build masks for leading and
; trailing pixels.
;

MSBDFillRectFourBits:
        mov     ah,al                   ;fill the accumulator with the colour,
        shl     ah,4
        or      al,ah                   ;now we've got two nibbles
        mov     ah,al                   ;now we've got four nibbles
        mov     bx,ax
        shl     eax,16
        mov     ax,bx                   ;now we've got eight nibbles


        mov     cx,sOurOpaqueRect.left  ;get rectangle pixel_origin
        mov     dx,cx
        shr     dx,1                    ;byte_origin = pixel_origin / 2
        mov     sBlitOrg,dx             ;save byte_origin
        add     di,dx                   ;point to start of rectangle in X

        mov     bx,sOurOpaqueRect.right ;get rectangle pixel_extent
        and     cx,1                    ;origin_offset = pixel_origin % 2
        add     bx,cx                   ;get pixel_count
        mov     sPixelExt,bx            ;save the pixel_count for the loop

        mov     dx,bx                   ;copy pixel_count
        add     dx,1
        shr     dx,1                    ;byte_extent = (pixel_count + 1) / 2
        mov     sBlitExt,dx             ;save byte_extent
        add     di,dx                   ;adjust offset for the loop

; BX = pixel_count
; CX = origin_offset

MSBD4TestLeading:
        xor     dx,dx                   ;set masks to zero
        cmp     cx,0                    ;is origin_offset = 0?
        je      short MSBD4TestTrailing ;yes, no need to make a leading colour
        mov     dl,0F0h                 ;make the leading mask
        mov     dh,al                   ;get the colour byte
        and     dh,0Fh                  ;make leading_colour
        sub     sPixelExt,2             ;adjust pixel_count to save doing it in
                                        ;the blit loop

MSBD4TestTrailing:
        and     bx,1                    ;are there any trailing pixels?
        jz      short MSBD4DoneMasks    ;no, get on with blit
        mov     bl,0Fh                  ;make the trailing_mask
        mov     bh,al                   ;get the colour byte
        and     bh,0F0h                 ;make the trailng_colour

MSBD4DoneMasks:

;------------------------------------------------------------------------------
; Now draw the opaque rectangle.
;
; EAX = colour
; BX  = trailing masks - colour in BH, mask in BL
; ECX = will be used for pixel count and work
; DX  = leading masks - colour in DH, mask in DL
; SI  = line_count
; ES:DI -> bitmap

MSBD4Loop:
        sub     di,sBlitExt             ;point back to the rectangle start
        cmp     dl,0                    ;are there any leading masks?
        je      short MSBD4ByteFill     ;no, just fill the bytes

MSBD4LeadingPixels:
        mov     cl,es:[di]              ;get the first byte
        and     cl,dl                   ;mask off bits to change
        or      cl,dh                   ;put the colour in
        mov     es:[di],cl              ;put the byte back
        inc     di                      ;point to the next byte - count is
                                        ;pre-decremented

MSBD4ByteFill:
        movzx   ecx,sPixelExt           ;refresh the main pixel count
        ror     ecx,3                   ;convert CX to doublewords
        jcxz    MSBD4NoDwords           ; MOH for safety
rep     stosd                           ;fill the doublewords if any ;

MSBD4NoDwords:
        rol     ecx,2                   ;recover byte count to CX
rep     stosb                           ;fill the bytes if any
        jecxz   short MSBD4DoneLine     ;if no bits left then we've done

MSBD4TrailingPixels:
        mov     cl,es:[di]              ;get the first byte
        and     cl,bl                   ;mask off bits to change
        or      cl,bh                   ;put the colour in
        mov     es:[di],cl              ;put the byte back
        inc     di                      ;point to the next byte

MSBD4DoneLine:
        dec     si                      ;have we done all the lines?
        jz      MSBDDone                ;yes, then get out
        add     di,sWidthBytes          ;will next line cross segment boundary?
        jc      short MSBD4HugeInc      ;update segment if overflow
        cmp     sSegmentEnd,di          ;is last byte of next line in bitmap?
        jae     short MSBD4Loop         ;yes, then blit it out

MSBD4HugeInc:
        mov     di,es                   ;increment ES to next segment
        add     di,sSegmentIndex        ;(don't need DI any more)
        mov     es,di                   ;set up selector
        mov     di,sBlitOrg             ;point to start of top line
        add     di,sBlitExt             ;point to end of rectangle for the blit
        jmp     short MSBD4Loop         ;and do next line



;==============================================================================
; Part 2C
; Fill the rectangle pointed to by OurOpaqueRect with the background colour
; at one bit per pixel.
; First preprocess to align to byte boundaries and build masks for leading and
; trailing pixels.
;

MSBDFillRectOneBit:
        mov     ah,al                   ;<P092< fill the accumulator with the
        shl     ah,4                    ;<P092< colour -- this may be a nibble
                                        ;<P092< or a byte
        or      al,ah                   ;<P092< now we've got two nibbles
        mov     ah,al                   ;<P092< now we've got four nibbles
        mov     bx,ax                   ;<P092<
        shl     eax,16                  ;<P092<
        mov     ax,bx                   ;<P092< now we've got eight nibbles

        mov     cx,sOurOpaqueRect.left  ;get rectangle pixel_origin
        mov     dx,cx
        shr     dx,3                    ;byte_origin = pixel_origin / 8
        mov     sBlitOrg,dx             ;save byte_origin
        add     di,dx                   ;point to start of rectangle in X

        mov     bx,sOurOpaqueRect.right ;get rectangle pixel_extent
        and     cx,7                    ;origin_offset = pixel_origin % 8
        add     bx,cx                   ;get pixel_count
        mov     sPixelExt,bx            ;save the pixel_count for the loop

        mov     dx,bx                   ;copy pixel_count
        add     dx,7
        shr     dx,3                    ;byte_extent = pixel_count / 8
        mov     sBlitExt,dx             ;save byte_extent
        add     di,dx                   ;adjust offset for the loop

; BX = pixel_count
; CX = origin_offset

MSBD1TestLeading:
;<P092< This algorithm has been changed as we need to use the colour (0 or F)
        xor     dx,dx                   ;set masks to zero
        cmp     cx,0                    ;is origin_offset = 0?
        je      short MSBD1TestTrailing ;yes, no need to make a leading mask
        mov     dl,0FFh                 ;<P092< set up a mask
        shr     dl,cl                   ;<P092<
        mov     dh,al                   ;<P092< get the colour byte
        and     dh,dl                   ;<P092< make leading_colour
        not     dl                      ;<P092< make leading_mask
        sub     sPixelExt,8             ;adjust pixel_count to save doing it in
                                        ;the blit loop

MSBD1TestTrailing:
        mov     cx,bx                   ;move pixel_count
        and     cx,7                    ;are there any trailing pixels?
        jz      short MSBD1DoneMasks    ;no, get on with blit - can't be tiny
        push    bx                      ;<P092< save original pixel_count
        mov     bl,0FFh                 ;<P092< set up a mask
        shr     bl,cl                   ;<P092<
        not     bl                      ;<P092<
        mov     bh,al                   ;<P092< get the colour byte
        and     bh,bl                   ;<P092< make trailing_colour
        not     bl                      ;<P092< make trailing_mask
        pop     cx                      ;<P092< recover pixel_count

MSBD1TestForTiny:
;Tiny = blit is wholly within one byte, and there are both trailing and
;leading pixels.
;<MOH1210 cmp     cx,6                    ;<P092<are there more than 6 pixels?
        or      dl, dl                  ;<MOH1210 Is there a leading mask
        jz      short MSBD1DoneMasks    ;<MOH1220 are there more than 7 pixels
        jg      short MSBD1DoneMasks    ;yes, its not a tiny blit
        or      dl,bl                   ;<P092<make combined leading mask
        not     dl                      ;<P092<
        mov     dh,ah                   ;<P092< get the colour byte
        and     dh,dl                   ;<P092< make leading_colour
        not     dl                      ;<P092< make leading_mask
        mov     sPixelExt,0             ;make sure the count is not negative

MSBD1DoneMasks:

;------------------------------------------------------------------------------
; Now draw the opaque rectangle.
;
; EAX = colour
; BX  = trailing masks - colour in BH, mask in BL  ;<P092<
; ECX = will be used for pixel count and work
; DX  = leading masks - colour in DH, mask in DL   ;<P092<
; SI  = line_count
; ES:DI -> bitmap

MSBD1Loop:
        sub     di,sBlitExt        ;<P092< point back to the rectangle start
        cmp     dl,0                    ;<P092< is there a leading_mask?
        je      short MSBD1ByteFill     ;no, just fill the bytes

MSBD1LeadingPixels:
        mov     cl,es:[di]              ;<P092< get the first byte
        and     cl,dl                   ;<P092< mask off bits to change
        or      cl,dh                   ;<P092< put the colour in
        mov     es:[di],cl              ;<P092< put the byte back
        inc     di                      ;point to the next byte - count is
                                        ;pre-decremented
MSBD1ByteFill:
        movzx   ecx,sPixelExt           ;refresh the main pixel count
        ror     ecx,5                   ;convert CX to doublewords
        jcxz    MSBD1NoDwords           ; MOH
rep     stosd                           ;fill the doublewords if any
MSBD1NoDwords:
        rol     ecx,2                   ;recover byte count to CX
        jcxz    MSBD1NoBytes            ; MOH
rep     stosb                           ;fill the bytes if any
MSBD1NoBytes:                           : MOH
        jecxz   short MSBD1DoneLine     ;if no bits left then we've done

MSBD1TrailingPixels:
        mov     cl,es:[di]              ;<P092< get the first byte
        and     cl,bl                   ;<P092< mask off bits to change
        or      cl,bh                   ;<P092< put the colour in
        mov     es:[di],cl              ;<P092< put the byte back
        inc     di                      ;point to the next byte

MSBD1DoneLine:
        dec     si                      ;have we done all the lines?
        jz      short MSBDDone          ;yes, then get out
        add     di,sWidthBytes          ;will next line cross segment boundary?
        jc      short MSBD1HugeInc      ;update segment if overflow
        cmp     sSegmentEnd,di          ;is last byte of next line in bitmap?
        jae     short MSBD1Loop         ;yes, then blit it out

MSBD1HugeInc:
        mov     di,es                   ;increment ES to next segment
        add     di,sSegmentIndex        ;(don't need DI any more)
        mov     es,di                   ;set up selector
        mov     di,sBlitOrg             ;point to start of top line
        add     di,sBlitExt     ;<P092<point to end of rectangle for the blit
        jmp     short MSBD1Loop         ;and do next line


;-----------------------------------------------------------------------------
; Return to the caller
;

MSBDDone:
cEnd

;******************************************************************************
;
; Routine Name: MSBMapColour     <P092< Routine added by PTR 00092
;
; Routine Type: Local
;
; Purpose: Map a colour index to black or white using the algorithm from the
;          DDK 'RGB - Logical Color Specification'. The weighted average of the
;          RGB corresponding to the passed index is computed.
;          (Average = ((5*G + 3*R + B) + 4) / 8). If the average is >= 128 then
;          the index is returned as FF, otherwise it is returned as 00. The
;          index is adjusted for the screen bpp as it may be used for text.
;
; Variables:
;
; Stack Variables:
;
; Assumptions:
;
; Exit: Colour index in AL
;
; Exit: Mapped colour index (00 or FF/0F) in AL
;
;******************************************************************************

;<1BPP> cProc MSBMapColour <FAR, PUBLIC>, <ds, bx, dx>   ;<jtg01< changed to FAR
;<1BPP> cBegin

public MSBMapColour                     ;<1BPP> cProc macro destry the contents
MSBMapColour proc far                   ;<1BPP> of AX register.
                                        ;<1BPP>
        push    bx                      ;<1BPP>
        push    dx                      ;<1BPP>

        assumes ds,Data                 ;DS points to our data segment

        sub     ah, ah                  ;convert byte index to word
        mov     bx, DataOFFSET Palette  ;get base of system palette
        add     bx, ax                  ;there are three bytes per entry
        add     bx, ax                  ;
        add     bx, ax                  ;entry = [(3 * index) + base]
        mov     ax, [bx]                ;AL = Red, AH = Green
        movzx   dx, [bx+2]              ;DX = 16-bit Blue


        movzx   bx,ah                   ;BX = 16-bit Green

        add     dx,bx                   ;DX = G + B
        shl     bx,2                    ;BX = 4*G
        add     dx,bx                   ;DX = 5*G + B

        xor     ah,ah                   ;AX = 16-bit Red
        add     dx,ax
        add     dx,ax
        add     dx,ax                   ;DX = 5*G + 3*R + B

        add     dx,4
        shr     dx,3                    ;DX = ((5*G + 3*R + B) + 4) >> 3

        xor     ax,ax                   ;set return index to zero
        cmp     dx,128                  ;is the weighted average < 128?
        jb      short MSBMCDone         ;yes, leave index at 00 (Black)
        mov     al,WriteEnable          ;else set White index (FF or 0F)

MSBMCDone:
;<1BPP> cEnd
        pop     dx                      ;<1BPP>
        pop     bx                      ;<1BPP>
                                        ;<1BPP>
        retf                            ;<1BPP>
                                        ;<1BPP>
MSBMapColour endp                       ;<1BPP>

sEnd    tCode
        end


