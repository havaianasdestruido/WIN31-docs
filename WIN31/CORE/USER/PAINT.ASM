;****************************************************************************
;*									    *
;*  PAINT.ASM - 							    *
;*									    *
;*	Windows Painting Routines					    *
;*									    *
;****************************************************************************

include user.inc

assumes CS,_TEXT
assumes DS,DATA

sBegin TEXT

ExternNP    <SetWakeBit2>
ExternFP    <IRedrawWindow>
ExternFP    <InternalBeginPaint>
ExternFP    <GetExpWinVer>

;=======================================================================
;
; HDC FAR PASCAL BeginPaint(HWND hwnd, PAINTSTRUCT FAR* lpps)
; {
;     InternalBeginPaint(hwnd, lpps, FALSE);
; }
LabelFP <PUBLIC, IBeginPaint>
	pop	bx
	pop	dx

	xor	ax,ax	    ; push fWindowDC = FALSE
	push	ax

	push	dx
	push	bx
	jmp	InternalBeginPaint

;=======================================================================
;
; void FAR PASCAL InvalidateRgn(HWND hwnd, HRGN hrgnInvalid, BOOL fErase)
; {
;     RedrawWindow(hwnd, NULL, hrgnInvalid, (fErase
;	      ? (RDW_INVALIDATE | RDW_ERASE)
;	      : (RDW_INVALIDATE)));
; }
;
LabelFP <PUBLIC, IInvalidateRgn>
	pop	bx		; pop return address
	pop	es

	pop	cx		; pop cx = fErase
	pop	ax		; pop ax = hrgnInvalid

	xor	dx,dx		; push lprcInvalid = NULL
	push	dx
	push	dx

	push	ax		; push hrgnInvalid

        mov     ax,RDW_INVALIDATE
	jcxz	ivrg100
        mov     ax,(RDW_INVALIDATE or RDW_ERASE)
	jmps	ivrg100 	; push flags and call RedrawWindow

;=======================================================================
;
; void FAR PASCAL ValidateRgn(HWND hwnd, HRGN hrgnValid)
; {
;     RedrawWindow(hwnd, NULL, hrgnValid, RDW_VALIDATE);
; }
;
LabelFP <PUBLIC, IValidateRgn>
	pop	bx
	pop	es

	pop	cx		; pop hrgnValid

	xor	ax,ax		; push lprcValid = NULL
	push	ax
	push	ax

	push	cx		; push hrgnValid

        mov     ax,RDW_VALIDATE
ivrg100:
	push	ax		; push flags

	push	es		; replace return address
	push	bx
	jmp	IRedrawWindow	; Must call RedrawWindow to set up DS

;=======================================================================
;
; void FAR PASCAL ValidateRect(HWND hwnd, LPRECT lprcValid)
; {
;     if (hwnd == NULL)
;	  RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE | RDW_ERASENOW);
;     else
;	  RedrawWindow(hwnd, lprcValid, NULL, RDW_VALIDATE);
; }
;
LabelFP <PUBLIC, IValidateRect>
	pop	bx
	pop	dx

	xor	ax,ax		; push hrgnValid = NULL
	push	ax

	mov	ax,RDW_VALIDATE ; push flags = RDW_VALIDATE
	jmps	ivrc100

;=======================================================================
;
; void FAR PASCAL InvalidateRect(HWND hwnd, LPRECT lprcInvalid, BOOL fErase)
; {
;     if (hwnd == NULL)
;	  RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE | RDW_ERASENOW);
;     else
;	  RedrawWindow(hwnd, lprcInvalid, NULL, (fErase
;		  ? (RDW_INVALIDATE | RDW_ERASE)
;		  : (RDW_INVALIDATE)));
; }
;
LabelFP <PUBLIC, IInvalidateRect>
	pop	bx		; pop return address
	pop	dx

	pop	cx		; pop cx = fErase

	xor	ax,ax		; push hrgnUpdate == NULL
	push	ax

	mov	ax,RDW_INVALIDATE
	jcxz	ivrc100
	mov	ax,(RDW_INVALIDATE or RDW_ERASE)
ivrc100:
	push	ax		; push flags

	push	dx		; replace return address
	push	bx

;
; BACKWARD COMPATIBILITY HACK
;
; In Windows 3.0 and less, ValidateRect/InvalidateRect() call with hwnd == NULL
; always INVALIDATED and ERASED all windows, and synchronously sent
; WM_ERASEBKGND and WM_NCPAINT messages before returning:
;
; if (hwnd == NULL)
;     RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE |
;	      RDW_ALLCHILDREN | RDW_ERASENOW);
; else
;     ...
;
; This is done by modifying the parameters in place.
;
	xor	ax,ax		    ;
	mov	bx,sp		    ; point at parameters
	cmp	ss:[bx].4+2+2+4,ax  ; hwnd == NULL?
	jnz	ivrc200 	    ; nope, continue.

	mov	ss:[bx].4+2+2+0,ax  ; lprc == NULL
	mov	ss:[bx].4+2+2+2,ax
	mov	ax,(RDW_INVALIDATE or RDW_ERASE or RDW_ERASENOW or RDW_ALLCHILDREN)
	mov	ss:[bx].4,ax	    ; flags = the above
ivrc200:
	jmp	IRedrawWindow

;*--------------------------------------------------------------------------*
;*									    *
;*  IncPaintCount(HWND hwnd)
;*									    *
;*--------------------------------------------------------------------------*

; EFFECTS:    If cPaintsReady changes from 0 to 1, the QS_PAINT bit is set
;	      for associated queue and we wake up task so repaint will occur.
;
; IMPLEMENTATION:
;    Get the queue handle from the window handle, bump the paint count, and
;    if paint count is one, Set the wakebit.

LabelFP     <PUBLIC, IncPaintCount>
;ParmW hwnd
	mov	bx,sp
	mov	bx,ss:[bx+4]	    ; BX = hwnd parameter

	UserDStoES
	mov	es,es:[bx].wndHq    ; ES = hwnd->hq

	EnterCrit

	; if (qCPaintsReady++ == 0)
	;     SetWakeBit2(QS_PAINT);

	mov	ax,es:[qCPaintsReady]
	inc	es:[qCPaintsReady]
	or	ax,ax
	jnz	ipc100
	mov	ax,QS_PAINT
	call	SetWakeBit2
ipc100:
	LeaveCrit

	retf	2


;*--------------------------------------------------------------------------*
;*									    *
;*  DecPaintCount(HWND hwnd)
;*									    *
;*--------------------------------------------------------------------------*

; EFFECTS:    if cPaintsReady changes from 1 to 0, the QS_PAINT bit is
;	      cleared so that no more paints will occur.
;
; IMPLEMENTATION:
;    Get the queue handle from the window handle, decrement the paint count, and
;    if paint count is zero, clear the wakebit.


LabelFP     <PUBLIC, DecPaintCount>
;ParmW hwnd
	mov	bx,sp
	mov	bx,ss:[bx+4]	    ; bx = hwnd parameter

	UserDStoES
	mov	es,es:[bx].wndHq    ; ES = hwnd->hq

	; if (--qCPaintsReady == 0)
	;   {
	;     qWakebits &= ~QS_PAINT;
	;     qChangebits &= ~QS_PAINT;
	;   }

	EnterCrit

	dec	es:[qCPaintsReady]
	jnz	dpc100
	and	byte ptr es:[qWakebits],not QS_PAINT
	and	byte ptr es:[qChangebits],not QS_PAINT
dpc100:
	LeaveCrit

	retf	2

sEnd TEXT

	end
