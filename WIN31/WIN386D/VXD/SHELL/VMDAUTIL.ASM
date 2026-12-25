PAGE 58,132
;******************************************************************************
TITLE VMDAUTIL - Protected mode SHELL interface to VMDOSAPP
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
	INCLUDE opttest.Inc
	INCLUDE wshelloc.Inc
	INCLUDE vmda.Inc
	INCLUDE shell.Inc
	INCLUDE vdd.Inc
	INCLUDE vkd.Inc
	INCLUDE VSD.Inc
	INCLUDE shhotkey.inc

.erre SHELL_Call_Dev_VMD	EQ VMD_Device_ID
.erre SHELL_Call_Dev_VDD	EQ VDD_Device_ID
.erre SHELL_Call_Dev_SHELL	EQ SHELL_Device_ID
.erre SHELL_Call_Dev_VKD	EQ VKD_Device_ID


VxD_DATA_SEG

Extrn	SH_CB_Offset:dword
Extrn	HotKeyHandleTable:dword
Extrn	SwitcherNextWhnd:dword
Extrn	SwitcherNextVM:dword
Extrn	SwitcherNextNamePtr:dword
Extrn	SwitcherNextNameSize:dword
Extrn	SwitcherScreenVMHand:dword
Extrn	SwitcherType:byte
Extrn	SwitcherCycleRet:word
Extrn	SwitcherDirection:byte
Extrn	SwitcherLastWhnd:dword
Extrn	SwitcherLastVM:dword
Extrn	SwitchColors:byte
Extrn	MessgBackColor:dword
Extrn	MessgFgndColor:dword
Extrn	SwitcherFlags:byte
Extrn	HightLstScr:dword
Extrn	WidLstScr:dword
Extrn	CurrTargLine:dword
Extrn	PaintingSize:dword
Extrn	PaintingCaption:byte
Extrn	SwitcherList:dword
Extrn	InMessageMode:byte
Extrn	GlblTimeOut2Hnd:dword
Extrn	All_VM_Excl_Flg:dword
Extrn	ListHndEvent:dword

ALIGN 4

VMDA_Call_Table LABEL DWORD
	dd	offset32 VMDA_Get_Version	; SHELL_Get_Ver
	dd	offset32 VMDA_Get_SYS_VM_Info	; SHELL_Get_SYS_VM_Info
	dd	offset32 VMDA_Set_SYS_VM_Info	; SHELL_Set_SYS_VM_Info
	dd	offset32 VMDA_Create_VM 	; SHELL_Crt_VM
	dd	offset32 VMDA_Destroy_VM	; SHELL_Destroy_VM
	dd	offset32 VMDA_Set_Focus 	; SHELL_Set_Focus
	dd	offset32 VMDA_Get_VM_State	; SHELL_Get_VM_State
	dd	offset32 VMDA_Set_VM_State	; SHELL_Set_VM_State
	dd	offset32 VMDA_Debug_out 	; SHELL_Debug_Out
	dd	offset32 VMDA_Init		; SHELL_VMDA_Init
	dd	offset32 VMDA_Exit		; SHELL_VMDA_Exit
	dd	offset32 VMDA_Get_Message	; SHELL_Get_Message_Txt
	dd	offset32 VMDA_Event_Complete	; SHELL_Event_Complete
	dd	offset32 VMDA_Get_Cont_Info	; SHELL_Get_Contention_Info
	dd	offset32 VMDA_Get_Clip_Info	; SHELL_Get_Clip_Info
	dd	offset32 VMDA_Set_Paste 	; SHELL_Set_Paste
	dd	offset32 VMDA_Switcher_Asst	; SHELL_Switcher_Assist
	dd	offset32 VMDA_Get_FileSysCg	; SHELL_Get_FileSysChng
	dd	offset32 VMDA_Query_Dest	; SHELL_Query_Destroy
	dd	offset32 VMDA_SetFocus_Cur_VM	; SHELL_SetFocus_Cur_VM
	dd	offset32 VMDA_UserBusy		; SHELL_User_Busy_API
	dd	offset32 VMDA_Chng_Hot_Key	; SHELL_Chng_Hot_Key
	dd	offset32 VMDA_Get_TermInfo	; SHELL_Get_TermInfo

Max_VMDA_Service	EQU ($-VMDA_Call_Table)/4

.erre SHELL_Get_Ver		EQ     0
.erre SHELL_Get_SYSVM_Info	EQ     1
.erre SHELL_Set_SYSVM_Info	EQ     2
.erre SHELL_Crt_VM		EQ     3
.erre SHELL_Destroy_VM		EQ     4
.erre SHELL_Set_Focus		EQ     5
.erre SHELL_Get_VM_State	EQ     6
.erre SHELL_Set_VM_State	EQ     7
.erre SHELL_Debug_Out		EQ     8
.erre SHELL_VMDA_Init		EQ     9
.erre SHELL_VMDA_Exit		EQ    10
.erre SHELL_Get_Message_Txt	EQ    11
.erre SHELL_Event_Complete	EQ    12
.erre SHELL_Get_Contention_Info EQ    13
.erre SHELL_Get_Clip_Info	EQ    14
.erre SHELL_Set_Paste		EQ    15
.erre SHELL_Switcher_Assist	EQ    16
.erre SHELL_Get_FileSysChng	EQ    17
.erre SHELL_Query_Destroy	EQ    18
.erre SHELL_SetFocus_Cur_VM	EQ    19
.erre SHELL_User_Busy_API	EQ    20
.erre SHELL_Chng_Hot_Key	EQ    21
.erre SHELL_Get_TermInfo	EQ    22

.erre VDA_FileSysChange 	EQ    ((WMX_USER+20)+11)

		public	SYSVMHKList
SYSVMHKList	dd	MAXSYSVMHOTKEYS dup (0)

		public	LastWndTaskCnt
LastWndTaskCnt		dd	1

SwitcherWaitTimeOut	dd	0

		public	GlobalBoostFlags
GlobalBoostFlags	dd	0

		public	SYS_VM_TrueBPri
SYS_VM_TrueBPri 	dd	?

		public	SYS_VM_TrueFPri
SYS_VM_TrueFPri 	dd	?

;
; If this is 0, queue is empty, else points to EventIDStructures on
;   queue and indicates SYS VM event boost is still in effect.
;
		public	User_Busy_Event_Queue
User_Busy_Event_Queue	dd	0

GlblTimeOutUBHnd	dd	0	; Time out handle for User_Busy

GlblTimeOutSFHnd	dd	0	; Time out handle for SetFocus

SwitchThisKey SwitcherStruc  <>

MessageEventProc	label fword
MessageEventProcOff	dd	?
		public	MessageEventProcSeg
MessageEventProcSeg	dw	?

		public	Ugly_TSR_Name
Ugly_TSR_Name		db	8 dup (0)

		public	VMDA_RWSelector
VMDA_RWSelector 	dw	?

		public	SYS_VM_BPriAdjusted
SYS_VM_BPriAdjusted	db	0

		public	SYS_VM_FPriAdjusted
SYS_VM_FPriAdjusted	db	0

		public	User_Busy_Flgs
User_Busy_Flgs		db	0

VxD_DATA_ENDS


VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_CODE_SEG

Extrn	PasteFinished:near
Extrn	VMDA_Get_Clip_Info:near
Extrn	PaintCaption:near
Extrn	CapDelay:near
Extrn	TerminateSwitcherScreen:near
Extrn	_RegisterVMHotKey:near
Extrn	Shell_HotKey:near
Extrn	Shell_SYSVMHotKey:near

;******************************************************************************
;
;   VMDA_Svc_Call - VMDOSAPP Calls
;
;  ENTRY:
;	EBP -> client frame
;	EBX = VM handle that called
;
;  EXIT:
;	Carry Clear to consume int
;	Carry Set to reflect int
;
;******************************************************************************

BeginProc VMDA_Svc_Call, PUBLIC

	movzx	eax, [ebp.Client_DX]		; Get function number
	cmp	eax, SHELL_SetFocus_Cur_VM
	je	short SkipSYSChk

	VMMcall Test_Sys_VM_Handle
IFDEF DEBUG
	jz	short VMCVMDC10
	debug_out "SHELL_VMDOSAPP_Call from non VM1 VM!!!!!"
VMCVMDC10:
ENDIF
	jnz	short VMDACall_Bad

SkipSYSChk:
	movzx	eax, [ebp.Client_DX]		; Get function number
	cmp	eax, Max_VMDA_Service
	jae	SHORT VMDACall_Bad
VMDACall_OK:
	Call	VMDA_Call_Table[eax*4]		; Call appropriate code
	ret

VMDACall_Bad:
IFDEF DEBUG
	movzx	eax, [ebp.Client_DX]
	Debug_Out "SHELL ERROR:  Invalid function #EAX passed from VMDOSAPP VM #EBX"
ENDIF
	mov	[ebp.Client_EAX], 0FFFFFFFFh
	setflag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	ret

EndProc VMDA_Svc_Call

BeginDoc
;******************************************************************************
;
;   SHELL_Event
;
;   DESCRIPTION:
;	Post an event in the windows shell to VMDOSAPP
;
;   ENTRY:
;	EBX is VM Handle for Event
;	ECX is event #
;	AX = wParam for event
;	High 16 bits EAX special boost flags
;	ESI is Call back proceedure for event (==0 if none)
;	EDX is reference data for event call back
;
;   EXIT:
;	Carry Clear
;	    Event placed in queue
;	    EAX is "Event Handle" of event ONLY VALID IF ENTRY ESI != 0
;	Carry Set
;	    Event NOT PLACED
;		VMDOSAPP not present
;		Insufficient memory for placement
;
;   CALL BACK:
;	Carry Set
;	    Event could not be placed in VMDOSAPP queue
;	    EDX = reference data
;	    NOTE THAT EBX != VM Handle of event!!!!!!!!!!!
;	Carry Clear
;	    Called when VMDOSAPP signals event processing complete
;	    EBP -> VMDOSAPP Client frame so registers can be accessed
;	    EDX = reference data
;	    NOTE THAT EBX != VM Handle of event!!!!!!!!!!!
;
;   USES:
;	Flags, EAX
;
;==============================================================================
EndDoc
;
; NOTE THAT THIS IS JUMPED TO FROM THE REAL SHELL_Event IN WSHELL.ASM.
;    It is done this way because SHELL_Event is declared LOCAL in SHELL.INC
;
BeginProc VMDA_EnQueue_Event,PUBLIC

	enter	0,0
	pushad

EQEntryEAX	equ	dword ptr [ebp-4]
EQEntryAX	equ	 word ptr [ebp-4]
SEwParam	equ	 word ptr [ebp-4]
EQEntryECX	equ	dword ptr [ebp-8]
SEEventNum	equ	dword ptr [ebp-8]
EQEntryEDX	equ	dword ptr [ebp-12]
SERefData	equ	dword ptr [ebp-12]
EQEntryEBX	equ	dword ptr [ebp-16]
SEVMHand	equ	dword ptr [ebp-16]
EQEntryTemp	equ	dword ptr [ebp-20]
EQEntryEBP	equ	dword ptr [ebp-24]
EQEntryESI	equ	dword ptr [ebp-28]
SECallBackAddr	equ	dword ptr [ebp-28]
EQEntryEDI	equ	dword ptr [ebp-32]
EQEntryEFlags	equ	dword ptr [ebp-36]

	SH_EV_queue_out "VMDA_Enqueue_Event"

	cmp	[MessageEventProcSeg],0
IFDEF DEBUG
	jnz	short EQE10
	SH_EV_queue_out "VMDA_Enqueue_Event with no VMDOSAPP to call"
;;;;	    trace_out "VMDA_EnQueue_Event with no VMDOSAPP to call"
EQE10:
ENDIF
	jz	EnQueueBadx

	mov	esi,[ListHndEvent]
	or	esi,esi
	jz	short EQE01

	VMMCall List_Allocate

	jnc	short EQE00
	xor	eax,eax
EQE00:
	or	eax,eax
EQE01:
IFDEF DEBUG
	jnz	short EQE05
	debug_out "Could not allocate Event structure VMDA_EnQueue_Event"
