;-------------------------------------------------------------------------
;
; MODULE TTYSEL.ASM - Code for selecting contents of apps that run in a Window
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
	include vkoem.inc
	include wshelloc.inc
	include vmda.inc
	include grabpnt.inc
	.list

createSeg _CDATA,CDATA,BYTE,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	ReleaseDC
externFP	IntersectRect
externFP	InvertRect
externFP	ExcludeClipRect
externFP	DestroyCaret
externFP	ReleaseCapture

;-----------------------------------------------
;
; External Grabber Procedures
;
externFP	InvertSelection
externFP	MakeSelctRect
externFP	EndSelection
externFP	BeginSelection
externFP	ConsSelecRec
externFP	AdjustInitEndPt

ifdef	DBCS
externFP	AdjustDBCSRect
endif
;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	TTYVscroll
externNP	TTYHscroll
externNP	MyGetDC
externNP	GetMouseCoords
externNP	SetWinText
externNP	ResetWinText
externNP	TTYSetFocus
externNP	SetPhysState
externNP	Okay
externNP	TTYResume
externNP	TTYSuspend
externNP	AssignKeyBrd

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin	data

externD 	ThisVM			; VM Handle for this app
externW 	FullScrHeight		; Full Screen height
externW 	FullScrWidth		; Full Screen width
externW 	PCharHeight		; System font height
externW 	PCharWidth		; System font Width
externW 	VisiRow 		; Row origin of display
externW 	VisiCol 		; Col origin of display
externB 	WinEXTP 		; Extended paint structure
externW 	Anchor			; Flag used in selection logic
externB 	MouseDown		; Storage for mouse state
externW 	prevSelection		; Selection structure

;
; Rectangle for intersection computation
;
externW 	InterRect
externW 	InterLeft
externW 	InterTop
externW 	InterRight
externW 	InterBottom

externW 	WinRect 		; Rectangle structure for main Window
externW 	ScrHeight		; Screen height
externW 	ScrWidth		; Screen width
externW 	mCaretX 		; Screen X coord of Mark Caret
externW 	mCaretY 		; Screen Y coord of Mark Caret
externD 	StatusFlags		; Status flags
externW 	hTTYWnd 		; Window handle of app
ifdef	DBCS
externW 	DBCSRect		; a rectangle structure
endif	; DBCS

sEnd	data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;

sBegin	cdata

sEnd	cdata

sBegin	code
	assumes cs,code

	public	StartSelection
	public	ClearSelection
	public	ExtendSelection
	public	StopSelection
	public	TrackRowCol
	public	ResetMouseDown
	public	FlipSelection
	public	MyInvertSelection
	public	InvertVidSelection
	public	MakeRect
	public	MyInvert
	public	MyInvert2
	public	ConsistRect
	public	OrgSelection

;**
;
; FlipSelection - Invert selection on display
;
;     This call differs from MyInvertSelection in that it creates a DC and
;	makes sure the selection is consistent.
;
; ENTRY:
;	DS = Data of app selection is in
; EXIT:
;	Data in indicated selection is inverted on screen and grabber is
;	     informed
;	Selection structure updated
;	DX,AX (Y,X) is "active" end of selection
; USES:
;	ALL but DS,SS,BP
;
FlipSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	call	ConsistRect		; Make sure we all know what the
					;    selection is
	call	MyGetDC 		; Get a DC, and Window handle
	errn$	MyInvertSelection	; Fall into MyInvertSelection
;**
;
; MyInvertSelection - Invert a selection in the display and inform grabber
;
; ENTRY:
;	DS = Data of app with selection
;	DI = Handle to DC to invert in
;	SI = Window handle of this apps Window
; EXIT:
;	Indicated region inverted on display and grabber is informed
;	DI DC released
;	DX,AX (Y,X) is "active" end of selection
; USES:
;	ALL but DS,SS,BP
;
MyInvertSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	bx,dataOffset WinEXTP
	call	MyInvert		; Invert display region. This call
					;   releases the DC
	errn$	InvertVidSelection	; Fall into InvertVidSelection
