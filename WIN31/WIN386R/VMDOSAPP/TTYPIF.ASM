;-------------------------------------------------------------------------
;
; MODULE TTYPIF.ASM - Routines for processing PIF files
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
	include pifoff.inc
	include wshelloc.inc
	include vmda.inc
	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA
createSeg _INIT,INIT,BYTE,PUBLIC,CODE

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	AnsiUpper
externFP	GetProfileInt
externFP	OpenFile
externFP	OemToAnsi
externFP	DoEnvironmentSubst
externFP	_lread
externFP	_lopen
externFP	_lclose
externFP	_llseek
ifdef	DBCS
externFP	IsDBCSLeadByte
endif

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	ZeroTerminate
externNP	GetPureName
externNP	SetCount
externNP	GetExtension

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externB 	pifPathname	; Name of program
externW 	pifSysMem	; Behavior
externB 	pifBehavior	; Behavior
externB 	pifFlags	; Behavior
externB 	pifMsFlags	; Behavior
externB 	pifTitle	; Title of program
externB 	pifInitialDir	; Initial dir
externD 	pifW386Flags	; even more flags
externB 	InBuf		; Buffer
externB 	CRVMdata	; Craete VM data structure
externB 	ExitCode	; Exit code

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

externB 	szComp		; WIN.INI string for behavior
externB 	szPif		; PIF directory and PIF extension
externB 	szMemory	; WIN.INI string for memory values

sEnd	cdata

sBegin	code
	assumes cs,code


	public	CallSetCountFromInit
	public	CallGetPureNameFromInit
	public	CallGetExtensionFromInit

;**
;
; CallSetCountFromInit - Call SetCount from the INIT segment
;
; ENTRY:
;	none
; EXIT:
;	see setcount
; USES:
;	C Standard
;
cProc  CallSetCountFromInit,<FAR,PUBLIC>

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	call	SetCount
cEnd

;**
;
; CallGetPureNameFromInit - Call GetPureName from the INIT segment
;
; ENTRY:
;	none
; EXIT:
;	see GetPureName
; USES:
;	C Standard
;
cProc  CallGetPureNameFromInit,<FAR,PUBLIC>

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	call	GetPureName
cEnd

;**
;
; CallGetExtensionFromInit - Call GetExtension from the INIT segment
;
; ENTRY:
;	see GetExtension
; EXIT:
;	see GetExtension
; USES:
;	see GetExtension
;
cProc  CallGetExtensionFromInit,<FAR,PUBLIC>

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	call	GetExtension
cEnd

sEnd	code


sBegin	init
	assumes cs,init

	public	OpenPifFile
	public	GetUserPro
	public	GetDatum

stdsig		db	STDHDRSIG
w386sig 	db	W386HDRSIG
szPifDefault	db	"_DEFAULT.PIF",0 ; default PIF file name.

;**
;
; GetPIFData - Set app pif info from PIF file
;
; ENTRY:
;	DS = Data of app to set PIF data for
;	InBuf filled with parms (first byte of InBuf != 0) or empty
;	    (first byte of InBuf == 0).
; EXIT:
;	AX != 0
;	    No PIF, do not run app, ax is error message to display
;	AX == 0
;	    PIF variables in app DS set (defaults if no PIF)
;	    If InBuf was empty (first byte of InBuf == 0) on entry
;		InBuf will be filled from PIF file
;		  If parms, first byte of InBuf > 0, <-1
;		  If no parms, Inbuf filled with NUL command line, first byte == 1
;		  If need Dialog for parms, first byte of InBuf == -1
; USES:
;	ALL but DS,SS,BP
;
cProc	GetPIFData,<PUBLIC,NEAR>,<si,di>

	ParmD	lpParms 			; Name of "program"

	LocalW	SaveExtPtr
	LocalB	orgPif				; STorage for original PIF bits
	LocalV	BasicTitle,128
.erre  (PTITLELEN+1) LE 128

