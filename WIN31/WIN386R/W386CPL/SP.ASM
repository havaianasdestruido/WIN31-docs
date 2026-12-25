	TITLE	Assembler helper routines for spart.c

PAGE	58,132

;
; NOTE that we are actually LARGE model, this decl doesn't actually
; do much of anything in our case.
;
memC	EQU	1		; Compact model
?PLM	=	0		; C calling convention
?WIN	=	0		; Not windows
.286

include cmacros.inc

NOTEXT		= 1
NOGDICAPMASKS	= 1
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

include windows.inc

include spart.inc
include dpb.inc
include dirent.inc

;
; C prototypes for the routines in here.
;
;extern void near	   FlushDOS(void);
;extern char near	   IsPartDrv(int,int);
;extern void near	   GetVolumeLabel(int,char far *);
;extern int near	   GetDrvParms(int,DParms far *);
;extern unsigned long near GetDiskFreeBytes(int);
;extern unsigned long near ReadFAT(int,unsigned char huge *,DParms far *);
;extern int near	   WriteFAT(int,unsigned char huge *,DParms far *);
;extern unsigned int near  CheckW386(void);
;extern int near	   FixPartFile(unsigned int,char far *,DParms far *,unsigned int,unsigned long);
;extern int near	   GetPartFileClus(unsigned int,char far *,DParms far *,unsigned int far *);
;extern unsigned long near SetMaxMMGRBytes(void);
;extern int near	   SetAttrib(unsigned char far *,unsigned int);
;extern unsigned int near  GetAttrib(unsigned char far *);
;extern int near	   unlink(unsigned char far *);
;extern int near	   commit(int);
;extern int near	   GetPageFileInfo(unsigned char far *,
;					   unsigned char far *,
;					   unsigned long far *,
;					   unsigned long far *,
;					   int far *,int far *,int far *,
;					   int far *,int far *);
;extern unsigned long near GetPageFileCurTmpSz(void);
;extern void near	   ChangePageFileInfo(void);
;extern void near	   InitDOSSpart(void);
;

IFDEF WINAPP
ExternA _AHINCR

ExternFP GetDriveType,PASCAL
ExternFP GetFreeSpace,PASCAL
ExternFP AllocSelector,PASCAL
ExternFP FreeSelector,PASCAL
ExternFP SetSelectorBase,PASCAL
ExternFP SetSelectorLimit,PASCAL
ExternFP GlobalDOSAlloc,PASCAL
ExternFP GlobalDOSFree,PASCAL

DRIVE_REMOVABLE 	EQU	2
DRIVE_FIXED		EQU	3
DRIVE_REMOTE		EQU	4

ELSE
__AHINCR	EQU	1000h

ExternFP	strcpy
ExternFP	strcat

ENDIF

sBegin	DATA

    PUBLIC _WinFlags,_CurPermMaxSizeByt,_ReqPartSizeK,_ReserveBytes
    PUBLIC _MaxPartInterByt,_DlgSizeLim
    PUBLIC _CurTmpMaxSizeByt
    PUBLIC _MaxBytesExtMem,_dwContext,_Win386ShellAddr
    PUBLIC _VCDAPIAddr,_VPDAPIAddr,_lpUpDown,_lpArrowProc,_ScanMaxPartByt
    PUBLIC _rgbWindowColor,_rgbHiliteColor,_DlgCurSzK
    PUBLIC _SlackerPointer, _RecommendedMaxSize

_ReserveBytes		dd	0
_ReqPartSizeK		dd	0
_CurPermMaxSizeByt	dd	0
_WinFlags		dd	0
_CurTmpMaxSizeByt	dd	0
_MaxBytesExtMem 	dd	0
_dwContext		dd	0
_Win386ShellAddr	dd	0
_VCDAPIAddr		dd	0
_VPDAPIAddr		dd	0
_lpUpDown		dd	0
_lpArrowProc		dd	0
_MaxPartInterByt	dd	0
_DlgSizeLim		dd	0
_ScanMaxPartByt 	dd	26 DUP(0FFFFFFFFh)
_rgbWindowColor 	dd	0FF000000h	; Not a valid RGB color
_rgbHiliteColor 	dd	0FF000000h	; Not a valid RGB color
_DlgCurSzK		dd	0
_SlackerPointer 	dd	0
_RecommendedMaxSize	dd	0

IFNDEF WINAPP
PrevInt24		dd	0

argv0	label DWORD
			dw	0
env_seg 		dw	0

Next_Path		dd	0
argv0_end		dw	0

ELSE

DPMICStruc	label DWORD
DPMICedi	dd	0
DPMICesi	dd	0
DPMICebp	dd	0
		dd	0
DPMICebx	dd	0
DPMICedx	dd	0
DPMICecx	dd	0
DPMICeax	dd	0
DPMICflags	dw	0
DPMICes 	dw	0
DPMICds 	dw	0
DPMICfs 	dw	0
DPMICgs 	dw	0
DPMICip 	dw	0
DPMICcs 	dw	0
DPMICsp 	dw	0
DPMICss 	dw	0

ENDIF

;	THE DEVICE TABLE LIST HAS THE FORM:

SYSDEV	       STRUC
SDEVNEXT       DD    ?		    ;POINTER TO NEXT DEVICE HEADER
SDEVATT        DW    ?		    ;ATTRIBUTES OF THE DEVICE
SDEVSTRAT      DW    ?		    ;STRATEGY ENTRY POINT
SDEVINT        DW    ?		    ;INTERRUPT ENTRY POINT
SDEVNAME       DB    '        '	    ;NAME OF DEVICE (ONLY FIRST BYTE USED FOR BLOCK)
SYSDEV	       ENDS

;
; INT 25/26 buffer for DOS 4/5 extended call forms
;
DOS4_INT2526Buf ABS_32RW <>

	public	_PartSpecFileCont,_ScanSpecFileCont,_spfile

_PartSpecFileCont	PFileForm <>
_ScanSpecFileCont	db	(26 * (SIZE PFileForm)) DUP (0)

_spfile 		OPENSTRUC <>


	public	_MYosmajor,_MYosminor,_MYosversion,_WinVermajor,_WinVerminor
	public	_MYwinver

_MYosversion	 label	 word
_MYosminor	 db	 0
_MYosmajor	 db	 0

_MYwinver	 label	 word
_WinVerminor	 db	 0
_WinVermajor	 db	 0

;
; Following BOOL is actually a STATIC set at compile time. It indicates
;  whether this is the DOS or Windows version of the app.
;
	public	_fWin
IFDEF WINAPP
_fWin			dw	1
ELSE
_fWin			dw	0
ENDIF

    PUBLIC _SwapInProg,_BogusDrivers,_DidActiveWarn,_TmpInUseWarn,_ActiveCancel
    PUBLIC _fInteract,_IsWIN386,_PermCorrupt,_WIN386IsPerm,_WIN386PermFast
    PUBLIC _OverComVal,_IsValidPermSwap,_sphParentWnd,_spMyWnd,_PrevErrMd
    PUBLIC _bMouse,_hOldCurs,_hWaitCurs,_sphInst,_PagingOff
    PUBLIC _IsTmpSwap,_spfilehandle,_hInst,_wHelpMessage,_pszWin386,_pszNoMem
    PUBLIC _applets,_dosAX,_dosBX,_dosCX,_dosDX,_dosSI,_bOKtoLeave,_rEditRect
    PUBLIC _nCurSel,_pDelay,_bCursorLock,_avsTimeSlice,_avsDelay,_ArrowUp
    PUBLIC _ArrowDown,_rUp,_rDown,_bRight,_hParent,_DlgDoCreate,_NetDrv
    PUBLIC _NonDrpIndx,_PrmDrpIndx,_TmpDrpIndx,_HardDrv,_HiHardDrv,_HiNetDrv
    PUBLIC _dxDrive,_dyDrive,_dyItem,_dyText,_fSetup,_pNumChng,_InitDialDone
    PUBLIC _fFolded,_f300SpartCopied

_f300SpartCopied	dw	0
_fFolded		dw	0
_SwapInProg		dw	0
_BogusDrivers		dw	0
_DidActiveWarn		dw	0
_TmpInUseWarn		dw	0
_InitDialDone		dw	0
_ActiveCancel		dw	0
_fInteract		dw	0
_fSetup 		dw	0
_pNumChng		dw	0
_IsWIN386		dw	0
_PermCorrupt		dw	0
_WIN386IsPerm		dw	0
_WIN386PermFast 	dw	0
_OverComVal		dw	4
_IsValidPermSwap	dw	0
_sphParentWnd		dw	0
_spMyWnd		dw	0
_PrevErrMd		dw	0
_bMouse 		dw	0
_hOldCurs		dw	0
_hWaitCurs		dw	0
_sphInst		dw	0
_PagingOff		dw	0
_IsTmpSwap		dw	0
_NonDrpIndx		dw	0
_PrmDrpIndx		dw	0
_HardDrv		dw	0
_HiHardDrv		dw	0
_NetDrv 		dw	0
_HiNetDrv		dw	0
_dxDrive		dw	0
_dyDrive		dw	0
_dyItem 		dw	0
_dyText 		dw	0
_TmpDrpIndx		dw	0
_spfilehandle		dw	0
_hInst			dw	0
_wHelpMessage		dw	0
_pszWin386		dw	0
_pszNoMem		dw	0
_DlgDoCreate		dw	0
;; typedef struct {
;;	   int idIcon;
;;	   int idName;
;;	   int idInfo;
;;	   BOOL bEnabled;
;;	   DWORD dwContext;
;;	   PSTR pszHelp;
;; } APPLET_INFO;
;;
;; #define NUM_APPLETS 1
;;
;; extern APPLET_INFO applets[NUM_APPLETS];
;;
_applets		dw	8 DUP(0)
_dosAX			dw	0
_dosBX			dw	0
_dosCX			dw	0
_dosDX			dw	0
_dosSI			dw	0
_bOKtoLeave		dw	0
_rEditRect		dw	4 DUP(0)
_rUp			dw	4 DUP(0)
_rDown			dw	4 DUP(0)
_nCurSel		dw	0
_pDelay 		dw	0
_bCursorLock		dw	0
;; typedef struct
;;   {
;;     int lineup;	       /* lineup/down, pageup/down are relative */
;;     int linedown;	       /* changes.  top/bottom and the thumb	*/
;;     int pageup;	       /* elements are absolute locations, with */
;;     int pagedown;	       /* top & bottom used as limits.		*/
;;     int top;
;;     int bottom;
;;     int thumbpos;
;;     int thumbtrack;
;;     BYTE  flags;		 /* flags set on return 		  */
;;   } ARROWVSCROLL;
;;
;; extern ARROWVSCROLL avsTimeSlice = {1, -1, 10, -10,
;;				       SLICEMAX, SLICEMIN, DEFAULT_FOREGRD,
;;				       DEFAULT_FOREGRD};
;; extern ARROWVSCROLL avsDelay     = {1, -1, 10, -10,
;;				       DELAYMAX, DELAYMIN, DEFAULT_DELAY,
;;				       DEFAULT_DELAY};
SLICEMAX		EQU 10000
SLICEMIN		EQU 1
DELAYMAX		EQU 999
DELAYMIN		EQU 1
DEFAULT_DELAY		EQU 1
DEFAULT_MINSLICE	EQU 100
DEFAULT_FOREGRD 	EQU 100
DEFAULT_BACKGRD 	EQU 50
FOREBACKMAX		EQU 10000
FOREBACKMIN		EQU 1
_avsTimeSlice		dw	1
			dw	-1
			dw	10
			dw	-10
			dw	SLICEMAX
			dw	SLICEMIN
			dw	DEFAULT_FOREGRD
			dw	DEFAULT_FOREGRD
			dw	0
_avsDelay		dw	1
			dw	-1
			dw	10
			dw	-10
			dw	DELAYMAX
			dw	DELAYMIN
			dw	DEFAULT_DELAY
			dw	DEFAULT_DELAY
			dw	0

;; extern POINT ArrowUp[POINTSPERARROW] = {7,1, 3,5, 11,5};
;; extern POINT ArrowDown[POINTSPERARROW] = {7,13, 3,9, 11,9};
POINTSPERARROW		EQU	3

_ArrowUp		dw	7
			dw	1
			dw	3
			dw	5
			dw	11
			dw	5
_ArrowDown		dw	7
			dw	13
			dw	3
			dw	9
			dw	11
			dw	9

_bRight 		dw	0
_hParent		dw	0

;
; DIRECTORY and working buffer for various int 25/26 activities.
;
	public	SecBuf,DOS4_INT2526Buf

EntPerSec	dw	?

DIRBUFSZ	equ	1024
;
; Note that the above is 1024 and not 512. The primary reason for this is
; RAMDRIVE we use this buffer to read the RAMDRIVE boot sector and RAMDRIVE
; sector size CAN be set to 1024.
;
; We also go * 4 below just to be extra special safe. We do not want to
; risk data overruns on this buffer, so we make it extra large. The reason
; for this is the SetINT13DriveArray code in spoem.asm. It uses this
; buffer for an INT 25 to all the hard disks. At the time this is done,
; we HAVE NOT checked the hard disks to make sure they are 512 bytes
; per sector. We wish to do that later not at SetINT13DriveArray time.
; Phys sectors > 4096 bytes are very unlikely.
;
SecBuf		db	(DIRBUFSZ * 4) dup (?)

    PUBLIC _szSystemIni,_PartDOSFileEnt,_szSpart,_PermExistDrv
    PUBLIC _szSection,_PartDOSFile,_NoMemMsg,_ReqDOSDrive,_szNull
    PUBLIC _szPermDrv,_TmpDOSFile,_ReserveDrv,_szPaging,_szWin386Hlp
    PUBLIC _szPermSize,_PartSpecFileName,_CurTmpSwapFile,_szTSep
    PUBLIC _szTempDrv,_szTempSize,_szTempName,_szOverCom,_PartSpecFile
    PUBLIC _szIntl,_szsThou,_DlgCurTyp,_DlgCurDrv,_PrmDriveArray
    PUBLIC _TmpDriveArray,_MsgBuf,_MsgBuf2,_Non13DriveArray
    PUBLIC _RONetDriveArray,_CDROMDriveArray,_RemoveDriveArray
    PUBLIC _RAMDriveArray,_SbstJnDriveArray,_AssignDriveArray
    PUBLIC _szEnableFastdisk,_szEnableWarning,_szOn,_szOff

