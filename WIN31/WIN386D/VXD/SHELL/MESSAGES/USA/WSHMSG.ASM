PAGE	56,132
;******************************************************************************
TITLE	WSHMSG -- Massages for WSHELL
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	Message texts for WSHELL
;
;   Version:	2.00
;
;   Date:	2-17-88
;
;   Author:	ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   05-Mar-1989 ARR	Original
;
;==============================================================================
;******************************************************************************
;
;******************************************************************************
	.386p


;******************************************************************************
;				P U B L I C S
;******************************************************************************

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc

;******************************************************************************
;			     E X T E R N A L S
;******************************************************************************

;******************************************************************************
;		    I N I T I A L I Z A T I O N   D A T A
;******************************************************************************

;******************************************************************************
;			     L O C A L	 D A T A
;******************************************************************************

;******************************************************************************
;				 M A C R O S
;******************************************************************************


;******************************************************************************
;	  E X T E R N A L   I N T E R F A C E	P R O C E D U R E S
;******************************************************************************


VxD_IDATA_SEG
	public	SYSVMLocked
	public	Win_Max_Mem_Size_Str
	public	Win_Min_Mem_Size_Str
	public	Win_Exclusive_Str
	public	All_Exclusive_Str

BeginDoc
;************************************************************************
;
; SYSTEM.INI things....
;
; The following var perform the equivalent of the Application Locked PIF
;   setting for the SYS VM
;
SYSVMLocked		db	"SYSVMV86LOCKED",0
;
; These VARs set the size of the V86 space in the SYS VM. NOTE THAT
;   THIS SIZE IS THE SIZE OF THE ACTUAL "USEABLE BY WINDOWS" SPACE
;   NOT THE TOTAL SIZE OF THE VM LIKE IT WAS IN PREVIOUS VERSIONS!!!!!
;
;   The special value of -1 means "as large as possible". This value
;   behaves just like the KB Desired field in a PIF file and effectively lets
;   you set KB Desired for the SYS VM.
;
;   The default value is -1
;
Win_Max_Mem_Size_Str	db	"WindowMemSize", 0
;
;   The special value of -1 means "as large as possible". This value
;   behaves just like the KB Required field in a PIF file and effectively lets
;   you set KB Required for the SYS VM.
;
;   The default value is 256
;
Win_Min_Mem_Size_Str	db	"WindowKBRequired", 0
;
;   This setting allows the SYS VM to be set exclusive when we start.
;   It is a boolean
;
;   default is FALSE
;
Win_Exclusive_Str	db	"WinExclusive", 0
;
;   This setting allows forcing of ALL apps being exclusive overriding
;   all other settings and disabling ability to Window or turn off exclusive
;   bit.
;
;   default is FALSE
;
All_Exclusive_Str	db	"AllVMsExclusive", 0

EndDoc

VxD_IDATA_ENDS

VxD_DATA_SEG
	public	WSH_Hot_Key_Prob

BeginMsg
;
; The following is the messages put up when the VM specifc hot key
;   specified in the PIF file cannot be defined.
;

WSH_Hot_Key_Prob db "There was an error defining the application shortcut key for this application.",0

EndMsg


VxD_DATA_ENDS

VxD_CODE_SEG

VxD_CODE_ENDS

	END
