;-------------------------------------------------------------------------
;
; MODULE TTYINIT.ASM - Helper routines for initialization
;		       Handlers for INIT windows messages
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

	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA
createSeg _INIT,INIT,BYTE,PUBLIC,CODE

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	LoadString
externFP	LoadMenu
externFP	GetSubMenu
externFP	GetMenuString
externFP	ModifyMenu
externFP	AppendMenu
externFP	DOS3Call
externFP	GetWinFlags
externFP	GetPrivateProfileInt

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	MyDisableItem
externNP	MyDisableItemMain
externNP	MyEnableItem
externNP	MyEnableItemMain
externNP	Okay
externNP	ReturnKeyBrd

;-----------------------------------------------
;
; External GRABBER Procedures..
; 
externFP	CheckGrbVersion

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externW 	hInst			; Instance handle
externW 	hMenu			; Handle to system menu of app
externW 	hHeirMenu		; Handle to system menu popup of app
externW 	fIcon			; State of app
externW 	WinHeight		; Window height
externW 	WinWidth		; Window width
externB 	pifBehavior		; Behavior
externW 	Anchor			; Flag used in selection logic
externD 	StatusFlags		; Status bits
externD 	StatusFlags2		; More status flags
externD 	pifW386Flags		; even more flags
externB		WinEXTP
externD		VMDCallAddr		; VMDs api call-in address

sEnd		data

sBegin	cdata

externB 	CmdEnvSz
externB 	ProfileSect
externB 	ProfileFile
externW 	GlobalFlags
externB		szFntChange
externB		szMouseInDosBox

sEnd	cdata

sBegin	code
	assumes cs,code

	public	TTYInit
	public	MyModifyMenuItem
	public	TTYinitMenu

;**
;
; TTYInit - Initialize app Display stuff
;
;   Add our extra menu items
;
; ENTRY:
;	DS = Data of app to init
; EXIT:
;	System menu modified
; USES:
;	ALL but DS,SS,BP
;
TTYInit:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	sub	sp,msgMax
	cCall	LoadMenu,<[hInst],0,ID_WOMENU>
	or	ax,ax
	jz	short SKipMenu1
	mov	[hHeirMenu],ax
	mov	bx,sp
	regptr	ssbx,ss,bx
	mov	word ptr ss:[bx],0	; Make sure is a NUL in case LoadString
					;   Fails
	cCall	LoadString,<[hInst],cmEdit,ssbx,msgMax>
SkipMenu1:
	mov	si,[hMenu]
    ;
    ; Edit the accelerators off of the standard items
    ;
	mov	ax,SC_RESTORE
	call	MyModifyMenuItem
	mov	ax,SC_MOVE
	call	MyModifyMenuItem
	mov	ax,SC_SIZE
	call	MyModifyMenuItem
	mov	ax,SC_MINIMIZE
	call	MyModifyMenuItem
	mov	ax,SC_MAXIMIZE
	call	MyModifyMenuItem
	mov	ax,SC_CLOSE
	call	MyModifyMenuItem
    ;
    ; Append the clipboard menu
    ;
	mov	bx,sp
	cCall	AppendMenu,<si,MF_POPUP+MF_STRING,[hHeirMenu],ssbx>
    ;
    ; Add Control to system menu
    ;
	mov	ax,cmControl
	mov	di,sp
	regptr	ssdi,ss,di
	push	ax
	cCall	LoadString,<[hInst],ax,ssdi,msgMax>	 ; Get the string
	or	ax,ax			; Did it work?
	pop	ax
	jz	short CBarf		; No
	cCall	AppendMenu,<si,MF_STRING,ax,ssdi>  ; Add to menu
CBarf:

    ;
    ; Add font dialog to system menu if 3.1 grabber or
    ; if FontChangeEnable is set to 1 in system.ini in nonwindowsapp
    ; section.
    ; We check first if this variable is set. If it is, then we
    ; do not check for grabber version. Else we check for it
    ; and put the fonts dialog if it is 3.1
    ;
	push	es
	push	ds
	mov	bx,SEG _CDATA
	mov	es,bx
	mov	ds,bx
    assumes es,cdata
    assumes ds,cdata
	mov	bx,cdataOffset szFntChange
	regptr	ptrFntChg,es,bx
	mov	ax,cdataOffset ProfileSect
	mov	cx,cdataOffset ProfileFile
	regptr	ptrFile,ds,cx
	regptr	ptrSec,ds,ax
	cCall	GetPrivateProfileInt,<ptrSec,ptrFntChg,0,ptrFile>
	pop	ds
	pop	es
    assumes es,nothing
    assumes ds,data
	or	ax,ax			; set ?
	jnz	SHORT SkipGrbVersionCheck

	mov	bx,dataOffset WinEXTP	; DX:BX -> Paint structure
	regptr	pPntStruc,ds,bx
	cCall	CheckGRBVersion,<pPntStruc>
	cmp	dx,030ah		; feature for 3.1 grabbers and above!
	jb	FBarf
