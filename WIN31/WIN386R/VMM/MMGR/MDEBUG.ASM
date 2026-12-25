	TITLE	Win386 Memory Manager Debug Routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MDEBUG.ASM - Memory Manager Debug
;
;   Version:  0.00
;
;   Date:     11/20/88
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

	.XLIST
	include VMMSYS.inc
	include debug.inc
	include heapmmgr.inc
	include pagemmgr.inc
	INCLUDE instance.Inc
	include pageswap.inc
	.LIST

VMM_DATA_SEG

Extrn PhysLinearBase:dword
Extrn HeapGHandle:dword
Extrn HeapGBase:dword
Extrn AllocBytesBlks:byte
Extrn AllocByteInit:byte
Extrn MMGRPgFlags:dword
Extrn PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn SzPhysToFTE:dword 	; Size of PhysToFTEMapPtr array
Extrn PageFTE_Base:dword	; Linear address of PageFTE array
Extrn EndFTEs:dword		; Linear address of end of PageFTE array
Extrn PageMgrMapBase:dword	; Linear address of Map region
Extrn PageMgrMapPTEOff:dword	; Linear address of start of PTE for map region
Extrn PageMgrMapPTESz:dword	; Size of map region in 4k pages
Extrn PageMgrHeapPTESz:dword	; Size of heap linear mapping area
Extrn PageLMapBase:dword	; Start of non-heap linear mapping area
Extrn PageLMapPTESz:dword	; Size of non-heap linear mapping area
Extrn PageLMapFTEBase:dword	; Linear address first FTE for Map region
Extrn PageLMapPTEOff:dword	; Offset of PT for map region
Extrn Free_Count:dword		; Number of pages on free list
Extrn Real_Free_Count:dword	; Number of pages ACTUALLY on free list
Extrn Free_List:dword		; Free List
Extrn Unlock_Count:dword	; Number of pages that are unlocked
Extrn Sys_Handle_List:dword	; Pointer to System handle list
Extrn Inst_Page_Owner:dword	; Instance owner list
Extrn Instance_Map_Table_Ptr:dword
Extrn Instance_Map_Table_Size:byte
Extrn VMCBSize:dword		; Size in pages of control block
Extrn HeapHandStr:byte
Extrn PagerType:byte		; Flag about pager type
Extrn VMM_PD_Base:dword 	; Linear Addr of VMM's Page Directory
Extrn LRUCount:dword
Extrn LRUHiInterval:dword
Extrn LRULoInterval:dword
Extrn LRUCurInterval:dword
Extrn LRULowWater:dword
Extrn LRURateTimeOut:dword
Extrn LRUEnabled:byte
Extrn StartLDTSel:dword
Extrn LDT_Selector:dword
Extrn FreeSentHead:dword	; Head of free Sentinel list
Extrn SzPageFTE:dword		; Variable that contains SIZE PageFTE
Extrn CurPhysRegPDStart:dword
Extrn CurPhysRegPDEnd:dword
Extrn CurPhysRegLPgStart:dword
Extrn CurPhysRegLPgEnd:dword
Extrn FreePhysATStart:dword
Extrn MMGR_MinPgPage:dword	; Min pageable v86 page
Extrn MMGR_BusyFTE:dword
Extrn FTELRUFirst:dword
Extrn FTELRULast:dword

IFDEF DEBUG
Extrn VMM_Init_Count:dword
Extrn VMM_VMM_Count:dword
Extrn ADPOutCntVal:dword
Extrn V86PgOwns:dword
Extrn MMgrInited:byte
Extrn Free_Hold_Count:dword
EXTRN PD0_Debug_Enabled:BYTE

ALIGN 4

PageOutEventHand   dd	   0
DPIStartLinAddr    dd	   0
DPIStartPageFTE    dd	   0

	public EnabPagDisp
EnabPagDisp	db	0

LineCount	db	0
CurCol		db	0
Noisy		db	0
MAXDLINES	EQU	18
OneHandle	db	0

DPINUMCOL	EQU	0
DPIFRSTNUMROW	EQU	2
DPIPGSPERLINE	EQU	64
DPINUMLINES	EQU	19

DPIFirstLine	db	0,DPINUMCOL," Address |                1"
		db	"1111111111111112"
		db	"2222222222222223"
		db	"333333333333333|     ",0

DPINumLine	db	0,DPINUMCOL,"00000000 |",0
DPINumLineLen	equ	($-DPINumLine)-3

DPITrailPad	db	0,DPINUMCOL+DPINumLineLen+DPIPGSPERLINE
		db	'|'
		db	80-(DPINumLineLen+DPIPGSPERLINE+1) dup(' ')
		db	0

DPIBreakLine1	db	0,DPINUMCOL
		db	(DPINumLineLen - 1) dup('=')
		db	'|'
		db	"0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF|     "
		db	0

DPIBreakLine2	db	0,DPINUMCOL
		db	(DPINumLineLen - 1) dup('=')
		db	'|'
		db	DPIPGSPERLINE dup('=')
		db	'|'
		db	80-(DPINumLineLen+DPIPGSPERLINE+1) dup(' ')
		db	0

DPIStatLine1	db	22,0," "
DPILkPg 	db	"22 = Locked           "
DPIPresPgDrt	db	"11 = Present Dirty    "
DPIPresPgCln	db	"00 = Present Clean    "
		db	0
				; Cl Rw
				;--------
DPILockedPos	dw	0116h	; 01 22
DPIPresPgDrtPos dw	1716h	; 23 22

DPIStatLine2	db	23,0," "
DPINotPresDPg	db	254,254," = Not Pres Valid   "
DPINotPresGPg	db	249,249," = Not Pres Invalid "
DPIFreePg	db	"   = Free"
		db	0


ENDIF

VMM_DATA_ENDS

VMM_CODE_SEG

extrn LRUFTEMru:near
extrn LRUUnlinkFTE:near
extrn TransferV86PageBits:near
extrn MakeV86MapsRELOCK:near
extrn PutOnFreeSort:near
IFDEF DEBUG
extrn Debug_Get_Value:near
extrn Debug_Skip_Spaces:near
ENDIF


BeginDoc
;******************************************************************************
;
;   Enable_Touch_1st_Meg
;
;   DESCRIPTION:
;	This service is normally called by using the Begin_Touch_1st_Meg macro
;	by a VxD.  It only has effect under the debug version of windows.  It
;	forces the first page directory entry to
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Enable_Touch_1st_Meg, Async_Service

IFDEF DEBUG
	pushad
	pushfd
	cli

	mov	ebx, [Cur_VM_Handle]
	inc	[ebx.CB_PD0_Enable_Count]

	cmp	[PD0_Debug_Enabled], True
	jne	SHORT ET1M_Exit

	mov	ecx, [PhysLinearBase]
	jecxz	ET1M_Exit

	mov	eax, cr3
	mov	edx, eax			; EDX = Phys addr of page dir
	and	edx, 0FFFFF000h 		; Throw away useless bits
	add	edx, ecx			; EDX = Linear addr of page dir
	or	DWORD PTR [edx][0*4], P_Pres	; Make PD present
	mov	cr3, eax

ET1M_Exit:
	popfd
	popad
ENDIF
;
;   Note:  This RET should be here under both debug and retail.
;
	ret

EndProc Enable_Touch_1st_Meg

;******************************************************************************
;
;   Disable_Touch_1st_Meg
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Disable_Touch_1st_Meg, Async_Service

IFDEF DEBUG
	pushad
	pushfd
	cli

	mov	ebx, [Cur_VM_Handle]
	dec	[ebx.CB_PD0_Enable_Count]
	jnz	SHORT DT1M_Exit

	cmp	[PD0_Debug_Enabled], True
	jne	SHORT DT1M_Exit

	mov	ecx, [PhysLinearBase]
	jecxz	DT1M_Exit

	mov	eax, cr3
	mov	edx, eax			; EDX = Phys addr of page dir
	and	edx, 0FFFFF000h 		; Throw away useless bits
	add	edx, ecx			; EDX = Linear addr of page dir
	and	DWORD PTR [edx][0*4], NOT P_Pres; Make PD present
	mov	cr3, eax

DT1M_Exit:
	popfd
	popad
ENDIF
;
;   Note:  This RET should be here under both debug and retail.
;
	ret

EndProc Disable_Touch_1st_Meg




;**
;
; MMGR_Debug_Info - Display DEBUG info for MMGR
;
; ENTRY:
;	fs:esi		-> Command line string
; EXIT:
;	Carry set
;	    Put up help
;	Carry Clear
;	    OK, done
; USES:
;	ALL
;
BeginProc MMGR_Debug_Info,PUBLIC

IFDEF DEBUG
	mov	al,fs:[esi+1]
	cmp	al,'H'
	jz	short MDIHeap
	cmp	al,'M'
	jz	MDIMM
	cmp	al,'V'
	jz	MDIVM
	cmp	al,'S'
	jz	MDIPFT
	cmp	al,'F'
	jz	MDIFreeList
	cmp	al,'I'
	jz	MDIInst
	cmp	al,'L'
	jz	MDILinPTE
	cmp	al,'O'
	jz	SetPageOut
	cmp	al,'P'
	jz	MDIPhysMap
	cmp	al,'D'
	je	MDIMONOD
MDIBad:
	stc
	jmp	MDIDone

MDIHeap:
	mov	[OneHandle],0
	add	esi,2
	call	Debug_Skip_Spaces
	jz	short MDIHGeneral
	call	Debug_Get_Value
	jc	short MDIBad
	inc	[OneHandle]
	mov	esi,eax
	sub	esi,SIZE HeapArena
	jmp	MDIHeapNewPage

MDIHGeneral:
	mov	eax,[MMGRPgFlags]
	trace_out "MMGRPgFlags - ",NO_EOL
	test	eax,MMGRPF_PagerBusy
	jz	short NoPBus
	trace_out "PAGERBUSY ",NO_EOL
