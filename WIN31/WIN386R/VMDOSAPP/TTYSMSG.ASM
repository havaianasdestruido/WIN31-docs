;-------------------------------------------------------------------------
;
; MODULE TTYSMSG.ASM - Handlers for messages having to do with
;			Mouse
;			Keyboard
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
	include vkoem.inc
	include vkdpaste.inc
	include spsize.inc

	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	SetFocus
externFP	SetCapture
externFP	GetKeyState
externFP	PostMessage
externFP	MessageBeep
externFP	DestroyCaret
externFP	SetCapture
externFP	ReleaseCapture
externFP	PeekMessage

;-----------------------------------------------
;
; External Grabber Procedures
;
externFP	CursorOff
externFP	BeginSelection
externFP	KeySelection
externFP	CursorPosit
externFP	TranslateWinToFScreen

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	TTYDefault
externNP	ResetMouseDown
externNP	Okay
externNP	OkayC
externNP	ExtendSelection
externNP	StartSelection
externNP	ClearSelection
externNP	DoScrollCommand
externNP	TrackRowCol
externNP	CreateMCaret
externNP	TrackMCaret
externNP	FlipSelection
externNP	TTYCopy
externNP	ReturnKeyBrd
externNP	AssignKeybrd
externNP	SetPhysState
externNP	TTYPhysicalMode
externNP	TTYDisplayMode
externNP	DisplayDlg
externNP	ClearScroll
externNP	TTYDoAltENTER

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externB 	lpPS			; Paint structure
externB 	WinEXTP 		; Ext paint structure
externW 	hTTYWnd 		; Window handle of app
externB 	MouseDown		; Storage for mouse state
externW 	Anchor			; Flag used in selection logic
externW 	fIcon			; Iconic state
externW 	VisiCol 		; Display X origin in 80X25 screen
externW 	VisiRow 		; Display Y origin in 80X25 screen
externW 	mCaretX 		; Screen X coord of Mark Caret
externW 	mCaretY 		; Screen Y coord of Mark Caret
externW 	WinRect 		; Rectangle structure for main
externW 	PCharHeight		; Pix height of lines
externW 	PCharWidth		; Pix width of chars
externD 	StatusFlags		; Status bits
externD		StatusFlags2		; alternate Status bits
externB 	Msg			; Message structure
externD 	pifW386Flags		; even more flags
externD 	VKDCallAddr		; Address to call VKD at
externD 	ThisVM			; VM handle for this app
externW		PXPos			; previous X position of mouse
externW		PYPos			; previous Y position of mouse
externW		Button_State		; button state in mouse calls
externD		VMDCallAddr		; Address to call VMD at
externW		FullScrHeight		; full screen height
externW		FullScrWidth		; full scr width
externB		gMode			; graphics mode?
externW		ScrHeight
externW		ScrWidth
sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;

sBegin	cdata

externW 	GlobalFlags		; Global state flags

sEnd	cdata


sBegin	code
	assumes cs,code

	public	TTYSelect1
	public	TTYSelect2
	public	TTYMouseMove
	public	TTYMouseUp
	public	TTYMouseDown
	public	MySetFocus
	public	TTYsyschar
	public	TTYchar
	public	CheckChar
	public	CheckChar2
	public	CheckShift
	public	CheckKeyState
	public	TTYsysKeyUp
	public	TTYsysKeyDown
	public	TTYKeyDown
	public	TTYKeyUp
	public	Beep
	public	TrackCursor
	public	TrackCursorVert
	public	TTYMidMouseUp
	public	TTYMidMouseDown
	public	TTYRightMouseUp
	public	TTYRightMouseDown
	public	TTYMidDbl
	public	TTYRightDbl
	public	TTYLeftDbl
	public	TTYActivate
	public	GetShiftState

;**
;
; TTYActivate - Handle de/activation
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Selection started at 0,0 of display
; USES:
;	C standard
;
TTYActivate:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	jcxz	Deactivate
Activate:
	bts	[StatusFlags],fActiveBit ; We are active
	cmp	cx,2			; Special case of mouse activation?
	jnz	TTYDefault		; No
	cmp	[ficon],SIZEICONIC	; iconic ?
	jnz	SHORT OldAct
	bt	[StatusFlags2],fWinMouseBit
	jc	TTYDefault		; no special case for this
OldAct:
	bts	[StatusFlags],fIgnoreMouseBit	; Ignore next mouse button
	jmp	TTYDefault

FixKybd:
	push	cx
	push	ax
	push	edi
	push	si
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	bt	[GlobalFlags],SwitcherSetBit
	jc	short NoChange2
    assumes es,nothing
	call	ReturnKeyBrd		; Focus back to Windows
NoChange2:
	pop	si
	pop	edi
	pop	ax
	pop	cx
	jmp	short NoChange

Deactivate:
	bt	[StatusFlags],fOwnKbdBit
	jc	short FixKybd
NoChange:
	btr	[StatusFlags],fIgnoreMouseBit	; Make sure this is clear
	btr	[StatusFlags],fActiveBit ; We are not active
	jmp	TTYDefault

;**
;
; TTYSelect1 - Handle Select from system menu
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Selection started at 0,0 of display
; USES:
;	C standard
;
TTYSelect1:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fWindowedBit
	jnc	OkayC			; Wierd!!!! Phys guys don't work this way
	bt	[StatusFlags],DestroyedBit ; Destroyed?
	jc	OkayC			; yes, ignore
	bt	[StatusFlags],CreatedBit ; Created?
	jnc	OkayC			; No, Ignore
	xor	edi,edi 		; pretend mouse went down at display org
	errn$	TTYSelect2		; Fall into TTYSelect2
