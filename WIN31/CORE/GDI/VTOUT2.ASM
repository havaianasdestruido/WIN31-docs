	title	Vtoutput

;----------------------------Module-Header------------------------------;
; Module Name: vtoutput.asm
;
; Vector font output routines
; 
; INTEGER NEAR PASCAL LBMoveTo(HDC hdc, INTEGER x, INTEGER y,
;				LPPOINT lpBuf, LPSHORT lpPts)
; INTEGER NEAR PASCAL LBLineTo(HDC hDc, INTEGER x, INTEGER y,
;				LPPOINT lpBuf, LPSHORT lpPts)
;
; Warning:
;	LBMoveTo and LBLineTo redefine MoveTo and LineTo in outman.asm
;	See vecttext.h and igdi.inc
;
; Created:
; Author:  Ed Mills, Ron Gery, and Ken Shirriff
;
; Copyright (c) 1985, 1986, 1987, 1988  Microsoft Corporation
;
;-----------------------------------------------------------------------;

	.xlist
	page	,132
	include cmacros.inc
	include gditype.inc
	include gdimacro.inc
	include vecttext.h
	.list
page


createSeg _VECTFONT,nres,byte,public,code

	externFP	farLPtoSP
	externFP	PolyLineGutsAlt

PATCOPYhi	equ	00F0h
PATCOPYlo	equ	0021h

sBegin	nres
assumes	cs,nres
assumes ds,data
page

;**************************Public*Routine*******************************\
;
; INTEGER NEAR PASCAL LBMoveTo(HDC hdc, INTEGER x, INTEGER y,
;			LPPOINT lpBuf, LPSHORT lpPts)
;
; This procedure flushes the point buffer and saves the point (x,y) in the
; buffer.
;
; Linkage:	must be in _VECTTEXT segment for near call from vtutils.c
;
; Arguments:	hDC		- device context
;		x,y		- point to move pen to
;		lpBuf		- pointer to buffer for points
;		lpPts		- number of points in buffer
;
; Returns:
;
; Error Returns:
;
; Side Effects: adds point to buffer.  Flushes buffer if nonempty
;
; Registers preserved:
;
; Registers destroyed:
;
; Calls: LBFLUSHBUF
;
; History:
;  August, 1988 Translated to assembler by Ken Shirriff [t-kens]
;  Created 1985 by Ed Mills
;***********************************************************************/
cProc	LBMoveTo,<NEAR,PUBLIC>,<si,di>

	parmW	hDC
	parmW	x
	parmW	y
	parmD	lpBuf
	parmD	lpPts

cBegin

	les	si,lpPts		;ES:SI => lpPts
	mov	di,es:[si]		;DI = *lpPts

; The following code is the same as the LBFLUSHBUF macro in vecttext.h
; #define LBFLUSHBUF(HNDC, BUFFER, COUNT)\
;    ; if ((COUNT) >= 2) {\
;	farLPtoSP((HNDC), (BUFFER), (COUNT));\
;	PolyLineGutsAlt((HNDC), (BUFFER), (COUNT));\
;	}\
;    (COUNT) = 0;

	mov	word ptr es:[si],0	;*lpPts = 0
	cmp	di,2			;if old *lpPts <2 skip
	jb	NoFlush
	cCall	farLPtoSP,<hDC,lpBuf,di>
	cCall	PolyLineGutsAlt,<hDC,lpBuf,di>
NoFlush:
	xor	di,di			;DI = 0

	shl	di,1
	shl	di,1
	les	bx,lpBuf		;ES:BX[DI] = lpBuf[*lpPts]
	lea	di,[bx][di].xcoord	;ES:DI => lpBuf[*lpPts].xcoord
	mov	ax,x			;store x,y
	stosw
	mov	ax,y
	stosw
	mov	es,SEG_lpPts		;ES:SI => lpPts
	inc	word ptr es:[si]	;*lpPts++

cEnd

