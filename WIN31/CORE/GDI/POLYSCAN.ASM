	title	polyscan

;----------------------------Module-Header------------------------------;
;
; Module Name: polyscan.asm
;
; Routines to work with polygon walls.
; This module contains two sorting methods: Heapsort and Insertion sort.  To
; use Heapsoft, uncomment the USE_HEAPSORT equate.  Do similar to use insertion
; sort.
;
; Routines:
; void NEAR SiftUpCols	(LPXNUM rgw, INTEGER iw, INTEGER iwN);
; void NEAR PolySort	(LPXNUM rgw, WORD iwMAC, WORD iwSize, WORD iwPos);
; void NEAR UnWind	(LPXNUM List, WORD iwMac);
; WORD NEAR CountWalls	(LPPOLY lpPoly, WORD cPoints);
; WORD NEAR InitWalls	(LPPOLY lpPoly, LPXNUM rgWall, WORD cWallMac,
;		      	 WORD iStart, WORD cPoints, WORD lastWallNum);
; void NEAR InitWallPrev(LPWALL lpWall, LPPOLY lpPoly, WORD iStart);
; BOOL NEAR PolyScanConvert(HDC hDC, LPPOLY lpPoly, LPINT lpNumPoints,
;			    WORD Mode, WORD PFlags, RECT rcBRect,
;			    WORD HatchStyle, DWORD BrushSize, parmD lpSimData);
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; History:
;  August 5, 1991  -by-  Murray Sargent III [v-murrs]
;	moved region references to separate heap segment (RGNDATA)
;	added this comment block, etc.
;
;-----------------------------------------------------------------------;

	page	,132
	.xlist
	include	cmacros.inc
	include	gdimacro.inc
	include	gditype.inc
	include gdisim.inc
	include	gdipen.inc
	include	gdibrush.inc
	include	gdidc.inc
	include	gdirgn.inc
	include	gdimisc.h
	include	gdiinfo.inc
	include	gdiobj.inc
	include	gdixform.inc
	include	gdiout.inc
	.list

	externNP SetupDDA

	externFP DeleteObject
	externFP DoneVector
	externFP GetVectorPen
	externFP GlobalAlloc
	externFP GlobalFree
	externFP GlobalLock
	externFP GlobalUnlock
	externFP InitVector
	externFP ScanOut
	externFP SelectObject

        ifdef    DEBUG
        externFP GetCurrentTask
        endif

createSeg _POLYGON,nres,byte,public,CODE
sBegin nres

	assumes	cs,nres
	assumes	ds,nothing
	assumes	es,nothing

  USE_INSERTIONSORT	equ	1
; USE_HEAPSORT		equ	1

; This code assumes that the size of the structure is even.  
; Have the Assembler check this for us:

	.errnz	((SIZE WALL) AND 01h)

	ifdef USE_HEAPSORT

;***************************Public*Routine************************************
;
; void NEAR SiftUpCols(LPXNUM rgw, INTEGER iw, INTEGER iwN)
;
;*********************** C code for SiftUpCols *****************************
;
; void NEAR SiftUpCols(LPXNUM rgw, INTEGER iw, INTEGER iwN)
; {
;	XNUM wCopy;
;	LPXNUM pJ,pJ1,pW1,pN;
;
;	pW1 = rgw + iw - 1;
;	pN = rgw + iwN;
;	wCopy = *pW1;
; Loop:
;	pJ = (pW1 + 1) * 2 - rgw;
;	pJ1 = pJ - 1;
;	if (pJ > pN) goto siftend;
;      	if (pJ == pN) goto siftcmp;
;      	if (pJ->X > pJ1->X) 
;      		++pJ1;
;
; siftcmp:
;      	if (pJ1->X > wCopy.X) {
;      		*pW1 = *pJ1;			// copy structure
;		pW1 = pJ1;
;      		goto Loop;
;	}
; siftend:
;	*pW1 = wCopy;				// copy structure
; }
;*********************** C code for SiftUpCols *****************************~

cProc	SiftUpCols,<NEAR,PUBLIC>,<si,di>
	parmD	rgw
	parmW	iw
	parmW	iwN
	parmW	iwSize

	localV	wCopy,%(size XNUM)
cBegin
	lds	bx, rgw
	mov	ax, iwN			; iwN ~ pN
	mul	iwSize			; pN = rgw + iwN
	add	ax, bx			;
	mov	iwN, ax			;
	mov	ax, iw			; di ~ pW1
	dec	ax			;
	mul	iwSize			;
	add	ax, bx			; pW1 = rgw + iw - 1
	mov	si, ax			; (keep pW1 in si for a moment)
	mov	dx, ss			; es:di = wCopy
	mov	es, dx			;
	lea	di, word ptr wCopy	;
	mov	cx, iwSize		; wCopy = *pW1
	shr	cx, 1			;
	rep	movsw			;
	mov	di, ax			; di ~ pW1, like it should be
	mov	ax, ds			; es = ds
	mov	es, ax			;

siftloop:
	mov	si, di			; si ~ pJ
	add	si, iwSize		; pJ = (pW1 + 1) * 2 - rgw
	shl	si, 1			;
	sub	si, (rgw).lo		;
	mov	bx, si			; bx ~ pJ1
	sub	bx, iwSize		; pJ1 = pJ - 1
	cmp	si, iwN			; if (pJ > pN)
	ja	siftend			;    goto siftend
	je	siftcmp			; if (pJ == pN) goto siftcmp
	mov	ax, [si]
	cmp	ax, [bx]		; if (pJ->x <= pJ1->x)
	jle	siftcmp			;    goto siftcmp
	add	bx, iwSize		; ++pJ1

siftcmp:
	mov	ax, [bx]
	cmp	ax, word ptr wCopy	; if (pJ1->x <= wCopy.x)
	jle	siftend			;    goto siftend
	mov	si, bx			; *pW1 = *pJ1
	mov	cx, iwSize		;
	shr	cx, 1			;
	rep	movsw			;
	mov	di, bx			; pW1 = pJ1
	jmps	siftloop		; goto loop

siftend:
	push	ds			; save it!
	mov	ax, ss			; ds:si = wCopy
	mov	ds, ax			;
	lea	si, word ptr wCopy	;
					; es:di already equals pW1
	mov	cx, iwSize		; *pW1 = wCopy
	shr	cx, 1			;
	rep	movsw			;
	pop	ds			; restore it!
cEnd


;***************************Public*Routine************************************
;
; NEAR PolySort(LPXNUM rgw, WORD iwMAC, WORD iwSize)
;
;*****************************************************************************

cProc	PolySort,<NEAR,PUBLIC>,<ds,si,di>
	parmD	rgw
	parmW	iwMac
	parmW	iwSize
cBegin
	mov	si, iwMac
	shr	si, 1
phs10:
	cmp	si, 2
	jb	phs20
	cCall	SiftUpCols,<rgw, si, iwMac, iwSize>
	dec	si
	jmps	phs10

phs20:
	cmp	iwMac, 2
	jb	phsend
	lds	si, rgw
	mov	di, iwMac
	mov	ax, iwSize
	mul	di
	sub	ax, iwSize
	mov	bx, ax

phs30:
	mov	ax, 1
	push	bx
	cCall	SiftUpCols,<rgw, ax, di, iwSize>
	pop	bx
	mov	cx, iwSize
	shr	cx, 1
