;-------------------------------------------------------------------------
;
; MODULE TTYCLIP.ASM - Routines for clip board data exchange stuff
;		       Handler for Paste menu command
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
	NORASTOPS	= 1
	NOWM		= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc
	include wshelloc.inc
	include vmda.inc
	include vkdpaste.inc

	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	OpenClipboard
externFP	EmptyClipboard
externFP	SetClipboardData
externFP	CloseClipboard
externFP	OemToAnsi
externFP	AnsiToOem
externFP	GlobalFree
externFP	GetClipboardData
externFP	GlobalSize
externFP	GlobalAlloc
externFP	GlobalLock
externFP	GlobalUnlock
externFP	SetBitmapDimension
externFP	GetBitmapDimension
externFP	CreateBitMap
externFP	GetBitMapBits
externFP	GetObject
externFP	ReleaseDC
externFP	GetDC
externFP	GetDeviceCaps
externFP	GlobalCompact
externFP	OEMKeyScan

;-----------------------------------------------
;
; External Grabber Procedures
;
externFP	RenderSelection
externFP	SetPaintFnt
externFP	BeginSelection
externFP	EndSelection

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	MyLockObject
externNP	MyUnlock
externNP	MyAlloc
externNP	MyAllocDW
externNP	ShowMessage
externNP	ResetMouseDown
externNP	MakeRect
externNP	MyGetDC
externNP	SetWinText
externNP	ResetWinText
externNP	Okay
externNP	OkayResp
externNP	SetVMState
externNP	ReturnKeyBrd
externNP	AssignKeybrd

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin	data

externW 	Anchor		; Flag used in selection logic
externW 	hTTYWnd 	; Window handle of app
externB 	WinEXTP 	; Extended paint structure
externW 	FullScrHeight	; Full Screen height
externW 	FullScrWidth	; Full Screen width
externW 	XMaxCol 	; Max col of screen
externW 	YMaxLine	; Max line of screen
externB 	MouseDown	; Storage for mouse state
externD 	ThisVM		; VM ID for this new app
externD 	StatusFlags	; Status bits
externW 	Handle		; Handle of object alloced with MyAlloc(DW)
externB 	lpPS		; Paint structure
externW 	BMmmWidth	; Variables for grabber call
externW 	BMmmHeight	; Variables for grabber call
externW 	GrabwParam	; wparam to grabber
externD 	GrablParam	; lparam to grabber
externW 	Ring1DSSel	; Alias for WIN386 DS
externD 	ShellCallAddr	; Address to call shell at

sEnd	data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

sEnd	cdata

sBegin	code
	assumes cs,code

	public	TTYPaste
	public	GetSelection
	public	BadAppDataX
	public	TTYIdentClipBrd
	public	TTYOpenClipbrd
	public	TTYEmptyClipbrd
	public	TTYSetClipbrd
	public	TTYGetClipbrdSz
	public	TTYGetClipbrd
	public	TTYCloseClipbrd
	public	TTYCompactClipBrd
	public	TTYGetDeviceCaps
	public	TTYClipBrdAPI

;**
;
; DoDataX - Put data in the clipboard
;
; ENTRY:
;	DS = Data of app placing data (hTTYWnd must be valid)
;	SI = Format of clipboard data
;	DI = Handle of global object containing data
; EXIT:
;	Indicated data placed in clipboard
;	Previous clipboard contents destroyed
; USES:
;	ALL but DS,ES,SS,BP,SI,DI (C standard)
;
DoDataX:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cCall	OpenClipboard,<hTTYWnd> 	; Open the clipboard
	cCall	EmptyClipboard			; Empty it
	cCall	SetClipboardData,<si,di>	; Place our data
	cCall	CloseClipboard			; Close clipboard
	ret

