	title	Font Mapper Top Level
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: mapfont.asm
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Font mapping control routine.  And some other stuff
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include	gdidc.inc
	include	gdiobj.inc
	include	gdiinfo.inc
	include	gdixform.inc

	include	mapper.inc

	include	gdilfont.inc
	include gdipfont.inc
	include gdifeng.inc
	include	fontdefs.inc
	.list

externFP GlobalHandle
externFP GlobalLock
externFP GlobalUnlock
externFP GetProfileString

externNP MapScalableFont		;in FONTENG2.ASM

externFP MulDiv 			; muldiv.asm
externFP YTrans 			; gettexte.asm
externFP FontResourceIndex

externNP FontFit			; FONTFIT.C
externFP SynthFont			; synthfon.asm

sBegin	Data
externW Res_Table
externW Num_Phys_Fonts
externW SystemFontIndex
externW BigWeightTable
externW wRasterizerEnabled
externD lpPFont_Table
sEnd	Data

createSeg _FONTLOAD,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

cProc	SetMapperWeights, <NEAR, PUBLIC>
	parmW	pDC
	parmD	lpGDIWeights
cBegin
	mov	si, pDC
	mov	si,[si].hFontWeights
	or	si,si			; did app provide mapper weights
	jz	use_default_weights	; no.  use default

	LMHtoP	si
	jmps	get_current_weight_table

use_default_weights:
	lea	si,BigWeightTable	; default weight table

get_current_weight_table:		; DS:SI --> weights selected in DC
	les	di, lpGDIWeights	; ES:DI --> local weight table

	mov	cx,NUM_REAL_WEIGHTS
	.erre	NUM_REAL_WEIGHTS

; copy the weights over to the local space.  the word values need to be
; converted into double words and shifted to the left by NSynthFlags.
; the code assumes that this is a shift by 10 and proceeds accordingly.

copy_shift_weights_loop:
	lodsw

	xor	dx,dx

	mov	dl,ah			; shift by 8
	mov	ah,al
	xor	al,al		

	shl	ax,1			; get two more shifts
	rcl	dx,1
	shl	ax,1
	rcl	dx,1

	stosw				; low word
	mov	ax,dx
	stosw				; high word

	.errnz	NSynthFlags - 10

	loop	copy_shift_weights_loop

; copy over weight multipliers

	movsw				; low word
	xor	ax,ax
	stosw				; high word

	movsw
	xor	ax,ax
	stosw
	.errnz NUM_WEIGHTS - NUM_REAL_WEIGHTS - 2
cEnd

;--------------------------Public-Routine-------------------------------;
; MapFont
;
; Entry: 
;
; Returns:	
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved: 	
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc MapFont,<NEAR,PUBLIC>,<si,di>

	parmW	hDC
	parmD	lpMLFont
	parmD	lpPhysFont
	parmW	pTrans
	parmD	lplpFontEntry
	parmW	hPID
	parmW	wDontAskFEFlag		;FE disable override

	LocalW	pDC
	LocalW	DeviceNameIndex
	LocalW	Cur_Index
	LocalW	BestIndex
	LocalD	BestValue
	LocalD	lpBestFE
	LocalW	dpMrText
	LocalW	BestHeight
	LocalW	BestWidth

	localW	wRetVal
        localW  wDfTypeSave

	LocalV	LocalValues,%(SIZE FontValues)
	LocalV	MagicalWeights,%(NUM_WEIGHTS * 4)

cBegin
	assumes ds, Data
	cld				;by default autoincrement pointers
	mov	wRetVal, 0		;assume normal raster/vector font
	mov	si,hDC
	LMHtoP	si			; SI --> DC
	mov	pDC,si
	lea	ax, MagicalWeights
	cCall	SetMapperWeights, <si, ss, ax>

	mov	di,pDC
	mov	si,[di].pPDeviceBlock

ifdef	DBCS_WIFE	; Jan.6,1990 AkiraK
			; In WIFE-font, we need dpText information at anytime.
	mov	ax,[si].PhysGDIINFO.dpText
	mov	dpMrText,ax
endif
; get atom for device name

	mov	ax,[si].PDevAtom
	or	ax,ax
	jnz	set_device_name_atom
	
	mov	bx,[di].pLDevice
	mov	ax,[bx].LDevAtom

