	title	Synthesized Fonts
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: synthfon.asm
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include gdiinfo.inc
	include gdipfont.inc
	include fontdefs.inc
	include gdimem.inc
	.286p
	.list

	ExternFP	GlobalLock
	ExternFP	GlobalUnlock
	ExternFP	GlobalAlloc
	ExternFP	GlobalReAlloc
	ExternFP	GlobalSize
	ExternFP	LockResource
	ExternFP	FreeResource

	ExternFP	LoadPFont
	ExternNP	Bloat
	ExternFP	MakeBigFont
	ExternFP	ScaleBigFont

sBegin data

	ExternW 	PFont_Table
	ExternD 	lpPFont_Table
	ExternW		Num_Phys_Fonts
	ExternW		Size_PFont_Tab
	ExternW 	DeviceFontVersion ;200h => 2.0 fonts, 300h => big fonts

sEnd data

createSeg _FONTSYNTH,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; SynthScale
;
; Entry:	
;		BX = vertical scaling factor
;		CX = horizontal scaling factor
;		ES:DI --> DeviceFont structure
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed: DI
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   SynthScale,<NEAR,PUBLIC>,<ds>

cBegin
	smov	ds,es
	assumes	ds,nothing
	add	di,dfPoints		; ES:DI --> dfPoints of structure
					; DS:DI --> same... no override

	mov	ax,[di]
	mul	bx
	stosw

	mov	ax,[di]
	mul	bx
	stosw
	.errnz	dfVertRes - dfPoints - 2

	mov	ax,[di]
	mul	cx
	stosw
	.errnz	dfHorizRes - dfVertRes - 2

	mov	ax,[di]
	mul	bx
	stosw
	.errnz	dfAscent - dfHorizRes - 2

	mov	ax,[di]
	mul	bx
	stosw
	.errnz	dfInternalLeading - dfAscent - 2

	mov	ax,[di]
	mul	bx
	stosw
	.errnz	dfExternalLeading - dfInternalLeading - 2

	add	di,(dfPixWidth - dfExternalLeading) - 2
	mov	ax,[di]
	mul	cx
	stosw
	.erre	dfPixWidth GT dfExternalLeading

	mov	ax,[di]
	mul	bx
	stosw
	.errnz	dfPixHeight - dfPixWidth - 2 

	inc	di
	mov	ax,[di]
	mul	cx
	stosw
	.errnz	dfPitchAndFamily - dfPixHeight - 2 
	.errnz	dfAvgWidth - dfPitchAndFamily - 1 

	mov	ax,[di]
	mul	cx
	stosw
	.errnz	dfMaxWidth - dfAvgWidth - 2 

cEnd

assumes	ds,data

;--------------------------Public-Routine-------------------------------;
; SynthFont
;
; Entry:	
;		VertScale = 0 if above-line-copy
;		VertScale != 0 if real synthesized font
;
; Returns:
;		AX = new index into the PFT
;
; Error Returns:
;		AX = BAD_PFT_INDEX
;
; Registers Destroyed: 
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   SynthFont,<FAR,PUBLIC>,<si,di>

	ParmW	nPrototype
	ParmW	VertScale
	ParmW	HorzScale
	ParmW	hPID

cBegin
	
	cmp	Num_Phys_Fonts,MAX_PFT_INDEX	; indexing for one more entry?
	jge	SF_error_exit

	mov	si,Size_PFont_Tab
	cmp	si,Num_Phys_Fonts	; room for one more?
	jg	pf_table_big_enough

	add	si,PFT_GROW_SIZE	; new size of table
	mov	ax,SIZE PFont
	mul	si			; DX:AX = new num bytes in table

	farptr	dwNewSize,dx,ax
	cCall	GlobalRealloc,<PFont_Table, dwNewSize, GMEM_MOVEABLE>
	or	ax,ax
	jnz	pft_enlarged