EQE05:
ENDIF
	jz	EnQueueBadx

	VMMCall List_Attach

	mov	esi,eax
	mov	eax,SECallBackAddr
	mov	[esi.EventIDCallBack],eax
	mov	eax,SERefData
	mov	[esi.EventIDRefData],eax

	mov	ebx,SEVMHand
	mov	[esi.EventIDVMHand],ebx
	mov	eax,EQEntryEAX
	mov	[esi.EventIDwParam],eax
	mov	eax,SEEventNum
	mov	[esi.EventIDMsgNum],eax
	mov	[esi.EventIDLink],0
    ;
    ; If the VM handle is not valid we cannot send this event because we
    ;	cannot look up the Window handle in the control block. This check
    ;	is intended to deal with a RACE where a bozo tries to send a
    ;	VDA_Display_Message as the VM is being destructed.
    ;
	VMMCall Validate_VM_Handle
IFDEF DEBUG
	jnc	short EQED20
	debug_out "VM handle for event #AX (VM #ebx) is suddenly gone VMDA_EnQueue_Event"
EQED20:
ENDIF
	jc	DEBFAR EnQueueBadx
    ;
    ; Check for event related boost
    ;
	cmp	eax,VDA_Display_Event
	jnz	short NoUpdBoost
	TestMem [esi.EventIDwParam],SE_WP_DispUpdBoost
	jz	short NoUpdBoost		; no boost, so don't need callback
	cmp	SECallBackAddr,0		; Need a call back for Boost
	jne	short NoUpdBoost		; to get undone properly.
	mov	SECallBackAddr,offset32 NullEventCallBack
NoUpdBoost:
	cmp	eax,VDA_FileSysChange
	jnz	short NoFSCBoost
IFDEF DEBUG
	cmp	SECallBackAddr,0
	jne	short EQD10
	debug_out "ERROR: VDA_FileSysChange must have a call back addr to work properly"
EQD10:
ENDIF
	SetFlag [esi.EventIDwParam],SE_WP_FilSysChgBoost
NoFSCBoost:
IFDEF DEBUG
	testmem [esi.EventIDwParam],SE_WP_PrtScBoost
	jz	short EQD20
	cmp	SECallBackAddr,0
	jne	short EQD20
	debug_out "ERROR: Using SE_WP_PrtScBoost must have a call back addr to work properly"
EQD20:
ENDIF
	mov	ecx,[SH_CB_Offset]
	lea	ecx,[ecx.SH_CB_VMDesc]
	movzx	eax,[ebx.ecx.VD_WindHand]
	mov	[esi.EventIDWindHand],eax
	mov	EQEntryEAX,esi

	VMMCall Get_Sys_VM_Handle
	VMMcall Wake_Up_VM			; Will NOT force task-switch

	mov	eax,High_Pri_Device_Boost
	mov	ecx, (PEF_Wait_For_STI OR PEF_Wait_Not_Crit OR PEF_Dont_Unboost)
	mov	edx,esi
	mov	esi,offset32 VMDA_PostMsg_PriCallBk

	SH_EV_queue_out "VMDA_Enqueue_Event Call_Priority_VM_Event"

	VMMCall Call_Priority_VM_Event

EnQueue_DoneOK:
	clc
EnQueue_Done:
IFDEF DEBUG
	jnc	short LMND20
	SH_EV_queue_out "VMDA_Enqueue_Event return FAILURE"
	jmp	short LMND30

LMND20:
	SH_EV_queue_out "VMDA_Enqueue_Event return OK"
LMND30:
ENDIF
	popad
	leave
	ret

EnQueueBadx:
	mov	EQEntryEAX,0FFFFFFFFh
	stc
	jmp	short EnQueue_Done

EndProc VMDA_EnQueue_Event

BeginProc NullEventCallBack

	ret

EndProc NullEventCallBack

BeginProc VMDA_PostMsg_PriCallBk

	SH_EV_queue_out "VMDA_PostMsg_PriCallBk Start - Begin Crit"

	xor	ecx, ecx		; We won't block since crit free
	VMMCall Begin_Critical_Section

	SH_EV_queue_out "VMDA_PostMsg_PriCallBk - Got Crit"

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short VPMPriCBD10
	debug_out "VMDA_PostMsg_PriCallBk Not in sys VM"
VPMPriCBD10:
ENDIF
	mov	esi,edx
	cmp	[esi.EventIDMsgNum],VDA_Nul_Boost_Event
	je	SkipPostMsg		; EDX is NON-zero on jump from above
	testmem [User_Busy_Flgs],UBF_UserBusy	; Can we Postmessage now?
	jnz	EnqueueMsgEvent 		; No.

	Push_Client_State

	VMMCall Begin_Nest_Exec

	mov	edx,[ebx.CB_Client_Pointer]
	ClrFlag [edx.Client_EFLAGS], TF_Mask	; Clear trace bit
	xor	eax,eax
	mov	[edx.Client_EBP],eax	; Turn off Windows BP chain chasing

	mov	eax,[esi.EventIDWindHand]

	VMMCall Simulate_Push		; hWnd

	mov	eax,[esi.EventIDMsgNum]

	VMMCall Simulate_Push		; wMsg

	mov	eax,[esi.EventIDwParam]

	VMMCall Simulate_Push		; wParam

	xor	eax,eax
	cmp	[esi.EventIDCallBack],0
	jz	short NoCallB1
	mov	eax,esi
NoCallB1:
	ror	eax,16

	VMMCall Simulate_Push		; HIWORD(lParam)

	ror	eax,16

	VMMCall Simulate_Push		; LOWORD(lParam)

	mov	cx,[MessageEventProcSeg]
	movzx	edx,word ptr [MessageEventProcOff]

	VMMCall Simulate_Far_Call

	SH_EV_queue_out "VMDA_PostMsg_PriCallBk Resume Exec to do PostMessage"

	VMMCall Resume_Exec

	SH_EV_queue_out "VMDA_PostMsg_PriCallBk Resume Exec returned"

	movzx	edx,[edx.Client_AX]

IFDEF DEBUG
	or	edx,edx
	jnz	short MsgPostedOK
	debug_out "Could not POSTMESSAGE VMDA_PostMsg_PriCallBk"
MsgPostedOK:
ENDIF

	VMMCall End_Nest_Exec

	Pop_Client_State

SkipPostMsg:
	mov	edi,[esi.EventIDwParam] 	; Recover Boost Flags
	cmp	[esi.EventIDCallBack],0
	jnz	short NoFreeNow
IFDEF DEBUG
	or	edx,edx
	jnz	short PMOK2
	debug_out "POSTMESSAGE failure discarded VMDA_PostMsg_PriCallBk"
PMOK2:
ENDIF
	mov	eax,esi
	mov	esi,[ListHndEvent]

	VMMCall List_Remove

	VMMCall List_Deallocate

NoFreeNowA:
	mov	edx,0000FFFFh			; Since there is no call back
NoFreeNow:
    ;
    ; Undo Boost to SYS VM
    ;
	mov	eax,High_Pri_Device_Boost
	neg	eax
	testmem [GlobalBoostFlags],(SE_WP_SetFocusBoost+SE_WP_SwitcherBoost+SE_WP_FilSysChgBoost+SE_WP_PrtScBoost+SE_WP_DispUpdBoost)
						; Already have boost set?
	jnz	short UndoBoost 		; yes, undo extra boost
	or	edx,edx 			; Did postmessage fail?
	jz	short UndoBoost 		; Yes, undo boost
	and	edi,SE_WP_SetFocusBoost+SE_WP_SwitcherBoost+SE_WP_FilSysChgBoost+SE_WP_PrtScBoost+SE_WP_DispUpdBoost
						; Boost on this guy?
	jz	short UndoBoost 		; No, undo all boost
	or	[GlobalBoostFlags],edi		; Set Global boost
	testreg edi,SE_WP_SetFocusBoost 	; Boost that needs Time out?
	jz	short NoTimOut			; No
	push	esi
	xor	esi,esi
	xchg	esi,[GlblTimeOutSFHnd]

	VMMCall Cancel_Time_Out

	mov	eax,SETFOCUSTIMEOUT
	mov	esi,offset32 SH_SF_TimeOut
;;;;	    xor     edx,edx		    ; No ref data

	VMMCall Set_Global_Time_Out

	mov	[GlblTimeOutSFHnd],esi
	pop	esi
NoTimOut:
	testreg edi,(SE_WP_SetFocusBoost+SE_WP_FilSysChgBoost+SE_WP_PrtScBoost+SE_WP_DispUpdBoost)
	jnz	short SetFocBoost
	mov	eax,(Low_Pri_Device_Boost * 2) - High_Pri_Device_Boost
	jmp	short UndoBoost

SetFocBoost:
	mov	eax,Low_Pri_Device_Boost - High_Pri_Device_Boost
UndoBoost:
	SH_EV_queue_out "VMDA_PostMsg_PriCallBk Un Boost SYS VM and End Crit"

	VMMCall Adjust_Exec_Priority

	VMMCall End_Critical_Section

	or	edx,edx
	jnz	short PMOK3
	mov	edx,[esi.EventIDRefData]
	stc					; Set carry properly
	push	esi
	SH_EV_queue_out "VMDA_PostMsg_PriCallBk Event Call back"
	call	[esi.EventIDCallBack]
	pop	eax
	mov	esi,[ListHndEvent]

	VMMCall List_Remove

	VMMCall List_Deallocate

PMOK3:
	SH_EV_queue_out "VMDA_PostMsg_PriCallBk End"
	ret

EnqueueMsgEvent:
	pushfd
	SH_EV_queue_out "VMDA_PostMsg_PriCallBk EnQueue event"
	cli
	mov	eax,[User_Busy_Event_Queue]
	or	eax,eax
	jnz	short AddToEnd
	mov	[User_Busy_Event_Queue],esi
EnqueueDone:
	popfd
	mov	edi,[esi.EventIDwParam] 	; Recover Boost Flags
	jmp	NoFreeNowA

AddToEnd:
	mov	ecx,[eax.EventIDLink]
	jecxz	SetLink
	mov	eax,ecx
	jmp	short AddToEnd

SetLink:
	mov	[eax.EventIDLink],esi
	jmp	short EnqueueDone

EndProc VMDA_PostMsg_PriCallBk


;******************************************************************************
;
;   VMDA_Get_Version
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Get_Ver
;
;   EXIT:
;	Client_EAX	= VMCTRL version number
;	Client_EBX	= VM1s VM Handle
;	Client_EFLAGS	= Carry clear
;
;   USES:
;	Client EAX,EBX,FLAGS
;
;==============================================================================

BeginProc VMDA_Get_Version

	VMMcall Get_Sys_VM_Handle
	mov	[ebp.Client_EBX], ebx			; Tell him VM1s handle
	mov	[ebp.Client_EAX], SHELL_Cur_Version
	ClrFlag [ebp.Client_EFLAGS], CF_Mask		; Clear carry
	ret

EndProc VMDA_Get_Version


;******************************************************************************
;
;   VMDA_Create_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Crt_VM
;	Client_ES:EDI -> Create VM structure
;
;   EXIT:
;	Client_EFLAGS	= Carry clear SUCCESS
;		Client_EAX    = VM Handle of new VM
;	Client_EFLAGS	= Carry Set ERROR
;		Client_EAX    = Error code
;
;   USES:
;	Client EAX,FLAGS
;
;==============================================================================

BeginProc VMDA_Create_VM

    ;
    ; "Relocate" the FWORD Create structure pointer
    ;
	movzx	esi,[ebp.Client_ES]	; Get create structure segment

	VMMCall _SelectorMapFlat,<ebx,esi,0>

	inc	eax
IFDEF DEBUG
	jnz	short VMDA_CV_D10
	debug_out "SelectorMapFlat failed 1 VMDA_Create_VM"
VMDA_CV_D10:
ENDIF
	jz	VMDA_CV_Create_Failed
	dec	eax
	mov	esi,eax
	add	esi,[ebp.Client_EDI]	; ESI -> Create VM structure
    ;
    ; "Relocate" the FWORD pointers in the Create structure
    ;
	movzx	eax,word ptr [esi.VD_ProgName+4]

	VMMCall _SelectorMapFlat,<ebx,eax,0>

	inc	eax
IFDEF DEBUG
	jnz	short VMDA_CV_D20
	debug_out "SelectorMapFlat failed 2 VMDA_Create_VM"
VMDA_CV_D20:
ENDIF
	jz	VMDA_CV_Create_Failed
	dec	eax
	add	dword ptr [esi.VD_ProgName],eax

	movzx	eax,word ptr [esi.VD_CmdLine+4]

	VMMCall _SelectorMapFlat,<ebx,eax,0>

	inc	eax
IFDEF DEBUG
	jnz	short VMDA_CV_D30
	debug_out "SelectorMapFlat failed 3 VMDA_Create_VM"
