	TITLE	Win386 MMGR Page manager lock services
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_LOCK.ASM - MMGR Page manager lock services
;
;   Version:  0.00
;
;   Date:     10/20/88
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

Extrn VMM_PD_Base:dword 	; Linear Addr of VMM's Page Directory

Extrn PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn SzPhysToFTE:dword 	; Size of PhysToFTEMapPtr array
Extrn PageFTE_Base:dword	; Linear address of PageFTE array
Extrn EndFTEs:dword		; Linear address of end of PageFTE array
Extrn PageMgrMapBase:dword	; Linear address of Map region
Extrn PageMgrMapPTEOff:dword	; Linear address of start of PTE for map region
Extrn PageMgrMapPTESz:dword	; Size of map region in 4k pages
Extrn Unlock_Count:dword	; Number of pages that are unlocked
Extrn VMM_Base:dword		; Linear address of start of VMM region
Extrn VMM_Size:dword		; Size, in pages, of VMM region
Extrn PagerType:byte		; Flag about pager
Extrn SzPageFTE:dword		; Variable that contains SIZE PageFTE
Extrn MMGR_MinPgPage:dword	; Min pageable v86 page
Extrn MMGR_BusyFTE:dword	; Busy FTE addr
Extrn MMGR_InitComplete:byte	; Flag about init pages being released


VMM_DATA_ENDS

VMM_IDATA_SEG

VMM_IDATA_ENDS

VMM_CODE_SEG

Extrn	Alloc_Demand_Page:near
Extrn	CheckNeverDirtyPOF:near
Extrn	LRUUnlinkFTE:near
Extrn	LRULinkFTEMru:near
Extrn	MMGR_Reset_Wrap:near


IFDEF DEBUG
Extrn	Debug_UpdateFTEDisp:near
Extrn	SchedPageOut:near
ENDIF

;
; _PageLock(hMem,nPages,PageOff,flags)
;
;  Lock handle
;
BeginProc _PageLock,SERVICE
	enter	8,0

PLhMem	   equ	 dword ptr [ebp+8]
PLnPages   equ	 dword ptr [ebp+12]
PLPageOff  equ	 dword ptr [ebp+16]
PLflags    equ	 dword ptr [ebp+20]

PLFTEbs  equ   dword ptr [ebp-4]
PLHandSz equ   dword ptr [ebp-8]

	push	esi
	push	edi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PLSkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

PLSkipCrit:
IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	PLflags,(NOT(PageLockedIfDP))
	jz	short PL10
	debug_out "Bad flags _PageLock"
PL10:
ENDIF
    ;
    ; Validate handle
    ;
	mov	esi,PLhMem

	cmp	esi,[NulPageHandle]
	jz	DEBFAR PLOK

	Assert_Mem_Handle esi
IFDEF DEBUG
	jnc	short PL20
	debug_out "Invalid handle #esi _PageLock"
PL20:
ENDIF
	jc	DEBFAR PLFail
    ;
    ; If we have the smart pager and PageLockedIfDP is set, this is a NOP
    ;
	testmem PLflags,PageLockedIfDP
	jz	short SkipVXDCall1	; Not set, skip it
IFDEF DEBUG
	cmp	[PagerType],0
	jnz	short PLD05
	debug_out "ERROR: PageLockedIfDP set before InitComplete _PageLock"
PLD05:
ENDIF
	cmp	[PagerType],3		; Smart pager?
	je	DEBFAR PLOK		; Yes, Call is a NOP
SkipVXDCall1:
    ;
    ; Size the handle
    ;
	VMMCall _PageGetSizeAddr,<esi,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short PL30
	debug_out "_PageGetSizeAddr failed _PageLock"
PL30:
ENDIF
	jz	DEBFAR PLFail

	mov	PLHandSz,eax
    ;
    ; Check that we aren't running off the end of the handle
    ;
	mov	edi,[esi.HandFTEPtr]
	mov	PLFTEbs,edi		; Assume skip = 0

	mov	ecx,PLPageOff
	jecxz	short PLNoSkp

	cmp	ecx,PLHandSz
IFDEF DEBUG
	jb	short PL40
	debug_out "Bad offset argument _PageLock"
PL40:
ENDIF
	jae	short PLFail

	PageFTEIndextoSz ecx

	add	edi,ecx

	mov	PLFTEbs,edi		; Lock starts at this FTE
PLNoSkp:
	mov	ecx,PLnPages
	add	ecx,PLPageOff

	cmp	ecx,PLHandSz
IFDEF DEBUG
	jbe	short PL50
	debug_out "Bad nPages argument _PageLock"
PL50:
ENDIF
	ja	short PLFail

	mov	ecx,PLnPages
IFDEF DEBUG
	or	ecx,ecx
	jnz	short PL60
	debug_out "0 nPages _PageLock"
