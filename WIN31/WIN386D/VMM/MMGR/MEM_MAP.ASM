	TITLE	Win386 Page Memory Manager Handle MAP routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_MAP.ASM - Page Memory Manager handle map routines
;
;   Version:  0.00
;
;   Date:     6/20/88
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
	include instance.inc
	include v86mmgr.inc
	include dosmgr.inc

VMM_DATA_SEG

Extrn First_VM_Page:dword	; page # for VM's first "free" linear page
Extrn Last_VM_Page:dword	; page # for VM's last "free" linear page
Extrn VMM_Base:dword		; Linear address of start of VMM region
Extrn VMM_Size:dword		; Size, in pages, of VMM region
Extrn VMM_PT_Base:dword 	; Linear address of VMM region PTEs
Extrn Unlock_Count:dword	; Number of pages that are unlocked

Extrn PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn SzPhysToFTE:dword 	; Size of PhysToFTEMapPtr array
Extrn PageFTE_Base:dword	; Linear address of PageFTE array
Extrn EndFTEs:dword		; Linear address of end of PageFTE array
Extrn PageMgrMapBase:dword	; Linear address of Map region
Extrn PageMgrMapPTEOff:dword	; Linear address of start of PTE for map region
Extrn PageMgrMapPTESz:dword	; Size of map region in 4k pages
Extrn PageLMapBase:dword	; Linear address of Base of manager map region
Extrn PageLMapEnd:dword 	; Linear address of end of Map region
Extrn PhysLinearBase:dword	; linear address of start of BASE Phys memory map
Extrn PhysLinearBaseEnd:dword	; linear address of END of BASE Phys memory map
Extrn PagerType:byte		; Flag about pager type
Extrn VMM_PD_Base:dword 	; Linear addr of Page directory
Extrn Inst_Page_Owner:dword	; Array of instance page owners
Extrn Instance_Map_Table_Ptr:dword
Extrn Instance_Map_Table_Size:byte
Extrn CurPhysRegPDStart:dword	; PD pointer of start of free phys region
Extrn MMGR_InitComplete:byte	; NZ when INIT pages released

Extrn MMGR_Fatal_Nest_Fault:byte; Error message for nested page faults
Extrn SzPageFTE:dword		; Variable that contains SIZE PageFTE
Extrn MMGR_MinPgPage:dword	; Min pageable v86 page
Extrn MMGR_BusyFTE:dword	; Busy FTE addr

IFDEF DEBUG
Extrn DebugNulFault:byte	; PageDEBUGNulFault ignored or not flag
Extrn VMM_PD_Map:dword
ENDIF

Page_Fault_Busy 	db  -1	; Page fault re-entrancy semaphore

VMM_DATA_ENDS

VMM_CODE_SEG

IFDEF DEBUG
	public	MapLockHandle
	Extrn	Debug_UpdateFTEDisp:near
	Extrn	Debug_UpdateFTEDisp9:near
	Extrn	Validate_PgDir:near
	Extrn	SchedPageOut:near
ENDIF

Extrn	UnmapPage:near
Extrn	Alloc_Demand_Page:near
Extrn	FTELockUnLock:near
Extrn	Map_VM_Page_Fault:near
Extrn	MMGR_Reset_Wrap:near
Extrn	LRUUnlinkFTE:near

;
; _TestGlobalV86Mem(VMLinAddr,nBytes,flags)
;
;  Test if VM region is GLOBAL memory
;
;
BeginProc _TestGlobalV86Mem,SERVICE
	enter	0,0

TGVLinAdd equ	dword ptr [ebp+8]
TGVnBytes equ	dword ptr [ebp+12]
TGVflags  equ	dword ptr [ebp+16]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	TGVflags,0
	jz	short TGV10
	debug_out "Bad flags _TestGlobalV86Mem"
TGV10:
ENDIF
	mov	eax,TGVLinAdd	; EAX is first byte of region
	mov	esi,eax
	add	esi,TGVnBytes
	dec	esi		; ESI is last byte of region
	mov	edx,eax
	shr	edx,12		; EDX is start Page Number
	and	eax,00000FFFh	; Offset of first byte in EDX page
	mov	edi,esi
	shr	edi,12		; EDI is end page number
	and	esi,00000FFFh	; Offset of last byte in EDI page
	cmp	edx,NOWRAP_MAX_V86_PAGE
	jae	TGVFail 	; Bad range
	cmp	edi,NOWRAP_MAX_V86_PAGE
	jae	TGVFail 	; Bad range
	mov	ecx,[Last_VM_Page]
	inc	ecx
	cmp	edx,ecx
	jae	TGVAdapter
	cmp	edi,ecx
	ja	TGVAdapter
	cmp	edx,[First_VM_Page]
	jae	TGVLocal	; Range starts above First_VM_Page and is < Last_VM_Page, is LOCAL
	cmp	edi,[First_VM_Page]
	jae	TGVOverLap
	cmp	edx,MAX_INST_PAGES
	jae	short TGVGlobal ; Range is above max instance, must be all Global
	cmp	edi,MAX_INST_PAGES
	jb	short TGVTestInst
	mov	edi,MAX_INST_PAGES - 1
	mov	esi,00000FFFh
TGVTestInst:
	or	eax,eax
	jz	short TGVNotPartLead
	cmp	edx,edi
	jae	short TGVOnePartPageChk
	push	esi
	mov	esi,00000FFFh
	mov	ecx,edx
	call	TestInstanceReg
	pop	esi
	jc	short TGVInstance
	inc	edx
	xor	eax,eax
TGVNotPartLead:
	cmp	esi,00000FFFh
	jae	short TGVNotPartTail
	cmp	edx,edi
	jae	short TGVOnePartPageChk
	push	eax
	xor	eax,eax
	mov	ecx,edi
	call	TestInstanceReg
	pop	eax
	jc	short TGVInstance
	dec	edi
	mov	esi,00000FFFh
	jmp	short TGVNotPartTail

TGVOnePartPageChk:
	mov	ecx,edx
	call	TestInstanceReg
	jc	short TGVInstance
	jmp	short TGVGlobal

TGVNotPartTail:
	mov	ecx,edi
	sub	ecx,edx
	jb	short TGVGlobal
	inc	ecx
	lea	edi,Inst_Page_Owner[edx*4]
	xor	eax,eax
	cld
	repe	scasd
	jne	short TGVInstance
TGVGlobal:
	mov	eax,1
TGVDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

TGVFail:
	debug_out "Invalid V86 address range _TestGlobalV86Mem"
TGVLocal:
	xor	eax,eax
	jmp	short TGVDone

TGVOverLap:
	mov	eax,2
	jmp	short TGVDone

TGVInstance:
	mov	eax,3
	jmp	short TGVDone

TGVAdapter:
	push	eax			; Save current eax
	pushad

	VxDCall V86MMGR_Get_Version

	cmp	eax,0030Ah
	popad
	mov	eax,3			; Set answer to "don't know"
	jb	short TGVATryDOS

	VxDCall V86MMGR_LocalGlobalReg

    ;
    ; V86MMGR says it is GLOBAL, is it really? Ask DOSMGR.
    ;
TGVATryDOS:
	mov	ah,03			; Set DOSMGR answer to "don't know"
	push	eax			; Save answer from V86MMGR
	pushad

	VxDCall DOSMGR_Get_Version

	cmp	eax,0030Ah
	popad
	jb	short TGVAExAns

	VxDCall DOSMGR_LocalGlobalReg

	mov	byte ptr [esp+1],al
TGVAExAns:
	pop	eax
    ;
    ; V86MMGR answer in AL
    ; DOSMGR  answer in AH
    ;
IFDEF DEBUG
	cmp	al,3
	ja	short TGVAOdda
	cmp	ah,3
	jbe	short TGVAOkaa
TGVAOdda:
	debug_out "return #AX from xx_LocalGlobalReg out of range _TestGlobalV86Mem"
TGVAOkaa:
ENDIF
	shl	ah,4		; Low nibble to high nibble
	or	al,ah		; Combine
    ;
    ; AL is combined answer
    ;
    ;	00   DOSMGR LOCAL,    V86MMGR LOCAL,	odd, but OK, is local
    ;	01   DOSMGR LOCAL,    V86MMGR GLOBAL,	is LOCAL (local hi DOS in
    ;							  non-local UMB)
    ;	02   DOSMGR LOCAL,    V86MMGR SPLIT,	very odd, say SPLIT
    ;	03   DOSMGR LOCAL,    V86MMGR DNT KNOW, is LOCAL (local hi DOS that
    ;							  V86MMGR doesn't
    ;							  know about.)
    ;	10   DOSMGR GLOBAL,   V86MMGR LOCAL,	very odd, say LOCAL
    ;	11   DOSMGR GLOBAL,   V86MMGR GLOBAL,	odd, say GLOBAL
    ;	12   DOSMGR GLOBAL,   V86MMGR SPLIT	very odd, say SPLIT
    ;	13   DOSMGR GLOBAL,   V86MMGR DNT KNOW, very odd, say DNT KNOW
    ;
    ;	20   DOSMGR SPLIT,    V86MMGR LOCAL,	very odd, say SPLIT
    ;	21   DOSMGR SPLIT,    V86MMGR GLOBAL,	very odd, say SPLIT
    ;	22   DOSMGR SPLIT,    V86MMGR SPLIT,	is SPLIT
    ;	23   DOSMGR SPLIT,    V86MMGR DNT KNOW, is SPLIT
    ;
    ;	30   DOSMGR DNT KNOW, V86MMGR LOCAL,	is LOCAL
    ;	31   DOSMGR DNT KNOW, V86MMGR GLOBAL,	is GLOBAL
    ;	32   DOSMGR DNT KNOW, V86MMGR SPLIT,	is SPLIT
    ;	33   DOSMGR DNT KNOW, V86MMGR DNT KNOW, Don't know
    ;
