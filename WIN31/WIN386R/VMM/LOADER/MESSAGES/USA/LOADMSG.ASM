PAGE 58,132
;******************************************************************************
TITLE loadmsg.asm - error messages for Win386 loader  (load.asm)
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	loadmsg.asm - error messages for Win386 loader	(load.asm)
;
;   Version:	1.00
;
;   Date:	26-Jul-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   26-Jul-1988 RAP original
;
;==============================================================================
.386

.xlist
	Not_VxD EQU 1
	include VMM.inc

	include realseg.inc
.list


_DATA	SEGMENT


BeginMsg
; Device alias list is a null-terminated table of pointers to null-terminated
; strings. New aliases can be added by entering a new offset to a
; null-terminated string into the table below.

PUBLIC label_list

label_list	label word
		dw  OFFSET _DATA:device_lbl
		dw  OFFSET _DATA:display_lbl
		dw  OFFSET _DATA:mouse_lbl
		dw  OFFSET _DATA:keyboard_lbl
		dw  OFFSET _DATA:network_lbl
		dw  OFFSET _DATA:ebios_lbl
		dw  OFFSET _DATA:fastdisk_lbl
		dw  OFFSET _DATA:transport_lbl
		dw  OFFSET _DATA:netcard_lbl
		dw  OFFSET _DATA:secondnet_lbl
		dw  0				    ; mark end of list

; NOTICE:  these strings must be upper case characters

device_lbl	db 'DEVICE', 0
display_lbl	db 'DISPLAY', 0
keyboard_lbl	db 'KEYBOARD', 0
mouse_lbl	db 'MOUSE', 0
network_lbl	db 'NETWORK', 0
ebios_lbl	db 'EBIOS', 0
fastdisk_lbl	db 'FASTDISK', 0
transport_lbl	db 'TRANSPORT', 0
netcard_lbl	db 'NETCARD', 0
secondnet_lbl	db 'SECONDNET', 0

;
; These two tables define the TRUE and FALSE strings accepted on SYSTEM.INI
;   boolean variables.
;
	PUBLIC Boolean_True_Values,Boolean_False_Values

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
EndMsg

ErrMsg	MACRO name, msg, nocrlf
	PUBLIC	name
name	db  msg
IFB <nocrlf>
	db  13, 10
ENDIF
	db  '$'
	ENDM

;
; Stuff associated with permanent swap file cookies
;
	PUBLIC INIPermSize,INIPermDrive,PermDescName,PermDescBuf
	PUBLIC PermProgName,PermProgBuf,PermProgExec,ExecArgs
IFDEF DEBUG
	PUBLIC INIVxDRMBreak
INIVxDRMBreak	db	"VxDRMInitBreak",0
ENDIF
INIPermSize	db	"PermSwapSizeK",0
INIPermDrive	db	"PermSwapDOSDrive",0
PermDescName	db	"SPART.PAR",0
PermDescBuf	db	128 dup (0)	; Buffer for real name of SPART.PAR
PermProgName	db	"CPWIN386.CPL",0
PermProgBuf	db	128 dup (0)	; Buffer for real name of PermProgName
ExecArgs	db	128 dup (0)
ExecFCB 	db	0,"           ",0,0,0

PermProgExec	label	byte
	dw	0
	dw	offset DGROUP:ExecArgs
	dw	SEG DGROUP
	dw	offset DGROUP:ExecFCB
	dw	SEG DGROUP
	dw	offset DGROUP:ExecFCB
	dw	SEG DGROUP

BeginMsg

PUBLIC	system_ini
system_ini  db	'SYSTEM.INI', 0

PUBLIC	NoSwapFile
NoSwapFile label byte
    DB	"The CPWIN386.CPL utility could not be run. Either CPWIN386.CPL could not be",13,10
    DB	"found, an access error occured on the file, or there was insufficient memory",13,10
    DB	"to run the utility. The permanent swap file can not be set up.",13,10,13,10,"$"

PUBLIC	SwapFileError
SwapFileError label byte
    DB	"The CPWIN386 utility was not able to set up the permanent swap file.",13,10,13,10
    DB	"To change swap-file settings, choose the 386 Enhanced icon in Control",13,10
    DB	"Panel and then choose the Virtual Memory button.",13,10,13,10,"$"

