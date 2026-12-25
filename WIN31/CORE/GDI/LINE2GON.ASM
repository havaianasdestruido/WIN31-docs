	Title	Polyline To Polygon
	%out	line2gon
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: line2gon.asm
;
; Polyline to polygon.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Both procedures in this module are called by WIDELINE.C.
; They are used in the conversion of polylines to polygons used
; to create the widelines.
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gditype.inc
	include gdisim.inc
	.list

MAX	equ	16			;Number of points in the cap
					; and the number of directions



createSeg _OUTMAN,nres,byte,public,CODE
sBegin	nres
assumes cs,nres

;----------------------------------------------------------------------------
;
;	    M A C R O	D E F I N I T I O N S
;
;----------------------------------------------------------------------------

PointPlusDirToFront macro
	local	aa,bb

	cmp	di,back 	; if back <= front then increment errcount
	jb	aa		; and do nothing else.
	inc	errcount
	jmp	short bb
aa:
	mov	ax,x		; calculate the next point to be added to
	add	ax,[bx][si]  ; the front of the polygon by starting with
	stosw			; the current point and adding an offset to
	mov	ax,y		; it, which depends on the index [BX] value
	add	ax,2[bx][si] ; passed in.
	stosw
bb:
endm


PointPlusDirToBack macro
	local	aa,bb

	cmp	di,front	; if back <= front then increment errcount
	ja	aa		; and do nothing else.
	inc	errcount
	jmp	short bb
aa:
	mov	ax,y		; calculate the next point to be added to
	add	ax,2[bx][si] ; the front of the polygon by starting with
	stosw			; the current point and adding an offset to
	mov	ax,x		; it, which depends on the index [BX] value
	add	ax,[bx][si]  ; passed in.
	stosw
bb:
endm

;----------------------------------------------------------------------------
;
;	    E N D   O F   M A C R O   D E F I N I T I O N S
;
;----------------------------------------------------------------------------


;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL PolylineToPolygon(POINT *,INTEGER,INTEGER *,INTEGER,INTEGER *)
; POINT *   pPolyLine;
; INTEGER   count;
; INTEGER * pPolygon;
; INTEGER   bytesize;
; INTEGER * pCap;
;
; Given a polyline points in the polyline buffer, calculates the
; corresponding polygon points for conversion to a wideline and
; stores the points in the polygon buffer.  Returns the number of
; polygon points in AX.
;
; Entry: per parameters.
;
; Returns:  AX = number of polygon points if OK.
;	    AX < 0 = number of polygon points with error.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 13:57:24	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	PolylineToPolygon,<NEAR,PUBLIC>,<si,di,ds>

	parmd	lpCapAndLine
	parmd	pPolygon	;short pointer to polygon buffer
	parmw	pgCount        ;number of points in the polyline
	parmw	bytesize	;size of polygon buffer
				; this structure must be on stack
	localw	pPolyline
	localw	front
	localw	back
	localw	firstback
	localw	x
	localw	y
	localw	errcount	; if there is an error this will
				; be the number of points more space
				; that was needed.
cBegin
	lds	ax,lpCapAndLine
	add	ax,cal_line
	mov	pPolyline,ax

	xor	ax,ax
	mov	errcount,ax	; set errcount = 0.

; get pointers to front and back of the polygon buffer.

	les	ax,pPolygon
	mov	front,ax	; front = pPolygon.
	add	ax,bytesize
	dec	ax
	dec	ax
	mov	back,ax 	; back = pPolygon + bytesize - 2.
	mov	firstback,ax

	mov	si,off_lpCapAndLine
	mov	dh,-1		;use illegal dirout to flag first point
	jmp	short NextPoint

AllDone:
; calculate how much wasted space there is between the front and back.
; then move the back information up next to the front information.

	mov	si,back
	mov	di,front
	mov	cx,firstback
	sub	cx,si		; see how much stuff was added to back.
	shr	cx,1		; convert to word count.
	inc	si
	inc	si

	mov	ds,seg_pPolygon
	rep	movsw			; move back up next to front.
	mov	ds,seg_lpCapAndLine	; now restore ds

DeterminePolygonCount:
	mov	ax,off_pPolygon
	sub	ax,di
	neg	ax		; get length of polygon buffer in bytes.
	shr	ax,1		; convert to word count.
	shr	ax,1		; convert to point count.
	dec	ax		; fix for extra point error.

	mov	bx,errcount
	or	bx,bx		; done if errcount = 0.
	je	exitPolylineToPolygon
	neg	ax		; make AX negative.
	sub	ax,bx		; account for error points.

exitPolylineToPolygon:

cEnd

LastPoint:
; when we reach this point we have reached the last point in the
; polyline buffer.  since there is no next point to calculate the
; direction out from, simply set it to -dirin (this means the opposite
; side of the circle from the table).

	mov	dh,dl
	add	dh,MAX/2
	and	dh,MAX-1
	jmp	PutCap

