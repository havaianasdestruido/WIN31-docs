;-------------------------------------------------------------------------
;
; MODULE TTYEXEC.ASM - Code for performing old app EXEC DOS function (4BH)
;			This code is used by WINOLDAP
;			to start an old app up from Windows.
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;

	.xlist
	INCLUDE TTY.INC
	INCLUDE wCMACROS.INC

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

	include WINDOWS.INC
	include pdb.inc
	include pifoff.inc
	include wshelloc.inc
	include vmda.inc
	.list

.erre fExclAppBit-DescSHFT	EQ  VD_F_ExclusiveBit
.erre fBackgroundBit-DescSHFT	EQ  VD_F_BackgroundBit
.erre fWindowedBit-DescSHFT	EQ  VD_F_WindowBit

.erre SuspendedBit		EQ  VD_F_SuspendedBit
.erre fALTTABdisBit		EQ  VD_F_ALTTABdisBit
.erre fALTESCdisBit		EQ  VD_F_ALTESCdisBit
.erre fALTSPACEdisBit		EQ  VD_F_ALTSPACEdisBit
.erre fALTENTERdisBit		EQ  VD_F_ALTENTERdisBit
.erre fALTPRTSCdisBit		EQ  VD_F_ALTPRTSCdisBit
.erre fPRTSCdisBit		EQ  VD_F_PRTSCdisBit
.erre fCTRLESCdisBit		EQ  VD_F_CTRLESCdisBit
.erre fPollingDetectBit 	EQ  VD_F_PollingDetectBit
.erre fNoHMABit 		EQ  VD_F_NoHMABit
.erre fPifHasHotKeyBit		EQ  VD_F_HasHotKeyBit
.erre fEMSLockedBit		EQ  VD_F_EMS_Is_LockBit
.erre fXMSLockedBit		EQ  VD_F_XMS_Is_LockBit
.erre fINT16PasteBit		EQ  VD_F_INT16PasteBit
.erre fVMLockedBit		EQ  VD_F_VMLockedBit

.erre fVDDMask			EQ  VD_F2_VDDPrivMask

.erre (SIZE VD_Title) GE (PTITLELEN+1)

createSeg _CDATA,CDATA,BYTE,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	OpenFile
externFP	GetCurrentTask
externFP	AnsiUpper
externFP	GetModuleHandle
externFP	LoadModule
externFP	AnsiToOem
externFP	OemToAnsi
externFP	_lopen
externFP	_lclose
externFP	Yield
externFP	GlobalCompact
externFP	GetPrivateProfileInt
ifdef	DBCS
externFP	IsDBCSLeadByte
endif

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	BeginExecution
externNP	ProcessMessage
externNP	SetPhysState
externNP	GetExtension
externNP	GetPureName
externNP	ShowError
externNP	ShowErrorExtended
externNP	SetCount
externNP	SetDirectory
externNP	GetComSpec

;
; Bit mask for device bit in DOS IOCTL get call
;
devid_ISDEV	EQU	80h

;
; EQUs for various DOS system calls we use
;
Close		EQU	62
IOCtl		EQU	68

;
; EXEC system call error codes
;
exec_invalid_function		EQU	1
exec_bad_format 		EQU	11
exec_not_enough_memory		EQU	8
exec_file_not_found		EQU	2

;
; The following get used as arguments to the EXEC system call.	They indicate
; whether or not the program is executed or whether or not a program header
; gets created.
;
exec_func_no_execute	EQU 1		; no execute bit
exec_func_overlay	EQU 2		; overlay bit

;
; These are the formats of the EXEC parameters for the various EXEC sub-functions
;
; Structure of EXEC call 0 parameters
;
Exec0		STRUC
Exec0_environ	DW	?		; seg addr of environment
Exec0_com_line	DD	?		; pointer to asciz command line
Exec0_5C_FCB	DD	?		; default fcb at 5C
Exec0_6C_FCB	DD	?		; default fcb at 6C
Exec0		ENDS

;
; This is a copy of the DOS system call 4BH proc header
;
;	AL  Function
;	--  --------
;	 0  Load and execute the program.
;
;   **** NOT SUPPORTED ****
;   ****     1	Load, create  the  program  header  but  do  not
;   ****	begin execution.
;   ****     3	Load overlay. No header created.
;   ***********************
;
;	    AL = 0 -> load/execute program
;
;	    +---------------------------+
;	    | WORD segment address of	|
;	    | environment.		|
;	    +---------------------------+
;	    | DWORD pointer to ASCIZ	|
;	    | command line at 80h	|
;	    +---------------------------+
;	    | DWORD pointer to default	|
;	    | FCB to be passed at 5Ch	|
;	    +---------------------------+
;	    | DWORD pointer to default	|
;	    | FCB to be passed at 6Ch	|
;	    +---------------------------+
;
;	****	AL = 1 -> load program **** NOT SUPPORTED *******
;	****
;	****	+---------------------------+
;	****	| WORD segment address of   |
;	****	| environment.		    |
;	****	+---------------------------+
;	****	| DWORD pointer to ASCIZ    |
;	****	| command line at 80h	    |
;	****	+---------------------------+
;	****	| DWORD pointer to default  |
;	****	| FCB to be passed at 5Ch   |
;	****	+---------------------------+
;	****	| DWORD pointer to default  |
;	****	| FCB to be passed at 6Ch   |
;	****	+---------------------------+
;	****	| DWORD returned value of   |
;	****	| CS:IP 		    |
;	****	+---------------------------+
;	****	| DWORD returned value of   |
;	****	| SS:IP 		    |
;	****	+---------------------------+
;	****
;	****	AL = 3 -> load overlay **** NOT SUPPORTED *******
;	****
;	****	+---------------------------+
;	****	| WORD segment address where|
;	****	| file will be loaded.	    |
;	****	+---------------------------+
;	****	| WORD relocation factor to |
;	****	| be applied to the image.  |
;	****	+---------------------------+
;
; Returns:
;	    AX = Exec_invalid_function
;	       = Exec_bad_format
;	       = Exec_bad_environment
;	       = Exec_not_enough_memory
;	       = Exec_file_not_found
;

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin	data

