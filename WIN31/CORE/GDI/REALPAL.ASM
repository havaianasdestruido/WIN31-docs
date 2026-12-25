
	%out	Realize Palettes
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: realpal.asm
;
; Realize Palettes.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987, 1988  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;  Wednesday 7-December-1988 16:57   -by-   Ron Gery [rong]
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include	gdiobj.inc
	include gdidc.inc
	include gdimeta.inc
	include	gdiinfo.inc
	include	gdipal.inc
	include gdimem.inc
	.286p
	.list

	ExternFP	GlobalLock
	ExternFP	GlobalUnLock
	ExternFP	GlobalAlloc
	ExternFP	GlobalSize
	ExternFP	GlobalFree

	ExternFP CheckMetaFile
	ExternFP	ColorMatch

sBegin  data

	ExternW		hForePalette		; current foreground palette
	ExternW		hCurPalette		; currently realized palette

	ExternW		LDefaultPalette		; handle to default palette

sEnd    data


createSeg _PALETTE,nres,byte,public,CODE
sBegin	nres
assumes cs,nres

;--------------------------Public-Routine-------------------------------;
; PreRealizePalette
;
; we have a palette that has never been realized being realized as
; a background palette.  this is not good.  we need to set up foregroud
; indices for this palette before we realize it in the background.
;
; SO... we set up a copy of the physical palette and then realize
; the logical palette as a foreground palette based on this fake phys
; palette.  nothing gets sent down to the device.
;
; Entry: 	
; 		ES = selecor of physical palette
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
	assumes	ds,nothing

cProc	PreRealizePalette,<NEAR,PUBLIC>,<si,di,es,ds>

	ParmW	hDC
	ParmW	hPalette

	LocalW	hRealDevPal
	LocalW	wBlockSize

cBegin
	mov	ax,_DATA
	mov	ds,ax
	assumes	ds,data

	mov	si,hDC
	LMHtoP	si
	mov	si,[si].pLDevice
	mov	ax,[si].hPhysPalette	; get physical palette handle
	mov	hRealDevPal,ax

	mov	di,es			; don't lose selector of current phys
	cCall	GlobalSize,<ax>

	mov	wBlockSize,ax

	farptr	dwSize,dx,ax
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_SHARE,dwSize>

	or	ax,ax
	jz	PreReal_exit

	mov	[si].hPhysPalette,ax	; new, fake physical palette

	cCall	GlobalLock,<ax>
	mov	ds,di			; selector of real phys pal
	assumes	ds,nothing

	push	si			; --> LDevice

	mov	es,dx			
	mov	di,ax			; ES:DI --> fake palette
	mov	si,ax			; DS:SI --> real palette

	mov	cx,wBlockSize
	shr	cx,1
	rep	movsw			; copy real onto fake

	mov	ax,_DATA		; restore to data
	mov	ds,ax
	assumes	ds,data

	mov	cx,FB_PREFORE
	cCall	MatchAPal,<hDC,hPalette,cx>

	mov	ax,_DATA		; restore to data
	mov	ds,ax
	assumes	ds,data

; restore things back to normal

	pop	si			; --> LDevice

	mov	di,hRealDevPal
	xchg	di,[si].hPhysPalette	; restore real phys palette

	cCall	GlobalUnlock,<di>
	cCall	GlobalFree,<di>		; get rid of the fake one

PreReal_exit:
cEnd

assumes ds,data
;--------------------------Public-Routine-------------------------------;
; MatchAPal
;
; Entry: 	
;
; Returns: 
;		DX = num physical pal changes
;		AX = num matching changes
;
; Error Returns: 
;
; Registers Destroyed: DS,ES
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	MatchAPal,<NEAR,PUBLIC>,<si,di>

	ParmW	hDC
	ParmW	hPalette
	ParmW	wForeBack	; 0 --> foreground, 1 --> background
				; -1 --> foreground reset translate

	LocalW	hDevPal
	LocalW	hLogPal
	LocalW	NowRealTime	; current realization ID
	LocalW	pStartFill

	LocalW	nLogEntries
	LocalW	nPhysEntries

	LocalW	nPhysChanged	; number of changes in physical palette
	LocalW	nTransChanged	; number of changes in translation

	LocalW	LastUsableEntry

	LocalB	fNotOverwritable
	LocalW	cCounter
	LocalW	wRealizeState	; realize flags of palette
	LocalW	LargestStatic