PL60:
ENDIF
	or	ecx,ecx
	jz	short PLOK
    ;
    ; edi -> start FTE to lock
    ; ecx is FTE count to lock
    ;
	xor	edx,edx
	dec	edx			; lock
	xor	eax,eax 		; Flags
	call	FTELockUnLock
	jc	short PLFail
PLOK:
	xor	eax,eax
	dec	eax
PLDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PLSkipCritL	; No

	VMMCall End_Critical_Section

PLSkipCritL:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PLFail:
	xor	eax,eax
	jmp	short PLDone

EndProc   _PageLock

;
; _PageUnLock(hMem,nPages,PageOff,flags)
;
;  UnLock handle
;
BeginProc _PageUnLock,SERVICE
	enter	8,0

PULhMem     equ   dword ptr [ebp+8]
PULnPages   equ   dword ptr [ebp+12]
PULPageOff  equ   dword ptr [ebp+16]
PULflags    equ   dword ptr [ebp+20]

PULFTEbs  equ	dword ptr [ebp-4]
PULHandSz equ	dword ptr [ebp-8]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	PULflags,(NOT(PageLockedIfDP+PageMarkPageOut))
	jz	short PUL10
	debug_out "Bad flags _PageUnLock"
PUL10:
ENDIF
    ;
    ; Validate handle
    ;
	mov	esi,PULhMem

	cmp	esi,[NulPageHandle]
	jz	DEBFAR PULOK

	Assert_Mem_Handle esi
IFDEF DEBUG
	jnc	short PUL20
	debug_out "Invalid handle #esi _PageUnLock"
PUL20:
ENDIF
	jc	DEBFAR PULFail
    ;
    ; If we have the smart pager and PageLockedIfDP is set, this is a NOP
    ;
	testmem PULflags,PageLockedIfDP
	jz	short SkipVXDCall2	; Not set, skip it
IFDEF DEBUG
	cmp	[PagerType],0
	jnz	short PULD05
	debug_out "ERROR: PageLockedIfDP set before InitComplete _PageUnLock"
PULD05:
ENDIF
	cmp	[PagerType],3		; Smart pager?
	je	DEBFAR PULOK		; Yes, call is a NOP
SkipVXDCall2:
    ;
    ; Size the handle
    ;
	VMMCall _PageGetSizeAddr,<esi,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short PUL30
	debug_out "_PageGetSizeAddr failed _PageUnLock"
PUL30:
ENDIF
	jz	DEBFAR PULFail

	mov	PULHandSz,eax
    ;
    ; Check that we aren't running off the end of the handle
    ;
	mov	edi,[esi.HandFTEPtr]
	mov	PULFTEbs,edi		; Assume skip = 0

	mov	ecx,PULPageOff
	jecxz	short PULNoSkp

	cmp	ecx,PULHandSz
IFDEF DEBUG
	jb	short PUL40
	debug_out "Bad offset argument _PageUnLock"
PUL40:
ENDIF
	jae	short PULFail

	PageFTEIndextoSz ecx

	add	edi,ecx

	mov	PULFTEbs,edi		; Lock starts at this FTE
PULNoSkp:
	mov	ecx,PULnPages
	add	ecx,PULPageOff

	cmp	ecx,PULHandSz
IFDEF DEBUG
	jbe	short PUL50
	debug_out "Bad nPages argument _PageUnLock"
PUL50:
ENDIF
	ja	short PULFail

	mov	ecx,PULnPages
IFDEF DEBUG
	or	ecx,ecx
	jnz	short PUL60
	debug_out "0 nPages _PageUnLock"
PUL60:
ENDIF
	or	ecx,ecx
	jz	short PULOK
    ;
    ; edi -> start FTE to unlock
    ; ecx is FTE count to unlock
    ;
	xor	edx,edx 		; Unlock
	mov	eax,PULflags		; Flags
	call	FTELockUnLock
	jc	short PULFail

PULOK:
	xor	eax,eax
	dec	eax
PULDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PULFail:
	xor	eax,eax
	jmp	short PULDone


EndProc   _PageUnLock

;
; _LinPageLock(HLinPgNum,nPages,flags)
;
;  Lock Linear address
;
BeginProc _LinPageLock,SERVICE
	enter	0,0

LPLHlPg     equ   dword ptr [ebp+8]
LPLnPages   equ   dword ptr [ebp+12]
LPLflags    equ   dword ptr [ebp+16]

	push	esi
	push	edi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short LPLSkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

LPLSkipCrit:
IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	LPLflags,(NOT(PageLockedIfDP+PageLUIgnoreV86P))
	jz	short LPL10
	debug_out "Bad flags _LinPageLock"
LPL10:
ENDIF
    ;
    ; Validate nPages != 0
    ;
	cmp	LPLnPages,0
IFDEF DEBUG
	jnz	short LPL20
	debug_out "nPages == 0 _LinPageLock"
