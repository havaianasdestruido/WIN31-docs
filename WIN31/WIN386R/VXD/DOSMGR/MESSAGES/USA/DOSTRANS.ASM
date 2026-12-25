PAGE	58,132
;******************************************************************************
TITLE	DOSTRANS - Messages for DOSMGR device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   DOSTRANS - Messages for DOSMGR device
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
	INCLUDE finst.Inc
	INCLUDE DosTrans.Inc

VxD_DATA_SEG

	public	DP13_Msg
	public	CommandBanMsg
	public	CommandBanLen

BeginMsg
;
; This message is a duplicate of a message in DOS.
;
DP13_Msg    db	"Internal stack overflow", 13, 10
	    db	"System halted", 13, 10
	    db	"Increase the size and/or number of stacks in CONFIG.SYS.", 0

;
; This message is the banner displayed when the application being run is
;   COMMAND.COM. This message is printed with DOS call AH = 09h. The message
;   is "$" AND NUL terminated. The NUL immediately follows the "$".
;
CommandBanMsg	label byte
	db	13, 10
	db	7 dup (' '), 0C9h, 64 dup (0CDh), 0BBh, 13, 10
	db	7 dup (' '), 0BAh, "  ",0FEh," Type EXIT and press ENTER to quit this MS-DOS prompt and    ", 0BAh, 13, 10
	db	7 dup (' '), 0BAh, "    return to Windows.", 42 dup (' '), 0BAh, 13, 10
	db	7 dup (' '), 0BAh, "  ",0FEh," Press ALT+TAB to switch to Windows or another application.  ", 0BAh, 13, 10
	db	7 dup (' '), 0BAh, "  ",0FEh," Press ALT+ENTER to switch this MS-DOS Prompt between a      ", 0BAh, 13, 10
	db	7 dup (' '), 0BAh, "    window and full screen.", 37 dup (' '), 0BAh, 13, 10
	db	7 dup (' '), 0C8h, 64 dup (0CDh), 0BCh, 13, 10

CommandBanLen dw ($-CommandBanMsg)

EndMsg

VxD_DATA_ENDS

VxD_IDATA_SEG
	public	Insuff_Mem_DOS_Err
	public	Unsupported_DOS_Err
	public	Unsupported_DOS_SFT
	public	Bad_Configuration_Err
	public	LocalStrng
	public	GlobalStrng
	public	UseInstStrng
	public	INIReflectINT2A
	public	INIPatchINT2A
	public	INIHookInt28
	public	INIIndosPoll
	public	INICacheDriveData
	public	INIDoPSPAdjSt
	public	INIPSPAdjSz
	public	INIIgnoreFSC
	public	INIPerVMFiles
	public	INILocHiDOS
	public	INICommandBan
	public	PromptStr
	public	WinPromptStr
	public	PromptStrLen
	public	INICDSUpdate

BeginMsg
;
; We had a memory problem in DOSMGR
;
Insuff_Mem_DOS_Err	db	"ERROR: Insufficient memory for MS-DOS support initialization.",13,10,0
;
; We could not find information on the DOS running.
;
Unsupported_DOS_Err	db	"ERROR: Unsupported MS-DOS version.",13,10,0
;
; We could not find information needed due to insufficient files
;
Unsupported_DOS_SFT	db	"ERROR: Not enough file handles to initialize MS-DOS support.",13,10,0
;
; Should never happen. If it does it means that DOS is very screwed up.
;    probably some totally hosebag DOS version, or the DOS has gotten stomped
;    on by some naughty program.
;
Bad_Configuration_Err	db	"ERROR: Unsupported software configuration.",13,10,0
EndMsg

BeginDoc
;
; SYSTEM.INI strings
;
;
; Used to define character devices which need to be LOCAL to each VM
;   DEVICE NAMES MUST BE UPPER CASE, NO ':'s.
;
;	LOCAL=LPT1		OK
;	LOCAL=LPT1:		INCORRECT, no ':'s
;	LOCAL=lpt1		INCORRECT, not upper case
;
LocalStrng	db	"LOCAL",0
;
; Used to define character devices which need to be GLOBAL to the system.
;   DEVICE NAMES MUST BE UPPER CASE, NO ':'s (see examples above).
;   This will overide the DOSMGR_Instance_Device service.
;   NOTE that LOCAL has precedence over GLOBAL.
;
GlobalStrng	db	"GLOBAL",0