;
; The various PIF file variables loaded out of the PIF file
;
externW 	pifDrive	; Drive of program
externB 	pifPathname	; Name of program
externB 	pifInitialDir	; Initial directory
externD 	pifW386Flags	; even more flags
externB 	pifTitle	; Caption Title
externB 	pifMsFlags	; Behavior

externD 	ThisVM		; VM handle for this new app
externB 	InBuf		; char input buffer
externW 	hTTYwnd 	; Handle of Window of app
externB 	CRVMdata	; Create VM data block
externW 	ThisPhysEnt	; Pointer to Phys VM Table entry for this app
externD 	StatusFlags	; Status bits
externD 	StatusFlags2	; More Status bits
externW 	MyParmBlock	; Exec parameters
externB 	FCB1		; Parm of MyParmBlock
externW 	ShowParm	; This is the nCmdShow parameter to ShowWindow
externD 	ShellCallAddr	; Address to call shell at
externB 	ExitCode	; Exit code

sEnd	data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;

sBegin	cdata

externW 	NumOldApps	; Count of old apps
externB 	PhysVMTable	; Table for Phys VMs
externB 	szCommand	; name of command.com
externW 	GlobalFlags
externB 	CmdEnvSz
externB 	szExtChk
externB 	ProfileSect
externB 	ProfileFile

sEnd	cdata


sBegin	code
	assumes cs,code

	public	IsCommandCom

;**
;
; MyWINEXEC - Windows EXEC an executable
;
;    Begin execution of a Standard application using PIF file info.
;
; ENTRY:
;	PathName - Long pointer to program name
;	ParameterBlock - Long pointer to parameter block.
;	DS = SS = Data of new old app
; EXIT:
;	If successful, does not return unless EXEC of WIN.COM or WIN86.COM
;	    in which case a new MSDOS is started and this call returns with
;	    -1 in AX
;	else
;	    EXEC failed and AX is error code
; USES:
;	ALL but SS,DS,BP,SI,DI	 (C standard)
;
cPROC	MyWinExec,<PUBLIC,NEAR>,<si,di>
	parmD	PathName		; Name to EXEC
	parmD	ParameterBlock		; EXEC parm block

	localD	CmdOffSav
	localD	ProgOffSav
	localV	PathBuffer,136		; Buffer for name building
	localW	Exec_fh 		; File handle of exec file(s)
	localB	Exec_flags		; Extra flags

EXEFL_IsBat	EQU	0000000000000001B

cBegin
    assumes ds,data
    assumes ss,data
    assumes es,nothing

.ERRNZ (SIZE OPENSTRUC) GT 136

	cld
    ;
    ; init frame vars
    ;
	mov	Exec_flags,0
    ;
    ; Convert pathname of file to Upper Case
    ;
	cCall	AnsiUpper,<Pathname>
ex4:
    assumes ds,data
    assumes es,nothing
ex4c:	les	di,Pathname
	call	GetExtension
	les	di,Pathname		; Restore DI
	jz	short ex5		; Is .BAT, not interesting (yet)
    ;
    ;  Check for .PIF extension, if found alter program name field
    ;  If extension is PIF, alter Pathname to point to PIF program name
    ;
ex1b:
	cmp	ax,'p.'
	jnz	short ex5		; Not .PIF
	cmp	dx,'fi'
	jnz	short ex5		; Not .PIF
    ;
    ; EXEC name is .PIF, change name to program name in PIF file
    ;
	push	ss
	pop	ds
    assumes ds,data
	mov	bx,dataOffset pifPathname
	cmp	byte ptr ds:[bx+1],":"	; drive specified in PIF?
	jz	short ex4a		; yes, don't modify
	mov	ax,es:[di]
	cmp	ah,":"			; Drive specified in EXEC name?
	jnz	short ex4a		; No
    ;
    ; PIF name doesn't include drive, but EXEC name does, tack specified drive
    ;	onto PIF name so we look on the right drive
    ;
	mov	bx,dataOffset pifDrive
	mov	ds:[bx],ax
