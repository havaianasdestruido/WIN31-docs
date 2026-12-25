	title	Brute - Dot Matrix Printer Support Code
	%out	brute
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: brute.asm
;
; Dot Matrix Printer Support Code
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdiobj.inc
	include gditype.inc
	include gdibitm.inc
	include gdiinfo.inc
	include gdidc.inc
	include	gdilfont.inc
	include	gdipfont.inc
	.list

BruteOV equ	4			;Brute overhead: FAR ret address
					;  two pushed registers

sBegin	data

	extrn	hScreenDC:word		;Handle to a screen DC.
	ExternW	TargetPDevice
	ExternW	hDIBDC			; handle to a DIB driver DC

sEnd	data


CreateSeg _DOTMATRIX,nres,byte,public,CODE
sBegin	nres
assumes CS,nres
assumes	ds,data
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmExtTextOut(LPSTR,short,short,LPSTR,LPSTR,short,LPSTR,
;			    LPSTR,LPSTR,LPINT,LPRECT,short)
; LPSTR lpDestBitmap;
; short x, y;
; LPSTR lpclipRect, lpString;
; short count;
; LPSTR lpFont, lpDrawMode, lpXform;
; LPINT lpCharOffsets;
; LPRECT lpOpaque;
; short options;
;
; The given Strblt call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
;
; TargetPDevice-- what's it all about?  it was added in order to allow
; tracking differences between the capabilities of the target device
; (ie the printer) and the actual output device (the display).
;
; with it, we can detect the case in which the target device claims
; to not simulated emboldening, while the actual output device does support
; the simulation.  letting the call simply go through would result in
; the sting being emboldened, but GDI simulations would still try to 
; simulate things on top of this, resulting in another strblt, which
; would be emboldened by the display driver as well.
;
; what happens is that if the target and output devices do not agree
; on the capabilities, the font's transform is changed to pretend that
; the font does not need emboldening and/or italics, resulting in GDI's
; performing of the simulations (instead of the display driver).
;
; NOTE:
; it is assumed that the target device does not claim any capabilities
; beyond those of the output device (the display).
;
; right now, we only deal with emboldening and italics simulations.
; 
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 17:52:45	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;  Monday 1-January-1990 15:42   -by-   Ron Gery [rong]
; added TargetPDevice hack
;  Weds 27-Jun-1990	       -by- Craig Critchley [craigc]
; changed to dmExtTextOut from dmStrBlt
;-----------------------------------------------------------------------;

cProc	dmExtTextOut,<FAR,PUBLIC,EXPORTED>,<si,di>

	parmd	lpDestBitmap
	parmw	x
	parmw	y
	parmd	lpclipRect
	parmd	lpString
	parmw	count
	parmd	lpFont
	parmd	lpDrawMode
	parmd	lpXform
	parmD	lpCharWidths
	parmD	lpOpaqueRect
	parmW	wOptions

	LocalW	oldAccel
	LocalW	oldWeight
	LocalB	oldItalic

cBegin
	mov	oldAccel,0		; assume no changes

	les	bx,lpXform
	mov	ax,es:[bx].ftAccelerator
	test	ax,(TC_EA_DOUBLE OR TC_IA_ABLE)	; any simulations?
	jz	make_real_call			;   nope.  nothing special

	mov	oldAccel,ax		; save original values
	mov	cl,es:[bx].ftItalic
	mov	oldItalic,cl
	mov	cx,es:[bx].ftWeight
	mov	oldWeight,cx

	mov	si,hScreenDC
	LMHtoP	si
	mov	si,[si].pPDeviceBlock	; pdevice of actual output device
	mov	di,TargetPDevice	; pdevice of target device

	test	ax,TC_EA_DOUBLE			; emboldening?
	jz	not_simulating_bold
	test	[si].dpText,TC_EA_DOUBLE	; actual device simulate?
	jz	not_simulating_bold
	test	[di].dpText,TC_EA_DOUBLE	; target device simulate?
	jnz	not_simulating_bold

	mov	es:[bx].ftWeight,FW_NORMAL	; pretend it's not bold
	and	es:[bx].ftAccelerator,(NOT TC_EA_DOUBLE)

not_simulating_bold:
	test	ax,TC_IA_ABLE		; simulating italics?
	jz	make_real_call
	test	[si].dpText,TC_IA_ABLE	; actual device simulate?
	jz	make_real_call
	test	[di].dpText,TC_IA_ABLE	; target device simulate?
	jnz	make_real_call

	mov	es:[bx].ftItalic,0	; pretend it's not italicized
	and	es:[bx].ftAccelerator,(NOT TC_IA_ABLE)

make_real_call:
	Arg	<lpDestBitmap,x,y,lpclipRect,lpString,count>
	Arg	<lpFont,lpDrawMode,lpXForm>
	Arg	<lpCharWidths,lpOpaqueRect,wOptions>
	cCall	<far ptr RealdmExtTextOut>

	test	oldAccel,(TC_EA_DOUBLE OR TC_IA_ABLE)
	jz	dmstr_exit

	les	bx,lpXform
	mov	cx,oldAccel		; restore original values
	mov	es:[bx].ftAccelerator,cx
	mov	cx,oldWeight
	mov	es:[bx].ftWeight,cx
	mov	cl,oldItalic
	mov	es:[bx].ftItalic,cl

