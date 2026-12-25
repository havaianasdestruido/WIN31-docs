;-------------------------------------------------------------------------
;
; MODULE TTYMSG2.ASM - Handlers for windows messages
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
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOMM		= 1

	include windows.inc

WOAHACK_CHECKALTKEYSTATE equ	0001


	include wshelloc.inc
	include vmda.inc
	include spsize.inc
	include grabpnt.inc
	include shellfsc.inc
	.list

MAXCAPBUFFERSIZE EQU	100

%OUT WHY AREN'T THESE IN WINDOWS.H WINDOWS.INC???????????
; WM_FILESYSCHANGE message wParam value
    FSC_CREATE		     EQU	0
    FSC_DELETE		     EQU	1
    FSC_RENAME		     EQU	2
    FSC_ATTRIBUTES	     EQU	3
    FSC_NETCONNECT	     EQU	4
    FSC_NETDISCONNECT	     EQU	5
    FSC_REFRESH 	     EQU	6
    FSC_MKDIR		     EQU	7
    FSC_RMDIR		     EQU	8


.erre VMDA_FSC_CREATE		EQ	FSC_CREATE
.erre VMDA_FSC_DELETE		EQ	FSC_DELETE
.erre VMDA_FSC_RENAME		EQ	FSC_RENAME
.erre VMDA_FSC_ATTRIBUTES	EQ	FSC_ATTRIBUTES
.erre VMDA_FSC_NETCONNECT	EQ	FSC_NETCONNECT
.erre VMDA_FSC_NETDISCONNECT	EQ	FSC_NETDISCONNECT
.erre VMDA_FSC_REFRESH		EQ	FSC_REFRESH
.erre VMDA_FSC_MKDIR		EQ	FSC_MKDIR
.erre VMDA_FSC_RMDIR		EQ	FSC_RMDIR

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	GetClientRect
externFP	HideCaret
externFP	ShowCaret
externFP	ReleaseDC
externFP	SetTimer
externFP	KillTimer
externFP	PostMessage
externFP	SetCapture
externFP	ShowCursor
externFP	ReleaseCapture
externFP	PatBlt
externFP	SelectObject
externFP	ShowWindow
externFP	DefWindowProc
externFP	PeekMessage
externFP	SetFocus
externFP	SendMessage
externFP	BringWindowToTop
externFP	FlashWindow
externFP	SetActiveWindow
externFP	IsIconic
externFP	GetNextQueueWindow
externFP	GetWindow
externFP	AnsiToOem
externFP	SetWindowPos
externFP	GetSysColor
externFP	GetNearestColor
externFP	GetDC
externFP	InvalidateRect
externFP	GlobalAlloc
externFP	GlobalLock
externFP	GlobalUnlock
externFP	GlobalFree
externFP	SwitchToThisWindow
externFP	GetDesktopWindow
externFP	IsWindowEnabled
externFP	WinOldAppHackoMatic
externFP	EnableWindow
externFP	GetLastActivePopup


;-----------------------------------------------
;
; External Grabber Procedures
;
externFP	SetPaintFnt
externFP	UpdateScreen
externFP	GetDisplayUpd
externFP	GrabEvent
externFP	GrabComplete
externFP	BeginSelection
externFP	GrbGetTextColor
externFP	GrbUnlockApp

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	SetPos
externNP	MyGetDC
externNP	PrepPnt
externNP	PaintDlg
externNP	ScreenDlg
externNP	BadAppDataX
externNP	Okay
externNP	SetRange
externNP	TrackCursor
externNP	TrackCursorVert
externNP	SetWinText
externNP	ResetWinText
externNP	DisplayDlg
externNP	SuspendDlg
externNP	ResumeDlg
externNP	DestroyDlg
externNP	ClearSelection
externNP	SetPhysState
externNP	TTYClose
externNP	ReturnKeyBrd
externNP	AssignKeyBrd
externNP	ClearKbOwn
externNP	ReturnKeyBrdFORCE
externNP	TTYDefault
externNP	FlushMessage
externNP	SetVMState
externNP	GetVMState
externNP	MyMessageBox
externNP	CheckMaxSizeAdjust
externNP	RespondMsgComplete
externNP	TTYCopy
externNP	MyInvert2
externNP	MakeRect
externNP	ShowMessage
externNP	DoShellSetFocus

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externD 	StatusFlags		; Status flags
externD 	StatusFlags2		; More status flags
externW 	fIcon			; ICONic flag
externW 	prevFicon		; Storage for prev ICON state
externW 	VisiCol 		; Display X origin in 80X25 screen
externW 	VisiRow 		; Display Y origin in 80X25 screen
externW 	hTTYWnd 		; Window handle of app
externW 	XMaxCol 		; Max col of screen
externW 	YMaxLine		; Max line of screen
externW 	WinRect 		; Rectangle structure for main
externB 	lpPS			; Paint structure
externB 	WinEXTP

externW 	PCharHeight		; Pix height of lines
externW 	PCharWidth		; Pix width of chars
externW 	CharHeight		; Pix height of def font lines
externW 	CharWidth		; Pix width of def font chars
externB 	MouseDown		; Storage for mouse state

externW 	WinHeight		; Window height, Vert Scroll bar flag
externW 	WinWidth		; Window width, Horz Scroll bar flag
externW 	ScrHeight		; Screen height
externW 	ScrWidth		; Screen width
externW 	FullScrHeight		; Full Screen height
externW 	FullScrWidth		; Full Screen width
externW 	VScrollWid		; Width of verticle scroll bar
externW 	HScrollHigt		; Hight of horizontal scroll bar
externB 	DispMod 		; Storage for diplsy mod info in ExtPStruct
externD 	ThisVM			; VM_HANDLE of this VM
externW 	ThisPhysEnt		; Pointer to Phys VM Table entry for this app
externW 	Anchor			; Flag used in selection logic
externW 	hbrBlack		; Handle of black brush
externB 	Msg			; Message structure
externW 	Ring1DSSel		; Alias for WIN386 DS
externW 	GrabwParam		; wparam to grabber
externD 	GrablParam		; lparam to grabber
externW 	FlashToggle		; Flag for flash window stuff
externD 	ShellCallAddr		; Address to call shell at
externW 	InterRect
externD 	pifW386Flags		; even more flags
externW 	TitleAdjust		; Indicates title slide for maximized
externB		gMode			; graphics mode?

sEnd		data

sBegin	cdata

externB 	PhysVMTable		; Table of VMs
externB 	PhysVMTableEnd		; End of table
externW 	GlobalFlags		; Global state flags

sEnd	cdata

sBegin	code
	assumes cs,code

	public	TTYsize
	public	TTYsizeWakeUp
	public	TTYClrOwnKbd
	public	TTYDisplayUpDY
	public	TTYScreenGrab

	public	TTYWindowMode
	public	TTYWindowModeTerm
	public	TTYDisplayMode
	public	TTYPhysicalMode
	public	TTYResume
	public	TTYSuspend
	public	TTYDestroy
	public	TTYClearSwitch
	public	ProcControlChange
	public	TTYSwitchContext
	public	TTYSwitchContextPanic
	public	TTYTypeChange
	public	TTYDisplayProtMSG
	public	TTYPasteDone
	public	TTYDoAltENTER
	public	TTYDoAltSPACE
	public	ClearScroll
	public	OkayResp
	public	TTYDisplayEvent
	public	TTYTimer
	public	TTYSwitchScnAssist
	public	CheckWindowList
	public	GetNextWindow
	public	GrabScreen
	public	FlipScreen
	public	TTYFileSysChange
	public	FindDialogChild
	public	TTYNop
	public	TTYChkFocus
	public	TTYTakeKybd

;**
;
; TTYClearSwitch - Clear switch back
;
;	This message is sent for the NUL ALT-TAB case
;
; ENTRY:
;	SS = DS = Data of app size is for
;	CX = wParam from message
;	EDI = lParam from message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYClearSwitch:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	btr	[StatusFlags],fSwitchBackBit	; Clear this
	call	AssignKeyBrd
	jmp	Okay

;**
;
; TTYsizeWakeUp - Sent to full screen apps when they are activated
;
;
; ENTRY:
;	SS = DS = Data of app size is for
;	CX = wParam from Windows message (type of resizing)
;
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYsizeWakeUp:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	call	TTYSize
	call	AssignKeyBrd		; May be time for me to get keyboard
	jmp	Okay

;**
;
; TTYSize - Handler for WM_SIZE message, re-size and figure out scroll bars
;
; ENTRY:
;	SS = DS = Data of app size is for
;	CX = wParam from Windows Size message (type of resizing)
;	EDI = lParam from Windows Size message (EDI LOW 16 width, EDI HIGH 16
;				height of new client area)
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYSize:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Check for re-entrancy
    ;
	bts	[StatusFlags],fSizeReentBit ; Are we already doing Size stuff?
	jc	Okay			; yes, ignore this message
	btr	[StatusFlags2],fBadPaintRepBit	; SIZEing resets this
	bt	[StatusFlags],fCompMaxBit ; Called from compute Max?
	jc	short SkipClr		; Yes, don't fiddle around
	cmp	cx,SIZEFULLSCREEN	; Size is full screen?
	jz	short SkipClr		; Yes, don't fiddle around
	mov	[TitleAdjust],0