set_device_name_atom:
	mov	DeviceNameIndex,ax

; if the application passes in a default height (0), select one.

	les	di,lpMLFont
	cmp	es:[di].mlfHeight,0
	jnz	font_height_selected

	mov	ax,lpPhysFont.off	; is this the device realized font?
	or	ax,lpPhysFont.sel
	jz	calc_12_point_font

	mov	bx,pTrans
	mov	ax,[bx].ftHeight	; get height from device's transform
	mov	es:[di].mlfHeight,ax
	jmps	font_height_selected

; calculate the approximate height for a 12 point font.

calc_12_point_font:
	mov	ax,12
	mov	cx,72
	cCall	MulDiv,<ax,[si].PhysGDIInfo.dpLogPixelsY,cx>

	cmp	ax,8 			; make sure it's at least 8 units
	jge	set_defaulted_height

	mov	ax,8			; pin at 8
	
set_defaulted_height:
	neg	ax			; negative height to ignore leading
	mov	es:[di].mlfHeight,ax

	cmp	es:[di].mlfLogicalHeight,0	; need a logical height, too?
	jnz	font_height_selected

	cCall	YTrans,<hDC, ax>
	neg	ax			; negative height to ignore leading
	mov	es:[di].mlfLogicalHeight,ax	; default a logical height

; well, after all that exciting setting up, we are now ready to do 
; the actual mapping.  we scan the physical font table, trying to fit
; each entry to the provided specs, always keeping track of which one
; is the current best match.

font_height_selected:
	mov	BestValue.lo,FONT_UNUSABLE_lo	; really bad
	mov	BestValue.hi,FONT_UNUSABLE_hi

	xor	ax,ax
	mov	Cur_Index,ax
;!!!!! questionable tactics !!!!!
	mov	lpBestFE.sel,ax 	; garbage value

	les	di,lpPFont_Table

; in loop:
;
; ES:DI --> current PFont
; SI --> pPDeviceBlock of DC

public	big_font_fitting_loop
big_font_fitting_loop:
	mov	ax,Cur_Index
	cmp	ax,Num_Phys_Fonts	; are we done scanning?
	jl	more_fonts_to_fit

	jmp	finished_table_font_fitting

more_fonts_to_fit:

; check that the add count of the font's resource is at least 1

	mov	ax,es:[di].ResHandle
	or	ax,ax
	jnz	check_resource_add_count

; if synthesized font, look at resource of base font

	mov	ax,SIZE PFont
	mul	es:[di].ResIndex
	mov	bx,ax			; ES:BX --> base font of cur font

;!!!! this can be done as es:[di].ResHandle[bx] with bx set to ax above?
	mov	ax,es:[bx].ResHandle

check_resource_add_count:
	cCall	FontResourceIndex,<ax>
	mov	bx,Res_Table
	LMHtoP	bx

	mov	cx,SIZE FontRes
	mul	cx
	add	bx,ax			; BX --> font's resource

	cmp	[bx].rtAdd_Count,0
	jbe	jmpexamine_next_font

; if device specific font, does it match the DC?

	mov	cx,es:[di].DN_Index
	jcxz	not_device_specific_font

	cmp	cx,DeviceNameIndex	; is it specific to this device?
	jz	accept_font		; yes!  try it out

jmpexamine_next_font:
	jmp	examine_next_font

; make sure font type agrees with device capabilities

not_device_specific_font:
	mov	ax,es:[di].pfType
	and	ax,PF_TYPE_MASK		; ax = device type

	cmp	ax,PF_VECTOR_TYPE	; vector font?
	je	accept_font		; yes.  everyone can do it.

	cmp	ax,PF_RASTER_TYPE
	jne	jmpexamine_next_font

; is device raster capable?

	mov	bx,pDC
	mov	ax,[si].PhysGDIINFO.dpText
	mov	dpMrText,ax
	test	[bx].DCFlags,DCisMem
	jnz	legit_aspect_ratio_test

	test	ax,TC_RA_ABLE		;AX: text capabilities of device
	jz	jmpexamine_next_font

; if aspect ratio filtering is being requested, this is where it is done.
; don't try to map any font that doesn't match the aspect ratio (except
; the system font that sneaks by no matter what happens)

