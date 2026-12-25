.386p

include	vdmseg.inc

	public	dbgr
	public	pdbgr

R_CODE	SEGMENT
	assume cs:R_CODE,ds:R_CODE,es:R_CODE

dbgr	proc	near
	
	push	bx
	push	cx
	push	dx
	push	bp

	mov	dx, 02f8h	; com2
;	mov	dx, 03f8h	; com1

	push	ax
	add	dx, 4
	mov	al, 3
	out	dx, al
	inc	dx
	inc	dx
	mov	bh, 30h
	call	wait_status
	je	a9
a7:	pop	cx
	mov	al, cl
a8:	or	ah, 80
	jmp	a3
a9:	dec	dx
a10:	mov	bh, 20h
	call	wait_status
	jne	a7
a11:	sub	dx,5
	pop	cx
	mov	al, cl
	out	dx, al
a3:	pop	bp
	pop	dx
	pop	cx
	pop	bx
	ret

dbgr	endp

wait_status:
	push	bp
	push	bx
	pop	bp
	and 	bp, 0ffh	
	rcl	bp, 1
	rcl	bp, 1
wfs0:	sub	cx,cx
wfs1:	in	al, dx
	mov	ah,al
	and	al, bh
	cmp	al, bh
	je	wfsend
	loop	wfs1
	dec	bp
	jne	wfs0
	or	bh,bh
wfsend:	pop	bp
	ret

R_CODE	ENDS

_TEXT	SEGMENT
	assume cs:_TEXT

pdbgr	proc	near
	
	push	bx
	push	cx
	push	dx
	push	bp

	mov	dx, 02f8h	; com2
;	mov	dx, 03f8h	; com1

	push	ax
	add	dx, 4
	mov	al, 3
	out	dx, al
	inc	dx
	inc	dx
	mov	bh, 30h
	call	pwait_status
	je	pa9
pa7:	pop	cx
	mov	al, cl
pa8:	or	ah, 80
	jmp	pa3
pa9:	dec	dx
pa10:	mov	bh, 20h
	call	pwait_status
	jne	pa7
pa11:	sub	dx,5
	pop	cx
	mov	al, cl
	out	dx, al
pa3:	pop	bp
	pop	dx
	pop	cx
	pop	bx
	ret

pdbgr	endp

pwait_status:
	push	bp
	push	bx
	pop	bp
	and 	bp, 0ffh	
	rcl	bp, 1
	rcl	bp, 1
pwfs0:	sub	cx,cx
pwfs1:	
	in	al, dx
	mov	ah,al
	and	al, bh
	cmp	al, bh
	je	pwfsend
	loop	pwfs1
	dec	bp
	jne	pwfs0
	or	bh,bh
pwfsend:	pop	bp
	ret

_TEXT	ENDS


	END