ex4a:
	mov	SEG_Pathname,ds
	mov	OFF_Pathname,bx
    ;
    ; The name from the PIF file is in OEM char set, convert it.
    ;
	cCall	OemToAnsi,<PathName,PathName>
	les	di,Pathname		; reload pointer to file name
ex5:
    ;
    ; EXEC of standard app
    ;
    assumes ds,nothing
    assumes es,nothing
ex6:
	cCall	AnsiUpper,<PathName>	; Upper case the name
	push	ss			; Might get here with DS blasted
	pop	ds
    assumes ds,data
	mov	si,dataOffset pifInitialDir
	cmp	byte ptr [si],0 	; is there an initial directory?
	jz	ex6c			; no, proceed normally
    ;
    ; There is an initial directory in the PIF file.
    ; If EXEC name doesn't have directory, look for app in Initial directory
    ;
	les	di,PathName
ChkDir:
	mov	al,byte ptr es:[di]
	inc	di
	or	al,al			; End of string?
	jz	short NoDirInName	; Yes, EXEC name doesn't have directory
ifdef	DBCS
	cmp	al,'\'                  ; next char a '\'?
	je	ex6c			; yes, EXEC name has dir spec
	cmp	al,'/'			; next char a '/'?
	je	ex6c			; yes, EXEC name has dir spec
	push	bx			; waste time or mess up branch logic??
	cCall	IsDBCSLeadByte,<ax>	; this guy kill bx
	pop	bx			; waste time or mess up branch logic ??
	or	ax, ax			; ax=0 if NOT DBCS lead byte
	jz	short ChkDir
	inc	di			; skip 2nd byte
	jmp	short ChkDir		; and loop again
else	;DBCS
	cmp	al,'\'                  ; next char a '\'?
	je	short ex6c		; yes, EXEC name has dir spec
	cmp	al,'/'			; next char a '/'?
	je	short ex6c		; yes, EXEC name has dir spec
	jmp	short ChkDir
endif	;NOT  DBCS
NoDirInName:
	les	di,PathName
	call	GetPureName
	push	es			; Save PathName pointer
	push	di

	push	ss
	pop	es
    assumes es,data
	lea	di,PathBuffer.opFile
	cmp	byte ptr [si+1],":"
	jz	short ex6a		; Drive speced
	mov	ah,19H
	int	21h
	add	al,"A"
	mov	ah,":"
	cld
	stosw				; Save default drive
ex6a:
	lodsb				; copy over EXEC directory
	stosb
	or	al,al
	jnz	short ex6a
    ;
    ; The pifInitialDir is in the OEM char set, translate
    ;
	lea	di,PathBuffer.opFile
	regptr	NmPt,ss,di
	cCall	OemToAnsi,<NmPt,NmPt>
    ;
    ; re-find end
    ;
	push	ss
	pop	es
ifdef	DBCS
	call	FindEndOfString 	;CF=0 if last char is a DBCS char
					;CF=1 if SBCS. es:di ptr to null char
	mov	ax, '/\'                ;this won't destroy CF
	jnc	short ex6a_01		;last char is a DBCS -> append '\'
	cmp	es:[di-1],al		;the last char is '\'?
	jz	short ex6a_02		;yes, no append required
	cmp	es:[di-1],ah		;or is '/'
	jz	short ex6a_02		;yes, no append
ex6a_01:
	stosb				;append a '\'
ex6a_02:
else	;DBCS
	mov	cx,136
	xor	ax,ax
	cld
	repne	scasb
    ;
    ; If no trailing path sep, add one
    ;
	mov	ax,"/\"
	dec	di		; Point at the NUL
	cmp	es:[di-1],al
	jz	short ex6aa
	cmp	es:[di-1],ah
	jz	short ex6aa
	stosb
ex6aa:
endif	;NOT DBCS
	pop	si		; recover pathname
	pop	ds
    assumes ds,nothing
ex6b:
	lodsb			; Transfer over EXEC name
	stosb
	or	al,al
	jnz	short ex6b
	push	ss
	pop	ds
    assumes ds,data
	lea	dx,PathBuffer.opFile	; try to open the file
	regptr	pName,ds,dx
	cCall	_lopen,<pName,(OF_READ+OF_SHARE_DENY_NONE)>
	cmp	ax,-1
	je	short ex6c
    ;
    ; Open worked, we have found the file
    ;	in the PIF initial directory
    ;
    ; We now need to re-covert PathBuffer.opFile back to the OEM char set
    ;	because that is what OpenFile puts in .opFile.
    ;
	push	ax
	lea	di,PathBuffer.opFile
	regptr	NmPt,ss,di
	cCall	AnsiToOem,<NmPt,NmPt>
	pop	ax
	jmp	short ex8

ex6c:
	lea	si,PathBuffer
	regptr	sssi,ss,si
	cCall	OpenFile,<Pathname,sssi,(OF_READ+OF_SHARE_DENY_NONE)>

	cmp	ax,-1			; Is it present?
	jne	short ex8		; Yes
    ;
    ; Now need to check one more special case, is this program COMMAND.COM?
    ;	If yes, then need to look in COMSPEC location too.
    ;
    ;	NOTE that the program name MUST be EXACTLY "COMMAND.COM".
    ;	  No directory specified (drive letter OK though, ignored).
    ;
	call	IsCommandCom		; Command.com?
	jnz	short NotFound		; No, error
	call	GetComSpec
    assumes ds,nothing
	jnz	short NotFound		; No COMSPEC, error
	les	di,Pathname
	cld