cBegin
	mov	nPhysChanged,0
	mov	nTransChanged,0
	mov	si,hDC
	LMHtoP	si

	mov	si,[si].pLDevice
	mov	ax,[si].hPhysPalette	; get physical palette handle
	or	ax,ax
	jnz	we_can_match

jmpMAP_exit:
	jmp	MAP_exit		; there isn't a physical palette

;
; if we are realizing either a foreground palette or the default 
; palette, the translate table is going to be NULL.  set it now.
;
; if background, we will set the translate table later on.

we_can_match:
	cmp	wForeBack,FB_NEWBACK
	je	non_default_match
		   
	xor	ax,ax
	farptr	lpTrans,ax,ax
	cCall	[si].OEMSetPalTrans,<lpTrans>

; if resetting a foreground or setting default, we are done.

	cmp	wForeBack,FB_OLDFORE	; simply reset foreground translate?
	je	jmpMAP_exit

	mov	bx,hPalette
	cmp	bx,LDefaultPalette	; is it the default palette?
	je	jmpMAP_exit

; 
; real matching needs to be done.  do it.
;

non_default_match:
	mov	ax,[si].RealTime
	mov	NowRealTime,ax		; latest realization ID

	mov	ax,[si].hPhysPalette	; get physical palette handle
	mov	hDevPal,ax
	cCall	GlobalLock,<ax>
	mov	es,dx
	mov	di,ax			; ES:DI --> physical palette

	mov	bx,hPalette
	LMHtoP	bx			; --> logical palette

	mov	ax,[bx].ilpFlags
	mov	wRealizeState,ax

	mov	ax,[bx].ilphPal

	mov	hLogPal,ax
	push	es
	cCall	GlobalLock,<ax>
	pop	es

	mov	si,ax
	mov	ds,dx			; DS:SI --> logical palette
	assumes	ds,nothing

	mov	cx,[si].phNumEntries
	mov	nLogEntries,cx

; update previous indices with current values

	lea	bx,[si].phColors

cur_to_prev_loop:
	mov	dx,[bx].peCurIndex
	mov	[bx].pePrevIndex,dx
	add	bx,SIZE PaletteEntry
	loop	cur_to_prev_loop


; DS:SI --> logical palette
; ES:DI --> physical palette

	mov	ax,es:[di].ldpNumEntries
	mov	nPhysEntries,ax

	cmp	wForeBack,FB_NEWFORE	; foregound or background palette?
	jge	match_fore_pal
	jmp	match_back_pal

      	.erre	(FB_NEWBACK LT FB_NEWFORE)
      	.erre	(FB_OLDFORE LT FB_NEWFORE)
      	.erre	(FB_PREFORE GT FB_NEWFORE)

; 
; foreground palette
;
; this is the foreground palette, and all of its colors should be realized.
;
; if the palette has not been realized yet, match from scratch.
;
; if it has been realized, use the foreground indices to re-establish
; it in the physical palette.  if entries are already properly set, leave
; them there.
;
; since we are realizing a new foreground palette, the realization
; count needs to be incremented to tell the world that there is a new
; foreground setup in there.
;

match_fore_pal:
	cmp	wForeBack,FB_PREFORE
	je	no_realtime_update	; don't update if prerealizing
	push	ds			; save selector to palette
	mov	bx,_DATA
	mov	ds,bx
	assumes	ds,data
	mov	bx,hDC
	LMHtoP	bx
	mov	bx,[bx].pLDevice
	inc	[bx].RealTime		; new Realization ID
	inc	NowRealTime		; our local copy increases, too
	pop	ds
	assumes	ds,nothing		; DS:SI --> logical palette

no_realtime_update:
	mov	bx,es:[di].ldpNumReserved
	shl	bx,1			; numres is 2*res_entries_at_start
	.errnz	((SIZE PaletteColor)-4)
	add	bx,ldpColors		; ES:BX --> first non-system

	mov	ax,es:[di].ldpNumReserved

	mov	cx,nPhysEntries
	sub	cx,ax			; number of non-reserved

