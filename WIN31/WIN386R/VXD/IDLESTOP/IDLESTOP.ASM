PAGE 58,132
;******************************************************************************
TITLE idlestop.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	idlestop.asm -
;
;   Version:	1.00
;
;   Date:	12-Dec-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   12-Dec-1990 RAL Original
;
;==============================================================================

	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	.LIST

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device IDLESTOP, 3, 0Ah, IdleStop_Control



VxD_DATA_SEG
IdleStop_Last_Idle_Time     dd	    0
Want_To_Stop		    db	    False
VxD_DATA_ENDS


;******************************************************************************
;	       D E V I C E   C O N T R O L   P R O C E D U R E
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   IdleStop_Control
;
;   DESCRIPTION:
;	This is the Virtual Printer Device's control procedure.
;
;   ENTRY:
;	EAX = Control call ID
;
;   EXIT:
;	If carry clear then
;	    Successful
;	else
;	    Control call failed
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc IdleStop_Control

	Control_Dispatch Init_Complete, IdleStop_Init_Complete

IFDEF DEBUG
	Control_Dispatch Debug_Query, IdleStop_Debug_Query
ENDIF

	clc					; Ignore other control calls
	ret

EndProc IdleStop_Control

VxD_CODE_ENDS


;******************************************************************************
;		    I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   IdleStop_Init_Complete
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

BeginProc IdleStop_Init_Complete

	mov	esi, OFFSET32 IdleStop_All_VMs_Idle
	VMMjmp	Call_When_Idle

EndProc IdleStop_Init_Complete

VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   IdleStop_All_VMs_Idle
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

BeginProc IdleStop_All_VMs_Idle

	VMMcall Get_System_Time
	mov	ecx, eax
	xchg	ecx, [IdleStop_Last_Idle_Time]
	cmp	[Want_To_Stop], True
	je	IS_Test_Stop_Time
IS_Reflect_To_Next_Dude:
	stc
	ret

IS_Test_Stop_Time:
	mov	ebx, eax
	sub	ebx, ecx
	cmp	ebx, 500
	jb	IS_Reflect_To_Next_Dude

	VMMcall Debug_Convert_Hex_Decimal
	xchg	ebx, eax
	VMMcall Debug_Convert_Hex_Decimal
	xchg	ecx, eax
	VMMcall Debug_Convert_Hex_Decimal

	Debug_Out "IDLE STOP!  Start at #EAX, stop at #EBX, total time = #ECX"

	mov	[Want_To_Stop], False
	clc
	ret

EndProc IdleStop_All_VMs_Idle



;******************************************************************************
;
;   IdleStop_Debug_Query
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

BeginProc IdleStop_Debug_Query

	Trace_Out "[1]  Display last idle time"
	Trace_Out "[2]  Reset idlestop"
	Trace_Out " "
	Trace_Out "Type in yo' selection: "

IS_DQ_Input_Loop:
	VMMcall In_Debug_Chr
	jz	IS_DQ_Exit
	sub	al, "1"
	je	SHORT IS_DQ_Display_Time
	cmp	al, 1
	jne	IS_DQ_Input_Loop

	Trace_Out "2"
	mov	[Want_To_Stop], True
	VMMcall Get_System_Time
	mov	[IdleStop_Last_Idle_Time], eax
	jmp	SHORT IS_DQ_Exit

IS_DQ_Display_Time:
	Trace_Out "1"
	VMMcall Get_System_Time
	mov	ecx, [IdleStop_Last_Idle_Time]

	mov	ebx, eax
	sub	ebx, ecx

	VMMcall Debug_Convert_Hex_Decimal
	xchg	ebx, eax
	VMMcall Debug_Convert_Hex_Decimal
	xchg	ecx, eax
	VMMcall Debug_Convert_Hex_Decimal

	Trace_Out "Last idle at #EAX, current is #EBX, total time = #ECX", No_EOL

IS_DQ_Exit:
	Trace_Out " "
	clc
	ret

EndProc IdleStop_Debug_Query


VxD_CODE_ENDS


	END
