;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: BLTCALC.ASM                                                     ;
;                                                                        ;
;  Calculate Bitmap and Brush Parameters for Memory BLTs. The following  ;
;  routines are defined here:                                            ;
;                                                                        ;
;  BitBLTDummy()        - Dummy process to setup stack frame             ;
;  CalcMemoryDest()     - Destination calculations                       ;
;  CalcMemoryDest_1     - Dst calcs for 1BPP                             ;
;  CalcMemoryDest_4     - Dst calcs for 4BPP                             ;
;  CalcMemoryDest_8     - Dst calcs for 8BPP                             ;
;  CalcMemorySource()   - Source calculations                            ;
;  CalcMemorySource_1() - Src calcs for 1BPP                             ;
;  CalcMemorySource_4() - Src calcs for 4BPP                             ;
;  CalcMemorySource_8() - Src calcs for 8BPP                             ;
;  UpsideDownBLTSetup() - Src calcs for 8BPP                             ;
;  GetMemoryBrush()     - Determine brush style, colors etc.             ;
;------------------------------------------------------------------------;
;  04/03/91 - Fixed Bug in 8bpp Color Pattern - MAD                      ;
;  05/01/91 - Fixed Bug in 8bpp Hatch Pattern - MAD                      ;
;------------------------------------------------------------------------;
break_brush     equ     0
debug_ppnt      equ     0
fix_patterned	equ	0
page		,132
title		Calculate Bitmap and Brush Parameters for Memory BLTs
.286c
;
;
.xlist
include         debug.inc
include 	CMACROS.INC
include		GDIDEFS.INC
include 	TIGA.INC
include 	BITBLT.MAC
.list
;
;
sBegin		Code
assumes 	cs,Code
assumes 	ds,Data
;
;
externFP	GetHugeBitmapParams		;in strmem.ASM
;
;
sEnd		Code
;
;
sBegin		Code
assumes 	cs,Code
assumes 	ds,Data
;
;
cProc		BitBLTDummy,<FAR>
;
	include BITBLT.INC			;setup stack frame
;
cBegin		<nogen>
cEnd		<nogen>
;
;
subttl		Destination Calculations
page +
cProc		CalcMemoryDest,<NEAR,PUBLIC>
;
cBegin
	push	ds			;save DS --> Data
	lds	si,lpDstDev		;DS:SI --> destination
	assumes ds,nothing
	mov	al,DstColourFormat	;
	cmp	al,1			;do we want to setup a mono destination?
	jne	CMD4Plane		;nope, try 4 plane
	cCall	CalcMemoryDest_1	;go setup mono dest
	jmp	short CMDHugeBitmapHandling
;
CMD4Plane:
	cmp	al,4			;is it 4 plane?
	jne	CMD8Plane		;nope, try 8 plane
	call	far ptr CalcMemoryDest_4
	jmp	short CMDHugeBitmapHandling
;
CMD8Plane:
	call	far ptr CalcMemoryDest_8
;
public	CMDHugeBitmapHandling
CMDHugeBitmapHandling:
	mov	ax,DstyOrg		;
	xor	bx,bx			;assume we have a small bitmap
	mov	dx,bx			;
	mov	cx,[si+22]		;get huge bitmap flag

if	no_hard_inc
	mov	DstSegmentAdjust,cx
endif	;no_hard_inc

	jcxz	CMDGetStartingLine	;if small bitmap, continue
	call	GetHugeBitmapParams	;
;
CMDGetStartingLine:
	mov	DstScanlinesLeftInSeg,cx;save these returned values
	mov	DstScanlinesPerSeg,dx	;
	mov	dx,[si+6]		;get bytes per line
	mov	DstBytesPerLine,dx	;save this for later use
	mul	dx			;now AX has address of start of line
	mov	dx,[si+12]		;get to proper segment in bitmap
	add	dx,bx			;
	mov	seg_DstBitmapAddr,dx	;
	mov	di,[si+10]		;
	add	di,ax			;now DI points at start of first
					;line to do
	mov	off_DstBitmapAddr,di	;