;**
;
; TTYPaste - Perform paste request into old app by sucking out clipboard
;		contents and setting up app data exchange buffer
;
; ENTRY:
;	DS = Data of old app pasting to
;	SI = Window handle of this app
; EXIT:
;	DX:AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYPaste:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	test	[StatusFlags],Terminate+Destroyed+Suspended ; App running?
	jnz	tps3			; No, Ignore
	bt	[StatusFlags],CreatedBit; Created?
	jnc	tps3			; No, Ignore
	bt	[StatusFlags],fPastingBit ; already pasting?
	jc	tps3			; yes, ignore this paste
    ;
    ; Get paste data from clipboard
    ;
	cCall	OpenClipboard,<si>
	cCall	GetClipboardData,<CF_OEMTEXT>
	mov	di,ax
	or	di,di			; Data?
	jz	tps5			; No, nothing to paste
	cCall	GlobalSize,<di> 	; Get size of clipboard data
	shl	edx,16
	mov	dx,ax
	mov	eax,edx
	mov	ecx,SIZE Paste_Rec
	mul	ecx
	or	edx,edx
	jnz	tps7			; WOW what a monster!!!!
    ;
    ; Allocate an object to hold data
    ;
	push	eax			; Save size
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_ZEROINIT,eax>
	pop	ebx			; Size as a dword
	or	ax,ax
	jz	tps7			; Can't get clipboard data
    ;
    ; Set Paste flag, Prepend PASTE to caption, transfer data, and render it into
    ;	OEM form (if approp)
    ;
	bts	[StatusFlags],fPastingBit
	push	ebx			; Save size
	push	ax			; Save local handle
	push	di			; Save Clip Handle
	mov	ax,cmPaste
	call	SetWinText
    ;
    ; For Paste, app must be in background mode
    ;	We do this here because this is after all of the error checking is done
    ;
	btr	[StatusFlags],fRestFgrndBit	; Assume OK
	bts	[StatusFlags],fBackgroundBit	; Already background?
	jc	short OKBack			; Yes, happy
	call	ReturnKeyBrd			; Make sure we don't have focus
	bts	[StatusFlags],fRestFgrndBit	; Set Restore needed
	xor	cx,cx
	dec	cx				; Not changing priority
	call	SetVMState
	jnc	short OKBackReAss
    ;
    ; NOTE THAT IN THIS CASE WE ARE PASTING WITHOUT BEING BACKGROUND....
    ;	THIS IS BAD, BUT IT WILL SORT OF WORK. This is better than refusing
    ;	to paste. PM guy puts up Message about why the background set failed.
    ;
	btr	[StatusFlags],fRestFgrndBit	; Set no Restore needed
OKBackReAss:
	call	AssignKeybrd
OKBack:
	pop	di			; Clip handle
	pop	ax			; Local Handle
	push	ax
	cCall	GlobalLock,<ax>
	push	dx			; Segment of Local handle we just allocated
	cCall	GlobalLock,<di> 	; On Return, DX is segment of clipboard
	pop	es			; Segment of object We just allocated
	pop	ax			; Local handle
	pop	ecx			; SIZE
	push	ax			; Argument to GlobalFree below
	push	ax			; Argument to GlobalUnlock below
	push	di			; Argument to GlobalUnlock below
	push	ds
	mov	ds,dx			; Segment of clipboard object
    assumes ds,nothing
	xor	edi,edi 		; ES:EDI -> our local object
	xor	esi,esi 		; DS:ESI -> Clipboard object
	xor	edx,edx 		; Counter for true paste size
TransData:
	cld
	lods	byte ptr ds:[esi]
	cmp	al,0Ah			; Filter out LF
	jne	short DoChar
	cmp	esi,1
	jbe	short DoChar		; if not first char
	cmp	byte ptr ds:[esi-2],0Dh
	je	short IgnChar		; and preceeded by CR
DoChar:
	or	al,al			; If NUL
	jz	short FinishTran	; DONE
	xor	ah,ah
	mov	es:[edi.Paste_Char],al
	push	ecx
	push	edx
	push	esi			; Can't trust windows with 32 bit regs
	push	edi
	push	es
	cCall	OEMKeyScan,<ax> 	; AL is scan code, DX is shift state
	pop	es
	pop	edi
	pop	esi
	mov	es:[edi.Paste_ScanCode],al
	mov	es:[edi.Paste_ShiftState],dx
	pop	edx
	pop	ecx
	inc	edx
	add	edi,SIZE Paste_Rec
