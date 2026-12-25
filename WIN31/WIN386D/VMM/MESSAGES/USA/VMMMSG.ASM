PAGE 58,132
;******************************************************************************
TITLE VMMMSG - Messages for Virtual Machine Manager
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	VMMMSG - Messages for Virtual Machine Manager
;
;   Version:	1.00
;
;   Date:	22-Jul-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   22-Jul-1988 RAL ORIGINAL
;   30-Jan-1989 RAL Removed dead message for Win86.Com
;   06-Jul-1990 MHG Added MaxTimeSliceFactor string
;   21-Aug-1990 AC  Added the string 'szMaxBps'
;
;==============================================================================

	.386p

	PUBLIC	Win386_Prg_Name
	PUBLIC	Boolean_True_Values
	PUBLIC	Boolean_False_Values
	PUBLIC	WinDir_Str
	PUBLIC	Path_Str

	PUBLIC	Time_Slice_String
	PUBLIC	Sys_VM_Priority_String
	PUBLIC	Def_Unlock_String

	PUBLIC	TS_Force_Excl_Msg
	PUBLIC	TS_Force_Sys_VM_Msg
	PUBLIC	TS_Sys_Excl_Msg
	PUBLIC	TS_Sys_Reset_Bkgd_Msg

	PUBLIC	Sys_ROM_BP_String

	PUBLIC	Loadall_Error_Msg
	PUBLIC	Insuff_Mem_Error_Msg
	PUBLIC	Default_Error_Msg
	PUBLIC	MMGR_Fatal_Nest_Fault

	public	MMGR_Debug_PL
	public	MMGR_Set_PL

	public	MMGR_Over_Commit
	public	MMGR_Max_Phys_Page
	public	MMGR_BWierd
	public	MMGR_BWierd_Port

	public	MMGR_LRU_Sweep_Length
	public	MMGR_LRU_Sweep_Freq
	public	MMGR_LRU_Tot_Reset
	public	MMGR_LRU_Low_Wat
	public	MMGR_LRU_Rt_Mult
	public	MMGR_LRU_Rate_Time_Out
	public	Bad_Instance_Err
	public	szMaxBPs
	public	MMGR_OverComToBig

	public	MSDOS_API_Ext_String

	public	DL_Error_Message
	public	DL_Error_Msg_Dev_Number
	public	DL_Error_Msg_Serv_Number
	public	DL_Fatal_Error_Patch

	INCLUDE VMMSys.Inc

VMM_IDATA_SEG

Win386_Prg_Name LABEL BYTE
	db	"386ENH", 0

BeginDoc

;
; Names of the Environment variables that OpenFile uses
;
WinDir_Str	db	"WINDIR",0
Path_Str	db	"PATH",0

;
; These two tables define the TRUE and FALSE strings accepted on SYSTEM.INI
;   boolean variables.
;
Boolean_True_Values LABEL BYTE
	db	"TRUE", 0
	db	"YES", 0
	db	"ON", 0
	db	"1", 0
	db	0

Boolean_False_Values LABEL BYTE
	db	"FALSE", 0
	db	"NO", 0
	db	"OFF", 0
	db	"0", 0
	db	0

;
;   SYSTEM.Ini entries used by Timeslic.Asm
;   The Time_Slice_String is used to determine the length of a time-slice
;   System_VM_Priority is used to set the intial prioirity of the System VM
;
Time_Slice_String	db	"MinTimeSlice", 0
Sys_VM_Priority_String	db	"WinTimeSlice", 0

;
;   SYSTEM.Ini entry used by TimeSlic.Asm to specify the amount of memory
;   that must remain in the unlocked pool when VMs are resumed when running
;   more than one VM. This entry is in K bytes. Default is 40K.
;
Def_Unlock_String	db	"MinUnlockMem", 0

;
;   SYSTEM.Ini entry used by VMMUtil.Asm. If SystemRomBreakPoint is set to
;   "no" then the ARPL call-back break point will be located in low VM memory.
;   Otherwise, VMMUTIL will attempt to locate a db 63h in the F000h segment.
;
Sys_ROM_BP_String	db	"SystemRomBreakPoint", 0

;
;   SYSTEM.Ini entry used by MMGR. Normally, if the debugger is loaded, the
;	MMGR makes the WHOLE base phys linear region present. Setting this
;	to FALSE will override this default behavior.
;	THIS VARIABLE HAS NO EFFECT IF THE DEBUGGER IS NOT LOADED.
;
MMGR_Debug_PL		db	"DEBUGPHYSADDRS",0