legit_aspect_ratio_test:
	xor	ax,ax
	cmp	[bx].FontAspectX,ax
	je	accept_font

;!!!! do we need to look at Y aspect at all?
;!!!!	cmp	[bx].FontAspectY,ax

	push	di

	cmp	es:[di].ResHandle,ax	; synthesized font?
	jnz	compare_aspects

	mov	ax,SIZE PFont
	mul	es:[di].ResIndex

	mov	di,ax			; ES:DI --> base PFont

compare_aspects:
	mov	ax,es:[di].HorizRes
	mov	cx,es:[di].VertRes
	pop	di			; ES:DI --> current PFont

; be sure not to filter out system font

	mov	dx,Cur_Index
	cmp	dx,SystemFontIndex
	jz	accept_font

	cmp	ax,[bx].FontAspectX
	jne	jmpexamine_next_font

	cmp	cx,[bx].FontAspectY
	jne	jmpexamine_next_font

accept_font:
	mov	ax,es:[di].PixHeight
	mov	LocalValues.fvHeight,ax

	mov	ax,es:[di].InternalLeading
	mov	LocalValues.fvInternalLeading,ax

ifdef	JAPAN		;support NEC_HACK mode. Jan.8,1990 AkiraK
	mov	ax,es:[di].Ascent
	mov	LocalValues.fvAscent,ax
endif
	mov	ax,es:[di].AvgWidth
	mov	LocalValues.fvWidth,ax

	mov	ax,es:[di].Weight
	mov	LocalValues.fvWeight,ax

	mov	ax,word ptr es:[di].Italic
	mov	word ptr LocalValues.fvItalic,ax
	.errnz	Underline - Italic - 1
	.errnz	fvUnderline - fvItalic - 1

	mov	al,es:[di].StrikeOut
	mov	LocalValues.fvStrikeOut,al

; make the call to FontFit

	push	es			; save PFont selector for later
	push	lpMLFont.off		;pass near ptr to map log font
	push	es			;pass candidate font
	push	di
	lea	ax, LocalValues 	;SS:AX-->local values
	push	ax			;pass near ptr to local values
	xor	ax,ax
	push	ax			;not a device specific font

; is font scalable?

	cmp	ax,es:[di].DN_Index	; device specific?
	jnz	not_scalable_font	; yes.  we can't scale

	mov	cx,es:[di].pfType
	and	cx,PF_TYPE_MASK		
;	cmp	cx,PF_RASTER_TYPE
	.errnz	PF_RASTER_TYPE
	jnz	not_scalable_font

	mov	bx,lpMLFont.off 	;SS:BX-->map log font
	cmp	ss:[bx].mlfQuality,PROOF_QUALITY
	je	not_scalable_font

	inc	ax			; scalable font

not_scalable_font:
	push	ax

	push	dpMrText
	push	[si].PhysGDIInfo.dpAspectX
	push	[si].PhysGDIInfo.dpAspectY

	push	Cur_Index

	lea	cx,MagicalWeights
	push	cx
	push	BestValue.hi		;pass currently smallest error term
	push	BestValue.lo

ifdef	JAPAN		; for NEC
	mov	bx,pDC
	push    word ptr [bx].dcMapperFlags.2
	push    word ptr [bx].dcMapperFlags.0
endif
	cCall	FontFit
	pop	es			; ES = PFont selector

; penalize non-device-specific fonts

	cmp	es:[di].DN_Index,0
	jne	should_this_font_replace ; not device specific

;!!!!!! no checking for overflow like in the C code
;!!!!! instead, we deal with UNSIGNED numbers

	lea	bx,MagicalWeights
	mov	cx, 4*DeviceFavor	; DWORD indexing
	add	bx,cx			; SS:BX --> MagicalWeights[DeviceFavor]
	add	ax,ss:[bx].lo
	adc	dx,ss:[bx].hi		; add in penalty

; check to see if this font is a better choice than our previous best
; note that this is an UNSIGNED check...  we could have overflown an
; UNUSABLE when adding the DeviceFavor penalty

should_this_font_replace:
	cmp	dx,BestValue.hi
	ja	examine_next_font
	jb	replace_font

	cmp	ax,BestValue.lo
	jae	examine_next_font