VMDA_CV_D30:
ENDIF
	jz	VMDA_CV_Create_Failed
	dec	eax
	add	dword ptr [esi.VD_CmdLine],eax

	movzx	eax,word ptr [esi.VD_DrivePath+4]

	VMMCall _SelectorMapFlat,<ebx,eax,0>

	inc	eax
IFDEF DEBUG
	jnz	short VMDA_CV_D40
	debug_out "SelectorMapFlat failed 4 VMDA_Create_VM"
VMDA_CV_D40:
ENDIF
	jz	short VMDA_CV_Create_Failed
	dec	eax
	add	dword ptr [esi.VD_DrivePath],eax

    ;
    ; Give VDD the information it needs to create the VM (PIF bits)
    ;
	mov	eax,[esi.VD_Flags2]
	and	eax,VD_F2_VDDPrivMask
	shr	eax,VD_F2_VDDPrivMinBit

	VxDCall VDD_PIF_State
    ;
    ; Create the VM
    ;
	mov	eax, Create_VM
	VMMcall System_Control
	jc	short VMDA_CV_Create_FailedGetErr      ;    N: Return error
    ;
    ; If ALL EXCLUSIVE and type was Windowed need to tell VMDOSAPP that
    ;	type changed.
    ;
	testmem [esi.VD_Flags],VD_F_Window
	jz	short Not_Wnd_VM
	testmem [All_VM_Excl_Flg],VMStat_Exclusive
	jz	short Not_Wnd_VM
	mov	ecx,[SH_CB_Offset]
	btr	[ebx.ecx.SH_CB_VMDesc.VD_Flags],VD_F_WindowBit
	btr	[esi.VD_Flags],VD_F_WindowBit
	mov	ecx,VDA_Type_Chng	; Tell VMDOSAPP type has changed
	xor	eax,eax 		; No wParam
	xor	esi,esi 		; No Call back
	xor	edx,edx

	VxDCall SHELL_Event

Not_Wnd_VM:
	mov	[ebp.Client_EAX], ebx		; Set new VM handle
	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
	ret

VMDA_CV_Create_FailedGetErr:
	xor	ecx,ecx
	xor	ebx,ebx

	VMMCall GetSetDetailedVMError	; Get detail Error

	jnz	short VMDA_CV_SetErr
VMDA_CV_Create_Failed:
	mov	eax, 08 		; Error generic insufficient memory
	xor	edx, edx
VMDA_CV_SetErr:
	mov	[ebp.Client_EAX], eax
	mov	[ebp.Client_EDX], edx
	SetFlag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	ret

EndProc VMDA_Create_VM


;******************************************************************************
;
;   VMDA_Destroy_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Destroy_VM
;	Client_EBX = Handle of VM To destroy
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Destroy_VM

	mov	ebx, [ebp.Client_EBX]

	public	VMDA_Destroy_VM_Internal
VMDA_Destroy_VM_Internal label near

	VMMCall Validate_VM_Handle

	jc	short VCDErr		; Ignore destroy on invalid handles

	VMMcall Test_Sys_VM_Handle
IFDEF DEBUG
	jnz	short VCD10
	debug_out "VMDA_Destroy_VM Sys VM"
VCD10:
ENDIF
	jz	short VCDErr		; Ignore destroy on System VM

	push	ebx

	VMMCall Get_Execution_Focus

	cmp	ebx,dword ptr [esp]
	jne	short No_Foc_Reset

	VMMcall Get_Sys_VM_Handle

	mov	eax,1			; Set execution focus too

	call	VMDA_Set_Focus_Internal

No_Foc_Reset:
	pop	ebx
	mov	esi,[SH_CB_Offset]
	SetFlag [ebx.esi.SH_CB_Flags],SH_CB_F_VMDADest
	inc	[ebx.esi.SH_CB_DoDestroy]
	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	short VCDDoDes

	VMMCall Nuke_VM

	jmp	short VCDErr

VCDDoDes:
	cmp	[ebx.esi.SH_CB_DoDestroy],1
	jbe	short VCDErr

	mov	eax, Destroy_VM
	VMMcall System_Control

VCDErr:
	ret

EndProc VMDA_Destroy_VM

;******************************************************************************
;
;   VMDA_SetFocus_Cur_VM
;
;   DESCRIPTION:
;	This call is provided for Windows (kernel and user) to call. It
;	deals with the case of Windows putting up a SYS MODAL message or dialog
;	box while Windows does not have the focus.
;
;   ENTRY:
;	Client_DX = SHELL_SetFocus_Cur_VM
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMDA_SetFocus_Cur_VM

	;;;;trace_out "VMDA_SetFocus_Cur_VM to #EBX"

	mov	eax, Set_Device_Focus
	xor	esi, esi		; No special flags
	xor	edx, edx		; Device critical
	VMMcall System_Control

	ClrFlag [ebp.Client_EFLAGS], CF_Mask; Clear carry
	ret

EndProc VMDA_SetFocus_Cur_VM

;******************************************************************************
;
;   VMDA_User_Busy
;
;   DESCRIPTION:
;	This call is provided for Windows user to call. It deals with some
;	cases associated with HOT KEY processing in Windows. This API allows
;	user to tell us "don't POSTMESSAGE now, hold it till later".
;
;   ENTRY:
;	Client_DX = SHELL_User_Busy_API
;	Client_AX == 0
;	    USER is becoming "free" (postmessages to VMDOSAPP OK)
;	Client_AX == 1
;	    USER is becoming "BUSY" (HOLD postmessages to VMDOSAPP)
;
;   EXIT:
;	Client_Flags = Carry clear
;	    OK
;	Client_Flags = Carry clear
;	    Error (bad parameter)
;
;   USES:
;
;==============================================================================

BeginProc VMDA_UserBusy

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short VDAUBD05
	debug_out "VMDA_UserBusy Not in sys VM"
VDAUBD05:
ENDIF
	xor	esi,esi
	xchg	esi,[GlblTimeOutUBHnd]

	VMMCall Cancel_Time_Out

	movzx	eax,[ebp.Client_AX]
	or	eax,eax
	jz	short FlushEvents
	cmp	eax,1
	jne	short VDAUBErr
GoBusy:

	SH_UB_queue_out "User_Busy_Set VMDA_UserBusy"

	bts	[User_Busy_Flgs],UBF_UserBusyBit
IFDEF DEBUG
	jnc	short VDAUBD10
	debug_out "WARNING: Nested call to set USER busy VMDA_UserBusy"
VDAUBD10:
ENDIF
	mov	eax, SWITCHERMAXWAITTIME
	mov	esi,offset32 User_Busy_TimeOut
;;;;	    xor     edx,edx			    ; No ref data

	VMMCall Set_Global_Time_Out

	mov	[GlblTimeOutUBHnd],esi
	jmp	short VDAUBOk

FlushEvents:

	SH_UB_queue_out "User_Busy_Clr VMDA_UserBusy"

	call	User_Busy_Clr
VDAUBOk:
	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
VDAUBDone:
	ret

VDAUBErr:
	debug_out "AX parameter #EAX out of range VMDA_UserBusy"
	SetFlag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	jmp	short VDAUBDone

EndProc VMDA_UserBusy

;******************************************************************************
;
;   User_Busy_TimeOut
;
;   DESCRIPTION:
;	This call handles the time out of the clear of user busy
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	All but SEGS EBP
;
;==============================================================================

BeginProc User_Busy_TimeOut

	SH_UB_queue_out "User_Busy_TimeOut"

	mov	[GlblTimeOutUBHnd],0

	VMMCall Get_Cur_VM_Handle
	VMMCall Test_Sys_VM_Handle

	je	short User_Busy_TimeOut_PriEvnt

	SH_UB_queue_out "User_Busy_TimeOut not in sys VM sheduling priority event"

	VMMCall Get_SYS_VM_Handle

	xor	eax,eax 		    ; No boost
	mov	ecx,PEF_Wait_For_STI + PEF_Wait_Not_Crit
;;;;	    xor     edx,edx		    ; No ref data
	mov	esi,offset32 User_Busy_TimeOut_PriEvnt

	VMMCall Call_Priority_VM_Event

	jmp	short UBTODone

	public	User_Busy_TimeOut_PriEvnt
User_Busy_TimeOut_PriEvnt label near

	call	User_Busy_Clr
UBTODone:
	ret

EndProc User_Busy_TimeOut

;******************************************************************************
;
;   User_Busy_Clr
;
;   DESCRIPTION:
;	This call performs the clear of user busy. It is called either
;	from the service, or from the time out.
;
;   ENTRY:
;	SYS VM must be current VM
;
;   EXIT:
;	None
;
;   USES:
;	All but SEGS EBP
;
;==============================================================================

BeginProc User_Busy_Clr

	SH_UB_queue_out "User_Busy_Clr"

	VMMCall Get_Cur_VM_Handle
	VMMCall Test_Sys_VM_Handle

IFDEF DEBUG
	je	short VDAUBD03
	debug_out "User_Busy_Clr Not in sys VM"
VDAUBD03:
ENDIF
	jne	UBCOk

	btr	[User_Busy_Flgs],UBF_UserBusyBit
IFDEF DEBUG
	jc	short VDAUBD20
	trace_out "WARNING: call to clear USER busy when not flagged busy or clear timed out VMDA_UserBusy"
	SH_UB_queue_out "clear USER busy when not flagged busy or clear timed out VMDA_UserBusy"
VDAUBD20:
ENDIF
	jnc	UBCOk
	bts	[User_Busy_Flgs],UBF_FlushBit
IFDEF DEBUG
	jnc	short VDAUBD30
	debug_out "WARNING: Nested call to clear USER busy User_Busy_Clr"
VDAUBD30:
ENDIF
	jc	UBCOk
NextEvent:
	testmem [User_Busy_Flgs],UBF_UserBusy
	jnz	UBCOkClr
	pushfd
	cli
	mov	esi,[User_Busy_Event_Queue]
	or	esi,esi
	jz	UBCOkClrPF
	mov	eax,[esi.EventIDLink]
	mov	[User_Busy_Event_Queue],eax
	popfd
IFDEF DEBUG
	cmp	[esi.EventIDMsgNum],VDA_Nul_Boost_Event
	jne	short VDAUBD40
	debug_out "VDA_Nul_Boost_Event on queue?? User_Busy_Clr"
VDAUBD40:
ENDIF
	xor	edx,edx 		; Flag failure
	cmp	[MessageEventProcSeg],0
IFDEF DEBUG
	jnz	short VDAUBD50
	debug_out "Non Empty queue with no VMDOSAPP to call User_Busy_Clr"
VDAUBD50:
ENDIF
	jz	SkipPostMsg2

	Push_Client_State

	VMMCall Begin_Nest_Exec

	mov	edx,[ebx.CB_Client_Pointer]
	ClrFlag [edx.Client_EFLAGS], TF_Mask	; Clear trace bit
	xor	eax,eax
	mov	[edx.Client_EBP],eax	; Turn off Windows BP chain chasing

	mov	eax,[esi.EventIDWindHand]

	VMMCall Simulate_Push		; hWnd

	mov	eax,[esi.EventIDMsgNum]

	VMMCall Simulate_Push		; wMsg

	mov	eax,[esi.EventIDwParam]

	VMMCall Simulate_Push		; wParam

	xor	eax,eax
	cmp	[esi.EventIDCallBack],0
	jz	short NoCallB1a
	mov	eax,esi
NoCallB1a:
	ror	eax,16

	VMMCall Simulate_Push		; HIWORD(lParam)

	ror	eax,16

	VMMCall Simulate_Push		; LOWORD(lParam)

	mov	cx,[MessageEventProcSeg]
	movzx	edx,word ptr [MessageEventProcOff]

	VMMCall Simulate_Far_Call

	VMMCall Resume_Exec

	movzx	edx,[edx.Client_AX]

IFDEF DEBUG
	or	edx,edx
	jnz	short MsgPostedOK2
	debug_out "Could not POSTMESSAGE User_Busy_Clr"
MsgPostedOK2:
ENDIF

	VMMCall End_Nest_Exec

	Pop_Client_State

SkipPostMsg2:
	mov	edi,[esi.EventIDwParam] 	; Recover Boost Flags
    ;
    ; Fix Boost to SYS VM if failure
    ;
	or	edx,edx
	jnz	NextEvent
