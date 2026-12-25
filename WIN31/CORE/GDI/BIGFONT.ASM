title	Big Fonts
	%out	Big Fonts
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: bigfont.asm
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc

	include gdipfont.inc
	include fontdefs.inc
	.list

createSeg _BIGFONT,nres,byte,public,CODE
.386p
sBegin	nres
assumes cs,nres
assumes ds,nothing

;--------------------------Public-Routine-------------------------------;
; Bloat
;
; This routine copies the pile of bits from the source pointer
; to the dest pointer doing the integer stretch as it goes.  This
; is done by stretching one horizontal scan line at a time.
;
; Warnings: neither the source or destination are greater than one
;	    64K segment.  1 <= Hscale <= 4, 1 <= Vscale <= 256.
;	    either the two bitmaps, lpSrc and lpDst are disjoint,
;	    or lpSrc <= lpDst (i.e. we fill from the back).
;
; Entry:	
;
;	DS:SI --> prototype bitmap
;	ES:DI --> new, to-be-synthesized bitmap
;
; 	INTEGER    SWidthBytes;
; 	INTEGER    SHeight;
; 	INTEGER    Hscale;
; 	INTEGER    Vscale;
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed: AX,BX,CX,DX,SI,DI
;
; Registers Maintained: DS, ES
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;


cProc	Bloat7,<NEAR,PUBLIC>
	parmw  WidthBytes	;The bitmap width
	parmw  CellHeight	;The cell height
	parmw  XScale		;The horizontal scale factor
	parmw  YScale		;The vertical scale factor

	LocalD	iSrcDelta	;Distance to next byte in source scan line
	LocalD	iDstDelta	;Distance to next byte in dest scan line
	LocalD	pbDst		;Destination segment offset
	LocalD	pbSrc		;Source segment offset
	Localw	ScanBytes
	Localw	SaveWord

cBegin
	movzx	esi,si
	movzx	edi,di

	mov	pbSrc,esi
	mov	pbDst,edi

	;Calculate the distance between adjacent bytes on a scan line
	movzx	eax,CellHeight
	mov	iSrcDelta,eax
	mul	YScale
	mov	iDstDelta,eax
	cld

$FirstScan:
	mov	edx,pbDst	    ;dx always contains the des seg offset
	mov	esi,pbSrc	    ;si always points to the source
	mov	ax,WidthBytes
	mov	ScanBytes,ax

	;Execute a case statement on the horizontal scale factor
	mov	ax,XScale
	cmp	ax,1
	je	$HS1
	cmp	ax,2
	je	$HS2
	cmp	ax,3
	je	$HS3
	cmp	ax,4
	jne	$CASE5
	jmp	$HS4
$CASE5:
	jmp	$HS5

$HS1:
	mov	bx,YScale

$LOOP1:
	mov	al,[esi]
	mov	edi,edx
	movzx	ecx,bx	    ;cx = vertical scale factor
	rep	stos byte ptr [edi]

	add	edx,iDstDelta
	add	esi,iSrcDelta
	dec	ScanBytes
	jg	$LOOP1
	jmp	$NextScan

$HS2:
	;Process an entire horizontal scan line from the source
	mov	ah,[esi]     ;Get the byte to stretch

	;Compute the next destination byte
	shr	ax,1	    ;1	 Source bit 1
	sar	al,1	    ;2
	shr	ax,1	    ;3	 Source bit 2
	sar	al,1	    ;4
	shr	ax,1	    ;5	 Source bit 3
	sar	al,1	    ;6
	shr	ax,1	    ;7	 Source bit 4
	sar	al,1	    ;8
	mov	bl,al

	;Compute the next destination byte
	shr	ax,1	    ;1	 Source bit 5
	sar	al,1	    ;2
	shr	ax,1	    ;3	 Source bit 6
	sar	al,1	    ;4
	shr	ax,1	    ;5	 Source bit 7
	sar	al,1	    ;6
	shr	ax,1	    ;7	 Source bit 8
	sar	al,1	    ;8

	;Store the byte on the leftmost byte
	mov	edi,edx	    ;di = pbDst
	movzx	ecx,YScale
	rep	stos byte ptr [edi]

	;Store the rightmost byte
	add	edx,iDstDelta
	mov	edi,edx	    ;di = pbDst + iDstDelta
	movzx	ecx,YScale
	mov	al,bl
	rep	stos byte ptr [edi]

	add	edx,iDstDelta
	add	esi,iSrcDelta
	dec	ScanBytes
	jg	$HS2
	jmp	$NextScan

