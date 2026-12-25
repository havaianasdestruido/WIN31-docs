;-------------------------------------------------------------------------
;
; MODULE TTYMSG.ASM - Handlers for windows messages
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
	NOWH		= 1
	NOMETAFILE	= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc
	include wshelloc.inc
	include vmda.inc
	include spsize.inc
	include pifoff.inc
	include grabpnt.inc
	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA
createSeg _INIT,INIT,BYTE,PUBLIC,CODE

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	BeginPaint
externFP	EndPaint
externFP	SelectObject
externFP	GetScrollPos
externFP	DefWindowProc
externFP	GetWindowText
externFP	SetWindowText
externFP	PostQuitMessage
externFP	GetClientRect
externFP	PatBlt
externFP	SetBkMode
externFP	TextOut
externFP	FrameRect
externFP	AnsiUpper
externFP	SetScrollRange
externFP	SetScrollPos
externFP	ScrollWindow
externFP	UpdateWindow
externFP	ShowCaret
externFP	DestroyCaret
externFP	ShowWindow
externFP	LoadString
externFP	HideCaret
externFP	ReleaseDC
externFP	GetSystemMetrics
externFP	SetWindowPos
externFP	GetWindowRect
externFP	PostMessage
externFP	GetDesktopWindow
externFP	GetWindow
externFP	SendMessage
externFP	Yield
externFP	DrawIcon
externFP	GetWindowTask

;-----------------------------------------------
;
; External Grabber Procedures
;
externFP	PaintScreen
externFP	SetPaintFnt
externFP	CursorOn
externFP	CursorOff
externFP	GetDisplayUpd
externFP	GrbUnlockApp

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	ClearSelection
externNP	TTYPaste
externNP	MyDestroyWindow
externNP	SetScrollText
externNP	GetSelection
externNP	TTYSelect1
externNP	ShowMessage2
externNP	ShowMessageRet
externNP	CreateMCaret
externNP	DisplayMCaret
externNP	ReturnKeyBrd
externNP	ReturnKeyBrdFORCE
externNP	SetPhysState
externNP	ScreenDlg
externNP	PaintDlg
externNP	CrashDlg
externNP	ControlDlg
externNP	TTYDisplayMode
externNP	TTYPhysicalMode
externNP	TTYWindowModeTerm
externNP	ProcControlChange
externNP	MyGetDC
externNP	ShowError
externNP	ShowErrorExtended
externNP	TTYDisplayUpDY
externNP	AssignKeyBrd
externNP	ResetWinText
externNP	TTYsizeWakeUp
externNP	FlushMessage
externNP	GetVMState
externNP	MapWindowsHotKey
externNP	MapPIFHotKey
externNP	TrackCursor

externFP	FontDlgShow
externFP	FontDlgCleanup
externFP        ComputeINIMax

ifdef	DBCS_IME
externNP	EnableIME
endif

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externW 	hInst			; Instance handle
externD 	StatusFlags		; Status flags
externD 	StatusFlags2		; More status flags
externW 	fIcon			; ICONic flag
externW 	VisiCol 		; Display X origin in 80X25 screen
externW 	VisiRow 		; Display Y origin in 80X25 screen
externW 	hTTYWnd 		; Window handle of app
externW 	XMaxCol 		; Max col of screen
externW 	YMaxLine		; Max line of screen
externW 	hndDC			; DC handle
externB 	OutBuf			; Buffer
externW 	hbrWhite		; Brushes
externW 	hbrBlack
externB 	lpPS			; Paint structure

externW 	GLeft			; Graphics paint rect
externW 	GTop
externW 	GRight
externW 	GBottom

externW 	HPSpos			; Scroll bar posits
externW 	VPSpos
externW 	hFont			; Font handle
externW 	CharHeight		; Pix height of lines
externW 	CharWidth		; Pix width of chars

externW 	TLeft			; Text paint rect
externW 	TTop
externW 	TRight
externW 	TBottom
externW 	XLeft			; Paint rect org
externW 	YTop

externW 	PCharHeight		; Paint font parms
externW 	PCharWidth
externW 	CharHeight		; Default font parms
externW 	CharWidth
externD 	ThisVM			; VM id of this guy
externW 	WinHeight		; Window height
externW 	WinWidth		; Window width
externW 	ScrHeight		; Screen height
externW 	ScrWidth		; Screen width
externW 	FullScrHeight		; Full Screen height
externW 	FullScrWidth		; Full Screen width
externB 	pifTitle		; Title of program
externD 	pifW386Flags		; even more flags
externD 	ShellCallAddr		; Address to call shell at
externW 	TitleAdjust		; Indicates title slide for maximized
externW 	TitleHigt		; Height of title bar
externW 	MaxWndHigt		; Height of Maximized window (WindowRect)
externW 	MaxWndWid		; Width of Maximized window (WindowRect)
externW 	VScrollWid		; Width of verticle scroll bar
externW 	HScrollHigt		; Hight of horizontal scroll bar
externB 	CRVMdata		; Create VM data block
externW 	Anchor			; Flag used in selection logic
externW 	MyIcon			; Handle to my icon
externB 	ExitCode		; Exit code
externB		gMode			; graphics mode?
externW 	FlashToggle		; Flag for flash window stuff

sEnd		data

sBegin	cdata

externB 	PhysVMTable		; Table of VMs
externB 	PhysVMTableEnd		; End of table
externW 	HwndHKMaster		; Window handle of the "hot key master"
externB 	WndHotKeyBuf		; Hot key def buffer

sEnd	cdata

sBegin	code
	assumes cs,code

	public	TTYEnable
	public	TTYPaint
	public	TTYCopy
	public	OkayC
	public	Okay
	public	TTYCommand
	public	TTYdefault
	public	TTYClose
	public	TTYSetFocus
	public	TTYKillFocus
	public	TTYShowTerminate
	public	TTYCrash
	public	DoScrollCommand
	public	TTYVScroll
	public	TTYHScroll
	public	ScrollShare
	public	SetRange
	public	TTYquery
	public	TTYEndSession
	public	TTYOpen
	public	PrepPnt
	public	TTYControl
	public	TTYGetMinMax
	public	CheckMaxSizeAdjust
	public	ComputeMax
	public	RespondMsgComplete
	public	TTYMenuMode
	public	TTYClearMenuMode
	public	TTYExitMoveSize
	public	TTYEnterMoveSize
	public	CheckDestroy
	public	TTYRefreshHotKeys
	public	TTYOtherWndCrtDest
	public	TTYSetHotKey
	public	TTYQueryDrag
	public	TTYEraseBknd
        public  TTYQueryClose

;**
;
; TTYMenuMode - App going into menu state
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
;	ALL but DS,SS,BP
;
TTYMenuMode:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bts	[StatusFlags2],fInMenuMdBit
	call	ReturnKeyBrd
	jmp	Okay


