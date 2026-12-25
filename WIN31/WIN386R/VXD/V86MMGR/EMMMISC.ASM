PAGE 58,132
;******************************************************************************
TITLE EMMMISC.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	EMMMISC.ASM -
;
;   Version:	3.00
;
;   Date:	26 Dec 1988
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   26 Dec 1988 00  Original
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE opttest.Inc
	INCLUDE Debug.Inc
	INCLUDE v86loc.inc
	INCLUDE emmdef.inc

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

Extrn	EMM_Check_Paging:near

VxD_CODE_ENDS


VxD_DATA_SEG

Extrn	V86_CB_Offset:dword
Extrn	EMM_4kTotal:dword
Extrn	EMM_320FrameForce:dword
Extrn	NullEMMHandle:byte
Extrn	Sys_NUL_Page_Handle:dword
Extrn	EMM_MaxSize4k:dword
Extrn	VMPagesArr:byte
Extrn	EMM_Global_SYS_VM_Struc:dword
Extrn	EMM_Global_Context:byte
Extrn	EMM_Global_PhysPgToPageSTIndex:byte
Extrn	EMM_Global_LIM320BaseSeg:word
Extrn	End_VM_Page:dword
Extrn	First_VM_Page:dword
Extrn	Last_VM_Page:dword

VxD_DATA_ENDS


VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_IDATA_SEG

VxD_IDATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   EMMGetPageFrameInfo
;
;   DESCRIPTION:
;	Inform caller about EMM page frame info for page (LastV86Page+1)-FFh region
;
;   ENTRY:
;	Called at INIT time only AFTER V86MMGR_Memory_Scan and
;	  V86MMGR_EMM_Dev_Init have been called.
;
;   EXIT:
;	EAX = Starting V86 page number for EMM page frame
;	ECX = Count of 4k Pages to reserve starting at EAX page.
;		This will = 0 if none are required (EMM is off, or
;		no room for 3.20 EMM page frame)
;	If ECX != 0 then carry clear indicates that
;	    All pages in indicated page frame are not in use
;	else
;	    All pages in indicated page frame are marked as busy
;
;   USES:
;	EAX,ECX,FLAGS
;
;==============================================================================

BeginProc EMMGetPageFrameInfo, PUBLIC

	enter	(9*4),0

FrmStrt320	equ	dword ptr [ebp-4]
VMPgOwBufa	equ	dword ptr [ebp-4-(9*4)]

	pushad

EGPFIEntryEAX	  equ	  dword ptr [ebp-4-(9*4)-0]
EGPFIEntryECX	  equ	  dword ptr [ebp-4-(9*4)-4]
EGPFIEntryEDX	  equ	  dword ptr [ebp-4-(9*4)-8]
EGPFIEntryEBX	  equ	  dword ptr [ebp-4-(9*4)-12]
EGPFIEntryTemp	  equ	  dword ptr [ebp-4-(9*4)-16]
EGPFIEntryEBP	  equ	  dword ptr [ebp-4-(9*4)-20]
EGPFIEntryESI	  equ	  dword ptr [ebp-4-(9*4)-24]
EGPFIEntryEDI	  equ	  dword ptr [ebp-4-(9*4)-28]

	xor	eax,eax
	mov	EGPFIEntryEAX,eax	; Set NONE return
	mov	EGPFIEntryECX,eax

	cmp	[EMM_MaxSize4k],0	; Are we doing anything (GLOBAL)
	jz	EGPFIDone		; No, done
	cmp	[EMM_Global_SYS_VM_Struc],0
	je	short NoGlobal_EMM
	movzx	edx,[EMM_Global_LIM320BaseSeg]
	or	edx,edx
	jnz	SetFrame
	jmp	EGPFIDone		; NONE return is correct

NoGlobal_EMM:
	lea	esi,VMPgOwBufa
	xor	eax,eax

	VMMCall _Get_Device_V86_Pages_Array,<eax,esi,eax>

IFDEF DEBUG
	or	eax,eax
	jnz	short EGPFI10
	debug_out "_Get_Device_V86_Pages_Array failed EMMGetPageFrameInfo"
EGPFI10:
ENDIF
    ;
    ; Look for a LIM 3.20 window between greater of A000 (LastV86Page + 1)
    ;	and 100000
    ;
    ; NOTE HERE THAT WE DO NOT START LOOKING BELOW A000 EVEN IF LastV86Page
    ;	IS BELOW A000. This is because EMM apps will get TOTALLY
    ;	confused if the page frame is below A000.
    ;
    ; The presidence is:
    ;		Try C000 and D000
    ;		Try E000 and F000
    ;		Try A000 and B000
    ;
	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
	cmp	eax,00DFh
	jae	short SkipCD
	mov	edx,0C0h
	cmp	edx,eax
	jae	short ChkAllCD
	mov	edx,eax
	mov	ecx,0E0h
	sub	ecx,edx
	jbe	short SkipCD
	cmp	ecx,16
	jb	short SkipCD
	jmp	short ChkPartCD

ChkAllCD:
	mov	ecx,32		; C000 and D000 is 32 4k pages
ChkPartCD:
	call	CheckEMMPageFrmHere
	jnc	EGPFIGotFrame
SkipCD:
	mov	eax,[End_VM_Page]
	cmp	eax,00FFh
	jae	short SkipEF
	mov	edx,0E0h
	cmp	edx,eax
	jae	short ChkAllEF
	mov	edx,eax
	mov	ecx,100h
	sub	ecx,edx
	jbe	short SkipEF
	cmp	ecx,16
	jb	short SkipEF
	jmp	short ChkPartEF

ChkAllEF:
	mov	ecx,32		; E000 and F000 is 32 4k pages
ChkPartEF:
	call	CheckEMMPageFrmHere
	jnc	EGPFIGotFrame
SkipEF:
	mov	eax,[End_VM_Page]
	cmp	eax,00BFh
	jae	short SkipAB
	mov	edx,0A0h
	cmp	edx,eax
	jae	short ChkAllAB
	mov	edx,eax
	mov	ecx,0C0h
	sub	ecx,edx
	jbe	short SkipAB
	cmp	ecx,16
	jb	short SkipAB
	jmp	short ChkPartAB

ChkAllAB:
	mov	ecx,32		; A000 and B000 is 32 4k pages
ChkPartAB:
	call	CheckEMMPageFrmHere
	jnc	short EGPFIGotFrame
SkipAB:
    ;
    ; Hmmm. Take one last stab at it, may be a 320 area that spans over
    ;	 a boundary...
    ;
	mov	eax,[End_VM_Page]
	mov	edx,0A0h
	cmp	edx,eax
	jae	short ChkAll
	mov	edx,eax
	mov	ecx,100h
	sub	ecx,edx
	jbe	short SkipAll
	cmp	ecx,16
	jb	short SkipAll
	jmp	short ChkAllPart

ChkAll:
	mov	ecx,6*16	; A000 through F000 is 6 64k hunks
ChkAllPart:
	call	CheckEMMPageFrmHere
	jnc	short EGPFIGotFrame
SkipAll:
    ;
    ; Did we get help from the user?????
    ;
	cmp	[EMM_320FrameForce],0
	jz	short EGPFIDone 	; No, carry clear if jump
    ;
    ; In case of FORCED page frame we will mark the 320 region NOW to prevent
    ;	someone else from grabbing it
    ;
	mov	edx,[EMM_320FrameForce]
	shr	edx,8			; Segment to page number

	GlobalPageToVMPPtr edx,eax

	mov	ecx,16
SetLp320Mx:
	setflag [edx.V86_Flags],V86_EMMInUse
	add	edx,SIZE VM_Page_Struc
	loop	SetLp320Mx
	mov	edx,[EMM_320FrameForce]
SetFrame:
	shr	edx,8			; Segment to page number
	mov	FrmStrt320,edx
	stc				; Indicate pages are IN USE
EGPFIGotFrame:
	mov	eax,FrmStrt320
	mov	EGPFIEntryEAX,eax	; Set NONE return
	mov	EGPFIEntryECX,16	; Page frame is 64k
EGPFIDone:
	popad
	leave
	ret

EndProc EMMGetPageFrameInfo


;**
;
; CheckEMMPageFrmHere - Check for an EMM page frame at indicated addresses
;
; ENTRY:
;   EBP -> EMMGetPageFrameInfo stack frame
;   ESI -> VMPgOwBufa EMMGetPageFrameInfo stack frame var
;   EDX = Page number of page to start at
;   ECX = count of pages to examine starting here
;
; EXIT:
;   carry set
;	No page frame possible in indicated region
;   carry clear
;	FrmStrt320 EMMGetPageFrameInfo stack frame var set to first page
;	    of LIM 3.20 page frame.
;
; USES:
;   EAX,ECX,EDX,FLAGS
;
BeginProc CheckEMMPageFrmHere

	GlobalPageToVMPPtr edx

	xor	eax,eax
	mov	FrmStrt320,eax
Look320lp1a:
	testmem [edx.V86_Flags],V86_Include
	jnz	short More3201a
	testmem [edx.V86_Flags],(V86_ROMPage+V86_RAMPage+V86_BaseMem+V86_Exclude+V86_GlobalPg+V86_XMSInUse+V86_MapperInUse+V86_WrapPage)
	jnz	short Kill3201a
	push	eax
	push	edx
	sub	edx,offset32 VMPagesArr
.erre	(SIZE VM_Page_Struc) EQ 2
	shr	edx,1			; /2
	push	edx			; Save Page #
	mov	eax,edx
	shr	eax,5			; Dword index for first bit
	and	edx,00001Fh		; Bit index of first bit
	bt	dword ptr [esi][eax*4],edx
	jc	short Kill3201ap
	pop	edx			; Page number
	cmp	FrmStrt320,0
	jnz	short More3201ab
	testreg edx,00000000000000000000000000000011B	; 16K aligned?
	jnz	short Kill3201apb	; No
	mov	FrmStrt320,edx
More3201ab:
	pop	edx
	pop	eax
More3201a:
	inc	eax
	cmp	eax,16
	jae	short Found320a
	jmp	short Next3201a

Kill3201apb:
	pop	edx
	pop	eax
	jmp	short Kill3201a

Kill3201ap:
	pop	edx			; Discard page #
	pop	edx
	setflag [edx.V86_Flags],V86_GlobalPg
	pop	eax
Kill3201a:
	xor	eax,eax
	mov	FrmStrt320,eax
Next3201a:
	add	edx,SIZE VM_Page_Struc
	loop	Look320lp1a
	stc
	ret

Found320a:
	clc
	ret

EndProc CheckEMMPageFrmHere


VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   EMMGetBaseStruc
;
;   DESCRIPTION:
;	VM is an EMM user, set up his stuff......
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;
;   EXIT:
;	Carry Set
;	    Could not set up EMM parameters for VM
;	Carry Clear
;	    EDX = EDI -> EMM Base structure for VM
;
;   USES:
;	All but segs,ebp,ebx,esi
;
;==============================================================================

BeginProc EMMGetBaseStruc, PUBLIC

	enter	(32+(9*4)),0

StartBaseRound	equ	dword ptr [ebp-4]
VMLinPgArg	equ	dword ptr [ebp-8]
VMnPagesArg	equ	dword ptr [ebp-12]
ThisFirstLPg	equ	dword ptr [ebp-16]
StopPoint	equ	dword ptr [ebp-20]
WrapPoint	equ	dword ptr [ebp-24]
FrstV86Pg	equ	dword ptr [ebp-28]
StartMapV86Pg	equ	dword ptr [ebp-32]
VMPgOwBuf	equ	dword ptr [ebp-(32+(9*4))]

	push	esi
	push	ebx

	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
	mov	edx,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	mov	edi,edx
	or	edx,edx 		; Clears carry
	jnz	EMMGBDone
	cmp	[EMM_MaxSize4k],0	; Are we doing anything (GLOBAL)
	stc				; Assume error
	je	EMMGBDone		; No
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoEMS  ; LOCAL
	stc				; Assume error
	jnz	EMMGBDone		; No

	Trace_Out "*************************** VM #EBX IS USING EMM **************************"

IFDEF DEBUG
	cmp	[EMM_Global_SYS_VM_Struc],0
	jz	short EMMBA05
	debug_out "Inside EMMGetBaseStruc with GLOBAL EMM import"
