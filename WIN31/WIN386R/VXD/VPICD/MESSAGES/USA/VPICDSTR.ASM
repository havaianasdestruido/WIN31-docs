PAGE 58,132
;******************************************************************************
TITLE vpicdstr.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	VPICDSTR.ASM -
;
;   Version:	1.00
;
;   Date:	30-Oct-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   30-Oct-1989 RAL Original
;   15-Nov-1991 RAL Fixed device conflict error message
;
;==============================================================================

	.386p

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	.LIST


	PUBLIC	VPICD_IRQ9_Global_Str
	PUBLIC	VPICD_Cant_Init_Str
	PUBLIC	Non_Sys_VM_IRQ_Conflict
	PUBLIC	Sys_VM_IRQ_Conflict


VxD_IDATA_SEG
VPICD_IRQ9_Global_Str	db	"IRQ9GLOBAL", 0

;
;   Error message if VPICD can not hook an interrupt vector
;
VPICD_Cant_Init_Str db	"Could not initialize the interrupt controller.", 0
VxD_IDATA_ENDS

VxD_DATA_SEG

Non_Sys_VM_IRQ_Conflict LABEL BYTE
	db	"This application attempted to access a device that is being "
	db	"used by another application. If you continue running this "
	db	"application it might cause your system to lock up."
	db	13, 10, 10
	db	"Type Y or press ENTER to continue running this application.",13,10
	db	"Type N to end this application.", 0

Sys_VM_IRQ_Conflict LABEL BYTE
	db	"Device conflict. Quit all applications and then restart Windows.", 0

VxD_DATA_ENDS

	END
