;-------------------------------------------------------------------------
;
; MODULE TTYMISC.ASM - Helper routines for random things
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
	NOWINMESSAGES	= 1
	NOMDI		= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc
	include wshelloc.inc
	include vmda.inc
	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	GetDC
externFP	DestroyCaret
externFP	CreateCaret
externFP	SetCaretPos
externFP	ShowCaret
externFP	SendMessage
externFP	GetNumTasks

ifdef	DBCS_IME
;External WINNLS APIs
externFP	WINNLSEnableIME
endif

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	TrackRowCol
externNP	TTYClrOwnKbd

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externD 	ThisVM			; VM_HANDLE of this VM
externW 	hTTYWnd 		; Window handle for apps in a Window
externW 	VisiRow 		; Screen origin
externW 	VisiCol
externW 	FullScrHeight		; Full Screen height
externW 	FullScrWidth		; Full Screen width
externW 	mCaretX 		; Screen X coord of Mark Caret
externW 	mCaretY 		; Screen Y coord of Mark Caret
externB 	pifBehavior		; Behavior
externD 	StatusFlags		; Status Bits
externD 	StatusFlags2		; More status flags
externW 	ThisPhysEnt		; Pointer to global table
externW 	fIcon			; Current state
externW 	Anchor			; Flag used in selection logic
externW 	PCharHeight		; Paint font parms
externW 	PCharWidth
externW 	CharHeight		; Default font parms
externW 	CharWidth
externD 	VM1_Handle		; VM1 VM Handle
externB 	CRVMdata		; Create VM data block
externD 	ShellCallAddr		; Address to call shell at

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

externB 	PhysVMTable		; Table of VMs
externB 	PhysVMTableEnd		; End of table
externW 	GlobalFlags		; Global state flags
externW 	NumOldApps		; Count of old apps

sEnd	cdata

sBegin	code
	assumes cs,code

	public	MyGetDC
	public	GetMouseCoords
	public	SetPos
	public	CreateMCaret
	public	TrackMCaret
	public	DisplayMCaret
	public	AssignKeyBrd
	public	ReturnKeyBrd
	public	ReturnKeyBrdFORCE
	public	SetPhysState
	public	ClearKbOwn
	public	SetVMState
	public	GetVMState
	public	DoShellSetFocus
ifdef	DBCS_IME
	public	EnableIME
endif

;**
;
; CreateMCaret - Create, position, and track the mark caret
;
; ENTRY:
;	AX = -1 if create is actually needed, else just track and position
;	SS = DS = Data of old app to do
;	mCaretX mCaretY indicate status of caret
;	fSelect must be set
;	fFocus or TFocus must be set
; EXIT:
;	Mark caret created, tracked, and positioned
; USES:
;	ALL But DS,SS,BP,SI,DI
;
CreateMCaret:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	inc	ax			; Need to create?
	jnz	short TrackMCaret	; No
	cCall	DestroyCaret		; Destroy the current caret
	cmp	[mCaretX],-1
	jz	short dmc1		; No mark caret
	mov	ax,[PCharWidth]
	mov	bx,[PCharHeight]
	or	ax,ax
	jnz	short dCrtcar
	mov	ax,[CharWidth]
	mov	bx,[CharHeight]
dCrtcar:
	cCall	CreateCaret,<hTTYWnd,0,ax,bx>
	errn$	TrackMCaret		; Fall into TrackMCaret
;**
;
; TrackMCaret - Position, and track the mark caret
;
; ENTRY:
;	SS = DS = Data of old app to do
;	mCaretX mCaretY indicate status of caret
;	fSelect must be set
;	fFocus or TFocus must be set
; EXIT:
;	Mark caret tracked, and positioned
; USES:
;	ALL But DS,SS,BP,SI,DI
;
TrackMCaret:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ax,[mCaretX]
	mov	dx,[mCaretY]
	inc	ax
	jz	short dmc1
	dec	ax
	mov	cx,1			; Want Horz and Vert track
	call	TrackRowCol
	errn$	DisplayMCaret		; Fall into DisplayMCaret