cBegin
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	al,[pifBehavior]		; save this
	mov	orgPif,al
    ;
    ; Set default PIF parameters for case of run with defaults if no PIF
    ;  or for run from WIN.INI parametrs
    ;
    ;	Swap all vectors, 0-FF				    IGNORED ANYWAY
    ;	Do not destroy window on exit (fDestroy=0)
    ;	Does not use COM1 or COM2 (fCOM1=fCOM2=0)	    IGNORED ANYWAY
    ;	No parameters (fParam=0)
    ;	No initial Directory
    ;	Caption = name of executable
    ;	Is swappable (fSwap=1)				    IGNORED ANYWAY
    ;	Full Screen (fScreen=1) 			    OLD SETTING
    ;	Not Physical (fKeyboard=fResident=fNoSwitch=0)	    OLD SETTING
    ;	Close Window on exit (fDestroy)
    ;	fForeground=0					    IGNORED ANYWAY
    ;	f8087=0 					    IGNORED ANYWAY
    ;	Grabs allowed (fNoGrab=0)			    IGNORED ANYWAY
    ;	Text mode grabs/exchange (fGraphics=0,pifSysMem=7)
    ;	Extra W386 flags   = full screen		      NEW SETTINGS
    ;			     Polling detect
    ;			     Not exclusive
    ;			     Not background
    ;			     Fast Paste
    ;	Extra W386 flags 2 = Text Emulate
    ;			     No trap Text
    ;			     No trap Low Res graphics
    ;			     Text Mode
    ;	No hot key
    ;	Minimum Xms = 0
    ;	Minimum EMS = 0
    ;	Maximum Xms = 1024
    ;	Maximum EMS = 1024
    ;	FPriority = DEFAULT_PRIORITY
    ;	BPriority = DEFAULT_PRIORITY/2
    ;
	mov	[pifFlags],fSwap		; default = switchable
	mov	[pifSysMem],7			; default = swap text
	mov	[pifW386Flags],fNewFullScr + fPollingDetect + fINT16Paste   ; default = full screen + polling detect + Fast Paste
	mov	[CRVMdata.VD_Flags2],fVidTxtEmulate + fVidNoTrpTxt + fVidNoTrpLRGrfx + fVidTextMd
	mov	[pifBehavior],fScreen		; default = full screen (old)
	xor	ax,ax
	push	ds
	pop	es
	mov	di,dataOffset CRVMdata.VD_HotKeyBuf ; default = no hot key
	mov	cx,MAXHKYINFOSIZE
	cld
	rep	stosb
	mov	[CRVMdata.VD_MinXMSMem],ax	; Default MIN is 0
	mov	[CRVMdata.VD_MinEMSMem],ax	; Default MIN is 0
	mov	[pifInitialDir],al		; default = no initial dir
	mov	[pifMsFlags],fDestroy		; default Close on exit
	mov	ax,1024
	mov	[CRVMdata.VD_MaxXMSMem],ax	; Default MAX is 1024
	mov	[CRVMdata.VD_MaxEMSMem],ax	; Default MAX is 1024
	mov	[CRVMdata.VD_FPriority],DEFAULT_PRIORITY
	mov	[CRVMdata.VD_BPriority],DEFAULT_PRIORITY/2
    ;
    ; Memory size and behavior can be set from WIN.INI for defaults
    ;
	mov	di,SEG _CDATA
	mov	ds,di
    assumes ds,cdata
	mov	di,cdataOffset szMemory
	xor	ax,ax
	dec	ax				; Default = ???? (-1)
	call	GetUserPro
	mov	[CRVMdata.VD_MinMem],0		; default = ?????
	mov	[CRVMdata.VD_MaxMem],ax 	; default = Size from WIN.INI
						;     -1 if no setting

	xor	ax,ax				; default = Display
	mov	di,cdataOffset szComp
	call	GetUserPro
	push	ss
	pop	ds
    assumes ds,data
	or	ax,ax				; compatible?
	jz	short gpf2			; No, leave as display
	mov	[pifBehavior],0 		; mark as Window
    ;
    ; Look for PIF file
    ;