phs40:
	mov	ax, [si]
	xchg	ax, [si+bx]
	mov	[si], ax
	inc	si
	inc	si
	loop	phs40
	sub	si, iwSize
	sub	bx, iwSize
	dec	di
	cmp	di, 2
	jae	phs30

phsend:
cEnd
    	endif

	ifdef USE_INSERTIONSORT
		 
;***************************Public*Routine************************************
;
; NEAR PolySort(LPXNUM rgw, WORD iwMAC, WORD iwSize)
;
;*********************** C code for PolySort *****************************
;
; NEAR PolySort(LPXNUM rgw, WORD iwMAC, WORD iwSize, WORD iwPos)
; {
;	for (i = 1; i < N; ++i) {
;		v = a[i]; j = i;
;		while (j > 0 && a[j-1].X > v.X) {
;			a[j] = a[j-1];
;			--j;
;		}
;		a[j] = v;
;	}
;*********************** C code for PolySort *************************~

cProc	PolySort,<NEAR,PUBLIC>,<ds,si,di>
	parmD	rgw
	parmW	iwMac
	parmW	iwSize
	parmW	iwPos

	localW	iwSizeW
	localV	TmpWall,%(size WALL)
cBegin
	cmp	iwMac,1
	jle	phsend
	mov	ax, iwMac		; get pointer to end of buffer
	mov	bx, iwSize		; save multiplier in a register
	mul	bx			;
	les	dx, rgw			;
	add	dx, ax			;
	lds	bx, rgw			; bx ~ a[i]
	mov	ax, iwSize		; we'll be needing this...
	add	bx, ax			;
	shr	ax, 1			; convert iwSize to words
	mov	iwSizeW, ax		;

	; save the contents of the placeholder
	mov	cx, ax			; get the count while it's in register
	push	es			; save es
	mov	ax, ss			; point es:di to TmpWall
	mov	es, ax
	lea	di, TmpWall
	mov	si, dx			; point ds:si to placeholder
	rep	movsw			; transfer to temp location
	pop	es			; restore es

i_loop:
	cmp	bx, dx			; if (i == N)
	je	i_endloop		;    goto done_sort
	mov	di, dx			; copy a[i] into v
	mov	si, bx			;
	mov	cx, iwSizeW		;
	rep	movsw			;
	mov	di, bx			; j = i
	mov	si, bx			;
	sub	si, iwSize		;
	push	bx			; save loop variable
	mov	bx, iwPos		; bx ~ offset of key
	mov	ax, [di+bx]		;  (keep the key in ax)

j_loop:
	cmp	di, (rgw).lo		; if (j == 0)
	je	j_endloop		;    goto j_endloop
	cmp	[si+bx], ax		; if (a[j-1].X <= v.X)
	jle	j_endloop		;    goto j_endloop
	mov	cx, iwSizeW		; a[j] = a[j-1]
	rep	movsw			;       	
	sub	si, iwSize		; get si back where it belongs
	mov	di, si			; --j (Move a[j] and a[j-1] pointers)
	sub	si, iwSize		;
	jmps	j_loop			; continue at top of while loop

j_endloop:
	mov	si, dx			; point to v
	mov	cx, iwSizeW		; copy v to a[j]
	rep	movsw			;
	pop	bx			; restore loop variable
	add	bx, iwSize		; update loop variable
	jmps	i_loop			; continue at top of for loop

i_endloop:

	; put the placeholder contents back
	push	ds			; save ds
	mov	ax, ss			; point ds:si to TmpWall
	mov	ds, ax
	lea	si, TmpWall
	mov	di, dx			; point es:di to temp location
	mov	cx, iwSizeW
	rep	movsw			; copy it back
	pop	ds			; restore ds
phsend:
cEnd
	endif


;*************************Begin*Proc*Header******************************
;
; void NEAR UnWind(LPXNUM List, WORD iwMac)
;
; Converts an alternate mode scan list of X values to winding mode by
; removing the interior points.
;
; Linkage:
;
; Arguments:
;
; Returns:
;
; Error Returns:
;
; Side Effects:
;
; Calls:
;
; History:
;   New stuff was added to allow horizontal stretches of a wall within
;   the scan.  This is identified when two points in the scan have the same
;   Num field (==> same wall).  When this happens, one of two things is
;   possible: we either have an even or an odd count.  If even, then we
;   are at the start of an area to be filled in, so the second point can
;   be ignored.  Else (if odd), we are at the end of a filled region and
;   the first point can be ignored (the second pt becoming the endpoint).
;   to mark a point so that it will not be used, the Flag is set to 0.
;
;*************************End*Proc*Header********************************~

cProc	UnWind,<NEAR,PUBLIC>,<ds,si,di>
	parmD	List
	parmW	iwMac

	localW	HorizEnd
	localW	OldCount
cBegin
	lds	si, List		; si ~ List[i]
	xor	dx, dx			; dx ~ WindNum
	mov	ax, iwMac		; Point count to List[Count-1]
	dec	ax			;
	mov	bx, SIZE WALL		;
	mul	bx			;
	add	ax, si			;
	mov	iwMac, ax		;
	add	ax, SIZE WALL		; keep old count for inner loop
	mov	OldCount, ax		;

	; set all of the flags...
SetFlagLoop:
	mov	[si].UW_Flags, 1	; set the flag
	add	si, SIZE WALL		; move to next wall
	cmp	si, ax			; are we at end of buffer?
	jb	SetFlagLoop		; no, keep going
	lds	si, List		; get back pointer to beginning
	mov	cx, 0ffffh		; this constant is used constantly :-)

unwind_i_loop:
	cmp	si, iwMac		; if (i != Count - 1)
	jne	unwind10		; then okay
	jmp	unwind_i_endloop	; else goto i_endloop

unwind10:
	test	[si].UW_Flags, cx	; if (!List[i].Flags)
	jz	unwind_i_enditer	;    goto i_enditer
	mov	bx, si			; List[k] = List[i+1]
	add	bx, SIZE WALL		;
	mov	HorizEnd, 0		; HorizEnd = 0

unwind_k_loop:
	cmp	bx, OldCount		; if (k == Count)
	je	unwind_k_endloop	;    goto k_endloop
	test	HorizEnd, cx		; if (HorizEnd)
	jnz	unwind_k_endloop	;    goto k_endloop
	mov	ax, [si].iPtCur		; compare List[i].Num to List[k].Num
	cmp	ax, [bx].iPtCur		;
	jne	unwind_k_enditer	; if not equal do next iteration
	mov	HorizEnd, bx		; otherwise, save endpoint

unwind_k_enditer:
	add	bx, SIZE WALL		; ++k
	jmp	short unwind_k_loop	; go back to top of loop

unwind_k_endloop:
	test	HorizEnd, cx		; did current point have a brother?
	jz	unwind_done_brother	; nope
	test	dx, cx			; is winding number zero?
	jnz	unwind_odd_brother	; nope, it's an odd point
	xchg	bx, HorizEnd		; get base address of endpoint
	mov	[bx].UW_Flags, 0	; clear the flags
	xchg	bx, HorizEnd		; get pointers back to normal
	jmp	short unwind_done_brother ; and move onward

unwind_odd_brother:
	mov	[si].UW_Flags, 0	; clear odd brother flags

unwind_done_brother:
	xor	ax, ax			; set auxilary flag to 0
	test	dx, cx			; is winding number zero?
	jnz	unwind_check_wall	; no
	not	ax			; set auxilliary flag

