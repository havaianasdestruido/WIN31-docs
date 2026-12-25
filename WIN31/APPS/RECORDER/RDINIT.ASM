;
;  rdinit.asm  library stub to do local init for us
;
;
;   History
;
;   fjm	    16 Aug 1988	    Now unlocks the data segment (no it doesn't)
;   fjm	    30 Aug 1988	    Now in separate code segment
;			    We GlobalWire the Data Segment
;   sds	    8 Nov 88	    adapted for tracer
;   sds	    27 Apr 1989	    removed lstrcmp (is in Windows)
;   sds	    9 Jun 1989	    name change to recorder
;   sds	    5 Dec 1990	    added __acrtused as did Microsoft
?WIN=1
?PLM = 1    ;Pascal calling conventions
.xlist
include cmacros.inc
.list

ExternW <__acrtused>

createSeg   STUB_TEXT,STUB,byte,public,CODE
assumes CS,STUB_TEXT
sBegin STUB

ExternFP    <LocalInit>
ExternFP    <UnlockSegment>
ExternFP    <GlobalWire>

; CX = size of heap
; DI = module handle
; DS = automatic data segment
; ES:SI = address of command line (not used)
;
cProc   LibInit,<FAR,PUBLIC,NODATA>,<si,di>
cBegin
        xor     ax,ax
        jcxz    NoHeap
	push	ds
        push    ax
        push    cx
        call    LocalInit
	or	ax,ax
	jz	LoadExit

NoHeap:	push	ds
	call	UnlockSegment
	push	ds
	call	GlobalWire
	mov	ax,1
LoadExit:
cEnd


cProc	WEP, <FAR,PUBLIC,NODATA>
cBegin
	mov	ax, 1
cEnd
	

cProc lmemset,<FAR,PUBLIC>
;ParmD dest
;ParmB char
;ParmW len
cBegin nogen
	mov     bx,sp
        push    di

        les     di,ss:[bx+8]            ; lpDest
	mov     al,ss:[bx+6]            ; char
	mov     cx,ss:[bx+4]            ; len
	rep	stosb
        pop     di
        ret     8
cEnd nogen

;lmemcpy - Copy source buffer to destination buffer
;
;Purpose:
;	memmove() copies a source memory buffer to a destination memory buffer.
;	This routine recognize overlapping buffers to avoid propogation.
;	For cases where propogation is not a problem, memcpy() can be used.
;
;   Algorithm:
;
;	void * memmove(void * dst, void * src, size_t count)
;	{
;		void * ret = dst;
;
;		if (dst <= src || dst >= (src + count)) {
;			/*
;			 * Non-Overlapping Buffers
;			 * copy from lower addresses to higher addresses
;			 */
;			while (count--)
;				*dst++ = *src++;
;			}
;		else {
;			/*
;			 * Overlapping Buffers
;			 * copy from higher addresses to lower addresses
;			 */
;			dst += count - 1;
;			src += count - 1;
;
;			while (count--)
;				*dst-- = *src--;
;			}
;
;		return(ret);
;	}
;
;
;Entry:
;	void *dst = pointer to destination buffer
;	const void *src = pointer to source buffer
;	size_t count = number of bytes to copy
;
;Exit:
;	Returns a pointer to the destination buffer in AX/DX:AX
;
;Uses:
;	BX, CX, DX
;
;Exceptions:
;*******************************************************************************
cProc lmemcpy,<FAR,PUBLIC>
;parmD	dst		; destination pointer
;parmD	src		; source pointer
;parmW	count		; number of bytes to copy

cBegin nogen

	mov     bx,sp
	push	si
	push	di
	push	ds		; Preserve DS
	mov     cx,ss:[bx+4]	; cx = number of bytes to move
        lds     si,ss:[bx+6]	; DS:SI = src
	les     di,ss:[bx+10] 	; ES:DI = dst

	mov	ax,di		; save dst in AX for return value
	jcxz	done		; if cx = 0 Then nothing to copy

;
; Check for overlapping buffers:
;	If segments are different, assume no overlap
;		Do normal (Upwards) Copy
;	Else If (dst <= src) Or (dst >= src + Count) Then
;		Do normal (Upwards) Copy
;	Else
;		Do Downwards Copy to avoid propogation
;
	mov	ax,es		; compare the segments
	mov	bx,ds
	cmp	ax,bx
	jne	CopyUp

	cmp	di,si		; src <= dst ?
	jbe	CopyUp

	mov	ax,si
	add	ax,cx
	cmp	di,ax		; dst >= (src + count) ?
	jae	CopyUp
;
; Copy Down to avoid propogation in overlapping buffers
;
	mov	ax,di		; AX = return value (offset part)

	add	si,cx
	add	di,cx
	dec	si		; DS:SI = src + count - 1
	dec	di		; ES:DI = dst + count - 1
	std			; Set Direction Flag = Down
	rep	movsb
	cld			; Set Direction Flag = Up
	jmp	short done

CopyUp:
	mov	ax,di		; AX = return value (offset part)

;
; There are 4 situations as far as word alignment of "src" and "dst":
;	1. src and dst are both even	(best case)
;	2. src is even and dst is odd
;	3. src is odd and dst is even
;	4. src and dst are both odd	(worst case)
;
; Case #4 is much faster if a single byte is copied before the
; REP MOVSW instruction.  Cases #2 and #3 are effectively unaffected
; by such an operation.  To maximum the speed of this operation,
; only DST is checked for alignment.  For cases #2 and #4, the first
; byte will be copied before the REP MOVSW.
;
	test	al,1		; fast check for dst being odd address
	jz	move

	movsb			; move a byte to improve alignment
	dec	cx
;
; Now the bulk of the copy is done using REP MOVSW.  This is much
; faster than a REP MOVSB if the src and dst addresses are both
; word aligned and the processor has a 16-bit bus.  Depending on
; the initial alignment and the size of the region moved, there
; may be an extra byte left over to be moved.  This is handled
; by the REP MOVSB, which moves either 0 or 1 bytes.
;
move:
	shr	cx,1		; Shift CX for count of words
	rep	movsw		; CF set if one byte left over
	adc	cx,cx		; CX = 1 or 0, depending on Carry Flag
	rep	movsb		; possible final byte
;
; Return the "dst" address in AX/DX:AX
;
done:
	mov	si,bx
	mov	di,dx		; Restore SI and DI

	pop	ds		;restore ds
	pop	di
	pop	si
	mov	dx,es		;segment part of dest address

        ret     10

cEnd nogen
sEnd    CODE

        end     LibInit