$HS3:
	;Process an entire horizontal scan line from the source

	mov	ah,[esi]     ;Get the byte to stretch

	;Compute the byte on the right (third column )
	shr	ax,1	    ;1	 Source bit 1
	sar	al,1	    ;2
	sar	al,1	    ;3
	shr	ax,1	    ;4	 Source bit 2
	sar	al,1	    ;5
	sar	al,1	    ;6
	shr	ax,1	    ;7	 Source bit 3
	sar	al,1	    ;8
	mov	bl,al

	;Compute the middle byte
			    ;1	 Note bit 7 of al is already set
	shr	ax,1	    ;2	 Source bit 4
	sar	al,1	    ;3
	sar	al,1	    ;4
	shr	ax,1	    ;5	 Source bit 5
	sar	al,1	    ;6
	sar	al,1	    ;7
	shr	ax,1	    ;8	 Source bit 6
	mov	bh,al

	;Compute the byte on in the left column
			    ;1	 Note bit 7 of al is already set
	sar	al,1	    ;2
	shr	ax,1	    ;3	 Source bit 7
	sar	al,1	    ;4
	sar	al,1	    ;5
	shr	ax,1	    ;6	 Source bit 8
	sar	al,1	    ;7
	sar	al,1	    ;8

	mov	edi,edx		;Store the leftmost byte
	movzx	ecx,YScale
	rep	stos byte ptr [edi]
	add	edx,iDstDelta	;Store the middle byte

	mov	edi,edx
	mov	al,bh
	movzx	ecx,YScale
	rep	stos byte ptr [edi]
	add	edx,iDstDelta	;Store the rightmost byte

	mov	edi,edx
	mov	al,bl
	movzx	ecx,YScale
	rep	stos byte ptr [edi]
	add	edx,iDstDelta

	add	esi,iSrcDelta
	dec	ScanBytes
	jg	$HS3
	jmp	$NextScan


$HS4:
	;Process an entire horizontal scan line from the source
	mov	ah,[esi]

	;Compute the byte on the right (fourth column )
	shr	ax,1	    ;1	 Source bit 1
	sar	al,1	    ;2
	sar	al,1	    ;3
	sar	al,1	    ;4
	shr	ax,1	    ;5	 Source bit 2
	sar	al,1	    ;6
	sar	al,1	    ;7
	sar	al,1	    ;8

	mov	bl,al

	shr	ax,1	    ;1	 Source bit 3
	sar	al,1	    ;2
	sar	al,1	    ;3
	sar	al,1	    ;4
	shr	ax,1	    ;5	 Source bit 4
	sar	al,1	    ;6
	sar	al,1	    ;7
	sar	al,1	    ;8

	mov	bh,al

	;Compute the byte in the left column
	shr	ax,1	    ;1	 Source bit 5
	sar	al,1	    ;2
	sar	al,1	    ;3
	sar	al,1	    ;4
	shr	ax,1	    ;5	 Source bit 6
	sar	al,1	    ;6
	sar	al,1	    ;7
	sar	al,1	    ;8

	mov	ch,al

	shr	ax,1	    ;1	 Source bit 7
	sar	al,1	    ;2
	sar	al,1	    ;3
	sar	al,1	    ;4
	shr	ax,1	    ;5	 Source bit 8
	sar	al,1	    ;6
	sar	al,1	    ;7
	sar	al,1	    ;8

	mov	ah,ch
;al = byte1,  ah = byte2,  bh = byte3,	bl = byte4

	mov	edi,edx
	movzx	ecx,YScale
	rep	stos byte ptr [edi]
	add	edx,iDstDelta

	mov	edi,edx
	mov	al,ah
	movzx	ecx,YScale
	rep	stos byte ptr [edi]
	add	edx,iDstDelta

	mov	edi,edx
	mov	al,bh
	movzx	ecx,YScale
	rep	stos byte ptr [edi]
	add	edx,iDstDelta

	mov	edi,edx
	mov	al,bl
	movzx	ecx,YScale
	rep	stos byte ptr [edi]
	add	edx,iDstDelta

	add	esi,iSrcDelta
	dec	ScanBytes
	jg	$HS4
	jmp	$NextScan

