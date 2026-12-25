PAGE 58,132
;******************************************************************************
TITLE SYSCTRL.ASM -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	SYSCTRL.ASM -
;
;   Version:	1.00
;
;   Date:	25-Jul-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   25-Jul-1988 RAL Original -- Replaces VxDCalls
;   26-Jul-1988 RAL Fixed device sort & added more init calls
;   09-Sep-1988 RAL Fixed bug of doom in device control call
;   11-Oct-1988 RAL Changed order of inst restore / Phys<->Lin mapping
;   08-Aug-1989 RAL Fixed fatal error during initialization
;   19-Sep-1989 RAL Bug fix for Sys_VM_Init and terminate Int 2Fh signals
;
;==============================================================================

	.386p

	PUBLIC	VMM_Init

.xlist
	INCLUDE VMMSYS.INC
	INCLUDE Debug.Inc
PURGE Queue_Out
PURGE Mono_Out
PURGE Mono_Out_At
PURGE Assert_Ints_Enabled
PURGE Assert_Cur_VM_Handle
PURGE Assert_Client_Ptr
PURGE Assert_Client_Ptr

	INCLUDE DebugSYS.Inc
	INCLUDE INT2FAPI.INC
	INCLUDE OPTTEST.INC
	INCLUDE DebInfo.INC
	INCLUDE v86mmgr.INC
.list


VMM_ICODE_SEG
	EXTRN	Ini_Services_Pre_MMGR_Init:NEAR
	EXTRN	Ini_Services_Init:NEAR
	EXTRN	Ini_Services_Init_Complete:NEAR
	EXTRN	VM_Break_Point_Init:NEAR
	EXTRN	List_Init:NEAR
	EXTRN	Nest_Exec_Init:NEAR
	EXTRN	Time_Out_Init:NEAR
	EXTRN	Scheduler_Init:NEAR
	EXTRN	Event_Init:NEAR
	EXTRN	Time_Slice_Critical_Init:NEAR
	EXTRN	Time_Slice_Init:NEAR
	EXTRN	Fault_Hook_Init:NEAR
	EXTRN	Int_2F_API_Init:NEAR
	EXTRN	Int31_Sys_Critical_Init:NEAR
	EXTRN	VMInt_Sys_Critical_Init:NEAR
	EXTRN	Map_Lin_Init:NEAR
	EXTRN	Create_Int2F_Inst_Table:NEAR
	EXTRN	MMGR_Crit_Init_Ring0Map:NEAR

	EXTRN	_Initialize_Memory_Manager:NEAR
	EXTRN	_MMGR_Device_Init_Complete:NEAR
IFDEF DEBUG
	EXTRN	StandAloneDebugInit:NEAR
	EXTRN	Debug_IO_Init:NEAR
	EXTRN	Trace_Init:NEAR
ENDIF
VMM_ICODE_ENDS


VMM_CODE_SEG
	EXTRN	_MMGR_Create_VM:NEAR
	EXTRN	_MMGR_Destroy_VM:NEAR
	EXTRN	_MMGR_Init_Complete:NEAR
	EXTRN	_MMGR_WIN386_Exit:NEAR
	EXTRN	Instance_WIN386_Exit:near
	EXTRN	Scheduler_Create_VM:NEAR
	EXTRN	Scheduler_Create_Succeeded:NEAR
	EXTRN	Scheduler_Destroy_VM:NEAR
	EXTRN	Nest_Exec_Destroy_VM:NEAR
	EXTRN	Nest_Exec_Create_VM:NEAR
	EXTRN	VMInt_Create_VM:NEAR
	EXTRN	Event_Create_VM:NEAR
	EXTRN	Map_Lin_Create_VM:NEAR
	EXTRN	Map_Lin_Destroy_VM:NEAR
	EXTRN	Event_Destroy_VM:NEAR
	EXTRN	Time_Out_Create_VM:NEAR
	EXTRN	Time_Out_Destroy_VM:NEAR
	EXTRN	Create_VM_Init_IOPM:NEAR
	EXTRN	Return_To_VM:NEAR
	EXTRN	Return_To_RM:NEAR
	EXTRN	Int31_VM_Not_Executeable:NEAR
	EXTRN	End_PM_Exec:NEAR
	EXTRN	Reset_Time_Slice_Counts:NEAR
	EXTRN	Free_Int2F_Inst_Table:NEAR
VMM_CODE_ENDS


VMM_DATA_SEG
	EXTRN	loaderData:DWORD
	EXTRN	initData:DWORD
	EXTRN	Debug_Installed:BYTE
	EXTRN	VMM_DDB:DWORD
	EXTRN	MMgrInited:byte 	; = 4 if MMGR has finished INIT
	EXTRN	PF_Call_List:dword

ALIGN 4
GlblVMDetlErr	 dd	0   ; GLOBAL Create_VM Detailed Error Code
GlBlVMDetlErrRef dd	0   ; GLOBAL Create_VM Detailed Error Code "ref data"

	PUBLIC	Device_List_Head
Device_List_Head	dd	OFFSET32 VMM_DDB   ; List is initially empty

;
; Sys control call PROLOG table. These routines are called BEFORE
;	the corresponding device sys control call is executed.
;
; Entry registers are the System_Control Entry registers
;
; Carry set clear at exit. These routines, in general, preserve all of the
;	registers, but some don't (VMM_Create_VM_Prolog changes EBX to the
;	VM handle of the new VM when it returns with carry clear for instance).
;
; These routines can Set carry (depending on non zero entry in corresponding
;	SysctrlErrTab) just like the actual device call.
;
; TABLE ENTRY = offset32 VMM_CLC_Ret is a NOP routine which returns with
;	carry clear (NO prolog).
;
SysctrlPrlTab label   dword
	dd	offset32 VMM_CLC_Ret		; Sys_Critical_Init
	dd	offset32 VMM_CLC_Ret		; Device_Init
	dd	offset32 VMM_CLC_Ret		; Init_Complete
;*******************************************************************************
;**** NOTE: DO NOT USE THIS TABLE FOR ABOVE CALLS. See VxD_Init_Call usage *****
;*******************************************************************************
	dd	offset32 VMM_Sys_VM_Init_Prolog ; Sys_VM_Init
	dd	offset32 VMM_Sys_VM_Term_Prolog ; Sys_VM_Terminate
	dd	offset32 VMM_CLC_Ret		; System_Exit
	dd	offset32 VMM_CLC_Ret		; Sys_Critical_Exit
	dd	offset32 VMM_Create_VM_Prolog	; Create_VM
	dd	offset32 VMM_CLC_Ret		; VM_Critical_Init
	dd	offset32 VMM_CLC_Ret		; VM_Init
	dd	offset32 VMM_CLC_Ret		; VM_Terminate
	dd	offset32 VMM_CLC_Ret		; VM_Not_Executeable
	dd	offset32 VMM_CLC_Ret		; Destroy_VM
	dd	offset32 VMM_CLC_Ret		; VM_Suspend
	dd	offset32 VMM_CLC_Ret		; VM_Resume
	dd	offset32 VMM_Set_Focus_Prolog	; Set_Device_Focus
	dd	offset32 VMM_CLC_Ret		; Begin_Message_Mode
	dd	offset32 VMM_CLC_Ret		; End_Message_Mode
	dd	offset32 VMM_CLC_Ret		; Reboot_Processor
	dd	offset32 VMM_CLC_Ret		; Query_Destroy
	dd	offset32 VMM_CLC_Ret		; Debug_Query
	dd	offset32 VMM_CLC_Ret		; Begin_PM_App
	dd	offset32 VMM_CLC_Ret		; End_PM_App
	dd	offset32 VMM_CLC_Ret		; Device_Reboot_Notify
	dd	offset32 VMM_CLC_Ret		; Crit_Reboot_Notify
	dd	offset32 VMM_CLC_Ret		; Close_VM_Notify
	dd	offset32 VMM_CLC_Ret		; Power_Event

FIRST_INV_CTRL_CALL	EQU	($-SysctrlPrlTab)/4

;
; Sys control call EPILOG table. These routines are called AFTER
;	the corresponding sys control call is executed succesfully
;	by all devices.
;
; Entry registers are the System_Control Entry registers except for ECX and
;	other registers set by the corresponding PROLOG routine.
;
; There is no return from an EPILOG, EPILOGS can't fail.
;	These routines preserve all of the registers but FLAGS.
;
; TABLE ENTRY = offset32 VMM_CLC_Ret is a NOP routine which returns with
;	carry clear (NO epilog).
;
SysctrlEplTab label   dword
	dd	offset32 VMM_CLC_Ret		; Sys_Critical_Init
	dd	offset32 VMM_CLC_Ret		; Device_Init
	dd	offset32 VMM_CLC_Ret		; Init_Complete
;*******************************************************************************
;**** NOTE: DO NOT USE THIS TABLE FOR ABOVE CALLS. See VxD_Init_Call usage *****
;*******************************************************************************
	dd	offset32 VMM_CLC_Ret		; Sys_VM_Init
	dd	offset32 VMM_CLC_Ret		; Sys_VM_Terminate
	dd	offset32 VMM_CLC_Ret		; System_Exit
	dd	offset32 VMM_CLC_Ret		; Sys_Critical_Exit
	dd	offset32 VMM_Create_VM_Epilog	; Create_VM
	dd	offset32 VMM_VM_CritIniEpilog	; VM_Critical_Init
	dd	offset32 VMM_CLC_Ret		; VM_Init
	dd	offset32 VMM_CLC_Ret		; VM_Terminate
	dd	offset32 VMM_CLC_Ret		; VM_Not_Executeable
	dd	offset32 VMM_Destroy_VM_Epilog	; Destroy_VM
	dd	offset32 VMM_CLC_Ret		; VM_Suspend
	dd	offset32 VMM_CLC_Ret		; VM_Resume
	dd	offset32 VMM_CLC_Ret		; Set_Device_Focus
	dd	offset32 VMM_CLC_Ret		; Begin_Message_Mode
	dd	offset32 VMM_CLC_Ret		; End_Message_Mode
	dd	offset32 VMM_CLC_Ret		; Reboot_Processor
	dd	offset32 VMM_CLC_Ret		; Query_Destroy
	dd	offset32 VMM_CLC_Ret		; Debug_Query
	dd	offset32 VMM_CLC_Ret		; Begin_PM_App
	dd	offset32 End_PM_Exec		; End_PM_App
	dd	offset32 VMM_CLC_Ret		; Device_Reboot_Notify
	dd	offset32 VMM_CLC_Ret		; Crit_Reboot_Notify
	dd	offset32 VMM_CLC_Ret		; Close_VM_Notify
	dd	offset32 VMM_CLC_Ret		; Power_Event

.erre FIRST_INV_CTRL_CALL     EQ   ($-SysctrlEplTab)/4

