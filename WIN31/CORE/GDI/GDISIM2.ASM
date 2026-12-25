	title	Gdisim2

;----------------------------Module-Header------------------------------;
; Module Name: gdisim2.asm
;
; Publics:
;
; short NEAR PASCAL ScanIntersect (HRGN    hRgn,
;				   INTEGER CountIn,
;				   INTEGER FAR *pXIn,
;				   INTEGER FAR *pXOut,
;				   INTEGER Y)
;
;     void FAR PASCAL ScanOut	  (DCTYPE  *pDC,
;				   INTEGER Flags,
;				   INTEGER FAR *lpXPoints,
;				   INTEGER PtCnt,
;				   INTEGER Y,
;	       			   INTEGER FAR *lpPointsOut,
;				   INTEGER FAR *lpSimData)
;
; Nonresident top level simulation entry points
; See also gdisim.c for
;
;	INTEGER FAR PASCAL ClipTest(pDC, x1, y1, x2, y2)
; 
; Created:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; History:
;  August 5, 1991  -by-  Murray Sargent III
;	Redirected region references to separate segment and
;	added this header, prototypes
;
;-----------------------------------------------------------------------;

	.xlist
	page	,132
	include cmacros.inc
	include gdimacro.inc
	include	gdisim.inc
	include gditype.inc
	include gdirgn.inc
	include gdidc.inc
	include	gdiout.inc
	.list
page

;FIREWALLS	=	1

createSeg _GdiSIM,nres,byte,public,code

	externFP	CheckMetaFile
	externFP	RGNew
	externFP	UnionRectRgn
	externFP	SelectObject
	externFP	VectorScan
	externFP	MergeScan
	ExternFP	DeleteObject

ifdef	FIREWALLS
	externFP	OutputDebugString
endif

sBegin	nres
assumes	cs,nres
assumes ds,data
page

ifdef	FIREWALLS
;---------------------------------------------------------;
scanoutfail:	db	"ScanOut:  failure",13,10,0
scanintfail:	db	"ScanInt:  loop failure",13,10,0
endif
;---------------------------------------------------------;

;**************************Public*Routine*******************************\
;
; FAR PASCAL ScanOut(DCTYPE *pDC,   INTEGER Flags, INTEGER FAR *lpXPoints,
;		     INTEGER PtCnt, INTEGER Y,     INTEGER FAR *lpPointsOut,
;		     SIMDATA FAR *lpSimData)
;
; ScanOut does SCANLINE or simulated vector output
;
; pInfo points to a structure (see gdisim.inc)
; PenFlag:  if TRUE, use pen, else use brush
; pXPoints points to the list of x points to output
; PtCnt is the number of x points input
; Y is the y value of the scanline being output
; hRgnInfo is used by the Create...Rgn functions (see gdisim.inc)
;
; Side Effects: fills in region on screen
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning: !!! A pair of points such as 14,14 won't output anything, since
;	   the convention is to exclude the rightmost point.  ScanOut will
;	   pass a pair like this to the device driver.  It should be ensured
;	   that the device driver treats this correctly.  See the comment
;	   for ScanIntersect below.
;
; Warning2: !!! overlapping pairs of points will not clip correctly.
;
; Effects: Outputs the scanline to the screen
;
; Warnings: ?
;
; Calls: ScanIntersect to do clipping
;     OEM OUTPUT routine
;
; History:
;  Feb 24, 1987  	-by-	Hock Lee    [hockl]
;	No longer need the upDown flag for VectorScan().
;  Dec 30, 1986 	by Charles Whitmer [chuckwh]
;	Added this nifty comment block.
;***********************************************************************/

