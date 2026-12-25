	TITLE	Win386 Page Memory Manager Information Routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_INFO.ASM - Page Memory Manager Information
;
;   Version:  0.00
;
;   Date:     4/21/88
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


Extrn Ring3DSSel:word		; Selector for WIN386 DS alias

Extrn Free_Count:dword		; Number of phys pages on free list
Extrn Unlock_Count:dword	; Number of unlocked phys pages in system
Extrn Phys_Count:dword		; Count of Phys pages in system

Extrn Sys_Handle_List:dword	; Pointer to System handle list

Extrn VMM_PG_List:dword 	; Pointer to VMM pages list
Extrn VM_Low_PG_list:dword	; Pointer to LOW VM page list
Extrn PHYSLIN_PG_List:dword	; Pointer to Phys linear region page list
Extrn VMM_Init_PG_List:dword	; Pointer to INIT page list

Extrn PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn SzPhysToFTE:dword 	; Size of PhysToFTEMapPtr array
Extrn PageFTE_Base:dword	; Linear address of PageFTE array
Extrn EndFTEs:dword		; Linear address of end of PageFTE array
Extrn PageLMapPTESz:dword	; Number of pages in map region
Extrn PageLMapBase:dword	; Linear address of Base of manager map region
Extrn PageLMapFTEBase:dword	; Linear address first FTE for Map region
Extrn PageMgrMapBase:dword	; Linear address of Map region
Extrn PageMgrMapPTEOff:dword	; Linear address of start of PTE for map region
Extrn PageMgrMapPTESz:dword	; Size of map region in 4k pages
Extrn FreeSentHead:dword	; Head of free Sentinel list
Extrn FreeSentTail:dword	; Tail of free Sentinel list
Extrn SzPageFTE:dword		; Variable that contains SIZE PageFTE
Extrn Last_VM_Page:dword	; Last V86 Page

Extrn PagerType:byte		; Flag about pager type

IFDEF DEBUG
Extrn Free_Hold_Count:dword
ENDIF

VMM_DATA_ENDS

VMM_CODE_SEG

IFDEF DEBUG
Extrn	SchedPageOut:near
ENDIF

;
; _GetFirstV86Page()
;
; Get the number of the first V86 private memory page
;
BeginProc _GetFirstV86Page,SERVICE

IFDEF DEBUG
	call	SchedPageOut
ENDIF
	mov	eax, [First_VM_Page]
	ret

EndProc _GetFirstV86Page

;
; _GetLastV86Page()
;
; Get the number of the last V86 private memory page
;
BeginProc _GetLastV86Page,SERVICE

IFDEF DEBUG
	call	SchedPageOut
ENDIF
	mov	eax, [Last_VM_Page]
	ret

EndProc _GetLastV86Page

;
; _GetNulPageHandle()
;
; Get the NUL page handle
;

BeginProc _GetNulPageHandle,SERVICE

IFDEF DEBUG
	call	SchedPageOut
ENDIF
	mov	eax, [NulPageHandle]
	ret

EndProc _GetNulPageHandle


;
; _GetAppFlatDSAlias()
;
; Get the Ring 1 DS alias selector
;
BeginProc _GetAppFlatDSAlias,SERVICE

IFDEF DEBUG
	call	SchedPageOut
ENDIF
	movzx	eax, [Ring3DSSel]
	ret

EndProc _GetAppFlatDSAlias


;
; _SelectorMapFlat(VMHandle,Selector,flags)
;
;  Get flat model base address of selector
;
;
BeginProc _SelectorMapFlat,SERVICE

IFDEF DEBUG
PUBLIC _DEBUG_SelectorMapFlat
_DEBUG_SelectorMapFlat LABEL NEAR
ENDIF

	enter	0,0

SMFVMHand equ	dword ptr [ebp+8]
SMFSel	  equ	word ptr [ebp+12]
SMFflags  equ	dword ptr [ebp+16]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	SMFflags,0
	jz	short SMF10
	debug_out "Non-zero flags _SelectorMapFlat"
SMF10:
ENDIF
	movzx	esi,SMFSel		; Ignore high word of selector
	mov	ebx,SMFVMHand
	call	GetSelectorPointer
	jc	DEBFAR SMFFail

	mov	eax,dword ptr [esi]
	or	eax,dword ptr [esi+4]
