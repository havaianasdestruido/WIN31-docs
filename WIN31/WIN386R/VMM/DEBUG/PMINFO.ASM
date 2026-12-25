PAGE 58,132
;******************************************************************************
TITLE PMINFO.ASM - Dumps information on current PM status
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	VMINFO.ASM -
;
;   Version:	1.00
;
;   Date:	05-Aug-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   05-Aug-1988 RAP
;
;==============================================================================


	.386p

;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSys.Inc



IFDEF DEBUG	; THIS ENTIRE FILE IS DEBUGGING ONLY CODE

VMM_DATA_SEG
EXTRN	System_Time:DWORD
EXTRN	Call_Log_On:BYTE
EXTRN	Device_List_Head:DWORD
VMM_DATA_ENDS

VMM_CODE_SEG

EXTRN Time_Slice_Debug_Info:NEAR
EXTRN Debug_Dump_Profile:NEAR
EXTRN Reset_DL_Profile:NEAR
EXTRN IO_Debug_Info:NEAR
EXTRN IO_Debug_Reset_Counts:NEAR
EXTRN Dump_V86_Int_Info:NEAR
EXTRN Dump_PM_Int_Info:NEAR
EXTRN Reset_Sim_Int_Profile:NEAR
EXTRN Dump_Events:NEAR
EXTRN Dump_V86_BP_Info:NEAR
EXTRN Dump_PM_BP_Info:NEAR
EXTRN Debug_Dump_Int_Profile:NEAR
EXTRN Reset_Int_Profile:NEAR
EXTRN Dump_GP_Fault_Profile:NEAR
EXTRN Reset_GP_Profile:NEAR
EXTRN Debug_PLog_Exec_Priority:NEAR
EXTRN Verbose_Device_Call_Trace:NEAR
EXTRN Reset_PLog_Exec_Priority:NEAR
EXTRN Dump_Fault_Int_Info:NEAR

;******************************************************************************
;
;   VMM_Debug_Menu
;
;   DESCRIPTION:
;	This procedure displays a menu of debugging options that the user can
;	select from.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

VMM_DATA_SEG

Debug_Menu LABEL DWORD
	dd	OFFSET32 Menu_Time_Str,    OFFSET32 Debug_Print_Time
	dd	OFFSET32 TS_Info_Str,	   OFFSET32 Time_Slice_Debug_Info
	dd	OFFSET32 Profile_Str,	   OFFSET32 Debug_Dump_Profile
	dd	OFFSET32 Reset_Pro_Str,    OFFSET32 Reset_DL_Profile
	dd	OFFSET32 IO_Str,	   OFFSET32 IO_Debug_Info
	dd	OFFSET32 IO_Reset_Str,	   OFFSET32 IO_Debug_Reset_Counts
	dd	OFFSET32 Call_Log_Str,	   OFFSET32 Toggle_Call_Log
	dd	OFFSET32 V86_Int_Info_Str, OFFSET32 Dump_V86_Int_Info
	dd	OFFSET32 PM_Int_Info_Str,  OFFSET32 Dump_PM_Int_Info
	dd	OFFSET32 Sim_Int_Reset_Str,OFFSET32 Reset_Sim_Int_Profile
	dd	OFFSET32 Event_Info_Str,   OFFSET32 Dump_Events
	dd	OFFSET32 Device_List_Str,  OFFSET32 Display_Device_List
	dd	OFFSET32 V86_BP_Str,	   OFFSET32 Dump_V86_BP_Info
	dd	OFFSET32 PM_BP_Str,	   OFFSET32 Dump_PM_BP_Info
	dd	OFFSET32 Int_Pro_Str,	   OFFSET32 Debug_Dump_Int_Profile
	dd	OFFSET32 Int_Pro_Reset_Str,OFFSET32 Reset_Int_Profile
	dd	OFFSET32 GP_Pro_Str,	   OFFSET32 Dump_GP_Fault_Profile
	dd	OFFSET32 GP_Pro_Reset_Str, OFFSET32 Reset_GP_Profile
	dd	OFFSET32 Dump_EP_Info_Str, OFFSET32 Debug_PLog_Exec_Priority
	dd	OFFSET32 Reset_EP_Info_Str,OFFSET32 Reset_PLog_Exec_Priority
	dd	OFFSET32 Verb_Dev_Trc_Str, OFFSET32 Verbose_Device_Call_Trace
	dd	OFFSET32 Fault_Info_Str,   OFFSET32 Dump_Fault_Int_Info
	dd	0

