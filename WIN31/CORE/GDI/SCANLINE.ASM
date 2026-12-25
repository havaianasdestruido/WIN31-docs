	title	ScanLR Routine
	%out	ScanLR
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: scanline.asm
;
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
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdixform.inc
	include gdiobj.inc
	include gditype.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdimeta.inc
	.list


	ExternFP farLC2DC


createSeg _FLOODFILL,nres,byte,public,CODE
assumes cs,nres
assumes ds,data

sBegin	    nres
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL ScanLR(HDC,short,short,DWORD,INTEGER)
; HDC	  hDC;
; short   x;
; short   y;
; DWORD   rgbColour;
; INTEGER dirStyle;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ScanLR,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	x
	parmw	y
	parmd	rgbColour
	parmw	dirStyle

	locald	physColour
	localv	points,%(SIZE PTTYPE)

cBegin
	ValidDebug?	hDC,OBJ_DC,OBJ_METADC
	VNotify? hDC,bx

	mov	di,hDC			;Get handle to physical device
	or	di,di
	mov	ax,-1			;assume error
	jz	exitScanLR

	LMHtoP	si,di

	mov	ax,ss
	mov	es,ax
	lea	di,points		;Get a pointer the points in di
	mov	ax,x
	stosw
	mov	ax,y
	stosw
	sub	di,SIZE PTTYPE

	mov	cx,1			;one point to transform
	xor	bx,bx			;get them points in screen
	call	farLC2DC

	farLockDataSegment

	lea	bx,physColour

	regptr	lpColour,ss,bx

	mov	di,pLDevice[si]

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice

	cCall	OEMColorInf[di],<lpPhysDevice,rgbColour,lpColour>,dontunderline

xpoint	equ	points.xcoord
	defw	xpoint
ypoint	equ	points.ycoord
	defw	ypoint

	cCall	OEMScanLR[di],<lpPhysDevice,xpoint,ypoint,physColour,dirStyle>,no

	farUnlockDataSegment
exitScanLR:

cEnd


sEnd
end