;
; Used to FORCE use of INSTANCE.386 to get DOS instance data info
;
;   Default FALSE
;
UseInstStrng	db	"USEINSTFILE",0

;
; Following vars control behavior of certain DOS INT 2As.
;
; REFLECTDOSINT2A = TRUE Cause reflection of certain DOS INT 2As instead
;			 of consumption. If this is TRUE, MODIFYDOSINT2A
;			 IS FALSE, SYSTEM.INI setting for MODIFYDOSINT2A
;			 will be ignored.
;
;		    Default FALSE
;
; MODIFYDOSINT2A = FALSE to disable modification of INT 2A behavior by
;		   DOSMGR. Setting is FALSE if ROM DOS or INDOSPOLLING
;		   is TRUE, SYSTEM.INI setting will be ignored.
;
;		   Default TRUE
;
INIReflectINT2A db	"REFLECTDOSINT2A",0
INIPatchINT2A	db	"MODIFYDOSINT2A",0

;
; Used to turn off critical section around global Int 28h code.
;
;   Default TRUE
;
INIHookInt28	db	"INT28CRITICAL",0

;
; Used to cause old WIN386 2.X INDOS polling scheduling hooks to be enabled
;
; What this does is attempt to protect INT 21h hookers who increment the
; DOS's indos variable. What it does is enter the critical section on the
; hooker's behalf when it sees that INDOS is set, but we do not actually
; have an INT 21h in progress in the current VM.
;
;   Default FALSE
;
; PLEASE NOTE: Being in a critical section DOES NOT PREVENT
;	       TASK (VM) SWITCHES!
;
;		 All the critical section does is cause any VM
;		 other than the VM which owns the critical
;		 section to block if it also tries to enter
;		 the critical section. The critical section
;		 is simply a blocking semaphore. This is why
;		 the enter/leave critical section API is called
;		 the "critical section" API and not the "turn
;		 off task switches" API. If you do not understand
;		 the distinction, it is recommendedthat you review
;		 a good operating system design text book.
;
;		 There is no way to disable the task (VM) switcher
;		 because the interrupt sub system would stop working
;		 correctly if the VM switcher was ever disabled.
;
INIIndosPoll	db	"INDOSPOLLING",0

;
;   For performance reasons the DOSMGR device caches drive parameters used
;	for IOCTL calls and Int 25h and Int 26h DOS calls.  While no known
;	problems exist with the cache mechanism, this switch is included
;	as a fail-safe in case their are problems with particular device
;	driver.  The default value for this switch is ON.  Turning this
;	switch OFF will force the drive parameters to re-read for DOS call
;	translation at DOS call that requires this data.
;
INICacheDriveData db	"CACHEDOSDRIVEDATA", 0

;
; Used to cause enable or disable PSP address adjustment in VMs (for correct
;   NETWORK operation on nets that use PSP address as part of ID). NOTE: That
;   the DOSNET device (or some other device) can override this setting, or
;   turn it on or off itself.
;
;   Default FALSE
;
; NOTE that this cannot guarantee PSP uniqueness! It simply makes a "best
;      effort". The correct way to address this problem is to fix the network
;      code so that VMID+PSPAddr is used as the ID when WIN386 is running
;      instead of just the PSPAddr.
;
INIDoPSPAdjSt	db	"UNIQUEDOSPSP",0

;
; This is used ONLY WHEN UNIQUEDOSPSP=TRUE, or the DOSNET device has turned
;   on PSP adjustment. It sets the amount of the PSP adjustment made for
;   each VM.
;
;   The default is 2 (paragraphs).
;
; NOTE that valid range for this is 2-64 inclusive. Numbers < 2
;   will set value 2, numbers > 64 will set value 64.
;
INIPSPAdjSz	db	"PSPINCREMENT",0

;
; Used to cause enable or disable WM_FILESYSCHANGE from old apps.
;
;   The default is TRUE (send WM_FILESYSCHANGE from old apps).
;
; WARNING: THIS INI STRING IS ALSO USED BY THE DOSNET DEVICE. Do not
;	   change one without changing the other!
;
INIIgnoreFSC	db	"FILESYSCHANGE",0

