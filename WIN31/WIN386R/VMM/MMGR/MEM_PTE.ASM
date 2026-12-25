	TITLE	Win386 Page Memory Manager PAGE table routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_PTE.ASM - Page Memory Manager PAGE table routines
;
;   Version:  0.00
;
;   Date:     5/27/88
;
;   Author:   ARR
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   04/21/88  0.00
;
.lfcond 				; list false conditionals
.386p

	include VMMSYS.inc
	include opttest.inc
	include debug.inc
	include pagemmgr.inc

VMM_DATA_SEG

Extrn First_VM_Page:dword	; page # for VM's first "free" linear page
Extrn Unlock_Count:dword	; Number of unlocked phys pages in system

Extrn PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn SzPhysToFTE:dword 	; Size of PhysToFTEMapPtr array
Extrn PageFTE_Base:dword	; Linear address of PageFTE array
Extrn EndFTEs:dword		; Linear address of end of PageFTE array
Extrn PageMgrMapBase:dword	; Linear address of Map region
Extrn PageMgrMapPTEOff:dword	; Linear address of start of PTE for map region
Extrn PageMgrMapPTESz:dword	; Size of map region in 4k pages
Extrn PagerType:byte		; Flag about pager type
Extrn PageLMapBase:dword	; Start of non-heap linear mapping area
Extrn PageLMapPTESz:dword	; Size of non-heap linear mapping area
Extrn PageLMapFTEBase:dword	; Linear address first FTE for Map region
Extrn PageLMapPTEOff:dword	; Offset of PT for map region
Extrn MMgrInited:byte		; Flag for completion of init
Extrn SzPageFTE:dword		; Variable that contains SIZE PageFTE
Extrn MMGR_InitComplete:byte	; Flag about init pages being released
Extrn PhysToFTEMapPtrEnd:dword	; End of PhysToFTEMapPtr
Extrn MMGR_BusyFTE:dword	; Busy FTE addr

VMM_DATA_ENDS

VMM_CODE_SEG

Extrn	PutOnFreeSort:near
Extrn	LRUFTEMru:near
Extrn	LRUFTELru:near
Extrn	LRULinkFTEMru:near
Extrn	LRUUnlinkFTE:near

IFDEF DEBUG
Extrn	PF_ValidateHookPage:near
Extrn	Debug_UpdateFTEDisp:near
Extrn	Debug_UpdateFTEDisp0:near
Extrn	Debug_UpdateFTEDisp9:near
Extrn	SchedPageOut:near
ENDIF

Extrn	TransferV86PageBits:near
Extrn	MakeV86MapsRELOCK:near


;
; _CopyPageTable(VMLinPgNum,nPages,PageBuf,flags)
;
;  Copy a piece of page table
;
;
BeginProc _CopyPageTable,SERVICE
	enter	4,0

CPTLPg	  equ	dword ptr [ebp+8]
CPTnPages equ	dword ptr [ebp+12]
CPTBuf	  equ	dword ptr [ebp+16]
CPTflags  equ	dword ptr [ebp+20]

CPTReturn equ	dword ptr [ebp-4]

	push	esi
	push	edi
	push	ebx

	mov	CPTReturn,0FFFFFFFFh

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	CPTflags,0
	jz	short CPT10
	debug_out "Non-zero flags _CopyPageTable"
CPT10:
ENDIF

	mov	eax,CPTnPages
	or	eax,eax
IFDEF DEBUG
	jnz	short CPT50
	debug_out "0 count _CopyPageTable"
CPT50:
ENDIF
	jz	CPTDone
	mov	esi,CPTLPg
	cmp	esi,0FFFFFh
IFDEF DEBUG
	jbe	short CPT60
	debug_out "Lin page #esi > 0FFFFFh _CopyPageTable"
CPT60:
ENDIF
	ja	CPTFail
	mov	edx,esi
	add	edx,eax
	cmp	edx,MAX_PSBL_PHYS_PG_CNT
IFDEF DEBUG
	jbe	short CPT70
	debug_out "#eax pages starting at #esi > MAX_PSBL_PHYS_PG_CNT _CopyPageTable"
CPT70:
ENDIF
	ja	short CPTFail

	mov	edi,CPTBuf
	mov	ebx,cr3
	and	ebx,0FFFFF000h		; Paranoia
	add	ebx,[PhysLinearBase]
	mov	edx,esi
	shr	edx,10			; /1024 pages per PD entry
	shl	edx,2			; X 4 bytes per PD entry
	add	ebx,edx 		; point to first PD entry
	and	esi,3FFh		; Starting Page #
CPTLp:
	mov	ecx,1024		; Number of pages per PD entry
	sub	ecx,esi 		; Number of pages left in this page
	sub	eax,ecx 		; Compute amount left
	jae	short CPTDoCpy		; Do complete rest of page
	add	eax,ecx 		; Undo sub
	xor	ecx,ecx 		; No pages left to copy
	xchg	eax,ecx 		; This many to do on last PD
CPTDoCpy:
	shl	esi,2			; X 4 bytes per PTE
	mov	edx,dword ptr [ebx]	; Get PD entry
	testreg edx,P_PRES
	jz	short CPTNoPD
	and	edx,0FFFFF000h
	add	edx,[PhysLinearBase]
	add	esi,edx
	cld
	rep	movsd
CPTCont:
	or	eax,eax
	jz	short CPTDone
	xor	esi,esi 		; Start at page 0 in next PD entry
	add	ebx,4			; Next PD entry
	jmp	short CPTLp

CPTNoPD:
	mov	CPTReturn,0
	xor	edx,edx
	xchg	eax,edx
	cld
	rep	stosd
	xchg	eax,edx
	jmp	short CPTCont

CPTDone:
	mov	eax,CPTReturn
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

CPTFail:
	mov	CPTReturn,0
	jmp	short CPTDone

EndProc   _CopyPageTable


;
; _ModifyPageBits(VMHandle,VMLinPgNum,nPages,bitAND,bitOR,pType,flags)
;
;  Change page table info for VM pages
;
;
BeginProc _ModifyPageBits,SERVICE
	enter	4,0