;**
;
; TTYClearMenuMode - App going out of menu state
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
;	ALL but DS,SS,BP
;
TTYClearMenuMode:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	btr	[StatusFlags2],fInMenuMdBit
	bt	[StatusFlags],fFlashWndBit
	jnc	short NotWndFlsh
    ;
    ; We PARK in a GetMessage loop as part of the fFlashWnd processing.
    ;	Changes in activation (which is what we're waiting for) are done
    ;	mostly with SendMessage. To prevent us from getting "stuck" in
    ;	the GetMessage loop we send ourselves this bogus "do nothing message"
    ;	to make sure we get poped out of the GetMessage loop.
    ;
	push	ax
	push	dx
	cCall	PostMessage,<si,WM_USER+9,0,0,0>
	pop	dx
	pop	ax
	jmp	short EndMenDone

NotWndFlsh:
	call	AssignKeybrd
EndMenDone:
	call	CheckDestroy
	jmp	Okay


;**
;
; CheckMaxSizeAdjust - Adjust window size if appropriate
;
; ENTRY:
;	DS = Data of app
; EXIT:
;	AX == 0  if no size adjustment made (did not call SetWindowPos)
;	AX == -1 if size adjustment made (called SetWindowPos)
; USES:
;	ALL but DS,SS,BP
;
CheckMaxSizeAdjust:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	call	ComputeMax
	mov	di,ax		; SI is max height, DI MAX width
	mov	ax,0		; DO NOT XOR, set no SetWindowPos call
	jz	CMSDone
	bts	[StatusFlags],fCompMaxBit
	jc	CMSDone 	; Ignore re-entrant call, AX == 0 (no SWP call)
	sub	sp,SIZE RECT
	mov	bx,sp
	regptr	lprect,ss,bx
	push	bx
	cCall	GetWindowRect,<[hTTYWnd],lprect>
	pop	bx
	mov	cx,[bx.rcRight]
	sub	cx,[bx.rcLeft]	; CX is current width
	mov	dx,[bx.rcBottom]
	sub	dx,[bx.rcTop]	; DX is current height
	add	sp,SIZE RECT
	xor	ax,ax		; Set no change
	cmp	[fIcon],SIZEFULLSCREEN ; Maximized?
	jnz	short SizeDownW ; No
	sub	di,[VScrollWid] ; Remove Scroll bar adjust from max size
	sub	si,[HScrollHigt]
	cmp	cx,di
	jae	short SizeDownW ; Need to size down or stay same
	cmp	cx,[MaxWndWid]	; Already at MAX?
	jae	short WidOk	; Yes, no change
	inc	ax		; Flag change
	mov	cx,di		; Assume MAX is OK
	cmp	di,[MaxWndWid]	; Assumption correct?
	jbe	short WidOk	; Yes, CX is new width
	mov	cx,[MaxWndWid]
	jmp	short WidOk	; CX is new width

SizeDownW:
	cmp	cx,di
	jbe	short WidOk
	mov	cx,di		; Limit Width
	inc	ax		; Set change
WidOk:
	cmp	[fIcon],SIZEFULLSCREEN ; Maximized?
	jnz	SizeDownH	; No
	cmp	dx,si
	jae	SizeDownHChk	; Need to size down or stay same
	mov	bx,[MaxWndHigt]
	cmp	[TitleAdjust],0 ; Already at title slide?
	jnz	short AtSlide	; Yes
    ;
    ; See if title slide will let us fit
    ;
	cmp	bx,si		; Do we fit un-slid?
	jae	short NoSlide	; Yes, don't slide
	push	ax
	push	dx
	push	cx
	mov	ax,[Titlehigt]
	shl	ax,1
	xor	dx,dx
	mov	cx,3
	div	cx
	pop	cx
	pop	dx
	add	ax,bx
	cmp	ax,si		; Would we fit slid?
        pop     ax
	jb	short NoSlide	; No, don't slide
	mov	dx,si
	push	cx
	push	dx
	mov	ax,[Titlehigt]
	shl	ax,1
	xor	dx,dx
	mov	cx,3
	div	cx
	mov	[TitleAdjust],ax
	sub	sp,SIZE RECT
	mov	bx,sp
	regptr	lprect,ss,bx
	cCall	GetWindowRect,<[hTTYWnd],lprect>
	mov	bx,sp
	mov	ax,[bx.rcLeft]
	mov	bx,[bx.rcTop]
	sub	bx,[TitleAdjust]
	add	sp,SIZE RECT
	pop	dx
	pop	cx
	mov	si,SWP_NOACTIVATE + SWP_NOZORDER
	cCall	SetWindowPos,<[hTTYWnd],0,ax,bx,cx,dx,si>
	mov	ax,0FFFFh	; Flag SetWindowPos call
	jmp	CMSDoneClr

AtSlide:
	add	bx,[TitleAdjust]
NoSlide:
	cmp	dx,bx		; Already at MAX?
	jae	short HgtOk	; Yes, no change
	inc	ax		; Flag change
	mov	dx,si		; Assume MAX is OK
	cmp	si,bx		; Assumption correct?
	jbe	short HgtOk	; Yes, DX is new height
	mov	dx,bx
	jmp	short HgtOk	; DX is new height

SizeDownHChk:
	cmp	[TitleAdjust],0 ; Need to worry?
	jz	short SizeDownH ; No
    ;
    ; Can we undo the title slide and still fit?
    ;
	mov	bx,dx
	sub	bx,[TitleAdjust]
	cmp	bx,si
	jb	short SizeDownH ; Undoing the title slide won't let us fit
    ;
    ; Undo the title slide
    ;
	mov	dx,si		; Limit height
	push	cx
	push	dx
	sub	sp,SIZE RECT
	mov	bx,sp
	regptr	lprect,ss,bx
	cCall	GetWindowRect,<[hTTYWnd],lprect>
	mov	bx,sp
	mov	ax,[bx.rcLeft]
	mov	bx,[bx.rcTop]
	add	bx,[TitleAdjust]
	add	sp,SIZE RECT
	pop	dx
	pop	cx
	mov	[TitleAdjust],0
	mov	si,SWP_NOACTIVATE + SWP_NOZORDER
	cCall	SetWindowPos,<[hTTYWnd],0,ax,bx,cx,dx,si>
	mov	ax,0FFFFh	; Flag SetWindowPos call
	jmp	short CMSDoneClr

SizeDownH:
	cmp	dx,si
	jbe	short HgtOk
	mov	dx,si		; Limit height
	inc	ax		; Set change
HgtOk:
	cmp	[fIcon],SIZEFULLSCREEN ; Maximized?
	jz	short NoHgtAdj	; Yes, already adjusted sizes above
    ;
    ; The size of the window we have selected may be too big by the scroll
    ;	bar parameters. We check for this case here and adjust the size if
    ;	needed.
    ;
	sub	di,[VScrollWid] ; Remove Scroll bar adjust from max size
	sub	si,[HScrollHigt]
NoHgtAdj:
	cmp	cx,di
	jb	short NoReSize
	cmp	dx,si
	jb	short NoReSize
	ja	short DoReSize
	cmp	cx,di
	je	short NoReSize	; Both are =
DoReSize:
	xor	ax,ax
	mov	bx,SWP_NOACTIVATE + SWP_NOMOVE + SWP_NOZORDER
	cCall	SetWindowPos,<[hTTYWnd],ax,ax,ax,di,si,bx>
	mov	ax,0FFFFh	; Flag SetWindowPos call
	jmp	short CMSDoneClr

NoReSize:
	or	ax,ax		; Any change to size?
	jz	short CMSDoneClr ; No, AX == 0, no SWP call
	xor	ax,ax
	mov	bx,SWP_NOACTIVATE + SWP_NOMOVE + SWP_NOZORDER
	cCall	SetWindowPos,<[hTTYWnd],ax,ax,ax,cx,dx,bx>
	mov	ax,0FFFFh	; Flag SetWindowPos call
CMSDoneClr:
	btr	[StatusFlags],fCompMaxBit
CMSDone:
	ret

;**
;
; ComputeMax - Compute max window limits
;
; ENTRY:
;	DS = Data of app
; EXIT:
;	Zero Set
;	    Answer UNKNOWN..... AX SI are random values
;	Zero ReSet
;	    AX is MAX window width
;	    SI is MAX window height
; USES:
;	ALL but ES,DI,DS,SS,BP
;
ComputeMax:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ax,[FullScrHeight]
	or	ax,[FullScrWidth]
	jz	short CMDone
	push	es
	push	di
	cCall	GetSystemMetrics,<SM_CYCAPTION>
	mov	si,ax
	cCall	GetSystemMetrics,<SM_CYFRAME>
	shl	ax,1			; Times 2
	add	si,ax
	add	si,[HScrollHigt]
	add	si,[FullScrHeight]
	cCall	GetSystemMetrics,<SM_CXFRAME>
	shl	ax,1			; Times 2
	add	ax,[VScrollWid]
	add	ax,[FullScrWidth]
	pop	di
	pop	es
CMDone:
	ret


;**
;
; TTYGetMinMax - Handler for WM_GETMINAMXINFO
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;
; USES:
;	ALL but DS,SS,BP
;
TTYGetMinMax:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

	mov	eax,edi 			; Convert lParam back to pointer
	shr	eax,16
	mov	es,ax
	movzx	edi,di
	call	ComputeMax

        ;** In case ComputeMax failed because we haven't called the grabber
        ;**     yet, we try to get the information from the INI stuff.
        ;**     This routine handles the message
	jnz	short MaxComputed
        push    es                              ;Array of points
        push    di
        call    ComputeINIMax                   ;Responds to message
        jmp     Okay

MaxComputed:
	mov	bx,es:[di.((SIZE POINT)*1).ptY]
	cmp	[TitleAdjust],0
	jz	short NoSlideAdjust
	mov	cx,[TitleAdjust]
	sub	es:[di.((SIZE POINT)*2).ptY],cx
	sub	ax,[VScrollWid]
	sub	si,[HScrollHigt]
	jmp	short FinSlideAdjust

NoSlideAdjust:
	cmp	si,bx
	jae	short NoHgtChng
FinSlideAdjust:
	mov	es:[di.((SIZE POINT)*1).ptY],si ; Reset MAX window height
	mov	es:[di.((SIZE POINT)*4).ptY],si ; Reset MAX window TRACK height
NoHgtChng:
	cmp	ax,es:[di.((SIZE POINT)*1).ptX]
	jae	Okay
	mov	es:[di.((SIZE POINT)*1).ptX],ax ; Reset MAX window width
	mov	es:[di.((SIZE POINT)*4).ptX],ax ; Reset MAX window TRACK width
	cmp	si,bx
	jae	Okay

    ;
    ; Have resized vert and Horz MAX down, do not move window on screen
    ;	if it will fit
    ;
	sub	sp,SIZE RECT
	mov	si,sp
	regptr	lprect,ss,si
	push	es
	push	di
	cCall	GetWindowRect,<[hTTYWnd],lprect>
	pop	di
	pop	es
	push	es
	push	di
	mov	ax,[si.rcLeft]
	add	ax,es:[di.((SIZE POINT)*1).ptX] ; X coord of lower right of
						;   MAXED window if left at
						;   current position
	mov	[si.rcRight],ax
	mov	ax,[si.rcTop]
	add	ax,es:[di.((SIZE POINT)*1).ptY] ; Y coord of lower right of
						;   MAXED window if left at
						;   current position
	mov	[si.rcBottom],ax
	cCall	GetSystemMetrics,<SM_CYSCREEN>
	mov	di,ax				; Save height in DI
	cCall	GetSystemMetrics,<SM_CXSCREEN>
	mov	dx,di				; AX is screen width, DX is
						;   screen height
	pop	di
	pop	es
	cmp	ax,[si.rcRight] 		; Would max window go off
						;  screen if left at current
						;  position?
	jb	short OkayFixSP 		; Yes, don't reset default
	cmp	dx,[si.rcBottom]		; Would max window go off
						;  screen if left at current
						;  position?
	jb	short OkayFixSP 		; Yes, don't reset default
	mov	ax,[si.rcLeft]
	mov	es:[di.((SIZE POINT)*2).ptX],ax ; Reset MAXIMIZED position
	mov	ax,[si.rcTop]
	mov	es:[di.((SIZE POINT)*2).ptY],ax ; Reset MAXIMIZED position
OkayFixSP:
	add	sp,SIZE RECT
	jmp	okay


;**
;
; TTYEnable - Handler for enable message
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	AL = TRUE
; USES:
;	AL
;
TTYEnable:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	al,TRUE 	; just return TRUE
	ret

;**
;
; TTYEraseBknd - Handler for erase background in flashwindow case
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message which is an hDC for painting
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	DX = AX = 0 or to TTYDefault
; USES:
;	C standard
;
TTYEraseBknd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fFlashWndBit	; Flash windowing?
	jnc	TTYDefault			; No, default handling
	cmp	[fIcon],SIZEICONIC		; ICONIC?
	jne	TTYDefault			; No, default handling
	cmp	[FlashToggle],0 		; Last flash OFF?
	je	TTYDefault			; Yes, default handling
	mov	si,[hTTYWnd]
;;;;
;;;; Use wParam passed in, hDC for painting
;;;;
	xor	edi,edi
	mov	ax,WM_ICONERASEBKGND
	call	TTYDefault
	jmp	Okay

;**
;
; TTYPaint - Paint an old app screen
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Window or ICON painted
;	DX = AX = 0
; USES:
;	C standard
;
TTYPaint:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Get a DC for Painting
    ;
	mov	di,dataOffset lpPS
	regptr	dsdi,ds,di
	cCall	BeginPaint,<si,dsdi>
	mov	cx,si
	mov	[hndDC],ax
	mov	si,ax
	or	ax,ax
	jz	PaintBad
    ;
    ; If ICONIC, paint as ICON
    ; If full screen open, paint as ICON
    ;
	lea	bx,[di.PSrcPaint]	; Point to paint rect
	mov	ax,[fIcon]
    ;
    ; NOTE ABOUT THIS FOLLOWING CODE.
    ;	When a Phys app gets the TTYOPEN message, we sent a WM_USER+2 message
    ;	which causes the TTYSize code to set fIcon to a value with the high
    ;	bit set, or more importantly, a value which is NOT SIZEICONIC.
    ;	This triggers the app to wake up and lets it run. We just want to paint
    ;	such an app as an ICON.
    ;
	or	ax,ax			; bogus open for Full Screen apps?
	js	picon			; Yes, paint as ICON
	cmp	ax,SIZEICONIC		; ICONIC?
	jz	picon			; Yes
    ;
    ;  Paint a non-Iconic Window app
    ;
pnt0:
	bt	[StatusFlags],DestroyedBit ; Can't paint if it's destroyed
	jc	NulPnt
	bt	[StatusFlags],CreatedBit ; Can't paint if it's not created yet
	jnc	NulPnt
	push	bx
	push	cx
    ;
    ; If there are display updates outstanding, we will change this paint
    ;	to the whole client area to prevent screen sync problems
    ; Get mod state from grabber
    ;
	btr	[StatusFlags2],fChangedFontBit	; t & r font changed flag.
	jc	FixPnt			; Yes, change paint
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	GetDisplayUpd,<pPntStruc,-1,0,0>
	test	ax,fDisp_Ctlr + fDisp_VRAM + fDisp_Curs ; Any change?
	jnz	FixPnt			; Yes, change paint
	pop	cx
	pop	bx
	call	PrepPnt 		; Get ready
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	PaintScreen,<pPntStruc> ; Do it
	or	ax,ax			; Clears carry
	jnz	short pnt5
	stc				; Error
pnt5:
	pushf				; Save error in carry
	jnc	short pnt5b
    ;
    ; The paint failed, paint area with the black brush
    ;
	cCall	SelectObject,<[lpPS.PShdc],[hbrBlack]>	; Select the Black brush
	lea	di,[lpPS.PSrcPaint]	; Point to paint rect
	mov	ax,[di.rcRight]
	sub	ax,[di.rcLeft]
	mov	dx,[di.rcBottom]
	sub	dx,[di.rcTop]
	cCall	PatBlt,<[lpPS.PShdc],[di.rcLeft],[di.rcTop],ax,dx,PATCOPY_H,PATCOPY_L>
pnt5b:
	mov	di,dataOffset lpPS
	cCall	EndPaint,<hTTYWnd,dsdi> ; Free everything
Pnt6:
	call	DisplayMCaret		; Do mark caret if app
	popf				; Recover error
	jc	short PaintBad		; Had problem
	btr	[StatusFlags2],fBadPaintRepBit	; Succesful paint resets this
	bt	[StatusFlags],fWindowedBit  ; Full Screen?
	jnc	Okay			; Yes, done
	btr	[StatusFlags],fGrbProbBit ; Did something funny happen?
	jnc	Okay			; No
    ;
    ; The grabber cannot do this app in a Window
    ;
	bts	[StatusFlags2],fScreenSemBit
	jc	Okay
	btr	[StatusFlags2],fScreenSemBit
	call	ScreenDlg		; Tell user about it
	test	[StatusFlags],Terminate+Destroyed ; App finished?
	jnz	TTYClose		; Yes, zap it
	jmp	TTYDisplayMode		; Make it DISPLAY mode

PaintBadUnlock:
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	GrbUnlockApp,<pPntStruc>
PaintBad:
    ;
    ; If we come here due to BeginPaint failing, or we are already doing this
    ;	dialog from TTYDisplayUPDY we must protect ourselves
    ;	from re-entrancy because the update region is still outstanding. In
    ;	other cases this check doesn't hurt.
    ;
	bts	[StatusFlags],fBadPaintSemBit
	jc	Okay			; Already doing this, don't re-enter
	bts	[StatusFlags2],fBadPaintRepBit
	jc	short OkayRst		; Already done this once, don't again
	call	PaintDlg		; Tell user about it
OkayRst:
	btr	[StatusFlags],fBadPaintSemBit
	jmp	Okay
FixPnt:
	push	ax
	mov	ax,dataOffset lpPS
	regptr	dsax,ds,ax
	cCall	EndPaint,<hTTYWnd,dsax> 	; Free everything
	pop	ax
	test	ax,fDisp_Ctlr + fDisp_Curs
	jz	short ContrlValid
	btr	[StatusFlags],fVValidBit	; Indicate controller state not valid
	bt	ax,fDisp_CtlrBit		; Controller state change?
	jnc	short ContrlValid		; No
	call	ProcControlChange		; Process controller change
ContrlValid:
	lea	ax,[lpPS.PSrcPaint]		; Point to paint rect
	cCall	GetClientRect,<hTTYWnd,dsax>
	call	MyGetDC
	mov	[lpPS.PShdc],di
	mov	si,di
	pop	cx
	pop	bx
	or	si,si
	jz	PaintBadUnlock
	push	di
	call	PrepPnt 		; Get ready
	cCall	HideCaret,<hTTYWnd>
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	PaintScreen,<pPntStruc> ; Do it
	pop	di
	or	ax,ax			; Clears carry
	jnz	short pnt22
	cCall	SelectObject,<di,[hbrBlack]>	  ; Select the Black brush
	lea	si,[lpPS.PSrcPaint]
	mov	ax,[si.rcRight]
	sub	ax,[si.rcLeft]
	mov	dx,[si.rcBottom]
	sub	dx,[si.rcTop]
	cCall	PatBlt,<di,[si.rcLeft],[si.rcTop],ax,dx,PATCOPY_H,PATCOPY_L>
	stc				; Error
pnt22:
	pushf				; Save error in carry
	cCall	ShowCaret,<hTTYWnd>
	cCall	ReleaseDC,<hTTYWnd,di>
	jmp	Pnt6

picon:
	mov	si,[hTTYWnd]
	mov	cx,[hndDC]
	xor	edi,edi
	mov	ax,WM_ICONERASEBKGND
	call	TTYDefault

	cCall	DrawIcon,<[hndDC],0,0,[MyIcon]>

	clc
	jmp	pnt5			; Release DC and done

    ;
    ; Paint the client area with the black brush
    ;
NulPnt:
	cCall	SelectObject,<si,[hbrBlack]>	  ; Select the Black brush
	lea	di,[lpPS.PSrcPaint]
	mov	ax,[di.rcRight]
	sub	ax,[di.rcLeft]
	mov	dx,[di.rcBottom]
	sub	dx,[di.rcTop]
	cCall	PatBlt,<si,[di.rcLeft],[di.rcTop],ax,dx,PATCOPY_H,PATCOPY_L>
	clc
	jmp	pnt5


;**
;
; PrepPnt - Prepare paint structure for painting
;
; ENTRY:
;	DS = Data
;	DS:BX -> Paint rectangle to render
;	CX = Window handle of window
;	SI = hDC paint is being done in
; EXIT:
;	Paint structure parms set up for paint
; USES:
;	ALL but BX,DS,BP
;
PrepPnt:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	bx
	push	cx
    ;
    ; Select in OEM font
    ;
	cCall	SelectObject,<si,hFont>
	pop	si
    ;
    ; Get the scroll positions
    ;
	cCall	GetScrollPos,<si,SB_HORZ>
	mov	[HPSpos],ax
	cCall	GetScrollPos,<si,SB_VERT>
	mov	[VPSpos],ax
    ;
    ; Call the grabber to set painting parametrs
    ;
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	mov	cx,dataOffset FullScrHeight
	mov	ax,dataOffset FullScrWidth
	regptr	pFullWid,ds,ax
	regptr	pFullHeight,ds,cx
	cCall	SetPaintFnt,<pPntStruc,pFullWid,pFullHeight>
	mov	[XMaxCol],ax
	mov	[YMaxLine],dx
	mov	bx,[pCharWidth]
	mov	[gMode],bl			; reset graphics mode...
	pop	bx

    ;
    ; Set status flag to say that we've got info from grabber/VDD now...
    ;
	bts	[StatusFlags2],fHasCalledGrbBit

    ;
    ; Figure Left Col of repaint
    ;
	mov	ax,[bx+rcLeft]
	mov	si,[VisiCol]
	mov	di,[PCharWidth]
	add	ax,si
	mov	[GLeft],ax
	mov	dx,[bx+rcRight]
	add	dx,si
	mov	[GRight],dx
	or	di,di			; Text mode?
	jz	short NtTxt1		; No, skip, do reset
	cwd
	idiv	di
	mov	[TLeft],ax		; first column of repaint
	mul	di
	sub	ax,si
	mov	[XLeft],ax		; bit position on screen
	jmp	short NtTxt10

NtTxt1:
    ;
    ; PCharWidth is 0. But the Horiz. Scroll code all depends on this value.
    ;	We need to set it to some "reasonable" value for Graphics mode scrolling
    ;	The width of the default font seems reasonable.
    ;
	mov	ax,[CharWidth]
	mov	[PCharWidth],ax
NtTxt10:
    ;
    ; Figure Top Row of repaint
    ;
	mov	ax,[bx+rcTop]
	mov	si,[VisiRow]
	mov	cx,[PCharHeight]
	add	ax,si
	mov	[GTop],ax
	mov	dx,[bx+rcBottom]
	add	dx,si
	mov	[GBottom],dx
	jcxz	short NtTxt2		; If not text, skip, do reset
	cwd
	idiv	cx
	mov	[TTop],ax		; First line of repaint
	mul	cx
	sub	ax,si
	mov	[YTop],ax		; Bit position on screen
    ;
    ; Figure Bottom Row of repaint
    ;
	sub	ax,[bx+rcBottom]
	neg	ax
	add	ax,cx
	dec	ax
	cwd
	idiv	cx
;;;;	    mov     cx,[YMaxLine]
;;;;	    sub     cx,[TTop]
;;;;	    cmp     ax,cx
;;;;	    jle     short pnt1
;;;;	    mov     ax,cx
pnt1:	add	ax,[TTop]
	mov	[TBottom],ax
    ;
    ; Figure Right Col of repaint
    ;
	mov	ax,[bx+rcRight]
	sub	ax,[XLeft]
	add	ax,di			; add in character width
	dec	ax
	cwd
	idiv	di
;;;;	    mov     cx,[XMaxCol]
;;;;	    sub     cx,[TLeft]
;;;;	    cmp     ax,cx
;;;;	    jle     short pnt2
;;;;	    mov     ax,cx
pnt2:	add	ax,[TLeft]
	mov	[TRight],ax
	ret

NtTxt2:
    ;
    ; PCharHeight is 0. But the Vert. Scroll code all depends on this value.
    ;	We need to set it to some "reasonable" value for Graphics mode scrolling
    ;	The height of the default font seems reasonable.
    ;
	mov	ax,[CharHeight]
	mov	[PCharHeight],ax
	ret


;**
;
; TTYCopy - Perform Copy operation from system menu
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Any selection rendered into clipboard and cleared
;	DX = AX = 0
; USES:
;	C standard
;
TTYCopy:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; If I am Full Screen this is very odd as COPY doesn't apply to Full Screen
    ;	VMs, If I am Destroyed, or not Created I had better ignore this!!!
    ;
	bt	[StatusFlags],DestroyedBit
	jc	short OkayC		; Hmmm.... Destroyed!!!!
	bt	[StatusFlags],fWindowedBit
	jnc	short OkayC		; Hmmm.... full screen
	bt	[StatusFlags],CreatedBit
	jnc	short OkayC		; Hmmm.... Not created yet
	call	GetSelection		; Render selection into clipboard
	errn$	OkayC			; Fall into OkayC
;**
;
; OkayC - Return DWORD 0 and clear selection
;
; ENTRY:
;	DS = Data of app
; EXIT:
;	Any selection in app cleared
;	Zero set
;	DX = AX = 0
; USES:
;	AX,DX,FLAGS
;
OkayC:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; If I am Destroyed, or not Created I had better ignore this!!!
    ;
	bt	[StatusFlags],DestroyedBit
	jc	short Okay		; Hmmm.... Destroyed!!!!
	bt	[StatusFlags],CreatedBit
	jnc	short Okay		; Hmmm.... Not created yet!
	call	ClearSelection		; Clear the selection
	bt	[StatusFlags2],fOldMouseWayBit
	jc	SHORT Be30Mouse1
	bts	[StatusFlags2],fWinMouseBit
Be30Mouse1:
	call	AssignKeyBrd		; May be time for me to get keyboard
	errn$	Okay			; Fall into Okay
;**
;
; Okay - Return DWORD 0
;
; ENTRY:
;	None
; EXIT:
;	Zero set
;	Carry clear
;	DX = AX = 0
; USES:
;	AX,DX,FLAGS
;
Okay:
    assumes ds,nothing
    assumes ss,nothing
    assumes es,nothing
	xor	ax,ax
	cwd
	ret

;**
;
; TTYExitMoveSize - Cancel a move or size
;
;    This routine clears off a move or size and resets the focus
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	To TTYDefault
; USES:
;	None
;
TTYExitMoveSize:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	btr	[StatusFlags2],fDoingSizeMoveBit
	jnc	short TTYdefault
	call	AssignKeyBrd		; Maybe Time for me to get keyboard
	jmp	short TTYdefault

;**
;
; TTYEnterMoveSize - Start a move or size
;
;    This routine clears off a move or size and resets the focus
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	To TTYDefault
; USES:
;	None
;
TTYEnterMoveSize:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cmp	[fIcon],SIZEICONIC		; Are we ICONIC?
	jz	short TTYdefault		; Yes
	cmp	[fIcon],SIZEPHYSWAKEUP		; Are we ICONIC (alternate)?
	jz	short TTYdefault		; Yes
	bts	[StatusFlags2],fDoingSizeMoveBit
	call	ReturnKeyBrd
	jmp	short TTYdefault

;**
;
; TTYCommand - Handle command messages
;
;    All this routine does is dispatch to the approp handler for the
;	system menu commands we added.
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	DX = AX = 0
; USES:
;	C standard
;
TTYCommand:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cmp	cx,cmMark		; Mark?
	je	TTYselect1		; Yes
	cmp	cx,cmCopy		; Copy?
	je	TTYcopy 		; Yes
	cmp	cx,cmPaste		; Paste?
	je	TTYPaste		; Yes
	cmp	cx,cmScroll		; Scroll?
	je	SetScrollText		; Yes
	cmp	cx,cmFont		; Font Dialog
	je	short TTYFont		; yes
	cmp	cx,cmControl		; Control?
	jne	short TTYdefault	; No, do default
	errn$	TTYControl		; Fall into TTYControl

;**
;
; TTYControl - Handle Control command
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	DX = AX = 0
; USES:
;	C standard
;
TTYControl:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	call	ControlDlg
	jmp	Okay

;**
;
; TTYFont - handle change of fonts
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
;
; EXIT: 
;   From DefWindowProc
;
; USES:
;  C standard
;
TTYFont:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

	cCall	FontDlgShow
	jmp	Okay

;**
;
; TTYDefault - Handle message via DefWindowProc
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	From DefWindowProc
; USES:
;	C standard
;
TTYdefault:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cCall	DefWindowProc,<si,ax,cx,edi>
	ret

;**
;
; TTYQueryClose - Handle the WM_QUERYENDSESSION message
;
;    This routine handles the situation where WINDOWS tries to EXIT
;	with an old app running (in which case the EXIT is disallowed).
;	All it does is return an indicator of whether the app is terminated.
;
; ENTRY:
;	DS = Data of app to ask about
;	AX != 0
; EXIT:
;	DX:AX != 0
;		App is allowed to terminate
;		msgActive Dialog box may be displayed for confirm
;	DX:AX == 0
;		App is NOT allowed to terminate
;		msgActive Dialog box displayed
; USES:
;	ALL but DS,SS,BP
;
TTYQueryClose:
    assumes ds,data
    assumes es,nothing
    assumes ss,data

	call	TTYQuery			; Do the query box

        or      ax, ax                          ; Close OK?
        jz      TQC_Done                        ; No, just return

        push    dx
        push    ax
	cCall	FontDlgCleanup, <0>             ; Not an aborted run
        pop     ax
        pop     dx

TQC_Done:
        ret

;**
;
; TTYClose - Handle close from SYSTEM menu
;
;    App can be closed if and only if app is terminated
;
; NOTE: THIS IS CALLED INTERNALLY SO THE wParam AND lParam CANNOT BE USED!!!
;
; ENTRY:
;	DS = Data of app
; EXIT:
;	App closed if app terminated
;	    DX = AX = 0
;	else error posted via TTYQuery
; USES:
;	C standard
;
TTYClose:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],TerminateBit	; App finished?
	jc	short TTYC1			; Yes
	call	TTYQuery			; No, do querry stuff
	or	ax,ax				; Close OK?
	jz	Okay				; No
    ;
    ; Destroy the VM
    ;