IFDEF DEBUG
	jnz	short SMF50
	debug_out "Selector is not allocated _SelectorMapFlat"
SMF50:
ENDIF
	jz	short SMFFail		; yes, doesn't have base
	mov	al,[esi.GLDTBas1623]
	mov	ah,[esi.GDTBas2431]
	shl	eax,16
	mov	ax,[esi.GLDTBas015]
	testmem SMFSel,0004h		; GDT?
	jz	short SMFDone		; Yes, don't muck around
	cmp	eax,4*1024*1024 	; In VM address space?
	jae	short SMFDone		; No
	movzx	dx,[esi.GLDTGSLim1619]
	and	dl,0Fh
	shl	edx,16
	mov	dx,[esi.GLDTLim015]
	testmem [esi.GLDTGSLim1619],10000000b
	jz	short SMFNtBig
	shl	edx,12
	or	edx,00000FFFh
SMFNtBig:
	cmp	edx,4*1024*1024 	; LIMIT > 4Meg?
	jae	short SMFDone		; Yes, is BIG selector
	add	edx,eax 		; Last byte addressed by selector
	cmp	edx,4*1024*1024 	; In VM address space?
	jae	short SMFDone		; No
    ;
    ; Selector points into VM address space completely. Use High Linear address.
    ;
	mov	ebx,SMFVMHand

	Assert_VM_Handle ebx

	add	eax,[ebx.CB_RHigh_Linear]
SMFDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

SMFFail:
	xor	eax,eax
	dec	eax			; eax = 0FFFFFFFFh
	jmp	SMFDone

EndProc   _SelectorMapFlat

;**
;
; GetSelectorPointer
;
; ENTRY:
;	esi = selector
;	ebx = VM handle (0 if GDT selector)
;
; EXIT:
;	Carry Set
;	    Invalid selector
;	Carry clear
;	    ESI -> Decsriptor in GDT or LDT for selector
;
; USES:
;	EAX,ECX,EBX,ESI,FLAGS
;
BeginProc GetSelectorPointer, PUBLIC

	enter	8,0

GSPDesc      equ     fword ptr [ebp-8]
GSPDescLimit equ      word ptr [ebp-8]
GSPDescBase  equ     dword ptr [ebp-6]

IFDEF DEBUG
	testreg esi,0FFFF0000h
	jz	short GSP10
	debug_out "Selector has trash in high word #ESI GetSelectorPointer"
GSP10:
ENDIF
	testreg esi,00000004h		; GDT OR LDT?
	jnz	short GSPLDT
GSPGDT:
	and	esi,SELECTOR_MASK	; Mask off TI and RPL bits
	or	esi,esi 		; NUL selector?
IFDEF DEBUG
	jnz	short GSP30
	debug_out "Selector is NUL GDT GetSelectorPointer"
GSP30:
ENDIF
	jz	DEBFAR GSPFail		; yes, doesn't have base
	sgdt	GSPDesc
	cmp	si,GSPDescLimit 	; Selector there?
IFDEF DEBUG
	jbe	short GSP40
	debug_out "Selector is above GDT limit GetSelectorPointer"
GSP40:
ENDIF
	ja	DEBFAR GSPFail		; Nope
	add	esi,GSPDescBase 	; Point to descriptor of selector
	jmp	DEBFAR GSPDoneOK

GSPLDT:

	Assert_VM_Handle ebx

	and	esi,SELECTOR_MASK	; Mask off TI and RPL bits

	cmp	[ebx.CB_LDTSel],0	; Does VM have an LDT?
IFDEF DEBUG
	jnz	short FLDT55
	debug_out "Invalid VMHandle, no LDT GetSelectorPointer"
FLDT55:
ENDIF
	jz	short GSPFail		; No LDT, Invalid
	movzx	ebx,[ebx.CB_LDTSel]
	and	ebx,SELECTOR_MASK	; Mask off TI and RPL bits
	sgdt	GSPDesc
	add	ebx,GSPDescBase 	; Point to descriptor of LDT selector
	mov	cl,[ebx.GLDTGSLim1619]
	and	ecx,0000000Fh		; Mask to Lim1619
	shl	ecx,16
	mov	cx,[ebx.GLDTLim015]	; ecx is 20 bit limit
	cmp	esi,ecx 		; Selector there?