gpf2:
	cCall	AnsiUpper,<lpParms>		; convert file name to upper
	les	di,lpParms			; point to name
	cCall	CallGetPureNameFromInit 	; don't want dir stuff
    ;
    ; Transfer the application name into pifTitle
    ;	and point at the extension
    ;	NOTE THAT THIS NAME IS IN ANSI CHAR SET
    ;
	mov	si,dataOffset pifTitle		; default = Application name
	mov	bx,si				; pointer to '.'
	mov	cx,di
gpf3:
	mov	al,es:[di]			; get a char
	mov	[si],al 			; store name
	inc	di
	inc	si
	cmp	al,'.'				; To extension yet?
	jnz	short gpf5			; No
	mov	bx,si				; BX -> extension in pifTitle
	mov	cx,di				; CX -> extension in input name
gpf5:
	or	al,al				; end of name?
	jnz	short gpf3			; no, continue
    ;
    ; If running PIF, have exact name to look for
    ;
	cmp	byte ptr [bx],'P'
	jnz	short gpfp			; Not .PIF
	cmp	word ptr [bx+1],'FI'
	jnz	short gpfp			; Not .PIF
    ;
    ; The "exec name" we have been passed is a PIF file. If there is
    ;	any additional path type stuff (drive letter or path seps) in
    ;	the name, we are DONE and do not want to do any furthur "name
    ;	mucking" because we have been given a rather explicit name.
    ;
	mov	di,OFF_lpParms			; point to start of name
	cmp	byte ptr es:[di+1],':'		; Drive letter speced?
	je	short HaveExplicitPIF		; Yes, we have an explicit PIF
CheckPSep:
	mov	al,byte ptr es:[di]
	inc	di
IFDEF DBCS
	push	ax
	push	bx
	push	cx
	cCall	IsDBCSLeadByte,<ax>
	or	ax,ax				;is DBCS lead byte?
	pop	cx
	pop	bx
	pop	ax
	jz	short iup0			;no, not DBCS lead byte
	inc	di				;yes, skip 2nd byte
	jmp	short iup1
ENDIF
iup0:
	cmp	al,'/'				; Path sep?
	je	short HaveExplicitPIF		; Yes, we have an explicit PIF
	cmp	al,'\'                          ; Path sep?
	je	short HaveExplicitPIF		; Yes, we have an explicit PIF
iup1:
	cmp	di,cx
	jb	short CheckPSep
TryFind:
	mov	si,bx				; Pointer to extension in pifTitle
	mov	di,cx				; Pointer to extension in lpParm
	jmp	short gpf8			; Go get it

HaveExplicitPIF:
	mov	SaveExtPtr,cx			; Save the extn pntr to lpParms
	push	ss
	pop	es
	lea	di,BasicTitle
	lds	si,lpParms			; point to name
	cld
MvNm:
	lodsb
	stosb
	or	al,al
	jnz	short MvNm
	push	ss
	pop	ds				; DS = Data
	lea	di,BasicTitle			; DS:DI -> name
	mov	cx,1				; do not look in application dir
	push	bx
	call	OpenPifFile
	pop	bx
	mov	cx,SaveExtPtr
	test	ax,8000h			; High bit set means cant open...
	jnz	short TryFind			; Hmm couldn't find it,
						;    look some more
	mov	si,bx				; Pntr to extension in pifTitle
	mov	bx,ax				; Handle to BX
	jmp	gpf8p				; Have PIF file

    ;
    ; EXEC name is not .PIF
    ;
gpfp:
	push	bx				; Save extension pointers
	push	cx

	push	ds
	pop	es
    assumes es,data
    ;
    ; Transfer name from pifTitle to pifPathname
    ;
	mov	si,dataOffset pifTitle
	mov	di,dataOffset pifPathname	; set pathname
	cld
