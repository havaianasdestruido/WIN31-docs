PAGE 58,132
;******************************************************************************
TITLE XMS.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	XMS.ASM -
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
	INCLUDE xmsdef.inc
	INCLUDE pageswap.inc
	INCLUDE emmimprt.inc
	INCLUDE int2fapi.inc
	INCLUDE v86mmgr.inc

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

Extrn	V86MMGR_Sim_V86_Far_Call:near

VxD_CODE_ENDS


VxD_DATA_SEG

Extrn	V86_CB_Offset:dword
Extrn	Sys_NUL_Page_Handle:dword
Extrn	VMPagesArr:byte
Extrn	EMM_Global_Import_Ptr:dword
Extrn	GlobalV86MFlags:dword

IFDEF DEBUG
Extrn	XMSCurLogStruc:dword
ENDIF

ALIGN 4

;
; XMS function dispatch table
;
XMSDispatch	label	DWORD
	dd	offset32 GetVersion	   ; 0
	dd	offset32 AllocateHMA	   ; 1
	dd	offset32 ReleaseHMA	   ; 2
	dd	offset32 GlobalA20Ena	   ; 3
	dd	offset32 GlobalA20Dis	   ; 4
	dd	offset32 LocalA20Ena	   ; 5
	dd	offset32 LocalA20Dis	   ; 6
	dd	offset32 QueryA20	   ; 7
	dd	offset32 GetFreeExt	   ; 8
	dd	offset32 AllocateExtBlk    ; 9
	dd	offset32 FreeExtBlk	   ; A
	dd	offset32 MoveExtBlk	   ; B
	dd	offset32 LockExtBlk	   ; C
	dd	offset32 UnlockExtBlk	   ; D
	dd	offset32 GetExtInfo	   ; E
	dd	offset32 ReallocExtBlk	   ; F
	dd	offset32 AllocUMB	   ; 10
	dd	offset32 ReleaseUMB	   ; 11

MAX_XMS_FUNCTION	EQU	($ - XMSDispatch)/4

;
; Pointers and counts for xMS parts of paging import (set by EMM driver)
;
	public	xMS_Imprt_Cnt,xMS_Imprt_Ptr
xMS_Imprt_Cnt		dd	0
xMS_Imprt_Ptr		dd	0FFFFFFFFh
	public	UMB_Imprt_Cnt,UMB_Imprt_Ptr
UMB_Imprt_Cnt		dd	0
UMB_Imprt_Ptr		dd	0FFFFFFFFh

	public	FreeUMB_Imprt_Cnt,FreeUMB_Imprt_Ptr
FreeUMB_Imprt_Cnt	dd	0
FreeUMB_Imprt_Ptr	dd	0FFFFFFFFh

	public	Imprt_Vend_Ptr,Imprt_Prod_Ptr
Imprt_Vend_Ptr		dd	0FFFFFFFFh
Imprt_Prod_Ptr		dd	0FFFFFFFFh

;
; CS:IP of OUR XMS driver
;
		public	XMSCallCSIP
XMSCallCSIP		dd	0

;
; CS:IP of resident XMS driver
;
	public	ResidentXMSCallCSIP,ResidentXMSLinAddr
ResidentXMSCallCSIP	dd	0
ResidentXMSLinAddr	dd	0

;
; Chain for PM XMS hook that will say XMS is not present
;
	public	Next_I2F_CS,Next_I2F_EIP
Next_I2F_CS		dd	?
Next_I2F_EIP		dd	?

;
; A20 enable count BEFORE WIN386 was loaded
;
	public	Global_A20_Enable_Cnt
Global_A20_Enable_Cnt	dd	0FFFFFFFFh

;
; Info about resident XMS handles
;
	public	NumResidentHandles
NumResidentHandles	dd	0

;
; List handle for XMS base structures
;
	public	XMSBaseStrucListHnd
XMSBaseStrucListHnd	dd	0

	public	ResXMSHndInfBase,OurResXMSHndBase,ResXMSHndCnt
ResXMSHndInfBase	dd	0
OurResXMSHndBase	dd	0
ResXMSHndCnt		dd	0

;;;;ResXMSVer		    dw	    0

;
; Info about FREE UMBs available at startup
;
	public	FreeUMBBase,FreeUMBBaseCnt,FreeUMBsAlloced
FreeUMBBase		db	(MAXBASEFREEUMBS * (SIZE UMBBase_Hand)) dup (0)
FreeUMBBaseCnt		db	0
FreeUMBsAlloced 	db	0		; !=0 if we called resident to alloc

;
; Buffer to hold info from XMS header we patch so we can restore it at exit
;
	public	ResidentXMSRestoreData,Tmp_Hook_Installed
ResidentXMSRestoreData	db	5 DUP(0)

Tmp_Hook_Installed	db	0

VxD_DATA_ENDS


VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_IDATA_SEG

Extrn	XMS_UMB_Err:byte
Extrn	XMS_UMB_ErrMono:byte
Extrn	MonoGagSeg:byte
Extrn	NotMonoGagSeg:byte
Extrn	MyVDD_2nd_Ini:byte
Extrn	ResidentXMSHookCSIP:dword

VxD_IDATA_ENDS

VxD_ICODE_SEG

VxD_ICODE_ENDS

VxD_CODE_SEG

;******************************************************************************
;
;   NAME: V86MMGR_XMS_RemoveHooks
;
;   DESCRIPTION: Remove the tmp XMS hook if still present
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	NOTHING
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_XMS_RemoveHooks, PUBLIC

	pushad
	pushfd
	xor	al,al
	xchg	al,[Tmp_Hook_Installed]
	or	al,al
	jz	short XMSENoTHook
    ;
    ; NOTE: If the Tmp hook is still in, the INIT segments have not been
    ;	discarded so this ref to ResidentXMSHookCSIP is OK.
    ;
	mov	eax,[ResidentXMSHookCSIP]

	VMMCall Remove_V86_Break_Point

XMSENoTHook:
	call	V86MMGR_XMS_DeInstall

	popfd
	popad
	ret

EndProc V86MMGR_XMS_RemoveHooks


;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_Sys_Exit
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM1 handle
;
;   EXIT:
;       CF set if error
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_XMS_Sys_Exit, PUBLIC

	pushad

	Assert_VM_Handle ebx

	xor	al,al
	xchg	al,[Tmp_Hook_Installed]
	or	al,al
	jz	short XMSSENoTHook
    ;
    ; NOTE: If the Tmp hook is still in, the INIT segments have not been
    ;	discarded so this ref to ResidentXMSHookCSIP is OK.
    ;
	mov	eax,[ResidentXMSHookCSIP]

	VMMCall Remove_V86_Break_Point

XMSSENoTHook:

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec

	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
    ;
    ; Free the UMBs we allocated from the resident driver
    ;
	cmp	[FreeUMBsAlloced],0
	je	short NoUMBDealloc
	mov	esi,offset32 FreeUMBBase
	movzx	ecx,[FreeUMBBaseCnt]
	jecxz	short NoUMBDealloc
DoUMBDeallo:
	movzx	eax,[esi.UMBBase_TrueStrtSeg]
	mov	[ebp.Client_DX],ax
	mov	[ebp.Client_AH],11h
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	add	esi,SIZE UMBBase_Hand
	loop	DoUMBDeallo
NoUMBDealloc:
    ;
    ; Free the handles we allocated from the resident driver
    ;
	cmp	[xMS_Imprt_Cnt],0
	jne	short SkipFree
	mov	esi,[OurResXMSHndBase]
	mov	ecx,[ResXMSHndCnt]
	jecxz	SkipFree
	xor	edi,edi
	dec	edi
RestHandles:
	cld
	lodsw
	inc	ax
	jz	short NoRestHand
	dec	ax
	mov	[ebp.Client_DX],ax
	mov	[ebp.Client_AH],0Ah
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

IFDEF DEBUG
	cmp	[ebp.Client_AX],1
	je	short OKFrDeb10
	mov	al,[ebp.Client_BL]
	mov	dx,[ebp.Client_DX]
	debug_out "Free XMS handle #DX failed, error #AL"
OKFrDeb10:
ENDIF
	mov	word ptr [esi-2],di
NoRestHand:
	loop	RestHandles
SkipFree:
    ;
    ; Unlock those global handles we locked
    ;
	mov	esi,[ResXMSHndInfBase]
	mov	ecx,[ResXMSHndCnt]
	jecxz	UnLkDone
UndoLockLp:
	testmem [esi.XMS_Glbl_Flags],XMS_Glbl_F_Inuse
	jz	short SkipUnLk
	push	ecx
	movzx	ecx,[esi.XMS_Glbl_Lock_Cnt]
	jecxz	short SkipUnLkP
UnlkLp:
	mov	ax,[esi.XMS_Glbl_Handle]
	mov	[ebp.Client_DX],ax
	mov	[ebp.Client_AH],0Dh
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	cmp	[ebp.Client_AX],1
IFDEF DEBUG
	je	short OKUnlDeb10
	mov	al,[ebp.Client_BL]
	mov	dx,[ebp.Client_DX]
	debug_out "Unlock XMS handle #DX failed, error #AL"
OKUnlDeb10:
ENDIF
	jne	short SkipUnLkP
	dec	[esi.XMS_Glbl_Lock_Cnt]
	loop	UnlkLp
SkipUnLkP:
	clrflag [esi.XMS_Glbl_Flags], XMS_Glbl_F_Inuse
	pop	ecx
SkipUnLk:
	add	esi,SIZE XMS_GlobalInfo
	loop	UndoLockLp

UnLkDone:
	VMMCall End_Nest_Exec

	Pop_Client_State

	popad
	clc
	ret

EndProc V86MMGR_XMS_Sys_Exit

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_VM_Critical_Init
;
;   DESCRIPTION:
;	Set up the initial wrap and UMB state for a VM
;
;	NOTE: That other devices (DOSMGR) rely on the fact that the V86MMGR
;	      sets up the UMB mapping ONCE at VM_Critical_Init. These devices
;	      will "map over" UMBs as part of VM_Init to set up their stuff.
;
;	      Also, for the SYS VM, this is called at Device_Critical_Init
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;       CF set if error
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_XMS_VM_Critical_Init, PUBLIC

	pushad
    ;
    ; Set initial wrap state correctly. Remember that the MMGR creates
    ;	VMs initially with WRAP ON.
    ;
	xor	eax,eax
	dec	eax
	cmp	[Global_A20_Enable_Cnt],eax
	jz	short NoXMS2
	inc	eax
	cmp	[Global_A20_Enable_Cnt],eax
	mov	eax,MMGRHMADisable
	jz	short SetWrap
	mov	eax,MMGRHMAEnable
	testmem [GlobalV86MFlags],Global_HMA
IFDEF DEBUG
	jnz	short XMSVMID10
	debug_out "XMS Global_A20_Enable_Cnt != 0, no global HMA?????"
XMSVMID10:
ENDIF
	jz	short SetWrap
	or	eax,MMGRHMAPhysical
SetWrap:

	VMMCall _MMGR_Toggle_HMA,<ebx,eax>

	or	eax,eax
IFDEF DEBUG
	jnz	short XMSCID10
	debug_out "_MMGR_Toggle_HMA failed V86MMGR_XMS_VM_Critical_Init"
XMSCID10:
ENDIF
	jz	XMCIFail
NoXMS2:
    ;
    ; Import UMBs by setting up the mapping for them in the new VM
    ;
	cmp	[UMB_Imprt_Cnt],0		; Any UMBs?
	je	XMCIDoneOK			; Nope
	mov	edi,[EMM_Global_Import_Ptr]
	lea	edi,[edi.EMM_Import_Cntxt]

	VMMCall _GetLastV86Page

	inc	eax
	and	eax,NOT(3)			; Round down to 16k boundary
	push	eax
	mov	ecx,eax

	P4kPageNumToImpCntxtPtr ecx,edi

IFDEF DEBUG
	jnc	short XMSCID15
	debug_out "Start page for UMB scan not 16k aligned V86MMGR_XMS_VM_Critical_Init"
XMSCID15:
ENDIF
	mov	edi,ecx
	pop	edx				; First page number
	mov	ecx,100h
	sub	ecx,edx
	shr	ecx,2				; Number of contexts to look at
   ;
   ; The shipping version of QEMM 5.10 incorrectly sets the UMB index value
   ;	to 0FFh. They assume that the first UMB context will index the
   ;	first UMB structure, the second UMB context, the second UMB structure
   ;	etc.
   ;
	xor	eax,eax 			; init bogus UMB index to 0
						;  for broken busted QEMM 5.10.
LookForUMBs:
	push	eax
	testmem [edi.Import_Cntxt_Flags],I_Ctxt_F_UMBPg0
	jz	NotUMBIn0
	push	ecx
	push	edx
	mov	eax,edx

	GlobalPageToVMPPtr eax,esi

	testmem [eax.V86_Flags],(V86_MapperInUse)   ; Grabbed by mapper?
	jnz	DEBFAR NotUMBIn0P		; Yes, ignore UMB mapping

	VMMCall Test_SYS_VM_Handle

	je	short SetUMB0
    ;
    ; Check to see if this is a UMB that we just want to ignore
    ;
	testmem [eax.V86_Flags],(V86_XMSInUse)	; Silly UMB?
	jz	DEBFAR NotUMBIn0P		; Yes, ignore
	jmp	short SkipBitSet0

SetUMB0:
	testmem [eax.V86_Flags],(V86_V86Owned)	; Already assigned?
	pushfd
	setflag [eax.V86_Flags],(V86_UMBPg+V86_XMSInUse+V86_V86Owned)
	popfd
	jnz	short SkipBitSet0		; Already assigned, skip assign
	push	edx

	VMMCall _Assign_Device_V86_Pages,<edx,1,0,0>

	pop	edx
	or	eax,eax
IFDEF DEBUG
	jnz	short GXID10
	debug_out "Could not assign UMB import page 0 V86MMGR_XMS_VM_Critical_Init"
GXID10:
ENDIF
	jz	XMCIAssgnFail
SkipBitSet0:
	movzx	eax,[edi.Import_Cntxt_UMB_Indx]
	cmp	al,0FFh 			; Broken busted QEMM 5.10?
	jne	short NotQEMM0			; No
	mov	eax,dword ptr [esp+8]
NotQEMM0:
	cmp	eax,[UMB_Imprt_Cnt]
IFDEF DEBUG
	jb	short OORP0
	debug_out "UMB index out of range UMB pg 0 V86MMGR_XMS_VM_Critical_Init"
OORP0:
ENDIF
	jae	XMCIFailP3
	mov	ecx, SIZE XMS_Import_UMB_Map
	mul	ecx
	add	eax,[UMB_Imprt_Ptr]
	mov	eax,[eax.Import_UMB_Page0]
	pop	edx
	push	edx

	VMMCall _PhysIntoV86,<eax,ebx,edx,1,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short GXID20
	debug_out "Could not map UMB import page 0 into V86 V86MMGR_XMS_VM_Critical_Init"
GXID20:
ENDIF
	jz	XMCIFailP3
NotUMBIn0P:
	pop	edx
	pop	ecx
NotUMBIn0:
	inc	edx
	testmem [edi.Import_Cntxt_Flags],I_Ctxt_F_UMBPg1
	jz	NotUMBIn1
	push	ecx
	push	edx
	mov	eax,edx

	GlobalPageToVMPPtr eax,esi

	testmem [eax.V86_Flags],(V86_MapperInUse)   ; Grabbed by mapper?
	jnz	DEBFAR NotUMBIn1P		; Yes, ignore UMB mapping

	VMMCall Test_SYS_VM_Handle

	je	short SetUMB1
    ;
    ; Check to see if this is a UMB that we just want to ignore
    ;
	testmem [eax.V86_Flags],(V86_XMSInUse)	; Silly UMB page?
	jz	DEBFAR NotUMBIn1P		; Yes, ignore
	jmp	short SkipBitSet1

SetUMB1:
	testmem [eax.V86_Flags],(V86_V86Owned)	; Already assigned?
	pushfd
	setflag [eax.V86_Flags],(V86_UMBPg+V86_XMSInUse+V86_V86Owned)
	popfd
	jnz	short SkipBitSet1		; Already assigned, skip assign
	push	edx

	VMMCall _Assign_Device_V86_Pages,<edx,1,0,0>

	pop	edx
	or	eax,eax
IFDEF DEBUG
	jnz	short GXID30
	debug_out "Could not assign UMB import page 1 V86MMGR_XMS_VM_Critical_Init"
GXID30:
ENDIF
	jz	XMCIAssgnFail
SkipBitSet1:
	movzx	eax,[edi.Import_Cntxt_UMB_Indx]
	cmp	al,0FFh 			; Broken busted QEMM 5.10?
	jne	short NotQEMM1			; No
	mov	eax,dword ptr [esp+8]
