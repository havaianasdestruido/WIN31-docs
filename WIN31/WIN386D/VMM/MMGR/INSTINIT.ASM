	TITLE	Win386 Instance Data Manager Initialization Routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   INSTINIT.ASM - Instance Data manager init
;
;   Version:  0.00
;
;   Date:     7/7/88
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
	include instance.inc
	include pagemmgr.inc

VMM_DATA_SEG

Extrn	First_VM_Page:dword	; page # for VM's first "free" linear page
Extrn	PageFTE_Base:dword	; Linear address of PageFTE array
Extrn	EndFTEs:dword		; Linear address of end of PageFTE array
Extrn	PhysToFTEMapPtr:dword	; Phys to FTE map
Extrn	SzPhysToFTE:dword	; Size of PhysToFTEMapPtr array
Extrn	Inst_Page_Owner:dword	; Array of instance page owners
Extrn	VM_Low_PG_list:dword	; Pointer to LOW VM page list
Extrn	Free_List:dword 	; Pointer to Free list
Extrn	MMGR_MinPgPage:dword	; Min pageable v86 page
Extrn	PhysHMAArray:dword
Extrn	BrkPointInstPage:dword	; Page # of sys BP instance page

IFDEF DEBUG
Extrn DebugNulFault:byte
ENDIF

	public	Instance_Map_Table_Size,Inst_VM_Buf_Size,Instance_MapLaddr
	public	Instance_Map_Table_Ptr
	public	Instance_MapHand,Instance_SnapLaddr,Instance_SnapHand

ALIGN 4
Inst_VM_Buf_Size	dd	0	; Size of VM instance data buffer in pages

Instance_MapLaddr	dd	0	; Linear address of instance description
					;  buffer
Instance_MapHand	dd	0	; hMem of instance description buffer

Instance_SnapLaddr	dd	0	; Linear address of instance snap shot
					;  buffer
Instance_SnapHand	dd	0	; hMem of instance snap shot buffer


;
; These arrays are used to manage instance data page faults. It is indexed by page
;   numbers from 0-(MAX_INST_PAGES-1).
;
;   For pages which are not instance pages both array entries will be 0.
;
;   Instance_Map_Table_Ptr contains pointer to the first Instance_Map_Struc
;	for the page.
;
Instance_Map_Table_Ptr		 dd MAX_INST_PAGES dup (0)
;
;   Instance_Map_Table_Size specifies the number of Instance_Map_Strucs
;	for the page
;
Instance_Map_Table_Size 	 db MAX_INST_PAGES dup (0)

VMM_DATA_ENDS

VMM_IDATA_SEG

Extrn	TempAreaLockCnt:dword		; Temp area allocated count
Extrn	Last_VM_PageLd:dword		; page # passed from loader

IFDEF DEBUG

public	InstDataListHd

ENDIF

Inst_VM_Buf_End 	dd	0	; Size of VM instance data buffer in bytes

InstDataListHd	dd	0FFFFFFFFh	; Head of INIT instance list

Instance_MapCurrOff	dd	0	; Current end of Instance description buffer
Instance_MapLimit	dd	0	; Limit of Instance description buffer

VMM_IDATA_ENDS

VMM_CODE_SEG

	Extrn	PutOnFreeSort:near
	Extrn	Instance_VMDestroy:near

;
; Yes this is data in the code segemnt, see VMMUTIL.ASM
;
	Extrn	V86_Initial_CB_Lin_Addr:dword

;**
;
; _Instance_Create_VM - Create a new VMs instance data buffer
;
; ENTRY:
;	EBX -> New VM CB
;
;	NOTE THAT WE CANNOT DO AN Assert_VM_Handle on this VM handle
;	    yet
;
; EXIT:
;	Carry Clear
;	    OK
;	Carry Set
;	    Error (insufficient memory)
; USES:
;	All but EBX,ESI,EDI,EBP
;
BeginProc _Instance_Create_VM,PUBLIC

	push	esi
	push	edi
    ;
    ; Allocate the instance buffer.  Note that the buffer will be locked when
    ; the VM is initially resumed.
    ;
	xor	eax,eax

	VMMCall _PageAllocate,<[Inst_VM_Buf_Size],PG_VM,ebx,eax,eax,eax,eax,PageFrmInst>
	or	eax,eax
	jz	short ICVFail
	mov	[ebx.CB_Inst_Buf_ptr],edx
	mov	[ebx.CB_Inst_Hand],eax
    ;
    ; Initialize the instance buffer from the instance snap shot
    ;
	mov	edi,edx
	mov	ecx,[Inst_VM_Buf_Size]
;;;;	    shl     ecx,12		    ; * 4096 bytes per page
;;;;	    shr     ecx,2		    ; / 4 for size in DWORDS
    ; Combine above instructions
	shl	ecx,10
	mov	esi,[Instance_SnapLaddr]
	cld
	rep	movsd
	clc
