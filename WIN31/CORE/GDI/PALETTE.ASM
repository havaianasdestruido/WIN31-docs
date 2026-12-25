	title	Palette Things
	%out	Palette Things
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: palette.asm
;
; Create, Select, Mess with palette objects.
; 
; Created:
; Author:
;
; Copyright (c) Microsoft Corporation 1988-1990.  All Rights Reserved.
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
; Created by RonG	11-03-88
;-----------------------------------------------------------------------;

FIREWALLS = 0

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include	gdiobj.inc
	include gdidc.inc
	include gdirgn.inc
	include gdimeta.inc
	include	gdiio.inc		; for metafile hack
	include gdimetas.inc		; for metafile hack
	include	gdiinfo.inc
	include	gdipal.inc
	include gdimem.inc
	include	gdiesc.inc
	include	gdibitm.inc
	include	njmp.mac
	.286p
	.list

	ExternFP	GlobalAlloc
	ExternFP	GlobalFree
	ExternFP	GlobalLock
	ExternFP	GlobalUnLock
	ExternFP	GlobalRealloc

	ExternFP	LocalAlloc
	ExternFP	LocalReAlloc
ifdef DEBUG
        ExternFP DebugLocalFree              ;Free a local handle
        LocalFree   equ <DebugLocalFree>
else
        ExternFP LocalFree
endif
	ExternFP	LocalSize
	ExternFP	LocalLock
	ExternFP	LocalUnlock

	ExternFP        GetCurrentTask

ifdef   DEBUG
	ExternFP        DebugFillBuffer
endif;  DEBUG

	ExternNP	MatchAPal
	ExternFP	farGDILocalAlloc
	ExternFP	RgnWalk
	ExternFP	GetPMetaFile

	ExternFP CheckMetaFile
	ExternFP	RonHatesThis

NUM_DEF_RESERVED	equ	16	

sBegin  data

        ExternD ObjectCount

	ExternW	LDefaultPalette		; handle to default palette

	ExternB	VGAPalette

GlobalW		hForePalette,0		; current foreground palette
GlobalW		hCurPalette,0		; currently realized palette
sEnd    data


createSeg _PALETTE,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; CreatePalette
;
; Entry: 	
;
; Returns: 	
;		AX = handle of palette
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


cProc	ICreatePalette,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmD	lpPaletteInfo
	
	LocalW	hPal			; actual palette info

ifdef   DEBUG
	LocalW	hTask			; current task handle
endif;  DEBUG

cBegin
ifdef   DEBUG
        cCall   GetCurrentTask
        or      ax,ax
        jz      jmpCP_exit
        mov     hTask,ax                ; current task handle
endif;  DEBUG

	les	bx,lpPaletteInfo

	xor	ax,ax			; assume early error
	cmp	es:[bx].piVersion,0300h	; version we understand?
	je	legal_version
jmpCP_exit:
	jmp	CP_exit			;    no.  fail call

legal_version:
	mov	ax,SIZE PaletteEntry
	mov	cx,es:[bx].piNumEntries
	mul	cx
	jcxz	jmpCP_exit		; don't create if no entries (AX=0)

	add	ax,((SIZE PaletteHeader)-1)
	adc	dx,0			; DX:AX = room we need for palette

	farptr	dwSize,dx,ax
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_SHARE,dwSize>
	or	ax,ax
	jz	CP_exit

	mov	hPal,ax

	cCall	GlobalLock,<ax>
	mov	es,dx
	mov	di,ax			; ES:DI --> palette 

	push	ds
	lds	si,lpPaletteInfo
	assumes	ds,nothing

	add	si,piNumEntries
	mov	cx,[si]			; number of entries

	movsw				; copy number of entries
	.errnz	phNumEntries

	mov	ax,-1
	stosw				; init with ridiculous realization ID
	.errnz	phCurRealTime-phNumEntries-2

	xor	ax,ax			; to init indices

	.errnz	phColors- phCurRealTime - 2
	.errnz	piColors - piNumEntries - 2

; now copy color information

copy_palette_loop:
	stosw				; foreground index
	stosw				; current index
	stosw				; previous index

	movsw				; color information
	movsw
	loop	copy_palette_loop

	.errnz	pcRed
	.errnz	pcGreen - pcRed - 1
	.errnz	pcBlue - pcGreen - 1
	.errnz	pcFlags - pcBlue - 1

	.errnz	peForeIndex
	.errnz	peCurIndex - peForeIndex - 2
	.errnz	pePrevIndex - peCurIndex - 2
	.errnz	peColor - pePrevIndex - 2

	pop	ds
	assumes	ds,data

	cCall	GlobalUnlock,<hPal>


; with the actual palette all squared away, it's time to make the 
; local object handle for it.

        mov     ax,SIZE ilPalette
        cCall   farGDILocalAlloc,<ax>
	or	ax,ax
	jnz	fill_in_object

	cCall	GlobalFree,<hPal>	; get rid of memory
	xor	ax,ax
	jmps	CP_exit

fill_in_object:
	mov	bx,ax

	LMHtoP	di,bx
	smov	es,ds			; ES:DI --> palette object

        xor     ax,ax
        stosw				; last in chain
        mov     ax,OBJ_PALETTE
        stosw				; palette type
        mov     ax,word ptr ObjectCount
        stosw
        mov     ax,word ptr ObjectCount+2
        stosw
        add     word ptr ObjectCount,1
        adc     word ptr ObjectCount+2,0
	xor	ax,ax
	stosw				; no MetaList at the start
	.errnz	ilObjType-2
	.errnz	ilObjCount-ilObjType-2
	.errnz	ilObjMetaList-ilObjCount-4

ifdef   DEBUG
        stosw                           ; 0 selection count
        .errnz  ilObjSelCount-ilObjMetaList-2

        mov     ax,hTask                ;Get Current task handle
        stosw
	.errnz	ilObjTask-ilObjSelCount-2