exCpCom:
	lodsb
	stosb
	or	al,al
	jnz	short exCpCom
	lds	si,Pathname
	regptr	NmPt,ds,si
    ;
    ; Upper case COMSPEC and Ansi<->OEM filter it.
    ;
	cCall	OemToAnsi,<NmPt,NmPt>
	cCall	AnsiUpper,<NmPt>
	lea	di,PathBuffer.opFile	; OEM version goes here
	regptr	pName,ss,di
	cCall	AnsiToOem,<NmPt,pName>
    ;
    ; Is COMSPEC really Command.com?
    ;
	les	di,PathName
	call	GetPureName
	mov	ax,SEG _CDATA
	mov	ds,ax
    assumes ds,cdata
	mov	si,cdataOffset szCommand
	mov	cx,7+1+3+1
	cld
	repe	cmpsb
	jne	short NotFound		; COMSPEC isn't command.com

	lea	di,PathBuffer.opFile	; try to open the file
	regptr	pName,ss,di
	cCall	_lopen,<pName,(OF_READ+OF_SHARE_DENY_NONE)>  ; Found COMSPEC command.com?
    ;
    ; NOTE HERE that we leave PathBuffer.opXtra set to the error from
    ;	the above OpenFile.
    ;
	cmp	ax,-1
	je	short NotFound		; No, error
    ;
    ; Save the file handle of the executable
    ;
    assumes ds,nothing
ex8:	MOV	Exec_fh,AX
	MOV	BX,AX			; MAKE SURE!!!!! when we get here
					;  from the jump before ex6c BX IS NOT SET
    ;
    ; See if trying to EXEC a device
    ;
	MOV	AX,(ioctl SHL 8)	; Get device information.
	INT	21h
	TEST	DL,devid_ISDEV		; Was the file a disk file?
	JZ	short Exec_read_header	; Yes, we're ok
	cCall	_lclose,<bx>
	lea	si,PathBuffer
	mov	ss:[si.opXtra],2	; Set file not found error
NotFound:
    assumes ds,nothing
	mov	di,dataOffset pifTitle
	push	ss
	pop	es
	lds	si,Pathname
	mov	cx,PTITLELEN+1
	cld
ResetTitle:
	lodsb
	stosb
	or	al,al
	jz	short DoneTitleReset
	loop	ResetTitle
DoneTitleReset:
	mov	byte ptr es:[di-1],0
	lea	si,PathBuffer
	mov	[ExitCode],VMDA_EXIT_NoFile
	mov	cx,ss:[si.opXtra]	; Get DOS error code
	mov	eax,msgNoAccess
	cmp	cx,5
	je	ErrorRet
	mov	ax,msgNoHandles 	; High dword EAX already 0
	cmp	cx,4
	je	ErrorRet
	mov	ax,msgShare
	cmp	cx,32
	je	ErrorRet
	mov	ax,msgNoFile		; Others get not found error
	jmp	ErrorRet		;   High dword EAX already 0

Exec_read_header:
    ;
    ; Close the file, we don't need it open
    ;
	cCall	_lclose,<bx>
    ;
    ; Check the executable name. If it is .BAT then we must do special stuff
    ;
	push	ss
	pop	es
	lea	di,PathBuffer.opFile	; ES:DI -> file to run
	call	GetExtension		; .BAT?
	jz	DoBatch 		; Yes
    ;
    ; Check for exec of COMMAND.COM and add /E: parameter if needed
    ;
	cmp	ax,'c.'
	jne	NtCmd			; Not COMMAND.COM
	cmp	dx,'mo'
	jne	NtCmd			; Not COMMAND.COM
	mov	ax,SEG _CDATA
	mov	ds,ax
    assumes ds,cdata
	test	[GlobalFlags],HaveCmdEnvSz
	jz	NtCmd
	lea	di,PathBuffer.opFile	; ES:DI -> file to run
	call	GetPureName
	cmp	dword ptr es:[di],"MMOC"
	jne	NtCmd			; Not COMMAND.COM
	cmp	dword ptr es:[di+4],".DNA"
	jne	NtCmd			; Not COMMAND.COM
	les	si,ParameterBlock
    assumes es,nothing
	les	si,es:[si+Exec0_com_line]
	cld
	lods	byte ptr es:[si]
	movzx	dx,al
	cmp	dl,126 - 10		; Room for insertion of " /e:xxxxx "?
	ja	NtCmd			; Nope
    ;
    ; Check if /e parameter already given
    ;
	mov	cx,dx
	jcxz	PrmChkDn
