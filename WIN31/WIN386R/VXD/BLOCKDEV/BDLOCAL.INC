;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	BDLOCAL.INC -- Local data structures and equates for BlockDev
;
;   Version:	3.10
;
;   Date:	16-Sep-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   16-Sep-1990 RAL Original
;
;==============================================================================



BlockDev_BDD_Private STRUC
BDP_Padding		db	BDD_Reserved_BlockDev dup (?)
BDP_Cmd_Queue_Head	dd	?
BDP_Cmd_Queue_Tail	dd	?
BDP_Current_Flags	dd	?
BDP_Int13_Param_Ptr	dd	?
BDP_Current_Command	dd	?
BDP_Current_Position	dq	?
			dd	5 dup (?)
BlockDev_BDD_Private ENDS

.ERRNZ SIZE BlockDev_Device_Descriptor - SIZE BlockDev_BDD_Private



;******************************************************************************
;				E Q U A T E S
;******************************************************************************

;
;   Reference data flags
;
RF_Double_Buffer	EQU	00000001b
RF_Double_Buffer_Bit	EQU	0
RF_DOS_Hook_Works	EQU	00000010b
RF_DOS_Hook_Works_Bit	EQU	1



;
;   Hard disk interrupt number
;
HD_IRQ_Num		EQU	0Eh



;
;   Int 13h Hook State Flags.
;
HSF_Need_Hook	    EQU     00000001b		; Need to hook BIOS Int 13h
HSF_Need_Hook_Bit   EQU     0
HSF_Hooked	    EQU     00000010b		; Have hooked BIOS Int 13h
HSF_Hooked_Bit	    EQU     1
HSF_Exiting	    EQU     00000100b		; Exiting -- Unhook Int 13h
HSF_Exiting_Bit     EQU     2
HSF_Can_Hook	    EQU     00001000b		; Past sys crit init--can hook
HSF_Can_Hook_Bit    EQU     3
HSF_Not_Init	    EQU     00010000b		; Not gotten device init yet
HSF_Not_Init_Bit    EQU     4



;
;   Version number equates
;

BD_Major_Ver	    EQU     03h
BD_Minor_Ver	    EQU     0Ah
