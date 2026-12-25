;****************************************************************************
; 
; VPOWERD.Inc	- Definitions for the VPOWERD
;
; (C) Copyright Intel Corporation. 1991-92
;
; Use:
;	To be included in VPOWERD.asm
;
;****************************************************************************


;****************************************************************************
; The next three entries should be part of vmm.inc
; Note:
; Remove the next three entries once they are added to VMM.INC
Power_Event		EQU	0001Ah		; Power Event System Control
						; call
VPOWERD_Device_ID	EQU	00026h		; Device ID for VPOWERD
VPOWERD_Init_Order	EQU	001000000h	; Low device init order
;****************************************************************************


PWR_OK			EQU	0
PWR_FAIL		EQU	-1h

; APM BIOS function codes
INSTALLATIONCHECK	EQU	5300h		; APM Installation check
APM32BITCONNECT		EQU	5303h		; 32-Bit interface connect
APMDISCONNECT		EQU	5304h		; Disconnect APM BIOS interface
APM_BIOS_CPUIDLE	EQU	5305h		; CPU Idle fuction


SYSTEMBIOS		EQU	0h
POWERMANAGEMENT		EQU	'PM'

APM32BITBIOSSUPPORT	EQU	2h

SEGMENTLIMIT		EQU	0ffffh		; 64k
DESCTYPECODE     	EQU	09Ah		; Corresponds to bits 8:15 of
						; high DWORD of the descriptor
						; P - Present bit     - 1
						; DPL                 - 00
						; Application Seg     - 1
						; Segment Type - Code - 1
						; Non Conforming      - 0
						; Read Only	      - 1
						; Not Accessed	      - 0

DESCTYPEDATA     	EQU	092h		; Corresponds to bits 8:15 of
						; high DWORD of the descriptor
						; P - Present bit     - 1
						; DPL                 - 00
						; Application Seg     - 1
						; Segment Type - Data - 0
						; Expand Down         - 0
						; Read/Write          - 1
						; Not Accessed	      - 0

DESCSIZE32BITCODE	EQU	040h		; Upper 4 bits Corresponds to
						; bits 20:23 of high DWORD of
						; descriptor.
						; G Bit               - 0
						; D Bit (32-bit seg)  - 1 
						; Reserved            - 0
						; AVL                 - 0

