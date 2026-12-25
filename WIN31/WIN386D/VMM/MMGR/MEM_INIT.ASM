	TITLE	Win386 Page Memory Manager Initialization Routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_INIT.ASM - Page Memory Manager Init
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

	public	NulPageHandle
	public	PhysLinearBase
	public	PhysLinearBaseEnd

	public	First_VM_Page
	public	Last_VM_Page

	public	Ring3DSSel

	include VMMSYS.inc
	include opttest.inc
	include debug.inc
	include pagemmgr.inc
	include sysallo.inc

	include pageswap.inc

VMM_DATA_SEG

EXTRN	Debug_Installed:BYTE
EXTRN	loaderData:DWORD
EXTRN	StartLDTSel:dword
EXTRN	LastLRUPhysP:dword
Extrn	CurPhysRegPDStart:dword ; PD pointer of start of free phys region
Extrn	CurPhysRegPDEnd:dword	; PD pointer of end of free phys region
Extrn	CurPhysRegLPgStart:dword; Above as linear page #
Extrn	CurPhysRegLPgEnd:dword	; Above as linear page #
Extrn	Free_Count:dword	; Number of pages on free list
Extrn	MMGRPgFlags:dword	; Paging flags
Extrn	PhysHMAArray:dword
Extrn	Last_Free_Place:dword

ALIGN 4

	public	MMGR_PD_VM_Addr_Start,MMGR_PD_VM_Addr_Limit,MMGR_PD_VM_Linr_Start
	public	VMM_PT_Base,VM1PTptr,SzPageFTE
	public	VMM_Base
	public	VMM_Size
	public	VMM_PD_Base
	public	VMM_PT_Base
	public	LDT_Selector
	public	MMGR_MinPgPage
	public	MMGR_BusyFTE

VMM_Base	dd	0	; Linear address of start of VMM region
VMM_Size	dd	0	; Size, in pages, of VMM region
VMM_Init_Base	dd	0	; Linear address of start of VMM INIT region
VMM_Init_Size	dd	0	; Size, in pages, of VMM INIT region
VMM_PD_Base	dd	0	; Linear Addr of VMM's Page Directory
First_VM_Page	dd	0	; page # for VM's first "free" linear page
Last_VM_Page	dd	0	; page # for VM's MAX last "free" linear page
VMM_PT_Base	dd	0	; Linear address of VMM region PTEs
VM1PTptr	dd	0	; Linear ptr to VM1's PT
;
; Following var set to Min pageable V86 page. The default of 10h is consistent
; with 80386 processor errata #10. We will dynamically reset this var to 0
; if we don't need to worry about this (80486, or 80386 without this errata)
;
MMGR_MinPgPage	dd	MIN_PAGEABLE_PAGE
MMGR_BusyFTE	dd	0

SzPageFTE	dd	(SIZE PageFTE)

MMGR_PD_VM_Addr_Start	dd	?
MMGR_PD_VM_Linr_Start	dd	?
MMGR_PD_VM_Addr_Limit	dd	?

PhysLinearBase	    dd	    0
PhysLinearBaseEnd   dd	    0

;
; Normally we create the dynamic MMGR data structures by using unused
;   pages in the VMM region. On machines with LOTS of memory, there
;   may not be enough room for this. To handle this we allocate
;   a page for a new page table, stuff it in an empty entry in the PD
;   (where a VM high linear map would normally go) and use it.
;
;   Even worst case, not all of this 4 Meg is likely to get used, so
;   if these vars are non-zero this is a place which we can use to
;   map things.
;
	public		PanicMapLaddr,PanicMapPTLaddr
PanicMapLaddr		dd	0
PanicMapPTLaddr 	dd	0


	public	PhysToFTEMapPtr,PageFTE_Base,EndFTEs,Phys_Count
	public	Unlock_Count,VMCBSize,SzPhysToFTE
	public	PageLMapBase,PageLMapPTEOff,PageLMapPTESz,PageMgrHeapPTESz
	public	PageMgrMapBase,PageMgrMapPTEOff,PageMgrMapPTESz
	public	Sys_Handle_List,VMM_PG_List,VM_Low_PG_list,VMM_Init_PG_List
	public	PHYSLIN_PG_List,PageLMapFTEBase,PageLMapEnd
	public	PhysToFTEMapPtrEnd
	public	FreeSentHead,FreeSentTail

;
;  This array defines how to map Physical page addresses to the cooresponding
;  PageFTE structure.
;
;  PageFTEPtr = [PhysToFTEMapPtr][phys_page_num*4]
;
;  The free list is formed by a linked list of entries in PhysToFTEMapPtr array.
;  There are also some special handles formed by linked lists of entries in
;	PhysToFTEMapPtr array:
;	    Linked list of VMM pages (VMM_PG_List)
;	    Linked list of VMM INIT pages (freed when init pages freed)
;			(VMM_Init_PG_List)
;	    Linked list of Low VM pages below First VM page (VM_Low_PG_list)
;	    Linked list of pages used to make PhysLinear mapping region and
;			Free Physical Region.
;			(PHYSLIN_PG_List)
;
;  An entry whose content is < PageFTE_Base or >= EndFTEs is a page on one
;	of the special linked lists (see above) or is a page NOT under the
;	MMGRs control (entry = 0FFFFFFFFh).
;  Otherwise the entry is a pointer to the PageFTE structure which maps this
;	physical page.
;
;
PhysToFTEMapPtr dd	0FFFFFFFFh	; Pointer to first DWORD of array
PhysToFTEMapPtrEnd  dd	0		; Pointer to byte AFTER last byte of array
SzPhysToFTE	dd	0		; Size of array in pages

PageFTE_Base	dd	?		; Linear address of PageFTE array
EndFTEs 	dd	?		; Linear address of end of PageFTE array
					;    Used for bounds check.
Sys_Handle_List dd	0FFFFFFFFH	; Pointer to System handle list
VMM_PG_List	dd	0FFFFFFFFH	; Pointer to VMM pages list
VM_Low_PG_list	dd	0FFFFFFFFH	; Pointer to LOW VM page list
PHYSLIN_PG_List dd	0FFFFFFFFH	; Pointer to Phys linear region page list
VMM_Init_PG_List dd	0FFFFFFFFH	; Pointer to INIT page list

IFDEF DEBUG
Extrn	Free_Hold_Count:dword
	public	VMM_Init_Count,VMM_VMM_Count
VMM_Init_Count	dd	0
VMM_VMM_Count	dd	0
ENDIF

Unlock_Count	dd	0		; Number of unlocked phys pages in system
Phys_Count	dd	0		; Count of Phys pages in system

NulPageHandle	dd	0FFFFFFFFh	; Handle to system nul page

PageMgrMapBase	dd	?	; Linear address of Map region
PageMgrMapPTEOff dd	?	; Linear address of start of PTE for map region
PageMgrMapPTESz dd	0	; Size of map region in 4k pages

VMCBSize	dd	0	; Number of pages for a VM Control block

;
; The free Sentinels for a doubly linked chain that identifies the FREE
;   PageFTE structures (free linear address space) in the system. This
;   structure is useful so that demand page out candidate search can
;   quickly skip over large blocks of linear address space that are
;   currently unused.
;
;   The free Sentinels identify linear space >= PageLMapBase and
;   < PageLMapBase + (PageLMapPTESz * 4096). In other words, only the
;   region where demand page type items are allocated. It does not include
;   the control block and heap areas.
;
;   These two pointers point directly at the approp PageFTE structures
;   (variables contain ring 0 linear addresses of PageFTE structures)
;
;   Value = -1 indicates that the free linear address space pool is empty.
;
FreeSentHead	dd	0FFFFFFFFh
FreeSentTail	dd	0FFFFFFFFh

;
; The HEAP object linear mapping starts at PageMgrMapBase and its PTE starts
; at PageMgrMapPTEOff. The reserved area for it is of size PageMgrHeapPTESz.
; This area is followed by the Control block area reserved for building the
; SYS_VM_Handle control block during initialization. The reserved area for
; it is of size CBReservedPages. This is followed by the DEBUG PTEs for the
; debugger.
;
; The Non-Heap object linear mapping starts at
;   PageLMapBase = PageMgrMapBase + ((PageMgrHeapSz+CBReservedPages+DEBUGReservedPages) * 4096)
; and its PTE starts at
;   PageLMapPTEOff = PageMgrMapPTEOff + ((DEBUGReservedPages+CBReservedPages+PageMgrHeapSz) * 4)
; and it is of size
;   PageLMapPTESz = PageMgrMapPTESz - PageMgrHeapSz - CBReservedPages - DEBUGReservedPages
;
PageLMapBase	dd	?	; Linear address of Base of manager map region
PageLMapEnd	dd	?	; Linear address of end of Map region
PageLMapFTEBase dd	?	; Linear address first FTE for Map region
PageLMapPTEOff	dd	?	; Offset of PT for map region
PageLMapPTESz	dd	?	; Number of pages in map region

PageMgrHeapPTESz dd	?	; Number of pages in Heap region

IFDEF DEBUG
	public	VMM_PD_Map
VMM_PD_Map	dd	(1024 / 32) DUP (0)
ENDIF

	public	LRUCount,LRUHiInterval,LRULoInterval,LRUTotReset
	public	LRUHiLowMult,LRURateTimeOut,LRULowWater
LRUTotReset	dd	500	; 4Meg sweep time in Msec
LRUCount	dd	512	; Pages count swept on each timer tick
LRUHiInterval	dd	250	; Time in Msec between sweeps HIGH rate
LRULoInterval	dd	250*10	; Time in Msec between sweeps LOW rate
LRUHiLowMult	dd	10	; High to low rate multiple
LRURateTimeOut	dd	10000	; Time in Msec between rate changes no paging
LRULowWater	dd	24	; Free list low water mark

LDT_Selector	dd	0	; Selector which describes the LDT itself
				; Value initialized from TIME

	public	VM1CBHandStr
IFDEF DEBUG
NulHandStr	PageHndHeader <,(offset32 _Initialize_Memory_Manager)>
VM1CBHandStr	PageHndHeader <,(offset32 _Initialize_Memory_Manager)>
ELSE
NulHandStr	PageHndHeader <>
VM1CBHandStr	PageHndHeader <>
ENDIF
Ring3DSSel	dw	0	; Selector for WIN386 DS alias

	public	PagerType,MMGR_InitComplete,LRUEnabled
LRUEnabled	db	1	; == 0 if LRU disabled

PagerType	db	0	; == 0 if type unknown (during init)
				; == 1 if there is no pager
				; == 2 if DOS (dumb) pager
				; == 3 if Direct Hardware (smart) pager
MMGR_InitComplete db	0	; NZ when INIT pages released
IFDEF DEBUG
	public	  DebugNulFault
DebugNulFault	  db	0FFh	; Default value true, allow PageDEBUGNulFault
ENDIF
;
; Flags for DEBUG interface routines
;
;   NOTE ALSO THAT THIS FLAG IS USED BY THE FATAL EXIT CODE TO TELL
;	IF WE ARE BLOWING UP AT MMGR INIT TIME.
;
	public MMgrInited
MMgrInited		db	0   ; = 0 0-4Meg at VM1PTPTR
				    ;	  No Map region
				    ;	  No Phys linear region
				    ;	  VMM at VMM_PT_Base
				    ; = 1 0-4Meg at VM1PTPTR
				    ;	  Map region at PageMgrMapPTEOff
				    ;	  No Phys linear region
				    ;	  VMM at VMM_PT_Base
				    ; = 2 0-4Meg at VM1PTPTR
				    ;	  Map region at PageMgrMapPTEOff
				    ;	  Phys linear region at PhysLinearBase
				    ;	  VMM at VMM_PT_Base
				    ; = 3 0-4Meg NOT MAPPED AT ALL
				    ;	  Map region at PageMgrMapPTEOff
				    ;	  Phys linear region at PhysLinearBase
				    ;	  VMM at VMM_PT_Base
				    ; = 4 0-4Meg at Cur_VM_Handle.CB_PgTable_ptr
				    ;	  Map region at PageMgrMapPTEOff
				    ;	  Phys linear region at PhysLinearBase
				    ;	  VMM at VMM_PT_Base



VMM_DATA_ENDS

VMM_IDATA_SEG

Extrn	MMGR_Debug_PL:byte
Extrn	MMGR_Set_PL:byte
Extrn	MMGR_LRU_Sweep_Length:byte
Extrn	MMGR_LRU_Sweep_Freq:byte
Extrn	MMGR_LRU_Tot_Reset:byte
Extrn	MMGR_LRU_Low_Wat:byte
Extrn	MMGR_LRU_Rt_Mult:byte
Extrn	MMGR_LRU_Rate_Time_Out:byte
Extrn	MMGR_Over_Commit:byte
Extrn	MMGR_Max_Phys_Page:byte
Extrn	MMGR_BWierd:byte
Extrn	MMGR_BWierd_Port:byte
Extrn	MMGR_OverComToBig:byte
Extrn	HiDOSAvailList:dword

IFDEF DEBUG
Extrn	MMGR_DebugNulFault:byte
ENDIF

Extrn	GVDALowList:byte		; Array of LowRegion_Struc structures

ALIGN 4
	public	CBLMapPTEOff,VMCBEndOff,VM1CBHand,VM1BaseMapLPage,Last_VM_PageLd

Last_VM_PageLd	dd	0		; page # passed from loader
CBLMapPTEOff	dd	?		; Pte of VM1 Control Block
VMCBEndOff	dd	0		; Offset of current CB end
VM1CBHand	dd	?		; Handle of VM1 CB
VM1BaseMapLPage dd	0		; End of VM1 base mapping
VM1CBFTEBase	dd	?		; Linear address first FTE for CB region

	public	Ring0V86MapBase
Ring0V86MapBase dd	0		; Ring 0 map base for ring 0 ints

	public	Debug_PTE_Laddr,Debug_PTE_MapLaddr
Debug_PTE_Laddr 	dd	0	; Linear address of debugger PTE
Debug_PTE_MapLaddr	dd	0	; Linear address Debug_PTE_Laddr maps

IFDEF DEBUG

Extrn	INIEnableMono:byte

ENDIF

VMM_IDATA_ENDS

VMM_ICODE_SEG

Extrn	_InstanceInitComplete:near
Extrn	Mem_DEVV86_Set_Low_SYS:near
Extrn	Mem_Init_Dev_V86:near
Extrn	SetGlobal_DevVMBitArr:near
Extrn	InitializeAllocBytes:near
Extrn	PassOutFreePhysMem:near
Extrn	PutOnFreeSortInit:near

