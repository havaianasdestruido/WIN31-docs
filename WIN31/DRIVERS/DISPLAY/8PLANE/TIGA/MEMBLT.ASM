;------------------------------------------------------------------------;
;  MS-Windows Driver     Copyright (c) 1989, 1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains functions associated with bitblt.                ;  
;  The following routines are defined here:                              ;
;                                                                        ;
;  BitBLTDummy()        - Dummy process to setup stack frame             ;
;  MemBLT()             - Memory bitblt dispatcher                       ;
;  BrushFetch()         - Brush fetch compiler                           ;
;  CompileRop()         - Memory bitblt raster op compiler               ;
;  EndLineLoopLogic()   - End of line looping logic                      ;
;  CrackRopandDrawMode()- Logic to fetch Rop Parse String                ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  04/30/91 - Fixed Bug in HugeSrc Loop Code                    MAD      ;
;  05/21/91 - Improved full color pattern handling              MAD      ;
;  08/19/91 - Optimizations (Mono patterns)                     MAD      ;
;  10/25/91 - Added check for NULL drawmode ptr                 MAD/WSE  ;
;------------------------------------------------------------------------;
page            ,132

print_rop               equ     0
break_mem               equ     0
long_jump               equ     1
break_symdeb            equ     0
debug_ppnt              equ     0
break_wdeb386           equ     0

title		Memory BitBLT Compiler
.286c
;
.xlist
incDrawMode = 1
include         gdidefs.inc
include 	CMACROS.INC
include         debug.inc
include 	TIGA.INC
include         EXTERNS.INC
include         BITBLT.MAC

;
;Define these variables so that MACROS.MAC will define the private check stack.
;
?CHKSTK 	 = 1
?CHKSTKPROC	macro
		endm
;
include 	MACROS.MAC
.list
;
;
;Because the various combinations of BLTing to main memory are so numerous,
;we need to compile the BLT to a variable area of memory laid aside (BLTProc).
;What we do, is perform all of the starting byte, mask, and brush calculations
;statically, then compile the line loop to the BLTProc area.
;
;It is desirable on the host side (because of 80x86 mechanics), to read
;our bitmap starting on a word boundry.  In addition, the host port
;interface on the 34010 can only receive word lengthed data in its
;"auto-increment" mode.  Therefore, we will deal totally in words for the BLT.
;
;Our first task is to call the routine which calculates the starting addresses
;of the destination memory bitmap (if present):
;
	assumes ds,Data

.list
;
subttl		Data Declarations
page +
sBegin		Data
;
;Include table ROP.INC here:
;
.xlist
include 	ROP.INC
.list
;
sEnd		Data

;
sBegin		Code
assumes 	cs,Code
assumes 	ds,Data
;
;
externW 	_cstods 			;in BITBLT.ASM
externNP	CalcMemoryDest			;in BLTCALC.ASM
externNP	CalcMemorySource		;in BLTCALC.ASM
externNP	GetMemoryBrush			;in BLTCALC.ASM
externNP	MonoMemoryBLT			;in MONOBLT.ASM
externNP	ExpandBitmap			;in EXPAND.ASM
externNP	ShrinkBitmap			;in SHRINK.ASM
externNP	ColourMemoryBLT 		;in COLORBLT.ASM
externNP	MemoryBrush			;in MEMBRUSH.ASM
;
externFP	AllocDSToCSAlias	;imported from KERNEL
externFP	FreeSelector		;imported from KERNEL
;
public	SrcBrushFunctionTable
SrcBrushFunctionTable	label	byte
	db	88h				;this is MOV AL,xx (replace)
	db	20h				;this is AND AL,xx
	db	08h				;this is OR AL,xx
	db	30h				;this is XOR AL,xx
;
public	DstFunctionTable
DstFunctionTable	label	byte
	db	8ah				;this is MOV AL,ES:[DI]
	db	22h				;this is AND AL,ES:[DI]
	db	0ah				;this is OR AL,ES:[DI]
	db	32h				;this is XOR AL,ES:[DI]
;
;
cProc		BitBLTDummy,<FAR>
;
	include BITBLT.INC			;setup stack frame