;
; Sys control call ERROR table. These routines are called when one of
;	the devices FAILs the corresponding control call.
;
; Entry registers are the System_Control Entry registers except for ECX and
;	other registers set by the corresponding PROLOG routine.
;
;	ECX = Device count return from VxD_Device_Call failure
;
; There is no return from an ERROR routine, the call has already failed.
;	These routines preserve all of the registers but FLAGS.
;
; TABLE ENTRY = offset32 VMM_CLC_Ret means error return is simply ignored
;	(call cannot be failed). This is also used by VxD_Device_Call
;	to ignore carry returns on device calls.
;
SysctrlErrTab	label	dword
	dd	offset32 VMM_CLC_Ret		; Sys_Critical_Init
	dd	offset32 VMM_CLC_Ret		; Device_Init
	dd	offset32 VMM_CLC_Ret		; Init_Complete
;*******************************************************************************
;**** NOTE: DO NOT USE THIS TABLE FOR ABOVE CALLS. See VxD_Init_Call usage *****
;*******************************************************************************
	dd	offset32 VMM_CLC_Ret		; Sys_VM_Init
	dd	offset32 VMM_CLC_Ret		; Sys_VM_Terminate
	dd	offset32 VMM_CLC_Ret		; System_Exit
	dd	offset32 VMM_CLC_Ret		; Sys_Critical_Exit
	dd	offset32 VMM_Crt_VM_Failed	; Create_VM
	dd	offset32 VMM_CrInit_VM_Failed	; VM_Critical_Init
	dd	offset32 VMM_Init_VM_Failed	; VM_Init
	dd	offset32 VMM_CLC_Ret		; VM_Terminate
	dd	offset32 VMM_CLC_Ret		; VM_Not_Executeable
	dd	offset32 VMM_CLC_Ret		; Destroy_VM
	dd	offset32 VMM_CLC_Ret		; VM_Suspend
	dd	offset32 VMM_Resume_VM_Failed	; VM_Resume
	dd	offset32 VMM_CLC_Ret		; Set_Device_Focus
	dd	offset32 VMM_CLC_Ret		; Begin_Message_Mode
	dd	offset32 VMM_CLC_Ret		; End_Message_Mode
	dd	offset32 VMM_CLC_Ret		; Reboot_Processor
	dd	offset32 VMM_Query_Dest_Failed	; Query_Destroy
	dd	offset32 VMM_CLC_Ret		; Debug_Query
	dd	offset32 VMM_PM_Exec_Failed	; Begin_PM_App
	dd	offset32 VMM_CLC_Ret		; End_PM_App
	dd	offset32 VMM_CLC_Ret		; Device_Reboot_Notify
	dd	offset32 VMM_CLC_Ret		; Crit_Reboot_Notify
	dd	offset32 VMM_CLC_Ret		; Close_VM_Notify
	dd	offset32 VMM_CLC_Ret		; Power_Event

.erre FIRST_INV_CTRL_CALL     EQ   ($-SysctrlErrTab)/4

.erre Sys_Critical_Init       EQ     0000h
.erre Device_Init	      EQ     0001h
.erre Init_Complete	      EQ     0002h
.erre Sys_VM_Init	      EQ     0003h
.erre Sys_VM_Terminate	      EQ     0004h
.erre System_Exit	      EQ     0005h
.erre Sys_Critical_Exit       EQ     0006h
.erre Create_VM 	      EQ     0007h
.erre VM_Critical_Init	      EQ     0008h
.erre VM_Init		      EQ     0009h
.erre VM_Terminate	      EQ     000Ah
.erre VM_Not_Executeable      EQ     000Bh
.erre Destroy_VM	      EQ     000Ch
.erre VM_Suspend	      EQ     000Dh
.erre VM_Resume 	      EQ     000Eh
.erre Set_Device_Focus	      EQ     000Fh
.erre Begin_Message_Mode      EQ     0010h
.erre End_Message_Mode	      EQ     0011h
.erre Reboot_Processor	      EQ     0012h
.erre Query_Destroy	      EQ     0013h
.erre Debug_Query	      EQ     0014h
.erre Begin_PM_App	      EQ     0015h
.erre End_PM_App	      EQ     0016h
.erre Device_Reboot_Notify    EQ     0017h
.erre Crit_Reboot_Notify      EQ     0018h
.erre Close_VM_Notify	      EQ     0019h
.erre Power_Event	      EQ     001Ah

IFDEF DEBUG

This_Call_Name	dd	?

ENDIF

;
;   Flag will be set when Instance_WIN386_Exit has been called so we will not
;   call it twice while exiting.
;
Inst_Exit_Done	db	False

;
; This flag indicates whether we have made it through SYS_Critical_Init
;   on all devices. It is looked at in Fatal_Error and determines whether
;   we should enable interrupts during the fatal error processing.
;
    PUBLIC Crit_Init_Flg
Crit_Init_Flg	db	0

IFDEF DEBUG
Verbose_Dev_Trace db	0

Verbose_Dev_BUF   db	9 DUP (20h)
		  db	0

Verbose_Dev_Trace_Table label byte
		db	Sys_Critical_Init
		db	"Sys_Critical_Init",0
		db	Device_Init
		db	"Device_Init",0
		db	Init_Complete
		db	"Init_Complete",0
		db	Sys_VM_Init
		db	"Sys_VM_Init",0
		db	Sys_VM_Terminate
		db	"Sys_VM_Terminate",0
		db	System_Exit
		db	"System_Exit",0
		db	Sys_Critical_Exit
		db	"Sys_Critical_Exit",0
		db	Create_VM
		db	"Create_VM",0
		db	VM_Critical_Init
		db	"VM_Critical_Init",0
		db	VM_Init
		db	"VM_Init",0
		db	VM_Terminate
		db	"VM_Terminate",0
		db	VM_Not_Executeable
		db	"VM_Not_Executeable",0
		db	Destroy_VM
		db	"Destroy_VM",0
		db	VM_Suspend
		db	"VM_Suspend",0
		db	VM_Resume
		db	"VM_Resume",0
		db	Set_Device_Focus
		db	"Set_Device_Focus",0
		db	Begin_Message_Mode
		db	"Begin_Message_Mode",0
		db	End_Message_Mode
		db	"End_Message_Mode",0
		db	Reboot_Processor
		db	"Reboot_Processor",0
		db	Query_Destroy
		db	"Query_Destroy",0
		db	Begin_PM_App
		db	"Begin_PM_App",0
		db	End_PM_App
		db	"End_PM_App",0
		db	Device_Reboot_Notify
		db	"Device_Reboot_Notify",0
		db	Crit_Reboot_Notify
		db	"Crit_Reboot_Notify",0
		db	Close_VM_Notify
		db	"Close_VM_Notify",0
		db	Power_Event
		db	"Power_Event",0
		db	0FFh
		db	"UNKNOWN ctrl call",0	; Unknown calls get this.
ENDIF

EXTRN VMM_Fault_Table:DWORD
EXTRN VMM_Reenter_Count:DWORD

VMM_DATA_ENDS

VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   System_Control
;
;   DESCRIPTION:
;	This service sends system control messages to all the VxD's and for
;	some messages, to parts of VMM as well. Note that incorrect usage
;	of the system control messages can cause erratic behavior by the
;	system. For example, only the shell device should initiate Create_VM
;	and Destroy_VM messages. Also note that when a Set_Device_Focus
;	message is done with a device ID of zero, all devices with settable
;	focus must set their focus to the VM indicated.
;
;	The valid System_Control messages are:
;
;	  Initialization:	    Sys_Critical_Init
;				    Device_Init
;				    Init_Complete
;
;	  System VM creation:	    Sys_VM_Init
;				    Sys_VM_Terminate
;
;	  System VM destruction
;		  (WIN386 exit):    System_Exit
;				    Sys_Critical_Exit
;
;	  Other VM creation:	    Create_VM
;				    VM_Critical_Init
;				    VM_Init
;
;	  Other VM destruction:     VM_Terminate
;				    VM_Not_Executeable
;				    Destroy_VM
;
;	  VM state changes:	    VM_Suspend
;				    VM_Resume
;				    Set_Device_Focus
;				    Begin_PM_App
;
;	  Special messages:	    Reboot_Processor
;				    Debug_Query
;				    Power_Event
;
;	The control calls valid for devices to issue are
;
;		Create_VM	    (SHELL)
;		Destroy_VM	    (SHELL)
;		Set_Device_Focus
;		End_PM_App	    (DOSMGR)
;
;   ENTRY:
;	EAX = System control message
;	EBX = VM handle (if needed by message)
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;	ECX register is used by this service and cannot contain any parameter
;		that will be passed through to the devices.
;
;   EXIT:
;	Carry Set
;	    Call failed
;	Carry Clear
;	    Call Succeeded
;	    If Entry EAX = Create_VM
;		EBX = New VM handle created
;   USES:
;	flags, EBX if Create_VM
;
;==============================================================================
EndDoc

BeginProc System_Control, Service

	pushad

	xor	ecx, ecx			; Assume we'll block
	cmp	eax, VM_Critical_Init
	je	SHORT SC_Begin_Crit
	cmp	eax, VM_Not_Executeable
	je	SHORT SC_Begin_Crit
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
SC_Begin_Crit:
	VMMcall Begin_Critical_Section

	cmp	eax, FIRST_INV_CTRL_CALL
	jae	DEBFAR sc_undefined

	call	SysctrlPrlTab[eax*4]
	jnc	short NoProlog
IFDEF DEBUG
	cmp	SysctrlErrTab[eax*4],offset32 VMM_CLC_Ret
	jne	short SCD20
	debug_out "Carry return on SysctrlPrl with ignored error???"
SCD20:
ENDIF
	xor	ecx,ecx
	call	SysctrlErrTab[eax*4]
	stc
	jmp	short SCEndCrit

NoProlog:
	xor	ecx, ecx
	call	VxD_Device_Call
	jnc	SHORT SCDoEpil
IFDEF DEBUG
	cmp	SysctrlErrTab[eax*4],offset32 VMM_CLC_Ret
	jne	short SCD30
	debug_out "Carry return on VxD_Device_Call with ignored error???"
SCD30:
ENDIF
	trace_Out "ERROR:  Device #ECX returned error from SysCtrl call #EAX"
	call	SysctrlErrTab[eax*4]
SCEndCritErr:
	stc
	jmp	short SCEndCrit

SCDoEpil:
	call	SysctrlEplTab[eax*4]
	cmp	eax,Create_VM
	je	short SetCrRet
SCEndCritOK:
	clc
SCEndCrit:
	pushfd

	VMMcall End_Critical_Section

	popfd
	popad
	ret

SetCrRet:
	mov	[esp.Pushad_EBX],ebx
	jmp	short SCEndCritOK

sc_undefined:
	debug_out "Warning: Not a standard System_Control call #eax"
	xor	ecx, ecx
	call	VxD_Device_Call
IFDEF DEBUG
	jnc	SCEndCrit
	debug_out "non-standard System_Control call failed by #ecx"
