	title Patbl

;*************************Module*Header***************************************
;
; Module Name:		Patbl.asm
;
; GDI application level BitBlt and PatBlt routines
;
; void NEAR	   BltBmp      (HDC pDDC, int nDestX, int nDestY, HDC pSrcDev,
;				DWORD dwRop3)
; void FAR	   BltBmpFar   (HDC pDDC, int nDestX, int nDestY, HDC pSrcDev,
;				DWORD dwRop3)
; BOOL FAR PASCAL  BltProcess  (HDC hDDC, int dx, int dy, int dxe, int dye,
;				HDC hSDC, int sx, int sy, int sxe, int sye,
;				DWORD rop) (cx)
; BOOL API	   IBitBlt     (HDC hDDC, int dx, int dy, int dxe, int dye,
;				HDC hSDC, int sx, int sy, DWORD rop)
; BOOL API	   IPatBlt     (HDC hDDC, int dx, int dy, int dxExt,int dyExt,
;				DWORD rop)
; void API	   IR	       (HRGN hRgn, WORD rgnFlags)
; BOOL API	   IStretchBlt (HDC hDDC, int dx, int dy, int dxe, int dye,
;				HDC hSDC, int sx, int sy, int sxe, int sye,
;				DWORD rop)
; BOOL FAR PASCAL  SimpleBitBlt(HDC hDDC, int dx, int dy, int dxExt,int dyExt,
;				HDC hSDC, int sx, int sy, DWORD rop)
;
; PatBlt is used to fill the client area with a pattern (brush).
; PatBlt calls BitBlt to do the actual work.  BitBlt in turn calls BltProcess
; or StretchBlt.
;
; Translated from patblt.c by GunterZ
;
; Created 10-6-88
;
; Copyright (c) 1985-1988 Microsoft Corporation
;
; History:
;  August 2, 1991   -by-   Murray Sargent III
;	manipulated PatBlt and BitBlt stack frames to be able to jump directly
;	to main routines without creating an additional stack frame
;
;*****************************************************************************

FIREWALLS = 0

.xlist
include cmacros.inc
include gdimacro.inc
include gditype.inc
include gdiinfo.inc
include gdidc.inc
include gdirgn.inc
include gdiobj.inc
include gdimeta.inc
include gdibitm.inc
include njmp.mac
.list

DSTISDEV	equ	1
SRCISDEV	equ	2
DSTISCOLOR	equ	4
SRCISCOLOR	equ	8

BLTP_BITBLT	equ	1		;BltProcess called from BitBlt
BLTP_STRETCHBLT	equ	2		;BltProcess called from StretchBlt

clientData  struc
    srcRect	    db	(SIZE  RECT) DUP (?)
    bSDC	    dw	?
    rasterOp	    dd	?
    pLDev	    dw	?
    lpDrawMode	    dd	?
    lpDDevice	    dd	?
    lpSDevice	    dd	?
clientData  ends

externFP    LVBUnion
externFP    RgnWalk
externFP    CheckMetaFile
externFP    StretchBitBlt

sBegin      code

externNP    LPtoSP

;******************************Public*Routine**********************************
;
; BOOL API IPatBlt(HDC hDDC, int dx, int dy, int dxExt, int dyExt, DWORD rop)
;
; Translated from C by GunterZ
;
; Convert the dimensions of the rectangle to screen coordinates and
; then jmp to SimpleBitBlt to do the blting (equal sized regions).
;
;******************************************************************************

        assumes cs, CODE
        assumes ds, DATA
	assumes es, nothing

cProc	IPatBlt  <FAR,PUBLIC,LOADDS>,<si,di>
	parmW	hDDC
	parmW	ndx
	parmW	ndy
	parmW	ndxExt
	parmW	ndyExt
	parmD	lRop

dRect	equ	<ndyExt>

cBegin
	Valid?	hDDC,EndPatBlt,OBJ_DC,OBJ_METAFILE
	VNotifyPtr? bx,hDDC
	TMetaFile?   hDDC,METAPATBLT,EndPatBlt	;Is it a metafile?
	lea	dx,dRect
	call	DRtoSP			;Convert logical Delta Rectangle to SP
        jz      PatBltTrue              ;Nothing to draw: just return TRUE
	xchg	dx,dRect.left		;Store nHeight
	xchg	cx,dRect.top		;Store nWidth
	mov	ndx,dx			;Store X
	mov	ndy,cx			;Store Y
	pop	di			;Restore di, si, ds
	pop	si
	pop	ds
	pop	bp			;bp = caller's bp
	pop	ax			;ax = return address offset
	pop	bx			;ax = return address segment
	pop	cx			;lRop.lo
	pop	dx			;lRop.hi
	push	0			;hSrcDC = 0
	push	0			;xSrc = 0
	push	0			;ySrc = 0
	push	dx			;lRop.hi
	push	cx			;lRop.lo
	push	bx			;Return address segment
	push	ax			;Return address offset
	jmp	short Simpl0