IFDEF DEBUG
	jbe	short GSP70
	debug_out "Selector is above LDT limit GetSelectorPointer"
GSP70:
ENDIF
	ja	short GSPFail		; Nope
	mov	al,[ebx.GLDTBas1623]
	mov	ah,[ebx.GDTBas2431]
	shl	eax,16
	mov	ax,[ebx.GLDTBas015]	; EAX = Linear address of LDT table
	add	esi,eax 		; Point to LDT selctor
GSPDoneOK:
	clc
GSPDone:
	leave
	ret

GSPFail:
	stc
	jmp	short GSPDone

EndProc GetSelectorPointer


;
; _PageDemandPageInfo(InfoPtr,flags)
;
;  Get Interesting memory information
;
BeginProc _GetDemandPageInfo,SERVICE
	enter	0,0

GDPIBufPtr   equ   dword ptr [ebp+8]
GDPIflags    equ   dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	GDPIflags,0
	jz	short GDPI10
	debug_out "Non-zero flags _GetDemandPageInfo"
GDPI10:
ENDIF
	mov	edi,GDPIBufPtr
	mov	eax,[PageLMapPTESz]
	mov	[edi.DILin_Total_Count],eax
	mov	eax,[Phys_Count]
	mov	[edi.DIPhys_Count],eax
	mov	eax,[Free_Count]
IFDEF DEBUG
	sub	eax,[Free_Hold_Count]
	jnc	short GDPI11
	xor	eax,eax
GDPI11:
ENDIF
	mov	[edi.DIFree_Count],eax
	mov	eax,[Unlock_Count]
	mov	[edi.DIUnlock_Count],eax
%OUT WHAT ABOUT THIS IF VMM IS PAGEABLE??????
	mov	eax,[PageLMapBase]
	mov	[edi.DILinear_Base_Addr],eax

IFDEF SENTPARANOID
	call	Validate_FreeSents
ENDIF
	xor	eax,eax
	mov	esi,[FreeSentHead]
	inc	esi
	jz	short GDPINoFLin
	dec	esi
GDPISlp:
IFDEF DEBUG
	movzx	ecx,[esi.FTEFlags]
	and	ecx,PageFreeSent + PageFree
	cmp	ecx,PageFreeSent + PageFree
	je	short GDPI20
	debug_out "#esi doesn't point to Sentinel _GetDemandPageInfo"
GDPI20:
ENDIF
	movzx	ecx,[esi.FTEFreeSize]
	add	eax,ecx
	movzx	ecx,[esi.FTEFreeNext]
	jecxz	GDPINoFLin

	PageFTEIndextoSz ecx

	add	esi,ecx
	jmp	short GDPISlp

GDPINoFLin:
	mov	[edi.DILin_Total_Free],eax
	not	eax
	lea	edi,[edi.DIReserved]
	mov	ecx,(SIZE DIReserved) / 4
	cld
	rep	stosd
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc   _GetDemandPageInfo

;
; _PageGetSizeAddr(hMem,flags)
;
;  Get size and Linear address of handle
;
;
BeginProc _PageGetSizeAddr,SERVICE
	enter	0,0

PGShMem   equ	dword ptr [ebp+8]
PGSflags  equ	dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	PGSflags,0
	jz	short PGS10
	debug_out "Non-zero flags _PageGetSizeAddr"
PGS10:
ENDIF
    ;
    ; Validate handle
    ;
	mov	esi,PGShMem

	Assert_Mem_Handle esi
IFDEF DEBUG
	jnc	short PGS25
	debug_out "Bad handle #esi _PageGetSizeAddr"
PGS25:
ENDIF
	jc	short PGSFail
	mov	eax,[esi.HandSize4k]	; Size
	mov	esi,[esi.HandFTEPtr]

	mov	edx,esi

	PageFTEtoLmap edx		; Linear address of handle

PGSDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PGSFail:
	xor	eax,eax
	mov	edx,eax
	jmp	short PGSDone