gpfl:
	lodsb
	stosb
	or	al,al
	jnz	short gpfl
    ;
    ; See if there is info in WIN.INI for this app
    ;
	mov	ax,-1
	mov	di,dataOffset pifTitle
	call	GetUserPro
    assumes es,nothing
	pop	di			; Pointer to extension in lpParm
	pop	si			; Pointer to extension in pifTitle
	cmp	ax,-1			; WIN.INI info?
	jz	short gpf8		; No
    ;
    ; There is a WIN.INI entry for this apps behavior
    ;
	mov	[CRVMdata.VD_MinMem],0	; Assume we don't know
	mov	[CRVMdata.VD_MaxMem],-1
	mov	[pifBehavior],0 	; say its a Window guy
	cmp	ax,1			; special Load and stay resident flag?
	jz	short gpf7		; yes, just return
	mov	[CRVMdata.VD_MinMem],ax ; Set mem fields to value from WIN.INI
	mov	[CRVMdata.VD_MaxMem],ax
gpf7:
	mov	byte ptr [si-1],0	; set program title to name without extension
	jmp	gpf12			; all done, OK.

gpf8:
	mov	SaveExtPtr,di		; Save the extension pointer into lpParms
	push	ss
	pop	ds			; DS = Data
    assumes ds,data
    ;
    ; Look for PIF file
    ;	 si -> extension in pifTitle
    ;
	mov	word ptr [si],'IP'	; name at pifTitle is .PIF
	mov	word ptr [si+2],'F'
	mov	di,dataOffset PifTitle
	xor	cx,cx			; Look in application dir too
	call	OpenPifFile
	mov	bx,ax			; Handle to BX
	test	ax,8000h		; High bit set means cant open...
	jz	short gpf8p		; Have PIF file
	cmp	ax,msgNoFile		; Errors other than this are fatal
	jne	gpf13Fail
GetDefaultPif:
    ;
    ; If EXEC name is .PIF we FAIL. Don't want to check for _default.pif if
    ;	execing a PIF file.
    ;
	les	di,lpParms
	cCall	CallGetExtensionFromInit
	cmp	ax,'p.' 		; same for PIF
	mov	ax,msgNoFile		; Recover correct error message ID
	jne	short gpfpx
	cmp	dx,'fi'
	je	gpf13Fail		; always return failure when execing PIF
					;  without checking _default.pif
gpfpx:
    ;
    ; Couldn't find <name>.PIF file, EXEC name is NOT .PIF.
    ; Can we find _DEFAULT.PIF?
    ; First, we copy THIS filename to the stack (in DATA seg)..
    ;
	push	si			; -> extension in pifTitle
	mov	si,initOffset szPifDefault
	sub	sp,14			; reserve space for filename on
	mov	di,sp			; stack. save it for later..
	push	ds			; save DS, and
	push	ss			; set up ES = DS,
	pop	es
	push	cs			; and DS = CS.
	pop	ds
    assumes ds,init
	cld				; copy UP!
PifDefLoop:				; copy filename to Data seg.
	lodsb				; get a byte [DS:SI]
	stosb				; store it [ES:DI] (even a 0-byte)
	or	al,al			; check for 0-terminate
	jnz	PifDefLoop		; if not, get next byte
	pop	ds			; restore DS
    assumes ds,data

    ; Now, we try to open _DEFAULT.PIF in PIF directory or OpenFile path..

	mov	di,sp			; set DS:DI -> "DEFAULT.PIF"
	mov	cx,1			; do not look in application dir
	call	OpenPifFile
	add	sp,14			; restore stack pointer
	pop	si			; -> extension in pifTitle
	mov	bx,ax			; Handle to BX
	test	ax,8000h		; High bit set means cant open...
	jz	short gpf8p		; Have PIF file
	cmp	ax,msgNoFile		; Errors other than this are fatal
	jne	gpf13Fail
    ;
    ; No PIF file,
    ; we will run with current defaults.
    ;
gpfw:
    ;
    ; Run with current settings, Title is name without extension
    ;
