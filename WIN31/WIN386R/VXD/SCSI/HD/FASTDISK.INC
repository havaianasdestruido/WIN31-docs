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

; information of all devices in the system

VHD_Disk_Info_Struc STRUC
DIS_Max_Cyl		dd	?
DIS_Num_Heads		dd	?
DIS_Sec_Per_Track	dd	?
VHD_Disk_Info_Struc ENDS


;
;   Private data structure for Block Device Descriptor
;

VHD_Private_BDD	STRUC
			db	SIZE BlockDev_Device_Descriptor dup (?)
BDP_Request_Handle	dd	?
BDP_Command_Block	dd	?
BDP_Start_Sector	dd	?
BDP_Num_Sectors		dd	?
BDP_Lin_Addr		dd	?
BDP_Next_Node		dd	?
BDP_Flags		dd	?
VHD_Private_BDD	ENDS

;
;   Define the flag bits in DBP_Flags
;

BDP_F_PARTIAL		equ	1		;partial command

;******************************************************************************
;			     E Q U A T E S
;******************************************************************************

VHD_Major_Ver	equ	3		;version 3
VHD_Minor_Ver	equ	0Ah		;3.0A windows

; define error codes.

; normal ISR Error Codes - shift into bits 4-7, bits 0-3 contain LID

SCSI_ISR_SCB_Success	    EQU 01H	; SCB command completed with success
SCSI_ISR_SCB_Retries	    EQU 05H	; SCB command completed with success
					; after retries
SCSI_ISR_HW_FAILURE	    EQU 07H	; Adapter hardware failure
SCSI_ISR_IMMEDIATE	    EQU 0AH	; Immediate command completed
SCSI_ISR_FAILURE	    EQU 0CH	; Command completed with failure
SCSI_ISR_CMD_ERR	    EQU 0EH	; Command error Invalid command or parm
SCSI_ISR_SW_SEQUENCE_ERR    EQU 0FH	; Software sequencing error

SCSI_FD_RC_INVALID_FN 	    EQU  1  	
SCSI_FD_RC_REQ_ERROR	    EQU  6