PatBltTrue:
        mov     ax,1                    ;Return TRUE
EndPatBlt:

cEnd


;******************************Public*Routine**********************************
;
; BOOL FAR PASCAL SimpleBitBlt(HDC hDDC, int dx, int dy, int dxExt, int dyExt,
;			       HDC hSDC, int sx, int sy, DWORD rop)
;
; Translated from C by GunterZ
;
;  given: information defining 2 rectangles already in screen coords
;	  the source and destination DCs (DDC != NULL)
;	  the rop to use
;  note:  all of the source info may be NULL if there is no source
;	  in the blt
;
;  routine performs a "simple blt".  more percisely, a blt between
;  two equally-sized rectangles: no stretching or shrinking involved.
;
; this procedure is busy computing parameters for LVBUnion and RgnWalk calls
; for the most part.  That involves conditional assignments of values to
; various variables.  Data structures are predefined and cannot be altered.
;
;******************************************************************************

        assumes cs, CODE
	assumes ds, DATA
	assumes es, nothing

Simpl0:

cProc	SimpleBitBlt <FAR,PUBLIC,LOADDS>,<si,di>
	parmW	hDDC
	parmW	ndx
	parmW	ndy
	parmW	ndxExt
	parmW	ndyExt
	parmW	hSDC
	parmW	nsx
	parmW	nsy
	parmD	rop

	localW	pDDC
	localW	pSDC
	localB	bFlags
	localB	sts
	localV	cData,%(SIZE clientData)
	localV	rgn1,%(SIZE rgnState)

cBegin
	xor	ax,ax			;initialize various variables to 0
	mov	sts,al			;sts = bFlags = 0
	mov	bFlags,al

; !!! CAUTION: Please do not remove the following two lines. Even when the
; ROP does not need a source, we need to ensure that lpSDevice pointer does
; not have garbage in it. This is to work around a bug in the Video7 driver,
; where the load the pointer into DS:SI before checking to see if the ROP
; needs a source or not.
; -AmitC 9/3/91.

 	mov	WORD PTR cData.lpSDevice, ax
 	mov	WORD PTR cData.lpSDevice+2, ax

	mov	rgn1.rgsFlags,WALKDOWN or WALKRIGHT or DOINTERSECTION or STARTWALK
	.errnz	((WALKDOWN OR WALKRIGHT)-3)

	mov	bx,hDDC			;Convert DC handle to pointer
	LMHtoP	bx
	mov	pDDC,bx			;Save it
	mov	ax,ndx 			;ax = rgnInLeft
	mov	bx,ndy 			;bx = rgnInTop
	mov	si,ndxExt		;si = width
	mov	di,ndyExt		;di = height
	mov	cx,ax
	add	cx,si			;cx = rgnInRight
	lea	dx,[di+bx]		;dx = bottom
	or	si,si			;ndxExt < 0 ?
	jns	NoLRSwap		;No
	xchg	ax,cx			;Yes
NoLRSwap:
	or	di,di			;ndyExt < 0 ?
	jns	NoTBSwap		;no
	xchg	bx,dx			;yes
NoTBSwap:
	mov	rgn1.rgsInterRect.left,ax	;move to memory
	mov	rgn1.rgsInterRect.top,bx
	mov	rgn1.rgsInterRect.right,cx
	mov	rgn1.rgsInterRect.bottom,dx
	mov	bx,pDDC
	test	[bx].DCFlags,DCisMEM	;Is destination a memory DC?
	jnz	DstIsNotDev		;Yes
	or	bFlags,DSTISDEV		;No, signal that it's a display device
DstIsNotDev:
	lea	ax,[bx].phDrwMode
	mov	cData.lpDrawMode.off,ax
	mov	cData.lpDrawMode.sel,ds
	mov	bx,hSDC			;is there a valid handle to a source
	mov	cData.bSDC,bx		;device context ?
	or	bx,bx
	njz	SrcIsNoGood		;NULL handle
	mov	ax,WORD PTR [bx]	;else get the pointer to the source
	mov	pSDC,ax			;device context from the handle given
	mov	ax,nsx 			;ax: cDataRctLeft
	mov	bx,nsy 			;bx: cDataRctTop
	mov	cx,ax
	add	cx,si			;cx: cDataRctRight
	lea	dx,[di+bx]
	or	si,si
	jns	cDataNoLRSwap
	xchg	ax,cx
