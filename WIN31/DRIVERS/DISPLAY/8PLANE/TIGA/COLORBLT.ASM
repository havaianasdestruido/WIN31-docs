;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1992 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: COLORBLT.ASM                                                    ;
;                                                                        ;
;  This module contains functions associated with bitblt                 ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  BitBLTDummy()            - Dummy process to setup stack frame         ;
;  ColourMemoryBLT()        - Color bitblt dispatcher                    ;
;  ColourMemoryBLT_8()      - Compile 8 plane color mem2mem bitblt       ;
;  ColourMemoryBLT_4()      - Compile 4 plane color mem2mem bitblt       ;
;  AlignedBLT_4()           - Aligned 4 plane mem2mem bitblt             ;
;  NonAlignedBLT_4()        - Non aligned 4 plane mem2mem bitblt         ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;------------------------------------------------------------------------;
debug_ppnt	equ	0
.286c
;
.xlist
include         debug.inc
include         cmacros.inc
include 	tiga.inc
include 	bitblt.mac
.list
;
externFP	UpsideDownBLTSetup		;in BLTCALC.ASM
;
sBegin		Code
assumes 	cs,Code
assumes 	ds,nothing
;
;
externNP	BrushFetch			;in MEMBLT.ASM
externNP	CompileRop			;in MEMBLT.ASM
externNP	EndLineLoopLogic		;in MEMBLT.ASM
externB 	MBFirstByteOffsetForward	;in MONOBLT.ASM
externA 	MBFirstByteOffsetForwardLen	;in MONOBLT.ASM
externB 	MBFirstByteOffsetBackward	;in MONOBLT.ASM
externA 	MBFirstByteOffsetBackwardLen	;in MONOBLT.ASM
externB 	MBFetchInnerLoopCount		;in MONOBLT.ASM
externA 	MBFetchInnerLoopCountLen	;in MONOBLT.ASM
externB 	MBDoFastInnerLoop		;in MONOBLT.ASM
externA 	MBDoFastInnerLoopLen		;in MONOBLT.ASM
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
subttl		Code Fragments for Colour to Colour Main Memory BLT's
page +
CMB4FirstByteMaskandStore:
	mov	ah,es:[di]		;get destination byte in AH
	mov	dx,NibbleMask		;get the masks
	and	ax,dx			;mask proper nibbles
	or	al,ah			;combine the nibbles
	stosb				;and store 'em in the bitmap
GetLEN	CMB4FirstByteMaskandStore
;
;
CMB4FetchandAlignLeft:
	lodsb				;get next source byte
	mov	ah,al			;into AH
	mov	dl,[si] 		;get next source byte
	shr	ah,4			;get low nibble of new byte
	shl	dl,4			;get high nibble of new byte
	or	ah,dl			;make new byte
GetLEN	CMB4FetchandAlignLeft
;
;
CMB4FetchandAlignRight:
	lodsb	
	mov	ah,al
	mov	dl,[si]
	shr	ah,4			;get low nibble of new byte
	shl	dl,4			;get high nibble of new byte
	or	ah,dl			;make new byte
GetLEN	CMB4FetchandAlignRight
;
;
CMB4LastByteMaskandStore:
	mov	ah,es:[di]		;get destination byte in AH
	and	ax,0f00fh		;mask proper nibbles
	or	al,ah			;combine the nibbles
	stosb				;and store 'em in the bitmap
GetLEN	CMB4LastByteMaskandStore
;
;
subttl		Colour Memory BitBLT Dispatcher
page +
cProc		ColourMemoryBLT,<NEAR,PUBLIC>
;
cBegin
;
;First determine the direction of the BLT and set the direction flags in DL:
;
	xor	dl,dl			;assume no nibble masks needed
;
public	CMBSaveLineLoopAddress
CMBSaveLineLoopAddress:
	mov	LineLoopStartAddr,di	;
	mov	al,51h			;this is PUSH CX
	stosb				;
	mov	ax,5657h		;this is PUSH DI PUSH SI
	stosw				;
	test	BoardBltFlags,PatternPresent
					;is there a brush involved?
	jz	CMBColourDispatch	;
	cCall	BrushFetch		;
