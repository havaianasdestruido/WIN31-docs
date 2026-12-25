	title	Output Manager Region Clipper
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: clipman.asm
;
; Clipline routines
; 
; void NEAR		CInvalidateClip(HDC hDC);
; WORD NEAR		ComputeRaoRgn(HDC hDC);
; HRGN NEAR		CopyRgnNew(ax)
; short FAR PASCAL	ExcludeVisRect(HDC hDC, short RectTopX,
;			   short RectTopY, short RectBotX, short RectBotY);
; short FAR PASCAL	GetRgnBox(HRGN hRgn, LPRECT lpRect);
; short API		IExcludeClipRect(HDC hDC, short RectTopX,
;			   short RectTopY, short RectBotX, short RectBotY);
; short API		IGetClipBox(HDC hDC, LPRECT lpRect);
; short API		IIntersectClipRect(HDC hDC, short RectTopX,
;			   short RectTopY, short RectBotX, short RectBotY);
; short FAR PASCAL	IntersectVisRect(HDC hDC, short RectTopX,
;			   short RectTopY, short RectBotX, short RectBotY);
; int API		ISelectClipRgn(HDC hDC, HRGN hRgn);
; WORD NEAR		qRgnTyp(bx)
; short FAR PASCAL	RectStuff(HDC hDC, short RectTopX, short RectTopY,
;			   short RectBotX, short RectBotY);
; WORD NEAR		RGNType(HRGN hRgn);
; short FAR PASCAL	SelectVisRgn(HDC hDC, HRGN hRgn);
;
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;
; History:
;  August 6, 1991	-by-	Murray Sargent III [v-murrs]
;	Moved region references to separate segment and added comments...
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdiobj.inc
	include gdixform.inc
	include gditype.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdirgn.inc
	include	gdibitm.inc
	include gdimeta.inc
	include gdimem.inc
	.list

;	GDI internal assembly procedures defined elsewhere

	extrn	DC2LC:near
	extrn	LC2DC:near
	extrn	InvalidateClip:near	;Invalidate clip regions

;	GDI internal 'C' type procedures defined elsewhere

	externFP CheckMetaFile		;Record into metafile
	externFP CombineRgn		;Works with relative forms
	externFP CreateRectRgn		;Create a rectangular region
	externFP FreeObject		;Free a local object
	externFP LocalAlloc		;Allocate local object
	externNP RGCopy 		;Copy a region
	externNP RGOffset		;Offset an absolute rgn
	externNP RGRect 		;Create a rectangular region
	externFP RGNew			;Create a new region

sBegin	code
assumes cs,code
assumes ds,data
page

;--------------------------Public-Routine-------------------------------;
;
; int API ISelectClipRgn(HDC hDC, HRGN hRgn)
;
; The clip region hRgn for the DC hDC is selected as the user clip region.
; The new physical clip region will be calculated.
;
; Type of clip region is returned in ax if OK, else FALSE is
; returned in ax.
;
; Return: ax = 0 if error.
;	  ax = type of physical clip region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 17:46:26	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; int API ISelectClipRgn(HDC hDC, HRGN hRgn)
; {
;   // if hRgn = NULL, then there is no reason to validate handle.
;
;   if (!hRgn)
;	valid?(ax,OBJ_RGN);
;
;   // return FALSE if invalid handle to Display Context.
;
;   if (!hDC)
;	return(FALSE);
;
;   else
;   {
;	pDC = (DCTYPE *)LMHtoP(hDC);
;
;	// get handle to old region.
;
;	if ((hClipRgn = pDC->hClipRgn) == NULL)
;	{
;	    // if setting to NULL, then finish up.
;
;	    if (!hRgn)
;		goto scr250;
;	    // create copy of the new region.
;
;	    if (!CopyRgnNew)
;		return(FALSE);
;	    // set handle to region.
;
;	    hClipRgn = ax;
;	    goto scr200;
;	}
;
;	if (!hRgn)	    // we're setting rgn to NULL.
;	    goto scr300;
;
;	// if copy fails return error.
;
;	if (!RGCopy(hClipRgn,hRgn))
;	    return(FALSE);
;
;scr200:
;	RGOffset(pDC->hClipRgn,pDC->DCOrgX,pDC->DCOrgY); // do the offset //
;
;scr250:
;	ComputeRaoRgn(hDC);		// compute new clip region. //
;	return(region type in ax);
;
;scr300:
;	// user region exists, but we're setting it to NULL.  Delete
;	// old hClipRgn before we call ComputeRaoRgn.
;
;	FreeObject(hClipRgn);
;	hClipRgn = NULL;
;	goto scr250;
;   }
; }
;-----------------------------------------------------------------------;