NotQEMM1:
	cmp	eax,[UMB_Imprt_Cnt]
IFDEF DEBUG
	jb	short OORP1
	debug_out "UMB index out of range UMB pg 1 V86MMGR_XMS_VM_Critical_Init"
OORP1:
ENDIF
	jae	XMCIFailP3
	mov	ecx, SIZE XMS_Import_UMB_Map
	mul	ecx
	add	eax,[UMB_Imprt_Ptr]
	mov	eax,[eax.Import_UMB_Page1]
	pop	edx
	push	edx

	VMMCall _PhysIntoV86,<eax,ebx,edx,1,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short GXID40
	debug_out "Could not map UMB import page 1 into V86 V86MMGR_XMS_VM_Critical_Init"
GXID40:
ENDIF
	jz	XMCIFailP3
NotUMBIn1P:
	pop	edx
	pop	ecx
NotUMBIn1:
	inc	edx
	testmem [edi.Import_Cntxt_Flags],I_Ctxt_F_UMBPg2
	jz	NotUMBIn2
	push	ecx
	push	edx
	mov	eax,edx

	GlobalPageToVMPPtr eax,esi

	testmem [eax.V86_Flags],(V86_MapperInUse)   ; Grabbed by mapper?
	jnz	NotUMBIn2P			    ; Yes, ignore UMB mapping

	VMMCall Test_SYS_VM_Handle

	je	short SetUMB2
    ;
    ; Check to see if this is a UMB that we just want to ignore because of
    ;	EMM386 VDD randomness (V86_XMSInUse is clear)
    ;
	testmem [eax.V86_Flags],(V86_XMSInUse)	; Silly UMB page from EMM386?
	jz	NotUMBIn2P			; Yes, ignore
	jmp	DEBFAR SkipBitSet2

SetUMB2:
	testmem [eax.V86_Flags],(V86_V86Owned)	; Already assigned?
	pushfd
	setflag [eax.V86_Flags],(V86_UMBPg+V86_XMSInUse+V86_V86Owned)
	popfd
	jnz	short SkipBitSet2		; Already assigned, skip assign
	push	edx
	push	eax

	VMMCall _Assign_Device_V86_Pages,<edx,1,0,0>

	pop	ecx
	pop	edx
	or	eax,eax
	jnz	short SkipBitSet2
	cmp	edx,000C6h			; Special VDD screw up page?
	jne	short IsBad2
   ;
   ; old versions of EMM386 have a problem in that they mark C6 and C7 as
   ;	UMB pages even though there isn't really a UMB in them. Many VDDs
   ;	want to claim these pages. If the import is from EMM386 we will
   ;	simply mark these UMB pages as "bad" by clearing the V86_XMSInUse
   ;	bit and ignore them.
   ;
	mov	eax,[Imprt_Prod_Ptr]
	inc	eax
	jz	short IsBad2
	dec	eax
	cmp	dword ptr [eax],"3MME"
	jne	short IsBad2
	cmp	word ptr [eax.4],"68"
%OUT EMM386 Version bind for ignore c6,c7 check????
	jne	short IsBad2
	trace_out "Ignoring UMB import page C6h V86MMGR_XMS_VM_Critical_Init"
	clrflag [ecx.V86_Flags],(V86_UMBPg+V86_XMSInUse+V86_V86Owned)
	setflag [ecx.V86_Flags], V86_GlobalPg
	jmp	DEBFAR NotUMBIn2P

IsBad2:
	debug_out "Could not assign UMB import page 2 V86MMGR_XMS_VM_Critical_Init"
	jmp	XMCIAssgnFail

SkipBitSet2:
	movzx	eax,[edi.Import_Cntxt_UMB_Indx]
	cmp	al,0FFh 			; Broken busted QEMM 5.10?
	jne	short NotQEMM2			; No
	mov	eax,dword ptr [esp+8]
NotQEMM2:
	cmp	eax,[UMB_Imprt_Cnt]
IFDEF DEBUG
	jb	short OORP2
	debug_out "UMB index out of range UMB pg 2 V86MMGR_XMS_VM_Critical_Init"
OORP2:
ENDIF
	jae	XMCIFailP3
	mov	ecx, SIZE XMS_Import_UMB_Map
	mul	ecx
	add	eax,[UMB_Imprt_Ptr]
	mov	eax,[eax.Import_UMB_Page2]
	pop	edx
	push	edx

	VMMCall _PhysIntoV86,<eax,ebx,edx,1,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short GXID60
	debug_out "Could not map UMB import page 2 into V86 V86MMGR_XMS_VM_Critical_Init"
GXID60:
ENDIF
	jz	XMCIFailP3
NotUMBIn2P:
	pop	edx
	pop	ecx
NotUMBIn2:
	inc	edx
	testmem [edi.Import_Cntxt_Flags],I_Ctxt_F_UMBPg3
	jz	NotUMBIn3
	push	ecx
	push	edx
	mov	eax,edx

	GlobalPageToVMPPtr eax,esi

	testmem [eax.V86_Flags],(V86_MapperInUse)  ; Grabbed by mapper?
	jnz	NotUMBIn3P			; Yes, ignore UMB mapping

	VMMCall Test_SYS_VM_Handle

	je	short SetUMB3
    ;
    ; Check to see if this is a UMB that we just want to ignore because of
    ;	EMM386 VDD randomness (V86_XMSInUse is clear)
    ;
	testmem [eax.V86_Flags],(V86_XMSInUse)	; Silly UMB page from EMM386?
	jz	NotUMBIn3P			; Yes, ignore
	jmp	DEBFAR SkipBitSet3

SetUMB3:
	testmem [eax.V86_Flags],(V86_V86Owned)	; Already assigned?
	pushfd
	setflag [eax.V86_Flags],(V86_UMBPg+V86_XMSInUse+V86_V86Owned)
	popfd
	jnz	short SkipBitSet3		; Already assigned, skip assign
	push	edx
	push	eax

	VMMCall _Assign_Device_V86_Pages,<edx,1,0,0>

	pop	ecx
	pop	edx
	or	eax,eax
	jnz	short SkipBitSet3
	cmp	edx,000C7h			; Special VDD screw up page?
	jne	short IsBad3
   ;
   ; old versions of EMM386 have a problem in that they mark C6 and C7 as
   ;	UMB pages even though there isn't really a UMB in them. Many VDDs
   ;	want to claim these pages. If the import is from EMM386 we will
   ;	simply mark these UMB pages as "bad" by clearing the V86_XMSInUse
   ;	bit and ignore them.
   ;
	mov	eax,[Imprt_Prod_Ptr]
	inc	eax
	jz	short IsBad3
	dec	eax
	cmp	dword ptr [eax],"3MME"
	jne	short IsBad3
	cmp	word ptr [eax.4],"68"
%OUT EMM386 Version bind for ignore c6,c7 check????
	jne	short IsBad3
	trace_out "Ignoring UMB import page C7h V86MMGR_XMS_VM_Critical_Init"
	clrflag [ecx.V86_Flags],(V86_UMBPg+V86_XMSInUse+V86_V86Owned)
	setflag [ecx.V86_Flags], V86_GlobalPg
	jmp	DEBFAR NotUMBIn3P

IsBad3:
	debug_out "Could not assign UMB import page 3 V86MMGR_XMS_VM_Critical_Init"
	jmp	DEBFAR XMCIAssgnFail

SkipBitSet3:
	movzx	eax,[edi.Import_Cntxt_UMB_Indx]
	cmp	al,0FFh 			; Broken busted QEMM 5.10?
	jne	short NotQEMM3			; No
	mov	eax,dword ptr [esp+8]
NotQEMM3:
	cmp	eax,[UMB_Imprt_Cnt]
IFDEF DEBUG
	jb	short OORP3
	debug_out "UMB index out of range UMB pg 3 V86MMGR_XMS_VM_Critical_Init"
OORP3:
ENDIF
	jae	XMCIFailP3
	mov	ecx, SIZE XMS_Import_UMB_Map
	mul	ecx
	add	eax,[UMB_Imprt_Ptr]
	mov	eax,[eax.Import_UMB_Page3]
	pop	edx
	push	edx

	VMMCall _PhysIntoV86,<eax,ebx,edx,1,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short GXID80
	debug_out "Could not map UMB import page 3 into V86 V86MMGR_XMS_VM_Critical_Init"
GXID80:
ENDIF
	jz	XMCIFailP3
NotUMBIn3P:
	pop	edx
	pop	ecx
NotUMBIn3:
	inc	edx
	pop	eax			; Recover bogus QEMM UMB index
	testmem [edi.Import_Cntxt_Flags],I_Ctxt_F_UMBPg0+I_Ctxt_F_UMBPg1+I_Ctxt_F_UMBPg2+I_Ctxt_F_UMBPg3
	jz	short NoIncIndx
	inc	eax
NoIncIndx:
	add	edi,SIZE EMM_Import_Context
	dec	ecx
	jnz	LookForUMBs
XMCIDoneOK:
	clc
XMCIDone:
	popad
	ret

;
; We know we are in the SYS VM init part here so we just fatal error
;
XMCIAssgnFail:
	call	V86MMGR_XMS_RemoveHooks
	shl	edx,8			; Page to segment
	cmp	edx,0B000h
	jb	short NotMonoGag
	cmp	edx,0B700h
	ja	short NotMonoGag
	push	edx
	xor	esi,esi
	mov	edi,offset32 MyVDD_2nd_Ini
	VMMCall Get_Profile_Boolean
	pop	edx
	jc	short DoMono
	jz	short DoMono
	or	eax,eax
	jz	short NotMonoGag
DoMono:
	mov	esi,offset32 XMS_UMB_ErrMono
	mov	edi,offset32 MonoGagSeg
	jmp	short SetSegmnt

NotMonoGag:
	mov	esi,offset32 XMS_UMB_Err
	mov	edi,offset32 NotMonoGagSeg
SetSegmnt:
	mov	ecx,4
	rol	edx,16		; Shift low 16 bits into high 16 bits.
PutSeg:
	rol	edx,4
	mov	al,dl
	and	al,0Fh
	cmp	al,0Ah
	jae	short HexDig
	add	al,'0'
	jmp	short PutDig

HexDig:
	add	al,'A' - 0Ah
PutDig:
	cld
	stosb
	loop	PutSeg
	FATAL_ERROR <esi>

XMCIFailP3:
	add	esp,4*3
XMCIFail:
	mov	eax,GSDVME_InsMemV86Hi
	xor	edx,edx
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	stc
	jmp	XMCIDone

EndProc V86MMGR_XMS_VM_Critical_Init

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_DeInstall - Called at SYS_Critical_Exit
;
;   DESCRIPTION:
;	Deinstall the XMS hook
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear
;
;   USES:
;	Flags,EAX,EDX
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_XMS_DeInstall, PUBLIC

	pushfd
	mov	eax,[ResidentXMSLinAddr]
	or	eax,eax
	jz	short SkipIt
	cmp	dword ptr [ResidentXMSRestoreData],0
	je	short SkipIt
IFDEF DEBUG
	mov	edx,[XMSCallCSIP]
	or	edx,edx
	jz	short XMDID10
	movzx	ecx,dx
	shr	edx,16
	shl	edx,4
	add	edx,ecx
	Begin_Touch_1st_Meg
	cmp	byte ptr [edx],0EBh	; Near JUMP
	End_Touch_1st_Meg
	je	short XMDID10
	debug_out "WARNING: DeInstall of XMS but my header has been patched V86MMGR_XMS_DeInstall"
XMDID10:
ENDIF
	cli
	xor	ecx,ecx
	xchg	ecx,dword ptr [ResidentXMSRestoreData]
	Begin_Touch_1st_Meg
	mov	dword ptr [eax],ecx
	xor	cl,cl
	xchg	cl,[ResidentXMSRestoreData+4]
	mov	byte ptr [eax+4],cl
	End_Touch_1st_Meg
SkipIt:
	mov	edx,[Global_A20_Enable_Cnt]
	inc	edx
	jz	short SkipIt2
	dec	edx
	testmem [GlobalV86MFlags],(Global_HMA+Local_HMAA20)
	jz	short SetIt

	VMMCall Get_SYS_VM_Handle

	mov	esi,[V86_CB_Offset]
	or	esi,esi
	jz	short SetIt
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	or	edi,edi 		; Clears carry
	jz	short SetIt
	movzx	edx,[edi.A20EnableCount]
SetIt:
	xor	ecx,ecx
	dec	ecx			; Set Function

	VMMCall GetSet_HMA_Info

SkipIt2:
	popfd
	clc
	ret

EndProc V86MMGR_XMS_DeInstall

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_VM_Not_Executable
;
;   DESCRIPTION:
;	VM is bye bye, free all of his XMS related handles
;	This is also called by Destroy_VM.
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

BeginProc V86MMGR_XMS_VM_Not_Executable, PUBLIC

	pushad

	Assert_VM_Handle ebx

	xor	eax,eax
	xchg	eax,[ebx.esi.V86_CB_XMSLocUMBHnd]
	or	eax,eax
	jz	short NoLocUMBs

	VMMCall _PageFree,<eax,0>

NoLocUMBs:
	xor	eax,eax
	mov	[ebx.esi.V86_CB_MinXMSPoolCrSz4k],eax
	mov	[ebx.esi.V86_CB_MinXMSPoolOrSz4k],eax
	xchg	eax,[ebx.esi.V86_CB_MinXMSPoolHand]
	or	eax,eax
	jz	short NoMinPool

	VMMCall _PageFree,<eax,0>

NoMinPool:
	xor	edi,edi
	xchg	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	or	edi,edi
	jz	DEBFAR NoXMSThisVM
	btr	[edi.XMSFlags],HasLocalHMABit
	jnc	short NoHMAThisVM

	VMMCall _PageFree,<[edi.HMAW386Hand],0>

NoHMAThisVM:
	testmem [GlobalV86MFlags],Global_HMA
	jnz	short NoResetWrap

	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMADisable>

IFDEF DEBUG
	or	eax,eax
	jnz	short NED10
	debug_out "_MMGR_Toggle_HMA failed V86MMGR_XMS_VM_Not_Executable"
NED10:
ENDIF
NoResetWrap:
	lea	esi,[edi.XMSHandleTable]
	mov	ecx,MAX_XMS_HANDLES_PER_VM
FreeHandles:
	cld
	lodsd
	or	eax,eax
	jz	short NoHandFre
	testmem [eax.HandFlgs],HF_IsZeroLength
	jnz	short SkipHandFre
	push	ecx
	push	eax

	VMMCall _PageFree,<[eax.W386MemHand],0>

	pop	eax
	pop	ecx
SkipHandFre:
	push	ecx

	VMMCall _HeapFree,<eax,0>

	pop	ecx
NoHandFre:
	loop	FreeHandles

	mov	eax,edi
	mov	esi,[XMSBaseStrucListHnd]

	VMMCall List_Deallocate

NoXMSThisVM:
	popad
	ret

EndProc V86MMGR_XMS_VM_Not_Executable

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_Suspend_VM
;
;   DESCRIPTION:
;	Unlock the locked XMS stuff so that it can be paged out if needed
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

BeginProc V86MMGR_XMS_Suspend_VM, PUBLIC

	pushad
	mov	esi,[V86_CB_Offset]
	mov	edi,[ebx.esi.V86_CB_XMSLocUMBHnd]
	or	edi,edi
	jz	short XMSSusLUMBNtLck
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	short XMSSusLUMBNtLck

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>

XMSSusLUMBNtLck:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSSusNoMinPool

	mov	edi,[ebx.esi.V86_CB_MinXMSPoolHand]
	or	edi,edi
	jz	short XMSSusNoMinPool

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>

XMSSusNoMinPool:
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	or	edi,edi
	jz	short XMSSusDone
	testmem [edi.XMSFlags],HasLocalHMA
	jz	short XMSSusCont

	VMMCall _PageUnlock,<[edi.HMAW386Hand],16,0,PageLockedIfDP>

XMSSusCont:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSSusDone
	lea	esi,[edi.XMSHandleTable]
	mov	ecx,MAX_XMS_HANDLES_PER_VM
XMSSusUnlockHandles:
	cld
	lodsd
	or	eax,eax
	jz	short XMSSusNoHand
	testmem [eax.HandFlgs],HF_IsZeroLength
	jnz	short XMSSusNoHand
	push	ecx

	VMMCall _PageUnlock,<[eax.W386MemHand],[eax.HandSize4k],0,0>

	pop	ecx
XMSSusNoHand:
	loop	XMSSusUnlockHandles
XMSSusDone:
	popad
	clc
	ret

EndProc V86MMGR_XMS_Suspend_VM

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_Resume_VM
;
;   DESCRIPTION:
;	Relock the locked XMS stuff.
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