replace_font:
	mov	BestValue.lo,ax
	mov	BestValue.hi,dx

	mov	cx,Cur_Index
	mov	BestIndex,cx

; remember ideal height/width for vector fonts

	mov	ax,LocalValues.fvHeight
	mov	BestHeight,ax
	mov	ax,LocalValues.fvWidth
	mov	BestWidth,ax

	mov	lpBestFE.off,di
	mov	lpBestFE.sel,es		; --> best font there is so far

; having fitted one more font, it's time to move on to the NEXT font
; in the big PFont table of life.

examine_next_font:
	add	di,SIZE PFont		; ES:DI --> next PFont in table
	inc	Cur_Index
	jmp	big_font_fitting_loop

public	finished_table_font_fitting
finished_table_font_fitting:

;Now it's time to evaluate the device font, if there is one.

	mov	ax,lpPhysFont.off
	or 	ax,lpPhysFont.sel	; did device realize a font?
	jnz	there_is_a_device_font
	jmp	lets_see_what_the_engine_can_do_for_us

there_is_a_device_font:
	les	bx,lpPhysFont

	mov	di,pTrans
	mov	ax,[di].ftHeight
	mov	LocalValues.fvHeight,ax

	cCall	MulDiv,<es:[bx].dfInternalLeading, ax, es:[bx].dfPixHeight>
	mov	LocalValues.fvInternalLeading,ax

ifdef	JAPAN		;support NEC_HACK mode. Jan.8,1990 AkiraK
	mov	bx,lpPhysFont.off
	mov	es,lpPhysFont.sel
	mov	di,pTrans
	cCall	MulDiv,<es:[bx].dfAscent, [di].ftHeight, es:[bx].dfPixHeight>
	mov	LocalValues.fvAscent,ax
endif
	mov	ax,[di].ftWidth
	mov	LocalValues.fvWidth,ax

	mov	ax,[di].ftWeight
	mov	LocalValues.fvWeight,ax

	mov	ax,word ptr [di].ftItalic
	mov	word ptr LocalValues.fvItalic,ax
	.errnz	ftUnderline - ftItalic - 1
	.errnz	fvUnderline - fvItalic - 1

	mov	al,[di].ftStrikeOut
	mov	LocalValues.fvStrikeOut,al

	xor	ax,ax
	mov	di,lpMLFont.off
	mov	ss:[di].mlfLogicalHeight,ax
	mov	ss:[di].mlfLogicalWidth,ax

	mov	dx,es:[bx].dfType	; save dfType until after FontFit
	mov	wDfTypeSave,dx

; mask off TT bits so proper face proper face name matching occures in FontFit

	and	byte ptr es:[bx].dfType,NOT PF_TYPE_MASK

; make the call to FontFit with the device-realized font data

	push	lpMLFont.off		;pass near ptr to maplog font
	push	lpPhysFont.sel		;pass far ptr to candidate font
	push	lpPhysFont.off
	lea	bx, LocalValues 	;pass near ptr to localvalues
	push	bx
	push	1
	push	ax			; not scalable in raster-sense

ifdef	DBCS_WIFE	;'Don't masking process' Dec.28,1990 AkiraK
	les	bx,lpPhysFont
	test	es:[bx].dfType,PF_EXTERNAL_FONT

	mov	ax,dpMrText
	jz	not_WIFE

	;force can not perform character attributes
	and	ax,not(TC_EA_DOUBLE+TC_IA_ABLE+TC_UA_ABLE+TC_SO_ABLE)
	;force we can do stroke clipping by Bitblt
	or	ax,TC_CP_STROKE

not_WIFE:
	push	ax
else
	push	[si].PhysGDIINFO.dpText ;pass text capabilities of device
endif
	push	[si].PhysGDIInfo.dpAspectX
	push	[si].PhysGDIInfo.dpAspectY

	push	ax			; meaningless PFT index
	
	lea	bx,MagicalWeights
	push	bx
	push	BestValue.hi
	push	BestValue.lo

ifdef	JAPAN		; for NEC
	mov	bx,pDC
	push    word ptr [bx].dcMapperFlags.2
	push    word ptr [bx].dcMapperFlags.0
endif
	cCall	FontFit			; DX:AX = weighting

	les	bx,lpPhysFont		; restore pfType field
        mov     cx,wDfTypeSave          ;
	mov	es:[bx].dfType,cx	;

	cmp	dx,BestValue.hi
