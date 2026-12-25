PAGE 58,132
;******************************************************************************
TITLE LANMAN10 -- Bug Fix Patch Device for LanMan 1.0
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	LANMAN10 -- Bug Fix Patch Device for LanMan 1.0
;
;   Version:	1.00
;
;   Date:	05-Dec-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   05-Dec-1989 RAL I just figured out what was causing the bug
;
;==============================================================================
;
;   LanMan 1.0 has a critical section hole when DOS calls it back via Int 2Fh.
;   This VxD places all Int 2Fh calls with AH=11h in a critical section for
;   a minimum of 5 seconds.  After 5 seconds the critical section is timed
;   out.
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

Declare_Virtual_Device LANMAN10, 3, 0, LanMan10_Control


;******************************************************************************
;				  D A T A
;******************************************************************************

VxD_DATA_SEG

LanMan10_In_Crit db False

VxD_DATA_ENDS


;******************************************************************************
;	       R E A L	 M O D E   I N I T I A L I Z A T I O N
;******************************************************************************


VxD_REAL_INIT_SEG

;******************************************************************************
;
;   LanMan10_Real_Mode_Init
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

BeginProc LanMan10_Real_Mode_Init

;
;   Check for redirector installed
;
	mov	ax, 1100h
	int	2Fh

	test	al, al
	jz	SHORT LanMan10_RI_No_Redir

	xor	bx, bx
	xor	si, si
	mov	ax, Device_Load_Ok
	ret

LanMan10_RI_No_Redir:
	xor	bx, bx
	xor	si, si
	mov	ax, Abort_Device_Load + No_Fail_Message
	ret

EndProc LanMan10_Real_Mode_Init


VxD_REAL_INIT_ENDS



;******************************************************************************
;	       D E V I C E   C O N T R O L   P R O C E D U R E
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   LanMan10_Control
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


BeginProc LanMan10_Control

	Control_Dispatch Device_Init, LanMan10_Device_Init
	clc
	ret

EndProc LanMan10_Control

VxD_CODE_ENDS


;******************************************************************************
;		    I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   LanMan10_Device_Init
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

BeginProc LanMan10_Device_Init

	mov	eax, 2Fh
	mov	esi, OFFSET32 LanMan10_Crit_Section_Patch
	VMMcall Hook_V86_Int_Chain

	clc
	ret

EndProc LanMan10_Device_Init

VxD_ICODE_ENDS


;******************************************************************************
;			    P A T C H	C O D E
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   LanMan10_Crit_Section_Patch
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

BeginProc LanMan10_Crit_Section_Patch

	cmp	[ebp.Client_AH], 11h
	je	SHORT LM10_CSP_Enter_Crit
LM10_CSP_Reflect_Int:
	stc
	ret

LM10_CSP_Enter_Crit:
	cmp	[LanMan10_In_Crit], True
	je	SHORT LM10_CSP_Reflect_Int
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	mov	eax, 5000
	mov	esi, OFFSET32 LanMan10_End_Crit_Patch
	VMMcall Call_When_VM_Returns
	mov	[LanMan10_In_Crit], True
	stc
	ret

EndProc LanMan10_Crit_Section_Patch

;------------------------------------------------------------------------------


BeginProc LanMan10_End_Crit_Patch

IFDEF DEBUG
	jnc	SHORT LM10_ECP_Not_Timed_Out
	Trace_Out "LanMan10 Warning:  Redir critical section timed-out"
LM10_ECP_Not_Timed_Out:
ENDIF
	mov	[LanMan10_In_Crit], False
	VMMjmp	End_Critical_Section

EndProc LanMan10_End_Crit_Patch


VxD_CODE_ENDS


	END	LanMan10_Real_Mode_Init
