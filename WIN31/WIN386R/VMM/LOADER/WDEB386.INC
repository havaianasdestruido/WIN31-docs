;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;  Real mode Debugger services:
;
;

D386_Identify	    equ 43h	; returns debugger identification, if debugger
				; loaded
D386_Id 	    equ 0F386h


D386_Prepare_PMode  equ 44h	; partially prepare for protected mode operation
				; a pointer to a procedure is returned so that
				; the IDT can also be set in protected mode
				; INPUT:
				;   AL	0  - retail version of Win386
				;	1  - debugging version
				;   BX	a valid selector that gives access
				;	to all of memory
				;   CX	first of 2 selectors reserved for
				;	WDeb386 to use
				;   DX	is GDT selector
				;   DS:SI pointer to working copy of GDT
				;   ES:DI pointer to working copy of IDT
				;
				; RETURN:
				;   ES:EDI points to a protected mode procedure
				;   (selector:offset32) that can be called
				;   to set the IDT when it has been created.
				;   This protected mode procedure takes a
				;   pointer to the PMode IDT in ES:EDI.

D386_Load_Segment   equ 50h	; defines the actual segment/selector for a
				; loaded segment to allow for symbol processing
				; INPUT:
				;  AL segment type   0	- code selector
				;		     1	- data selector
				;		    10h - code segment
				;		    11h - data segment
				;		    40h - code segment & selector
				;		    41h - data segment & selector
				;		    80h - device driver code seg
				;		    81h - device driver data seg
				;  If AL < 80h then
				;    BX segment #
				;    CX actual segment/selector
				;    DX actual selector  (if 40h or 41h)
				;    ES:DI pointer to module name
				;  Else
				;    ES:DI points to D386_Device_Params struc
				;
				; RETURN:
				;    AL = 1, if successful, else 0

;
; D386_Load_Segment type equates:
;
ST_code_sel	equ 0		; code selector
ST_data_sel	equ 1		; data selector
ST_code_seg	equ 10h 	; code segment
ST_data_seg	equ 11h 	; data segment
ST_dual_code	equ 40h 	; code segment and selector
ST_dual_data	equ 41h 	; data segment and selector
ST_device_code	equ 80h 	; device driver code segment
ST_device_data	equ 81h 	; device driver data segment


;
; D386_Load_Segment device load parameters structure
;
D386_Device_Params STRUC
DD_logical_seg	dw  ?	; logical segment # from map
DD_actual_sel	dw  ?	; actual selector value
DD_base 	dd  ?	; linear address offset for start of segment
DD_length	dd  ?	; actual length of segment
DD_name 	df  ?	; 16:32 ptr to null terminated device name
DD_sym_name	df  ?	; 16:32 ptr to null terminated symbolic
			; module name  (i.e. Win386)
DD_alias_sel	dw  ?	; alias selector value (0 = none)
D386_Device_Params ENDS
