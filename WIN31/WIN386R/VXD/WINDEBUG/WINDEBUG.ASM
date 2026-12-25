PAGE 58,132
;******************************************************************************
TITLE WinDebug.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	WinDebug.asm -
;
;   Version:	1.00
;
;   Date:	13-Sep-1989
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   13-Sep-1989 RAP new device to handle CVW/ptrace debugger interaction
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

.XLIST
	INCLUDE VMM.INC
	INCLUDE Debug.INC
	INCLUDE VKD.Inc
	INCLUDE loader.Inc
.LIST

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device WinDebug, 1, 0, WinDebug_Control, WINDEBUG_Device_ID, \
		       WINDEBUG_Init_Order,, WinDebug_PM_API


VxD_DATA_SEG

WinDebug_CB_Offset  dd	?
SysReq_Handle	    dd	?
WDBG_Owner_VM	    dd	?

VxD_DATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   WinDebug_Device_Init
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = SYS VM's handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc WinDebug_Device_Init

	VMMCall _Allocate_Device_CB_Area, <4, 0>    ; 4 bytes of CB for saved
						    ;	CS:IP
	mov	[WinDebug_CB_Offset], eax

	push	ebx
	mov	ax, 54h 		    ; SysReq
	ShiftState <SS_Either_Ctrl + SS_Either_Alt + SS_Toggle_mask>, <SS_Ctrl + SS_Alt>
	mov	cl, CallOnPress OR Local_Key OR CallOnRepeat OR PriorityNotify
	mov	esi, OFFSET32 WinDebug_Break; call-back routine
	xor	edx, edx		    ; no reference data
	xor	edi, edi		    ; No priority time out
	VxDCall VKD_Define_Hot_Key
	pop	ebx
	mov	[SysReq_Handle], eax
	VxDCall VKD_Local_Disable_Hot_Key
	clc
	ret

EndProc WinDebug_Device_Init


VxD_ICODE_ENDS

VxD_CODE_SEG

;******************************************************************************
;
;   WinDebug_Control
;
;   DESCRIPTION:    dispatch control messages to the correct handlers
;
;   ENTRY:
;
;   EXIT:	    Carry clear if no error
;
;   USES:
;
;==============================================================================

BeginProc WinDebug_Control

	Control_Dispatch Device_Init,	    WinDebug_Device_Init
	Control_Dispatch VM_Init,	    <SHORT WinDebug_VM_Init>
	clc
	ret

EndProc WinDebug_Control

;******************************************************************************
;
;   WinDebug_VM_Init
;
;   DESCRIPTION:    Disable the Ctrl-Alt-SysReq hot key in each VM started.
;		    (It is only enabled when a ptrace call is made to enable it)
;
;   ENTRY:	    EBX = VM handle
;
;   EXIT:	    nothing
;
;   USES:	    EAX, Flags
;
;==============================================================================
BeginProc WinDebug_VM_Init

	mov	eax, [SysReq_Handle]
	VxDCall VKD_Local_Disable_Hot_Key
	ret

EndProc WinDebug_VM_Init


;******************************************************************************
;
;   WinDebug_Break
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Hot key handle
;	EDX = 0, if Ctrl+Alt+SysRq
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc WinDebug_Break

	cmp	edi, 250		;Q: more than 1/4 of a second?
	ja	short ignore_stop	;   Y: ignore the hot key
	mov	eax, ebx
	mov	ebx, [WDBG_Owner_VM]
	mov	ebp, [ebx.CB_Client_Pointer]
	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jz	short get_alt_CSIP
	mov	dx, [ebp.Client_CS]
	mov	di, [ebp.Client_IP]
	Trace_Out 'Break at #dx:#di'
	jmp	short got_csip
get_alt_CSIP:
	mov	dx, [ebp.Client_Alt_CS]
	mov	di, [ebp.Client_Alt_IP]
	Trace_Out 'Break at #dx:#di (PM) while in V86'
got_csip:

	cmp	dx, PM_Call_Back_CS	;Q: special call back CS?
	je	short ignore_stop	;   Y: ignore hot key
	shl	edx, 16
	mov	dx, di
	mov	esi, [WinDebug_CB_Offset]
	mov	[ebx+esi], edx		; save CS:IP
	VxDCall VKD_Reflect_Hot_Key