EMMBA05:
ENDIF

    ;
    ; Allocate the EMMBaseStructure
    ;
	VMMCall _HeapAllocate,<<SIZE EMMBaseStructure>,HeapZeroInit>

	or	eax,eax
	stc				; Set error for jump
	jz	EMMGBDone
	mov	[ebx.esi.V86_CB_EMSBaseStrucHnd],eax
    ;
    ; Initialize the PhysPgToPageSTIndex array to all invalid pages
    ;
	lea	edi,[eax.PhysPgToPageSTIndex]
	mov	edx,eax
	xor	eax,eax
	dec	eax
	mov	ecx,NUM_PAGE_CONTEXTS/4
.errnz	NUM_PAGE_CONTEXTS AND 0003
	cld
	rep	stosd
	mov	edi,edx
	setflag [edi.EMMBaseFlags],EMM_BSF_AllowEMMBA0
    ;
    ; Allocate the EMM_HandleHead structure for handle 0
    ;
	VMMCall _HeapAllocate,<<SIZE EMM_HandleHead>,HeapZeroInit>

	or	eax,eax
	jz	EMMGBErrFree
	mov	[edi.EMMHandleTable],eax	; Handle zero, base handle

	mov	edx,[ebx.esi.V86_CB_Mem_Handle]
	mov	[eax.W386MemHand],edx

	push	eax
	VMMCall _PageGetSizeAddr,<edx,0>
	pop	ecx

	mov	[ecx.W386MemHandLaddr],edx
	mov	[ecx.HandSize4k],eax
	mov	[ecx.HandFlgs],HF_IsBaseHand
;;;;	    mov     [ecx.EMM_HandNum],0
	mov	[edi.EMMTotal4kPgs],eax
	add	[EMM_4kTotal],eax
    ;
    ; Figure out which regions are available for EMM and set the CurContext
    ;	array
    ;
	lea	esi,VMPgOwBuf

	VMMCall _Get_Device_V86_Pages_Array,<ebx,esi,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short EMMBA10
	debug_out "_Get_Device_V86_Pages_Array failed EMMGetBaseStruc"
EMMBA10:
ENDIF

	VMMCall _GetFirstV86Page

	mov	FrstV86Pg,eax
	mov	edx,eax 	; Save un rounded value
	add	eax,3		; Round up to mult of 4 (16k)
	and	eax,11111111111111111111111111111100b
	mov	ecx,eax
	sub	ecx,edx
	mov	StartBaseRound,ecx  ; skip this many 4k to get to 16k boundary
	or	ecx,ecx
	jz	BaseEven16kStart
	push	eax
	push	ecx
	xor	eax,eax
	mov	edx,[V86_CB_Offset]
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	short DoLeadAlloc
    ;
    ; PageLockedIfDP is NOT correct here!!!!
    ;
	or	eax, PageLocked
DoLeadAlloc:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,eax>

	pop	ecx
	or	eax,eax
	jz	EMMGBErrFreeP
	push	edi
	push	ecx
	mov	esi,[V86_CB_Offset]
	mov	[ebx.esi.V86_CB_Lead_Handle],eax
	push	edx
	mov	edx,[edi.EMMHandleTable]
	pop	edi
	mov	esi,[edx.W386MemHandLaddr]
;;;;	    shl     ecx,12	    ; Times 4096 bytes per page
;;;;	    shr     ecx,2	    ; / 4 for DWORD count
;;;;	Combine above
	shl	ecx,10
	cld
	rep	movsd
	pop	ecx
	pop	edi
	call	CheckPageswapBeforeMap
	jc	EMMGBErrFreePCleanLead
	push	ecx

	VMMCall _MapIntoV86,<eax,ebx,FrstV86Pg,ecx,0,0>

	pop	ecx
	or	eax,eax
IFDEF DEBUG
	jnz	short EMMBAD100
	debug_out "_MapIntoV86 failed 1 EMMGetBaseStruc"
EMMBAD100:
ENDIF
	jz	EMMGBErrFreePCleanLead
	mov	edx,[edi.EMMHandleTable]
	sub	[edx.HandSize4k],ecx
	jae	short NotUnderFlowH
	debug_out "Handle 0 size underflow on Head handle allocation"
	mov	[edx.HandSize4k],0
NotUnderFlowH:
	sub	[edi.EMMTotal4kPgs],ecx
	jae	short NotUnderFlowH2
	mov	[edi.EMMTotal4kPgs],0
NotUnderFlowH2:
	sub	[EMM_4kTotal],ecx
	jae	short NotUnderFlowH3
	mov	[EMM_4kTotal],0
NotUnderFlowH3:
	mov	eax,FrstV86Pg
	add	eax,ecx
	mov	StartMapV86Pg,eax
	push	edi
	mov	esi,[edx.W386MemHandLaddr]
	mov	edi,esi
	shl	ecx,12		; Times 4096 bytes per page
	add	esi,ecx
	mov	ecx,[edx.HandSize4k]
;;;;	    shl     ecx,12	    ; Times 4096 bytes per page
;;;;	    shr     ecx,2	    ; / 4 for DWORD count
;;;;	Combine above
	shl	ecx,10
	cld
	rep	movsd
	pop	edi
	cmp	[edx.HandSize4k],0
	jne	short DoRealHead
	mov	eax,[edx.W386MemHand]
	or	eax,eax
	jz	short SkipFreeH
	push	edx

	VMMCall _PageFree,<eax,0>

	pop	edx
SkipFreeH:
	xor	eax,eax
	mov	ecx,[V86_CB_Offset]
	mov	[ebx.ecx.V86_CB_Mem_Handle],eax
	mov	[edx.W386MemHand],eax
	dec	eax
	mov	[edx.W386MemHandLaddr],eax
	setflag [edx.HandFlgs], HF_IsZeroLength
	jmp	DEBFAR HeadDoneP

DoRealHead:
	push	edx

	VMMCall _PageReAllocate,<[edx.W386MemHand],[edx.HandSize4k],0>

	mov	esi,edx
	pop	edx
	or	eax,eax
IFDEF DEBUG
	jnz	short EMMBAD110
	debug_out "_PageReAllocate failed 1 EMMGetBaseStruc"
EMMBAD110:
ENDIF
	jz	EMMGBErrFreeP
	mov	[edx.W386MemHand],eax
	mov	[edx.W386MemHandLaddr],esi
	call	CheckPageswapBeforeMap
	jc	EMMGBErrFreeP

	VMMCall _MapIntoV86,<eax,ebx,StartMapV86Pg,[edx.HandSize4k],0,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short EMMBAD120
	debug_out "_MapIntoV86 failed 2 EMMGetBaseStruc"
EMMBAD120:
ENDIF
	jz	EMMGBErrFreeP
HeadDoneP:
	pop	eax
BaseEven16kStart:
	mov	edx,[edi.EMMHandleTable]
	lea	edx,[edi.CurContext]
	mov	ecx,eax
	shr	ecx,2		; Div by 4 pages per 16k page
	mov	esi,[V86_CB_Offset]
	lea	esi,[ebx.esi.PerVMPagesArr]
SetNoLp:
	mov	[edx.PSFlags],PS_F_NotEMM
	add	edx,SIZE EMM_PageStruc
	add	esi,(SIZE VM_Page_Struc)*4
	loop	SetNoLp

	mov	ecx,[edi.EMMHandleTable]
;;;;	    mov     [edx.EMMHandleMapped],0
	mov	ecx,[ecx.HandSize4k]
	xor	eax,eax
SetBaseLp:
;;;;	    mov     [edx.EMMHandleMapped],0
	mov	[edx.HandMap4kOffset],ax
	mov	[edx.PSFlags],PS_F_BaseHndMapped
	cmp	ecx,4
	jb	short BaseOdd16kEnd
	testmem [esi.V86_Flags],(V86_XMSInUse+V86_GlobalPg+V86_MapperInUse)
	jnz	short SetNoEMMBaseP
	testmem <[esi.((SIZE VM_Page_Struc)*1).V86_Flags]>,(V86_XMSInUse+V86_GlobalPg+V86_MapperInUse)
	jnz	short SetNoEMMBaseP
	testmem <[esi.((SIZE VM_Page_Struc)*2).V86_Flags]>,(V86_XMSInUse+V86_GlobalPg+V86_MapperInUse)
	jnz	short SetNoEMMBaseP
	testmem <[esi.((SIZE VM_Page_Struc)*3).V86_Flags]>,(V86_XMSInUse+V86_GlobalPg+V86_MapperInUse)
	jnz	short SetNoEMMBaseP
	mov	[edx.Handle4kMapCnt],4
NextBsPg:
	add	esi,(SIZE VM_Page_Struc)*4
	add	edx,SIZE EMM_PageStruc
	add	eax,4
	sub	ecx,4
	ja	short SetBaseLp
	jmp	BaseEven16kEnd

SetNoEMMBaseP:
	mov	[edx.PSFlags],PS_F_NotEMM
	jmp	short NextBsPg

BaseOdd16kEnd:
	mov	[edx.Handle4kMapCnt],cl
	push	edx
	push	ecx
	lea	ecx,[edi.CurContext]

	PageSTPtrTo4kPageNum edx,ecx

	pop	eax
	add	edx,eax 		; Skip over odd bits which ARE Owned
	mov	VMLinPgArg,edx		; Save linear page number
	sub	eax,4
	neg	eax			; Check this many bits here
	mov	VMnPagesArg,eax 	; Save the count
	mov	ecx,eax

	mov	eax,edx
	shr	eax,5			; Dword index for first bit
	and	edx,00001Fh		; Bit index of first bit
	lea	esi,VMPgOwBuf
ChkLpTl:
	bt	dword ptr [esi][eax*4],edx
	jc	short BadTailPage
NotReallyBad:
	inc	edx
	cmp	edx,32
	jb	short ContScn1
	xor	edx,edx 		; Next bit is bit 0
	inc	eax			; of next DWORD
ContScn1:
	loop	ChkLpTl
	pop	edx
TailDone:
	add	edx,SIZE EMM_PageStruc
	jmp	SetBaseTail

BadTailPage:
	push	edx
	push	eax
	shl	eax,5			; Times 32
	add	eax,edx 		; Page number recovered

	LocalPageToVMPPtr eax,edx

	testmem [eax.V86_Flags],(V86_MapperInUse+V86_XMSInUse+V86_GlobalPg)
	jz	short ChkOwnFail2
	xor	eax,eax 		; Set Zero
	jmp	short ReallyBad

ChkOwnFail2:
	testmem [eax.V86_Flags],V86_V86Owned
ReallyBad:
	pop	eax
	pop	edx
	jnz	short NotReallyBad
	pop	edx
	setflag [edx.PSFlags],PS_F_NotEMM  ; Can't use tail page of base
	mov	VMnPagesArg,0		   ;   mapping for EMM
	push	edx
	movzx	ecx,[edx.Handle4kMapCnt]
	xor	eax,eax
	mov	edx,[V86_CB_Offset]
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	short DoTailAlloc
    ;
    ; PageLockedIfDP is NOT correct here!!!!
    ;
	or	eax, PageLocked
DoTailAlloc:
	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,eax>

	or	eax,eax
	jz	EMMGBErrFreeP
	mov	esi,[V86_CB_Offset]
	mov	[ebx.esi.V86_CB_Tail_Handle],eax
	mov	esi,edx
	pop	edx
	push	edx
	push	eax
	push	edi
	push	esi			; Save LADDR for later
	movzx	ecx,[edx.Handle4kMapCnt]
	mov	esi,[edi.EMMHandleTable]
	sub	[esi.HandSize4k],ecx
	jae	short NotUnderFlowT
	debug_out "Handle 0 size underflow on Tail handle allocation"
	mov	[esi.HandSize4k],0
NotUnderFlowT:
	sub	[edi.EMMTotal4kPgs],ecx
	jae	short NotUnderFlowT2
	sub	[edi.EMMTotal4kPgs],0
NotUnderFlowT2:
	sub	[EMM_4kTotal],ecx
	jae	short NotUnderFlowT3
	sub	[EMM_4kTotal],0
NotUnderFlowT3:
	pop	edi			; Laddr to copy to
	mov	eax,[esi.HandSize4k]
	shl	eax,12			; 4096 bytes per page
	mov	esi,[esi.W386MemHandLaddr]
	add	esi,eax
