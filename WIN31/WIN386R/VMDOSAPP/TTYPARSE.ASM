;-------------------------------------------------------------------------
;
; MODULE TTYPARSE.ASM - Parsing and other string related routines
;			Plus environment search code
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

	include windows.inc
	include pdb.inc
	include pifoff.inc
	include vmda.inc
	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA
createSeg _INIT,INIT,BYTE,PUBLIC,CODE

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	AnsiToOemBuff
externFP	GetDOSEnvironment
ifdef	DBCS
externFP	IsDBCSLeadByte
endif
;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	ShowMessage
externNP	DestroyExit
externFP	CallSetCountFromInit

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externB 	InBuf			; Buffer
externD 	pFileSpec		; Pointer to program name
externB 	pifInitialDir		; Initial dir
externB 	ExitCode		; Exit code

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

externB 	szCOMSPEC
externB 	szCommand
externB 	szTEMP

sEnd	cdata

sBegin	code
	assumes cs,code

	public	SetCount
	public	GetExtension
	public	GetPureName
	public	SetDirectory
	public	GetComSpec
	public	FindTemp
	public	FindEnviromentString

;**
;
; CallFindEnvFromInit - Call FindEnviromentString from the INIT segment
;
; ENTRY:
;	see  FindEnviromentString
; EXIT:
;	see  FindEnviromentString
; USES:
;	see  FindEnviromentString
;
cProc  CallFindEnvFromInit,<FAR,PUBLIC>

cBegin	nogen
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	call	FindEnviromentString
	ret
cEnd	nogen

;**
;
; SetCount - Set length field in first byte of InBuf
;
;	This routine computes the length of the string (nul terminated)
;	in InBuf, CR terminates the string, and places the length in
;	the first byte of InBuf
;
; ENTRY:
;	DS = Data of app
;	InBuf contains string
; EXIT:
;	InBuf length set, CR terminated
; USES:
;	BX,FLAGS
;
SetCount:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	mov	bx,dataOffset InBuf
	mov	byte ptr [bx],0 	; start with a count of zero
	inc	bx
	cmp	word ptr [bx],' '	; just a space,null?
	jz	short sc3		; Yes, NUL command line
sc1:	inc	bx
	cmp	byte ptr [bx],0 	; end of command line?
	jz	short sc3		; yes, set it
	cmp	byte ptr [bx],13	; end of command line?
	jnz	short sc1		; no, keep looking
sc3:	mov	byte ptr [bx],13	; terminate with CR
	sub	bx,dataOffset InBuf+1
	mov	[InBuf],bl		; Set count
	ret

;**
;
; GetExtension - Return pointer to file extension
;
; ENTRY:
;	ES:DI -> Nul terminated pathname
; EXIT:
;	DH is last character of string			LOWER CASED
;	DL is next to last character of string		LOWER CASED
;	AH is next to next to last character of string	LOWER CASED
;	AL is next to next to next to last character of string
;	DI points to char after NUL at end of string
;	DIRECTION FLAG CLEARED
;	Zero Set
;	    last 4 characters of string are .BAT
;	Zero re-set
;	    last 4 characters of string are NOT .BAT
; USES:
;	AX,CX,DX,DI,FLAGS
;
GetExtension:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	cld
	mov	cx,-1
	xor	al,al
	repnz	scasb			; scan to end of string
	mov	ax,es:[di-5]
	or	ah,20h
	mov	dx,es:[di-3]
	or	dx,2020h		; convert to lower case

	cmp	ax,'b.'
	jnz	short gex1
	cmp	dx,'ta'
gex1:	ret

;**
;
; GetPureName - Get pointer to file name at the end of a path
;
; ENTRY:
;	ES:DI -> NUL terminated string
; EXIT:
;	ES:DI -> file name at end of string
;	DIRECTION FLAG CLEARED
; USES:
;	AX,BX,CX,DI,FLAGS
;
GetPureName:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
ifdef	DBCS
;;;	   cld				   ;just in case, non-DBCS code assume it
	push	bx			;save, IsDBCSLeadByte will destroy it
	push	dx
	mov	dx,di
	dec	dx
iup0:
	mov	al,es:[di]		;get next char
	cmp	al,0			;Find null at end?
	je	short iup2
;
	cmp	al,'\'			;next char a '\'?
	je	short iup1		;yes, got the sync point
	cmp	al,'/'			;'/' is another special char
	je	short iup1
	cmp	al,':'			; so is ':'
	je	short iup1
;
	inc	di			;get ready for the next char
	cCall	IsDBCSLeadByte,<ax>	;is DBCS ?
	or	ax,ax
	jz	short iup0		;no, go back to loop
	inc	di			;yes, skip 2nd byte
	jmp	short iup0