IgnChar:
	loop	TransData
FinishTran:
	pop	ds
    assumes ds,data
	mov	ecx,edx 		; ECX is true size
	xor	edi,edi 		; ES:EDI -> our local object
    ;
    ; ES:EDI -> PASTE DATA, ECX is its size in bytes
    ;
	mov	ebx,[ThisVM]
	mov	edx,SHELL_Set_Paste
	call	[ShellCallAddr]
	pushf				; Save carry state
	pop	di			; in DI
    ;
    ; Unlock and free stuff
    ;
	cCall	GlobalUnlock ; ,<ax>	; argument already pushed above
	cCall	GlobalUnlock ; ,<ax>	; argument already pushed above
	cCall	GlobalFree   ; ,<ax>	; argument already pushed above
	push	di			; Recover Carry state
	popf
	jc	short tps7a
tps2:	cCall	CloseClipboard		; Close clipboard
tps3:	xor	ax,ax
	cwd
	ret

gsl3P:
	pop	si
	ret

tps7a:
	btr	[StatusFlags],fPastingBit
	jnc	short tps7		; No paste was going??? Wierd!!!
	mov	ax,cmPaste
	call	ResetWinText
	btr	[StatusFlags],fRestFgrndBit	; Restore?
	jnc	short tps7			; No
	btr	[StatusFlags],fBackgroundBit
    ;
    ; If this SetVMState fails, it is the job of the PM guy who caused the
    ;	failure to message about the reason.
    ;
	mov	cx,0FFFFh
	call	SetVMState
	call	AssignKeyBrd			; Recover focus if approp
tps7:
	mov	ax,msgNoClip
	jmp	short tps8

tps5:
	mov	ax,msgBadPaste
tps8:
	call	ShowMessage
	jmp	short tps2


;**
;
; GetSelection - Store selection (if present) into the Clipboard
;
; ENTRY:
;	DS = SS = Data of app to look for selection in
; EXIT:
;	AX != 0 if success
;	   == 0 if error, or no selection 
; USES:
;	ALL but DS,SI,BP,SS - % Redo this.
;
GetSelection:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

    ;
    ; See if there is a selection to get
    ;
	push	si
	xor	ax,ax		; Set failure return
	cmp	byte ptr [Anchor],-1	; Is there a selection?
	jz	short gsl3P	; No
	test	byte ptr [Anchor],80h	; Is there REALLY a selection
	jnz	short gsl3P	; no, selection never got going

        mov     bx,dataOffset WinEXTP
        regptr  pPntStruc,ds,bx
        cCall   RenderSelection, <pPntStruc, GrabwParam, GrablParam>

    ; if (DX < 0)
    ;         Error
    ; else if (DX = 0)
    ;          No Selection
    ; else if (DX > 0)
    ;         DX = format, (CF_TEXT or CF_BITMAP)
    ;         AX = Handle, <Memory Handle or Bitmap Handle)
        cmp     dx,0
        jle     short GS_Error
	push	dx
	push	ax
        cCall   OpenClipboard, <hTTYWnd>
        or      ax,ax
        jz      short GS_Error1
        cCall   EmptyClipboard
        or      ax,ax
        jz      short GS_Error1
	pop	ax
	pop	dx
	cCall	SetClipboardData, <dx, ax>
        cCall   CloseClipboard
        or      ax,ax
        jz      short GS_Error1
        
        mov     ax,1                   ; return success
        pop     si
        ret

GS_Error1:
IFDEF   DEBUG
	mov	esi,codeOffset ClipBrdFail
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short GS_NoSelection

ClipBrdFail db	   "Clipbrd access failure during grab",0

ENDIF
        jmp     short GS_NoSelection1
GS_Error:
IFDEF   DEBUG
	je	short GS_NoSelection
	mov	esi,codeOffset BadGrabMess
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short GS_NoSelection

BadGrabMess db	   "Strange grabber return on grab",0

GS_NoSelection:
ENDIF
GS_NoSelection1:
        mov     ax,0
	jmp	gsl3P