FixSYSBoost:
	xor	eax,eax 			; Flag no boost change
	and	edi,SE_WP_SetFocusBoost+SE_WP_SwitcherBoost+SE_WP_FilSysChgBoost+SE_WP_PrtScBoost+SE_WP_DispUpdBoost
						; Boost on this guy?
	jz	short DoFlCB			; No, Boost is OK
	mov	edx,Low_Pri_Device_Boost * 2	; Assume SE_WP_SwitcherBoost
	mov	ecx,SE_WP_SwitcherBoostBit
	testreg edi,SE_WP_SwitcherBoost
	jnz	short ChkDBst
	mov	edx,Low_Pri_Device_Boost	; Others boost is this
	mov	ecx,SE_WP_SetFocusBoostBit
	testreg edi,SE_WP_SetFocusBoost
	jnz	short ChkDBst
	mov	ecx,SE_WP_FilSysChgBoostBit
	testreg edi,SE_WP_FilSysChgBoost
	jnz	short ChkDBst
	mov	ecx,SE_WP_DispUpdBoostBit
	testreg edi,SE_WP_DispUpdBoost
	jnz	short ChkDBst
	mov	ecx,SE_WP_PrtScBoostBit
ChkDBst:
	btr	[GlobalBoostFlags],ecx
	jnc	short DoFlCB
	cmp	cl,SE_WP_SetFocusBoostBit	; Boost with Time out?
	jne	short NoTimOut2 		; No
	push	esi
	xor	esi,esi
	xchg	esi,[GlblTimeOutSFHnd]

	VMMCall Cancel_Time_Out

	pop	esi
NoTimOut2:
	mov	eax,edx
	neg	eax
DoFlCB:
	push	eax				; Save boost adjust
	cmp	[esi.EventIDCallBack],0
	jz	short FreeIt
	mov	edx,[esi.EventIDRefData]
	stc					; Set carry properly
	push	esi
	call	[esi.EventIDCallBack]
	pop	esi
FreeIt:
	mov	eax,esi
	mov	esi,[ListHndEvent]

	VMMCall List_Remove

	VMMCall List_Deallocate

	pop	eax
	or	eax,eax
	jz	NextEvent

	VMMCall Adjust_Exec_Priority

	jmp	NextEvent

UBCOkClrPF:
	popfd
UBCOkClr:
	btr	[User_Busy_Flgs],UBF_FlushBit
UBCOk:
	ret

EndProc User_Busy_Clr

;******************************************************************************
;
;   VMDA_Chng_Hot_Key
;
;   DESCRIPTION:
;	Changes to hot key states
;
;   ENTRY:
;	Client_DX = SHELL_Chng_Hot_Key
;	Client_AX == 0 Clear all Non-VM hot keys (reset Windows app hot key
;			state to NONE).
;		  == 1 Change VM Hot Key, change hot key of EBX VM.
;		  == 2 Set Windows App Hot Key.
;	Client_EBX = Handle of VM To change hot key of, == 0 if VM not
;		       appropriate to call
;	Client_ES:EDI -> Hot key buffer which contains hot key definition
;
;   EXIT:
;	Carry Set
;	    Could not define hot key (calls 1,2).
;	Carry Clear
;	    Operation performed.
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Chng_Hot_Key

	cmp	[ebp.Client_AX],0
	je	DEBFAR VCHKClrAllSYS
	movzx	eax,[ebp.Client_ES]

	VMMCall _SelectorMapFlat,<ebx,eax,0>

	inc	eax
IFDEF DEBUG
	jnz	short VCHKD10
	debug_out "SelectorMapFlat failed VMDA_Chng_Hot_Key"
VCHKD10:
ENDIF
	jz	DEBFAR VCHKFail
	dec	eax
	add	eax,[ebp.Client_EDI]
	mov	edi,eax 			; EDI -> Hot key def buffer
	cmp	[ebp.Client_AX],1
	je	DEBFAR VCHKChngHK
;
; Function 2
;
VCHKSetWndHK:
IFDEF DEBUG
	cmp	[ebp.Client_AX],2
	je	short VCHKD20
	debug_out "Out of range AX function number VMDA_Chng_Hot_Key"
VCHKD20:
ENDIF
    ;
    ; Find a free spot in the SYSVMHKList array
    ;
	mov	esi,offset32 SYSVMHKList
	mov	ecx,MAXSYSVMHOTKEYS
VCHKFndHole:
	cmp	dword ptr [esi],0
	je	short VCHKGotSpot
	lea	esi,[esi+4]
	loop	VCHKFndHole
	debug_out "VMDA_Chng_Hot_Key func 2 No free spots in SYSVMHKList"
	jmp	short VCHKFail

VCHKGotSpot:

	cCall	_RegisterVMHotKey,<edi,<offset32 Shell_SYSVMHotKey>,0,Local_Key>

	or	eax,eax
IFDEF DEBUG
	jnz	short VCHKD25
	debug_out "VMDA_Chng_Hot_Key Func 2 Could not register hot key"
VCHKD25:
ENDIF
	jz	short VCHKFail
	mov	dword ptr [esi],eax
    ;
    ; Disable EAX hot key in the SYS VM. Note that EBX == SYS VM Handle
    ;
IFDEF DEBUG
	VMMCall Test_SYS_VM_Handle
	je	short VCHKD30
	debug_out "VMDA_Chng_Hot_Key func 2 EBX(#EBX) != SYS VM handle"
VCHKD30:
ENDIF

	VxDCall VKD_Local_Disable_Hot_Key

VCHKDoneOK:
	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
VCHKDone:
	ret

VCHKFail:
	SetFlag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	jmp	short VCHKDone

;
; Function 0
;
VCHKClrAllSYS:
	mov	esi,offset32 SYSVMHKList
	mov	ecx,MAXSYSVMHOTKEYS
VCHKClrLp:
	xor	eax,eax
	xchg	eax,dword ptr [esi]
	or	eax,eax
	jz	short VCHKClrSkip

	VxDCall VKD_Remove_Hot_Key

VCHKClrSkip:
	lea	esi,[esi+4]
	loop	VCHKClrLp
	jmp	short VCHKDoneOK

;
; Function 1
;
VCHKChngHK:
	mov	ebx,[ebp.Client_EBX]

	VMMCall Validate_VM_Handle
IFDEF DEBUG
	jnc	short VCHKD90
	debug_out "VMDA_Chng_Hot_Key Func 1 invalid VM Handle #EBX"
VCHKD90:
ENDIF
	jc	short VCHKFail

	VMMcall Test_Sys_VM_Handle
IFDEF DEBUG
	jnz	short VCHKD95
	debug_out "VMDA_Chng_Hot_Key Func 1 Sys VM"
VCHKD95:
ENDIF
	je	short VCHKFail
	mov	esi,[SH_CB_Offset]
	xor	eax,eax
	xchg	eax,[ebx.esi.SH_CB_HotKeyHandle]
	or	eax,eax
	jz	short VCHKSkipDereg

	VxDCall VKD_Remove_Hot_Key

VCHKSkipDereg:

	cCall	_RegisterVMHotKey,<edi,<offset32 Shell_HotKey>,ebx,Local_Key>

	or	eax,eax
	jnz	short VCHKSetHotKey
	debug_out "VMDA_Chng_Hot_Key Func 1 Could not register new VM hot key"
	jmp	VCHKFail

VCHKSetHotKey:
	mov	[ebx.esi.SH_CB_HotKeyHandle],eax
    ;
    ; Disable EAX hot key in the SYS VM.
    ;
	VMMCall Get_SYS_VM_Handle

	VxDCall VKD_Local_Disable_Hot_Key

	jmp	VCHKDoneOK

EndProc VMDA_Chng_Hot_Key

;******************************************************************************
;
;   VMDA_Set_Focus
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Set_Focus
;	Client_ECX = Count of Windows tasks which are not the Windows SHELL or
;			old apps.
;	Client_EBX = Handle of VM To set focus to
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Set_Focus

	mov	ebx, [ebp.Client_EBX]
	mov	eax, [ebp.Client_ECX]
	mov	[LastWndTaskCnt],eax

	mov	eax,1			; Set execution focus too

	public	VMDA_Set_Focus_Internal
VMDA_Set_Focus_Internal label near
	push	eax

	VMMCall Validate_VM_Handle

	jnc	short VMDASFOk

	Trace_out "VMDA_Set_Focus to invalid VM handle #EBX, change to SYS VM"

	VMMCall Get_SYS_VM_Handle

VMDASFOk:
IFDEF DEBUG
	pushad
	VMMCall Get_Cur_VM_Handle
	VMMCall Test_SYS_VM_Handle
	je	short OKYDOKEY
	debug_out "VMDA_Set_Focus/_Internal cur vm not sys vm"
OKYDOKEY:
	popad
ENDIF
	mov	esi,[SH_CB_Offset]

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	mov	eax, Set_Device_Focus
	mov	edx, VKD_Device_ID
	VMMcall System_Control

	testmem [ebx.esi.SH_CB_VMDesc.VD_Flags], VD_F_Window
	jnz	short WindowVM

	mov	eax, Set_Device_Focus
	mov	edx, VDD_Device_ID
	VMMcall System_Control

	mov	eax, Set_Device_Focus
	mov	edx, VMD_Device_ID
	VMMcall System_Control

	call	Set_Focus_SYS_VM_Adjust

SFDone:
	cmp	dword ptr [esp],0
	jz	short NoExecFocus

	VMMCall Set_Execution_Focus

NoExecFocus:

	VMMCall Get_SYS_VM_Handle

	btr	[GlobalBoostFlags],SE_WP_SetFocusBoostBit
	jnc	short NoBoostAction
	xor	esi,esi
	xchg	esi,[GlblTimeOutSFHnd]

	VMMCall Cancel_Time_Out

	mov	eax,Low_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

NoBoostAction:

	VMMCall End_Critical_Section

	pop	eax			; Discard execution focus flag
	ret

WindowVM:
	push	ebx

	VMMcall Get_Sys_VM_Handle

	mov	eax, Set_Device_Focus
	mov	edx, VDD_Device_ID
	VMMcall System_Control

	mov	eax, Set_Device_Focus
	mov	edx, VMD_Device_ID
	VMMcall System_Control

	VMMCall Get_Time_Slice_Priority

	cmp	[SYS_VM_FPriAdjusted],0
	je	short SFDoSysSet3
	mov	[SYS_VM_FPriAdjusted],0
	mov	ecx,[SYS_VM_TrueFPri]
SFDoSysSet3:
	or	eax,VMStat_High_Pri_Back + VMStat_Background
	cmp	[SYS_VM_BPriAdjusted],0
	jnz	short SkipSet1
	movzx	edx,dx
	mov	[SYS_VM_TrueBPri],edx
SkipSet1:
	mov	esi,[SH_CB_Offset]
	mov	edi,[SYS_VM_TrueBPri]
VM_ScanLP:

	VMMCall Get_Next_VM_Handle

	VMMCall Test_SYS_VM_Handle

	je	short GetAdjPriDone
	cmp	ebx,dword ptr [esp]
	je	short UseFPri
	testmem [ebx.CB_VM_Status],VMStat_Background
	jz	short VM_ScanLP
	cmp	di,[ebx.esi.SH_CB_VMDesc.VD_BPriority]
	jae	short VM_ScanLP
	mov	di,[ebx.esi.SH_CB_VMDesc.VD_BPriority]
	jmp	short VM_ScanLP

UseFPri:
	cmp	di,[ebx.esi.SH_CB_VMDesc.VD_FPriority]
	jae	short VM_ScanLP
	mov	di,[ebx.esi.SH_CB_VMDesc.VD_FPriority]
	jmp	short VM_ScanLP

GetAdjPriDone:
	shr	di,1
	movzx	edi,di
	cmp	edi,[SYS_VM_TrueBPri]
	jbe	short ResetPriAdj
	mov	edx,edi
	cmp	[SYS_VM_BPriAdjusted],0
	jnz	short SetPriAdj
	inc	[SYS_VM_BPriAdjusted]
	jmp	short SetPriAdj

ResetPriAdj:
	mov	edx,[SYS_VM_TrueBPri]
	mov	[SYS_VM_BPriAdjusted],0
SetPriAdj:

	VMMCall Set_Time_Slice_Priority
IFDEF DEBUG
	jnc	short SFD20
	debug_out "Set_Time_Slice_Priority of SYS VM failed 2??? VMDA_Set_Focus"
SFD20:
ENDIF

	pop	ebx
	jmp	SFDone

EndProc VMDA_Set_Focus

