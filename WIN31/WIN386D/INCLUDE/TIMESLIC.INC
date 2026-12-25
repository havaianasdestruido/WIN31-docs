;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	timeslic.inc -
;
;   Version:	1.00
;
;   Date:	09-Aug-1990
;
;   Author:	MHG
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   09-Aug-1990 MHG Created so that Queue struc could also be used by tsdebug
;
;==============================================================================


TS_Queue STRUC
  TSQ_VM	dd	?
  TSQ_Total_Pri dd	?
TS_Queue ENDS