NoPBus:
	test	eax,MMGRPF_HeapBusy
	jz	short NoHBus
	trace_out "HEAPBUSY ",NO_EOL
NoHBus:
	test	eax,MMGRPF_ABNeedGrow
	jz	short NoNG
	trace_out "ABNEEDGRW ",NO_EOL
NoNG:
	test	eax,MMGRPF_WantPgOut
	jz	short NoPO
	trace_out "WANTPAGEOUT ",NO_EOL
NoPO:
	test	eax,MMGRPF_PgOutBusy
	jz	short NoPOB
	trace_out "PAGEOUTBUSY ",NO_EOL
NoPOB:
	test	eax,MMGRPF_GFPRecall
	jz	short NoRec
	trace_out "GFPRecall ",NO_EOL
NoRec:
	test	eax,MMGRPF_PSPhys
	jz	short NoPSP
	trace_out "PgSwpPHYSChng ",NO_EOL
NoPSP:
	test	eax,MMGRPF_LRUBusy
	jz	short NoLRUB
	trace_out "LRUBusy ",NO_EOL
NoLRUB:
	trace_out " "
	cmp	[AllocByteInit],0
	jnz	short MDIHLookLock
	trace_out "AllocateBytes not initialized yet"
	jmp	MDIHDBase

MDIHLookLock:
	mov	edx,offset32 AllocBytesBlks
	mov	ecx,ALLOCBYTESNUMBLKS
	xor	ebx,ebx
MDIABLp:
	mov	eax,[edx.AllocateBytesBase]
	mov	edi,[edx.AllocateBytesCnt]
	trace_out "AllocateBytes Block #BL, FREE BASE #eax, SIZE #EDI"
	or	eax,eax
	jz	short UnusedABBlk
	mov	esi,HeapGBase
	or	esi,esi
	jz	short UnusedABBlk
	add	edi,eax
AbLookLp:
	test	[esi.HeapFlags],HeapFreeBlock
	jnz	short ABNotStrt
	test	[esi.HeapFlags],HeapFrozenBlock
	jz	short ABNotStrt
	push	eax
	push	edx
	mov	eax,esi
	add	eax,SIZE HeapArena
	mov	edx,[esi.HeapByteSize]
	add	edx,eax
	cmp	eax,edi
	jae	short ABNotStrtP
	cmp	edx,dword ptr [esp+4]
	jb	short ABNotStrtP
	trace_out "    This AB block is heap handle at #eax"
	pop	edx
	pop	eax
	jmp	short UnusedABBlk

ABNotStrtP:
	pop	edx
	pop	eax
ABNotStrt:
	test	[esi.HeapFlags],HeapLastBlock
	jnz	short AbNotFound
	push	edx
	mov	edx,[esi.HeapByteSize]
	lea	esi,[esi.edx+SIZE HeapArena]	; Next block
	mov	edx,[esi.HeapFlags]
	and	edx,HeapFlagsSigMask
	cmp	edx,HeapSig
	pop	edx
	je	short AbLookLp
AbNotFound:
	trace_out "    Could not find this AB block in the heap"
UnusedABBlk:
	inc	ebx
	add	edx,SIZE AllocBytesStruc
	dec	ecx
	jnz	MDIABLp
MDIHDBase:
	mov	edx,HeapGHandle
	mov	esi,HeapGBase
	trace_out "Heap page handle = #edx, base = #esi, ",0
	or	edx,edx
	jnz	short MDIHGot
	trace_out "No Heap"
	jmp	MDIDoneOK

MDIHGot:
	Assert_Mem_Handle edx
	jnc	short MDIH10
	trace_out "Heap Handle is not valid...."
	jmp	MDIDoneOK

MDIH10:
	mov	eax,[edx.HandSize4k]
	mov	edx,[edx.HandFTEPtr]
	trace_out "size #eax pgs FTE #EDX"
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to dump heap"

	VMMcall In_Debug_Chr
	jz	MDIDoneOK
	jmp	short MDIHeapNewPage

MDIHeapNextPage:
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	VMMcall In_Debug_Chr
	jz	MDIDoneOK
MDIHeapNewPage:
	mov	[LineCount],0
MDIHeapLoop:
	cmp	[LineCount],MAXDLINES
	ja	short MDIHeapNextPage
	mov	eax,[esi.HeapFlags]
	mov	ecx,[esi.HeapByteSize]
	mov	ebx,[esi.HeapAByteSize]
	mov	edx,[esi.HeapPrevBlock]
	mov	edi,esi
	add	edi,SIZE HeapArena
	trace_out "Heap Handle #edi, Alloc size #ebx, size #ecx, Prev #edx, "
	trace_out "        Flags #eax - ",0
	mov	edx,eax
	and	edx,HeapFlagsSigMask
	cmp	edx,HeapSig
	jz	short MDIHOk
	trace_out "Invalid Signature ERROR"
	jmp	MDIDoneOK

MDIHOk:
	bt	eax,HeapFreeBlockBit
	jnc	short MDIHNotFree
	trace_out "FREE ",0
MDIHNotFree:
	bt	eax,HeapLastBlockBit
	jnc	short MDIHNotLast
	trace_out "LAST ",0
MDIHNotLast:
	bt	eax,HeapFirstBlockBit
	jnc	short MDIHNotFirst
	trace_out "FIRST ",0

MDIHNotFirst:
	bt	eax,HeapFrozenBlockBit
	jnc	short MDIHNotFrozen
	trace_out "FROZEN ",0
MDIHNotFrozen:
	trace_out " "
	bt	eax,HeapFreeBlockBit
	jc	short MDIHNotAlloc
	mov	eax,[esi.HeapEIP]
	trace_out "        Alloc or Realloc by (#EAX) ?EAX"
	inc	[LineCount]
MDIHNotAlloc:
	cmp	[OneHandle],0
	jnz	MDIDoneOK
	bt	[esi.HeapFlags],HeapLastBlockBit
	jc	MDIDoneOK
	lea	esi,[esi.ecx+SIZE HeapArena]	; Next block
	inc	[LineCount]
	inc	[LineCount]
	jmp	MDIHeapLoop

MDIMM:
	mov	[LineCount],0
	mov	[OneHandle],0
	add	esi,2
	call	Debug_Skip_Spaces
	jz	short MDIMMGen
	call	Debug_Get_Value
	jc	MDIBad
	inc	[OneHandle]
	mov	esi,eax 		; eax != 0
	call	DisplayHandle
	jmp	MDIDoneOK

MDIMMGen:
	mov	eax,[FTELRUFirst]
	mov	ecx,[FTELRULast]
	trace_out "FTELRUFirst = #EAX, FTELRULast = #ECX"
	mov	eax,[VMM_Init_Count]
	mov	ecx,[VMM_VMM_Count]
	trace_out "VMM region is #ECX pages, Init region was #EAX pages"
	mov	eax,[PhysToFTEMapPtr]
	mov	ecx,[SzPhysToFTE]
	trace_out "PhysToFTEMap array size #ECX pages starting at #EAX"
	mov	eax,[ADPOutCntVal]
	trace_out "Page Out Count = #EAX pages"
	mov	eax,[MMGR_MinPgPage]
	trace_out "Min Pageable Page = #EAX"
	mov	eax,[PageMgrMapBase]
	mov	ecx,[PageMgrMapPTESz]
	mov	ebx,[PageMgrHeapPTESz]
	trace_out "Map Base #EAX, Total size #ECX pages, Heap MAX #EBX pages"
	xor	eax,eax
	xor	ecx,ecx
	mov	ebx,[FreeSentHead]
	inc	ebx
	jz	short PRLDone		; Empty Sentinel List
	dec	ebx
PRLLp:
	movzx	edx,[ebx.FTEFreeSize]
	add	eax,edx
	cmp	edx,ecx
	jbe	short NotBiggest
	mov	ecx,edx
NotBiggest:
	movzx	edx,[ebx.FTEFreeNext]
	or	edx,edx
	jz	short PRLDone

	PageFTEIndextoSz edx

	add	ebx,edx
	jmp	short PRLLp

PRLDone:
	trace_out "Free linear space #EAX pages, largest free linear block #ECX pages"
	xor	eax,eax
	mov	esi,offset32 HeapHandStr

	Assert_Mem_Handle esi

	jc	short HeapSzDone
	mov	eax,[esi.HandSize4k]
	mov	esi,[esi.HandFTEPtr]
HeapSzDone:
	push	eax
	mov	eax,[StartLDTSel]
	mov	ecx,[LDT_Selector]
	trace_out "LDT selector allocation starts at #AX, LDT selector in LDT is #CX"
	pop	eax
	trace_out "Heap actual size #EAX pages"
	mov	eax,[PageLMapBase]
	mov	ecx,[PageLMapPTESz]
	trace_out "Non-heap Base #EAX, size #ECX pages"
	mov	eax,[Free_Count]
	mov	edx,[Real_Free_Count]
	mov	ecx,[Unlock_Count]
	trace_out "Free Phys Page Count #EAX, Real Free Phys Page Count #EDX"
	mov	eax,[Free_Hold_Count]
	trace_out "Unlocked Phys Page Count #ECX, Free Hold Count #EAX"
	mov	ecx,[VMCBSize]
	trace_out "Control block takes #ECX pages"
	mov	al,[PagerType]
	trace_out "PagerType #AL, 0 - Unknown, 1 None, 2 DOS, 3 HW Direct"
	cmp	[LRUEnabled],0
	je	short NoLRU
	trace_out "LRU Sweep is ENABLED"
	mov	eax,[LRUCount]
	mov	ecx,[LRUHiInterval]
	trace_out "  LRU Count #EAX pages, HI Swp Freq #ECX mSec, LO ",NO_EOL
	mov	ecx,[LRULoInterval]
	trace_out "#ECX mSec"
	mov	edx,[LRUCurInterval]
	mov	eax,[LRULowWater]
	mov	ecx,[LRURateTimeOut]
	trace_out "  LRU Cur Swp Freq #EDX, Low water #EAX pgs, Rate time out #ECX mSec"
	jmp	short FinLRU

