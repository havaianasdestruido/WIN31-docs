PAGE 58,132
;******************************************************************************
TITLE VMPOLL.ASM - Idle keyboard polling detection
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	VMPOLL.ASM - Idle keyboard polling detection
;
;   Version:	3.00
;
;   Date:	20-Jun-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   10-Jan-1988 RAL Rewrite to use installable hooked software interrupts
;   20-Jun-1988 RAL Moved software int stuff from VMM\VMSOFT.ASM
;   09-Sep-1988 RAL Changes default drive/directory on exec
;   12-Sep-1988 RAL Added VMCtl_Not_Executeable
;   30-Nov-1988 ARR Split from VMCTRL
;   03-Mar-1989 RAL Version 3.0 (a bit smarter)
;   05-Mar-1989 RAL Watch for display updates while VM is "idle"
;   10-Apr-1989 RAL Remove useless chatter
;   12-Sep-1989 RAL DOS IOCTL poll of std input does not turn off detection
;   14-Dec-1989 RAL Hook Int 14h and 17h to reset idle state
;
;==============================================================================
;
;   This VxD relys on Int 16h frequency to determine if a VM is idle.  It
;   issues as many Int 16h calls as possible during a specified period of
;   time during initialization.  It then computes 75% of the count as a
;   base line.	Any VM that issues more than the base line number of Int 16h
;   calls is assumed to be idle.
;
;------------------------------------------------------------------------------

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE dosmgr.Inc
	INCLUDE VDD.Inc
	INCLUDE Int2FAPI.Inc
	INCLUDE Bambi.Inc
	.LIST

	Create_VMPoll_Service_Table EQU TRUE

	INCLUDE VMPoll.Inc

;******************************************************************************
;		    D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device VMPOLL, 3, 0Ah, VMPoll_Sys_Control, VMPoll_Device_ID, \
		       VMPoll_Init_Order


;******************************************************************************
;				   D A T A
;******************************************************************************

VxD_DATA_SEG

VMPoll_SmartDrv_Ptr	dd	0		; 0 indicates no smartdrv

Real_Release_Time_Slice dd	?		; Pointer to service address
Idle_Base_Count 	dd	0		; # Int 16h's to be idle
VP_CB_Offset		dd	?		; Control block offset
Global_Enable_State	db	NOT 0		; Default state for all VMs

VxD_DATA_ENDS


;******************************************************************************
;			     S T R U C T U R E S
;******************************************************************************

;
;   Per-VM control block data structure
;

VP_Control_Blk_Struc	STRUC

VP_CB_Poll_Proc 	dd	?
VP_CB_Poll_Count	dd	0
VP_CB_Poll_Last_Time	dd	0
VP_CB_Last_Vid_Update	dd	0
VP_CB_Flags		dd	0

VP_Control_Blk_Struc	ENDS


;******************************************************************************
;			       E Q U A T E S
;******************************************************************************

IDLE_SAMPLE_TIME	EQU	35		; 35ms idle poll time

;
;   Flags for control block flag field
;
VPF_Release_From_Me	EQU	00000001b
VPF_Release_From_Me_Bit EQU	0


;******************************************************************************
;			     I N I T   C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   VMPoll_Device_Init
;
;   DESCRIPTION:
;	Establish polling base line by calling DOS repeatedly.	Also hook
;	interrupts necessary to prevent incorrect detection of idleness.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMPoll_Device_Init

	Assert_Cur_VM_Handle ebx

;
;   Allocate a portion of each VM's control block
;
	VMMcall _Allocate_Device_CB_Area, <<SIZE VP_Control_Blk_Struc>, 0>
	test	eax, eax
	jnz	SHORT VP_CB_OK
	Debug_Out "VMPoll ERROR:  Could not control block data area space"
	VMMcall Fatal_Memory_Error

