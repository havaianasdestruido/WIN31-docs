	.xlist
	include cmacros.inc
        include gditype.inc
	.list



createSeg _FONTSYNTH,nres,byte,public,CODE
sBegin  nres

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


cProc	Bloat,<NEAR,PUBLIC>
	parmw  WidthBytes	;The bitmap width
	parmw  PixHeight	;The cell height
	parmw  XScale		;The horizontal scale factor
	parmw  YScale		;The vertical scale factor

	Localw	iSrcDelta	;Distance to next byte in source scan line
	Localw	iDstDelta	;Distance to next byte in dest scan line
	Localw	pbDst		;Destination segment offset
	Localw	pbSrc		;Source segment offset
	Localw	ScanBytes
	Localw	SaveWord

cBegin
	mov	pbSrc,si
	mov	pbDst,di

	;Calculate the distance between adjacent bytes on a scan line
	mov	ax,PixHeight
	mov	iSrcDelta,ax
	mul	YScale
	mov	iDstDelta,ax
	cld

$FirstScan:
	mov	dx,pbDst	    ;dx always contains the des seg offset
	mov	si,pbSrc	    ;si always points to the source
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
	mov	al,[si]
	mov	di,dx
	mov	cx,bx	    ;cx = vertical scale factor
	rep	stosb

	add	dx,iDstDelta
	add	si,iSrcDelta
	dec	ScanBytes
	jg	$LOOP1
	jmp	$NextScan

$HS2:
	;Process an entire horizontal scan line from the source
	mov	ah,[si]     ;Get the byte to stretch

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
	mov	di,dx	    ;di = pbDst
	mov	cx,YScale
	rep	stosb

	;Store the rightmost byte
	add	dx,iDstDelta
	mov	di,dx	    ;di = pbDst + iDstDelta
	mov	cx,YScale
	mov	al,bl
	rep	stosb

	add	dx,iDstDelta
	add	si,iSrcDelta
	dec	ScanBytes
	jg	$HS2
	jmp	$NextScan

$HS3:
	;Process an entire horizontal scan line from the source

	mov	ah,[si]     ;Get the byte to stretch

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

	mov	di,dx		;Store the leftmost byte
	mov	cx,YScale
	rep	stosb
	add	dx,iDstDelta	;Store the middle byte

	mov	di,dx
	mov	al,bh
	mov	cx,YScale
	rep	stosb
	add	dx,iDstDelta	;Store the rightmost byte

	mov	di,dx
	mov	al,bl
	mov	cx,YScale
	rep	stosb
	add	dx,iDstDelta

	add	si,iSrcDelta
	dec	ScanBytes
	jg	$HS3
	jmp	$NextScan


$HS4:
	;Process an entire horizontal scan line from the source
	mov	ah,[si]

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

	mov	di,dx
	mov	cx,YScale
	rep	stosb
	add	dx,iDstDelta

	mov	di,dx
	mov	al,ah
	mov	cx,YScale
	rep	stosb
	add	dx,iDstDelta

	mov	di,dx
	mov	al,bh
	mov	cx,YScale
	rep	stosb
	add	dx,iDstDelta

	mov	di,dx
	mov	al,bl
	mov	cx,YScale
	rep	stosb
	add	dx,iDstDelta

	add	si,iSrcDelta
	dec	ScanBytes
	jg	$HS4
	jmp	$NextScan

$HS5:
	;Process an entire horizontal scan line from the source
	mov	ah,[si]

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

	mov	di,dx
	mov	cx,YScale
	rep	stosb		    ;byte 1
	add	dx,iDstDelta

	mov	di,dx
	mov	al,bh
	mov	cx,YScale
	rep	stosb		    ;byte 2
	add	dx,iDstDelta

	mov	di,dx
	mov	al,bl
	mov	cx,YScale
	rep	stosb		    ;byte 3
	add	dx,iDstDelta

	mov	bx,SaveWord

	mov	di,dx
	mov	al,bh
	mov	cx,YScale
	rep	stosb		    ;byte 4
	add	dx,iDstDelta

	mov	di,dx
	mov	al,bl
	mov	cx,YScale
	rep	stosb		    ;byte 5
	add	dx,iDstDelta

	add	si,iSrcDelta
	dec	ScanBytes

	jg	$HS5JMP
	jmp	$NextScan

$HS5JMP:
	jmp	$HS5

$NextScan:
	dec	PixHeight	;Is this the last scan line?
	jle	$EXIT		;Jump if so

	inc	pbSrc		;Bump the source ptr to next scan line
	mov	ax,pbDst	;Bump the destination ptr to next scan line
	add	ax,YScale
	mov	pbDst,ax
	jmp	$FirstScan


$EXIT:
cEnd


sEnd
end