$HS5:
	;Process an entire horizontal scan line from the source
	mov	ah,[esi]

	shr	ax,1	    ;1	 Source bit 1
	sar	al,1	    ;2
	sar	al,1	    ;3
	sar	al,1	    ;4
	sar	al,1	    ;5
	shr	ax,1	    ;6	 Source bit 2
	sar	al,1	    ;7
	sar	al,1	    ;8

	mov	bl,al

			    ;two bits are already shifted in by default
	shr	ax,1	    ;3	 Source bit 3
	sar	al,1	    ;4
	sar	al,1	    ;5
	sar	al,1	    ;6
	sar	al,1	    ;7
	shr	ax,1	    ;8	 Source bit 4


	mov	bh,al
	mov	SaveWord,bx

			    ;one bit is already shifted in by default
	sar	al,1	    ;2
	sar	al,1	    ;3
	sar	al,1	    ;4

	shr	ax,1	    ;5	 Source bit 5
	sar	al,1	    ;6
	sar	al,1	    ;7
	sar	al,1	    ;8

	mov	bl,al
			    ;one bit is set by default
	shr	ax,1	    ;2	 Source bit 6
	sar	al,1	    ;3
	sar	al,1	    ;4
	sar	al,1	    ;5
	sar	al,1	    ;6
	shr	ax,1	    ;7	 Source bit 7
	sar	al,1	    ;8

	mov	bh,al
			    ;2	two bits are set by default
	sar	al,1	    ;3
	shr	ax,1	    ;4	 Source bit 8
	sar	al,1	    ;5
	sar	al,1	    ;6
	sar	al,1	    ;7
	sar	al,1	    ;8

;al = byte1, bh = byte2, bl = byte3, SaveWord.h = byte4, SaveWord.l = byte5

	mov	edi,edx
	movzx	ecx,YScale
	rep	stos byte ptr [edi]	; byte1
	add	edx,iDstDelta

	mov	edi,edx
	mov	al,bh
	movzx	ecx,YScale
	rep	stos byte ptr [edi]	;byte 2
	add	edx,iDstDelta

	mov	edi,edx
	mov	al,bl
	movzx	ecx,YScale
	rep	stos byte ptr [edi]	;byte 3
	add	edx,iDstDelta

	mov	bx,SaveWord

	mov	edi,edx
	mov	al,bh
	movzx	ecx,YScale
	rep	stos byte ptr [edi]	;byte 4
	add	edx,iDstDelta

	mov	edi,edx
	mov	al,bl
	movzx	ecx,YScale
	rep	stos byte ptr [edi]	;byte 5
	add	edx,iDstDelta

	add	esi,iSrcDelta
	dec	ScanBytes

	jg	$HS5JMP
	jmp	$NextScan

$HS5JMP:
	jmp	$HS5

$NextScan:
	dec	CellHeight	;Is this the last scan line?
	jle	$EXIT		;Jump if so

	inc	pbSrc		;Bump the source ptr to next scan line

	movzx	eax,YScale
	add	pbDst,eax	;Bump the destination ptr to next scan line
	jmp	$FirstScan

$EXIT:
cEnd



;--------------------------Public-Routine-------------------------------;
; ScaleBigFont
;
; Entry:	
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	ScaleBigFont,<FAR,PUBLIC>,<si,di,ds>

	ParmW	proto_sel
	ParmW	synth_sel
	ParmW	HorzScale
	ParmW	VertScale

	LocalW	cySynthGlyph
	LocalW	DefCharWidth
	LocalD	DefCharOff
	LocalD	NewDefCharOff
	LocalW	HeightXScale
	LocalW	bFirstDefault
	LocalW	nNumGlyphs

cBegin
	xor	si,si
	xor	di,di

	mov	ds,proto_sel
	mov	es,synth_sel

	mov	es:[di].fhVersion,0300h
	
	xor	cx,cx
	mov	cl,[si].fhLastChar
	sub	cl,[si].fhFirstChar
	inc	cx
	inc	cx			; number of glyphs to process
	mov	nNumGlyphs,cx

; copy the face name.  we do this here so that we don't have to 
; shove it past the bits, which may put us over 64K...  if it is 
; not already there, we will move the name to be BEFORE the bits, 
; so it remains <64K boundary; this involves extra adjustment to 
; the offset table.

	mov	ax,[di].ffhHeader.fhFace.lo	; offset in prototype
	mov	si,ax			; DS:SI --> where facename is

	cmp	ax,[di].ffhBitsOffset.lo
	jb	face_name_before_bits

	mov	ax,fsCharOffset		; ES:AX --> synth char offset table

	mov	cx,nNumGlyphs		
	shl	cx,1
	add	ax,cx
	shl	cx,1
	add	ax,cx			; skip over table (6 byte entries)