;
public	CMDExit
CMDExit:
	pop	ds			;
cEnd
;
;
subttl		Calculate Destination Parameters for Monochrome Boards
page +
cProc		CalcMemoryDest_1,<NEAR,PUBLIC>
;
cBegin
;
;Entry:
;      DS:SI points to the destination's BITMAP data structure.
;
;Because we must reset the starting X-coordinate whenever we change segments
;in a huge bitmap, we should save the starting byte offset into the line of
;DstxOrg:
;
	assumes ds,nothing
	mov	ax,DstxOrg		;
	mov	dx,ax			;copy it for last byte calcs
	mov	cx,ax			;copy it for first byte mask calc
;
;Calculate the byte offset containing DstxOrg.
;
	shr	ax,3			;now CX has starting byte offset
	mov	DstxOrgByteOffset,ax	;
;
;Next, calculate the bit offset into the byte of the
;starting X-coordinate:
;
	and	cx,07h			;now AX has this value
	mov	byte ptr DstxOrgBitOffset,cl
					;save this for possible loop use
;
;Calculate the number of bits that we're going to draw in the first byte for
;inner loop determination:
;
	mov	di,8			;
	sub	di,cx			;now DI has this value
;
;Now, obtain the first byte mask:
;
	mov	al,0ffh 		;
	shr	al,cl			;now AL has the first byte mask
	mov	ah,al			;
	not	ah			;get it's inverse as a protect mask
	mov	DstFirstByteMask,ax	;and save it
