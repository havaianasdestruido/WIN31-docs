	Title	Logical Video Buffer Manager
	%out	LVB
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: lvb.asm
;
; Logical video buffer helper functions.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Manages logical video buffers, selection, updating, enabling,
; disabling and queries.
; ENTRY POINTS:
;	LVBUnion    - Union a rectangle with the LVB dirty rectangle
;	SelectLVB   - Set a bitmap as the current LVB
;	EnableLVB   - Enable/Disable logical Video Buffer updating
;	IsDCDirty   - Check the dirty bit and if it's on return the dirty rect
;	SetDCStatus - Set the dirty bit and the rect
;	UpdateLVB   - Update the Logical Video Buffer
;-----------------------------------------------------------------------;

	?LVB=1
	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdixform.inc
	include gdiout.inc
	include gdiobj.inc
	include gditype.inc
	include gdipen.inc
;	include gdirgn.inc
	include gdibitm.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdimeta.inc
	.list

clientData  struc
    srcRect	    db	(SIZE  RECT) DUP (?)
    bSDC	    dw	?
    result	    dw	?
    rasterOp	    dd	?
    pLDev	    dw	?
    lpDrawMode	    dd	?
    lpDDevice	    dd	?
    lpSDevice	    dd	?
clientData  ends

sBegin	code
assumes cs,code
assumes ds,data


;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL LVBUnion(DCTYPE *,short,short,short,short)
; DCTYPE * pDC;
; short    x1;
; short    y1;
; short    x2;
; short    y2;
;
; Union the rectangle delimited by x1,y1,x2,y2 with the dirty rectangle
; Returns TRUE in AX if all is OK, else returns FALSE in AX.
; Entry: pDC => DC.
;	 X1 = left edge of rectangle to be unioned.
;	 Y1 = top edge.
;	 X2 = right edge.
;	      if X2 = 0 it means width of the device.
;	 Y2 = bottom edge.
;	      if Y2 = 0 it means height of device.
;
; Return: AX = 1.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 22-Jan-1991 14:48:14     -by-    Rick Powell         [rickp]
; Added BoundsRect and removed intersection with DC bounds
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;      20-Mar-1986 12:00:00
; Creation
;-----------------------------------------------------------------------;

cProc	LVBUnion,<FAR,PUBLIC>,<si,di>

	parmw	pDC
	parmw	x1
	parmw	y1
	parmw	x2
	parmw	y2
cBegin
	mov	si,pDC			; --> DC

; register usage:
;  	dx = x1
;  	di = y1
;  	bx = x2
;  	cx = y2

	xor	ax,ax			;assume failure

	mov	dx,x1
	mov	di,y1
	mov	bx,x2			;if x2 = 0 set it to extreme right
	or	bx,bx
	jnz	LVBUnion10
	mov	bx,32767
LVBUnion10:
	mov	cx,y2			;if y2 = 0 set it to extreme bottom
	or	cx,cx
	jnz	LVBUnion20
	mov	cx,32767
LVBUnion20:

	cmp	bx,dx			;if the dirty rect is empty don't
	jle	LVBUnion900		;   bother to continue
	cmp	cx,di
	jle	LVBUnion900

	mov	al,byte ptr globalDCFlags[si]	; set dirty flags
	shr	al,1
	and	al,DCDirty+DCBoundsDirty
	or	byte ptr globalDCFlags[si],al
errnz <(LVBEnable SHR 1)-DCDirty>
errnz <(BoundsEnable SHR 1)-DCBoundsDirty>

; accumulate into bounds rectangle

	add	si,LVBRect
	test	al,BoundsEnable SHR 1	;if accumulating bounds rect ...
	jz	LVBUnion200

	push	ax			;save enabled bits
	sub	si,LVBRect-BoundsRect	;point si at BoundsRect

	lodsw				;get the left of the current rect
	cmp	ax,dx			;compare it to the new left
	jle	LVBUnion80
	mov	[si-2],dx		;store the new left away
LVBUnion80:

	lodsw				;get the top of the current rect
	cmp	ax,di			;take the smaller of the two tops
	jle	LVBUnion90
	mov	[si-2],di		;store the new top away
LVBUnion90:

	lodsw				;get the right of the current rect
	cmp	ax,bx			;take the smaller of the two rights
	jge	LVBUnion100
	mov	[si-2],bx		;store the new right away
LVBUnion100:

	lodsw				;get the bottom the current rect
	cmp	ax,cx
	jge	LVBUnion110		;take the smaller of the two bottoms
	mov	[si-2],cx		;store the new bottom away
LVBUnion110:
	pop	ax			;get enabled bits back

; accumulate into do lvb rectangle

LVBUnion200:
	test	al,LVBEnable SHR 1	;if lvb rect is disabled, skip out
	jz	LVBUnion800
errnz <LVBRect-BoundsRect-8>

	lodsw				;get left of LVBRect
	cmp	ax,dx
	jl	LVBUnion210
	mov	[si-2],dx
LVBUnion210:

	lodsw				;get top of LVBRect
	cmp	ax,di
	jl	LVBUnion220
	mov	[si-2],di
LVBUnion220:

	lodsw				;get right of LVBRect
	cmp	ax,bx
	jg	LVBUnion230
	mov	[si-2],bx
LVBUnion230:

	lodsw				;get bottom of LVBRect
	cmp	ax,cx
	jg	LVBUnion240
	mov	[si-2],cx
LVBUnion240:

LVBUnion800:
	mov	ax,1			;show everything went okay

LVBUnion900:

cEnd


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL IsDCDirty(HDC,short)
; HDC	hDC;
; short bDirty;
;
; Returns status of the dirty bit, and the dirty rectangle if
; the dirty bit is set.
; Entry: hDC = handle to DC.
;	 lpRect => rectangle.
;
; Return: AX = 0 if dirty flag is not set and the rectangle is filled
;		 with zeros.
;	  AX = 1 if the dirty rectangle is copied to lpRect.
;	  AX = -1 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;      20-Mar-1986 12:00:00
; Creation
;-----------------------------------------------------------------------;

cProc	IsDCDirty,<FAR,PUBLIC,EXPORTED>,<si,di>

	parmw	hDC
	parmd	lpRect
cBegin
	ValidDebug?	hDC,OBJ_DC

	mov	ax,-1			;assume error

	mov	di,hDC			;check the DC
	or	di,di
	jz	IsDCDirty20

	inc	ax

	LMHtoP	si,di			; --> DC

	cld
	les	di,lpRect		;get ready to fill the rect

	test	globalDCFlags[si],DCDirty
	jz	IsDCDirty10

	inc	ax			;the flag is dirty

	add	si,LVBRect		;copy the dirty rect to lpRect
	movsw
	movsw
	movsw
	movsw
	jmp	short	IsDCDirty20

IsDCDirty10:
	stosw				;zero the rect (ax is already zero).
	stosw
	stosw
	stosw

IsDCDirty20:
	xor	dx,dx

	regptr	lprc,dx,dx

	Save	<ax>
	cCall	<far ptr SetDCStatus>,<hDC, dx, lprc>
cEnd

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetDCStatus(HDC,short,LPRECT)
; HDC	 hDC;
; short  bDirty;
; LPRECT lpRect;
;
; Sets the status of the dirty bit and the dirty rectangle explicitly.
; Entry: hDC = handle to DC.
;	 lpRect => rectangle.
;
; Return: AX = 1 if LVB was dirty.
;	  AX = -1 if error.
;	  AX = 0 otherwise.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;      20-Mar-1986 12:00:00
; Creation
;-----------------------------------------------------------------------;

cProc	SetDCStatus,<FAR,PUBLIC,EXPORTED>,<si,di>

	parmw	hDC
	parmw	bDirty
	parmd	lpRect
cBegin
	ValidDebug?	hDC,OBJ_DC

	mov	dx,-1			    ;assume error

	mov	di,hDC			    ;check the DC
	or	di,di
	jz	errSetDCStatus

	LMHtoP	di			    ; --> DC

	inc	dx			    ;ax = 0 if we were clean

	test	globalDCFlags[di],DCDirty
	jz	SetDCStatus10
	inc	dx			    ;ax = 1 if we were dirty

SetDCStatus10:
	and	globalDCFlags[di],NOT DCDirty
	mov	cx,bDirty

	add	di,LVBRect		    ;set up the rect for filling
	push	ds
	pop	es

	jcxz	SetDCStatus20		    ;reset the dirty rect if we want
					    ; the DC clean

	or	globalDCFlags-LVBRect[di],DCDirty   ;else if were clean reset the rect

	cld
	lds	si,lpRect
	mov	cx,ds
	or	cx,si
	jcxz	SetDCStatus30		    ;if there is a rectangle move it in

	movsw
	movsw
	movsw
	movsw
	jmp	short	SetDCStatus30

SetDCStatus20:
	mov	ax,MAXINT
	stosw
	stosw

	mov	ax,MININT
	stosw
	stosw

SetDCStatus30:

errSetDCStatus:
	mov	ax,dx
cEnd


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SendDCNotify(HDC,WORD,DWORD)
; HDC	 hDC;
; WORD  msg;
; DWORD lParam;
;
; Sends a notification to the hDC's notificatin procedure.  Assumes
; the hDC is hooked (i.e., check t before you call this thing).
;
; Warnings:
;	this routine preserves all registers except ax and bx
;
; Effects:
;	ax and bx
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc SendDCNotify,<FAR,PUBLIC,NODATA>
parmW hDC
parmW msg
parmD lParam
cBegin
	; make sure the hDC is reasonable 

	ValidDebug?	hDC,OBJ_DC,OBJ_METAFILE
	xor	ax,ax
	mov	bx,hDC
	or	bx,bx
	jz	Send99

	; save registers that might get smashed

	push	cx
	push	dx
	push	es

	push	bx		; push hDC
	push	msg		; push msg
	LMHtoP	bx,bx
	push	word ptr HookData+2[bx]	; push pDC->HookData
	push	word ptr HookData[bx]
	push	word ptr lParam	; push lParam
	push	word ptr lParam+2
	call 	lpNotifyProc[bx]	; and call notify proc

	pop	es
	pop	dx		; restore registers
	pop	cx
Send99:
cEnd


;*	SendInvalidVisRgn
;*
;*	Sends the DCHR_INVALIDVISRGN notification to the DC's hook
;*	proc.  It is the responsibility of the caller to ensure the
;*	DC has an invalid visrgn
;*
;*	Registers Trashed:
;*		flags
;*
;*	All other registers are preserved
;*
cProc SendInvalidVisRgn,<FAR,PUBLIC,NODATA>
parmW hDC
cBegin
	push	ax
	push	bx
	mov	bx,sp
	push	hDC
	mov	ax,DCHR_INVALIDVISRGN
	push	ax
	xor	ax,ax
	push	ax
	push	ax
	cCall	SendDCNotify
	pop	bx
	pop	ax
cEnd

sEnd code

end