gpfu:
	mov	byte ptr [si-1],0	; set program title
	jmp	gpf12

    ;
    ; Found PIF file, set up vars. First make sure it IS a PIF file.
    ;  if it is not a PIF file, run with current settings.
    ;  SI -> extension in pifTitle
    ;  BX = handle of PIF file
    ;
gpf8p:
	mov	byte ptr [si-1],0	; set program title to name without ext
	xor	cx,cx
	xor	dx,dx
	regptr	seekoff,cx,dx
	push	bx
	cCall	_llseek,<bx,seekoff,2>	; get file length
	pop	bx
	or	dx,dx
	jnz	gpf8a			; Error, file way to big
	cmp	ax,NEWPIFLEN		; Possible new PIF file?
	jbe	OLDPif			; No
	push	ax
	mov	dx,stdpifext
	sub	sp,SIZE PIFEXTHEADER
	mov	di,sp
	mov	cx,SIZE PIFEXTHEADER
	call	GetDatum
	mov	dx,LASTHEADERPTR
	jc	short FinishScan
	cmp	ax,cx
	jb	short FinishScan
	push	ss
	pop	es
	push	cs
	pop	ds
    assumes ds,init
    assumes es,data
	mov	si,initOffset stdsig
	mov	ax,di
	add	di,extsig
	mov	cx,PIFEXTSIGSIZE
	cld
	repe	cmpsb
	mov	dx,LASTHEADERPTR
	jnz	short FinishScan
	mov	di,ax
	jmp	short CheckHeader

NextExtension:
    assumes ds,init
    assumes es,data
	mov	dx,es:[di.extnxthdrfloff]
	cmp	dx,LASTHEADERPTR
	jz	short FinishScan
	mov	di,sp
	mov	cx,SIZE PIFEXTHEADER
	push	ds
	push	ss
	pop	ds
	call	GetDatum
	pop	ds
	mov	dx,LASTHEADERPTR
	jc	short FinishScan
	cmp	ax,cx
	jb	short FinishScan
CheckHeader:
	mov	si,initOffset w386sig
	mov	ax,di
	add	di,extsig
	mov	cx,PIFEXTSIGSIZE
	cld
	repe	cmpsb
	mov	di,ax
	jnz	short NextExtension
	mov	dx,LASTHEADERPTR
	cmp	es:[di.extsizebytes],SIZE PIF386EXT
	jnz	short FinishScan
	mov	dx,es:[di.extfileoffset]
FinishScan:
    assumes ds,nothing
	add	sp,SIZE PIFEXTHEADER
	pop	ax		; Recover file size
	push	ss
	pop	ds		; DS = Data
    assumes ds,data
	cmp	dx,LASTHEADERPTR; Found extensions?
	jz	short OLDPif	; No
NEWPif:
	push	dx		; Save file offset of Win386 extensions
    ;
    ; Get MAX and MIN memory values and priority
    ;
	add	dx,pfW386maxmem
	mov	di,dataOffset CRVMdata.VD_MaxMem
	mov	cx,16

.erre pfW386minmem EQ pfW386maxmem+2
.erre PfFPriority  EQ pfW386minmem+2
.erre PfBPriority  EQ PfFPriority+2
.erre PfMaxEMMK    EQ PfBPriority+2
.erre PfMinEMMK    EQ PfMaxEMMK+2
.erre PfMaxXmsK    EQ PfMinEMMK+2
.erre PfMinXmsK    EQ PfMaxXmsK+2

