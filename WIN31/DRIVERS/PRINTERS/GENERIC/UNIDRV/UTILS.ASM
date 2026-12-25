;--------------------------------------------------------------------------;
;									   ;
;   Copyright (C) 1990 by Microsoft Inc.				   ;
;									   ;
;   Update 7/10/90  t-andal:					 	   ;
;	moved GetScanAdr and GetNextSegment (still commented out)	   ;
;	to DumpUtil.asm (in _DUMP code segment)				   ;
;--------------------------------------------------------------------------;

	title	Generic Library helper routines
	%out	Unidrv
        page    ,132


;	This file contains utility routines

        include cmacros.inc
	include gdidefs.inc

externFP <LocalInit>

assumes cs,code
assumes ds,data

sBegin	data
sEnd	data

sBegin	code


;	UMulDiv, unsigned multiply and divide
;		 return Quotient(w * num / den)
;		 all numbers are unsigned

cProc	UMulDiv, <FAR, PUBLIC>, <si,di>

	parmw	w		;number
	parmw	num		;multiplier
	parmw	den		;denominator

cBegin	UMulDiv
	mov	ax, w
	mul	num
	div	den		;ax has the quotient
cEnd	UMulDiv


;	Copy:	copy 'cnt' number of bytes from 'src' to 'dst'

cProc   Copy, <FAR, PUBLIC>, <si,di>

        parmd   dst             ;long destination pointer
        parmd   src             ;long source pointer
        parmw   cnt             ;cnt of bytes

cBegin  Copy
        push    ds
        mov     cx,cnt
        les     di,dst
        lds     si,src
        cld
        rep     movsb
        pop     ds
cEnd    Copy

;	CopyWord:   copy 'cnt' number of Words from 'src' to 'dst'

cProc	CopyWord, <FAR, PUBLIC>, <si,di>

        parmd   dst             ;long destination pointer
        parmd   src             ;long source pointer
        parmw   cnt             ;cnt of bytes

cBegin	CopyWord
        push    ds
        mov     cx,cnt
        les     di,dst
        lds     si,src
        cld
	rep	movsw
        pop     ds
cEnd	CopyWord


;	SetByteValue: sets 'cnt' bytes starting at 'dst' to 'val'

cProc	SetByteValue, <FAR, PUBLIC>, <si,di>

        parmd   dst             ;long destination pointer
	parmb	val		;value to set to
        parmw   cnt             ;cnt of bytes

cBegin	SetByteValue
        mov     cx,cnt
        les     di,dst
	mov	al,val
        cld
	rep	stosb
cEnd	SetByteValue


;	SetWordValue: sets 'cnt' words starting at 'dst' to 'val'

cProc	SetWordValue, <FAR, PUBLIC>, <si,di>

        parmd   dst             ;long destination pointer
	parmw	val		;value to set to
	parmw	cnt		;cnt of words

cBegin	SetWordValue
        mov     cx,cnt
        les     di,dst
	mov	ax,val
        cld
	rep	stosw
cEnd	SetWordValue

;	InitBitmap:  Initializes bitmap to white background

cProc	InitBitmap, <FAR, PUBLIC>, <si,di>

	parmD	lpBmp			; long pointer to bitmap

cBegin	InitBitmap
	push	ds
	lds	si,lpBmp		; load bitmap pointer into ds:si
	les	di,bmBits[si]		; get destination buffer in es:di
	push	bp			; free bp register
	cmp	bmType[si],0		; check for DIB
	je	oldbmp			; old bitmap format
	mov	bp,8			; segment increment
	mov	bx,WORD PTR (bmWidthPlanes+2[si])   ; HIWORD(WidthPlanes)
	inc	bx			; round up fractional segment
	mov	ax,WORD PTR (bmWidthPlanes[si])     ; LOWORD(WidthPlanes)
	shr	ax,1			; in terms of # of words
	push	ax
	mov	dx,1
	cmp	bx,dx
	je	Small			; more than one segment to worry about
	mov	si,8000h		; 64K in # of words
	jmp	dibFillSeg

oldbmp:
;	push	bp			; free bp reg
        cld				; clear direction flag for stosw

	mov	bx,bmHeight[si] 	; bx = total number of scan lines
	mov	bp,bmSegmentIndex[si]	; bp = segment increment

	xor	ah,ah
	mov	al,bmPlanes[si]
	mul	bmWidthBytes[si]
	shr	ax,1			; push: words per (logical) scanline
	push	ax			;       = bmWidthBytes * bmPlanes / 2

	cmp	bp, 0			; skip segment loop if small bitmap
	je	Small			;
	cmp	bx,bmScanSegment[si]	; ...or only one segment
	jle	Small

	mul	bmScanSegment[si]
	mov	dx,bmScanSegment[si]	; dx = scanlines per segment
	mov	si,ax			; si = words per segment

dibFillSeg:

	mov	ax,0FFFFh		; ax = 0xFFFF (white)

FillSeg:
	mov	cx,si
	rep	stosw			; set segment values to 0xffff

	xor	di,di			; advance to next segment
	mov	cx,es
	add	cx,bp			; increment segment pointer
	mov	es,cx

	sub	bx,dx
	cmp	bx,dx
	jg	FillSeg