MPBVMHand equ	dword ptr [ebp+8]
MPBLPg	  equ	dword ptr [ebp+12]
MPBnPages equ	dword ptr [ebp+16]
MPBbitAND equ	dword ptr [ebp+20]
MPBbitOR  equ	dword ptr [ebp+24]
MPBpType  equ	dword ptr [ebp+28]
MPBflags  equ	dword ptr [ebp+32]

MPBXflags equ	dword ptr [ebp-4]

MPBXCLRP  equ	00000000000000000000000000000001B

	push	esi
	push	edi
	push	ebx

;;;;
;;;; This routine must not do a Begin_Critical_Section like most of the other
;;;; MMGR routines do. The reason is the VDDs. The VDDs expect and require that
;;;; _ModifyPageBits and _PhysIntoV86 be callable when the current VM does not
;;;; own the critical section. Be very careful what you do in here or you will
;;;; go into hell.
;;;;

	mov	MPBXflags,0		; Init frame var

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	MPBflags,0
	jz	short MPB10
	debug_out "Non-zero flags _ModifyPageBits"
MPB10:
ENDIF
    ;
    ; Validate BitOR
    ;
	mov	ebx,NOT(P_WRITE+P_USER)
	test	MPBbitOR,ebx
IFDEF DEBUG
	jz	short MPB20
	debug_out "bitOR has illegal bits set _ModifyPageBits"
MPB20:
ENDIF
	jnz	MPBFail
    ;
    ; Validate BitAND
    ;
	mov	eax,MPBbitAND
	mov	ebx,NOT(P_PRES+P_WRITE+P_USER)
	and	eax,ebx
	cmp	eax,ebx
IFDEF DEBUG
	jz	short MPB30
	debug_out "bitAND has illegal bits clear _ModifyPageBits"
MPB30:
ENDIF
	jnz	MPBFail

	mov	ebx,MPBVMHand

	Assert_VM_Handle ebx
    ;
    ; Validate linear address
    ;
	mov	esi,MPBLPg
	mov	ecx,esi
	cmp	ecx,[First_VM_Page]	; In range?
	jb	MPBFail1		; No, gag

	add	ecx,MPBnPages
	cmp	ecx,NOWRAP_MAX_V86_PAGE ; In range?
	ja	MPBFail1		; No, gag

IFDEF DEBUG
	cmp	MPBpType,PG_HOOKED
	jne	short MPB40
;
; Validate that HOOK page fault handlers are registered for the pages
;
	mov	ecx,MPBnPages
	jecxz	short MPB40
	mov	eax,esi
MPB33:
	call	PF_ValidateHookPage
	jc	short MPB35
	inc	eax
	loop	MPB33
	jmp	short MPB40

MPB35:
	debug_out "_ModifyPageBits Setting PG_HOOKED on non hooked page #eax"
MPB40:
ENDIF

	shl	esi,2			; 4 bytes per page in Page Table
	add	esi,[ebx.CB_PgTable_ptr]; ESI = linear addr of first PTE
	mov	edi,esi
	mov	ecx,MPBnPages
IFDEF DEBUG
	or	ecx,ecx
	jnz	short MPB50
	debug_out "0 count _ModifyPageBits"
	jmp	MPBOK
MPB50:
ELSE
	jecxz	short MPBOK
ENDIF
    ;
    ; Validate MPBpType parameter. If clearing P_PRES, P_WRITE or P_USER,
    ;	it must be PG_HOOKED.
    ;
    ; Also set MPBXCLRP if clearing P_PRES,
    ;
	mov	edx,MPBbitOR
	mov	ebx,MPBbitAND
	testreg ebx,P_PRES
	jnz	short MPBChkWrite	; Not clearing P_PRES
	setflag MPBXflags,MPBXCLRP	; Clearing P_PRES
MPBChkHook:
	cmp	MPBpType,PG_HOOKED
	jne	MPBFail2
	jmp	short MPBPtOK

MPBChkWrite:
	testreg ebx,P_WRITE
	jnz	short MPBChkUser	; Not clearing P_WRITE
	testreg edx,P_WRITE
;
; 3.00 Version of 386Max clears WRITE bit on non-PG_HOOKED pages
;
;;;;	    jz	    short MPBChkHook	    ; Are clearing P_WRITE
IFDEF DEBUG
	cmp	MPBpType,PG_HOOKED
	je	short MPBChkUser
	trace_out "WARNING: Clearing P_WRITE on non-PG_HOOKED page _ModifyPageBits"
	debug_out "    Please fix your code to use HOOKED pages to catch writers!!!"
ENDIF
MPBChkUser:
	testreg ebx,P_USER
	jnz	short MPBChkType	; Not clearing P_USER
	testreg edx,P_USER
	jz	short MPBChkHook	; Are clearing P_USER
MPBChkType:
	cmp	MPBpType,PG_HOOKED
	je	short MPBPtOK
	cmp	MPBpType,PG_IGNORE
	jne	MPBFail2
MPBPtOK:
	and	ebx,NOT(P_ACC+P_DIRTY)	; Turn off ACC and dirty
	cmp	MPBpType,PG_IGNORE	; Change type?
	je	short MPBLoop		; No, leave type alone
	and	ebx,NOT PG_TYPE 	; Mask out current type
	or	edx,PgT_HOOKED		; Know type is PG_HOOKED
					;  (Know these bits are 0 in bitOR)
MPBLoop:
	cld
	lodsd
	testmem MPBXflags,MPBXCLRP	; Clearing P_PRES?
	jz	short MPBTransBits	; No
	push	ebx
	mov	ebx,MPBVMHand
	call	UnmapPage
	pop	ebx
MPBNoFixup:
	and	eax,ebx
	or	eax,edx
	stosd
	loop	MPBLoop

	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  disappear, and ACC, DIRTY changes take

MPBOK:
	xor	eax,eax
	dec	eax
MPBDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

