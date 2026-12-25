;-------------------------------------------------------------------------
;
; MODULE TTYDLG.ASM - Code for Winoldap Dialogs. See WINOLDAP.RC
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
	NOMDI		= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc
	include wshelloc.inc
	include vmda.inc
	include spsize.inc
	include pifoff.inc
	.list

.erre fExclAppBit-DescSHFT	EQ  VD_F_ExclusiveBit
.erre fBackgroundBit-DescSHFT	EQ  VD_F_BackgroundBit
.erre fWindowedBit-DescSHFT	EQ  VD_F_WindowBit

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	GetDlgItemText
externFP	GetDlgItemInt
externFP	SetDlgItemInt
externFP	CheckDlgButton
externFP	EndDialog
externFP	CreateDialog
externFP	UpdateWindow
externFP	Yield
externFP	DialogBox
externFP	FreeProcInstance
externFP	MakeProcInstance
externFP	SetWindowText
externFP	SetDlgItemText
externFP	SetSysModalWindow
externFP	GetWindowRect
externFP	ClipCursor
externFP	MessageBox
externFP	LoadString
externFP	SetDlgItemText
externFP	CheckRadioButton
externFP	IsDlgButtonChecked
externFP	FlashWindow
externFP	SetTimer
externFP	GetCaretBlinkTime
externFP	KillTimer
externFP	GetMessage
externFP	PeekMessage
externFP	TranslateMessage
externFP	DispatchMessage
externFP	SetFocus
externFP	SetActiveWindow
externFP	SendDlgItemMessage
externFP	GetDesktopWindow
externFP	AnsiToOemBuff
externFP	SendMessage
externFP	GetNumTasks

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	SetCount
externNP	Beep
externNP	TTYWindowMode
externNP	TTYDisplayMode
externNP	TTYPhysicalMode
externNP	TTYDestroy
externNP	SetPhysState
externNP	ReturnKeyBrdFORCE
externNP	SetVMState
externNP	GetVMState
externNP	OkayResp
externNP	AssignKeyBrd
externNP	FlushMessageMSG
externNP	CheckDestroy

ifdef	DBCS_IME
externNP	EnableIME
endif
;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externW 	hInst			; Instance handle
externW 	hBoxParent		; Window handle dialog box parent
externW 	hTTYWnd 		; Window handle of app
externW 	DialogID		; Storage for ID of current dialog
externW 	fIcon			; ICONic flag
externB 	pifTitle		; Title of program
externB 	InBuf			; Buffer
externB 	NoMemMsg		; Pointer to the pre-loaded memory error message
externB 	NoMemMsgnc		; Pointer to the pre-loaded memory error message
externB 	OutBuf			; Buffer
externD 	StatusFlags		; Status bits
externD 	StatusFlags2		; More Status bits
externB 	ContpifTitle		; Contention App title
externB 	Contdev 		; Contention device name
externD 	ThisVM			; VMID of this app
externB 	CRVMdata		; Create VM data block
externW 	Ring1DSSel		; Alias for WIN386 DS
externD 	VM1_Handle		; VM1 VM Handle
externW 	TimerID 		; Storage for timer ID of FlashWindow code
externW 	FlashToggle		; Flag for flash window stuff
externB 	Msg2			; Message structure
externD 	ShellCallAddr		; Address to call shell at
externW 	ThisPhysEnt		; Pointer to Phys VM Table entry for this app
externB 	ExitCode		; Exit code

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

externB 	PhysVMTable	; Table for Phys VMs
externB 	PhysVMTableEnd	; End of Table for Phys VMs

sEnd	cdata

sBegin	code
	assumes cs,code

	public	GetCommandLine
	public	MyMakeProc
	public	ShowError
	public	ShowErrorExtended
	public	ShowMessage
	public	ShowMessage2
	public	ShowMessageRet
	public	MyMessageBox
	public	DestroyDlg
	public	SuspendDlg
	public	ResumeDlg
	public	CrashDlg
	public	PaintDlg
	public	ScreenDlg
	public	DisplayDlg
	public	ContentionDlg
	public	ControlDlg
	public	SetControlDlgState
	public	TTYContentEvent
	public	FlashMyWindowWait

;**
;
; CrashDlg - Put up Crashed VM dialog
;
; ENTRY:
;	DS = Data of app dialoging
;	EDI = Message lParam (message ID) for crash message
; EXIT:
;	DI is response code from dialog
; USES:
;	ALL but DS,SS,BP
;
CrashDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	edx,SHELL_Get_TermInfo
	call	[ShellCallAddr]
	test	eax,0FFFF0000h			; Extended crash error?
	jz	StdCrash			; No
	ror	eax,16				; High wrd of ext err to low wrd
	cmp	ax,8001h			; Proper Crash ID?
	je	short OkNuke1
	cmp	ax,0001h			; Proper Crash ID?
	jne	StdCrash			; No
OkNuke1:
	ror	eax,16
	cmp	ax,9				; In range?
	ja	StdCrash			; No
	je	short CustMsg			; 9 is custom crash message
	cmp	ax,7				; Device name forms (7 and 8)
	jae	short DevCrsh			; 7,8 special case with DEV nm
	cmp	eax,VDAE_UserNuke
	je	short StdCrash			; Shouldn't see this one.....
	add	ax,msgCrash
	test	eax,VDAE_OkNukeMask
	jz	short DoCrsh
	add	ax,OKCRASHBIAS
	jmp	short DoCrsh

CustMsg:
	call	FlushMessageMSG 		; FLUSH out backed up
	jmp	short DoneCrsh			;   messages from Devices

DevCrsh:
	or	edx,edx
	jz	short StdCrash			; Shouldn't happen
	add	ax,msgCrash
	test	eax,VDAE_OkNukeMask
	jz	short BadCrsh
	add	ax,OKCRASHBIAS
BadCrsh:
	mov	bx,msgMax
	sub	sp,bx
	mov	di,sp
	mov	ss:[di],bh			; zero terminate
	regptr	pMsg,ss,di
	push	edx
	cCall	LoadString,<hInst,ax,pMsg,bx>
	pop	edx
	or	ax,ax
	jz	short StdCrashP
	movzx	bx,byte ptr ss:[di]
	add	bx,di
	push	ds
	push	di
	push	ss
	pop	es
	mov	ds,[Ring1DSSel]
    assumes ds,nothing
	movzx	edi,bx
	mov	esi,edx
	mov	ecx,8
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
;******
	db	67h				; 80386 B1 errata #7 workaround
	nop
