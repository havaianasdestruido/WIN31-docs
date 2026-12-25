	title	Color Routines
	%out	Color
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: color.asm
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Color routines.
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
	include gdiobj.inc
	include gdiinfo.inc
	include gdibrush.inc
	include gdidc.inc
	include gdimeta.inc

	include	gdipal.inc
	.list

	ExternFP GetExeVersion

	ExternFP SelectObject
	ExternFP CheckMetaFile

	ExternFP GlobalLock
	ExternFP GlobalUnlock

	ExternFP RonHatesThis

sBegin	data
	ExternW		LDefaultPalette		; handle to default palette
	ExternW		LHollowBrush		; handle to a stock brush
	ExternB		VGAPalette
sEnd

sBegin	code
assumes cs,code
assumes ds,data

page

;--------------------------Public-Routine-------------------------------;
; farPalIndexToPhysical
;
; far entry to PalIndexToPhysical
;
; Entry: 	
;		SI --> DC
;
; Returns: 	
;		DX:AX = "physical" lColor to be used
;-----------------------------------------------------------------------;
cProc	farPalIndexToPhysical,<FAR,PUBLIC>

	ParmW	hDC
	ParmD	lColor

cBegin
	mov	ax,peForeIndex

	cCall	PalIndexToPhysical,<hDC, lColor, ax>
cEnd

;--------------------------Public-Routine-------------------------------;
; PalIndexToPhysical
;
; given an lColor that is a palette index, convert it to an RGB value
; if device does not support palettes, or get the physical foreground
; index corresponding to the palette entry if the device does do pals.
;
; Entry: 	
;		SI --> DC
;
; Returns: 	
;		DX:AX = "physical" lColor to be used
;
; Error Returns: 
;
; Registers Destroyed: 
;
; Registers Preserved: SI,ES
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	PalIndexToPhysical,<NEAR,PUBLIC>,<si,es>

	ParmW	hDC
	ParmD	lColor
	ParmW	wIndexOffset
	
	LocalW	hLogPal

cBegin
	cCall	GetExeVersion
	cmp	ax,300h			; version 3.00 or higher?
	jge	possible_pal_user	;   yes.  it might use palettes

; app does not use a palette.  force color to a normal RGB by zeroing
; out the high byte

	mov	byte ptr SEG_lColor[1],0
	jmp	pal_exit

possible_pal_user:
	mov	si,hDC
	LMHtoP	si

	mov	bx,[si].dchPal
	LMHtoP	bx
	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	cCall	GlobalLock,<ax>
	mov	es,dx
	mov	bx,ax

	cmp	byte ptr SEG_lColor[1],01h
	je	palette_index_given

	cmp	byte ptr SEG_lColor[1],02h
	je	palette_relative_given

; if this is USER's stupid bit asking for light gray, pass it down as is
	cmp	byte ptr SEG_lColor[1],010h
	je	send_down_stupid_bit

; unknown flag.  assume RGB

send_down_RGB:
	mov	byte ptr SEG_lColor[1],0
send_down_stupid_bit:
	jmps	pal_color_cleanup

; palette-relative color.
;
; if the device does NOT support palettes, send down the RGB
; if it does, match the RGB to the DC's palette and use that index

palette_relative_given:
	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	jz	send_down_RGB		;   no.  send down the RGB

	farptr	lpLogPal,es,ax
	cCall	RonHatesThis,<lColor,lpLogPal>	; match to log pal (saves ES)

	mov	dx,SIZE PaletteEntry
	mul	dx			; pal entry (off of seg start of 0)
	jmps	get_palette_color

; low word is index into logical palette.  use the color in that
; palette entry.

palette_index_given:
	mov	cx,OFF_lColor
	cmp	cx,es:[bx].phNumEntries
	jb	legitimate_index

	xor	cx,cx			; cast down to index 0

legitimate_index:
	mov	ax,SIZE PaletteEntry
	mul	cx			; get offset into table of entry

get_palette_color:
	add	ax,phColors		; offset in palette (past header)

	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	mov	bx,ax			; ES:BX --> palette entry we want
	jz	no_real_palette

	add	bx,wIndexOffset
	mov	ax,es:[bx]
	mov	dx,0FFFFh
	jmps	pal_color_gotten