SkipClr:
	mov	ax,SIZEICONIC
    ;
    ; Check for special cases
    ;
	cmp	cx,SIZEZOOMHIDE 	; Somebody covering us?
	jz	ttysd			; Yes
	cmp	cx,SIZEZOOMSHOW 	; Somebody un-covered us?
	jz	ttysb			; Yes
	mov	[fIcon],cx		; remember our new state
	mov	esi,edi
	shr	esi,16			; si = height, di = width in pix
    ;
    ; We may get this message before the app actually exists, or after it is
    ;	destroyed in these cases we will ignore the scroll bar stuff.
    ;
	bt	[StatusFlags],CreatedBit ; Do we have a screen?
	jnc	ttysa			 ; No, ignore scroll bars
	bt	[StatusFlags],DestroyedBit ; Do we have a screen?
	jc	ttysa			 ; No, ignore scroll bars
    ;
    ; See if we have info we need, get it if we don't
    ;
	cmp	[FullScrWidth],0	; Got info?
	jnz	short GotScrnParms2	; Yes, OK
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	mov	cx,dataOffset FullScrHeight
	mov	ax,dataOffset FullScrWidth
	regptr	pFullWid,ds,ax
	regptr	pFullHeight,ds,cx
	cCall	SetPaintFnt,<pPntStruc,pFullWid,pFullHeight>
	mov	[XMaxCol],ax
	mov	[YMaxLine],dx
GotScrnParms2:
	mov	[gMode],1		; set to text mode
	cmp	[PCharHeight],0 	; Need to reset?
	jnz	short GotScrnParms	; No, happy
	dec	[gMode]			; graphics mode...
    ;
    ; PCharHeight, PCharWidth are 0. But the Scroll code all depends on these
    ;	values .We need to set them to some "reasonable" value for Graphics
    ;	mode scrolling. The dimensions of the default font seems reasonable.
    ;
	mov	ax,[CharHeight]
	mov	[PCharHeight],ax
	mov	ax,[CharWidth]
	mov	[PCharWidth],ax
GotScrnParms:
	cmp	[fIcon],SIZEICONIC	; New size iconic?
	jz	ttysa			; yes, done
	bt	[StatusFlags],fWindowedBit ; Full Screen App?
	jnc	ttysa			; Yes, ignore rest of size stuff, no Window
    ;
    ; If we are maximized, we may want to do the title slide performed in
    ;	CheckMaxSizeAdjust. We need to do this with fSizeReentBit cleared
    ;	so that we will perform the scroll bar part of the size on the
    ;	SetWindowPos call that CheckMaxSizeAdjust will make.
    ;
	cmp	[fIcon],SIZEFULLSCREEN	; New size maximized?
	jnz	short SzDoSB		; No, don't fiddle around
	bt	[StatusFlags],fCompMaxBit ; Called from compute Max?
	jc	short SzDoSB		; Yes, don't fiddle around
	push	si
	push	di
	btr	[StatusFlags],fSizeReentBit
	call	CheckMaxSizeAdjust
	pop	di
	pop	si
	inc	ax			; Did this re-size?
	jz	SBSetWRect		; Yes, scroll bars all done....
	bts	[StatusFlags],fSizeReentBit
SzDoSB:
    ;
    ; Either SIZENORMAL or SIZEFULLSCREEN to an app in a Window
    ;
    ;
    ; The following code figures out about the scroll bars.
    ;	it computes the number of pix that WON'T fit on the screen,
    ;	and then sets up a scroll bar with a range equal to that number.
    ;	If range is 0, scroll bar is removed.
    ;
    ;
    ; First do some pre computation
    ;
	push	di
	push	si
	mov	ax,[FullScrWidth]
	mov	cx,[PCharWidth]
	cmp	[WinHeight],0	; Did we have a verticle bar before?
	jz	short NovertScroll ; no, size is true
	add	di,[VScrollWid] ; Yes, compute TRUE size of window
NovertScroll:
	sub	ax,di		; This number MAY be negative (all chars fit)
	add	ax,cx		; Round up to next even char boundary
	dec	ax
	cwd
	idiv	cx		; ax = number of chars across that don't fit
	imul	cx		; turn it back into pix
	or	ax,ax
	jge	short ttys0P
	xor	ax,ax		; Screen wide enough for all of line
ttys0P: mov	bx,ax
	or	bl,bh		; BL = 0 if wide enough without Vert scroll
	mov	ax,[FullScrHeight]
	mov	cx,[PCharHeight]
	cmp	[WinWidth],0	; Did we have horiz scroll bar before?
	jz	short NohorzScroll ; No, size is true
	add	si,[HScrollHigt]; Yes, compute TRUE size of window
NohorzScroll:
	sub	ax,si		; This number MAY be negative (all lines fit)
	add	ax,cx		; Round up to next even char boundary
	dec	ax
	cwd
	idiv	cx		; ax = number of chars across that don't fit
	imul	cx		; turn it back into pix
	or	ax,ax
	jge	short ttys0P2
	xor	ax,ax		; Screen high enough for all lines
ttys0P2:or	al,ah		; AL = 0 if high enough without Horz scroll
	mov	bh,al
    ;
    ; BL = 0 if wide enough without Vert scroll
    ; BH = 0 if high enough without Horz scroll
    ;
	pop	si
	pop	di
    ;
    ; First figure number of pix for MaxCol char line
    ;
	mov	ax,[FullScrWidth]
	mov	[ScrWidth],ax
	mov	cx,[PCharWidth]
	cmp	[WinHeight],0		; Vert Scroll bar before?
	jz	short NovertScrollS	; no
	or	bx,bx			; Potential for scroll bars to go?
	jnz	short NovertScrollB	; no
	add	di,[VScrollWid] 	; Get true size of window
	jmp	short NovertScrollB

NovertScrollS:
	or	bh,bh			; Need add Vert scroll bar?
	jz	short NovertScrollB	; No, size is true
	sub	di,[VScrollWid] 	; Take off for Vert bar
NovertScrollB:
    ;
    ; Now figure number of pix that won't fit on screen
    ;
	sub	ax,di		; This number MAY be negative (all chars fit)
	add	ax,cx		; Round up to next even char boundary
	dec	ax
	cwd
	idiv	cx		; ax = number of chars across that don't fit
	imul	cx		; turn it back into pix
	or	ax,ax
	jge	short ttys0
	xor	ax,ax		; Screen wide enough for all of line

ttys0:	sub	[ScrWidth],ax	; Set true screen width
	mov	bx,[WinWidth]	; Get prev scroll range
	mov	[WinWidth],ax	; Set new scroll range
	mov	di,[VisiCol]	; Get prev column
	call	SetPos		; Compute new column of display org
	mov	[VisiCol],cx	; Set it

	or	ax,ax		; AX = 0 means NO SCROLL BAR. We need to call
	jz	short ttys0a	;   SetRange to make sure bar is deleted.
	cmp	ax,bx		; Change in scroll range?
	jz	short ttys1	; No, skip expensive Windows calls
ttys0a:
	push	bx
	mov	bx,SB_HORZ
	call	SetRange
	pop	bx
ttys1:
    ;
    ; Compute hight in pix of MaxLine lines
    ;
	mov	ax,[FullScrHeight]
	mov	[ScrHeight],ax
	mov	cx,[PCharHeight]
	cmp	[WinWidth],0	; Horz Scroll bar now?
	jz	short NohorzScrollS ; No
	or	bx,bx		; Horz scroll bar previously?
	jnz	short NohorzScrollB ; Yes, Hight is correct
	sub	si,[HScrollHigt]; Scroll bar was added, decrease size
	jmp	short NohorzScrollB

NohorzScrollS:
	or	bx,bx		; Horz scroll bar previously?
	jz	short NohorzScrollB ; No, Hight is correct
	add	si,[HScrollHigt]; Scroll bar was deleted, increase size
NohorzScrollB:
    ;
    ; Now figure number of pix that won't fit on screen
    ;
	sub	ax,si		; This number MAY be negative (all lines fit)
	add	ax,cx		; Round up to next even line boundary
	dec	ax
	cwd
	idiv	cx		; ax = number of lines that don't fit
	imul	cx		; turn it back into pix
	or	ax,ax
	jge	short ttys2
	xor	ax,ax		; Screen high enough for all lines

ttys2:	sub	[ScrHeight],ax	; Set true screen hight
	mov	bx,[WinHeight]	; Get prev scroll range
	mov	[WinHeight],ax	; Set new scroll range
	mov	di,[VisiRow]	; Get prev line
	call	SetPos		; Compute new origin
	mov	[VisiRow],cx	; Set it
	or	ax,ax		; AX = 0 means NO SCROLL BAR. We need to call
	jz	short ttys0b	;   SetRange to make sure bar is deleted.
	cmp	ax,bx		; Change in scroll range?
	jz	short OkayClr	; No, skip expensive Windows calls
ttys0b:
	mov	bx,SB_VERT
	call	SetRange