_PrmDriveArray		db	26 dup (0)	; Array of valid Perm drives
_TmpDriveArray		db	26 dup (0)	; Array of valid Temp drives
_Non13DriveArray	db	26 dup (0)	; Array of local fixed, non-int 13 drives
_RONetDriveArray	db	26 dup (0)	; Array of read only net drives
_CDROMDriveArray	db	26 dup (0)	; Array of CDROM drives
_RAMDriveArray		db	26 dup (0)	; Array of RAM drives
_RemoveDriveArray	db	26 dup (0)	; Array of floppy drives
_SbstJnDriveArray	db	26 dup (0)	; Array of SUBSTed drives
_AssignDriveArray	db	26 dup (0)	; Array of Assigned drives
_DlgCurTyp		db	0
_DlgCurDrv		db	0
_PermExistDrv		db	0
_ReqDOSDrive		db	0
_ReserveDrv		db	0
_szTSep 		db	","		; Thousands sep

_szSpart		db	80 dup (0)	; Title
_NoMemMsg		db	256 dup (0)	; Pre load nomem message

_MsgBuf 		db	256 dup (0)	; Message buffers
_MsgBuf2		db	256 dup (0)	; Message buffers

_PartDOSFileEnt 	db	DOSPARTDIRNM	; See spart.inc
_PartDOSFile		db	DOSPARTFILENM	; See spart.inc
_TmpDOSFile		db	TMPPARTFILENM	; See spart.inc
_PartSpecFileName	db	SPARTNAME	; See spart.inc

;
; SYSTEM.INI stuff used for read/write profile string.
;
_szSystemIni		db	"SYSTEM.INI",0
_szSection		db	"386ENH",0
_szPermDrv		db	"PermSwapDOSDrive",0
_szPermSize		db	"PermSwapSizeK",0
_szTempDrv		db	"PagingDrive",0
_szTempSize		db	"MaxPagingFileSize",0
_szTempName		db	"PagingFile",0
_szPaging		db	"Paging",0
_szOverCom		db	"PageOverCommit",0
_szIntl 		db	"Intl",0
_szEnableFastdisk	db	"32BitDiskAccess",0
_szEnableWarning	db	"32BitDiskWarning",0
_szOn			db	"on",0
_szOff			db	"off",0
_szNull 		db	0			; NUL string
;
; Name of our help file
;
_szWin386Hlp		db	"control.hlp",0
;
; Thousands seperator for numeric displays
;
_szsThou		db	"sThousand",0

;
; Stuff for Join Subst check
;
SubJnPacket	label byte
SrcNm	db	"A:\",0
DstNm	db	"A:\",(128 - 3) DUP (0)
SUBJNSZ EQU	$-SubJnPacket

;
; File name buffers
;
_PartSpecFile		db 130	dup (0)
_CurTmpSwapFile 	db 130	dup (0)

IFNDEF WINAPP
;
; Some environment related stuff only needed in the DOS version.
;
Novell_Flag	db	0
WinDir_Str	db	"WINDIR",0
Path_Str	db	"PATH",0
ENDIF

;
; Buffer for read only net drive check
;
CrtTmpBuf	db	"X:\SWAPTST"
CrtTmpSeed	db	"x",0

sEnd	DATA

IFDEF WINAPP

createSeg _SCODE,SCODE,BYTE,PUBLIC,CODE

sBegin	SCODE

assumes CS, SCODE

ELSE

sBegin	CODE

assumes CS, CODE

ENDIF

ExternNP   MungeMem

;** Int1 - Debug break routine
;
; void int1(void)
;
; This is FAR because this is used without a C prototype. Since we
; are large model, the default is FAR.
;
cProc int1, <FAR,PUBLIC>

cBegin
	int	1
cEnd

;** FlushDOS - Make sure stuff is written out on disk!!!!!
;
; void FlushDOS(void);
;
cProc FlushDOS, <PUBLIC>, <si,di>

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
cEnd

;** SetAttrib - set file attributes
;
; BOOL SetAttrib(unsigned char far *,WORD);
;
cProc SetAttrib, <PUBLIC>, <ds,si,di>

ParmD file
ParmW attrib

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	lds	dx,file
    assumes DS, NOTHING
	mov	cx,attrib
	mov	ax,4301h
	int	21h
	mov	ax,0001h	; Assume worked (TRUE)
	jnc	Setdone 	; did work
	dec	ax		; failed (FALSE)
Setdone:
cEnd

;** GetAttrib - Get file attributes (also test for file existance)
;
; WORD GetAttrib(unsigned char far *);
;
; Returns -1 if failure.
;
cProc GetAttrib, <PUBLIC>, <ds,si,di>

ParmD file

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	lds	dx,file
    assumes DS, NOTHING
	mov	ax,4300h
	int	21h
	mov	ax,cx
	jnc	Getdone 	; did work
	xor	ax,ax		; failed, return -1
	dec	ax
Getdone:
cEnd

;** unlink - delete a file
;
; BOOL unlink(unsigned char far *);
;
cProc unlink, <PUBLIC>, <ds,si,di>

ParmD file

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	lds	dx,file
    assumes DS, NOTHING
	mov	ax,4100h
	int	21h
	mov	ax,0001h	; Assume worked (TRUE)
	jnc	Unldone 	; did work
	dec	ax		; failed (FALSE)
Unldone:
cEnd

;** commit - commit a file
;
; BOOL commit(int);
;
cProc commit, <PUBLIC>, <si,di>

ParmW fileh

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	cmp	byte ptr [_MYosmajor],3
	jb	SlimeyCommit
	ja	EasyCommit
	cmp	byte ptr [_MYosminor],30
	jb	SlimeyCommit
EasyCommit:
	mov	bx,fileh
	mov	ax,6800h
	int	21h
	jmp	short setret

SlimeyCommit:
	mov	bx,fileh
	mov	ax,4500h
	int	21h
	jc	setret
	mov	bx,ax
	mov	ax,3E00h
	int	21h
setret:
	mov	ax,0001h	; Assume worked (TRUE)
	jnc	Comdone 	; did work
	dec	ax		; failed (FALSE)
Comdone:
cEnd

IFNDEF WINAPP

;** InitDOSSpart - do init for DOS version - DOS VERSION ONLY
;
; What this is mostly doing is INITing the OpenFile related stuff. It
; sets env_seg Novell_Flag and the argv[0] pointers.
;
;extern void near	   InitDOSSpart(void);
;
cProc InitDOSSpart, <PUBLIC>, <si,di>

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,5100h
	int	21h
	mov	es,bx
	mov	ax,word ptr es:[2Ch]
	mov	[env_seg],ax
	or	ax,ax
	jz	NoEnv
	mov	es, ax
	xor	di, di
	xor	al, al
	mov	cx, 0FFFFh
	cld
find_end:
	repne	scasb
	mov	bl, es:[di]
	or	bl, bl			;Q: end of environment?
	jnz	find_end		;   N:
	add	di, 3			;   Y: skip NUL & parameter cnt
					; es:di points to start of prog spec
	push	ds
	mov	si, es
	mov	ds, si
	mov	si, di
	xor	bx, bx
scan_name:
	lodsb
	cmp	al, '\'                 ;Q: separator?
	jne	fps_1			;   N:
	mov	bx, si
fps_1:	or	al, al			;Q: end of prog spec?
	jnz	scan_name		;   N:
	pop	ds
	mov	word ptr [argv0], di
	mov	word ptr [argv0+2], es
	mov	[argv0_end], bx
NoEnv:
    ;
    ; Set NOVELL flag if not set yet
    ;
	mov	ax,0DC00h		; Novell Presence call
	int	21h			; Running on Novell?
	inc	[Novell_Flag]		; Assume NOT Novell (flag now 1)
	or	al,al
	jz	OFNovellSet		; NOT ON NOVELL
	inc	[Novell_Flag]		; Novell (flag now 2)
OFNovellSet:
cEnd

;**	GetVersion - Get windows DOS version - DOS VERSION ONLY
;
; DWORD   FAR PASCAL GetVersion(void);
;
cProc GetVersion, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
?PLM = 0	;   is a PLM option, but it doesn't change what ParmX macro does

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,3000h
	int	21h
	xchg	al,ah
	mov	dx,ax
	mov	ax,0A03h	; Windows version 3.10.
cEnd

;**	Force_Upper_Case - Simple upper caser used for environment stuff
;			   DOS VERSION ONLY
;
; ENTRY:  AL = CHAR
; EXIT:   AL = upper cased Char
; USES:   AL,FLAGS
;
Force_Upper_Case PROC NEAR

	cmp	al, "a"
	jb	SHORT FUC_Done
	cmp	al, "z"
	ja	SHORT FUC_Done
	sub	al, "a"-"A"
FUC_Done:
	ret

Force_Upper_Case ENDP

;**	Compare_Strings case insensitive compare ds:si es:di DOS VERSION ONLY
;
; This routine DOS NOT check for NULL terminator match, it simply stops
; after the NUL in DS:SI. Caller must check NUL terminator on ES:DI. This
; allows for "chain string" things to be read.
;
; ENTRY: DS:SI ES:DI -> strings to compare
;
; EXIT:  Carry clear if match else carry set.
;	   if carry clear CX is count of chars in DS:SI string excluding
;		the trailing NUL.
;
; USES:  CX,FLAGS
;
Compare_Strings PROC NEAR

	push	ax
	push	bx
	push	si
	push	di

	xor	cx, cx
	cld
CS_LoopX:
	lodsb
	test	al, al
	jz	SHORT CS_Match
IFDEF	DBCS
	JmpNotDbcR	CS_NoDbcX
	cmp	al,[di]
	jne	SHORT CS_Failed
	inc	di
	cld
	lodsb
	cmp	al,[di]
	jne	SHORT CS_Failed
	inc	cx
	inc	cx
	jmp	CS_LoopX
CS_NoDbcX:
ENDIF	; DBCS
	call	Force_Upper_Case
	mov	bl, al
	mov	al, BYTE PTR ES:[di]
	inc	di
	call	Force_Upper_Case
	cmp	al, bl
	jne	SHORT CS_Failed
	inc	cx
	jmp	CS_LoopX

CS_Failed:
	stc
	jmp	SHORT CS_ExitX

CS_Match:
	clc
CS_ExitX:
	pop	di
	pop	si
	pop	bx
	pop	ax
	ret

Compare_Strings ENDP

;**	Get_Environment_String - Search for string in env DOS VERSION ONLY
;
;
;   ENTRY:
;	DS:SI = pointer to ASCIIZ string environment variable name
;
;   EXIT:
;	If carry is set then
;	    Environment string was not found
;	else
;	    ES:DX = pointer to ASCIIZ string value of environment variable
;
;   USES:
;	ES, DX, Flags
;
Get_Environment_String PROC NEAR
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	push	ax
	push	cx
	push	si
	push	di

	mov	di,[env_seg]
	or	di,di
	jz	GES_Failed
	mov	es,di
	xor	di,di
GES_Env_Str_Loop:
	cmp	BYTE PTR es:[di], 0		; Q: At end of environment?
	je	SHORT GES_Failed		;    Y: Couldn't find string
	call	Compare_Strings 		;    N: Q: Match?
	jc	SHORT GES_Try_Next		;	   N: Try next
	add	di,cx
	cmp	BYTE PTR es:[di], "="		;	   Y: Q: Really match?
	jne	SHORT GES_Try_Next		;		 N: Try next
	lea	dx, [di+1]			;		 Y: Found it!
	clc
	jmp	SHORT GES_Exit

GES_Try_Next:					; Scan until NULL encountered
	xor	ax, ax
	cld
GES_Find_End:
	scasb
	jne	GES_Find_End
	jmp	GES_Env_Str_Loop		; Loop until found or fails

GES_Failed:
	stc
GES_Exit:
	pop	di
	pop	si
	pop	cx
	pop	ax
	ret

Get_Environment_String ENDP

;**	OpenFile - Open a file
;
; int  FAR PASCAL OpenFile(LPSTR, LPOFSTRUCT, WORD);
;
;
cProc OpenFile, <PASCAL,FAR,PUBLIC>, <ds,si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmD PFile
ParmD POpenStruc
ParmW Flags

?PLM = 0

LocalW DSeg

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	DSeg,ds
	lds	si,PFile
    assumes DS, NOTHING
	les	bx,POpenStruc
	push	ds
	pop	ax
	push	es
	pop	cx
	cmp	ax,cx
	je	SegsEq
opmExitErrJ:
	jmp	opmExitErr

SegsEq:
	cmp	ax,DSeg
	jne	opmExitErrJ
    assumes DS, DATA
	mov	dx,si
	lea	bx,[bx.opFile]
	test	Flags,OF_CREATE
	jz	NotCrt
	mov	di,bx
	cld
CpyFile:
	lodsb
	stosb
	or	al,al
	jnz	CpyFile
	xor	cx,cx
	mov	ax,3C00h
	int	21h
	jmp	opmExit

NotCrt:
    ;
    ; Check to see if string has a drive letter or path seps. If
    ;	it does, then do a direct open only (no search)
    ;
IFDEF	DBCS
	mov	al,[si]
	JmpNotDbcR	NoDbc0
	jmp	short IsDbc0
NoDbc0:
ENDIF	; DBCS
	cmp	byte ptr [si+1],':'
	je	opmNoSrchJ
IFDEF	DBCS
IsDbc0:
ENDIF	; DBCS
	mov	cx,128
	cld
ChkLp1:
	lodsb
	or	al,al
	jz	DoSrch
	cmp	al,'\'
	je	opmNoSrchJ
	cmp	al,'/'
	je	opmNoSrchJ
	loop	ChkLp1
	jmp	short DoSrch

opmNoSrchJ:
	jmp	opmNoSrch

DoSrch:

; We don't use open test for existance, rather we use get
; file attributes.  This is because if we are using Novell
; netware, opening a file causes Novell to execute its
; own path searching logic, but we want our code to do it.
    ;
    ; Look in WINDIR
    ;
	push	es
	push	dx
	mov	si,dataoffset WinDir_Str
	call	Get_Environment_String
	jc	opmNoWinDirP
	push	es
	push	dx
	push	ds
	mov	di,bx
	pop	es		; ES:DI -> Buffer
	pop	si
	pop	ds		; DS:SI -> WinDir string
	cmp	byte ptr [si],0
	je	opmNoWinDirP
	cld
CpLp1:
	lodsb
	cmp	al,'/'
	jne	NoPathSepFix1
	mov	al,'\'
NoPathSepFix1:
	stosb
IFDEF	DBCS
	JmpNotDbcR	NoDbc1
	cld
	lodsb
	stosb
	cmp	byte ptr [si],0
	je	DirSl1
NoDbc1:
ENDIF	; DBCS
	or	al,al
	jnz	CpLp1
	dec	di		; Point at NUL
	cmp	byte ptr es:[di-1],':'		; Just a drive letter?
	je	GotTrlSep1			; Yes, no path sep
	cmp	byte ptr es:[di-1],'\'          ; Already got trailing path sep?
	je	GotTrlSep1			; Yes
IFDEF	DBCS
DirSl1:
ENDIF	; DBCS
	mov	al,'\'
	stosb
GotTrlSep1:
	push	es
	pop	ds
	pop	dx
	pop	es
	mov	si,dx			; DS:SI -> input name
CpLp2:
	lodsb
	stosb
	or	al,al
	jnz	CpLp2
	xchg	dx,bx			; DS:DX -> name in buffer
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	OFSkipGet1		; No
	mov	ax, 4300h		; Get file attributes
	int	21h			; Does the file exist?
	xchg	dx,bx
	jc	opmNoWinDir
	xchg	dx,bx			; DS:DX -> name in buffer
OFSkipGet1:
	mov	ax, Flags
	and	ax, OF_READ+OF_WRITE+OF_READWRITE+OF_SHARE_COMPAT+OF_SHARE_EXCLUSIVE+OF_SHARE_DENY_WRITE+OF_SHARE_DENY_READ+OF_SHARE_DENY_NONE
	mov	ah, 3Dh 		; open
	int	21h			; go open that baby up.
	xchg	dx,bx
	jc	opmNoWinDir
	jmp	opmExit 		; nc means success

opmNoWinDirP:
	pop	dx
	pop	es
opmNoWinDir:
    ;
    ; Look in ARGV[0]
    ;
	push	ds
	mov	di,bx
	lds	si, [argv0]
	mov	ax,ds
	or	ax,si
	jz	opmNoArgV0
	cld
CpLp3:
	cmp	si,es:[argv0_end]
	jae	Cp3Dn
	lodsb
	cmp	al,'/'
	jne	NoPathSepFix2
	mov	al,'\'
NoPathSepFix2:
	stosb
IFDEF	DBCS
	JmpNotDbcR	NoDbc2
	cld
	lodsb
	stosb
	cmp	byte ptr [si],0
	je	DirSl2
NoDbc2:
ENDIF	; DBCS
	or	al,al
	jnz	CpLp3
	dec	di				; Point at NUL
Cp3Dn:
	cmp	byte ptr es:[di-1],':'		; Just a drive letter?
	je	GotTrlSep2			; Yes, no path sep
	cmp	byte ptr es:[di-1],'\'          ; Already got trailing path sep?
	je	GotTrlSep2			; Yes
IFDEF	DBCS
DirSl2:
ENDIF	; DBCS
	mov	al,'\'
	stosb
GotTrlSep2:
	pop	ds
	mov	si,dx			; DS:SI -> input name
CpLp4:
	lodsb
	stosb
	or	al,al
	jnz	CpLp4
	xchg	dx,bx			; DS:DX -> name in buffer
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	OFSkipGet2		; No
	mov	ax, 4300h		; Get file attributes
	int	21h			; Does the file exist?
	xchg	dx,bx
	jc	opmNoArgV0
	xchg	dx,bx			; DS:DX -> name in buffer
OFSkipGet2:
	mov	ax, Flags
	and	ax, OF_READ+OF_WRITE+OF_READWRITE+OF_SHARE_COMPAT+OF_SHARE_EXCLUSIVE+OF_SHARE_DENY_WRITE+OF_SHARE_DENY_READ+OF_SHARE_DENY_NONE
	mov	ah, 3Dh 		; open
	int	21h			; go open that baby up.
	xchg	dx,bx
	jc	opmNoArgV0
	jmp	opmExit 		; nc means success

opmNoArgV0:
    ;
    ; Look in Current Working Directory
    ;
	mov	di,bx
	mov	si,dx
	mov	ah,19h
	int	21h
	mov	dl,al
	inc	dl
	add	al,'A'
	cld
	stosb
	mov	ax,"\:"
	stosw
	xchg	si,di
	mov	ax,4700h
	int	21h
	xchg	si,di
	mov	dx,si
	jc	opmNoCWD
	mov	si,di
	cld
CpLp5:
	lodsb
IFDEF	DBCS
	JmpNotDbcR	NoDbc3
	cld
	lodsb
	cmp	byte ptr [si],0
	jne	NoDbc3
	mov	di,si
	jmp	DirSl3
NoDbc3:
ENDIF	; DBCS
	or	al,al
	jnz	CpLp5
	mov	di,si
	dec	di				; Point at NUL
	cmp	byte ptr [di-1],':'		; Just a drive letter?
	je	GotTrlSep3			; Yes, no path sep
	cmp	byte ptr [di-1],'\'             ; Already got trailing path sep?
	je	GotTrlSep3			; Yes
IFDEF	DBCS
DirSl3:
ENDIF
	mov	al,'\'
	stosb
GotTrlSep3:
	mov	si,dx			; DS:SI -> input name
CpLp6:
	lodsb
	stosb
	or	al,al
	jnz	CpLp6
	xchg	dx,bx			; DS:DX -> name in buffer
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	OFSkipGet3		; No
	mov	ax, 4300h		; Get file attributes
	int	21h			; Does the file exist?
	xchg	dx,bx
	jc	opmNoCWD
	xchg	dx,bx			; DS:DX -> name in buffer
OFSkipGet3:
	mov	ax, Flags
	and	ax, OF_READ+OF_WRITE+OF_READWRITE+OF_SHARE_COMPAT+OF_SHARE_EXCLUSIVE+OF_SHARE_DENY_WRITE+OF_SHARE_DENY_READ+OF_SHARE_DENY_NONE
	mov	ah, 3Dh 		; open
	int	21h			; go open that baby up.
	xchg	dx,bx
	jc	opmNoCWD
	jmp	opmExit 		; nc means success

opmNoCWD:
    ;
    ; Look in the path
    ;
	push	dx
	mov	si,dataoffset Path_Str
	call	Get_Environment_String
	push	es
	push	dx
	push	ds
	pop	es		; ES:BX -> Buffer
	pop	word ptr es:[Next_Path]
	pop	word ptr es:[Next_Path.2]
	pop	dx
IFDEF	DBCS
	jc	opmNoPath
ELSE	; DBCS
	jc	opmNoPath
ENDIF	; DBCS
NextPath:
	mov	di,bx		; ES:DI -> Buffer
	lds	si,es:[Next_Path]
	cmp	byte ptr [si],0
IFDEF	DBCS
	je	opmNoPath
ELSE	; DBCS
	je	opmNoPath
ENDIF	; DBCS
	cmp	byte ptr [si],09
IFDEF	DBCS
	je	opmNoPath
ELSE	; DBCS
	je	opmNoPath
ENDIF	; DBCS
	cmp	byte ptr [si],' '
IFDEF	DBCS
	je	opmNoPath
ELSE	; DBCS
	je	opmNoPath
ENDIF	; DBCS
	cld
CpLp7:
	lodsb
	cmp	al,'/'
	jne	NoPathSepFix3
	mov	al,'\'
NoPathSepFix3:
	stosb
IFDEF	DBCS
	JmpNotDbcR	NoDbc4
	cld
	lodsb
	stosb
	cmp	byte ptr [si],';'
	jne	@F
	inc	si
	jmp	short DirSl4
@@:
	cmp	byte ptr [si],0
	je	DirSl4
NoDbc4:
ENDIF	; DBCS
	cmp	al,';'
	je	EndPath
	or	al,al
	jnz	CpLp7
	dec	si		; Back up to NUL in path so next loop terminates
EndPath:
	mov	word ptr es:[Next_Path],si
	dec	di				; Point at NUL or ';'
	cmp	byte ptr es:[di-1],':'		; Just a drive letter?
	je	GotTrlSep4			; Yes, no path sep
	cmp	byte ptr es:[di-1],'\'          ; Already got trailing path sep?
	je	GotTrlSep4			; Yes
IFDEF	DBCS
DirSl4:
	mov	word ptr es:[Next_Path],si
ENDIF	; DBCS
	mov	al,'\'
	stosb
GotTrlSep4:
	push	es
	pop	ds
	mov	si,dx			; DS:SI -> input name
CpLp8:
	lodsb
	stosb
	or	al,al
	jnz	CpLp8
	xchg	dx,bx			; DS:DX -> name in buffer
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	short OFSkipGet4	; No
	mov	ax, 4300h		; Get file attributes
	int	21h			; Does the file exist?
	xchg	dx,bx
IFDEF	DBCS
	jc	NextPath
ELSE	; DBCS
	jc	NextPath
ENDIF	; DBCS
	xchg	dx,bx			; DS:DX -> name in buffer
OFSkipGet4:
	mov	ax, Flags
	and	ax, OF_READ+OF_WRITE+OF_READWRITE+OF_SHARE_COMPAT+OF_SHARE_EXCLUSIVE+OF_SHARE_DENY_WRITE+OF_SHARE_DENY_READ+OF_SHARE_DENY_NONE
	mov	ah, 3Dh 		; open
	int	21h			; go open that baby up.
	xchg	dx,bx
	jnc	short opmExit		; nc means success
IFDEF	DBCS
	jmp	NextPath
ELSE	; DBCS
	jmp	short NextPath
ENDIF	; DBCS

opmNoPath:
	push	es
	pop	ds

; In all of the above searching we didn't use open test for existance
; because if we are using Novell netware, opening a file causes Novell
; to execute its own path searching logic. We will now just try an OPEN.
; In non-Novell cases this will be a no-op because we will try opening
; something we have already tried, but in the NOVELL case this will get the
; NOVELL path searched for us.
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	opmExit 		; NO, carry set if jump
opmNoSrch:
	mov	bx,OFF_POpenStruc
	lea	di,[bx.opFile]
	mov	si,dx
	cld
CpLpF:
	lodsb
	stosb
	or	al,al
	jnz	CpLpF

	mov	ax, Flags
	and	ax, OF_READ+OF_WRITE+OF_READWRITE+OF_SHARE_COMPAT+OF_SHARE_EXCLUSIVE+OF_SHARE_DENY_WRITE+OF_SHARE_DENY_READ+OF_SHARE_DENY_NONE
	mov	ah, 3Dh 		; open
	int	21h			; Try it
					; Carry clear - NOVELL must have found it...
opmExit:
	jnc	OpmDone
	mov	ax,5900h
	int	21h
	mov	bx,OFF_POpenStruc
	mov	[bx.opXtra],ax
opmExitErr:
	mov	ax,0FFFFh
OpmDone:
cEnd

;** GetWindowsDirectory - Return WINDIR setting - DOS VERSION ONLY
;
; WORD FAR PASCAL GetWindowsDirectory(LPSTR,WORD);
;
cProc GetWindowsDirectory, <PASCAL,FAR,PUBLIC>, <ds,si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmD Buf
ParmW Count

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	si,dataoffset WinDir_Str
	call	Get_Environment_String
	mov	ax,0
	jc	GWDDone
	push	es
	pop	ds
	mov	si,dx
	les	di,Buf
	mov	cx,Count
	dec	cx
	jz	GWDDone 	; AX is still 0 if jump
	cld
GWDCp:
	lodsb
	or	al,al
	jz	GWDGot
	stosb
	loop	GWDCp
GWDGot:
	mov	byte ptr es:[di],0
	sub	di,OFF_Buf
	mov	ax,di
GWDDone:
cEnd

PUBLIC MyINT24Handler

;**	MyINT24Handler - Fail all INT 24s - Part of SetErrorMode - DOS VERSION ONLY
;
MyINT24Handler proc far
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	mov	al,3		; Fail
	iret

MyINT24Handler endp

;** SetErrorMode - DOS VERSION ONLY
;
; BOOL	 FAR PASCAL SetErrorMode(WORD);
;
cProc SetErrorMode, <PASCAL,FAR,PUBLIC>, <ds,si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW ErrFlg

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	test	ErrFlg,0001h
	jz	ErrOff
	mov	ax,word ptr [PrevInt24 + 2]
	or	ax,ax
	jnz	ErrDoneWasOn
	mov	ax,3524h
	int	21h
	mov	word ptr [PrevInt24 + 2],es
	mov	word ptr [PrevInt24],bx
	push	cs
	pop	ds
    assumes DS, NOTHING
IFDEF WINAPP
	mov	dx,scodeoffset MyINT24Handler
ELSE
	mov	dx,codeoffset MyINT24Handler
ENDIF
	mov	ax,2524h
	int	21h
	xor	ax,ax
	jmp	short ErrDone

ErrOff:
    assumes DS, DATA
	xor	ax,ax
	xchg	ax,word ptr [PrevInt24 + 2]
	or	ax,ax
	jz	ErrDone
	xor	dx,dx
	xchg	dx,word ptr [PrevInt24]
	mov	ds,ax
    assumes DS, NOTHING
	mov	ax,2524h
	int	21h
ErrDoneWasOn:
	mov	ax,0001h
ErrDone:
cEnd

;** _lopen - open a file - DOS VERSION ONLY
;
; int	      FAR PASCAL _lopen( LPSTR, int );
;
cProc _lopen, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmD  File
ParmW  Flags

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,Flags
	and	ax,OF_READ+OF_WRITE+OF_READWRITE+OF_SHARE_COMPAT+OF_SHARE_EXCLUSIVE+OF_SHARE_DENY_WRITE+OF_SHARE_DENY_READ+OF_SHARE_DENY_NONE
	mov	ah,3Dh
	push	ds
	lds	dx,File
	int	21h
	pop	ds
	jnc	OpDone
	mov	ax,0FFFFh