VMM_ICODE_ENDS


VMM_CODE_SEG

Extrn	Alloc_Demand_Page:near
Extrn	PutOnFreeSort:near
Extrn	Get_Free_Page:near

IFDEF DEBUG

Extrn	Debug_UpdateFTEDisp:near
Extrn	MDIMEnable:near

PUBLIC	_Release_Init_Pages

;
; DEBUG_PhysToLinear - DEBUG interface routine, Validate and provide linear
;		       address for specified range.
;
;
; ENTRY:
;	ESI is Physical address (starting at 0)
;	ECX is length in bytes to be accessed at ESI
;
; EXIT:
;	Carry Set
;	    Specified range is not accessable, or invalid
;	Carry Clear
;	    EAX is Linear address for specified Physical address relative
;		to STANDARD WIN386 RING 0 DS.
;
; USES:
;	Flags, EAX
;
BeginProc DEBUG_PhysToLinear,PUBLIC

	push	edx
	push	ebx
	cmp	[MMgrInited],2
	jb	short DPTLInvalid
	mov	eax,esi 		; First byte of range
	mov	edx,ecx
	add	edx,eax
	dec	edx			; Last byte of range
	mov	ebx,[SzPhysToFTE]
	shl	ebx,12			; Times 4096 bytes per page
	cmp	edx,ebx
	jae	short DPTLInvalid
	add	eax,[PhysLinearBase]
	clc
DPTLDone:
	pop	ebx
	pop	edx
	ret

DPTLInvalid:
	stc
	jmp	short DPTLDone

EndProc DEBUG_PhysToLinear

;
; DEBUG_ValidateLinear - DEBUG interface routine, Validate specified linear
;		       address range as present (accessable).
;
;
; ENTRY:
;	ESI is a WIN386 Linear address relative to STANDARD WIN386 RING 0 DS
;		of the start of the range
;	ECX is length in bytes to be accessed at ESI
;
; EXIT:
;	Carry Set
;	    Specified range is not accessable, Pages not present
;	Carry Clear
;	    Specified range is accessable, Pages present
;
; USES:
;	Flags, EAX
;
BeginProc DEBUG_ValidateLinear,PUBLIC
	push	esi
	push	edi
	push	ebx
	push	ecx
	push	edx
	cmp	esi,4 * 1024 * 1024	; In VM memory?
	jb	DVLVMMem		; Yes
	mov	ebx,[VMM_Base]
	cmp	esi,ebx 		; In Phys linear region?
	jb	DVLPhysMem		; Yes
	mov	eax,[VMM_Size]
	shl	eax,12
	add	eax,ebx 		; End of VMM
	cmp	esi,eax 		; In VMM Region?
	jb	DVLVMMMem		; Yes
	cmp	[MMgrInited],4		; Possible in High VM region?
	jb	short DVLMMGRMap	; No try Map region out
	cmp	esi,[MMGR_PD_VM_Linr_Start] ; In HIGH VM map area?
	jb	short DVLMMGRMap	; No, must be MAP region
    ;
    ; Must be in High VM area
    ;
	mov	eax,esi
	mov	edx,[VMM_PD_Base]	; DS:[EDX] -> page directory
	shr	eax,22			; EAX is page dir entry #
	mov	edx,[edx][eax*4]	; EDX is appropriate page dir entry
	test	dx,P_PRES		;Q: is this page dir entry present?
	jz	DVLInvalid		;  N: Invalid
	and	dx,0F000h		;  Y: Discard non-address bits
	add	edx,[PhysLinearBase]	; DS:[EDX] = linear addr of PTE
	mov	ebx,esi
	and	ebx,0FFC00000h		; Base is round down to 4Meg boundary
	mov	eax,1024		; 4 Meg of PT
	jmp	short DVLExamine

    ;
    ; map region
    ;
DVLMMGRMap:
	cmp	[MMgrInited],1		; Map region exists?
	jb	DVLInvalid		; No
	mov	eax,[PageMgrMapPTESz]
	mov	ebx,[PageMgrMapBase]
	mov	edx,[PageMgrMapPTEOff]
DVLExamine:
	sub	esi,ebx
	jb	DVLInvalid
	shl	eax,12			; Size of region
	cmp	esi,eax 		; In Region?
	jae	short DVLInvalid	; No
	mov	edi,esi
	add	edi,ecx
	cmp	edi,eax 		; Valid range for region
	ja	short DVLInvalid	; No
	shr	esi,12			; Start page index in region
	add	edi,0FFFh
	shr	edi,12			; page index after end in region
	mov	ecx,edi
	sub	ecx,esi 		; Number of pages to examine
	jecxz	short DVLDone		; Carry clear if jump
	shl	esi,2			; 4 bytes per PTE
	or	edx,edx 		; Examine PTEs?
	jz	short DVLDone		; No, carry clear if jump
	add	esi,edx 		; Point to PTEs
DVLExamLp:
	lodsd
	testreg eax,P_PRES		; Page present?
	jz	short DVLInvalid	; No, range is BAD
	loop	DVLExamLp
DVLOK:
	clc
DVLDone:
	pop	edx
	pop	ecx
	pop	ebx
	pop	edi
	pop	esi
	ret

DVLVMMem:
	xor	ebx,ebx 		; Start at linear 0
	mov	eax,1024		; 0 - 4Meg of PTEs
	mov	edx,[VM1PTptr]		; Assume during init
	cmp	[MMgrInited],3		; Special time when no mem?
	je	short DVLInvalid	; yes
	jb	short DVLExamine	; During INIT, use VM1PTptr
	mov	edx,[Cur_VM_Handle]	; Use current VM PT pointer
	mov	edx,[edx.CB_PgTable_ptr]
	jmp	short DVLExamine	; During INIT, use VM1PTptr

DVLVMMMem:
    ;
    ; VMM region is always valid to look in
    ;
	mov	eax,[VMM_Size]		; EBX already = VMM_Base
	mov	edx,[VMM_PT_Base]	; Lin addr of VMM PTEs
	jmp	short DVLExamine

DVLPhysMem:
	cmp	[MMgrInited],2		; PhysLinear region exists?
	jb	short DVLInvalid	; No
	mov	eax,[SzPhysToFTE]
	mov	ebx,[PhysLinearBase]
	xor	edx,edx 		; No PTE examine
	jmp	DVLExamine

DVLInvalid:
	stc
	jmp	short DVLDone

EndProc DEBUG_ValidateLinear


BeginProc Validate_PgDir, PUBLIC

	pushfd
	pushad
	mov	esi,[VMM_PD_Base]
	add	esi, 4
	mov	ecx,1023
	xor	edi,edi
	inc	edi
	cld
ChkLp:
	lodsd
	bt	VMM_PD_Map,edi
	jc	short ChkPrs
	testreg eax,P_PRES
	jz	short ChkOkdy
ChkBaddy:
	trace_out "Page Directory Corrupt"
ChkBaddyHng:
	cli
	jmp	short ChkBaddyHng

ChkPrs:
	testreg eax,P_PRES
	jz	short ChkBaddy
ChkOkdy:
	inc	edi
	loop	ChkLp

	popad
	popfd
	ret

EndProc Validate_PgDir

ENDIF

;
; _MMGR_Init_Complete
;
;  Call _InstanceInitComplete and _Release_Init_Pages
;  Release all init pages back onto the free list
;
; ENTRY:
;	None
;
; EXIT:
;	None
;
; USES:
;	C standard
;
BeginProc _MMGR_Init_Complete,PUBLIC

	enter	0,0

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	Extrn	DoPageOut:Near

	mov	esi,offset32 DoPageOut
	VMMCall Call_When_Idle
	jnc	short MICD10
	debug_out "Could not install handler for .MO page out DEBUG function _MMGR_Init_Complete"
MICD10:
ENDIF

    ;
    ; Must call these first!!!! they are in the ICODE segment!!!
    ;
	call	_InstanceInitComplete
    ;
    ; First_VM_Page is now in its final location
    ;
	call	Mem_DEVV86_Set_Low_SYS

	call	SetGlobal_DevVMBitArr
    ;
    ; Set flag Pass out free physical region memory, free up the hi dos
    ;	region list, and Release Init pages
    ;
	inc	[MMGR_InitComplete]
	call	PassOutFreePhysMem
	xor	eax,eax
	xchg	eax,[HiDOSAvailList]
	or	eax,eax
	jz	short NoHiDosList

	VMMCall _HeapFree,<eax,0>

NoHiDosList:
	call	_Release_Init_Pages
	inc	[MMGR_InitComplete]
    ;
    ; If paging is OFF we must now try to LOCK anything that currently has
    ;	a lock count of 0. If we cannot lock it, FATAL ERROR INSUFF MEMORY
    ;
	cmp	[PagerType],1		; Paging on?
	ja	short ICSetLRU		; Yes
	mov	ecx,[PageLMapPTESz]
	mov	esi,[PageLMapFTEBase]
ICLLp:
	testmem [esi.FTEFlags],(PageFree+PageFixedPg)
	jnz	short ICLNext
	testmem [esi.FTEPhysEntry],(P_PRES)
	jnz	short ICLDoLock
	mov	eax,PageLocked

	call	Alloc_Demand_Page

	jc	short ICFatal
	mov	[esi.FTELockCnt],1
	setflag [esi.FTEPhysEntry],(P_AVAIL)
	mov	[MMGR_BusyFTE],0
	jmp	short ICLNext

ICLDoLock:
	cmp	[esi.FTELockCnt],0
	jnz	short ICLNext
	inc	[esi.FTELockCnt]
	cmp	[Unlock_Count],0
	jz	short ICFatal
	dec	[Unlock_Count]
ICLNext:
IFDEF DEBUG
	call	Debug_UpdateFTEDisp
ENDIF
	add	esi,SIZE PageFTE
	loop	ICLLp
    ;
    ; Since paging is off, don't bother to set the LRU sweep
    ;
	trace_out "Paging is OFF so not bothering to set LRU Sweep up _MMGR_Init_Complete"
	mov	[LRUEnabled],0
	jmp	short ICDone

ICSetLRU:
ICDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

ICFatal:
	debug_out "PageSwap device is disabled, could not lock all memory _MMGR_Init_Complete"
	VMMcall Fatal_Memory_Error

EndProc _MMGR_Init_Complete

;
; _Release_Init_Pages()
;
;  Release all init pages back onto the free list
;
;
BeginProc _Release_Init_Pages
	enter	0,0

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
    extrn   Validate_Free_List:near
	call	Validate_Free_List
ENDIF

	mov	eax,[VMM_Init_PG_List]
Free_Init_LP:
	inc	eax
	jz	DEBFAR Free_Init_Done
	dec	eax
	mov	edi,dword ptr [eax]	; Get next link
    ;
    ; Convert pointer to Physical address
    ;
IFDEF DEBUG
	cmp	eax,[PhysToFTEMapPtrEnd]
	jb	short RIP10
	debug_out "Init Page list bad 1 #eax _Release_Init_Pages"
RIP10:
ENDIF
	sub	eax,[PhysToFTEMapPtr]
IFDEF DEBUG
	jae	short RIP20
	debug_out "Init Page list bad 2 _Release_Init_Pages"
RIP20:
ENDIF
;;;;	    shr     eax,2		    ; 4 bytes per entry in PhysToFTEMap
;;;;					    ;  edi is now page #
;;;;	    shl     eax,12		    ; Phys address of page...
;;;;  Combine above instructions
	shl	eax,10
    ;
    ; Find this page in the VMM map and unmap it.
    ;
	mov	ebx,[VMM_PT_Base]	; Lin addr of VMM PTEs
	mov	ecx,[VMM_Size]
	shl	ecx,2			; 4 Bytes per PTE
	add	ebx,ecx
	mov	ecx,[VMM_Init_Size]	; Look at VMM INIT page table
TwtyTo24Lp5:
	testmem [ebx],P_PRES		; Page here?
	jz	short SkpPg6		; No
	mov	esi,[ebx]
	and	esi,0FFFFF000h		; Mask to address
	cmp	esi,eax 		; Page we're looking for?
	jnz	short SkpPg6		; nope
	mov	dword ptr [ebx],0	; Blast PTE
	mov	edx, cr3		; Flush the TLB and make the page
	mov	cr3, edx		;  disappear
	jmp	short Put_On_Free

SkpPg6:
	add	ebx,4			; Next PTE
	loop	TwtyTo24Lp5
	debug_out "Failed to find Init page eax in INIT region PTEs"
Put_On_Free:
	push	edi			; Save link to next entry
	mov	edi,eax
	xor	edx,edx 		; These pages are "locked"
	call	PutOnFreeSort
	pop	eax
	jmp	Free_Init_LP

Free_Init_Done:
IFDEF DEBUG
	call	Validate_Free_List
ENDIF
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc _Release_Init_Pages

;
; MMGR_Get_NUL_PTE - Quick little foooey used by PFAULT to get NUL page
;
; ENTRY:
;	None
; EXIT:
;	eax = Nul page PTE (present)
; USES:
;	eax,flags
;
BeginProc MMGR_Get_NUL_PTE,PUBLIC

	mov	eax,[NulPageHandle]
IFDEF DEBUG
	Assert_Mem_Handle eax
	jnc	short SHL25
	debug_out "Bad handle #eax MMGR_Get_NUL_PTE"
SHL25:
ENDIF
	mov	eax,[eax.HandFTEPtr]
	mov	eax,[eax.FTEPhysEntry]
	ret

EndProc MMGR_Get_NUL_PTE

VMM_CODE_ENDS

VMM_ICODE_SEG

;
; _Initialize_Memory_Manager(InitData)
;
;  Initialize the memory manager
;
;
BeginProc _Initialize_Memory_Manager,PUBLIC

	enter	(13*4)+((PHYSLINBITARRSZ/32)*4),0

IMInitPtr     equ   dword ptr [ebp+8]	; Pointer to loader data

INITSTrt      equ   dword ptr [ebp-4]	; Linear addr of start of init region
					;   rounded up to page boundary
INITEnd       equ   dword ptr [ebp-8]	; Linear addr of end of init region
					;   rounded down to page boundary
