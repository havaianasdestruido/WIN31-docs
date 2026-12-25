;******************************************************************************
;
;   Copyright (C) MICROSOFT Corp., . All rights reserved.1989
;
;   Title:	scsiintr.inc - internal equates etc. for the scsi device
;
;   Version:	1.00
;
;   Date:	23-Oct-1989
;
;   Author:	RJW
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   23-Oct-1989 RJW
;
;==============================================================================


;******************************************************************************
;				 E Q U A T E S
;******************************************************************************

;==============================================================================
;		       H/W REGISTER INTERFACE EQUATES

Max_Adapter		    EQU 8	; max of 8 adapters

SCSI_Base_IO_Addr	    EQU 3540H	; base address for adapter 1
SCSI_Per_Adapter_Offset     EQU 8H
SCSI_Per_Adapter_Shift	    EQU 3H
SCSI_Ports_Per_Adapter	    EQU 8H	; trap 1st 6 ports but not ISR and BSR

; I/O Port offsets of Tribble registers

SCSI_CIR_Low_Off	    EQU 0H	; command interface register
SCSI_CIR_Medl_Off	    EQU 1H
SCSI_CIR_Medh_Off	    EQU 2H
SCSI_CIR_High_Off	    EQU 3H
SCSI_AR_Off		    EQU 4H	; attention register
SCSI_BCR_Off		    EQU 5H	; basic control register
SCSI_ISR_Off		    EQU 6H	; interrupt status register
SCSI_BSR_Off		    EQU 7H	; basic status register

; AR Request Codes

SCSI_AR_Immediate_Cmd	    EQU 10H	; do immediate cmd in CIR
SCSI_AR_Start_SCB	    EQU 30H	; do SCB - address in CIR
SCSI_AR_Start_Long_SCB	    EQU 40H	; do send other cmd SCB - addr in CIR
SCSI_AR_EOI		    EQU 0E0H	; end of interrupt
SCSI_AR_Alt_Start_Long_SCB  EQU 0F0H	; same as SCSI_AR_Start_Long_SCB

; BCR masks

SCSI_BCR_HW_Reset_Mask	    EQU 10000000B
SCSI_BCR_DMA_Enable_Mask    EQU 00000010B
SCSI_BCR_Int_Enable_Mask    EQU 00000001B

; normal ISR Error Codes - shift into bits 4-7, bits 0-3 contain LID

SCSI_ISR_SCB_Success	    EQU 01H	; SCB command completed with success
SCSI_ISR_SCB_Retries	    EQU 05H	; SCB command completed with success
					; after retries
SCSI_ISR_HW_Failure	    EQU 07H	; Adapter hardware failure
SCSI_ISR_Immediate	    EQU 0AH	; Immediate command completed
SCSI_ISR_Failure	    EQU 0CH	; Command completed with failure
SCSI_ISR_Cmd_Err	    EQU 0EH	; Command error Invalid command or parm
SCSI_ISR_SW_Sequence_Err    EQU 0FH	; Software sequencing error

; ISR Error Codes after hardware reset - LID 0FH for adapter

SCSI_ISR_HW_Reset_OK	    EQU 0FH	; completed - no error
SCSI_ISR_HW_Reset_ROM	    EQU 1FH	; uP. ROM test failed
SCSI_ISR_HW_Reset_RAM	    EQU 2FH	; local RAM test failed
SCSI_ISR_HW_Reset_PWR	    EQU 3FH	; power protection test failed
SCSI_ISR_HW_Reset_INT	    EQU 4FH	; uP. internal peripheral test failed
SCSI_ISR_HW_Reset_BFR	    EQU 5FH	; buffer control chip test failed
SCSI_ISR_HW_Reset_IF	    EQU 7FH	; system interface chip test failed
SCSI_ISR_HW_Reset_SCSI	    EQU 8FH	; SCSI interface test failed

; ISR Error Codes after soft reset