;
; Many applications have problems with running out of FILES= file handles.
; This variable controls a setting which defines a number of PER VM
; FILES= file handles. This batch of file handles is private to the VM
; and therefore is reserved solely for that VM and the application
; running in it.
;
;   The default value is 10 if SHARE is NOT loaded.
;   The default value is  0 if SHARE IS loaded.
;	NOTE: That SHARE may malfunction if PerVMFiles is set
;	      to something non-zero. For this reason if SHARE is loaded,
;	      the setting in SYSTEM.INI is ignored, this feature is
;	      disabled if SHARE is loaded.
;
; Setting value to 0 will turn this feature off. Values are restricted
; such that the total number of FILES= does not excede 255. Thus if
; FILES=30 in config.sys, then the maximum value of this is 255-30=225.
; Values greater than the allowed MAX will be rounded down to the max.
;
INIPerVMFiles	db	"PERVMFILES",0

;
; In the DOS 5.00 environment, when Windows starts, there may be "free"
;   Hi DOS memory around. This variable helps determine how this memory
;   will be used.
;
;   FALSE - The Hi DOS memory will be used by WIN386, for WIN386 things
;	      to the extent possible. DOS LOADHIGH will NOT work in
;	      VMs under enhanced mode, because there will not be any
;	      free Hi DOS memory.
;
;   TRUE  - The Hi DOS memory which meet 4K page alignment criteria
;	      will be made available to VMs to do LOCAL LOADHIGH in.
;	      DOS LOADHIGH MAY work in VMs under enhanced mode provided
;	      there are regions which meet the page alignment criteria.
;
;   DEFAULT = FALSE
;
INILocHiDOS	db	"LOCALLOADHIGH",0

;
; This variable allows you to control the
;
;	"Type exit to end this DOS Prompt and return to windows."
;
;  banner put up on COMMAND.COM runs.
;
;   TRUE	Banner is enabled
;
;   FALSE	Banner is disabled
;
;   DEFAULT = TRUE
;
INICommandBan	db	"DOSPROMPTEXITINSTRUC",0

;
; This variable allows you to control the "removeable media multiple VM
; current directory change tracking" code. This code plays with an internal
; MS-DOS data structure. In case some device driver gets upset about this,
; this var provides a way to turn this stuff off.
;
;   TRUE	removeable media multiple VM current directory change tracking
;		is enabled.
;
;   FALSE	removeable media multiple VM current directory change tracking
;		is disabled
;
;   DEFAULT = TRUE
;
INICDSUpdate	db	"REMMEDIACDCHNGTRACK",0

;
; These variables ARE NOT SYSTEM.INI variables, they are definitions
; of strings found in the environment.
;
; This stuff allows the user to set a PROMPT string so that DOS Prompts
; started under enhanced mode will have a different prompt than the
; normal COMMAND prompt.
;
; The way you set this up is to do a:
;
;	SET WINPMT=VM prompt stuff
;
; before starting Windows. All VMs started under enhanced mode will then
; have heir PROMPT string changed to the WINPMT setting.
;
; PLEASE NOTE that these two strings are REQUIRED to be exactly the
; same length and that they must be all upper case. Also note that
; they ARE NOT nul terminated.
;
PromptStr	db	"PROMPT="
PSTRLEN 	EQU	$-PromptStr
WinPromptStr	db	"WINPMT="
.erre		$-WinPromptStr	EQ PSTRLEN
PromptStrLen	db	PSTRLEN

EndDoc

VxD_IDATA_ENDS

VxD_REAL_INIT_SEG

public	Bad_TSR_msg
public	Bad_TSR_msg_2
public	Bad_TSR_msg_3

public	Section
public	Inst_keyname
public	Ugly_keyname
public	Bad_keyname

;
; note: these two labels form a single message. DO NOT SEPARATE THEM!!!
; The '$' must trail the last byte of the message.
;

Bad_TSR_msg  db "The following program may prevent you from running Windows",13,10
	     db "in 386 enhanced mode:", 13, 10
Bad_TSR_msg_2 db "[Name not available]", 13, 10, "$"

Bad_TSR_msg_3 db "Abort or Ignore? (",ABORT_UC," or ",IGNORE_UC,")"
	      db 13, 10, "$"

Section      db "NonWindowsApp",0
Inst_keyname db "LocalTSRs",0
Ugly_keyname db "NoDOSTSRs",0
Bad_keyname  db "IncompatibleTSRs",0

VxD_REAL_INIT_ENDS
	END