;
public	CMDLastByteCalculations_1
CMDLastByteCalculations_1:
;
;We must now determine how many bytes there are in the inner loop (e.g. pixels
;that don't fall in the first or last bytes).  We must also determine the
;last byte mask and whether or not there is a last byte or inner loop.
;
;At this point:
;	DI has the number of significant pixels in the first byte.
;
;Now, get the number of bits into the last byte of the ending X-coordinate:
;
	add	dx,xExt 		;get ending X-coordinate
	dec	dx			;
	mov	bx,dx			;
	shr	bx,3			;now get ending X-coordinate byte offset
	mov	DstxEndByteOffset,bx	;save it for overlap BLTs
	and	dx,07h			;get ending-X bit offset
;
;Determine the last byte mask:
;
	inc	dx			;get nbr of bits into ending byte of
					;the ending X-coordinate
	mov	DstxEndBitOffset,dl	;save this for possible loop use
	mov	cl,8			;get a shift factor in CL
	sub	cl,dl			;
	mov	al,0ffh 		;
	shl	al,cl			;now AL has the ending X's bit mask
	mov	ah,al			;get its inverse for a protect mask
	not	ah			;
	mov	DstLastByteMask,ax	;and save it
;
;Determine whether there's a last byte:
;
	mov	cx,xExt 		;
	sub	cx,di			;subtract off nbr of pixels in 1st byte
	ja	CMDLastBytePresent_1	;if positive, there's a last byte
;
public	CMDOnlyFirstByte_1
CMDOnlyFirstByte_1:
;
;The subtraction of (xExt - Nbr of pixels in first byte) generated a number <=0.
;This means that there's no inner loop or last byte to process in the loop.
;Because of this, we must now obtain the last byte mask in order to AND it
;with the first byte mask to form a mask which will only encompass those
;pixels within the byte which are involved in the BLT (AL has the last byte
;mask):
;
	and	al,byte ptr DstFirstByteMask
	mov	ah,al			;
	not	ah			;get combined protect mask
	mov	DstFirstByteMask,ax	;and save the new mask
	xor	cx,cx			;set inner loop count to 0
	mov	DstLastByteMask,cx	;indicate no last byte to handle
	jmp	short CMDSaveInnerLoopCount_1
;
CMDLastBytePresent_1:
;
;We've determined that there's a last byte to be handled.
;
	sub	cx,dx			;now CX has inner loop pixel count
;
;CX is always guaranteed to be a multiple of 8 or 0. If it's 0, there's no
;inner loop, only a first and maybe a last byte. Calculate the number
;of byte in the inner loop by dividing by 8 pixels per byte:
;
	shr	cx,3			;get number of bytes in inner loop
;
CMDSaveInnerLoopCount_1:
	mov	InnerLoopCount,cx	;
;
public	CMDExit_1
CMDExit_1:
cEnd
sEnd		Code
;
;
subttl		Calculate Destination Parameters for 4 Plane Boards
page +
createSeg	_PLANE4,Plane4Seg,word,public,CODE
sBegin		Plane4Seg
assumes 	cs,Plane4Seg
assumes 	ds,nothing
;
;
cProc		CalcMemoryDest_4,<FAR,PUBLIC>
;
cBegin		<nogen>
;
;Entry:
;      DS:SI points to the destination's BITMAP data structure.
;
;Because we must reset the starting X-coordinate whenever we change segments
;in a huge bitmap, we should save the starting byte offset into the line of
;DstxOrg:
;
	mov	ax,DstxOrg		;
	mov	dx,ax			;get this for line increment calculation
	mov	cx,ax			;get this for nibble masks etc.
;
;Calculate the byte offset containing DstxOrg.
;
	shr	ax,1			;get starting byte offset from line
	mov	DstxOrgByteOffset,ax	;
;
;Next, calculate the nibble offset into the byte of the
;starting X-coordinate.  If we start on a byte boundry, we can combine the
;first byte into the inner loop.
;
	xor	di,di			;assume we can combine the first byte
	xor	ax,ax			;into the inner loop
	mov	bx,0f00fh		;
	and	cx,01h			;get nibble offset into byte of DstxOrg
					;(result will be 0 or 1)
	jcxz	CMDSaveMasks_4		;if we start on a byte boundry, continue
	not	bx			;this makes nibble mask = 0ff0h
	mov	ax,bx			;which happens to be OK for byte mask!
	inc	di			;only 1 pixel in the first byte
;
CMDSaveMasks_4:
	mov	DstFirstByteMask,ax	;
	mov	NibbleMask,bx		;
;
;Now it's time to get the last byte mask.
;
;At this point:
;	DX contains the DstxOrg.
;	DI contains the number of pixels in the first byte.
;
	mov	cx,xExt 		;
	add	dx,cx			;get ending X-coordinate + 1
	and	dx,01h			;get nbr of pixels into last byte
					;of ending X-coordinate
;
;If DX=0, it means that there's 2 pixels in the last byte.  If DX = 1, there's
;one pixel in the last byte.  If there are 2 pixels in the last byte, we
;combine the last byte into the inner loop.
;
	mov	bx,dx			;assume 2 pixels in the last byte
	jz	CMDSaveLastByteMask_4	;there are 2 pixels in the last byte
	mov	bx,0f00fh		;there's only 1 pixel in the last byte
;
CMDSaveLastByteMask_4:
	mov	DstLastByteMask,bx	;save the masks
;
;It is possible that there's only a first byte.  Determine whether this
;is the case or whether there's a last byte and/or inner loop.
;
;At this point:
;	CX contains the xExt.
;	DI contains the number of pixels in the first byte.
;
	sub	cx,di			;subtract off nbr of pixels in 1st byte
	ja	CMDLastBytePresent_4	;if positive, there's a last byte
;
CMDOnlyFirstByte_4:
;
;The subtraction of (xExt - Nbr of pixels in first byte) generated a number <=0.
;This means that there's no inner loop or last byte to process in the loop.  We
;therefore need to create a hybrid FirstByteMask by ANDing the first byte mask
;with the last byte mask (which is currently in BL):
;
	and	bl,byte ptr DstFirstByteMask
	mov	bh,bl			;
	not	bh			;make a combined protect mask
	mov	DstFirstByteMask,bx	;save the combined masks
	xor	cx,cx			;set inner loop count to 0 (see below)
	mov	DstLastByteMask,cx	;indicate no last byte handling
	jmp	short CMDCalcInnerLoopCount_4
;
CMDLastBytePresent_4:
;
;At this point:
;	DX contains 0 if there is we've combined the last byte into the inner
;	loop or 1 if we need to handle the last byte separately.
;
	sub	cx,dx			;now CX has inner loop pixel count
;
public	CMDCalcInnerLoopCount_4
CMDCalcInnerLoopCount_4:
;
;At this point, CX will contain the number of pixels left over after doing
;the first and last bytes.  This is guaranteed to be a multiple of 2 or 0.
;Calculate the number of bytes in our inner loop by dividing by 2:
;
	shr	cx,1			;get nbr of bytes in inner loop
	mov	InnerLoopCount,cx	;
;
public	CMDExit_4
CMDExit_4:
	retf				;
cEnd		<nogen>
sEnd		Plane4Seg
;
;
subttl		Calculate Destination Parameters for 8 Plane Boards
page +
createSeg	_PLANE8,Plane8Seg,word,public,CODE
sBegin		Plane8Seg
assumes 	cs,Plane8Seg
assumes 	ds,nothing
;
;
cProc		CalcMemoryDest_8,<FAR,PUBLIC>
;
cBegin		<nogen>
;
;Entry:
;      DS:SI points to the destination's BITMAP data structure.
;
	mov	ax,DstxOrg		;
	mov	DstxOrgByteOffset,ax	;just to be standard with 1 & 4
	mov	bx,xExt 		;
	mov	InnerLoopCount,bx	;just to be standard with 1 & 4
;
public	CMDExit_8
CMDExit_8:
	retf				;
cEnd		<nogen>
sEnd		Plane8Seg
;
;
subttl		Source Bitmap Calculations
page +
sBegin		Code
assumes 	cs,Code
assumes 	ds,Data
;
;
cProc		CalcMemorySource,<NEAR,PUBLIC>,<ds>
;
cBegin
;
;Entry:
;	DS --> Data.
;Exit:
;	DS --> Data.
;
	assumes ds,Data
	lds	si,lpSrcDev		;DS:SI --> source
	assumes ds,nothing
	mov	al,SrcColourFormat	;
	cmp	al,1			;do we want to setup a mono source?
	jne	CMS4Plane		;nope, try 4 plane
	cCall	CalcMemorySource_1	;go setup mono source
	jmp	short CMSHugeBitmapHandling
;
CMS4Plane:
	cmp	al,4			;is it 4 plane?
	jne	CMS8Plane		;nope, try 8 plane
	call	far ptr CalcMemorySource_4
	jmp	short CMSHugeBitmapHandling
;
CMS8Plane:
	call	far ptr CalcMemorySource_8
;
public	CMSHugeBitmapHandling
CMSHugeBitmapHandling:
	mov	ax,SrcyOrg		;
	xor	bx,bx			;assume we have a small bitmap
	mov	dx,bx			;
	mov	cx,[si+22]		;get huge bitmap flag

if	no_hard_inc
	mov	SrcSegmentAdjust,cx
endif	;no_hard_inc

	jcxz	CMSGetStartingLine	;if small bitmap, continue
	call	GetHugeBitmapParams	;
;
CMSGetStartingLine:
	mov	SrcScanlinesLeftInSeg,cx;save these returned values
	mov	SrcScanlinesPerSeg,dx	;
	mov	dx,[si+6]		;get bytes per line
	mov	SrcBytesPerLine,dx	;save it
	mul	dx			;now AX has address of start of line
	mov	dx,[si+12]		;get to proper segment in bitmap

	add	dx,bx			;
	mov	seg_SrcBitmapAddr,dx	;
	xor	di,di
	or	bx,bx			;start in first seg ?
	jnz	offset_right1		;no ? - then start off == 0
	mov	di,[si+10]		;
offset_right1:
	add	di,ax			;now DI points at start of first
					;line to do
	mov	off_SrcBitmapAddr,di	;
;
public	CMSExit
CMSExit:
cEnd
;
;
subttl		Calculate Source Parameters for Monochrome Boards
page +
cProc		CalcMemorySource_1,<NEAR,PUBLIC>
;
cBegin
;
;Entry:
;      DS:SI points to the source's BITMAP data structure.
;
;Since we've already calculated the inner loop count and masks for the
;destination, we don't have to do it for the source!
;
	assumes ds,nothing
	mov	ax,SrcxOrg		;
	mov	dx,ax			;copy it for last byte calc
	mov	cx,ax			;copy it for starting byte calc
;
;Calculate the byte offset containing SrcxOrg.
;
	shr	cx,3			;now CX has starting byte offset
	mov	SrcxOrgByteOffset,cx	;
;
;Next, calculate the bit offset into the byte of the starting X-coordinate:
;
	and	ax,07h			;now AX has this value
	mov	byte ptr SrcxOrgBitOffset,al
;
;Now, get the byte offset of the ending X-coordinate:
;
	add	dx,xExt 		;get ending X-coordinate
	dec	dx			;
	mov	ax,dx			;save this for bit shift calc
	shr	dx,3			;
	mov	SrcxEndByteOffset,dx	;save this in case of overlap BLTs
	and	al,07h			;get bit offset of ending X
	inc	al			;make this a count
	mov	SrcxEndBitOffset,al	;
;
public	CMSExit_1
CMSExit_1:
cEnd
sEnd		Code
;
;
subttl		Calculate Source Parameters for 4 Plane Boards
page +
sBegin		Plane4Seg
assumes 	cs,Plane4Seg
assumes 	ds,nothing
;
;
cProc		CalcMemorySource_4,<FAR,PUBLIC>
;
cBegin		<nogen>
;
;Entry:
;      DS:SI points to the source's BITMAP data structure.
;
;Since we've already calculated the inner loop count for the destination,
;we don't have to do it for the source!  We do however have to calculate
;a rotating nibble mask for the source.
;
	mov	ax,SrcxOrg		;
	mov	dx,ax			;get this for line increment calculation
	mov	cx,ax			;get this for starting byte calculation
	shr	cx,1			;get starting byte offset from line
	mov	SrcxOrgByteOffset,cx	;
;
if	1
	mov	bx,0f00fh		;
	and	ax,01h			;get nibble offset into byte of SrcxOrg
	
	jz	CMDSaveMasks_44		;if we start on a byte boundry, continue
	not	bx			;this makes nibble mask = 0ff0h
;
CMDSaveMasks_44:
	mov	NibbleMask2,bx		;
endif
;
public	CMSExit_4
CMSExit_4:
	retf				;
cEnd		<nogen>
sEnd		Plane4Seg
;
;
subttl		Calculate Source Parameters for 8 Plane Boards
page +
sBegin		Plane8Seg
assumes 	cs,Plane8Seg
assumes 	ds,nothing
;
;
cProc		CalcMemorySource_8,<FAR,PUBLIC>
;
cBegin		<nogen>
;
;Entry:
;      DS:SI points to the source's BITMAP data structure.
;
;Since we've already calculated the inner loop count and word masks
;for the destination, we don't have to do it for the source!
;
	mov	dx,SrcxOrg		;
	mov	SrcxOrgByteOffset,dx	;just to be consistent with 1 & 4 planes
;
public	CMSExit_8
CMSExit_8:
	retf				;
cEnd		<nogen>
sEnd		Plane8Seg
;
;
subttl		Calculations for Overlapping BLTs in Y
page +
createSeg	_INIT,InitSeg,word public,CODE
sBegin		InitSeg
assumes 	cs,InitSeg
assumes 	ds,nothing
;
;
cProc		UpsideDownBLTSetup,<FAR,PUBLIC>
;
cBegin		<nogen>
;
;First, determine the address of the ending Y-coordinate in the destination:
;
	push	ds			;save destroyed registers
	push	dx			;
	lds	si,lpDstDev		;
	mov	ax,DstyOrg		;
	add	ax,yExt 		;
	dec	ax			;now AX has the ending Y-coordinate
	xor	bx,bx			;assume we have a small bitmap
	mov	dx,bx			;
	mov	cx,[si+22]		;get huge bitmap flag

if	no_hard_inc
	mov	DstSegmentAdjust,cx
endif	;no_hard_inc

	jcxz	UDBSGetDstStartingLine	;if small bitmap, continue
	call	GetHugeBitmapParams	;
;
UDBSGetDstStartingLine:
	inc	ax			;make last scanline number a count
	mov	DstScanlinesLeftInSeg,ax;
	dec	ax			;restore last scanline number
	mov	DstScanlinesPerSeg,dx	;
	mul	word ptr [si+6] 	;multiply by bytes per line to get addr
					;of last line
	add	bx,[si+12]		;get to proper segment in bitmap
	mov	seg_DstBitmapAddr,bx	;
	add	ax,[si+10]		;now AX points at start of first
					;line to do
	mov	off_DstBitmapAddr,ax	;
;
;Next, determine the address of the ending Y-coordinate in the source:
;
	lds	si,lpSrcDev		;
	mov	ax,SrcyOrg		;
	add	ax,yExt 		;
	dec	ax			;now AX has the ending Y-coord
	xor	bx,bx			;assume we have a small bitmap
	mov	dx,bx			;
	mov	cx,[si+22]		;get huge bitmap flag

if	no_hard_inc
	mov	SrcSegmentAdjust,cx
endif	;no_hard_inc
	jcxz	UDBSGetSrcStartingLine	;if small bitmap, continue
	call	GetHugeBitmapParams	;
;
UDBSGetSrcStartingLine:
	inc	ax			;increment for a count
	mov	SrcScanlinesLeftInSeg,ax;
	dec	ax			;restore last scanline number
	mov	SrcScanlinesPerSeg,dx	;
	mul	word ptr [si+6] 	;multiply by bytes per line to get addr
					;of last line
	add	bx,[si+12]		;get to proper segment in bitmap
	mov	seg_SrcBitmapAddr,bx	;
	add	ax,[si+10]		;now AX points at start of first
					;line to do
	mov	off_SrcBitmapAddr,ax	;
	pop	dx			;
	pop	ds			;
	retf				;
cEnd		<nogen>
sEnd		InitSeg
;
;
subttl		Brush Preprocessing for Memory BitBLTs
page +
sBegin		Code
assumes 	cs,Code
assumes 	ds,Data
;
;
cProc		GetMemoryBrush,<NEAR,PUBLIC>,<ds>
;
cBegin

if      debug_ppnt
	push	ax
	mov	ax,0e34h
	int	10h
	pop	ax
endif

if      break_brush
        int     1
endif

;
;We must determine the brush style and retrieve the colours for the
;copy.	For solid brushes, we simply use the colour in the brush.  For
;monochrome patterned brushes, we use the foreground and background colours
;obtained earlier from the DrawMode.  For colour brushes, we do the same
;determination which was documented in BoardBrushOp.
;
;	First, check to see what type of brush we have.  The supported styles
;	are:
;		0 -- A solid brush (may be dithered)
;		1 -- A hollow brush
;		2 -- A patterned brush (monochrome)
;		3 -- A hatched brush
;		4 -- A patterned brush (colour)
;
;Hatched Brushes:
;Since we determined the colour scheme for hatched brushes, we have the
;colours the way we want them.	Therefore, just send them down as is.
;
;Colour Brushes:
;At RealizeObject time we did not know the foreground and background colour.
;Therefore, we try to determine it now.  We do this by trying to match the
;DrawMode's background colour.  If the brush background colour matches the
;DrawMode's background colour, just use the brush as is.  If the brush
;background colour matches the DrawMode's foreground colour, then, switch
;the colours and invert the brush bits.  If the brush's background colour
;doesn't match either DrawMode colour, then punt and leave the brush alone.
;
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

;
; We'll Split Off Mono Dest Code Right Now!
;
        mov     al,DstColourFormat
        dec     al
        jnz     color_dest
        jmp     GMB8Exit                         ; Mono!
color_dest:
        cmp     al,3
        jnz     color8_dest
        jmp     GMB8Exit                         ; 4Bpp!


;
; Brush Setup for 8 Bpp Destination
;
color8_dest:
	lds	si,lpPBrush		;get the brush in DS:SI
	assumes ds,nothing
	mov	dx,ss			;make ES:DI --> temp brush
	mov	es,dx			;
        lea     di,ss:TempPBrush        ;
        mov     al,ds:[si].pbStyle      ;get the brush style into AL
	mov	BrushStyle,al		;save it for later use
        or      al,al                   ;is this a solid brush?
        jz      GMB8Solid               ;nope, go check other styles
        dec     al                      ;is this a hollow brush?
        jnz     GMB8HotHollow           ;nope, go check other styles
	and	BoardBltFlags,NOT PatternPresent
        jmp     GMB8Exit                ;that's it for hollow brushes
GMB8HotHollow:
        dec     al                      ;is this a mono-patten?
        jz      GMB8MonoPattern
        dec     al                      ;is this a mono-hatched?
        jz      GMB8MonoHatch
        dec     al                      ;is this a Color-Pattern?
        jnz     brush8_type_error       ;If not, then error
        jmp     GMB8ColorPattern        ;Else, handle similar to CDither
brush8_type_error:
        jmp     GMB8Exit                ;Punt

GMB8Solid:
;Now we must check the flags to see if we have a coloured dither brush
        test    byte ptr ds:[si].pbsFlags,1  ;is this a dithered brush?
        jnz     GMB8TrueSolid           ;nope, continue

GMB8ColorDither:
;
; 8 Bpp Full Color Pattern, BrushStyle = 80h
;
;We do have a colour dithered brush, its an 8x8 byte array.
;Get and store it in the temporary brush area.
;
;We'll also set up CP_PatStart, CP_yStart and CP_xStart.
;
; CP_PatStart   Offset of Color Pattern
; CP_yStart     Y % 8 * 8
; CP_xStart     X % 8
;
        mov     BrushStyle,80h          ; set the sign bit to indicate dither
        mov     ax,DstyOrg              ; get starting-Y coordinate
        and     ax,7                    ; We want index 0-7
        shl     ax,3                    ; ax = (yOrg % 8) * 8
        mov     CP_yStart,ax
        mov     bx,DstxOrg              ; get starting-X coordinate
        and     bx,7                    ; We want index 0-7
        mov     CP_xStart,bx            ; Number of pixel left in the Pat line
        push    si
        push    di
        add     si,pbsCPatn
        add     di,pbsCPatn
        mov     CP_PatStart,di          ; Save Pattern Start
        mov     cx,32
        rep     movsw                   ; Copy the pattern
        pop     di
        pop     si
        jmp     GMB8Exit                ;we're done

;
; 8 Bpp Solid Color Fill, BrushStyle = 00h
;
GMB8TrueSolid:
        mov     ax,ds:[si].pbsColor
        mov     es:[di].pbsColor,ax     ;Simply copy the color
        jmp     GMB8Exit                ;that's it for solids

;
; 8 Bpp MonoPattern, BrushStyle = 02h
;
GMB8MonoPattern:
        cmp     off_Rop,21h             ; If Rop != PatCopy (0xF0)
        jnz     GMB8StdMonoPattern      ;     then call standard blit
        jmp     hyper8blit

GMB8StdMonoPattern:
        mov     cx,BackgroundColour     ; CX = Background Color
        mov     dx,ForegroundColour     ; DX = Foreground Color
        jmp     short GMB8ExpandBrush

;
; 8 Bpp Mono Hatch, BrushStyle = 03h
;
GMB8MonoHatch:
        mov     cx,ds:[si].pbpFColor    ; CX = Foreground Color
        mov     dx,ds:[si].pbpBColor    ; DX = Background Color
GMB8ExpandBrush:
        push    si
        push    di
        add     si,pbpMPatn
        add     di,pbpCPatn
        mov     CP_PatStart,di          ; Save Pattern Start
        mov     bx,cx                   ; BX = BColor
        mov     cx,8                    ; Expand 8 Lines
GMB8ExpLineLoop:
        push    cx
        lodsb
        mov     cx,8                    ; Expand 8 Pixels
GMB8ExpPixLoop:
        rol     al,1
        jc      GMB8ExpBack             ; Its background
        mov     es:[di],dl              ; Write in FColor
        jmp     short GMB8ExpDone
GMB8ExpBack:
        mov     es:[di],bl              ; Write in BColor
GMB8ExpDone:
        inc     di
        loop    GMB8ExpPixLoop
        pop     cx
        loop    GMB8ExpLineLoop
        pop     di
        pop     si

;
;Now we pretend to have a color dither
;
;We'll also set up CP_PatStart, CP_yStart and CP_xStart.
;
; CP_PatStart   Offset of Color Pattern
; CP_yStart     Y % 8 * 8
; CP_xStart     X % 8
;
        mov     BrushStyle,80h          ; set the sign bit to indicate dither
        mov     ax,DstyOrg              ; get starting-Y coordinate
        and     ax,7                    ; We want index 0-7
        shl     ax,3                    ; ax = (yOrg % 8) * 8
        mov     CP_yStart,ax
        mov     bx,DstxOrg              ; get starting-X coordinate
        and     bx,7                    ; We want index 0-7
        mov     CP_xStart,bx            ; Number of pixel left in the Pat line
        jmp     short GMB8Exit

GMB8ColorPattern:
;
; 8 Bpp Full Color Pattern, BrushStyle = 80h
;
;We do have a colour dithered brush, its an 8x8 byte array.
;Get and store it in the temporary brush area.
;
;We'll also set up CP_PatStart, CP_yStart and CP_xStart.
;
; CP_PatStart   Offset of Color Pattern
; CP_yStart     Y % 8 * 8
; CP_xStart     X % 8
;
        mov     BrushStyle,80h          ; set the sign bit to indicate dither
        mov     ax,DstyOrg              ; get starting-Y coordinate
        and     ax,7                    ; We want index 0-7
        shl     ax,3                    ; ax = (yOrg % 8) * 8
        mov     CP_yStart,ax
        mov     bx,DstxOrg              ; get starting-X coordinate
        and     bx,7                    ; We want index 0-7
        mov     CP_xStart,bx            ; Number of pixel left in the Pat line
        push    si
        push    di
        add     si,pbpCPatn
        add     di,pbsCPatn
        mov     CP_PatStart,di          ; Save Pattern Start
        mov     cx,32
        rep     movsw                   ; Copy the pattern
        pop     di
        pop     si
        jmp     short GMB8Exit          ;we're done

hyper8blit:
;
; Hyper Blit!!!
;
; Copy the mono pattern, pre-rotate in X
;
; We'll also set up CP_PatStart, CP_yStart and CP_xStart.
;
; CP_PatStart   Offset of Color Pattern
; CP_yStart     Y % 8
; CP_xStart     BackColor || ForeColor
;
        mov     BrushStyle,-1           ; We don't care what the brush is
        mov     ax,DstyOrg              ; get starting-Y coordinate
        and     ax,7                    ; We want index 0-7
        mov     CP_yStart,ax
        mov     cx,DstxOrg              ; get starting-X coordinate
        and     cx,7                    ; We want index 0-7
        push    si
        push    di
        add     si,pbpMPatn
        add     di,pbpMPatn
        mov     CP_PatStart,di          ; Save Pattern Start
        mov     bx,8
hyper8_copy:
        lodsb
        rol     al,cl
        stosb                           ; Copy the pattern
        dec     bx
        jnz     hyper8_copy
        pop     di
        pop     si
        mov     ah,byte ptr BackgroundColour
        mov     al,byte ptr ForegroundColour
        mov     CP_xStart,ax            ; Save Colors
        jmp     GMB8Exit                ; we're done

GMB8Exit:
        xor     al,al
GMBExit:
	mov	BrushRotateFactor,al	;save this for loop
        mov     BrushCounter,0          ;initialize this for loop
cEnd
;
;
sEnd		Code
end