cProc ISelectClipRgn,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC			;Handle to the DC
	parmw	hRgn

cBegin
	GDIRequestSem
	mov	di,hRgn
	or	di,di			; hRgn == NULL ?
	jz	scr030			; Yes, no need to validate.
	ValidDebug?	di,OBJ_RGN
        xor     ax,ax			;Default FALSE
	stupds	,es			;es:RGNDATA
	mov	di,es:[di]		; LMHtoP ES
        mov     bx,es:[di].ilObjType
        and     bx,NOT OBJ_FLAGS
        cmp     bx,OBJ_RGN
        je	scr030
	jmp	screxit

scr030:	mov	si,hDC
	Valid?	si,screxit,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? si,METASELECTOBJECT,screxit
	VNotify? si,bx
        mov     si,bx                   ; --> DC
	mov	cx,hRgn 		; cx == hRgn
	mov	ax,[si].hClipRgn	; Get handle to old clip region
	or	ax,ax			; Is there an old region?
	jnz	scr100			;  Yes

	jcxz	scr400			; if setting to NULL, then finish up.

	xchg	ax,cx			; get hrgn into ax
	call	CopyRgnNew		; Create copy of new region
	jz	screxit 		; Failed, return error
	mov	hClipRgn[si],ax 	; Set handle to region

        ifdef   DEBUG
        mov     bx,ax                   ; zero out the owner because the
        LMHtoP  bx                      ; region was allocated by GDI, not
        mov     [bx].ilObjTask,0        ; the calling application.
        endif;  DEBUG

	jmps	scr200			; Go compute physical region

scr100:	jcxz	scr300			; we're setting rgn to NULL
	cCall	RGCopy,<ax,cx>		; Copy the supplied region
	or	ax,ax
	jz	screxit 		; Copy failed, error

scr200:	cCall	RGOffset,<hClipRgn[si],DCOrgX[si],DCOrgY[si]>
	jmps	scr400

; User rgn exists, but we're setting it to NULL. Delete old hClipRgn
; before we call ComputeRaoRgn.

scr300:	xchg	cx,hClipRgn[si] 	; hClip == NULL, cx == old hClip
	cCall	FreeObject,<cx> 	; throw out the existing clip rgn
scr400: cCall	ComputeRaoRgn,<hDC>

screxit:
	GDIClearSem

cEnd

;--------------------------Public-Routine-------------------------------;
;
; short FAR PASCAL SelectVisRgn(HDC hDC, HRGN hRgn)
;
; Select visible region.  Type of region is returned in ax if OK, else
; FALSE is returned in ax.
;
; Return: ax = 0 if error.
;	  ax = type of physical clip region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 17:46:26	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short FAR PASCAL SelectVisRgn(HDC hDC, HRGN hRgn)
; {
;   pDC = (DCTYPE *)LMHtoP(hDC);
;
;   // if regions are the same, no need to make copy.
;
;   if(pDC->hVisRgn != hRgn)
;   {
;	if (hVisRgn == hRaoClip)
;	    LUnlock(hVisRgn);	    // unlock the region //
;
;	pRgn = (BPRGN)LMHtoBP(hVisRgn);
;	RGCopy(hVisRgn,hRgn);	    // now copy in the region //
;
;	if (hVisRgn == hRaoClip)
;	    LLock(hVisRgn);	    // lock down the region again //
;   }
;	InvalidateClip(hDC);	    // invalidate physical clip regions //
;	ComputeRaoRgn(hDC);	    // compute new clip region //
;	return RGNType(hVisRgn);    // return type of region
; }
;-----------------------------------------------------------------------;

cProc	SelectVisRgn,<FAR,PUBLIC,EXPORTED>,<si,di>

	parmw	hDC			;Handle to the DC
	parmw	hRgn

cBegin
	GDIRequestSem
	ValidDebug? hDC,OBJ_DC,OBJ_METADC

	mov	si,hDC
	VNotify? si,bx
	LMHtoP	si			;*si = DC

	mov	bx,[si].hVisRgn 	;Get hRgn to change
	cmp	bx,hRgn			;Same as one we're setting?
	jz	svr600			;Yes- no need to make copy then.
	cmp	bx,[si].hRaoClip	;If hVisRgn == hRaoClip, then unlock
	mov	ax,ds
	stupds				;ds:RGNDATA
	jnz	svr200
	LUnlock bx

svr200: LMHtoP	bx			; bx = pRgn
	push	[bx]			; Save link to next region on stack
	push	ds
	mov	ds,ax
	cCall	RGCopy,<[si].hVisRgn,hRgn>  ; Now copy in the region
	mov	bx,[si].hVisRgn 	; get region again
	cmp	bx,[si].hRaoClip	; If hVisRgn==hRaoClip, lock down again
	mov	ax,ds
	pop	ds
	jnz	svr250
	LLock	bx

