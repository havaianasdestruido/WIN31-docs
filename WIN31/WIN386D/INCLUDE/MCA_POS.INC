;******************************************************************************
;
;   Copyright (C) MICROSOFT Corp., . All rights reserved.1989
;
;   Title:	mca_pos.inc - include file for mca_pos
;
;   Version:	1.00
;
;   Date:	12-Oct-1989
;
;   Author:	RJW
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   12-Oct-1989 RJW Created
;   18-Nov-1990 AC  Added Version number equates
;
;==============================================================================

;==============================================================================
;
;   Device ID formulation note:
;
;	Device ID's are a combination of OEM # and device # in the form:
;
;		xOOOOOOOOOODDDDD
;
;	The high bit of the device ID is reserved for future use.  The next
;	10 bits are the OEM # which is assigned by Microsoft.  The last 5 bits
;	are the device #.  This allows each OEM to create 32 unique devices.
;	If an OEM is creating a replacement for a standard device, then it
;	should re-use the standard ID listed below.  Microsoft reserves the
;	first 16 OEM #'s (0 thru 0Fh)
;
;==============================================================================


;==============================================================================
;   The service table is used in defining the routines
;   in a VxD which are going to be registered with VMM as callable entry
;   points. Once registered, the entry points can be called by any other
;   devices via the "VxDCall" macro.
;
;	Begin_Service_Table VxD[,<segname>]
;	VxD_Service <function_name>[,<local segname>]
;	VxD_Service <function_name>[,<local segname>]
;		. . .
;	VxD_Service <function_name>[,<local segname>]
;	End_Service_Table   VxD[,<segname>]
;
;   Note that <segname> is an optional argument and, if specified, the
;	table is put in the segment defined by the macro "yyy_Data_Seg",
;	where yyy=segname. Otherwise the segment is defined by the
;	"VxD_Data_Seg" macro, defined below.
;   Note that <local segname> is an optional argument and, if specified,
;	the procedure's segment is defined by the macro "zzz_Code_Seg",
;	where zzz=segname. Otherwise the segment is defined by the
;	"VxD_Code_Seg" macro, defined below.
;
;*******
; One VxD module should have the following in order to define the entry points:
;Create_VxD_Service_Table = 1			; Only in module where table is
;	INCLUDE     VxD.INC			; Include the table definition
;
;*******
; All modules that want to call the services defined in the table should include
;   VxD.INC, but not define the label "Create_VxD_Service_Table". This
;   will define the service names to be used with the VxDCall macro.
;==============================================================================

Begin_Service_Table MCA_POS

MCA_POS_Service        MCA_POS_Get_Version, LOCAL
MCA_POS_Service        MCA_POS_Get_MCA_Adapter_ID, LOCAL
MCA_POS_Service        MCA_POS_Get_MCA_Adapter_POS, LOCAL
MCA_POS_Service        MCA_POS_Virtualize_MCA_Adapter, LOCAL

End_Service_Table   MCA_POS

;
;  define version numbers
;

MCA_POS_Major_Ver	EQU	3h		;major version number
MCA_POS_Minor_Ver	EQU	10h		;minor version number
