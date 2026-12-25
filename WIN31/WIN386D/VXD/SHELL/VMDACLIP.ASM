PAGE 58,132
;******************************************************************************
TITLE VMDACLIP - Protected mode SHELL interface to VMDOSAPP CLIPBOARD
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	 -
;
;   Version:	2.00
;
;   Date:	31-May-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   31-May-1988 RAL Windows/386 3.0 interface
;   07-Dec-1988 ARR Redo
;
;==============================================================================

	.386p

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE wshelloc.Inc
	INCLUDE vmda.Inc
	INCLUDE shell.Inc

VxD_DATA_SEG

Extrn VMDA_RWSelector:word
Extrn GlobalBoostFlags:dword
Extrn ListHndClip:dword
Extrn SH_CB_Offset:dword

ALIGN 4

VMDA_Get_Clip_InfoTable label	dword
	dd	offset32	VMDA_Get_Clip_NOInfo	; 0 IdentifyWinOldApVersion
	dd	offset32	VMDA_Get_Clip_NOInfo	; 1 OpenClipboard
	dd	offset32	VMDA_Get_Clip_NOInfo	; 2 EmptyClipboard
	dd	offset32	VMDA_Get_Clip_SetData	; 3 SetClipboardData
	dd	offset32	VMDA_Get_Clip_GetDX	; 4 GetClipboardDataSize
	dd	offset32	VMDA_Get_Clip_GetData	; 5 GetClipboardData
	dd	offset32	VMDA_Get_Clip_NOInfo	; 6 undefined
	dd	offset32	VMDA_Get_Clip_NOInfo	; 7 undefined
	dd	offset32	VMDA_Get_Clip_NOInfo	; 8 CloseClipboard
	dd	offset32	VMDA_Get_Clip_ClipCmpct ; 9 ClipboardCompact
	dd	offset32	VMDA_Get_Clip_GetDX	; A GetDeviceCaps

VMDA_Clip_InfoTableSZ	EQU	($-VMDA_Get_Clip_InfoTable)/4

VxD_DATA_ENDS


VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   VMDA_Get_Clip_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DL = SHELL_Get_Clip_Info
;	Client_EDI = Event ID from message event (lParam)
;	Client_CL = Client AH from clipboard event (EventID)
;
;   EXIT:
;	Specific to input Client_CL
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Get_Clip_Info, PUBLIC

	mov	esi,[ebp.Client_EDI]
	mov	esi,[esi.EventIDRefData]	; Clip structure pointer
	movzx	eax,[ebp.Client_CL]
	cmp	eax,VMDA_Clip_InfoTableSZ
IFDEF DEBUG
	jb	short GCID10
	debug_out "VMDA_Get_Clip_Info function #EAX out of range"
GCID10:
ENDIF
	jae	short VMDA_Get_Clip_NOInfo
	jmp	VMDA_Get_Clip_InfoTable[eax*4]

EndProc VMDA_Get_Clip_Info

;******************************************************************************
;
;   VMDA_Get_Clip_NOInfo
;
;   DESCRIPTION:
;
;   ENTRY:
;	esi -> ClipEventStruc of event
;	ebp -> request info caller frame
;
;   EXIT:
;	None
;
;   USES:
;	None
;
;==============================================================================

BeginProc VMDA_Get_Clip_NOInfo

	debug_out "VMDA_Get_Clip_NOInfo #eax"
	ret

EndProc VMDA_Get_Clip_NOInfo