;if	debug_ppnt
;	localW	call_count
;endif
;
cBegin		<nogen>
cEnd		<nogen>
;
;
subttl		General Purpose Code Fragments
page +
BrushFetchForwards:
	push	si			;save what's in SI
	lea	si,TempPBrush		;
        add     si,BrushCounter         ;now SS:SI points to line of brush
        inc     BrushCounter            ;bump the brush counter
        and     BrushCounter,7          ;save updated counter
	mov	bl,ss:[si]		;get line of brush
	pop	si			;restore saved SI
GetLEN	BrushFetchForwards
;
;
BrushFetchBackwards:
	push	si			;save what's in SI
	lea	si,TempPBrush		;
        add     si,BrushCounter         ;now SS:SI points to line of brush
        dec     BrushCounter            ;bump the brush counter
        and     BrushCounter,7
	mov	bl,ss:[si]		;get line of brush
	pop	si			;restore saved SI
GetLEN	BrushFetchBackwards
;
;
FetchSolidColor8Brush:
        mov     bl,byte ptr TempPBrush.pbsColor
GetLEN  FetchSolidColor8Brush
;
;
FetchColor8Brush:
        mov     bx,CP_yStart
        and     bx,63
        add     CP_yStart,8             ; Index to next Y line
        add     bx,CP_PatStart          ; Get start of patterm
        mov     CP_Offset,bx            ; Save this lines start index
        mov     bx,CP_xStart            ; Get X Offset
        mov     CP_XCount,bx            ; Reset the X count
GetLEN  FetchColor8Brush

;
;
BrushRotateForward:
	push	cx			;save whatever's in CL
	mov	cl,BrushRotateFactor	;
	rol	bl,cl			;rotate first bit of brush into place
	pop	cx			;restore CX
GetLEN	BrushRotateForward
;
;
BrushRotateBackward:
	push	cx			;save whatever's in CL
	mov	cl,BrushRotateFactor	;
	ror	bl,cl			;rotate first bit of brush into place
	pop	cx			;restore CX
GetLEN	BrushRotateBackward
;
;
SrcHugeLineLoopLogicForward:
	pop	si				;restore start of line
	add	si,SrcBytesPerLine		;bump to next line
	dec	SrcScanlinesLeftInSeg		;do we need to change segments?
	jnz	SHLFEndofLoop			;nope, go check destination
        pop     bx                              ;get saved DI
        pop     ax                              ;get remaining count
        push    ax                              ;back it goes
        push    bx                              ;back it goes
        dec     ax                              ;see if its '1'
        jz      SHLFEndofLoop
	mov	si,SrcScanlinesPerSeg		;reset SrcScanlinesLeft
	mov	SrcScanlinesLeftInSeg,si	;
	mov	si,ds				;bump to next 64K segment

if      no_hard_inc
	add	si,SrcSegmentAdjust
else
	add	si,1000h			;
endif	;no_hard_inc

	mov	ds,si				;
	xor	si,si				;and reset to start of line
;
SHLFEndofLoop:
GetLEN	SrcHugeLineLoopLogicForward
;
SrcHugeLineLoopLogicBackward:
	pop	si				;restore start of line
	sub	si,SrcBytesPerLine		;bump to next line
	dec	SrcScanlinesLeftInSeg		;do we need to change segments?
	jnz	SHLBEndofLoop			;nope, go check destination
        pop     bx                              ;get saved DI
        pop     ax                              ;get remaining count
        push    ax                              ;back it goes
        push    bx                              ;back it goes
        dec     ax                              ;see if its '1'
        jz      SHLBEndofLoop
	mov	si,SrcScanlinesPerSeg		;reset SrcScanlinesLeft
	mov	SrcScanlinesLeftInSeg,si	;
	mov	ax,ds				;bump to next 64K segment

if	no_hard_inc
	sub	ax,SrcSegmentAdjust
else
	sub	ax,1000h			;
endif	;no_hard_inc

	mov	ds,ax				;
	mov	ax,SrcBytesPerLine		;get to start of last line
	dec	si				;point to last line
	mul	si				;now AX has offset of last line
	mov	si,ax				;now DS:SI --> last line
