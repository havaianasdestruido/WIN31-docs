;-------------------------------------------------------------------------
;
; MODULE TTYWND.ASM - Winoldap Windows proc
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
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1
	WIN31		= 1

	include windows.inc
	include dde.inc

	include wshelloc.inc
	include vmda.inc
	include shellfsc.inc

	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	TTYpaint
externNP	TTYMouseMove
externNP	TTYMouseDown
externNP	TTYMouseUp
externNP	TTYchar
externNP	TTYsyschar
externNP	TTYKeyDown
externNP	TTYKeyUp
externNP	TTYsysKeyDown
externNP	TTYsysKeyUp
externNP	TTYvscroll
externNP	TTYhscroll
externNP	TTYcommand
externNP	TTYinitMenu
externNP	TTYsize
externNP	TTYClose
externNP	TTYSetFocus
externNP	TTYKillFocus
externNP	TTYopen
externNP	TTYQueryClose
externNP	TTYEndSession
externNP	TTYEnable
externNP	TTYdefault
externNP	TTYMidMouseUp
externNP	TTYMidMouseDown
externNP	TTYRightMouseUp
externNP	TTYRightMouseDown
externNP	TTYMidDbl
externNP	TTYRightDbl
externNP	TTYLeftDbl
externNP	TTYActivate
externNP	TTYClrOwnKbd
externNP	TTYClearSwitch
externNP	TTYHotKey
externNP	TTYSwitchContext
externNP	TTYSwitchContextPanic
externNP	TTYTypeChange
externNP	TTYDisplayProtMSG
externNP	TTYDisplayEvent
externNP	TTYClipBrdAPI
externNP	TTYCrash
externNP	TTYPasteDone
externNP	TTYContentEvent
externNP	TTYShowTerminate
externNP	TTYDoAltENTER
externNP	TTYDoAltSPACE
externNP	TTYGetMinMax
externNP	TTYTimer
externNP	TTYSwitchScnAssist
externNP	TTYFileSysChange
externNP	TTYMenuMode
externNP	TTYClearMenuMode
externNP	TTYExitMoveSize
externNP	TTYEnterMoveSize
externNP	TTYNop
externNP	TTYChkFocus
externNP	TTYTakeKybd
externNP	TTYRefreshHotKeys
externNP	TTYOtherWndCrtDest
externNP	TTYSetHotKey
externNP	TTYDDEAck
externNP	TTYDDEData
externNP	TTYDDETerm
externNP	TTYQueryDrag
externNP	TTYEraseBknd

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externW 	msgOthWndCrt
externW 	msgOthWndDst

sEnd		data

sBegin	cdata

sEnd	cdata

sBegin	code
	assumes cs,code

	public	TTYWndProc

;----------------------------------------
;
; Windows message handler table
;
;	These two tables define which routine handles
;	which Windows message.
;
;  NOTE WARNING: WndProc table must IMMEDIATELY follow WndFunc table.
;
WndFunc dw	WM_PAINT
	dw	WM_ACTIVATE
	dw	WM_MOUSEMOVE
	dw	WM_LBUTTONDOWN
	dw	WM_LBUTTONUP
	dw	WM_ERASEBKGND
	dw	WM_CHAR
	dw	WM_SYSCHAR
	dw	WM_KEYDOWN
	dw	WM_KEYUP
	dw	WM_SYSKEYDOWN
	dw	WM_SYSKEYUP
	dw	WM_VSCROLL
	dw	WM_HSCROLL
	dw	WM_SYSCOMMAND
	dw	WM_INITMENU
	dw	WM_SIZE

	dw	WM_USER+3
	dw	WM_USER+7
	dw	WM_USER+8
	dw	WM_USER+9
	dw	WM_USER+10
	dw	WM_USER+11

	dw	WM_USER+20
	dw	WM_USER+21
	dw	WM_USER+22
	dw	WM_USER+23
	dw	WM_USER+24
	dw	WM_USER+25
	dw	WM_USER+26
	dw	WM_USER+27
	dw	WM_USER+28
	dw	WM_USER+29
	dw	WM_USER+30
	dw	WM_USER+31
	dw	WM_USER+32
	dw	WM_USER+33