LPL20:
ENDIF
	jz	LPLOK
    ;
    ; If we have the smart pager and PageLockedIfDP is set, this is a NOP
    ;	UNLESS we are PageLUIgnoreV86P AND the VM is marked VMStat_V86IntsLocked
    ;
	testmem LPLflags,PageLockedIfDP
	jz	short SkipVXDCall3	; Not set, skip it
IFDEF DEBUG
	cmp	[PagerType],0
	jnz	short LPLD05
	debug_out "ERROR: PageLockedIfDP set before InitComplete _LinPageLock"
LPLD05:
ENDIF
	testmem LPLflags,PageLUIgnoreV86P ; Possibly want to lock anyway?
	jnz	short SkipVXDCall3	; Yes, check again later
	cmp	[PagerType],3		; Smart pager?
	je	DEBFAR LPLOK		; Yes, call is a NOP
SkipVXDCall3:
    ;
    ; Validate Linear address
    ;
	mov	esi,LPLHlPg
	mov	ebx,[Cur_VM_Handle]	; Assume In VM memory of CUR_VM_Handle?
	cmp	esi,1024		; In VM memory of CUR_VM_Handle?
	jb	LPLVMCur		; Yes....
	mov	ebx,[VMM_Base]		; Linear address to linear page number
	shr	ebx,12
	cmp	esi,ebx 		; Below system (is phys if so)
	jb	DEBFAR LPLOK		; Yes, is OK, that is all FIXED mem
	mov	eax,[VMM_Size]
	add	eax,ebx 		; End of VMM
	cmp	esi,eax 		; In VMM Region?
	jb	DEBFAR LPLOK		; Yes, is OK, that is all FIXED mem
LPLMMGRMap:
	mov	eax,[PageMgrMapPTESz]
	mov	ebx,[PageMgrMapBase]
	shr	ebx,12			; Linear address to linear page number
	add	eax,ebx
	cmp	esi,ebx
IFDEF DEBUG
	jae	short LPL40
	debug_out "Lin addr below Map region but not in VMM _LinPageLock"
LPL40:
ENDIF
	jb	short LPLFail
	cmp	esi,eax
	jae	short LPLHighVM
	add	esi,LPLnPages
	cmp	esi,eax
IFDEF DEBUG
	jbe	short LPL60
	debug_out "Range ends above Map region _LinPageLock"
LPL60:
ENDIF
	ja	short LPLFail


	mov	edi,LPLHlPg
	shl	edi,12

	LmaptoPageFTE edi

	mov	ecx,LPLnPages
    ;
    ; edi -> start FTE to lock
    ; ecx is FTE count to lock
    ;
	xor	edx,edx
	dec	edx			; lock
	xor	eax,eax 		; Flags
	call	FTELockUnLock
	jc	short LPLFail

LPLOK:
	xor	eax,eax
	dec	eax
LPLDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short LPLSkipCritL	; No

	VMMCall End_Critical_Section

LPLSkipCritL:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

LPLFail:
	xor	eax,eax
	jmp	short LPLDone

LPLHighVM:
	mov	eax,esi
	mov	edx,[VMM_PD_Base]	; DS:[EDX] -> page directory
	shr	eax,10			; EAX is page dir entry #
	mov	edx,[edx][eax*4]	; EDX is appropriate page dir entry
	test	dx,P_PRES		;Q: is this page dir entry present?
IFDEF DEBUG
	jnz	short LPL90
	debug_out "Ridiculous address #esi PD not present _LinPageLock"
LPL90:
ENDIF
	jz	short LPLFail		;  N: Invalid
	shl	eax,22			; BASE address of VM
	and	esi,000003FFh		; Page number in VM
	mov	ebx,[SYS_VM_Handle]
LPLThis_VMLp:
	cmp	eax,[ebx.CB_RHigh_Linear]
	jz	short LPLVMCur
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
	jnz	short LPLThis_VMLp
	debug_out "Missed VM high linear address??? _LinPageLock"
	jmp	short LPLFail

LPLVMCur:
    ;
    ; If PageLUIgnoreV86P was set we delayed the pager type check.
    ;	now perform it along with other checks
    ;
	testmem LPLflags,PageLUIgnoreV86P ; Special stuff
	jz	short LPLNotSpec	; No
	testmem LPLflags,PageLockedIfDP ; Special stuff
	jz	short LPLNotSpec	; no
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Special stuff?
	jnz	short LPLNotSpec	; Yes, don't check pager type
	cmp	[PagerType],3		; Smart pager?
	je	DEBFAR LPLOK		; Yes, call is a NOP
LPLNotSpec:
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short LPLWrpst
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
LPLWrpst:
	sub	ecx,LPLnPages
	jc	LPLFail
	cmp	esi,ecx
IFDEF DEBUG
	jbe	short LPL100
	debug_out "VM linear page range bad _LinPageLock"
