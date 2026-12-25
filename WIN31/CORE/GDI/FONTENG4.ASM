title   Font Engine Top Level Module--Fixed segment stuff
if1
%out	Font Engine 4--interface to GDI's internal font related functions
endif

;********************************Module*Header*********************************
;This file contains functions that implement core support for scalable fonts
;in GDI.  An IFI interface is used to communicate with some external rasterizer
;or any other source of fonts.
;
;Created by Gunter Zieber [GunterZ] some time during the summer of 1990
;******************************************************************************

.286
.xlist
include cmacros.inc
include gdiobj.inc
include gdimem.inc
include gdimacro.inc
include gditype.inc
include gdidc.inc
include fontdefs.inc
include gdiinfo.inc
include gdipfont.inc
include gdiefont.inc
include gdifeng.inc
.list

externFP	GlobalAlloc
externFP	GlobalReAlloc
externFP	GlobalLock
externFP	GlobalUnlock
externFP	GlobalFree
externFP	GlobalFix
externFP	GlobalUnFix
externFP	LongPtrAdd
externFP	AllocSelector
externFP	FreeSelector
ifdef		DEBUG
externFP	OutputDebugString	;only in debug version of GDI
endif
ifdef	INTERNAL
    externFP	FdOpenFontContext
    externFP	FdSetFontContext
    externFP	FdCloseFontContext
    externFP	FdQueryFaceAttr
    externFP	FdQueryCharAttr
endif

externFP	RSin			;in TRIG.ASM
externFP	RCos
externFP	MakePFont		;in FONTENG3.ASM
externFP	GetAspectScaleFactor	;in FONTENG1.ASM

externA 	__AHIncr		;in KERNEL
externA 	__WinFlags

;misc. definitions used only in this file.

GLYPHS_PURGED	    equ 01h
FC_SET		    equ 02h
LINEAR_SCALING	    =	1
POLY_FIRST_LAST     equ 8		;# of bytes for 1st+last pt storeage

sBegin	Data
ifdef	IDEBUG
ExternW 	    wNoise
endif
GlobalW 	    wEm, 0
GlobalW 	    wFontResX, 0
GlobalW 	    wFontResY, 0
dwSpotX 	    dd	0
dwSpotY 	    dd	0
GlobalW 	    wFontIndex, -1
GlobalW 	    wOrientation, -1
nFontSimFlags	    dw	0
nScaleFactor	    dw	UNITY
wFC		    dw	-1
GlobalD 	    hFontContext, 0
ExternW 	    wRasterizerEnabled
ifndef	INTERNAL
	ExternD     lpfnOpenFontContext
	ExternD     lpfnSetFontContext
	ExternD     lpfnCloseFontContext
	ExternD     lpfnQueryFaceAttr
	ExternD     lpfnQueryCharAttr
endif

public	pCharXlateTable
pCharXlateTable label	word
	dw  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0ah, 0bh, 0ch, 0dh, 0eh, 0fh
	dw  10h, 11h, 12h, 13h, 14h, 15h, 16h, 17h
	dw  18h, 19h, 1ah, 1bh, 1ch, 1dh, 1eh, 0    ;<--default char at 1Fh
	dw  20h, 21h, 22h, 23h, 24h, 25h, 26h, 27h
	dw  28h, 29h, 2ah, 2bh, 2ch, 2dh, 2eh, 2fh
	dw  30h, 31h, 32h, 33h, 34h, 35h, 36h, 37h
	dw  38h, 39h, 3ah, 3bh, 3ch, 3dh, 3eh, 3fh
	dw  40h, 41h, 42h, 43h, 44h, 45h, 46h, 47h
	dw  48h, 49h, 4ah, 4bh, 4ch, 4dh, 4eh, 4fh
	dw  50h, 51h, 52h, 53h, 54h, 55h, 56h, 57h
	dw  58h, 59h, 5ah, 5bh, 5ch, 5dh, 5eh, 5fh
	dw  60h, 61h, 62h, 63h, 64h, 65h, 66h, 67h
	dw  68h, 69h, 6ah, 6bh, 6ch, 6dh, 6eh, 6fh
	dw  70h, 71h, 72h, 73h, 74h, 75h, 76h, 77h
	dw  78h, 79h, 7ah, 7bh, 7ch, 7dh, 7eh, 7fh
	dw  80h, 81h, 201ah, 192h, 201eh, 2026h, 2020h, 2021h
	dw  2c6h, 2030h, 160h, 2039h, 152h, 8dh, 8eh, 8fh
	dw  90h, 2018h, 2019h, 201ch, 201dh, 2022h, 2013h, 2014h
	dw  2dch, 2122h, 161h, 203ah, 153h, 9dh, 9eh, 178h
	dw  0a0h, 0a1h, 0a2h, 0a3h, 0a4h, 0a5h, 0a6h, 0a7h
	dw  0a8h, 0a9h, 0aah, 0abh, 0ach, 0adh, 0aeh, 0afh
	dw  0b0h, 0b1h, 0b2h, 0b3h, 0b4h, 0b5h, 0b6h, 2219h
	dw  0b8h, 0b9h, 0bah, 0bbh, 0bch, 0bdh, 0beh, 0bfh
	dw  0c0h, 0c1h, 0c2h, 0c3h, 0c4h, 0c5h, 0c6h, 0c7h
	dw  0c8h, 0c9h, 0cah, 0cbh, 0cch, 0cdh, 0ceh, 0cfh
	dw  0d0h, 0d1h, 0d2h, 0d3h, 0d4h, 0d5h, 0d6h, 0d7h
	dw  0d8h, 0d9h, 0dah, 0dbh, 0dch, 0ddh, 0deh, 0dfh
	dw  0e0h, 0e1h, 0e2h, 0e3h, 0e4h, 0e5h, 0e6h, 0e7h
	dw  0e8h, 0e9h, 0eah, 0ebh, 0ech, 0edh, 0eeh, 0efh
	dw  0f0h, 0f1h, 0f2h, 0f3h, 0f4h, 0f5h, 0f6h, 0f7h
	dw  0f8h, 0f9h, 0fah, 0fbh, 0fch, 0fdh, 0feh, 0ffh

sEnd	Data
;----------------------------------------------------------------------------;
sBegin	Code
assumes cs, Code

cProc	EngineMakeWidthArray, <NEAR, PUBLIC>
	parmW	pDC
	parmD	lpString
	parmD	lpDx
	parmW	wCount
	parmD	lpInObj 		;dx array or NULL

	localD	lpDrawMode
	localD	lpEFont
	localW	<brk_extra, brk_rem, brk_err, brk_count, char_xtra>
	localW	num_null_pixels
	localW	<wStackTop, wLastWidth, wAZero, wALast>
	localW	<pCharIncTable, pACTable, pTempBuffer, hPhysFont, wSelPFont>
	localV	lfd, %(size local_font_def)
	localB	<accel, bFlag>
	localB	bCellWidthsOnly
	localB	bEFontFlags
cBegin
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cCall	GetDCStuff
	mov	ax, lpInObj.off 	;width array passed from app, if any
	mov	dx, lpInObj.sel
	mov	hPhysFont, 0		;in case we fail, don't unlock
	lds	si,lpDrawMode		;Most information is in the DrawMode
	assumes ds,nothing
	cCall	GetMode
	lds	si,lpEFont		;Prepare for copying data from font
	mov	al, [si].erFlags
	test	al, TT_GEN_ERROR
	jnz	EMWErrorExit
	mov	bEFontFlags, al
	lea	di,lfd			;Set ES:DI --> local font definition
	mov	ax,ss
	mov	es,ax
	assumes es,nothing
	cCall	GetFont 		;BH: accel flags
	mov	ax, wCount		;make room for width array on stack
	cwd				;compute absolute value.  Negative
	mov	bCellWidthsOnly, dl	;count indicates "compute cell widths
	xor	ax, dx			;only" (instead of advance widths).
	sub	ax, dx			;AX: abs(wCount)
	mov	wCount, ax		;save for later
	mov	cx, ax			;CX: character count
	shl	ax, 1
	mov	wStackTop, sp
	sub	sp, ax			;SS:SP-->width array

; save some table addresses

	mov	ax, [si].erWidthTable
	mov	pCharIncTable, ax	;save offset to char width table locally
	mov	ax, [si].erACTable
	mov	pACTable, ax
	mov	ax, [si].erhPFont	;AX: handle to PFont object
	mov	hPhysFont, ax		;save locally for later unlock
	save	<bx,cx,es>		;save registers which will get trashed
	cCall	GlobalLock, <ax>	;DX:AX-->PFont
	mov	wSelPFont, dx		;save value of PFont selector


	mov	bl, bh
	xor	bl, IS_FIXED_PITCH
	test	bl, IS_FIXED_PITCH or WEIRD_SPACING
	jnz	EMWLockPfont

;this is a fixed pitch font without any justification or weird spacing

	mov	di, sp			;ES:DI-->width array on stack
	mov	ax, lfd.font_width	;AX: width for all char in fixed pitch
rep	stosw				;store widths
	test	bEFontFlags, ROTATED	;if this is a rotated font we must
	jz	EMWExit_10		;load the character widths now
        jmp     EMWNoTableNeeded

EMWErrorExit:
;	int	3			;gen error in font--force break point
	mov	ax, -1
	cwd
	jmp	EMWDone

EMWCopyWidths:
	lds	si, lpInObj
	assumes ds, nothing
	smov	es, ss
	mov	di, sp
rep	movsw
EMWExit_10:
	jmp	EMWExit

EMWLockPfont:
	mov	accel, bh		;save accel flags
	mov	bl, bEFontFlags
	test	bl, ROTATED		;need to load char widths?
	jz	@f			;no.  Already in place
	test	bl, CHAR_WIDTHS_LOADED
	jnz	@f
	les	di, lpEFont		;ES:DI-->engine font
	cCall	InitCharWidth, <es, di, dx, ax>
@@:
	mov	cx, wCount		;restore content of CX
	jcxz	EMWExit
	mov	al, accel
	and	al, WEIRD_SPACING
	cmp	al, HAVE_WIDTH_VECT
	je	EMWCopyWidths
	mov	es, wSelPFont
	assumes es, nothing
	lds	si, lpString		;DS:SI-->string
	assumes ds, nothing
	mov	di, sp			;SS:DI-->width array on stack
	test	accel, (WEIRD_SPACING and (not HAVE_CHAR_EXTRA))
	jnz	EMWCompWidthHardWay	;any justification or char width array?
					; then compute extent the hard way
	mov	dl, lfd.first_char	;DL: first character in font
	mov	dh, lfd.last_char	;DH: last character in font
EMWPropLoop:
	lodsb				;AL: next character
	sub	al, dl			;bias by 1st character
	cmp	al, dh			;outside normal range?
	ja	EMWBadChar		;yes, go use default character
EMWGoodChar:
	xor	ah, ah			;clear AH
	shl	ax, 1			;multiply char index by two to get
	mov	bx, ax			; char width out of char widths table
	add	bx, pCharIncTable
	mov	ax, es:[bx]		;get width
	add	ax, char_xtra
	mov	ss:[di], ax		;store it in array on stack
	inc	di			;update ptr to next entry
	inc	di
	loop	EMWPropLoop
	jmps	EMWExit

EMWBadChar:
	mov	al, lfd.default_char	;use default character
	jmps	EMWGoodChar


;-----------------------------------------------------------------------;
;
;	Compute the extent for a string which has some form of
;	negative justification and/or a width vector.  The string
;	will be run one character at a time in the same manner as
;	when we build it up on the stack.
;
;	The actual extent code is a subroutine since it can be
;	called by the drawing code at output time, in which case
;	the dda locations must not be updated.
;
;	Currently:
;	    AX	   =  character count
;
;-----------------------------------------------------------------------;


