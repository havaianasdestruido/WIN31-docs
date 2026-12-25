;-------------------------------------------------------------------------
;
; MODULE TTYDATA.ASM - Definition of WINOLDAP data
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;

	.xlist
	include tty.inc
	include wcmacros.inc

	NOTEXT		= 1
	NOGDICAPMASKS	= 1
	NOMB		= 1
	NOVK		= 1
	NOWH		= 1
	NOMST		= 1
	NORASTOPS	= 1
	NOMETAFILE	= 1
	NOWM		= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include wshelloc.inc
	include windows.inc
	include vmda.inc
	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;

sBegin	cdata


globalW 	GlobalFlags,0		; Global state flags
globalW 	WiredPmSeg,0		; Global Wire of PostMessage seg
globalW 	NumOldApps,0		; Number of valid PhysVMTable entries
globalW 	HwndHKMaster,0		; Window handle of the "hot key master"

;
; IMPORTANT NOTE!!!!!! PhysVMTable MUST not have an offset of 0. This
;	is because we wish to perform a 0 test on ThisPhysEnt which
;	means 0 must not be a valid value for ThisPhysEnt
;
	public	PhysVMTable,PhysVMTableEnd
PhysVMTable	db (MAX_PHYS_VM * (SIZE Phys_VM_Ent)) dup (0)
PhysVMTableEnd	Label Byte

globalB 	SwitcherNest,0		; Count of ALT-TAB entry

	public	WndHotKeyBuf
WndHotKeyBuf	db	MAXHKYINFOSIZE dup (?)	; Buffer for Windows Hot key
						;   defines

		public	CmdEnvSz
CmdEnvSz	db	"     " 		; Command environment size in
						;   bytes (decimal) as a string.
;
; Names of various things
;
		public	szPif,szMemory,szComp,szCommand,szComSpec,szFntChange
		public	szTEMP,TTYName,ICOName,DDESrvNm,DDETopic,DDEIcItem
		public	DDETtItem,DDEWdItem,ProfileSect,ProfileFile,szExtChk
		public	szMouseInDosBox

szPif		db	'PIF',0 		; PIF directory and PIF extension
szMemory	db	'MEMORY',0		; WIN.INI string for memory values
szComp		db	'COMPATIBLE',0		; WIN.INI string for behavior
szCommand	db	'COMMAND.COM',0 	; Name of DOS command interpreter
szComSpec	db	'COMSPEC='		; Correct command (full path) in envir
szTEMP		db	'TEMP=' 		; envir string for temp directory
szFntChange	db	'FONTCHANGEENABLE',0	; SYSTEM.INI setting for fontchange
szMouseInDosBox	db	'MOUSEINDOSBOX',0	; by default 1
szExtChk	db	'EXTENTIONCHECKING',0	; SYSTEM.INI setting for .COM .EXE .BAT extension checking
TTYName 	db	'tty',0 		; String for class registration
ICOName 	db	'DOSICO',0		; Name of our std ICON
ProfileSect	db	"NONWINDOWSAPP",0	; Section in SYSTEM.INI
ProfileFile	db	"SYSTEM.INI",0		; Name of SYSTEM.INI
;
; MAKE SURE ALL OF THE ATOM TEXTS ARE ALL UPPER CASE.
;
DDESrvNm	db	'SHELL',0		; DDE Server name
DDETopic	db	'APPPROPERTIES',0	; The get properties topic
DDEIcItem	db	'GETICON',0		; The get icon item name
DDETtItem	db	'GETDESCRIPTION',0	; The get title item name
DDEWdItem	db	'GETWORKINGDIR',0	; The get working dir item name

sEnd	cdata

sBegin	code
	assumes cs,code

sEnd	code
	end
