PAGE 58,132
;******************************************************************************
TITLE V86MMGR.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	V86MMGR.ASM -
;
;   Version:	2.01
;
;   Date:	14 Dec 1988
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   14 Dec 1988 00  Original
;   24-May-1989 RAL Moved Init_Complete stuff to Device_Init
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
	INCLUDE ebios.inc
	INCLUDE dosmgr.inc
	INCLUDE xemsminm.inc
	INCLUDE emmdef.inc
	INCLUDE PageSwap.Inc

	Create_V86MMGR_Service_Table EQU TRUE

	INCLUDE V86MMGR.Inc

;******************************************************************************

Declare_Virtual_Device V86MMGR, 1, 0, V86MMGR_Sys_Control, V86MMGR_Device_ID, \
		       V86MMGR_Init_Order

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

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

Extrn Soft_Int_15:near
Extrn V86MMGR_XMS_DeInstall:near
Extrn V86MMGR_XMS_VM_Not_Executable:near
Extrn V86MMGR_XMS_Sys_Exit:near
Extrn V86MMGR_XMS_VM_Critical_Init:near
Extrn V86MMGR_XMS_Suspend_VM:near
Extrn V86MMGR_XMS_Resume_VM:near
Extrn V86MMGR_HMA_Enable_Disable:near

Extrn V86MMGR_EMM_DeInstall:near
Extrn V86MMGR_EMM_VM_Not_Executable:near
Extrn V86MMGR_EMM_Create_VM:near
Extrn V86MMGR_EMM_Suspend_VM:near
Extrn V86MMGR_EMM_Resume_VM:near
Extrn V86MMGR_EMM_SYS_VM_Init:near
Extrn V86MMGR_EMM_VM_Init:near
Extrn V86MMGR_EMM_Set_Handle_0:near

Extrn V86MMGR_API_Buff_Create_VM:near
Extrn V86MMGR_API_Buff_Not_Exec:near
Extrn V86MMGR_Mapper_Create_VM:near
Extrn V86MMGR_XMS_RemoveHooks:near

VxD_CODE_ENDS

VxD_ICODE_SEG

Extrn	V86MMGR_API_Buff_Init:near
Extrn	V86MMGR_Mapper_Init:near
Extrn	V86MMGR_Memory_Scan:near
Extrn	V86MMGR_EMM_Dev_Init:near
Extrn	V86MMGR_XMS_Dev_Init:near
Extrn	V86MMGR_XMS_Dev_Init2:near
Extrn	V86MMGR_XMS_Dev_Crit_Init:near
Extrn	V86MMGR_EMM_Dev_Crit_Init:near
Extrn	V86MMGR_EMM_SetBackDoorHook:near
Extrn	V86MMGR_EMM_CheckDisableDriver:near

VxD_ICODE_ENDS

;******************************************************************************
;   Global Data used to initialize and maintain trapping and version reporting
;******************************************************************************

VxD_DATA_SEG

Extrn VMPagesArr:byte
Extrn EMM_Global_SYS_VM_Struc:dword
Extrn EMM_4kTotal:dword

ALIGN 4

	public	V86_CB_Offset
V86_CB_Offset		dd	?

	public	Sys_NUL_Page_Handle
Sys_NUL_Page_Handle	dd	?

	public	GlobalV86MFlags
GlobalV86MFlags dd	0	; Flags

	public	First_VM_Page,Last_VM_Page
First_VM_Page		dd	0
Last_VM_Page		dd	0
MaxV86k 		dd	0
DevCritInitDone 	db	0

	public	VPagerType
VPagerType	db	0	; == 0 if type unknown (during init)
				; == 1 if there is no pager
				; == 2 if DOS (dumb) pager
				; == 3 if Direct Hardware (smart) pager

VxD_DATA_ENDS

VxD_IDATA_SEG

Extrn	EMMSYSLimit:byte
Extrn	EMMSYSReq:byte
Extrn	EMMSYSLocked:byte
Extrn	XMSSYSLimit:byte
Extrn	XMSSYSReq:byte
Extrn	XMSSYSLocked:byte
Extrn	INIBackFill:byte
Extrn	INIAllXMSLocked:byte
Extrn	INIAllEMSLocked:byte
Extrn	Xlat_Buff_Size_String:byte

BackFillPg	dd	0000009Fh	; Backfill top page

;
; The following varible deals with some special oddness. The XMS driver
;   MAY get called as a result of some other devices Device_Init (Global
;   HMA in use by DOS or device is best example of this). To support this
;   we hook the XMS driver at Sys_Critical_Init and if we trip the
;   break point, we init the XMS driver. Since the V86MMGR has a very high
;   init order this allows global HMA stuff to work correctly but prevents
;   us from having to do all of this work at Sys_Critical_Init while ints
;   are off.
;
;   The XMS driver requires parts of the EMM driver init to be done because
;   the XMS driver "header" is tacked onto the end of the EMM device header.
;
;   Also, if we have Global EMM Import, most of the EMM and some XMS init
;   will be done at Sys_Critical_Init.
;
;   The XMS driver hook break point causes the XMS driver to call
;   V86MMGR_Device_Init. The following variable allows us to manage
;   V86MMGR_Device_Init properly because it is also going to get called
;   again when we get to the Device_Init of the V86MMGR.
;
	public	V86_Inited
V86_Inited	db	0   ; == 0 if normal INIT with no XMS break point trip
			    ; == 1 if INIT from XMS break point trip
			    ; == 2 if normal INIT after XMS break point trip
			    ; > 2 if all finished initing (this should never
			    ;	happen)
VxD_IDATA_ENDS


page
;******************************************************************************
;
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   NAME:
;	V86MMGR_Sys_Critical_Init
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM1 handle
;	EDX = Ref data
;
;   EXIT:
;       CF set if error
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_Sys_Critical_Init

	VMMCall _GetNulPageHandle

	mov	[Sys_NUL_Page_Handle],eax

	VMMCall _Allocate_Device_CB_Area, <<SIZE V86_Control_Blk_Struc>, 0>
	test	eax, eax
	jnz	SHORT V86_CB_OK
	Debug_Out "V86MMGR ERROR:  Couldn't alloc control block data area space"
V86_CI_Fatal:
	call	V86MMGR_XMS_RemoveHooks

	VMMcall Fatal_Memory_Error

V86_CB_OK:
	mov	[V86_CB_Offset], eax
    ;
    ; Set the global EMS/XMS locked info. We need this set before it is
    ;	possible for anybody to make EMS/XMS calls.
    ;
	xor	eax,eax 		; Default is false
	xor	esi,esi
	mov	edi,offset32 INIAllXMSLocked
	VMMCall Get_Profile_Boolean

	or	al,al
	jz	short GXMSNotLck
	setflag [GlobalV86MFlags],Glob_XMS_Locked
GXMSNotLck:

	xor	eax,eax 		; Default is false
	xor	esi,esi
	mov	edi,offset32 INIAllEMSLocked
	VMMCall Get_Profile_Boolean

	or	al,al
	jz	short GEMSNotLck
	setflag [GlobalV86MFlags],Glob_EMS_Locked
GEMSNotLck:
    ;
    ; Install move block service handler
    ;
	mov	eax, 15h
	mov	esi, offset32 Soft_Int_15
	VMMcall Hook_V86_Int_Chain
    ;
    ; Init the EMM and XMS drivers.
    ;
	call	V86MMGR_EMM_Dev_Crit_Init
	jc	short V86_CI_Fatal

	call	V86MMGR_XMS_Dev_Crit_Init
	jc	short V86_CI_Fatal
    ;
    ; NOTE that this is actually part of EMM_Dev_Crit_Init but we
    ;	need to wait till after XMS_Dev_Crit_Init to do it because
    ;	the address that the INT 67 back door hook installs its
    ;	break point at may be in an imported UMB. So we have to wait
    ;	till after XMS_Dev_Crit_Init so that the UMBs get set up.
    ;
	call	V86MMGR_EMM_SetBackDoorHook

	jc	short V86_CI_Fatal
	inc	[DevCritInitDone]	; Doesn't change carry
	ret

EndProc V86MMGR_Sys_Critical_Init


;******************************************************************************
;
;   V86MMGR_Device_Init
;
;   DESCRIPTION:
;	Now we can simulate interrupts into the system VM.
;
;   ENTRY:
;	EBX = VM1 VM Handle
;	EDX = Ref data
;
;   EXIT:
;	Carry Set if device init error
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc V86MMGR_Device_Init, PUBLIC

	pushad

	Assert_VM_Handle ebx

	cmp	[V86_Inited],2
IFDEF DEBUG
	jbe	short VDID10
	debug_out "V86_Inited state error V86MMGR_Device_Init"
VDID10:
ENDIF
	ja	V86_I_DoneOK
	je	VDIContInit

;
;   Get mapping buffer size information from system.ini
;
	pushad
	mov	eax, 8				; Default to 8K
	mov	edi, OFFSET32 Xlat_Buff_Size_String
	xor	esi, esi			; Get from [386Enh] section
	VMMcall Get_Profile_Decimal_Int 	; EAX = Size of buffer in K
	add	eax, 3
	shr	eax, 2				; Round up to page size
	or	eax, eax			; Q: Is it 0 pages?
	jnz	SHORT VDITestMaxVal		;    N: Fine
	inc	eax				;    Y: It's one page
