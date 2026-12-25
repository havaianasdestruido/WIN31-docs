	Title	Translate Routines
	%out	xlate
	page	,132
;-------------------------Begin-Module-Header---------------------------;
; Module Name: xlate.asm
;
; Brief Description: Translate routines.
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
;-------------------------End-Module-Header-----------------------------;

	.xlist
	include cmacros.inc
	include gdixform.inc
	include gdimacro.inc
	include gdiobj.inc
	include gditype.inc
	include gdidc.inc
	include gdimeta.inc
	.list


	public	farLC2DC
	public	LC2DC
	public	farDC2LC
	public	DC2LC
	
	externFP	MulDiv
	ExternFP	NoHookDOSCall	; faster int21 (in kernel)

XOverflow	equ	00000010b
YOverflow	equ	00000001b

sBegin data

TransTable	label	word

		dd	XnoYno
		dd	XnoYo
		dd	XoYno
		dd	XoYo
		errnz	XOverflow-00000010b
		errnz	YOverflow-00000001b


ExternW	fTrapping0		; status of int0 trap
				; 0FFFFh ==> rmode, trap on need
				; 0 ==> pmode trapping, no need right now
				; 1 ==> pmode trapping, during transformation
ExternD	fpTrap0			; fp to real exception handler (pmode only)

ExternW pCharXlateTable                 ; ANSI -> UNICODE table

sEnd data


sBegin	code
assumes cs,code
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL DPtoLP(HDC,LPPOINT,short)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The DC relative point is translated into a logical point.
; The only difference between an DPtoLP point and a SPtoLP
; is that the LPtoDP point is biased by the DC origin.
;
; Entry: DC is locked.
;
; Returns: AX = 0 if error, else AX = 1.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IDPtoLP,<FAR,PUBLIC,LOADDS>

;	parmW	hDC
;	parmD	lpPoints
;	parmW	count

cBegin nogen

	mov	dx,codeOFFSET DC2LC100	;Set function to call
	jmp	short DPXlate		;Go translate the stuff

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL LPtoDP(HDC,LPPOINT,short)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The logical point is translated into a DC relative point.
; The only difference between an LPtoDP point and a LPtoSP
; point is that the LPtoDP point is biased by the DC origin.
;
; Entry: DC is locked.
;
; Returns: AX = 0 if error, else AX = 1.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ILPtoDP,<FAR,PUBLIC,LOADDS>

;	parmW	hDC
;	parmD	lpPoints
;	parmW	count

cBegin nogen

	mov	dx,codeOFFSET LC2DC100	;Set function to call
;	jmp	DPXlate 		;Go translate the stuff
	errn$	DPXlate

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL DPXlate(HDC,LPPOINT,count)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The given points are translated to/from devices points.
;
; Entry: DX = function's address to call.
;	 DC is locked.
;
; Returns: AX = 0 if error, else AX = 1;
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	DPXlate,<FAR,PUBLIC,LOADDS>,<si,di>

	parmW	hDC
	parmD	lpPoints
	parmW	count
;	LocalW	XlateFunc		;DX

cBegin
	mov	si,hDC			;--> DC block
	Valid?	si,exitDPXlate,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,si

	mov	si,bx
	les	di,lpPoints		;--> points to translate
	mov	cx,count		;Set translate count
	mov	bx,1			;Show logical/DC translation
	call	dx			;Invoke the function
	mov	ax,1

exitDPXlate:

cEnd

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL farLPtoSP(HDC,LPPOINT,short)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The physical device point is translated into a logical point.
; The only difference between an LPtoSP point and a LPtoDP
; is that the LPtoDP point is biased by the DC origin.
;
; Entry: DC is locked.
;
; Returns: AX = 0 if error, else AX = 1.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farLPtoSP,<FAR,PUBLIC>

;	parmW	hDC
;	parmD	lpPoints
;	parmW	count

cBegin nogen

	mov	dx,codeOFFSET LC2DC	;Set function to call
	jmp	short farSPXlate

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL farSPtoLP(HDC,LPPOINT,short)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The physical device point is translated into a logical point.
; The only difference between an SPtoLP point and a DPtoLP
; is that the DPtoLP point is biased by the DC origin.
;
; Entry: DC is locked.
;
; Returns: AX = 0 if error, else AX = 1.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farSPtoLP,<FAR,PUBLIC>

;	parmW	hDC
;	parmD	lpPoints
;	parmW	count

cBegin nogen

	mov	dx,codeOFFSET DC2LC	;Set function to call