NextPoint:
	cmp	pgCount,0
	jz	AllDone 	; we are done. (before doing extra lodsw's)

	mov	dl,dh		; new dirin = previous dirout.
	mov	di,si		; save pCap.

; go get the next point from the polyline buffer.

	lds	si,lpCapAndLine
	add	si,cal_line
	mov	si,pPolyline
	lodsw			; get the x coordinate.
	mov	x,ax
	mov	cx,ax		; CX = x coordinate.
	lodsw			; get the y coordinate.
	mov	y,ax

	mov	pPolyline,si	; pointer is incremented for next time.
	dec	pgCount 	  ; decrement polyline point counter.
	jz	LastPoint	; if count = 0 we are on the last point.

; calculate the direction out of the next point.  this direction will be one
; of sixteen possible directions from a table.	the index into this table
; is what is calculated below.	it depends on the signs of deltax and deltay,
; and the relative sizes of deltax and deltay.

CalculateDirOut:
        mov     dh,7            ; DH is where we will build the index value.
	mov	bx,ax		; save the current y coordinate.
	lodsw			; get the next x coordinate.
	sub	cx,ax		; CX = -(deltax).
	neg	cx		; CX = deltax.
	jge	bit1set
        xor     dh,1111b        ; if it was negative, set the bits and
	neg	cx		; make it positive.

bit1set:
	lodsw			; get the next y coordinate.
	sub	ax,bx		; AX = deltay;
        jge     bit2set
	xor	dh,0111b	; if it was negative, set the bits and
	neg	ax		; make it positive.

bit2set:
        cmp     ax,cx
        jge     bit3set
	xor	dh,0011b	; if (2 * deltay) < deltax, set the bits, and
	xchg	ax,cx		; swap deltax and 2*deltay.

bit3set:
	shr	ax,1		; divide AX by 2.
        cmp     ax,cx
        jge     bit4set
	xor	dh,0001b	; if AX < CX then set last bit.

bit4set:
	or	dl,dl		; see if we are on the first point.
	jge	PutCap		; jump if not.
	mov	dl,dh		; if we are on the first point then
	add	dl,MAX/2	; set dirin = -dirout (this means opposite
	and	dl,MAX-1	; side of the circle in the table).


;----------------------------------------------------------------------------
;
;	Put Cap for Current Point into Polygon buffer
;
;		dl  =	dirIn
;		dh  =	dirOut
;		si  ->	pCap
;
;		x, y =	current point
;
;----------------------------------------------------------------------------

PutCap:
; find the difference between the direction in and the direction out.
; from this difference we can determine whether we are making a right
; or a left turn.

       ;mov	si,off_lpCapAndLine	    ; restore pCap.
	mov	si,di		; restore pCap.
	xor	bh,bh		; clear high bytes for word values later.
	xor	ch,ch

	mov	cl,dh
	sub	cl,dl		; CL = dirout - dirin.
	add	cl,MAX
	and	cl,MAX-1	; CL = -CL (opposite side of circle).
	cmp	cl,MAX/2
	jle	RightTurn	; if <= MAX/2 making a right turn.
	jmp	LeftTurn	; else making a left turn.

RightTurn:
	cld			; start adding to front of polygon buffer.
	mov	di,front
	mov	bl,dl		; BX = direction index.
	shl	bx,1		; convert to point ptr.
	shl	bx,1
	inc	cx		; increment circle point counter.

; for each of the points we will add it to the front of the polygon
; buffer.  then calculate the index value to the next point, and loop
; back to the add the next point to the buffer.

RightCap:
	PointPlusDirToFront	; go add point to front of buffer.
	add	bx,4
	and	bx,(MAX-1)*4	; point to next index value.
	loop	RightCap	; go do it again.

	mov	front,di	; store the new front of buffer value.

	std
	mov	di,back 	; point to back of polygon buffer.
	mov	bl,dl		; get dirin index value.
	add	bl,MAX/2
	and	bl,MAX-1	; BL = -dirin (opposite side of circle).
;	cmp	bl,dh		; if line is straight back we don't need
;	je	on1		; either of the back points.
	shl	bx,1
	shl	bx,1		; convert to point pointer.
	PointPlusDirToBack	; go add point to back of buffer.
	cmp	dl,dh		; if line continues straight on we only
	je	on1		; need the first of the back points.

	mov	bl,dh		; get dirout index value.
	add	bl,MAX/2
	and	bl,MAX-1	; BL = -dirout (opposite side of circle).
	shl	bx,1
	shl	bx,1		; convert to point pointer.
	PointPlusDirToBack	; go add point to back of buffer.

on1:
	mov	back,di 	; store the new back of buffer value.
	cld			; clear this baby before we cause trouble
	jmp	NextPoint	; go get the next polyline point.

LeftTurn:
	cld
	mov	di,front	; start adding to front of polygon buffer.

	mov	bl,dl		; get dirin index value.
	shl	bx,1
	shl	bx,1		; convert to point pointer.
	PointPlusDirToFront	; go add point to front of polygon buffer.

	mov	bl,dh		; get dirout index value.
	shl	bx,1
	shl	bx,1		; convert to point pointer.
	PointPlusDirToFront	; go add point to front of polygon buffer.

	mov	front,di	; store new front of buffer value.

	std
	mov	di,back 	; will be adding points to back of buffer.
	neg	cx		; Count was too big so negate it mod MAX.
	and	cx,MAX-1
				; get dirin index value.
	mov	bl,dl
	add	bl,MAX/2
	and	bl,MAX-1	; BL = -dirin (opposite side of circle).
	shl	bx,1
	shl	bx,1		; convert to point pointer.
	inc	cx		; increment circle point counter.

; for each of the points we will add it to the back of the polygon
; buffer.  then calculate the index value to the next point, and loop
; back to the add the next point to the buffer.

LeftCap:
	PointPlusDirToBack	; go add point to back of polygon buffer.
	sub	bx,4
	and	bx,(MAX-1)*4	; point to next index value.
	loop	LeftCap 	; go do the next point.

	mov	back,di 	; store new back buffer value.
	cld			; clear this baby before we cause trouble
	jmp	NextPoint	; go do next polyline point.

sEnd	nres
end