;******
	pop	di
	pop	ds
    assumes ds,data
	lea	di,[di+1]
CrshOK:
	mov	si,MB_OK+MB_ICONHAND		; select "Ok" menu
	xor	cx,cx				; Standard caption
	call	MyMessageBox
	add	sp,msgMax
	jmp	short DoneCrsh

StdCrashP:
	add	sp,msgMax
StdCrash:
	mov	ax,msgCrash
DoCrsh:
	mov	si,MB_OK+MB_ICONHAND	; select "Ok" menu
	call	ShowMessage2
DoneCrsh:
	mov	di,IDOK
	ret

;**
;
; DestroyDlg - Put up Destroy VM dialog
;
; ENTRY:
;	DS = Data of app dialoging
; EXIT:
;	DI is response code from dialog
; USES:
;	ALL but DS,ES,SI,SS,BP
;
DestroyDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	di,DID_DESTROY
	jmp	dodlg

;**
;
; ScreenDlg - Put up Screen app only dialog
;
; ENTRY:
;	DS = Data of app dialoging
; EXIT:
;	DI is response code from dialog
; USES:
;	ALL but DS,ES,SI,SS,BP
;
ScreenDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; This message can result from being called to PAINT.
    ;	These paints CAN be during "re-paint everything after switch
    ;	to Windows", give USER a chance to finish the painting before message.
    ;
	cCall	Yield
	cCall	Yield
    ;
    ; Note that this message MUST BE SYSTEMMODAL because otherwise we
    ;	can re-enter the grabber to do PAINTS which will result in infinite
    ;	nesting of this message.
    ;
	mov	ax,msgNotWind
	mov	si,MB_OK+MB_ICONEXCLAMATION+MB_SYSTEMMODAL ; select "Ok" menu
	call	ShowMessage2
	mov	di,IDOK
	ret

;**
;
; PaintDlg - Put up can't paint window dialog
;
; ENTRY:
;	DS = Data of app dialoging
; EXIT:
;	DI is response code from dialog
; USES:
;	ALL but DS,ES,SI,SS,BP
;
PaintDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; This message can result from being called to PAINT.
    ;	These paints CAN be during "re-paint everything after switch
    ;	to Windows", give USER a chance to finish the painting before message.
    ;
	cCall	Yield
	cCall	Yield
	mov	ax,msgNoPaint
	mov	si,MB_OK+MB_ICONHAND		; select "Ok" menu
	call	ShowMessage2
	mov	di,IDOK
	ret

;**
;
; DisplayDlg - Put up Can't switch to display mode now dialog
;
; ENTRY:
;	DS = Data of app dialoging
; EXIT:
;	DI is response code from dialog
; USES:
;	ALL but DS,ES,SI,SS,BP
;
DisplayDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ax,msgCanDisp
	mov	si,MB_OK+MB_ICONEXCLAMATION	; select "Ok" menu
	call	ShowMessage2
	mov	di,IDOK
	ret

;**
;
; TTYContentEvent - Display a contention dialog
;
;	This is WM_USER+29 message
;
; ENTRY:
;	SS = DS = Data of app contending
;	CX = wParam from Windows message NOT USED
;	EDI = lParam from Windows message ID
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYContentEvent:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	mov	edx,SHELL_Get_Contention_Info
	call	[ShellCallAddr]
	push	edx				; Save "OTHER" VM handle
	push	ss
	pop	es
    assumes es,data
	mov	ds,[Ring1DSSel]
    assumes ds,nothing
    ;
    ; Set device name
    ;
	mov	edi,dataOffset Contdev	; Goes here
	mov	ecx,4
	cld
	rep	movs word ptr es:[edi],word ptr ds:[esi]
	xor	al,al
	stosb				; NUL terminate
    ;
    ; Find "other" VM and set his name
    ;
	pop	eax
	push	eax
	cmp	eax,[VM1_Handle]	; Is other guy Windows?
	jz	short SetOthWind	; Yes, special case
	mov	di,SEG _CDATA
	mov	es,di
    assumes es,cdata
	mov	di,cdataOffset PhysVMTable
Lloopz:
	cmp	di,cdataOffset PhysVMTableEnd
IFDEF DEBUG
	jb	short NostallBadCon
	mov	esi,codeOffset NoVmMess
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short NostallBadCon

NoVmMess db	"Could not find device owner contentio VM",0

NostallBadCon:
ELSE
	jae	short CER			; Hmmm... Couldn't find him!!!!
ENDIF
	cmp	es:[di.Phys_VM_Whnd],0
	jz	short NextPz
	cmp	eax,es:[di.Phys_VM_VMHand]	; Guy I'm looking for?
	jz	short GotItz			; Yes
NextPz:
	add	di,SIZE Phys_VM_Ent		; Next
	jmp	short Lloopz

SetOthWind:
	mov	[ContpifTitle],-1		; Indicate other guy is Windows
	jmp	short OthSet

GotItz:
	mov	ds,es:[di.Phys_VM_SS]		; Point at HIS data segment
    assumes ds,nothing
	push	ss
	pop	es
    assumes es,data
	mov	si,dataOffset pifTitle		; His is here
	mov	di,dataOffset ContpifTitle	; Goes here
	mov	cx,PTITLELEN
	cld
	rep	movsb				; Transfer his name
OthSet:
	push	ss
	pop	ds
    assumes ds,data
	call	ContentionDlg
CER:
	push	ss
	pop	ds
    assumes ds,data
	pop	ecx		; Assume given to "other" VM
	cmp	di,2		; Assumption Correct?
	jz	OkayResp	; Yes
	mov	ecx,[ThisVM]	; Adjust assumption
	jmp	OkayResp

;**
;
; ContentionDlg - Handle Contention event dialog
;
; ENTRY:
;	DS = Data of app dialoging
;	pifTitle -> Title of 1st app (NUL terminated)
;	ContpifTitle -> Title of 2nd app (NUL terminated)
;	Contdev -> Device name being contended (NUL terminated)
;
; EXIT:
;	DI is response code from dialog
;	    = 1 if 1st app [ThisVM] gets device
;	    = 2 if 2nd app (the "other" VM) gets device
; USES:
;	ALL but DS,ES,SI,SS,BP
;
ContentionDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	di,DID_CONTENTION
	jmp	short dodlg