;**
;
; DisplayMCaret - Position the mark caret
;
; ENTRY:
;	SS = DS = Data of old app to do
;	mCaretX mCaretY indicate status of caret
; EXIT:
;	Mark caret positioned
; USES:
;	ALL But DS,SS,BP,SI,DI
;
DisplayMCaret:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fSelectBit
	jnc	short dmc1		; No Mark Caret
	test	[StatusFlags],TFocus+fFocus
	jz	short dmc1		; No focus, No Mark Caret
	mov	ax,[mCaretX]
	mov	bx,[mCaretY]
	inc	ax
	jz	short dmc1		; No Mark Caret
	dec	ax
	sub	ax,[VisiCol]
	sub	bx,[VisiRow]
	cCall	SetCaretPos,<ax,bx>
	cCall	ShowCaret,<hTTYWnd>
dmc1:
	ret

;**
;
; MyGetDC - Get a DC to the old app Window
;
; ENTRY:
;	SS = Data of old app to get a DC for
; EXIT:
;	AX,DI is the handle to a DC
;	SI is Window handle of the owner of the DC
; USES:
;	ALL But DS,ES,SS,BP
;
MyGetDC:
    assumes ds,nothing
    assumes ss,data
    assumes es,nothing
	mov	si,[hTTYWnd]
	cCall	GetDC,<si>
	mov	di,ax		; DC handle to DI
	ret

;**
;
; GetMouseCoords - Convert mouse coords into Screnn coords
;
;
; ENTRY:
;	DS = Data of old app where mouse is
;	EDI HIGH 16 Bits = Mouse Y coord of mouse position to convert (client area coords)
;	EDI LOW 16 Bits = Mouse X coord of mouse position to convert (client area coords)
; EXIT:
;	AX = Screen X coord
;	DX = Screen Y coord
; USES:
;	AX,BX,CX,DX,FLAGS
;
GetMouseCoords:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	ax,di			; get mouse x co-ord
	add	ax,[VisiCol]		; AX is Screen coord
	mov	edx,edi 		; get mouse y co-ord
	shr	edx,16
	add	dx,[VisiRow]		; DX is Screen co-ord
    ;
    ; Make sure not below 0, if so, make 0
    ;
	cmp	ax,0
	jge	short gmx1
	mov	ax,0
gmx1:	cmp	dx,0
	jge	short gmx2
	mov	dx,0
    ;
    ; Make sure not above max, if so, set to max
    ;
gmx2:	mov	cx,[FullScrWidth]
	cmp	ax,cx
	jle	short gmc1
	mov	ax,cx
gmc1:	mov	cx,[FullScrHeight]
	cmp	dx,cx
	jle	short gmc2
	mov	dx,cx
gmc2:	ret

;**
;
; SetPos - Figure new VisiXXX value
;
;    What this routine does is maintain a ratio.
;
;	  Old VisiXXX		  New VisiXXX
;	  --------------------- = ---------------------
;	  Old pix not on screen   New pix not on screen
;
;    This keeps the user looking at about the same piece of his screen
;    when he re-sizes the Window. The inputs to this routine is all of
;    the values except New VisiXXX, so what this routine does is solve the
;    above equation for New VisiXXX.
;
; ENTRY:
;	DI is previous (to new size) value of VisiXXX
;	BX is number of pix (width or height) that would not fit on PREV screen
;	   == 0 if screen was large enough for WHOLE logical screen
;	AX is number of pix (width or height) that will not fit on NEW screen
;	   == 0 if screen is large enough for WHOLE logical screen
;	CX = CharWidth
; EXIT:
;	CX is new value for VisiXXX
; USES:
;	CX,DX,FLAGS
;
SetPos:
    assumes ds,nothing
    assumes ss,nothing
    assumes es,nothing
	or	bx,bx		; Was prev display full screen?
	jz	short sp1	; Yes, put him at 0 (top or full left) since
				;     we can't divide by zero.
	cmp	ax,bx		; any change?
	jz	short sp2	; no, return no change
	push	ax
	mul	di		; Mul Old VisiXXX by New Not on screen and...
	div	bx		; ... divide by Old not on screen, then...
	xor	dx,dx
	div	cx		; ...round down to even mulitple of chars
	mul	cx
	mov	cx,ax
	pop	ax
	ret

