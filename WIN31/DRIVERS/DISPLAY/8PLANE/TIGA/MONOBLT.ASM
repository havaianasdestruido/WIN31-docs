;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: BBLT.ASM                                                        ;
;------------------------------------------------------------------------;
;  This module contains functions associated with bitblt.                ;  
;  The following routines are defined here:                              ;
;                                                                        ;
;  BitBLTDummy()        - Dummy process to setup stack frame             ;
;  MonoMemoryBLT()      - Mono memory bitblt dispatcher                  ;
;  MonoBLTAligned()     - Compile aligned mono blt                       ;
;  MonoBLTNonAligned()  - Compile non aligned mono blt                   ;
;------------------------------------------------------------------------;
;  07/25/91 - Mono dst bug fix - mad                                     ;
;------------------------------------------------------------------------;
.286c
;
.xlist
include         debug.inc
include 	cmacros.inc
include 	tiga.inc
include         externs.inc
include         bitblt.mac
.list
;
externFP        UpsideDownBLTSetup              ;in BLTCALC.ASM
externW         _cstods
;

sBegin		Code
assumes 	cs,Code
assumes 	ds,nothing
;
externNP        BrushFetch                      ;in MEMBLT.ASM
externNP	CompileRop			;in MEMBLT.ASM
externNP	EndLineLoopLogic		;in MEMBLT.ASM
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
subttl		Code Fragments for Monochrome Memory BitBLTs
page +
public	MBFirstByteOffsetForward
MBFirstByteOffsetForward:
	add	di,DstxOrgByteOffset	;
	add	si,SrcxOrgByteOffset	;
	GetLEN	MBFirstByteOffsetForward
;
;
public	MBFirstByteOffsetBackward
MBFirstByteOffsetBackward:
	add	di,DstxEndByteOffset	;
	add	si,SrcxEndByteOffset	;
	GetLEN	MBFirstByteOffsetBackward
;
;
MBNAlignLeftForward:
	lodsb				;get source byte
	mov	dh,al			;into DH
	mov	dl,[si] 		;get next byte of source
;
	dw	0e2c1h			;this is SHL DX prefix
;
MBNAlignmentFactorLeft_1	 label	 byte
	db	?
;
	mov	ah,dh			;now AH has aligned source byte
	GetLEN	MBNAlignLeftForward
;
;
MBNAlignLeftBackward:
	lodsb				;get source byte
	mov	dl,al			;into DL
;
	dw	0c2c1h			;this is ROL DX prefix
;
MBNAlignmentFactorLeft_2	 label	 byte
	db	?
;
	dw	0cec0h			;this is ROR DH prefix
;
MBNAlignmentFactorLeft_3	 label	 byte
	db	?
;
	mov	ah,dl			;now AH has aligned source byte
	GetLEN	MBNAlignLeftBackward
;
;
MBNAlignRightForward:
	lodsb					;get next source byte into DL
	mov	dl,al			;
;
;For Left to Right BLTs:
;	We now store the unused source bits into DH as shown here:
;
;	ror	dx,AlignmentFactor	;this pushes DL source bits into place
;					;it also pushes bits from DH into DL
;					;it also saves the unused source bits
;	rol	dh,AlignmentFactor	;this puts unused source bits in
;					;lowest part of DH
;
	dw	0cac1h			;this is ROR DX prefix
;
MBNAlignmentFactorRight_1	label	byte
	db	?
;
	dw	0c6c0h			;this is ROL DH prefix
;
MBNAlignmentFactorRight_2	label	byte
	db	?
;
	mov	ah,dl			;now AH has aligned source byte
	GetLEN	MBNAlignRightForward
;
;
MBNAlignRightBackwardFirstByte:
	lodsb				;get first source byte
	mov	dh,al			;into DH
;
;Push the bits that we want from DH to their proper position.
;
	dw	0eec0h			;this is SHR DH prefix
;
MBNAlignmentFactorRight_3	label	byte
	db	?
;
MBNAlignRightBackward:
;
;First, shift the bits that are in DH into position in DL.
;
	mov	dl,dh			;
;
	dw	0e2c0h			;this is SHL DL prefix
;
MBNAlignmentFactorRight_4	label	byte
	db	?
;
	lodsb				;get next source byte
	mov	dh,al			;into DH
;
;For Right to Left BLTs:
;	We push the bits that we want in the dest over into DL.
;
	dw	0eac1h			;this is SHR DX prefix
;
MBNAlignmentFactorRight_5	label	byte
	db	?
;
	mov	ah,dl			;now AH has aligned source byte
	GetLEN	MBNAlignRightBackwardFirstByte
	GetLEN	MBNAlignRightBackward