BeginProc V86MMGR_XMS_Resume_VM, PUBLIC

	pushad
	mov	esi,[V86_CB_Offset]
	mov	edi,[ebx.esi.V86_CB_XMSLocUMBHnd]
	or	edi,edi
	jz	short XMSResLUMBNtLck
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	short XMSResLUMBNtLck

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageLock,<edi,eax,0,0>

	or	eax,eax
	jz	XMSResDoneErr
XMSResLUMBNtLck:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSResNoMinPool

	mov	edi,[ebx.esi.V86_CB_MinXMSPoolHand]
	or	edi,edi
	jz	short XMSResNoMinPool

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageLock,<edi,eax,0,0>

	or	eax,eax
	jz	XMSResDoneUndoUMB
XMSResNoMinPool:
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	or	edi,edi
	jz	XMSResDone			; Carry clear if jump
	testmem [edi.XMSFlags],HasLocalHMA
	jz	short XMSResCont

	VMMCall _PageLock,<[edi.HMAW386Hand],16,0,PageLockedIfDP>

	or	eax,eax
	jz	XMSResDoneUndoMin
XMSResCont:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	XMSResDone			; Carry clear if jump
	lea	esi,[edi.XMSHandleTable]
	mov	ecx,MAX_XMS_HANDLES_PER_VM
XMSResLockHandles:
	cld
	lodsd
	or	eax,eax
	jz	short XMSResNoHand
	testmem [eax.HandFlgs],HF_IsZeroLength
	jnz	short XMSResNoHand
	push	ecx

	VMMCall _PageLock,<[eax.W386MemHand],[eax.HandSize4k],0,0>

	pop	ecx
	or	eax,eax
	jz	short XMSResDoneUndoHandles
XMSResNoHand:
	loop	XMSResLockHandles
	clc
	jmp	XMSResDone

XMSResDoneUndoHandles:
	sub	ecx,MAX_XMS_HANDLES_PER_VM
	neg	ecx
	jecxz	XMSResDoneUndoHMA
	lea	esi,[edi.XMSHandleTable]
XMSResUndoHand:
	cld
	lodsd
	or	eax,eax
	jz	short XMSResUndoNoHand
	testmem [eax.HandFlgs],HF_IsZeroLength
	jnz	short XMSResUndoNoHand
	push	ecx

	VMMCall _PageUnlock,<[eax.W386MemHand],[eax.HandSize4k],0,0>

	pop	ecx
XMSResUndoNoHand:
	loop	XMSResUndoHand
XMSResDoneUndoHMA:
	mov	esi,[V86_CB_Offset]
	testmem [edi.XMSFlags],HasLocalHMA
	jz	short XMSResDoneUndoMin

	VMMCall _PageUnlock,<[edi.HMAW386Hand],16,0,PageLockedIfDP>

XMSResDoneUndoMin:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSResDoneUndoUMB

	mov	edi,[ebx.esi.V86_CB_MinXMSPoolHand]
	or	edi,edi
	jz	short XMSResDoneUndoUMB

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnlock,<edi,eax,0,0>

XMSResDoneUndoUMB:
	mov	edi,[ebx.esi.V86_CB_XMSLocUMBHnd]
	or	edi,edi
	jz	short XMSResDoneErr
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jz	short XMSResDoneErr

	VMMCall _PageGetSizeAddr,<edi,0>

	VMMCall _PageUnLock,<edi,eax,0,0>

XMSResDoneErr:
	stc
XMSResDone:
	popad
	ret

EndProc V86MMGR_XMS_Resume_VM

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_Call
;
;   DESCRIPTION:
;	This is the XMS entry point for calls
;
;   ENTRY:
;	EBX = VM Handle
;	ebp -> client frame of XMS Call
;
;   EXIT:
;	Per call
;
;   USES:
;	Per call, but in general, All but SEGS,EBP
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_XMS_Call, PUBLIC

	mov	esi,[V86_CB_Offset]
IFDEF DEBUG
Extrn	XMS_Log_In:near
	push	[XMSCurLogStruc]
	call	XMS_Log_In
ENDIF
	movzx	eax,[ebp.Client_AH]
	cmp	eax,MAX_XMS_FUNCTION
	jae	short XMS_Inv_FUNC_Call
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_SetXMSLimit
	jz	short SetDefXMSLimit
XMSLimitSet:
	call	XMSDispatch[eax*4]
XMS_Call_Done:
IFDEF DEBUG
Extrn	XMS_Log_Out:near
	call	XMS_Log_Out
	pop	[XMSCurLogStruc]
ENDIF
	jc	short ResidentChain
	VMMCall Simulate_Far_Ret
	ret

ResidentChain:
	mov	ecx,[ResidentXMSCallCSIP]
	movzx	edx, cx
	shr	ecx, 10h
	VMMjmp	Simulate_Far_Jmp

XMS_Inv_FUNC_Call:
	call	XMS_Inv_FUNC
	jmp	short XMS_Call_Done

XMS_Inv_FUNC:
	mov	[ebp.Client_BL], INVALID_FUNCTION
XMS_Set_Common_Error:
	mov	[ebp.Client_AX], 0
	clc
	ret

SetDefXMSLimit:
	setflag [ebx.esi.V86_CB_XMSEMSFlags], V86_CB_F_SetXMSLimit
	mov	[ebx.esi.V86_CB_MinXMSPages], DEFAULT_MIN_XMS_4K_PGS
	mov	[ebx.esi.V86_CB_MaxXMSPages], DEFAULT_MAX_XMS_4K_PGS
	jmp	short XMSLimitSet

EndProc V86MMGR_XMS_Call

;******************************************************************************
;
;   XMS_Int_2F_PM
;
;   DESCRIPTION:    int 2Fh hooker to virtualize XMS driver functions from
;			protect mode
;
;		WE SAY NO XMS DRIVER.......
;
;   ENTRY:	    ebp points to client frame
;		    ds, es -> DGROUP
;
;   EXIT:	    Carry set if handler didn't handle the int
;
;   USES:	    can use anything
;
;==============================================================================

BeginProc XMS_Int_2F_PM, PUBLIC, High_Freq

	cmp	[ebp.Client_AH], 43h		; Q: For us?
	je	SHORT SI2F_XMS_PM		;    Y: Do it
	mov	ecx, [Next_I2F_CS]
	mov	edx, [Next_I2F_EIP]
	VMMjmp	Simulate_Far_Jmp		; Bye!

SI2F_XMS_PM:
    ;
    ; Do not modify any client regs, XMS not around
    ;
	VMMjmp	Simulate_Iret

EndProc XMS_Int_2F_PM


;******************************************************************************
;
;   GetVersion
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 00h
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	Client AX = XMS version number
;	Client BX = Driver internal revision number
;	Client DX = 1 if HMA exists, else 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc GetVersion

IFDEF NOISY
	trace_out "XMS GetVersion"
ENDIF
	mov	[ebp.Client_AX], XMSVERSION
	mov	[ebp.Client_BX], XMSREV
	xor	edx,edx
	testmem [GlobalV86MFlags],NO_HMA_Flg
	jnz	short SetVerNoHMA
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoHMA
	jnz	short SetVerNoHMA
	inc	edx			; Return 1, is HMA
SetVerNoHMA:
	mov	[ebp.Client_DX], dx
	clc
	ret

EndProc GetVersion

