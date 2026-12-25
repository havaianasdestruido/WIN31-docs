;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:    DESC.INC - Descriptor Table Definitions for 286/386
;
;   Module:   VDMM - Virtual DOS Machine Monitor
;
;   Version:  0.00
;
;   Date:     September 30, 1986
;
;   Author:
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   09/30/86  0.00
;
;******************************************************************************
; --------------------------------------------------
;
; Macros for creating descriptor table entries
;
; --------------------------------------------------




; IDT_ENTRY - for interrupt and task gate definitions in IDT

IDT_ENTRY	macro	sel, off, acc
		dd	off		; offset
		db	0		; word count, unused for trap/int gates
		db	acc		; access rights byte
		dw	sel		; selector
endm

IDT_ENTRY_struc   struc
IDTE_off_lo	dw	?		; offset low
IDTE_off_hi	dw	?		; offset high
IDTE_cnt	db	?		; word count, unused for trap/int gates
IDTE_AR 	db	?		; access rights byte
IDTE_sel	dw	?		; selector
IDT_ENTRY_struc   ends

; IDT32_SETUP - for storing to necessary info for a 32-bit IDT entry
;		this entry must be "fixed up" by switching the high words
;		of the 1st and 2nd dwords.

IDT32_SETUP	MACRO	Proc_Name
		dd	OFFSET DGROUP:Proc_Name
		db	0
		db	D_386INT0
		dw	VMM_CSEL
		ENDM


; GDT_ENTRY - for static initialisation of GDT entries

GDT_ENTRY	macro	BaseLow, BaseHi, Size, Access
		dw	Size - 1	; segment limit
		dw	BaseLow 	; low word of 24 bit base address
		db	BaseHi		; high byte of base address
		db	Access		; access rights byte
		dw	0		; reserved, must be 0 for 386
endm

GDT_32ENTRY	macro	Base0, Base16, Lim0, Access, GSLim16
		dw	Lim0 - 1	; low word of 20 bit segment limit
		dw	Base0		; low word of 32 bit base address
		db	Base16		; 3rd byte of base address
		db	Access		; access rights byte
		db	GSLim16 	; Granularity, Size & Hi nibble of limit
		db	0		; 4th byte of base address
endm


; LDT_ENTRY - for static initialisation of LDT entries

LDT_ENTRY	macro	BaseLow, BaseHi, Size, Access
		dw	Size - 1	; segment limit
		dw	BaseLow 	; low word of 24 bit base address
		db	BaseHi		; high byte of base address
		db	Access		; access rights byte
		dw	0		; reserved, must be 0 for 386
endm