NoLRU:
	trace_out "LRU Sweep is DISABLED"
FinLRU:
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to view LRU list ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	MDIMMSysList
	mov	eax,[FTELRUFirst]
	or	eax,[FTELRULast]
	jz	NOLru2
	mov	edi,[FTELRUFirst]
	mov	[LineCount],0
LRULp:
	call	DisplayPFT
	jc	MDIMMSysList
	jz	MDIMMSysList

	FollowFTENextLink edi

	jc	short MDIMMSysList
	jmp	LRULp

NOLru2:
	Trace_Out "   LRU LIST IS EMPTY"
MDIMMSysList:
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to view System handle list ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short MDIMMPhysSent
	mov	[LineCount],0
	mov	esi,[Sys_Handle_List]
	inc	esi
	jnz	short MDIMMHStart
	Trace_Out "System handle list is NULL"
MDIMMHStart:
	dec	esi
MDIMMHLp:
	inc	esi
	jz	short MDIMMPhysSent
	dec	esi
	xor	eax,eax
	call	DisplayHandle
	jc	short MDIMMPhysSent
	jz	short MDIMMPhysSent
	mov	esi,[esi.HandListFlink]
	jmp	short MDIMMHLp

MDIMMPhysSent:
	Trace_Out "ESC to quit, anything else to view PhysToFTEMap Sentinels"
	VMMcall In_Debug_Chr
	jz	MDIDoneOK
	mov	[LineCount],0
	mov	edi,[SzPhysToFTE]
	dec	edi
	shl	edi,2
	add	edi,[PhysToFTEMapPtr]	; Point to last element in array
	mov	ecx,[SzPhysToFTE]
SentLp:
	xor	eax,eax
	mov	esi,edi
	std				; Go backwards
	repe	scasd
	cld
	pushfd
	sub	esi,edi
	cmp	esi,4
	jbe	short NotNulHole
	sub	esi,4
	shr	esi,2
	mov	edx,edi
	add	edx,8
	sub	edx,[PhysToFTEMapPtr]
	shr	edx,2

	trace_out "Non Sentineled 0 entries: Page - #EDX length #ESI"

NotNulHole:
	popfd
	je	short SrchNxt
	mov	esi,dword ptr [edi+4]
	cmp	esi,00100000h
	jae	short SrchNxt
	or	esi,esi
	jz	short SrchNxt
	mov	edx,esi
	dec	esi			; Already loaded the Sentinel
	sub	ecx,esi
	push	ecx
	pushfd
	mov	ebx,edi
	mov	ecx,esi
	shl	esi,2			; Times 4 bytes per array entry
	sub	ebx,esi
	mov	esi,ebx
	add	esi,4
	sub	esi,[PhysToFTEMapPtr]
	shr	esi,2

	trace_out "Sentinel:                 Page - #ESI length #EDX"

	xor	eax,eax
	std				; Go backwards
	repe	scasd
	cld
	je	short SentOK
	trace_out "******** Sentinel DAMAGED range is not all 0 ********"
SentOK:
	cmp	edi,ebx
	je	short SentOK2
	trace_out "******** Sentinel DAMAGED range span doesn't match ********"
SentOK2:
	popfd
	pop	ecx
	jbe	MDIDoneOK
	jmp	SentLp

SrchNxt:
	or	ecx,ecx
	jnz	SentLp
	jmp	MDIDoneOK

MDIVM:
	mov	[LineCount],0
	mov	ebx,[Cur_VM_Handle]
	jmp	short MDIVMStart

MDIVMLp:
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	VMMcall In_Debug_Chr
	jz	MDIVMPgs
	mov	[LineCount],0
MDIVMStart:
	trace_out "VM #EBX MMGR FLAGS - ",NO_EOL
	mov	eax,[ebx.CB_MMGR_Flags]
	test	eax,CB_MMGR_NoWrap
	jz	short WrpX
	trace_out "NOWRAP ",NO_EOL
WrpX:
	test	eax,CB_MMGR_SusLck
	jz	short NoSusLck
	trace_out "SUSLCK ",NO_EOL
NoSusLck:
	test	eax,CB_MMGR_Resumed
	jz	short NotResumed
	trace_out "RESUMED ",NO_EOL
	jmp	short NotSusp
NotResumed:
	trace_out "SUSPENDED ",NO_EOL
NotSusp:
	trace_out " "
	inc	[LineCount]
	trace_out "  Handle List for VM #EBX"
	inc	[LineCount]
	mov	esi,[ebx.CB_MMGR_HandHd]
	inc	esi
	jnz	short MDIVMHStart
	Trace_Out "    VM handle list is NULL"
	inc	[LineCount]
	jmp	short MDIVMNext

MDIVMHLp:
	inc	esi
	jz	short MDIVMNext
MDIVMHStart:
	dec	esi
	xor	eax,eax
	call	DisplayHandle
	jc	short MDIVMNext
	jz	short MDIVMNext
	mov	esi,[esi.HandListFlink]
	jmp	short MDIVMHLp

MDIVMNext:
	Trace_Out " "
	Trace_Out "ESC for next VM, anything else to Print Pageable V86 page list"
	VMMcall In_Debug_Chr
	jz	short MDIVMNext2
	Trace_Out "Pageable V86 Pages for VM #EBX"
	test	[ebx.CB_VM_Status],VMStat_PageableV86
	jz	short NoPGABLE
	xor	edx,edx
	xor	eax,eax
	xor	esi,esi
	mov	ecx,WRAP_MAX_V86_PAGE
DumpArr:
	bt	[ebx.CB_V86PgbleArr][edx*4],eax
	jnc	short NotPgablePg
	trace_out "    Page #ESI is Pageable"
NotPgablePg:
	inc	esi
	inc	eax
	cmp	eax,32
	jb	short Loopit
	xor	eax,eax
	inc	edx
Loopit:
	loop	DumpArr
	jmp	short MDIVMNext2

NoPGABLE:
	Trace_Out "    VM has no pageable V86 Pages"
MDIVMNext2:
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[Cur_VM_Handle]
	jnz	MDIVMLp
MDIVMPgs:
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to Print GLOBAL V86 Page Owners"
	VMMcall In_Debug_Chr
	jz	MDIDoneOK
	mov	[LineCount],0
	mov	eax,NOWRAP_MAX_V86_PAGE - 1
	mov	ecx,NOWRAP_MAX_V86_PAGE
PrntOwns:
	mov	edx,V86PgOwns[eax*4]
	trace_out "    Page #EAX, owner (#EDX) ?EDX"
	inc	[LineCount]
	cmp	[LineCount],MAXDLINES
	jbe	short OwnsCont
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	push	eax
	VMMcall In_Debug_Chr
	pop	eax
	jz	MDIDoneOK
	mov	[LineCount],0
OwnsCont:
	dec	eax
	loop	PrntOwns
	jmp	MDIDoneOK

MDIInst:
	mov	[Noisy],0
MDIILpCont:
	xor	edi,edi
	mov	ecx,MAX_INST_PAGES
	mov	[LineCount],0
MDIILp:
	cmp	[Noisy],0
	jnz	short MDIIDo
	cmp	[LineCount],MAXDLINES
	jbe	short MDIIDo
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	VMMcall In_Debug_Chr
	jz	MDIDoneOK
	mov	[LineCount],0
MDIIDo:
	cmp	Inst_Page_Owner[edi*4],0
	jz	MDIISkip2
	mov	ebx,Inst_Page_Owner[edi*4]

	Assert_VM_handle ebx

	mov	eax,[ebx.CB_VMID]
	trace_out "Instance Page #DI owned by VM #EBX ID #AL"
	inc	[LineCount]

	mov	edx,ebx
	mov	esi,[ebx.CB_PgTable_ptr]
	cmp	edi,WRAP_MAX_V86_PAGE
	jb	short CheckPres
	test	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrap ; Page is mapped?
	jnz	short CheckPres
	trace_out "    Instance Page is in HMA but wrap is ON in owner VM (HMA not mapped)"
	jmp	short IncLn

CheckPres:
	test	dword ptr [esi][edi*4],P_PRES
	jnz	short MIILp2
	trace_out "    Instance Page IS NOT PRESENT in #EBX!!!!!!!"
IncLn:
	inc	[LineCount]
MIILp2:
	VMMCall Get_Next_VM_Handle
	cmp	ebx,edx
	jz	short MIIChkDn
	mov	esi,[ebx.CB_PgTable_ptr]
	test	dword ptr [esi][edi*4],P_PRES
	jz	short MIILp2
	trace_out "    Instance Page IS PRESENT in #EBX!!!!!!!"
	inc	[LineCount]
	jmp	short MIILp2

MIIChkDn:
	push	ecx
	cmp	[Noisy],0
	jz	MDIISkip
	mov	edx, Instance_Map_Table_Ptr[edi*4]
	movzx	ecx, Instance_Map_Table_Size[edi]
	or	ecx,ecx
	jnz	short CIOLp
	trace_out "Instance has 0 Instance_Map_Table_Size"
	inc	[LineCount]
	jmp	short MDIIPause

CIOLp:
	push	ecx
	push	ebx
	push	esi
	mov	eax, [edx.IMap_VM_Address]
	movzx	ecx, [edx.IMap_Lead_Byte_Count]
	movzx	ebx, [edx.IMap_Field_Length]
	mov	esi,ecx
	add	esi,ebx
	trace_out "    VMAddr #eax, #ESI bytes (Ld Bt #CL, Algn Bt #BX)"
	test	[edx.IMap_Flags],IMap_F_Wrap_Pg
	jz	short NotWrp
	trace_out "        Wrap page, VMAddr is in PhysLinear region"
	inc	[LineCount]