;**
;
; BadAppDataX - Set up Full Screen VM data exchange
;
; ENTRY:
;	DS = Data of Full Screen VM
; EXIT:
;	Error posted if failure
; USES:
;	ALL but DS,SS,BP
;
BadAppDataX:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	[MouseDown],MOUSEDOWNMOUSE  ; Say mouse is down
    ;
    ; Call the grabber to set parametrs
    ;
	btr	[StatusFlags],fVValidBit ; Flag invalid video state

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
    ; NOTE!!!!!! We do not worry here about the fact that PCharWidth and
    ;	PCharHeight are set to 0 if this is a graphics mode screen. The
    ;	reason is that this is a Full Screen app. It is always ICONIC which
    ;	means it doesn't ever have scroll bars, so the dependancies on
    ;	PCharHeight and PCharWidth in the scroll code don't need to concern
    ;	us.
    ;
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
    ; Render this "selection"
    ;
	call	GetSelection		; Render selection
    ;
    ; Clear the selection
    ;
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	EndSelection,<pPntStruc>
    ;
    ; Reset our other selection states
    ;
	mov	byte ptr [Anchor],-1	; No selction going
	call	ResetMouseDown		; Reset other states
	ret



;
; CALLS FOR OLD APP CLIPBOARD API INTERFACE
;

I2FClipDispatch label	word
	dw	codeOffset TTYIdentClipBrd	; 0
	dw	codeOffset TTYOpenClipbrd	; 1
	dw	codeOffset TTYEmptyClipbrd	; 2
	dw	codeOffset TTYSetClipbrd	; 3
	dw	codeOffset TTYGetClipbrdSz	; 4
	dw	codeOffset TTYGetClipbrd	; 5
	dw	codeOffset TTYNoClipFunc	; 6
	dw	codeOffset TTYNoClipFunc	; 7
	dw	codeOffset TTYCloseClipbrd	; 8
	dw	codeOffset TTYCompactClipBrd	; 9
	dw	codeOffset TTYGetDeviceCaps	; 10

Num2FClipFuncs	equ	(($-I2FClipDispatch)/2)-1

;**
;
; TTYClipBrdAPI - Clipbrd API event
;
;	This is WM_USER+23 message
;
; ENTRY:
;	SS = DS = Data of app grab is for
;	CX = wParam from Windows message AX register of Clipboard API caller
;	EDI = lParam from Windows message event ID
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYClipBrdAPI:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	xor	ch,ch
	cmp	cx,Num2FClipFuncs
	ja	short TTYNoClipFunc
	mov	si,cx
	shl	si,1
	call	[I2FClipDispatch.si]
	movzx	ecx,dx
	shl	ecx,16			; DWORD return in ecx
	mov	cx,ax
	jmp	OkayResp

;**
;
; TTYNoClipFunc -
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	    DX:AX == 0 if error else
; USES:
;	ALL but DS,SS,BP
;
TTYNoClipFunc:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
IFDEF DEBUG
	mov	esi,codeOffset BadClipMess
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short Dxyyz

BadClipMess db	   "Bad Clipboard function in CX ID in EDI",0

Dxyyz:
ENDIF
	xor	ax,ax
	cwd
	ret

;**
;
; TTYIdentClipBrd - Installation check and version stuff
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    AX = Clipboard manager version, AL Major, AH minor
;	    DX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYIdentClipBrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	xor	dx,dx
	mov	ax,OLD_APP_CLIP_VERSION ; Set version
	xchg	ah,al			; Major minor are swapped
	ret

;**
;
; TTYOpenClipBrd - Open the clipboard
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    DX:AX == 0 if error
; USES:
;	ALL but DS,SS,BP
;
TTYOpenClipbrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cCall	OpenClipboard,<hTTYWnd> 	; Open the clipboard
	cwd
	ret

;**
;
; TTYEmptyClipBrd - Empty the clipboard
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    DX:AX == 0 if error
; USES:
;	ALL but DS,SS,BP
;
TTYEmptyClipbrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cCall	EmptyClipboard			; Empty it
	cwd
	ret