OkayClr:
	mov	ax,[WinHeight]
	or	ax,[WinWidth]	; Any scroll bars?
	jnz	short SBDone2	; Yes
	bt	[StatusFlags],fCompMaxBit ; Called from compute Max?
	jc	short SBDone2	; Yes, don't fiddle around
    ;
    ; Re-Size the window if needed. This call will not add or delete
    ;	scroll bars if it re-sizes the window because fSizeReentBit
    ;	is still set. All it will do is adjust the window size.
    ;
	call	CheckMaxSizeAdjust
SBDone2:
	btr	[StatusFlags],fSizeReentBit
SBSetWRect:
    ;
    ; Now set WinRect to the dimensions of our client area
    ;  NOTE: Must do this at the END to get size with/without scroll bars
    ;
	mov	bx,dataOffset WinRect
	regptr	dsbx,ds,bx
	cCall	GetClientRect,<hTTYWnd,dsbx>
	jmp	Okay			; All done

ttysb:
    ;
    ; If somebody just UnZoomed, remember our previous state
    ;		(iconic, not iconic)
    ;
	mov	ax,[prevFicon]
	mov	[fIcon],ax
	jmp	short ttysa		; All done

ttysd:
    ;
    ; If somebody just zoomed, remember our current state,
    ; then pretend we're iconic (AX is SIZEICONIC)
    ;
	xchg	ax,[fIcon]
	mov	[prevFicon],ax
ttysa:
	btr	[StatusFlags],fSizeReentBit
	jmp	Okay			; All done


;**
;
; TTYClrOwnKbd - Clear the fOwnKbdBit in Status flags
;
;	This is WM_USER+3 message
;
; ENTRY:
;	SS = DS = Data of app reset is for
;	CX = wParam from Windows message
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYClrOwnKbd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	di,SEG _CDATA
	mov	es,di
    assumes es,cdata
	mov	di,[ThisPhysEnt]
	btr	es:[di.Phys_VM_Flags],fOwnKbdBit
	btr	[StatusFlags],fOwnKbdBit
	jmp	Okay

;**
;
; TTYDisplayUpDY - Update my display
;
; ENTRY:
;	SS = DS = Data of app Update is for
;	CX = wParam passed through to grabber
;	EDI = lParam passed through to grabber
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYDisplayUpDY:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],DestroyedBit	; Destroyed?
	jc	Okay				; Yes, Ignore
	bt	[StatusFlags],CreatedBit	; Created?
	jnc	Okay				; No, Ignore
    ;
    ; Get mod state from grabber
    ;
	push	edi
	push	cx
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	GetDisplayUpd,<pPntStruc,cx,edi>
	pop	cx
	pop	edi
	mov	si,ax
	bt	[StatusFlags],fWindowedBit	; Does this make sense for VM?
	jnc	OkayUnlock			; No, Done
	btr	[StatusFlags],fHTrackBit	; Assume no H track
	bt	si,fDisp_HCurTrackBit
	jnc	short NoHTrk			; Yes
	bts	[StatusFlags],fHTrackBit	; Set H track
NoHTrk:
	cmp	[fIcon],SIZEICONIC		; Are we ICONIC?
	jz	OkayUnlock			; Yes, Done
	cmp	[fIcon],SIZEPHYSWAKEUP		; Are we ICONIC (alternate)?
	jz	OkayUnlock			; Yes, Done
	bts	[StatusFlags],fFirstEvntBit	; First Stuff?
	jnc	short DoContrlChng		; Yes, pretend controler changed
	test	si,fDisp_Ctlr + fDisp_VRAM + fDisp_Curs ; Any change?
	jz	OkayUnlock			; no, Very odd!!!! Done
	test	esi,fDisp_Ctlr + fDisp_Curs
	jz	short ContrlValid
	btr	[StatusFlags],fVValidBit	; Indicate controller state not valid
	bt	si,fDisp_CtlrBit		; Controller state change?
	jnc	short ContrlValid		; No
DoContrlChng:
	push	edi
	push	cx
	push	si
	call	ProcControlChange		; Process controller change
	pop	si
	pop	cx
	pop	edi
ContrlValid:
    ;
    ; RePaint modified regions of display, first get a DC
    ;
	push	edi
	push	cx
	push	si
	call	MyGetDC
	pop	si
	mov	[lpPS.PShdc],di
	push	di
	or	di,di
	jz	short PaintBadUnlock
    ;
    ; Set paint area to whole screen
    ;
	mov	si,[hTTYWnd]
	lea	ax,[lpPS.PSrcPaint]		  ; Point to paint rect
	regptr	lpPntRect,ds,ax
	cCall	GetClientRect,<si,lpPntRect>
	lea	bx,[lpPS.PSrcPaint]		  ; DS:BX -> rect
	mov	cx,si				; Window handle in CX
	mov	si,di				; DC in si
	call	PrepPnt 			; Get ready
	cCall	HideCaret,<hTTYWnd>

	pop	di				; hDC
	pop	cx				; wParam
	pop	eax				; lParam
	push	eax				; Back onto stack
	push	cx
	push	di
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	UpdateScreen,<pPntStruc,cx,eax>
    ;
    ; NOTE here that we do NOT have to paint with the black brush if the
    ;	update fails like we have to in TTYPaint. This is because this
    ;	is just an update.
    ;
	or	ax,ax				; Clears carry
	jz	short PaintBad
	cCall	ShowCaret,<hTTYWnd>
    ;
    ; Track the cursor position in the approp way.
    ;
	bt	[StatusFlags],fHTrackBit	; Track Horiz?
	jnc	short TVert			; No
	call	TrackCursor
	jmp	short Dtrk

OkayUnlock:
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	GrbUnlockApp,<pPntStruc>
	jmp	Okay

PaintBadUnlock:
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	GrbUnlockApp,<pPntStruc>
PaintBad:
    ;
    ; If we come here while the paint code is already doing this
    ;	dialog we must protect ourselves
    ;	from re-entrancy because the update region is still outstanding. In
    ;	other cases this check doesn't hurt.
    ;
	bts	[StatusFlags],fBadPaintSemBit
	jc	short Dtrk		; Already doing this, don't re-enter
	bts	[StatusFlags2],fBadPaintRepBit
	jc	short DtrkRst		; Already done this once, don't again
	call	PaintDlg		; Tell user about it
DtrkRst:
	btr	[StatusFlags],fBadPaintSemBit
	jmp	short Dtrk

TVert:
	call	TrackCursorVert
Dtrk:
    ;
    ; Release the DC
    ;
	pop	di
	or	di,di
	jz	short OkayPx
	cCall	ReleaseDC,<hTTYWnd,di>
OkayPx:
	btr	[StatusFlags],fGrbProbBit	; Did something funny happen?
	pop	cx
	pop	edi
	jnc	Okay				; No, done
    ;
    ; The grabber cannot do this app in a Window
    ;
	bts	[StatusFlags2],fScreenSemBit
	jc	Okay
	call	ScreenDlg			; Tell user about it
	btr	[StatusFlags2],fScreenSemBit
	test	[StatusFlags],Terminate+Destroyed ; App finished?
	jnz	TTYClose		; Yes, zap it
	jmp	TTYDisplayMode		; Make it DISPLAY mode

;**
;
; TTYDisplayEvent - Process Display Events
;
;     This is WM_USER+26 message
;
; ENTRY:
;	SS = DS = Data of app grab is for
;	CX = wParam of message
;	EDI = lParam of message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYDisplayEvent:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	cmp	cx,VDA_DE_SpecialMin
	jb	short NotSpecialEvnt
	cmp	cx,VDA_DE_SpecialMax
	jb	short IsPrivateEvent
NotSpecialEvnt:
	cmp	cx,VDA_DE_ScreenGrabMin
	jb	short IsDispUPD
	cmp	cx,VDA_DE_ScreenGrabMax
	jb	short IsScreenGrb
IsDispUPD:
	call	TTYDisplayUPDY
	jmp	OkayResp

IsScreenGrb:
	call	TTYScreenGrab
	jmp	OkayResp

IsPrivateEvent:
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	GrabEvent,<pPntStruc,cx,edi>
	jmp	OkayResp

;**
;
; TTYScreenGrab - Perform Screen Grab
;
; ENTRY:
;	SS = DS = Data of app grab is for
;	CX = wParam from message
;	EDI = lParam from message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYScreenGrab:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	[GrabwParam],cx
	mov	[GrablParam],edi
	mov	eax,[StatusFlags]
	bt	eax,DestroyedBit		; Destroyed?
	jc	short FinishGrb 		; Yes, Ignore
	bt	eax,CreatedBit			; Created?
	jnc	short FinishGrb 		; No, Ignore
	bt	eax,fWindowedBit
	jc	short WndGRB
	call	BadAppDataX			; Process grab
FinishGrb:
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	GrabComplete,<pPntStruc,GrabwParam,GrablParam>
	mov	[GrabwParam],-1
	mov	[GrablParam],0
	jmp	Okay

WndGRB:
	call	GrabScreen
	jmp	short FinishGrb