SF_error_exit:
	mov	ax,BAD_PFT_INDEX	; error return
	jmp	SF_exit

pft_enlarged:
	mov	Size_PFont_Tab,si	; remember new table size

pf_table_big_enough:

	mov	es,lpPFont_Table.sel

	mov	ax,SIZE PFont
	mul	nPrototype
	mov	si,ax			; ES:SI --> prototype PFont entry

	mov	ax,SIZE PFont
	mul	Num_Phys_Fonts
	mov	di,ax			; ES:DI --> new PFont entry

	push	ds
	smov	ds,es			; DS:SI --> prototype
	assumes	ds,nothing

	mov	cx,((SIZE PFont)/2)
	rep	movsw			; copy prototype into new one
if ((SIZE PFont) AND 01h)
	movsb				; the odd byte if there is one
endif
	mov	di,ax			; ES:DI --> new entry
	xor	ax,ax

	mov	[di].ResHandle,ax	; mark as synthesized font
	mov	[di].Use_Count,ax	; no users yet
	mov	[di].PF_Handle,ax	; actual bits are loaded later

; for synthesized fonts, ResIndex is the index to the PFT entry of the
; prototype, instead of to a resource

	mov	bx,nPrototype
	mov	[di].ResIndex,bx

; the synthesized font is definitely above the line, and we need to 
; remember it's creator's PID.

	mov	bx,hPID
	mov	[di].PID_Handle,bx

	mov	[di].AboveLineCopy,ax	; not a copy.  a synthesized font
	mov	bx,VertScale
	mov	cx,HorzScale
	add	di,pfType		; ES:DI --> DeviceFont substruc
	cCall	SynthScale		; scale pertinent entries
	
SF_cleanup:
	pop	ds
	assumes	ds,data

	mov	ax,Num_Phys_Fonts	; AX = entry index of new font
	inc	Num_Phys_Fonts		; one more font firmly in table

SF_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; LoadSynthFont
;
; Entry:	
;
; Returns:
;		AX != 0
;
; Error Returns:
;		AX = 0
;
; Registers Destroyed: 
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;
; 8/25/88  [rong]  added support for compacted fonts
;-----------------------------------------------------------------------;

cProc   LoadSynthFont,<FAR,PUBLIC>,<si,di>

	ParmW	PFIndex
	ParmW	pTrans

	LocalD	lpPFT_Proto
	LocalW	seg_ProtoBits
	LocalW	orig_size
	LocalW	cySynthGlyph
	LocalW	hNewBits

	LocalW	HorzScale
	LocalW	VertScale
	LocalW	SizeIncrease	
	LocalB	bFirstDefault
	LocalW	DefaultCharOffset
	LocalW	DefaultCharWidth
	LocalW	NewDefaultCharOffset

	LocalW	hProto
	LocalW	DevFontVer

cBegin
	mov	ax,DeviceFontVersion
	mov	DevFontVer,ax		; make local copy of this

	mov	es,lpPFont_Table.sel
	mov	lpPFT_Proto.hi,es

	mov	SizeIncrease,0		; assume no growth

	mov	ax,SIZE PFont
	mul	PFIndex
	mov	di,ax			; ES:DI --> synth entry

	mov	ax,SIZE PFont
	mul	es:[di].ResIndex
	mov	si,ax			; ES:SI --> prototype
	mov	lpPFT_Proto.lo,ax

;!!!! hey, we only need to do this for real synth, don't we?
	mov	ax,es:[di].PixHeight
	cwd
	idiv	es:[si].PixHeight
	mov	VertScale,ax		; vertical scaling factor

	mov	ax,es:[di].AvgWidth
	cwd
	idiv	es:[si].AvgWidth
	mov	HorzScale,ax		; horizontal scaling factor

	mov	ax,es:[si].PF_Handle
	or	ax,ax			; is prototype already loaded?
	jnz	prototype_loaded

	cCall	LoadPFont,<es:[di].ResIndex, pTrans>	;no.  we need to load it
	or	ax,ax
	jnz	prototype_loaded