EMWCompWidthHardWay:
	mov	bFlag, 01h		;want to compute widths
	mov	wLastWidth, 0		;initialize to 0--initial total width
	mov	pTempBuffer, sp 	;where to store width table for now
	cCall	WorstCaseExt		;BX = X extent
	mov	ax,brk_err		;Need break remainder in AX
	lds	si,lpDrawMode
	assumes ds,nothing
	mov	[si].BreakErr,ax	;Set new remainder
	xchg	ax,bx			;Need X extent in AX

EMWExit:
	sub	ax, ax
	mov	wAZero, ax		;assume we need cell widths only
	mov	wALast, ax
	cmp	bCellWidthsOnly, al
	jnz	EMWNoTableNeeded

	lds	si, lpString		;DS:SI-->string
	mov	es, wSelPFont		;ES:0-->physical font
	mov	bx, sp			;SS:BX-->where widths are
	cCall	GetAWidth
	mov	wAZero, ax		;save A width of 1st character
	mov	dx, ax			;DX: A space of first character
	mov	cx, wCount		;# of widths (WORDs) to copy
	dec	cx
	jcxz	EMWNoTableNeeded

;At this point we need to compute the increment from one character origin
;(beginning of black box) to the next.	This increment is B(n)+C(n)+A(n+1).
;The array we have just created already contains A(n)+B(n)+C(n), ie., all
;that is left to be done is to subtract A(n) and to add A(n+1).
;Register usage: CX: # of entries to process; DX: A(n), DI: A(n+1),
;SS:BX-->buffer of cell widths.

EMWAdjustmentLoop:
	cCall	GetAWidth
	mov	di, ax			;DI: A space of next character
	mov	ax, ss:[bx]
	sub	ax, dx			;subtract A(n) from width
	add	ax, di			;add A(n+1) to width
	mov	dx, di			;update A(n)
	mov	ss:[bx], ax		;store in temp buffer
	inc	bx
	inc	bx
	loop	EMWAdjustmentLoop

	mov	wALast, di
EMWNoTableNeeded:
	mov	cx, wCount		;CX: # of words to transfer
	mov	si, sp			;SS:SI-->where adjusted widths are
	les	di, lpDx		;ES:DI-->where to put width array
rep	movs	word ptr es:[di], word ptr ss:[si]

	mov	sp, wStackTop
	mov	cx, hPhysFont
	jcxz	EMWDone
	cCall	GlobalUnlock, <cx>
	mov	ax, wAZero
	mov	dx, wALast
EMWDone:
cEnd

cProc	GetAWidth, <NEAR, PUBLIC>
cBegin
	lodsb				;AL:first char
	sub	al, lfd.first_char
	cmp	al, lfd.last_char
	jbe	@f
	mov	al, lfd.default_char
@@:
	sub	ah, ah
	shl	ax, 1
	add	ax, pACTable
	mov	di, ax
	mov	al, es:[di]		;get A space of this character into DX
	cbw
cEnd

cProc	EngineGetBasicExtentFar, <FAR, PUBLIC>
	parmW	pDC
	parmD	lpString
	parmD	lpDx
	parmW	wCount
cBegin
	arg	<pDC, lpString, lpDx, wCount, lpDx>
	cCall	EngineGetBasicExtent
cEnd

cProc	EngineGetBasicExtent1to1, <FAR, PUBLIC>
	parmW	pDC
	parmD	lpString
	parmD	lpDx
	parmW	wCount

	localB	bFlag
cBegin
	assumes ds, Data
	mov	bx, pDC
	push	bx			;pDC is first argument
	les	bx, [bx].lpPFont
	mov	al, es:[bx].erFlags
	mov	bFlag, al
	and	al, not ROTATED
	mov	es:[bx].erFlags, al
	cCall	EngineGetBasicExtent, <lpString, lpDx, wCount, lpDx>
	mov	bx, pDC
	les	bx, [bx].lpPFont
	mov	cl, bFlag
	mov	es:[bx].erFlags, cl
cEnd

ifdef	IDEBUG
szDBString_6	db  'Entering EngineGetBasicExtent', 10, 13, 0
szDBString_7	db  'Leaving  EngineGetBasicExtent', 10, 13, 0
endif

cProc	EngineGetBasicExtent, <NEAR, PUBLIC>, <ds, si, di>
	parmW	pDC
	parmD	lpString
	parmD	lpDx			;not used here--always NULL
	parmW	wCount
	parmD	lpSpare 		;not used here--always NULL

	localD	lpDrawMode
	localD	lpEFont
	localW	<brk_extra, brk_rem, brk_err, brk_count, char_xtra>
	localW	num_null_pixels
	localW	<wStackTop, wLastWidth, wAZero, wALast>
	localW	<pCharIncTable, pACTable, pTempBuffer, hPhysFont, wSelPFont>
	localV	lfd, %(size local_font_def)
	localB	<accel, bFlag>
cBegin
ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, CodeOFFSET szDBString_6
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
	assumes ds, Data
	cCall	GetDCStuff
	mov	hPhysFont, 0		;in case we fail, don't unlock
	mov	ax, lpDx.off
	mov	dx, lpDx.sel
	lds	si,lpDrawMode		;Most information is in the DrawMode
	assumes ds,nothing
	cCall	GetMode
	lds	si,lpEFont		;Prepare for copying data from font
	test	[si].erFlags, TT_GEN_ERROR
	jnz	comp_ext_return_error
	lea	di,lfd			;Set ES:DI --> local font definition
	mov	ax,ss
	mov	es,ax
	assumes es,nothing
	cCall	GetFont 		;BH: accel flags
	mov	accel, bh		;save accel flags

;test if physical font object needs to be fetched and locked down

	cmp	wCount, 0
	je	comp_ext_mono_space
	mov	bl, bh
	xor	bl, IS_FIXED_PITCH
	test	bl, IS_FIXED_PITCH or WEIRD_SPACING
	jnz	comp_ext_lock_pfont

;this is a fixed pitch font without any justification or weird spacing

comp_ext_mono_space:
	mov	ax, wCount		;AX: character count
	mul	lfd.font_width		;has width for all char in fixed pitch
	or	dx, dx			;fonts
	jnz	comp_ext_peg_right

;	The extent has been computed and is in AX.  Add the left side
;	of the string to the exclusive right hand side.

comp_ext_have_ext:
	test	accel, APPLY_ASPECT
	jz	comp_ext_have_ext_10

	push	ax
	lds	si, lpEFont
	cCall	GetAspectScaleFactor, <[si].erVertRes, [si].erHorizRes, [si].erEscapement>
	pop	ax
	mul	dx
	or	dh, dh
	jnz	comp_ext_peg_right
	mov	al, ah
	mov	ah, dl

comp_ext_have_ext_10:
	mov	dx,wptr lfd.font_height ;Set height
	jmp	comp_ext_exit


;	The extent of the string overflowed.  Return the most positive
;	number for the right hand side.

comp_ext_peg_right:
	mov	ax,MOST_POS_INT 	;Set right hand side to max pos int
	jmps	comp_ext_have_ext_10	;go set font height

comp_ext_return_error:
;	int	3			;gen error in font--force break point
	sub	ax, ax
	mov	dx, 8000h
	jmps	comp_ext_exit

comp_ext_lock_pfont:
	mov	ax, [si].erWidthTable
	mov	pCharIncTable, ax	;save offset to char width table locally
	mov	ax, [si].erhPFont	;AX: handle to PFont object
	mov	hPhysFont, ax		;save locally for later unlock
	cCall	GlobalLock, <ax>	;DX:AX-->PFont
	mov	wSelPFont, dx		;save value of PFont selector
	les	di, lpEFont		;ES:DI-->engine font
	test	es:[di].erFlags, CHAR_WIDTHS_LOADED
	jnz	@f
	cCall	InitCharWidth, <es, di, dx, ax>
@@:
	mov	es, wSelPFont
	assumes es, nothing
	lds	si, lpString		;DS:SI-->string
	assumes ds, nothing
	test	accel, WEIRD_SPACING	;any justification or char width array?
	jnz	comp_ext_hard_way	;yes, compute extent the hard way

comp_ext_proportional:
	mov	cx, wCount		;CX: character count != 0
	sub	di, di			;DI: width accumulator
	mov	dl, lfd.first_char	;DL: first character in font
	mov	dh, lfd.last_char	;DH: last character in font
comp_ext_prop_loop:
	lodsb				;AL: next character
	sub	al, dl			;bias by 1st character
	cmp	al, dh			;outside normal range?
	ja	comp_ext_bad_char	;yes, go use default character
comp_ext_good_char:
	xor	ah, ah			;clear AH
	shl	ax, 1			;multiply char index by two to get
	mov	bx, ax			; char width out of char widths table
	add	bx, pCharIncTable
	add	di, es:[bx]
	jo	comp_ext_peg_right	;in case of overflow
	add	di, char_xtra
	loop	comp_ext_prop_loop
	mov	ax, di			;AX: X extent of string
	jmp	comp_ext_have_ext	;we're done!

comp_ext_bad_char:
	mov	al, lfd.default_char	;use default character
	jmp	short comp_ext_good_char


;-----------------------------------------------------------------------;
;
;	Compute the extent for a string which has some form of
;	negative justification and/or a width vector.  The string
;	will be run one character at a time in the same manner as
;	when we build it up on the stack.
;
;	The actual extent code is a subroutine since it can be
;	called by the drawing code at output time, in which case
;	the dda locations must not be updated.
;
;	Currently:
;	    AX	   =  character count
;
;-----------------------------------------------------------------------;


comp_ext_hard_way:
	mov	cx, wCount		;CX: character count
	mov	bFlag, 0		;want to compute total width
	cCall	WorstCaseExt		;BX = X extent
	mov	ax,brk_err		;Need break remainder in AX
	lds	si,lpDrawMode
	assumes ds,nothing
	mov	[si].BreakErr,ax	;Set new remainder
	xchg	ax,bx			;Need X extent in AX
	jmp	comp_ext_have_ext

comp_ext_exit:
	mov	cx, hPhysFont
	jcxz	comp_ext_done
	push	ax
	push	dx
	cCall	GlobalUnlock, <cx>
	pop	dx
	pop	ax
comp_ext_done:
ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, CodeOFFSET szDBString_7
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
cEnd


cProc	GetDCStuff, <NEAR, PUBLIC>
cBegin
	assumes ds, Data
	mov	bx, pDC 		;DS:BX-->DC
	mov	ax, [bx].lpPFont.off	;get pointer to EFont
	mov	dx, [bx].lpPFont.sel
	mov	lpEFont.sel, dx 	;copy it locally
	mov	lpEFont.off, ax
	mov	si, [bx].pPFontTrans	;DS:SI-->font transform
	mov	ax, [si].ftAccelerator
	and	ax, TC_EA_DOUBLE	;need embolding sims at all?
	jz	@f
	mov	si, [bx].pPDeviceBlock	;DS:SI-->GDIINFO for device
	sub	ax, ax			;assume device is not emolding capable
	test	[si].GDIINFO.dpText, TC_EA_DOUBLE
	jz	@f
	inc	ax			;need to account for overhang!
@@:
	mov	char_xtra, ax		;initialize char extra
	lea	ax, [bx].phDrwMode	;DS:AX-->draw mode structure
	mov	lpDrawMode.sel, ds	;copy ptr to draw mode
	mov	lpDrawMode.off, ax
cEnd