dmstr_exit:
cEnd


;--------------------------Public-Routine-------------------------------;
; RealdmStrBlt
;
; does the actual Brute part of the dmStrBlt call.
;
; Entry: what comes into dmStrBlt 	
;
; History:
;-----------------------------------------------------------------------;
cProc	dmStrBlt,<FAR,PUBLIC,EXPORTED>,<si,di>

	parmd	lpDestBitmap
	parmw	x
	parmw	y
	parmd	lpclipRect
	parmd	lpString
	parmw	count
	parmd	lpFont
	parmd	lpDrawMode
	parmd	lpXform

cBegin
	xor	ax, ax
	RegPtr	NULL, ax, ax

	Arg	lpDestBitmap
	Arg	x
	Arg	y
	Arg	lpclipRect
	Arg	lpString
	Arg	count
	Arg	lpFont
	Arg	lpDrawMode
	Arg	lpXform
	Arg	NULL		    ; lpCharWidths = NULL
	Arg	NULL		    ; lpOpaqueRect = NULL
	Arg	ax		    ; wOptions = NULL
	cCall	dmExtTextOut
cEnd

;--------------------------Public-Routine-------------------------------;
; dmExtTextOut
;
; History:
;	Jun 27 1990 CraigC  created
;-----------------------------------------------------------------------;

cProc	RealdmExtTextOut, <FAR, PUBLIC>

;    parmD   lpDestDev
;    parmW   wDestXOrg
;    parmW   wDestYOrg
;    parmD   lpClipRect
;    parmD   lpString
;    parmW   wCount
;    parmD   lpFontInfo
;    parmD   lpDrawMode
;    parmD   lpTextXForm
;    parmD   lpCharWidths
;    parmD   lpOpaqueRect
;    parmW   wOptions

cBegin	<nogen>

    mov     cx, 20 + BruteOV + (256 * OEMExtTextOut)
    jmp     Brute

cEnd	<nogen>

;--------------------------Public-Routine-------------------------------;
; dmGetCharWidth
;
; History:
;	Jun 27 1990 CraigC  created
;-----------------------------------------------------------------------;

cProc	dmGetCharWidth, <FAR, PUBLIC, EXPORTED>

;    parmD   lpDestDev
;    parmD   lpBuffer
;    parmW   wFirstChar
;    parmW   wLastChar
;    parmD   lpFontInfo
;    parmD   lpDrawMode
;    parmD   lpTextXForm

cBegin	<nogen>

    mov     cx, 12 + BruteOV + (256 * OEMCharWidths)
    jmp     Brute

cEnd	<nogen>

;--------------------------Public-Routine-------------------------------;
; dmStretchBlt
;
; History:
;   created
;  Thursday 20-September-1990 9:09   -by-   Ron Gery [rong]
;-----------------------------------------------------------------------;

cProc	dmStretchBlt, <FAR, PUBLIC, EXPORTED>

;	ParmD	lpDestDev
;	ParmW	DstX
;	ParmW	DstY
;	ParmW	DstXE
;	ParmW	DstYE
;	ParmD	lpSrcDev
;	ParmW	SrcX
;	ParmW	SrcY
;	ParmW	SrcXE
;	ParmW	SrcYE
;	ParmD	dwROP
;	ParmD	lpBrush
;	ParmD	lpDrawMode
;	ParmD	lpClipRect

cBegin	<nogen>

	mov	cx,20+BruteOV+(OEMStretchBlt*256)
	jmp	short Brute

cEnd	<nogen>

;--------------------------Public-Routine-------------------------------;
; dmDIBBits
;
; History:
;   created
;  Thursday 20-September-1990 9:09   -by-   Ron Gery [rong]
;-----------------------------------------------------------------------;

cProc	dmDIBBits, <FAR, PUBLIC, EXPORTED>

;	ParmD	lpDestDev
;	ParmW	GetOrSet
;	ParmW	nStartScan
;	ParmW	nNumScans
;	ParmD	lpBits
;	ParmD	lpBitmapInfo
;	ParmD	lpDrawMode
;	ParmD	lpTranslate

cBegin	<nogen>

	mov	cx,13+BruteOV+(OEMDIBBits*256)
	jmp	short Brute

cEnd	<nogen>

;--------------------------Public-Routine-------------------------------;
; dmStretchDIBits
;
; History:
;   created
;  Thursday 20-September-1990 9:09   -by-   Ron Gery [rong]
;-----------------------------------------------------------------------;

cProc	dmStretchDIBits, <FAR, PUBLIC, EXPORTED>

;	ParmD	lpDestDev
;	ParmW	wGetOrSet
;	ParmW	DstX
;	ParmW	DstY
;	ParmW	DstXE
;	ParmW	DstYE
;	ParmW	SrcX
;	ParmW	SrcY
;	ParmW	SrcXE
;	ParmW	SrcYE
;	ParmD	lpBits
;	ParmD	lpBitmapInfo
;	ParmD	lpTranslate
;	ParmD	dwROP
;	ParmD	lpBrush
;	ParmD	lpDrawMode
;	ParmD	lpClipRect

cBegin	<nogen>

	mov	cx,25+BruteOV+(OEMStretchDIB*256)
	jmp	short Brute

