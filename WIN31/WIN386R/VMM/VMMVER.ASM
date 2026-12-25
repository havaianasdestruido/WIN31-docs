PAGE 58,132
;******************************************************************************
TITLE VMMVER.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	VMMVER.ASM - VMM Get Version service and DDB decl
;
;   Version:	2.00
;
;   Date:	12-Mar-1990
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   12-Mar-1990 ARR Split off from VMTRAP.ASM to make it smaller
;
;==============================================================================

	.386p

;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	Create_VMM_Service_Table EQU 1		; VMMSys will build VMM_Service
						; table for dyna links

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSys.Inc
	.LIST

Declare_Virtual_Device VMM, <DDK_Version SHR 8>, <DDK_Version AND 00FFh>, VMM_Control, VMM_Device_ID, 0

PURGE Declare_Virtual_Device

VMM_CODE_SEG

	EXTRN	VMM_Control:NEAR		; (SYSCTRL.ASM)

VMM_CODE_ENDS

VMM_DATA_SEG

VMM_DATA_ENDS


VMM_DATA_SEG

VMM_DATA_ENDS



VMM_ICODE_SEG

VMM_ICODE_ENDS

;******************************************************************************

VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   Get_VMM_Version
;
;   DESCRIPTION:
;	This service returns the Windows/386 VMM version.
;
;   ENTRY:
;	None
;
;   EXIT:
;	AH = Major version number (3)
;	AL = Minor version number (10)
;	ECX = DEBUG Development revision number
;	Carry flag clear
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_VMM_Version, Async_Service

	mov	eax, DDK_Version
IFDEF DEBUG
	mov	ecx, 103	; BUILD - CHANGE THIS LINE
ELSE
	xor	ecx, ecx
ENDIF
	clc
	ret

EndProc Get_VMM_Version

VMM_CODE_ENDS

	END