;**
;
; TTYSelect2 - Handle Select at indicated origin
;
; ENTRY:
;	DS = Data of app
;	EDI = Display coords of start of new selection
; EXIT:
;	Prev Selection cleared, new selection started at ES:DI of display
; USES:
;	C standard
;
TTYSelect2:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

	btr	[StatusFlags2],fWinMouseBit	; mouse is for selection
	push	edi			; Save coord
	mov	[MouseDown],MOUSEDOWNMOUSE ; This prevents caption flicker
	call	ClearSelection		; Clear any prev selection
	pop	edi			; Recover start coord
	mov	[MouseDown],MOUSEDOWNKEY ; Set character mode selection
	push	edi			; Save coord
	call	StartSelection		; Start the new one
	pop	edi			; Recover start coord
	mov	eax,edi
	shr	eax,16
	push	ax			; Save coord
	push	di
	add	ax,[VisiRow]
	add	di,[VisiCol]
	xchg	di,[mCaretX]		; Get previous value as input
	push	di			; Save input to CreateMCaret
	mov	[mCaretY],ax
	bts	[StatusFlags],fSelectBit ; Set select mode
	jc	short sst2		; Already in, don't change title or cursor again
	call	SetPhysState
sst1:
	test	[StatusFlags],fFocus+TFocus ; Have focus?
	jz	short sst8		; No... Very odd, but OK!!??
    ;
    ; Tell grabber cursor is gone
    ;
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	CursorOff,<pPntStruc>	; Tell grabber to undo cursor
sst2:
	pop	ax			; Prev mCaretX as input
	call	CreateMCaret		; Create and display the mark caret
	jmp	short sst9

sst8:
	pop	ax			; Clean stack
	mov	[mCaretX],-1
	mov	[mCaretY],-1
sst9:
	pop	edi			; Recover start coord
	jmp	Okay

;;;;	    inc     di			    ; pretend it moved a little bit
;;;;	    inc     ax
;;;;	    shl     eax,16
;;;;	    movzx   edi,di
;;;;	    or	    edi,eax
;;;;	    jmp     MouseMove		    ; And simulate a mouse move


;**
;
; TTYMidDbl - Handler for mouse Double click
; TTYRightDbl
; TTYLeftDbl
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Selection flags reset (but selection NOT rendered)
;	Mouse capture released
; USES:
;	C standard
;
TTYMidDbl:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	
	mov	bx,0000000000010010B	; Middle button double
	jmp	short MouseButtonM

TTYRightDbl:
	mov	bx,0000000000010010B	; Right button double
	jmp	short MouseButtonM

TTYLeftDbl:
	mov	bx,0000000000010100B	; Left button double
	jmp	short MouseButtonM

;**
;
; TTYMidMouseUp - Handler for mouse up/down (middle button)
; TTYMidMouseDown
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Selection flags reset (but selection NOT rendered)
;	Mouse capture released
; USES:
;	C standard
;
TTYMidMouseUp:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

	mov	bx,0000000000001010B	; Middle button up message
	jmp	short MouseButtonM

TTYMidMouseDown:

	mov	bx,0000000000000010B	; Middle button down message
	jmp	short MouseButtonM

;**
;
; TTYRightMouseUp - Handler for mouse up/down (right button)
; TTYRightMouseDown
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Selection flags reset (but selection NOT rendered)
;	Mouse capture released
; USES:
;	C standard
;
TTYRightMouseUp:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

	mov	bx,0000000000001001B	; Right button up message
	jmp	short MouseButtonM

TTYRightMouseDown:
	mov	bx,0000000000000001B	; Right button down message
MouseButtonM:
	btr	[StatusFlags],fIgnoreMouseBit	; Mouse activation?
	jc	TTYDefault		; Yes, Done
	bt	[StatusFlags],fActiveBit ; Are we active?
	jnc	TTYDefault		; No, hand it to default
	bt	[StatusFlags2],fWinMouseBit
	jnc	SHORT ReserveMouseForSel0
	cCall	InformVMD,<1>		; inform vmd depending on value in bx
	jmp	Okay			; and get out, else continue...
ReserveMouseForSel0:
	cmp	byte ptr [Anchor],-1	; Selection going?
	jnz	short RCopy		; Yes, check out COPY
	jmp	Okay			; No, ignore

RCopy:
	cmp	bx,0000000000000001B	; Right button down message?
	jnz	Okay			; No, ignore it
	jmp	TTYCopy

;**
;
; TTYMouseMove Handler for Mouse move message (selection logic)
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Selection extended to new mouse position if selection in progress
; USES:
;	C standard
;
TTYMouseMove:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ebx,[StatusFlags]
	bt	ebx,DestroyedBit	; Destroyed
	jc	TTYDefault		; Yes, Ignore
	bt	ebx,CreatedBit		; Created?
	jnc	TTYDefault		; No, Ignore
	bt	ebx,fActiveBit		; Are we active?
	jnc	TTYDefault		; No, hand it to default
	bt	[StatusFlags2],fWinMouseBit
	jnc	SHORT ReserveMouseForSel1
	mov	cx,[Button_State]	; no button changed
	cCall	InformVmd,<0>		 ; inform VMD if mouse move.
	jmp	Okay
ReserveMouseForSel1:
	test	cl,MK_LBUTTON		; Is the left button down?
	jz	Okay			; No, not for selection then
MouseMove:
	call	ExtendSelection 	; Set new selection if approp
	jmp	Okay

;**
;
; TTYMouseUp - Handler for mouse up (left button) (selection end)
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Selection flags reset (but selection NOT rendered)
;	Mouse capture released
; USES:
;	C standard
;
TTYMouseUp:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

	btr	[StatusFlags],fIgnoreMouseBit	; Mouse activation?
	jc	TTYDefault		; Yes, Done
	mov	ebx,[StatusFlags]
	bt	ebx,fActiveBit		; Are we active?
	jnc	TTYDefault		; No, hand it to default
	bt	[StatusFlags2],fWinMouseBit
	jnc	SHORT ReserveMouseForSel2
	cCall	InformVmd,<1>
	jmp	Okay