OpDone:
cEnd

;** _lcreate - create a file - DOS VERSION ONLY
;
; int	      FAR PASCAL _lcreat( LPSTR, int );
;
cProc _lcreate, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmD  File
ParmW  Flags

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	cx,Flags
	xor	ch,ch
	cmp	cl,2
	jbe	DoCrt
	mov	cl,6		; Hidden and system
DoCrt:
	mov	ax,3C00h
	push	ds
	lds	dx,File
	int	21h
	pop	ds
	jnc	CrtDone
	mov	ax,0FFFFh
CrtDone:
cEnd

;** _lread - Read a file - DOS VERSION ONLY
;
; WORD	      FAR PASCAL _lread( int, LPSTR, int );
;
;
cProc _lread, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW  Handle
ParmD  Buf
ParmW  Count

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	bx,Handle
	push	ds
	lds	dx,Buf
	mov	cx,Count
	mov	ax,3F00h
	int	21h
	pop	ds
	jnc	RdDone
	mov	ax,0FFFFh
RdDone:
cEnd

;** _lwrite - write a file - DOS VERSION ONLY
;
; WORD	      FAR PASCAL _lwrite( int, LPSTR, int );
;
cProc _lwrite, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW  Handle
ParmD  Buf
ParmW  Count

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	bx,Handle
	push	ds
	lds	dx,Buf
	mov	cx,Count
	mov	ax,4000h
	int	21h
	pop	ds
	jnc	WrDone
	mov	ax,0FFFFh
WrDone:
cEnd

;** _lclose - close a file - DOS VERSION ONLY
;
; int	      FAR PASCAL _lclose( int );
;
;
cProc _lclose, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW  Handle

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	bx,Handle
	mov	ax,3E00h
	int	21h
	jnc	ClsDn
	mov	ax,0FFFFh
ClsDn:
cEnd

;** _llseek - seek a file - DOS VERSION ONLY
;
; LONG	      FAR PASCAL _llseek( int, long, int );
;
;
cProc _llseek, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW  Handle
ParmD  Posit
ParmW  Method

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	bx,Handle
	mov	ax,Method
	mov	ah,42h
	mov	cx,SEG_Posit
	mov	dx,OFF_Posit
	int	21h
	jnc	SeekDn
	mov	ax,0FFFFh
	mov	dx,ax
SeekDn:
cEnd

;**  far memory manager guys - DOS VERSION ONLY
;
; HANDLE FAR PASCAL GlobalAlloc(WORD, DWORD);
; HANDLE FAR PASCAL GlobalFree(HANDLE);
; DWORD  FAR PASCAL GlobalCompact(DWORD);
;
cProc GlobalAlloc, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW wFlags
ParmD wSize

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,OFF_wSize
	mov	dx,SEG_wSize
	add	ax,15
	adc	dx,0
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	or	dx,dx
	jnz	AlloFail
	mov	bx,ax
	mov	ax,4800h
	int	21h
	jc	AlloFail
	test	wFlags,GMEM_ZEROINIT
	jz	AlloDone
	mov	es,ax
	mov	si,ax
	xor	ax,ax
ContinZr:
	xor	di,di
	mov	cx,8000h
	sub	bx,1000h
	jnc	next64k
	add	bx,1000h
	mov	cx,bx
	shl	cx,1
	shl	cx,1
	shl	cx,1		; *16 for bytes then /2 for words
	xor	bx,bx
next64k:
	cld
	rep	stosw
	or	bx,bx
	jz	ZrDn
	mov	ax,es
	add	ax,1000h
	mov	es,ax
	jmp	short ContinZr

ZrDn:
	mov	ax,si
	jmp	short AlloDone

AlloFail:
	xor	ax,ax
AlloDone:
cEnd

cProc GlobalFree, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW Handle

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	es,Handle
	mov	ax,4900h
	int	21h
	mov	ax,Handle
	jc	FreDn
	xor	ax,ax
FreDn:
cEnd

cProc GlobalCompact, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmD GSize

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,4800h
	mov	bx,0FFFFh
	int	21h
	mov	ax,bx
	xor	dx,dx
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
cEnd

;**  String routine guys - DOS VERSION ONLY
;
; LPSTR       FAR PASCAL lstrcpy( LPSTR, LPSTR );
; LPSTR       FAR PASCAL lstrcat( LPSTR, LPSTR );
;
cProc lstrcpy, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmD DstStrng
ParmD SrcStrng

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	cCall	strcpy,<DstStrng,SrcStrng>
cEnd

cProc lstrcat, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmD DstStrng
ParmD SrcStrng

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	cCall	strcat,<DstStrng,SrcStrng>
BadStr2:
cEnd

;**  LoadString dummy guy - DOS VERSION ONLY
;
; No messages are printed in the DOS part, so we don't need
; to load anything, just satisfy the extern and return OK
;
; int  FAR PASCAL LoadString(HANDLE, WORD, LPSTR, int);
;
cProc LoadString, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW	Handle
ParmW	MsgID
ParmD	BufPtr
ParmW	BufSz

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,1		; Something non-zero
cEnd

;**  wsprintf dummy guy - DOS VERSION ONLY
;
; No messages are printed in the DOS part, so we don't need
; to do anything, just satisfy the extern and return nothing
;
; int FAR cdecl wsprintf(LPSTR,LPSTR,...);
;
cProc wsprintf, <C,FAR,PUBLIC>, <si,di>

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	xor	ax,ax
cEnd

;**  MessageBox dummy guy - DOS VERSION ONLY
;
; No messages are printed in the DOS part, so we don't need
; to load anything, just satisfy the extern and return OK
;
; int  FAR PASCAL MessageBox(HWND, LPSTR, LPSTR, WORD);
;
cProc MessageBox, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW	HWnd
ParmD	MsgPtr
ParmD	TitlePtr
ParmW	Style

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,IDCANCEL
cEnd

;**  DialogBox dummy guy - DOS VERSION ONLY
;
; No messages are printed in the DOS part, so we don't need
; to load anything, just satisfy the extern and return OK
;
; int  FAR PASCAL DialogBox(HANDLE, LPSTR, HWND, FARPROC);
;
cProc DialogBox, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW	HInst
ParmD	Template
ParmW	HWnd
ParmD	WndProc

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,IDCANCEL
cEnd

;**  GetNumTasks dummy guy - DOS VERSION ONLY
;
; WORD	  FAR PASCAL GetNumTasks(void);
;
; In DOS mode always return 1 (spart)
;
cProc GetNumTasks, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
?PLM = 0	;   is a PLM option, but it doesn't change what ParmX macro does

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,1
cEnd

;**  Cursor dummy guys - DOS VERSION ONLY
;
; int	  FAR PASCAL ShowCursor(BOOL);
; HCURSOR FAR PASCAL SetCursor(HCURSOR);

cProc ShowCursor, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW CursOn

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	xor	ax,ax
cEnd

cProc SetCursor, <PASCAL,FAR,PUBLIC>, <si,di>

?PLM = 1	; Bloody damn CMACROS has no way to spec this on cproc, there
		;   is a PLM option, but it doesn't change what ParmX macro does
ParmW CursH

?PLM = 0

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	xor	ax,ax
cEnd

ENDIF	; IFNDEF WINAPP

;**	CheckW386 - See if under WIN386
;
;  ENTRY:
;	None
;  EXIT:
;	AX = 0 if not under WIN386
;	AX = 1 if under WIN386
;  USES:
;	Standard 'C'
;
cProc CheckW386, <PUBLIC>, <si,di>

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,1600h
	int	2fh
	or	al,al
	jnz	Win386Err
	xor	ax,ax
	jmp	short OkDOS
Win386Err:
	mov	ax,1
OkDOS:
cEnd

;** ChangePageFileInfo - Tell the pagefile device that we have changed things
;
; void	ChangePageFileInfo(void);
;
cProc ChangePageFileInfo, <PUBLIC>, <si,di>

LocalD	PageFileCall

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,1600h
	int	2fh
	test	al,7Fh
	jnz	Contin2
	jmp	BadW3862	; No WIN386 at all

Contin2:
	cmp	al,1
	je	BadW3862
	cmp	al,-1
	je	BadW3862
	xchg	ah,al
	cmp	ax,030Ah	; >= 3.10?
	jb	BadW3862	; No
    ;
    ; Make sure we are running in the SYS VM
    ;
	xor	bx,bx
	mov	ax,1683h
	int	2fh
	cmp	bx,1		; SYS VM?
	jne	BadW3862	; No
	xor	di,di
	mov	es,di
	mov	bx,0021h	; PageFile device ID
	mov	ax,1684h	; Get device API entry point
	int	2Fh
	mov	ax,es
	or	ax,di
	jz	BadW3862
	mov	SEG_PageFileCall,es
	mov	OFF_PageFileCall,di
	mov	ax,0002
	call	PageFileCall
BadW3862:
cEnd

;** GetPageFileCurTmpSz - Get current size of tmp page file
;
;extern unsigned long near   GetPageFileCurTmpSz(void);
;
cProc GetPageFileCurTmpSz, <PUBLIC>, <si,di>

LocalD	PageFileCall

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,1600h
	int	2fh
	test	al,7Fh
	jnz	Contin3
BadW3863:			; No WIN386 at all
	xor	ax,ax
	xor	dx,dx
	jmp	GPFTSzDone

Contin3:
	cmp	al,1
	je	BadW3863
	cmp	al,-1
	je	BadW3863
	xchg	ah,al
	cmp	ax,030Ah	; >= 3.10?
	jb	BadW3863	; No
    ;
    ; Make sure we are running in the SYS VM
    ;
	xor	bx,bx
	mov	ax,1683h
	int	2fh
	cmp	bx,1		; SYS VM?
	jne	BadW3863	; No
	xor	di,di
	mov	es,di
	mov	bx,0021h	; PageFile device ID
	mov	ax,1684h	; Get device API entry point
	int	2Fh
	mov	ax,es
	or	ax,di
	jz	BadW3863
	mov	SEG_PageFileCall,es
	mov	OFF_PageFileCall,di
	mov	ax,0003
	call	PageFileCall
GPFTSzDone:
cEnd

;** GetPageFileInfo - Get info on "in use" via call to PageFile VxD
;
; BOOL GetPageFileInfo(unsigned char far *,unsigned char far *,ULONG far *,
;		       ULONG far *,BOOL far *,BOOL far *,BOOL far *,
;		       BOOL far *,BOOL far *);
;
;   Returns TRUE if OK (may not have set any info)
;   Returns FALSE if trouble (bad or invalid WIN386 setup)
;
; SpartNm set to SPART.PAR name in use PermMaxSz is size if W386IsPerm
; TmpNmPtr set to temp file name TmpMaxSz is max size if W386IsTmp
; W386NoPg true if paging off
; W386PermFast true if fastdisk is in use for permanent paging
; PermCorrupt true if a corrupt permanent swap was detected at PageFile init
;
cProc GetPageFileInfo, <PUBLIC>, <ds,si,di>

ParmD SpartNmPtr
ParmD TmpNmPtr
ParmD TmpMaxSzPtr
ParmD PermMaxSzPtr
ParmD PermCorruptPtr
ParmD W386IsPermPtr
ParmD W386PermFastPtr
ParmD W386IsTmpPtr
ParmD W386NoPgPtr

LocalD	PageFileCall
LocalV	FileBuf1,128
LocalV	FileBuf2,128

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,1600h
	int	2fh
	test	al,7Fh
	jnz	Contin
	jmp	DnOK		; No WIN386 at all

BadW386J:
	jmp	BadW386

Contin:
	cmp	al,1
	je	BadW386J
	cmp	al,-1
	je	BadW386J
	xchg	ah,al
	cmp	ax,030Ah	; >= 3.10?
	jb	BadW386J	; No
    ;
    ; Make sure we are running in the SYS VM
    ;
	xor	bx,bx
	mov	ax,1683h
	int	2fh
	cmp	bx,1		; SYS VM?
	jne	BadW386J	; No
	xor	di,di
	mov	es,di
	mov	bx,0021h		; PageFile device ID
	mov	ax,1684h		; Get device API entry point
	int	2Fh
	mov	ax,es
	or	ax,di
	jz	BadW386
	mov	SEG_PageFileCall,es
	mov	OFF_PageFileCall,di
	push	ss
	pop	ds
    assumes DS, NOTHING
	lea	di,FileBuf1
	lea	si,FileBuf2
	mov	ax,0001
	call	PageFileCall
	jc	BadW386
	test	ax,8000h		; Corrupt swap file?
	jz	NotCorrpt		; No
	les	bx,PermCorruptPtr
	inc	word ptr es:[bx]
NotCorrpt:
	les	bx,W386NoPgPtr
	push	es
	and	ax,0000000000000011B
	or	ax,ax
	jz	SetFlgDn
	add	sp,2			; Discard saved ES
	les	bx,W386IsTmpPtr
	push	es
	les	di,TmpNmPtr
	push	es
	les	dx,TmpMaxSzPtr
	dec	ax
	jz	CpySetFlgDn
	add	sp,4			; Discard two saved ESs
	cmp	ax,3-1
	jne	NoPrmFst
	les	bx,W386PermFastPtr
	inc	word ptr es:[bx]
NoPrmFst:
	lea	si,FileBuf1
	les	bx,W386IsPermPtr
	push	es
	les	di,SpartNmPtr
	push	es
	les	dx,PermMaxSzPtr
CpySetFlgDn:
	xchg	bx,dx
	mov	word ptr es:[bx],cx
	db	066h,0C1h,0E9h,010h	; SHR ECX,16
	mov	word ptr es:[bx.2],cx
	xchg	bx,dx
	pop	es
	mov	cx,128/2
	cld
	rep	movsw
SetFlgDn:
	pop	es
	inc	word ptr es:[bx]
	jmp	short DnOK

BadW386:
	xor	ax,ax
	jmp	short GPFIDone

DnOK:
	mov	ax,1