;******************************************************************************
;
;   AllocateHMA
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 01h
;	[ebp.Client_DX] = Space needed in the HMA by caller
;			  WE IGNORE THIS.......
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if HMA is assigned to caller, 0000h otherwise
;	[ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc AllocateHMA

IFDEF NOISY
	trace_out "XMS AllocateHMA"
ENDIF
	testmem [GlobalV86MFlags],Global_HMA
	jnz	HMAInUseErr

	testmem [GlobalV86MFlags],NO_HMA_Flg
	jnz	NoHMAErr

	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoHMA
	jnz	NoHMAErr

	call	GetXMSBaseStruc
	jc	HMAInUseErr

	testmem [edi.XMSFlags],HasLocalHMA
	jnz	DEBFAR HMAInUseErr
    ;
    ; The HMA must be locked since its only use is when mapped into
    ;
	VMMCall _PageAllocate,<16,PG_VM,ebx,0,0,0,0,PageLockedIfDP>

	or	eax,eax
	jz	short HMAInUseErr

	mov	[edi.HMAW386Hand],eax
	mov	[edi.HMAW386HandLaddr],edx
	setflag [edi.XMSFlags],HasLocalHMA

	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>

	or	eax,eax
	jz	short XMS_OK_Ret
	setflag [edi.XMSFlags],LocalHMAIsMapped

	VMMCall _MapIntoV86,<[edi.HMAW386Hand],ebx,100h,16,0,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short MapOKD1
	debug_out "MapIntoV86 of HMA failed AllocateHMA"
MapOKD1:
ENDIF

XMS_OK_Ret:
	mov	[ebp.Client_BL],0
XMS_OK_RetNoZrBL:
	mov	[ebp.Client_AX],1
	clc
	ret

NoHMAErr:
	mov	[ebp.Client_BL], NO_HMA_Flg
	jmp	XMS_Set_Common_Error

HMAInUseErr:
	mov	[ebp.Client_BL], HMA_INUSE
	jmp	XMS_Set_Common_Error

EndProc AllocateHMA

;******************************************************************************
;
;   ReleaseHMA
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 02h
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if HMA is released, 0000h otherwise
;	[ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc ReleaseHMA

IFDEF NOISY
	trace_out "XMS ReleaseHMA"
ENDIF
	testmem [GlobalV86MFlags],Global_HMA
	jnz	HMAReleaseGlobal

	testmem [GlobalV86MFlags],NO_HMA_Flg
	jnz	short NoHMAErr

	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoHMA
	jnz	short NoHMAErr

	cmp	[ebx.esi.V86_CB_XMSBaseStrucHnd],0
	jz	HMANotAllocErr

	call	GetXMSBaseStruc
	jc	HMANotAllocErr

	btr	[edi.XMSFlags],HasLocalHMABit
	jnc	HMANotAllocErr

	VMMCall _PageFree,<[edi.HMAW386Hand],0>

	btr	[edi.XMSFlags],LocalHMAIsMappedBit

	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>

	or	eax,eax
	jz	XMS_OK_Ret

	VMMCall _MapIntoV86,<[Sys_NUL_Page_Handle],ebx,100h,16,0,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short MapOKD2
	debug_out "MapIntoV86 of HMA failed ReleaseHMA"
MapOKD2:
ENDIF

	jmp	XMS_OK_Ret

HMAReleaseGlobal:
	debug_out "Release HMA, Global user!!!!"
	clrflag [GlobalV86MFlags],Global_HMA
	mov	edx,[Global_A20_Enable_Cnt]
	inc	edx
	jz	XMS_OK_Ret
	dec	edx
	push	ebx
VMScanLp1:
	cmp	[ebx.esi.V86_CB_XMSBaseStrucHnd],0
	jz	short SkipThisVM
	mov	[edi.A20EnableCount],dx
SkipThisVM:

	VMMcall Get_Next_VM_Handle

	cmp	ebx,dword ptr [esp]
	jnz	short VMScanLp1
	pop	ebx
	jmp	XMS_OK_Ret

HMANotAllocErr:
	mov	[ebp.Client_BL], HMA_NOT_ALLOCATED
	jmp	XMS_Set_Common_Error

EndProc ReleaseHMA

;******************************************************************************
;
;   GlobalA20Ena
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 03h
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if A20 Phys enabled, 0000h otherwise
;	[ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc GlobalA20Ena

IFDEF NOISY
	trace_out "XMS GlobalA20Ena"
ENDIF
	testmem [GlobalV86MFlags],Global_HMA
	jnz	short GHMAA20Ena

	call	GetXMSBaseStruc
	jc	short XMSA20Err

	testmem [edi.XMSFlags],A20_GlobalEnabled
	jnz	XMS_OK_Ret
	call	InternalLocalA20Ena
	jc	short XMSA20Err
	setflag [edi.XMSFlags],A20_GlobalEnabled
	jmp	XMS_OK_Ret

XMSA20Err:
	mov	[ebp.Client_BL], A20_ERROR
	jmp	XMS_Set_Common_Error

GHMAA20Ena:
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short GHMANoStruc1

	call	GetXMSBaseStruc
	jc	short XMSA20Err

GHMANoStruc1:
	call	InternalLocalA20Ena
	jc	short XMSA20Err
	jmp	XMS_OK_Ret

EndProc GlobalA20Ena

;******************************************************************************
;
;   GlobalA20Dis
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 04h
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if A20 Phys disabled, 0000h otherwise
;	[ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc GlobalA20Dis

IFDEF NOISY
	trace_out "XMS GlobalA20Dis"
ENDIF
	testmem [GlobalV86MFlags],Global_HMA
	jnz	short GHMAA20Dis

	call	GetXMSBaseStruc
	jc	short XMSA20Err

	testmem [edi.XMSFlags],A20_GlobalEnabled
	jz	XMS_OK_Ret
	call	InternalLocalA20Dis
	jc	short XMSA20Err
	clrflag [edi.XMSFlags], A20_GlobalEnabled
	jmp	XMS_OK_Ret

GHMAA20Dis:
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short GHMANoStruc2

	call	GetXMSBaseStruc
	jc	short XMSA20Err

GHMANoStruc2:
	call	InternalLocalA20Dis
	jc	short XMSA20Err
	jmp	XMS_OK_Ret

EndProc GlobalA20Dis

;******************************************************************************
;
;   LocalA20Ena
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 05h
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if success, 0000h otherwise
;	[ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc LocalA20Ena

IFDEF NOISY
	trace_out "XMS LocalA20Ena"
ENDIF
	call	GetXMSBaseStruc
	jc	XMSA20Err
	call	InternalLocalA20Ena
	jc	XMSA20Err
	jmp	XMS_OK_Ret

EndProc LocalA20Ena


;******************************************************************************
;
;   InternalLocalA20Ena
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	EDI -> XMS_BaseStruct for VM UNLESS Global_HMA Flag   set and
;					    Local_HMAA20 Flag clear
;
;   EXIT:
;	Carry Set - Error
;	Carry Clear - A20 Enabled
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc InternalLocalA20Ena

	testmem [GlobalV86MFlags],Global_HMA
	jnz	DEBFAR LHMAA20Ena
	cmp	[edi.A20EnableCount],0
	jne	DEBFAR LEAIncIt

IFDEF DEBUG
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>
	or	eax,eax
	jz	short OKD20
	debug_out "Wrap state error 1 InternalLocalA20Ena"
OKD20:
ENDIF
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAEnable>

IFDEF DEBUG
	or	eax,eax
	jnz	short LE2010
	debug_out "_MMGR_Toggle_HMA failed 1 InternalLocalA20Ena"
LE2010:
ENDIF
	mov	eax,[edi.HMAW386Hand]
	testmem [edi.XMSFlags],HasLocalHMA
	jz	short DoNulMap
	setflag [edi.XMSFlags],LocalHMAIsMapped
	jmp	short DoTheMap

DoNulMap:
	mov	eax,[Sys_NUL_Page_Handle]
DoTheMap:

	VMMCall _MapIntoV86,<eax,ebx,100h,16,0,0>

	or	eax,eax
	jz	short LEAA20Err

LEAIncIt:
	inc	[edi.A20EnableCount]
IFDEF DEBUG
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>
	or	eax,eax
	jnz	short OKD40
	debug_out "Wrap state error 2 InternalLocalA20Ena"
OKD40:
ENDIF
LEADone:
	clc
	ret

LEAA20Err:
	debug_out "MapIntoV86 Failed InternalLocalA20Ena"
LEAA20Err2:
	stc
	ret

LHMAA20Ena:
	cmp	[Global_A20_Enable_Cnt],0FFFFFFFFh
IFDEF DEBUG
	jne	short LHMAD200
	debug_out "Odd Global case InternalLocalA20Ena"
LHMAD200:
ENDIF
	je	short LEAA20Err2
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short LEAGlbHMA1
	cmp	[edi.A20EnableCount],0
	jmp	short LEACmpDn

LEAGlbHMA1:
	cmp	[Global_A20_Enable_Cnt],0
LEACmpDn:
	jne	short LEAIncIt2
	push	ebx
VMScanLp2:
IFDEF DEBUG
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>
	or	eax,eax
	jz	short OKD90
	debug_out "Wrap state error 6 InternalLocalA20Ena"
OKD90:
ENDIF
	VMMCall _MMGR_Toggle_HMA,<ebx,<MMGRHMAEnable + MMGRHMAPhysical>>

IFDEF DEBUG
	or	eax,eax
	jnz	short LE2020
	debug_out "_MMGR_Toggle_HMA failed 2 InternalLocalA20Ena"
LE2020:
ENDIF
	testmem [GlobalV86MFlags],Local_HMAA20
	jnz	short LEASkipScan

	VMMcall Get_Next_VM_Handle

	cmp	ebx,dword ptr [esp]
	jnz	short VMScanLp2
LEASkipScan:
	pop	ebx
LEAIncIt2:
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short LEAGlbHMA2
	inc	[edi.A20EnableCount]
	jmp	short LEAIncDn

LEAGlbHMA2:
	inc	word ptr [Global_A20_Enable_Cnt]
LEAIncDn:
IFDEF DEBUG
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>
	or	eax,eax
	jnz	short OKD100
	debug_out "Wrap state error 5 InternalLocalA20Ena"
OKD100:
ENDIF
	jmp	LEADone

EndProc InternalLocalA20Ena

;******************************************************************************
;
;   LocalA20Dis
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 06h
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if success, 0000h otherwise
;	[ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc LocalA20Dis

IFDEF NOISY
	trace_out "XMS LocalA20Dis"
ENDIF
	call	GetXMSBaseStruc
	jc	XMSA20Err
	call	InternalLocalA20Dis
	jc	XMSA20Err
	jmp	XMS_OK_Ret

EndProc LocalA20Dis

;******************************************************************************
;
;   InternalLocalA20Dis
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	EDI -> XMS_BaseStruct for VM UNLESS Global_HMA Flag   set and
;					    Local_HMAA20 Flag clear
;
;   EXIT:
;	Carry Set - Error
;	Carry Clear - A20 Disabled
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc InternalLocalA20Dis

	testmem [GlobalV86MFlags],Global_HMA
	jnz	DEBFAR LHMAA20Dis

	; Make sure the count's not zero.

	cmp	[edi.A20EnableCount],0
	je	DEBFAR LDAA20Err

	; Only actually disable if the count is one.

	cmp	[edi.A20EnableCount],1
	jne	short LDADecIt

IFDEF DEBUG
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>
	or	eax,eax
	jnz	short OKD30
	debug_out "Wrap state error 1 LocalA20Dis"
OKD30:
ENDIF

	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMADisable>

IFDEF DEBUG
	or	eax,eax
	jnz	short LD2010
	debug_out "_MMGR_Toggle_HMA failed 1 LocalA20Dis"
LD2010:
ENDIF
	testmem [edi.XMSFlags],HasLocalHMA
	jz	short LDADecIt
	clrflag [edi.XMSFlags], LocalHMAIsMapped
LDADecIt:
	dec	[edi.A20EnableCount]
IFDEF DEBUG
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>
	or	eax,eax
	jz	short OKD50
	cmp	[edi.A20EnableCount],0
	jnz	short OKD60
	debug_out "Wrap state error 2 LocalA20Dis"
	jmp	short OKD60

OKD50:
	cmp	[edi.A20EnableCount],0
	jz	short OKD60
	debug_out "Wrap state error 3 LocalA20Dis"
OKD60:
ENDIF
LDADecDone:
	clc
	ret

LDAA20Err:
	stc
	ret


LHMAA20Dis:
	cmp	[Global_A20_Enable_Cnt],0FFFFFFFFh
IFDEF DEBUG
	jne	short LHMAD220
	debug_out "Odd Global case LocalA20Dis"
LHMAD220:
ENDIF
	je	short LDAA20Err
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short LDAGlbHMA1
	cmp	[edi.A20EnableCount],0
	je	short LDAA20Err

	; Only actually disable if the count is one.

	cmp	[edi.A20EnableCount],1
	jne	DEBFAR LDADecIt2
	jmp	short LDAChkDn

LDAGlbHMA1:
	cmp	[Global_A20_Enable_Cnt],0
	je	short LDAA20Err

	; Only actually disable if the count is one.

	cmp	[Global_A20_Enable_Cnt],1
	jne	short LDADecIt2
LDAChkDn:
	push	ebx
VMScanLp3:
IFDEF DEBUG
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>
	or	eax,eax
	jnz	short OKD300
	debug_out "Wrap state error 10 LocalA20Dis"
OKD300:
ENDIF
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMADisable>

IFDEF DEBUG
	or	eax,eax
	jnz	short LD2020
	debug_out "_MMGR_Toggle_HMA failed 2 LocalA20Dis"
LD2020:
ENDIF
	testmem [GlobalV86MFlags],Local_HMAA20
	jnz	short LDASkipScan

	VMMcall Get_Next_VM_Handle

	cmp	ebx,dword ptr [esp]
	jnz	short VMScanLp3
LDASkipScan:
	pop	ebx
LDADecIt2:
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short LDAGlbHMA2
	dec	[edi.A20EnableCount]
	jmp	short LDADecDn

LDAGlbHMA2:
	dec	word ptr [Global_A20_Enable_Cnt]
LDADecDn:
IFDEF DEBUG
	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>
	or	eax,eax
	jz	short OKD500
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short LDAGlbHMA4
	cmp	[edi.A20EnableCount],0
	jmp	short LDACmDn

LDAGlbHMA4:
	cmp	[Global_A20_Enable_Cnt],0
LDACmDn:
	jnz	short OKD600
	debug_out "Wrap state error 7 LocalA20Dis"
	jmp	short OKD600

OKD500:
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short LDAGlbHMA3
	cmp	[edi.A20EnableCount],0
	jmp	short LDACmDn2

LDAGlbHMA3:
	cmp	[Global_A20_Enable_Cnt],0
LDACmDn2:
	jz	short OKD600
	debug_out "Wrap state error 8 LocalA20Dis"
OKD600:
ENDIF
	jmp	LDADecDone

EndProc InternalLocalA20Dis

;******************************************************************************
;
;   QueryA20
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 07h
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if A20 phys enabled, 0000h otherwise
;	[ebp.Client_BL] = error code == 0 if no error
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc QueryA20

IFDEF NOISY
	trace_out "XMS QueryA20"
ENDIF
	mov	[ebp.Client_BL], 0
	mov	[ebp.Client_AX], 0			; Assume wrap is off

	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>

	or	eax,eax
	jz	short QA20Done
	inc	[ebp.Client_AX]
QA20Done:
	ret

EndProc QueryA20

;******************************************************************************
;
;   GetFreeExt
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 08h
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_BL] = error code == 0 if no error
;	[ebp.Client_AX] = Size of largest free extended memory block in K-Bytes
;	[ebp.Client_DX] = Total amount of free extended memory in K-Bytes
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc GetFreeExt

IFDEF NOISY
	trace_out "XMS GetFreeExt"
ENDIF
	call	GetXMSBaseStruc
	jc	SetNoExtMem
    ;
    ; NOTE here that we say 0 mem if pager cannot page. The attempted
    ;	allocation may actually work, but if this guy touches the XMS memory
    ;	at a "no paging" time, we will be much more unhappy. So it is
    ;	safest to just say "ain't no mem" and not let him allocate it.
    ;
	pushad

	VxDcall PageSwap_Get_Version

	test	eax, eax		; Q: Is PageSwap installed?
	jz	SHORT GetFree_OK	;    N:

	VxDcall PageSwap_Test_IO_Valid

	jnc	short GetFree_OK
	popad
	debug_out "Returning 0 on Get Free XMS Pages because Pager cannot page now"
	jmp	SetNoExtMem

GetFree_OK:
	popad

	VMMCall _PageGetAllocInfo,<0>

	mov	ecx,eax
	mov	eax,XMS_UNLOCK_RESERVE
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short NotLcked1
	xor	eax,eax
	cmp	ecx,edx
	jbe	short NotLcked1
	mov	eax,XMS_LOCK_RESERVE
	mov	ecx,edx
NotLcked1:
	sub	ecx,eax
	jnc	short SzOK1
	xor	ecx,ecx
SzOK1:
	mov	edx,[ebx.esi.V86_CB_MaxXMSPages]
	sub	edx,[edi.XMSTotal4kPgs]
	jc	short SetNoExtMem
	shl	edx,2			; 4K pages to 1K pages
	shl	ecx,2
	cmp	edx,ecx
	jbe	short UseXMSMax
	mov	edx,ecx
UseXMSMax:
	testreg edx,0FFFF0000h
	jz	short SzOK2
	mov	edx,000008000h
SzOK2:
	mov	eax,[ebx.esi.V86_CB_MinXMSPoolCrSz4k]
	or	eax,eax
	jz	short NoMinPl
	shl	eax,2			; 4K pages to 1K pages
	testreg eax,0FFFF0000h
	jz	short SzOK3
	mov	eax,000008000h
SzOK3:
	cmp	eax,edx
	jbe	short MAxOkx
	mov	edx,eax
MAxOkx:
	mov	[ebp.Client_DX],dx
	mov	[ebp.Client_AX],ax
	jmp	short SetOKExtRet

NoMinPl:
	mov	[ebp.Client_DX],dx
	cmp	edx,XMS_MAX_ALLOC_SIZE
	jbe	short NoFudge
	mov	edx,XMS_MAX_ALLOC_SIZE	; Limit to max
NoFudge:
	mov	[ebp.Client_AX],dx
	jmp	short SetOKExtRet

SetNoExtMem:
	xor	eax,eax
	mov	[ebp.Client_AX],ax
	mov	[ebp.Client_DX],ax
SetOKExtRet:
	mov	[ebp.Client_BL],0
	clc
	ret

EndProc GetFreeExt

;******************************************************************************
;
;   AllocateExtBlk
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 09h
;	[ebp.Client_DX] = Size requested in K bytes
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if success, 0000h otherwise
;	[ebp.Client_BL] = error code if AX == 0
;	[ebp.Client_DX] = handle to ext block if AX == 1
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc AllocateExtBlk

IFDEF NOISY
	trace_out "XMS AllocateExtBlk"
ENDIF
	call	GetXMSBaseStruc
	jc	InsuffExtMemNulHand

	movzx	eax,[ebp.Client_DX]
	add	eax,3			; Round up to 4K multiple
	shr	eax,2
	or	eax,eax
	jz	short ZeroHand1
	add	eax,[edi.XMSTotal4kPgs]
	cmp	eax,[ebx.esi.V86_CB_MaxXMSPages]
	ja	InsuffExtMemNulHand
ZeroHand1:
	mov	esi,[OurResXMSHndBase]
	mov	ecx,[ResXMSHndCnt]
	jecxz	NoExtHandles
LookHndLp:
	cld
	lodsw
	inc	ax
	jz	short NoExtHand
	dec	ax
	movzx	eax,ax
	xor	edx,edx 		; No unused entry in handle table
	push	esi
	push	ecx
	push	eax
	lea	esi,[edi.XMSHandleTable]
	mov	ecx,MAX_XMS_HANDLES_PER_VM
ChkHndLp:
	cld
	lodsd
	or	eax,eax
	jz	short EmptyTableEntry
	movzx	eax,[eax.Res_XMS_Handle]
	cmp	eax,dword ptr [esp]
	stc
	jz	short BadHandle
	jmp	short AlreadyGotHole

EmptyTableEntry:
	or	edx,edx
	jnz	short AlreadyGotHole
	mov	edx,esi
	sub	edx,4
AlreadyGotHole:
	loop	ChkHndLp
	clc				; Handle is OK to use
BadHandle:
	pop	eax
	pop	ecx
	pop	esi
	jc	short NoExtHand 	; Handle is already in use
	or	edx,edx 		; Found a hole in the handle table?
	jz	short NoExtHandles	; No, no handles error
	jmp	short GotHandA

NoExtHand:
	loop	LookHndLp
NoExtHandles:
	mov	[ebp.Client_BL], NO_FREE_HANDLES
	jmp	XMS_Set_Common_Error

GotHandA:
    ;
    ; EDX points to 0 Spot in handle table, AX is handle number
    ;
	mov	esi,edx
	push	eax

	VMMCall _HeapAllocate,<<SIZE XMS_HandleHead>,HeapZeroInit>

	pop	edx
	or	eax,eax
	jz	InsuffExtMemNulHand
	mov	dword ptr [esi],eax
	mov	[eax.Res_XMS_Handle],dx
	movzx	ecx,[ebp.Client_DX]
	or	ecx,ecx
	jz	ZeroLngthHand2
	mov	[eax.HandSizeAlloced],ecx
	add	ecx,3
	shr	ecx,2
	mov	[eax.HandSize4k],ecx
	push	eax
	xor	eax,eax
	mov	edx,[V86_CB_Offset]
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSUnlock2
	or	eax,PageLocked
XMSUnlock2:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,eax>

	mov	ecx,eax
	pop	eax
	or	ecx,ecx
	jz	DEBFAR InsuffExtMemTryMinPool
	mov	[eax.W386MemHand],ecx
	mov	[eax.W386MemHandLaddr],edx
	mov	ecx,[eax.HandSize4k]
	add	[edi.XMSTotal4kPgs],ecx
	movzx	edx,[eax.Res_XMS_Handle]
	mov	[ebp.Client_DX],dx
    ;
    ; Adjust Min pool if there is one
    ;
XMSAdjustMinPool:
	mov	edi,[V86_CB_Offset]
	mov	edx,[ebx.edi.V86_CB_MinXMSPoolCrSz4k]
	or	edx,edx
	jz	XMS_OK_Ret
	sub	edx,ecx
	jbe	short FreeMinPool
	mov	[ebx.edi.V86_CB_MinXMSPoolCrSz4k],edx

	VMMCall _PageReAllocate,<[ebx.edi.V86_CB_MinXMSPoolHand],edx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short XMSD20
	debug_out "_PageReAllocate shrink of min pool failed 1 AllocateExtBlk"
XMSD20:
ENDIF
	mov	[ebx.edi.V86_CB_MinXMSPoolHand],eax
	jmp	XMS_OK_Ret

FreeMinPool:
	xor	edx,edx
	mov	[ebx.edi.V86_CB_MinXMSPoolCrSz4k],edx
	xchg	edx,[ebx.edi.V86_CB_MinXMSPoolHand]

	VMMCall _PageFree,<edx,0>

	jmp	XMS_OK_Ret

ZeroLngthHand2:
	setflag [eax.HandFlgs],HF_IsZeroLength
SetHandleRetOK:
	movzx	edx,[eax.Res_XMS_Handle]
	mov	[ebp.Client_DX],dx
	jmp	XMS_OK_Ret

InsuffExtMemTryMinPool:
    ;
    ; suck from Min pool if there is one
    ;
	mov	edx,[V86_CB_Offset]
	mov	ecx,[ebx.edx.V86_CB_MinXMSPoolCrSz4k]
	or	ecx,ecx
	jz	InsuffExtMemFreeHand
	sub	ecx,[eax.HandSize4k]
	jb	InsuffExtMemFreeHand
	je	short TakeWholePool
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],ecx
	push	eax
	push	edi
	mov	edi,edx

	VMMCall _PageReAllocate,<[ebx.edi.V86_CB_MinXMSPoolHand],ecx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short XMSD30
	debug_out "_PageReAllocate shrink of min pool failed 2 AllocateExtBlk"
XMSD30:
ENDIF
	mov	[ebx.edi.V86_CB_MinXMSPoolHand],eax
	pop	edi
	pop	eax
	jmp	short TryHandAgain

TakeWholePool:
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],ecx
	xchg	ecx,[ebx.edx.V86_CB_MinXMSPoolHand]
	push	eax

	VMMCall _PageFree,<ecx,0>

	pop	eax
TryHandAgain:
	push	eax
	mov	ecx,[eax.HandSize4k]
	xor	eax,eax
	mov	edx,[V86_CB_Offset]
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSUnlock4
	or	eax,PageLocked
XMSUnlock4:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,eax>

	mov	ecx,eax
	pop	eax
	jecxz	InsuffExtMemFreeHand
	mov	[eax.W386MemHand],ecx
	mov	[eax.W386MemHandLaddr],edx
	mov	ecx,[eax.HandSize4k]
	add	[edi.XMSTotal4kPgs],ecx
	jmp	SetHandleRetOK

InsuffExtMemFreeHand:
	xor	eax,eax
	xchg	eax,dword ptr [esi]

	VMMCall _HeapFree,<eax,0>

InsuffExtMemNulHand:
	mov	[ebp.Client_DX], 0
InsuffExtMem:
	mov	[ebp.Client_BL], NO_FREE_EXT_MEM
	jmp	XMS_Set_Common_Error

EndProc AllocateExtBlk

;******************************************************************************
;
;   FreeExtBlk
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 0Ah
;	[ebp.Client_DX] = Handle
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Carry Set -- chain call through to resident driver
;	Client frame set for IRET
;	If carry clear
;	    [ebp.Client_AX] = 0001h if successful, 0000h otherwise
;	    [ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc FreeExtBlk

IFDEF NOISY
	trace_out "XMS FreeExtBlk"
ENDIF
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	movzx	edx,[ebp.Client_DX]
	call	Validate_XMSHandle
	jc	XMSInvExtHandle
	jnz	PassCallThroughToResRetFree
	mov	esi,edx
	testmem [esi.HandFlgs],HF_IsZeroLength
	jnz	SkipPFree

	VMMCall _PageFree,<[esi.W386MemHand],0>

	mov	ecx,[esi.HandSize4k]
	sub	[edi.XMSTotal4kPgs],ecx
IFDEF DEBUG
	jnc	short XMSFOKD10
	debug_out "[edi.XMSTotal4kPgs] underflow FreeExtBlk"
XMSFOKD10:
ENDIF
    ;
    ; Check if this mem is supposed to go back into the MIN pool
    ;
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinXMSPoolOrSz4k]
	sub	eax,[ebx.edx.V86_CB_MinXMSPoolCrSz4k]
	jbe	short SkipPFree
	cmp	eax,ecx
	jae	short PutBackSet
	mov	ecx,eax
PutBackSet:			; Put ECX pages back into MIN pool
	mov	eax,[ebx.edx.V86_CB_MinXMSPoolHand]
	add	ecx,[ebx.edx.V86_CB_MinXMSPoolCrSz4k] ; Size delta to new size
	push	ecx
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSIsntLock
	mov	edx,PageLocked
	jmp	short XMSFlgsSet

XMSIsntLock:
	xor	edx,edx
XMSFlgsSet:
	or	eax,eax
	jz	short CrtMinPl

	VMMCall _PageReallocate,<eax,ecx,edx>

	jmp	short ChkRet

CrtMinPl:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,edx>

ChkRet:
	pop	ecx		; New size of min pool
	or	eax,eax
	jz	short SkipPFree
	mov	edx,[V86_CB_Offset]
	mov	[ebx.edx.V86_CB_MinXMSPoolHand],eax
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],ecx
SkipPFree:

	VMMCall _HeapFree,<esi,0>

	mov	edx,esi
	lea	esi,[edi.XMSHandleTable]
	mov	ecx,MAX_XMS_HANDLES_PER_VM
LkFreeHandle:
	cld
	lodsd
	cmp	edx,eax
	jnz	short NotThisOne1
	mov	dword ptr [esi-4],0
	jmp	XMS_OK_Ret

NotThisOne1:
	loop	LkFreeHandle
	debug_out "Failed to refind handle in table FreeExtBlk"
	jmp	XMS_OK_Ret

PassCallThroughToResRetFree:
    ;
    ; Call is modifying handle, discard the global info structure pointed
    ;	to by EDX
    ;
	movzx	ecx,[edx.XMS_Glbl_Lock_Cnt]
	jecxz	short FreeStruc

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec

	mov	esi, [ebx.CB_Client_Pointer]
UnlkLp2:
	mov	ax,[edx.XMS_Glbl_Handle]
	mov	[esi.Client_DX],ax
	mov	[esi.Client_AH],0Dh
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	cmp	[esi.Client_AX],1
IFDEF DEBUG
	je	short OKUnl2Deb10
	mov	al,[esi.Client_BL]
	mov	cx,[esi.Client_DX]
	debug_out "Unlock XMS handle #CX failed, error #AL"
OKUnl2Deb10:
ENDIF
	jne	short SkipUnLk2
	loop	UnlkLp2
SkipUnLk2:

	VMMCall End_Nest_Exec

	Pop_Client_State

FreeStruc:
	btr	[edx.XMS_Glbl_Flags],XMS_Glbl_F_ImprtBit
	jnc	short YesDoFree
	setflag [edx.XMS_Glbl_Flags],XMS_Glbl_F_Discd
	jmp	short PassCallThroughToResRet

YesDoFree:
	clrflag [edx.XMS_Glbl_Flags], XMS_Glbl_F_Inuse

PassCallThroughToResRet:
	stc
	ret

XMSInvExtHandle:
	mov	[ebp.Client_BL], INVALID_HANDLE
	jmp	XMS_Set_Common_Error

EndProc FreeExtBlk

;******************************************************************************
;
;   MoveExtBlk
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 0Bh
;	[ebp.Client_DS:SI] -> ExtMemMoveStruct
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if successful, 0000h otherwise
;	[ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc MoveExtBlk

IFDEF NOISY
	trace_out "XMS MoveExtBlk"
ENDIF
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]

	enter	44,0

MEBStructPtr	equ	dword ptr [ebp-4]
MEBFlags	equ	dword ptr [ebp-8]
MEBSrcPhysAddr	equ	dword ptr [ebp-12]	; If MEBSrcRes
MEBDstPhysAddr	equ	dword ptr [ebp-16]	; If MEBDstRes
MEBSrcHandHead	equ	dword ptr [ebp-12]	; If !MEBSrcRes
MEBDstHandHead	equ	dword ptr [ebp-16]	; If !MEBDstRes
MEBSrcV86Addr	equ	dword ptr [ebp-12]	; If MEBSrcIsV86
MEBDstV86Addr	equ	dword ptr [ebp-16]	; If MEBDstIsV86
MEBLength	equ	dword ptr [ebp-20]
MEBSrcOffset	equ	dword ptr [ebp-24]
MEBDstOffset	equ	dword ptr [ebp-28]
MEBSrcSzBytes	equ	dword ptr [ebp-32]	; Valid If MEBSrcRes
MEBDstSzBytes	equ	dword ptr [ebp-36]	; Valid If MEBDstRes

;
; Bits for MEBFlags
;
MEBSrcRes	equ	00000000000000000000000000000001B
MEBDstRes	equ	00000000000000000000000000000010B
MEBSrcIsV86	equ	00000000000000000000000000000100B
MEBDstIsV86	equ	00000000000000000000000000001000B
MEBHaveNestFrm	equ	00000000000000000000000000010000B

    ;
    ; Init Frame vars.
    ;
	mov	MEBFlags,0
	mov	MEBStructPtr,esi
	mov	ecx,[esi.Mv_Length]
	mov	MEBLength,ecx

	movzx	edx,[esi.Mv_SourceHandle]
	or	edx,edx
	jz	SetV86Src

	call	Validate_XMSHandle

	mov	al, INV_SOURCE_HANDLE
	jc	SetALErrLeave
	mov	MEBSrcHandHead,edx	; Assume next jump taken
	jz	NotResSrc
	setflag MEBFlags,MEBSrcRes
	mov	ecx,[edx.XMS_Glbl_Size]
	shl	ecx,10			; Times 1024 bytes per K
	mov	MEBSrcSzBytes,ecx
	cmp	[edx.XMS_Glbl_Lock_Cnt],0
	jne	DEBFAR SetSrcPhys
	btr	[edx.XMS_Glbl_Flags],XMS_Glbl_F_DiscdBit
	jc	short ReGetInfo1
	testmem [edx.XMS_Glbl_Flags],XMS_Glbl_F_Imprt
	jnz	short SetSrcPhys
ReGetInfo1:
	setflag MEBFlags,MEBHaveNestFrm

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec

	mov	ecx, [ebx.CB_Client_Pointer]
	movzx	eax,[esi.Mv_SourceHandle]
	mov	[ecx.Client_DX],ax
	mov	[ecx.Client_AH],0Ch
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	movzx	eax,[ecx.Client_DX]
	shl	eax,16
	mov	ax,[ecx.Client_BX]
	cmp	[ecx.Client_AX],1
IFDEF DEBUG
	je	short HandSrcOKD30
	movzx	eax,[ecx.Client_BL]
	debug_out "Lock src got #AL error MoveExtBlk"
HandSrcOKD30:
ENDIF
	mov	ecx,eax
	mov	al, INV_SOURCE_HANDLE
	jne	SetALErrLeave
	mov	[edx.XMS_Glbl_Addr],ecx
	inc	[edx.XMS_Glbl_Lock_Cnt]
SetSrcPhys:
	mov	ecx,[edx.XMS_Glbl_Addr]
	mov	MEBSrcPhysAddr,ecx
	jmp	short NotResSrc

SetV86Src:
	setflag MEBFlags,MEBSrcIsV86
	movzx	edx,word ptr [esi.Mv_SourceOffset+2]
	shl	edx,4
	movzx	eax,word ptr [esi.Mv_SourceOffset]
	add	edx,eax
	mov	MEBSrcV86Addr,edx
NotResSrc:
	movzx	edx,[esi.Mv_DestHandle]
	or	edx,edx
	jz	SetV86Dst

	call	Validate_XMSHandle

	mov	al, INV_DEST_HANDLE
	jc	SetALErrLeave
	mov	MEBDstHandHead,edx	; Assume next jump taken
	jz	NotResDstP
	setflag MEBFlags,MEBDstRes
	mov	ecx,[edx.XMS_Glbl_Size]
	shl	ecx,10			; Times 1024 bytes per K
	mov	MEBDstSzBytes,ecx
	cmp	[edx.XMS_Glbl_Lock_Cnt],0
	jnz	DEBFAR SetDstPhys
	btr	[edx.XMS_Glbl_Flags],XMS_Glbl_F_DiscdBit
	jc	short ReGetInfo2
	testmem [edx.XMS_Glbl_Flags],XMS_Glbl_F_Imprt
	jnz	DEBFAR SetDstPhys
ReGetInfo2:
	testmem MEBFlags,MEBHaveNestFrm
	jnz	short SkipBeg

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec

	setflag MEBFlags,MEBHaveNestFrm
SKipBeg:
	mov	ecx, [ebx.CB_Client_Pointer]
	movzx	eax,[esi.Mv_DestHandle]
	mov	[ecx.Client_DX],ax
	mov	[ecx.Client_AH],0Ch
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	movzx	eax,[ecx.Client_DX]
	shl	eax,16
	mov	ax,[ecx.Client_BX]
	cmp	[ecx.Client_AX],1
IFDEF DEBUG
	je	short HandDstOKD30
	movzx	eax,[ecx.Client_BL]
	debug_out "Lock dst got #AL error MoveExtBlk"
HandDstOKD30:
ENDIF
	mov	ecx,eax
	mov	al, INV_DEST_HANDLE
	jne	SetALErrLeave
	mov	[edx.XMS_Glbl_Addr],ecx
	inc	[edx.XMS_Glbl_Lock_Cnt]
SetDstPhys:
	mov	ecx,[edx.XMS_Glbl_Addr]
	mov	MEBDstPhysAddr,ecx
	jmp	short NotResDstP

SetV86Dst:
	setflag MEBFlags,MEBDstIsV86
	movzx	edx,word ptr [esi.Mv_DestOffset+2]
	shl	edx,4
	movzx	eax,word ptr [esi.Mv_DestOffset]
	add	edx,eax
	mov	MEBDstV86Addr,edx
NotResDstP:
    ;
    ; A zero length move is a special case. We have validated that the
    ;	handles are valid above. We could validate the offsets too, but
    ;	this also requires some special casing, ain't worth it. Since
    ;	a zero length move is basically a NOP, all we will check is
    ;	that the handles are valid, so we are DONE.
    ;
	cmp	MEBLength,0
	jz	NoMoveOK
    ;
    ; Process Source
    ;
	testmem MEBFlags,MEBSrcIsV86
	jz	short NotV86Src
	mov	eax,MEBSrcV86Addr
	mov	edx,eax
	add	eax,[ebx.CB_High_Linear]
	mov	MEBSrcOffset,eax
	cmp	edx,110000h
	jae	DEBFAR InvSrcOffErr
	add	edx,MEBLength
	cmp	edx,110000h
	ja	DEBFAR InvSrcLenErr
	cmp	edx,100000h		; Does this mov overlap the HMA?
	jbe	DEBFAR ProcessDest	; No OK..
    ;
    ; This move overlaps the HMA region. If WRAP is OFF (HMA Enabled) this
    ;	is OK, ELSE this is an error...
    ;

	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>

	or	eax,eax
IFDEF DEBUG
	jnz	short FOOD10
	debug_out "MoveExtBlk to HMA when Wrap is ON Src"
FOOD10:
ENDIF
	jz	short InvSrcLenErr
	jmp	short ProcessDest

NotV86Src:
	testmem MEBFlags,MEBSrcRes
	jz	short NotResSrcP
	mov	edx,[esi.Mv_SourceOffset]
	cmp	edx,MEBSrcSzBytes
	jae	short InvSrcOffErr
	mov	ecx,edx
	add	edx,MEBLength
	cmp	edx,MEBSrcSzBytes
	ja	short InvSrcLenErr
	add	ecx,MEBSrcPhysAddr

	VMMCall _MapPhysToLinear,<ecx,MEBLength,0>
IFDEF DEBUG
	inc	eax
	jnz	short FOOD30
	debug_out "MoveExtBlk _MapPhysToLinear Fail 1"
FOOD30:
	dec	eax
ENDIF
	mov	MEBSrcOffset,eax
	jmp	short ProcessDest

InvSrcOffErr:
	mov	al, INV_SOURCE_OFFSET
	jmp	SetALErrLeave

InvSrcLenErr:
InvDstLenErr:
	mov	al, INVALID_LENGTH
	jmp	SetALErrLeave

NotResSrcP:
	mov	edx,MEBSrcHandHead
	mov	ecx,[edx.HandSizeAlloced]
	shl	ecx,10			; times 1024 bytes per K
	mov	eax,[esi.Mv_SourceOffset]
	cmp	eax,ecx
	jae	short InvSrcOffErr
	add	eax,MEBLength
	cmp	eax,ecx
	ja	short InvSrcLenErr
	mov	eax,[edx.W386MemHandLaddr]
	add	eax,[esi.Mv_SourceOffset]
	mov	MEBSrcOffset,eax
    ;
    ; Process Destination
    ;
ProcessDest:
	testmem MEBFlags,MEBDstIsV86
	jz	short NotV86Dst
	mov	eax,MEBDstV86Addr
	mov	edx,eax
	cmp	edx,110000h
	jae	DEBFAR InvDstOffErr
	add	eax,[ebx.CB_High_Linear]
	mov	MEBDstOffset,eax
	add	edx,MEBLength
	cmp	edx,110000h
	ja	short InvDstLenErr
	cmp	edx,100000h		; Does this mov overlap the HMA?
	jbe	DEBFAR DoCopy		; No OK..
    ;
    ; This move overlaps the HMA region. If WRAP is OFF (HMA Enabled) this
    ;	is OK, ELSE this is an error...
    ;

	VMMCall _MMGR_Toggle_HMA,<ebx,MMGRHMAQuery>

	or	eax,eax
IFDEF DEBUG
	jnz	short FOOD20
	debug_out "MoveExtBlk to HMA when Wrap is ON Dst"
FOOD20:
ENDIF
	jz	InvDstLenErr
	jmp	short DoCopy

NotV86Dst:
	testmem MEBFlags,MEBDstRes
	jz	short NotResDstX
	mov	edx,[esi.Mv_DestOffset]
	cmp	edx,MEBDstSzBytes
	jae	short InvDstOffErr
	mov	ecx,edx
	add	edx,MEBLength
	cmp	edx,MEBDstSzBytes
	ja	InvDstLenErr
	add	ecx,MEBDstPhysAddr

	VMMCall _MapPhysToLinear,<ecx,MEBLength,0>
IFDEF DEBUG
	inc	eax
	jnz	short FOOD40
	debug_out "MoveExtBlk _MapPhysToLinear Fail 2"
FOOD40:
	dec	eax
ENDIF
	mov	MEBDstOffset,eax
	jmp	short DoCopy

InvDstOffErr:
	mov	al, INV_DEST_OFFSET
	jmp	short SetALErrLeave

NotResDstX:
	mov	edx,MEBDstHandHead
	mov	ecx,[edx.HandSizeAlloced]
	shl	ecx,10			; times 1024 bytes per K
	mov	eax,[esi.Mv_DestOffset]
	cmp	eax,ecx
	jae	short InvDstOffErr
	add	eax,MEBLength
	cmp	eax,ecx
	ja	InvDstLenErr
	mov	eax,[edx.W386MemHandLaddr]
	add	eax,[esi.Mv_DestOffset]
	mov	MEBDstOffset,eax
DoCopy:
	cCall	V86MMGRMove,<MEBDstOffset,ds,MEBSrcOffset,ds,MEBLength>
NoMoveOK:
	testmem MEBFlags,MEBHaveNestFrm
	jz	short JustDoLV

	VMMCall End_Nest_Exec

	Pop_Client_State

JustDoLV:
	leave
    ;
    ; The HIMEM driver is very stupid. It normally sets BL = 0 on the
    ;	return from successful XMS calls which have the AX=0/1 failure/success
    ;	return form. HIMEM DOES NOT DO THIS ON MoveBlock THOUGH!!!!!!!!
    ;
    ;	And of course, in typical STUPID fashion, idiot ISVs, like Microsoft
    ;	Languages, PWB in particular, have managed to encode a DEPENDANCY on
    ;	this rather questionable behavior.
    ;
    ;	Sigh... In the interest of being "compatible" we will also make the
    ;	SAME STUPID MISTAKE that the HIMEM driver makes and not zero BL on
    ;	a successful MoveBlock call.
    ;
    ;	NOTE THAT THIS IS A CHANGE FROM THE WIN 3.00 BEHAVIOR!!!!!!! The
    ;	3.00 WIN386 XMS driver zeros BL on successful XMS MoveBlock calls.
    ;
	jmp	XMS_OK_RetNoZrBL

SetALErrLeave:
	testmem MEBFlags,MEBHaveNestFrm
	jz	short SetALErrL3

	VMMCall End_Nest_Exec

	Pop_Client_State

SetALErrL3:
	leave
SetALErr:
	mov	[ebp.Client_BL],al
	jmp	XMS_Set_Common_Error

EndProc MoveExtBlk

;******************************************************************************
;
;   LockExtBlk
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 0Ch
;	[ebp.Client_DX] = Handle
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Carry Set -- chain call through to resident driver
;	Client frame set for IRET
;	If carry Clear
;	    [ebp.Client_AX] = 0000h
;	    [ebp.Client_BL] = error, A2h invalid handle, or ADh lock failed
;			      Handles allocated from this XMS driver cannot
;			      be locked because there is no lock address to
;			      return for unlocked mem, and for locked mem,
;			      the PHYS pages are not required to be contiguous.
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc LockExtBlk

IFDEF NOISY
	trace_out "XMS LockExtBlk"
ENDIF
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	movzx	edx,[ebp.CLient_DX]
	call	Validate_XMSHandle
	jc	XMSInvExtHandle
	jnz	PassCallThroughToResRet
XMSErrLockFail:
	mov	[ebp.Client_BL], LOCK_FAILURE
	jmp	XMS_Set_Common_Error

EndProc LockExtBlk

;******************************************************************************
;
;   UnlockExtBlk
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 0Dh
;	[ebp.Client_DX] = Handle
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Carry Set -- chain call through to resident driver
;	Client frame set for IRET
;	If carry Clear
;	    [ebp.Client_AX] = 0000h
;	    [ebp.Client_BL] = error, A2h invalid handle, or AAh not locked
;			      For our handles, unlocking makes no sense as
;			      they cannot be locked (see LockExtBlk)
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc UnlockExtBlk

IFDEF NOISY
	trace_out "XMS UnlockExtBlk"
ENDIF
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	movzx	edx,[ebp.Client_DX]
	call	Validate_XMSHandle
	jc	XMSInvExtHandle
	jnz	short checkCount
XMSErrNotLock:
	mov	[ebp.Client_BL], HANDLE_NOT_LOCKED
	jmp	XMS_Set_Common_Error

checkCount:
	cmp	[edx.XMS_Glbl_Lock_Cnt],0
	je	PassCallThroughToResRet

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec

	mov	ecx, [ebx.CB_Client_Pointer]
	movzx	eax,[edx.XMS_Glbl_Handle]
	mov	[ecx.Client_DX],ax
	mov	[ecx.Client_AH],0Eh
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	movzx	eax,[ecx.Client_BX]
	movzx	ecx,[ecx.Client_AX]

	VMMCall End_Nest_Exec

	Pop_Client_State

	mov	[ebp.Client_BL], al
	cmp	ecx,1
	jne	XMS_Set_Common_Error
	movzx	eax,ah
	cmp	ax,[edx.XMS_Glbl_Lock_Cnt]
IFDEF DEBUG
	jae	short UEBD10
	debug_out "Actual lock count and XMS_Glbl_Lock_Cnt out of phase UnlockExtBlk"
UEBD10:
ENDIF
	jbe	XMSErrNotLock
	jmp	PassCallThroughToResRet

EndProc UnlockExtBlk

;******************************************************************************
;
;   GetExtInfo
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 0Eh
;	[ebp.Client_DX] = Handle
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	    [ebp.Client_BH] = 0 = Lock count
;	    [ebp.Client_BL] = Number of free handles
;	    [ebp.Client_DX] = Size of handle in K bytes
;	Carry Set -- chain call through to resident driver
;	Client frame set for IRET
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc GetExtInfo

IFDEF NOISY
	trace_out "XMS GetExtInfo"
ENDIF
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	movzx	edx,[ebp.CLient_DX]
	call	Validate_XMSHandle
	jc	XMSInvExtHandle
	jnz	short CheckCnt
	mov	[ebp.Client_BH],0
	xor	eax,eax
	testmem [edx.HandFlgs],HF_IsZeroLength
	jnz	short SetInfoSz
	mov	eax,[edx.HandSizeAlloced]
SetInfoSz:
	mov	[ebp.Client_DX],ax
	xor	edx,edx
	lea	esi,[edi.XMSHandleTable]
	mov	ecx,MAX_XMS_HANDLES_PER_VM
CntHoleLp:
	cld
	lodsd
	or	eax,eax
	jnz	short IsHandle
	inc	edx
IsHandle:
	loop	CntHoleLp
	mov	ecx,MAX_XMS_HANDLES_PER_VM
	sub	ecx,edx
    ;
    ; EDX is number of unused entries in table
    ; ECX is number of USED entries
    ;
	xor	eax,eax 			; Set no handles available
	or	edx,edx
	jz	short SetInfoHndCnt		; No unused entries
	mov	esi,[NumResidentHandles]
	sub	esi,ecx
	jbe	short SetInfoHndCnt		; Set no handles available
    ;
    ; EDX is number of unused entries in table
    ; ECX is number of USED entries
    ; ESI is number of available resident handles
    ;
    ; Return MIN(edx,esi)
    ;
	mov	eax,esi
	cmp	esi,edx
	jbe	short SetInfoHndCnt
	mov	eax,edx
SetInfoHndCnt:
	mov	[ebp.Client_BL],al
	mov	[ebp.Client_AX],1
	clc
	ret

CheckCnt:
	cmp	[edx.XMS_Glbl_Lock_Cnt],0
	je	PassCallThroughToResRet

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec

	mov	ecx, [ebx.CB_Client_Pointer]
	movzx	eax,[edx.XMS_Glbl_Handle]
	mov	[ecx.Client_DX],ax
	mov	[ecx.Client_AH],0Eh
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	cmp	[ecx.Client_AX],1
	lahf				; Save CMP results (NOT ON STACK!!!!!)
	movzx	esi,[ecx.Client_BX]
	movzx	ecx,[ecx.Client_DX]

	VMMCall End_Nest_Exec

	Pop_Client_State

	sahf				; Restore CMP results (NOT ON STACK!!!!!)
	mov	eax, esi		; BX result to AX
	mov	[ebp.Client_BL], al
	jne	XMS_Set_Common_Error
	mov	[ebp.Client_DX], cx
	movzx	eax,ah
	sub	ax,[edx.XMS_Glbl_Lock_Cnt]
	jnc	short SetCntOK
	debug_out "Phase error 2 XMS_Glbl_Lock_Cnt GetExtInfo"
	xor	al,al
SetCntOK:
	mov	[ebp.Client_BH], al
	mov	[ebp.Client_AX], 1
	clc
	ret

EndProc GetExtInfo

;******************************************************************************
;
;   ReallocExtBlk
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 0Fh
;	[ebp.Client_DX] = Handle
;	[ebp.Client_BX] = New Size of handle in K
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Carry Set -- chain call through to resident driver
;	Client frame set for IRET
;	If Carry Clear
;	    [ebp.Client_AX] = 0001h if successful, 0000h otherwise
;	    [ebp.Client_BL] = error code if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc ReallocExtBlk

IFDEF NOISY
	trace_out "XMS ReallocExtBlk"
ENDIF
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	movzx	edx,[ebp.CLient_DX]
	call	Validate_XMSHandle
	jc	XMSInvExtHandle
	jnz	PassCallThroughToResRetFree
	movzx	ecx,[ebp.CLient_BX]
	or	ecx,ecx
	jz	ReSizeToZero
	mov	eax,ecx
	add	eax,3			; Round up to 4K multiple
	shr	eax,2
	testmem [edx.HandFlgs],HF_IsZeroLength
	jnz	ReAllocFrmZero
	sub	eax,[edx.HandSize4k]
	jz	JustSetAllocSize
	jb	XMSRAShrink
XMSRAGrow:
	push	eax
	add	eax,[edi.XMSTotal4kPgs]
	cmp	eax,[ebx.esi.V86_CB_MaxXMSPages]
	pop	eax
	ja	InsuffExtMem
	xchg	esi,edx
	push	ecx
	push	eax
	add	ecx,3
	shr	ecx,2
	xor	eax,eax
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSUnlock1
	or	eax,PageLocked
XMSUnlock1:

	VMMCall _PageReallocate,<[esi.W386MemHand],ecx,eax>

	or	eax,eax
	jz	InsuffExtMemP2
	pop	ecx
	add	[edi.XMSTotal4kPgs],ecx
    ;
    ; Adjust Min pool if there is one
    ;
	push	eax
	push	edx
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinXMSPoolCrSz4k]
	or	eax,eax
	jz	short XMSRASetRetsJP
	sub	eax,ecx
	jbe	short FreeMinPool2
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],eax
	push	edx

	VMMCall _PageReAllocate,<[ebx.edx.V86_CB_MinXMSPoolHand],eax,0>

	pop	edx
