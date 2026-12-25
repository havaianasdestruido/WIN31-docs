PAGE 58,132
;******************************************************************************
TITLE BANINST -- Device that does instance data via NOVELL API for BANYAN VINES
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	BANINST -- Device that does instance data via NOVELL API
;				for BANYAN VINES version 4.0
;
;   Version:	1.00
;
;   Date:	18-Dec-1989
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   18-Dec-1989 ARR Original
;
;==============================================================================
;
;   BANYAN Vines version 4.0 implements the NOVELL API for Instance data
;   identification. This VxD never loads its Protected Mode part, all it
;   does is ID instance data as part of its real mode init
;
;==============================================================================

	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	include baninst.inc

	.LIST

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device BANINST, 3, 0, BANInst_Control


;******************************************************************************
;				  D A T A
;******************************************************************************

VxD_DATA_SEG

VxD_DATA_ENDS


;******************************************************************************
;	       R E A L	 M O D E   I N I T I A L I Z A T I O N
;******************************************************************************



;******************************************************************************
;	       D E V I C E   C O N T R O L   P R O C E D U R E
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   BANInst_Control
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


BeginProc BANInst_Control

	debug_out "Called BANInst_Control!! Device shouldn't have been loaded??"
	stc
	ret

EndProc BANInst_Control

VxD_CODE_ENDS


;******************************************************************************
;		    I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_ICODE_SEG

VxD_ICODE_ENDS


;******************************************************************************
;		    R E A L   I N I T	 C O D E
;******************************************************************************

VxD_REAL_INIT_SEG

;******************************************************************************
;
;   BANInst_Real_Mode_Init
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

BeginProc BANInst_Real_Mode_Init

Extrn TooManyMsg:byte


;   Get Novell Instance table data

	mov	ax,0B500h
	xor	cx,cx
	int	21h			; If Novell, ES:BX pts to Inst table
					;  and CX = number of fields
	jcxz	BANInst_RMI_NoInst
	cmp	cx,MAXINSTITEMS
	ja	short TooManyItems
	push	ds
	push	es
	pop	ds
	pop	es
	mov	si,bx
	mov	di,offset Instance_Table
NovlLp:
	cld
	mov	ax, [si.NovellOff]
	stosw
	mov	ax, [si.NovellSeg]
	stosw
	mov	ax, [si.NovellSz]
	stosw
	add	si,SIZE Novell_Inst_struc
	loop	NovlLp
	push	es
	pop	ds
	mov	si,offset Instance_Table
BANInst_RMI_Done:
	xor	bx, bx
	xor	edx, edx
	mov	ax, Abort_Device_Load + No_Fail_Message
	ret

TooManyItems:
	mov	dx,offset TooManyMsg
	mov	ah,9
	int	21h
BANInst_RMI_NoInst:
	xor	si,si
	jmp	short BANInst_RMI_Done

Instance_Table	label byte
	db	(MAXINSTITEMS * (SIZE Novell_Inst_struc)) DUP (0)
	db	(SIZE Novell_Inst_struc) DUP (0)

EndProc BANInst_Real_Mode_Init


VxD_REAL_INIT_ENDS

	END	BANInst_Real_Mode_Init
