PAGE	58,132
;******************************************************************************
TITLE	V86TRANS - Messages for V86MMGR device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   V86TRANS - Messages for V86MMGR device
;
;   Version:  1.00
;
;   Date:     Jan 31, 1989
;
;   Author:   ARR
;
;******************************************************************************
;
;   CHANGE LOG:
;     DATE     VERSION	   Description
;   --------  --------	  --------------------------------------------------
;   01/31/89  1.00	  Original
;
;******************************************************************************

	.386p

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc

VxD_DATA_SEG

	public	EMM_Exit_Err

BeginMsg
;
; Printed when the EMM driver cannot allow normal exit back to DOS
;   because the EMM state cannot be exported back the the previous
;   EMM driver (EMM386) properly
;
EMM_Exit_Err	db	"ERROR: Cannot return to MS-DOS due to the state of the "
		db	"expanded-memory driver. You need to restart your computer.",0

EndMsg

VxD_DATA_ENDS

VxD_IDATA_SEG
	public	Unknown_EMM_Err
	public	INIIgnoreEMM
	public	ININoEMMDrv
	public	INIEMMSize
	public	INIEMMPF
	public	XMS_Init_Err
	public	XMS_UMB_Err
	public	XMS_UMB_ErrMono
	public	MonoGagSeg
	public	NotMonoGagSeg
	public	MyVDD_2nd_Ini
	public	EMM_Init_Err
	public	EMMExStrng
	public	EMMInStrng
	public	EMMSYSLimit
	public	EMMSYSReq
	public	EMMSYSLocked
	public	XMSSYSLimit
	public	XMSSYSReq
	public	XMSSYSLocked
	public	ForcePageFrame
	public	FourKExStrng
	public	FourKInStrng
	public	INIBackFill
	public	INIAllXMSLocked
	public	INIAllEMSLocked
	public	Xlat_Buff_Size_String
	public	INIDoLastChanceScan
	public	INIUMBInitCalls
	public	INIA20EnableCnt
	public	Token_Ring_Search_Str
	public	Token_Chk_Net_Str

BeginMsg
;
; Printed when an EMM driver that we know nothing about is detected.
;
; This can be overriden with "IGNOREINSTALLEDEMM=YES" DANGEROUS!!!!!!
;
Unknown_EMM_Err db	"ERROR: Unsupported expanded-memory driver already installed. "
		db	"Remove the driver from CONFIG.SYS.",0
;
; This message gets printed if the WIN386 XMS driver cannot find the resident
; XMS driver or if it is not possible to install the XMS driver WIN386 hook
; because of inability to set up the global device header needed.
;
XMS_Init_Err	db	"ERROR: Cannot install the 386 enhanced mode XMS driver.",0

;
; These errors occurs when there is an Assign Pages comflict with some other
; VxD.
;
XMS_UMB_Err	db	"Windows cannot set up an upper memory block at segment "
NotMonoGagSeg	db	"xxxx.",13,10
		db	"Exclude this address space by using the syntax of your memory manager.",13,10
		db	"For more information see the README.WRI file. Type WIN /S to start",13,10
		db	"Windows in standard mode and choose the Read Me icon.",0

XMS_UMB_ErrMono db	"Windows cannot set up an upper memory block at segment "
MonoGagSeg	db	"xxxx.",13,10
		db	"Exclude this address space by using the syntax of your memory manager.",13,10
		db	"For more information see the README.WRI file. Type WIN /S to start",13,10
		db	"Windows in standard mode and choose the Read Me icon.",0

MyVDD_2nd_Ini  db "DualDisplay", 0
;
; This message gets printed if the WIN386 EMM driver could not be installed
; because the device could not get hooked into the DOS device chain. This
; message CAN be overriden with "NOEMMDRIVER=YES"
;
; Also used if real mode init has trouble trying to detect EMM386 driver.
; This failure CANNOT be overriden with "NOEMMDRIVER=YES".
;
EMM_Init_Err	db	"ERROR: Cannot install the 386 enhanced mode expanded-memory driver.",0