endif;  DEBUG

        mov     ax,hPal
	stosw				; handle to the palette
	.errnz	ilphPal - ilPaletteHead - (SIZE ilObjHead)

	xor	ax,ax
	stosw
	.errnz	ilpUseCount - ilphPal - 2

	stosw
	.errnz	ilphLDevice - ilpUseCount - 2
	stosw				; realization state = brand new
	.errnz	PR_BRANDNEW
	.errnz	ilpFlags - ilphLDevice - 2

	stosw
	.errnz	ilphMetaList - ilpFlags - 2

	mov	ax,bx			; return handle to palette object 

CP_exit:
cEnd


;--------------------------Public-Routine-------------------------------;
; GDISelectPalette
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

cProc	GDISelectPalette,<FAR,PUBLIC,EXPORTED>,<si>

	ParmW	hDC
	ParmW	hPalette
	ParmW	bBackPal

cBegin
        ValidDebug?  hDC,OBJ_DC,OBJ_METAFILE
        ValidDebug?  hPalette,OBJ_PALETTE

; if DC is a metafile, we need to set it up in the palette's meta list.
; yes, this is a hack.  but we need to maintain this kind of information
; so that we can metafile the AnimatePalette() call later on.

	mov	si,hDC
	VNotify? si,bx
	LMHtoP	si
        mov     cx,[si].ilObjType
        and     cx,NOT OBJ_FLAGS
	cmp	cx,OBJ_METADC
	jge	do_metafile_select
     	jmp	not_metafile_select

do_metafile_select:
	mov	bx,hPalette
	LMHtoP	bx
	inc	[bx].ilpUseCount

	mov	si,bx			; remember pPalette

	cmp	[bx].ilphMetaList,0	; is there already a list?
	jnz	resize_for_new_dc	;   yes.  add the new DC

; the meta list is not there yet.  make one.

	mov	ax,(SIZE PalMetaList)
	cCall	LocalAlloc,<LMEM_MOVEABLE+LMEM_ZEROINIT,ax>	 ; zero out things, too
	or	ax,ax
	jnz	legit_list
	jmp	SelPal_real_exit

legit_list:
	mov	[si].ilphMetaList,ax	; new list
	jmps	add_dc_to_list

resize_for_new_dc:
	cCall	LocalSize,<[si].ilphMetaList>
	inc	ax
	inc	ax

	xor	cx,cx
	cCall	LocalRealloc,<[si].ilphMetaList, ax, cx>

add_dc_to_list:
	mov	bx,ax			
	LMHtoP	bx			; BX --> metalist

	mov	ax,[bx].pmlNum
	inc	[bx].pmlNum

	add	bx,pmlhDC		; BX --> array of DCs

	shl	ax,1			; skip over array of words

	add	bx,ax
	.errnz	pmlhDC-pmlNum-2
	.errnz	pmlNum

	mov	ax,hDC
	mov	[bx],ax			; add DC to the list


; now we still need to deselect the previous palette.  unfortunately, 
; since MetaDCs don't keep track of this like normal DCs, we need 
; to work through some metafile hacking to get to the information.

	cCall	GetPMetaFile,<hDC>
	mov	bx,ax
	LMHtoP	bx			; --> metafile

	mov	bx,[bx].recCurObjects+(((OBJ_PALETTE - MIN_OBJ + 1) -1) *2)
					; handle of palette currently in DC
	or	bx,bx			; is there an old palette?
	jz	finish_metafile_nonsense	; no.  we are ready to finish

	LMHtoP	bx			; --> palette being selected out
	dec	[bx].ilpUseCount	; one less user DC

	mov	si,[bx].ilphMetaList
	LMHtoP	si

	mov	cx,[si].pmlNum
	mov	dx,si			; remember pointer to list
	add	si,pmlhDC
	mov	ax,hDC

search_for_DC:
	cmp	word ptr [si],ax
	je	found_match
	inc	si
	inc	si
	loop	search_for_DC

	int	3			; !!!!!!!!! DC not found.  bad stuff

; compact the list

replace_entry:
	mov	ax,[si+2]
	mov	[si],ax
	inc	si
	inc	si			; move to next entry
found_match:
	loop	replace_entry
	
	mov	si,dx
	dec	[si].pmlNum
	jg	finish_metafile_nonsense

; no more DCs.  free the hunk 

	xor	ax,ax
	xchg	[bx].ilphMetaList,ax
	cCall	LocalFree,<ax>

; with things all set, we can now metafile the call

finish_metafile_nonsense:
	mov	ax,METASELECTPALETTE
	cCall	CheckMetaFile,<ax>

; achieve same effect as TAltMetaFile? macro
	mov	si,hDC
	LMHtoP	si
        mov     cx,[si].ilObjType
        and     cx,NOT OBJ_FLAGS
	cmp	cx,OBJ_METADC
	jne	SelPal_real_exit

;!!!! what about usage count?

; 
; this is the normal selection (ie not into a metafile).  it's 
; a whole bunch more like you would expect a selection to be.
;

not_metafile_select:
	mov	ax,hPalette

	mov	bx,ax
	LMHtoP	bx			; BX --> palette object

	cmp	ax,LDefaultPalette	; is palette the default palette?
	jz	select_palette		;   yes.  selection is good

	mov	cx,[bx].ilpUseCount	; is palette attached to device?
	mov	dx,[si].hLDevice	
	jcxz	set_pal_ldevice		;   no.  attach to this one.

	cmp	dx,[bx].ilphLDevice	; are we selecting to same device
	je	select_palette		;   yup. party.

	cmp	[bx].ilphLDevice,0	; device using pal is a metafile?
	je	set_pal_ldevice		;   yes. set up with real device

	xor	ax,ax			; error exit
	jmps	SelPal_real_exit

set_pal_ldevice:
	mov	[bx].ilphLDevice,dx	; "attach" palette to device

select_palette:
	inc	[bx].ilpUseCount	; one more DC user

        ifdef   DEBUG

        inc     [bx].ilObjSelCount      ; maintain object select count too
        CatchUnderOverflow

        endif;  DEBUG

	xchg	[si].dchPal,ax		; set new pal, get out old one