; mark all non-static entries as unused.
;
; take out leftover PC_RESERVED (animation) flags

un_use_palette_loop:
	and	es:[bx].pcFlags,(NOT (PC_FOREGROUND OR PC_RESERVED))
	add	bx,SIZE PaletteColor	; move to next entry
	loop	un_use_palette_loop

	cmp	wRealizeState,PR_REALIZED ; was it ever realized?
	je	rerealize_fore_pal

	jmp	match_back_pal		;   no.  do full match

; 
; foreground palette has been previously matched, so we know how to 
; put it back in.  slam it in there.
;

rerealize_fore_pal:
	add	si,phColors		; DS:SI --> palette entries

	mov	cx,nLogEntries

slam_foreground_palette_loop:
	mov	ax,[si].peForeIndex
	cmp	ax,[si].peCurIndex
	je	fore_no_trans_change
	inc	nTransChanged		; there is a change in trans table

fore_no_trans_change:
	mov	[si].peCurIndex,ax

	shl	ax,1
	shl	ax,1			; get offset of physical entry
	.errnz	((SIZE PaletteColor)-4)

	mov	bx,ax
	add	bx,ldpColors		; ES:BX --> entry in question

; since reserved entries as marked with PC_FOREGROUND always, they
; don't get overwritten

	test	es:[bx].pcFlags,PC_FOREGROUND	; already set?
	jnz	fore_entry_slammed	;   yes.  nothing to do here

; check to see if color is already in physical palette

	test	[si].peColor.pcFlags,PC_EXPLICIT
	jnz	fore_entry_slammed	; explicit color.  set nothing.

	mov	ax,word ptr [si].peColor.pcRed
	mov	dx,word ptr [si].peColor.pcBlue

	cmp	ax,word ptr es:[bx].pcRed
	jne	slam_new_fore_color

	cmp	dl,es:[bx].pcBlue
	jne	slam_new_fore_color	; entry needs to change

	and	dh,PC_RESERVED		; get animating bit
	push	dx
	mov	dl,es:[bx].pcFlags	;
	and	dl,PC_RESERVED		; get animating bit
	xor	dl,dh			; is animate state changing?
	pop	dx
	jz	fore_entry_slammed	;   no.  no need for change

; need to actually set a new color.  do it.

slam_new_fore_color:
	mov	word ptr es:[bx].pcRed,ax	; red and green
	mov	word ptr es:[bx].pcBlue,dx	; blue and flags

	inc	nPhysChanged		; one more entry changed

fore_entry_slammed:
	or	es:[bx].pcFlags,(PC_USED OR PC_FOREGROUND) ; it is used!
	add	si,SIZE PaletteEntry	; move to next logical entry

	loop	slam_foreground_palette_loop


;
; if any entries have changed,  send down a new palette.
;

	cmp	nPhysChanged,0
	jz	no_new_entries

set_device_palette:
	mov	bx,_DATA
	mov	ds,bx
	assumes	ds,data

	mov	bx,hDC
	LMHtoP	bx
	mov	bx,[bx].pLDevice

	xor	di,di			; ES:DI --> physical palette

	xor	ax,ax
	mov	cx,nPhysEntries

	add	di,ldpColors		; ES:DI --> actual entries
	farptr	lpEntries,es,di
	cCall	[bx].OEMSetPalette,<ax,cx,lpEntries>

no_new_entries:
	jmp	nice_exit

;
; color matching...
;
; either this is a background palette OR a foreground palette that is
; being realized for the first time.
;
; one new scenario to consider.  realizing a background palette, but
; one that has ALREADY been realized with the current scenario (ie
; its RealTime matches the current setting).  in this case, we are 
; already matched, and all we need to do is set the translate table.

; DS:SI --> logical palette
; ES:DI --> physical palette

public match_back_pal
match_back_pal:
	cmp	wForeBack,FB_NEWFORE
	je	do_current_realization	; real foregrounds don't need this

	cmp	wForeBack,FB_PREFORE
	je	do_current_realization	; already doing a prerealization

	cmp	wRealizeState,PR_REALIZED	
	jne	do_prerealize		; force prerealization 

	mov	ax,NowRealTime
	cmp	[si].phCurRealTime,ax	; already matched for scenario?
	jne	do_current_realization
	jmp	finished_back_match	;   yes. just set up translate table

