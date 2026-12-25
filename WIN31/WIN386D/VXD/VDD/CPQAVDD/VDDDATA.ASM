;******************************************************************************
;
;VDDDATA - Virtual Display Device Data
;
;   Author: MDW
;
;   (C) Copyright MICROSOFT Corp. 1986, 1987, 1988
;
;   February, 1988
;
;DESCRIPTION:
;	Contains data local to VDD, global to various VDD modules.
;
;******************************************************************************

	.386p

	INCLUDE VMM.Inc
	INCLUDE ega.inc

VxD_DATA_SEG

;******************************************************************************
; Global VDD data
;

PUBLIC	Vid_VM_Handle
PUBLIC	Vid_VM_Handle2
PUBLIC	Vid_VM_HandleRun
PUBLIC	Vid_Flags
PUBLIC	Cpq_Flags

Vid_VM_Handle	    dd	?	; Handle of VM attached to 1st EGA(&CRT)
Vid_VM_Handle2	    dd	?	; Handle of VM attached to 2nd EGA
Vid_VM_HandleRun    dd	?	; Handle of VM running on EGA
Vid_Flags	    dd	?	; global flags
Cpq_Flags	    db	0	; COMPAQ specific flags

;******************************************************************************
; Control block offset for VDD
;
	ALIGN 4h
PUBLIC	VDD_CB_Off
VDD_CB_Off  DD	?

;******************************************************************************
;
; Time-out frequency for window updates
;
PUBLIC	VDD_Win_Update_Time
VDD_Win_Update_Time DD	?


;******************************************************************************
;
; VDD_Initial_Text_Rows - INI variable value
;
PUBLIC	VDD_Initial_Text_Rows
VDD_Initial_Text_Rows DB ?

;******************************************************************************
; A instance data offset of interest
;
;	 ALIGN 4h
;PUBLIC  VDDSzInstOff
;VDDSzInstOff	 DD  ?			     ; Offset in instance buf to VRAM sz
;
;******************************************************************************

VxD_DATA_ENDS

END