;**
;
; TTYSetClipBrd - Set clipboard data
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    DX:AX == 0 if error
; USES:
;	ALL but DS,SS,BP
;
TTYSetClipbrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	movzx	ecx,cx
	mov	edx,SHELL_Get_Clip_Info
	call	[ShellCallAddr]

	enter	SizeClipFrame,0

SizeClipFrame	equ	(24+(SIZE BITMAP))

TargSeg 	equ	 word ptr [bp-2]
TargOff 	equ	dword ptr [bp-6]
TargAddr	equ	fword ptr [bp-6]
TotCnt		equ	dword ptr [bp-10]
SourceSeg	equ	 word ptr [bp-12]
SourceOff	equ	dword ptr [bp-16]
SourceAddr	equ	fword ptr [bp-16]
VirtTargSeg	equ	 word ptr [bp-18]
VirtTargOff	equ	 word ptr [bp-20]
VirtAddr	equ	dword ptr [bp-20]
GObj		equ	 word ptr [bp-22]
wFmt		equ	 word ptr [bp-24]
BMPtr		equ	 byte ptr [bp-24-(SIZE BITMAP)]

	mov	wFmt,dx 		; Save Format
	mov	TotCnt,ecx
	mov	TargOff,esi
	mov	ax,[Ring1DSSel]
	mov	TargSeg,ax
	cmp	wFmt,CF_METAFILEPICT
	jz	short SetMetaSet
	cmp	wFmt,CF_DSPMETAFILEPICT
	jnz	short SetOK
SetMetaSet:
	mov	ecx,TotCnt
	sub	ecx,(SIZE METAFILEPICT)-2
	mov	TotCnt,ecx
SetOK:
    ;
    ; Try to alloc the object
    ;
	mov	edx,ecx
	shr	edx,16
	mov	ax,cx
	call	MyAllocDW		; dx:ax points at save area (mem just alloced)
	jz	SetFlZ			; failed
	mov	SourceSeg,dx		; Save source segment
	movzx	eax,ax
	mov	SourceOff,eax		; Save source Offset
	cmp	wFmt,CF_METAFILEPICT
	jz	short SetMetaSet2
	cmp	wFmt,CF_DSPMETAFILEPICT
	jnz	short SetLp
SetMetaSet2:
	mov	eax,SIZE METAFILEPICT
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_ZEROINIT+GMEM_DDESHARE,eax>
	or	ax,ax
	jz	SetBitMFl
	mov	GObj,ax
	cCall	GlobalLock,<ax>
	mov	es,dx
	movzx	edi,ax
	lds	esi,TargAddr
    assumes ds,nothing
	mov	ecx,SIZE METAFILEPICT
	cld
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
;******
	db	67h		; 80386 B1 errata #7 workaround
	nop
;******
	push	ss
	pop	ds
    assumes ds,data
	sub	edi,SIZE METAFILEPICT
	mov	ax,[handle]
	mov	es:[edi.mfp_hMF],ax
	cCall	GlobalUnlock,<GObj>
	add	TargOff,(SIZE METAFILEPICT)-2
SetLp:
	mov	ecx,TotCnt
	lds	esi,TargAddr
    assumes ds,nothing
	les	edi,SourceAddr
	cld
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
;******
	db	67h		; 80386 B1 errata #7 workaround
	nop
;******
	push	ss
	pop	ds
    assumes ds,data
	cmp	wFmt,CF_BITMAP
	jz	short SetBitM
	cmp	wFmt,CF_DSPBITMAP
	jz	short SetBitM
	call	MyUnlock		; AX is handle on return
	cmp	wFmt,CF_METAFILEPICT
	jz	short SetMetaM
	cmp	wFmt,CF_DSPMETAFILEPICT
	jnz	short SetBM
SetMetaM:
	mov	ax,GObj 		; Handle of header goes in clipboard
SetBM:
	cCall	SetClipboardData,<wFmt,ax>	; Place our data
	mov	ax,1
SetFl:
	leave
	cwd
	ret

SetFlz:
	xor	ax,ax
	jmp	short SetFl