GPFIDone:
cEnd

;** SetMaxMMGRBytes - Set Max size of partition file needed by WIN386 MMGR
;
;  ENTRY:
;	NONE
;  EXIT:
;	DX:AX = #bytes required for MMGR in partition file
;	      = 0 if no memory or error
;  USES:
;	Standard 'C'
;
cProc SetMaxMMGRBytes, <PUBLIC>, <si,di>

LocalV	DPMIDBuf,0030h

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	test	word ptr [_WinFlags],WF_PMODE
	jnz	@F
	jmp	MemErr
@@:	test	word ptr [_WinFlags],WF_STANDARD
	jz	MemEnh
IFDEF WINAPP
	cCall	GetFreeSpace,<0>
	add	ax,6800h			; 16800h = 90K
	adc	dx,1
	add	ax,1023
	adc	dx,0
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1				; Size in K (/ 2^10)
	or	dx,dx
	jz	DoMng
	xor	ax,ax				; too big
	dec	ax
ELSE
	push	ss
	pop	es
	lea	di,DPMIDBuf
	mov	ax,0500h
	int	31h
	jnc	GotD
	jmp	MemErr

GotD:
    ;
    ; DOSX only fills in two fields in the DPMI mem structure:
    ;
    ;	Largest available free block in bytes
    ;
    ;	Number of free pages
    ;
    ; This is not what we want, we want "total mem", so we have to party
    ;	around and do wierd stuff. We will add DPMI free to KERNEL free,
    ;	add a fudge factor of 90K (approx size for system), then call
    ;	MungeMem to convert it times page overcommit.
    ;
	xor	ax,ax
	dec	ax
	mov	cx,word ptr es:[di+14h] 	; Free Phys pages
	mov	dx,word ptr es:[di+14h+2]
	or	dx,dx
	jnz	DoMng				; WOW, lots
	xor	dx,dx
	shl	cx,1				; Pages to K (* 4)
	rcl	dx,1
	shl	cx,1
	rcl	dx,1
	or	dx,dx
	jnz	DoMng				; WOW, lots
	mov	ax,cx
ENDIF
DoMng:
	cCall	MungeMem,<ax>
	jmp	short MemDone

MemEnh:
	test	word ptr [_WinFlags],WF_ENHANCED
	jz	MemErr
	push	ss
	pop	es
	lea	di,DPMIDBuf
	mov	ax,0500h
	int	31h
	jc	MemErr
	mov	ax,word ptr es:[di+0Ch] 	; Lin addr space size in pages
	mov	dx,word ptr es:[di+0Ch+2]
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1				; size in K (* 2^2)
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1				; Size in bytes (* 2^10)
	jmp	short MemDone

MemErr:
	xor	ax,ax
	xor	dx,dx
MemDone:
cEnd

;**	GetVolumeLabel - Get volume label of drive
;
; extern void near	      GetVolumeLabel(int,char far *);
;
;  ENTRY:
;	Number of drive (A=0)
;	pointer to buffer to fill in with name of form:
;		"[vol label]",0
;  EXIT:
;	None
;
;  USES:
;	Standard 'C'
;
cProc GetVolumeLabel, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD BufPtr

LocalD SvDTA
LocalV MyDTA,46
LocalV SrchNm,8

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,2F00h
	int	21h
	mov	SEG_SvDTA,es
	mov	OFF_SvDTA,bx
	push	ss
	pop	ds
    assumes DS, NOTHING
	lea	si,MyDTA
	mov	dx,si
	mov	ax,1A00h
	int	21h
	push	ss
	pop	es
	lea	di,SrchNm
	mov	dx,di
	mov	ax,DrvNum
	add	al,'A'
	mov	ah,':'
	mov	word ptr [di],ax
	mov	word ptr [di+2],"*\"
	mov	word ptr [di+4],"*."
	mov	word ptr [di+6],0
	mov	ax,4E00h
	mov	cx,0008h		; Volume label
	int	21h
	les	di,BufPtr
	jc	NoVol
	lea	si,[si+21+1+2+2+2+2]
	mov	al,'['
	cld
	stosb
	mov	bx,di
NxtChr:
	lodsb
	or	al,al
	jz	EndVol
	cmp	al,'.'
	je	NxtChr
	stosb
	cmp	al,' '
	je	NxtChr
	mov	bx,di
	jmp	short NxtChr

EndVol:
	mov	di,bx
	mov	al,']'
	stosb
NoVol:
	xor	al,al
	cld
	stosb
	lds	dx,SvDTA
	mov	ax,1A00h
	int	21h
cEnd

IFNDEF WINAPP

;-----------------------------------------------------------------------;
;									;
; BOOL Dos4IsRemote(int);						;
;									;
; ENTRY:  Word, iPDrive: must be of the form ( logical volume A = 0 )	;
;		Physical Drive Spec.			      B = 1	;
;							      C = 2	;
;							      ect.	;
; EXIT: BOOL  returned in AX True  = Remote				;
;			     False = Local				;
;									;
; DESTROYS: AX. (preserves all registers except AX for return value)	;
;									;
;  Wed 27-Sep-1989 20:08:18  -by-  David N. Weise  [davidw]		;
; Stole this from setup, made it smaller.				;
;									;
; AUTHOR: MC								;
;-----------------------------------------------------------------------;

cProc	Dos4IsRemote,<NEAR,PUBLIC.ATOMIC,NODATA>, <si,di,ds,es>

	ParmW	iPDrive 		; Int Physical drive spec 0 - 25
	localV	local_name,16		; Buffer to hold redirected local name.
	localV	net_name,128		; Buffer to hold remote device name.
					; redirected local device names.
cBegin

; We have to use DOS call int 21h/5f02h because DOS call int 21h/4409h
; is not reliable under DOS versions 4.00 and 4.01. (IBM fuck-up).

        xor     cx,cx
	mov	ax,ss			; Load segs for stack vars.
        mov     es,ax
        mov     ds,ax

next_entry:
        mov     bx,cx                 ; CX = redirection list index.
        lea     si,local_name         ; ds:si = local_name
        lea     di,net_name           ; es:di = net_name
        push    cx                    ; save CX
	mov	ax,5F02h	      ; func 5f/02 Get redirection list.
	int	21h
        pop     cx                    ; restore CX
	mov	ax,0		      ; don't change flags
	jc	IsRemoteDone	      ; error, not supported or end of list.

        cmp     bl,04h                ; Is redirected device a drive ?
        jne     not_a_drive           ; If not, we don't care !

	mov	al,ds:[si]	      ; Grab volume name.
        sub     al,41h                ; Convert to volume number A=0 ect.
	cmp	ax,iPDrive
	jz	remote_found

not_a_drive:
        inc     cx                    ; CX = redirection list index.
        jmp     short next_entry

remote_found:
        mov     ax,1                  ; Indicate Volume is remote !

IsRemoteDone:
cEnd

ENDIF

;**	FreeStackerSel
;
;   Frees the Stacker selector...
;
;
cProc	FreeStackerSel, <FAR, PUBLIC>
cBegin

    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
IFDEF WINAPP
    mov     ax, word ptr _SlackerPointer[2]
    or	    ax, ax
    jz	    @F
    cCall   FreeSelector, <ax>
ENDIF
    sub     ax, ax
    mov     word ptr _SlackerPointer[0], ax
    mov     word ptr _SlackerPointer[2], ax
@@:
cEnd

;**	IsSquished	- determine if this is a squish drive
;
;   ENTRY:
;	drvnum == 0 based drive number
;
;   EXIT:
;	AX nonzero IFF squished drive
;
;   USES:
;	Standard C
;
;   NOTE:
;	Stolen from Bimbo.
;

cProc	IsSquished, <NEAR, PUBLIC>, <si, di>

    parmW   drvnum

cBegin

IFDEF WINAPP
    .386
    cCall   AllocSelector, <ds>
    or	    ax, ax
    jz	    IsSq_exit
    mov     si, ax

    xor     edx, edx
    dec     dx
    cCall   SetSelectorLimit, <si, edx>

    mov     word ptr DPMICeax, 3200h		; Get DPB
    mov     dx, drvnum
    inc     dx					; 1 based drive number
    mov     word ptr DPMICedx, dx
    xor     ax, ax
    mov     DPMICss, ax
    mov     DPMICsp, ax
    mov     bx, 21h
    mov     ax, 0300h
    lea     di, DPMICstruc
    push    ds
    pop     es
    int     31h
    mov     ax, 0
    jc	    IsSq_exit2				; int 31 failed
    cmp     byte ptr DPMICeax, 0
    jnz     IsSq_exit2				; dos call returned non0

    movzx   edx, DPMICds
    shl     edx, 4
    cCall   SetSelectorBase, <si, edx>
    mov     es, si
    mov     bx, word ptr DPMICebx

    movzx   edx, word ptr es:[bx+21]
    shl     edx, 4
    push    word ptr es:[bx+19]
    cCall   SetSelectorBase, <si, edx>
    mov     es, si
    pop     bx

ELSE

    push    ds

    mov     ax, 3200h
    mov     dx, drvnum
    inc     dx
    int     21h
    jc	    IsSq_exit

    les     bx, dword ptr ds:[bx+19]

    pop     ds

ENDIF

    xor     ax, ax

    cmp     word ptr es:[bx].sdevname[1], 'QS'
    jnz     IsSq_exit2
    cmp     word ptr es:[bx].sdevname[3], 'IU'
    jnz     IsSq_exit2
    cmp     word ptr es:[bx].sdevname[5], 'HS'
    jnz     IsSq_exit2
    cmp     byte ptr es:[bx].sdevname[7], '+'
    jnz     IsSq_exit2

    inc     ax

IsSq_exit2:
IFDEF WINAPP
    push    ax
    cCall   FreeSelector, <si>
    pop     ax
ENDIF

IsSq_exit:

cEnd

;**	StackerLoaded	- determine if stacker is loaded
;
;   ENTRY:
;
;   EXIT: AX = Stacker version * 100 or 0 if not installed
;
;   USES: Standard C
;
;   NOTE: This code comes from Stac Tech Support, and its really gruesome
;
cProc	StackerLoaded, <NEAR, PUBLIC>, <si, di>

IFDEF WINAPP
    localD  lp25buf
ELSE
    localV  int25buf, 1024
ENDIF

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
IFDEF WINAPP
    .386
    mov     ax, 1024
    cwd
    cCall   GlobalDOSAlloc, <dx, ax>
    or	    ax, ax
    jz	    sl_exit2
    mov     word ptr lp25buf[0], 0
    mov     word ptr lp25buf[2], ax
    les     bx, lp25buf
    mov     DPMICes, dx 			; es=ds=real mode buffer
    mov     DPMICds, dx
    mov     DPMICss, bx 			; SS:SP = 0
    mov     DPMICsp, bx
    mov     word ptr DPMICeax, 0CDCDh		; inv drive number
    mov     word ptr DPMICecx, 1		; one sector
    mov     word ptr DPMICedx, 0		; first sector
    mov     word ptr DPMICebx, 0		; buffer offset 0
    mov     word ptr DPMICebp, 0		; fix supposed dos3 bug
    mov     es:[bx], bx 			; set return value
    push    ds
    pop     es
    lea     di, DPMICstruc			; set up for real interrupt
    mov     ax, 0300h
    mov     bx, 0025h
    xor     cx, cx
    int     31h 				; party on!
    jc	    sl_exit

    les     bx, lp25buf 			; ES:BX = buffer
    .286
ELSE

    push    ds
    assumes DS,NOTHING
    mov     ax, ss
    mov     es, ax
    mov     ds, ax
    lea     bx, int25buf

    mov     ax, 0CDCDh		; inv drive number ICK ICK ICK
    mov     cx, 1		; read boot sector of inv drive
    xor     dx, dx
    mov     [bx], dx		; zero "return" value
    push    bp			; ES:BP to fix DOS 3 bug
    mov     bp, bx
    int     25h 		; do the sucker
    pop     cx			; clear flags
    pop     bp			; restore BP
    jnc     sl_exit
    lea     bx, int25buf
    assumes DS,DATA
    pop     ds
ENDIF
    xor     ax, ax		; 0 == no hacker

    cmp     word ptr es:[bx], 0CDCDh	    ; did stacker hack?
    jnz     sl_exit
    cmp     word ptr es:[bx+2], 1
    jnz     sl_exit

IFDEF WINAPP
    .386
    push    es
    push    bx

    xor     ax, ax
    cCall   AllocSelector, <ss> 	    ; get a selector
    or	    ax, ax
    jz	    sl_exit4

    mov     si, ax

    xor     edx, edx
    dec     dx
    cCall   SetSelectorLimit, <si, edx>     ; set limit to 64K

    pop     bx
    pop     es
    movzx   edx, word ptr es:[bx+6]	    ; pick up seg:offset
    mov     di, es:[bx+4]
    shl     edx, 4			    ; conv seg to lin base
    cCall   SetSelectorBase, <si, edx>	    ; set it
    mov     es, si			    ; load sel, ES:DI => Stacker
    .286
ELSE
    les     di, dword ptr es:[bx+4]	    ; *stacker
ENDIF

    cmp     word ptr es:[di], 0A55Ah
    jnz     sl_exit3

    mov     word ptr _SlackerPointer[0], di
    mov     word ptr _SlackerPointer[2], es

    mov     ax, es:[di+2]		    ; version number of stacker
    jmp     short sl_exit

IFDEF WINAPP
sl_exit4:
    pop     bx				    ; clear saved ES:BX off...
    pop     bx				    ; ax known to be 0
    jmp     short sl_exit
ENDIF

sl_exit3:
IFDEF WINAPP
    cCall   FreeSelector, <es>
ENDIF
    sub     ax, ax			    ; make sure we return 0

sl_exit:
IFDEF WINAPP
    push    ax
    mov     ax, word ptr lp25Buf[2]
    cCall   GlobalDOSFree, <ax>
    pop     ax

sl_exit2:
ENDIF
cEnd

;**	IsStackerDrive	-   Determines if a drive is a slacker drive
;
;   ENTRY:
;	iDrive = 0 based drive index
;
;   EXIT:
;	AX nonzero IFF stacker drive
;
UNIT_OFFS   equ     3Eh

