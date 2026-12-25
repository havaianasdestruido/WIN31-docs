        Title   various internal/external offset and in region routines
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: rg.asm
;
; Various internal and external region routines for offsetting regions
; and determining if points and rectangles are in regions or are
; visible.
; 
; Created:
; Author:
;
; Publics:
;
; BOOL	API	  IEqualRgn	(HRGN hRgn1, HRGN    hRgn2)
; BOOL	FAR	  InRegion	(HRGN hRgn,  LPPOINT lpPoint)
; short API	  IOffsetClipRgn(HDC  hDC,   INTEGER deltaX, INTEGER deltaY)
; short API	  IOffsetRgn	(HRGN hRgn,  INTEGER deltaX, INTEGER deltaY)
; BOOL	API	  IPtInRegion	(HRGN hRgn,  INTEGER x, INTEGER y)
; BOOL	API	  IPtVisible	(HDC  hDC,   INTEGER x, INTEGER y)
; BOOL	API	  IRectInRegion	(HRGN hRgn,  LPRECT  lpPoints)
; BOOL	API	  IRectVisible	(HDC  hDC,   LPRECT  lpRect)
; WORD FAR PASCAL OffsetVisRgn	(HDC  hDC,   INTEGER deltaX, INTEGER deltaY)
; BOOL NEAR	  RGOffset	(HRGN hRgn,  INTEGER xDelta, INTEGER yDelta)
; BOOL FAR PASCAL StuffInRegion (HRGN hRgn,  LPPOINT lpPoints)
; BOOL FAR PASCAL StuffVisible	(HDC  hDC,   LPPOINT lpPoints)
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; History:
;  July 22, 1991  Murray Sargent III [v-murrs]	set up separate region heap
;	Added comments, prototypes, etc.
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gditype.inc
	include gdirgn.inc
	include gdidc.inc
	include gdiinfo.inc
	include gdimeta.inc
	include gdiobj.inc
	include gdimacro.inc
	include	amacros.inc
	.list

	externFP GetExpWinVer
	externFP CheckMetaFile
	externNP CInvalidateClip
	externNP ComputeRaoRgn
	externFP farLPtoSP
	externNP LPtoSP
	externFP RGNew
	externNP RGNType
	externFP RgnWalk
	externFP SetRectRgn

ifdef DEBUG
	externFP ValidateHandle
endif

ifdef REGION_MADNESS

sBegin	RGNDATA

public rgn_heap
rgn_heap	dw	200 dup(0)
rgn_shit	dw	2			;Make exehdr reveal start/end

sEnd 	RGNDATA

endif

public	rgn_data
sBegin	data
rgn_data dw	dgroup
sEnd	data

sBegin  code
assumes cs,code
assumes ds,data


;--------------------------Public-Routine-------------------------------;
;
; short API IOffsetRgn (HRGN hRgn, INTEGER deltaX, INTEGER deltaY)
;
; SDK function to move the region hRgn by the x and y offsets deltaX and
; deltaY, respectively.
;
; Return: ax = 0 if offset failed or invalid region handle.
;	  ax = 1 if OK and region is NULL.
;	  ax = 2 if OK and region is RECTANGLE.
;	  ax = 3 if OK and region is COMPLEX.
;
; Warnings:
;
; Effects: rgnBBox
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short API IOffsetRgn (HRGN hRgn, INTEGER deltaX, INTEGER deltaY)
; {
;   // return error if invalid handle to region.
;
;   if (!Rgn == 0) return FALSE;
;
;   else
;   {
;	// do the actual offset and return the type of region.
;	RGOffset(hRgn,deltax,deltay);
;	RGNType(hRgn);
;	return(type of region);
;   }
; }
;-----------------------------------------------------------------------;

cProc	IOffsetRgn,<FAR,PUBLIC>

	parmw	hRgn			;handle to the region
	parmw   deltaX                  ;offset in X
	parmw   deltaY                  ;offset in Y
cBegin
	stupds				;ds:RGNDATA (for hRgn validation)
	Valid?	hRgn,ExitOffsetRgn,OBJ_RGN
	cCall	RGOffset,<hRgn,deltaX,deltaY>	;Offset the region
	cCall	RGNType,<hRgn>		;get type of region for return

ExitOffsetRgn:
cEnd