IMVm1PTP      equ   dword ptr [ebp-12]	; Phys addr of VM1 PT
IMPDMPtr      equ   dword ptr [ebp-16]	; PD temp pointer to Map region
SzFTE	      equ   dword ptr [ebp-20]	; number of pages for FTE structures
SzMapPTE      equ   dword ptr [ebp-24]	; number of pages for Map region PTEs
IMLowList     equ   dword ptr [ebp-28]	; Pointer to low memory area array
IMRegions     equ   dword ptr [ebp-32]	; Pointer to High mem region structures
IMPhysLimB    equ   dword ptr [ebp-36]	; Limit of phys linear region (bit index)
IMPhysLimDW   equ   dword ptr [ebp-40]	; Limit of phys linear region (dword index)
IMHiDOSList   equ   dword ptr [ebp-44]	; Pointer to High memory area array
IMMaxPhysPg   equ   dword ptr [ebp-48]	; Max phys page number in base region
IMMaxFTEs     equ   dword ptr [ebp-52]	; Max number of FTEs possible
IMPhysLinBits equ   dword ptr [ebp-((13*4)+((PHYSLINBITARRSZ/32)*4))] ; Buffer for PHYS Linear

	push	esi
	push	edi
	push	ebx
    ;
    ; Initialize frame variables that need it, and set global stuff
    ;	from loader data
    ;
	lea	edi,IMPhysLinBits
	xor	eax,eax
	mov	ecx,PHYSLINBITARRSZ/32
	cld
	rep	stosd			; Init the phys linear map to none
	mov	esi,IMInitPtr
	mov	eax,[esi.dosMemory]
	mov	IMLowList,eax
	mov	eax,[esi.dosHiMemory]
	mov	IMHiDOSList,eax
	mov	eax,[esi.extMemory]
	mov	IMRegions,eax
	movzx	eax,[esi.first_page]
	mov	[First_VM_Page],eax
	movzx	eax,[esi.last_page]
	mov	[Last_VM_Page],eax
	mov	[Last_VM_PageLd],eax
	mov	eax,[esi.vmm_linear]
	mov	[VMM_Base],eax
    ;
    ; The phys linear region is limited in size which limits the
    ;	max phys address we can put in the base phys linear region.
    ;	Compute this max value here. NOTE that since this is a
    ;	0 base index number, page #s must actually be less than
    ;	this, not less than or equal.
    ;
	sub	eax,PHYLINEARBASEPAGEDIRINDX*(4 * 1024 * 1024)
	shr	eax,12
	mov	IMMaxPhysPg,eax
	movzx	eax,[esi.vmm_pg_size]
	mov	[VMM_Size],eax
	mov	eax,[esi.vmm_init_linear]
	mov	[VMM_Init_Base],eax
	movzx	eax,[esi.vmm_init_pg_size]
	mov	[VMM_Init_Size],eax
	mov	eax,[esi.pgdir_Linear]
	mov	[VMM_PD_Base],eax
	mov	eax,[esi.vm1pt_Linear]
	mov	[VM1PtPtr],eax
	mov	eax,[esi.vmmpt_Linear]
	mov	[VMM_PT_Base],eax
    ;
    ; The PANIC region is one PT or 4Meg bytes, compute max FTEs bound
    ;
	mov	IMMaxFTEs,(4 * 1024 * 1024)/(SIZE PageFTE)

IFDEF DEBUG
	xor	esi,esi
	mov	edi,offset32 MMGR_DebugNulFault
	xor	eax,eax
	dec	eax			; Default True

	VMMCall Get_Profile_Boolean

	mov	[DebugNulFault],al
ENDIF

    ;
    ; Get errata 10 system.ini var
    ;
	xor	esi,esi
	mov	edi,offset32 MMGR_BWierd
	xor	eax,eax
	dec	eax			; Default True

	VMMCall Get_Profile_Boolean

	jc	short IMER10Auto	; Not speced, base on detection
	or	eax,eax
	jz	short IMNoER10
	jmp	short IMIsER10

IMER10Auto:

	VMMCall Get_Machine_Info
    ;
    ; If machine is 80486, set MMGR_MinPgPage down to 0, No 80386 errata 10.
    ;
	testreg ebx,GMIF_80486
	jnz	short IMNoER10
    ;
    ; CPU is 80386, do we have errata 10? We do this by detecting errata 11.
    ;
    ;  PLEASE NOTE!!!! DO NOT move this detection into the loader! This will
    ;	 NOT work. The loader may be running in virtual mode under another
    ;	 386 virtual mode monitor. The I/O port we use may be TRAPPED by that
    ;	 monitor. The emulation of the trapped I/O may emulate without
    ;	 errata 11. We need to wait till we are in Prot Mode so we know
    ;	 the CPU is doing this instruction (not a monitor).
    ;
	xor	esi,esi
	mov	edi,offset32 MMGR_BWierd_Port
	mov	eax,020h		; Default port 20h

	VMMCall Get_Profile_Hex_Int

	cmp	eax,0000FFFFh
	jbe	short IMPok
	trace_out "Out of range NOLOW64KPAGINGPORT value #EAX, reset to 20h"
	mov	eax,20h
IMPok:
	mov	edx,eax
	mov	ecx,1
	cld
	pushfd
	push	0
	mov	edi,esp
	cli
	rep	insb
	pop	eax
	popfd
	or	ecx,ecx
	jnz	short IMIsER10
IMNoER10:
	mov	[MMGR_MinPgPage],0
IMIsER10:
    ;
    ; Initialize VMCBSize
    ;
	mov	eax,SIZE VMCB_struc
	add	eax,0FFFh
	shr	eax,12
	mov	[VMCBSize],eax
    ;
    ; Initialize GVDALowList from IMLowList
    ;
    ; NOTE: We must COPY the list from its current location as it lives in low
    ;	memory and is likely to get overwritten during system Initialization.
    ;
	mov	esi,IMLowList
	mov	ecx,MAXLOWREGIONS	; Maximum number of regions allowed
	mov	edi,offset32 GVDALowList
LowListLp:
	movzx	eax,[esi.CM_seg]
	movzx	ebx,[esi.CM_size]
	or	eax,ebx
	jz	short LowListDone
IFDEF DEBUG
	or	ecx,ecx
	jnz	short IMD05
	debug_out "MAXLOWREGIONS is too small _Initialize_Memory_Manager"
IMD05:
ENDIF
	jecxz	LowListDone
	movzx	eax,[esi.CM_seg]
	shl	eax,4			; SEG to Linear address
	shl	ebx,4			; Size in para to Size in bytes
	mov	[edi.LRStrtLin],eax
	mov	[edi.LRCnt],ebx
	add	esi,SIZE Common_Memory_struc
	add	edi,SIZE LowRegion_Struc
	dec	ecx
	jmp	short LowListLp

LowListDone:
    ;
    ; Set up PhysToFTEMapPtr array.
    ;
    ;	First compute largest physical page number we have to deal with
    ;	by scanning the region list and the VMM memory.
    ;
	xor	edi,edi
	mov	ebx,IMRegions		; Point to free regions
RegLp1:
	mov	esi,[ebx.MR_First]
	mov	eax,esi 		; Test for end of regions
	or	eax,[ebx.MR_Last]
	jz	short EndRg1
	cmp	edi,[ebx.MR_Last]
	jae	short NotMx1
	mov	edi,[ebx.MR_Last]
NotMx1:
	add	ebx,SIZE Mem_Region_struc
	jmp	short RegLp1

EndRg1:
    ;
    ; Now scan VMM memory including INIT memory
    ;
	mov	ecx,[VMM_Size]		; Look at whole VMM region page table
	add	ecx,[VMM_Init_Size]
	mov	esi,[VMM_PT_Base]	; Lin addr of VMM PTEs
	cld
VMMScn1:
	lodsd
	testreg eax,P_PRES		; Page here?
	jz	short SkipVMMPg1	; No, skip it
	shr	eax,12
	cmp	edi,eax
	jae	short SkipVMMPg1
	mov	edi,eax
SkipVMMPg1:
	loop	VMMScn1
    ;
    ; EDI is now the largest page # we have to deal with.
    ; Check for user override via SYSTEM.INI
    ;
	push	edi			; Save computed value
	xor	esi,esi
	xor	eax,eax
	mov	edi,offset32 MMGR_Max_Phys_Page

	VMMCall Get_Profile_Hex_Int

	pop	edi			; Recover computed value
	jc	short NoUserOver	; Not specified
	jz	short NoUserOver	; No value specified
	cmp	eax,NOWRAP_MAX_V86_PAGE
IFDEF DEBUG
	jae	short IMMD93
	trace_out "MAXPHYSPAGE value is < NOWRAP_MAX_V86_PAGE, ridiculous, ignoring it."
IMMD93:
ENDIF
	jb	short NoUserOver	; Unreasonable value.
	cmp	eax,edi
IFDEF DEBUG
	ja	short IMMD90
	trace_out "MAXPHYSPAGE value is < computed Max Physical page, will exclude pages."
IMMD90:
ENDIF
	jbe	short UserOver		; Set smaller value
	cmp	eax,MAX_PSBL_PHYS_PG_CNT
IFDEF DEBUG
	jbe	short IMMD95
	trace_out "MAXPHYSPAGE value is too large, > MAX_PSBL_PHYS_PG_CNT, ignoring it."
IMMD95:
ENDIF
	ja	short NoUserOver	; Value isn't reasonable
UserOver:
	mov	edi,eax
NoUserOver:
    ;
    ; Round this up to the next 4 Meg boundary.
    ;
	add	edi,0000003FFh
	and	edi,0FFFFFC00h
    ;
    ; Range check
    ;
	cmp	edi,IMMaxPhysPg
	jbe	short IMDX10
IFDEF DEBUG
	mov	eax,IMMaxPhysPg
	trace_out "Computed max phys page #EDI exceeds max physlinear address range #EAX"
	debug_out "    resetting value to max allowed page #EAX"
ENDIF
	mov	edi,IMMaxPhysPg