;
SHLBEndofLoop:
GetLEN	SrcHugeLineLoopLogicBackward
;
;
DstHugeLineLoopLogicForward:
	pop	di				;restore start of line
	add	di,DstBytesPerLine		;bump to next line
        dec     DstScanlinesLeftInSeg           ;do we need to change segments?
	jnz	DHLFEndofLoop			;nope
        pop     ax                              ;get remaining count
        push    ax                              ;back it goes
        dec     ax                              ;see if its '1'
        jz      DHLFEndofLoop
	mov	di,DstScanlinesPerSeg		;reset DstScanlinesLeft
	mov	DstScanlinesLeftInSeg,di	;
	mov	ax,es				;bump to next 64K segment

if	no_hard_inc
	add	ax,DstSegmentAdjust
else
	add	ax,1000h			;
endif	;no_hard_inc

	mov	es,ax				;
	xor	di,di				;point to start of next line
;
DHLFEndofLoop:
	pop	cx				;restore line loop counter
GetLEN	DstHugeLineLoopLogicForward
;
;
DstHugeLineLoopLogicBackward:
	pop	di				;restore start of line
	sub	di,DstBytesPerLine		;bump to next line
	dec	DstScanlinesLeftInSeg		;do we need to change segments?
	jnz	DHLBEndofLoop			;nope
        pop     ax                              ;get remaining count
        push    ax                              ;back it goes
        dec     ax                              ;see if its '1'
        jz      DHLBEndofLoop
	mov	di,DstScanlinesPerSeg		;reset DstScanlinesLeft
	mov	DstScanlinesLeftInSeg,di	;
	mov	ax,es				;bump to next 64K segment

if	no_hard_inc
	sub	ax,DstSegmentAdjust
else
	sub	ax,1000h			;
endif	;no_hard_inc

	mov	es,ax				;
	mov	ax,DstBytesPerLine		;get to start of last line
	dec	di				;point to last line
	mul	di				;now AX has offset of last line
	mov	di,ax				;now ES:DI --> last line
;
DHLBEndofLoop:
	pop	cx				;restore line loop counter
GetLEN	DstHugeLineLoopLogicBackward
;
;
SrcLineLoopLogicForward:
	pop	si				;restore start of line
	add	si,SrcBytesPerLine		;bump to next line
GetLEN	SrcLineLoopLogicForward
;
;
SrcLineLoopLogicBackward:
	pop	si				;restore start of line
	sub	si,SrcBytesPerLine		;bump to next line
GetLEN	SrcLineLoopLogicBackward
;
;
DstLineLoopLogicForward:
	pop	di				;restore start of line
	add	di,DstBytesPerLine		;bump to next line
	pop	cx
GetLEN	DstLineLoopLogicForward
;
;
DstLineLoopLogicBackward:
	pop	di				;restore start of line
	sub	di,DstBytesPerLine		;bump to next line
	pop	cx
GetLEN	DstLineLoopLogicBackward
sEnd		Code
;
;
sBegin		Data
assumes 	cs,Data
;
;Since these fragments are compiled during CompileRop, when DS --> Data, we
;must put 'em into the Data segment.
;
NextColor8Pixel:
        mov     bx,CP_XCount
        and     bx,7
        inc     CP_XCount
        add     bx,CP_Offset            ; Get Current Offset
        mov     bl,ss:[bx]              ; Get this loop's pixel
GetLEN  NextColor8Pixel

;
sEnd		Data
;
;
subttl		Memory BitBLT Dispatcher
page +
sBegin		Code
assumes         cs,Code
assumes         ds,Nothing
;
externW         _cstods                         ;in colour.ASM
;
cProc		MemBLT,<NEAR,PUBLIC>
cBegin		<nogen>
        assumes ds,Data

if print_rop
        mov     dx,seg_Rop              ;get the raster op code into DX
        mov     dh,dl
        mov     al,' '
        mov     ah,0eh
        int     10h
        shr     dh,4
        add     dh,'0'
        cmp     dh,'9'
        jle     prok1
        add     dh,'A'-'0'-10
prok1:  mov     ah,0eh
        mov     al,dh
        int     10h
        and     dl,0fh
        add     dl,'0'
        cmp     dl,'9'
        jle     prok2
        add     dl,'A'-'0'-10
prok2:  mov     ah,0eh
        mov     al,dl
        int     10h
        mov     ax,0e00h + ' '
        int     10h
endif
if      break_mem
        int     1
endif