iup1:					;we got the sync point
	mov	dx,di			;dx points to name or dir minus one
	inc	di
	jmp	short iup0
iup2:
	inc	dx			;skip the sync char(or ptr to head)
	mov	di,dx			;di points to name
	pop	dx
	pop	bx			;restore
	ret
else	;DBCS
	cld
	xor	al,al
	mov	cx,-1
	mov	bx,di			; Save start of string
	repne	scasb			; Find NUL at end
	inc	cx
	inc	cx
	neg	cx			; CX is size of string excluding NUL
iup0:	dec	di			; Next byte
	cmp	bx,di			; back to beginning of string?
	jz	short iup1		; yes, di points to name
	mov	al,es:[di-1]		; get next char
	cmp	al,'\'                  ; next char a '\'?
	jz	short iup1		; yes, di points to name
	cmp	al,'/'			; next char a '/'
	jz	short iup1		; yes, di points to name
	cmp	al,':'			; next char a ':'
	jz	short iup1		; yes, di points to name
	jmp	short iup0		; Next char

iup1:	ret
endif	;NOT DBCS
;**
;
; SetDirectory - Change to the indicated initial directory and drive if
;			specified
;
; ENTRY:
;	DS = Data of app to set for
;	pifInitialDir set
; EXIT:
;	Change to pifInitialDir if given
;		Default drive changed if it includes a drive
;	If initial dir is invalid, error dialog posted, and app is terminated
; USES:
;	CX,DX,SI,DI,FLAGS
;
SetDirectory:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	push	ax
	push	bx
	push	es
	mov	di,dataOffset pifInitialDir	; change to start up directory
SdSet:
	mov	ax,word ptr [di]
	or	al,al				; Anything given?
	jz	short NoDriveDir		; no, add drive
	cmp	ah,':'				; drive specified?
	jnz	short NoDrive			; No, just directory, add drive
    ;
    ; Drive is specified, make sure it's upper case and change default drive
    ;
	and	al,NOT(20h)
	mov	byte ptr [di],al		; Make sure of upper case
	sub	al,'A'				; numeric, A = 0
	jc	short sderr			; Bad
	mov	dl,al
	mov	ah,0eh				; select disk
	int	21h
	mov	ah,19H
	int	21h
	cmp	al,dl				; Drive good?
	jnz	short sderr			; No
	cmp	byte ptr [di+2],0		; just change drive?
	jz	short sdx			; yes, all finished
    ;
    ; Change directory
    ;
sda:	mov	dx,di
	mov	ah,3bh				; change current directory
	int	21h
	jc	short sderr
sdx:
	pop	es
	pop	bx
	pop	ax
	ret

NoDrive:
    ;
    ; Shuffle directory over 2 bytes and add drive
    ;
	mov	bx,di
	mov	si,di
EndLp:
	lodsb
	or	al,al
	jnz	short EndLp
	mov	cx,si
	sub	cx,bx				; cx = length including NUL
	dec	si				; Point back at nul
	mov	di,si
	add	di,2				; Move over two chars
	push	ds
	pop	es
	cmp	di,(dataOffset pifInitialDir) + PATHMAX + 1
	jae	short sderr
	std					; Go backwards
	rep	movsb
	cld
	mov	di,bx
	jmp	short AddDrv

NoDriveDir:
	mov	word ptr [di+2],0		; Make sure of NUL terminate
AddDrv:
	mov	ah,19H
	int	21h				; Get current drive
	add	al,'A'
	mov	ah,':'
	mov	word ptr [di],ax		; Add drive
	jmp	short SdSet

    ;
    ; Something is invalid in the initial dir string. Post error.
    ;
sderr:
	mov	ax,msgBadDir
	call	ShowMessage
	mov	[ExitCode],VMDA_EXIT_NoFile
	jmp	DestroyExit

;**
;
; GetComSpec - Find COMSPEC string in environment (or use default)
;
; ENTRY:
;	Current PDB is task whose environment to look in
; EXIT:
;	DS:SI -> COMSPEC string
;	Zero Set
;	    COMSPEC WAS found in environment
;	Zero Re-Set
;	    COMSPEC WAS NOT found in environment, DS:SI -> COMMAND.COM string
; USES:
;	AX,CX,SI,DI,DS,ES,FLAGS
;
GetComSpec:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	mov	di,SEG _CDATA
	mov	es,di
	mov	di,cdataOffset szCOMSPEC
	mov	si,8			; length of string including =
	call	FindEnviromentString
	jz	short gcs2		; Found
	push	es
	pop	ds
	mov	si,cdataOffset szCommand ; Defualt
gcs2:	ret