unwind_check_wall:
	test	[si].dir, UPWALL	; are we dealing with an UPWALL?
	jz	unwind_check_wall2	; no, see if it's a DOWNWALL
	inc	dx			; yes, increment winding number
	jmp	short unwind_done_check_wall ; and go on

unwind_check_wall2:
	test	[si].dir, DOWNWALL	; are we dealing with a DOWNWALL?
	jz	unwind_done_check_wall	; no, just continue
	dec	dx			; yes, decrement winding number

unwind_done_check_wall:
	or	ax, ax			; is auxilary flag set?
	jnz	unwind_i_enditer	; yes, keep the point
	test	dx, cx			; is winding number zero?
	jz	unwind_i_enditer	; yes, keep point
	mov	[si].UW_Flags, 0	; kill the point

unwind_i_enditer:
	add	si, SIZE WALL		; update loop variable
	jmp	unwind_i_loop		; and go to top of loop

unwind_i_endloop:
cEnd


;*************************Begin*Proc*Header******************************
;
; WORD NEAR CountWalls(LPPOLY lpPoly, WORD cPoints)
;
; CountWalls runs through a polygon structure and computes how many
; walls the given polygon contains.  This is used to figure out how
; much memory to allocate for the wall structures.
;
; Linkage:
;
; Arguments:
;
; Returns: ax = # walls counted
;
; Error Returns:
;
; Side Effects:
;
; Calls:
;
; History:
;
; 24-Apr-1989  -by-  Amit Chatterjee [amitc]
; If all the Y coordinates that are tested by this routine are equal, the 
; number of walls is not incremented from the initial value of 0, but in
; this case the number of walls is actually 1. To take care of this 
; situation, the direction flag in DH is tested before return. If it is 2
; then the number of walls is set to be 1 (Directions can only be 0 0r 1),
; 2 is an initializer to ensure that for the first point the direction
; will never match the previous direction.
;
;  19-Apr-1989   -by-  Amit Chatterjee [amitc]
;  'lpPoly' now points to a series of points rather than a POLY structure
;  and the number of points in the structure is explicily passed in.
;  This allows CounWalls to be called iteratively for each polygon in a 
;  PolyPolygon call.
;
;**************************End*Proc*Header********************************

	.errnz	polySize
	.errnz	(ycoord - 2)

cProc	CountWalls,<NEAR,PUBLIC>,<ds,si,di>
	parmD	lpPoly
	parmW	cPoints			; number of points to look at

cBegin
	lds	si, lpPoly
	mov	ax,cPoints		;      get the count from here
	cmp	ax, 1			; do we have more than a point?
	ja	CountWalls10		; yes, not trivial case
	mov	di, 1			; no, return 1 wall
	jmps	EndCountWalls		;

CountWalls10:
	mov	cx, ax			; get count in cx
	dec	cx			; and decrement since we did first pt.
	inc	si			; move si to first y coordinate
	inc	si			;
	xor	di, di			; Count = 0
	lodsw				; get y1
	mov	dh, 2			; olddir = 2

CountLoop:
	mov	bx, ax			; y1 = y2 
	jcxz	DoneCountLoop		; if nothing left exit loop
	inc	si			; get to next y point
	inc	si			;
	lodsw				; get y2 and bump points pointer
	cmp	ax, bx			; if (y2 <= y1)
	jle	CheckY2			;    check for y2 < y1
	xor	dl, dl			; dir = FALSE
	jmps	DoneCheckY		; get out of this section

CheckY2:
	je	CountWallsIter		; if y1 == y2 go to next iteration
	mov	dl, 1			; dir = TRUE

DoneCheckY:
	cmp	dl, dh			; is olddir == dir?
	je	CountWallsSameDir	; yes, move on
	inc	di			; ++Count
	mov	dh, dl			; olddir = dir

CountWallsSameDir:
CountWallsIter:
	loop	CountLoop		; go back to top of loop

DoneCountLoop:
EndCountWalls:
	mov	ax, di			; put Count in ax

; if DH = 2, then all the Y coordinates would have been equal and DI still
; has zero, but in this case the number of walls must be set to be 1.

	cmp	dh,2			; 2 is the initial value
	jnz	CountWallsRet		
	inc	ax			; return number of walls as 1.
CountWallsRet:

cEnd


;*************************Begin*Proc*Header******************************
;
; WORD NEAR InitWalls(LPPOLY lpPoly, LPXNUM rgWall, WORD cWallMac,
;		      WORD iStart, WORD cPoints, WORD lastWallNum)
;
; Initializes the wall data structure used by the polygon code to walk
; the edges of a polygon
;
; Linkage:
;
; Arguments:
;
; Returns: iWallMac
;
; Error Returns:
;
; Side Effects:
;
; Calls:
;	InitWallPrev
;
; History:
;
;  Wed 19-Apr-1989 7:36a  -by-  Amit Chatterjee [amitc]
;  The 3 parameters - iStart, cPoints and lastWallNum have been added to 
;  enable us to call InitWalls iteratively for each polygon in a PolyPolygon
;  call. For a normal Polygon, the 3 parameters will be setup appropriately.
;  Also, lpPoly now points to an array of POINTS and not to a POLY structure
;  and the number of points is passed in explicitly.
;
;*************************End*Proc*Header********************************~

cProc	InitWalls,<NEAR,PUBLIC>,<ds,si,di>
	parmD	lpPoly
	parmD	rgWall
	parmW	cWallMac		; number of walls
	parmW	iStart			; start point number
	parmW	cPoints			; number of points
	parmW	lastWallNum		; last wall number

	localW	<iWallMac,iwCount>
cBegin
	xor	dx, dx			; fUp = fDown = FALSE
	mov	si,lastWallNum		; last num in prev iteration
	inc	si			; start here
	mov	iWallMac, si
	lds	si, rgWall		; si ~ lpWall
	mov	cx,iStart		; get the start point number
	mov	[si].iPtFirst, cx	; initialize it
	les	di, lpPoly		; di ~ lpPt
	mov	bx,cPoints		; get the number of points
	dec	bx			; num - 1
	add	bx,cx			; bias up by start point
	mov	iwCount, bx		;

InitWallsLoop:
	cmp	cx, iwCount		; if (iPt == polySize - 1)
	jne	InitWalls10
	jmp	InitWallsEndLoop	;    exit loop

InitWalls10:
	mov	ax, iWallMac		; check if we exceeded max # pts
	cmp	ax, cWallMac		;
	jae	InitWallsEndLoop	; yup, we sure did
	push	es			; save segment register
	mov	ax, es:[di].ycoord		; compare adjacent y coordinates
	cmp	ax, es:[di + (SIZE PTTYPE)].ycoord
	jge	InitWallsCheckY2	; check for other direction
	or	dl, dl			; if (!fDown)
	jz	InitWallsSetUp		;    just set up flag
	inc	iWallMac
	mov	ax, [si].iPtFirst	; load up the structure
	sub	ax, cx
	mov	[si].dPtMac, ax
	mov	[si].iPtFirst, cx
	mov	[si].dir, DOWNWALL
	save	<cx,dx>			; initialize DDA-type fields
	cCall	InitWallPrev,<ds, si, lpPoly,iStart>
	add	si, SIZE WALL
	mov	[si].iPtFirst, cx
	xor	dl, dl			; fDown = FALSE