;**
;
; GrabScreen - Grab the entire screen into the clipboard (select whole screen)
;
;    This is what happens when ALT-PrtSc is hit for an app in a Window
;
; ENTRY:
;	DS = Data of app to grap screen of MUST BE APP RUNNING IN A WINDOW.
; EXIT:
;	Text Data on screen placed in ClipBoard
; USES:
;	ALL but DS,SS,BP
;
GrabScreen:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; First clear any selection as we are going to use the Selection
    ;	logic to do the grab
    ;
	call	ClearSelection		; Clear any selections
    ;
    ; Flip the display
    ;
	call	FlipScreen		; Invert the display
	mov	[MouseDown],MOUSEDOWNMOUSE ; Say mouse is down
    ;
    ; Tell grabber about start at 0,0
    ;
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	BeginSelection,<pPntStruc,0,0>	; Start at 0,0
	mov	[Anchor],0		; Say there is a selection
    ;
    ; Set selection endpoint to lower right (whole screen)
    ;
	mov	dx,[FullScrHeight]
	mov	ax,[FullScrWidth]
	mov	di,dataOffset WinEXTP
	call	MakeRect
    ;
    ; Render this "selection" and clear it
    ;
	jmp	TTYCopy


;**
;
; FlipScreen - Flip the display screen
;
; ENTRY:
;	DS = Data of app to Flip display of
; EXIT:
;	Screen in inverse video
; USES:
;	ALL but DS,SS,BP
;
FlipScreen:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	si,dataOffset WinRect		; Rect of client area
	mov	di,dataOffset InterRect 	; Target rect
	push	ds
	pop	es
	errnz	rcLeft
	errnz	rcTop-2
	errnz	rcRight-4
	errnz	rcBottom-6
	mov	dx,[FullScrHeight]
	sub	dx,[VisiRow]			; DX is MAX for Bottom
	mov	cx,[FullScrWidth]
	sub	cx,[VisiCol]			; CX is MAX for Right
	cld
	movsw					; Left is untouched
	movsw					; Top is untouched
	lodsw					; Right
	cmp	ax,cx
	jbe	short OkRt
	mov	ax,cx
OkRt:
	stosw
	lodsw					; Bottom
	cmp	ax,dx
	jbe	short OkBt
	mov	ax,dx
OkBt:
	stosw
	call	MyGetDC
	mov	bx,dataOffset InterRect 	; Rect of screen
	jmp	MyInvert2

;**
;
; TTYPasteDone - Paste is complete
;
;	This is WM_USER+28 message
;
; ENTRY:
;	SS = DS = Data of app paste complete is for
;	CX = wParam from Windows message (completion code)
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYPasteDone:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	btr	[StatusFlags],fPastingBit
	jnc	OkayResp			; No paste was going
	push	cx
	mov	ax,cmPaste
	call	ResetWinText
	btr	[StatusFlags],fRestFgrndBit	; Restore?
	jnc	short CheckPstErr		; No
	btr	[StatusFlags],fBackgroundBit
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
	call	AssignKeyBrd			; Recover focus if approp
CheckPstErr:
	pop	cx
	cmp	cx,2
	jnz	OkayResp
	mov	ax,msgPasteErr
	call	ShowMessage
	jmp	OkayResp

;**
;
; TTYSwitchContextPanic - Switch VM with Focus SYS VM SPECIAL HANDLING
;
;	This is WM_USER+33 message
;
; NOTE THAT THIS ROUTINE MUST MAKE A SETFOCUS CALL TO THE SHELL IN ALL CASES.
;     The reason for this is SetFocus boost management.
;
; ENTRY:
;	SS = DS = Data of app switch context came on
;	CX = wParam from Windows message == 0 if this VM getting focus
;					 != 0 if SYS VM getting focus
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYSwitchContextPanic:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	or	cx,cx
	jz	TTYSwitchContext
	push	edi
	push	bp
	mov	bp,sp
	sub	sp,MAXCAPBUFFERSIZE
	call	ReturnKeyBrdFORCE
    ;
    ; If I am a Windowed Old app, and I am OPEN, minimize me.
    ;
	bt	[StatusFlags],fWindowedBit	; Windowed?
	jnc	short NotWnd			; No
	cmp	[fIcon],SIZEICONIC		; Are we ICONIC?
	je	short NotWnd			; Yes, no prob
	cmp	[fIcon],SIZEPHYSWAKEUP		; Are we ICONIC (alternate)?
	je	short NotWnd			; Yes, no prob
	bt	[StatusFlags2],fInMenuMdBit	; Was I in menu mode?
	jnc	short NotMen2			; No
	cCall	SendMessage,<[hTTYWnd],WM_CANCELMODE,0,0,0>
NotMen2:
	bt	[StatusFlags],fDialogBit	; Was I Dialoging?
	jnc	short ShrnkWnd			; No, OK, make me ICONIC
	cCall	GetLastActivePopup,<[hTTYWnd]>
	cmp	ax,[hTTYWnd]
	je	short CleanUpDn
	cCall	SendMessage,<ax,WM_CLOSE,0,0,0>
CleanUpDn:
    ;
    ; Make sure my Window is enabled so I do not get HOSED.
    ;
	cCall	EnableWindow,<[hTTYWnd],1>
ShrnkWnd:
	cCall	ShowWindow,<[hTTYWnd],SHOW_ICONWINDOW>
NotWnd:
    ;
    ; Now hunt for a windows app to activate
    ;
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	mov	cx,[hTTYWnd]
	mov	di,sp
NextWindx:
	xor	ax,ax
	push	es
	call	GetNextWindow
	pop	es
	cmp	ax,[hTTYWnd]		; Gone through list and not found?
	jz	short OkayRespP 	; Yes, no non-old apps, no options.....
	mov	cx,ax
	mov	si,cdataOffset PhysVMTable
Lloopx:
	cmp	si,cdataOffset PhysVMTableEnd
	jae	short GotWndx		; Didn't find target, must be windows
	cmp	es:[si.Phys_VM_Whnd],0
	jz	short NextPgx
	cmp	es:[si.Phys_VM_Whnd],cx ; Found the target?
	jz	short NextWindx 	; Yes, this is an old app
NextPgx:
	add	si,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopx

GotWndx:
    ;
    ; Activate this window like ALT-ESC to it would
    ;
	cCall	SwitchToThisWindow,<cx,0>
OkayRespP:
	add	sp,MAXCAPBUFFERSIZE
	pop	bp
	jmp	OkayResp


;**
;
; TTYSwitchContext - Switch VM with Focus
;
;	This is WM_USER+21 message
;
; NOTE THAT THIS ROUTINE MUST MAKE A SETFOCUS CALL TO THE SHELL IN ALL CASES.
;     The reason for this is SetFocus boost management.
;
; ENTRY:
;	SS = DS = Data of app switch context came on
;	CX = wParam from Windows message == 0 if this VM getting focus
;					 != 0 if SYS VM getting focus
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYSwitchContext:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; For our purposes this behaves like a hot key to us unless it
    ;	is to the SYS VM. Also it moves the Windows activation like
    ;	ALT-ESC rather than ALT-TAB.
    ;
	push	edi
	jcxz	Takeit
ToSYSVM:
	call	ReturnKeyBrdFORCE
	jmp	OkayResp

Takeit:
	bt	[StatusFlags],fOwnKbdBit ; Already have focus?
	jc	short FocToMe		; Yes, a NOP but do setfocus anyway
	call	ClearKbOwn		; Clear current owner
	bt	[StatusFlags],fActiveBit; Am I the active window?
	jc	short DoWake		; Yes, no windows noise
    ;
    ; Activate me like ALT-ESC to me would
    ;
	mov	ax,[hTTYWnd]
	bt	[StatusFlags],fDialogBit; Dialoging?
	jnc	short DoSwitch		; No
	call	FindDialogChild
DoSwitch:
	cCall	SwitchToThisWindow,<ax,0>
DoWake:
	mov	cx,SIZEPHYSWAKEUP	; Assume full screen
	bt	[StatusFlags],fWindowedBit ; Full screen?
	jnc	short TTYsizeWakeUpC	; Yes, wake me up
	call	AssignKeyBrd		; time for me to get keyboard
	jmp	OkayResp

TTYsizeWakeUpC:
	call	TTYsizeWakeUp
	jmp	OkayResp

FocToMe:
	mov	ebx,[ThisVM]
	or	ebx,ebx
	jz	short ToSYSVM
	call	DoShellSetFocus
	jmp	OkayResp

;**
;
; TTYTakeKybd - Set that I have the keyboard focus
;
;	This is WM_USER+10 message
;
; ENTRY:
;	SS = DS = Data of app
;	CX = wParam from Windows message NOT USED
;	EDI = lParam from Windows message NOT USED
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYTakeKybd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	di,SEG _CDATA
	mov	es,di
    assumes es,cdata
	mov	di,[ThisPhysEnt]
	bts	es:[di.Phys_VM_Flags],fOwnKbdBit
	bts	[StatusFlags],fOwnKbdBit
	jmp	Okay

;**
;
; TTYSwitchScnAssist - Assist for SHELL ALT-TAB/ESC
;
;	This is WM_USER+30 message
;
; ENTRY:
;	SS = DS = Data of app that is start of Z order traverse
;	CX = wParam from Windows message
;	     = 0 Go Forward
;	     = 1 Go Backward
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYSwitchScnAssist:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

	push	edi
	push	bp
	mov	bp,sp
	sub	sp,MAXCAPBUFFERSIZE + (SIZE VMDA_SA_Colors)+2+2