NotWrp:
	inc	[LineCount]
	pop	esi
	pop	ebx
	pop	ecx
	add	edx, size Instance_Map_struc
	loop	CIOLp

MDIIPause:
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	VMMcall In_Debug_Chr
	jz	short MDIDoneOKPg
	mov	[LineCount],0
MDIISkip:
	pop	ecx
MDIISkip2:
	inc	edi
	dec	ecx
	jnz	MDIILp
	inc	[Noisy]
	cmp	[Noisy],1
	jne	MDIDoneOK
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to View Detail"
	VMMcall In_Debug_Chr
	jz	MDIDoneOK
	jmp	MDIILpCont

MDIDoneOKPg:
	pop	ecx
	jmp	MDIDoneOK

MDIFreeList:
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
MDIFagain:
	Trace_Out " "
	trace_out "Select desired free list function:"
	trace_out "  [0] Print out free list (including hold count pages)"
	trace_out "  [1] Set Hold Count"
	trace_out "        The free hold count is used to simulate low memory situations."
	trace_out "        The hold count number of pages are 'held' on the free list"
	trace_out "        which means they cannot be allocated and that amount of memory"
	trace_out "        will not be available. NOTE that this value will take time"
	trace_out "        to have effect if there are currently not as many pages on the"
	trace_out "        free list as the hold count is set to. Setting a large number"
	trace_out "        simulates VERY low memory (be very careful with this!)"
	trace_out "        setting of 0 turns feature off."
	trace_out " ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	MDIDoneOK
	cmp	al,'0'
	je	MDIDoFreeList
	cmp	al,'1'
	jne	MDIFagain
NumAgn:
	mov	eax,[Free_Count]
	mov	edx,[Real_Free_Count]
	mov	ecx,[Unlock_Count]
	trace_out "Free Count #EAX, Real Free Count #EDX, Unlock Count #ECX"
	mov	eax,[Free_Hold_Count]
	trace_out "Current free hold count is #EAX"
	trace_out "    New setting (in HEX) ? ",NO_EOL
	xor	ebx,ebx
	xor	ecx,ecx
NextDig:
	VMMcall In_Debug_Chr
	jz	MDIDoneOK
	cmp	al,0Dh
	je	short DigDone
	cmp	al,' '
	je	short NextDig
	VMMcall Out_Debug_Chr
	cmp	al,'0'
	jb	short BadDig
	cmp	al,'9'
	jbe	short GotDigLow
	or	al,20h
	sub	al,'a'
	jc	short BadDig
	cmp	al,'f'-'a'
	ja	short BadDig
	add	al,0Ah
	jmp	short GotDig

GotDigLow:
	sub	al,'0'
GotDig:
	inc	ecx
	shl	ebx,4
	or	bl,al
	jmp	short NextDig

BadDig:
	Trace_Out "  BAD NUMBER"
	jmp	NumAgn

DigDone:
	Trace_Out " "
	or	ecx,ecx
	jz	MDIDoneOK
	mov	[Free_Hold_Count],ebx
	jmp	MDIDoneOK

MDIDoFreeList:
	mov	[LineCount],0
	mov	[CurCol],0
	mov	eax,[Free_Count]
	mov	edx,[Real_Free_Count]
	mov	ecx,[Unlock_Count]
	trace_out "Free Count #EAX, Real Free Count #EDX, Unlock Count #ECX"
	mov	eax,[Free_Hold_Count]
	trace_out "Free Hold Count #EAX"
	inc	[LineCount]
	inc	[LineCount]
	mov	esi,[Free_List]
	cmp	esi,0FFFFFFFFh
	jz	MDIFNullFL
	trace_out "  Pages actually on free list"
	inc	[LineCount]
MDIFLp:
	cmp	esi,0FFFFFFFFh
	jz	AFreeLDone
	cmp	[LineCount],MAXDLINES
	ja	short MDIFPause
	cmp	[CurCol],79 - 6
	jb	short MDIFDo
	Trace_Out " "
	mov	[CurCol],0
	inc	[LineCount]
	jmp	short MDIFLp

MDIFPause:
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	VMMcall In_Debug_Chr
	jz	MDIDoneOK
	mov	[CurCol],0
	mov	[LineCount],0
MDIFDo:
	mov	eax,esi
	sub	eax,[PhysToFTEMapPtr]
	shr	eax,2			; Page #
	push	eax
	shr	eax,16
	trace_out "#AL",0
	pop	eax
	trace_out "#AX ",0
	add	[CurCol],7
MDIFNext:
	mov	esi,[esi]
	jmp	MDIFLp

MDIFNullFL:
	trace_out "  Actual Free List is Null"
	inc	[LineCount]
	jmp	short AFreeLDone

ChkPause:
	cmp	[LineCount],MAXDLINES
	ja	short MDIFPause2
	cmp	[CurCol],79 - 6
	jb	short MDIZret	; Non zero on jump
	Trace_Out " "
	mov	[CurCol],0
	inc	[LineCount]	; Sets non-zero
	jmp	short MDIZret

MDIFPause2:
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	VMMcall In_Debug_Chr
	jz	short MDIZret
	mov	[CurCol],0
	mov	[LineCount],0
MDIZret:
	ret

AFreeLDone:
	trace_out " "
	inc	[LineCount]
	trace_out "  Pages mapped in free Phys regions"
	inc	[LineCount]
	mov	[CurCol],0
	call	ChkPause
	jz	MDIDoneOK
	mov	edx,[CurPhysRegLPgStart]
	cmp	edx,[CurPhysRegLPgEnd]
	jae	MDINullPP
	mov	edi,[CurPhysRegPDStart]
	mov	ecx,[FreePhysATStart]
VFLExamPD:
	mov	esi,dword ptr [edi]
IFDEF DEBUG
	test	esi,P_PRES
	jnz	short VFL50
	debug_out "PDE is not present for free phys region Validate_Free_List"
VFL50:
ENDIF
	and	esi,0FFFFF000h		; Mask to address
	add	esi,[PhysLinearBase]
	lea	esi,[esi][ecx*4]	; Point to first PTE
	sub	ecx,1024
	neg	ecx			; Number of PTEs at ESI
VFLExamPT:
	cld
	lodsd
	test	eax,P_PRES
	jz	short VFLSkipPg
	shr	eax,12
	push	eax
	shr	eax,16
	trace_out "#AL",0
	pop	eax
	trace_out "#AX ",0
	add	[CurCol],7
	call	ChkPause
	jz	MDIDoneOK
VFLSkipPg:
	inc	edx
	loop	VFLExamPT
	cmp	edx,[CurPhysRegLPgEnd]
	jae	short MDIFDone
	add	edi,4
	jmp	VFLExamPD		; ECX is 0

MDINullPP:
	trace_out "    No Free Physical Regions Allocated"
	jmp	MDIDoneOK

MDIFDone:
	trace_out " "
	jmp	MDIDoneOK

MDIPFT:
	mov	[LineCount],0
	mov	[OneHandle],0
	add	esi,2
	call	Debug_Skip_Spaces
	jz	MDIBad
	call	Debug_Get_Value
	jc	MDIBad
	inc	[OneHandle]
	mov	edi,eax
	call	DisplayPFT
	jc	NoHand
	trace_out "ESC to Cancel, anything else to find handle for PFT? ",NO_EOL
	VMMcall In_Debug_Chr
	trace_out " "
	jz	NoHand
	mov	esi,[Sys_Handle_List]
LookSYS:
	inc	esi
	jz	short TryVM
	dec	esi
	mov	ecx,[esi.HandSize4k]
	dec	ecx

	PageFTEIndextoSz ecx

	mov	edx,[esi.HandFTEPtr]
	add	ecx,edx
	cmp	edi,edx
	jb	short NxtHndSys
	cmp	edi,ecx
	jbe	short GotHnd
NxtHndSys:
	mov	esi,[esi.HandListFlink]
	jmp	short LookSYS

TryVM:
	mov	ebx,[Cur_VM_Handle]
NxtVM:
	mov	esi,[ebx.CB_MMGR_HandHd]
	inc	esi
	jz	short SkpVM
	dec	esi
VMSrLp:
	inc	esi
	jz	short SkpVM
	dec	esi
	mov	ecx,[esi.HandSize4k]
	dec	ecx

	PageFTEIndextoSz ecx

	mov	edx,[esi.HandFTEPtr]
	add	ecx,edx
	cmp	edi,edx
	jb	short NxtHndVM
	cmp	edi,ecx
	jbe	short GotHnd
NxtHndVM:
	mov	esi,[esi.HandListFlink]
	jmp	short VMSrLp

SkpVM:
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[Cur_VM_Handle]
	jne	short NxtVM
	trace_out "Could not find memory handle for this PFT"
	jmp	short NoHand

GotHnd:
	trace_out "Memory handle #esi, ",NO_EOL
	sub	edi,edx

	SztoPageFTEIndex edi

	PageFTEtoLmap edx

	shl	edi,12
	add	edx,edi

	trace_out "PFT linear address #edx"
NoHand:
ENDIF
MDIDoneOK:
	clc
MDIDone:
	ret

IFDEF DEBUG

SetPageOut:
	bts	[MMGRPgFlags],MMGRPF_WantPgOutBit
	jmp	short MDIDoneOK

MDILinPTE:
	add	esi,2
	call	Debug_Skip_Spaces
	jz	MDIBad
	call	Debug_Get_Value
	jc	MDIBad
	mov	edx,eax
	shr	edx,22			; EDX = PD entry index
	mov	ecx,[VMM_PD_Base]
	mov	ecx,[ecx][edx*4]
	test	ecx,P_PRES
	jz	NoPDE
	and	ecx,0FFFFF000h
	add	ecx,[PhysLinearBase]
	mov	edx,eax
	and	edx,003FF000h		; Mask to PT index