sp1:	xor	cx,cx		; Display org is 0
	ret

sp2:	mov	cx,di		; assume no change
	ret

;**
;
; AssignKeyBrd - Assign keyboard to app if indicated
;
; ENTRY:
;	DS = SS = Data of old app
; EXIT:
;	Keyboard assigned if indicated
;	Physical state bits updated
; USES:
;	FLAGS
;
AssignKeyBrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	eax
	bt	[StatusFlags],fOwnKbdBit; Already own it?
	jc	short AKR		; Yes, done
	bt	[StatusFlags],CreatedBit; must exist
	jnc	short AKR
	bt	[StatusFlags],fActiveBit; must be active
	jnc	short AKR
    ;
    ; Must not be in select mode, not be terminated,
    ;	not be suspended, not be in scroll mode, not be destroyed,
    ;	not be dialoging, not be moving or sizing.
    ;	not be in the middle of Alt-SPACE or Alt-ENTER
    ;	not be waiting for back end of cancel key operation
    ;
	test	[StatusFlags2],fDoingSizeMove
	jnz	short AKR
	test	[StatusFlags],fSelect+Terminate+Suspended+fScroll+Destroyed+fDialog+fSwitchBack+fJustCanKey
	jnz	short AKR
	cmp	byte ptr [Anchor],-1	; Mouse Selection?
	jnz	short AKR		; Yes
	bt	[StatusFlags],fWindowedBit ; Full screen?
	jc	short WindApp		; No
    ;
    ; Full Screen apps must be "temporarily" non-Iconic
    ;
	cmp	[fIcon],SIZEICONIC	; ICONIC?
	jz	short AKR		; Yes, I should already have the Focus
	mov	[fIcon],SIZEICONIC	; Set me ICONIC
	jmp	short SetOwn		; Give me the focus

    ;
    ; Window VM must have the Focus, SwitchBack bit must be clear
    ;
WindApp:
	bt	[StatusFlags],fFocusBit
	jnc	short AKR		; Don't have focus
SetOwn:
	bts	[StatusFlags],fOwnKbdBit  ; I now own it
	push	ebx
	push	ecx
	push	edx
	mov	ebx,[ThisVM]
KeyBrdShare:
	push	esi
	push	edi
	or	ebx,ebx
	jz	short SkipIt2
	call	DoShellSetFocus
SkipIt2:
	pop	edi
	pop	esi
	pop	edx
	pop	ecx
	pop	ebx
AKR:
	call	SetPhysState		; Set phys bits
	pop	eax
	ret

;**
;
; DoShellSetFocus - Set the focus to the indicated VM
;
; ENTRY:
;	EBX = VM handle to set focus to
; EXIT:
;	SHELL_Set_Focus call made
; USES:
;	ALL but segs BP
;
DoShellSetFocus:
    assumes ds,nothing
    assumes ss,data
    assumes es,nothing
	push	es
	push	ebx
	cCall	GetNumTasks
	pop	ebx
	mov	cx,SEG _CDATA
	mov	es,cx
    assumes es,cdata
	sub	ax,[NumOldApps] 	; Don't count Old apps
	jc	short SetZrCnt
	jz	short DoShCall
	dec	ax			; Don't count SHELL
DoShCall:
	bts	[StatusFlags2],fEverFocusBit
	movzx	ecx,ax
	mov	edx,SHELL_Set_Focus
	call	[ShellCallAddr]
	pop	es
	ret

SetZrCnt:
	xor	ax,ax
	jmp	short DoShCall