Menu_Time_Str	    db "System time", 0
TS_Info_Str	    db "Time-slice information/profile", 0
Profile_Str	    db "Dyna-link service profile information", 0
Reset_Pro_Str	    db "Reset dyna-link profile counts", 0
IO_Str		    db "I/O port trap information", 0
IO_Reset_Str	    db "Reset I/O profile counts", 0
Call_Log_Str	    db "Turn procedure call trace logging "
Call_Log_Toggle_Str db "on  ", 0
V86_Int_Info_Str    db "V86 interrupt hook information", 0
PM_Int_Info_Str     db "PM interrupt hook information", 0
Sim_Int_Reset_Str   db "Reset PM and V86 interrupt profile counts", 0
Event_Info_Str	    db "Display event lists", 0
Device_List_Str     db "Display device list", 0
V86_BP_Str	    db "Display V86 break points", 0
PM_BP_Str	    db "Display PM break points", 0
Int_Pro_Str	    db "Display interrupt profile", 0
Int_Pro_Reset_Str   db "Reset interrupt profile counts", 0
GP_Pro_Str	    db "Display GP fault profile", 0
GP_Pro_Reset_Str    db "Reset GP fault profile counts", 0
Dump_EP_Info_Str    db "Toggle Adjust_Exec_Priority Log AND DISPLAY", 0
Reset_EP_Info_str   db "Reset Adjust_Exec_Priority Log info", 0
Verb_Dev_Trc_Str    db "Toggle verbose device call trace", 0
Fault_Info_Str	    db "Fault Hook information",0

VMM_DATA_ENDS

BeginProc VMM_Debug_Menu, PUBLIC

	pushad

VMM_DM_Show_Again:
	Trace_Out " "
	Trace_Out " "
	Trace_Out "        V M M   D E B U G   I N F O R M A T I O N A L   S E R V I C E S"
	xor	ecx, ecx
VMM_DM_Show_Menu:
	mov	esi, Debug_Menu[ecx*8]
	test	esi, esi			; Q: End of menu?
	jz	SHORT VMM_DM_Get_Choice 	;    Y: Get user's input

	mov	al, "["
	VMMcall Out_Debug_Chr
	mov	al, cl
	add	al, "A"
	VMMcall Out_Debug_Chr
	Trace_Out "]  ", No_EOL

	VMMCall Out_Debug_String		; Print string ESI points to

	mov	al, 13
	VMMcall Out_Debug_Chr
	mov	al, 10
	VMMcall Out_Debug_Chr

	inc	ecx
	jmp	VMM_DM_Show_Menu

VMM_DM_Get_Choice:
	Trace_Out "Enter selection or [ESC] to exit: ", NO_EOL
	VMMcall In_Debug_Chr
	jz	SHORT VMM_DM_Exit
	and	al, NOT ("A" xor "a")		; Force upper case
	VMMcall Out_Debug_Chr
	sub	al, "A"
	jl	VMM_DM_Show_Again
	cmp	al, cl
	jg	VMM_DM_Show_Again
	movzx	eax, al
	Trace_Out " "
	Trace_Out " "

	mov	esi, Debug_Menu[eax*8]
	push	eax
	VMMCall Out_Debug_String		; Print string ESI points to
	pop	eax

	Trace_Out ":"
	Trace_Out " "

	pushad
	call	Debug_Menu[4][eax*8]
	popad

VMM_DM_Exit:
	Trace_Out " "
	popad
	ret

EndProc VMM_Debug_Menu


;******************************************************************************
;
;   Toggle_Call_Log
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

BeginProc Toggle_Call_Log

	pushad

	xor	[Call_Log_On], 0FFh
	jnz	SHORT TCL_Off
	mov	DWORD PTR [Call_Log_Toggle_Str], "  no"
	jmp	SHORT TCL_Exit

TCL_Off:
	mov	DWORD PTR [Call_Log_Toggle_Str], " ffo"
TCL_Exit:
	popad
	ret

EndProc Toggle_Call_Log



;******************************************************************************
;
;   Debug_Confirm
;
;   DESCRIPTION:
;	Waits for user to type "Y" or "N" and prints the string "YES" or "NO"
;	on the debug terminal.
;
;   ENTRY:
;	None
;
;   EXIT:
;	If carry flag set then user answered "NO" or hit [ESC] else "YES"
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Debug_Confirm

	push	eax
	VMMcall In_Debug_Chr
	and	al, not ("y"-"Y")
	cmp	al, "Y"
	pop	eax
	jne	SHORT DC_No

	Trace_Out "Yes"
	clc
	ret