SwMsgID  equ	dword ptr [bp+2]
SwDirec  equ	word ptr [bp-2]
SwFlgs	 equ	word ptr [bp-4]
CapBuf	 equ	byte ptr [bp-(MAXCAPBUFFERSIZE + 4)]
ColorBuf equ	byte ptr [bp-(MAXCAPBUFFERSIZE + (SIZE VMDA_SA_Colors) + 4)]

SwFlgsBadList	equ	0000000000000001B

	mov	SwFlgs,0
	mov	SwDirec,cx
	lea	si,ColorBuf
	cCall	GetDC,<0>
	mov	di,ax
	or	ax,ax
	jz	NoTarg2
	regptr	RGBColor,dx,ax
	xor	ax,ax			; BLACK
	xor	dx,dx
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	regptr	pPntStruc,ds,bx
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
	mov	[si.VMDA_SA_Black],edx
	xor	ax,ax			; WHITE
	dec	ax
	xor	dx,dx
	mov	dl,al
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	regptr	pPntStruc,ds,bx
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
	mov	[si.VMDA_SA_White],edx
	cCall	GetSysColor,<COLOR_BACKGROUND>
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	regptr	pPntStruc,ds,bx
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
	mov	[si.VMDA_SA_DeskTop],edx
	cCall	GetSysColor,<COLOR_ACTIVECAPTION>
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
	mov	[si.VMDA_SA_ActvCap],edx
	cCall	GetSysColor,<COLOR_INACTIVECAPTION>
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
	cmp	edx,[si.VMDA_SA_ActvCap]
	jnz	short OkColors
    ;
    ; The most likely case here is that the inactive color is a dithered
    ;	version of the active color. We will try BLACK for the inactive color.
    ;	If that doesn't work, we'll not the active color
    ;
	xor	dx,dx
	xor	ax,ax
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
	cmp	edx,[si.VMDA_SA_ActvCap]
	jnz	short OkColors
	cCall	GetSysColor,<COLOR_ACTIVECAPTION>
	not	dx
	and	dx,00FFh
	not	ax
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
OkColors:
	mov	[si.VMDA_SA_InacCap],edx
	cCall	GetSysColor,<COLOR_WINDOWFRAME>
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
	mov	[si.VMDA_SA_WindowFrm],edx
	cCall	GetSysColor,<COLOR_CAPTIONTEXT>
	cCall	GetNearestColor,<di,RGBColor>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	cCall	GrbGetTextColor,<pPntStruc,RGBColor>
	shl	edx,16
	mov	dx,ax
	mov	[si.VMDA_SA_CaptText],edx
	cCall	ReleaseDC,<0,di>

	lea	di,CapBuf
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	call	CheckWindowList
	jc	short NoTarg2a
	mov	cx,[hTTYWnd]
	mov	ax,SwDirec
GetNext:
	call	GetNextWindow
    assumes es,nothing
	mov	cx,ax
	xor	ebx,ebx
	dec	ebx			; Assume a windows app
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	mov	si,cdataOffset PhysVMTable
Lloopm:
	cmp	si,cdataOffset PhysVMTableEnd
	jae	short TellShell 	; Didn't find target, must be windows
	cmp	es:[si.Phys_VM_Whnd],0
	jz	short NextPgm
	cmp	es:[si.Phys_VM_Whnd],cx ; Found the target?
	jz	short TellShellVM	; Yes, this is an old app
NextPgm:
	add	si,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopm

TellShellVM:
	mov	ebx,es:[si.Phys_VM_VMHand]
	jmp	short TellShell

NoTarg2a:
	or	SwFlgs,SwFlgsBadList
NoTarg2:
	xor	cx,cx
	dec	cx
	xor	ebx,ebx
	dec	ebx
	mov	word ptr ss:[di],0
TellShell:
	push	ss
	pop	es
    assumes es,data
	movzx	edi,di
	lea	si,ColorBuf
	movzx	esi,si
	mov	edx,SHELL_Switcher_Assist
	call	[ShellCallAddr]
	or	ax,ax
	jz	short AssistDone
	movzx	ax,dl
	jmp	short GetNext

AssistDone:
    assumes es,nothing
	test	SwFlgs,SwFlgsBadList
	jz	short AssistOK
    ;
    ; We have detected a bad window list. We will make sure Windows has
    ;	Focus and otherwise do NOTHING
    ;
	call	ReturnKeyBrdFORCE
	jmp	short OkayJXC

AssistOK:
	inc	cx			; Cancel?
	jz	short OkayJXC		; Yes, done, I still have focus
	dec	cx
	movzx	dx,dl
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	bts	[GlobalFlags],SwitcherSetBit
	push	es
	push	cx
	push	dx
	cCall	SwitchToThisWindow,<cx,dx>
	pop	dx
	pop	cx
	pop	es
    ;
    ; We just moved the focus with SwitcherSet set. This disables the
    ;	ReturnKeyBrd call in TTYActivate. This means that I may still
    ;	have my fOwnKbd bit set, check here for clearing it off.
    ;
	btr	[GlobalFlags],SwitcherSetBit
	cmp	cx,[hTTYWnd]		; Switch to Me?
	jz	short OkayJXC		; Yes, don't muck with keyboard bit
					;   also, focus not moving.....
	btr	[StatusFlags],fOwnKbdBit; I do not own keyboard
	call	SetPhysState		; Set phys bits
	or	dl,dl			; Alt-ESC?
	jnz	short OkayJXC		; No
    ;
    ; We have just activated the target window via ALT-ESC. If the target
    ;	window is a FULL SCREEN VM, we have already done a set focus to
    ;	him (SHELL did this). The problem is that the above SwitchToThisWindow
    ;	call did not activate the full screen old app (set his fOwnKbd bit)
    ;	because it was an alt-esc activation. Thus we need to send this guy
    ;	the "you got the keyboard" message (WM_USER+10).
    ;
	mov	si,cdataOffset PhysVMTable
Lloopz:
	cmp	si,cdataOffset PhysVMTableEnd
	jae	short OkayJXC		; Didn't find target, done
	cmp	es:[si.Phys_VM_Whnd],0
	jz	short NextPgmz
	cmp	es:[si.Phys_VM_Whnd],cx ; Found the target?
	jz	short AdjFoc		; Yes, check furthur
NextPgmz:
	add	si,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopz

AdjFoc:
	bt	es:[si.Phys_VM_Flags],fWindowedBit
	jc	short OkayJXC		; Windowed, OK
    ;
    ; Target is FULL SCREEN old app, tell him he has focus.
    ;
	xor	ax,ax
	cCall	SendMessage,<cx,WM_USER+10,ax,ax,ax>
OkayJXC:
    assumes es,nothing
	mov	edi,SwMsgID
	call	RespondMsgComplete
	add	sp,MAXCAPBUFFERSIZE + (SIZE VMDA_SA_Colors) + 4
	pop	bp
	pop	edi
	jmp	Okay


;**
;
; GetNextWindow - Get the Window handle and Caption text of the next app
;
; ENTRY:
;	DS = SS = Data
;	SS:DI -> Buffer to hold caption name
;	CX = Window handle of current Window
;	AX == 0
;	    Switch to next
;	AX != 0
;	    Switch to prev
; EXIT:
;	AX = Window handle of next window
;	SS:DI buffer filled in with caption text (NUL TERMINATED)
; USES:
;	ALL but DS,SS,BP,SP,DI
;
GetNextWindow:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	regptr	lpTxt,ss,di
	mov	si,cx				; Save this in case of barf
	or	ax,ax
	jz	short GetWnd
	mov	ax,1				; The arg is 0 or 1
GetWnd:
	cCall	GetNextQueueWindow,<cx,ax>
	or	ax,ax
	jz	short NoNext			; BARF!!!!!
GetWText:
	push	ax
	cCall	DefWindowProc,<ax,WM_GETTEXT,MAXCAPBUFFERSIZE,lpTxt>
	or	ax,ax
	jnz	short NMOK
	pop	ax
	push	ax
	cCall	GetWindow,<ax,GW_OWNER>
	or	ax,ax
	jz	short NMOK
	cCall	DefWindowProc,<ax,WM_GETTEXT,MAXCAPBUFFERSIZE,lpTxt>
NMOK:
	cCall	AnsiToOem,<lpTxt,lpTxt> 	; Render it to OEM form
	pop	ax				; Window handle
	ret

NoNext:
	mov	ax,si				; If BARF, just keep returning Input
	jmp	short GetWText


;**
;
; CheckWindowList - Check to see if the Window list is "good"
;
;    "Good" is defined as "having a Windows window on the list".
;    We need to check for this because of RUN= and command line start up.
;    It is possible by starting an EXCLUSIVE mode app via command line or
;    RUN= in WIN.INI to be in a state where there are no Windows apps on the
;    list. This means it may be impossible to switch back to VM1, forcing the
;    user to ALT-ENTER or ALT-SPACE one of his full screen apps to get Windows
;    to finish initializing so that the MS-DOS executive is on the list.
;    We detect this case here and set a return so it can be dealt with.
;
; ENTRY:
;	DS = SS = Data
;	SS:DI -> Buffer to hold caption name
;	ES = CDATA
; EXIT:
;	Carry Set
;	    List is "bad" and AX == -1
;	Carry Clear
;	    List is "good"
; USES:
;	FLAGS if return carry clear
;	FLAGS and AX if return carry set
;
CheckWindowList:
    assumes ds,data
    assumes ss,data
    assumes es,cdata
	bt	[GlobalFlags],FirstALTBBit ; List is known good?
	jc	short OkRetDone 	; Yes
	pusha
	mov	cx,[hTTYWnd]