SCSI_ISR_Soft_Reset_OK	    EQU 0AFH	; successful reset
SCSI_ISR_Soft_Reset_Failed  EQU 07FH	; hardware failure

; reserved logical ID for adapter

Adapter_LID		    EQU 0FH	; logical ID of the adapter

; BSR Masks

SCSI_BSR_CIR_Full_Mask	    EQU 00001000B	; set when all CIR are loaded
SCSI_BSR_CIR_Empty_Mask     EQU 00000100B	; set when all CIR are read
SCSI_BSR_Int_Req_Mask	    EQU 00000010B	; set when interrupting
SCSI_BSR_Busy_Mask	    EQU 00000001B	; set when AR is loaded


;==============================================================================
;			  SCSI CBIOS EQUATES

SCSI_BIOS_PRESENT	    EQU 47BH
SCSI_BIOS_INTERRUPT	    EQU 4BH
SCSI_BIOS_FN		    EQU 80H		; AH = 80H on SCSI BIOS calls

SCSI_BIOS_GET_DEVICE_COUNT  EQU 0		; AL = 00
SCSI_BIOS_GET_DEVICE_DATA   EQU 1		; AL = 01
SCSI_BIOS_ALLOCATE	    EQU 2		; AL = 02
SCSI_BIOS_DEALLOCATE	    EQU 3		; AL = 03
SCSI_BIOS_SEND_SCB	    EQU 4		; AL = 04
SCSI_BIOS_SEND_IMMEDIATE    EQU 5		; AL = 05
SCSI_BIOS_RESET_ADAPTER     EQU 6		; AL = 06
SCSI_BIOS_SET_TIMEOUT	    EQU 7		; AL = 07
SCSI_BIOS_RESERVED	    EQU 8		; AL = 08 -> 0FH are reserved
SCSI_BIOS_MAX		    EQU 10H		; AL > FH are undefined for SCSI

; BIOS Return Codes

SCSI_BIOS_RC_NO_ERROR		EQU  0
SCSI_BIOS_RC_INVALID_FN 	EQU  1
SCSI_BIOS_RC_DEV_NOT_ALLOC	EQU  2
SCSI_BIOS_RC_DEV_ALLOC		EQU  3
SCSI_BIOS_RC_FN_ILLEGAL 	EQU  4
SCSI_BIOS_RC_ADAPTER_UNUSABLE	EQU  5
SCSI_BIOS_RC_REQ_ERROR		EQU  6
SCSI_BIOS_RC_RESET_FAILED	EQU  7
SCSI_BIOS_RC_RECONFIG_FAILED	EQU  8
SCSI_BIOS_RC_TIMEOUT_ERROR	EQU  9
SCSI_BIOS_RC_ADAPTER_IN_USE	EQU  0AH


SCSI_BIOS_PRESENT_BIT	    EQU 1B		; used to determine whether
						; SCSI generic BIOS is enabled
						; and present
SCSI_BIOS_BASE		    EQU 0C000H
SCSI_BIOS_FACTOR	    EQU 09H

SCSI_BIOS_ENABLED_MASK	    EQU 2H

SCSI_Max_Peripheral_Type    EQU 0FFH		 ; max device type

;==============================================================================
;		  POS REGISTERS AND POS BIOS EQUATES

SCSI_IO_MASK		    EQU 00000111B	; used to get the I/O address
						; range used by an adapter

ADAPTER_SETUP_MASK	    EQU 00001000B	; setup bit

SCSI_ADAPTER_ID 	    EQU 8EFEH		; Tribble's MCA adapter id

;==============================================================================
;		   SCB/TSB DATA STRUCTURES AND EQUATES

SCSI_Major_Ver		    EQU 3		;major version number
SCSI_Minor_Ver		    EQU 10		;minor version number
SCSI_SG_MAX		    EQU 10H		; max. # of scatter/gather pairs

SCSI_Option_NS		    EQU 01000000B	; not synchronous option
SCSI_Option_ND		    EQU 10000000B	; no disconnect option

