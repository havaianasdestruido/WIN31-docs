PAGE 58,132
;******************************************************************************
TITLE EMM.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	EMM.ASM -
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
	INCLUDE emmhdr.inc
	INCLUDE emmdef.inc
	INCLUDE emmimprt.inc
	INCLUDE dosmgr.inc
	INCLUDE pageswap.inc

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

Extrn	GetStatus:near
Extrn	GetPageFrameAddress:near
Extrn	GetUnallocatedPageCount:near
Extrn	AllocatePages:near
Extrn	MapHandlePage:near
Extrn	DeallocatePages:near
Extrn	GetEMMVersion:near
Extrn	SavePageMap:near
Extrn	RestorePageMap:near
Extrn	GetPageMappingRegisterIOArray:near
Extrn	GetLogicalToPhysicalPageTrans:near
Extrn	GetEMMHandleCount:near
Extrn	GetEMMHandlePages:near
Extrn	GetAllEMMHandlePages:near
Extrn	GetSetPageMap:near
Extrn	GetSetPartial:near
Extrn	MapHandleArray:near
Extrn	ReallocatePages:near
Extrn	GetSetHandleAttribute:near
Extrn	GetSetHandleName:near
Extrn	GetHandleDirectory:near
Extrn	AlterMapAndJump:near
Extrn	AlterMapAndCall:near
Extrn	MoveExchangeMemory:near
Extrn	GetMappablePAddrArray:near
Extrn	GetInformation:near
Extrn	AllocateRawPages:near
Extrn	AlternateMapRegisterSet:near
Extrn	PrepareForWarmBoot:near
Extrn	OSDisable:near
Extrn	AlterMapAndCallCallRet:near
Extrn	V86MMGR_XMS_Call:near
Extrn	EMMInvFuncErr:near
Extrn	SetContext:near

VxD_CODE_ENDS


VxD_DATA_SEG

Extrn	VMPagesArr:byte
Extrn	V86_CB_Offset:dword
Extrn	NullEMMHandle:byte
Extrn	XMSCallCSIP:dword
Extrn	EMM_Exit_Err:byte
Extrn	xMS_Imprt_Cnt:dword
Extrn	xMS_Imprt_Ptr:dword
Extrn	UMB_Imprt_Cnt:dword
Extrn	UMB_Imprt_Ptr:dword
Extrn	FreeUMB_Imprt_Cnt:dword
Extrn	FreeUMB_Imprt_Ptr:dword
Extrn	Imprt_Vend_Ptr:dword
Extrn	Imprt_Prod_Ptr:dword
Extrn	V86MMGR_DDB:byte
Extrn	VPagerType:byte
Extrn	GlobalV86MFlags:dword

;
; Ref data values:
;	0 = No EMM driver
;	1 = OLD CEMM MEMM driver which was
;	      disabled by real mode init
;	2 = Unknown EMM driver found
;	Other = Pointer to Import EMM386
;		data structure
;
V86MMGR_RefData equ V86MMGR_DDB.DDB_Reference_Data

ALIGN 4
		public	EMM_MaxSize4k
		public	EMM_4kTotal
		public	AMACRetCSIP
		public	EMM_320FrameForce
		public	End_VM_Page

End_VM_Page		dd	0

Orig_Int67_Vect 	dd	0FFFFFFFFh
EMM_MaxSize4k		dd	0
EMM_4kTotal		dd	0
EMM_320FrameForce	dd	0
AMACRetCSIP		dd	0
OurInt67Addr		dd	0

.erre	FIRST_EMM_FUNC	EQ	40h

V86_Dispatch_Vector label   dword
	dd	offset32 GetStatus			   ; 40h
	dd	offset32 GetPageFrameAddress		   ; 41h
	dd	offset32 GetUnallocatedPageCount	   ; 42h
	dd	offset32 AllocatePages			   ; 43h
	dd	offset32 MapHandlePage			   ; 44h
	dd	offset32 DeallocatePages		   ; 45h
	dd	offset32 GetEMMVersion			   ; 46h
	dd	offset32 SavePageMap			   ; 47h
	dd	offset32 RestorePageMap 		   ; 48h
	dd	offset32 GetPageMappingRegisterIOArray	   ; 49h
	dd	offset32 GetLogicalToPhysicalPageTrans	   ; 4Ah
	dd	offset32 GetEMMHandleCount		   ; 4Bh
	dd	offset32 GetEMMHandlePages		   ; 4Ch
	dd	offset32 GetAllEMMHandlePages		   ; 4Dh
	dd	offset32 GetSetPageMap			   ; 4Eh
	dd	offset32 GetSetPartial			   ; 4Fh
	dd	offset32 MapHandleArray 		   ; 50h
	dd	offset32 ReallocatePages		   ; 51h
	dd	offset32 GetSetHandleAttribute		   ; 52h
	dd	offset32 GetSetHandleName		   ; 53h
	dd	offset32 GetHandleDirectory		   ; 54h
	dd	offset32 AlterMapAndJump		   ; 55h
	dd	offset32 AlterMapAndCall		   ; 56h
	dd	offset32 MoveExchangeMemory		   ; 57h
	dd	offset32 GetMappablePAddrArray		   ; 58h
	dd	offset32 GetInformation 		   ; 59h
	dd	offset32 AllocateRawPages		   ; 5Ah
	dd	offset32 AlternateMapRegisterSet	   ; 5Bh
	dd	offset32 PrepareForWarmBoot		   ; 5Ch
	dd	offset32 OSDisable			   ; 5Dh

NUM_V86_INT67FUNCS  EQU     ($-V86_Dispatch_Vector)/4

.erre	FIRST_EMM_FUNC	EQ	40h

	public	EMM_Global_SYS_VM_Struc,EMM_Global_Context
	public	EMM_Global_PhysPgToPageSTIndex,EMM_Global_LIM320BaseSeg
	public	EMM_Global_Impt_Hand0Bias

I67_Back_Door_CSIP		dd	0
;
; If there is global EMM this will be non-zero and will point to the SYS VM's
;   EMMBaseStructure
;
EMM_Global_SYS_VM_Struc 	dd	0
		public	EMM_Global_Import_Ptr
EMM_Global_Import_Ptr		dd	0

;
; This is the global EMM import handle 0 BIAS value.
;
;   It is 0 when there is no global import
;   Otherwise it is the size delta between the start of "EMM handle 0"
;	and the base VM handle (First_V86_Page).
;
;   This is a signed value.
;
;	POSITIVE -  EMM Handle 0 is Hand0Bias 4K pages LARGER than
;			the VM base handle and starts at page
;			First_V86_Page - Hand0Bias
;
;			LastV86Page
;
;				<- First_V86_Page
;
;				<- Start of EMM handle 0
;
;			000
;
;	NEGATIVE -  EMM Handle 0 is Hand0Bias 4K pages SMALLER than
;			the VM base handle and starts at page
;			First_V86_Page + -(Hand0Bias)
;
;			LastV86Page
;
;				<- Start of EMM handle 0
;
;				<- First_V86_Page
;
;			000
;
;
EMM_Global_Impt_Hand0Bias	dd	0


;
; If there is global EMM these will be filled in with the startup mappable
;   page array (the one imported from EMM386). VMs are initialized with
;   this when created. IT MUST MATCH THE INSTANCE SNAPSHOT STATE!
;
EMM_Global_Context		db	EMM_CONTEXT_SIZE DUP (0)
EMM_Global_PhysPgToPageSTIndex	db	NUM_PAGE_CONTEXTS dup(0FFh)

EMM_Global_LIM320BaseSeg	dw	0

		public	EMM_Reenter_Count
EMM_Reenter_Count		db	0

VxD_DATA_ENDS


VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_IDATA_SEG

Extrn	EMM_Init_Err:byte
Extrn	XMS_Init_Err:byte
Extrn	Unknown_EMM_Err:byte
Extrn	INIIgnoreEMM:byte
Extrn	ININoEMMDrv:byte
Extrn	INIEMMSize:byte
Extrn	INIEMMPF:byte
Extrn	HMAAliasPTPtr:dword

ALIGN 4
XMSInstStruc	InstDataStruc <>

;******************************************************************************
;  Fake Expanded Memory Device Driver - seen by all VMs
;
;******************************************************************************
;
EMMDevHeader	DW	0FFFFh			;Null segment address
		DW	0FFFFh			;Null offset address
		DW	8000h+4000h		;Attribute - Char, IOCTL
EMMStratOff	DW	(offset32 EMMDevStrat - offset32 EMMDevHeader)
EMMIntOff	DW	(offset32 EMMDevInt - offset32 EMMDevHeader)
EMMDevName	DB	"EMMXXXX0"		;Character device name

MEMM_Entry	dw	(offset32 EMMDevELIM - offset32 EMMDevHeader)
DevMEMMsig	db	'MICROSOFT EXPANDED MEMORY MANAGER 386'

EMMDevStrat	proc	far
	nop
	ret
EMMDevStrat	endp

EMMDevInt	proc	far
	nop
	ret
EMMDevInt	endp

EMMDevMapAndCall proc	 far
	db	0FFh,0FFh,0FFh
EMMDevMapAndCall endp


;
;      This deals with
;	idiots who are FAR CALLing the INT 67H vector instead of doing an
;	INT 67h. INT 67H vector points to this.
;
;	Also allows us to deal with INT 67H "hooker" idiots
;
EMMDev67Call	proc	far

	cli			; just in case pushf/call far
EMMDev67BP:
	nop			; Break point goes here
	iretd			; return to caller NOTE THIS IS NOT WRONG!!!!
				;   This segment is USE32, we DO NOT want the
				;   db 66h in front of this
EMMDev67Call	endp

EMMDevELIM	proc	far
	nop
	ret
EMMDevELIM	endp

;
; The following is actually part of the XMS device, but it is convienient to
;   put it here......
;
XMSDevEntry	proc	far
	jmp	short RealXMSEntry
	nop
	nop
	nop
RealXMSEntry:
	nop
XMSDevEntry	endp

EMMInt67Off	EQU	(offset32 EMMDev67Call - offset32 EMMDevHeader)

EMMDevNmOff	EQU	(offset32 EMMDevName - offset32 EMMDevHeader)

EMMInt67BPOff	EQU	(offset32 EMMDev67BP - offset32 EMMDevHeader)

EMMDevMACOff	EQU	(offset32 EMMDevMapAndCall - offset32 EMMDevHeader)

EMMDevXMSEntOff EQU	(offset32 XMSDevEntry - offset32 EMMDevHeader)

EMMDevXMSREntOff EQU	(offset32 RealXMSEntry - offset32 EMMDevHeader)

EMMDevXMSInitSt EQU	(offset32 XMSDevEntry - offset32 EMMDevHeader)

EMMDevXMSInitSz EQU	($ - offset32 XMSDevEntry)

EMMDEVSize	EQU	(((($-OFFSET EMMDevHeader) + 15) / 16) * 16)

EMMDevSeg	dd	0

No_EMM_Install_Flg	db	01h	; This flag has 3 possible states:
					;    1	   default, auto
					;    0	   Install EMM driver
					;    0FFh, Do Not install EMM driver

VxD_IDATA_ENDS


page
;******************************************************************************
;
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_Dev_Crit_Init
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM1 handle
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but Segs EBP,EBX
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_Dev_Crit_Init, PUBLIC

	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
    ;
    ; Allocate the V86 space for the EMS and XMS drivers
    ;
	VMMCall _Allocate_Global_V86_Data_Area,<EMMDEVSize,GVDAParaAlign>
	or	eax,eax
IFDEF DEBUG
	jnz	short EMMIND10
	debug_out "Could not allocate Device header area V86MMGR_EMM_Dev_Crit_Init"
EMMIND10:
ENDIF
	jz	No_EMM_Install
	shr	eax,4			; Seg addr of header
	mov	[EMMDevSeg],eax
    ;
    ; See if there is global emm to do
    ;
	cmp	[V86MMGR_RefData],3
	cmc					; Turn carry around
	jnc	No_EMM_Crit_Init		; No EMM or disabled old
						;    CEMM/MEMM driver or
						;    unknown EMM driver
						; Carry clear if jump

	VMMCall _MapPhysToLinear,<[V86MMGR_RefData],<(SIZE EMM_Import_Data)+8192>,0>

	inc	eax
IFDEF DEBUG
	jnz	short EDCID10
	debug_out "_MapPhysToLinear on IMPORT EMM pointer failed"
EDCID10:
ENDIF
	jz	No_EMM_Install
	dec	eax
	mov	[EMM_Global_Import_Ptr],eax
	testmem [eax.EMM_Import_Flags],(EMM_I_F_FRSAlloced+EMM_I_F_HandHasContext)
IFDEF DEBUG
	jz	short EDCID20
	debug_out "FRS or Saved Handle Context IMPORT EMM"
EDCID20:
ENDIF
	jnz	No_EMM_Install
	lea	edx,[eax.EMM_Import_Cntxt]
	mov	esi,edx
	mov	ecx,IMPCNTXTSZ
LookImp32Lp:
	testmem [esi.Import_Cntxt_Flags],I_Ctxt_F_IsEMM
	jz	short Not32Here
	testmem [esi.Import_Cntxt_Flags],I_Ctxt_F_LIM320
	jz	short Not32Here

	ImpCntxtPtrToSegment esi,edx

	mov	[EMM_Global_LIM320BaseSeg],si
	jmp	short HaveImp32Frame

Not32Here:
	add	esi,SIZE EMM_Import_Context
	loop	LookImp32Lp
HaveImp32Frame:
	mov	esi,[EMM_Global_Import_Ptr]
	lea	esi,[esi.EMM_Import_Cntxt]
	mov	edi,offset32 EMM_Global_Context
	mov	ecx,IMPCNTXTSZ
.erre NUM_PAGE_CONTEXTS EQ IMPCNTXTSZ

	VMMCall _GetFirstV86Page

	push	eax
NextPPg3:
	push	ecx
	push	edi
	testmem [esi.Import_Cntxt_Flags],I_Ctxt_F_IsEMM
	jz	short SetNotEMMPg
	testmem [esi.Import_Cntxt_Flags],I_Ctxt_F_LIM320
	jz	short IsEMMPage
	setflag [edi.PSFlags],PS_F_LIM320
	jmp	short IsEMMPage

SetNotEMMPg:
	setflag [edi.PSFlags],PS_F_NotEMM
	jmp	NotEMMPgx3

IsEMMPage:
	mov	ecx,edi
	mov	edx,offset32 EMM_Global_Context

	PageSTPtrTo4kPageNum ecx,edx

	cmp	ecx,dword ptr [esp+8]		; Below First V86 Page?
	jae	short ValidPg3			; No, is valid (for the moment)
	setflag [edi.PSFlags],PS_F_InvalidPg

	cmp	ecx,[End_VM_Page]
	jb	CheckLowEMMMap
	jmp	MakePhysPgEntry

ValidPg3:
	mov	al,[esi.Import_Cntxt_Hand]
	or	al,al
	jz	short ChkNulSwtch
SetHand:
	mov	[edi.EMMHandleMapped],al
	mov	[edi.Handle4kMapCnt],4
	cmp	al,0FFh
	je	short SetNulMap
	movzx	eax,[esi.Import_Cntxt_LPag]
	shl	eax,2				; 4 4k Pages in a 16K page
	mov	[edi.HandMap4kOffset],ax
	setflag [edi.PSFlags],PS_F_GlblHndMapped
	jmp	short SkipbaseHnds

SetNulMap:
	setflag [edi.PSFlags],PS_F_NullPgMapped
	mov	[edi.HandMap4kOffset],0
	jmp	short SkipbaseHnds

ChkNulSwtch:
	cmp	ecx,[End_VM_Page]
	jb	short SkipbaseHnds
	mov	al,0FFh 			; Handle 0 mapped above Lastv86Page + 1
	jmp	short SetHand			;  gets changed to NUL page

SkipbaseHnds:
	mov	edi,ecx
	cmp	ecx,[End_VM_Page]
	jb	short CheckLowEMMMap

	VMMCall _Assign_Device_V86_Pages,<edi,4,0,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short EMMCID10
	debug_out "Could not assign 4 imported EMM context pages starting at #edi"
EMMCID10:
ENDIF
	jz	No_EMM_Install

	GlobalPageToVMPPtr edi,eax

	mov	ecx,4				; 4 4k pages in a 16K page
	mov	eax,V86_EMMInUse + V86_Include + V86_V86Owned
SetEMMInuseLp:
	or	[edi.V86_Flags],ax
	add	edi,SIZE VM_Page_Struc
	loop	SetEMMInuseLp
	jmp	short MakePhysPgEntry

CheckLowEMMMap:
	cmp	[esi.Import_Cntxt_Hand],0
	je	short MakePhysPgEntry
	cmp	[esi.Import_Cntxt_Hand],0FFh