;--------------------------Public-Routine-------------------------------;
;
; short API IOffsetClipRgn (HDC hDC, short deltaX, short deltaY)
;
; SDK function to move the clipping region of the display context hDC by
; x and y offsets deltaX and deltaY, respectively.
;
; Return: ax = 0 if offset failed or invalid region handle.
;	  ax = 1 if OK and region is NULL.
;	  ax = 2 if OK and region is RECTANGLE.
;	  ax = 3 if OK and region is COMPLEX.
;
; Warnings:
;
; Effects: rgnBBox
;	   hRaoClip
;	   hClipRgn
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short API IOffsetClipRgn (HDC hDC, short deltaX, short deltaY)
; {
;   // return error if invalid handle to region.
;   if (!hdc)
;	return(FALSE);
;
;   // if metafile, then CheckMetaFile.
;
;   else if (ISMETAFILE(hdc))
;   {
;	CheckMetaFile(METAOFFSETCLIPRGN);
;	return(type of metafile in AX);
;   }
;
;   else
;   {	    // Not metafile.  Test to see if handle to clip region is there
;
;	pDC = (DCTYPE *)LMHtoP(hDC);
;	if(!(hClipRgn = pDC->hClipRgn))
;	{
;	    // if no handle, make a new one.
;
;	    if(!(hClipRgn = RGNew()))
;		return FALSE;			// failure creating new handle
;
;	    //	set up the clip region.
;	    SetRectRgn(hClipRgn, 0, 0,(pDC->pPDeviceBlock)->PhysGDIINFO.dpHorzRes,
;			 (pDC->pPDeviceBlock)->PhysGDIINFO.dpVertRes);
;	}
;	// set up rectangle for LPtoSP conversion.
;
;	tRect.top    = 0;
;	tRect.left   = 0;
;	tRect.right  = deltaX;
;	tRect.bottom = deltaY;
;
;	// do conversion from logical to screen coordinates.
;
;	LPtoSP(hDC, (LPPOINT)&tRect, 2);
;
;	// perform actual offset with offset in screen coordinates.
;
;	RGOffset	(hClipRgn, tRect.right - tRect.left, tRect.bottom - tRect.top);
;
;	// recompute clip region of the Display Context.
;
;	ComputeRaoRgn  (hDC);
;	return	(type of region in AX);
;   }
; }
;-----------------------------------------------------------------------;

cProc	IOffsetClipRgn,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC             ;handle to the DC
	parmw	deltaX          ;offset in x
	parmw	deltaY          ;offset in y

	localw	hClip
	localv	tRect,%(SIZE RECT)
cBegin
	mov	si,hDC
	Valid?	si,ExitOffsetClipRgn,OBJ_DC,OBJ_METAFILE
	VNotifyPtr? bx,si

DoOffsetClipRgn	:
	mov	si,bx
        mov     cx,[si].ilObjType
        and     cx,NOT OBJ_FLAGS
	cmp	cx,OBJ_METADC   ;determine if metafile
	jl	short NotMetaFile
	mov	ax,METAOFFSETCLIPRGN    ;if metafile, CheckMetaFile
	cCall	CheckMetaFile,<ax>
	jmp	short ExitOffsetClipRgn	;exit from routine

NotMetaFile:                            ;if not metafile, offset clip region
	                                ;(si = pointer to the handle)
	mov	cx,[si].hClipRgn	;cx = handle to clip region of DC
	or	cx,cx                   ;Handle there ?
	jnz	short DoOffset		;Yes
	cCall	RGNew                   ;Make a new handle
	or	ax,ax                   ;..check if RGNew is successful
	jz	short ExitOffsetClipRgn	;..if failure, exit routine

        mov     bx,ax                   ;mark region private
        LMHtoP  bx                      
        or      [bx].ilObjType,ObjPrivate

        ifdef   DEBUG
        mov     [bx].ilObjTask,0        ; zero out owner since app didn't allocate it
        endif;  DEBUG

	mov	hClipRgn[si],ax         ;..store new rgn in hDC
	mov	bx,pLDevice[si] 	;*bx = logical device
	mov	di,pPDeviceBlock[si]	;*di = physical device's GDIInfo
	xor	cx,cx                   ;..get 0 for origin of rectangle

	cCall	SetRectRgn,<ax,cx,cx,PhysGDIInfo[di].dpHorzRes,PhysGDIInfo[di].dpVertRes>
	                                ;..establish rg as rectangle from (0,0)
	                                ;..    to (Hres,Vres) of device
	                                ;end creation of new clip region
DoOffset:
	xor	ax,ax                   ;set up rectangle for LPtoSP conversion
	mov	tRect.left,ax           ;rectangle defined by
	mov	tRect.top,ax            ;  (0,0) to (deltaX,deltaY)
	mov	ax,deltaX               ;converted rect is used to determine
	mov	tRect.right,ax          ;the offset in screen coordinates
	mov	ax,deltaY
	mov	tRect.bottom,ax
	mov	bx,2                    ;do conversion from logical to
	lea	di,tRect                ;screen coordinates of "offset rect"
	FarPtr	lpTheRect,ss,di         ;   (make a long pointer of the rect)
	cCall	LPtoSP,<hDC,lpTheRect,bx> ;get screen coords

	mov	ax,tRect.right          ;screen x offset = right-left
	sub	ax,tRect.left
	mov	bx,tRect.bottom         ;screen y offset = bottom-top
	sub	bx,tRect.top
	cCall	RGOffset,<hClipRgn[si],ax,bx>   ;perform actual offset
	                                ;with offset in screen coordinates
	cCall	ComputeRaoRgn,<hDC>	;recompute clip region of DC