IFDEF DEBUG
	or	al,al
	jz	short TGVAOdd
	cmp	al,02h
	je	short TGVAOdd
	cmp	al,22h
	jae	short TGVANotOdd
	cmp	al,10h
	jb	short TGVANotOdd
TGVAOdd:
	debug_out "Odd region state #AL from xx_LocalGlobalReg _TestGlobalV86Mem"
TGVANotOdd:
ENDIF
	cmp	al,30h
	jb	short TGVAAns2
	je	short TGVALocP
	cmp	al,32h
	je	short TGVAOverP
TGVAGlbInstP:
	pop	eax
	jmp	TGVTestInst

TGVAAns2:
	cmp	al,20h
	jae	short TGVAOverP 	; 20h-23h are all SPLIT
	cmp	al,10h
	jb	short TGVAAns3
	je	short TGVALocP
	cmp	al,12h
	je	short TGVAOverP
	jmp	short TGVAGlbInstP

TGVAAns3:
	cmp	al,02h
	je	short TGVAOverP
TGVALocP:
	pop	eax
	jmp	TGVLocal

TGVAOverP:
	pop	eax
	jmp	TGVOverLap

EndProc _TestGlobalV86Mem

;**
;
; TestInstanceReg - Test if indicated region is an instance region
;
; ENTRY:
;	ECX = Page #
;	EAX = Offset in page of first byte of region to check
;	ESI = Offset in page of End byte of region to check
;
; EXIT:
;	Carry Set
;	    Region is Instance region
;	Carry Clear
;	    Region is NOT Instance region
; USES:
;	Flags
;
BeginProc TestInstanceReg

	pushad
	cmp	Inst_Page_Owner[ecx*4],0; Instance page?
	je	short TIRDone		; No, Carry clear if jump
	mov	ebx,ecx
	mov	edx, Instance_Map_Table_Ptr[ecx*4]
	movzx	ecx, Instance_Map_Table_Size[ecx]
	or	ecx,ecx
	jz	short TIRDone		; Carry clear if jump
	shl	ebx,12
TIRLoop:
	push	ecx
	mov	edi,[edx.IMap_VM_Address]
	movzx	ecx,[edx.IMap_Lead_Byte_Count]
	add	cx,[edx.IMap_Field_Length] ; ECX is length
	add	ecx,edi 		; Addr of byte after instance
	sub	edi,ebx 		; Convert to page offsets
	sub	ecx,ebx
	dec	ecx			; make Inclusive range
    ;
    ; Instance region edi-ecx (Inclusive)
    ; Test     region eax-esi (Inclusive)
    ;
	cmp	esi,edi
	jb	short TIRNext		; Test ends before instance starts
	cmp	eax,ecx
	ja	short TIRNext		; Test starts after instance ends
	stc				; Overlaps instance data
	pop	ecx
	jmp	short TIRDone

TIRNext:
	pop	ecx
	add	edx, size Instance_Map_struc
	loop	TIRLoop
	clc				; No instance overlap
TIRDone:
	popad
	ret

EndProc TestInstanceReg


;
; _MapIntoV86(hMem,VMHandle,VMLinPgNum,nPages,PageOff,flags)
;
;  Map a handle into a VM
;
;
BeginProc _MapIntoV86,SERVICE
	enter	12,0

MIVhMem   equ	dword ptr [ebp+8]
MIVVMHand equ	dword ptr [ebp+12]
MIVLPg	  equ	dword ptr [ebp+16]
MIVnPages equ	dword ptr [ebp+20]
MIVpOff   equ	dword ptr [ebp+24]
MIVflags  equ	dword ptr [ebp+28]

MIVFTEbs  equ	dword ptr [ebp-4]
MIVHandSz equ	dword ptr [ebp-8]
MIVFlgs   equ	dword ptr [ebp-12]

MIVBegCrit	EQU	00000000000000000000000000000001B


	push	esi
	push	edi
	push	ebx
	xor	eax,eax
	mov	MIVFlgs,eax
IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	MIVflags,(NOT(PageDEBUGNulFault))
	jz	short MIV10
	debug_out "Bad flags _MapIntoV86"
MIV10:
ENDIF
    ;
    ; Validate handle
    ;
	mov	esi,MIVhMem

	cmp	esi,[NulPageHandle]
	jz	DEBFAR MIVNulPg1

	Assert_Mem_Handle esi
IFDEF DEBUG
	jnc	short MIV13
	debug_out "Invalid handle #esi _MapIntoV86"
MIV13:
ENDIF
	jc	MIVFail
	mov	eax,[esi.HandSize4k]
	or	eax,eax
	jz	MIVFail

	mov	MIVHandSz,eax
    ;
    ; Check that we aren't running off the end of the handle
    ;
	mov	edi,[esi.HandFTEPtr]
	mov	MIVFTEbs,edi		; Assume skip = 0

	mov	ecx,MIVpOff
	jecxz	short MIVNoSkp

	cmp	ecx,MIVHandSz
IFDEF DEBUG
	jb	short MIV15
	debug_out "Bad offset argument _MapIntoV86"
MIV15:
ENDIF
	jae	MIVFail

	PageFTEIndextoSz ecx

	add	edi,ecx

	mov	MIVFTEbs,edi		; Map starts at this FTE
MIVNoSkp:
	mov	ecx,MIVnPages
	add	ecx,MIVpOff

	cmp	ecx,MIVHandSz
IFDEF DEBUG
	jbe	short MIV20
	debug_out "Bad nPages argument _MapIntoV86"
MIV20:
ENDIF
	ja	MIVFail

	mov	ecx,MIVnPages
IFDEF DEBUG
	or	ecx,ecx
	jnz	short MIV40
	debug_out "0 nPages _MapIntoV86"
MIV40:
ENDIF
	or	ecx,ecx
	jz	MIVOK

MIVNulPg1:
	mov	ebx,MIVVMHand

	Assert_VM_Handle ebx
    ;
    ; Validate linear page
    ;
	mov	edi,MIVLPg
	mov	ecx,edi

	cmp	edi,[MMGR_MinPgPage]	; Too Low?
	jb	MIVFail1		; Yes, gag

	add	ecx,MIVnPages
	cmp	ecx,NOWRAP_MAX_V86_PAGE ; In range?
	ja	MIVFail1		; No, gag

	cmp	edi,[First_VM_Page]	; Does range try to span First_VM_Page?
	jae	short MIVRngOK		; No
	cmp	ecx,[First_VM_Page]
IFDEF DEBUG
	jbe	short MIV45
	debug_out "Range spans FirstV86Page _MapIntoV86"
MIV45:
ENDIF
	ja	MIVFail 		; Yes, gag
MIVRngOK:
    ;
    ; Make sure range doesn't overlap instance pages
    ;
	cmp	edi,MAX_INST_PAGES
	jae	short MIVNotInstpg
	mov	edx,MIVnPages
	sub	ecx,MAX_INST_PAGES
	jbe	short MIVNoTrm
	sub	edx,ecx
	jbe	short MIVNotInstpg
MIVNoTrm:
	mov	ecx,edx
	lea	edi,Inst_Page_Owner[edi*4]
	cld
	xor	eax,eax
	repe	scasd
IFDEF DEBUG
	je	short MIV48
	debug_out "Range overlaps instance pages _MapIntoV86"
MIV48:
ENDIF
	jne	MIVFail
	mov	edi,MIVLPg
MIVNotInstpg:
	shl	edi,2			; 4 bytes per page in Page Table
	add	edi,[ebx.CB_PgTable_ptr]; EDI = linear addr of first PTE
	mov	ecx,MIVnPages
	cmp	esi,[NulPageHandle]	; Nul page?
	jz	MIVNulPg2		; Yes
	mov	edx,MIVLPg
	mov	esi,MIVFTEbs		; Map starts at this FTE
    ;
    ; See if the handle range being mapped is LOCKED. If it is, do not need
    ;	to go into critical section, else we do.
    ;
	cmp	[MMGR_InitComplete],0	; Call?
	je	short MIVSkipCrit	; No
	TestMem [esi.FTEFlags],PageFixedPg
	jnz	short MIVSkipCrit	; Fixed pages are always locked
	push	esi
	push	ecx
MIVChkCrit:
	testmem [esi.FTEPhysEntry],P_PRES
	jz	short MIVSetCrit
	cmp	[esi.FTELockCnt],0
	je	short MIVSetCrit
	add	esi,SIZE PageFTE
	loop	MIVChkCrit
	jmp	short MIVSkipCritP

MIVSetCrit:
	SetFlag MIVFlgs, MIVBegCrit

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

MIVSkipCritP:
	pop	ecx
	pop	esi
