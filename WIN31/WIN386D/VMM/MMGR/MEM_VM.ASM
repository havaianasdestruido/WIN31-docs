	TITLE	Win386 MMGR VM creation and destruction
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_VM.ASM - MMGR VM creation and destruction
;
;   Version:  0.00
;
;   Date:     7/26/88
;
;   Author:   ARR
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   07/20/88  0.00
;
.lfcond 				; list false conditionals
.386p

	include VMMSYS.inc
	include opttest.inc
	include debug.inc
	include pagemmgr.inc

VMM_DATA_SEG

Extrn VMCBSize:dword		; Number of pages for a VM Control block
Extrn First_VM_Page:dword	; page # for VM's first "free" linear page
Extrn Last_VM_Page:dword	; page # for VM's last "free" linear page
Extrn Global_DevVMBitArr:byte	; Bit array that lines up with DevVMPages
Extrn MMGR_PD_VM_Addr_Start:dword ; PD lin addr for VM map regions
Extrn MMGR_PD_VM_Linr_Start:dword ; Linear address mapped at MMGR_PD_VM_Addr_Start
Extrn MMGR_PD_VM_Addr_Limit:dword ; Number of PD entries starting here.

Extrn PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn SzPhysToFTE:dword 	; Size of PhysToFTEMapPtr array
Extrn PageFTE_Base:dword	; Linear address of PageFTE array
Extrn EndFTEs:dword		; Linear address of end of PageFTE array
Extrn PageMgrMapBase:dword	; Linear address of Map region
Extrn PageMgrMapPTEOff:dword	; Linear address of start of PTE for map region
Extrn PageMgrMapPTESz:dword	; Size of map region in 4k pages
Extrn Inst_Page_Owner:dword	; Instance owner list
Extrn PagerType:byte		; Flag about pager type
Extrn Unlock_Count:dword	; Number of pages that are unlocked
Extrn VMM_PD_Base:dword 	; Linear addr of Page directory
Extrn SzPageFTE:dword		; Variable that contains SIZE PageFTE
Extrn MMGR_MinPgPage:dword	; Min pageable v86 page
Extrn MMGR_BusyFTE:dword	; Busy FTE addr
Extrn VMM_DDB:byte

IFDEF DEBUG
Extrn VMM_PD_Map:dword
Extrn DebugNulFault:byte
ENDIF

VMM_DATA_ENDS

VMM_IDATA_SEG

VMM_IDATA_ENDS

VMM_CODE_SEG
	Extrn	_Instance_Create_VM:near
	Extrn	_Instance_Destroy_VM:near
	Extrn	Instance_VMSuspend:near
	Extrn	Alloc_Demand_Page:near
	Extrn	CheckNeverDirtyPOF:near
	Extrn	LRULinkFTEMru:near
	Extrn	LRUUnlinkFTE:near
	Extrn	MMGR_Reset_Wrap:near

IFDEF DEBUG
	Extrn	Debug_UpdateFTEDisp:near
	Extrn	Debug_UpdateFTEDisp9:near
	Extrn	Validate_PgDir:near
	Extrn	SchedPageOut:near
ENDIF

;
; _MMGR_Create_VM
;
;  Create the VM control block and PT for a new VM
;
; ENTRY:
;	None
; EXIT:
;	Carry Clear
;	    EBX is VM handle of new VM (pointer to CB)
;	Carry Set
;	    Error (insufficient memory)
;	    EBX == 0
; USES:
;	All but ESI,EDI,EBP
;
BeginProc _MMGR_Create_VM,PUBLIC

	enter	0,0

	push	esi
	push	edi
    ;
    ; Allocate the Control block
    ;
	mov	ecx,[VMCBSize]		; Size of CB
	inc	ecx			; Plus a page for PT
	xor	eax,eax
	VMMCall _PageAllocate,<ecx,PG_SYS,eax,eax,eax,eax,eax,<(PageZeroInit+PageFixed)>>
	or	eax,eax
	jz	MCVFail
    ;
    ; Set CB variables for MMGR at Linaddr+4096
    ;
	mov	esi,edx
	add	esi,4096		; Skip over PT to CB
	mov	[esi.CB_CB_Hand],eax
	mov	[esi.CB_PgTable_ptr],edx ; Lin addr of PT
	mov	[esi.CB_MMGR_HandHd],0FFFFFFFFh ; No VM handles
    ;
    ; Since the alloc is PageZeroInit this step has already been performed.
    ;
;;;;	    mov     [esi.CB_MMGR_Flags],0
    ;
    ; Make sure there is a free PD entry for high linear mapping
    ;
	mov	edi,[MMGR_PD_VM_Addr_Start]
	mov	ecx,[MMGR_PD_VM_Addr_Limit]
MCVChkPDLP:
	cmp	dword ptr [edi],0
	je	short MCVGotPD1
	add	edi,4
	loop	MCVChkPDLP
	debug_out "_MMGR_Create_VM could not find free PD entry for high linear"
	jmp	MCVFailFreeCB		; Failed... Free CB and die

MCVGotPD1:
    ;
    ; Allocate the New VM's Instance buffer
    ;
	mov	ebx,esi
	call	_Instance_Create_VM
	jc	MCVFailFreeCB
    ;
    ; Set page table PHYS address
    ;
	mov	edx,[esi.CB_PgTable_ptr]
	mov	ecx,edx

	LmaptoPageFTE ecx
IFDEF DEBUG
	Assert_PFT_Entry ecx
	jc	short MCV10
	testmem [ecx.FTEPhysEntry],P_PRES
	jnz	short MCV20
MCV10:
	debug_out "Handle screw up #ecx _MMGR_Create_VM"
MCV20:
ENDIF
	mov	ecx,[ecx.FTEPhysEntry]	; Phys addr of PT
	and	ecx,0FFFFF000h		; Mask to address
	mov	[esi.CB_PT_Phys_ptr],ecx
    ;
    ; Init CB_DevVMBitArr from Global_DevVMBitArr
    ;
	push	esi
	lea	edi,[esi.CB_DevVMBitArr]
	mov	esi,offset32 Global_DevVMBitArr
	mov	ecx,(SIZE CB_DevVMBitArr)/4
	cld
	rep	movsd
    ;
    ; Init the PT by copying and adjusting SYS_VM_Handle PT
    ;
    ;  NOTE: We MAY find some valid FTE back links in the 0 - First_VM_Page
    ;	region. We need to LOCK these pages (if PagerType != 3) consistent
    ;	with the fact that they are MapIntoV86ed in the new VM.
    ;
	mov	edi,edx
	mov	esi,[SYS_VM_Handle]
	mov	esi,[esi.CB_PgTable_ptr]
	mov	ecx,[First_VM_Page]	; Up to First_VM_Page
	cld
IFDEF DEBUG
	push	edx
	xor	edx,edx
ENDIF
MCVFVMPLp:
    ; PRESERVE EDX
	lodsd
	stosd
	push	eax
	testreg eax,P_PRES