cEnd	<nogen>

;--------------------------Public-Routine-------------------------------;
; dmSetDIBToDev
;
; History:
;   created
;  Thursday 20-September-1990 9:09   -by-   Ron Gery [rong]
;-----------------------------------------------------------------------;

cProc	dmSetDIBToDev, <FAR, PUBLIC, EXPORTED>

;	ParmD	lpDevice
;	ParmW	DstX
;	ParmW	DstY
;	ParmW	nStartScan
;	ParmW	nNumScans
;	ParmD	lpClipRect
;	ParmD	lpDrawMode
;	parmD	lpBits
;	ParmD	lpBitmapInfo
;	ParmD	lpTranslate

cBegin	<nogen>

	mov	cx,16+BruteOV+(OEMDIBToScreen*256)
	jmp	short Brute

cEnd	<nogen>

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmBitBlt(LPSTR,short,short,LPSTR,short,short,short,
;			    short,DWORD,LPSTR,LPSTR)
; LPSTR lpDstDev;
; short DstxOrg;
; short DstyOrg;
; LPSTR lpSrcDev;
; short SrcxOrg;
; short SrcyOrg;
; short xExt;
; short yExt;
; DWORD Rop;
; LPSTR lpPBrush;
; LPSTR lpDrawMode;
;
; The given Bitblt call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
; Warnings:
; For this code to be able to correctly modify the second PDevice,
; we must be guaranteed that the PDevice will either null or valid.
; GDI must guarantee this for us, else we cannot fixup the field
; bmlpPDevice.
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 17:52:45	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmBitBlt,<FAR,PUBLIC, EXPORTED>

;	Parmd	lpDstDev		;--> to destination bitmap descriptor
;	Parmw	DstxOrg 		;Destination origin - x coordinate
;	Parmw	DstyOrg 		;Destination origin - y coordinate
;	Parmd	lpSrcDev		;--> to source bitmap descriptor
;	Parmw	SrcxOrg 		;Source origin - x coordinate
;	Parmw	SrcyOrg 		;Source origin - y coordinate
;	Parmw	xExt			;x extent of the BLT
;	Parmw	yExt			;x extent of the BLT
;	Parmd	Rop			;Raster operation descriptor
;	Parmd	lpPBrush		;--> to a physical brush (pattern)
;	Parmd	lpDrawMode		;--> to a drawmode

cBegin	<nogen>

	mov	cx,16+BruteOV+(OEMBitblt*256)
	errnz	OEMBitblt		;Must be zero
	jmp	short Brute


cEnd	<nogen>
page

page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmColorInfo(LPSTR,DWORD,LPSTR)
; LPSTR lpDevice;
; DWORD ColorIn;
; LPSTR lpPhysBits;
;
; The given ColorInfo call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 18:18:37	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmColorInfo,<FAR,PUBLIC, EXPORTED>

;	parmd	lpDevice		;Pointer to device
;	parmd	ColorIn 		;Input color (RGB or physical)
;	parmd	lpPhysBits		;Pointer to physical bit field

cBegin	<nogen>

	mov	cx,6+BruteOV+(OEMColorInf*256)
	jmp	short Brute

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmPixel(LPSTR,short,short,DWORD,LPSTR)
; LPSTR lpDevice;
; short X, Y;
; DWORD PhysColor;
; LPSTR lpDrawMode;
;
; The given Pixel call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmPixel,<FAR,PUBLIC, EXPORTED>

;	parmd	lpDevice
;	parmw	X
;	parmw	Y
;	parmd	PhysColor
;	parmd	lpDrawMode

cBegin	<nogen>

	mov	cx,8+BruteOV+(OEMPixel*256)
	jmp	short Brute

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmOutput(LPSTR,short,short,LPSTR,LPSTR,LPSTR,LPSTR,
;			    LPSTR,DWORD)
; LPSTR lpDstDev;
; short style, count;
; LPSTR lpPoints, lpPPen, lpPBrush, lpDrawMode, lpClipRect;
; DWORD StyleStuff;
;
; Dot matrix output support code.
; The given Output call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmOutput,<FAR,PUBLIC, EXPORTED>

;	parmd	lpDstDev		;--> to the destination
;	parmw	style			;Output operation
;	parmw	count			;# of points
;	parmd	lpPoints		;--> to a set of points
;	parmd	lpPPen			;--> to physical pen
;	parmd	lpPBrush		;--> to physical brush
;	parmd	lpDrawMode		;--> to a Drawing mode
;	parmd	lpClipRect		;--> to a clipping rectange if <> 0
;	parmd	StyleStuff		;Styled line magic numbers

cBegin	<nogen>

	mov	cx,14+BruteOV+(OEMOutput*256)
	jmp	short Brute

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmRealizeObject(LPSTR,short,LPSTR,LPSTR,LPSTR)
; LPSTR lpDevice;
; short Style;
; LPSTR lpInObj, lpOutObj, lpTextXForm;
;
; Dot matrix realize object support code.
; The given RealizeObject call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmRealizeObject,<FAR,PUBLIC, EXPORTED>