LPL100:
ENDIF
	ja	LPLFail
	mov	ecx,esi
	add	ecx,LPLnPages
	cmp	ecx,[MMGR_MinPgPage]
	jbe	LPLOK			; Whole lock region is below MMGR_MinPgPage
					;  that is global mem which is "fixed"
	cmp	esi,[MMGR_MinPgPage]
	jae	short LPLAbvFVMP
	mov	esi,[MMGR_MinPgPage]	; Part before MMGR_MinPgPage is fixed
LPLAbvFVMP:
	sub	ecx,esi 		; Adjusted count for lock
	shl	esi,2			; 4 bytes per page in PT
	add	esi,[ebx.CB_PgTable_ptr] ; point to first PTE
	mov	edi,esi 		; Save start
	testmem LPLflags,PageLUIgnoreV86P
	jz	short LPLVMLoop
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jnz	short LPLVMLoop
	clrflag LPLflags, PageLUIgnoreV86P
LPLVMLoop:
	testmem LPLflags,PageLUIgnoreV86P
	jz	short LPLVMNoPLChk1
	mov	edx,esi
	sub	edx,[ebx.CB_PgTable_ptr]; Offset in PT
	shr	edx,2			; 4 Bytes per PTE, edx is Page #
	mov	eax,edx
	and	eax,0000001Fh		; Bit number in DWORD
	shr	edx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][edx*4],eax
	jnc	short LPLVMNoPLChk1
	add	esi,4
	jmp	LPLVMCont2		; Just ignore this page

LPLVMNoPLChk1:
	cld
	lodsd
	testreg eax,P_PRES
	jnz	DEBFAR LPLVMPPG
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_RELOCK
	jnz	LPLVMCont2		; Just ignore probably not present NUL
	shr	eax,12
	add	eax,[PageFTE_Base]
IFDEF DEBUG
	Assert_PFT_Entry eax
	jc	short LPL200
	testmem [eax.FTEFlags],(PageFree+PageFixedPg)
	jz	short LPL210
LPL200:
	debug_out "Something wrong FTE #eax in PG_RELOCK page _LinPageLock"
LPL210:
ENDIF
	testmem [eax.FTEPhysEntry],P_PRES
	jnz	short LPLVMSetPTE
	mov	edx,esi 		; Save ESI
	mov	esi,eax 		; ESI -> FTE for call
	mov	eax,PageLocked		; Page will be locked
	call	Alloc_Demand_Page
	mov	eax,esi 		; Recover regs...
	mov	esi,edx
	jc	LPLVMLcUndo1
	or	[eax.FTEPhysEntry], P_AVAIL
	mov	edx,[eax.FTEPhysEntry]
	mov	dword ptr [esi - 4],edx
	mov	[eax.FTELockCnt],1
	mov	[MMGR_BusyFTE],0
	jmp	DEBFAR LPLVMCont

LPLVMSetPTE:
	mov	edx,[eax.FTEPhysEntry]
	or	edx,P_AVAIL
	mov	dword ptr [esi - 4],edx
	setflag [ebx.CB_MMGR_Flags],CB_MMGR_SusLck
	jmp	DEBFAR LPLVMLock

LPLVMPPG:

	PhysAddrToFTEPtr eax

	jc	DEBFAR LPLVMCont2
IFDEF DEBUG
	testmem [eax.FTEFlags],PageFree
	jz	short LPL105
	debug_out "Free FTE with valid back link in VM mem _LinPageLock"
LPL105:
	cmp	eax,[MMGR_BusyFTE]
	je	short LPL110
	testmem [eax.FTEPhysEntry],(P_PRES)
	jnz	short LPL110
	debug_out "Not present FTE with valid back link in VM mem _LinPageLock"
LPL110:
ENDIF
LPLVMLock:
	testmem [eax.FTEFlags],(PageFixedPg+PageFree)
	jnz	short LPLVMCont
	cmp	eax,[MMGR_BusyFTE]
	je	short LPLVMCont
	cmp	[eax.FTELockCnt],0
	jne	short LPLVMJustInc
	mov	edx,[Unlock_Count]
	sub	edx,MMGR_UNLOCK_RESERVE + 1
	jc	short LPLVMLcUndo1
	dec	[Unlock_Count]
	xchg	eax,edi
	push	eax
	call	LRUUnlinkFTE		; Take off LRU list
	pop	eax
	xchg	eax,edi
LPLVMJustInc:
	inc	[eax.FTELockCnt]
LPLVMCont:
IFDEF DEBUG
	push	esi
	mov	esi,eax
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
LPLVMCont2:
	dec	ecx
	jnz	LPLVMLoop		 ; Too far for loop
	sub	edi,[ebx.CB_PgTable_ptr] ; first Page # * 4
	cmp	edi,WRAP_AREA_LOW_PAGE * 4 ; Started in wrap region?
	jae	LPLOK			; No
	call	MMGR_Reset_Wrap
	jnz	LPLOK			; TLB flush not needed
	mov	eax,cr3
	mov	cr3,eax
	jmp	LPLOK

