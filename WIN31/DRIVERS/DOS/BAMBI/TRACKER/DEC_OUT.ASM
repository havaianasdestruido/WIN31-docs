;/*
; *                      Microsoft Confidential
; *                      Copyright (C) Microsoft Corporation 1991
; *                      All Rights Reserved.
; */



zseg    segment para public 'CODE'

	assume  cs:zseg,ds:zseg,es:zseg


PUBLIC	print_dec_dword

;Routines to output 32-bit decimal numbers, space justified, w/commas

radix	dw	10		; number base for output

obuf	db	10 dup (?)	; buffer


;	enter with value to output in dx:bx

;	trash ax,bx,cx,dx,si,di,es,ds


dec_output proc near

	push	cs		; point ds/es -> our code segment
	pop	es
	push	cs
	pop	ds
	mov	di,offset obuf
	mov	si,di		; si/di -> buffer
	mov	cx,length obuf
	mov	al,' '		; space fill
	cld
	rep	stosb

;	Leave di -> end of output buffer + 1

	mov	ax,dx		; get number into ax:bx

div_loop:
	xor	dx,dx
	div	radix		; divide high 16 bits by radix
	xchg	ax,bx		; high 16 -> bx, low 16 -> ax
	div	radix		; divide low 16 bits by radix
	xchg	ax,bx		; low 16 -> bx, high 16 -> ax
	add	dl,'0'		; convert remainder to ASCII
	dec	di
	mov	byte ptr [di],dl	; save remainder
	or	ax,ax		; loop until result of divide is zero
	jnz	div_loop
	or	bx,bx
	jnz	div_loop

;	Now our number is in the buffer.  Output it with comma insertion.

	call	o1dig
	call	comma3
	call	comma3
comma3:
	cmp	al,' '		; was last character a space?
	jz	comma3_no	;  no comma if not
	mov	al,','		; insert comma once we hit real digits
comma3_no:
	call	cofa
	call	o1dig
	call	o1dig
o1dig:
	lodsb
cofa:
	push	ax
	mov	dl,al
	mov	ah,2
	int	21h		; output char through DOS
	pop	ax
	ret
dec_output endp

;
;FUNCTION
;	display a dword in decimal right justified format with commas
;INPUT	
;	DX:BX
;USES
;	none
;
print_dec_dword proc near
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	push	ds
	call 	dec_output
	pop	ds
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret
print_dec_dword endp

zseg	ends
end