ifdef	DBCS_WIFE
	ja	jmplets_see_
else
	ja	lets_see_what_the_engine_can_do_for_us ; our font was better
endif
	jb	device_font_better

	cmp	ax,BestValue.lo
ifdef	DBCS_WIFE
	jbe	@F
jmplets_see_:
	jmp	lets_see_what_the_engine_can_do_for_us ; our font was better
@@:
else
	ja	lets_see_what_the_engine_can_do_for_us ; our font was better
endif

; device-realized font was chosen as the best.
; add in any overhang that we are responsible for (ie that the device
; cannot do)
;!!!! assume bold and italic flags are in lower word

device_font_better:
        mov     BestValue.hi,dx         ; remember device font as best so far
        mov     BestValue.lo,ax
        
	mov	bx,pTrans

ifdef	DBCS_WIFE	;Jan.1,1991 AkiraK
	push	es
	push	si
	les	si,lpPhysFont
	test	es:[si].dfType,PF_EXTERNAL_FONT
	jz	wife_skip_001

	test	ax,SYNTHUNDERLINE
	jz	no_underline_synth

	or	[bx].ftAccelerator,TC_UA_ABLE	; need to simulate underline
	mov	[bx].ftUnderline,1

no_underline_synth:
	test	ax,SYNTHSTRIKEOUT
	jz	no_strikeout_synth

	or	[bx].ftAccelerator,TC_SO_ABLE	; need to simulate strikeout
	mov	[bx].ftStrikeOut,1

no_strikeout_synth:

wife_skip_001:
	pop	si
	pop	es
endif
	test	ax,SYNTHBOLD		; need for boldening?
	jz	no_bold_synth

ifdef	DBCS_WIFE	;'Don't masking process' Dec.27,1990 AkiraK
	push	es
	push	bx
	les	bx,lpPhysFont
	test	es:[bx].dfType,PF_EXTERNAL_FONT
	pop	bx
	pop	es

	jnz	do_checking
endif
	test	dpMrText,TC_EA_DOUBLE
	jnz	embolden_transform	; device does its own emboldening

do_checking:
	or	[bx].ftAccelerator,TC_EA_DOUBLE
	inc	[bx].ftOverhang

embolden_transform:
	add	[bx].ftWeight,(FW_BOLD - FW_NORMAL)

no_bold_synth:
	test	ax,SYNTHITALIC		; need for italicizing
	jz	no_italic_synth
	
	or	[bx].ftAccelerator,TC_IA_ABLE
	mov	[bx].ftItalic,1		; must return this info back to app
	mov	ax,[bx].ftHeight
	dec	ax
	shr	ax,1
	add	[bx].ftOverhang,ax
;
; This block looks redundant, should be removed  (BenT 27-Dec-1991)
;
ifdef	DBCS_WIFE	;'Don't masking process' Jan.1,1991 AkiraK
	push	es
	push	si
	les	si,lpPhysFont
	test	es:[si].dfType,PF_EXTERNAL_FONT
	jz	@F
	or	[bx].ftAccelerator,TC_IA_ABLE
	mov	[bx].ftItalic,1
@@:
	pop	si
	pop	es
endif

no_italic_synth:
	mov	wRetVal, DEVICE_FONT	; return device-realized font
;	jmps	lets_see_what_the_engine_can_do_for_us
	errn$	lets_see_what_the_engine_can_do_for_us

public	lets_see_what_the_engine_can_do_for_us
lets_see_what_the_engine_can_do_for_us:

; so we have the best of our GDI/device fonts selected.  now check the font
; engine for candidates.  Compare the best EFont (if there is one) against
; our best disk font.  The best one of the two shall be the victor.

	test	[si].PhysGDIINFO.dpCaps1, TC_TT_ABLE
	jnz	@f			;device can do TT fonts
	test	[si].PhysGDIINFO.dpText, TC_RA_ABLE
	jz	MFNoEngineFont		;target dev can't render TT fonts