no_real_palette:
	test	es:[bx].peColor.pcFlags,PC_EXPLICIT
	jz	no_pal_real_color

	mov	bx,word ptr es:[bx].peColor.pcRed	; explicit index
	and	bx,0Fh			; we only pretend palette to 16
	shl	bx,1
	shl	bx,1			; index into DWORD array
	mov	ax,VGAPalette[bx].lo
	mov	dx,VGAPalette[bx].hi
	xor	dh,dh			; don't need the flags information
	jmps	pal_color_gotten

no_pal_real_color:
	mov	ax,word ptr es:[bx].peColor.pcRed
	mov	dx,word ptr es:[bx].peColor.pcBlue
	xor	dh,dh			; don't need the flags information

pal_color_gotten:
	mov	OFF_lcolor,ax
	mov	SEG_lcolor,dx

pal_color_cleanup:
	cCall	GlobalUnlock,<hLogPal>

pal_exit:
	mov	ax,OFF_lcolor
	mov	dx,SEG_lcolor
cEnd

;--------------------------Public-Routine-------------------------------;
; IsColorPaletteBased
;
; Determine if an RGB is palette-based. 
;
; to be more specific, determine if doing a GetNearestColor on this color
; will actually de-palettize the reference of the color.
;
; Returns: 	
;		AL = high byte of COLORREF 
;			(0 = RGB, 1 = PALINDEX, 2 = PALRELATIVE)
;-----------------------------------------------------------------------;
cProc	IsColorPaletteBased,<FAR,PUBLIC>

	ParmW	hDC
	ParmD	lColor

cBegin
	xor	ax,ax
	mov	al,byte ptr SEG_lColor[1]	; get the high byte
	or	ax,ax		
	jz	exitColorAnalysis	; 0 is obvious and easy

; if the high byte is set, this could be a palette color.  or it could
; be a win2 app compiled with a stupid RGB() macro that didn't zero out
; the high word.

	cmp	ax,1
	jz	possible_pal_color
	cmp	ax,2
	jz	possible_pal_color

no_pal_color_here:
	xor	ax,ax			; old app --> not palette color
	jmps	exitColorAnalysis

; check to see if this is an app with a meaningful high byte 

possible_pal_color:
	push	ax			; (remember color flag)
	cCall	GetExeVersion
	cmp	ax,300h			; version 3.00 or higher?
	pop	ax			; (restore color flag)
	jl	no_pal_color_here	;   nope.  not a palette color

; if device is NOT a palette device, color isn't really color-based,
; only palette-referencing

	mov	bx,hDC
	LMHtoP	bx
	mov	bx,[bx].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	jz	no_pal_color_here

exitColorAnalysis:
cEnd

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetBkColor(HDC,DWORD);
; HDC	hDC;
; DWORD rgbcolor;
;
; The background color for the given device is changed.
;
; Return: DX:AX = old color if successful
;	  DX:AX = 0x8000:0000 otherwise.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 15-Jan-1987 16:59:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetBkColor,<FAR,PUBLIC,LOADDS>,<si,di>

	parmW	hDC
	parmD	rgbColor

	LocalW	HatchBrush
	LocalD	PhysicalBkColor

cBegin
	GDIRequestSem
	mov	si,hDC			;Get handle to DC
	Valid?	si,exitSetBk,OBJ_DC,OBJ_METAFILE

	TAltMetaFile? si,METASETBKCOLOR,exitSetBk

	mov	bx,phDrwMode.BkColor	;Set index to color to change

;	If brush is hatched and physbk color changes then invalidate pbrush
;	the hatch part is tested here, the rest in SetColor

	xor	ax,ax			;assume not hatched
	mov	dx,8000h

	LMHtoP	si			; SI => Display Context.

	mov	di,hLBrush[si]		;Get handle to logical brush
	or	di,di
	jz	SetBk10 		; return error if invalid handle.
	LMHtoP	di			; DI => logical brush.

	mov	cx,ilBrushOverhead.lbStyle[di]
	cmp	cx,BS_HATCHED
	jne	SetBk10

	inc	ax			; indicate came through SetBkColor.