;**
;
; SH_SF_TimeOut - Time out the setfocus boost so it doesn't get stuck on
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	EAX, ESI, FLAGS
;
BeginProc SH_SF_TimeOut

	debug_out "SETFOCUS boost timed out SH_SF_TimeOut"

	mov	[GlblTimeOutSFHnd],0
	btr	[GlobalBoostFlags],SE_WP_SetFocusBoostBit
IFDEF DEBUG
	jc	short SFTD10
	debug_out "SH_SF_TimeOut SETFOCUS boost not set"
SFTD10:
ENDIF
	jnc	short SFTOSkip

	VMMCall Get_SYS_VM_Handle

	mov	eax,Low_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

SFTOSkip:
	ret

EndProc SH_SF_TimeOut


;******************************************************************************
;
;   Set_Focus_SYS_VM_Adjust
;
;   DESCRIPTION:
;	Do adjustment to SYS vm priority for running an old app
;
;   ENTRY:
;	EBX = VM Handle which is to have focus
;	MUST BE IN CRITICAL SECTION
;
;   EXIT:
;	None
;
;   USES:
;	All but SEGS,EBP,EBX
;
;==============================================================================

BeginProc Set_Focus_SYS_VM_Adjust,PUBLIC

	push	ebx

	VMMCall Get_SYS_VM_Handle

	VMMCall Get_Time_Slice_Priority

	and	eax,NOT VMStat_High_Pri_Back
	or	eax,VMStat_Background	; Assume we have some windows apps to run
	cmp	[SYS_VM_BPriAdjusted],0
	jz	short SFDoSysSet
	mov	[SYS_VM_BPriAdjusted],0
	mov	edx,[SYS_VM_TrueBPri]
SFDoSysSet:
	cmp	ebx,dword ptr [esp]	; Setting focus to SYS VM?
	jne	short SFUnDoSysFSet	; No
	mov	esi,[SH_CB_Offset]
	cmp	[SYS_VM_FPriAdjusted],0
	jnz	short SkipSet2
	movzx	ecx,cx
	mov	[SYS_VM_TrueFPri],ecx
SkipSet2:
	mov	edi,[SYS_VM_TrueFPri]
VM_ScanLP2:

	VMMCall Get_Next_VM_Handle

	VMMCall Test_SYS_VM_Handle

	je	short GetAdjPriDone2
	testmem [ebx.CB_VM_Status],VMStat_Background
	jz	short VM_ScanLP2
	cmp	di,[ebx.esi.SH_CB_VMDesc.VD_BPriority]
	jae	short VM_ScanLP2
	mov	di,[ebx.esi.SH_CB_VMDesc.VD_BPriority]
	jmp	short VM_ScanLP2

GetAdjPriDone2:
	shr	di,1
	movzx	edi,di
	cmp	edi,[SYS_VM_TrueFPri]
	jbe	short ResetPriAdj2
	mov	ecx,edi
	cmp	[SYS_VM_FPriAdjusted],0
	jnz	short SFDoSysSet2
	inc	[SYS_VM_FPriAdjusted]
	jmp	short SFDoSysSet2

ResetPriAdj2:
	mov	ecx,[SYS_VM_TrueFPri]
	mov	[SYS_VM_FPriAdjusted],0
	jmp	short SFDoSysSet2

SFUnDoSysFSet:
	cmp	[LastWndTaskCnt],0
	jne	short NoClrBack
    ;
    ; No windows apps to run besides SHELL, clear SYS VM background bit
    ;
	and	eax,NOT VMStat_Background
NoClrBack:
	cmp	[SYS_VM_FPriAdjusted],0
	je	short SFDoSysSet2
	mov	[SYS_VM_FPriAdjusted],0
	mov	ecx,[SYS_VM_TrueFPri]
SFDoSysSet2:

	VMMCall Set_Time_Slice_Priority
IFDEF DEBUG
	jnc	short SFD10
	debug_out "Set_Time_Slice_Priority of SYS VM failed 1??? Set_Focus_SYS_VM_Adjust"
SFD10:
ENDIF
	pop	ebx
	ret

EndProc Set_Focus_SYS_VM_Adjust


;******************************************************************************
;
;   VMDA_Debug_Out
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_EDX = SHELL_Debug_Out
;	Client_CS:ESI -> Message
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Debug_Out

IFDEF DEBUG
	movzx	eax,[ebp.Client_CS]	; Get create structure segment

	VMMCall _SelectorMapFlat,<ebx,eax,0>

	mov	esi,eax
	add	esi,[ebp.Client_ESI]

	mov	eax,[ebp.Client_EAX]
	mov	ebx,[ebp.Client_EBX]
	mov	ecx,[ebp.Client_ECX]
	mov	edi,[ebp.Client_EDI]

	trace_out "Debug_Out Signal from VMDOSAPP"
	trace_out "    EAX = #EAX"
	trace_out "    EBX = #EBX"
	trace_out "    ECX = #ECX"
	trace_out "    EDI = #EDI"

	movzx	eax,[ebp.Client_BP]
	movzx	ebx,[ebp.Client_SP]

	trace_out "    BP  = #EAX"
	trace_out "    SP  = #EBX"

	movzx	eax,[ebp.Client_SS]
	movzx	ebx,[ebp.Client_ES]
	movzx	ecx,[ebp.Client_DS]

	trace_out "    ES  = #EBX"
	trace_out "    SS  = #EAX"
	trace_out "    DS  = #ECX"

	movzx	eax,[ebp.Client_CS]
	movzx	ebx,[ebp.Client_IP]

	trace_out "    CS:IP  = #EAX:#EBX"
	trace_out " "
	trace_out "Message: ", 0

	VMMcall Out_Debug_String

	trace_out " "
	debug_out " "
ENDIF
	ret

EndProc VMDA_Debug_Out


;******************************************************************************
;
;   VMDA_Get_SYS_VM_Info
;
;   DESCRIPTION:
;	Get information for SYS VM. USED BY WINDOWS CONTROL PANEL
;
;   ENTRY:
;	Client_DX =  SHELL_Get_SYSVM_Info
;
;   EXIT:
;	carry set
;	    Error, No info
;	carry Clear
;	    Client_AX SYS VM Flags (VMStat_Exclusive)
;	    Client_CX SYS VM Foreground priority
;	    Client_BX SYS VM Background priority
;	    Client_SI System Time Slice granularity in mil Secs
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Get_SYS_VM_Info

	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry

	VMMCall Get_Time_Slice_Granularity

	mov	[ebp.Client_SI],ax

	VMMCall Get_Time_Slice_Priority

	and	eax,VMStat_Exclusive		; Exclusive bit only
	mov	[ebp.Client_AX],ax
	mov	[ebp.Client_CX],cx
	mov	[ebp.Client_BX],dx
VMDAGSIDone:
	ret

EndProc VMDA_Get_SYS_VM_Info

;******************************************************************************
;
;   VMDA_Set_SYS_VM_Info
;
;   DESCRIPTION:
;	Set information for SYS VM. USED BY WINDOWS CONTROL PANEL
;
;   ENTRY:
;	Client_DX = SHELL_Set_SYSVM_Info
;	Client_AX SYS VM Flags (VMStat_Exclusive)
;	Client_CX SYS VM Foreground priority
;	Client_BX SYS VM Background priority
;	Client_SI System Time Slice granularity in mil Secs
;
;   EXIT:
;	carry set
;	    Error, info not set
;	carry Clear
;	    OK
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Set_SYS_VM_Info

	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	movzx	eax,[ebp.Client_SI]
	test	eax, eax
	jz	VMDASSIFailz
	cmp	eax, 10000
	ja	VMDASSIFailz

	VMMCall Get_Time_Slice_Priority

	movzx	edi,[ebp.Client_AX]
	test	edi,NOT VMStat_Exclusive
IFDEF DEBUG
	jz	short VMDASSI20
	debug_out "VMDA_Set_SYS_VM_Info Bad bits set in AX #DI"
VMDASSI20:
ENDIF
	jnz	DEBFAR VMDASSIFail
	or	edi,[All_VM_Excl_Flg]
	mov	esi,[SH_CB_Offset]
	mov	[ebx.esi.SH_CB_VMDesc.VD_FPriority],cx
	mov	[ebx.esi.SH_CB_VMDesc.VD_BPriority],dx
	ClrFlag [ebx.esi.SH_CB_VMDesc.VD_Flags],VD_F_Exclusive
	or	[ebx.esi.SH_CB_VMDesc.VD_Flags],edi
	and	eax,NOT VD_F_Exclusive
	or	eax,edi
	cmp	[ebp.Client_CX],1
	jb	DEBFAR VMDASSIFailx
	cmp	[ebp.Client_CX],10000
	ja	DEBFAR VMDASSIFailx
	cmp	[ebp.Client_BX],1
	jb	DEBFAR VMDASSIFaily
	cmp	[ebp.Client_BX],10000
	ja	DEBFAR VMDASSIFaily
	movzx	ecx,[ebp.Client_CX]
	movzx	edx,[ebp.Client_BX]
	mov	[ebx.esi.SH_CB_VMDesc.VD_FPriority],cx
	mov	[ebx.esi.SH_CB_VMDesc.VD_BPriority],dx
IFDEF DEBUG
	pushad
	VMMCall Get_Cur_VM_Handle
	VMMCall Test_SYS_VM_Handle
	je	short OKYDOKEY2
	debug_out "VMDA_Set_SYS_VM_Info cur vm not sys vm"
OKYDOKEY2:
	popad
ENDIF
	VMMCall Set_Time_Slice_Priority

IFDEF DEBUG
	jnc	short VMDASSI30
	debug_out "VMDA_Set_SYS_VM_Info Set_Time_Slice_Priority failed"
VMDASSI30:
ENDIF
	jc	short VMDASSIFail
	movzx	eax,[ebp.Client_SI]

	VMMCall Set_Time_Slice_Granularity

VMDASSIDone:

	VMMCall End_Critical_Section

	ret

VMDASSIFailz:
	debug_out "VMDA_Set_SYS_VM_Info Bad time slice granularity value"
IFDEF DEBUG
	jmp	short VMDASSIFail
ENDIF
VMDASSIFailx:
	debug_out "VMDA_Set_SYS_VM_Info Bad forground priority value"
IFDEF DEBUG
	jmp	short VMDASSIFail
ENDIF
VMDASSIFaily:
	debug_out "VMDA_Set_SYS_VM_Info Bad background priority value"
VMDASSIFail:
	SetFlag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	jmp	short VMDASSIDone

EndProc VMDA_Set_SYS_VM_Info


;******************************************************************************
;
;   VMDA_Set_VM_State
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Set_VM_Type
;	Client_EBX = Handle of VM To set state of
;	Client_ES:EDI -> Create VM structure indicating new state
;
;   EXIT:
;	Carry Set
;	Carry Clear
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Set_VM_State

	movzx	edi, [ebp.Client_ES]

	VMMCall _SelectorMapFlat,<ebx,edi,0>

	inc	eax
IFDEF DEBUG
	jnz	short SVMS10
	debug_out "SelectorMapFlat failed 1 VMDA_Set_VM_State"
SVMS10:
ENDIF
	jz	SVMSErr
	dec	eax
	mov	edi,eax
	add	edi,[ebp.Client_EDI]

	mov	ebx, [ebp.Client_EBX]

	VMMCall Validate_VM_Handle
IFDEF DEBUG
	jnc	short SVMS15
	debug_out "VMDA_Set_VM_State invalid VM Handle #EBX"
SVMS15:
ENDIF
	jc	SVMSErr

	VMMcall Test_Sys_VM_Handle
IFDEF DEBUG
	jnz	short SVMS20
	debug_out "VMDA_Set_VM_State Sys VM"
SVMS20:
ENDIF
	jz	SVMSErr
    ;
    ; Get the type and priorities
    ;
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	VMMCall Get_Time_Slice_Priority

	mov	esi,[SH_CB_Offset]

	mov	[ebx.esi.SH_CB_VMDesc.VD_FPriority],cx
	mov	[ebx.esi.SH_CB_VMDesc.VD_BPriority],dx
	mov	edx,eax
	and	eax,VMStat_Exclusive + VMStat_Background
	ClrFlag [ebx.esi.SH_CB_VMDesc.VD_Flags],(VD_F_Exclusive+VD_F_Background)
	or	[ebx.esi.SH_CB_VMDesc.VD_Flags],eax
	mov	ecx,[ebx.esi.SH_CB_VMDesc.VD_Flags]
	and	ecx,VD_F_Window + VD_F_Suspended
	or	eax,ecx
	mov	ecx,[edi.VD_Flags]
	or	ecx,[All_VM_Excl_Flg]
	and	ecx,VD_F_Exclusive + VD_F_Background + VD_F_Window + VD_F_Suspended
	cmp	ecx,eax
	jz	short NoStatChng
	and	edx,NOT (VMStat_Exclusive + VMStat_Background)
	push	eax
	push	ecx
	and	ecx,NOT (VD_F_Window + VD_F_Suspended)
	or	edx,ecx
	pop	ecx
	push	ecx
	and	eax,VD_F_Window
	and	ecx,VD_F_Window
	cmp	ecx,eax
	jz	short NoStatChngP	; No change to Windowed bit
    ;
    ; Changing Windowed bit
    ;	ecx == 0 if was windowed, going non-windowed
    ;	ecx != 0 if was non-windowed, going windowed
    ;
	testmem [All_VM_Excl_Flg],VMStat_Exclusive
	jz	short ChngOK
	or	ecx,ecx
	jz	short ChngOK
	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
	jz	DEBFAR SVMSErrEndP2