; Immediate Commands (command is low byte, high byte is command specific)
;
; RESET allows the system to reset a specific physical device or the adapter
;
;   CIR Low Word	    Reset
;   CIR High Word	    Reserved
;
; FEATURE CONTROL sets the time-out value and SCSI BW
;
;   CIR Low Word	    Feature Control
;   CIR High Word   0-12    Time Out value
;		    13-15   SCSI Rate
; DMA PACING CONTROL controls pacing of DMA tramsfers by the adapter as a %
; of the total BW the adapter is allowed to use
;
;   CIR Low Word	    Pacing
;   CIR High Word   0-7     Pacing Factor
;		    8-15    Reserved
;
; ASSIGN assigns a device numbewr (0 to 14) to a particular SCSI device
; To remove an assignment, set bit 7 (R) of the second word.
;
;   CIR Low Word	    Assign
;   CIR High Word   0-3     Adapter Device # (LID)
;		    4-6     PUN
;		    7	    (R) reset
;		    8-10    LUN
;		    11-15   Reserved
;
; ABORT causes the logical device to end the command in progress and go to
; the bus-free state.
;
;   CIR Low Word	    Abort
;   CIR High Word	    Reserved
;
; FORMAT PREPARE acts an interlock command.  It must be issued immediately
; prior to the Format Unit command.
;
;   CIR Low Word	    Format Prepare
;   CIR High Word	    55AAH
;
; RUN DIAGNOSTIC (undocumented)
;
;   CIR Low Word	    Run Diagnostic
;   CIR High Word	    command
;				1 = Retries Off
;				2 = Retries On
;				6 = Tribble wrap-test
;				9 = Force System Parity Check Byte 0
;				A = Force System Parity Check Byte 1
;			       10 = Disable System Parity
;
; RUN SELF-TEST (undocumented)
;
;   CIR Low Word	    Run Self-Test
;   CIR High Word	    Test to execute

Imm_Cmd_Reset		    EQU 0400H		; Reset
Imm_Cmd_Feature_Ctrl	    EQU 040CH		; Feature control
Imm_Cmd_DMA_Pacing_Ctrl     EQU 040DH		; DMA pacing control
Imm_Cmd_Assign		    EQU 040EH		; Assign
Imm_Cmd_Abort		    EQU 040FH		; Abort
Imm_Cmd_Format_Prep	    EQU 0417H		; Format prepare
Imm_Cmd_Run_Diagnostic	    EQU 0412H		; Run diagnostic
Imm_Cmd_Run_Self_Test	    EQU 0413H		; Format prepare

; Subsytem Control Block Structure

SCSI_SCB STRUC
   SCB_Command		       dw  ?   ; +00h - Command Code
   SCB_Enable		       dw  ?   ; +02h - Enable Flags
   SCB_LBA		       dd  ?   ; +04h - Logical Block Address
   SCB_Buff_Phys	       dd  ?   ; +08h - Physical Buffer or List Addr
   SCB_Data_Len 	       dd  ?   ; +0Ch - Data Buffer Length
   SCB_TSB_Phys 	       dd  ?   ; +10h - Physical TSB Address
   SCB_Next_Phys	       dd  ?   ; +14h - SCB Physical Chain Address or 0
   SCB_Blocks		       dw  ?   ; +18h - Block Count
   SCB_Block_Len	       dw  ?   ; +1Ah - Block Length
			       dd  ?   ; +1Ch - send other scsi command dd 2
			       dd  ?   ; +20h - send other scsi command dd 3
SCSI_SCB ENDS