MIVSkipCrit:
	call	MapLockHandle
IFDEF DEBUG
	jnc	short MIV50
	debug_out "Couldn't lock Pages for map _MapIntoV86"
MIV50:
ENDIF
	jc	DEBFAR MIVFail
	mov	edx,esi 		; edx -> FTEs
	mov	esi,edi
MIVSetMpLp:
	cld
	lodsd
	call	UnmapPage
	mov	eax,edi
	add	eax,V86MAPALIASBASE * 4
IFDEF DEBUG
	cmp	dword ptr [eax],0
	je	short MIV225
	debug_out "V86 alias entry at #EDI is not 0 _MapIntoV86"
MIV225:
ENDIF
	push	[edx.FTEV86MapList]
	mov	[edx.FTEV86MapList],eax
	pop	dword ptr [eax]
	testmem [edx.FTEPhysEntry],P_PRES
	jz	short MIVSusMap
	mov	eax,[edx.FTEPhysEntry]	; Phys addr of this page
MIVSusCont:
	stosd
	setflag [edx.FTEFlags],PageV86Maped
	add	edx,SIZE PageFTE
	loop	MIVSetMpLp
MIVFlsh:
	cmp	MIVLPg,WRAP_AREA_LOW_PAGE
	jae	short MIVSkipWrapRst
	call	MMGR_Reset_Wrap
MIVSkipWrapRst:
	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  appear
MIVOK:
	xor	eax,eax
	dec	eax
MIVDone:
	TestMem MIVFlgs, MIVBegCrit
	jz	short MIVSkipCritL

	VMMCall End_Critical_Section

MIVSkipCritL:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

MIVSusMap:
	mov	eax,edx
	sub	eax,[PageFTE_Base]
	shl	eax,12
	or	eax,PgT_RELOCK
	jmp	short MIVSusCont

MIVNulPg2:
   ; EBX = VM Handle
   ;
   ; No need to update FTEV86MapList on NUL handle since it is PageFixedPg
   ;
	mov	edx,[esi.HandFTEPtr]
	mov	edx,[edx.FTEPhysEntry]
IFDEF DEBUG
	testmem MIVflags,PageDEBUGNulFault ; Want a fault if touched?
	jz	short MIV100		; No
	cmp	[DebugNulFault],0	; Enabled?
	je	short MIV100		; No, ignore bit
	and	edx,NOT P_PRES		; Make it not present
MIV100:
ENDIF
	mov	esi,edi
MIVNulMpLp:
	cld
	lodsd
	call	UnmapPage
	mov	eax,edx
	stosd
	loop	MIVNulMpLp
	jmp	short MIVFlsh

MIVFail1:
	debug_out "_MapIntoV86 linear page Out of bounds range, page #ecx"
MIVFail:
	xor	eax,eax
	jmp	short MIVDone

EndProc   _MapIntoV86

;
; MapLockHandle Lock a region for mapping into a VM
;
; ENTRY:
;	EBX is VM Handle associated with map
;	ESI -> First FTE of page to lock for mapping
;	EDX = VM Linear Page # where ESI will be mapped
;	ECX = count of pages to lock for mapping
; EXIT:
;	Carry set
;	    Couldn't lock or region invalid
;	Carry clear
;	    region locked
;
; USES: ALL but EDX,ECX,EBX,ESI,EDI
;
BeginProc MapLockHandle

	push	ebx
	push	edi
	push	esi
	push	ecx
	push	edx

	Assert_VM_Handle ebx

	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
IFDEF DEBUG
	jz	SHORT MHL05
	debug_out "MapLockHandle called with non-executeable VM handle"
MHL05:
ENDIF
	jnz	MLHLFail		; Carry is clear if jump....

	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jz	MLHLSuccess

    ;
    ; First validate region
    ;
MLHVldLp:
	cmp	esi,[EndFTEs]
	cmc
IFDEF DEBUG
	jnc	short MLH10
	debug_out "Invalid map region 1 MapLockHandle"
MLH10:
ENDIF
	jc	MLHDone
	bt	[esi.FTEFlags],PageFreeBit
IFDEF DEBUG
	jnc	short MLH20
	debug_out "Invalid map region 2 MapLockHandle"
MLH20:
ENDIF
	jc	MLHDone
	add	esi,SIZE PageFTE
	loop	MLHVldLp

	pop	edx
	pop	ecx
	pop	esi
	push	esi
	push	ecx
	push	edx
    ;
    ; Now lock the region
    ;
MLHLkLp:
	testmem [esi.FTEFlags],(PageFixedPg)
	jnz	MLHIsLocked
IFDEF DEBUG
	cmp	[PagerType],0
	jne	short MHL01
	debug_out "MapLockHandle called when PagerType == 0"
MHL01:
ENDIF
	testmem [esi.FTEPhysEntry],P_PRES
	jnz	short MLHIncLockCheck
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Pager type irrelevant?
	jnz	short MHLSkipTypeChk1	; Yes
	cmp	[PagerType],3		; Smart pager?
	je	MLHIsLocked		; Yes, do nothing, leave it not present
MHLSkipTypeChk1:
	push	1			; Assume locking
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jz	short MHLLockIt
	mov	edx,dword ptr [esp+4]	; Start V86 page #
	mov	eax,ecx 		; Count left
	sub	eax,dword ptr [esp+8]
	neg	eax			; Count done
	add	edx,eax 		; V86 page # of this page
	mov	eax,edx
	and	eax,0000001Fh		; Bit index in DWORD
	shr	edx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][edx*4],eax ; Do the lock?
	jnc	short MHLLockIt 	; Yes
	xor	eax,eax
	mov	dword ptr [esp],eax	; Not locking
	jmp	short MHLNoLockIt

MHLLockIt:
	mov	eax,PageLocked		; Page will be locked
MHLNoLockIt:
	call	Alloc_Demand_Page
	pop	eax
	jc	DEBFAR MLHLockUndo
	mov	[esi.FTELockCnt],ax
	setflag [esi.FTEPhysEntry],(P_AVAIL)
	mov	[MMGR_BusyFTE],0
	jmp	short MLHIsLocked

MLHIncLockCheck:
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Pager type irrelevant?
	jnz	short MHLSkipTypeChk2	; Yes
	cmp	[PagerType],3		; Smart pager?
	je	short MLHIsLocked	; Yes, do nothing, don't inc lock count
MHLSkipTypeChk2:
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jz	short MHLDoLock
	mov	edx,dword ptr [esp]	; Start V86 page #
	mov	eax,ecx 		; Count left
	sub	eax,dword ptr [esp+4]
	neg	eax			; Count done
	add	edx,eax 		; V86 page # of this page
	mov	eax,edx
	and	eax,0000001Fh		; Bit index in DWORD
	shr	edx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][edx*4],eax ; Do the lock?
	jc	short MLHIsLocked	; No, don't inc lock count
MHLDoLock:
	cmp	[esi.FTELockCnt],0
	jnz	short MLHIncLock
	cmp	[Unlock_Count],MMGR_UNLOCK_RESERVE+1
	jb	short MLHLockUndo
	dec	[Unlock_Count]
	xchg	esi,edi
	call	LRUUnlinkFTE		; Take off LRU list
	xchg	esi,edi
MLHIncLock:
	inc	[esi.FTELockCnt]
MLHIsLocked:
IFDEF DEBUG
	call	Debug_UpdateFTEDisp
ENDIF
	add	esi,SIZE PageFTE
	dec	ecx
	jnz	MLHLkLp
	clc
MLHDone:
	pop	edx
	pop	ecx
	pop	esi
	pop	edi
	pop	ebx
	ret

MLHLockUndo:
	pop	edx
	pop	ecx
	pop	edi
	push	edi
	push	ecx
	push	edx
    ;
    ; edi is start FTE, esi is where we stopped, undo the locks we did
    ;	up to, but not including, esi
    ;
	mov	ecx,esi
	sub	ecx,edi
	jbe	short MLHLFail		; Nothing to undo

	SztoPageFTEIndex ecx		; Convert to count of FTEs

	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jz	short MHLUnDoLockAll
	push	ecx			; Save total count to do
MHLUnDoLockOne:
	mov	edx,dword ptr [esp+4]	; Start V86 page #
	mov	eax,ecx 		; Count left
	sub	eax,dword ptr [esp]
	neg	eax			; Count done
	add	edx,eax 		; V86 page # of this page
	mov	eax,edx
	and	eax,0000001Fh		; Bit index in DWORD
	shr	edx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][edx*4],eax ; UnDo the lock?
	jc	short MHLSkipUnLock	; No, don't Undo
	push	ecx
	mov	ecx,1			; Unlock 1
	xor	edx,edx 		; unlock
	xor	eax,eax 		; Flags
	call	FTELockUnLock
MHLSkipUnLock:
	add	edi,SIZE PageFTE
	pop	ecx
	loop	MHLUnDoLockOne
	pop	eax
	jmp	short MLHLFail

MHLUnDoLockAll:
	xor	edx,edx 		; unlock
	xor	eax,eax 		; Flags
	call	FTELockUnLock
MLHLFail:
	stc
	jmp	short MLHDone

MLHLSuccess:
	clc
	jmp	short MLHDone

EndProc MapLockHandle

