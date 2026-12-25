;****************************Module*Header******************************\
; Module Name: polygon.c
;
; nonresident polygon simulation.
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Nonresident polygon simulation.
;***********************************************************************/

	.xlist
	include cmacros.inc
	include gditype.inc
	include gdiobj.inc
	include gdimacro.inc
	include gdisim.inc
	include gdimeta.inc
	include	gdixform.inc
	include gdidc.inc
        include gdimem.inc
	.list

        externFP GlobalAlloc
	externFP GlobalLock
	externFP GlobalUnlock
	externFP GlobalFree

	externFP FarLPtoSP			; XLATE.ASM
	externFP GetPolyFillMode		; GETSTUFF.ASM
	externFP FarGDIGlobalAlloc		; HELPER.ASM
	externFP CheckMetaFile			; METAHACK.ASM

sBegin data

; table for temp buffer management
TBufStatus db   (TBUF_NUMBUFTYPES * TBUF_INCREMENT) dup(0)
        
sEnd data

createSeg _POLYGON,nres,byte,public,CODE
sBegin  nres

externFP PolygonGuts2				; POLYHELP.C


assumes cs,nres
assumes ds,data

;**************************Private*Routine*******************************\
; LPSTR FAR PASCAL farLockTempBuffer(wBufType, dwSize)
; WORD wBufType (TBUF_*)
; DWORD dwSize  (bytes)
;
; Locks down a discardable memory block at least dwSize bytes long.  
;
; Return Value: DX:AX = far pointer to memory block if successful.
;                     = 0:TBUFERR_INUSE if memory block already being used.
;                     = 0:TBUFERR_NOMEM if memory allocation failed.
; Effects: ?
;
; Warnings: ?
;
; History:
;  Sun Oct 27, 1991 04:45:00p by Ken Sykes [kensy]
; Stole this nifty comment block.
;***********************************************************************/

cProc	farLockTempBuffer,<PUBLIC,FAR>,<>
        parmW	wBufType
        parmD	dwSize
cBegin 
        cCall   LockTempBuffer,<wBufType,dwSize>
cEnd 


;**************************Private*Routine*******************************\
; LPSTR NEAR PASCAL LockTempBuffer(wBufType, dwSize)
; WORD wBufType (TBUF_*)
; DWORD dwSize  (bytes)
;
; Locks down a discardable memory block at least dwSize bytes long.  
;
; Return Value: DX:AX = far pointer to memory block if successful.
;                     = 0:TBUFERR_INUSE if memory block already being used.
;                     = 0:TBUFERR_NOMEM if memory allocation failed.
; Effects: ?
;
; Warnings: ?
;
; History:
;  Sun Oct 27, 1991 04:45:00p by Ken Sykes [kensy]
; Stole this nifty comment block.
;***********************************************************************/

cProc	LockTempBuffer,<PUBLIC,NEAR>,<si,di>
        parmW	wBufType
        parmD	dwSize
cBegin 
        mov     si,wBufType             ; make si point to array entry
        add     si,dataOFFSET TBufStatus

        mov     ax,[si].TBufInUse       ; check to see if buffer is used
        or      ax,ax
        jnz     LTB_Fail_INUSE          ; return error code if used

        mov     di,[si].hTBuf           ; see if a buffer exists already
        or      di,di
        jz      LTB_Alloc

        mov     dx,dwSize.hi            ; make sure size is big enough
        mov     ax,dwSize.lo            ;
        cmp     dx,[si].TBufSize.hi     ;
        jb      LTB_CheckLock           ; yup, make sure it isn't discarded
        ja      LTB_FreeOld             ; nope, get rid of old buffer
        cmp     ax,[si].TBufSize.lo
        ja      LTB_FreeOld             ; nope, get rid of old buffer

LTB_CheckLock:
        cCall   GlobalLock,<di>
        or      dx,dx                   ; free if lock fails
        jz      LTB_FreeOld

        inc     [si].TBufInUse          ; buffer all set.  Update use count
        jmps    LTB_Exit                ; and exit.

LTB_FreeOld:
        xor     ax,ax                   ; failed so clear out entry
        mov     [si].hTBuf,ax
        mov     [si].TBufSize.hi,ax     ;
        mov     [si].TBufSize.lo,ax     ;
        mov     [si].TBufInUse,ax       ;
        cCall   GlobalFree,<di>

LTB_Alloc:
        mov     ax,GMEM_MOVEABLE or GMEM_DISCARDABLE or GMEM_DDESHARE
        cCall   GlobalAlloc,<ax,dwSize>
        or      ax,ax
        jz      LTB_Fail_NOMEM

        mov     di,ax
        cCall   GlobalLock,<di>         ; try locking down again
        or      dx,dx
        jz      LTB_Fail_NOMEM2

LTB_Succeed:
        mov     [si].hTBuf,di           ; save info in buffer
        mov     bx,dwSize.hi            ;
        mov     [si].TBufSize.hi,bx     ;
        mov     bx,dwSize.lo            ;
        mov     [si].TBufSize.lo,bx     ;
        inc     [si].TBufInUse          ;