IFDEF DEBUG
	or	eax,eax
	jnz	short XMSD40
	debug_out "_PageReAllocate shrink of min pool failed 1 ReallocExtBlk"
XMSD40:
ENDIF
	mov	[ebx.edx.V86_CB_MinXMSPoolHand],eax
	jmp	short XMSRASetRetsJP

FreeMinPool2:
	xor	eax,eax
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],eax
	xchg	eax,[ebx.edx.V86_CB_MinXMSPoolHand]

	VMMCall _PageFree,<eax,0>

XMSRASetRetsJP:
	pop	edx
	pop	eax
	pop	ecx
	jmp	XMSRASetRets

XMSRAShrink:
	mov	esi,edx
	neg	eax
	push	ecx
	push	eax
	add	ecx,3
	shr	ecx,2

	VMMCall _PageReallocate,<[esi.W386MemHand],ecx,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short XMSRACD10
	debug_out "_PageRealloc shrink failed????? ReallocExtBlk"
XMSRACD10:
ENDIF
	jz	InsuffExtMemP2J
	pop	ecx
	sub	[edi.XMSTotal4kPgs],ecx
IFDEF DEBUG
	jnc	short XMSRACD20
	debug_out "[edi.XMSTotal4kPgs] underflow ReallocExtBlk"