IFDEF DEBUG
	je	short EMMCID15
	debug_out "Non handle 0 or 0FFh mapped below LastV86Page + 1"
EMMCID15:
ENDIF
	jne	No_EMM_Install
MakePhysPgEntry:
	movzx	eax,[esi.Import_Cntxt_PPag]
	lea	edx,[EMM_Global_PhysPgToPageSTIndex][eax]
	pop	eax
	push	eax
	mov	ecx,offset32 EMM_Global_Context

	PageSTPtrToPageStIndx eax,ecx

	mov	byte ptr [edx],al
NotEMMPgx3:
	pop	edi
	pop	ecx
	add	edi,SIZE EMM_PageStruc
	add	esi,SIZE EMM_Import_Context
	dec	ecx
	jnz	NextPPg3
	pop	eax			; Discard saved First_V86_Page

	Assert_VM_Handle ebx

	mov	esi,[V86_CB_Offset]

	VMMCall _HeapAllocate,<<SIZE EMMBaseStructure>,HeapZeroInit>

	or	eax,eax
	jz	No_EMM_Install
	mov	[ebx.esi.V86_CB_EMSBaseStrucHnd],eax
	mov	[EMM_Global_SYS_VM_Struc],eax
    ;
    ; Initialize the PhysPgToPageSTIndex array and the current context from
    ;	the global ones
    ;
	lea	edi,[eax.PhysPgToPageSTIndex]
	mov	esi,offset32 EMM_Global_PhysPgToPageSTIndex
	mov	ecx,NUM_PAGE_CONTEXTS/4
.errnz	NUM_PAGE_CONTEXTS AND 0003
	cld
	rep	movsd
	lea	edi,[eax.CurContext]
	mov	esi,offset32 EMM_Global_Context
	mov	ecx,EMM_CONTEXT_SIZE/4
.errnz	EMM_CONTEXT_SIZE AND 0003
	cld
	rep	movsd
	mov	edi,eax
	mov	ax,[EMM_Global_LIM320BaseSeg]
	mov	[edi.LIM320BaseSeg],ax
	mov	eax,[EMM_Global_Import_Ptr]
	mov	eax,[eax.EMM_Import_OSKey]
	mov	[edi.OSKey],eax
	lea	edx,[edi.CurContext]	; Just start at page 0
	mov	ecx,NUM_PAGE_CONTEXTS
	xor	eax,eax
NextPPg:
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short NotEMMPgx
	inc	eax
NotEMMPgx:
	add	edx,SIZE EMM_PageStruc
	loop	NextPPg
	mov	[edi.EMMUserConTxtCnt],al
    ;
    ; See if there are no EMM pages in the context (NUL import)
    ;	in this case set EMM_MaxSize4k to 0 to effectively
    ;	turn the driver off.
    ;
	or	eax,eax
	jnz	short IsImprtEMM
	trace_out "EMM import is NUL, no EMM mappable pages"
	setflag [GlobalV86MFlags],EMM_Nul_Import
IsImprtEMM:
.erre (SIZE USER_EMM_PageStruc) EQ 3
	mov	esi,eax
	shl	eax,1
	add	eax,esi 	; Size in bytes to save this.....
	add	eax,4		; Plus signature header
	mov	[edi.EMMUserConTxtSz],ax
    ;
    ; Validate that this size is compatible with EMM386
    ;
	testmem [GlobalV86MFlags],EMM_Nul_Import
	jnz	short SkipValidate
	mov	esi,[EMM_Global_Import_Ptr]
	or	ah,ah
IFDEF DEBUG
	jz	short EMMCID20
	debug_out "Save array size not compatible with imported EMM size 1"
EMMCID20:
ENDIF
	jnz	No_EMM_Install
	cmp	al,[esi.EMM_Import_CntxtSz]
IFDEF DEBUG
	jbe	short EMMCID30
	debug_out "Save array size not compatible with imported EMM size 2"
EMMCID30:
ENDIF
	ja	No_EMM_Install
SkipValidate:
    ;
    ; Allocate the EMM_HandleHead structure for handle 0
    ;
	VMMCall _HeapAllocate,<<SIZE EMM_HandleHead>,HeapZeroInit>

	or	eax,eax
	jz	No_EMM_Install
	mov	[edi.EMMHandleTable],eax	; Handle zero, base handle
	mov	[eax.W386MemHand],0FFFFFFFFh
	mov	[eax.W386MemHandLaddr],0FFFFFFFFh
;;	  mov	  [eax.HandSize4k],0
;;	  mov	  [eax.EMM_HandNum],0
	mov	[eax.HandFlgs],HF_IsBaseHand + HF_IsZeroLength
    ;
    ; Allocate the EMM_HandleHead structure for all of the global handles
    ;
	mov	esi,[EMM_Global_Import_Ptr]
	lea	esi,[esi.EMM_Import_UMB_Cnt]
	cld
	lodsb
	movzx	eax,al
	mov	[UMB_Imprt_Cnt],eax
	mov	[UMB_Imprt_Ptr],esi
	mov	ecx,SIZE XMS_Import_UMB_Map
	mul	ecx
	add	esi,eax
	cld
	lodsb
	movzx	ecx,al
	or	ecx,ecx
	jz	EMMImpHandDone
HandleLoop:
	push	ecx
	cmp	[esi.ImportHandleNum],0 	; Handle 0?
	je	SkipThisImpHandle		; Yes, skip it.
	testmem [esi.ImportHandleFlags],HF_Imp_Unused ; Handle here?
	jnz	SkipThisImpHandle		; No, skip it.
    ;
    ; ESI -> EMM_Handle struc from EMM 386
    ; EDI -> SYS VM EMM base structure
    ;
	cmp	[esi.ImportHandleNum],VM_HANDLE_CNT
IFDEF DEBUG
	jb	short EMMID10
	mov	dl,[esi.ImportHandleNum]
	debug_out "Import handle #DL is out of range"
EMMID10:
ENDIF
	jae	No_EMM_Install
	movzx	ecx,[esi.ImportNumLogPages]
	xor	eax,eax 		; Cause Phys addr of 0 length handle to
					;   be 0FFFFFFFFh
	jecxz	NoHandle
	shl	ecx,2			; 4 4k pages in a 16k page
	cmp	ecx,MAX_HANDLE_SIZE_4kPGS
IFDEF DEBUG
	jbe	short EMMID20
	mov	dl,[esi.ImportHandleNum]
	debug_out "Import handle #DL is to large, #ECX 4k pages"
EMMID20:
ENDIF
	ja	No_EMM_Install
	push	ecx
	shl	ecx,2			; 4 bytes per PTE
	mov	eax,[esi.ImportPhysPtrToPTEs]

	VMMCall _MapPhysToLinear,<eax,ecx,0>

	pop	ecx
	inc	eax
IFDEF DEBUG
	jnz	short EMMID30
	mov	dl,[esi.ImportHandleNum]
	debug_out "Cannot address PTE for Import handle #DL"
EMMID30:
ENDIF
	jz	No_EMM_Install
NoHandle:
	dec	eax
	mov	edx,eax
    ;
    ; Allocate the handle head structure
    ;
	push	edx
	push	ecx

	VMMCall _HeapAllocate,<<SIZE EMM_HandleHead>,HeapZeroInit>

	pop	ecx
	pop	edx
	or	eax,eax
IFDEF DEBUG
	jnz	short EMMID40
	debug_out "Could not alloc handle head struc for Import handle #EDX"
EMMID40:
ENDIF
	jz	No_EMM_Install
	push	edx
	movzx	edx,[esi.ImportHandleNum]
	mov	[edi.EMMHandleTable][edx*4],eax
	mov	[eax.EMM_HandNum],dl
	pop	edx
IFDEF DEBUG
	mov	[eax.W386MemHandLaddr],0FFFFFFFFh
	mov	[eax.W386GlbHandPtr],0FFFFFFFFh
ENDIF
	mov	[eax.HandSize4k],ecx
	setflag [eax.HandFlgs],HF_IsGlobal
	or	ecx,ecx
	jnz	short NotZrHnd
	setflag [eax.HandFlgs],HF_IsZeroLength
NotZrHnd:
	testmem [esi.ImportHandleFlags],HF_Imp_HasName
	jz	short NoHName
	push	ecx
	push	esi
	push	edi
	setflag [eax.HandFlgs],HF_HasName
	lea	edi,[eax.HandName]
	lea	esi,[esi.ImportHandleName]
	mov	ecx,8
	cld
	rep	movsb
	pop	edi
	pop	esi
	pop	ecx
NoHName:
	or	ecx,ecx
	jz	ZeroLenImpHand
    ;
    ; figure how how large the EMM_GlblHandle array needs to be
    ;
	push	edi
	push	esi
	push	edx
	push	eax
	push	ecx
	mov	esi,edx
	xor	edx,edx
	xor	edi,edi
	dec	edi		; Make sure cmp of first page# is not equal
ImpHandPgLpCnt:
	cld
	lodsd
	testreg eax,P_PRES
IFDEF DEBUG
	jnz	short EMMID50
	debug_out "Page #ESI-4 of import EMM handle #EAX not present"
EMMID50:
ENDIF
	jz	No_EMM_Install
	shr	eax,12
	cmp	eax,edi
	je	short PgIsContig
	inc	edx
PgIsContig:
	mov	edi,eax
	inc	edi
	loop	ImpHandPgLpCnt
    ;
    ; EDX is number of EMM_GlblReg structures
    ;
	push	edx
    ;
    ; Alloc the EMM_GlblHandle array
    ;
.erre (SIZE EMM_GlblReg) EQ 4
	shl	edx,2
	add	edx,EMM_GlblArray	; Size of array in bytes

	VMMCall _HeapAllocate,<edx,HeapZeroInit>

	pop	edx
	or	eax,eax
IFDEF DEBUG
	jnz	short EMMID60
	debug_out "Could not allocate EMM_GlblReg array"
EMMID60:
ENDIF
	jz	No_EMM_Install
	pop	ecx
	pop	edi
	mov	[edi.W386GlbHandPtr],eax
	pop	esi
	mov	edi,eax
    ;
    ; Init the EMM_GlblHandle array
    ;
	mov	[edi.EMM_GlblNumEnts],dx
	lea	edi,[edi.EMM_GlblArray]
	mov	edx,dword ptr [esi]
	shr	edx,12
	mov	[edi.EMM_GlbPhysPg],dx
ImpHandPgLp:
	cld
	lodsd
	shr	eax,12
	cmp	eax,edx
	je	short PgIsContig2
    ;
    ; Pre-load Phys linear region for this part of handle
    ;
	pushad
	movzx	eax,[edi.EMM_GlbPhysPg]
	shl	eax,12				; Phys pg # to Phys pg Addr
	movzx	ecx,[edi.EMM_Glbln4kPgs]
	shl	ecx,12				; Size in pages to size in bytes

	VMMCall _MapPhysToLinear,<eax,ecx,0>

	inc	eax
	popad
IFDEF DEBUG
	jnz	short IMD10
	debug_out "Could not pre-load physlinear (1) for imported EMM handle"
IMD10:
ENDIF
	jz	No_EMM_Install
	add	edi,SIZE EMM_GlblReg
	mov	[edi.EMM_GlbPhysPg],ax
	mov	edx,eax
PgIsContig2:
	inc	[edi.EMM_Glbln4kPgs]
	inc	edx
	loop	ImpHandPgLp
    ;
    ; Pre-load Phys linear region for last global region
    ;
	movzx	eax,[edi.EMM_GlbPhysPg]
	shl	eax,12				; Phys pg # to Phys pg Addr
	movzx	ecx,[edi.EMM_Glbln4kPgs]
	shl	ecx,12				; Size in pages to size in bytes

	VMMCall _MapPhysToLinear,<eax,ecx,0>

	inc	eax
IFDEF DEBUG
	jnz	short IMD20
	debug_out "Could not pre-load physlinear (2) for imported EMM handle"
IMD20:
ENDIF
	jz	No_EMM_Install
	pop	esi
	pop	edi
ZeroLenImpHand:
SkipThisImpHandle:
	pop	ecx
	add	esi,SIZE EMM_Import_Handle
	dec	ecx
	jnz	HandleLoop
EMMImpHandDone:
	mov	eax,[EMM_Global_Import_Ptr]
	cmp	[eax.EMM_Import_Version],010Ah
	jb	NoImpExt
	cld
	lodsd
	mov	[I67_Back_Door_CSIP],eax
	cld
	lodsd
	mov	[HMAAliasPTPtr],eax
	cld
	lodsb
	movzx	ecx,al
	jecxz	short NoFreeReg
AddFreeReg:
	mov	edx,[esi.Import_Free_Start]
	mov	eax,[esi.Import_Free_Cnt]
	or	eax,eax
IFDEF DEBUG
	jnz	short EIMD20
	debug_out "Free Region at #ESI is zero length V86MMGR_EMM_Dev_Crit_Init"
EIMD20:
ENDIF
	jz	short SkipFReg
	push	ecx

	VMMCall _AddFreePhysPage,<edx,eax,0>

	pop	ecx
SkipFReg:
	add	esi,SIZE EMM_Import_FreeReg
	loop	AddFreeReg
NoFreeReg:
	cld
	lodsb
	movzx	eax,al
	mov	[xMS_Imprt_Cnt],eax
	mov	[xMS_Imprt_Ptr],esi
	mov	ecx,SIZE EMM_Import_xMSHnd
	mul	ecx
	add	esi,eax
	cld
	lodsb
	movzx	eax,al
	mov	[FreeUMB_Imprt_Cnt],eax
	mov	[FreeUMB_Imprt_Ptr],esi
	mov	ecx,SIZE EMM_Import_FreeUMB
	mul	ecx
	add	esi,eax
	mov	eax,[EMM_Global_Import_Ptr]
	cmp	[eax.EMM_Import_Version],010Bh
	jb	short NoImpExt
	mov	[Imprt_Vend_Ptr],esi
	lea	esi,[esi.IDSTRNGLEN]
	mov	[Imprt_Prod_Ptr],esi
;;;;	    lea     esi,[esi.IDSTRNGLEN]
NoImpExt:
    ;
    ; Turn on the driver
    ;
	push	edi
	call	V86MMGR_EMM_Dev_Common_Init
	pop	edi
	jc	No_EMM_Install
    ;
    ; Set the global mapping for pages above LastV86Page + 1 in the SYS VM
    ;	(SetContext only does >= LastV86Page + 1 because EMM_BSF_AllowEMMBA0
    ;	is not set yet)
    ;
	Assert_VM_Handle ebx

	testmem [GlobalV86MFlags],EMM_Nul_Import
	clc
	jnz	short No_EMM_Crit_Init
	lea	eax,[edi.CurContext]
	mov	ecx,80000001h		; Whole context, from current context
	call	SetContext
	jc	No_EMM_Install
No_EMM_Crit_Init:
	ret

EndProc V86MMGR_EMM_Dev_Crit_Init


;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_Dev_Common_Init
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM1 handle
;
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but Segs EBP,EBX
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_Dev_Common_Init


	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax

	VMMCall _GetNulPageHandle

	mov	[NullEMMHandle.W386MemHand],eax

	VMMCall _PageGetSizeAddr,<eax,0>

	mov	[NullEMMHandle.W386MemHandLaddr],edx
	mov	[NullEMMHandle.HandSize4k],0FFFFFFFFh
	mov	[NullEMMHandle.HandFlgs],HF_IsNullHand
	mov	[NullEMMHandle.EMM_HandNum],0FFh
    ;
    ; If EMM type is unknown, see if we should ignore it
    ;
	cmp	[V86MMGR_RefData],2
	jne	short No_EMM_Ignore
	mov	edi,offset32 INIIgnoreEMM
	xor	esi, esi
	xor	eax,eax 			; Default value is FALSE
	VMMCall Get_Profile_Boolean
	cmp	al,TRUE
	je	short No_EMM_Ignore

	FATAL_ERROR <offset32 Unknown_EMM_Err>

No_EMM_Ignore:
    ;
    ; If nul import, set EMM size to 0
    ;
	xor	eax,eax
	testmem [GlobalV86MFlags],EMM_Nul_Import
	jnz	short SetEMMSize
	mov	edi,offset32 INIEMMSize
	xor	esi, esi
	mov	eax,0FFFFh			; Default value is 65,535
	VMMCall Get_Profile_Decimal_Int
	movzx	eax,ax				; Discard high 16 bits
	add	eax,3				; Size in K
	shr	eax,2				; To size in 4k pages
    ;
    ; If we Imported EMM stuff, EMMSIZE = 0 is not allowed
    ;
	cmp	[V86MMGR_RefData],2
	jbe	short SetEMMSize
	or	eax,eax
	jnz	short SetEMMSize
	mov	eax,16				; Set size small, but not zero
