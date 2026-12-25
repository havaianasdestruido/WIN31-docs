;
; spmes.asm
;
; strings that need to be localized for swapfile.
;
;

	TITLE	Message texts for SPART

PAGE	58,132

CONST	SEGMENT WORD PUBLIC 'DATA'
CONST	ENDS

_BSS	SEGMENT WORD PUBLIC 'DATA'
_BSS	ENDS

_DATA	SEGMENT WORD PUBLIC 'DATA'
_DATA	ENDS

DGROUP	    GROUP   CONST, _BSS, _DATA

ASSUME	DS:DGROUP

_DATA	 SEGMENT

	public	_NOPFILE
	public	_DOSPART
	public	_BADDOSVER
	public	_BADPFILE
	public	_INSUFFDISKF
	public	_INSUFGOODDISKF
	public	_FRAGDISK
	public	_NEWSIZETOOSMALL
	public	_NEWSIZETOOBIG
	public	_WRONGDIR
	public	_RUNUNDWIN386
	public	_HELP
	public	_TOOMANYTASKS
	public	_SPARTMSG
	public	_RUNON286
	public	_NO_EXT_MEMORY	

	public	_szDeleteMsg
	public	_szSpart
	public	_SIZEMSG
	public	_BYTESMSG
	public	_WINDOWSSETUP
	public	_SWAPFILECOULDNOT
	public	_ONDRIVE
	public	_BOGUSDRIVER
	public	_BADSECTSIZE
;
; Messages
;
_BADSECTSIZE	DB	"Drive %c: is not suitable for a permanent swap file because its sector size is not 512 bytes.",0

;_BOGUSDRIVER	DB	"Your CONFIG.SYS file contains a device driver that is incompatible with Swapfile.",13,10,13,10
;		DB	"See the User's Guide for more information.",0

_BOGUSDRIVER	DB	"Swapfile has detected a hard disk partitioning scheme that is incompatible with Swapfile.",13,10,13,10
		DB	"See the User's Guide for more information.",0

_ONDRIVE	DB	"on drive %c:",0
_szDeleteMsg	DB	"Swap file deleted",0
_szSpart	DB	"Swapfile",0
_SIZEMSG	DB	"A %luK permanent Windows swap file exists on drive %c:",0
_BYTESMSG	DB	"%luK bytes",0
_WINDOWSSETUP	DB	"Windows Setup",0
_SWAPFILECOULDNOT	DB	"Swapfile could not find any drives suitable for creating a swapfile",0

_BADPFILE	DB	"The permanent Windows swap file on your hard disk has been deleted or "
		DB	"corrupted. Run Swapfile again to create a new permanent swap file.",0

_NOPFILE	DB	"No permanent Windows swap file created.",0

_DOSPART	DB	"Swapfile has created a %uK permanent Windows swap file on drive %c:.",0

_INSUFFDISKF	DB	"Disk drive %c: has insufficient disk space to create a permanent Windows swap file.",13,10,13,10
		DB	"To increase available space, delete one or more "
		DB	"files, then run a disk-compaction utility to reduce file fragmentation on the disk. "
		DB	"If you are able to free up at least 2048K of contiguous disk space, "
		DB	"run Swapfile again.",0

_INSUFGOODDISKF	DB	"Disk drive %c: has insufficient contiguous disk space "
		DB	"to create a permanent Windows swap file.",13,10,13,10

		DB	"To make more contiguous space available, run a disk-compaction utility "
		DB	"to reduce file fragmentation on the disk.  If you are able to free at "
		DB	"least 2048K of contiguous space, run Swapfile again",0

_FRAGDISK	DB	"You can create a permanent swap file on disk drive %c:. However, you will get better "
		DB	"performance if you first run a disk-compaction utility to reduce file fragmentation.",13,10,0

_NO_EXT_MEMORY	DB	"Insufficient extended memory to run Windows in 386 enhanced mode",13,10,13,10
		DB	"Do you want to continue anyway?",0

_BADDOSVER	DB	"Unsupported DOS version; upgrade to DOS version 3.1 or higher.",0

_RUNUNDWIN386	DB	"You cannot perform this operation while Windows is running in 386 enhanced mode or standard mode. "
		DB	"Exit Windows, then run it in real mode by typing ",34,"WIN /R",34," at the DOS prompt.",0

_RUNON286	DB	"Swapfile runs on 80386 or 80486 processors only.", 0


_NEWSIZETOOSMALL DB	"Size cannot be smaller than the minimum possible swap file size.",13,10,0
_NEWSIZETOOBIG	DB	"Size cannot exceed the maximum possible swap file size.",13,10,0


_HELP		DB	"Total free disk space:", 13,10
		DB	"    The total amount of contiguous and non-contiguous free disk space currently available.",13,10,13,10

		DB	"Largest possible swap file size:",13,10
		DB	"    The largest swap file size Swapfile "
		DB	"will allocate to a permanent Windows swap file. The swap file can be no larger than "
		DB	"the largest contiguous block of free disk space.",13,10,13,10

		DB	"Recommended swap file size:",13,10
		DB	"    The swap file size that Swapfile recommends, "
		DB	"based on how much memory and disk space is available. Swapfile will not recommend a swap file size "
		DB	"that will use more than 50% of the total free disk space.",13,10,13,10

		DB	"Next Drive button:",13,10
		DB	"    If you have more than one hard disk drive, choose Next Drive to cycle through "
		DB	"the drives to find the optimum location for your swap file.",13,10,13,10

		DB	"Create button:",13,10
		DB	"    Choose Create to create a swap file of the selected size on the selected drive.",13,10,13,10

		DB	"UP ARROW or DOWN ARROW buttons:",13,10
		DB	"    You can use these buttons to change the swap file size. "
		DB	"The smaller the swap file, the less virtual memory Windows will have; the "
		DB	"larger the swap file, the more virtual memory.",0
; this doesn't fit on EGA or CGA
; 		DB	"The optimum swap file size "
;		DB	"depends on several factors, including how much memory your system has, "
;		DB	"how much contiguous disk space is available, and the type and size of "
;		DB	"applications you run.",0


_WRONGDIR	DB	"A %luK permanent Windows swap file already exists on drive %c:.",13,10,13,10

		DB	"Either you have another Windows installation on this machine, or " 
		DB	"you have renamed, moved or deleted the specification file.",13,10,13,10

		DB	"Do you want Swapfile to remove the swap file from this disk drive?",0

_TOOMANYTASKS	DB	"Cannot run Swapfile when any other applications are running. "
		DB	"To use Swapfile, close all applications and start Swapfile again.",0


_SPARTMSG	DB	"You can dramatically improve Windows' performance by reserving some disk space "
		DB	"for Windows' exclusive use. Windows can then use that space as if it were extra memory.",13,10,13,10

		DB	"On your system, Setup can set aside %luK on drive %c:.",13,10,13,10

		DB	"Do you want Setup to do this?",0


_DATA	 ENDS	
	END	
