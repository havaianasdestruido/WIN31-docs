	title	GetTextExtent

;----------------------------Module-Header------------------------------;
; Module Name: gettexte.asm
;
; InitFonts.
; 
; Routines:
; DWORD GetBasicExtent(HDC hDC, LPSTR lpString, INTEGER nCount,
;				WORD rundda, LPINT lpdx)
; DWORD API IGetTextExtent(HDC hDC, LPSTR lpString, INTEGER nCount)
; INTEGER FAR XTrans(HDC hDC, INTEGER Xvalue)
; INTEGER FAR YTrans(HDC hDC, INTEGER Yvalue)

; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; GetTextExtent, and supporting cast
;
; History:
;  August 5, 1991  -by-  Murray Sargent III
;	Added prototypes and comments
;
;-----------------------------------------------------------------------;

	%out	GetTextExtent
	page	,132
	.xlist
	include cmacros.inc
	include gdimacro.inc
	include	gditype.inc
	include	gdidc.inc
	include gdiinfo.inc
	include gdiobj.inc
	include	gdixform.inc
	include gdipfont.inc
	include fontdefs.inc
	include gdifeng.inc		;e-font related definitions
ifdef	DBCS_VERT
	include	gdilfont.inc
endif
	.list

	ExternFP	GlobalLock
	ExternFP	GlobalUnlock

	ExternFP	MulDiv			; muldiv.asm
	ExternFP	GetPFont		; getpfont.asm
	ExternFP	VectTextOutput		;
	ExternFP	DPtoLP			; xlate.asm
	ExternNP	LPtoSP			; xlate.asm
;	 externNP	 InitCharWidth		 ; fonteng1.asm
	externNP	EngineGetBasicExtent	;in fonteng1.asm
			; this is in _TEXT, so we can make a near call
ifdef	DBCS_VERT
	ExternFP	GetSimExtent		; awmisc.c

Font_Header_Type	struc
_Version	dw	0
_Size		dd	0
_Copyright	db	60 dup(?)
Font_Header_Type	ends

ANGLE_0		equ	0
ANGLE_90	equ	1
ANGLE_180	equ	2
ANGLE_270	equ	3
ANGLE_VERT	equ	01h	; mask pattern
endif  ; DBCS_VERT

sBegin	data

	ExternW	TargetPDevice

sEnd	data

sBegin	code
assumes cs,code
assumes ds,data
;--------------------------Public-Routine-------------------------------;
;
; INTEGER FAR XTrans(HDC hDC, INTEGER Xvalue)
;
; Entry: 
;
; Returns:
;		AX = transformed X coordinate
;
; Error Returns: 
;
; Registers Destroyed:
;
; Registers Preserved: CX, ES
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   XTrans,<FAR,PUBLIC>,<cx,es>

	ParmW	hDC
	ParmW	Xvalue

cBegin
	xor	ax,ax
	push	ax
	push	Xvalue
	push	ax
	push	ax			
	mov	bx,sp
	inc	ax
	inc	ax
	farptr	lpTransPts,ss,bx
	cCall	DPtoLP,<hDC, lpTransPts, ax>

; absolute value of the result 

	mov	bx,sp			; --> start fo array
	mov	ax,ss:[bx][4]
	sub	ax,ss:[bx][0]
	jge	XT_exit
	neg	ax

XT_exit:
	add	sp,8			; restore stack
cEnd

;--------------------------Public-Routine-------------------------------;
;
; INTEGER FAR YTrans(HDC hDC, INTEGER Yvalue)
;
; Entry: 
;
; Returns:
;		AX = transformed Y coordinate
;
; Error Returns: 
;
; Registers Destroyed:
;
; Registers Preserved: CX, ES
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   YTrans,<FAR,PUBLIC>,<cx,es>

	ParmW	hDC
	ParmW	Yvalue

cBegin
	xor	ax,ax
	push	Yvalue
	push	ax
	push	ax
	push	ax			
	mov	bx,sp
	inc	ax
	inc	ax
	farptr	lpTransPts,ss,bx
	cCall	DPtoLP,<hDC, lpTransPts, ax>

