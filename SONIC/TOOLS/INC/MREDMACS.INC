;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;	MREDMACS.INC
;
;	4/12/88		converted from sredmacs.inc
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

	extrn _wai_nms:far 

@enter macro
	push bp
	mov bp,sp
	push si
	push di
endm

@leave macro
	pop di
	pop si
	pop bp
endm

@wait macro nms
	push ax
	mov ax,nms
	push ax
	call _wai_nms		; WAI in MREDLIB
	add sp,2
	pop ax
endm