; First, get and save the length of the ROP and the operands contained within:
	cld				;set direction forward
        mov     ds,cs:_cstods
	cCall	CrackRopandDrawMode	;go get the Rop parse stuff
	jnc	contxx

        jmp     MBGoodAbort             ;if failure or NOP, get out now
contxx:

; We know we have mem to mem, patch in the required locals
	lds	si,lpDstDev		;point DS:SI at the destination
        mov     ax,ds:[si].bmType       ;get the destination type
	mov	DstBitmapType,ah	;save this for later
        mov     cl,ds:[si].bmBitsPixel  ;get the colour format
	mov	DstColourFormat,cl	;save it

	test	BoardBltFlags,SrcPresent;
        jz      skip_srclook            ;there's no source involved, continue
        lds     si,lpSrcDev             ;get source's PDevice
        mov     ax,ds:[si].bmType       ;get the destination type
        mov     SrcBitmapType,ah        ;save this for later
        mov     cl,ds:[si].bmBitsPixel  ;get the colour format
        mov     SrcColourFormat,cl      ;save it
skip_srclook:

        mov     ds,cs:_cstods
	cCall	CalcMemoryDest		;go do calculations on the destination
;
;Now, determine whether a source is involved in the BLT and calculate its
;parameters:
;
	test	BoardBltFlags,SrcPresent;
	jz	MBCalculateBrush	;there's no source involved, continue
;
	cCall	CalcMemorySource	;go do calculations on the source
;
public	MBCalculateBrush
MBCalculateBrush:
	test	BoardBltFlags,PatternPresent
	jz	MBDispatch		;there's no brush to setup
;
	cCall	GetMemoryBrush		;go prepare the brush for the loop
;
public	MBDispatch
MBDispatch:
;
;First, allocate the space on the stack for the BLT, we'll allow for
;200 bytes of a BLT.  This should be big enough for any BLT that we'd
;encounter.  We also allocate an extra 64 bytes for pushes and pops that
;we'll do in the course of compiling and executing the BLT.  If there's
;not enough room, we just dump out of the BLT.
;
	mov	StackLocationSave,sp	;save the
	?CHKSTKPROC  264		;see if there's enough room on stack
if	long_jump
	jnc	@F
	jmp	MBExit
@@:
else
	jc	MBExit			;if no room, dump out now
endif
;
;Now, make ES:DI --> compiled code area on the stack.
;
	add	sp,64			;pass over our "local" stack (see above)
	mov	di,sp			;get address of BLT into DI
	mov	off_BLTProcAddr,di	;save it for call
;
	mov	ax,ss			;Get an alias for the SS, and save
	cCall	AllocDSToCSAlias,<ax>	;  it for the call.
	mov	seg_BLTProcAddr,ax	;
;
	mov	ax,ss		;Still need the SS in ES.
	mov	es,ax		;
;
;All of our source code fragments which we compile are in the
;Code segment.	Thus, we'd better make DS point there!
;
	mov	ax,cs			;
	mov	ds,ax			;
	assumes ds,Code
;
;Now we need to dispatch to the correct routine, depending on the attributes
;of the bitmaps:
;
	test	BoardBltFlags,SrcPresent;is there a source for this BLT?
	jnz	MBSourceInvolved	;yes, go dispatch for it
;
;There's only a brush involved, go set it up:
;
	cCall	MemoryBrush		;
	lea	si,TempPBrush		;make DS:SI --> Brush
	mov	ax,ss			;
	mov	ds,ax			;
;
	jmp	short MBCallBLT		;
;
public	MBSourceInvolved
MBSourceInvolved:
;
;Check whether we setup a shrink, expand, or same format BLT:
;
	mov	cl,DstColourFormat	;
	mov	ch,SrcColourFormat	;
	dec	cl			;make them offset from 0
	dec	ch			;
	mov	bx,CodeOFFSET MonoMemoryBLT
	jcxz	MBCallSrcRoutine	;is it mono to mono? CX=0 if it is
	cmp	cl,ch			;
	mov	bx,CodeOFFSET ExpandBitmap
        ja      MBCallSrcRoutine        ;it's an expand
	mov	bx,CodeOFFSET ShrinkBitmap
	jb	MBCallSrcRoutine	;it's a shrink
	mov	bx,CodeOFFSET ColourMemoryBLT
					;it's a colour to colour BLT