; SCB Enable Word Masks
;
; READ DATA		       1 ES RE PT 0  0 BB 0 0 0 0 0 0 0 0 CH
; WRITE DATA		       0 ES RE PT 0  0 BB 0 0 0 0 0 0 0 0 CH
; READ VERIFY		       1 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; WRITE VERIFY		       0 ES RE PT 0  0 BB 0 0 0 0 0 0 0 0 CH
; GET COMMAND COMPLETE STATUS  1 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; REQUEST SENSE 	       1 ES RE	0 0 SS	1 0 0 0 0 0 0 0 0 CH
; READ DEVICE CAPACITY	       1 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; DEVICE INQUIRY	       1 ES RE	0 0 SS	1 0 0 0 0 0 0 0 0 CH
; REASSIGN BLOCK	       0 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; SEND OTHER SCSI COMMAND     RD ES RE PT 0 SS	1 0 0 0 0 0 0 0 0 CH
; FORMAT UNIT		       0 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; GET POS AND ADAPTER INFO     1 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; READ PREFETCH (spock only)   1 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; SPECIFY MAX. LBA (undoc)    RD ES RE PT 0 SS BB 0 0 0 0 0 0 0 0 CH
; COPY DATA (undoc)	       0 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; GET DIAG. STATUS (undoc)     1 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; READ ADAPTER RAM (undoc)     1 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH
; WRITE ADAPTER RAM (undoc)    0 ES RE	0 0  0	1 0 0 0 0 0 0 0 0 CH

SCSI_Cmd_Specify_Max_LBA    EQU 00001C0AH
SCSI_Cmd_Copy_Data	    EQU 00001E19H
SCSI_Cmd_Get_Diag_Status    EQU 00001C14H
SCSI_Cmd_Rd_RAM 	    EQU 00001C1CH
SCSI_Cmd_Wr_RAM 	    EQU 00001C1DH

; SCB Enable Masks

SCB_Enable_ES		    EQU 0100000000000000B   ; TSB status on error only
SCB_Enable_RE		    EQU 0010000000000000B   ; Retry enable
SCB_Enable_CH		    EQU 0000000000000001B   ; chain on no error
SCB_Enable_PT		    EQU 0001000000000000B   ; Pointer to list

; Termination Status Block Structure

SCSI_TSB STRUC
    TSB_EndStatus		dw  ?	; +00h - Ending Status
    TSB_Retries 		dw  ?	; +02h - Retry Count
    TSB_RCount			dd  ?	; +04h - Residual Byte Count
    TSB_RAddr_Phys		dd  ?	; +08h - Residual Phys Buffer Address
    TSB_StatusLen		dw  ?	; +0Ch - Additional Status Length
    TSB_CmdDevStatus		dw  ?	; +0Eh - Command/Device Status
    TSB_CmdDevError		dw  ?	; +10h - Command/Device Error Code
    TSB_DiagMod 		dw  ?	; +12h - Diagnostic Error Modifier
    TSB_CIWord			dw  ?	; +14h - Cache Information Word
    TSB_SCB_Phys		dw  ?	; +16h - Last SCB Physical Address
SCSI_TSB ENDS

; TSB SCB End Status Words

TSB_No_Error		    EQU 0000000000000001B   ; SCB Ended (No Error)
TSB_Short_Record_Exception  EQU 0000000000000010B   ; Short Record Exception
TSB_Invalid_Cmd_Reject	    EQU 0000000000000100B   ; Invalid Command Rejected
TSB_SCB_Reject		    EQU 0000000000001000B   ; SCB Rejected
TSB_SCB_Spec_Check	    EQU 0000000000010000B   ; SCB Specification Check
TSB_Long_Record_Exception   EQU 0000000000100000B   ; Long Record Exception
TSB_SCB_Halted		    EQU 0000000001000000B   ; SCB Halted (Error/End Chain)
TSB_Int_Queued		    EQU 0000000010000000B   ; Interrupt Queued
TSB_Add_Status_Avail	    EQU 0000000100000000B   ; Additional Status Available
TSB_Dev_Status_Avail	    EQU 0000001000000000B   ; Device Dependent Status Available
TSB_Dev_Not_Init	    EQU 0000100000000000B   ; Device Not Initialized
TSB_Major_Exception	    EQU 0001000000000000B   ; Major Exception Occurred

; TSB Command/Device Status Codes

; command status (bits 8-15)  same as ISR

; device status shift into bits 1-4

