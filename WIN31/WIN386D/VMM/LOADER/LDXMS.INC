;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	ldxms.inc - special XMS stuff for loader
;
;   Version:	1.00
;
;   Date:	19-Aug-1991
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   19-Aug-1991 1.0 Initial break out from XMS.INC
;
;==============================================================================

;
; This is the internal data structure inside the loader which describes
;   the particulars of an allocated XMS block.
;
ExtBlk_Struc  struc
EB_first    dd	?			; first page #
EB_last     dd	?			; last page #
EB_extra    dw	?			; extra bytes
ExtBlk_Struc  ends