LPLVMLcUndo1:
	trace_out "Failed due to inability to get memory for lock _LinPageLock"
LPLVMLcUndo:
	xchg	edi,esi
	sub	edi,4			; Go back one PTE
LPLVMLcundoLp:
	cmp	esi,edi
	jae	LPLFail
	testmem LPLflags,PageLUIgnoreV86P
	jz	short LPLVMNoPLChk2
	mov	edx,esi
	sub	edx,[ebx.CB_PgTable_ptr]; Offset in PT
	shr	edx,2			; 4 Bytes per PTE, edx is Page #
	mov	eax,edx
	and	eax,0000001Fh		; Bit number in DWORD
	shr	edx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][edx*4],eax
	jnc	short LPLVMNoPLChk2
	add	esi,4
	jmp	short LPLVMLcundoLp	; Just ignore this page

LPLVMNoPLChk2:
	cld
	lodsd

	PhysAddrToFTEPtr eax

	jc	short LPLVMLcundoLp
	dec	[eax.FTELockCnt]
IFDEF DEBUG
	push	esi
	mov	esi,eax
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
	jnz	LPLVMLcundoLp
	inc	[Unlock_Count]
	xchg	eax,edi
	push	eax
	call	LRULinkFTEMru		; Put on LRU list
	pop	eax
	xchg	eax,edi
	push	esi
	mov	esi,eax

	PageFTEtoPTEmap esi

	call	CheckNeverDirtyPOF

	pop	esi
	jmp	LPLVMLcundoLp

EndProc   _LinPageLock

;
; _LinPageUnLock(HLinPgNum,nPages,flags)
;
;  UnLock linear address
;
BeginProc _LinPageUnLock,SERVICE
	enter	4,0

LPULHlPg     equ   dword ptr [ebp+8]
LPULnPages   equ   dword ptr [ebp+12]
LPULflags    equ   dword ptr [ebp+16]

LPULflgs     equ   dword ptr [ebp-4]

LPULFlsh     equ   00000000000000000000000000000001B

	push	esi
	push	edi
	push	ebx
	mov	LPULflgs,0

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	LPULflags,(NOT(PageLockedIfDP+PageLUIgnoreV86P+PageMarkPageOut))
	jz	short LPUL10
	debug_out "Bad flags _LinPageUnLock"
LPUL10:
ENDIF
    ;
    ; Validate nPages != 0
    ;
	cmp	LPULnPages,0
IFDEF DEBUG
	jnz	short LPUL20
	debug_out "nPages == 0 _LinPageUnLock"
LPUL20:
ENDIF
	jz	LPULOK
    ;
    ; If we have the smart pager and PageLockedIfDP is set, this is a NOP
    ;
	testmem LPULflags,PageLockedIfDP
	jz	short SkipVXDCall4	; Not set, skip it
IFDEF DEBUG
	cmp	[PagerType],0
	jnz	short LPULD05
	debug_out "ERROR: PageLockedIfDP set before InitComplete _LinPageUnLock"
LPULD05:
ENDIF
	testmem LPULflags,PageLUIgnoreV86P ; Possibly want to unlock anyway?
	jnz	short SkipVXDCall4	; Yes, check again later
	cmp	[PagerType],3		; Smart pager?
	je	DEBFAR LPULOK		; Yes, call is a NOP
SkipVXDCall4:
    ;
    ; Validate Linear address
    ;
	mov	esi,LPULHlPg
	mov	ebx,[Cur_VM_Handle]	; Assume In VM memory of CUR_VM_Handle?
	cmp	esi,1024		; In VM memory of CUR_VM_Handle?
	jb	LPULVMCur		; Yes....
	mov	ebx,[VMM_Base]		; Linear address to linear page number
	shr	ebx,12
	cmp	esi,ebx 		; Below system (is phys or VM if so)
	jb	DEBFAR LPULOK		; Yes, is OK, that is all FIXED mem
	mov	eax,[VMM_Size]
	add	eax,ebx 		; End of VMM
	cmp	esi,eax 		; In VMM Region?
	jb	DEBFAR LPULOK		; Yes, is OK, that is all FIXED mem
LPULMMGRMap:
	mov	eax,[PageMgrMapPTESz]
	mov	ebx,[PageMgrMapBase]
	shr	ebx,12			; Linear address to linear page number
	add	eax,ebx
	cmp	esi,ebx
IFDEF DEBUG
	jae	short LPUL40
	debug_out "Lin addr below Map region but not in VMM _LinPageUnLock"
LPUL40:
ENDIF
	jb	short LPULFail
	cmp	esi,eax
	jae	short LPULHighVM
	add	esi,LPULnPages
	cmp	esi,eax
IFDEF DEBUG
	jbe	short LPUL60
	debug_out "Range ends above Map region _LinPageUnLock"