SetEMMSize:
	mov	[EMM_MaxSize4k],eax
	cmp	[V86MMGR_RefData],2
	ja	short NoForce			; Can't force page frame if
						;  there is global import
	mov	edi,offset32 INIEMMPF
	xor	esi, esi
	xor	eax,eax 			; Default value is 0
	VMMCall Get_Profile_Hex_Int
	or	eax,eax
	jz	short NoForce
	add	eax,03FFh			; Round up to next 16k boundary
	and	eax,0FFFFFC00h
    ;
    ; NOTE that we DO NOT allow a page frame force below A000 even if
    ;	LastV86Page is < A0. This is because EMM apps may get TOTALLY confused
    ;	by a page frame below A000.
    ;
	cmp	eax,0A000h
	jb	short NoForce
	cmp	eax,0F000h
	ja	short NoForce
	mov	[EMM_320FrameForce],eax
NoForce:
	mov	edi,offset32 ININoEMMDrv
	xor	esi, esi
	movzx	eax,[No_EMM_Install_Flg]
	VMMCall Get_Profile_Boolean
	mov	[No_EMM_Install_Flg],al
IFDEF DEBUG
	cmp	al,0FFh
	jne	short EMMD20
	trace_out "NOEMMDRIVER = YES V86MMGR_EMM_Dev_Init"
EMMD20:
ENDIF
HaveEMM:
    ;
    ; Now install our INT 67h EMM and XMS device header
    ;
	mov	edi,[EMMDevSeg]
	shl	edi,4
	push	edi

	Assert_VM_Handle ebx

	add	edi, [ebx.CB_High_Linear]
	mov	esi,offset32 EMMDevHeader
	mov	ecx,EMMDEVSize
	cld
	rep	movsb			; Copy the header down to V86 land
	pop	edi
    ;
    ; Install the EMM device (it is global) if specified, and we do not have
    ;	any UMBs. If we have UMBs, we need to wait till later to do this
    ;	because part of the device list may be in UMBs.
    ;
    ;	Also, we may later on turn off the EMM driver by changing its device
    ;	name.
    ;
	cmp	[No_EMM_Install_Flg],0FFh
	je	NoEMM1
	cmp	[UMB_Imprt_Cnt],0
	jne	short SkipDevLink
	push	ebx
	xor	ebx,ebx 		; Global device
	mov	eax,edi

	VxDCall DOSMGR_Add_Device

	pop	ebx
IFDEF DEBUG
	jnc	short EMMIND20
	debug_out "Could not add Device V86MMGR_EMM_Dev_Init"
EMMIND20:
ENDIF
	jc	No_EMM_Install
SkipDevLink:
    ;
    ; NOTE: The following V86 break points do not need to be de-installed
    ;	at Sys_Critical_Exit since they live in the device header we
    ;	are installing which disappears when WIN386 Exits.
    ;
	mov	eax,[EMMDevSeg]
	shl	eax,16
	mov	ax,[EMMStratOff]
	mov	esi,offset32 EMMDevStratHandler
	xor	edx,edx 		; No ref data
	VMMcall Install_V86_Break_Point
	jc	No_EMM_Install
	mov	ax,[EMMIntOff]
	mov	esi,offset32 EMMDevIntHandler
	VMMcall Install_V86_Break_Point
	jc	short No_EMM_Install
	mov	ax,[MEMM_Entry]
	mov	esi,offset32 EMMDevMEMMHandler
	VMMcall Install_V86_Break_Point
	jc	short No_EMM_Install
	mov	ax,EMMDevMACOff
	mov	[AMACRetCSIP],eax
	mov	esi,offset32 AlterMapAndCallCallRet
	VMMcall Install_V86_Break_Point
	jc	short No_EMM_Install
	mov	ax,EMMInt67BPOff
	mov	esi,offset32 V86MMGR_EMM_67_Call
	VMMcall Install_V86_Break_Point
	jc	short No_EMM_Install
	mov	eax, 67h
	mov	esi, offset32 V86_Soft_Int_67

	VMMcall Hook_V86_Int_Chain

	Assert_VM_Handle ebx

	mov	edi,[ebx.CB_High_Linear]
	mov	eax,dword ptr [edi+(67h * 4)]	; get original INT 67h vector
	mov	[Orig_Int67_Vect],eax		; Save it
	mov	eax,[EMMDevSeg]
	shl	eax,16
	mov	ax,EMMInt67Off
	mov	[OurInt67Addr],eax
	mov	dword ptr [edi+(67h * 4)],eax	; Set our vector
NoEMM1:
	clc
	ret

No_EMM_Install:

	FATAL_ERROR <offset32 EMM_Init_Err>

EndProc V86MMGR_EMM_Dev_Common_Init

;*****************************************************************************
;
; V86MMGR_EMM_SetBackDoorHook - Sets the back door hook if imported
;
; NOTE that the back door hook address is set as part of EMM_Dev_Crit_Init
;   but we need to set the break point up in a separate routine because
;   we need to wait till after XMS_Dev_Crit_Init as the address may be
;   in an imported UMB.
;
; NOTE that we also may install the device at this time. This is because
;   part of the device list may also be in a UMB.
;
;   ENTRY:
;	EBX = VM1 handle
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but Segs EBP,EBX
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_SetBackDoorHook, public

    ;
    ; This break point DOES need to be removed since it is in the LIMulator
    ;	code.
    ;
	mov	eax,[I67_Back_Door_CSIP]
	or	eax,eax
	jz	short NoEMM2
	mov	esi,offset32 V86MMGR_EMM_Back_Door
	xor	edx,edx 		; No ref data
	VMMcall Install_V86_Break_Point
	jc	short No_EMM_Install
NoEMM2:
	cmp	[No_EMM_Install_Flg],0FFh
	je	short SkipDevLink2	; Carry clear if jump
	cmp	[UMB_Imprt_Cnt],0	; Did we skip this because of UMBs?
	je	short SkipDevLink2	; No, carry clear if jump
	mov	eax,[EMMDevSeg]
	shl	eax,4			; Addr of device
	or	eax,eax 		; Set?
	jz	short SkipDevLink2	; No, carry clear if jump
	push	ebx
	xor	ebx,ebx 		; Global device

	VxDCall DOSMGR_Add_Device

	pop	ebx
IFDEF DEBUG
	jnc	short EMMIND202
	debug_out "Could not add Device V86MMGR_EMM_SetBackDoorHook"
EMMIND202:
ENDIF
	jc	short No_EMM_Install
SkipDevLink2:
	ret

EndProc V86MMGR_EMM_SetBackDoorHook

;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_CheckDisableDriver
;
;   DESCRIPTION:
;	Check to see if we should "turn off" the EMM driver because there
;	is no room for a LIM 3.20 page frame. This is called at Init_Complete
;	time after everyone has had a chance to grab pages.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	All but Segs EBP,EBX
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_CheckDisableDriver, PUBLIC

	cmp	[No_EMM_Install_Flg], 1 	; Only if in auto mode
	jne	CDEDone
	cmp	[EMM_Global_SYS_VM_Struc],0
	je	short CDECheck320Page
    ;
    ; Have a global Import, if EMM import is NUL, disable driver
    ;
	testmem [GlobalV86MFlags],EMM_Nul_Import
	jnz	CDEDisable
    ;
    ; Have a global Import, EMM import is not NUL, leave driver on
    ;
	jmp	CDEDone

    ;
    ; No Import, check for 3.20 frame
    ;
CDECheck320Page:
	cmp	[EMM_320FrameForce],0	; Frame forced?
	jne	CDEDone 		; Yes, don't disable driver
    ;
    ; Check from the greater of LastV86Page and A0h for 16 contiguous
    ;	unused pages.
    ;
	VMMCall _GetLastV86Page

	inc	eax
	add	eax,3			; Round up to 16k boundary
	and	eax,0FFFFFFFCh
	cmp	eax,0A0h
	jae	short CDEUseLast
	mov	eax,0A0h
CDEUseLast:
	mov	ecx,100h
	sub	ecx,eax 		; Look at this many pages
	jbe	short CDEDisable
	sub	esp,9*4
	mov	esi,esp
	push	eax
	push	ecx
	xor	eax,eax

	VMMCall _Get_Device_V86_Pages_Array,<eax,esi,eax>

	pop	ecx
	pop	eax

	GlobalPageToVMPPtr eax

	xor	edx,edx 		; No start found yet
CDE320Scan:
	testmem [eax.V86_Flags],V86_Include
	jnz	short More3201a
	testmem [eax.V86_Flags],(V86_ROMPage+V86_RAMPage+V86_BaseMem+V86_Exclude+V86_GlobalPg+V86_XMSInUse+V86_MapperInUse+V86_WrapPage)
	jnz	short Kill3201a
	push	eax
	push	edx
	sub	eax,offset32 VMPagesArr
.erre	(SIZE VM_Page_Struc) EQ 2
	shr	eax,1			; /2
	mov	edx,eax
	shr	eax,5			; Dword index for first bit
	and	edx,00001Fh		; Bit index of first bit
	bt	dword ptr [esi][eax*4],edx
	pop	edx
	pop	eax
	jc	short Kill3201a
More3201a:
	or	edx,edx
	jnz	short CDEChkFrm
	mov	edx,eax
	sub	edx,offset32 VMPagesArr
.erre	(SIZE VM_Page_Struc) EQ 2
	shr	edx,1			; /2
	testreg edx,00000000000000000000000000000011B	; 16K aligned?
	jnz	short Kill3201a 	; No
	xor	ebx,ebx
CDEChkFrm:
	inc	ebx
	cmp	ebx,16
	jb	short CDENxtPg
	add	esp,9*4
	jmp	short CDEDone		; Have region for page frame

Kill3201a:
	xor	edx,edx 		; No start
CDENxtPg:
	add	eax,SIZE VM_Page_Struc
	loop	CDE320Scan
	add	esp,9*4
CDEDisable:
	mov	eax,[EMMDevSeg]
	or	eax,eax 		; Set?
	jz	short CDEDone		; No, ODD????
	shl	eax,4
	add	eax,EMMDevNmOff
	mov	byte ptr [eax],'&'	; Change the E to an &
	setflag [GlobalV86MFlags],EMMDrvDis
CDEDone:
	ret

EndProc V86MMGR_EMM_CheckDisableDriver

;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_Dev_Init
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM1 handle
;	EBP -> VM1 client Frame
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but Segs EBP,EBX
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_Dev_Init, PUBLIC

	cmp	[V86MMGR_RefData],2
	ja	short EMMAlreadyInited
	call	V86MMGR_EMM_Dev_Common_Init
EMMAlreadyInited:
    ;
    ; Install the XMS device
    ;
	mov	eax,[EMMDevSeg]
	shl	eax,16
	mov	ax,EMMDevXMSEntOff
	mov	[XMSCallCSIP],eax
	mov	ax,EMMDevXMSREntOff
	mov	esi,offset32 V86MMGR_XMS_Call
	VMMcall Install_V86_Break_Point
	jc	short XMS_Fatal
	shr	eax,16			; Recover Segment
	shl	eax,4			; Convert to linear address
	add	eax,EMMDevXMSInitSt

	mov	[XMSInstStruc.InstLinAddr],eax
	mov	[XMSInstStruc.InstSize],EMMDevXMSInitSz
	mov	[XMSInstStruc.InstType],ALWAYS_Field

	VMMCall _AddInstanceItem,<<offset32 XMSInstStruc>,0>

	or	eax,eax
	jnz	short XMSOK
XMS_Fatal:
	FATAL_ERROR <offset32 XMS_Init_Err>

XMSOK:
    ;
    ; Install the PM INT 67 hook...
    ;
	cmp	[No_EMM_Install_Flg],TRUE
	je	short EMMDIDoneOK
	mov	esi, offset32 PM_Soft_Int_67
	VMMcall Allocate_PM_Call_Back
	mov	ecx, eax
	movzx	edx, cx
	shr	ecx, 10h
	mov	eax, 67h
	VMMcall Set_PM_Int_Vector

EMMDIDoneOK:
	clc
EMMDIDone:
	ret

EndProc V86MMGR_EMM_Dev_Init

VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_DeInstall
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear
;
;   USES:
;	All but segs
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_DeInstall, PUBLIC

	bts	[GlobalV86MFlags],EMM_Exit_SemBit
	jc	NoGlobalEMM2

	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
	mov	eax,[Orig_Int67_Vect]
	inc	eax
	jz	short EMMDInDone
	dec	eax
	Begin_Touch_1st_Meg
	mov	dword ptr ds:[67h * 4],eax	; restore original INT 67h vector
	End_Touch_1st_Meg
EMMDInDone:
	cmp	[EMM_Global_SYS_VM_Struc],0
	je	NoGlobalEMM1
	testmem [GlobalV86MFlags],EMM_Nul_Import
	jnz	NoGlobalEMM1
	mov	edi,[EMM_Global_SYS_VM_Struc]
    ;
    ; Validate proper exit conditions in SYS VM
    ;
    ;	o Handle zero or NUL handle mapped in all pages below LastV86Page + 1
    ;
    ;	o Only global handles, handle 0, or the null handle mapped in pages
    ;	    above LastV86Page
    ;
    ;	o No fast register sets (other than 0) allocated
    ;
    ;	o No DMA register sets allocated (don't have to check this since
    ;	    we do not support DMA register sets)
    ;
    ;	o OS/E key not changed
    ;
	mov	esi,edi
	lea	edi,[edi.FRSArray]
	mov	ecx,FRS_COUNT-1
	xor	eax,eax
	cld
	repe	scasd
IFDEF DEBUG
	je	short EMMDID05
	debug_out "FRS at EDI-4 allocated V86MMGR_EMM_DeInstall"
EMMDID05:
ENDIF
	jne	EMMDeInstFatal
	mov	edi,esi
	mov	eax,[edi.OSKey]
	mov	esi,[EMM_Global_Import_Ptr]
	cmp	eax,[esi.EMM_Import_OSKey]
IFDEF DEBUG
	je	short EMMDID07
	debug_out "OSKey changed V86MMGR_EMM_DeInstall"
EMMDID07:
ENDIF
	jne	EMMDeInstFatal
	lea	esi,[edi.CurContext]
	mov	ebx,esi
	mov	ecx,NUM_PAGE_CONTEXTS
ChkMapLp:
	testmem [esi.PSFlags],(PS_F_NotEMM+PS_F_InvalidPg)
	jnz	DEBFAR SkipCntxtPg
	mov	eax,esi

	PageSTPtrTo4kPageNum eax,ebx

	cmp	eax,[End_VM_Page]
	jae	short CheckHighMap
CheckLowMap:
	cmp	[esi.EMMHandleMapped],0
	je	DEBFAR SkipCntxtPg
	cmp	[esi.EMMHandleMapped],0FFh
IFDEF DEBUG
	je	short EMMDID10
	debug_out "Page #eax EMM mapped not Nul or 0 V86MMGR_EMM_DeInstall"
EMMDID10:
ENDIF
	jne	DEBFAR EMMDeInstFatal
	jmp	DEBFAR SkipCntxtPg

CheckHighMap:
	movzx	edx,[esi.EMMHandleMapped]
	or	edx,edx
	jz	DEBFAR SkipCntxtPg
	cmp	dl,0FFh
	je	DEBFAR SkipCntxtPg

	Validate_EMMHandle <DEBFAR SkipCntxtPg>

	testmem [edx.HandFlgs],HF_IsGlobal
IFDEF DEBUG
	jnz	short EMMDID20
	debug_out "Page #eax EMM mapped handle #EDX not global V86MMGR_EMM_DeInstall"
EMMDID20:
ENDIF
	jz	DEBFAR EMMDeInstFatal
	push	edi
	mov	edi,[EMM_Global_Import_Ptr]
	lea	edi,[edi.EMM_Import_Cntxt]
	push	ecx
	mov	ecx,eax

	P4kPageNumToImpCntxtPtr ecx,edi

IFDEF DEBUG
	jnc	short EMMDID30
	debug_out "Page not 16K aligned V86MMGR_EMM_DeInstall"
EMMDID30:
ENDIF
	jc     short EMMDeInstFatal

	mov	al,[esi.EMMHandleMapped]
	mov	[ecx.Import_Cntxt_Hand],al
IFDEF DEBUG
	mov	al,[esi.Handle4kMapCnt]
	cmp	al,4
	je	short EMMDID40
	debug_out "Handle4kMapCnt at EMM_P #EDX != 4 V86MMGR_EMM_DeInstall"
EMMDID40:
ENDIF
	movzx	eax,[esi.HandMap4kOffset]
IFDEF DEBUG
	test	al,00000011b
	jz	short EMMDID50
	debug_out "Handle4kOffset at EMM_P #EDX ! div by 4 V86MMGR_EMM_DeInstall"
EMMDID50:
ENDIF
	shr	eax,2
	mov	[ecx.Import_Cntxt_LPag],ax
	pop	ecx
	pop	edi