;--------------------------Private-Routine------------------------------;
; worst_case_ext
;
;   Compute Extents for Worst Case String
;
;   Compute the extent for a string which has some form of
;   negative justification and/or a width vector.  The string
;   will be run one character at a time in the same manner as
;   when we build it up on the stack.
;
;   Since it is possible for characters to overlap, the extent
;   of the string may be greater than where the next character
;   would start (think about a "w" and an "i" which started at
;   the same location).
;
;   The actual extent code is a subroutine since it can be
;   called by the drawing code at output time, in which case
;   the dda locations must not be updated.
;
; Entry:
;	CX = character count
; Returns:
;	BX = extent of the string
; Error Returns:
;	None
; Registers Preserved:
;	BP
; Registers Destroyed:
;	AX,BX,CX,DX,SI,DI,ES,DS,FLAGS
; Calls:
;
; History:
;	Thu 09-Apr-1987 13:36:08 -by-  Walt Moore [waltm]
;	Created.
;-----------------------------------------------------------------------;


cProc	WorstCaseExt, <NEAR, PUBLIC>
cBegin
	xor	di,di			;DI will be char's starting X
	mov	num_null_pixels,di	;Keep rhs in here
	jmp	short wce_next_char

wce_bad_char:
	mov	al,lfd.default_char	;Character was out of range,
	jmp	short wce_good_character

wce_have_break_char:
	mov	bl,accel
	and	bl,DDA_NEEDED+HAVE_BRK_EXTRA
	jz	wce_have_tot_extra	;Must have only been char extra
	add	dx,brk_extra		;Extra every break (0 if none)
	test	bl,DDA_NEEDED
	jz	wce_have_tot_extra
	mov	bx,brk_rem		;If the dda is stepping left instead
	or	bx,bx			;  of stepping right, then brk_rem
	jl	wce_neg_dda		;  will be negative
	sub	brk_err,bx		;Run dda and add in an extra pixel
	jg	wce_have_tot_extra	;  if needed.
	mov	bx,brk_count
	add	brk_err,bx
	inc	dx			;Add one pixel for the dda
	jmp	short wce_have_tot_extra

wce_neg_dda:
	add	brk_err,bx		;Run dda and subtract an extra pixel
	jg	wce_have_tot_extra	;  if needed.
	mov	bx,brk_count
	add	brk_err,bx
	dec	dx			;Subtract one pixel for the dda
	jmp	short wce_have_tot_extra

wce_next_char:
	lodsb
	sub	al,lfd.first_char
	cmp	al,lfd.last_char
	ja	wce_bad_char

wce_good_character:
	mov	dx,char_xtra		;Base amount of extra pixels needed
	cmp	al,lfd.break_char
	je	wce_have_break_char	;Go compute dda added pixels

wce_have_tot_extra:
	xor	ah,ah			;AX: character to get width for
	shl	ax, 1			;multiply by 2
	mov	bx, ax
	add	bx, pCharIncTable
	mov	ax, es:[bx]		;AX: character increment of char.
	test	accel,HAVE_WIDTH_VECT
	jz	wce_have_width

wce_get_users_width:
	lds	bx,lpInObj
	assumes ds,nothing
	add	dx,wptr [bx]		;DX is delta to next char's start
	inc	bx
	inc	bx
	mov	lpInObj.off,bx
	mov	ds, lpString.sel
	assumes ds,nothing
	sub	dx,ax			;DX = number extra pixels


;	DX contains any adjustment to the next characters starting
;	position.  If this number is negative, then we'll be stepping
;	over the previous character.
;
;	We don't allow a character to start before the previous character.
;	We'll have to enforce this at this point by making sure that any
;	negative adjustment is less than or equal to the character width.
;
;	Whenever we step backwards, we set a flag for the output routine
;	that backwards stepping can occur, except on the very last char.

wce_have_width:
	or	dx,dx
	jge	wce_adjustment_ok
	dec	cx
	jz	wce_step_back_on_last
	add	dx,ax			;Don't allow the backwards step
	sbb	bx,bx			;  character
	and	dx,bx
	sub	dx,ax

wce_step_back_on_last:
	inc	cx

wce_adjustment_ok:
	mov	bx,num_null_pixels	;Want to determine the maximum right
	add	di,ax			;  side of the string, which is kept
	jo	wce_peg_out		;  in num_null_pixels
	cmp	bx,di
	jg	wce_char_not_new_rhs
	mov	bx,di

wce_char_not_new_rhs:
	add	di,dx			;Add in any adjustment to next char's
	jo	wce_peg_out		;  starting position.
	cmp	bx,di
	jg	wce_extra_not_new_rhs
	mov	bx,di

wce_extra_not_new_rhs:
	mov	num_null_pixels,bx

wce_see_if_next:
	cmp	bFlag, 0		;get total width?
	jnz	wce_get_single_width	;no.  save width for each char.
	loop	wce_next_char		;Until all characters processed
	ret				;Return X extent in BX

wce_get_single_width:
; We need to sub the distance to the next cell origin in the DX array (aka
; pTempBuffer).  This is based on current position (DI), not maximum
; extent so far (BX).	    	10 Dec 91	[rayen]
	mov	ax,di			;AX: next cell origin
	sub	ax, wLastWidth		;subtract up to previous cell origin
	mov	wLastWidth, di		;update previous width

	xchg	bx, pTempBuffer 	;SS:BX-->where to store next width
	mov	ss:[bx], ax		;save this width
	inc	bx
	inc	bx
	xchg	bx, pTempBuffer
	loop	wce_next_char
	ret

wce_peg_out:
	mov	bx,MOST_POS_INT
cEnd

cProc	GetMode, <NEAR, PUBLIC>
cBegin

	mov	bx, ax
	or	bx, dx
	neg	bx			;'C' set if width vector
	sbb	bx,bx			;BX = FFFF if width vector, else 0
	and	bx,HAVE_WIDTH_VECT shl (8-2) ;Also clears BL for "excel" flags

	mov	ax,[si].TBreakExtra	;Get any justification
	or	ax,ax
	jz	get_mode_char_extra	;No justification


;	Some text justification will be required for the string.
;	If BreakRem is zero, then the only action required is to
;	adjust by BreakExtra pixels for each break character
;	encountered.  If BreakRem is non-zero, then the DDA must
;	be run to distribute the remaining pixels.

	mov	cx,[si].BreakExtra
	mov	brk_extra,cx		;Save for justification code
	jcxz	get_mode_check_for_dda	;None to add
	or	bh,HAVE_BRK_EXTRA shr 2 ;Show some form of justification
	errnz	HAVE_BRK_EXTRA-00001000b;Don't want to shift it too far

get_mode_check_for_dda:
	mov	cx,[si].BreakRem	;Will the DDA be required?
	jcxz	get_mode_char_extra	;  No
	mov	brk_rem,cx		;  Yes, save count of odd pixels
	or	bh,DDA_NEEDED shr 2	;    show DDA is needed
	mov	cx,[si].BreakErr	;    save the DDA error term
	mov	brk_err,cx		;
	mov	cx,[si].BreakCount	;    save DDA addback value
	mov	brk_count,cx
	errnz	DDA_NEEDED-00000100b	;Don't want to shift it too far

get_mode_char_extra:
	mov	cx,[si].CharExtra	;Get possible CharExtra
	add	char_xtra,cx		;Must save regardless of being 0
	or	ax,cx			;Combine with TBreakExtra
	jl	get_mode_neg_spacing	;Could be stepping backwards

get_mode_finish_char_extra:
	neg	cx			;'C' if CX is non-zero (extra pixels)
	rcl	bh,1			;Show CHAR EXTRA if present
	errnz	HAVE_CHAR_EXTRA-00000010b
	jmps	get_mode_exit

get_mode_neg_spacing:
	or	bh,NEG_SPACING shr 2	;Show step backwards possible
	jmps	get_mode_finish_char_extra
get_mode_exit:
cEnd


cProc	GetFont, <NEAR, PUBLIC>
cBegin
	test	[si].erFlags, ROTATED
	jz	@f			;NC from TEST

	mov	ax, [si].erVertRes
	sub	ax, [si].erHorizRes
	neg	ax			;CY if dpiX!=dpiY
@@:
	rcl	bh, 1			;finish accel flags
	.errnz	APPLY_ASPECT-00000001b
	add	si, erPixWidth-erType	;--> first field of interest
	lodsw				;need to test for FIXED_PITCH-ness
	stosw				;save it
	errnz	font_width		;Must be first field
	errnz	erPixHeight-erPixWidth-2
	or	ax,ax			;will be non 0 for fixed-pitch fonts
	jz	GF_not_fixed_pitch	;not fixed pitch
	or	bh,IS_FIXED_PITCH	;set the flag

GF_not_fixed_pitch:

;	Save the height of the font.  It will be required for both
;	clipping and output.

	movsw				;Move height of the font
	errnz	font_height-font_width-2
	errnz	erPitchAndFamily-erPixHeight-2

;	Save the value of the first and last characters.  Bias the
;	last character value by the first character before saving
;	it.  This will eliminate one comparison when performing the
;	range check on the character.
;
;	This
;		sub	al,lfd.first_char
;		cmp	al,lfd.last_char
;		ja	use_default
;
;	is better than
;
;		cmp	al,lfd.last_char
;		ja	use_default
;		sub	al,lfd.first_char
;		jb	use_default

	add	si, erFirstChar-erPitchAndFamily
	lodsw				;AL = fsFirstChar, AH = fsLastChar
	sub	ah,al			;Bias last char by first char
	stosw
	errnz	last_char-first_char-1
	errnz	first_char-font_height-2
	errnz	erLastChar-erFirstChar-1
	errnz	erDefaultChar-erLastChar-1

;	Both the break character and the default character are already
;	biased by fsFirstChar.	Just copy them to the frame

	movsw
	errnz	default_char-last_char-1
	errnz	break_char-default_char-1
	errnz	erBreakChar-erDefaultChar-1
	errnz	erWidthBytes-erBreakChar-1
	add	si, erType-erWidthBytes ;DS:SI-->EFont
cEnd


;*******************************Public*Routine*********************************
;This routine is called to unlock the physical font locked previously with
;LockBits.
;******************************************************************************

ifdef	IDEBUG
szDBString_20	db  'Entering UnlockBits', 10, 13, 0
szDBString_21	db  'Leaving  UnlockBits', 10, 13, 0
endif

cProc	UnlockBits, <NEAR, PUBLIC>
	parmD	lpEFont
cBegin
ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, CodeOFFSET szDBString_20
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
	les	bx, lpEFont		;ES:BX-->EFont
	cCall	GlobalUnlock, <es:[bx].erhPFont>      ;unlock PFont
ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, CodeOFFSET szDBString_21
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
cEnd

;**************************Public*Routines*************************************
;the following functions deal with initialization of the char-width array of
;the physical font object.  Sets flags to indicate what kind of widths were
;added.
;On entry:  ES:DI   ptr to EFont
;******************************************************************************

cProc	InitCharWidths, <FAR, PUBLIC>
	parmD	lpEngFont
	parmD	lpPhyFont
cBegin
	cCall	InitCharWidth, <lpEngFont, lpPhyFont>
cEnd

cProc	InitCharWidth, <NEAR, PUBLIC>
	parmD	lpEngFont
	parmD	lpPhyFont
cBegin
	or	es:[di].erFlags, CHAR_WIDTHS_LOADED
	cCall	LoadCharWidth, <es,di,lpPhyFont>
cEnd

ifdef	IDEBUG
szDBString_8	db  'Entering LoadCharWidth', 10, 13, 0
szDBString_9	db  'Leaving  LoadCharWidth', 10, 13, 0
endif

cProc	LoadCharWidth, <NEAR, PUBLIC>, <ds, si, di>
	parmD	lpEFont
	parmD	lpPhysFont

	localW	pCharInc
	localW	gDefaultChar
	localW	iLoop
	localW	wHeight
	localW	wDenominator
	localW	wFlag
	localW	wDefaultInc
	localW	wCharBias
	localD	lpXlate
ifndef	INTERNAL
	localD	lpfnFdQueryCharAttr