ENDIF
	jmp	SCEndCrit

EndProc System_Control

;******************************************************************************
;
;   VMM_Set_Focus_Prolog
;
;   DESCRIPTION:
;	Prolog for set_focus sys control call. Sets the execution focus
;	if this is a device critical setfocus (EDX == 0).
;
;   ENTRY:
;	EAX = System control message
;	EBX = VM handle getting focus
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;
;   EXIT:
;	Carry Set
;	    Call failed
;	Carry Clear
;	    Call Succeeded
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Set_Focus_Prolog

	or	edx,edx 		; Critical set focus?
	jne	Short VMMSFDone 	; No, ignore
	VMMcall Set_Execution_Focus	; Yes, gets execution focus
VMMSFDone:
VMM_CLC_Ret label near
	clc
	ret

EndProc VMM_Set_Focus_Prolog


;******************************************************************************
;
;   VMM_Sys_VM_Init_Prolog
;
;   DESCRIPTION:
;	Prolog for Sys_VM_Init. Completes MMGR initialization
;
;   ENTRY:
;	EAX = System control message
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;
;   EXIT:
;	Carry Clear
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Sys_VM_Init_Prolog

	pushad
	cli					; Must be disabled for instance
						; snapshot.
	call	_MMGR_Init_Complete		; ALL INIT CODE AND DATA IS DEAD
	sti

	call	Free_Int2F_Inst_Table

	popad
	clc
	ret

EndProc VMM_Sys_VM_Init_Prolog

;******************************************************************************
;
;   VMM_Sys_VM_Term_Prolog
;
;   DESCRIPTION:
;	Prolog for Sys_VM_Terminate. Broadcasts W386_Begin_Exit int 2f
;
;   ENTRY:
;	EAX = System control message
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;
;   EXIT:
;	Carry Clear
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Sys_VM_Term_Prolog

	pushad

	Push_Client_State

	VMMCall Begin_Nest_Exec

	VMMCall Get_Cur_VM_Handle

	mov	ebp,[ebx.CB_Client_Pointer]	; Point to the VM client frame

	mov	[ebp.Client_AX],(W386_Int_Multiplex SHL 8) + W386_Begin_Exit
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	VMMCall End_Nest_Exec

	Pop_Client_State

	popad
	clc
	ret

EndProc VMM_Sys_VM_Term_Prolog

;******************************************************************************
;
;   VMM_Init_Tail
;
;   DESCRIPTION:
;	Finish VMM_Init. This exists because VMM_Init is in the ICODE segment
;	and gets discarded by VMM_Sys_VM_Init_Prolog.
;
;   ENTRY:
;	None
;   EXIT:
;	DOES NOT EXIT. Jumps to Return_To_VM
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Init_Tail

	mov	eax, Sys_VM_Init
	mov	ebx, [Sys_VM_Handle]
	VMMCall System_Control
	jmp	Return_To_VM

EndProc VMM_Init_Tail

VMM_CODE_ENDS


VMM_IDATA_SEG

EXTRN	Debug_PTE_Laddr:dword
EXTRN	Debug_PTE_MapLaddr:dword

InitInfoChnPtr		dd	?
 PUBLIC Command_Tail_Ptr
Command_Tail_Ptr	dd	?

Debug_Data Debug_Info_Struc <DDK_Version,, \
			     OFFSET32 Device_List_Head, \
			     OFFSET32 VMM_Fault_Table, \
			     OFFSET32 VMM_Reenter_Count>


BreakMsg    db 'Start of Win386 before MMGR init', 13, 10
VMM_IDATA_ENDS



VMM_ICODE_SEG

;******************************************************************************
;
;   VMM_Init_Comp_Epilog
;
;   DESCRIPTION:
;	Epilog for Init_Complete. Broadcasts W386_Startup_Complete int 2f
;
;   ENTRY:
;	EAX = System control message
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;
;   EXIT:
;	Carry Clear
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Init_Comp_Epilog

	pushad

	Push_Client_State

	VMMCall Begin_Nest_Exec

	VMMCall Get_Cur_VM_Handle

	mov	ebp,[ebx.CB_Client_Pointer]	; Point to the VM client frame

	mov	[ebp.Client_AX],(W386_Int_Multiplex SHL 8) + W386_Startup_Complete
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	VMMCall End_Nest_Exec

	Pop_Client_State

	popad
	clc
	ret

EndProc VMM_Init_Comp_Epilog

;******************************************************************************
;
;   VMM_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Sys_Critical_Init (equate)
;	EBP -> Client trap frame
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMM_Init

	Assert_Ints_Disabled

IFDEF DEBUG
	call	Trace_Init
ENDIF

	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short No_Deb_1		;   N:

;
; Search for debug device in list of loaded devices and set the VMM fault
; hook for Win386_Query_Int to the proc address stored in the debug device's
; DDB reference data field, if the device is found
;
	mov	esi, [initData]
	mov	esi, [esi.device_list]
find_debug_device:
	mov	ebx, [esi.DLE_DDB_linear]
	test	ebx, ebx
	jz	short no_debug_device
	cmp	[esi.DLE_device_ID], Debug_Device_ID
	je	short debug_device_found
	add	esi, SIZE Device_List_Entry
	jmp	find_debug_device
debug_device_found:
	cmp	[ebx.DDB_Reference_Data], 0
	je	short no_debug_device	; don't set if DDB ref is 0

	mov	esi, OFFSET32 Debug_Data
	mov	edi, [initData]
	mov	eax, dword ptr [edi.initIDT]
	mov	dword ptr [esi.DI_deb_entry], eax
	mov	eax, dword ptr [edi.initIDT+4]
	mov	word ptr [esi.DI_deb_entry+4], ax
IFDEF DEBUG
	mov	al, TRUE
ELSE
	xor	al, al
ENDIF
	call	[ebx.DDB_Reference_Data]
no_debug_device:

	mov	eax, DS_CondBP		;   Y: conditional break to debugger
	mov	esi, OFFSET32 BreakMsg
	int	Debug_Serv_Int
No_Deb_1:

	call	Ini_Services_Pre_MMGR_Init

IFDEF DEBUG
	call	Debug_IO_Init
ENDIF

	mov	esi, [initData]
	mov	eax, [esi.info_chain_linear]
	mov	[InitInfoChnPtr], eax	; Save info chain ptr for later

	cCall	_Initialize_Memory_Manager,<esi>

	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short No_Deb_2		;   N:
	push	esi
	mov	al, 1			;   Y: initialize page checking
	mov	bx, ds			;      by supplying PhysLinearBase
	mov	ecx, [PhysLinearBase]	;      for phys to linr translation
	call	fword ptr [esi.initIDT] ; call Deb386 to init page checking
	mov	esi, dword ptr [esp]	; Restore initData pointer
    ;
    ; Following is new for 3.10 WDEB386.EXE. It gives the debugger a PTE
    ;	to fill in with whatever phys addr it wants. The 3.00 WDEB386.EXE
    ;	simply ignores this call.
    ;
	mov	al, 3			; Initialize spare debugger PTE
	mov	ebx, [Debug_PTE_Laddr]
	mov	edx, [Debug_PTE_MapLaddr]
	call	fword ptr [esi.initIDT] ; call Deb386 to init page checking
	pop	esi			; Restore initData pointer
No_Deb_2:
;
; Init stand alone debug if enabled
;
IFDEF DEBUG
	call	StandAloneDebugInit
ENDIF
;
; Initialize the very important list services.
;
	call	List_Init			; Init List services
;
; Create the list for invalid page faults
;
	mov	eax,LF_Alloc_Error
	mov	ecx,4

	VMMCall List_Create

IFDEF DEBUG
	jnc	short LOKD1
	debug_out "Could not allocate invalid page fault list"
LOKD1:
ENDIF
	jc	IF_Insuff2
	mov	[PF_Call_List],esi
;
;   Check for any instance data list we must process NOW before we start
;	using (and therefore STOMPing) low pages (where loader is)
;
	mov	esi, [initData]
	testmem [esi.ExtraFlgs],Ldr_EF_HavVOLEnts
	jz	short NoVOLInst
	movzx	eax,[esi.NumVOLEnts]
	mov	esi,[InitInfoChnPtr]	; Point at first init info entry
	call	Create_Int2F_Inst_Table
	mov	[InitInfoChnPtr], esi	; Save balance of info chain ptr for later
NoVOLInst:
;
;   Copy command tail to temporary buffer
;
	VMMcall Get_PSP_Segment
	shl	eax, 4
	lea	esi, [eax+80h]
	VMMcall _HeapAllocate, <128, 0>
	or	eax,eax
	jz	DEBFAR IF_Insuff
	mov	[Command_Tail_Ptr], eax
	mov	edi, eax
	mov	ecx, 128/4
	cld
	rep movsd

;
;   Initialize VMM services that must be initialized BEFORE ANY VM ADDRESS
;   SPACE IS ALLOCATED (they must copy data from the loader data area)
;
	call	Ini_Services_Init
;
;   Sort the devices by required device numbers.  Duplicates are valid ONLY
;   for Undefined_Device_ID.
;

	mov	esi, [initData]
	mov	esi, [esi.device_list]
	cld
SC_SCI_Sort_Loop:
	mov	eax, [esi.DLE_DDB_linear]
	test	eax, eax
	jz	DEBFAR SC_SCI_Devices_Sorted
	push	esi
	mov	ebx, [Device_List_Head]
	mov	dx, [eax.DDB_Req_Device_Number]
	mov	edi, [eax.DDB_Init_Order]
SC_SCI_Insert_Loop:
	cmp	dx, [ebx.DDB_Req_Device_Number]
	jne	SHORT SC_SCI_id_ok
	cmp	dx, Undefined_Device_ID
	je	SHORT SC_SCI_id_ok
	Debug_Out "ERROR:  More than one device with ID #DX"
	Fatal_Error

SC_SCI_id_ok:
	cmp	edi, [ebx.DDB_Init_Order]
	jb	SHORT SC_SCI_not_pos
	mov	esi, ebx
SC_SCI_not_pos:
	mov	ebx, [ebx.DDB_Next]
	or	ebx, ebx
	jnz	SC_SCI_Insert_Loop
						; whole list has been searched
						; EAX points to DDB to insert
	mov	ecx, [esi.DDB_Next]		; ESI points to previous DDB
	mov	[eax.DDB_Next], ecx
	mov	[esi.DDB_Next], eax
	mov	ebx, eax
	pop	esi
	mov	eax, [esi.DLE_reference_data]
	mov	[ebx.DDB_Reference_Data], eax	; save it in the device's DDB
	add	esi, SIZE Device_List_Entry
	jmp	SC_SCI_Sort_Loop

IF_Insuff:
	Debug_Out "ERROR:  HeapAllocate for Command_Tail_Ptr failed"
IF_Insuff2:
	VMMCall Fatal_Memory_Error
	jmp	short IF_Insuff2