XMSRACD20:
ENDIF
    ;
    ; Check if this mem is supposed to go back into the MIN pool
    ;
	push	eax
	push	edx
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinXMSPoolOrSz4k]
	sub	eax,[ebx.edx.V86_CB_MinXMSPoolCrSz4k]
	jbe	short SkipPFree3
	cmp	eax,ecx
	jae	short PutBackSet3
	mov	ecx,eax
PutBackSet3:			; Put ECX pages back into MIN pool
	mov	eax,[ebx.edx.V86_CB_MinXMSPoolHand]
	add	ecx,[ebx.edx.V86_CB_MinXMSPoolCrSz4k] ; Size delta to new size
	push	ecx
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSIsntLock3
	mov	edx,PageLocked
	jmp	short XMSFlgsSet3

XMSIsntLock3:
	xor	edx,edx
XMSFlgsSet3:
	or	eax,eax
	jz	short CrtMinPl3

	VMMCall _PageReallocate,<eax,ecx,edx>

	jmp	short ChkRet3

CrtMinPl3:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,edx>

ChkRet3:
	pop	ecx		; New size of min pool
	or	eax,eax
	jz	short SkipPFree3
	mov	edx,[V86_CB_Offset]
	mov	[ebx.edx.V86_CB_MinXMSPoolHand],eax
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],ecx
SkipPFree3:
	pop	edx
	pop	eax
	pop	ecx
XMSRASetRets:
	mov	[esi.W386MemHand],eax
	mov	[esi.W386MemHandLaddr],edx
	mov	eax,ecx
	add	eax,3			; Round up to 4K multiple
	shr	eax,2
	mov	[esi.HandSize4k],eax
JustSetAllocSizeESI:
	mov	edx,esi
JustSetAllocSize:
	mov	[edx.HandSizeAlloced],ecx
	jmp	XMS_OK_Ret

InsuffExtMemP2:
    ;
    ; suck from Min pool if there is one
    ;
	mov	edx,[V86_CB_Offset]
	mov	ecx,[ebx.edx.V86_CB_MinXMSPoolCrSz4k]
	or	ecx,ecx
	jz	DEBFAR InsuffExtMemP2J
	pop	eax
	push	eax
	sub	ecx,eax
	jb	DEBFAR InsuffExtMemP2J
	je	short TakeWholePool2
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],ecx
	push	edi
	mov	edi,edx

	VMMCall _PageReAllocate,<[ebx.edi.V86_CB_MinXMSPoolHand],ecx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short XMSD50
	debug_out "_PageReAllocate shrink of min pool failed 2 ReallocExtBlk"
XMSD50:
ENDIF
	mov	[ebx.edi.V86_CB_MinXMSPoolHand],eax
	mov	edx,edi
	pop	edi
	jmp	short TryHandAgain2

TakeWholePool2:
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],ecx
	xchg	ecx,[ebx.edx.V86_CB_MinXMSPoolHand]
	push	edx

	VMMCall _PageFree,<ecx,0>

	pop	edx
TryHandAgain2:
	pop	eax
	pop	ecx
	push	ecx
	push	eax
	add	ecx,3
	shr	ecx,2
	xor	eax,eax
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSUnlock5
	or	eax,PageLocked
XMSUnlock5:

	VMMCall _PageReallocate,<[esi.W386MemHand],ecx,eax>

	or	eax,eax
	jz	short InsuffExtMemP2J
	pop	ecx
	add	[edi.XMSTotal4kPgs],ecx
	jmp	XMSRASetRets

InsuffExtMemP2J:
	pop	eax
	pop	eax
	jmp	InsuffExtMem

ReAllocFrmZero:
	add	eax,[edi.XMSTotal4kPgs]
	cmp	eax,[ebx.esi.V86_CB_MaxXMSPages]
	ja	InsuffExtMem
	xchg	esi,edx
	mov	eax,ecx
	add	eax,3			; Round up to 4K multiple
	shr	eax,2
	push	ecx
	xor	ecx,ecx
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSUnlock3
	or	ecx,PageLocked
XMSUnlock3:

	VMMCall _PageAllocate,<eax,PG_VM,ebx,0,0,0,0,ecx>

	pop	ecx
	mov	[esi.HandSizeAlloced],ecx
	or	eax,eax
	jz	short ReAllocFrmZTryMinP
	mov	[esi.W386MemHand],eax
	mov	[esi.W386MemHandLaddr],edx
	add	ecx,3			; Round up to 4K multiple
	shr	ecx,2
	mov	[esi.HandSize4k],ecx
	add	[edi.XMSTotal4kPgs],ecx
	clrflag [esi.HandFlgs], HF_IsZeroLength
	jmp	XMSAdjustMinPool

ReAllocFrmZTryMinP:
    ;
    ; suck from Min pool if there is one
    ;
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinXMSPoolCrSz4k]
	or	eax,eax
	jz	InsuffExtMem
	add	ecx,3			; Round up to 4K multiple
	shr	ecx,2
	sub	eax,ecx
	jb	InsuffExtMem
	push	edx
	je	short TakeWholePool3
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],eax

	VMMCall _PageReAllocate,<[ebx.edx.V86_CB_MinXMSPoolHand],eax,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short XMSD60
	debug_out "_PageReAllocate shrink of min pool failed 3 ReallocExtBlk"
XMSD60:
ENDIF
	pop	edx
	mov	[ebx.edx.V86_CB_MinXMSPoolHand],eax
	jmp	short TryHandAgain3

TakeWholePool3:
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],eax
	xchg	eax,[ebx.edx.V86_CB_MinXMSPoolHand]

	VMMCall _PageFree,<eax,0>

	pop	edx
TryHandAgain3:
	mov	ecx,[esi.HandSizeAlloced]
	add	ecx,3			; Round up to 4K multiple
	shr	ecx,2
	xor	eax,eax
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSUnlock6
	or	eax,PageLocked
XMSUnlock6:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,eax>

	mov	esi,edx
	pop	ecx
	pop	edx
	or	eax,eax
	jz	InsuffExtMem
	mov	[esi.W386MemHand],eax
	mov	[esi.W386MemHandLaddr],edx
	mov	ecx,[esi.HandSizeAlloced]
	add	ecx,3			; Round up to 4K multiple
	shr	ecx,2
	mov	[esi.HandSize4k],ecx
	add	[edi.XMSTotal4kPgs],ecx
	clrflag [esi.HandFlgs], HF_IsZeroLength
	jmp	XMS_OK_Ret

ReSizeToZero:
	mov	esi,edx
	bts	[esi.HandFlgs],HF_IsZeroLengthBit
	jc	XMS_OK_Ret

	VMMCall _PageFree,<[esi.W386MemHand],0>

	xor	ecx,ecx
	mov	[esi.HandSizeAlloced],ecx
	xchg	ecx,[esi.HandSize4k]
	sub	[edi.XMSTotal4kPgs],ecx