;
; _LinMapIntoV86(HLinPgNum,VMHandle,VMLinPgNum,nPages,flags)
;
;  Map a linear address region into a VM
;
;
BeginProc _LinMapIntoV86,SERVICE

	enter	8,0

LMIVHLinPg	    equ   dword ptr [ebp+8]
LMIVVMHand	    equ   dword ptr [ebp+12]
LMIVLPg 	    equ   dword ptr [ebp+16]
LMIVnPages	    equ   dword ptr [ebp+20]
LMIVflags	    equ   dword ptr [ebp+24]

LMIVUsePTE	    equ   dword ptr [ebp-4]
LMIVPflgs	    equ   dword ptr [ebp-8]

LMIVBegCrit	    equ   00000000000000000000000000000001B

	push	esi
	push	edi
	push	ebx
	xor	eax,eax
	mov	LMIVUsePTE,eax
	mov	LMIVPflgs,eax
IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	LMIVflags,0
	jz	short LMIV10
	debug_out "Non zero flags _LinMapIntoV86"
LMIV10:
ENDIF
    ;
    ; Validate nPages != 0
    ;
	cmp	LMIVnPages,0
IFDEF DEBUG
	jnz	short LMIV30
	debug_out "nPages == 0 _LinMapIntoV86"
LMIV30:
ENDIF
	jz	LMIVFail		; Bad argument
    ;
    ; Validate Linear address
    ;
	mov	esi,LMIVHLinPg
	mov	ebx,[VMM_Base]		; Linear address to linear page number
	shr	ebx,12
	cmp	esi,ebx 		; Below system (is phys or VM if so)
	jb	LMIVBelowSys		; Yes, more checking
	mov	eax,[VMM_Size]
	add	eax,ebx 		; End of VMM
	cmp	esi,eax 		; In VMM Region?
	jb	LMIVVMMMem		; Yes
LMIVMMGRMap:
	mov	eax,[PageMgrMapPTESz]
	mov	ebx,[PageMgrMapBase]
	shr	ebx,12			; Linear address to linear page number
	add	eax,ebx
	cmp	esi,ebx
IFDEF DEBUG
	jae	short LMIV400
	debug_out "Lin addr below Map region but not in VMM _LinMapIntoV86"
LMIV400:
ENDIF
	jb	LMIVFail
	cmp	esi,eax
	jae	LMIVHighVM
	add	esi,LMIVnPages
	cmp	esi,eax
IFDEF DEBUG
	jbe	short LMIV420
	debug_out "Range ends above Map region _LinMapIntoV86"
LMIV420:
ENDIF
	ja	LMIVFail

LMIVLinValid:
    ;
    ; Validate the VM handle
    ;
	mov	ebx,LMIVVMHand

	Assert_VM_Handle ebx

    ;
    ; Validate linear page
    ; ESI -> PTEs to copy
    ;
	mov	edi,LMIVLPg
	mov	edx,edi

	cmp	edi,[MMGR_MinPgPage]	; Too Low?
	jb	LMIVFail1		; Yes, gag

	mov	ecx,LMIVnPages
	add	edx,ecx

	cmp	edx,NOWRAP_MAX_V86_PAGE ; In range?
	ja	LMIVFail1		; No, gag

	cmp	edi,[First_VM_Page]	; Does range try to span First_VM_Page?
	jae	short LMIVRngOK 	; No
	cmp	edx,[First_VM_Page]
IFDEF DEBUG
	jbe	short LMIV45
	debug_out "Range spans FirstV86Page _LinMapIntoV86"
LMIV45:
ENDIF
	ja	LMIVFail		; Yes, gag
LMIVRngOK:
    ;
    ; Make sure range doesn't overlap instance pages
    ;
	cmp	edi,MAX_INST_PAGES
	jae	short LMIVNotInstpg
	sub	edx,MAX_INST_PAGES
	jbe	short LMIVNoTrm
	sub	ecx,edx
	jbe	short LMIVNotInstpgCnt
LMIVNoTrm:
	lea	edi,Inst_Page_Owner[edi*4]
	cld
	xor	eax,eax
	repe	scasd
IFDEF DEBUG
	je	short LMIV48
	debug_out "Range overlaps instance pages _LinMapIntoV86"
LMIV48:
ENDIF
	jne	LMIVFail
	mov	edi,LMIVLPg
LMIVNotInstpgCnt:
	mov	ecx,LMIVnPages
LMIVNotInstpg:
	shl	edi,2			; 4 bytes per page in Page Table
	add	edi,[ebx.CB_PgTable_ptr]; EDI = linear addr of first PTE

	mov	esi,LMIVUsePTE
	or	esi,esi
	jnz	LMIVCopyPTE

	mov	esi,LMIVHLinPg
	shl	esi,12

	LmaptoPageFTE esi
    ;
    ; See if the handle range being mapped is LOCKED. If it is, do not need
    ;	to go into critical section, else we do.
    ;
	cmp	[MMGR_InitComplete],0	; Call?
	je	short LMIVSkipCrit	; No
	TestMem [esi.FTEFlags],PageFixedPg
	jnz	short LMIVSkipCrit	; Fixed pages are always locked
	push	esi
	push	ecx
LMIVChkCrit:
	testmem [esi.FTEPhysEntry],P_PRES
	jz	short LMIVSetCrit
	cmp	[esi.FTELockCnt],0
	je	short LMIVSetCrit
	add	esi,SIZE PageFTE
	loop	LMIVChkCrit
	jmp	short LMIVSkipCritP

LMIVSetCrit:
	SetFlag LMIVPflgs, LMIVBegCrit

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

LMIVSkipCritP:
	pop	ecx
	pop	esi
LMIVSkipCrit:
	mov	edx,LMIVLPg
	call	MapLockHandle
IFDEF DEBUG
	jnc	short LMIV430
	debug_out "Couldn't lock Pages for map _LinMapIntoV86"
LMIV430:
ENDIF
	jc	LMIVFail
	mov	edx,esi 		; edx -> FTEs
	mov	esi,edi 		; esi = edi
LMIVSetMpLp:
	cld
	lodsd
	call	UnmapPage
	mov	eax,edi
	add	eax,V86MAPALIASBASE * 4
IFDEF DEBUG
	cmp	dword ptr [eax],0
	je	short LMIV225
	debug_out "V86 alias entry at #EAX is not 0 1 _LinMapIntoV86"
LMIV225:
ENDIF
	push	[edx.FTEV86MapList]
	mov	[edx.FTEV86MapList],eax
	pop	dword ptr [eax]
	testmem [edx.FTEPhysEntry],(P_PRES)
	jz	short LMIVSusMap
	mov	eax,[edx.FTEPhysEntry]	; Phys addr of this page
LMIVSusCont:
	stosd
	setflag [edx.FTEFlags],PageV86Maped
	add	edx,SIZE PageFTE
	loop	LMIVSetMpLp
LMIVFlsh:
	cmp	LMIVLPg,WRAP_AREA_LOW_PAGE
	jae	short LMIVSkipWrapRst
	mov	ebx,LMIVVMHand
	call	MMGR_Reset_Wrap
LMIVSkipWrapRst:
	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  appear
	mov	edx,LMIVLPg		; Return VM map address
LMIVDXSet:
	xor	eax,eax
	dec	eax
LMIVDone:
	TestMem LMIVPflgs, LMIVBegCrit
	jz	short LMIVSkipCritL

	VMMCall End_Critical_Section

LMIVSkipCritL:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

LMIVSusMap:
	mov	eax,edx
	sub	eax,[PageFTE_Base]
	shl	eax,12
	or	eax,PgT_RELOCK
	jmp	short LMIVSusCont

LMIVCopyPTE:
;;;;
%OUT THIS IS BROKEN WITH SMART PAGER TYPE 3 and pageable VMM.
;;;; We are mapping part of VMM
;;;; address space. If this is not present right now, can't set PGt_RELOCK
;;;; because there is no FTE associated with VMM memory.

    ; EBX is VM Handle
	cld
	lodsd
	mov	edx,eax
	mov	eax,dword ptr [edi]
	push	esi
	mov	esi,edi
	add	esi,4
	call	UnmapPage
	pop	esi
	mov	eax,edx
	stosd
	loop	LMIVCopyPTE
	jmp	short LMIVFlsh


LMIVHighVM:
	mov	ebx,[SYS_VM_Handle]
	jmp	short LMIVThis_VMLp

LMIVNotThisOne:
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
IFDEF DEBUG
	jnz	short LMIV80
	debug_out "HlinPgNum > End Map region but not High VM _LinMapIntoV86"
LMIV80:
ENDIF
	jz	LMIVFail
LMIVThis_VMLp:
	mov	edi,[ebx.CB_RHigh_Linear]
	shr	edi,12
	mov	edx,esi
	sub	edx,edi
	jb	short LMIVNotThisOne
	cmp	edx,NOWRAP_MAX_V86_PAGE ; 1 Meg + 64K worth of pages
	jae	short LMIVNotThisOne
IFDEF DEBUG
	push	ebx
	push	edx
	mov	ecx,edx
	mov	eax,LMIVLPg
	mov	ebx,eax
	add	ebx,LMIVnPages
	add	ecx,LMIVnPages
    ;
    ; edx = start page of source
    ; ecx = end page of source
    ; eax = start page of dest
    ; ebx = end page of dest
    ;
	cmp	eax,edx
	je	short LMIVDestSrcOver
	jb	short LMIVDestBelowSrc