cProc	IsStackerDrive, <NEAR,PUBLIC>, <si, di>

    parmW   iDrive

cBegin

    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING

    cmp     word ptr _SlackerPointer[2], 0
    jnz     isd_foundslacker

    call    StackerLoaded
    xor     ax, ax
    cmp     ax, word ptr _SlackerPointer[2]
    jz	    isd_exit

isd_foundslacker:
    mov     ax, 3000h
    int     21h
    cmp     ax, 1F03h				; is Compaq 3.31
    mov     ax, 4408h
    jnz     chkDrive
    mov     ax, 440Eh
chkDrive:
    mov     bx, iDrive
    inc     bx
    les     di, _SlackerPointer 		; point to slacker
    mov     byte ptr es:UNIT_OFFS[di], 0FFh	; clear the unit
    int     21h 				; make the ioctl call
    les     di, _SlackerPointer
    mov     bl, byte ptr es:UNIT_OFFS[di]	; get the unit number

    xor     ax, ax				; clear AX
    cmp     bl, 0FFh				; carry iff unit changed
    adc     al, 0
isd_exit:
cEnd

;**	IsPartDrv - See if the indicated drive is suitable for partition
;			consideration
;
;  ENTRY:
;	Number of drive (A=0)
;	Flag != 0 if PERM part chk, == 0 for TEMP Part chk
;	    TEMP allows NET drives, PERM does not.
;
;  EXIT:
;	AX = 1 if drive is worthy of consideration
;	else AX = 0
;
;  USES:
;	Standard 'C'
;
cProc IsPartDrv, <PUBLIC>, <si,di>

ParmW DrvNum
ParmW PermChk

LocalW CurDrv
LocalW DrvStat
LocalW PartySEL
LocalW GlobalDOSSEL
LocalW GlobalDOSSEG
LocalV DirBuf, 64

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	xor	ax,ax
	mov	PartySEL,ax
	mov	GlobalDOSSEL,ax
	mov	GlobalDOSSEG,ax
IFDEF WINAPP
	cCall	GetDriveType,<DrvNum>

	mov	DrvStat,ax
	cmp	ax,0001
	jbe	BadDrvJ 	; Drive is not valid
ELSE
	mov	ah,19H
	int	21H
	mov	CurDrv,ax
    ;
    ; Check if drive is valid
    ;
	mov	dx,DrvNum
	mov	ah,0EH
	int	21H
	mov	ah,19H
	int	21H
	xor	ah,ah
	cmp	ax,DrvNum
	jnz	BadDrvJ 	; Drive is not even valid
ENDIF

    ;
    ; Check if drive is Network (only if PERM check, NET OK for TEMP)
    ;
IFDEF WINAPP
	cmp	DrvStat,DRIVE_REMOTE
	jne	CheckRem	; Drive isn't Network
ELSE
    ;
    ; There are bugs in DOS call 4409h on DOS versions 4.00/01 on both
    ; LANMAN 2.00 and IBM PCLP networks. DOS call 4409h will often HANG.
    ;
	cmp	[_MYosversion],0400h
	jb	no_4
	cmp	[_MYosversion],0401h
	ja	no_4

	cCall	Dos4IsRemote,<DrvNum>

	or	ax,ax
	jmp	short well_is_it

CheckRemJ:
	jmp	CheckRem

no_4:
	mov	ax,4409H
	mov	bx,DrvNum
	inc	bl		; A=1 for this call
	int	21H
	jc	CheckRemJ
	test	dx,1000H
well_is_it:
	jz	CheckRem	; Drive isn't Network
ENDIF
    ;
    ; Drive is net, if TEMP, skip over remove and RAMDRIVE check
    ;
	cmp	PermChk,0	; PERM Check?
	jne	BadDrvJ 	; Yes, NET drive bad for PERM check
    ;
    ; Net drive ok for TEMP.
    ;
    ; Special check, some net drives are "READ ONLY". We want to exclude
    ;	those drives from consideration as TEMP drives. We will do this
    ;	by attempting to create a file in the root directory of the
    ;	drive using CreateUnique. If this fails, FOR ANY REASON, we
    ;	will exclude the drive.
    ;
    ; CDROM drives are USUALLY net drives, do this check first.
    ;
	mov	ax,1500h	; first test for presence of MSCDEX
	xor	bx,bx
	int	2fh
	or	bx,bx		; MSCDEX is not there if BX is still zero
	jz	ChkTmpCrt
	mov	ax, 150Bh	; MSCDEX driver check API
	mov	cx, DrvNum	; ...cx is drive index
	int	2fh		; will return AX!=0 iff drive is CDROM
	or	ax,ax
	jz	ChkTmpCrt
    ; Drive is CDROM
	mov	bx,dataOffset _CDROMDriveArray
	add	bx,DrvNum
	mov	byte ptr [bx],1
BadDrvJ:
	jmp	BadDrv

ChkTmpCrt:
	mov	si,dataoffset CrtTmpBuf
	mov	ax,DrvNum
	add	al,'A'
	mov	byte ptr [si],al
    ;
    ; We would LIKE to use Create Unique (AH = 5Ah) DOS call here, but
    ;	we can't. Networks/DOS have bugs which make this call hang.
    ;	Sigh......
    ;
    ; We will just use a fixed name which we seed off the time and
    ;	pray that we don't conflict with somebody else......
    ;
	xor	di,di
SeedAgain:
	mov	ax,2C00h
	int	21h
	mov	al,dh		; Seconds value
	and	al,0Fh
	cmp	al,0Ah
	jae	HexDig
	add	al,'0'
	jmp	short SetDig

HexDig:
	add	al,'A' - 0Ah
SetDig:
	mov	[CrtTmpSeed],al
	mov	ax,3C00h
	mov	dx,si
	xor	cx,cx
	int	21h
	jnc	TmpCrOk
	inc	di
	cmp	di,1
	je	SeedAgain
    ; Couldn't create, exclude drive
	mov	bx,dataOffset _RONetDriveArray
	add	bx,DrvNum
	mov	byte ptr [bx],1
	jmp	BadDrv

TmpCrOk:
	mov	bx,ax
	mov	ax,3E00h	; Close the file
	int	21h
	mov	dx,si
	mov	ax,4100h	; Delete the file
	int	21h
	mov	ax,0001 	; Set OK ret
	jmp	Done		; NET drive OK, is writable, done

    ;
    ; Check if drive is non-removeable
    ;
CheckRem:
IFDEF WINAPP
	cmp	DrvStat,DRIVE_REMOVABLE
	jne	DrvNonRem
ELSE
	mov	ax,4408H
	mov	bx,DrvNum
	inc	bl		; A=1 for this call
	int	21H
	jc	DrvNonRem
	cmp	ax,1
	je	DrvNonRem
ENDIF
    ; Drive is removeable
	mov	bx,dataOffset _RemoveDriveArray
	add	bx,DrvNum
	mov	byte ptr [bx],1
	jmp	BadDrv

DrvNonRem:
    ;
    ; Hit the drive to make sure its really there...
    ;
	mov	ah, 47h
	mov	dl, byte ptr DrvNum
	inc	dl		; 0=def, 1=a, 2=b, etc
	lea	si, DirBuf	; try to get the current dir
	push	ds
	push	ss
	pop	ds
	int	21h		; call dos
	pop	ds
	jnc	@F		; if error, bad drive...
BadDrvJJ:
	jmp	BadDrv
@@:

	cCall	IsStackerDrive, <DrvNum>
	or	ax, ax
	jnz	BadDrvJJ

	cCall	IsSquished, <DrvNum>
	or	ax, ax
	jnz	BadDrvJJ

    ;
    ; Check if drive is RAMDRIVE. We do this by checking the number
    ; of FATs (in the boot sector). RAMDrives typically have only
    ; one FAT instead of the normal 2.
    ;
	mov	ax, DrvNum	; Drive number (0 based)
	xor	dx, dx		; Read Sector 0
	mov	di, dx
	mov	cx, 1		; Read 1 Sector
	mov	bx, dataoffset SecBuf
	call	DoINT25
	jc	Checkmscdex
	mov	bx, dataoffset SecBuf
	cmp	byte ptr [bx+21], 0f8h	; Fixed disk?
	jne	Checkmscdex		; No, isn't RAMDRIVE
	cmp	byte ptr [bx+16], 1	; How many FAT tables?
	ja	Checkmscdex		; > 1, assume OK
    ; <= 1, assume it's a RAM drive
	mov	bx,dataOffset _RAMDriveArray
	add	bx,DrvNum
	mov	byte ptr [bx],1
	jmp	BadDrv

    ;
    ; Check if drive is CDROM. This check is somewhat redundant as
    ; CDROM drives usually show up first as NET drives. We would
    ; rather do this check too much than not enough though. This
    ; allows us to possibly work on CDROM drives which do not use
    ; the Microsoft CDROM extensions.
    ;
Checkmscdex:
	mov	ax,1500h	; first test for presence of MSCDEX
	xor	bx,bx
	int	2fh
	or	bx,bx		; MSCDEX is not there if BX is still zero
	jz	ChkAss
	mov	ax, 150Bh	; MSCDEX driver check API
	mov	cx, DrvNum	; ...cx is drive index
	int	2fh		; will return AX!=0 iff drive is CDROM
	or	ax,ax
	jz	ChkAss		; Drive isnt CDROM
	mov	bx,dataOffset _CDROMDriveArray
	add	bx,DrvNum
	mov	byte ptr [bx],1
	jmp	BadDrv

    ;
    ; Check if drive is ASSIGNed. We use the ASSIGN INT 2Fh for this.
    ;
ChkAss:
IFDEF WINAPP
    ;
    ; This INT 2Fh returns a SEGMENT pointer so we have to do the call
    ;	via DPMI in protected mode and API translate it ourselves.
    ;
	cCall	AllocSelector,<ds>
	or	ax,ax
	jnz	SetPSel
	jmp	ChkSubstJn

SetPSel:
	mov	PartySEL,ax
    ;
    ; Allocate the GlobalDOS area we need for the JOIN SUBST check while
    ;	we're at it.
    ;
	mov	ax,SUBJNSZ
	xor	dx,dx
	regptr	SzGDA,dx,ax
	cCall	GlobalDOSAlloc,<SzGDA>
	mov	cx,ax
	or	cx,dx
	jz	NoGlob
	mov	GlobalDOSSEL,ax
	mov	GlobalDOSSEG,dx
NoGlob:
	xor	dx,dx
	xor	ax,ax
	dec	ax
	regptr	NewLimit,dx,ax
	cCall	SetSelectorLimit,<PartySEL,NewLimit>
	mov	[DPMICss],0
	mov	[DPMICsp],0
	mov	word ptr [DPMICeax],0601h
	xor	cx,cx
	push	ds
	pop	es
	mov	di,dataoffset DPMICStruc
	mov	bx,002Fh
	mov	ax,0300h
	int	31h
	jc	ChkSubstJn
	cmp	byte ptr [DPMICeax],0ffh;ASSIGN installed?
	jne	ChkSubstJn		; -no, jump.
	xor	dx,dx
	mov	ax,[DPMICes]
	shl	ax,1			; SEG to linear adress
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	regptr	NewBase,dx,ax
	cCall	SetSelectorBase,<PartySEL,NewBase>
	mov	es,PartySEL
ELSE
        mov     ax,0601h                ;Get ASSIGN state and Segment.
        int     2fh
        cmp     al,0ffh                 ;ASSIGN installed?
	jne	ChkSubstJn		; -no, jump.
                                        ; -yes: ES:103h -> ASSIGN drive map.
ENDIF
	mov	bx, DrvNum
	mov	al,es:[bx].103h 	;AL = mapped drive # (1-26).
	dec	al			;drive A = 0
        cmp     bl,al                   ;Drive ASSIGN'd?
	je	ChkSubstJn		; -No
    ; Drive is assigned
	mov	bx,dataOffset _AssignDriveArray
	add	bx,DrvNum
	mov	byte ptr [bx],1
	jmp	BadDrv

    ;
    ; Check if drive is JOINed or SUBSTed. We do this by making the
    ;	undoced NAMETRANS DOS call. We simply ask for the CANNONICAL
    ;	mapping of the root directory of the drive. If the drive letter
    ;	gets changed, it indicates that the drive is either a JOIN or
    ;	a SUBST.
    ;
ChkSubstJn:
	mov	ax, DrvNum
	add	al, 'A'
	mov	[SrcNm],al
	mov	[DstNm],al
	mov	word ptr [SrcNm + 1],"\:"
	mov	word ptr [DstNm + 1],"\:"
	mov	byte ptr [SrcNm + 3],0
	mov	byte ptr [DstNm + 3],0
IFDEF WINAPP
    ;
    ; We should not rely on DPMI mapping this INT 21h call correctly since
    ;	it isn't used by many applications, and isn't documented. We will
    ;	map the call ourselves in protected mode.
    ;
	mov	ax,0001
	cmp	GlobalDOSSEL,0
	je	Done
	mov	es,GlobalDOSSEL
	xor	di,di
	mov	si,dataoffset SubJnPacket
	mov	cx,SUBJNSZ
	cld
	rep	movsb
	mov	ax,GlobalDOSSEG
	mov	[DPMICds],ax
	mov	[DPMICes],ax
	mov	[DPMICss],0
	mov	[DPMICsp],0
	mov	word ptr [DPMICeax],6000h
	mov	word ptr [DPMICesi],dataoffset SrcNm - dataoffset SubJnPacket
	mov	word ptr [DPMICedi],dataoffset DstNm - dataoffset SubJnPacket
	xor	cx,cx
	push	ds
	pop	es
	mov	di,dataoffset DPMICStruc
	mov	bx,0021h
	mov	ax,0300h
	int	31h
	mov	ax,0001
	jc	Done
	test	[DPMICflags],0001H	; Carry set?
	jnz	Done			; Yes
	mov	es,GlobalDOSSEL
	mov	bx,dataoffset DstNm - dataoffset SubJnPacket
ELSE
	mov	si,dataoffset SrcNm
	mov	di,dataoffset DstNm
	push	ds
	pop	es
	mov	ax,6000h
	int	21h
	mov	ax,0001
	jc	Done
	mov	bx,dataoffset DstNm