;************************************************************************
;
; SYSTEM.INI things....
;
;
; This defeats the Unknown_EMM_Err (very dangerous). The intended use
;   of this is to allow the WIN386 EMM driver to "load over" an existing
;   EMM driver which is not CEMM or MEMM and replace its function. It had
;   better be true that no EMM handles are allocated by this other driver.
;
INIIgnoreEMM	db	"IGNOREINSTALLEDEMM",0
;
; This is an alternate way to do EMMSIZE=0 with this important difference:
;
;   EMMSIZE = 0 causes WIN386 to Install an EMM driver in the system
;	which doesn't do much of anything (since no memory can be allocated).
;
;   NOEMMDRIVER = YES causes WIN386 to NOT install its EMM driver at all.
;	NOTE that it is an INVALID ASSUMPTION that this will allow some
;	other sort of EMM driver to work with WIN386, it might, but that
;	is EXTREAMLY doubtful.
;
;   NOEMMDRIVER = NO causes WIN386 to install its EMM driver regardless
;	of other considerations. Normally, WIN386 3.10 will NOT install
;	the EMM driver on systems which do not have room for the LIM 3.20
;	page frame, this setting allows this to be overridden.
;
;   NOEMMDRIVER = Not present in SYSTEM.INI. This causes "default" behavior.
;	If room for 3.20 page frame, EMM driver installed, else no EMM driver.
;
ININoEMMDrv	db	"NOEMMDRIVER",0
;
; Sets maximum global size of EMM in K
;
INIEMMSize	db	"EMMSIZE",0
;
; Forces a LIM 3.20 frame at specified address. ONLY WORKS WHEN A SUITABLE
;     LIM 3.20 WINDOW IS NOT FOUND. It is IGNORED in all other cases. This
;     thing does NOT provide a general way to force a page frame at a specified
;     address. All it does is provide a way to FORCE a 3.20 frame on a machine
;     that would normally not have one at all. EMMINCLUDE is a better way
;     to force regions to be used for EMM.
;
;     WARNING: Forcing a page frame is a very risky thing to do. You WILL
;	be overlaying something which presumably it is there for a reason.
;
INIEMMPF	db	"EMMPAGEFRAME",0
;
; Excludes a region of V86 address space from use by the V86MMGR
;
;   16K granular on 16K boundaries.
;
EMMExStrng	db	"EMMEXCLUDE",0
;
; Includes a region of V86 address space for use by the V86MMGR. Overrides
;   normal memory detection logic. Quite dangerous.
;
;   16K granular on 16K boundaries.
;
EMMInStrng	db	"EMMINCLUDE",0
;
; These are aliases for EMMINCLUDE and EMMEXCLUDE which are 4k granular
;   instead of 16k granular.
;
;   4K granular on 4K boundaries.
;
FourKExStrng	  db	  "RESERVEDHIGHAREA",0
FourKInStrng	  db	  "USEABLEHIGHAREA",0
;
; EMS or XMS calls made by a V86 application can result in paging activity.
;   In the usual paging file situation where we are paging through DOS or
;   INT 13 this means that during this time, while we're in the middle
;   of an EMS or XMS call, interrupts get enabled. If there is a V86 guy
;   who is making EMS/XMS calls at interrupt time, this can cause the EMS/XMS
;   driver to be re-entered at a non-reentrant place (the paging code is also
;   non-reentrant). NOTE that fastdisk paging doesn't have this problem.
;   ALSO NOTE that the XMS driver, and the associated XMS apps, are much less
;   suseptable to this problem.
;
;   The work around for this is to make all EMS or XMS memory LOCKED, so
;   that access to the EMS/XMS memory never results in paging activity.
;
;   These variables allow the "EMS Locked" or "XMS Locked" bit in individual
;   PIF files to be overridden so that the EMS or XMS Locked bit is ALWAYS
;   set.
;
;   The default for these variables is FALSE.
;
INIAllXMSLocked db	"ALLXMSLOCKED",0
INIAllEMSLocked db	"ALLEMSLOCKED",0
;
; The following vars perform the equivalent of the XMS and EMS memory PIF
;   settings for the SYS VM
;
EMMSYSLimit	db	"SYSVMEMSLIMIT",0
EMMSYSReq	db	"SYSVMEMSREQUIRED",0
EMMSYSLocked	db	"SYSVMEMSLOCKED",0
XMSSYSLimit	db	"SYSVMXMSLIMIT",0
XMSSYSReq	db	"SYSVMXMSREQUIRED",0
XMSSYSLocked	db	"SYSVMXMSLOCKED",0

;
; This System.Ini entry can be used to force the mapping buffers into
; low memory if it would be necessary to use the 64K EMS page frame
; to place the buffers in high memory. The default for this entry is
; NO so if required, the V86MMGR will use the EMS page frame for mapping
; buffers.
;
ForcePageFrame	db	"RESERVEPAGEFRAME", 0

;
; WIN386 tries to issue XMS UMB calls during its initialization. Some
;   LIMulators do not support these calls properly if they are made
;   after WIN386 starts up in protected mode. The 3.00 V86MMGR didn't
;   make these calls and some LIMulator folks do not correctly return
;   errors on these calls they don't support after WIN386 starts.
;   The QEMM LIMulator (QEMM386) version 5.11 has this problem.
;
;   DEFAULT = TRUE
;
;   Setting this to FALSE tells the V86MMGR to not make these UMB
;   calls and continue operation as if there are no UMBs around.
;
INIUMBInitCalls db	"XMSUMBINITCALLS",0