SkipCntxtPg:
	add	esi,SIZE EMM_PageStruc
	dec	ecx
	jnz	ChkMapLp		; Too far for loop
NoGlobalEMM1:
	mov	eax,[I67_Back_Door_CSIP]
	or	eax,eax
	jz	short NoGlobalEMM2
	VMMcall Remove_V86_Break_Point

NoGlobalEMM2:
	clc
	ret

EMMDeInstFatal:
	FATAL_ERROR <offset32 EMM_Exit_Err>,1


EndProc V86MMGR_EMM_DeInstall

;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_SYS_VM_Init/V86MMGR_EMM_VM_Init
;
;   DESCRIPTION:
;	First_VM_Page is now in its final location. We can now reset the
;	Global and SYS VM EMM page arrays to mark the correct invalid pages.
;	Since the low VM memory now exists we can turn on the
;	EMM_BSF_AllowEMMBA0 bit and set up handle 0 properly
;
;   ENTRY:
;	EBX = SYS VM handle
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but Segs EBP,EBX
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_SYS_VM_Init, PUBLIC

	mov	edi,[EMM_Global_SYS_VM_Struc]
	or	edi,edi
	jz	V86MMGR_EMM_VM_Init
	testmem [GlobalV86MFlags],EMM_Nul_Import
	jnz	short NoValidEmmPgs
    ;
    ; Compute the handle 0 delta
    ;
	lea	edx,[edi.CurContext]	; Just start at page 0
	mov	ecx,NUM_PAGE_CONTEXTS
NextPPg2x:
	testmem [edx.PSFlags],PS_F_NotEMM
	jz	short FirstEMMPg
	add	edx,SIZE EMM_PageStruc
	loop	NextPPg2x
	debug_out "Odd case, Didn't find first imported EMM page V86MMGR_EMM_SYS_VM_Init"
	jmp	short NoValidEmmPgs

    ;
    ; This is the first EMM page in the imported context
    ;
FirstEMMPg:
	lea	ecx,[edi.CurContext]

	PageSTPtrTo4kPageNum edx,ecx

	VMMCall _GetFirstV86Page

	mov	ecx,eax
	and	ecx,00000000000000000000000000000011B	; 16K aligned?
	jz	short NoHead				; Yes
	sub	ecx,4
	neg	ecx
	add	eax,ecx 		; Round up to first 16K boundary
NoHead:
	sub	eax,edx
	mov	[EMM_Global_Impt_Hand0Bias],eax
NoValidEmmPgs:
	mov	esi,offset32 EMM_Global_Context
	lea	edx,[edi.CurContext]	; Just start at page 0
	mov	ecx,NUM_PAGE_CONTEXTS
	xor	eax,eax
NextPPg2:
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short NotEMMPgx2
	testmem [edx.PSFlags],PS_F_InvalidPg
	jnz	short ValidPg
	push	eax
	push	ecx
	push	edx
	mov	ecx,edx
	lea	edx,[edi.CurContext]

	PageSTPtrTo4kPageNum ecx,edx

	VMMCall _GetFirstV86Page

	cmp	ecx,eax
	pop	edx
	pop	ecx
	pop	eax
	jae	short ValidPg
SetInvPage:
	setflag [edx.PSFlags],PS_F_InvalidPg
	setflag [esi.PSFlags],PS_F_InvalidPg
ValidPg:
	inc	eax
NotEMMPgx2:
	add	edx,SIZE EMM_PageStruc
	add	esi,SIZE EMM_PageStruc
	loop	NextPPg2
	mov	[edi.EMMUserConTxtCnt],al
.erre (SIZE USER_EMM_PageStruc) EQ 3
	mov	edx,eax
	shl	eax,1
	add	eax,edx 	; Size in bytes to save this.....
	add	eax,4		; Plus signature header
	mov	[edi.EMMUserConTxtSz],ax

	public	V86MMGR_EMM_VM_Init

V86MMGR_EMM_VM_Init label near

	mov	esi,[V86_CB_Offset]
	mov	edi,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	or	edi,edi
	jz	short EMMSVMIDone
	lea	edx,[ebx.esi.PerVMPagesArr]
	lea	eax,[edi.CurContext]
	mov	ecx,NUM_PAGE_CONTEXTS
MarkEMMInvLp:
	testmem [eax.PSFlags],(PS_F_NotEMM+PS_F_InvalidPg)
	jnz	short SkipCntxtPg2
	testmem [edx.V86_Flags],(V86_XMSInUse+V86_MapperInUse)
	jnz	short MarkInvCntxtPg2
	testmem <[edx.((SIZE VM_Page_Struc)*1)+V86_Flags]>,(V86_XMSInUse+V86_MapperInUse)
	jnz	short MarkInvCntxtPg2
	testmem <[edx.((SIZE VM_Page_Struc)*2)+V86_Flags]>,(V86_XMSInUse+V86_MapperInUse)
	jnz	short MarkInvCntxtPg2
	testmem <[edx.((SIZE VM_Page_Struc)*3)+V86_Flags]>,(V86_XMSInUse+V86_MapperInUse)
	jnz	short MarkInvCntxtPg2
	setflag [edx.V86_Flags],V86_EMMInUse
	setflag <[edx.((SIZE VM_Page_Struc)*1)+V86_Flags]>,V86_EMMInUse
	setflag <[edx.((SIZE VM_Page_Struc)*2)+V86_Flags]>,V86_EMMInUse
	setflag <[edx.((SIZE VM_Page_Struc)*3)+V86_Flags]>,V86_EMMInUse
	jmp	short SkipCntxtPg2

MarkInvCntxtPg2:
	setflag [eax.PSFlags],PS_F_InvalidPg
SkipCntxtPg2:
	add	eax,SIZE EMM_PageStruc
	add	edx,(SIZE VM_Page_Struc) * 4
	loop	MarkEMMInvLp
EMMSVMIDone:
	clc
	ret

EndProc V86MMGR_EMM_SYS_VM_Init

;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_Create_VM
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM handle being created
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but Segs EBP,EBX
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_Create_VM, PUBLIC

	mov	esi,[EMM_Global_SYS_VM_Struc]
	or	esi,esi
	jz	EMMCVMDone			; Carry clear if jump

	Assert_VM_Handle ebx

	mov	edi,[V86_CB_Offset]

	VMMCall _HeapAllocate,<<SIZE EMMBaseStructure>,HeapZeroInit>

	or	eax,eax
	stc
	jz	EMMCVMDone
	mov	[ebx.edi.V86_CB_EMSBaseStrucHnd],eax
    ;
    ; Initialize the PhysPgToPageSTIndex array and the current context from
    ;	the global ones
    ;
	push	esi
	lea	edi,[eax.PhysPgToPageSTIndex]
	mov	esi,offset32 EMM_Global_PhysPgToPageSTIndex
	mov	ecx,NUM_PAGE_CONTEXTS/4
.errnz	NUM_PAGE_CONTEXTS AND 0003
	cld
	rep	movsd
	lea	edi,[eax.CurContext]
	mov	esi,offset32 EMM_Global_Context
	mov	ecx,EMM_CONTEXT_SIZE/4
.errnz	EMM_CONTEXT_SIZE AND 0003
	cld
	rep	movsd
	mov	edi,eax
	mov	ax,[EMM_Global_LIM320BaseSeg]
	mov	[edi.LIM320BaseSeg],ax
	pop	esi
	mov	eax,[esi.OSKey]
	mov	[edi.OSKey],eax
	mov	al,[esi.OSEnabled]
	mov	[edi.OSEnabled],al
	mov	ax,[esi.EMMUserConTxtSz]
	mov	[edi.EMMUserConTxtSz],ax
	mov	al,[esi.EMMUserConTxtCnt]
	mov	[edi.EMMUserConTxtCnt],al
	push	edi
	lea	esi,[esi.EMMHandleTable]
	lea	edi,[edi.EMMHandleTable]
	mov	ecx,VM_HANDLE_CNT
SetGlblHndLp:
	cld
	lodsd
	or	eax,eax
	jz	short NotGblHnd
	testmem [eax.HandFlgs],HF_IsGlobal
	jz	short NotGblHnd
	stosd
	jmp	short GblHndCont

NotGblHnd:
	add	edi,4
GblHndCont:
	loop	SetGlblHndLp
	pop	edi
    ;
    ; Allocate the handle head structure for handle 0 in the new VM
    ;

	VMMCall _HeapAllocate,<<SIZE EMM_HandleHead>,HeapZeroInit>

	or	eax,eax
	jz	short EMMCVMFreeBase
	mov	[edi.EMMHandleTable],eax	; Handle 0
	xor	ecx,ecx
	mov	[eax.W386MemHand],ecx
	mov	[eax.HandSize4k],ecx
	dec	ecx
	mov	[eax.W386MemHandLaddr],ecx
	mov	[eax.HandFlgs],HF_IsZeroLength + HF_IsBaseHand
	lea	eax,[edi.CurContext]
	mov	ecx,80000001h		; Whole context, from current context
	call	SetContext		; Sets or clears carry appropriately
EMMCVMDone:
	ret

EMMCVMFreeBase:
	mov	edi,[V86_CB_Offset]
	xor	eax,eax
	xchg	eax,[ebx.edi.V86_CB_EMSBaseStrucHnd]

	VMMCall _HeapFree,<eax,0>

	stc
	jmp	short EMMCVMDone

EndProc V86MMGR_EMM_Create_VM


;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_VM_Not_Executable
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM Handle
;	ESI = V86_CB_Offset
;
;   EXIT:
;	None
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_VM_Not_Executable, PUBLIC

	pushad

	Assert_VM_Handle ebx

	xor	eax,eax
	mov	[ebx.esi.V86_CB_MinEMSPoolCrSz4k],eax
	mov	[ebx.esi.V86_CB_MinEMSPoolOrSz4k],eax
	xchg	eax,[ebx.esi.V86_CB_MinEMSPoolHand]
	or	eax,eax
	jz	short NoMinPool

	VMMCall _PageFree,<eax,0>

NoMinPool:
	xor	al,al
	xchg	al,[ebx.esi.EMSRentCnt]
	or	al,al
	jz	short NoRentFixup
	mov	ah,[EMM_Reenter_Count]
	cmp	al,ah
	ja	short DoRentAdj
	mov	ah,al
DoRentAdj:
	sub	[EMM_Reenter_Count],ah
NoRentFixup:
	xor	edi,edi
	xchg	edi,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	or	edi,edi
	jz	short VMNoEMM
	mov	ecx,VM_HANDLE_CNT
	lea	esi,[edi.EMMHandleTable]
FHandLP:
	cld
	lodsd
	or	eax,eax
	jz	short NextEMMH
	cmp	ecx,VM_HANDLE_CNT
	jz	short SkipFree		; Do not FREE handle 0....
	testmem [eax.HandFlgs],HF_IsGlobal
	jnz	short NextEMMH		; Do nothing with global handles
	testmem [eax.HandFlgs],HF_IsZeroLength
	jnz	short SkipFree
	push	ecx
	push	eax
	mov	eax,[eax.W386MemHand]

	VMMCall _PageFree,<eax,0>

	pop	eax
	pop	ecx
SkipFree:
	push	ecx

	VMMCall _HeapFree,<eax,0>

	pop	ecx
NextEMMH:
	loop	FHandLP

	mov	ecx,FRS_COUNT-1
	lea	esi,[edi.FRSArray]
FFRSLP:
	cld
	lodsd
	or	eax,eax
	jz	short NextFRSH
	push	ecx

	VMMCall _HeapFree,<eax,0>

	pop	ecx
NextFRSH:
	loop	FFRSLP

	VMMCall _HeapFree,<edi,0>

VMNoEMM:
	popad
	ret

EndProc V86MMGR_EMM_VM_Not_Executable

;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_Suspend_VM
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM Handle being suspended
;
;   EXIT:
;	Carry clear
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_Suspend_VM, PUBLIC

	pushad
	mov	esi,[V86_CB_Offset]
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMMSusDone
	mov	edi,[ebx.esi.V86_CB_MinEMSPoolHand]
	or	edi,edi
	jz	short EMMSusNoMinPool

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>

EMMSusNoMinPool:
	mov	edi,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	or	edi,edi
	jz	short EMMSusDone
	mov	ecx,VM_HANDLE_CNT
	lea	esi,[edi.EMMHandleTable]
UnlHandLP:
	cld
	lodsd
	or	eax,eax
	jz	short UnlNextEMMH
	cmp	ecx,VM_HANDLE_CNT
	jz	short UnlNextEMMH		; Do not muck with handle 0....
	testmem [eax.HandFlgs],(HF_IsZeroLength+HF_IsGlobal)
	jnz	short UnlNextEMMH
	push	ecx

	VMMCall _PageUnlock,<[eax.W386MemHand],[eax.HandSize4k],0,0>

	pop	ecx
UnlNextEMMH:
	loop	UnlHandLP
EMMSusDone:
	popad
	clc
	ret

EndProc V86MMGR_EMM_Suspend_VM

;******************************************************************************
;
;   NAME:
;	V86MMGR_EMM_Resume_VM
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM Handle being resumed
;
;   EXIT:
;	Carry Set
;	    Cannot Resume
;	Carry Clear
;	    OK
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_EMM_Resume_VM, PUBLIC

	pushad
	mov	esi,[V86_CB_Offset]
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	EMMResDone			; Carry clear if jump

	mov	edi,[ebx.esi.V86_CB_MinEMSPoolHand]
	or	edi,edi
	jz	short EMMResNoMinPool

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageLock,<edi,eax,0,0>

	or	eax,eax
	jz	EMMResDoneErr
EMMResNoMinPool:
	mov	edi,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	or	edi,edi
	jz	EMMResDone			; Carry clear if jump
	lea	esi,[edi.EMMHandleTable]
	mov	ecx,VM_HANDLE_CNT
EMMResLockHandles:
	cld
	lodsd
	or	eax,eax
	jz	short EMMResNoHand
	cmp	ecx,VM_HANDLE_CNT
	jz	short EMMResNoHand		; Do not muck with handle 0....
	testmem [eax.HandFlgs],(HF_IsZeroLength+HF_IsGlobal)
	jnz	short EMMResNoHand
	push	ecx

	VMMCall _PageLock,<[eax.W386MemHand],[eax.HandSize4k],0,0>

	pop	ecx
	or	eax,eax
	jz	short EMMResDoneUndoHandles
EMMResNoHand:
	loop	EMMResLockHandles
	clc
	jmp	short EMMResDone

EMMResDoneUndoHandles:
	sub	ecx,VM_HANDLE_CNT
	neg	ecx
	jecxz	EMMResDoneUndoMin
	lea	esi,[edi.EMMHandleTable+4]	; Don't muck with handle 0
	jmp	short EMMResUndoNoHand

EMMResUndoHand:
	cld
	lodsd
	or	eax,eax
	jz	short EMMResUndoNoHand
	testmem [eax.HandFlgs],(HF_IsZeroLength+HF_IsGlobal)
	jnz	short EMMResUndoNoHand
	push	ecx

	VMMCall _PageUnlock,<[eax.W386MemHand],[eax.HandSize4k],0,0>

	pop	ecx
EMMResUndoNoHand:
	loop	EMMResUndoHand
EMMResDoneUndoMin:
	mov	esi,[V86_CB_Offset]
	mov	edi,[ebx.esi.V86_CB_MinEMSPoolHand]
	or	edi,edi
	jz	short EMMResDoneErr

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>

EMMResDoneErr:
	stc
EMMResDone:
	popad
	ret

EndProc V86MMGR_EMM_Resume_VM

;******************************************************************************
;
;   NAME:
;      EMMDevStratHandler
;
;   DESCRIPTION:
;      Handler for device strategy entry point EMM device
;
;   ENTRY:
;	From V86 mode
;
;   EXIT:
;	Compute and save device call packet addr in control block
;
;   USES:
;
;------------------------------------------------------------------------------

BeginProc EMMDevStratHandler

	inc	[ebp.Client_IP] 	; Skip over NOP to next instruction
	movzx	eax,[ebp.Client_ES]
	shl	eax,4
	movzx	ecx,[ebp.Client_BX]
	add	eax,ecx
	mov	esi,[V86_CB_Offset]
	mov	[ebx.esi.V86_CB_EMSDevPacket],eax
	ret

EndProc EMMDevStratHandler


;******************************************************************************
;
;   NAME:
;      EMMDevIntHandler
;
;   DESCRIPTION:
;      Handler for device Interrupt entry point EMM device
;
;   ENTRY:
;	From V86 mode
;
;   EXIT:
;	Just sets done bit and returns
;
;   USES:
;
;------------------------------------------------------------------------------

BeginProc EMMDevIntHandler

	inc	[ebp.Client_IP] 	; Skip over NOP to next instruction
	mov	esi,[V86_CB_Offset]
	mov	eax,[ebx.esi.V86_CB_EMSDevPacket]
	mov	word ptr [eax.3],0100h	; status done, no error
	ret

