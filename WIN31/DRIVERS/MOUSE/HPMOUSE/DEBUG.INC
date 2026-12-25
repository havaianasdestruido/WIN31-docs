; debug macro
DosXMacro  macro selector, String

	push 	ds
	push	ax
	push	si
	pushf
	
	mov	ax, selector
	mov	ds, ax
	mov	si, offset String

	db	9ah
	dw	0
	dw	118h

	popf
	pop	si
	pop	ax
	pop	ds	

endm
