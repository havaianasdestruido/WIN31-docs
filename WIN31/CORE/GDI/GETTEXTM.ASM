	title	GetTextMetrics
	%out	GetTextMetrics
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: gettextm.asm
;
; InitFonts.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; GetTextMetrics, the routine, the legend.
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include gdidc.inc
	include gdiobj.inc
	include gdiinfo.inc
	include gdixform.inc

	include	gdipfont.inc
	include	gdilfont.inc
	include	fontdefs.inc
	.list

	ExternFP	GlobalLock
	ExternFP	GlobalUnlock

	ExternFP	GetPFont		; getpfont.asm
	ExternFP	MulDiv			; muldiv.asm
	ExternFP	YTrans
	ExternFP	XTrans


createSeg _FONTLOAD,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; GetTextMetrics
;
; Entry: 
;
; Returns:	AX != 0
;
; Error Returns:
;		AX = 0
;
; Registers Destroyed:
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; GetTextMetrics
; {
; }
;-----------------------------------------------------------------------;

cProc	IGetTextMetrics,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hDC
	ParmD	lpMetrics

	LocalD	lpFont
	LocalW	pTrans
	LocalW	Embolden
	LocalB	bDeviceFont
	localB	bEngineFont

cBegin
	mov	di,hDC
        Valid?  di,GTM_exit,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,di

valid_dc:
	mov	si,bx			; SI --> DC

	test	[si].DCFlags,FontDirty	; to we need to get new font?
	jz	ready_for_info		; no.

        xor     ax,ax                   ; reload current font
	cCall	GetPFont,<di,ax>	; get new PFont
	or	ax,ax
	jnz     ready_for_info

jmpGTM_exit:
	jmp	GTM_exit

ready_for_info:
	mov	bDeviceFont,0		; assume not device font
	mov	bEngineFont,0
	test	[si].DCFlags2,dfFont	; is this a device font?
	jz	non_device_font

	inc	bDeviceFont		; remember it is a device font
	jmps	set_up_font

non_device_font:
	test	[si].DCFlags2,deFont
	jz	set_up_font
	inc	bEngineFont

set_up_font:
	mov	bx,[si].pPFontTrans	; get tranform before pDC goes away
	mov	pTrans,bx
	mov	bx,[bx].ftHeight

	mov	dx,[si].lpPFont.sel
	mov	si,[si].lpPFont.off

	push	ds
	mov	ds,dx			; DS:SI --> font's info block
	assumes	ds,nothing

	mov	lpFont.sel,dx
	mov	lpFont.off,si

	mov	cx,[si].dfPixHeight

	les	di,lpMetrics		; ES:DI --> metrics

	mov	ax,bx
	stosw				; tmHeight
	.errnz	tmHeight

	add	si,dfAscent		; DS:SI --> dfAscent of PFont
	lodsw				; get ascent

	push	ax
	cCall	MulDiv,<ax,bx,cx>
	stosw				; tmAscent
	.errnz	tmAscent - tmHeight - 2
	pop	ax

	sub	ax,cx
	neg	ax			; descent = height - ascent
	cCall	MulDiv,<ax,bx,cx>
	stosw				; tmDescent
	.errnz	tmDescent - tmAscent - 2

	lodsw
	cCall	MulDiv,<ax,bx,cx>
	stosw				; tmInternalLeading
	.errnz	tmInternalLeading - tmDescent - 2
	.errnz	dfInternalLeading - dfAscent - 2

	lodsw
	cCall	MulDiv,<ax,bx,cx>
	stosw				; tmExternalLeading
	.errnz	tmExternalLeading - tmInternalLeading - 2
	.errnz	dfExternalLeading - dfInternalLeading - 2

	pop	ds			; restore data segment
	assumes	ds,data

; will we simulate emboldening?

	mov	si,pTrans
	mov	ax,[si].ftAccelerator

;~~~~~~~~~9/15/89
; no longer check to see if device is simulating.  
; if the emboldening needs simulating by anybody, then we will widen 
; the width that we return.
;
if 0
	mov	bx,hDC
	LMHtoP	bx
	mov	bx,[bx].pPDeviceBlock
	mov	cx,[bx].PhysGDIINFO.dpText
	not	cx
	and	ax,cx			; AX = qualities WE need to simulate
	not	cx			; restore.  CX = dpText of device
	and	ax,TC_EA_DOUBLE		; check for emboldening
