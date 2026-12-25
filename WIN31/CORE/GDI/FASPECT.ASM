	title	Font Aspect Ratio 
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: faspect.asm
;
; InitFonts.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; routines for getting and dealing with font aspect ratios and 
; other mapper weirdnesses.
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdimeta.inc
	include	gditype.inc
	include	gdiobj.inc
	include gdidc.inc
	include	gdiinfo.inc

	include	fontdefs.inc
	include	gdipfont.inc
	include	mapper.inc
	include gdimem.inc
	.286p
	.list

	ExternFP	CheckMetaFile

sBegin data

	ExternD 	lpPFont_Table
	ExternW		Num_Phys_Fonts

	ExternW		SystemFontIndex
	ExternW		TerminalFontAtom

	ExternW		BigWeightTable

sEnd data

createSeg _FONTLOAD,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; void NEAR PASCAL SetAspectRatioFilter(HDC)
; HDC	hDC;
; DWORD mapperFlags;
;
; compute an aspect ratio for font mapper filtering purposes.
;
; Returns: nothing
;
; Warnings:
;
; Effects:
;
; History:
;  Friday 9-September-1988 10:05   -by-   Ron Gery [rong]
;	converted from C to asm
;-----------------------------------------------------------------------;

;-----------------------------------------------------------------------;
; current best distance = really bad distance
;
; for every font in PFont Table
; {
;     if (font is raster/non-synth/non-system/non-terminal/non-device)
;     {
;         /* how far off is the font's resolution from the device's? */
;         distance = (ABS(font_x_res - device_x_res)) ** 2 
;         		(ABS(font_y_res - device_y_res)) ** 2 
;
;         if this distance is better (smaller) than current best
;	  {
;             we have a new best aspect ratio
;             keep track of newest small distance and new aspects
;	  }
;     }
; }
;-----------------------------------------------------------------------;

cProc	SetAspectRatioFilter,<NEAR,PUBLIC>,<SI,DI>

	ParmW	pDC
	ParmD	dwMapperFlags

	LocalW	DeviceX
	LocalW	DeviceY
	LocalW	pPFTEntry
	LocalW	PFTIndex

	LocalD	dwBestVariance
cBegin
	test	dwMapperFlags.lo,ASPECT_FILTERING_lo	; setting or not?
	jnz	find_best_aspect_ratios
	.errnz	ASPECT_FILTERING_hi

; filtering turned off.  to indicate this, set aspects to 0

	xor	si,si
	xor	di,di
	jmp	set_ratios

find_best_aspect_ratios:
	mov	bx,pDC
	mov	bx,[bx].hPDeviceBlock
	LMHtoP	bx
	mov	ax,[bx].dpLogPixelsX
	mov	DeviceX,ax		; device's X resolution
	mov	ax,[bx].dpLogPixelsY
	mov	DeviceY,ax		; device's Y resolution

	les	ax,lpPFont_Table
	mov	pPFTEntry,ax
	mov	PFTIndex,ax		; AX=0...  start at start o' table

	mov	si,MAXINT		; start with crazy ratio 
	mov	di,MAXINT

	mov	dwBestVariance.lo,0FFFFh
	mov	dwBestVariance.hi,07FFFh	; start assuming worst

PFT_search_loop:
	mov	ax,PFTIndex
	cmp	ax,Num_Phys_Fonts
	jge	set_ratios

; certain fonts are not used in the calculation.  throw them out

	mov	bx,pPFTEntry
	cmp	es:[bx].DN_Index,0
	jne	font_not_in_calculation	; no device-specific fonts

	cmp	es:[bx].ResHandle,0
	je	font_not_in_calculation	; no synthesized fonts

	test	es:[bx].pfType,PF_TYPE_MASK
	jnz	font_not_in_calculation	; only raster fonts count
	.errnz	PF_RASTER_TYPE

	cmp	ax,SystemFontIndex	; AX = font's PFT index
	je	font_not_in_calculation	; can't be system font

	mov	ax,es:[bx].FN_Index
	cmp	ax,TerminalFontAtom	
	je	font_not_in_calculation	; don't use terminal font, either


; get X variance

	mov	ax,es:[bx].HorizRes
	sub	ax,DeviceX
	mov	dx,ax
	imul	dx			; xdiff * xdiff

	mov	bx,dx
	mov	cx,ax			; BX:CX = xdiff * xdiff

; now get Y variance

	mov	ax,es:[bx].VertRes
	sub	ax,DeviceY
	mov	dx,ax
	imul	dx			; DX:AX = ydiff * ydiff

	add	ax,cx
	adc	dx,bx			; DX:AX = (xdiff^2) + (ydiff^2)

; is this new variance better than the current best?

	cmp	dx,dwBestVariance.hi
	jg	font_not_in_calculation	; not better
	jl	new_best_ratio		; way hipper!

	cmp	ax,dwBestVariance.lo
	jae	font_not_in_calculation	; not better

new_best_ratio:
	mov	dwBestVariance.hi,dx	; remember new best variance
	mov	dwBestVariance.lo,ax

	mov	bx,pPFTEntry
	mov	si,es:[bx].HorizRes	; current best resolutions
	mov	di,es:[bx].VertRes

font_not_in_calculation:
	add	pPFTEntry,SIZE PFont	; move to next PFont
	inc	PFTIndex		; advance counter as well
	jmps	PFT_search_loop

set_ratios:
	mov	bx,pDC
	mov	[bx].FontAspectX,si	; set the newly found ratios
	mov	[bx].FontAspectY,di
cEnd

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetMapperFlags(HDC,DWORD)
; HDC	hDC;
; DWORD mapperFlags;
;
; Set Mapper flags and show the font as dirty.
;
; Returns: DX:AX = address of mapper flags if OK.
;	   AX = -1 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 10:59:00	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetMapperFlags,<FAR,PUBLIC,LOADDS>,<si>

	parmw	hDC
	parmd	mapperFlags
cBegin
	Valid?	hDC,error_exit_SMF,OBJ_DC,OBJ_METAFILE
        mov     si,bx
	TAltMetaFile? hDC,METASETMAPPERFLAGS,exit_SMF

	cCall	SetAspectRatioFilter,<si, mapperFlags>

	mov	ax,mapperFlags.lo
	mov	dx,mapperFlags.hi
	xchg	[si].dcMapperFlags.lo,ax
	xchg	[si].dcMapperFlags.hi,dx
	or	DCFlags[si],FontDirty	;Show the font as dirty
	jmps	exit_SMF

error_exit_SMF:
        dec     ax
        cwd

exit_SMF:

cEnd


;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetAspectRatioFilter(HDC)
; HDC	hDC;
;
; get the current X and Y aspect filter values
;
; Returns: DX:AX = current X and Y aspects
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 10:59:00	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetAspectRatioFilter,<FAR,PUBLIC,LOADDS>

	parmW	hDC
cBegin
	Valid?	hDC,GARF_error_exit,OBJ_DC
	mov	dx,[bx].FontAspectY
	mov	ax,[bx].FontAspectX
	jmps	GARF_exit

GARF_error_exit:
        cwd

GARF_exit:

cEnd

sEnd	nres
end