;
;
MBFirstByteMaskandStore:
	mov	ah,es:[di]		;get destination byte
	mov	dx,DstFirstByteMask
	and	ax,dx			;mask the bits
	or	al,ah			;now AL has the completed byte
	stosb				;now we've done the first byte
	GetLEN	MBFirstByteMaskandStore
;
;
public	MBFetchInnerLoopCount
MBFetchInnerLoopCount:
	mov	cx,InnerLoopCount	;get the destination byte count
	GetLEN	MBFetchInnerLoopCount
;
;
public	MBDoFastInnerLoop
MBDoFastInnerLoop:
	rep	movsb			;store the inner loop bytes
	GetLEN	MBDoFastInnerLoop
;
;
MBLastByteMaskandStore:
	mov	ah,es:[di]		;get destination byte
	mov	dx,DstLastByteMask	;
	and	ax,dx			;perform the mask
	or	al,ah			;now AL has the completed byte
	stosb				;now we've done the last byte
	GetLEN	MBLastByteMaskandStore
;
;
subttl		Monochrome Memory BitBLT Dispatcher
page +
cProc		MonoMemoryBLT,<NEAR,PUBLIC>
;
cBegin
;
;First, setup the direction code which is common between aligned and
;non-aligned BLTs:
;
	xor	dl,dl				;assume going left to right
						;assume going top to bottom
;
;If the bitmaps are in the same segment, there may be overlap in the BLT.
;Check for this and fix up for it.
;
	mov	ax,seg_lpSrcDev 		;
	cmp	ax,seg_lpDstDev 		;
	jne	MonoBLTDispatch 		;there's no overlap
	mov	ax,SrcxOrg			;
	cmp	ax,DstxOrg			;
	jae	MBCheckyDirection		;it's forward
;
;We are going backwards.  Therefore, we must trade the mask parameters and
;set the direction flag.
;
	or	dl,1				;set backwards flag
	mov	al,0fdh 			;this is STD
	stosb						;
	mov	bl,byte ptr SrcxOrgBitOffset	;exchange the align parameters
	xchg	bl,byte ptr SrcxEndBitOffset	;
	mov	byte ptr SrcxOrgBitOffset,bl	;
	mov	bl,byte ptr DstxOrgBitOffset	;exchange the align parameters
	xchg	bl,byte ptr DstxEndBitOffset	;
	mov	byte ptr DstxOrgBitOffset,bl	;
	cmp	DstLastByteMask,0		;is there no last byte?
	je	MBCheckyDirection		;nope, just use first byte mask
	mov	bx,DstFirstByteMask		;
	xchg	DstLastByteMask,bx		;
	mov	DstFirstByteMask,bx		;
;
public	MBCheckyDirection
MBCheckyDirection:
	mov	ax,SrcyOrg			;
	cmp	ax,DstyOrg			;going from top to bottom?
	jae	MonoBLTDispatch 		;nope, go in a forward direction
;
;We are going from top to bottom.  To avoid overlap, we must now get to the
;start of the last line of both the source and destination:
;
	or	dl,02h				;flag that we're going up
	cCall	UpsideDownBLTSetup		;
;
public	MonoBLTDispatch
MonoBLTDispatch:
;
;If the source and destination X-origins start at the same bit within the
;byte, we can do a much faster BLT.
;
	mov	bx,CodeOFFSET MonoBLTAligned	;assume BLT is aligned
	mov	al,byte ptr SrcxOrgBitOffset	;
	cmp	al,byte ptr DstxOrgBitOffset	;are they aligned?
	je	MMBCallRoutine			;yes, address is in BX
	mov	bx,CodeOFFSET MonoBLTNonAligned ;oops, it's not aligned
;
MMBCallRoutine:
	cCall	bx				;
cEnd
;
;
subttl		Compile Aligned Monochrome Memory BitBLT
page +
cProc		MonoBLTAligned,<NEAR,PUBLIC>
;
cBegin
	mov	LineLoopStartAddr,di		;
	mov	al,51h				;this is PUSH CX
	stosb					;
	mov	ax,5657h			;this is PUSH DI PUSH SI
	stosw					;
	test	BoardBltFlags,PatternPresent	;is there a brush involved?
	jz	MBAFirstByte			;
;
public	MBABrushInvolved
MBABrushInvolved:
	cCall	BrushFetch			;
;
public	MBAFirstByte
MBAFirstByte:
	test	dl,1				;going forward?
	jz	MBACompileByteOffsetForward	;yes!
	Compile MBFirstByteOffsetBackward	;nope, going backwards!
	jmp	short MBAGetFirstByte 		;continue
;
MBACompileByteOffsetForward:
	Compile MBFirstByteOffsetForward	;
;
MBAGetFirstByte:
	mov	al,0ach 			;this is LODSB
	stosb					;
	cmp	off_Rop,20h			;is this replace mode?
	je	MBAFBMaskandStore		;yes, skip all the Rop stuff
	mov	ax,0c488h			;this is MOV AH,AL
	stosw					;