SC_SCI_Devices_Sorted:
;
;   Initialize other VMM services
;
	call	VM_Break_Point_Init		; Should stay 1st (sched uses)
	call	Scheduler_Init			; Should stay 2nd (others use)
	call	Nest_Exec_Init
	call	Time_Out_Init
	call	Event_Init
	call	Time_Slice_Critical_Init
	call	Int_2F_API_Init
	call	Int31_Sys_Critical_Init
	call	VMInt_Sys_Critical_Init
	call	Map_Lin_Init
	mov	eax,[loaderData]
	test	[eax.Exit_Flags],EF_IsPatQEMM
	jz	short NoVMMGRCall
;
; Old 5.X versions of broken busted QEMM want XMSUMBINITCALLS
;   set FALSE.
;
	pushad

	VxDCall V86MMGR_Get_Version

	cmp	eax,030Ah
IFDEF DEBUG
	jae	short XYZD10
	debug_out "Could not set XMSUMBINITCALLS, old V86MMGR version."
XYZD10:
ENDIF
	jb	short NoVMMGRCallP

	VxDCall V86MMGR_NoUMBInitCalls

NoVMMGRCallP:
	popad
NoVMMGRCall:
;
;   Initialize the system critical devices (such as VPICD)
;
	mov	eax, Sys_Critical_Init
	mov	ebx, [Sys_VM_Handle]
	mov	esi, [Command_Tail_Ptr]
	call	VxD_Init_Call

	inc	[Crit_Init_Flg]
;
; Initialize the RING 0 V86 interrupt map area
;
	call	MMGR_Crit_Init_Ring0Map
;
; Indicate that the SYS VM is post critical init
;
	mov	ebx, [Sys_VM_Handle]
	setflag [ebx.CB_VMM_Flags],VM_PostCritInit
	sti					; Interrupts OK now
;
;   Hook in all the VMM GP fault handlers before running a VM.
;
	call	Fault_Hook_Init

;
;   Turn on 1st meg debugging if it is requested.
;   NOTE:  This must only be enabled *AFTER* the fault hooks are installed so
;	   that the VMM Page Fault hook will be able to handle the faults
;
IFDEF DEBUG
VMM_DATA_SEG
Catch_Stray_Ptr_Str db "StrayPtrDetection", 0
EXTRN PD0_Debug_Enabled:BYTE
VMM_DATA_ENDS
	pushad
	xor	eax, eax
	xor	esi, esi
	mov	edi, OFFSET32 Catch_Stray_Ptr_Str
	VMMcall Get_Profile_Boolean
	mov	[PD0_Debug_Enabled], al
	popad
ENDIF


;
; We can now do INT 21 DOS calls, so time to do the rest of device init
;
	call	Time_Slice_Init

	mov	eax, Device_Init
	mov	ebx, [Sys_VM_Handle]
	mov	esi, [Command_Tail_Ptr]
	call	VxD_Init_Call

	mov	esi, [InitInfoChnPtr]
	xor	eax,eax
	dec	eax			    ; Flag to do all remaining list entries
	call	Create_Int2F_Inst_Table

	call	_MMGR_Device_Init_Complete

	mov	eax, Init_Complete
	mov	ebx, [Sys_VM_Handle]
	mov	esi, [Command_Tail_Ptr]
	call	VxD_Init_Call

	call	VMM_Init_Comp_Epilog
;
; Deallocate all initialization data (command tail and win.ini copy)
;
	VMMcall _HeapFree, <[Command_Tail_Ptr], 0>
IFDEF DEBUG
	or	eax,eax
	jnz	short VMMID10
	debug_out "_HeapFree of Command_Tail_Ptr failed"
VMMID10:
ENDIF
	call	Ini_Services_Init_Complete

	jmp	VMM_Init_Tail

EndProc VMM_Init

;******************************************************************************
;
;   VxD_Init_Call
;
;   DESCRIPTION:
;	ECX = cannot be used as a parameter
;
;   ENTRY:
;	EAX = Device control call for which carry set means "deinstall"
;		the device (Sys_Critical_Init, Device_Init, Init_Complete)
;	Other regs parameters for call EXCEPT ECX
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VxD_Init_Call

	sub	esp, 8
	pushad

IC_Prev_Ptr	EQU DWORD PTR [esp+SIZE Pushad_Struc]
IC_Device_Ptr	EQU DWORD PTR [esp+SIZE Pushad_Struc+4]

	.ERRNZ	DDB_Next

IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	jne	Verbose_Call_Set
Verbose_Call_Cont1:
ENDIF

	lea	ecx, [Device_List_Head]
VxD_IC_Call_Loop:
	mov	IC_Prev_Ptr, ecx		; Save previous position
	mov	ecx, [ecx.DDB_Next]		; ECX -> Next device
IFDEF DEBUG
	or	ecx,ecx
	jz	VxD_IC_Exit
ELSE
	jecxz	VxD_IC_Exit			; If 0 then end of list
ENDIF
	mov	IC_Device_Ptr, ecx		; Save current position
	mov	edx, [ecx.DDB_Reference_Data]	; Suck out reference data
IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	jne	Verbose_Call
Verbose_Call_Cont2:
ENDIF
    ;
    ; Check for broken busted Quarterdeck screwed up hack-o-ramma cases.
    ;	(patches to the LoadHi VxD for QDeck who can't write code that
    ;	works).
    ;
	push	edx
	mov	edx,[loaderData]
	test	[edx.Exit_Flags],EF_QEMM5xHack+EF_QEMM60Hack
	jnz	DEBFAR CheckQEMMHackORama
QEMMHackORamaDone:
	pop	edx
	call	[ecx.DDB_Control_Proc]		; Call VxD control proc
	popad					; Restore caller's registers
	pushad					; and save them again (flags OK)
	jc	SHORT VxD_IC_Device_Failed	; If carry then remove from list
						; else continue
IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	je	short Verbose_RetSkip
	cmp	[This_Call_Name],0
	je	short Verbose_RetSkip
	trace_out " OK"
Verbose_RetSkip:
ENDIF
	mov	ecx, IC_Device_Ptr		; ECX -> Device just called

;
;   Set the appropriate flags in the DDB so we can crash "properly" if someone
;   calls Fatal_Error during initialization.
;
.ERRNZ Sys_Critical_Init
.ERRNZ Device_Init - 1
	cmp	eax, Device_Init
	ja	VxD_IC_Call_Loop
	je	SHORT VxD_IC_Set_Dev_Init
	setflag [ecx.DDB_Flags], DDB_Sys_Crit_Init_Done
	jmp	VxD_IC_Call_Loop		; Call the next device
VxD_IC_Set_Dev_Init:
	setflag [ecx.DDB_Flags], DDB_Device_Init_Done
	jmp	VxD_IC_Call_Loop		; Call the next device

VxD_IC_Device_Failed:
	mov	eax, IC_Device_Ptr		; EAX -> Device that failed
IFDEF DEBUG
	Trace_Out " "
	Trace_Out "WARNING: Device failed to initialize (DDB = #EAX) ", noeol
	pushad
	lea	esi, [eax.DDB_Name]
	mov	cx, 8
VxD_IC_prt_name:
	lodsb
	or	al, al
	jz	short VxD_IC_name_end
	movzx	eax, al
	VMMcall Out_Debug_Chr
	loop	Vxd_IC_prt_name
VxD_IC_name_end:
	Trace_Out " "
	popad
ENDIF
	mov	ecx, IC_Prev_Ptr		; ECX -> Previous device
	mov	eax, [eax.DDB_Next]		; EAX -> Next device in list
	mov	[ecx.DDB_Next], eax		; Set link past dead device
	mov	eax, [esp.Pushad_EAX]		; Restore caller's EAX
	jmp	VxD_IC_Call_Loop		; Call the next device

VxD_IC_Exit:
	popad
	add	esp, 8				; Trash pushed data
	ret

CheckQEMMHackORama:
	cmp	eax, Sys_Critical_Init
	jne	QEMMHackORamaDone
	cmp	[ecx.DDB_Req_Device_Number],VDD2_Device_ID
	jne	QEMMHackORamaDone
	test	[edx.Exit_Flags],EF_QEMM5xHack
	jz	short NoQEMMHackORamaB
	call	QEMMBusted5x
NoQEMMHackORamaB:
	test	[edx.Exit_Flags],EF_QEMM60Hack
	jz	QEMMHackORamaDone
	call	QEMMBusted60
	jmp	QEMMHackORamaDone


IFDEF DEBUG

Verbose_Call_Set:
	pushad
	mov	[This_Call_Name],0
	mov	ah,al
	mov	esi,offset32 Verbose_Dev_Trace_Table
	cld
SetClLp:
	lodsb
	inc	al
	jz	short NoCallGot1
	dec	al
	cmp	al,ah
	je	short NoCallGot1
SkipEndLp:
	lodsb
	or	al,al
	jnz	short SkipEndLp
	jmp	short SetClLp

NoCallGot1:
	mov	[This_Call_Name],esi
	popad
	jmp	Verbose_Call_Cont1

Verbose_Call:
	pushad
	mov	esi,[This_Call_Name]
	or	esi,esi
	jz	short Nocall2

	trace_out "Dev Call ",NO_EOL
	VMMcall Out_Debug_String
	trace_out " to ",NO_EOL
	lea	esi,[ecx.DDB_Name]
	mov	edi,offset32 Verbose_Dev_BUF
	mov	ecx,8
	rep	movsb
	mov	esi,offset32 Verbose_Dev_BUF
	VMMcall Out_Debug_String
Nocall2:
	popad
	jmp	Verbose_Call_Cont2
ENDIF

EndProc VxD_Init_Call