NextWind:
	xor	ax,ax
	push	es
	call	GetNextWindow
	pop	es
	cmp	ax,[hTTYWnd]		; Gone through list and not found?
	jz	short BadRet		; Yes, list is bad
	mov	cx,ax
	mov	si,cdataOffset PhysVMTable
Lloopg:
	cmp	si,cdataOffset PhysVMTableEnd
	jae	short OKRet		; Didn't find target, must be windows, List is Good
	cmp	es:[si.Phys_VM_Whnd],0
	jz	short NextPg
	cmp	es:[si.Phys_VM_Whnd],cx ; Found the target?
	jz	short NextWind		; Yes, this is an old app
NextPg:
	add	si,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopg

OKRet:
	popa
	bts	[GlobalFlags],FirstALTBBit ; List it good, no more checking needed
OkRetDone:
	clc
	ret

BadRet:
	popa
	mov	ax,-1
	stc
	ret


;**
;
; TTYFileSysChange - Handler for filesyschange messasge from shell
;
;	This is WM_USER+31 message
;
; ENTRY:
;	SS = DS = Data of app that is start of Z order traverse
;	CX = wParam from Windows message NOT USED
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYFileSysChange:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	mov	edx,SHELL_Get_FileSysChng
	call	[ShellCallAddr]
	jc	OkayResp
	push	esi
	cCall	GlobalAlloc,<GMEM_DDESHARE,0,MAXFSCINFOSIZE>
	pop	esi
	or	ax,ax
	jz	OkayResp
	push	ax
	push	ds
	push	esi
	cCall	GlobalLock,<ax>
	pop	esi
	or	dx,dx
	jz	short FSCDoneFree
	mov	ds,[Ring1DSSel] 	; DS:ESI -> Filesys data
    assumes ds,nothing
	mov	es,dx
	movzx	edi,ax
	mov	ecx,MAXFSCINFOSIZE
	cld
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
	mov	di,ax
	lea	ax,[di.VMDA_FSC_Buffer]
	regptr	FSCBuff,es,ax
	cCall	SendMessage,<-1,WM_FILESYSCHANGE,es:[di.VMDA_FSC_Func],FSCBuff>
FSCDoneFree:
	pop	ds
    assumes ds,data
	pop	di
	cCall	GlobalUnlock,<di>
	cCall	GlobalFree,<di>
	jmp	OkayResp


;**
;
; TTYTypeChange - VM has changed its type
;
;	This is WM_USER+22 message
;
; ENTRY:
;	SS = DS = Data of app type change is for
;	CX = wParam from Windows message
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYTypeChange:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Get my new state
    ;
	push	edi
	call	GetVMState
	call	SetPhysState			; Set phys state bits
    ;
    ; The only thing we need to check for now is that a Windowed old app
    ;	with an OPEN Window has suddenly become full screen. In this case we
    ;	need to become ICONIC so that we do not have a window.
    ;
	cmp	[fIcon],SIZEICONIC		; Are we ICONIC?
	jz	short OkayResp			; Yes, nothing to worry about
	cmp	[fIcon],SIZEPHYSWAKEUP		; Are we ICONIC (alternate)?
	jnz	short Nowake1			; No
	bt	[StatusFlags],fWindowedBit	; Are we full screen?
	jc	short OkayRespJx		; No, ODD?????
	call	AssignKeyBrd			; time for me to get keyboard
OkayRespJx:
	mov	[fIcon],SIZEICONIC		; we are now ICONIC
	jmp	short OkayResp			; Done.

Nowake1:
    ;
    ; We are NOT ICONIC
    ;
	bt	[StatusFlags],fWindowedBit	; Are we full screen?
	jc	short OkayResp			; No, nothing to worry about
    ;
    ; If I was in menu mode, cancel it.
    ;
	bt	[StatusFlags2],fInMenuMdBit	; Was I in menu mode?
	jnc	short NotMen1			; No
	cCall	SendMessage,<[hTTYWnd],WM_CANCELMODE,0,0,0>
NotMen1:
	bt	[StatusFlags],fDialogBit	; Was I Dialoging?
	jnc	short CleanUpDn2		; No, OK
	cCall	GetLastActivePopup,<[hTTYWnd]>
	cmp	ax,[hTTYWnd]
	je	short CleanUpDn2
	cCall	SendMessage,<ax,WM_CLOSE,0,0,0>
CleanUpDn2:
    ;
    ; We just switched an OPEN Windowed VM to Full Screen.
    ;	Need to make me ICONIC
    ;
	cCall	ShowWindow,<[hTTYWnd],SHOW_ICONWINDOW>
    ;
    ; Make sure my Window is enabled so I do not get HOSED.
    ;
	cCall	EnableWindow,<[hTTYWnd],1>
	errn$	OkayResp			; Fall into OkayResp
;**
;
; OkayResp
;
;	Respond to message DO NOT CALL THIS!!!!! MUST JUMP TO IT!!!!!!
;
; ENTRY:
;	SS = DS = Data of app
;	DWORD [SS:SP] = Message ID (lParam of message)
;	WORD [SS:SP+4] = Return address
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
OkayResp:
	pop	edi
	call	RespondMsgComplete
	jmp	Okay

;**
;
; TTYDisplayProtMSG - Display a message box from protected mode
;
;	This is WM_USER+25 message
;
; ENTRY:
;	SS = DS = Data of app message is on
;	CX = wParam from Windows message != 0 if Important message
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYDisplayProtMSG:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	jecxz	NotSysModal
	call	ReturnKeyBrdFORCE
NotSysModal:
	mov	edx,SHELL_Get_Message_Txt
	call	[ShellCallAddr]
	push	ss
	pop	es
    assumes es,data
	mov	ds,[Ring1DSSel]
    assumes ds,nothing
	xor	bx,bx
	jecxz	short noCapt
	mov	bx,82
	sub	sp,bx
	mov	esi,ecx
	mov	di,sp
	mov	cx,sp
	push	ax		; Save message box flags
CpLp1:
	lods byte ptr ds:[esi]
	stosb
	or	al,al
	jnz	short CpLp1
	pop	ax
noCapt:
    ;
    ; ss:cx - caption, cx == 0 if standard caption
    ; bx is local byte count of stack vars
    ; ax = message box flags
    ;
	push	cx		; Save caption text pointer
	push	ax		; Save message box flags
	mov	esi,edx
	xor	cx,cx
	cld
SizeLp:
	inc	cx
	lods byte ptr ds:[esi]
	or	al,al
	jnz	short SizeLp

	inc	cx		; Round CX up to EVEN number
	and	cx,1111111111111110b
	add	bx,cx
	mov	esi,edx
	pop	ax		; message box flags
	pop	dx		; caption text pointer
	sub	sp,cx
	movzx	edi,sp		; ES:EDI -> buffer for message text
	movzx	ecx,cx
	cld
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
	mov	si,ax		; Message box flags
	mov	cx,dx		; Caption text pointer
	mov	di,sp		; ss:di -> message text
	push	ss
	pop	ds
    assumes ds,data
	push	bx
	call	MyMessageBox
	pop	bx
	add	sp,bx
	movzx	ecx,ax		; Response in ecx
	jmp	OkayResp


;**
;
; TTYWindowMode/TTYWindowModeTerm - Set app in Window Mode
;
;	NOTE: TTYWindowModeTerm is used by ShowTerminate after the app has
;		exited.
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	None
; USES:
;	C standard
;
TTYWindowMode:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	test	[StatusFlags],Terminate+Destroyed ; App finished?
	jnz	Okay				; Yes, ignore
	bt	[StatusFlags],CreatedBit	; Created?
	jnc	Okay				; No, ignore
TTYWindowModeTerm:
	pushad
	call	GetVMState
	popad
	bt	[StatusFlags],fWindowedBit	; Already Window?
	jc	Okay				; Yes, ignore
	btr	[StatusFlags2],fBadPaintRepBit	; Type change resets this
	call	ClearSelection			; Clear any selection
	call	ClearScroll			; Cancel any scroll
	and	[StatusFlags],NOT(fVValid)
	or	[StatusFlags],fWindowed
	call	ReturnKeyBrd			; Make sure we don't have focus
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
	jc	short WindProb
	call	ProcControlChange		; Do scroll bars and re-size
WindOK:
	call	AssignKeyBrd			; Recover focus if approp
    ;
    ; Check for special cases......
    ;
	btr	[StatusFlags],fMaxWndSwtchBit	; Special stuff?
	jc	short ZoomIt			; Yes
	btr	[StatusFlags],fMaxWndSwIfAcBit	; Special stuff?
	jc	short RestItIfAc		; Yes
	btr	[StatusFlags],fWndSwtchBit	; Special stuff?
	jc	short RestIt			; Yes