;
;Now, perform the Rop compile for the first byte:
;
	cCall	CompileRop
;
MBAFBMaskandStore:
;
;Compile the first byte mask and store:
;
	Compile MBFirstByteMaskandStore
;
;We can pre-check for no bytes in the inner loop and skip its compilation
;if there are none:
;
	mov	cx,InnerLoopCount		;
	jcxz	MBALastByte			;no inner loop, don't compile
;
;We can special case the inner loop as a REP MOVSB if the Rop is replace:
;
	Compile MBFetchInnerLoopCount
	cmp	off_Rop,20h			;can we special case?
	jne	MBASlowInnerLoop		;nope, do a Rop
	Compile MBDoFastInnerLoop
	jmp	short MBALastByte		;and we're done
;
public	MBASlowInnerLoop
MBASlowInnerLoop:
;
;Fetch the source byte into AH:
;
	push	di				;save start of pixel loop addr
	mov	al,0ach 			;this is LODSB
	stosb					;
	mov	ax,0c488h			;this is MOV AH,AL
	stosw					;
;
;Compile the Rop:
;
	cCall	CompileRop
;
;Store the byte:
;
	mov	al,0aah 			;this is STOSB
	stosb					;
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;get back pixel loop start
	sub	ax,di				;calculate displacement
	dec	ax				;
	stosb					;
;
public	MBALastByte
MBALastByte:
	mov	cx,DstLastByteMask		;any last byte?
	jcxz	MBAEndofLine			;nope, continue
	mov	al,0ach 			;this is LODSB
	stosb					;
	cmp	off_Rop,20h			;is this replace mode?
	je	MBLAMaskandStore		;yes, skip all the Rop stuff
	mov	ax,0c488h			;this is MOV AH,AL
	stosw					;
;
;Now, perform the Rop compile for the last byte:
;
	cCall	CompileRop			;
;
MBLAMaskandStore:
;
;Compile the last byte mask and store:
;
	Compile MBLastByteMaskandStore
;
MBAEndofLine:
	cCall	EndLineLoopLogic		;
;
public	MBAExit
MBAExit:
cEnd
;
;
subttl		Compile Non-Aligned Monochrome Memory BitBLT
page +
cProc		MonoBLTNonAligned,<NEAR,PUBLIC>
;
cBegin
;
	push	es			;Save off this ES.
;
        mov     es,cs:_cstods
        mov     es,es:AIAlias
;       push    dx
;       cCall   AllocCSToDSAlias,<cs>   ;  allocate an alias in order to
;       pop     dx
;       mov     es,ax                   ;  write the CS.

;First, determine whether we must move the source to the right or left:
;
	mov	al,byte ptr SrcxOrgBitOffset	;get starting source bit
	sub	al,byte ptr DstxOrgBitOffset	;moving to the left?
;
;Assume alignment is to the left.  We plug in the actual alignment factor
;so we don't have to waste a register in the loop.
;
;	
	mov	es:MBNAlignmentFactorLeft_1,al	;
	mov	es:MBNAlignmentFactorLeft_2,al	;
	mov	es:MBNAlignmentFactorLeft_3,al	;
	ja	MBNStartLoopCompile		;yes
	neg	al				;moving to the right
	or	dl,08h				;set move-to-right flag
	mov	es:MBNAlignmentFactorRight_1,al ;
	mov	es:MBNAlignmentFactorRight_2,al ;
	mov	es:MBNAlignmentFactorRight_3,al ;
	mov	es:MBNAlignmentFactorRight_4,al ;
	mov	es:MBNAlignmentFactorRight_5,al ;
;
MBNStartLoopCompile:

;       mov     ax,es                   ;  generated earlier.
;       push    dx
;       cCall   FreeSelector,<ax>       ;
;       pop     dx
;
	pop	es			;Retreive the saved ES.
;
;Now we're ready to begin our loop:
;
	mov	LineLoopStartAddr,di		;
	mov	al,51h				;this is PUSH CX
	stosb					;
	mov	ax,5657h			;this is PUSH DI PUSH SI
	stosw					;
	test	BoardBltFlags,PatternPresent	;is there a brush involved?
	jz	MBNFirstByte			;
;
public	MBNBrushInvolved
MBNBrushInvolved:
	cCall	BrushFetch			;
;
public	MBNFirstByte
MBNFirstByte:
	test	dl,1				;going forward?
	jz	MBNCompileByteOffsetForward	;yes!
	Compile MBFirstByteOffsetBackward	;nope, going backwards!
	jmp	short MBNDispatch		;continue
;
MBNCompileByteOffsetForward:
	Compile MBFirstByteOffsetForward	;