LTB_Exit:
cEnd 

LTB_Fail_INUSE:
        DebugErr    DBF_ERROR, "Discardable temp buffer busy"
        xor     dx,dx                   ; make selector 0
        mov     ax,TBUFERR_INUSE        ; error code
        jmps    LTB_Exit

LTB_Fail_NOMEM2:        
        cCall   GlobalFree,<di>         ; no luck.  Just give it up!

LTB_Fail_NOMEM:
        xor     dx,dx                   ; make selector 0
        mov     ax,TBUFERR_NOMEM        ; error code
        jmps    LTB_Exit


;**************************Private*Routine*******************************\
; void FAR PASCAL farUnlockTempBuffer(wBufType)
; WORD wBufType (TBUF_*)
;
; Unlocks a discardable memory block previously locked by LockTempBuffer.
;
; Return Value: none
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Sun Oct 27, 1991 04:45:00p by Ken Sykes [kensy]
; Stole this nifty comment block.
;***********************************************************************/

cProc	farUnlockTempBuffer,<PUBLIC,FAR>,<>
        parmW   wBufType
cBegin 
        cCall   UnlockTempBuffer,<wBufType>
cEnd 


;**************************Private*Routine*******************************\
; void NEAR PASCAL UnlockTempBuffer(wBufType)
; WORD wBufType (TBUF_*)
;
; Unlocks a discardable memory block previously locked by LockTempBuffer.
;
; Return Value: none
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Sun Oct 27, 1991 04:45:00p by Ken Sykes [kensy]
; Stole this nifty comment block.
;***********************************************************************/

cProc	UnlockTempBuffer,<PUBLIC,NEAR>,<>
        parmW   wBufType
cBegin 
        mov     bx,wBufType                     
        mov     cx,TBufStatus[bx].TBufInUse        ; decrement usage count
        jcxz    UTB_Exit

        dec     cx
        mov     TBufStatus[bx].TBufInUse,cx
        mov     ax,TBufStatus[bx].hTBuf         ; unlock buffer
        cCall   GlobalUnlock,<ax>

UTB_Exit:
cEnd 

;**************************Public*Routine*******************************\
; BOOL FAR PASCAL Polygon(hDC, lpPoints, Count)
; LOCALHANDLE	  hDC;
; LPPOINT		  lpPoints;
; INTEGER		  Count;
;
; (Short description of the procedure)
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
; Added this nifty comment block.
;***********************************************************************/

cProc	IPolygon,<PUBLIC,FAR,LOADDS>,<di>
	parmW	hDC
	parmD	lpPoints
	parmW	cPoints
cBegin
	mov	di,hDC
	Valid?	di, p_exit, OBJ_DC, OBJ_METAFILE
	TMetaFile? di, METAPOLYGON, p_exit
	VNotify? di,bx
	cCall	GetPolyFillMode,<di>
	xor	bx,bx			;lpNumPoints = NULL
	cCall	<far ptr PolygonGuts>,<di,lpPoints,bx,bx,cPoints,ax>
p_exit:
cEnd


;**************************Public*Routine*******************************\
; BOOL FAR PASCAL PolyPolygon(hDC, lpPoints, lpNumPoints, Count)
; LOCALHANDLE	  hDC;
; LPPOINT    	  lpPoints;
; LPINT		  lpNumPoints;
; INTEGER    	  Count;
;
; (Short description of the procedure)
;
; This call be used to draw a series of disjoint polygons. Count provide the
; number of polygons in the call. lpNumPoints is an array of integers, each
; entry providing the number of entries in the points array for that polygon
; and lpPoints point to an array of point structure which has the coordinates
; of the vertices of each of the polygons stacked one after the other.
;
; Restrictions:
;
;	.  All polygons MUST close on themselves, this is not checked for in
;	   the code and would lead to undesirable effects if this assumption
;	   were not to be true.		
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Tue Apr 19, 1989 06:24:45p by Amit Chatterjee [amitc]
;  introduced this call and modified the support functions to implement
;  it.
;  Monday 16-October-1989 9:17   -by-   Ron Gery [rong]
;	removed the ALTERNATE only restriction
;***********************************************************************/

cProc	IPolyPolygon,<PUBLIC,FAR,LOADDS>,<di>
	parmW	hDC			;display DC
	parmD	lpPoints		;a collection of points for all polys
	parmD	lpNumPoints		;collection of pts in each polygon
	parmW	cPoints			;number of polygons

cBegin
	cmp	cPoints, 0		;if there are no points exit now!
	je	pp_exit
	mov	di,hDC
	Valid?	di, pp_exit, OBJ_DC, OBJ_METAFILE
	TMetaFile? di, METAPOLYPOLYGON, pp_exit
	VNotify? di,bx
	cCall	GetPolyFillMode,<di>	; get the current fill mode
	cCall	<far ptr PolygonGuts>,<di,lpPoints,lpNumPoints,cPoints,ax>
pp_exit:
cEnd