ExitOffsetClipRgn:			;exit the routine.  return in AX.
cEnd


;--------------------------Public-Routine-------------------------------;
;
; WORD FAR PASCAL OffsetVisRgn (HDC hDC, INTEGER deltaX, INTEGER deltaY)
;
; Offset the VisRgn of the given DC with the given offset
; RGOffset is used to do the physical offset.  The old region
; is then invalidated and the new one re-computed.
;
; Return: ax = 0 if offset failed or invalid region handle.
;	  ax = 1 if OK and region is NULL.
;	  ax = 2 if OK and region is RECTANGLE.
;	  ax = 3 if OK and region is COMPLEX.
;
; Warnings:
;
; Effects: rgnBBox
;	   hRaoClip
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; WORD FAR PASCAL OffsetVisRgn (HDC hDC, INTEGER deltaX, INTEGER deltaY)
; {
;   // return error code if invalid handle to Display Context.
;
;   if (hDC == 0) return FALSE;
;
;   pDC = (DCTYPE *)LMHtoP(hDC);		// point to the visible region
;   RGOffset(pDC->hVisRgn, deltaX, deltaY);	// perform the actual offset
;   CInvalidateClip(hDC);			// invalidate former clip rgn
;   ComputeRaoRgn(hDC); 			// compute new clip region
;   return (ax = region type);
; }
;-----------------------------------------------------------------------;

cProc	OffsetVisRgn,<FAR,PUBLIC,EXPORTED>,<si,di>

	parmw	hDC             ;handle to the DC
	parmw	deltaX          ;offset in X
	parmw	deltaY          ;offset in Y
cBegin
	ValidDebug?	hDC,OBJ_DC,OBJ_METADC

	mov	ax,hDC                  ;if hDC is NOT valid
	or	ax,ax                   ;exit with a 0
	jz	short ExitOffsetVisRgn

	mov	si,ax
	VNotify? si,bx
	LMHtoP	di,si                   ;si = pointer to the DC
	mov	ax,hVisRgn[di]          ;get VisRgn of the DC
	cCall	RGOffset,<ax,deltaX,deltaY>  ;perform actual offset
	cCall	CInvalidateClip,<si>    ;invalidate former clip region
	cCall	ComputeRaoRgn,<si>	;compute new clip region
					; and return region type in ax.
ExitOffsetVisRgn:
cEnd


;--------------------------Public-Routine-------------------------------;
;
; BOOL NEAR RGOffset (HRGN hRgn, INTEGER xDelta, INTEGER yDelta)
;
; Offset the region by the given deltas inside the actual data
; structure.  For each of the scans in the region, offset the
; defining top and bottom with deltaY and then offset each of the
; horizontal runs' extents with deltaX
;
; Return: ax = 0 if point is not in rectangle.
;	  ax = 1 if it is.
;
; Warnings:
;
; Effects: rgnBBox
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; BOOL NEAR RGOffset (HRGN hRgn, INTEGER xDelta, INTEGER yDelta)
; {
;   pRgn = LMHtoBP(hRgn);
;   if (cScns = pRgn->rgnSCnt) {
;
;	// offset region's defining box by (xDelta, yDelta)
;
;	pRgn->rgnBBox.top    += yDelta;
;	pRgn->rgnBBox.bottom += yDelta;
;	pRgn->rgnBBox.left   += xDelta;
;	pRgn->rgnBBox.right  += xDelta;
;
;	// for each of the scans in the region, offset the defining top
;	// and bottom with deltaY and then offset each of the horizontal
;	// runs's extents with deltaX.
;
;	pRun = (BPINT)&pRgn->rgnScnList;
;	while (cScns--) {
;	    cRuns = *pRun++;
;	    *pRun++ += yDelta;
;	    *pRun++ += yDelta;
;	    while (cRuns--)
;		*pRun++ += xDelta;
;	}
;   }
;   return TRUE;			   // return TRUE always
; }
;-----------------------------------------------------------------------;

cProc   RGOffset,<NEAR,PUBLIC>,<si,di,ds>

	parmw	hRgn			;handle to the region to be offset
	parmw	xDelta			;offset in x
	parmw	yDelta			;offset in y

cBegin
	mov	si,hRgn
	stupds				;Setup ds to address region heap
	LMHtoP	si			;si =  pointer to the region

;Manipulate region data

	mov	dx,[si].rgnSCnt		;dx = region scan count
	or	dx,dx
	jz	short ExitRGOffset	;0 length, so nothing to do
	mov	bx,yDelta               ;bx = yDelta
	mov	ax,xDelta               ;ax = xDelta
	add	[si].rgnBBox.top,bx	;offset the region's defining box
	add	[si].rgnBBox.bottom,bx	;by the given deltas
	add	[si].rgnBBox.left,ax
	add	[si].rgnBBox.right,ax
	lea	di,[si].rgnScnList	;*di = first scan node in region