ENDIF
	mov	al,[SrcNm]
	mov	bl,byte ptr es:[bx]
	cmp	al,bl
	mov	ax,0001
	je	Done
	mov	bx,dataOffset _SbstJnDriveArray
	add	bx,DrvNum
	mov	byte ptr [bx],1
BadDrv:
	xor	ax,ax
Done:
	push	ax
IFDEF WINAPP
    ;
    ; Free up the PartySEL and GlobalDOS area we allocated for the ASSIGN,
    ;	SUBST/JOIN checks.
    ;
	xor	ax,ax
	mov	es,ax
	xchg	ax,PartySEL
	or	ax,ax
	jz	NoFrSel
	cCall	FreeSelector,<ax>
NoFrSel:
	xor	ax,ax
	mov	GlobalDosSEG,ax
	xchg	ax,GlobalDosSEL
	or	ax,ax
	jz	NoFrSel2
	cCall	GlobalDOSFree,<ax>
NoFrSel2:
ELSE
    ;
    ; Restore the correct current drive we saved at the start.
    ;
	mov	dx,CurDrv
	mov	ah,0EH
	int	21H
ENDIF
	pop	ax
cEnd

;**	GetDiskFreeBytes - Get disk free space only
;
;  ENTRY:
;	Number of drive (A=0)
;
;  EXIT:
;	DX:AX = 0FFFFFFFFh if can't get it
;	else DX:AX = free BYTES on drive
;
;  USES:
;	Standard 'C'
;
cProc GetDiskFreeBytes, <PUBLIC>, <ds,si,di>

ParmW DrvNum

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	dx,DrvNum
	inc	dl		; A = 1
	mov	ax,3600H
	int	21H
	mov	dx,ax		; Set correct return if FAILURE (DX=AX=-1)
	cmp	ax,0FFFFh	; Error?
	je	GFDone		; Yes
	mul	cx		; AX is bytes per cluster
	mul	bx		; DX:AX is free bytes
GFDone:
cEnd

;**	GetDrvParms - Get Disk parameters
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to DParms structure
;
;  EXIT:
;	AX = -1 if can't get it
;
;  USES:
;	Standard 'C'
;
cProc GetDrvParms, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD DParmPt

LocalW DSeg

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	DSeg,ds
	mov	dx,DrvNum
	inc	dl		; A = 1
	mov	ax,3600H
	int	21H
	cmp	ax,0FFFFh
	je	BadDrvX2
	lds	si,DParmPt
    assumes DS, NOTHING
	mov	[si.FreeClus],bx
	mov	[si.TotalClus],dx
	mov	[si.BytesPerSect],cx
	mov	[si.SectPerClus],ax
	push	ax
	mul	cx		; AX is bytes per cluster
	mul	bx		; DX:AX is free bytes
	mov	word ptr [si.FreeBytes],ax
	mov	word ptr [si.FreeBytes.2],dx
	mov	dx,DrvNum
	inc	dl		; A = 1
    ;
    ; Get DPB is a DPMI supported (mapped) PM DOS call
    ;
	mov	ax,3200H
	push	ds
	int	21H
	push	ds
	pop	es
	pop	ds
	cmp	al,-1
	jz	BadDrvX
	push	ds
	mov	ds,DSeg
    assumes DS, DATA
	cmp	byte ptr [_MYosmajor],4
	pop	ds
    assumes DS, NOTHING
	jae	Dos4DPB
Dos3DPB:
	mov	ax,es:[bx.dpb3_root_entries]
	mov	[si.RootDirSize],ax
	mov	ax,es:[bx.dpb3_dir_sector]
	mov	word ptr [si.RootDirSect],ax
	mov	word ptr [si.RootDirSect.2],0
	mov	al,es:[bx.dpb3_FAT_size]
	xor	ah,ah
	mov	[si.SectPerFat],ax
	jmp	short GoodDrv

Dos4DPB:
	mov	ax,es:[bx.dpb4_root_entries]
	mov	[si.RootDirSize],ax
	mov	ax,es:[bx.dpb4_dir_sector]
	mov	word ptr [si.RootDirSect],ax
	mov	word ptr [si.RootDirSect.2],0
	mov	ax,es:[bx.dpb4_FAT_size]
	mov	[si.SectPerFat],ax
	jmp	short GoodDrv

BadDrvX:
	pop	ax
BadDrvX2:
	mov	ax,-1
	push	ax
GoodDrv:
	pop	ax
cEnd

;** ReadFAT - Read in FAT
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to buffer for FAT NOTE THAT THE OFFSET PART OF THIS PTR
;				  MUST BE == 0!!!!
;	Pointer to DParms structure for drive
;
;  EXIT:
;	DX:AX = 0 if can't read FAT
;	Else
;	   Buffer contains FAT and DPB is reset for free count and next free
;	   DX:AX = First sector of first cluster
;
;  USES:
;	Standard 'C'
;
cProc ReadFAT, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD FATBuf
ParmD DParmPt

LocalW FATRdLimit
LocalW FATRdSecond
LocalW DSeg

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	DSeg,ds
	mov	FATRdSecond,0
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	mov	dx,DrvNum
	inc	dl		; A = 1
    ;
    ; Get DPB is a DPMI supported (mapped) PM DOS call
    ;
	mov	ax,3200H
	push	ds
	int	21H
	push	ds
	pop	es
	pop	ds
	cmp	al,-1
	jz	BadDrv2jk
	cmp	byte ptr [_MYosmajor],4
	jb	Dos3DPB2
	jmp	Dos4DPB2

BadDrv2jk:
	jmp	BadDrv2

Dos3DPB2:
	mov	dx,1
	xor	ax,ax
	mov	cx,es:[bx.dpb3_sector_size]
	div	cx		; AX = Number of sectors in 64K
    ;
    ; NOTE that we KNOW this comes out even since we restrict ourselves
    ;	to drives with 512 byte sectors.
    ;
	mov	FATRdLimit,ax
	xor	cx,cx
	mov	cl,es:[bx.dpb3_FAT_size]
	mov	dx,es:[bx.dpb3_first_FAT]
	xor	di,di
	mov	es:[bx.dpb3_free_cnt],-1
	mov	es:[bx.dpb3_next_free],0
	cmp	cx,FATRdLimit
	jbe	short FatRdOK1
	sub	cx,FATRdLimit
	mov	FATRdSecond,cx
	mov	cx,FATRdLimit
FatRdOK1:
	push	bx
	push	es
	push	ds
	mov	ax,DrvNum
	lds	bx,FATBuf
    assumes ds,nothing
	call	DoINT25
	pop	ds
	pop	es
	pop	bx
	jc	BadDrv2j
	cmp	FATRdSecond,0
	jz	NoSecond1
	push	bx
	push	es
	push	ds
	mov	dx,es:[bx.dpb3_first_FAT]
	xor	di,di
	add	dx,FATRdLimit
	adc	di,0
	lds	bx,FATBuf
	mov	ax,ds
	add	ax,__AHINCR
	mov	ds,ax
	mov	cx,FATRdSecond
	mov	ax,DrvNum
	call	DoINT25
	pop	ds
	pop	es
	pop	bx
	jc	BadDrv2j
NoSecond1:
	mov	ax,es:[bx.dpb3_first_sector]
	jmp	Dnx

BadDrv2j:
	jmp	BadDrv2

Dos4DPB2:
	mov	dx,1
	xor	ax,ax
	mov	cx,es:[bx.dpb4_sector_size]
	div	cx		; AX = Number of sectors in 64K
    ;
    ; NOTE that we KNOW this comes out even since we restrict ourselves
    ;	to drives with 512 byte sectors.
    ;
	mov	FATRdLimit,ax
	mov	cx,es:[bx.dpb4_FAT_size]
	mov	dx,es:[bx.dpb4_first_FAT]
	xor	di,di
	mov	es:[bx.dpb4_free_cnt],-1
	mov	es:[bx.dpb4_next_free],0
	cmp	cx,FATRdLimit
	jbe	short FatRdOK2
	sub	cx,FATRdLimit
	mov	FATRdSecond,cx
	mov	cx,FATRdLimit
FatRdOK2:
	mov	ax,DrvNum
	push	bx
	push	es
	push	ds
	lds	bx,FATBuf
	call	DoINT25
	pop	ds
	pop	es
	pop	bx
	jc	BadDrv2
	cmp	FATRdSecond,0
	jz	NoSecond2
	push	bx
	push	es
	push	ds
	mov	dx,es:[bx.dpb4_first_FAT]
	xor	di,di
	add	dx,FATRdLimit
	adc	di,0
	lds	bx,FATBuf
	mov	ax,ds
	add	ax,__AHINCR
	mov	ds,ax
	mov	cx,FATRdSecond
	mov	ax,DrvNum
	call	DoINT25
	pop	ds
	pop	es
	pop	bx
	jc	BadDrv2
NoSecond2:
	mov	ax,es:[bx.dpb4_first_sector]
	jmp	short Dnx

BadDrv2:
	xor	ax,ax
Dnx:
	mov	ds,DSeg
    assumes ds,data
	push	ax
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	pop	ax
	or	ax,ax
	jz	Dnx2
	cmp	byte ptr [_MYosmajor],4
	jae	Dos4DPB5
Dos3DPB5:
	mov	dx,es:[bx.dpb3_max_cluster]
	jmp	short Dnx2

Dos4DPB5:
	mov	dx,es:[bx.dpb4_max_cluster]
Dnx2:
	CMP	dx,4096-10
	jae	dnx3		; 16 bit fat
	push	ax
	lds	si,FATBuf
    assumes ds,nothing
	call	Conv12to16
	pop	ax
Dnx3:
	xor	dx,dx
cEnd

;** WriteFAT - Write out FAT
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to buffer for FAT NOTE THAT THE OFFSET PART OF THIS PTR
;				  MUST BE == 0!!!!
;	Pointer to DParms structure for drive
;
;  EXIT:
;	AX = 0 if can't write FAT
;	Else
;	   FAT written out
;
;  USES:
;	Standard 'C'
;
cProc WriteFAT, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD FATBuf
ParmD DParmsPt

LocalW FATWrLimit
LocalW FATWrSecond

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	dx,DrvNum
	inc	dl		; A = 1
	mov	ax,3200H
	push	ds
	int	21H
	push	ds
	pop	es
	pop	ds
	cmp	al,-1
	jz	BadDrv3J
	cmp	byte ptr [_MYosmajor],4
	jae	Dos4DPB6
Dos3DPB6:
	mov	dx,es:[bx.dpb3_max_cluster]
	jmp	short CheckConv

BadDrv3J:
	jmp	BadDrv3

Dos4DPB6:
	mov	dx,es:[bx.dpb4_max_cluster]
CheckConv:
	CMP	dx,4096-10
	jae	Not12bitFat
	push	ds
	lds	si,FATBuf
	call	Conv16to12
	pop	ds
Not12bitFat:
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	cmp	byte ptr [_MYosmajor],4
	jae	Dos4DPB3
Dos3DPB3:
	mov	dx,1
	xor	ax,ax
	mov	cx,es:[bx.dpb3_sector_size]
    ;
    ; NOTE that we KNOW this comes out even since we restrict ourselves
    ;	to drives with 512 byte sectors.
    ;
	div	cx		; AX = Number of sectors in 64K
	mov	FATWrLimit,ax
	mov	es:[bx.dpb3_free_cnt],-1	 ; Blast free info
	mov	es:[bx.dpb3_next_free],0
	mov	dx,es:[bx.dpb3_first_FAT]
	xor	cx,cx
	mov	cl,es:[bx.dpb3_FAT_count]
	mov	di,cx
	mov	cl,es:[bx.dpb3_FAT_size]
	jmp	short FATLP

Dos4DPB3:
	mov	dx,1
	xor	ax,ax
	mov	cx,es:[bx.dpb4_sector_size]
    ;
    ; NOTE that we KNOW this comes out even since we restrict ourselves
    ;	to drives with 512 byte sectors.
    ;
	div	cx		; AX = Number of sectors in 64K
	mov	FATWrLimit,ax
	mov	es:[bx.dpb4_free_cnt],-1	 ; Blast free info
	mov	es:[bx.dpb4_next_free],0
	mov	dx,es:[bx.dpb4_first_FAT]
	xor	cx,cx
	mov	cl,es:[bx.dpb4_FAT_count]
	mov	di,cx
	mov	cx,es:[bx.dpb4_FAT_size]
FATLP:
	mov	FATWrSecond,0
	cmp	cx,FATWrLimit
	jbe	short FatWrOK
	sub	cx,FATWrLimit
	mov	FATWrSecond,cx
	mov	cx,FATWrLimit
FatWrOK:
	mov	ax,DrvNum
	push	di
	push	bx
	push	es
	push	ds
	push	dx
	lds	bx,FATBuf
    assumes ds,nothing
	xor	di,di
	call	DoINT26
	pop	dx
	pop	ds
	pop	es
	pop	bx
	pop	di
	jc	BadDrv3j2
	cmp	FATWrSecond,0
	jz	NoSecondWr
	push	di
	push	bx
	push	es
	push	ds
	push	dx
	jmp	short DoSecWr

BadDrv3j2:
	jmp	short BadDrv3

DoSecWr:
	lds	bx,FATBuf
	mov	ax,ds
	add	ax,__AHINCR
	mov	ds,ax
	mov	cx,FATWrSecond
	pop	dx
	push	dx
	xor	di,di
	add	dx,FATWrLimit
	adc	di,0
	mov	ax,DrvNum
	call	DoINT26
	pop	dx
	pop	ds
    assumes ds,data
	pop	es
	pop	bx
	pop	di
	jc	BadDrv3
NoSecondWr:
	cmp	byte ptr [_MYosmajor],4
	jae	Dos4DPB4
Dos3DPB4:
	xor	cx,cx
	mov	cl,es:[bx.dpb3_FAT_size]
	jmp	short SzAdj

Dos4DPB4:
	mov	cx,es:[bx.dpb4_FAT_size]
SzAdj:
	add	dx,cx
	dec	di
	jnz	FATLPJ
	mov	ax,1
	jmp	short Dnx4