PUBLIC	BadSwapFileINI
BadSwapFileINI label byte
    DB	"The SYSTEM.INI variable settings for the permanent swap file are invalid.",13,10,13,10
    DB	"To change swap-file settings, choose the 386 Enhanced icon in Control",13,10
    DB	"Panel and then choose the Virtual Memory button.",13,10,13,10,"$"

PUBLIC PressToContinue
PressToContinue LABEL BYTE
    DB	"Press a key to continue"
    DB	13,10
    DB	"$"

; Fragmented memory arenas
PUBLIC Illegal_Mem_Config
Illegal_Mem_Config LABEL BYTE
    DB	"The conventional memory in your system is fragmented and Windows",13,10
    DB	"cannot run in 386 enhanced mode.",13,10,13,10
    DB	"Restart your computer and try again, or try starting Windows in",13,10
    DB	"standard mode by typing WIN /s at the MS-DOS prompt."
    DB	13,10
    DB	"$"
	; Memory arenas exist above our program's, which means that they would
	; be overwritten by VM1!  Apparently multiple layers of TSR's have
	; been installed, and then lower levels removed. The user should
	; reboot and then run Win386, and possibly remove TSR startups in
	; AUTOEXEC.BAT

; Unsupported DOS
PUBLIC Illegal_DOS_Version
Illegal_DOS_Version LABEL BYTE
    DB	"Cannot run Windows in 386 enhanced mode with the installed version of MS-DOS.",13,10,13,10
    DB	"Upgrade MS-DOS to a version that is at least 3.10, or try starting Windows",13,10
    DB	"in standard mode by typing WIN /s at the MS-DOS prompt."
    DB	13,10
    DB	"$"
	; A DOSMGR device that supports the DOS that the user is using
	;   must be written.

; Not 80386 CPU
PUBLIC Not_386
Not_386 LABEL BYTE
    DB	"You need an Intel 80386 processor to run Windows in 386 enhanced mode.",13,10,13,10
    DB	"Start Windows by typing WIN without /3."
    DB	13,10
    DB	"$"
	; System does not use an 80386 processor

; Illegal 80386 CPU
PUBLIC Illegal_B0_Stepping
Illegal_B0_Stepping LABEL BYTE
    DB	"Windows may not run correctly with the 80386 processor in this computer.",13,10,13,10
    DB	"Upgrade your 80386 processor or start Windows in standard mode by typing",13,10
    DB	"WIN /s at the MS-DOS prompt."
    DB	13,10
    DB	"$"
	; Some versions of the 80386 CPU have problems that may cause
	; spurious operation of the computer when running 80386. The user
	; should contact their dealer to get their CPU updated.

; WIN386 cannot be loaded high
PUBLIC Illegal_LdHigh
Illegal_LdHigh LABEL BYTE
    DB	"You should not attempt to load Windows high.",13,10,13,10
    DB	"Do not use load high utilities to start Windows."
    DB	13,10
    DB	"$"
	; Do not use DOS 5.0 LOADHI to run Windows/WIN386

; Already running Windows/386
PUBLIC Already_in_Win386
Already_in_Win386 LABEL BYTE
    DB	"Windows is already running in 386 enhanced mode."
    DB	13,10
    DB	"$"
	; The CPU is already running Windows/386. Windows/386 cannot be
	; run again (there is no reason to do so).

; Already running in V86 mode
PUBLIC In_Virtual_Mode
In_Virtual_Mode LABEL BYTE
    DB	"Cannot run Windows in 386 enhanced mode with the currently installed",13,10
    DB	"protected-mode software.",13,10,13,10
    DB	"Quit the protected-mode software and try again."
    DB	13,10
    DB	"$"
	; The machine must be rebooted, or the other protected mode software
	; exited before Win386 can run.

; HIMEM.SYS version 2.0 or greater or compatible XMS driver not loaded.
PUBLIC No_XMS_Driver
No_XMS_Driver LABEL BYTE
    DB	"Cannot run Windows in 386 enhanced mode with the currently installed",13,10
    DB	"extended memory driver."
    DB	13,10
    DB	"$"
	; A suitable XMS driver must be installed in CONFIG.SYS and then the
	; system rebooted.

; Insufficient HIMEM extended memory available
PUBLIC No_XMS_Memory_Avail
No_XMS_Memory_Avail LABEL BYTE
    DB	"Insufficient extended memory available to run Windows.",13,10,13,10
    DB	"Quit one or more applications to increase available memory",13,10
    DB	"or restart your computer."
    DB	13,10
    DB	"$"
	; Resident software needs to free allocated extended memory, or the
	; system needs to be rebooted to clear dangling (allocated but unused)
	; memory.