ICVDone:
	pop	edi
	pop	esi
	ret

ICVFail:
	stc
	jmp	short ICVDone

EndProc _Instance_Create_VM

;**
;
; _Instance_Destroy_VM - Destroy VMs instance data buffer
;
; ENTRY:
;	EBX -> VM CB
; EXIT:
;	None
; USES:
;	All but EBX,ESI,EDI,EBP
;
BeginProc _Instance_Destroy_VM,PUBLIC

	push	esi
	push	edi
    ;
    ; Remove VM from instance owner list
    ;
	call	Instance_VMDestroy
    ;
    ; Free the instance buffer
    ;
	xor	eax,eax
	xchg	eax,[ebx.CB_Inst_Hand]
	mov	[ebx.CB_Inst_Buf_ptr],0FFFFFFFFh    ; Addr that will page fault

	VMMCall _PageFree,<eax,PageFrmInst>

	pop	edi
	pop	esi
	ret

EndProc _Instance_Destroy_VM

VMM_CODE_ENDS


VMM_ICODE_SEG
	Extrn	AGVDAHFree:near
	Extrn	SetPhys_Count:near

IFDEF DEBUG

public	AllocateInstanceMapStruc

ENDIF

;
; _AddInstanceItem
;
;  Add Instance item to instance list
;
;
BeginProc _AddInstanceItem,SERVICE

	enter	0,0

AIIInstPTR equ	dword ptr [ebp+8]	; Pointer to instance structure
AIIflags   equ	dword ptr [ebp+12]	; Flags

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	cmp	AIIflags,0
	jz	short AII10
	debug_out "Non-Zero flags _AddInstanceItem"
AII10:
ENDIF

	mov	edx,AIIInstPTR
;
; Check the type field
;
	mov	eax,[edx.InstType]
	cmp	eax,INDOS_Field
	jz	short AIITypeOK
	cmp	eax,ALWAYS_Field
	jz	short AIITypeOK
	debug_out "_AddInstanceItem bad InstType #eax in #edx"
	mov	[edx.InstType],ALWAYS_Field	; Set unknown type to always
AIITypeOK:
IFDEF DEBUG
	xor	eax,eax
	cmp	[edx.InstLinkF],eax
	jnz	short AII12
	cmp	[edx.InstLinkB],eax
	jz	short AII13
AII12:
	debug_out "_AddInstanceItem Links not 0 #edx"
AII13:
ENDIF
    ;
    ; Instance items cannot live above or = page MAX_INST_PAGES
    ;
	mov	eax,[edx.InstLinAddr]
	cmp	eax,MAX_INST_PAGES SHL 12
	jae	DEBFAR AIIFail1
	add	eax,[edx.InstSize]
	cmp	eax,MAX_INST_PAGES SHL 12
	ja	short AIIFail1

	mov	ebx,0FFFFFFFFh
    ;
    ; Sort this item onto instance list
    ;
	mov	esi,[InstDataListHd]
	cmp	esi,ebx
	jz	short AIINewHd		; Fist entry
	mov	eax,[edx.InstLinAddr]
	cmp	eax,[esi.InstLinAddr]
	jbe	short AIINewHd
AIIPutLp:
	mov	ecx,[esi.InstLinkF]
	cmp	ecx,ebx
	jz	short AIINewTail
	mov	esi,ecx
	cmp	eax,[esi.InstLinAddr]
	ja	short AIIPutLp
	mov	[edx.InstLinkF],esi
	mov	ecx,edx
	xchg	ecx,[esi.InstLinkB]
IFDEF DEBUG
	cmp	ecx,0FFFFFFFFh
	jnz	short AII20
	debug_out "Missed head detection _AddInstanceItem"
AII20:
ENDIF
	mov	[ecx.InstLinkF],edx
	mov	[edx.InstLinkB],ecx
	jmp	short AIIOK

AIINewTail:
	mov	[edx.InstLinkB],esi
	mov	[edx.InstLinkF],ebx
	mov	[esi.InstLinkF],edx
	jmp	short AIIOK

AIINewHd:
	mov	[InstDataListHd],edx
	mov	[edx.InstLinkB],ebx
	mov	[edx.InstLinkF],esi
	inc	esi
	jz	short AIIOK
	dec	esi
	mov	[esi.InstLinkB],edx
AIIOK:
	xor	eax,eax
	dec	eax
AIIDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

AIIFail1:
	debug_out "_AddInstanceItem Instance above MAX_INST_PAGES not supported #edx"
AIIFail:
	xor	eax,eax
	jmp	short AIIDone

EndProc _AddInstanceItem