;**
;
; ControlDlg - Handle Control dialog for system menu Control Item
;
; ENTRY:
;	DS = Data of app dialoging
; EXIT:
;	DI is response code from dialog
;	    Always 1 (OK) in case of this dialog
; USES:
;	ALL but DS,SI,SS,BP
;
ControlDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fDialogBit ; are we already dialoging?
	jc	short CtrlRetOK 	 ; Yes, don't nest the control dialog
	mov	di,DID_SETTINGS
	call	dodlg
	cmp	di,-2
	jnz	short CtrlRet
	call	TTYDestroy
CtrlRetOK:
	mov	di,1
CtrlRet:
	ret

;**
;
; SuspendDlg - Put up Suspend not allowed dialog
;
; ENTRY:
;	DS = Data of app dialoging
; EXIT:
;	DI is response code from dialog
; USES:
;	ALL but DS,ES,SI,SS,BP
;
SuspendDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ax,msgSuspErr
	mov	si,MB_OK+MB_ICONASTERISK	; select "Ok" menu
	call	ShowMessage2
	mov	di,IDOK
	ret

;**
;
; SuspendDlg - Put up can't resume dialog
;
; ENTRY:
;	DS = Data of app dialoging
; EXIT:
;	DI is response code from dialog
; USES:
;	ALL but DS,ES,SI,SS,BP
;
ResumeDlg:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ax,msgResmErr
	mov	si,MB_OK+MB_ICONASTERISK	; select "Ok" menu
	call	ShowMessage2
	mov	di,IDOK
	ret


;**
;
; GetCommandLine - Put up Parameters dialog
;
; ENTRY:
;	DS = Data of app dialoging
; EXIT:
;	DI is response code from dialog
; USES:
;	ALL but DS,ES,SI,SS,BP
;
GetCommandLine:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	di,DID_PARAMETERS	; App parameters Dialog
dodlg:
	bts	[StatusFlags],fFlashWndBit
	test	[StatusFlags],fActive + fDialog ; Am I the active window?
	jnz	short YesDoDlg		; Yes, go ahead and dialog
	bt	[StatusFlags],CreatedBit
	jnc	short YesDoDlg		; If during startup, don't wait
	bt	[StatusFlags2],fShowMainWndBit
	jnc	short YesDoDlg		; If during startup, don't wait
    ;
    ; If this is a sysmodal dialog, I must force myself....
    ;	NOTE: DID_PARAMETERS isn't SYSMODAL but it is put up before
    ;	      the app window is visible so we need to treat it special
    ;
	cmp	di,DID_CONTENTION
	je	short DialogForceMe	; Dialog is sysmodal
	cmp	di,DID_PARAMETERS
	je	short YesDoDlg		; Dialog is special
DialogWait:
	call	FlashMyWindowWait
	jmp	short YesDoDlg

DialogForceMe:
	cmp	[fIcon],SIZEICONIC		; Are we ICONIC?
	jz	short ForceIcon 		; Yes
	cmp	[fIcon],SIZEPHYSWAKEUP		; Are we ICONIC (alternate)?
	jz	short ForceIcon 		; Yes
	cCall	SetFocus,<[hTTYWnd]>
	jmp	short YesDoDlg

ForceIcon:
	cCall	SetActiveWindow,<[hTTYWnd]>
YesDoDlg:
	call	ReturnKeyBrdFORCE
	btr	[StatusFlags],fFlashWndBit
	btr	[StatusFlags2],fDoingAltSpaceBit ; Reset This to cancel ALT-SPACE in progress
	bts	[StatusFlags],fDialogBit ; Say we are dialoging
	pushf				; Save previous setting of fDialog
	jc	short GoAhead		; Already dialoging
	cmp	di,DID_CONTENTION	; Contention is only SYSMODAL dialog
	jne	short GoAhead		; Not sys modal dialog
	bt	[StatusFlags],fWindowedBit ; From Full Screen?
	jc	short GoAhead		; Not from full screen
    ;
    ; We are putting up a SYS MODAL dialog after probably just asking windows
    ;	to repaint. We will "pause" to give everyone a chance to paint.
    ;
	cCall	Yield
	cCall	GetDesktopWindow
	cCall	UpdateWindow,<ax>
GoAhead:
	cmp	[ThisPhysEnt],0
	je	short NoSet4
	call	SetPhysState
NoSet4:
	call	MyMakeProc
	push	dx			; push args for...
	push	ax			; ..freeproc instance
	regptr	pProc,dx,ax
	regptr	pTemp,cx,di
	push	[hBoxParent]
	cCall	DialogBox,<hInst,pTemp,hBoxParent,pProc>
ifdef	DBCS_IME
	push	ax
	xor	ax,ax
	call	EnableIME
	pop	ax
endif
	pop	[hBoxParent]
	mov	di,ax				; save return value
	cCall	FreeProcInstance ; ,<pProc>	; already pushed
	popf				; recover previous setting of fDialog
	jc	short NoClear1
	btr	[StatusFlags],fDialogBit ; Finished dialoging
	cmp	[ThisPhysEnt],0
	je	short NoClear1
	call	SetPhysState
	call	AssignKeyBrd			; time for me to get keyboard
	push	di
	call	CheckDestroy
	pop	di
NoClear1:
	cmp	di,-1			; Not enough memory?
	jz	short NoMM		; yes
	ret

NoMM:
	mov	ax,msgNoMem		; Error no memory
	call	ShowError
	mov	di,IDCANCEL
	cmp	[DialogID],DID_SETTINGS ; Control is cancel
	jz	short NOMRet
	cmp	[DialogID],DID_DESTROY	; Terminate is cancel
	jz	short NOMRet
	mov	di,IDOK 		; Others are OK
NOMRet:
	ret

;**
;
; MyMakeProc - Set up a WINOLDAP dialog box
;
; ENTRY:
;	DS = Data of app responsible for dialog
;	DI is WINOLDAP.RC dialog ID
; EXIT:
;	DialogID = Input DI
;	DX:AX is makeprocinstanced address of DialogProc
;	CX = 0
; USES:
;	ALL but DS,ES,SI,DI,SS,BP (C standard)
;
MyMakeProc:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	[DialogID],di			; Save the ID
	mov	bx,codeOffset DialogProc
	regptr	csbx,cs,bx
	cCall	MakeProcInstance,<csbx,hInst>	; Party
	xor	cx,cx
	ret