VDITestMaxVal:
	cmp	eax, 64/4			; Q: Is it too large?
	jbe	SHORT VDISetBuffInfo		;    N: Set the value
	mov	eax, 64/4			;    Y: Shrink it
VDISetBuffInfo:
	mov	ah, al				; Min pages = Max required
	xor	ebx, ebx			; No mapping pages needed
	mov	ecx, ebx
	VxDcall V86MMGR_Set_Mapping_Info
	popad

    ;
    ; Set the XMS and EMS limits for the SYS VM from SYSTEM.INI
    ;
	mov	eax,DEFAULT_MAX_EMM_4K_PGS * 4
	xor	esi,esi
	mov	edi,offset32 EMMSYSLimit
	VMMCall Get_Profile_Decimal_Int
	push	eax

	mov	eax,DEFAULT_MIN_EMM_4K_PGS * 4
	xor	esi,esi
	mov	edi,offset32 EMMSYSReq
	VMMCall Get_Profile_Decimal_Int
	push	eax

	mov	eax,DEFAULT_MAX_XMS_4K_PGS * 4
	xor	esi,esi
	mov	edi,offset32 XMSSYSLimit
	VMMCall Get_Profile_Decimal_Int
	push	eax

	mov	eax,DEFAULT_MIN_XMS_4K_PGS * 4
	xor	esi,esi
	mov	edi,offset32 XMSSYSReq
	VMMCall Get_Profile_Decimal_Int
	push	eax

	xor	eax,eax
	xor	esi,esi
	mov	edi,offset32 EMMSYSLocked
	VMMCall Get_Profile_Boolean
	push	eax

	xor	eax,eax
	xor	esi,esi
	mov	edi,offset32 XMSSYSLocked
	VMMCall Get_Profile_Boolean

	xor	ecx,ecx
	or	eax,eax
	jz	short SYSXMSNotLocked
	or	ecx,EMS_XMS_Limit_XMS_Is_Locked
SYSXMSNotLocked:
	pop	eax
	or	eax,eax
	jz	short SYSEMSNotLocked
	or	ecx,EMS_XMS_Limit_EMS_Is_Locked
SYSEMSNotLocked:
	pop	esi		; Min XMS K
	pop	edi		; Max XMS K
	pop	eax		; Min EMS K
	pop	edx		; Max EMS K

	VxDCall V86MMGR_Set_EMS_XMS_Limits

VDIContInit:
	Push_Client_State
	VMMCall Begin_Nest_Exec

	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame

	cmp	[V86_Inited],2
	jae	short VDIContInit2
	push	ebx
	call	V86MMGR_EMM_Dev_Init
	pop	ebx
	jc	V86DIDoneErr
    ;
    ; NOTE: This MUST be AFTER EMM_Dev_Init......
    ;
	push	ebx
	call	V86MMGR_XMS_Dev_Init
	pop	ebx
	jc	V86DIDoneErr
	cmp	[V86_Inited],0
	je	short VDIContInit2
	inc	[V86_Inited]			; Inc from 1 to 2
	jmp	V86_I_DoneP

VDIContInit2:
	mov	[V86_Inited],3

	Assert_VM_Handle ebx
	Assert_Client_Ptr ebp

	call	V86MMGR_XMS_Dev_Init2		; Finish device init stuff
	jc	V86DIDoneErr

	call	V86MMGR_Memory_Scan		; Call 1st!
	jc	V86DIDoneErr
    ;
    ; Check for movement of LastV86Page to perform backfill.
    ;
    ;	NOTE THAT WE ARE HARD WIRED FOR BACKFILL
    ;	TO MAGIC PAGE NUMBER 0A0h. This is the only case for this that we
    ;	care about. The only machines we care about this on are the dumb
    ;	Intel Machines some of which only go up to 512k.
    ;
	VMMCall _GetLastV86Page

	inc	eax				; Page after last
    ;
    ; If LastV86Page + 1 is >= 0A0h we are not in a backfill situation
    ;
	cmp	eax,0A0h
	jae	V86MMGR_NoBackFill
	push	eax
    ;
    ; Adjust Backfill top page if EBIOS device is present
    ;
	VxDCall EBIOS_Get_Version

	jc	short NoBackFillAdj
	or	eax,eax
	jz	short NoBackFillAdj

	VMMCall _GetFirstV86Page

	cmp	edx,eax 			; Low memory EBIOS?
	jbe	short NoBackFillAdj		; Yes, no adjust
	cmp	edx,0A0h			; High memory EBIOS?
	jae	short NoBackFillAdj		; Yes, no adjust
	dec	edx
	mov	[BackFillPg],edx
NoBackFillAdj:
    ;
    ;  Check for direct user override
    ;
	xor	eax,eax 			; Default off
	xor	esi,esi
	mov	edi,offset32 INIBackFill

	VMMCall Get_Profile_Boolean

	jc	short BFNoStrng
	or	eax,eax
	jz	DEBFAR V86MMGR_NoBackFillP
	jmp	short SkipNormBackFillChecks