ReserveMouseForSel2:
	call	ResetMouseDown		; Re-set caption and flags
	cCall	ReleaseCapture		; Release the selection capture
	jmp	Okay

;**
;
; TTYMouseDown - Handler for mouse down (left button) (start selection)
;
;   This routine contains the implementation of a nice user feature.
;	If the user ends a selection (mouse up) but then goes OOPS,
;	I messed up. He can "continue" the selection by doing
;	SHIFT - Mouse Down.
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Mouse captured to app
;	App gets input focus UNLESS SHIFT-Mouse Down
;	Selection started (prev cleared) UNLESS SHIFT-Mouse Down
;	DX = AX = 0
; USES:
;	C standard
;
TTYMouseDown:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	btr	[StatusFlags],fIgnoreMouseBit	; Mouse activation?
	jc	TTYDefault		; Yes, Done
	mov	ebx,[StatusFlags]
	bt	ebx,fActiveBit		; Are we active?
	jnc	TTYDefault		; No, hand it to default
	bt	ebx,DestroyedBit	; Destroyed
	jc	Okay			; Yes, Ignore
	bt	ebx,CreatedBit		; Created?
	jnc	Okay			; No, Ignore
	bt	ebx,fWindowedBit	; Windowed?
	jnc	Okay			; No, Ignore
	bt	[StatusFlags2],fWinMouseBit
	jnc	SHORT ReserveMouseForSel3
	cCall	InformVmd,<1>
	jmp	MySetFocus		; get out
ReserveMouseForSel3:
    ;
    ; We now capture the mouse to our Window. We do this so that the user can
    ;	"scroll" the selection endpoint to an off screen position by moving the
    ;	mouse off the client area.
    ;
    ;
    ; Give Keyboard back to Windows so that User can cancel selection with
    ;	ESC and ^C.
    ;
	push	edi			; Cannot rely on windows saving high 16 bits
	call	ReturnKeyBrd
	cCall	SetCapture,<si> 		; Capture mouse to Window
	pop	edi
	test	byte ptr [Anchor],10000000b	; Selection in half stared state?
	jnz	short mdn1			; Yes, just start
    ;
    ; Check for SHIFT-Mouse Down "continue previous selection" command
    ;
	push	edi			; save mouse co-ords
	call	ResetMouseDown		; Reset selection flags
	pop	edi
	mov	[MouseDown],MOUSEDOWNMOUSE ; mouse mode selection
	call	CheckShift		; SHift key down?
	js	MouseMove		; Yes, this is a continue
mdn1:
	push	edi			; Cannot rely on windows saving high 16 bits
	call	ClearSelection		; Clear any old selection
	cCall	SetCapture,<hTTYWnd>	; ClearSelection may reset this
	pop	edi
	mov	[MouseDown],MOUSEDOWNMOUSE ; mouse mode selection
	call	StartSelection		; Start a new one
	call	ReturnKeyBrd		; Redo this to make sure. ClearSelection
					;    will restore focus if a selection
					;    was in progress.
	errn$	MySetFocus		; Fall into MySetFocus
;**
;
; MySetFocus - Set focus to this app
;
; ENTRY:
;	DS = Data of app that wants focus
; EXIT:
;	App given focus
;	AX = DX = 0
; USES:
;	C standard
;
MySetFocus:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cCall	SetFocus,<hTTYWnd>  ; get the input focus
	jmp	Okay

;**
;
; TTYsyschar - Handler for SYS key messages
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	Key handled
; USES:
;	C standard
;
TTYsyschar:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	bx,VK_MENU
	call	CheckKeyState		; is ALT key down?
	js	short ChkAltKeys3	; YES, check ALT keys
    ;
    ; Check for ENTER while ICONic (Restore accelerator)
    ;
	cmp	cx,VK_RETURN		; ENTER?
	jne	short TTYchar		; NO, normal key
	cmp	[fIcon],SIZEICONIC	; Are we ICONIC?
	je	TTYdefault		; Yes
	cmp	[fIcon],SIZEPHYSWAKEUP	; Are we ICONIC (alternate)?
	je	TTYdefault		; Yes
	jmp	short TTYchar

ChkAltKeys3:
	cmp	cx,VK_SPACE		; ALT space?
	jnz	short TTYchar		; No
	bt	[pifW386Flags],fALTSPACEdisBit	; Disabled in this app?
	jnc	TTYdefault		; No, do default
	errn$	TTYchar 		; Fall into TTYchar
;**
;
; TTYchar - Handler for key messages
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	If in Scroll or Select mode, handle approp to that mode
;	Else generate key data for TTYascii message to follow
;	DX = AX = 0
; USES:
;	C standard
;
TTYchar:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	jmp	Okay		; Ignore this message

;**
;
; CheckChar CheckChar2 - Check for interesting chars
;
; ENTRY:
;	CX is virtual key
; EXIT:
;	CheckChar
;	    Zero set if CX is VK_ESCAPE, VK_RETURN, or ^C
;	CheckChar2
;	    Zero set if CX is VK_ESCAPE, or ^C
; USES:
;	FLAGS
;
CheckChar:
    assumes ds,nothing
    assumes ss,nothing
    assumes es,nothing
	cmp	cx,VK_RETURN
	jz	short cc1
CheckChar2:
	cmp	cx,VK_ESCAPE
	jz	short cc1
	cmp	cl,"C"		; Possible ^C?
	jnz	short cc1	; No
	push	bx
	push	dx
	mov	bx,VK_CONTROL
	call	CheckKeyState
	js	short cc2	; Control key is down
	or	cx,cx		; Set non zero (CL=="C"), not ^C
