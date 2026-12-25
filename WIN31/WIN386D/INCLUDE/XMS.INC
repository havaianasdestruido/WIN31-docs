;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	xms.inc - XMS version 2.0 equates & structures
;
;   Version:	1.00
;
;   Date:	21-Jul-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   21-Jul-1988 RAP
;
;==============================================================================

GetVersion	    equ 0h
RequestHMA	    equ 1h
ReleaseHMA	    equ 2h
GlobalEnableA20     equ 3h
GlobalDisableA20    equ 4h
LocalEnableA20	    equ 5h
LocalDisableA20     equ 6h
QueryA20	    equ 7h
QueryFreeExt	    equ 8h
AllocateExt	    equ 9h
DeallocateExt	    equ 0Ah
MoveMemory	    equ 0Bh
LockExt 	    equ 0Ch
UnlockExt	    equ 0Dh
GetHandleInfo	    equ 0Eh
ReallocateExt	    equ 0Fh
RequestUpperBlk     equ 10h
ReleaseUpperBlk     equ 11h


QueryXMS    MACRO no_XMS_label
	mov	ax, 4300h
	int	2Fh
	cmp	al, 80h
	jne	no_XMS_label
ENDM

GetXMSctl_func	MACRO
	mov	ax, 4310h
	int	2Fh
ENDM

CallXMS MACRO funcptr, func
	mov	ah, func
	call	dword ptr [&funcptr]
ENDM

; XMS move structure

ExtMemMoveStruct    struc
    Len 	dd  ?	; 32-bit number of bytes to transfer
    SrcH	dw  ?	; Handle of source block
    SrcOff	dd  ?	; 32-bit offset into source
    DstH	dw  ?	; Handle of destination block
    DstOff	dd  ?	; 32-bit offset into destination block
ExtMemMoveStruct    ends