OffsetScan:                             ;for each scan in the region
	add	[di].scnPntTop,bx	;..scan.top += deltaY
	add	[di].scnPntBottom,bx	;..scan.bottom += deltaY
	mov	cx,[di].scnPntCnt	;..cx = # runs in scan node
	lea	di,[di].scnPntsX	;..*di = 1st Xinterval in scan node

OffsetScanRun:
	add	[di],ax                 ;....offset scan's horizontal markers
	inc	di			;....by deltaX
	inc	di
	loop	OffsetScanRun		;....for each run in the scan
	inc	di			;..Skip over scnPtCntToo
	inc	di
	dec	dx
	jnz	OffsetScan		;..Do all scans

ExitRGOffset:
	mov	ax,1                    ;Always return TRUE
cEnd


;cProc	 IRectVisibleOld,<FAR,PUBLIC>
;
;;	 parmw	 hDC			 ;the DC in question
;;	 parmd	 lpPoints		 ;ptr to point
;;	 localv  xyPt,%(SIZE RECT)	 ;RECT struc for working with points
;
;cBegin nogen
;	 mov	 cl,1			 ; to get old behavior in StuffInRegion
;	jmps	RectVisibleCommon
;cEnd nogen

;cProc	 IRectVisible,<FAR,PUBLIC>
;
;	parmw	hDC			;the DC in question
;	parmd	lpPoints		;ptr to point
;	localv	xyPt,%(SIZE RECT)	;RECT struc for working with points
;
;cBegin nogen
;	 xor	 cx,cx			 ; to new old behavior in StuffInRegion
;	 errn$	 RectVisibleCommon
;cEnd nogen

;--------------------------Public-Routine-------------------------------;
;
; BOOL API RectVisible (HDC hDC, LPRECT lpRect)
;
; SDK function to determine whether ANY part of the rectangle *lpRect
; lies within the clipping region of the display context hDC.
; The rectangle is tested against every rectangular sub-region,
; that is, scan-node rectangle, of the DC's visible region.  If
; an overlap is discovered at any point, TRUE is returned.
;
; Return: ax = 0 if no intersection or if invalid region handle.
;	  ax = 1 if any part of rectangle is visible in DC.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; BOOL FAR PASCAL IRectVisible (HDC hDC, LPPOINT lpPoints)
; {
;   if (!hDC) return FALSE;
;   else
;   {
;	xyPt = *lpPoints;		// local copy
;
;	// convert from logical to screen points
;
;	if (point count == 1) LPtoSP(hDC, (LPPOINT)&xyPt, 1);
;	else		      LPtoSP(hDC, (LPPOINT)&xyPt, 2);
;
;	// determine if any point of region is in given DC.
;
;	pDC = (DCTYPE *)LMHtoP(hDC);
;	StuffInRegion(pDC->hRaoClip, (LPPOINT)&xyPt);
;
;	return (is point in DC?)
;   }
; }
;-----------------------------------------------------------------------;

labelFP <PUBLIC,RectVisible_ehh>

cProc	IRectVisible,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC			;the DC in question
	parmd	lpPoints		;ptr to point
	localv	xyPt,%(SIZE RECT)	;RECT struc for working with points

cBegin
	ValidDebug?	hDC,OBJ_DC,OBJ_METADC	;check if the hdc is valid
	mov	ax,hDC
	or	ax,ax
	jz	short rv_exit		;hDC not valid: return ax = 0
	VNotify? ax,bx

	push	ds			;Save ds while we copy the points
	push	ss
	pop	es
	lea	di,xyPt 		; ES:DI => local rectangle structure.
	lds	si,lpPoints		; DS:SI => coordinates to be copied.
	movsw				; Copy point 1 into local structure
	movsw				; x and y
	movsw				; Copy point 2 into local structure
	movsw

	pop	ds			;Recover DS:dgroup
	lea	di,xyPt 		;*ss:di = point
	FarPtr	lpThePoint,ss,di
	push	cx
	cCall	LPtoSP,<hDC,lpThePoint,2> ;convert point to screen coords
	pop	cx
	mov	si,hDC
	LMHtoP	si			;*si = DC
	push	ss:[bp][4]		; push sel of calling segment
	cCall	GetExpWinVer
	xor	cx,cx
	cmp	ax,300h
	ja	@F
	inc	cx
@@:	cCall	<far ptr StuffInRegion>,<hRaoClip[si],lpThePoint>
					;determine if point is in region
	                                ;1 --> in region, 0 --> outside
rv_exit:				;return the resulting value

cEnd