;----------------------------Pseudo-Code--------------------------------;
; 
; FAR PASCAL ScanOut(DCTYPE pDC,    INTEGER Flags, INTEGER FAR *lpXPoints,
;		     INTEGER PtCnt, INTEGER Y,     INTEGER FAR *lpPointsOut,
;		     SIMDATA FAR *lpSimData)
; {
;   if (! Flags&CREATERGN)) goto OutScanLine
;   es:si = lpSimData
;   di = es:si->hHatchPen
;   if (!di) {
;     ax = RGNew()
;     if (!ax) return(FALSE)
;     di = es:si->hHatchPen = ax
;   }
;   es:si = lpXPoints
;   cx = PtCnt
;   while (cx != 0) {
;     ax = UnionRectRgn(di,*lpXPoints,Y,*(lpXPoints+2),Y+1)
;     if (!ax) goto MergeFail
;     lpXPoints += 4
;     cx -= 2
;   }
;   return (TRUE)
; MergeFail:
;   DeleteObject(di)
;   lpSimData->hHatchPen = 0
;   return (FALSE)
;
; OutScanLine:
;   di = pDC
;   es:si = lpXPoints
;   ax = PtCnt
;   if (Flags & CLIPFLAG) {
;     es:si = lpPointsOut+4
;     ax = ScanIntersect(di->hRaoClip,PtCnt,lpXPoints,es:si,Y)
;   }
;   si -= 4
;   es:si->xcoord = 0
;   es:si->ycoord = Y
;   if (ax <= 1) return(TRUE)
;   push (PtCnt+2)/2
;   if (!(Flags&VECTORHATCH) & !(Flags&BRUSHFLAG)) goto OutputOEM
;
;   es:si = lpSimData
;   PtoLMH di
;   push SelectObject(di,es:si->hHatchPen)
;   VectorScan(pDC,es:si->pVectorStuff,lpDst,(PtCnt+2)/2)
;   pop ax
;   SelectObject(di,ax)
;   Return(TRUE)
;
; OutputOEM:
;    ax = pDC->pLDevice->OEMOutput(di->lpPDevice,OS_SCANLINES,(PtCnt+2)/2,
;      (Flags&PENFLAG)?di->pPPen:0,(Flags&PENFLAG)?0:di->pPBrush,
;      di->phDrwMode,0)
;   return(ax)
; }
;-----------------------------------------------------------------------;

cProc	ScanOut,<FAR,PUBLIC>,<di,si>
	parmW	pDC
	parmW	Flags
	parmD	lpXPoints
	parmW	PtCnt
	parmW	Y
	parmD	lpPointsOut
	parmD	lpSimData

cBegin
	test	Flags,CREATERGN
	jz	OutScanLine
	les	si,lpSimData
	mov	di,es:[si].simHHatchPen	;di = lpSimData->hHatchPen
	or	di,di
	jne	MergeLine

	cCall	RGNew			;No region, so we must create one
	or	ax,ax
	je	jExit
	les	si,lpSimData
	mov	es:[si].simHHatchPen,ax	;lpSimData->hHatchPen = RGNew()
	mov	di,ax			;di = lpSimData->hHatchPen


; Merge the scanline with the current region.  ds:si -> region

MergeLine:
	les	si,lpXPoints		;es:si => lpXPoints[0]
	mov	cx,PtCnt
	jcxz	ExitTrue
MergeLoop:
	mov	ax,Y
	inc	ax			;ax = Y+1
	push	es			;remember es
	push	cx			;remember cx
XPointI		equ	es:[si]		;lpXPoints[i]
XPointI2	equ	es:[si+2]
	cCall	UnionRectRgn,<di,XPointI,Y,XPointI2,ax>
	pop	cx
	pop	es
	or	ax,ax
	je	MergeFail
	add	si,4
	dec	cx
	loop	MergeLoop
ExitTrue:
	mov	ax,1
jExit:
	jmp	Exit

MergeFail:
	cCall	DeleteObject,<di>	;free what we've built up so far
	les	si,lpSimData
	xor	ax,ax
	mov	es:[si].simHHatchPen,ax
	jmp	Exit


;We want to output the scan line