;**
;
; InvertVidSelection - Tell grabber we are inverting the selection
;
; ENTRY:
;	DS = Data of app with selection
;	Selection represents region to invert
; EXIT:
;	Grabber informed of inversion
;	DX,AX (Y,X) is "active" end of selection
; USES:
;	ALL but DS,SS,BP
;
InvertVidSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	InvertSelection,<pPntStruc>
	ret

;**
;
; ClearSelection - Clear any selections in progress
;
; ENTRY:
;	DS = Data of app to clear selection for
; EXIT:
;	Any selections cleared
; USES:
;	FLAGS
;
ClearSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cmp	byte ptr [Anchor],-1	; selection started?
	jz	short csl1		; no, all done
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	test	byte ptr [Anchor],80h	; Do we need to re-invert screen?
	jnz	short csl0		; no, selection never got going
    ;
    ; "Un" invert the inverted selection
    ;
	call	FlipSelection
csl0:	mov	byte ptr [Anchor],-1	; No selction going
    ;
    ; Reset Caption text
    ;
	cmp	[MouseDown],MOUSEDOWNKEY ; Was key selection in progress?
	jz	short csl2		; Yes, skip this
	mov	ax,cmSelect
	call	ResetWinText
csl2:
    ;
    ; Tell the grabber about it
    ;
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	EndSelection,<pPntStruc>
    ;
    ; Reset our other selection states
    ;
	call	StopSelection		; Reset other states
    ;
    ; Resume the app if it is not in Scroll mode
    ;
	bt	[StatusFlags],fScrollBit	; In scroll mode?
	jc	short sst12			; Yes, do not resume.....
	call	TTYResume
sst12:
	call	AssignKeyBrd		; May be time for me to get keyboard
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
csl1:	ret

