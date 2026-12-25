;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp.  All Rights Reserved, 1989, 1990
;
;   Title:	debinfo.inc -
;
;   Version:	1.00
;
;   Date:	03-May-1990
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   03-May-1990 RAP
;
;==============================================================================

Debug_Info_Struc Struc
DI_version	    dw	?
DI_deb_entry	    df	?
DI_DeviceList	    dd	?
DI_VMMFaults	    dd	?
DI_ReenterCntPtr    dd	?
Debug_Info_Struc EndS