InitWallsSetUp:
	mov	dh, 1			; fUp = TRUE
	jmps	InitWallsEndFlags	; skip over the flag setting code

InitWallsCheckY2:
	je	InitWallsEndFlags	; if equal do nothing
	or	dh, dh			; if (!dh)
	jz	InitWallsSetup2		;    skip over the flag setting code
	inc	iWallMac
	mov	ax, cx
	sub	ax, [si].iPtFirst
	mov	[si].dPtMac, ax
	mov	[si].dir, UPWALL
	save	<cx,dx>
	cCall	InitWallPrev,<ds, si, lpPoly,iStart>
	add	si, SIZE WALL
	mov	[si].iPtFirst, cx
	xor	dh, dh			; fUp = FALSE

InitWallsSetUp2:
	mov	dl, 1			; fDown = TRUE

InitWallsEndFlags:
	inc	cx
	pop	es			; restore segment register
	add	di, SIZE PTTYPE
	jmp	InitWallsLoop

InitWallsEndLoop:
	or	dl, dl			; if (!fDown)
	jz	InitWallsUpWall		;    we have an up wall
	mov	ax, [si].iPtFirst
	sub	ax, cx
	mov	[si].dPtMac, ax
	mov	[si].iPtFirst, cx
	mov	[si].dir, DOWNWALL
	jmps	InitWallsEnd

InitWallsUpWall:
	sub	cx, [si].iPtFirst
	mov	[si].dPtMac, cx
	mov	[si].dir, UPWALL

InitWallsEnd:
	cCall	InitWallPrev,<ds, si, lpPoly,iStart>
	mov	ax, iWallMac
cEnd


;*************************Begin*Proc*Header******************************
;
; void NEAR InitWallPrev(LPWALL lpWall, LPPOLY lpPoly, WORD iStart)
;
; short description of the procedure.
;
; Linkage:
;
; Arguments:
;
; Returns:
;
; Error Returns:
;
; Side Effects:
;
; Calls:
;
; History:
;  
;  Wed 19-Apr-1989  7:42a -by-  Amit Chatterjee [amitc]
;  lpPoly now points to a series of points and not to a POLY structure.
;  However if we are doing a PolyPolygon call, lpPoly points to only those
;  points in the current polygon but the vertices are numbered sequentially
;  starting from the first vertex in the first polygon. So to access the 
;  coordinates of the vertices, the indices must be biased down by the vertex
;  number of the first point -- which is passed in in iStart.
;
;*************************End*Proc*Header********************************

	.errnz	xcoord
	.errnz	(ycoord - 2)
	.errnz	(SIZE PTTYPE - 4)

cProc	InitWallPrev,<NEAR,PUBLIC>,<ds,si,di>
	parmD	lpWall
	parmD	lpPoly
	parmW	iStart
cBegin
	lds	bx, lpWall

	; set current point to iPtFirst if dPtMac is positive,
	; iPtFirst-1 otherwise
	mov	ax, [bx].dPtMac
	cwd
	mov	cx, ax			; save this for later
	mov	ax, [bx].iPtFirst
	add	dx, ax
	mov	[bx].iPtCur, dx		; dx = iPtCur
	sub	dx,iStart
	sub	ax,iStart		; bias wrt iStart
	shl	ax, 1
	shl	ax, 1

	; get the min and max scan line values for this wall
	lds	si, lpPoly
	add	si,ycoord		; position at start of y
	add	si, ax
	lodsw				; min y coordinate is in ax now
	xchg	ax, bx			; min y in bx
	shl	cx, 1
	shl	cx, 1
	add	si, cx
	dec	si
	dec	si
	lodsw				; max y in ax
	
	; stuff the values back in lpWall
	lds	si, lpWall
	mov	[si].iScanMin, bx
	mov	[si].iScanMax, ax

	; get coords to determine DX and DY with
	lds	si, lpPoly
	shl	dx, 1			; remember dx = iPtCur...
	shl	dx, 1
	add	si, dx

	lodsw				
	xchg	bx, ax			
	lodsw
	xchg	cx, ax
	lodsw
	xchg	dx, ax
	lodsw

	; at this point the registers are as follows:
	; ax = iPtCur+1.Y    cx = iPtCur.Y
	; dx = iPtCur+1.X    bx = iPtCur.X

	; Compute DX and DY, while preserving X values
	sub	ax, cx		
	xchg	di, ax
	mov	cx, dx
	sub	cx, bx

	; at this point the registers are as follows:
	; di = DY            cx = DX
	; dx = iPtCur+1.X    bx = iPtCur.X

	; set the pixXinc
	xor	ax, ax			; assume zero
	jcxz	checkDY			; if it is great
	inc	ax			; nope, assume it's positive
	or	cx, cx			; is sign bit set?
	jns	checkDY			; no, we chose correctly
	neg	ax			; 
checkDY:
	or	di, di			; is sign bit set?
	jns	doneXinc		; nope, so we're okay
	neg	ax			; yes, flip X increment, DX
	neg	cx			;
doneXinc:

	lds	si, lpWall		; get back to the wall structure
	mov	[si].pixXinc, ax	; save X increment in structure

	; bx will hold value for pixCur...
	cmp	[si].dPtMac, 0		; if dPtMac >= 0 we chose correctly
	jge	donepixCur
	mov	bx, dx			; use other point
	neg	di			; and negate DY

donepixCur:
	mov	[si].pixCur, bx		; save pixCur in structure
	mov	ax, [si].iScanMin	; compute ScanMac
	add	ax, di
	mov	[si].iScanMac, ax	; and save in structure
	mov	[si].UW_Flags, 1	; set unwind flag to true
	cCall	SetupDDA,<cx, di, lpWall> ; setup the dda
cEnd

ONE_POINT_MOVE	equ	1000	; used to indicate points a pixel apart 

	.errnz (SIZE PTTYPE - 4)
	.errnz xcoord
	.errnz (ycoord - 2)


;******************************************************************************
;
; BOOL NEAR PolyScanConvert(HDC hDC, LPPOLY lpPoly, LPINT lpNumPoints,
;			    WORD Mode, WORD PFlags, RECT rcBRect,
;			    WORD HatchStyle, DWORD BrushSize, parmD lpSimData)
;
;  Comments:
;
;  !!! This algorithm can generate pairs of points with the same X value
;  !!! (i.e. the top of a pyramid is composed of two segments, with the
;  !!! same X value at the vertex).  This might want to be changed, since
;  !!! it violates the windows filling convention.  Either the right point
;  !!! should be incremented (if the point should be plotted), or the points
;  !!! should be deleted (if the point should NOT be plotted).  Of course, if
;  !!! there are multiple intersections, the interior points should be deleted
;  !!! in either case.	[t-kensy]
;
;  History:
;   Wed 19-Apr-1989 7:46a  -by-  Amit Chatterjee [amitc]
;    The parameter lpNumPoints has been added to support PolyPolygon calls.
;    If this parameter is NULL we have a normal polygon call,but if it is not
;    NULL, it points to an array containing the no of points in each polygon
;    of a PolyPolygon call.
;
;    In the later case, the polySize field in the POLY structure pointed to by
;    lpPoly has the number of polygons in it, and the total number of points
;    in the POLY structure has to be obtained by summing the entries of the
;    NumPoints array.
;
;    To handle the PolyPolygon call, all that must be done is that we create 
;    the walls separately for each individual polygon. To support this, the
;    calling parameters to InitWalls, InitWallPrev and CountWalls have been
;    enhanced to allow iterative calls to them.
;
;*****************************************************************************~