ChngOK:
	mov	eax,ecx

	VxDCall VDD_Set_VMType

NoStatChngP:
	pop	ecx
	pop	eax
	push	ecx
	and	eax,VD_F_Suspended
	and	ecx,VD_F_Suspended
	cmp	ecx,eax
	jz	short NoStatChngP2	; No change to Suspended bit, carry clear
	or	ecx,ecx
	jnz	short SVMSSuspended	; Going suspended

	VMMCall Resume_VM

	jmp	short NoStatChngP2

SVMSSuspended:

	VMMCall Suspend_VM

NoStatChngP2:
	pop	ecx
	jc	short SVMSErrEnd
NoStatChng:
	mov	eax,edx
	ClrFlag [ebx.esi.SH_CB_VMDesc.VD_Flags],(VD_F_Exclusive+VD_F_Background+VD_F_Window+VD_F_Suspended)
	or	[ebx.esi.SH_CB_VMDesc.VD_Flags],ecx
	movzx	ecx,[edi.VD_FPriority]
	movzx	edx,[edi.VD_BPriority]
	mov	[ebx.esi.SH_CB_VMDesc.VD_FPriority],cx
	mov	[ebx.esi.SH_CB_VMDesc.VD_BPriority],dx
IFDEF DEBUG
	pushad
	VMMCall Get_Cur_VM_Handle
	VMMCall Test_SYS_VM_Handle
	je	short OKYDOKEY3
	debug_out "VMDA_Set_VM_State cur vm not sys vm"
OKYDOKEY3:
	popad
ENDIF
	VMMCall Set_Time_Slice_Priority

	jc	short SVMSErrEndA

	VMMCall End_Critical_Section

	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
SVMSDone:
	ret

SVMSErrEndA:
	debug_out "Set_Time_Slice_Priority failed VMDA_Set_VM_State"
SVMSErrEnd:

	VMMCall End_Critical_Section

SVMSErr:
	SetFlag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	jmp	short SVMSDone

SVMSErrEndP2:
	pop	ecx
	pop	eax
	jmp	short SVMSErrEnd

EndProc VMDA_Set_VM_State


;******************************************************************************
;
;   VMDA_Get_VM_State
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Get_VM_Type
;	Client_EBX = Handle of VM To get type of
;	Client_ES:EDI -> Create VM structure to copy state into
;
;   EXIT:
;	Client_EAX = type of VM
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Get_VM_State

	movzx	edi, [ebp.Client_ES]

	VMMCall _SelectorMapFlat,<ebx,edi,0>

	inc	eax
IFDEF DEBUG
	jnz	short GVMS10
	debug_out "SelectorMapFlat failed 1 VMDA_Get_VM_State"
GVMS10:
ENDIF
	jz	DEBFAR GVMSErr
	dec	eax
	mov	edi,eax
	add	edi,[ebp.Client_EDI]

	mov	ebx, [ebp.Client_EBX]

	VMMCall Validate_VM_Handle
IFDEF DEBUG
	jnc	short GVMS15
	debug_out "VMDA_Get_VM_State invalid VM Handle #EBX"
GVMS15:
ENDIF
	jc	short GVMSErr

	VMMcall Test_Sys_VM_Handle
IFDEF DEBUG
	jnz	short GVMS20
	debug_out "VMDA_Get_VM_State Sys VM"
GVMS20:
ENDIF
	jz	short GVMSErr
    ;
    ; Get the type and priorities
    ;
	VMMCall Get_Time_Slice_Priority

	mov	esi,[SH_CB_Offset]

	mov	[edi.VD_FPriority],cx
	mov	[ebx.esi.SH_CB_VMDesc.VD_FPriority],cx
	mov	[edi.VD_BPriority],dx
	mov	[ebx.esi.SH_CB_VMDesc.VD_BPriority],dx
	and	eax,VMStat_Exclusive + VMStat_Background
	mov	ecx,[ebx.esi.SH_CB_VMDesc.VD_Flags]
	and	ecx,VD_F_Window + VD_F_ExitClose
	or	eax,ecx
	ClrFlag [edi.VD_Flags],(VD_F_Exclusive+VD_F_Background+VD_F_Window+VD_F_ExitClose)
	ClrFlag [ebx.esi.SH_CB_VMDesc.VD_Flags],(VD_F_Exclusive+VD_F_Background+VD_F_Window+VD_F_ExitClose)
	or	[edi.VD_Flags],eax
	or	[ebx.esi.SH_CB_VMDesc.VD_Flags],eax

	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry

GVMSDone:
	ret

GVMSErr:
	SetFlag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	jmp	short GVMSDone

EndProc VMDA_Get_VM_State


;******************************************************************************
;
;   VMDA_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_VMDA_Init
;	Client_ES:EDI -> VMDA_Init_Struc structure
;   EXIT:
;	Carry Set
;	    ERROR - Could not create ALIAS selector most likely
;	Carry Clear
;	    Client_DX	    = RING 1 ALIAS for WIN386 DS so VMDOSAPP can
;			      look at protected mode addresses
;
;	    Client_EBX	    low 4 bytes of ugly TSR name
;	    Client_ECX	    High 4 bytes of ugly TSR name
;			    Both = 0 if there isn't one.
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Init

IFDEF DEBUG
	cmp	[MessageEventProcSeg],0
	jz	short ID10
	debug_out "VMDA_Init with proc addrs already set"
ID10:
ENDIF
	movzx	eax,[VMDA_RWSelector]
	or	eax,eax
IFDEF DEBUG
	jz	short ID20
	debug_out "VMDA_Init with VMDA_RWSelector already set"
ID20:
ENDIF
	jnz	short GotSel

	VMMCall _GetAppFlatDSAlias
    ;
    ; NOTE THAT VMDOSAPP NEEDS A R/W VERSION OF THIS SELECTOR BECAUSE THE
    ;	CLIPBOARD API WRITES USING IT.
    ;
	mov	esi,eax 		; Save this in case of trouble

	VMMCall _GetDescriptor,<eax,0,0>

	mov	ecx,edx
	or	ecx,eax
	jz	DEBFAR GetRWDescFail
	or	edx,00000000000000000000001000000000B ; Set writeable bit

	VMMCall _Allocate_GDT_Selector,<edx,eax,0>

	or	eax,eax
	jz	short GetRWDescFail
	mov	[VMDA_RWSelector],ax
GotSel:
	mov	[ebp.Client_EDX],eax

	movzx	edi, [ebp.Client_ES]

	VMMCall _SelectorMapFlat,<ebx,edi,0>

	inc	eax
IFDEF DEBUG
	jnz	short VMDAI10
	debug_out "SelectorMapFlat failed 1 VMDA_Init"
VMDAI10:
ENDIF
	jz	short VMDAIFail
	dec	eax
	mov	edi,eax
	add	edi,[ebp.Client_EDI]
	pushfd
	cli
	mov	ax,word ptr [edi.VMDA_PostMesssageProc+4]
	mov	[MessageEventProcSeg],ax
	mov	eax,dword ptr [edi.VMDA_PostMesssageProc]
	mov	[MessageEventProcOff],eax
	popfd

;
;   Don't do this since we need static colors because you may put up a message
;   mode screen before an old app has been started.
;

    ;;	  mov	  eax,[edi.VMDA_MssgScnBCol]
    ;;	  mov	  [MessgBackColor],eax
    ;;	  mov	  eax,[edi.VMDA_MssgScnFCol]
    ;;	 mov	 [MessgFgndColor],eax

	mov	eax,dword ptr [Ugly_TSR_Name]
	mov	[ebp.Client_EBX],eax
	mov	eax,dword ptr [Ugly_TSR_Name+4]
	mov	[ebp.Client_ECX],eax
	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
VMDAIDone:
	ret

VMDAIFail:
	SetFlag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	jmp	short VMDAIDone

GetRWDescFail:
	trace_out "Could not allocate R/W version of app flat DS alias."
	trace_out "Giving VMDOSAPP Read Only version which means get clipbaord"
	debug_out "   stuff calls will fail."
	mov	eax,esi
	jmp	GotSel

EndProc VMDA_Init


;******************************************************************************
;
;   VMDA_Exit
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_VMDA_Exit
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Exit

	pushfd

	xor	ecx,ecx
	xchg	cx,[VMDA_RWSelector]
	or	ecx,ecx
IFDEF DEBUG
	jnz	short VE10
	trace_out "VMDA_Exit with no VMDA_RWSelector"
VE10:
ENDIF
	jz	short NoSelFree

	VMMCall _Free_GDT_Selector,<ecx,0>

NoSelFree:
	xor	ecx,ecx
	cmp	[MessageEventProcSeg],cx
IFDEF DEBUG
	jnz	short IDE10
	trace_out "VMDA_Exit with NO addresses set"
IDE10:
ENDIF
	jz	short JustZeroStuff
	cli

JustZeroStuff:
	mov	[MessageEventProcSeg],cx
	mov	[MessageEventProcOff],ecx
	popfd
    ;
    ; Clear off the SYS VM Windows hot keys when Winoldap leaves
    ;
	mov	esi,offset32 SYSVMHKList
	mov	ecx,MAXSYSVMHOTKEYS
VCHKClrLp2:
	xor	eax,eax
	xchg	eax,dword ptr [esi]
	or	eax,eax
	jz	short VCHKClrSkip2

	VxDCall VKD_Remove_Hot_Key

VCHKClrSkip2:
	lea	esi,[esi+4]
	loop	VCHKClrLp2
	ret

EndProc VMDA_Exit

;******************************************************************************
;
;   VMDA_Get_FileSysChng
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Get_FileSysChng
;	Client_EDI = Event ID from message event (lParam)
;
;   EXIT:
;	Client_ESI  -> VMDA_FileSysChng structure (relative to RING 1 DS ALIAS)
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Get_FileSysCg

	mov	esi,[ebp.Client_EDI]
	mov	esi,[esi.EventIDRefData]	; Message structure pointer
	mov	[ebp.Client_ESI],esi
	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
	ret

EndProc VMDA_Get_FileSysCg

;******************************************************************************
;
;   VMDA_Query_Dest
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Query_Destroy
;	Client_EBX = VM Handle
;
;   EXIT:
;	Carry Set
;	    problem
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Query_Dest

	ClrFlag [ebp.Client_EFLAGS], CF_Mask ; Clear carry
	mov	ebx, [ebp.Client_EBX]

	VMMCall Validate_VM_Handle

	jc	short VDAQDDone 	; Always OK to destroy invalid VM handle

	VMMcall Test_Sys_VM_Handle
IFDEF DEBUG
	jnz	short VDAQ20
	debug_out "VMDA_Query_Dest on Sys VM"
VDAQ20:
ENDIF
	jz	short VDAQDErr

	mov	eax, Query_Destroy
	VMMcall System_Control
	jc	short VDAQDErr
VDAQDDone:
	ret

VDAQDErr:
	SetFlag [ebp.Client_EFLAGS], CF_Mask
	jmp	short VDAQDDone

EndProc VMDA_Query_Dest

;******************************************************************************
;
;   VMDA_Get_TermInfo (also CrashInfo)
;
;   DESCRIPTION:
;	Get Extended error info for termination and crash.
;
;   ENTRY:
;	Client_DX = SHELL_Get_TermInfo
;	Client_EDI = Event ID from message event (lParam)
;
;   EXIT:
;	Client_EAX  = Error Code
;	Client_EDX  = Device name text pointer (relative to RING 1 DS ALIAS)
;		    = 0 if no associated device name
;	Client_ECX  = Exit code
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Get_TermInfo

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short GTI10
	debug_out "VMDA_Get_TermInfo Not in sys VM"