MPBTransBits:
	testreg eax,P_PRES		; Page was present?
	jz	short MPBNoFixup	; No
    ;
    ; Transfer ACC and DIRTY bits up to high linear mapping
    ;
	push	eax
	push	esi
	mov	esi,eax
	and	eax,P_ACC+P_DIRTY	; Isolate dirty and accessed bits
	jz	DEBFAR MPBNoBits	; No bits to transfer

	PhysAddrToFTEPtr esi

	jc	short MPBNoBits
	push	edi
	mov	edi,esi

	PageFTEtoPTEmap edi

	or	dword ptr [edi],eax	; Transfer dirty and accessed bits
	pop	edi
	test	al,P_ACC
	jz	short MBPNoAcc
	testmem [esi.FTEFlags],(PageFree+PageFixedPg)
	jnz	short MBPNoAcc
	cmp	[esi.FTELockCnt],0
	jne	short MBPNoAcc
	push	edx
IFDEF DEBUG
	push	eax
ENDIF
	xchg	esi,edi
	call	LRUFTEMru
	xchg	esi,edi
IFDEF DEBUG
	pop	eax
ENDIF
	pop	edx
MBPNoAcc:
IFDEF DEBUG
	test	al,P_ACC
	jz	short MBPUPDx
	call	Debug_UpdateFTEDisp9
	jmp	short MBPUPDz
MBPUPDx:
	call	Debug_UpdateFTEDisp
MBPUPDz:
ENDIF
MPBNoBits:
	pop	esi
	pop	eax
	jmp	MPBNoFixup

MPBFail2:
IFDEF DEBUG
	debug_out "_ModifyPageBits pType parameter bad"
	jmp	short MPBFail
ENDIF
MPBFail1:
	debug_out "_ModifyPageBits Out of bounds range, end page #ecx"
MPBFail:
	xor	eax,eax
	jmp	MPBDone

EndProc   _ModifyPageBits

;
;
; PageDiscardPages(HLinPgNum,VMHandle,nPages,Flags)
;
;
BeginProc _PageDiscardPages, SERVICE

	enter	0,0

MDPLPg	  equ	dword ptr [ebp+8]
MDPVMHnd  equ	dword ptr [ebp+12]
MDPnPages equ	dword ptr [ebp+16]
MDPflags  equ	dword ptr [ebp+20]

	push	esi
	push	edi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short MDPSkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

MDPSkipCrit:
IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	MDPflags,(NOT(PageDiscard+PageZeroInit))
	jz	short MDP10
	debug_out "Bad flags _PageDiscardPages"
MDP10:
	testmem MDPflags,PageZeroInit
	jz	short MDP15
	testmem MDPflags,PageDiscard
	jnz	short MDP15
	debug_out "Bad flags PageZeroInit set, PageDiscard clear _PageDiscardPages"
MDP15:
ENDIF
    ;
    ; Validate Linear page range
    ;
	mov	esi,MDPLPg
	mov	edi,esi
	mov	ecx,MDPnPages
	or	ecx,ecx
IFDEF DEBUG
	jnz	short MDP20
	debug_out "0 count _PageDiscardPages"
MDP20:
ENDIF
	jz	short MDPOK
	add	edi,ecx
	jc	short MDPFail
	shl	esi,12			; Page #s to Lin addrs
	shl	edi,12
	mov	edx,[PageLMapBase]	; Start lin addr of map region
	mov	eax,[PageLMapPTESz]
	shl	eax,12
	add	eax,edx 		; End lin addr of map region
	cmp	esi,edx
	jb	short MDPChkVM
	cmp	edi,eax
	ja	short MDPChkVM
	mov	esi,edi
	sub	esi,4096		; Last page of region

	LmaptoPageFTE esi

	mov	edi,esi

	PageFTEtoPTEmap edi

MDPDiscardLp:
	call	MDPDiscardFTE
	sub	esi,SIZE PageFTE	; Next FTE
	sub	edi,4			; Next PTE
	loop	MDPDiscardLp
MDPOKFlsh:
	mov	eax,cr3 		; Flush the TLB and make the pages
	mov	cr3,eax 		;  disappear and P_ACC changes take
MDPOK:
	xor	eax,eax
	dec	eax
MDPDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short MDPSkipCritL	; No

	VMMCall End_Critical_Section

MDPSkipCritL:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

MDPFail:
	debug_out "Bad page range #esi - #edi _PageDiscardPages"
MDPFail2:
	xor	eax,eax
	jmp	short MDPDone

MDPChkVM:
	mov	ebx, MDPVMHnd
	cmp	esi,(WRAP_MAX_V86_PAGE SHL 12)
IFDEF DEBUG
	jae	short MDPD20
	pushfd

	Assert_Cur_VM_Handle  ebx

	popfd
MDPD20:
ENDIF
	jb	short MDPLowVM

	Assert_VM_Handle  ebx

	sub	esi,[ebx.CB_High_Linear]
	jc	short MDPFail
	sub	edi,[ebx.CB_High_Linear]
	jc	short MDPFail
MDPLowVM:
	cmp	esi,(NOWRAP_MAX_V86_PAGE SHL 12)
	jae	short MDPFail
	cmp	edi,(NOWRAP_MAX_V86_PAGE SHL 12)
	ja	short MDPFail
	shr	esi,12			; VM Lin page #
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
IFDEF DEBUG
	jnz	short MDPD50
	debug_out "VM discard in VM which is not VMStat_PageableV86 _PageDiscardPages"
MDPD50:
ENDIF
	jz	short MDPFail2
    ;
    ; Check that all of the discard pages are PageableV86
    ;
	mov	edi,esi
	mov	eax,esi
	and	eax,0000001Fh		; Bit index of first page
	shr	edi,5			; DWORD index of first page
	mov	ecx,MDPnPages
MDPChkVMLp:
	bt	[ebx.CB_V86PgbleArr][edi*4],eax
IFDEF DEBUG
	jc	short MDPD60
	pushfd
	shl	edi,5
	add	edi,eax
	debug_out "VM discard range is not VMStat_PageableV86 page #edi _PageDiscardPages"
	popfd