;
public	MBCallSrcRoutine
MBCallSrcRoutine:
;
	cCall	bx			;call the proper compiler
	lds	si,SrcBitmapAddr	;get address of source start line

public	MBCallBLT
MBCallBLT:
	mov	cx,yExt 		;set line loop counter
	les	di,DstBitmapAddr	;get address of destination start line
        call    dword ptr [BLTProcAddr] ;go do the inner loop!
	cld				;always reset this before leaving
;
public	MBExit
MBExit:
	mov	sp,StackLocationSave	;restore the stack to the way it was
;
	mov	ax,seg_BLTProcAddr	;Free up the SS alias.
	cCall	FreeSelector,<ax>	;

MBGoodAbort:
        mov     ax,1
        clc
MBAbort:
;
cEnd
;
;
subttl		Get Raster Op Parse String and DrawMode Parameters
page +
cProc		CrackRopandDrawMode,<NEAR,PUBLIC>
;
cBegin
;
;Exit:
;       DS is trashed upon return.
;	Carry set if error and clear if no error.
;
	assumes ds,Data
	mov	BoardBltFlags,0 	;initialise the flags
	mov	dx,seg_Rop		;get the raster op code into DX

        or      dl,dl                   ;do we have a "complement" ROP? (80h?)
	jns	CRADGotRop		;no, we use the ROP as is
	not	dl			;otherwise complement the ROP code
	or	dl,dl			;is the ROP destination white?
	jnz	CRADGotRop		;nope, continue
	mov	ParseStringOffset,DataOFFSET DestWhite
					;special case destination white
	mov	ParseStringLength,DestWhiteLen
	mov	seg_Rop,dx		;and pretend we're not above 80h (so
					;we don't NOT later)
	jmp	short CRADGetDrawModeColours
;
CRADGotRop:
	mov	ax,dx			;copy the ROP code into AX
	mov	si,dx			;for multiplication by 3
	shl	ax,1			;multiply ROP code by 3 bytes per
					;table entry
	add	si,ax			;get pointer to ROP table entry
        add     si,OFFSET BoardBltRopTable
					;add on the table base offset
;
;Now DS:SI points to the first byte of the ROP table entry.
;DX still contains the ROP code.
;
	lodsw				;get the address of the parse string
	mov	ParseStringOffset,ax	;save the address of the string
	lodsb				;get the length and operands present
	xor	cx,cx			;clear CX
	mov	cl,al			;get the length of the parse string
	and	cl,0fh			;into CX
	and	al,0f0h 		;isolate the operands present
	jnz	CRADCheckTrailingNOT	;if there are operands, continue
	xor	ax,ax			;set error return code
	stc				;flag an error
	jmp	short CRADExit		;and get out now
;
CRADCheckTrailingNOT:
;
;If there is a trailing NOT in the ROP, we can take a shortcut if the ROP code
;is above 80h.	Since we must NOT ROPs above 80h, a trailing NOT present will
;cause a cancellation and can be eliminated.  It is well worth testing for
;this here.
;
	or	al,al			;is the trailing NOT flag set?
	jns	CRADSaveRopCount	;nope, continue
	cmp	seg_Rop,80h		;is the ROP code above 80h?
	jb	CRADSaveRopCount	;nope, continue on normally
	dec	cx			;otherwise, bump down the parse string
					;length so we won't see the trailing
					;NOT
	mov	seg_Rop,dx		;and pretend our ROP is below 80h so
					;we won't do the "above 80H" NOT
;
CRADSaveRopCount:
	stc				;assume there's nothing to do
	jcxz	CRADExit		;there's nothing to do, get out
	mov	ParseStringLength,cx	;save the length of our parse string
	or	BoardBltFlags,al	;save the operands present
;
CRADGetDrawModeColours:
;
;For monochrome --> colour and colour --> monochrome conversions, we need
;the background and foreground colours contained in the DrawMode.
;
        lds     si,lpDrawMode           ;get passed DrawMode
        assumes ds,nothing
;
;   Check for NULL drawmode ptr.  If NULL, set foreground to 0xFFFF and 
;   background to 0x0000.
;
        or      si,si
        jnz     ptr_not_null
        mov     ax,ds
        or      ax,ax
        jnz     ptr_not_null