;
; we need to update universal palette status based on this move.
;
; if the DC belongs to foreground window, we have a new foreground
;   palette.  set current palette to 0 because nothing is
;   properly realized any more.
;

	cmp	bBackPal,0
	jne	SelPal_exit

	mov	cx,hPalette
	
	cmp	cx,hForePalette		; if already the fore palette
	je	SelPal_exit		; nothing is changed

	mov	hForePalette,cx		; new foreground palette
	mov	hCurPalette,0		; invalidate current palette

; 
; now we need to deselect the old palette.  this would involve patching
; the use count and possibly invalidating the LDevice if there are no
; more realDCs using the palette.
;

SelPal_exit:
	mov	bx,ax

	or	bx,bx
	jnz	okhhh
	int	3
okhhh:
	LMHtoP	bx			; --> old palette object

        ifdef   DEBUG

        dec     [bx].ilObjSelCount      ; maintain object select count 
        CatchUnderOverflow

        endif;  DEBUG

	dec	[bx].ilpUseCount	; used one less time
	jz	not_selected_anymore

	mov	si,[bx].ilphMetaList	
	or	si,si			; are there any metafiles selected?
	jz	SelPal_real_exit	;   no. get out

	LMHtoP	si
	mov	cx,[si].pmlNum
	cmp	cx,[bx].ilpUseCount	; are all DCs metaDCs?
	jnz	SelPal_real_exit	;   no.  still attached to LDevice

not_selected_anymore:
	mov	[bx].ilphLDevice,0	; no longer selected anywhere

SelPal_real_exit:

cEnd

;--------------------------Public-Routine-------------------------------;
; AnimatePalette
;
;!!!! HACK ALERT
;!!!! metafiling is very hacked.  see comments below for details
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

cProc	IAnimatePalette,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hPalette
	ParmW	nStartIndex
	ParmW	nNumEntries
	ParmD	lpNewEntries

	LocalW	savehPal
	LocalW	hLogPal
	LocalW	hPhysPal
	LocalD	lpPhysPal
	LocalW	pLogDevice

	LocalW	sel_LogPal

cBegin
	mov	di,hPalette
        Valid?  di,AP_real_exit,OBJ_PALETTE

	cmp	di,LDefaultPalette	; is this the default palette?
	jne	not_animating_default
	xor	ax,ax			; return error
	jmp	AP_real_exit		;   yes.  don't allow animation

not_animating_default:
	mov	di,bx

	mov	cx,[di].ilphMetaList
	jcxz	done_metafiling_animate	; no metaDCs...  (CX=0 used later)

;
; there is at least one metaDC that has this palette selected.
;
; with the need to metafile, we run into the problem that all of the
; metafile recording stuff expects parameters on the stack to be of
; the form (hDC, parm1, parm2...).  notice that we don't have that
; here.  so we need to fake things to be like that.  replace hPalette
; with the hDC that we want to be sitting there, and we are ready.
;
; this is really awful, but necessary right now.

	mov	ax,hPalette
	mov	savehPal,ax		; remember the original hPal value

	cCall	LocalLock,<cx>

	mov	si,ax
	mov	cx,[si].pmlNum		; number of DCs in the list
	add	si,pmlhDC		; SI --> DC list

metafile_animate_loop:
	mov	ax,[si]			; metaDC being animated
	mov	hPalette,ax		; set up stack to (hDC, parm1...)

	mov	ax,METAANIMATEPALETTE
	push	cx
	cCall	CheckMetaFile,<ax>
	pop	cx

	inc	si			; move on to next DC
	inc	si
	loop	metafile_animate_loop

	cCall	LocalUnlock,<[di].ilphMetaList>

	mov	ax,savehPal		
	mov	hPalette,ax		; restore proper parameter on stack

; do animation for real DCs

done_metafiling_animate:
	mov	ax,[di].ilphPal
	mov	hLogPal,ax

	cCall	GlobalLock,<ax>
	mov	sel_LogPal,dx

	mov	bx,[di].ilphLDevice
	or	bx,bx			; is this actually selected anywhere?
	jnz	really_selected

	mov	hPhysPal,bx		; no physical palette
	jmps	no_physical_pal

really_selected:
	LMHtoP	bx
	mov	pLogDevice,bx		; pointer to logical device
	mov	ax,[bx].hPhysPalette	; get physical palette handle
	mov	hPhysPal,ax

	or	ax,ax
	jz	no_physical_pal
	cCall	GlobalLock,<ax>
	mov	lpPhysPal.sel,dx
	mov	lpPhysPal.off,ldpColors	; lp --> colors of physical pal

no_physical_pal:
	mov	es,sel_LogPal		; selector for log pal
	mov	di,ax			; ES:DI --> log pal

	mov	cx,es:[di].phNumEntries
	sub	cx,nStartIndex
	jl	AP_exit			; nothing animatable

	add	di,phColors		; ES:DI --> color entries
	mov	ax,SIZE PaletteEntry
	mul	nStartIndex
	add	di,ax			; ES:DI --> first color animated

	cmp	cx,nNumEntries		; less than "rest of pal" entries?
	jge	ready_for_animate	;   yes. do as asked

	mov	nNumEntries,cx		;   no.  limit number

ready_for_animate:
	cmp	nNumEntries,0
	jle	AP_exit

	lds	si,lpNewEntries
	assumes	ds,nothing

animation_loop:
public animation_loop
	test	es:[di].peColor.pcFlags,PC_RESERVED ; animating entry?
	jz	cant_animate_entry	; no. don't animate this entry

	mov	ax,SIZE PaletteColor
	mov	cx,es:[di].peCurIndex	; index of phys pal entry
	mul	cx			; AX = offset in phys pal to entry

	mov	bx,ax			; remember offset for phys pal

	add	di,peColor

	lodsw				; new color in logical palette
	stosw
	mov	dx,ax

	lodsw
	stosw

	cmp	hPhysPal,0		; is there a physical palette?
	jz	cant_animate_entry	;   no.  nothing to animate on dev

	add	bx,lpPhysPal.off	; XS:BX --> physical entry animating
	mov	es,lpPhysPal.sel	; ES:BX --> physical color changing

	test	es:[bx].pcFlags,PC_RESERVED
	jz	dont_animate_entry

	mov	byte ptr es:[bx].pcRed,dl
	mov	byte ptr es:[bx].pcGreen,dh
	mov	byte ptr es:[bx].pcBlue,al

	mov	dx,_DATA
	mov	ds,dx
	assumes	ds,data

	mov	dx,bx			; offset to changed palette entry 

	mov	bx,pLogDevice
	mov	ax,1
	farptr	lpStartEntry,es,dx
	cCall	[bx].OEMSetPalette,<cx,ax,lpStartEntry>

	mov	ds,lpNewEntries.sel	; reset DS:SI --> current new entry