FinishWnd:
	call	SetPhysState			; Update Phys state
	jmp	Okay

WindProb:
	btr	[StatusFlags],fWindowedBit	; Restore that it's full screen
	jmp	short WindOK

ZoomIt:
	cCall	ShowWindow,<[hTTYWnd],SHOW_FULLSCREEN>
	jmp	short FinishWnd

RestItIfAc:
	bt	[StatusFlags],fActiveBit	; Are we active?
	jnc	short FinishWnd 		; No
RestIt:
	cCall	DefWindowProc,<[hTTYWnd],WM_SYSCOMMAND,SC_RESTORE,0,0>
	jmp	short FinishWnd

;**
;
; TTYDisplayMode - Set app in display mode
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	None
; USES:
;	C standard
;
TTYDisplayMode:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	test	[StatusFlags],Terminate+Destroyed ; App finished?
	jnz	Okay				; Yes, ignore
	bt	[StatusFlags],CreatedBit	; Created?
	jnc	Okay				; No, ignore
	pushad
	call	GetVMState
	popad
	bt	[StatusFlags],fWindowedBit	; Already Full screen?
	jnc	Okay				; Yes, ignore
	btr	[StatusFlags2],fBadPaintRepBit	; Type change resets this
	test	[StatusFlags],fScroll+fSelect	; Scroll or Select?
	jnz	NDispMd 			; Yes, tell user to cancel
	cmp	byte ptr [Anchor],-1		; Is there a selection (testing for mouse selction)?
	jnz	NDispMd 			; Yes, tell user to cancel
	push	[fIcon] 			; Save current state
	cmp	[fIcon],SIZEICONIC		; ICONIC?
	jz	short MakeDisply		; Yes
	bt	[StatusFlags2],fInMenuMdBit	; Was I in menu mode?
	jnc	short NotMen3			; No
	cCall	SendMessage,<[hTTYWnd],WM_CANCELMODE,0,0,0>
NotMen3:
	bt	[StatusFlags],fDialogBit	; Was I Dialoging?
	jnc	short CleanUpDn3		; No, OK, make me ICONIC
	cCall	GetLastActivePopup,<[hTTYWnd]>
	cmp	ax,[hTTYWnd]
	je	short CleanUpDn3
	cCall	SendMessage,<ax,WM_CLOSE,0,0,0>
CleanUpDn3:
	cCall	ShowWindow,<hTTYWnd,SHOW_ICONWINDOW>
MakeDisply:
	btr	[StatusFlags],fWindowedBit	; Set Full Screen
	call	ReturnKeyBrd			; Make sure we don't have focus
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
	jc	short DispProb
DispOK:
FinishFullScr:
	pop	ax				; Get prev state
	cmp	ax,SIZEICONIC			; ICON?
	jz	short NoWkUp			; Yes
	bt	[StatusFlags],fWindowedBit	; Am I really ready to start?
	jc	short NoWkUp			; No
	mov	[fIcon],SIZEPHYSWAKEUP		; Make me Run
NoWkUp:
	call	AssignKeyBrd			; time for me to get keyboard
	btr	[StatusFlags],fLockSuspBit	; Auto Resume?
	jc	TTYResume			; Yes, Resume it (calls SetPhysState)
	call	SetPhysState			; Update Phys state
	jmp	Okay

NDispMd:
	call	DisplayDlg
	jmp	Okay

    ;
    ; WATCH OUT!!!!! Previous FICON value is on stack here!!!!!!!
    ;
DispProb:
	bts	[StatusFlags],fWindowedBit	; ReSet windowed
ExcProb:
%OUT Hmmmmmmmm??????
	jmp	short DispOK

;**
;
; TTYPhysicalMode - Set app in Physical mode
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	None
; USES:
;	C standard
;
TTYPhysicalMode:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	test	[StatusFlags],Terminate+Destroyed ; App finished?
	jnz	Okay				; Yes, ignore
	bt	[StatusFlags],CreatedBit	; Created?
	jnc	Okay				; No, ignore
	bt	[StatusFlags],fExclAppBit	; Already Physical?
	jc	Okay				; Yes, ignore
	test	[StatusFlags],fScroll+fSelect	; Scroll or Select?
	jnz	short NDispMd			; Yes, tell user to cancel
	cmp	byte ptr [Anchor],-1		; Is there a selection (testing for mouse selction)?
	jnz	short NDispMd			; Yes, tell user to cancel
	push	[fIcon] 			; Save current state
	cmp	[fIcon],SIZEICONIC		; ICONIC?
	jz	short MakePhysical		; Yes
	bt	[StatusFlags2],fInMenuMdBit	; Was I in menu mode?
	jnc	short NotMen4			; No
	cCall	SendMessage,<[hTTYWnd],WM_CANCELMODE,0,0,0>
NotMen4:
	bt	[StatusFlags],fDialogBit	; Was I Dialoging?
	jnc	short CleanUpDn4		; No, OK, make me ICONIC
	cCall	GetLastActivePopup,<[hTTYWnd]>
	cmp	ax,[hTTYWnd]
	je	short CleanUpDn4
	cCall	SendMessage,<ax,WM_CLOSE,0,0,0>
CleanUpDn4:
	cCall	ShowWindow,<hTTYWnd,SHOW_ICONWINDOW>
    ;
    ; WARNING!!! This is jumped to up in the TTYDisplayMode code!!!!!!
    ;
MakePhysical:
	bts	[StatusFlags],fExclAppBit	; Set Exclusive
	call	ReturnKeyBrd			; Make sure we don't have focus
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
    ;
    ; Following jumps will reassign focus if approp.
    ;
	jnc	FinishFullScr
	btr	[StatusFlags],fExclAppBit	; ReSet Exclusive
	jmp	ExcProb

;**
;
; TTYResume - Handle message for Resume Menu Item
;
; ENTRY:
;	DS = Data of app
;;; THIS ROUTINE IS CALLED INTERNALLY THESE NORMAL PARMS NOT SET!!!!
;;;	  CX = wParam from message
;;;	  EDI = lParam from message
;;;	  SI = Window Handle
;;;	  AX = Message number
; EXIT:
;	DX=AX=0
; USES:
;	C standard
;
TTYResume:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fLockSuspBit ; Can we resume?
	jc	Okay			; No, ignore, no error
	btr	[StatusFlags],SuspendedBit ; Suspended (and reset)?
	jnc	Okay			; No, ignore, no error
	bt	[StatusFlags],DestroyedBit ; Destoryed?
	jc	Okay			; Yes, ignore
	bt	[StatusFlags],CreatedBit ; Created?
	jnc	Okay			; No, ignore
	call	ReturnKeyBrd			; Make sure we don't have focus
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
	jnc	short ResFinish
	call	ResumeDlg
ResFinish:
	call	SetPhysState		; Update phys bits
	call	AssignKeyBrd		; recover focus if approp
	jmp	Okay

;**
;
; TTYSuspend - Handle message for Suspend Menu Item
;
; ENTRY:
;	DS = Data of app
;;; THIS ROUTINE IS CALLED INTERNALLY THESE NORMAL PARMS NOT SET!!!!
;;;	  CX = wParam from message
;;;	  EDI = lParam from message
;;;	  SI = Window Handle
;;;	  AX = Message number
; EXIT:
;	Carry set
;	    Could not suspend
;	Carry clear
;	    Suspended
; USES:
;	C standard
;
TTYSuspend:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	test	[StatusFlags],Suspended+Destroyed ; Suspended or destroyed?
	jnz	short SusOK		 ; Yes, ignore, OK
	bt	[StatusFlags],CreatedBit ; Not created yet?
	jnc	short SusOK		 ; Nope, Ignore
	bts	[StatusFlags],SuspendedBit ; Suspended
	call	ReturnKeyBrd		 ; Make sure we don't have focus
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
	jc	short SusErr		; Not allowed now
	call	SetPhysState		; Update phys bits
	call	AssignKeyBrd		; recover focus if approp
SusOK:
	clc
	ret

SusErr:
	btr	[StatusFlags],SuspendedBit ; ReSet Suspended
	call	SuspendDlg
	stc
	ret

;**
;
; TTYDestroy - Detroy the app VM
;
; ENTRY:
;	DS = Data of app to ask about
; EXIT:
;	Shuts app down and throws it away
; USES:
;	ALL but DS,SS,BP
;
TTYDestroy:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],TerminateBit ; App finished?
	jc	TTYClose		; Yes, treat like close
    ;
    ; Destroying "active" VM!!!!!
    ;
    ; Check if close is enabled
    ;
	mov	ebx,[ThisVM]
	mov	edx,SHELL_Query_Destroy
	call	[ShellCallAddr]
	jc	short DoFlush
	bt	[pifW386Flags],fEnableCloseBit	; Enable close?
	jc	TTYClose		; Yes, Blast it
ConfirmBlastIt:
	call	DestroyDlg		; Talk to user
	cmp	di,IDCANCEL		; Ok?
	jz	Okay			; no, user canceled
	bts	[StatusFlags],TerminateBit ; Force close
	jmp	TTYClose		; Blast it