LMIVDestAboveSrc:
	cmp	ecx,eax
	ja	short LMIVDestSrcOver
	jmp	short LMIVNoOver

LMIVDestBelowSrc:
	cmp	ebx,edx
	jbe	short LMIVNoOver
LMIVDestSrcOver:
	debug_out "Src Reg #edx->#ecx overlaps dest reg #eax->#ebx _LinMapIntoV86"
LMIVNoOver:
	cmp	eax,[MMGR_MinPgPage]
	jae	short LMIVDestRngOK1
	debug_out "Dest Range < page MMGR_MinPgPage _LinMapIntoV86"
LMIVDestRngOK1:
	cmp	ebx,NOWRAP_MAX_V86_PAGE
	jbe	short LMIVDestRngOK2
	debug_out "Dest Range > page NOWRAP_MAX_V86_PAGE _LinMapIntoV86"
LMIVDestRngOK2:
	cmp	eax,[First_VM_Page]	; Does range try to span First_VM_Page?
	jae	short LMIVDestRngOk3	; No
	cmp	ebx,[First_VM_Page]
	jbe	short LMIVDestRngOk3	; No
	debug_out "Dest Range spans FirstV86Page _LinMapIntoV86"
LMIVDestRngOk3:
	cmp	edx,[MMGR_MinPgPage]
	jae	short LMIVSrcRngOK1
	debug_out "Src Range < page MMGR_MinPgPage _LinMapIntoV86"
LMIVSrcRngOK1:
	cmp	ecx,NOWRAP_MAX_V86_PAGE
	jbe	short LMIVSrcRngOK2
	debug_out "Src Range > page NOWRAP_MAX_V86_PAGE _LinMapIntoV86"
LMIVSrcRngOK2:
	cmp	edx,[First_VM_Page]	; Does range try to span First_VM_Page?
	jae	short LMIVSrcRngOk3    ; No
	cmp	ecx,[First_VM_Page]
	jbe	short LMIVSrcRngOk3    ; No
	debug_out "Src Range spans FirstV86Page _LinMapIntoV86"
LMIVSrcRngOk3:
	pop	edx
	pop	ebx
ENDIF
	mov	esi,edx
	shl	esi,2			; 4 bytes per page in Page Table
	add	esi,[ebx.CB_PgTable_ptr]; ESI = linear addr of first PTE
	mov	ebx,LMIVVMHand
	mov	edi,LMIVLPg
	shl	edi,2			; 4 bytes per page in Page Table
	add	edi,[ebx.CB_PgTable_ptr]; EDI = linear addr of first PTE
	mov	ecx,LMIVnPages
LMIVCopyPTE2:
	cld
	lodsd
	testreg eax,P_PRES
	jnz	LMIVIsPres
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_RELOCK
IFDEF DEBUG
	je	short LMIVD300
	debug_out "Src Range has not present non PG_RELOCK _LinMapIntoV86"
LMIVD300:
ENDIF
	jne	LMIVFail
	mov	edx,eax
	shr	edx,12
	add	edx,[PageFTE_Base]
IFDEF DEBUG
	Assert_PFT_Entry edx
	jc	short LMIV200
	testmem [edx.FTEFlags],(PageFree+PageFixedPg)
	jz	short LMIV210
LMIV200:
	debug_out "Something wrong FTE #edx in PG_RELOCK page _LinPageLock"
LMIV210:
ENDIF
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jnz	short LMIVVMNotSuspMap
	mov	eax,edx
	sub	eax,[PageFTE_Base]
	shl	eax,12
	or	eax,PgT_RELOCK
	jmp	LMIVNoLockHere

LMIVVMNotSuspMap:
	testmem [edx.FTEPhysEntry],(P_PRES)
	jnz	short LMIVVMGotAddr
	xor	eax,eax 		; Assume not locked
	xchg	esi,edx 		; ESI -> FTE for call, save esi in edx
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Pager type irrelevant?
	jnz	short LMIVSkipTypeChka	; Yes
	cmp	[PagerType],3		; Smart pager?
	je	short LMIVDoADP 	; Yes, no lock
LMIVSkipTypeChka:
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jz	short LMIVDoLocka
	push	eax
	push	edx
	mov	edx,LMIVLPg		; Start V86 page #
	mov	eax,ecx 		; Count left
	sub	eax,LMIVnPages
	neg	eax			; Count done
	add	edx,eax 		; V86 page # of this page
	mov	eax,edx
	and	eax,0000001Fh		; Bit index in DWORD
	shr	edx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][edx*4],eax ; Do the lock?
	pop	edx
	pop	eax
	jc	short LMIVDoADP 	; No
LMIVDoLocka:
	mov	eax,PageLocked
LMIVDoADP:
	push	ecx
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short LMIVSkipCrit2	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

LMIVSkipCrit2:
	pop	ecx
	call	Alloc_Demand_Page
	push	ecx
	pushfd
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short LMIVSkipCrit3	; No

	VMMCall End_Critical_Section

LMIVSkipCrit3:
	popfd
	pop	ecx
	xchg	edx,esi 		; Recover regs...
	jc	LMIVFail
	mov	[edx.FTELockCnt],0	; This may not be correct lock count yet
	setflag [edx.FTEPhysEntry],(P_AVAIL)
    ;
    ; Do NOT clear the BUSY bit yet as we are not done with lock count yet
    ;
LMIVVMGotAddr:
	mov	eax,[edx.FTEPhysEntry]
	or	eax,P_AVAIL
LMIVIsPres:
	mov	edx,eax
	mov	eax,dword ptr [edi]
	push	esi
	mov	esi,edi
	add	esi,4
	call	UnmapPage
	pop	esi
	mov	eax,edx

	PhysAddrToFTEPtr edx

	jc	DEBFAR LMIVNoLockHereNoFTE
	testmem [edx.FTEFlags],(PageFixedPg)
	jnz	short LMIVNoLockHere
	testmem [ebx.CB_VM_Status],VMStat_V86IntsLocked ; Pager type irrelevant?
	jnz	short LMIVSkipTypeChk	; Yes
	cmp	[PagerType],3		; Smart pager?
	je	short LMIVNoLockHere	; Yes, no lock
LMIVSkipTypeChk:
	testmem [ebx.CB_VM_Status],VMStat_PageableV86
	jz	short LMIVDoLock
	push	eax
	push	edx
	mov	edx,LMIVLPg		; Start V86 page #
	mov	eax,ecx 		; Count left
	sub	eax,LMIVnPages
	neg	eax			; Count done
	add	edx,eax 		; V86 page # of this page
	mov	eax,edx
	and	eax,0000001Fh		; Bit index in DWORD
	shr	edx,5			; DWORD index
	bt	[ebx.CB_V86PgbleArr][edx*4],eax ; Do the lock?
	pop	edx
	pop	eax
	jc	short LMIVNoLockHere	; No, don't inc lock count
LMIVDoLock:
	inc	[edx.FTELockCnt]
	xchg	edx,edi
	push	eax
	push	edx
	call	LRUUnlinkFTE		; Take off LRU list
	pop	edx
	pop	eax
	xchg	edx,edi
IFDEF DEBUG
	push	esi
	mov	esi,edx
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
LMIVNoLockHere:
	setflag [edx.FTEFlags],PageV86Maped
	mov	[MMGR_BusyFTE],0
	testmem [edx.FTEFlags],(PageFree+PageFixedPg)
	jnz	short LMIVNoLockHereNoFTE
	push	edi
	add	edi,V86MAPALIASBASE * 4
IFDEF DEBUG
	cmp	dword ptr [edi],0
	je	short LMIV230
	debug_out "V86 alias entry at #EDI is not 0 2 _LinMapIntoV86"
LMIV230:
ENDIF
	push	[edx.FTEV86MapList]
	mov	[edx.FTEV86MapList],edi
	pop	dword ptr [edi]
	pop	edi
LMIVNoLockHereNoFTE:
	cld
	stosd
	dec	ecx
	jnz	LMIVCopyPTE2
	jmp	LMIVFlsh

LMIVVMMMem:
    ;
    ; ebx is already set to VMM_Base >> 12
    ;
	mov	eax,[VMM_Size]		; # pages in VMM
	mov	edx,[VMM_PT_Base]	; Lin addr of VMM PTEs
LMIVExamine:
	mov	ecx,LMIVnPages
	sub	esi,ebx 		; ESI is pages into region of start
IFDEF DEBUG
	jae	short LMIV40
	debug_out "page range starts below region _LinMapIntoV86"
LMIV40:
ENDIF
	jb	DEBFAR LMIVFail
	cmp	esi,eax 		; In Region?
IFDEF DEBUG
	jb	short LMIV50
	debug_out "page range starts past end of region _LinMapIntoV86"
LMIV50:
ENDIF
	jae	DEBFAR LMIVFail 	; No
	mov	edi,esi
	add	edi,ecx
	cmp	edi,eax 		; Valid range for region
IFDEF DEBUG
	jbe	short LMIV60
	debug_out "npages overruns region _LinMapIntoV86"