LSF_error_exit:
	xor	si,si			; error return
	jmp	LSF_exit

prototype_loaded:
	mov	hProto,ax
	cCall	LockResource,<hProto>	; get prototype bits
	or	dx,dx
	jz	LSF_error_exit

	cmp	DevFontVer,0300h	; need BigFonts?
	jne	prototype_ready		;   no.

	mov	es,dx
	cmp	es:[0].fhVersion,0300h	; is prototype already a big font?
	je	prototype_ready

	cCall	MakeBigFont,<hProto,es>	; make proto into BigFont
	or	dx,dx
	jz	LSF_error_exit

public prototype_ready
prototype_ready:
	mov	seg_ProtoBits,dx

	cCall	GlobalSize,<hProto>	; how much space does it take?

	mov	es,lpPFT_Proto.hi
	cmp	es:[di].AboveLineCopy,1	; making above line copy?
	je	do_bits_allocation	; yes. DX:AX = size we need

; 
; compute how much memory we need.  this is made more complicated by
; the fact that fonts are limited to 64K.  so we must continually test
; for overflow.
;
; new size = old size + 
;	((horzscale * vertscale - 1) * widthbytes * pixelheight)
;

	cmp	DevFontVer,0300h	; need BigFonts?
	je	big_font_scaling	;   scale a big font

	mov	orig_size,ax		; size of prototype

	xor	si,si
	mov	es,seg_ProtoBits	; segment of prototype
	mov	cx,HorzScale
	mov	bx,VertScale

scaling_attempt_loop:
	mov	ax,cx
	mul	bx
	jo	try_rescale		; over 64K?

	dec	ax

	mul	es:[si].ffhHeader.fhWidthBytes
	jo	try_rescale		; over 64K?

	mul	es:[si].ffhHeader.fhPixHeight
	jo	try_rescale		; over 64K?

	mov	SizeIncrease,ax		; remember how much we are growing

	add	ax,orig_size		; add to size of prototype
	jnc	legitimate_scaling

try_rescale:
	cmp	cx,1
	jle	try_vert_rescale
	dec	cx
	jmp	scaling_attempt_loop

;!!!! small moral issue here... in the C code, we do a check against 1 
;!!!! and decrement if > 1.  else we fail.  BUT if we have a 1-1 situation,
;!!!! then we have the starting size, which can't be bigger than 64K.
;!!!! so it's not really possible to get there.  what do we do?

try_vert_rescale:
	dec	bx
	jmp	scaling_attempt_loop

legitimate_scaling:
	mov	HorzScale,cx		; these could have changed
	mov	VertScale,bx
	jmps	do_bits_allocation

; scaling a BIGFONT.  these can go over 64K no problem, so things are
; a bit different...
; DX:AX = current size of font

big_font_scaling:
.386p
	shl	eax,16
	shrd	eax,edx,16		; EAX = DX:AX

	mov	ebx,eax
	xor	eax,eax

	mov	ax,HorzScale
	mul	VertScale		; AX = horz * vert

	mul	ebx			; 32-bit multiply

	shld	edx,eax,16		; DX:AX = size of scaled big font
.286p

; allocate room for the new font.  note that it is allocated as
; above the line and discardable.

do_bits_allocation:
	mov	si,ax			; remember size of block
	farptr	dwBitsSize,dx,ax
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_DISCARDABLE+GMEM_SHARE, dwBitsSize> ; allocate room
	or	ax,ax
	jnz	we_have_memory
	jmp	LSF_cleanup		; failure.  too bad

we_have_memory:
	mov	es,lpPFT_Proto.hi
	mov	es:[di].PF_Handle,ax	; remember new handle
	mov	hNewBits,ax
	push	es
	cCall	GlobalLock,<ax>
	pop	es

;
; make the synthesized font.  we need to copy over the prototype 
; information, and then do the proper scaling on the various parts
; of it.
;