IFDEF DEBUG
	jnc	short XMSROKD10
	debug_out "[edi.XMSTotal4kPgs] underflow ReAllocExtBlk"
XMSROKD10:
ENDIF
    ;
    ; Check if this mem is supposed to go back into the MIN pool
    ;
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinXMSPoolOrSz4k]
	sub	eax,[ebx.edx.V86_CB_MinXMSPoolCrSz4k]
	jbe	XMS_OK_Ret
	cmp	eax,ecx
	jae	short PutBackSet2
	mov	ecx,eax
PutBackSet2:			; Put ECX pages back into MIN pool
	mov	eax,[ebx.edx.V86_CB_MinXMSPoolHand]
	add	ecx,[ebx.edx.V86_CB_MinXMSPoolCrSz4k] ; Size delta to new size
	push	ecx
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short XMSIsntLock2
	mov	edx,PageLocked
	jmp	short XMSFlgsSet2

XMSIsntLock2:
	xor	edx,edx
XMSFlgsSet2:
	or	eax,eax
	jz	short CrtMinPl2

	VMMCall _PageReallocate,<eax,ecx,edx>

	jmp	short ChkRet2

CrtMinPl2:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,edx>

ChkRet2:
	pop	ecx		; New size of min pool
	or	eax,eax
	jz	XMS_OK_Ret
	mov	edx,[V86_CB_Offset]
	mov	[ebx.edx.V86_CB_MinXMSPoolHand],eax
	mov	[ebx.edx.V86_CB_MinXMSPoolCrSz4k],ecx
	jmp	XMS_OK_Ret

EndProc ReallocExtBlk

;******************************************************************************
;
; AllocUMB
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 10h
;	[ebp.Client_DX] = Size of requested UMB in paragraphs
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if request granted, else 0000h
;	[ebp.Client_DX] = True size of alloced UMB or size of largest
;			     available UMB if error 0B0h in BL
;	[ebp.Client_BX] = Segment of UMB if AX == 0001h
;	[ebp.Client_BL] = error if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc AllocUMB

	movzx	ecx,[FreeUMBBaseCnt]
	or	ecx,ecx
	jz	XMSErrNoUMBs

	call	GetXMSBaseStruc
	jc	XMSErrNoUMBs

	movzx	edx,[ebp.Client_DX]
	or	edx,edx
IFDEF DEBUG
	jnz	short AUMBD10
	debug_out "Requested UMB size is 0, returning no UMBs error V86MMGR XMS AllocUMB"
AUMBD10:
ENDIF
	jz	XMSErrNoUMBs

	enter	48,0

AUMBRequestSize equ	dword ptr [ebp-4]
AUMBLargestSize equ	dword ptr [ebp-8]
AUMBAlloList	equ	dword ptr [ebp-12]
AUMBPgContVMP	equ	dword ptr [ebp-16]
AUMBPgContCnt	equ	dword ptr [ebp-20]
AUMBSgContStrt	equ	dword ptr [ebp-24]
AUMBSgContSz	equ	dword ptr [ebp-28]
AUMBFstUMBPgPt	equ	dword ptr [ebp-32]
AUMBLftUMBCnt	equ	dword ptr [ebp-36]
AUMBUMBHOff	equ	dword ptr [ebp-40]
AUMBHndLinAdd	equ	dword ptr [ebp-44]
AUMBHndSize	equ	dword ptr [ebp-48]

	mov	AUMBRequestSize, edx
	xor	eax,eax
	mov	AUMBLargestSize, eax
    ;
    ; If we haven't set up the local UMBs yet, allocate the mem for them
    ;	and set them up. Grab the pages for the XMS driver (even if alloc
    ;	fails).
    ;
	mov	eax,[ebx.esi.V86_CB_XMSLocUMBHnd]
	or	eax,eax
	jnz	HaveLocUMBs
	mov	AUMBLftUMBCnt,eax
	mov	AUMBUMBHOff,eax

      ; Compute size of local UMB handle

	VMMCall _GetLastV86Page

	inc	eax
	mov	ecx,00000100h
	sub	ecx,eax

	LocalPageToVMPPtr eax,edx

	xor	edx,edx
CntLocUMBs:
	testmem [eax.V86_Flags],V86_LocUMBPg
	jz	short CntLocUMBsSkp
	testmem [eax.V86_Flags],(V86_EMMInUse+V86_MapperInUse)
	jnz	short CntLocUMBsSkp
	cmp	AUMBLftUMBCnt,0
	jne	short GotUMBVrs
	mov	AUMBLftUMBCnt,ecx
	mov	AUMBFstUMBPgPt,eax
GotUMBVrs:
	inc	edx
CntLocUMBsSkp:
	add	eax, SIZE VM_Page_Struc
	loop	CntLocUMBs
	or	edx,edx 		; Any local UMBs possible?
	jnz	short GtUMBs		; Yes
UMBAErr:
	leave
	jmp	XMSErrNoUMBs

GtUMBs:
      ; Alloc the mem for the local UMBs. Alloc initially locked to validate
      ;    that we will be able to map the pages

	mov	AUMBHndSize,edx 	; Save size

	VMMCall _PageAllocate,<edx,PG_VM,ebx,0,0,0,0,PageLocked>

	mov	AUMBHndLinAdd,edx
	or	eax,eax
	jz	short UMBAErr
	mov	[ebx.esi.V86_CB_XMSLocUMBHnd],eax

      ; Assign the pages and Map the local UMB handle into the VM in the
      ;  local UMB spots

	mov	eax,AUMBFstUMBPgPt
	mov	edx,eax

	LocalVMPPtrToPage edx,ecx

	mov	ecx,AUMBLftUMBCnt
MapLocUMBs:
	testmem [eax.V86_Flags],V86_LocUMBPg
	jz	DEBFAR MapLocUMBsSkp
	testmem [eax.V86_Flags],(V86_EMMInUse+V86_MapperInUse)
	jnz	DEBFAR MapLocUMBsSkp
	testmem [eax.V86_Flags],V86_V86Owned
IFDEF DEBUG
	jz	short AUMBD40
	debug_out "Page is already marked V86_V86Owned AllocUMB"
AUMBD40:
ENDIF
	jnz	short SkipAssg
	pushad

	VMMCall _Assign_Device_V86_Pages,<edx,1,ebx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short AUMBD50
	debug_out "Unexpected failure of _Assign_Device_V86_Pages AllocUMB"
AUMBD50:
ENDIF
	popad
	setflag [eax.V86_Flags],V86_V86Owned
SkipAssg:
	setflag [eax.V86_Flags],V86_XMSInUse
	pushad

      ; Init the handle from the mem currently mapped in the VM here

	shl	edx,12
	add	edx,[ebx.CB_High_Linear]
	mov	esi,edx
	mov	edi,AUMBUMBHOff
	shl	edi,12
	add	edi,AUMBHndLinAdd
	mov	ecx,4096 / 4
	cld
	rep	movsd
	mov	esi,[esp.Pushad_ESI]
	mov	edx,[esp.Pushad_EDX]

      ; Map the local UMB in

	VMMCall _MapIntoV86,<[ebx.esi.V86_CB_XMSLocUMBHnd],ebx,edx,1,AUMBUMBHOff,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short AUMBD60
	debug_out "Unexpected failure of _MapIntoV86 AllocUMB"
AUMBD60:
ENDIF
	popad
	inc	AUMBUMBHOff		; Next page in handle
MapLocUMBsSkp:
	inc	edx
	add	eax, SIZE VM_Page_Struc
	dec	ecx
	jnz	MapLocUMBs

      ; Unlock the handle unless we are V86 Locked.

	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_VMLocked
	jnz	short HaveLocUMBs

	VMMCall _PageUnlock,<[ebx.esi.V86_CB_XMSLocUMBHnd],AUMBHndSize,0,0>

HaveLocUMBs:
	movzx	ecx,[FreeUMBBaseCnt]
	mov	esi,offset32 FreeUMBBase
	mov	edx,[edi.AllocedUMBsList]
	mov	AUMBAlloList, edx
UMBScnLp:
	xor	eax,eax
	mov	AUMBPgContCnt,eax
	mov	AUMBSgContSz,eax
	movzx	edx,[esi.UMBBase_Size]
	movzx	eax,[esi.UMBBase_StrtSeg]
    ;
    ; Check if the UMB overlaps with pages that have been grabbed (by mapper
    ;	or EMM). If yes, adjust.
    ;
UMBContPgChk:
	push	eax
	push	edx
	shr	eax,8				; Segment to page #

	LocalPageToVMPPtr eax,edx

	pop	edx
	push	edx
	shr	edx,8				; Seg count to page count
ChkPgs:
	testmem [eax.V86_Flags],(V86_EMMInUse+V86_MapperInUse)
	jnz	short AdjPage1
    ;
    ; Check balance of count.
    ;
ChkFolowPgs:
IFDEF DEBUG
	testmem [eax.V86_Flags],(V86_BaseMem+V86_WrapPage+V86_Exclude+V86_GlobalPg)
	jz	short AUMBD20
	debug_out "Unexpected Page mark AllocUMB"
AUMBD20:
	testmem [eax.V86_Flags],V86_LocUMBPg
	jnz	short AUMBD30
	debug_out "Page is not marked V86_LocUMBPg AllocUMB"
AUMBD30:
ENDIF
	add	eax, SIZE VM_Page_Struc
	dec	edx
	jz	short ChkedPgs
	testmem [eax.V86_Flags],(V86_EMMInUse+V86_MapperInUse)
	jz	ChkFolowPgs
TruncReg:
	mov	AUMBPgContCnt,edx
	dec	AUMBPgContCnt
	add	eax, SIZE VM_Page_Struc
	mov	AUMBPgContVMP,eax
	shl	edx,8				; Left page count to seg cnt
	sub	dword ptr [esp],edx
	jbe	short NoUMBAdjPPg		; Underflowed, region not useable
	jmp	short ChkedPgs

NoUMBAdjPPg:
	xor	edx,edx
	mov	AUMBPgContCnt,edx
	add	esp,8
	jmp	NoUMBAdj

AdjPage1:
	add	dword ptr [esp+4],4096 / 16	; Segment up to next page
	sub	dword ptr [esp],4096 / 16	; Size one page less
	jbe	short NoUMBAdjPPg		; Underflowed
NextPg:
	add	eax, SIZE VM_Page_Struc
	dec	edx
	jnz	ChkPgs
ChkedPgs:
	pop	edx
	pop	eax
	or	edx,edx 			; Anything left?
	jz	NoUMBAdj			; No, no more checks
    ;
    ; Check if the UMB overlaps with one that is already allocated
    ;	If yes, adjust.
    ;
	cmp	AUMBAlloList,0
	je	NoUMBAdj
SetContSgChk:
	push	edi
	push	eax
	push	edx
	add	edx,eax
	dec	edx				; Last para of possible UMB
	mov	edi,AUMBAlloList
ChkUMBOver:
	movzx	eax,[edi.UMB_StrtSeg]
	cmp	eax,edx 			; Start of alloced above
						;   end of possible?
	ja	DEBFAR NextAlcedUMB		; Yes, no overlap
	add	ax,[edi.UMB_Size]
	dec	eax				; Last para of alloced
	cmp	eax,dword ptr [esp+4]		; End of alloced below
						;   start of possible?
	jb	short NextAlcedUMB		; Yes, no overlap
	cmp	eax,edx 			; End of alloced above or =
						;   End of possible?
	jae	short TailTaken 		; Yes, tail of possible is used
	movzx	eax,[edi.UMB_StrtSeg]
	cmp	eax,dword ptr [esp+4]		; Start of alloced below or =
						;   start of possible?
	jbe	short HeadTaken 		; Yes, head of possible is used
FragBlock:
    ;
    ; Start of alloced is above start of possible and end of alloced is below
    ;	end of possible. Alloced block "splits" possible block into two
    ;	pieces. Set the current piece (on stack) to the first piece (Start
    ;	of possible to start of alloced) and set a continuation piece
    ;	for the second piece (End of the alloced to the end of the possible).
    ;	EAX is the start segment of alloced.
    ;	EDX is still the last segment of possible.
    ;
    ;	NOTE THE DEPENDANCY HERE ON THE FACT THAT THE AUMBAlloList IS
    ;	MAINTAINED IN SORTED ORDER. This makes sure that we do not
    ;	"double fragment" (have a new set of AUMBSgContSz when it is
    ;	already non-zero) because we will see the LOWEST POSSIBLE
    ;	fragmentation causing allocated block first.
    ;
	add	ax,[edi.UMB_Size]		; End of alloced
IFDEF DEBUG
	cmp	AUMBSgContSz,0
	je	short AUMBD100
	debug_out "Unexpected non zero AUMBSgContSz on block fragment"
AUMBD100:
ENDIF
	mov	AUMBSgContStrt,eax
	inc	edx
	sub	edx,eax 			; Size to End of possible
	mov	AUMBSgContSz,edx
	mov	eax,dword ptr [esp+4]
	movzx	edx,[edi.UMB_StrtSeg]
	sub	edx,eax
	mov	dword ptr [esp],edx
	jmp	short NextAlcedUMB2

HeadTaken:
    ;
    ; End of alloced is below end of possible and start of alloced is below
    ;	or = start of possible. Adjust size of possible DOWN and start of
    ;	possible UP. Entire head is used so there is no continuation.
    ;	EAX is the start segment of alloced.
    ;	EDX is still the last segment of possible.
    ;
	add	ax,[edi.UMB_Size]		; New start segment for possible
	push	edx				; Save last seg of possible
	inc	edx
	sub	edx,eax 			; New size
	mov	dword ptr [esp+4],edx		; Set saved size value on stack
	mov	dword ptr [esp+8],eax		; Set saved start value on stack
	pop	edx				; Last seg of possible
	jmp	short NextAlcedUMB

TailTaken:
	movzx	eax,[edi.UMB_StrtSeg]
	sub	eax,dword ptr [esp+4]		; Start of alloced below or =
						;   start of possible?
	jbe	short NoUMBAdjPSg		; Yes, none of possible is avail
     ;
     ; Start of alloced is above start of possible and end of alloced is above
     ;	end of possible. Adjust size of possible DOWN, entire tail is used
     ;	so there is no continuation. (EAX is new size value).
     ;
	mov	edx,eax 			; New size to edx
	mov	dword ptr [esp],edx		; And set saved value on stack
	mov	eax,dword ptr [esp+4]		; Recover start of possible
NextAlcedUMB2:
	add	edx,eax
	dec	edx				; Last para of possible UMB
NextAlcedUMB:
	mov	edi,[edi.UMB_Next]
	or	edi,edi
	jnz	ChkUMBOver
	pop	edx
	jmp	short NoUMBAdjP2

NoUMBAdjPSg:
	xor	edx,edx
	add	esp,4
NoUMBAdjP2:
	pop	eax
	pop	edi
NoUMBAdj:
	cmp	edx, AUMBRequestSize
	jae	short AUMBGotCand
SetLargest:
	cmp	edx,AUMBLargestSize
	jbe	short GotLrgst
	mov	AUMBLargestSize,edx
GotLrgst:
    ;
    ; Check for continuation region fragment from alloced UMB overlap
    ;
	xor	edx,edx
	xchg	edx,AUMBSgContSz
	mov	eax,AUMBSgContStrt
	or	edx,edx
	jnz	SetContSgChk
    ;
    ; Check for continuation region fragment from page check
    ;
	xor	edx,edx
	xchg	edx,AUMBPgContCnt
	or	edx,edx
	jnz	short SetContPgChk
    ;
    ; Next base UMB region
    ;
	add	esi, SIZE UMBBase_Hand
	dec	ecx
	jnz	UMBScnLp
	jmp	XMSErrSmallerUMB

SetContPgChk:
	mov	eax,AUMBPgContVMP
	shl	edx,8			; Page cnt to Seg cnt
	push	edx

	LocalVMPPtrToPage eax,edx

	pop	edx
	shl	eax,8			; Page # to Seg
	jmp	UMBContPgChk		; Continue scan

AUMBGotCand:
	je	short AUMBDoneOK2
AUMBFrag:
	push	edx
	sub	edx, AUMBRequestSize
	cmp	edx, MINUMBFRAGSIZE
	pop	edx
	jb	short AUMBDoneOK2
AUMBDoneOK:
	mov	edx, AUMBRequestSize
AUMBDoneOK2:
	push	eax
	push	edx

	VMMCall _HeapAllocate,<<SIZE UMB_HandleHead>,HeapZeroInit>

	mov	esi,eax
	pop	edx
	pop	eax
	leave
	or	esi,esi
IFDEF DEBUG
	jnz	short AUMBD110
	debug_out "Could not alloc UMB_HandleHead struc AllocUMB"