;
; _InstanceInitComplete - Complete initialization of CB and instance info
;
;     Finish Instance data init. Data list is complete.
;     Build and Set instance info in VM1 CB including Instance data buffer
;     CONTROL BLOCK NOW AT FINAL SIZE
;     Set owner of all instance pages to SYS_VM_Handle
;     Build and Set Instance snap shot buffer
;     Initialize VM1 state to final instance form
;     GLOBAL VM AREA NOW SET UP In FINAL form and First_VM_Page is now set
;     FREE the instance structures allocated by _Allocate_Global_VM_Data_Area
;
BeginProc _InstanceInitComplete,PUBLIC

	enter	4,0

IICFlags equ  dword ptr [ebp-4]

IICContRec	equ	00000000000000000000000000000001b
IICContRecBit	equ	0
IICNewTab	equ	00000000000000000000000000000010b
IICNewTabBit	equ	1

	push	esi
	push	edi
	push	ebx

	mov	IICFlags,IICNewTab		; Init frame var
;
; Make sure any Temp_VM_Data_Areas have been freed
;
	cmp	[TempAreaLockCnt],0
	jnz	IICFatal4
;
; First make a pass over the instance list coalescing adjacent blocks
;
	mov	esi,[InstDataListHd]
	inc	esi
IFDEF DEBUG
	jnz	short IIC10
	debug_out "_InstanceInitComplete no instance list"
IIC10:
ENDIF
	jz	IICFail
	dec	esi
IICCoalLp:
	mov	edi,[esi.InstLinkF]
	inc	edi
	jz	DEBFAR IICCoalDn
	dec	edi
	mov	eax,[esi.InstType]
	cmp	eax,[edi.InstType]	; Must be same type to coalesce
	jnz	short IICNext
	mov	eax,[esi.InstLinAddr]	; eax is start of esi
	mov	ebx,eax
	add	ebx,[esi.InstSize]	; ebx is end of esi
	mov	ecx,[edi.InstLinAddr]	; ecx is start of edi
	mov	edx,ecx
	add	edx,[edi.InstSize]	; edx is end of edi
IFDEF DEBUG
	cmp	ebx,eax
	ja	short IIC20
	debug_out "_InstanceInitComplete entry is 0 size #esi"
IIC20:
	cmp	edx,ecx
	ja	short IIC30
	debug_out "_InstanceInitComplete entry is 0 size #edi"
IIC30:
	cmp	eax,ecx
	jbe	short IIC40
	debug_out "_InstanceInitComplete entries not sorted #esi > #edi"
IIC40:
ENDIF
	cmp	ebx,ecx 		; Exactly adjacent, or overlap?
	je	short IICAdjacent	; Exactly adjacent
	ja	short IICOverLap	; Overlap
IICNext:
	mov	esi,edi
	jmp	IICCoalLp

IICOverLap:
IFDEF DEBUG
	push	eax
	push	ecx
	mov	eax,[esi.InstLinAddr]
	mov	ecx,[esi.InstSize]
	trace_out "Instance overlap #esi @#EAX len #ECX"
	mov	eax,[edi.InstLinAddr]
	mov	ecx,[edi.InstSize]
	trace_out "                 #edi @#EAX len #ECX"
	pop	ecx
	pop	eax
ENDIF
	cmp	eax,ecx
	je	short IICMaxSize	; Start at same address, take Max size
	cmp	ebx,edx
	jae	short IICNextUnlink	; esi completely surrounds edi just
					;   eliminate edi
    ;
    ; new end of combined block at edx
    ;
	sub	edx,eax 		; edx is new size
	mov	[esi.InstSize],edx	; set new larger size
	jmp	short IICNextUnlink	; eliminate edi

IICMaxSize:
	mov	eax,[edi.InstSize]
	cmp	eax,[esi.InstSize]
	jbe	short IICNextUnlink	; esi completely surrounds edi just
					;   eliminate edi
	mov	[esi.InstSize],eax	; edi is bigger, replace esi size
	jmp	short IICNextUnlink	; eliminate edi

IICAdjacent:
	mov	eax,[edi.InstSize]
	add	[esi.InstSize],eax
IICNextUnlink:
	mov	eax,[edi.InstLinkF]
	cmp	eax,0FFFFFFFFh
	jz	short IICNNxt
	mov	[eax.InstLinkB],esi
IICNNxt:
	mov	[esi.InstLinkF],eax
	jmp	IICCoalLp

IICCoalDn:
    ;
    ; Allocate The first page of the Instance description buffer.
    ;
	xor	eax,eax
	VMMCall _PageAllocate,<1,PG_SYS,eax,eax,eax,eax,eax,<(PageFixed + PageZeroInit)>>
	or	eax,eax
	jz	IICFatal
	mov	[Instance_MapLimit],4096
	add	[Instance_MapLimit],edx
	mov	[Instance_MapCurrOff],edx
	mov	[Instance_MapLaddr],edx
	mov	[Instance_MapHand],eax
    ;
    ; Scan the instance list setting up instance data
    ;
	mov	esi,[InstDataListHd]
	mov	edi,[esi.InstLinAddr]
	shr	edi,12			; Prev page = Current page
	inc	esi			; Counter next instruction