IFDEF DEBUG
	jnz	short MCVPres
	and	eax,PG_TYPE
	cmp	eax,PgT_INSTANCE
	je	short MCVD40
	cmp	eax,PgT_RELOCK
	je	short MCVD30

	mov	eax, DWORD PTR [esi-4]
	push	esi
	shr	eax,12
	mov	esi,[NulPageHandle]
	mov	esi,[esi.HandFTEPtr]
	mov	esi,[esi.FTEPhysEntry]
	shr	esi,12
	cmp	esi,eax
	pop	esi
	je	short MCVD40

	debug_out "Not pres page in SYS VM < FV86Pg type #EAX _MMGR_Create_VM"
	jmp	short MCVD40

MCVD30:
	cmp	[PagerType],3
	je	short MCVD40
	debug_out "Not pres PgT_RELOCK in SYS VM < FV86Pg PagerType != 3 _MMGR_Create_VM"
MCVD40:
	pop	eax
	push	eax
	testreg eax,P_PRES
ENDIF
	jz	DEBFAR MCVContNoLnk
MCVPres:
	PhysAddrToFTEPtr eax

	jc	DEBFAR MCVContNoLnk
IFDEF DEBUG
	testmem [eax.FTEFlags],PageFree
	jz	short MCV105
	debug_out "Free FTE with valid back link in VM mem _MMGR_Create_VM"
MCV105:
	testmem [eax.FTEPhysEntry],P_PRES
	jnz	short MCV110
	debug_out "Not present FTE with valid back link in VM mem _MMGR_Create_VM"
MCV110:
ENDIF
	testmem [eax.FTEFlags],(PageFixedPg+PageFree)
	jnz	short MCVContNoLnk
    ;
    ; NOTE We don't need to worry about VMStat_PageableV86 or
    ;	VMStat_V86IntsLocked here because we know niether is set (VM isn't
    ;	created yet).
    ;
	cmp	[PagerType],3		; Smart pager?
	je	short MCVCont		; Yes, No Lock
IFDEF DEBUG
	cmp	[eax.FTELockCnt],0
	jnz	short MCV120
	debug_out "0 lock cnt FTE with valid back link in VM mem _MMGR_Create_VM"
MCV120:
ENDIF
	inc	[eax.FTELockCnt]
	xchg	eax,edi
	push	eax
	push	edx
	call	LRUUnlinkFTE		; Take off LRU list
	pop	edx
	pop	eax
	xchg	eax,edi
IFDEF DEBUG
	push	esi
	mov	esi,eax
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
MCVCont:
    ;
    ; Here we know page has an FTE (in EAX) and is therefore not an instance
    ;	page, and we know the FTE is not PageFixedPg. We need to add this
    ;	new VM to the FTEs FTEV86MapList.
    ;
    ; IMPORTANT NOTE: The new VM handle is NOT VALID yet so we cannot use
    ;	the alias ptr macros to do the conversion. The VM handle is also
    ;	not handy at the moment. What we do have is the PTR into the
    ;	V86 page table of the new VM for the page (edi - 4).
    ;
	push	edi
;;;;	    sub     edi,4
;;;;	    add     edi,V86MAPALIASBASE * 4
;;;; Combine above instructions
	add	edi,(V86MAPALIASBASE * 4) - 4
IFDEF DEBUG
	cmp	dword ptr [edi],0
	je	short MCV125
	debug_out "V86 alias entry at #EDI is not 0 1 _MMGR_Create_VM"
MCV125:
ENDIF
	push	[eax.FTEV86MapList]
	mov	[eax.FTEV86MapList],edi
	pop	dword ptr [edi]
	pop	edi
	setflag [eax.FTEFlags],PageV86Maped
MCVContNoLnk:
	pop	eax
	and	eax,PG_TYPE
	cmp	eax,PgT_INSTANCE	; Instance page?
	jnz	short MCVNotInst	; No
	clrflag [edi-4], P_PRES 	; Make instance pages not present
					;  in new VM's PT
IFDEF DEBUG
	cmp	Inst_Page_Owner[edx*4],0
	jne	short NextLPg
	debug_out "_MMGR_Create_VM Marked non instance PAGE #edx"
	jmp	short NextLPg
ENDIF
MCVNotInst:
IFDEF DEBUG
	cmp	Inst_Page_Owner[edx*4],0
	je	short NextLPg
	debug_out "_MMGR_Create_VM Didn't mark instance PAGE #edx"
NextLPg:
	inc	edx
ENDIF
	dec	ecx
	jnz	MCVFVMPLp		; Too far for loop
IFDEF DEBUG
	pop	edx
ENDIF
    ;
    ; Init the new VM PT from First_VM_Page up to Last_VM_Page with the NUL
    ;	page since the NUL page is PageFixedPg, no FTEV86MapList updates
    ;	needed.
    ;
    ; PRESERVE EDX
	mov	eax,[Last_VM_Page]
	inc	eax
	sub	eax,[First_VM_Page]	; Number of pages to do
	mov	ecx,eax
	shl	eax,2			; 4 bytes per page in PT
	add	esi,eax 		; Skip over in SYS VM
	mov	eax,[NulPageHandle]	; Get NUL page address
	mov	eax,[eax.HandFTEPtr]
	mov	eax,[eax.FTEPhysEntry]
IFDEF DEBUG
	cmp	[DebugNulFault],0	; Enabled?
	je	short MCV100		; No, leave present
	and	eax,NOT P_PRES		; Make it not present
MCV100:
ENDIF
	cld
	rep	stosd
    ;
    ; Init the PT from Last_VM_Page + 1 up to 100h by copying and adjusting
    ; SYS_VM_Handle PT
    ;
    ;  NOTE: We MAY find some valid FTE back links in this region.
    ;	We need to LOCK these pages (if PagerType != 3 or Page is
    ;	VMStat_PageableV86) consistent with the fact that they are
    ;	MapIntoV86ed in the new VM.
    ;
    ; PRESERVE EDX
IFDEF DEBUG
	push	edx
	mov	edx,[Last_VM_Page]
	inc	edx
ENDIF
	mov	ecx,WRAP_MAX_V86_PAGE
	sub	ecx,[Last_VM_Page]
	sub	ecx,1			; This many pages
	jbe	MCVFVMDone
MCVFVMPLp2:
	lodsd
	stosd
	push	eax
	testreg eax,P_PRES
IFDEF DEBUG
	jnz	MCVPres2
	cmp	[PagerType],3
	je	short MCVD402
	mov	ebx,[SYS_VM_Handle]
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jnz	short MCVD402
	debug_out "Not pres PgT_RELOCK in SYS VM > LastV86Page PagerType != 3 _MMGR_Create_VM"
MCVD402:
	testreg eax,P_PRES