@@:
	cmp	wDontAskFEFlag, 0	;desired to ask FE?
	jne	MFNoEngineFont		;GetPFont doesn't want us to look

	lea	ax, wRetVal		;SS:AX-->return value for this function
	lea	bx, MagicalWeights
	push	0			;pass unknown font index
	push	bx			;pass near ptr to mapper weights
	push	ds			;pass far ptr to font X form to fill
	push	pTrans
	push	0			;pass far ptr to output object (NULL)
	push	0

	test	wRasterizerEnabled,TTF_COLLISION_TO_TT
	jz	favor_device
	push	0
	push	0
	jmps	@F

favor_device:
	push	ss:[bx][4*DeviceFavor].hi   ;pass mapped font penalty for bias
	push	ss:[bx][4*DeviceFavor].lo
@@:	cCall	MapScalableFont, <off_lpMLFont,ax,BestValue,pDC>
	cmp	wRetVal, ENGINE_FONT
	jne	the_victorious_font_is_returned
	push	dx			;save handle to Efont
	mov	si, pTrans		;DS:SI-->font transform to fill in
	mov	cx, 1			;this is a raster font
	mov	dx, PF_ENGINE_TYPE	;this font is of type engine
	mov	bx, lpMLFont.off	;SS:BX-->MapLogFont structure
	mov	BestValue.lo, ax	;need this font font Xform
	cCall	FillTextXform		;go fill in text transform
	pop	dx			;DX: handle to engine realized font

public	the_victorious_font_is_returned
the_victorious_font_is_returned:
	cmp	wRetVal, 0		;internal or device font?
	jz	InternalGDIFontSelected
	mov	ax,wRetVal		;device or engine font.  Can return now
	jmp	MF_exit

MFNoEngineFont:
	jmp	the_victorious_font_is_returned

InternalGDIFontSelected:

; disk font chosen to be the one.  the crowd goes crazy.  yey.
;
; so now we have to figure out what to do with it.  for synth font
; or an above line font, we need to add an entry to the PFont table.
; then, in all cases, we need to fill in the corresponding font
; transform.

	mov	ax,lpBestFE.sel
	or	ax,ax			; did we actually like anything?
	jnz	font_was_actually_picked

MF_error_exit:
	mov	ax,BAD_PFT_INDEX	; nothing mapped at all
	jmp	MF_exit

font_was_actually_picked:
	mov	es,ax
	mov	di,lpBestFE.off		; ES:DI --> chosen font

	test	BestValue.lo,SizeSynthMask	; are we synthesizing?
	jz	no_synthesis_on_font	; no. something more simple

	mov	ax,BestValue.lo
	and	ax,VertSynthMask
	shr	ax,3
	.errnz	MaxHorzSynth - 8
	inc	ax

	mov	cx,BestValue.lo
	and	cx,HorzSynthMask
	inc	cx

	cCall	SynthFont,<BestIndex,ax,cx,hPID>

	mov	si,ax			; remember return value
	cmp	ax,BAD_PFT_INDEX	; did SynthFont succeed?
	je	MF_error_exit

	mov	es,lpPFont_Table.sel	; selector of PFont table
	mov	ax,SIZE PFont
	mul	si
	mov	di,ax			; ES:DI --> new synth/copy font
	mov	BestIndex,si

no_synthesis_on_font:
	mov	ax,es

	les	bx,lplpFontEntry
	mov	es:[bx].sel,ax		; return lp to PFont
	mov	es:[bx].off,di

	mov	es,ax

	mov	si,pTrans

	mov	dx,es:[di].pfType
	and	dx,PF_TYPE_MASK
	cmp	dx,PF_VECTOR_TYPE	; DX = font type
	jne	non_vector_height

	cmp	es:[di].DN_Index,0
	jnz	non_vector_height

	mov	ax,BestHeight
	mov	[si].ftHeight,ax
	mov	ax,BestWidth
	mov	[si].ftWidth,ax
	xor	cx,cx			; remember it IS a vector font
	jmps	rest_of_transform_fill

non_vector_height:
	mov	ax,es:[di].PixHeight
	mov	[si].ftHeight,ax
	mov	ax,es:[di].AvgWidth
	mov	[si].ftWidth,ax
	mov	cx,1			; NOT a vector font

rest_of_transform_fill:
	mov	bx,lpMLFont.off 	;SS:BX-->MapLogFont structure
;!!!! assume that this logical font is on the stack...

	cCall	FillTextXform

	mov	ax,BestIndex			; one good exit!