cDataNoLRSwap:
	or	di,di
	jns	cDataNoTBSwap
	xchg	bx,dx
cDataNoTBSwap:
	mov	cData.srcRect.left,ax	;move to memory
	mov	cData.srcRect.top,bx
	mov	cData.srcRect.right,cx
	mov	cData.srcRect.bottom,dx
	cmp	ax,rgn1.rgsInterRect.left	;is rgnInLeft > cDataRctLeft ?
	jge	cDataLeftGErgn
	and	rgn1.rgsFlags,NOT WALKRIGHT
cDataLeftGErgn:
	cmp	bx,rgn1.rgsInterRect.top
	jge	cDataTopGErgn
	and	rgn1.rgsFlags,NOT WALKDOWN
cDataTopGErgn:
	mov	si,pSDC			;*si = source DC
	mov	ax,[si].lpPDevice.off
	mov	dx,[si].lpPDevice.sel
	mov	cData.lpSDevice.off,ax
	mov	cData.lpSDEvice.sel,dx

	mov	al,bFlags		;get flag(s) set previously
	mov	ah,[si].dcBitsPixel	;Monochrome source?
	or	ah,[si].dcPlanes	;Or in # of color planes
	cmp	ah,2			;For monochrome, both parms = 1
	jc	NoSrcIsColor		;Monochrome source
SetSrcIsColor:
	or	al,SRCISCOLOR		;Color source
NoSrcIsColor:				;Do same with destination device
	mov	di,pDDC			;*di = destination DC
	mov	ah,[di].dcBitsPixel
	or	ah,[di].dcPlanes
	cmp	ah,2
	jc	NoDstIsColor		;Yes, monochrome destination
SetDstIsColor:
	or	al,DSTISCOLOR		;Signal color destination
NoDstIsColor:
	test	al,DSTISCOLOR
	jnz	DstMono 		;is source color device and dest. not?
	test	al,SRCISCOLOR		;jump if not
	jz	DstMono 		;jump if not
	lea	bx,[si].phDrwMode	;if yes
	mov	cData.lpDrawMode.off,bx
	mov	cData.lpDrawMode.sel,ds
DstMono:
	test	[si].DCFlags,DCisMem	;Is source a memory device
	jnz	SrcIsMem		;Yes
	or	al,SRCISDEV		;No, signal that it's a display device
SrcIsMem:
	test	al,(DSTISDEV OR SRCISDEV)	;Are both DC's memory?
	jz	SrcOrDstIsNotDev	;Yes
	mov	bx,[di].hLDevice	;if both source and destination are
	cmp	bx,[si].hLDevice	;devices,they must be the same.
	jnz	GoodBye1		;If not,get out of here
SrcOrDstIsNotDev:
	mov	bFlags,al		;save the flags

SrcIsNoGood:
	mov	al,bFlags		;al may not contain them at this point
	mov	si,pSDC			;re-initialize si and di since they
	mov	di,pDDC			;may not be valid yet.
	mov	bx,[di].lpPDevice.off
	mov	dx,[di].lpPDevice.sel
	mov	cData.lpDDevice.off,bx
	mov	cData.lpDDevice.sel,dx
	test	al,SRCISDEV		;select the device driver for the
	jz	NextSrcIsColor		;physical device.  Select the color
	mov	bx,[si].pLDevice	;device if there are any present
	jmps	DriverAssigned		;The destination device is selected
NextSrcIsColor: 			;unless the source is a physical dev
	test	al,SRCISCOLOR		;and/or a color device
	jz	NextDefault
	mov	bx,[si].pLDevice
	jmps	DriverAssigned
GoodBye1:
	jmp	GoodBye
NextDefault:
	mov	bx,[di].pLDevice
DriverAssigned:
	mov	cData.pLDev,bx
	mov	ax,rop.lo		;dxax = raster operation code
	mov	dx,rop.hi
	mov	cData.rasterOp.lo,ax
	mov	cData.rasterOp.hi,dx
	test	globalDCFlags[di],LVBEnable OR BoundsEnable
	jz	NoLVB
	push	di			;pDDC
	push	rgn1.rgsInterRect.left	;push rgn1.rgsInterRect
	push	rgn1.rgsInterRect.top	;Try to union rgn1.rgsInterRect with
	push	rgn1.rgsInterRect.right	; the dirty rectangle by calling:
	push	rgn1.rgsInterRect.bottom
	call	LVBUnion		;Logical Video Buffer Union