LMIV60:
ENDIF
	ja	DEBFAR LMIVFail 	; No
	shl	esi,2			; 4 bytes per PTE
	add	esi,edx 		; Point to PTEs
	mov	LMIVUsePTE,esi		; Save this pointer for later
LMIVExamLp:
	cld
	lodsd
	testreg eax,P_PRES		; Page present?
IFDEF DEBUG
	jnz	short LMIV70
	debug_out "Not present page in linear range #ecx pages left _LinMapIntoV86"
LMIV70:
ENDIF
	jz	DEBFAR LMIVFail 	; No, range bad
	loop	LMIVExamLp
	jmp	LMIVLinValid


LMIVBelowSys:
	cmp	esi,1024		; In VM memory?
	jb	short LMIVChkV86	; Yes, check things
	mov	eax,[SzPhysToFTE]
	sub	esi,1024		; ESI is pages into region of start
	cmp	esi,eax 		; In Region?
IFDEF DEBUG
	jb	short LMIV110
	debug_out "page range starts past end of Phys region _LinMapIntoV86"
LMIV110:
ENDIF
	jae	DEBFAR LMIVFail 	; No
	mov	edi,esi
	add	edi,LMIVnPages
	cmp	edi,eax 		; Valid range for region
IFDEF DEBUG
	jbe	short LMIV120
	debug_out "npages overruns phys region _LinMapIntoV86"
LMIV120:
ENDIF
	ja	short LMIVFail		; No
	VMMCall _PhysIntoV86,<esi,LMIVVMHand,LMIVLPg,LMIVnPages,0>
	mov	edx,LMIVLPg		; Return VM map address
	jmp	LMIVDone

LMIVChkV86:
	mov	edx,esi 		; Assume OK.
	cmp	esi,NOWRAP_MAX_V86_PAGE ; Valid V86 address?
	jb	LMIVDXSet		; Yes, just return it
	debug_out "_LinMapIntoV86 linear page #esi bad"
IFDEF DEBUG
	jmp	short LMIVFail
ENDIF
LMIVFail1:
	debug_out "_LinMapIntoV86 linear page Out of bounds range, page #ecx"
LMIVFail:
	xor	eax,eax
	jmp	LMIVDone

EndProc   _LinMapIntoV86


;
; _PhysIntoV86(PhysPage,VMHandle,VMLinPgNum,nPages,PageOff,flags)
;
;  Map a physical region into a VM
;
;
BeginProc _PhysIntoV86,SERVICE
	enter	0,0

PIVpPg	  equ	dword ptr [ebp+8]
PIVVMHand equ	dword ptr [ebp+12]
PIVLPg	  equ	dword ptr [ebp+16]
PIVnPages equ	dword ptr [ebp+20]
PIVflags  equ	dword ptr [ebp+24]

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

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	PIVflags,0
	jz	short PIV10
	debug_out "Non-zero flags _PhysIntoV86"
PIV10:
ENDIF

	mov	ebx,PIVVMHand

	Assert_VM_Handle ebx
    ;
    ; Validate linear page arg
    ;
	mov	edi,PIVLPg
	mov	edx,edi

	cmp	edi,[MMGR_MinPgPage]	; Too Low?
	jb	PIVFail1		; Yes, gag

	mov	ecx,PIVnPages
	add	edx,ecx

	cmp	edx,NOWRAP_MAX_V86_PAGE ; In range?
	ja	PIVFail1		; No, gag

	cmp	edi,[First_VM_Page]	; Does range try to span First_VM_Page?
	jae	short PIVRngOK		; No
	cmp	edx,[First_VM_Page]
IFDEF DEBUG
	jbe	short PIV45
	debug_out "Range spans FirstV86Page _PhysIntoV86"
PIV45:
ENDIF
	ja	DEBFAR PIVFail		; Yes, gag
PIVRngOK:
	shl	edi,2			; 4 bytes per page in Page Table
	add	edi,[ebx.CB_PgTable_ptr]; EDI = linear addr of first PTE

IFDEF DEBUG
	or	ecx,ecx
	jnz	short PIV15
	debug_out "_PhysIntoV86 0 nPage count"
PIV15:
ENDIF
	or	ecx,ecx
	jz	DEBFAR PIVOK

	mov	edx,PIVpPg
	shl	edx,12			; Address to correct bits
	or	edx,PgT_SYS + P_AVAIL	; Pages are system
	mov	esi,edi
PIVSetMpLp:
IFDEF DEBUG
	push	edx
	shr	edx,12
	cmp	edx,[MMGR_MinPgPage]
	jae	short PIV30
	debug_out "_PhysIntoV86 Odd phys page #edx < MMGR_MinPgPage"
PIV30:
	shl	edx,12

	PhysAddrToFTEPtr edx

	jc	short PIV40
	cmp	edx,[MMGR_BusyFTE]
	je	short PIV40
	trace_out "_PhysIntoV86 phys addr -> FTE #EDX which is not busy"
	trace_out "    You are trying to PhysIntoV86 memory which the MMGR knows"
	debug_out "    about. This does not work."
PIV40:
	pop	edx
ENDIF
	cld
	lodsd
	push	edx
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_INSTANCE
	pop	edx
	jne	short PIVNotInst
	cmp	[MMGR_InitComplete],0
IFDEF DEBUG
	je	short PIV51
	push	eax
	push	edx
	shr	eax,12
	shr	edx,12
	cmp	edx,eax 	; Same phys page?
	pop	edx
	pop	eax
	je	short PIV50	; Yes, OK
	trace_out "Non-ID map over instnc pg post init complete #EAX <- #EDX _PhysIntoV86"
PIV50:
	cmp	[MMGR_InitComplete],0
PIV51:
ENDIF
	jne	short PIVSkip
PIVInstOK:
	call	UnmapPage
    ;
    ; NOTE that since we KNOW we are before Init Complete, all instance
    ;	pages in the SYS VM are present
    ;
	mov	eax,edx
	and	eax,NOT(PG_TYPE)
	or	eax,PgT_INSTANCE
	jmp	short PIVSkip

PIVNotInst:
	call	UnmapPage
	mov	eax,edx
PIVSkip:
	stosd
	add	edx,4096		; Next phys page
	dec	ecx
	jnz	PIVSetMpLp
	cmp	PIVLPg,WRAP_AREA_LOW_PAGE
	jae	short PIVSkipWrapRst
	call	MMGR_Reset_Wrap
PIVSkipWrapRst:
	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  appear
PIVOK:
	xor	eax,eax
	dec	eax
PIVDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PIVFail1:
	debug_out "_PhysIntoV86 Lin page Out of bounds range, page #edi"
PIVFail:
	xor	eax,eax
	jmp	short PIVDone

EndProc   _PhysIntoV86


;
; _MapPhysToLinear(PhysAddr,nBytes,flags)
;
;  Get linear address of physical memory
;
;
BeginProc _MapPhysToLinear, SERVICE

	enter	20,0

MPLPhysAddr	equ   dword ptr [ebp+8]
MPLnBytes	equ   dword ptr [ebp+12]
MPLflags	equ   dword ptr [ebp+16]

MPLFrstPg	equ   dword ptr [ebp-4]
MPLPgCnt	equ   dword ptr [ebp-8]
MPLResult	equ   dword ptr [ebp-12]
MPLNextExpPg	equ   dword ptr [ebp-16]
MPLFndCnt	equ   dword ptr [ebp-20]

	push	esi
	push	edi
	push	ebx
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short MPLSkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

MPLSkipCrit:
IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	MPLflags,0
	jz	short MPL10
	debug_out "Non-zero flags _MapPhysToLinear"
MPL10:
ENDIF
	mov	eax,MPLPhysAddr 	; Start of request
	mov	ecx,MPLnBytes
	or	ecx,ecx
	jz	MPLZeroCount
	add	ecx,eax 		; End of request
	jc	MPLFail1
	mov	esi,[PhysLinearBase]
	mov	edi,[PhysLinearBaseEnd]
	add	eax,esi 		; Bias up to phys linear BASE region
	jc	MPLSearch
	add	ecx,esi
	jc	MPLSearch
	cmp	eax,edi 		; Region starts above base region?
	jae	MPLSearch		; Yes
	cmp	ecx,edi 		; Straddles end boundary of base region?
	ja	MPLSearchChkRealStupid	; Yes, go see about dup region
    ;
    ; Region falls completely within base region
    ;	EAX contains the linear address, make sure this is present
    ;
	mov	edx,eax
	shr	edx,22			; PD index of start PDE
	add	ecx,(4 * 1024 * 1024) - 1
	shr	ecx,22			; PD index of end PDE
	sub	ecx,edx 		; Count of PDs to check at EDX
	mov	edi,edx
	sub	edi,PHYLINEARBASEPAGEDIRINDX
	shl	edi,22
	or	edi,P_AVAIL + PgT_SYS	; PHYS addr entry for first page of this PDE
	mov	esi,[VMM_PD_Base]
	lea	esi,[esi][edx*4]
MPLCheckPDs:
	testmem [esi],P_PRES
	jnz	short MPLPDIsOK
	push	eax			; Save linear address of start
	push	ecx			; Save count of PDEs
	push	edi			; save PTE value

	VMMCall _PageAllocate,<1,PG_SYS,0,0,0,0,0,PageFixed>

	or	eax,eax
	jz	short MPLFail3P
	mov	eax,[eax.HandFTEPtr]
	mov	eax,[eax.FTEPhysEntry]
	or	eax,P_AVAIL
	mov	dword ptr [esi],eax