;--------------------------Public-Routine-------------------------------;
;
; BOOL API IEqualRgn (HRGN hRgn1, HRGN hRgn2)
;
; SDK function to determine if the given regions are exactly identical,
; i.e., literal copies of each other, except for the region header
; (ilObjHead).  Checks word by word for identicality.
;
; Return: ax = 0 if not identical or invalid region handle.
;	  ax = 1 if regions are identical.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; BOOL API IEqualRgn (HRGN hRgn1, HRGN hRgn2)
; {
;   // return error code if either handle invalid.
;
;   if (!hRgn1 || !hRgn2) return(FALSE);
;   else
;   {
;	// make sure both regions are the same size.
;
;	pRG1 = (PRGN)LMHtoP(hRgn1);
;	pRG2 = (PRGN)LMHtoP(hRgn2);
;
;	// return FALSE if regions are differents size.
;
;	if (pRG1->rgnSize != pRG2->rgnSize)
;	    return(FALSE);
;	else
;	{    // do a word for word comparison to see if regions are ident
;
;	    wordcount = pRG1->rgnSize - rgnSize;
;
;	    while(wordcount--)
;	    {
;		// compare each word, return false if mismatch found.
;
;		compare a word;
;		if (different) return(FALSE);
;	    }
;	    return TRUE;    // all words are the same.
;	}
;   }
; }
;-----------------------------------------------------------------------;

cProc	IEqualRgn,<FAR,PUBLIC,LOADDS>,<si,di>
	parmw	hRgn1           ;handle to region 1
	parmw	hRgn2           ;handle to region 2

cBegin

;Manipulate region data

	stupds				;ds:RGNDATA
	Valid?	hRgn1,ExitEqualRegion,OBJ_RGN
	_movzx	_esi,bx			;*_esi = region 1
	Valid?  hRgn2,ExitEqualRegion,OBJ_RGN
	_movzx	_edi,bx			;*_edi = region 2


;Since both handles are OK, check to see both regions are the same size

	push	ds
	pop	es			;es:RGNDATA
	cld
	xor	ax,ax			;Default not equal

ifdef	N386
	add	esi,size ilObjHead	;Move pointers past object headers
	add	edi,size ilObjHead
	movzx	ecx,[esi] 		;ecx = # bytes in region 1
	sub	ecx,size ilObjHead + 2	;sub header size since don't compare
	cmpsw				;Compare region sizes to get dword bdy
	jne	short ExitEqualRegion
	shr	ecx,2			;Compare dwords
	repe	cmpsd			;Zowie!
else
	mov	bx,size ilObjHead	;bx = size of ilObjHead (0ah bytes)
	add	si,bx			;Move pointers past object headers
	add	di,bx
	mov	cx,[si] 		;cx = # bytes of region 1
	sub	cx,bx			;Sub header size since don't compare
	shr	cx,1			;cx = # words of region 1
	repe	cmpsw			;Compare regions, including count
endif
	jne	short ExitEqualRegion 	;Not equal
	inc	ax                      ;Equal

ExitEqualRegion:

cEnd


;--------------------------Public-Routine-------------------------------;
;
; BOOL FAR InRegion (HRGN hRgn, LPPOINT lpPoint)
;
; Determines if the point *lpPoint is in the region *pRG by stepping
; through each of the region's scan rectangles and checking if the
; point is inside. If so, the point is in the region.  Unless the
; point lies above the region, only an exhaustive search provides a
; negative answer.  This routine amounts to a simplified version of
; RgnWalk that applies to a single point.
;
; Perhaps check BBox first??
;
; Return: ax = 0 if point not in region.
;	  al = 1 if point is in region.
;
; Warnings:
;
; Effects:
;
; History:
;  August 10, 1991	-by-	Murray Sargent III  [v-murrs]
;	Changed from pRgn to hRgn (affects setpixel.asm)
;  17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;  21-Jan-1987 17:40:19	-by-	Paul Klingler	    [paulk]
;	Removed need for PtInRect and uses only registers now
;-----------------------------------------------------------------------;

cProc	InRegion,<FAR,PUBLIC>,<si,di>
	parmw	hRgn			;pointer to the region
	parmd	lpPoint                 ;long pointer to the point

cBegin
	cld
	lds	si,lpPoint
	lodsw
	xchg	bx,ax			;bx = x coordinate of the point
	lodsw
	xchg	di,ax			;di = y coordinate of the point


;Manipulate region data

	stupds				;ds:RGNDATA
	mov	si,hRgn			;hRgn = handle to region
	LMHtoP	si			;*si = region
	mov	dx,[si].rgnSCnt		;dx = scan count
	lea	si,[si].rgnScnList	;*si = scan list