OutScanLine:
	mov	di,pDC
	les	si,lpXPoints		;es:si = lpXPoints
	mov	ax,PtCnt		;ax = PtCnt
	test	Flags,CLIPFLAG
	jz	SkipClip
RaoClip	equ	[di].hRaoClip

	farptr	lpDst,es,si
	les	si,lpPointsOut
	add	si,4			;es:si = lpPointsOut + 2
	cCall	ScanIntersect,<RaoClip,PtCnt,lpXPoints,lpDst,Y>	;ax = new PtCnt 

SkipClip:
	sub	si,4			;es:si = lpXPoints-2 or lpPointsOut
	mov	es:[si].xcoord,0
	mov	bx,Y
	mov	es:[si].ycoord,bx
	cmp	ax,1			;ax = PtCnt
	jbe	ExitTrue
	shr	ax,1
	inc	ax			;ax = (PtCnt+2)/2
	test	Flags,VECTORHATCH
	jz	OutputOEM
	test	Flags,BRUSHFLAG
	jz	OutputOEM

;Output using VectorScan
	push	ax			;remember (PtCnt+2)/2
	push	es			;remember es:si (output points)
	push	si
	les	si,lpSimData
HatchPen	equ	es:[si].simHHatchPen
	PtoLMH	di			;get the handle
	cCall	SelectObject,<di,HatchPen>	;select new pen
	pop	cx			;dx:cx = output points
	pop	dx
	pop	bx			;bx = (PtCnt+2)/2
	push	ax			;hOldPen

	farptr	lpDst1,dx,cx
VectorStuff	equ	es:[si].simPVectorStuff
	les	si,lpSimData
	cCall	VectorScan,<pDC,VectorStuff,lpDst1,bx>
	pop	ax			;get hOldPen back
	cCall	SelectObject,<di,ax>	;select back old pen
	jmp	ExitTrue

OutputOEM:
	xor	cx,cx			;cx = 0
	push	word ptr [di].lpPDevice+2	;push pDC->lpPDevice
	push	word ptr [di].lpPDevice
	mov	bx,OS_SCANLINES		;push OS_SCANLINES
	push	bx
	push	ax			;push (PtCnt+2)/2
	push	es			;push lpDst
	push	si
	test	Flags,PENFLAG
	jz	Brush
	push	ds			;push (FAR *) pDC->pPPen
	push	[di].pPPen
	push	cx			;push (LONG) NULL
	push	cx
	jmps	SkipBrush
Brush:
	push	cx			;push (LONG) NULL
	push	cx
	push	ds
	push	[di].pPBrush		;push (FAR *) pDC->pPBrush
SkipBrush:

	mov	si,[di].pLDevice	;si = pDC->pLDevice
	add	di,phDrwMode
	push	ds
	push	di			;push (FAR *) & pDC->phDrwMode
	push	cx
	push	cx			;push (LPRECT) 0
	cCall	OEMOutput[si]

Exit:
ifdef	FIREWALLS
;-----------------------------------------------;
	or	ax,ax				;
	jne	scanout_ok			;
	mov	ax,offset scanoutfail		;
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
	int	3				;
scanout_ok:					;
endif						;
;-----------------------------------------------;

cEnd

;**************************Public*Routine*******************************\
;
; INTEGER NEAR PASCAL ScanIntersect (HRGN hRgn,
;				     INTEGER CountIn,
;				     INTEGER FAR *pXIn,
;				     INTEGER FAR *pXOut,
;				     INTEGER Y)
;
; ScanIntersect takes a scanline of points and intersects it with the
; clip region passed in.  The result is returned in pXOut.
;
; hRgn is a handle to a clip region (like RaoClip)
; CountIn is the number of X values being passed in
; pXIn is a pointer to the list of X values
; pXOut is a pointer to where the new X values will be output
; Y is the y coordinate value of the list of points
;
; Note that, as is the gdi convention, the right end-point of all
; line segments is non-inclusive.  We should be careful to never send
; an empty segment (e.g. 480 to 480) to the oem, as the oem may
; output one point anyway.
;
; The function returns an integer value which is the number of output
; x values.
;
; Effects: 
;
; Warnings: 
;
; History:
;  August 14, 1991	-by-	Murray Sargent III [v-murrs]
;	changed first argument from PRGN to HRGN for moving regions out into
;	a separate segment
;  July 1988 - translated to assembler by Ken Shirriff [t-kens]
;
;***********************************************************************/