;;;;	    shl     ecx,12	    ; Times 4096 bytes per page
;;;;	    shr     ecx,2	    ; / 4 for DWORD count
;;;;	Combine above
	shl	ecx,10
	cld
	rep	movsd
	pop	edi
	pop	eax
	pop	edx
	push	edx
	lea	ecx,[edi.CurContext]

	PageSTPtrTo4kPageNum edx,ecx

	mov	VMLinPgArg,edx
	pop	edx
	push	edx
	movzx	ecx,[edx.Handle4kMapCnt]
	call	CheckPageswapBeforeMap
	jc	EMMGBErrFreePCleanTail

	VMMCall _MapIntoV86,<eax,ebx,VMLinPgArg,ecx,0,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short EMMBAD140
	debug_out "_MapIntoV86 failed 3 EMMGetBaseStruc"
EMMBAD140:
ENDIF
	jz	EMMGBErrFreePCleanTail
	mov	esi,[edi.EMMHandleTable]
	cmp	[esi.HandSize4k],0
	jne	short DoRealTail
	mov	edx,[esi.W386MemHand]
	or	edx,edx
	jz	short SkipFreeT

	VMMCall _PageFree,<edx,0>

SkipFreeT:
	xor	eax,eax
	mov	ecx,[V86_CB_Offset]
	mov	[ebx.ecx.V86_CB_Mem_Handle],eax
	mov	[esi.W386MemHand],eax
	dec	eax
	mov	[esi.W386MemHandLaddr],eax
	setflag [esi.HandFlgs], HF_IsZeroLength
	jmp	short TailDoneP

DoRealTail:
	VMMCall _PageReAllocate,<[esi.W386MemHand],[esi.HandSize4k],0>

	or	eax,eax
IFDEF DEBUG
	jnz	short EMMBAD150
	debug_out "_PageReAllocate failed 2 EMMGetBaseStruc"
EMMBAD150:
ENDIF
	jz	EMMGBErrFreeP
	mov	[esi.W386MemHand],eax
	mov	[esi.W386MemHandLaddr],edx
TailDoneP:
	pop	edx
	lea	esi,VMPgOwBuf
	jmp	TailDone

NoEMMThis16kPg:
	push	edx
	push	eax
	shl	eax,5			; Times 32
	add	eax,edx 		; Page number recovered

	LocalPageToVMPPtr eax,edx

	testmem [eax.V86_Flags],(V86_MapperInUse+V86_XMSInUse+V86_GlobalPg)
	jz	short ChkOwnFail1
	jmp	short EMMReallyBadSet

ChkOwnFail1:
	testmem [eax.V86_Flags],V86_V86Owned
	jnz	short EMMReallyBad
	setflag [eax.V86_Flags],V86_GlobalPg
	pop	edx			; DWORD index of page
	pop	ecx			; Bit index of page
	push	ecx
	push	edx
	inc	ecx			; Next page
	add	eax,SIZE VM_Page_Struc	; Next page
	and	ecx,00000003h		; 4 4k pages per 16k page
	jz	short EMMReallyBad	; No more pages to mark in this 16k reg
	sub	ecx,4
	neg	ecx			; # of pages left in this 16k reg
	push	ebx
	mov	ebx,dword ptr [esp+8]	; Bit index of prev page
	inc	ebx			; Next page
    ;
    ; NOTE: We don't have to check DWORD boundaries here because we are checking
    ;	out the balance of a 16K region in the bit array so we know we are
    ;	within a given Nibble of the current DWORD
    ;
CheckReg:
	testmem [eax.V86_Flags],(V86_MapperInUse+V86_XMSInUse+V86_GlobalPg+V86_V86Owned)
	jnz	short NextPgx
	setflag [eax.V86_Flags],V86_GlobalPg
NextPgx:
	inc	ebx
	add	eax,SIZE VM_Page_Struc	; Next page
	loop	CheckReg
	pop	ebx
EMMReallyBadSet:
	xor	eax,eax 		; Set zero
EMMReallyBad:
	pop	eax
	pop	edx
	jnz	EMMReallyOK
	pop	edx
	setflag [edx.PSFlags],PS_F_NotEMM  ; Can't use EMM here
	cmp	VMnPagesArg,0
	jz	Next16kPg
	push	edx
	push	esi
	push	edi
	mov	esi,VMnPagesArg
	mov	edi,VMLinPgArg
	mov	edx,edi

	LocalPageToVMPPtr edi,eax

	xor	ecx,ecx
NextPgLP1x:
	bts	[edi.V86_Flags],V86_V86OwnedBit
	jnc	short DoAssign
	jecxz	SkipIMAssign
	jmp	short InterMedAssign

DoAssign:
	inc	ecx
	add	edi,SIZE VM_Page_Struc
	dec	esi
	jnz	short NextPgLP1x
InterMedAssign:

	VMMCall _Assign_Device_V86_Pages,<edx,ecx,ebx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short EMMBA20
	debug_out "_Assign_Device_V86_Pages_Array failed 1 EMMGetBaseStruc"
EMMBA20:
ENDIF
	or	esi,esi
	jz	short AssgnDone

SkipIMAssign:
	add	edi,SIZE VM_Page_Struc
	dec	esi
	jz	short AssgnDone
	xor	ecx,ecx
	mov	edx,edi

	LocalVMPPtrToPage edx,eax

	jmp	short NextPgLP1x

AssgnDone:
	pop	edi
	pop	esi
	pop	edx
	mov	VMnPagesArg,0
	jmp	Next16kPg

BaseEven16kEnd:
	mov	VMnPagesArg,0
SetBaseTail:
	mov	eax,edx
	lea	ecx,[edi.CurContext]

	PageSTPtrTo4kPageNum eax,ecx

SetContxtLP:
	mov	ThisFirstLPg,eax
	push	edx
	mov	edx,eax
	shr	eax,5			; Dword index for first bit
	and	edx,00001Fh		; Bit index of first bit
	mov	ecx,4			; Check 4 4k pages in a 16k page
	lea	esi,VMPgOwBuf
ChkThis16kPg:
	bt	dword ptr [esi][eax*4],edx
	jc	NoEMMThis16kPg
EMMReallyOK:
	inc	edx
	cmp	edx,32
	jb	short ContScn2
	xor	edx,edx 		; Next bit is bit 0
	inc	eax			; of next DWORD
ContScn2:
	loop	ChkThis16kPg
	cmp	VMnPagesArg,0
	jnz	short JustAddMore
	mov	eax,ThisFirstLPg
	mov	VMLinPgArg,eax
JustAddMore:
	add	VMnPagesArg,4
	pop	edx
	mov	[edx.PSFlags],PS_F_NullPgMapped
	mov	[edx.EMMHandleMapped],0FFh
	mov	[edx.Handle4kMapCnt],4
	mov	[edx.HandMap4kOffset],0
	mov	eax,[End_VM_Page]
	cmp	ThisFirstLPg,eax
	jb	short Next16kPg
	push	edx
	call	CheckPageswapBeforeMap
    ;
    ; Note that we ignore error here. This is because we are just
    ;	mapping the NUL page which should not cause any paging activity
    ;

	VMMCall _MapIntoV86,<[Sys_NUL_Page_Handle],ebx,ThisFirstLPg,4,0,PageDEBUGNulFault>

IFDEF DEBUG
	or	eax,eax
	jnz	short EMMBA30
	debug_out "_MapIntoV86 of Nul page failed EMMGetBaseStruc"
EMMBA30:
ENDIF

	pop	edx
Next16kPg:
	add	edx,SIZE EMM_PageStruc
	mov	eax,edx
	lea	ecx,[edi.CurContext]

	PageSTPtrTo4kPageNum eax,ecx

	cmp	eax,100h
	jb	SetContxtLP
	cmp	VMnPagesArg,0
	jz	DEBFAR NoTailCleanUP
	push	esi
	push	edi
	mov	esi,VMnPagesArg
	mov	edi,VMLinPgArg
	mov	edx,edi

	LocalPageToVMPPtr edi,eax

	xor	ecx,ecx
NextPgLP1x2:
	bts	[edi.V86_Flags],V86_V86OwnedBit
	jnc	short DoAssign2
	jecxz	SkipIMAssign2
	jmp	short InterMedAssign2

DoAssign2:
	inc	ecx
	add	edi,SIZE VM_Page_Struc
	dec	esi
	jnz	short NextPgLP1x2
InterMedAssign2:

	VMMCall _Assign_Device_V86_Pages,<edx,ecx,ebx,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short EMMBA40
	debug_out "_Assign_Device_V86_Pages_Array failed 2 EMMGetBaseStruc"
EMMBA40:
ENDIF
	or	esi,esi
	jz	short AssgnDone2

SkipIMAssign2:
	add	edi,SIZE VM_Page_Struc
	dec	esi
	jz	short AssgnDone2
	xor	ecx,ecx
	mov	edx,edi

	LocalVMPPtrToPage edx,eax

	jmp	short NextPgLP1x2

AssgnDone2:
	pop	edi
	pop	esi
	mov	VMnPagesArg,0
NoTailCleanUP:
    ;
    ; Look for a LIM 3.20 window between A000 and 100000
    ;
    ; NOTE HERE THAT WE DO NOT START LOOKING BELOW A000 EVEN IF LastV86Page
    ;	IS BELOW A000. This is because EMM apps will get TOTALLY
    ;	confused if the page frame is below A000.
    ;
    ; The presidence is:
    ;		Try C000 and D000
    ;		Try E000 and F000
    ;		Try A000 and B000
    ;
	cmp	[End_VM_Page],00DFh
	jae	DEBFAR SkipCD2
	mov	edx,0C0h
	cmp	edx,[End_VM_Page]
	jae	short ChkAllCD2
	mov	edx,[End_VM_Page]
	add	edx,3		; Round up to 16k boundary
	shr	edx,2
	shl	edx,2
	mov	ecx,0E0h
	sub	ecx,edx
	jbe	short SkipCD2
	cmp	ecx,16
	jb	short SkipCD2
	shr	ecx,2		; 4 4k pages in a 16k page
	jmp	short ChkPartCD2

ChkAllCD2:
	mov	ecx,8		; C000 and D000 is 8 16k pages
ChkPartCD2:
	lea	eax,[edi.CurContext]

	P4kPageNumToPageSTPtr edx,eax
IFDEF DEBUG
	jnc	short XXD20
	debug_out "P4kPageNumToPageSTPtr Failed 2"
XXD20:
ENDIF
	xor	eax,eax
Look320lp1:
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short Kill3201
	or	eax,eax
	jnz	short More3201
	mov	esi,edx
More3201:
	inc	eax
	cmp	eax,4
	jae	Found320
	jmp	short Next3201

Kill3201:
	xor	eax,eax
Next3201:
	add	edx,SIZE EMM_PageStruc
	loop	Look320lp1
SkipCD2:
	cmp	[End_VM_Page],00FFh
	jae	DEBFAR SkipEF2
	mov	edx,0E0h
	cmp	edx,[End_VM_Page]
	jae	short ChkAllEF2
	mov	edx,[End_VM_Page]
	add	edx,3		; Round up to 16k boundary
	shr	edx,2
	shl	edx,2
	mov	ecx,100h
	sub	ecx,edx
	jbe	short SkipEF2
	cmp	ecx,16
	jb	short SkipEF2
	shr	ecx,2		; 4 4k pages in a 16k page
	jmp	short ChkPartEF2

ChkAllEF2:
	mov	ecx,8		; E000 and F000 is 8 16k pages
ChkPartEF2:
	lea	eax,[edi.CurContext]

	P4kPageNumToPageSTPtr edx,eax
IFDEF DEBUG
	jnc	short XXD30
	debug_out "P4kPageNumToPageSTPtr Failed 3"
XXD30:
ENDIF

	xor	eax,eax
Look320lp2:
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short Kill3202
	or	eax,eax
	jnz	short More3202
	mov	esi,edx
More3202:
	inc	eax
	cmp	eax,4
	jae	Found320
	jmp	short Next3202

Kill3202:
	xor	eax,eax
Next3202:
	add	edx,SIZE EMM_PageStruc
	loop	Look320lp2
