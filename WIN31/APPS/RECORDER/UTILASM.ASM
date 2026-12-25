; ***************************880419***********************************
;
;NAME
;
;   utilasm.asm -- utilities 
;
;SYNOPSIS
;
;
;
;DESCRIPTION
;
;
;RETURNS
;
;
;CAUTIONS
;
;   ---
;
;AUTHOR
;
;   Mike Humphrey and Steve Squires
;
;HISTORY
;
;   By          Date            Description
;   --------    ----------      -----------------------------------------
;   fjm         19 Apr 1988	Added Header, blew away lmuldiv
;   mrh		25 Apr 1988	Chopped 'Ret 2' in GetDisk().
;   sds		14 Sep 88	adapted for BRED
;   sds		22 Dec 88	adapted for Tracer
;   sds		16 May 1989	removed unused functions, added IsProtMode
;   sds		26 May 1989	IsProtMode always returns FALSE, no way
;				to be sure
;   sds		12 Jun 1989	IsProtMode now IsBanked
;   sds		18 Sep 1989	removed IsBanked
;
;
; ------------------------------------------------------------------------ 
;          Copyright (c) 1990 Softbridge, Ltd.
; ------------------------------------------------------------------------ 
; util.asm
;   lmemcpy(LPSTR,LPSTR,cch)
;
;   lstrncmpi(LPSTR, LPSTR, cch)
;   lstrlen( LPSTR );
;   lstrcpy( LPSTR, LPSTR );
;
;   lread( int, LPSTR, int );
;   lwrite( int, LPSTR, int );

memS    equ     1
?PLM = 1    ;Pascal calling conventions
?WIN = 1    ;Windows

.xlist
include cmacros.inc
.list

createSeg UTIL_TEXT,util,byte,public,CODE

assumes CS,util
assumes DS,DATA

sBegin DATA
sEnd   DATA

sBegin util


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


cProc lstrncmpi, <PUBLIC,FAR>
;ParmD lpsz1
;ParmD lpsz2
;ParmW len
cBegin nogen
	mov     bx,sp

	push    si
	push    di
	push    ds

        lds     si,ss:[bx+10]           ; lpsz1
	les     di,ss:[bx+6]            ; lpsz2
	mov     cx,ss:[bx+4]            ; len
	mov     bx,0                    ; return value
snci0:
	lodsb                           ; Get byte from lpsz1
        cmp     al,'a'                  ; convert to upper case
        jb      snci1
        cmp     al,'z'
        ja      snci1
        sub     al,'a'-'A'

snci1:
        mov     ah,es:[di]              ; get byte from lpsz2
        inc     di
        cmp     ah,'a'                  ; make upper case
        jb      snci2
        cmp     ah,'z'
        ja      snci2
        sub     ah,'a'-'A'

snci2:  
        cmp     al,ah                   ; compare current char
        jb      snciLESS                ; lpsz1 is less than lpsz2
	ja      snciMORE                ; lpsz1 is greater than lpsz2
	test    al,al                   ; end of string?
	jz      snciDONE
	loop    snci0                   ; try next char
	jmp     short snciDONE

snciLESS:
	dec     bx
        jmp     short snciDONE
snciMORE:
        inc     bx
snciDONE:
        mov     ax,bx                   ; get return val

	pop     ds
	pop     di
	pop     si
	ret     10
cEnd nogen


;
;    Long pointer STRLEN.
;
cProc     lstrlen,<PUBLIC,FAR>
;    parmD     pStr
cBegin    nogen
     mov  bx,sp
     push di
     LES  DI,SS:[bx+4]
     xor  ax,ax               ; get zero in ax
     mov  cx,-1               ; at most 64 k to move
     repnz     scasb               ; look for end
     mov  ax,cx
     neg  ax
     dec  ax
     dec  ax
     pop  di
     ret  4
cEnd nogen

LSTRSETUP:
     pop  dx
     mov  bx,sp

     push ds
     push si
     push di

     LDS  SI,SS:[bx+4]
     LES  DI,SS:[bx+8]
     regptr    dssi,ds,si
     regptr    esdi,es,di
     jmp  dx

lstrfinish  proc    far
     pop  di
     pop  si
     pop  ds
     ret  8
lstrfinish  endp


;
;LSTRCPY: strcpy with long pointers
;
cProc     lstrcpy,<PUBLIC,FAR>
;    parmD     pDst           ; [bx+8]
;    parmD     pSrc           ; [bx+4]

cBegin    nogen
     call lstrsetup
LCP1:     lodsb
     stosb
     or   al,al
     jnz  lcp1
     mov  ax,di               ; point at last byte copied
     dec  ax
     mov  dx,es               ; and its segment
     jmp  lstrfinish
cEnd nogen

cProc     lopen,<PUBLIC,FAR>
;    parmD     lpFilename
;    parmW     mode
cBegin    nogen
     mov  ch,3Dh
     db   0BBh		;mov bx,imm to eat 'mov ch' and drop into lcreat code
cEnd nogen

cProc     lread,<PUBLIC,FAR>
;    parmW     fh
;    parmD     lpBuf
;    parmW     bufsize
cBegin    nogen
     mov  cl,3fh
     db   0BBh
cEnd nogen

cProc     lwrite,<PUBLIC,FAR>
;    parmW     fh
;    parmD     lpBuf
;    parmW     bufsize
cBegin    nogen
     mov  cl,40h
; Common code for read and write functions. CL = function code
     mov  bx,sp
     push ds
     mov  ah,cl
     MOV  DX,SS:[bx+6]
     MOV  DS,SS:[bx+8]
     MOV  CX,SS:[bx+4]
     MOV  BX,SS:[bx+10]
     int  21h
     jnc  lwrite_ok
     mov  ax,-1
LWRITE_OK:
     pop  ds
     ret  8
cEnd nogen
sEnd util
END