;
;   Initialize the state of the system VM
;
VP_CB_OK:
	mov	[VP_CB_Offset], eax
	mov	[ebx+eax.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_No_Idle_Detection

;
;    Hook the Release_Time_Slice service.  If any other device releases the
;    current VM's time-slice then idle detection will be temporarily disabled.
;
	mov	eax, Release_Time_Slice
	mov	esi, OFFSET32 @VMPoll_Release_TS_Hook
	VMMcall Hook_Device_Service
	mov	[Real_Release_Time_Slice], esi

;
;   Establish a base line for Int 16h polling by executing DOS calls in the VM
;
	VMMcall Begin_Nest_Exec

;
;   Let any pending hardware interrupts get processed before we establish
;   the polling baseline.
;
	VMMcall Enable_VM_Ints
	mov	ecx, 3
VMPoll_DI_Service_VM_Event_Loop:
	VMMcall Resume_Exec
	loopd	VMPoll_DI_Service_VM_Event_Loop

;
;   Wait until the time rolls over 1ms
;
	VMMcall Get_System_Time
	mov	ecx, eax
VP_EPB_Wait_Rollover:
	VMMcall Get_System_Time
	cmp	ecx, eax
	je	VP_EPB_Wait_Rollover

;
;   Call DOS a bunch 'o times to get the base line for Int 16h polling.
;
	mov	ecx, eax			; ECX = Starting time

VP_EPB_Sample_Loop:
	mov	[ebp.Client_AH], 6
	mov	[ebp.Client_DL], 0FFh
	mov	eax, 21h
	VMMcall Exec_Int
	inc	[Idle_Base_Count]

	VMMcall Get_System_Time
	sub	eax, ecx
	cmp	eax, IDLE_SAMPLE_TIME		; Q: Has the sample time elapsed
	jb	VP_EPB_Sample_Loop		;    N: Keep polling
						;    Y: Have base line
	VMMcall End_Nest_Exec

;
;   Set the idle base to 75% of the number of DOS calls we were able to make.
;
	mov	eax, [Idle_Base_Count]
	lea	eax, [eax][eax*2][1]		; EAX = EAX * 3 + 1 (Round up)
	shr	eax, 2				; EAX = EAX * 3 / 4
	mov	[Idle_Base_Count], eax

;
;   Polling detection software interrupts
;
	mov	eax, 16h
	mov	esi, OFFSET32 VMPoll_Int_16
	VMMcall Hook_V86_Int_Chain

	mov	eax, 9
	mov	esi, OFFSET32 VMPoll_Reset_Polling_State
	VMMcall Hook_V86_Int_Chain

	mov	eax, 10h
	mov	esi, OFFSET32 VMPoll_Reset_Polling_State
	VMMcall Hook_V86_Int_Chain

	mov	eax, 21h
	mov	esi, OFFSET32 VMPoll_Int_21
	VMMcall Hook_V86_Int_Chain

	mov	eax, 14h
	mov	esi, OFFSET32 VMPoll_Int_14
	VMMcall Hook_V86_Int_Chain

	mov	eax, 17h
	mov	esi, OFFSET32 VMPoll_Int_17
	VMMcall Hook_V86_Int_Chain

	mov	esi, OFFSET32 VMPoll_System_Idle
	VMMcall Call_When_Idle


;
;   Now tell smartdrv that it should wait for idle signals so it won't flush
;   on Int 28h's.
;
	Push_Client_State
	VMMcall Begin_Nest_V86_Exec
	mov	[ebp.Client_AX], (W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.Client_BX], PageFile_Device_ID
	mov	[ebp.Client_CX], 0
	mov	eax, W386_API_Int
	VMMcall Exec_Int
	movzx	ecx, [ebp.Client_AX]
	movzx	eax, [ebp.Client_ES]
	movzx	edi, [ebp.Client_DI]
	shl	eax, 4
	add	eax, edi
	VMMcall End_Nest_Exec
	Pop_Client_State
	test	ecx, ecx
	jnz	SHORT VMPoll_DI_Exit

;
;   SmartDrv responded.  Pointer to structure is in EAX.
;
;   Check for a valid, new version of SmartDrv by looking for a non-zero
;   low byte of the delayed-write size.  If it is non-zero the it's an old
;   version of SmartDrv that we don't support.
;
	cmp	BYTE PTR [eax.max_delayed_write_size], 0
	jnz	SHORT VMPoll_DI_Exit

	mov	[VMPoll_SmartDrv_Ptr], eax
	or	[eax.enhanced_mode_flags], ENHANCED_MODE_WIN

VMPoll_DI_Exit:
	clc
	ret

EndProc VMPoll_Device_Init

VxD_ICODE_ENDS


;******************************************************************************
;				    C O D E
;******************************************************************************

VxD_CODE_SEG

BeginDoc
;******************************************************************************
;
;   VMPoll_Get_Version
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	AH = Major version number
;	AL = Minor version number
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc VMPoll_Get_Version, Service

	mov	eax, 30Ah
	clc
	ret

EndProc VMPoll_Get_Version


BeginDoc
;******************************************************************************
;
;   VMPoll_Enable_Disable
;
;   DESCRIPTION:
;
;   ENTRY:
;	 AL = 0 to disable, !=0 to enable
;	EBX = VM handle or 0 to globally enable or disable
;
;   EXIT:
;
;   USES:
;
;==============================================================================
EndDoc

BeginProc VMPoll_Enable_Disable, Service

	test	ebx, ebx
	jnz	SHORT VMPoll_ED_This_VM

	mov	[Global_Enable_State], al
	VMMcall Get_Sys_VM_Handle
VMPoll_ED_Loop:
	call	VMPoll_ED_This_VM
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Sys_VM_Handle
	jne	VMPoll_ED_Loop

	xor	ebx, ebx			; Restore caller's EBX! (0)
	ret

EndProc VMPoll_Enable_Disable


;******************************************************************************
;
;   VMPoll_ED_This_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	 AL = 0 to disable, !=0 to enable
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMPoll_ED_This_VM

	Assert_VM_Handle ebx

	push	ebx
	push	eax
	VMMcall Get_VM_Exec_Time
	add	ebx, [VP_CB_Offset]
	mov	[ebx.VP_CB_Poll_Last_Time], eax
	mov	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Detect_Idle
	mov	[ebx.VP_CB_Poll_Count], 0
	pop	eax
	test	al, al
	jnz	SHORT VMPOLL_ED_Exit
	mov	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_No_Idle_Detection
VMPoll_ED_Exit:
	pop	ebx
	ret

EndProc VMPoll_ED_This_VM




;******************************************************************************
;
;   VMPoll_Sys_Control
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Control equate
;	Other registers parameters depending upon type of control call.
;
;   EXIT:
;	Carry clear indicates success
;
;   USES:
;	Can use any register and flags
;
;==============================================================================

BeginProc VMPoll_Sys_Control

	Control_Dispatch Device_Init, VMPoll_Device_Init
	Control_Dispatch Create_VM, <SHORT VMPoll_Create_VM>
	Control_Dispatch System_Exit, <DEBFAR VMPoll_System_Exit>
IFDEF DEBUG
	Control_Dispatch Debug_Query, VMPoll_Dump_Debug_Info
ENDIF

	clc
	ret

EndProc VMPoll_Sys_Control


;******************************************************************************
;
;   VMPoll_Create_VM
;
;   DESCRIPTION:
;	Init the dispatch function
;
;   ENTRY:
;	EBX is VM Handle being created
;
;   EXIT:
;	Carry flag clear to indicate success
;
;   USES:
;	EBX, Flags
;
;==============================================================================

BeginProc VMPoll_Create_VM

	add	ebx, [VP_CB_Offset]
	mov	esi, OFFSET32 VMPoll_I16_Detect_Idle
	cmp	[Global_Enable_State], 0
	jne	SHORT VMPoll_CV_Set_Proc
	mov	esi, OFFSET32 VMPoll_I16_No_Idle_Detection
VMPoll_CV_Set_Proc:
	mov	[ebx.VP_CB_Poll_Proc], esi
	clc
	ret

EndProc VMPoll_Create_VM


;******************************************************************************
;
;   VMPoll_System_Exit
;
;   DESCRIPTION:
;	Un-set the flag in smartdrv so that it will flush on Int 28h's
;
;   ENTRY:
;	EBX = System VM handle
;
;   EXIT:
;	Carry clear (always works)
;
;   USES:
;	ECX
;
;==============================================================================

BeginProc VMPoll_System_Exit

	mov	ecx, [VMPoll_SmartDrv_Ptr]
	jecxz	VMPoll_SE_Exit
	and	[ecx.enhanced_mode_flags], NOT ENHANCED_MODE_WIN

VMPoll_SE_Exit:
	clc
	ret

EndProc VMPoll_System_Exit



;******************************************************************************
;
;   VMPoll_Int_16
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	Carry always set to indicate that interrupt should be reflected to
;	next handler in chain.
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc VMPoll_Int_16, High_Freq

	mov	esi, [VP_CB_Offset]
	add	esi, ebx
	jmp	[esi.VP_CB_Poll_Proc]

;------------------------------------------------------------------------------

;
;   We have just detected that the VM is idle.	Set the new state and hook
;   the Int 16h iret.
;
VMPoll_I16_Set_Idle:
	mov	[esi.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Is_Idle

;
;   This code is executed when we have determined that the VM is actually
;   idle.  It just hooks the "back-end" of the Int 16h and returns with
;   carry set.
;
PUBLIC VMPoll_I16_Is_Idle
VMPoll_I16_Is_Idle:
	mov	eax, [ebp.Client_EAX]		; Get AH function value
	and	ah, NOT 10h
	cmp	ah, 1
	jne	SHORT VMPOLL_I16_Dont_Hook
	mov	esi, OFFSET32 VMPoll_I16_Iret	; Call this procedure
	xor	eax, eax			; No time-out
	VMMcall Call_When_VM_Returns
VMPOLL_I16_Dont_Hook:
	stc
	ret

;
;   This entry point is called when we have "half way" determined that the
;   VM is idle.  It executes the same code as the first half of the idle
;   detection except that this lable is unique (used as state info).
;
PUBLIC VMPoll_I16_Idle_Phase_2
VMPoll_I16_Idle_Phase_2:
	nop					; NOP to make labels unique!
						; DON'T REMOVE IT!

;
;   Increment the poll count for the current VM.  If it is incremneted to
;   the base value then do other things, otherwise just reflect the Int 16h.
;
PUBLIC VMPoll_I16_Detect_Idle
VMPoll_I16_Detect_Idle:
	mov	edx, [esi.VP_CB_Poll_Count]	; EDX = Old count
	inc	edx				; One more Int 16h
	mov	[esi.VP_CB_Poll_Count], edx	; Set new value
	cmp	edx, [Idle_Base_Count]		; Q: Over base count?
	jb	SHORT VMPoll_I16_Exit		;    N: Do nothing
	mov	[esi.VP_CB_Poll_Count], 0	;    Y: Reset count and see if
						;	this sucker is idle

;
;   We've seen enough Int 16h's to detect idleness.  Now we need to see how
;   long it took to get all those Int 16h's.  If it is less than or equal to the
;   idle sample time then we have detected idleness, otherwise we'll reset the
;   polling state and start over.
;
	VMMcall Get_VM_Exec_Time		; EAX = VM's current exec time
	mov	edx, eax
	xchg	eax, [esi.VP_CB_Poll_Last_Time] ; Set new time/Get old time
	sub	edx, eax			; EDX = Elapsed time
	cmp	edx, IDLE_SAMPLE_TIME		; Q: Has too much time elapsed?
	ja	SHORT VMPoll_I16_Back_To_Phase_1;    Y: Not Idle!
						;    N: It looks idle
;
;   We got enough Int 16h's in a short time to indicate that the VM is idle.
;   Now determine if we are in phase one or phase two of idle detection.
;   If we were in phase two then we have detected idleness as long as the
;   display has not been updated.  Otherwise, we switch from phase 1 to phase
;   2.
;
	cmp	[esi.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Idle_Phase_2
	je	SHORT VMPoll_I16_Test_Phase_2

;
;   Switch from phase 1 to phase 2.  We need to get the current display update
;   time so we can compare it at the end of phase 2.
;
	VxDcall VDD_Get_ModTime 		; Get the last time the VM's
	mov	[esi.VP_CB_Last_Vid_Update], eax; display updated & set phase 2
	mov	[esi.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Idle_Phase_2
	jmp	SHORT VMPoll_I16_Exit

;
;   We've detected the idle cycle TWICE.  Now see if the video has been
;   updated since we last looked at it.
;
VMPoll_I16_Test_Phase_2:
	VxDcall VDD_Get_ModTime 		; EAX = Last display update time
	cmp	[esi.VP_CB_Last_Vid_Update],eax ; Q: Has it changed?
	je	SHORT VMPoll_I16_Set_Idle	;    N: This sucker is idle!

;
;   We are not idle (count too low or display updated).  Start the whole
;   thing over again.  Note that the poll count has already been set to 0
;   at this point.
;
VMPoll_I16_Back_To_Phase_1:
	mov	[esi.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Detect_Idle

;
;   Set carry to indicate that Int 16h should be reflected to next handler
;   and return.
;
VMPoll_I16_Exit:
PUBLIC VMPoll_I16_No_Idle_Detection
VMPoll_I16_No_Idle_Detection:
	stc					; Reflect to next Int 16 handler
	ret

EndProc VMPoll_Int_16


;******************************************************************************
;
;   VMPoll_I16_Iret
;
;   DESCRIPTION:
;	This procedure is called when a Int 16h returns.  Note that this
;	device will only hook the back end of Int 16h's when it has detected
;	that the VM is idle.  If the Int 16h returns a status that a key
;	is ready or the display has been updated then the idle state will
;	be reset.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	ESI, EAX, ECX, Flags
;
;==============================================================================

BeginProc VMPoll_I16_Iret

	mov	esi, [VP_CB_Offset]
	add	esi, ebx			; ESI -> Per VM data

	test	[ebp.Client_Flags], ZF_Mask	; Q: Key ready?
	jz	SHORT I16R_Not_Idle		;    Y: Reset idle state

	VxDcall VDD_Get_ModTime
	cmp	[esi.VP_CB_Last_Vid_Update], eax
	jne	SHORT I16R_Not_Idle

	or	[esi.VP_CB_Flags], VPF_Release_From_Me
	VMMcall Release_Time_Slice
	and	[esi.VP_CB_Flags], NOT VPF_Release_From_Me
	ret

;
;   A key is ready or the display has been updated.  Reset idle state.
;
I16R_Not_Idle:
	cmp	[esi.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_No_Idle_Detection
	je	SHORT I16R_Exit
	mov	[esi.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Detect_Idle
	mov	[esi.VP_CB_Poll_Count], 0
I16R_Exit:
	ret

EndProc VMPoll_I16_Iret


BeginDoc
;******************************************************************************
;
;   VMPoll_Reset_Detection
;
;   DESCRIPTION:
;	This service can be called by other VxDs to temporarily disable
;	VMPoll's idle detection for a specified VM.  This can be used, for
;	example, by the Virtual COM Device to prevent terminal programs from
;	being detected as idle while they do file transfers.
;
;   ENTRY:
;	EBX = VM handle that should not be considered idle
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VMPoll_Reset_Detection, Service, High_Freq

	call	VMPoll_Reset_Polling_State
	sub	ebx, [VP_CB_Offset]
	ret

EndProc VMPoll_Reset_Detection


;******************************************************************************
;
;   VMPoll_Reset_Polling_State
;
;   DESCRIPTION:
;	This procedure is called every time an Int 9h (keyboard hardware
;	interrupt) or Int 10h (display I/O BIOS service) is executed in a VM.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP DOES NOT HAVE TO BE -> Client register structure
;
;   EXIT:
;	EBX = VM handle passed in + VP_CB_Offset
;	Carry always set to indicate that interrupt should be reflected to
;	next handler in chain.
;
;   USES:
;	EBX, Flags
;
;==============================================================================


BeginProc VMPoll_Reset_Polling_State, High_Freq

	add	ebx, [VP_CB_Offset]
	cmp	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_No_Idle_Detection
	je	SHORT VP_KHI_Exit

	mov	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Detect_Idle
	mov	[ebx.VP_CB_Poll_Count], 0

VP_KHI_Exit:
	stc
	ret

EndProc VMPoll_Reset_Polling_State


;******************************************************************************
;
;   VMPoll_Int_21
;
;   DESCRIPTION:
;	If any DOS call is executed by a VM other than a keyboard poll call
;	then the idle state is reset.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	Carry set to indicate that interrupt should be reflected to next
;	handler in chain.
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc VMPoll_Int_21, High_Freq

	add	ebx, [VP_CB_Offset]
	cmp	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_No_Idle_Detection
	je	SHORT VMPoll_I21_Reflect
	mov	eax, [ebp.Client_EAX]
	cmp	ah, 0Bh
	jbe	SHORT VMPoll_I21_Check_Poll
	cmp	ax, 4406h
	je	SHORT VMPoll_I21_IOCTL_Poll
VMPoll_I21_Not_Idle:
	mov	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Detect_Idle
	mov	[ebx.VP_CB_Poll_Count], 0
VMPoll_I21_Reflect:
	stc
	ret

VMPoll_I21_Check_Poll:
	je	VMPoll_I21_Reflect
	cmp	ah, 6
	jne	VMPoll_I21_Not_Idle
	cmp	[ebp.Client_DL], 0FFh
	jne	VMPoll_I21_Not_Idle
	jmp	VMPoll_I21_Reflect

VMPoll_I21_IOCTL_Poll:
	cmp	[ebp.Client_BX], 0		; Q: STD Input?
	jne	VMPoll_I21_Not_Idle		;    N: Not idle
	jmp	VMPoll_I21_Reflect

EndProc VMPoll_Int_21


;******************************************************************************
;
;   VMPoll_Int_14
;
;   DESCRIPTION:
;	Int 14h is the BIOS COM interface.  If a non-polling COM port
;	call is made then the VM's idle state will be reset.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client registers
;
;   EXIT:
;	Carry set to indicate that interrupt should be reflected to next
;	handler in chain.
;
;   USES:
;	EBX, Flags
;
;==============================================================================

BeginProc VMPoll_Int_14, High_Freq

	add	ebx, [VP_CB_Offset]
	cmp	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_No_Idle_Detection
	je	SHORT VMPoll_I14_Reflect
	cmp	[ebp.Client_AH], 03h		; Q: Is this a "Get status"
	je	SHORT VMPoll_I14_Reflect	;    Y: Don't reset state
						;    N: Not idle
	mov	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Detect_Idle
	mov	[ebx.VP_CB_Poll_Count], 0
VMPoll_I14_Reflect:
	stc
	ret

EndProc VMPoll_Int_14


;******************************************************************************
;
;   VMPoll_Int_17
;
;   DESCRIPTION:
;	Int 17h is the BIOS printer interface.	If a non-polling printer
;	call is made then the VM's idle state will be reset.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client registers
;
;   EXIT:
;	Carry set to indicate that interrupt should be reflected to next
;	handler in chain.
;
;   USES:
;	EBX, Flags
;
;==============================================================================

BeginProc VMPoll_Int_17, High_Freq

	add	ebx, [VP_CB_Offset]
	cmp	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_No_Idle_Detection
	je	SHORT VMPoll_I17_Reflect
	cmp	[ebp.Client_AH], 02h		; Q: Is this a "Get status"
	je	SHORT VMPoll_I17_Reflect	;    Y: Don't reset state
						;    N: Not idle
	mov	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Detect_Idle
	mov	[ebx.VP_CB_Poll_Count], 0
VMPoll_I17_Reflect:
	stc
	ret

EndProc VMPoll_Int_17


;******************************************************************************
;
;   VMPoll_Release_TS_Hook
;
;   DESCRIPTION:
;	This procedure is a hook on the Release_Time_Slice service.  Whenever
;	a device calls Release_Time_Slice for a VM, the VMPoll device resets
;	to a "not idle" state since the program is signaling that it is idle
;	without the need for this device to guess about the program's state.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VMPoll_Release_TS_Hook, High_Freq, Service

	push	ebx

	VMMcall Get_Cur_VM_Handle
	add	ebx, [VP_CB_Offset]
	test	[ebx.VP_CB_Flags], VPF_Release_From_Me
	jnz	SHORT VP_RTSH_Chain

	cmp	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_No_Idle_Detection
	je	SHORT VP_RTSH_Chain

	mov	[ebx.VP_CB_Poll_Proc], OFFSET32 VMPoll_I16_Detect_Idle
	mov	[ebx.VP_CB_Poll_Count], 0

VP_RTSH_Chain:
	pop	ebx
	CallRet [Real_Release_Time_Slice]

EndProc VMPoll_Release_TS_Hook


;******************************************************************************
;
;   VMPoll_System_Idle
;
;   DESCRIPTION:
;	Called by the time-slicer when the entire system is idle.  This
;	procedure shoves an Int 2Fh into virtual mode so that TSRs can do
;	idle time things (SmartDrv does lazy writes for example).
;
;   ENTRY:
;	EBX = System VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	Carry clear if idle call "eaten"
;	Carry set if idle call to be passed to next VxD
;
;   USES:
;
;==============================================================================

BeginProc VMPoll_System_Idle

	Push_Client_State
	VMMcall Begin_Nest_V86_Exec
	mov	[ebp.Client_AX], (W386_Int_Multiplex * 100h) + W386_Device_Broadcast
	mov	[ebp.Client_BX], VMPoll_Device_ID
	mov	[ebp.Client_CX], VMPoll_Call_Out_Sys_Idle
	mov	eax, W386_API_Int
	VMMcall Exec_Int
	movzx	ecx, [ebp.Client_AX]
	VMMcall End_Nest_Exec
	Pop_Client_State
	jecxz	VMPoll_SI_Eat_Idle_Call

	stc					; Pass it on
	ret

VMPoll_SI_Eat_Idle_Call:
	clc					; Eat idle call
	ret

EndProc VMPoll_System_Idle



;******************************************************************************
;			 D E B U G G I N G   O N L Y
;******************************************************************************


IFDEF DEBUG

;******************************************************************************
;
;   VMPoll_Dump_Debug_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMPoll_Dump_Debug_Info

	pushad

	mov	eax, [Idle_Base_Count]
	Trace_Out "Idle base count = #EAX"
	mov	edi, [VP_CB_Offset]
	Trace_Out "CB offset       = #EDI"
	Trace_Out " "

	VMMcall Get_Cur_VM_Handle

Dump_Next_Screen:
	mov	ecx, 3
Dump_Next_VM:
	call	VMPoll_Dump_VM
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT VMPoll_DDI_Exit
	loopd	Dump_Next_VM
	Trace_Out "[ESC] to exit, any other key for next screen: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jnz	Dump_Next_Screen

VMPoll_DDI_Exit:
	popad
	clc
	ret


EndProc VMPoll_Dump_Debug_Info


;******************************************************************************
;
;   VMPoll_Dump_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMPoll_Dump_VM

	mov	eax, [ebx+edi.VP_CB_Poll_Proc]
	Trace_Out "VM #EBX idle proc = ?EAX"
	Dump_Struc_Head
	Dump_Struc ebx+edi, VP_CB_Poll_Proc
	Dump_Struc ebx+edi, VP_CB_Poll_Count
	Dump_Struc ebx+edi, VP_CB_Poll_Last_Time
	Trace_Out " "
	ret

EndProc VMPoll_Dump_VM

ENDIF

VxD_CODE_ENDS


	END