SkipEF2:
	cmp	[End_VM_Page],00BFh
	jae	DEBFAR SkipAB2
	mov	edx,0A0h
	cmp	edx,[End_VM_Page]
	jae	short ChkAllAB2
	mov	edx,[End_VM_Page]
	add	edx,3		; Round up to 16k boundary
	shr	edx,2
	shl	edx,2
	mov	ecx,0C0h
	sub	ecx,edx
	jbe	short SkipAB2
	cmp	ecx,16
	jb	short SkipAB2
	shr	ecx,2		; 4 4k pages in a 16k page
	jmp	short ChkPartAB2

ChkAllAB2:
	mov	ecx,8		; A000 and B000 is 8 16k pages
ChkPartAB2:
	lea	eax,[edi.CurContext]

	P4kPageNumToPageSTPtr edx,eax
IFDEF DEBUG
	jnc	short XXD40
	debug_out "P4kPageNumToPageSTPtr Failed 4"
XXD40:
ENDIF
	xor	eax,eax
Look320lp3:
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short Kill3203
	or	eax,eax
	jnz	short More3203
	mov	esi,edx
More3203:
	inc	eax
	cmp	eax,4
	jae	Found320
	jmp	short Next3203

Kill3203:
	xor	eax,eax
Next3203:
	add	edx,SIZE EMM_PageStruc
	loop	Look320lp3
SkipAB2:
    ;
    ; Hmmm. Take one last stab at it, may be a 320 area that spans over
    ;	 a boundary...
    ;
	cmp	[End_VM_Page],00FFh
	jae	DEBFAR SkipAll2
	mov	edx,0A0h
	cmp	edx,[End_VM_Page]
	jae	short ChkAll2
	mov	edx,[End_VM_Page]
	add	edx,3		; Round up to 16k boundary
	shr	edx,2
	shl	edx,2
	mov	ecx,100h
	sub	ecx,edx
	jbe	short SkipAll2
	cmp	ecx,16
	jb	short SkipAll2
	shr	ecx,2		; 4 4k pages in a 16k page
	jmp	short ChkPartAll2

ChkAll2:
	mov	ecx,6*4 	; A000 through F000 is 6 64k hunks
ChkPartAll2:
	lea	eax,[edi.CurContext]

	P4kPageNumToPageSTPtr edx,eax
IFDEF DEBUG
	jnc	short XXD50
	debug_out "P4kPageNumToPageSTPtr Failed 5"
XXD50:
ENDIF
	xor	eax,eax
Look320lp4:
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short Kill3204
	or	eax,eax
	jnz	short More3204
	mov	esi,edx
More3204:
	inc	eax
	cmp	eax,4
	jae	short Found320
	jmp	short Next3204

Kill3204:
	xor	eax,eax
Next3204:
	add	edx,SIZE EMM_PageStruc
	loop	Look320lp4
SkipAll2:
	mov	[edi.LIM320BaseSeg],0	; No 320 window
	jmp	short LIM320SrchDone

Found320:
    ;
    ; ESI is EMM_PageStruc pointer to first page of 4 page LIM 320 window.
    ;
	mov	edx,esi
	lea	ecx,[edi.CurContext]

	PageSTPtrToSegment edx,ecx

	mov	[edi.LIM320BaseSeg],dx
	mov	edx,esi
	mov	ecx,4
Set32Lp:
	setflag [edx.PSFlags],PS_F_LIM320
	add	edx,SIZE EMM_PageStruc
	loop	Set32Lp

LIM320SrchDone:
    ;
    ; Set the PhysPgToPageSTIndex array
    ;
	movzx	edx,[edi.LIM320BaseSeg]
	or	edx,edx
	jz	short NoLIM320a
	lea	ecx,[edi.CurContext]

	SegmentToPageSTPtr edx,ecx	; Phys page 0 is first LIM 320 page
IFDEF DEBUG
	jnc	short XDD10
	debug_out "SegmentToPageSTPtr failed seg #edx"
XDD10:
ENDIF
	jmp	SetPhysArray

NoLIM320a:
    ;
    ; Did we get help from the user?????
    ;
	cmp	[EMM_320FrameForce],0
	jz	DEBFAR NoUserHelp			       ; No
    ;
    ; Before we GRAB this region we need to check and make sure it isn't
    ;	marked as OWNED by some other V86MMGR component (like the mapper)
    ;
	mov	edx,[EMM_320FrameForce]
	shr	edx,8			; Segment to page number

	LocalPageToVMPPtr edx,eax

	mov	ecx,16
Chk320xxx:
	testmem [edx.V86_Flags],(V86_MapperInUse+V86_GlobalPg+V86_XMSInUse)
IFDEF DEBUG
	jz	short XSXD20
	trace_out "Page frame force overlapps conflicting usage. Forced page"
	debug_out "    frame will be ignored."
XSXD20:
ENDIF
	jnz	short NoUserHelp
	add	edx,SIZE VM_Page_Struc
	loop	Chk320xxx
    ;
    ; Mark the 320 region
    ;
	lea	eax,[edi.CurContext]
	mov	edx,[EMM_320FrameForce]
	mov	[edi.LIM320BaseSeg],dx

	SegmentToPageSTPtr edx,eax
IFDEF DEBUG
	jnc	short FooDeb200
	debug_out "SegmentToPageSTPtr failed on forced frame"
FooDeb200:
ENDIF
	push	edx
	mov	ecx,4
SetForce320Frame:
	mov	[edx.PSFlags],PS_F_LIM320
	add	edx,SIZE EMM_PageStruc
	loop	SetForce320Frame
	pop	edx
	jmp	short SetPhysArray

NoUserHelp:
    ;
    ; WARNING DO NOT CHANGE THE CODE BETWEEN HERE AND SetPhysArray:
    ;	WITHOUT MAKING A SIMILAR CHANGE TO THE CODE AT ChkLpxxx:
    ;	IN GetPageFrameAddress
    ;
	VMMCall _GetLastV86Page

	mov	edx,eax
	inc	edx
	add	edx,3
	and	edx,0FFFFFFFCh		; Up to next 16k boundary
	mov	ecx,100h
	sub	ecx,edx
	jbe	short PanicNoHighPg
	shr	ecx,2			; 4 pages per EMM page
	jecxz	PanicNoHighPg
	lea	eax,[edi.CurContext]

	P4kPageNumToPageSTPtr edx,eax
IFDEF DEBUG
	jnc	short XXD10
	debug_out "P4kPageNumToPageSTPtr Failed 6"
XXD10:
ENDIF
ChkLpxxx2:
	testmem [edx.PSFlags],PS_F_NotEMM
	jz	short SetPhysArray
	add	edx,SIZE EMM_PageStruc
	loop	ChkLpxxx2
	trace_out "No LIM 3.20 Frame and no suitable alternate"
PanicNoHighPg:
	lea	edx,[edi.CurContext]	; Just start at page 0
SetPhysArray:
	mov	StopPoint,edx
	lea	eax,[edi.CurContext+EMM_CONTEXT_SIZE] ; Wrap Point
	mov	WrapPoint,eax
	lea	esi,[edi.PhysPgToPageSTIndex]
	lea	ecx,[edi.CurContext]
NextPPg:
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short NotEMMPgx
	mov	eax,edx

	PageSTPtrToPageStIndx eax,ecx

	mov	byte ptr [esi],al
	inc	esi
NotEMMPgx:
	add	edx,SIZE EMM_PageStruc
	cmp	edx,WrapPoint
	jb	short NoWrap
	lea	edx,[edi.CurContext]
NoWrap:
	cmp	edx,StopPoint
	jne	short NextPPg	; CARRY CLEAR IF FALL THROUGH!!!!!!

	lea	ecx,[edi.PhysPgToPageSTIndex]
	sub	esi,ecx 	; NUMBER of entries in a USER context =
				;   number of valid physical pages.....
	mov	ecx,esi
	mov	[edi.EMMUserConTxtCnt],cl
.erre (SIZE USER_EMM_PageStruc) EQ 3
	mov	edx,ecx
	shl	ecx,1
	add	ecx,edx 	; Size in bytes to save this.....
	add	ecx,4		; Plus signature header
	mov	[edi.EMMUserConTxtSz],cx
	clc
	mov	edx,edi
EMMGBDone:
	pop	ebx
	pop	esi
	leave
	ret


EMMGBErrFreePCleanLead:
	mov	esi,[V86_CB_Offset]
	xor	eax,eax
	xchg	eax,[ebx.esi.V86_CB_Lead_Handle]
	or	eax,eax
	jz	short EMMGBErrFreePCleanTail

	VMMCall _PageFree,<eax,0>

EMMGBErrFreePCleanTail:
	mov	esi,[V86_CB_Offset]
	xor	eax,eax
	xchg	eax,[ebx.esi.V86_CB_Tail_Handle]
	or	eax,eax
	jz	short EMMGBErrFreeP

	VMMCall _PageFree,<eax,0>

EMMGBErrFreeP:
	pop	eax
EMMGBErrFree:
	mov	esi,[V86_CB_Offset]
	xor	edi,edi
	xchg	edi,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	or	edi,edi
	stc
	jz	short EMMGBDone
	xor	eax,eax
	xchg	eax,[edi.EMMHandleTable]
	or	eax,eax
	jz	short NoHndFre

	VMMCall _HeapFree,<eax,0>

NoHndFre:

	VMMCall _HeapFree,<edi,0>

	stc
	jmp	short EMMGBDone

EndProc EMMGetBaseStruc

;******************************************************************************
;
;   CleanUpCurContext
;
;   DESCRIPTION:
;	  The EDX handle has just changed in size. Scan the current EMM
;	  context and remap any pages where this handle is mapped and map
;	  the NUL page in where any pieces of this handle which no longer
;	  exist are mapped (handle shrunk).
;
;   ENTRY:
;	  EBX = VM Handle
;	  EDI -> EMM Base structure for EBX
;	  EDX -> EMM Handle structure for handle effected
;   EXIT:
;	  Carry Clear
;	    OK
;	  Carry Set
;	    Error (lock problem most likely)
;   USES:
;	  FLAGS
;
;==============================================================================

BeginProc CleanUpCurContext, PUBLIC

	pushad

	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD90
	debug_out "Cur context busy CleanUpCurContext (not an error)"
EMMD90:
ENDIF
	jc	CUOK

	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
	lea	esi,[edi.CurContext]
	mov	ecx,NUM_PAGE_CONTEXTS
ResetLP:
	testmem [esi.PSFlags],(PS_F_NotEMM+PS_F_InvalidPg)
	jnz	DEBFAR SkipThisContxt
	mov	al,[edx.EMM_HandNum]
	cmp	al,[esi.EMMHandleMapped]
	jnz	DEBFAR SkipThisContxt
	push	ecx
	push	edx
	push	esi
	testmem [edx.HandFlgs],HF_IsZeroLength
	jnz	short ReMapNUL
	movzx	eax,[esi.HandMap4kOffset]
	cmp	eax,[edx.HandSize4k]
	jae	short ReMapNUL
	mov	ecx,[edx.W386MemHand]
.erre W386MemHand EQ W386GlbHandPtr
	testmem [edx.HandFlgs],HF_IsGlobal
	jnz	DEBFAR MapGlbl1
	movzx	edx,[esi.Handle4kMapCnt]
	push	ecx
	lea	ecx,[edi.CurContext]

	PageSTPtrTo4kPageNum esi,ecx

	pop	ecx
	testmem [edi.EMMBaseFlags],EMM_BSF_AllowEMMBA0
	jnz	short NoLowChek1
	cmp	esi,[End_VM_Page]
	cmc
	jnc	short ReMapDone
NoLowChek1:

IFDEF NOISY2
	trace_out "Clean Context map at #si"
ENDIF
	call	CheckPageswapBeforeMap
	jc	short RemapFl

	VMMCall _MapIntoV86,<ecx,ebx,esi,edx,eax,0>

PhysMapDone1:
	or	eax,eax
IFDEF DEBUG
	jnz	short CUCTD10
	debug_out "Re _MapIntoV86 failed CleanUpCurContext"
CUCTD10:
ENDIF
	jnz	short ReMapDone
RemapFl:
	stc
	jmp	short ReMapDone

ReMapNUL:
	mov	eax,esi 		; EAX -> PageSTPtr
	xor	esi,esi 		; Logical page 0
	mov	ecx,1			; Map one EMM page
	mov	edx,offset32 NullEMMHandle
	call	MapHandlePageSTPtr