;	jmp	short farSPXlate
	errn$	farSPXlate

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL farSPXlate(HDC,LPPOINT,count)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The given point are translated to/from screen points.
;
; Entry: DX = function's address to call.
;	 DC is locked.
;
; Returns: AX = 0 if error, else AX = 1.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farSPXlate,<FAR,PUBLIC>,<si,di>

	parmW	hDC
	parmD	lpPoints
	parmW	count
;	LocalW	XlateFunc		;DX

cBegin
	mov	si,hDC			;--> DC block
	LMHtoP	si
	les	di,lpPoints		;--> points to translate
	mov	cx,count		;Set translate count
	xor	bx,bx			;Show logical/screen translation
	call	dx			;Invoke the function
cEnd
page

;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL SPtoLP(HDC,LPPOINT,short)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The physical device point is translated into a logical point.
; The only difference between an SPtoLP point and a DPtoLP
; is that the DPtoLP point is biased by the DC origin.
;
; Entry: DC is locked.
;
; Returns: CX = 0;
;	   SI = pDC;
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SPtoLP,<NEAR,PUBLIC>

;	parmW	hDC
;	parmD	lpPoints
;	parmW	count

cBegin nogen

	mov	dx,codeOFFSET DC2LC	;Set function to call
	jmp	short SPXlate		;Go translate the stuff

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL LPtoSP(HDC,LPPOINT,short)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The logical point is translated into a physical device point.
; The only difference between an LPtoSP point and a LPtoDP
; is that the LPtoDP point is biased by the DC origin.
;
; Entry: DC is locked.
;
; Returns: CX = 0;
;	   SI = pDC;
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	LPtoSP,<NEAR,PUBLIC>

;	parmW	hDC
;	parmD	lpPoints
;	parmW	count

cBegin nogen

	mov	dx,codeOFFSET LC2DC	;Set function to call
;	jmp	short SPXlate		;Go translate the stuff
	errn$	SPXlate

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL SPXlate(HDC,LPPOINT,short)
; HDC	  hDC;
; LPPOINT lpPoints;
; short   count;
;
; The given points are translated to/from screen points.
; The DC is locked on entry and DX = function's address to call.
;
; Entry: DX = function's address to call.
;	 DC is locked.
;
; Returns: CX = 0;
;	   SI = pDC;
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SPXlate,<NEAR>,<si,di>

	parmW	hDC
	parmD	lpPoints
	parmW	count
;	LocalW	XlateFunc		;DX

cBegin
	mov	si,hDC			;--> DC block
	LMHtoP	si
	les	di,lpPoints		;--> points to translate
	mov	cx,count		;Set translate count
	xor	bx,bx			;Show logical/screen translation
	call	dx			;Invoke the function
cEnd
page


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL farLC2DC()
;
; Performs the transformation on the given list of points
; according to:  ((X - Wm)*Ve + We*0.5)/We  +  Vm.
; Entry: DS:SI => DC.
;	 ES:DI => points to be converted.
;	 CX = count of points.
;	 BX = 0 if L -> screen; 1 if L -> local.
;
; Exit:  SI => DC.
;	 CX = 0.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farLC2DC,<FAR,PUBLIC>

cBegin nogen
	call	LC2DC
	ret
cEnd nogen

;--------------------------Public-Routine-------------------------------;
; LC2DC
;
; Performs the transformation on the given list of points
; according to:  ((X - Wm)*Ve + We*0.5)/We  +  Vm.
;
; Entry: DS:SI => DC.
;	 ES:DI => points to be converted.
;	 BX = 0 if L -> screen; 1 if L -> DC local.
;	 CX = count of points.
;
; Returns: CX = 0.
;	   SI => DC.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, DX, flags.
;
; Registers Preserved: None.
;
; Calls: LC2DC100
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	LC2DC,<NEAR,PUBLIC>

cBegin nogen

	mov	ax,PostScaleX[si]	;See if scaling will be needed
	or	ax,PostScaleY[si]
	jz	LC2DC100		;No scaling needed
	push	cx			;Save point count
	push	di			;Save points pointer
	call	LC2DC100		;Do normal translation
	mov	dx,codeOFFSET ScaleLC2DC;Set address of routine to do scaling

FinishScaling:
	mov	ax,SIZE PTTYPE		;Will be handy to have in a register
	mov	cx,PostScaleY[si]	;Y scaling needed? (most likely not)
	jcxz	FinishScaling10 	;  No
	pop	di			;--> points
	pop	bx			;Set loop count
	push	bx			;Save them for X coordinate
	push	di
	inc	di			;--> Y coordinate
	inc	di
	errnz	<(SIZE PTTYPE) - 4>
	call	dx			;Invoke the scale routine