;   drawmode ptr is NULL
        mov     BackgroundColour,ax     ;set background to 0
        dec     ax
        mov     ForegroundColour,ax     ;set foreground to all 1's
        jmp     set_success
ptr_not_null:
;   Valid drawmode ptr
        mov     ax,wptr [si].bkColor    ;get the background colour
        mov     BackgroundColour,ax     ;save it
        mov     ax,wptr [si].TextColor  ;as well as the foreground colour
        mov     ForegroundColour,ax     ;save it
set_success:
        clc                             ;set success return
;
CRADExit:
cEnd
;
;
subttl		Brush Fetch Compiler
page +
cProc		BrushFetch,<NEAR,PUBLIC>
;
cBegin
;
;Upon entry:
;	DL will have the 2's bit set if we're going in a negative Y direction.
;	DL will have the 1's bit set if we're going in a negative X direction.
;	BrushCounter has already been set to 0.
;

        cmp     DstColourFormat,1
        jnz     color_dest
        jmp     short BFExit            ; Punt on Mono Dest
color_dest:
        cmp     DstColourFormat,4
        jnz     color8_dest
        jmp     short BFExit            ; Punt on 4 Bpp Dest

color8_dest:
        test    BrushStyle,80h          ; If pattern brush
        jnz     BPC8_ColorPat           ;     then complex fetch
        Compile FetchSolidColor8Brush   ; This is a trivial case
        jmp     short BFExit

BPC8_ColorPat:
;
; NOTE: Color Blits Only Support Forward Blit Directions for now
;
        Compile FetchColor8Brush
        jmp     short BFExit

;
BFExit:
cEnd
;
;
subttl		The Memory BitBLT Raster Operation Compiler
page +
cProc		CompileRop,<NEAR,PUBLIC>,<ds,si>
;
cBegin
;
;We parse the raster operation into the BLT.
;
;Entry:
;	ES:DI --> address to compile Rop to.
;
;Unless the first operation performed during the Rop is a replace, we must
;compile a fetch of the destination.
;
	mov	ds,cs:_cstods		;make DS:SI --> parse string
	mov	si,ParseStringOffset	;
	mov	al,[si] 		;get the first operation
	cmp	al,1			;is it a unary NOT?
	je	CRFetchDest		;yes, go fetch the destination
	shr	al,4			;get operation into low 4 bits
	or	al,al			;is the first operand a SrcReplace?
.errnz		ReplaceMode
	jz	CRSetupLoop		;yes, no need to compile a dest fetch
;
;We need to special case DEST BLACK and DEST WHITE:
;
	cmp	al,BlackMode		;are we black?
	jne	CRCheckForDestWhite	;nope, try for white
	mov	ax,0c030h		;this is XOR AL,AL
	stosw				;compile it
	jmp	CRExit			;and we're done!
;
public	CRCheckForDestWhite
CRCheckForDestWhite:
	cmp	al,WhiteMode		;are we white?
	jne	CRFetchDest		;nope, go compile a destination fetch
	mov	ax,0ffb0h		;this is MOV AL,FFH
	stosw				;compile it
	jmp	CRExit			;and we're done!
;
public	CRFetchDest
CRFetchDest:
	mov	ax,8a26h		;8A26H, 05H is a mov al,es:[di]
	stosw				;
	mov	al,05h			;
	stosb				;
;
CRSetupLoop:
	mov	cx,ParseStringLength	;get the length of the parse string
;
;Now DS:SI points to the first byte of the ROP table entry and CX contains
;the length of our parse string.
;
public	CRLoop
CRLoop:
	push	cx			;save the loop counter
	lodsb				;get the next ROP to do into AL
					;the low 4 bits contain the operand,
					;the high 4 bits contain the function
	push	si			;save pointer to next operation
	shr	al,1			;get unary NOT flag into carry
	jnc	CRBinaryOp		;it's not a NOT, go check other ops
;
CRNotOperation:
;
;The destination byte is in AL.  We compile a NOT AL instruction onto the
;BLT.
;
	mov	ax,0d0f6h		;this is NOT AL
	stosw				;compile it
	jmp	CREndLoop		;and go get next ROP!