; Unable Insufficient HIMEM extended memory available
PUBLIC XMS_Alloc_Failed
XMS_Alloc_Failed LABEL BYTE
    DB	"Unable to allocate extended memory to run Windows in 386 enhanced mode.",13,10,13,10
    DB	"Quit one or more applications to increase available memory",13,10
    DB	"or restart your computer."
    DB	13,10
    DB	"$"
	; Due to the existence of a VDISK memory block or that all of the
	; XMS memory handles are in use, WIN386 was not able to satisfy
	; its memory allocation request.

; WIN386.EXE bad
PUBLIC Win386_badGen
PUBLIC Win386_badFnF
PUBLIC Win386_badPnF
PUBLIC Win386_badOF
PUBLIC Win386_badAcc
PUBLIC Win386_badShr

Win386_badFnF LABEL BYTE
Win386_badPnF LABEL BYTE
Win386_badGen LABEL BYTE
    DB	"WIN386.EXE was not found or is corrupt. Cannot start Windows in 386",13,10
    DB	"enhanced mode.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"

Win386_badOF LABEL BYTE
    DB	"Insufficient file handles to open WIN386.EXE.",13,10,13,10
    DB	"Increase files= in CONFIG.SYS."
    DB	13,10
    DB	"$"

Win386_badAcc LABEL BYTE
    DB	"Access denied opening WIN386.EXE.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"

Win386_badShr LABEL BYTE
    DB	"Sharing violation opening WIN386.EXE.",13,10,13,10
    DB	"Quit the program that has WIN386.EXE open, make sure network files have",13,10
    DB	"appropriate attributes, or restart your system."
    DB	13,10
    DB	"$"
    ; The WIN386.EXE file is corrupted.


; Unable to load WIN386.EXE file
PUBLIC Disk_init_err_msg
Disk_init_err_msg LABEL BYTE
    DB	"Cannot read files needed to start Windows in 386 enhanced mode.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"
	; Unable to read the WIN386.EXE file due to disk errors.


PUBLIC	Mult32_Failed
Mult32_Failed	label byte
    DB	"WARNING:", 13, 10
    DB	"The Intel 80386 processor in this computer does not reliably execute 32-bit", 0Dh, 0Ah
    DB	"multiply operations. Windows usually works correctly on computers with this", 0Dh, 0Ah
    DB	"problem but may occasionally fail. You may want to replace your 80386 processor."
    DB	0Dh, 0Ah
    DB	"Press any key to continue..."
    DB	"$"

;********
;  SYSTEM.INI not found
PUBLIC SystemIni_Not_FoundGen
PUBLIC SystemIni_Not_FoundFnF
PUBLIC SystemIni_Not_FoundPnF
PUBLIC SystemIni_Not_FoundOF
PUBLIC SystemIni_Not_FoundAcc
PUBLIC SystemIni_Not_FoundShr

SystemIni_Not_FoundPnF LABEL BYTE
SystemIni_Not_FoundFnF LABEL BYTE
SystemIni_Not_FoundGen LABEL BYTE
    DB	"Cannot find the system initialization file needed to run Windows.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"

SystemIni_Not_FoundOF LABEL BYTE
    DB	"Insufficient file handles to open the system initialization file",13,10
    DB	"needed to run Windows.",13,10,13,10
    DB	"Increase files= in CONFIG.SYS."
    DB	13,10
    DB	"$"

SystemIni_Not_FoundAcc LABEL BYTE
    DB	"Access denied to the system initialization file needed to run",13,10
    DB	"Windows.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"

SystemIni_Not_FoundShr LABEL BYTE
    DB	"Sharing violation opening the system initialization file needed to",13,10
    DB	"run Windows.",13,10,13,10
    DB	"Quit the program that has SYSTEM.INI open, make sure network files have",13,10
    DB	"appropriate attributes, or restart your system."
    DB	13,10
    DB	"$"

;	The SYSTEM.INI file was not found. It is located by WIN386 by
;	looking first in the environment for a variable with the
;	name "SYSTEM.INI". If that is found, that is the ONLY place

;********
;  no Win386 section in SYSTEM.INI
PUBLIC SystemIni_Invalid
SystemIni_Invalid LABEL BYTE
    DB	"System initialization file required to run Windows in 386 enhanced",13,10
    DB	"mode is incomplete.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"
