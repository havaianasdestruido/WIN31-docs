PAGE	56,132
;******************************************************************************
TITLE	WCONTEND -- Contention Resolver WINDOWS shell (C) Copyright Microsoft Corporation 1988
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	Device Contention Resolver shell
;
;   Version:	2.00
;
;   Date:	2-17-88
;
;   Author:	RAL
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   01-17-88  Rewrite	New interface to contention resolver
;   19-Sep-1988 RAL	Part of VMCtrl
;   30-Nov-1988 ARR	Move to SHELL
;
;==============================================================================
;******************************************************************************
;
;******************************************************************************
	.386p


;******************************************************************************
;				P U B L I C S
;******************************************************************************

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE opttest.Inc
	INCLUDE wshelloc.inc
	INCLUDE vmda.inc
	INCLUDE shell.inc
	INCLUDE VKD.inc

;******************************************************************************
;			     E X T E R N A L S
;******************************************************************************

VxD_CODE_SEG

Extrn	_SHELL_DisplayContention:near

VxD_CODE_ENDS

;******************************************************************************
;		    I N I T I A L I Z A T I O N   D A T A
;******************************************************************************

;******************************************************************************
;			     L O C A L	 D A T A
;******************************************************************************

;******************************************************************************
;				 M A C R O S
;******************************************************************************


;******************************************************************************
;	  E X T E R N A L   I N T E R F A C E	P R O C E D U R E S
;******************************************************************************


VxD_DATA_SEG

Extrn	SH_CB_Offset:dword
Extrn	WindowsVMName:byte
Extrn	ListHndConten:dword

ALIGN 4
ContenStartTime dd	?

VxD_DATA_ENDS

VxD_CODE_SEG

Extrn	TerminateSwitcherScreen:near

BeginDoc
;******************************************************************************
;
;   SHELL_Resolve_Contention
;
;   DESCRIPTION:
;	This procedure is called to resolve contention - DOS Shell
;
;   ENTRY:
;	EAX = VM handle of current device owner
;	EBX = VM handle of contending VM (Must be Cur_VM_Handle)
;	ESI -> 8 byte device name SPACE PADDED!!!
;
;   EXIT:
;	EBX = VM handle of contention winner
;	If carry is set then contention could not be resolved
;
;   USES:
;	EBX,Flags
;
;------------------------------------------------------------------------------
EndDoc

BeginProc SHELL_Resolve_Contention, Service

	enter	8,0
	pushad

SRCResultFlg	    equ     dword ptr [ebp-4]
SRCCurVKD_Focus_VM  equ     dword ptr [ebp-8]
SRCEntryEAX	    equ     dword ptr [ebp-12]
SRCCurDevOwnVMH     equ     dword ptr [ebp-12]
SRCEntryECX	    equ     dword ptr [ebp-16]
SRCEntryEDX	    equ     dword ptr [ebp-20]
SRCEntryEBX	    equ     dword ptr [ebp-24]
SRCContendVMHnd     equ     dword ptr [ebp-24]
SRCEntryTemp	    equ     dword ptr [ebp-28]
SRCEntryEBP	    equ     dword ptr [ebp-32]
SRCEntryESI	    equ     dword ptr [ebp-36]
SRCDevNamePtr	    equ     dword ptr [ebp-36]
SRCEntryEDI	    equ     dword ptr [ebp-40]

	Assert_VM_Handle eax
	Assert_Cur_VM_Handle ebx

	push	eax
	push	ebx

	VMMCall Get_System_Time

	mov	[ContenStartTime],eax

	VxdCall VKD_Get_Kbd_Owner

	Assert_VM_Handle ebx

	mov	[SRCCurVKD_Focus_VM],ebx
	pop	ebx
	pop	eax
    ;
    ; If the critical section is not owned we can do this via VMDOSAPP,
    ;	else must do special stuff
    ;
	push	ebx
	VMMCall Get_Crit_Section_Status
	pop	ebx

	jnc	SRCNoCrit
SRCDisplayMsg:
	mov	ebx,SRCCurDevOwnVMH
	mov	edi,offset32 WindowsVMName

	VMMCall Test_Sys_VM_Handle	; SYS VM Handle?

	jz	short SRCCaption1	; Yes
	mov	edi,[SH_CB_Offset]
	lea	edi,[ebx.edi.SH_CB_VMDesc.VD_Title]
SRCCaption1:
    ;
    ; NOTE THAT THIS IS IMPORTANT!!!! The code below wants EBX to be Cur_VM_Handle
    ;
	mov	ebx,SRCContendVMHnd
	mov	esi,offset32 WindowsVMName

	VMMCall Test_Sys_VM_Handle	; SYS VM Handle?

	jz	short SRCCaption2	; Yes
	mov	esi,[SH_CB_Offset]
	lea	esi,[ebx.esi.SH_CB_VMDesc.VD_Title]
SRCCaption2:

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	call	TerminateSwitcherScreen

	cCall	_SHELL_DisplayContention,<SRCContendVMHnd,SRCCurDevOwnVMH,SRCDevNamePtr,esi,edi>

	mov	SRCEntryEBX,eax

	VMMCall Get_System_Time

	sub	eax,[ContenStartTime]

	Assert_Cur_VM_Handle ebx

	VMMCall Adjust_Execution_Time

	VMMCall End_Critical_Section

	mov	ebx, SRCContendVMHnd

	VMMCall Test_Sys_VM_Handle	; SYS VM Handle contending?

	jne	short SRCDoneOK 	; No, no extra probs
    ;
    ; We had to on screen contend because the contender was windows
    ;	and the focus VM WAS windowed send a message to VMDOSAPP about this.....
    ;
	mov	ebx,[SRCCurVKD_Focus_VM]
	mov	esi,[SH_CB_Offset]
	testmem [ebx.esi.SH_CB_VMDesc.VD_Flags],VD_F_Window
	jz	short SRCDoneOK
	mov	ecx,VDA_CheckFocus
	xor	eax,eax 		; No wParam
	xor	esi,esi 		; No Call back
	xor	edx,edx

	VxDCall SHELL_Event