FinishScaling10:
	pop	di			;--> points
	pop	bx			;Set loop count
	mov	cx,PostScaleX[si]	;X scaling needed?
	jcxz	FinishScaling20 	;  No
	jmp	dx			;Invoke scale routine

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; ScaleLC2DC
;
; Scale down the given points by the given scale factor.
;
; Entry: AX = SIZE PTTYPE.
;	 BX = count of points.
;	 CL = scaling factor.
;	 ES:DI => points to be converted.
;
; Returns: CX = 0.
;
; Error Returns: None.
;
; Registers Destroyed: BX, DI, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Thu 29-Jan-1987 16:42:26	-by-	Kent Settle	    [kentse]
; Added headers,psuedo-code.
;-----------------------------------------------------------------------;

cProc	ScaleLC2DC,<NEAR,PUBLIC>

cBegin nogen

	sar	word ptr es:[di],cl	;Rotate next point
	add	di,ax			;--> next point
	dec	bx			;Any more points?
	jnz	ScaleLC2DC		;  Yes
	xor	cx,cx			;  No
	ret

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; ScalDC2LC
;
; Scale up the given points by the given scale factor.
;
; Entry: AX = SIZE PTTYPE.
;	 BX = count of points.
;	 CL = scaling factor.
;	 ES:DI => points to scale.
;
; Returns: CX = 0.
;
; Error Returns: None.
;
; Registers Destroyed: BX, DI, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Thu 29-Jan-1987 16:42:26	-by-	Kent Settle	    [kentse]
; Added headers, pseudo-code.
;-----------------------------------------------------------------------;

cProc	ScaleDC2LC,<NEAR,PUBLIC>

cBegin nogen

	shl	word ptr es:[di],cl	;Rotate next point
	add	di,ax			;--> next point
	dec	bx			;Any more points?
	jnz	ScaleDC2LC		;  Yes

FinishScaling20:
	xor	cx,cx			;  No
	ret

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; LC2DC100
;
; Performs the transformation on the given list of points
; according to:  ((X - Wm)*Ve + We*0.5)/We  +  Vm.
;
; Entry: DS:SI => DC.
;	 ES:DI => points to be converted.
;	 BX = 0 if L -> screen; 1 if L -> DC local.
;	 CX = count of points.
;
; Returns: CX = 0.
;	   SI => DC.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, DX, flags.
;
; Registers Preserved: None.
;
; Calls: ChkTransOnly
;	 OVFxform
;
; History:
;  Thu 29-Jan-1987 16:42:26	-by-	Kent Settle	    [kentse]
; Added headers, pseudo-code.
;-----------------------------------------------------------------------;

cProc	LC2DC100,<NEAR,PUBLIC>

cBegin nogen
	xor	dx,dx			;Show addition
	call	ChkTransOnly
	errn$	LDScaleAndTranslate

; Full blow scaling, transforming, foaming at the mouth for
; lack of registers needs to be done.

LDScaleAndTranslate:
	mov	bx,ViewportOrgX		;origin for xform to screen
	jz	LD1
	mov	bx,UserVptOrgX		;origin for xform to DC relative
LD1:
	push	bx

LDloop:
	mov	ax,es:[di]		;AX = X
	sub	ax,WindowOrgX[si]	;AX = (X - Wo)
	jo	LSovf
	imul	ViewportExtX[si]	;DX:AX = (X - Wo)*Ve
	mov	bp,ax
	mov	bx,dx			;BX:BP = (X - Wo)*Ve
	mov	ax,WindowExtX[si]	;AX = We
	sar	ax,1			;AX = We*0.5

	mov	dx,ax			;bug fix: proper rounding requires
	xor	dx,bx			;    incrementing magnitude so we
	jns	awrite1 		;    match signs before we add
	neg	ax
awrite1:
	cwd				;DX:AX = We*0.5

	add	ax,bp
	adc	dx,bx			;DX:AX = ((X - Wo)*Ve + We*0.5)
	jo	LSovf
	mov	bx,WindowExtX[si]	;(80186 cannot do idiv from mem)
	idiv	bx			;AX = ((X - Wo)*Ve + We*0.5)/We
	or	cx,cx			; 0 div int vect negs cx if hit
	jl	nLSovf
	pop	bx
	push	bx
	add	ax,[bx][si]		;AX = ((X - Wo)*Ve + We*0.5)/We + Vo
	jo	LSovf