ChkEparm:
	lods	byte ptr es:[si]
	cmp	al,'/'
	jne	short NxtChr
	cmp	byte ptr es:[si],'e'
	je	short NtCmd		; /e already given
	cmp	byte ptr es:[si],'E'
	je	short NtCmd		; /e already given
	cmp	byte ptr es:[si],'c'
	je	short PrmChkDn
	cmp	byte ptr es:[si],'C'
	je	short PrmChkDn
NxtChr:
	loop	ChkEparm
PrmChkDn:
	push	ss
	pop	es
	sub	sp,128
	mov	di,sp
	cld
	mov	ax,"/ "
	stosw
	mov	ax,":e"
	stosw
	mov	cx,5
	mov	si,cdataoffset CmdEnvSz
	xor	ah,ah
CpyEnvSz1:
	cld
	lodsb
	cmp	al,'0'
	jne	short StrChr1
	or	ah,ah
	jz	short SkpChr1
StrChr1:
	mov	ah,al
	stosb
SkpChr1:
	loop	CpyEnvSz1
	lds	si,ParameterBlock
    assumes ds,nothing
	lds	si,[si+Exec0_com_line]
	inc	si
	or	dx,dx
	jnz	short ChkSpcSep
	mov	al,0Dh
	stosb
	jmp	short NoCpy

ChkSpcSep:
	cmp	byte ptr [si],' '
	je	short SepOk
	cmp	byte ptr [si],09h
	je	short SepOk
	mov	al,' '
	stosb
	inc	bl
SepOk:
	mov	cx,dx
	inc	cx			; Include trailing CR
	cld
	rep	movsb
NoCpy:
	push	ss
	pop	ds
    assumes ds,data
	lea	di,PathBuffer.opFile
	movzx	edi,di
	mov	dword ptr [CRVMdata.VD_ProgName],edi
	mov	word ptr [CRVMdata.VD_ProgName+4],ds
	jmp	DOTheCreateSetInbuf

NtCmd:
    ;
    ; Check extension if enabled. This prevents Mr. Stupid USER via
    ;	a bogus PIF, or Mr. stupid WINAPP via WinExec API from running
    ;	a cookie which is not an executable
    ;
    ;	First, check if extension check is enabled
    ;
	push	ds
	mov	bx,SEG _CDATA
	mov	es,bx
	mov	ds,bx
    assumes es,cdata
    assumes ds,cdata
	mov	bx,cdataOffset szExtChk
	regptr	ptrExtChk,es,bx
	mov	ax,cdataOffset ProfileSect
	mov	cx,cdataOffset ProfileFile
	regptr	ptrFile,ds,cx
	regptr	ptrSec,ds,ax
    ;
    ; Default is ENABLED.
    ;
	cCall	GetPrivateProfileInt,<ptrSec,ptrExtChk,1,ptrFile>
	pop	ds
    assumes ds,data
    assumes es,nothing
	or	ax,ax			; Enabled?
	jz	short ExtOk		; No, ignore extension
	push	ss
	pop	es
	lea	di,PathBuffer.opFile	; ES:DI -> file to run
	call	GetExtension		; .BAT?
	jz	short ExtOk		; Yes, OK
	cmp	ax,'c.' 		; .COM?
	jne	short ChkExe		; No
	cmp	dx,'mo' 		; .COM?
	je	short ExtOk		; Yes, OK
ChkExe:
	cmp	ax,'e.' 		; .EXE?
	jne	short BadExt		; No
	cmp	dx,'ex' 		; .EXE?
	je	short ExtOk		; Yes, OK
BadExt:
	lea	si,PathBuffer
	mov	ss:[si.opXtra],05	; Set ACCESS denied error
	jmp	NotFound

ExtOk:
    ;
    ; App is the executable. EXEC name at PathBuffer.opFile (OEM CHAR SET)
    ;	cmd line at ParameterBlock.Exec0_com_line
    ;
	push	ss
	pop	ds
    assumes ds,data
	lea	di,PathBuffer.opFile
	movzx	edi,di
	mov	dword ptr [CRVMdata.VD_ProgName],edi
	mov	word ptr [CRVMdata.VD_ProgName+4],ds
	les	si,ParameterBlock
    assumes es,nothing
	les	si,es:[si+Exec0_com_line]
	movzx	esi,si
	mov	dword ptr [CRVMdata.VD_CmdLine],esi
	mov	word ptr [CRVMdata.VD_CmdLine+4],es
	jmp	DOTheCreate

DoBatch:
    assumes ds,nothing
    assumes es,nothing
	or	Exec_flags,EXEFL_IsBat
    ;
    ; Find COMSPEC in the environment and set executable name to that.
    ;
	call	GetComSpec
	movzx	esi,si
	mov	dword ptr [CRVMdata.VD_ProgName],esi
	mov	word ptr [CRVMdata.VD_ProgName+4],ds
    ;
    ; Build at InBuf the command string to feed to COMMAND via Create VM.
    ;	First, if CmdEnvSz, put in /e:size
    ;	then, " /c " the name of the app being EXECed (which is .BAT).
    ;	Then the command line arguments.
    ;
	push	ss
	pop	ds
    assumes ds,data
	push	ss
	pop	es
    assumes es,data

	cld
	sub	sp,128			; Need 128 byte buffer
	mov	di,sp			; ES:DI points at temp buffer
					;    for command line
	mov	al,' '
	stosb
	push	ds
	mov	ax,SEG _CDATA
	mov	ds,ax
    assumes ds,cdata
	test	[GlobalFlags],HaveCmdEnvSz
	jz	short BatNoEnv
	mov	ax,"e/"
	stosw
	mov	al,':'
	stosb
	mov	cx,5
	mov	si,cdataoffset CmdEnvSz
	xor	ah,ah