TTYC1:
	cCall	FontDlgCleanup, <0>             ; Not an aborted run

	mov	ebx,[ThisVM]
	or	ebx,ebx 			; Is something wierd going on?
	jz	short SkipDest			; Yes, skip the call
	mov	edx,SHELL_Destroy_VM
	call	[ShellCallAddr]
	call	ReturnKeyBrd
SkipDest:
	bts	[StatusFlags],DestroyedBit
	call	SetPhysState			; Update phys bits
	xor	ax, ax			; MyDestroyWindow frees objects, so
	mov	es, ax			; make sure that es doesn't point to one
	call	MyDestroyWindow
	movzx	ax,[ExitCode]
	cCall	PostQuitMessage,<ax>		; Send ourselves the quit
	jmp	Okay

;**
;
; TTYSetFocus - Handler for message about getting the focus
;
;
; NOTE: Windows does NOT send this message to ICONIC apps. This means
;	it never sends it to Full Screen apps. This code relies on this fact.
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	fFocus set and cursor restored if app is not terminated
;	AX = DX = 0
; USES:
;	C standard
;
TTYSetFocus:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

ifdef	DBCS_IME
	push	ax
	xor	ax,ax
	call	EnableIME
	pop	ax
endif

	and	[StatusFlags2],NOT (fDoingSizeMove)
	btr	[StatusFlags],fJustCanKeyBit	    ; Focus change clears this
     ;
     ; Do not clear fSwitchBack here. Clearing it here messes up
     ;	ALT-SPACE and causes an extra SETFOCUS we don't want to the VM in
     ;	the middle of the ALT-SPACE processing before we pull the menu down.
     ;
     ;	This is not required, it is really just a safety valve
     ;