NoLVB:
	mov	ax,[di].hRaoClip	;more assignments to the rgn structure
	mov	rgn1.rgsHRgn,ax
	lea	si,rgn1
RgnWalkLoop:
	cCall	RgnWalk,<si>
	jz	RgnWalkLoopDone 	;Exit loop if zero

;Get sx = rgn1.rgsRetRect.left - rgn1.rgsInterRect.left + cData.srcRect.left
;and sy = rgn1.rgsRetRect.top  - rgn1.rgsInterRect.top  + cData.srcRect.top

	mov	cx,rgn1.rgsRetRect.left
	mov	ax,cx
	sub	cx,rgn1.rgsInterRect.left
	add	cx,cData.srcRect.left		;cx = sx
	mov	dx,rgn1.rgsRetRect.top
	mov	bx,dx
	sub	dx,rgn1.rgsInterRect.top
	add	dx,cData.srcRect.top		;dx = sy
	push	cData.lpDDevice.sel		;Time to push args for
	push	cData.lpDDevice.off		; indirect function call
	push	ax				;rgn1.rgsRetRect.left
	push	bx				;rgn1.rgsRetRect.top
	push	cData.lpSDevice.sel
	push	cData.lpSDevice.off
	push	cx				;sx
	push	dx				;sy
	mov	cx,rgn1.rgsRetRect.right
	sub	cx,ax
	push	cx				;rgn1.rgsRetRect width
	mov	dx,rgn1.rgsRetRect.bottom
	sub	dx,bx
	push	dx				;rgn1.rgsRetRect height
	push	cData.rasterOp.hi
	push	cData.rasterOp.lo
	push	ds
	push	[di].pPBrush.lo
	push	cData.lpDrawMode.sel
	push	cData.lpDrawMode.off
	mov	bx,cData.pLDev 		;get pointer to device driver
	call	DWORD PTR [bx].OEMBitBlt	;call OEMBitBlt indirect
	jmps	RgnWalkLoop

RgnWalkLoopDone:
	mov	sts,1
GoodBye:

IFDEF REGION_MADNESS

;-----------------------FUN-------FUN-------FUN----------------------------
;With the use of a debugger, the following let's you see how the VisRgn and
;RaoClip regions look.  At run time, use the debugger to nop out the
;
;	jmp GoodBye2
;
;to see the RaoClip region. Similarly nop out the
;
;	mov ax,[di].hRaoClip
;
;to see the VisRgn. August 16, 1991, MS3
;---------------------------------------------------------------------------

public	BlinkIt
hRegion	equ	rgn1.rgsHRgn

BlinkIt:
	nop
	jmps	GoodBye2	;Debug code for IR
	mov	ax,[di].hVisRgn
	mov	ax,[di].hRaoClip
	mov	si,WALKDOWN or WALKRIGHT or STARTWALK
	push	ax			;Push args for first IR
	push	si
	push	ax			;Push args for second IR
	push	si
	call	far ptr IR
	call	far ptr IR
GoodBye2:
ENDIF
	mov	al,sts
	cbw				;ah = 0
cEnd


;******************************Public*Routine**********************************
; void FAR BltBmpFar(HDC pDDC, int nDestX, int nDestY, HDC pSrcDev, DWORD dwRop3)
; void NEAR BltBmp(HDC pDDC, int nDestX, int nDestY, HDC pSrcDev, DWORD dwRop3)
;
; Translated from C by GunterZ
;
; History:
;  August 2, 1991 Murray Sargent III: added this comment block
;
;******************************************************************************

cProc	BltBmpFar, <FAR,PUBLIC>
	parmW	pDDCF			;*pDDC = destination DC
	parmW	nDestXF
	parmW	nDestYF
	parmW	pSrcDevF		;*pSrcDev = source DC
	parmD	dwRop3F
cBegin	
	cCall	BltBmp,<pDDCF, nDestXF, nDestYF, pSrcDevF, dwRop3F>
cEnd	

cProc	BltBmp,<NEAR,PUBLIC>,<si,di>
	parmW	pDDC			;*pDDC = destination DC
	parmW	nDestX
	parmW	nDestY
	parmW	pSrcDev			;*pSrcDev = source DC
	parmD	dwRop3

	localV	pRgn,%(SIZE rgnState)