endif
	localD	lhFontContext
	localV	pBmpMetrics, %(size BITMAPMETRICS)
	localV	pCharAttr, %(size CHARATTR)
	localV	pLocXlate, 512
cBegin					;on entry: ES:DI-->EFont
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
ifdef	IDEBUG
	cmp	[wNoise], 0
	je	@f
	push	ax
	mov	ax, CodeOFFSET szDBString_8
	cCall	OutputDebugString, <cs, ax>
	pop	ax
@@:
endif
	les	di, lpEFont		;ES:DI-->engine font structure
	mov	ax, es:[di].erCharBias
	mov	wCharBias, ax
	mov	ax, es:[di].erWidthTable
	inc	ax			;skip entry for character 1Eh
	inc	ax
	mov	pCharInc, ax		;save adjusted offset
	sub	ax, ax
	sub	bx, bx
	mov	bl, es:[di].erFirstChar
	mov	al, es:[di].erDefaultChar
	add	al, bl			;get absolute default char index
	mov	gDefaultChar, ax	;save it locally
	mov	al, es:[di].erLastChar
	inc	bx			;skip over 1st of two chars GDI added
	mov	si, bx			;save first char in SI
	sub	ax, bx
	inc	ax			;AX: loop count
	mov	iLoop, ax		;loop count=# of chars in font

;At this point: AX contains the number of characters in the font.  This value
;is also stored locally.  SI contains the first character in the font.	The
;offsets to the character width table and the A and C width table are copied
;to the local stack frame.  Now it is time to decide whether to use linear
;scaling or to use the rasterizer to get the widths.

if	LINEAR_SCALING
	cCall	SetFontContext, <es,di,0>
	and	ax, dx			;check if that went okay
	inc	ax
	jz	LCWError

	mov	cx, iLoop		;CX: # of characters to get widths for
	jcxz	LCWExit 		;must be non-zero
	mov	bx, si			;save 1st char in BX
	cmp	wCharBias, 0
	je	LCWIsAnsi

	mov	dx, cx			;DX: save # of chars to get widths for
	lea	di, pLocXlate
	smov	es, ss			;ES:DI-->local Xlate table
	mov	lpXlate.sel, es
	mov	lpXlate.off, di 	;save this pointer
	sub	ax, ax
	stosw				;always start with default char
	dec	cx			;account for width of default char
	jcxz	LCWRestoreCount 	;get widths if there aren't any others
	lea	ax, [si][1]		;AX: first char (ASCII)
	add	ax, wCharBias		;AX: 1st unicode point to get width for
LCWMakeUnityTableLoop:
	stosw
	inc	ax
	loop	LCWMakeUnityTableLoop
LCWRestoreCount:
	mov	cx, dx			;restore # of characters in CX
	jmps	LCWHaveFirst

LCWIsAnsi:
	lea	si, [si][bx].pCharXlateTable	;DS:SI-->UNICODE table
	mov	lpXlate.sel, ds 	;save pointer to character code table
	mov	lpXlate.off, si 	;for this font
LCWHaveFirst:
	shl	cx, 1			;CX: # of words needed to store widths
	sub	dx, dx			;need zeros for DWORD padding
	mov	ax, FD_QUERY_WIDTHTABLE ;want widths in dev units
	arg	<hFontContext,dx,ax,seg_lpPhysFont,pCharInc,dx,cx,lpXlate,bx>
ifndef	INTERNAL
	cCall	lpfnQueryFaceAttr	;get the width table
else
	cCall	FdQueryFaceAttr       ;get the width table
endif
	and	ax, dx			;make sure there was no error
	inc	ax
	jnz	LCWExit
	errn$	LCWError

else					;linear scaling bit not set
	cmp	wCharBias, 0
	je	LCWIsAnsi
	add	si, wCharBias
	mov	pCharAttr.gi, si
	jmps	LCWHaveCharCode
LCWIsAnsi:
	shl	si, 1			;translate 1st character
	mov	ax, [si].pCharXlateTable
	mov	pCharAttr.gi, ax
LCWHaveCharCode:
	sub	ax, ax			;need to store a lot of zeros now
	mov	wFlag, ax		;have not yet used default char
	mov	pCharAttr.caSize.lo, size CHARATTR
	mov	pCharAttr.iQuery.lo, FD_QUERY_BITMAPMETRICS
;	 mov	 pCharAttr.iQuery.lo, ax ;want to get cell width only
	mov	pCharAttr.caSize.hi, ax
	mov	pCharAttr.iQuery.hi, ax
	mov	pCharAttr.lpBuffer.off, ax
	mov	pCharAttr.lpBuffer.sel, ax
	mov	pCharAttr.dwBufferLen.lo, ax
	mov	pCharAttr.dwBufferLen.hi, ax
	cCall	SetFontContext, <es,di,0>
	and	ax, dx
	inc	ax
	jz	LCWError_10

	smov	es, ss			;copy char remap table into local stack
	lea	di, pLocXlate		;frame.  Start with 2nd char requested
	mov	cx, 512 		;from caller
	inc	si
	inc	si
	sub	cx, si
	shr	cx, 1
	cmp	wCharBias, 0
	je	LCWCopyTable
	dec	si
	mov	ax, si
LCWMakeUnityTableLoop:
	stosw
	inc	ax
	loop	LCWMakeUnityTableLoop
	jmps	LCWHaveTable

LCWCopyTable:
	add	si, DataOFFSET pCharXlateTable
rep	movsw
LCWHaveTable:
ifndef	INTERNAL
	mov	ax, lpfnQueryCharAttr.sel   ;copy some far pointers into local
	mov	lpfnFdQueryCharAttr.sel, ax ;stack frame
	mov	ax, lpfnQueryCharAttr.off
	mov	lpfnFdQueryCharAttr.off, ax
endif
	mov	ax, hFontContext.hi	    ;SetFontContext may have changed
	mov	lhFontContext.hi, ax	    ;this handle, so copy it AFTER
	mov	ax, hFontContext.lo	    ;setting the FC
	mov	lhFontContext.lo, ax
	mov	ds, lpPhysFont.sel
	assumes ds, nothing
	mov	si, pCharInc		;DS:SI-->width table (A+B+C)
	lea	di, pLocXlate		;SS:DI-->list of characters to use
LCWGetCharWidthsLoop:
	lea	ax, pCharAttr
	lea	bx, pBmpMetrics
ifndef	INTERNAL
	cCall	lpfnFdQueryCharAttr, <lhFontContext, ss, ax, ss, bx>
else
	cCall	FdQueryCharAttr, <lhFontContext, ss, ax, ss, bx>
endif
LCWCheckIfValid:
	and	ax, dx
	inc	ax
	jz	LCWUseDefault

	mov	ax, pBmpMetrics.pfxCharInc.pt_x.value
	add	pBmpMetrics.pfxCharInc.Pt_x.fract, HALF16DOT16
	adc	ax, 0
	mov	[si], ax		;save character increment (cell width)
	inc	si			;update ptr
	inc	si
	test	wFlag, 01h		;just rasterized the default widths?
	jnz	LCWSaveDefaultWidths	;yes.  need to copy widths
LCWKeepGoing:
	mov	ax, ss:[di]
	inc	di
	inc	di
	mov	pCharAttr.gi, ax	;update to next character to get
	and	wFlag, 0fffeh		;clear "something went wrong" flag.
	dec	iLoop			;update loop counter
	jnz	LCWGetCharWidthsLoop	;do all characters in font
	jmps	LCWExit

LCWError_10:
	jmps	LCWError

LCWUseDefault:
	mov	ax, wFlag
	or	wFlag, 01h		;indicate "something went wrong"
	test	al, 01h 		;did getting the default char fail?
	jnz	LCWError		;yes.  There is nothing we can do now.
	test	al, 02h 		;did we rasterize default char before?
	jnz	LCWCopyDefaultWidth	;yes.  Copy widths
	or	wFlag, 02h		;no.  Need to get default width now
	mov	ax, gDefaultChar	;exchange current glyph with default
	xchg	ax, pCharAttr.gi	;character
	mov	gDefaultChar, ax
	lea	ax, pCharAttr		;get ready to call the rasterizer again
	lea	bx, pBmpMetrics
ifndef	INTERNAL
	cCall	lpfnFdQueryCharAttr, <lhFontContext, ss, ax, ss, bx>
else
	cCall	FdQueryCharAttr, <lhFontContext, ss, ax, ss, bx>
endif
	mov	bx, gDefaultChar	;exchange current glyph with default
	xchg	bx, pCharAttr.gi	;character
	mov	gDefaultChar, bx	;now we restored the current glyph
	jmps	LCWCheckIfValid

LCWSaveDefaultWidths:
	mov	ax, [si][-2]
	mov	wDefaultInc, ax
;	 mov	 ax, [di][-2]
;	 mov	 wDefaultAC, ax
	jmps	LCWKeepGoing

LCWCopyDefaultWidth:
	mov	ax, wDefaultInc
	mov	[si], ax
	inc	si
	inc	si
;	 mov	 ax, wDefaultAC
;	 mov	 [di], ax
;	 inc	 di
;	 inc	 di
	jmps	LCWKeepGoing
endif

LCWError:
	les	di, lpEFont		;ES:DI-->engine font
	or	es:[di].erFlags, TT_GEN_ERROR
;	int	3
	errn$	LCWExit
LCWExit:
	les	di, lpPhysFont		;ES:DI-->physical font
	mov	bx, pCharInc
	mov	word ptr es:[bx][-2], 8 ;make width of sentinel 8
ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, CodeOFFSET szDBString_9
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
cEnd

cProc	SetFontContextFar, <FAR, PUBLIC>
	parmD	lpEngFont
	parmW	wAngle
cBegin
	cCall	SetFontContext, <lpEngFont, wAngle>
cEnd

;******************************Public*Routine**********************************
;this routine is called to set the font context of the rasterizer to the font
;that is assumed in all subsequent calls to the rasterizer.
;******************************************************************************

ifdef	IDEBUG
szDBString_10	db  'Entering SetFontContext', 10, 13, 0
szDBString_11	db  'Leaving  SetFontContext', 10, 13, 0
endif

cProc	SetFontContext, <NEAR, PUBLIC>, <ds, si, di>
	parmD	lpEFont
	parmW	wAngle
	localV	pContextInfo, %(size CONTEXTINFO)
cBegin
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
ifdef	IDEBUG
	cmp	[wNoise], 0
	je	@f
	push	ax
	mov	ax, CodeOFFSET szDBString_10
	cCall	OutputDebugString, <cs, ax>
	pop	ax
@@:
endif

; fail the call if the rasterizer has been disabled. It gets disabled after
; we detect any GP fault inside it. We will also fail the call if 
; NO_FONTCONTEXT is set.

	mov	si,[wRasterizerEnabled]	;get flags
	and	si, NO_FONTCONTEXT or RASTERIZER_ENABLED
	cmp	si, RASTERIZER_ENABLED
	jnz	SFCExit_11

	les	di, lpEFont		;ES:DI-->engine font structure
	mov	si, wAngle		;SI-->orientation of glyph
	mov	ax, es:[di].erEFontIndex
	cmp	ax, [wFontIndex]	;is the currently set font context
	jne	SFCCreateFC		; the correct one for this font?

	mov	bx, es:[di].erHeightEM	;check if Height okay
	mov	cx, es:[di].erVertRes
	mov	dx, es:[di].erHorizRes
	cmp	si, [wOrientation]
 	jne	SFCSetCurrentFC_10
	cmp	bx, [wEm]
	jne	SFCSetCurrentFC_10
	cmp	cx, [wFontResY]
	jne	SFCSetCurrentFC_10
	cmp	dx, [wFontResX]
	jne	SFCSetCurrentFC_10
	mov	al, es:[di].erFlags
	and	ax, SYNTH_ITALIC
	cmp	ax, [nFontSimFlags]
	jne	SFCSetCurrentFC_10
	mov	ax, es:[di].erScaleX
	cmp	ax, [nScaleFactor]
	jne	SFCSetCurrentFC_10
	mov	ax, es:[di].erSpotSizeX.lo
	cmp	ax, dwSpotX.lo
	jne	SFCSetCurrentFC_10
	mov	ax, es:[di].erSpotSizeX.hi
	cmp	ax, dwSpotX.hi
	jne	SFCSetCurrentFC
	mov	ax, es:[di].erSpotSizeY.lo
	cmp	ax, dwSpotY.lo
	jne	SFCSetCurrentFC
	mov	ax, es:[di].erSpotSizeY.hi
	cmp	ax, dwSpotY.hi