;******************************************************************************
;
;   QEMMBusted5x QEMMBusted60 - Fix busted QEMM
;
;   DESCRIPTION:
;	Quarterdeck Office Systems seems to have some problems shipping
;	products for windows that work without having to have the ever
;	loving snot patched out of them to work around bugs and
;	failures to think carefully about what is going on and inability
;	to test things adequately before shipping.
;
;	Please take note that if you ask Quarterdeck about this, they will
;	go on at great length about how Windows is all screwed up and it's
;	all Microsoft's fault and QDeck is all good and wonderful and it is
;	all that bad, nasty, evil, user hating Microsoft. Well the view on
;	this is very much a matter of where one sits. Who likes Mr. USER?
;	Microsoft does, just take a look at all this patchy watchy garbage
;	we did so Mr. USER could continue to use this messed up product.
;
;	NOTE that Quarterdeck shipped three slightly different instances of
;	the 1.00 LoadHi VxD with 5.x versions. 5.10 has one, 5.11 has a
;	slightly different one, and 5.12/.13 have a very different one. The
;	one in 5.12/.13 is the one that agrees with the source for the
;	1.00 LoadHi VxD in the WIN386 3.00 source tree. The 5.10 and 5.11
;	versions are non-final revs (like I said, QDeck likes to ship
;	things before they are really ready to ship).
;
;	These mods apply only to QEMM 5.xx and 6.00 NOEMS configs, and is
;	needed because in the NOEMS config, the paging import for the
;	V86MMGR is NULL, which causes UMBs to not get set up by V86MMGR.
;
;	QEMMBusted5x, patches to 1.00 LoadHi VxD for "NOEMS" config. Disable
;	all functions except "set up UMB mapping". STUB all control calls
;	except System_Critical_Init and Create_VM. Modify System_Critical_Init
;	to skip over all instance data related init.
;
;	QEMMBusted60, patches to 2.00 LoadHi VxD for "NOEMS" config. Set
;	the "set up UMBs" bit in the Get_Hooks_To_Install routine so that
;	the LoadHi VxD will set up the UMB mapping since the paging import
;	is NULL.
;
;   ENTRY:
;	ECX -> DDB for QEMM LoadHi VxD
;	EDX -> loaderData
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc QEMMBusted5x

	pushad
	mov	edi,[ecx.DDB_Control_Proc]
	mov	esi,edi
    ;
    ; THIS IS THE CHECKING FOR QEMM 5.13, 5.12 1.00 LOADHI VxD
    ;
	lea	esi,[esi+12h]			; Index into dispatch code
	cld
	lodsd
	cmp	eax,07500F883h			; Check for SYS_Crit_Init
	jne	Q5xTryEvenOlder
	lodsw
	cmp	ax,0E905h
	jne	Q5xPukeAndDie
	lodsd					; Target of SYS_Crit_Init jump
	add	esi,eax 			; Point at Sys_Crit_Init
	mov	ebx,esi
    ;
    ; NOP out a "mov  LoadHiDeviceActive,0"
    ;
	add	esi,10h
	cmp	word ptr [esi],05C7h
	jne	Q5xPukeAndDie
	cmp	dword ptr [esi+6],0
	jne	Q5xPukeAndDie
	mov	dword ptr [esi	],90909090h
	mov	dword ptr [esi+4],90909090h
	mov	word ptr  [esi+8],9090h
    ;
    ; Insert a jump which jumps around the Instance data management set up
    ;
	lea	esi,[ebx+352h]
	cmp	dword ptr [esi	],000002B8h
	jne	Q5xPukeAndDie
	cmp	dword ptr [esi+4],0008B900h
	jne	Q5xPukeAndDie
	lea	eax,[esi+5]			; 5 byte instruction insert
	lea	edx,[ebx+3F0h]			; Target of jump
	sub	edx,eax 			; IP operand for jmp
	mov	byte ptr [esi],0E9h		; Uncondit jump
	mov	dword ptr [esi+1],edx
	lea	esi,[ebx+3F0h]			; Target of jump
	cmp	byte ptr [esi],0A1h
	jne	Q5xPukeAndDie
	cmp	word ptr [esi+5],0D8Bh
	jne	Q5xPukeAndDie
    ;
    ; NOP out the "set up hooked pages" in the "Assign My Pages" loop
    ;
	lea	esi,[ebx+423h]
	mov	edx,90909090h
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	ax,0BE50h
	jne	Q5xPukeAndDie
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	and	eax,0FFFF0000h
	cmp	eax,20CD0000h
	jne	Q5xPukeAndDie
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	eax,00010071h
	jne	Q5xPukeAndDie
	mov	eax,90905990h			; Don't zap the POP ECX
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	eax,10725958h
	jne	Q5xPukeAndDie
    ;
    ; Stub out all other control calls except Create_VM and System_Critical_Init
    ;
	cld
	mov	esi,edi
	add	esi,01Ch			; Device_Init
	lodsd
	cmp	eax,07501F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,030h			; Destroy_VM
	lodsd
	cmp	eax,0750CF883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,03Ah			; Init_Complete
	lodsd
	cmp	eax,07502F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,044h			; Suspend_VM
	lodsd
	cmp	eax,0750DF883h
	jne	short Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	short Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	short Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,04Eh			; Resume_VM
	lodsd
	cmp	eax,0750EF883h
	jne	short Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	short Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	short Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,058h			; Sys_VM_Init
	lodsd
	cmp	eax,07503F883h
	jne	short Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	short Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	short Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,062h			; System_Exit
	lodsd
	cmp	eax,07505F883h
	jne	short Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	short Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	short Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h
Q5xBail:
	popad
	ret

Q5xPukeAndDie:
	debug_out "QEMM 5.xx hack-o-rama failed, code mismatch."
	jmp	short Q5xBail

    ;
    ; THIS IS THE CHECKING FOR QEMM 5.11 1.00 LOADHI VxD
    ;
Q5xTryEvenOlder:
	mov	esi,edi
	lea	esi,[esi+12h-9] 		; Index into dispatch code
	cld
	lodsd
	cmp	eax,07500F883h			; Check for SYS_Crit_Init
	jne	Q5xTryEvenOlderYet
	lodsw
	cmp	ax,0E905h
	jne	short Q5xPukeAndDie
	lodsd					; Target of SYS_Crit_Init jump
	add	esi,eax 			; Point at Sys_Crit_Init
	mov	ebx,esi
    ;
    ; Insert a jump which jumps around the Instance data management set up
    ;
	lea	esi,[ebx+01Ch]
	cmp	dword ptr [esi	],000002B8h
	jne	short Q5xPukeAndDie
	cmp	dword ptr [esi+4],0008B900h
	jne	short Q5xPukeAndDie
	lea	eax,[esi+5]			; 5 byte instruction insert
	lea	edx,[ebx+0B6h]			; Target of jump
	sub	edx,eax 			; IP operand for jmp
	mov	byte ptr [esi],0E9h		; Uncondit jump
	mov	dword ptr [esi+1],edx
	lea	esi,[ebx+0B6h]			; Target of jump
	cmp	byte ptr [esi],0A1h
	jne	short Q5xPukeAndDie
	cmp	word ptr [esi+5],0D8Bh
	jne	short Q5xPukeAndDie
    ;
    ; NOP out the "set up hooked pages" in the "Assign My Pages" loop
    ;
	lea	esi,[ebx+0E9h]
	mov	edx,90909090h
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	ax,0BE50h
	jne	Q5xPukeAndDie
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	and	eax,0FFFF0000h
	cmp	eax,20CD0000h
	jne	Q5xPukeAndDie
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	eax,00010071h
	jne	Q5xPukeAndDie
	mov	eax,90905990h			; Don't zap the POP ECX
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	eax,10725958h
	jne	Q5xPukeAndDie
    ;
    ; Stub out all other control calls except Create_VM and System_Critical_Init
    ;
	cld
	mov	esi,edi
	add	esi,01Ch-9			; Device_Init
	lodsd
	cmp	eax,07501F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,030h-9			; Destroy_VM
	lodsd
	cmp	eax,0750CF883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,03Ah-9			; Init_Complete
	lodsd
	cmp	eax,07502F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,044h-9			; Suspend_VM
	lodsd
	cmp	eax,0750DF883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,04Eh-9			; Resume_VM
	lodsd
	cmp	eax,0750EF883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,058h-9			; Sys_VM_Init
	lodsd
	cmp	eax,07503F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,02h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0EBh
	jne	Q5xPukeAndDie
	mov	word ptr [esi],0C3F8h		; clc ret

	mov	esi,edi
	add	esi,062h-9-3			; System_Exit
	lodsd
	cmp	eax,07505F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,02h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0EBh
	jne	Q5xPukeAndDie
	mov	word ptr [esi],0C3F8h		; clc ret
	jmp	Q5xBail


    ;
    ; THIS IS THE CHECKING FOR QEMM 5.10 1.00 LOADHI VxD
    ;
Q5xTryEvenOlderYet:
	mov	esi,edi
	lea	esi,[esi+12h-9-9]		; Index into dispatch code
	cld
	lodsd
	cmp	eax,07500F883h			; Check for SYS_Crit_Init
	jne	Q5xPukeAndDie
	lodsw
	cmp	ax,0E905h
	jne	Q5xPukeAndDie
	lodsd					; Target of SYS_Crit_Init jump
	add	esi,eax 			; Point at Sys_Crit_Init
	mov	ebx,esi
    ;
    ; Insert a jump which jumps around the Instance data management set up
    ;
	lea	esi,[ebx+01Ch]
	cmp	dword ptr [esi	],000002B8h
	jne	Q5xPukeAndDie
	cmp	dword ptr [esi+4],0008B900h
	jne	Q5xPukeAndDie
	lea	eax,[esi+5]			; 5 byte instruction insert
	lea	edx,[ebx+0B6h]			; Target of jump
	sub	edx,eax 			; IP operand for jmp
	mov	byte ptr [esi],0E9h		; Uncondit jump
	mov	dword ptr [esi+1],edx
	lea	esi,[ebx+0B6h]			; Target of jump
	cmp	byte ptr [esi],0A1h
	jne	Q5xPukeAndDie
	cmp	word ptr [esi+5],0D8Bh
	jne	Q5xPukeAndDie
    ;
    ; NOP out the "set up hooked pages" in the "Assign My Pages" loop
    ;
	lea	esi,[ebx+0E9h]
	mov	edx,90909090h
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	ax,0BE50h
	jne	Q5xPukeAndDie
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	and	eax,0FFFF0000h
	cmp	eax,20CD0000h
	jne	Q5xPukeAndDie
	mov	eax,edx
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	eax,00010071h
	jne	Q5xPukeAndDie
	mov	eax,90905990h			; Don't zap the POP ECX
	xchg	eax,dword ptr [esi]
	lea	esi,[esi+4]
	cmp	eax,10725958h
	jne	Q5xPukeAndDie
    ;
    ; Stub out all other control calls except Create_VM and System_Critical_Init
    ;
	cld
	mov	esi,edi
	add	esi,01Ch-9-9			; Device_Init
	lodsd
	cmp	eax,07501F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,030h-9-9			; Destroy_VM
	lodsd
	cmp	eax,0750CF883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,03Ah-9-9			; Init_Complete
	lodsd
	cmp	eax,07502F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,044h-9-9			; Suspend_VM
	lodsd
	cmp	eax,0750DF883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,05h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0E9h
	jne	Q5xPukeAndDie
	mov	dword ptr [esi],9090C3F8h	; clc ret
	mov	byte ptr [esi+4],90h

	mov	esi,edi
	add	esi,04Eh-9-9			; Resume_VM
	lodsd
	cmp	eax,07503F883h
	jne	Q5xPukeAndDie
	lodsb
	cmp	al,02h
	jne	Q5xPukeAndDie
	cmp	byte ptr [esi],0EBh
	jne	Q5xPukeAndDie
	mov	word ptr [esi],0C3F8h		; clc ret
	jmp	Q5xBail

EndProc QEMMBusted5x