.erre	VDA_Hot_Key		EQ	((WM_USER+20)+0)
.erre	VDA_Switch_Context	EQ	((WM_USER+20)+1)
.erre	VDA_Type_Chng		EQ	((WM_USER+20)+2)
.erre	VDA_ClipBrd_Event	EQ	((WM_USER+20)+3)
.erre	VDA_Terminated		EQ	((WM_USER+20)+4)
.erre	VDA_Display_Message	EQ	((WM_USER+20)+5)
.erre	VDA_Display_Event	EQ	((WM_USER+20)+6)
.erre	VDA_Crash_Event 	EQ	((WM_USER+20)+7)
.erre	VDA_Paste_Complete	EQ	((WM_USER+20)+8)
.erre	VDA_Contention		EQ	((WM_USER+20)+9)
.erre	VDA_Start_SwitchScn	EQ	((WM_USER+20)+10)
.erre	VDA_FileSysChange	EQ	((WM_USER+20)+11)
.erre	VDA_CheckFocus		EQ	((WM_USER+20)+12)
.erre	VDA_Switch_CntxtPanic	EQ	((WM_USER+20)+13)

	dw	WM_ENTERMENULOOP
	dw	WM_EXITMENULOOP
	dw	WM_CLOSE
	dw	WM_SETFOCUS
	dw	WM_KILLFOCUS
	dw	WM_QUERYOPEN
	dw	WM_QUERYENDSESSION
	dw	WM_ENDSESSION
	dw	WM_ENABLE
	dw	WM_MBUTTONUP
	dw	WM_MBUTTONDOWN
	dw	WM_RBUTTONUP
	dw	WM_RBUTTONDOWN
	dw	WM_MBUTTONDBLCLK
	dw	WM_RBUTTONDBLCLK
	dw	WM_LBUTTONDBLCLK
	dw	WM_ALTTABACTIVE
	dw	WM_GETMINMAXINFO
	dw	WM_TIMER
	dw	WM_ENTERSIZEMOVE
	dw	WM_EXITSIZEMOVE
	dw	WM_SETHOTKEY
	dw	WM_QUERYDRAGICON
	dw	WM_DDE_ACK
	dw	WM_DDE_DATA
	dw	WM_DDE_TERMINATE
	dw	0FFFFH			; End of table MUST BE LAST
FuncLen equ    $-WndFunc