;
; In the case of a global HMA user, the WIN386 real mode loader computes
;   the A20 enable count. The way 3.10 does this is different than the
;   way 3.00 did this because the old way had a bug in it. This causes
;   no problems with HIMEM.SYS and other LIMulator's XMS drivers, but
;   some LIMulator folks messed up and don't handle this new computation
;   properly. Typically, the count is computed as 0, but it should be
;   1. This var allows the Global_A20_Enable_Count to be set to the
;   value specified, which should be either 0 or 1. The Turbo EMS
;   LIMulator version 6.00 has this problem.
;
;   The default is the value that the loader computes.
;
INIA20EnableCnt db	"A20ENABLECOUNT",0

;
; This variable allows partial control of the performance of low memory
; backfill by the V86MMGR. Backfill is the "filling in" of memory below
; 640k. The intent of this is to support machines which have less than
; 640k of base memory. There are three states.
;
;	PERFORMBACKFILL = ON
;	PERFORMBACKFILL = OFF
;	PERFORMBACKFILL not specified in SYSTEM.INI (AUTO MODE)
;
; The default value is OFF, but note that the usual behavior is AUTO
; because this string is NOT PRESENT in SYSTEM.INI.
;
; AUTO - Backfill will be performed IF AND ONLY IF all of the following
;	 conditions are true:
;
;	End of DOS memory must be below or = 9000:0
;	End of DOS memory must be on a 64k boundary
;	Memory from End of DOS memory up to A000:0 , or the first EBIOS page
;	    must be empty, unoccupied address space.
;	DOSMGR device indicates backfill is allowed. This has to do with
;	    the support of HIGH DOS in DOS 5.00. If HIGH DOS is running
;	    on the machine, the machine cannot be backfilled because DOS
;	    does not know how to manage a change in the amount of low
;	    DOS memory when HIGH DOS is set up.
;
; ON  - Backfill will be performed IF AND ONLY IF all of the following
;	 conditions are true:
;
;	End of DOS memory must be below A000:0
;	DOSMGR device indicates backfill is allowed. This has to do with
;	    the support of HIGH DOS in DOS 5.00. If HIGH DOS is running
;	    on the machine, the machine cannot be backfilled because DOS
;	    does not know how to manage a change in the amount of low
;	    DOS memory when HIGH DOS is set up.
;
; OFF - Backfill will not be performed.
;
INIBackFill	db	"PERFORMBACKFILL",0

;
;   This system.ini entry specifies the size of the buffer used to map
;   DOS calls from protected to V86 mode in KB. Default is 8K.
;
Xlat_Buff_Size_String	db  "XlatBufferSize", 0


;
;   This system.ini entry is used by the memory scan code to determine the
;   number of transitions necessary for the last-chance ROM detection
;   mechanism to determine that a page of memory contains ROM. It is a
;   decimal numeric value that specifies the number of times dword transitions
;   that must be present in a page for it to be considered a ROM. A value of
;   zero disables the last-chance ROM scan entirely. Valid values range from
;   1 to 1023. The default value is 20.
;
INIDoLastChanceScan db "ROMScanThreshold", 0
;
; Tells V86MMGR whether to search for a token ring
; network adapter on machines with IBM PC/AT (R)
; architecture. Disable this setting if you are not
; using a token ring card and the search interferes
; with another device.
;
; DEFAULT
;	If an MCA machine, HARD WIRED to FALSE
;	else
;	  If there is a non-null "network=" setting in the [386ENH]
;	  section of SYSTEM.INI, the default is TRUE, else the default
;	  is FALSE (no network installed for Windows).
;
Token_Ring_Search_Str	db  "TokenRingSearch", 0
Token_Chk_Net_Str	db  "network",0

EndMsg



VxD_IDATA_ENDS

VxD_REAL_INIT_SEG

	public	Disable_EMM_Err
	public	EMM_Handles_Err
	public	EMM_Init_Err_RM

BeginMsg
;
; Printed when CEMM or MEMM EMM LIMULATOR devices are found, but they
;   cannot be disabled.
;
; NOTE that you CANNOT override this with "IGNOREINSTALLEDEMM=YES"
;
Disable_EMM_Err db	13,10,"ERROR: Cannot disable the installed 386 expanded-memory driver.",13,10,'$'
;
; Printed when CEMM or MEMM EMM LIMULATOR devices are found, but they
;   cannot be disabled because there are some handles allocated.
;
; NOTE that you CANNOT override this with "IGNOREINSTALLEDEMM=YES"
;
EMM_Handles_Err db	13,10,"ERROR: Applications are already using expanded memory.",13,10,'$'

EMM_Init_Err_RM db	13,10,"ERROR: Cannot install the 386 enhanced mode expanded-memory driver.",0

EndMsg
VxD_REAL_INIT_ENDS


	END