SkipGrbVersionCheck:
	mov	ax,cmFont
	mov	di,sp
	regptr	ssdi,ss,di
	push	ax
	cCall	LoadString,<[hInst],ax,ssdi,msgMax>	 ;Get the string
	or	ax,ax			;Did it work?
	pop	ax
	jz	short FBarf		;No
	cCall	AppendMenu,<si,MF_STRING,ax,ssdi>  ;Add to menu
FBarf:
   ;
   ; By default we have now changed the behavior in win 3.1 from
   ; win 3.0. But for the reason of compatibility, we also provide
   ; mouse behavior as in 3.0
   ; The system.ini variable for that is MOUSEINDOSBOX. If set to false,
   ; we will revert to 3.0 behavior...
   ;
	push	es
	push	ds
	mov	bx,SEG _CDATA
	mov	es,bx
	mov	ds,bx
    assumes es,cdata
    assumes ds,cdata
	mov	bx,cdataOffset szMouseInDosBox	; get this offset
	regptr	ptrMouseChg,es,bx
	mov	ax,cdataOffset ProfileSect
	mov	cx,cdataOffset ProfileFile
	regptr	ptrFile,ds,cx
	regptr	ptrSec,ds,ax
	cCall	GetPrivateProfileInt,<ptrSec,ptrMouseChg,2,ptrFile>
	pop	ds
	pop	es
    assumes es,nothing
    assumes ds,data
	or	[StatusFlags2],fOldMouseWay	; assume 3.0 mouse behavior
	or	ax,ax				; set to 0 ?
	jz	SHORT SkipGrbCheckVer2		; yes
	or	[StatusFlags2],fWinMouse	; mouse is for DOS app
	and	[StatusFlags2],NOT fOldMouseWay	; 3.1 mouse behavior...

SkipSetNewMouse:
    ;
    ; AX = MouseInDosBox
    ; If MouseInDosBox == 1, then we get out. Else we check if
    ; grabber version is 3.1, If Not, then we will set VMDCallAddr
    ; to 0
    ;
	dec	ax
	jz	SHORT SkipGrbCheckVer2
	mov	bx,dataOffset WinEXTP	; DX:BX -> Paint structure
	regptr	pPntStruc,ds,bx
	cCall	CheckGRBVersion,<pPntStruc>
	cmp	dx,030ah		; feature for 3.1 grabbers and above!
	jae	SHORT SkipGrbCheckVer2	; yes
	mov	[VMDCallAddr],0		; do not pass to mouse driver

SkipGrbCheckVer2:

	add	sp,msgMax
	ret


;**
;
; MyModifyMenuItem - Edit menu item text
;
;   This routine edits the indicated control to one word. This is used to
;	trim the Accelerator key text off of the end of the standard menu
;	items because WIN386 doesn't support the accelerators.
;
; ENTRY:
;	DS = Data of app to modify
;	AX = Menu ID/String ID for Item
;	SI = hMenu
; EXIT:
;	Indicated item edited
; USES:
;	ALL but DS,SI,SS,BP
;
MyModifyMenuItem:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	sub	sp,msgMax
	mov	di,sp			; ss:di points at buffer
	regptr	ssdi,ss,di
	push	ax
	cCall	LoadString,<hInst,ax,ssdi,msgMax>      ; Get the string
	or	ax,ax			; Did it work?
	pop	ax
	jz	short MBarf		; No
	cCall	ModifyMenu,<si,ax,MF_STRING+MF_BYCOMMAND,ax,ssdi>
MBarf:
	add	sp,msgMax
	ret

;**
;
; TTYinitMenu - Handler for WM_INITMENU
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	ES:DI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	System menu dealt with
;	DX = AX = 0
; USES:
;	C standard
;
TTYinitMenu:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	btr	[StatusFlags],fSwitchBackBit	; Clear this
    ;
    ; Disable SC_TASKLIST if CTRL-ESC is disabled else enabled
    ;
	mov	ax,SC_TASKLIST
	bt	[pifW386Flags],fCTRLESCdisBit
	jnc	short EnabTM
	call	MyDisableItemMain
	jmp	short TMDone

EnabTM:
	call	MyEnableItemMain
TMDone:
	cmp	[fIcon],SIZEICONIC	; App ICONIC?
	jnz	short mitni		; No
    ;
    ; App is ICONIC (true for Full Screen), disable Select, Scroll
    ;
	mov	ax,cmMark
	call	MyDisableItem
	mov	ax,cmScroll
	call	MyDisableItem
    ;
    ; Check for SUSPENDED full screen. If suspended, also disable MAXIMIZE
    ;	MINIMIZE and RESTORE
    ;
	bt	[StatusFlags],fWindowedBit    ; Full screen?
	jc	short mitni		; No, go do paste
	bt	[StatusFlags],SuspendedBit	; Suspended?
	jnc	short mitni		; No, go do paste
	mov	ax,SC_MAXIMIZE
	call	MyDisableItemMain	; Disable Maximize
	mov	ax,SC_MINIMIZE
	call	MyDisableItemMain	; Disable Minimize
	mov	ax,SC_RESTORE
	call	MyDisableItemMain	; Disable Restore
    ;
    ; Disable Paste if app not running, Mark, Scroll or Paste in progress,
    ;	else enabled
    ;