TSB_Dev_Stat_Good_Status	 EQU 0H
TSB_Dev_Stat_Check_Condition	 EQU 01H
TSB_Dev_Stat_Condition_Met	 EQU 02H
TSB_Dev_Stat_Busy		 EQU 04H
TSB_Dev_Stat_Inter_Good 	 EQU 08H
TSB_Dev_Stat_Inter_Condition_Met EQU 0AH
TSB_Dev_Stat_Res_Conflict	 EQU 0CH

; Command Error Codes - shift into bits 15-8

TSB_Cmd_Err_No_Error	    EQU 00H	; No Error
TSB_Cmd_Err_Inv_Parm	    EQU 01H	; Invalid Parameter in SCB
TSB_Cmd_Err_Not_Supported   EQU 03H	; Command Not Supported
TSB_Cmd_Err_Sys_Abort	    EQU 04H	; Command Aborted (by system)
TSB_Cmd_Err_Format_Reject   EQU 07H	; Format Rejected - Sequence Error
TSB_Cmd_Err_Assign_Reject   EQU 08H	; Assign Rejected - command in progress on device
TSB_Cmd_Err_Assign_Already  EQU 09H	; Assign Rejected - SCSI Device Already Assigned
TSB_Cmd_Err_Cmd_Reject	    EQU 0AH	; Command Rejected - SCSI Device Not Assigned
TSB_Cmd_Err_Max_LBA_Exceed  EQU 0BH	; Maximum  LBA Exceeded
TSB_Cmd_Err_16		    EQU 0CH	; 16-bit Card Slot Address Range Exceeded
TSB_Cmd_Err_Inv_Dev	    EQU 13H	; Invalid Device for Command
TSB_Cmd_Err_Adapter_HW	    EQU 20H	; Adapter Hardware Error
TSB_Cmd_Err_Timeout	    EQU 21H	; Global Command Timeout
TSB_Cmd_Err_DMA 	    EQU 22H	; DMA Error
TSB_Cmd_Err_Buffer	    EQU 23H	; Adapter Buffer Defective
TSB_Cmd_Err_Adapter_Abort   EQU 24H	; Command Aborted (by adapter)
TSB_Cmd_Err_Adapter_Err     EQU 80H	; Adapter Detected Error

; Device Error Codes - bits 7-0

TSB_Dev_Err_No_Error	    EQU 00H	; No Error
TSB_Dev_Err_SCSI_Reset	    EQU 01H	; SCSI Bus Reset Occurred
TSB_Dev_Err_SCSI_IF	    EQU 02H	; SCSI Interface Fault
TSB_Dev_Err_SCSI_Timeout    EQU 10H	; SCSI Selection Timeout
TSB_Dev_Err_Bus_Free_Error  EQU 11H	; Unexpected SCSI Bus Free
TSB_Dev_Err_Phase_Error     EQU 13H	; Invalid SCSI Phase Sequence
TSB_Dev_Err_Short_Record    EQU 20H	; Short Length Record

; Return Block Structures

; Device Inquiry Data Block Structure

SCSI_DEV_INQUIRY STRUC
    DevInq_Dev_Type		db  ?	; peripheral device type
    DevInq_Dev_Qual		db  ?	; type qualifier
    DevInq_Std_Cmpl		db  ?	; standards compliance
    DevInq_Rsvd 		db  ?	; reserved
    DevInq_Add_Length		db  ?	; additional length in bytes
SCSI_DEV_INQUIRY ENDS

BIOS_RMB_Mask		    EQU 10000000B   ; removable media bit mask

;==============================================================================
;		SCSI VXD DATA STRUCTURES AND EQUATES
;==============================================================================

; Device State Structure