cProc	PolyScanConvert,<NEAR,PUBLIC>,<si,di>
	parmW	hDC
	parmD	lpPoly
	parmD	lpNumPoints
	parmW	Mode
	parmW	PFlags
	parmQ	rcBRect
	parmW	HatchStyle
	parmD	BrushSize
	parmD	lpSimData

	localW	NumWall
	localW	hMem
	localW	pDC
	localD	rgWall
	localW	pActive
	localW	ScanPoints
	localW	pPointsOut
	localW	cWallMac
	localW	iWall
	localW	OldBkMode
	localW	XCount
	localV	pSimData,%(SIZE Simdata)
	localW	pGDIInfo
	localW	deltaS
	localW	ClipTop
	localW	ClipBottom
	localW	s
	localW	iDX
	localW	iDY
	localW	hOldPen
	localW	sts
	localW	fSort
	localW	curX
	localW	curY
	localW	NxtX
	localW	NxtY
	localW	NextY
	localW	iStart
	localW	cPoints
	localW	lastWallNum

cBegin
	mov	sts, 0			; assume failure
	mov	si, hDC			; get pointer to the DC
	LMHtoP	si
	mov	pDC, si			;
	mov	ax, [si].pPDeviceBlock	; get the GDI info
	mov	pGDIInfo, ax		;

	mov	ax, ss			; copy SimData to our local area
	mov	es, ax			;
	lea	di, pSimData		;
	lds	si, lpSimData		;
	mov	cx, SIZE Simdata	;
	cld				;
	rep	movsb			;

;----------------------------------------------------------------------------;
; If we have come from a PolyPolyGon call, we have to count the walls in     ;
; each polygon in a loop.						     ;
;----------------------------------------------------------------------------;
	
	lds	si,lpPoly		; point to the POLY structure
	lodsw				; get the count of polygons
	les	di,lpNumPoints		; will be NULL for Polygon call
	mov	dx,es
	or	dx,di			; is it NULL
	jz	normal_countwall	; it is, so just a single poly to do

;----------------------------------------------------------------------------;
; we are procesing a PolyPolygon call, so do the CountWalls for each polygon ;
;----------------------------------------------------------------------------;

	mov	cx,ax			; have the count in cx
	xor	dx,dx			; initialize to hold total wall count
poly_countwall_loop:
	push	cx			; save loop count
	mov	bx,es:[di]		; get number of points in this polygon
	save	<ds,si,dx,es,di,bx>	; save relevant registers
	cCall	CountWalls,<ds,si,bx>	; get the number of walls in this polygon
	add	dx,ax			; update
	shl	bx,1
	shl	bx,1			; a point takes 4 bytes of storage
	.errnz	(SIZE PTTYPE - 4)
	add	si,bx			; DS:SI points to points for next poly
	add	di,2			; entry for next polygon
	pop	cx			; get bacl loop count
	loop	poly_countwall_loop	; do for all polygons
	mov	ax,dx			; get wall count in ax
	jmp	short numwalls_obtained

normal_countwall:

	cCall	CountWalls,<ds,si,ax>	; count the number of walls

numwalls_obtained:
	inc	ax			;
	mov	NumWall, ax		;
	mov	dx,_DATA
	mov	ds,dx			; restore to DS used by pDC
	assumes	ds,data


;*****************************************************************************
;  The amount of memory we want is:
;	1. The size of a WALL times the number of walls
;	2. Room for x's that wall walking generates plus two for y during Output
;	3. Integer space for clipped scan lists (if clipping necessary).
; 	4. Room for an extra integer if we're doing CREATERGN
;*****************************************************************************

	xor	dx,dx			; hiword starts at 0
	mov	bx, SIZE WALL		; compute space needed for walls
	mul	bx			;
	mov	cx, ax			; cx will be accumulating the total
	mov	ax, NumWall		; compute point space
	inc	ax			;
	inc	ax			;
	shl	ax, 1			;
	add	cx, ax			; add to total
	adc	dx,0			; DWORD size
	test	PFlags, CREATERGN	; are we creating a region?
	jz	MemClip			; no, compute memory for clipping
	inc	cx			; yes, save an integer's worth
	inc	cx			;
	adc	dx,0			; DWORD size
MemClip:
	test	PFlags, CLIPFLAG	; are we clipping?
	jz	MemAlloc		; no, attempt to allocate space
	mov	si, pDC			; get the DC pointer
	mov	si, [si].hRaoClip	; get the clipping handle
	stupds	,es			; es:RGNDATA
	LMHtoPES si			; *es:si = RaoClip region
	mov	ax, es:[si].rgnMaxScan	; get height of scan area
	add	ax, NumWall		; add the # walls + 2
	inc	ax			;
	inc	ax			;
	shl	ax, 1			; multiply by size of integer
	add	cx, ax			; add to total
	adc	dx,0			; DWORD size
MemAlloc:
        or      dx, dx                  ; have we exceeded 64K bounds?
        jz      MemAlloc10              ; no, we can proceed
        jmp     OUT3                    ; yup, we can't handle this!

MemAlloc10:
	mov	bx,GMEM_ZEROINIT+GMEM_MOVEABLE
	cCall	GlobalAlloc,<bx, dx, cx>	; try to get the space
	mov	hMem, ax		; save the handle
	or	ax, ax			; is the handle zero?
	jnz	MemHandleOk		; no, handle is okay
	jmp	OUT3			; yes, exit gracefully

MemHandleOk:
	cCall	GlobalLock,<ax>		; attempt to lock it down
	cmp	ax, dx			; is the pointer zero?
	jnz	MemLockOk		; no, we're ready to party
	jmp	OUT2			; yes, exit gracefully
MemLockOk:
	mov	rgWall.hi, dx		; save the address
	mov	rgWall.lo, ax		;
	test	PFlags, PENFLAG		; are we using a pen
	jz	NoPen			; nope
	mov	si, pDC			; get the background mode
	lea	si, [si].phDrwMode	; get address of field
	mov	ax, [si].bkMode		; save the old background
	mov	OldBkMode, ax		;
	mov	[si].bkMode, OPAQUE	; set background mode to opaque for now
NoPen:
	mov	ax, 1			; assume size is 1
	test	PFlags, VECTORSOLID or VECTORPEN	; are these flags set?
	jz	NoVector		; nope, so we guessed right
	mov	ax, word ptr BrushSize.ycoord	; yup, so use brushsize instead
NoVector:
	mov	deltaS, ax		; this is our brush delta
	mov	ax, rcBRect.bottom	; save in case we fall through loop
	test	PFlags, CREATERGN	; are we creating a region?
	jnz	SaveBottom		; yes, so don't need clipping stuff
	mov	si, pDC			; get pointer to Clipping box
	mov	si, [si].hRaoClip	; si = RaoClip region handle
	stupds	,es			; es:RGNDATA
	LMHtoPES si			; *es:si = RaoClip region
	mov	bx, es:[si].rgnBBox.top	; get top of box
	mov	ClipTop, bx		;
	mov	bx, es:[si].rgnBBox.bottom	; get bottom of box
	mov	ClipBottom, bx		;
	cmp	ax, bx			; and bottom of clipping area
	jle	SaveBottom		; we chose correctly
	mov	ax, bx			; ax now has min