.erre VD_MinMem    EQ VD_MaxMem+2
.erre VD_FPriority EQ VD_MinMem+2
.erre VD_BPriority EQ VD_FPriority+2
.erre VD_MaxEMSMem EQ VD_BPriority+2
.erre VD_MinEMSMem EQ VD_MaxEMSMem+2
.erre VD_MaxXMSMem EQ VD_MinEMSMem+2
.erre VD_MinXMSMem EQ VD_MaxXMSMem+2

	call	GetDatum
    ;
    ; Get extra flags
    ;
	pop	dx
	push	dx
	mov	di,dataOffset pifW386Flags
	add	dx,PfW386Flags
	mov	cx,4
	call	GetDatum
	pop	dx
	push	dx
	mov	di,dataOffset CRVMdata.VD_Flags2
	add	dx,PfW386Flags2
	mov	cx,4
	call	GetDatum
    ;
    ; Get initial command line, set prompt if '?'. Line to InBuf
    ; If there already is a command line, don't get PIF one
    ;
	pop	dx
	push	dx
	mov	di,dataOffset InBuf+2	; point at command line...
	cmp	byte ptr [di-2],0	; anything there?
	jnz	short gpf10a		; yes, don't get default
	add	dx,W386INITIALCOM
	mov	cx,COMMAX
	call	GetDatum
	call	ZeroTerminate
	push	bx
	regptr	EnvStPtr,ds,di
	cCall	DoEnvironmentSubst,<EnvStPtr,(COMMAX+1)>
	pop	bx
	cmp	byte ptr [di],'?'	; command line supplied?
	jnz	short gpf9a		; yes, go proccess it
	mov	byte ptr [di-2],-1	; indicate we need a command line
	jmp	short gpf10a

gpf9a:	mov	byte ptr [di-1],' '
	push	bx			; save file handle
	cCall	CallSetCountFromInit	; Set length count
	pop	bx
gpf10a:
    ;
    ; Get the hot key
    ;
	pop	dx
	mov	di,dataOffset CRVMdata.VD_HotKeyBuf
	add	dx,PfHotKeyScan
	mov	cx,MAXHKYINFOSIZE
	call	GetDatum
	jmp	OLDNEWCommon	; continue, get common info

OLDPif:
	cmp	ax,2*OLDPIFLEN	; reasonable size?
	jb	short gpf8b	; yes, continue
    ;
    ; PIF file is wrong length, run with current settings
    ;
gpf8a:
	jmp	gpf11
    ;
    ; Suck out PIF variables
    ;
gpf8b:
    ;
    ; Get screen exchange types
    ;
	mov	dx,SYSTEMMEM
	mov	di,dataOffset pifSysMem
	mov	cx,2
	call	GetDatum
    ;
    ; Get behavior bits
    ;
	mov	dx,BEHAVBYTE
	mov	di,dataOffset pifBehavior
	mov	cx,2				; get behavior and system

;;;; Can't do this check on an external
;;;;.erre (dataOffset pifFlags) EQ (dataOffset pifBehavior)+1
.erre SYSTEMFLAGS EQ BEHAVBYTE+1

	call	GetDatum
    ;
    ; Get MSFLAGS
    ;
	mov	dx,MSFLAGS
	mov	di,dataOffset pifMsFlags
	mov	cx,1
	call	GetDatum
    ;
    ; Get MAX and MIN memory
    ;
	mov	dx,MAXMEMWORD
	mov	di,dataOffset CRVMdata.VD_MaxMem
	mov	cx,4

.erre MINMEMWORD   EQ MAXMEMWORD+2
.erre VD_MinMem    EQ VD_MaxMem+2

	call	GetDatum
    ;
    ; Get initial command line, set prompt if '?'. Line to InBuf
    ; If there already is a command line, don't get PIF one
    ;
	mov	di,dataOffset InBuf+2	; point at command line...
	cmp	byte ptr [di-2],0	; anything there?
	jnz	short gpf10		; yes, don't get default
	mov	dx,INITIALCOM
	mov	cx,COMMAX
	call	GetDatum
	call	ZeroTerminate
	push	bx
	regptr	EnvStPtr,ds,di
	cCall	DoEnvironmentSubst,<EnvStPtr,(COMMAX+1)>
	pop	bx
	cmp	byte ptr [di],'?'	; command line supplied?
	jnz	short gpf9		; yes, go proccess it
	mov	byte ptr [di-2],-1	; indicate we need a command line
	jmp	short gpf10

gpf9:	mov	byte ptr [di-1],' '
	push	bx			; save file handle
	cCall	CallSetCountFromInit	; Set length count
	pop	bx