IFDEF DEBUG
	jnc	short CUCTD20
	debug_out "Map of NUL page failed CleanUpCurContext"
CUCTD20:
ENDIF
ReMapDone:
	pop	esi
	pop	edx
	pop	ecx
	jc	short CUFailRst
SkipThisContxt:
	add	esi,SIZE EMM_PageStruc
	dec	ecx
	jnz	ResetLP
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
CUOK:
	clc
CUFail:
	popad
	ret

CUFailRst:
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	jmp	short CUFail

MapGlbl1:
	movzx	edx,[esi.Handle4kMapCnt]
	push	ecx
	lea	ecx,[edi.CurContext]

	PageSTPtrTo4kPageNum esi,ecx

	pop	ecx
	testmem [edi.EMMBaseFlags],EMM_BSF_AllowEMMBA0
	jnz	short NoLowChek2
	cmp	esi,[End_VM_Page]
	cmc
	jnc	ReMapDone
NoLowChek2:

IFDEF NOISY2
	trace_out "Clean Context map at #si"
ENDIF

	cCall	_MapGlobalHandle,<ecx,ebx,esi,edx,eax,0>

	jmp	PhysMapDone1

EndProc CleanUpCurContext


;******************************************************************************
;
;   SetContext
;
;   DESCRIPTION:
;	Set the current context from the given context
;
;   ENTRY:
;	EBX = VM Handle involved
;	EDI -> EMMBaseStructure for VM
;	EAX -> Context to restore
;	    NOTE THAT THIS CONTEXT DOES NOT HAVE THE SIGNATURE
;	CL == 0
;	    If Just the LIM 3.20 Part of the context is to be set
;	CL != 0
;	    If Whole context is to be Set
;	High Bit of ECX is set if Setting Current Context (do not compare
;	    with current context to see if changed)
;   EXIT:
;	Carry Clear
;	    VMs current Context set to eax context
;	Carry Set
;	    Error (lock most likely)
;
;   USES:
;	FLAGS
;
;==============================================================================

BeginProc SetContext, PUBLIC

	enter	0,0
	pushad

SCEntryEAX    equ     dword ptr [ebp-4]
SCContext     equ     dword ptr [ebp-4]
SCEntryECX    equ     dword ptr [ebp-8]
SCContxtTDW   equ     dword ptr [ebp-8]
SCCNTxtCurrFlg equ    10000000000000000000000000000000B
SCContxtType  equ     byte ptr	[ebp-8]
SCEntryEDX    equ     dword ptr [ebp-12]
SCEntryEBX    equ     dword ptr [ebp-16]
SCVMHand      equ     dword ptr [ebp-16]
SCEntryTemp   equ     dword ptr [ebp-20]
SCEntryEBP    equ     dword ptr [ebp-24]
SCEntryESI    equ     dword ptr [ebp-28]
SCEntryEDI    equ     dword ptr [ebp-32]
SCEMMBase     equ     dword ptr [ebp-32]

	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD70
	debug_out "Cur context busy SetContext"
EMMD70:
ENDIF
	jc	ScDone
	mov	esi,eax

	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
	lea	edx,[edi.CurContext]
	mov	ecx,NUM_PAGE_CONTEXTS
	xor	eax,eax
ContextLp:
	testmem [edx.PSFlags],(PS_F_NotEMM+PS_F_InvalidPg)
	jnz	SkipContxtPg
	testmem [edi.EMMBaseFlags],EMM_BSF_AllowEMMBA0
	jnz	short NoLowChek3
	cmp	eax,[End_VM_Page]
	jb	SkipContxtPg
NoLowChek3:
	cmp	SCContxtType,0			; Only LIM 3.20?
	jnz	short TestPg			; No
	testmem [edx.PSFlags],PS_F_LIM320	; Yes, Is this part of 3.20?
	jz	SkipContxtPg			; No
TestPg:
	push	eax
.erre	(SIZE EMM_PageStruc) EQ 8
	testmem SCContxtTDW,SCCNTxtCurrFlg
	jnz	short DoSetPg
	mov	eax,dword ptr [edx]
	cmp	eax,dword ptr [esi]
	jnz	short DoSetPg
	mov	eax,dword ptr [edx+4]
	cmp	eax,dword ptr [esi+4]
	jz	SkipContxtPgP
DoSetPg:
	push	ecx
	push	edx
	push	esi
.erre	(SIZE EMM_PageStruc) EQ 8
	mov	eax,dword ptr [esi]
	mov	dword ptr [edx],eax
	mov	eax,dword ptr [esi+4]
	mov	dword ptr [edx+4],eax
	mov	esi,edx
	testmem [esi.PSFlags],PS_F_NullPgMapped ; Nul handle?
	jnz	short SetNulMap 		; Yes
	movzx	eax,[esi.EMMHandleMapped]
	mov	eax,[edi.EMMHandleTable][eax*4]
	or	eax,eax
	jz	short SetNulMapGP
CheckLogPg:
	testmem [eax.HandFlgs],HF_IsZeroLength
	jnz	short SetNulMapPgSml
	movzx	ecx,[esi.Handle4kMapCnt]
	movzx	edx,[esi.HandMap4kOffset]
	add	edx,ecx
	cmp	edx,[eax.HandSize4k]
	jbe	short DoTheMapping
SetNulMapPgSml:
	debug_out "Switching to null map, handle is too small"
IFDEF DEBUG
	jmp	short SetNulMap
ENDIF
SetNulMapGP:
	debug_out "Switching to null map, handle is GONE SetContext"
SetNulMap:
	and	[esi.PSFlags],PS_F_NotEMM + PS_F_LIM320 + PS_F_InvalidPg
	setflag [esi.PSFlags],PS_F_NullPgMapped
	mov	[esi.EMMHandleMapped],0FFh
	mov	[esi.Handle4kMapCnt],4
	mov	[esi.HandMap4kOffset],0
	mov	eax,offset32 NullEMMHandle
DoTheMapping:
	movzx	ecx,[esi.Handle4kMapCnt]
	movzx	edx,[esi.HandMap4kOffset]
	mov	esi,[esp+12]

IFDEF NOISY2
	push	ebx
	movzx	ebx,[eax.EMM_HandNum]
	trace_out "SetCntxt Hand #bl, off #dx, cnt #cx at #si"
	pop	ebx
ENDIF

	testmem [eax.HandFlgs],HF_IsGlobal
	jnz	short MapGlbl2
	testmem [eax.HandFlgs],HF_IsNullHand
	jnz	short SkipChk1
    ;
    ; Under GLOBAL EMM an EMM device driver such as RAMDRIVE may do
    ;	restore page maps of non global stuff.
    ;
	cmp	[EMM_Global_SYS_VM_Struc],0
	jne	short SkipChk1
	call	CheckPageswapBeforeMap
	jnc	short SkipChk1
	xor	eax,eax
	jmp	short PhysDone2

SkipChk1:

	VMMCall _MapIntoV86,<[eax.W386MemHand],ebx,esi,ecx,edx,PageDEBUGNulFault>

PhysDone2:
	or	eax,eax
IFDEF DEBUG
	jnz	short SCD10
	debug_out "_MapIntoV86 failed SetContext"
SCD10:
ENDIF
	pop	esi
	pop	edx
	pop	ecx
	stc
	jz	short ScDoneP
SkipContxtPgP:
	pop	eax
SkipContxtPg:
	add	esi,SIZE EMM_PageStruc
	add	edx,SIZE EMM_PageStruc
	add	eax,4			; 4 4k pages in a 16K page
	dec	ecx
	jnz	ContextLp
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	clc
ScDone:
	popad
	leave
	ret

ScDoneP:
	pop	eax
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	stc
	jmp	short ScDone

MapGlbl2:

	cCall	_MapGlobalHandle,<[eax.W386GlbHandPtr],ebx,esi,ecx,edx,0>

	jmp	short PhysDone2

EndProc SetContext

;******************************************************************************
;
;   CopyOutUserContext
;
;   DESCRIPTION:
;	Copy out an EMM_PageStruc context to a USER_EMM_PageStruc Context
;
;   ENTRY:
;	ESI -> Context to save
;	EDI -> User Context Buffer
;	EBX = VM Handle
;
;   EXIT:
;	None
;
;   USES:
;	FLAGS
;
;
;==============================================================================

BeginProc CopyOutUserContext, PUBLIC

	pushad
	mov	eax,USERCONTEXTSIG
	cld
	stosd

	VMMCall _GetLastV86Page

	inc	eax
	push	eax
	push	0
	add	ebx,[V86_CB_Offset]
	mov	ebx,[ebx.V86_CB_EMSBaseStrucHnd]
	or	ebx,ebx
	jz	short Noallow
	movzx	ebx,[ebx.EMMBaseFlags]
	mov	dword ptr [esp],ebx
Noallow:
	mov	ecx,NUM_PAGE_CONTEXTS
	xor	ebx,ebx 			; Start at page # 0
SaveCntxtLP:
	testmem [esi.PSFlags],PS_F_NotEMM
	jnz	DEBFAR SkipCntxtPg
	mov	al,[esi.EMMHandleMapped]
	mov	[edi.U_EMMHandleMapped],al
	testmem [esp],EMM_BSF_AllowEMMBA0
	jnz	short DoPchecks
	cmp	ebx,dword ptr [esp+4]
	jb	short NotPartial
DoPchecks:
	cmp	[esi.Handle4kMapCnt],4
	je	short NotPartial
IFDEF DEBUG
	jb	short COUCD10
	debug_out "Context page #ESI has count > 4 CopyOutUserContext"
COUCD10:
ENDIF
	testmem [esi.PSFlags],PS_F_InvalidPg
	jnz	short NotPartial
	mov	eax,esi
	mov	edx,[esp+(2*4).Pushad_ESI]

	PageSTPtrToPageStIndx eax,edx

	and	eax,Sig_LowByte_PageSTIndx
	mov	ah,[esi.Handle4kMapCnt]
	shl	ah,Sig_LowByte_MpCntShft
	and	ah,Sig_LowByte_MpCntMsk
	or	al,ah
	mov	edx,[esp+(2*4).Pushad_EDI]	; Recover signature pointer
IFDEF DEBUG
	cmp	byte ptr [edx],0
	je	short COUCD20
	debug_out "Multiple partial pages CopyOutUserContext"
COUCD20:
ENDIF
	mov	byte ptr [edx],al
NotPartial:
	movzx	eax,[esi.HandMap4kOffset]
	mov	[edi.U_HandMap4kOffset],ax
	add	edi,SIZE USER_EMM_PageStruc
SkipCntxtPg:
	add	esi,SIZE EMM_PageStruc
	lea	ebx,[ebx+4]
	dec	ecx
	jnz	SaveCntxtLP
	add	esp,(2*4)			; Discard local vars
	popad
	ret

EndProc CopyOutUserContext


;******************************************************************************
;
;   CopyInUserContext
;
;   DESCRIPTION:
;	Copy in a USER_EMM_PageStruc context to an EMM_PageStruc Context
;
;   ENTRY:
;	ESI -> User Context buffer to Copy in
;	EBX = VM Handle
;	EDI -> EMM Base structure for VM EBX
;	EDX -> EMM_PageStruc context to set up
;
;   EXIT:
;	Carry set
;	    SOURCE_CORRUPTED error
;	Carry Clear
;	    EDX context set up
;   USES:
;	FLAGS
;
;==============================================================================

BeginProc CopyInUserContext, PUBLIC

	enter	8,0

CIUCPPCnt   equ     dword ptr [ebp-4]
CIUCPPIndxP equ     dword ptr [ebp-8]

	pushad
	xor	eax,eax
	mov	CIUCPPCnt,eax
	dec	eax
	mov	CIUCPPIndxP,eax
	cld
	lodsd
	movzx	ecx,al
	jecxz	NoPartial2
	push	eax
	mov	eax,ecx
	and	al,Sig_LowByte_PageSTIndx
	and	cl,Sig_LowByte_MpCntMsk
	shr	cl,Sig_LowByte_MpCntShft
	mov	CIUCPPCnt,ecx
	or	ecx,ecx
	jz	CIUCErrP

	PageSTIndxToPageStPtr eax,edx

	mov	CIUCPPIndxP,eax
	sub	eax,edx 		; Offset into context of partial page
	lea	edx,[eax][edi.CurContext]
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	CIUCErrP
	pop	eax