;;;;	    btr     [StatusFlags],fSwitchBackBit    ; Focus change clears these
	mov	ebx,[StatusFlags]	; Put in register as we have lots of tests
	test	ebx,Terminate+Destroyed ; App finished, or destroyed?
	jnz	short sf2		; Yes, Set TFocus
	bts	[StatusFlags],fFocusBit ; We have focus
	bt	ebx,fSelectBit		; Mark Cursor to do?????
	jc	short sf1		; Yes
	bt	ebx,CreatedBit		; Created?
	jnc	short SkipGrC		; No...Hmmm.... Skip grabber call.
    ;
    ; Tell grabber we want the cursor in here
    ;
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	CursorOn,<pPntStruc>	; Tell grabber to do cursor
SkipGrC:
	cCall	ShowCaret,<hTTYWnd>
	call	AssignKeyBrd		; Time for me to get keyboard
					; This calls SetPhysState
    ;
    ; It is possible I have the focus and I shouldn't, check up
    ;
CheckFoc:
	bt	[StatusFlags],fOwnKbdBit; Do I have VM focus?
	jnc	short SetSysFoc 	; No, but I have windows focus
    ;
    ; Must not be in select mode, not be terminated,
    ;	not be suspended, not be in scroll mode, not be destroyed,
    ;	not be dialoging, not be moving or sizing.
    ;	not be in the middle of Alt-SPACE or Alt-ENTER
    ;	not be waiting for back end of cancel key operation
    ;
	test	[StatusFlags2],fDoingSizeMove
	jnz	short GiveBack
	test	[StatusFlags],fSelect+Terminate+Suspended+fScroll+Destroyed+fDialog+fSwitchBack+fJustCanKey
	jnz	short GiveBack
	cmp	byte ptr [Anchor],-1	; Mouse Selection?
	je	Okay			; No, OK for me to have VM focus
