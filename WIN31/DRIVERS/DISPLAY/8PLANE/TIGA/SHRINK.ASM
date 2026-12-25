break_symdeb_at_shrinkbitmap4	equ	0
;------------------------------------------------------------------------;
;  Host Win286 Driver        Copyright (c) 1989 Texas Instruments, Inc.  ;
;------------------------------------------------------------------------;
;  This module contains functions associated with bitblt                 ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  BitBLTDummy()    - Dummy process to setup stack frame                 ;
;  ShrinkBitmap()   - Shrink Color to mono dispatcher                    ;
;  ShrinkBitmap_8() - Compile 8 plane shrink bitmap                      ;
;  ShrinkBitmap_4() - Compile 4 plane shrink bitmap                      ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  09/30/91 - Fix bug in BH corruptions (FirstByteCode)          winteam ;
;------------------------------------------------------------------------;
page	,132
title		Memory Shrink Bitmap
.286c
;
.xlist
include         debug.inc
include         CMACROS.INC
include 	TIGA.INC
include 	BITBLT.MAC
.list
;
sBegin		Code
assumes 	cs,Code
assumes 	ds,nothing
;
externNP	BrushFetch			;in MEMBLT.ASM
externNP	CompileRop			;in MEMBLT.ASM
externNP	EndLineLoopLogic		;in MEMBLT.ASM
;
cProc		BitBLTDummy,<FAR>
;
	include BITBLT.INC			;setup stack frame
;
cBegin		<nogen>
cEnd		<nogen>
;
;
subttl		Shrink Colour to Mono Memory BitBLT Dispatcher
page +
cProc		ShrinkBitmap,<NEAR,PUBLIC>
;
cBegin
	mov	bx,CodeOFFSET ShrinkBitmap_8	;assume we're 8 bpp
	cmp	SrcColourFormat,8		;are we 8 bpp?
	je	SBCallRoutine			;yes, address is in BX
	mov	bx,CodeOFFSET ShrinkBitmap_4
;
SBCallRoutine:
	cCall	bx				;call proper routine
cEnd
;
;
subttl		Code Fragments for Shrink Bitmap Compilation
page +
SB8Preamble:
        mov     bh,byte ptr BackgroundColour    ;get background colour
	GetLEN	SB8Preamble
;
;
SB4SetupPixelLoop:
        mov     bh,byte ptr NibbleMask2 ;
;
SB8SetupPixelLoop:
	push	cx				;save line loop counter
	push	di				;save destination start of line
	push	si				;save source start of line
	GetLEN	SB4SetupPixelLoop
	GetLEN	SB8SetupPixelLoop
;
;
SB4FirstByteCode:
        mov     bh,byte ptr NibbleMask2 ;
	add	di,DstxOrgByteOffset		;
	add	si,SrcxOrgByteOffset		;
	mov	ah,es:[di]			;get first byte of dest
	mov	cl,byte ptr DstxOrgBitOffset	;get nbr of bits to prerotate
	rol	ah,cl				;now 1st bit is at bit 0 of dest
	mov	dh,8				;
	sub	dh,cl				;DH is our byte loop counter
	mov	cx,xExt 			;get xExt as loop counter
        GetLEN  SB4FirstByteCode

SB8FirstByteCode:
        mov     bh,byte ptr BackgroundColour    ;get background colour
	add	di,DstxOrgByteOffset		;
	add	si,SrcxOrgByteOffset		;
	mov	ah,es:[di]			;get first byte of dest
	mov	cl,byte ptr DstxOrgBitOffset	;get nbr of bits to prerotate
	rol	ah,cl				;now 1st bit is at bit 0 of dest
	mov	dh,8				;
	sub	dh,cl				;DH is our byte loop counter
	mov	cx,xExt 			;get xExt as loop counter
        GetLEN  SB8FirstByteCode
;
;
;Standard colour to mono conversion.
;
;	1. Read a pixel from the source.
;	2. XOR it with the background colour.
;	   -- If it's the same as background, the result will be 0.
;	3. NEG the result, if the colour is background, carry will be clear.
;	4. CMC to set carry if colour is background.
;	5. RCR into the destination byte.
;
SB8ShrinkSource:
	lodsb					;get next colour pixel
	xor	al,bh				;
	neg	al				;
	cmc					;
	rcl	ah,1				;
	dec	dh				;do we need another byte?
GetLEN	SB8ShrinkSource
;
;
SB4ShrinkSource:
	mov	al,[si] 			;get source byte (2 pixels)
	mov	dl,byte ptr BackgroundColour	;copy background colour to DL
	and	dl,bh				;mask the proper nibble
	and	al,bh				;
	xor	al,dl				;do the colour to mono op
	neg	al				;
	cmc					;
	rcl	ah,1				;
	not	bh				;switch the nibble mask
;
;If the nibble mask is now 0fh, we need to load a new byte of source.
;
	or	bh,bh				;is sign bit set (mask=f0h)?
	js	SB4SSDecDH			;nope, don't INC source
	inc	si				;point to next source byte
;
SB4SSDecDH:
	dec	dh				;does dest need another byte?
	GetLEN	SB4ShrinkSource