DC_No:
	Trace_Out "No"
	stc
	ret

EndProc Debug_Confirm


;******************************************************************************
;
;   Dump_PM_Frame
;
;   DESCRIPTION:    dump the registers from the stack frame in the Deb386 format
;
;   ENTRY:	    ebp points to protected mode client frame
;		    i.e.
;
;			    ...     (saved registers)
;			    esi
;		    ebp ->  edi
;			     ds
;			     es
;			     fs
;			     gs
;
;		    this is the stack frame pushed by PMode_Fault
;
;   EXIT:	    nothing
;
;   USES:	    nothing
;
;==============================================================================

BeginProc Dump_PM_Frame, PUBLIC

	pushad
	pushfd
	cli

	Trace_Out "Client Frame:"
	mov	eax, [ebp.Client_EAX]
	mov	bx, [ebp.Client_CS]
	mov	ecx, [ebp.Client_EIP]
	mov	dx, [ebp+PClient_FS]
	Trace_Out "AX=#eax  CS=#bx  IP=#ecx  FS=#dx"
	mov	eax, [ebp.Client_EBX]
	mov	bx, ss
	mov	ecx, [ebp.Client_ESP]
	mov	dx, [ebp+PClient_GS]
	Trace_Out "BX=#eax  SS=#bx  SP=#ecx  GS=#dx"
	mov	eax, [ebp.Client_ECX]
	mov	bx, [ebp+PClient_DS]
	mov	ecx, [ebp.Client_ESI]
	mov	edx, [ebp.Client_EBP]
	Trace_Out "CX=#eax  DS=#bx  SI=#ecx  BP=#edx"
	mov	eax, [ebp.Client_EDX]
	mov	bx, [ebp+PClient_ES]
	mov	ecx, [ebp.Client_EDI]
	mov	edx, [ebp.Client_EFlags]
	Trace_Out "DX=#eax  ES=#bx  DI=#ecx  FL=#edx"

	popfd
	popad
	ret

EndProc Dump_PM_Frame


;******************************************************************************
;
;   Debug_Convert_Hex_Binary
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

BeginProc Debug_Convert_Hex_Binary, Async_Service, NO_LOG

	pushad
	xor	ebx, ebx
	mov	ecx, 8
Shift_Loop:
	shr	eax, 1
	adc	ebx, 0
	ror	ebx, 4
	loopd	Shift_Loop
	mov	[esp.Pushad_EAX], ebx
	popad
	ret

EndProc Debug_Convert_Hex_Binary


;******************************************************************************
;
;   Debug_Convert_Hex_Decimal
;
;   DESCRIPTION:
;	This procedure will convert a binary value to a value that will
;	display in decimal if printed in HEX.  In other words, the value
;	1Fh will be converted to 31h.  This is useful for Trace_Outs that
;	need to display decimal values.
;
;   ENTRY:
;	EAX = Number to convert
;
;   EXIT:
;	EAX = Converted value
;
;   USES:
;
;==============================================================================

BeginProc Debug_Convert_Hex_Decimal, Async_Service, NO_LOG

	pushad
	xor	ebx, ebx
	mov	ecx, 8
	mov	esi, 10
Div_Loop:
	xor	edx, edx
	idiv	esi
	or	ebx, edx
	ror	ebx, 4
	loop	Div_Loop
	mov	[esp.Pushad_EAX], ebx
	popad
	ret

EndProc Debug_Convert_Hex_Decimal


;******************************************************************************
;
;   Format_Time
;
;   DESCRIPTION:
;
;   ENTRY:	    EAX is time to print
;
;   EXIT:	    EDX:AX is formated time so using these values in Trace_Out
;		    or Debug_Out will result in displaying the time in decimal
;
;		    i.e.   Trace_Out "Time #EDX.#AX"
;
;   USES:
;
;==============================================================================

BeginProc Format_Time, PUBLIC

	push	ecx
	xor	edx, edx
	mov	ecx, 1000
	idiv	ecx
	VMMcall Debug_Convert_Hex_Decimal
	xchg	eax, edx
	VMMcall Debug_Convert_Hex_Decimal
	shl	eax, 4
	pop	ecx
	ret