GiveBack:
	call	ReturnKeyBrd		; Give focus back, I shouldn't have it.
	jmp	Okay

SetSysFoc:
	call	ReturnKeyBrdFORCE	; MAKE SURE SYS VM is focus VM
	jmp	Okay

sf1:
	mov	ax,-1			; real create
	call	CreateMCaret		; Turn the mark caret back on
	jmp	short CheckFoc

sf2:
	bts	[StatusFlags],TFocusBit ; We have focus
	jmp	short CheckFoc

;**
;
; TTYKillFocus - Handler for loosing the focus
;
; NOTE: Windows does NOT send this message to ICONIC apps. This means
;	it never sends it to Full Screen apps. This code relies on this fact.
;
;	The one exception to the above is when we have just converted an
;	open, Windowed VM to Full Screen via TTYTypeChange.
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	fFocus = 0
;	Cursor not displayed
;	DX = AX = 0
; USES:
;	C standard
;
TTYKillFocus:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
ifdef	DBCS_IME
	push	ax
	xor	ax,ax
	not	ax
	call	EnableIME
	pop	ax
endif
	and	[StatusFlags2],NOT (fDoingSizeMove)
	and	[StatusFlags],NOT (fJustCanKey+fSwitchBack) ; Focus change clears these
	bt	[StatusFlags],fWindowedBit  ; Strange Full screen convert case?
	jnc	short SkipFocChange	; Yes, skip focus reset
	call	ReturnKeyBrd		; Keyboard back to Windows
SkipFocChange:
	and	[StatusFlags],NOT(fFocus+TFocus) ; Don't have focus
	bt	[StatusFlags],DestroyedBit
	jc	Okay			; Hmmm.... Destroyed, done
	bt	[StatusFlags],CreatedBit
	jnc	Okay			; Hmmm.... Not created yet, done
	call	SetPhysState		; Update bits
	bt	[StatusFlags],TerminateBit ; App terminated?
	jc	Okay			; Yes, nothing to do
	bt	[StatusFlags],fSelectBit ; Mark Cursor to do?????
	jc	short kf1		; Yes
    ;
    ; Tell grabber cursor is gone
    ;
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	CursorOff,<pPntStruc>	; Tell grabber to undo cursor
	jmp	Okay

kf1:
	cCall	DestroyCaret		; Destroy the mark caret if present
	jmp	Okay


;**
;
; TTYCrash - Terminate app because it did something naughty
;
;	This is WM_USER+27 message
;
;    Like TTYShowTerminate except get CRASH dialog.
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from Windows message
;	EDI = lParam from Windows message
; EXIT:
;	Dialog with user
;	Sets display up for correct terminated state
;	    Releases focus if Window is still displayed
; USES:
;	ALL but DS,SS,BP
;
TTYCrash:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	call	CrashDlg		; Tell user
	call	GetVMState
	jmp	short TE1		; Works like terminate

;**
;
; TTYShowTerminate - Terminate app
;
;	This is WM_USER+24 message
;
;    This routine is the one that checks the fDestroy PIF bit to
;	see if app is to just go away when it terminates. It also
;	puts the () around the caption title if it is to hang around.
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from Windows message Error code (zero if none)
;	EDI = lParam from Windows message
; EXIT:
;	Sets display up for correct terminated state
;	    Releases focus if Window is still displayed
; USES:
;	ALL but DS,SS,BP
;
TTYShowTerminate:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi				; Save possible error code
	push	cx
	call	ReturnKeyBrd			; Keyboard back to Windows
	call	GetVMState
	pop	cx
    ;
    ; Check to see if this termination is due to a failure to get
    ;	the app started up in the VM.
    ;
	jcxz	short TE1			; Ok, no error
    ;
    ; Special cases for error 4 (too many open files) and 5 (access denied)
    ;
	pop	edi
	push	edi
	mov	edx,SHELL_Get_TermInfo
	push	cx
	call	[ShellCallAddr]
	pop	cx
	test	eax,0FFFF0000h			; Extended error?
	jz	short ShowNrmMsg		; No
	call	ShowErrorExtended		; Show the error
	jmp	short SetClsExt

ShowNrmMsg:
	mov	ax,msgNoAccess
	cmp	cx,5
	je	short ShowTMsg
	mov	ax,msgNoHandles
	cmp	cx,4
	je	short ShowTMsg
	mov	ax,msgShare
	cmp	cx,32
	je	short ShowTMsg
	mov	ax,cx				; Error to AX
ShowTMsg:
	call	ShowError			; Show the error
SetClsExt:
	or	[CRVMdata.VD_Flags],VD_F_ExitClose    ; destroy window in this case
TE1:
	pop	edi
	push	edi
	mov	edx,SHELL_Get_TermInfo
	call	[ShellCallAddr]
	mov	[ExitCode],cl
TE2:
	bts	[StatusFlags],TerminateBit	; App terminated
	call	SetPhysState			; Adjust bits
	pop	edi
	call	RespondMsgComplete		; Complete message
    ;
    ; Clear any Paste
    ;
	btr	[StatusFlags],fPastingBit	; Pasting?
	jnc	short TE6			; No
	mov	ax,cmPaste
	call	ResetWinText
	btr	[StatusFlags],fRestFgrndBit	; Restore?
	jnc	short TE6			; No
	btr	[StatusFlags],fBackgroundBit
    ;
    ; NOTE that we don't need to actually reset its state since
    ;	it is now terminated
    ;
TE6:
	btr	[StatusFlags],fFocusBit 	; Terminated apps don't have focus
	jnc	short NoFoc
	bts	[StatusFlags],TFocusBit 	; Save focus setting in TFocus
NoFoc:
	bt	[StatusFlags],TFocusBit 	; Did we have the focus?
	jnc	short NoCurs			; No
    ;
    ; We just terminated, and we had the focus, make sure the caret is blasted
    ;	unless it is the mark caret
    ;
	bt	[StatusFlags],fSelectBit
	jc	short NoCurs
    ;
    ; Tell grabber cursor is gone
    ;
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	CursorOff,<pPntStruc>
NoCurs:
	xor	edi,edi 			; Origin VMDOSAPP
	mov	cx,di
	dec	cx
	call	TTYDisplayUpDY			; Update my display
	test	[CRVMdata.VD_Flags],VD_F_ExitClose  ; always destroy window
	jz	short f231			; no, keep showing it
    ;
    ; Throw the apps Window away
    ;
f23d:
	bt	[StatusFlags],fDialogBit
	jc	short f231
	bt	[StatusFlags2],fInMenuMdBit
	jc	short f231
	call	TTYClose
	jmp	Okay

    ;
    ; Add the (Inactive ) to the caption title
    ;