; absolute value of the result 

	mov	bx,sp			; --> start fo array
	mov	ax,ss:[bx][6]
	sub	ax,ss:[bx][2]
	jge	YT_exit
	neg	ax

YT_exit:
	add	sp,8			; restore stack
cEnd


;--------------------------Public-Routine-------------------------------;
;
; DWORD GetBasicExtent(HDC hDC, LPSTR lpString, INTEGER nCount,
;				WORD rundda, LPINT lpdx)
;
; Computes the width and height of the line of text pointed to by lpString
; of length nCount.  
;
; Entry: 
;
; Returns:
;
; Error Returns: 
;
; Registers Destroyed:
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   GetBasicExtent,<FAR,PUBLIC>,<si,di>

	ParmW	hDC
	ParmD	lpString
	ParmW	nCount
	ParmW	rundda
	ParmD	lpdx

	LocalW	oldBreakErr
	localD	lpPhysFont
	localW	hPhysFont
cBegin
	mov	si,hDC
	LMHtoP	si

;!!!!!!!! Font engine stuff.  This may have to change some time soon!!!!!!!!!!!

	mov	ax, [si].lpPFont.off	;assume non-engine font
	mov	dx, [si].lpPFont.sel
if 0
	test	[si].DCFlags2, deFont	;engine realized font?
	jz	load_ptr_to_font	;no.  business as usual
	les	di, [si].lpPFont	;ES:DI-->PFont to use
	mov	cl, es:[di].erFlags	;load font status flags into CL
	push	cx			;save flags for a little later
	mov	ax, es:[di].erhPFont	;AX: handle to physical font
	mov	hPhysFont, ax		;save handle for unlock later on
	cCall	GlobalLock, <ax>	;DX:AX: physical font to use
	pop	cx			;CL: status flags
	test	cl, CHAR_WIDTHS_LOADED	;have the char-widths been loaded yet?
	jnz	@f
	push	dx			;save ptr to bits
	push	ax
	mov	es, [si].lpPFont.sel	;ES:DI-->engine realized font
	cCall	InitCharWidth,<es,di,dx,ax>  ;go and fill in char width array
	pop	ax
	pop	dx			;DX:AX-->physical font to use
@@:
	mov	ax, fsType		;make it look like a regular raster fnt
load_ptr_to_font:
endif
	mov	lpPhysFont.off, ax
	mov	lpPhysFont.sel, dx	;save far ptr to physical font

;!!!!!!!! Font engine stuff.  This may have to change some time soon!!!!!!!!!!!

	mov	di,[si].pPFontTrans
	xor	ax,ax
	cmp	nCount,ax		; are there any characters?
	jnz	real_characters

	mov	dx,[di].ftHeight	; no.  just return height
	jmp	GBE_exit

real_characters:
	cmp	[si].phDrwMode.TBreakExtra,ax	; is there break calculation
	je	get_extent
;!!!! we should also check rundda at this point to match C code

	mov	cx,[si].phDrwMode.BreakErr
	mov	oldBreakErr,cx		; save old break error

;
; old device driver.  we get the extent by calling the StrBlt routine
;

get_extent:
	farLockDataSegment		; we'll be sending some LPs with ds

	mov	bx,[si].pPDeviceBlock
	mov	TargetPDevice,bx
	test	[bx].dpRaster,RC_GDI20_OUTPUT	; win20 capable?
	jnz	win20_capable		; yes.  ExtTextOut potential


	push	[si].lpPDevice.hi
	push	[si].lpPDevice.lo
	push	ax
	push	ax
	push	ax
	push	ax
	push	lpString.hi
	push	lpString.lo
	mov	cx,nCount
	neg	cx
	push	cx			; indicate extent calculation

	push	lpPhysFont.sel
	push	lpPhysFont.off

	push	ds
	lea	cx,[si].phDrwMode
	push	cx

	push	ds
	push	di			; pPFontTrans
	
	mov	bx,[si].pLDevice
	cCall	[bx].OEMStrBlt
	jmps	extent_gotten

