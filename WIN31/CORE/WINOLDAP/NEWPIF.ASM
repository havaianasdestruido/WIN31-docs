;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; This module handle the PIF file processing for the oldapp and sets various ;
; PIF related contants.							     ;
;									     ;
; History:								     ;
;								             ;
;	 Sat Dec-29-1990.	-by-  Sandeep Sahasrabudhe		     ;
;	 Now checks for validity of pathname of file to execute in .bat files;
;	 Also support for initial dir.					     ; 
;	 Fri May-11-1990.	-by-  Amit Chatterjee [amitc]		     ;
;	 The 'pifTitle' read from the PIF file is now converted to ANSI      ;
;        characters and this is used as the title of the parameter dialog    ;
;	 box. (Part of fix for bug # 1896 in Windows 3.0)		     ;
;									     ;
;	 Tue May-08-1990.	-by-  Amit Chatterjee [amitc]		     ;
;	 Seting 'fNoSwitch' will NOT cause all the hot keys to be disabled.  ;
;	 The stub INT 9 ISR (WOARLM.ASM) will not set the switch flags if    ;
;	 'fNoSwitch' is set but will not let the hot keys chain down (unless ;
;	 they are specifically disabled in the PIF file). This fixes bug #   ;
;	 2190 in Windows 3.0.						     ;
;									     ;
;        Tue June-20-1989.  	-by-  Amit Chatterjee [amitc]		     ;
;        Created. (Added the History legend)				     ;
;----------------------------------------------------------------------------;
	
	.xlist
	include	cmacros.inc
	include macros.mac
	include woapif.inc
	include windows.inc
	include	pdb.inc
	include njmp.mac
	.list

	;----------------------------------------------------;
	; defined public labels here.			     ;
	;----------------------------------------------------;

	public	GetCommandLine
	public	pifMsFlags
	public	pifFlags
	public	pifExtraFlags
	public	pifMaxMem
	public	pifMinMem
	public	pifMinXmsK
	public	pifMaxXmsK
	public	pifBehavior
	public	pifHotKeys

	;----------------------------------------------------;
	; define any locally used contants.		     ;
	;----------------------------------------------------;

MAX_PROGRAM_LEN	equ	80
MAX_TITLE	equ	30

	;----------------------------------------------------;
	;declare WINDOWS functions used in this module.      ;
	;----------------------------------------------------;

	externFP	OpenFile		;opens a file
	externFP	GetModuleHandle 	;retrives handle of a module
	externFP	GetModuleFileName	;get the name string of a module
	externFP	GetProfileInt		;reads WIN.INI
	externFP	AnsiUpper		;converts string to upper case
	externFP	GetCurrentPDB		;return current PSP segment
	externFP	DialogBox		;create modal dialog box
	externFP	MakeProcInstance	;build a procedure instance
	externFP	FreeProcInstance	;resleased procedure instance
	externFP	SetWindowText		;reset title
	externFP	GetDlgItemText		;get text from DlgBox
	externFP	EndDialog		;destroy the dialog box
        externFP        OemToAnsi               ;Windows OemToAnsi function

	externNP	ExeInInitDir		;is exe in initdir ?

sBegin	Data

	;----------------------------------------------------;
	; reference the data that is to be returned.         ;
	;----------------------------------------------------;

externW		hGlobalInstance			;iInstance
externW		hWnd				;window handle
externB		TickBuf				;tick appended file name.
szKernel	db	'KERNEL',0		;kernel string.
externB		ParamBuf			;place for copying parameters
externB		ExecFileName			;buffer to hold exec file name
externB		pifTitle			;Title of program
pifDrive	dw	0			;Drive of program
pifPathname	db	MAX_PROGRAM_LEN dup (0)	;Name of program
externB		pifInitialDir	 		;Initial dir
pifMaxMem	dw	0			;Max memory
pifMinMem	dw	0			;Min memory
pifMaxEMSK	dw	0			;maximum ems memory allowed
pifMinEMSK	dw	0			;minimum memory required
pifSysMem	dw	0			;Behavior
pifBehavior	db	0			;Behavior
pifFlags	db	0			;Behavior
pifMsFlags	db	0			;Behavior
pifMaxXmsK	dw	0			;max XMS memory  in KBYTES
pifMinXmsK	dw	0			;min XMS in KBYTES
pifHotKeys	db	0			;hot key disable flag
pifExtraFlags	db	0			;extra flags
;;externW	pifInts 			;same addr as pifIntLow
;;externB 	pifIntLow			;low int vector trapped
;;externB 	pifIntHigh			;high int vector trapped 

	;----------------------------------------------------;
	;define any data needed locally for PIF file handling;
	;----------------------------------------------------;

PromptForParams	db	0		;need to prompt for params or not.
szPif		db	'PIF',0		;use to refernce [pif] sec. in Win.INI
szMemory	db	'MEMORY',0	;use to refernce key in WIN.INI
szPifDefault	db	'_DEFAULT.PIF',0;default PIF file name
StartUpPathName db	64 dup (?)	;will build start up path here
szCommand	db	'COMMAND.COM',0 ; Name of DOS command interpreter
szCOMSPEC	db	'COMSPEC='	;Correct command (full path) in envir
stdsig		db	STDHDRSIG	;standard pif file signature
w286sig		db	W286HDRSIG	;signature for windows 286 extenstion

sEnd	Data

sBegin	Code
	
 	assumes	cs,Code
	assumes	ds,Data
	assumes	es,nothing

;----------------------------------------------------------------------------;
; GetPIFData:								     ;
; 									     ;
; This file does all the processing related to the PIF file. It takes as a   ;
; parameter a long pointer to the name of the program. If AX on return is    ;
; zero, the app cannot be run.						     ;
;----------------------------------------------------------------------------;

cProc	GetPIFData,<NEAR,PUBLIC,PASCAL>,<si,di>

	parmD	lpParms 		;long pointer to program name

	localB	DefaultPifUsed		;wiil be set if _DEFAULT.PIF is used
	localB	ActualCmdLineGiven	;complete executable name given ornot

cBegin

; set up default settings in case we do not have any PIF


	mov	DefaultPifUsed,0	;initialize to 0
;;;	mov	pifInts,0ff00H		;default = swap all vectors
	mov	pifFlags,fSwap		;default = switchable
	mov	pifSysMem,7		;default = swap text
	mov	pifMsFlags,fDestroy	;initialize to 'Close On Exit'
	xor	ax,ax			;need zeros
	mov	pifInitialDir,al	;default = no initial dir
	mov	pifBehavior,fScreen	;we always have full screen apps
	mov	pifMaxEMSK,0		;don't need ems
	mov	pifMinEMSK,0		;No need for ems

; get the memory size from win.ini,setting minimum to 128k

	mov	di,DataOFFSET szMemory	;the key word to look for
	call	GetIntFromWinIni  	;return value of key in ax
	mov	[pifMinMem],128		;default = 128k
	mov	[pifMaxMem],ax		;default = Size from WIN.INI

; now we need to look for the PIF file

gpf2:

	cCall	AnsiUpper,<lpParms>	;convert file name to upper
	les	di,lpParms		;point to name
	call	GetPureName		;ES:DI points to the actual name

; we will transfer the name to the pifTitle filed and point at the extention

	mov	si,DataOFFSET pifTitle	;default = Application name
	mov	bx,si			;initialize
	mov	cx,di			;initialize

gpf3:  
	mov	al,es:[di]		;get a char
	mov	[si],al 		;store name
	inc	di			;update source ptr
	inc	si			;update destination pointer
	cmp	al,'.'			;about to get to extention ?
	jnz	gpf5			;no
	mov	bx,si			;BX -> Extention in pifTitle
	mov	cx,di			;CX -> Extention in input name
gpf5:
	or	al,al			;end of name?
	jnz	gpf3			;no, continue

; if running PIF, have exact name to look for.

	cmp	byte ptr [bx],'P'	;extenstion starts with 'P' ?
	jnz	gpfp			;no,not .PIF
	cmp	word ptr [bx+1],'FI'	;rest of 'PIF' ?
	mov	si,bx			;Pointer to Extention in pifTitle
	mov	di,cx			;Pointer to Extention in lpParm
	jnz	gpfp			;no,not .PIF
	mov	cx,OF_READ		;Type of prompting
	mov	ActualCmdLineGiven,0	;PIF file name provided, not actual name
	jmp	short gpf8n		;Go get it

gpfp:  

; the extention of the file is not .PIF, we will still look for corresponding
; .PIF files, but we need to ensure that the file actually exists.


	mov	ActualCmdLineGiven,0ffh	;do not take file name from PIF file
	les	dx,lpParms		;get file name, including path
	regptr	esdx,es,dx
	pushem	bx,cx			;save pointers to extentions
	sub	sp,128			;allocate OpenFile buffer on stack.
	mov	bx,sp			;address top of space
	regptr	ssbx,ss,bx
	mov	ax,OF_EXIST
	cCall	OpenFile,<esdx,ssbx,ax>
	add	sp,128			;get back the work space
	popem	bx,cx			;get back pointers to extentions
	cmp	ax,-1			;if handle .ne. -1, file is found,
	nje	gpfy			;file not found, do not proceed

; the file exists, but try to look for pif files still.

	push	bx			;Save Extention pointers
	push	cx

	smov	es,ds			;have es pointing to our data segment

; transfer name from lpParms to ExecFileName

	push	ds			;save
	lds	si,lpParms		;place holding title
	mov	di,DataOFFSET ExecFileName;place to hold invocation path name
@@:
	lodsb				;get the next character in title
	stosb				;save as next character in path name
	or	al,al			;end of transfer ?
	jnz	@b			;no, continue
	pop	ds			;restore ds

	pop	di			;Pointer to Extention in lpParm
	pop	si			;Pointer to Extention in pifTitle
	mov	byte ptr [si-1],0	;set program title to name without extn

gpf8:  		 
	xor	cx,cx			;No pif file prompting

; try to look for the PIF file where ever the application resides

gpf8n:

	push	cx			;save style for later OpenPifFile()
	xor	ax,ax			;(OF_READ)
	les	dx,lpParms		;get file name, including path
	regptr	esdx,es,dx
	mov	word ptr es:[di],'IP'	;Change Extention to .PIF
	mov	word ptr es:[di+2],'F'
	push	es			;save ES
	sub	sp,128			;allocate OpenFile buffer on stack.
	mov	bx,sp			;address top of space
	regptr	ssbx,ss,bx
	cCall	OpenFile,<esdx,ssbx,ax>
	add	sp,128			;get back the work space
	pop	es			;restore ES
	mov	dx,ss:[si]		;get first part of original extn.
	mov	es:[di],dx		;restore it
	mov	dx,ss:[si+2]		;get rest of original extensition
	mov	es:[di+2],dx		;restore it
	cmp	ax,-1			;if handle .ne. -1, file is found,
	pop	cx			;restore style for OpenPifFile()
	jne	gpf8q			; so go read info.

; PIF file could not be found where the app resides, look in other intersting
; places
				       	
	mov	word ptr [si],'IP'	;name at pifTitle is .PIF
	mov	word ptr [si+2],'F'

gpf8r: 

	mov	BYTE PTR [si-1],02eh	;This is the extension seperator
	mov	di,DataOFFSET pifTitle	;get offset of the title
	call	OpenPifFile		;look for pif file
	mov	BYTE PTR [si-1],0	;chop off the extension
gpf8q: 	

	mov	bx,ax			;Handle to BX
	inc	ax			;-1 means cant open...
	jnz	gpf8p			;Have PIF file

; couldn't find <name>.PIF file, if the name is actually .PIF, we have an
; an error and must leave.

	les	di,lpParms		;get the invocation name
	call	GetExtention		;ax,dx has the extention
	cmp	ax,'p.' 		;same for PIF
	jnz	@f			;not a .pif invocation
	cmp	dx,'fi'
	jz	gpfy			;always return failure when execing PIF

@@:

; now look for  _DEFAULT.PIF ? (first we copy this file name to the stack)

GetDefaultPif:

	mov	si,DataOFFSET szPifDefault
	sub	sp,14			;reserve space for filename on
	mov	di,sp			;stack. save it for later..
	smov	es,ss			;set up es = ds
	cld				;copy UP!
@@:	
	lodsb				;get a byte [DS:SI]
	stosb				;store it [ES:DI] (even a 0-byte)
	or	al,al			;check for 0-terminate
	jnz	@b			;if not, get next byte

; Now, we try to open _DEFAULT.PIF in PIF directory or OpenFile path..

	mov	di,sp			;set DS:DI -> "DEFAULT.PIF"
	xor	cx,cx			;no pif file prompting.
	call	OpenPifFile		;look for pif file
	add	sp,14			;restore stack pointer
	mov	bx,ax			;Handle to BX
	inc	ax			;-1 means cant open...
	mov	DefaultPifUsed,al	;non zero if file found
	jnz	gpf8p			;Have PIF file

; could not find the PIF file anywhere. If the name has .PIF we error. If the
; name is .BAT, we settup parameters etc to load command.com for the bat file

	smov	es,ds			;path name is saved in data seg
	mov	di,DataOFFSET ExecFileName;point to the name
        call    GetExtention            ;.BAT file ?
        jnz     gpfww                   ;NO - try for PIF

; we have to run a bat file

	call	PrepareBatFileParms	;prepare parameters for running bat file
; will fill ax value.

        jmp     gpf13                   ;return back

gpfww:

	cmp	ax,'p.' 		;same for PIF
	jnz	gpfw
	cmp	dx,'fi'
	jz	gpfy			;always return failure when execing PIF

; no <name>.PIF or _DEFAULT.PIF file , just set the full screen bit on

gpfw:

	or	[pifBehavior], fScreen	;we always run full screen

; run with the current settings, title is name without extention

gpfu:
	mov	byte ptr [si-1],0	;set program title
	jmp	gpf12

; Return that program cannot be run

gpfy: 
	xor	ax,ax			;return failure
	jmp	gpf13			;go back


; the PIF file has been found, load the variables we will first look for 286
; extention section.

gpf8p:

	mov	ax,4202H		;get file length
	int	21h			;DX:AX retuens the size of the file
	cmp	ax,NEWPIFLEN		;Possible new PIF file?
	njbe	OLDPif			;No
	push	ax			;sav size
	mov	dx,stdpifext		;offset to the signature area
	sub	sp,SIZE PIFEXTHEADER	;will read in extended header into stack
	mov	di,sp			;ss:di is points to readbuf
	mov	cx,SIZE PIFEXTHEADER	;size of the extended buffer
	push	ds			;save
	smov	ds,ss			;ds:di points to buffer
	call	GetDatum		;try to read it in
	pop	ds			;restore data segment
	mov	dx,LASTHEADERPTR	;error code, in case read fails
	jc	short FinishScan	;read failed, not a valid extention
	cmp	ax,cx			;was the complete extention header read
	jb	short FinishScan	;no,not a valid extention 
	smov	es,ss			;will access data from stack

	assumes	es,Data
	assumes ds,Data

	mov	si,DataOFFSET stdsig	;ds:si points to standard signature
	mov	ax,di			;save di, es:di points to extention.
	add	di,extsig		;es:di points to signature field
	mov	cx,PIFEXTSIGSIZE	;size of the signature field
	cld				;reset for forward comparison
	repe	cmpsb			;look for difference
	mov	dx,LASTHEADERPTR	;error, in case match fails
	jnz	short FinishScan	;did not match
	mov	di,ax			;get back pointer to extention
	jmp	short CheckHeader	;check for balid headre

NextExtension:

	assumes ds,Data
    	assumes es,Data

	mov	dx,es:[di.extnxthdrfloff]; offset to next header
	cmp	dx,LASTHEADERPTR	;is there no more ?
	jz	short FinishScan	;no more extentions to look for
	mov	di,sp			;space was already made on stack
	mov	cx,SIZE PIFEXTHEADER	;size of the extention 
	push	ds		       	;save data segment
	smov	ds,ss			;ds:di points to read buffer
	call	GetDatum		;try to read extention
	pop	ds			;get back data segment
	mov	dx,LASTHEADERPTR	;error, in case extention can't be read
	jc	short FinishScan	;no more extentions
	cmp	ax,cx			;could the complete extn be read ?
	jb	short FinishScan	;no, not a valid extention

CheckHeader:

	mov	si,DataOFFSET w286sig	;ds:si points to signature for 286 extn
	mov	ax,di			;get back pointet to extention
	add	di,extsig		;point to the start of the signature
	mov	cx,PIFEXTSIGSIZE	;size of the signature field
	cld				;reset for forward comparisions
	repe	cmpsb			;check for mismatch
	mov	di,ax			;get back pointer to the extention
	jnz	NextExtension		;di not match look for more. 
	mov	dx,LASTHEADERPTR	;error, incase not valid extention
	cmp	es:[di.extsizebytes],SIZE PIF286EXT
	jnz	short FinishScan	;not valid extention
	mov	dx,es:[di.extfileoffset];get the offset to the start of data

FinishScan:

    assumes ds,nothing

	add	sp,SIZE PIFEXTHEADER	;release allocated stack space
	pop	ax			;Recover file size
	smov	ds,ss			;get back data segment

        assumes ds,Data

	cmp	dx,LASTHEADERPTR	;Found extensions?
	jz	short OLDPif		;No, have to contend with old format

NEWPif:

	push	dx			;Save file offset of Win286 extensions

; DX contains the offset in the pif file of the start of the extension.
; To read the pieces of the extension, simply add the offset in the
; extension of the item you want to DX and read at that location.


; Get XMS MAX and MIN memory values

;;	cmp	DefaultPifUsed,0	;is _DEFAULT.PIF being used ?
;;	jnz	SkipXmsValInit		;yes, ignore XMS field
;;	cmp	ActualCmdLineGiven,0ffh	;was an actual executable name given ?
;;	jz	SkipXmsValInit		;yes, ignore XMS field
	add	dx,PfMaxXmsK		;offset to max XMS field
	mov	di,DataOFFSET pifMaxXmsK;area to store field into
	mov	cx,4			;Read two words,including Min
	call	GetDatum		;gets the data

SkipXmsValInit:

; Get extra flags

	pop	dx			;get back start of the offset area
	mov	di,DataOFFSET pifHotKeys
	add	dx,PfW286Flags		;offset to the extra flags
	mov	cx,2			;read in a word
	call	GetDatum		;extra flags read in


; now we read in the standard pif part

OLDPif:

; first get the flag bytes

	mov	dx,MSFLAGS    		;offset in the file
	mov	di,DataOFFSET pifMsFlags;will save value here
	mov	cx,1			;need to get 1 byte
	call	GetDatum		;read the field from pif file

; get MAX and MIN memory requirements

	mov	dx,MAXMEMWORD		;offset in PIF file
	mov	di,DataOFFSET pifMaxMem	;place where we want to save it
	mov	cx,4			;4 bytes to fetch from that offset
	call	GetDatum		;get the data
	cmp	pifMinMem,-1		;give all situation ?
	jnz	@f			;no.
	mov	pifMinMem,0		;that is ammount of memory irrelevant
@@:
	cmp	pifMaxMem,-1		;give all situation ?
	jnz	@f			;no.
	mov	pifMinMem,0		;that is ammount of memory irrelevant
@@:
	mov	ax,128			;value of minimum memory
	cmp	pifMinMem, ax		;Cannot set Required below 128 Kb
	jae	gpfProgName		;in PIF
	mov	pifMinMem,ax		;set max = 128k too
	cmp	pifMaxMem,ax		;PifMaxMem must be > PifMinMem if not 0
	jae	gpfProgName		;it is ok
	cmp	[pifMaxMem], 0		;is it 0
	jz	gpfProgName		;that's ok too
	mov	pifMaxMem,ax		;set max to what min is

gpfProgName:

; get the program name. If _DEFAULT.PIF is being used, ignore the 'program name'
; field in the .PIF file. The program name field will also be ignored if the
; initial command line did specify an actual program name

	cmp	DefaultPifUsed,0	;is _DEFAULT.PIF being used ?
	jnz	gpfGetInitDir		;yes, ignore program name field
	cmp	ActualCmdLineGiven,0ffh	;was an actual executable name given ?
	jz	gpfGetInitDir		;yes it was, ignore name in PIF file
	mov	dx,PPATHNAME		;offset to the name in the file
	mov	di,DataOFFSET ExecFileName;place where we will save the name
	mov	cx,PPATHLEN		;length in bytes of the field
	call	GetDatum		;get the field from the file
	call	ZeroTerminate		;zero terminate the name

gpfGetInitDir:

; get the initial directory

	mov	dx,INITIALDIR		;offset to thr filed in the file
	mov	di,DataOFFSET pifInitialDir;place where we save the filed
	mov	cx,PATHMAX    		;length of the feild in bytes
	call	GetDatum		;read in the field
	call	ZeroTerminate	      	;zero terminate the filed

; Get the initial command line, set prompt if '?'. The line will be copied
; into ParamBuf, if one not already there.

	mov	di,DataOFFSET ParamBuf+2;point at command buffer
	cmp	byte ptr [di-2],0	;place for count, is there a line ?
	jnz	gpf10			;yes, don't get default

; we have to get the default command line

	mov	dx,INITIALCOM		;offset in the file of the command line
	mov	cx,COMMAX		;size of the command line filed
	call	GetDatum		;read in the line
	mov	PromptForParams,0	;assume no prompting needed.
	cmp	byte ptr [di],'?'	;command line supplied?
	jnz	gpf9			;yes, go proccess it
	mov	PromptForParams,0ffh	;will have to prompt for marameters.
	jmp	short gpf10		;will get command line later

gpf9: 

	mov	byte ptr [di-1],' '	;start the parameters with a space
	call	ZeroTerminate		;and zeroterminate the line
	push	bx			;save file handle
	call	SetCount		;Set length count
	pop	bx			;get back file handle

; get the field which specify the range of the int vectors to be swapped

gpf10:

;;	mov	dx,INTVECWORD		;offset of the filed in the file
;;	mov	di,DataOFFSET pifIntLow	;place where we save them
;;	mov	cx,2	  		;need two bytes
;;	call	GetDatum		;get the data

; get the screen exchange type, though we never utilize them

	mov	dx,SYSTEMMEM   		;offset in file of the field
	mov	di,DataOFFSET pifSysMem	;place where we save them
	mov	cx,2			;need to get two bytes
	call	GetDatum		;read in the bytes

; get the behaviour bits

	mov	dx,BEHAVBYTE		;offset in the file
	mov	di,DataOFFSET pifBehavior;place we will store them
	mov	cx,2			;get the word
	call	GetDatum		;reads in


; we combine the behaviour and sytem flags into one

	mov	al,pifBehavior		;get the first set of bits
	and	al,fScreen+fKeyboard+fForeground+f8087
	mov	ah,pifMsFlags		;get the second set of bits
	and	ah,fNoGrab+fNoSwitch+fGraphics+fResident
	or	al,ah	      		;combine them
	mov	pifBehavior,al		;and save them

; if the fKeyboard bit is set, we will force the fNoSwitch flag too.

	test	al,fKeyboard		;exclusive access of keyboard ?
	jz	@f			;mo.
	or	pifBehavior,fNoSwitch	;disable switch

@@:

; fNoGrab is set, disable the alt prt sc and prt sc hot keys

	test	al,fNoGrab		;screen exchange none ?
	jz	@f			;no.
	or	pifHotKeys,fNoAltPrtSc or fNoPrtSc
@@:

; if any of the comm vector trap bits are set, set fNoSwitch on

	test	pifMsFlags,fCOM1 or fCOM2
	jz	TestCom3Com4		;comm1 and 2 bits are off
	or	pifBehavior,fNoSwitch	;cannot switch out
	jmp	short CommBitsInspected ;comm bits inspected

TestCom3Com4:

	test	pifExtraFlags,fCOM3 or fCOM4
	jz	CommBitsInspected	;comm 3 and 4 are off too

; mark app as not switchable as it traps comm vectors

	or	pifBehavior,fNoSwitch	;cannot switch out

CommBitsInspected:

; now get the title of the program.

	mov	dx,PTITLE		;offset in the file to the field
	mov	di,DataOFFSET pifTitle	;place where we save it
	mov	cx,PTITLELEN	    	;length of the filed
	call	GetDatum		;read in the filed
	call	ZeroTerminate		;and zero terminate it

; if the title is blank, we change it back to be the app name.

	cmp	bptr pifTitle, 0	;check for special title in PIF
	je	TitleFromPath		;if it's '_', then

; we have read the title from the PIF file and it is in OEM, we will convert
; it into ansi at this point.

	push	si			;save
	mov	si,DataOFFSET pifTitle	;title read from .PIF file
	push	bx			;oemtoansi is not expected to destroy bx ???
	cCall	OemToAnsi,<ds,si,ds,si>	;inplace conversion
	pop	bx
	pop	si			;restore
	jmp	short gpf11		;proceed.

TitleFromPath:

	les	di,lpParms		;prepare to copy title from prog. name
	call	GetPureName		;go past directory information
	push	ds			;save
	push	es			;save lpParams segment.
	smov	es,ds			;es=ds
	push	di			;save
	mov	di,DataOFFSET pifTitle	;ES:DI points to pifTitle
	pop	si	 		
	pop	ds			;DS:SI points to the file name

@@:

	lodsb				;get a byte
	cmp	al,2eh			;'.' reached
	jz	@f			;yes, title has been prepared
	or	al,al			;was it NULL byte?
	jz	@f			;yes, title has been prepared
	stosb			    	;store it
	jmp	short @b 		;no, continue
@@:
	xor	al,al			;need to null terminate it
	stosb
	pop	ds			;get back own data segment

; now close the pif file

gpf11:

	mov	ah,3eh			;close the file
	int	21h

; if the file to run is a bat file, set up parameters for running .bat file

	smov	es,ds			;path name is saved in data seg
	mov	di,DataOFFSET ExecFileName;point to the name
        call    GetExtention            ;.BAT file ?
        jnz     gpf12                   ;NO - try for PIF

; we have to run a bat file

	call	PrepareBatFileParms	;prepare parameters for running bat file
	jmp	short gpf13

gpf12:
	mov	ax,1			;return true

gpf13:

cEnd

;----------------------------------------------------------------------------;
; OpenPifFile:								     ;
;									     ;
; This looks for the pif file in various system places. If the prompting for ;
; PIF file is selected, we look in the PIF directory and then along the      ;
; OpenFile path, else we first look along the OpenFile path and then in the  ;
; PIF directory.							     ;
;									     ;
; Entry:								     ;
;	 	DS:DI	---  name of the pif file			     ;
;		CX	---  wStyle parameter for OpenFile		     ;
; Returns:								     ;
;		AX      ---  -1 if could not find the PIF file		     ;
;----------------------------------------------------------------------------;


OpenPifFile	proc	near

	test	cx,OF_PROMPT		;Prompting?
	jz	opf1			;No, look along OpenFile first
	push	cx			;Yes, look 
	call	LookInPifDir		;in pif directory first
	pop	cx			;restore wStyle
	cmp	ax,-1			;Did we find it?
	jnz	opfx			;yes, done

opf1:

	push	cx			;save style
	sub	sp,128			;create 128 byte buffer
	mov	bx,sp			;get top of the space created
	regptr	dsdi,ds,di		;(pFile)
	regptr	ssbx,ss,bx		;SS:BX -> buffer
	cCall	OpenFile,<dsdi,ssbx,cx>	;try to open the file
	add	sp,128			;blow away 128 byte buffer
	pop	cx			;get back style flags
	cmp	ax,-1			;Did we find it?
	jnz	opfx			;yes, done
	test	cx,OF_PROMPT		;if we prompted for it
	jnz	opfx			;return failure

LookInPifDir:

	pushem	di,si			;Don't blast these
	smov	es,ds			;es=ds
	call	GetPureName		;Get pointer to name
	push	di			;save pointer
	call	GetStartUpPath		;get the start up path name
	mov	di,DataOFFSET StartUpPathname;point to start up path
	call	GetPureName		;point past directory
	pop	si			;get pointer to pif file name

; transfer the name of the PIF file onto the end of yhe StartUpPathname so
; that we have a name of the form \STARTUP\PIF\<name>.PIF

@@:
	lodsb				;get the next character
	stosb		     		;save it
	or	al,al			;completely copied ?
	jnz	@b			;no, continue

lip1a:

	xor	ax,ax			;(OF_READ)
	mov	dx,DataOFFSET StartupPathName;file name
	regptr	csdx,cs,dx
	sub	sp,128			;allocate OpenFile buffer on stack.
	mov	bx,sp			;point to top of space created

lip1b:

	regptr	ssbx,ss,bx
	cCall	OpenFile,<csdx,ssbx,ax>	;try to open the file there

lip1c:

	add	sp,128			;get back the temp space

; AX has the handle or -1 if we could not open the file


lip2: 
     
	popem	di,si			;restore the registers

opfx:  
	ret

OpenPifFile	endp
;----------------------------------------------------------------------------;
; GetIntFromWinIni:							     ;
;									     ;
; Looks up WIN.INI for the value of a keyword in the [pif] section of WIN.INI;
;----------------------------------------------------------------------------;

GetIntFromWinIni proc near

	mov	bx,DataOFFSET szPif	;string for 'pif'
	regptr	PIFPTR,ds,bx
	regptr	KEYPTR,ds,di
	cCall	GetProfileInt,<PIFPTR,KEYPTR,ax>
	ret

GetIntFromWinIni endp
;----------------------------------------------------------------------------;
; GetDatum:								     ;
;	  								     ;
; reads data from a specified offset in the PIF file.			     ;
;									     ;
; Entry:								     ;
;	 DX  --- offset of data to read in the .PIF file		     ;
;	 BX  --- handle of the PIF file					     ;
;	 CX  --- number of bytes to read			             ;
;     DS:DI  --- location where data is to be read into.		     ;
;----------------------------------------------------------------------------;

GetDatum proc near

	push	cx			;Save byte count
	xor	cx,cx			;LSEEK to DX location in file
	mov	ax,4200h		;code for lseek
	int	21h			;file pointer setup correctly
	pop	cx			;get back count of data to read
	mov	dx,di			;ds:dx has the buffer address
	mov	ah,3fh			;code for read file
	int	21h			;reads the field in
	ret				;carry will be set if error

GetDatum endp

;----------------------------------------------------------------------------;
; ZeroTerminate:							     ;
;									     ;
; This routine null terminates a string whose address is in DS:DI and whose  ;
; length is in CX. The string is actually space padded and this routine will ;
; place the NULL charater in the first of the trailing spaces.		     ;
;----------------------------------------------------------------------------;

ZeroTerminate proc near

	smov	es,ds			;es,dsboth point to data segment
	add	di,cx			;ES:DI -> end of string
	inc	cx			;point past end
	dec	di			;start from end
	mov	al,' '			;Look for first non-space
	std				;Go backwards
	repz	scasb			;look for zero
	mov	byte ptr [di+2],0	;zero terminated
	cld				;reset the direction flag
	ret				;string is zero terminated

ZeroTerminate  endp
;----------------------------------------------------------------------------;
;GetPureName:								     ;
;									     ;
; This gets a pointer to a file name at the end of a path. At entry, ES:DI   ;
; points to the path name, DI is updated to point to the file name.	     ;
;----------------------------------------------------------------------------;

GetPureName  proc  near

	cld
	push	bx			;save
	xor	al,al			;want to find the zero at the end
	mov	cx,-1			;as NULL is there, set large limit
	mov	bx,di			;Save start of string
	repne	scasb			;Find NUL at end
	inc	cx
	inc	cx
	neg	cx			;CX is size of string excluding NUL
@@:
	dec	di			;Next byte
	cmp	bx,di			;back to beginning of string?
	jz	@f			;yes, di points to name
	mov	al,es:[di-1]		;get next char
	cmp	al,'\'                  ;next char a '\'?
	jz	@f			;yes, di points to name
	cmp	al,'/'			;next char a '/'
	jz	@f			;yes, di points to name
	cmp	al,':'			;next char a ':'
	jz	@f			;yes, di points to name
	jmp	short @b		;Next char
@@:
	pop	bx			;restore
	ret

GetPureName  endp
;----------------------------------------------------------------------------;
; GetStartUpPath:						             ;
;									     ;
; This routine gets the name of the path from which windows was started and  ;
; then tacs a \PIF\ onto it.						     ;
;----------------------------------------------------------------------------;

GetStartUpPath proc near 

	mov	ax,DataOFFSET szKernel	;points to the string KERNEL
	cCall	GetModuleHandle,<ds,ax>	;get a handle to the module
	mov	di,DataOFFSET StartupPathname;we build the startup path here
	mov	bx,64			;max limit
	cCall	GetModuleFilename,<ax,ds,di,bx>
	smov	es,ds			;es:di now points to the staru up path
	call	GetPureName		;es:di points just past directories
	mov	ax,"IP"                 ;tack on PIF\
	stosw				;'PI' tacked on
	mov	ax,"\F"			;the rest of it
	stosw				;PIF\ tacked on
	xor	ax,ax			;need to append the NULL
	stosb				;PIF path now null terminated
	ret

GetStartUpPath endp
;----------------------------------------------------------------------------;
; GetExtention:								     ;
;									     ;
; This returns some information about a files extemtion.		     ;
;									     ;
; ENTRY:								     ;
;	ES:DI -> Nul terminated pathname				     ;
; EXIT:									     ;
;	DH is last character of string			LOWER CASED	     ;
;	DL is next to last character of string		LOWER CASED	     ;
;	AH is next to next to last character of string	LOWER CASED	     ;
;	AL is next to next to next to last character of string		     ;
;	DI points to char after NUL at end of string			     ;
;	DIRECTION FLAG CLEARED						     ;
;	Zero Set							     ;
;	    last 4 characters of string are .BAT			     ;
;	Zero re-set							     ;
;	    last 4 characters of string are NOT .BAT			     ;
;----------------------------------------------------------------------------;

GetExtention proc near

	mov	cx,-1			;limit for search....
	xor	al,al			;looking for NULL at end
	repnz	scasb			; scan to end of string
	mov	ax,es:[di-5]
	or	ah,20h			;make it lower case
	mov	dx,es:[di-3]		; complete check for .COM
	or	dx,2020h		; convert to lower case

	cmp	ax,'b.'			;can it be 'bat' extention ?
	jnz	@f			;no
	cmp	dx,'ta'			;can it be 'bat' extention ?
@@:
	ret 

GetExtention endp
;----------------------------------------------------------------------------;
; SetCount:								     ;
;									     ;
; This routine sets the count for a parameter string.			     ;
;----------------------------------------------------------------------------;

SetCount  proc	near

	mov	bx,DataOFFSET ParamBuf	;point to the parameter buffer
	mov	byte ptr [bx],0 	;start with a count of zero
	inc	bx			;first character in parameter string
	cmp	word ptr [bx],' '	;just a space,null?
	jz	sc3			;Yes, NUL command line
sc1:	inc	bx			;next position
	cmp	byte ptr [bx],0 	;end of command line?
	jnz	sc1			;no, keep looking
sc3:	mov	byte ptr [bx],13	;terminate with CR
	sub	bx,DataOFFSET ParamBuf+1;length of the string
	mov	ParamBuf,bl		;Set count
	ret

SetCount endp
;----------------------------------------------------------------------------;
; PrepareBatFileParms:							     ;
;									     ;
; Sets up parameters for running a bat file. The program title has already   ;
; been set, the command line has to be set to run command interpreter and    ;
; the bat file name has to come in the parameter buffer.		     ;
;----------------------------------------------------------------------------;

PrepareBatFileParms  proc near

;we check if execfilename actually exists

	push	dx
	mov	dx,DataOFFSET ExecFileName
	cCall	GetCompletePathName,<ds,dx> ;try to get completepath name
	pop	dx
	or	ax,ax
	jnz	BatFileFound		;file was found, continue.
	pushem	dx,bx
	mov	dx,DataOFFSET ExecFileName
	cCall	ExeInInitDir,<ds,dx>
	popem	dx,bx
	or	ax,ax
	jz	PrepareRet		;error

BatFileFound:

; if there is a string already in the parameter buffer, we need to push
; it back to make room for ' /c <path-file-name> '

	call	MoveParameters		;move the parameter string

; first prepare the parameter buffer. Start with the ' /c ' flag

	smov	es,ds			;es points to own data segment
	mov	di,DataOFFSET ParamBuf+1;the parameter buffer
	mov	ax,'/ '			;part of '/c' flag
	stosw				;save it
	mov	ax,' c'			;rest of '/c' flag
	stosw				;save it

; now copy the rest of the user specified path.

	mov	si,DataOFFSET ExecFileName;ds:si points to batch file path

DoNameCopy:

	lodsb				;get the next character
	or	al,al			;is it the null ?
	jz	NameCopyDone		;yes
	stosb				;save it
	jmp	short DoNameCopy	;copy rest of the name

NameCopyDone:

; set the count of the parameter buffer

	call	SetCount		;fills in the buffer count

CallForCopy:

; now fill the ExecFileName field with the path to command.com.

	push	ds			;save ds
	call	GetCommandComPath	;get the path of command.com
	mov	di,DataOFFSET ExecFileName;point to the path name filed
@@:
	lodsb				;get the next character
	stosb				;save it
	or	al,al			;have we copied the terminator
	jnz	@b			;no, complete the copy
	pop	ds			;restore ds

; set the minimum and maximum memory required to 40k.
; removed following code Bug fix for 

;;	mov	ax,40			;size of memory in k
;;	mov	pifMaxMem,ax		;set max memory
;;	mov	pifMinMem,ax		;set minimum memory

	mov	ax,1			;success

PrepareRet:

	ret

PrepareBatFileParms endp

cProc	CopyCommandComPath,<NEAR,PUBLIC,PASCAL>,<si,di,cx>

cBegin
	call	CallForCopy		;just a label in the routine above.
cEnd

;----------------------------------------------------------------------------;
; MoveParameters:							     ;
;									     ;
; Moves the current contents of the parameer buffer to make room for the     ;
; string ' /c <path-file-name> '					     ;
;----------------------------------------------------------------------------;

MoveParameters	proc near

	smov	es,ds			;need to access own segment
	mov	si,DataOFFSET ParamBuf	;ds:si points to the parameter buffer
	xor	ch,ch			;initialize
	mov	cl,[si]			;get the count of the current string
	mov	di,DataOFFSET ParamBuf	;point to the start
	inc	di			;final string will start here
	add	di,5			;for storing ' /c ' and space at the end

; update di by the length of the ExecFileName

	mov	si,DataOFFSET ExecFileName

MoveParamMakeRoom:

	lodsb				;get the next character
	or	al,al			;is it zero ?
	jz	MoveParamDoMove		;es:di is where it will go
	inc	di			;update start ptr for original params
	jmp	short MoveParamMakeRoom	;continue making room

MoveParamDoMove:

	add	di,cx			;go to the end
	mov	bptr [di],0		;null terminate
	dec	di			;last position of destination
	mov	si,DataOFFSET ParamBuf	;satrt of buffer
	add	si,cx			;lst position on source string
	std				;need to copy in reverse direction
	rep	movsb			;move the parameters
	mov	bptr [di],' '		;the separator
	cld				;reset the direction flag
	ret				;done.

MoveParameters	endp

;----------------------------------------------------------------------------;
; GetCommandComPath:							     ;
;									     ;
; This routine retrieves the path to the command.com program from the enviro-;
; -nment block. If it is not found there, a default path name is used.       ;
;----------------------------------------------------------------------------;

GetCommandComPath  proc near

	mov	di,DataOFFSET szCOMSPEC	;the string 'COMSPEC='
	mov	si,8			;length of string including =
	call	FindEnviromentString	;loacate it in environment block
	jz	@f			;could locate the string
	mov	si,DataOFFSET szCommand ;use the default string
@@:
	ret

GetCommandComPath  endp
;----------------------------------------------------------------------------;
; FindEnviromentString:							     ;
;								             ;
; Tries to locate a string pointed to by ES:DI in the environment block. The ;
; size of the string is in si. It returns the string pointer in DS:SI        ;
;----------------------------------------------------------------------------;

FindEnviromentString proc near

	cCall	GetCurrentPDB		;get the current PSP
	mov	ds,ax 			;Point at PDB of task
	mov	ds,ds:[PDB_environ]	;get segment of enviroment
	mov	cx,si			;CX is size
	xor	si,si			;Start at start of environment

; look at the next environment entry

fpa1:

	pushem	cx,di			;save count and pointer
	repz	cmpsb			;try to match the string
	popem	cx,di			;restore count and pointer
	jz	fpa3			;could find the string

; skip to the next environment entry

@@:
	lodsb			   	;get the next char in current string
	or	al,al			;is it the end ?
	jnz	@b			;no, continue
	cmp	bptr [si],0   		; End of environment?
	jnz	fpa1			; no, look at next entry
	or	cx,cx			; reset zero

fpa3: 
	ret

FindEnviromentString endp
;----------------------------------------------------------------------------;
; GetCompletePathName:							     ;
;									     ;
; This routine attempts to get the complete pasth name given some sort of a  ;
; path file name. If no extention is specified, the searh order is BAT,PIF   ;
; COM and then EXE.							     ;
;									     ;
; AX returns 0 if file was not found and 1 if it was found.	    	     ;
;----------------------------------------------------------------------------;

cProc	GetCompletePathName,<NEAR,PUBLIC,PASCAL>,<es,si,di,cx,bx>

	parmD	lpFileName		;initial path name

	localV	OpenBuf,136		;'OpenFile' needs this buffer.

cBegin
	
; test to see if extention is specified or not.

	les	di,lpFileName		;load the file name
	xor	cx,cx			;assume extention provided
	call	IsExtentionGiven	;test to see if extention is given or not
	jnc	FileSearchLoop		;get path name of file
	
; try to open with extention BAT.

	mov	cx,4			;4 possible extention to search

FileSearchLoop:

	call	FillExtention		;fill up the extention
	push	cx			;save search index
	save	<es>			;es:di points to start of extention
	lea	si,OpenBuf		;ss:si points to buffer
	mov	bx,OF_EXIST
	cCall	OpenFile,<lpFileName,ss,si,bx>
	cmp	ax,-1			;did it fail

;; wonder how this slipped notice in 3.0. 

	pop	cx			;get back search index
	jne	FileNameFound		;no, name found
	loop	FileSearchLoop		;serach other extentions

; file was not found, leave original path file name at what ever state it is
; at this point.

	jmp	GetCompletePathNameRet	;go back

FileNameFound:

; copy the path file name from the open file buffer into the orginal file
; name buffer.

	les	di,lpFileName		;original buffer
	lea	si,OpenBuf+8		;start of parsed file name

FileNameCopyLoop:

	mov	al,ss:[si]		;get next character
	stosb				;save it
	or	al,al			;was it zero ?
	jz	GetCompletePathNameRet	;yes, copy complete.
	inc	si			;next character
	jmp	short FileNameCopyLoop	;continue copy

GetCompletePathNameRet:

	xor	ah,ah			;don't need this
	inc	al			;AX will now have success or failure

cEnd

;----------------------------------------------------------------------------;
; IsExtentionGiven:							     ;
;									     ;
; ES:DI on entry points to a null terminated file name string. This routine  ;
; checks to see if any extention is given or not. If '.' character is found  ;
; it is assumed that extention has been provided and the routine returns with;
; carry clear, else this routine appends a '.' and leaves DI pointing to the ;
; next position and returns with carry set.				     ;
;----------------------------------------------------------------------------;

IsExtentionGiven  proc near

	mov	al,es:[di]		;get the next character
	cmp	al,'.'			;start of extention reached
	jz	MayBeExtention		;might be extention

ContinueSearch:

	inc	di			;next character
	or	al,al			;reached the end of the name ?
	jnz	IsExtentionGiven	;no. continue looking

; no extention had been provided.

	dec	di			;point to the NULL
	mov	al,'.'			;for the start of the extention
	stosb				;fill the dot in
	stc				;as no extention had been provided
	ret

MayBeExtention:

; we found a dot, it could be the '.' for extention or else it could be the
; the dot in a relative file name. Check for characters after dot till NULL
; if '\' is present then this '.' is to be ignored.

	push	di			;save current position

CheckForValidDot:

	inc	di			;point to next character
	cmp	bptr es:[di],'\'	;directory separator reached ?
	jz	NotValidDot		;we still have not reached right dot
	cmp	bptr es:[di],0		;end of name reached
	jnz	CheckForValidDot	;no, continue looking ahead
	pop	di			;rextore

; the dot we got was valid, we have an extention specified

	clc				;as extention had been provided
	ret

NotValidDot:

	pop	di			;restore position for '.'
	jmp	ContinueSearch		;keep looking for next dot

IsExtentionGiven endp
;----------------------------------------------------------------------------;
; FillExtention:							     ;
; 									     ;
; ES:DI points just past the '.' in a file name buffer and this routine fills;
; in an extention depending on an index in cx.				     ;
;									     ;
;        . if CX is 1, 'EXE' is appended to the buffer			     ;
;	 . if CX is 2, 'COM' is appended to the buffer			     ;
;        . if CX is 3, 'PIF' is appended to the buffer			     ;
;        . if CX is 4, 'BAT' is appended to the buffer			     ;
;        else, nothing is done but cx set to 1 on return.		     ;
;									     ;
;----------------------------------------------------------------------------;

FillExtention	proc  near

	cmp	cx,1			;need to append EXE ?
	jz	AppendExe		;yes
	cmp	cx,2			;need to append COM ?
	jz	AppendCom		;yes
	cmp	cx,3			;need to append PIF ?
	jz	AppendPif		;yes
	cmp	cx,4			;need to append BAT ?
	jz	AppendBat		;yes
	mov	cx,1			;see comment above
	ret

AppendExe:

	push	di			;save current di
	mov	ax,'XE'			;first part of 'EXE'
	stosw				;fill it in
	xor	ah,ah			;need the last NULL
	mov	al,'E'			;last character in required ext
	stosw				;fill it in
	pop	di			;restore
	ret

AppendCom:

	push	di			;save current di
	mov	ax,'OC'			;first part of 'COM'
	stosw				;fill it in
	xor	ah,ah			;need the last NULL
	mov	al,'M'			;last character in required ext
	stosw				;fill it in
	pop	di			;restore
	ret

AppendPif:

	push	di			;save current di
	mov	ax,'IP'			;first part of 'PIF'
	stosw				;fill it in
	xor	ah,ah			;need the last NULL
	mov	al,'F'			;last character in required ext
	stosw				;fill it in
	pop	di			;restore
	ret

AppendBat:

	push	di			;save current di
	mov	ax,'AB'			;first part of 'BAT'
	stosw				;fill it in
	xor	ah,ah			;need the last NULL
	mov	al,'T'			;last character in required ext
	stosw				;fill it in
	pop	di			;restore
	ret

FillExtention endp
;----------------------------------------------------------------------------;
; GetCommandLine: 							     ;
;									     ;
; This routine checks to see if a ? is sitting as the current parameter, if  ;
; so, it invokes a dialog box to obtain the parameters.			     ;
;----------------------------------------------------------------------------;

GetCommandLine proc near
	pushem	es,di,bx,cx
	mov	ax,1			;mark it for success
	cmp	PromptForParams,0ffh	;do we have to prompt for parameters ?
	jnz	GetCommandLineRet	;no.
	mov	di,1			;ID for the dialog
	call	MyMakeProc		;get an instance for the dialog proc
	push	dx			;push args for...
	push	ax			;..freeproc instance
	regptr	pProc,dx,ax
	regptr	pTempName,cx,di		;cx:dx = 1 = template id

; pass hWnd as NULL so that the position of the dialog box is with respect
; to the desktop

	cCall	DialogBox,<hGlobalInstance,pTempName,cx,pProc>
	mov	di,ax			;save return value
	cCall	FreeProcInstance 	;,<pProc> -  already pushed

GetCommandLineRet:
	popem	es,di,bx,cx
	ret

GetCommandLine	endp
;----------------------------------------------------------------------------;
; MyMakeProc: 								     ;
;									     ;
; This routine makes a procedure instance for the dislog box function.       ;
;									     ;
; ENTRY:								     ;
;	DS = Data of app responsible for dialog				     ;
;	DI is WINOLDAP.RC doalog ID					     ;
; EXIT:									     ;
;	DialogID = Input DI						     ;
;	DX:AX is makeprocinstanced address of DialogProc		     ;
;	CX = 0								     ;
; USES:									     ;
;	ALL but DS,ES,SI,DI,SS,BP (C standard)				     ;
;----------------------------------------------------------------------------;

MyMakeProc  proc near

	mov	bx,CodeOFFSET DialogProc;get the address of the dialog function				     
	cCall	MakeProcInstance,<cs,bx,hGlobalInstance>				     
	xor	cx,cx					
	ret								     

MyMakeProc  endp

;----------------------------------------------------------------------------;
; DialogProc:								     ;
;									     ;
; This is the dialog procedure for obtaining the parameters at run time      ;
;									     ;
; ENTRY:								     ;
;	DS = Data of app Dialoging					     ;
; EXIT:									     ;
;	Standard Windows dialog proc return				     ;
;----------------------------------------------------------------------------;

cProc	DialogProc,<PUBLIC,FAR>,<si,di>

	ParmW	dlgHwindow
	ParmW	dlgMsg
	ParmW	dlgWPARAM
	ParmD	dlgLPARAM

cBegin

	mov	si,dlghWindow		;get the handle for the dialog window
	mov	ax,dlgMsg		;get the message ID
	cmp	ax,WM_INITDIALOG	;initialization message ?
	jnz	dp1			;no.

; WM_INITDIALOG

 	mov	cx,DataOffset TickBuf	;title for the parameter dialog box

; we handle only one type of dialog box  - for the parameters.

	regptr	pText,ds,cx
	cCall	SetWindowText,<si,pText>;set the title to app name
	jmp	short dp2		;initialization done.

; look for other type of dialog messages.

dp1:	
	cmp	ax,WM_COMMAND		;is it a WM_COMMAND message
	mov	bx,dlgWPARAM		;load wParm in case it is.

; message other than WM_INITDIALOG and WM_COMMAND are not handled

	mov	ax,0			;return FALSE
	jnz	dp3			;not a WM_COMMAND message

; WM_COMMAND message obtained.

	or	bh,bh			;check for validity
	jnz	dp3			;Commands > 255 not handled
	cmp	bl,IDOK			;OK button pressed ?
	jz	dp1a			;yes.
	cmp	bl,IDCANCEL		;cancel pressed ?
	jz	dp1a			;yes.
	cmp	bl,7			;??
	jnz	dp3			;Commands other than OK CANCEL and 7
					;-are not handled
dp1a:  

; retrieve the parameters from the dialog box.

	mov	ax,10			;ID for dialog item
	mov	bx,dataOffset ParamBuf+2;need to store parameters here

; the command line may already have the parameters needed for command.com to 
; start a bat file. In this case the new parameters must be copied after the
; current string. If this is not the case we will have a '?' in the first
; character position in the buffer.

	mov	byte ptr [bx-1],' '	;start with a blank
	mov	cx,64		        ;max. length of parameters
	cmp	bptr [bx],'?'		;1st char = '?' means not running a bat file
	jz	ReadParamsIn		;ds:bx is right for reading in params

; advance bx to the end of the current parameter line and reduce the no of
; characters that we can read in.

GetToEndOfParams:

	cmp	bptr [bx],0dh		;have we reached the end of string ?
	jz	ReadParamsIn		;ds:bx right for reading in params
	inc	bx			;next position.
	dec	cx			;decrement # chars we can read
	jmp	short GetToEndOfParams	;loop till we reach end of string

ReadParamsIn:

	regptr	pBuf,ds,bx
	cCall	GetDlgItemText,<si,ax,pBuf,cx>
	call	SetCount		;set the count in the buffer
	mov	ax,1			;return ok

dp1b:  

	cCall	EndDialog,<si,ax>	;close the dialog box.

dp2:   

	mov	al,1			;return TRUE

dp3: 

	cwd	 			;return in DX:AX

cEnd
;----------------------------------------------------------------------------;

sEnd	Code

end