;**
;
; ReturnKeyBrd - Assign keyboard to Windows if I currently have it
;
; ENTRY:
;	DS = SS = Data of old app
; EXIT:
;	Keyboard assigned to Windows
;	Physical state bits updated
; USES:
;	FLAGS
;
ReturnKeyBrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	eax
	btr	[StatusFlags],fOwnKbdBit
	jnc	short AKR
	push	ebx
	push	ecx
	push	edx
	mov	ebx,[VM1_Handle]	; Return Keyboard to Windows
	jmp	short KeyBrdShare


;**
;
; ReturnKeyBrdFORCE - Assign keyboard to Windows ARBITRARILY
;
; ENTRY:
;	DS = SS = Data of old app
; EXIT:
;	Keyboard assigned to Windows
;	Physical state bits updated
; USES:
;	FLAGS
;
ReturnKeyBrdFORCE:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fOwnKbdBit	; Simple case?
	jc	short ReturnKeyBrd		; Yes
	push	es
	push	edi
	push	esi
	push	edx
	push	ecx
	push	ebx
	push	eax
	mov	ebx,[VM1_Handle]	; Return Keyboard to Windows
	or	ebx,ebx
	jz	short SkipCall1
	call	DoShellSetFocus
SkipCall1:
	call	ClearKbOwn
	pop	eax
	pop	ebx
	pop	ecx
	pop	edx
	pop	esi
	pop	edi
	pop	es
	ret

;**
;
; ClearKbOwn - Find current focus VM and clear his keyboard ownership
;
; ENTRY:
;	DS = SS = Data of old app
; EXIT:
;
; USES:
;	ALL but DS,BP
;
ClearKbOwn:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fOwnKbdBit	; Simple case?
	jnc	short FindHim			; No
	call	TTYClrOwnKbd
	ret

FindHim:
    ;
    ; Find the VM who may have the focus and tell him what we did to him
    ;
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	mov	di,cdataOffset PhysVMTable
Lloopxa:
	cmp	di,cdataOffset PhysVMTableEnd
	jae	short ClearDone
	cmp	es:[di.Phys_VM_Whnd],0
	jz	short NextPa
	bt	es:[di.Phys_VM_Flags],fOwnKbdBit
	jc	short GotIta
NextPa:
	add	di,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopxa

GotIta:
	xor	ax,ax
	cCall	SendMessage,<es:[di.Phys_VM_Whnd],WM_USER+3,ax,ax,ax>
    assumes es,nothing
ClearDone:
	ret


;**
;
; SetPhysState - Set state bits in Global segment
;
; ENTRY:
;	DS = SS = Data of old app
; EXIT:
;	State bits updated
; USES:
;	FLAGS
;
SetPhysState:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	es
	push	di
	push	eax
	push	ebx
	push	ecx
	mov	di,SEG _CDATA
	mov	es,di
    assumes es,cdata
	mov	di,[ThisPhysEnt]
	or	di,di
	jz	short SkipSet
	mov	eax,[StatusFlags]
	test	eax,Terminate+Suspended+Destroyed+fDialog+fScroll+fSelect
	jnz	short NotActive
	bt	eax,CreatedBit
	jnc	short NotActive
	bt	eax,fBackgroundBit		; More checking?
	jc	short SetMe			; No
	bt	eax,fWindowedBit		; Full screen?
	jnc	short LookFull			; Yes
	bt	eax,fFocusBit			; non-background Window must have focus
	jnc	short NotActive
SetMe:
	bts	eax,Phys_VM_ActiveBit
	bts	es:[di.Phys_VM_Flags],Phys_VM_ActiveBit
	jmp	short ActiveSet 		; I was already Active

LookFull:
	bt	eax,fOwnKbdBit			; If I am not background, I must have focus
	jnc	short NotActive
	jmp	short SetMe

NotActive:
	btr	eax,Phys_VM_ActiveBit
	btr	es:[di.Phys_VM_Flags],Phys_VM_ActiveBit
ActiveSet:
	mov	es:[di.Phys_VM_Flags],eax
SkipSet:
	pop	ecx
	pop	ebx
	pop	eax
	pop	di
	pop	es
	ret