NoPartial2:
	and	eax,USERCONTEXTSIGMASK
	cmp	eax,USERCONTEXTSIG
	jne	CIUCErr
	push	esi
	push	edx
	lea	esi,[edi.CurContext]
	mov	ebx,esi
	mov	ecx,NUM_PAGE_CONTEXTS
InitCntxtLP:
	mov	al,[esi.PSFlags]
	and	al,PS_F_LIM320 + PS_F_NotEMM + PS_F_InvalidPg
	mov	[edx.PSFlags],al
	add	edx,SIZE EMM_PageStruc
	add	esi,SIZE EMM_PageStruc
	loop	InitCntxtLP
	pop	edx
	pop	esi
	movzx	eax,[edi.EMMUserConTxtCnt]
	or	eax,eax
	jz	CIUCErr
	mov	ecx,NUM_PAGE_CONTEXTS
	mov	edi,edx
	add	edi,EMM_CONTEXT_SIZE		; Limit on EMM_PageSTruc Context
FindFrstLP:
	testmem [edx.PSFlags],PS_F_NotEMM
	jz	short StartContxtLp
	add	edx,SIZE EMM_PageStruc
	add	ebx,SIZE EMM_PageStruc
	loop	FindFrstLP
	jmp	short CIUCErr

StartContxtLp:
	mov	ecx,eax
SetCntxtLP:
	cmp	[esi.U_EMMHandleMapped],0FFh
	jz	short HandOk
	cmp	[esi.U_EMMHandleMapped],VM_HANDLE_CNT
	jae	short CIUCErr
HandOk:
    ;
    ; The incomming context MUST MATCH the current context on invalid pages
    ;
	mov	al,[esi.U_EMMHandleMapped]
	testmem [edx.PSFlags],PS_F_InvalidPg
	jz	short NoChangeCheck1
	cmp	[ebx.EMMHandleMapped],al
	jne	short CIUCErr
NoChangeCheck1:
	mov	[edx.EMMHandleMapped],al
	mov	al,4
	cmp	edx,CIUCPPIndxP
	jne	short SetCnt
	mov	eax,CIUCPPCnt
SetCnt:
	testmem [edx.PSFlags],PS_F_InvalidPg
	jz	short NoChangeCheck1a
    ;
    ; The incomming context does not specify the Handle4kMapCnt. On invalid
    ;	pages we will just copy this value from the current context.
    ;
	mov	al,[ebx.Handle4kMapCnt]
NoChangeCheck1a:
	mov	[edx.Handle4kMapCnt],al
	movzx	eax,[esi.U_HandMap4kOffset]
	testmem [edx.PSFlags],PS_F_InvalidPg
	jz	short NoChangeCheck2
	cmp	[ebx.HandMap4kOffset],ax
	jne	short CIUCErr
NoChangeCheck2:
	mov	[edx.HandMap4kOffset],ax
	cmp	[edx.EMMHandleMapped],0
	jnz	short TestNulHnd
	setflag [edx.PSFlags],PS_F_BaseHndMapped
TestNulHnd:
	cmp	[edx.EMMHandleMapped],0FFh
	jnz	short NotNulHand
	setflag [edx.PSFlags],PS_F_NullPgMapped
NotNulHand:
	add	esi,SIZE USER_EMM_PageStruc
LookNextCntxt:
	add	edx,SIZE EMM_PageStruc
	add	ebx,SIZE EMM_PageStruc
	cmp	ecx,1			; Last one?
	jz	short SkipTheChk	; Yes, skip overflow check
	cmp	edx,edi
	jae	short CIUCErr
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short LookNextCntxt
SkipTheChk:
	loop	SetCntxtLP
CIUCDoneOK:
	clc
CIUCDone:
	popad
	leave
	ret

CIUCErrP:
	pop	eax
CIUCErr:
	stc
	jmp	short CIUCDone

EndProc CopyInUserContext


;******************************************************************************
;
;   MapHandlePhysPg MapHandleSegment MapHandlePageSTPtr
;
;   DESCRIPTION:
;	Set a mapping from an EMM logical handle page in the current context
;
;   ENTRY:
;	EBX = VM Handle for map
;	EDI -> EMMBaseStructure for VM
;	ESI = Logical EMM handle page number of first page to map
;	FOR MapHandlePhysPg
;	    EAX = Physical EMM page number for first page of map
;	FOR MapHandleSegment
;	    EAX = Segment Number for first page of map
;	FOR MapHandlePageSTPtr
;	    EAX = EMM_PageStruc pointer for first page of map
;		  MUST POINT INTO [edi.CurContext]!!!!!
;	ECX = Count of EMM pages to map
;	EDX -> EMM Handle head structure of EMM handle to map
;
;   EXIT:
;	Carry Clear
;	    Map set
;	Carry Set
;	    AH = EMM error (either LOG_PAGE_RANGE or PHYS_PAGE_RANGE)
;   USES:
;	FLAGS,EAX,ECX
;
;==============================================================================

BeginProc MapHandlePageSTPtr, PUBLIC

	push	2
	jmp	short OtherMapEntry

EndProc MapHandlePageSTPtr

BeginProc MapHandleSegment, PUBLIC

	push	1
	jmp	short OtherMapEntry

EndProc MapHandleSegment

BeginProc MapHandlePhysPg, PUBLIC

	push	0
OtherMapEntry:
	enter	12,0
	pushad

MHLPType	equ	dword ptr [ebp+4]

MHLP4kPgCnt	equ	dword ptr [ebp-4]
MHLP4kLPgOff	equ	dword ptr [ebp-8]
MHLPPgSTPtr	equ	dword ptr [ebp-12]

MHLPEntryEAX	equ	dword ptr [ebp-16]
MHLPPhysPg	equ	dword ptr [ebp-16]
MHLPSegment	equ	dword ptr [ebp-16]
MHLPPageSTPtr	equ	dword ptr [ebp-16]
MHLPEntryECX	equ	dword ptr [ebp-20]
MHLPEMMPgCnt	equ	dword ptr [ebp-20]
MHLPEntryEDX	equ	dword ptr [ebp-24]
MHLPEMMHnd	equ	dword ptr [ebp-24]
MHLPEntryEBX	equ	dword ptr [ebp-28]
MHLPVMHnd	equ	dword ptr [ebp-28]
MHLPEntryTemp	equ	dword ptr [ebp-32]
MHLPEntryEBP	equ	dword ptr [ebp-36]
MHLPEntryESI	equ	dword ptr [ebp-40]
MHLPEMMLPg	equ	dword ptr [ebp-40]
MHLPEntryEDI	equ	dword ptr [ebp-44]
MHLPEMMBase	equ	dword ptr [ebp-44]

	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
	shl	ecx,2			; 4 4k pages per 16k page
	mov	MHLP4kPgCnt,ecx
	shl	esi,2			; 4 4k pages per 16k page
	mov	MHLP4kLPgOff,esi
	testmem [edx.HandFlgs],HF_IsNullHand
	jnz	short SkipLogPRange	; Logical page # irrelevant on nul hand
	cmp	esi,[edx.HandSize4k]
	jae	LogRngErr
	add	esi,ecx
	cmp	esi,[edx.HandSize4k]
	jbe	short SkipLogPRange
	testmem [edx.HandFlgs],HF_IsBaseHand
	jz	LogRngErr
	sub	esi,[edx.HandSize4k]
	cmp	esi,4			; Odd case where last 16k page of base
	jae	LogRngErr		;   handle isn't complete...
	sub	MHLP4kPgCnt,esi 	; Adjust count
SkipLogPRange:
	cmp	MHLPType,0
	jz	short CheckPhysRange
	cmp	MHLPType,1
	jz	short CheckSegRange
	mov	eax,MHLPPageSTPtr
	jmp	short ChkSTPtrs

CheckSegRange:
	mov	eax,MHLPSegment
	lea	esi,[edi.CurContext]

	SegmentToPageSTPtr eax,esi

	jc	PhysRngErr
ChkSTPtrs:
	lea	esi,[edi.CurContext+EMM_CONTEXT_SIZE]
	mov	ecx,MHLPEMMPgCnt
ChkSegLp:
	cmp	eax,esi
	jae	PhysRngErr
	testmem [eax.PSFlags],PS_F_NotEMM
	jnz	PhysRngErr
	add	eax,SIZE EMM_PageStruc
	loop	ChkSegLp
	jmp	short PhysRngOK

CheckPhysRange:
	lea	esi,[edi.PhysPgToPageSTIndex]
	mov	ecx,MHLPEMMPgCnt
ChkPhysLp:
	mov	eax,MHLPPhysPg
	cmp	eax,NUM_PAGE_CONTEXTS
	jae	PhysRngErr
	cmp	byte ptr [esi][eax],0FFh
	jz	PhysRngErr
	inc	eax
	loop	ChkPhysLp

PhysRngOK:
	mov	esi,[edx.W386MemHand]
.erre W386GlbHandPtr EQ W386MemHand

	lea	edi,[edi.CurContext]
MapLp:
	mov	edx,MHLPEMMHnd
	mov	eax,MHLPEMMBase
	cmp	MHLPType,0
	jz	short DoPhysRange
	cmp	MHLPType,1
	jz	short DoSegRange
	mov	eax,MHLPPageSTPtr
	jmp	short SetUpMap

DoSegRange:
	mov	eax,MHLPSegment

	SegmentToPageSTPtr eax,edi

	jmp	short SetUpMap

DoPhysRange:
	mov	ecx,MHLPPhysPg
	movzx	eax,[eax.ecx.PhysPgToPageSTIndex]

	PageSTIndxToPageStPtr eax,edi

SetUpMap:
	mov	cl,[edx.EMM_HandNum]
	mov	MHLPPgSTPtr,eax
	testmem [eax.PSFlags],PS_F_InvalidPg
	jz	short NoChngChk4
    ;
    ; Mapping cannot change on invalid pages
    ;
	cmp	[eax.EMMHandleMapped],cl
	jne	PhysRngErr
NoChngChk4:
	mov	[eax.EMMHandleMapped],cl
	mov	cl,[edx.HandFlgs]
	and	cl,HF_IsNullHand + HF_IsBaseHand + HF_IsGlobal
	and	[eax.PSFlags],PS_F_LIM320 + PS_F_NotEMM + PS_F_InvalidPg
	or	[eax.PSFlags],cl
	mov	ecx,MHLP4kLPgOff
	testmem [eax.PSFlags],PS_F_InvalidPg
	jz	short NoChngChk5
    ;
    ; Mapping cannot change on invalid pages
    ;
	cmp	[eax.HandMap4kOffset],cx
	jne	PhysRngErr
NoChngChk5:
	mov	[eax.HandMap4kOffset],cx
	mov	ecx,MHLP4kPgCnt
	cmp	ecx,4
	jbe	short CountOK
	mov	ecx,4
CountOK:
	mov	[eax.Handle4kMapCnt],cl

IFDEF NOISY2
	push	ebx
	push	edx
	movzx	ebx,[eax.EMMHandleMapped]
	mov	edx,MHLP4kLPgOff
	PageSTPtrTo4kPageNum eax,edi

	trace_out "MapHand Hand #bl, off #dx, cnt #cx at #ax"
	pop	edx
	pop	ebx
ELSE
	PageSTPtrTo4kPageNum eax,edi
ENDIF
.erre W386GlbHandPtr EQ W386MemHand

	push	edi
	mov	edi,MHLPEMMBase
	testmem [edi.EMMBaseFlags],EMM_BSF_AllowEMMBA0
	pop	edi
	jnz	short NoLowChek4
	cmp	eax,[End_VM_Page]
	jb	PhysRngErr
NoLowChek4:
	testmem [edx.HandFlgs],HF_IsGlobal
	jnz	DEBFAR MapGlbl3
	mov	edx,MHLPPgSTPtr
    ;
    ; Mapping cannot change on invalid pages
    ;
	testmem [edx.PSFlags],PS_F_InvalidPg
	jnz	short MapOK
	push	edx
	mov	edx,MHLPEMMHnd
	testmem [edx.HandFlgs],HF_IsNullHand
	jnz	short SkipChk2
	call	CheckPageswapBeforeMap
	jnc	short SkipChk2
	pop	edx
	xor	eax,eax
	jmp	short PhysDone3

