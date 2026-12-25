	title	Pixel Routines
	%out	Pixel
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: setpixel.asm
;
; Pixel routines.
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
	include gdidc.inc
	include gdimeta.inc

	include	gdiinfo.inc
	include	gdipal.inc
	.list

;	Transformation routines

	ExternFP farPalIndexToPhysical	; get current physical palette color

	ExternFP farLC2DC
        ExternFP InRegion
	ExternFP CheckMetaFile

	ExternFP LVBUnion
	ExternFP GlobalLock
	ExternFP GlobalUnlock

createSeg _PIXDDA,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetPixel(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Entry: per parameters.
;
; Returns: DX;AX => logical color if OK.
;	   DX:AX = -1 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 14-Jan-1987 13:56:38	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetPixel,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	x
	parmw	y
	parmd	rgbColor

	locald	phyColor
	localv	points,%(SIZE PTTYPE)

cBegin
	mov	di,hDC			;Get handle to physical device
	Valid?	di,ErrSetPixel,OBJ_DC,OBJ_METAFILE
	TMetaFile? di,METASETPIXEL,ExitSetPixel

	VNotify? di,bx
	mov	si,bx			;DS:SI => physical device.

	cld
	mov	ax,ss
	mov	es,ax
	lea	di,points		;ES:DI => the points.

	mov	dx,di			;save DI.
	mov	ax,x			;make local copy of points.
	stosw
	mov	ax,y
	stosw
	mov	di,dx			;restore DI.

	mov	cx,1			;one
	xor	bx,bx			;bx = 0 means device coords
	call	farLC2DC		;get them points in screen

	lea	di,points		;LC2DC changed di so load it again

	regptr	lpPoint,ss,di
	cCall	InRegion,<hRaoClip[si],lpPoint> ;is point in the region?
	or	ax,ax
	jnz	SetPixel2
	jmp	ErrSetPixel		;exit with error if not in region.

SetPixel2:
	cmp	byte ptr SEG_rgbColor[1],0	; palette index?
	je	normal_rgb_color	; no.  everything old-fashioned

	cCall	farPalIndexToPhysical,<hDC, rgbColor>
	mov	OFF_rgbColor,ax
	mov	SEG_rgbColor,dx

normal_rgb_color:
	lea	cx,phyColor

	regptr	lpColor,ss,cx		;lpColor => phyColor.

	farLockDataSegment

	mov	di,pLDevice[si]

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice

	cCall	OEMColorInf[di],<lpPhysDevice,rgbColor,lpColor>,no

	regptr	lpDrawMode,ds,cx

	lea	cx,phDrwMode[si]

xpoint	equ	points.xcoord
	defw	xpoint
ypoint	equ	points.ycoord
	defw	ypoint

	cCall	OEMPixel[di],<lpPhysDevice,xpoint,ypoint,phyColor,lpDrawMode>,no

	mov	ax,xpoint
	mov	dx,ypoint
	inc	ax
	inc	dx

	test	globalDCFlags[si],LVBEnable+BoundsEnable
	jz	SetPixel3
	cCall	LVBUnion,<si,xpoint,ypoint,ax,dx>

SetPixel3:
	farUnlockDataSegment


;Larry F. 5/26/87 return the logical RGB color instead of physical color.
	regptr	physRGBColor,dx,ax
	regptr	lpNull,cx,cx
	xor	cx,cx
	mov	ax,OFF_phyColor 	    ;Return color to caller
	mov	dx,SEG_phyColor


	cCall	OEMColorInf[di],<lpPhysDevice, physRGBColor, lpNull>,no

ExitSetPixel:

cEnd

ErrSetPixel:
	mov	ax,0ffffh		 ;return -1 as an error
	cwd
	jmp	short ExitSetPixel



;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetPixel(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; Get logical pixel color.
;
; Entry: per parameters.
;
; Returns: DX:AX = logical color.
;	   DX:AX = -1 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 14-Jan-1987 13:56:38	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;  Friday 13-October-1989 16:00   -by-   Ron Gery [rong]
; added palette support
;-----------------------------------------------------------------------;

cProc	IGetPixel,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	x
	parmw	y

	localv	points,%(SIZE PTTYPE)
	LocalW	nPalIndex
	LocalW	hLogPal

cBegin
	mov	di,hDC			;Get handle to physical device
	Valid?	di,ErrGetPixel,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,di
	mov	si,bx			; --> DC

	mov	ax,ss
	mov	es,ax
	lea	di,points		;Get a pointer the points in di
	mov	ax,x
	stosw
	mov	ax,y
	stosw
	lea	di,points		;Get a pointer the points in di

	mov	cx,1			;one point to transfer
	xor	bx,bx			;bx = 0 means devive coords
	call	farLC2DC		;get them points in screen

	lea	di,points		;LC2DC changed di so load it again

	regptr	lpPoint,ss,di
        cCall   InRegion,<hRaoClip[si],lpPoint>
	or	ax,ax
	jnz	GetPixel2

ErrGetPixel:
	mov	ax,0ffffh		    ; indicate error condition.
	cwd
	jmp	ExitGetPixel

GetPixel2:
	farLockDataSegment

	mov	di,pLDevice[si]

	xor	dx,dx

	regptr	lpDrawMode,dx,dx
	regptr	physColor,dx,dx

xpos	equ	points.xcoord
	defw	xpoint
ypos	equ	points.ycoord
	defw	ypoint

	cCall	OEMPixel[di],<lpPhysDevice,xpos,ypos,physColor,lpDrawMode>,no

	regptr	physRGBColor,dx,ax
	regptr	lpNull,cx,cx
	xor	cx,cx

	cmp	[di].fPaletteUse,SYSPAL_NOSTATIC
	je	no_static_colors

	cCall	OEMColorInf[di],<lpPhysDevice,physRGBColor,lpNull>,no

	farUnlockDataSegment

	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; is this a palette device?
	jnz	palette_get_pixel		;   yes.  get pal color
	jmp	ExitGetPixel

no_static_colors:
	farUnlockDataSegment
	jmps	palette_index_get	; force pal-index RGB calculation

; for palette devices, ColorInfo will return one of two values:
; 0x00rrggbb indicating an RGB color, one of the system colors OR
; 0xFF00iiii indicating an index into the physical palette (non-system)

; this is a palette device.  if the source is a bitmap, we need to get
; the color from the logical palette, if it is physical, we need to get
; the color from the physical palette.

palette_get_pixel:
	or	dh,dh			; is RGB color returned?
	jnz	palette_index_get
	jmp	ExitGetPixel		;   yes.  we have return value

palette_index_get:
	mov	nPalIndex,ax
	test	[si].DCFlags,DCisMem	; is DC memory DC?
	jz	get_physical_color	;   no.  use physical palette

	mov	bx,[si].dchPal		; bitmap.  use logical palette
	LMHtoP	bx	
	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	cCall	GlobalLock,<hLogpal>
	mov	es,dx
	mov	bx,ax
	mov	cx,es:[bx].phNumEntries
	add	bx,phColors		; ES:BX --> palette entries
	mov	ax,nPalIndex

; look for the logical palette entry that is matched to the given 
; foreground index.  if it's not there, it must be a reserved color,
; so get the physical color.

find_log_entry_loop:
	cmp	ax,es:[bx].peForeIndex
	je	log_entry_found		; found our match
	add	bx,(SIZE PaletteEntry)	; try next entry
	loop	find_log_entry_loop

	jmps	log_really_phys_color	; not in log palette.  get physical

log_entry_found:
	add	bx,peColor		; ES:BX --> actual color
	mov	cx,hLogpal
	test	es:[bx].pcFlags,PC_EXPLICIT
	jz	palette_exit		; not explicit.  we have color

; for explicit entries, we need to get the physical color
	mov	ax,word ptr es:[bx].peColor.pcRed
	mov	nPalIndex,ax		; physical index of color

log_really_phys_color:
	cCall	GlobalUnlock,<hLogPal>	; don't need logical palette anymore

; getting color from physical palette is easy.  we already have the index.

get_physical_color:
	cCall	GlobalLock,<[di].hPhysPalette>

	mov	es,dx
	mov	bx,ax

	mov	ax,nPalIndex
	shl	ax,1
	shl	ax,1
	.errnz	(SIZE PaletteColor)-4

	add	bx,ldpColors
	add	bx,ax			; ES:BX --> color to return
	mov	cx,[di].hPhysPalette

; ES:BX --> palette color to return
; CX --> handle that needs unlocking
palette_exit:
	push	word ptr es:[bx].pcRed	; low word of color
	mov	dx,word ptr es:[bx].pcBlue	; hi word of color
	xor	dh,dh			; unset any flags
	push	dx
	cCall	GlobalUnlock,<cx>
	pop	dx
	pop	ax

ExitGetPixel:

cEnd

sEnd
end