; matching for a background palette, but it has never been realized
; in the foreground...  to set up legitimate foreground indices, we
; "pre-realize" the palette to set up the proper info

do_prerealize:
	cCall	PreRealizePalette,<hDC, hPalette>

do_current_realization:
	mov	ax,NowRealTime
	mov	[si].phCurRealTime,ax	; palette matched to current ID

	add	si,phColors		; DS:SI --> logical entries
	mov	cx,nLogEntries
	mov	cCounter,cx

	mov	ax,nPhysEntries
	shl	ax,1
	shl	ax,1
	.errnz	((SIZE PaletteColor)-4)
	add	ax,ldpColors		; AX = size of table in bytes
	mov	LastUsableEntry,ax	; end of the palette

	mov	pStartFill,di
	add	pStartFill,ldpColors	; first entry in table

	mov	fNotOverwritable,(PC_FOREGROUND OR PC_USED)

match_back_loop:
	mov	ax,word ptr [si].peColor.pcRed
	mov	dx,word ptr [si].peColor.pcBlue

	farptr	dwRGB,dx,ax
	farptr	lpPhysPal,es,di	
	push	es
	cCall	ColorMatch,<dwRGB,lpPhysPal>
	pop	es

	or	dx,dx
	jnz	imperfect_match

; exact match found.  neat.  we don't have to change a thing.
;
; but we do need to see if physical palette needs to be overwritten.

	mov	bx,ax
	shl	bx,1
	shl	bx,1
	.errnz	((SIZE PaletteColor)-4)
	add	bx,ldpColors		; ES:BX --> physical entry chosen

	test	[si].peColor.pcFlags,PC_EXPLICIT	; if explicit,
	jnz	entry_back_matched		;   do not mark as used

	or	es:[bx].pcFlags,(PC_USED OR PC_FOREGROUND)
	jmps	entry_back_matched

; exact match not found.  see if we have room for it.

imperfect_match:
	mov	bx,pStartFill
	or	bx,bx			; any more free entries?
	jz	entry_back_matched	; no.  

look_for_overwrite:
	mov	dl,fNotOverwritable

look_for_overwritable_loop:
	test	es:[bx].pcFlags,dl
	jz	replace_opening

	add	bx,SIZE PaletteColor
	cmp	bx,LastUsableEntry
	jl	look_for_overwritable_loop

; out of empty entries...  overwrite used ones not used by foreground

	test	dl,PC_USED		; already try overwriting back?
	jz	all_filled_for_back	;    yes. no more room

	and	fNotOverwritable,NOT PC_USED	; allow override of USED
	mov	pStartFill,ldpColors	; first entry in table
	mov	bx,pStartFill
	jmps	look_for_overwrite	; try overwriting again

all_filled_for_back:
	mov	pStartFill,0		; table is FULL
	jmps	entry_back_matched	; use matched entry

; an overwritable entry was found. fill it with the new color info.

replace_opening:
	mov	pStartFill,bx		; new start point for search

	mov	ax,word ptr [si].peColor.pcRed	; red and green
	mov	word ptr es:[bx].pcRed,ax

	mov	ax,word ptr [si].peColor.pcBlue	; blue and flags
	or	ah,(PC_USED OR PC_FOREGROUND)	; marked as very used
	mov	word ptr es:[bx].pcBlue,ax

	inc	nPhysChanged		; an entry actually changed

; get index of this new location

	mov	ax,bx		
	sub	ax,ldpColors
	shr	ax,1
	shr	ax,1			; index that we matched to 
	.errnz	((SIZE PaletteColor)-4)

entry_back_matched:
	mov	[si].peCurIndex,ax	; set the new index
	add	si,SIZE PaletteEntry	; move to next entry
	dec	cCounter
	jbe	finished_back_match
	jmp	match_back_loop

;
; the entire palette is now properly matched.  but there are still
; some loose ends.
;
; if foreground palette, we need to set the foreground indices.
;
; if background palette, we need to set a new translate table.
;
; either case, we may need to set some new entries in the device's 
; palette.