cBegin
	assumes ds,Data
	mov	pRgn.rgsFlags,WALKDOWN or WALKRIGHT or DOINTERSECTION or STARTWALK
	.errnz	((WALKDOWN OR WALKRIGHT)-3)
	mov	si,pSrcDev
	mov	ax,nDestX
	mov	bx,nDestY
	mov	pRgn.rgsInterRect.left,ax	;save destination rect locally
	mov	pRgn.rgsInterRect.top,bx
	mov	cx,ss:[si].bmWidth
	add	ax, cx
	add	bx,ss:[si].bmHeight
	mov	pRgn.rgsInterRect.right,ax
	mov	pRgn.rgsInterRect.bottom,bx

; we are now going to change the bmWidth field to be a the actual width of
; the allocated bitmap. This is so that the Micrografix metafile recorder
; dll will record the proper width.

	add	cx, 1fh
	and	cl, not 1fh
	mov	ss:[si].bmWidth, cx	;DWORD align size of bmp.
	mov	di,pDDC
	test	[di].globalDCFlags,LVBEnable or BoundsEnable
	jz	BBNoLVB
	push	di
	push	pRgn.rgsInterRect.left
	push	pRgn.rgsInterRect.top
	push	pRgn.rgsInterRect.right
	push	pRgn.rgsInterRect.bottom
	call	LVBUnion
BBNoLVB:
	mov	ax,[di].hRaoClip	; more assignments to the rgn structure
	mov	pRgn.rgsHRgn,ax
	lea	si,pRgn			;SS:SI-->region
BBRgnWalkLoop:
	cCall	RgnWalk,<si>
	jz	BBRgnWalkLoopDone	; exit loop if	zero
	mov	cx,pRgn.rgsRetRect.left
	mov	ax,cx
	mov	dx,pRgn.rgsRetRect.top
	mov	bx,dx
	sub	cx,pRgn.rgsInterRect.left	;CX: SrcX
	sub	dx,pRgn.rgsInterRect.top	;DX: SrcY
	push	[di].lpPDevice.sel	;pass destination P device
	push	[di].lpPDevice.off
	push	ax			;AX: dest X
	push	bx			;BX: dest Y
	push	ss			;pass fake source device
	push	pSrcDev
	push	cx			;pass Src X
	push	dx			;pass Src Y
	mov	cx,pRgn.rgsRetRect.right
	sub	cx,ax			;compute X extent in CX
	push	cx			;pass X extent
	mov	dx,pRgn.rgsRetRect.bottom
	sub	dx,bx			;compute Y extent in DX
	push	dx			;pass Y extent
	push	dwRop3.hi		;pass ternary ROP
	push	dwRop3.lo
	push	ds			;pass physical brush
	push	[di].pPBrush.lo
	lea	ax,[di].phDrwMode	;DS:AX-->drawmode of dest device
	push	ds			;pass draw mode structure to driver
	push	ax
	mov	bx,[di].pLDevice
	call	[bx].OEMBitBlt		; call OEMBitBlt indirect
	jmps	BBRgnWalkLoop
BBRgnWalkLoopDone:
cEnd


;******************************Public*Routine**********************************
;
; BOOL API IBitBlt(HDC hDDC, int dx, int dy, int dxe, int dye,
;		   HDC hSDC, int sx, int sy, DWORD rop)
;
; Translated from C by GunterZ
;
;   Performs very top level task of a BitBlt.  Loads cx with parameter
;   identifying BitBlt as the original entry and jumps to BltProcess, which
;   handles error and metafile checking, converts to screen coordinates,
;   and chooses simple or stretch blting.
;
; History:
;  August 2, 1991 -by- Murray Sargent III
;	fixed to jmp directly into BltProcess (avoid extra stack frame)
;
;******************************************************************************

        assumes cs, CODE
	assumes ds, DATA
	assumes es, nothing

cProc	IBitBlt <FAR,PUBLIC,LOADDS>
	parmW	hDDC
	parmW	ndx
	parmW	ndy
	parmW	ndxe
	parmW	ndye
	parmW	hSDC
	parmW	nsx
	parmW	nsy
	parmD	lRop

cBegin
	Valid?	hDDC, EndBitBlt,OBJ_DC, OBJ_METAFILE
	TMetaFile?   hDDC,METADIBBITBLT,EndBitBlt	; is it a metafile?

; Does Rop need a source DC?
; If a source DC is not involved in the operation, the higher two bits of
; each nibble of the high-word for lRop must be equal to the lower two of
; the same nibble. (See how Rop is constructed in section 14.1 of Device
; Driver Adaptation Guide.)

        mov     ax,lRop.hi
        mov     ah,al
	and	ax,033CCh
	shr	al,2
        cmp     al,ah
        je      Do_Blt
	Valid?	hSDC, EndBitBlt,OBJ_DC, OBJ_METAFILE