SFCSetCurrentFC_10:
 	jne	SFCSetCurrentFC
	jmp	SFCExit

SFCExit_11:
	xor	ax, ax
	jmp	SFCRealExit

SFCExit_10:
        mov     hFontContext.lo, cx
	mov	hFontContext.hi, cx	;no FC in use.
	dec	cx
	mov	wFontIndex, cx
	mov	[wFC], ax
	jmp	SFCExit

SFCCreateFC:
	push	es:[di].erhFontFile.hi	;pass arguments to OpenFontContext call
	push	es:[di].erhFontFile.lo	;this can be done now since we need to
	push	0			;open a new font context in any case
	push	0			;once we're at this point
	mov	ax, hFontContext.lo
        mov     dx, hFontContext.hi     ;dx is always 0.
	cmp	ax, dx
	jz	SFCJustCreateFC
ifndef	INTERNAL
	cCall	lpfnCloseFontContext, <dx, ax>
else
	cCall	FdCloseFontContext, <dx, ax>
endif

SFCJustCreateFC:
ifndef	INTERNAL
	cCall	lpfnOpenFontContext
else
	cCall	FdOpenFontContext
endif
	mov	cx, ax
	and	cx, dx
	inc	cx
	jcxz	SFCExit_10
	mov	es, lpEFont.sel
	mov	hFontContext.lo, ax
	mov	hFontContext.hi, dx	;need to update global variable now
	mov	ax, es:[di].erEFontIndex
	mov	bx, es:[di].erHeightEM
	mov	cx, es:[di].erVertRes
	mov	dx, es:[di].erHorizRes
	mov	[wFontIndex], ax

SFCSetCurrentFC:
	mov	[wEm], bx
	mov	[wFontResY], cx
	mov	[wFontResX], dx
	mov	[wOrientation], si
	mov	al, es:[di].erFlags
	and	ax, SYNTH_ITALIC
	mov	[nFontSimFlags], ax
	mov	ax, es:[di].erScaleX
	mov	[nScaleFactor], ax
	mov	ax, es:[di].erSpotSizeX.lo
	mov	dwSpotX.lo, ax
	mov	ax, es:[di].erSpotSizeX.hi
	mov	dwSpotX.hi, ax
	mov	ax, es:[di].erSpotSizeY.lo
	mov	dwSpotY.lo, ax
	mov	ax, es:[di].erSpotSizeY.hi
	mov	dwSpotY.hi, ax
	sub	ax, ax			;need to store a lot of zeros here
	mov	pContextInfo.cb.lo, size CONTEXTINFO
	mov	pContextInfo.cb.hi, ax
	mov	pContextInfo.matXform.eM12.fract, ax
	mov	pContextInfo.matXform.eM21.fract, ax

;The rasterizer expects all input in units of EM rather than cell height.
;At this point it is necessary to scale the cell height in device units WRT
;the EM size of the font.  It is also necessary to apply any rotation, if
;necessary.

	mov	pContextInfo.matXform.eM11.fract, ax
	mov	pContextInfo.matXform.eM22.fract, ax
	mov	ax, [wEm]
	push	ax			;compute rotation matrix
	push	wAngle			;args to RCos
	push	ax			;pass to RSin
	push	wAngle
	cCall	RSin
	mov	pContextInfo.matXform.eM12.value, ax
	neg	ax
	mov	pContextInfo.matXform.eM21.value, ax
	cCall	RCos
	mov	pContextInfo.matXform.eM11.value, ax
	mov	pContextInfo.matXform.eM22.value, ax

	test	[nFontSimFlags], SYNTH_ITALIC
	jz	SFCItalicsSet

	mov	ax, SIM_ITALIC
	imul	pContextInfo.matXform.eM11.value
	mov	al, ah
	mov	ah, dl
	add	pContextInfo.matXform.eM21.value, ax
	mov	ax, SIM_ITALIC
	imul	pContextInfo.matXform.eM12.value
	mov	al, ah
	mov	ah, dl
	add	pContextInfo.matXform.eM22.value, ax
SFCItalicsSet:
	cmp	[nScaleFactor], UNITY
	je	SFCScalingApplied

	mov	ax, [nScaleFactor]
	imul	pContextInfo.matXform.eM11.value
	mov	byte ptr pContextInfo.matXform.eM11.value[0], ah
	mov	byte ptr pContextInfo.matXform.eM11.value[1], dl
	cmp	pContextInfo.matXform.eM12.value, 0
	je	SFCScalingApplied
	mov	ax, [nScaleFactor]
	imul	pContextInfo.matXform.eM12.value
	mov	byte ptr pContextInfo.matXform.eM12.value[0], ah
	mov	byte ptr pContextInfo.matXform.eM12.value[1], dl
SFCScalingApplied:
	mov	si, [wFontResX] 	;SI: dpi in X
	cmp	si, [wFontResY] 	;need to munge Xform?
	je	SFCHaveTransform	;no. 1 to 1 aspect ratio device

	mov	ax, pContextInfo.matXform.eM11.value
	imul	si
	mov	bx, [wFontResY]
	mov	cx, bx
	shr	cx, 1			;for rounding
	add	ax, cx
	idiv	bx
	mov	pContextInfo.matXform.eM11.value, ax
	mov	ax, pContextInfo.matXform.eM21.value
	or	ax, ax
	jz	SFCHaveTransform
	imul	si
	add	ax, cx
	idiv	bx
	mov	pContextInfo.matXform.eM21.value, ax

SFCHaveTransform:
	mov	ax, dwSpotX.lo
	mov	bx, dwSpotX.hi
	mov	cx, dwSpotY.lo
	mov	dx, dwSpotY.hi
	mov	pContextInfo.pfxSpot.pt_x.value, bx
	mov	pContextInfo.pfxSpot.pt_x.fract, ax
	mov	pContextInfo.pfxSpot.pt_y.value, dx
	mov	pContextInfo.pfxSpot.pt_y.fract, cx
	lea	ax, pContextInfo	;SS:AX-->context info structure
ifndef	INTERNAL
	cCall	lpfnSetFontContext, <hFontContext, ss, ax>
else
	cCall	FdSetFontContext, <hFontContext, ss, ax>
endif
	mov	[wFC], ax		;need to keep this return value
SFCExit:
	mov	ax, [wFC]
SFCRealExit:
	cwd
ifdef	IDEBUG
	cmp	[wNoise], 0
	je	@f
	push	ax
	mov	ax, CodeOFFSET szDBString_11
	cCall	OutputDebugString, <cs, ax>
	pop	ax
@@:
endif
cEnd

;*******************************Public*Routine*********************************
;This routine is called at textout time.  In case of an engine generated font
;it checks that the characters to be printed are present (width!=0).  If they
;are not, the font-engine is called to generate them!
;Returns a far ptr to the actual font object, i.e., header, char-widths, bits.
;This routine can be called only if the font-engine is installed!
;******************************************************************************

pLoadFunctionTable  label   word
	dw	LoadCharacterOutline
	dw	LoadCharacterBitmap

cProc	LockBits, <NEAR, PUBLIC>, <si, di>
	parmD	lpEFont
	parmD	lpString		;ptr to string
	parmW	nCount			;# of chars in string

	localD	lpEngPFont
	localW	pfnLoadFunction
	localW	wFlags
	localW	nTempCount
	localW	<pDefaultCharOffset, wDefaultOffset2>
	localW	<wEntryOffset6, wEntryOffset2>
cBegin
	sub	ax, ax			;in case we fail, return null ptr
	mov	wFlags, ax		;reset all flags
	mov	pDefaultCharOffset, ax	;NULL ptr
	cmp	lpString.sel, ax	;check that lpString is valid.
	jnz	LBGetStarted
	cmp	nCount, ax		;if !lpStr && !Count then get far ptr
	je	LBGetStarted		;to PFont anyway
	jmps	LBExit_5
LBExit_10:
	pop	ds			; restore DATA segment
	assumes	ds,data
LBExit_5:
	sub	ax, ax
	cwd
	jmp	LBExit			;DX:AX==NULL ptr
LBGetStarted:
	push	ds			;save our data segment
	lds	si, lpEFont		;DS:SI-->engine font selected into DC
	assumes ds, nothing
	mov	al, [si].erFlags
	test	al, TT_GEN_ERROR
ifdef	IDEBUG
	jz	@f
	int	3
	jmps	LBExit_10
@@:
else
	jnz	LBExit_10
endif
	mov	bx, CodeOFFSET pLoadFunctionTable
	test	al, USE_OUTLINE_FORMAT	;assume outline format
	jnz	@f
	inc	bx			;want to load bitmaps
	inc	bx
@@:
	mov	ax, cs:[bx]		;AX: glyph loader function
	mov	pfnLoadFunction, ax	;save locally
;;;;;;; mov	ax, [si].erACTable	;AX offset to A and C width table
;;;;;;; mov	wEntryOffset2, ax	;may need that later
	cCall	GlobalLock, <[si].erhPFont>
	sub	ax, ax
	mov	lpEngPFont.off, ax	;this is the far ptr to be returned by
	mov	lpEngPFont.sel, dx	;this function
	mov	es, dx
	mov	di, ax			;ES:DI-->physical font
	mov	dx, word ptr es:[di].fsFirstChar
	.errnz	fsLastChar-fsFirstChar-1
	sub	dh, dl			;DH: last char-first char
	cmp	es:[di].fsVersion, 300h ;Version >= 300h if BigFont capable
	cmc
	sbb	cl, cl
	and	cx, 1			;CL: 1 if ver 300 or above, else 0
	add	di, fsCharOffset-EXTRA_HEADER_STUFF
	jcxz	LBOldStyle0
	add	di, EXTRA_HEADER_STUFF
LBOldStyle0:				;ES:DI-->PFont's char-offset table
	lds	si, lpString		;DS:SI-->character string
	mov	ax, nCount
	mov	nTempCount, ax
LBCheckCacheLoop:
	dec	nTempCount		;update loop count
	jl	LBWeAreDone_10		;exit when count is < 0
	sub	ax, ax
	lodsb				;get next character in string
	mov	ch, al			;save ASCII value of current char in CX
	sub	al, dl
	cmp	al, dh			;is character in normal range?
	ja	LBCheckDefaultCharacter ;no.  Go do next character.
	shl	ax, 1			;compute offset into char-width table
LBComputeOffset:
	mov	bx, ax
	shl	ax, cl
	add	bx, ax
	mov	wEntryOffset6, bx	;may need this value later on
	cmp	word ptr es:[di][bx][2], 0  ;is this character resident?
	jne	LBCheckCacheLoop	;yes!  Be happy and try next character
	lea	ax, wFlags		;need to remember if FC had been set
LBLoadGlyph:
	cCall	pfnLoadFunction, <lpEFont, lpEngPFont, ax>  ;BX:AX-->PFont
	or	bx, bx			;if ret val==0 then cache failed
	jz	LBCleanCache		;realloc failed!
	and	ax, bx			;now check if we successfully created
	inc	ax			;the glyph
	jz	LBRasterizerFailed	;couldn't rasterize glyph--use default

	mov	lpEngPFont.sel, bx	;save sel to PFont (ES already updated)
	jmps	LBCheckCacheLoop