f231:
	mov	di,dataOffset OutBuf+1
	mov	byte ptr [di-1],'('
	regptr	pName,ds,di
    ;
    ; NOTE that we will INGORE errors on this loadstring. This will
    ;	cause us to prepend "()". This is good enough........
    ;
	cCall	LoadString,<hInst,cmInactive,pName,msgMax>
	add	di,ax
	push	ds
	pop	es
	mov	al," "
	cld
	stosb
	mov	bx,MaxCol			; Size of OutBuf
	mov	ax,di
	inc	ax				; Include ) at end of string
	inc	ax				; Include NUL at end of string
	sub	ax,dataOffset OutBuf		; AX is amount used so far
	sub	bx,ax				; BX is amount left
	cCall	GetWindowText,<hTTYWnd,pName,bx>
	add	di,ax
	mov	word ptr [di],0*256+')'
	mov	di,dataOffset OutBuf
	cCall	SetWindowText,<hTTYWnd,pName>	; show (Inactive BOBO)
    ;
    ; Check for full screen conversion.....
    ;
	bt	[StatusFlags],fWindowedBit	; Full Screen app?
	jc	short f23e			; No, happy
	bts	[StatusFlags],fMaxWndSwIfAcBit	; Make me zoomed if I'm active
	call	TTYWindowModeTerm		; Convert it.
	bt	[StatusFlags],fWindowedBit	; Did the convert work?
	jnc	short f23d			; NO!!!, blast the window
f23e:
    ;
    ; Used to be a call to TTYKillFocus here... OOOOPPPPSSS, that
    ;	clears the TFocus bit in status flags.
    ;
	btr	[StatusFlags],fSwitchBackBit	; clear this
	call	SetPhysState			; Update bits
	jmp	Okay


;**
;
; CheckDestroy - Check to see if it is time to destroy this window
;
; ENTRY:
;	SS=DS = Data of app
; EXIT:
;	None
; USES:
;	ALL but SEGS,BP
;
CheckDestroy:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],TerminateBit
	jnc	short CDDone
	test	[StatusFlags],Destroyed+fDialog
	jnz	short CDDone
	bt	[StatusFlags2],fInMenuMdBit
	jc	short CDDone
	test	[CRVMdata.VD_Flags],VD_F_ExitClose  ; always destroy window
	jz	short CDDone			    ; no, keep showing it
	call	TTYClose
CDDone:
	ret


;-----------------------------------------------------
;
;  Scroll table
;
;	This defines a mapping of virtual keys to scroll commands
;
;	ENTRIES:
;	    WORD key identifier == 0 indicates end of table
;	    BYTE scroll command mapped to this key
;	      NOTE: SPECIFY ONLY LINE/PAGE UP/DOWN
;			Other cases are not handled correctly
;	    BYTE == 0 if Vertical scroll
;		 == 1 if Horizontal scroll
;
ScrollTable:
	dw	VK_UP
	db	SB_LINEUP,0
	dw	VK_DOWN
	db	SB_LINEDOWN,0
	dw	VK_LEFT
	db	SB_LINEUP,1
	dw	VK_RIGHT
	db	SB_LINEDOWN,1
	dw	VK_NEXT
	db	SB_PAGEDOWN,0
	dw	VK_PRIOR
	db	SB_PAGEUP,0
	dw	VK_END
	db	SB_PAGEDOWN,1
	dw	VK_HOME
	db	SB_PAGEUP,1
	dw	0

;**
;
; DoScrollCommand - Perform a KEY originated scroll command (if key indicates)
;
; ENTRY:
;	DS = Data of app being scrolled
;	CX is virtual key
; EXIT:
;	If key is a scroll key or ALT, CTRL, or SHIFT, scroll action is processed
;	    Carry is clear
;	else routine is a no-op
;	    Carry is set
; USES:
;	All but DS,SS,BP
;
DoScrollCommand:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	cs
	pop	es
    assumes es,code
	mov	si,codeOffset ScrollTable-2
	cld
dsc1:	add	si,2			; Skip past last opcode
	lods	word ptr es:[si]	; Get table key
	cmp	ax,cx			; Found it?
	jz	short dsc2		; Yes
	or	ax,ax			; End of table?
	jnz	short dsc1		; no
	cmp	cx,VK_SHIFT		; Is it SHIFT?
	jz	Okay			; Yes, say it was OK
	cmp	cx,VK_CONTROL		; Is it CTRL?
	jz	Okay			; Yes, say it was OK
	cmp	cx,VK_MENU		; Is it ALT?
	jz	Okay			; Yes, say it was OK
	stc				; Key is not scroll key or ALT,SHIFT,CTRL so say
	ret				;   we don't like it

    ;
    ; Key is a scroll key
    ;
dsc2:	lods	word ptr es:[si]	; Get command and modifier
	mov	cx,ax			; CX is command
	or	ah,ah			; Horiz or vert?
	jnz	short TTYhScroll	; Horiz
	errn$	TTYVScroll		; Fall into TTYVScroll
;**
;
; TTYVScroll -	Handle Vertical scrolls
;
; ENTRY:
;	DS = Data of app being scrolled
;	CL is scroll command, one of
;		SB_LINEUP
;		SB_LINEDOWN
;		SB_PAGEUP
;		SB_PAGEDOWN
;		SB_THUMBPOSITION
;		SB_THUMBTRACK
;	DI = Thumb Position if cl == SB_THUMBPOSITION or cl == SB_THUMBTRACK
; EXIT:
;	Display scrolled, new VisiRow LastRow set
;	Via Okay, carry clear, DX=AX=0, zero set
; USES:
;	All but DS,SS,BP
;
TTYVScroll:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	cx
	cCall	UpdateWindow,<hTTYWnd>
	pop	cx
	mov	bx,[VisiRow]
	mov	si,[PCharHeight]
	mov	dx,[WinHeight]
	mov	ax,[ScrHeight]
	call	ScrollShare
	jz	Okay			; No change
	mov	[VisiRow],ax
	mov	bx,SB_VERT
	xor	dx,dx
	xchg	di,dx			; For VScroll, Xamount is 0, Yamount set
	jmp	short hscr1

;**
;
; TTYHScroll - Handle Horizontal scrolls
;
; ENTRY:
;	DS = Data of app being scrolled
;	CL is scroll command, one of
;		SB_LINEUP
;		SB_LINEDOWN
;		SB_PAGEUP
;		SB_PAGEDOWN
;		SB_THUMBPOSITION
;		SB_THUMBTRACK
;	DI = Thumb Position if cl == SB_THUMBPOSITION or cl == SB_THUMBTRACK
; EXIT:
;	Display scrolled, new VisiCol set
;	Via Okay, carry clear, DX=AX=0, zero set
; USES:
;	All but DS,SS,BP
;
TTYHScroll:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	cx
	cCall	UpdateWindow,<hTTYWnd>
	pop	cx
	mov	bx,[VisiCol]
	mov	si,[PCharWidth]
	mov	dx,[WinWidth]
	mov	ax,[ScrWidth]
	call	ScrollShare
	jz	Okay				; No change
	mov	[VisiCol],ax
	mov	bx,SB_HORZ
	xor	dx,dx				; Yamount is 0, Xamount set
hscr1:
	mov	si,[hTTYWnd]
	push	dx
	cCall	SetScrollPos,<si,bx,ax,TRUE>
	pop	dx
	xor	cx,cx
	cCall	ScrollWindow,<si,di,dx,cx,cx,cx,cx>
	cCall	UpdateWindow,<si>
	jmp	Okay

;**
;
; ScrollShare - Code shared by both horv and vert scroll
;		Compute new VisiXXX value after scroll and scroll amount
;
; ENTRY:
;	DS = Data of app being scrolled
;	BX = VisiRow or VisiCol
;	SI = PCharHeight or PCharWidth
;	DX = WinHeight or WinWidth
;	AX = ScrHeight or ScrWidth
;	CL is scroll command, one of
;		SB_LINEUP
;		SB_LINEDOWN
;		SB_PAGEUP
;		SB_PAGEDOWN
;		SB_THUMBPOSITION
;		SB_THUMBTRACK
;	DI = Thumb Position if cl == SB_THUMBPOSITION or cl == SB_THUMBTRACK
; EXIT:
;	Zero set
;	    No change to VisiXXX value
;	Zero re-set
;	    DI is change to VisiXXX value (positive or negative)
;	    AX is new VisiXXX value
; USES:
;	AX,BX,DX,DI,ES,FLAGS
;
ScrollShare:
    assumes ds,data
    assumes ss,nothing
    assumes es,nothing
	push	bx			; Save prev VisiXXX value
	cmp	cl,SB_LINEUP		; Line up?
	jnz	short wsc1		; No
    ;
    ; SB_LINEUP
    ;
	sub	bx,si			; Back one line or char
	jmp	short wscg

wsc1:	cmp	cl,SB_LINEDOWN		; Line down?
	jnz	short wsc2		; No
    ;
    ; SB_LINEDOWN
    ;
	add	bx,si			; Forward one line or char
	jmp	short wscg

wsc2:	cmp	cl,SB_PAGEUP
	jnz	short wsc3
    ;
    ; SB_PAGEUP
    ;
	sub	bx,ax			; Up one screen worth
	jmp	short wscg

wsc3:	cmp	cl,SB_PAGEDOWN
	jnz	short wsc4
    ;
    ; SB_PAGEDOWN
    ;
	add	bx,ax			; Down one screen worth
	jmp	short wscg

    ;
    ; SB_THUMBPOSITION / SB_THUMBTRACK
    ;
wsc4:	mov	bx,si
	shr	bx,1
	add	bx,di
	cmp	cl,SB_THUMBPOSITION
	jz	short wscg
        cmp     gMode,0                   ; Graphics mode?
        je      short wsc5                ; Yes, don't do vertical tracking
	cmp	cl,SB_THUMBTRACK
	jz	short wscg