svr250: LMHtoP	bx
	pop	[bx]			; restore link
	mov	ds,ax
svr600: call	InvalidateClip		; Invalidate physical clip regions
	cCall	ComputeRaoRgn,<hDC>

svrexit:
	GDIClearSem

cEnd

;--------------------------Public-Routine-------------------------------;
;
; short FAR PASCAL IntersectVisRect(HDC hDC, short RectTopX, short RectTopY,
;					     short RectBotX, short RectBotY)
;
; The given rectangle is intersected with the vis region.
; All saved levels of the DC will have their physical clip
; regions invalidated. The type of region is returned in ax if OK,
; else FALSE is returned in ax.
;
; Return: ax = 0 if error.
;	  ax = type of physical clip region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 17:46:26	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short FAR PASCAL IntersectVisRect(HDC hDC, short RectTopX, short RectTopY,
;					     short RectBotX, short RectBotY)
; {
;   // set flag for intersection, and jump into the middle
;   // ExcludeVisRect.
;
;   set CL = RGN_AND;
;   jumpnext;
; }
;-----------------------------------------------------------------------;

cProc	IntersectVisRect,<FAR,PUBLIC,EXPORTED>

;	parmw	hDC
;	parmw	RectTopX
;	parmw	RectTopY
;	parmw	RectBotX
;	parmw	RectBotY

cBegin	nogen

	mov	cl,RGN_AND			;Will intersect
	jmpnext

cEnd	nogen
page

;--------------------------Public-Routine-------------------------------;
;
; short FAR PASCAL ExcludeVisRect(HDC hDC, short RectTopX, short RectTopY,
;					   short RectBotX, short RectBotY)
;
; The given rectangle is excluded from the vis region.
; All saved levels of the DC will have their physical clip
; regions invalidated.	The type of region is returned in ax if OK,
; else FALSE is returned in ax.
;
; Return: ax = 0 if error.
;	  ax = type of physical clip region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 17:46:26	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short FAR PASCAL ExcludeVisRect(HDC hDC, short RectTopX, short RectTopY,
;					   short RectBotX, short RectBotY)
; {
;   // set flags for DIFF and hVisRgn, then jump to RectStuff.
;
;   CL = RGN_DIFF;
;   CH = hVisRgn;
;   jump to RectStuff;
; }
;-----------------------------------------------------------------------;

cProc	ExcludeVisRect,<FAR,PUBLIC,EXPORTED>

;	parmw	hDC
;	parmw	RectTopX
;	parmw	RectTopY
;	parmw	RectBotX
;	parmw	RectBotY

cBegin	nogen

	mov	cl,RGN_DIFF		;Will exclude
	jmpnext stop			;End of jmp chain
	mov	ch,hVisRgn		;Will alter the vis region
	jmps	RectStuff		;Go do real stuff

cEnd	nogen

;--------------------------Public-Routine-------------------------------;
;
; short API IIntersectClipRect(HDC hDC, short RectTopX, short RectTopY,
;					short RectBotX, short RectBotY)
;
; The given rectangle is intersected with the user's region.
; The type of region is returned in ax if OK, else FALSE is
; returned in ax.
;
; Return: ax = 0 if error.
;	  ax = type of physical clip region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 16:30:07	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short API IIntersectClipRect(HDC hDC, short RectTopX, short RectTopY,
;					short RectBotX, short RectBotY)
; {
;   // set flag for intersection, then jump into the middle of
;   // ExcludeClipRect1.
;
;   CL = RGN_AND;
;   DX = METAINTERSECTCLIPRECT;
;   jump to ExcludeClipRect1;
; }
;-----------------------------------------------------------------------;

cProc	IIntersectClipRect,<FAR,PUBLIC>

;	parmw	hDC
;	parmw	RectTopX
;	parmw	RectTopY
;	parmw	RectBotX
;	parmw	RectBotY

cBegin	nogen

	mov	cl,RGN_AND		;Will intersect
	mov	dx,METAINTERSECTCLIPRECT;Set metafile magic number
	jmps	ExcludeClipRect1	;continue here

cEnd	nogen

