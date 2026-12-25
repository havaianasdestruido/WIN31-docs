;******************************************************************************
;  DNLOCAL.INC - EQUATES AND STRUCTURES FOR DOSNET DEVICE
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990, All rights reserved
;
;   Module:   DNLOCAL.INC - Include file for DOSNET device
;
;   Version:  1.00
;
;   Date:     Jun 9, 1989
;
;   Author:   ARR
;
;******************************************************************************
;
;   CHANGE LOG:
;     DATE     VERSION	   Description
;   --------  --------	  --------------------------------------------------
;   06/09/89  1.00	  Original
;   11/29/89  1.01	  Global drives update
;
;******************************************************************************

;
; DOSNET Control block structure
;
DN_Control_Blk_Struc STRUC

DN_CB_EventHandle    dd 	0	    ; != 0 if Update event is scheduled
					    ;	 on this VM
DN_CB_RefDataList    dd 	26 DUP(0)   ; Pointers to DN_I21_TailStruc of
					    ;	 drive updates
DN_Control_Blk_Struc ENDS

;
; This structure is allocated and associated with a specific NET USE
;   call. It indicates what the call is doing.
;
DN_I21_TailStruc STRUC

Net_FSC 	db	(SIZE VMDA_FileSysChng) DUP (?)

NDrive		dd	?	; 0 = A drive number
				;   == -1 for special GLOBAL UPDATE case
nDrives 	dd	?	; This field is only used if nDrive == -1
				;   it is a bit field which indicates which
				;   drives (CDSs) need updating. Bit 0 = A:
RETFlag 	dd	?	;  0 is NETUSE ret
				;  1 is NETUNUSE ret
CDS_Buffer	dd	?	; Buffer for CDS(s)

RefDataCnt	dd	?	; Reference count of outstanding updates

DN_I21_TailStruc ENDS

;
; structure specific to LANMAN APIs
;
use_info_1	STRUC

ui1_local	db	(8+1) DUP(?)
ui1_pad_1	db	?
ui1_remote	dd	?
ui1_password	dd	?
ui1_status	dw	?
ui1_asg_type	dw	?
ui1_refcount	dw	?
ui1_usecount	dw	?

use_info_1	ENDS