CpyEnvSz2:
	cld
	lodsb
	cmp	al,'0'
	jne	short StrChr
	or	ah,ah
	jz	short SkpChr
StrChr:
	mov	ah,al
	stosb
SkpChr:
	loop	CpyEnvSz2
	mov	al,' '
	stosb
BatNoEnv:
	pop	ds
    assumes ds,data
	mov	ax,"c/"
	stosw
	mov	al,' '
	stosb
	lea	si,PathBuffer.opFile	; DS:SI -> file to run
ex4b:	lodsb
	stosb
	or	al,al
	jnz	short ex4b
	dec	di			; Point at NUL
;;;;
;;;; This code used to be here, it loped off the extension (".BAT") because
;;;;	on DOS 3.X the command interpreter ignores the extension anyway.
;;;;	DOS 4.X, however, WILL pay attention to the extension if you specify
;;;;	it, so this code was removed to make DOS 4.X users happier. It doesn't
;;;;	cause problems to leave the extension on the name on DOS 3.X, it is
;;;;	just ignored....
;;;;
;;;;	    push    di
;;;;	    dec     di			    ; Point at last char
;;;;	    mov     cx,4
;;;;ChkExt:
;;;;	    cmp     byte ptr [di],'\'
;;;;	    jz	    short NoExt
;;;;	    cmp     byte ptr [di],'/'
;;;;	    jz	    short NoExt
;;;;	    cmp     byte ptr [di],':'
;;;;	    jz	    short NoExt
;;;;	    cmp     byte ptr [di],'.'
;;;;	    jz	    short KillExt
;;;;	    dec     di
;;;;	    loop    ChkExt
;;;;NoExt:
;;;;	    pop     di
;;;;	    jmp     short StrSPC
;;;;
;;;;KillExt:
;;;;	    pop     ax
;;;;StrSPC:
	mov	al,' '
	stosb
    ;
    ; Fill InBuf up with the command line NOTE: Some of it may already be
    ;  in InBuf (parms out of PIF file), this case is handled.
    ;
	lds	si,ParameterBlock
    assumes ds,nothing
	lds	si,[si+Exec0_com_line]
	lodsb				; Skip past/get count
	or	al,al			; No argument?
	jnz	short GotLin		; No
	dec	di			; Remove space we put on above
GotLin:
	mov	cx,sp
	add	cx,128
	sub	cx,di
	rep	movsb			; Tack EXEC com line onto
DOTheCreateSetInbuf:
	mov	si,sp			;  name built so far
	mov	di,dataOffset InBuf+1	; Final com line goes here
	push	ss
	pop	ds
    assumes ds,data
	mov	cx,128-1
	rep	movsb			; Transfer comline to Inbuf
	add	sp,128			; Done with temp buffer
	call	SetCount		; Set command line count
	mov	dword ptr [CRVMdata.VD_CmdLine],dataOffset InBuf
	mov	word ptr [CRVMdata.VD_CmdLine+4],ds

DOTheCreate:
	call	SetDirectory		; Check out initial dir
    ;
    ; Set up and call Create VM to start the VM
    ;
	lea	di,[CRVMdata.VD_Title]
	mov	si,dataOffset pifTitle
	mov	cx,PTITLELEN+1
	cld
	rep	movsb
	lea	di,[CRVMdata.VD_Title]
	regptr	OEMTitle,ds,di
	cCall	AnsiToOem,<OEMTitle,OEMTitle>
	mov	di,dataOffset CRVMdata
	mov	word ptr [di.VD_DrivePath+4],ds
	mov	dword ptr [di.VD_DrivePath],dataOffset pifInitialDir
	bt	[pifW386Flags],fNewFullScrBit	; Full screen?
	jc	short CheckPerm 		; Yes
	bts	[StatusFlags],fWindowedBit	; No, set as windowed
CheckPerm:
	bt	[pifW386Flags],fNewExclusiveBit ; Exclusive?
	jnc	short SetBk			; no
	bts	[StatusFlags],fExclAppBit
SetBk:
    ;
    ; HACK HACK HACK Sleaze. This is for a stupid Win 3.00
    ;	install program that runs a DOS box to run PKUNZIP. This
    ;	dos box runs on 3.00 even though its background bit is
    ;	not set!!!!!!!! We will SLEAZE in this same functionality
    ;	by checking for the bogus show parameter this app uses (SW_HIDE)
    ;	and set the background bit!!!! This hosebag app is: Thinx 1.1.
    ;
	cmp	[ShowParm],SW_HIDE
	je	short BackgroundSleaze
	bt	[pifW386Flags],fNewBackgrndBit	; Background?
	jnc	short SetCrF			; No