cc3:
	pop	dx
	pop	bx
cc1:	ret

cc2:
	xor	dx,dx		; Control key down, Set zero, found ^C
	jmp	short cc3

;**
;
; CheckShift - Return state of shift key
;
; EXIT:
;	BX is return from GetKeyState for SHIFT key
;	Sign bit set
;	    Shift Key is down
;	Sign bit re-set
;	    Shift Key is NOT down
; USES:
;	BX,DX,FLAGS
;
CheckShift:
    assumes ds,nothing
    assumes ss,nothing
    assumes es,nothing
	mov	bx,VK_SHIFT
	errn$	CheckKeyState	; Fall into CheckKeyState
;**
;
; CheckKeyState - Check the Up Down Status of a key
;
; ENTRY:
;	BX = VK_XXX	Virtual key ID of key to check
; EXIT:
;	BX is return from GetKeyState for this key
;	Sign bit set
;	    Key is down
;	Sign bit re-set
;	    Key is NOT down
; USES:
;	BX,DX,FLAGS
;
CheckKeyState:
    assumes ds,nothing
    assumes ss,nothing
    assumes es,nothing
	push	eax
	push	ecx
	push	es
	push	esi		; Cannot rely on windows to save high 16 bits
	push	edi
	cCall	GetKeyState,<bx>
	mov	bx,ax
	or	bx,bx		; is the key down?
	pop	edi
	pop	esi
	pop	es
	pop	ecx
	pop	eax
	ret


;**
;
; GetShiftState - Build Shift state register for current Windows
;		  SHIFT state
;
; ENTRY:
;	None
; EXIT:
;	EDX = Shift state
; USES:
;	ALL BUT SI,DI,SS,SP (C Stndrd)
;
GetShiftState:
    assumes ds,nothing
    assumes ss,nothing
    assumes es,nothing
    ;
    ; Build modifier state
    ;
	cCall	GetKeyState,<VK_CAPITAL>
	and	ax,1000000000000001B
	shr	ah,1		; Depressed bit to bit 14
	shl	al,6		; Toggle bit to bit 6
	xor	dx,dx
	or	dx,ax		; Set Bit 14, Caps lock depressed
				; Set Bit 6,  Caps lock Active
	push	dx
	cCall	GetKeyState,<VK_OEM_NUMBER>
	and	ax,1000000000000001B
	shr	ah,2		; Depressed bit to bit 13
	shl	al,5		; Toggle bit to bit 5
	pop	dx
	or	dx,ax		; Set Bit 13, Num Lock depressed
				; Set Bit 5,  Num Lock Active
	push	dx
	cCall	GetKeyState,<VK_OEM_SCROLL>
	and	ax,1000000000000001B
	shr	ah,3		; Depressed bit to bit 12
	shl	al,4		; Toggle bit to bit 4
	pop	dx
	or	dx,ax		; Set Bit 12, Scroll Lock depressed
				; Set Bit 4,  Scroll Lock Active
	push	dx
	cCall	GetKeyState,<VK_MENU>
	and	ah,10000000B
	shr	ah,4		; Depressed bit to bit 3
	pop	dx
	or	dl,ah		; Set Bit 3, ALT shift depressed

	push	dx
	cCall	GetKeyState,<VK_CONTROL>
	and	ah,10000000B
	shr	ah,5		; Depressed bit to bit 2
	pop	dx
	or	dl,ah		; Set Bit 2, CTRL shift depressed

	push	dx
	cCall	GetKeyState,<VK_SHIFT>
	and	ah,10000000B
	shr	ah,6		; Depressed bit to bit 1
	pop	dx
	or	dl,ah		; Set Bit 1, Left shift depressed
	movzx	edx,dx
	ret


;**
;
; TTYsysKeyUp - Handler for WM_SYSKEYUP message
;
;    A SYS key is going up, the only key we are interested in is ALT.
;
; ENTRY:
;	SS = DS = Data of app key is directed to
;	CX = wParam from Windows Key message (Windows Virtual key that went up)
;		(SYS key in this case)
;	EDI = lParam from Windows Key message (EDI High 16 = Scan code for the key)
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	DX = AX = 0 if we processed message
;	Else through DefWindowProc
; USES:
;	ALL but DS,SS,BP
;
TTYsysKeyUp:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Remember that when we are ICONIC, ALL key messages that try to come to
    ;	us are SYSKEY messages even if ALT isn't down
    ;
	cmp	cx,VK_ESCAPE		; CTRL ESC?
	jnz	short NotCtrlEsc1	; No
	mov	bx,VK_CONTROL
	call	CheckKeyState		; is CTRL key down?
	jns	short NotCtrlEsc1	; NO, Not Ctrl ESC
    ;
    ; NOTE: On CTRL ESC must not be SHIFTED or ALTED
    ;
	mov	bx,VK_MENU
	call	CheckKeyState		; is ALT key down?
	js	short NotCtrlEsc1	; Yes, Not Ctrl ESC
	mov	bx,VK_SHIFT
	call	CheckKeyState		; is ALT key down?
	js	short NotCtrlEsc1	; Yes, Not Ctrl ESC
	bt	[pifW386Flags],fCTRLESCdisBit  ; Disabled in this app?
	jnc	TTYdefault		; No, default handler
NotCtrlEsc1:
	mov	bx,VK_MENU
	call	CheckKeyState		; is ALT key down?
	js	short ChkAltKeys2	; YES, check ALT keys
    ;
    ; Check for ENTER while ICONic (Restore accelerator)
    ;
	cmp	cx,VK_RETURN		; ENTER?
	jne	short TTYKeyUp		; NO, normal key
	cmp	[fIcon],SIZEICONIC	; Are we ICONIC?
	je	TTYdefault		; Yes
	cmp	[fIcon],SIZEPHYSWAKEUP	; Are we ICONIC (alternate)?
	je	TTYdefault		; Yes
	jmp	short TTYKeyUp