ENDIF
	jnz	MCVPres2
    ;
    ; If page is PgT_RELOCK and is VMStat_PageableV86 in SYS VM need to lock it
    ;
	mov	ebx, eax
	and	ebx,PG_TYPE
	cmp	ebx,PgT_RELOCK
	jne	MCVContNoLnk2
	cmp	[PagerType],3
	je	MCVContConvRelock2
	mov	ebx,[SYS_VM_Handle]
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jz	MCVContConvRelock2
	push	edx
	push	ecx
	push	esi
	sub	ecx,WRAP_MAX_V86_PAGE
	add	ecx,[Last_VM_Page]
	add	ecx,1
	neg	ecx
	add	ecx,[Last_VM_Page]	; Page number of page
	inc	ecx
	mov	edx,ecx
	and	edx,0000001Fh		; Bit index in DWORD
	shr	ecx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][ecx*4],edx
IFDEF DEBUG
	jc	short MCVD405
	debug_out "Not pres PgT_RELOCK in SYS VM > Last_VM_Page not VMStat_PageableV86 _MMGR_Create_VM"
MCVD405:
ENDIF
	jnc	MCVContConvRelock2a
	mov	esi,eax
	and	esi,PG_TYPE
	cmp	esi,PgT_RELOCK
	jnz	MCVContNoLnk2a		; Just ignore probably not present NUL
	mov	esi,eax
	shr	esi,12
	add	esi,[PageFTE_Base]
IFDEF DEBUG
	Assert_PFT_Entry esi
	jc	short MCV200
	testmem [esi.FTEFlags],(PageFree+PageFixedPg)
	jz	short MCV211
MCV200:
	debug_out "Something wrong 1 FTE #esi in PG_RELOCK page _MMGR_Create_VM"
MCV211:
ENDIF
	testmem [esi.FTEPhysEntry],P_PRES
	jnz	short MCVVMSetPTE
	push	ecx
	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	pop	ecx
	mov	eax,PageLocked		; Page will be locked
	call	Alloc_Demand_Page
	jnc	short MCVNCrtNow

	VMMCall End_Critical_Section

MCVNCrtNow:
	jc	short MCVLkFail
	or	[esi.FTEPhysEntry],P_AVAIL
	mov	edx,[esi.FTEPhysEntry]
	mov	dword ptr [edi - 4],edx
	mov	[esi.FTELockCnt],1
	mov	[MMGR_BusyFTE],0
IFDEF DEBUG
	call	Debug_UpdateFTEDisp9
ENDIF
	VMMCall End_Critical_Section

	jmp	short MCVCont2a

MCVVMSetPTE:
	mov	edx,[esi.FTEPhysEntry]
	or	edx,P_AVAIL
	mov	dword ptr [edi - 4],edx
	testmem [esi.FTEFlags],(PageFixedPg+PageFree)
	jnz	short MCVContNoLnk2a
	cmp	[esi.FTELockCnt],0
	jnz	short MCVVMJustInc
	mov	edx,[Unlock_Count]
	sub	edx,MMGR_UNLOCK_RESERVE + 1
	jc	short MCVLkFail
	dec	[Unlock_Count]
	xchg	esi,edi
	call	LRUUnlinkFTE		; Take off LRU list
	xchg	esi,edi
MCVVMJustInc:
	inc	[esi.FTELockCnt]
IFDEF DEBUG
	call	Debug_UpdateFTEDisp
ENDIF
MCVCont2a:
	mov	eax,esi 		; FTE to EAX
	pop	esi
	pop	ecx
	pop	edx
	jmp	DEBFAR MCVCont2

MCVContNoLnk2a:
	pop	esi
	pop	ecx
	pop	edx
	jmp	DEBFAR MCVContNoLnk2

MCVContConvRelock2a:
	pop	esi
	pop	ecx
	pop	edx
	pop	eax
	push	eax
	jmp	DEBFAR MCVContConvRelock2


MCVLkFail:
	pop	esi
	pop	ecx
	pop	edx
	pop	eax
IFDEF DEBUG
	pop	edx
ENDIF
	pop	esi			; The new CB
	debug_out "Lock failed in _MMGR_Create_VM, lock counts and V86 map links may be screwed up"
	jmp	MCVFailFreeCB		; Failed... Free CB and die

MCVPres2:

	PhysAddrToFTEPtr eax

	jc	DEBFAR MCVContNoLnk2
IFDEF DEBUG
	testmem [eax.FTEFlags],PageFree
	jz	short MCV205
	debug_out "Free FTE with valid back link in VM mem 2 _MMGR_Create_VM"
MCV205:
	testmem [eax.FTEPhysEntry],P_PRES
	jnz	short MCV210
	debug_out "Not present FTE with valid back link in VM mem 2 _MMGR_Create_VM"
MCV210:
ENDIF
	testmem [eax.FTEFlags],(PageFixedPg+PageFree)
	jnz	DEBFAR MCVContNoLnk2
    ;
    ; NOTE We don't need to worry about VMStat_PageableV86 or
    ;	VMStat_V86IntsLocked here because we know niether is set (VM isn't
    ;	created yet).
    ;
	cmp	[PagerType],3		; Smart pager?
	je	DEBFAR MCVCont2 	; Yes, No Lock
IFDEF DEBUG
	cmp	[eax.FTELockCnt],0
	jnz	short MCV220
	debug_out "0 lock cnt FTE with valid back link in VM mem 2 _MMGR_Create_VM"
MCV220:
ENDIF
	inc	[eax.FTELockCnt]
IFDEF DEBUG
	push	esi
	mov	esi,eax
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
	jmp	short MCVCont2

MCVContConvRelock2:
    ;
    ; EAX is PG_RELOCK PTE stuffed at EDI - 4 need to convert into
    ;	FTE ptr in EAX.
    ;
	shr	eax,12
	add	eax,[PageFTE_Base]
IFDEF DEBUG
	Assert_PFT_Entry eax
	jc	short MCV300
	testmem [eax.FTEFlags],(PageFree+PageFixedPg)
	jz	short MCV311
MCV300:
	debug_out "Something wrong 2 FTE #eax in PG_RELOCK page _MMGR_Create_VM"
MCV311:
ENDIF
MCVCont2:
    ;
    ; Here we know page has an FTE (in EAX) and is therefore not an instance
    ;	page, and we know the FTE is not PageFixedPg. We need to add this
    ;	new VM to the FTEs FTEV86MapList.
    ;
    ; IMPORTANT NOTE: The new VM handle is NOT VALID yet so we cannot use
    ;	the alias ptr macros to do the conversion. The VM handle is also
    ;	not handy at the moment. What we do have is the PTR into the
    ;	V86 page table of the new VM for the page (edi - 4).
    ;
	push	edi
;;;;	    sub     edi,4
;;;;	    add     edi,V86MAPALIASBASE * 4
;;;; Combine above instructions
	add	edi,(V86MAPALIASBASE * 4) - 4
IFDEF DEBUG
	cmp	dword ptr [edi],0
	je	short MCV225
	debug_out "V86 alias entry at #EDI is not 0 2 _MMGR_Create_VM"
MCV225:
ENDIF
	push	[eax.FTEV86MapList]
	mov	[eax.FTEV86MapList],edi
	pop	dword ptr [edi]
	pop	edi
	setflag [eax.FTEFlags],PageV86Maped
MCVContNoLnk2:
	pop	eax
	and	eax,PG_TYPE
	cmp	eax,PgT_INSTANCE	; Instance page?
	jne	short MCVNotInst2	; No
	clrflag [edi-4], P_PRES 	; Make instance pages not present
					;  in new VM's PT