BeginProc QEMMBusted60

	pushad
	mov	esi,[ecx.DDB_Control_Proc]	; Point at control proc
	lea	esi,[esi+12h]			; Index into dispatch code
	cld
	lodsd
	cmp	eax,07500F883h			; Check for SYS_Crit_Init
	jne	short Q60PukeAndDie
	lodsw
	cmp	ax,0E905h
	jne	short Q60PukeAndDie
	lodsd					; Target of SYS_Crit_Init jump
	add	esi,eax 			; Point at Sys_Crit_Init
	add	esi,312h			; Point to call to
						; Get_Hooks_To_Install
	lodsb
	cmp	al,0E8h
	jne	short Q60PukeAndDie
	lodsd					; Target of Get_Hooks_To_Install
	add	esi,eax 			; Point at Get_Hooks_To_Install
	add	esi,19h 			; Point at the mov eax,imm that
						;  sets the hooks to install.
	cmp	dword ptr [esi],000001B8h
	jne	short Q60PukeAndDie
	cmp	word ptr [esi+4],0C300h
	jne	short Q60PukeAndDie
	or	byte ptr [esi+1],02h		; Set the "set up UMBs" bit.
Q60Bail:
	popad
	ret

Q60PukeAndDie:
	debug_out "QEMM 6.00 hack-o-rama failed, code mismatch."
	jmp	short Q60Bail

EndProc QEMMBusted60

VMM_ICODE_ENDS

VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   GetSetDetailedVMError - VMM version >= 3.10 only
;
;   DESCRIPTION:
;	Set detailed error code for VM crash or start up error.
;
;   ENTRY:
;	EBX = VM Handle
;	      Special form EBX == 0 for setting Create VM error
;	ECX == 0  Get Error Info
;	ECX != 0  Set Error Info
;	      EAX = Error Code
;	      EDX = Error Code Reference Data
;
;	      NOTE that there is a special form of the set call in which
;		   EAX == GSDVME_OkNukeMask. All this form does is OR
;		   the GSDVME_OkNukeMask bit into the existing error code.
;		   The EDX input is ignored in this case. This form is
;		   RESERVED for the use of the DOSMGR device, no other
;		   device should use this form.
;
;   EXIT:
;	If Entry ECX == 0
;	      ZF is set if no detailed error was set
;	      else ZF is clear
;		  EAX = Error Code
;		  EDX = Error Code Reference Data
;
;   USES:
;	Flags,EAX,EDX
;
;   NOTE:
;	When setting a failure code at Create_VM time (Create_VM device call
;	is going to fail), or retrieving a Create_VM error code you MUST
;	use the EBX = 0 form of this call. The reason is that the VM handle
;	is rapidly going to vanish before most devices get a chance to hear
;	about it. Use of the non EBX == 0 form for Create_VM will result
;	in the error information simply being discarded, and/or an Invalid
;	VM handle RIP.
;
;	Also note the special Create_VM implications for the two special
;	errors:
;		GSDVME_NukeNoMsg
;		GSDVME_CrtNoMsg
;
;	since the VM never gets created, you cannot depend on your
;	SHELL_Message call to put up the custom message to do a Windows
;	message box because Winoldap might not be around. Also, note
;	that you cannot do this SHELL_Message on the VM handle that
;	you are failing the create of since that VM handle never really
;	got created. You either have to message on the SYS VM, or look
;	for another VM handle to "alias" the message onto.
;
;   NOTE:
;	The "Error Code Reference Data" is an additional dword of data
;	associatated with some of the errors. For other errors which
;	have no Error Code Reference Data, set it to 0.
;
;	GSDVME_DevNuke
;	GSDVME_DevNukeHdwr
;	GSDVME_InsMemDev
;		These three errors allow a pointer to the device name so that
;		information about which device caused the failure can be
;		obtained. This pointer is an offset32 near pointer relative
;		to the WIN386 RING 0 FLAT DS which points to an 8 character
;		device name string. This is the same form as the device name
;		in the device DDB, so just set a pointer to the name in your
;		device DDB. For a device named "VFOOD" this would look like
;		this:
;
;			lea	edx,[VFOOD_DDB.DDB_Name]
;
;		NOTE that you have no idea when this name string will get
;		accessed after you have set one of these errors, so the
;		space for this string can't be freed. This is why it is
;		a good idea to just point at the name in your DDB since
;		that is a static field.
;
;==============================================================================
EndDoc

BeginProc GetSetDetailedVMError, ASYNC_SERVICE

	or	ecx,ecx
	jz	DEBFAR GSDVME_Get
GSDVME_Set:
IFDEF DEBUG
	cmp	eax,GSDVME_OkNukeMask
	jne	GSDVMED00
	or	ebx,ebx
	jz	short GSDVMED00Glbl
	cmp	[ebx.CB_VMDetlErr],0
	jne	short GSDVMED00a
	debug_out "Set GSDVME_OkNukeMask but VM #EBX error isn't set GetSetDetailedVMError"
	jmp	GSDVMED01

GSDVMED00a:
	cmp	word ptr [ebx.CB_VMDetlErr.2],0001
	je	GSDVMED01
GSDVMEDRngBad:
	trace_out "Setting GSDVME_OkNukeMask on non-Nuke extended error"
	debug_out "  or GSDVME_OkNukeMask is already set GetSetDetailedVMError"
	jmp	short GSDVMED01

GSDVMED00Glbl:
	cmp	[GlblVMDetlErr],0
	jne	short GSDVMED00b
	debug_out "Set GSDVME_OkNukeMask but global error isn't set GetSetDetailedVMError"
	jmp	short GSDVMED01

GSDVMED00b:
	cmp	word ptr [GlblVMDetlErr.2],0001
	jne	short GSDVMEDRngBad
	jmp	short GSDVMED01

GSDVMED00:
	testreg eax,GSDVME_OkNukeMask
	jz	short GSDVMED01
	debug_out "GSDVME_OkNukeMask is incorrectly specified on SET call GetSetDetailedVMError"
GSDVMED01:
ENDIF
	or	ebx,ebx
	jz	short GSDVME_Global_Set

	Assert_VM_Handle ebx

IFDEF DEBUG
	testmem [ebx.CB_VM_Status],VMStat_Creating
	jz	short GSDVMED10
	debug_out "Setting VM specific error at Create_VM Time GetSetDetailedVMError"
GSDVMED10:
	cmp	[ebx.CB_VMDetlErr],0
	je	short GSDVMED15
	debug_out "Setting VM specific error on #EBX, error already set GetSetDetailedVMError"
GSDVMED15:
ENDIF
	cmp	eax,GSDVME_OkNukeMask
	jne	short GSDVME_Set_It
	or	[ebx.CB_VMDetlErr],eax
	jmp	short GSDVME_Done

GSDVME_Set_It:
	mov	[ebx.CB_VMDetlErr],eax
	mov	[ebx.CB_VMDetlErrRef],edx
	jmp	short GSDVME_Done

GSDVME_Global_Set:
	cmp	eax,GSDVME_OkNukeMask
	jne	short GSDVME_Set_It2
	or	[GlblVMDetlErr],eax
	jmp	short GSDVME_Done

GSDVME_Set_It2:
	mov	[GlblVMDetlErr],eax
	mov	[GlBlVMDetlErrRef],edx
	jmp	short GSDVME_Done

GSDVME_Get:
	or	ebx,ebx
	jz	short GSDVME_Global_Get

	Assert_VM_Handle ebx

IFDEF DEBUG
	testmem [ebx.CB_VM_Status],VMStat_Creating
	jz	short GSDVMED20
	debug_out "Getting VM specific error at Create_VM Time GetSetDetailedVMError"
GSDVMED20:
ENDIF
	mov	eax,[ebx.CB_VMDetlErr]
	mov	edx,[ebx.CB_VMDetlErrRef]
GSDVME_GetDone:
	or	eax,eax 	; Set zero if no error
GSDVME_Done:
	ret

GSDVME_Global_Get:
	mov	eax,[GlblVMDetlErr]
	mov	edx,[GlBlVMDetlErrRef]
	jmp	short GSDVME_GetDone

EndProc GetSetDetailedVMError

;******************************************************************************
;
;   VxD_Device_Call
;
;   DESCRIPTION:
;
;   ENTRY:
;	ECX = Number of devices to call or
;	      0 to call all devices
;
;   EXIT:
;	If carry is set
;	    ECX = Number of device that failed (returned with carry set)
;	else
;	    ECX is undefined
;
;   USES:
;	Flags,ECX
;
;   NOTE:
;	This procedure uses the PUSHAD_ESP as a counter because this value
;	is ignored when a POPAD is issued.  The stack pointer will NOT be
;	changed to this value when POPAD is issued.
;
;   NOTE:
;	This proceedure uses SysctrlErrTab to tell which system control
;	calls do not have a carry return (cannot be failed).
;
;==============================================================================

BeginProc VxD_Device_Call

	pushad
IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	jne	Verbose_Call_SetSC
Verbose_Call_Cont1SC:
ENDIF
	mov	[esp.Pushad_ESP], ecx		; Use ESP as temp storage
	mov	[esp.Pushad_ECX], 0
	.ERRNZ	DDB_Next
	lea	ecx, [Device_List_Head]
VxD_DC_Call_Loop:
	mov	ecx, [ecx.DDB_Next]		; ECX -> Next device in chain
	jecxz	SHORT VxD_DC_Success		; If end of chain return
	inc	[esp.Pushad_ECX]		; Increment device counter
	push	ecx				; Save pointer
IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	jne	Verbose_CallSC
Verbose_Call_Cont2SC:
ENDIF
	call	[ecx.DDB_Control_Proc]		; Call device's control proc
	pop	ecx				; (Preserves flags)
	jc	SHORT VxD_DC_Failed		; Carry = Call failed
IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	je	short Verbose_RetSkipSC
	cmp	[This_Call_Name],0
	je	short Verbose_RetSkipSC
	trace_out " OK"
Verbose_RetSkipSC:
ENDIF
VxD_DC_Ignore_Error:
	mov	eax, [esp.Pushad_EAX]		; Restore caller's EAX
	mov	ebx, [esp.Pushad_EBX]		; Restore caller's EBX
	mov	edx, [esp.Pushad_EDX]		; Restore caller's EDX
	mov	esi, [esp.Pushad_ESI]		; Restore caller's ESI
	mov	edi, [esp.Pushad_EDI]		; Restore caller's EDI
	dec	[esp.Pushad_ESP]		; Q: Any more calls to do?
	jnz	VxD_DC_Call_Loop		;    Y: Loop
VxD_DC_Success: 				;    N: Successful
	clc
	popad
	ret

VxD_DC_Failed:
	mov	eax, [esp.Pushad_EAX]		; Restore caller's EAX
	cmp	SysctrlErrTab[eax*4],offset32 VMM_CLC_Ret
IFDEF DEBUG
	jne	short DC20
	Trace_Out " "
	debug_Out "Device (DDB=#ECX) failed control call #EAX which is ignored"