LPUL60:
ENDIF
	ja	short LPULFail

	mov	edi,LPULHlPg
	shl	edi,12

	LmaptoPageFTE edi

	mov	ecx,LPULnPages
    ;
    ; edi -> start FTE to unlock
    ; ecx is FTE count to unlock
    ;
	xor	edx,edx 		; Unlock
	mov	eax,LPULflags
	call	FTELockUnLock
	jc	short LPULFail

LPULOK:
	xor	eax,eax
	dec	eax
LPULDone:
	testmem LPULflgs,LPULFlsh
	jz	short LPULNoFlsh
	mov	ebx, cr3		; Changed some accessed bits
	mov	cr3, ebx		;   Flush the TLB
LPULNoFlsh:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

LPULFail:
	xor	eax,eax
	jmp	short LPULDone

LPULHighVM:
	mov	eax,esi
	mov	edx,[VMM_PD_Base]	; DS:[EDX] -> page directory
	shr	eax,10			; EAX is page dir entry #
	mov	edx,[edx][eax*4]	; EDX is appropriate page dir entry
	test	dx,P_PRES		;Q: is this page dir entry present?
IFDEF DEBUG
	jnz	short LPUL90
	debug_out "Ridiculous address #esi PD not present _LinPageUnLock"
LPUL90:
ENDIF
	jz	short LPULFail		;  N: Invalid
	shl	eax,22			; BASE address of VM
	and	esi,000003FFh		; Page number in VM
	mov	ebx,[SYS_VM_Handle]
LPULThis_VMLp:
	cmp	eax,[ebx.CB_RHigh_Linear]
	jz	short LPULVMCur
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
	jnz	short LPULThis_VMLp
	debug_out "Missed VM high linear address??? _LinPageUnLock"
	jmp	short LPULFail

LPULVMCur:
    ;
    ; If PageLUIgnoreV86P was set we delayed the pager type check.
    ;	now perform it along with other checks
    ;
	testmem LPULflags,PageLUIgnoreV86P ; Special stuff
	jz	short LPULNotSpec	; No
	testmem LPULflags,PageLockedIfDP ; Special stuff
	jz	short LPULNotSpec	; no
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Special stuff?
	jnz	short LPULNotSpec	; Yes, don't check pager type
	cmp	[PagerType],3		; Smart pager?
	je	DEBFAR LPULOK		; Yes, call is a NOP
LPULNotSpec:
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short LPULWrpst
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
LPULWrpst:
	sub	ecx,LPULnPages
	jc	LPULFail
	cmp	esi,ecx
IFDEF DEBUG
	jbe	short LPUL100
	debug_out "VM linear page range bad _LinPageUnLock"
LPUL100:
ENDIF
	ja	LPULFail
	mov	ecx,esi
	add	ecx,LPULnPages
	cmp	ecx,[MMGR_MinPgPage]
	jbe	LPULOK			; Whole lock region is < MMGR_MinPgPage
					;  that is global mem which is "fixed"
	cmp	esi,[MMGR_MinPgPage]
	jae	short LPULAbvFVMP
	mov	esi,[MMGR_MinPgPage]	; Part before MMGR_MinPgPage is fixed
LPULAbvFVMP:
	sub	ecx,esi 		; Adjusted count for unlock
	shl	esi,2			; 4 bytes per page in PT
	add	esi,[ebx.CB_PgTable_ptr] ; point to first PTE
	testmem LPULflags,PageLUIgnoreV86P
	jz	short LPULVMLoop
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jnz	short LPULVMLoop
	clrflag LPLflags, PageLUIgnoreV86P
LPULVMLoop:
	testmem LPLflags,PageLUIgnoreV86P
	jz	short LPULVMNoPLChk1
	mov	edx,esi
	sub	edx,[ebx.CB_PgTable_ptr]; Offset in PT
	shr	edx,2			; 4 Bytes per PTE, edx is Page #
	mov	eax,edx
	and	eax,0000001Fh		; Bit number in DWORD
	shr	edx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][edx*4],eax
	jnc	short LPULVMNoPLChk1
	add	esi,4
	jmp	LPULVMCont2		; Just ignore this page

LPULVMNoPLChk1:
	cld
	lodsd
	testreg eax,P_PRES
	jz	LPULVMCont2

	PhysAddrToFTEPtr eax

	jc	DEBFAR LPULVMCont2
IFDEF DEBUG
	testmem [eax.FTEFlags],PageFree
	jz	short LPUL105
	debug_out "Free FTE with valid back link in VM mem _LinPageUnLock"
LPUL105:
	cmp	eax,[MMGR_BusyFTE]
	je	short LPUL110
	testmem [eax.FTEPhysEntry],(P_PRES)
	jnz	short LPUL110
	debug_out "Not present FTE with valid back link in VM mem _LinPageUnLock"
LPUL110:
ENDIF
	cmp	eax,[MMGR_BusyFTE]
	je	short LPULVMCont
	testmem [eax.FTEFlags],(PageFixedPg+PageFree)
	jnz	short LPULVMCont
	cmp	[eax.FTELockCnt],0