dont_animate_entry:
	mov	es,sel_LogPal		; ES:DI --> physical color changing

cant_animate_entry:
	dec	nNumEntries
	jg	animation_loop

AP_exit:
	cCall	GlobalUnlock,<hLogPal>
	mov	cx,hPhysPal
	jcxz	AP_real_exit
	cCall	GlobalUnlock,<cx>

AP_real_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; SetPaletteEntries
;
; Entry: 	
;
; Returns: 	
;		AX = number of entries set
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

cProc	ISetPaletteEntries,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hPalette
	ParmW	nStartIndex
	ParmW	nNumEntries
	ParmD	lpNewEntries

	LocalW	nNumSet

cBegin
	mov	nNumSet,0		; assume nothing will copy

	mov	si,hPalette
        Valid?  si,SPE_final_exit,OBJ_PALETTE

	cmp	si,LDefaultPalette	; is the palette the default palette?
	je	SPE_final_exit		;   yes.  do not allow setting it.

	mov	si,bx

	cCall	GlobalLock,<[si].ilphPal>
	mov	es,dx			; es:di -> lpPalette
	mov	di,ax

;!!!! do we need to do any version checking? 

	mov	cx,es:[di].phNumEntries
	sub	cx,nStartIndex		; number we CAN set
	jle	SPE_exit		; bad start index

	mov	[si].ilpFlags,PR_CHANGED ; now INVALID, needs re-realizing

	cmp	cx,nNumEntries		; app trying to set too much?
	jle	perform_the_setting	;  yes.  limit them

	mov	cx,nNumEntries		;  no. use their count

perform_the_setting:
	mov	nNumSet,cx		; remember how many we did

	add	di,phColors		; ES:DI --> start of palette entries
	mov	ax,SIZE PaletteEntry
	mul	nStartIndex
	add	di,ax			; ES:DI --> first entry to set

	push	ds
	lds	si,lpNewEntries		; DS:SI --> new entries
	assumes	ds,nothing

	xor	ax,ax

set_palette_loop:
	stosw				; zero indices.  palette not valid
	stosw
	stosw

	movsw
	movsw				; copy new entry values
	.errnz	peForeIndex
	.errnz	peCurIndex - peForeIndex - 2
	.errnz	pePrevIndex-peCurIndex-2
	.errnz	peColor - pePrevIndex - 2

	.errnz	pcRed
	.errnz	pcGreen - pcRed - 1
	.errnz	pcBlue - pcGreen - 1
	.errnz	pcFlags - pcBlue - 1

	loop	set_palette_loop

	pop	ds			; restore data segment
	assumes	ds,data

; if this palette was the foreground palette, we need to re-realize the
; foregound palette.  indicate by invalidating the current palette.

	mov	ax,hPalette
	cmp	ax,hForePalette
	je	invalidate_current_pal

; if it was not the foreground, but was the current palette, then we
; simply need to invalidate the current palette.

	cmp	ax,hCurPalette
	jne	SPE_exit

invalidate_current_pal:
	mov	hCurPalette,0		; invalidate current palette


SPE_exit:
	mov	bx,hPalette
	LMHtoP	bx

	cCall	GlobalUnLock,<[bx].ilphPal>	; si --> logical palette
SPE_final_exit:
	mov	ax,nNumSet
cEnd

;--------------------------Public-Routine-------------------------------;
; GetPaletteEntries
;
; Entry: 	
;
; Returns: 	
;		AX = number of entries returned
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

cProc	IGetPaletteEntries,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hPalette
	ParmW	nStartIndex
	ParmW	nNumEntries
	ParmD	lpNewEntries

	LocalW	nNumGotten

cBegin

ifdef   DEBUG
        mov     ax,nNumEntries
        shl     ax,1
        shl     ax,1
        cCall   DebugFillBuffer,<lpNewEntries,ax>
endif;  DEBUG
	mov	nNumGotten,0		; assume nothing will copy

        Valid?  hPalette,GPE_final_exit,OBJ_PALETTE

	cCall	GlobalLock,<[bx].ilphPal>

	push	ds
	mov	ds,dx
	assumes	ds,nothing
	mov	si,ax

;!!!! do we need to do any version checking? 

	mov	cx,[si].phNumEntries
	sub	cx,nStartIndex		; number we CAN get
	jle	GPE_exit		; bad start index

	cmp	cx,nNumEntries		; app trying to set too much?
	jle	perform_the_getting	;  yes.  limit them

	mov	cx,nNumEntries		;  no. use their count

perform_the_getting:
	mov	nNumGotten,cx		; remember how many we did

	add	si,phColors		; DS:SI --> start of palette entries
	mov	ax,SIZE PaletteEntry
	mul	nStartIndex
	add	si,ax			; DS:SI --> first entry to set

	les	di,lpNewEntries		; ES:DI --> where to copy entries

get_palette_loop:
	add	si,peColor		; skip over index info
	movsw
	movsw				; copy new entry values
	.errnz	peForeIndex
	.errnz	peCurIndex - peForeIndex - 2
	.errnz	pePrevIndex-peCurIndex-2
	.errnz	peColor - pePrevIndex - 2

	.errnz	pcRed
	.errnz	pcGreen - pcRed - 1
	.errnz	pcBlue - pcGreen - 1
	.errnz	pcFlags - pcBlue - 1

	loop	get_palette_loop

GPE_exit:
	pop	ds			; restore data segment
	assumes	ds,data

	mov	bx,hPalette
	LMHtoP	bx

	cCall	GlobalUnLock,<[bx].ilphPal>

GPE_final_exit:
	mov	ax,nNumGotten