EndProc Format_Time

;******************************************************************************
;
;   Print_Time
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

BeginProc Debug_Print_Time, PUBLIC

	push	eax
	push	edx
	mov	eax, [System_Time]
	call	Format_Time
	Trace_Out "Time #EDX.#AX"
	pop	edx
	pop	eax
	ret

EndProc Debug_Print_Time


;******************************************************************************
;
;   Dump_PMode_Stack
;
;   DESCRIPTION:
;
;   ENTRY:
;	FS:EDI -> Debug structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Dump_PMode_Stack, PUBLIC

	pushad
	mov	edi, [ebp.Client_EDI]	; fs:edi points to debug break regs
	mov	dx, fs:[edi.Debug_SS]
	cmp	dx, VMM_DSEL
	je	SHORT DPMS_SS_OK
	Trace_Out "Caller's stack is not flat model.  Int not from VMM."
	jmp	SHORT DPMS_Exit

DPMS_SS_OK:
	mov	esi, fs:[edi.Debug_ESP]
DPMS_Next_Screen:
	mov	ecx, 20
	cld
DPMS_Next_Line:
	lodsd
	Trace_Out "#DX:#ESI = #EAX, ?EAX"
	loopd	DPMS_Next_Line
	VMMcall In_Debug_Chr
	jnz	DPMS_Next_Screen

DPMS_Exit:
	popad
	ret

EndProc Dump_PMode_Stack


;******************************************************************************
;
;   Display_Device_List
;
;   DESCRIPTION:    Dump the device list in the following form:
;
;	Name	  Ver	ID  InitOrd  Ref Data Services ServTabl   DDB
;	nnnnnnnn vv.vv iiii xxxxxxxx xxxxxxxx xxxxxxxx xxxxxxxx xxxxxxxx
;		 Control = nnnnnnnnnnnnn
;		 V86_API = nnnnnnnnnnnnn  @xxxxxxxx
;		 PM_API  = nnnnnnnnnnnnn  @xxxxxxxx
;
;   ENTRY:	    Nothing
;
;   EXIT:	    Nothing
;
;   USES:	    Nothing
;
;==============================================================================
BeginProc Display_Device_List

	pushad
	pushfd
	mov	edi, Device_List_Head
	jmp	show_hdr
dsp_dev:
	lea	esi, [edi.DDB_Name]
	mov	ecx, 8
	cld
dsp_name:
	lodsb
	VMMcall Out_Debug_Chr
	loop	dsp_name
	mov	ax, [edi.DDB_Req_Device_Number]
	mov	bl, [edi.DDB_Dev_Major_Version]
	mov	cl, [edi.DDB_Dev_Minor_Version]
	mov	esi, [edi.DDB_Init_Order]
	Trace_Out " #bl.#cl #ax #esi", +
	mov	eax, [edi.DDB_Service_Table_Ptr]
	mov	ebx, [edi.DDB_Service_Table_Size]
	mov	ecx, [edi.DDB_Reference_Data]
	Trace_Out " #ecx #ebx #eax #edi"
	inc	dl
	mov	eax, [edi.DDB_Control_Proc]
	Trace_Out "         Control = ?eax"
	inc	dl
	mov	eax, [edi.DDB_V86_API_Proc]
	or	eax, eax
	jz	short no_v86_api
	mov	ebx, [edi.DDB_V86_API_CSIP]
	Trace_Out "         V86_API = ?eax  @#ebx"
	inc	dl
no_v86_api:
	mov	eax, [edi.DDB_PM_API_Proc]
	or	eax, eax
	jz	short no_PM_api
	mov	ebx, [edi.DDB_PM_API_CSIP]
	Trace_Out "         PM_API  = ?eax  @#ebx"
	inc	dl
no_PM_api:
	mov	edi, [edi.DDB_Next]

	cmp	dl, 20
	jb	short not_a_page
	VMMcall In_Debug_Chr
	jz	SHORT dsp_dev_exit
	Trace_Out " "

show_hdr:
	Trace_Out "Name      Ver   ID  InitOrd  Ref Data Services ServTabl   DDB"
	mov	dl, 1

not_a_page:
	or	edi, edi
	jnz	dsp_dev
	VMMcall In_Debug_Chr

dsp_dev_exit:
	popfd
	popad
	ret

EndProc Display_Device_List


VMM_CODE_ENDS


ENDIF		; END OF DEBUGGING ONLY CODE

	END