SetBitM:
	les	edi,SourceAddr
	mov	ax,di
    ;
    ; NOTE!!!!! The FIRST "+4" is for the BM height and width which is tacked
    ;	on. THE SECOND "+4" is because the BITMAP structure has been changed!!!!
    ;	bmBits USED to be a DQ, it has been changed to a DD, but we must not
    ;	effect the clipboard API by changing this size!!!!!
    ;
	add	ax,(SIZE BITMAP)+4+4
	regptr	pBitMap2,es,ax
	xor	cx,cx
	mov	dx,cx
	mov	cl,es:[edi.bmPlanes]
	mov	dl,es:[edi.bmBitsPixel]
	push	es
	cCall	CreateBitMap,<es:[edi.bmWidth],es:[edi.bmHeight],cx,dx,pBitMap2>
	pop	es
	or	ax,ax			; OK?
	jz	short SetBitMFl 	; No
	push	ax			; Save bitmap handle
	add	edi,SIZE BITMAP+4	; Point to the Width field
	cCall	SetBitMapDimension,<ax,es:[edi],es:[edi.2]>
	call	MyUnlock		; AX is handle on return
	cCall	GlobalFree,<ax>
	pop	ax			; Bitmap handle
	jmp	short SetBM

SetBitMFl:
	call	MyUnlock		; AX is handle on return
	cCall	GlobalFree,<ax>
	jmp	short SetFlz

;**
;
; TTYGetClipBrdSz - Get size of clipboard data
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    DX:AX = Size in bytes of clipboard data
;		  == 0 if problem
; USES:
;	ALL but DS,SS,BP
;
TTYGetClipbrdSz:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	movzx	ecx,cx
	mov	edx,SHELL_Get_Clip_Info
	call	[ShellCallAddr]

	enter	SizeClipFrame,0

	mov	wFmt,dx 		; Save Format
	cCall	GetClipboardData,<dx>
	or	ax,ax
	jz	short SzFl
	cmp	wFmt,CF_BITMAP
	jz	short SizeBitM
	cmp	wFmt,CF_DSPBITMAP
	jz	short SizeBitM
	cmp	wFmt,CF_METAFILEPICT
	jz	short SizeMeta
	cmp	wFmt,CF_DSPMETAFILEPICT
	jz	short SizeMeta
	cCall	GlobalSize,<ax>
SzFin:
	leave
	ret

SzFl:
	cwd
	jmp	short SzFin

SizeBitM:
	lea	bx,BMPtr
	regptr	lpBM,ss,bx
	mov	cx,SIZE BITMAP
	cCall	GetObject,<ax,cx,lpBM>
	mov	bx,sp
	cmp	ax,SIZE BITMAP
	jnz	short SzBMFL
	mov	ax,[bx.bmWidthBytes]	; Get width of line
	xor	cx,cx
	mov	cl,[bx.bmPlanes]	; CX is # of planes
	mul	cx			; DX:AX is Width*Planes
	or	dx,dx
	jnz	short HardCase
	mul	[bx.bmHeight]		; DX:AX is Width*Planes*Height=Size
TackStruc:
    ;
    ; NOTE!!!!! The FIRST "+4" is for the BM height and width which is tacked
    ;	on. THE SECOND "+4" is because the BITMAP structure has been changed!!!!
    ;	bmBits USED to be a DQ, it has been changed to a DD, but we must not
    ;	effect the clipboard API by changing this size!!!!!
    ;
	add	ax,(SIZE BITMAP)+4+4	; Tack on size of Bitmap Structure
	adc	dx,0
SzBMDN:
	jmp	short SzFin

HardCase:
	shl	eax,16			; Low 16 of 32 bit result in high 16 of eax
	mov	ax,dx			; High 16 in low 16 of eax
	rol	eax,16			; Swap high low 16, eax is 32 bit result
	movzx	ecx,[bx.bmHeight]
	mul	ecx
	push	ax
	rol	eax,16			; High 16 in low 16 of eax
	mov	dx,ax
	pop	ax
	jmp	short TackStruc

SzBMFL:
	xor	ax,ax
	jmp	short SzFl