;**
;
; DialogProc - Windows proc for all of the WINOLDAP dialogs
;
; ENTRY:
;	DS = Data of app Dialoging
; EXIT:
;	Standard Windows dialog proc return
;	Dialog values set depending on the particular dialog
; USES:
;	C standard
;
cProc	DialogProc,<PUBLIC,FAR>,<si,di>
	ParmW	dlghWindow
	ParmW	dlgMsg
	ParmW	dlgWPARAM
	ParmD	dlgLPARAM
cBegin
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	si,dlghWindow
	mov	ax,dlgMsg
	cmp	ax,WM_INITDIALOG
	jnz	dp1
    ;
    ; WM_INITDIALOG
    ;
	mov	[hBoxParent],si 		    ; Set parent for subsequent dialogs
	cmp	byte ptr [DialogID],DID_CONTENTION  ; Contention?
	je	short dpSetSysMod		    ; Yes, contention ALWAYS SYSMODAL
	bt	[StatusFlags2],fShowMainWndBit	    ; At init time?
	jc	short NoSetSysMod		    ; No
    ;
    ; If we have not done the initial ShowWindow on our TOP level window
    ;	the top level window is hidden and dialogs must ALL be SYSMODAL
    ;
dpSetSysMod:
	cCall	SendMessage,<[hTTYWnd],WM_CANCELMODE,0,0,0>
	cCall	SetSysModalWindow,<si>
NoSetSysMod:
	cmp	byte ptr [DialogID],DID_SETTINGS    ; Control dialog?
	je	short IniCtrl			    ; Is control
	cmp	byte ptr [DialogID],DID_PARAMETERS  ; Parms?
	je	short IniParms			    ; Is parms
	cmp	byte ptr [DialogID],DID_CONTENTION  ; Contention?
	jne	short dpSetTit			    ; No
    ;
    ; Contention dialog
    ;
	regptr	pText,ds,bx
	mov	bx,dataOffset pifTitle
	cCall	SetDlgItemText,<si,CONT_APP2,pText>; Radio button for me
	mov	bx,dataOffset ContpifTitle
	cmp	byte ptr [bx],-1	   ; Windows?
	jz	short NoOth		   ; Yes, don't set text
	cCall	SetDlgItemText,<si,CONT_APP1,pText>; Radio button for other guy
NoOth:
	mov	bx,dataOffset Contdev	   ; Contention device name
	cCall	SetDlgItemText,<si,CONT_DEV,pText>; Text of device
	cCall	CheckRadioButton,<si,CONT_APP2,CONT_APP1,CONT_APP1>; Check Other guys button
	bt	[StatusFlags2],fShowMainWndBit
	jmp	dp2

IniParms:
	cCall	SendDlgItemMessage,<si,PARM_PARAMS,EM_LIMITTEXT,126,0,0>
	jmp	short dpSetTit

IniCtrl:
	call	SetControlDlgState
dpSetTit:
	mov	bx,dataOffset pifTitle
	cCall	SetWindowText,<si,pText>; Title is app name
	jmp	dp2				; not sysmodal

dp1:	cmp	ax,WM_COMMAND
	mov	bx,dlgWPARAM
    ;
    ; Messages other than WM_INITDIALOG and WM_COMMAND are not handled
    ;
	mov	ax,FALSE
	jnz	dp3
    ;
    ; WM_COMMAND
    ;
	or	bh,bh
	jnz	dp3			; Commands > 255 not handled
	cmp	bl,IDOK 		; OK ends dialogs for all
	jz	dp1a
	cmp	byte ptr [DialogID],DID_SETTINGS ; Control?
	jz	short ControlAct	; Yes
	cmp	byte ptr [DialogID],DID_CONTENTION ; Contention?
	jnz	dp1c			; No
	cmp	bl,IDCANCEL
	jz	dp1a			; Cancel same as OK on CONTENTION
	cmp	bl,CONT_APP2
	jb	dp3			; For contention only OK 20 and 21 are handled
	sub	bl,CONT_APP2
	jnz	short CheckApp2
	cCall	CheckRadioButton,<si,CONT_APP2,CONT_APP1,CONT_APP2>; Check app 2
	jmp	dp2

CheckApp2:
	cmp	bl,1
	jnz	dp3
	cCall	CheckRadioButton,<si,CONT_APP2,CONT_APP1,CONT_APP1>; Check app 1
	jmp	dp2

ControlAct:
	xor	ax,ax			; Return for CANCEL is 0
	cmp	bl,SETT_CAN		; CANCEL?
	jz	dp1b			; Yes, forget it
	dec	ax			; Return for TERMINATE is -2
	dec	ax
	cmp	bl,SETT_TERM		; Terminate?
	jz	dp1b			; Yes, done
Ctrl1:
	bt	[StatusFlags],CreatedBit
	jnc	short NoSet
	test	[StatusFlags],Terminate+Destroyed
	jz	short Ctrl2
NoSet:
    ;
    ; SetControlDlgState does a bunch of SetDialogItemxxx calls which
    ;	come through here as WM_COMMANDs. Don't get stuck in an infinite
    ;	loop going ever deeper on the stack!
    ;
	bts	[StatusFlags2],fCtrlResetBit
	jc	dp2
	call	Beep
	call	SetControlDlgState
	btr	[StatusFlags2],fCtrlResetBit
	jmp	dp2

CtrlTable label word
	dw	codeOffset dp3		; 0
	dw	codeOffset dp3		; 1
	dw	codeOffset dp3		; 2
	dw	codeOffset dp3		; 3
	dw	codeOffset dp3		; 4
	dw	codeOffset CtrlWind	; 5
	dw	codeOffset CtrlScr	; 6
	dw	codeOffset dp3		; 7
	dw	codeOffset CtrlBack	; 8
	dw	codeOffset CtrlExcl	; 9
	dw	codeOffset CtrlFPri	; 10
	dw	codeOffset CtrlBPri	; 11

MaxCtrlItem	equ (($-CtrlTable)/2)-1

.erre SETT_WIND    EQ  5
.erre SETT_FSCN    EQ  6
.erre SETT_BACK    EQ  8
.erre SETT_EXCL    EQ  9
.erre SETT_FPRI    EQ  10
.erre SETT_BPRI    EQ  11

Ctrl2:
	cmp	bl,MaxCtrlItem
	ja	dp3
	shl	bx,1
	jmp	cs:[bx.CtrlTable]

