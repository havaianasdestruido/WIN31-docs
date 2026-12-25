;----------------- define constants --------------------------------


SECT_LEFT	equ	byte ptr '['
SECT_RIGHT	equ	byte ptr ']'
CARRETURN	equ	byte ptr 13
LINEFEED	equ	byte ptr 10
SPACE		equ	byte ptr ' '
TAB		equ	byte ptr 09
CRLF		equ	0A0Dh

;---------------- define constants ----------------------------------

LeftSect    DB '['
; these next two must stay together
RightSect   DB ']'
CarRetLF    DB 13,10
EquStr	    DB '='

; these next two MUST stay together 
sysini		db	'system.ini',0
		db	71	dup	(0)
szsection	db	'nonwindowsapp',0
szstandard	db	'standard',0
szboot		db	'boot',0
szNetHeapSize	db	'netheapsize',0
szGlobalHeapSiz db	'globalheapsize',0
szSwapDisk	db	'swapdisk',0
szMinUserSpace	db	'minuserdiskspace',0
;;szAsynchNet	db	'netasynchswitching',0

prompt	db	'PROMPT'
winpmt	db	'WINPMT'
promptlen	equ	6

;----------------- Messages --------------------------------------------

IF 0
SIniABSMess	db	'Cannot find the system initialization file needed to run Windows;',0dh,0ah
		db	0dh,0ah
		db	'run Setup again.',0dh,0ah,'$'			
ENDIF
IFDEF	DEBUG
Err_Low_On_Mem	db	'Not enough memory to read system.ini',0dh,0ah,'$'
ENDIF
IF 0
Err_Read_SIni	db	'Error in reading system.ini',0dh,0ah,'$'
ENDIF
ERR_NO_EXE      db 	'Executable Not Found',0dh,0ah,'$'

no_r_message	db	0dh,0ah
		db 	'This version of Windows does not run in real mode.',0dh,0ah
		db 	0dh,0ah
		db	'To run Windows in standard mode, type win /s.',0dh,0ah
		db	'To run Windows in 386 enhanced mode, type win /3.',0dh,0ah,'$'

info_message	db	0dh,0ah
	db 'Starts Windows.',0dh,0ah,0dh,0ah
	db 'WIN [/3] [/S] [/B] [/D:[F][S][V][X]]',0dh,0ah,0dh,0ah
	db '/3    Starts Windows in 386 enhanced mode.',0dh,0ah
	db '/S    Starts Windows in standard mode.',0dh,0ah
	db '/B    Creates a file, BOOTLOG.TXT, that records system messages generated',0dh,0ah
	db '      during system startup (boot).',0dh,0ah
	db '/D    Used for troubleshooting when Windows does not start correctly.',0dh,0ah
	db '  :F  Turns off 32-bit disk access.',0dh,0ah
	db '      Equivalent to SYSTEM.INI file setting: 32BitDiskAccess=FALSE.',0dh,0ah
	db '  :S  Specifies that Windows should not use ROM address space between',0dh,0ah
	db '      F000:0000 and 1 MB for a break point.',0dh,0ah
	db '      Equivalent to SYSTEM.INI file setting: SystemROMBreakPoint=FALSE.',0dh,0ah
	db '  :V  Specifies that the ROM routine will handle interrupts from the hard',0dh,0ah
	db '      disk controller.',0dh,0ah
	db '      Equivalent to SYSTEM.INI file setting: VirtualHDIRQ=FALSE.',0dh,0ah
	db '  :X  Excludes all of the adapter area from the range of memory that Windows',0dh,0ah
	db '      scans to find unused space.',0dh,0ah
	db '      Equivalent to SYSTEM.INI file setting: EMMExclude=A000-FFFF.',0dh,0ah,0dh,0ah
patch_info_message1	label BYTE
	db 'In this configuration, WIN without any switches will launch '
patch_info_message2	label BYTE
	db 'enhanced mode.',0dh,0ah,'$'

standard_mode	db	'standard'

increaselogosize db	'Increase logocopy size',0dh,0ah,'$'
HeapSizeTooLarge        db      'NetHeapSize value too large.',0dh,0ah
			db      'Reduce the size below 64K.',0dh,0ah,'$'

EnhancedActive  db      'You are already running Enhanced mode Windows.',0dh,0ah
		db	0feh,' Press ALT+ENTER to switch this MS-DOS prompt between a window',0dh,0ah
		db	'  and a full screen.',0dh,0ah
		db      '$'

CommonMessage	db	0feh,' Type Exit and press Enter to quit this MS-DOS prompt and',0dh,0ah
		db	'  return to Windows.',0dh,0ah
		db	0feh,' Press ALT+TAB to switch to Windows or another application',0dh,0ah
		db	'$'

StdActive       db      'You are already running Standard mode Windows.',0dh,0ah
		db      '$'

RealActive      db      'You are already running Real mode Windows.',0dh,0ah
		db      '$'

win30		db      'You are already running Windows.',0dh,0ah
		db      '$'

msdpmi		db	'The MS-DOS Protected Mode Interface (MSDPMI) is running on this computer.', 0dh, 0ah
		db	'You cannot start Windows when it is running.  To quit the MSDPMI, type', 0dh, 0ah
		db	'exit and then press Enter.', 0dh, 0ah
		db	'$'

dosil		db	'Non-Fatal error detected: error #2726',0dh,0ah
		db	'Please contact Windows 3.1 beta support',0dh,0ah
		db	'Press ENTER to exit or C to continue','$'
