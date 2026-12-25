;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;	REDMACS.INC
;
;	17/9/88		@wait added
;	8/8/88		first go
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

	extrn _wai_nms:near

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
	call _wai_nms		; WAI in SREDLIB
	add sp,2
	pop ax
endm