Do_Blt:

; pass in the last parameter as BLTP_BITBLT so that we know that the call
; origin was BitBlt. BltProcess also gets called from StretchBlt.

	mov	cx,BLTP_BITBLT
	cCall	<NEAR PTR BltProcess>, <hDDC, ndx, ndy, ndxe, ndye, hSDC, nsx, nsy, ndxe, ndye, SEG_lRop, OFF_lRop>
EndBitBlt:

cEnd

;******************************Public*Routine**********************************
;
; BOOL API IStretchBlt(HDC hDDC, int dx, int dy, int dxe, int dye,
;		       HDC hSDC, int sx, int sy, int sxe, int sye,
;		       DWORD rop)
;
; Translated from C by GunterZ
;
;   Performs very top level task of a StretchBlt.  Loads cx with parameter
;   identifying BitBlt as the original entry and jumps to BltProcess, which
;   handles error and metafile checking, converts to screen coordinates,
;   and determines whether stretch blting is really needed.
;
; History:
;  August 2, 1991 -by- Murray Sargent III
;	fixed to jmp directly into BltProcess (avoid extra stack frame)
;
;******************************************************************************

        assumes cs, CODE
	assumes ds, DATA
	assumes es, nothing

cProc	IStretchBlt <FAR,PUBLIC,LOADDS>
	parmW	hDDC
	parmW	ndx
	parmW	ndy
	parmW	ndxe
	parmW	ndye
	parmW	hSDC
	parmW	nsx
	parmW	nsy
	parmW	nsxe
	parmW	nsye
	parmD	lRop

cBegin
	Valid?	hDDC, EndStretchBlt, OBJ_DC, OBJ_METAFILE
	Valid?	hSDC, EndStretchBlt, OBJ_DC, OBJ_METAFILE
	TMetaFile?   hDDC,METADIBSTRETCHBLT,EndStretchBlt	; is it a metafile?

; pass in the last parameter as BLTP_STRETCHBLT so that we know that the call
; origin was StertchBlt. BltProcess also gets called from BitBlt.

	mov	cx,BLTP_STRETCHBLT
	cCall	<NEAR PTR BltProcess>, <hDDC, ndx, ndy, ndxe, ndye, hSDC, nsx, nsy, nsxe, nsye, SEG_lRop, OFF_lRop>
EndStretchBlt:

cEnd

;******************************Public*Routine**********************************
;
; BOOL NEAR PASCAL BltProcess(HDC hDDC, int dx, int dy, int dxe, int dye,
;			      HDC hSDC, int sx, int sy, int sxe, int sye,
;			      DWORD rop) (cx BOOL origin)
;
; Translated from C by GunterZ
;
;  perform initial processing of the source and destination regions.
;  used by BitBlt and StretchBlt.
;
;  specifically, convert all rectangles to screen coordinates and then
;  determine if the blting to be done is simple or if it involves
;  stretching.	if no source DC is given, we got a simple blt with
;  no source  (like a patblt).
;
; Modification:
;
; 6-28-91  AC	Added bCallOrigin parameter to help decide whether 
;		StretchBlt should be called or not. This was necessary
;		to avoid cases where a highlevel BitBlt call was being
;		turned into a StretchBitBlt call because a mapping mode
;		was involved and mapped extents became different.
;
;******************************************************************************

        assumes cs, CODE
	assumes ds, DATA
	assumes es, nothing

;Common code for BitBlt and StretchBlt follows:

cProc	BltProcess <NEAR,PUBLIC,LOADDS>,<si,di>
	parmW	hDDC
	parmW	ndx			;left,   later dsRect.bottom
	parmW	ndy			;top,    later dsRect.right
	parmW	ndxe			;width,  later dsRect.top
	parmW	ndye			;height, later dsRect.left
	parmW	hSDC
	parmW	nsx			;Also sRect.bottom
	parmW	nsy			;Also sRect.right
	parmW	nsxe			;Also sRect.top
	parmW	nsye			;Also sRect.left
	parmD	lRop

	localW	wCallOrigin

dsRect	equ	<ndye>
srRect	equ	<nsye>

cBegin
	mov	wCallOrigin,cx
	VNotify? hDDC,bx
	lea	dx,dsRect		;Make destination parms into rect
	call	DRtoSP			;Convert logical Delta Rectangle to SP
	jz	BltPr6			;Zero area rectangle, return TRUE
	mov	si,cx			;si = destination rect width
	mov	di,dx			;di = destination rect height
	mov	ax,hSDC			;ax = handle to source DC
	or	ax,ax			;Does it exist?
	jz	NoSourceSDCHandle	;No: do SimpleBitBlt
	VNotify? ax,bx
	lea	dx,srRect		;Make source parms into rectangle
	call	DRtoSP			;Convert Log Delta Rectangle to SP
	jnz	BltPr7			;Rect with area. cx=width, dx=height