InRegionFEScan:                         ;For each 'scan' in the region
	or	dx,dx
	jz	short OutSideRegion	;When scan count = 0 we're done
	dec	dx
	lodsw				;First see if within range vertically
	xchg	cx,ax			;cx = scnPntCnt (# x coords in scan)
	lodsw				;ax = scnPntTop
	cmp	di,ax			;Point above scnPntTop ?
	jl	short OutSideRegion	;Yes, can't be in region
	lodsw				;ax = scnPntBottom
	cmp	di,ax			;Point below scnPntBottom ?
	jl	short SearchScan	;Yes, go search thru scan node
	add	si,cx			;cx = # x coords, which are words
	add	si,cx			;Bypass them

BypassScnPtCntToo:
	inc	si			;Bypass scnPtCntToo at end of scan
	inc	si
	jmp	InRegionFEScan		;Go check next scan node


;Point is between the top and bottom of this scan, so search horizontally

SearchScan:
	shr	cx,1			;cx = # of x pairs

SearchScan10:
	lodsw				;ax = current scan rect left
	cmp	bx,ax			;If point x coord < scnX.left
	jl	short OutSideRegion	; it's outside the region
	lodsw				;ax = current scan rect right
	cmp	bx,ax			;If point x coord < scnX.right
	jl	short ItsInTheRegion	; it's in the region
	loop	SearchScan10		;Search whole scan node
	jmp	BypassScnPtCntToo	;Not in scan node, go check next node

OutSideRegion:
	xor	ax,ax
	jmp	short ExitInRegion

ItsInTheRegion:
	mov	al,1
ExitInRegion:

cEnd


;--------------------------Public-Routine-------------------------------;
;
; BOOL API IRectInRegionOld (HRGN hRgn, LPRECT lpPoints)
;
; SDK function to determines if any part of a rectangle is in a given
; region. StuffInRegion does the real work: RectInRegion basically
; just sets up the rectangle in screen coordinates.
;
; Return: ax = 0 if no part of rectangle is in the region.
;	  ax = 1 if part of the rectangle is in the region.
;
; Warnings:
;
; Effects:
;
; History:
;  17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

;cProc	 IRectInRegionOld,<FAR,PUBLIC,LOADDS>
;
;;	 parmw	 hRgn
;;	 parmd	 lpPoints
;
;cBegin nogen
;
;	 mov	 cl,1
;	 jmps	 StuffInRegion
;
;cEnd nogen

;--------------------------Public-Routine-------------------------------;
;
; BOOL API IRectInRegion (HRGN hRgn, LPRECT lpPoints)
;
; SDK function to determines if any part of a rectangle is in a given
; region. StuffInRegion does the real work: RectInRegion basically
; just sets up the rectangle in screen coordinates.
; We don't want to mess with the points either, in 3.0 and below
; the lower right is inc'ed, this is wrong.
;
;
; Return: ax = 0 if no part of rectangle is in the region.
;	  ax = 1 if part of the rectangle is in the region.
;
; Warnings:
;
; Effects:
;
; History:
;  Sun 03-Nov-1991 12:13:18  -by-  David N. Weise  [davidw]
; Fixed the off by one bug.
;-----------------------------------------------------------------------;

labelFP <PUBLIC, RectInRegion_ehh>
cProc	IRectInRegion,<FAR,PUBLIC,LOADDS>

;	parmw	hRgn
;	parmd	lpPoints

cBegin nogen

	mov	bx,sp
	push	ss:[bx][2]		; push sel of calling segment
	cCall	GetExpWinVer
	xor	cx,cx
	cmp	ax,300h
	ja	@F
	inc	cx
@@:	errn$	StuffInRegion

cEnd nogen

;--------------------------Public-Routine-------------------------------;
;
; BOOL FAR PASCAL StuffInRegion (HRGN hRgn, LPPOINT lpPoints)
;
; Determines if any point of a given rect is within the region hRgn
;
; Return: ax = 0 if point is not in region.
;	  ax = 1 if point is in region.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; BOOL FAR PASCAL StuffInRegion (HRGN hRgn, LPPOINT lpPoints)
; {
;   if (!hRgn) return(FALSE);			// return FALSE if null handle
;   pRgn = (PRGN)LMHtoP(hRgn);
;
;   // Define region state with one scan node and cx + 1 points
;
;   regionState = *lpRect... ;
;   return (RgnWalk(&regionState));		// Any point is in region ?
; }
;-----------------------------------------------------------------------;

cProc	StuffInRegion,<FAR,PUBLIC>,<si,di>
	parmw	hRgn
	parmd	lpPoints

	localv	regionState,%(SIZE RGNSTATE)
cBegin
	stupds				;ds:RGNDATA (for validity check only)
	ValidDebug?	hRgn,OBJ_RGN,OBJ_RGN
	mov	ax,hRgn
	or	ax,ax			;Nonnull HRGN ?
	jz	short errStuffInRegion	;No, return with ax = 0
	cld				;Setup region state for RgnWalk
	push	ss
	pop	es
	lea	di,regionState		;*es:di = current region state
	stosw				;rgsHRgn
	mov	ax,WALKDOWN + WALKRIGHT + DOINTERSECTION + STARTWALK
	stosw				;rgsFlags = ax

	lds	si,lpPoints		;*ds:si = point(s)
	movsw				;rgsInterRect.left = left
	movsw				;rgsInterRect.top = top
	lodsw				;Get lower right point
	mov	dx,ax			;dx = right
	lodsw				;ax = bottom

;Be sure (dx, ax) is the lower right point (August 15, 1991)
;Seems to be desirable, but will anything break that depends on rgnwalks
;current handling of backward rect's ?

	cmp	dx,[si-8]		;X2 > X1 ?
	jg	short @F		;Yes
	xchg	dx,es:[di-4]
@@:	cmp	ax,[si-6]		;Y2 > Y1 ?
	jg	short @F		;Yes
	xchg	ax,es:[di-2]
@@:

; inc bottom and right for point and for possible 0 extent rects
; we can do this because the RgnWalk test is exclusive on bottom right

	jcxz	short @F		;bug fix, inc or not?
	inc	ax			;ax = bottom
	inc	dx			;dx = right
@@:	xchg	ax,dx
	stosw				;rgsInterRect.right = right
	xchg	ax,dx
	stosw				;rgsInterRect.bottom = left

	lea	di,regionState		;*es:di = current region state
	cCall	RgnWalk,<di>		;Look for the intersections
					;NOTE: RgnWalk assumes state is on ss
errStuffInRegion:

cEnd


;--------------------------Public-Routine-------------------------------;
;
; BOOL API IPtVisible (HDC hDC, INTEGER x, INTEGER y)
;
; SDK function to specify whether the point (x, y) is within the
; clipping region of the display context hDC.
;
; Method: calls PtInRgn() to determine if the point (x, y) is in
; the region LMHtoP(hDC).hRaoClip.
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  July 25, 1991 by Murray Sargent III [v-murrs] converted C version
;	to a few lines of asm and made comment block niftier (!)
;  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
;	Added this nifty comment block.
;-----------------------------------------------------------------------;

cProc	IPtVisible,<FAR,PUBLIC>
;	parmw	hDC
;	parmw	<x, y>

cBegin	nogen

	mov	cl,1			;Need hDC and logical to screen xform
	jmp	short PtInRgn0
	
cEnd	nogen


;--------------------------Public-Routine-------------------------------;
;
; BOOL API IPtInRegion (HRGN hRgn, INTEGER x, INTEGER y)
;
; SDK function to specify whether the point (x, y) is in the region
; hRgn.
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  July 25, 1991 by Murray Sargent III [v-murrs] converted to asm
;	and made it niftier
;  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
;	Added this nifty comment block.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; BOOL API IPtInRegion (HRGN hRgn, INTEGER x, INTEGER y)
; {
;     INTEGER sts = FALSE;
;     POINT   xyPt;
;     REGISTER BPRGN     pRgn;
; 
;     if (Valid(hRgn, OBJ_RGN, OBJ_RGN))
;     {
;         pRgn = (BPRGN)LMHtoP((BPRGN)hRgn);
;         xyPt.xcoord   = x;
;         xyPt.ycoord   = y;
;         sts = InRegion(pRgn, (LPPOINT) & xyPt);
;     }
;     return sts;
; }
;-----------------------------------------------------------------------;

cProc	IPtInRegion,<FAR,PUBLIC>

;	parmw	hRgn
;	parmw	x
;	parmw	y

cBegin	nogen
	xor	cx,cx			;No hDC and logical to screen xform's
	errn$	PtInRgn0
cEnd	nogen


;The common code for PtVisible and PtInRegion follows

PtInRgn0:

cProc	PtInRgn,<FAR,PUBLIC,LOADDS>,<si,di>
	parmW	hRgn			;(hDC for PtVisible)
	parmW	x
	parmW	y

cBegin
	mov	ax,x			;Reorder as a point struc
	xchg	ax,y
	mov	x,ax
	lea	di,y	 		;*ss:di = point
	FarPtr	lpThePoint,ss,di
	jcxz	short PtInR2		;PtInRegion

;PtVisible preamble: convert from logical to screen coords and
;set hRgn = LMHtoP((HDC)hRgn).hRaoClip
;
;NOTE: Up to mov hRgn,ax, hRgn is actually an HDC.

	Valid?	hRgn,ExitPtInRgn,OBJ_DC,OBJ_METADC
	cCall	LPtoSP,<hRgn,lpThePoint,1> ;Convert point to screen coords
	mov	si,hRgn
	LMHtoP	si			;*si = DC
	mov	ax,[si].hRaoClip	;ax = handle to RaoClip region
	mov	hRgn,ax			;Now hRgn is an HRGN

PtInR2:	stupds				;ds:RGNDATA
	Valid?	hRgn,ExitPtInRgn,OBJ_RGN	;bx = pRgn
	cCall	InRegion,<hRgn,lpThePoint> ;Point in region ?

ExitPtInRgn:

cEnd

if 0

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL RectVisible(hDC, lpRect)
; LOCALHANDLE	 hDC;
; LPRECT	 lpRect;
;
; Determines if ANY part of the given rectangle is visible in
; the given DC.  the rectangle is tested against every rectangular
; sub-region (that is, 'scan') of the DC's visible region.  if
; an overlap is discovered at any point, TRUE is returned.
;
; Return: AX = 0 if no overlap or if invalid handle region.
;	  AX = 1 if part of rectangle is in visible part of DC.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; BOOL FAR PASCAL RectVisible(hDC, lpRect)
; LOCALHANDLE	 hDC;
; LPRECT	 lpRect;
; {
;   // return error code if invalid handle to Display Context.
;
;   if (hDC == 0)
;   {
;	return(FALSE);
;   }
;
;   else
;   {
;	pDC = (DCTYPE *)LMHtoP(hDC);
;	pRG = (PRGN)LMHtoP(pDC->hRaoClip);
;
;	// get local copy of rectangle.
;
;	altRect = *lpRect;
;
;	// convert coordinates from logical to screen coordinates.
;
;	LPtoSP(hDC, (LPPOINT)&altRect, 2);
;
;	// make sure the scan count is non-zero.
;
;	if(cScns = pRG->rgnSCnt)
;	{
;	    pRun = (INTEGER *)&pRG->rgnScnList[0];
;
;	    // for each run of each scan check overlap.
;
;	    while(cScns--)		// run through scan list
;	    {
;		cRuns = *pRun++;	// number of runs in this scan
;		tRect.top    = *pRun++;
;		tRect.bottom = *pRun++;
;		while (cRuns--) 	// through all runs in scan
;		{
;		    cRuns--;
;		    tRect.left	= *pRun++;
;		    tRect.right = *pRun++;
;
;		    // check for overlap.
;
;		    if(tRect.right  > altRect.left
;		      && tRect.left   < altRect.right
;		      && tRect.bottom > altRect.top
;		      && tRect.top    < altRect.bottom)
;		    {
;			flag = TRUE;
;			goto GETOUT;
;		    }
;		}
;		pRun++; 	    091686...  account for PtCntToo
;	    }
;	    // no overlap found.
;	    flag = FALSE;
;	}
;   }
;   GETOUT:
;   return(flag);
; }
;-----------------------------------------------------------------------;

cProc	IRectVisible,<FAR,PUBLIC,LOADDS>,<si,di>

        parmw   hdc                     ;handle to the DC
        parmd   lpRect                  ;rectangle which might be visible

        localv  altRect,%(SIZE RECT)    ;local copy of rectangle
        localw  cScans                          ;counter

cBegin
	Valid?	hdc,ExitRectVisible,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,hdc

DoVisibleCheck:
        mov     bx,hRaoClip[bx]
        LMHtoP  si,bx                   ;si = pointer to the RaoClip

        push    si                      ;save pointer to RaoClip
        push    ds                      ;save data segment pointer
        lds     si,lpRect               ;source: offset and segment of lpRect
        lea     di,altRect              ;dest: offset of altRect
        mov     ax,ss                   ;      segment is stack segment
        mov     es,ax                   ;      (can't use a straight mov)

        movsw                           ;source: lpRect
        movsw                           ;destination: altRect (on stack)
        movsw                           ;... copy the rect extents
        movsw
        pop     ds                      ;restore data segment
        pop     si                      ;restore pointer to RaoClip

        mov     ax,2                    ;convert the rectangle to screen
        lea     di,altRect              ;coordinates from logical coords
        FarPtr  lpTheAltRect,ss,di
        cCall   LPtoSP,<hdc,lpTheAltRect,ax>

        mov     ax,rgnSCnt[si]          ;get scan count
        or      ax,ax
        jz      ExitRectVisible         ;if scan count is 0, exit with FALSE
        mov     cScans,ax               ;save scan count

        lea     di,rgnScnList[si]       ;di = pointer to scan list
ForEachScan:
        mov     ax,cScans               ;for each scan
        or      ax,ax                   ;..exit loop if count is 0
        jz      ExitRectVisible         ;..(return value = 0, no overlap)
        dec     cScans                  ;..decrement scan count

        mov     cx,[di]                 ;..number of runs in this scan
        add     di,2                    ;..(also set up for run loop below)
        mov     dx,[di]                 ;..dx = tRect.top
        add     di,2
        mov     si,[di]                 ;..si = tRect.bottom
        add     di,2

        inc     cx                      ;..adjust run count (off-by-1 error)
ForEachRun:                             ;..for each run in scan
        loop    ForEachRun$1            ;....continue while there are still run
	add	di,2			;....091686... jump over PtCntToo
        jmp     ForEachScan             ;....exit when out of runs
ForEachRun$1:                           ;....   (go on to next scan set)
        dec     cx                      ;....each loop reduces count by 2
        mov     bx,[di]                 ;....bx = tRect.left
        add     di,2
        mov     ax,[di]                 ;....ax = tRect.right
        add     di,2

        cmp     ax,altRect.left         ;....tRect.right to the left of rect?
        jle     ForEachRun              ;....no overlap with this run
        cmp     bx,altRect.right        ;....tRect.left to the right of rect?
        jge     ForEachRun              ;....no overlap with this run
        cmp     si,altRect.top          ;....tRect.bottom on top of rect?
        jle     ForEachRun              ;....no overlap with this run
        cmp     dx,altRect.bottom       ;....tRect.top under rect?
        jge     ForEachRun              ;....no overlap with this run

	mov	ax,1			;....overlap found.
                                        ;exit both loops, return TRUE
ExitRectVisible:
cEnd
endif

sEnd    code
end