EndProc   _PageGetSizeAddr

;
; _GetFreePageCount(flags)
;
;  Get count of free pages and count of lockable pages
;
;
BeginProc _GetFreePageCount,SERVICE
	enter	0,0

GFPflags  equ	dword ptr [ebp+8]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	GFPflags,0
	jz	short GFP10
	debug_out "Non-zero flags _GetFreePageCount"
GFP10:
ENDIF

IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF

	mov	eax,[Free_Count]
IFDEF DEBUG
	sub	eax,[Free_Hold_Count]
	jnc	short GFP11
	xor	eax,eax
GFP11:
ENDIF
	mov	edx,[Unlock_Count]
	cmp	[PagerType],1		; Pager?
	jne	short GFPPager		; Yes, have a pager, or don't know yet
    ;
    ; In the case where there is no paging device allocation is limited
    ;	by Free_Count instaed of Unlock_Count.
    ;
	mov	edx,[Free_Count]
IFDEF DEBUG
	sub	edx,[Free_Hold_Count]
	jnc	short GFP12
	xor	edx,edx
GFP12:
ENDIF
GFPPager:
	sub	edx,MMGR_UNLOCK_RESERVE+1
	jnc	short GFPDone
	xor	edx,edx
GFPDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc   _GetFreePageCount

;
; _PageGetAllocInfo(flags)
;
;  Get count of lockable pages and size of largest free linear region
;
;
BeginProc _PageGetAllocInfo,SERVICE
	enter	0,0

PGAIflags  equ	 dword ptr [ebp+8]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	PGAIflags,0
	jz	short PGAI10
	debug_out "Non-zero flags _PageGetAllocInfo"
PGAI10:
ENDIF

IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF
IFDEF SENTPARANOID
	call	Validate_FreeSents
ENDIF
	xor	eax,eax
	mov	esi,[FreeSentHead]
	inc	esi
	jz	short PGAINoFLin
	dec	esi
PGAISlp:
IFDEF DEBUG
	movzx	ecx,[esi.FTEFlags]
	and	ecx,PageFreeSent + PageFree
	cmp	ecx,PageFreeSent + PageFree
	je	short PGAI20
	debug_out "#esi doesn't point to Sentinel _PageGetAllocInfo"
PGAI20:
ENDIF
	cmp	ax,[esi.FTEFreeSize]
	jae	short PGAISkip
	mov	ax,[esi.FTEFreeSize]
PGAISkip:
	movzx	ecx,[esi.FTEFreeNext]
	jecxz	PGAINoFLin

	PageFTEIndextoSz ecx

	add	esi,ecx
	jmp	short PGAISlp

PGAINoFLin:
	cmp	[PagerType],1		; Pager?
	jne	short PGAIPager 	; Yes, have a pager, or don't know yet
    ;
    ; In the case where there is no paging device allocation is limited
    ;	by Free_Count since everything is locked. Therefore EAX = EDX =
    ;	MIN(Largest Lin block,Free_Count).
    ;
	mov	edx,[Free_Count]
IFDEF DEBUG
	sub	edx,[Free_Hold_Count]
	jnc	short PGAI11
	xor	edx,edx
PGAI11:
ENDIF
	sub	edx,MMGR_UNLOCK_RESERVE+1
	jnc	short PGAINoPageCont
	xor	eax,eax
	xor	edx,edx
	jmp	short PGAIDone

PGAINoPageCont:
	cmp	eax,edx
	jbe	short PGAIDone
	mov	eax,edx
	jmp	short PGAIDone

PGAIPager:
	mov	edx,[Unlock_Count]
	sub	edx,MMGR_UNLOCK_RESERVE+1
	jnc	short PGAIDone
	xor	edx,edx
PGAIDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc   _PageGetAllocInfo

IFDEF SENTPARANOID

;
; Validate_FreeSents
;
; Validate the free Sentinel list
;
;
BeginProc Validate_FreeSents, PUBLIC

	enter	8,0
	pushad
	pushfd
	cli

VFSFlags		equ	dword ptr [ebp-4]
VFSSentCnt		equ	dword ptr [ebp-8]