; store old background color for use in SetColor.

	mov	cx,word ptr phDrwMode.bkColor[si]
	mov	OFF_PhysicalBkColor,cx
	mov	cx,word ptr phDrwMode.bkColor+2[si]
	mov	SEG_PhysicalBkColor,cx

SetBk10:
	mov	HatchBrush,ax		; indicate came through SetBkColor.
	call	SetColor		;Change the color

exitSetBk:
	GDIClearSem
cEnd

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetTextColor(HDC,DWORD);
; HDC	hDC;
; DWORD rgbColor;
;
; The text color for the given device is changed.
;
; Return: DX:AX = old color if successful.
;	  DX:AX = 0x8000:0000 otherwise.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 15-Jan-1987 16:59:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetTextColor,<FAR,PUBLIC,LOADDS>,<si,di>

	parmW	hDC
	parmD	rgbColor

	LocalW	HatchBrush
	LocalD	PhysicalBkColor

cBegin
	GDIRequestSem

        mov     si,hDC
	Valid?	si,exitSetTextColor,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? si,METASETTEXTCOLOR,exitSetTextColor

	xor	ax,ax			;assume not hatched
	mov	dx,8000h

        LMHtoP  si

	mov	bx,phDrwMode.TextColor	;Set index to color to change

	xor	ax,ax
	mov	HatchBrush,ax		; indicate came through SetTextColor.
	call	SetColor		;Change the color

exitSetTextColor:
	GDIClearSem
cEnd
page

;--------------------------Public-Routine-------------------------------;
; SetColor
;
; The text of background color of the given device is changed to
; the color passed in.	also must invalidate pBrush if bkcolor
; changed for a hatch brush.
;
; Entry: BX = offset to physical color to change.
;	 HatchBrush = 1 if came through SetBkColor or HatchBrush.
;		      0 otherwise.
;
;	 PhysicalBkColor = old physical background color.
;        DS:SI  => physical device
;
; Returns: DX:AX = old color.
;
; Error Returns: DX:AX = 0x8000:0000.
;
; Registers Destroyed: BX, CX, DX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Thu 15-Jan-1987 17:00:07	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

Public	SetColor

SetColor	proc	near

	LockDataSegment 		;Lock down the data segment

	mov	di,si
	add	di,bx

	regptr	lpColor,ds,di		;lpColor => logical color to change.

	mov	ax,OFF_rgbColor		; load up the logical color
	mov	dx,SEG_rgbColor

	cmp	byte ptr SEG_rgbColor[1],0	; palette index?
	je	normal_rgb_color	; no.  everything old-fashioned

; get a palette-based color to use.  returned in DX:AX
	mov	ax,peForeIndex
	cCall	PalIndexToPhysical,<hDC, rgbColor, ax>

normal_rgb_color:
	mov	bx,pLDevice[si]

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice
	farptr	dwLogColor,dx,ax

	cCall	OEMColorInf[bx],<lpPhysDevice,dwLogColor,lpColor>,dontunderline

;	Assume that COLORINF succeed.  Maybe sometime this assumption
;	could be removed, but until then it just isn't worth it, since
;	error recovery would be involved.

	cmp	HatchBrush,0		; see if we need to invalidate
	je	SwapLogicalColors	;    the pBrush
	mov	cx,[di]
	cmp	OFF_PhysicalBkColor,cx
	jne	InvalidatePBrush
	mov	cx,2[di]
	cmp	SEG_PhysicalBkColor,cx
	je	SwapLogicalColors

InvalidatePBrush:

	save	<ax,dx>
	cCall	SelectObject, <hDC, hLBrush[si]> ;invalidate the pbrush.

SwapLogicalColors:
	mov	bx,di			;--> logical color
	mov	ax,OFF_rgbColor		; get new logical color 
	mov	dx,SEG_rgbColor
	xchg	word ptr (LBkColor-BkColor)[bx],ax   ;store new colors, and
	xchg	word ptr (LBkColor-BkColor+2)[bx],dx ;return old ones in DX:AX.

	errnz	<(LTextColor-TextColor)-(LBkColor-BkColor)>

	UnlockDataSegment		;Unlock the data segment

ExitSetColor:
	ret

SetColor	endp
		 
sEnd
end