IMDX10:
    ;
    ; The value in EDI is now the wished for size of the PhysToFTEMapPtr
    ;	array in pages.
    ;
	mov	[SzPhysToFTE],edi
	shl	edi,2			; 4 bytes per array entry
	add	edi,4096 - 1		; Page round up
	shr	edi,12			; Need this many pages for the array
    ;
    ; Find a currently unused region in the VMM at least EDI pages in size.
    ;
	mov	ecx,[VMM_Size]		; Look at whole VMM region page table
	mov	esi,[VMM_PT_Base]	; Lin addr of VMM PTEs
	mov	edx,[VMM_Base]		; Linear address of region
    ;
    ; Never look at the first page of the VMM region, we always want this
    ;	to be a not-present page (386 errata #10 with coprocessor)
    ;
	dec	ecx
	add	esi,4
	add	edx,4096
	xor	eax,eax 		; No region yet
	xor	ebx,ebx
LookArrReg:
	testmem [esi],P_PRES		; Page here?
	jnz	short ResetReg		; Yes, can't use for the array region
	or	eax,eax 		; Continuation?
	jnz	short IncReg		; Yes
	mov	[PhysToFTEMapPtr],edx	; Linear address of possible region
	mov	ebx,esi 		; Save PTE address
IncReg:
	inc	eax			; Another page
	cmp	eax,edi 		; Region big enough?
	jae	GotArrReg		; Yes
	jmp	short NextPgR

ResetReg:
	xor	eax,eax 		; No region
	xor	ebx,ebx
NextPgR:
	add	esi,4			; Next PTE
	add	edx,4096		; Next page
	loop	LookArrReg
	trace_out "Could not find #EDI pages in VMM region for PhysToFTEMap array"
	trace_out "  Switching to panic back up"
	mov	edx,[PhysToFTEMapPtr]	; Last "hole" we found.
	or	edx,edx
IFDEF DEBUG
	jnz	short IMMD50
	debug_out "No holes in VMM region at all for panic back up 1"
IMMD50:
ENDIF
	jz	IMFail
	mov	[PanicMapPTLaddr],edx
	sub	edx,[VMM_Base]		; Offset from start of VMM
;;;;	    shr     edx,12		    ; To page #
;;;;	    shl     edx,2		    ; To PTE offset
;;;; Combine above
	shr	edx,10
	add	edx,[VMM_PT_Base]	; Point to location for PTE
	mov	edi,edx
	mov	ebx,IMRegions		; Point to free regions
	mov	esi,[ebx.MR_First]
	mov	eax,esi 		; Test for end of regions
	or	eax,[ebx.MR_Last]
IFDEF DEBUG
	jnz	short IMDX51
	debug_out "Not enough free pages on region list for panic back up 1"
IMDX51:
ENDIF
	jz	IMFail
	mov	eax,[ebx.MR_Last]
	sub	eax,esi
	inc	eax			; EAX is size of region
	cmp	eax,1
	je	short WholeRegPn
	inc	[ebx.MR_First]		; Reduce region size by 1
	jmp	short DotheAllocPn

WholeRegPn:
	add	ebx,SIZE Mem_Region_struc
	mov	IMRegions,ebx
DotheAllocPn:
	mov	eax,esi
	shl	eax,12
	or	eax,P_AVAIL + PgT_SYS
	cld
	stosd
    ;
    ; Initialize the PT to 0
    ;
	push	eax
	xor	eax,eax
	mov	edi,[PanicMapPTLaddr]
	mov	ecx,1024
	cld
	rep	stosd
	pop	eax
    ;
    ; Put PT into last entry in PD
    ;
	mov	edi,[VMM_PD_Base]
;;;;	    add     edi,4096		    ; End of PD
;;;;	    sub     edi,4		    ; Last entry in PD
	add	edi,4096-4
	mov	edx,edi
	sub	edx,[VMM_PD_Base]
;;;;	    shr     edx,2		    ; /4 bytes per PD entry
;;;;	    shl     edx,22		    ; Times 4Meg per PD entry
    ; Combine above instructions
	shl	edx,20
	mov	[PanicMapLaddr],edx
	mov	[PhysToFTEMapPtr],edx
	testmem [edi],P_PRES
IFDEF DEBUG
	jz	short IMDX52
	debug_out "panic back up PD entry is present 1"
IMDX52:
ENDIF
	jnz	IMFail
IFDEF DEBUG
	push	edi
	push	edx
	sub	edi,[VMM_PD_Base]
	shr	edi,2			; 4 bytes per entry
	mov	edx,edi
	shr	edx,5
	and	edi,0000001Fh
	bts	VMM_PD_Map[edx*4],edi
	pop	edx
	pop	edi
ENDIF
	cld
	stosd
	mov	edi,[SzPhysToFTE]
	shl	edi,2			; 4 bytes per array entry
	add	edi,4096 - 1		; Page round up
	shr	edi,12			; Need this many pages for the array
	cmp	edi,1024
IFDEF DEBUG
	jbe	short IMDX53
	debug_out "SzPhysToFTE > one PT of pages (1024) Panic backup failed 1"
IMDX53:
ENDIF
	ja	IMFail
	mov	eax,edi
	shl	eax,12			; Pages to bytes

	SztoPageFTEIndex eax		; Number of FTEs this is

	sub	IMMaxFTEs,eax		; Decrease max allowed
	mov	ebx,[PanicMapPTLaddr]
GotArrReg:
    ;
    ; Allocate pages off of the region list for the array and map them
    ;	into the VMM address space starting at PTE -> ebx
    ;
	mov	ecx,edi 		; This many pages
	mov	edi,ebx 		; Starting at this PTE
    ;
    ; NOTE that we must REMOVE pages we allocate here from the region list
    ;
	mov	ebx,IMRegions		; Point to free regions
AllocArr:
	mov	esi,[ebx.MR_First]
	mov	eax,esi 		; Test for end of regions
	or	eax,[ebx.MR_Last]
IFDEF DEBUG
	jnz	short IMDX20
	debug_out "Not enough free pages on region list to create PhysToFTEMap, #ECX pages left"
IMDX20:
ENDIF
	jz	IMFail
	mov	eax,[ebx.MR_Last]
	sub	eax,esi
	inc	eax			; EAX is size of region
	cmp	eax,ecx
	je	short WholeFinalReg
	ja	short PartFinalReg
	sub	ecx,eax
	push	ecx
	mov	ecx,eax
	mov	eax,esi
	shl	eax,12
	or	eax,P_AVAIL + PgT_SYS
	cld
PallocLp:
	stosd
	add	eax,4096		; Next page
	loop	PallocLp
	pop	ecx
	add	ebx,SIZE Mem_Region_struc
	mov	IMRegions,ebx		; Reset region pointer to next region
	jmp	short AllocArr

WholeFinalReg:
	add	ebx,SIZE Mem_Region_struc
	mov	IMRegions,ebx
	jmp	short DotheFinalAlloc

PartFinalReg:
	add	[ebx.MR_First],ecx	; Reduce region size by alloc size
DotheFinalAlloc:
	mov	eax,esi
	shl	eax,12
	or	eax,P_AVAIL + PgT_SYS
	cld
FallocLp:
	stosd
	add	eax,4096		; Next page
	loop	FallocLp
    ;
    ; Initialize the array to 0
    ;
	xor	eax,eax
	mov	edi,[PhysToFTEMapPtr]
	mov	ecx,[SzPhysToFTE]
	cld
	rep	stosd
    ;
    ; Set PhysToFTEMapPtrEnd (conveniently EDI is the correct value)
    ;
	mov	[PhysToFTEMapPtrEnd],edi
    ;
    ; Also set the Victim page out candidate pointers for the routines
    ;	in MEM_ALLO.ASM (LRUSweeper, Alloc_Demand_Page, PageOutDirtyPages).
    ;	These scans all scan the PhysToFTE array backwards so the init of
    ;	these pointers is to the last element of the array.
    ;
	lea	edi,[edi-4]	; Point to last element of array
	mov	[LastLRUPhysP],edi
    ;
    ; Set up the free list, all pages in the regions are currently free
    ;
    ; NOTE: Because of the way the loader works the REGION list is sorted
    ;	    in decreasing SIZE order (largest to smallest). This is not
    ;	    the order we want to process it in for calls to PutOnFreeSortInit.
    ;	    We want to call PutOnFreeSortInit in either ascending or decending
    ;	    ADDRESS order so that the free list stays properly sorted.
    ;	    Since this is the last place that looks at the region list, we
    ;	    will stomp the region list as we go to mark those regions we
    ;	    have already processed.
    ;
RegLp2:
	mov	ebx,IMRegions		; Point to free regions
	xor	ecx,ecx 		; No regions processed on this pass
RegLp2a:
	mov	esi,[ebx.MR_First]
	mov	edi,[ebx.MR_Last]
	or	edi,esi
	jz	short CheckRegEndCyle
	inc	esi			; Region already processed?
	jz	short NextReg		; Yes, skip
	dec	esi
	jecxz	NewCurReg
	cmp	esi,[ecx.MR_First]	; New lowest region?
	jae	short NextReg		; No, ECX is at lower address
NewCurReg:
	mov	ecx,ebx
NextReg:
	add	ebx,SIZE Mem_Region_struc
	jmp	short RegLp2a

CheckRegEndCyle:
	jecxz	EndRg2			; No regions found on this pass, done
	xor	esi,esi
	dec	esi
	mov	edi,esi
	xchg	esi,[ecx.MR_First]
	xchg	edi,[ecx.MR_Last]
	lea	eax,IMPhysLinBits
	call	PutOnFreeSortInit
	jc	IMFail
	jmp	short RegLp2		; Next pass

EndRg2:
	mov	[Last_Free_Place],0FFFFFFFFH	; Restore init value
    ;
    ; If the loader allocated the HMA, then put the HMA pages on the free
    ;	list too and "free" the HMA in the VM1PT
    ;
	mov	eax, [loaderData]
	cmp	[eax.win386_has_HMA],0
	je	short Glbl_HMA
	mov	ecx,16
	mov	edi,(WRAP_MAX_V86_PAGE SHL 12)
	mov	esi,[VM1PtPtr]
Take_HMA:
	mov	edx,edi
	shr	edx,12
	clrflag [esi][edx*4], P_PRES
	xor	edx,edx 		; page was locked
	call	PutOnFreeSort
	add	edi,1000h
	loop	Take_HMA
Glbl_HMA:
IFDEF DEBUG
	call	Validate_Free_List
ENDIF
    ;
    ; Set PhysLinearBase and PhysLinearBaseEnd
    ;
	mov	eax,PHYLINEARBASEPAGEDIRINDX*(4 * 1024 * 1024)	; Base address
	mov	[PhysLinearBase],eax
    ;
    ; In WIN386 3.00 the base phys linear region was ALWAYS 16 Meg in size.
    ;	Some folks have of course managed to depend on this (LIMulators).
    ;	Therefore, in order to maintain compatibility, the base Phys Linear
    ;	region must be AT LEAST 16 Meg in size.
    ;
	mov	edx,[SzPhysToFTE]
	shl	edx,12			; Times 4096 bytes per page
	cmp	edx,MAX_PAGES * 4096	; At least 16 Meg like 3.00?
	jae	short PEOk		; Yup
	mov	edx,MAX_PAGES * 4096	; Must be at least 16 Meg for compat
PEOk:
	add	eax,edx
	mov	[PhysLinearBaseEnd],eax
    ;
    ; Initialize the Linear mapping variables
    ; First set up PhysLinearBase stuff. This is base phys linear of mapping
    ;	from (PHYLINEARBASEPAGEDIRINDX*4Meg) up to VMM_Base
    ;
	mov	eax,[VMM_Base]
	sub	eax,PHYLINEARBASEPAGEDIRINDX*(4 * 1024 * 1024) ; Subtract off space before phys region
	mov	edx,[PhysLinearBaseEnd]
	sub	edx,[PhysLinearBase]	; Size of base phys linear in bytes
	cmp	eax,edx 		; Enough room?
IFDEF DEBUG
	jae	short IMD10
	debug_out "MMGR not enough room for Base PhysLinear mapping"
IMD10:
ENDIF
	jb	IMFail
    ;
    ; Check out page directory must be at least enough free entries
    ;  starting at entry #1 for base phys linear region.
    ;
	mov	esi,[VMM_PD_Base]
IFDEF DEBUG
    ;
    ; First 4 Meg always pres (V86 addr)
    ;
	setflag [VMM_PD_Map],000000000000000000000000000000001B
    ;
    ; Mark PD entries for VMM
    ;
	mov	edx,[VMM_Base]
	shr	edx,22			; PD index of VMM
	mov	eax,edx
	shr	edx,5
	and	eax,0000001Fh
	mov	ecx,[VMM_Size]
	add	ecx,[VMM_Init_Size]
	shr	ecx,10			; This many PD entries
SetLp:
	bts	VMM_PD_Map[edx*4],eax
	inc	eax
	cmp	eax,32
	jb	short NotNxt
	inc	edx
	xor	eax,eax
NotNxt:
	loop	SetLp
ENDIF
	add	esi,4			; Skip first entry
    ;
    ; Check that there are enough empty PD entries for base phys linear region
    ;
	mov	ecx,[PhysLinearBaseEnd]
	sub	ecx,[PhysLinearBase]
	shr	ecx,12			; Size of base phys linear in pages
	add	ecx,1024 - 1
	shr	ecx,10			; This many empty entries
ChkPDLp1:
	cld
	lodsd
	testreg eax,P_PRES
IFDEF DEBUG
	jz	short IMD20
	debug_out "MMGR Page dir has present entries in PhysLinr region"
IMD20:
ENDIF
	jnz	IMFail
	loop	ChkPDLp1
    ;
    ; Set CurPhysRegPDStart = CurPhysRegPDEnd = Start of VMM (no free phys
    ;	regions). Also set CurPhysRegLaddStart and CurPhysRegLaddEnd
    ;	to
    ;
	mov	edx,[VMM_PD_Base]
	mov	eax,[VMM_Base]
	shr	eax, 22 		; Index into page dir of VMM start
;;;;	    shl     eax, 22		    ; Back to Ladd (rounded down)
;;;;	    shr     eax, 12		    ; To linear page #
;;;; Combine above
	shl	eax, 10
	mov	[CurPhysRegLPgStart],eax
	mov	[CurPhysRegLPgEnd],eax
;;;;	    shl     eax, 12		    ; Linear page # back to Ladd
;;;;	    shr     eax, 22		    ; Index into page dir of VMM start
;;;; Combine above
	shr	eax, 10
	lea	eax,[edx][eax*4]	; Phys Linear region of PD stops here
	mov	[CurPhysRegPDStart],eax
	mov	[CurPhysRegPDEnd],eax
    ;
    ; Initialize LDT selector value from TIME
    ;
	mov	eax,dword ptr ds:[46Ch]
	and	eax,00000000000000000000000001111000b	; This yields a multiple
							; of 8 >= 0 <= 78h
	add	eax,[StartLDTSel]			; Bias up by reserved reg
	mov	[LDT_Selector],eax
    ;
    ; Create Ring3DSSel
    ;
	VMMCall _BuildDescriptorDWORDs,<0,0FFFFFh,App_R_Data,<(D_GRAN_PAGE+D_DEF16)>,0>

	VMMCall _Allocate_GDT_Selector,<edx,eax,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short IMD21b
	debug_out "Could not allocate Ring3DSSel"
IMD21b:
ENDIF
	jz	IMFail
	mov	[Ring3DSSel],ax
    ;
    ; Set the size of the map region to INIT_OVER_COMMIT * Free_Count rounded
    ;	up to next 4 Meg boundary
    ;
    ; First check limits on region count now in Free_Count.
    ;
	mov	eax,[Free_Count]
	or	eax,eax
IFDEF DEBUG
	jnz	short IMD21c
	debug_out "Nul region list!!! Initialize MMGR"
IMD21c:
ENDIF
	jz	IMFail

	mov	edx,[SzPhysToFTE]
	sub	edx,32			; At least 32 pages (128k) in VMM region....
	cmp	eax,edx
IFDEF DEBUG
	jbe	short IMD30
	debug_out "Region list count > SzPhysToFTE _Initialize_Memory_Manager"
IMD30:
ENDIF
	jae	IMFail

	push	eax
	xor	esi,esi
	mov	edi,offset32 MMGR_Over_Commit
	mov	eax,INIT_OVER_COMMIT

	VMMCall Get_Profile_Decimal_Int

	cmp	eax,1
	jae	short MnOK
	trace_out "PAGEOVERCOMMIT too small, setting it to 1"
	mov	eax,1
MnOK:
	cmp	eax,20
	jbe	short MxOK
	trace_out "PAGEOVERCOMMIT too big, setting it to 20"
	mov	eax,20
MxOK:
	mov	ecx,eax
	pop	eax
	mul	ecx
	or	edx,edx
IFDEF DEBUG
	jz	short IMD31
	debug_out "MMGR Map region size overflow 1 _Initialize_Memory_Manager"
IMD31:
ENDIF
	jnz	short OverToBig
	add	eax,1023		; Round up to mult of 1024 (4Meg)
	and	eax,NOT (1023)
	cmp	eax,IMMaxFTEs		; In range?
	jbe	short MpSzOk		; yes
OverToBig:
	cmp	ecx,1
	jbe	IMFail

	debug_out "MMGR overcommit value is too large"

	Fatal_Error <offset32 MMGR_OverComToBig>

MpSzOk:
	mov	[PageMgrMapPTESz],eax	; Total size of map area

	HeapSzFrmTotSz	eax		; Get amount for Heap area

	or	eax,eax
IFDEF DEBUG
	jnz	short IMD50
	debug_out "Computed Heap linear mapping size of 0"
IMD50:
ENDIF
	jz	IMFail
	mov	[PageMgrHeapPTESz],eax	; Set heap area
    ;
    ; The total size of the linear address region, PageLMapPTESz,
    ;	must be <= 0FFFFh because the free sentinals use a WORD
    ;	page count. We will back limit round down PageMgrMapPTESz
    ;	if we have exceeded this limit.
    ;
	mov	eax,[PageMgrMapPTESz]	; Total size
	sub	eax,[PageMgrHeapPTESz]	; Minus Heap size
IFDEF DEBUG
	jbe	short IMD55
ENDIF
	jbe	IMFail
	sub	eax,CBReservedPages + DEBUGReservedPages + 1
					; Minus CB and PT and DEBUG size
IFDEF DEBUG
	ja	short IMD60
IMD55:
	debug_out "Computed Non-Heap linear mapping size of 0 or negative"
IMD60:
ENDIF
	jbe	IMFail
	mov	ecx,0000FFFFh		; This is the max lin map reg size
	cmp	eax,ecx 		; Is lin map size in range?
	jbe	short LMSzOK		; Yes, OK
	sub	eax,ecx 		; This many pages too big.
	sub	[PageMgrMapPTESz],eax	; Set this size down
	mov	eax,ecx 		; Map size is now Max Limit.
LMSzOK:
	mov	[PageLMapPTESz],eax
	mov	eax,[PageMgrMapPTESz]	; Total size of map area
	testreg eax,11110000000000000000000000000000b
.erre	(SIZE PageFTE) EQ 16
IFDEF DEBUG
	jz	short IMD32
	debug_out "MMGR Map region size overflow 2 _Initialize_Memory_Manager"
IMD32:
ENDIF
	jnz	IMFail

	PageFTEIndextoSz eax

	add	eax,4095
IFDEF DEBUG
	jnc	short IMD33
	debug_out "MMGR Map region size overflow 3 _Initialize_Memory_Manager"
IMD33:
ENDIF
	jc	IMFail
	shr	eax,12
	mov	SzFTE,eax		; number of pages for FTE structures
	mov	eax,[PageMgrMapPTESz]
	add	eax,1023		; Round UP
	shr	eax,10			; 1024 entries per PT page
	mov	SzMapPTE,eax		; number of pages for Map region PTEs
    ;
    ; Check for MMGR Map region (SzMapPTE)
    ;	free PD entries starting at end of VMM region
    ;
	mov	esi,[VMM_Base]
	testreg esi,03FFFFFh		; Must be 4Meg aligned
IFDEF DEBUG
	jz	short IMD22
	debug_out "MMGR VMM_Base not 4 Meg aligned"
IMD22:
ENDIF
	jnz	IMFail
	shr	esi,12
	mov	ecx,[VMM_Init_Base]
	testreg ecx,0FFFh		; Must be Page aligned
IFDEF DEBUG
	jz	short IMD22a
	debug_out "MMGR VMM_Init_Base not Page aligned"
IMD22a:
ENDIF
	jnz	IMFail
	shr	ecx,12
	cmp	ecx,esi
IFDEF DEBUG
	jae	short IMD22b
	debug_out "MMGR VMM_Init_Base Below VMM_Base"
IMD22b:
ENDIF
	jb	IMFail
	sub	ecx,esi
	cmp	ecx,[VMM_Size]
IFDEF DEBUG
	je	short IMD22c
	debug_out "VMM_Init_Base does not follow VMM_Base region"
IMD22c:
ENDIF
	jne	IMFail
	mov	ecx,[VMM_Size]
	add	ecx,[VMM_Init_Size]
	testreg ecx,03FFh		; Must be mult of 1024 (4 Meg)
IFDEF DEBUG
	jz	short IMD23
	debug_out "MMGR VMM_Size+VMM_Init_Size not mult of 1024"
IMD23:
ENDIF
	jnz	IMFail
	add	esi,ecx
	mov	eax,esi
	shl	eax,12			; Linear address of mem manager map
					; region
	mov	[PageMgrMapBase],eax

;;;;	    shr     esi,10		    ; /1024 pages per PD entry
;;;;	    shl     esi,2		    ; * 4 bytes per PD entry
;;;; Combine above two instructions
	shr	esi,8
	add	esi,[VMM_PD_Base]
	mov	edi,[VMM_PD_Base]
	add	edi,4096		; End of PD
	sub	edi,10*4		; Leave room for at least 10 VM High linears
	cmp	[PanicMapPTLaddr],0
	je	short NoPanic3
	sub	edi,1*4 		; account for panic region
NoPanic3:
	mov	IMPDMPtr,esi		; Save pointer to this PD region
	mov	ecx,SzMapPTE		; This many empty entries
ChkPDLp2:
	cmp	esi,edi
IFDEF DEBUG
	jb	short IMD34
	debug_out "MMGR Map region size overflow 4 _Initialize_Memory_Manager"
IMD34:
ENDIF
	jae	IMFail
	cld
	lodsd
	testreg eax,P_PRES
IFDEF DEBUG
	jz	short IMD24
	debug_out "MMGR Page dir has present entries in MMGR Map region"
IMD24:
ENDIF
	jnz	IMFail
	loop	ChkPDLp2
    ;
    ; Set the vars for high memory VM mapping
    ;
	mov	[MMGR_PD_VM_Addr_Start],esi
	mov	eax,esi
	mov	edi,[VMM_PD_Base]
	sub	eax,edi
;;;;	    shr     eax,2		    ; /4 bytes per PD entry
;;;;	    shl     eax,22		    ; Times 4Meg per PD entry
    ; Combine above instructions
	shl	eax,20
	mov	[MMGR_PD_VM_Linr_Start],eax
	add	edi,4096
	cmp	[PanicMapPTLaddr],0
	je	short NoPanic4
	sub	edi,1*4 		; account for panic region
NoPanic4:
	sub	edi,esi
	shr	edi,2
	cmp	edi,10			; Reasonable limit

IFDEF DEBUG
	jae	short IMD26
	debug_out "MMGR Page dir has < 10 entries for VM mappings"
IMD26:
ENDIF
	jb	IMFail
	mov	[MMGR_PD_VM_Addr_Limit],edi
    ;
    ; Init map regions associated with HEAP and Control block
    ;
	mov	eax,[PageMgrHeapPTESz]
	shl	eax,12			; Times 4096 bytes per page
	add	eax,[PageMgrMapBase]	; Plus base
    ;
    ; At this location we put the VM1 0-4Meg Page table followed
    ;	by the control block itself and the DEBUG PTEs.
    ;

    ; NOTE WE CANNOT SET THIS CORRECTLY YET AS PageFTE_Base is not set yet...

	mov	[VM1CBFTEBase],eax

	add	eax,4096		; Skip up one page past VM1 PT
    ;
    ;	NOTE!  WARNING!  DON'T SET CUR_VM_HANDLE UNTIL THE MEMORY IS PRESENT
    ;	OR IT WILL BLOW UP
    ;
	mov	[SYS_VM_Handle],eax

	add	eax,(CBReservedPages) * 4096 ; plus size of CB

	mov	[Debug_PTE_MapLaddr],eax
	add	[Debug_PTE_MapLaddr],4096	; Skip up one page
    .erre DEBUGReservedPages GE 3
	add	eax,(DEBUGReservedPages) * 4096 ; plus size of DEBUG PTEs

    ; NOTE WE CANNOT SET THIS CORRECTLY YET AS PageFTE_Base is not set yet...

	mov	[PageLMapFTEBase],eax
	mov	[PageLMapBase],eax	; Is linear address of non-heap area
	mov	eax,[PageLMapPTESz]
	shl	eax,12
	add	eax,[PageLMapBase]
	mov	[PageLMapEnd],eax	; Linear address of end of region
    ;
    ; Check for hoser low memory problem....
    ;
	mov	eax,SzFTE		; Pages for FTE structures
	add	eax,SzMapPTE		; PLUS pages for MAP PT pages
	mov	edx,[PhysLinearBaseEnd]
	sub	edx,[PhysLinearBase]
	shr	edx,12			; Size of base phys linear in pages
	add	edx,1024 - 1
	shr	edx,10
	add	eax,edx 		; PLUS base PhysLinear region PT pages
	add	eax,MMGR_UNLOCK_RESERVE ; Plus this many stay unlocked
	add	eax,[VMCBSize]		; Plus base control block pages
;;;;	    add     eax,1		    ; Plus one page of CB expansion
;;;;	    add     eax,3		    ; AT LEAST 3 pages for heap
;;;;	    add     eax,10		    ; Resonable MIN for Instance buffers
;;;;					    ;	(snap shot, SYS VM)
;;;;	    add     eax,20		    ; A resonable min for device allocation
;;;; COMBINE ABOVE INSTRUCTIONS
	add	eax,34
	cmp	eax,[Free_count]	; Enough pages for ALL?
IFDEF DEBUG
	jbe	short IMD27
	debug_out "MMGR insuff free pages, need #eax"
IMD27:
ENDIF
	ja	IMFail
    ;
    ; Figure out where to put PageFTE_Base and the linear address of the
    ;	map region PTEs.
    ;	This will be somewhere in the
    ;	VMM memory region. We look for a sequence of unused
    ;	(not present) PTEs large enough to hold all this
    ;
	mov	eax,SzFTE		; Pages for FTE structures
	add	eax,SzMapPTE		; PLUS pages for MAP PT pages
	mov	ecx,[VMM_Size]		; Look at whole VMM region
	mov	esi,[VMM_PT_Base]	; Lin addr of VMM PTEs
    ;
    ; Never look at the first page of the VMM region, we always want this
    ;	to be a not-present page (386 errata #10 with coprocessor)
    ;
	dec	ecx
	add	esi,4
	xor	ebx,ebx 		; Region of 0 length
	xor	edi,edi 		; No free region
TwtyTo24Lp2:
	testmem [esi],P_PRES		; Page here?
	jnz	short ResetLk		; Yes, this region no good
	or	ebx,ebx 		; Just starting region?
	jnz	short ChkNSz		; No
	mov	edi,esi 		; Set start of free region
ChkNSz:
	inc	ebx
	cmp	ebx,eax
	jae	FndDemFTEs		; edi -> Demand pages
	jmp	short ContScn		; Keep looking

ResetLk:
	xor	ebx,ebx 		; Look for new region
ContScn:
	add	esi,4			; Next PTE
	loop	TwtyTo24Lp2

	trace_out "Failed to find FTE/Map region, looking for #eax pages"
	trace_out "  Switching to panic back up"

	mov	esi,[PanicMapPTLaddr]
	or	esi,esi
	jz	short SetUpPanic
	mov	ecx,1024		; One PT of entries in Panic region
TwtyTo24LpPn:
	testmem [esi],P_PRES		; Page here?
	jnz	short ResetLkPn 	; Yes, this region no good
	or	ebx,ebx 		; Just starting region?
	jnz	short ChkNSzPn		; No
	mov	edi,esi 		; Set start of free region
ChkNSzPn:
	inc	ebx
	cmp	ebx,eax
	jae	short FndDemFTEsPn	; edi -> Demand pages
	jmp	short ContScnPn 	; Keep looking

ResetLkPn:
	xor	ebx,ebx 		; Look for new region
ContScnPn:
	add	esi,4			; Next PTE
	loop	TwtyTo24LpPn
	debug_out "Failed to find FTE/Map in panic region, looking for #eax pages"
	jmp	IMFail

FndDemFTEsPn:
	mov	eax,edi
	sub	eax,[PanicMapPTLaddr]	    ; PTE index from start of Panic reg
;;;;	    shr     eax,2		    ; This many pages up from start
;;;;	    shl     eax,12		    ; This many bytes up from start
    ; Combine above instructions into one instruction
	shl	eax,10
	add	eax,[PanicMapLaddr]	; Linear address of FTEs
	jmp	SetFTEBase

SetUpPanic:
	or	edi,edi
IFDEF DEBUG
	jnz	short IMMD60
	debug_out "No holes in VMM region at all for panic back up 2"
IMMD60:
ENDIF
	jz	IMFail
	mov	edx,edi
	sub	edx,[VMM_PT_Base]	; PTE index from start of VMM region
;;;;	    shr     edx,2		    ; This many pages up from start
;;;;	    shl     edx,12		    ; This many bytes up from start
    ; Combine above instructions into one instruction
	shl	edx,10
	add	edx,[VMM_Base]		; Linear address of PT
	mov	[PanicMapPTLaddr],edx
	xor	edx,edx 		; Page will be "Locked"
	call	Get_Free_Page
IFDEF DEBUG
	jnc	short IMDX61
	debug_out "Not enough free pages for panic back up 2"
IMDX61:
ENDIF
	jc	IMFail
%OUT NOTE THAT PHYS PAGES PUT IN PANIC REGION ARE NOT ON THE VMM_PG_LIST
	mov	edx,[VMM_PG_List]
	mov	[ebx],edx
	mov	[VMM_PG_List],ebx
IFDEF DEBUG
	inc	[VMM_VMM_Count]
ENDIF
	or	eax,P_AVAIL + PgT_SYS
	cld
	stosd
    ;
    ; Initialize the PT to 0
    ;
	push	eax
	xor	eax,eax
	mov	edi,[PanicMapPTLaddr]
	mov	ecx,1024
	cld
	rep	stosd
	pop	eax
    ;
    ; Put PT into last entry in PD
    ;
	mov	edi,[VMM_PD_Base]
;;;;	    add     edi,4096		    ; End of PD
;;;;	    sub     edi,4		    ; Last entry in PD
	add	edi,4096-4
	mov	edx,edi
	sub	edx,[VMM_PD_Base]
;;;;	    shr     edx,2		    ; /4 bytes per PD entry
;;;;	    shl     edx,22		    ; Times 4Meg per PD entry
    ; Combine above instructions
	shl	edx,20
	mov	[PanicMapLaddr],edx
	testmem [edi],P_PRES
IFDEF DEBUG
	jz	short IMDX62
	debug_out "panic back up PD entry is present 2"
IMDX62:
ENDIF
	jnz	IMFail
IFDEF DEBUG
	push	edi
	push	edx
	sub	edi,[VMM_PD_Base]
	shr	edi,2			; 4 bytes per entry
	mov	edx,edi
	shr	edx,5
	and	edi,0000001Fh
	bts	VMM_PD_Map[edx*4],edi
	pop	edx
	pop	edi
ENDIF
	cld
	stosd
	mov	eax,SzFTE		; Pages for FTE structures
	add	eax,SzMapPTE		; PLUS pages for MAP PT pages
	cmp	eax,1024
IFDEF DEBUG
	jbe	short IMDX63
	debug_out "FTE size > one PT of pages (1024) Panic backup failed 2"
IMDX63:
ENDIF
	ja	IMFail
	mov	eax,[PanicMapLaddr]
	mov	edi,[PanicMapPTLaddr]
	jmp	short SetFTEBase

FndDemFTEs:
	mov	eax,edi
	sub	eax,[VMM_PT_Base]	; PTE index from start of VMM region
;;;;	    shr     eax,2		    ; This many pages up from start
;;;;	    shl     eax,12		    ; This many bytes up from start
    ; Combine above instructions into one instruction
	shl	eax,10
	add	eax,[VMM_Base]		; Linear address of FTEs
SetFTEBase:
	mov	[PageFTE_Base],eax
    ;
    ; Fix up these guys we couldn't do before
    ;
	mov	edx,[VM1CBFTEBase]
	LmaptoPageFTE edx
	mov	[VM1CBFTEBase],edx

	mov	edx,[PageLMapFTEBase]
	LmaptoPageFTE edx
	mov	[PageLMapFTEBase],edx

	mov	edx,SzFTE
	shl	edx,12			; This many bytes for FTE array pages
	add	eax,edx 		; Linear address of Map PTEs
	mov	[PageMgrMapPTEOff],eax
	mov	eax,[PageMgrHeapPTESz]	; Heap size
	shl	eax,2			; Times 4 bytes per PTE entry
	add	eax,[PageMgrMapPTEOff]	; Plus base
	mov	[CBLMapPTEOff],eax	; Is offset of Control Block area
	add	eax,(CBReservedPages + 1) * 4 ; plus PTEs for Control block and PT
	mov	[Debug_PTE_Laddr],eax	; Is offset of DEBUG PTEs
	add	[Debug_PTE_Laddr],1*4	; Up one page
    .erre DEBUGReservedPages GE 3
	add	eax,(DEBUGReservedPages) * 4 ; plus PTEs for DEBUG PTEs
	mov	[PageLMapPTEOff],eax	; Is offset of non-heap PTE
    ;
    ; Set EndFTEs
    ;	DO NOT MESS WITH edi HERE!!
    ;
	mov	ecx,[PageMgrMapPTESz]	; Number of entries

	PageFTEIndxToPtr ecx

	mov	[EndFTEs],ecx		; = end of entries

    ;
    ; Allocate and map the pages for the PageFTE array, and the map region
    ;	and the PhysLinearBase region from the free memory region(s)
    ;
    ; edi points to the first PTE to put the pages
    ;
    ; First do PageFTE array pages
    ;
	mov	ecx,SzFTE
MpNxtPgFTE:
	xor	edx,edx 		; Page will be "Locked"
	call	Get_Free_Page
IFDEF DEBUG
	jnc	short FooDEB1y
	debug_out "No free pages without getting PageFTE array pages"
FooDEB1y:
ENDIF
	jc	IMFail
	mov	edx,[VMM_PG_List]
	mov	[ebx],edx
	mov	[VMM_PG_List],ebx
IFDEF DEBUG
	inc	[VMM_VMM_Count]
ENDIF
	or	eax,P_AVAIL + PgT_SYS
	mov	[edi],eax		; Set PTE
	add	edi,4			; Next PTE
	loop	MpNxtPgFTE
SetFTEDn:
    ;
    ; Next do Map region
    ;
	mov	ecx,SzMapPTE
	mov	esi,IMPDMPtr		; Point into PD
MpNxtPgPTE:
	xor	edx,edx 		; Page will be "Locked"
	call	Get_Free_Page
IFDEF DEBUG
	jnc	short FooDEB1z
	debug_out "No free pages without getting map region PT pages"
FooDEB1z:
ENDIF
	jc	IMFail
	mov	edx,[VMM_PG_List]
	mov	[ebx],edx
	mov	[VMM_PG_List],ebx
IFDEF DEBUG
	inc	[VMM_VMM_Count]
ENDIF
	or	eax,P_AVAIL + PgT_SYS
	mov	[edi],eax		; Set PTE
	add	edi,4			; Next PTE
	mov	[esi],eax		; Set PD entry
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
	add	esi,4			; Next PDE
	loop	MpNxtPgPTE
SetPTEDn:
    ;
    ; Set the map region PTEs to not present pages.
    ;
	mov	ecx, cr3		; Flush the TLB to get this mapping in
	mov	cr3, ecx		;  and discard the previous
	mov	edi,[PageMgrMapPTEOff]
	mov	ecx,[PageMgrMapPTESz]
	xor	eax,eax
	cld
	rep	stosd
    ;
    ; Init all of the PageFTE structures to "free"
    ;
	mov	edi,[PageFTE_Base]
	mov	ecx,[PageMgrMapPTESz]
InitFTELp:
	mov	[edi.FTEFlags],PageFree
	mov	[edi.FTELockCnt],ax
	dec	eax
	mov	[edi.FTEPhysEntry],eax
	inc	eax
	add	edi,SIZE PageFTE
	loop	InitFTELp
    ;
    ; Init the free Sentinels. Right now there is ONE Sentinel that
    ;	identifies the WHOLE map region.
    ;
	mov	edi,[PageLMapFTEBase]
	setflag [edi.FTEFlags],PageFreeSent
	mov	eax,[PageLMapPTESz]
	testreg eax,0FFFF0000h
IFDEF DEBUG
	jz	short IMMD10
	debug_out "PageLMapPTESz #eax > FFFFh"
IMMD10:
ENDIF
	jnz	IMFail
	mov	[edi.FTEFreeSize],ax
	mov	[edi.FTEFreePrev],0
	mov	[edi.FTEFreeNext],0
	mov	[FreeSentHead],edi
	mov	[FreeSentTail],edi
	inc	[MMgrInited]
    ;
    ; Now do the PhysLinearBase region
    ;
	mov	eax,[VMM_Base]
	shr	eax, 22 		; Index into page dir of VMM start
	mov	ecx,eax
	and	eax,0000001Fh		; Bit index of this bit
	shr	ecx,5			; Dword index of this bit
	mov	IMPhysLimB,eax
	mov	IMPhysLimDW,ecx
    ;
    ; Set the LRU vars.
    ;
	xor	esi,esi
	mov	edi,offset32 MMGR_LRU_Tot_Reset
	mov	eax,[LRUTotReset]
	VMMCall Get_Profile_Decimal_Int

	cmp	eax,100
	jae	short TotOK
	mov	eax,100
	trace_out "LRUSWEEPRESET is too small adjusting it to #EAX"
TotOK:
	mov	[LRUTotReset],eax
	xor	esi,esi
	mov	edi,offset32 MMGR_LRU_Sweep_Freq
	mov	eax,[LRUHiInterval]
	VMMCall Get_Profile_Decimal_Int

	cmp	eax,5
	jae	short SwOK1
	mov	eax,5
	trace_out "LRUSWEEPFREQ is too small adjusting it to #EAX"
SwOK1:
	cmp	eax,0000FFFFh
	jbe	short SwOK2
	mov	eax,0000FFFFh
	trace_out "LRUSWEEPFREQ is too big adjusting it to #EAX"
SwOK2:
	mov	[LRUHiInterval],eax
	xor	esi,esi
	mov	edi,offset32 MMGR_LRU_Rt_Mult
	mov	eax,[LRUHiLowMult]
	VMMCall Get_Profile_Decimal_Int

	or	eax,eax
	jnz	short RateMultOk
	trace_out "LRULOWRATEMULT is 0, adjusting it to 1"
	inc	eax
RateMultOk:
	cmp	eax,0000FFFFh
	jbe	short RateMultOk2
	mov	eax,0000FFFFh
	trace_out "LRULOWRATEMULT is too large, adjusting it to #EAX"
RateMultOk2:
	mov	[LRUHiLowMult],eax
	mul	[LRUHiInterval]
	mov	[LRULoInterval],eax
	xor	esi,esi
	mov	edi,offset32 MMGR_LRU_Sweep_Length
	mov	eax,[LRUCount]
	VMMCall Get_Profile_Decimal_Int

	jz	short LenCompVal
	jnc	short ChkSwpVal
LenCompVal:
	mov	eax,[LRUTotReset]
	xor	edx,edx
	div	[LRUHiInterval]
	or	eax,eax
	jnz	short Valok3
	inc	eax
Valok3:
	mov	ecx,eax
	mov	eax,1024		; 4 Meg worth of pages
	xor	edx,edx
	div	ecx
	jmp	short ChkSwpVal

ChkSwpVal:
	or	eax,eax
	jnz	short LenOK1
	inc	eax
	trace_out "LRUSWEEPLEN is to small adjusting it to #EAX"
LenOK1:
	cmp	eax,[SzPhysToFTE]
	jbe	short ValOK
	mov	eax,[SzPhysToFTE]
	trace_out "LRUSWEEPLEN is to big adjusting it to #EAX"
ValOK:
	mov	[LRUCount],eax
	xor	esi,esi
	mov	edi,offset32 MMGR_LRU_Low_Wat
	mov	eax,[LRULowWater]
	VMMCall Get_Profile_Decimal_Int

.errnz MMGR_UNLOCK_RESERVE GT 6
	cmp	eax,6
	jae	short LowWatOK
	mov	eax,6
	trace_out "LRUSWEEPLOWWATER is too small adjusting it to #EAX"
LowWatOK:
	mov	[LRULowWater],eax
	xor	esi,esi
	mov	edi,offset32 MMGR_LRU_Rate_Time_Out
	mov	eax,[LRURateTimeOut]
	VMMCall Get_Profile_Decimal_Int

	cmp	eax,200
	jae	short RtChgOK
	mov	eax,200
	trace_out "LRURATECHNGTIME is too small adjusting it to #EAX"
RtChgOK:
	mov	[LRURateTimeOut],eax
    ;
    ; If debugger installed, make whole base phys linear present
    ;	unless system.ini override.
    ;
	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short No_Deb		;   N:
	xor	esi,esi
	mov	edi,offset32 MMGR_Debug_PL
	xor	eax,eax
	dec	eax			; Default True

	VMMCall Get_Profile_Boolean

	or	eax,eax 		; TRUE?
	jz	short No_Deb		; No.
	lea	edi,IMPhysLinBits
	xor	eax,eax 		; Start at bit 0
	mov	ecx,[PhysLinearBaseEnd]
	sub	ecx,[PhysLinearBase]
	shr	ecx,12			; Size of base phys linear in pages
	add	ecx,1024 - 1
	shr	ecx,10
Debug_MarkLp:
	bts	dword ptr [edi],eax
	inc	eax
	cmp	eax,32
	jb	short CheckLim1
	xor	eax,eax
	add	edi,4
CheckLim1:
    ;
    ; NOTE: KNOW that there is enough PD room for the base phys linear
    ;	    region, so we don't have to range check.
    ;
PLOK1:
	loop	Debug_MarkLp
No_Deb:
	lea	edi,IMPhysLinBits
    ;
    ; Always map 0-4Meg of phys memory
    ;
	bts	dword ptr [edi],0
    ;
    ; NOTE that we have already marked all of the PD entries in IMPhysLinBits
    ;	for the memory on the free list.
    ;
    ; Scan all of the memory mapped in the VMM regions and make sure those
    ;	pieces of the PHYS linear region exist.
    ;
    ; NOTE: KNOW all of these phys pages are < SzPhysToFTE, and we know
    ;	    that there is enough PD room for the base phys linear
    ;	    region, so we don't have to range check.
    ;
    ;
	mov	ecx,[VMM_Size]		; Look at whole VMM region page table
	add	ecx,[VMM_Init_Size]
	mov	esi,[VMM_PT_Base]	; Lin addr of VMM PTEs
MarkVMMPhysLp:
	cld
	lodsd
	testreg eax,P_PRES
	jz	short SkpVMMP
	shr	eax,22			; Lin addr to page dir index
	mov	edx,eax
	and	eax,0000001Fh		; Bit index of this bit
	shr	edx,5			; Dword index of this bit
IFDEF DEBUG
	cmp	edx,IMPhysLimDW
	jb	short IMMX10
	ja	short IMMX05
	cmp	eax,IMPhysLimB
	jb	short IMMX10
IMMX05:
	debug_out "Phys page out of PHYSLINEAR range Init MMGR"
IMMX10:
ENDIF
	bts	dword ptr [edi][edx*4],eax
SkpVMMP:
	loop	MarkVMMPhysLp
    ;
    ; Now check for USER setting of ranges to include in PHYS linear
    ;
	mov	edi,offset32 MMGR_Set_PL
	xor	esi,esi 		; in WIN386 section
	VMMcall Get_Profile_String	; Get first occurance
	mov	esi,edx
	jc	short NoUserPhysL	; Not found
	jmp	short DoUserReg

NextUserReg:
	mov	edi,offset32 MMGR_Set_PL
	xchg	edx,esi
	VMMcall Get_Next_Profile_String ; Get next occurance
	xchg	edx,esi
	jc	short NoUserPhysL	; No more
DoUserReg:
	xchg	edx,esi
	VMMcall Convert_Decimal_String	; Get start of range
	xchg	edx,esi
	or	eax,eax 		; Did we read a number?
	jz	short NextUserReg	; No, Invalid number

	mov	ecx,eax 		; Start in ecx
	lodsb
	cmp	al,'-'			; Check for separator
	jnz	short NextUserReg	; Invalid range

	xchg	edx,esi
	VMMcall Convert_Decimal_String	; Get end of range
	xchg	edx,esi

	or	eax,eax 		; Did we read a number?
	jz	short NextUserReg	; No, Invalid number
    ;
    ; eax is end of range
    ; ecx is start of range
    ;
	cmp	ecx,eax
	jae	short NextUserReg	; Invalid range start >= End
	shr	ecx,2			; Round start DOWN to mult of 4Meg
					;   And convert to PD index
	add	eax,3			; Round end UP to mult of 4Meg
	shr	eax,2			;   And convert to PD index
	cmp	ecx,PHYSLINBITARRSZ
	jae	short NextUserReg	; Invalid range start >= addressability
	cmp	eax,PHYSLINBITARRSZ
	ja	short NextUserReg	; Invalid range end > addressability
	xchg	eax,ecx 		; ECX = end, EAX = start
	sub	ecx,eax 		; ECX is count of PD entries
	lea	edi,IMPhysLinBits
	mov	edx,eax
	and	eax,0000001Fh		; Bit index of this bit
	shr	edx,5			; Dword index of this bit
MarkPLLoop:
	bts	dword ptr [edi][edx*4],eax
	inc	eax
	cmp	eax,32
	jb	short ContMark
	xor	eax,eax 		; Bit 0
	inc	edx			; of next dword
ContMark:
	loop	MarkPLLoop
	jmp	short NextUserReg	; Keep looking

NoUserPhysL:
    ;
    ; Now set up the BASE phys linear map
    ;
	lea	ebx,IMPhysLinBits
	mov	esi,P_AVAIL + PgT_SYS	; Starting at page 0 for map
	xor	eax,eax 		; Page 0 is BIT 0
	xor	edx,edx 		; Of 0th DWORD
	mov	edi,[VMM_PD_Base]
	add	edi,PHYLINEARBASEPAGEDIRINDX * 4 ; Skip up to Phys Lin region
	mov	ecx,[PhysLinearBaseEnd]
	sub	ecx,[PhysLinearBase]
	shr	ecx,12			; Size of base phys linear in pages
	add	ecx,1024 - 1
	shr	ecx,10			; This many pages for base region
MpNxtPhysPg:
	bt	[ebx][edx*4],eax	; Want to map this?
	jnc	DEBFAR SkipThisPL	; No
	push	edx
	push	ebx
	push	eax
	xor	edx,edx 		; Page will be "Locked"
	call	Get_Free_Page
IFDEF DEBUG
	jnc	short FooDEB1x
	debug_out "No free pages without getting BASE Phys Linear PT pages"
FooDEB1x:
ENDIF
	jc	IMFail
	mov	edx,[PHYSLIN_PG_List]
	mov	[ebx],edx
	mov	[PHYSLIN_PG_List],ebx
	and	eax,0FFFFF000h
	or	eax,P_AVAIL + PgT_SYS
	mov	dword ptr [edi],eax	; Set PD entry
IFDEF DEBUG
	push	edi
	push	edx
	sub	edi,[VMM_PD_Base]
	shr	edi,2			; 4 bytes per entry
	mov	edx,edi
	shr	edx,5
	and	edi,0000001Fh
	bts	VMM_PD_Map[edx*4],edi
	pop	edx
	pop	edi
ENDIF
    ;
    ; Map page at first page in Map region and initialize it
    ;
	push	edi			; Save PD pointer
	push	ecx			; And count of PTE pages left
	mov	edi,[PageMgrMapPTEOff]
	cld
	mov	[edi],eax		; Set PTE
	mov	edi,[PageMgrMapBase]	; Point to this page
	mov	eax,esi 		; Page #'s for PT
	mov	ecx, cr3		; Flush the TLB to get this mapping in
	mov	cr3, ecx		;  and discard the previous
	mov	ecx,1024		; 1024 PTE per PT page
	cld
IPhysPgLp:
	stosd
	add	eax,4096		; Next page
	loop	IPhysPgLp
	pop	ecx			; PTE pages left
	pop	edi			; PD pointer
	pop	eax			; PhysLinear PD page bit indx
	pop	ebx			; PhysLinear bit array pointer
	pop	edx			; PhysLinear PD page dword indx
SkipThisPL:
	add	esi,(4096 * 1024)	; Next PD entry
	add	edi,4
	inc	eax
	cmp	eax,32
	jb	short NotNextPD
	xor	eax,eax 		; Bit 0
	inc	edx			; Of next DWORD
NotNextPD:
	dec	ecx
	jnz	MpNxtPhysPg
    ;
    ; Now set up the EXTENDED phys linear map (if any)
    ;
	mov	edi,[VMM_PD_Base]
	mov	esi,[VMM_Base]
	shr	esi, 22 		; Index into page dir of VMM start
	lea	esi,[edi][esi*4]	; Phys Linear region of PD stops here

	mov	eax,[PhysLinearBaseEnd]
	sub	eax,[PhysLinearBase]
	shr	eax,12			; Size of base phys linear in pages
	add	eax,1024 - 1
	shr	eax,10			; This many pages for base region
	mov	edx,eax
	mov	ebx,eax
	add	eax,PHYLINEARBASEPAGEDIRINDX
	shl	eax,2			; Times 4
	add	edi,eax
	mov	eax,edx
	and	eax,0000001Fh		; Bit index of this bit
	shr	edx,5			; Dword index of this bit
	mov	ecx,PHYSLINBITARRSZ
	sub	ecx,ebx 		; This many bits to examine
	lea	ebx,IMPhysLinBits
SetExtPLMap:
	bt	[ebx][edx*4],eax	; Want to map this?
	jnc	DEBFAR SkipThisEPL	; No
	push	ebx
	push	eax
	push	edx
	xor	edx,edx 		; Page will be "Locked"
	call	Get_Free_Page
IFDEF DEBUG
	jnc	short FooDEB1x2
	debug_out "No free pages without getting EXTRA Phys Linear PT pages"
FooDEB1x2:
ENDIF
	jc	IMFail
	mov	edx,[PHYSLIN_PG_List]
	mov	[ebx],edx
	mov	[PHYSLIN_PG_List],ebx
	and	eax,0FFFFF000h
	or	eax,P_AVAIL + PgT_SYS
	cmp	edi,esi
IFDEF DEBUG
	jb	short IMMDX30
	debug_out "Exhausted Phys Linear PD space Init MMGR"
IMMDX30:
ENDIF
	jae	IMFail
IFDEF DEBUG
	push	edi
	push	edx
	sub	edi,[VMM_PD_Base]
	shr	edi,2			; 4 bytes per entry
	mov	edx,edi
	shr	edx,5
	and	edi,0000001Fh
	bts	VMM_PD_Map[edx*4],edi
	pop	edx
	pop	edi
ENDIF
	cld
	stosd				; Set PD entry and advance pointer
    ;
    ; Map page at first page in Map region and initialize it
    ;
	push	edi			; Save PD pointer
	push	ecx			; And count of bits left to examine
	mov	edi,[PageMgrMapPTEOff]
	cld
	mov	[edi],eax		; Set PTE
	mov	edi,[PageMgrMapBase]	; Point to this page
	mov	eax,dword ptr [esp+8]	; Dword index of bit
	shl	eax,5			; Times 32 bits per dword
	add	eax,dword ptr [esp+12]	; Plus bit in this dword yields PD index
					;   if this was mapped linear
	shl	eax,22			; Times 4 Meg is PHYS addr of first page
	or	eax,P_AVAIL + PgT_SYS
	mov	ecx, cr3		; Flush the TLB to get this mapping in
	mov	cr3, ecx		;  and discard the previous
	mov	ecx,1024		; 1024 PTE per PT page
	cld
IPhysPgLp2:
	stosd
	add	eax,4096		; Next page
	loop	IPhysPgLp2
	pop	ecx			; Bits left to examine
	pop	edi			; PD pointer
	pop	edx			; PhysLinear PD page dword indx
	pop	eax			; PhysLinear PD page bit indx
	pop	ebx			; PhysLinear bit array pointer
SkipThisEPL:
	inc	eax
	cmp	eax,32
	jb	short NotNextDW3
	xor	eax,eax 		; Bit 0
	inc	edx			; of next dword
NotNextDW3:
	dec	ecx
	jnz	SetExtPLMap
    ;
    ; Clear off the mapping at Map base
    ;
	mov	edi,[PageMgrMapPTEOff]
	mov	dword ptr [edi],0

	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  disappear

	inc	[MMgrInited]

    ;
    ; Form the VM_Low_PG_list for the memory from 0 up to First_VM_Page
    ;

	mov	esi,[VM1PTptr]		; ESI = linear addr of first PTE
	mov	ecx,[First_VM_Page]	; This many pages
FVMPLP:
	mov	eax,[esi]
	testreg eax,P_PRES
IFDEF DEBUG
	jnz	short FooDEB10
	debug_out "Not Present page before First_VM_Page"
FooDEB10:
ENDIF
	jz	short SkpFTE1
	shr	eax,12			; Page number
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	mov	ebx,[VM_Low_PG_list]
IFDEF DEBUG
	cmp	dword ptr [eax],MAX_PSBL_PHYS_PG_CNT
	jb	short FooDEB11
	debug_out "Non free (<MAX_PSBL_PHYS_PG_CNT) PhysToFTEMap below First_VM_Page"
FooDEB11:
ENDIF
	mov	[eax],ebx
	mov	[VM_Low_PG_list],eax
SkpFTE1:
	add	esi,4			; Next PTE
	loop	FVMPLP
    ;
    ; Set VM1BaseMapLPage from Last_VM_Page
    ;
	mov	eax,[Last_VM_Page]
	inc	eax
	mov	[VM1BaseMapLPage],eax
ThreTo4Done:
    ;
    ; Scan the memory of the VMM to finish VMM_PG_List and VMM_Init_PG_List
    ;
	mov	eax,[VMM_Init_Base]
	mov	INITSTrt,eax
	mov	ecx,[VMM_Init_Size]
	shl	ecx,12
	add	eax,ecx
	mov	INITEnd,eax

	mov	ecx,[VMM_Size]		; Look at whole VMM region page table
	add	ecx,[VMM_Init_Size]
	mov	esi,[VMM_PT_Base]	; Lin addr of VMM PTEs
	mov	edi,[VMM_Base]		; Linear address of VMM
TwtyTo24Lp3:
	mov	eax,[esi]
	testreg eax,P_PRES
	jz	DEBFAR SkpFTE3
	mov	ebx,eax
	shr	eax,12			; Page number
	and	ebx,PG_TYPE
	shr	ebx,9			; Type info
IFDEF DEBUG
	cmp	bl,PG_SYS
	jz	short pgOK12
	debug_out "Odd page type in VMM region #ebx"
pgOK12:
ENDIF
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	cmp	edi,INITSTrt		; Init page?
	jb	short StNIPg		; No
	cmp	edi,INITEnd		; Init Page?
	jae	short StNIPg		; No
	mov	ebx,[VMM_Init_PG_List]
IFDEF DEBUG
	cmp	dword ptr [eax],MAX_PSBL_PHYS_PG_CNT
	jb	short FooDEB13
	debug_out "Non Free (<MAX_PSBL_PHYS_PG_CNT) PhysToFTEMap VMM Init page"
FooDEB13:
ENDIF
	mov	[eax],ebx
	mov	[VMM_Init_PG_List],eax
IFDEF DEBUG
	inc	[VMM_Init_Count]
ENDIF
	jmp	short StIPg

StNIPg:
    ;
    ; We have already started this list so an entry that isn't free
    ;  is simply skipped.
    ;
	cmp	dword ptr [eax],MAX_PSBL_PHYS_PG_CNT
	jae	short StIPg
	mov	ebx,[VMM_PG_List]
	mov	[eax],ebx
	mov	[VMM_PG_List],eax
IFDEF DEBUG
	inc	[VMM_VMM_Count]
ENDIF
StIPg:
SkpFTE3:
	add	esi,4			; Next PTE
	add	edi,4096		; Next Linear address
	dec	ecx			; Too far for Loop
	jnz	TwtyTo24Lp3
IFDEF DEBUG
	mov	eax,[VMM_Init_Count]
	or	eax,eax
	jnz	short IMD40
	debug_out "Init Count == 0 _Initialize_Memory_Manager!!!!!!!!!"
IMD40:
ENDIF
    ;
    ; Build the Nul page handle
    ;
    ; Take a page off of the free list and make it the NUL page.
    ;
    ; Note that the V86MMGR MAY adjust the address later when it does the
    ;	ROM scan which will allow us to RECOVER this page and put it
    ;	back on the free list.
    ;
	xor	edx,edx 		; Page will be "Locked"
	call	Get_Free_Page
IFDEF DEBUG
	jnc	short IMMD30
	debug_out "Could not alloc NUL page"
IMMD30:
ENDIF
	jc	IMFail
	and	eax,0FFFFF000H		; Mask to address
	or	eax,PgT_SYS + P_AVAIL	; Nul page is a system page

	mov	edi,[PageLMapPTEOff]
	mov	ecx,[PageLMapPTESz]
	mov	esi,[PageLMapFTEBase]
NulFTELoop:
	testmem [esi.FTEFlags],PageFree
	jnz	short HaveNullFTE
	add	edi,4
	add	esi,SIZE PageFTE
	loop	NulFTELoop
	debug_out "Could not find a free FTE for NUL handle"
	jmp	IMFail

HaveNullFTE:
	mov	[esi.FTEFlags],PageFixedPg
	mov	[esi.FTEHiLnkNibs],0
	mov	dword ptr [esi.FTENextLRULow],0
.erre	FTEPrevLRULow EQ (FTENextLRULow+2)
	mov	dword ptr [esi.FTEHiLnkNibs],0
	mov	[esi.FTELockCnt],1
	mov	[esi.FTEPhysEntry],eax
	mov	[edi],eax
	mov	dword ptr [ebx],esi	; Back link
    ;
    ; REBUILD THE FreeSentinel LIST
    ;
	mov	edi,esi
	add	edi,SIZE PageFTE
	mov	eax,edi
	sub	eax,[PageLMapFTEBase]

	SztoPageFTEIndex eax

	sub	eax,[PageLMapPTESz]
	neg	eax
	setflag [edi.FTEFlags],PageFreeSent
	testreg eax,0FFFF0000h
IFDEF DEBUG
	jz	short IMMD20
	debug_out "#eax > FFFFh"
IMMD20:
ENDIF
	jnz	IMFail
	mov	[edi.FTEFreeSize],ax
	mov	[edi.FTEFreePrev],0
	mov	[edi.FTEFreeNext],0
	mov	[FreeSentHead],edi
	mov	[FreeSentTail],edi
	mov	edx,offset32 NulHandStr
	mov	ebx,[Sys_Handle_List]
	cmp	ebx,0FFFFFFFFh
	jz	short FirstSysHand
	mov	[ebx.HandListBlink],edx
FirstSysHand:
	mov	[Sys_Handle_List],edx
IFDEF DEBUG
	mov	[edx.PgHndSig],HandleSig
ENDIF
	mov	[edx.HandFTEPtr],esi
	mov	[edx.HandListFlink],ebx
	mov	[edx.HandSize4k],0FFFFFFFFh
	mov	[edx.HandListBlink],0FFFFFFFFh
	mov	[edx.HandVMHand],0
	mov	[NulPageHandle],edx

	call	SetPhys_Count

;
; Initialize the VM1 Control Block
;   First allocate pages for it and map them at CBLMapPTEOff
;
	mov	eax,[VMCBSize]
	cmp	eax,CBReservedPages
IFDEF DEBUG
	jbe	short IM100
	debug_out "CBReservedPages to small _Initialize_Memory_Manager"
IM100:
ENDIF
	ja	IMFail
    ;
    ; Free the CB at its old Linear adress
    ;
	mov	edi,[VM1PTptr]		; EAX = linear addr of VM1 PT
	sub	edi,[VMM_Base]		; offset from VMM base
;;;;	    shr     edi,12		    ; Page offset of it in VMM region
;;;;	    shl     edi,2		    ; Times 4 bytes per PTE
;;;; Combine above instructions
	shr	edi,10
	add	edi,[VMM_PT_Base]	; Point to PTE of VM1 0-4Meg PT
	xor	esi,esi
	xchg	esi,[edi]		; Make page not present at old loc
    ;
    ; take the page off VMM_PG_List
    ;
	mov	ebx,esi
	shr	ebx,12			; Page #
	shl	ebx,2
	add	ebx,[PhysToFTEMapPtr]
	mov	edx,[VMM_PG_List]
	cmp	edx,ebx
	jnz	short UnlnkStrt
	mov	[ebx],edx
	mov	[VMM_PG_List],ecx
	jmp	short Unlnked

UnlnkLp:
	mov	edx,[edx]
UnlnkStrt:
	inc	edx
	jz	short Unlnked2
	dec	edx
	cmp	[edx],ebx
	jnz	short UnlnkLp
	mov	eax,[ebx]
	mov	[edx],eax
Unlnked:
IFDEF DEBUG
	dec	[VMM_VMM_Count]
ENDIF
Unlnked2:
    ;
    ; Allocate pages for CB and map them
    ;
	mov	ecx,[VMCBSize]
	inc	ecx			; One more page for PT in eax
	mov	eax,esi 		; Phys addr of VM PT page
	and	eax,0FFFFF000h		; Mask to address
	mov	IMVm1PTP,eax		; Save (to stuff in CB_PT_Phys_ptr)
	mov	esi,[VM1CBFTEBase]	; First FTE of CB handle

	mov	edx,offset32 VM1CBHandStr
	mov	edi,[Sys_Handle_List]
	cmp	edi,0FFFFFFFFh
	jz	short FirstSysHand2
	mov	[edi.HandListBlink],edx
FirstSysHand2:
	mov	[Sys_Handle_List],edx
IFDEF DEBUG
	mov	[edx.PgHndSig],HandleSig
ENDIF
	mov	[edx.HandFTEPtr],esi
	mov	[edx.HandListFlink],edi
	mov	[edx.HandListBlink],0FFFFFFFFh
	mov	[edx.HandVMHand],0
	mov	[edx.HandSize4k],ecx
	mov	[VM1CBHand],edx
	mov	edi,[CBLMapPTEOff]
	mov	edx,00000001h + (PageFixedPg SHL 16)
	jmp	short SetCBPage

SetCBLp:
	add	esi,SIZE PageFTE
	push	edx
	xor	edx,edx 		; Page will be "Locked"
	call	Get_Free_Page
	pop	edx
IFDEF DEBUG
	jnc	short FooDEB30
	debug_out "No free pages without getting CB pages"
FooDEB30:
ENDIF
	jc	IMFail
SetCBPage:
	and	eax,0FFFFF000h
	or	eax,PgT_SYS + P_AVAIL	; system page
	cld
	stosd				; VM1 PT
	mov	[ebx],esi		; Back link
	mov	[esi.FTEPhysEntry],eax
	mov	dword ptr [esi.FTENextLRULow],0
.erre	FTEPrevLRULow EQ (FTENextLRULow+2)
	mov	dword ptr [esi.FTELockCnt],edx
.erre	FTEFlags EQ (FTELockCnt+2)
.erre	FTEHiLnkNibs EQ (FTEFlags+1)
.erre	(SIZE FTELockCnt) EQ 2
.erre	(SIZE FTEHiLnkNibs) EQ 1
	loop	SetCBLp
	inc	[MMgrInited]

	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  appear, disappear
    ;
    ; Set current VMCBEndOff
    ;
	mov	eax,SIZE VMCB_struc
	add	eax,3
	and	eax,11111111111111111111111111111100b
	mov	[VMCBEndOff],eax
    ;
    ; Init control block and set up Cur_VM_Handle.
    ; NOTE!  WARNING!  Don't set up Cur_VM_Handle until the VM handle
    ; has been zeroed or else VMTRAP will blow up.
    ;
	mov	ebx,[SYS_VM_Handle]
	mov	edi,ebx
	mov	ecx,SIZE VMCB_struc
	add	ecx,3
	shr	ecx,2			; Size in dwords
	xor	eax,eax
	cld
	rep	stosd			; Zero it out

	mov	[Cur_VM_Handle], ebx

	mov	eax,ebx
	sub	eax,4096
	mov	[ebx.CB_PgTable_ptr],eax ; Lin addr of PT
	mov	eax,IMVm1PTP		; Phys addr of PT
	mov	[ebx.CB_PT_Phys_ptr],eax
	mov	[ebx.CB_MMGR_Flags],CB_MMGR_Resumed ; SYS VM is resumed
	mov	eax,[VM1CBHand] 	; Handle of control block
	mov	[ebx.CB_CB_Hand],eax
	mov	[ebx.CB_MMGR_HandHd],0FFFFFFFFh ; No VM handles yet

	mov	esi,[MMGR_PD_VM_Addr_Start]
	mov	eax,dword ptr [esi]
	or	eax,eax
IFDEF DEBUG
	jz	short IMD200
	debug_out "Present PD entry at MMGR_PD_VM_Addr_Start = #esi"
IMD200:
ENDIF
	jnz	DEBFAR IMFail
	mov	eax,[ebx.CB_PT_Phys_ptr]
	or	eax,PgT_SYS + P_AVAIL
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
	mov	eax,[MMGR_PD_VM_Linr_Start]
	mov	[ebx.CB_RHigh_Linear],eax
	mov	[ebx.CB_RVMID],1	; Sys VM Handle is VMID 1

	call	InitializeAllocBytes	; Init allocate bytes stuff
	jc	DEBFAR IMFail

	call	Mem_Init_Dev_V86

	inc	[MMgrInited]
    ;
    ; Copy HiDOS list into heap object (can't leave this in low memory cause
    ;	it will get stomped).
    ;
	mov	esi,IMHiDOSList
	or	esi,esi
IFDEF DEBUG
	jnz	short IMD400
	debug_out "No Hi DOS list from loader"
IMD400:
ENDIF
	jz	short IMNoHiDos
	xor	ecx,ecx
IMCompSz:
	cld
.erre (SIZE Common_Memory_struc) EQ 4
	lodsd
	lea	ecx,[ecx+4]
	or	eax,eax
	jnz	short IMCompSz
	push	ecx

	VMMCall _HeapAllocate,<ecx,0>

	pop	ecx
	or	eax,eax
IFDEF DEBUG
	jnz	short IMD410
	debug_out "Could not allocate Hi DOS region heap object"
IMD410:
ENDIF
	jz	short IMFail
	mov	[HiDOSAvailList],eax
	mov	edi,eax
	mov	esi,IMHiDOSList
	shr	ecx,2			; Know this is a mult of 4
	cld
	rep	movsd
IMNoHiDos:

IFDEF DEBUG
	call	Validate_Free_List
	call	Validate_PgDir
    ;
    ; Enable paging display if specified.
    ;
	xor	esi,esi
	mov	edi,offset32 INIEnableMono
	xor	eax,eax 		; Default False

	VMMCall Get_Profile_Boolean

	or	eax,eax 		; TRUE?
	jz	short NoMonoD		; No.
	call	MDIMEnable
NoMonoD:
ENDIF
    ;
    ; Set OK return from _Initialize_Memory_Manager
    ;
	xor	eax,eax
	dec	eax			; OK
	mov	edx,eax

	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

IMFail:
	VMMcall Fatal_Memory_Error

EndProc _Initialize_Memory_Manager

;
; _MMGR_Device_Init_Complete
;
; ENTRY:
;	Called right before the Init_Complete device control call is made
;	At this point all of the devices have had their Sys_Critical_Init
;	and Device_Init calls made
;
; DESCRIPTION:
;	This sets the PagerType variable
;
; EXIT:
;	None
;
; USES:
;	C standard
;
BeginProc _MMGR_Device_Init_Complete, PUBLIC

	enter	0,0

	push	esi
	push	edi
	push	ebx

	mov	[PagerType], 1		; Assume no pager
	VxDcall PageSwap_Get_Version
	or	eax, eax		; Q: Is PageSwap installed?
	jz	SHORT DICDone		;    N: Done!
	mov	[PagerType], bl 	;    Y: Set pager type
	cmp	eax,300h		; Q: Supports phys change on in/out?
	jb	short DICDone		;    N:
	setflag [MMGRPgFlags],MMGRPF_PSPhys
DICDone:
IFDEF DEBUG
	trace_out "*******************************************************************************"
	trace_out "**** THIS IS A DEBUG RELEASE -- Don't report bugs about it being big or    ****"
	trace_out "**** slow or we'll put back in the huge, irritating debug banner message!  ****"
	trace_out "*******************************************************************************"

	VMMCall Get_VMM_Version

	mov	edx,eax
	xchg	ah,al
	movzx	eax,al

	VMMCAll Debug_Convert_Hex_Decimal

	trace_out "VMM Version #AL",NO_EOL
	movzx	eax,dl

	VMMCAll Debug_Convert_Hex_Decimal

	trace_out ".#AL - Build Rev ",NO_EOL

	mov	eax,ecx

	VMMCAll Debug_Convert_Hex_Decimal

	trace_out "#EAX"
ENDIF
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc _MMGR_Device_Init_Complete

;
; Set Phys_Count variable
;
; USES: Flags
;
;
BeginProc SetPhys_Count,PUBLIC

	push	eax
	push	edx
	push	esi
	push	ecx
	mov	esi,[PhysToFTEMapPtr]
	mov	ecx,[SzPhysToFTE]
	xor	edx,edx
	cld
CntLp:
	lodsd
	cmp	eax,MAX_PSBL_PHYS_PG_CNT
	jb	short NoPage
	inc	edx
NoPage:
	loop	CntLp
	dec	edx			; DO NOT INCLUDE THE NUL PAGE ENTRY
	mov	[Phys_Count],edx
	pop	ecx
	pop	esi
	pop	edx
	pop	eax
	ret

EndProc SetPhys_Count

BeginDoc
;******************************************************************************
;
;   MMGR_SetNULPageAddr (Initialization only)
;
;   DESCRIPTION:
;	This call is used by the V86MMGR device to set the physical address
;	of the system nul page.
;
;	It is called at device Init_Complete time to set the address of a
;	  KNOWN non-existant page in the system. This is called by the V86MMGR
;	  device because he does memory scans and therefore has a good idea
;	  about what a good page will be.
;
;   ENTRY:
;	EAX is PHYSICAL address for NUL Page (Page number << 12)
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc MMGR_SetNULPageAddr, SERVICE

	pushad

	and	eax,0FFFFF000h		; Mask to address only

	mov	esi,[NulPageHandle]
IFDEF DEBUG
	Assert_Mem_Handle esi
	jnc	short SNP10
	debug_out "Bad handle #esi MMGR_SetNULPageAddr"
SNP10:
ENDIF
	mov	esi,[esi.HandFTEPtr]
	mov	edi,[esi.FTEPhysEntry]
	mov	edx,edi 		; Save phys addr of PREV NUL page
	and	edx,0FFFFF000h		; Mask to address
	shr	edi,12
	and	[esi.FTEPhysEntry],0FFFh ; Mask out old address
	or	[esi.FTEPhysEntry],eax	 ; Set new phys address
	shr	eax,12
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
IFDEF DEBUG
	cmp	dword ptr [eax],MAX_PSBL_PHYS_PG_CNT
	jb	short SNP20
	debug_out "MMGR_SetNULPageAddr page set is known"
SNP20:
	cmp	dword ptr [eax],0
	je	short SNP25
	debug_out "MMGR_SetNULPageAddr page set is region Sentinel"
SNP25:
ENDIF
	mov	[eax],esi
	mov	edi,[esi.FTEPhysEntry]
	PageFTEtoPTEmap esi
	mov	[esi],edi
    ;
    ; Must now scan the PT of the SYS VM and change any PTEs which map the
    ;	OLD NUL page so that they map the NEW NUL Page.
    ;
    ; EDI is PTE entry (complete) for NEW NUL page
    ; EDX is PTE entry (address only) for OLD NUL page
    ;
	mov	ebx,[SYS_VM_Handle]
	mov	esi,[MMGR_MinPgPage]
	mov	ecx,NOWRAP_MAX_V86_PAGE ; Assume wrap is off
	bt	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
	jc	short SNPWrpst
	mov	ecx,WRAP_MAX_V86_PAGE	; wrap is on
SNPWrpst:
	sub	ecx,esi 		; Count of pages to look at
	shl	esi,2			; 4 bytes per PTE
	add	esi,[ebx.CB_PgTable_ptr] ; point to first PTE
SNP_ScanLP:
	cld
	lodsd
	testreg eax,P_PRES
IFDEF DEBUG
	jnz	short SNPPres
    ;
    ; On debug version need to check for not present nul pages
    ;	mapped PageDEBUGNulFault.
    ;
    ; NOTE that there may be not-present NUL page maps which have
    ;	been changed to HOOKED pages by someone, skip those.
    ;
	mov	ebx,eax
	and	ebx,PG_TYPE
	cmp	ebx,PgT_SYS
	jne	short SNPSkip
	and	eax,0FFFFF000h
	cmp	eax,edx
	jne	short SNPSkip
	mov	dword ptr [esi - 4],edi
	clrflag [esi-4], P_PRES
	jmp	short SNPSkip

SNPPres:
ENDIF
	jz	short SNPSkip
	and	eax,0FFFFF000h
	cmp	eax,edx
	jne	short SNPSkip
	mov	dword ptr [esi - 4],edi
SNPSkip:
	loop	SNP_ScanLP
	mov	eax,cr3 		; Flush the TLB so changes take
	mov	cr3,eax
    ;
    ; Put the old NUL page onto the free list
    ;
	mov	edi,edx
	xor	edx,edx 		; Page was locked
	call	PutOnFreeSort
IFDEF DEBUG
	call	Validate_Free_List
ENDIF
	popad
	ret

EndProc MMGR_SetNULPageAddr

;**
;
; GetGlobalRing0V86IntMapBase()
;
BeginProc _GetGlblRng0V86IntBase, SERVICE

	mov	eax,[Ring0V86MapBase]
IFDEF DEBUG
	or	eax,eax
	jnz	short MBOK
	debug_out "Error: _GetGlblRng0V86IntBase called before device_init"
MBOK:
ENDIF
	ret

EndProc _GetGlblRng0V86IntBase

;**
;
; MMGR_Crit_Init_Ring0Map - Initialize the RING 0 V86 global interrupt map area
;
;	NOTE THAT THIS ROUTINE IS CALLED RIGHT BEFORE THE START OF DEVICE_INIT.
;	Therefore the variable it sets (Ring0V86MapBase) can be used as a flag
;	to indicate we have completed SYS_Critical_Init. NOTE THAT THIS
;	VARIABLE IS IN IDATA HOWEVER!!!!!!!
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	Flags
;

BeginProc MMGR_Crit_Init_Ring0Map, PUBLIC

	pushad
	mov	ebx, [SYS_VM_Handle]
	mov	esi, [ebx.CB_PgTable_ptr]
	mov	edi, esi
	add	edi, RING0SYSMAPBASE * 4
	mov	ecx, WRAP_MAX_V86_PAGE		; Pages 0-100h copy of SYS VM
	cld
	rep	movsd
	mov	esi, offset32 PhysHMAArray
	mov	ecx, NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE ; Pages 100h through 10Fh
	rep	movsd
	mov	eax, [ebx.CB_RHigh_Linear]
	add	eax, RING0SYSMAPBASE*4*1024
	mov	[Ring0V86MapBase], eax
	popad
	ret

EndProc MMGR_Crit_Init_Ring0Map



VMM_ICODE_ENDS

END
