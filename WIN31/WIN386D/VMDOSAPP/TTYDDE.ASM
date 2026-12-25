;-------------------------------------------------------------------------
;
; MODULE TTYDDE.ASM - Handlers for WM_DDE messages
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;


	.xlist
	include tty.inc
	include wcmacros.inc

	NOGDICAPMASKS	= 1
	NOVK		= 1
	NOWH		= 1
	NOMST		= 1
	NORASTOPS	= 1
	NOMETAFILE	= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc
	include pifoff.inc
	include dde.inc

	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA
createSeg _INIT,INIT,PARA,PUBLIC,CODE
createSeg _PMSEG,PMSEG,PARA,PUBLIC,CODE

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	PostMessage
externFP	GlobalGetAtomName
externFP	AnsiUpper
externFP	GlobalLock
externFP	AnsiToOEM
externFP	SetWindowText
externFP	GlobalUnLock
externFP	GlobalFree
externFP	CreateIcon
IFDEF DDEDEBUG
externFP	OutputDebugString
%OUT ****** DDE DEBUG OUTS ARE ENABLED!!!!!!!!!!!!!!! ******
ENDIF

;-----------------------------------------------
;
; External Grabber Procedures
;

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	Okay

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externW 	hInst			; Instance handle
externW 	hTTYWnd 		; Window handle of app
externB 	pifTitle		; Pointer to program Title
externB 	pifInitialDir		; Initial dir
externD 	StatusFlags		; Status bits
externD 	StatusFlags2		; More Status bits
externW 	MyIcon			; Handle to my icon
externW 	DDESrvArrPtr		; Pointer to DDE server array on WinMain

IFDEF DDEDEBUG

DebStrng1	db	"WOA DDE about "
INSTOFF EQU	$-DebStrng1
		db	"xxxx Recieved Ack",13,10,0
DebStrng2	db	"WOA DDE about xxxx Recieved Ack for initiate, setting server",13,10,0
DebStrng3	db	"WOA DDE about xxxx Recieved data",13,10,0
DebStrng4	db	"WOA DDE about xxxx data for title",13,10,0
DebStrng5	db	"WOA DDE about xxxx data for working dir",13,10,0
DebStrng6	db	"WOA DDE about xxxx data for icon",13,10,0
DebStrng7	db	"WOA DDE about xxxx IGNORING data because conversation terminated",13,10
		db	"    data already set, or error, or use default",13,10,0
DebStrng8	db	"WOA DDE about xxxx Recieved terminate",13,10,0

ENDIF

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

externB 	DDETopic		; The get properties topic
externB 	DDEIcItem		; The get icon item name
externB 	DDETtItem		; The get title item name
externB 	DDEWdItem		; The get working dir item name

sEnd	cdata

sBegin	code
	assumes cs,code

	public	TTYDDEAck
	public	TTYDDEData
	public	TTYDDETerm

;**
;
; TTYDDEAck - Handler for WM_DDE_ACK
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message  (hWnd of server if Initiate)
;	EDI = lParam from message  (Ack atom handles)
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	AX = DX = 0
; USES:
;	All but DS,BP,SS
;
TTYDDEAck:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; This is either an ACK to the Initiate, or to the Request. If
    ;	Initiate, set responding SHELL DDE Server up in DDESrvArrPtr
    ;	array. If request, just ignore. The difference between these
    ;	two cases is detected by looking at the ATOM text of the
    ;	atom handle in the high word of lParam. If it is "AppProperties",
    ;	this is an Initiate Ack, if it is not it is a Request
    ;	Ack. NOTE that all we need to do is test for "AppProperties", since
    ;	Initiate is the only case we have to do anything for.
    ;