SkipChk2:
	pop	edx

	VMMCall _MapIntoV86,<esi,ebx,eax,ecx,MHLP4kLPgOff,PageDEBUGNulFault>

PhysDone3:
	or	eax,eax
IFDEF DEBUG
	jnz	short MHLPD10
	debug_out "_MapIntoV86 failed MapHandlePhysPg"
MHLPD10:
ENDIF
	jz	short EMMSoftErr
MapOK:
	cmp	MHLPType,0
	jz	short DoPhysNext
	cmp	MHLPType,1
	jz	short DoSegNext
	add	MHLPPageSTPtr,SIZE EMM_PageStruc
	jmp	short NextSet

DoSegNext:
	add	MHLPSegment,(16*1024)/16
	jmp	short NextSet

DoPhysNext:
	inc	MHLPPhysPg
NextSet:
	add	MHLP4kLPgOff,4
	sub	MHLP4kPgCnt,4
	ja	MapLp
	clc
MHLPDone:
	popad
MHLPDoneErr:
	leave
	pop	ecx			; Discard Type frame variable
	ret

MapGlbl3:
	mov	edx,MHLPPgSTPtr
    ;
    ; Mapping cannot change on invalid pages
    ;
	testmem [edx.PSFlags],PS_F_InvalidPg
	jnz	short MapOK

	cCall	_MapGlobalHandle,<esi,ebx,eax,ecx,MHLP4kLPgOff,0>

	jmp	short PhysDone3

EMMSoftErr:
	popad
	mov	ah, EMM_SW_MALFUNCTION
	stc
	jmp	short MHLPDoneErr

PhysRngErr:
	popad
	mov	ah,PHYS_PAGE_RANGE
	stc
	jmp	short MHLPDoneErr

LogRngErr:
	popad
	mov	ah,LOG_PAGE_RANGE
	stc
	jmp	short MHLPDoneErr

EndProc MapHandlePhysPg

;******************************************************************************
;
;   CheckPageswapBeforeMap
;
;   DESCRIPTION:
;	Check about paging before a map
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry set if paging not allowed now
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc CheckPageswapBeforeMap

	push	edx
	mov	edx,[V86_CB_Offset]
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jnz	short Map_OK		; Carry clear if jump
	call	EMM_Check_Paging
	jnc	short Map_OK
	trace_out "WARNING!!!!! VM #EBX is causing EMM mapping activity"
	trace_out "             at a time when the PageSwap Device is not"
	trace_out "             prepared to do paging. This would result in"
	trace_out "             a crash. The EMM memory for this VM should"
	debug_out "             be LOCKED."
Map_OK:
	pop	edx
	ret

EndProc CheckPageswapBeforeMap

;******************************************************************************
;
;   AlterMapFromUserStruc
;
;   DESCRIPTION:
;	Set the current map from user supplied map structure
;
;   ENTRY:
;	EBX = VM Handle
;	EDI -> EMM Base structure for EBX
;	EDX = EMM Handle head to map
;	ESI -> User map array structure
;	ECX = Size of ESI in structures (map count)
;	EAX == 0
;	    ESI -> Phys Page map structure array log_to_phys_map_struct
;	EAX != 0
;	    ESI -> Segment Page map structure array log_to_segment_map_struct
;
;   EXIT:
;	Carry Set
;	    AH = Error status
;	Carry Clear
;	    Current context altered to indicated map
;
;   USES:
;	FLAGS, EAX
;
;==============================================================================

BeginProc AlterMapFromUserStruc, PUBLIC

	push	edi
	push	esi
	push	edx
	push	ecx
	push	ebx
	or	ecx,ecx
	jz	AMFUSDone		; Carry clear if jump
	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD80
	debug_out "Cur context busy AlterMapFromUserStruc"
EMMD80:
ENDIF
	jc	AMFUSSoftErr
	testreg ecx,0FFFFFF00h
	jnz	AMFUSPhysRngErr
	cmp	[edi.EMMUserConTxtCnt],0
	je	short AMFUSPhysRngErr
	cmp	cl,[edi.EMMUserConTxtCnt]
	ja	short AMFUSPhysRngErr
	or	eax,eax
	jz	short MapPhysArray
MapSegArray:
	push	ecx
	push	esi
	push	edx
	movzx	eax,[esi.mappable_segment_address]
	movzx	esi,[esi.log_page_number_1]
	cmp	esi,0000FFFFh
	jnz	short NotNulMapS
	xor	esi,esi
	mov	edx,offset32 NullEMMHandle
NotNulMapS:
	mov	ecx,1
	call	MapHandleSegment
	pop	edx
	pop	esi
	pop	ecx
	jc	short AMFUSAHErrRst
	add	esi,SIZE log_to_segment_map_struct
	loop	MapSegArray
	jmp	short AMFUSDoneRst

MapPhysArray:
	push	ecx
	push	esi
	push	edx
	movzx	eax,[esi.phys_page_number_0]
	movzx	esi,[esi.log_page_number_0]
	cmp	esi,0000FFFFh
	jnz	short NotNulMapP
	xor	esi,esi
	mov	edx,offset32 NullEMMHandle
NotNulMapP:
	mov	ecx,1
	call	MapHandlePhysPg
	pop	edx
	pop	esi
	pop	ecx
	jc	short AMFUSAHErrRst
	add	esi,SIZE log_to_phys_map_struct
	loop	MapPhysArray
AMFUSDoneRst:
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	clc
AMFUSDone:
	pop	ebx
	pop	ecx
	pop	edx
	pop	esi
	pop	edi
	ret

AMFUSSoftErr:
	mov	ah, EMM_SW_MALFUNCTION
	jmp	short AMFUSAHErr

AMFUSPhysRngErr:
	mov	ah, PHYS_PAGE_RANGE
AMFUSAHErrRst:
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
AMFUSAHErr:
	stc
	jmp	short AMFUSDone

EndProc AlterMapFromUserStruc

;******************************************************************************
;
;  SetAs320EMMUser
;  SetAs400EMMUser
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebx = VM handle of VM making EMM call
;	edi -> EMM Base structure for EBX
;	esi = V86_CB_Offset
;
;   EXIT:
;	Carry Set if error
;
;   USES:
;	FLAGS
;
;==============================================================================