gpf10:
    ;
    ; Cook old PIF file behavior into our internal representation
    ;
	mov	al,[PifBehavior]
	and	al,fScreen+fKeyboard+fForeground+f8087
	mov	ah,[PifMsFlags]
	and	ah,fNoGrab+fNoSwitch+fGraphics+fResident
	or	al,ah
	mov	[PifBehavior],al
	and	[pifW386Flags],NOT(fNewBackgrnd+fNewExclusive+fNewFullScr)
	test	al,fResident		; Background?
	jz	short SetCrF		; No
	bts	[pifW386Flags],fNewBackgrndBit
SetCrF:
	test	al,FullScreenBits	; Full screen?
	jz	short CheckPerm 	; no
	bts	[pifW386Flags],fNewFullScrBit
CheckPerm:
	test	al,PhysBits		; Exclusive?
	jz	short SetXchg		; no
	bts	[pifW386Flags],fNewExclusiveBit
SetXchg:

OLDNEWCommon:
    ;
    ; Get MSFLAGS
    ;
	mov	dx,MSFLAGS
	mov	di,dataOffset pifMsFlags
	mov	cx,1
	call	GetDatum
    ;
    ; Get program name
    ;
	mov	dx,PPATHNAME
	mov	di,dataOffset pifPathname
	mov	cx,PPATHLEN
	call	GetDatum
	call	ZeroTerminate
	push	bx
	regptr	EnvStPtr,ds,di
	cCall	DoEnvironmentSubst,<EnvStPtr,(PPATHLEN+1)>
	pop	bx
    ;
    ; Get initial directory
    ;
	mov	dx,INITIALDIR
	mov	di,dataOffset pifInitialDir
	mov	cx,PATHMAX
	call	GetDatum
	call	ZeroTerminate
	push	bx
	regptr	EnvStPtr,ds,di
	cCall	DoEnvironmentSubst,<EnvStPtr,(PATHMAX+1)>
	pop	bx
    ;
    ; Get program Title
    ;
	lea	di,BasicTitle
	push	ss
	pop	es
	mov	si,dataOffset pifTitle
	mov	cx,PTITLELEN
	cld
	rep	movsb
	xor	al,al
	stosb
	mov	dx,PTITLE
	mov	di,dataOffset pifTitle
	mov	cx,PTITLELEN
	call	GetDatum
	call	ZeroTerminate
	push	bx
	regptr	EnvStPtr,ds,di
	cCall	DoEnvironmentSubst,<EnvStPtr,(PTITLELEN+1)>
	pop	bx
	cmp	[pifTitle],0		; Zero length title?
	jz	short RestBasicTitle	; Yes, restore title based on executeable name
	push	bx
	mov	di,dataOffset pifTitle
	regptr	ANSITitle,ds,di
	cCall	OemToAnsi,<ANSITitle,ANSITitle>
	pop	bx
	jmp	short gpf11

gpf13Fail:
	mov	[ExitCode],VMDA_EXIT_NoFile
	jmp	short gpf13

    ;
    ; PIF file had no title in it. Restore basic title (already in ANSI).
    ;
RestBasicTitle:
	lea	si,BasicTitle
	push	ds
	pop	es
	mov	di,dataOffset pifTitle
	mov	cx,PTITLELEN+1
	cld
	rep	movsb
gpf11:
	cCall	_lclose,<bx>		; close the file
gpf12:
	xor	ax,ax			; return OK
gpf13:
cEnd