wsc5:
    ;
    ; Not recognized scroll command
    ;
	add	sp,2		; Check saved VisiXXX
	xor	ax,ax		; Zero is new value, change is what it was before
	ret

wscg:
	pop	di		; get previous VisiXXX value
	push	di
	sub	di,bx		; anything changed?
	jz	short wscg4	; no
	or	bx,bx		; Negative?
	jg	short wscg1	; No
	xor	ax,ax		; Adjust is 0
	jmp	short wscg3

wscg1:	cmp	bx,dx		; > max of Window?
	jle	short wscg2	; No
	mov	bx,dx		; Limit to max
wscg2:	mov	ax,bx		; New value
	cwd
	div	si		; round down to nearest character or line
	mul	si
wscg3:
	pop	di		; get previous VisiXXX value
	push	di
	sub	di,ax		; difference between old and new is change
wscg4:	pop	bx		; Discard, DO NOT CHANGE FLAGS!!!!
	ret

;**
;
; SetRange - Set scroll range and position.
;
; ENTRY:
;	BX = Scroll bar ID (either SB_VERT or SB_HORZ)
;	AX = Equal to MAX scroll range. A scroll bar
;		of range 0 to AX is created. If AX = 0
;		then the scroll bar is removed.
;	CX = Scroll position. Location in range 0 - AX
;		to place scroll thumb. This value IS NOT
;		checked to make sure it is <= AX.
;	DS = SS = Data of app being scrolled
; EXIT:
;	Indicated scroll bar set up
; USES:
;	ALL but DS,SS,BP,SI,DI (standard C)
;
SetRange:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	dx,[hTTYWnd]
    ;
    ; Set up stack frame for call to SetScrollPos
    ;
	push	dx		; window handle
	push	bx		; sb
	push	cx		; pos
	push	dx		; fRedraw (TRUE, something non-zero)

    ;
    ; Set up stack frame for call to SetScrollRange
    ;
	xor	cx,cx
	push	dx		; window handle
	push	bx		; sb
	push	cx		; posMin (always 0)
	push	ax		; posMax
	or	ax,ax		; Removing scroll bar?
	jnz	short sr0	; No, fRedraw = FALSE
	inc	cx		; Yes, fRedraw = TRUE
sr0:	push	cx		; fRedraw

	cCall	SetScrollRange
	cCall	SetScrollPos
	ret

;**
;
; TTYOpen - Handle WM_QUERYOPEN message to open ICONIC old app
;
;   This handles the WM_QUERYOPEN message which asks if it
;	is ok to open up the ICONIC app
;
;   If the VM is Full Screen we Open it (app remains
;	ICONIC as far as Windows is concerned).
;
;   If app is Window we just return OK to open it up, and normal
;	Windows paint and size messages get it displayed
;
; ENTRY:
;	DS = Data of Iconic old app to open
; EXIT:
;	DX:AX = TRUE if OK to open ICONIC app (only for Window apps)
;	DX:AX = 0 if NOT OK to open ICONIC app (problem or Full Screen app)
; USES:
;	ALL but DS,SS,BP
;
TTYOpen:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; When we make the transition (or try to) from ICONIC to OPEN, we should
    ;	not trust the controller state because we have not been tracking changes
    ;	to it while we've been ICONIC.
    ;
	btr	[StatusFlags],fVValidBit	; Indicate controller state not valid
	mov	ax,TRUE 			; Assume Window app, OK
	bt	[StatusFlags],fWindowedBit	; Full screen app?
	jc	short opn2			; no, open it up
	bt	[StatusFlags],fFlashWndBit	; Waiting for message presentation?
	jc	short opn1			; yes, don't wake up
	mov	cx,SIZEPHYSWAKEUP		; Set "wake up" size
	call	TTYsizeWakeUp
opn1:
	xor	ax,ax				; Return false, don't open
opn2:
	cwd
	ret

;**
;
; TTYquery - Can the old app be closed?
;
;    This routine handles the situation where WINDOWS tries to EXIT
;	with an old app running (in which case the EXIT is disallowed).
;	All it does is return an indicator of whether the app is terminated.
;
; ENTRY:
;	DS = Data of app to ask about
;	AX != 0
; EXIT:
;	DX:AX != 0
;		App is allowed to terminate
;		msgActive Dialog box may be displayed for confirm
;	DX:AX == 0
;		App is NOT allowed to terminate
;		msgActive Dialog box displayed
; USES:
;	ALL but DS,SS,BP
;
TTYquery:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	test	[StatusFlags],Terminate+Destroyed ; Is app done?
	jnz	short tqu1			; Yes, return TRUE
	bt	[StatusFlags],fBackgroundBit	; Background?
	jc	short tqu3a			; Yes, no ever focus check
	bt	[StatusFlags2],fEverFocusBit	; Ever had focus?
	jnc	short tqu4			; No, go ahead and close, no confirm
tqu3a:
	bt	[pifW386Flags],fEnableCloseBit	; Close OK anyway?
	jc	short tqu2			; Yes, but ask user....
    ;
    ; Post Old App active dialog
    ;
tqu3:
	mov	ax,msgActive
	mov	si,MB_OK+MB_ICONEXCLAMATION+MB_SYSTEMMODAL ; select "Ok" menu
	call	ShowMessage2
tqu1a:	xor	ax,ax				; Return FALSE
tqu1:	cwd
	ret

tqu2:
	mov	ebx,[ThisVM]
	mov	edx,SHELL_Query_Destroy
	call	[ShellCallAddr]
	jc	short tquDoFlush
	mov	ax,msgActive2
	mov	si,MB_OKCANCEL+MB_ICONEXCLAMATION+MB_SYSTEMMODAL
	call	ShowMessageRet
	cmp	ax,IDCANCEL
	jz	short tqu1a			; Return FALSE, don't close
tqu4:
	mov	ax,IDCANCEL			; This is non-zero
	jmp	short tqu1			; Return TRUE, CLOSE OK

tquDoFlush:
	call	FlushMessage			; Get possible PM message
	jmp	short tqu3			; Return App active