;
public	CRBinaryOp
CRBinaryOp:
;
;At this point:
;	Source operand flag is about to be shifted into carry from AL
;	Bits 6, 5, 4, & 3 have the mix mode.
;
	shr	al,1			;get the source flag into carry
	jnc	CRPattern		;the operand isn't a source
	shr	al,2			;get function into lowest part of AL
;
;Our function can be one of 4 possibilities:
;	Replace result with source (0).
;	AND result with source (1).
;	OR result with source (8).
;	XOR result with source (10).
;
;Since this is true, we can do a bit of rotating around to get the proper
;operation to do and perform a table lookup to get the proper action.
;
ConvertGSPFunction
	mov	bx,CodeOFFSET SrcBrushFunctionTable
	xlat	cs:SrcBrushFunctionTable;get actual operation suffix
	mov	ah,0e0h 		;this is "AH to AL" prefix
	stosw				;compile it
	jmp	CREndLoop		;and go get next ROP
;
public	CRPattern
CRPattern:
	shr	al,1			;get the pattern flag into carry
	jc	could_be_pattern	;the operand is a pattern
	jmp	CRDest

could_be_pattern:
;
;Back in GetMemoryBrush, we unset the "pattern present" flag if the passed
;brush was hollow.  We therefore need to check this now, and if the brush
;is hollow, skip the processing altogether.
;
	test	BoardBltFlags,PatternPresent
	jnz	CRPatternPresent	;it's a pattern
	jmp	CREndLoop		;the brush was hollow, it's a NOP
;
CRPatternPresent:
	shr	al,1			;get function into lowest part of AL
;
;The mono to colour brush translation is done as part of the Rop.  First,
;check whether the destination of this BLT is monochrome.  If it is,
;simply perform the Rop between the brush bits in BL and the result
;in AL:
;
        cmp     DstColourFormat,1       ;is result bitmap monochrome?
	jne	CRPColourDest		;nope, go do a mono-->colour convert
;
;Our function can be one of 4 possibilities:
;	Replace result with brush (0).
;	AND result with brush (1).
;	OR result with brush (8).
;	XOR result with brush (10).
;
;Since this is true, we can do a bit of rotating around to get the proper
;operation to do and perform a table lookup to get the proper action.
;
ConvertGSPFunction
	mov	bx,CodeOFFSET SrcBrushFunctionTable
	xlat	cs:SrcBrushFunctionTable;get actual operation suffix
	mov	ah,0d8h 		;this is "BL to AL" prefix
	stosw				;compile it
	jmp	short CREndLoop		;and go get next ROP
;
public	CRPColourDest
CRPColourDest:
        cmp     DstColourFormat,4       ;is result bitmap 4 Bpp?
        jnz     CRPColor8Dest
        jmp     short CRExit            ; Punt on 4 Bpp

CRPColor8Dest:
        test    BrushStyle,80h          ; If brush is solid
        jz      CRPCDCommon             ;     then we already have the color
        mov     si,DataOFFSET NextColor8Pixel
        mov     cx,NextColor8PixelLen
	rep	movsb
;
CRPCDCommon:
	ConvertGSPFunction
	mov	bx,CodeOFFSET SrcBrushFunctionTable
	xlat	cs:SrcBrushFunctionTable;get actual operation suffix
	mov	ah,0d8h 		;this is "Bl to AL" prefix
	stosw				;compile it
	jmp	short CREndLoop		;and go get next ROP
;
public	CRDest
CRDest:
	shr	al,1			;get the destination flag into carry
	jnc	CREndLoop		;it's an error.... just punt
;
;The result byte will be in AL.  Do a direct function with the
;destination bitmap in ES:[DI].
;
;Our function can be one of 4 possibilities:
;	Replace result with dest (0).
;	AND result with dest (1).
;	OR result with dest(8).
;	XOR result with dest (10).
;
;Since this is true, we can do a bit of rotating around to get the proper
;operation to do and perform a table lookup to get the proper action.
;
	ConvertGSPFunction
	mov	bx,CodeOFFSET DstFunctionTable
	xlat	cs:DstFunctionTable	;get actual operation suffix
	mov	ah,al			;get it into high byte
	mov	al,26h			;this is ES:[DI] --> AL prefix
	stosw				;compile it
	mov	al,05h			;this is "ES:[DI] to AL" suffix
	stosb				;compile it