BltPr6:	mov	ax,1			;Zero area rectangle
	jmp	EndBltProcess		;Return ax = TRUE


; Now we need to figure out whether we need to do StretchBlt or whether it
; is a simple BitBlt call. We have to be carefull here. The original code
; made this descision by comparing the x and y extents for the source and 
; destination. When mapping modes are involved,it is possible that the
; transformed extents could differ by 1 because of rounding errors and thus
; comparing them would make us call StretchBlt. Comparing the extents before
; mapping is also not right,since the source and destination DCs could 
; have different mapping modes.
;
; However, BltProcess is called either from a BitBlt call or from a 
; StretchBlt call. We now pass in an extra parameter which tells us
; from where the call originated. If bCallOrigin is BLTP_BITBLT and 
; the source and destination DCs are equal, we should not try to 
; compare extents after they are mapped.
;
; -by- [amitc] 6/28/91.

BltPr7: cmp	wCallOrigin,BLTP_BITBLT ;BitBlt call ?
	jne	BltProcess_CheckBlt	;no.

; This call originated from a BitBlt call. If the source and destination DC's
; are the same (thus having the same mapping mode). We should still get a
; simple BitBlt out of it. In this case, we should not try to compare the
; mapped extents to figure whether we should do a simple Blt of a Stretch Blt.
	
	mov	ax,hSDC			;get the source DC
	cmp	ax,hDDC			;same as destination ?
	jz	BltProcess_BitBlt	;will be a BitBlt call.
	
BltProcess_CheckBlt:

; compare converted extents to see if we need to do a StretchBlt or not.

	cmp	cx,si			;Source and destination rectangles
	jne	StretchBlt1		; have equal dimensions ?
	cmp	dx,di
	jne	StretchBlt1

BltProcess_BitBlt:			;Yes, do a SimpleBitBlt
	push	hDDC			;hDestDC
	push	dsRect.left		;X
	push	dsRect.top		;Y
	push	si			;nWidth
	push	di			;nHeight
	push	hSDC			;hSrcDC
	push	srRect.left		;XSrc
	push	srRect.top		;YSrc
	jmps	BltPr8			;Go SimpleBitBlt it


; Full-fledged StretchBlt to be done.  Make sure the source extent
; is reasonable in the case that the source is a bitmap (to prevent
; possibly over-reads in the actual stretching; if it is not a bitmap
; we'll get garbage, but we won't die).

StretchBlt1:
	mov	bx,hSDC
	LMHtoP	bx
	test	[bx].DCFlags,DCisMem	;Source DC a memory DC?
	jz	not_bitmap_source	;No. Bad extents mean garbage
	xor	ax,ax			;Assume failure
	les	bx,[bx].lpPDevice
	mov	cx,es:[bx].bmWidth
	cmp	cx,srRect.right
	jl	EndBltProcess		; unreasonable source extent
	mov	cx,es:[bx].bmHeight
	cmp	cx,srRect.bottom
	jl	EndBltProcess		; unreasonable source extent

not_bitmap_source:			;Stack arguments all set up for
	pop	di			; StretchBlt. Restore di, si, ds
	pop	si
	pop	ds
	mov	sp,bp			;*sp = old bp
	pop	bp			;*sp = far return address
	pop	ax
	push	cs			; make it a far return
	push	ax
	jmp	StretchBitBlt

; BitBlt with no source DC.

NoSourceSDCHandle:
	push	hDDC			;hDestDC
	push	dsRect.left		;X
	push	dsRect.top		;Y
	push	si			;nWidth
	push	di			;nHeight
	xor	ax,ax
	push	ax			;hSrcDC = 0
	push	ax			;XSrc = 0
	push	ax			;YSrc = 0

BltPr8:	push	lRop.hi			;ROP
	push	lRop.lo
	call	SimpleBitBlt
EndBltProcess:

cEnd

;******************************Public*Routine**********************************
;
; BOOL DRtoSP(ss:si)
;
; Purpose: Convert the Delta Rectangle (DELRECT) *ss:dx to screen coordinates
;	   for the device context hDC.  Return NZ if rect has nonzero area,
;	   with cx = width, dx = height.
;
; Method:  convert the PatBlt/BitBlt/StetchBlt DELRECT rectangle structure
;	   *ss:si to the logical RECT structure and pass it to LPtoSP.
;
; Registers changed: ax, bx, cx, dx
;
; Created: August 4, 1991
; Author:  Murray Sargent III
;
;******************************************************************************