;	The SYSTEM.INI file does not contain the required section "386ENH"
;	which should contain a list of devices to load.

%OUT these need to incorporate device name better
;********
; DEVICE load error messages. Message followed by device's <filename>
;
;  Device file not found
PUBLIC Device_Not_FoundGen
PUBLIC Device_Not_FoundPnF
PUBLIC Device_Not_FoundFnF
PUBLIC Device_Not_FoundOF
PUBLIC Device_Not_FoundAcc
PUBLIC Device_Not_FoundShr

Device_Not_FoundFnF LABEL BYTE
Device_Not_FoundPnF LABEL BYTE
Device_Not_FoundGen LABEL BYTE
    DB	"Cannot find a device file that may be needed to run Windows in",13,10
    DB	"386 enhanced mode.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"

Device_Not_FoundOF LABEL BYTE
    DB	"Insufficient file handles to open a device file that may be needed",13,10
    DB	"to run Windows in 386 enhanced mode.",13,10,13,10
    DB	"Increase files= in CONFIG.SYS."
    DB	13,10
    DB	"$"

Device_Not_FoundAcc LABEL BYTE
    DB	"Access denied trying to open a device file that may be needed",13,10
    DB	"to run Windows in 386 enhanced mode.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"

Device_Not_FoundShr LABEL BYTE
    DB	"Sharing violation opening a device file that may be needed",13,10
    DB	"to run Windows in 386 enhanced mode.",13,10,13,10
    DB	"Quit the program that has the file open, make sure network files have",13,10
    DB	"appropriate attributes, or restart your system."
    DB	13,10
    DB	"$"
;	This message will occur when a SYSTEM.INI entry specifying a
;	VxD to load (DEVICE=<filename>, could not be located. The
;	<filename> parameter must be fully specified or WIN386 will look
;	in the same directory as where WIN386.EXE is located. The PATH
;	environment variable WILL NOT be used. If the <filename> parameter
;	does not specify a drive letter, the drive that WIN386 is located
;	on will be used.

;  Duplicate Device
PUBLIC Device_Duplicate
Device_Duplicate LABEL BYTE
    DB	"A device has been specified more than once in the SYSTEM.INI file, or",13,10
    DB	"a device specified in SYSTEM.INI conflicts with a device which is being",13,10
    DB	"loaded by an MS-DOS device driver or application.",13,10
    DB	"Remove the duplicate entry from the SYSTEM.INI file and restart Windows.",13,10
    DB	13,10
    DB	"Duplicated device:  $"
;	This message will occur when a SYSTEM.INI entry specifies a device
;	with the same device ID as one which has already been loaded. Examples
;	would be listing the same device twice, or listing multiple display
;	devices.

;  Device file invalid
PUBLIC Device_File_Bad
Device_File_Bad LABEL BYTE
    DB	"A device file specified in the SYSTEM.INI file is corrupted.",13,10
    DB	"It may be needed to run Windows in 386 enhanced mode.",13,10,13,10
    DB	"You need to run the Setup program again."
    DB	13,10
    DB	"$"
;	A SYSTEM.INI entry specifying a device, specified a file that
;	is not a valid WIN386 device.

;  Device terminated boot
PUBLIC Device_Sys_Crash
Device_Sys_Crash LABEL BYTE
    DB	"Cannot use a device specified in the SYSTEM.INI file. The device may be",13,10
    DB	"necessary to run Windows in 386 enhanced mode.",13,10,13,10
    DB	"If you experience problems, run the Setup program again."
    DB	13,10
    DB	"$"
;	A device has determined that the computer system is not compatible
;	with Windows/386. This message may be followed by a message
;	generated by the device explaining what the problem is. In some
;	cases it will be possible to remove the device from WIN386 and
;	everything will work. In other cases, some piece of software will
;	need to be removed from the system or some piece of hardware
;	reconfigured or an alternative device that understands the hardware
;	configuration loaded instead.

;  Driver not loaded
PUBLIC Device_Not_Loaded
Device_Not_Loaded LABEL BYTE
    DB	"Cannot load a device specified in the SYSTEM.INI file for Windows",13,10
    DB	"in 386 enhanced mode. The performance of Windows will not be affected."
    DB	13,10
    DB	"$"
;	A device has not found the necessary environment for it to be
;	functional so it has removed itself from the system. The device
;	is not one that is required for system to be functional.

EndMsg

_DATA	ENDS

END