SaveBottom:
	mov	bx, deltaS		; add deltaS / 2 to min
	shr	bx, 1
	mov	s, bx			; initialize s while value is in reg.
	add	ax, bx			;
	mov	rcBRect.bottom, ax	; save in bounding rect

	test	PFlags, VECTORHATCH	; do we need the hatch pen?
	jz	NoVectorHatch		; nope, skip this stuff
	cCall	GetVectorPen,<hDC>	; get the handle to the hatch pen
	mov	pSimData.simHHatchPen, ax	; save the handle
	or	ax, ax			; is the handle zero?
	jnz	HatchHandleOk		; no, it's okay
	jmp	OUT8			; yes, exit gracefully
HatchHandleOk:
	cCall	InitVector,<pGDIInfo, HatchStyle>	; initialize vector
	mov	pSimData.simPVectorStuff, ax	; save the pointer returned
	or	ax, ax			; is the pointer zero?
	jnz	pVectorOk		; no, we're okay
	cCall	DeleteObject,<(pSimData.simPVectorStuff)>	; clean up
	jmp	OUT8			; and exit gracefully
pVectorOk:
NoVectorHatch:

	lds	si, rgWall		; get ds:si pointing to wall structure
	assumes	ds,nothing
	mov	ax, NumWall		; get pointer to output points
	mov	cx, SIZE WALL		;
	mul	cx			;
	add	ax, 4			;
	add	si, ax			; si ~ ScanPoints
	mov	ScanPoints, si		; save for later
	mov	ax, NumWall		; get pointer to output points
	shl	ax, 1			; convert to offset
	add	si, ax			;
	mov	pPointsOut, si		; and save

doneModeInit:


;----------------------------------------------------------------------------;
; its time to initialize the walls. For PolyPolygon call, we have to do this ;
; separately for each polygon, but combine all the result in one wall struct.;
;----------------------------------------------------------------------------;
	
	lds	si,lpPoly		; load pointer to poly structure
	lodsw				; get count in ax
	les	di,lpNumPoints		; will be NULL for Polygon call
	mov	dx,es
	or	dx,di			; is it null
	jz	normal_initwall		; just a single polygon to proces

;----------------------------------------------------------------------------;
; for PolyPolygon, initialize the walls for each polygon however the point   ;
; and wall numbers should all be in one sequence.			     ;
;----------------------------------------------------------------------------;

	mov	cx,ax			; get the number of polygons
	xor	ax,ax			; for initializing
	mov	iStart,ax		; start point number = 0
	mov	lastWallNum,ax		; last wall number = 0
	mov	dx,off_rgWall		; have the offset of wall structure start

poly_initwalls_loop:
	push	cx			; save loop count
	mov	bx,es:[di]		; get number of points in this polygon
	save	<ds,si,es,di,bx,dx>	; save relevant registers
	arg	ds
	arg	si			; DS:SI points to points for this poly
	arg	seg_rgWall		; segment of wall structure
	arg	dx			; offset of wall structure
	arg	NumWall			; number of walls
	arg	iStart			; start point number
	arg	bx			; number of points
	arg	lastWallNum		; last wall number
	cCall	InitWalls		; get walls for current poly
	mov	lastWallNum,ax		; last wall number for poly just done
	add	iStart,bx		; start point num for next poly
	shl	bx,1
	shl	bx,1			; area taken up by prev poly
	.errnz	(SIZE PTTYPE - 4)       
	add	si,bx			; point to start of next poly
	add	di,2			; entry in lpNumPoints for next polygon
	mov	ax,lastWallNum
	mov	bx,SIZE WALL		; size of one wall
	mul	bx			; get size in AX
	mov	dx,ax
	add	dx,off_rgWall		; start offset of free wall space
	pop	cx			; get back loop count
	loop	poly_initwalls_loop	; complete all the polys
	mov	ax,LastWallNum		; get the number of walls
	jmp	short initwalls_done

normal_initwall:

	xor	bx,bx			; need 0 for extra parameters
	cCall	InitWalls,<ds,si, rgWall, NumWall,bx,ax,bx> 

initwalls_done:
	mov	cWallMac, ax		; save wall count

	mov	bx, SIZE WALL		; size of records we're sorting
	mov	cx, iScanMin		; offset of iScanMin field (key)
	cCall	PolySort,<rgWall,ax,bx,cx>	; sort the walls

	mov	ax, cWallMac		; get placeholder index
	mov	cx, SIZE WALL		; keep this constant around for awhile
	mul	cx			; compute offset of placeholder
	mov	bx, ax			; save offset in bx

	lds	si, rgWall		; get pointer to start of walls
	mov	[si+bx].iScanMin, 32767	; place sentinel in placeholder
	mov	pActive, si		; active list starts at beginning
	mov	bx, si			; start inactive pointer @ beginning
	mov	ax, [si].iScanMin	; get lowest scan in register

InitActiveLoop:
	add	bx, cx			; move to next wall
	cmp	ax, [bx].iScanMin	; are we still at lowest scan?
	je	InitActiveLoop		; yes, keep chunking
					; bx now points to first inactive wall
	mov	ax, bx			; compute number of elements
	sub	ax, si			; = lpInactive - lpActive
	xor	dx,dx			; make sure dx is clear
	div	cx			; have to divide by size of element
					; ax = quotient  dx = remainder
					; ax = # elem    dx = 0
	push	bx			; save inactive pointer
	save	<ax>			; save element count for UnWind call
	cCall	PolySort,<ds, si, ax, cx, dx>	; sort X values in active list
	test	Mode, ALTERNATE		; is this an alternate polygon?
	jnz	DoneInitPFlags		; yes, so we're done initializing flags
	cCall	UnWind,<ds, si, ax>	; no, so have unwind set the flags

DoneInitPFlags:
	pop	bx			; restore inactive pointer
	mov	cx, rcBRect.top		; cx is iScan
	mov	es, rgWall.hi		; get es pointing where we want

MainScanLoop:
	; determine the next scanline we have to stop at.  This is the smallest
	; of the following:
	;	min {iScanMac} in active list
	;	iScanMin of first wall in inactive list
	;	rcBRect.bottom
	; !!! if top of bounding rect is greater than bottom code assumes
	; !!! that nothing should be drawn.

	mov	ax, [bx].iScanMin	; get min of last two items
	mov	dx, rcBRect.bottom	;
	cmp	cx, dx			; is top > bottom?
	jle	keepgoing		; no so we're okay
	jmp	EndScanConversion	; yes, just get out!
keepgoing:
	cmp	ax, dx			; is ax smaller
	jle	InitMinOk		; yes, we're alright for now
	mov	ax, dx			; no, keep other value
InitMinOk:
NextYLoop:
					; si is already pointing to active list
	mov	dx, [si].iScanMac	; will we need to add a segment sooner?
	cmp	ax, dx			; 
	jle	CurMinOk		; no, so we're okay
	mov	ax, dx			; yes, update ax
CurMinOk:
	add	si, SIZE WALL		; move to next wall
	cmp	si, bx			; are we at end of active list?
	jb	NextYLoop		; no, keep chunking
					; ax now has min value
	mov	NextY, ax		; save min in cx (represents nextY)

	; this loop is responsible for outputting points and applying the
	; DDA.  If intersections occur the active list is resorted.