EndProc EMMDevIntHandler

;******************************************************************************
;
;   NAME:
;     EMMDevMEMMHandler
;
;   DESCRIPTION:
;     Handler for special MEMM EMM driver status entry point
;
;   ENTRY:
;	From V86 mode
;
;   EXIT:
;	Handles call, does not allow EMM to be turned off
;
;   USES:
;
;------------------------------------------------------------------------------

BeginProc EMMDevMEMMHandler

	inc	[ebp.Client_IP] 	; Skip over NOP to next instruction
	clrflag [ebp.Client_EFLAGS], CF_Mask	; Clear carry

	mov	ax,[ebp.Client_AX]
	cmp	ah, 0			; Get Status command?
	je	short femm_done 	; Yes, status is 0, leave AH unaffected
set_status:
	cmp	ah, 1			; Set state command?
	jne	short femm_err		; no, invalid
	cmp	al, 2			; valid function?
	ja	short femm_err		; no, error
	cmp	al, 1			; Turning EMM off?
	jne	short femm_done 	; no, ignore command
femm_err:
	mov	ah, 1			; Invalid function
	setflag [ebp.Client_EFLAGS], CF_Mask	    ; Set carry
femm_done:
	ret

EndProc EMMDevMEMMHandler

;******************************************************************************
;
;   V86MMGR_EMM_67_Call
;
;   DESCRIPTION:    This is a slightly different way of getting to Soft_Int_67
;		    some folks (like Windows) like to HOOK INT 67 and do
;		    strange things. We get here via the Break Point installed
;		    at EMMInt67BPOff
;
;   ENTRY:	    ebp points to client frame
;		    ds, es -> DGROUP
;
;   EXIT:	    Carry set if handler didn't handle the int
;
;   USES:	    can use anything
;
;==============================================================================

BeginProc V86MMGR_EMM_67_Call, High_Freq

	inc	[ebp.Client_IP] 	; Skip over Break Point
	jmp	short Soft_Int_67_Internal

PassInt67:
	stc
	ret

EndProc V86MMGR_EMM_67_Call

;******************************************************************************
;
;   V86MMGR_EMM_Back_Door
;
;   DESCRIPTION:    This is a slightly different way of getting to Soft_Int_67.
;		    Under global EMM import it is possible that someone is
;		    calling an obsolete INT 67h address (the one in the
;		    LIMulator), we catch that here via a V86 break point.
;
;   ENTRY:	    ebp points to client frame
;		    ebx = VM handle
;		    ds, es -> DGROUP
;
;   EXIT:	    Carry set if handler didn't handle the int
;
;   USES:	    can use anything
;
;==============================================================================

BeginProc V86MMGR_EMM_Back_Door, High_Freq

	VMMCall Simulate_Iret

	jmp	short Soft_Int_67_Internal

EndProc V86MMGR_EMM_Back_Door

;******************************************************************************
;
;   V86_Soft_Int_67
;
;   DESCRIPTION:    int 67h hooker to virtualize EMM function from virtual mode
;
;
;   ENTRY:	    ebp points to client frame
;		    ebx = VM handle
;		    ds, es -> DGROUP
;
;   EXIT:	    Carry set if handler didn't handle the int
;
;   USES:	    can use anything
;
;==============================================================================

BeginProc V86_Soft_Int_67, PUBLIC, High_Freq

	mov	eax,67h

	VMMCall Get_V86_Int_Vector
	shl	ecx, 10h
	mov	cx, dx
	cmp	ecx,[OurInt67Addr]		; Has INT 67 been hooked?
	jnz	short PassInt67 		; Yes, reflect it and catch later

Soft_Int_67_Internal:

	Assert_VM_Handle ebx

	mov	esi,[V86_CB_Offset]
IFDEF DEBUG
	push	[EMMCurLogStruc]
	call	EMM_Log_In
ENDIF
	movzx	eax,[ebp.Client_AH]
	cmp	eax,VCPI_EMM_FUNC
	je	DEBFAR INT67_Inv_Func
	sub	eax,FIRST_EMM_FUNC
	jb	DEBFAR INT67_Inv_Func
	cmp	eax,NUM_V86_INT67FUNCS
	jae	DEBFAR INT67_Inv_Func
	cmp	[EMM_Global_SYS_VM_Struc],0  ; INT 67s do NOT set the limit
	jne	short EMSLimitSet	     ;	 if Global EMS
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_SetEMSLimit
	jz	DEBFAR SetDefEMSLimit
EMSLimitSet:

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	inc	[EMM_Reenter_Count]
	inc	[ebx.esi.EMSRentCnt]
	push	ebx			    ; Save VM handle for back end
	call	V86_Dispatch_Vector[eax*4]
	pop	ebx			    ; Recover VM handle
IFDEF NOISY
	push	eax
	mov	al,[ebp.Client_AH]
	trace_out "    EMM call complete, Ret status #AL"
	pop	eax
ENDIF

	mov	esi,[V86_CB_Offset]
IFDEF DEBUG
	call	EMM_Log_Out
	pop	[EMMCurLogStruc]
ENDIF
	cmp	[ebx.esi.EMSRentCnt],0
IFDEF DEBUG
	jne	short EMSRD10
	debug_out "DEC local EMS re-enter count through 0"
EMSRD10:
ENDIF
	je	short SkipLocCnt
	dec	[ebx.esi.EMSRentCnt]
SkipLocCnt:
	cmp	[EMM_Reenter_Count],0
IFDEF DEBUG
	jne	short EMSRD20
	debug_out "DEC global EMS re-enter count through 0"
EMSRD20:
ENDIF
	je	short SkipGlbCnt
	dec	[EMM_Reenter_Count]
SkipGlbCnt:

	VMMCall End_Critical_Section

INT67Consume:
	clc				; Consume INT
	ret

INT67_Inv_Func:
	mov	[ebp.Client_AH],INVALID_FUNCTION
IFDEF DEBUG
	mov	esi,[V86_CB_Offset]
	call	EMM_Log_Out
	pop	[EMMCurLogStruc]
ENDIF
	jmp	short INT67Consume

SetDefEMSLimit:
	setflag [ebx.esi.V86_CB_XMSEMSFlags], V86_CB_F_SetEMSLimit
	mov	[ebx.esi.V86_CB_MinEMSPages], DEFAULT_MIN_EMM_4K_PGS
	mov	[ebx.esi.V86_CB_MaxEMSPages], DEFAULT_MAX_EMM_4K_PGS
	jmp	EMSLimitSet

EndProc V86_Soft_Int_67

;******************************************************************************
;
;   PM_Soft_Int_67
;
;   DESCRIPTION:    int 67h hooker to virtualize EMM function from Protect mode
;
;
;   ENTRY:	    ebp points to client frame
;		    ds, es -> DGROUP
;		    ebx = VM handle
;
;   EXIT:	    Carry set if handler didn't handle the int
;
;   USES:	    can use anything
;
;==============================================================================

BeginProc PM_Soft_Int_67, PUBLIC, High_Freq

	VMMCall Simulate_Iret

	Assert_VM_Handle ebx

	mov	esi,[V86_CB_Offset]
IFDEF DEBUG
	push	[EMMCurLogStruc]
	call	EMM_Log_In
ENDIF
	movzx	eax,[ebp.Client_AH]
	debug_out "Protected mode EMS calls not supported"
	jmp	INT67_Inv_Func

EndProc PM_Soft_Int_67


;******************************************************************************
;
;   EMM_Check_Paging
;
;   DESCRIPTION:
;	Check if a function related to paging is valid now
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear if a paging operation is valid now
;	Carry set   if a paging operation is not valid
;
;   USES:
;	FLAGS
;
;==============================================================================

BeginProc EMM_Check_Paging, PUBLIC

	cmp	[VPagerType],2
	clc
	jne	short ECPDone
	pushad

	VxDCall PageSwap_Test_IO_Valid

	popad
ECPDone:
	ret

EndProc EMM_Check_Paging


BeginDoc
;******************************************************************************
;
;   V86MMGR_LocalGlobalReg
;
;   V86MMGR VERSION must be >= 3.10
;
;   DESCRIPTION:
;	This service is an assist for the MMGR TestGlobalV86Mem service.
;	This is a 3.10 service that isn't in 3.00. Basically it returns
;	whether the indicated V86 memory region is LOCAL or GLOBAL memory
;
;	This routine is intended to support UMBs
;	UMB regions are LOCAL or GLOBAL depending on the FREE per VM UMB
;	list.
;
;   ENTRY:
;	EDX = Page number of start of region
;	EDI = Page number of end of region
;
;   EXIT:
;	EAX = 0 if page range is local
;	    = 1 if page range is global
;	    = 2 if page range is partially global and partially local
;	    = 3 if page range is unknown
;
;   USES:
;	EAX,Flags
;
;==============================================================================
EndDoc

BeginProc V86MMGR_LocalGlobalReg, SERVICE

	pushad

	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
	cmp	edx,edi
	ja	LGRDontKnow
	cmp	edx,110h
	jae	LGRDontKnow
	cmp	edx,[End_VM_Page]
	jb	LGRDontKnow
	cmp	edx,100h
	jae	short LGRWrap
	mov	esi,[EMM_Global_Import_Ptr]
	or	esi,esi
	jz	LGRDontKnow
	cmp	[esi.EMM_Import_UMB_Cnt],0
	je	short LGRDontKnow
	mov	ecx,edi
	sub	ecx,edx
	inc	ecx			; Count of 4K pages to look at
	mov	eax,edx

	GlobalPageToVMPPtr eax,esi

	xor	esi,esi

CHKFlgsHaveGlbl 	equ	00000000000000000000000000000001b
CHKFlgsHaveGlblBit	equ	0
CHKFlgsHaveLoc		equ	00000000000000000000000000000010b
CHKFlgsHaveLocBit	equ	1
CHKFlgsHaveUnk		equ	00000000000000000000000000000100b
CHKFlgsHaveUnkBit	equ	2

ChkLp:
	test	[eax.V86_Flags],V86_UMBPg
	jz	short HavUnk
	test	[eax.V86_Flags],V86_LocUMBPg
	jnz	short HavLoc
HavGlob:
	or	esi,CHKFlgsHaveGlBl
	jmp	short NextPg

HavUnk:
	or	esi,CHKFlgsHaveUnk
	jmp	short NextPg

HavLoc:
	or	esi,CHKFlgsHaveLoc
NextPg:
	add	eax,SIZE VM_Page_Struc
	loop	ChkLp
	or	esi,esi
	jz	short LGRDontKnow
	cmp	esi,CHKFlgsHaveUnk
	je	short LGRDontKnow
	cmp	esi,CHKFlgsHaveGlbl + CHKFlgsHaveLoc
	je	short LGROver
	testreg esi,CHKFlgsHaveUnk
	jnz	short LGROver
	testreg esi,CHKFlgsHaveGlbl
	jnz	short LGRGlobal
LGRLocal:
	mov	[esp.Pushad_EAX],0
LGRDone:
	popad
	ret

LGRWrap:
	testmem [GlobalV86MFlags],Global_HMA
	jnz	short LGRGlobalHMA
	jmp	short LGRLocal

LGRGlobalHMA:
	cmp	edi,110h
	jae	short LGROver
LGRGlobal:
	mov	[esp.Pushad_EAX],1
	jmp	short LGRDone

LGROver:
	mov	[esp.Pushad_EAX],2
	jmp	short LGRDone

LGRDontKnow:
	mov	[esp.Pushad_EAX],3
	jmp	short LGRDone

EndProc V86MMGR_LocalGlobalReg


IFDEF DEBUG

VxD_DATA_SEG

NmFunc40	db  "GetStat             ",0  ; 40h
NmFunc41	db  "GetPgFrmAddr        ",0  ; 41h
NmFunc42	db  "GetUnallcPgCnt      ",0  ; 42h
NmFunc43	db  "AllocPgs            ",0  ; 43h
NmFunc44	db  "MapHndPg            ",0  ; 44h
NmFunc45	db  "DealloPgs           ",0  ; 45h
NmFunc46	db  "GetVer              ",0  ; 46h
NmFunc47	db  "SvPgMap             ",0  ; 47h
NmFunc48	db  "RestPgMap           ",0  ; 48h
NmFunc49	db  "GetPgMpRgIOArr      ",0  ; 49h
NmFunc4A	db  "GtLogToPhyTran      ",0  ; 4Ah
NmFunc4B	db  "GetHndCnt           ",0  ; 4Bh
NmFunc4C	db  "GetHndPgs           ",0  ; 4Ch
NmFunc4D	db  "GetAllHndPgs        ",0  ; 4Dh
NmFunc4E	db  "GetSetPgMap  ",0	      ; 4Eh
NmFunc4F	db  "GetSetPart   ",0	      ; 4Fh
NmFunc50	db  "MapHndArray  ",0	      ; 50h
NmFunc51	db  "ReallocPgs          ",0  ; 51h
NmFunc52	db  "GetSetHndAtt ",0	      ; 52h
NmFunc53	db  "GetSetHndNm  ",0	      ; 53h
NmFunc54	db  "GetHndDir    ",0	      ; 54h
NmFunc55	db  "MapAndJump   ",0	      ; 55h
NmFunc56	db  "MapAndCall   ",0	      ; 56h
NmFunc57	db  "MoveExchMem  ",0	      ; 57h
NmFunc58	db  "GtMpPAddrArr ",0	      ; 58h
NmFunc59	db  "GetInfo      ",0	      ; 59h
NmFunc5A	db  "AllocRawPgs  ",0	      ; 5Ah
NmFunc5B	db  "AltMapRegSet ",0	      ; 5Bh
NmFunc5C	db  "PrepWrmBoot         ",0  ; 5Ch
NmFunc5D	db  "OSDisable    ",0	      ; 5Dh
NmInvFunc	db  "Invalid             ",0  ; others
NmVCPIFunc	db  "VCPI                ",0  ; Special VCPI call which we trap

SubGet		db  "Get    ",0
SubGetTot	db  "GetTot ",0
SubSet		db  "Set    ",0
SubGetSet	db  "GetSet ",0
SubGetSize	db  "GetSz  ",0
SubGetCount	db  "GetCnt ",0

SubPhys 	db  "Phys   ",0
SubSeg		db  "Seg    ",0

SubGetCapab	db  "GetCap ",0

SubSearch	db  "Srch   ",0

SubMove 	db  "Move   ",0
SubXchg 	db  "Xchg   ",0

SubAllocS	db  "AllStd ",0
SubAllocR	db  "AllRaw ",0

SubAlloc	db  "Alloc  ",0
SubFree 	db  "Free   ",0
SubEnable	db  "Enab   ",0
SubDisable	db  "Disab  ",0

Err_EMM_SW_MALFUNCTION		db  "Software      ",0	 ; 80h
Err_EMM_HW_MALFUNCTION		db  "Hardware      ",0	 ; 81h
Err_Unused			db  "Unknown       ",0	 ; 82h
Err_INVALID_HANDLE		db  "InvHandle     ",0	 ; 83h
Err_INVALID_FUNCTION		db  "InvFunction   ",0	 ; 84h
Err_NO_MORE_HANDLES		db  "NoHandles     ",0	 ; 85h
Err_SAVED_PAGE_DEALLOC		db  "FreeSaveCntxt ",0	 ; 86h
Err_NOT_ENOUGH_EXT_MEM		db  "InsuffTotalMm ",0	 ; 87h
Err_NOT_ENOUGH_FREE_MEM 	db  "InsuffFreeMem ",0	 ; 88h
Err_ZERO_PAGES			db  "AlloZeroPgs   ",0	 ; 89h
Err_LOG_PAGE_RANGE		db  "InvLogPage    ",0	 ; 8Ah
Err_PHYS_PAGE_RANGE		db  "InvPhysPage   ",0	 ; 8Bh
Err_SAVE_AREA_FULL		db  "FullCntxtSav  ",0	 ; 8Ch
Err_MAP_PREV_SAVED		db  "AlrdyCntxtSav ",0	 ; 8Dh
Err_NO_MAP_SAVED		db  "NoCntxtSaved  ",0	 ; 8Eh
Err_INVALID_SUBFUNCTION 	db  "InvSubFunction",0	 ; 8Fh
Err_INVALID_ATTRIBUTE_TYPE	db  "InvAttribute  ",0	 ; 90h
Err_FEATURE_NOT_SUPPORTED	db  "NotSupported  ",0	 ; 91h
Err_VALID_OVERLAP		db  "OverlapNoErr  ",0	 ; 92h
Err_INSUFFICIENT_EMM_PAGES	db  "HandleTooSmall",0	 ; 93h
Err_CONVENTIONAL_EMM_OVERLAP	db  "ConvMemOverlap",0	 ; 94h
Err_INVALID_OFFSET		db  "InvOffset     ",0	 ; 95h
Err_INVALID_REGION_LENGTH	db  "InvRegionLen  ",0	 ; 96h
Err_OVERLAPPING_EXCHANGE	db  "OverlapExchg  ",0	 ; 97h
Err_INVALID_MEMORY_TYPE 	db  "InvMemType    ",0	 ; 98h
Err_FRSETS_UNSUPPORTED		db  "FRSUnsupported",0	 ; 99h
Err_INVALID_FRSET		db  "InvFRS        ",0	 ; 9Ah
Err_NO_MORE_FRSETS		db  "InsuffFRS     ",0	 ; 9Bh
Err_FRSET_NON_ZERO		db  "DMAFRSNotSupp ",0	 ; 9Ch
Err_FRSET_UNDEFINED		db  "InvDMAFRS     ",0	 ; 9Dh
Err_FRSET_NO_DMA		db  "NoDedicatedDMA",0	 ; 9Eh
Err_FRSET_INVALID_DMA		db  "InvDedDMA     ",0	 ; 9Fh
Err_HANDLE_NAME_NOT_FOUND	db  "InvName       ",0	 ; A0h
Err_DUPLICATE_HANDLE_NAME	db  "DupName       ",0	 ; A1h
Err_INVALID_WRAPAROUND		db  "1MegAddrWrap  ",0	 ; A2h
Err_SOURCE_CORRUPTED		db  "BadOrInvData  ",0	 ; A3h
Err_ACCESS_DENIED		db  "AccessDenied  ",0	 ; A4h