AUMBD110:
ENDIF
	jz	short XMSErrNoUMBs
    ;
    ; Link new UMB into UMB list in EDI XMS_BaseStruct
    ;
    ;	NOTE that we link this new block in SORTED order.
    ;	We do this to prevent the "double fragment" case
    ;	described above at FragBlock:
    ;
	push	ebx
	xor	ebx,ebx
	mov	ecx,[edi.AllocedUMBsList]
	jecxz	LinkUMBAtHead		    ; [esi.UMB_Next] == 0 if jump
SrchLnk:
	cmp	ax,[ecx.UMB_StrtSeg]
	ja	short LinkUMBNext
	mov	[esi.UMB_Next],ecx
	or	ebx,ebx
	jnz	short LinkUMBAfter
	jmp	short LinkUMBAtHead

LinkUMBNext:
	mov	ebx,ecx
	mov	ecx,[ecx.UMB_Next]
	or	ecx,ecx
	jnz	short SrchLnk
LinkUMBAtTail:
;;;;	    mov     [esi.UMB_Next],0	    ; HeapZeroInit did this
LinkUMBAfter:
	mov	[ebx.UMB_Next],esi
	jmp	short LinkUMBDone

LinkUMBAtHead:
	mov	[edi.AllocedUMBsList],esi
LinkUMBDone:
	pop	ebx
    ;
    ; Set returns and UMB parameters in ESI UMB_HandleHead
    ;
	mov	[esi.UMB_StrtSeg],ax
	mov	[esi.UMB_Size],dx
	mov	[ebp.Client_DX],dx
	mov	[ebp.Client_BX],ax
    ;
    ; NOTE that we cannot jump to XMS_OK_Ret because Client_BX contains
    ;	the return segment number.
    ;
AlUMB_OK_Ret:
	mov	[ebp.Client_AX],1
	clc
	ret

XMSErrNoUMBs:
	mov	[ebp.Client_BL], NO_UMBS_AVAILABLE
	jmp	XMS_Set_Common_Error

XMSErrSmallerUMB:
	mov	ecx,AUMBLargestSize
	leave
	jecxz	short XMSErrNoUMBs
	mov	[ebp.Client_DX], cx
	mov	[ebp.Client_BL], SMALLER_UMB_AVAILABLE
	jmp	XMS_Set_Common_Error

EndProc AllocUMB

;******************************************************************************
;
; ReleaseUMB
;
;   ENTRY:
;	EBP -> XMS call client frame
;	EBX = VM handle that made XMS call
;	ESI = V86_CB_Offset
;	[ebp.Client_AH] = 11h
;	[ebp.Client_DX] = Segment number of UMB to free
;
;   EXIT:
;	Carry Clear -- Do not chain through to resident driver
;	Client frame set for IRET
;	[ebp.Client_AX] = 0001h if successful, else 0000h
;	[ebp.Client_BL] = error if AX == 0
;
;   USES:
;	ALL but segs, EBP
;
;==============================================================================

BeginProc ReleaseUMB

	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	or	edi,edi
	jz	short XMSErrInvUMB
	mov	edi,[edi.AllocedUMBsList]
	movzx	edx,[ebp.Client_DX]
	xor	ecx,ecx
FndLp:
	or	edi,edi
	jz	short XMSErrInvUMB
	cmp	dx,[edi.UMB_StrtSeg]
	jne	short NxtUMB
	mov	edx,[edi.UMB_Next]
	jecxz	short UnlinkHd
	mov	[ecx.UMB_Next],edx
FreeUMB:

	VMMCall _HeapFree,<edi,0>

	jmp	XMS_OK_Ret

UnlinkHd:
	mov	ecx,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	mov	[ecx.AllocedUMBsList],edx
	jmp	short FreeUMB

NxtUMB:
	mov	ecx,edi
	mov	edi,[edi.UMB_Next]
	jmp	short FndLp

XMSErrInvUMB:
	mov	[ebp.Client_BL], INVALID_UMB_ADDR
	jmp	XMS_Set_Common_Error

EndProc ReleaseUMB

;***********************************************
;
; Validate_XMSHandle - check the handle in DX
;
;	ENTRY:	EDX = Handle as per XMS2.0 spec
;			HIGH 16 BITS ARE 0, this is not checked!!!!
;		EDI -> XMS_BaseStruct for VM
;		EDI == 0 If there isn't one (yet)
;
;	EXIT:
;		Carry Set
;		    Handle is INVALID
;		Carry Clear
;		    Zero Set - Handle is one of OUR handles
;			EDX points to the XMS_HandleHead structure of the handle
;		    Zero Clear - Handle is a valid RESIDENT XMS handle
;			EDX -> XMS_GlobalInfo struc for handle
;
;	USES:	EDX,FLAGS
;
;***********************************************

BeginProc Validate_XMSHandle

	push	eax
	or	edi,edi
	jz	short Validate_Res_Handle
	push	esi
	push	ecx
	lea	esi,[edi.XMSHandleTable]
	mov	ecx,MAX_XMS_HANDLES_PER_VM
CheckHandle:
	cld
	lodsd
	or	eax,eax
	jz	short NoHand
	cmp	dx,[eax.Res_XMS_Handle]
	jne	short NoHand
	mov	edx,eax
	jmp	short GotHand			; Zero Set, Carry Clear

NoHand:
	loop	CheckHandle
	stc					; Not one of ours....
GotHand:
	pop	ecx
	pop	esi
	jnc	Validate_Done			; Zero also set if jump
Validate_Res_Handle:
	push	esi
	push	ecx
	mov	eax, [ResXMSHndInfBase]
	mov	ecx,[ResXMSHndCnt]
	xor	esi,esi
	jecxz	GetInfo
GetInfoLp:
	testmem [eax.XMS_Glbl_Flags], XMS_Glbl_F_Inuse
	jz	short FreeSpot
	cmp	dx,[eax.XMS_Glbl_Handle]
	je	short GotInfo
ContLook:
	add	eax,SIZE XMS_GlobalInfo
	loop	GetInfoLp
	jmp	short GetInfo

FreeSpot:
	or	esi,esi
	jnz	short ContLook
	mov	esi,eax
	clrflag [esi.XMS_Glbl_Flags], XMS_Glbl_F_Discd
	jmp	short ContLook

GotInfo:
	mov	edx,eax
	testmem [eax.XMS_Glbl_Flags],XMS_Glbl_F_Discd
	jz	Validate_Done2
	mov	esi,eax
GetInfo:
	or	esi,esi 		; Was there a free spot in the array?
IFDEF DEBUG
	jnz	short VXHD05
	debug_out "Ran out of space in ResXMSHndInfBase array"
VXHD05:
ENDIF
	jz	Validate_Done_Err_P	; No

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec

	push	esi			; Save free spot in res data array
	cmp	[xMS_Imprt_Cnt],0
	je	short ManualGetInfo
	testmem [esi.XMS_Glbl_Flags],XMS_Glbl_F_Discd
	jnz	short ManualGetInfo
	mov	ecx,[xMS_Imprt_Cnt]
	mov	esi,[xMS_Imprt_Ptr]
ImpChkLp:
	cmp	dx,[esi.Import_xMS_Hand]
	jne	short NotThisOne
	testmem [esi.Import_xMS_Flags],xHF_Imp_Unused
IFDEF DEBUG
	jz	short IMXD150
	debug_out "xHF_Imp_Unused unexpectadly set Validate_XMSHandle"
IMXD150:
ENDIF
	jnz	short NotThisOne
	pop	eax			; free spot in res data array
	setflag [eax.XMS_Glbl_Flags], (XMS_Glbl_F_Inuse+XMS_Glbl_F_Imprt)
	mov	[eax.XMS_Glbl_Handle],dx
	mov	ecx,[esi.Import_xMS_Size]
	mov	[eax.XMS_Glbl_Size],ecx
	mov	edx,[esi.Import_xMS_PhysAddr]
	mov	[eax.XMS_Glbl_Addr],edx
	mov	[eax.XMS_Glbl_Lock_Cnt],0
	jmp	short SetTheRet

NotThisOne:
	add	esi,SIZE EMM_Import_xMSHnd
	loop	ImpChkLp
	pop	eax			; free spot in res data array
	jmp	short Validate_Done_Err_Rest

ManualGetInfo:
	mov	esi,[ebx.CB_Client_Pointer]
	mov	[esi.Client_DX],dx
	mov	[esi.Client_AH],0Eh
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	movzx	eax,[esi.Client_AX]

	cmp	eax,1
	pop	eax			; free spot in res data array
	jne	short Validate_Done_Err_Rest
    ;
    ; Allocate the XMS_GlobalInfo struc for the handle
    ;
	setflag [eax.XMS_Glbl_Flags], XMS_Glbl_F_Inuse
	mov	[eax.XMS_Glbl_Handle],dx
	movzx	edx,[esi.Client_DX]
	mov	[eax.XMS_Glbl_Size],edx
	mov	[eax.XMS_Glbl_Addr],0
	mov	[eax.XMS_Glbl_Lock_Cnt],0
IFDEF DEBUG
	dec	[eax.XMS_Glbl_Addr]	; Put invalid addr in here in case
					;    someone tries to use it
ENDIF
SetTheRet:
	mov	edx,eax

	VMMCall End_Nest_Exec

	Pop_Client_State

Validate_Done2:
	pop	ecx
	pop	esi
	xor	eax,eax 			; Clear carry, Set zero
	inc	eax				; Reset Zero
Validate_Done:
	pop	eax
	ret


Validate_Done_Err_Rest:

	VMMCall End_Nest_Exec

	Pop_Client_State

Validate_Done_Err_P:
	pop	ecx
	pop	esi
	stc
	jmp	short Validate_Done

EndProc Validate_XMSHandle

;******************************************************************************
;
;   GetXMSBaseStruc
;
;   DESCRIPTION:
;	VM is an XMS user, set up his stuff......
;
;   ENTRY:
;	ebp points to client frame from XMS Call
;	ebx = VM handle of VM making XMS call
;	esi = V86_CB_Offset
;
;   EXIT:
;	Carry Set
;	    Could not set up XMS parameters for VM
;	Carry Clear
;	    EDI -> XMS Base structure for VM
;
;   USES:
;	All but segs,ebp,ebx,esi
;
;==============================================================================

BeginProc GetXMSBaseStruc

	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	or	edi,edi 		; Clears carry
	jnz	short GetXMSBDone
	push	esi
	mov	esi,[XMSBaseStrucListHnd]

	VMMCall List_Allocate

	pop	esi
	jc	short GetXMSBDone
	mov	edi,eax
    ;
    ; Zero init the structure
    ;
	push	edi
.errnz	(SIZE XMS_BaseStruct) AND 0003h
	mov	ecx,(SIZE XMS_BaseStruct)/4
	xor	eax,eax
	cld
	rep	stosd
	pop	edi
	mov	[ebx.esi.V86_CB_XMSBaseStrucHnd],edi
	mov	edx,[Global_A20_Enable_Cnt]
	mov	[edi.A20EnableCount],dx
	clc
GetXMSBDone:
	ret

EndProc GetXMSBaseStruc

;******************************************************************************
;
;   V86MMGR_HMA_Info
;
;   DESCRIPTION:
;	This is an assist routine for the INT 15 Block Move stuff
;	The caller is asking:
;	    "I have detected a reference to the HMA region between
;	     addresses 100000h and 110000h. Should I use the V86 address
;	     or the Physical address of the PHYSICAL 100000-110000
;	     region?"
;
;   ENTRY:
;	EBX is VM Handle involved
;
;   EXIT:
;	Carry Set
;	    Use PHYSICAL region
;	Carry Clear
;	    Zero Set
;		Use V86 Region
;		EAX = Address relative WIN386 DS to use
;	    Zero Clear
;		ERROR reference is INVALID........
;
;   USES:
;	FLAGS, EAX only if Carry is clear
;
;==============================================================================

BeginProc V86MMGR_HMA_Info, PUBLIC

	testmem [GlobalV86MFlags],Global_HMA
	stc
	jnz	short HMAIDone
	testmem [GlobalV86MFlags],NO_HMA_Flg
	stc
	jnz	short HMAIDone
	push	esi
	mov	esi,[V86_CB_Offset]
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoHMA ; Clears Carry
	jnz	short HMAIDoneP 	; ERROR, zero clear
	cmp	[ebx.esi.V86_CB_XMSBaseStrucHnd],0
	jz	short HMAISetBad
	mov	esi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	testmem [esi.XMSFlags],HasLocalHMA
	jz	short HMAISetBad
	mov	eax,[esi.HMAW386HandLaddr]
	xor	esi,esi 		; Set Zero Clear carry
	jmp	short HMAIDoneP

HMAISetBad:
	xor	esi,esi 		; Clears carry
	inc	esi			;  ReSet Zero
HMAIDoneP:
	pop	esi
HMAIDone:
	ret

EndProc V86MMGR_HMA_Info

;******************************************************************************
;
;   V86MMGRMove(DstPtr,SrcPtr,ByteLength)
;
;   DESCRIPTION:
;	perform a FORWARD move on specified addresses cCall
;
;   NOTE: The SrcPtr and DstPtr are FWORDS BUT the SEG part is PUSHED
;	  as a DWORD. Thus each FWORD actually occupies 8 bytes on the
;	  stack, not 6.
;
;	  Note also that all V86 low 1 Meg addresses are assumed mapped
;	  to approp. High linear address
;
;   ENTRY:
;	C Proc, args on stack
;
;   EXIT:
;	None
;
;   USES:
;	All but SEGS, EBP, EBX
;
;==============================================================================

BeginProc V86MMGRMove, PUBLIC

	enter	0,0

MVDstOffset	equ	dword ptr [ebp+8]
MVDstSeg	equ	 word ptr [ebp+12]
MVDstPtr	equ	fword ptr [ebp+8]
MVSrcOffset	equ	dword ptr [ebp+16]
MVSrcSeg	equ	 word ptr [ebp+20]
MVSrcPtr	equ	fword ptr [ebp+16]
MVLength	equ	dword ptr [ebp+24]

	push	ds
	push	es
	pushfd
	sti				; MAKE SURE INTS ON....
	les	edi,MVDstPtr
ASSUME ES:NOTHING
	lds	esi,MVSrcPtr
ASSUME DS:NOTHING
	mov	ecx,MVLength
	jecxz	MoveDone
	cld				; Make sure of direction
	cmp	ecx,512
	jbe	short DoByteMove	; Screw optimizations on small moves......
	mov	eax,esi
	mov	edx,edi
	and	eax,00011b
	and	edx,00011b
	cmp	eax,edx 		; If initial alignment is different....
	jne	short DoByteMove	;  HOSED!
    ;
    ; Initial alignments match, round up to dword boundary
    ;
	mov	edx,ecx 		; Total size to edx
	or	eax,eax
	jz	short MainMoveDW	; AT DWORD, HAPPY
InitByteMove:
	sub	eax,4
	neg	eax			; This many lead in bytes to get to DW align
	sub	edx,eax 		; Adjust total
	mov	ecx,eax
	rep	movsb
MainMoveDW:
	mov	ecx,edx 		; Size left
	shr	ecx,2
	rep	movsd
TailByteMove:
	mov	ecx,edx
	and	ecx,00011b		; Bytes at end
	jz	short MoveDone
DoByteMove:
	rep	movsb
MoveDone:
	popfd
	pop	es
ASSUME ES:FLAT
	pop	ds
ASSUME DS:FLAT
	leave
	ret

EndProc V86MMGRMove


;******************************************************************************
;
;   V86MMGR_HMA_Enable_Disable
;
;   DESCRIPTION:
;	enable disable the HMA in a VM
;
;   ENTRY:
;	EBX is VM Handle
;	EAX == 0 to disable HMA
;	    != 0 to enable HMA
;
;   EXIT:
;	None
;
;   USES:
;	FLAGS
;
;==============================================================================

BeginProc V86MMGR_HMA_Enable_Disable, PUBLIC

	pushad

	Assert_VM_Handle ebx

	mov	ecx,[V86_CB_Offset]
	or	eax,eax
	jz	short DisableHMA
	btr	[ebx.ecx.V86_CB_XMSEMSFlags],V86_CB_F_NoHMABit
	jmp	short XMSEnDIsDone

DisableHMA:
	testmem [GlobalV86MFlags],Global_HMA
	jnz	short XMSEnDIsDone
	mov	edi,[ebx.ecx.V86_CB_XMSBaseStrucHnd]
	or	edi,edi
	jz	short DoDisable
	testmem [edi.XMSFlags],HasLocalHMA
	jnz	short XMSEnDIsDone
DoDisable:
	bts	[ebx.ecx.V86_CB_XMSEMSFlags],V86_CB_F_NoHMABit
XMSEnDIsDone:
	popad
	ret

EndProc V86MMGR_HMA_Enable_Disable

VxD_CODE_ENDS

	END