BackgroundSleaze:
	bts	[StatusFlags],fBackgroundBit
SetCrF:
	mov	eax,[StatusFlags]		; Get flags
	and	eax,DescMask			; Mask to shared bits
	shr	eax,DescSHFT
	mov	ecx,[pifW386Flags]		; Get other flags
	and	ecx,PifDescMask 		; Mask to shared bits
	or	eax,ecx 			; Combine shared bits
	cmp	dword ptr [di.VD_HotKeyBuf],0
	jz	short NoHotKey
	or	eax,VD_F_HasHotKey
NoHotKey:
	and	eax,NOT VD_F_ExitClose
	test	[pifMsFlags],fDestroy		; Close on exit?
	jz	short NoClsExt
	or	eax,VD_F_ExitClose
NoClsExt:
	test	Exec_flags,EXEFL_IsBat
	jz	short NotBat
	or	eax,VD_F_IsBatch
NotBat:
	mov	[di.VD_Flags],eax		; Set create bits
    ;
    ;  Set entry in PhysVMTable
    ;
	mov	si,SEG _CDATA
	mov	es,si
    assumes es,cdata
	mov	si,cdataOffset PhysVMTable
	mov	cx,MAX_PHYS_VM
Ploop:
	cmp	es:[si.Phys_VM_Whnd],0
	jz	short SetPent
	add	si,SIZE Phys_VM_Ent
	loop	Ploop
XerrMMM:
	mov	eax,exec_not_enough_memory
	mov	[ExitCode],VMDA_EXIT_NoMem
	jmp	ErrorRet

SetPent:
	mov	cx,[hTTYwnd]
	mov	es:[si.Phys_VM_Whnd],cx
	mov	es:[si.Phys_VM_SS],ss
	mov	eax,[StatusFlags]
	mov	es:[si.Phys_VM_Flags],eax
	push	es
	cCall	GetCurrentTask		; Current task (me) in ax
	pop	es
	mov	es:[si.Phys_VM_TaskHnd],ax
	mov	[ThisPhysEnt],si
	inc	[NumOldApps]
    ;
    ; If paging is off, we want to do a global compact before trying
    ;	the create VM.
    ;
	test	[GlobalFlags],NoPaging	; Paging OFF?
	jz	short NoPreCompact	; No, do not pre compact
	bts	[StatusFlags2],fDoneCmpctBit
	xor	eax,eax
	dec	eax
	cCall	GlobalCompact,<eax>
    assumes es,nothing
NoPreCompact:
    ;
    ; We want to make sure Windows (KERNEL/USER) is in a "happy" state.
    ;	Also we want to get a chance to process Hot Key related stuff
    ;	prior to creating the VM.
    ;
	cCall	Yield
	cCall	Yield
    ;
    ; Save the offset parts of these two FWORD pointers in the create
    ;	structure in case we need to retry the create after a post
    ;	compact (see below).
    ;
	mov	eax,dword ptr [di.VD_ProgName]
	mov	ProgOffSav,eax
	mov	eax,dword ptr [di.VD_CmdLine]
	mov	CmdOffSav,eax
TryAgain:
    ;
    ; There is a little current drive/dir problem in the case where the
    ;	initial directory is NUL. In this case, the initial drive/dir
    ;	is going to be copied from the SYS VM by the following Create_VM
    ;	call. The problem is that the current drive/dir might not be
    ;	set to OUR drive/dir. KERNEL only sets the drive/dir to ours
    ;	when it needs to. All of the Yield/FlushMessageDDE stuff we
    ;	did during our init yielded control to other apps which may
    ;	have changed the SYS VM current drive/dir to some other
    ;	Windows app's drive/dir. The INT 21h call below makes sure that
    ;	KERNEL has set the SYS VM drive/dir to OUR drive dir so that
    ;	the Create_VM will copy the correct current drive/dir.
    ;	We do this even if the initial directory is not NUL because
    ;	if the initial DIR is on a different drive than the one drive
    ;	that KERNEL does the current dir management on for us, we still
    ;	want that other drive's current dir set to the proper one for US.
    ;
    ;	All we need to do is make the "Get Current Disk" INT 21h call,
    ;	AH == 19h. This call trips the KERNEL "restore my DOS state"
    ;	code in the KERNEL INT 21h hook because it is a call < 29h.
    ;	See label maybe_restore_disk: in I21ENTRY.ASM of KERNEL.
    ;
	mov	ax,1900h		; Poke KERNEL to restore our state
	int	21h
	push	ss
	pop	es			; ES:DI  -> Create data
	movzx	edi,di			; ES:EDI -> Create data
	mov	edx,SHELL_Crt_VM
	call	[ShellCallAddr]
	jnc	short GotVM
	mov	[ExitCode],VMDA_EXIT_NoMem
	bts	[StatusFlags2],fDoneCmpctBit ; Already compacted?
	jc	ErrorRet		; Yes, error
	cmp	eax,VDAE_CrtNoMsg	; Special no error form
	je	ErrorRet		; Yes, too late, hosed
    ;
    ; If this is an out of memory error, do a compact and try again.
    ;
	cmp	eax,8			; General no mem form?
	je	short TryPostCompact	; Yes
	cmp	eax,VDAE_InsMemV86	; Extended no mem form?
	jb	ErrorRet		; No.
	cmp	eax,VDAE_InsMemDev	; Extended no mem form?
	ja	ErrorRet		; No.