;--------------------------Public-Routine-------------------------------;
;
; short API IExcludeClipRect(HDC hDC, short RectTopX, short RectTopY,
;				      short RectBotX, short RectBotY)
;
; The given rectangle is excluded from the user's region.
; The type of region is returned in ax if OK, else FALSE
; is returned in ax.
;
; Return: ax = 0 if error.
;	  ax = type of physical clip region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 16:30:07	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short API IExcludeClipRect(HDC hDC, short RectTopX, short RectTopY,
;				      short RectBotX, short RectBotY)
; {
;   // set flags for DIFF and hClipRgn, then jump to RectStuff.
;
;   CL = RGN_DIFF;
;   DX = METAEXCLUDECLIPRECT;
;   CH = hClipRgn;
; }
;-----------------------------------------------------------------------;

cProc	IExcludeClipRect,<FAR,PUBLIC,EXPORTED>

;	parmw	hDC
;	parmw	RectTopX
;	parmw	RectTopY
;	parmw	RectBotX
;	parmw	RectBotY

cBegin	nogen

	mov	cl,RGN_DIFF		;Will exclude
	mov	dx,METAEXCLUDECLIPRECT	;Set metafile magic number

ExcludeClipRect1:
	mov	ch,hClipRgn		;Will alter the user clip region
;	jmp	RectStuff
	errn$	rectStuff

cEnd	nogen

;--------------------------Public-Routine-------------------------------;
;
; short FAR PASCAL RectStuff(HDC hDC, short RectTopX, short RectTopY,
;				      short RectBotX, short RectBotY)
;
; The given clip region is either intersected or excluded
; with a given rectangle, and the results saved as the new
; clip region.
;
; If the region to be affected is the user's region, then
; the metafile code will be called if needed at the start.
; Also, if there isn't a user region to begin with, the
; size from the GDIInfo will be used.  The given rectangle
; will be in user coords, so they will have to be translated.
; !!! if DC is a bitmap, grab coords of bitmap for this region.
;
; If the region to be affected is the vis region, then all
; saved levels of the DC will have their physical clip regions
; invalidated.	Also, the coordinates will be in device coords,
; so they won't have to be transformed.
;
; The type of region is returned in ax if OK, else FALSE is
; returned in ax.
;
; Entry: CL = logical operation to perform.
;	 CH = offset of handle to change.
;	 DX = metafile magic number if user region.
;
; Return: ax = 0 if error.
;	  ax = type of physical clip region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 17:46:26	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short FAR PASCAL RectStuff(HDC hDC, short RectTopX, short RectTopY,
;				      short RectBotX, short RectBotY)
; {
;   // if visible region is being altered, skip metafile and translation.
;
;   if (CH == hVisRgn)
;	goto RectStuff10;
;
;   // The region being altered is the user's clip region.  If the DC
;   // is one of the metafile type DCs, then process it as needed.
;   // Also translate the given points as needed.  If there is no
;   // previous user clip region, then use the device size from the DC
;
;   // process metafile if needed.
;
;   VarAltmetaFile?(hDC,METAEXCLUDECLIPRECT);
;
;   // return FALSE if invalid handle to Display Context.
;
;   if (!hDC)
;	return(FALSE);
;
;   pDC = (DCTYPE *)LMHtoP(hDC);
;
;   // Convert rectangle to screen coordinates.
;
;   DS:SI => hDC;
;   ES:DI => temp rectangle space;
;   CX	  =  2; 		    //	2 points
;   BX	  =  0; 		    // screen coordinates
;   LC2DC;
;
;   // if there is no user clip region, create one.
;
;   if (pDC->hClipRgn == NULL)
;   {
;
;     if (bitmap) {
;	w = width of bitmap;
;	h = height of bitmap;
;     }
;     else {
;	w = width of device;
;	h = height of device;
;     }
;	CreateRectRgn(0,0,w,h)
;	if (failed)
;	    goto RectStuff30;
;	set new hClipRgn;
;   }
;RectStuff10:
;   // convert given rectangle into region.
;
;   RGRect(rectptr);
;   if (failed)
;	goto RectStuff30;
;
;   pDC = (DCTYPE *)LMHtoP(hDC);
;
;   LUnlock(pDC->hRaoClip);	    // unlock hRaoClip //
;
;   CL = style;
;   CH = 0;			    // compute new region //
;   CombineRgn(pDC->hClipRgn,pDC->hClipRgn,hClipRgn,CX);
;
;   LLock(pDC->hRaoClip);	    // relock hRaoClip //
;
;   pRgn = LMHtoBP(hRaoClip);
;
;   if (region type == 0)	    // did we succeed? //
;   {
;	flag = FALSE;
;	goto RectStuff20;
;   }
;
;   ComputeRaoRgn(hDC); 	    // compute new clip region //
;   if (RgnOff == hVisRgn)	    // invalidate all lower level Rao regions
;	InvalidateClip();
;
; RectStuff20:
;   FreeObject(hClipRgn);	     // get rid of temporary region.
;
; RectStuff30:
;   remove rectangle from stack frame;
;   return(flag);
; }
;-----------------------------------------------------------------------;