cEnd

;--------------------------Public-Routine-------------------------------;
; InitDevicePalette
;
; Entry: 	
;		DI = handle to physical device block
;		SI = handle to logical device block
;
; Returns: 	
;
; Error Returns: 
;
; Registers Destroyed:
;
; Registers Preserved:  SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	InitDevicePalette,<FAR,PUBLIC,LOADDS>,<si,di>

;;;	si = hLogDev

	LocalW	pPhysicalDevice
	LocalW	hDevPal
	LocalW	nNumReserved
	LocalW	nNumPalReg

	LocalW	hLogPal

cBegin
	LMHtoP	bx,di
	mov	pPhysicalDevice,bx
	test	[bx].dpRaster,RC_PALETTE	; palette capable?
	jnz	device_has_a_pal
jmpIDP_exit:
	jmp	IDP_exit		; no.  nothing to init

device_has_a_pal:
	mov	ax,[bx].dpPalReserved	; number of system entries
	mov	nNumReserved,ax

	mov	ax,[bx].dpNumPalReg	; number of palette entries
	mov	nNumPalReg,ax

	shl	ax,1
	shl	ax,1
	.errnz	((SIZE PaletteColor)-4)

	mov	cx,nNumReserved		; make room for backup reserved
	shl	cx,1
	shl	cx,1
	add	ax,cx

	add	ax,(SIZE LDevicePalette)-1	; add size of header block
	cwd

	farptr	dwSize,dx,ax
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_SHARE+GMEM_ZEROINIT,dwSize>
	or	ax,ax
	jz	jmpIDP_exit		; let's do without a palette

	mov	hDevPal,ax

; save handle to physical palette in device's LDevice block

	LMHtoP	si
	mov	[si].hPhysPalette,ax

; get the static colors out in two chunks from the device.

	cCall	GlobalLock,<ax>
	mov	di,ax

	add	di,ldpColors		; DX:DI --> colors of physical pal

	mov	cx,nNumReserved
	shr	cx,1
	xor	bx,bx
	farptr	lpStartEntry,dx,di	; DX:DI --> first half of static
	push	dx
	cCall	[si].OEMGetPalette,<bx,cx,lpStartEntry>
	pop	es			; selector for device palette

; in order to compensate for general bogusness of the static colors and
; the way they are fake gamma corrected, we patch up the "VGA palette" so
; that it has the values returned by the driver's GetPaletteEntries.
; this way, a 16-color GetDIBits will return the actual values being 
; used as the statics on the hardware.

	push	ds
	push	si
	push	es
	push	di			; save lots of stuff

	push	es
	push	ds
	pop	es
        assumes es,data
	pop	ds
	assumes	ds,nothing

	mov	si,di			; DS:SI --> device's palette
	lea	di,VGAPalette           ; ES:DI --> start of VGAPalette
	mov	cx,7			; copy over the first 7 colors

copy_weird_loop:
	movsw
	movsb				; 3 bytes of info
	inc	di
	inc	si
	loop	copy_weird_loop

	pop	di			; restore lots of stuff
	pop	es
        assumes es,nothing
	pop	si
	pop	ds
	assumes	ds,data

; resume normal code

	mov	cx,nNumReserved
	shr	cx,1
	mov	bx,nNumPalReg
	sub	bx,cx			; index of first static color
	mov	ax,bx
	shl	ax,1
	shl	ax,1
	.errnz	(SIZE PaletteColor)-4
	add	di,ax			; ES:DI --> second half of static

	farptr	lpSecondHalf,es,di
	push	es
	cCall	[si].OEMGetPalette,<bx,cx,lpSecondHalf>
	pop	es			; selector for device palette

; now fill in rest of the palette and other info

	xor	di,di			; ES:DI --> physical palette

	mov	ax,nNumPalReg

	stosw
	.errnz	ldpNumEntries
	
if (NUM_DEF_RESERVED EQ 2)
	mov	ax,NUM_DEF_RESERVED	; hack for having 2 color system
else
	mov	ax,nNumReserved
endif
	stosw
	.errnz	ldpNumReserved-ldpNumEntries-2

	stosw
	.errnz	ldpNumDevRes-ldpNumReserved-2

	mov	bx,nNumPalReg
	shl	bx,1
	shl	bx,1
	add	bx,ldpColors		; ES:BX --> backup reserved

	shr	ax,1			; num reserved on each end
	mov	cx,ax
first_reserved_loop:
	mov	es:[di].pcFlags,PC_USED OR PC_FOREGROUND

	mov	ax,word ptr es:[di].pcRed
	mov	word ptr es:[bx].pcRed,ax
	mov	ax,word ptr es:[di].pcBlue
	mov	word ptr es:[bx].pcBlue,ax
	add	bx,SIZE PaletteColor

	add	di,SIZE PaletteColor
	loop	first_reserved_loop

	mov	cx,nNumPalReg
	sub	cx,nNumReserved		; CX = number of non-reserved

; for the middle of the palette, the non-reserved entries, we fill
; in a cute little rainbow and send it down to the device.

	push	bx			; remember start of backup res
	push	di			; remember start of non-res
	mov	bx,cx			; remember count of non-res
	mov	dl,63
	mov	dh,63
	mov	ah,63
middle_nonreserved_loop:
	add	ah,32
	jnc	outem
	mov	ah,63
	add	dl,32
	jnc	outem
	mov	dl,63
	add	dh,32
	jnc	outem
	mov	dh,63
outem:
	mov	al,ah
	stosb
	mov	al,dl
	stosb
	mov	al,dh
	stosb
	xor	al,al
	stosb				; flags not set yet (not PC_USED)
	loop	middle_nonreserved_loop
	pop	cx			; ES:CX --> start of non-reserved
	.errnz	pcRed
	.errnz	pcGreen-pcRed-1
	.errnz	pcBlue-pcGreen-1
	.errnz	pcFlags-pcBlue-1

	mov	ax,nNumReserved
	shr	ax,1			; index of first non-res entry
	farptr	lpNonRes,es,cx
	push	es
	cCall	[si].OEMSetPalette,<ax,bx,lpNonRes>
	pop	es

	pop	bx			; ES:BX --> current backup reserve

	mov	cx,nNumReserved
	shr	cx,1			; CX = num reserved at end