LBWeAreDone_10:
	jmp	LBWeAreDone

LBCleanCache:
	test	wFlags, GLYPHS_PURGED	;restarted from scratch before?
	jnz	LBWeAreDone_10		;yes. there is nothing we can do now
	mov	pDefaultCharOffset, 0
	or	wFlags, GLYPHS_PURGED	;indicate restart from scratch
	cCall	CleanCache, <lpEFont>	;discard all glyphs
	mov	lpEngPFont.sel, es	;PFont selector may have changed
	jmps	LBOldStyle0		;start from the top

LBCheckDefaultCharacter:		;out of range vector
	mov	ch, 0			;need to check/get default character
	mov	ax, 2			;want to check on default char (2nd
	jmps	LBComputeOffset 	; in any scalable font).

LBRasterizerFailed:

; if the rasterizer failed because a bad font has caused a GP fault in it,
; fail the call now.

	pop	ax			;get our DS back.
	push	ds			;save current ds
	mov	ds,ax			;load our DS
	assumes	ds,Data
	test	[wRasterizerEnabled],RASTERIZER_ENABLED
	pop	ds			;restore ds
	assumes	ds,nothing
	push	ax			;save our ds
	jnz	LBGetDefaultGlyph	;rasterize the default glyph
	jmp	LBExit_10		;return failure

LBGetDefaultGlyph:

	xor	ah,ah			;needs to be zero for following code

;use default char

	mov	al, ch			;want to compute offset into AC table
	sub	al, dl
	shl	ax, 1			;AH was zero already
	mov	wEntryOffset2, ax
	mov	es, lpEngPFont.sel
	cmp	pDefaultCharOffset, 0	;see if index was computed before
	jne	LBHaveDefaultChar

	sub	ah, ah
	mov	al, es:[fhDefaultChar]
	shl	ax, 1			;AX: default char index times 2
	mov	wDefaultOffset2, ax	;save locally
	mov	bx, ax			;compute offset into char offset table
	shl	ax, cl			;for default char
	add	bx, ax			;ES:DI+BX-->char offset of default char
	lea	ax, es:[bx][di] 	;AX: offset to default char entry
	mov	pDefaultCharOffset, ax	;save locally
	cmp	word ptr es:[bx][di][2], 0
	jnz	LBHaveDefaultChar

	lea	ax, wFlags		;need to remember if FC had been set
	sub	ch, ch			;want to get default character
	cCall	pfnLoadFunction, <lpEFont, lpEngPFont, ax>
	or	bx, bx			;check that pointer is okay
	jz	LBCleanCache		;null ptr: realloc failed for cache
	and	ax, bx			;did rasterization of default char
	inc	ax			;succeed?
	jz	LBWeAreDone		;no.  There is nothing we can do now.
	mov	lpEngPFont.sel, bx	;selector may have changed
LBHaveDefaultChar:
	push	cx
	push	si			;save SI and DI
	push	di			;copy char offset entry
	push	ds
	add	di, wEntryOffset6	;ES:DI-->target entry
	mov	si, pDefaultCharOffset	;ES:SI-->default char (source) entry
	movs	word ptr es:[di], word ptr es:[si]
	movs	word ptr es:[di], word ptr es:[si]
	or	cl, cl
	jz	LBEntryCopied
	movs	word ptr es:[di], word ptr es:[si]
LBEntryCopied:
	mov	cx, wEntryOffset2
	mov	bx, wDefaultOffset2
	lds	si, lpEFont
	mov	di, [si].erWidthTable	;DI: offset to width table in PFont
	mov	si, [si].erACTable	;SI: offset to AC table in PFont
	mov	ax, es:[si][bx] 	;AX: A and C width of default char
	add	si, cx			;ES:SI-->where to store AC of default
	mov	es:[si], ax
	lea	si, [di][bx]		;ES:SI-->width of default character
	add	di, cx			;ES:DI-->where to store width of char
	movs	word ptr es:[di], word ptr es:[si]
	pop	ds
	pop	di
	pop	si
	pop	cx
	jmp	LBCheckCacheLoop

LBWeAreDone:
	pop	ds			;restore our data segment
	les	di, lpEngPFont
	assumes es, nothing
	mov	ax, es:[di].fsBitsOffset.lo
	mov	es:[di].fsBitsPointer.off, ax
	mov	es:[di].fsBitsPointer.sel, es
	lea	ax, es:[di].fsType	;make it look like a device font
	mov	dx, es
LBExit:
cEnd

;********************************Public*Routine********************************
;This function is called when there is not enough room in the PFont to store
;the next glyph bitmap.  This function will attempt to grow the PFont and
;if it succeeds return a pointer to the new PFont object.  If it fails, a
;NULL pointer is returned.
;
;On entry:  DS:SI-->EFont, PFont is locked
;On exit:   DX:AX-->PFont, PFont is locked
;******************************************************************************

public	CheckCacheFar
CheckCacheFar	proc far
	cCall	CheckCache
	ret
CheckCacheFar endp

cProc	CheckCache, <NEAR, PUBLIC>
cBegin
	cCall	GlobalUnlock, <[si].erhPFont>
	mov	ax, [si].erBlockSizeInc.lo
	mov	dx, [si].erBlockSizeInc.hi
	add	ax, [si].erSizePFont.lo
	adc	dx, [si].erSizePFont.hi ;DX:AX total amount on memory needed now
	jz	CCHaveSize
	test	[si].erFlags, BIGFONT
	jz	CCFlushGlyphCache

CCHaveSize:
	mov	cx, GMEM_MOVEABLE or GMEM_ZEROINIT or GMEM_SHARE
	cCall	GlobalReAlloc, <[si].erhPFont, dx, ax, cx>
	or	ax, ax			;successfully grown PFont?
	jz	CCFlushGlyphCache	;no.  Need to throw out some glyphs now
	mov	[si].erhPFont, ax	;save new handle to PFont
	mov	bx, [si].erBlockSizeInc.lo
	mov	dx, [si].erBlockSizeInc.hi
	add	[si].erSizePFont.lo, bx ;update size of PFont
	adc	[si].erSizePFont.hi, dx
	add	[si].erFreeSize.lo, bx	;update size of free memory
	adc	[si].erFreeSize.hi, dx
	cCall	GlobalLock, <ax>	;DX:AX-->PFont
ifdef	IDEBUG
	or	dx, dx
	jnz	CCDone
	int	3			;BAD ERROR! force break point
endif
	jmps	CCDone

CCFlushGlyphCache:			;realloc failed.  Leave cleanup to caller
	cCall	GlobalLock, <[si].erhPFont>
	sub	ax, ax			;just a stub for now.
	cwd				;return NULL pointer to PFont
CCDone:
cEnd

cProc	CleanCache, <NEAR, PUBLIC>, <cx, dx>
	parmD	lpEFont
cBegin
	lds	si, lpEFont
	cCall	GlobalUnlock, <[si].erhPFont>
	cCall	GlobalFree, <[si].erhPFont>
	cCall	MakePFont, <ds, si>
ifdef	IDEBUG
	or	ax, ax			;did we succeed?
	jnz	CCExit			;no!?! (should never fail)
	int	3
CCExit:
endif
cEnd

if 0
cProc	LoadCharBitmap, <FAR, PUBLIC>, <es>
	parmD	lpEngFont
	parmD	lpPhyFont
	localW	wLocalFlag
cBegin
	mov	wLocalFlag, FC_SET
	lea	ax, wLocalFlag
	cCall	LoadCharacterBitmap, <lpEngFont, lpPhyFont, ax>
cEnd
endif

;*******************************Private*Routine********************************
;On entry: ES:DI-->PFont's char-offset table, CL: ver300 flag, CH: ASCII value
;of character to be fetched, ES:[DI][BX]-->this characters char-offset table
;entry. DL=First char, DH=LastChar-FirstChar
;On exit:
;   BX:AX   ptr to physical font if successful.  There are two error exit
;	    values possible: 0L if reallocation for PFont failed, or -1L if
;	    the rasterizer failed to rasterize the glyph requested.
;******************************************************************************

ifdef	IDEBUG
szDBString_12	db  'Entering LoadCharacterBitmap', 10, 13, 0
szDBString_13	db  'Leaving  LoadCharacterBitmap'
endif
ifdef	DEBUG
szTerminator	db  10, 13, 0
endif

cProc	LoadCharacterBitmap, <NEAR, PUBLIC>, <ds, si, di, dx, cx>
	parmD	lpEngFnt
	parmD	lpPhysFnt
	parmW	pStatusFlag

	localW	<pCharInc, pACTable>		    ;the declaration of the 1st
	localD	lpCharOffsetEntry		    ;local variables and the
	localD	lhFontContext			    ;passed arguments must be
	localD	lpfnFdQueryCharAttr		    ;the same as in LCO all the
	localV	pBmpMetrics, %(size BITMAPMETRICS)  ;way up to wModeFlag
	localV	pCharAttr, %(size CHARATTR)
	localW	wCharBias
	localW	wModeFlag

ifdef	DEBUG
	localW	nChar
endif
	localW	wSrcInc
	localW	iLoop
	localW	oLoop
	localW	nWidthBytes
cBegin
	assumes ds, nothing
	assumes es, nothing
ifdef	DEBUG
	sub	ax, ax
	mov	al, ch
	mov	nChar, ax
endif
ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, CodeOFFSET szDBString_12
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
if	LINEAR_SCALING
	mov	ax, FD_QUERY_BITMAPMETRICS or FD_QUERY_LINEAR_THRESHOLD
else
	mov	ax, FD_QUERY_BITMAPMETRICS
endif
	cCall	QuerySizeAndMetrics	;do pre-proc, query metrics
	inc	bx			;check if return value is -1L (error)
	jz	LCBErrorExit_1		;if this is the case, return 0 (error)

	lds	si, lpEngFnt
	assumes ds, nothing
	mov	ax, pBmpMetrics.sizlExtent.lo
	test	[si].erFlags, ROTATED
	jz	LCWGetFNTDimensions

	add	ax, 1fh 		;round up to DWORD boundary
	and	al, 0e0h
	shr	ax, 3
	mov	iLoop, ax
	mul	pBmpMetrics.sizlExtent[4].lo
	mov	pCharAttr.dwBufferLen.lo, ax
	mov	pCharAttr.dwBufferLen.hi, dx
	add	ax, size GLYPHMETRICS
	adc	dx, 0
	jmps	LCWCompareSize

LCWGetFNTDimensions:
	neg	ax			;in case the glyph bitmap has a width
	cmc				;of zero, make it at least one to get
	sbb	ax, 0			;the display driver to draw the character
	neg	ax			;non-zero width in AX now
	add	ax, 07h 		;round up to next byte boundary
	shiftr	ax, 3
	mov	iLoop, ax		;glyph width in bytes =inner loop count
LCWCheckFreeSize:
	mul	[si].erPixHeight	;AX:DX max size of glyph bmp in bytes
LCWCompareSize:
	mov	bx, [si].erFreeSize.lo
	mov	cx, [si].erFreeSize.hi	;CX:BX how much memory is still avail.
	cmp	dx, cx			;now check whether the glyph bmp will
	jb	LCBWillFit		; fit in the amount of memory left
	ja	LCBWillNotFit
	cmp	bx, ax
	ja	LCBWillFit

LCBWillNotFit:
	cCall	CheckCache		;try to grow PFont
	or	dx, dx			;were we successful adding memory?
	jz	LCBErrorExit		;No!  exit with error (AX=0)
	mov	lpPhysFnt.sel, dx	;update selector to PFont in all places
	mov	lpCharOffsetEntry.sel, dx
	mov	ax, iLoop
	jmps	LCWCheckFreeSize

