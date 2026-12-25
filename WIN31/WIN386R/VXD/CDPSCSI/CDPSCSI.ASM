PAGE 58,132
;******************************************************************************
TITLE CDPSCSI.ASM - Hack for Columbia Data Products SCSI hard drive
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990.  All rights reserved.
;
;   Module:   CDPSCSI.ASM - Hack for Columbia Data Products SCSI hard drive
;
;   Version:  1.00
;
;   Date:     15.Nov.89
;
;   Author:   RP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;
;==============================================================================
	.386p


;******************************************************************************
;			L O C A L   C O N S T A N T S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE VDMAD.Inc
	INCLUDE Debug.Inc
	.LIST


;******************************************************************************
;		V I R T U A L	D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device CDPSCSI, 1, 0, CDPSCSI_Control, Undefined_Device_ID, Undefined_Init_Order



VxD_DATA_SEG
VxD_DATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   CDPSCSI_Sys_Critical_Init
;
;
;------------------------------------------------------------------------------

BeginProc CDPSCSI_Sys_Critical_Init

	mov	eax, 6				; DMA chn #6
	mov	esi, OFFSET32 CDPSCSI_Handler
	VxDCall VDMAD_Virtualize_Channel

	clc					; No error
	ret

EndProc CDPSCSI_Sys_Critical_Init

VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   CDPSCSI_Control
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc CDPSCSI_Control

	Control_Dispatch Sys_Critical_Init, CDPSCSI_Sys_Critical_Init
	clc
	ret

EndProc CDPSCSI_Control


;******************************************************************************
;
;   CDPSCSI_Handler
;
;   DESCRIPTION:    Handles the virtualization of DMA Channel #6
;
;   ENTRY:	    EAX = DMA handle
;		    EBX = VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================
BeginProc CDPSCSI_Handler

	VxDCall VDMAD_Get_Virt_State	; ESI = linear address
					; ECX = count
					; DL/DH = mode/flags

	test	dl, DMA_masked		;Q: channel masked?
	jnz	short dh_masked 	;   Y: must have just been masked, so
					;      free the buffer/region

	VxDjmp	VDMAD_UnMask_Channel

dh_masked:
	VxDjmp	VDMAD_Mask_Channel

EndProc CDPSCSI_Handler


VxD_CODE_ENDS


;******************************************************************************
;******************************************************************************
;
; Real mode initialization code
;
;******************************************************************************

VxD_REAL_INIT_SEG

BeginProc cdp_init

	mov	ax, 0100h	    ; use CDP int 11 multiplex to check
	mov	si, 6A6Ah	    ; to see if they are installed
	xor	di, di
	int	11h

	xor	bx, bx
	xor	si, si
	xor	edx, edx

	cmp	di, 6A6Ah	    ;Q: CDP SCSI driver installed?
	jne	short no_load	    ;	N:
	cmp	ah, 33h 	    ;Q: version 3.35 or earlier?
	ja	short no_load	    ;	N:

%OUT check smartdrv to ensure that double buffering is turned on

	mov	ax, Device_Load_Ok
	jmp	short load_it

no_load:
	mov	ax, Abort_Device_Load OR No_Fail_Message
load_it:
	ret

EndProc cdp_init


VxD_REAL_INIT_ENDS

	END