MDPD60:
ENDIF
	jnc	MDPFail2
	inc	eax
	cmp	eax,32
	jb	short MDPNInc
	inc	edi			; Next dword
	xor	eax,eax 		; Bit 0
MDPNInc:
	loop	MDPChkVMLp
	mov	ecx,MDPnPages
	add	esi,ecx
	dec	esi			; Last page of region
	shl	esi,2			; 4 bytes per PTE
	add	esi,[ebx.CB_PgTable_ptr] ; point to first PTE
MDPVMDiscLp:
	std				; Go backwards
	lodsd
	cld
	testreg eax,P_PRES
	jnz	short MDPVMPresP
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_RELOCK
	jne	DEBFAR MDPVMSkipP		; Just ignore probably not present NUL
	shr	eax,12
	add	eax,[PageFTE_Base]
IFDEF DEBUG
	Assert_PFT_Entry eax
	jnc	short MDP211
	debug_out "Something wrong FTE #eax in PG_RELOCK page _PageDiscardPages"
MDP211:
ENDIF
	jmp	short MDPVMDiscP

MDPVMPresP:
    ;
    ; In this case also twiddle the bits in the LOW V86 address PTE
    ;
	mov	dl,NOT P_ACC
	testmem MDPflags,PageDiscard		; Full discard?
	jz	short MDPNoDiscX		; No, clearing ACC is all that's
						;    needed
	and	dl,NOT P_DIRTY			; YES, also discard DIRTY
MDPNoDiscX:
    ;
    ; The following is done "again" in MDPDiscardFTE. Here this handles the
    ;	case where the PTE is not known (PhysAddrToFTEPtr returns carry)
    ;
	mov	dh,byte ptr [esi+4]
	and	byte ptr [esi+4],dl

	PhysAddrToFTEPtr eax

	jc	short MDPVMSkipP
MDPVMDiscP:
	push	esi
	mov	esi,eax
	mov	edi,eax

	PageFTEtoPTEmap edi

	call	MDPDiscardFTE

	pop	esi
MDPVMSkipP:
	dec	ecx
	jnz	MDPVMDiscLp
	jmp	MDPOKFlsh

EndProc _PageDiscardPages

;**
;
; MDPDiscardFTE
;
; ENTRY:
;	ESI -> FTE to discard
;	EDI -> PTE for ESI
;	EBP -> _PageDiscardPages stack frame
;
; EXIT:
;	None
;
; USES:
;	FLAGS,EAX,EBX,EDX
;
BeginProc MDPDiscardFTE

IFDEF DEBUG
	Assert_PFT_Entry esi
	jnc	short MDP40
	debug_out "Something wrong FTE #esi MDPDiscardFTE"
MDP40:
ENDIF
	testmem [esi.FTEFlags],(PageFree+PageFixedPg)
IFDEF DEBUG
	jz	short MDP30
	debug_out "Possible Bad region, FTE #ESI is PageFree, PageFixedPg NDPDiscardFTE"
MDP30:
ENDIF
	jnz	short MDPDiscardSkip
	cmp	[esi.FTELockCnt],0
	jne	short MDPDiscardSkip
	testmem [esi.FTEPhysEntry],P_PRES
	jz	short MDPNoLRU
	clrflag [edi], P_ACC
	testmem MDPflags,PageDiscard		; Full discard?
	jz	short MDPCheckFTEMark		; No
	clrflag [edi], P_DIRTY			; YES, also discard DIRTY
MDPCheckFTEMark:
	testmem [edi], P_DIRTY			; If page is dirty just leave
	jnz	short MDPNoLRU			;   it where it is on LRU list
	xchg	esi,edi
	call	LRUFTELru			; Move it to LRU position
	xchg	esi,edi
MDPNoLRU:
	testmem MDPflags,PageDiscard		; Full discard?
	jz	short MDPDiscardSkipA		; No, clearing ACC is all that's
						;   needed
	setflag [esi.FTEFlags],PageFirstIn
	clrflag [esi.FTEFlags], PageBeenDrty
	testmem MDPflags,PageZeroInit
	jz	short MDPDiscardSkipA
	setflag [esi.FTEFlags],PageZrSwpIn
MDPDiscardSkipA:
IFDEF DEBUG
	call	Debug_UpdateFTEDisp0
ENDIF
MDPDiscardSkip:
	ret

EndProc MDPDiscardFTE


;
; Page is being unmapped from VM, adjust lock counts etc.
;
; If page is not present and is PGT_RELOCK then all that needs doing is
; to take the page off the FTEV86MapList in its associated PageFTE entry.
;
; ENTRY:
;	EBX is VM Handle associated
;	EAX is phys address of page being unmapped
;	    NOTE: MUST INCLUDE ALL LOW INFO BITS!!!!!
;	ESI-4 -> PTE that contained EAX in EBXs Page table.
; EXIT:
;	None
;
; USES: Flags
;
BeginProc UnmapPage,PUBLIC

	push	eax
	push	edi
	push	esi

	Assert_VM_Handle ebx

	mov	esi,eax
	testreg eax,P_PRES
	jz	UMPChkRelock
	and	eax,P_ACC + P_DIRTY	; Isolate dirty and accessed bits

	PhysAddrToFTEPtr esi

	jc	UMPDone

	mov	edi,esi

	PageFTEtoPTEmap edi

	or	dword ptr [edi],eax	; Transfer dirty and accessed bits
IFDEF DEBUG
	testmem [esi.FTEFlags],PageFree
	jz	short UMP10
	debug_out "Mapped VM page is FREE!!! UnmapPage"
UMP10:
	testmem [esi.FTEFlags],(PageFixedPg)
	jnz	short UMP15
	cmp	[PagerType],0
	jne	short UMP15
	debug_out "UnmapPage with PagerType == 0???"
UMP15:
	cmp	[PagerType],3		; Smart Pager?
	je	short UMP20		; Yes, don't check present
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jnz	short UMP20
	testmem [esi.FTEPhysEntry],P_PRES
	jnz	short UMP20
	cmp	esi,[MMGR_BusyFTE]
	je	short UMP20
	debug_out "Mapped VM page FTE is not present UnmapPage"