endif
;~~~~~~~~~9/15/89

	xor	cx,cx			; assume no emboldening
	test	ax,TC_EA_DOUBLE		; check for emboldening
	jz	set_emboldening		; no emboldening.  CX = 0
	mov	cx,1			; need to embolden font

set_emboldening:
	mov	Embolden,cx

; 
; at this point we have done some of the standard stuff.  there are some
; fields, though, that get calculated differently for simulated vector 
; fonts and "normal" fonts. so, let's figure out what kind of font 
; we have and fill in appropriately.
;

	mov	bx,hDC
	LMHtoP	bx
	test	[bx].DCFlags2,SimVectFont
	jz	normal_font_metrics

; 
; fill in the information for simulated vector fonts
;

public vector_font_metrics
vector_font_metrics:
	mov	si,pTrans
	mov	cx,[si].ftWidth

	push	ds
	lds	bx,lpFont		; DS:BX --> physical font
	assumes	ds,nothing

	cCall	MulDiv,<Embolden, cx, [bx].dfAvgWidth> 

	mov	Embolden,ax		; new emboldening factor

	add	ax,cx
	stosw				; tmAveCharWidth
	.errnz	tmAveCharWidth - tmExternalLeading - 2

	cCall	MulDiv,<[bx].dfMaxWidth, cx, [bx].dfAvgWidth> 
	add	ax,Embolden
	stosw				; tmMaxCharWidth
	.errnz	tmMaxCharWidth - tmAveCharWidth - 2

	pop	ds			; restore data segment
	assumes	ds,data

	xor	ax,ax
	test	[si].ftAccelerator,TC_IA_ABLE	; italics?
	jz	vector_overhang

	mov	ax,[si].ftHeight	; italic overhang = height/2
	shr	ax,1

vector_overhang:
	add	ax,Embolden

	mov	es:[di][tmOverhang - tmWeight],ax	; tmOverhang
	.errnz	tmWeight - tmMaxCharWidth - 2
	.erre	tmOverhang GT tmWeight
	jmps	finish_metrics


;
; fill in the information for fonts that is calculated differently
; than for simulated vector fonts 
;

normal_font_metrics:
	mov	bx,pTrans
	mov	cx,[bx].ftWidth

	push	ds
	lds	si,lpFont
	assumes	ds,nothing

	mov	ax,Embolden
	add	ax,cx			; AveCharWidth = ftWidth + Emboldening
	stosw				; tmAveCharWidth
	.errnz	tmAveCharWidth - tmExternalLeading - 2

	cCall	MulDiv,<[si].dfMaxWidth, cx, [si].dfAvgWidth>

	add	ax,Embolden		; max width also has emboldening...
	stosw				; tmMaxCharWidth
	.errnz	tmMaxCharWidth - tmAveCharWidth - 2

	pop	ds			; restore data segment
	assumes	ds,data

	mov	ax,[bx].ftOverhang
	mov	es:[di][tmOverhang - tmWeight],ax	; tmOverhang
	.errnz	tmWeight - tmMaxCharWidth - 2
	.erre	tmOverhang GT tmWeight

; do we need to transform some of our metrics?
; note that if we do not, ES:DI is pointing to the right place for the
; rest of the filling in.

	mov	si,hDC
	LMHtoP	bx,si
	cmp	[bx].MapMode,MM_text	; are we doing MM_TEXT?
	je	finish_metrics		; yes.  no need for transforms

;
; the map mode is not MM_TEXT, so we need to transform the metrics
; into logical coordinates
;

	les	di,lpMetrics

	mov	cx,5	  		; 5 words worth of Y stuff

transform_y_stuff_loop:
	cCall	YTrans,<si,es:[di]>	; transform in Y
	stosw				; save logical value
	loop	transform_y_stuff_loop

	.errnz	tmHeight
	.errnz	tmAscent - tmHeight -2 
	.errnz	tmDescent - tmAscent -2 
	.errnz	tmInternalLeading - tmDescent - 2 
	.errnz	tmExternalLeading - tmInternalLeading - 2 


	mov	cl,2	  		; 2 words worth of X stuff