;**************************Public*Routine*******************************\
;
; INTEGER NEAR PASCAL LBLineTo(HDC hDc, INTEGER x, INTEGER y,
;				LPPOINT lpBuf, LPSHORT lpPts)
;
; This procedure adds the point (x,y) to the line buffer.
; buffer.
;
; Linkage:	must be in _VECTTEXT segment for near call from vtutils.c
;
; Arguments:	hDC		- device context
;		x,y		- point to move pen to
;		lpBuf		- pointer to buffer for points
;		lpPts		- number of points in buffer
;
; Returns:
;
; Error Returns:
;
; Side Effects: adds point to buffer.  Flushes buffer if nonempty
;
; Registers preserved:
;
; Registers destroyed:
;
; Calls: LBMoveTo
;
; History:
;  August, 1988 Translated to assembler by Ken Shirriff [t-kens]
;  Created 1985 by Ed Mills
;***********************************************************************/
cProc	LBLineTo,<NEAR,PUBLIC>,<si,di>

	parmW	hDC
	parmW	x
	parmW	y
	parmD	lpBuf
	parmD	lpPts

cBegin

	les	si,lpPts		;ES:SI => lpPts
	mov	di,es:[si]		;DI = *lpPts
	shl	di,1
	shl	di,1
	les	bx,lpBuf		;ES:BX => lpBuf
	lea	di,[bx][di].xcoord	;ES:DI => lpBuf[*lpPts].xcoord
	mov	ax,x
	mov	bx,y
	cmp	ax,es:[di-4]		;exit if (x,y) == last (x,y)
	jne	StorePoint
.errnz ycoord-xcoord-2
	cmp	bx,es:[di-4+2]
	je	LineExit
StorePoint:
	stosw
	xchg	ax,bx			;(one byte mov ax,bx)
	stosw
	mov	es,SEG_lpPts		;ES:SI => lpPts
	inc	word ptr es:[si]	;*lpPts++
	cmp	word ptr es:[si],LNBUFSZ
	jb	LineExit
	cCall	LBMoveTo,<hDC,x,y,lpBuf,lpPts>
LineExit:

cEnd





if 0
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
taken OUT 8/9/89

---------------------------------------------------------------------------

	include gdixform.inc
	include gdidc.inc
	include gdirgn.inc

	externFP	IBitBlt
	externFP	ICombineRgn
	externFP	ICreateRectRgn
	externFP	ICreateSolidBrush
	externFP	IDeleteObject
	externFP	IGetBkColor
	externFP	IGetNearestColor
	externFP	IIntersectClipRect
	externFP	IOffsetRgn
	externFP	ISelectClipRgn
	externFP	ISelectObject
	externFP	VectTextOutput

;**************************Public*Routine*******************************\
;
; BOOL FAR PASCAL VectExtTextOut(LOCALHANDLE hDC, INTEGER xPos, INTEGER yPos,
;				WORD options, LPRECT lpRect, 
;				LPSTR lpString, INTEGER Count, LPSHORT lpdx)
;
; This routine handles simulation of the ExtTextOut unique features for use
; with old vector font code.
;
; Linkage:
;
; Arguments:	hDC		- device context
;		xPos,yPos	- position for text
;		options		- option flags
;		lpRect		- clip/background rectangle
;		lpString	- the text
;		count		- length of the text string
;		lpdx		- delta vector or NULL
;
; Returns:
;
; Error Returns:
;
; Side Effects:
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx, es
;
; Calls:
;
; History:
;  Modifications:
;  Handling of the width vector is now done by VectTextOutput, this solves
;  the problem of the bounding box not coming up properly in case of opaque
;  texts.
;  -by- Amit Chatterjee     Sat-18-Mar 1989       15:48:00
;
;  August, 1988	Translated to assembler by Ken Shirriff [t-kens]
;  Thu June 19, 1987 by Ron Gery [rong]
;	wrote it.
;***********************************************************************/
cProc	VectExtTextOut,<FAR,PUBLIC>,<si,di>

	parmW	hDC
	parmW	xPos
	parmW	yPos
	parmW	options
	parmD	lpRect
	parmD	lpString
	parmW	count
	parmD	lpdx

	localW	hRgn