UMP20:
ENDIF
	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	DEBFAR UMPUnLink
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jz	DEBFAR UMPUnLink
	testmem [esi.FTEFlags],(PageFixedPg)
	jnz	UMPDone
	cmp	esi,[MMGR_BusyFTE]
	je	UMPDone
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Pager type irrelevant?
	jnz	short UMPSkipTypeChk	; Yes
	cmp	[PagerType],3		; Smart Pager?
	je	short UMPUnLink 	; Yes, No unlock
UMPSkipTypeChk:
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jz	short UMPNotPg
	mov	eax,dword ptr [esp]
	sub	eax,4
	sub	eax,[ebx.CB_PgTable_ptr]
	shr	eax,2			; Page number of page
	mov	edi,eax
	and	eax,0000001Fh		; Bit index of page
	shr	edi,5			; DWORD index of page
	bt	[ebx.CB_V86PgbleArr][edi*4],eax
	jc	short UMPUnLink 	; No unlock
UMPNotPg:
	cmp	[esi.FTELockCnt],0
IFDEF DEBUG
	jnz	short UMP30
	debug_out "Mapped VM page is not locked UnmapPage"
UMP30:
ENDIF
	jz	short UMPUnLink
	dec	[esi.FTELockCnt]
	jnz	short UMPUnLnkA
	inc	[Unlock_Count]		; Page is now unlocked
	push	edx
	xchg	esi,edi
	call	LRULinkFTEMru		; Put on LRU list
	xchg	esi,edi
	pop	edx
UMPUnLnkA:
IFDEF DEBUG
	call	Debug_UpdateFTEDisp
ENDIF
UMPUnLink:
	cmp	esi,[MMGR_BusyFTE]
	je	DEBFAR UMPDone
	testmem [esi.FTEFlags],(PageFree+PageFixedPg)
	jnz	DEBFAR UMPDone
	mov	edi,dword ptr [esp]	; PTE ptr for page
;;;;	    sub     edi,4
;;;;	    add     edi,V86MAPALIASBASE * 4
;;;; Combine above instructions
	add	edi,(V86MAPALIASBASE * 4) - 4
IFDEF DEBUG
	ValidateAliasPtr edi
	jnc	short UMPD90
	debug_out "Computed search for link #EDI is not an alias ptr UnmapPage"
UMPD90:
	push	ecx
	testmem [esi.FTEFlags],PageV86Maped
	jnz	short UMPD100
	debug_out "FTE #ESI for link scan is not PageV86Maped UnmapPage"
UMPD100:
	mov	ecx,0000FFFFh
ENDIF
	mov	eax,[esi.FTEV86MapList]
IFDEF DEBUG
	or	eax,eax
	jnz	short UMPD110
	debug_out "FTEV86MapList is NUL for FTE #ESI UnmapPage"
UMPD110:
ENDIF
UMPScanLp:
	or	eax,eax
IFDEF DEBUG
	jnz	short UMPD120
	debug_out "Hit end of FTEV86MapList for FTE #ESI didn't find map #EDI UnmapPage"
UMPD120:
ENDIF
	jz	DEBFAR UMPDoneP
IFDEF DEBUG
	ValidateAliasPtr eax
	jnc	short UMPD130
	debug_out "Alias ptr #EAX in FTEV86MapList for FTE #ESI is invalid UnmapPage"
UMPD130:
ENDIF
	cmp	edi,eax
	je	short UMPNewHd
	cmp	edi,dword ptr [eax]
	je	short UMPUnlnkHere
	mov	eax,dword ptr [eax]
IFDEF DEBUG
	loop	UMPScanLp
	debug_out "FTEV86MapList for FTE #ESI has circular link UnmapPage"
ENDIF
	jmp	UMPScanLp

UMPUnlnkHere:
	push	edi
	mov	edi,dword ptr [edi]
	mov	dword ptr [eax],edi
	pop	edi
	jmp	short UMPDnZrAl

UMPNewHd:
IFDEF DEBUG
	cmp	edi,[esi.FTEV86MapList]
	je	short UMPD40
	debug_out "Expected FTEV86MapList head, but it isn't FTE #ESI scan #EDI UnmapPage"
UMPD40:
ENDIF
	mov	eax,dword ptr [eax]
	mov	[esi.FTEV86MapList],eax
	or	eax,eax 		; Just set V86 map list to 0?
	jnz	short UMPDnZrAl 	; No
	clrflag [esi.FTEFlags], PageV86Maped ; Is no longer V86 mapped
UMPDnZrAl:
	mov	dword ptr [edi],0
    ;
    ; If this page is now unlocked and has never been dirty, make it not
    ;	present and place it on the free list.
    ;
	mov	eax,esi

	PageFTEtoPTEmap esi

	call	CheckNeverDirtyPOF

UMPDoneP:
IFDEF DEBUG
	pop	ecx
ENDIF
UMPDone:
	pop	esi
	pop	edi
	pop	eax
	ret

UMPChkRelock:
	and	eax,PG_TYPE
	cmp	eax,PgT_RELOCK
	jne	short UMPDone
	shr	esi,12
	add	esi,[PageFTE_Base]
IFDEF DEBUG
	Assert_PFT_Entry esi
	jnc	short UMP311
	debug_out "Something wrong 2 FTE #esi in PG_RELOCK page UnmapPage"
UMP311:
ENDIF
	jmp	UMPUnLink

EndProc   UnmapPage

;**
;
; CheckNeverDirtyPOF - Check if just unlocked page is never dirty
;
;   If the page is never dirty it is put on the free list. This
;	makes it a PRIME candidate for page in candidate selection.
;
; ENTRY:
;	EAX = FTE to evaluate
;		NOTE that it is assumed this FTE is valid to test
;		     isn't MMGR_BusyFTE PageFree PageFixedPg
;	ESI -> Main MMGR PTE for the EAX FTE
;
; EXIT:
;	If approp, EAX FTE made free, low V86 mappings changed to PG_RELOCK
;	    and assoc phys page put on free list. This routine will flush
;	    the TLB if it is required.
;
; USES:
;	FLAGS
;
BeginProc CheckNeverDirtyPOF, PUBLIC