;*************************Begin*Proc*Header*****************************\
; BOOL FAR PASCAL PolygonGuts(hDC, lpPoints,lpNumPoints,Count, Mode)
; LOCALHANDLE	  hDC;
; LPPOINT	  lpPoints;
; LPINT		  lpNumPoints ;
; REGISTER INTEGER    Count;
; INTEGER	  Mode;
;
; (Short description of the procedure)
;
; Effects: ?
;
; Warnings: ?
;
; History:
;
;  Tue Apr 18, 1989 10:36:35a by Amit Chatterjee [amitc]
; Modified parameter list to include lpNumPoints -- which is NULL always unless
; the call is from PolyPolygon, in which case the actual number of points in
; lpPoints array has to be obtained by summing up cPoints entries in lpNumPoints
;
;  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
; Added this nifty comment block.
;
;  Tue Dec 30, 1986 2:00:00p by Paul Klingler [paulk]
; Now passes a long pointer of type POLY to PolygonGuts2
;
;  Tue Jul 14, 1987 2:00:00p by Ron Gery [rong]
; Changed to use GLOBAL alloc so that we can lock it down properly
;***********************************************************************/

cProc	PolygonGuts,<PUBLIC,FAR>,<di,si>
	parmW	hDC
	parmD	lpPoints
	parmD	lpNumPoints
	parmW	cPoints
	parmW	Mode

	localW	realCount
cBegin

;----------------------------------------------------------------------------;
; if lpNumPoints is not NULL, then the call is from PolyPolygon. So to find  ;
; the actual number of points we have to add the number of points in each.   ;
;----------------------------------------------------------------------------;

	mov	si,cPoints		; get num points passed in
	mov	realCount,si

	les	di,lpNumPoints		; ES:DI points to the array
	mov	ax,es
	or	ax,di			;is it NULL
	jz	num_points_obtained	;si has the number of points

; loop through the NumPoints array, counting the number of points .

	mov	cx,si			; number of polygons
	xor	si,si			; fill hold number of points here

polypoly_count_points:

	add	si,es:[di]		; add numpoints in next polygon
	add	di,2			; poistion at next node
	loop	polypoly_count_points	; loop through all the nodes

num_points_obtained:

; Get a buffer for the points.

	xor	ax,ax			; assume failure
	cmp	si,(0FFFFh / 4) - 2	; are there too many points?
	jbe	not_too_many
too_few:
	jmp	pg_exit
not_too_many:
	inc	ax			; assume success
	cmp	si,2
	jb	too_few
	mov	ax,si
	inc	ax			; extra point for closure
	shl	ax,1
	shl	ax,1
	.errnz	(SIZE PTTYPE - 4)
	add	ax,SIZE POLY
	xor	dx,dx
        regptr  dwSize,dx,ax
        cCall   LockTempBuffer,<TBUF_POINTS,dwSize>
	or	dx,dx
	jz	pg_exit
	mov	es,dx
	mov	di,polyPoints

	mov	cx,si
	mov	bx,si
	dec	bx
	shl	bx,1
	shl	bx,1
	.errnz	(SIZE PTTYPE - 4)
	push	ds
	lds	si,lpPoints

;----------------------------------------------------------------------------;
; For PolyPolygon call each polygon should be a closed set of points and we  ;
; donot do any validations on this. Comparing the last point with the first  ;
; does not make any sense for such a call, but we would still let the code   ;
; fall through as it does not do us any harm.				     ;
;----------------------------------------------------------------------------;

	cmp	lpNumPoints.sel, 0	;let's not be brain-dead.  leave
	jne	not_closed		;realCount alone in case of polypolygon
	mov	ax,[si].xcoord
	cmp	ax,[si][bx].xcoord
	jnz	not_closed
	mov	ax,[si].ycoord
	cmp	ax,[si][bx].ycoord
	jnz	not_closed
	dec	cx
	mov	realCount,cx		; actual number of points went down
not_closed:

; Copy points to GDI space.

	mov	dx,cx			; remember point count
	shl	cx,1
	.errnz	(SIZE PTTYPE - 4)
	cld
	rep	movsw
	pop	ds

; If we are doing a polygon (rather than a region) transform the points.

	mov	di,hDC
	or	di,di
	jz	a_region
	mov	ax,polyPoints
	push	es
	farptr	lpPolyP,es,ax
	cCall	farLPtoSP,<di,lpPolyP,dx>
	pop	es
a_region:

; Call PolygonGuts2 to do either a polygon or a polygon region.

;----------------------------------------------------------------------------;
; The polySize field in the POLY structure will have the number of points in ;
; the case of a normal Polygon call, but will hold the number of polygons in ;
; case of a PolyPolygon call. In any case, realCount has what we want ;
;----------------------------------------------------------------------------;

	mov	ax,realCount
	mov	es:[polysize],ax
	xor	ax,ax
	farptr	lpPolyP,es,ax
	cCall	PolygonGuts2,<di,lpPolyP,lpNumPoints,Mode>
	push	ax
        cCall   UnlockTempBuffer,<TBUF_POINTS>
	pop	ax
pg_exit:

cEnd


sEnd

end