FATLPJ:
	jmp	FATLP

BadDrv3:
	xor	ax,ax
Dnx4:
	push	ax
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	pop	ax
cEnd

;** Conv12to16/Conv16to12 - Convert fats
;
;  ENTRY:
;	DX = dpb?_Max_Cluster
;	DS:SI -> Fat buffer SI MUST = 0!!!!!!!!!!!!!
;
;	NOTE: We KNOW this conversion is SMALL model because max of 4096
;	      clusters times 2 bytes per is 8192 bytes.
;
;  EXIT:
;	None
;
;  USES:
;	All but DS,ES,BX,SS,BP
;
	public	Conv12to16,Conv16to12
Conv12to16 proc    near
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	push	es
	push	bx
	inc	dx		; DX = # of entries in FAT
	push	ds
	pop	es
	push	ds
	pop	es
	mov	di,si		; ds:si,es:di -> FAT
	mov	cx,dx

	shl	dx,1
	sub	dx,2
	add	di,dx		; es:di -> last entry (16 bit)

	mov	dx,cx
	dec	dx		; DX is cluster number of last (current) cluster
	mov	ax,dx
	shr	ax,1
	add	ax,dx
	add	si,ax		; ds:si -> last entry (12 bit)

	mov	dx,cx
	dec	dx		; DX is cluster number of last (current) cluster
	cld			; go forward
ConvLp1:
	lodsw
	test	dx,1
	jz	Lowbits
	shr	ax,1
	shr	ax,1
	shr	ax,1
	shr	ax,1
Lowbits:
	and	ax,00FFFh
	cmp	ax,00FF7h
	jb	noext
	or	ax,0F000h
noext:
	stosw
	sub	di,4		; Next 16 bit cluster
	dec	dx		; next cluster
	mov	si,dx
	shr	si,1
	add	si,dx		; Next 12 bit cluster
	loop	ConvLp1
	pop	bx
	pop	es
	ret

Conv12to16 endp

Conv16to12 proc    near
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	push	es
	push	bx
	inc	dx		; DX = # of entries in FAT
	push	ds
	pop	es
	mov	di,si		; ds:si,es:di -> FAT
	mov	cx,dx
	cld
	xor	dx,dx		; Start at cluster 0
ConvLp2:
	lodsw
	and	ax,00FFFh
	test	dx,1
	jz	EvenClus
	shl	ax,1
	shl	ax,1
	shl	ax,1
	shl	ax,1
	and	word ptr [di],0000Fh
	or	word ptr [di],ax
	jmp	short NextClus

EvenClus:
	and	word ptr [di],0F000h
	or	word ptr [di],ax
NextClus:
	inc	dx
	mov	di,dx
	shr	di,1
	add	di,dx		; Next 12 bit cluster
	loop	ConvLp2
	pop	bx
	pop	es
	ret

Conv16to12 endp

;** FixPartFile - Fix up directory entry for partition file
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to 11 char name to look for
;	Pointer to DParms structure
;	First Cluster number to stuff in directory entry
;	File size to stuff in directory entry
;
;  EXIT:
;	AX = 0 if error
;	Else
;	   File fixed
;
;  USES:
;	Standard 'C'
;
cProc FixPartFile, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD FnamePt
ParmD DParmPt
ParmW FirstClus
ParmD FileSz

LocalW DSeg

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	DSeg,ds
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	les	bx,DParmPt
	mov	ax,es:[bx.BytesPerSect]
	xor	dx,dx
	xor	di,di
	cmp	ax,DIRBUFSZ
	jbe	SzOk
	jmp	BadDir

SzOk:
	mov	cx,SIZE dir_entry
	div	cx
	mov	[EntPerSec],ax
	mov	dx,word ptr es:[bx.RootDirSect]
	mov	di,word ptr es:[bx.RootDirSect.2]
	mov	cx,es:[bx.RootDirSize]
	mov	bx,dataOffset SecBuf
NextRSec:
	push	cx
	push	bx
	push	dx
	push	di
	mov	ax,DrvNum
	mov	cx,1
	call	DoINT25
	pop	di
	pop	dx
	pop	bx
	pop	cx
	jc	BadDir
	mov	ax,[EntPerSec]
	cmp	cx,ax
	jae	OK
	mov	ax,cx
OK:
	push	cx
	push	di
	mov	cx,ax
	mov	si,bx
	les	di,FnamePt
LookLoop:
	push	cx
	push	di
	push	si
	mov	cx,11
	cld
	repe	cmpsb
	pop	si
	pop	di
	pop	cx
	jz	Gotent
	add	si,SIZE dir_entry
	loop	LookLoop
	pop	di
	pop	cx
	add	dx,1
	adc	di,0
	sub	cx,[EntPerSec]
	jae	NextRSec
	jmp	short BadDir

Gotent:
	pop	di		; DI:DX is sector number
	pop	cx
	mov	ax,FirstClus
	mov	[si.dir_first],ax
	mov	ax,OFF_FileSz
	mov	[si.dir_size_l],ax
	mov	ax,SEG_FileSz
	mov	[si.dir_size_h],ax
	mov	[si.dir_attr],attr_hidden + attr_system
	mov	ax,DrvNum
	mov	cx,1
	call	DoINT26
	inc	ax		; Doesn't effect carry, makes AX non zero
	jnc	OkDir
BadDir:
	xor	ax,ax
OkDir:
	push	ax
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	pop	ax
cEnd

;** GetPartFileClus - Retrieve first cluster # of existing partition
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to 11 char name to look for
;	Pointer to DParms structure
;	Pointer to First Cluster number to fill in with cluster number
;
;  EXIT:
;	AX = 0 if error
;	Else
;	   First Cluster number set
;
;  USES:
;	Standard 'C'
;
cProc GetPartFileClus, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD FnamePt
ParmD DParmPt
ParmD FirstClusPt

LocalW DSeg

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	DSeg,ds
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	les	bx,DParmPt
	mov	ax,es:[bx.BytesPerSect]
	xor	dx,dx
	xor	di,di
	cmp	ax,DIRBUFSZ
	jbe	SzOk2
	jmp	BadDir2

SzOk2:
	mov	cx,SIZE dir_entry
	div	cx
	mov	[EntPerSec],ax
	mov	dx,word ptr es:[bx.RootDirSect]
	mov	di,word ptr es:[bx.RootDirSect.2]
	mov	cx,es:[bx.RootDirSize]
	mov	bx,dataOffset SecBuf
NextRSec2:
	push	cx
	push	bx
	push	dx
	push	di
	mov	ax,DrvNum
	mov	cx,1
	call	DoINT25
	pop	di
	pop	dx
	pop	bx
	pop	cx
	jc	BadDir2
	mov	ax,[EntPerSec]
	cmp	cx,ax
	jae	OK2
	mov	ax,cx
OK2:
	push	cx
	push	di
	mov	cx,ax
	mov	si,bx
	les	di,FnamePt
LookLoop2:
	push	cx
	push	di
	push	si
	mov	cx,11
	cld
	repe	cmpsb
	pop	si
	pop	di
	pop	cx
	jz	Gotent2
	add	si,SIZE dir_entry
	loop	LookLoop2
	pop	di
	pop	cx
	add	dx,1
	adc	di,0
	sub	cx,[EntPerSec]
	jae	NextRSec2
	jmp	short BadDir2

Gotent2:
	pop	di		; DI:DX is sector number
	pop	cx
	les	di,FirstClusPt
	mov	ax,[si.dir_first]
	mov	word ptr es:[di],ax
	inc	ax		; makes AX non zero
	jmp	short OkDir2

BadDir2:
	xor	ax,ax
OkDir2:
cEnd

	public	DoINT25,DoINT26
;**
;
;  DoINT25 -- Perform an abs disk read
;
;  ENTRY:
;	AL = Drive Number (A=0)
;	CX is sector count THIS MUST NOT BE >64K BYTES WORTH
;	DI:DX is start sector #
;	DS:BX is transfer address
;
;  EXIT:
;	Carry Set
;	    AX = INT 25 Error code
;	Carry Clear
;	    OK
;
;  USES:
;	All but DS,ES,BP
;
DoINT25 proc	near

    assumes ds,nothing
    assumes es,nothing
    assumes ss,NOTHING

	push	bp
	push	ds
	push	es
	mov	si,SEG DGROUP
	mov	es,si
    assumes es,data
	cmp	byte ptr [_MYosmajor],4
	jae	DOS4Read1
    ;
    ; The Zenith folks have randomly desided to do some typically random
    ;	Zenith stuff. They desided to retrofit the 3.31 BIGFOOT stuff
    ;	back onto DOS 3.30?????? Well we will support this here, but bind
    ;	it tight to Zenith DOS (OEM number 5).
    ;
    ;	By the way, "ZDS" is shorthand for "Zenith Data Systems".
    ;
	cmp	[_MYosversion],031Eh	; == 3.30
	jne	NBFRead 		; No, not rando ZDS bigfoot
	push	ax
	push	bx
	push	cx
	mov	ax,3000h		; Get version
	int	21h
	cmp	bh,05h			; ZDS DOS?
	pop	cx
	pop	bx
	pop	ax
	je	IsZDSBFRead		; Yes, ZDS bigfoot possible
NBFRead:
	cmp	[_MYosversion],031Eh	; Below 3.30
	jbe	Do251			; Yes, not rando bigfoot
IsZDSBFRead:
	push	ax			; Save stuff
	push	dx
	push	di
	push	cx
	push	bx
	int	25h
	pop	dx			; Flags
	jnc	NotRandoBigFoot
	cmp	ax,0207h		; Rando MS-DOS BIGFOOT error?
	jz	MSDOSBF 		; Yes, do like DOS 4.X
	cmp	ax,0408h		; Rando COMPAQ BIGFOOT error?
	jnz	Bad25P			; No ????????
	pop	bx
	pop	cx
	pop	di
	pop	dx
	pop	ax
	or	al,80h			; Set high bit of drive for randoBigFoot
	jmp	short Do251

Bad25P:
	add	sp,5*2
	stc
	jmp	short Do251OK

NotRandoBigFoot:
	add	sp,5*2
	clc
	jmp	short Do251OK

MSDOSBF:
	pop	bx
	pop	cx
	pop	di
	pop	dx
	pop	ax
DOS4Read1:
	push	bx
	mov	bx,dataOffset DOS4_INT2526Buf
	pop	word ptr es:[bx.Big32BufPtr]
	mov	word ptr es:[bx.Big32BufPtr.2],ds
	push	es
	pop	ds
    assumes ds,data
	mov	[bx.Big32Count],cx
	mov	cx,0FFFFh
	mov	word ptr [bx.Big32Sector],dx
	mov	word ptr [bx.Big32Sector.2],di
Do251:
    assumes es,nothing
    assumes ds,nothing
	int	25h
	pop	dx			; Flags
Do251OK:
	pop	es
	pop	ds
	pop	bp
	ret

DoINT25 endp

;**
;
;  DoINT26 -- Perform an abs disk write
;
;  ENTRY:
;	AL = Drive Number (A=0)
;	CX is sector count THIS MUST NOT BE >64K BYTES WORTH
;	DI:DX is start sector #
;	DS:BX is transfer address
;
;  EXIT:
;	Carry Set
;	    AX = INT 26 Error code
;	Carry Clear
;	    OK
;
;  USES:
;	All but DS,ES,BP
;
DoINT26 proc	near

    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing

	push	bp
	push	ds
	push	es
	mov	si,SEG DGROUP
	mov	es,si
    assumes es,data
	cmp	byte ptr [_MYosmajor],4
	jae	DOS4Write1
    ;
    ; The Zenith folks have randomly desided to do some typically random
    ;	Zenith stuff. They desided to retrofit the 3.31 BIGFOOT stuff
    ;	back onto DOS 3.30?????? Well we will support this here, but bind
    ;	it tight to Zenith DOS (OEM number 5).
    ;
    ;	By the way, "ZDS" is shorthand for "Zenith Data Systems".
    ;
	cmp	[_MYosversion],031Eh	; == 3.30
	jne	NBFWrite		; No, not rando ZDS bigfoot
	push	ax
	push	bx
	push	cx
	mov	ax,3000h		; Get version
	int	21h
	cmp	bh,05h			; ZDS DOS?
	pop	cx
	pop	bx
	pop	ax
	je	IsZDSBFWrite		; Yes, ZDS bigfoot possible
NBFWrite:
	cmp	[_MYosversion],031Eh	; Below 3.30
	jbe	Do261			; Yes, not rando bigfoot
IsZDSBFWrite:
	push	ax			; Save stuff
	push	dx
	push	di
	push	cx
	push	bx
	int	26h
	pop	dx			; Flags
	jnc	NotRandoBigFoot2
	cmp	ax,0207h		; Rando MS-DOS BIGFOOT error?
	jz	MSDOSBF2		; Yes, do like DOS 4.X
	cmp	ax,0408h		; Rando COMPAQ BIGFOOT error?
	jnz	Bad26P			; No ????????
	pop	bx
	pop	cx
	pop	di
	pop	dx
	pop	ax
	or	al,80h			; Set high bit of drive for randoBigFoot
	jmp	short Do261

Bad26P:
	add	sp,5*2
	stc
	jmp	short Do261OK

NotRandoBigFoot2:
	add	sp,5*2
	clc
	jmp	short Do261OK

MSDOSBF2:
	pop	bx
	pop	cx
	pop	di
	pop	dx
	pop	ax
DOS4Write1:
	push	bx
	mov	bx,dataOffset DOS4_INT2526Buf
	pop	word ptr es:[bx.Big32BufPtr]
	mov	word ptr es:[bx.Big32BufPtr.2],ds
	push	es
	pop	ds
    assumes ds,data
	mov	[bx.Big32Count],cx
	mov	cx,0FFFFh
	mov	word ptr [bx.Big32Sector],dx
	mov	word ptr [bx.Big32Sector.2],di
Do261:
    assumes es,nothing
    assumes ds,nothing
	int	26h
	pop	dx			; Flags
Do261OK:
	pop	es
	pop	ds
	pop	bp
	ret

DoINT26 endp

IFDEF WINAPP

sEnd SCODE

ELSE

sEnd CODE

ENDIF

	end