IFDEF DEBUG
	cmp	Inst_Page_Owner[edx*4],0
	jne	short NextLPg2
	debug_out "_MMGR_Create_VM Marked non instance PAGE 2 #edx"
	jmp	short NextLPg2
ENDIF
MCVNotInst2:
IFDEF DEBUG
	cmp	Inst_Page_Owner[edx*4],0
	je	short NextLPg2
	debug_out "_MMGR_Create_VM Didn't mark instance PAGE 2 #edx"
NextLPg2:
	inc	edx
ENDIF
	dec	ecx
	jnz	MCVFVMPLp2		; Too far for loop
IFDEF DEBUG
	pop	edx
ENDIF
MCVFVMDone:
    ;
    ; copy the first 16 entries of the page table to 1Meg->1Meg+64k to set the
    ;	wrap area up
    ;
	mov	esi,edx 		; Start of PT
	mov	ecx,16			; This many pages
	cld
	rep	movsd
    ;
    ; Leave the PT alone from 1Meg+64K up to 4Meg
    ;
	pop	esi
    ;
    ; Set up the high linear VM address by putting CB_PT_Phys_ptr in the PD
    ;
	mov	edi,[MMGR_PD_VM_Addr_Start]
	mov	edx,[MMGR_PD_VM_Linr_Start]
	mov	ecx,[MMGR_PD_VM_Addr_Limit]
MCVGetPDLP:
	mov	eax,dword ptr [edi]
	or	eax,eax
	jz	short MCVGotPD
	add	edi,4
	add	edx,4 * 1024 * 1024
	loop	MCVGetPDLP
	debug_out "_MMGR_Create_VM could not find PD entry 2 shouldn't happen!"
	jmp	short MCVFailFreeCB	; Failed... Free CB and die

MCVGotPD:
IFDEF DEBUG
	push	edx
	mov	eax,edi
	sub	eax,[VMM_PD_Base]
	shr	eax,2			; 4 bytes per entry
	mov	edx,eax
	shr	edx,5
	and	eax,0000001Fh
	bts	VMM_PD_Map[edx*4],eax
	pop	edx
ENDIF
	mov	eax,[esi.CB_PT_Phys_ptr]
	or	eax,PgT_SYS + P_AVAIL
	mov	dword ptr [edi],eax
	mov	[esi.CB_RHigh_Linear],edx
    ;
    ; Allocate VMID to new VM based on PD index for High linear address
    ;	which will be a small unique number
    ;
	mov	eax,edi
	sub	eax,[MMGR_PD_VM_Addr_Start]	; byte Index of PD entry
	shr	eax,2				; / by 4 bytes per PD entry
	inc	eax				; SYS_VM_Handle is handle 1, 0
						;   is not used. Turn 0 based
						;   index into 1 based index
	mov	[esi.CB_RVMID],eax
IFDEF DEBUG
	cmp	eax,255
	jbe	short MCVD10
	debug_out "VMID > 255 _MMGR_Create_VM"
MCVD10:
ENDIF
	mov	ebx,esi 		; EBX points to CB return value
	clc
MCVDone:
IFDEF DEBUG
	call	Validate_PgDir
ENDIF
	pop	edi
	pop	esi
	leave
	ret

MCVFailFreeCB:
	VMMCall _PageFree,<[esi.CB_CB_Hand],0>
MCVFail:
	xor	ebx,ebx
	stc
	jmp	MCVDone

EndProc _MMGR_Create_VM

;
; _MMGR_Destroy_VM
;
;  Destroy the VM control block and instance buffer
;
; ENTRY:
;	EBX -> CB of VM being destroyed
; EXIT:
;	None
;	NOTE THAT ENTRY EBX IS NO LONGER VALID AFTER THIS CALL!!!!!!!!!!!
; USES:
;	All but EBX,ESI,EDI,EBP
;
BeginProc _MMGR_Destroy_VM,PUBLIC

	enter	0,0

	push	esi
	push	edi
    ;
    ; Destroy the instance buffer
    ;
	call	_Instance_Destroy_VM
    ;
    ; Free the LDT of the VM (if there is one)....
    ;
	cmp	[ebx.CB_LDTSel],0
	jz	short DVMNLDT		; No LDT....
	xor	eax,eax
	xchg	ax,[ebx.CB_LDTSel]

	VMMCall _Free_GDT_Selector,<eax,PageFrmInst>

	xor	eax,eax
	xchg	eax,[ebx.CB_LDTHandle]

	VMMCall _PageFree,<eax,PageFrmInst>

DVMNLDT:
    ;
    ; Grovel over the VMs page table looking for FTEs which are still mapped
    ;	in the VM and link the maps out of the FTEs FTEV86MapList.
    ;
    ; NOTE that we don't do much debug validation in here because VM state
    ;	is very wierd right now.
    ;
	mov	esi,[MMGR_MinPgPage]
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short DVMWrpst1
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
DVMWrpst1:
	sub	ecx,esi 		; Count of pages to look at
	shl	esi,2			; 4 bytes per PTE
	add	esi,[ebx.CB_PgTable_ptr] ; point to first PTE
DVM_ScanLP:
	cld
	lodsd
	testreg eax,P_PRES
	jz	DEBFAR DVM_NotPres

	PhysAddrToFTEPtr eax

	jc	DEBFAR DVM_Next
DVMFixFTE:
	testmem [eax.FTEFlags],(PageFixedPg+PageFree)
	jnz	DEBFAR DVM_Next
	mov	edi,esi 		; PTE ptr for page
;;;;	    sub     edi,4
;;;;	    add     edi,V86MAPALIASBASE * 4
;;;; Combine above instructions
	add	edi,(V86MAPALIASBASE * 4) - 4
IFDEF DEBUG
	push	ecx
	mov	ecx,0000FFFFh
ENDIF
	mov	edx,[eax.FTEV86MapList]
DVMScanLp:
	or	edx,edx
	jz	DEBFAR DVM_NextP
	cmp	edi,edx
	je	short DVMNewHd
	cmp	edi,dword ptr [edx]
	je	short DVMUnlnkHere
	mov	edx,dword ptr [edx]
IFDEF DEBUG
	loop	DVMScanLp
	debug_out "FTEV86MapList for FTE #EAX has circular link _MMGR_Destroy_VM"
ENDIF
	jmp	DVMScanLp

DVMUnlnkHere:
	mov	edi,dword ptr [edi]
	mov	dword ptr [edx],edi
	jmp	short DVMDnZrAl

DVMNewHd:
IFDEF DEBUG
	cmp	edi,[eax.FTEV86MapList]
	je	short DVMD40
	debug_out "Expected FTEV86MapList head, but it isn't FTE #EAX scan #EDI _MMGR_Destroy_VM"
DVMD40:
ENDIF
	mov	edx,dword ptr [edx]
	mov	[eax.FTEV86MapList],edx
	or	edx,edx 		; Just set V86 map list to 0?
	jnz	short DVMDnZrAl 	; No
	clrflag [eax.FTEFlags], PageV86Maped ; Is no longer V86 mapped
