	title	Font Deletion
	%out	Font Deletion
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: deletefo.asm
;
; Routines for font deletion.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
;-----------------------------------------------------------------------;

	.286
	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include	fontdefs.inc
	include	gdilfont.inc
	include gdiobj.inc
	include gdimem.inc
	include	gdifeng.inc
	include	gdidc.inc
	.list

ifdef DEBUG
        ExternFP DebugLocalFree              ;Free a local handle
        LocalFree   equ <DebugLocalFree>
else
        ExternFP LocalFree
endif
	ExternFP	FreeObject
	ExternFP	GlobalLock		;more KERNEL functions
	ExternFP	GlobalUnlock
	ExternFP	GlobalFree
	externFP	GlobalReAlloc
	ExternFP	GetModuleHandle
	ExternFP	FreeResource
	ExternFP	FreeModule
	externFP	FreeLibrary
	externFP	FdUnloadFontFile	;in rasterizer
	externFP	FdCloseFontContext

	ExternFP	FontResourceIndex	; findpfon.asm
	externNP	DeleteEngineFont	; fonteng3.asm
	ExternNP	CompactEFT		; fonteng3.asm
	externFP	EngineDeleteFont	; fonteng2.asm
	externFP	GDIDeleteAtom		;in HELPER.ASM
	externFP	GDIFindAtom		;in HELPER.ASM
	externFP	GetTTFontIndexFar	;in ADDFONTR.ASM
	externFP	LoadFontLibFar		;in ADDFONTR.ASM
	externFP	LoadFontDirFar		;in ADDFONTR.ASM

sBegin data

	; are fonts above the line?  0 ==> below,   -1 ==> above

	ExternW		SystemFontIndex

	ExternW		Res_Table
	ExternD 	lpPFont_Table
	ExternW		PF_Inst_Tab

	ExternW		Num_Resources
	ExternW		Num_Phys_Fonts
	ExternW		Num_PF_Instances

	ExternW		hEngineHeap
	ExternW 	hEFTHandle
	ExternD 	hFontContext
	ExternW 	wFontIndex
sEnd data

; constants for ScanPFI to specify which 'keyword' of the font we are
; basing our deletion on

DELFO_PID	equ	1	; font's PID
DELFO_OBJECT	equ	2	; font's LogFontObjCount
DELFO_DEVICE	equ	3	; font's PDeviceObjCount
DELFO_HPFONT	equ	4	; font's hPFont

DISCARD 	equ	GMEM_MOVEABLE or GMEM_DISCARDABLE

createSeg _FONTRES,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; RemoveEngineFontResource
;
; remove a font from the engine font table.
; this involves zeroing it out and setting the appropriate marker flags.
;
; Entry:	
;
; Returns: 	none
;
; Error Returns: 
;		none
;
;-----------------------------------------------------------------------;
cProc	RemoveEngineFontResource,<NEAR,PUBLIC>,<si, di>
	ParmW	nIndex