SCSI_Device STRUC
    SCSI_Dev_State		dd  ?	; +00h - Device State
    SCSI_Dev_Req_List		dd  ?	; +04h - List of pending requests
    SCSI_Dev_Type		db  ?	; +08h - Peripheral Device Type
    SCSI_Dev_Index		db  ?	; +09h - Peripheral Device Ordinal
    SCSI_Dev_Flags		db  ?	; +0Ah - Device flags (RMB etc.)
    SCSI_Dev_Expected		db  ?	; +0Bh - Expected Result
    SCSI_Dev_Adapter		db  ?	; +0Ch - Adapter Index
    SCSI_Dev_Code		db  ?	; +0Dh - Device Select Code
    SCSI_Dev_PUNLUN		db  ?	; +0Eh - Physical Unit Number
    SCSI_Dev_Status		db  ?	; +0Fh - Device Status
    SCSI_Dev_Timeout		db  ?	; +10h - Timeout value
    SCSI_Dev_SCB_Level		db  ?	; +11h - SCB compatibility version
    SCSI_Dev_Retry_Count	dw  ?	  +12h
SCSI_Device ENDS

; Client installed error handler structure

SCSI_Error_Handler_Struc STRUC
    SCSI_EH_Device		dd  ?	; +00h - ptr to SCSI_Device
    SCSI_EH_Call_Back		dd  ?	; +04h - error handler
SCSI_Error_Handler_Struc ENDS

; Request Structure

SCSI_Request STRUC
    SR_SAB_List 		dd  ?	; +00h - Address of SAB list
    SR_State			dd  ?	; +04h - Current state of the request
    SR_Call_Back		dd  ?	; +08h - Address to call at completion
    SR_SAB_Curr 		dd  ?	; +0Ch - ptr to currently executing SAB
    SR_SCB_Phys 		dd  ?	; +10h - phys. addr. of SCB to execute
    SR_Type			dd  ?	; +14h - type of SCB chain
    SR_Ref_Data 		dd  ?	; +18h - reference data for callback
SCSI_Request ENDS

; SCSI Allocation Block

SAB STRUC
    SAB_SCB_Phys		dd  ?
    SAB_SCB_Lin 		dd  ?
    SAB_TSB_Lin 		dd  ?
    SAB_SG_Phys 		dd  ?
    SAB_SG_Lin			dd  ?
SAB ENDS

; Device Status Flags

; BUSY - The busy state is set when a request has been made and the
;	 handle has been added to a device's outstanding request queue.

SCSI_Dev_Stat_Busy		EQU	00000001b
SCSI_Dev_Stat_Busy_Bit		EQU	0
SCSI_Dev_Stat_Allocated 	EQU	0100000B



;******************************************************************************
;				 M A C R O S
;******************************************************************************

;******************************************************************************
;   SCSI_Trace_Out - output a string prefixed with "SCSI: " to the com port
;------------------------------------------------------------------------------

SCSI_Trace_Out MACRO S, nocrlf
	LOCAL	Str_Off
IFDEF DEBUG
_DATA SEGMENT
Str_Off db	"SCSI: "
	db	S
IFB <nocrlf>
	db	0Ah,0Dh
ENDIF
	db	0
_DATA ENDS

	pushfd
	pushad
	mov	esi, OFFSET32 Str_Off
	VMMcall Out_Debug_String
	popad
	popfd
ENDIF
	ENDM

;******************************************************************************
;   SCSI_Debug_Out - output a string prefixed with "SCSI " to the com port then
;		    break into the debugger
;------------------------------------------------------------------------------

SCSI_Debug_Out MACRO S
	LOCAL	Skip_Int1
IFDEF DEBUG
	pushfd
	SCSI_Trace_Out	 <S>
	VMMcall Test_Debug_Installed
	jz	SHORT Skip_Int1
	int	1
Skip_Int1:
	popfd
ENDIF
	ENDM

;******************************************************************************
;   Validate_Adapter_Index - ensure that an adapter index is valid
;------------------------------------------------------------------------------

Validate_Adapter_Index MACRO
	LOCAL	Index_Okay
IFDEF DEBUG
	bt	SCSI_IO_Vector, edx
	jc	SHORT Index_Okay
	SCSI_Debug_Out "Invalid Adapter Index"
Index_Okay:
ENDIF
	ENDM