SRCDoneOK:
	clc
SRCDone:
	popad
	leave
	ret

SRCNoCrit:

	VMMCall Test_Sys_VM_Handle	; SYS VM Handle contending?

	jz	SRCDisplayMsg		; Yes, can't do via VMDOSAPP
    ;
    ; Either the SYS VM Handle is not involved, OR the device is currently
    ;	owned by the SYS VM Handle. In Either case, VMDOSAPP can do the
    ;	contention dialog for us....
    ;
	mov	esi,[ListHndConten]
	or	esi,esi
	jz	SRCDisplayMsg

	VMMCall List_Allocate

	jc	SRCDisplayMsg

	VMMCall List_Attach

	mov	edx,eax
	mov	eax,SRCCurDevOwnVMH
	mov	[edx.ContenOwnVMHnd],eax
	mov	[edx.ContenVMHnd],ebx
	mov	[edx.CallFramePtr],ebp
	lea	edi,[edx.ContenDevName]
	mov	esi,SRCDevNamePtr
	cld
	movsd
	movsd
	mov	SRCResultFlg,0FFFFFFFFh

	VMMCall Get_Sys_VM_Handle

	mov	ecx, Block_Svc_Ints
	VMMCall Begin_Critical_Section

	mov	eax,High_Pri_Device_Boost
	mov	ecx, (PEF_Wait_For_STI OR PEF_Wait_Not_Crit OR PEF_Dont_Unboost)
	mov	esi,offset32 SHELL_Res_Cont_PriCallBk

	VMMCall Call_Priority_VM_Event	; ESI = Event handle

	mov	ebx,SRCContendVMHnd

	VMMCall End_Crit_And_Suspend

	jnc	short Sus_Worked
    ;
    ; Attempt to suspend failed!
    ;
	or	esi,esi 		; Already called event?
	jz	short Sus_Worked_End	; Yes, OK
	mov	SRCResultFlg,0FFFFFFFFh ; Set failure

	VMMCall Cancel_Priority_VM_Event ; Also cancels the BOOST

Sus_Worked_End:

	VMMCall End_Critical_Section

Sus_Worked:
	cmp	SRCResultFlg,0FFFFFFFFh ; Did the attempt fail?
	jne	SRCDoneOK		; No have response
	jmp	SRCDisplayMsg		; Put on screen

EndProc SHELL_Resolve_Contention


BeginProc SHELL_Res_Cont_PriCallBk

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short SRCPriCBD10
	debug_out "SHELL_Res_Cont_PriCallBk Not in sys VM"
SRCPriCBD10:
ENDIF
	push	ebp
	push	ebx
	mov	esi,offset32 SHELL_Res_Cont_CallBk
	mov	ebx,[edx.ContenVMHnd]
	mov	ecx,VDA_Contention
	xor	eax,eax

	VxdCall SHELL_Event

	jnc	short SRCPriCBDone
	mov	ebp,[edx.CallFramePtr]
	mov	SRCResultFlg,0FFFFFFFFh ; Couldn't
	push	ebx
	mov	ebx,[edx.ContenVMHnd]

	VMMCall Resume_VM

	pop	ebx			; Recover SYS VM Handle (current VM)
    ;
    ; Undo Boost to SYS VM
    ;
	mov	eax,High_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

	mov	eax,edx
	mov	esi,[ListHndConten]

	VMMCall List_Remove

	VMMCall List_Deallocate

SRCPriCBDone:
	pop	ebx
	pop	ebp
	ret

EndProc SHELL_Res_Cont_PriCallBk


BeginProc SHELL_Res_Cont_CallBk

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short SRCCBD10
	debug_out "SHELL_Res_Cont_CallBk Not in sys VM"
SRCCBD10:
ENDIF
	push	ebp
	push	eax
	push	ebx
	mov	eax,[ebp.Client_ECX]
    ;
    ; VM Handle that won in ECX from VMDOSAPP
    ;
IFDEF DEBUG
	cmp	eax,[edx.ContenOwnVMHnd]
	jz	short SRCCBD20
	cmp	eax,[edx.ContenVMHnd]
	jz	short SRCCBD20
	debug_out "Got bad VM Handle #ecx from VMDOSAPP SHELL_Res_Cont_CallBk"
SRCCBD20:
ENDIF
	mov	ebp,[edx.CallFramePtr]
	mov	SRCEntryEBX,eax
	mov	SRCResultFlg,0		; Worked.
	mov	ebx,[edx.ContenVMHnd]

	VMMCall Resume_VM

	pop	ebx		; Recover SYS VM Handle (current VM)
    ;
    ; Adjust the SYS VM's EXEC time back down
    ;
	VMMCall Get_System_Time

	sub	eax,[ContenStartTime]

	Assert_Cur_VM_Handle ebx

	VMMCall Adjust_Execution_Time
    ;
    ; Undo Boost to SYS VM
    ;
	mov	eax,High_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

	mov	eax,edx
	mov	esi,[ListHndConten]

	VMMCall List_Remove

	VMMCall List_Deallocate

	pop	eax
	pop	ebp
	ret

EndProc SHELL_Res_Cont_CallBk

VxD_CODE_ENDS

	END