cBegin
	assumes ds, Data
	cCall	GlobalLock, <hEngineHeap>
	mov	es,dx
	mov	di,ax

	and	es:[di].efhFlags,(NOT FE_PACKED_DENSLY)	; no longer packed
	dec	es:[di].efhNumEntries	; one less actual font

	imul	bx, nIndex, size EFontBasicData
	lea	di, [bx][di][size EFontFEHeader]    ; ES:DI --> our font
	push	es:[di].efbFamilyAtom	;pass arguments to DeleteAtom--need to
	push	es:[di].efbFaceAtom	;get rid of atoms and strings that are
	push	es:[di].efbSubFaceAtom	;no longer used or referenced.
	push	es:[di].efbFileNameAtom
	push	es:[di].efbHff.hi	;need to unload this font file as well
	push	es:[di].efbHff.lo
	push	hFontContext.hi 	;arg to FdCloseFontContext
	push	hFontContext.lo

	xor	ax,ax
	mov	cx, (size EFontBasicData) shr 1 ;(don't care if possible odd byte)
	rep	stosw			; zero out the entry!

	mov	hFontContext.lo, ax	;need to flush font context cache as
	mov	hFontContext.hi, ax	;well
	mov	wFontIndex, -1
	cCall	FdCloseFontContext	;first close font context for this file
	cCall	FdUnloadFontFile	;unload this font file
	cCall	GDIDeleteAtom		;free file name atom
	cCall	GDIDeleteAtom		;free subfamily name atom
	cCall	GDIDeleteAtom		;free face name atom
	cCall	GDIDeleteAtom		;free family name atom
	cCall	GlobalUnlock, <hEngineHeap>

;now get down and dirty: we need to browse the EFT data base and for all
;entries that match the index we were passed here GlobalDiscard the PFont
;object.  Then call CompactEFT to do the final cleanup and compaction.
;This process will remove all references to the font being removed once and
;for all.

	push	ds			;save our data segment
	push	hEFTHandle		;for unlock later on
	cCall	GlobalLock, <hEFTHandle>
	mov	ds, dx
	mov	si, ax			;DS:SI-->EFT data base
	assumes ds, nothing
	mov	di, [si].eftCount	;get # of fonts currently in table
	lea	si, [si][eftEntries-(size EFTEntry)]
RERIndexScanLoop:			;DS:SI-->1st entry in EFT
	dec	di			;update loop counter up here
	jl	RERScanDone
RERNextEntry:
	add	si, size EFTEntry	;check if valid handle--note holes
	mov	cx, [si].eftHandle	;are allowed in that table
	jcxz	RERNextEntry		;CX==0?==>have hit a hole--skip it then
	mov	ax, [si].eftIndex	;does this font have the index we are
	cmp	ax, nIndex		;looking for?
	jnz	RERIndexScanLoop	;no.

	push	cx			;pass to GlobalUnlock
	cCall	GlobalLock, <cx>
	mov	es, dx
	mov	bx, ax			;ES:BX-->EFont to get rid of
	cCall	GlobalReAlloc, <es:[bx].erhPFont, 0, 0, DISCARD>
	cCall	GlobalUnlock		;handle already on stack
	jmps	RERIndexScanLoop	;ready for next iteration

RERScanDone:
	cCall	GlobalUnlock		;handle already on stack
	pop	ds			;restore our DS
	assumes ds, Data
	cCall	CompactEFT		;clean out EFT
cEnd

;--------------------------Public-Routine-------------------------------;
; CompactPFT
;
; Compact the PFont table and adjust all references to entries in the 
; instance table, the resource table, and the PFont table.  Compaction
; is performed on the passed in range, which is INCLUSIVE.
;
; !!!!!!!!
; We avoid re-allocating the PFT so that it will not move.
;
; Entry:	
;
; Returns: 	none
;
; Error Returns: 
;		none
;
; Registers Destroyed: 
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   CompactPFT,<NEAR,PUBLIC>,<si,di>

	ParmW	nFirst
	ParmW	nLast

cBegin
	assumes ds, Data
	mov	dx,nLast		; DX = nLast for a while
	mov	di,dx
	sub	di,nFirst
	inc	di			; DI = amount being compacted out

;
; scan the PFI table adjusting for the movement in the PFT
;

	mov	bx,PF_Inst_Tab
	LMHtoP	bx

	mov	cx,Num_PF_Instances

adjust_PFI_loop:
	mov	ax,[bx].PFont_Index
	cmp	ax,dx			; reference something past compact?
	jbe	no_adjust_PFI_entry	; no.  nothing to adjust

	cmp	ax,DEVICE_FONT		; device font?
	jae	no_adjust_PFI_entry	; yes.	nothing to adjust
	.errnz	ENGINE_FONT-DEVICE_FONT-1

	sub	[bx].PFont_Index,di	; adjust index
	
no_adjust_PFI_entry:
	add	bx,SIZE PFInst		; move to next instance
	loop	adjust_PFI_loop

;
; scan the Resource table adjusting for the movement in the PFT
;

	mov	bx,Res_Table
    	LMHtoP	bx

	mov	cx,Num_Resources

adjust_RT_loop:
	mov	ax,[bx].rtFirst
	cmp	ax,dx			; reference something past compact?
	jbe	no_adjust_RT_entry	; no.  nothing to adjust


; we must skip over the entries for Truetype fonts in this table. These
; entries should not be adjusted.

	test	[bx].rtFlags,RT_ENGINE	; engine font?
	jnz	no_adjust_RT_entry	; yes, skip over the entry.

	sub	[bx].rtFirst,di		; adjust font references 
	sub	[bx].rtLast,di
	
no_adjust_RT_entry:
	add	bx,SIZE FontRes		; move to next resource entry
	loop	adjust_RT_loop

;
; scan the PFont table.  here we need to adjust the ResIndex of any
; synthesized fonts
;

	les	bx,lpPFont_Table	; ES:BX --> PFont table
	mov	cx,Num_Phys_Fonts
	mov	dx,nLast		; DX = nLast for a while
	  
adjust_PFT_loop:
	cmp	es:[bx].ResHandle,0	; synthesized font?
	jne	no_adjust_PFT_entry	; no.  nothing to adjust

	cmp	dx,es:[bx].ResIndex	; reference past compaction?
	jg	no_adjust_PFT_entry	; no.  nothing to adjust

	sub	es:[bx].ResIndex,di	; adjust the reference

no_adjust_PFT_entry:
	add	bx,SIZE PFont		; move to next PFont entry
	loop	adjust_PFT_loop

;
; now actually compact the PFont table.  all we do is shift the entries
; beyond the compacted part down to overwrite the compacted zone.
;

	mov	bx,Num_Phys_Fonts
	sub	Num_Phys_Fonts,di	; that many less PFonts

	sub	bx,dx
	dec	bx			; BX = number of PFonts to shift
	mov	ax,SIZE PFont
	mul	bx
	mov	cx,ax			; # bytes to shift

;!!!!!!!!!!
;!! we could get tricky here about speedup.  if we do the PFT compaction
;!! FIRST thing in this routine, and CX=0 at this point, then there
;!! is no reason to scan the other tables and see that nothing needs
;!! to be adjusted.
;!!!!!!!!!!
	jcxz	done_with_compact	; nothing to shift (it's at end)

; for calculating SI and DI below, we are assuming the the GlobalLock
; call returned us a long pointer of the form  SEG:0

	mov	ax,nLast
	inc	ax
	mov	dx,SIZE PFont
	mul	dx
	mov	si,ax			; SI --> just past compacted part

	mov	ax,SIZE PFont
	mul	nFirst
	mov	di,ax			; ES:DI --> start of compact zone

	push	ds			; remember data segment
	smov	ds,es			; DS:SI --> past compact
	assumes	ds,nothing

	shr	cx,1
	rep	movsw

; a bit of sleaze.  we will never have to do this if (SIZE PFont) is
; even, but if it is odd, we will have an extra byte IFF we are shifting
; by an odd number of entries
if ((SIZE PFont) AND 01h)
	rcl	cx,1
	rep	movsb			; copy odd byte when there is one
endif

	pop	ds			; restore data segment
	assumes	ds,data

done_with_compact:

cEnd


;--------------------------Public-Routine-------------------------------;
; DecrementFontResource
;
; Compact the PFont table and adjust all references to entries in the 
; instance table, the resource table, and the PFont table.  Compaction
; is performed on the passed in range, which is INCLUSIVE.
;
; Entry:	
;
; Returns: 	AX != 0
;
; Error Returns: 
;
; Registers Destroyed: 
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   DecrementFontResource,<NEAR,PUBLIC>,<si,di>

	ParmW	nResIndex
	ParmW	bRemove			; 0 --> delfont, 1 --> delresource

cBegin
	cld

	mov	si,Res_Table
	LMHtoP	si			; DS:SI --> start of resource table
	imul	di, nResIndex, SIZE Fontres
	add	di, si			; DI --> resource entry in question

	cmp	bRemove,0		; doing a resource removal?
	jnz	resource_remove

; doing a DeleteFont.  decrement use count.  once there is no more use
; it might be time to remove the resource.

	dec	[di].rtUse_Count	; one less user
	jg	DFR_success_exit	; but not the last one.  no compact

	cmp	[di].rtAdd_Count,0	; is this final resource removal?
	je	compact_font
	jmps	DFR_success_exit

; doing a RemoveFontResource.  if this is not the last one, decrement
; module lock count.  if it is the last count, only remove the resource
; if it is no longer being used.

resource_remove:
	cmp	[di].rtAdd_Count,0	; is this final resource removal?
	je	maybe_compact_font

	cCall	FreeModule, <[di].rtResHandle>
	test	[di].rtFlags, RT_ENGINE
	jz	DFR_success_exit
	mov	[di].rtResHandle, -2
	jmps	DFR_success_exit
	
maybe_compact_font:
	cmp	[di].rtUse_Count,0	; is it still in use?
	jg	DFR_success_exit	;   yes.  don't remove it yet.

; it is time to remove the resource for good.  that means we can take
; all of the resource's fonts and references to them out of all of our
; font management tables.

compact_font:
	test	[di].rtFlags,RT_ENGINE	; engine font?
	jz	compact_raster_font	;   no.  compact PFT

	cCall	RemoveEngineFontResource,<[di].rtFirst>
	jmps	font_resource_gone

compact_raster_font:
	cCall	CompactPFT,<[di].rtFirst,[di].rtLast>

; free the actual module

font_resource_gone:
	cCall	FreeModule, <[di].rtResHandle>

; we also need to remove the resource entry from the resource table
; to do this, we replace the entry with the last entry in table
; note that there is no check for this being the last entry already,
; so we could end up copying the entry onto itself.  but think of the 
; space we saved by not having that check going on...

	dec	Num_Resources
	mov	ax,SIZE FontRes
	mul	Num_Resources

	add	si,ax			; DS:SI --> last entry in table

	smov	es,ds			; ES:DI --> current entry

	mov	cx,SIZE FontRes
	rep	movsb

DFR_success_exit:
	mov	ax,1			; exit successfully
DFR_exit:
cEnd


;--------------------------Public-Routine-------------------------------;
; ScanPFI
;
; Entry:	
;	ParmD	DelKeyword	keyword on which to base deletes
;	ParmW	DelType		which type of keyword:
;			DELFO_PID	; font's PID  (lo word of keyword)
;			DELFO_OBJECT	; font's LogFontObjCount
;			DELFO_DEVICE	; font's PDeviceObjCount
;			DELFO_HPFONT	; font's hPFont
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

cProc   ScanPFI,<NEAR,PUBLIC>,<si,di>

	ParmD	DelKeyword
	ParmW	DelType

	LocalW	nCount
	LocalW	fEngineFont

cBegin

; lock some tables down

	mov	si,PF_Inst_Tab
	LLock	si
	LMHtoP	si
	mov	fEngineFont,0		; assume no engine fonts encountered
	mov	nCount,0

;
; the big loop.
;
; scan through the instance list looking for ones with matching logical
; fonts.  when they are found, they can be removed.
;
; some notes.  we remove an instance by moving the last instance in the
; list over on top of it.  a side-effect of this is that the table is
; re-arranged, and we DO NOT advance to the next instance when we loop
; because the current instance is new and has not yet been looked at.
;

ScanPFI_loop:
	mov	ax,nCount
	cmp	ax,Num_PF_Instances
	jb	inspect_instance	; keep scanning
	jmp	scan_done

;
; we end up here if the instance we looked at was NOT one that was 
; deleted.  this means the table stayed constant, and we can advance
; to the next instance to continue the scan
;

non_deleted_instance:
	add	si,SIZE PFInst		; SI --> next instance
	inc	nCount			; one more instance looked at
	jmps	ScanPFI_loop

;
; look at current instance and see if it needs to be deleted based on
; whichever 'keyword' we are currently using.
;

inspect_instance:
	mov	bx,DelKeyword.lo
	mov	cx,DelKeyword.hi

	cmp	word ptr DelType,DELFO_OBJECT
	jb	pid_compare
	ja	device_compare
	.erre	(DELFO_PID LT DELFO_OBJECT)
	.erre	(DELFO_DEVICE GT DELFO_OBJECT)
	.erre	(DELFO_HPFONT GT DELFO_DEVICE)

; logical font ObjCount check.  font belonging to doomed LogFont?

	cmp	bx,[si].LogFontObjCount.lo
	jne	non_deleted_instance	; no match.  move on to next

	cmp	cx,[si].LogFontObjCount.hi
	jne	non_deleted_instance	; no match.  move on to next
	jmps	found_instance_to_remove

pid_compare:
; PID check.  font belonging to doomed PID?

	cmp	bx,[si].ProcID_Handle
	jne	non_deleted_instance	; no match.  move on to next
	jmps	found_instance_to_remove

device_compare:
	cmp	word ptr DelType,DELFO_DEVICE
	jnz	hpfont_compare
; device ObjCount check.  font belonging to doomed device?

	cmp	bx,[si].PDeviceObjCount.lo
	jne	non_deleted_instance	; no match.  move on to next

	cmp	cx,[si].PDeviceObjCount.hi
	jne	non_deleted_instance	; no match.  move on to next
	jmps	found_instance_to_remove

hpfont_compare:
; hPFont check.  is font the same as discarded handle?

	cmp	bx,[si].PFont_Handle
	jne	non_deleted_instance	; no match.  move on to next

;
; we found an instance that needs deleting.  do it.
;

found_instance_to_remove:
	cmp	[si].PFont_Index,DEVICE_FONT
	jne	not_device_font

; for device fonts, we only need to get rid of the PFont.  there are
; NO resources or synthesized fonts to deal with
;
; if we are deleting by device, just free memory.  otherwise, we want
; to tell the device about this deletion, so do so.
; Note: if we are deleting by device, the PDevice doesn't exist any longer
; and DeleteDeviceFont cannot be called.

	cmp	DelType,DELFO_DEVICE
	je	no_unrealization
	cCall	DeleteDeviceFont,<si>
	jmp	remove_instance 	; actually remove instance from list

no_unrealization:
	mov	ax, [si].PFont_Handle
	push	ax			;arg for GlobalFree
	push	ax			;arg for GlobalUnlock
	cCall	GlobalLock, <ax>	;DX:AX-->lpEFont or device font
	cCall	EngineDeleteFont, <dx, ax>
	cCall	GlobalUnlock
	cCall	GlobalFree
	jmps	remove_instance		; actually remove instance from list

;
; decrement the use count of the PFont being instanced.
; if use count goes to 0, we can free the associated physical font.
; also, if the font was synthesized, we can remove it from the PFont
; table altogether
;

not_device_font:
	cmp	[si].PFont_Index,ENGINE_FONT
	jne	not_engine_font
	cmp	DelType,DELFO_HPFONT	; doing an engine font discard?
	jz	remove_instance		;   yes.  just remove instance

;this stuff here is just a hack and is subject to change really soon!!!

	cCall	DeleteEngineFont, <[si].PFont_Handle>
	inc	fEngineFont		; there was at least one engine font
	jmps	remove_instance 	; actually remove instance from list

not_engine_font:
	mov	ax,SIZE PFont
	mul	[si].PFont_Index
	mov	di,ax			; DI --> offset of PFont entry

	mov	es,lpPFont_Table.sel	; ES:DI --> offset of PFont entry

	dec	es:[di].Use_Count	; one less user
	jnz	decrement_resource_use

; make sure not to delete the system font

	mov	ax,[si].PFont_Index
	cmp	ax,SystemFontIndex	; is this the system font?
	je	decrement_resource_use	; yes.  don't delete

not_free_yet:
	cCall	FreeResource,<es:[di].PF_Handle>
	mov	es,lpPFont_Table.sel	; ES could have changed
	or	ax,ax
	jnz	not_free_yet

	mov	es:[di].PF_Handle,ax	; NULL out the font handle

; if font is synthesized, compact the PFT

	cmp	es:[di].ResHandle,ax	; is font synthesized?
	jne	decrement_resource_use	; no.  can't compact PFT

	push	es
	cCall	CompactPFT,<[si].PFont_Index, [si].PFont_Index>
	pop	es

; the PFont's resource's use count needs to be decremented as well
; this happens to all non-device fonts.
;
; if the font is synthesized, we are dealing with the resource of the
; base font.

decrement_resource_use:

	cmp	es:[di].ResHandle,0	; is font synthesized?
	jne	dec_res_count		; yes.  decrement use

	mov	ax,SIZE PFont
	mul	es:[di].ResIndex
	mov	di,ax			; ES:DI --> base PFont entry

dec_res_count:

;!!!!!!how about using the ResIndex?  it SHOULD theoretically have the
;!!!!!!right value sitting in it.  
	cCall	FontResourceIndex,<es:[di].ResHandle>
	cCall	DecrementFontResource,<ax, 0> ; NOT removing a resource
	
; now that we've adjusted everyone else involved, it's time to actually
; delete the instance entry from the instance list.  to do this, we 
; move the last one in the list to replace the one we are getting rid of.
; the number of instaces in the table also decreases.
;
; also, we can free the font transform that was attached to the instance.

remove_instance:
	cCall	LocalFree,<[si].FTrans_Handle>

	dec	Num_PF_Instances	; one less instance in list

	mov	di,PF_Inst_Tab
	LMHtoP	di
	mov	ax,SIZE PFInst
	mul	Num_PF_Instances
	add	di,ax			; DI --> last instance in list

	smov	es,ds
	xchg	si,di			; DS:SI-->last inst, ES:DI-->cur inst

	mov	cx,SIZE PFInst
	rep	movsb

	xchg	si,di			; DS:SI --> end of cur inst
	sub	si,SIZE PFInst	; SI --> cur inst 

; now SI --> location of instance we just eliminated.  this is now 
; what was formerly the last instance in the list.  it is time to look
; at it now.

	jmp	ScanPFI_loop


scan_done:
	mov	si,PF_Inst_Tab
	LUnlock	si

	dec	fEngineFont		; any engine fonts dealt with?
	js	no_engine_cleanup	;   no.  nothing to do
	cCall	CompactEFT		;   yes.  garbage collect EFT

; always return success
no_engine_cleanup:
	mov	ax,1
cEnd


;--------------------------Public-Routine-------------------------------;
; DiscardEngineFont
;
; an engine font was discarded.  it needs to be removed from the instance
; list so that no one tries to use the non-existent handle.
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
;	ScanPFI
;
; History:
;-----------------------------------------------------------------------;
cProc   DiscardEngineFont,<NEAR,PUBLIC>,<ds>

	ParmW	hPEngFont
	ParmW	selData

cBegin
	mov	ds,selData
	assumes	ds,data

	xor	ax,ax
	mov	cx,DELFO_HPFONT		; based on font handle
	cCall	ScanPFI,<ax,hPEngFont,cx>
cEnd


;--------------------------Public-Routine-------------------------------;
; DeleteFont
;
; delete a logical font.  This translates into a ScanPFI based on the
; font's ObjCount.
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
;	ScanPFI
;
; History:
;-----------------------------------------------------------------------;

cProc   DeleteFont,<FAR,PUBLIC>

	ParmW	hLogFont

cBegin
	mov	bx,hLogFont
	LMHtoP	bx
	
	mov	cx,DELFO_OBJECT		; delete based on font's ObjCount

	Arg	<[bx].ilFontHead.ilObjCount.hi,[bx].ilFontHead.ilObjCount.lo>
	Arg	<cx>			; 'object' keyword
	cCall	ScanPFI
;!!!!!! is there really a return?  don't we always pass?

	push	ax			; remember return value

; free the actual logical font block

	cCall	FreeObject,<hLogFont>

	pop	ax			; return result of PFI scan
cEnd


;--------------------------Public-Routine-------------------------------;
; DeleteFontByDevice
;
; A device was deleted.  remove all attached fonts, based on device's
; ObjCount.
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
;	ScanPFI
;
; History:
;-----------------------------------------------------------------------;

cProc   DeleteFontByDevice,<FAR,PUBLIC>

	ParmD	DeviceObjCount

cBegin
	mov	cx,DELFO_DEVICE		; delete based on device's ObjCount
	cCall	ScanPFI,<DeviceObjCount,cx>
cEnd


;--------------------------Public-Routine-------------------------------;
; RemoveFontResource
;
; remove all of the fonts belonging to a resource from the PFT
;
; Entry:	
;
; Returns: AX = 1
;
; Error Returns: AX = 0 
;
; Registers Destroyed: 
;
; Registers Preserved:
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	IRemoveFontResource,<FAR,PUBLIC,LOADDS>, <di, si>
	ParmD	lpResourceName

	localW	<hResource, hResLoad>
cBegin
	mov	di,Res_Table
	LMHtoP	di			;DS:DI-->resource table
	cCall	GetModuleHandle,<lpResourceName>
	or	ax,ax			; is the resource for real?
	jz	RFRCheckIfTT		; no.  Could be a TT font

	cCall	FontResourceIndex, <ax>

; check for failure. The above call may fail if we call this with some 
; random module handle that does not have fonts in it that we have 
; seen earlier.
;
; -amitc- 11/05/91.

	cmp	ax,-1			;did it fail ?
	jz	RFRCheckIfTT		;yes.

	mov	cx,ax			; remember the resource index
	imul	ax,SIZE FontRes 	;AX: offset into resource table
	add	di,ax			; BX --> resource being removed

	cmp	[di].rtAdd_Count,0
;!!!!! weird condition check
	jle	RFR_error_exit		; should always be > 0 before here
RFRRemoveIt:
	dec	[di].rtAdd_Count	; one less...
	cCall	DecrementFontResource,<cx, 1> ; really removing a resource
RFR_exit_0:
	jmps	RFR_exit

RFRExitCleanup:
	cCall	FreeResource, <hResLoad>
	cCall	FreeLibrary, <hResource>
	jmps	RFR_error_exit

RFRCheckIfTT:
	mov	cx, lpResourceName.sel
	jcxz	RFR_error_exit
	sub	sp, 4			;for return address storage
	push	cx
	push	lpResourceName.off
	cCall	LoadFontLibFar
	jc	RFR_error_exit
	cCall	LoadFontDirFar
	mov	hResLoad, ax
	mov	hResource, si		;save handle to resource
	cCall	GlobalLock, <ax>
	or	dx, dx
	jz	RFRExitCleanup

	push	dx
	cCall	GlobalUnlock, <hResLoad>
	pop	es
	mov	si, 2
	cCall	GetTTFontIndexFar
	or	ax, ax
	jz	RFRExitCleanup
	mov	di, bx
	push	dx
	cCall	FreeResource, <hResLoad>
	pop	cx
	mov	ax, hResource		;let DecrementFontResource do the
	mov	[di].rtResHandle, ax	;work
	jmps	RFRRemoveIt

RFR_error_exit:
	xor	ax,ax
RFR_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; CleanupStockInst
;
; given a transform,find the matching instance (1-to-1 correspondence)
; if instance is NOT 1-to-1 mapping (wnd and view extents != 1)
; {
; 	remove instance
; 	free the transform
; }
;
; this is called from GetPFont to free up non-default mapping instances
; of stock fonts.  this cleaning up is needed because in this situation,
; the app can't ever get GDI to clean up instances of stock objects.
;
; Entry:	
;
; Returns:
;		none
;
; Error Returns:
;		none
;
; Registers Destroyed: 
;
; Registers Preserved: si,di,es
;
; Calls: 
;
; History:
;  Thursday 19-October-1989 6:19   -by-   Ron Gery [rong]
; wrote it
;-----------------------------------------------------------------------;
cProc   CleanupStockInst,<FAR,PUBLIC>,<es,si,di>

	ParmW	hTrans

cBegin
	mov	bx,PF_Inst_Tab
	LMHtoP	bx

	mov	ax,hTrans
	mov	cx,Num_PF_Instances

match_trans_loop:
	cmp	ax,[bx].FTrans_Handle
	je	matched_inst_found
	
	add	bx,SIZE PFInst		; move to next instance
	loop	match_trans_loop

	int	3
	jmps	CSI_exit		; no match found... shouldn't happen

;
; we found the matching instance.  if this instance was NOT created
; for a 1-to-1 mapping, then we can remove it from the list (by
; moving the last instance on top of this one and decrementing the
; instance count).  also, the corresponding transform can be freed.
;

matched_inst_found:
	cmp	[bx].WndExtX,1
	jne	eliminate_instance
	cmp	[bx].WndExtY,1
	jne	eliminate_instance
	cmp	[bx].VprtExtX,1
	jne	eliminate_instance
	cmp	[bx].VprtExtY,1
	je	CSI_exit		; no weird mapping. keep it around.

eliminate_instance:
	dec	Num_PF_Instances	; one less instance in list

	mov	ax,SIZE PFInst
	mul	Num_PF_Instances

	mov	si,PF_Inst_Tab
	LMHtoP	si
	add	si,ax			; DS:SI --> last instance in list
	mov	di,bx			; DS:DI-->cur inst

; if this is a device font, we need to free the physical font block

	cmp	[di].PFont_Index,DEVICE_FONT
	jne	shrink_instance_table

	cCall	DeleteDeviceFont,<di>

shrink_instance_table:
	smov	es,ds

	mov	cx,SIZE PFInst
	rep	movsb

	cCall	LocalFree,<hTrans>	; free up the transform

CSI_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; DeleteDeviceFont
;
; tell the device driver that we are deleting one of its realized fonts.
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
cProc   DeleteDeviceFont,<NEAR,PUBLIC>,<si>

	ParmW	pInstance

cBegin
	mov	si,pInstance

	cCall	GlobalLock,<[si].PhysDev_Handle>
	push	dx			; lpPDevice
	push	ax

	mov	ax,(-(OBJ_FONT-MIN_OBJ+1))  ; OEM object id (neg -> delete)
	push	ax			; object is a font

	cCall	GlobalLock,<[si].PFont_Handle>
	push	dx			; physical font block
	push	ax

; because brush and pen unrealization passed the physical object in
; the 'lpLogObject' parameters, we do that here, too.  but it really
; belongs in the 'lpPhysObject' parameters, so put it in both.
	push	dx
	push	ax

	xor	ax,ax
	push	ax
	push	ax

	mov	bx,[si].LogDev_Handle
	LMHtoP	bx			; DS:BX --> LDevice block
	cCall	OEMRealizeO[bx]

	cCall	GlobalUnlock,<[si].PhysDev_Handle>
	cCall	GlobalUnlock,<[si].PFont_Handle>

	cCall	GlobalFree,<[si].PFont_Handle>
cEnd

public end_of_fontres
end_of_fontres:

sEnd	nres
end