CtrlWind:
	cCall	CheckRadioButton,<si,SETT_WIND,SETT_FSCN,SETT_WIND>
	jmp	dp2

CtrlScr:
	cCall	CheckRadioButton,<si,SETT_WIND,SETT_FSCN,SETT_FSCN>
	jmp	dp2

CtrlExcl:
	cCall	IsDlgButtonChecked,<si,SETT_EXCL>
	or	ax,ax
	jz	short SetC2
	mov	ax,0FFFFh
SetC2:
	not	ax
	cCall	CheckDlgButton,<si,SETT_EXCL,ax>
	jmp	dp2

CtrlBack:
    ;
    ; Make sure fEverFocus gets set if the background bit gets played with
    ;	in settings. This is so close gets properly enabled/disabled.
    ;
	bts	[StatusFlags2],fEverFocusBit
	cCall	IsDlgButtonChecked,<si,SETT_BACK>
	or	ax,ax
	jz	short SetC1
	mov	ax,0FFFFh
SetC1:
	not	ax
	cCall	CheckDlgButton,<si,SETT_BACK,ax>
	jmp	dp2

CtrlFPri:
	mov	di,SETT_FPRI
	jmp	short PriCmd

CtrlBPri:
	mov	di,SETT_BPRI
PriCmd:
	mov	ecx,dlgLPARAM
	shr	ecx,16
	cmp	cx,EN_CHANGE
	jnz	dp2
	push	ax
	mov	bx,sp
	regptr	lpTrans2,ss,bx
	push	bx
	cCall	GetDlgItemInt,<si,di,lpTrans2,0>
	pop	bx
	cmp	word ptr ss:[bx],0
	jz	short BadPri
	cmp	ax,10000
	ja	short BadPri
PriCDone:
	pop	ax
	jmp	dp2

BadPri:
	call	Beep
	mov	ax,[CRVMdata.VD_BPriority]
	mov	cx,[CRVMdata.VD_FPriority]
	cmp	di,SETT_BPRI
	jz	short ResetPri
	mov	ax,cx
ResetPri:
	cCall	SetDlgItemInt,<si,di,ax,0>
	jmp	short PriCDone

dp1c:
	cmp	bl,IDCANCEL
	jnz	dp3			; Commands other than OK CANCEL
					;    are not handled
dp1a:
	cmp	byte ptr [DialogID],DID_CONTENTION   ; Contention?
	jnz	short ChckCtrlE 	; No
    ;
    ; Find out which radio button is checked and return its indicator
    ;
	cCall	IsDlgButtonChecked,<si,CONT_APP2>
	or	ax,ax
	mov	ax,1			; Assume app 2
	jnz	dp1b			; Assumption correct
	inc	ax			; Must be app 1
	jmp	dp1b			; Done

ChckCtrlE:
	cmp	byte ptr [DialogID],DID_SETTINGS ; Control?
	jnz	ChckComDl		; No
	push	si
	cCall	IsDlgButtonChecked,<si,SETT_EXCL>
	or	ax,ax
	jz	short CtrlP
	bts	[StatusFlags],fExclAppBit
	jc	short CtrlPB
	jmp	short CtrlPSet

CtrlP:
	btr	[StatusFlags],fExclAppBit
	jnc	short CtrlPB
CtrlPSet:
    ;
    ; NOTE: Since we are in the middle of a Dialog we know that the VM does
    ;	    not have the focus right now.
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
CtrlPB:
	pop	si
	push	si
	cCall	IsDlgButtonChecked,<si,SETT_WIND>
	or	ax,ax
	jz	short CtrlS
	push	[DialogID]
	call	TTYWindowMode
	bts	[StatusFlags],fDialogBit ; Window guy can dialog
	cmp	[ThisPhysEnt],0
	je	short NoSet3
	call	SetPhysState
NoSet3:
	pop	[DialogID]
	jmp	short CtrlB

CtrlS:
	push	[DialogID]
	call	TTYDisplayMode
	bts	[StatusFlags],fDialogBit ; Display guy can dialog
	cmp	[ThisPhysEnt],0
	je	short NoSet2
	call	SetPhysState
NoSet2:
	pop	[DialogID]
CtrlB:
	pop	si
	push	si
	cCall	IsDlgButtonChecked,<si,SETT_BACK>
	or	ax,ax
	jnz	short CtrlSetB
	bt	[StatusFlags],fPastingBit	; Paste going on?
	jc	short CtrlBa		; Yes, do different bit
	btr	[StatusFlags],fBackgroundBit
	jnc	short CtrlDoPri
	jmp	short VDMM_SetB

CtrlBa:
	bts	[StatusFlags],fRestFgrndBit
	jmp	short CtrlDoPri

CtrlBb:
	btr	[StatusFlags],fRestFgrndBit
	jmp	short CtrlDoPri

CtrlSetB:
	bt	[StatusFlags],fPastingBit	; Paste going on?
	jc	short CtrlBb		; Yes, do different bit
	bts	[StatusFlags],fBackgroundBit
	jc	short CtrlDoPri
VDMM_SetB:
    ;
    ; NOTE: Since we are in the middle of a Dialog we know that the VM does
    ;	    not have the focus right now.
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
CtrlDoPri:
	pop	si
	push	si
	push	ax
	mov	di,sp
	regptr	lpTrans,ss,di
	cCall	GetDlgItemInt,<si,SETT_FPRI,lpTrans,0>
	mov	cx,0FFFFh
	cmp	word ptr ss:[di],0
	jz	short NoFgndPri
	cmp	ax,10000
	ja	short NoFgndPri
	mov	cx,ax
NoFgndPri:
	push	cx
	cCall	GetDlgItemInt,<si,SETT_BPRI,lpTrans,0>
	pop	cx
	mov	dx,0FFFFh
	cmp	word ptr ss:[di],0
	jz	short NoBkndPri
	cmp	ax,10000
	ja	short NoBkndPri
	mov	dx,ax
NoBkndPri:
	inc	cx
	jz	short ChkBkPri
	dec	cx
	inc	dx
	jz	short DefBK
	dec	dx
	jmp	short CtrlSetPri

DefBK:
	mov	dx,[CRVMdata.VD_BPriority]
	jmp	short CtrlSetPri

ChkBkPri:
	mov	cx,[CRVMdata.VD_FPriority]
	inc	dx
	jz	short PriDn
	dec	dx
