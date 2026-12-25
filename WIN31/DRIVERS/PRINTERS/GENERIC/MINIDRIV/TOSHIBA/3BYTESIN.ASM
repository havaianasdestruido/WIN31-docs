include cmacros.inc

.model small
.code

; This is the routine which performs the 3BytesIn4  function.
;----------------------------------------------------------------------------
; VOID	FAR  PASCAL shiftbits(LPDV, LPBYTE, WORD)
; LPDV lpdv
; LPBYTE lpBits
; WORD wByteCount
;
; This routine transforms 24 pin 3 byte output (8 pins per byte) to 4 byte
; output (6 pins per byte).  Data is read in the 3 byte form from lpBits,
; and output 4 bytes at a time by calling WriteSpoolBuf.
;
; Assumptions: OFFSET lpBits + wByteCount < 64k,
;              wByteCount divisible by 3
;
; Warnings: does not deal with noadjacent dots
;
; Effects:
;
; History: Created 8/16/90   t-andal
;----------------------------------------------------------------------------

cProc	ThreeBytesInFour,<FAR,PUBLIC,PASCAL>,<ds,si,di>

	parmD	lpdv
	parmD	lpBits
	parmW	wByteCount

	LocalD	rgchOut			; local buffer

cBegin	ThreeBytesInFour

	lds	si,lpBits		; ds:si = lpBits
	lea	di,rgchOut		; ss:di = &rgchOut
	mov	cx,wByteCount

sbLoop:
	mov	ah,[si]
	mov	al,[si+1]
	mov	bh,al
	mov	bl,[si+2]

;	shiftl	bx,2
	shl	bx,1
	shl	bx,1
	and	bh,00111111b
;	shiftr	bl,2
	shr	bl,1
	shr	bl,1
;	shiftr	ax,2
	shr	ax,1
	shr	ax,1
;	shiftr	al,2
	shr	al,1
	shr	al,1

	; fill buffer bytes (left to right):
	mov	ss:[di],ah
	mov	ss:[di+1],al
	mov	ss:[di+2],bh
	mov	ss:[di+3],bl

	push	cx
	mov	dx,4
	Arg	<lpdv,ss,di,dx>
	cCall	<far ptr WriteSpoolBuf>
	pop	cx

	add	si,3
	sub	cx,3
	jg	sbLoop

cEnd	ThreeBytesInFour
END