DC20:
ENDIF
	je	short VxD_DC_Ignore_Error
	Trace_Out " "
	Trace_Out "WARNING: Device (DDB=#ECX) failed"
	popad
	Trace_Out "         control call #EAX"
	stc
	ret

IFDEF DEBUG

Verbose_Call_SetSC:
	pushad
	mov	[This_Call_Name],0
	mov	ah,al
	mov	esi,offset32 Verbose_Dev_Trace_Table
	cld
SetClLpSC:
	lodsb
	inc	al
	jz	short NoCallGot1SC
	dec	al
	cmp	al,ah
	je	short NoCallGot1SC
SkipEndLpSC:
	lodsb
	or	al,al
	jnz	short SkipEndLpSC
	jmp	short SetClLpSC

NoCallGot1SC:
	mov	[This_Call_Name],esi
	popad
	jmp	Verbose_Call_Cont1SC

Verbose_CallSC:
	pushad
	mov	esi,[This_Call_Name]
	or	esi,esi
	jz	short Nocall2SC

	trace_out "Dev Call ",NO_EOL
	VMMcall Out_Debug_String
	trace_out " to ",NO_EOL
	lea	esi,[ecx.DDB_Name]
	mov	edi,offset32 Verbose_Dev_BUF
	mov	ecx,8
	rep	movsb
	mov	esi,offset32 Verbose_Dev_BUF
	VMMcall Out_Debug_String
Nocall2SC:
	popad
	jmp	Verbose_Call_Cont2SC

ENDIF

EndProc VxD_Device_Call


;******************************************************************************
;
;   VMM_Sys_VM_Terminate
;
;   DESCRIPTION:
;	Handle termination of SYS VM (WIN386 Exit)
;
;   ENTRY:
;	None
;
;   EXIT:
;	DOES NOT RETURN, SYSTEM EXITS
;
;   USES:
;	Irrelevant
;
;==============================================================================

BeginProc VMM_Sys_VM_Terminate, PUBLIC

	mov	eax, Sys_VM_Terminate
	mov	ebx, [Sys_VM_Handle]
	VMMCall System_Control

	Assumes_Fall_Through VMM_Crash_Exit

EndProc VMM_Sys_VM_Terminate

;******************************************************************************
;
;   VMM_Crash_Exit
;
;   DESCRIPTION:
;	Handle termination of SYS VM or FATAL system exit
;
;   WARNING WARNING DANGER DANGER! This can be called by _InitializeMemoryManger
;	This means ANYTHING and EVERYTHING is invalid BE CAREFUL ABOUT
;	ASSUMPTIONS IN HERE.
;
;   ENTRY:
;	System VM is owner of critical section (done by Fatal_Error_Handler)
;
;   EXIT:
;	DOES NOT RETURN, SYSTEM EXITS
;
;   USES:
;	Irrelevant
;
;==============================================================================

BeginProc VMM_Crash_Exit, PUBLIC
    ;
    ; If this is from MMGR init, SKIP EVERYTHING
    ;
	cmp	[MMgrInited],4
	jb	Return_To_RM
    ;
    ; NOTE THAT WE DO NOT USE System_Control Service here. It is a little less
    ;	risky this way.
    ;

;
;   Call the instance manager exit code ONLY IF we haven't done it yet.  We
;   could be crashing from within a crash (nested fatal errors)
;
	mov	al, True
	xchg	al, [Inst_Exit_Done]
	.ERRNZ False
	test	al, al
	jnz	SHORT VMM_CE_Do_Sys_Exit
	call	Instance_WIN386_Exit		; Restore the orig inst data

VMM_CE_Do_Sys_Exit:
	mov	eax, System_Exit
	mov	dx, DDB_Device_Init_Done_Bit
	call	VxD_Exit_Call

;
;   NOTE:  We will do the system critical exit with the critical section
;   owned so that calls to End_Critical_Section will not enable interrupts.
;   This also prevents any random task switches that might occur if we are
;   trying to crash the system.
;
	xor	ecx, ecx			; No flags
	VMMcall Begin_Critical_Section		; Stay in crit FOREVER!

	cli					; DISABLE INTERRUPTS!
	mov	eax, Sys_Critical_Exit
	mov	dx, DDB_Sys_Crit_Init_Done_Bit
	call	VxD_Exit_Call
	Assert_Ints_Disabled

	call	_MMGR_WIN386_Exit		; ALL MEMORY HANDLES INVALID!!!
	Assert_Ints_Disabled

	jmp	Return_To_RM			; NEVER RETURNS!

EndProc VMM_Crash_Exit


;******************************************************************************
;
;   VxD_Exit_Call
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Device control number
;	DX = Bit of flag to test/reset before calling device
;
;   EXIT:
;
;   USES:
;	ECX, Flags
;
;==============================================================================

BeginProc VxD_Exit_Call

	pushad
	.ERRNZ	DDB_Next
	lea	ecx, [Device_List_Head]
IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	jne	short Verbose_Call_SetSE
Verbose_Call_Cont1SE:
ENDIF
VxD_EC_Call_Loop:
	mov	ecx, [ecx.DDB_Next]		; ECX -> Next device in chain
	jecxz	SHORT VxD_EC_Done		; If end of chain return
	btr	[ecx.DDB_Flags], dx		; Q: Should device be called?
	jnc	VxD_EC_Call_Loop		;    N: Call next one

	push	ecx				; Save pointer
	mov	ebx, [Sys_VM_Handle]
IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	jne	short Verbose_CallSE
Verbose_Call_Cont2SE:
ENDIF
	call	[ecx.DDB_Control_Proc]		; Call device's control proc
IFDEF DEBUG
	cmp	[Verbose_Dev_Trace],0
	je	short Verbose_RetSkipSE
	cmp	[This_Call_Name],0
	je	short Verbose_RetSkipSE
	trace_out " RETURNED"
Verbose_RetSkipSE:
ENDIF
	pop	ecx				; (Preserves flags)
	mov	eax, [esp.Pushad_EAX]		; Restore caller's EAX
	mov	edx, [esp.Pushad_EDX]		; Restore caller's EDX
	jmp	VxD_EC_Call_Loop

VxD_EC_Done:
	popad
	ret

IFDEF DEBUG

Verbose_Call_SetSE:
	pushad
	mov	[This_Call_Name],0
	mov	ah,al
	mov	esi,offset32 Verbose_Dev_Trace_Table
	cld
SetClLpSE:
	lodsb
	inc	al
	jz	short NoCallGot1SE
	dec	al
	cmp	al,ah
	je	short NoCallGot1SE
SkipEndLpSE:
	lodsb
	or	al,al
	jnz	short SkipEndLpSE
	jmp	short SetClLpSE

NoCallGot1SE:
	mov	[This_Call_Name],esi
	popad
	jmp	Verbose_Call_Cont1SE

Verbose_CallSE:
	pushad
	mov	esi,[This_Call_Name]
	or	esi,esi
	jz	short Nocall2SE

	trace_out "Dev Call ",NO_EOL
	VMMcall Out_Debug_String
	trace_out " to ",NO_EOL
	lea	esi,[ecx.DDB_Name]
	mov	edi,offset32 Verbose_Dev_BUF
	mov	ecx,8
	rep	movsb
	mov	esi,offset32 Verbose_Dev_BUF
	VMMcall Out_Debug_String
Nocall2SE:
	popad
	jmp	Verbose_Call_Cont2SE

ENDIF

EndProc VxD_Exit_Call


;******************************************************************************
;
;   VMM_VM_Terminate
;
;   DESCRIPTION:
;	Handle VM Termination
;
;   ENTRY:
;	EBX = VM Handle terminating
;
;   EXIT:
;	None
;
;   USES:
;	EAX,FLAGS
;
;==============================================================================

BeginProc VMM_VM_Terminate, PUBLIC

	mov	eax, VM_Terminate
	VMMCall System_Control
	ret

EndProc VMM_VM_Terminate

;******************************************************************************
;
;   VMM_VM_Not_Executeable
;
;   DESCRIPTION:
;	Handle VM going Not_Executeable
;
;   ENTRY:
;	ECX = Flags
;	EDX = VM Handle of VM going not executeable
;
;   EXIT:
;	Carry Clear
;	EBX = Entry EDX
;
;   USES:
;	EBX, FLAGS
;
;==============================================================================

BeginProc VMM_VM_Not_Executeable, PUBLIC

     ;;;;	Trace_Out "VMM_NOT_Exec! #EDX"

	mov	ebx, edx

	Assert_VM_Handle ebx

	pushad

	push	ecx
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	pop	ecx

	VMMcall Suspend_VM

	call	Int31_VM_Not_Executeable

	pushfd
	cli
	mov	eax, VM_Not_Executeable
	mov	edx, ecx

	VMMCall System_Control

	setflag [ebx.CB_Flags], VMStat_Not_Executeable

;
;   Make sure the time-slicer never schedules this VM again.
;
	call	Reset_Time_Slice_Counts


IFDEF DEBUG
	mov	eax, ebx
	VMMcall Get_Execution_Focus
	cmp	eax, ebx
	jne	SHORT NE_Focus_OK
	Debug_Out "SHELL DID NOT SET FOCUS PROPERLY DEAD VM #EBX"
	mov	ebx, [Sys_VM_Handle]
	VMMcall Set_Execution_Focus
NE_Focus_OK:
ENDIF
	popfd
	popad

	VMMcall End_Critical_Section

	clc
	ret

EndProc VMM_VM_Not_Executeable


;******************************************************************************
;
;   VMM_Create_VM_Prolog
;
;   DESCRIPTION:
;	Prolog for Create_VM. Do VMM Create_VM stuff
;
;   ENTRY:
;	EAX = System control message
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;	ESI -> Create_VM_Struc, SHELL device expects this
;
;   EXIT:
;	Carry Set
;	    Error
;	Carry Clear
;	    OK
;	    EBX = VM handle of new VM
;   USES:
;	flags,EBX
;
;==============================================================================

BeginProc VMM_Create_VM_Prolog

	pushad
	mov	eax,GSDVME_InsMemVM
	xor	edx,edx
	xor	ebx,ebx
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError		; Set Clobal Error for VMM fail

	call	_MMGR_Create_VM 		; EBX = New VM's handle
	jc	VMM_CV_Failed			; If carry then no memory
	call	Scheduler_Create_VM		; Tell the scheduler
	jc	DEBFAR VMM_CV_Zap_MMGR		; If carry then error - Destroy
	call	Nest_Exec_Create_VM		; Q: Did this work?
	jc	SHORT VMM_CV_Zap_Scheduler	;    N: Kill off VM
	call	Event_Create_VM 		; Q: Did event work?
	jc	SHORT VMM_CV_Zap_Nest_Exec	;    N: Unwind
	call	Map_Lin_Create_VM		; Q: Did linear mapping work?
	jc	SHORT VMM_CV_Zap_Event		;    N: Unwind even more