ChkAltKeys2:
	cmp	cx,VK_SPACE		; ALT space?
	jnz	short ChkESC1		; No
	bt	[pifW386Flags],fALTSPACEdisBit	; Disabled in this app?
	jnc	TTYdefault		; No, default handler
ChkESC1:
	cmp	cx,VK_ESCAPE		; ALT ESC?
	jnz	short ChkTAB1		; No
	bt	[pifW386Flags],fALTESCdisBit  ; Disabled in this app?
	jnc	TTYdefault		; No, default handler
ChkTAB1:
	cmp	cx,VK_TAB		; ALT tab?
	jnz	short ChkRETURN1	; No
	bt	[pifW386Flags],fALTTABdisBit  ; Disabled in this app?
	jnc	TTYdefault		; No, default handler
ChkRETURN1:
	cmp	cx,VK_RETURN		; ALT ENTER?
	jnz	short TTYKeyUp		; NO, pass it through
	bt	[pifW386Flags],fALTENTERdisBit	; Disabled in this app?
	jnc	Okay			; No, ignore
	errn$	TTYKeyUp		; Fall into TTYKeyUp
;**
;
; TTYKeyUp - Handler for WM_KEYUP message
;
; ENTRY:
;	SS = DS = Data of app key is directed to
;	CX = wParam from Windows Key message (Windows Virtual key that went down)
;	EDI = lParam from Windows Key message (EDI High 16 = Scan code for the key)
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYKeyUp:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ebx,[StatusFlags]
	test	ebx,Destroyed+fScroll	; Destroyed or scroll going?
	jnz	Okay			; Yes, Ignore key
	bt	ebx,CreatedBit		; Created?
	jnc	Okay			; No, Ignore
	cmp	[MouseDown],MOUSEDOWNKEY ; are we in select mode?
	jz	Okay			; Yes, ignore key
	btr	[StatusFlags],fJustCanKeyBit ; Back end of a key operation?
	jc	short OkayAssign	; Yes, ignore key, assign keyboard
    ;
    ; Do not bother with keys that are part of the shift state
    ;
	cmp	cx,VK_MENU		; ALT key?
	jz	Okay			; Yes
	cmp	cx,VK_CONTROL		; CONTROL key?
	jz	Okay			; Yes
	cmp	cx,VK_SHIFT		; SHIFT key?
	jz	Okay			; Yes
	cmp	cx,VK_CAPITAL		; Caps lock
	jz	Okay			; Yes
	cmp	cx,VK_OEM_NUMBER	; Num lock
	jz	Okay			; Yes
	cmp	cx,VK_OEM_SCROLL	; Scroll lock
	jz	Okay			; Yes
    ;
    ; Set up to send key to app
    ;
	mov	eax,edi
	shr	eax,16
	mov	bx,cx		; Save VK in BX
	mov	cx,di
	mov	ch,al		; ch = scan code, cl = count
	or	ch,10000000B	; High bit set = Up
	jmp	chr3

OkayAssign:
	call	AssignKeybrd
	jmp	Okay

;**
;
; TTYsysKeyDown - Handler for WM_SYSKEYDOWN message
;
; ENTRY:
;	SS = DS = Data of app key is directed to
;	CX = wParam from Windows Key message (Windows Virtual key that went down)
;		(SYS key in this case)
;	EDI = lParam from Windows Key message (EDI high 16 = Scan code for the key)
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	DX = AX = 0 if we processed message
;	Else through DefWindowProc
; USES:
;	ALL but DS,SS,BP
;
TTYsysKeyDown:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Remember that when we are ICONIC, ALL key messages that try to come to
    ;	us are SYSKEY messages even if ALT isn't down
    ;
	cmp	cx,VK_ESCAPE		; CTRL ESC?
	jnz	short NotCtrlEsc2	; No
	mov	bx,VK_CONTROL
	call	CheckKeyState		; is CTRL key down?
	jns	short NotCtrlEsc2	; NO, Not Ctrl ESC
    ;
    ; NOTE: On CTRL ESC must not be SHIFTED or ALTED
    ;
	mov	bx,VK_MENU
	call	CheckKeyState		; is ALT key down?
	js	short NotCtrlEsc2	; Yes, Not Ctrl ESC
	mov	bx,VK_SHIFT
	call	CheckKeyState		; is ALT key down?
	js	short NotCtrlEsc2	; Yes, Not Ctrl ESC
	bt	[pifW386Flags],fCTRLESCdisBit  ; Disabled in this app?
	jnc	TTYdefault		; No, default handler
NotCtrlEsc2:
	mov	bx,VK_MENU
	call	CheckKeyState		; is ALT key down?
	js	short ChkAltKeys	; YES, check ALT keys
    ;
    ; Check for ENTER while ICONic (Restore accelerator)
    ;
	cmp	cx,VK_RETURN		; ENTER?
	jne	short TTYKeyDown	; NO, normal key
	cmp	[fIcon],SIZEICONIC	; Are we ICONIC?
	jz	TTYdefault		; Yes
	cmp	[fIcon],SIZEPHYSWAKEUP	; Are we ICONIC (alternate)?
	jz	TTYdefault		; Yes
	jmp	short TTYKeyDown

ChkAltKeys:
	cmp	cx,VK_SPACE		; ALT space?
	jnz	short ChkESC2		; No
	bt	[pifW386Flags],fALTSPACEdisBit	; Disabled in this app?
	jnc	TTYdefault		; No, default handler