;	parmd	lpDevice		;Pointer to Device structure
;	parmw	Style			;Style of realization
;	parmd	lpInObj 		;Pointer to input (logical) object
;	parmd	lpOutObj		;Pointer to output (physical) object
;	parmd	lpTextXForm		;Pointer to a text transformation
					;  or (x,y) for brush realization
					;  Segment = y
					;  Offset = x

cBegin	<nogen>

	mov	cx,9+BruteOV+(OEMRealizeO*256)
	jmp	short Brute

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmEnumDFonts(LPSTR,LPSTR,LPSTR,LPSTR)
; LPSTR lpDevice, lpFaceName, lpCallbackFunc,lpClientData;
;
; Dot matrix enum device fonts support code.
; The given EnumDFonts call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmEnumDFonts,<FAR,PUBLIC, EXPORTED>

;	parmd	lpDevice		;Physical device
;	parmd	lpFaceName		;Face name
;	parmd	lpCallbackFunc		;Callback function
;	parmd	lpClientData		;Data to pass the callback function


cBegin	<nogen>

	mov	ax,1			;This is a nop for this driver
	ret	16

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmEnumObject(LPSTR,short,LPSTR,LPSTR)
; LPSTR lpDevice;
; short style;
; LPSTR lpCallBackFunction, lpClientData;
;
; Dot matrix enum object support code.
; The given EnumObj call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmEnumObj,<FAR,PUBLIC, EXPORTED>

;	parmd	lpDevice
;	parmw	style
;	parmd	lpCallBackFunction
;	parmd	lpClientData

cBegin	<nogen>

	mov	cx,7+BruteOV+(OEMEnumObj*256)
	jmp	short Brute

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL dmScanLR(LPSTR,short,short,DWORD,short)
; LPSTR lpDevice;
; short x, y;
; DWORD Color;
; short DirStyle;
;
; Dot matrix scanLR support code.
; The given ScanLR call is passed off to the Display Driver for
; processing.  The bmlpPDevice is modified to be null, so the device
; (if it checks) can do whatever default processing it wants.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmScanLR,<FAR,PUBLIC, EXPORTED>

;	parmd	lpDevice
;	parmw	x
;	parmw	y
;	parmd	Color
;	parmw	DirStyle

cBegin	<nogen>

	mov	cx,7+BruteOV+(OEMScanLR*256)
;	jmp	short Brute
	errn$	Brute

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL Brute()
;
;	Entry:	ch = offset in the LDevice of the OEM function to call
;		cl = # of parameter words to move, + overhead
;
;	Exit:	ax = return code from the OEM layer
;
;	Uses:	ax,bx,cx,dx,es,flags
;
;
;	Some frame munging must take place to convert the parameters
;	passed in into a FAR frame with the parameters already pushed
;	for the call to the OEM routines.  The stack as passed in
;	looks like:
;
;		Parm1	(lpPDevice)
;		...
;		Parmn
;		FAR Return Address
;
;
;	This frame needs to be munged into a FAR frame, with the parameters
;	moved so that they look as if they have been pushed for the call to
;	the OEM code.  The OEM will pop these off on his return, which will
;	take care of our requirement of poping the off the stack before we
;	return to the caller.  The new frame (with our frame variables)
;	looks like:
;
;		FAR Return Address
;		old BP
;		old DS
;		Locals
;		si
;		di
;		Parm1		(lpPDevice)
;		...
;		Parmn
;
;
;	Note that since the parameters are already pushed for the call
;	to the OEM, nothing can be "pushed" to save it before the call
;	is made.  Everything must be saved in frame variables.
;
;
;	The frame offsets will be:
;
;					   __
;					  |   bp+2    FAR Ret Address
;					  |   bp+0    old bp
;					  |   bp-2    old ds
;	frame requirements		  |   bp-6    OldbmlpPDevice
;					  |   bp-10   OldlpPDevice
;					  |   bp-14   OldSrcbmlpPDevice
;					  |   bp-18   OldSrclpPDevice
;					  |   bp-20   I'll think of something
;					  |   bp-22   OEMFuncIndex
;					  |   bp-24   OldRegSI
;	di --> here after move		  |__ bp-26   OldRegDI
;	first parameter to OEM function       bp-30   lpOEMPDevice
;	(if bitblt)			      bp-32   DstxOrg
;	(if bitblt)			      bp-34   DstyOrg
;	(if bitblt)			      bp-38   lpSrcDev
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

wp			equ	word  ptr
dp			equ	dword ptr

FrameReq		equ	32		;Required space for frame
OFF_FARRetAddr		equ	wp [bp+02]
SEG_FARRetAddr		equ	wp [bp+04]
FARRetAddr		equ	dp [bp+02]

OldBP			equ	wp ss:[di+26]
NewBP			equ	[di+26]

OldDS			equ	wp [bp-02]

SEG_OldSrcbmlpPDevice	equ	wp [bp-04]	;PresetBitmap requires that
OFF_OldSrcbmlpPDevice	equ	wp [bp-06]	;these long parameters be in
OldSrcbmlpPDevice	equ	wp [bp-06]	;this order
SEG_OldSrclpPDevice	equ	wp [bp-08]	;	"
OFF_OldSrclpPDevice	equ	wp [bp-10]	;	"
OldSrclpPDevice 	equ	dp [bp-10]	;	"
SrcFrameDisp		equ	-10
						;	"
