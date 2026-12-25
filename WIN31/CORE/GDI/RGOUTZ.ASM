;***************************Module*Header*************************************
;
; Module name:		rgoutz.asm
;
; Modules:
;	BOOL FAR PASCAL BltRegion  (HDC hDC, HRGN hRgn)
;	BOOL API 	IInvertRgn (HDC hDC, HRGN hRgn)
;
; Translated from rgout2.c by GunterZ
;
; Copyright (c) 1985-1988 Microsoft Corporation
;
; Modules in this file set the rop to DSTINVERT and determine the area to be
; inverted.
;
; History:
;	July 25, 1991 Murray Sargent III (v-murrs) - put regions into own seg
;
;*****************************************************************************


.xlist
include cmacros.inc
include gdimacro.inc
include gditype.inc
include gdiinfo.inc
include gdidc.inc
include gdirgn.inc
include gdiobj.inc
include gdixform.inc
include gdimeta.inc
include	amacros.inc
include gdibrush.inc
include gdipen.inc
include gdimisc.h
.list

externDP    Two2Three			; array of rops

externFP    BitBlt			; Functions Called
externFP    GetStockObject
externFP    SelectObject
externFP    Rectangle
externFP    CheckMetaFile
externFP    SetRop2

ifdef DEBUG
externFP    ValidateHandle
endif

sBegin      code

;***************************Public*Routine************************************
;
;BOOL API IInvertRgn(HDC hDC, HRGN hRgn)
;
; Translated from rgout2.c by GunterZ
; Created 10-13-88
;
; Description:
;
; SDK function to invert the colors in the region hRgn.  InvertRgn checks
; for valid handles first. If they are good, it checks whether a metafile
; is to be processed.  Otherwise it sets the rop to DSTINVERT, calls
; BltRegion, and restores the old rop.
;
; Calls BltRegion to do the actual work and returns BltRegion's return value.
;
;*****************************************************************************

assumes cs, CODE
assumes ds, nothing
assumes es, nothing


cProc	IInvertRgn <FAR, PUBLIC,LOADDS>, <si, di>
	parmW	hDC
	parmW	hRgn

cBegin
	mov	si,hDC
	Valid?	si,EndInvertRgn OBJ_DC,OBJ_METAFILE   ;Handles OK ?
	TMetaFile?  si,METAINVERTREGION,EndInvertRgn ;Do any metafile stuff

	svupds					;ds:RGNDATA
	mov	di,hRgn
	Valid?	di,EndInvertRgn,OBJ_RGN
	rstrds

	cCall	SetRop2,<si,R2_NOT>		;Set it to DSTINVERT
	push	si				;Push arg for SetRop2 below
	push	ax				;Push arg for SetRop2 below
	push	si				;push hDC
	push	di				;push hRgn
	push	cs				;BltRegion far returns
	call	near ptr BltRegion		;Invert the region
	xchg	di,ax				;Save the return value
	cCall	SetRop2				;<hDC,OldRop2> on stack
	xchg	ax,di				;Return BltRegion's ret value

EndInvertRgn:

cEnd