DVMDnZrAl:
	mov	dword ptr [edi],0
	jmp	short DVM_NextP

DVM_NotPres:
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_RELOCK
	jne	short DVM_Next
	shr	eax,12
	add	eax,[PageFTE_Base]
IFDEF DEBUG
	Assert_PFT_Entry eax
	jnc	short DVM311
	debug_out "Something wrong FTE #eax in PG_RELOCK page _MMGR_Destroy_VM"
DVM311:
ENDIF
	jmp	DVMFixFTE


DVM_NextP:
IFDEF DEBUG
	pop	ecx
ENDIF
DVM_Next:
	dec	ecx
	jnz	DVM_ScanLP
    ;
    ; Free the PD entry used for High mapping
    ;
	mov	eax,[ebx.CB_MMGR_HandHd]
	inc	eax
	jz	short DVMNHND
	dec	eax

	debug_out "VM handle list not empty! #eax _MMGR_Destroy_VM"

DVMNHND:
	mov	esi,[ebx.CB_RHigh_Linear]
	sub	esi,[MMGR_PD_VM_Linr_Start]
;;;;	    shr     esi,22		    ; / 4Meg mapped per PD entry
;;;;	    shl     esi,2		    ; * 4 bytes per PD entry
    ; Combine above two instuctions
	shr	esi,20
	add	esi,[MMGR_PD_VM_Addr_Start]
IFDEF DEBUG
	mov	eax,dword ptr [esi]
	and	eax,0FFFFF000h
	cmp	eax,[ebx.CB_PT_Phys_ptr]
	jz	short MDVM10
	debug_out "_MMGR_Destroy_VM CB_PT_Phys_ptr != PD cleared at [#esi]"
MDVM10:
	mov	eax,esi
	sub	eax,[VMM_PD_Base]
	shr	eax,2			; 4 bytes per entry
	mov	edx,eax
	shr	edx,5
	and	eax,0000001Fh
	btr	VMM_PD_Map[edx*4],eax
ENDIF
	mov	dword ptr [esi],0
	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  disappear
    ;
    ; Free the CB and PT
    ;
	VMMCall _PageFree,<[ebx.CB_CB_Hand],0>

IFDEF DEBUG
	call	Validate_PgDir
ENDIF
	pop	edi
	pop	esi
	leave
	ret

EndProc _MMGR_Destroy_VM

;
; _MMGR_Suspend_VM
;
;  Make the associated VM not runnable "suspended"
;
; ENTRY:
;	EBX -> CB of VM being suspended
; EXIT:
;	Carry set
;	    NOT OK to suspend
;	Carry clear
;	    OK to suspend
; USES:
;	All but EBX,ESI,EDI,EBP
;
BeginProc _MMGR_Suspend_VM,PUBLIC

	enter	0,0

	push	esi
	push	edi
    ;
    ; UnLock LDT if there is one
    ;
	mov	esi,[ebx.CB_LDTHandle]
	or	esi,esi
	jz	short MSVMNoLDT
	VMMCall _PageGetSizeAddr,<esi,0>
	or	eax,eax
	stc
IFDEF DEBUG
	jnz	short MSVM10
	debug_out "_PageGetSizeAddr failed on LDT handle _MMGR_Suspend_VM"
MSVM10:
ENDIF
	jz	MSVMDone
	VMMCall _PageUnLock,<esi,eax,0,PageMarkPageOut>
	or	eax,eax
	stc
IFDEF DEBUG
	jnz	short MSVM20
	trace_out "Couldn't unlock LDT _MMGR_Suspend_VM"
MSVM20:
ENDIF
	jz	MSVMDone
MSVMNoLDT:
    ;
    ; UnLock instance buffer
    ;
    ; First make this VM NOT own any instance pages (make SYS_VM_Handle own
    ;	them).
    ;
	call	Instance_VMSuspend

	mov	esi,[ebx.CB_Inst_Hand]
	VMMCall _PageGetSizeAddr,<esi,0>
	or	eax,eax
IFDEF DEBUG
	jnz	short MSVM30
	debug_out "_PageGetSizeAddr failed on INST handle _MMGR_Suspend_VM"
MSVM30:
ENDIF
	jz	MSVMFaillockLDT

	VMMCall _PageUnLock,<esi,eax,0,PageMarkPageOut>
	or	eax,eax
	jz	MSVMFaillockLDT

	mov	esi,[ebx.CB_RHigh_Linear]
	shr	esi,12
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short MSVMWrpst
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
MSVMWrpst:
	VMMCall _LinPageUnLock,<esi,ecx,PageLockedIfDP+PageLUIgnoreV86P+PageMarkPageOut>
	or	eax,eax 		; clears carry
	jz	MSVMFaillockInst
    ;
    ; Now scan the VM and "pre page out" all of the unlocked pages in the VM.
    ;	This is so we do not have to scan the VM in Alloc_Demand_Page.
    ;
	clrflag [ebx.CB_MMGR_Flags], CB_MMGR_SusLck  ; Clear this
MSVM_ScanVM:
	mov	esi,[MMGR_MinPgPage]
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short MSVMWrpst2
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
MSVMWrpst2:
	sub	ecx,esi 		; Count of pages to look at
	shl	esi,2			; 4 bytes per PTE
	add	esi,[ebx.CB_PgTable_ptr] ; point to first PTE
MSVM_ScanLP:
	cld
	lodsd
	testreg eax,P_PRES
	jz	DEBFAR MSVMSkip
	mov	edx,eax

	PhysAddrToFTEPtr eax

	jc	short MSVMSkip
	testmem [eax.FTEFlags],(PageFixedPg)
	jnz	short MSVMSkip
	cmp	[eax.FTELockCnt],0
	je	short MSVMDoTran
	setflag [ebx.CB_MMGR_Flags],CB_MMGR_SusLck
	jmp	short MSVMSkip

MSVMDoTran:
	and	edx,P_ACC + P_DIRTY	; Isolate dirty and acc bits to transfer
	push	eax			; Save the FTE pointer

	PageFTEtoPTEmap eax

	or	dword ptr [eax], edx	; Transfer bits
    ;
    ; The following instruction causes us to IGNORE P_ACC from VMs which
    ;	have just been suspended. The only case where this might be
    ;	inappropriate is if this page is also mapped in ANOTHER VM which
    ;	is not suspended (type 3 pager only). This is not a BUG, it
    ;	just means we might page out a page we really shouldn't.
    ;
	clrflag [eax], P_ACC		; Discard accesed bit
	pop	eax			; FTE pointer
	sub	eax,[PageFTE_Base]
	shl	eax,12
	or	eax,PgT_RELOCK		; New Value to stuff in PT
	mov	dword ptr [esi - 4],eax
MSVMSkip:
	dec	ecx
	jnz	MSVM_ScanLP
    ;
    ; Re-Copy the wrap state as we have just changed it above if
    ;	FirstV86Page is < 10h and wrap is on. Else this call is
    ;	a NOP.
    ;
	call	MMGR_Reset_Wrap
	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  disappear
	btr	[ebx.CB_MMGR_Flags],CB_MMGR_ResumedBit ; VM is suspended