LCBErrorExit_1: 			;use this error exit vector if a
	mov	ax, -1			;glyph wasn't rasterized for some
	mov	bx, ax			;reason.  Return -1L in BX:AX
	jmp	LCBExit_10

LCBErrorExit:
	sub	ax, ax
	sub	bx, bx			;return a NULL pointer in BX:AX
	jmp	LCBExit_10

LCBWillFit:				;glyph will fit in what is left

;The actual glyph is loaded into a temporary location.	From there it is copied
;to its final destination and is on the fly aligned relative to its character
;origin.

	or	pCharAttr.iQuery.lo, FD_QUERY_CHARIMAGE
	test	[si].erFlags, ROTATED
	jz	LCBSetUnRotatedParams

	les	di, lpCharOffsetEntry
	mov	ax, pBmpMetrics.sizlExtent.lo
	stosw				;store char width (may be zero)
	cCall	StoreGlyphOffset	;store glyph offset; ES:(E)DI-->glyph
	cCall	CopyHeader		;create and copy GLYPHDATA struc
	jmps	LCBGetGlyph

LCBErrorExit_2:
	jmps	LCBErrorExit_1

LCBSetUnRotatedParams:
	mov	ax, [si].erTempBufferSize
	mov	pCharAttr.dwBufferLen.lo, ax
	mov	ax, [si].erTempOffset
	mov	pCharAttr.lpBuffer.off, ax
	mov	ax, lpPhysFnt.sel
	mov	pCharAttr.lpBuffer.sel, ax
LCBGetGlyph:
	lea	ax, pCharAttr
	lea	bx, pBmpMetrics
ifndef	INTERNAL
	cCall	lpfnFdQueryCharAttr,<lhFontContext,ss,ax,ss,bx>
else
	cCall	FdQueryCharAttr,<lhFontContext,ss,ax,ss,bx>
endif
	and	ax, dx			;check if return value is -1L (error)
	test	[si].erFlags, ROTATED
	jz	@f
	cCall	SelectorCleanup
	mov	es, lpCharOffsetEntry.sel
@@:
	inc	ax			;if this is the case, return -1L (error)
	jz	LCBErrorExit_2

	test	[si].erFlags, ROTATED
	jz	LCBDoNormalPostProcessing

	cCall	UpdateEFont
	jmp	LCBExit_5

LCBDoNormalPostProcessing:
	mov	es, lpPhysFnt.sel	;time to store cell and A and C widths
	mov	ax, pBmpMetrics.pfxCharInc.pt_x.value
	add	pBmpMetrics.pfxCharInc.Pt_x.fract, HALF16DOT16
	adc	ax, 0
	mov	di, pCharInc
ifdef   DEBUG                           ;make sure advance width hasn't
	test	[si].erFlags, CHAR_WIDTHS_LOADED
	jz	LCBSameWidth
	cmp	ax, es:[di]		;changed!
	je	LCBSameWidth		;width is fine.

        DebugErr DBF_WARNING,"TrueType font width mismatch"
	lea	dx, nChar		;didn't match.  Also show the
	cCall	OutputDebugString, <ss, dx> ;character that is involved
	push	cs
	push	CodeOFFSET szTerminator
	cCall	OutputDebugString
LCBSameWidth:
endif
	stosw				;save character increment (cell width)
	mov	dx, ax			;time to save A and C widths
	mov	di, pACTable
	mov	ax, pBmpMetrics.pfxOrigin.pt_x.value
	add	pBmpMetrics.pfxOrigin.pt_x.fract, HALF16DOT16
	adc	ax, 0
	stosb				;save A width (X origin in cell)
	neg	ax			;AX: -A
	add	ax, dx			;AX: B+C
	sub	ax, pBmpMetrics.sizlExtent.lo
	stosb				;AL: C width: cell width-org X-bmp width

	mov	di, lpCharOffsetEntry.off
	mov	ax, pBmpMetrics.sizlExtent.lo
	neg	ax			;in case the glyph bitmap has a width
	cmc				;of zero, make it at least one to get
	sbb	ax, 0			;the display driver to draw the character
	neg	ax			;non-zero width in AX now
	stosw				;store char width
	cCall	StoreGlyphOffset	;store glyph offset; ES:(E)DI-->glyph

	mov	cx, iLoop		;CX: black box width in bytes
	jcxz	LCBExit_1		;nothing to do for 0 width bmp
	mov	dx, cx			;CX, DX: black box width in bytes
	add	cx, 03h
	and	cx, 0fffch		;CX: # of DWORDS in bmp
	mov	nWidthBytes, cx 	;save width in bytes of each scan line
	sub	cx, dx			;CX: # of bytes to skip at end of line
	mov	wSrcInc, cx		;save locally

	mov	ax, dx			;AX: char width in bytes
	mov	cx, [si].erPixHeight
	mul	cx			;AX: size in bytes of glyph bmp
	sub	[si].erFreeSize.lo, ax	;update amount of memory still available
	sbb	[si].erFreeSize.hi, dx	; in cache
	add	[si].erCurrOffset.lo, ax;update position where to put next
	adc	[si].erCurrOffset.hi, dx;glyph bmp in font

	mov	ax, [si].erAscent	;AX: (Ascent-org.y)
	sub	ax, pBmpMetrics.pfxOrigin.pt_y.value
	add	pBmpMetrics.pfxOrigin.pt_y.fract, HALF16DOT16
	sbb	ax, 0

;At this point: AX contains the number of pels (scan lines) the black box needs
;to be offset (shifted down) from the top of the character cell.  Note that the
;cell origin is in the upper left hand corner in Windows.  For some reason, the
;black box does not fit into the character cell in all cases.  In that event
;the extents need to be modified to assure that the black box fits into the
;cell.

	mov	bx, ax			;save amount of padding in BX
	cmp	ax, 0			;need to clip on top?
	jge	LCBClipBottom		;need to clip on top.

	neg	ax			;AX: amount to clip on top
	sub	pBmpMetrics.sizlExtent[4].lo, ax    ;shrink size of black box
	jle	LCBExit_01		    ;be sure it positive
	mul	nWidthBytes		    ;AX: # of scans to skip, DX==0
	jo	LCBExit_02		    ;cannot exceed 64k
	sub	pCharAttr.dwBufferLen.lo, ax
	jle	LCBExit 		    ;cannot skip entire buffer
	add	pCharAttr.lpBuffer.off, ax  ;adjust start of black box
	sub	ax, ax			;AX, BX: amount of padding (==0)
	sub	bx, bx
LCBClipBottom:
	cmp	ax, cx			;CX: cell height in pels
	jge	LCBExit 		;nothing shows
	add	ax, pBmpMetrics.sizlExtent[4].lo
	sub	ax, cx			;does it fit on bottom?
	jle	LCBClippedToCell	;yes.

	sub	pBmpMetrics.sizlExtent[4].lo, ax
	jle	LCBExit 		;exit if nothing will show

LCBClippedToCell:
	mov	cx, pBmpMetrics.sizlExtent[4].lo
	mov	ax, nWidthBytes
	mul	cx			;DX:AX: total black box size in bytes
LCBExit_02:
	jo	LCBExit 		;cannot exceed 64k
	cmp	pCharAttr.dwBufferLen.lo, ax
LCBExit_01:
	jle	LCBExit

LCBExit_1:				;CX==0 exit vector
	jcxz	LCBExit 		;can't copy 0 height bmp
	mov	oLoop, cx		;clipped glyph height=outer loop count
	mov	ax, [si].erPixHeight	;set up for shift and transfer loop
	dec	ax			;AX: dest ptr increment after movsb
	test	[si].erFlags, BIGFONT	;is it a big font?
	mov	si, pCharAttr.lpBuffer.off  ;ES:SI-->glyph bmp
	jnz	LCBDoBigFont

	add	di, bx			;ES:DI-->where to place char cell
LCBColumnLoop:
	mov	dx, iLoop		;DX: inner loop counter
	mov	bx, di
LCBRowLoop:
	movs	byte ptr es:[di], byte ptr es:[si]
	add	di, ax
	dec	dx
	jnz	LCBRowLoop
	add	si, wSrcInc		;advance to next src scanline
	lea	di, [bx][1]		;advance to next column
	loop	LCBColumnLoop
	jmps	LCBExit

LCBDoBigFont:
.386
	movzx	esi, si 		;clear high word of ESI
	movzx	eax, ax 		;clear high word of EAX
	movzx	ebx, bx 		;clear high word of EBX
	add	edi, ebx		;ES:EDI-->where to place char cell

LCBBigColumnLoop:
	mov	dx, iLoop		;DX: inner loop counter
	mov	ebx, edi
LCBBigRowLoop:
	movs	byte ptr es:[edi], byte ptr es:[esi]
	db	66h
	db	67h
	nop
	add	edi, eax
	dec	dx
	jnz	short LCBBigRowLoop
	add	si, wSrcInc		;advance to next src scanline
	lea	edi, [ebx][1]		;advance to next column
	loop	LCBBigColumnLoop
.286
	errn$	LCBExit 		;now we're done!

LCBExit:
	mov	si, lpEngFnt.off
	mov	es, lpPhysFnt.sel	;blank out target bmp for glyph
	mov	di, [si].erTempOffset	;ES:DI-->temp bmp storeage area
	mov	cx, [si].erTempBufferSize
	sub	ax, ax			;need to store a lot of zeros now
	shr	cx, 1			;CX must be even
rep	stosw
LCBExit_5:
	mov	ax, lpPhysFnt.off	;return success
	mov	bx, lpPhysFnt.sel	;BX:AX-->PFont
LCBExit_10:

ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, CodeOFFSET szDBString_13
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
cEnd

;----------------------------------------------------------------------------;
public	StoreGlyphOffsetFar
StoreGlyphOffsetFar proc far
	call	StoreGlyphOffset
	ret
StoreGlyphOffsetFar endp

cProc	StoreGlyphOffset, <NEAR, PUBLIC>
cBegin
	cmp	wModeFlag, 0		;in p-mode on 386 or 486?
	je	@f			;no.
.386
	movzx	edi, di 		;clear high word of EDI
.286
@@:
	mov	ax, [si].erCurrOffset.lo;assume 2.X font format
	stosw				;save offset to bits
	test	[si].erFlags, BIGFONT	;can it do BigFonts??
	jz	@f			;no, do the lame thing
.386
	mov	eax, [si].erCurrOffset	;save double word offsets
	dec	di
	dec	di
	stosd
	mov	edi, eax
.286
@@:
	mov	di, ax			;ES:(E)DI-->where to put glyph bmp
cEnd

;*********************************Public*Routine*******************************
;this is a helper function.  It assumes that all the local variable referenced
;in this routine are defined in the callers local stack frame.	It can be
;called from more than one routine only if the local variables are defined
;identically in each caller.
;This routine will initialize some local data structures, copy global data
;into the local stack frame, and call the rasterizer.
;
;On exit:   DX:AX   return value from FdQueryCharAttr()
;******************************************************************************

public	QuerySizeAndMetricsFar
QuerySizeAndMetricsFar proc far
	cCall	QuerySizeAndMetrics
	ret
QuerySizeAndMetricsFar endp
	