LSreentry:				; if there was overflow we reenter here
	stosw
	dec	si			;Reset pointer to x
	dec	si
	test	cl,1			;Or
	jne	LDendloop
	add	si,4			;Bump up to y

LDendloop:
	loop	LDloop
	pop	bx
	ret


nLSovf:
	neg	cx
LSovf:
	mov	ax,es:[di]
	pop	bx
	push	bx
	cCall	NewOV,<ax,WindowExtX[si],ViewportExtX[si],WindowOrgX[si],[bx][si]>
	jmp	LSreentry

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL farDC2LC()
;
; Performs the reverse transformation on the given list of points.
; Entry: DS:SI => DC.
;	 ES:DI => point to be converted.
;	 BX = 0 if L <- Screen; 1 if l <- DC local.
;	 CX = count of points.
;
; Returns: CX = 0.
;	   SI => DC.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farDC2LC,<FAR,PUBLIC>

cBegin
	call	DC2LC
cEnd

;--------------------------Public-Routine-------------------------------;
; DC2LC
;
; Performs the reverse transformation on the given list of points.
;
; Entry: DS:SI => DC.
;	 ES:DI => point to be converted.
;	 BX = 0 if L <- Screen; 1 if l <- DC local.
;	 CX = count of points.
;
; Returns: CX = 0.
;	   SI => DC.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, DX, flags.
;
; Registers Preserved: None.
;
; Calls: DC2LC100
;
; History:
;  Thu 22-Jan-1987 15:00:32	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	DC2LC,<NEAR,PUBLIC>

cBegin nogen
	mov	ax,PostScaleX[si]	;See if scaling will be needed
	or	ax,PostScaleY[si]
	jz	DC2LC100		;No scaling needed

; major hack time
;
; the problem with the old code was that it would first convert DC to LC
; and THEN do the scaling.  this is the wrong order.  the scaling needs
; to be done first.
; unfortunately, this was found very late in the development cycle,
; so there was no time for major rewrite, and any change put in needed
; to be reasonably localized and use existing support code.
;
; the hack:
; 	save important registers
;	push on the the stack a return address post-scaling
;	push parameters that will be popped off by scaling code
;	JUMP to scaling code
;		(it will pop off parms, and eventually return back here
;		 using patched up address we pushed on)
;	restore registers we saved
;	jump to normal translation
;		(which will eventually return to our caller)

	push	cx
	push	bx
	push	di			; save registers

 	mov	ax,codeOFFSET fakeret	; get true address of fakeret
	push	ax			; fake return address

	push	cx			;Save point count
	push	di			;Save points pointer
	mov	dx,codeOFFSET ScaleDC2LC;Set address of routine to do scaling
	jmp	FinishScaling		;do scaling (return to fakeret)

fakeret:
	pop	di			; restore registers
	pop	bx
	pop	cx

	jmps	DC2LC100		;Do normal translation

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; procedure name
;
; short description of the procedure.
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
;  Thu 29-Jan-1987 18:12:33	-by-	Kent Settle	    [kentse]
; Added headers and pseudo-code.
;-----------------------------------------------------------------------;

cProc	DC2LC100,<NEAR,PUBLIC>

cBegin nogen

	mov	dx,0FFFFh		;Show subtraction
	call	ChkTransOnly
	errn$	DLScaleAndTranslate

;	Full blow scaling, transforming, foaming at the mouth for
;	lack of registers needs to be done.

DLScaleAndTranslate:
	mov	bx,ViewportOrgX		;origin for xform to screen
	jz	DL1
	mov	bx,UserVptOrgX		;origin for xform to DC relative
DL1:
	push	bx

DLloop:
	mov	ax,es:[di]		;AX = X
	pop	bx
	push	bx
	sub	ax,[bx][si]		;AX = (X - Wm)
	jo	SLovf
	imul	WindowExtX[si]		;DX:AX = (X - Wm)*Ve
	mov	bp,ax
	mov	bx,dx			;BX:BP = (X - Wm)*Ve
	mov	ax,ViewportExtX[si]	;AX = We
	sar	ax,1			;AX = We*0.5

	mov	dx,ax			;bug fix: proper rounding requires
	xor	dx,bx			;    incrementing magnitude so we
	jns	awrite3 		;    match signs before we add
	neg	ax
