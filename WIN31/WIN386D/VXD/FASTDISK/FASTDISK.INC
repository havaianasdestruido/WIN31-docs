;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	FASTDISK.INC - Local equates and structures for fastdisk.386
;
;   Version:	1.00
;
;   Date:	10-May-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   10-May-1989 RAL
;
;==============================================================================


;******************************************************************************
;			     S T R U C T R U E S
;******************************************************************************

VHD_Disk_Info_Struc STRUC
DIS_Max_Cyl		dd	?
DIS_Num_Heads		dd	?
DIS_Sec_Per_Track	dd	?
DIS_Base_IO_Port	dw	?
DIS_Write_Precom	db	?
DIS_Drive_Control	db	?
VHD_Disk_Info_Struc ENDS