BeginProc SetAs320EMMUser, PUBLIC

    ;
    ; Under Global EMM we may see EMM calls in a VM before the local
    ;	ownership array has been set. We will simply delay setting the
    ;	type till later.
    ;
	bt	[ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSetBit
IFDEF DEBUG
	jc	short S320UD05
	pushfd
	cmp	[EMM_Global_SYS_VM_Struc],0
	jne	short S320UD05P
	debug_out "SetAs320EMMUser V86_CB_F_LocalVMPSet clear not global EMM"
S320UD05P:
	popfd
S320UD05:
ENDIF
	jnc	DEBFAR Set320Done	       ; Carry clear if jump
	bts	[edi.EMMBaseFlags],EMM_BSF_SetAs320UserBit
	cmc
	jnc	DEBFAR Set320Done
	cmp	[edi.LIM320BaseSeg],0
	jz	DEBFAR Set320Done	; Carry clear if jump
	pushad
	movzx	edx,[edi.LIM320BaseSeg]
	lea	ecx,[edi.CurContext]

	SegmentToPageSTPtr edx,ecx
IFDEF DEBUG
	jnc	short S320UD10
	debug_out "320 page frame #dx is bad!!!"
S320UD10:
ENDIF

	PageSTPtrTo4kPageNum edx,ecx

	LocalPageToVMPPtr edx,eax

	mov	esi,edx
	mov	ecx,16
ChkLp320:
	testmem [edx.V86_Flags],(V86_MapperInUse+V86_GlobalPg+V86_XMSInUse)
	stc
IFDEF DEBUG
	jz	short S320UD20
	debug_out "Cannot make VM #EBX 320 EMM user SetAs320EMMUser"
S320UD20:
ENDIF
	jnz	short Set320DoneErr
	add	edx,SIZE VM_Page_Struc
	loop	ChkLp320
	mov	edx,esi
	mov	ecx,16
SetLp320:
	setflag [edx.V86_Flags],V86_EMMInUse
	add	edx,SIZE VM_Page_Struc
	loop	SetLp320
	clc
Set320DoneErr:
	popad
Set320Done:
	ret

EndProc SetAs320EMMUser

BeginProc SetAs400EMMUser, PUBLIC

    ;
    ; Under Global EMM we may see EMM calls in a VM before the local
    ;	ownership array has been set. We will simply delay setting the
    ;	type till later.
    ;
	bt	[ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSetBit
IFDEF DEBUG
	jc	short S400UD05
	pushfd
	cmp	[EMM_Global_SYS_VM_Struc],0
	jne	short S400UD05P
	debug_out "SetAs400EMMUser V86_CB_F_LocalVMPSet clear not global EMM"
S400UD05P:
	popfd
S400UD05:
ENDIF
	jnc	Set400Done		; Carry clear if jump
	bts	[edi.EMMBaseFlags],EMM_BSF_SetAs400UserBit
	cmc
	jnc	Set400Done		; Carry clear if jump
	pushad
	lea	esi,[edi.PhysPgToPageSTIndex]
	movzx	ecx,[edi.EMMUserConTxtCnt]
	or	ecx,ecx
IFDEF DEBUG
	jnz	short S400UD06
	debug_out "EMMUserConTxtCnt == 0 SetAs400EMMUser"
S400UD06:
ENDIF
	jz	Set400DoneOk
ChkLp400:
	cld
	lodsb
	movzx	eax,al
	shl	eax,2			; 4 4K pages per 16k emm page
	push	ecx			; Save the outer count
	push	eax			; Save the page #
	lea	edx,[edi.CurContext]

	P4kPageNumToPageSTPtr eax,edx

IFDEF DEBUG
	jnc	short S400UD15
	debug_out "P4kPageNumToPageSTPtr failed 1?? SetAs400EMMUser"
S400UD15:
ENDIF
	jc	Set400DoneErrP2
	testmem [eax.PSFlags],PS_F_InvalidPg	; Already marked Invalid?
	jnz	DEBFAR Next400Pg		       ; Yes
	pop	eax
	push	eax

	LocalPageToVMPPtr eax,edx

	mov	ecx,4
ChkLp400a:
	testmem [eax.V86_Flags],(V86_MapperInUse+V86_GlobalPg+V86_XMSInUse)
	jz	short PageOK400
	cmp	[EMM_Global_SYS_VM_Struc],0
	stc
IFDEF DEBUG
	jnz	short S400UD20
	debug_out "Cannot make VM #EBX 400 EMM user SetAs400EMMUser"
S400UD20:
ENDIF
	jz	DEBFAR Set400DoneErrP2
    ;
    ; This page has probably been grabbed by the mapper, mark it as invalid
    ;
	pop	eax
	push	eax
	lea	edx,[edi.CurContext]

	P4kPageNumToPageSTPtr eax,edx

	jc	DEBFAR Set400DoneErrP2
	setflag [eax.PSFlags],PS_F_InvalidPg
	jmp	short Next400Pg

PageOK400:
	add	eax,SIZE VM_Page_Struc
	loop	ChkLp400a
Next400Pg:
	pop	eax
	pop	ecx
	dec	ecx
	jnz	ChkLp400
	lea	esi,[edi.PhysPgToPageSTIndex]
	movzx	ecx,[edi.EMMUserConTxtCnt]
	or	ecx,ecx
	jz	DEBFAR Set400DoneOk
SetLp400:
	cld
	lodsb
	movzx	eax,al
	shl	eax,2			; 4 4K pages per 16k emm page
	push	eax
	lea	edx,[edi.CurContext]

	P4kPageNumToPageSTPtr eax,edx

IFDEF DEBUG
	jnc	short S400UD25
	debug_out "P4kPageNumToPageSTPtr failed 2?? SetAs400EMMUser"
S400UD25:
ENDIF
	jc	short Set400DoneErrP1
	testmem [eax.PSFlags],PS_F_InvalidPg	; Invalid?
	pop	eax
	jnz	short SetLp400Skip		; Yes

	LocalPageToVMPPtr eax,edx

	push	ecx
	mov	ecx,4
SetLp400a:
	setflag [eax.V86_Flags],V86_EMMInUse
	add	eax,SIZE VM_Page_Struc
	loop	SetLp400a
	pop	ecx
SetLp400Skip:
	dec	ecx
	jnz	SetLp400
Set400DoneOk:
	clc
Set400DoneErr:
	popad
Set400Done:
	ret

Set400DoneErrP2:
	pop	eax
Set400DoneErrP1:
	pop	eax
	jmp	short Set400DoneErr

EndProc SetAs400EMMUser


;
; _MapGlobalHandle(hGHand,VMHandle,VMLinPgNum,nPages,PageOff,flags)
;
;  Map a handle into a VM
;
;
BeginProc _MapGlobalHandle

	enter	20,0

MGHhGHand equ	dword ptr [ebp+8]
MGHVMHand equ	dword ptr [ebp+12]
MGHLPg	  equ	dword ptr [ebp+16]
MGHnPages equ	dword ptr [ebp+20]
MGHpOff   equ	dword ptr [ebp+24]
MGHflags  equ	dword ptr [ebp+28]

MGHGlblArr equ	dword ptr [ebp-4]
MGHGlblEnt equ	dword ptr [ebp-8]
MGHHandSz  equ	dword ptr [ebp-12]
MGHSkip    equ	dword ptr [ebp-16]
MGHStartR  equ	dword ptr [ebp-20]

	push	esi
	push	edi
	push	ebx
    ;
    ; Size the handle
    ;
	mov	esi,MGHhGHand

	movzx	ecx,[esi.EMM_GlblNumEnts]
	lea	esi,[esi.EMM_GlblArray]
	mov	MGHGlblArr,esi
	mov	MGHStartR,esi		; Assume no skip in first region
	mov	MGHGlblEnt,ecx
	xor	eax,eax
MGHCntLp:
	movzx	edx,[esi.EMM_Glbln4kPgs]
	add	eax,edx
	add	esi,SIZE EMM_GlblReg
	loop	MGHCntLp
	mov	MGHHandSz,eax
    ;
    ; Check that we aren't running off the end of the handle
    ;
	mov	MGHSkip,0		; Assume no skip in first region
	mov	ecx,MGHpOff
	jecxz	short MGHNoSkp
	cmp	ecx,MGHHandSz
IFDEF DEBUG
	jb	short MGH15
	debug_out "Bad offset argument _MapGlobalHandle"
MGH15:
ENDIF
	jae	DEBFAR MGHFail
	mov	edi,MGHGlblArr
MGHNextR:
	movzx	edx,[edi.EMM_Glbln4kPgs]
	xor	eax,eax 		; Assume 0 skip
	sub	ecx,edx
	je	short MGHNextSet
	jb	short MGHCompSkip
	add	edi,SIZE EMM_GlblReg
	jmp	short MGHNextR

MGHCompSkip:
	add	ecx,edx 		; ECX is skip
	mov	eax,ecx 		; skip in eax
	jmp	short MGHSetStart

MGHNextSet:
	add	edi,SIZE EMM_GlblReg
MGHSetStart:
	mov	MGHStartR,edi		; Map starts here
	mov	MGHSkip,eax
MGHNoSkp:
	mov	ecx,MGHnPages
	add	ecx,MGHpOff

	cmp	ecx,MGHHandSz
IFDEF DEBUG
	jbe	short MGH20
	debug_out "Bad nPages argument _MapGlobalHandle"
MGH20:
ENDIF
	ja	DEBFAR MGHFail

	mov	ecx,MGHnPages
	or	ecx,ecx
IFDEF DEBUG
	jnz	short MGH40
	debug_out "0 nPages _MapGlobalHandle"
MGH40:
ENDIF
	jz	short MGHOK

	mov	esi,MGHStartR
MGHMapLp:
	xor	eax,eax
	xchg	eax,MGHSkip
	push	ecx
	movzx	edi,[esi.EMM_Glbln4kPgs]
	sub	edi,eax
IFDEF DEBUG
	ja	short MGH45
	debug_out "Count underflow _MapGlobalHandle"
MGH45:
ENDIF
	cmp	edi,ecx
	jbe	short MGHNotLst
	mov	edi,ecx
MGHNotLst:
	movzx	ecx,[esi.EMM_GlbPhysPg]
	add	ecx,eax

	VMMCall _PhysIntoV86,<ecx,MGHVMHand,MGHLPg,edi,MGHflags>

	pop	ecx
	or	eax,eax
IFDEF DEBUG
	jnz	short MGH50
	debug_out "_PhysIntoV86 failed _MapGlobalHandle"
MGH50:
ENDIF
	jz	short MGHDone
	add	esi,SIZE EMM_GlblReg
	add	MGHLPg,edi
	sub	ecx,edi
	ja	short MGHMapLp
MGHOK:
	xor	eax,eax
	dec	eax
MGHDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

MGHFail:
	xor	eax,eax
	jmp	short MGHDone

EndProc _MapGlobalHandle

;**
;
; V86MMGR_EMM_Set_Handle_0 - Set up handle 0 if global emm import
;	Called from V86MMGR_Allocate_V86_Pages service
;
;	V86MMGR_EMM_Set_Handle_0(VMSize)
;
; ENTRY:
;	EBX = VM Handle
;	EAX = PageAllocate flags for handle 0 allocation
;	VMSize = VM desired Size in pages
;
; EXIT:
;	Carry set
;	    Error
;	Carry clear
;	  Zero Set
;	    No Global EMM, routine did nothing ALL REGS BUT FLAGS PRESERVED!!!
;	  Zero clear
;	    Was Global EMM, routine set up EMM handle 0
;
; USES:
;	ALL but SEGS,EBP,EBX See note above
;
BeginProc V86MMGR_EMM_Set_Handle_0, PUBLIC

	enter	12,0

VMSize	  equ	  dword ptr [ebp+8]

VMHdSz	  equ	  dword ptr [ebp-4]
VMTlSz	  equ	  dword ptr [ebp-8]
PAFlags   equ	  dword ptr [ebp-12]

	cmp	[EMM_Global_SYS_VM_Struc],0
	je	ESH0Done			; Carry clear z set if jump
	mov	PAFlags,eax
	mov	edx, [V86_CB_Offset]
	mov	edi,[ebx.edx.V86_CB_EMSBaseStrucHnd]
IFDEF DEBUG
	or	edi,edi
	jnz	short AVPD10
	debug_out "V86_CB_EMSBaseStrucHnd == 0 under global EMM V86MMGR_EMM_Set_Handle_0"
AVPD10:
ENDIF
	mov	edi,[edi.EMMHandleTable]	; Handle 0
IFDEF DEBUG
	or	edi,edi
	jnz	short AVPD20
	debug_out "Handle 0 handle head == 0 under global EMM V86MMGR_EMM_Set_Handle_0"
AVPD20:
ENDIF
	mov	VMHdSz,0
	mov	VMTlSz,0
	mov	esi, [V86_CB_Offset]

	VMMCall _Assign_Device_V86_Pages,<[First_VM_Page],VMSize,ebx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short AVPD30
	debug_out "_Assign_Device_V86_Pages failed 1 V86MMGR_EMM_Set_Handle_0"
AVPD30:
ENDIF
	mov	ecx,[First_VM_Page]
	and	ecx,00000000000000000000000000000011B	; 16K aligned?
	jz	short ESH0_NoHead		; Yes
	sub	ecx,4
	neg	ecx
	mov	VMHdSz,ecx

	VMMCall _PageAllocate, <ecx, PG_VM, ebx, 0,0,0,0,PAFlags>

	test	eax, eax			; Q: Did it work?
	jz	ESH0_Failed			;    N: Return error
	mov	[ebx.esi.V86_CB_Lead_Handle], eax ; Save the handle

	VMMCall _MapIntoV86, <eax, ebx, [First_VM_Page], VMHdSz, 0, 0>

	test	eax, eax			; Q: Did it work?
	jz	ESH0_Failed			;    N: Return error
ESH0_NoHead:
	mov	ecx,VMSize
	add	ecx,[First_VM_Page]
	and	ecx,00000000000000000000000000000011B	; 16K aligned?
	jz	DEBFAR ESH0_NoTail		; Yes
	mov	eax,[First_VM_Page]
	add	eax,VMSize
	sub	eax,ecx 			; First page of tail
	mov	edx,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	lea	edx,[edx.CurContext]

	P4kPageNumToPageSTPtr eax,edx
IFDEF DEBUG
	jnc	short AVPD35
	debug_out "Miss aligned Tail V86MMGR_EMM_Set_Handle_0"
AVPD35:
ENDIF
	testmem [eax.PSFlags],PS_F_NotEMM
	jz	short ESH0_NoTail		; Tail is partial EMM page
	mov	VMTlSz,ecx

	VMMCall _PageAllocate, <ecx, PG_VM, ebx, 0,0,0,0,PAFlags>

	test	eax, eax			; Q: Did it work?
	jz	ESH0_Failed			;    N: Return error
	mov	[ebx.esi.V86_CB_Tail_Handle], eax ; Save the handle
	mov	ecx,[First_VM_Page]
	add	ecx,VMSize
	sub	ecx,VMTlSz

	VMMCall _MapIntoV86, <eax, ebx, ecx, VMTlSz, 0, 0>

	test	eax, eax			; Q: Did it work?
	jz	ESH0_Failed			;    N: Return error
ESH0_NoTail:
	mov	ecx,VMSize
	sub	ecx,VMHdSz
	jbe	ESH0DoneSet
	sub	ecx,VMTlSz
	jbe	ESH0DoneSet
	push	ecx

	VMMCall _PageAllocate, <ecx, PG_VM, ebx, 0,0,0,0,PAFlags>

	pop	ecx
	test	eax, eax			; Q: Did it work?
	jz	ESH0_Failed			;    N: Return error
	mov	[ebx.esi.V86_CB_Mem_Handle], eax ; Save the handle
	mov	[edi.W386MemHand],eax
	mov	[edi.W386MemHandLaddr],edx
	mov	[edi.HandSize4k],ecx
	mov	edx,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	mov	[edx.EMMTotal4kPgs],ecx
	add	[EMM_4kTotal],ecx
	clrflag [edi.HandFlgs],HF_IsZeroLength
	setflag [edi.HandFlgs],HF_IsBaseHand
	mov	edx,[First_VM_Page]
	add	edx,VMHdSz
    ;
    ; NOTE that since we KNOW the IMPORT context is restricted to being
    ;	map of handle 0 in the pages below LastV86Page, the below map is
    ;	consistent with the current EMM state.
    ;

	VMMCall _MapIntoV86, <eax, ebx, edx, ecx, 0, 0>

	or	eax,eax
	jz	DEBFAR ESH0_Failed
	mov	edx,[First_VM_Page]
	add	edx,VMHdSz
	mov	ecx,VMSize
	sub	ecx,VMHdSz
	sub	ecx,VMTlSz
	push	ebx
	mov	edi,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	mov	ebx,ecx
	mov	bh,cl
	mov	bl,4
	cmp	bh,bl
	jae	short NotLast
	mov	bl,bh
NotLast:
	add	ecx,3
	shr	ecx,2
	lea	edi,[edi.CurContext]

	P4kPageNumToPageSTPtr edx,edi
IFDEF DEBUG
	jnc	short AVPD50
	debug_out "Main handle start page not 16K multiple V86MMGR_EMM_Set_Handle_0"
AVPD50:
ENDIF

	xor	eax,eax 		; Offset in handle
SetCntxtLp2:
	testmem [edx.PSFlags],(PS_F_NotEMM+PS_F_InvalidPg)
	jnz	short SkipCntxtPg2
	mov	[edx.EMMHandleMapped],0
	mov	[edx.Handle4kMapCnt],bl
	setflag [edx.PSFlags],PS_F_BaseHndMapped
	mov	[edx.HandMap4kOffset],ax
SkipCntxtPg2:
	add	edx,SIZE EMM_PageStruc
	add	eax,4
	sub	bh,4
	jnc	short DoTheLp
	add	bh,4
	mov	bl,bh
DoTheLp:
	loop	SetCntxtLp2
	pop	ebx
	mov	edi,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	setflag [edi.EMMBaseFlags],EMM_BSF_AllowEMMBA0
ESH0DoneSet:
	xor	eax,eax 			; Clear carry
	inc	eax				; Set non-zero
ESH0Done:
	leave
	ret

ESH0_Failed:
	stc
	jmp	short ESH0Done

EndProc V86MMGR_EMM_Set_Handle_0

VxD_CODE_ENDS

	END