cProc	RectStuff,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC			;Handle to the DC
	parmw	RectTopX		;The rectangle points
	parmw	RectTopY
	parmw	RectBotX
	parmw	RectBotY

	LocalB	RgnOff			;Region to alter
	LocalB	Style			;Style of clip operation to perform
;	LocalW	MetaNumber,dx		;Don't push this in prologue code

cBegin
	mov	Style,cl		;ParmR
	mov	RgnOff,ch		;ParmR

	GDIRequestSem

	mov	si,hDC			;--> DC
	Valid?	si,exitRectStuff,OBJ_DC,OBJ_METAFILE
	VNotifyPtr? bx,si
	push	RectBotY		;Create temp rectangle on the frame
	push	RectBotX		;(should not cause a problem with
	push	RectTopY		; metafile code since it saves si & di
	push	RectTopX		; and we haven't altered them

	.errnz	Left
	.errnz	Top-Left-2
	.errnz	Right-Top-2
	.errnz	Bottom-Right-2

	mov	si,bx
	cmp	ch,hVisRgn		;Is the visible region being altered?
	je	RectStuff10		;  Yes, skip metafile and translation

;	The region being altered is the user's clip region.  If the DC
;	is one of the metafile type DCs, then process it as needed.
;	Also translate the given points as needed.  If there is no
;	previous user clip region, then use the device size from the DC

	TAltMetaFile? hDC,dx,RectStuff30	;Process metafile if needed.
				
RectStuff5:
	mov	cx,2			;cx = number coordinates to convert
	mov	di,sp			;--> temp rectangle space (es:di)
	push	ss
	pop	es
	xor	bx,bx			;Use screen coords not local (bx = 0)
	call	LC2DC			;Convert rectangle

	xor	ax,ax			;If there is no user clip region,
	or	ax,hClipRgn[si] 	;  then one will have to be created
	jnz	RectStuff10		;There is one

; There is a need to create a default clip region.
; If the DC is the actual device surface, use the device coordinates.
; If DC is a bitmap DC, use the dimensions of that bitmap instead.

	test	[si].DCFlags,DCisMem	; is DC memory DC?
	jz	not_bitmap_dc		;    no.  use device dimensions
	les	bx,[si].lpPDevice
	mov	cx,es:[bx].bmWidth
	mov	dx,es:[bx].bmHeight
	jmps	create_default_region

not_bitmap_dc:
	mov	bx,pPDeviceBlock[si]	;We will use the dimensions in the GDI
	mov	cx,PhysGDIInfo.dpHorzRes[bx]
	mov	dx,PhysGDIInfo.dpVertRes[bx]

create_default_region:
	cCall	CreateRectRgn,<ax,ax,cx,dx>
	or	ax,ax
	jz	RectStuff30		;If we failed, bail out
	mov	hClipRgn[si],ax 	;Set the new clip region

        mov     bx,ax                   ; make object private
        LMHtoP  bx
        or      [bx].ilObjType,ObjPrivate

        ifdef   DEBUG
        mov     [bx].ilObjTask,0        ; zero out owner since app didn't allocate it
        endif;  DEBUG


;	Convert the given rectangle into a region

RectStuff10:
	mov	di,sp			;--> temp rectangle space
	regptr	rectptr,ss,di
	cCall	RGRect,<rectptr>	;Convert rectangle to region
	or	ax,ax
	jz	RectStuff30		;Conversion failed

	mov	di,ax			;Save handle to new region
	xor	bx,bx
	mov	bl,RgnOff		;Set index to which region
	mov	ax,word ptr [bx+si]	;Get handle to correct clip region
	mov	cl,Style
	xor	ch,ch

; For the case where we're modifying hVisRgn and hVisRgn == hRaoClip,
; (i.e., hClipRgn == NULL), we must unlock hRaoClip so the CombineRgn
; can realloc if needed.  When we're done, we have to lock it back down
; and reset pRaoClip as needed.
;
	mov	bx,hRaoClip[si] 	; get hRaoClip
	push	ds
	push	bx			; save for later lock...
	stupds				; ds:RGNDATA
	assumes ds,nothing
	LUnlock bx			; unlock it
	cCall	CombineRgn,<ax,ax,di,cx>;Compute new region
	pop	bx			; reget hRaoClip
	LLock	bx			; lock it down
	pop	ds
	assumes ds,data

;Should be unnecessary now to update pRaoClip (August 12, 1991)
;	stupds	,es			;es:RGNDATA
;	mov	bx,es:[bx]		; get pRaoClip
;	mov	pRaoClip[si],bx 	; and save it away

	or	ax,ax			;Success?
	jz	RectStuff20		;  No, return error

	cCall	ComputeRaoRgn,<hDC>	;Compute new physical clip region
	cmp	RgnOff,hVisRgn		;If visible region, then invalidate
	jne	rectStuff20		;  all lower level Rao regions
	call	InvalidateClip		;Invalidate physical clip regions
					;  (si --> DC for call)
RectStuff20:
	mov	si,ax			;Save region type or error code
	cCall	FreeObject,<di> 	 ;Get rid of the temp region
	mov	ax,si			;Set return code

RectStuff30:
	add	sp,SIZE RECT		;Remove rectangle from frame

exitRectStuff:
	GDIClearSem
cEnd
page


;--------------------------Public-Routine-------------------------------;
;
; WORD NEAR ComputeRaoRgn(HDC hDC)
;
; Computes new physical clip region.  The type of region is returned
; in ax if OK, else FALSE is returned in ax.
;
; Return: ax = 0 if error.
;	  ax = type of region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 17:46:26	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; WORD NEAR ComputeRaoRgn(HDC hDC)
; {
;   pDC = (DCTYPE *)LMHtoP(hDC);
;   LUnlock(pDC->hRaoClip;		// unlock hRaoClip //
;
;   if(pDC->hClipRgn == NULL)		// is user clip region NULL? //
;	goto ccr500;
;
;   // user clip rgn exists. if hVisRgn ==hRaoClip, then one didn't
;   // exist the last time ComputeRaoRgn was called.  in this case,
;   // hVisRgn is in hRaoClip, so we need to create a ne hRaoClip //
;
;   if (hRaoClip == hVisRgn)
;   {
;	RGNew;				// create new hRaoClip //
;	if (hRaoClip == NULL)
;	    return(FALSE);
;   }
;
;   // intersect the regions //
;
;   CombineRgn(hRaoClip,hClipRgn,hVisRgn,RGN_AND);
;   if (region type == NULL)		// did intersection fail? //
;	return(FALSE);
;   goto ccr600;
;
; ccr500:
;   // no clip region exists.  if hVisRgn == hRaoClip, the one existed
;   // the last time ComputeRaoRgn was called (i.e., it just got set to
;   // NULL), so we must destroy hRaoClip and set hRaoClip = hVisRgn. //
;
;   if (hRaoClip != hVisRgn)
;   {
;	FreeObject(hRaoClip);
;	hRaoClip = hVisRgn;
;   }
;
; ccr600:
;   LLock(hRaoClip);			// lock down resulting region //
;   pRgn = LMHtoBP(hRaoClip);
;   RGNType(pRgn->hRaoClip);		// return type of new region //
;   return(region type in ax);
; }
;-----------------------------------------------------------------------;

cProc	ComputeRaoRgn,<NEAR,PUBLIC>,<si,di>

	parmw	hDC			;Handle to the DC
cBegin
	mov	si,hDC			;--> DC
	LMHtoP	si
	mov	bx,hVisRgn[si]		; bx = hVisRgn
	mov	ax,hClipRgn[si] 	; user clip region != NULL?
	mov	di,hRaoClip[si] 	; di = hRaoClip
	stupds	,es
	LUnlockES di			; unlock hRaoClip
	or	ax,ax			; user clip region != NULL?
	jz	ccr500			; no clip rgn

; A user clip rgn exists.  If hVisRgn == hRaoClip, then one didn't exist
; the last time ComputeRaoRgn was called.  In this case, hVisRgn is
; in hRaoClip, so we need to create a new hRaoClip.
;
	cmp	di,bx			; is this a new clip rgn?
	jnz	ccr100
	push	bx			; save hVis & hClip
	push	ax
	call	RGNew			; now create a new rgn for hRaoClip
	xchg	ax,di			; di = new hRaoClip
	pop	ax
	pop	bx

        or      di,di
        jz      ccr_createfailed

        push    bx                      ; mark object private 
        LMHtoP  bx,di
        or      [bx].ilObjType,ObjPrivate

        ifdef   DEBUG
        mov     [bx].ilObjTask,0        ; zero owner since it gets freed with DC
        endif;  DEBUG

        pop     bx

        jmps    ccr99

ccr_createfailed:
	mov	di,hRaoClip[si] 	; no, use the old one
	jmps	ccrfail 		;  lock it and return error
ccr99:

	mov	hRaoClip[si],di 	; store new hRaoClip

ccr100: cCall	CombineRgn,<di,ax,bx,RGN_AND> ; intersect the vis with the
	or	ax,ax			;	clip to get the rao
	jnz	ccr600			; Did the intersection succeed?
	mov	di,hRaoClip[si] 	; no, use the old one
	jmps	ccrfail 		;  lock it and return error

; No clip rgn exists.  If hVisRgn == hRaoClip, then one existed the last time
; ComputeRaoRgn was called (i.e., it just got set to NULL), so we must
; destroy hRaoClip and set hRaoClip = hVisRgn.

ccr500:	cmp	di,bx			;Did we just set clip == NULL?
	jz	ccr600
	cCall	FreeObject,<di>
	mov	di,hVisRgn[si]		;Set hRaoClip == hVisRgn
	mov	hRaoClip[si],di

ccr600:	mov	bx,di
	call	qRgnTyp			;Return ax = type of new region
	jmps	ccrexit

ccrfail:
	xor	ax,ax			;return ax = 0

ccrexit:
	stupds	,es
	LLockES di			;Lock down resulting region
cEnd

page


;--------------------------Public-Routine-------------------------------;
;
; short API IGetClipBox(HDC hDC, LPRECT lpRect)
;
; Returns bounding box and type of region.  The type of region is
; returned in ax if OK, else FALSE is returned in ax.
;
; Return: ax = 0 if error.
;	  ax = type of region if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 16-Dec-1986 17:46:26	-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; short API IGetClipBox(HDC hDC, LPRECT lpRect)
; {
;   // return FALSE if invalid handle to Display Context //
;
;   if (!hDC)
;	return(FALSE);
;
;   pDC = (DCTYPE *)LMHtoP(hDC);
;   lpRect = *pDC->pRaoClip;
;
;   if (rgnSCnt != rgnScnList)
;   {
;	DI => lpRect;
;	BX = 0;
;	CX = 2;
;	DC2LC;				// screen coordinates //
;   }
;
;   RGNType(hRaoClip);			// find type of region //
;   return(region type);
; }
;-----------------------------------------------------------------------;

cProc	IGetClipBox,<FAR,PUBLIC,LOADDS>,<si,di>

	Parmw	      hDC
	Parmd	      lpRect
cBegin
	GDIRequestSem
	Valid?	    hDC,exitGetClipBox,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,hDC

	push	ds
	stupds				;ds:RGNDATA
	mov	si,hRaoClip[bx]
	LMHtoP	si			;*si = RaoClip region
	lea	si,[si].rgnBBox
	les	di,lpRect
	cld
	movsw				;move the bounding box in
	movsw
	movsw
	movsw
	cmp	word ptr (rgnSCnt-rgnScnList)[si],0
	pop	ds			;DS:DATA
	mov	si,bx			;*si = DC
	jz	GetClipBox10
	sub	di,SIZE RECT		; point back to start of rect
	xor	bx,bx			;;org coords are in screen
	mov	cx,2
	call	DC2LC

GetClipBox10:
	cCall	RGNType,<hRaoClip[si]>  ;find type of region

exitGetClipBox:
	GDIClearSem

cEnd

page

;--------------------------Public-Routine-------------------------------;
;
; WORD NEAR RGNType(HRGN hRgn)
;
; Returns type of region.
;   ax = 0 if error, no save performed.
;   ax = 1 if OK and region is NULL.
;   ax = 2 if OK and region is RECTANGLE.
;   ax = 3 if OK and region is COMPLEX.
;
; Warnings:
;
; Effects:
;
; History:
;  16-Dec-1986 		-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; WORD NEAR RGNType(HRGN hRgn)
; {
;   // Determine the type of the region hRgn.  The first word of the
;   // region will be SIZE (RGN) if the region is a rectangle or
;   // NULL, with the second word being the type (0 = NULL, 1 = rect).
;   // if the first word > SIZE (RGN), then the region is complex. //
;
;   pRgn = LMHtoBP(hRGN);
;   if (pRgn->rgnSize > SIZE (RGN))
;	return COMPLEXREGION;
;
;   return pRgn->rgnSCnt++;		// return type of region
; }
;-----------------------------------------------------------------------;

cProc	RGNType,<NEAR,PUBLIC>
	parmw	hRGN			;Handle to the region

cBegin	RGNType

	mov	bx,hRGN
	call	qRGNTyp			;Call quick RGNType
	.errnz	NULLREGION-1
	.errnz	SIMPLEREGION-2

ExitRGNType:

cEnd

;--------------------------Private-Routine-------------------------------;
;
; WORD NEAR qRgnTyp(bx)
;
; Register version of RGNType(hRgn)
;
; Entry: bx = hRgn (handle to a region)
;
; Returns: ax = type of region hRgn bx; *bx = region for hRgn bx
;	   es = selector for region segment	
;
; Changes: ax, bx, es
;
; Created: August 1, 1991
; Author: Murray Sargent III
;
;-----------------------------------------------------------------------;

qRgnTyp proc	near			;Quick internal RGNType routine
	stupds	,es			;es:RGNDATA
qRgnT2:	mov	bx,es:[bx]		;bx = pRgn
qRgnT4:	mov	ax,COMPLEXREGION	;Default complex
	cmp	es:[bx].rgnSize,SIZE RGN	;Complex?
	jg	qRgnT8			;Yes
	mov	ax,es:[bx].rgnSCnt	;Get # of scans
	inc	ax			;Map into return codes
qRgnT8:	ret
qRgnTyp	endp


;--------------------------Public-Routine-------------------------------;
;
; short FAR PASCAL GetRgnBox(HRGN hRgn, LPRECT lpRect)
;
; Returns: *lpRect = bounding box of the region hRgn.
;	   ax	   = type of region.
;
; Warnings:
;
; Effects:
;
; History:
;  August 6, 1991	-by-	Murray Sargent III [v-murrs]
;	Moved here from helper.asm and used internal qRgnTyp function
;  20-Jan-1987		-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetRgnBox,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hRgn	 		;Handle to region
	parmd	lpRect			;--> where to stuff region BBox
cBegin

ifdef   DEBUG
	mov	bx,hRgn			;bx = handle to region
	Valid?	bx,exitGetRgnBox,OBJ_RGN
endif;  DEBUG

	mov	bx,hRgn			;bx = handle to region
	call	qRgnTyp			;ax = region type, *es:bx = region
	push	es
	pop	ds			;ds:RGNDATA
	lea	si,[bx].rgnBBox		;*si = region bounding box
	les	di,lpRect		;--> where to store bounding box
	cld
	movsw				;Move the four coordinates
	movsw
	movsw
	movsw
exitGetRgnBox:
cEnd


;--------------------------Public-Routine-------------------------------;
;
; HRGN NEAR CopyRgnNew(ax)
;
; The given region is copied into a new region structure.  It is marked
; with the private bit to prevent deletion by an application.
;
; Entry: ax = handle to region to copy.
;
; Returns: ax = handle to new region.
;
; Error Returns: ax = 0.
;
; Registers Destroyed: BX, CX, DI, ES, flags
;
; Registers Preserved: SI
;
; Calls: LocalAlloc
;	 RGCopy
;
; History:
;  Tue 16-Dec-1986 16:30:07	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; HRGN NEAR CopyRgnNew(ax)
; {
;   pRgn = LMHtoBP(hSrcRgn);
;   LocalAlloc(pRgn->RgnSize);		// allocate space for new region //
;
;   if (allocation OK)
;	RGCopy(hDstRgn,hSrcRgn);	// copy into new dest region //
;
;   return(handle to new region);
; }
;-----------------------------------------------------------------------;

	public	CopyRgnNew

CopyRgnNew	proc	near
	push	ds
	push	si			;Don't trash si
	stupds				;ds:RGNDATA
	xchg	si,ax
	LMHtoP	bx,si			;Get space for new region
	cCall	LocalAlloc,<LMEM_MOVEABLE,[bx].rgnSize>
	jcxz	CopyRgnNew1		;Allocation failure

        mov     bx,ax                   ; mark object private
        LMHtoP  bx
        mov     [bx].ilObjType,ObjPrivate+OBJ_RGN

        ifdef   DEBUG
        push    di                      ; making new region so assign owner
        mov     di,ax
        LMHtoP  bx,si
        mov     ax,[bx].ilObjTask       ; get owner of object we're copying
        LMHtoP  bx,di
        mov     [bx].ilObjTask,ax
        mov     ax,di
        pop     di
        endif;  DEBUG

	Save	<ax>
	cCall	RGCopy,<ax,si>		;Copy region (shouldn't fail)

CopyRgnNew1:
	pop	si			;Caller might like this restored
	pop	ds
	or	ax,ax			;Set/clear 'Z'
	ret

CopyRgnNew	endp

;--------------------------Public-Routine-------------------------------;
;
; void NEAR CInvalidateClip(HDC hDC)
;
; All lower levels of the DC will have their clip regions invalidated
; via the ClipDirty flag.
;
; Warnings:
;
; Effects:
;   return (current level of DC);
;
; History:
;  16-Dec-1986  	-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

cProc	CInvalidateClip,<NEAR,PUBLIC>,<si>

	parmw	hDC
cBegin
	mov	si,hDC
	LMHtoP	si
	call	InvalidateClip
cEnd


sEnd	Code

end