ChkESC2:
	cmp	cx,VK_ESCAPE		; ALT ESC?
	jnz	short ChkTAB2		; No
	bt	[pifW386Flags],fALTESCdisBit  ; Disabled in this app?
	jnc	TTYdefault		; No, default handler
ChkTAB2:
	cmp	cx,VK_TAB		; ALT tab?
	jnz	short ChkRETURN2	; No
	bt	[pifW386Flags],fALTTABdisBit  ; Disabled in this app?
	jnc	TTYdefault		; No, default handler
ChkRETURN2:
	cmp	cx,VK_RETURN		; ALT ENTER?
	jnz	short TTYKeyDown	; NO, pass it through
	bt	[pifW386Flags],fALTENTERdisBit	; Disabled in this app?
	jnc	TTYDoAltENTER		; No, go process it.
					;   Handle this so SendKeys can SEND us
					;   an ALT-ENTER and change our state
	errn$	TTYKeyDown		; Fall into TTYKeyDown
;**
;
; TTYKeyDown - Handler for WM_KEYDOWN message
;
; ENTRY:
;	SS = DS = Data of app key is directed to
;	CX = wParam from Windows Key message (Windows Virtual key that went down)
;	EDI = lParam from Windows Key message (EDI high 16 = Scan code for the key)
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYKeyDown:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ebx,[StatusFlags]
	bt	ebx,DestroyedBit ; Destroyed
	jc	Okay		; Yes, Ignore
	bt	ebx,CreatedBit	; Created?
	jnc	Okay		; No, Ignore
	bt	ebx,fScrollBit	; Scroll going?
	jnc	short key0	; No
    ;
    ; Scroll mode, Cancel mode if CR, ^C, or ESC, other keys do scroll or are
    ;	ignored.
    ;
	call	CheckChar	; CR, ^C, ESC cancel scroll mode
	jnz	short DoScroll	; Other keys go to scroll code to do Scroll
	bts	[StatusFlags],fJustCanKeyBit ; Ignore following up transition
	call	ClearScroll	; Cancel scroll
	jmp	Okay		; and done

DoScroll:
	call	DoScrollCommand ; Other keys go to scroll code to do Scroll
	jnc	Okay		; Key was valid
	jmp	chr9D		; Bad key, hoot

key0:	cmp	[MouseDown],MOUSEDOWNKEY ; are we in select mode?
	jnz	chr2		; no
    ;
    ; Have selection in progress
    ;	^C or ESC cancels selection
    ;	CR renders the selection
    ;	Other keys extend selection or are ignored
    ;
	call	CheckChar	; ENTER, ^C, or ESC?
	jnz	short DoSel	; nope, Process selection
	bts	[StatusFlags],fJustCanKeyBit ; Ignore following up transition
	cmp	cx,VK_RETURN	; was the key ENTER
	jnz	OkayC		; no, clear selection and return
    ;
    ; Save the current selection
    ;
	jmp	TTYCopy

DoSel:
    ;
    ; Ignore any transitions on the ALT, CTRL, SHIFT, CAPS LOCK, SCROLL LOCK,
    ;	and NUM LOCK keys
    ;
	cmp	cx,VK_CONTROL
	jz	Okay
	cmp	cx,VK_SHIFT
	jz	Okay
	cmp	cx,VK_MENU
	jz	Okay
	cmp	cx,VK_CAPITAL
	jz	Okay
	cmp	cx,VK_OEM_NUMBER
	jz	Okay
	cmp	cx,VK_OEM_SCROLL
	jz	Okay
	push	cx
	call	TrackMCaret
	pop	cx
    ;
    ; Check for a valid key for this mode
    ;
	cmp	cx,VK_RIGHT	; Is it?
	jz	short key20	; Yes, ok
	cmp	cx,VK_LEFT	; Is it?
	jz	short key20	; Yes, ok
	cmp	cx,VK_DOWN	; Is it?
	jz	short key20	; Yes, ok
	cmp	cx,VK_UP	; Is it?
	jnz	chr9D		; No hoot at user
key20:
    ;
    ; We are doing a Selection
    ;
	call	CheckShift	; return shift state in flags and bx
	mov	di,cx
	mov	cx,bx		; Save shift state in CX
	mov	ax,0		; Assume from start DO NOT XOR!!!!!!!
	jns	short key1	; if shift key up, move start
	inc	ax		; Else move from last endpoint
    ;
    ; We are setting the selection, No Mcaret
    ;
	cmp	[mCaretX],-1	; Do we have a cursor?
	jz	short key2	; no, correct
	push	cx
	push	ax
	cCall	DestroyCaret
	mov	[mCaretX],-1	; No MCaret
	mov	[mCaretY],-1
	pop	ax
	pop	cx
	jmp	short key2

    ;
    ; We are setting the start end point
    ;
key1:
	cmp	[mCaretX],-1	; Do we have a cursor?
	jnz	short key2	; Yes, above track is all we needed
	push	cx
	push	ax
	push	edi
	cmp	byte ptr [Anchor],-1	; selection started?
	jz	short key6		; no
	test	byte ptr [Anchor],80h	; Do we need to re-invert screen?
	jnz	short key6		; no, selection never got going
    ;
    ; "Un" invert the inverted selection
    ;
	call	FlipSelection
key6:	mov	byte ptr [Anchor],-1	; No selction going
    ;
    ; Start at the display origin
    ;
	mov	dx,[VisiRow]
	mov	[mCaretY],dx
	mov	ax,[VisiCol]
	mov	[mCaretX],ax
    ;
    ; Tell grabber about it
    ;
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	BeginSelection,<pPntStruc,dx,ax>
    ;
    ; Create the mCaret
    ;
	mov	ax,-1		; Real Create
	call	CreateMCaret
	pop	edi
	pop	ax
	pop	cx