InnerLoop:
	cmp	cx, NextY		; is iScan < nextY?
	jl	StartXUpdate		; yes, so run through walls
	jmp	EndInnerLoop		; no, jump to code that modifies walls

StartXUpdate:
	mov	fSort, 0		; assume we don't have to sort
	push	cx			; save iScan
	mov	cx, -32768		; cx now represents minimum X in active
					; wall list.  This will be used to
					; check for intersections.
	mov	si, pActive		; point to active list
	mov	di, ScanPoints		; point to beginning of point array
	mov	XCount, 0		; clear point count
	mov	ax, s			; update brush counter
	inc	ax			;
	xor	dx,dx			; make sure dx is clear
	div	deltaS			; divide by brush height
					; ax = quotient   dx = remainder
	mov	s, dx			; save remainder in s

	; this loop copies the points to the point array
	; and applies the DDA to the wall
UpdateWallLoop:
	cmp	si, bx			; are we at end of active list?
	jne	StartWallUpdate		; no, do the wall thing
	jmp	EndUpdateWallLoop	; yes, get out of this loop

StartWallUpdate:
	; copy the X value into the appropriate structure
	; if the point should be allowed

	cmp	[si].UW_Flags, 0	; should we output the point?
	je	CheckForDDA		; no, check to see if we need to DDA
	mov	ax, [si].pixCur		; yes store point
	stosw			
	inc	XCount			; update X counter

CheckForDDA:
	; time to advance the DDA for this wall...

	mov	ax, [si].pixXinc	; get X increment in a register
	cmp	ax, ONE_POINT_MOVE	; is this a one point move?
	jnz	DoTheDDAThing		; no, we have to apply the DDA
	jmp	EndOfDDAThing		; yes, we can skip the DDA

DoTheDDAThing:
	cmp	[si].pixSlope, 0	; is DX > DY?
	jz	DoDDADXMajor		; yes, handle appropriately

	cmp	[si].pixError, 0	; is the error > 0
	jle	AddToError		; no, just add to error term
	add	[si].pixCur, ax		; add X increment to current pixel
	mov	ax, [si].pixErrReset	; update error term
	add	[si].pixError, ax	;
	jmps	EndOfDDAThing		; we're done with DDA now
AddToError:
	mov	ax, [si].pixRem		; add to error term
	add	[si].pixError, ax	;
	jmps	EndOfDDAThing		; we're done with DDA now

DoDDADXMajor:
	push	bx			; save registers
	push	cx			;
	mov	cx, ax			; put pixXinc in cx for now
	mov	dx, [si].pixError	; put error in dx for now
	mov	ax, [si].pixErrReset	; update error term
	add	dx, ax			;
	mov	ax, [si].pixCur		; ax will have pixCur
	add	ax, cx			; update current position
	mov	bx, [si].pixRem		; bx will have pixRem
DXMajorLoop:
	cmp	dx, 0			; is error <= 0?
	jg	DoneDXMajorLoop		; no, so we're done
	add	ax, cx			; pixCur += pixXinc
	add	dx, bx			; pixError += pixRem
	jmps	DXMajorLoop		; keep going
DoneDXMajorLoop:
	mov	[si].pixError, dx	; save values back in structure
	mov	[si].pixCur, ax		;
	pop	cx			;
	pop	bx			;
EndOfDDAThing:

	mov	ax, [si].pixCur		; get current pixel
	cmp	ax, cx			; is it less than current min X?
	jge	EndCheckWalls		; yes, so walls are still sorted
	mov	fSort, 1		; no, so set flag to resort

EndCheckWalls:
	mov	cx, ax			; save the current point as new min X

IterUpdateWallLoop:
	add	si, SIZE WALL		; move to next wall
	jmp	UpdateWallLoop		; and go back to top of loop

EndUpdateWallLoop:
	; we only want to output points if:
	;    we are at an even multiple of brush size (s = 0)
	;    there is more than one X intersection
	;    we are past the top of the clip region or we're creating a region

	pop	cx			; restore iScan
	cmp	s, 0			; are we at start of brush?
	jne	CheckSortFlag		; no, see if we need to sort
	cmp	XCount, 2		; is there at least 2 intersections
	jl	CheckSortFlag		; no, see if we need to sort
	cmp	cx, ClipTop		; are we inside clipping area?
	jge	OutputPoints		; yes, output the points
	test	PFlags, CREATERGN	; are we creating a region?
	jz	CheckSortFlag		; no, see if we need to sort

OutputPoints:
	test	PFlags, REALBRUSH	; are we using a real brush?
	jz	CheckSortFlag		; no, see if we need to sort
	push	ds			; save ds
	mov	ax,_DATA
	mov	ds,ax
	assumes	ds,data

	lea	ax, pSimData		; get address of SimData
	save	<es,bx,cx>
	cCall	ScanOut,<pDC, PFlags, es, ScanPoints, XCount, cx, es, pPointsOut, ss, ax>
	pop	ds			; restore DS

; if ScanOut failed and we are building a region, there is no more room
; so we should fail right now.

	or	ax,ax
	jnz	CheckSortFlag
	test	PFlags,CREATERGN	; are we creating a region?
	jz	CheckSortFlag
	jmp	OUT8			; exit with error

CheckSortFlag:
	cmp	fSort, 0		; is the sort flag set?
	je	IterInnerLoop		; no, do next iteration of inner loop

	push	bx			; save registers
	push	cx			;
	push	es
	mov	ax, bx			; compute # elements in active list
	sub	ax, pActive		;
	mov	bx, SIZE WALL		;
	xor	dx,dx			; make sure dx is 0
	div	bx			; ax = quotient   dx = remainder
					; ax = # elem     dx = 0
	save	<ax>			; save # elem for unwind call
	cCall	PolySort,<ds, pActive, ax, bx, dx>
	
	test	Mode, ALTERNATE		; is this an alternate polygon?
	jnz	DoneCheckSort		; yes, we're done
	cCall	UnWind,<ds, pActive, ax> ; no, update the unwind flags

DoneCheckSort:
	pop	es			; restore registers
	pop	cx			;
	pop	bx			;

IterInnerLoop:
	inc	cx			; ++iScan
	jmp	InnerLoop		; go back to top of loop

EndInnerLoop:

	cmp	cx, rcBRect.bottom	; are we at bottom of bounding box?
	jne	ProcessChanges		; no, so process changes
	jmp	EndScanConversion	; yes, we're done scan converting

ProcessChanges:
	; at this point the active list has to be modified in some way
	; (either a wall is added/removed, or a new segment within a wall).
	; First handle stuff currently in the active list (changing segments,
	; removing walls).  Then move the inactive pointer right to bring in
	; new walls.

	mov	di, pActive		; start at beginning of active list

ChangesLoop:
	cmp	di, bx			; are we at end of active list?
	jb	DoChanges		; no, do the changes
	jmp	EndChangesLoop		; yes, get out of the loop

DoChanges:
	cmp	cx, [di].iScanMax	; do we need to remove this wall?
	jne	CheckForNewSegment	; no, check for new segment

	mov	si, pActive		; source is first active element
	cmp	si, di			; are we deleting the first wall?
	jz	DoneDeleteWall		; yes, just move the pointer (no sort)

	push	cx			; save cx
	mov	cx, (SIZE WALL) / 2	; copy this many words
	mov	ax, di			; save di
	rep	movsw			; copy points
	pop	cx			; restore cx
	mov	di, ax			; restore di

