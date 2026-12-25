	Title	Make Isomprphic
	%out	Iso
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: iso.asm
;
; Make Isomorphic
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
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdixform.inc
	include gditype.inc
	include gdiinfo.inc
	include gdiobj.inc
	include gdidc.inc
	.list


	ExternFP    MulDiv


createSeg _DCSTUFF,DCSTUFF,byte,public,CODE
sBegin	    DCSTUFF
assumes     cs,DCSTUFF
page

;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL MakeIso(HDC)
; HDC hDC;
;
; the theory here is as follows:
; in isotropic mode the user wishes to think in square pixels.
; an arbitrary window viewport pair will not necessarily have
; the correct aspect ratio thus we will need to alter something.
; we will always alter the viewport. when either the viewport
; extents or the window extents are set the viewport will be
; shrunk in one direction to match the aspect ratio of the
; window. this means that the logical coordinate system defined
; by the window will be expanded to the largest size that will
; fit completely in the viewport by shrinking the viewport to
; that size.
;
; put into pictures
;
;
;     Window			  Viewport1
;
;	  +----------+		  +----------------------------+
;	  |	     |		  |		   :	       |
;	  |	     |		  |		   :	       |
;	  |	     |		  |    window	   :	       |
;	  |	     |	  --->	  |    mapped	   :	       |
;	  |	     |		  |	 to	   :	       |
;	  |	     |		  |	here	   :	       |
;	  |	     |		  |		   :	       |
;	  |	     |		  |		   :	       |
;	  +----------+		  |		   :	       |
;				  |		   :	       |
;	      | 		  |		   :	       |
;	      | 		  |		   :	       |
;	      | 		  |		   :	       |
;	      V 		  +----------------------------+
;					viewport x ext is shrunk
;     Viewport2
;
;	  +---------------+
;	  |		  |
;	  |		  |
;	  |    window	  |
;	  |   mapped to   |
;	  |	here	  |
;	  |		  |
;	  |		  |   viewport y ext is shrunk
;	  |		  |
;	  |		  |
;	  |		  |
;	  |		  |
;	  |		  |
;	  |...............|
;	  |		  |
;	  |		  |
;	  |		  |
;	  +---------------+
;
;
; the relation between the aspect ratio of the screen and the
; window viewport transform is as follows
;
;     yVE = (yWE*((xVE*xA)/yA))/xWE
;
; assuming that the xVE was the limiting factor. otherwise it
; should evaluate xVE by switching x for y in the formula.
;
; On Entry, SI = hDC
;
; Warnings:
;	SI destroyed after call
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987	-by-	Hock Lee	[hockl]
; Changed stack parameter to register parameter.
; Eliminated local variable.
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;
cProc	MakeIso,<NEAR,PUBLIC>,<di>

cBegin
	LMHtoP	si
	mov	di,pPDeviceBlock[si]
	errnz	PhysGDIInfo		;This should be the first field in
					;the PDeviceBlock
	mov	ax,dpAspectX[di]
	mov	bx,dpAspectY[di]
	mov	cx,ViewportExtX[si]
	cCall	MulDiv,<cx,ax,bx>

	mov	bx,WindowExtX[si]
	mov	cx,WindowExtY[si]
	cCall	MulDiv,<ax,cx,bx>

	ABS 				; takes absolute value of ax smashes dx
	mov	bx,ax
	mov	ax,ViewportExtY[si]
	cwd	
	mov	cx,dx			; save the sign of yVE in cx
	ABS				; takes absoulte value of ax smashes dx

	cmp	ax,bx
	jl	elseSetxVE
	mov	ax,bx			; mash the yVE to what we calculated
	xor	ax,cx			; but give it the sign from yVE
	sub	ax,cx
	mov	ViewportExtY[si],ax
	jmp	exitMakeIso

elseSetxVE:
	mov	ax,dpAspectX[di]
	mov	cx,ViewportExtY[si]
	mov	bx,dpAspectY[di]
	cCall	MulDiv,<cx,bx,ax>

	mov	bx,WindowExtX[si]
	mov	cx,WindowExtY[si]
	cCall	MulDiv,<ax,bx,cx>

	ABS				; takes absoulte value of ax smashes dx
	mov	bx,ax
	mov	ax,ViewportExtX[si]	; mash the xVE to what we calculated
	cwd
	mov	ax,bx
	xor	ax,dx			; but give it the sign from yVE
	sub	ax,dx
	mov	ViewportExtX[si],ax

exitMakeIso:

cEnd

sEnd DCSTUFF
end
