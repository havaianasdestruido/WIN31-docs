;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp.  All Rights Reserved, 1989-1991
;
;   Title:	vmcpd.inc -
;
;   Version:	3.0A
;
;   Date:	14-Dec-1990
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   14-Dec-1990 RAP
;
;==============================================================================

Begin_Service_Table VMCPD

VMCPD_Service	VMCPD_Get_Version, LOCAL
VMCPD_Service	VMCPD_Get_Virt_State, LOCAL
VMCPD_Service	VMCPD_Set_Virt_State, LOCAL

End_Service_Table VMCPD