NoError 			db  "OK, no error  ",0


ALIGN 4

CallNmTable	label dword
	dd	offset32 NmFunc40
	dd	offset32 NmFunc41
	dd	offset32 NmFunc42
	dd	offset32 NmFunc43
	dd	offset32 NmFunc44
	dd	offset32 NmFunc45
	dd	offset32 NmFunc46
	dd	offset32 NmFunc47
	dd	offset32 NmFunc48
	dd	offset32 NmFunc49
	dd	offset32 NmFunc4A
	dd	offset32 NmFunc4B
	dd	offset32 NmFunc4C
	dd	offset32 NmFunc4D
	dd	offset32 NmFunc4E
	dd	offset32 NmFunc4F
	dd	offset32 NmFunc50
	dd	offset32 NmFunc51
	dd	offset32 NmFunc52
	dd	offset32 NmFunc53
	dd	offset32 NmFunc54
	dd	offset32 NmFunc55
	dd	offset32 NmFunc56
	dd	offset32 NmFunc57
	dd	offset32 NmFunc58
	dd	offset32 NmFunc59
	dd	offset32 NmFunc5A
	dd	offset32 NmFunc5B
	dd	offset32 NmFunc5C
	dd	offset32 NmFunc5D

SubFunc4E	label	dword
	dd	4
	dd	offset32 SubGet 	; 4E00h
	dd	offset32 SubSet 	; 4E01h
	dd	offset32 SubGetSet	; 4E02h
	dd	offset32 SubGetSize	; 4E03h

SubFunc4F	label	dword
	dd	3
	dd	offset32 SubGet 	; 4F00h
	dd	offset32 SubSet 	; 4F01h
	dd	offset32 SubGetSize	; 4E02h

SubFunc50	label	dword
	dd	2
	dd	offset32 SubPhys	; 5000h
	dd	offset32 SubSeg 	; 5001h

SubFunc52	label	dword
	dd	3
	dd	offset32 SubGet 	; 5200h
	dd	offset32 SubSet 	; 5201h
	dd	offset32 SubGetCapab	; 5202h

SubFunc53	label	dword
	dd	2
	dd	offset32 SubGet 	; 5300h
	dd	offset32 SubSet 	; 5301h

SubFunc54	label	dword
	dd	3
	dd	offset32 SubGet 	; 5400h
	dd	offset32 SubSearch	; 5401h
	dd	offset32 SubGetTot	; 5402h

SubFunc55	label	dword
	dd	2
	dd	offset32 SubPhys	; 5500h
	dd	offset32 SubSeg 	; 5501h

SubFunc56	label	dword
	dd	3
	dd	offset32 SubPhys	; 5600h
	dd	offset32 SubSeg 	; 5601h
	dd	offset32 SubGetSize	; 5602h

SubFunc57	label	dword
	dd	2
	dd	offset32 SubMove	; 5700h
	dd	offset32 SubXchg	; 5701h

SubFunc58	label	dword
	dd	2
	dd	offset32 SubGet 	; 5800h
	dd	offset32 SubGetSize	; 5801h

SubFunc59	label	dword
	dd	2
	dd	offset32 SubGet 	; 5900h
	dd	offset32 SubGetCount	; 5901h

SubFunc5A	label	dword
	dd	2
	dd	offset32 SubAllocS	; 5A00h
	dd	offset32 SubAllocR	; 5A01h

SubFunc5B	label	dword
	dd	9
	dd	offset32 SubGet 	; 5B00h
	dd	offset32 SubSet 	; 5B01h
	dd	offset32 SubGetSize	; 5B02h
	dd	offset32 SubAlloc	; 5B03h
	dd	offset32 SubFree	; 5B04h
	dd	offset32 SubAlloc	; 5B05h
	dd	offset32 SubEnable	; 5B06h
	dd	offset32 SubDisable	; 5B07h
	dd	offset32 SubFree	; 5B08h

SubFunc5D	label	dword
	dd	2
	dd	offset32 SubEnable	; 5D00h
	dd	offset32 SubDisable	; 5D01h
	dd	offset32 SubGet 	; 5D02h

SubFuncNmTable	label dword
	dd	0			; 40h
	dd	0			; 41h
	dd	0			; 42h
	dd	0			; 43h
	dd	0			; 44h
	dd	0			; 45h
	dd	0			; 46h
	dd	0			; 47h
	dd	0			; 48h
	dd	0			; 49h
	dd	0			; 4Ah
	dd	0			; 4Bh
	dd	0			; 4Ch
	dd	0			; 4Dh
	dd	offset32 SubFunc4E	; 4Eh
	dd	offset32 SubFunc4F	; 4Fh
	dd	offset32 SubFunc50	; 50h
	dd	0			; 51h
	dd	offset32 SubFunc52	; 52h
	dd	offset32 SubFunc53	; 53h
	dd	offset32 SubFunc54	; 54h
	dd	offset32 SubFunc55	; 55h
	dd	offset32 SubFunc56	; 56h
	dd	offset32 SubFunc57	; 57h
	dd	offset32 SubFunc58	; 58h
	dd	offset32 SubFunc59	; 59h
	dd	offset32 SubFunc5A	; 5Ah
	dd	offset32 SubFunc5B	; 5Bh
	dd	0			; 5Ch
	dd	offset32 SubFunc5D	; 5Dh


EMMERRBASE	equ	80h

ErrNmTable	label	dword
	dd	offset32  Err_EMM_SW_MALFUNCTION	; 80h
	dd	offset32  Err_EMM_HW_MALFUNCTION	; 81h
	dd	offset32  Err_Unused			; 82h
	dd	offset32  Err_INVALID_HANDLE		; 83h
	dd	offset32  Err_INVALID_FUNCTION		; 84h
	dd	offset32  Err_NO_MORE_HANDLES		; 85h
	dd	offset32  Err_SAVED_PAGE_DEALLOC	; 86h
	dd	offset32  Err_NOT_ENOUGH_EXT_MEM	; 87h
	dd	offset32  Err_NOT_ENOUGH_FREE_MEM	; 88h
	dd	offset32  Err_ZERO_PAGES		; 89h
	dd	offset32  Err_LOG_PAGE_RANGE		; 8Ah
	dd	offset32  Err_PHYS_PAGE_RANGE		; 8Bh
	dd	offset32  Err_SAVE_AREA_FULL		; 8Ch
	dd	offset32  Err_MAP_PREV_SAVED		; 8Dh
	dd	offset32  Err_NO_MAP_SAVED		; 8Eh
	dd	offset32  Err_INVALID_SUBFUNCTION	; 8Fh
	dd	offset32  Err_INVALID_ATTRIBUTE_TYPE	; 90h
	dd	offset32  Err_FEATURE_NOT_SUPPORTED	; 91h
	dd	offset32  Err_VALID_OVERLAP		; 92h
	dd	offset32  Err_INSUFFICIENT_EMM_PAGES	; 93h
	dd	offset32  Err_CONVENTIONAL_EMM_OVERLAP	; 94h
	dd	offset32  Err_INVALID_OFFSET		; 95h
	dd	offset32  Err_INVALID_REGION_LENGTH	; 96h
	dd	offset32  Err_OVERLAPPING_EXCHANGE	; 97h
	dd	offset32  Err_INVALID_MEMORY_TYPE	; 98h
	dd	offset32  Err_FRSETS_UNSUPPORTED	; 99h
	dd	offset32  Err_INVALID_FRSET		; 9Ah
	dd	offset32  Err_NO_MORE_FRSETS		; 9Bh
	dd	offset32  Err_FRSET_NON_ZERO		; 9Ch
	dd	offset32  Err_FRSET_UNDEFINED		; 9Dh
	dd	offset32  Err_FRSET_NO_DMA		; 9Eh
	dd	offset32  Err_FRSET_INVALID_DMA 	; 9Fh
	dd	offset32  Err_HANDLE_NAME_NOT_FOUND	; A0h
	dd	offset32  Err_DUPLICATE_HANDLE_NAME	; A1h
	dd	offset32  Err_INVALID_WRAPAROUND	; A2h
	dd	offset32  Err_SOURCE_CORRUPTED		; A3h
	dd	offset32  Err_ACCESS_DENIED		; A4h

EMMERRMAX   EQU (($-ErrNmTable)/4)

NUMEMMLOGS	equ	800h

EMMLogStruc	struc

    EMMLog_InIP 	dw	?
    EMMLog_InCS 	dw	?
    EMMLog_InSI 	dw	?
    EMMLog_InDS 	dw	?
    EMMLog_InDI 	dw	?
    EMMLog_InES 	dw	?
    EMMLog_InAX 	dw	?
    EMMLog_InBX 	dw	?
    EMMLog_InCX 	dw	?
    EMMLog_InDX 	dw	?
    EMMLog_OutReent	dw	?
    EMMLog_OutAX	dw	?
    EMMLog_OutBX	dw	?
    EMMLog_OutCX	dw	?
    EMMLog_OutDX	dw	?
			dw	?	; Unused to DWORD align

EMMLogStruc	Ends

EMMLogBuff	db	(NUMEMMLOGS * (SIZE EMMLogStruc)) dup (0)
EMMLogBuffEnd	label	byte

EMMLogTail	dd	offset32 EMMLogBuff

EMMCurLogStruc	dd	0

EMMLogOn	db	0

linecount	db	0

DetailDump	db	0

VxD_DATA_ENDS

BeginProc EMM_Log_In

	pushfd
	cmp	[EMMLogOn],0
	je	short LogInSkp
	push	eax
	push	edx
	mov	edx,[EMMLogTail]
	mov	eax,edx
	add	eax,SIZE EMMLogStruc
	cmp	eax,offset32 EMMLogBuffEnd
	jae	short LogFull
	mov	[EMMLogTail],eax
	mov	[EMMCurLogStruc],edx
	mov	ax,[ebp.Client_CS]
	mov	[edx.EMMLog_InCS],ax
	mov	ax,[ebp.Client_IP]
	mov	[edx.EMMLog_InIP],ax
	mov	ax,[ebp.Client_DS]
	mov	[edx.EMMLog_InDS],ax
	mov	ax,[ebp.Client_SI]
	mov	[edx.EMMLog_InSI],ax
	mov	ax,[ebp.Client_ES]
	mov	[edx.EMMLog_InES],ax
	mov	ax,[ebp.Client_DI]
	mov	[edx.EMMLog_InDI],ax
	mov	ax,[ebp.Client_AX]
	mov	[edx.EMMLog_InAX],ax
	mov	ax,[ebp.Client_BX]
	mov	[edx.EMMLog_InBX],ax
	mov	ax,[ebp.Client_CX]
	mov	[edx.EMMLog_InCX],ax
	mov	ax,[ebp.Client_DX]
	mov	[edx.EMMLog_InDX],ax
LogInSkpP:
	pop	edx
	pop	eax
LogInSkp:
	popfd
	ret

LogFull:
	debug_out "EMM Logging buffer is full, log turned off till buffer cleared."
	mov	[EMMLogOn],0
	jmp	short LogInSkpP

EndProc EMM_Log_In

BeginProc EMM_Log_Out

	pushfd
	cmp	[EMMLogOn],0
	je	short LogOutSkp
	push	eax
	push	edx
	mov	edx,[EMMCurLogStruc]
	or	edx,edx
	jnz	short XYZPD10
	debug_out "EMM logging on but no CurLogStruc in EMM_log_out"
XYZPD10:
	je	short LogOutSkpP
	mov	ax,[ebp.Client_AX]
	mov	[edx.EMMLog_OutAX],ax
	mov	ax,[ebp.Client_BX]
	mov	[edx.EMMLog_OutBX],ax
	mov	ax,[ebp.Client_CX]
	mov	[edx.EMMLog_OutCX],ax
	mov	ax,[ebp.Client_DX]
	mov	[edx.EMMLog_OutDX],ax
	mov	al,[EMM_Reenter_Count]
	mov	ah,[ebx.esi.EMSRentCnt]
	mov	[edx.EMMLog_OutReent],ax
LogOutSkpP:
	pop	edx
	pop	eax
LogOutSkp:
	popfd
	ret

EndProc EMM_Log_Out

BeginProc DisplayEMMLog

	cmp	[EMMLogTail],offset32 EMMLogBuff
	je	LogEmpty
DisplyAgain:
	mov	[DetailDump],0
	trace_out "    Select desired EMM Log dump activity:"
	trace_out "      [0]   - Brief log"
	trace_out "      [1]   - Detailed log"
	trace_out "      [2]   - Detailed log, 1 specific entry"
	trace_out "      [ESC] - Exit Display Log Mode"
	trace_out "    ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	DLDone
	cmp	al,'0'
	je	Sdump
	cmp	al,'1'
	jne	short TrySpec
	inc	[DetailDump]
	jmp	Sdump

TrySpec:
	cmp	al,'2'
	jne	DLDone
	xor	edx,edx
EntAgn:
	trace_out "    Enter log entry number <ENTER> ? ",NO_EOL
NextDig:
	VMMcall In_Debug_Chr
	jz	DLDone
	cmp	al,0Dh
	je	short GotEnt
	VMMcall Out_Debug_Chr
	cmp	al,'0'
	jb	short InvEntNL
	cmp	al,'9'
	ja	short HexDig
	sub	al,'0'
	jmp	short GotDig

HexDig:
	or	al,20h
	cmp	al,'a'
	jb	short InvEntNL
	cmp	al,'f'
	ja	short InvEntNL
	sub	al,'a'
	add	al,0Ah
GotDig:
	shl	edx,4
	or	dl,al
	jmp	short NextDig

EntAgnJ:
	trace_out " "
	jmp	short EntAgn

GotEnt:
	trace_out " "
	mov	eax,edx
	cmp	eax,NUMEMMLOGS
	jae	short InvEnt
	push	edx
	mov	ecx,SIZE EMMLogStruc
	mul	ecx
	or	edx,edx
	pop	edx
	jnz	short InvEnt
	add	eax,offset32 EMMLogBuff
	cmp	eax,[EMMLogTail]
	jae	short InvEnt
	mov	[DetailDump],1
	mov	[linecount],0
	mov	edi,eax
	call	DumpEMMLogEnt
	jmp	DisplyAgain

InvEntNL:
	trace_out " "
InvEnt:
	trace_out "    Entry number out of range"
	jmp	DisplyAgain

Sdump:
	mov	[linecount],0
	mov	edi,offset32 EMMLogBuff
	xor	edx,edx
NextEMMLog:
	cmp	edi,[EMMLogTail]
	jae	short DLDoneP
	call	DumpEMMLogEnt
	jz	DisplyAgain
	add	edi,SIZE EMMLogStruc
	inc	edx
	jmp	short NextEMMLog

DLDoneP:
	Trace_Out "    Pause, type a key ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jmp	DisplyAgain

DLDone:
	ret

LogEmpty:
	trace_out "    EMM LOG Buffer is empty"
	jmp	short DLDone

EndProc DisplayEMMLog


BeginProc DumpEMMLogEnt

	mov	ax,[edi.EMMLog_InAX]
	trace_out "  #EDX: EMM Call #AX ",NO_EOL
	movzx	ecx,al
	movzx	eax,ah
	mov	esi,offset32 NmVCPIFunc
	cmp	eax,VCPI_EMM_FUNC
	je	short IsInvF
	mov	esi,offset32 NmInvFunc
	sub	eax,FIRST_EMM_FUNC
	jb	short IsInvF
	cmp	eax,NUM_V86_INT67FUNCS
	jae	short IsInvF
	mov	esi,CallNmTable[eax*4]