VFSNulList		equ	00000000000000000000000000000001B
VFSCheckedHead		equ	00000000000000000000000000000010B
VFSCheckedHeadBit	equ	1
VFSCheckedTail		equ	00000000000000000000000000000100B
VFSCheckedTailBit	equ	2

	xor	eax,eax
	mov	VFSFlags,eax
	mov	VFSSentCnt,eax

	mov	edi,[PageLMapFTEBase]
	mov	ecx,[PageLMapPTESz]
	mov	esi,[FreeSentHead]
	cmp	esi,0FFFFFFFFh
	jne	short VFSGotSents
	setflag VFSFlags,VFSNulList
	cmp	[FreeSentTail],0FFFFFFFFh
	jz	VFSGotSents2
	debug_out "FreeSentHead == -1 != FreeSentTail Validate_FreeSents"
	jmp	VFSGotSents2

VFSGotSents:

	Assert_PFT_Entry esi

	jnc	short VFSFTEOk1
	debug_out "FreeSentHead #esi is invalid FTE Validate_FreeSents"
VFSFTEOk1:
	cmp	esi,[PageLMapFTEBase]
	jae	short VFSFTEOk1a
	debug_out "#esi FreeSentHead < PageLMapFTEBase Validate_FreeSents"
VFSFTEOk1a:
	mov	eax,[FreeSentTail]
	cmp	eax,0FFFFFFFFh
	jne	short VFSGotSents2
	debug_out "FreeSentTail == -1 != FreeSentHead Validate_FreeSents"
VFSGotSents2:
	Assert_PFT_Entry eax

	jnc	short VFSFTEOk3
	debug_out "FreeSentTail #eax is invalid FTE Validate_FreeSents"
VFSFTEOk3:
	xor	edx,edx
VFSLoop:
	Assert_PFT_Entry edi

	jnc	short VFSFTEOk2
	debug_out "#edi is invalid FTE Validate_FreeSents"
VFSFTEOk2:
	movzx	eax,[edi.FTEFlags]
	and	eax,PageFreeSent + PageFree
	or	eax,eax
	jz	VFSUsedPage
	cmp	eax,PageFreeSent + PageFree
	je	short VFSNewSent
	cmp	eax,PageFree
	je	short VFSContSent
	debug_out "FTE #edi is PageFreeSent but not PageFree Validate_FreeSents"
	jmp	VFSNextFTE

VFSContSent:
	cmp	VFSSentCnt,0
	jnz	short VFSOK3
	debug_out "FTE #edi is free but VFSSentCnt == 0 Validate_FreeSents"
VFSOK3:
	dec	VFSSentCnt
	jmp	VFSNextFTE

VFSNewSent:
	testmem VFSFlags,VFSNulList
	jz	short VFSOk20
	debug_out "FTE #edi == Sent but VFSNulList Validate_FreeSents"
VFSOk20:
	or	edx,edx
	jnz	short VFSNotFirst1
	bts	VFSFlags,VFSCheckedHeadBit
	jnc	short VFSOk7
	debug_out "FTE #edi edx==0 VFSCheckedHead set Validate_FreeSents"
VFSOk7:
	cmp	edi,[FreeSentHead]
	je	short VFSNotFirst1
	debug_out "FTE #edi is first Sent but != FreeSentHead Validate_FreeSents"
VFSNotFirst1:
	cmp	VFSSentCnt,0
	je	short VFSOk5
	debug_out "FTE #edi is sent but VFSSentCnt != 0 Validate_FreeSents"
VFSOk5:
	movzx	eax,[edi.FTEFreeSize]
	mov	VFSSentCnt,eax
	or	eax,eax
	jnz	short VFSOk6
	debug_out "FTE #edi is sent size == 0 Validate_FreeSents"
VFSOk6:
	cmp	[edi.FTEFreeNext],0
	je	short VFSOk10
	cmp	ax,[edi.FTEFreeNext]
	jb	short VFSOk10
	debug_out "FTE #edi sent FTEFreeSize >= FTEFreeNext Validate_FreeSents"
VFSOk10:
	bt	VFSFlags,VFSCheckedTailBit
	jnc	short VFSOk8
	debug_out "FTE #edi is sent but VFSCheckedTail is set Validate_FreeSents"