CtrlSetPri:
	cmp	cx,[CRVMdata.VD_FPriority]
	jnz	short YesDifSet
	cmp	dx,[CRVMdata.VD_BPriority]
	jz	short PriDn
YesDifSet:
    ;
    ; NOTE: Since we are in the middle of a Dialog we know that the VM does
    ;	    not have the focus right now.
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	call	SetVMState
PriDn:
	pop	ax
CtrlDn:
	pop	si
	jmp	short dp1x

ChckComDl:
	mov	ax,bx			; set return code
	cmp	byte ptr [DialogID],DID_PARAMETERS   ; GetCommandLine?
	jnz	short dp1b		; no, just return button code
    ;
    ; Suck out parameters from parameters dialog
    ;
	mov	bx,dataOffset InBuf+2
	mov	byte ptr [bx-1],' '
	regptr	pBuf,ds,bx
	cCall	GetDlgItemText,<si,PARM_PARAMS,pBuf,126>
	call	SetCount
	mov	bx,dataOffset InBuf+1
	movzx	cx,[InBuf]
	jcxz	dp1x
	cCall	AnsiToOemBuff,<pBuf,pBuf,cx>
dp1x:	mov	ax,1			 ; return ok
dp1b:	cCall	EndDialog,<si,ax>
dp2:	mov	ax,TRUE
dp3:	cwd
cEnd


;**
;
; SetControlDlgState - Set Control dialog to current state
;
; ENTRY:
;	DS = data of app
;	SI is Window handle of dialog
; EXIT:
;	Control dialog initialized to current state
; USES:
;	C standard
;
SetControlDlgState:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
;;;;	;
;;;;	; Init Memory controls
;;;;	;
;;;;	    push    ds
;;;;	    pop     es
;;;;	    mov     di,dataOffset MyMemInfo
;;;;	    mov     cx,SIZE MemInfo
;;;;	    mov     ebx,[ThisVM]
;;;;	    mov     ax, (VDMMType SHL 8) OR VDMM_Msg_GetInfo
;;;;	    call    CallVDMM		    ; Get Info
;;;;	    jnc     short Compute
;;;;	    push    ds			    ; In error case zero all fields in info
;;;;	    pop     es
;;;;	    mov     cx,SIZE MemInfo
;;;;	    xor     ax,ax
;;;;	    cld
;;;;	    push    di
;;;;	    rep     stosb
;;;;	    pop     di
;;;;Compute:
;;;;	    mov     eax,[di.FreeMem]
;;;;	    shl     ax,2		    ; Mult by 4 to get K
;;;;	    cCall   SetDlgItemInt,<si,11,ax,0>
;;;;	    mov     ax,[di.VMMem]
;;;;	    add     ax,[di.VMVideoRam]
;;;;	    add     ax,[di.VMMisc]
;;;;	    shl     ax,2		    ; Mult by 4 to get K
;;;;	    cCall   SetDlgItemInt,<si,12,ax,0>

	call	GetVMState
	bt	[StatusFlags],fWindowedBit
	jc	short Set2
	cCall	CheckRadioButton,<si,SETT_WIND,SETT_FSCN,SETT_FSCN>
	jmp	short Set2A

Set2:
	cCall	CheckRadioButton,<si,SETT_WIND,SETT_FSCN,SETT_WIND>
Set2A:
	bt	[StatusFlags],fExclAppBit
	jnc	short Set3a
	cCall	CheckDlgButton,<si,SETT_EXCL,1>
	jmp	short Set4

Set3a:
	cCall	CheckDlgButton,<si,SETT_EXCL,0>
Set4:
	bt	[StatusFlags],fPastingBit	; Paste going on?
	jc	short Set4a			; Yes, look at different bit
	bt	[StatusFlags],fBackgroundBit
	jc	short Chk4
Chk4a:
	cCall	CheckDlgButton,<si,SETT_BACK,0>
	jmp	short Set5

Set4a:
	bt	[StatusFlags],fRestFgrndBit
	jc	short Chk4a
Chk4:
	cCall	CheckDlgButton,<si,SETT_BACK,1>
Set5:
	mov	ax,[di.VD_FPriority]
	cCall	SetDlgItemInt,<si,SETT_FPRI,ax,0>
	mov	ax,[di.VD_BPriority]
	cCall	SetDlgItemInt,<si,SETT_BPRI,ax,0>
	ret

;**
;
; ShowErrorExtended - Put up an extended error message dialog
;
; ENTRY:
;	WINDOWS ENVIRONMENT MUST BE IN EFFECT (Windows fully enabled)
;	EAX is error ID
;	EDX is error ref data
; EXIT:
;	Message printed with exclamation point Icon
; USES:
;	ALL but EAX,DS,SS,BP
;
ShowErrorExtended:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	push	ds
	push	ss
	pop	ds
    assumes ds,data
	push	eax
	push	edx
    ;
    ; NOTE that this call handles the case of extended error VDAE_CrtNoMsg
    ;
	call	FlushMessageMSG 		; FLUSH out any backed up
	pop	edx				;   messages from Devices
	pop	eax
	push	eax
	ror	eax,16
	cmp	ax,0002h
	jne	BadErr
	ror	eax,16
	cmp	ax,9				; In range?
	ja	BadErr				; No
	je	DoneErrExt			; 9 is special case no message
	cmp	ax,8
	je	short DevErr			; 8 is special case with DEV nm
	add	ax,msgExtMem1 - 1
	jmp	short DoErrExt

DevErr:
	or	edx,edx
	jz	short BadErr			; Souldn't happen
	add	ax,msgExtMem1 - 1
	push	ax
	push	edx
	cCall	GetNumTasks
	cmp	ax,2
	pop	edx
	pop	ax
	ja	short NotOnly1
	add	ax,NOCLSBIAS
NotOnly1:
	mov	bx,msgMax
	sub	sp,bx
	mov	di,sp
	mov	ss:[di],bh		; zero terminate
	regptr	pMsg,ss,di
	push	edx
	cCall	LoadString,<hInst,ax,pMsg,bx>
	pop	edx
	or	ax,ax
	jz	short SEEBad
	movzx	bx,byte ptr ss:[di]
	add	bx,di
	push	ds
	push	di
	push	ss
	pop	es
	mov	ds,[Ring1DSSel]
    assumes ds,nothing
	movzx	edi,bx
	mov	esi,edx
	mov	ecx,8
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
;******
	db	67h			; 80386 B1 errata #7 workaround
	nop