DoFlush:
	call	FlushMessage		; Get possible PM message
	jmp	short ConfirmBlastIt	; Get Confirm

;**
;
; ProcControlChange - Do Window relating things due to a Controller state
;	change. Re-size the window so that scroll bars etc are updated
;
; ENTRY:
;	DS = SS = Data of app - SHOULD BE AN APP IN A WINDOW
; EXIT:
;	Controller change stuff completed
; USES:
;	ALL but DS,SS,BP
;
ProcControlChange:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fWindowedBit ; Full Screen?
	jnc	Okay			; Yes, no window, forget it
    ;
    ; Get new Window size
    ;
	mov	bx,dataOffset WinRect
	regptr	dsbx,ds,bx
	cCall	GetClientRect,<[hTTYWnd],dsbx>
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	mov	cx,dataOffset FullScrHeight
	mov	ax,dataOffset FullScrWidth
	regptr	pFullWid,ds,ax
	regptr	pFullHeight,ds,cx
	cCall	SetPaintFnt,<pPntStruc,pFullWid,pFullHeight>
	mov	[XMaxCol],ax
	mov	[YMaxLine],dx
    ;
    ; Adjust size if needed
    ;
	call	CheckMaxSizeAdjust
    ;
    ; Do scroll bars
    ;
	mov	bx,dataOffset WinRect
	push	bx
	cCall	GetClientRect,<[hTTYWnd],dsbx>
	pop	bx
	mov	di,[bx.rcBottom]
	sub	di,[bx.rcTop]
	shl	edi,16
	mov	di,[bx.rcRight]
	sub	di,[bx.rcLeft]
	mov	cx,[fIcon]		; Current state
	call	TTYSize 		; Do scroll bars
	jmp	Okay

;**
;
; TTYDoAltENTER - Process ALT-ENTER HOT KEY
;
;	This is WM_USER+7 message
;
; ENTRY:
;	SS = DS = Data of app being ALT-ENTERED
;	CX = wParam from Windows message NOT USED
;	EDI = lParam from Windows message NOT USED
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYDoAltENTER:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bts	[StatusFlags],fSwitchBackBit	; Doing switch back
	call	FlushMessage			; Get possible backed up msges
	bt	[StatusFlags],fWindowedBit	; Full screen VM
	jnc	short AltEntFS			; Yes
	call	ReturnKeyBrdFORCE		; Focus to VM1
	call	TTYDisplayMode			; Make it DISPLAY mode
AltEntDn:
	btr	[StatusFlags],fSwitchBackBit	; Done
	call	AssignKeyBrd			; recover focus if approp
	jmp	Okay				; Yield to Windows

AltEntFS:
	bts	[StatusFlags],fWndSwtchBit
	jmp	short ToWndow

;**
;
; TTYDoAltSPACE - Process ALT-SPACE HOT KEY
;
;	This is WM_USER+8 message
;
; ENTRY:
;	SS = DS = Data of app being ALT-SPACED
;	CX = wParam from Windows message NOT USED
;	EDI = lParam from Windows message NOT USED
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYDoAltSPACE:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bts	[StatusFlags],fSwitchBackBit	; Doing switch back
	bt	[StatusFlags],fWindowedBit	; Full screen VM
	jnc	short AltSpcFS			; Yes
	call	ReturnKeyBrdFORCE		; Focus to VM1
	cCall	BringWindowToTop,<[hTTYWnd]>
	jmp	short SimulAltSpc

AltSpcFS:
	bts	[StatusFlags],fMaxWndSwtchBit
ToWndow:
	call	ReturnKeyBrdFORCE		; Focus to VM1
	cCall	BringWindowToTop,<[hTTYWnd]>
	bt	[StatusFlags],fMaxWndSwtchBit
	pushf					; Save bit setting
	call	TTYWindowMode
	popf
	jnc	short AltSpcDn
SimulAltSpc:
	bts	[StatusFlags2],fDoingAltSpaceBit
	cCall	SendMessage,<[hTTYWnd],WM_CANCELMODE,0,0,0>
    ;
    ; This flushmessage may cause us to do some messaging or dialoging. In
    ;	this case we want to forget about the ALT-SPACE.
    ;
    ; Also it is possible to loose the activation, so we need to check that
    ; too. We have just done a BringWindowToTop so we had better be the active
    ; window AND we MUST be the active window before the WM_SYSCOMMAND to
    ; TTYDefault or Mr. USER is likely to get quite confused!
    ;
	call	FlushMessage			; Clean out my message queue
	bt	[StatusFlags2],fDoingAltSpaceBit; Did this get canned?
	jnc	short AltSpcDn			; Yes, forget about it.
	bt	[StatusFlags],fActiveBit	; Lost activation?
	jnc	short AltSpcDnClr		; Yes, forget about it and reset.
	mov	eax,WOAHACK_CHECKALTKEYSTATE
	cCall	WinOldAppHackoMatic,<eax>
	mov	si,[hTTYWnd]
	mov	ax,WM_SYSCOMMAND
	mov	cx,SC_KEYMENU
	mov	edi,20h
	call	TTYDefault			; Pull down sys menu
AltSpcDnClr:
	btr	[StatusFlags2],fDoingAltSpaceBit
AltSpcDn:
	call	FlushMessage			; Clean out my message queue
	btr	[StatusFlags],fSwitchBackBit	; Done
	call	AssignKeyBrd			; recover focus if approp
	jmp	Okay				; Yield to Windows


;**
;
; ClearScroll - Clear scroll mode of app
;
;
; ENTRY:
;	DS = SS = DATA of APP
; EXIT:
;	None
; USES:
;	ALL but DS,SS,BP
;
ClearScroll:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	btr	[StatusFlags],fScrollBit
	jnc	short CSOK
	mov	ax,cmScroll
	call	ResetWinText			; Remove caption diddle
    ;
    ; Resume app if no selection
    ;
	cmp	byte ptr [Anchor],-1		; selection going?
	jnz	short CSRstt			; Yes, no resume
	call	TTYResume			; Calls SetPhysState
	jmp	short CSOK

CSRstt:
	call	SetPhysState
CSOK:
	call	AssignKeyBrd			; may be time for me to get keyboard
	ret


;**
;
; TTYTimer - Timer message for flash window
;
; ENTRY:
;	SS = DS = Data of app Wake Up is for
;	CX = wParam from Windows message
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYTimer:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fFlashWndBit
	jnc	Okay
	inc	[FlashToggle]
	and	[FlashToggle],0001h
	cCall	FlashWindow,<[hTTYWnd],[FlashToggle]>
	jmp	Okay

;**
;
; TTYNop - Do nothing message
;
;	This is the WM_USER+9 message, it does nothing. It is used
;	to "wake us up" out of the getmessage loop that is part of
;	fFlashWnd
;
; ENTRY:
;	SS = DS = Data of app Wake Up is for
;	CX = wParam from Windows message
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYNop:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	jmp	Okay

;**
;
; TTYChkFocus -
;
;	This is the WM_USER+32 message, it checks on focus.
;	It is part of CONTENTION resolution. It handles a sort of NULL
;	Contention case where the FOCUS is temporarily taken away from
;	a Windowed VM and needs to get restored to it.
;
; ENTRY:
;	SS = DS = Data of app to Check Focus of
;	CX = wParam from Windows message (not used)
;	EDI = lParam from Windows message (not used)
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYChkFocus:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	bt	[StatusFlags],fWindowedBit	; Full screen VM?
	jnc	OkayResp			; Yes, NOP
	cmp	[fIcon],SIZEICONIC		; ICONIC?
	je	OkayResp			; Yes NOP?
	cmp	[fIcon],SIZEPHYSWAKEUP		; Are we ICONIC (alternate)?
	je	OkayResp			; Yes NOP?
	call	AssignKeyBrd			; may be time for me to get keyboard
	jmp	OkayResp

;**
;
; FindDialogChild - Find the window handle of my child dialog or message box
;
; ENTRY:
;	SS = DS = Data of app Wake Up is for
; EXIT:
;	AX = Window handle of child
; USES:
;	'C' standard
;
FindDialogChild:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	si
	push	di
	cCall	GetDesktopWindow
	or	ax,ax
	jz	short RetThisWnd
	cCall	GetWindow,<ax,GW_CHILD>
	or	ax,ax
	jz	short RetThisWnd
FDCLoop:
	mov	si,ax
	cCall	GetWindow,<si,GW_OWNER>
	cmp	ax,[hTTYWnd]
	jz	short CheckEnabled
	or	ax,ax
	jz	short SkipWindow
ChkOwnLp:
	cCall	GetWindow,<ax,GW_OWNER>
	cmp	ax,[hTTYWnd]
	jz	short CheckEnabled
	or	ax,ax
	jnz	short ChkOwnLp
CheckEnabled:
	cCall	IsWindowEnabled,<si>
	jz	short SkipWindow
RetWnd:
	mov	ax,si
	jmp	short FDCDone

SkipWindow:
	cCall	GetWindow,<si,GW_HWNDNEXT>
	or	ax,ax
	jnz	short FDCLoop
RetThisWnd:
	mov	ax,[hTTYWnd]
FDCDone:
	pop	di
	pop	si
	ret

sEnd	code
	end