VFSOk8:
	cmp	[edi.FTEFreeNext],0
	jne	short VFSNotTail
	bts	VFSFlags,VFSCheckedTailBit
	cmp	edi,[FreeSentTail]
	je	short VFSNotTail
	debug_out "FTE #edi is Last Sent but != FreeSentTail Validate_FreeSents"
VFSNotTail:
	cmp	edi,[FreeSentHead]
	jne	short VFSNotFirst2
	or	edx,edx
	jz	short VFSOk9
	debug_out "FTE #edi is Head Sent but edx != 0 Validate_FreeSents"
VFSOk9:
	movzx	eax,[edi.FTEFreePrev]
	or	eax,eax
	jz	short VFSNotFirst2
	debug_out "FTE #edi is Head Sent but FTEFreePrev != 0 Validate_FreeSents"
VFSNotFirst2:
	or	edx,edx
	jz	short VFSNext
	movzx	eax,[edi.FTEFreePrev]
	cmp	ax,[esi.FTEFreeNext]
	je	short VFSOk12
	debug_out "FTE sent #esi -> #edi link bad 1 Validate_FreeSents"
VFSOk12:

	PageFTEIndextoSz eax

	add	eax,esi
	cmp	eax,edi
	je	short VFSNext
	debug_out "FTE sent #esi -> #edi link bad 2 Validate_FreeSents"
VFSNext:
	mov	edx,esi
	mov	esi,edi
	jmp	VFSOK3

VFSUsedPage:
	cmp	VFSSentCnt,0
	je	short VFSNextFTE
	debug_out "FTE #edi is not free but VFSSentCnt != 0 Validate_FreeSents"
VFSNextFTE:
	add	edi,SIZE PageFTE
	dec	ecx
	jnz	VFSLoop

	cmp	VFSSentCnt,0
	je	short VFSOk100
	debug_out "Finished scan but VFSSentCnt != 0 Validate_FreeSents"
VFSOk100:
	testmem VFSFlags,VFSNulList
	jnz	short VFSOk110
	testmem VFSFlags,VFSCheckedTail
	jnz	short VFSOk120
	debug_out "Finished scan but VFSCheckedTail not set Validate_FreeSents"
VFSOk120:
	testmem VFSFlags,VFSCheckedHead
	jnz	short VFSOk110
	debug_out "Finished scan but VFSCheckedHead not set Validate_FreeSents"
VFSOk110:
	popfd
	popad
	leave
	ret

EndProc Validate_FreeSents

ENDIF

;
; Size Handle List
;
; ESI -> Handle list
;
; USES: C standard
;
BeginProc SizeHandleList

	push	esi
	push	edi
	push	ebx

	xor	edi,edi
SHLLoop:
	inc	esi
	jz	short SHLDone
	dec	esi
IFDEF DEBUG
	Assert_Mem_Handle esi
	jnc	short SHL25
	debug_out "Bad handle #esi SizeHandleList"
SHL25:
ENDIF

	VMMCall _PageGetSizeAddr,<esi,0>

	add	edi,eax

	mov	esi,[esi.HandListFlink]
	jmp	short SHLLoop

SHLDone:
	mov	eax,edi

	pop	ebx
	pop	edi
	pop	esi
	ret

EndProc SizeHandleList

;
; _GetSysPageCount(flags)
;
;  Get count of System pages
;
;
BeginProc _GetSysPageCount,SERVICE
	enter	0,0

GSPCflags  equ	 dword ptr [ebp+8]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	GSPCflags,0
	jz	short GSPC10
	debug_out "Non-zero flags _GetSysPageCount"
GSPC10:
ENDIF

	mov	esi,[Sys_Handle_List]
	call	SizeHandleList

	mov	edx,[VMM_PG_List]
ListCnt1:
	inc	edx
	jz	short ListDn1
	dec	edx
	inc	eax
	mov	edx,[edx]
	jmp	short ListCnt1

ListDn1:
	mov	edx,[VM_Low_PG_list]
ListCnt2:
	inc	edx
	jz	short ListDn2
	dec	edx
	inc	eax
	mov	edx,[edx]
	jmp	short ListCnt2