;
;
SBMaskandStore:
	stosb					;
	mov	dh,8				;reset byte loop counter
	GetLEN	SBMaskandStore
;
;
SBFixLastByte:
;
;We have a partial destination byte that we didn't finish.  We need to
;rotate it to the correct state, mask it, and store it.
;
	mov	cl,DstxEndBitOffset	;
	ror	ah,cl			;rotate the byte into proper place
	GetLEN	SBFixLastByte
;
;
SBStoreLastByte:
	mov	ah,es:[di]		;get original byte
	mov	cx,DstLastByteMask	;
	and	ax,cx			;
	stosb				;
	GetLEN	SBStoreLastByte
;
;
subttl		Compile 8 Plane Shrink Bitmap
page +
cProc		ShrinkBitmap_8,<NEAR,PUBLIC>
;
cBegin
	Compile SB8Preamble
	mov	LineLoopStartAddr,di		;save start of line loop
	Compile SB8SetupPixelLoop
	test	BoardBltFlags,PatternPresent	;any brush?
	jz	SBFirstByte_8			;nope, continue
	cCall	BrushFetch			;yes, compile in the fetch
;
SBFirstByte_8:
        Compile SB8FirstByteCode
	push	di				;save start of pixel loop
	Compile SB8ShrinkSource
	mov	al,75h				;this is JNZ to end of loop
	stosb					;
	push	di				;save this address for fixup
;
;We'll need to do a fixup here.
;
	stosb					;hold space for displacement
	cCall	CompileRop			;go do the Rop processing
;
;Store the completed destination byte:
;
	Compile SBMaskandStore
;
;Now, do the above fixup:
;
	mov	ax,di				;get length of fixup
	pop	bx				;restore fixup address
	sub	ax,bx				;
	dec	ax				;
	mov	es:[bx],al			;fixup is done!
;
;Now, do the pixel looping logic:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore pixel loop start
	sub	ax,di				;get displacement
	dec	ax				;
	stosb					;
;
;We have reached the end of a line.  We must check to make sure that we are
;not in the middle of a destination byte.  If we are, we need to handle
;it.
;
	cmp	byte ptr DstxEndBitOffset,8	;did destination end on boundry?
	je	SBHandleLineLoop_8		;yes, no need to do this
	Compile SBFixLastByte
	cmp	DstLastByteMask,0		;is there a mask?
	jne	SBCompileLastByteRop_8		;yes we're fine
	mov	ax,DstFirstByteMask		;there's only a first byte
	mov	DstLastByteMask,ax		;
;
SBCompileLastByteRop_8:
	cCall	CompileRop			;go compile the Rop
	Compile SBStoreLastByte
;
public	SBHandleLineLoop_8
SBHandleLineLoop_8:
;
;Do the line looping logic:
;
	xor	dx,dx				;set normal forward direction
	cCall	EndLineLoopLogic		;
cEnd
;
;
subttl		Compile 4 Plane Shrink Bitmap
page +
cProc		ShrinkBitmap_4,<NEAR,PUBLIC>
;
cBegin
if	break_symdeb_at_shrinkbitmap4
	int	3
endif
	mov	LineLoopStartAddr,di		;save start of line loop
	Compile SB4SetupPixelLoop
	test	BoardBltFlags,PatternPresent	;any brush?
	jz	SBFirstByte_4			;nope, continue
	cCall	BrushFetch			;yes, compile in the fetch
;
SBFirstByte_4:
        Compile SB4FirstByteCode
	push	di				;save pixel loop start
	Compile SB4ShrinkSource
	mov	al,75h				;this is JNZ to end of loop
	stosb					;
	push	di				;save this address for fixup
;
;We'll need to do a fixup here.
;
	stosb					;hold space for displacement
	cCall	CompileRop			;go do the Rop processing
;
;Store the completed destination byte:
;
	Compile SBMaskandStore
;
;Now, do the above fixup:
;
	mov	ax,di				;get length of fixup
	pop	bx				;restore fixup address
	sub	ax,bx				;
	dec	ax				;
	mov	es:[bx],al			;fixup is done!
;
;Now, do the pixel looping logic:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore pixel loop start
	sub	ax,di				;get displacement
	dec	ax				;
	stosb					;
;
;We have reached the end of a line.  We must check to make sure that we are
;not in the middle of a destination byte.  If we are, we need to handle
;it.
;
	cmp	byte ptr DstxEndBitOffset,8	;did destination end on boundry?
	je	SBHandleLineLoop_8		;yes, no need to do this
	Compile SBFixLastByte
	cmp	DstLastByteMask,0		;is there a mask?
	jne	SBCompileLastByteRop_4		;yes we're fine
	mov	ax,DstFirstByteMask		;there's only a first byte
	mov	DstLastByteMask,ax		;
;
SBCompileLastByteRop_4:
	cCall	CompileRop			;go compile the Rop
	Compile SBStoreLastByte
;
public	SBHandleLineLoop_4
SBHandleLineLoop_4:
;
;Do the line looping logic:
;
	xor	dx,dx				;set normal forward direction
	cCall	EndLineLoopLogic		;
cEnd
;
;
sEnd		Code
end