DoneDeleteWall:
	add	pActive, SIZE WALL	; move pActive right one wall
	jmp	IterChangesLoop		; and move to next wall in active list

CheckForNewSegment:

NewSegmentLoop:
	cmp	cx, [di].iScanMac	; do we need to advance the segment
	jge	MoveToNextSegment	; yes
	jmp	EndNewSegmentLoop	; no, we're done with this wall

MoveToNextSegment:
	mov	ax, [di].iPtCur		; get the current point number
	inc	ax			; assume we're moving forward
	cmp	[di].dPtMac, 0		; is dPtMac >= 0?
	jns	FoundNextPt		; yes, we guessed right
	dec	ax			; adjust iPtCur
	dec	ax			; 
FoundNextPt:
	mov	[di].iPtCur, ax		; save in structure
	shl	ax, 2			; convert to offset in point structure
	lds	si, lpPoly		; get base address of polygon
	add	si, polyPoints		;
	add	si, ax			;
	lodsw				; ax = cur.x
	mov	CurX, ax		; save
	lodsw				; ax = cur.y
	mov	CurY, ax		; save
	lodsw				; ax = nxt.x
	mov	NxtX, ax		; save
	lodsw				; ax = nxt.y
	mov	NxtY, ax		; save
	mov	ds, rgWall.hi		; restore DS
	mov	ax, NxtX		; compute DX
	sub	ax, CurX		;
	mov	iDX, ax			;
	mov	ax, NxtY		; compute DY
	sub	ax, CurY		;
	mov	iDY, ax			;
	cmp	[di].dPtMac, 0		; is dPtMac >= 0?
	js	SetupBackwardSegment	; no, must be 'backward'
	mov	ax, NxtY		; set iScanMac to NxtY
	mov	[di].iScanMac, ax	;
	mov	ax, CurX		; set pixCur to CurX
	mov	[di].pixCur, ax		;
	jmps	DoneSegmentSetup	; and move onward
SetupBackwardSegment:
	mov	ax, CurY		; set iScanMac to CurY
	mov	[di].iScanMac, ax	;
	mov	ax, NxtX		; set pixCur to NxtX
	mov	[di].pixCur, ax		;

DoneSegmentSetup:
	mov	ax, iDX			; get DX
	inc	ax			; add one
	js	DoDDASetup		; if < 0 then not one point
	cmp	ax, 2			; if above 2 then its not one point
	ja	DoDDASetup		;
	mov	ax, iDY			; do same for DY
	inc	ax
	js	DoDDASetup		; if < 0 then not one point
	cmp	ax, 2			; if above 2 then its not one point
	ja	DoDDASetup		;
	mov	[di].pixXinc, ONE_POINT_MOVE	; set flag
	jmps	EndDDASetup		; skip past DDA stuff

DoDDASetup:
	xor	ax, ax			; get a zero
	cmp	iDX, ax			; is DX > 0?
	jz	CheckDY2		; DX = 0, so check DY
	inc	ax			; assume 1
	cmp	iDX, 0 			; is DX > 0?
	jns	CheckDY2		; we assumed right
	neg	ax			; now it's right
CheckDY2:
	cmp	iDY, 0			; is DY >= 0?
	jns	DDASetup		; yes, setup DDA
	neg	ax			; flip X increment
	neg	iDX			; and X length

DDASetup:
	mov	[di].pixXinc, ax	; save pixXinc in structure
	save	<es,bx,cx>
	cCall	SetupDDA,<iDX, iDY, ds, di>

EndDDASetup:
	jmp	NewSegmentLoop		; go to top of loop

EndNewSegmentLoop:

IterChangesLoop:
	add	di, SIZE WALL		; move to next wall
	jmp	ChangesLoop		; go to top of loop

EndChangesLoop:

	cmp	cx, [bx].iScanMin	; do we need to bring in new segments?
	jne	CheckNewSort		; no, see if we need to sort
	add	bx, SIZE WALL		; move to next wall
	jmps	EndChangesLoop		; and check again


CheckNewSort:
	mov	ax, bx			; compute # elements
	sub	ax, pActive		;
	mov	di, SIZE WALL		;
	xor	dx,dx			; make sure dx is clear
	div	di			;
	or	ax,ax			; is it zero ?
	jz	IterMainScanLoop	; no need to sort
	push	es
	push	bx
	push	cx
	save	<ax>
	cCall	PolySort,<ds, pActive, ax, di, dx>
	test	Mode, ALTERNATE		; is this an alternate polygon
	jnz	DoneCheckNewSort	; yes, we're done
	cCall	UnWind,<ds, pActive, ax> ; no, update unwind flags

DoneCheckNewSort:
	pop	cx
	pop	bx
	pop	es

IterMainScanLoop:
	mov	si, pActive		; restore si
	jmp	MainScanLoop		; and go back to top of loop

EndMainScanLoop:
EndScanConversion:
	mov	ax,_DATA
	mov	ds,ax			; restore DS
	assumes	ds,data

	test	PFlags, PENFLAG		; are we using a real pen?
	jz	CheckVectorHatch	; no check for a vector hatch
	mov	si, pDC			; restore background mode
	lea	si, word ptr [si].phDrwMode
	mov	ax, OldBkMode		;
	mov	[si].bkMode, ax		;

CheckVectorHatch:
	test	PFlags, VECTORHATCH	; are we using a VectorHatch?
	jz	SetStatus		; we're outta here!
	cCall	SelectObject,<hDC, (pSimData.simHHatchPen)>
	mov	si, ax			; save handle
	mov	ax, 1			; get constant ready
	cCall	DoneVector,<pDC, (pSimData.simPVectorStuff), ax>
	cCall	SelectObject,<hDC, si>
	cCall	DeleteObject,<(pSimData.simHHatchPen)>

SetStatus:
	mov	sts, 1			; set status flag

OUT8:
	mov	ax, ss			; point ds:si to SimData
	mov	ds, ax			;
	lea	si, pSimData		;
	les	di, lpSimData		; point es:di to caller's SimData
	mov	cx, SIZE Simdata	; copy the info back
	rep	movsb			;
	cmp	hMem, 0			; is memory handle valid?
	jz	OUT2			; nope
	cCall	GlobalUnlock,<hMem>	; yup, unlock it

OUT2:
	cmp	hMem, 0			; is memory handle valid?
	jz	OUT3			; nope
	cCall	GlobalFree,<hMem>	; yup, free it

OUT3:
	mov	ax,_DATA		; restore proper data seg
	mov	ds,ax
	assumes	ds,data

        ifdef   DEBUG
        test    PFlags, CREATERGN       ; did we create the region?
        jz      PSCDoneTaskSet          ; nope, we're done
        mov     si,pSimData.simHHatchPen; get the region handle (yes, hHatchPen!)
        or      si,si                   ; see if the call succeeded
        jz      PSCDoneTaskSet          ; nope, we're done

        cCall   GetCurrentTask          ; stuff in the task field
        LMHtoP  si                      ;
        mov     [si].ilObjTask,ax       ;

PSCDoneTaskSet:
        endif;  DEBUG

	mov	ax, sts			; put return value in ax
cEnd

; the dummy label is here so that map2lst can tell me how big the
; last routine is.

	public	dummy
dummy:

sEnd nres
end