SEG_OldbmlpPDevice	equ	wp [bp-12]	;	"
OFF_OldbmlpPDevice	equ	wp [bp-14]	;	"
OldbmlpPDevice		equ	wp [bp-14]	;	"
SEG_OldlpPDevice	equ	wp [bp-16]	;	"
OFF_OldlpPDevice	equ	wp [bp-18]	;	"
OldlpPDevice		equ	dp [bp-18]	;	"
DstFrameDisp		equ	-18

;			equ	wp [bp-20]
OEMFuncIndex		equ	wp [bp-22]
OldRegSI		equ	wp [bp-24]
OldRegDI		equ	wp [bp-26]
lpOEMPDevice		equ	dp [bp-30]

;			equ	wp [bp-32]	;bitblt dest x
;			equ	wp [bp-34]	;bitblt dest y
lpOEMSrcDev		equ	dp [bp-38]	;bitblt source ptr

cProc	Brute,<FAR,PUBLIC,EXPORTED>

cBegin	<nogen>

	mov	ax,ds			;Default prologue code sequence
	nop


;	Move the parameters, leaving room on the stack for the frame.

	push	si			;Need some work registers
	push	di
	mov	si,sp			;Set source address of the move
	mov	di,ss			;Set destination address of the move
	mov	es,di
	sub	sp,FrameReq
	mov	di,sp
	xor	dx,dx			;Save function index, get
	xchg	ch,dl			;  parameter word count

Brute20:
	movs	wp es:[di],wp ss:[si]	;Cannot rep since segment override
	loop	Brute20


;	Set up the FAR frame

	inc	bp			;Show a FAR frame
	mov	OldBP,bp		;Save old BP
	lea	bp,NewBP		;Set new bp value
	mov	OldDS,ds		;Save old DS
	mov	ds,ax			;Set new DS
	pop	OldRegDI		;Save register DI
	pop	OldRegSI		;Save register SI
	pop	OFF_FARRetAddr		;Set return address
	pop	SEG_FARRetAddr
	mov	OEMFuncIndex,dx 	;Save index of funtion to call


;	The frame has now been set up.	The bmlpPDevice field in the
;	bitmap must be altered to point to the Display's PDevice.
;	The address can be gotten from dereferencing hScreenDC, and
;	stuffing the value of PDevice into the bitmap.	Since the
;	PDevice for the Display is fixed, no GlobalLock is nessacary
;	and the OFFSET portion of the word is zero.

	les	si,lpOEMPDevice 	;--> the PDevice
	mov	di,DstFrameDisp 	;Set displacement from BP to save area
	call	PresetBitmap		;Set up the bitmap

	or	dx,dx			;Is this a bitblt?
	jnz	Brute40 		;  No
	errnz	OEMBitblt		;Must be zero

;	If the lpOEMSrcDevice is non-null, then it's bmlpPDevice must be
;	set up.  The lpOEMSrcDevice address must be saved in OldSrclpPDevice
;	incase it is NULL and not set up by PresetBitmap.

	les	si,lpOEMSrcDev		;--> the PDevice
	mov	wp [bp][di],si		;Save the pointer to the PDevice
	mov	wp 2[bp][di],es
	errnz	DstFrameDisp-SrcFrameDisp+8

	mov	ax,es			;Is there a PDevice?
	or	ax,si
	jz	Brute40 		;  No, so skip fixup
	call	PresetBitmap1

Brute40:
	mov	bx,hLDevice[bx]
	LMHtoP	bx
	add	bx,dx			;--> thunk address we want
	call	DWORD PTR [bx]		;call the oem
	mov	bx,ax			;Save return value

	dec	OEMFuncIndex		;Was this a bitblt
	jns	Brute60 		;  No
	errnz	OEMBitblt		;Must be zero


;	Since this was a bitblt call, the bmlpPDevice field of the
;	source must be fixed back up

	les	di,OldSrclpPDevice	;Was there a source?
	mov	ax,es
	or	ax,di
	jz	Brute60 		;  No, nothing to fix up
	mov	ax,OFF_OldSrcbmlpPDevice;  Yes, fix it up
	mov	wp es:bmlpPDevice[di],ax
	mov	ax,SEG_OldSrcbmlpPDevice
	mov	wp es:bmlpPDevice+2[di],ax


Brute60:
	les	di,OldlpPDevice
	cmp	wp es:[di],'ID'		; is it a DIB?
	jz	BruteExit		; yes.  nothing to fix back up
	mov	ax,OFF_OldbmlpPDevice
	mov	wp es:bmlpPDevice[di],ax
	mov	ax,SEG_OldbmlpPDevice
	mov	wp es:bmlpPDevice+2[di],ax
	mov	ax,bx

BruteExit:
	lea	sp,OldRegDI		;Incase parameters not popped
	pop	di
	pop	si
	sub	bp,2
	mov	sp,bp
	pop	ds
	pop	bp
	dec	bp
	ret

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; PresetBitmap
;
; Preset A Bitmap For The Brute
;
; The given PDevice is checked for being a memory bitmap, and
; is it is, it's bmlpPDevice is set to that of the Display's.
; If the PDevice isn't a memory bitmap, an error is returned.
;
; Entry: SS:[BP][DI] => where to stuff lpPDevice and bmlpPDevice.
;	 ES:SI => PDevice.
;
; Returns: DI = DI + 8.
;	   ES:SI => PDevice.
;
; Error Returns: Near.
;
; Registers Destroyed: AX, BX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

