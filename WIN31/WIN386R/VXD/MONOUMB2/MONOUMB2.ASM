PAGE 58,132
;******************************************************************************
TITLE MonoUMB2 -- VDD2 device problem work around device to fool old VDDs
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1992
;
;   Title:	MonoUMB2 -- Hooks the VDD2_Get_Version service and
;			    makes it work right by fooling the VDD into
;			    not claiming the MONOChrome adapter region.
;			    This allows a UMB in the MONOChrome region
;			    for LIM/UMBulators (like QEMM) that load the
;			    LoadHi VxD on WIN386 versions >= 3.10 but
;			    its VDD2_Get_Version service doesn't function
;			    properly because the LoadHi VxD "UMB Setup"
;			    functionality is disabled.
;
;			    NOTE that this device IS NOT a VDD2 device.
;			    It is a generic device. It does not want to
;			    replace the VDD2, just modify its operation.
;
;   Version:	1.00
;
;   Date:	12-Jan-1992
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;    01-12-1992 ARR Original
;
;==============================================================================
;
;   DESCRIPTION: See Title ABove
;
;******************************************************************************

	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************



	.XLIST
	INCLUDE VMM.Inc
	.LIST

	INCLUDE VDD2.Inc

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

;
; Our init order is VTD_Init_Order. This makes us init AFTER the true LoadHi
; VxD which is VMM_Init_Order, but before the VDD who has VDD_Init_Order.
; It isn't too important which one we pick as long as it is > VMM_Init_Order
; and < VDD_Init_Order.
;

Declare_Virtual_Device MonoUMB2, 1, 0, MonoUMB2_Control, Undefined_Device_ID, VTD_Init_Order

;******************************************************************************
;				 E Q U A T E S
;******************************************************************************

;******************************************************************************
;			     S T R U C T U R E S
;******************************************************************************

;******************************************************************************
;			   F L A G   E Q U A T E S
;******************************************************************************


;******************************************************************************
;		   I N I T I A L I Z A T I O N	 D A T A
;******************************************************************************

VxD_IDATA_SEG

; define a copyright string

MS_CopyRight		db	'(C) Copyright MICROSOFT Corp., 1992',0
MonoUMB2_Device_Name	db	'LoadHi',0,0

VxD_IDATA_ENDS

;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VxD_DATA_SEG

Real_VDD2_Get_Version	dd	0

VxD_DATA_ENDS

VxD_ICODE_SEG

;----------------------------------------------------------------------------;
; MonoUMB2_Sys_Critical_Init:						     ;
;									     ;
; Entry:								     ;
;	 EDX  - Device reference data					     ;
;	 EBX  - SYS VM handle						     ;
;	 EBP  - Client register frame for SYS VM			     ;
;									     ;
; Action:								     ;
;	 Hook the VDD2_Get_Version service				     ;
;									     ;
; Exit:									     ;
;	None								     ;
; Uses:									     ;
;----------------------------------------------------------------------------;
BeginProc MonoUMB2_Sys_Critical_Init

	mov	eax, VDD2_Get_Version
	mov	esi, OFFSET32 MonoUMB2_Get_Version

	VMMcall Hook_Device_Service

	mov	[Real_VDD2_Get_Version],esi
    ;
    ; Note we return with carry set by Hook_Device_Service. If we
    ;	were unable to hook the service, we do not load, else we
    ;	load.
    ;
	ret

EndProc MonoUMB2_Sys_Critical_Init

VxD_ICODE_ENDS

;******************************************************************************
;	       D E V I C E   C O N T R O L   P R O C E D U R E
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   MonoUMB2_Control
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Control call ID
;
;   EXIT:
;	If carry clear then
;	    Successful
;	else
;	    Control call failed
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc MonoUMB2_Control,PUBLIC

	Control_Dispatch Sys_Critical_Init, MonoUMB2_Sys_Critical_Init
	clc					; Ignore other control calls
	ret

EndProc MonoUMB2_Control

;----------------------------------------------------------------------------;
; MONOUMB2_Get_Version: 						     ;
;									     ;
;   DESCRIPTION:							     ;
;	MonoUMB2 VxD hooks the VDD2_Get_Version service to make it return    ;
;	the right stuff to cause the VDD to not claim the monochrome region. ;
;									     ;
;   ENTRY:								     ;
;	None								     ;
;									     ;
;   EXIT:								     ;
;	EAX != 0							     ;
;	ESI -> device name string					     ;
;	Carry Clear							     ;
;									     ;
;   USES:								     ;
;	FLAGS,EAX,ESI							     ;
;									     ;
;----------------------------------------------------------------------------;
BeginProc MonoUMB2_Get_Version

	call	[Real_VDD2_Get_Version]
	jnc	short OkRet
    ;
    ; Existing VDD2's get version didn't resond, replace function
    ;
	mov	esi,OFFSET32 MonoUMB2_Device_Name
	mov	eax, 200h
	clc
OkRet:
	ret

EndProc MonoUMB2_Get_Version

VxD_CODE_ENDS

END