Small:					; last (or only) segment
	pop	ax
	mul	bx
	mov	cx,ax
	mov	ax,0FFFFh
	rep	stosw

	pop	bp
	pop	ds

cEnd	InitBitmap

;    MyLocalInit: initializes local heap

;  cProc   MyLocalInit, <FAR, PUBLIC>
;	   parmw   cnt		   ;cnt of bytes

;  cBegin  MyLocalInit
;	   xor	   ax, ax
;	   cCall   LocalInit, <ds, ax, cnt>
;  cEnd    MyLocalInit


;	OffsetClipRect: if (lpSrcRect)
;			    put offset rect in lpDstRect
;			    return lpDstRect
;			else
;			    return dx:ax = 0000:0000

cProc	OffsetClipRect,<FAR,PUBLIC>,<si,di>

	ParmD	    lpSrcRect
	ParmD	    lpDstRect
        ParmW       Xoffset
        ParmW       Yoffset

cBegin
	mov	    ax,WORD PTR lpSrcRect  ; check for NULL src rect
	mov	    dx,WORD PTR lpSrcRect+2
	or	    ax,dx
	jz	    exit

	lds	    si,lpSrcRect	; *lpDstRect = *lpSrcRect
	les	    di,lpDstRect
	cld
	movsw
	movsw
	movsw
	movsw

	lds	    bx,lpDstRect	; Load lpDstRect

	xor	    ax,ax

        mov         cx,Xoffset
	cmp	    cx,0
	jz	    shift2

	sub	    left[bx],cx
	jns	    shift1
	mov	    left[bx],ax

shift1:
	sub	    right[bx],cx
	jns	    shift2
	mov	    right[bx],ax

shift2:
	mov	    cx,Yoffset
	cmp	    cx,0
	jz	    done

	sub	    top[bx],cx
	jns	    shift3
	mov	    top[bx],ax

shift3:
	sub	    bottom[bx],cx
	jns	    done
	mov	    bottom[bx],ax

done:
	mov	    dx,ds
	mov	    ax,bx

exit:

cEnd    OffsetRect

;------------------------------------------------------------------------------
;
;   GetFreeMemInfo
;
;   RETURNS:
;	DWORD value -- Two unsigned integers.
;	Low word (AX) is the number of UNLOCKED pages (0FFFFh if paging disabled)
;	High word (DX) is the number of FREE pages (0FFFFh if paging disabled)
;
;------------------------------------------------------------------------------

cProc	GetFreeMemInfo,<FAR,PUBLIC>

cBegin
	push	es
	push	di

	sub	sp, 30h
	mov	di, sp

	mov	ax, ss
	mov	es, ax

	mov	ax, 0500h
	int	31h

	mov	ax, WORD PTR es:[di+10h]
	mov	dx, WORD PTR es:[di+14h]

	add	sp, 30h

	pop	di
	pop	es
cEnd	GetFreeMemInfo


;----------------------------------------------------------------------------
; BYTE FAR  PASCAL bRand(LPDWORD);
;
; LPDWORD lpSeed
;
; Given a seed, this routine calculates the next seed in the number sequence
; prescribed by the linear congruential generator:
;
;   seed = seed * A % M ,  A = 0x10DCD
;			   M = 2^32
;
; The value of the seed is overwritten by the new seed, and the MSB of the
; new seed is returned, giving a random number in the range [0,255].
;
;   Let 	hi = HIWORD(seed)
;		lo = LOWORD(seed)
;
;		hi	lo
;		 1	DCD
;	  ------------------------
;	    hi * DCD	lo * cdc
;   hi	    lo
;---------------------------------
;
;	    HIWORD(Seed) = LOWORD(hi * DCD) + lo + HIWORD(lo * DCD);
;	    LOWORD(Seed) = LOWORD(lo * DCD) + 1;
;
;
; Assumptions:
;
; Warnings:
;
; Effects:
;
; History: Created 8/9/90    Lin Shaw, using random number generator
;			     from ChuckWh
;----------------------------------------------------------------------------

A	EQU	0DCDh		       ; A = LOWORD(multiplier)

cProc	bRand,<FAR,PUBLIC>,<si,di>
	ParmD	lpSeed

cBegin	bRand
	mov	si, A
	les	bx, lpSeed		;es:bx <- lpSeed
	mov	ax, es:[bx]		;ax <- lo
	mov	cx, ax			;cx <- lo
	mul	si
	mov	di, dx			;di <- HIWORD(lo * A)
	inc	ax			;ax <- LOWORD(lo * A) + 1
	mov	es:[bx],ax
	mov	ax, es:[bx+2]		;ax <- hi
	mul	si
	add	ax, cx			;ax <- LOWORD(hi * A) + lo
	add	ax, di			;ax <- ax + HIWORD(lo * A)
	mov	es:[bx+2],ax		;*lpSeed <- new seed
	mov	al,ah			;return 8 MSB
cEnd	bRand

sEnd CODE

END