;
;   The following init procedure calls can not fail!
;
	call	VMInt_Create_VM
	call	Create_VM_Init_IOPM
	call	Time_Out_Create_VM
	mov	[esp.Pushad_EBX],ebx		; Set the new VM handle
    ;
    ; Reset VM error back to none for call to devices
    ;
	xor	eax,eax
	xor	edx,edx
	xor	ebx,ebx
	xor	ecx,ecx
	inc	ecx				; Set Global Error to none
	VMMCall GetSetDetailedVMError

	popad
	clc
	ret

EndProc VMM_Create_VM_Prolog


;******************************************************************************
;
;   VMM_Create_VM_Failed
;
;   DESCRIPTION:
;	Failure for Create_VM. Do VMM Create_VM stuff
;
;   ENTRY:
;	EAX = System control message
;	EBX = Creating VM handle if ECX != 0
;	ECX = Device count return from VxD_Device_Call failure
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;	ESI -> Create_VM_Struc, SHELL device expects this
;
;   EXIT:
;	Carry Set
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Crt_VM_Failed

	Trace_Out "Device #ECX failed to create VM #EBX"
	pushad
	jecxz	SHORT VMM_CV_Failed		; ECX = 0 means Prolog failed
	dec	ecx				;    and everything is already
	jz	SHORT VMM_CV_Zap_VMM		;    cleaned up
	push	ecx
	mov	edx, VNE_CreateFail
	mov	eax, VM_Not_Executeable
	call	VxD_Device_Call
	pop	ecx
	mov	eax, Destroy_VM
	call	VxD_Device_Call
	popad
    ;
    ; WARNING!!!! NOTE FALL THROUGH!!!!!
    ;
IF2
	.errnz	$-VMM_Destroy_VM_Epilog
ENDIF
EndProc VMM_Crt_VM_Failed


;******************************************************************************
;
;   VMM_Destroy_VM_Epilog
;
;   DESCRIPTION:
;	Do VMM Destroy_VM stuff
;
;   ENTRY:
;	EAX = System control message
;	EBX = VM Handle being destroyed
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;   EXIT:
;	Carry Set
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Destroy_VM_Epilog

	pushad
VMM_CV_Zap_VMM:
	call	Time_Out_Destroy_VM
	call	Map_Lin_Destroy_VM
VMM_CV_Zap_Event:
	call	Event_Destroy_VM
VMM_CV_Zap_Nest_Exec:
	call	Nest_Exec_Destroy_VM
VMM_CV_Zap_Scheduler:
	call	Scheduler_Destroy_VM		; Tell both schedulers
VMM_CV_Zap_MMGR:
	call	_MMGR_Destroy_VM
VMM_CV_Failed:
	popad
	stc
	ret

EndProc VMM_Destroy_VM_Epilog


;******************************************************************************
;
;   VMM_Create_VM_Epilog
;
;   DESCRIPTION:
;	Finish VMM Create_VM stuff
;
;   ENTRY:
;	EAX = System control message
;	EBX = VM Handle being created
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;   EXIT:
;	Carry clear
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Create_VM_Epilog

	pushad
	call	Scheduler_Create_Succeeded	; Wake VM up (time-slice too)
    ;
    ; Make sure GLOBAL error is set back to 0 as a Create VM has just
    ;	Suceeded.
    ;
	xor	eax,eax
	xor	edx,edx
	xor	ebx,ebx
	xor	ecx,ecx
	inc	ecx				; Set Global Error to none
	VMMCall GetSetDetailedVMError

	popad
	clc
	ret

EndProc VMM_Create_VM_Epilog


;******************************************************************************
;
;   VMM_VM_CritIniEpilog
;
;   DESCRIPTION:
;	Finish VMM VM_Critical_Init, set the flag that VM is past critical
;	    init.
;
;   ENTRY:
;	EAX = System control message
;	EBX = VM Handle being created
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;   EXIT:
;	Carry clear
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_VM_CritIniEpilog

	Assert_VM_Handle ebx

	setflag [ebx.CB_VMM_Flags],VM_PostCritInit
;;;;	    clc 	; Above instruction (OR) clears carry
	ret

EndProc VMM_VM_CritIniEpilog


;******************************************************************************
;
;   VMM_Query_Dest_Failed
;
;   DESCRIPTION:
;	Handle failure of query destroy NO UNWIND IS REQUIRED.
;
;   ENTRY:
;	EAX = System control message
;	EBX = VM Handle
;	ECX = Device count return from VxD_Device_Call failure
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;   EXIT:
;	Carry set
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Query_Dest_Failed

	trace_Out "Device #ECX failed Query Destroy"
	stc
	ret

EndProc VMM_Query_Dest_Failed


;******************************************************************************
;
;   VMM_PM_Exec_Failed
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = System control message
;	EBX = Current VM handle
;	ECX = Device count return from VxD_Device_Call failure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMM_PM_Exec_Failed

	push	eax
	push	ecx
	trace_Out "Device #ECX failed protected mode execution"
	jecxz	SHORT PEF_Exit
	dec	ecx
	jz	SHORT PEF_Exit
	mov	eax, End_PM_App
	call	VxD_Device_Call
PEF_Exit:
	pop	ecx
	pop	eax
	stc
	ret

EndProc VMM_PM_Exec_Failed


;******************************************************************************
;
;   VMM_Resume_VM_Failed
;
;   DESCRIPTION:
;	Unwind Resume_VM Sys control call failure
;
;   ENTRY:
;	EAX = System control message
;	EBX = Resumeing VM handle
;	ECX = Device count return from VxD_Device_Call failure
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;   EXIT:
;	Carry set
;   USES:
;	flags
;
;==============================================================================

BeginProc VMM_Resume_VM_Failed

	push	eax
	push	ecx
	trace_Out "Device #ECX failed to resume VM"
	jecxz	SHORT VMMRVMDone
	dec	ecx
	jz	SHORT VMMRVMDone
	mov	eax, VM_Suspend
	call	VxD_Device_Call
VMMRVMDone:
	pop	ecx
	pop	eax
	stc
	ret

EndProc VMM_Resume_VM_Failed

;******************************************************************************
;
;   VMM_CrInit_VM_Failed VMM_Init_VM_Failed VMM_Init_VM_Fail_PCB
;
;   DESCRIPTION:
;	Unwind VM_Init Sys control call failures
;
;   ENTRY:
;	EAX = System control message
;	EBX = VM handle being INITed
;	ECX = Device count return from VxD_Device_Call failure
;	ESI,EDI,EDX = message specific parameter, such as
;		      Device ID (for Set_Device_Focus message)
;   EXIT:
;	DOES NOT EXIT Suspends VM then destroys it
;   USES:
;	Irrelevant
;
;==============================================================================

BeginProc VMM_CrInit_VM_Failed

	Trace_Out "Device #ECX failed VM Critical Init"

	push	VNE_InitFail
	jmp	short VM_InitFL_Common

EndProc VMM_CrInit_VM_Failed

BeginProc VMM_Init_VM_Failed

	Trace_Out "Device #ECX failed VM init"
	push	VNE_CrInitFail
VM_InitFL_Common:
	push	ebx
	mov	edx,esp

VIF_VM_Hand	equ	dword ptr [edx]
VIF_VM_Flag	equ	dword ptr [edx.4]


    ;
    ; We must now schedule the handling of the failure on the SYS VM
    ;	because we cannot destroy the current VM.
    ;
	VMMCall Get_Sys_VM_Handle

	xor	eax,eax
	mov	ecx,PEF_Wait_Not_Crit + PEF_Always_Sched
	mov	esi,offset32 VMM_Init_VM_Fail_PCB

	VMMCall Call_Priority_VM_Event

;
;   COMPLETELY SLIMY CODE!  WARNING!
;   The current VM should already own the critical section (probably at least
;   two times) but we want to suspend it right now so we can nuke it.  To make
;   sure we really are the critical section owner,
;
	xor	ecx, ecx			; Flags = 0 -- BLOCK!
	VMMcall Begin_Critical_Section		; Make sure we really own crit
	VMMcall Get_Crit_Section_Status 	; ECX = # times owned
	dec	ecx
	VMMcall Release_Critical_Section
	VMMcall End_Crit_And_Suspend		; WON'T RETURN!
	Debug_Out "How did we get here???  End_Crit_And_Suspend failed at VM_Init_Failed"
	Fatal_Error				; AIIIEEEE!  IT RETURNED

EndProc VMM_Init_VM_Failed

BeginProc VMM_Init_VM_Fail_PCB

	mov	ebx,VIF_VM_Hand
	mov	edx,VIF_VM_Flag
	mov	eax, VM_Not_Executeable
	VMMCall System_Control
	mov	eax, Destroy_VM
	VMMCall System_Control
	ret

EndProc VMM_Init_VM_Fail_PCB

;******************************************************************************
;
;   VMM_VM_Init
;
;   DESCRIPTION:
;	Perform INIT phase of VM creation
;
;   ENTRY:
;	Cur_VM_Handle = VM to be inited
;
;   EXIT:
;	If VM Inits OK this returns (EBX = Cur_VM_Handle) and VM continues,
;	Else this does not return and VM is destroyed
;
;   USES:
;	Flags,EBX,EAX
;
;==============================================================================

BeginProc VMM_VM_Init, PUBLIC

	mov	eax, VM_Critical_Init
	mov	ebx, [Cur_VM_Handle]
	VMMCall System_Control
IFDEF DEBUG
	jnc	short VMID10
	debug_out "VM_Critical_Init failed but continuing in VM VMM_VM_Init???"
VMID10:
ENDIF
	mov	eax, VM_Init
	mov	ebx, [Cur_VM_Handle]
	VMMCall System_Control
IFDEF DEBUG
	jnc	short VMID20
	debug_out "VM_Init failed but continuing in VM VMM_VM_Init???"
VMID20:
ENDIF
	ret

EndProc VMM_VM_Init

;******************************************************************************
;
;   VMM_Control
;
;   DESCRIPTION:
;	Handle VMM SYS control calls. Only support is for Debug_Query.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	ALL but segments, ESP
;
;==============================================================================

BeginProc VMM_Control

IFDEF DEBUG
	EXTRN VMM_Debug_Menu:NEAR
	Control_Dispatch Debug_Query, VMM_Debug_Menu
ENDIF

	clc
	ret

EndProc VMM_Control

IFDEF DEBUG

BeginProc Verbose_Device_Call_Trace, PUBLIC

	inc	[Verbose_Dev_Trace]
	and	[Verbose_Dev_Trace],1
	cmp	[Verbose_Dev_Trace],0
	je	short VTOff
VTOn:
	trace_out " "
	trace_out "    Device Call Trace is ON"
	trace_out " "
	jmp	short VTDone

VTOff:
	trace_out " "
	trace_out "    Device Call Trace is OFF"
	trace_out " "
VTDone:
	ret

EndProc Verbose_Device_Call_Trace

ENDIF

VMM_CODE_ENDS

	END