IICBuildLp:
	dec	esi
IICBuildLp2:
	mov	ecx,[esi.InstLinAddr]
	mov	ebx,ecx
	add	ebx,[esi.InstSize]
	dec	ebx
	shr	ebx,12			; Page of last byte of item
	shr	ecx,12			; Page of first byte of item
	cmp	ecx,edi 		; New instance in same page as previos?
	jz	short IICContPg 	; Yes
    ;
    ; Starting new page in Instance_Map_Table arrays
    ;
IFDEF DEBUG
	cmp	ecx,MAX_INST_PAGES
	jb	short IICD15
	debug_out "IIC new Page #ecx out of range"
IICD15:
	cmp	Instance_Map_Table_Size[ecx],0
	jz	short IICD20
	debug_out "IIC Starting new Page #ecx, table struct not empty"
IICD20:
ENDIF
	setflag IICFlags,IICNewTab
	mov	edi,ecx 		; Prev page = Current page
IICContPg:
	cmp	ecx,ebx 		; Crosses page bound?
	mov	ecx,[esi.InstLinAddr]	; Assume it doesn't
	mov	ebx,[esi.InstSize]
	je	short IICInPg		; NO
	mov	ebx,ecx
	shr	ebx,12
	inc	ebx
	shl	ebx,12
	mov	[esi.InstLinAddr],ebx	; Rest of item starts here
	sub	ebx,ecx 		; Size to page bound
	sub	[esi.InstSize],ebx
IFDEF DEBUG
	ja	short IICD30
	debug_out "IIC adjusted inst rec to 0 or neg size #esi"
IICD30:
ENDIF
	setflag IICFlags,IICContRec
IICInPg:
	call	AllocateInstanceMapStruc
	mov	[edx.IMap_Flags],0
	mov	[edx.IMap_VM_Address],ecx
	shr	ecx,12
	cmp	ecx,WRAP_MAX_V86_PAGE	; Is this a wrap area (HMA) instance page?
	jb	DEBFAR NotWrpInst	; No
	pushad
IFDEF DEBUG
	cmp	ecx,NOWRAP_MAX_V86_PAGE
	jb	short IICD34
	debug_out "IIC HMA instance page #ecx is too high"
IICD34:
ENDIF
	sub	ecx,WRAP_MAX_V86_PAGE	; Index of page into HMA (100H = 0)
	mov	eax,PhysHMAArray[ecx*4] ; Fetch phys page address
	and	eax,0FFFFF000h		; Mask to address part
	mov	edx,[edx.IMap_VM_Address]
	and	edx,000000FFFh		; Mask to page offset
	or	eax,edx 		; Phys address of instance HMA item

	VMMCall _MapPhysToLinear,<eax,ebx,0>

	inc	eax
	jnz	short GotWrapAddr

	debug_out "Could not get Physlinear map for WRAP region instance page _InstanceInitComplete"

	FATAL_ERROR <offset32 Insuff_Mem_Error_Msg>

GotWrapAddr:
	dec	eax
	mov	edx,[esp.Pushad_EDX]
	mov	[edx.IMap_VM_Address],eax
	setflag [edx.IMap_Flags],IMap_F_Wrap_Pg
	popad
NotWrpInst:
IFDEF DEBUG
	cmp	Instance_Map_Table_Size[ecx],0FFh
	jne	short IICD35
	debug_out "IIC overflowing size count page #ecx"
IICD35:
ENDIF
	inc	Instance_Map_Table_Size[ecx]
	btr	IICFlags,IICNewTabBit	; Set pointer?
	jnc	short IICNoPtr		; No
	mov	Instance_Map_Table_Ptr[ecx*4],eax
IICNoPtr:
	cmp	ebx,4			; Less than a dword?
	jb	short ICCAllByte	; Yes, do all with byte move
	testmem [edx.IMap_VM_Address],0011b	; Dword aligned in VM?
	jz	short ICCAllDWord	; Yes no lead stuff
	mov	eax,[edx.IMap_VM_Address]
	and	eax,0000011b
	sub	eax,4
	neg	eax			; Need to go this far to get to DWORD
					;  Align in VM
	mov	ecx,ebx
	sub	ecx,eax
	cmp	ecx,4			; Only worth doing if get at least
					;   one DWORD out of it.
	jb	short ICCAllByte	; Forget it, do all with byte move
	mov	[edx.IMap_Lead_Byte_Count],al ; To get to Dword align
	sub	ebx,eax 		; What's left
	mov	[edx.IMap_Field_Length],bx
	mov	ecx,[Inst_VM_Buf_End]
	mov	ebx,ecx
	and	ebx,0000011b
	sub	ebx,4
	neg	ebx			; Need to go this far to get to DWORD
					;  in Inst buf
	cmp	ebx,eax
	je	short IICSmAlign	; What luck
	ja	short IICSmAdjust	; Just need move inst buf offset
					;   up a little
	add	ecx,ebx 		; ecx now dword aligned
	add	ecx,4			; up to next dword
	sub	ecx,eax 		; and down to same align as VM address
	jmp	short IICSmAlign