~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
taken OUT 8/9/89
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

cBegin

	mov	di,hDC			;DI = hDC
	test	options,ETO_OPAQUE
	jz	NoOpaque
	mov	ax,SEG_lpRect
	or	ax,OFF_lpRect
	je	NoOpaque		;test if lpRect==NULL

	cCall	IGetBkColor,<di>
	cCall	IGetNearestColor,<di,dx,ax>
	cCall	ICreateSolidBrush,<dx,ax>
	cCall	SelectObject,<di,ax>	;handle to brush of proper color
;note:  the following pushes are a bit slimy, but they save instructions
;they are pushing the two arguments for the next SelectObject call
	push	di			;push hDC, since we will need it
	push	ax			;push handle now before it's clobbered
	les	si,lpRect		;ES:SI => lpRect
	mov	ax,es:[si].left
	mov	bx,es:[si].right
	sub	bx,ax			;BX = lpRect.right - lpRect.left
	mov	cx,es:[si].bottom
	mov	dx,es:[si].top
	sub	cx,dx			;CX = lpRect.bottom - lpRect.top
;push some args for BitBlt, since we don't have enough regs for cCall
	push	di			;push hDC
	push	ax			;push lpRect.left
	push	dx			;push lpRect.top
	mov	dx,PATCOPYhi
	mov	ax,PATCOPYlo
	xor	si,si
	cCall	IBitBlt,<bx,cx,di,si,si,dx,ax>
	cCall	ISelectObject		;<hDC,handle> already pushed
	cCall	IDeleteObject,<ax>

NoOpaque:
	xor	ax,ax			;AX = 0
	mov	hRgn,ax			;hRgn = NULL
	cmp	count,ax
	jnz	Cont
	mov	ax,1
	jmp	Exit			;return TRUE if no text
Cont:
	mov	si,OFF_lpRect
	or	si,SEG_lpRect
	jz	NoClip			;test if lpRect == NULL
	test	options,ETO_CLIPPED
	jz	NoClip

	push	di
	LMHtoP	di			;DI = pDC
	cmp	[di].hClipRgn,ax
	je	NoOldClipRgn		;skip if pDC->hClipRgn == 0
	mov	bx,1			;BX = 1
	cCall	ICreateRectRgn,<ax,ax,bx,bx>
	mov	hRgn,ax
	mov	bx,RGN_COPY
	cCall	ICombineRgn,<ax,[di].hClipRgn,ax,bx>
	mov	ax,[di].DCOrgX
	neg	ax			;AX = -(pDC->DCOrgX)
	mov	bx,[di].DCOrgY
	neg	bx			;BX = -(pDC->DCOrgY)
	cCall	IOffsetRgn,<hRgn,ax,bx>

NoOldClipRgn:
	pop	di			;DI = hDC
	les	si,lpRect		;ES:SI => lpRect
	Arg	<di,es:[si].left,es:[si].top,es:[si].right,es:[si].bottom>
	cCall	IIntersectClipRect

NoClip:
	mov	si,xPos			;SI = xPos
	mov	ax,1
	cCall	VectTextOutput,<di,si,yPos,lpString,count,lpdx,ax>

ResetClip:
	push	ax			;remember return status
	mov	bx,lpRect.lo
	or	bx,lpRect.hi
	je	ExitStatus		;exit if lpRect==NULL
	test	options,ETO_CLIPPED
	jz	ExitStatus		;exit if not ETO_CLIPPED
	mov	si,hRgn
	cCall	SelectClipRgn,<hDC,si>
	or	si,si
	je	ExitStatus
	cCall	DeleteObject,<si>

ExitStatus:
	pop	ax			;get return status

Exit:

cEnd
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
endif				; (if 0)

sEnd

end