mitni:
	mov	ax,cmPaste
	test	[StatusFlags],fPasting+Terminate+Destroyed+Suspended+fSelect+fScroll
	jnz	short mit1b		; Disable paste
	bt	[StatusFlags],CreatedBit; Created?
	jnc	short mit1b		; No, disable paste
	call	MyEnableItem		; Enable paste
	jmp	short mit2

mit1b:	call	MyDisableItem

    ;
    ; If App is not ICONIC
    ; Disable Scroll if app has no scroll bars, or in Mark mode
    ;	else enabled
    ;
mit2:
	cmp	[fIcon],SIZEICONIC	; App ICONIC?
	jz	short mit4		; yes, skip this
	mov	ax,cmScroll
	mov	cx,[WinWidth]		; Hscroll
	or	cx,[WinHeight]		; ored with Vscroll zero (no bars)?
	jz	short mit2b		; Yes disable scroll
	bt	[StatusFlags],fSelectBit; In mark mode?
	jc	short mit2b		; Yes, disable scroll
	call	MyEnableItem
	jmp	short mitS

mit2b:	call	MyDisableItem

    ;
    ; App is not ICONIC
    ; Disable Mark if in scroll mode, else enabled
    ;
mitS:
	mov	ax,cmMark
	bt	[StatusFlags],fScrollBit ; In scroll mode?
	jc	short mit3		; Yes, disable select (mark)
	call	MyEnableItem		; Enable Select
	jmp	short mit4

mit3:	call	MyDisableItem
mit4:
    ;
    ; If app is terminated  enable close, disable settings.
    ;	else in not fEnableClose disable close, enable settings
    ;
	mov	ax,SC_CLOSE
	bt	[StatusFlags],TerminateBit ; App running?
	jc	short mit4b		; No, enable close, disable settings
	bt	[pifW386Flags],fEnableCloseBit	; Enable close always?
	jc	short mit4a		; Yes
	bt	[StatusFlags],fBackgroundBit ; Background?
	jc	short mit4d		; Yes, close disabled
	bt	[StatusFlags2],fEverFocusBit ; Ever had focus?
	jnc	short mit4a		; No, close is enabled
mit4d:
	call	MyDisableItemMain	; Disable close
mit4c:
	mov	ax,cmControl
	call	MyEnableItemMain	; Enable Settings
	jmp	short mit5

mit4a:
	call	MyEnableItemMain	; Enable Close
	jmp	short mit4c

mit4b:
	call	MyEnableItemMain	; Enable close
	mov	ax,cmControl
	call	MyDisableItemMain	; Disable Settings
mit5:
mit6:
    ;
    ; If app has active selection, enable Copy; else disabled
    ;
	mov	ax,cmCopy
	cmp	byte ptr [Anchor],-1	; selection?
	jz	short mit6a		; no, Disabled
	call	MyEnableItem		; Enable copy
	jmp	short mit7

mit6a:
	call	MyDisableItem		; Disable Copy
mit7:
mit8:
	jmp	Okay			; All done

sEnd	code

sBegin	init
	assumes cs,init

	public	InitGlobalVars

;**
;
; InitGlobalVars - Initialize Global variables:
;
; ENTRY:
;	None
; EXIT:
;	Sets the CmdEnvSz stuff
; USES:
;	ALL but DS,BP
;
InitGlobalVars:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	ds
	sub	sp,msgMax
	mov	di,sp
	regptr	ptrVar,ss,di
	cCall	LoadString,<hInst,psCmdEnv,ptrVar,msgMax>
	or	ax,ax			; Did it work?
	jz	short IGVDone		; No
	mov	ax,SEG _CDATA
	mov	ds,ax
    assumes ds,cdata
	cCall	GetWinFlags
	test	ax,WF_PAGING
	jnz	short GotPaging
	or	[GlobalFlags],NoPaging
GotPaging:
	mov	ax,3000h
	cCall	DOS3Call
	xchg	ah,al
	cmp	ax,0314h		; 3.20
	jb	short IGVDone
	mov	ax,cdataOffset ProfileSect
	mov	cx,cdataOffset ProfileFile
	regptr	ptrFile,ds,cx
	regptr	ptrSec,ds,ax
	cCall	GetPrivateProfileInt,<ptrSec,ptrVar,0,ptrFile>
	or	ax,ax
	jz	short IGVDone
	cmp	ax,160
	jae	short valok1
	mov	ax,160
valok1:
	cmp	ax,32768
	jbe	short valok2
	mov	ax,32768
valok2:
	mov	cx,5
	mov	bx,10
	mov	di,cdataoffset CmdEnvSz+4
IntToASCZ:
	xor	dx,dx
	div	bx
	add	dl,'0'
	mov	byte ptr [di],dl
	dec	di
	loop	IntToASCZ
	or	[GlobalFlags],HaveCmdEnvSz
IGVDone:
	add	sp,msgMax
	pop	ds
	ret

sEnd	init
	end
