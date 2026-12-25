	title	GetCharWidth
	%out	GetCharWidth
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: charwid.asm
;
; InitFonts.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; GetCharWidth, the routine, the legend.
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include	gdiobj.inc
	include	gditype.inc
	include	gdidc.inc
	include gdiinfo.inc
	include	gdixform.inc

	include	gdipfont.inc
	include	fontdefs.inc
	.list

	ExternFP	GetPFont		; getpfont.asm
	ExternFP	XTrans
	ExternFP	VectTextOutput
ifdef   DEBUG
	ExternFP        DebugFillBuffer
endif;  DEBUG

	externNP	EngineCharWidth 	;FONTENG1.ASM

sBegin	data

	GlobalW	TargetPDevice,0	; see comments in dmStrBlt in brute.asm

sEnd	data

createSeg _FONTLOAD,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; GetCharWidth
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
; 
; Fri 21-Apr-1989  -by-  Amit Chatterjee [amitc]
; VectTextOutput now needs an extra parameter just before the last one.
; It expects a pointer to a user provided width vector here, so in this
; case we will pass in a NULL pointer for it.
;
;-----------------------------------------------------------------------;

cProc	IGetCharWidth,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hDC
	ParmW	chFirst
	ParmW	chLast
	ParmD	lpWidths

cBegin

ifdef   DEBUG
        mov     ax,chLast
        sub     ax,chFirst
        inc     ax                              ; AX=number characters
        add     ax,ax
        cCall   DebugFillBuffer,<lpWidths,ax>
endif;  DEBUG

        Valid?  hDC,GCW_exit,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,hDC

	xor	ax,ax				; assume error
        mov     di,bx
	mov	bx,[di].pPDeviceBlock		; look at physical device
	test	[bx].dpRaster,RC_GDI20_OUTPUT	; capable of this function
	jz	GCW_error_return		; no.  no support

	mov	TargetPDevice,bx

	test	[di].DCFlags,FontDirty		; is font loaded yet?
	jz	get_them_widths	

	cCall	GetPFont,<hDC,ax>		; load the font
	or	ax,ax
	jnz	get_them_widths

GCW_error_return:
	jmp	GCW_exit

get_them_widths:
	test	[di].DCFlags2,SimVectFont	; is it a vector font?
	jz	devicey_font

;
; calculate the widths for a simulated vector font
;

	mov	cx,chFirst

	sub	cx,chLast
	neg	cx
	inc	cx			; CX = number of characters in range

	lea	si,chFirst		; SS:SI --> character
	les	di,lpWidths		; ES:DI --> space for width returns
	
vector_width_loop:
	mov	ax,1
	cwd				; DX = 0 
	farptr	lpOneChar,ss,si
	
	push	cx
	push	es
	xor	cx,cx			; need for NULL pointer
	cCall	VectTextOutput,<hDC, dx, dx, lpOneChar, ax,cx,cx,dx>
	pop	es
	pop	cx

	stosw				; store width
	inc	ChFirst			; next character in range
	loop	vector_width_loop
	jmp	GCW_success_exit
	
;
; get the widths from a device that supports this function and this font
; 

devicey_font:
	push	[di].lpPDevice.sel
	push	[di].lpPDevice.off
	push	lpWidths.sel
	push	lpWidths.off
	push	chFirst
	push	chLast

	push	[di].lpPFont.sel
	push	[di].lpPFont.off

	lea	bx,[di].phDrwMode
	push	ds
	push	bx			; lp to draw mode

	push	ds
	push	[di].pPFontTrans	; lp to font trans

	test	[di].DCFlags2, deFont	;is it an engine font???
	jz	call_device_driver	;no.  Call device driver
	cCall	EngineCharWidth 	;yes.  Call special function to get
	jmps	finish_up		; widths

call_device_driver:
	mov	bx,[di].pLDevice
	cCall	[bx].OEMCharWidths	; let the device do the work

; if the font is simulated, we need to make some adjustment

finish_up:
	xor	ax,ax			; assume no simulation overhang
	mov	bx,[di].pPFontTrans
	mov	si,[di].pPDeviceBlock
	mov	dx,[si].PhysGDIInfo.dpText
	test	[di].DCFlags2, deFont	;is it a scalable font?
	jz	check_synth		;no
	and	dx, not (TC_EA_DOUBLE or TC_IA_ABLE)
check_synth:
ifdef	DBCS_WIFE	;'Don't masking process' Dec.27,1990 AkiraK
	push	si
	push	es
	les	si,dword ptr [di].lpPFont
	test	es:[si].dfType,PF_EXTERNAL_FONT
	pop	es
	pop	si
	jz	not_WIFE

	;Don't mask by device capability if it's WIFE font
	xor	dx,dx
not_WIFE:
endif	;DBCS_WIFE

;!!!!! this should be kept somewhere handy.  we keep doing it.
	not	dx
	and	dx,[bx].ftAccelerator

	les	si,lpWidths
	xchg	si,di			; ES:DI --> lpWidths, SI --> DC

	test	dx,TC_EA_DOUBLE		; are we simulating emboldening?
	jz	no_emboldening_simulation	
	
;!!!! why do we increment by 2?  Write expects it
	inc	ax
	inc	ax			;AX: emboldening overhang per character
	
no_emboldening_simulation:
	test	dx,TC_IA_ABLE		; simulating italics?
	jz	no_italic_simulation	

	mov	dx,[bx].ftHeight
	dec	dx
	shr	dx,1			; overhang of italics

	add	ax,dx			; add into simulation overhang

no_italic_simulation:
	cmp	ax, 0			; was there any overhang?
	jle	no_simulation_compensation
	
	mov	cx,chLast
	sub	cx,chFirst
	inc	cx

	push	di

simulation_loop:
	add	es:[di],ax		; add in italic overhang
	inc	di
	inc	di			; move on to next entry
	loop	simulation_loop

	pop	di			; restore ES:DI --> lpWidths

; finally, convert to logical coordinates if needed

no_simulation_compensation:
	cmp	[si].MapMode,MM_TEXT	; weird coordinate mapping?
	je	GCW_success_exit	; no.  we are done

	mov	cx,chLast
	sub	cx,chFirst
	inc	cx

mapping_loop:
	cCall	Xtrans,<hDC,es:[di]>	; (preserves CX)
	stosw
	loop	mapping_loop

GCW_success_exit:
	mov	ax,1

GCW_exit:
cEnd

sEnd	nres
end