SizeMeta:
	mov	GObj,ax
	cCall	GlobalLock,<ax>
	mov	es,dx
	mov	di,ax
	mov	ax,es:[di.mfp_hMF]
	cCall	GlobalSize,<ax>
	add	ax,SIZE METAFILEPICT
	adc	dx,0
	push	ax
	push	dx
	cCall	GlobalUnLock,<GObj>
	pop	dx
	pop	ax
	jmp	SzFin


;**
;
; TTYGetClipBrd - Get contents of clipboard
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    DX:AX == 0 if error
; USES:
;	ALL but DS,SS,BP
;
TTYGetClipbrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	movzx	ecx,cx
	mov	edx,SHELL_Get_Clip_Info
	call	[ShellCallAddr]

	enter	SizeClipFrame,0

	mov	wFmt,dx 		; Save Format
	mov	TargOff,edi
	xor	ax,ax			; Assume failure
	inc	edi			; Can't write into VMs?
	jz	GetFl			; Yes, fail
	dec	edi
	mov	VirtAddr,esi
	mov	ax,[Ring1DSSel]
	mov	TargSeg,ax
	cCall	GetClipboardData,<dx>
	or	ax,ax
	jz	short GetFl
	mov	GObj,ax
	cmp	wFmt,CF_BITMAP
	jz	short GetBitM
	cmp	wFmt,CF_DSPBITMAP
	jz	short GetBitM
	cmp	wFmt,CF_METAFILEPICT
	jz	GetMetaM
	cmp	wFmt,CF_DSPMETAFILEPICT
	jz	GetMetaM
	cCall	GlobalSize,<GObj>
	movzx	ecx,dx
	shl	ecx,16
	mov	cx,ax			; ecx is size in bytes of object
	mov	TotCnt,ecx		; Save size
	cCall	GlobalLock,<GObj>
	mov	SourceSeg,dx		; Save source segment
	movzx	eax,ax
	mov	SourceOff,eax		; Save source Offset
GetLp:
	mov	ecx,TotCnt
	les	edi,TargAddr
	lds	esi,SourceAddr
    assumes ds,nothing
	cld
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
;******
	db	67h		; 80386 B1 errata #7 workaround
	nop
;******
	push	ss
	pop	ds
    assumes ds,data
	cCall	GlobalUnlock,<GObj>
	cmp	wFmt,CF_BITMAP
	jz	short FreObj
	cmp	wFmt,CF_DSPBITMAP
	jnz	short SetRet
FreObj:
	cCall	GlobalFree,<GObj>
SetRet:
	mov	ax,1
GetFl:
	leave
	cwd
	ret

GetBitM:
	lea	esi,BMPtr
	regptr	lpUserBM,ss,si
	mov	cx,SIZE BITMAP
	cCall	GetObject,<GObj,cx,lpUserBM>
	cmp	ax,SIZE BITMAP
	jnz	GtBMFL
	les	edi,TargAddr
	push	edi
	mov	ecx,SIZE BITMAP
	cld
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
;******
	db	67h		; 80386 B1 errata #7 workaround
	nop
;******
	pop	edi
	mov	ax,VirtTargSeg
	mov	cx,VirtTargOff
	mov	word ptr es:[edi.bmBits.2],ax
	mov	word ptr es:[edi.bmBits],cx
    ;
    ; NOTE!!!!! The FIRST "+4" is for the BM height and width which is tacked
    ;	on. THE SECOND "+4" is because the BITMAP structure has been changed!!!!
    ;	bmBits USED to be a DQ, it has been changed to a DD, but we must not
    ;	effect the clipboard API by changing this size!!!!!
    ;
	add	word ptr es:[edi.bmBits],(SIZE BITMAP)+4+4
	add	TargOff,(SIZE BITMAP)+4+4
	push	es
	cCall	GetBitmapDimension,<GObj>
	pop	es
	mov	word ptr es:[edi.((SIZE BITMAP)+4)],ax
	mov	word ptr es:[edi.((SIZE BITMAP)+4).2],dx
	mov	ax,es:[edi.bmWidthBytes]; Get width of line
	movzx	cx,es:[edi.bmPlanes]	; CX is # of planes
	mul	cx			; DX:AX is Width*Planes
	or	dx,dx
	jnz	short HardCase2
	mul	es:[edi.bmHeight]	; DX:AX is Width*Planes*Height=Size