public finished_back_match
finished_back_match:
	mov	si,phColors		; DS:SI --> first log palette entry

	cmp	wForeBack,FB_NEWFORE	; foregound or background palette?
	jl	background_translate
	.erre	(FB_NEWBACK LT FB_NEWFORE)
	.erre	(FB_OLDFORE LT FB_NEWFORE)
	.erre	(FB_PREFORE GT FB_NEWFORE)

	mov	cx,nLogEntries
	mov	nTransChanged,cx	; all entries changed in trans table

new_fore_indices_loop:
	mov	ax,[si].peCurIndex
	mov	[si].peForeIndex,ax	; establish the new foreground index
	add	si,SIZE PaletteEntry	; move on to next entry
	loop	new_fore_indices_loop

; if we are performing a pre-realize, we don't want to send anything 
; down to the device.

	cmp	wForeBack,FB_PREFORE	; doing a pre-realize?
	je	jmpnice_exit		;   yes.  don't set anything on dev

	cmp	nPhysChanged,0		; any physical palette changes?
	je	jmpnice_exit		
	jmp	set_device_palette	;   yes.  set the new stuff.
jmpnice_exit:
	jmp	nice_exit		


background_translate:
	mov	cx,nPhysEntries		; trans table is phys pal big

	sub	sp,cx
	sub	sp,cx			; make room for trans table on stack
	mov	di,sp			; SS:DI --> translate table

	push	es			; don't lose physical pal selector

	smov	es,ss			; ES:DI --> translate table
	xor	ax,ax

init_trans_table_loop:
	stosw				; start out with identity table
	inc	ax
	loop	init_trans_table_loop

	pop	es			; restore ES=physical pal selector

	mov	bx,es:[0].ldpNumReserved
	shr	bx,1			; BX = 1 + largest static on low end
	mov	dx,nPhysEntries
	sub	dx,bx			; DX = smallest static on hi end
	mov	LargestStatic,bx

	mov	di,sp
	mov	nTransChanged,cx	; CX = 0 (trans change from previous)
	mov	cCounter,cx		; CX = 0 (non-identity translations)
	mov	cx,nLogEntries

make_back_translate_loop:
	mov	ax,[si].peCurIndex
	cmp	ax,[si].pePrevIndex	; current mapping same as previous?
	je	no_trans_change		;   yes.  translate entry is same

	inc	nTransChanged		; one more real translation

no_trans_change:
	mov	ax,[si].peForeIndex
	cmp	ax,[si].peCurIndex	; identity translation?
	je	back_trans_set		;   yes.  nothing to set.

	cmp	ax,LargestStatic	; static on low end?
	jl	back_trans_set		;   yes.  no change
	cmp	ax,dx			; static on high end?
	jge	back_trans_set		;   yes.  no change

	inc	cCounter		; one more non-identity translate
	mov	bx,ax
	shl	bx,1			; word offset of entry

	add	bx,di			; SS:BX --> translate entry 
	mov	ax,[si].peCurIndex
	mov	ss:[bx],ax		; getting from foreground to current

back_trans_set:
	add	si,SIZE PaletteEntry	; move to next entry
	loop	make_back_translate_loop

	mov	si,_DATA
	mov	ds,si
	assumes	ds,data

	mov	si,hDC
	LMHtoP	si
	mov	si,[si].pLDevice

	cmp	nPhysChanged,0
	jz	set_background_translate

	xor	di,di			; ES:DI --> physical palette
	mov	bx,ldpColors		; ES:BX --> first palette entry

	farptr	lpEntries,es,bx
	cCall	[si].OEMSetPalette,<di,nPhysEntries,lpEntries>

public set_background_translate
set_background_translate:
	cmp	cCounter,0		; any non-identity translates?
	jnz	back_real_trans

	xor	ax,ax			; values for NULL translate
	xor	bx,bx
	jmps	background_set_trans

back_real_trans:
	mov	bx,sp			; --> start of translate table
	mov	ax,ss

background_set_trans:
	farptr	lpTrans,ax,bx
	cCall	[si].OEMSetPalTrans,<lpTrans>

	mov	ax,nPhysEntries
	shl	ax,1
	add	sp,ax			; reset stack