IFDEF DEBUG
	public	SA_DEB_Str
	public	INIEnableMono
;
;   SYSTEM.Ini entry used to enable the stand alone debug code
;	NOTE that this is DEBUG ONLY.
;
;   This is a boolean, default is FALSE because it turns tracing on which
;   slows things down even more on the debug version.
;
SA_DEB_Str		db	"STANDALONEDEBUG",0

;
;   SYSTEM.Ini entry used to enable the paging monochrome adapter display
;	at startup (causes a .MD - E command to be executed at startup).
;
INIEnableMono		db	"ENABLEPAGINGDISPLAY",0

ENDIF

;
;   SYSTEM.Ini entry used by MMGR. Normally, the MMGR only makes phys linear
;	regions available "as needed". This variable allows the user to set
;	specific regions of PHYSical addresses which are to be mapped at
;	MMGR init.
;
;	This field specifies a MEGaByte range
;
;	MAPPHYSADDRS = 24-28		Map phys addrs 24 to 28Meg-1
;	MAPPHYSADDRS = 8-16		Map phys addrs 8Meg to 16Meg-1
;
;	Lower bounds are rounded down to the nearest multiple of 4 Meg
;	Upper bounds are rounded up to the nearest multiple of 4 Meg
;
;	WARNING: The first 4 Meg (0-4) is ALWAYS mapped. DO NOT specify
;		 ranges which start at 0 because the MMGR will ignore
;		 them.
;
MMGR_Set_PL		db	"MAPPHYSADDRS",0