make_synth_font:
	push	dx			; remember sel of new bits
	mov	si,lpPFT_Proto.lo	; ES:SI --> PFT entry of prototype
	mov	bx,pTrans		; DS:BX --> font transform

; we need to recalc height and width because they may have changed when
; the scaling factors were adjusted for sizing

;!!!!! which entries actually need this new number?????
;!!!!! also... what about the other scaled values?  shouldn't they change?

	mov	ax,es:[si].AvgWidth
	mul	HorzScale		; AX = actual width
	mov	[bx].ftWidth,ax		; font transform
	mov	es:[di].AvgWidth,ax	; font's PFT entry

	mov	ax,es:[si].PixHeight
	mul	VertScale		; AX = actual height
	mov	[bx].ftHeight,ax	; font transform
	mov	es:[di].PixHeight,ax	; font's PFT entry

; the overhang needs to be recalculated if the font is italicized
; because the transform height of the font may have changed above.

	test	[bx].ftAccelerator,TC_IA_ABLE	; italic simulation?
	jz	no_overhang_change	; no--> overhang doesn't change

	dec	ax
	shr	ax,1			; raster overhang = ((height-1) / 2)

	test	[bx].ftAccelerator,TC_EA_DOUBLE
	jz	overhang_recalced

	inc	ax			; emboldening overhang

overhang_recalced:
	mov	[bx].ftOverhang,ax	; new, recalced overhang

;
; now fill in the information into the new physical font.  first, copy
; the header info.  then we scale the header info, and finally we bloat
; the bits into the font we really want 
;

no_overhang_change:
	pop	es			; ES = sel of new bits

	push	ds
	mov	ds,seg_ProtoBits
	assumes	ds,nothing

	xor	si,si			; DS:SI --> prototype physical font
	xor	di,di			; ES:DI --> new bit space
	
	mov	cx,((SIZE FFHEADER) / 2)
	rep	movsw
if ((SIZE FFHEADER) AND 01h)
	movsb
endif

	mov	bx,VertScale
	mov	cx,HorzScale
	mov	di,ffhHeader.fhType
	cCall	SynthScale

	xor	si,si			; DS:SI --> prototype physical font
	xor	di,di			; ES:DI --> new bit space

	mov	ax,es:[di].ffhHeader.fhWidthBytes
	mul	cx			; width bytes gets scaled as well
	mov	es:[di].ffhHeader.fhWidthBytes,ax

	mov	es:[di].ffhHeader.fhDevice.lo,si	; NOT device font
	mov	es:[di].ffhHeader.fhDevice.hi,si
	mov	es:[di].ffHeader.fhBitsPointer.lo,si	; no bits pointer
	mov	es:[di].ffHeader.fhBitsPointer.hi,si
;
; we are now ready to update the width table.
;
; NOTE: we no longer support 1.0 format fonts.  we don't even check for
; them anymore.
;

	cmp	DevFontVer,0300h	; need BigFonts?
	jne	normal_font_scaling	;   no.  2.0 version scaling

scale_a_big_font:
	cCall	ScaleBigFont,<ds,es,HorzScale,VertScale>

	pop	ds
	assumes	ds,data
	jmp	LSF_success

normal_font_scaling:
	xor	cx,cx
	mov	cl,[si].ffhHeader.fhLastChar
	sub	cl,[si].ffhHeader.fhFirstChar
	inc	cx
	inc	cx			; number of glyphs to process

	mov	ax,[si].ffhHeader.fhPixHeight	; height of a glyph
	mul	VertScale
	mov	cySynthGlyph,ax		; this won't change

	xor	bx,bx
	mov	bl,[si].ffhHeader.fhDefaultChar

	add	si,ffhCharOffset	; DS:SI --> proto char offset table
	add	di,ffhCharOffset	; ES:DI --> synth char offset table

	inc	si
	and	si,0FFFEh		; make word aligned
	inc	di
	and	di,0FFFEh		; make word aligned

	shl	bx,1
	shl	bx,1
	add	bx,si			; DS:BX --> default char entry