;
public	CREndLoop
CREndLoop:
	pop	si			;restore saved registers
	pop	cx			;
	dec	cx			;do a loop maneuver
	jcxz	CRCheckComplementRop	;
	jmp	CRLoop			;go decode next operation
;
public	CRCheckComplementRop
CRCheckComplementRop:
	cmp	seg_Rop,80h		;have we a ROP from 80H to FFH?
	jb	CRExit			;nope, we can get out!
;
;The destination byte is in AL.  We compile a NOT AL instruction onto the
;BLT.
;
	mov	ax,0d0f6h		;this is NOT AL
	stosw				;compile it
;
public	CRExit
CRExit:
cEnd
;
;
subttl		End of Line Looping Logic for MEMBLTs
page +
cProc		EndLineLoopLogic,<NEAR,PUBLIC>
;
cBegin
;
;This proc does 2 things:
;
;First:
;	It decides whether to call the small or huge bitmap next line logic.
;	It also decides whether to call the forward or backward line logic.
;
;Second:
;	It compiles the following looping logic:
;		dec    cx
;		jcxz   EndOfLoop
;		jmp    StartLineLoop
;		ret
;			OR
;		loop	StartLineLoop
;
;Entry:
;	DL will have the 2's bit set if we're to go backwards.
;
	test	BoardBltFlags,SrcPresent	;any source?
	jz	ELLLDest			;nope, continue
	cmp	SrcScanlinesPerSeg,0		;is this a small source?
	je	ELLLSmallSrc			;yes, compile small source stuff
	test	dl,2				;are we going bottom to top?
	jz	ELLLHugeSrcForward		;nope, go top to bottom
	Compile SrcHugeLineLoopLogicBackward
	jmp	short ELLLDest			;and continue
;
ELLLHugeSrcForward:
	Compile SrcHugeLineLoopLogicForward
	jmp	short ELLLDest			;
;
ELLLSmallSrc:
	test	dl,2				;are we going bottom to top?
	jz	ELLLSrcForward			;nope, going top to bottom
	Compile SrcLineLoopLogicBackward
	jmp	short ELLLDest			;continue
;
ELLLSrcForward:
	Compile SrcLineLoopLogicForward
;
ELLLDest:
	cmp	DstScanlinesPerSeg,0		;is this a small dest?
	je	ELLLSmallDest			;yes, compile small dest stuff
	test	dl,2				;are we going bottom to top?
	jz	ELLLHugeDstForward		;nope, go top to bottom
	Compile DstHugeLineLoopLogicBackward
	jmp	short ELLLEndLoopLogic		;continue
;
ELLLHugeDstForward:
	Compile DstHugeLineLoopLogicForward
	jmp	short ELLLEndLoopLogic		;continue
;
ELLLSmallDest:
	test	dl,2				;are we going bottom to top?
	jz	ELLLDstForward			;nope, going top to bottom
	Compile DstLineLoopLogicBackward
	jmp	short ELLLEndLoopLogic		;continue
;
ELLLDstForward:
	Compile DstLineLoopLogicForward
;
ELLLEndLoopLogic:
;
;First, calculate the displacement from the current instruction to the
;beginning of the line loop:
;
	mov	bx,LineLoopStartAddr		;now AX has addr to loop to
	sub	bx,di				;
	dec	bx				;this is for LOOP instruction
	dec	bx				;this is for displacement byte
;
;Now decide whether we can use a loop or need to do a JCXZ maneuver:
;
	cmp	bx,-127 			;can we do a loop?
	jl	ELLLMustUseJCXZ 		;nope, do it slowly
	mov	al,0e2h 			;this is LOOP
	stosb					;
	mov	al,bl				;now get displacement
	stosb					;
	jmp	short ELLLExit			;we're done
;
public	ELLLMustUseJCXZ
ELLLMustUseJCXZ:
	mov	al,49h				;this is DEC CX
	stosb					;
	mov	ax,03e3h			;this is JCXZ $+3
	stosw					;
	mov	al,0e9h 			;this is JMP long
	stosb					;
	mov	ax,bx				;now store the displacement
	sub	ax,4				;correct displacement
	stosw					;
;
ELLLExit:
	mov	al,0cbh 			;this is RETF
	stosb					;that's the loop!
cEnd
;
;
sEnd		Code
end