awrite3:
	cwd				;DX:AX = We*0.5

	add	ax,bp
	adc	dx,bx			;DX:AX = ((X - Wm)*Ve + We*0.5)
	jo	SLovf
	mov	bx,ViewportExtX[si]	;(80186 cannot do idiv from mem)
	idiv	bx			;AX = ((X - Wm)*Ve + We*0.5)/We
	or	cx,cx
	jl	nSLovf
	add	ax,WindowOrgX[si]	;AX = ((X - Wm)*Ve + We*0.5)/We + Vm
	jo	SLovf

SLreentry:
	stosw

	dec	si			;Reset pointer to x
	dec	si
	test	cl,1			;or
	jne	DLendloop
	add	si,4			;Bump up to y

DLendloop:
	loop	DLloop
	pop	bx
	ret


nSLovf:
	neg	cx
SLovf:
	mov	ax,es:[di]
	pop	bx
	push	bx
	cCall	NewOV,<ax,ViewportExtX[si],WindowExtX[si],[bx][si],WindowOrgX[si]>
	jmp	SLreentry

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; Overflown
;
; Zero divide interrupt.
;
; Entry:
;
; Returns: AX = 0.
;	   BX = 1;
;	   CX has opposite sign from when it entered this routine.
;	   DX = 0;
;
; Error Returns: None
;
; Registers Destroyed: None.
;
; Registers Preserved: None.
;
; Calls: None
;
; History:
;  Fri 30-Jan-1987 10:28:31	-by-	Kent Settle	    [kentse]
; Added header and pseudo-code.
;-----------------------------------------------------------------------;

Overflown:
	neg	cx
	xor	dx,dx		; this garbage is done because the damn 286
	mov	bx,1		; reexecutes the idiv upon returnfrom the
	xor	ax,ax
	sti
	iret			; 0 divid interrupt.

;--------------------------Public-Routine-------------------------------;
; pmodeOverflow
;
; Zero divide interrupt for pmode.
; if the fTrapping flag is set, we need to handle things, otherwise
; pass the fault on to the previous guy.
;
; Entry:
;
; Returns: AX = 0.
;	   BX = 1;
;	   CX has opposite sign from when it entered this routine.
;	   DX = 0;
;
; Error Returns: None
;
; Registers Destroyed: None.
;
; Registers Preserved: None.
;
; Calls: None
;
; History:
;  Fri 30-Jan-1987 10:28:31	-by-	Kent Settle	    [kentse]
; Added header and pseudo-code.
;-----------------------------------------------------------------------;

public pmodeOverflow
pmodeOverflow:
	sub	sp,4		; set up a dummy stack with far return
	push	bp
	mov	bp,sp
	push	ds
	push	ax
	mov	ax,seg _DATA
	mov	ds,ax		; need real ds to get to variables
	assumes	ds,data

	cmp	fTrapping0,1	; are we actually trapping?
	jz	deal_with_trap0	;  yes.  handle it

	mov	ax,fpTrap0.off
	mov	[bp][2],ax
	mov	ax,fpTrap0.sel
	mov	[bp][4],ax	; set up far ret to previous handler
	pop	ax
	pop	ds
	pop	bp
	retf			; hop to previous handler

deal_with_trap0:
	pop	ax
	pop	ds		; restore ds
	pop	bp		; restore bp
	add	sp,4		; restore stack

	neg	cx
	xor	dx,dx		; this garbage is done because the damn 286
	mov	bx,1		; reexecutes the idiv upon returnfrom the
	xor	ax,ax

	retf			; far return


;--------------------------Public-Routine-------------------------------;
; ChkTransOnly
;
; Check to see of only a translation of the code needs to be performed.
; If so, perform it, otherwise return to the caller to let him do the
; transformations.
;
; Entry: ES:DI => points to be converted.
;	 SI => DC.
;	 CX = point count.
;	 BX = 0 if screen coordinates.
;	 DX = 0 for addition.
;	 DX = -1 for subtraction.
;
; Returns: if transformation needed:
;	    ES:DI => points.
;	    CX = word count (point count * 2).
;	    SI => DC;
;	    int0 vector set.
;	    ZF = 1 if screen coordinates.
;
;	   if transformation already done:
;	    ES:DI => past points.
;	    CX = 0.
;	    SI => DC.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, DX.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Thu 22-Jan-1987 16:04:52	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ChkTransOnly,<NEAR,PUBLIC>

cBegin nogen

	test	byte ptr XformFlags[si],XformIs1
	jnz	TransOnly		;Only translate