; when tracking the default character and a single offset, we also
; want to make sure that the width matches before we conclude we
; have found a default character.  this is necessary in cases where
; the width is 0.  in that situation, the character following a default 
; character will have the same offset, though it need not be a
; default character.
	mov	ax,[bx].hi
	mov	DefaultCharOffset,ax	; offset of default char
	mov	ax,[bx].lo
	mov	DefaultCharWidth,ax
	mov	bFirstDefault,0

	mov	bx,[si].hi		; first character offset

;!!!! how about doing a byte multiply for the width?
re_offset_loop:
	lodsw				; AX = pixel width of glyph
	push	ax

	lodsw				; AX = offset of glyph
	cmp	ax,DefaultCharOffset	; is this a default char?
	pop	ax			; restore width

	jne	not_default_char

	cmp	ax,DefaultCharWidth
	jne	not_default_char

	cmp	bFirstDefault,0		; first occurence of default char?
	jz	first_time_default_char	; no.  just set new offset

	mul	HorzScale
	stosw				; newly scaled width
	mov	ax,NewDefaultCharOffset	; use new offset of default char
	stosw
	jmps	end_of_re_offset_loop

first_time_default_char:
	mov	bFirstDefault,1		; done the first default char
	mov	NewDefaultCharOffset,bx

not_default_char:
	push	ax
	
	mul	HorzScale
	stosw				; new width

	mov	ax,bx
	stosw				; new offset

	pop	ax			; char's proto width

	add	ax,7
	shr	ax,1
	shr	ax,1
	shr	ax,1

	mul	cySynthGlyph
	mul	HorzScale
	add	bx,ax			; offset of next glyph

end_of_re_offset_loop:
	loop	re_offset_loop		; go on to next glyph

; now bloat the bits

	xor	si,si			; DS:SI --> prototype physical font

	push	[si].ffhHeader.fhWidthBytes
	push	[si].ffhHeader.fhPixHeight
	push	HorzScale
	push	VertScale

	mov	di,es:[si].ffhBitsOffset.lo	; ES:DI --> new bitmap
	mov	si,[si].ffhBitsOffset.lo	; DS:SI --> prototype bitmap

	cCall	Bloat

; copy the face name

	xor	di,di			; offset to start of font
	mov	ax,[di].ffhHeader.fhFace.lo	; offset in prototype

	mov	si,ax			; DS:SI --> where facename is

	cmp	ax,[di].ffhBitsOffset.lo
	jb	face_name_before_bits

	add	ax,SizeIncrease

face_name_before_bits:
	mov	es:[di].ffhHeader.fhFace.lo,ax	; offset in new font
	mov	di,ax			; ES:DI --> where facename goes

copy_face_name_loop:
	lodsb
	stosb
	or	al,al
	jnz	copy_face_name_loop

	pop	ds
	assumes	ds,data

LSF_success:
	cCall	GlobalUnlock,<hNewBits>
	mov	ax,1			; successful return

; 
; being done with the prototype, we need to clean up after ourselves.
; unlock the bits.  then, if there were no other users for the font, 
; we free up the resource and leave the font unloaded
;

LSF_cleanup:
	mov	si,ax			; remember return

	les	di,lpPFT_Proto

	push	es
	cCall	GlobalUnlock,<hProto>
	pop	es

	cmp	es:[di].Use_Count,0	; was it already being used
	jg	LSF_exit		; yes.  we don't need to free it

free_res_loop:
	push	es
	cCall	FreeResource,<hProto>
	pop	es
	or	ax,ax
	jnz	free_res_loop

	mov	es:[di].PF_Handle,ax	; as though it was never loaded

LSF_exit:
	mov	ax,si
cEnd

sEnd	nres
end