;**
;
; TTYEndSession - Tells us result of Query for close
;
;  If session is ending, we must clean up VMM stuff (app stuff like window
;	and fonts and grabber doesn't matter)
;
; ENTRY:
;	DS = Data of app
;	CX = wParam of message
; EXIT:
;	None
; USES:
;	ALL but DS,SS,BP
;
TTYEndSession:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	jcxz	EndSRet 	; Session not ending
    ;
    ; Keyboard back to Windows
    ;
	call	ReturnKeyBrd
    ;
    ; Destroy the VM
    ;
	mov	ebx,[ThisVM]
	or	ebx,ebx 			; Is something wierd going on?
	jz	short SkipDest2 		; Yes, skip the call
	mov	edx,SHELL_Destroy_VM
	call	[ShellCallAddr]
SkipDest2:
EndSRet:
	ret

;**
;
; RespondMsgComplete - Send message completion response
;
; ENTRY:
;	DS = Data of app
;	EDI = lParam of message (message ID)
;
;	REGS  EBX,ECX,ESI May contain response codes to pass to prot mode
;
; EXIT:
;	None
; USES:
;	edx,eax,flags
;
RespondMsgComplete:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	or	edi,edi
	jz	short RMCDone
	mov	edx,SHELL_Event_Complete
	call	[ShellCallAddr]
RMCDone:
	ret

;**
;
; TTYRefreshHotKeys - Refresh Hot Keys after other window created/destroyed
;
;   Handler for WM_USER+11 private message we post to ourselves.
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message  (Window handle that caused update)
;	EDI = lParam from message (not used)
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	AX=DX=0 through OK
; USES:
;	Flags
;
TTYRefreshHotKeys:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	mov	bx,SEG _CDATA
	mov	es,bx
    assumes es,cdata
    ;
    ; If CX is an old app window, ignore message. Need to check here also
    ;	because in the case of CREATE the filter in TTYOtherWndCrtDest
    ;	doesn't work.
    ;
    ; NOTE that on the initial create (first old app instance) CX == 0.
    ;
	jcxz	DoUpdate
    ;
    ; NOTE HERE we do not cmp to hTTYWnd here. This handles the case
    ;	of initial CreateWindow not having returned yet.
    ;
	cmp	cx,si			; Message about me?
	je	Okay			; Yes, ignore
	mov	bx,cdataOffset PhysVMTable
Llooph:
	cmp	bx,cdataOffset PhysVMTableEnd
	jae	short DoUpdate		; Isn't an old app Window, refresh hot keys
	cmp	es:[bx.Phys_VM_Whnd],0
	je	short NextPh
	cmp	es:[bx.Phys_VM_Whnd],cx ; Old app Window?
	je	Okay			; Yes, ignore old apps
NextPh:
	add	bx,SIZE Phys_VM_Ent	; Next
	jmp	short Llooph

DoUpdate:
	push	ds
	push	es
	pop	ds
    assumes ds,cdata
    ;
    ; Make sure the WM_SETHOTKEY messages had a chance to get processed.
    ;
	cCall	Yield
    assumes es,nothing
	cCall	Yield
    ;
    ; First clear off all of the current Windows hot keys (clear previous state)
    ;
	xor	ax,ax
	mov	edx,SHELL_Chng_Hot_Key
	call	[ShellCallAddr]
    ;
    ; Now enumerate the children of the desktop and get their hot keys.
    ; NOTE that we must do special slime. Some apps, like MS MONEY, are
    ; HOSEBAGGIES and have MANY unowned windows that are children of the
    ; desktop! We detect this stupidity by checking on the HTask of
    ; these windows to make sure they are different.
    ;
	cCall	GetDesktopWindow
	or	ax,ax
	jz	EnumDone
	cCall	GetWindow,<ax,GW_CHILD>
	or	ax,ax
	jz	EnumDone
    ;
    ; We want two arrays of 32 words. 32 because the VKD supports at MAX,
    ;	32 local disablable hot keys. One of these arrays is for the hot
    ;	key itself, the other is for the task handle associated with
    ;	the hot key.
    ;
	sub	sp,32*2*2
	mov	di,sp
	mov	cx,32*2
	push	ax
	xor	ax,ax
	push	ss
	pop	es
	cld
	rep	stosw			; Init hk and task arrays to 0
	pop	ax
ENLoop:
	mov	si,ax
    ;
    ; If an old app window, skip it
    ;
	mov	bx,cdataOffset PhysVMTable
Lloopi:
	cmp	bx,cdataOffset PhysVMTableEnd
	jae	short DoUpdate2 	; Isn't an old app Window
	cmp	[bx.Phys_VM_Whnd],0
	je	short NextPi
	cmp	[bx.Phys_VM_Whnd],si	; Old app Window?
	je	ENNext			; Yes, ignore old apps
NextPi:
	add	bx,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopi

DoUpdate2:
	cCall	SendMessage,<si,WM_GETHOTKEY,0,0,0>
	or	ax,ax
	jz	short ENNext		; No hot key for this window
	mov	di,sp
	mov	cx,32
ChkDupHk:
	cmp	word ptr ss:[di],0	; End of list?
	je	short SetNewHK		; Yes, this is a new HK
	cmp	word ptr ss:[di],ax	; Dup hot key?
	jne	short NextKey		; Nope
	push	ax
	push	cx
	cCall	GetWindowTask,<si>
	cmp	ax,word ptr ss:[di+(32*2)] ; DUP hk for same task?
	pop	cx
	pop	ax
	je	short ENNext		; Yes, ignore it.
NextKey:
	lea	di,[di+2]
	loop	ChkDupHk
	jmp	short NoRoom		; Array is full

SetNewHK:
	mov	word ptr ss:[di],ax	; Set hot key
	lea	di,[di+(32*2)]		; Index into task array
	push	ax
	cCall	GetWindowTask,<si>
	mov	word ptr ss:[di],ax	; Set associated task handle
	pop	ax
NoRoom:
	mov	cx,ax
	push	ds
	pop	es
	mov	di,cdataoffset WndHotKeyBuf
	push	si
	call	MapWindowsHotKey
	pop	si
	jc	short ENError
	push	ds
	pop	es
	mov	edi,cdataoffset WndHotKeyBuf
	mov	ax,2
	mov	edx,SHELL_Chng_Hot_Key
	call	[ShellCallAddr]
	jnc	short ENNext
ENError:
	bts	[StatusFlags2],fDoneHkProbDlgBit
	jc	short ENNext
	push	si
	mov	ax,msgBadHtKy
	call	ShowError
	pop	si
ENNext:
	cCall	GetWindow,<si,GW_HWNDNEXT>
	or	ax,ax
	jnz	ENLoop
	add	sp,32*2*2
EnumDone:
	pop	ds
	jmp	Okay

;**
;
; TTYOtherWndCrtDest - Messages we get when other windows are created and
;		       destroyed
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message (Window Handle being created or destroyed)
;	EDI = lParam from message (not used)
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Through DefWindowProc
; USES:
;	Flags
;
TTYOtherWndCrtDest:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	pushad
	push	es
	mov	bx,SEG _CDATA
	mov	es,bx
    assumes es,cdata
    ;
    ; Only the Hot Key master worries about this message
    ; NOTE that in the case where HwndHKMaster isn't set yet
    ; (first old app window) the message will be ignored.
    ;
	cmp	si,[HwndHKMaster]	; Am I the hot key master?
	jne	short IgnoreMsg 	; No, ignore
    ;
    ; If CX is an old app window, ignore message. Normal WINOLDAP handling
    ;	manages this case. NOTE that this check only works on DESTROY
    ;	because on CREATE this message comes in before the new WINOLDAP
    ;	has had a chance to set its Window handle in PhysVMTable (CreateWindow
    ;	has not even returned yet).
    ;
	cmp	cx,[hTTYWnd]		; Message about me?
	je	short IgnoreMsg 	; Yes, ignore
	mov	bx,cdataOffset PhysVMTable
Lloopg:
	cmp	bx,cdataOffset PhysVMTableEnd
	jae	short PstMssg		; Isn't an old app Window, refresh hot keys
	cmp	es:[bx.Phys_VM_Whnd],0
	je	short NextPg
	cmp	es:[bx.Phys_VM_Whnd],cx ; Old app Window?
	je	short IgnoreMsg 	; Yes, ignore old apps
NextPg:
	add	bx,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopg

PstMssg:
	cCall	PostMessage,<si,WM_USER+11,cx,0,0>
    assumes es,nothing
IgnoreMsg:
	pop	es
	popad
	jmp	TTYDefault

;**
;
; TTYSetHotKey - Message we get when we have a Windows defined hot key.
;		 This overrides the PIF hot key
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message  (VK and Shift State)
;	EDI = lParam from message ???????
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Through DefWindowProc
; USES:
;	All but DS,BP,Stack
;
TTYSetHotKey:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	or	cx,cx		; Any hot key?
	jz	short ChkPIFHk	; No, see if key defined in PIF
	push	cx		; Save the Hot Key
	call	TTYDefault
	push	dx		; Save the return
	push	ax
    ;
    ; Check if the Hot Key define worked.
    ;
	cmp	ax,0FFFFh
	je	short HKDoneMsg ; Failed, illegal hot key
	or	ax,ax
	jz	short HKDoneMsg ; Failed
    ;
    ; If VM not created yet, change hot key definition in Create VM structure.
    ;	Else call shell to change hot key for this VM.
    ;
	mov	bx,sp
	mov	cx,word ptr ss:[bx+4]
	lea	di,[CRVMdata.VD_HotKeyBuf]
	push	ds
	pop	es
	call	MapWindowsHotKey
	jc	short HKDoneMsg
	cmp	[ThisVM],0	; VM created?
	je	short HKDoneSet ; No, easy case, all done
	push	ds
	pop	es
	lea	edi,[CRVMdata.VD_HotKeyBuf]
	mov	ebx,[ThisVM]
	mov	ax,1
	mov	edx,SHELL_Chng_Hot_Key
	call	[ShellCallAddr]
	jc	short HKDoneMsg
HKDoneSet:
	bts	[pifW386Flags],fPifHasHotKeyBit
	bts	[CRVMdata.VD_Flags],VD_F_HasHotKeyBit
HKDone:
	pop	ax
	pop	dx
	pop	cx
HKDone2:
	ret

HKDoneMsg:
	bts	[StatusFlags2],fDoneHkProbDlgBit
	jc	short HKDone
	mov	ax,msgBadHtKy
	call	ShowError
	jmp	short HKDone

ChkPIFHk:
	bt	[pifW386Flags],fPifHasHotKeyBit ; Hot key in PIF file?
	jnc	TTYDefault			; No, nothing to do.
	push	di
	push	es
	lea	di,[CRVMdata.VD_HotKeyBuf]
	push	ds
	pop	es
	call	MapPIFHotKey			; Map the wParam
						;  This call changes CX
						;  to the Windows def for
						;  hot key
	pop	es
	pop	di
	jc	short ResetHKPass
	call	TTYDefault
    ;
    ; Check if the Hot Key define worked.
    ;
	cmp	ax,0FFFFh
	je	short ResetHK	; Failed, illegal hot key
	or	ax,ax
	jnz	short HKDone2	; Worked, OK
ResetHK:
	bts	[StatusFlags2],fDoneHkProbDlgBit
	jc	short HKSkipMsg
	mov	ax,msgBadHtKy
	call	ShowError
HKSkipMsg:
	btr	[pifW386Flags],fPifHasHotKeyBit
	btr	[CRVMdata.VD_Flags],VD_F_HasHotKeyBit
	jmp	short HKDone2

ResetHKPass:
	pushad
	bts	[StatusFlags2],fDoneHkProbDlgBit
	jc	short HKSkipMsg2
	mov	ax,msgBadHtKy
	call	ShowError
HKSkipMsg2:
	btr	[pifW386Flags],fPifHasHotKeyBit
	btr	[CRVMdata.VD_Flags],VD_F_HasHotKeyBit
	popad
	xor	cx,cx
	jmp	TTYDefault

;**
;
; TTYQueryDrag - Return ICON for dragging
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message (Not used)
;	EDI = lParam from message (Not used)
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	DX = 0
;	AX = Icon (cursor) handle
; USES:
;	All but DS,BP,Stack
;
TTYQueryDrag:
    assumes ds,data
    assumes es,nothing
    assumes ss,data
	xor	dx,dx
	mov	ax,[MyIcon]
	ret

cProc	ChangeFontOfDosApp,<FAR,PUBLIC,PASCAL>
cBegin
	assumes	ds,data
	assumes	es,nothing
	assumes	ss,data
	or	[StatusFlags2],fChangedFont
	call	ProcControlChange
	push	bx
	cCall	HideCaret,<hTTYWnd>
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	CursorOn,<pPntStruc>	; Tell grabber to do cursor
	cCall	ShowCaret,<hTTYWnd>
	pop	bx
	mov	ax,WM_PAINT
	xor	cx,cx
	xor	edi,edi
	mov	si,hTTYWnd
	call	TTYPaint		; paint it...
	call	TrackCursor		; let user see the cursor...
cEnd

sEnd	code

	end