IFDEF DEBUG
	jc	short MSVMD40
	debug_out "CB_MMGR_ResumedBit already clear _MMGR_Suspend_VM"
MSVMD40:
ENDIF
	clc
MSVMDone:
	pop	edi
	pop	esi
	leave
	ret

MSVMFaillockInst:
	trace_out "Couldn't unlock VM Memory _MMGR_Suspend_VM"
	mov	esi,[ebx.CB_Inst_Hand]
	VMMCall _PageGetSizeAddr,<esi,0>
	or	eax,eax
	jz	short MSVMFaillockLDT

	VMMCall _PageLock,<esi,eax,0,PageLockedIfDP>
	or	eax,eax
	jz	short MSVMFatal
MSVMFaillockLDT:
	trace_out "Couldn't unlock Instance buffer _MMGR_Suspend_VM"
	mov	esi,[ebx.CB_LDTHandle]
	or	esi,esi
	jz	short MSVMNoLDT2
	VMMCall _PageGetSizeAddr,<esi,0>
	or	eax,eax
	jz	short MSVMNoLDT2
	VMMCall _PageLock,<esi,eax,0,0>
	or	eax,eax
	jz	short MSVMFatal
MSVMNoLDT2:
	stc
	jmp	short MSVMDone

MSVMFatal:
	debug_out "Couldn't RE-LOCK LDT and/or INST buffer _MMGR_Suspend_VM"

	VMMCall Get_Cur_VM_Handle

	mov	eax,GSDVME_DevNuke
	lea	edx,[VMM_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError	; Set Error

	VMMjmp	Crash_Cur_VM

EndProc _MMGR_Suspend_VM

;
; _MMGR_Resume_VM
;
;  Make the associated VM runnable "not suspended"
;
; ENTRY:
;	EBX -> CB of VM being resumed
; EXIT:
;	Carry set
;	    Resume FAILed (probably could not lock the VM's memory)
;	Carry clear
;	    OK to resume
; USES:
;	All but EBX,ESI,EDI,EBP
;
BeginProc _MMGR_Resume_VM,PUBLIC

	enter	0,0

	push	esi
	push	edi

    ;
    ; Lock LDT if there is one
    ;
	mov	esi,[ebx.CB_LDTHandle]
	or	esi,esi
	jz	short MRVMNoLDT
	VMMCall _PageGetSizeAddr,<esi,0>
	or	eax,eax
	stc
IFDEF DEBUG
	jnz	short MRVM10
	debug_out "_PageGetSizeAddr failed on LDT handle _MMGR_Resume_VM"
MRVM10:
ENDIF
	jz	DEBFAR MRVMDone
	VMMCall _PageLock,<esi,eax,0,0>
	or	eax,eax
	stc
IFDEF DEBUG
	jnz	short MRVM20
	trace_out "Couldn't lock LDT _MMGR_Resume_VM"
MRVM20:
ENDIF
	jz	DEBFAR MRVMDone
MRVMNoLDT:
    ;
    ; Lock instance buffer
    ;
	mov	esi,[ebx.CB_Inst_Hand]
	VMMCall _PageGetSizeAddr,<esi,0>
	or	eax,eax
IFDEF DEBUG
	jnz	short MRVM30
	debug_out "_PageGetSizeAddr failed on INST handle _MMGR_Resume_VM"
MRVM30:
ENDIF
	jz	DEBFAR MRVMFailUnlockLDT

	VMMCall _PageLock,<esi,eax,0,0>
	or	eax,eax
	jz	DEBFAR MRVMFailUnlockLDT

	mov	esi,[ebx.CB_RHigh_Linear]
	shr	esi,12
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short MRVMWrpst
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
MRVMWrpst:
	VMMCall _LinPageLock,<esi,ecx,PageLockedIfDP+PageLUIgnoreV86P>
	or	eax,eax
	jz	short MRVMFailUnlockInst
;;;;
;;;; Following not needed, like it is at the end of MMGR_Suspend_VM,
;;;; because LinPageLock takes care of the FirstV86Page < 10h case
;;;; for us.
;;;;
;;;;	    call    MMGR_Reset_Wrap
;;;;	    jnz     short MRVMNoFlush
;;;;	    mov     eax,cr3
;;;;	    mov     cr3,eax
;;;;MRVMNoFlush:
	bts	[ebx.CB_MMGR_Flags],CB_MMGR_ResumedBit ; VM is resumed
IFDEF DEBUG
	jnc	short MRVMD40
	debug_out "CB_MMGR_ResumedBit already set _MMGR_Resume_VM"
MRVMD40:
ENDIF
	clc				; Make sure of carry
MRVMDone:
	pop	edi
	pop	esi
	leave
	ret

MRVMFailUnlockInst:
	trace_out "Couldn't lock VM Memory _MMGR_Resume_VM"
	mov	esi,[ebx.CB_Inst_Hand]
	VMMCall _PageGetSizeAddr,<esi,0>
	or	eax,eax
	jz	short MRVMFailUnlockLDT

	VMMCall _PageUnLock,<esi,eax,0,PageMarkPageOut>
IFDEF DEBUG
	jmp	short MRVM100
ENDIF
MRVMFailUnlockLDT:
	trace_out "Couldn't lock Instance buffer _MMGR_Resume_VM"
MRVM100:
	mov	esi,[ebx.CB_LDTHandle]
	or	esi,esi
	jz	short MRVMNoLDT2
	VMMCall _PageGetSizeAddr,<esi,0>
	or	eax,eax
	jz	short MRVMNoLDT2
	VMMCall _PageUnLock,<esi,eax,0,PageMarkPageOut>
MRVMNoLDT2:
	stc
	jmp	short MRVMDone

EndProc _MMGR_Resume_VM

;**
;
; _MMGR_WIN386_Exit
;
;  Set things up for WIN386 exit.
;
;	Restore linear==Physical page mapping from MMGR_MinPgPage up to
;	  Last_VM_Page
;	NOTE:  The original instance data snapshot has already been restored
;
; ENTRY:
;	Cur_VM_Handle MUST BE SYS_VM_Handle
; EXIT:
;	None
;	NOTE THAT ENTRY EBX IS NO LONGER VALID AFTER THIS CALL!!!!!!!!!!!
; USES:
;	All but EBX,ESI,EDI,EBP
;
BeginProc _MMGR_WIN386_Exit, PUBLIC

	enter	0,0

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	mov	ebx,[SYS_VM_Handle]
	cmp	ebx,[Cur_VM_Handle]
	jz	short MWE10
	debug_out "Cur_VM_handle != SYS_VM_Handle _MMGR_WIN386_Exit"
MWE10:
ENDIF

	mov	ebx,[SYS_VM_Handle]
	mov	eax,[MMGR_MinPgPage]
	mov	edi,eax
	shl	edi,2			; 4 bytes per PTE
	mov	ecx,[Last_VM_Page]
	inc	ecx
	sub	ecx,eax 		; This many pages to do
	shl	eax,12			; Convert to addr
	or	eax,PgT_SYS + P_AVAIL	; SYS and available
	add	edi,[ebx.CB_PgTable_ptr]; PTE of page MMGR_MinPgPage
	cld
MWELPLp:
	stosd
	add	eax,4096		; Next phys page
	loop	MWELPLp

	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  appear, disappear

IFDEF DEBUG
	VMMcall Clear_Mono_Screen
ENDIF

	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc _MMGR_WIN386_Exit



;
; _SetResetV86Pageable(VMHandle,VMLinPgNum,nPages,flags)
;
;  Set reset V86 pageable behavior
;
BeginProc _SetResetV86Pageable,SERVICE

	enter	0,0

SRVMPVMHand equ   dword ptr [ebp+8]
SRVMPLPg    equ   dword ptr [ebp+12]
SRVMPnPages equ   dword ptr [ebp+16]
SRVMPflags  equ   dword ptr [ebp+20]

	push	esi
	push	edi
	push	ebx

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	SRVMPflags,(NOT(PageSetV86Pageable+PageClearV86Pageable+PageClearV86IntsLocked+PageSetV86IntsLocked))
	jz	short SRVMP10
	debug_out "Bad flags _SetResetV86Pageable"
SRVMP10:
ENDIF
	mov	ebx,SRVMPVMHand

	Assert_VM_Handle ebx

	mov	eax,SRVMPflags
	and	eax,PageSetV86Pageable+PageClearV86Pageable+PageClearV86IntsLocked+PageSetV86IntsLocked
IFDEF DEBUG
	jnz	short SRVMP15
	debug_out "Bad flags _SetResetV86Pageable, no bits are set"
SRVMP15:
ENDIF
	jz	SRVMPFail
	cmp	eax,PageSetV86IntsLocked
	je	SRVMPDoLocks
	cmp	eax,PageClearV86IntsLocked
	je	SRVMPDoLocks
	cmp	eax,PageSetV86Pageable
	je	short SRVMPPgChng
	cmp	eax,PageClearV86Pageable
IFDEF DEBUG
	je	short SRVMP17
	debug_out "Bad flags _SetResetV86Pageable, more than one bit set"
SRVMP17:
ENDIF
	jne	SRVMPFail
SRVMPPgChng:
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jnz	short SRVMPNotFirst
	testmem SRVMPflags,PageSetV86Pageable
IFDEF DEBUG
	jnz	short SRVMP20
	debug_out "PageSetV86Pageable clear but VM #EBX is not VMStat_PageableV86"
SRVMP20:
ENDIF
	jz	SRVMPFail
SRVMPNotFirst:
	mov	ecx,SRVMPnPages
	or	ecx,ecx
IFDEF DEBUG
	jnz	short SRVMP40
	debug_out "0 nPages _SetResetV86Pageable"
SRVMP40:
ENDIF
	jz	SRVMPOK
    ;
    ; Validate linear page
    ;
	mov	edi,SRVMPLPg
	mov	esi,edi

	cmp	edi,[First_VM_Page]	; Below First V86 Page?
IFDEF DEBUG
	jae	short SRVMP50
	debug_out "VMLinPgNum < FirstV86Page _SetResetV86Pageable"
SRVMP50:
ENDIF
	jb	SRVMPFail		; Yes, gag
	cmp	edi,WRAP_MAX_V86_PAGE	; Above 100h?
IFDEF DEBUG
	jb	short SRVMP60
	debug_out "VMLinPgNum >= WRAP_MAX_V86_PAGE _SetResetV86Pageable"
SRVMP60:
ENDIF
	jae	SRVMPFail		; Yes, gag

	mov	ecx,SRVMPnPages
	add	esi,ecx
	cmp	esi,WRAP_MAX_V86_PAGE	; In range?
IFDEF DEBUG
	jbe	short SRVMP70
	debug_out "Range ends > WRAP_MAX_V86_PAGE _SetResetV86Pageable"
SRVMP70:
ENDIF
	ja	SRVMPFail		; No, gag
	mov	esi,edi
	mov	edx,edi
	shl	edx,2
	add	edx,[ebx.CB_PgTable_ptr]; PTE of first page
	and	esi,0000001Fh		; Bit index of first bit
	shr	edi,5			; DWORD index of first bit
	testmem SRVMPflags,PageSetV86Pageable
	jnz	SRVMPSet
SRVMPClear:
	btr	[ebx.CB_V86PgbleArr][edi*4],esi
IFDEF DEBUG
	jc	short SRVMP80
	debug_out "Clearing bit already clear _SetResetV86Pageable"
SRVMP80:
ENDIF
	jnc	short SRVMPClearSkip
	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	short SRVMPClearSkip
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jz	short SRVMPClearSkip
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Pager type irrelevant?
	jnz	short SRVMPSkipTypeChk		; Yes
	cmp	[PagerType],3
	je	short SRVMPClearSkip
SRVMPSkipTypeChk:
	push	edx
	push	ecx
	sub	edx,[ebx.CB_PgTable_ptr]
	shr	edx,2
	mov	eax,[ebx.CB_High_Linear]
	shr	eax,12
	add	edx,eax

	VMMCall _LinPageLock,<edx,1,0>

	pop	ecx
	pop	edx
	or	eax,eax
	jz	short SRVMPClearUndo
SRVMPClearSkip:
	add	edx,4
	inc	esi
	cmp	esi,32
	jb	short SRVMPClearNextBit
	xor	esi,esi 		; Bit 0
	inc	edi			; Of next DWORD
SRVMPClearNextBit:
	loop	SRVMPClear
	jmp	SRVMPOK

SRVMPClearUndo:
	trace_out "Could not relock memory on PageSetV86Pageable clear _SetResetV86Pageable"
	debug_out "    caller had better pay attention to the error!!!!!!"
	bts	[ebx.CB_V86PgbleArr][edi*4],esi ; Undo failed page, nothing furthur here
	sub	ecx,SRVMPnPages
	jz	SRVMPFail
	neg	ecx			; Count we did
	mov	edi,SRVMPLPg
	mov	esi,edi
	mov	edx,edi
	shl	edx,2
	add	edx,[ebx.CB_PgTable_ptr]; PTE of first page
	and	esi,0000001Fh		; Bit index of first bit
	shr	edi,5			; DWORD index of first bit
SRVMPSet:
	bts	[ebx.CB_V86PgbleArr][edi*4],esi
IFDEF DEBUG
	jnc	short SRVMP300
	debug_out "Setting bit already set _SetResetV86Pageable"
SRVMP300:
ENDIF
	jc	SRVMPSetSkip
	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	SRVMPSetSkip
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jz	DEBFAR SRVMPSetSkip
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Pager type irrelevant?
	jnz	short SRVMPSkipTypeChk2 ; Yes
	cmp	[PagerType],3
	je	DEBFAR SRVMPSetSkip
SRVMPSkipTypeChk2:
	mov	eax,dword ptr [edx]
	testreg eax,P_PRES
	jz	DEBFAR SRVMPSetSkip	; Probly suspended

	PhysAddrToFTEPtr eax

	jc	short SRVMPSetSkip
	testmem [eax.FTEFlags],(PageFixedPg+PageFree)
	jnz	short SRVMPSetSkip
	cmp	[eax.FTELockCnt],0
	jz	short SRVMPSetSkip	; Probly suspended
	dec	[eax.FTELockCnt]
	jnz	short SRVMPSetSkipA
	inc	[Unlock_Count]
	xchg	eax,edi
	push	eax
	push	edx
	call	LRULinkFTEMru		; Put on LRU list
	pop	edx
	pop	eax
	xchg	eax,edi
	push	esi
	mov	esi,eax

	PageFTEtoPTEmap esi

	call	CheckNeverDirtyPOF

	pop	esi
SRVMPSetSkipA:
IFDEF DEBUG
	push	esi
	mov	esi,eax
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
SRVMPSetSkip:
	add	edx,4
	inc	esi
	cmp	esi,32
	jb	short SRVMPSetNextBit
	xor	esi,esi 		; Bit 0
	inc	edi			; Of next DWORD
SRVMPSetNextBit:
	dec	ecx
	jnz	SRVMPSet
SRVMPOK:
	xor	esi,esi
	dec	esi
SRVMPDone:
	lea	edi,[ebx.CB_V86PgbleArr]	; ESI addr of VM bit array
	mov	ecx,(SIZE CB_V86PgbleArr)/4
	xor	eax,eax
	cld
	repe	scasd
	je	short SRVMPClrBit
	setflag [ebx.CB_VM_Status],VMStat_PageableV86
	jmp	DEBFAR SRVMPSetRet

SRVMPClrBit:
	clrflag [ebx.CB_VM_Status], VMStat_PageableV86
	jmp	DEBFAR SRVMPSetRet

SRVMPDoLocks:
IFDEF DEBUG
	mov	eax,SRVMPnPages
	or	eax,SRVMPLPg
	jz	short SRVMP30
	debug_out "nPages and/or LinPg non-zero on intslocked change _SetResetV86Pageable"
SRVMP30:
ENDIF
	testmem SRVMPflags,PageSetV86IntsLocked
	jz	short SRVMPClearLock
	bts	[ebx.CB_VM_Status],VMStat_V86IntsLockedBit
IFDEF DEBUG
	jnc	short SRVMP500
	debug_out "Setting V86IntsLocked which is already set _SetResetV86Pageable"
SRVMP500:
ENDIF
	jc	short SRVMPOK2

	call	SRVMPLckUnlck

	jc	short SRVMPFailClear
	jmp	short SRVMPOK2

SRVMPClearLock:
	bt	[ebx.CB_VM_Status],VMStat_V86IntsLockedBit
IFDEF DEBUG
	jc	short SRVMP400
	debug_out "Clearing V86IntsLocked which isn't set _SetResetV86Pageable"
SRVMP400:
ENDIF
	jnc	short SRVMPOK2

	call	SRVMPLckUnlck

IFDEF DEBUG
	jnc	short SRVMP600
	debug_out "SRVMPLckUnlck failed unlock _SetResetV86Pageable"
SRVMP600:
ENDIF
	jc	short SRVMPFail
	btr	[ebx.CB_VM_Status],VMStat_V86IntsLockedBit
SRVMPOK2:
	xor	esi,esi
	dec	esi
SRVMPSetRet:

	VMMCall End_Critical_Section

	mov	eax,esi
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

SRVMPFailClear:
	btr	[ebx.CB_VM_Status],VMStat_V86IntsLockedBit
SRVMPFail:
	xor	esi,esi
	jmp	SRVMPDone

EndProc _SetResetV86Pageable

;**
;
; SRVMPLckUnlck - Perform lock unlocks associated with V86IntsLocked bit setting
;
; ENTRY:
;	EBX = VM HANDLE
;	EBP -> _SetResetV86Pageable stack frame
;	EAX = Flags  (PageSetV86IntsLocked or PageClearV86IntsLocked)
;
; EXIT:
;	Carry Set
;	    Failed
;	Carry Clear
;	    OK
;
; USES:
;	All but SEGS,EBP,EBX
;
BeginProc SRVMPLckUnlck

	cmp	[PagerType],3		; Need to perform operation?
	jne	short SRVMPLUDoneOK	; No
	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	short SRVMPLUDoneOK	; No
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jz	short SRVMPLUDoneOK	; No
	mov	esi,[ebx.CB_RHigh_Linear]
	shr	esi,12
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short SRVMPLUWrpst
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
SRVMPLUWrpst:
	testmem SRVMPflags,PageSetV86IntsLocked
	jz	short SRVMPLUUnlck

	VMMCall _LinPageLock,<esi,ecx,PageLockedIfDP+PageLUIgnoreV86P>

	jmp	short SRVMPLUChkErr

SRVMPLUUnlck:

	VMMCall _LinPageUnlock,<esi,ecx,PageLockedIfDP+PageLUIgnoreV86P>

SRVMPLUChkErr:
IFDEF DEBUG
	testmem SRVMPflags,PageSetV86IntsLocked
	jnz	short SRVMPLU10 	; Failure on lock is expected
	or	eax,eax
	jnz	short SRVMPLU10
	debug_out "_LinPageUnLock failed SRVMPLckUnlck??"
SRVMPLU10:
ENDIF
	or	eax,eax
	jz	short SRVMPLUFail
SRVMPLUDoneOK:
	clc
SRVMPLUDone:
	ret

SRVMPLUFail:
	stc
	jmp	short SRVMPLUDone

EndProc SRVMPLckUnlck

;**
;
; _GetV86PageableArray(VMHandle,ArrayBufPTR,flags)
;
;   Get the pageable V86 pages array
;
BeginProc _GetV86PageableArray,SERVICE

	enter	0,0

GVMPAVMHnd  equ   dword ptr [ebp+8]
GVMPABufPtr equ   dword ptr [ebp+12]
GVMPAflags  equ   dword ptr [ebp+16]

	push	edi
	push	esi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	GVMPAflags,0
	jz	short GVMPA10
	debug_out "Non-Zero flags _GetV86PageableArray"
GVMPA10:
ENDIF
	mov	ebx,GVMPAVMHnd

	Assert_VM_Handle ebx

	lea	esi,[ebx.CB_V86PgbleArr]	; ESI addr of VM bit array
    ;
    ; Copy Bit array
    ;
	mov	edi,GVMPABufPtr
	mov	ecx,(SIZE CB_V86PgbleArr)/4
    ;
    ; The size of this array is DOCUMENTED as 8 DWORDs
    ;
.erre	((SIZE CB_V86PgbleArr)/4) EQ 8
	cld
	rep	movsd

	xor	eax,eax
	dec	eax
GVMPADone:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

GVMPAFail:
	xor	eax,eax
	jmp	short GVMPADone

EndProc _GetV86PageableArray


VMM_CODE_ENDS

VMM_ICODE_SEG

VMM_ICODE_ENDS

END