;**
;
; FindTemp - Find TEMP string in environment
;
; ENTRY:
;	Current PDB is task whose environment to look in
; EXIT:
;	Zero Set
;	    TEMP String found
;	    DS:SI -> rest of string in environment after input string
;	Zero re-Set
;	    No TEMP string in environment
; USES:
;	AX,CX,SI,DI,DS,ES,FLAGS
;
FindTemp:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	mov	di,SEG _CDATA
	mov	es,di
	mov	di,cdataOffset szTEMP
	mov	si,5			; length of string including =
	errn$	FindEnviromentString	; Fall through
;**
;
; FindEnviromentString - Find string in environment
;
; ENTRY:
;	ES:DI -> string to look for in environment (including = if approp)
;		 NOTE that this is compared DIRECTLY with no case conversion.
;	SI is the size of the string in bytes EXCLUDING NUL byte if present
;	Current PDB is task whose environment to look in
; EXIT:
;	Zero Set
;	    String found
;	    DS:SI -> rest of string in environment after input string
;	Zero re-Set
;	    String not in environment
; USES:
;	AX,CX,SI,DS,FLAGS
; SEE ALSO:
;	DOS tech ref on environments
;
FindEnviromentString:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	push	si
	push	es

	cCall	GetDOSEnvironment

	mov	ds,dx			; Point at PDB of task
	mov	si,ax
	pop	es
	pop	cx
	cld
    ;
    ; Look at next environment entry
    ;
fpa1:	push	cx
	push	di
	repz	cmpsb
	pop	di
	pop	cx
	jz	short fpa3		; FOUND it, zero set
    ;
    ; Skip to next environment entry
    ;
fpa2:	lodsb
	or	al,al
	jnz	short fpa2
	cmp	byte ptr [si],0 	; End of environment?
	jnz	fpa1			; no, look at next entry
	or	cx,cx			; reset zero
fpa3:	ret

sEnd	code

sBegin	init
	assumes cs,init

	public	ParseComLine
	public	ZeroTerminate

;**
;
; ZeroTerminate - NUL terminate a space padded string
;
; ENTRY:
;	DS:DI -> start of string
;	CX is size of string
; EXIT:
;	Trailing spaces converted to one NUL terminator in first space of tail
;	DIRECTION FLAG CLEARED!!!!
; USES:
;	ES,FLAGS
;
ZeroTerminate:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	push	di
	push	cx
	push	ds
	pop	es		; ES:DI -> string
	add	di,cx		; ES:DI -> end of string
	inc	cx
	dec	di
	mov	al,' '		; Look for first non-space
	std			; Go backwards
	repz	scasb
	mov	byte ptr [di+2],0	; zero terminated
	cld
	pop	cx
	pop	di
	ret

;**
;
; ParseComLine - Parse a command line built for WINOLDAP
;
;    This routine parses command lines of this form:
;
;	<parameters of command>NUL<name of program>LF
;
;    It transfers the first part up to the NUL into InBuf and NUL
;    terminates the second part and sets a pointer to it.
;
; ENTRY:
;	DS = Data of app
;	ES:SI -> Command line to parse
; EXIT:
;	Parsed parameter line at InBuf (CR terminated, OEM char set)
;	    1st byte is count not including terminating CR
;	pFileSpec points to NUL terminated command name part of string
; USES:
;	AX,BX,SI,DI,FLAGS
;
ParseComLine:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	mov	di,dataOffset InBuf+2		; DS:DI -> dest of parse
	mov	byte ptr [di-1],' '		; simulate space command.com puts
	xor	bx,bx
	cld
    ;
    ; Transfer parameters part
    ;
gpf1:	lods	byte ptr es:[si]
	mov	[di],al 			; Transfer to dest
	inc	di				; Next byte
	or	al,al
	jnz	short gpf1
    ;
    ; NUL terminate program name and set pointer to it
    ;
	mov	bx,si
gpf1a:	lods	byte ptr es:[si]
	or	al,al
	jz	short gpf1b
	cmp	al,10
	jnz	short gpf1a
	mov	byte ptr es:[si-1],0		; Change LF to NUL
gpf1b:	mov	word ptr [pFileSpec],bx
	mov	word ptr [pFileSpec+2],es
    ;
    ; Set count for parameter string
    ;
	cCall	CallSetCountFromInit
	mov	bx,dataOffset InBuf+1
	regptr	pBuf,ds,bx
	movzx	cx,[InBuf]
	jcxz	gpfDn
	push	cx
	push	dx
	cCall	AnsiToOemBuff,<pBuf,pBuf,cx>
	pop	dx
	pop	cx
gpfDn:
	ret

sEnd	init

	end