GTI10:
ENDIF
	mov	esi,[ebp.Client_EDI]
	mov	esi,[esi.EventIDRefData]	; Term structure pointer
	mov	eax,[esi.TermErrCd]
	mov	edx,[esi.TermErrCdRef]
	mov	ecx,[esi.TermExitCode]
	mov	[ebp.Client_EDX],edx
	mov	[ebp.Client_EAX],eax
	mov	[ebp.Client_ECX],ecx
	ret

EndProc VMDA_Get_TermInfo

;******************************************************************************
;
;   VMDA_Get_Message
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Get_Message
;	Client_EDI = Event ID from message event (lParam)
;
;   EXIT:
;	Client_EAX  = Message type parms
;	Client_EDX  = Message text pointer (relative to RING 1 DS ALIAS)
;	Client_ECX  = Caption text pointer (relative to RING 1 DS ALIAS)
;		      == 0 if standard caption
;
;		      NOTE THAT CAPTION MUST NOT BE > 80 characters
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Get_Message

	mov	esi,[ebp.Client_EDI]
	mov	esi,[esi.EventIDRefData]	; Message structure pointer
	mov	eax,[esi.MessgTextPtr]
	mov	[ebp.Client_EDX],eax
	mov	eax,[esi.MessgCapPtr]
	mov	[ebp.Client_ECX],eax
	mov	eax,[esi.MessgFlags]
	mov	[ebp.Client_EAX],eax
    ;
    ; At this point we will undo the boost we gave the SYS VM for this
    ;	message, this prevents us from pigging up everything when we may
    ;	not need to. Since SYS VM now has focus so he'll continue
    ;	to run.
    ;
	btr	[esi.MessgPrivFlags],MSF_HasBoostBit
	jnc	short GMNoUndo
IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short GMD10
	debug_out "VMDA_Get_Message Not in sys VM"
GMD10:
ENDIF
	mov	eax,High_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

GMNoUndo:
	ret

EndProc VMDA_Get_Message


;******************************************************************************
;
;   VMDA_Get_Cont_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Get_Contention_Info
;	Client_EDI = Event ID from message event (lParam)
;
;   EXIT:
;	Client_ESI  -> Device Name
;	Client_EDX  = The "other" VM Handle involved (the VM Handle the
;			event is sent on is one, this is the "other")
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Get_Cont_Info

	mov	esi,[ebp.Client_EDI]
	mov	esi,[esi.EventIDRefData]	; Contention structure pointer
	mov	eax,[esi.ContenOwnVMHnd]
	mov	[ebp.Client_EDX],eax
	lea	eax,[esi.ContenDevName]
	mov	[ebp.Client_ESI],eax
	ret

EndProc VMDA_Get_Cont_Info


;******************************************************************************
;
;   VMDA_Set_Paste
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Set_Paste
;	Client_EBX = Handle of VM To paste into
;	Client_ECX = Size in bytes of ES:EDI buffer
;	Client_ES:EDI -> Data to paste
;
;   EXIT:
;	Client_EFLAGS carry clear
;	    OK paste started
;	Client_EFLAGS carry set
;	    ERROR
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Set_Paste

	ClrFlag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
	push	ebx				; SYS VM Handle
	mov	ebx,[ebp.Client_EBX]

	VMMCall Validate_VM_Handle

	mov	edx,ebx 			; Pasting VM Handle to EDX
	pop	ebx				; SYS VM Handle
IFDEF DEBUG
	jnc	short SPD05
	debug_out "VMDA_Set_Paste Invalid VM Handle #EDX"
SPD05:
ENDIF
	jc	PasteError
	mov	edi,[SH_CB_Offset]
	bts	[edx.edi.SH_CB_VMDesc.VD_Flags],VD_F_PastingBit
IFDEF DEBUG
	jnc	short SPD10
	debug_out "VMDA_Set_Paste to VM #EDX already pasting"
SPD10:
ENDIF
	jc	DEBFAR PasteError

	movzx	eax, [ebp.Client_ES]

	VMMCall _SelectorMapFlat,<ebx,eax,0>

	inc	eax
IFDEF DEBUG
	jnz	short SPD20
	debug_out "SelectorMapFlat failed VMDA_Set_Paste"
SPD20:
ENDIF
	jz	short PasteErrorClrPstBit
	dec	eax

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section		; This prevents a race on
						;   small pastes with regard
						;   to enabling and disabling
						;   the cancel paste hot keys
	add	eax,[ebp.Client_EDI]
	mov	ebx,[ebp.Client_EBX]
	mov	ecx,[ebp.Client_ECX]
	mov	esi,offset32 PasteComplete
	xor	edx,edx

	VxdCall VKD_Start_Paste

	jc	short PasteErrorClrCrit
    ;
    ; Turn on the cancel paste hot keys
    ;
	mov	esi,offset32 HotKeyHandleTable
	lodsd
	mov	ecx,eax
	jecxz	SPSkip
SPEnableLp:
	mov	eax,[esi.KDKeyHandle]
	or	eax,eax
	jz	short SPSkipEna
	cmp	[esi.KDDisBit],VD_F_Pasting
	jnz	short SPSkipEna

	VxDCall VKD_Local_Enable_Hot_Key

SPSkipEna:
	add	esi,SIZE Key_Def_Struc
	loop	SPEnableLp
SPSkip:

	VMMCall End_Critical_Section

PasteDone:
	ret

PasteErrorClrCrit:

	VMMCall End_Critical_Section

PasteErrorClrPstBit:
	mov	edx,[ebp.Client_EBX]
	mov	edi,[SH_CB_Offset]
	btr	[edx.edi.SH_CB_VMDesc.VD_Flags],VD_F_PastingBit
PasteError:
	SetFlag [ebp.Client_EFLAGS], CF_Mask
	jmp	short PasteDone

EndProc VMDA_Set_Paste

BeginProc PasteComplete

.erre Paste_Complete	EQ	0
.erre Paste_Aborted	EQ	1
.erre Paste_VM_Term	EQ	2

	call	PasteFinished
	ret

EndProc PasteComplete

;******************************************************************************
;
;   VMDA_Switcher_Asst
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Switcher_Assist
;	Client_EBX = VM Handle of NEXT VM in Z order (== -1 if not a VM window)
;	Client_CX = Window Handle of NEXT VM in Z order (== -1 if list is bad)
;	Client_ES:ESI -> Color array of switcher colors
;	Client_ES:EDI -> Title name of Window CX (nul terminated)
;
;   EXIT:
;	Client_AX = 0
;	    Switcher screen is completed
;	    Client_EBX = VM Handle of VM getting activated == -1 if not a VM window
;	    Client_CX = Window Handle getting activated == -1 if operation canceled
;	    if EBX != -1
;		Client_DH = 0 if Full screen VM
;		Client_DH = 1 if Windowed VM
;	    Client_DL = Type of activation 1 = ALT TAB
;					   0 = ALT ESC
;	Client_AX = 1
;	    Get next window/VM handle/title
;	    Client_DL = 0 go forward
;		      = 1 go backward
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Switcher_Asst

	SH_SA_queue_out "VMDA_Switcher_Asst start"

	xor	esi,esi
	xchg	esi,[GlblTimeOut2Hnd]

	VMMCall Cancel_Time_Out

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	VMMCall Get_SYS_VM_Handle

	movzx	eax, [ebp.Client_ES]

	VMMCall _SelectorMapFlat,<ebx,eax,0>

	inc	eax
IFDEF DEBUG
	jnz	short SAD20
	debug_out "SelectorMapFlat failed VMDA_Switcher_Asst"
SAD20:
ENDIF
	jz	SAFail
	dec	eax
	mov	esi,eax
	add	esi,[ebp.Client_ESI]
	mov	edi,offset32 SwitchColors
	mov	ecx,(SIZE VMDA_SA_Colors) / 4
	cld
	rep	movsd
	mov	edi,eax
	add	edi,[ebp.Client_EDI]
	mov	[SwitcherNextNamePtr],edi
	mov	esi,edi
	xor	eax,eax
	xor	ecx,ecx
	dec	ecx
	cld
	repne	scasb
	dec	edi
	sub	edi,esi
	mov	[SwitcherNextNameSize],edi
	movzx	eax,[ebp.Client_CX]
	cmp	eax,0000FFFFh
	jne	short NotBad
	mov	eax,0FFFFFFFFh
NotBad:
	mov	[SwitcherNextWhnd],eax
	push	ebx
	mov	ebx,[ebp.Client_EBX]
	inc	ebx
	jz	short SetVMhOKd
	dec	ebx

	VMMCall Validate_VM_Handle

	jnc	short SetVMhOK

	debug_out "VMDA_Switcher_Asst Invalid VM Handle #EBX"

	xor	ebx,ebx
SetVMhOKd:
	dec	ebx
SetVMhOK:
	mov	[SwitcherNextVM],ebx
	pop	ebx
	testmem [SwitcherFlags], SH_SS_F_SwitcherInProg ; Problem?
	jz	SetVMDARetEndCrit			    ; Yes, done
	btr	[SwitcherFlags], SH_SS_F_FirstSwitcherBit
	jc	FirstSwitch
LaterSwitchs:

	SH_SA_queue_out "VMDA_Switcher_Asst later switches"

	cmp	[SwitcherLastWhnd],0FFFFFFFFh	; Problem flaged from VMDOSAPP?

IFDEF DEBUG
	jne	short foo1
	SH_SA_queue_out "VMDA_Switcher_Asst prob flagged from VMDOSAPP 1"
foo1:
ENDIF

	je	SwitcherDone			; Yes, done
    ;
    ; Get the next event out of the key queue
    ;
	mov	esi,[SwitcherList]
	or	esi,esi
	jz	SwitcherDone

	VMMCall List_Get_First

IFDEF DEBUG
	jz	short FOOXYZ
	SH_SA_queue_out "VMDA_Switcher_Asst pulled queued event off SwitcherList 1"
FOOXYZ:
ENDIF
	jnz	GotNextKey

	VMMCall End_Critical_Section

	Push_Client_State

	VMMCall Begin_Nest_Exec
	and    [SwitcherFlags], NOT SH_SS_F_FocusWrng
WaitForKey:

	SH_SA_queue_out "VMDA_Switcher_Asst Wait for key"

	testmem [SwitcherFlags], (SH_SS_F_SWCancelPend+SH_SS_F_FocusWrng)
	jnz	short GotNextKeyEnd
	testmem [SwitcherFlags], SH_SS_F_SwitcherInProg
	jz	short GotNextKeyEnd
	push	ebx

	VxdCall VKD_Get_Kbd_Owner

	cmp	ebx,[SwitcherScreenVMHand]
	je	short FocusOK
	SetFlag [SwitcherFlags], SH_SS_F_FocusWrng  ; Will maintain NZ flag
FocusOK:
	pop	ebx
	jne	short GotNextKeyEnd

	VMMCall Resume_Exec

	mov	esi,[SwitcherList]

	VMMCall List_Get_First

IFDEF DEBUG
	jz	short FOOXYZb
	SH_SA_queue_out "VMDA_Switcher_Asst pulled queued event off SwitcherList 2"
FOOXYZb:
ENDIF
	jz	short WaitForKey
GotNextKeyEnd:

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	VMMCall End_Nest_Exec

	Pop_Client_State

GotNextKey:

	SH_SA_queue_out "VMDA_Switcher_Asst Got Next Key"

	testmem [SwitcherFlags], (SH_SS_F_SWCancelPend+SH_SS_F_FocusWrng)
	jnz	SwitcherDone
	testmem [SwitcherFlags], SH_SS_F_SwitcherInProg
	jz	SwitcherDone
	mov	esi,eax
	mov	edi,offset32 SwitchThisKey
	mov	ecx,(SIZE SwitcherStruc) / 4
	cld
	rep	movsd
    ;
    ; Check the direction. If it has changed, the current response we have is
    ;	the wrong one because it is the response for the other direction.
    ;	We discard the current response and re-get it.
    ;
	xor	dl,dl
	testmem [SwitchThisKey.SSHKSHState],SS_Shift
	jz	short SetDirect2
	inc	dl
SetDirect2:
	xchg	dl,[SwitcherDirection]
	cmp	dl,[SwitcherDirection]
	je	short SameDirect
	SetFlag [SwitcherDirection],80h
	jmp	SetVMDARetEndCrit