; Transforming and other stuff required

; set up int0 trap.  in pmode, we simply set a flag that tells our handler
; that the exception belongs to us.  for rmode, we actually patch up the
; handler every time.

	cmp	fTrapping0,0FFFFh	; real mode?
	jz	hook_rmode_vector	;  yes.  do full hook now.

	mov	fTrapping0,1		; we are doing a transformation
	pop	ax			; we want to call back the caller

	jmps	int0_vector_set

hook_rmode_vector:
	sub	sp,4
	push	si
	mov	si,sp
	mov	ax,ss:[si].6
	mov	ss:[si].2,ax
	push	bx
	push	dx
	push	ds
	push	es
	mov	ax,3500h
;**	int	21h			; !!! for protect mode - SPEED UP
	call	NoHookDOSCall		; faster int21
	mov	ss:[si].6,es
	mov	ss:[si].4,bx
	smov	ds,cs

	mov	dx,codeOFFSET Overflown
	mov	ax,2500h
;**	int	21h
	call	NoHookDOSCall		; faster int21
	pop	es
	pop	ds
	pop	dx
	pop	bx
	pop	si

	pop	ax


; actual xform work here.

int0_vector_set:
	push	si			;Save DC pointer for caller
	shl	cx,1			;Turn point count into word count
	push	bp			;Need space (as always)
	or	bx,bx			;Show type (Screen or DC relative)
	call	ax			;Return to caller for translation
	pop	bp
	pop	si

; if needed, unhook int0 vector

	cmp	fTrapping0,0FFFFh	; real mode trapping?
	jz	unhook_rmode_vector	;   yes.  unhook.

	mov	fTrapping0,0		; no longer doing a transformation
	jmps	ChkTransExit

unhook_rmode_vector:
	mov	ax,ds
	pop	dx
	pop	ds
	push	ax
	mov	ax,2500h
;**	int	21h
	call	NoHookDOSCall		; faster int21
	pop	ds

ChkTransExit:
	ret				;Return to previous caller

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; TransOnly
;
; Only translation need be done.  No transforming is required.
;
; The translation routine called will depend on which values
; overflow on the initial subtraction for the DC relative
; calculations.  If an overflow occurs for an X or a Y during
; this calculation, then an overflow must occur during the
; translation of the same coordinate of a point to cancel the
; overflow.  (two wrongs do make a right!).
;
; Entry: DX = 0 for addition.
;	 DX = -1 for subtraction.
;	 BX = 0 if screen coordinates.
;	 ES:DI => points to be converted.
;	 SI = pDC.
;
; Returns: CX = 0.
;	   SI = pDC.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, DX, DI, flags.
;
; Registers Preserved: None.
;
; Calls: FixTheOverflow.
;
; History:
;  Thu 22-Jan-1987 16:04:52	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	TransOnly,<NEAR,PUBLIC>

cBegin nogen

	pop	ax			;Throw away return address
	push	bp			;Need space
	xor	bp,bp			;Show neither overflowed yet
	or	bx,bx			;Set 'Z' if screen coordinates
	mov	ax,Translate.xcoord[si]
	mov	bx,Translate.ycoord[si]
	jz	TransOnly20		;Is screen
	sub	ax,DCOrgX[si]		;Is DC relative
	jno	TransOnly10
	or	bp,XOverflow		;Show X overflowed

TransOnly10:
	sub	bx,DCOrgY[si]
	jno	TransOnly20
	or	bp,YOverflow		;Show Y overflowed

TransOnly20:
	xor	ax,dx			;Negate if to subtract instead of add
	sub	ax,dx
	xor	bx,dx
	sub	bx,dx
	shl	bp,1			; Turn into DWORD offset
	mov	dx,word ptr ds:TransTable[bp]
	pop	bp
	jmp	dx


;	XnoYno - X did not overflow, Y did not overflow
;
;	If    overflow occurs for X, then stuff the max/min value
;	If    overflow occurs for Y, then stuff the max/min value


XnoYno: 				;X - no overflow   Y - no overflow
	add	word ptr es:[di],ax
	jo	XnoYno3 		;Real overflow
XnoYno1:
	inc	di
	inc	di
	add	word ptr es:[di],bx
	jo	XnoYno4 		;Real overflow
XnoYno2:
	inc	di
	inc	di
	loop	XnoYno
	ret				;To previous caller, translated

XnoYno3:
	call	FixTheOverflow
	jmp	XnoYno1
XnoYno4:
	call	FixTheOverflow
	jmp	XnoYno2