IFDEF DEBUG
	jnz	short LPUL115
	debug_out "FTE #eax with 0 lock count in VM mem _LinPageUnLock"
LPUL115:
ENDIF
	jz	short LPULVMCont
	dec	[eax.FTELockCnt]
	jnz	short LPULVMCont
    ;
    ; Just unlocked page, check for clear of accessed bit, and flag update
    ;
	xchg	eax,edi
	push	eax
	call	LRULinkFTEMru		; Put on LRU list
	pop	eax
	xchg	eax,edi
	inc	[Unlock_Count]
	push	esi
	mov	esi,eax

	PageFTEtoPTEmap esi

	call	CheckNeverDirtyPOF

	pop	esi
LPULChkMrk:
	testmem LPULflags,PageMarkPageOut
	jz	short LPULVMCont
	testmem [esi-4], P_PRES
	jz	short LPULVMCont
	clrflag [esi-4], P_ACC
	setflag LPULflgs,LPULFlsh
LPULVMCont:
IFDEF DEBUG
	push	esi
	mov	esi,eax
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
LPULVMCont2:
	dec	ecx
	jnz	LPULVMLoop		; Too far for loop
	jmp	LPULOK

EndProc   _LinPageUnLock


;
; _PageCheckLinRange(HLinPgNum,nPages,flags)
;
;  Validate the specified linear address range
;
BeginProc _PageCheckLinRange,SERVICE

	enter	4,0

CLRHlPg 	equ   dword ptr [ebp+8]
CLRnPages	equ   dword ptr [ebp+12]
CLRflags	equ   dword ptr [ebp+16]

CLRnPagesRet	equ   dword ptr [ebp-4]

	push	esi
	push	edi
	push	ebx

	mov	eax,CLRnPages
	mov	CLRnPagesRet,eax

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	CLRflags,0
	jz	short CLR10
	debug_out "Non-zero flags _PageCheckLinRange"
CLR10:
ENDIF
    ;
    ; Validate nPages != 0
    ;
	cmp	CLRnPages,0
IFDEF DEBUG
	jnz	short CLR20
	debug_out "nPages == 0 _PageCheckLinRange"
CLR20:
ENDIF
	jz	CLRFail
    ;
    ; Validate Linear address
    ;
	mov	esi,CLRHlPg
	mov	ebx,[Cur_VM_Handle]	; Assume In VM memory of CUR_VM_Handle?
	cmp	esi,1024		; In VM memory of CUR_VM_Handle?
	jb	DEBFAR CLROK		; Yes, OK
	mov	ebx,[VMM_Base]		; Linear address to linear page number
	shr	ebx,12
	cmp	esi,ebx 		; Below system (is phys if so)
	jb	DEBFAR CLROK		; Ok.....
	mov	eax,[VMM_Size]
	add	eax,ebx 		; End of VMM
	cmp	esi,eax 		; In VMM Region?
	jb	DEBFAR CLROK		; Yes, is OK
CLRMMGRMap:
	mov	eax,[PageMgrMapPTESz]
	mov	ebx,[PageMgrMapBase]
	shr	ebx,12			; Linear address to linear page number
	add	eax,ebx
	cmp	esi,ebx
IFDEF DEBUG
	jae	short CLR40
	debug_out "Lin addr below Map region but not in VMM _PageCheckLinRange"
CLR40:
ENDIF
	jb	short CLRFail
	cmp	esi,eax
	jae	short CLROK		; VM at high linear address, OK
	add	esi,CLRnPages
	cmp	esi,eax
IFDEF DEBUG
	jbe	short CLR60
	debug_out "Range ends above Map region _LinPageLock"
CLR60:
ENDIF
	jbe	short CLRNoAdjust1
	sub	esi,eax
	sub	CLRnPagesRet,esi
CLRNoAdjust1:
	mov	edi,CLRHlPg
	shl	edi,12

	LmaptoPageFTE edi

	mov	ecx,CLRnPagesRet
	jecxz	CLRFail
CLRChkLp:
	testmem [edi.FTEFlags],(PageFree)
	jnz	short CLRTrim
	add	edi,SIZE PageFTE
	loop	CLRChkLp
CLROK:
	mov	eax,CLRnPagesRet
CLRDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

CLRTrim:
	sub	CLRnPagesRet,ecx
	jmp	short CLROK

CLRFail:
	xor	eax,eax
	jmp	short CLRDone

EndProc _PageCheckLinRange


;
;
; FTELockUnLock
;
; ENTRY:
;	edi -> start FTE to unlock/lock
;	ecx is FTE count to unlock/lock
;	eax = Flags (PageMarkPageOut)
;	edx == 0 unlock
;	edx != 0 lock
;
; EXIT:
;	Carry clear
;	    OK
;	Carry Set
;	    Error
;
; USES:
;	C standard
;
BeginProc FTELockUnLock,PUBLIC

	push	esi
	push	edi
	push	ebx
	and	eax,PageMarkPageOut
	push	eax		; Save flags at (TOS)