;
; 2.0 device driver.  we use the ExtTextOut call to get the extent.
;
; note that if there is a Dx array, we are coming from TextSimulations,
; so everything is already in screen coordinates.
; 

win20_capable:
	xor	ax,ax

	push	[si].lpPDevice.sel
	push	[si].lpPDevice.off
	push	ax
	push	ax
	push	ax
	push	ax

	push	lpString.sel
	push	lpString.off
	
	mov	cx,nCount
	neg	cx
	push	cx			; indicate extent call

	push	lpPhysFont.sel
	push	lpPhysFont.off

	push	ds
	lea	cx,[si].phDrwMode
	push	cx

	push	ds
	push	di			; pPFontTrans

	push	lpdx.sel
	push	lpdx.off
	xor	ax,ax
	push	ax
	push	ax
	push	ax

	mov	bx,[si].pLDevice
	cCall	[bx].OEMExtTextOut

extent_gotten:
	farUnlockDataSegment

;!!!!!!!! Font engine stuff.  This may have to change some time soon!!!!!!!!!!!
if 0
	test	[si].DCFlags2, deFont
	jz	restore_brk_error
	push	ax			;save basic extent returned from
	push	dx			; the device driver
	cCall	GlobalUnlock, <hPhysFont>
	pop	dx
	pop	ax			;DX:AX basic text extent
restore_brk_error:
endif
;!!!!!!!! Font engine stuff.  This may have to change some time soon!!!!!!!!!!!

; restore the BreakErr

	cmp	[si].phDrwMode.TBreakExtra,0	; is there break calculation
	je	GBE_exit
;!!!! we should also check rundda at this point to match C code

	mov	cx,oldBreakErr
	mov	[si].phDrwMode.BreakErr,cx

GBE_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
;
; DWORD API IGetTextExtent(HDC hDC, LPSTR lpString, INTEGER nCount)
;
; SDK function to compute the width and height of the line of text pointed
; to by lpString of length nCount.  Uses the currently selected font to
; compute the dimensions.
;
; Entry: 
;
; Returns:
;   DWORD with high word = height and low word = width
;
; Error Returns: 
;
; Registers Destroyed:
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;  29 October 1991	-by-	Raymond Endres	[rayen]
;	Updated the mapping from Viewport to Window.
;-----------------------------------------------------------------------;

cProc	IGetTextExtent,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hDC
	ParmD	lpString
	ParmW	nCount
ifdef	DBCS_VERT	;Nov.15,1990 AkiraK
	localW	nQuoterAngle
	localW	bVerticalFlag
	localW	pRestorePtr
endif
ifdef	DBCS		;DBCS Enabling, Nov.21,1990
	localW	OldCharExtra
	localW	EmboldingFlag
	localW	LocalAccel
endif
ifdef	DBCS_WIFE
	localW	MyCopyOfdfType
endif

cBegin
	mov	si,hDC
        Valid?  si,GTE_error_exit,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,si

	xor	ax,ax
ifdef	DBCS_VERT	;Nov.16,1990 AkiraK
	mov	bVerticalFlag,ax	;assume it's not vertical simulation
endif
ifdef	DBCS
	mov	EmboldingFlag,ax	;assume it's not embolding simulation
endif
	cmp	nCount,ax		; are there any characters?
	je	GTE_error_exit

	mov	di,bx			; DI --> DC

	test	[di].DCFlags,FontDirty	; to we need to get new font?
	jz	get_that_extent		; no.

	cCall	GetPFont,<si,ax>	; get new PFont
	or	ax,ax
	jnz	get_that_extent

GTE_error_exit:
	cwd				; DX:AX = 0
	jmp	GTE_exit

;
; do the extent figuring.  if this is a simulated vector font, everything
; is different, and we call off to another special routine.  for 
; normal fonts, we end up calling the device for extent calculation
;

