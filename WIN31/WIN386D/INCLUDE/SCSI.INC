;******************************************************************************
;
;   Copyright (C) Microsoft Corporation 1985-1990. All rights reserved.
;
;   Title:	scsi.inc
;
;   Version:	1.00
;
;   Author:	Robwi
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;		RJW original
;
;==============================================================================


Begin_Service_Table SCSI
SCSI_Service	    SCSI_Get_Version, LOCAL
SCSI_Service	    SCSI_Allocate_Request_Handle, LOCAL
SCSI_Service	    SCSI_Deallocate_Request_Handle, LOCAL
SCSI_Service	    SCSI_Get_Device_Handle, LOCAL
SCSI_Service	    SCSI_Exec_Request,LOCAL
SCSI_Service	    SCSI_Describe_Request, LOCAL
SCSI_Service	    SCSI_Set_Device_Timeout, LOCAL
SCSI_Service	    SCSI_Get_Device_Parameters, LOCAL
SCSI_Service	    SCSI_Get_Peripheral_Count, LOCAL
SCSI_Service	    SCSI_Get_Request_Status, LOCAL
SCSI_Service	    SCSI_Install_Error_Handler, LOCAL
End_Service_Table   SCSI

SCSI_Request_Descriptor_Struc STRUC
    SRDS_Type	    dd	?   ; request type - immediate, scb, client
    SRDS_Cmd	    dd	?   ; scsi command and enable flags
    SRDS_LBA	    dd	?   ; logical block address
    SRDS_Blocks     dw	?   ; count of blocks
    SRDS_Block_Len  dw	?   ; block length
		    dd	2 DUP (?) ; SOSC
    SRDS_Size	    dd	?   ; xfer buffer size
    SRDS_Linear     dd	?   ; xfer buffer linear address
    SRDS_Seg	    dw	?   ; xfer buffer segment - see dma service document
    SRDS_Rsvd	    dw	?
    SRDS_Avail	    dw	?   ; count of address/length pairs available
    SRDS_Used	    dw	?   ; count of valid address/length pairs
SCSI_Request_Descriptor_Struc ENDS

SCSI_Other_Request_Descriptor_Struc STRUC
		    dd	?   ; SRDS_Type
		    dd	?   ; SRDS_Cmd
    SRDS_Len	    dd	?   ; length of "other" scsi command
    SRDS_SOSC	    dd	3 DUP (?) ; "other" command
SCSI_Other_Request_Descriptor_Struc ENDS

SCSI_Client_Request_Descriptor_Struc STRUC
		    dd	?   ; SRDS_Type
    SRDS_SCB_Addr   dd	?   ; linear address of pre-formed SCB
SCSI_Client_Request_Descriptor_Struc ENDS

SCSI_Imm_Request_Descriptor_Struc STRUC
		    dd	?   ; SRDS_Type
    SRDS_Immediate  dd	?   ;
SCSI_Imm_Request_Descriptor_Struc ENDS


SCSI_Major_Ver		    EQU 3		   ; major version number
SCSI_Minor_Ver		    EQU 0Ah		   ; minor number

SCSI_Cmd_Dev_Inquiry	    EQU 0e2001C0BH	   ;	SS
SCSI_Cmd_Format_Unit	    EQU 062001C16H	   ;
SCSI_Cmd_Get_Cmd_Comp_Stat  EQU 0e2001C07H	   ;
SCSI_Cmd_Get_POS_Info	    EQU 0e2001C0AH	   ;
SCSI_Cmd_Rd_Data	    EQU 0e0001C01H	   ;	   BB
SCSI_Cmd_Rd_Dev_Cap	    EQU 0e2001C09H	   ;
SCSI_Cmd_Rd_Prefetch	    EQU 0e2001C31H	   ;
SCSI_Cmd_Rd_Verify	    EQU 0e2001C03H	   ;
SCSI_Cmd_Reassign_Blk	    EQU 062001C18H	   ;
SCSI_Cmd_Req_Sense	    EQU 0e2001C08H	   ;	SS
SCSI_Cmd_Send_Other_Cmd     EQU 06200241FH	   ; RD SS
SCSI_Cmd_Wr_Data	    EQU 060001C02H	   ;	   BB
SCSI_Cmd_Wr_Verify	    EQU 060001C04H	   ;	   BB

SRDS_Enable_RD		    EQU 1000000000000000B  ; Input/Output control
SRDS_Enable_SS		    EQU 0000010000000000B  ; supress exception short
SRDS_Enable_BB		    EQU 0000001000000000B  ; bypass buffer

SRDS_Type_SCB		    EQU 0030H
SRDS_Type_Long_SCB	    EQU 0140H
SRDS_Type_Immediate	    EQU 0210H
SRDS_Type_Client_SCB	    EQU 0330H
SRDS_Type_Client_Long_SCB   EQU 0440H

SCSI_Req_Stat_Busy		EQU	00000010b
SCSI_Req_Stat_Busy_Bit		EQU	1