;
CMBColourDispatch:
	Compile MBFirstByteOffsetForward;assume always going forward
	mov	bx,CodeOFFSET ColourMemoryBLT_4
					;assume BLT is 4 plane
	cmp	DstColourFormat,4	;is it 4 plane?
	je	CMBCallRoutine		;yes, address is in BX
	mov	bx,CodeOFFSET ColourMemoryBLT_8
					;oops, it's 8 plane
;
CMBCallRoutine:
	cCall	bx			;
cEnd
;
;
subttl		Compile 8 Plane Colour Memory to Memory BitBLT
page +
cProc		ColourMemoryBLT_8,<NEAR,PUBLIC>
;
cBegin
;
if	debug_ppnt
	push	ax
	mov	ax,0e31h
	int	10h
	pop	ax
endif

;Entry:
;	DL contains the flags to this point.
;
	Compile MBFetchInnerLoopCount
	cmp	off_Rop,20h			;is this replace mode?
	jne	CMB8CompileSlowInnerLoop	;nope, compile in a Rop
	Compile MBDoFastInnerLoop
	jmp	short CMB8EndofLine		;we're done with a line
;
;
public	CMB8CompileSlowInnerLoop
CMB8CompileSlowInnerLoop:
;
;Fetch the source byte into AH:
;
	push	di				;save start of pixel loop
	mov	al,0ach 			;this is LODSB
	stosb					;
	mov	ax,0c488h			;this is MOV AH,AL
	stosw					;
	cCall	CompileRop
	mov	al,0aah 			;this is STOSB
	stosb					;
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore pixel loop start
	sub	ax,di				;get displacement
	dec	ax				;
	stosb					;
;
CMB8EndofLine:
cCall		EndLineLoopLogic		;
;
public	CMB8Exit
CMB8Exit:
cEnd
;
;
subttl		Compile 4 Plane Colour Memory to Memory BitBLT
page +
cProc		ColourMemoryBLT_4,<NEAR,PUBLIC>
;
cBegin
;
;We need to check whether the source and destination are nibble aligned and
;dispatch to the proper code:
;
	mov	bx,CodeOFFSET AlignedBLT_4	;assume BLT is aligned
	mov	al,byte ptr DstxOrg		;
	mov	ah,byte ptr SrcxOrg		;
	and	ax,0101h			;get nibble offset
	cmp	al,ah				;is the BLT aligned?
	je	CMB4Dispatch			;yes, continue
	mov	bx,CodeOFFSET NonAlignedBLT_4	;nope, it's unaligned
;
CMB4Dispatch:
	cCall	bx				;call the proper routine
cEnd
;   
;
subttl		Aligned 4 Plane Colour Memory BLT Compiler
page +
cProc		AlignedBLT_4,<NEAR,PUBLIC>
;
cBegin
	cmp	DstFirstByteMask,0		;any first byte handling?
	je	AB4CompileInnerLoop		;nope, just do the inner loop
	mov	al,0ach 			;this is LODSB
	stosb					;
	cmp	off_Rop,20h			;is this replace mode?
	je	AB4FirstByteStore		;yes, no need to do Rop
	mov	ax,0c488h			;this is MOV AH,AL
	stosw					;
	cCall	CompileRop			;do the Rop if needed
;
AB4FirstByteStore:
	Compile CMB4FirstByteMaskandStore
;
AB4CompileInnerLoop:
	cmp	InnerLoopCount,0		;is there an inner loop?
	je	AB4LastByte			;fraid not, don't compile it
	Compile MBFetchInnerLoopCount
	cmp	off_Rop,20h			;is this replace mode?
	jne	AB4CompileSlowInnerLoop 	;nope, compile in a Rop
	Compile MBDoFastInnerLoop
	jmp	short AB4LastByte		;go do the last byte code