IFDEF DEBUG
	Assert_PFT_Entry eax
	jnc	short CNDD10
	debug_out "Entry FTE #EAX is invalid CheckNeverDirtyPOF"
CNDD10:
	cmp	eax,[MMGR_BusyFTE]
	je	short CNDD14
	testmem [eax.FTEFlags],(PageFree+PageFixedPg)
	jz	short CNDD15
CNDD14:
	debug_out "Entry FTE #EAX is Busy Free or Fixed CheckNeverDirtyPOF"
CNDD15:
	push	esi
	mov	esi,eax

	PageFTEtoPTEmap esi
	cmp	esi,dword ptr [esp]
	je	short CNDD20
	debug_out "Entry PTE is not correct for FTE #EAX CheckNeverDirtyPOF"
CNDD20:
	pop	esi
ENDIF
	cmp	[eax.FTELockCnt],0
	jne	short CNDDone
	testmem [eax.FTEPhysEntry],P_PRES
	jz	short CNDDone
	pushad
	push	0			; TLB flush flag
	mov	edi,eax
	mov	ebx,esi
	xor	eax,eax
	or	al,00000001b		; Set bit 0, do not flush TLB

	call	TransferV86PageBits

	or	byte ptr [esp],al	; Transfer TLB flush info from transfer
	testmem [ebx],P_DIRTY
	jz	short CNDIsCln
	setflag [edi.FTEFlags], PageBeenDrty
	jmp	short CNDDoneP

CNDIsCln:
	testmem [edi.FTEFlags], PageBeenDrty
	jnz	short CNDDoneP		; Page has been dirty before
	call	LRUUnlinkFTE		; Take off LRU list
	xor	eax,eax
	inc	eax			; Set low bit, do not flush TLB

	call	MakeV86MapsRELOCK

	or	byte ptr [esp],al	; Transfer TLB flush info from RELOCK make
	clrflag [ebx], P_PRES
	mov	eax,[edi.FTEPhysEntry]
	and	eax,0FFFFF000h
	and	[edi.FTEPhysEntry],00000FFEh
	xchg	eax,edi 		; edi = phys addr for PutOnFreeSort
	xor	edx,edx
	inc	edx			; Page is not locked
	call	PutOnFreeSort
	xchg	eax,edi
	or	byte ptr [esp],00000010B ; Set TLB flush
CNDDoneP:
	pop	eax
	test	al,00000010B
	jz	short CNDNoFlsh
	mov	eax,cr3 		; Flush the TLB and make the pages
	mov	cr3,eax 		;  disappear, update bits
IFDEF DEBUG
	push	esi
	mov	esi,edi
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
CNDNoFlsh:
	popad
CNDDone:
	ret

EndProc CheckNeverDirtyPOF

;
;
; PageResetHandlePAddr(hMem,PgOff,nPages,PhysPgNum,Flags)
;
;
BeginProc _PageResetHandlePAddr, SERVICE

	enter	8,0

PRHPhMem      equ   dword ptr [ebp+8]
PRHPpOff      equ   dword ptr [ebp+12]
PRHPnPages    equ   dword ptr [ebp+16]
PRHPpPg       equ   dword ptr [ebp+20]
PRHPflags     equ   dword ptr [ebp+24]

PRHPFTEbs     equ   dword ptr [ebp-4]
PRHPHandSz    equ   dword ptr [ebp-8]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	PRHPflags,0
	je	short PRHP10
	debug_out "Non zero flags _PageResetHandlePaddr"
PRHP10:
ENDIF
    ;
    ; Validate handle
    ;
	mov	esi,PRHPhMem

	cmp	esi,[NulPageHandle]
IFDEF DEBUG
	jne	short PRHP11
	debug_out "Invalid handle #esi (is the NUL handle) _PageResetHandlePaddr"
PRHP11:
ENDIF
	je	PRHPFail

	Assert_Mem_Handle esi
IFDEF DEBUG
	jnc	short PRHP13
	debug_out "Invalid handle #esi _PageResetHandlePaddr"
PRHP13:
ENDIF
	jc	PRHPFail
	mov	eax,[esi.HandSize4k]
	or	eax,eax
	jz	PRHPFail

	mov	PRHPHandSz,eax
    ;
    ; Check that we aren't running off the end of the handle
    ;
	mov	edi,[esi.HandFTEPtr]
	mov	PRHPFTEbs,edi		 ; Assume skip = 0

	mov	ecx,PRHPpOff
	jecxz	short PRHPNoSkp

	cmp	ecx,PRHPHandSz
IFDEF DEBUG
	jb	short PRHP15
	debug_out "Bad offset argument _PageResetHandlePaddr"
PRHP15:
ENDIF
	jae	PRHPFail

	PageFTEIndextoSz ecx

	add	edi,ecx

	mov	PRHPFTEbs,edi		 ; change starts at this FTE
PRHPNoSkp:
	mov	ecx,PRHPnPages
	add	ecx,PRHPpOff

	cmp	ecx,PRHPHandSz
IFDEF DEBUG
	jbe	short PRHP20
	debug_out "Bad nPages argument _PageResetHandlePaddr"
PRHP20:
ENDIF
	ja	PRHPFail

	mov	ecx,PRHPnPages
IFDEF DEBUG
	or	ecx,ecx
	jnz	short PRHP40
	debug_out "0 nPages _PageResetHandlePaddr"
PRHP40:
ENDIF
	or	ecx,ecx
	jz	PRHPOK
    ;
    ; Check that the specified Phys addrs are ones which are currently unknown
    ;	to MMGR
    ;
	mov	edi,PRHPpPg
	cmp	edi,[SzPhysToFTE]
IFDEF DEBUG
	jb	short PRHP50
	debug_out "Start phys page #EDI is out of range for PhysToFTEMap _PageResetHandlePaddr"