MF_exit:

if 0
;-----------------------------------------------------------
ifdef	IDEBUG				;this debug code has been added to
	mov	cx, lpPhysFont.off	;cause a break into the debugger if
	or	cx, lpPhysFont.sel	;there was a device font candidate
	jcxz	MFDone			;offered but some other font has been
	cmp	ax, DEVICE_FONT 	;selected instead.  This should not
	je	MFDone			;happen.
	int	3
MFDone:
endif
;-----------------------------------------------------------
endif
cEnd

;*********************************Public*Routine*******************************
;This routine is called to fill in the text transform given the logical font
;and the physical font that was selected moments ago.
;
;On entry:
; CX = 0 if simulated vector, CX = 1 if other
; DX = type of font
; ES:DI-->PFont,
; DS:SI-->text transform
; SS:BX-->map log font
;This routine needs access to the stack frame of MapFont and cannot have local
;variables.
;******************************************************************************

cProc	FillTextXform, <NEAR, PUBLIC>
cBegin
	xor	ax,ax
	mov	[si].ftAccelerator,ax
	mov	[si].ftOverhang,ax

	or	al,es:[di].Italic
	jnz	set_italics_byte	; real italic font. no overhang, etc.

	or	al,ss:[bx].mlfItalic
	jz	set_italics_byte	; don't even want italic

; want italic.  it isn't.  can we simulate?

	jcxz	can_simulate_italics	; it is a simulated vector font
	cmp	dx,PF_ENGINE_TYPE	; Scalable fonts do their own
	je	set_italics_byte	; simulations stuff

	test	dpMrText,TC_IA_ABLE+TC_CP_STROKE  ; device can simulate
	jnz	can_simulate_italics		  ; or do clip for simulation

	cmp	dx,PF_RASTER_TYPE
	jnz	no_italics_simulation	; not raster font...

	cmp	es:[di].DN_Index,0	; device specific.  no simulation
	je	can_simulate_italics

no_italics_simulation:
	xor	al,al			; no italics simulation
	jmps	set_italics_byte

can_simulate_italics:
	or	[si].ftAccelerator,TC_IA_ABLE
	mov	ax,[si].ftHeight
	jcxz	get_italic_overhang	; vector overhang = (height / 2)

	dec	ax			; raster overhang = ((height-1) / 2)

get_italic_overhang:
	shr	ax,1
	add	[si].ftOverhang,ax
	mov	al,1			; yes to italics

set_italics_byte:
	mov	[si].ftItalic,al

; whew!  now fill in the rest of the easy stuff in the transform

	mov	ax,ss:[bx].mlfEscapement
	mov	[si].ftEscapement,ax

	mov	ax,ss:[bx].mlfOrientation
	mov	[si].ftOrientation,ax

	mov	ax,es:[di].Weight	;copy weight of font into Xform
	mov	[si].ftWeight,ax

	mov	ax,word ptr ss:[bx].mlfUnderline
	mov	word ptr [si].ftUnderline,ax
	.errnz	mlfStrikeOut - mlfUnderLine - 1
	.errnz	ftStrikeOut - ftUnderLine - 1

	mov	dx,BestValue.lo 	;now it's time to take care of
	test	dx,SYNTHBOLD		;embolding, underline and strikeout
	jz	no_emboldening_fixup	;simulations.

	or	[si].ftAccelerator,TC_EA_DOUBLE
	add	[si].ftWeight,(FW_BOLD - FW_NORMAL)

; if device simulates emboldening, we still need to take care or overhang.
; assume it is same simulation that GDI does.
;  Thursday 25-May-1989 9:35   -by-   Ron Gery [rong]
;**	test	dpMrText,TC_EA_DOUBLE
;**	jnz	no_emboldening_fixup		; device deals with overhang

	inc	[si].ftOverhang

no_emboldening_fixup:
	test	dx,SYNTHUNDERLINE
	jz	no_underline

	or	[si].ftAccelerator,TC_UA_ABLE	; need to simulate underline

no_underline:
	test	dx,SYNTHSTRIKEOUT
	jz	no_strikeout

	or	[si].ftAccelerator,TC_SO_ABLE	; need to simulate strikeout

no_strikeout:
cEnd

sEnd	nres
end