IICSmAdjust:
	sub	ebx,eax 		; Move inst buf offset by this much
	add	ecx,ebx
IICSmAlign:
	mov	[edx.IMap_Inst_Buf_Offset],ecx
	movzx	eax,[edx.IMap_Field_Length]
	add	ecx,eax
	movzx	eax,[edx.IMap_Lead_Byte_Count]
	add	ecx,eax
	xor	ebx,ebx
	jmp	short ICCDnStEFl

ICCAllDWord:
	mov	ecx,[Inst_VM_Buf_End]
	add	ecx,3			; Go to dword align in inst buf
	and	ecx,11111111111111111111111111111100b
	mov	[edx.IMap_Inst_Buf_Offset],ecx
	mov	[edx.IMap_Field_Length],bx
	add	ecx,ebx
	xor	ebx,ebx
	mov	[edx.IMap_Lead_Byte_Count],bl
ICCDnStEFl:
	mov	[Inst_VM_Buf_End],ecx
	jmp	short ICCDnStFl

ICCAllByte:
	mov	[edx.IMap_Lead_Byte_Count],bl
	mov	ecx,[Inst_VM_Buf_End]
	mov	[edx.IMap_Inst_Buf_Offset],ecx
	add	[Inst_VM_Buf_End],ebx
	xor	ebx,ebx
	mov	[edx.IMap_Field_Length],bx
ICCDnStFl:
	btr	IICFlags,IICContRecBit
	jc	IICBuildLp2
	mov	esi,[esi.InstLinkF]
	inc	esi
	jnz	IICBuildLp
IICListDone:
    ;
    ; Set Inst_VM_Buf_Size from Inst_VM_Buf_End
    ;
	mov	eax,[Inst_VM_Buf_End]
	add	eax,0FFFh
	shr	eax,12
IFDEF DEBUG
	or	eax,eax
	jnz	short IICD10
	debug_out "Computed Inst_VM_Buf_Size of 0 _InstanceInitComplete"
IICD10:
ENDIF
	mov	[Inst_VM_Buf_Size],eax
    ;
    ; The instance map description buffer is now in its final linear address
    ;	location (in Instance_MapLaddr), we now need to set all of the
    ;	entries in the Instance_Map_Table_Ptr array by re-locating them.
    ;
	mov	edi,[Instance_MapLaddr]
	mov	esi,offset32 Instance_Map_Table_Ptr
	mov	edx,offset32 Instance_Map_Table_Size
	mov	ecx,MAX_INST_PAGES
	xor	eax,eax
IICRelocLp:
	cmp	byte ptr [edx],al		; Entry here?
	jz	short IICRelocSkp		; No, skip it
	add	dword ptr [esi],edi		; ReLocate
IICRelocSkp:
	add	esi,4
	inc	edx
	loop	IICRelocLp
    ;
    ; Set the instance owner of all instance pages to SYS_VM_Handle
    ;	Non-instance pages have owner 0.
    ;
	mov	eax, [Sys_VM_Handle]	; EAX = Cur owner of Inst pages
	xor	ebx, ebx		; Non-Inst pages get 0 value
	mov	ecx, MAX_INST_PAGES	; # of pages to initialize
	mov	edi, offset32 Inst_Page_Owner ; EDI -> Base of table
	cld
IICStOwnLP:
	dec	ecx			; Page numbers are 0-10Fh
	cmp	Instance_Map_Table_Size[ecx],0 ; Instance page?
	jnz	short IICStOwnSet	; Yes, store SYS_VM_Handle
	xchg	eax,ebx 		; No, store 0
IICStOwnSet:
	mov	[edi][ecx*4], eax	; Set owner in table
	jnz	short IICOwnOK
	xchg	eax,ebx 		; Return values to correct regs
IICOwnOK:
	inc	ecx			; Page # back to count
	loop	IICStOwnLP
    ;
    ; Check to see if the system ARPL instruction is in an instance page.
    ;	If it is, set BrkPointInstPage var to its page number to set up
    ;	fast instance swapping on this page.
    ;
	mov	ecx,[V86_Initial_CB_Lin_Addr]
	shr	ecx,12
	cmp	Inst_Page_Owner[ecx*4], 0	; Instance page?
	je	SHORT IICBpNotInst		; No, no fast switch needed
	mov	[BrkPointInstPage],ecx		; Yes, set fast switch page