transform_x_stuff_loop:
	cCall	XTrans,<si,es:[di]>	; transform in X
	stosw				; save logical value
	loop	transform_x_stuff_loop

	.errnz	tmAveCharWidth - tmExternalLeading - 2 
	.errnz	tmMaxCharWidth - tmAveCharWidth - 2 

	cCall	XTrans,<si,es:[di][tmOverhang-tmWeight]>
	mov	es:[di][tmOverhang - tmWeight],ax	; logical tmOverhang
	.errnz	tmWeight - tmMaxCharWidth - 2
	.erre	tmOverhang GT tmWeight

;
; being done with the more complicated stuff, there is still a need to 
; fill in the more straightforward elements of the metrics.
;
;	ES:DI --> one word past lpMetrics->tmMaxCharWidth

public finish_metrics
finish_metrics:
	mov	si,pTrans
	add	si,ftWeight		; DS:SI --> pTrans->ftWeight

	movsw				; tmWeight
	.errnz	tmWeight-tmMaxCharWidth - 2

	movsw				; tmItalic and tmUnderlined
	.errnz	tmItalic - tmWeight - 2
	.errnz	tmUnderlined - tmItalic - 1
	.errnz	ftItalic - ftWeight - 2
	.errnz	ftUnderline - ftItalic - 1

	movsb				; tmStruckOut
	.errnz	tmStruckOut - tmUnderlined - 1
	.errnz	ftStrikeOut - ftUnderline - 1

; last of relevant information in the PFont struc

	lds	bx,lpFont
	assumes	ds,nothing

	lea	si,[bx].dfFirstChar	; DS:SI --> lpFont->dfFirstChar
	lodsw				; AL = dfFirstChar
	stosw				; tmFirstChar and tmLastChar
	.errnz	tmFirstChar - tmStruckOut - 1
	.errnz	tmLastChar - tmFirstChar - 1
	.errnz	dfLastChar - dfFirstChar - 1

	mov	cl,al			; remember dfFirstChar

	lodsw	
	add	al,cl
	add	ah,cl
	stosw				; tmDefaultChar and tmBreakChar
	.errnz	tmDefaultChar - tmLastChar - 1
	.errnz	dfDefaultChar - dfLastChar - 1
	.errnz	tmBreakChar - tmDefaultChar - 1
	.errnz	dfBreakChar - dfDefaultChar - 1

	mov	al,[bx].dfPitchandFamily
	and	al,0F1h

	cmp	bDeviceFont,0
	jz	not_device_font		; device bit is not set

ifdef	DBCS_WIFE	;force WIFE font is not device font
			;Dec.29,1990 AkiraK
	push	es
	push	si
	les	si,lpFont
	test	es:[si].dfType,PF_EXTERNAL_FONT
	pop	si
	pop	es

	jnz	not_device_font
endif	; DBCS_WIFE

        or      al,PF_DEVICE_REALIZED   ; set the device bit

not_device_font:
	mov	cx,PF_ENGINE_TYPE	;assume engine scalable font
	cmp	bEngineFont,0		;engine scalable font?
	jnz	yup_engine_font
	mov	cx,[bx].dfType		;no
	and	cx,PF_TYPE_MASK
yup_engine_font:
	shl	cx,PANDFTYPESHIFT	; align bits for flag setting

	or	al,cl			; set the type bits
GTMGetCharSetInfo:
	mov	ah,[bx].dfCharSet
	stosw				; tmPitchAndFamily and tmCharSet
	.errnz	tmPitchAndFamily - tmBreakChar - 1
	.errnz	tmCharSet - tmPitchAndFamily - 1

	inc	di
	inc	di			; skip over tmOverhang
	.errnz	tmOverhang - tmCharSet - 1

	lea	si,[bx].dfVertRes
	movsw				; tmDigitizedAspectX
	.errnz	tmDigitizedAspectX - tmOverhang - 2
	movsw				; tmDigitizedAspectY
	.errnz	tmDigitizedAspectY - tmDigitizedAspectX - 2
	.errnz	dfHorizRes - dfVertRes - 2

GTM_good_exit:
	mov	ax,1			; return successfully

GTM_exit:
cEnd
sEnd	nres
end