;
public	MBNDispatch
MBNDispatch:
;
;Since we want to do a shift immediate, we need to fix up the compiled code.
;
	test	dl,8				;going to the right?

	jnz	MBNRight			;yes, go do it
;
public	MBNLeft
MBNLeft:
;
;If we are going from right to left in our BLT, we must do a slightly
;different fetch and align operation from when we're going left to right.
;We therefore put the address of what we want to compile into SI and the
;length into CX.
;
	mov	si,CodeOFFSET MBNAlignLeftForward
	mov	cx,MBNAlignLeftForwardLen	;assume left to right
	test	dl,1				;going left to right?
	jz	MBNLCompileFetch		;yes, go compile the stuff
;
;Oops, it's right to left.  Switch the routine.
;
	mov	si,CodeOFFSET MBNAlignLeftBackward
	mov	cx,MBNAlignLeftBackwardLen	;assume left to right
;
MBNLCompileFetch:
	push	si				;save address of align routine
	push	cx				;
	rep	movsb				;compile the correct routine
	cCall	CompileRop			;go do the raster op compile
;
;We need to save DX because the mask and store operation destroys it:
;
	mov	al,52h				;this is PUSH DX
	stosb					;compile it
	Compile MBFirstByteMaskandStore
	mov	al,5ah				;this is POP DX
	stosb					;compile it
;
;We can pre-check for no bytes in the inner loop and skip its compilation
;if there are none:
;
	mov	cx,InnerLoopCount		;
	jcxz	MBNLastByteLeft 		;no inner loop, don't compile
	Compile MBFetchInnerLoopCount
	pop	cx				;get back alignment routine
	pop	si				;
	push	si				;but save them again
	push	cx				;
	push	di				;save starting address of loop
	rep	movsb				;compile the alignment code
	cCall	CompileRop			;compile the Raster operation
	mov	al,0aah 			;this is STOSB
	stosb					;
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;get back address of pixel loop
	sub	ax,di				;calculate displacement
	dec	ax				;
	stosb					;
;
public	MBNLastByteLeft
MBNLastByteLeft:
	pop	cx				;get back alignment routine
	pop	si				;
	cmp	DstLastByteMask,0		;any last byte?
	je	MBNCommon			;nope, continue

	rep	movsb				;
	cCall	CompileRop			;
	Compile MBLastByteMaskandStore
	jmp	short MBNCommon			;we're done
;
public	MBNRight
MBNRight:
;
;If we are going from right to left in our BLT, we must do a slightly
;different fetch and align operation from when we're going left to right.
;We therefore put the address of what we want to compile into SI and the
;length into CX.
;
	mov	si,CodeOFFSET MBNAlignRightForward
	mov	cx,MBNAlignRightForwardLen	;assume left to right
	test	dl,1				;going left to right?
	jz	MBNRCompileFetch		;yes, go compile the stuff
;
;Oops, it's right to left.  Compile the first byte separately.
;
	Compile MBNAlignRightBackwardFirstByte
	mov	si,CodeOFFSET MBNAlignRightBackward
	mov	cx,MBNAlignRightBackwardLen	;
	push	si				;save this address
	push	cx				;and length
	jmp	short MBNCompileFirstByteRop	;continue
;
MBNRCompileFetch:
	push	si				;save address of align routine
	push	cx				;
	rep	movsb				;compile the forward routine
;
MBNCompileFirstByteRop:
	cCall	CompileRop			;go do the raster op compile
;
;We need to save DX because the mask and store operation destroys it:
;
	mov	al,52h				;this is PUSH DX
	stosb					;compile it
	Compile MBFirstByteMaskandStore
	mov	al,5ah				;this is POP DX
	stosb					;compile it
;
;We can pre-check for no bytes in the inner loop and skip its compilation
;if there are none:
;
	mov	cx,InnerLoopCount		;
	jcxz	MBNLastByteRight		;no inner loop, don't compile
	Compile MBFetchInnerLoopCount
	pop	cx				;get back alignment routine
	pop	si				;
	push	si				;but save them again
	push	cx				;
	push	di				;save address of pixel loop
	rep	movsb				;compile the alignment code
	cCall	CompileRop			;compile the Raster operation
	mov	al,0aah 			;this is STOSB
	stosb						;
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;get back address of pixel loop
	sub	ax,di				;calculate displacement
	dec	ax				;
	stosb					;
;
public	MBNLastByteRight
MBNLastByteRight:
	pop	cx				;get back alignment routine
	pop	si				;
	cmp	DstLastByteMask,0		;any last byte?
	je	MBNCommon			;nope, continue
	rep	movsb				;
	cCall	CompileRop			;
	Compile MBLastByteMaskandStore
;
MBNCommon:

	cCall	EndLineLoopLogic		;
;
public	MBNExit
MBNExit:
cEnd
;
sEnd		Code
end