IFDEF DEBUG
	push	esi
	push	edx
	sub	esi,[VMM_PD_Base]
	shr	esi,2			; 4 bytes per entry
	mov	edx,esi
	shr	edx,5
	and	esi,0000001Fh
	bts	VMM_PD_Map[edx*4],esi
	pop	edx
	pop	esi
ENDIF
	mov	eax,edi 		; Phys entry for first PTE
	mov	edi,edx 		; Lin addr of page
	mov	ecx,1024		; 1024 PTE per PT page
	cld
IPhysPgLp:
	stosd
	add	eax,4096		; Next page
	loop	IPhysPgLp
	mov	eax,cr3
	mov	cr3,eax
	pop	edi
	pop	ecx
	pop	eax
MPLPDIsOK:
	add	edi,4 * 1024 * 1024	; Next PD linear addr
	add	esi,4			; Next PDE
	loop	MPLCheckPDs
MPLDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short MPLSkipCritL	; No

	VMMCall End_Critical_Section

MPLSkipCritL:
IFDEF DEBUG
	call	Validate_PgDir
ENDIF
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

MPLFail3P:
	pop	eax
	pop	eax
	pop	eax
MPLFail3:
	debug_out "Couldn't allocate PD page table page 1 _MapPhysToLinear"
IFDEF DEBUG
	jmp	MPLFail
ENDIF
MPLFail2:
	trace_out "Range spans base region end and starts in low 1Meg+64k, or"
	debug_out "size of overlap with base region is > 4Meg _MapPhysToLinear"
IFDEF DEBUG
	jmp	short MPLFail
ENDIF
MPLFail4:
	debug_out "Not enough free PD entries to set up map _MapPhysToLinear"
IFDEF DEBUG
	jmp	short MPLFail
ENDIF
MPLFail5:
	debug_out "Couldn't allocate PD page table page 2 _MapPhysToLinear"
IFDEF DEBUG
	jmp	short MPLFail
ENDIF
MPLFail1:
	debug_out "Range exceeds CPU addressability _MapPhysToLinear"
MPLFail:
	xor	eax,eax
	dec	eax
	jmp	MPLDone

;
; we come here with a region that "spans" the end of the base phys linear
; region. This is ok provided the start address is not in the low 1Meg + 64k,
; and the size of the overlap is not > 4Meg. If range is OK, we are going to
; duplicate the part of the region that overlaps the base region, oh well.
;
; esi is lin addr start of base region
; edi is lin addr end of base region
; eax is lin addr base phys lin biased start of requested region
; ecx is lin addr base phys lin biased end of requested region
;
; Know eax < edi
;      ecx > edi
;
MPLSearchChkRealStupid:
	add	esi,110000h		; Page 110h
	cmp	eax,esi
	jb	DEBFAR MPLFail2
	sub	edi,eax 		; Size of base end span overlap
	cmp	edi,(4 * 1024 * 1024)	; > 4Meg?
	ja	DEBFAR MPLFail2 	; Yes, bad
MPLSearch:
	mov	eax,MPLPhysAddr 	; Start of request
	mov	ecx,MPLnBytes
	add	ecx,eax
	add	ecx,4096 - 1		; Round up to next page
	shr	ecx,12
	mov	edx,eax
	and	edx,00000FFFh		; Page offset of address
	mov	MPLResult,edx
	and	eax,0FFFFF000h		; Page addr of first page
	mov	MPLFrstPg,eax
	shr	eax,12			; Page # of first page
	sub	ecx,eax 		; Count of pages to map
	mov	MPLPgCnt,ecx
	mov	esi,[VMM_PD_Base]
	mov	edx,[PhysLinearBaseEnd]
	sub	edx,[PhysLinearBase]
	shr	edx,12			; Size of base phys linear in pages
	add	edx,1024 - 1
	shr	edx,10			; This many pages for base region
	add	edx,PHYLINEARBASEPAGEDIRINDX
	shl	edx,2
	add	esi,edx
	mov	edi,[PhysLinearBaseEnd]
MPLSearchPDLp:
	mov	edx,dword ptr [esi]
	testreg edx,P_PRES
	jz	MPLAllocNewPD
	and	edx,0FFFFF000h		; Mask to phys addr
	add	edx,[PhysLinearBase]
	mov	ecx,1024
MPLScanPTELp:
	mov	eax,dword ptr [edx]
	testreg eax,P_PRES
	jz	MPLStartMap
	and	eax,0FFFFF000H
	cmp	eax,MPLFrstPg
	jne	MPLNextPTE
	push	edi			; Save potential result lin addr
	mov	MPLFndCnt,1
	add	eax,4096
	mov	MPLNextExpPg,eax
	mov	eax,MPLFndCnt
	cmp	eax,MPLPgCnt
	jae	MPLContMapSet
	jmp	short MPLChkStart

MPLCheckPTELp:
	mov	eax,MPLFndCnt
	cmp	eax,MPLPgCnt
	jae	MPLContMapSet
	mov	eax,dword ptr [edx]
	testreg eax,P_PRES
	jz	short MPLContMapSet
	and	eax,0FFFFF000h
	cmp	eax,MPLNextExpPg
	jne	short MPLNoGood
	add	MPLNextExpPg,4096
	inc	MPLFndCnt
MPLChkStart:
	add	edi,4096
	add	edx,4
	loop	MPLCheckPTELp
	mov	eax,esi
	add	eax,4
	cmp	eax,[CurPhysRegPDStart]
	jae	short MPLFail4P
	mov	edx,dword ptr [eax]
	testreg edx,P_PRES
	jz	short MPLContMapSet
	add	esi,4
	and	edx,0FFFFF000h		; Mask to phys addr
	add	edx,[PhysLinearBase]
	mov	ecx,1024
	jmp	short MPLCheckPTELp

MPLFail4P:
	pop	eax
	jmp	MPLFail4

MPLNoGood:
	pop	eax			; Discard saved potential result
MPLNextPTE:
	add	edi,4096
	add	edx,4
	dec	ecx
	jnz	MPLScanPTELp
	jmp	short MPLNextPDLS

MPLNextPD:
	add	edi,4 * 1024 * 1024
MPLNextPDLS:
	add	esi,4
	cmp	esi,[CurPhysRegPDStart]
	jae	MPLFail4
	jmp	MPLSearchPDLp

MPLContMapSet:
	pop	eax
	or	MPLResult,eax
	mov	eax,MPLNextExpPg
	jmp	short MPLContMap

MPLFail5P:
	pop	eax
	jmp	MPLFail5

MPLAllocNewPD:
	sub	esi,4		; Back up to prev PD entry
	xor	ecx,ecx 	; Nothing left in "current" PT
MPLStartMap:
	or	MPLResult,edi
	mov	MPLFndCnt,0
	mov	eax,MPLFrstPg
MPLContMap:
	or	eax,P_AVAIL + PgT_SYS
MPLContMap2:
	mov	edi,MPLPgCnt
	sub	edi,MPLFndCnt
	jbe	short MPLSrchRet
	or	ecx,ecx
	jnz	short MPLSetPTEs
	mov	ecx,esi
	add	ecx,4
	cmp	ecx,[CurPhysRegPDStart]
	jae	MPLFail4
	push	eax

	VMMCall _PageAllocate,<1,PG_SYS,0,0,0,0,0,PageFixed+PageZeroInit>

	or	eax,eax
	jz	short MPLFail5P
	mov	eax,[eax.HandFTEPtr]	; EDX is LADDR of page table page
	mov	eax,[eax.FTEPhysEntry]
	or	eax,P_AVAIL
	add	esi,4
	mov	dword ptr [esi],eax
IFDEF DEBUG
	push	esi
	push	edx
	sub	esi,[VMM_PD_Base]
	shr	esi,2			; 4 bytes per entry
	mov	edx,esi
	shr	edx,5
	and	esi,0000001Fh
	bts	VMM_PD_Map[edx*4],esi
	pop	edx
	pop	esi
ENDIF
	pop	eax
	mov	ecx,1024
MPLSetPTEs:
	cmp	ecx,edi
	jbe	short MPLUseCX
	xchg	ecx,edi
MPLUseCX:
	add	MPLFndCnt,ecx
MPLSetPTELp:
	mov	dword ptr [edx],eax
	add	eax,4096
	add	edx,4
	loop	MPLSetPTELp
	jmp	MPLContMap2

MPLSrchRet:
	mov	eax,MPLResult
	jmp	MPLDone

    ;
    ; For compatibility reasons (with 3.00) we have to support HOSERS who
    ;	call this with the count set to zero. In this case we will simply
    ;	return to the HOSER the linear address of the NUL page handle
    ;
MPLZeroCount:
	debug_out "_MapPhysToLinear zero count, returning LIN addr of NUL handle"
	mov	esi,[NulPageHandle]

	Assert_Mem_Handle esi
IFDEF DEBUG
	jnc	short MPL25
	debug_out "NUL handle is BAD??? _MapPhysToLinear"