SameDirect:
	mov	esi,[SwitcherList]

	VMMCall List_Remove_First

	VMMCall List_Deallocate

	mov	dl,[SwitchThisKey.SSHKFlag]

	SH_SA_queue_out "VMDA_Switcher_Asst de queued event flag #EAX",edx,ebx

	cmp	dl, 3				; END hot key event?
	je	SwitcherDone			; Yes, done
	cmp	[SwitcherLastWhnd],0FFFFFFFFh	; Problem flaged from VMDOSAPP?

IFDEF DEBUG
	jne	short foo2
	SH_SA_queue_out "VMDA_Switcher_Asst prob flagged from VMDOSAPP 2"
foo2:
ENDIF

	je	SwitcherDone			; Yes, DONE
	cmp	[SwitcherType],1		; ALT-ESC?
	je	SwitcherDone			; Yes, done

	VMMCall End_Critical_Section
    ;
    ; Get ready to Paint next switcher screen for ALT-TAB
    ;
	mov	eax,[SwitcherNextWhnd]
	mov	[SwitcherLastWhnd],eax
	mov	eax,[SwitcherNextVM]
	mov	[SwitcherLastVM],eax
	mov	esi,[SwitcherNextNamePtr]
	mov	edi,offset32 PaintingCaption
	mov	ecx,[SwitcherNextNameSize]
	mov	[PaintingSize],ecx
	cld
	rep	movsb

	mov	ebx,[SwitcherScreenVMHand]
	xor	eax,eax 			; un-highlight window
	call	PaintCaption

	call	CapDelay

	mov	eax,1				 ; highlight window
	call	PaintCaption

	jmp	short SetVMDARet

SetVMDARetEndCrit:

	VMMcall End_Critical_Section

	PUBLIC SetVMDARet
SetVMDARet:
	mov	ax,[SwitcherCycleRet]
	mov	[ebp.Client_AX],ax
	mov	dl,[SwitcherDirection]
	and	dl,01111111b		; Mask off high bit
	mov	[ebp.Client_DL],dl
	or	ax,ax
	jz	short SASetComplete

	SH_SA_queue_out "VMDA_Switcher_Asst return not complete"

	btr	[SwitcherDirection],7	; Direction change?
	jnc	short SADone		; No
	mov	eax,[SwitcherLastWhnd]
	mov	[ebp.Client_CX],ax
	mov	edx,[SwitcherLastVM]
	mov	[ebp.Client_EBX],edx
	jmp	short SADone

SASetComplete:

	SH_SA_queue_out "VMDA_Switcher_Asst return complete"

	mov	eax,[SwitcherLastWhnd]
	mov	[ebp.Client_CX],ax
	mov	edx,[SwitcherLastVM]
	mov	[ebp.Client_EBX],edx
	mov	al,[SwitcherType]
	not	al
	and	al,00000001b		; 1 = TAB, 0 = ESC on return
	xor	ah,ah			; Assume not windowed VM
	inc	edx
	jz	short SetRetDX
	dec	edx
	mov	ecx,[SH_CB_Offset]
	testmem [edx.ecx.SH_CB_VMDesc.VD_Flags],VD_F_Window
	jz	short SetRetDX
	inc	ah			; Set Windowed VM return
SetRetDX:
	mov	[ebp.Client_DX],ax
SADone:
	ret

SAFail:
	Fatal_Error


	PUBLIC FirstSwitch
FirstSwitch:

	SH_SA_queue_out "VMDA_Switcher_Asst first switch"

    ;
    ; Set painting parameters and VM, window handles
    ;
	ClrFlag [SwitcherFlags], SH_SS_F_Busy
	mov	esi,[SwitcherNextNamePtr]
	mov	edi,offset32 PaintingCaption
	mov	ecx,[SwitcherNextNameSize]
	mov	[PaintingSize],ecx
	cld
	rep	movsb
	mov	eax,[SwitcherNextWhnd]
	mov	[SwitcherLastWhnd],eax
	mov	eax,[SwitcherNextVM]
	mov	[SwitcherLastVM],eax
	cmp	[SwitcherLastWhnd],0FFFFFFFFh	; Problem flaged from VMDOSAPP?
	je	short SwitcherDone		; YES, terminate
	cmp	[SwitcherType],1		; ALT-ESC?
	je	short SwitcherDone		; Yes, no switcher screen
    ;
    ; Paint initial ALT-TAB screen for first app
    ;
    ;	DO NOT DO THIS IN CRITICAL SECTION, let things get done
    ;
	VMMCall End_Critical_Section

	mov	ebx,[SwitcherScreenVMHand]
	mov	eax,[SwitchColors.VMDA_SA_DeskTop]

	VxDCall VDD_Msg_ClrScrn

	mov	[CurrTargLine],1
	mov	[HightLstScr],edx
	mov	[WidLstScr],eax
	xor	eax,eax
	dec	eax
	mov	edx,eax

	VxdCall VDD_Msg_SetCursPos		; No cursor

	mov	eax,1				; highlight window
	call	PaintCaption

	jmp	SetVMDARet

    ;
    ; All done, current response is target, set up VMDOSAPP return
    ;
	public	SwitcherDone
SwitcherDone:

	SH_SA_queue_out "VMDA_Switcher_Asst SwitcherDone"

	testmem [SwitcherFlags], SH_SS_F_FocusWrng
	jnz	short SwCan
	testmem [SwitcherFlags], SH_SS_F_SWCancelPend
	jnz	short NoswCan
	testmem [SwitcherFlags], SH_SS_F_SwitcherInProg
	jz	short NoswCan
	SetFlag [SwitcherFlags], SH_SS_F_Busy	; Queue any furthur keys
	cmp	[SwitcherType],1		; ALT-TAB?
	jne	short NoswCan			; Yes.
	cmp	[SwitcherLastVM],0FFFFFFFFh	; Switching to Windows?
	je	short SwCan			; Yes
NoswCanX:
%OUT canceling ALT-TAB doesn't work....
;;;;	;
;;;;	; We have recived an ALT-ESC, if we are in message mode this is
;;;;	;   to be interpreted as a CANCEL of the ALT-TAB which means we
;;;;	;   want to re-set the destination to the Switcher Screen VM
;;;;	;   and cancel Hot key state
;;;;	;
;;;;	    cmp     [InMessageMode],0
;;;;	    je	    short NoswCan
;;;;	    mov     ebx,[SwitcherScreenVMHand]
;;;;	    mov     [SwitcherLastVM],ebx
;;;;	    mov     eax,[SH_CB_Offset]
;;;;	    movzx   eax,[ebx.eax.VD_WindHand]
;;;;	    mov     [SwitcherLastWhnd],eax
SwCan:

	SH_SA_queue_out "VMDA_Switcher_Asst cancel hot key state"

	VxdCall VKD_Cancel_Hot_Key_State

NoswCan:
	mov	[SwitcherCycleRet],0		; Flag that we're done
	mov	ebx,[SwitcherScreenVMHand]
	btr	[SwitcherFlags], SH_SS_F_FocusWrngBit
	jc	DEBFAR TermSwitch
	testmem [SwitcherFlags], (SH_SS_F_SWCancelPend+SH_SS_F_FocusWrng)
	jnz	short ToWindows
	testmem [SwitcherFlags], SH_SS_F_SwitcherInProg
	jz	short ToWindows

	VMMCall Get_SYS_VM_Handle		; Assume going to SYS VM

	cmp	[SwitcherLastWhnd],0FFFFFFFFh	; Unknown window (cancel)?
	jz	short ToWindows 		; Yes, go to SYS VM
	cmp	[SwitcherLastVM],0FFFFFFFFh	; Not a VM (Windows APP)
	jz	short ToWindows 		; Yes, go to SYS VM
	mov	ebx,[SwitcherLastVM]		; Going here
ToWindows:
	xor	eax,eax 			; Don't set execution focus yet

	SH_SA_queue_out "VMDA_Switcher_Asst set focus (no execution) #EBX",eax,ebx

	call	VMDA_Set_Focus_Internal

	cmp	[InMessageMode],0
	jz	short NoMsg3
	mov	ebx,[SwitcherScreenVMHand]
	mov	eax,End_Message_Mode

	VMMcall System_Control

	mov	[InMessageMode],0
NoMsg3:
    ;
    ; Because of the way VMDOSAPP has to do ALT TAB processing it may call
    ;	VMDA_Set_Focus before the call in FinishSwitcher does, this can cause
    ;	problems with the completion of the Switcher screen (to an Exclusive
    ;	VM is the best example). To prevent this we will now BOOST the SYS VM
    ;	so that FinishSwitcher will get called at the correct time.
    ;
	bts	[GlobalBoostFlags],SE_WP_SwitcherBoostBit
	jc	SetVMDARetEndCrit

	VMMCall Get_SYS_VM_Handle

	mov	eax,Low_Pri_Device_Boost * 2

	VMMCall Adjust_Exec_Priority

	jmp	SetVMDARetEndCrit

TermSwitch:

	SH_SA_queue_out "VMDA_Switcher_Asst terminating because focus is wrong"

	call	TerminateSwitcherScreen

	jmp	SetVMDARetEndCrit

EndProc VMDA_Switcher_Asst


;******************************************************************************
;
;  VMDA_Event_Complete
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_DX = SHELL_Event_Complete
;	Client_EDI = Event ID (lParam)
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMDA_Event_Complete

	xor	edi,edi
	mov	esi,[ebp.Client_EDI]
	or	esi,esi
IFDEF DEBUG
	jnz	short VMDAE10
	debug_out "Irrelevant VMDA_Event_Complete, event ID = 0"
VMDAE10:
ENDIF
	jz	short VMDAECDone
	mov	edx,[esi.EventIDRefData]
	clc					; Set carry properly
	push	esi
	call	[esi.EventIDCallBack]
	pop	eax
	mov	edi,[eax.EventIDwParam] 	; Recover Event Boost flags
	mov	esi,[ListHndEvent]

	VMMCall List_Remove

	VMMCall List_Deallocate

VMDAECDone:
	testreg edi,SE_WP_FilSysChgBoost
	jz	short NoRespDeBoost
	btr	[GlobalBoostFlags],SE_WP_FilSysChgBoostBit
IFDEF DEBUG
	jc	short XYZD10
	debug_out "SE_WP_FilSysChgBoost at event complete, but global boost not set"
XYZD10:
ENDIF
	jnc	short NoRespDeBoost

	VMMCall Get_Sys_VM_Handle

	mov	eax,Low_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

NoRespDeBoost:
	testreg edi,SE_WP_DispUpdBoost
	jz	short NoRespDeBoost2
	btr	[GlobalBoostFlags],SE_WP_DispUpdBoostBit
IFDEF DEBUG
;;;;
;;;; The below happens frequently because the VDD schedules and sends
;;;; many overlapping display update events if there are multiple windowed
;;;; VMs running.
;;;;
;;;;	Normal:
;;;;	    Display UPD Boost at event time
;;;;	    Display UPD UnBoost at event complete
;;;;
;;;;	Occasionally:
;;;;	    Display UPD Boost at event time, actually sets boost
;;;;	    Display UPD Boost at event time, does not re-boost
;;;;	    Display UPD UnBoost at event complete, boost is undone
;;;;	    Display UPD UnBoost at event complete, boost is not set
;;;;
;;;; Now one can argue that this is a bug, but it isn't really. All that is
;;;; happening is that we are unboosting the SYS VM prematurally, but it
;;;; doesn't stop things; updates just don't get done as quickly as
;;;; they usually would. Since this only happens under load, it can be
;;;; argued that this is actually correct behavior in that it gives more
;;;; time to the apps themselves when we get "update busy" instead of more
;;;; time to the SYS VM to draw the apps windows.
;;;;
;;;;	    jc	    short XYZD20
;;;;	    debug_out "SE_WP_DispUpdBoost at event complete, but global boost not set"
;;;;XYZD20:
ENDIF
	jnc	short NoRespDeBoost2

	VMMCall Get_Sys_VM_Handle

	mov	eax,Low_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

NoRespDeBoost2:
	testreg edi,SE_WP_PrtScBoost
	jz	short NoRespDeBoost3
	btr	[GlobalBoostFlags],SE_WP_PrtScBoostBit
IFDEF DEBUG
	jc	short XYZD30
	debug_out "SE_WP_PrtScBoost at event complete, but global boost not set"
XYZD30:
ENDIF
	jnc	short NoRespDeBoost3

	VMMCall Get_Sys_VM_Handle

	mov	eax,Low_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

NoRespDeBoost3:
	ret

EndProc VMDA_Event_Complete


VxD_CODE_ENDS

	END