PRHP50:
ENDIF
	jae	PRHPFail
	add	ecx,edi
	cmp	ecx,[SzPhysToFTE]
IFDEF DEBUG
	jbe	short PRHP60
	debug_out "End phys page #ECX is out of range for PhysToFTEMap _PageResetHandlePaddr"
PRHP60:
ENDIF
	ja	PRHPFail
	mov	ecx,PRHPnPages
PRHPChkPhys:
	mov	eax,edi
	shl	eax,12

	PhysAddrToFTEPtr eax

IFDEF DEBUG
	jc	short PRHP70
	debug_out "Phys page #EDI is already known to MMGR _PageResetHandlePaddr"
PRHP70:
ENDIF
	jnc	PRHPFail
	inc	edi
	loop	PRHPChkPhys
    ;
    ; Reset the phys addrs of the handle marking the FTEs as PageFixedPg
    ;
	mov	ecx,PRHPnPages
	mov	edi,PRHPFTEbs
	mov	esi,PRHPpPg
	mov	edx,esi
	shl	esi,12
	shl	edx,2
	add	edx,[PhysToFTEMapPtr]
	mov	ebx,edi

	PageFTEtoPTEmap ebx

PRHPReset:
    ;
    ; Put the current phys page (if present) onto free list
    ;
	push	edx
	call	LRUUnlinkFTE		; Take off LRU list
	pop	edx
	mov	eax,[edi.FTEPhysEntry]
	testreg eax,P_PRES
	jz	short PRHPSetNew
	push	edx
	xor	edx,edx
	cmp	[edi.FTELockCnt],0
	jne	short PRHPWasLck
	inc	edx			; Page was not locked
PRHPWasLck:
	xchg	eax,edi 		; edi = phys addr for PutOnFreeSort
	call	PutOnFreeSort
	xchg	eax,edi
	pop	edx
PRHPSetNew:
    ;
    ; Change the FTE mark, and set new phys addr at high linear
    ;	NOTE that since FTE is now Fixed, it stays off LRU list.
    ;
	setflag [edi.FTEFlags],(PageFixedPg)
	mov	[edi.FTELockCnt],1
	and	eax,00000FFFh
	or	eax,P_PRES
	or	eax,esi
	mov	[edi.FTEPhysEntry],eax
	testmem [ebx],P_PRES
	jz	short PRHPStuffIt
	and	byte ptr [ebx],(P_ACC+P_DIRTY)
	or	al,byte ptr [ebx]
PRHPStuffIt:
	mov	dword ptr [ebx],eax
    ;
    ; Update any V86 mappings of the FTE
    ;
	testmem [edi.FTEFlags],PageV86Maped
	jz	DEBFAR PRHPV86Done
	push	ecx
	push	ebx
	mov	ebx,[edi.FTEV86MapList]
IFDEF DEBUG
	or	ebx,ebx
	jnz	short PRHP310
	debug_out "FTE #EDI is PageV86Maped but FTEV86MapList is 0 _PageResetHandlePaddr"
PRHP310:
ENDIF
PRHPScnLp:
	mov	ecx,ebx
	push	ebx

	AliasPtrToV86PTE ecx		; This stomps EBX to the VM handle

	pop	ebx
IFDEF DEBUG
	jnc	short PRHP320
	debug_out "FTE #EDI has bad FTEV86MapList link #ECX _PageResetHandlePaddr"
PRHP320:
ENDIF
	jc	short PRHPV86DoneP
	testmem [ecx],P_PRES
	jz	short PRHPSkipBits	; Is (should be) a RELOCK page
	and	byte ptr [ecx],(P_ACC+P_DIRTY)
	or	al,byte ptr [ecx]
PRHPSkipBits:
	mov	dword ptr [ecx],eax	 ; Change page mapping to new phys page
	mov	ebx,dword ptr [ebx]
	or	ebx,ebx
	jnz	PRHPScnLp
PRHPV86DoneP:
	pop	ebx
	pop	ecx
PRHPV86Done:
    ;
    ; Redo the PhysToFTEMap sentinels and update the PhysToFTEMap back link
    ;
	cmp	[MMGR_InitComplete],0	; Sentinals set yet?
	je	DEBFAR PRHPSetBLink	; No, just stuff link
	mov	eax,dword ptr [edx]
	or	eax,eax 		; Unknown page, but not Sentinel?
	jz	short PRHPNotSent	; Yes
	cmp	eax,MAX_PSBL_PHYS_PG_CNT; Correct sentinel value?
IFDEF DEBUG
	jb	short PRHP330
	debug_out "Hit non free PhysToFTEMap entry #EAX at [#EDX] _PageResetHandlePaddr"
PRHP330:
ENDIF
	jae	short PRHPSetBLink	; No, AIIIIGHGHGHHGHGHG
	cmp	eax,1			; Sentinel of size 1?
	je	short PRHPSetBLink	; Yes, no adjust
	dec	eax			; Decrease sentinel size by one
	mov	dword ptr [edx-4],eax	; Move sentinel to prev entry
	jmp	short PRHPSetBLink

PRHPNotSent:
    ;
    ; Find the sentinel that includes this guy and change its size
    ;
	lea	eax,[edx+4]
PRHPSrchS:
	cmp	eax,[PhysToFTEMapPtrEnd]
	jae	short PRHPSetBLink
	cmp	dword ptr [eax],MAX_PSBL_PHYS_PG_CNT
	jae	short PRHPSetBLink
	cmp	dword ptr [eax],0
	je	short  PRHPSrchSNext
	push	ecx
	mov	ecx,eax
	sub	ecx,edx
	jbe	short PRHPSetBLinkP1
	shr	ecx,2			; Divide by 4 for count
	mov	dword ptr [eax],ecx	; Reset sentinel
PRHPSetBLinkP1:
	pop	ecx
    ;
    ; Check for new sentinel below this guy
    ;
	lea	eax,[edx-4]
	cmp	eax,[PhysToFTEMapPtr]
	jb	short PRHPSetBLink
	cmp	dword ptr [eax],0
	jne	short PRHPSetBLink
	push	edx
	lea	edx,[eax-4]