;**
;
; StartSelection -  Start a selection at given mouse position
;
; ENTRY:
;	DS = Data of app selection is for
;	EDI LOW 16 Bits = Mouse X coord of start point (client area coords)
;	EDI HIGH 16 Bits = Mouse Y coord of start point (client area coords)
;	MouseDown = MOUSEDOWNKEY or MOUSEDOWNMOUSE to indicate type of selection
; EXIT:
;	Anchor set to indicate selection
; USES:
;	AX,BX,CX,DX,FLAGS
;
StartSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	call	GetMouseCoords		; Get screen coord of mouse
    ;
    ; Tell grabber about it
    ;
	push	edi
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	BeginSelection,<pPntStruc,dx,ax>
    ;
    ; Suspend the app while selecting so that its display doesn't change
    ;  NOTE THAT IF THIS FAILS THE APPS DISPLAY WILL CONTINUE TO CHANGE
    ;  WHILE SELECTING... Oh Well.....
    ;
	call	TTYSuspend
	pop	edi
    ;
    ; Org the selection rectangle onto the display
    ;
	mov	bx,dataOffset WinEXTP
	call	OrgSelection		; Org the selection onto the display
	mov	[Anchor],0080H		; we just started selection (not
	cmp	[MouseDown],MOUSEDOWNKEY ; Key type selection?
	jz	short SetKeySel 	; Yes
	mov	ax,cmSelect		; Mouse type selection
	jmp	SetWinText		; Prepend text to caption title

SetKeySel:
	bt	[StatusFlags],fSelectBit ; Already in select mode?
	jc	short csl1		; Yes, no caption diddle
	mov	ax,cmMark		; Key type selection
	jmp	SetWinText		; Prepend text to caption title

;**
;
; StopSelection - Stop the selection
;
;    It also releases the capture we set when the user clicked the left
;	mouse button to start the selection.
;
; ENTRY:
;	DS = Data of app to stop selection of
; EXIT:
;	Mouse is reset to "up"
; USES:
;	ALL but DS,SS,BP
;
StopSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cCall	ReleaseCapture			; Release selection capture
	call	ResetMouseDown			; is up
	ret

;**
;
; ExtendSelection - Set new selection endpoint
;
; ENTRY:
;	DS = Data of old app being selected
;	EDI LOW 16 Bits = Mouse X coord of current selection endpoint (client area coords)
;	EDI HIGH 16 Bits = Mouse Y coord of current selection endpoint (client area coords)
; EXIT:
;	Selection structure and display and vid buffer updated for selection
;	IF Mouse is no longer down, Selection is stopped
; USES:
;	ALL but DS,SS,BP
;
ExtendSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cmp	[MouseDown],0			; Is mouse down?
	jz	short StopSelection		; NO, stop the selection
	test	byte ptr [Anchor],80h		; Is selection NUL? (not really started)
	jz	short xds1			; No
    ;
    ; This is the FIRST extension of the selection
    ;
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	AdjustInitEndPt,<pPntStruc,edi>
	mov	di,dx
	shl	edi,16
	mov	di,ax
    ;
    ; Change anchor to indicate we're going.
    ;
	and	byte ptr [Anchor],01111111B	; Selection is now "started"
    ;
    ; Compute the new selection endpoint and update display etc.
    ;
xds1:	call	GetMouseCoords			; Convert mouse coords
	push	ax				; Save new endpoint
	push	dx
    ;
    ; Tell grabber to UN-invert previous selection
    ;
	call	InvertVidSelection
    ;
    ; Save the previous selection so we can intersect it with the new one
    ;
	call	ConsistRect			; First make sure it is correct
	mov	si,dataOffset WinEXTP+SelStruc	; This is where it is
	push	ds
	pop	es
	mov	di,dataOffset prevSelection	; Copy it here
	mov	cx,SIZE TTYSelect
	cld
	rep	movsb				; Copy prev selection to save area
    ;
    ; "Set" the new selection up
    ;
	pop	dx				; Recover new end point
	pop	ax
	mov	di,dataOffset WinEXTP		; New selection at Selection
	call	MakeRect
	jz	short NoWindup			; no new endpoint, just track
    ;
    ; Take the intersection of the new and old selections to set area
    ;	of Window display that needs updating
    ;
	mov	bx,dataOffset WinEXTP+SelStruc+SelctSRect
	mov	cx,dataOffset prevSelection+SelctSRect
	mov	dx,dataOffset InterRect
	regptr	lpSelect,ds,bx
	regptr	lpPrevSelect,ds,cx
	regptr	lpInterRect,ds,dx
	cCall	IntersectRect,<lpInterRect,lpSelect,lpPrevSelect>
    ;
    ; Get a DC to play in
    ;
	call	MyGetDC
    ;
    ; Exclude the intersection of the two selections from any inversion
    ;
	cCall	ExcludeClipRect,<di,InterLeft,InterTop,InterRight,InterBottom>
    ;
    ; Un-invert the region of the Windows display that needs it
    ;
	mov	cx,dataOffset prevSelection+SelctSRect
ifdef	DBCS
	call	InvertDBCSRect		;we have to invert the area row by row
else	; DBCS
	cCall	InvertRect,<di,lpPrevSelect>
endif
    ;
    ; Invert the NEW selection in the video buffer and on the display
    ;	and release the DC, then track the selection end point
    ;
	call	MyInvertSelection		; Frees our DC
	mov	cx,1				; Track both Horiz. and Vert.
	jmp	short TrackRowCol

NoWindup:
    ;
    ; Tell grabber to invert the new selection
    ;
	call	InvertVidSelection
	mov	cx,1				; Track both Horiz. and Vert.
	errn$	TrackRowCol			; Fall into TrackRowCol
;**
;
; TrackRowCol - Update display and scroll bars for current video position
;
;   This routine is used to track an arbitrary screen position (make it
;	visible). It is used to track selection end points, and cursor
;	positions.
;
; ENTRY:
;	DS = Data of old app being tracked
;	DX,AX (Y,X) is "active" point in screen coords
;	CX == 0 if only Vert (DX) position is to be tracked.
; EXIT:
;	Display and scroll bars updated so indicated position is displayed
;		in app Window
; USES:
;	ALL but DS,SS,BP
;
TrackRowCol:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Check screen X position to see if it is on screen
    ;
	sub	ax,[VisiCol]
	jl	short trc1	; Pos is off screen to left
	add	ax,[PCharWidth]
	sub	ax,[ScrWidth]
	jg	short trc1	; Pos is off screen to right
	xor	ax,ax		; Pos is on screen, no adjust needed
    ;
    ; Check screen Y position to see if it is on screen
    ;
trc1:	sub	dx,[VisiRow]
	jl	short trc2	; Pos is off screen to top
	add	dx,[PCharHeight]
	sub	dx,[ScrHeight]
	jle	short trc3	; Pos is on screen, no vert adjust needed
    ;
    ; DX is signed amount pos is off screen (neg off to top, pos off to bottom)
    ;
trc2:	push	ax		; Save horiz adjust value
	push	cx		; Save whether we are tracking Horiz.
	add	dx,[VisiRow]	; Need to scroll window to this location
	mov	di,dx
	mov	cl,SB_THUMBPOSITION
	call	TTYVscroll	; Scroll vertical
	pop	cx
	pop	ax

trc3:	jcxz	short trcx	; Not to track Horiz
	or	ax,ax		; Any horiz adjust needed?
	jz	short trcx	; Nope, done
	add	ax,[VisiCol]	; Need to scroll window to this location
	mov	di,ax
	mov	cl,SB_THUMBPOSITION
	jmp	TTYHscroll	; Scroll horizontal

trcx:	ret

;**
;
; MakeRect - Set new selection rectangle
;
; ENTRY:
;	DS = Data of app selection is in
;	DS:DI -> Selection structure
;	AX is X screen value for selection endpoint
;	DX is Y screen value for selection endpoint
; EXIT:
;	DIRECTION FLAG CLEARED!!!!!!!
;	Selection structure Values for this indicated selection set
;	Zero set if endpoint made no change to selection due to things
;	    like character cell rounding.
; USES:
;	AX,BX,DX,DI,ES,FLAGS
;
MakeRect:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	di
	regptr	pPntStruc,ds,di
	cCall	MakeSelctRect,<pPntStruc,dx,ax>
	pop	bx
	or	ax,ax
	pushf				; save zero setting
	call	OrgSelection		; Org the selection onto the display
	popf
	ret

;**
;
; ConsistRect - Make selction rectangle consistent
;
;   This routine is similar to MakeRect. It differs in that there is no new
;	end point specified. This makes sure that the rectangle in the
;	selection structure agrees with the grabber's idea of where the
;	selection is.
;
; ENTRY:
;	DS = Data of app selection is in
; EXIT:
;	DIRECTION FLAG CLEARED!!!!!!!
;	Selection structure Values for this indicated selection set
; USES:
;	AX,BX,DX,DI,ES,FLAGS
;
ConsistRect:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	bx,dataOffset WinEXTP
	push	bx			; Save as Input
	regptr	pPntStruc,ds,bx
	cCall	ConsSelecRec,<pPntStruc>
	pop	bx			; Recover input to OrgSelection
	errn$	OrgSelection		; Fall into OrgSelection
;**
;
; OrgSelection - "Move" the selection in the paintstructure "onto" the display
;
; ENTRY:
;	DS = data of app selection is in
;	DS:BX -> Extended paint structure
; EXIT:
;	[bx.SelStruc.SelctSRect] moved by subtracting VisiRow and VisiCol
;	    from the points
;	NOTE: The points are SIGNED!!!! and NO range check is done to make sure
;		the points are bounded by the client area.
; USES:
;	AX,FLAGS
;
OrgSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ax,[VisiCol]
	sub	[bx.SelStruc.SelctSRect.rcLeft],ax
	sub	[bx.SelStruc.SelctSRect.rcRight],ax
	mov	ax,[VisiRow]
	sub	[bx.SelStruc.SelctSRect.rcTop],ax
	sub	[bx.SelStruc.SelctSRect.rcBottom],ax
sst5:	ret

;**
;
; ResetMouseDown - Reset mouse state and reset Window caption if doing selection
;
; ENTRY:
;	DS = Data of app to reset
; EXIT:
;	MouseDown = 0
;	fSelect = 0 if MouseDown WAS MOUSEDOWNKEY
;	Caption reset if fSelect was non-zero
; USES:
;	ALL but DS,SS,BP
;
ResetMouseDown:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	al,0			; Mouse down to 0
	xchg	[MouseDown],al
	cmp	al,MOUSEDOWNKEY 	; Was key selection in progress?
	jnz	short RMD20		; No, do resume if approp
	btr	[StatusFlags],fSelectBit ; fSelect to 0
	jnc	short sst5		; Not in mark mode, done
	call	SetPhysState
	mov	[mCaretX],-1		; Reset caret pos to "no caret"
	mov	[mCaretY],-1
	test	[StatusFlags],fFocus+TFocus ; Do we have the focus?
	jz	short rmd1		; No, just reset text
    ;
    ; Destroy the caret we created for mark mode (may already be destroyed)
    ;
	cCall	DestroyCaret
    ;
    ; We have cleared off mark mode and we have the focus
    ;	call TTYSetFocus to get the cursor back on in the right place
    ;	if we have one
    ;
	call	TTYSetFocus
rmd1:
	mov	ax,cmMark
	call	ResetWinText
RMD20:
	ret


;**
;
; MyInvert MyInvert2 - Invert region in Window display
;
; ENTRY:
;	DS = Data of app being inverted
;	DS:BX -> Ext paintstruct with selection
;	For MyInvert2 DS:BX-> an arbitrary screen rectangle to invert
;	DI = Handle to DC to invert in
;	SI = Window handle of owner of the DC
; EXIT:
;	Region inverted, DC released
; USES:
;	ALL but DS,SS,BP,SI,DI (C standard)
;
MyInvert:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	lea	bx,[bx.SelStruc.SelctSRect]
MyInvert2:
ifdef	DBCS
	push	cx
	mov	cx,bx
	call	InvertDBCSRect		    ;invert row by row
	pop	cx
else	; DBCS
	regptr	dsbx,ds,bx
	cCall	InvertRect,<di,dsbx>
endif
	cCall	ReleaseDC,<si,di>
	ret

ifdef	DBCS

;**
;
; InvertDBCSRect - Invert region in Window display 
;
; ENTRY:
;	DS = Data of app being inverted
;	DS:CX-> an arbitrary screen rectangle to invert
;	DI = Handle to DC to invert in
; EXIT:
;	Region inverted
; USES:
;	ALL but DS,SS,BP,SI,DI (C standard)
;
InvertDBCSRect:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	
	mov	bx,dataOffset DBCSRect
	mov	dx,dataOffset WinEXTP
	regptr	lpDBCSRect,ds,bx
	regptr	lpPntStruc,ds,dx
	regptr	lpInvtRect,ds,cx
	xor	ax,ax
	mov	[bx.rcBottom],ax	    ;tell the AdjustDBCSRect to
					    ;start from the first row.
idr0:
	push	dx
	push	cx
	push	bx
;calculate the next DBCS row rectangle bounds(might extend left or right
;side:
; ssssDDDDsDDsssssDDssssssssDDDD    where s is a SBCS char, DD is a DBCS char
;      ^		    ^
;      |L		    |R	    where L is the selection left bound, R the
;				    right bound
; will be transformed to:
; ssssDDDDsDDsssssDDssssssssDDDD
;     ^ 		     ^
;     |L		     |R
;Every time AdjustDBCSRect get called, it advances DBCSRect to next
;available text row.
	cCall	AdjustDBCSRect,<lpPntStruc,lpInvtRect,lpDBCSRect>
	pop	bx
	push	bx
	push	ax
	cCall	InvertRect,<di,lpDBCSRect>  ;invert this row
	pop	ax
	pop	bx
	pop	cx
	pop	dx
	or	ax,ax			;more text row to invert?
	jnz	short idr0		; jmp if yes
idrx:
	ret

endif	; DBCS

sEnd	code
	end