IsInvF:
	pushad
	VMMcall Out_Debug_String
	popad
	cmp	eax,NUM_V86_INT67FUNCS
	jae	short NoSub
	mov	esi,SubFuncNmTable[eax*4]
	or	esi,esi
	jz	short NoSub
	cld
	lodsd
	cmp	ecx,eax
	jae	short BadSub
	mov	esi,[esi][ecx*4]
	pushad
	VMMcall Out_Debug_String
	popad
	jmp	short NoSub

BadSub:
	trace_out "InvSub ",NO_EOL
NoSub:
	mov	ax,[edi.EMMLog_OutAX]
	trace_out "| Result AX=#AX ",NO_EOL
	movzx	eax,ah
	or	eax,eax
	jz	short Noerr
	sub	eax,EMMERRBASE
	jc	short Inverr
	cmp	eax,EMMERRMAX
	jae	short Inverr
	mov	esi,ErrNmTable[eax*4]
	jmp	short PrntErr

Inverr:
	mov	esi,offset32 Err_Unused
	jmp	short PrntErr

Noerr:
	mov	esi,offset32 NoError
PrntErr:
	pushad
	VMMcall Out_Debug_String
	popad
	trace_out " "
	call	Dpause
	jz	DLogDone
	cmp	[DetailDump],0
	je	DLogDoneRst
	trace_out "     IN CS:IP=",NO_EOL
	mov	ax,[edi.EMMLog_InCS]
	mov	cx,[edi.EMMLog_InIP]
	trace_out "#AX:#CX DS:SI=",NO_EOL
	mov	ax,[edi.EMMLog_InDS]
	mov	cx,[edi.EMMLog_InSI]
	trace_out "#AX:#CX ES:DI=",NO_EOL
	mov	ax,[edi.EMMLog_InES]
	mov	cx,[edi.EMMLog_InDI]
	trace_out "#AX:#CX BX=",NO_EOL
	mov	ax,[edi.EMMLog_InBX]
	mov	cx,[edi.EMMLog_InCX]
	trace_out "#AX CX=#CX DX=",NO_EOL
	mov	ax,[edi.EMMLog_InDX]
	trace_out "#AX"
	call	Dpause
	jz	short DLogDone
	mov	ax,[edi.EMMLog_OutReent]
	trace_out "     OUT                RentCnt: Global #AL, Local ",NO_EOL
	xchg	ah,al
	trace_out "#AL    BX=",NO_EOL
	mov	ax,[edi.EMMLog_OutBX]
	mov	cx,[edi.EMMLog_OutCX]
	trace_out "#AX CX=#CX DX=",NO_EOL
	mov	ax,[edi.EMMLog_OutDX]
	trace_out "#AX"
	call	Dpause
DLogDone:
	ret

DLogDoneRst:
	xor	eax,eax
	inc	eax
	jmp	short DLogDone

EndProc DumpEMMLogEnt

BeginProc V86MMGR_EMM_Debug_Info, PUBLIC

	trace_out "*******************************************************************************"
	trace_out "                        E M M   D R I V E R   S T A T U S"
	trace_out " "
	Trace_Out "    ESC to skip EMM logging, anything else to look at EMM logging", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	NoDebEMMLog
DoLogAgain:
	trace_out "    EMM Logging is currently ",NO_EOL
	cmp	[EMMLogOn],0
	je	short LogIsOff
	trace_out "ON"
	jmp	short DoLogSel

LogIsOff:
	trace_out "OFF"
DoLogSel:
	trace_out "    Select desired logging activity:"
	trace_out "      [0]   - Turn Log OFF"
	trace_out "      [1]   - Turn Log ON"
	trace_out "      [2]   - Clear Logging buffer"
	trace_out "      [3]   - Display Logging buffer"
	trace_out "      [ESC] - Exit Logging Mode"
	trace_out "    ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short NoDebEMMLogAsk
	cmp	al,'0'
	jne	short TryOn
	mov	[EMMLogOn],0
	mov	[EMMCurLogStruc],0
	jmp	DoLogAgain

TryOn:
	cmp	al,'1'
	jne	short TryClr
	mov	[EMMLogOn],1
	jmp	DoLogAgain

TryClr:
	cmp	al,'2'
	jne	short TryDisp
	mov	[EMMLogTail],offset32 EMMLogBuff
	mov	edi,offset32 EMMLogBuff
	mov	ecx,(NUMEMMLOGS * (SIZE EMMLogStruc))/4
	xor	eax,eax
	cld
	rep	stosd
	mov	[EMMCurLogStruc],0
	jmp	DoLogAgain

TryDisp:
	cmp	al,'3'
	jne	short NoDebEMMLogAsk
	call	DisplayEMMLog
	jmp	DoLogAgain

NoDebEMMLogAsk:
	Trace_Out "    ESC to quit, anything else to Print EMM driver info", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	NoDebInfo
NoDebEMMLog:
	cmp	[EMM_Global_Import_Ptr],0
	je	short NoGlobEMMdx
	Trace_Out "    ESC - goto EMM driver dump, anything else, Print Global EMM import info", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short GlobEMMdn
	call	V86MMGR_EMM_Dump_Global_Import
	jmp	short GlobEMMdn

NoGlobEMMdx:
	Trace_Out "    EMM_Global_Import_Ptr == 0, no Import"
GlobEMMdn:
	mov	al,[EMM_Reenter_Count]
	trace_out "Global Re-enter count #AL"
	mov	eax,[EMM_320FrameForce]
	or	eax,eax
	jz	short NoForceFrame
	trace_out "*** EMM 3.20 frame FORCED at #AX ***"
NoForceFrame:
	movzx	eax,[EMM_Global_LIM320BaseSeg]
	or	eax,eax
	jz	short NoGlobalEMMD
	trace_out "*** GLOBAL EMM 3.20 frame at #AX ***"
NoGlobalEMMD:
	VMMCall Get_Cur_VM_Handle
Dump_Next_VM:
	call	V86MMGR_EMM_Dump_VM
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT NoDebInfo
	Trace_Out "[ESC] to exit, any other key for next VM: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jnz	Dump_Next_VM
NoDebInfo:
	ret

EndProc V86MMGR_EMM_Debug_Info

BeginProc V86MMGR_EMM_Dump_VM

	mov	eax,[EMM_MaxSize4k]
	mov	ecx,[EMM_4kTotal]
	trace_out "EMM State VM #EBX, Global MAX #eax, Used #ecx"
	testmem [GlobalV86MFlags],EMM_Nul_Import
	jz	short RegEMM
	trace_out "**NUL EMM IMPORT DISABLED DRIVER**"
RegEMM:
	mov	eax,[EMM_Global_Impt_Hand0Bias]
	mov	ecx,eax
	neg	ecx
	trace_out "                   Handle 0 bias #EAX, -#ECX"
	mov	esi,[V86_CB_Offset]
	cmp	[EMM_Global_SYS_VM_Struc],0
	je	short NoGlobEMMd
	trace_out "    ************* GLOBAL EMM IMPORTED ************"
NoGlobEMMd:
	mov	al,[ebx.esi.EMSRentCnt]
	trace_out "    Local Re-enter count #AL"
	mov	eax,[ebx.esi.V86_CB_MinEMSPages]
	mov	ecx,[ebx.esi.V86_CB_MaxEMSPages]
	trace_out "    Local Min #eax, Max #ecx"
	mov	eax,[ebx.esi.V86_CB_MinEMSPoolHand]
	mov	ecx,[ebx.esi.V86_CB_MinEMSPoolCrSz4k]
	trace_out "    Min Pool Handle #eax, Size left #ecx, Orig Size ",NO_EOL
	mov	ecx,[ebx.esi.V86_CB_MinEMSPoolOrSz4k]
	trace_out "#ecx"
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoEMS
	jz	short CheckLoc
	trace_out "    EMM is disabled in V86_CB_XMSEMSFlags"
CheckLoc:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short CheckBusy
	trace_out "    EMM handles are LOCKED"
CheckBusy:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_SetEMSLimit
	jz	short CheckDone
	trace_out "    EMM Limit is set"
CheckDone:
	mov	edi,[ebx.esi.V86_CB_EMSBaseStrucHnd]
	or	edi,edi
	jz	NoEMMThisVM
	trace_out "    **************** VM using EMM ****************"
	mov	eax,[edi.EMMTotal4kPgs]
	movzx	ecx,[edi.LIM320BaseSeg]
	movzx	edx,[edi.LIM320BaseSelector]
	trace_out "    Total alloced 4k pages #eax, LIM 3.20 seg #cx / Sel #dx"
	movzx	edx,[edi.EMMUserConTxtSz]
	trace_out "    User Contxt #dx bytes, FLAGS - ", NO_EOL
	testmem [edi.EMMBaseFlags],EMM_BSF_SetAs320User
	jz	short Test400
	trace_out "LIM320 ",NO_EOL
Test400:
	testmem [edi.EMMBaseFlags],EMM_BSF_SetAs400User
	jz	short TestRent1
	trace_out "LIM400 ",NO_EOL
TestRent1:
	testmem [edi.EMMBaseFlags],EMM_BSF_HndTabBusy
	jz	short TestRent2
	trace_out "HNDBSY ",NO_EOL
TestRent2:
	testmem [edi.EMMBaseFlags],EMM_BSF_FRSArrBusy
	jz	short TestRent3
	trace_out "FRSBSY ",NO_EOL
TestRent3:
	testmem [edi.EMMBaseFlags],EMM_BSF_CurCntxtBusy
	jz	short TestBA0
	trace_out "CCBSY ",NO_EOL
TestBA0:
	testmem [edi.EMMBaseFlags],EMM_BSF_AllowEMMBA0
	jnz	short TestDone
	trace_out "NO <= LastV86Page Mapping ",NO_EOL
TestDone:
	trace_out " "
	mov	eax,[edi.EMMSvArea0SegOffset]
	movzx	ecx,[edi.EMMUserConTxtCnt]
	movzx	edx,[edi.CurrentFRS]
	ror	eax,16
	trace_out "    Context has #cl pages, Current FRS #dl, FRS 0 save buffer #ax:", NO_EOL
	ror	eax,16
	trace_out "#ax"
	lea	esi,[edi.EMMHandleTable]
	mov	ecx,VM_HANDLE_CNT
	xor	edx,edx
HandLP:
	cld
	lodsd
	or	eax,eax
	jz	short NoEmmHand
	push	esi
	mov	esi,eax
	trace_out "    Handle #dx = #esi"
	Trace_Out "      [ESC] to skip, any other key to dump handle", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short NoEmmHandP

	call	V86MMGR_EMM_Dump_Handle

NoEmmHandP:
	pop	esi
NoEmmHand:
	inc	edx
	loop	HandLP
	ret

NoEMMThisVM:
	trace_out "    **************** VM Not using EMM ****************"
	ret

EndProc V86MMGR_EMM_Dump_VM

BeginProc V86MMGR_EMM_Dump_Handle

	pushad
	testmem [esi.HandFlgs],HF_IsGlobal
	jz	short NotGlobHandle
	mov	eax,[esi.W386GlbHandPtr]
	mov	ecx,[esi.HandSize4k]
	trace_out "      GlblHPtr #eax, Sz #ecx, ", NO_EOL
	jmp	short DumpHFlags

NotGlobHandle:
	mov	eax,[esi.W386MemHand]
	mov	edx,[esi.W386MemHandLaddr]
	mov	ecx,[esi.HandSize4k]
	trace_out "      MHnd #eax, Ladd #edx, Sz #ecx, ", NO_EOL
DumpHFlags:
	mov	dl,[esi.EMM_HandNum]
	trace_out "EMMHnd #dl"
	trace_out "      FLAGS -- ", NO_EOL
	mov	al,[esi.HandFlgs]
	test	al,HF_HasName
	jz	short NoName
	trace_out "HASNAME ", NO_EOL
NoName:
	test	al,HF_SavedContext
	jz	short NoSave
	trace_out "HASCONTEXTSAVED ", NO_EOL
NoSave:
	test	al,HF_IsZeroLength
	jz	short NotZero
	trace_out "ISZEROLENGTH ", NO_EOL
NotZero:
	test	al,HF_IsNullHand
	jz	short NotNul
	trace_out "ISNULL ", NO_EOL
NotNul:
	test	al,HF_IsBaseHand
	jz	short NotBase
	trace_out "ISBASE ", NO_EOL
NotBase:
	test	al,HF_HndCntxtBusy
	jz	short NotBsy
	trace_out "CNTXTBSY ", NO_EOL
NotBsy:
	test	al,HF_IsGlobal
	jz	short NotGlobal
	trace_out "ISGLOBAL "
	test	al,HF_IsZeroLength
	jnz	short NotGlobal
	mov	esi,[esi.W386GlbHandPtr]
	movzx	ecx,[esi.EMM_GlblNumEnts]
	trace_out "        #CX global regions"
	lea	esi,[esi.EMM_GlblArray]
	jecxz	short NotGlobal
GlblRegLp:
	movzx	eax,[esi.EMM_Glbln4kPgs]
	movzx	edx,[esi.EMM_GlbPhysPg]
	trace_out "          #AX pages starting at page #DX"
	add	esi,SIZE EMM_GlblReg
	loop	GlblRegLp
NotGlobal:
	trace_out " "
	popad
	ret

EndProc V86MMGR_EMM_Dump_Handle

BeginProc V86MMGR_EMM_Dump_Global_Import

	mov	edi,[EMM_Global_Import_Ptr]
	or	edi,edi
	jz	GlobEMMdDone
	mov	[linecount],0
	movzx	ecx,[edi.EMM_Import_Length]
	movzx	eax,[edi.EMM_Import_Version]
	mov	edx,[edi.EMM_Import_OSKey]
	trace_out "Import structure length = #ECX, Import Version #AX, OSKey = #EDX"
	call	Dpause
	jz	GlobEMMdDone
	trace_out "Import FLAGS - ",NO_EOL
	movzx	eax,[edi.EMM_Import_Flags]
	testreg eax,EMM_I_F_FRSAlloced
	jz	short NoFRS
	trace_out "FRSALLO ",NO_EOL
NoFRS:
	testreg eax,EMM_I_F_HandHasContext
	jz	short NoCtxt
	trace_out "HASCNTXT ",NO_EOL
NoCtxt:
	testreg eax,EMM_I_F_NoXMSHndInfo
	jz	short XMSInf
	trace_out "NoXMSHndInfo ",NO_EOL
	jmp	short XMSIdone

XMSInf:
	trace_out "XMSHndInfoSet ",NO_EOL
XMSIdone:
	testreg eax,EMM_I_F_NoXMSUMBInfo
	jz	short XMSuInf
	trace_out "NoXMSUmbInfo ",NO_EOL
	jmp	short XMSIudone

XMSuInf:
	trace_out "XMSUmbInfoSet ",NO_EOL
XMSIudone:
	testreg eax,EMM_I_F_AlsHMAIsFree
	jz	short NoHMAfr
	trace_out "ALSHMAISFREE ",NO_EOL
NoHMAfr:
	trace_out " "
	call	Dpause
	jz	GlobEMMdDone
	movzx	eax,[edi.EMM_Import_CntxtSz]
	trace_out "IMPORT call 4E03h context size = #AL"
	call	Dpause
	jz	GlobEMMdDone
	inc	[linecount]
	Trace_Out "      [ESC] to skip context dump, any other key to dump context ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	SkipContextDmp
	mov	[linecount],0
	lea	esi,[edi.EMM_Import_Cntxt]
	mov	ecx,IMPCNTXTSZ
	xor	edx,edx
LookImpCtxt:
	cmp	[linecount],24-6
	jb	short NoPause
	Trace_Out "      [ESC] to quit context dump, any other key to continue ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	SkipContextDmp
	mov	[linecount],0
NoPause:
	trace_out "PAGE #DX"
	inc	[linecount]
	mov	al,[esi.Import_Cntxt_Flags]
	mov	bl,[esi.Import_Cntxt_EFlgs]
	trace_out "    FLGS - #AL, EFLGS - #BL, ",NO_EOL
	mov	bl,[esi.Import_Cntxt_Hand]
	mov	ax,[esi.Import_Cntxt_LPag]
	trace_out "HND - #BL, LPAG - #AX, ",NO_EOL
	mov	bl,[esi.Import_Cntxt_PPag]
	mov	al,[esi.Import_Cntxt_UMB_Indx]
	trace_out "PPG - #BL, UMBIndx - #AL"
	inc	[linecount]
	trace_out "    FLAGS -",NO_EOL
	mov	al,[esi.Import_Cntxt_Flags]
	test	al,I_Ctxt_F_IsEMM
	jz	short NtE
	trace_out " ISEMM",NO_EOL
NtE:
	test	al,I_Ctxt_F_LIM320
	jz	short Nt32
	trace_out " LIM32",NO_EOL