nice_exit:
	cCall	GlobalUnlock,<hLogPal>

	cCall	GlobalUnlock,<hDevPal>

	mov	bx,_DATA
	mov	ds,bx
	assumes	ds,data
	mov	bx,hPalette
	LMHtoP	bx
	mov	[bx].ilpFlags,PR_REALIZED

MAP_exit:

	mov	dx,nPhysChanged
	mov	ax,nTransChanged
cEnd

;--------------------------Public-Routine-------------------------------;
; RealizeDefaultPalette
;
; "take away" the current foreground palette from the system palette
; and set up the default palette as the current.  this is used when
; an app goes away, and we want to "free" up the palette for everyone.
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

cProc	RealizeDefaultPalette,<FAR,PUBLIC,EXPORTED>,<si>

	ParmW	hDC

cBegin
	mov	bx,hDC
	LMHtoP	bx
	mov	si,[bx].pLDevice
	mov	bx,[bx].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; palette capable?
	jz	RDP_exit

	cCall	GlobalLock,<[si].hPhysPalette>
	mov	es,dx
	mov	bx,ax

	mov	ax,es:[bx].ldpNumReserved
	mov	cx,es:[bx].ldpNumEntries	; CX = num not reserved

	sub	cx,ax
	shl	ax,1			; half reserved * size entry
	.errnz	(SIZE PALETTECOLOR)-4

	add	bx,ldpColors
	add	bx,ax			; ES:BX --> first non-reserved

	mov	al,(NOT PC_FOREGROUND)	; want to unset the FOREGROUND flag

empty_palette_loop:
	and	es:[bx].pcFlags,al	; unset	FOREGROUND flag
	add	bx,(SIZE PaletteColor)
	loop	empty_palette_loop

	cCall	GlobalUnlock,<[si].hPhysPalette>
	inc	[si].RealTime		; new realization ID

	mov	ax,LDefaultPalette
	mov	hCurPalette,ax		; it's the new current palette
	mov	hForePalette,ax		; it's the new foreground palette

	mov	cx,FB_OLDFORE		; reset the "default" translate table
	cCall	MatchAPal,<hDC,ax,cx>

RDP_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; GDIRealizePalette
;
; if (hCurPalette == 0), then we know that there is no valid palette
; and we always need to re-realize.  if not, and we are realizing a
; foreground palette, then we need only re-establish its translate table.
;
; Entry: 	
;
; Returns: 	
;		DX = num physical pal changes
;		AX = num matching changes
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

cProc	GDIRealizePalette,<FAR,PUBLIC,EXPORTED>

	ParmW	hDC

cBegin
        ValidDebug?  hDC,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? hDC,METAREALIZEPALETTE,RP_exit

	mov	bx,hDC
	LMHtoP	bx
	mov	cx,[bx].dchPal		; DC's palette

	xor	ax,ax			; assume there is nothing to do
	cwd				; physical change = 0 as well
	mov	bx,[bx].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; palette capable?
	jz	RP_exit

	cmp	cx,hCurPalette
	je	RP_exit			; already current palette...

	mov	dx,cx
	xchg	dx,hCurPalette		; new current palette

	cmp	cx,LDefaultPalette	; is it the default palette?
	jne	non_default_realize	
	mov	ax,FB_OLDFORE		;   yes.  easy force in
	jmps	match_the_thing

non_default_realize:
	mov	ax,FB_NEWBACK		; assume background palette
	cmp	cx,hForePalette		; is it foreground?
	jne	match_the_thing		;   no.  background matching

	inc	ax			; indicate foreground
	.errnz	FB_OLDFORE-FB_NEWBACK-1

	mov	bx,cx
	LMHtoP	bx			; BX --> palette
	cmp	[bx].ilpFlags,PR_REALIZED
	jne	force_realize		; needs realization in foreground

	or	dx,dx			; was there an old current?
	jnz	match_the_thing		;   yes. already current foreground

force_realize:
	inc	ax			; realize new foreground pal
	.errnz	FB_NEWFORE-FB_OLDFORE-1

match_the_thing:
	cCall	MatchAPal,<hDC,cx,ax>

RP_exit:
cEnd

sEnd	nres
end