;******
	pop	di
	pop	ds
    assumes ds,data
	lea	di,[di+1]
	jmp	short SEEOK

SEEBad:
	mov	di,dataOffset NoMemMsg
SEEOK:
	mov	si,MB_OK+MB_ICONEXCLAMATION
	xor	cx,cx			; Standard caption
	call	MyMessageBox
	add	sp,msgMax
	jmp	short DoneErrExt

BadErr:
	mov	ax,msgNoMem
DoErrExt:
	call	ShowError
DoneErrExt:
	pop	eax
	pop	ds
	ret

;**
;
; ShowError - Put up an error message dialog
;
; ENTRY:
;	WINDOWS ENVIRONMENT MUST BE IN EFFECT (Windows fully enabled)
;	AX is string ID of message to print - ONE of
;		msgNoMem
;		Any message ID with High bit set
;	   if the ID is not one of the above, msgNoExec is displayed
; EXIT:
;	Message printed with exclamation point Icon
; USES:
;	ALL but AX,DS,SS,BP
;
ShowError:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	push	ds
	push	ss
	pop	ds
    assumes ds,data
	push	ax
	call	FlushMessageMSG 		; FLUSH out any backed up
	pop	ax				;   messages from Devices
	push	ax
	cmp	ax,msgNoMem			; No Memory?
	jne	short she1			; Nope
    ;
    ; Error is pre-loaded no memory message
    ;
	mov	di,dataOffset NoMemMsg
	cCall	GetNumTasks
	cmp	ax,2
	ja	short NotOnly2
	mov	di,dataOffset NoMemMsgnc
NotOnly2:
	mov	si,MB_OK+MB_ICONEXCLAMATION	; select "Ok" menu
	xor	cx,cx				; Standard caption
	call	MyMessageBox
	jmp	short she2

she1:	or	ax,ax				; Does message ID have high bit?
	js	short she1a			; Yes, is message ID
	mov	ax,msgNoExec			; Others get this message
she1a:	call	ShowMessage
she2:	pop	ax
	pop	ds
	ret

;**
;
; ShowMessage ShowMessage2 - Put up message dialogs
;
; ENTRY:
;	WINDOWS ENVIRONMENT MUST BE IN EFFECT (Windows fully enabled)
;	AX is message ID
;	SI is message box wType parameter if ShowMessage2 used
;
;	Special case ax == msgUglyTsr
;		EBX = Low 4 bytes of ugly TSR name
;		ECX = High 4 bytes of ugly TSR name
;
; EXIT:
;	Message printed
; USES:
;	ALL but AX,DS,SS,BP
;
ShowMessage:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	mov	si,MB_OK+MB_ICONEXCLAMATION	; select "Ok" menu
ShowMessage2:
	push	ax
	cmp	ax,msgUglyTsr
	je	UglyMess
	cmp	ax,msgNoMem
	je	short ChkNc
	cmp	ax,msgIconProb
	je	short ChkNc
	cmp	ax,msgBadHtKy
	je	short ChkNc
	cmp	ax,msgNoClip
	je	short ChkNc
	cmp	ax,msgResmErr
	je	short ChkNc
	cmp	ax,msgNoPaint
	je	short ChkNc
	cmp	ax,msgExtMem1
	je	short ChkNc
	cmp	ax,msgExtMem3
	je	short ChkNc
	cmp	ax,msgExtMem4
	je	short ChkNc
	cmp	ax,msgExtMem5
	je	short ChkNc
	cmp	ax,msgExtMem6
	je	short ChkNc
	cmp	ax,msgExtMem7
	je	short ChkNc
	cmp	ax,msgExtMem8
	jne	short NotNc
ChkNc:
	push	ax
	cCall	GetNumTasks
	cmp	ax,2
	pop	ax
	ja	short NotNc
	add	ax,NOCLSBIAS
NotNc:
    ;
    ; Load the message text
    ;
	mov	bx,msgMax
	sub	sp,bx
	mov	di,sp
	mov	ss:[di],bh		; zero terminate
	regptr	pMsg,ss,di
	cCall	LoadString,<hInst,ax,pMsg,bx>
	or	ax,ax
	jnz	short SMOK
DoNoMem:
	mov	di,dataOffset NoMemMsg
	mov	si,MB_OK+MB_ICONEXCLAMATION+MB_SYSTEMMODAL ; select "Ok" menu
SMOK:
    ;
    ; Print the message
    ;
	xor	cx,cx			; Standard caption
	call	MyMessageBox
	add	sp,msgMax
	pop	ax
	ret

NoMmP:
	add	sp,4 * 2		; Discard saved ugly TSR name
	jmp	short DoNoMem

UglyMess:
	sub	sp,msgMax
	mov	di,sp
    ;
    ; Convert NULs to spaces
    ;
	mov	dx,4
FixECX:
	or	cl,cl
	jnz	short Ok1
	mov	cl,' '
Ok1:
	ror	ecx,8
	dec	dx
	jnz	short FixECX
	mov	dx,4
FixEBX:
	or	bl,bl
	jnz	short Ok2
	mov	bl,' '
Ok2:
	ror	ebx,8
	dec	dx
	jnz	short FixEBX
	push	ecx
	push	ebx
	mov	bx,msgMax
	mov	ss:[di],bh		; zero terminate
	regptr	pMsg,ss,di
	cCall	LoadString,<hInst,ax,pMsg,bx>
	or	ax,ax
	jz	short NoMmP
	mov	bx,di
	movzx	ax,byte ptr ss:[bx]
	add	bx,ax			; Point to location where name goes
	pop	dword ptr ss:[bx]
	pop	dword ptr ss:[bx+4]
	inc	di			; Skip DI past count byte
	jmp	short SMOK


;**
;
; ShowMessageRet - Put up message dialogs AND RETURN RESULT
;
; ENTRY:
;	WINDOWS ENVIRONMENT MUST BE IN EFFECT (Windows fully enabled)
;	AX is message ID
;	SI is message box wType parameter
; EXIT:
;	Message printed
;	AX is return code from message box
; USES:
;	ALL but DS,SS,BP
;
ShowMessageRet:
    ;
    ; Load the message text
    ;
	mov	bx,msgMax
	sub	sp,bx
	mov	di,sp
	mov	ss:[di],bh		; zero terminate
	regptr	pMsg,ss,di
	cCall	LoadString,<hInst,ax,pMsg,bx>
	or	ax,ax
	jnz	short SMROK
	mov	di,dataOffset NoMemMsg
	mov	si,MB_OK+MB_ICONEXCLAMATION	; select "Ok" menu