cProc	QuerySizeAndMetrics, <NEAR, PUBLIC>
cBegin
	mov	pCharAttr.iQuery.lo, ax
	lds	si, lpEngFnt		;DS:SI-->engine realized font
	assumes ds, nothing
	mov	ax, [si].erCharBias
	mov	wCharBias, ax
	add	bx, di			;ES:[di][bx]-->current char offset entry
	mov	lpCharOffsetEntry.off, bx
	mov	lpCharOffsetEntry.sel, es
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	sub	ax, ax
	mov	pCharAttr.caSize.lo, size CHARATTR
	mov	pCharAttr.caSize.hi, ax
	mov	pCharAttr.iQuery.hi, ax
	mov	pCharAttr.lpBuffer.off, ax
	mov	pCharAttr.lpBuffer.sel, ax
	dec	ax			;AX==-1
	mov	pCharAttr.dwBufferLen.hi, ax
	mov	pCharAttr.dwBufferLen.lo, ax
	mov	di, lpPhysFnt.off	;ES:DI-->Phys font
	mov	bl, ch			;char index passed in CH
	sub	bh, bh
	or	ch, ch
	jz	QSMIsDefault
	mov	cx, wCharBias
	jcxz	QSMIsAnsi

	add	cx, bx
	mov	pCharAttr.gi, cx
	jmps	QSMHaveCharCode

QSMIsDefault:
	mov	pCharAttr.gi, bx
	mov	bl, es:[di].fhDefaultChar
	jmps	QSMHaveUnbiasedCharCode

QSMIsAnsi:
	shl	bx, 1
	mov	ax, [bx].pCharXlateTable
	mov	pCharAttr.gi, ax
	shr	bx, 1			;BX: character to rasterize
QSMHaveCharCode:
	sub	bl, es:[di].fhFirstChar ;BX: char - (first char)
QSMHaveUnbiasedCharCode:
	shl	bx, 1			;BX: offset into width and AC table
ifndef	INTERNAL
	mov	ax, lpfnQueryCharAttr.hi
	mov	lpfnFdQueryCharAttr.hi, ax
	mov	ax, lpfnQueryCharAttr.lo
	mov	lpfnFdQueryCharAttr.lo, ax
endif
	lds	si, lpEngFnt		;DS:SI-->engine realized font struct
	assumes ds, nothing		;time to see if glyph bmp will fit into
	mov	ax, [si].erWidthTable	;AX: offset to base of char width tbl
	add	ax, bx			;add offset into table
	mov	pCharInc, ax		;save locally
	mov	ax, [si].erACTable	;AX: offset to base of AC width table
	add	ax, bx			;add offset into table
        mov     pACTable, ax            ;save locally
        sub     ax, ax
        mov     bx, __WinFlags
        test    bx, 0ch                 ;386 or 486?
        jz      QSMStoreFlags           ; not 386 save 0
        inc     ax
QSMStoreFlags:
        mov     wModeFlag, ax           ;1 if Pmode and 386 or 486, else 0

	mov	bx, pStatusFlag
	test	word ptr ss:[bx], FC_SET
	jnz	QSMHaveFC
	cCall	SetFontContext, <ds, si, [si].erEscapement>
	mov	bx, ax
	and	bx, dx
	inc	bx
	jz	QSMExit

	mov	bx, pStatusFlag
	or	word ptr ss:[bx], FC_SET
QSMHaveFC:
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	mov	ax, hFontContext.hi	;copy handle to font context to local
	mov	lhFontContext.hi, ax	;variable for later use.  Need to do
	mov	ax, hFontContext.lo	;this after SetFontContext was called
	mov	lhFontContext.lo, ax
	lea	ax, pCharAttr		;time to get the bitmap metrics of the
	lea	bx, pBmpMetrics 	;glyph to rasterize
ifndef	INTERNAL
	cCall	lpfnFdQueryCharAttr,<hFontContext,ss,ax,ss,bx>
else
	cCall	FdQueryCharAttr,<hFontContext,ss,ax,ss,bx>
endif
QSMExit:
	mov	bx, ax			;need to check for two possible exit
	mov	cx, ax			;conditions: zero (use CX) ZR set
	and	bx, dx			;or error (DX:AX==-1L) (use BX)
	or	cx, dx
	mov	pCharAttr.dwBufferLen.hi, 0
cEnd

cProc	CopyHeader, <NEAR, PUBLIC>
cBegin					;on entry: ES:EDI-->glyph data
	sub	dx, dx			;need a word of zeros a few times
	push	dx			;don't need cell increment value here
	push	dx
	mov	ax, pBmpMetrics.pfxOrigin.pt_y.value
	add	pBmpMetrics.pfxOrigin.pt_y.fract, HALF16DOT16
	adc	ax, dx
	push	ax
	mov	ax, pBmpMetrics.pfxOrigin.pt_x.value
	add	pBmpMetrics.pfxOrigin.pt_x.fract, HALF16DOT16
	adc	ax, dx
	push	ax
	push	pBmpMetrics.sizlExtent[4].lo
	push	pBmpMetrics.sizlExtent.lo
	test	[si].erFlags, BIGFONT
	jz	CHStoreMetrics16
.386
	push	es			;arg to AllocSelector
	push	[si].erhPFont		;arg to GlobalFix
	cCall	GlobalFix
	cCall	AllocSelector
	push	ax			;args to LongPtrAdd
	push	0
	push	edi
	cCall	LongPtrAdd		;DX:AX normalized far ptr

	lea	ebx, [eax][size GLYPHMETRICS]
	mov	pCharAttr.lpBuffer.off, bx
	mov	pCharAttr.lpBuffer.sel, dx
	mov	di, ax
	mov	es, dx			;ES:DI-->where to store glyph header
	jmps	CHDoTheWork
.286

CHStoreMetrics16:
	lea	ax, [di][size GLYPHMETRICS]
	mov	pCharAttr.lpBuffer.off, ax
	mov	pCharAttr.lpBuffer.sel, es
CHDoTheWork:
	mov	cx, 6			;loop counter to store metrics
CHStore16Loop:
	pop	ax
	stosw
	loop	CHStore16Loop
CHExit:
cEnd

cProc	SelectorCleanup, <NEAR, PUBLIC>, <ax>
cBegin
	test	[si].erFlags, BIGFONT
	jz	SCExit

	push	pCharAttr.lpBuffer.sel	;need to free this selector now
	cCall	FreeSelector
	push	[si].erhPFont		;unfix PFont
	cCall	GlobalUnFix
SCExit:
cEnd

cProc	UpdateEFont, <NEAR, PUBLIC>
cBegin					;on entry: DS:SI-->EFont
	mov	ax, pCharAttr.dwBufferLen.lo
	mov	dx, pCharAttr.dwBufferLen.hi
	add	ax, size GLYPHMETRICS
	adc	dx, 0
	sub	[si].erFreeSize.lo, ax	;update amount of memory still available
	sbb	[si].erFreeSize.hi, dx	; in cache
	add	[si].erCurrOffset.lo, ax;update position where to put next
	adc	[si].erCurrOffset.hi, dx;glyph bmp in font
cEnd

;******************************Public*Routine**********************************
;This function is called to load the outline for the glyph specified in CH.
;The ouline is stored in the PFont and has a corresponding char offset entry
;just like any other font.  Here the width of the glyph==cell width since
;any additional spacing info is contained in the outline data themselves.
;
;On exit:
;   BX:AX   ptr to physical font if successful.  There are two error exit
;	    values possible: 0L if reallocation for PFont failed, or -1L if
;	    the rasterizer failed to rasterize the requested glyph.
;******************************************************************************

MAXPOINTS	equ 256
dwptr		equ dword ptr

cProc	LoadCharacterOutlineFar, <FAR, PUBLIC>
	parmD	lpEngFnt
	parmD	lpPhysicalFont
	parmW	pStatusFlag		;is in callers stack frame
cBegin
	cCall	LoadCharacterOutline, <lpEngFnt, lpPhysicalFont, pStatusFlag>
cEnd

cProc	LoadCharacterOutline, <NEAR, PUBLIC>, <ds, si, di, dx, cx>
	parmD	lpEngFnt
	parmD	lpPhysicalFont
	parmW	pStatusFlag		;is in callers stack frame

	localW	<pCharInc, pACTable>
	localD	lpCharOffsetEntry
	localD	lhFontContext
	localD	lpfnFdQueryCharAttr
	localV	pBmpMetrics, %(size BITMAPMETRICS)
	localV	pCharAttr, %(size CHARATTR)
	localW	wCharBias
	localW	wModeFlag		;all locals must be same as in LCBmp!!
cBegin
if	LINEAR_SCALING
	mov	ax, FD_QUERY_BITMAPMETRICS or FD_QUERY_NATIVE_OUTLINE  or FD_QUERY_LINEAR_THRESHOLD
else
	mov	ax, FD_QUERY_BITMAPMETRICS or FD_QUERY_NATIVE_OUTLINE
endif
	cCall	QuerySizeAndMetrics	;leaves DS=Data
;	jz	LCONullGlyph		;check various exit conditions
	inc	bx
	jz	LCOErrorExit

	mov	pCharAttr.dwBufferLen.lo, ax
	mov	pCharAttr.dwBufferLen.hi, dx
	lds	si, lpEngFnt
	assumes ds, nothing
LCOCompareSize:
	add	ax, size GLYPHMETRICS	;need to account for header
	adc	dx, 0
	mov	bx, [si].erFreeSize.lo
	mov	cx, [si].erFreeSize.hi	;CX:BX how much memory is still avail.
	cmp	dx, cx			;now check whether the glyph bmp will
	jb	LCOWillFit		; fit in the amount of memory left
	ja	LCOWillNotFit
	cmp	bx, ax
	ja	LCOWillFit

LCOWillNotFit:
	cCall	CheckCache		;try to grow PFont
	or	dx, dx			;were we successful adding memory?
	jz	LCOErrorExit_1		;No!  exit with error (AX=0)
	mov	lpPhysFnt.sel, dx	;update selector to PFont in all places
	mov	lpCharOffsetEntry.sel, dx
	mov	ax, pCharAttr.dwBufferLen.lo
	mov	dx, pCharAttr.dwBufferLen.hi
	jmps	LCOCompareSize

LCOErrorExit_2: 			;rasterizer failed; blank this entry
	les	di, lpCharOffsetEntry	;ES:DI-->char offset entry to wipe out
	sub	ax, ax
	stosw				;no width
	stosw				;no offset
	cmp	es:[0].fhVersion, 300h
	jb	LCOErrorExit
	stosw

LCOErrorExit:
	mov	ax, -1			;glyph wasn't rasterized for some
	mov	bx, ax			;reason.  Return -1L in BX:AX
	jmps	LCOExit

LCOErrorExit_1:
	sub	ax, ax
	sub	bx, bx			;return a NULL pointer in BX:AX
	jmps	LCOExit

LCOWillFit:
	les	di, lpCharOffsetEntry
	mov	ax, pBmpMetrics.pfxCharInc.pt_x.value
	shl	pBmpMetrics.pfxCharInc.pt_x.fract, 1
	adc	ax, 0			;AX: cell width of glyph
	stosw				;store char (ink) width (may be zero)
	test	[si].erFlags, ROTATED
	jnz	@f
	mov	bx, pCharInc		;outline vertices are cell origin
	mov	es:[bx], ax		;relative ==> cell width==advance width
@@:
	cCall	StoreGlyphOffset	;store glyph offset; ES:(E)DI-->glyph
	cCall	CopyHeader
	lea	ax, pCharAttr		;time to call the rasterizer and get
	lea	bx, pBmpMetrics 	;the raw outline
ifndef	INTERNAL
	cCall	lpfnFdQueryCharAttr,<lhFontContext,ss,ax,ss,bx>
else
	cCall	FdQueryCharAttr,<lhFontContext,ss,ax,ss,bx>
endif
	and	ax, dx			;check if return value is -1L (error)
	cCall	SelectorCleanup 	;preserves AX
	mov	es, lpPhysFnt.sel	;caller expects that nonsense
	inc	ax			;if this is the case, return -1L (error)
	jz	LCOErrorExit_2

	cCall	UpdateEFont
LCONullGlyph:
	mov	ax, lpPhysFnt.off	;return success
	mov	bx, lpPhysFnt.sel	;BX:AX-->PFont
LCOExit:
cEnd

sEnd Code

end