;----------------------------Pseudo-Code--------------------------------;
;
; INTEGER NEAR PASCAL ScanIntersect(HRGN hRgn, INTEGER CountIn,
;			INTEGER FAR *pXIn, INTEGER FAR *pXOut, INTEGER Y)
; {
;   di = LMHtoBP(hRgn);
;   cx = di->rgnSCnt;
;   dx = Y;
;   if (!cx || dx < di->rgnBBox.top || dx >= di->rgnBBox.bottom) return FALSE;
;   si = di->rgnScnList;
;
;	// Loop through scans until one is found that contains the Y position
; ScanLoop:
;   bx = *si++
;   if (*si++ > dx) return FALSE
;   if (*si++ > dx) goto ScanFound
;   si += bx + 1
;   if (--cx) goto ScanLoop
;
; ScanFound:
;	// Call MergeScan to intersect the scan with the output runs //
;   return MergeScan(pXIn,si,pXOut,CountIn,bx,0);
; }
;-----------------------------------------------------------------------;

cProc	ScanIntersect,<NEAR,PUBLIC>,<di,si,ds>
	parmW	hRgn
	parmW	CountIn
	parmD	pXIn
	parmD	pXOut
	parmW	Y

.errnz	scnPntCnt
.errnz	scnPntTop-2
.errnz	ScnPntBottom-4

cBegin
	stupds				;ds:RGNDATA
	cld
	mov	si,hRgn			;si = handle to region
	LMHtoP	si			;*si = region
	mov	cx,[si].rgnSCnt		;cx = count of scans
	jcxz	ScanRetFalse		;return FALSE if region empty
	mov	dx,Y			;dx = Y
	cmp	dx,[si].rgnBBox.top	;return FALSE if bounding box has
	jl	ScanRetFalse		;top > Y or bottom <= Y
	cmp	dx,[si].rgnBBox.bottom
	jge	ScanRetFalse
	lea	si,[si].rgnScnList	;*si = scan list

ScanLoop:
.errnz	scnPntCnt
	lodsw				;ax = scnPntCnt
	xchg	bx,ax			;bx = scnPntCnt
.errnz	scnPntTop-2
	lodsw				;ax = scnPntTop
	cmp	ax,dx			;scnPntTop > Y ?
	jg	ScanRetFalse		;Yes, Y above scan
.errnz	ScnPntBottom-4
	lodsw				;ax = scnPntBottom
	cmp	ax,dx			;scnPntBottom > Y ?
	jg	ScanFound		;Yes, we've found the scan
	add	bx,bx			;skip x entries
	lea	si,[bx+si+2]		;2 for scnPtCntToo
	loop	ScanLoop

ifdef	FIREWALLS
;-----------------------------------------------;
; loop shouldn't fall through			;
	mov	ax,offset scanintfail		;
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
	int	3				;
endif						;
;-----------------------------------------------;

.errnz RGN_AND - 1			;Pass (RGN_AND-1)*16 to MergeScan
					;because of way MergeScan uses style
ScanFound:
;		       <lpAScan,pBScan,lpNewDScan,AscnCount,BscnCount,style>
	cCall	MergeScan,<pXIn,  si,     pXOut,   CountIn,    bx,      0>

ScanEnd:
	cEnd

ScanRetFalse:
	xor	ax,ax
	jmp	ScanEnd

sEnd
end