;;;;	    shr     edx,12
;;;;	    shl     edx,2
	shr	edx,10
	mov	edx,dword ptr [ecx.edx]
	trace_out "Linear address #eax Page table entry is #edx"
	test	edx,P_PRES
	jz	Not_PresPTE
	trace_out "        Page is Present"
	mov	eax,edx
	shr	eax,12
	trace_out "        Physical page #eax"
	shl	eax,12

	PhysAddrToFTEPtr eax

	jc	short NoFTE
	trace_out "        PFT addr #eax"
	jmp	short ShowTypeBits

NoFTE:
	trace_out "        This page does not have a valid back link in the PhysToFTEMap."
	mov	eax,edx
	shr	eax,12
	cmp	eax,[SzPhysToFTE]
	jae	short NotMine
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	mov	eax,dword ptr [eax]
	trace_out "          Content of PhysToFTEMap for this page is #EAX."
	jmp	short ShowTypeBits

NotMine:
	trace_out "          Page is outside the PhysToFTEMap range."
	jmp	short ShowTypeBits

Not_PresPTE:
	trace_out "        Page is NOT Present"
ShowTypeBits:
	mov	eax,edx
	and	eax,PG_TYPE
	shr	eax,9
	or	eax,eax
	jnz	short MType
	trace_out "        Page type PG_VM"
	jmp	DoBits
MType:
	dec	eax
	jnz	short Mt2
	trace_out "        Page type PG_SYS"
	jmp	DoBits

Mt2:
	dec	eax
	jnz	short Mt3
	trace_out "        Page type PG_RESERVED1"
	jmp	DoBits

Mt3:
	dec	eax
	jnz	short Mt4
	trace_out "        Page type PG_PRIVATE"
	jmp	short DoBits

Mt4:
	dec	eax
	jnz	short Mt5
	trace_out "        Page type PG_TRANSFER"
	jmp	short DoBits

Mt5:
	dec	eax
	jnz	short Mt6
	trace_out "        Page type PG_RELOCK"
	test	edx,P_PRES
	jnz	short DoBits
	mov	eax,edx
	shr	eax,12
	add	eax,[PageFTE_Base]
	trace_out "            PFT addr #eax"
	jmp	short DoBits

Mt6:
	dec	eax
	jnz	short Mt7
	trace_out "        Page type PG_INSTANCE"
	jmp	short DoBits

Mt7:
	trace_out "        Page type PG_HOOKED"
DoBits:
	test	edx,P_WRITE
	jz	short NotWrite
	trace_out "        Page is P_WRITE"
	jmp	short ChkUsr

NotWrite:
	trace_out "        Page is NOT P_WRITE"
ChkUsr:
	test	edx,P_USER
	jz	short NotUser
	trace_out "        Page is P_USER"
	jmp	short ChkAcc

NotUser:
	trace_out "        Page is NOT P_USER"
ChkAcc:
	test	edx,P_ACC
	jz	short NotAcc
	trace_out "        Page is P_ACC"
	jmp	short ChkDirt

NotAcc:
	trace_out "        Page is NOT P_ACC"
ChkDirt:
	test	edx,P_DIRTY
	jz	short NotDirt
	trace_out "        Page is P_DIRTY"
	jmp	short PTEDN

NotDirt:
	trace_out "        Page is NOT P_DIRTY"
PTEDN:
	clc
	ret

NoPDE:
	trace_out "Linear address #eax is in a not present Page Directory region"
	clc
	ret

MDIPhysMap:
	add	esi,2
	call	Debug_Skip_Spaces
	jz	MDIBad
	call	Debug_Get_Value
	jc	MDIBad
	mov	edx,eax
	push	eax			; Save complete phys addr
	trace_out "Linear mappings of phys address #eax ",0
	and	edx,0FFFFF000h		; Mask to page #
	shr	eax,12
	trace_out "(physical page #eax)"
	mov	esi,[VMM_PD_Base]
	xor	edi,edi
	mov	ecx,1024
PDScan:
	cld
	lodsd
	test	eax,P_PRES
	jz	short NoPDEHere
	push	ecx
	push	esi
	mov	ecx,1024
	and	eax,0FFFFF000h
	add	eax,[PhysLinearBase]
	mov	esi,eax
PTScan:
	cld
	lodsd
	test	eax,P_PRES
	jz	short NoPTEHere
	and	eax,0FFFFF000h
	cmp	eax,edx
	jne	short NoPTEHere
	mov	eax,dword ptr [esp+8]
	and	eax,00000FFFh
	add	eax,edi
	trace_out "Linear address #eax maps this physical address"
NoPTEHere:
	add	edi,4096
	loop	PTScan
	pop	esi
	pop	ecx
PDECont:
	loop	PDScan
	pop	eax
	clc
	ret

NoPDEHere:
	add	edi,4*1024*1024 	; 4 Meg per PDE
	jmp	short PDECont

MDIMONOD:
	trace_out "ESC to Cancel, E to Enable Display(refresh)"
	trace_out "               D to Disable Display"
	trace_out "   If enabled, P for Prev, N for Next"
	trace_out " ?",NO_EOL
	VMMcall In_Debug_Chr
	trace_out " "
	jz	MDIDoneOK
	or	al,20H
	cmp	al,'e'
	je	short MDIMEnable
	cmp	al,'d'
	je	short MDIMDisable
	cmp	al,'n'
	je	short MDIMNext
	cmp	al,'p'
	je	MDIMPrev
MDIMStatus:
	cmp	[EnabPagDisp],0
	je	short MDIMIsOff
	trace_out "Paging Display on MONOCHROME monitor is Enabled"
	jmp	MDIDoneOK

MDIMIsOff:
	trace_out "Paging Display on MONOCHROME monitor is disabled"
	jmp	MDIDoneOK

	PUBLIC	MDIMEnable
MDIMEnable:
	cmp	[MMgrInited],4
	jb	short MDIMStatus
	cmp	[EnabPagDisp],0
	jne	short MDIRefresh
	inc	[EnabPagDisp]
MDIRefresh:
	VMMcall Clear_Mono_Screen
	call	Debug_DispPgInfo
	jmp	short MDIMStatus

MDIMDisable:
	mov	[EnabPagDisp],0
	VMMcall Clear_Mono_Screen
	jmp	short MDIMStatus

MDIMNext:
	call	MDIMSetMaxRange
MDIMDoNext:
	add	edx,DPIPGSPERLINE * 4096
	cmp	edx,edi
	ja	short NoSet
SetItGo:
	mov	[DPIStartLinAddr],edx

	LmaptoPageFTE edx

	mov	[DPIStartPageFTE],edx
NoSet:
	mov	edx,[DPIStartLinAddr]
	call	Debug_DispPgInfo
PrmptAgn:
	trace_out "ESC to Cancel, P for Prev, N for Next ? ", NO_EOL
	VMMcall In_Debug_Chr
	trace_out " "
	jz	MDIDoneOK
	or	al,20H
	cmp	al,'n'
	je	short MDIMDoNext
	cmp	al,'p'
	je	short MDIMDoPrev
	jmp	short PrmptAgn

MDIMPrev:
	call	MDIMSetMaxRange
MDIMDoPrev:
	sub	edx,DPIPGSPERLINE * 4096
	cmp	edx,esi
	jb	short NoSet
	jmp	short SetItGo

MDIMSetMaxRange:
	mov	esi,[PageLMapBase]
	mov	edi,esi
	mov	ecx,[PageLMapPTESz]
	shl	ecx,12
	add	edi,ecx
	sub	edi,DPIPGSPERLINE * DPINUMLINES * 4096
	mov	edx,[DPIStartLinAddr]
	ret

ENDIF

EndProc MMGR_Debug_Info


IFDEF DEBUG

;**
; SchedPageOut - This is called at the start of all service entries into the
;		 MMGR, usefull for hanging ASYNC scheduled stuff off of.
;
;		CURRENTLY UNUSED
;
; ENTRY:
;	None
;
; EXIT:
;	None
;
; USES:
;	None
;
BeginProc SchedPageOut,PUBLIC

	pushfd
	bt	[MMGRPgFlags],MMGRPF_WantPgOutBit
	jc	short SchedIt
SPODone:
	popfd
	ret

SchedIt:
	cmp	[PageOutEventHand],0
	jne	short SPODone
	pushad

	VMMCall Get_SYS_VM_Handle

	xor	eax,eax
	mov	ecx, PEF_Wait_For_STI + PEF_Wait_Not_Crit
	xor	edx,edx
	mov	esi,offset32 DoPageOut_Event

	VMMCall Call_Priority_VM_Event

	mov	[PageOutEventHand],esi
	popad
	jmp	short SPODone

EndProc SchedPageOut

BeginProc DoPageOut_Event

	xor	eax,eax
	xchg	eax,[PageOutEventHand]
	call	DoPageOut
	ret

EndProc DoPageOut_Event

BeginProc DoPageOut, PUBLIC

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	btr	[MMGRPgFlags],MMGRPF_WantPgOutBit
	jnc	DPODonePass
	bts	[MMGRPgFlags],MMGRPF_PgOutBusyBit
	jc	DPODonePass
	cmp	[PagerType],2
	jb	DPOSrchDonePass

	VxDcall PageSwap_Test_IO_Valid

	jnc	short DPOSearch
	bts	[MMGRPgFlags],MMGRPF_WantPgOutBit
	jmp	DPOSrchDonePass

DPOSearch:
	mov	edi,[SzPhysToFTE]
	dec	edi
	shl	edi,2
	add	edi,[PhysToFTEMapPtr]	; Point to last element in array
	mov	ecx,[SzPhysToFTE]
