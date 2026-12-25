PAGE 58,132
;******************************************************************************
TITLE PARTYSTR - Strings for Parity device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	PARTYSTR - Strings for Parity device
;
;   Version:	1.00
;
;   Date:	14-Nov-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   14-Nov-1989 RAL Original file for documentation
;
;==============================================================================

	.386p

	INCLUDE VMM.INC

VxD_LOCKED_DATA_SEG

	PUBLIC	Parity_Error_Text
	PUBLIC	PS2Bus_Error_Text
	PUBLIC	Parity_Caption

Parity_Error_Text	db	"Memory parity error detected.", 0

PS2Bus_Error_Text	db	"MicroChannel bus timeout error detected.", 0

Parity_Caption		db	"System Error",0

VxD_LOCKED_DATA_ENDS

	END