MPL25:
ENDIF
	jc	MPLFail

	mov	eax,[esi.HandFTEPtr]

	PageFTEtoLmap eax	; Linear address of handle

	jmp	MPLDone

EndProc _MapPhysToLinear


;******************************************************************************
;
;   _MMGR_DP_Fault - Page in a demand page
;
;   ENTRY:
;	EAX = Faulting linear address (what was in CR2 at fault)
;	EBX = Current VM handle
;	ECX = Page index of fault
;	EDX = Linear address of page table entry
;	EDI -> to IPF_Data structure
;
;   EXIT:
;	Carry Set
;	    Failure
;	Carry Clear
;	    Page now present, ok to continue
;
;   USES:
;	EAX, ECX, EDX, ESI, Flags
;
;******************************************************************************

BeginProc _MMGR_DP_Fault, High_Freq, PUBLIC

	Assert_Cur_VM_Handle ebx

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	inc	[Page_Fault_Busy]
	jz	SHORT Not_Nested_Fault
	Debug_Out "ERROR:  Nested page fault"
	setflag [edi.IPF_Flags],IPF_ReFlt
	stc
	jmp	DEBFAR DPFDone

Not_Nested_Fault:
	cmp	eax,[PageLMapBase]
	jb	DPFatal2
	cmp	eax,[PageLMapEnd]		; AE is not demand
	cmc					; change JAE to JB so carry set
	jc	DEBFAR DPFatal2
	mov	esi,eax

	LmaptoPageFTE esi

IFDEF DEBUG
	bt	[esi.FTEFlags],PageFreeBit
	jnc	short DPF08
	debug_out "Odd case, _MMGR_DP_Fault on free page??????"
DPF08:
	testmem [esi.FTEPhysEntry],(P_PRES)
	jz	short DPF10
	debug_out "Odd case, _MMGR_DP_Fault on present page??????"
DPF10:
ENDIF
	testmem [esi.FTEFlags],(PageFree)
	jnz	DEBFAR DPFatal
	testmem [esi.FTEPhysEntry],(P_PRES)
	jnz	short DPSetPTE
    ;
    ; esi points to PageFTE structure to page in
    ;
	xor	eax,eax 		; Page will not be locked or fixed
	call	Alloc_Demand_Page
	jc	short DPFatal3
	mov	[esi.FTELockCnt],0
	setflag [esi.FTEPhysEntry],(P_AVAIL)
	mov	[MMGR_BusyFTE],0
IFDEF DEBUG
	call	Debug_UpdateFTEDisp9
ENDIF
DPFOK:
	clc
DPFDone:
	lahf
	dec	[Page_Fault_Busy]
	VMMCall End_Critical_Section
	sahf
	ret

DPSetPTE:
    ;
    ; This is in theory unneeded as the lin addr is already present, but
    ;	we'll set it again just to make sure.
    ;
	push	edi
	mov	edi,esi

	PageFTEtoPTEmap edi

	mov	eax,dword ptr [edi]
	testreg eax,P_PRES
	jnz	short DPSIsPrs
	debug_out "Odd, FTE #ESI is present, but PTE for it [#EDI] is not present _MMGR_DP_Fault"
	xor	eax,eax 		; Zero P_ACC and P_DIRTY
DPSIsPrs:
	and	eax,(P_ACC+P_DIRTY)	; Preserve acc and dirty bits
	or	eax,[esi.FTEPhysEntry]
	or	eax,P_AVAIL
	cld
	stosd				; Set PTE
	pop	edi
	jmp	short DPFOK


DPFatal3:
	setflag [edi.IPF_Flags],IPF_PgErr
	trace_out "Alloc_Demand_Page failure"
DPFatal:
	debug_out "Failure paging in FTE #esi in _MMGR_DP_Fault"
IFDEF DEBUG
	jmp	DPFBad
ENDIF

DPFatal2:
IFDEF DEBUG
	mov	ecx,eax
	cmp	eax,(NOWRAP_MAX_V86_PAGE SHL 12)
	jae	NotNULPFault
	mov	edx,eax
	shr	edx,12
	shl	edx,2
	add	edx,[ebx.CB_PgTable_ptr]
	mov	eax,dword ptr [edx]
	shr	eax,12
	mov	esi,[NulPageHandle]
	mov	esi,[esi.HandFTEPtr]
	mov	esi,[esi.FTEPhysEntry]
	shr	esi,12
	cmp	esi,eax
	jne	NotNULPFault

	Trace_Out "_MMGR_DP_Fault on not present NUL page. VM #EBX has touched"
	Trace_Out "    invalid memory at #ECX which WIN386 is trying to detect."
	Trace_Out "    Report this problem to winbug, then try putting"
	Trace_Out " "
	Trace_Out "      DEBUGNULFAULT=FALSE"
	Trace_Out " "
	Trace_Out "    in the [386ENH] section of SYSTEM.INI. This should"
	Trace_Out "    allow the app to run under the DEBUG release without"
	Trace_Out "    tripping this detection."
	Trace_Out " "
	Debug_Out "    Just type G to proceed."

	setflag [edx], P_PRES
	jmp	DPFOK

NotNULPFault:
	Debug_Out "Page fault - Unknown page at #ECX in _MMGR_DP_Fault can't handle"
DPFD33:
ENDIF
DPFBad:
	stc
	jmp	DPFDone

EndProc _MMGR_DP_Fault


;******************************************************************************
;
;   VMPFault  Page fault handler for PG_RELOCK pages in "suspended" VMs
;		 and/or normal VMs if PagerType == 3 (demand paged VMs)
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Faulting linear address (what was in CR2 at fault)
;	EBX = Current VM handle
;	ECX = Page index of fault
;	EDX = Linear address of page table entry
;	EDI -> to IPF_Data structure
;
;   EXIT:
;	Carry Set
;	    Failure
;	Carry Clear
;	    Page now present, ok to continue
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, Flags
;
;==============================================================================

BeginProc VMPFault, High_Freq, PUBLIC

	push	edi
	call	Map_VM_Page_Fault

	jc	DEBFAR VMSUS_Invalid

	cmp	ecx,[MMGR_MinPgPage]
	jb	DEBFAR VMSUS_Crash

	mov	edi,ecx
	shl	edi,2
	add	edi,[ebx.CB_PgTable_ptr] ; point to PTE

	mov	esi,dword ptr [edi]
	shr	esi,12
	add	esi,[PageFTE_Base]
IFDEF DEBUG
	Assert_PFT_Entry esi
	jc	short VMSUS10
	testmem [esi.FTEFlags],(PageFree+PageFixedPg)
	jz	short VMSUS20
VMSUS10:
	debug_out "Something wrong FTE #esi in PG_RELOCK page VMPFault"
VMSUS20:
ENDIF
	testmem [esi.FTEPhysEntry],(P_PRES)
	jnz	short VMSUSSetPTE
	push	ecx
	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)

	VMMCall Begin_Critical_Section

	pop	ecx
	xor	eax,eax 		; Page will NOT be locked
	call	Alloc_Demand_Page
	jc	DEBFAR VMSUS_Crash1
	mov	[esi.FTELockCnt],0
	setflag [esi.FTEPhysEntry],(P_AVAIL)
	mov	[MMGR_BusyFTE],0
IFDEF DEBUG
	call	Debug_UpdateFTEDisp9
ENDIF

	VMMCall End_Critical_Section

VMSUSSetPTE:
	mov	eax,[esi.FTEPhysEntry]
	or	eax,P_AVAIL
	cld
	stosd
    ;
    ; We must now check if this page is a wrap area page. We may have
    ;	actually faulted on the page in the wrap area. In any event
    ;	we MUST keep the PTEs for wrap pages "in sync" because if we
    ;	ever end up with the wrap page being PG_RELOCK, but the low page
    ;	being present, very BAD things will happen if we fault on the
    ;	RELOCK page in the wrap area.
    ;
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_NoWrap	; Wrap on?
	jnz	short VMSUSNotWrap			; No
	cmp	ecx,WRAP_AREA_LOW_PAGE			; Wrap page?
	jb	short VMSUSUpdWrap			; Yes
VMSUSNotWrap:
	setflag [ebx.CB_MMGR_Flags],CB_MMGR_SusLck
	clc
VMSUSDone:
	pop	edi
	ret

VMSUSUpdWrap:
	mov	dword ptr [edi-4+(WRAP_MAX_V86_PAGE * 4)],eax
	jmp	short VMSUSNotWrap

VMSUS_Crash:
	Debug_Out "ERROR:  RELock fault bad VM page #ecx VMPFault"
IFDEF DEBUG
	jmp	short VMSUS_Crash2
ENDIF

VMSUS_Invalid:
	Debug_Out "ERROR:  RELock fault on non-VM page #ecx"
VMSUS_Crash2:
	pop	edi
	push	edi
	setflag [edi.IPF_Flags],IPF_InvTyp
	jmp	short VMSUSDoCrsh

VMSUS_Crash1:
	trace_out "Alloc_Demand_Page failure"
	Debug_Out "ERROR: Couldn't page in VMPFault"
	pop	edi
	push	edi
	setflag [edi.IPF_Flags],IPF_PgErr

	VMMCall End_Critical_Section

VMSUSDoCrsh:
	stc
	jmp	VMSUSDone

EndProc VMPFault


VMM_CODE_ENDS

END