;******************************************************************************
;
;   VMDA_Get_Clip_SetData
;
;   DESCRIPTION:
;
;   ENTRY:
;	esi -> ClipEventStruc of event
;	ebp -> request info caller frame
;
;   EXIT:
;	[ebp.Client_ECX] = [esi.ClipClient_SI:CX]
;	[ebp.Client_EDX] = [esi.Cli[Client_DX]
;	[ebp.Client_ESI] = linear address relative to WIN386 DS of
;				[esi.ClipClient_ES:BX]
;
;   USES:
;	EAX, ECX, EDX, FLAGS
;
;==============================================================================

BeginProc VMDA_Get_Clip_SetData

	call	VMDA_Get_Clip_ClipCmpct
	call	VMDA_Get_Clip_GetDX
	mov	edx,[esi.ClipEVMHand]

	Assert_VM_Handle edx

	movzx	eax,[esi.ClipClient_ES]
	shl	eax,4
	movzx	ecx,[esi.ClipClient_BX]
	add	eax,ecx
	add	eax,[edx.CB_High_Linear]
	mov	[ebp.Client_ESI],eax
	ret

EndProc VMDA_Get_Clip_SetData

;******************************************************************************
;
;   VMDA_Get_Clip_GetDX
;
;   DESCRIPTION:
;
;   ENTRY:
;	esi -> ClipEventStruc of event
;	ebp -> request info caller frame
;
;   EXIT:
;	[ebp.Client_EDX] = [esi.ClipClient_DX]
;
;   USES:
;	EAX, FLAGS
;
;==============================================================================

BeginProc VMDA_Get_Clip_GetDX

	movzx	eax,[esi.ClipClient_DX]
	mov	[ebp.Client_EDX],eax
	ret

EndProc VMDA_Get_Clip_GetDX

;******************************************************************************
;
;   VMDA_Get_Clip_GetData
;
;   DESCRIPTION:
;
;   ENTRY:
;	esi -> ClipEventStruc of event
;	ebp -> request info caller frame
;
;   EXIT:
;	[ebp.Client_EDX] = [esi.ClipClient_DX]
;	[ebp.Client_EDI] = linear address relative to WIN386 DS of
;				[esi.ClipClient_ES:BX]
;			 == 0FFFFFFFFh if this should fail because WIN386 DS
;				selector VMDOSAPP has is read only
;	[ebp.Client_ESI] = [esi.ClipClient_ES:BX] as a seg:offset address
;
;   USES:
;	EAX, ECX, EDX, EDI, FLAGS
;
;==============================================================================

BeginProc VMDA_Get_Clip_GetData

	call	VMDA_Get_Clip_GetDX
	mov	edx,[esi.ClipEVMHand]

	Assert_VM_Handle edx

	movzx	eax,[esi.ClipClient_ES]
	mov	edi,eax
	shl	eax,4
	shl	edi,16
	movzx	ecx,[esi.ClipClient_BX]
	add	eax,ecx
	mov	di,cx
	add	eax,[edx.CB_High_Linear]
	mov	[ebp.Client_ESI],edi
	cmp	[VMDA_RWSelector],0
	je	short CantWrite
	mov	[ebp.Client_EDI],eax
GCDDone:
	ret

CantWrite:
	debug_out "Failing VMDA_Get_Clip_GetData because DS selctor is RO"
	mov	[ebp.Client_EDI],0FFFFFFFFh
	jmp	short GCDDone

EndProc VMDA_Get_Clip_GetData

;******************************************************************************
;
;   VMDA_Get_Clip_ClipCmpct
;
;   DESCRIPTION:
;
;   ENTRY:
;	esi -> ClipEventStruc of event
;	ebp -> request info caller frame
;
;   EXIT:
;	[ebp.Client_ECX] = [esi.ClipClient_SI:CX]
;
;   USES:
;	EAX, FLAGS
;
;==============================================================================

BeginProc VMDA_Get_Clip_ClipCmpct

	movzx	eax,[esi.ClipClient_SI]
	shl	eax,16
	mov	ax,[esi.ClipClient_CX]
	mov	[ebp.Client_ECX],eax
	ret

EndProc VMDA_Get_Clip_ClipCmpct


;******************************************************************************
;
;   VMDA_Clipboard_Event
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM Handle doing clipboard stuff
;	EBP -> The V86 Client Frame
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Clipboard_Event, PUBLIC

	push	ebx
	VMMCall Get_Crit_Section_Status
	pop	ebx

	or	ecx,ecx
IFDEF DEBUG
	jz	short CED10
	debug_out "VMDA_Clipboard_Event with critical section owned"
CED10:
ENDIF
	jnz	CEError

	VMMCall Test_Sys_VM_Handle	; SYS VM Handle?
IFDEF DEBUG
	jnz	short CED20
	debug_out "VMDA_Clipboard_Event From SYS VM Handle"
CED20:
ENDIF
	jz	CEError
	mov	esi,[ListHndClip]
	or	esi,esi
	jz	short CED01

	VMMCall List_Allocate

	jnc	short CED00
	xor	eax,eax
CED00:
	or	eax,eax
CED01:
IFDEF DEBUG
	jnz	short CED05
	debug_out "VMDA_Clipboard_Event Could not allocate structure"
CED05:
ENDIF
	jz	CEError

	VMMCall List_Attach

	mov	edx,eax
	mov	[edx.ClipEVMHand],ebx
	mov	ax,[ebp.Client_AX]
	mov	[edx.ClipClient_AX],ax
	mov	ax,[ebp.Client_BX]
	mov	[edx.ClipClient_BX],ax
	mov	ax,[ebp.Client_CX]
	mov	[edx.ClipClient_CX],ax
	mov	ax,[ebp.Client_DX]
	mov	[edx.ClipClient_DX],ax
	mov	ax,[ebp.Client_SI]
	mov	[edx.ClipClient_SI],ax
	mov	ax,[ebp.Client_DI]
	mov	[edx.ClipClient_DI],ax
	mov	ax,[ebp.Client_BP]
	mov	[edx.ClipClient_BP],ax
	mov	ax,[ebp.Client_ES]
	mov	[edx.ClipClient_ES],ax
	mov	ax,[ebp.Client_DS]
	mov	[edx.ClipClient_DS],ax
	mov	esi,[SH_CB_Offset]
	cmp	[ebx.esi.SH_CB_ClipSemHand],0
IFDEF DEBUG
	jne	short CED07
	debug_out "Clip API call VM #EBX, no clipboard Semaphore"
CED07:
ENDIF
	je	CEErrorFree
	push	ebx

	VMMCall Get_Sys_VM_Handle

	xor	eax,eax
	bts	[GlobalBoostFlags],SE_WP_ClipAPIBoostBit
IFDEF DEBUG
	jnc	short CED40
	debug_out "CLIP API SYS VM already CLIP API Boosted????"
CED40:
ENDIF
	jc	short CENoBoost
	mov	eax,Low_Pri_Device_Boost
CENoBoost:
	push	edx
	mov	ecx, (PEF_Wait_For_STI OR PEF_Wait_Not_Crit OR PEF_Dont_Unboost)
	mov	esi,offset32 VMDA_ClipEvent_PriCB
	VMMCall Call_Priority_VM_Event

	pop	edx
	pop	ebx			; Recover VM Handle Clipboarding
	mov	esi,[SH_CB_Offset]
	mov	eax,[ebx.esi.SH_CB_ClipSemHand]
	mov	ecx,Block_Svc_Ints+Block_Enable_Ints

	VMMCall Wait_Semaphore

	mov	ax,[edx.ClipClient_AX]
	mov	[ebp.Client_AX],ax
	mov	ax,[edx.ClipClient_BX]
	mov	[ebp.Client_BX],ax
	mov	ax,[edx.ClipClient_CX]
	mov	[ebp.Client_CX],ax
	mov	ax,[edx.ClipClient_DX]
	mov	[ebp.Client_DX],ax
	mov	ax,[edx.ClipClient_SI]
	mov	[ebp.Client_SI],ax
	mov	ax,[edx.ClipClient_DI]
	mov	[ebp.Client_DI],ax
	mov	ax,[edx.ClipClient_BP]
	mov	[ebp.Client_BP],ax
	mov	ax,[edx.ClipClient_ES]
	mov	[ebp.Client_ES],ax
	mov	ax,[edx.ClipClient_DS]
	mov	[ebp.Client_DS],ax
	mov	eax,edx
	mov	esi,[ListHndClip]

	VMMCall List_Remove

	VMMCall List_Deallocate

	jmp	short CEDone

CEErrorFree:
	mov	eax,edx
	mov	esi,[ListHndClip]

	VMMCall List_Remove

	VMMCall List_Deallocate

CEError:
    ;
    ; If this is the clipboard version call, do not change any regs
    ;
	cmp	[ebp.Client_AL],0
	je	short CEDone
	mov	[ebp.Client_AX],0
	mov	[ebp.Client_DX],0
CEDone:
	ret

EndProc VMDA_Clipboard_Event

BeginProc VMDA_ClipEvent_PriCB

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short CEPriCBD10
	debug_out "VMDA_ClipEvent_PriCB Not in sys VM"
CEPriCBD10:
ENDIF
	push	ebx

	mov	esi,offset32 VMDA_Clip_Msg_CallBk
	mov	ecx,VDA_ClipBrd_Event
	mov	ebx,[edx.ClipEVMHand]
	movzx	eax,[edx.ClipClient_AX]

	VxDCall SHELL_Event

	pop	ebx
IFDEF DEBUG
	jnc	short CEPriDone
	debug_out "Could not place Clip message SHell_Event failed VMDA_ClipEvent_PriCB"
	jmp	short CESetErrResume
ELSE
	jc	short CESetErrResume
ENDIF
CEPriDone:
	ret

EndProc VMDA_ClipEvent_PriCB

BeginProc VMDA_Clip_Msg_CallBk

	jnc	short ClipCBOK

	debug_out "Postmessage failed VMDA_Clip_Msg_CallBk"

CESetErrResume:
    ;
    ; If this is the clipboard version call, do not change any regs
    ;
	cmp	[edx.ClipClient_AL],0
	je	short ClipCBResume
	mov	[edx.ClipClient_AX],0
	mov	[edx.ClipClient_DX],0
	jmp	short ClipCBResume

ClipCBOK:
	mov	ecx,[ebp.Client_ECX]	; VMDOSAPP response in ECX
	mov	[edx.ClipClient_AX],cx
	shr	ecx,16
	mov	[edx.ClipClient_DX],cx
ClipCBResume:
IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short SSMCBD10
	debug_out "VMDA_Clip_Msg_CallBk Not in sys VM"
SSMCBD10:
ENDIF
	push	ebx
	mov	ebx,[edx.ClipEVMHand]	; Resume this VM by signaling semaphore
	add	ebx,[SH_CB_Offset]
	mov	eax,[ebx.SH_CB_ClipSemHand]

	VMMCall Signal_Semaphore

	pop	ebx			; Recover SYS VM Handle (current VM)

	btr	[GlobalBoostFlags],SE_WP_ClipAPIBoostBit
IFDEF DEBUG
	jc	short CED50
	debug_out "CLIP API done, SYS VM not CLIP API Boosted????"
CED50:
ENDIF
	jnc	short SkipUnBoost
	mov	eax,Low_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

SkipUnBoost:
	ret

EndProc VMDA_Clip_Msg_CallBk


VxD_CODE_ENDS

	END