;
public	AB4CompileSlowInnerLoop
AB4CompileSlowInnerLoop:
;
;Fetch the source byte into AH:
;
	push	di				;save pixel loop start
	mov	al,0ach 			;this is LODSB
	stosb					;
	mov	ax,0c488h			;this is MOV AH,AL
	stosw					;
	cCall	CompileRop
	mov	al,0aah 			;this is STOSB
	stosb					;
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore pixel loop start
	sub	ax,di				;get displacement
	dec	ax				;
	stosb					;
;
AB4LastByte:
	cmp	DstLastByteMask,0		;any last byte handling?
	je	AB4EndofLine			;nope, we're done with line
	mov	al,0ach 			;this is LODSB
	stosb					;
	cmp	off_Rop,20h			;is this replace mode?
	je	AB4LastByteStore		;yes, no need to do Rop
	mov	ax,0c488h			;this is MOV AH,AL
	stosw					;
	cCall	CompileRop			;compile the Rop if needed
;
AB4LastByteStore:
	Compile CMB4LastByteMaskandStore
;
AB4EndofLine:
	cCall	EndLineLoopLogic		;
;
public	AB4Exit
AB4Exit:
cEnd
;
;
subttl		Non-Aligned 4 Plane Colour Memory BLT Compiler
page +
cProc		NonAlignedBLT_4,<NEAR,PUBLIC>
;
cBegin
;
;Entry:
;	DL contains the flags.
;
	cmp	DstFirstByteMask,0		;any first byte handling?
	je	NB4CompileInnerLoop		;nope, it's included in loop

	mov	ax,048ah			;this is MOV AL,[SI]
	stosw					;
	test	byte ptr SrcxOrg,1		;does source start on odd nbl?
	jz	NB4AlignLeft			;nope, we align to the left

	mov	ax,0e8c0h			;this is SHR prefix
	jmp	short NB4AlignFirstByte 	;continue
;
NB4AlignLeft:
	or	dl,10h				;set SHL flag
	mov	ax,0e0c0h			;this is SHL prefix
;
NB4AlignFirstByte:
;
;AX contains the SHR or SHL prefix:
;
	stosw					;
	mov	al,4				;
	stosb					;
	cmp	off_Rop,20h			;is this replace mode?
	je	NB4FirstByteStore		;yes, no need to do Rop
	mov	ax,0c488h			;this is MOV AH,AL
	stosw					;
	cCall	CompileRop			;do the Rop if needed
;
NB4FirstByteStore:
	Compile CMB4FirstByteMaskandStore
;
NB4CompileInnerLoop:
	cmp	InnerLoopCount,0		;any inner loop?
	je	NB4LastByte			;nope, skip inner loop compile
	Compile MBFetchInnerLoopCount
	push	di				;save pixel loop start
	test	dl,10h				;are we to SHL?
	jz	NB4IRight			;nope, compile shift right
	Compile CMB4FetchandAlignLeft
	jmp	short NB4ICommon		;continue
;
NB4IRight:
	Compile CMB4FetchandAlignRight
;
NB4ICommon:
	cCall	CompileRop			;
	mov	al,0aah 			;this is STOSB
	stosb					;
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore pixel loop start
	sub	ax,di				;get displacement
	dec	ax				;
	stosb					;
;
NB4LastByte:
	cmp	DstLastByteMask,0		;any last byte handling?
	je	NB4EndofLine			;nope, we're done with line
	test	dl,10h				;are we to SHL?
	jz	NB4LRight			;nope, compile shift right
	Compile CMB4FetchandAlignLeft
	jmp	short NB4LCommon		;continue
;
NB4LRight:
Compile 	CMB4FetchandAlignRight
;
NB4LCommon:
	cCall		CompileRop			;go do the raster op
Compile 	CMB4LastByteMaskandStore
;
NB4EndofLine:
cCall		EndLineLoopLogic		;
;
public	NB4Exit
NB4Exit:
cEnd
;
;
sEnd		Code
end