key2:
	xor	dx,dx		; Assume to right
	cmp	di,VK_RIGHT	; Is it?
	jz	short chr6	; Yes, set new selection
	inc	dx		; no, assumption wrong
	cmp	di,VK_LEFT	; Is it?
	jz	short chr6	; Yes, set new selection
	inc	dx		; no, assumption wrong
	cmp	di,VK_DOWN	; Is it?
	jz	short chr6	; Yes, set new selection
	inc	dx		; no, assumption wrong, Must be UP
chr6:
	push	cx
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	KeySelection,<pPntStruc,ax,dx>
	pop	cx		; Recover Shift State
    ;
    ; Org location onto screen
    ;
	sub	ax,[VisiCol]
	sub	dx,[VisiRow]
	movzx	edi,ax		; Make it look like mouse
	shl	edx,16
	or	edi,edx
    ;
    ; If SHIFT, extend, else restart at indicated location
    ;
	or	ch,ch		; Shift key up?
	jns	TTYSelect2	; Yes, handle via TTYSelect2
	call	ExtendSelection ; Extend the selection to new endpoint
	jmp	Okay		; All done

    ;
    ; If we have an active selection (must be mouse type), clear
    ;	it with ESC or ^C, COPY with ENTER.
    ;
chr2:
	cmp	byte ptr [Anchor],-1	; active selection?
	jz	short chr4		; no, normal key to app
	call	CheckChar2		; ESC or ^C ?
	jnz	short chr4a		; no, check for ENTER
	bts	[StatusFlags],fJustCanKeyBit ; Ignore following up transition
	bt	[StatusFlags2],fOldMouseWayBit
	jc	SHORT Be30Mouse0
	bts	[StatusFlags2],fWinMouseBit  ; Mouse for dos app
Be30Mouse0:
	call	ClearSelection		; Clear selection
	jmp	Okay

chr4a:
	cmp	cx,VK_RETURN		; was the key ENTER
	jnz	short chr4		; no, normal key to app
    ;
    ; Save the current selection
    ;
	bts	[StatusFlags],fJustCanKeyBit ; Ignore following up transition
	jmp	TTYCopy

    ;
    ; Do not bother with keys that are part of the shift state
    ;
chr4:
	cmp	cx,VK_MENU		; ALT key?
	jz	Okay			; Yes
	cmp	cx,VK_CONTROL		; CONTROL key?
	jz	Okay			; Yes
	cmp	cx,VK_SHIFT		; SHIFT key?
	jz	Okay			; Yes
	cmp	cx,VK_CAPITAL		; Caps lock
	jz	Okay			; Yes
	cmp	cx,VK_OEM_NUMBER	; Num lock
	jz	Okay			; Yes
	cmp	cx,VK_OEM_SCROLL	; Scroll lock
	jz	Okay			; Yes
	mov	eax,edi
	shr	eax,16
	mov	bx,cx			; Save VK in BX
	mov	cx,di
	mov	ch,al			; ch = scan code, cl = count
	and	ch,01111111B		; High bit clear = Down
chr3:
	test	[StatusFlags],Terminate+Destroyed ; has the task terminated or is it destroyed?
	jnz	Okay			; yes, just ignore keys, no beep
	bt	[StatusFlags],CreatedBit  ; Created?
	jnc	Okay			; No, Ignore
	test	[StatusFlags],fPasting+fScroll+fSelect	; Reasonable time?
	jnz	short HootIfDown	; No
	cmp	[MouseDown],MOUSEDOWNKEY  ; Reasonable time?
	jz	short HootIfDown	; No
	cmp	byte ptr [Anchor],-1	; Reasonable time?
	jnz	short HootIfDown	; No
	push	cx
	call	GetShiftState
	pop	cx
    ;
    ; If we are about to simulate an int into this VM but we are still
    ;	waiting for the back end of a cancel, cancel out the wait and GO.
    ;
	btr	[StatusFlags],fJustCanKeyBit ; Back end of a key operation?
	jnc	short DoKey		; No, go ahead with key
	call	AssignKeybrd		; Recover focus if approp
DoKey:
	movzx	ecx,cx
	mov	ebx,[ThisVM]
	mov	eax,VKD_Force_Key
	call	[VKDCallAddr]
	jnc	Okay
HootIfDown:
	test	ch,10000000B		; Down?
	jnz	Okay			; No, just ignore
chr9D:
	call	Beep			; Tell user his key is gone when he
	jmp	Okay			;	presses it


;**
;
; Beep - Hoot the Hooter
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	All but DS,SS,BP,SI,DI (C standard)
;
Beep:
    assumes ds,nothing
    assumes ss,data
    assumes es,nothing
	cCall	MessageBeep,<MB_OK+MB_ICONEXCLAMATION>	; beep the speaker
	ret


;**
;
; TrackCursorVert - Make sure the cursor is on screen Vertically
;
;    This routine tracks the app cursor in the Verticle direction.
;
; ENTRY:
;	DS = Data
; EXIT:
;	Window may be scrolled so cursor location is on screen
; USES:
;	All but DS,SS,BP
;
TrackCursorVert:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	xor	cx,cx		; Track Vert only
	jmp	short TrackShare


;**
;
; TrackCursor - Make sure the cursor is on screen
;
;    This routine tracks the app cursor. We call this as the user types keys
;	to the app so that the user can see what he's typing.
;
; ENTRY:
;	DS = Data
; EXIT:
;	Window may be scrolled so cursor location is on screen
; USES:
;	All but DS,SS,BP
;
TrackCursor:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	cx,1		; Track Horiz. and Vert.
TrackShare:
	push	cx
	mov	bx,dataOffset lpPS
	regptr	pPntStruc,ds,bx
	cCall	CursorPosit,<pPntStruc>
	pop	cx
    ;
    ; DX,AX = (Y,X) screen coord of lower left of cursor
    ;
	inc	dx		; No cursor (DX = -1)?
	jz	short TCr	; yes, done
	dec	dx
    ;
    ; Round this position for RowCol Track
    ;
	push	dx
	cwd
	div	[PCharWidth]
	mul	[PCharWidth]
	mov	dx,ax
	pop	ax
	push	dx
	cwd
	div	[PCharHeight]
	mul	[PCharHeight]
	mov	dx,ax
	pop	ax
	call	TrackRowCol	; Track this position