BFNoStrng:
	pop	eax
	push	eax
    ;
    ; We will not backfill unless LastV86Page + 1 is <= 90h
    ;
	cmp	eax,090h
	ja	DEBFAR V86MMGR_NoBackFillP
    ;
    ; We will not backfill unless LastV86Page + 1 falls on a 64k boundary
    ;	(low 4 bits of page # are 0 for 64k boundary)
    ;
	test	al,0Fh
	jnz	short V86MMGR_NoBackFillP
    ;
    ; The pages from LastV86Page + 1 up to [BackFillPg] must currently be
    ;	No Pages (empty pages) in the global memory scan array just set by
    ;	V86MMGR_Memory_Scan. In other words, we must be backfilling over
    ;	non-occupied memory regions.
    ;
	mov	ecx,[BackFillPg]
	inc	ecx
	sub	ecx,eax 			; Count of pages to look at
	jbe	short V86MMGR_NoBackFillP

	GlobalPageToVMPPtr eax,edx

V86BackFCheck:
	testmem [eax.V86_Flags],(V86_LastChance+V86_GlobalPg+V86_ROMPage+V86_RAMPage+V86_WrapPage+V86_Exclude+V86_EMMInUse+V86_XMSInUse+V86_MapperInUse+V86_UMBPg)
	jnz	short V86MMGR_NoBackFillP
	add	eax,SIZE VM_Page_Struc
	loop	V86BackFCheck
SkipNormBackFillChecks:
    ;
    ; We will not backfill unless DOSMGR device says we can
    ;
	VxDCall DOSMGR_Get_Version

	jc	short V86MMGR_NoBackFillP
	cmp	eax,030Ah
	jb	short V86MMGR_NoBackFillP

	VxDCall DOSMGR_BackFill_Allowed

	jc	short V86MMGR_NoBackFillP
    ;
    ; We can backfill up to page BackFillPg
    ;
IFDEF DEBUG
	mov	eax,[BackFillPg]
	trace_out "Moving LastV86Page up to #AX for backfill, V86MMGR_Device_Init"
ENDIF

	VMMCall _SetLastV86Page,<[BackFillPg],0>

IFDEF DEBUG
	or	eax,eax
	jnz	short V86BFD20
	debug_out "Set of LastV86Page failed, V86MMGR_Device_Init"
V86BFD20:
ENDIF
V86MMGR_NoBackFillP:
	pop	eax
V86MMGR_NoBackFill:

	call	V86MMGR_Mapper_Init		; Call 2nd!
	jc	SHORT V86DIDoneErr

	call	V86MMGR_API_Buff_Init		; Call 3rd!
	jc	SHORT V86DIDoneErr

V86_I_DoneP:

	VMMCall End_Nest_Exec
	Pop_Client_State

V86_I_DoneOK:
	clc
V86DIDone:
	popad
	ret

V86DIDoneErr:
	VMMCall End_Nest_Exec
	Pop_Client_State

	call	V86MMGR_XMS_RemoveHooks

	VMMCall Fatal_Memory_Error

	stc
	jmp	short V86DIDone

EndProc V86MMGR_Device_Init

;******************************************************************************
;
;   V86MMGR_Init_Complete
;
;   DESCRIPTION:
;	Determine pager type
;
;   ENTRY:
;	EBX = VM1 VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc V86MMGR_Init_Complete

	mov	[VPagerType], 1 	; Assume no pager

	VxDcall PageSwap_Get_Version

	or	eax, eax		; Q: Is PageSwap installed?
	jz	SHORT VDICDisEMM	;    N:
	mov	[VPagerType], bl	;    Y: Set pager type
VDICDisEMM:
	call	V86MMGR_EMM_CheckDisableDriver
VDICDone:
	clc
	ret

EndProc V86MMGR_Init_Complete

VxD_ICODE_ENDS


VxD_CODE_SEG

BeginDoc
;******************************************************************************
;
;   V86MMGR_Get_Version
;
;   DESCRIPTION:
;	Return version #
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Version: AH Major, AL Minor
;	Carry Clear
;
;   USES:
;	FLAGS, EAX
;
;==============================================================================
EndDoc

BeginProc V86MMGR_Get_Version, Service

	mov	eax,030Ah
	clc
	ret

EndProc V86MMGR_Get_Version

;******************************************************************************
;
;   V86MMGR_Sys_Control
;
;   DESCRIPTION: Handle device call dispatch
;
;   ENTRY:
;	EAX is call #
;
;   EXIT:
;	Per call
;
;   USES:
;	Per call
;
;==============================================================================

Begin_Control_Dispatch V86MMGR_Sys

	Control_Dispatch Sys_Critical_Init,  V86MMGR_Sys_Critical_Init
	Control_Dispatch Device_Init,	     V86MMGR_Device_Init
	Control_Dispatch VM_Not_Executeable, V86MMGR_VM_Not_Executeable
	Control_Dispatch Destroy_VM,	     V86MMGR_VM_Not_Executeable
	Control_Dispatch Sys_VM_Init,	     V86MMGR_SYS_VM_Init
	Control_Dispatch VM_Init,	     V86MMGR_EMM_VM_Init
	Control_Dispatch VM_Critical_Init,   V86MMGR_XMS_VM_Critical_Init
	Control_Dispatch Create_VM,	     V86MMGR_Create_VM
	Control_Dispatch System_Exit,	     V86MMGR_XMS_Sys_Exit
	Control_Dispatch Sys_Critical_Exit,  V86MMGR_Sys_Crit_Exit
	Control_Dispatch VM_Suspend,	     V86MMGR_Suspend_VM
	Control_Dispatch VM_Resume,	     V86MMGR_Resume_VM
	Control_Dispatch Init_Complete,      V86MMGR_Init_Complete
IFDEF DEBUG
	Control_Dispatch Debug_Query, V86MMGR_Debug_Info
ENDIF

End_Control_Dispatch V86MMGR_Sys

;******************************************************************************
;
;   V86MMGR_SYS_VM_Init
;
;   DESCRIPTION:
;	"Create_VM" equivalent for the SYS VM
;
;   ENTRY:
;	EBX = SYS VM handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	All but SEGS
;
;==============================================================================

BeginProc V86MMGR_SYS_VM_Init

	mov	edi,[V86_CB_Offset]
	bts	[ebx.edi.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSetBit
	jc	short V86MMGR_SVI_2nd_Init
    ;
    ; Initialize VMPagesArr from global array
    ;
	lea	edi,[ebx.edi.PerVMPagesArr]
	mov	esi,offset32 VMPagesArr
.errnz	((SIZE VM_Page_Struc) * 110h) AND 3
	mov	ecx,((SIZE VM_Page_Struc) * 110h)/4
	cld
	rep	movsd
	CallRet V86MMGR_EMM_SYS_VM_Init

V86MMGR_SVI_2nd_Init:
	clc
V86MMGR_SVI_Done:
	ret

Endproc V86MMGR_SYS_VM_Init

;******************************************************************************
;
;   V86MMGR_Create_VM
;
;   DESCRIPTION:
;	Create a new VM
;
;   ENTRY:
;	EBX = VM being created
;
;   EXIT:
;	Carry set if cannot create VM
;
;   USES:
;	All but SEGS
;
;==============================================================================

BeginProc V86MMGR_Create_VM

	mov	edi,[V86_CB_Offset]
	lea	edi,[ebx.edi.PerVMPagesArr]
	mov	esi,offset32 VMPagesArr
.errnz	((SIZE VM_Page_Struc) * 110h) AND 3
	mov	ecx,((SIZE VM_Page_Struc) * 110h)/4
	cld
	rep	movsd
	mov	edi,[V86_CB_Offset]
	bts	[ebx.edi.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSetBit
	call	V86MMGR_Mapper_Create_VM
	jc	short V86CRVMSetErr
	call	V86MMGR_API_Buff_Create_VM
	jc	short V86CRVMSetErr
	call	V86MMGR_EMM_Create_VM
	jc	short V86CRVMSetErr
V86CRVMExit:
	ret

V86CRVMSetErr:
	xor	ebx,ebx
	mov	eax,GSDVME_InsMemDev
	lea	edx,[V86MMGR_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	stc
	jmp	short V86CRVMExit

Endproc V86MMGR_Create_VM

;******************************************************************************
;
;   V86MMGR_VM_Not_Executeable
;
;   DESCRIPTION:
;	VM goes not executable
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	All but SEGS
;
;==============================================================================

BeginProc V86MMGR_VM_Not_Executeable

	mov	esi, [V86_CB_Offset]

	call	V86MMGR_API_Buff_Not_Exec
	call	V86MMGR_EMM_VM_Not_Executable
	call	V86MMGR_XMS_VM_Not_Executable

	xor	eax,eax
	xchg	eax, [ebx.esi.V86_CB_Lead_Handle]
	or	eax,eax
	jz	short VMNENext2

	VMMCall _PageFree, <eax, 0>

VMNENext2:
	xor	eax,eax
	xchg	eax, [ebx.esi.V86_CB_Tail_Handle]
	or	eax,eax
	jz	short VMNENext

	VMMCall _PageFree, <eax, 0>

VMNENext:
	xor	eax,eax
	xchg	eax, [ebx.esi.V86_CB_Mem_Handle]
	or	eax,eax
	jz	short VMNEDone

	VMMCall _PageFree, <eax, 0>

VMNEReMap:

	VMMCall _GetFirstV86Page

	VMMCall _MapIntoV86, <[Sys_NUL_Page_Handle], ebx, eax, [ebx.esi.V86_CB_VM_Size], 0, 0>

VMNEDone:
	clc
	ret

EndProc V86MMGR_VM_Not_Executeable

;******************************************************************************
;
;   V86MMGR_Suspend_VM
;
;   DESCRIPTION:
;	Suspend VM
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	FLAGS, EAX, ECX, EDX
;
;==============================================================================

BeginProc V86MMGR_Suspend_VM

	mov	esi,[V86_CB_Offset]
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	DEBFAR V86SDoXMSEMM
	mov	edi,[ebx.esi.V86_CB_Mem_Handle]

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short V86SD10
	debug_out "Unlock of V86_CB_Mem_Handle failed V86MMGR_Suspend_VM"
V86SD10:
ENDIF
	mov	edi,[ebx.esi.V86_CB_Tail_Handle]
	or	edi,edi
	jz	short V86SSkipTail

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short V86SD20
	debug_out "Unlock of V86_CB_Tail_Handle failed V86MMGR_Suspend_VM"
V86SD20:
ENDIF
V86SSkipTail:
	mov	edi,[ebx.esi.V86_CB_Lead_Handle]
	or	edi,edi
	jz	short V86SDoXMSEMM

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short V86SD30
	debug_out "Unlock of V86_CB_Lead_Handle failed V86MMGR_Suspend_VM"
V86SD30:
ENDIF
V86SDoXMSEMM:
	call	V86MMGR_XMS_Suspend_VM
	call	V86MMGR_EMM_Suspend_VM
V86SDone:
	clc
	ret

EndProc V86MMGR_Suspend_VM

;******************************************************************************
;
;   V86MMGR_Resume_VM
;
;   DESCRIPTION:
;	Resume a VM
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;	    OK
;	Carry set
;	    Can't resume
;
;   USES:
;	FLAGS, EAX, ECX, EDX
;
;==============================================================================

BeginProc V86MMGR_Resume_VM

	mov	esi,[V86_CB_Offset]
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	short V86RDoXMS
	mov	edi,[ebx.esi.V86_CB_Mem_Handle]

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageLock,<edi,eax,0,0>

	or	eax,eax
	jz	V86RDoneErr
	mov	edi,[ebx.esi.V86_CB_Tail_Handle]
	or	edi,edi
	jz	short V86RSkipTail

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageLock,<edi,eax,0,0>

	or	eax,eax
	jz	V86RUndoMain
V86RSkipTail:
	mov	edi,[ebx.esi.V86_CB_Lead_Handle]
	or	edi,edi
	jz	short V86RDoXMS

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageLock,<edi,eax,0,0>

	or	eax,eax
	jz	short V86RUndoTail
V86RDoXMS:
	call	V86MMGR_XMS_Resume_VM
	jc	short V86RUndoLead
	call	V86MMGR_EMM_Resume_VM
	jnc	DEBFAR V86RDone
V86RUndoXMS:
	call	V86MMGR_XMS_Suspend_VM
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	DEBFAR V86RDoneErr
V86RUndoLead:
	mov	edi,[ebx.esi.V86_CB_Lead_Handle]
	or	edi,edi
	jz	short V86RUndoTail

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short V86RD30
	debug_out "Unlock of V86_CB_Lead_Handle failed V86MMGR_Resume_VM"
V86RD30:
ENDIF
V86RUndoTail:
	mov	edi,[ebx.esi.V86_CB_Tail_Handle]
	or	edi,edi
	jz	short V86RUndoMain

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short V86RD20
	debug_out "Unlock of V86_CB_Tail_Handle failed V86MMGR_Resume_VM"
V86RD20:
ENDIF
V86RUndoMain:
	mov	edi,[ebx.esi.V86_CB_Mem_Handle]

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short V86RD10
	debug_out "Unlock of V86_CB_Mem_Handle failed V86MMGR_Resume_VM"
V86RD10:
ENDIF
V86RDoneErr:
	stc
V86RDone:
	ret

EndProc V86MMGR_Resume_VM

;******************************************************************************
;
;   V86MMGR_Sys_Crit_Exit
;
;   DESCRIPTION:
;	System goes bye bye, undo global hooks
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear
;
;   USES:
;	All but SEGS
;
;==============================================================================

BeginProc V86MMGR_Sys_Crit_Exit

	call	V86MMGR_EMM_DeInstall

	call	V86MMGR_XMS_DeInstall

	clc
	ret

EndProc V86MMGR_Sys_Crit_Exit

BeginDoc
;******************************************************************************
;
;   V86MMGR_Allocate_V86_Pages
;
;   DESCRIPTION:
;	This service allocates and maps the "base" V86 memory for a VM.
;
;   ENTRY:
;	EBX = VM handle
;	ESI = Desired size of VM address space in K bytes
;	EDI = Minimum size of VM address space in K bytes
;	ECX = Flags, see bit definitions in V86MMGR.INC
;	NOTE: The ESI and EDI sizes include the 0-First_VM_Page region of V86
;		address space
;
;   EXIT:
;	If carry set then could not allocate memory
;	  Calls GetSetDetailedVMError to set error value
;	else memory allocated and mapped into VM
;	  EAX = ACTUAL number of pages allocated and mapped (size of VM)
;	  NOTE: That this size DOES NOT include the space from 0-First_VM_Page
;
;   USES:
;	EAX,Flags
;
;==============================================================================
EndDoc

BeginProc V86MMGR_Allocate_V86_Pages, SERVICE

	enter	(4+4+(9*4)),0
VMSize	  equ	  dword ptr [ebp-4]
VMHighLim equ	  dword ptr [ebp-8]
;
; Magic number 9 is size of array for _Get_Device_V86_Pages_Array call
;
VMPgOwBuf equ	  dword ptr [ebp-(4+4+(9*4))]

	pushad

IFDEF DEBUG
	test	ecx,NOT(AV86PLocked)
	jz	short AV86FOk
	debug_out "Invalid flags #ecx V86MMGR_Allocate_V86_Pages"
AV86FOk:
ENDIF

	mov	VMSize,0

	VMMcall Test_Sys_VM_Handle
	jne	short V86MMGR_AVP_Not_Sys
	pushad
	call	V86MMGR_Sys_VM_Init
	popad
	jnc	short V86MMGR_AVP_Not_Sys
	Debug_Out "HORRIBLE ERROR DURING V86MMGR Sys_VM_Init!"
	VMMjmp	Fatal_Memory_Error

V86MMGR_AVP_Not_Sys:
	VMMCall _GetFirstV86Page
	mov	[First_VM_Page], eax

	VMMCall _GetLastV86Page
	mov	[Last_VM_Page], eax
    ;
    ; Convert this to a value in KB which is the limit on the MIN
    ;
	inc	eax			; Max size in pages
;;;;	    shl     eax,12		    ; Max size in bytes
;;;;	    shr     eax,10		    ; Max size in KB
;;;; Combine above
	shl	eax,2
	mov	[MaxV86k],eax
	mov	ecx, esi
	xor	eax,eax 		; Adjusting Max
	call	V86MMGR_Cvt_To_Pages
	mov	esi, ecx
	mov	eax,[MaxV86k]
	mov	ecx, edi
	cmp	ecx, eax		; Should we fail this
					;    (no way to make min)?
IFDEF DEBUG
	jbe	short SAVMP05
	trace_out "MIN required #ECX > #EAX K (LastV86Page limit) V86MMGR_Allocate_V86_Pages"
SAVMP05:
ENDIF
	ja	SH_AVP_FailedV86Spc	; Yes

	mov	eax,1			; Adjusting Min
	call	V86MMGR_Cvt_To_Pages
	mov	edi, ecx
    ;
    ; ESI = Desired size of VM space (from First_VM_Page up) in Pages
    ; EDI = Minimum size of VM space (from First_VM_Page up) in Pages
    ;
    ; Make adjustments based on pages we can grab
    ;
	lea	edx,VMPgOwBuf

	VMMCall _Get_Device_V86_Pages_Array,<ebx,edx,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short SAVMP10
	debug_out "Get_DEvice_V86_Pages_Array Failed V86MMGR_Allocate_V86_Pages"
SAVMP10:
ENDIF
	jz	SH_AVP_FailedV86Prob
	push	edi
	push	esi
    ;
    ; Check that the first_VM_Page region is OK
    ;
	lea	edx,VMPgOwBuf
	mov	esi,[First_VM_Page]
	mov	edi,esi
	mov	eax,esi
	and	esi,0000001Fh			; Bit index of first bit to test
						;  in first DWORD
	shr	edi,5				; Dword index of first dword
	or	esi,esi
	jz	short SkipPart
	mov	ecx,esi
	sub	ecx,32
	neg	ecx
ITstLp:
	bt	dword ptr [edx+edi*4],esi
	jc	short GotTopPg
	inc	esi
	inc	eax
	loop	ITstLp
	inc	edi
SkipPart:
	cmp	eax,[Last_VM_Page]
	ja	short GotTopPg
	bsf	esi,dword ptr [edx+edi*4]
	jnz	short CompTopPg
	add	eax,32
	inc	edi
	jmp	short SkipPart

CompTopPg:
	add	eax,esi
GotTopPg:
	mov	edx,[Last_VM_Page]
	inc	edx
	cmp	eax,edx
	jbe	short SetLim
	mov	eax,edx
SetLim:
	mov	VMHighLim,eax
	sub	eax,[First_VM_Page]
	pop	esi
	pop	edi
	cmp	eax,edi
	jb	SH_AVP_FailedV86Spc
	cmp	eax,esi
	jae	short NoAdj
	mov	esi,eax
	trace_out "Desired moved down to #esi"
NoAdj:
	VMMCall _PageGetAllocInfo, <0>		; Get # of unlocked pages
%OUT How big should this be?  Fudge factor for create VM
	sub	edx, 20 			; Fudge factor of 20 pages
	jnc	SHORT SH_ACP_Mem_OK
	xor	edx, edx			; No locked alloc possible

SH_ACP_Mem_OK:
	mov	ecx, esi			; Assume can get max request
	testmem [esp.Pushad_ECX], AV86PLocked
	jnz	short SH_AVP_Determine_Mem
	cmp	[VPagerType], 3 		; Q: Smart pager?
	jne	SHORT SH_AVP_Determine_Mem	;    N: Use lock alloc
	mov	edx, eax			;    Y: Use unlock alloc
SH_AVP_Determine_Mem:
	cmp	ecx, edx			; Q: Enough free memory?
	jbe	SHORT SH_AVP_Get_Memory 	;    Y: Get it!
	cmp	edi, edx			;    N: Q: At least mimimum?
	ja	SH_AVP_FailedV86		;	   N: Can't do it!
	mov	ecx, edx			;	   Y: Get all we can

SH_AVP_Get_Memory:
	xor	eax,eax
	testmem [esp.Pushad_ECX], AV86PLocked
	jz	short AVPNotLocked
    ;
    ; Set that the VM is locked
    ;
	mov	edx, [V86_CB_Offset]
	setflag [ebx.edx.V86_CB_XMSEMSFlags], V86_CB_F_VMLocked
AVPNotLocked:
    ;
    ; If global EMM we are also allocing handle 0
    ;
	mov	VMSize,ecx			; Set total # pages allocated
	mov	edx, [V86_CB_Offset]
	mov	[ebx.edx.V86_CB_VM_Size], ecx

;;;;
;;;; We cannot use cCall here because of the ADD ESP, it does which
;;;;	destroys the flags.
;;;;
;;;;	    cCall   V86MMGR_EMM_Set_Handle_0,<ecx>
	push	ecx
	call	V86MMGR_EMM_Set_Handle_0
	pop	edx				; Discard arg into EDX

	jc	SH_AVP_FailedV86
	jnz	short SH_AVP_AllocMapDone
SH_AVP_NotGlobalEMM:

	VMMCall _PageAllocate, <ecx, PG_VM, ebx, 0,0,0,0,eax>

	test	eax, eax			; Q: Did it work?
	jz	SH_AVP_FailedV86		;    N: Return error
						;    Y: Save handle & map in VM
	mov	ecx, [V86_CB_Offset]
	mov	[ebx+ecx.V86_CB_Mem_Handle], eax ; Save the handle
	mov	edi,eax 			; Handle

	VMMCall _Assign_Device_V86_Pages,<[First_VM_Page],VMSize,ebx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short AVP_D20
	debug_out "_Assign_Device_V86_Pages failed 2 V86MMGR_Allocate_V86_Pages"
AVP_D20:
ENDIF

	VMMCall _MapIntoV86, <edi, ebx, [First_VM_Page], VMSize, 0, 0>

	or	eax,eax
	jz	SH_AVP_FailedV86

SH_AVP_AllocMapDone:
	mov	edx, [V86_CB_Offset]
	testmem [ebx.edx.V86_CB_XMSEMSFlags], V86_CB_F_VMLocked
	jz	short NoSetLock

	VMMCall _SetResetV86Pageable,<ebx,0,0,PageSetV86IntsLocked>

NoSetLock:
	mov	eax,[First_VM_Page]
	mov	ecx,VMSize

	LocalPageToVMPPtr eax,edx

SetBasePgs:
	setflag [eax.V86_Flags],(V86_BaseMem+V86_V86Owned)
	add	eax,SIZE VM_Page_Struc
	loop	SetBasePgs
	mov	esi, VMSize
	add	esi, [First_VM_Page]		; ESI = Starting offset to map
	mov	edi, VMHighLim			; Last page to map
	sub	edi, esi			; edi = # null pages to map
	jbe	DEBFAR SH_AVP_Pages_Mapped	; If 0 then done

	VMMCall _MapIntoV86, <[Sys_NUL_Page_Handle], ebx, esi, edi, 0, 0>

    ;
    ; Copy this null map into the context array
    ;
	cmp	[EMM_Global_SYS_VM_Struc],0
	je	short SH_AVP_Pages_Mapped
	mov	edx,[V86_CB_Offset]
	mov	edx,[ebx.edx.V86_CB_EMSBaseStrucHnd]
	lea	edx,[edx.CurContext]
	mov	eax,esi
	and	eax,00000000000000000000000000000011B
	jz	short IsAlgned
	sub	eax,4
	neg	eax
IsAlgned:
	add	esi,eax
	sub	edi,eax
	jbe	short SH_AVP_Pages_Mapped
	shr	edi,2				; 4 4k pages per 16k page
	or	edi,edi
	jz	short SH_AVP_Pages_Mapped
	mov	ecx,edi

	P4kPageNumToPageSTPtr esi,edx
IFDEF DEBUG
	jnc	short AVPD60
	debug_out "Null tail start page not 16K multiple V86MMGR_Allocate_V86_Pages"
AVPD60:
ENDIF
MarkNullMap:
	testmem [esi.PSFlags],(PS_F_NotEMM+PS_F_InvalidPg)
	jnz	short SkipThisCntxtPg
	mov	[esi.EMMHandleMapped],0FFh
	mov	[esi.Handle4kMapCnt],4
	setflag [esi.PSFlags],PS_F_NullPgMapped
	mov	[esi.HandMap4kOffset],0
SkipThisCntxtPg:
	add	esi,SIZE EMM_PageStruc
	loop	MarkNullMap
SH_AVP_Pages_Mapped:
	mov	eax, VMHighLim
	mov	edx, [Last_VM_Page]
	inc	edx
	cmp	eax,edx
	jae	short SH_AVPOKDone
	mov	ecx,edx
	sub	ecx,eax

	LocalPageToVMPPtr eax,edx

SetGlblPgs:
	setflag [eax.V86_Flags],V86_GlobalPg
	add	eax,SIZE VM_Page_Struc
	loop	SetGlblPgs
SH_AVPOKDone:
	clc
SH_AVPDone:
	popad
	mov	eax,VMSize
	leave
	ret

SH_AVP_FailedV86Prob:
	mov	eax,GSDVME_InsMemDev
	lea	edx,[V86MMGR_DDB.DDB_Name]
	jmp	short SH_AVP_Failed2

SH_AVP_FailedV86:
	mov	eax,GSDVME_InsMemV86
	jmp	short SH_AVP_Failed

SH_AVP_FailedV86Spc:
	mov	eax,GSDVME_InsV86Space
SH_AVP_Failed:
	xor	edx,edx
SH_AVP_Failed2:
	push	ebx
	testmem [ebx.CB_VM_Status],VMStat_Creating
	jz	short SH_AVP_NotAtCrt
	xor	ebx,ebx
SH_AVP_NotAtCrt:
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	pop	ebx
	mov	esi, [V86_CB_Offset]
	xor	eax,eax
	xchg	eax,[ebx.esi.V86_CB_Lead_Handle]
	or	eax,eax
	jz	short NoLdHnd

	VMMCall _PageFree,<eax,0>

NoLdHnd:
	xor	eax,eax
	xchg	eax,[ebx.esi.V86_CB_Mem_Handle]
	or	eax,eax
	jz	short NoMainHnd

	VMMCall _PageFree,<eax,0>

NoMainHnd:
	xor	eax,eax
	xchg	eax,[ebx.esi.V86_CB_Tail_Handle]
	or	eax,eax
	jz	short NoTailHnd

	VMMCall _PageFree,<eax,0>

NoTailHnd:
	mov	VMSize,0
	stc
	jmp	SH_AVPDone

EndProc V86MMGR_Allocate_V86_Pages

BeginDoc
;******************************************************************************
;
;   V86MMGR_ResetBasePages
;
;   DESCRIPTION:
;	This service is used by the DOSMGR to do some special manipulations
;	associated with DOS related memory of the base memory handle of a
;	VM.
;
;   ENTRY:
;	EBX = VM handle
;	ECX = Count of pages to manipulate
;	EAX = Linear/Physical page number of first page to manipulate
;
;   EXIT:
;	If carry set then could not do base handle manipulation
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc V86MMGR_ResetBasePages, SERVICE

	pushad

	Assert_VM_Handle ebx

	or	ecx,ecx
IFDEF DEBUG
	jnz	short VRBPD05
	debug_out "V86MMGR_ResetBasePages zero count"
VRBPD05:
ENDIF
	jz	VRBPFail
	mov	esi,[V86_CB_offset]
	mov	edx,[ebx.esi.V86_CB_Mem_Handle]
	or	edx,[ebx.esi.V86_CB_Lead_Handle]
	or	edx,[ebx.esi.V86_CB_Tail_Handle]
IFDEF DEBUG
	jnz	short VRBPD10
	debug_out "V86MMGR_ResetBasePages called before base #EBX VM handles set"
VRBPD10:
ENDIF
	jz	VRBPFail
	cmp	[ebx.esi.V86_CB_EMSBaseStrucHnd],0
IFDEF DEBUG
	jnz	short VRBPD20
	debug_out "V86MMGR_ResetBasePages called before possible EMS base handle break up"
VRBPD20:
ENDIF
	jz	VRBPFail
	mov	edx,eax 			; Save start page
	add	ecx,edx
	dec	ecx				; Last page of range

	VMMCall _GetLastV86Page

	cmp	edx,eax
IFDEF DEBUG
	jbe	short VRBPD30
	debug_out "V86MMGR_ResetBasePages rng #EDX-#ECX above LastV86Page #EAX 1"
VRBPD30:
ENDIF
	ja	VRBPFail
	cmp	ecx,eax
IFDEF DEBUG
	jbe	short VRBPD40
	debug_out "V86MMGR_ResetBasePages rng #EDX-#ECX above LastV86Page #EAX 2"
VRBPD40:
ENDIF
	ja	VRBPFail

	VMMCall _GetFirstV86Page

	cmp	edx,eax
IFDEF DEBUG
	jae	short VRBPD50
	debug_out "V86MMGR_ResetBasePages rng #EDX-#ECX below FirstV86Page #EAX"
VRBPD50:
ENDIF
	jb	VRBPFail
	mov	edi,edx
	sub	edx,eax 			; Offset in base handle of start
	mov	ecx,[esp.Pushad_ECX]
	add	ecx,edx
	dec	ecx				; Offset in base handle of end
	cmp	edx,[ebx.esi.V86_CB_VM_Size]
IFDEF DEBUG
	jb	short VRBPD60
	debug_out "V86MMGR_ResetBasePages rng overruns base handle 1"
VRBPD60:
ENDIF
	jae	VRBPFail
	cmp	ecx,[ebx.esi.V86_CB_VM_Size]
IFDEF DEBUG
	jb	short VRBPD70
	debug_out "V86MMGR_ResetBasePages rng overruns base handle 2"
VRBPD70:
ENDIF
	jae	VRBPFail
	mov	ecx,[esp.Pushad_ECX]
	mov	eax,[ebx.esi.V86_CB_Lead_Handle]
	or	eax,eax
	jz	short VRBPNoLead
	push	edx
	push	ecx

	VMMCall _PageGetSizeAddr,<eax,0>

	pop	ecx
	pop	edx
	cmp	eax,edx
	jbe	short VRBPAdjLead
	sub	eax,edx
	cmp	eax,ecx
	jbe	short VRBPLdCnt
	mov	eax,ecx
VRBPLdCnt:
	push	ecx
	push	eax

	VMMCall _PageResetHandlePaddr,<[ebx.esi.V86_CB_Lead_Handle],edx,eax,edi,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short VRBPD80
	debug_out "V86MMGR_ResetBasePages unexpected failure _PageResetHandlePaddr on lead handle"
VRBPD80:
ENDIF
	pop	eax
	pop	ecx
	sub	ecx,eax
	jbe	VRBPDoneOK
	xor	edx,edx
	add	edi,eax
	jmp	short VRBPNoLead

VRBPAdjLead:
	sub	edx,eax
VRBPNoLead:
	mov	eax,[ebx.esi.V86_CB_Mem_Handle]
	or	eax,eax
	jz	short VRBPNoMain
	push	edx
	push	ecx

	VMMCall _PageGetSizeAddr,<eax,0>

	pop	ecx
	pop	edx
	cmp	eax,edx
	jbe	short VRBPAdjMain
	sub	eax,edx
	cmp	eax,ecx
	jbe	short VRBPMnCnt
	mov	eax,ecx
VRBPMnCnt:
	push	ecx
	push	eax

	VMMCall _PageResetHandlePaddr,<[ebx.esi.V86_CB_Mem_Handle],edx,eax,edi,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short VRBPD90
	debug_out "V86MMGR_ResetBasePages unexpected failure _PageResetHandlePaddr on main handle"
VRBPD90:
ENDIF
	pop	eax
	pop	ecx
	sub	ecx,eax
	jbe	DEBFAR VRBPDoneOK
	xor	edx,edx
	add	edi,eax
	jmp	short VRBPNoMain

VRBPAdjMain:
	sub	edx,eax
VRBPNoMain:
	mov	eax,[ebx.esi.V86_CB_Tail_Handle]
	or	eax,eax
IFDEF DEBUG
	or	eax,eax
	jnz	short VRBPD100
	debug_out "V86MMGR_ResetBasePages no tail handle"
VRBPD100:
ENDIF
	jz	DEBFAR VRBPDoneOK
	push	edx
	push	ecx

	VMMCall _PageGetSizeAddr,<eax,0>

	pop	ecx
	pop	edx
	cmp	eax,edx
IFDEF DEBUG
	ja	short VRBPD110
	debug_out "V86MMGR_ResetBasePages overflow 1 tail handle"
VRBPD110:
ENDIF
	jbe	short VRBPDoneOK
	sub	eax,edx
	cmp	eax,ecx
IFDEF DEBUG
	jae	short VRBPD120
	debug_out "V86MMGR_ResetBasePages overflow 2 tail handle"
VRBPD120:
ENDIF
	jbe	short VRBPTlCnt
	mov	eax,ecx
VRBPTlCnt:

	VMMCall _PageResetHandlePaddr,<[ebx.esi.V86_CB_Mem_Handle],edx,eax,edi,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short VRBPD130
	debug_out "V86MMGR_ResetBasePages unexpected failure _PageResetHandlePaddr on tail handle"
VRBPD130:
ENDIF
VRBPDoneOK:
	clc
VRBPDone:
	popad
	ret

VRBPFail:
	stc
	jmp	short VRBPDone

EndProc V86MMGR_ResetBasePages

BeginDoc
;******************************************************************************
;
;   V86MMGR_Set_EMS_XMS_Limits
;
;   DESCRIPTION:
;	Set the EMS and XMS memory limits for a VM. This call must be made
;	at Create_VM time for it to work properly (call should not be made
;	on the SYS VM).
;
;   ENTRY:
;	EBX = VM handle to set limits of
;	EAX = Min EMS KiloBytes
;	EDX = Max EMS KiloBytes
;	ESI = Min XMS KiloBytes
;	EDI = Max XMS KiloBytes
;	ECX = Flag bits, see V86MMGR.INC
;
;	NOTE: To disable access to XMS or EMS memory, set Max = Min = 0
;
;	NOTE: To set only ONE of the two limits, set the OTHER Max = Min = -1
;
;	NOTE: That the XMS Limit DOES NOT include the HMA...
;
;   EXIT:
;	If carry set then could not set limits
;	    Insufficient memory for Min allocation request
;	    NOTE that SOME of the limits may have gotten set. To Find
;		out what happened, use V86MMGR_Get_EMS_XMS_Limits
;	    Calls GetSetDetailedVMError to set error value
;	else limits set
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Set_EMS_XMS_Limits, SERVICE

	enter	0,0
	pushad
	pushfd

VSEXLEntryEAX	  equ	  dword ptr [ebp-4]
VSEXLEntryAX	  equ	   word ptr [ebp-4]
VSEXLEntryECX	  equ	  dword ptr [ebp-8]
VSEXLFlags	  equ	  dword ptr [ebp-8]
VSEXLEntryEDX	  equ	  dword ptr [ebp-12]
VSEXLEntryEBX	  equ	  dword ptr [ebp-16]
VSEXLEntryTemp	  equ	  dword ptr [ebp-20]
VSEXLEntryEBP	  equ	  dword ptr [ebp-24]
VSEXLEntryESI	  equ	  dword ptr [ebp-28]
VSEXLEntryEDI	  equ	  dword ptr [ebp-32]
VSEXLEntryEFlags  equ	  dword ptr [ebp-36]

	Assert_VM_Handle ebx

	clrflag VSEXLEntryEFlags, CF_Mask	; Clear carry
	mov	ecx,[V86_CB_Offset]
    ;
    ; DO EMS Limit
    ;
	cmp	eax,edx
	jnz	short SetEMS
	inc	eax
	jz	IgnoreEMS
	dec	eax
	jz	short DisableEMS
SetEMS:
IFDEF DEBUG
	cmp	eax,16384
	jbe	short VSEXL05
	debug_out "Min EMS K = #eax is very large...."
VSEXL05:
ENDIF
	add	eax,3
	shr	eax,2
	cmp	edx,0FFFFFFFFh
	jz	short NoMaxEMSAdjust
	add	edx,3
	shr	edx,2		; Divide by 4k per 4k page
NoMaxEMSAdjust:
	testmem [ebx.ecx.V86_CB_XMSEMSFlags],V86_CB_F_SetEMSLimit
	jnz	short DisableEMS
	or	eax,eax 		; Min > 0?
	jz	short DisableEMS	; No
	push	eax
	push	edx
	push	ecx
	mov	[ebx.ecx.V86_CB_MinEMSPoolCrSz4k],eax
	mov	[ebx.ecx.V86_CB_MinEMSPoolOrSz4k],eax
	xor	ecx,ecx
	testmem VSEXLFlags,EMS_XMS_Limit_EMS_Is_Locked
	jz	short GotEMSFlgs
	or	ecx,PageLocked
GotEMSFlgs:

	VMMCall _PageAllocate,<eax,PG_VM,ebx,0,0,0,0,ecx>

	or	eax,eax
	pop	ecx
	mov	[ebx.ecx.V86_CB_MinEMSPoolHand],eax
	pop	edx
	pop	eax
	jz	BadMinEMS
DisableEMS:
	testmem [ebx.ecx.V86_CB_XMSEMSFlags],V86_CB_F_SetEMSLimit
IFDEF DEBUG
	jz	short VSEXL10
	debug_out "Setting an EMS limit on VM #EBX which already has a set limit"
VSEXL10:
ENDIF
	jnz	short IgnoreEMS
	mov	[ebx.ecx.V86_CB_MinEMSPages],eax
	mov	[ebx.ecx.V86_CB_MaxEMSPages],edx
	mov	edx,[ebx.ecx.V86_CB_MaxEMSPages]
	or	edx,[ebx.ecx.V86_CB_MinEMSPages]
	mov	eax,V86_CB_F_SetEMSLimit
	jnz	short SetEMSLFlgs
	or	eax,V86_CB_F_NoEMS
SetEMSLFlgs:
	testmem [GlobalV86MFlags],Glob_EMS_Locked
	jnz	short SetEMSLocked
	testmem VSEXLFlags,EMS_XMS_Limit_EMS_Is_Locked
	jz	short SetEMSFlgs
SetEMSLocked:
	or	eax,V86_CB_F_EMSLocked
SetEMSFlgs:
	clrflag [ebx.ecx.V86_CB_XMSEMSFlags],(V86_CB_F_NoEMS+V86_CB_F_EMSLocked)
	or	[ebx.ecx.V86_CB_XMSEMSFlags],eax
IgnoreEMS:
    ;
    ; DO XMS Limit
    ;
	cmp	esi,edi
	jnz	short SetXMS
	inc	esi
	jz	IgnoreXMS
	dec	esi
	jz	short DisableXMS
SetXMS:
IFDEF DEBUG
	cmp	esi,16384
	jbe	short VSEXL105
	debug_out "Min XMS K = #esi is very large...."
VSEXL105:
ENDIF
	add	esi,3
	shr	esi,2
	cmp	edi,0FFFFFFFFh
	jz	short NoMaxXMSAdjust
	add	edi,3
	shr	edi,2
NoMaxXMSAdjust:
	testmem [ebx.ecx.V86_CB_XMSEMSFlags],V86_CB_F_SetXMSLimit
	jnz	short DisableXMS
	or	esi,esi 		; Min > 0?
	jz	short DisableXMS	; No
	push	ecx
	mov	[ebx.ecx.V86_CB_MinXMSPoolCrSz4k],esi
	mov	[ebx.ecx.V86_CB_MinXMSPoolOrSz4k],esi
	xor	ecx,ecx
	testmem VSEXLFlags,EMS_XMS_Limit_XMS_Is_Locked
	jz	short GotXMSFlgs
	or	ecx,PageLocked
GotXMSFlgs:

	VMMCall _PageAllocate,<esi,PG_VM,ebx,0,0,0,0,ecx>

	or	eax,eax
	pop	ecx
	mov	[ebx.ecx.V86_CB_MinXMSPoolHand],eax
	jz	BadMinXMS
DisableXMS:
	testmem [ebx.ecx.V86_CB_XMSEMSFlags],V86_CB_F_SetXMSLimit
IFDEF DEBUG
	jz	short VSEXL100
	debug_out "Setting an XMS limit on VM #EBX which already has a set limit"
VSEXL100:
ENDIF
	jnz	short IgnoreXMS
	mov	[ebx.ecx.V86_CB_MinXMSPages],esi
	mov	[ebx.ecx.V86_CB_MaxXMSPages],edi
	mov	edx,[ebx.ecx.V86_CB_MaxXMSPages]
	or	edx,[ebx.ecx.V86_CB_MinXMSPages]
	mov	eax,V86_CB_F_SetXMSLimit
	jnz	short SetXMSLFlgs
	or	eax,V86_CB_F_NoXMS
SetXMSLFlgs:
	testmem [GlobalV86MFlags],Glob_XMS_Locked
	jnz	short SetXMSLocked
	testmem VSEXLFlags,EMS_XMS_Limit_XMS_Is_Locked
	jz	short SetXMSFlgs
SetXMSLocked:
	or	eax,V86_CB_F_XMSLocked
SetXMSFlgs:
	clrflag [ebx.ecx.V86_CB_XMSEMSFlags],(V86_CB_F_NoXMS+V86_CB_F_XMSLocked)
	or	[ebx.ecx.V86_CB_XMSEMSFlags],eax
IgnoreXMS:
    ;
    ; Do HMA
    ;
	testmem VSEXLFlags,(EMS_XMS_Limit_DisableHMA+EMS_XMS_Limit_EnableHMA)
	jz	short IgnoreHMA
IFDEF DEBUG
	mov	eax,VSEXLFlags
	and	eax,EMS_XMS_Limit_DisableHMA + EMS_XMS_Limit_EnableHMA
	cmp	eax,EMS_XMS_Limit_DisableHMA + EMS_XMS_Limit_EnableHMA
	jne	short VSEXL150
	debug_out "Both Limit_DisableHMA Limit_EnableHMA set V86MMGR_Set_EMS_XMS_Limits"
VSEXL150:
ENDIF
	xor	eax,eax 			; Assume Disable
	testmem VSEXLFlags,EMS_XMS_Limit_DisableHMA
	jnz	short SetHMA
	inc	eax				; Change assumption
SetHMA:
	call	V86MMGR_HMA_Enable_Disable
IgnoreHMA:
    ;
    ; If the VM is currently suspended and we have LOCKED min pools we need
    ;	to undo the locks so that the re-lock in the RESUME code doesn't
    ;	do an extra lock on us.
    ;
	testmem [ebx.CB_VM_Status],VMStat_Suspended
	jz	short SetXEMSLimDone
	mov	edi,[ebx.ecx.V86_CB_MinEMSPoolHand]
	or	edi,edi
	jz	short NoEMSMPl
	testmem VSEXLFlags,EMS_XMS_Limit_EMS_Is_Locked
	jz	short NoEMSMPl
	push	ecx

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>

	pop	ecx
NoEMSMPl:
	mov	edi,[ebx.ecx.V86_CB_MinXMSPoolHand]
	or	edi,edi
	jz	short SetXEMSLimDone
	testmem VSEXLFlags,EMS_XMS_Limit_XMS_Is_Locked
	jz	short SetXEMSLimDone
	push	ecx

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>

	pop	ecx
SetXEMSLimDone:
	popfd
	popad
	leave
	ret

BadMinXMS:
	mov	eax,GSDVME_InsMemXMS
	jmp	short BadMin

BadMinEMS:
	mov	eax,GSDVME_InsMemEMS
BadMin:
	testmem [ebx.CB_VM_Status],VMStat_Creating
	jz	short NotAtCrt
	xor	ebx,ebx
NotAtCrt:
	xor	edx,edx
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError		; Set Error

	setflag VSEXLEntryEFlags,CF_Mask	; Set carry
	jmp	short SetXEMSLimDone

EndProc V86MMGR_Set_EMS_XMS_Limits

BeginDoc
;******************************************************************************
;
;   V86MMGR_Get_EMS_XMS_Limits
;
;   DESCRIPTION:
;	Get the current EMS and XMS limits.
;
;   ENTRY:
;	EBX = VM handle to get limits of
;
;   EXIT:
;	EAX = Min EMS KiloBytes (THIS WILL BE A MULTIPLE OF 4 (page size))
;	EDX = Max EMS KiloBytes (THIS WILL BE A MULTIPLE OF 4 (page size))
;	ESI = Min XMS KiloBytes (THIS WILL BE A MULTIPLE OF 4 (page size))
;	EDI = Max XMS KiloBytes (THIS WILL BE A MULTIPLE OF 4 (page size))
;	ECX == 0 if access to the HMA is disabled
;	ECX == 1 if access to the HMA is enabled
;
;   USES:
;	ALL But EBX EBP SEGS
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Get_EMS_XMS_Limits, SERVICE

	push	ebx

	Assert_VM_Handle ebx

	add	ebx,[V86_CB_Offset]
	mov	edx,[ebx.V86_CB_MaxEMSPages]
	mov	eax,[ebx.V86_CB_MinEMSPages]
	mov	edi,[ebx.V86_CB_MaxXMSPages]
	mov	esi,[ebx.V86_CB_MinXMSPages]
	shl	edx,2			; Times 4K per page
	shl	eax,2			; Times 4K per page
	shl	edi,2			; Times 4K per page
	shl	esi,2			; Times 4K per page
	bt	[ebx.V86_CB_XMSEMSFlags],V86_CB_F_SetXMSLimitBit
	jc	short XMSOk
	or	edi,0FFFFFFFFh		; "default" is 0 - -1
XMSOk:
	bt	[ebx.V86_CB_XMSEMSFlags],V86_CB_F_SetEMSLimitBit
	jc	short EMSOk
	or	edx,0FFFFFFFFh		; "default" is 0 - -1
EMSOk:
	xor	ecx,ecx
	bt	[ebx.V86_CB_XMSEMSFlags],V86_CB_F_NoHMABit
	jc	short VGEXLDone
	inc	ecx
VGEXLDone:
	pop	ebx
	ret

EndProc V86MMGR_Get_EMS_XMS_Limits

BeginDoc
;******************************************************************************
;
;   V86MMGR_GetPgStatus
;
;   V86MMGR VERSION must be >= 3.10
;
;   DESCRIPTION:
;	Get the status of a page. This service allows the caller to discover
;	various aspects of what a specific page is being used for. This
;	service can be called with any page number in the 0-110h range, but
;	it is intended to return useful information only for pages above
;	LastV86Page.
;
;	One particular use of this service is to determine if a page is part
;	of an imported high memory UMB.
;
;	NOTE that this service will NOT work if called during
;	Sys_Critical_Init. The service isn't valid till Device_Init.
;	Calls during Device_Init will only return usefull information if
;	Paging Import from a LIMulator/UMBulator is performed. In cases
;	where no Paging Import exists, the information won't be correct
;	until after Init_Complete.
;
;   ENTRY:
;	EBX = VM handle to get information for, == 0 to get GLOBAL information.
;	ECX = V86 Page number >= 0 < 110h
;
;   EXIT:
;	EAX = Information bits for page ECX:
;	    V86PS_MAP	 equ	0000001000000000b  Page belongs to mapper
;	    V86PS_XMS	 equ	0000000100000000b  Page belongs to XMS driver
;	    V86PS_EMM	 equ	0000000010000000b  Page belongs to EMM driver
;	    V86PS_UMB	 equ	0001000000000000b  Page is part of a UMB
;						     Note that V86PS_XMS is not
;						     necessarily set
;
;   USES:
;	EAX,FLAGS
;
;==============================================================================
EndDoc

BeginProc	V86MMGR_GetPgStatus, SERVICE

	push	edx
	push	ecx
	xor	eax,eax
	cmp	[DevCritInitDone],al
IFDEF DEBUG
	jne	short GPS10
	debug_out "Call to V86MMGR_GetPgStatus before Sys_Critical_Init complete"
GPS10:
ENDIF
	je	DEBFAR GPSDone
	cmp	ecx,110h
IFDEF DEBUG
	jb	short GPS20
	debug_out "Page #ECX >= 110h V86MMGR_GetPgStatus"
GPS20:
ENDIF
	jae	DEBFAR GPSDone
	or	ebx,ebx
	jz	short GPSGlobal

	Assert_VM_Handle ebx

	mov	edx,[V86_CB_Offset]
	bt	[ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSetBit
IFDEF DEBUG
	jc	short GPS30
	debug_out "V86MMGR_GetPgStatus on VM #EBX before local array set"
GPS30:
ENDIF
	jnc	short GPSDone

	LocalPageToVMPPtr ecx,edx

	jmp	short GPSGetBits

GPSGlobal:

	GlobalPageToVMPPtr ecx,edx

GPSGetBits:
	movzx	eax,[ecx.V86_Flags]

.erre  V86PS_MAP EQ  (V86_MapperInUse SHR 1)
.erre  V86PS_XMS EQ  (V86_XMSInUse    SHR 1)
.erre  V86PS_EMM EQ  (V86_EMMInUse    SHR 1)
.erre  V86PS_UMB EQ  (V86_UMBPg       SHR 1)

	and	ax,(V86_MapperInUse+V86_XMSInUse+V86_EMMInUse+V86_UMBPg)
	shr	eax,1
GPSDone:
	pop	ecx
	pop	edx
	ret

EndProc 	V86MMGR_GetPgStatus

;******************************************************************************
;
;   V86MMGR_Sim_V86_Far_Call
;
;   DESCRIPTION:
;	This procedure converts the CS:IP passed in EAX into the parameters
;	that the Simulate_Far_Call service wants to see and then calls
;	Simulate_Far_Call.
;
;   ENTRY:
;	EAX = CS:IP to call
;
;   EXIT:
;	None
;
;   USES:
;	Client_CS, Client_IP, Flags
;
;==============================================================================

BeginProc V86MMGR_Sim_V86_Far_Call, Public

IFDEF DEBUG
	pushad
	VMMcall Get_Cur_VM_Handle
	testmem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT SVFC_OK
	Debug_Out "V86MMGR_Sim_V86_Far_Call called when not in V86 mode!"
SVFC_OK:
	popad
ENDIF

	push	ecx
	push	edx

	mov	ecx, eax
	movzx	edx, cx
	shr	ecx, 10h
	VMMcall Simulate_Far_Call

	pop	edx
	pop	ecx
	ret

EndProc V86MMGR_Sim_V86_Far_Call


;******************************************************************************
;
;   V86MMGR_Cvt_To_Pages
;
;   DESCRIPTION:
;	Adjust total sizes to VM memory sizes (first VM page UP)
;
;   ENTRY:
;	EAX != 0 if adjusting MIN
;	ECX = Size to adjust in 1k pages
;	MaxV86k set
;
;   EXIT:
;	ECX is adjusted size in 4k pages.
;
;   USES:
;	ECX,FLAGS
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_Cvt_To_Pages

	push	esi
	push	edi
	push	edx
	push	ebx
	push	eax

	add	ecx, 3				; Round up to page size (+ 3K)
	cmp	ecx, [MaxV86k]			; Q: Within limit?
	jbe	SHORT SH_CTP_Size_OK		;    Y: Use this size
	mov	ecx, [MaxV86k]			;    N: Force to limit
SH_CTP_Size_OK:
	or	eax,eax 			; Doing MIN?
	jz	short DoingMax			; No, Done
	cmp	ecx, [MaxV86k]			; Need to worry?
	jb	short DoingMax			; No, done
	push	ecx

	VxDCall EBIOS_Get_Version

	jc	short NoMinAdjust
	or	eax,eax
	jz	short NoMinAdjust
	shl	ecx,2				; 4K page count to 1k page count
	sub	dword ptr [esp],ecx		; Adjust Min by EBIOS size
NoMinAdjust:
	pop	ecx
DoingMax:
	shr	ecx, 2				; ECX = Total # of pages
	sub	ecx, [First_VM_Page]		; ECX = # of pages to allocate
	ja	SHORT SH_CTP_Exit		; If at least one page then OK
	mov	ecx, 1				; else assume 1 page (4K)
SH_CTP_Exit:
	pop	eax
	pop	ebx
	pop	edx
	pop	edi
	pop	esi
	ret

EndProc V86MMGR_Cvt_To_Pages

IFDEF DEBUG

Extrn V86MMGR_Mem_Scan_Debug_Info:near
Extrn V86MMGR_EMM_Debug_Info:near
Extrn V86MMGR_XMS_Debug_Info:near

BeginProc V86MMGR_Debug_Info

	trace_out "Select desired V86MMGR component:"
	trace_out "   [0]   - General info"
	trace_out "   [1]   - Memory scan info"
	trace_out "   [2]   - EMM driver info"
	trace_out "   [3]   - XMS driver info"
	trace_out "   [ESC] - Exit V86MMGR debug querry"
	trace_out " ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short NoV86DebInf
	cmp	al,'0'
	jne	short Try1
	call	V86MMGR_Gen_Debug_Info
	jmp	V86MMGR_Debug_Info

Try1:
	cmp	al,'1'
	jne	short Try2
	call	V86MMGR_Mem_Scan_Debug_Info
	jmp	V86MMGR_Debug_Info

Try2:
	cmp	al,'2'
	jne	short Try3
	call	V86MMGR_EMM_Debug_Info
	jmp	V86MMGR_Debug_Info

Try3:
	cmp	al,'3'
	jne	V86MMGR_Debug_Info
	call	V86MMGR_XMS_Debug_Info
	jmp	V86MMGR_Debug_Info

NoV86DebInf:
	ret

EndProc V86MMGR_Debug_Info

BeginProc V86MMGR_Gen_Debug_Info

	trace_out "*******************************************************************************"
	trace_out "           G E N E R A L   V 8 6 M M G R   D R I V E R   S T A T U S"
	trace_out " "
	trace_out "   Global V86MMGR Flags = ",NO_EOL
	mov	eax,[GlobalV86MFlags]
	test	eax,EMM_Exit_Sem
	jz	short NoExt
	trace_out "EMSEXIT ",NO_EOL
NoExt:
	test	eax,EMM_Nul_Import
	jz	short NtNul
	trace_out "NULEMSIMPRT ",NO_EOL
NtNul:
	test	eax,Glob_EMS_Locked
	jz	short NGLk1
	trace_out "GLBEMSLCK ",NO_EOL
NGLk1:
	test	eax,Glob_XMS_Locked
	jz	short NGLk2
	trace_out "GLBXMSLCK ",NO_EOL
NGLk2:
	test	eax,Global_HMA
	jz	short LHma
	trace_out "GLOBHMA ",NO_EOL
LHma:
	test	eax,Local_HMAA20
	jz	short GlbA20
	trace_out "LOCA20 ",NO_EOL
GlbA20:
	test	eax,NO_HMA_Flg
	jz	short DisEMM
	trace_out "NOHMA ",NO_EOL
DisEMM:
	test	eax,EMMDrvDis
	jz	short GflgsDn
	trace_out "DISEMM ",NO_EOL
GflgsDn:
	trace_out " "
	trace_out " "
	Trace_Out "[ESC] to exit, any other key for VM dump ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short NoDebInfo
	VMMCall Get_Cur_VM_Handle
Dump_Next_VM:
	call	V86MMGR_Gen_Dump_VM
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT NoDebInfo
	Trace_Out "[ESC] to exit, any other key for next VM: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jnz	Dump_Next_VM
NoDebInfo:
	ret

EndProc V86MMGR_Gen_Debug_Info

BeginProc V86MMGR_Gen_Dump_VM

	trace_out "VM #EBX"
	mov	esi,[V86_CB_Offset]
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSet
	jz	short CheckLoc
	trace_out "    Local VM pages array is set"
CheckLoc:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	short CheckDone
	trace_out "    V86 Base Memory handle(s) are LOCKED"
CheckDone:
	mov	ecx,[ebx.esi.V86_CB_VM_Size]
	mov	eax,[ebx.esi.V86_CB_Mem_Handle]
	mov	edi,[ebx.esi.V86_CB_Lead_Handle]
	mov	edx,[ebx.esi.V86_CB_Tail_Handle]
	trace_out "    VM Base Memory size is #ECX"
	trace_out "    Lead Handle #EDI, Main Handle #EAX, Tail Handle #EDX"
	ret

EndProc V86MMGR_Gen_Dump_VM

ENDIF
VxD_CODE_ENDS

VxD_REAL_INIT_SEG

Extrn	EMM_Real_Init:near

BeginProc V86MMGR_init

	test	bx, Duplicate_Device_ID
	jnz	short V86MMGR_NoLoad; don't load if a V86MMGR device has already
				    ; loaded. This allows the V86MMGR to be
				    ; replaced via an INT 2F device load without
				    ; having to modify SYSTEM.INI.
	call	EMM_Real_Init
	jc	short V86MMGR_Fatal
	ret

V86MMGR_Fatal:
	mov	ax, Abort_Win386_Load OR No_Fail_Message
V86MMGR_Fatal2:
	xor	bx, bx
	xor	edx, edx
	xor	si, si
	ret

V86MMGR_NoLoad:
	mov	ax, Abort_Device_Load OR No_Fail_Message
	jmp	short V86MMGR_Fatal2

EndProc V86MMGR_init

VxD_REAL_INIT_ENDS

	END	V86MMGR_Init