face_name_before_bits:
	xor	cx,cx			; assume no face name offset for bits
	mov	es:[di].ffhHeader.fhFace.lo,ax	; offset in new font
	mov	di,ax			; ES:DI --> where facename goes

copy_face_name_loop:
	lodsb
	stosb
	or	al,al
	jnz	copy_face_name_loop

	cmp	di,es:[0].ffhBitsOffset.lo
	jb	face_name_copied	; did not impinge on bits

	inc	di
	and	di,0FFFEh		; word-align bits

	mov	cx,di
	sub	cx,es:[0].ffhBitsOffset.lo	; how far over we shifted
	mov	es:[0].ffhBitsOffset.lo,di

; CX = offset from prototype position of the bits

face_name_copied:
	xor	si,si			; restore to start of font
	mov	ax,[si].ffhHeader.fhPixHeight	; height of a glyph
	mul	VertScale

	mul	HorzScale
	mov	HeightXScale,ax

	xor	bx,bx
	mov	bl,[si].fhDefaultChar

	add	si,fsCharOffset		; DS:SI --> proto char offset table
	mov	di,fsCharOffset		; ES:II --> synth char offset table

	shl	bx,1
	mov	ax,bx
	shl	bx,1
	add	bx,ax			; 6 bytes per character

	add	bx,si			; DS:BX --> default char entry

; when tracking the default character and a single offset, we also
; want to make sure that the width matches before we conclude we
; have found a default character.  this is necessary in cases where
; the width is 0.  in that situation, the character following a default 
; character will have the same offset, though it need not be a
; default character.
	mov	ax,[bx][4]
	mov	DefCharOff.hi,ax
	mov	ax,[bx][2]
	mov	DefCharOff.lo,ax	; offset of default char
	mov	ax,[bx]
	mov	DefCharWidth,ax		; width of the default
	mov	bFirstDefault,0

	mov	bx,[si][2]		; first character offset
	add	bx,cx			; add new offset caused by face name copy

	mov	cx,[si][4]		; first character offset

;!!!! how about doing a byte multiply for the width?
re_offset_loop:
	lodsw				; AX = pixel width of glyph
	push	ax

	lodsw				; AX = offset of glyph
	mov	dx,ax
	lodsw
	cmp	ax,DefCharOff.hi	; is this a default char?
	pop	ax			; restore width
	jne	not_default_char

	cmp	dx,DefCharOff.lo	; is this a default char?
	jne	not_default_char

	cmp	ax,DefCharWidth		; really make sure it's default
	jne	not_default_char	;   0-width would overlap offsets

	cmp	bFirstDefault,0		; first occurence of default char?
	jz	first_time_default_char	; no.  just set new offset

	mul	HorzScale
	stosw				; newly scaled width
	mov	ax,NewDefCharOff.lo	; use new offset of def char
	stosw
	mov	ax,NewDefCharOff.hi
	stosw
	jmps	end_of_re_offset_loop

first_time_default_char:
	mov	bFirstDefault,1		; done the first default char
	mov	NewDefCharOff.lo,bx
	mov	NewDefCharOff.hi,cx

not_default_char:
	push	ax
	
	mul	HorzScale
	stosw				; new width

	mov	ax,bx
	stosw				; new low word of offset

	mov	ax,cx
	stosw				; new hi word of offset

	pop	ax			; char's proto width

	add	ax,7
	shr	ax,1
	shr	ax,1
	shr	ax,1

	mul	HeightXScale
	add	bx,ax			; offset of next glyph
	adc	cx,dx

end_of_re_offset_loop:
	dec	nNumGlyphs
	jg	re_offset_loop		; go on to next glyph

; now bloat the bits

	xor	si,si			; DS:SI --> prototype physical font

	push	[si].ffhHeader.fhWidthBytes
	push	[si].ffhHeader.fhPixHeight
	push	HorzScale
	push	VertScale

	mov	di,es:[si].ffhBitsOffset.lo	; ES:DI --> new bitmap
	mov	si,[si].ffhBitsOffset.lo	; DS:SI --> prototype bitmap


	cCall	Bloat7

cEnd
sEnd nres

end