last_reserved_loop:
	mov	es:[di].pcFlags,PC_USED OR PC_FOREGROUND

	mov	ax,word ptr es:[di].pcRed
	mov	word ptr es:[bx].pcRed,ax
	mov	ax,word ptr es:[di].pcBlue
	mov	word ptr es:[bx].pcBlue,ax
	add	bx,SIZE PaletteColor

	add	di,SIZE PaletteColor
	loop	last_reserved_loop

; start with a NULL translate table

	xor	ax,ax
	farptr	lpNothing,ax,ax
	cCall	[si].OEMSetPalTrans,<lpNothing>

	cCall	GlobalUnlock,<hDevPal>

	mov	bx,LDefaultPalette
	LMHtoP	bx

	cmp	[bx].ilpFlags,PR_REALIZED	; was it realized already?
	je	IDP_exit

	mov	ax,[bx].ilphPal
	mov	hLogPal,ax
	cCall	GlobalLock,<ax>
	mov	es,dx
	mov	di,ax

	mov	cx,es:[di].phNumEntries
	shr	cx,1
	mov	dx,cx
	xor	ax,ax
	add	di,phColors

match_first_half:
	stosw				; fore index
	stosw				; cur index
	stosw				; prev index
	inc	ax
	add	di,((SIZE PaletteEntry)-peColor)
	loop	match_first_half

.errnz peForeIndex
.errnz peCurIndex-peForeIndex-2
.errnz pePrevIndex-peCurIndex-2

	mov	cx,dx			; num entries in second half

	mov	ax,nNumPalReg
	sub	ax,dx			; index of second half of reserved

match_second_half:
	stosw				; fore index
	stosw				; cur index
	stosw				; prev index
	inc	ax
	add	di,((SIZE PaletteEntry)-peColor)
	loop	match_second_half

cleanup_def_pal:
	cCall	GlobalUnlock,<hLogpal>

IDP_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; UpdateColors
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

cProc	IUpdateColors,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hDC

	LocalW	nSizePal
	LocalW	hLogPal
	LocalV	LocalState,%(SIZE RGNSTATE)

cBegin
        Valid?  hDC,UC_exit,OBJ_DC,OBJ_METAFILE
	VNotifyPtr? bx,hDC

	xor	ax,ax			; assume failure
	mov	si,[bx].pLDevice
	mov	bx,[bx].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; palette capable?
	jnz	UC_palette_capable
	jmp	UC_exit

UC_palette_capable:
	mov	cx,[bx].dpNumPalReg	; number of palette entries
	mov	nSizePal,cx

	sub	sp,cx			; make room for translate table
	sub	sp,cx

	smov	es,ss
	mov	di,sp			; ES:DI --> start of translate table

; make an identity translate table
; AX = 0

translate_identity_loop:
	stosw
	inc	ax			; move to next index
	loop	translate_identity_loop

	mov	bx,hDC
	LMHtoP	bx
	mov	bx,[bx].dchPal
	LMHtoP	bx
	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	cCall	GlobalLock,<ax>
	mov	es,dx
	mov	bx,ax

	mov	cx,es:[bx].phNumEntries

	add	bx,phColors		; ES:BX --> log pal entries

update_color_translate_loop:
	mov	di,es:[bx].pePrevIndex
	shl	di,1
	add	di,sp			; SS:DI --> translate table entry

	mov	ax,es:[bx].peCurIndex
	mov	ss:[di],ax

	add	bx,SIZE PaletteEntry	; move to next log palette entry

	loop	update_color_translate_loop

	cCall	GlobalUnlock,<hLogPal>

;!!!!!!!ugly
	mov	bx,hDC
	LMHtoP	bx
	mov	ax,[bx].hRaoClip
	mov	LocalState.rgsHRgn,ax	;Don't need intersection
	mov	LocalState.rgsFlags,WALKDOWN + WALKRIGHT + STARTWALK

update_colors_loop:
	lea	bx,LocalState
	cCall	RgnWalk,<bx>
	jz	UC_cleanup

	lea	bx,LocalState
	mov	ax,ss:[bx].rgsRetRect.left
	mov	cx,ss:[bx].rgsRetRect.top

	mov	dx,ss:[bx].rgsRetRect.right
	sub	dx,ax
	jle	UC_cleanup

	mov	bx,ss:[bx].rgsRetRect.bottom
	sub	bx,cx
	jle	UC_cleanup

	mov	di,sp
	farptr	lpTrans,ss,di
	cCall	[si].OEMUpdateCol,<ax,cx,dx,bx,lpTrans>
	jmps	update_colors_loop

UC_cleanup:
	add	sp,nSizePal
	add	sp,nSizePal

UC_exit:

cEnd

;--------------------------Public-Routine-------------------------------;
; ResizePalette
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

cProc	IResizePalette,<FAR,PUBLIC,LOADDS>,<di,si>

	ParmW	hPal
	ParmW	nNewNum

	LocalW	hLogPal
	LocalW	newSize
	LocalW	savehPal

cBegin
	mov	di,hPal
        Valid?  di,resize_exit,OBJ_PALETTE

	cmp	di,LDefaultPalette	; is this the default palette?
	jne	legit_resize

	xor	ax,ax			; error return
	jmp	resize_exit		; don't allow resizing

legit_resize:
	mov	di,bx

	mov	cx,[di].ilphMetaList
	jcxz	done_metafiling_resize	; no metaDCs...  (CX=0 used later)

;
; there is at least one metaDC that has this palette selected.
;
; with the need to metafile, we run into the problem that all of the
; metafile recording stuff expects parameters on the stack to be of
; the form (hDC, parm1, parm2...).  notice that we don't have that
; here.  so we need to fake things to be like that.  replace hPal
; with the hDC that we want to be sitting there, and we are ready.
;
; this is really awful, but necessary right now.

	mov	ax,hPal
	mov	savehPal,ax		; remember the original hPal value

	cCall	LocalLock,<cx>

	mov	si,ax
	mov	cx,[si].pmlNum		; number of DCs in the list
	add	si,pmlhDC		; SI --> DC list