IFDEF DDEDEBUG
	pushad
	push	es
	push	ds
	pop	es
	lea	di,[DebStrng1 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng1
	regptr	Debstrng,ds,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
	sub	sp,32		; Atom buffer
	mov	si,sp
	push	cx		; Save wParam (hWnd of server if initiate)
	cmp	[DDESrvArrPtr],0
	je	short NotInit
	shr	edi,16		; High word Atom handle
	regptr	pAtTxt,ss,si
	cCall	GlobalGetAtomName,<di,pAtTxt,31>
	or	ax,ax
	jz	short NotInit
	push	ax
	cCall	AnsiUpper,<pAtTxt>
	pop	cx
	inc	cx		; Include the NUL
	mov	di,cdataOffset DDETopic
	mov	ax,SEG _CDATA
	mov	es,ax
	cld
	repe	cmpsb
	jne	short NotInit
IFDEF DDEDEBUG
	pushad
	push	es
	push	ds
	pop	es
	lea	di,[DebStrng2 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng2
	regptr	Debstrng,ds,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
	pop	ax		; Hwnd of SHELL DDE Server
	mov	si,[DDESrvArrPtr]
	mov	cx,MAX_DDESERV
FndSpot:
	cmp	word ptr ss:[si],0
	je	short SetSrv
	lea	si,[si+2]
	loop	FndSpot
	jmp	short NotInit2

SetSrv:
	mov	word ptr ss:[si],ax
	jmp	short NotInit2

NotInit:
	pop	cx
NotInit2:
	add	sp,32
	jmp	Okay

;**
;
; TTYDDEData - Handler for WM_DDE_DATA - Data for app ICON, title,
;	       or working DIR
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	AX = DX = 0
; USES:
;	All but DS,BP,SS
;
TTYDDEData:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
IFDEF DDEDEBUG
	pushad
	push	es
	push	ds
	pop	es
	lea	di,[DebStrng3 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng3
	regptr	Debstrng,ds,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
	push	bp
	mov	bp,sp
	sub	sp,32+2+2+2+2

DFlags	equ	word ptr [bp-2]
HAtom	equ	word ptr [bp-4]
HSrv	equ	word ptr [bp-6]
hData	equ	word ptr [bp-8]
AtomBuf equ	byte ptr [bp-(32+2+2+2+2)]

DFIsICON	equ	0000000000000001B
DFIsWkDir	equ	0000000000000010B
DFIsTitle	equ	0000000000000100B

	mov	DFlags,0
	mov	hData,di	; hData
	shr	edi,16		; High word Atom handle
	mov	HAtom,di	; Save Atom handle for possible Ack
	mov	HSrv,cx 	; Save Server hWnd handle for possible Ack
    ;
    ; Validate that this is the correct DDE_DATA
    ;
	lea	si,AtomBuf
	cmp	[DDESrvArrPtr],0
	je	DataDonePFree
	regptr	pAtTxt,ss,si
	cCall	GlobalGetAtomName,<di,pAtTxt,31>
	or	ax,ax
	jz	DataDonePFree
	push	ax
	cCall	AnsiUpper,<pAtTxt>
	pop	cx
	inc	cx		; Include the NUL
	mov	di,cdataOffset DDEIcItem
	mov	ax,SEG _CDATA
	mov	es,ax
	push	cx
	cld
	repe	cmpsb
	pop	cx
	jne	short ChkTitle
	or	DFlags,DFIsICON
IFDEF DDEDEBUG
	pushad
	push	es
	push	ss
	pop	es
	lea	di,[DebStrng6 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng6
	regptr	Debstrng,ss,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
	cmp	[MyIcon],0
	jne	DataDonePFree
	jmp	short DoData

ChkTitle:
	lea	si,AtomBuf
	mov	di,cdataOffset DDETtItem
	push	cx
	cld
	repe	cmpsb
	pop	cx
	jne	short ChkWd
	bt	[StatusFlags2],fTitleDDEBit
	jc	DataDonePFree
	or	DFlags,DFIsTitle
IFDEF DDEDEBUG
	pushad
	push	es
	push	ss
	pop	es
	lea	di,[DebStrng4 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng4
	regptr	Debstrng,ss,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
	jmp	short DoData

ChkWd:
	lea	si,AtomBuf
	mov	di,cdataOffset DDEWdItem
	cld
	repe	cmpsb
	jne	DataDonePFree
	bt	[StatusFlags2],fWkDirDDEBit
	jc	DataDonePFree
	or	DFlags,DFIsWkDir
IFDEF DDEDEBUG
	pushad
	push	es
	push	ss
	pop	es
	lea	di,[DebStrng5 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng5
	regptr	Debstrng,ss,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
DoData:
	cmp	hData,32		; Problem or use default?
	jb	DataDonePFree		; Yes.
	cCall	GlobalLock,<hData>
	mov	cx,ax
	or	cx,dx
	jz	DataDonePProb
	mov	es,dx
	mov	di,ax
	test	DFlags,DFIsTitle+DFIsWkDir
	jnz	short DoTtWd
	push	es
	movzx	bx,es:[di.IDDEDPln]
	movzx	ax,es:[di.IDDEDBPix]
	mov	ecx,es:[di.IDDEDAndBit]
	mov	edx,es:[di.IDDEDXorBit]
    ;
    ; "Relocate" pointers based on lock address of object if segment part
    ;	is 0.
    ;
	ror	ecx,16			; SEG of pointer to low word
	ror	edx,16			; SEG of pointer to low word
	or	cx,cx			; SEG is 0?
	jnz	short NotNr1		; No
	mov	cx,es			; SEG = SEG hData
	ror	ecx,16			; OFFSET to low word
	add	cx,di			; relocate offset
	ror	ecx,16			; SEG back to low word
NotNr1:
	ror	ecx,16			; OFFSET to low word
	or	dx,dx			; SEG is 0?
	jnz	short NotNr2		; No
	mov	dx,es			; SEG = SEG hData
	ror	edx,16			; OFFSET to low word
	add	dx,di			; relocate offset
	ror	edx,16			; SEG back to low word
NotNr2:
	ror	edx,16			; OFFSET to low word
	cCall	CreateIcon,<[hInst],es:[di.IDDEDWid],es:[di.IDDEDHgt],bx,ax,ecx,edx>
	pop	es
	or	ax,ax
	jz	DataDonePFreeLProb
	mov	[MyIcon],ax
	jmp	DataDonePFreeLocked

DoTtWd:
	lea	si,[di.DDEDdata]
	push	di
	push	es
	push	ds
	pop	es
	pop	ds
    assumes es,data
    assumes ds,nothing
	test	DFlags,DFIsTitle
	jz	short SetWkDir
	cmp	byte ptr [si],0 	; No text?
	je	short SetDataDone	; Yes, ignore
	mov	di,dataOffset pifTitle
	mov	cx,PTITLELEN
	cld
CpLp:
	lodsb
	or	al,al
	jz	short CpDn
	stosb
	loop	CpLp
CpDn:
	xor	al,al
	stosb
	bts	[StatusFlags2],fTitleDDEBit
	push	es
	mov	di,dataOffset pifTitle
	regptr	pText,es,di
	cCall	SetWindowText,<[hTTYWnd],pText>
	pop	es
	jmp	short SetDataDone

SetWkDir:
	cmp	byte ptr [si],0 	; No text?
	je	short SetDataDone	; Yes, ignore
	mov	di,dataOffset pifInitialDir
	mov	cx,PATHMAX
	push	si
	cld
ChkLen:
	lodsb
	or	al,al
	jz	short LenOK
	loop	ChkLen
	mov	byte ptr [si],0
LenOK:
	pop	si
	regptr	AnsiBuf,ds,si
	regptr	OemBuf,es,di
	push	es
	cCall	AnsiToOEM,<AnsiBuf,OemBuf>
	pop	es
	bts	[StatusFlags2],fWkDirDDEBit
SetDataDone:
	push	es
	push	ds
	pop	es
	pop	ds
	pop	di
	jmp	short DataDonePFreeLocked

DataDonePFree:
    assumes ds,data
    assumes es,nothing
IFDEF DDEDEBUG
	pushad
	push	es
	push	ds
	pop	es
	lea	di,[DebStrng7 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng7
	regptr	Debstrng,ds,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
	mov	bx,hData
	or	bx,bx			; Use default?
	jz	short DataDoneNoAck	; Yes
	cmp	bx,32			; Problem?
	jb	short DataDonePProb	; Yes.
	cCall	GlobalLock,<bx>
	mov	cx,ax
	or	cx,dx
	jz	short DataDonePProb
	mov	es,dx
	mov	di,ax
DataDonePFreeLocked:
.erre	IDDEDFlags EQ DDEDFlags
	test	es:[di.IDDEDFlags],DDEDFfAckReq
	pushf
	test	es:[di.IDDEDFlags],DDEDFfRelease
	pushf
	cCall	GlobalUnLock,<hData>
	popf
	jz	short DataDoneP
	cCall	GlobalFree,<hData>
DataDoneP:
	popf
	jz	short DataDoneNoAck
	cCall	PostMessage,<HSrv,WM_DDE_ACK,[hTTYWnd],HAtom,0>
DataDoneNoAck:
	add	sp,32+2+2+2+2
	pop	bp
	jmp	Okay

DataDonePProb:
	test	DFlags,DFIsICON
	jz	short DataDoneNoAck
	bts	[StatusFlags2],fIconProbBit
	jmp	short DataDoneNoAck

DataDonePFreeLProb:
	test	DFlags,DFIsICON
	jz	short DataDonePFreeLocked
	bts	[StatusFlags2],fIconProbBit
	jmp	short DataDonePFreeLocked

;**
;
; TTYDDETerm - Handler for WM_DDE_TERMINATE - Unhook a DDE server
;
; ENTRY:
;	DS = Data of app
;	CX = wParam from message (hWnd of server terminating DDE)
;	EDI = lParam from message
;	SI = Window Handle
;	AX = Message number
; EXIT:
;	AX = DX = 0
; USES:
;	All but DS,BP,SS
;
TTYDDETerm:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
IFDEF DDEDEBUG
	pushad
	push	es
	push	ds
	pop	es
	lea	di,[DebStrng8 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng8
	regptr	Debstrng,ds,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
    ;
    ; Terminate the DDE conversation by removing the SHELL DDE Server from
    ;	the DDESrvArrPtr array.
    ;
	mov	si,[DDESrvArrPtr]
	mov	ax,cx			; wParam, hWnd of terminating server
	mov	cx,MAX_DDESERV
	or	si,si
	jz	Okay
FndSrv:
	cmp	word ptr ss:[si],ax
	je	short KillSrv
	lea	si,[si+2]
	loop	FndSrv
	jmp	Okay

KillSrv:
	mov	word ptr ss:[si],0
	jmp	Okay


IFDEF DDEDEBUG

	PUBLIC	PutHexWord
PutHexWord:
    assumes ds,nothing
    assumes ss,nothing
    assumes es,nothing
	mov	cx,4
PHWLp:
	rol	ax,4
	push	ax
	and	al,0Fh
	cmp	al,0Ah
	jae	short PHWHDig
	add	al,'0'
	jmp	short PHWHPutDig

PHWHDig:
	sub	al,0Ah
	add	al,'A'
PHWHPutDig:
	cld
	stosb
	pop	ax
	loop	PHWLp
	ret
ENDIF

sEnd	code

	end