WndProc dw	TTYpaint		; WM_PAINT
	dw	TTYActivate		; WM_ACTIVATE
	dw	TTYMouseMove		; WM_MOUSEMOVE
	dw	TTYMouseDown		; WM_LBUTTONDOWN
	dw	TTYMouseUp		; WM_LBUTTONUP
	dw	TTYEraseBknd		; WM_ERASEBKGND
	dw	TTYchar 		; WM_CHAR
	dw	TTYsyschar		; WM_SYSCHAR
	dw	TTYKeyDown		; WM_KEYDOWN
	dw	TTYKeyUp		; WM_KEYUP
	dw	TTYsysKeyDown		; WM_SYSKEYDOWN
	dw	TTYsysKeyUp		; WM_SYSKEYUP
	dw	TTYvscroll		; WM_VSCROLL
	dw	TTYhscroll		; WM_HSCROLL
	dw	TTYcommand		; WM_SYSCOMMAND
	dw	TTYinitMenu		; WM_INITMENU
	dw	TTYsize 		; WM_SIZE

	dw	TTYClrOwnKbd		; WM_USER+3
	dw	TTYDoAltENTER		; WM_USER+7
	dw	TTYDoAltSPACE		; WM_USER+8
	dw	TTYNop			; WM_USER+9
	dw	TTYTakeKybd		; WM_USER+10
	dw	TTYRefreshHotKeys	; WM_USER+11

	dw	TTYHotKey		; WM_USER+20
	dw	TTYSwitchContext	; WM_USER+21
	dw	TTYTypeChange		; WM_USER+22
	dw	TTYClipBrdAPI		; WM_USER+23
	dw	TTYShowTerminate	; WM_USER+24
	dw	TTYDisplayProtMSG	; WM_USER+25
	dw	TTYDisplayEvent 	; WM_USER+26
	dw	TTYCrash		; WM_USER+27
	dw	TTYPasteDone		; WM_USER+28
	dw	TTYContentEvent 	; WM_USER+29
	dw	TTYSwitchScnAssist	; WM_USER+30
	dw	TTYFileSysChange	; WM_USER+31
	dw	TTYChkFocus		; WM_USER+32
	dw	TTYSwitchContextPanic	; WM_USER+33

	dw	TTYMenuMode		; WM_ENTERMENULOOP
	dw	TTYClearMenuMode	; WM_EXITMENULOOP
	dw	TTYClose		; WM_CLOSE
	dw	TTYSetFocus		; WM_SETFOCUS
	dw	TTYKillFocus		; WM_KILLFOCUS
	dw	TTYopen 		; WM_QUERYOPEN
	dw	TTYQueryClose		; WM_QUERYENDSESSION
	dw	TTYEndSession		; WM_ENDSESSION
	dw	TTYEnable		; WM_ENABLE
	dw	TTYMidMouseUp		; WM_MBUTTONUP
	dw	TTYMidMouseDown 	; WM_MBUTTONDOWN
	dw	TTYRightMouseUp 	; WM_RBUTTONUP
	dw	TTYRightMouseDown	; WM_RBUTTONDOWN
	dw	TTYMidDbl		; WM_MBUTTONDBLCLK
	dw	TTYRightDbl		; WM_RBUTTONDBLCLK
	dw	TTYLeftDbl		; WM_LBUTTONDBLCLK
	dw	TTYClearSwitch		; WM_ALTTABACTIVE
	dw	TTYGetMinMax		; WM_GETMINMAXINFO
	dw	TTYTimer		; WM_TIMER
	dw	TTYEnterMoveSize	; WM_ENTERSIZEMOVE
	dw	TTYExitMoveSize 	; WM_EXITSIZEMOVE
	dw	TTYSetHotKey		; WM_SETHOTKEY
	dw	TTYQueryDrag		; WM_QUERYDRAGICON
	dw	TTYDDEAck		; WM_DDE_ACK
	dw	TTYDDEData		; WM_DDE_DATA
	dw	TTYDDETerm		; WM_DDE_TERMINATE
	dw	TTYdefault		; Any other
ProcLen equ    $-WndProc

errnz	<ProcLen-FuncLen>	; these had better be the same!

;**
;
; TTYWndProc - Windows proceedure for old apps
;
;   All this routine does is dispatch to the appropriate message handler
;	as defined by the above tables
;
; ENTRY:
;	DS = Data of app getting message
; EXIT:
;	From approp handler
; USES:
;	C standard
;
cProc	TTYWndProc,<FAR,PUBLIC>,<si,di>
	ParmW	hWindow
	ParmW	Message
	ParmW	wParam
	ParmD	lParam
cBegin
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ax,cs
	mov	es,ax
    assumes es,code
	mov	ax,Message		; AX = Message number for all handlers
	cmp	ax,[msgOthWndCrt]
	je	short IsCrtDst
	cmp	ax,[msgOthWndDst]
	je	short IsCrtDst
	mov	di,codeOffset WndFunc
	mov	cx,FuncLen/2
	cld
	repnz	scasw
	lea	bx,[di+FuncLen-2]
	mov	cx,wParam		; CX = wParam for all handlers
	mov	edi,lParam		; EDI = lParam for all handlers
    assumes es,nothing
	mov	si,hWindow		; SI = Window handle for all handlers
	call	cs:[bx]
Done:
cEnd

IsCrtDst:
	mov	cx,wParam		; CX = wParam for all handlers
	mov	edi,lParam		; EDI = lParam for all handlers
	mov	si,hWindow		; SI = Window handle for all handlers
	call	TTYOtherWndCrtDest
	jmp	short Done

sEnd	code
	end