;**
;
; GetVMState - Get the current VM state -> StatusFlags
;
; ENTRY:
;	DS = SS = Data of old app to get state of
;
; EXIT:
;	StatusFlags Set
;	CRVMdata.VD_FPriority Set
;	CRVMdata.VD_BPriority Set
;
; USES:
;	ALL but DS,BP
;
GetVMState:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	ds
	pop	es			; ES:DI -> Create data
	mov	ebx,[ThisVM]
	mov	edi,dataOffset CRVMdata
	mov	edx,SHELL_Get_VM_State
	call	[ShellCallAddr]
	mov	eax,[di.VD_Flags]
	mov	edx,eax
	and	edx,VD_F_Suspended
	and	eax,VD_F_Exclusive + VD_F_Background + VD_F_Window
	shl	eax,DescSHFT
	or	eax,edx
    ;
    ; Note that we do this in registers then STUFF new StatusFlags.
    ;	We do this to prevent having a Window where there is something
    ;	odd in StatusFlags.
    ;
	mov	ebx,[StatusFlags]		; Get old bits
	and	ebx,NOT (DescMask + Suspended)
	or	ebx,eax
	mov	[StatusFlags],ebx		; Set new bits
	ret

;**
;
; SetVMState - Set a new VM state from StatusFlags
;
; ENTRY:
;	DS = SS = Data of old app to set state of
;	if cx != -1
;	    cx is new foreground priority
;	    dx is new background priority
;
; EXIT:
;	Carry Set
;	    Set failed. Status flags returned to the correct setting
;	Carry clear
;	    State bits updated
; USES:
;	ALL but DS,BP
;
SetVMState:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	dx
	push	cx
	push	ds
	pop	es
	mov	ebx,[ThisVM]
	mov	edi,dataOffset CRVMdata
	mov	edx,SHELL_Get_VM_State
	call	[ShellCallAddr]
	pop	cx
	pop	dx
	inc	cx
	jz	short NoPriChng
	dec	cx
	mov	[di.VD_FPriority],cx
	mov	[di.VD_BPriority],dx
NoPriChng:
	mov	eax,[StatusFlags]		; Get flags
	mov	edx,eax
	and	eax,DescMask			; Mask to shared bits
	shr	eax,DescSHFT
	and	edx,Suspended
.erre SuspendedBit		EQ  VD_F_SuspendedBit
	or	eax,edx
	and	[di.VD_Flags],NOT (VD_F_Exclusive + VD_F_Background + VD_F_Window + VD_F_Suspended)
	or	[di.VD_Flags],eax		; Set new bits
	mov	edx,SHELL_Set_VM_State
	call	[ShellCallAddr]
	jnc	short SVMSDone
	push	ds
	pop	es
	mov	ebx,[ThisVM]
	mov	edi,dataOffset CRVMdata
	mov	edx,SHELL_Get_VM_State
	call	[ShellCallAddr]
	and	[StatusFlags],NOT (fBackground + fExclApp + fWindowed + Suspended)
	test	[di.VD_Flags],VD_F_Exclusive
	jz	short NotExcl
	or	[StatusFlags],fExclApp
NotExcl:
	test	[di.VD_Flags],VD_F_Background
	jz	short NotBack
	or	[StatusFlags],fBackground
NotBack:
	test	[di.VD_Flags],VD_F_Window
	jz	short NotWindow
	or	[StatusFlags],fWindowed
NotWindow:
	test	[di.VD_Flags],VD_F_Suspended
	jz	short NotSusp
	or	[StatusFlags],Suspended
NotSusp:
	stc
SVMSDone:
	ret

ifdef	DBCS_IME
;**
;
; EnableIME - Enable/Disable IME
;
; ENTRY:
;	AX = TRUE  then Enable IME
;	   = FALSE then Disable IME
;	DS = SS = Data of old app
;	SI = Window Handle
;
; EXIT:
;
; USES:
;	FLAGS
;
EnableIME:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	pusha
	cCall	WINNLSEnableIME,<si, ax>
	popa
	ret
endif

sEnd	code
	end
