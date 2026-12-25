;---------------------------------------------------------------------
;
; lowlevel.inc - Equates to use the lowlevel functions
;
;---------------------------------------------------------------------
	     
	.xlist
	include equate.inc		; HP System equates
	.list	     
	
;------------------------------------------------------------------
;
; HPsysCall(Service, Function, Subfunction)
;
; Purpose	General purpose HP system calling routine
;
; Parameters	Service - HP vector
;		Function
;		Subfunction - function numbers
;
; Results	returns AH which is 0 for success
;		
;-------------------------------------------------------------------	
HPSysCall macro	Device, Function, SubFunc, SegAddr
	LOCAL	real_mode, mac_end

	push	ds
	push	bp
	push	ax
	push	cx				; save cx

	mov	cx, WinFlags
	and	cx, WF_PMODE 
	cmp	cx, WF_PMODE 			; prot-mode only
	jne	real_mode

	mov	cx, bx				; save this bx value
	mov	bx, offset RealMode_Word_Struc
	pushf
	pop	RealMode_flags[bx]
	mov	RealMode_BP[bx], Device
	mov	RealMode_AH[bx], Function
	mov	RealMode_AL[bx], SubFunc
	mov	RealMode_ES[bx], SegAddr
	mov	RealMode_DX[bx], dx
	mov	RealMode_SI[bx], si
	mov	RealMode_DI[bx], di
	mov	RealMode_BX[bx], cx		; actually it is bx
	mov	ax, ds
	mov	es, ax				; make es = ds
	mov	di, bx
	mov	bl, 6fh
	xor	bh, bh
	xor	cx, cx
	mov	ax, 0300h
	int	31h
	mov	bx, offset RealMode_Word_Struc
	mov	ax, es
	mov	ds, ax
	mov	ax, RealMode_AX[bx]
	mov	dx, RealMode_DX[bx]
	mov	di, RealMode_DI[bx]
	jmp	mac_end	
; get HP vector table

real_mode:
	mov	ah, Function
	mov	al, SubFunc
	mov	bp, Device
	syscall
	mov	al, ah
	xor	ah, ah

mac_end:
	pop	cx
	pop	ax
	pop	bp
	pop	ds

	endm 	
;------------------------------------------------------------------
;
; HPsysCall6f(Service, Function, Subfunction)
;
; Purpose	General purpose HP system calling routine
;
; Parameters	Service - HP vector
;		Function
;		Subfunction - function numbers
;
; Results	returns AH which is 0 for success
;		
;-------------------------------------------------------------------	
HPSysCall6f macro	Device, Function, SubFunc

	push	ds
	push	ax
	mov	ah, Function
	mov	al, SubFunc
	mov	bp, Device
	syscall
	mov	al, ah
	xor	ah, ah
	pop	ax
	pop	ds

	endm 	
	