DPOSrchLp:
	xor	eax,eax
	std				; Go backwards
	repe	scasd
	cld
	je	DPOSrchDoneEAT
	mov	esi,dword ptr [edi+4]
	cmp	esi,00100000h
	jae	short CheckPFT
	or	esi,esi
	jz	DPOSrchNxt
	dec	esi			; Already loaded the Sentinel
	sub	ecx,esi
	jbe	DPOSrchDoneEAT
	shl	esi,2			; Times 4 bytes per array entry
	sub	edi,esi
	jmp	short DPOSrchLp

CheckPFT:
	Assert_PFT_Entry esi

	jc	DPOSrchNxt
	test	[esi.FTEFlags],PageFree + PageFixedPg
	jnz	DPOSrchNxt
	cmp	esi,[MMGR_BusyFTE]
	je	DPOSrchNxt
	test	[esi.FTEPhysEntry],P_PRES
	jz	DPOSrchNxt
	cmp	[esi.FTELockCnt],0
	jnz	DPOSrchNxt
	mov	ebx,esi

	PageFTEtoPTEmap ebx

IFDEF DEBUG
	test	dword ptr [ebx],P_PRES
	jnz	short DPO50
	debug_out "DoPageOut FTE #esi present but #ebx PTE not"
DPO50:
ENDIF
    ;
    ; Page OUT esi
    ;
    ; Must now scan PTs of all non-runnable VMs and VMStat_PageableV86 VMs
    ;	(if PagerType != 3) looking for this phys page and change to not
    ;	present PG_RELOCK type. Also transfer P_DIRTY and P_ACC bits to the
    ;	High memory PTE pointed to by EBX.
    ;
    ; If PagerType == 3 we must scan ALL VMs, not just the non-runable ones
    ;	since VMs are also demand pageable.
    ;
    ; NOTE: We will skip this possibly lengthy scan if the FTE has never
    ;	been mapped into V86 (PageV86Maped bit clear)
    ;
    ; NOTE: The following PageSwap_Out MAY fail. In this case we will have
    ;	made the pages not present in the VM, but it will still be present
    ;	at the high address. This is OK, the LinPageLock done as part of
    ;	_MMGR_Resume_VM will handle this properly.
    ;
	test	[esi.FTEFlags],PageV86Maped
	jz	DPOSkipVMScan
	push	esi			; WARNING!!!!!!!!!!!!!!
	push	ecx			; DO NOT MESS WITH THIS FRAME
	push	edi			; WITHOUT CAREFULLY CHECKING
	push	ebx			; THE CODE BELLOW!!!!!!!!!
	mov	edx,[esi.FTEPhysEntry]
	and	edx,0FFFFF000h		; Phys addr to look for
	mov	edi,esi
	sub	edi,[PageFTE_Base]
	shl	edi,12
	or	edi,PgT_RELOCK		; Value to stuff in PT of any hits
	mov	ebx,[SYS_VM_Handle]