IICBpNotInst:
    ;
    ; Allocate the Instance Snap Shot buffer.
    ;
	xor	esi,esi
    ;
    ; NOTE THAT THIS BUFFER SHOULD BE FIXED. If we crash, we restore the state
    ;	of instance data to the state saved in the snap shot buffer. We do not
    ;	want to get page faults while we're doing this in Instance_WIN386_Exit.
    ;
	VMMCall _PageAllocate,<[Inst_VM_Buf_Size],PG_SYS,esi,esi,esi,esi,esi,PageFixed>

	or	eax,eax
	jz	IICFatal2
	mov	[Instance_SnapLaddr],edx
	mov	[Instance_SnapHand],eax
    ;
    ; Init the snap shot from current low memory of SYS_VM_Handle
    ;
	mov	ecx,MAX_INST_PAGES	; Do this many pages
COPLp:
	cld
	push	ecx

	dec	ecx			; Count is 1-MAX_INST_PAGES,
					;  pages are 0-(MAX_INST_PAGES - 1)
	mov	edx, Instance_Map_Table_Ptr[ecx*4]
	movzx	ecx, Instance_Map_Table_Size[ecx]
	jecxz	COCont
COLp:
	push	ecx

	mov	edi, [Instance_SnapLaddr]
	add	edi, [edx.IMap_Inst_Buf_Offset]
    ;
    ; For HMA instance pages IMap_VM_Address is in the Phys Linear region so
    ;	it doesn't matter if the HMA is currently ON or OFF in the SYS VM
    ;
	mov	esi, [edx.IMap_VM_Address]
	movzx	ecx, [edx.IMap_Lead_Byte_Count]
	rep	movsb
    ; NOTE here that we know ECX == 0
	or	cx, [edx.IMap_Field_Length]
	jz	short CONext
	shr	ecx,2
	rep	movsd
    ; NOTE here that we know ECX == 0
	or	cx, [edx.IMap_Field_Length]
	and	ecx,011b		; Mask to byte part
	rep	movsb
CONext:
	pop	ecx
	add	edx, size Instance_Map_struc
	loop	COLp

COCont:
	pop	ecx
	loop	COPLp
    ;
    ; Allocate SYS_VM_Handle's instance buffer
    ;
	mov	ebx,[SYS_VM_Handle]
	xor	eax,eax

	VMMCall _PageAllocate,<[Inst_VM_Buf_Size],PG_VM,ebx,eax,eax,eax,eax,PageLocked>

	or	eax,eax
	jz	IICFatal3
	mov	[ebx.CB_Inst_Buf_ptr],edx
	mov	[ebx.CB_Inst_Hand],eax
    ;
    ; Copy instance snap shot into SYS_VM_Handle's instance buffer
    ;
	mov	esi,[Instance_SnapLaddr]
	mov	edi,edx
	mov	ecx,[Inst_VM_Buf_End]
	add	ecx,3
	shr	ecx,2
	cld
	rep	movsd
    ;
    ; Check that First_VM_Page is >= MMGR_MinPgPage
    ;
	mov	ecx,[MMGR_MinPgPage]
	cmp	[First_VM_Page],ecx		; Too low?
	jae	short IICFVMPOk
	trace_out "FirstV86Page below MMGR_MinPgPage, moving up to MMGR_MinPgPage _InstanceInitComplete"
	mov	[First_VM_Page],ecx
IICFVMPOk:
    ;
    ;	Re-initialize the VM_Low_PG_list.
    ;	    NOTE that pages NOT mapped Lin==Phys must be SKIPPED here.
    ;	    These pages are the property of some VxD (like the V86MMGR
    ;	    Mapper guy)
    ;	For 0 to First_VM_Page region adjust page type in page table
    ;	    PgT_SYS for non-instance pages
    ;	    PgT_INSTANCE for instance pages
    ;	The pages from First_VM_Page up to LAST_VM_PAGE can now be
    ;	placed on the free list IN SORTED ORDER!!!!! And the page table
    ;	zeroed at these locations.
    ;
    ;	NOTE HERE THAT WE DO NOT USE THE LAST_VM_PAGE VALUE CURRENTLY SET!!!!
    ;	Here we use the Last_VM_Page value that was passed up from the loader.
    ;	The reason for this is that the V86MMGR may have already changed
    ;	Last_VM_Page to support a backfill machine.
    ;
	xor	edi,edi 		; Start at page 0
	mov	ecx,NOWRAP_MAX_V86_PAGE ; do this many pages
	mov	esi,[ebx.CB_PgTable_ptr]; ESI = linear addr of first PTE
	mov	[VM_Low_PG_list],0FFFFFFFFh

IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF

FVMPLP:
    ;
    ; Do not look at pages >=Last_VM_PageLd (adaptor/ROM/Wrap area)
    ;
	cmp	edi,[Last_VM_PageLd]	; > Last_VM_PageLd?
	ja	short ChkInstPg 	; Yes, check for instance page