metafile_resize_loop:
	mov	ax,[si]			; metaDC being resized
	mov	hPal,ax			; set up stack to (hDC, parm1...)

	mov	ax,METARESIZEPALETTE
	push	cx
	cCall	CheckMetaFile,<ax>
	pop	cx

	inc	si			; move on to next DC
	inc	si
	loop	metafile_resize_loop

	cCall	LocalUnlock,<[di].ilphMetaList>

	mov	ax,savehPal		
	mov	hPal,ax			; restore proper parameter on stack

; do animation for real DCs

done_metafiling_resize:
	mov	bx,hPal
	LMHtoP	bx

	mov	[bx].ilpFlags,PR_CHANGED ; now INVALID, needs re-realizing

	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	cCall	GlobalLock,<ax>
	mov	bx,ax
	mov	es,dx

	mov	cx,nNewNum
	cmp	cx,es:[bx].phNumEntries	; actually changing size?
	je	palette_resized		;   no.  nothing to do.

	mov	ax,(SIZE PaletteEntry)
	mul	cx
	add	ax,(SIZE PaletteHeader)-1	; add (header - place_holder)
	mov	newSize,ax

	cCall	GlobalUnlock,<hLogPal>

; reallocate the palette.  note that if we are growing, all of the 
; new stuff will be initialized to 0s, so we will get all black entries
; with all indices pointing to 0.

	xor	ax,ax
	farptr	dwSize,ax,newSize
	cCall	GlobalRealloc,<hLogPal, dwSize, GMEM_ZEROINIT>
	or	ax,ax
	jz	resize_exit		; failed to size: error exit

	cCall	GlobalLock,<hLogPal>
	mov	es,dx
	mov	bx,ax

	mov	ax,nNewNum
	mov	es:[bx].phNumEntries,ax	; new number of entries

palette_resized:
	cCall	GlobalUnlock,<hLogpal>
	mov	ax,1			; successful return!

resize_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; GetNearestPaletteIndex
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

cProc	IGetNearestPaletteIndex,<FAR,PUBLIC,LOADDS>

	ParmW	hPalette
	ParmD	dwRGB

	LocalW	hLogPal

cBegin
	cmp	byte ptr SEG_dwRGB[1],01h	; PALETTEINDEX color?
	jne	real_rgb			;  no.  normal RGB match

	mov	ax,OFF_dwRGB			; return index right back
	jmps	GNPI_exit

real_rgb:
        Valid?  hPalette,GNPI_exit,OBJ_PALETTE

	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	cCall	GlobalLock,hLogPal

	farptr	lpLogPal,dx,ax
	cCall	RonHatesThis,<dwRGB,lpLogPal>

	push	ax
	cCall	GlobalUnlock,<hLogPal>
	pop	ax

GNPI_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; GetSystemPaletteEntries
;
; get palette entries from the system palette.
;
; Entry: 	
;
; Returns: 	
;		AX = number of entries returned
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

cProc	IGetSystemPaletteEntries,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hDC
	ParmW	nStartIndex
	ParmW	nNumEntries
	ParmD	lpNewEntries

	LocalW	nNumGotten
	LocalW	hSysPal
	LocalW	nWord

cBegin
ifdef   DEBUG
        mov     ax,nNumEntries
        shl     ax,1
        shl     ax,1
        cCall   DebugFillBuffer,<lpNewEntries,ax>
endif;  DEBUG

	mov	nNumGotten,0		; assume nothing will copy

	Valid?  hDC,get_sys_exit,OBJ_DC

	mov	si,[bx].pLDevice
	mov	bx,[bx].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; palette capable?
	jnz	get_sys_palettes		;yes

; the device is not palette capable. See if it supports the GETCOLORTABLE
; escape. -amitc- 

	farptr	lpPhysDevice, <word ptr lpPDevice[si][2]>, <word ptr lpPDevice[si]>
	farptr	lpNull,0,0
	farptr	lpInData, ss, ax
	farptr	lpOutData, dx, di

	mov	nWord, GETCOLORTABLE	
	lea	ax, nWord			;SS:AX -> nEscFunction
	save	<bx>
	cCall	OEMcontrol[si],<lpPhysDevice,QUERYESCSUPPORT,lpIndata,lpNull>
	or	ax,ax				;is the function implemented?
	njz	get_sys_exit			;no. return.

; make sure that the color indices specified are OK.

	mov	cx, [bx].dpNumColors		;get number of colors 
	cmp	cx, nStartIndex			;is the start index OK ?
	njbe	get_sys_exit			;no.
	sub	cx, nStartIndex			;number of entries till end
	cmp	cx, nNumEntries			;will this cover the range ?
	jbe	get_sys_num_entries_in_cx	;clip to end
	mov	cx, nNumEntries			;fits well

get_sys_num_entries_in_cx:

; call the driver to obtain the RGB values for CX entries starting at 
; nStartIndex.

	mov	ax, nStartIndex			;start here
	mov	nWord, ax			;save start value.
	mov	dx, seg_lpNewEntries		;segment of save buffer
	mov	di, off_lpNewEntries		;offset of save buffer start

get_fill_color_table:
	lea	ax, nWord			;ss:ax points to index
	save	<cx,dx>
	cCall	OEMcontrol[si],<lpPhysDevice,GETCOLORTABLE,lpIndata,lpOutData>
	or	ax,ax				;did it succeed ?
	jle	get_sys_exit			;no.
	inc	nNumGotten			;one more entry filled in
	add	di, SIZE RGBQUAD		;move to the next slot
	inc	nWord				;next index
	loop	get_fill_color_table		;fill the table
	jmp	short get_sys_exit
	
get_sys_palettes:
	mov	ax,[si].hPhysPalette
	mov	hSysPal,ax
	cCall	GlobalLock,<ax>

	mov	ds,dx
	assumes	ds,nothing
	mov	si,ax

	mov	cx,[si].ldpNumEntries
	sub	cx,nStartIndex		; number we CAN get
	jle	get_sys_early_exit	; bad start index

	cmp	cx,nNumEntries		; app trying to set too much?
	jle	do_system_get		;  yes.  limit them

	mov	cx,nNumEntries		;  no. use their count