GtBm1:
	mov	cx,dx
	rol	ecx,16
	mov	cx,ax
	mov	TotCnt,ecx		; Save size
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_ZEROINIT+GMEM_DDESHARE,ecx>
	or	ax,ax
	jz	short GtBMFL
	xchg	ax,GObj
	push	ax
	cCall	GlobalLock,<GObj>
	mov	SourceSeg,dx		; Save source segment
	movzx	eax,ax
	mov	SourceOff,eax		 ; Save source Offset
	pop	di
	regptr	lpBits,dx,ax
	cCall	GetBitMapBits,<di,TotCnt,lpBits>
	or	ax,dx
	jz	GetFl
	jmp	GetLp

HardCase2:
	shl	eax,16			; Low 16 of 32 bit result in high 16 of eax
	mov	ax,dx			; High 16 in low 16 of eax
	rol	eax,16			; Swap high low 16, eax is 32 bit result
	movzx	ecx,es:[edi.bmHeight]
	mul	ecx
	push	ax
	rol	eax,16			; High 16 in low 16 of eax
	mov	dx,ax
	pop	ax
	jmp	GtBm1

GtBMFL:
	xor	ax,ax
	jmp	GetFl

GetMetaM:
	cCall	GlobalLock,<GObj>
	les	edi,TargAddr
	movzx	esi,ax
	mov	ds,dx
    assumes ds,nothing
	mov	ecx,(SIZE METAFILEPICT)-2
	cld
	rep	movs byte ptr es:[edi],byte ptr ds:[esi]
;******
	db	67h		; 80386 B1 errata #7 workaround
	nop
;******
	movzx	esi,ax
	mov	ax,[esi.mfp_hMF]
	push	ss
	pop	ds
    assumes ds,data
	xchg	ax,GObj
	cCall	GlobalUnlock,<ax>
	add	TargOff,(SIZE METAFILEPICT)-2
	cCall	GlobalSize,<GObj>
	mov	cx,dx
	rol	ecx,16
	mov	cx,ax
	mov	TotCnt,ecx		; Save size
	cCall	GlobalLock,<GObj>
	mov	SourceSeg,dx		; Save source segment
	movzx	eax,ax
	mov	SourceOff,eax		; Save source Offset
	jmp	GetLp

;**
;
; TTYCloseClipBrd - Close the clipboard
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    AX == 0 if error
; USES:
;	ALL but DS,SS,BP
;
TTYCloseClipbrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cCall	CloseClipboard			; Close the clipboard
	cwd
	ret

;**
;
; TTYCompactClipBrd - Get free memory size
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    AX == 0 if error
;	    DX:AX = Max size possible
; USES:
;	ALL but DS,SS,BP
;
TTYCompactClipBrd:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	movzx	ecx,cx
	mov	edx,SHELL_Get_Clip_Info
	call	[ShellCallAddr]
	cCall	GlobalCompact,<ecx>
	ret

;**
;
; TTYGetDeviceCaps - Get Device Caps
;
; ENTRY:
;	DS = SS = Data of app
;	EDI = Clip Event event ID
;	CX = Function #
; EXIT:
;	DX:AX is return value
;	    AX == 0 if error
;	    else is value for index
; USES:
;	ALL but DS,SS,BP
;
TTYGetDeviceCaps:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	movzx	ecx,cx
	mov	edx,SHELL_Get_Clip_Info
	call	[ShellCallAddr]
	mov	si,dx
	cCall	GetDC,<hTTYWnd>
	or	ax,ax
	jz	short FailCaps
	mov	di,ax		; DC handle to DI
	cCall	GetDeviceCaps,<di,si>
	push	ax
	cCall	ReleaseDC,<hTTYWnd,di>
	pop	ax
FailCaps:
	cwd
	ret


sEnd	code
	end

