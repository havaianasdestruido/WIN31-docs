;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;   (C) Copyright Logitech Inc.   1990
;=================================PVCS======================================
;
;$Header:   H:/systems/mouse90/mware/src/win-vmd/pvcs/dosmgr.inv   2.13   26 Nov 1991 15:32:22   Wynn  $
;
;$Log:   H:/systems/mouse90/mware/src/win-vmd/pvcs/dosmgr.inv  $
;  
;     Rev 2.13   26 Nov 1991 15:32:22   Wynn
;  No change.
;  
;     Rev 2.12   26 Nov 1991 14:52:20   Wynn
;  No change.
;  
;     Rev 2.11   15 May 1991 13:29:02   Wynn
;  final release
;  
;     Rev 1.0   07 Dec 1990 14:22:10   Wynn
;  Initial revision.
;  
;     Rev 1.0   06 Dec 1990 13:48:08   Wynn
;  Initial revision.

;
;   Title:	DOSMGR.Inc - Public services for DOSMGR
;
;   Version:	1.00
;
;   Date:	29-Nov-88
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   29-Nov-1988 ARR Original
;
;==============================================================================

Begin_Service_Table DOSMGR

DOSMGR_Service	DOSMGR_Get_Version, LOCAL
DOSMGR_Service	_DOSMGR_Set_Exec_VM_Data, LOCAL
DOSMGR_Service	DOSMGR_Copy_VM_Drive_State, LOCAL
DOSMGR_Service	_DOSMGR_Exec_VM, LOCAL
DOSMGR_Service	DOSMGR_Get_IndosPtr, LOCAL
DOSMGR_Service	DOSMGR_Add_Device
DOSMGR_Service	DOSMGR_Remove_Device
DOSMGR_Service	DOSMGR_Instance_Device
DOSMGR_Service	DOSMGR_Get_DOS_Crit_Status, LOCAL
DOSMGR_Service	DOSMGR_Enable_Indos_Polling, LOCAL

End_Service_Table DOSMGR
;=================================PVCS======================================
;
;$Header:   H:/systems/mouse90/mware/src/win-vmd/pvcs/dosmgr.inv   2.13   26 Nov 1991 15:32:22   Wynn  $
;
;$Log$