PRHPLkLwS:
	cmp	edx,[PhysToFTEMapPtr]
	jb	short PRHPSetLwSent
	cmp	dword ptr [edx],0
	jne	short PRHPSetLwSent
	lea	edx,[edx-4]
	jmp	short PRHPLkLwS

PRHPSrchSNext:
	lea	eax,[eax+4]
	jmp	short PRHPSrchS

PRHPSetLwSent:
	push	ecx
	mov	ecx,eax
	sub	ecx,edx
	jbe	short PRHPSetBLinkP2
	shr	ecx,2			; Divide by 4 for count
	mov	dword ptr [eax],ecx
PRHPSetBLinkP2:
	pop	ecx
	pop	edx
	jmp	short PRHPSetBLink

PRHPSetBLink:
	mov	dword ptr [edx],edi	; Set back link
    ;
    ; Next page
    ;
	lea	ebx,[ebx+4]		; Next High PTE
	lea	edx,[edx+4]		; Next PhysToFTEMap entry
	lea	edi,[edi+(SIZE PageFTE)]; Next FTE of handle
	lea	esi,[esi+4096]		; Next Phys page
	dec	ecx
	jnz	PRHPReset
	mov	eax,cr3 		; Flush the TLB
	mov	cr3,eax
PRHPOK:
	xor	eax,eax
	dec	eax
PRHPDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PRHPFail:
	xor	eax,eax
	jmp	short PRHPDone

EndProc _PageResetHandlePAddr

VMM_CODE_ENDS

VMM_ICODE_SEG

;
;
; AddFreePhysPage(PhysPgNum,nPages,Flags)
;
;
BeginProc _AddFreePhysPage, SERVICE

	enter	4,0

AFPPPg	    equ   dword ptr [ebp+8]
AFPPnPages  equ   dword ptr [ebp+12]
AFPPflags   equ   dword ptr [ebp+16]

AFPPResult  equ   dword ptr [ebp-4]

	push	esi
	push	edi
	push	ebx

	mov	AFPPResult,0
IFDEF DEBUG
	call	SchedPageOut
ENDIF
	cmp	[MMgrInited],4		; Possible in High VM region?
IFDEF DEBUG
	jae	short AFPP05
	debug_out "_AddFreePhysPage called before MMGR init complete"
AFPP05:
ENDIF
	jb	AFPPFail
IFDEF DEBUG
	cmp	AFPPflags,0
	je	short AFPP10
	debug_out "Bad flags _AddFreePhysPage"
AFPP10:
ENDIF
	mov	ecx,AFPPnPages
	or	ecx,ecx
IFDEF DEBUG
	jnz	short AFPP20
	debug_out "Zero count _AddFreePhysPage"
AFPP20:
ENDIF
	jz	AFPPFail
	mov	eax,AFPPPg
	cmp	eax,[SzPhysToFTE]
IFDEF DEBUG
	jb	short AFPP30
	debug_out "Start phys page #EAX is out of range for PhysToFTEMap _AddFreePhysPage"
AFPP30:
ENDIF
	jae	AFPPFail
	mov	edx,eax
	add	edx,ecx
	dec	edx			; Last page of range
	cmp	edx,[SzPhysToFTE]
	jb	short RngIsOK1

	debug_out "End phys page #EDX is out of range for PhysToFTEMap _AddFreePhysPage"

	mov	AFPPResult,1
	sub	edx,[SzPhysToFTE]
	inc	edx			; edx is count adjustment
	sub	ecx,edx
	jc	DEBFAR AFPPFail
	jmp	short ChkRng

RngIsOK1:
	mov	AFPPResult,2
ChkRng:
	mov	edx,eax
	add	edx,ecx
	dec	edx			; Last page of possible adjusted range
	cmp	edx,NOWRAP_MAX_V86_PAGE
IFDEF DEBUG
	jae	short AFPP40
	debug_out "Entire region is less than page NOWRAP_MAX_V86_PAGE _AddFreePhysPage"
AFPP40:
ENDIF
	jb	DEBFAR AFPPFail
	cmp	eax,NOWRAP_MAX_V86_PAGE
IFDEF DEBUG
	jae	short AFPP50
	debug_out "First part of range is < page NOWRAP_MAX_V86_PAGE _AddFreePhysPage"
AFPP50:
ENDIF
	jae	short AFPPRngIsOK2
	mov	edx,NOWRAP_MAX_V86_PAGE
	sub	edx,eax 		; Adjustment to count
	sub	ecx,edx 		; Adjust count
	jbe	short AFPPFail
	mov	eax,NOWRAP_MAX_V86_PAGE ; Move start up to page 110h
	mov	AFPPResult,1
AFPPRngIsOK2:
	mov	esi,eax
	mov	edi,eax
	shl	esi,2			; Page number * 4 bytes per page
	add	esi,[PhysToFTEMapPtr]	; Point to dword in array
AddPg:
	cld
	lodsd
	cmp	eax,MAX_PSBL_PHYS_PG_CNT; Entry in array is free?
	jae	short BadPg		; No, naughty
IFDEF DEBUG
	or	eax,eax
	jz	short AFPP60
	debug_out "Page #EDI is a free region Sentinel in PhysToFTEMap _AddFreePhysPage"
AFPP60:
ENDIF
	push	edi
	shl	edi,12			; Phys addr
	xor	edx,edx 		; say page was locked so unlock count is inced
	call	PutOnFreeSort
	pop	edi
	jmp	short NextPg

BadPg:
	mov	AFPPResult,1

	debug_out "Page #EDI is a page the MMGR already knows about _AddFreePhysPage"
NextPg:
	inc	edi			; Next page
	loop	AddPg

AFPPDone:
	mov	eax,AFPPResult
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

AFPPFail:
	xor	eax,eax
	mov	AFPPResult,eax
	jmp	short AFPPDone

EndProc _AddFreePhysPage

VMM_ICODE_ENDS

END