FTELUFlsh	EQU	10000000000000000000000000000000B

.erre FTELUFlsh NE PageMarkPageOut

	or	ecx,ecx
	jz	FTELUDone	; Carry clear if jump

	mov	ebx,ecx 	; Stash entry
	mov	esi,edi 	; Stash entry

FTELUChkLp:
	testmem [edi.FTEFlags],(PageFree)
	stc			; Error if either is set
	jnz	FTELUDone
	add	edi,SIZE PageFTE
	loop	FTELUChkLp

	mov	ecx,ebx
	mov	edi,esi

FTELUDoLp:
	testmem [edi.FTEFlags],(PageFixedPg)
	jnz	FTELUSkip		; Lock/unlock is ignored on these
	or	edx,edx
	jz	short FTELUUnlock
FTELULock:
	cmp	[edi.FTELockCnt],0
	jnz	short FTELUJustInc
	mov	eax,[Unlock_Count]
	sub	eax,MMGR_UNLOCK_RESERVE+1
	jc	FTELULockUndo
	testmem [edi.FTEPhysEntry],(P_PRES)
	jnz	short FTELUJustIncDec
	push	esi
	mov	esi,edi 		; FTE in esi for Alloc_Demand_Page
	mov	eax,PageLocked
	call	Alloc_Demand_Page
	pop	esi
	jc	FTELULockUndo
	setflag [edi.FTEPhysEntry],P_AVAIL
	inc	[edi.FTELockCnt]	; from 0 -> 1, Alloc_Demand_Page
					;  adjusted Unlock_Count for us
	mov	[MMGR_BusyFTE],0
	jmp	DEBFAR FTELUSkip

FTELUJustIncDec:
	dec	[Unlock_Count]
	push	edx
	call	LRUUnlinkFTE
	pop	edx
FTELUJustInc:
IFDEF DEBUG
	testmem [edi.FTEPhysEntry],(P_PRES)
	jnz	short FTELU05
	debug_out "Non-zero lock count on not present page FTELockUnLock"
FTELU05:
ENDIF
	inc	[edi.FTELockCnt]
	jmp	DEBFAR FTELUSkip

FTELUUnlock:
	cmp	[edi.FTELockCnt],0
IFDEF DEBUG
	jnz	short FTELU09
	debug_out "Doing Unlock on FTE #edi with 0 lock count FTELockUnLock"
FTELU09:
ENDIF
	jz	short FTELUSkip
IFDEF DEBUG
	testmem [edi.FTEPhysEntry],(P_PRES)
	jnz	short FTELU10
	debug_out "Non-zero lock count on not present page FTELockUnLock"
FTELU10:
ENDIF
	dec	[edi.FTELockCnt]
	jnz	short FTELUSkip
	inc	[Unlock_Count]
    ;
    ; Lock count went to 0, check for making a page candidate
    ;
	push	edx
	call	LRULinkFTEMru		; Put on LRU list
	pop	edx
	push	esi
	mov	eax,edi
	mov	esi,edi

	PageFTEtoPTEmap esi

	call	CheckNeverDirtyPOF

	testmem [esp],PageMarkPageOut		; Mark it?
	jz	short FTELUSkipP		; No
	testmem [esi], P_PRES
	jz	short FTELUSkipP
	clrflag [esi], P_ACC			; Clear the accessed bit
	setflag [esp+4],FTELUFlsh
FTELUSkipP:
	pop	esi
FTELUSkip:
IFDEF DEBUG
	push	esi
	mov	esi,edi
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
	add	edi,SIZE PageFTE
	dec	ecx
	jnz	FTELUDoLp	; Too far for loop
	clc
FTELUDone:
	pop	eax
	pushfd			; Save carry setting
	testreg eax,FTELUFlsh
	jz	short FTELUNoFlsh
	mov	eax, cr3	; Changed some accessed bits, FLUSH the TLB
	mov	cr3, eax
FTELUNoFlsh:
	popfd			; Recover carry setting
	pop	ebx
	pop	edi
	pop	esi
	ret

FTELULockUndo:
    ;
    ; esi is start FTE, edi is where we stopped, undo the locks we did
    ;	up to, but not including, edi
    ;
	mov	ecx,edi
	sub	ecx,esi
	jbe	short FTELULFail ; Nothing to undo

	SztoPageFTEIndex ecx	; Convert to count of FTEs

	mov	edi,esi 	; start back in edi
	xor	edx,edx 	; unlock
	pop	eax		; Recover flags
	push	eax
	call	FTELockUnLock
FTELULFail:
	stc
	jmp	short FTELUDone

EndProc FTELockUnLock

VMM_CODE_ENDS

VMM_ICODE_SEG

VMM_ICODE_ENDS

END