public PresetBitmap
PresetBitmap	proc	near
	cld				;Just incase
	mov	wp [bp][di],si		;Save the pointer to the PDevice
	mov	wp 2[bp][di],es

PresetBitmap1:
	xor	ax,ax			;Assume they didn't pass a bitmap
	cmp	wp es:[si],ax		;Bitmap?
	je	preset_normal_bitmap	;  yes
	cmp	wp es:[si],'ID'		; DIB?
	jne	BruteExit		;  no.  invalid.  return error

; device is a DIB.  instead of patching up the screen DC, let's patch
; in the DIB driver!

	mov	bx,hDIBDC
	or	bx,bx
	jz	BruteExit		; no DIB driver.  return error
	LMHtoP	bx
	jmps	PresetBitmapExit

preset_normal_bitmap:
	mov	bx,[hScreenDC]		;get the PDevice to stuff in it
	LMHtoP	bx			;--> into the screen DC
	xchg	ax,wp es:bmlpPDevice[si];Segment is zero
	mov	wp 4[bp][di],ax
	mov	ax,hPDevice[bx]
	xchg	ax,wp es:bmlpPDevice+2[si]
	mov	wp 6[bp][di],ax

PresetBitmapExit:
	add	di,8
	ret
PresetBitmap	endp

	errnz	DstFrameDisp-SrcFrameDisp+8

page

;--------------------------Public-Routine-------------------------------;
; VOID FAR PASCAL dmTranspose(LPSTR,LPSTR,short)
; LPSTR lpSrc, lpDst;
; short WidthBytes;
;
; this routine copies 8*WidthBytes from the source pointer
; to the dest pointer transposing the bits as it goes. ie the
; most significant bits of the first bytes of the 8 scan lines
; make up the first byte. the next MSB of the first bytes make
; up the next byte and so on.
; WidthBytes is allowed to be negative to reverse the order in
; which the scanlines are packed into the byte thusly:
;	    ....
;	    ....
;	    ....
;	    1 <-- if this is first bit of lpSrc
;	    0...
;	    1...			    positive WidthBytes
;	    1...			    yields 10110001
;	    0...
;	    0...
;	    0...			    negative WidthBytes
;	    1...			    yields 10001101
;	    ....
;	    ....
;	    ....
;
; Assumptions:	  neither source nor destination are greater than one
;		      64K segment
;		  the two bitmaps, lpSrc and lpDst are disjoint
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	dmTranspose,<FAR,PUBLIC, EXPORTED>,<ds,si,di>

	parmD	lpSrc
	parmD	lpDst
	parmW	WidthBytes

	LocalW	scancount	;bytes in a scan
	LocalW	bytecount	;inner loop count
	LocalW	pscan		;temp source pointer

cBegin	dmTranspose
	cld
	lds	si,lpSrc	; DS:SI => lpSrc.
	les	di,lpDst	; ES:DI => lpDst.

	mov	ax,WidthBytes	; scancount = ABS(WidthBytes)
	ABS	FOO		; ABS with DX left as sign (beware AX=8000h)
	mov	scancount,ax

	mov	pscan,si	; pscan => lpSrc.
	or	dx,dx		;negative widthbytes means start
	jz	Load8		; at the 8th scan line and work
	sub	si,ax		; backwards
	shl	ax,1
	shl	ax,1
	shl	ax,1
	add	si,ax
	mov	pscan,si	; pscan => end of lpSrc.
	jmp	short Load8

Next8:
	dec	scancount
	jle	exit		; exit when no more scans to process.
	mov	si,pscan	; update pscan.
	inc	si
	mov	pscan,si

Load8:
	mov	ax,8
	mov	bytecount,ax	; bytecount = 8.
	mov	dx,WidthBytes

	mov	al,[si] 	; load the most significant byte from each
	add	si,dx		; scan line in to AL,AH,BL,BH,CL,CH,DL,DH,
	mov	ah,[si] 	; 8 bytes at a time.
	add	si,dx

	mov	bh,[si]
	add	si,dx
	mov	bl,[si]
	add	si,dx

	mov	ch,[si]
	add	si,dx
	mov	cl,[si]
	add	si,dx

	mov	dh,[si]
	add	si,WidthBytes
	mov	dl,[si]

	mov	si,ax
	mov	ah,al

Dump8:
	dec	bytecount   ; rotate the byte bytecount times.
	jl	next8	    ; then go get new bytes.

	rol	ax,1	    ; rotate the 8 most significant bits from
	shl	si,1	    ; the 8 bytes just read in and put them
	rcl	al,1	    ; in AX.

	shl	bh,1
	rcl	al,1
	shl	bl,1
	rcl	al,1

	shl	ch,1
	rcl	al,1
	shl	cl,1
	rcl	al,1

	shl	dh,1
	rcl	al,1
	shl	dl,1
	rcl	al,1

	stosb		    ; store each byte in lpDst.
	jmp	Dump8

exit:

cEnd	dmTranspose

ifdef	DBCS_VERT
		;; KenjiK : '90-08-28
		;;	brought from Win2 source