;	XnoYo - X did not overflow, Y did overflow
;
;	If    overflow occurs for X, then stuff the max/min value
;	If no overflow occurs for Y, then stuff the max/min value


XnoYo:					;X - no overflow   Y - no overflow
	add	word ptr es:[di],ax
	jo	XnoYo3			;Real overflow
XnoYo1:
	inc	di
	inc	di
	add	word ptr es:[di],bx
	jno	XnoYo4			;Real overflow
XnoYo2:
	inc	di
	inc	di
	loop	XnoYo
	ret				;To previous caller, translated

XnoYo3:
	call	FixTheOverflow
	jmp	XnoYo1
XnoYo4:
	call	FixTheOverflow
	jmp	XnoYo2





;	XoYno - X did overflow, Y did not overflow
;
;	If no overflow occurs for X, then stuff the max/min value
;	If    overflow occurs for Y, then stuff the max/min value


XoYno:					;X - no overflow   Y - no overflow
	add	word ptr es:[di],ax
	jno	XoYno3			;Real overflow
XoYno1:
	inc	di
	inc	di
	add	word ptr es:[di],bx
	jo	XoYno4			;Real overflow
XoYno2:
	inc	di
	inc	di
	loop	XoYno
	ret				;To previous caller, translated

XoYno3:
	call	FixTheOverflow
	jmp	XoYno1
XoYno4:
	call	FixTheOverflow
	jmp	XoYno2





;	XoYo - X did overflow, Y did overflow
;
;	If no overflow occurs for X, then stuff the max/min value
;	If no overflow occurs for Y, then stuff the max/min value


XoYo:					;X - no overflow   Y - no overflow
	add	word ptr es:[di],ax
	jno	XoYo3			;Real overflow
XoYo1:
	inc	di
	inc	di
	add	word ptr es:[di],bx
	jno	XoYo4			;Real overflow
XoYo2:
	inc	di
	inc	di
	loop	XoYo
	ret				;To previous caller, translated

XoYo3:
	call	FixTheOverflow
	jmp	XoYo1
XoYo4:
	call	FixTheOverflow
	jmp	XoYo2

cEnd nogen


;--------------------------Public-Routine-------------------------------;
; FixTheOverflow
;
; Overflow has occured.  The maximum or minimum value will be stuffed
; into the location that overflowed.
;
; Entry: ES:DI => overflown value.
;
; Returns: ES:DI => corrected overflown value.
;
; Error Returns: None.
;
; Registers Destroyed: DX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Fri 30-Jan-1987 10:28:31	-by-	Kent Settle	    [kentse]
; Added header and pseudo-code.
;-----------------------------------------------------------------------;

cProc	FixTheOverflow,<NEAR,PUBLIC>

cBegin nogen

	mov	dx,8000h		;Set maximum negative value
	jns	FixTheOverflow1 	;Underflowed (went from - to +)
	dec	dx			;Set maximum positive value

FixTheOverflow1:
	mov	word ptr es:[di],dx	;Store the value
	ret

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL NewOV(short,short,short,short,short)
; short x;
; short We;
; short Ve;
; short Wo;
; short Vo;
;
; Computes Xv = ((Xw - Wo)*Ve + We>>1)/We + Vo in 32 bits
; and returns the signed result in AX.  It is capped when nec.
; (The reverse equation is computed by swapping the inputs.)
;
; Warnings:
;
; Effects:
;
; History:
;	Sat 26-Oct-91	-by-	Raymond Endres		[rayen]
; Wrote it.	
;-----------------------------------------------------------------------;

cProc	NewOV,<NEAR,PUBLIC>,<si,di,cx>

	parmw	x
	parmw	We
	parmw	Ve
	parmw	Wo
	parmw	Vo
	
	locald	qTemp

cBegin
	mov	ax,X
	cwd
	mov	bx,ax			;CX:BX = Xw
	mov	cx,dx

	mov	ax,Wo			;DX:AX = Wo
	cwd
	sub	bx,ax			;CX:BX = (Xw - Wo)
	sbb	cx,dx
	
	mov	ax,Ve			;AX = Ve
	
; Make CX:BX and AX positive and put the sign in SI

	mov	si,ax			;put sign bit in SI
	or	ax,ax 			;check sign bit
	jns	Hurt1			;positive value
	neg	ax
Hurt1:
	xor	si,cx			;update sign of result
	or	cx,cx			;check sign bit
	jns	Hurt2			;positive value
	neg	bx
	adc	cx,0
	neg	cx