;
;   SYSTEM.Ini entries used by MMGR. These control the time based
;	demand paging LRU sweep.
;
;	LRUSWEEPFREQ		is the time in Milliseconds between sweep
;				   passes
;
;				DEFAULT = 250
;
;				MIN = 5
;
;				This is the HIGH paging rate sweep frequency.
;
;				WARNING Since the sweep changes PTEs, it has
;					to FLUSH the TLB, you will be unhappy
;					if you do this too often!
;
;	LRUSWEEPRESET		is the time in Milliseconds desired for an
;				   ACC bit reset over 4 Meg worth pages
;
;				Thus the time to reset ALL ACC bits is
;				    (# pages in system + 1023)/ 1024
;				(1024 pages = 4Meg)
;
;				DEFAULT = 500
;
;				MIN = 100
;
;	LRUSWEEPLEN		is the length in pages of the region swept
;				   on each pass
;
;				DEFAULT = Computed.
;
;					= 1024 / (LRUSWEEPRESET / LRUSWEEPFREQ)
;
;					  value must be at least 1
;
;	LRUSWEEPLOWWATER	When the # pages on the free list dips below
;				this value, the LRU sweeper is turned on at the
;				LOW rate.
;
;				DEFAULT = 24
;
;				MIN = 6
;
;	LRULOWRATEMULT		LRUSWEEPFREQ sets the HIGH rate, multiplying
;				LRUSWEEPFREQ by this value sets the low rate.
;
;				DEFAULT = 10
;
;				MIN = 1
;				MAX = 65535
;
;	LRURATECHNGTIME 	This value sets how long in Milliseconds we
;				sit at HIGH rate with no paging before switching
;				to LOW rate, and how long we sit at LOW rate
;				with no paging before turning the LRU sweep
;				OFF.
;
;				DEFAULT = 10000
;
;				MIN = 200
;
MMGR_LRU_Sweep_Length	db	"LRUSWEEPLEN",0
MMGR_LRU_Sweep_Freq	db	"LRUSWEEPFREQ",0
MMGR_LRU_Tot_Reset	db	"LRUSWEEPRESET",0
MMGR_LRU_Low_Wat	db	"LRUSWEEPLOWWATER",0
MMGR_LRU_Rt_Mult	db	"LRULOWRATEMULT",0
MMGR_LRU_Rate_Time_Out	db	"LRURATECHNGTIME",0
;
;   SYSTEM.Ini entry used by MMGR. This controls the linear over
;	commit of the MMGR.
;
;	This determines the amount of linear address space the MMGR
;	will create for the system. This value is multiplied by the
;	number of free physical pages and rounded up to a multiple
;	of 4 Meg.
;
;	WARNING: Making this bigger gives you more linear address
;		 space, BUT THIS DOES NOT HAPPEN FOR FREE!!!!
;		 Data structures will increase in size which will
;		 slow things down. Also since you are more over
;		 commmited, paging activity will increase
;		 proportionately.
;
;	DEFAULT = 4
;
;	MIN = 1   Values < 1 will be set to 1
;	MAX = 20  Values > 20 will be set to 20
;
MMGR_Over_Commit	db	"PAGEOVERCOMMIT",0

;
;   SYSTEM.Ini entry used by MMGR. This controls the maximum physical
;	page number that the MMGR can understand.
;
;	NOTE that this controls something different than MAPPHYSADDRS.
;	This controls the max page number that the MMGR can manage as
;	a useable page. The default for this value is computed dynamically
;	based on the highest physical page number the MMGR sees during
;	initialization. This variable provides a way to override this
;	dynamic computation. Primary use of this is so that the
;	_AddFreePhysPage service can add a page at a physical address
;	beyond what the MMGR sees during INIT.
;
;	NOTE THAT THIS IS A HEXIDECIMAL PARAMETER read with
;	Get_Profile_Hex_Int.
;
;	This value is "off by one" this is by design. In other words,
;	the true max phys page is actually ONE LESS THAN THIS VALUE.
;
;	    MAXPHYSPAGE = 1000		; 16 Meg (4096 pages)
;					;    Phys pages 0 -> 0FFFh
;	    MAXPHYSPAGE = 4000		; 64 Meg (16384 pages)
;					;    Phys pages 0 -> 3FFFh
;
;	This value is rounded up to next multiple of 4 Meg (400h).
;
;	Value must be <= 100000h.
;
;	This parameter CAN DECREASE the value that the MMGR computes
;	dynamically, this will cause the MMGR to IGNORE a bunch of
;	physical pages which it would otherwise use. This functionality
;	is included to prevent use of memory which some hardware device
;	in the system cannot handle (ISA DMA Network Card installed in
;	an ISA slot in an EISA machine which has physical memory >
;	16 Meg (an ISA card cannot talk to physical memory > 16 Meg)).
;
MMGR_Max_Phys_Page	db	"MAXPHYSPAGE",0

IFDEF DEBUG

;
;   SYSTEM.Ini entry used by MMGR. APPLIES ONLY TO DEBUG VERSION!!!!!!
;	This allows the behavior of the DEBUG version to be modified
;	with regard to the behavior of the PageDEBUGNulFault flag
;	on the MapIntoV86 service.
;
;	Setting this to FALSE causes the DEBUG version to behave just like
;	the RETAIL version as far as the behavior of the PageDEBUGNulFault
;	flag.
;
;	Default value TRUE.
;
		public	MMGR_DebugNulFault
MMGR_DebugNulFault	db	"DEBUGNULFAULT",0

ENDIF

;   SYSTEM.Ini entry used by VMM. Normally, the VMM will allocate space for
;       a total of TOTAL_BP_CB_NUMBERS call backs and break points. This 
;       variable allows the user to override this and specify a lower bound 
;       on the number of break points and call backs that should be allowed.

szMaxBPs		db	"MaxBPs",0

;
;   SYSTEM.Ini entry used by MMGR. This controls the behavior of certain
;	things associated with the low 64K of the address space.
;
;	Some machines have problems on them which requires linear = physical
;	for the first 64k of the machine. This in effect disables paging in
;	the low 64k of the machine.
;
;	There are three states for this variable:
;
;	NOT PRESENT IN SYSTEM.INI - This causes WIN386 to use its own
;		detection code for determining how to set this.
;
;	NOLOW64KPAGING = TRUE - This is the DEFAULT setting for the case
;		where the variable is present in system.ini. This causes
;		MMGR to act like it is running on a machine with the low
;		64K paging problem (even though the machine might not have
;		the problem).
;
;	NOLOW64KPAGING = FALSE - This causes MMGR to act like it is
;		running on a machine which DOES NOT have the low 64K paging
;		problem (even though the machine might have the problem).
;
MMGR_BWierd		db	"NOLOW64KPAGING",0

;
;   SYSTEM.INI entry used by MMGR as part of the low 64K paging problem
;	automatic detection. The automatic detection requires use of an
;	IN from an I/O port. This variable allows the I/O port to be
;	changed.
;
;	The default I/O port for the detection is 20h.
;
;	Value must be >= 0 and <= 0FFFFh
;
MMGR_BWierd_Port     db      "NOLOW64KPAGINGPORT",0

EndDoc

BeginMsg

;
; This message occurs when the INT 2F instance chain defines some instance
;   data that we can't add to the instance list.
;
Bad_Instance_Err    db	    "ERROR: Unsupported data configuration.",13,10,0

;
; This message occurs when the PAGEOVERCOMMIT is set to high for the MMGR to
;   init.
;
MMGR_OverComToBig   db	    "ERROR: PageOverCommit value in SYSTEM.INI is too large.",13,10,13,10
		    db	    "Decrease the value, or if not present, add a setting that is less than 4.",13,10,0

EndMsg


VMM_IDATA_ENDS


VMM_DATA_SEG

BeginMsg

;
; This message occurs when the use of an unsupported 80286/80386 instruction
;   is detected. Message is self explanitory.
;
Loadall_Error_Msg LABEL BYTE
    DB	  "Error: There is an incompatible device driver or memory-",0Dh,0Ah
    DB	  "resident program that must be removed before you run ", 0Dh, 0Ah
    DB	  "Windows in 386 enhanced mode. If you are using an old version of RAMDRIVE,", 0Dh, 0Ah
    DB	  "replace it with the version that came with the version of Windows that you",0Dh,0Ah
    DB	  "are running.", 0Dh, 0Ah, 0Dh, 0Ah
    DB	  "Restart your computer.", 0

;
; This message is used in a number of different places and arises from a number
;   of different specific causes. The specific case can be discovered by
;   running DEBUG WIN386. You should get a more specific debug_out on the
;   debugging terminal explaining exactly which piece of code failed to
;   find enough memory. MAKE MORE MEMORY AVAILABLE FOR WIN386 TO USE.
;
Insuff_Mem_Error_Msg LABEL BYTE
    DB	"Insufficient memory or address space to initialize Windows in 386 enhanced mode.", 0Dh, 0Ah, 0Dh, 0Ah
    DB	"Quit one or more memory-resident programs or remove unnecessary", 0Dh, 0Ah
    DB	"utilities from your CONFIG.SYS and AUTOEXEC.BAT files, and restart",0Dh,0Ah
    DB	"your computer.", 0

;
; This message is displayed when Windows/386 crashes and the caller does
;   not specify an error message string. In debug mode it prints something.
;   There will not be any message displayed if we crash in retail mode
;
Default_Error_Msg LABEL BYTE
IFDEF DEBUG
    DB	"Windows protection error.",0Dh,0Ah,0Dh,0Ah
    DB	"You need to restart your computer."
ENDIF
    DB	0Dh, 0Ah		; we want something non-null in retail
    DB	0			;   to trigger display mode reset in load.asm

;
; This occurs when the memory manager is reentered on a demand page fault
;   in the system VM.
;
MMGR_Fatal_Nest_Fault LABEL BYTE
    DB	"Could not continue running Windows because of paging error.", 0

;
; The following messages arise for various "hiddeous low memory"
;   situations which cause the system to make things EXCLUSIVE in order
;   to keep running.
;
TS_Force_Excl_Msg LABEL BYTE
    DB	"This application is now running in exclusive mode because of", 0Dh, 0Ah
    DB	"insufficient memory. Other background applications are suspended.", 0

TS_Force_Sys_VM_Msg db "This application can not run because of insufficient "
		    db "memory. Quit one or more applications and try again.", 0

TS_Sys_Reset_Bkgd_Msg:
TS_Sys_Excl_Msg  db "Windows is now running in exclusive mode because of "
		 db "insufficient memory. Background applications are "
		 db "suspended.", 0
;
;   This string defines the DPMI extension supported by Windows 3.1 called
;   "MS-DOS"
;
MSDOS_API_Ext_String db "MS-DOS", 0

;
;   Error message for invalid dynamic link call.
;
DL_Error_Message LABEL BYTE
    db	"Invalid VxD dynamic link call to device number "
DL_Error_Msg_Dev_Number db "xxxx"
    db	", service "
DL_Error_Msg_Serv_Number db "xxxx"
    db	".",13,10
    db	"Your Windows configuration is invalid. Run the Windows Setup program",13,10
    db	"again to correct this problem."
DL_Fatal_Error_Patch db 13     ; Patched to 0 for fatal error message
    db	10, 10
    db	"To continue running Windows press Y or ENTER. To quit the current "
    db	"program press N. If you continue running Windows, your system may "
    db	"become unstable. Do you want to continue?", 0
EndMsg


VMM_DATA_ENDS


	END
