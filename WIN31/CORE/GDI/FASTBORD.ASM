
;----------------------------Module-Header----------------------------;
; Module Name: fastbord.c
;
; GDI application level routine for drawing rectangle borders clipped
; to simple rectangle clipping regions.
;
; BOOL FAR PASCAL FastWindowFrame(HDC hdc, LPRECT lprect, WORD bth,
;				  WORD btv, DWORD rop)
;
; Created: Fri 29 May 1987
; Author:  Bob Grudem [bobgru]
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
;---------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gditype.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdirgn.inc
	include gdimacro.inc
	.list

sBegin  code
assumes cs,code
assumes ds,dgroup

	externNP   RGNType		; CLIPMAN.ASM
	externFP   LVBUnion		; LVB.ASM
	externNP   LPtoSP		; XLATE.ASM


;--------------------------Public-Routine-----------------------------;
;
; BOOL FAR PASCAL FastWindowFrame(HDC hdc, LPRECT lprect, WORD bth,
;				  WORD btv, DWORD rop)
;
; Draws a border around a rectangle of the desired thickness, clipping
; to the current clipping region.  If the clipping region is not a 
; rectangle, then a 0 is returned to indicate that the function could
; not perform.
;
; Effects: ?
;
; Warnings: ?
;  The corners of the destination rectangle are assumed to be sorted.
;
; History:
;   5-Aug-1991       -by-  Murray Sargent III [v-murrs]
;	Redirected region reference to separate segment
;  15-Jul-1988 	     -by-  David N. Weise  [davidw]
;	Rewrote it from C into assembler.
;  29 May 1987	     -by-  Bob Grudem	   [bobgru]
;	Creation.
;---------------------------------------------------------------------;

cProc	FastWindowFrame,<FAR,PUBLIC,EXPORTED>,<di,si>
	parmW	hdc
	parmD	lprect			;rectangle to be framed
	parmW	bth			;border thickness horizontally
	parmW	btv			;border thickness vertically
	parmD	rop			;raster op:  no source allowed
cBegin
	mov	di,hdc
	VNotify? di,bx
	LMHtoP	si,di

;FastRectBorder requires that the clipping region be a simple rectangle.
;If it isn't, quit now.

	test	[si].DCFlags,DCisMem	;drivers don't work on memory DCs
	jnz	fwf1			;return FALSE
	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_GDI20_OUTPUT
	jnz	fwf2
fwf1:	xor	ax,ax			;return FALSE
	jmp	fwf_exit

;!!! does this mean a frame won't be drawn, so User messed up to start with?
;!!!  so that we really don't need this check at all?

fwf2:	cCall	RGNType,<[si].hRaoClip>
	cmp	ax,SIMPLEREGION
	jnz	fwf1			;No, return FALSE

;Fetch necessary data from display context to hand to driver.

	les	bx,lpRect
	mov	ax,es:[bx].left 	;destrc.left = lprect->left;
	mov	dx,es:[bx].bottom	;destrc.bottom = lprect->bottom;
	mov	cx,es:[bx].right	;destrc.right = lprect->right;
	mov	bx,es:[bx].top		;destrc.top = lprect->top;
	push	dx
	push	cx
	push	bx
	push	ax

	test	globalDCFlags[si],LVBEnable+BoundsEnable
	jz	no_lvb
	cCall	LVBUnion,<si,ax,bx,cx,dx>

no_lvb: mov	bx,sp
	farptr	Mypdestrc,ss,bx
	cCall	LPtoSP,<di,Mypdestrc,2>
	lea	ax,[si].phDrwMode
	mov	bx,[si].hRaoClip
	stupds	,es			;es:RGNDATA
	LMHtoPES bx			;*es:bx = RaoClip region
	lea	bx,[bx].rgnBBox		;*es:bx = RaoClip bounding box
	mov	di,[si].pLDevice
	mov	cx,sp
	farptr	Mypdestrc,ss,cx
	farptr	MylpPDevice,<[si].lpPDevice.sel>,<[si].lpPDevice.off>
	farptr	MyBrush,ds,[si].pPBrush
	farptr	MyDrawMode,ds,ax
	farptr	MylpClipRect,es,bx
	cCall	[di].FastRectBorder,<Mypdestrc,bth,btv,rop,MylpPDevice,MyBrush,MyDrawMode,MylpClipRect>
	add	sp,SIZE RECT		;get rid of destrc
fwf_exit:
	
cEnd

sEnd code

end
