;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	bioshook.inc -
;
;   Version:	1.00
;
;   Date:	22-Aug-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   22-Aug-1990 RAL
;
;==============================================================================

Begin_Service_Table BiosHook

BiosHook_Service    BiosHook_Get_Version, LOCAL
BiosHook_Service    BiosHook_Get_Int_Info, LOCAL
BiosHook_Service    BiosHook_Hook_Int_Chain, LOCAL

End_Service_Table   BiosHook