DoFTE1:
	mov	eax,[esi]
	testreg eax,P_PRES		; Page present?
	jz	SkpFTE1ChkInst		; No, check for instance page overlap
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_PRIVATE 	; Special type?
	je	SkpFTE1ChkInst		; Yes, check for instance page overlap

	cmp	edi,[First_VM_page]	; Free page?
	jae	DEBFAR FVMFreePg	; Yes

ChkInstPg:
	mov	edx,PgT_SYS
	cmp	edi,MAX_INST_PAGES	; Instance page?
	jae	short IICSP		; No, store PG_SYS type
	cmp	Instance_Map_Table_Size[edi],0 ; Instance page?
	jz	short IICSP		; No, store PG_SYS type
	mov	edx,PgT_INSTANCE	; Is instance page
IICSP:
	cmp	edi,WRAP_MAX_V86_PAGE	; Wrap page?
	jb	short NotWrpPg		; No
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_NoWrap ; Page is mapped?
	jz	DEBFAR SkpFTE1		; no, skip page table twiddle
NotWrpPg:
	cmp	edx,PgT_INSTANCE	; instance page?
	je	short InstPgChk 	; Yes
SYSPgChk:
	cmp	edi,[Last_VM_PageLd]	; > Last_VM_PageLd?
	ja	DEBFAR SkpFTE1		; Yes, don't fiddle with non-instance pages
	jmp	short SetPgType

InstPgChk:
IFDEF DEBUG
	testmem [esi],P_PRES
	jnz	short IICD60
	debug_out "Instance page #EDI is not present in SYS VM _InstanceInitComplete"
IICD60:
ENDIF
SetPgType:
	clrflag [esi],PG_TYPE
	or	dword ptr [esi],edx
	cmp	edi,[Last_VM_PageLd]	; > Last_VM_PageLd?
	ja	DEBFAR SkpFTE1		; Yes, skip low page list stuff
	shr	eax,12			; Page mapped here
	cmp	eax,edi 		; Page is still mapped Lin == Phys?
	jne	DEBFAR SkpFTE1		; No, skip low page list stuff
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	mov	edx,[VM_Low_PG_list]
	mov	[VM_Low_PG_list],eax
	mov	[eax],edx
	jmp	DEBFAR SkpFTE1

FVMFreePg:
	mov	edx,[NulPageHandle]	; Get NUL page address
	mov	edx,[edx.HandFTEPtr]
	mov	edx,[edx.FTEPhysEntry]
	push	edx
	push	eax
	and	edx,0FFFFF000h
	and	eax,0FFFFF000h
	cmp	edx,eax
	pop	eax
	pop	edx
	je	DEBFAR SkpFTE1
IFDEF DEBUG
	push	edx
	push	eax
	shr	eax,12
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	mov	edx,[Free_List]
FVMChkLp:
	cmp	eax,edx
	jz	short FVMD05
	inc	edx
	jz	short FVMD10
	dec	edx
	mov	edx,[edx]
	jmp	short FVMChkLp

FVMD05:
	pop	eax
	push	eax
	debug_out "Already Free Page #eax _InstanceInitComplete"
FVMD10:
	pop	eax
	pop	edx
ENDIF
	push	ecx
	push	edi
	push	edx
	mov	edi,eax 		; edi is address
	xor	edx,edx 		; Page adds to unlocked pool
	call	PutOnFreeSort
	pop	edx
	pop	edi
	pop	ecx
IFDEF DEBUG
	cmp	[DebugNulFault],0	; Enabled?
	je	short MCV100		; No, leave present
	and	edx,NOT P_PRES		; Make it not present
MCV100:
ENDIF
	mov	dword ptr [esi],edx	; Switch to NUL page
IFDEF DEBUG
	jmp	short SkpFTE1
ENDIF
SkpFTE1ChkInst:
IFDEF DEBUG
	cmp	edi,MAX_INST_PAGES	; Instance page?
	jae	short SkpFTE1		; No
	cmp	Instance_Map_Table_Size[edi],0 ; Instance page?
	je	short SkpFTE1		; No
	debug_out "ERROR: Instance page #EDI is being skipped, will not instance it"
ENDIF
SkpFTE1:
	add	esi,4			; Next PTE
	inc	edi			; Next page
	dec	ecx
	jnz	FVMPLP			; Too far for loop
    ;
    ; Re-initialize the RING 0 V86 INT map. We do this so that only the
    ;	GLOBAL pages are mapped in this region (the local pages will
    ;	now become not-present, or NUL page maps).
    ;
	mov	esi, [ebx.CB_PgTable_ptr]
	mov	edi, esi
	add	edi, RING0SYSMAPBASE * 4
	mov	ecx, WRAP_MAX_V86_PAGE		; Pages 0-100h copy of SYS VM
	cld
	rep	movsd
	mov	esi, offset32 PhysHMAArray
	mov	ecx, NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE ; Pages 100h through 10Fh
	rep	movsd
	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  disappear

IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF

	call	SetPhys_Count		; Final phys count now known

    ;
    ; Free the heap handles associated with the _Allocate_Global_VM_Data_Area
    ;	instance structures.
    ;
	call	AGVDAHFree
    ;
    ; Build the unused region Sentinels in the PhysToFTEMap array.
    ;
    ;	NOTE that since scans of the PhysToFTEMap array go backwards, the
    ;	  Sentinels go at the HIGH end of a region, not the low end.
    ;	  The Sentinel value is the count of pages in the region
    ;	  INCLUDING the Sentinel.
    ;
	mov	edi,[SzPhysToFTE]
	dec	edi
	shl	edi,2
	add	edi,[PhysToFTEMapPtr]	; Point to last element in array
	mov	ecx,[SzPhysToFTE]
	xor	esi,esi
SentLp:
	cmp	dword ptr [edi],MAX_PSBL_PHYS_PG_CNT
	jae	short TermSent
IFDEF DEBUG
	cmp	dword ptr [edi],0
	je	short SNTD10
	debug_out "Already have PhysToFTEMap Sentinel at [#EDI]"
SNTD10:
ENDIF
	or	esi,esi
	jnz	short IncCnt
	mov	esi,edi
	xor	edx,edx
IncCnt:
	inc	edx
	jmp	short NextFTE

TermSent:
	or	esi,esi
	jz	short NextFTE
IFDEF DEBUG
	cmp	edx,MAX_PSBL_PHYS_PG_CNT
	jb	short SNTD20
	debug_out "PhysToFTEMap snt cnt overflw at [#EDI], sent at [#ESI] cnt #EDX"
SNTD20:
ENDIF
	mov	dword ptr [esi],edx
	xor	esi,esi
NextFTE:
	sub	edi,4
	loop	SentLp
IICOK:
	xor	eax,eax
	dec	eax
IICDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

IICFail:
	xor	eax,eax
	jmp	short IICDone

IICFatal4:
	debug_out "_InstanceInitComplete Temp_VM_Data_Area outstanding"

	FATAL_ERROR

IICFatal3:
	debug_out "Allocation failure VM1 Inst _InstanceInitComplete"
IFDEF DEBUG
	jmp	short IICFXX
ENDIF
IICFatal2:
	debug_out "Allocation failure Inst snap _InstanceInitComplete"
IFDEF DEBUG
	jmp	short IICFXX
ENDIF
IICFatal:
	debug_out "Allocation failure Inst Descrip _InstanceInitComplete"
IICFXX:
	FATAL_ERROR <offset32 Insuff_Mem_Error_Msg>

EndProc _InstanceInitComplete

;
; AllocateInstanceMapStruc - Allocate an Instance_Map_Struc in the Instance
;		description buffer
;
; ENTRY:
;	None
;
; EXIT:
;	edx is (current) linear address of Instance_Map_Struc allocated
;	eax is offset into Instace description buffer of Instance_Map_Struc
;		allocated
;
; USES:
;	eax,edx,flags
;
BeginProc AllocateInstanceMapStruc
	push	esi
	push	edi
	push	ebx
	push	ecx

AIMSTestAllo:
	mov	edx,[Instance_MapCurrOff]
	add	edx,SIZE Instance_Map_Struc
	cmp	edx,[Instance_MapLimit]
	jbe	short AIMSDoAllo
    ;
    ; Convert lAddrs to offsets
    ;
	mov	eax,[Instance_MapLaddr]
	sub	[Instance_MapCurrOff],eax
	sub	[Instance_MapLimit],eax

	VMMCall _PageGetSizeAddr,<[Instance_MapHand],0> ; Get size
	or	eax,eax
	jz	short AIMSFail
	inc	eax			; grow by one page
	VMMCall _PageReAllocate,<[Instance_MapHand],eax,PageZeroInit> ; Grow
	or	eax,eax
	jz	short AIMSFail
    ;
    ; Convert offsets back into lAddrs
    ;
	add	[Instance_MapLimit],4096
	add	[Instance_MapLimit],edx
	add	[Instance_MapCurrOff],edx
	mov	[Instance_MapLaddr],edx
	mov	[Instance_MapHand],eax
	jmp	short AIMSTestAllo

AIMSDoAllo:
	mov	edx,[Instance_MapCurrOff]
	add	[Instance_MapCurrOff],SIZE Instance_Map_Struc	; Do alloc
	mov	eax,edx
	sub	eax,[Instance_MapLaddr] ; Offset into Instance description buf
AIMSDone:
	pop	ecx
	pop	ebx
	pop	edi
	pop	esi
	ret

AIMSFail:
	debug_out "Fail grow Instance desc buff AllocateInstanceMapStruc"

	FATAL_ERROR <offset32 Insuff_Mem_Error_Msg>


EndProc AllocateInstanceMapStruc


VMM_ICODE_ENDS

END