get_that_extent:
ifdef	DBCS		;DBCS Enabling Nov.21,1990 AkiraK
ifdef	DBCS_WIFE	; for speed up, copy dfType member in local strage
	les	bx,dword ptr [di].lpPFont
	mov	ax,es:[bx].dfType
	mov	MyCopyOfdfType,ax
endif	; DBCS_WIFE
	mov	bx,[di].pPDeviceBlock
	mov	ax,[bx].PhysGDIINFO.dpText
	not	ax			; what device can't do
ifdef	DBCS_WIFE	;'Don't masking process' Dec.27,1990 AkiraK
	test	MyCopyOfdfType,PF_EXTERNAL_FONT
	jz	@F
	mov	ax,0FFFFh
@@:
endif	; DBCS_WIFE
	mov	bx,[di].pPFontTrans
	and	ax,[bx].ftAccelerator
	mov	LocalAccel,ax
endif	; DBCS

	test	[di].DCFlags2,SimVectFont	; is it a vector font?
	jz	normal_font_extent

	xor	ax,ax
;!!!! RunDDA would be used here instead of 0
	cCall	VectTextOutput,<hDC, ax, ax, lpString, nCount, ax,ax,ax>
	jmp	GTE_exit

normal_font_extent:

;!!!!!!!! Font engine stuff.  This may have to change some time soon!!!!!!!!!!!
	test	[di].DCFlags2, deFont
	jz	get_normal_font_extent

	sub	cx, cx
	farPtr	lpNull, cx, cx
	cCall	EngineGetBasicExtent, <di, lpString, lpNull, nCount, lpNull>
ifdef	DBCS
	jmp	basic_extent_gotten
else
	jmp	short basic_extent_gotten
endif

get_normal_font_extent:
;!!!!!!!! Font engine stuff.  This may have to change some time soon!!!!!!!!!!!

ifdef	DBCS		;DBCS Enabling Nov.21,1990 AkiraK
	;when embolding simulation was executed, character width is 
	;increase by 1.
	;So, it's better to do same way TextSimulations function in textsims.c

	test	LocalAccel,TC_EA_DOUBLE
	jz	@F
	mov	ax,[di].phDrwMode.CharExtra
	mov	OldCharExtra,ax
	inc	[di].phDrwMode.CharExtra
	mov	EmboldingFlag,1
@@:
endif	; DBCS

ifdef	DBCS_VERT	;Nov.15,1990 AkiraK
	;calculate quoter angle
	; nQuoterAngle = (ftEscapement / 900) % 4
	or	ax,ax
	jz	@F
	mov	bx,[di].pPFontTrans	;get text transform ptr
	mov	ax,[bx].ftEscapement	;get font escapement rotation
	mov	bx,900
	xor	dx,dx
	div	bx
	and	ax,3
@@:
	mov	nQuoterAngle,ax

	;if it was GDI font and vertical flag, 
	;we must insert @ in physical font structure here!
	mov	bx,[di].hLFont
	LMHtoP	bx,bx
	cmp	[bx].ilFontOverhead.lfFaceName,'@'
	jnz	not_vertical_font
ifdef	JAPAN
	cmp	[bx].ilFontOverhead.lfCharSet,SHIFTJIS_CHARSET
	jnz	not_vertical_font
endif
	test	[di].DCFlags2,dfFont+deFont+SimVectFont
	jnz	not_vertical_font

	;now we must insert @ characte if it's vertical font

	les	bx,[di].lpPFont
	add	bx,word ptr es:[bx].dfFace
	test	[di].DCFlags2,dfFont
	jnz	@f
	sub	bx,size Font_Header_Type
@@:
	mov	pRestorePtr,bx

	cmp	byte ptr es:[bx],'@'
	jz	not_vertical_font

	mov	cx,0
@@:
	mov	al,es:[bx]
	inc	bx
	inc	cx
	or	al,al
	jnz	@B

@@:
	mov	al,es:[bx].-1
	mov	es:[bx],al
	dec	bx
	loop	@B

	mov	byte ptr es:[bx],'@'
	mov	bVerticalFlag,1	;it's vertical font!
not_vertical_font:

ifdef	DBCS_WIFE	;if it's WIFE font, we can assume all are rotateable.
	test	MyCopyOfdfType,PF_EXTERNAL_FONT
	jnz	always_rotateable
endif
	;we must check the driver can perform the rotation or not.
	mov	bx,[di].pPDeviceBlock	;
	test	[bx].dpText,TC_CR_ANY
	jz	rot_not_supported

always_rotateable:
	xor	ax,ax
	farptr	lpNULL,ax,ax
	cCall	GetBasicExtent,<hDC, lpString, nCount, ax, lpNULL>
	or	ax,ax
	jne	basic_extent_gotten
	cmp	dx,8000h
	jne	basic_extent_gotten

cannot_handle:
	xor 	ax,ax
	cCall	GetSimExtent,<hDC, lpString, nCount, ax, lpNULL>
	jmp	basic_extent_gotten

rot_not_supported:
	; if( ax != ANGLE_0 ) goto cannot_handle
	mov	ax,nQuoterAngle
	or	ax,ax
	jnz	cannot_handle
endif	; DBCS_VERT

	xor	ax,ax
	farptr	lpNULL,ax,ax
;!!!! RunDDA would be used here instead of 0
	cCall	GetBasicExtent,<hDC, lpString, nCount, ax, lpNULL>

basic_extent_gotten:
ifdef	DBCS_VERT	;Nov.15,1990 AkiraK
	test	nQuoterAngle,ANGLE_VERT
	jz	@F
	xchg	ax,dx
@@:
endif

ifdef	DBCS_WIFE
	mov	cx,LocalAccel
	mov	bx,[di].pPFontTrans
else
	mov	bx,[di].pPDeviceBlock
	mov	cx,[bx].PhysGDIINFO.dpText
	not	cx			; what device can't do

	mov	bx,[di].pPFontTrans
	and	cx,[bx].ftAccelerator	; CX = what we need to do
endif

; for certain simulations, the width of the extent increases
; AX = width

	test	cx,TC_EA_DOUBLE		; emboldening?
	jz	no_emboldening

	inc	ax			; emboldening overhang
ifdef	DBCS
	; nothing
else
	add	ax,nCount
endif

no_emboldening:
	test	cx,TC_IA_ABLE		; italics?
	jz	no_italics

	mov	cx,[bx].ftHeight
	dec	cx
	shr	cx,1			; overhang of italics
	add	ax,cx			; wider by italicizing

; AX = width, DX = height

no_italics:
ifdef	DBCS_VERT	;Nov.15,1990 AkiraK
	test	nQuoterAngle,ANGLE_VERT
	jz	@F
	xchg	ax,dx
@@:
endif

	cmp	[di].MapMode,MM_TEXT	; strange mapping?
	je	GTE_exit		; no.  we have our extent

; 
; if we are not in MM_TEXT, we need to convert the extent into
; logical coordinates.
;

	mov	bx,dx			;store height
	cCall	MulDiv,<ax, [di].WindowExtX, [di].ViewportExtX>
	ABS				;ABS the width

	xchg	ax,bx			;swap width and height
	cCall	MulDiv,<ax, [di].WindowExtY, [di].ViewportExtY>
	ABS				;ABS the height

	mov	dx,ax			;put height in DX
	mov	ax,bx			;put width in AX

GTE_exit:
ifdef	DBCS		;DBCS Enabling Nov.21,1990 AkiraK
	test	EmboldingFlag,0ffh
	jz	@F
	mov	bx,OldCharExtra
	mov	[di].phDrwMode.CharExtra,bx
@@:
endif

ifdef	DBCS_VERT	;Nov.16,1990 AkiraK
	cmp	bVerticalFlag,0
	jz	not_need_to_restore

	mov	es,word ptr [di].lpPFont.2
	mov	bx,pRestorePtr
@@:
	mov	cl,es:[bx].1
	mov	es:[bx],cl
	inc	bx
	or	cl,cl
	jnz	@B
not_need_to_restore:
endif	; DBCS_VERT

cEnd

sEnd	code
	end