;-----------------------------------------------------------------------;
;	Necessary routines for Kanji Windows.  Needed to output
;	text vertically.  Kanji Windows is made to simulate the
;       escapement in textout.  This is the support routine.
;
;       @thomasp
;
;--------------------------Public-Routine-------------------------------;
;
;	BOOL FAR PASCAL dmRotBlt( HBITMAP, short, short, HBITMAP );
;
;	Description:
;	    This Routine Assumes that given bitmaps are monocrome bitmaps.
;	    And also it assumes the size of bitmap is exact.
;
;	History:
;           Jul,23, 1991        add return value by Akira Kawamata
;	    Dec.15, 1987	written by Satoshi Nakajima
;
;-----------------------------------------------------------------------;

cProc	dmRotBlt,<FAR,PUBLIC>,<si,di>

	parmW	hDest		;source bitmap
	parmW	Widthx		;width of image to be rotated
	parmW	Height		;height of image to be rotated
	parmW	hSource		;source bitmap

	localD	lpDest
	localD	lpSource
	localW	WordHeight
	localW	UpdateDI
	localW	CopyEntry
	localW	Result

cBegin	dmRotBlt

	mov	Result,1
	mov	bx, hDest
	LMHtoP	bx
	mov	si,hBitMap[bx]
	LMHtoP	si
	test	[si].bmFlags,BITMAP_64K
	jz	@F
	mov	Result,0
	jmp	rb_exit
@@:
	mov	si,[si].bmhBits
	GDIGLOBALLOCK  si
	push	si
	mov	seg_lpDest,dx
	mov	off_lpDest,ax


	mov	bx, hSource
	LMHtoP	bx
	mov	si,hBitmap[bx]
	LMHtoP	si
	test	[si].bmFlags,BITMAP_64K
	jz	@F
	mov	Result,0
	jmp	rb_exit2
@@:
	mov	si,[si].bmhBits
	GDIGLOBALLOCK	si
	push	si
	mov	seg_lpSource,dx
	mov	off_lpSource,ax

	;set up	CopyEntry = CopyBody+(15-Height%16)*6

	mov	ax,Height	;get given Height in ax
	dec	ax		;ax = Height-1
	mov	dx,ax		;save it for later use (for WordHeight)
	and	ax,0fh		;ax = (Height-1) % 16
	neg	ax		;ax = - (Height-1) % 16
	add	ax,15		;ax = 15 - (Height-1) % 16
	shl	ax,1		;ax = (15 - (Height-1) % 16) * 2
	mov	cx,ax		;cx = (15 - (Height-1) % 16) * 2
	shl	ax,1		;ax = (15 - (Height-1) % 16) * 4
	add	ax,cx		;ax = (15 - (Height-1) % 16) * 6
	add	ax,nresOFFSET CopyBody
	mov	CopyEntry,ax	;CopyEntry = CopyBody+(15 - Height%16)*6

	;set up WordHeight = (Height-1)/16+1

	mov	cl,4		;
	shr	dx,cl		;
	inc	dx		;
	mov	WordHeight,dx	;

	;set up UpdateDI = lpDest.bmWidthBytes + WordHeight*2
	;	ES:DI	 = lpDest.bmBits + WordHeight*2
	
	add	dx,dx		;dx = WordHeight*2
	lds	si,lpDest	;ds:si = lpDest
	les	di,[si].bmBits	;es:di = lpDest.bmBits 
	add	di,dx		;es:di = lpDest.bmBits+WordHeight*2
	add	dx,[si].bmWidthBytes
	mov	UpdateDI,dx	;

	;set up DX = lpSource.bmWidthBytes
	;	DS:SI = lpSource.bmBits

	lds	si,lpSource	;ds:si = lpSource
	mov	dx,[si].bmWidthBytes
	lds	si,[si].bmBits	;ds:si = lpSource.bmBits

	;start of the main loop of this routine
	;use BX as scan line counter

	xor	bx,bx		;ScanCount = 0
Copy_One:
	mov	cx,WordHeight	;
	xor	ax,ax		;
	push	si
	call	word ptr [CopyEntry]
	pop	si
	add	di,UpdateDI	;
	
	inc	bx		;ScanCount ++
	cmp	bx,Widthx	;Is ScanCount>=Height?
	jnc	rb_exit		; yes, all done.
	test	bx,7		;Is ScanCount%7==0?
	jnz	Copy_One	; no, do not update source pointer
	inc	si		; yes, increment source pointer
	jmp	short Copy_One	;

CopyBody proc near
CopyBodyLoop:
	rept	16
	 rol	 byte ptr [si],1;
	 rcr	 ax,1		;
	 add	 si,dx		;
	endm
	sub	di,2		;
	xchg	ah,al		;
	mov	es:[di],ax	;
	loop	CopyBodyLoop	;
	ret
CopyBody endp

rb_exit:
	pop	si
	GDIGLOBALUNLOCK  si	;Unlock the bitmap and return error
rb_exit2:
	pop	si
	GDIGLOBALUNLOCK  si	;Unlock the bitmap and return error

	mov	ax,Result
cEnd	dmRotBlt