DELRECT	struc
nHeight	dw	?			;Rect height (if Y increases down)
nWidth	dw	?			;Rect width		(also top)
Y	dw	?			;			(also right)
X	dw	?			;			(also bottom)
DELRECT	ends

hDC	equ	[bp+8]			;Device Context for this Delta Rect

DRtoSP	proc	NEAR
	push	bp			;Save caller's stack frame
	mov	bp,dx			;*bp = DELRECT and equivalently RECT
	mov	ax,[bp].X
	mov	bx,[bp].Y
	xchg	ax,[bp].nHeight		;(stores [bp].left)
	xchg	bx,[bp].nWidth		;(stores [bp].top)
	add	bx,[bp].left		;bx = right
	add	ax,[bp].top		;ax = bottom
	mov	[bp].right,bx
	mov	[bp].bottom,ax
	cCall	LPtoSP,<hDC,ss,bp,2>	;Convert to screen coordinates
	mov	cx,[bp].right
	sub	cx,[bp].left		;cx = rect width
	jz	DRtoS9			;Zero area rectangle, RZ
	mov	dx,[bp].bottom
	sub	dx,[bp].top		;dx = rect height
DRtoS9:	pop	bp			;Restore caller's stack frame
	ret
DRtoSP	endp

IFDEF REGION_MADNESS

;******************************Public*Routine**********************************
;
; void FAR IR(HRGN hRgn, WORD rgnWFlags)
;
; Debugger interface for displaying regions.  Debugger must push hRgn and
; rgnWFlags and far call IR.  IR is exported, so apps can do this too, but
; it's not currently documented.
;
; At present, only inverts the region with handle hRgn using the region walk
; flags rgnWFlags.
;
; Ultimately, this can be extended to allow a RegionWalker app to be written
; analogous to HeapWalker.  This would allow people to learn how regions work
; and to debug their region code easily.
;
; Written by:
;  August 2, 1991 Murray Sargent III
;
;******************************************************************************

DSTINVERTHI	equ	55h		;Ternary ROP for Destination Invert
DSTINVERTLO	equ	9

extrn	lpfnGetDC:DWORD
extrn	lpfnReleaseDC:DWORD

cProc	IR,<FAR,PUBLIC,LOADDS>,<si,di>
	parmW	hRgn			;Handle of region to invert
	parmW	rgnWFlags
	localV	pRgn,%(SIZE rgnState)

cBegin
	mov	ax,hRgn			;Setup the region state
	mov	pRgn.rgsHRgn,ax		;Store the region handle
	mov	ax,rgnWFlags
	mov	pRgn.rgsFlags,ax	;Store the region-walk flags
  	cCall	dgroup:lpfnGetDC,<0>;	;ax = hDC for whole screen
	xchg	di,ax			;di = destination DC handle
	push	0			;Push NULL hWnd
	push	di			; and hDC for ReleaseDC below
	LMHtoP	di			;*di = destination DC
	lea	si,pRgn			;*ss:si = rgnstate
IRLoop:
	cCall	RgnWalk,<si>		;Do next step
	jz	IRDone			;Exit loop if Z
	mov	ax,pRgn.rgsRetRect.left
	mov	bx,pRgn.rgsRetRect.top
	mov	cx,pRgn.rgsRetRect.right
	mov	dx,pRgn.rgsRetRect.bottom
	push	[di].lpPDevice.sel	;pass destination P device
	push	[di].lpPDevice.off
	push	ax			;AX: dest X
	push	bx			;BX: dest Y
	push	ss			;pass fake source device
	push	0
	push	ax			;pass Src X
	push	bx			;pass Src Y
	sub	cx,ax			;cx = nWidth
	push	cx			;pass nWidth
	sub	dx,bx			;dx = nHeight
	push	dx			;pass nHeight
	push	DSTINVERTHI		;pass ternary ROP for destination
	push	DSTINVERTLO		; invert
	push	ds			;pass physical brush
	push	[di].pPBrush.lo
	lea	ax,[di].phDrwMode	;DS:AX-->drawmode of dest device
	push	ds			;pass draw mode structure to driver
	push	ax
	mov	bx,[di].pLDevice
	call	[bx].OEMBitBlt		;call OEMBitBlt indirect
	jmps	IRLoop
IRDone:
  	cCall	dgroup:lpfnReleaseDC	;Arguments already on stack
	
cEnd
ENDIF

sEnd    code

END