;**************************Public*Routine*************************************
;
; BOOL FAR PASCAL BltRegion (HDC hDC, HRGN hRgn)
;
; Translated from rgout2.c by GunterZ
; Created   10-14-88
;
; Description:
;
;	This routine blt's the region hRgn onto the DC hDC.  All
;	coordinates involved are device coords, and the region is
;	blt'ed "in place".
;
;	This routine is called by PaintRgn, FillRgn, and InvertRgn. It
;	routine always uses the current brush. The mix is taken from
;	the ROP2 in the draw mode.
;
;	Basic scheme:  get intersection of given region with the DC's
;	clip region, then set this intersection up as the DC's clip region
;	and BitBlt it onto itself.  Why? Well, we can only blt the
;	given region, hence we make it the clip region (BitBlt works on a
;	rectangular area), and since we want to do clipping as well, we need
;	to intersect the region with the DC's clip region to get the actual
;	region involved in the blt.
;
;	12/14/91 [amitc].
;       When a Rectangle call is used to fill the region, the right and bottom
; 	coordinates will be bumped up by 1 so that successive rectangle calls
;	will tile properly. This is done to compensate for a bug in the 
;	Rectangle code (call it a feature) which will leave of two cols and
;	two scans from the right and bottom when a NULL pen is used.
;       
;       10/27/91 [amitc].
;       We will now fill the rectangular strips of the region with a RECTANGLE
;	call if the following conditions are met:
;	     (1) ROP_2 is not R2_NOT (InvertRgn uses this).
;	     (2) The selected brush is a HATCH brush.
;	     (3) The background mode is transparent.
;	This is done to fill the region transparently (winbug # 3518).
;
;	August 15, 1991
;	This scheme is not actually used: BitBlt does a region walk
;	against the using the RaoClip region.  Higher speed might be achieved
;	by performing an intersection and doing an OEMBitBlt.
;
; Calls BitBlt with DSTINVERT rop
;
;*****************************************************************************


assumes cs, CODE
assumes ds, DATA
assumes es, nothing

BR_USE_BITBLT		equ	0	;use BitBlt to fill region
BR_USE_RECTANGLE	equ	1	;use Rectangle to fill region

cProc	BltRegion <FAR, PUBLIC>, <si, di>
	parmW	hDC
	parmW	hRgn
	localW	InScans
	localW	<lrophi, lroplow>
	localW	y1
	localW	height
	localW	hOldPen
	localB	BRFlags

cBegin
	mov	di,hRgn
	or	di,di
	jmpz	ReturnTrue
	mov	si,hDC
	VNotify? si,bx
	LMHtoP	si			;pDC in si

	mov	hOldPen,0		;initialize. Used for calls to rectangle.
	mov	BRFlags,BR_USE_BITBLT	;assume bitblt can be used.

; check to see if we need to fill the region with a rectangle call (see
; comments in the header).
;
; -amitc- 10/27/91.

	mov	ax,[si].phDrwMode.Rop2	;bx = index into rop table
	cmp	ax,R2_NOT		;brush is not involved for DST INVERT
	jz	BR_UseBitBlt		;will use BitBlt
	mov	bx,[si].hLBrush		;get logical brush handle
	LMHtoP	bx			;pointer to logical brush structure
	cmp	[bx].ilBrushOverhead.lbStyle,BS_HATCHED
	jnz	BR_UseBitBlt		;will use BitBlt for non hatch-brush
	cmp	[si].phDrwMode.bkMode,OPAQUE
	jz	BR_UseBitBlt		;can use BitBlt in opaque mode
	mov	BRFlags,BR_USE_RECTANGLE;call Rectangle instead of BitBlt.

; if the type of pen selected in the DC is not NULL, select in a NULL_PEN.

	mov	bx,[si].hLPen		;get logical pen handle
	LMHtoP	bx			;pointer to logical pen structure
	cmp	[bx].ilPenOverhead.lopnStyle,LS_NOLINE
	jz	BR_Continue		;DC has a NULL_PEN in it.

; save current pen and select in a NULL_PEN

	cCall	GetStockObject, <NULL_PEN>
	cCall	SelectObject, <hDC, ax>
	mov	hOldPen,ax		;save original pen.
	jmp	short BR_Continue

BR_UseBitBlt:

;Setup lrop while ds:dgroup. AX has Rop2 code.

	mov	bx,ax			;bx = index into rop table
	shl	bx,2			;bx = offset for LONG objects
	mov	ax,word ptr Two2Three[bx-4]
	mov	lroplow,ax		;Store low word
	mov	ax,word ptr Two2Three[bx-2]
	mov	lrophi,ax		;High word

BR_Continue:

;Why do we clip against the RaoClip region when BitBlt does too?
;August 15, 1991

	mov	bx,[si].hRaoClip
	stupds				;ds:RGNDATA
	LLock	di
	LMHtoP	bx			;*bx = Rao Clip region 
	LMHtoP	di			;*di = region
	xor	ax,ax			;Return ax=0 if the next test fail
	or	[bx].rgnSCnt,ax		;LMHtoBP(pdc->hRaoClip)->rgnSCnt == 0?
	jz	OutBltRegion		;Return ax = 0
	mov	dx,[di].rgnSCnt		;dx = pRgn->rgnSCnt
	or	dx,dx
	jz	OutBltRegion		;Return ax = 0
	mov	InScans,dx		;Keep InScans for loop below
	lea	si,[di].rgnScnList	;si: pointer to 1st scan node

WhileBltRegion: 			;Process next scan line
	lodsw				;ax = # scnPntsX
	shr	ax,1			;ax = # scnPntsX pairs
	xchg	di,ax			;Save it for loop counter
	lodsw
	mov	y1,ax			;y1 = scnPntTop
	xchg	bx,ax			;bx = scnPntTop
	lodsw				;ax = scnPntBottom
	sub	ax,bx			;ax = scnPntBottom - scnPntTop
	mov	height,ax		;Save it for BitBlt

ForBltRegion:				;set up parameters for BitBlt call
	push	hDC			;hDC
	lodsw				;ax = x1
	mov	bx,ax
	push	bx			;X
	push	y1			;Y
	lodsw				;ax = x2
	cmp	BRFlags,BR_USE_RECTANGLE
	jz	BR_Rectangle		;use Rectangle instead of BitBlt
	sub	ax,bx
	push	ax			;nWidth
	push	height			;nHeight
	xor	ax,ax
	push	ax			;hSrcDC = NULL
	push	ax			;XSrc = NULL
	push	ax			;YSrc = NULL
	push	lrophi
	push	lroplow			;dwRop
	call	BitBlt			;Need to convert to screen coords...

BR_NextStrip:
	dec	di			; regions are in screen coords
	jnz	ForBltRegion		;Blt all scnPntsX pairs

EndForBltRegion:
	inc	si			;Bypass scnPtCntToo
	inc	si
	dec	InScans
	jnz	WhileBltRegion		;Blt all scan lines
	jmp	short ReturnTrue	;done.

BR_Rectangle:

; hDC, X1, Y1 already on stack, AX has X2. We will bump the right and bottom
; of the rectangle calls by one. This is done so that successive rectangle 
; calls that share the same bottom or right edge will tile properly. The 
; rectangle code has a bug when used with NULL pens. It leaves off two row
; from the bottom and two coloumns from the right. We cannot change this 
; behaviour as it will break other apps. We will compensate for this 
; behaviour here.

	inc	ax			;bump the right
	push	ax			;X2
	mov	ax,height
	add	ax,y1			
	inc	ax			;bump the bottom.
	push	ax			;Y2
	call	Rectangle		;fill (x1:y1) to (x2:y2)
	jmp	short BR_NextStrip	;do the next strip

ReturnTrue:
	mov	ax,1			;we're done ... return 1
OutBltRegion:

; if the pen was selected out of the DC, select it back in.
	
	cmp	hOldPen,0		;did we select the pen out ?
	jz	BR_Done			;no.
	save	<ax>			;save return value
	cCall	SelectObject,<hDC,hOldPen>

BR_Done:
	mov	di,hRgn
	lUnlock di
EndBltRegion:

cEnd

sEnd
end