TCr:
	ret
;**
; SetEventMask
; Entry: CX = current button state
; Exit: BX = event mask...
; USES: AX,BX
SetEventMask proc near
	mov	bx,[Button_State]	; old state
	mov	ax,bx			; save
	xor	bl,cl			; changed buttons
	not	al			; what was not pressed before
	and	al,cl			; al = newly pressed 0000 0111B
	xor	bl,al			; bl = newly released 0000 0111B
	mov	ah,bl			; ah = newly released buttons
	xor	bx,bx
	test	al,1			; lDn?
	jnz	SHORT LDn
	test	ah,1			; no lDn, lUp?
	jz	SHORT LDone		; no
	or	bx,0100B		; lUp
	jmp	SHORT LDone
LDn:
	or	bx,010B
LDone:
	test	al,2
	jnz	SHORT RDn
	test	ah,2
	jz	SHORT RDone
	or	bx,010000B
	jmp	SHORT RDone
RDn:
	or	bx,01000B
RDone:
	and	al,0100B
	jnz	SHORT MDn
	and	ah,0100B
	jz	SHORT MDone
	or	bx,01000000B
	jmp	SHORT MDone
MDn:
	or	bx,0100000B
MDone:
	or	bx,1			; always movement
	ret
SetEventMask endp


LimitXY proc near
	or	di,di
	js	SHORT FoundLeftXLimit
	cmp	di,ScrWidth
	jbe	SHORT FoundXLimit
	mov	di,ScrWidth
	jmp	SHORT FoundXLimit
FoundLeftXLimit:
	xor	di,di
FoundXLimit:
	rol	edi,16
	or	di,di
	js	SHORT FoundTopYLimit
	cmp	di,ScrHeight
	jbe	SHORT FoundYLimit
	mov	di,ScrHeight
	jmp	SHORT FoundYLimit
FoundTopYLimit:
	xor	di,di
FoundYLimit:
	rol	edi,16

	ret
LimitXY endp

;**
; InformVmd(event)
;  Updates the (X,Y) coords of the mouse and passes the event if
;  Text mode: (change in mouse pos) || (change in buttonstate)
;  Graphics mode, always...
; Entry: 
;	NOTE that this thing uses both stack and register calling
;	convention...
; 	EDI = mouse positions
;	CX = Button state...
;	event = 1, if change in button state else 0 (mouse move)
; Exit: None
; Uses: flags, 
;

cProc InformVmd,<NEAR,PUBLIC,PASCAL>,<eax,edx,ecx,ebx,esi>
	parmW	event

	localW	EventMask
cBegin
	assumes	ds,data
	assumes	es,nothing
	assumes	ss,data

	cmp	[VMDCallAddr],0
	jz	skipCall		; get out
	and	cx,013h			; 10h for M, 1 for L, 2 for R
	btr	cx,4			; mbutton?
	jnc	SHORT PSEventSet
	or	cx,4			; mbutton set too
PSEventSet:
	call	SetEventMask		; BX = int_cond mask, CX preserved
	mov	[Button_State],cx
	mov	EventMask,bx
	call	LimitXY
	add	di,[VisiCol]
	rol	edi,16
	add	di,[VisiRow]
	push	bx
	mov	bx,dataOffset WinEXTP
	cCall	TranslateWinToFScreen,<ds,bx>	; translate coordinates...
	pop	bx
	cmp	[gMode],0		; text mode?
	jnz	SHORT DoTextCellLogic	; text mode
	jmp	SHORT PacketXfer
DoTextCellLogic:
	mov	bx,cx			; if new button state
	or	bx,event		; for up/down events...
	mov	eax,edi			; get edi

	xor	dx,dx			; for text modes, all char are 8 pixels?
	div	[pCharHeight]		; in screen coord
	shl	ax,3			; left start? assume all chars 8 x 8
	cmp	ax,[PYPos]
	je	SHORT NO_Change_In_Y	; save change in Y
	mov	[PYPos],ax
	inc	bx			; change

No_Change_In_Y:
	rol	eax,16
	xor	dx,dx
	div	[pCharWidth]		; in screen coord
	shl	ax,3			; assume all chars 8 x 8
	cmp	ax,[PXPos]
	je	SHORT No_Change_In_X	; save changes in X
	mov	[PXPos],ax
	inc	bx			; change

No_Change_In_X:
	rol	eax,16
	mov	edi,eax			; save back?
	or	bx,bx			; change?
	jz	SHORT skipCall		; NO
PacketXfer:
  ;
  ; EDI = (X,Y) motion in pixels relative to full screen coords...
  ;
	mov	cx,EventMask		; event mask
	shl	ecx,16			; in HI(ECX)
	mov	cx,[Button_State]	; mouse button state
	mov	ebx,[ThisVM]		; used by vmd
	mov	ax,1			; call-in convention...
	call	[VMDCallAddr]		; esi put in esi..
	test	ecx,7e0000h		; change in button status ?
	jz	short skipCall		; no
	test	cl,7			; any button down ?
	jz	short ReleaseMouse	; no, must be a release
	cCall	SetCapture,<hTTYWnd>
	jmp	SHORT skipCall
ReleaseMouse:
	cCall	ReleaseCapture
skipCall:
cEnd

sEnd	code
	end