Nt32:
	test	al,I_Ctxt_F_UMBPg0
	jz	short NtU0
	trace_out " UMB0",NO_EOL
NtU0:
	test	al,I_Ctxt_F_UMBPg1
	jz	short NtU1
	trace_out " UMB1",NO_EOL
NtU1:
	test	al,I_Ctxt_F_UMBPg2
	jz	short NtU2
	trace_out " UMB2",NO_EOL
NtU2:
	test	al,I_Ctxt_F_UMBPg3
	jz	short NtU3
	trace_out " UMB3",NO_EOL
NtU3:
	trace_out " "
	inc	[linecount]
	push	ecx
	push	edx
	trace_out "    EFLAGS"
	inc	[linecount]
	mov	al,[esi.Import_Cntxt_EFlgs]
	mov	ecx,4
.erre	I_Ctxt_EF_Pg0Shf EQ 0
.erre	I_Ctxt_EF_Pg1Shf EQ 2
.erre	I_Ctxt_EF_Pg2Shf EQ 4
.erre	I_Ctxt_EF_Pg3Shf EQ 6
EFLp:
	push	eax
	test	cl,00000001B
	jnz	short OddPg
	trace_out "        Page #DX - ",NO_EOL
	jmp	short EvenPg

OddPg:
	trace_out "   Page #DX - ",NO_EOL
EvenPg:
	and	al,00000011B
	cmp	al,I_Ctxt_EF_Invalid
	jne	short chkunk
	trace_out "INVALID  ", NO_EOL
	jmp	short EfDn

chkunk:
	cmp	al,I_Ctxt_EF_Unknown
	jne	short chkuse
	trace_out "UNKNOWN  ", NO_EOL
	jmp	short EfDn

chkuse:
	cmp	al,I_Ctxt_EF_Useable
	jne	short isunuse
	trace_out "USEABLE  ", NO_EOL
	jmp	short EfDn

isunuse:
	trace_out "UNUSEABLE", NO_EOL
EfDn:
	test	cl,00000001B
	jz	short EvenPg2
	trace_out " "
	inc	[linecount]
EvenPg2:
	pop	eax
	shr	eax,2
	inc	edx
	dec	ecx
	jnz	EFLp
	pop	edx
	pop	ecx
	add	esi,SIZE EMM_Import_Context
	add	edx,4
	dec	ecx
	jnz	LookImpCtxt
	Trace_Out "      [ESC] to quit, any other key to continue dump ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	GlobEMMdDone
SkipContextDmp:
	mov	[linecount],0
	lea	esi,[edi.EMM_Import_UMB_Cnt]
	cld
	lodsb
	movzx	ecx,al
	trace_out "UMB Count #ECX"
	call	Dpause
	jz	GlobEMMdDone
	jecxz	NoDmpUMBs
	xor	edx,edx
DmpUMBs:
	Trace_out "UMB #EDX"
	call	Dpause
	jz	GlobEMMdDone
	mov	eax,[esi.Import_UMB_Page0]
	mov	ebx,[esi.Import_UMB_Page1]
	trace_out "    UMBP0 - #EAX, UMBP1 - #EBX, ",NO_EOL
	mov	eax,[esi.Import_UMB_Page2]
	mov	ebx,[esi.Import_UMB_Page3]
	trace_out "UMBP2 - #EAX, UMBP3 - #EBX"
	call	Dpause
	jz	GlobEMMdDone
	inc	edx
	add	esi,SIZE XMS_Import_UMB_Map
	loop	DmpUMBs
NoDmpUMBs:
	lodsb
	movzx	ecx,al
	trace_out "EMM Handle Count #ECX"
	call	Dpause
	jz	GlobEMMdDone
	or	ecx,ecx
	jz	NoDmpEMMs
	xor	edx,edx
DmpEMMs:
	Trace_out "EMM handle #EDX"
	call	Dpause
	jz	GlobEMMdDone
	mov	al,[esi.ImportHandleNum]
	mov	bx,[esi.ImportNumLogPages]
	trace_out "    HndNum - #AL, 16k Size - #BX, ",NO_EOL
	mov	eax,[esi.ImportPhysPtrToPTEs]
	trace_out "PTEPtr #EAX"
	call	Dpause
	jz	GlobEMMdDone
	mov	al,[esi.ImportHandleFlags]
	trace_out "    FLAGS -",NO_EOL
	test	al,HF_Imp_HasName
	jz	short NoNm
	trace_out " HASNAME",NO_EOL
NoNm:
	test	al,HF_Imp_SavedContext
	jz	short NoSC
	trace_out " HASSVDCNTXT",NO_EOL
NoSC:
	test	al,HF_Imp_Unused
	jz	short NoUnu
	trace_out " UNUSED",NO_EOL
NoUnu:
	trace_out " "
	call	Dpause
	jz	GlobEMMdDone
	inc	edx
	add	esi,SIZE EMM_Import_Handle
	dec	ecx
	jnz	DmpEMMs
NoDmpEMMs:
	cmp	[edi.EMM_Import_Version],010Ah
	jb	NoImpExtxxx
	cld
	lodsd
	trace_out "INT 67 Back Door #EAX"
	call	Dpause
	jz	GlobEMMdDone
	cld
	lodsd
	trace_out "HMA Alias pointer #EAX"
	call	Dpause
	jz	GlobEMMdDone
	cld
	lodsb
	movzx	ecx,al
	trace_out "Free region count #ECX"
	call	Dpause
	jz	GlobEMMdDone
	jecxz	short NoFreeRegxxx
AddFreeRegxxx:
	mov	edx,[esi.Import_Free_Start]
	mov	eax,[esi.Import_Free_Cnt]
	trace_out "    FREE Region start #EDX, size #EAX"
	call	Dpause
	jz	GlobEMMdDone
	add	esi,SIZE EMM_Import_FreeReg
	loop	AddFreeRegxxx
NoFreeRegxxx:
	cld
	lodsb
	movzx	ecx,al
	trace_out "XMS handle import count #ECX"
	call	Dpause
	jz	GlobEMMdDone
	jecxz	NoXMSHnd
DSPXMSH:
	mov	dx,[esi.Import_xMS_Hand]
	mov	eax,[esi.Import_xMS_Size]
	trace_out "    XMS handle #DX, Size #EAXk, ",NO_EOL
	mov	eax,[esi.Import_xMS_PhysAddr]
	trace_out "Lock addr #EAX"
	call	Dpause
	jz	GlobEMMdDone
	trace_out "    FLAGS -",NO_EOL
	mov	ax,[esi.Import_xMS_Flags]
	test	ax,xHF_Imp_Unused
	jz	short NtUnu
	trace_out " UNUSED",NO_EOL
NtUnu:
	Trace_out " "
	call	Dpause
	jz	GlobEMMdDone
	add	esi,SIZE EMM_Import_xMSHnd
	loop	DSPXMSH
NoXMSHnd:
	cld
	lodsb
	movzx	ecx,al
	trace_out "Free UMB import count #ECX"
	call	Dpause
	jz	GlobEMMdDone
	jecxz	NoFUmb
DspFUMB:
	mov	ax,[esi.Import_Free_UMB_Seg]
	mov	dx,[esi.Import_Free_UMB_Size]
	trace_out "    Free UMB at seg #AX, size #DX paras"
	call	Dpause
	jz	GlobEMMdDone
	add	esi,SIZE EMM_Import_FreeUMB
	loop	DspFUMB
NoFUmb:
	cmp	[edi.EMM_Import_Version],010Bh
	jb	short NoImpExtxxx
	trace_out "    Vendor  ID ",NO_EOL
	mov	ecx,IDSTRNGLEN
PVndLp:
	cld
	lodsb
	VMMCall Out_Debug_Chr
	loop	PVndLp
	trace_out " "
	trace_out "    Product ID ",NO_EOL
	mov	ecx,IDSTRNGLEN
PPrdLp:
	cld
	lodsb
	VMMCall Out_Debug_Chr
	loop	PPrdLp
	trace_out " "
NoImpExtxxx:
	Trace_Out "Global Import Dump complete any key to continue ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	mov	[linecount],0
GlobEMMdDone:
	ret

EndProc V86MMGR_EMM_Dump_Global_Import

BeginProc Dpause

	inc	[linecount]
	cmp	[linecount],23
	jb	short dpdoneNoCan
	Trace_Out "      [ESC] to quit, any other key to continue dump ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short dpdone
	mov	[linecount],0
dpdoneNoCan:
	push	eax
	xor	eax,eax
	inc	eax
	pop	eax
dpdone:
	ret

EndProc Dpause



ENDIF

VxD_CODE_ENDS

VxD_REAL_INIT_SEG

Extrn  Disable_EMM_Err:byte
Extrn  EMM_Handles_Err:byte
Extrn  EMM_Init_Err_RM:byte

EMMDevNameRM	DB	"EMMXXXX0",0	;Character device name

MEMMsig		db	'MICROSOFT EXPANDED MEMORY MANAGER 386'
MEMMsiglen	equ	$ - MEMMsig

CEMMsig		db	'COMPAQ EXPANDED MEMORY MANAGER 386'
CEMMsiglen	equ	$ - CEMMsig

MEMM_Call	label	dword
entry_off	dw	0		; store offset for far call
entry_seg	dw	0		; store segment for far call

EMMIoctlBuf	db	EMM_IMPRT_IOCTL_FUNC
		db	(SIZE EMM_Import_IOCTL_Data) dup (0)

;******************************************************************************
;
;	MEMM_Inst_chk - Check to see if MEMM/CEMM is already installed
;
;	ENTRY:
;	    Know there is an EMM driver so INT 67 vector points to something
;
;	EXIT:
;	    Carry set
;	      No MEMM/CEMM driver
;	    Carry Clear
;		[entry_seg] = segment of driver header
;		[entry_off] = offset of status routine in MEMM
;
;	USES: EAX,ECX,ESI,EDI,DS,ES,FLAGS
;
;******************************************************************************

BeginProc MEMM_Inst_chk

	xor	ax,ax
	mov	ds,ax
	mov	ax,word ptr ds:[(67h * 4)+2]   ; get segment pointed to by int 67
	mov	ds,ax
	mov	si,emmsig
	cld				; strings foward
	mov	di,offset MEMMsig
	push	cs
	pop	es
	mov	cx,MEMMsiglen
	cld
	repe	cmpsb			; q: is the MEMM signature out there?
	je	short found_sig 	; y: return one
	mov	si,emmsig
	mov	di,offset CEMMsig
	mov	cx,CEMMsiglen
	cld
	repe	cmpsb			; q: is the CEMM signature out there?
	jne	short Not_Found 	; n: done, not found
found_sig:
	xor	si,si
	mov	cs:[entry_seg],ds	; save segment for far call
	mov	cx,ds:[si.ELIM_Entry_off]
	mov	cs:[entry_off],cx	; Offset for far call
	clc
MEMM_Inst_Done:
	ret

Not_Found:
	stc
	jmp	short MEMM_Inst_Done

EndProc MEMM_Inst_chk

;******************************************************************************
;
;   TurnMEMMOff
;
;	Turn MEMM off (CEMM, IEFF, MEMM)
;
;	ENTRY:
;	    entry_seg entry_off set to CEMM/MEMM enable disable routine
;
;	EXIT:
;	    Carry Set
;		Could not disable EMM
;	    Carry Clear
;		MEMM CEMM EMM turned off
;
;	USES: EAX,FLAGS
;
;******************************************************************************

BeginProc TurnMEMMOff

	xor	ax,ax			; Clears carry
	call	cs:[MEMM_Call]
	test	ah,1
	jnz	short memm_off		; 1 => off, 3 => auto and off
	mov	AX,0101h
	call	cs:[MEMM_Call]
	jc	short memm_err
memm_off:
	clc
memm_done:
	ret

memm_err:
	stc				; Error, set carry
	jmp	short memm_done

EndProc TurnMEMMOff

;******************************************************************************
;
;   AnyMEMMHandles/Check_For_EMM_Handles
;
;	Are there any open MEMM handles
;
;	ENTRY:
;	    entry_seg entry_off set to CEMM/MEMM enable disable routine
;
;	EXIT:
;	    Carry Set
;		There are open handles
;	    Carry Clear
;		There are no open handles
;
;	USES: EAX,EBX,ECX,FLAGS
;
;******************************************************************************

BeginProc AnyMEMMHandles

	xor	ax,ax			; Clears carry
	call	cs:[MEMM_Call]
	test	ah,1
	jnz	short memm_is_off	; 1 => off, 3 => auto and off

Check_For_EMM_Handles label near

	mov	ax,4600h
	int	67h
	cmp	ah,EMM_OK
	jne	short memm_is_off
	mov	cx,ax
	mov	ax,4B00h
	int	67h
	cmp	ah,EMM_OK
	jne	short memm_is_off
	cmp	cl,40h
	jb	short Check_Cnt
	or	bx,bx			; Don't dec through 0!!!
	jz	short Check_Cnt
	dec	bx			; Do not include handle 0 on 4.0 drivers
Check_Cnt:
	cmp	bx,0
	stc
	jne	short HaveHandles
memm_is_off:
	clc
HaveHandles:
	ret

EndProc AnyMEMMHandles

;******************************************************************************
;
;   Check_For_EMM_Driver
;
;	See if an EMM driver is around
;
;	ENTRY:
;	    None
;
;	EXIT:
;	    Carry Set
;		No EMM driver around
;	    Carry Clear
;		EMM driver is around
;
;	USES: EAX,ECX,ESI,EDI,DS,ES,FLAGS
;
;******************************************************************************

BeginProc Check_For_EMM_Driver

	xor	ax,ax
	mov	ds,ax
	mov	ax,word ptr ds:[(67h * 4)+2]	; get segment pointed to by int 67
	mov	ds,ax
	mov	si,000Ah			; Offset of device name
	mov	di,offset EMMDevNameRM
	push	cs
	pop	es
	mov	cx,8
	cld
	repe	cmpsb
	jne	short NoEMM_Seen
	clc
EMMTstDone:
	ret

NoEMM_Seen:
	stc
	jmp	short EMMTstDone

EndProc Check_For_EMM_Driver


BeginProc EMM_Real_Init, PUBLIC

	call	Check_For_EMM_Driver
	jc	no_GlobalEMM

	push	cs
	pop	ds
	mov	dx,offset EMMDevNameRM
	mov	ax,3D00h
	int	21h
	jnc	short Got_EMM_Open
	cmp	ax,4		; Too many open files error?
	jne	short Not_Importable_EMM
Import_Error:
	mov	dx,offset EMM_Init_Err_RM
	jmp	short EMM_Err_Msg

Got_EMM_Open:
	mov	bx,ax
	mov	ax,4400h
	int	21h
	jc	short Not_Importable_EMM_Close
	test	dx,0080h
	jz	short Not_Importable_EMM_Close
	test	dx,4000h
	jz	short Not_Importable_EMM_Close
	mov	dx,offset EMMIoctlBuf
	mov	cx,SIZE EMM_Import_IOCTL_Data
	mov	ax,4402h
	int	21h
	jc	short Not_Importable_EMM_Close
	cmp	ax,cx
	jne	short Not_Importable_EMM_Close
	mov	si,dx
	mov	ax,word ptr [si.EMM_Import_API_Version_Maj]
	xchg	ah,al
	cmp	ax,EMM_IMPORT_MIN_VER
	jb	short Not_Importable_EMM_Close
	cmp	ax,EMM_IMPORT_MAX_VER
	ja	short Not_Importable_EMM_Close
	mov	edx,[si.EMM_Import_Data_Phys_Ptr]
	mov	ax,3E00h
	int	21h
	jmp	short GlobalEMM_Exit

Not_Importable_EMM_Close:
	mov	ax,3E00h
	int	21h
Not_Importable_EMM:
	mov	edx,2			; Assume unknown EMM driver
	call	MEMM_Inst_chk
	jc	short GlobalEMM_Exit
    ;
    ; Check to see if EMM handles are allocated
    ;
	call	AnyMEMMHandles
	jc	short EMM_Have_Handles
	mov	edx,1			; Assume OLD CEMM MEMM we can turn off
	call	TurnMEMMOff
	jnc	short GlobalEMM_Exit
	mov	dx,offset Disable_EMM_Err
EMM_Err_Msg:
	push	cs
	pop	ds
	mov	ax,0900h
	int	21h
	jmp	short EMM_Fatal

EMM_Have_Handles:
	mov	dx,offset EMM_Handles_Err
	jmp	short EMM_Err_Msg

no_GlobalEMM:
	xor	edx, edx
GlobalEMM_Exit:
	xor	bx, bx
	xor	si, si
	mov	ax, Device_Load_Ok
	clc
	ret

EMM_Fatal:
	stc
	ret

EndProc EMM_Real_Init

VxD_REAL_INIT_ENDS

	END