;--------------------------Public-Routine-------------------------------;
;
;	BOOL FAR PASCAL dmInvBlt( HBITMAP, short, short, HBITMAP );
;	
;	Description:
;	    This Routine Assumes that given bitmaps are monocrome bitmaps.
;	    And also it assumes the size of bitmap is exact.
;
;	History:
;           Jul,23, 1991        add return value by Akira Kawamata
;	    Feb.16, 1988	written by thomasp
;
;-----------------------------------------------------------------------;

cProc	dmInvBlt,<FAR,PUBLIC>,<si,di>

	parmW	hDest		;source bitmap
	parmW	Widthx		;width of image to be rotated
	parmW	Height		;height of image to be rotated
	parmW	hSource		;source bitmap

	localD	lpDest
	localD	lpSource

	localW	LfBits
	localW	RtBits

	localW	UpdateSI
	localW	UpdateDI
	localW	imWidthBytes
	localW	Result

cBegin	dmInvBlt
	mov	Result,1

	;get destination bitmap handle from hDC
	;
	mov	bx, hDest
	LMHtoP	bx
	mov	si,hBitMap[bx]
	LMHtoP	si
	test	[si].bmFlags,BITMAP_64K
	jz	@F
	mov	Result,0
	jmp	ib_exit
@@:
	mov	si,[si].bmhBits
	GDIGLOBALLOCK  si
	push	si
	mov	seg_lpDest,dx
	mov	off_lpDest,ax


	;get source bitmap handle from hDC
	;
	mov	bx, hSource
	LMHtoP	bx
	mov	si,hBitmap[bx]
	LMHtoP	si
	test	[si].bmFlags,BITMAP_64K
	jz	@F
	mov	Result,0
	jmp	ib_exit2
@@:
	mov	si,[si].bmhBits
	GDIGLOBALLOCK	si
	push	si
	mov	seg_lpSource,dx
	mov	off_lpSource,ax

	;set up LfBits = (Widthx-1) % 8 + 1
	;
	mov	ax,Widthx		; ax = width
	dec	ax			; ax = width-1
	and	ax,07h			; ax = width-1 % 8
	inc	ax			; ax = width-1 % 8 + 1
	mov	LfBits,ax

	;set up RtBits = 8 - (Widthx-1) % 8 + 1
	;
	mov	ax,8h
	sub	ax,LfBits
	mov	RtBits,ax

	;set up imWidthBytes = (width-1) / 8 + 1
	;
	mov	ax,Widthx
	dec	ax
	shr	ax,1
	shr	ax,1
	shr	ax,1
	inc	ax
	mov	imWidthBytes,ax

	;set up number of scanlines bx = height
	;
	mov	bx,height


	;DS:SI = lpDest [destination bitmap]
	;
	lds	si,lpDest

	;UpdateDI = [si].bmWidthBytes - imWidthBytes
	mov	ax,ds:[si].bmWidthBytes
	sub	ax,imWidthBytes
	mov	UpdateDI,ax

	;ES:DI = lpDest.bmBits + lpDest.bmWidthBytes*Height - 1
	les	di,ds:[si].bmBits	;es:di = lpDest.bmBits 
	mov	ax,ds:[si].bmWidthBytes
	mov	si,Height		; dest scan lines [bx]
	mul	si
	add	di,ax			; add total bytes
	dec	di			; point to last byte



	;DS:SI = lpSource [source bitmap]
	;
	lds	si,lpSource

	;UpdateSI = [si].bmWidthBytes - imWidthBytes
	mov	ax,ds:[si].bmWidthBytes
	sub	ax,imWidthBytes
	mov	UpdateSI,ax

	;adjust pointer prior to entering Invert_New_Scanline
	lds	si,ds:[si].bmBits	; ds:si = lpSource.bmBits
	dec	si			; point to first byte - 1
	sub	si,UpdateSI		; for New_Scanline

Invert_New_Scanline:
;	should point to proper place because things will
;	get screwed up in here
	or	bx,bx			; more scanlines ?
	jz	ib_exit			; finished

	mov	dx,imWidthBytes		; do another scanline
	add	si,UpdateSI		; update source start
	sub	di,UpdateDI		; update dest start
	dec	bx			; update scanline

Invert_Lf_Begin:
	or	dx,dx			; more bytes in scanline
	jz	Invert_New_Scanline
	dec	dx
	inc	si			; next source byte
	mov	cx,LfBits
	jcxz	Invert_Rt_Begin

Invert_Lf_Loop:
	rol	byte ptr ds:[si],1
	rcr	byte ptr es:[di],1
	loopnz	Invert_Lf_Loop

Invert_Rt_Begin:
	dec	di			; preceeding dest byte
	or	dx,dx			; more bytes in scanline
	jz	Invert_New_Scanline
	mov	cx,RtBits
	jcxz	Invert_Lf_Begin

Invert_Rt_Loop:
	rol	byte ptr ds:[si],1
	rcr	byte ptr es:[di],1
	loopnz	Invert_Rt_Loop

	jmp	Invert_Lf_Begin		; finished one byte

ib_exit:
	pop	si
	GDIGLOBALUNLOCK  si	;Unlock the bitmap and return error
ib_exit2:
	pop	si
	GDIGLOBALUNLOCK  si	;Unlock the bitmap and return error

	mov	ax,Result
cEnd	dmInvBlt

endif	; DBCS_VERT

sEnd	nres
end