ListDn2:
	mov	edx,[PHYSLIN_PG_List]
ListCnt3:
	inc	edx
	jz	short ListDn3
	dec	edx
	inc	eax
	mov	edx,[edx]
	jmp	short ListCnt3

ListDn3:
	mov	edx,VMM_Init_PG_List
ListCnt4:
	inc	edx
	jz	short ListDn4
	dec	edx
	inc	eax
	mov	edx,[edx]
	jmp	short ListCnt4

ListDn4:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc   _GetSysPageCount

;
; _GetVMPgCount(VMHandle,flags)
;
;  Get count of pages allocated to this VM
;
;
BeginProc _GetVMPgCount,SERVICE

	enter	0,0

GVMHand   equ	dword ptr [ebp+8]
GVMflags  equ	dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx

	mov	ebx,GVMHand

	Assert_VM_Handle ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	GVMflags,0
	jz	short GVM10
	debug_out "Non-zero flags _GetVMPgCount"
GVM10:
ENDIF
	mov	esi,[ebx.CB_MMGR_HandHd]
	call	SizeHandleList
    ;
    ; Count mapped VM pages in the VM address space from 0-1Meg+64k
    ;
	push	eax

	mov	esi,[ebx.CB_PgTable_ptr]; ESI = linear addr of first PTE
	mov	ecx,NOWRAP_MAX_V86_PAGE ; 1 Meg + 64k worth of pages
	xor	edx,edx
GVMPmapLoop:
	cld
	lodsd
	testreg eax,P_PRES
	jz	debfar GVMNxtPg
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_VM
	jnz	debfar GVMNxtPg
IFDEF DEBUG
	PhysAddrToFTEPtr eax
	jnc	short GVM14
	debug_out "VM page type but no FTE back link _GetVMPgCount"
GVM14:
	testmem [eax.FTEFlags],PageFree
	jnz	short GVM15
	testmem [eax.FTEPhysEntry],P_PRES
	jnz	short GVM16
GVM15:
	debug_out "Bad FTE bits in #eax on mapped page _GetVMPgCount"
GVM16:
	cmp	[eax.FTELockCnt],0
	jnz	short GVM17
	debug_out "Unlocked page FTE #eax mapped in VM _GetVMPgCount"
GVM17:
ENDIF
	inc	edx
GVMNxtPg:
	dec	ecx
	jnz	GVMPmapLoop
	mov	ebx,edx 		; Count of mapped VM pages
	pop	eax			; Recover total count
	mov	edx,eax
	sub	edx,ebx 		; Count of unmapped pages
IFDEF DEBUG
	jnc	short GVM20
	debug_out "Odd case Mapped count #ebx > total count #eax _GetVMPgCount"
GVM20:
ENDIF
	jc	short GVMZrdx
GVMDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

GVMZrdx:
	xor	edx,edx
	jmp	short GVMDone


EndProc   _GetVMPgCount

VMM_CODE_ENDS

VMM_ICODE_SEG

;
; _SetLastV86Page(PgNum,flags)
;
; INIT ONLY for use ONLY by V86MMGR device to handle "below 640K Backfill"
;   machines.
;
BeginProc _SetLastV86Page, SERVICE

	enter	0,0

SLVMPPgNum  equ   dword ptr [ebp+8]
SLVMPflags  equ   dword ptr [ebp+12]

;;;;	    push    esi
;;;;	    push    edi
;;;;	    push    ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	SLVMPflags,0
	jz	short SLVMP10
	debug_out "Non-zero flags _SetLastV86Page"
SLVMP10:
ENDIF
	mov	eax, SLVMPPgNum
IFDEF DEBUG
	cmp	eax, [Last_VM_Page]
	ja	short SLVMP20
	debug_out "New value #EAX is <= old value _SetLastV86Page"
SLVMP20:
ENDIF
	mov	[Last_VM_Page],eax
	xor	eax,eax
	inc	eax
SLVMPDone:
;;;;	    pop     ebx
;;;;	    pop     edi
;;;;	    pop     esi
	leave
	ret

EndProc _SetLastV86Page

VMM_ICODE_ENDS

END
