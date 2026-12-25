PAGE 58,132
;******************************************************************************
TITLE BANMSG -- Messages for BANINST device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	BANMSG.INC  Messages for BANINST.ASM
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
;   14-May-1990 MDW Split out message from main file for easy localization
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

VxD_REAL_INIT_SEG

	public	TooManyMsg

TooManyMsg db	   "Too many data items defined",13,10,"$"

VxD_REAL_INIT_ENDS


	END