Hurt2:

; Multiply CX:BX by AX 

	mov	di,ax		

; do the low order unsigned product

	mul	bx    
	mov	off_qTemp,ax
	mov	seg_qTemp,dx

; do the high order unsigned product

	mov	ax,di
	mul	cx			;DX:AX is high order product

; add and put result in DX:AX:CX  (strange order but follow)

	mov	cx,off_qTemp
	add	ax,seg_qTemp
	adc	dx,0

; add positive We>>1 to DX:AX:CX (for rounding)

	mov	bx,We
	xor	si,bx			;update result sign bit
	or	bx,bx
	jns	Ouch1
	neg	bx
Ouch1:
	mov	di,bx			;save positive Wxe
	sar	bx,1
	add	cx,bx
	adc	ax,0
	adc	dx,0

; Divide by We (33 bit / 16 bit => 32 bit quotient)
; {Actually does 48bit/16bit but not prepared for all cases.}

	cmp	dx,di			;don't want /0 or > 16 bit quo
	jge	Screwed			;have to bail out
	div	di			;DX = rem, AX = quo
	xchg	cx,ax			;DX:AX again to be divided
	div	di			;CX:AX = quo
	mov	bx,ax			;CX:BX = quo

; Sign result and add Vo
	
	or	si,si
	jns	Ouch3
	neg	bx
	adc	cx,0
	neg	cx
Ouch3:
	mov	ax,Vo
	cwd
	add	bx,ax
	adc	cx,dx		   

; Forced to return a signed word from CX:BX. 

	mov	ax,bx			;sign extend low word
	cwd
	xor	dx,cx			;low word high bit XOR high word
	jz	PainEnds
	shl	cx,1			;pick off sign bit
	sbb	cx,cx
	mov	ax,7fffh
	sub	ax,cx			;choose 7fff or 8000

PainEnds:

cEnd

Screwed:				;unrecoverable overflow occurred
	mov	ax,7fffh
	or	si,si
	jns	PainEnds
	inc	ax			;AX=8000h (max neg.)
 	jmp	short	PainEnds


;--------------------------Private-Routine-------------------------------;
; void FAR PASCAL UnicodeToAnsi(LPSTR lpszUnicode, LPSTR lpszAnsi);
;
; The string contained in lpszUnicode is translated to ANSI and placed
; in lpszAnsi.  This function will copy at most 
;
; Entry: 
;
; Returns: AX = # bytes in lpszAnsi.  BX = index to first char after NULL in
;                                          lpszAnsi.
;
; Warnings: This code must deal with case where lpszUnicode and lpszAnsi
;           are the same buffer.
;
; Effects:
;
; History:
;  Sat 02-Nov-1991 16:45:00	-by-	Ken Sykes	    [kensy]
; Wrote it!
;-----------------------------------------------------------------------;
cProc	UnicodeToAnsi,<FAR,PUBLIC,EXPORTED>,<si,di>

	parmD	lpszUnicode
	parmD	lpszAnsi

cBegin
        mov     ax,DGROUP
        mov     es,ax
        mov     dx,lpszAnsi.hi
        mov     bx,lpszAnsi.lo
        cld

        ; ds:si will point to translation table
        lds     si,lpszUnicode

U2A_Loop:
        lodsw
        or      ax,ax           ; check for 0
        jz      U2A_Exit

        mov     cx,256          ; size of ANSI table in words
        mov     di,DATAoffset pCharXlateTable
        repne   scasw           
        jcxz    U2A_char_not_found       ; if char not found stuff default

        mov     ax,di
        sub     ax,(DATAoffset pCharXlateTable)+2       ; +2 since di points
                                                        ; to following entry
        shr     ax,1                    ; convert word offset to index

U2A_StuffAnsi:
        ; swap es with ANSI segment to store byte
        mov     cx,es
        xchg    dx,cx
        mov     es,cx
        mov     di,bx
        stosb

        ; swap es back and get next character
        mov     bx,di
        mov     cx,es
        xchg    dx,cx
        mov     es,cx
        jmps    U2A_Loop

U2A_char_not_found:
        mov     ax,1fh                  ; default character?
        jmps    U2A_StuffAnsi

U2A_Exit:
        mov     es,dx                   ; terminate string with NULL
        mov     byte ptr es:[bx],al

        mov     ax,bx                   ; compute length
        sub     ax,lpszAnsi.lo          ; 
        inc     ax                      ;
cEnd

sEnd	code
end