ignore_stop:
	ret

EndProc WinDebug_Break


;******************************************************************************
;
;   WinDebug_PM_API
;
;   DESCRIPTION:    Dispatch service calls coming for PM apps.
;
;   ENTRY:	    Client_AX = function #
;
;   EXIT:
;
;   USES:
;
;==============================================================================
BeginProc WinDebug_PM_API

Max_API_Service equ 3

	movzx	eax, [ebp.Client_AX]
	cmp	eax, Max_API_Service
	jae	short service_err

	shl	eax, 2
	jmp	cs:API_Services[eax]

service_err:
	or	[ebp.Client_Flags], CF_Mask
	ret

API_Services	label	dword
	dd	OFFSET32 WinDebug_API_Get_Version      ;[0]
	dd	OFFSET32 WinDebug_API_PTRACE_Present   ;[1]
	dd	OFFSET32 WinDebug_API_Get_Async_CSIP   ;[2]

EndProc WinDebug_PM_API

;******************************************************************************
;
;   WinDebug_API_Get_Version
;
;   DESCRIPTION:
;
;   ENTRY:	Client_AX = 0
;
;   EXIT:	Carry clear in Client flags
;		Client_AH = major version #
;		Client_AL = minor version #
;		Client_BL = 0FFh, if wdeb386 is installed, 0, if not
;
;   USES:
;
;==============================================================================
BeginProc WinDebug_API_Get_Version
	mov	ax, word ptr [WinDebug_DDB.DDB_Dev_Major_Version]
	mov	[ebp.Client_AX], ax
	and	[ebp.Client_Flags], NOT CF_Mask
	mov	[ebp.Client_BL], 0
	VMMCall Test_Debug_Installed	;Q: debugger available?
	jz	SHORT no_debugger	;   N:
	mov	[ebp.Client_BL], True	;   Y: return TRUE flag
no_debugger:
	ret
EndProc WinDebug_API_Get_Version


;******************************************************************************
;
;   WinDebug_API_PTRACE_Present
;
;   DESCRIPTION:    Enable/Disable special processing for when a PTRACE engine
;		    is installed in a VM.  Ctrl_Alt_SysRq is not trapped for
;		    the current VM when a PTRACE engine is loaded.
;
;   ENTRY:	    EBX = VM handle
;		    Client_AX = 1
;		    Client_BL = 0, PTRACE exiting - enable special processing
;			      = 1, PTRACE loaded - disable Ctrl_Alt_SysRq
;					    trapping in the current VM
;
;   EXIT:
;
;   USES:	    EAX, CL, Flags
;
;==============================================================================
BeginProc WinDebug_API_PTRACE_Present

	Assert_VM_Handle ebx
	mov	eax, [SysReq_Handle]
	mov	cl, [ebp.Client_BL]
	or	cl, cl
	jz	SHORT Disable_SysReq
	mov	[WDBG_Owner_VM], ebx
	VxDCall VKD_Local_Enable_Hot_Key
	jmp	SHORT DAP_exit

Disable_SysReq:
	VxDCall VKD_Local_Disable_Hot_Key
DAP_exit:
	ret

EndProc WinDebug_API_PTRACE_Present


;******************************************************************************
;
;   WinDebug_API_Get_Async_CSIP
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = VM handle
;		    Client_AX = 2
;
;   EXIT:	    Carry clear in Client_Flags
;			Client_DX = CS
;			Client_AX = IP
;		    Carry set in Client_Flags
;			no valid CS:IP available - INT 2 not from this device
;
;   USES:
;
;==============================================================================
BeginProc WinDebug_API_Get_Async_CSIP

	Assert_VM_Handle ebx
	add	ebx, [WinDebug_CB_Offset]
	mov	eax, [ebx]		    ; get saved CS:IP
	or	eax, eax		    ;Q: one saved?
	jz	SHORT GAI_none		    ;	N:
	mov	[ebp.Client_AX], ax
	shr	eax, 16
	mov	[ebp.Client_DX], ax
	and	[ebp.Client_Flags], NOT CF_Mask
	ret

GAI_none:
	or	[ebp.Client_Flags], CF_Mask
	ret

EndProc WinDebug_API_Get_Async_CSIP


VxD_CODE_ENDS


	END