;**
;
; OpenPifFile - Look for PIF file in various system places
;
;   look along the OpenFile path then in the application directory
;
; ENTRY:
;	SS = DS
;	SS:BP -> GetPIFData stack frame CALLABLE ONLY FROM GetPIFData
;	DS:DI -> Name of PIF file
;	CX == 0 if also look in application dir
;	CX != 0 if DO NOT look in application dir
; EXIT:
;	High bit of AX set
;	    Could not find PIF file, AX is error message ID
;	High bit of AX clear
;	    AX is handle of open PIF file
; USES:
;	ALL but DS,SS,SI,DI,CX,BP
;
OpenPifFile:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	cx			; Save look in app dir flag
	sub	sp,128			; create 128 byte buffer
	mov	bx,sp
	regptr	pFile,ds,di
	regptr	ssbx,ss,bx
	cCall	OpenFile,<pFile,ssbx,(OF_READ+OF_SHARE_DENY_NONE)>
	mov	bx,sp
	mov	bx,ss:[bx.opXtra]	; Get possible DOS error code
	add	sp,128			; blow away 128 byte buffer
	pop	cx
	cmp	ax,-1			; Did we find it?
	jnz	short opfx		; yes, done
.erre msgNoAccess  AND 8000h
.erre msgNoHandles AND 8000h
.erre msgNoFile    AND 8000h
.erre msgShare	   AND 8000h
	mov	ax,msgNoAccess
	cmp	bx,5
	je	short GotErr
	mov	ax,msgNoHandles
	cmp	bx,4
	je	short GotErr
	mov	ax,msgShare
	cmp	bx,32
	je	short GotErr
	mov	ax,msgNoFile		; Others get not found error
GotErr:
	or	cx,cx			; Look in app dir?
	jnz	short opfx		; No, return failure
	cmp	ax,msgNoFile		; Only this error lets us go on
	jne	short opfx		; Return failure
LookInAppDir:
	push	ds
	push	di			; Don't blast these
	push	si
	push	cx
	lds	si,lpParms
    assumes ds,nothing
	mov	di,SaveExtPtr		; extension pointer into lpParms
	push	word ptr [di]		; Save original extension
	push	word ptr [di+2]
	mov	word ptr [di],'IP'	; Change extension to .PIF
	mov	word ptr [di+2],'F'
	regptr	lpname,ds,si
	cCall	_lopen,<lpname,(OF_READ+OF_SHARE_DENY_NONE)>
	pop	word ptr [di+2] 	; restore original extension
	pop	word ptr [di]
	pop	cx
	pop	si
	pop	di
	pop	ds
	cmp	ax,-1			; Did we find it?
	jnz	short opfx		; yes, done
	mov	ax,msgNoFile		; always this error here
opfx:
	ret

;**
;
; GetUserPro - Look up WIN.INI integer parms
;
; ENTRY:
;	AX = Default setting to be applied
;	DS:DI -> Keyword string for string in PIF section
; EXIT:
;	AX = Return from GetProfileInt
;	DS = Input SS
; USES:
;	ALL but SS,BP
;
GetUserPro:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	push	es
	mov	bx,SEG _CDATA
	mov	es,bx
    assumes es,cdata
	mov	bx,cdataOffset szPif
	regptr	PIFPTR,es,bx
	regptr	KEYPTR,ds,di
	cCall	GetProfileInt,<PIFPTR,KEYPTR,ax>
	push	ss
	pop	ds
	pop	es
	ret

;**
;
; GetDatum - Get indicated PIF data
;
; ENTRY:
;	DX is offset in PIF file of start of section to get
;	BX is handle of PIF file
;	CX is number of bytes to get out of PIF file
;	DS:DI -> Location to store PIF data
; EXIT:
;	Carry set
;	    Error reading file
;	    AX is error code or 0
;	Carry clear
;	    Something read
;	    AX = Count of bytes read
; USES:
;	AX,DX,FLAGS
;
GetDatum:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	push	bx
	push	cx			; Save byte count
	xor	cx,cx			; LSEEK to DX location in file
	regptr	seekoff,cx,dx
	push	bx
	cCall	_llseek,<bx,seekoff,0>
	pop	bx
	stc
	inc	dx
	jz	short GDFail
	pop	cx
	push	cx
	regptr	bufptr,ds,di
	cCall	_lread,<bx,bufptr,cx>
	stc
	inc	ax
	jz	short GDFail
	dec	ax
	clc
GDFail:
	pop	cx
	pop	bx
	ret

sEnd	init
	end