TryPostCompact:
	xor	eax,eax
	dec	eax
	cCall	GlobalCompact,<eax>
    ;
    ; The SHELL VxD "relocates" the offset part of the FWORD VD_ProgName,
    ;	VD_CmdLine, and VD_DrivePath pointers to FLAT addresses, we need
    ;	to fix them back up before trying the create again.
    ;
	mov	eax,ProgOffSav
	mov	dword ptr [di.VD_ProgName],eax
	mov	eax,CmdOffSav
	mov	dword ptr [di.VD_CmdLine],eax
	mov	dword ptr [di.VD_DrivePath],dataOffset pifInitialDir
	jmp	short TryAgain

GotVM:
	mov	[ThisVM],eax
	mov	bx,SEG _CDATA
	mov	es,bx
	mov	si,[ThisPhysEnt]
	mov	es:[si.Phys_VM_VMHand],eax
	call	BeginExecution		; Set up WINOLDAP execution environment
	bts	[StatusFlags],CreatedBit; App not exists
	call	SetPhysState		; Set phys state bits
	call	ProcessMessage		; Go into message loop
IFDEF DEBUG
Dxyyy:
	mov	esi,codeOffset BadRetMess
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	mov	eax,exec_bad_format
	mov	[ExitCode],VMDA_EXIT_NoFile
	jmp	short ErrorRet

BadRetMess db	  "ProcessMessage RETURNED!!!",0
ENDIF
	mov	eax,exec_bad_format
	mov	[ExitCode],VMDA_EXIT_NoFile
	jmp	short ErrorRet

NoErrorRet:
	mov	ax,-1			; No error
	jmp	short QuitReturn

    ;
    ;  All errors return through this point
    ;
ErrorRet:
    assumes ds,nothing
    assumes es,nothing
	push	ss
	pop	ds
assumes ds,data
	test	eax,0FFFF0000h		; Extended error?
	jz	short NormError 	; No
	call	ShowErrorExtended	; Show the error
	jmp	short QuitReturn

NormError:
	call	ShowError		; show the error
QuitReturn:
    assumes ds,nothing
    assumes es,nothing
	push	ss
	pop	ds
    assumes ds,data
	bts	[StatusFlags],TerminateBit ; Mark app as terminated
cEnd

;**
;
; IsCommandCom - Is the program at PathName exactly - "COMMAND.COM"
;		 or "X:COMMAND.COM"
;
;   NOTE: We have to deal with the x: because of the code up above
;	  ex4a: which will tack on a drive letter out of a PIF file.
;
; ENTRY:
;	PathName contains name of program to check
;	BP is frame pointer from MyWinExec
; EXIT:
;	Zero set
;	    File at PathName is "COMMAND.COM",0 or "x:COMMAND.COM",0
;	Zero Re-set
;	    File at PathName is NOT "COMMAND.COM",0 or "x:COMMAND.COM",0
; USES:
;	ALL but DS,SS,BP
;
IsCommandCom:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	push	ds
	les	di,Pathname
	cmp	byte ptr es:[di+1],':'
	jne	short NoDrive
	mov	al,byte ptr es:[di]
	or	al,20h
	cmp	al,'a'
	jb	short NoDrive
	cmp	al,'z'
	ja	short NoDrive
	add	di,2
NoDrive:
	mov	ax,SEG _CDATA
	mov	ds,ax
    assumes ds,cdata
	mov	si,cdataOffset szCommand
	mov	cx,7+1+3+1
	cld
	repe	cmpsb
	pop	ds
	ret
ifdef	DBCS
;---------------------------------------------------------------------
;Find the end of string and returns the char type of the the last char
;
;   ENTRY:  es:di point to the head of string
;   EXIT:   CF = 1 if the last char is a SBCS char
;	    CF = 0 if the last char is a DBCS char
;	    es:di points to the null byte of the string
;   USE:    ax,di
;   REFERENCED: IsDBCSLeadByte
;----------------------------------------------------------------------
cProc	FindEndOfString,<NEAR,PUBLIC>
cBegin
	push	dx
	push	bx
	xor	dl,dl			;0 if the last char is SBCS
					;1 if the last char is DBCS
FEOS_01:
	mov	al,es:[di]		;
	or	al,al			;
	je	short FEOS_02		;
	inc	di			;
	cCall	IsDBCSLeadByte,<ax>	; BX was  destroied
	xor	dl,dl			;preset to SBCS
	or	ax,ax			;ax<>0 if DBCS lead byte
	jz	short FEOS_01		;
	inc	di			;skip the 2nd byte
	mov	dl,1			;we got a DBCS char
	jmp	short FEOS_01
FEOS_02:
	sub	dl,1			;make up the CF
	pop	bx
	pop	dx

cEnd
endif	;DBCS

sEnd	code
end