do_system_get:
	mov	nNumGotten,cx		; remember how many we did

	mov	ax,nStartIndex
	shl	ax,1
	shl	ax,1
	.errnz	(SIZE PaletteColor)-4

	add	ax,ldpColors		; offset to colors
	mov	si,ax			; DS:SI --> first entry to set

	les	di,lpNewEntries		; ES:DI --> where to copy entries
	xor	ax,ax			; get 0 into AL

get_system_pal_loop:
	movsw
	movsb				; copy entry color values
	stosb				; zero out the flags
	inc	si			; skip over source flags

	.errnz	pcRed
	.errnz	pcGreen - pcRed - 1
	.errnz	pcBlue - pcGreen - 1
	.errnz	pcFlags - pcBlue - 1

	loop	get_system_pal_loop

get_sys_early_exit:
	cCall	GlobalUnlock,<hSysPal>

get_sys_exit:
	mov	ax,nNumGotten
cEnd

assumes	ds,data	
;--------------------------Public-Routine-------------------------------;
; GetSystemPaletteUse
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

cProc	IGetSystemPaletteUse,<FAR,PUBLIC,LOADDS>,<si>

	ParmW	hDC

cBegin
	Valid?  hDC,no_good_get,OBJ_DC

	mov	si,[bx].pLDevice
	mov	bx,[bx].pPDeviceBlock
	xor	ax,ax
	test	[bx].dpRaster,RC_PALETTE	; palette capable?
	jz	no_good_get

	mov	ax,[si].fPaletteUse

no_good_get:
cEnd

;--------------------------Public-Routine-------------------------------;
; SetSystemPaletteUse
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

cProc	ISetSystemPaletteUse,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hDC
	ParmW	ColorSteal

        localW  hPhysPal
cBegin
	cmp	ColorSteal,SYSPAL_NOSTATIC
	je	legit_steal
	cmp	ColorSteal,SYSPAL_STATIC
	je	legit_steal
	mov	ColorSteal,SYSPAL_STATIC
legit_steal:

        Valid?  hDC,no_can_unsteal,OBJ_DC

	mov	si,[bx].pLDevice
	mov	bx,[bx].pPDeviceBlock
	xor	ax,ax			; assume error return
	test	[bx].dpRaster,RC_PALETTE	; palette capable?
	jnz	do_the_stealing
	jmp	no_can_unsteal

do_the_stealing:
	mov	ax,[si].hPhysPalette	; get physical palette handle
	mov	hPhysPal,ax

	cCall	GlobalLock,<ax>
	mov	es,dx
	mov	bx,ax

	cmp	ColorSteal,SYSPAL_STATIC	; what are we doing?
	je	unsteal_colors			;   unstealing

;
; steal the static colors
;
; unmark all of the static colors, with the exception of black
; and white that stay with us.
;

	mov	cx,es:[bx].ldpNumEntries
	dec	cx
	dec	cx			; don't count black and white

	add	bx,ldpColors+(SIZE PaletteColor) ; skip over black
	xor	dx,dx

empty_palette_loop:
	mov	es:[bx].pcFlags,dl	; unset all flags
	add	bx,(SIZE PaletteColor)
	loop	empty_palette_loop

	mov	bx,ax
	mov	es:[bx].ldpNumReserved,2
	jmps	finished_with_colors

;
; unsteal the static colors.  that means bring them back
;
; reset the static colors from their copy at the tail end of the
; palette.  the copy already has all the proper colors and flags set.
;

unsteal_colors:
	push	ds			; remember data segment
	mov	ds,dx
	assumes	ds,nothing

	push	si			; remember pLDevice

	mov	si,ax
	mov	di,ax

	mov	ax,[bx].ldpNumEntries

	shl	ax,1
	shl	ax,1
	.errnz	((SIZE PaletteColor)-4)
	add	si,ax
	add	si,ldpColors		; DS:SI --> first backup entry
	add	di,ldpColors		; ES:DI --> entry 0

	mov	cx,[bx].ldpNumDevRes
	rep	movsw			; half reserved worth of DWORDs

	mov	ax,[bx].ldpNumEntries
	sub	ax,[bx].ldpNumDevRes
	shl	ax,1
	shl	ax,1
	.errnz	((SIZE PaletteColor)-4)
	add	di,ax			; ES:DI --> second half of reserved

	mov	cx,[bx].ldpNumDevRes
	mov	[bx].ldpNumReserved,cx
	rep	movsw			; half reserved worth of DWORDs

	pop	si			; restore pLDevice
	pop	ds			; restore data segment
	assumes	ds,data

; force the changes down to the device

	xor	ax,ax
	mov	cx,es:[bx].ldpNumEntries
	add	bx,ldpColors
	farptr	lpEntries,es,bx
	cCall	[si].OEMSetPalette,<ax,cx,lpEntries>

finished_with_colors:
	cCall	GlobalUnlock,<hPhysPal>
	mov	ax,ColorSteal
	xchg	[si].fPaletteUse,ax	; set new state & return old one

no_can_unsteal:
cEnd

;--------------------------Public-Routine-------------------------------;
; IsDCCurrentPalette
;
; Determine if the given DC is using the foreground palette.  this is 
; used by USER's RealizePalette to figure out if the PALETTECHANGED 
; message needs to be sent out in cases where the foreground palette is
; being realized out of a DC that does not belong to the active window.
;
; Entry: 	
;
; Returns: 	
;		AX = 0  --> DC does not have current palette selected
;		AX = 1  --> DC does have current palette selected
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

cProc	IsDCCurrentPalette,<FAR,PUBLIC,EXPORTED>

	ParmW	hDC

cBegin
	mov	bx,hDC
	LMHtoP	bx

	xor	ax,ax			; assume it is not the current pal
	mov	cx,[bx].dchPal
	cmp	cx,hForePalette
	jnz	cur_pal_exit

	inc	ax			; it DOES have current palette

cur_pal_exit:
cEnd

sEnd	nres
end
