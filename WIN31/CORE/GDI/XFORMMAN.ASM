	Title	Transform Manager
	%out	Xformman
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: xformman.asm
;
; Brief Description:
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
	include gdixform.inc
	include gdiobj.inc
	include gdimacro.inc
	include gditype.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdipen.inc
	include gdimeta.inc

	include	gdipal.inc
	.list


	ExternFP MulDiv
	ExternFP CheckMetaFile
	ExternFP SetViewportOrg1
	ExternFP SetWindowOrg1
	ExternNP ComputeRaoRgn
	ExternNP RGOffset
	ExternNP MakeIso

	ExternNP PalIndexToPhysical

	ExternFP GlobalLock
	ExternFP GlobalUnlock

	extrn	SetTranslate:near
	extrn	InvalidateClip:near	;Invalidate clip regions


setlbl	TEXT				;pass the segment name to the label

sBegin	code
assumes cs,code
assumes ds,data
page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetDCOrg(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; The new DC Origin will be set.  The variables affected by this
; are changed as appropriate for the current DC level only.
; The ClipDirty flag is set on all lower levels so that when a
; restore is performed, SetDCOrg will be called to make the
; restored level consistent with the new DC org.  This is done
; only if the restored DC org is different from the current.
; See RestoreDCState() for more info on what we do during a restore.
; Entry: DC locked.
;
; Return: AX = old DC origin X.
;	  DX = old DC origin Y.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 12:08:42	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SetDCOrg,<FAR,PUBLIC,EXPORTED>,<di>
	parmw	hDC
	parmw	x
	parmw	y

cBegin
	GdiRequestSem
	ValidDebug?	hDC,OBJ_DC
	mov	di,hDC
	or	di,di
	jz	SetDCOrg40
	VNotify? di,bx
	LMHtoP	di			;di --> DC

	mov	bx,x			;Get new X
	mov	ax,bx
	xchg	bx,DCOrgX[di]		;Set new/get old
	push	bx			; save x on stack
	sub	ax,bx			;Compute the difference
	mov	cx,ax			; put dx into cx

	mov	bx,y			;Get new Y
	mov	dx,bx
	xchg	bx,DCOrgY[di]		;Set new/get old
	push	bx
	sub	dx,bx			;Compute the difference

	push	dx			; save dy
	push	cx			; save dx

	mov	ax,x			;Set new viewport origin
	add	ax,UserVptOrgX[di]
	mov	ViewportOrgX[di],ax
	mov	ax,y
	add	ax,UserVptOrgY[di]
	mov	ViewportOrgY[di],ax

	call	SetTranslate		;Set\Reset the unitary transform flag

	pop	ax			; pop dx
	pop	dx			; pop dy

	mov	cx,ax			;If the difference is 0, then skip
	or	cx,dx			;  offsetting the region
	jz	SetDCOrg35

	mov	cx,hClipRgn[di]
	jcxz	SetDCOrg35		;Better check if this is null

	cCall	RGOffset,<cx,ax,dx>

	cCall	ComputeRaoRgn,<hDC>    ;recalulate physical clipping region

	xchg	si,di			; put pdc into SI for InvalidateClip
	call	InvalidateClip		; with pdc in si, invalidate lower level
	xchg	si,di			; clip regions.

lbl SetDCOrg35
	pop	dx			; pop off old y for return
	pop	ax			; pop off old x
lbl SetDCOrg40
	GdiClearSem
cEnd
page

;--------------------------Public-Routine-------------------------------;
; SetUnitary
;
; The ISUnitaryFlag is set in the Display Context if the Window and
; Viewport X and Y extents respectively are equal.
;
; Entry:
;	DI => Display Context.
;
; Returns:
;	None.
;
; Error Returns:
;
; Registers Destroyed:
;	BX, flags.
;
; Registers Preserved:
;
; Calls:
;
; History:
;  Tue 13-Jan-1987 11:54:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

		public	SetUnitary
SetUnitary	proc	far

	and	byte ptr XformFlags[di],NOT XformIs1
	mov	bx,ViewportExtX[di]
	xor	bx,WindowExtX[di]
	jnz	SetUnitary1
	mov	bx,ViewportExtY[di]
	xor	bx,WindowExtY[di]
	jnz	SetUnitary1
	or	byte ptr XformFlags[di],XformIs1

lbl SetUnitary1
	retf

SetUnitary	endp
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetMapMode(HDC,short)
; HDC	hDC;
; short value;
;
; The new mapping mode is selected. Returns old map mode if OK, else
; returns a zero.
;
; Entry: DC is locked.
;
; Return: AX = 0 if error.
;	  AX = old map mode if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

WVSize	equ	dpMHiWin-dpMLoWin	;Size of one window/viewport pair


cProc	ISetMapMode,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	value

cBegin

	GDIRequestSem
	mov	di,hDC			;--> DC
	Valid?	di,SetMapMode40,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? di,METASETMAPMODE,SetMapMode40
	VNotify? di,bx

	mov	di,bx
	xor	ax,ax			;Assume error
	mov	cx,value		;Get new mapping mode
	jcxz	SetMapMode40		;  0 isn't allowed
	cmp	cx,MM_count
	ja	SetMapMode40		;  Too big, error

	mov	bx,cx			;Save a copy
	xchg	MapMode[di],cx		;Set the new map mode, get old
	cmp	cx,bx			;If the mapmode is changing, remap
	jz	SetMapMode5		; the font and pen.
	or	DCFlags[di],PenDirty	;Show pen is dirty
	or	DCFlags[di],FontDirty	;Show the font as dirty

lbl SetMapMode5
	push	cx			;Save old for returning to caller
	cmp	bx,MM_Isotropic 	;What's happening?
	jg	SetMapMode30		;Going to anisotropic, do nothing
	jl	SetMapMode10		;Going to something else
	mov	bx,MM_medMetric 	;Make isotropic same as medMetric

lbl SetMapMode10
	lea	si,TextMapMode		;Assume map mode is MM_text
	dec	bx
	jz	SetMapMode50		;It is MM_text
	mov	si,pPDeviceBlock[di]	;-->initial Vpt-Win pair for new mode

	add	si,PhysGDIInfo.dpMLoWin-WVSize
	shl	bx,1			;#bytes associated with Win/Vpt pair
	shl	bx,1
	shl	bx,1
	errnz	WVSize-8
	add	si,bx			;si --> desired pair if not MM_text

lbl SetMapMode20
	lodsw				;Set window extent X
	mov	WindowExtX[di],ax
	lodsw				;Set window extent Y
	mov	WindowExtY[di],ax
	lodsw				;Set viewport extent X
	mov	ViewportExtX[di],ax
	lodsw				;Set viewport extent Y
	mov	ViewportExtY[di],ax

lbl SetMapMode30
	pop	ax			;Return the old mode here

	call	SetUnitary

lbl SetMapMode40
	GDIClearSem

cEnd

lbl SetMapMode50
	inc	bx			;if we're changing back into text
	mov	WindowExtX[di],bx	;mode than reset all the extents
	mov	WindowExtY[di],bx	;back to 1 to make sure the SetUnitary
	mov	ViewportExtX[di],bx	;is reset.
	mov	ViewportExtY[di],bx
	jmp	short	SetMapMode30



page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL OffsetWindowOrg(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; The window origin is offset by the given amount.  The old window
; origin is returned; AX = old X, DX = old Y.
;
; Return: AX = old window origin X.
;	  DX = old window origin Y.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IOffsetWindowOrg,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	x
;	parmw	y

cBegin	<nogen>

	mov	cx,METAOFFSETWINDOWORG	; set metafile magic number.
	mov	dx,WindowOrgX		; set offset of origin to offset.
	jmp	short OffsetOrg 	; go do the offset .

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL OffsetViewportOrg(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; The viewport origin is offset by the given amount.  Returns the old
; viewport origin; AX = old X, DX = old Y.
;
; Return: AX = old viewport origin X.
;	  DX = old viewport origin Y.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IOffsetViewportOrg,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	x
;	parmw	y

cBegin	<nogen>

	mov	cx,METAOFFSETVIEWPORTORG    ; set metafile magic number.
	mov	dx,UserVptOrgX		    ; set offset of origin to offset.
;	jmp	OffsetOrg
	errn$	OffsetOrg		    ; go do the offset.

cEnd	<nogen>

page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL OffsetOrg(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; The viewport origin is offset by the given amount. On entry CX =
; Metafile magic number and DX = offset of origin to offset.  Returns
; old viewport origin; AX = old X, DX = old Y.
;
; Entry: CX = metafile magic number.
;	 DX = offset of origin to offset.
;
; Return: AX = old viewport origin X.
;	  DX = old viewport origin Y.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	OffsetOrg,<FAR,PUBLIC,LOADDS>,<di>

	parmw	hDC
	parmw	x
	parmw	y

cBegin
	push	dx			;save index of origin to get/set
	GDIRequestSem
	mov	di,hDC			;--> DC
	Valid?	di,exitOffsetOrg,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? di,cx,exitOffsetOrg
	VNotify? di,bx

	mov	di,bx
	pop	bx			;restore saved value of origin to get/set
	mov	ax,xcoord[bx][di]	;Get origin's X
	add	x,ax			;Bias passed parameters
	mov	ax,ycoord[bx][di]	;Get origin's Y
	add	y,ax


;	Since our procedure definition is identical to that of
;	SetViewportOrg, and SetWindowsOrg, (sans the register variables
;	which don't effect the epilogue or parameters ), instead of doing
;	the call, we can just jump to the routine past it's prologue code
;	instead of making the call.
;
;	NOTE:	If SetxxxxxxOrg has locals, then the register paramters
;		of this routine would cause problems and a register
;		parameter would have to be added to SetxxxxxxOrg
;
;	cCall	SetxxxxxxOrg,<hDC,ax,dx>
;
;	Also note that the metafile check in the routines needs to be
;	skipped just incase this happens to be a metafile.  The record-
;	ing of the call would cause hard numbers to be recorded, which
;	is not desirable.
;
;       CAUTION: Do not add locals to this routine without adding corresponding
;	         locals to the routine you are jumping off to. Don't rely on
;                the "mov sp,bp" instruction to be present in the epilogue
;		 of the routine you are jumping to (it may not be present if
;		 that routine does not have any locals).

	cmp	bx,UserVptOrgX		;Offsetting viewport origin?
	jne	OffsetOrg10		;  Yes
	jmp	SetViewportOrg1 	;  Yes
lbl OffsetOrg10
	jmp	SetWindowOrg1		;  No, offsetting window origin

exitOffsetOrg:

; undo the push that was done at the top. DX at this time may be a part of
; the return value. DI will be popep in the epilogue. Just pop the saved 
; value of dx into DI.
;
; -amitc- 10/29/91.

	pop	di			;restore the value that was saved.
cEnd
page
;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetNearestColor(HDC,DWORD)
; HDC	hDC;
; DWORD rgbColor;
;
; Returns the closest log color the device can recognize in DX:AX.
;
; Return: DX:AX = nearest logical color.
;	  DX:AX = 0x8000:0000 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 15-Jan-1987 16:56:07	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetNearestColor,<FAR,PUBLIC,LOADDS>,<si>

	parmw	hDC
	parmd	rgbColor

	locald	phyColor
	LocalW	hPhysPal

cBegin
       ;GDIRequestSem
	Valid?	hDC,exitGetNearestColor,OBJ_DC,OBJ_METADC

	xor	ax,ax
	mov	dx,8000h
	mov	si,bx			;SI => the Display Context.

	cmp	byte ptr SEG_rgbColor[1],al	; palette index?
	je	normal_rgb_color	; no.  everything old-fashioned

	mov	ax,peCurIndex		; want the current physical color
	cCall	PalIndexToPhysical,<hDC, rgbColor, ax>

	mov	OFF_rgbColor,ax		; color to use for colorinf
	mov	SEG_rgbColor,dx

	cmp	dh,0FFh			; is device a pal device?
	jne	normal_rgb_color	;   no. get real color from device

; palette device.  we need to extract the RGB being used from the
; device's palette

	mov	bx,[si].pLDevice
	mov	ax,[bx].hPhysPalette	; get physical palette handle

	mov	hPhysPal,ax
	cCall	GlobalLock,<ax>
	mov	es,dx

	mov	ax,OFF_rgbColor		; index into phys palette
	shl	ax,1
	shl	ax,1
	.errnz	((SIZE PaletteColor)-4)

	mov	bx,ax
	add	bx,ldpColors		; ES:BX --> physical color we want

	push	word ptr es:[bx].pcRed
	push	word ptr es:[bx].pcBlue

	cCall	GlobalUnlock,<hPhysPal>

	pop	dx			; blue 
	xor	dh,dh			; zero out the flags
	pop	ax			; red & green
	jmps	exitGetNearestColor

normal_rgb_color:
	lea	cx,phyColor

	regptr	lpColor,ss,cx		; lpColor => phyColor.

	mov	bx,pLDevice[si]

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice
					; go get the nearest color.
	cCall	OEMColorInf[bx],<lpPhysDevice,rgbColor,lpColor>,no

exitGetNearestColor:
       ;GDIClearSem
cEnd
page
sEnd code
page

sBegin	data

;	TextModeMap is the values used for the window and
;	viewport extents when the map mode is set to MM-text

TextMapMode	label	word

	dw	1
	dw	1
	dw	1
	dw	1


sEnd	data

createSeg _DCSTUFF,DCSTUFF,byte,public,CODE
sBegin	    DCSTUFF
assumes     cs,DCSTUFF
assumes     ds,DATA

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetWindowExt(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; The new window extent will be set if not 0.  Since the
; window extent affects fonts and pens, they will be
; invalidated (unless the pen is a nominal-width pen)
; Entry: DC locked.
;
; Return: AX = 0 if invalid X extent, else AX = old window extent X.
;	  DX = 0 if invalid Y extent, else DX = old window extent Y.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 12:08:42	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetWindowExt,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	x
;	parmw	y

cBegin	<nogen>

	mov	cx,METASETWINDOWEXT	;Set metafile magic number
	mov	bx,WindowExtX		;--> which is changing
	jmp	short SetWinViewExt	;Real code is here

cEnd	<nogen>
page


;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetViewportExt(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; The new viewport extent will be set if not 0.  Since the
; viewport extent affects fonts and pens, they will be
; invalidated (unless the pen is a nominal-width pen)
; Entry: DC locked.
;
; Return: AX = 0 if invalid X extent, else AX = old viewport X extent.
;	  DX = 0 if invalis Y extent, else DX = old viewport Y extent.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 12:08:42	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetViewportExt,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	x
;	parmw	y

cBegin	<nogen>

	mov	cx,METASETVIEWPORTEXT	;Set metafile magic number
	mov	bx,ViewportExtX 	;--> which is changing
;	jmp	short SetWinViewExt	;Real code is here
	errn$	SetWinViewExt

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetWinViewExt(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; The new extent will be set if not 0.	Since the
; extent affects fonts and pens, they will be
; invalidated (unless the pen is a nominal-width pen)
; Entry: DC locked.
;	 BX = index to changing extent.
;	 CX = metafile magic number.
;
; Return: AX = 0 if invalid X extent, else AX = old extent X.
;	  DX = 0 if invalid Y extent, else DX = old extent Y.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987	-by-	Hock Lee	[hockl]
; Changed MakeIso stack parameter to register parameter.
;  Thu 22-Jan-1987 12:23:53	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SetWinViewExt,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	x
	parmw	y
	LocalW	ExtIndex		;BX
;	LocalW	MetaNumber		;CX

cBegin
	mov	ExtIndex,bx

	GDIRequestSem
	mov	di,hDC
	Valid?	di,SetWinViewExt_error,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? di,cx,SetWinViewExt40 ;handle any metafile stuff

	VNotify? di,bx
	mov	di,bx			;--> DC

	xor	ax,ax			;Assume invalid extents
	mov	cx,x			;Don't allow 0 extents
	jcxz	SetWinViewExt_error 	;  Invalid
	mov	si,y
	or	si,si
	jz	SetWinViewExt_error 	;  Invalid

	mov	bx,ExtIndex		;--> which is changing
	mov	ax,xcoord[bx][di]	;Fetch old value
	mov	dx,ycoord[bx][di]
	cmp	MapMode[di],MM_FixedScale
	jle	SetWinViewExt40 	;Fixed scale, just return old

	mov	xcoord[bx][di],cx	;Set new values
	mov	ycoord[bx][di],si


;	Blow away physical fonts and pens since the scale factor changed.
;	If the pen's logical width is 0, then it is nominal width and
;	can remain.

lbl SetWinViewExt10
	mov	bx,hLPen[di]		;Get widths from pen
	LMHtoP	bx
	mov	cx,ilPenOverhead.lopnWidth.xcoord[bx]
	jcxz	SetWinViewExt20 	;Nominal width pen
	mov	cl,PenDirty		;Show pen is dirty

lbl SetWinViewExt20
	or	cl,FontDirty		;Show the font as dirty
	or	DCFlags[di],cl		;Show whatever as being dirty

	cmp	MapMode[di],MM_Isotropic;Isotropic mode requires
	jne	SetWinViewExt30 	;  maintaining constant x/y ratio
	mov	si,hDC			;si as parameter
	SAVE	<ax,dx> 		;Save return value over the call
	cCall	MakeIso			;si destroyed after call

lbl SetWinViewExt30
	call	far ptr SetUnitary	;Set the unitary flag

lbl SetWinViewExt40
	GDIClearSem

cEnd

SetWinViewExt_error:
        cwd
        jmp     SetWinViewExt40

page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL ScaleViewportExt(HDC,short,short,short,short)
; HDC	hDC;
; short xnum;
; short xdenom;
; short ynum;
; short ydenom;
;
; Scale the viewport extents by the given value.  Returns the
; old viewport extents in AX and DX.
; Entry: DC locked.
;
; Return: AX = old X extent.
;	  DX = old Y extent.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 12:23:53	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IScaleViewportExt,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	xnum
;	parmw	xdenom
;	parmw	ynum
;	parmw	ydenom

cBegin	<nogen>

	mov	bx,ViewportExtX
	mov	cx,METASCALEVIEWPORTEXT
	mov	dx,DCSTUFFOFFSET ISetViewportExt
	jmp	short ScaleExt

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL ScaleWindowExt(HDC,short,short,short,short)
; HDC	hDC;
; short xnum;
; short xdenom;
; short ynum;
; short ydenom;
;
; Scale the window extent byt the given values, returning the old
; extents in AX and DX.
; Entry: DC locked.
;
; Return: AX = old X extent.
;	  DX = old Y extent.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 12:23:53	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IScaleWindowExt,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	xnum
;	parmw	xdenom
;	parmw	ynum
;	parmw	ydenom

cBegin	<nogen>

	mov	bx,WindowExtX
	mov	cx,METASCALEWINDOWEXT
	mov	dx,DCSTUFFOFFSET ISetWindowExt
;	jmp	ScaleExt
	errn$	ScaleExt

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL ScaleExt(HDC,short,short,short,short)
; HDC	hDC;
; short xnum;
; short xdenom;
; short ynum;
; short ydenom;
;
; Scale window or viewport extents by the given values.
; The type of the DC will be kludged so that the call to set
; the extent won't be recorded.  Once the call has been completed,
; the type will be restored.
; Entry: DC locked.
;	 BX = index of extent to scale.
;	 CX = metafile magic number.
;	 DX = offset to routine to set new extents.
;
; Return: AX = old X extent.
;	  DX = old Y extent.
;
; Warnings: This routine does it's own calling convention to the
; given SetxxxxExt routine and is compatible only with the PLM
; calling convention.
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 12:23:53	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ScaleExt,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	xnum
	parmw	xdenom
	parmw	ynum
	parmw	ydenom

	LocalW	ExtIndex		;BX
;	LocalW	MetaNumber		;CX
	LocalW	CallOffset		;DX

cBegin
	mov	ExtIndex,bx
	mov	CallOffset,dx

	GDIRequestSem
	mov	si,hDC			;--> the DC
	Valid?	si,exitScaleExt,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? si,cx,exitScaleExt

	VNotify? si,bx

	push	si			;Set first parameter for SetxxxExt call
	mov	si,bx			;--> the DC
	mov	bx,ExtIndex		;Set index of extent desired
	mov	ax,xcoord[bx][si]	;Get X coordinate
	cCall	MulDiv,<ax,xnum,xdenom>
	mov	di,ax
	mov	bx,ExtIndex		;Set index of extent desired
	mov	ax,ycoord[bx][si]	;Get Y coordinate
	cCall	MulDiv,<ax,ynum,ydenom>

;	cCall	SetWindowExt,<hDC,di,ax>;Do the calling convention ourselves
;	push	hDC			;  (remember hDC was pushed earlier)
	push	di			;push the new x extent
	push	ax			;push the new y extent

	mov	di,OBJ_DC
	xchg	di,ilObjType[si]	;Save DC type, show normal DC

	push	cs			;Routine is FAR
	call	CallOffset		;Invoke the routine
	mov	ilObjType[si],di	;Restore DC type

lbl exitScaleExt
	GDIClearSem

cEnd

sEnd	DCSTUFF
end