SMROK:
    ;
    ; Print the message
    ;
	xor	cx,cx			; Standard caption
	call	MyMessageBox
	add	sp,msgMax
	ret


;**
;
; MyMessageBox - Put up a message box Dialog
;
; ENTRY:
;	WINDOWS ENVIRONMENT MUST BE IN EFFECT (Windows fully enabled)
;	SS = Data of old app
;	SS:DI -> message text
;	SS:CX -> caption text CX == 0 if Pif caption to be used
;	SI = wType parameter
; EXIT:
;	Message box displayed
;	AX is return code from message box
; USES:
;	ALL but DS,SS,BP
;
MyMessageBox:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	push	ds
	push	ss
	pop	ds
    assumes ds,data
	bts	[StatusFlags],fFlashWndBit
	bt	[StatusFlags2],fShowMainWndBit
	jnc	short SetSysMod 	; If during startup, don't wait
	test	[StatusFlags],fActive + fDialog ; Am I the active window?
	jnz	short YesDoMsg		; Yes, go ahead and message
	bt	[StatusFlags],CreatedBit
	jnc	short YesDoMsg		; If during startup, don't wait
    ;
    ; If this is a sysmodal message, I must force myself....
    ;
	test	si,MB_SYSTEMMODAL
	jnz	short MsgForceMe
MsgWait:
	push	cx
	call	FlashMyWindowWait
	jmp	short YesDoMsgP

MsgForceMe:
	push	cx
	cmp	[fIcon],SIZEICONIC		; Are we ICONIC?
	jz	short MsgForceIcon		; Yes
	cmp	[fIcon],SIZEPHYSWAKEUP		; Are we ICONIC (alternate)?
	jz	short MsgForceIcon		; Yes
	cCall	SetFocus,<[hTTYWnd]>
	jmp	short YesDoMsgP

SetSysMod:
	or	si,MB_SYSTEMMODAL	; If we havn't shown the main Window yet
	jmp	short YesDoMsg		;   message boxes are ALL SYSMODAL

MsgForceIcon:
	cCall	SetActiveWindow,<[hTTYWnd]>
YesDoMsgP:
	pop	cx
YesDoMsg:
	call	ReturnKeyBrdFORCE
	btr	[StatusFlags],fFlashWndBit
	btr	[StatusFlags2],fDoingAltSpaceBit ; Reset This to cancel ALT-SPACE in progress
	bts	[StatusFlags],fDialogBit ; Say we are dialoging
	pushf				; Save previous setting of fDialog
	jc	short GoAhead2		; Already dialoging
	test	si,MB_SYSTEMMODAL	; SYSMODAL?
	jz	short GoAhead2		; Not sys modal
	bt	[StatusFlags],fWindowedBit ; From Full Screen?
	jc	short GoAhead2		; Not from full screen
    ;
    ; We are putting up a SYS MODAL message after probably just asking windows
    ;	to repaint. We will "pause" to give everyone a chance to paint.
    ;
	push	cx
	cCall	Yield
	cCall	GetDesktopWindow
	cCall	UpdateWindow,<ax>
	pop	cx
GoAhead2:
	cmp	[ThisPhysEnt],0
	je	short SkipSet1
	call	SetPhysState
SkipSet1:
	or	cx,cx
	jnz	short MMBGCap
	mov	cx,dataOffset pifTitle
MMBGCap:
	regptr	pMsg,ss,di
	regptr	lpName,ss,cx
	push	[hBoxParent]
	cCall	MessageBox,<hBoxParent,pMsg,lpName,si>
	pop	[hBoxParent]
	popf				; Recover previous setting of fDialog
	jc	short NoClear2
	btr	[StatusFlags],fDialogBit ; Finished dialoging
	cmp	[ThisPhysEnt],0
	je	short NoClear2
	call	SetPhysState
	call	AssignKeyBrd			; time for me to get keyboard
	push	ax
	call	CheckDestroy
	pop	ax
NoClear2:
	pop	ds
	ret


;**
;
; FlashMyWindowWait - Flash my window till I have the activation
;
; ENTRY:
;	SS = Data of old app
; EXIT:
;	SS = Active window
; USES:
;	ALL but DS,SS,BP,SI,DI
;
FlashMyWindowWait:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	push	si
	push	di
	call	Beep
	cmp	[TimerID],-1
	jnz	short FlashStartx
	mov	[FlashToggle],0
	cCall	GetCaretBlinkTime
	cCall	SetTimer,<[hTTYWnd],1,ax,0,0>
	or	ax,ax
	jz	short FlashAllDone
	mov	[TimerID],1
FlashStartx:
FlashStart:
	bt	[StatusFlags],fActiveBit ; Am I the active window?
	jc	short FlashDone
	mov	si,dataOffset Msg2	; general setup
	regptr	pMsg3,ds,si
	xor	ax,ax			; we want it for all windows
	cCall	GetMessage,<pMsg3,ax,ax,ax> ; filter max = filter min = 0, all messages
	or	ax,ax			; Quit message?
	jz	short pm1		; Yes
	cCall	TranslateMessage,<pMsg3>
	cCall	DispatchMessage,<pMsg3>
	jmp	short FlashStart

    ;
    ; Here if WM_QUIT message is detected
    ;
pm1:	mov	ah,4CH				; EXIT call
	mov	al,[ExitCode]			; ret code
	int	21h

FlashDone:
	cmp	[fIcon],SIZEICONIC		; Are we ICONIC?
	jz	short FlashDnIcon		; Yes
	cmp	[fIcon],SIZEPHYSWAKEUP		; Are we ICONIC (alternate)?
	jnz	short FlashDoneWind
FlashDnIcon:
	cmp	[FlashToggle],0
	jz	short FlashAllDone
FlashDoneWind:
	cCall	FlashWindow,<[hTTYWnd],0>
FlashAllDone:
	mov	ax,-1
	xchg	ax,[TimerID]
	inc	ax
	jz	short SkipTimer
	dec	ax
	cCall	KillTimer,<[hTTYWnd],ax>
SkipTimer:
	pop	di
	pop	si
	ret


sEnd	code
	end