DPOThis_VMLp:
	test	[ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	DPONextVM
	test	[ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jnz	short DPO_NotSusp	; Not suspended, more checks
	test	[ebx.CB_MMGR_Flags],CB_MMGR_SusLck
	jnz	short DPO_ScanVM	; Has pages we must check
    ;
    ; This VM was suspended with nothing locked, all of its interesting
    ;	pages are not present so we do not have to look at it.
    ;
	jmp	DPONextVM

DPO_NotSusp:
	test	[ebx.CB_VM_Status],VMStat_PageableV86
	jnz	short DPO_ScanVM	; Has not pres pages, must scan
    ;
    ; VM is runable, and has no PageableV86 pages if it is VMStat_V86IntsLocked
    ;	then don't scan it cause we know it is all locked regardless of pager
    ;	type.
    ;
	test	[ebx.CB_VM_Status],VMStat_V86IntsLocked
	jnz	DPONextVM
    ;
    ; VM is runable, and has no PageableV86 pages, is NOT VMStat_V86IntsLocked
    ;	If pager type != 3, then no need to scan, it's all locked
    ;
	cmp	[PagerType],3		; Smart Pager?
	jne	DPONextVM		; No VM is all locked, no scan
DPO_ScanVM:
	mov	esi,[MMGR_MinPgPage]
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short DPOWrpst
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
DPOWrpst:
	sub	ecx,esi 		; Count of pages to look at
	shl	esi,2			; 4 bytes per PTE
	add	esi,[ebx.CB_PgTable_ptr] ; point to first PTE
DPO_ScanLP:
	cld
	lodsd
	test	eax,P_PRES
	jz	DPOSkip
	and	eax,0FFFFF000h
	cmp	eax,edx
	je	short DPOReSetPg
	push	edx
	mov	edx,dword ptr [esi - 4]
	and	edx,P_ACC + P_DIRTY	; Isolate dirty and acc bits to
	jz	short DPOSkipTran	; No bits worth transfering

	PhysAddrToFTEPtr eax

	jc	short DPOSkipTran

	PageFTEtoPTEmap eax
    ;
    ; The following instruction will turn of P_ACC and P_DIRTY if they were
    ;	set. This is OK (including DIRTY) because we are going to transfer
    ;	the bits to the high linear address
    ;
	xor	dword ptr [esi - 4], edx
	or	dword ptr [eax], edx
DPOSkipTran:
	pop	edx
	jmp	short DPOSkip

DPOReSetPg:
	mov	eax,dword ptr [esi - 4]
	and	eax,P_ACC + P_DIRTY	; Isolate dirty and acc bits to
					; transfer
	xchg	ebx,dword ptr [esp]
	or	dword ptr [ebx],eax
	xchg	ebx,dword ptr [esp]
	mov	dword ptr [esi - 4],edi
DPOSkip:
	dec	ecx
	jnz	DPO_ScanLP
DPONextVM:
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
	jnz	DPOThis_VMLp
	mov	eax,cr3 		; Flush the TLB and make the pages
	mov	cr3,eax 		;  disappear
	pop	ebx			; PTE ptr for ESI
	pop	edi			; Contin loc in PhysToFTE Arraay
	pop	ecx			; Count for find loop
	pop	esi			; Recover FTE page out ptr
DPOSkipVMScan:
	mov	edx,esi

	PageFTEtoLmap edx

	mov	eax,dword ptr [ebx]
	and	eax,PS_Dirty_Mask
	jz	short NotDirtyPg
	or	[esi.FTEFlags],PageBeenDrty
NotDirtyPg:
	test	[esi.FTEFlags],PageBeenDrty
	jz	short NotDirtyFTE
	or	eax,PS_Ever_Dirty_Mask
	jmp	short DPOFinishOut

NotDirtyFTE:
DPOFinishOut:
	cmp	[MMGR_BusyFTE],0
	je	short SetBsy
	debug_out "An FTE is already marked busy DoPageOut OUT"
SetBsy:
	mov	[MMGR_BusyFTE],esi
	or	[MMGRPgFlags],MMGRPF_PagerBusy
	push	ecx
	push	edi
	push	esi
	push	eax
	push	edx
	mov	edi,esi
	mov	ebx,edi

	PageFTEtoPTEmap ebx

	xor	eax,eax
	inc	eax			; Do not Flush TLB
	call	TransferV86PageBits
	xor	eax,eax
	inc	eax			; Do not Flush TLB
	call	MakeV86MapsRELOCK
	call	LRUUnlinkFTE
	mov	eax,[esi.FTEPhysEntry]
	and	eax,0FFFFF000h		; Phys addr to eax
	and	[esi.FTEPhysEntry],NOT(P_PRES)
	and	[esi.FTEFlags],NOT(PageFirstIn)
	and	dword ptr [ebx], NOT(P_PRES)
	mov	edx,cr3 		; Flush the TLB and make the page
	mov	cr3,edx 		;  disappear
IFDEF DEBUG
	call	Debug_UpdateFTEDisp
ENDIF
	mov	edi,esi
	mov	esi,[PhysLinearBase]
	add	esi, eax		; ESI = Linear addr for pageswap to use
	mov	ecx, eax		; ECX is phys addr we are using
	pop	edx
	pop	eax
	push	ecx			; Save phys addr being used
	test	eax,PS_Ever_Dirty_Mask
	jz	short DPOSkipVXDCall8	; Carry clear if jump, ECX unchanged
	cmp	[PagerType],2
	jb	short DPOSkipVXDCall8	; Carry set if jump

	VXDCall PageSwap_Out

DPOSkipVXDCall8:
	pushfd				; Save carry
	and	[MMGRPgFlags],NOT MMGRPF_PagerBusy
	mov	[MMGR_BusyFTE],0
	test	[MMGRPgFlags],MMGRPF_PSPhys  ; PageSwap supports change?
	jz	short DPONoNewPhysOut	; No.
	and	ecx, 0FFFFF000h 	; Mask to just address bits
	cmp	ecx, dword ptr [esp+4]	; PageSwap changed phys page?
	je	short DPONoNewPhysOut	; No.
    ;
    ; PageSwap changed the physical page to use. Fix up the FTE back link
    ;	and reset [esi.FTEPhysEntry]. Note that this actually means the
    ;	"best candidate" point has changed, but we will ignore this.
    ;
;;;;	    shr     ecx,12
;;;;	    shl     ecx,2
;;;; Combine above, low 12 bits are zero from above AND
	shr	ecx,10
	add	ecx,[PhysToFTEMapPtr]
	mov	dword ptr [ecx],edi	; Set back link
	sub	ecx,[PhysToFTEMapPtr]
;;;;	    shr     ecx,2
;;;;	    shl     ecx,12
;;;; Combine above
	shl	ecx,10			; Note that low 12 bits of ECX are 0.
	and	[edi.FTEPhysEntry],000000FFFh
	or	[edi.FTEPhysEntry],ecx
DPONoNewPhysOut:
	popfd
	pop	esi			; Phys addr (discard this)
	pop	esi
	pop	edi
	pop	ecx
IFDEF DEBUG
	jnc	short DPO60
	debug_out "DoPageOut FTE #esi page out failed"
DPO60:
ENDIF
	jc	short DPOSrchNxtFlshReset
	test	[esi.FTEFlags],PageBeenDrty
	jz	short DPONotOut
	cmp	[PagerType],2
	jb	short DPoNotOut
	or	[esi.FTEFlags],PagePgOut
DPONotOut:
	mov	eax,[esi.FTEPhysEntry]
	and	eax,0FFFFF000h		; Phys addr to eax
	and	[esi.FTEPhysEntry],00000FFEh
	push	edi
	mov	edi,eax
	xor	edx,edx
	inc	edx			; Page is not locked
	call	PutOnFreeSort
	pop	edi
	jmp	short DPOSrchNxt

    ;
    ; PageSwap_Out failed, make the page present again. We don't have
    ;	to reset the VM locations that have been marked PgT_RELOCK, just
    ;	the FTE at EDI and PTE at EBX.
    ;
DPOSrchNxtFlshReset:
	or	[esi.FTEPhysEntry], P_PRES
	or	dword ptr [ebx], P_PRES
	mov	eax,cr3 		; We fiddled some dirty and Acc bits,
	mov	cr3,eax 		;   make sure TLB is flushed
	push	edi
	push	edx
	mov	edi,esi
	call	LRUFTEMru		; Move it to MRU position
	pop	edx
	pop	edi
IFDEF DEBUG
	call	Debug_UpdateFTEDisp
ENDIF
DPOSrchNxt:
	or	ecx,ecx
	jnz	DPOSrchLp		; Too far for loop

DPOSrchDoneEAT:
	btr	[MMGRPgFlags],MMGRPF_PgOutBusyBit
	clc
	jmp	short DPODone

DPOSrchDonePass:
	btr	[MMGRPgFlags],MMGRPF_PgOutBusyBit
DPODonePass:
	stc
DPODone:
	pushfd

	VMMCall End_Critical_Section

	popfd
	ret

EndProc DoPageOut

;**
;
; DisplayHandle
;
; ENTRY:
;	eax == 0 if short form
;	eax != 0 if Long form
;	esi -> PageFTE Handle
;	LineCount set
; EXIT:
;	Carry Set if invalid handle
;	Carry Clear Valid handle displayed
;	    zero set if CANCEL
;	LineCount adjusted
; USES:
;	all but esi,ebx,segs,ebp
;
BeginProc DisplayHandle

	push	esi
	push	ebx
	push	eax
	cmp	[LineCount],MAXDLINES
	jbe	short DHDoHand
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	VMMcall In_Debug_Chr
	jz	DHDoneOK		; Zero set if jump
	mov	[LineCount],0
DHDoHand:
	mov	eax,[esi.PgHndSig]
	mov	ebx,[esi.HandVMHand]
	mov	edi,[esi.HandFTEPtr]
	mov	ecx,[esi.HandListFlink]
	mov	edx,[esi.HandListBlink]
	trace_out "Memory Handle #esi, Sig #EAX, VMHand #EBX, FTEPtr #EDI"
	trace_out "        HandFLink #ECX, HandBLink #EDX",0
	Assert_Mem_Handle esi
	jnc	short DHOk
	trace_out ", INVALID HANDLE"
DHBadSet:
	inc	[LineCount]
	inc	[LineCount]
	jmp	short DHBad

DHOk:
	mov	ecx,[esi.HandSize4k]
	mov	edx,edi
	PageFTEtoLmap edx
	trace_out ", SIZE #ECX, LinAddr #EDX"
	mov	eax,[esi.PgEIP]
	trace_out "        Alloc or Realloc by (#EAX) ?EAX"
	inc	[LineCount]
	inc	[LineCount]
	inc	[LineCount]
	cmp	dword ptr [esp],0
	jz	short DHDoneOKCont
DHPFTLp:
	push	ecx
	call	DisplayPFT
	pop	ecx
	jc	short DHBad
	jz	short DHDoneOK		; CANCEL, ZERO SET
	add	edi,SIZE PageFTE
	loop	DHPFTLp
	xor	eax,eax
DHDoneOKCont:
	inc	eax			; Reset zero
DHDoneOK:
	clc
DHDone:
	pop	ebx
	pop	ebx
	pop	esi
	ret

DHBad:
	stc
	jmp	short DHDone

EndProc DisplayHandle

;**
;
; DisplayPFT
;
; ENTRY:
;	edi -> PageFTE
;	LineCount set
; EXIT:
;	Carry Set if invalid PFT
;	Carry Clear Valid PFT displayed
;	    zero set if CANCEL
;	LineCount adjusted
; USES:
;	all but edi,esi,ebx,segs,ebp
;
BeginProc DisplayPFT

	push	ebx
	cmp	[LineCount],MAXDLINES
	jbe	short DPDo
	Trace_Out " "
	Trace_Out "ESC to quit, anything else to continue"
	VMMcall In_Debug_Chr
	jz	DPDoneOK		; Zero set if jump
	mov	[LineCount],0
DPDo:
	mov	eax,[edi.FTEPhysEntry]
	movzx	ebx,[edi.FTEFlags]
	movzx	ecx,[edi.FTELockCnt]
	trace_out "    PFT #EDI, ",NO_EOL
	test	ebx,PageFreeSent
	jz	short DPNorm
	mov	edx,eax
	shr	edx,16
	trace_out "Free Prev #AX, Free Next #DX, Free Size #CX"
	jmp	DPFin

DPNorm:
	trace_out "PHYSEnt #EAX, Lock Cnt #CX"
	mov	eax,dword ptr [edi.FTENextLRULow]
	movzx	ecx,[edi.FTEHiLnkNibs]
	trace_out "        HiNib #CL, NxtLw #AX, ",NO_EOL
	ror	eax,16
	trace_out "PrvLw #AX, ",NO_EOL
	mov	eax,edi
	push	dword ptr [eax.FTENextLRULow]
	and	dword ptr [esp],0000FFFFh
	movzx	eax,[eax.FTEHiLnkNibs]
	and	eax,0000000Fh
	shl	eax,16
	or	eax,dword ptr [esp]
	lea	esp,[esp+4]
	trace_out "NxtLnk #EAX, ",NO_EOL
	mov	eax,edi
	push	dword ptr [eax.FTEPrevLRULow]
	and	dword ptr [esp],0000FFFFh
	movzx	eax,[eax.FTEHiLnkNibs]
	shr	eax,4
	shl	eax,16
	or	eax,dword ptr [esp]    ; Clears carry
	lea	esp,[esp+4]
	trace_out "PrvLnk #EAX"
	inc	[LineCount]
DPFin:
	trace_out "        Flags #BL - ",0
	Assert_PFT_Entry edi
	jnc	short DPOk
	trace_out "INVALID PFT"
	inc	[LineCount]
	inc	[LineCount]
	jmp	DPBad

DPOk:
	test	ebx,PageFree
	jz	short DPNotFree
	trace_out "FREE ",0
DPNotFree:
	test	ebx,PageFreeSent
	jz	short DPNotFreeSent
	trace_out "SENT ",0
DPNotFreeSent:
	test	ebx,PageFixedPg
	jz	short DPNotFixed
	trace_out "FIX ",0
DPNotFixed:
	test	ebx,PageZrSwpIn
	jz	short DPNotZr
	trace_out "ZEROIN ",0
DPNotZr:
	test	ebx,PageFirstIn
	jz	short DPNotFirstin
	trace_out "FIRSTIN ",0
DPNotFirstin:
	test	ebx,PageV86Maped
	jz	short DPNotV86Mpd
	trace_out "V86MP ",0
DPNotV86Mpd:
	test	ebx,PagePgOut
	jz	short DPNotOut
	trace_out "BEENOUT ",0
DPNotOut:
	test	ebx,PageBeenDrty
	jz	short DPNotDirt
	trace_out "BEENDRTY ",0
DPNotDirt:
	trace_out " "
	inc	[LineCount]
	inc	[LineCount]
	mov	eax,[edi.FTEV86MapList]
	or	eax,eax
	jz	DPDoneOKRst
	mov	ecx,10
V86LstLp:
	or	eax,eax
	jz	DPDoneOKRst
	mov	ebx,eax
	trace_out "        FTEV86MapList #EAX ",NO_EOL
	test	[edi.FTEFlags],PageV86Maped
	jnz	short DoAls
	trace_out "non-zero map list but not V86 mapped"
	inc	[LineCount]
	jmp	DPDoneOKRst

DoAls:
	AliasPtrToVMHnd

	jnc	short PrtVM
	trace_out "INVALID, VM handle is bad"
	inc	[LineCount]
	jmp	DPDoneOKRst

PrtVM:
	trace_out "VM #EBX ",NO_EOL

	mov	edx,eax

	AliasPtrToV86Pg edx

	jnc	short PrtPg
	trace_out "INVALID, VM page number is bad"
	inc	[LineCount]
	jmp	short DPDoneOKRst

PrtPg:
	trace_out "V86 Page #DX"
	inc	[LineCount]
	mov	eax, dword ptr [eax]
	dec	ecx
	jnz	V86LstLp
	trace_out "        FTEV86MapList for PFT has more than 10 entries."
	inc	[LineCount]
DPDoneOKRst:
	xor	eax,eax
	inc	eax			; Reset zero
DPDoneOK:
	clc
DPDone:
	pop	ebx
	ret

DPBad:
	stc
	jmp	short DPDone

EndProc DisplayPFT


;******************************************************************************
;
;   Debug_Get_LDT_Addr
;
;   DESCRIPTION:    Return the linear address and limit of a VM's LDT, is it
;		    has one created.
;
;   ENTRY:	    EBX = VM handle
;
;   EXIT:	    EDX = linear address of VM's LDT, (0, if none)
;		    EAX = size of VM's LDT in bytes, (0, if none)
;
;   USES:	    EAX, EDX, Flags
;
;==============================================================================

BeginProc Debug_Get_LDT_Addr, PUBLIC

	push	esi
	mov	esi,[ebx.CB_LDTHandle]
	xor	eax,eax
	xor	edx,edx
	or	esi,esi
	jz	short GLADDone
	mov	eax,[esi.HandSize4k]
	mov	esi,[esi.HandFTEPtr]

	mov	edx,esi

	PageFTEtoLmap edx	; Linear address of handle

	shl	eax, 12 	; convert pages to bytes
GLADDone:
	pop	esi
	ret

EndProc Debug_Get_LDT_Addr



BeginProc Debug_DispPgInfo, PUBLIC

	pushad
	cmp	[EnabPagDisp],0
	je	DPIDone
	cmp	[DPIStartLinAddr],0
	jne	short DPIStart
	mov	eax,[PageLMapBase]
	mov	[DPIStartLinAddr],eax

	LmaptoPageFTE eax

	mov	[DPIStartPageFTE],eax
DPIStart:
	mov	esi,offset32 DPIFirstLine
	call	MONO_OutStringPos
	mov	esi,offset32 DPIBreakLine1
	mov	al,[DPIFirstLine]
	inc	al
	mov	[DPIBreakLine1],al
	mov	[DPIBreakLine2],al
	inc	al
	mov	[DPINumLine],al
	mov	[DPITrailPad],al
	call	MONO_OutStringPos
	add	[DPIBreakLine2],DPINUMLINES + 1
	mov	esi,offset32 DPIBreakLine2
	call	MONO_OutStringPos
	mov	esi,offset32 DPIStatLine1
	call	MONO_OutStringPos
	mov	dx,[DPIPresPgDrtPos]
	xchg	dh,dl
	VMMCall Set_Mono_Cur_Pos
	xor	eax,eax
	mov	ebx,00007030h
	VMMCall Out_Mono_Chr
	VMMCall Out_Mono_Chr
	mov	dx,[DPILockedPos]
	xchg	dh,dl
	VMMCall Set_Mono_Cur_Pos
	xor	eax,eax
	mov	ebx,0000F030h
	VMMCall Out_Mono_Chr
	VMMCall Out_Mono_Chr
	mov	esi,offset32 DPIStatLine2
	call	MONO_OutStringPos
	mov	ecx,DPINUMLINES
	mov	edx,[DPIStartLinAddr]
	mov	ebx,[DPIStartPageFTE]
DPIPaintLoop:
	push	ecx
	push	edx
	mov	edi,(offset32 DPINumLine) + 2 + 7
	mov	ecx,8
NumSetLp:
	mov	eax,edx
	and	eax,0000000Fh
	cmp	al,0Ah
	jae	short HexDig
	add	al,'0'
	jmp	short SetDig

HexDig:
	add	al,'A'-0Ah
SetDig:
	mov	byte ptr [edi],al
	dec	edi
	ror	edx,4
	loop	NumSetLp
	mov	esi,offset32 DPINumLine
	call	MONO_OutStringPos
	mov	ecx,DPIPGSPERLINE
	mov	dh,[DPINumLine]
	mov	dl,DPINUMCOL + DPINumLineLen
	VMMCall Set_Mono_Cur_Pos
DPIPaintLine:
	mov	al,[DPIFreePg]
	cmp	ebx,[EndFTEs]
	jae	short DPIMarkPg
	test	[ebx.FTEFlags],PageFree
	jnz	short DPIMarkPg
	mov	al,[DPINotPresDPg]
	test	[ebx.FTEPhysEntry],P_PRES
	jnz	short DPIIsPresPg
	test	[ebx.FTEFlags],PageFirstIn
	jz	short DPIMarkPg
	mov	al,[DPINotPresGPg]
	jmp	short DPIMarkPg

DPIIsPresPg:
	mov	al,[DPILkPg]
	test	[ebx.FTEFlags],PageFixedPg
	jnz	short DPIMarkPg
	cmp	[ebx.FTELockCnt],0
	jnz	short DPIMarkPg
	mov	al,[DPIPresPgCln]
	mov	esi,ebx

	PageFTEtoPTEmap esi

	test	dword ptr [esi],P_DIRTY
	jz	short DPIMarkPg
	mov	al,[DPIPresPgDrt]
DPIMarkPg:
	push	ebx
	xor	ebx,ebx
	mov	bh,0F0h
	cmp	al,[DPILkPg]
	je	short DPIPgable
	mov	bh,070h
	cmp	al,[DPIPresPgDrt]
	je	short DPIPgable
	cmp	al,[DPIPresPgCln]
	jne	short DPINotPgable
	mov	bh,07h
DPIPgable:
	mov	bl,'9'
DPIPrintit:
	xor	eax,eax
DPINotPgable:
	VMMCall Out_Mono_Chr
	pop	ebx
	inc	dl
	cmp	ebx,[EndFTEs]
	jae	short DPIMSkipIt
	add	ebx,SIZE PageFTE
DPIMSkipIt:
	dec	ecx
	jnz	DPIPaintLine
	mov	esi,offset32 DPITrailPad
	call	MONO_OutStringPos
	inc	[DPINumLine]
	inc	[DPITrailPad]
	pop	edx
	add	edx,DPIPGSPERLINE * 4096
	pop	ecx
	dec	ecx
	jnz	DPIPaintLoop
DPIDone:
	popad
	ret

EndProc Debug_DispPgInfo

BeginProc Debug_UpdateFTEDispDec, PUBLIC

	push	ecx
	mov	ecx,'-'
	jmp	short Debug_UpdateFTEEnt

EndProc Debug_UpdateFTEDispDec

BeginProc Debug_UpdateFTEDisp0, PUBLIC

	push	ecx
	mov	ecx,'0'
	jmp	short Debug_UpdateFTEEnt

EndProc Debug_UpdateFTEDisp0

BeginProc Debug_UpdateFTEDisp9, PUBLIC

	push	ecx
	mov	ecx,'9'
	jmp	short Debug_UpdateFTEEnt

EndProc Debug_UpdateFTEDisp9

BeginProc Debug_UpdateFTEDisp, PUBLIC

	push	ecx
	mov	ecx,0

Debug_UpdateFTEEnt	label near

	pushfd
	cmp	[EnabPagDisp],0
	je	DPIFDone
	push	edx
	mov	edx,esi
	sub	edx,[DPIStartPageFTE]
	jc	DPIFDone2
	cmp	edx,DPINUMLINES * DPIPGSPERLINE * (SIZE PageFTE)
	jae	DPIFDone2
	push	eax

	SztoPageFTEIndex edx

	mov	eax,edx
	and	eax,0000003Fh	; Raw COLUMN in AL
	shr	edx,6		; Raw ROW in DL
	mov	dh,dl
	mov	dl,al
	add	dh,[DPIFirstLine]
	inc	dh
	inc	dh
	add	dl,DPINUMCOL + DPINumLineLen
	VMMCall Set_Mono_Cur_Pos
	mov	al,[DPIFreePg]
	test	[esi.FTEFlags],PageFree
	jnz	short DPIMarkPg2
	mov	al,[DPINotPresDPg]
	test	[esi.FTEPhysEntry],P_PRES
	jnz	short DPIIsPresPg2
	test	[esi.FTEFlags],PageFirstIn
	jz	short DPIMarkPg2
	mov	al,[DPINotPresGPg]
	jmp	short DPIMarkPg2

DPIIsPresPg2:
	mov	al,[DPILkPg]
	test	[esi.FTEFlags],PageFixedPg
	jnz	short DPIMarkPg2
	cmp	[esi.FTELockCnt],0
	jnz	short DPIMarkPg2
	mov	al,[DPIPresPgCln]
	push	esi

	PageFTEtoPTEmap esi

	test	dword ptr [esi],P_DIRTY
	pop	esi
	jz	short DPIMarkPg2
	mov	al,[DPIPresPgDrt]
DPIMarkPg2:
	push	ebx
	xor	ebx,ebx
	mov	bh,0F0h
	cmp	al,[DPILkPg]
	je	short DPIPgable2
	mov	bh,070h
	cmp	al,[DPIPresPgDrt]
	je	short DPIPgable2
	cmp	al,[DPIPresPgCln]
	jne	short DPINotPgable2
	mov	bh,07h
DPIPgable2:
	mov	bl,cl
	cmp	bl,'9'
	je	short DPIPrntIt2
	cmp	bl,'0'
	je	short DPIPrntIt2
	VMMCall Get_Mono_Chr
	mov	bl,'0'
	cmp	al,bl
	jb	short DPISkip
	mov	bl,'9'
	cmp	al,bl
	ja	short DPISkip
	mov	bl,al
DPISkip:
	jecxz	DPIPrntIt2
	cmp	bl,'0'
	jbe	short DPIPrntIt2
	cmp	bl,'9'
	ja	short DPIPrntIt2
	dec	bl
DPIPrntIt2:
	xor	eax,eax
DPINotPgable2:
	VMMCall Out_Mono_Chr
	pop	ebx
	pop	eax
DPIFDone2:
	pop	edx
DPIFDone:
	popfd
	pop	ecx
	ret

EndProc Debug_UpdateFTEDisp

BeginProc MONO_OutStringPos

	cld
	lodsw
	xchg	ah,al
	mov	dx,ax
	VMMCall Set_Mono_Cur_Pos
	VMMCall Out_Mono_String
	ret

EndProc MONO_OutStringPos


ENDIF

VMM_CODE_ENDS

END
