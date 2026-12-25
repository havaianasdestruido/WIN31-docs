;-------------------------------------------------------------------------
;
; MODULE TTYWIN.ASM - Main Windows Code
;		      WinMain for VMDOSAPP instance
;			  Initialize stuff, and start the VM up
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
	include dde.inc
	include pifoff.inc
	include pdb.inc
	include wshelloc.inc
	include vmda.inc
	include int2fapi.inc
	include grabpnt.inc

	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA
createSeg _INIT,INIT,PARA,PUBLIC,CODE
createSeg _PMSEG,PMSEG,PARA,PUBLIC,CODE

;
; You will not find this referenced anywhere BUT IT HAS TO BE HERE!!!!!!
;    it gets the correct runtime loaded
;
externB 	__acrtused

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	CreateWindow
externFP	DestroyWindow
externFP	GetModuleUsage
externFP	GetSystemMenu
externFP	GetStockObject
externFP	LoadCursor
externFP	LoadString
externFP	RegisterClass
externFP	GetObject
externFP	AddFontResource
externFP	CreateFontIndirect
externFP	GetSystemMetrics
externFP	RemoveFontResource
externFP	SelectObject
externFP	GetTextMetrics
externFP	ReleaseDC
externFP	GetDC
externFP	DeleteObject
externFP	SetScrollRange
externFP	SendMessage
externFP	KillTimer
externFP	LoadIcon
externFP	GetNearestColor
externFP	PostMessage
externFP	Yield
externFP	GlobalWire
externFP	GlobalUnWire
externFP	GlobalAddAtom
externFP	GlobalDeleteAtom
externFP	GlobalLock
externFP	LoadResource
externFP	FindResource
externFP	FreeResource
externFP	LoadLibrary
externFP	FreeLibrary
externFP	GlobalUnLock
externFP	AnsiUpper
externFP	GetModuleHandle
externFP	SetObjectOwner
externFP	RegisterShellHook
externFP	RegisterWindowMessage
IFDEF DDEDEBUG
externFP	OutputDebugString
%OUT ****** DDE DEBUG OUTS ARE ENABLED!!!!!!!!!!!!!!! ******
ENDIF

;-----------------------------------------------
;
; External Grabber Procedures
;
externFP	CheckGRBVersion
externFP	GetFontList
externFP	ScreenFree
externFP	GrbGetTextColor

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	ShowError
externNP	GetCommandLine
externNP	TTYinit
externNP	MyWinExec
externNP	ShowMessage2
externNP	ReturnKeyBrd
externNP	FlushMessageDDE

externFP	TTYWndProc
externFP	FontDlgInit
externFP	GetINIData              ;In FontDlg.C
externFP        FontDlgCleanup          ;In FontDlg.C

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externW 	hInst			; Instance handle
externW 	hTTYWnd 		; Window handle of app
externW 	hBoxParent		; Window handle dialog box parent
externW 	hMenu			; Handle to system menu of app
externW 	ShowParm		; Arg to ShowWindow
externW 	MyParmBlock		; Exec parameters
externW 	hFont			; Font handle
externW 	CharHeight		; Pix height of lines
externW 	CharWidth		; Pix width of chars
externW 	handAltFnt1		; Alt fonts
externW 	VScrollWid		; Width of verticle scroll bar
externW 	HScrollHigt		; Hight of horizontal scroll bar
externW 	TitleHigt		; Height of title bar
externW 	MaxWndHigt		; Height of Maximized window (WindowRect)
externW 	MaxWndWid		; Width of Maximized window (WindowRect)
externD 	prevParms		; Parms
externB 	NoMemMsg		; Pre-load no memory message
externB 	NoMemMsgnc		  ; Pre-load no memory message
externW 	hbrWhite		; Brushes
externW 	hbrBlack
externD 	pFileSpec		; Pointer to program name
externB 	pifTitle		; Pointer to program Title
externB 	TTYClass		; Class structure
externB 	InBuf			; Buffer for misc stuff
externB 	FCB1			; FCBs for EXEC
externB 	FCB2
externB 	WinEXTP
externW 	ThisPhysEnt		; Pointer to Phys VM Table entry for this app
externD 	StatusFlags		; Status bits
externD 	StatusFlags2		; More Status bits
externD 	VM1_Handle		; VM1 VM Handle
externW 	Ring1DSSel		; Alias for WIN386 DS
externB 	CRVMdata		; Create VM data block
externB 	VMDIStr 		; VMDA_Init structure
externW 	TimerID 		; Storage for timer ID of FlashWindow code
externD 	ShellCallAddr		; Address to call shell at
externW 	MyIcon			; Handle to my icon
externW 	DDESrvArrPtr		; Pointer to DDE server array on WinMain
externB 	pifPathname		; Name of program
externB 	ExitCode		; Exit code
externW 	msgOthWndCrt		; Msg for other window created notify
externW 	msgOthWndDst		; Msg for other window destroyed notify

IFDEF DDEDEBUG

DebStrng1	db	"WOA DDE about "
INSTOFF EQU	$-DebStrng1
		db	"xxxx Starting DDE to shell for properties",13,10,0

DebStrng2	db	"WOA DDE about xxxx sending initiate",13,10,0
DebStrng3	db	"WOA DDE about xxxx Posting requests for Icon, Title and WorkingDir",13,10,0
DebStrng4	db	"WOA DDE about xxxx Posting terminate",13,10,0
DebStrng5	db	"WOA DDE about xxxx timing out due to lack of ICON response",13,10,0

ENDIF

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

externB 	TTYName 		; String for class registration

externW 	NumOldApps		; Count of old apps
externB 	PhysVMTable		; Table of VMs
externB 	PhysVMTableEnd		; End of table
externW 	WiredPmSeg		; Wired pmseg sel
externW 	HwndHKMaster		; Window handle of the "hot key master"
externB 	ICOName 		; Std ICON name
externB 	DDESrvNm		; DDE Server name
externB 	DDETopic		; The get properties topic
externB 	DDEIcItem		; The get icon item name
externB 	DDETtItem		; The get title item name
externB 	DDEWdItem		; The get working dir item name

sEnd	cdata

sBegin	init

	assumes cs,init

externNP	InitGlobalVars
externNP	GetPifData
externNP	ParseComLine
externNP	ImportInstanceData
externNP	CheckOEMVersions

;***********************************************************************
;
; This is the INIT code which is executed once and then discarded.
;  BE CAREFUL.... WATCH OUT WHAT YOU DO WITH THE CODE SEGMENT VALUE AS
;  THIS SEGMENT CAN MOVE!!!!!!!!!!!!!!!!!!!!!!!!!!!!
;


	public	CheckSYSVersions

;**
;
; CheckSYSVersions - Check Versions of things
;
;   This code checks out the VDMM version, calls OEM version check
;	routine in TTYOEM, and calls the grabber to check on the dislay.
;
; ENTRY:
;	DS = SS = DATA
; EXIT:
;	Carry Set
;	   Bad Version
;	   AX = Msg string ID
;	Carry Clear
;	   OK
; USES:
;	ALL but DS,BP
;
CheckSYSVersions:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Check OEM code versions
    ;
	call	CheckOEMVersions
	jc	short csv1		; Bad, AX is message ID

    ;
    ; Check display driver and grabber versions via grabber
    ;
	mov	bx,dataOffset WinEXTP	; CX:BX -> Paint structure
	regptr	pPntStruc,ds,bx
	cCall	CheckGRBVersion,<pPntStruc>
	or	ax,ax
	jz	short csv7a		; OK
	mov	cx,ax
	mov	ax,msgBadVer		; If next jump taken, this is error
	cmp	cx,2
	stc
	jnz	short csv1
	mov	ax,msgBadDisplay	; Bad display type
	jmp	short csv1

csv1a:
	clc
	jmp	short csv1

    ;
    ; Check out the grabber version
    ;
csv7a:
	cmp	dh,GRB_VER_MAJOR_LOW
	jb	short csv2
	cmp	dh,GRB_VER_MAJOR_HIGH
	ja	short csv2
	cmp	dl,GRB_VER_MINOR_LOW
	jb	short csv2
	cmp	dl,GRB_VER_MINOR_HIGH
	jbe	short csv1a
IFDEF DEBUG
	mov	esi,initOffset GrbVerErr
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short dnnXzzzz

GrbVerErr  db	   "Grabber returned bad grabber version #",0

dnnXzzzz:
ENDIF
csv2:
	mov	ax,msgBadVer		; Bad version #
	stc
csv1:	ret

;
; Face name for the extra WINOLDAP fonts
;
MyFaceName	db	"Terminal",0,0

;**
;
; WinOldINIT - Winoldap start up proceedure
;
; ENTRY:
;	DS = Data for new instance of WINOLDAP
; EXIT:
;	Init stuff set
;	AX == 0 OK
;	AX != 0
;	    AX is message ID of error to put out
; USES:
;	ALL but DS,ES,SS,SI,DI,BP (C standard)
;
cProc	WinOldINIT,<FAR,PUBLIC>,<si,di>
	ParmW	hInstan
	ParmW	hPrev
	ParmD	lpParms
	ParmW	cmdShow

	LocalW	hAlign1
	LocalW	hAlign2
	LocalW	hAlign3
	LocalW	hIDC
	LocalW	hModule
	LocalW	hResource
	LocalV	TextMBuf,32		; (SIZE TEXTMETRIC)
	LocalV	LogFBuf,50		; (SIZE LOGFONT)
	LocalV	LogFBuf2,50		; (SIZE LOGFONT)
	LocalV	FontBuf,((13+2+2)*6)
	LocalV	FntDirNm,8
cBegin
    assumes ds,data
    assumes ss,data
    assumes es,nothing

.ERRE (SIZE TEXTMETRIC) LE 32
.ERRE (SIZE LOGFONT)	LE 50

	lea	bx,FntDirNm
	mov	dword ptr ss:[bx],"tnof"
	mov	dword ptr ss:[bx+4]," rid"
	xor	ax,ax
	mov	byte ptr ss:[bx+7],al
	mov	hModule,ax
	mov	hResource,ax
	mov	ax,hInstan
	mov	[hInst],ax		; Save instance handle
	mov	[CRVMdata.VD_InstHand],ax
    ;
    ; Set the low bit in the pglobal heap pointer so I am IDed as a WINOLDAP
    ;	guy
    ;
	push	es
;;;;	    mov     es,[__psp]
	mov	es,SEG_lpParms
%out Hack sleaze of doom that seg of lpParms is PSP segment
	or	byte ptr es:[PDB_GlobalHeap],00000001B
	pop	es
    ;
    ; Check for first instance
    ;
	mov	si,hPrev
	or	si,si			; very first time?
	jz	short ttyld0		; yes, skip this stuff
    ;
    ; WE ARE NOT THE FIRST INSTANCE!
    ;  Import the global data from prev instance
    ;
	call	ImportInstanceData
	jz	short ttyld0a		; Our hPrev is BOGUS

	mov	es,SEG_lpParms
	cmp	byte ptr es:[80h],0	; do we have a command line?
	jnz	ttyDlg1 		; yes..continue
    ;
    ; No command line, import it from prev instance
    ;
	les	bx,[prevParms]
	mov	OFF_lpParms,bx
	mov	SEG_lpParms,es
	jmp	ttyDlg1

    ;
    ; THIS IS THE FIRST INSTANCE OF WINOLDAP!
    ;	We must register and set everything
    ;
ttyld0a:
	mov	hPrev,0 		; Clear the BOGUS hPrev
ttyld0:
    ;
    ; Init various Global stuff in the cdata segment. We only need to do this
    ;	ONCE because all other instances share the same cdata segment.
    ;
	call	InitGlobalVars		; Init the global stuff
    ;
    ; Set the Hot Key window create, destroy message numbers
    ;
	lea	si,TextMBuf
	mov	dword ptr [si],"EHTO"
	mov	dword ptr [si+4],"NIWR"
	mov	dword ptr [si+8],"CWOD"
	mov	dword ptr [si+12],"TAER"
	mov	word ptr  [si+16],"DE"
	mov	byte ptr  [si+18],0
	regptr	pMsNm,ss,si
	cCall	RegisterWindowMessage,<pMsNm>
	mov	[msgOthWndCrt],ax
	mov	byte ptr [si+11],"D"
	mov	dword ptr [si+12],"RTSE"
	mov	dword ptr [si+16],"DEYO"
	mov	byte ptr [si+20],0
	cCall	RegisterWindowMessage,<pMsNm>
	mov	[msgOthWndDst],ax
    ;
    ; Preload "Not enough Memory" error message
    ;
	regptr	pMsg,ds,cx
	mov	cx,dataOffset NoMemMsg
	cCall	LoadString,<hInstan,msgNoMem,pMsg,msgMax>
	or	ax,ax
	mov	ax,msgNoMem
	jz	short InitBomb		; barf, No Mem
	mov	cx,dataOffset NoMemMsgnc
	cCall	LoadString,<hInstan,msgNoMemnc,pMsg,msgMax>
	or	ax,ax
	mov	ax,msgNoMem
	jz	short InitBomb		; barf, No Mem
    ;
    ; Check for VMM present, running in correct VM (Windows VM)
    ;
	mov	ax,(W386_Int_Multiplex SHL 8) OR W386_Get_Version ; Install check
	int	W386_API_Int
	or	al,al			; Correct return?
	jz	short BadSysX		; No
	xchg	ah,al
	mov	dx,ax
	mov	ax,msgBadVer		; Bad version #
	cmp	dx,W386VERMAX
	ja	short InitBomb
	cmp	dx,W386VERMIN
	jb	short InitBomb
    ;
    ; WIN386 System version in AX
    ;
	xor	ebx,ebx
	dec	ebx
	mov	ax,(W386_Int_Multiplex SHL 8) OR W386_Get_Cur_VMID ; Get VMID
	int	W386_API_Int
	cmp	bl,01			; Correct VM?
	jz	short SetVMM		; Yes, happy
BadSysX:
	mov	ax,msgBadSys		; Isn't here, we bomb
InitBomb:
	mov	[ExitCode],VMDA_EXIT_NoMem
	cmp	ax,msgNoMem
	je	InitDone
	mov	[ExitCode],VMDA_EXIT_BadVer
	jmp	InitDone

SetVMM:
    ;
    ; Get SHELL call address
    ;
	mov	bx,SHELL_Call_Dev_SHELL
	mov	ax,(W386_Int_Multiplex SHL 8) OR W386_Get_Device_API ; Get VMID
	int	W386_API_Int
	mov	word ptr [ShellCallAddr],di
	mov	word ptr [ShellCallAddr.2],es
	cmp	[ShellCallAddr],0
	jz	short BadSysX
    ;
    ; Check SHELL version and get VM1 handle
    ;
	mov	edx,SHELL_Get_Ver
	call	[ShellCallAddr]
	jc	short BadSysX
	cmp	eax,SHELL_Cur_Version
	mov	ax,msgBadVer		; Bad version #
IFDEF DEBUG
	jz	short ShellVOK
	mov	esi,initOffset BadSHV2Err
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short ShellVOK

BadSHV2Err  db	    "VMDOSAPP Shell version incorrect",0

ShellVOK:
ENDIF
	jnz	InitBomb		; barf, bad versions
	mov	[VM1_Handle],ebx	; Set VM1 handle value
    ;
    ; Check other Versions.
    ;
	call	CheckSYSVersions	; Check out versions
	jc	InitBomb		; barf, bad versions
    ;
    ; Tell the SHELL we're here
    ;
	mov	di,dataOffset VMDIStr
    ;
    ; GlobalWire the postmessage segment so that it doesn't move
    ;
	mov	ax,SEG _PMSEG
	cCall	GlobalWire,<ax>
	or	dx,dx
	mov	ax,msgNoMem
	jz	InitBomb		; barf, couldn't wire
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	mov	[WiredPmSeg],dx
	mov	word ptr [di.VMDA_PostMesssageProc+4],dx
	mov	dword ptr [di.VMDA_PostMesssageProc],pmsegOffset WinoldPM
	mov	[di.VMDA_MssgScnBCol],0
	mov	[di.VMDA_MssgScnFCol],0FFFFFFFFh
	cCall	GetDC,<0>
    assumes es,nothing
	mov	hIDC,ax
	or	ax,ax
	jz	short SkipColorSet
	mov	si,ax
	cCall	GetNearestColor,<si,00FFh,0FFFFh>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	regptr	pPntStruc,ds,bx
	cCall	GrbGetTextColor,<pPntStruc,dx,ax>
	shl	edx,16
	mov	dx,ax
	mov	[di.VMDA_MssgScnFCol],edx
	cCall	GetNearestColor,<si,0000h,0000h>
	mov	bx,dataOffset WinEXTP	; DS:BX -> Paint structure
	cCall	GrbGetTextColor,<pPntStruc,dx,ax>
	shl	edx,16
	mov	dx,ax
	mov	[di.VMDA_MssgScnBCol],edx
SkipColorSet:
	movzx	edi,di
	push	ds
	pop	es
	mov	edx,SHELL_VMDA_Init
	call	[ShellCallAddr]
	mov	ax,msgNoMem
	jc	InitBomb		; barf, bad versions
	mov	[Ring1DSSel],dx
	mov	eax,ebx 		; Any ugly TSR?
	or	eax,ecx
	jz	short NoUglyTSR
    ;
    ; Ugly TSR present, no DOS apps allowed.
    ;
	mov	[ExitCode],VMDA_EXIT_ExecFail
	mov	ax,msgUglyTsr
	jmp	InitDone

NoUglyTSR:
    ;
    ; Get the white brush
    ;
	cCall	GetStockObject,<WHITE_BRUSH>
	mov	[hbrWhite],ax			; Set white brush handle
    ;
    ; Get the NULL (HOLLOW) brush and set our class background to it
    ;
	mov	si,dataOffset TTYClass
	cCall	GetStockObject,<HOLLOW_BRUSH>
	mov	[si.clsHbrBackground],ax	; NULL background
    ;
    ; Get the black brush
    ;
	cCall	GetStockObject,<BLACK_BRUSH>
	mov	[hBrBlack],ax
    ;
    ; Get the OEM font
    ;
	cCall	GetStockObject,<OEM_FIXED_FONT>
	mov	[hFont],ax
    ;
    ; Get the metrics for the OEM font. This is the metrics for the new fonts
    ;	except for height and width and facename.
    ;
	lea	bx,LogFBuf
	regptr	pLOGFONT,ss,bx
	mov	ax,SIZE LOGFONT
	cCall	GetObject,<hFont,ax,pLOGFONT>
	or	ax,ax
	mov	ax,msgBadSys		; Assume barf
	jz	InitBomb		; Hmmm... Can't do fonts!!!!
    ;
    ; Set the height and width of the default font
    ;
	mov	ax,hIDC
	or	ax,ax
	jz	short SkipDefSet	; Hmmm... Can't
	mov	di,ax
	cCall	SelectObject,<di,hFont>
	or	ax,ax
	jz	short SkipDefSet	; Hmmm... Can't
	lea	bx,TextMBuf
	regptr	pTEXTMETRIC,ss,bx
	cCall	GetTextMetrics,<di,pTEXTMETRIC>
	or	ax,ax
	jz	short SkipDefSet	; Hmmm... Can't
	lea	bx,TextMBuf
	mov	ax,[bx.tmMaxCharWidth]
	mov	[CharWidth],ax
	mov	ax,[bx.tmHeight]
	mov	[CharHeight],ax
SkipDefSet:
	lea	di,LogFBuf
	push	ss
	pop	es
	add	di,lfFaceName
	push	ds
	push	cs
	pop	ds
	mov	si,initOffset MyFaceName
	mov	cx,LF_FACESIZE
	cld
	rep	movsb
	pop	ds
    ;
    ; Get the Alt fonts
    ;
	lea	di,FontBuf
	regptr	pFontBuf,ss,di
	cCall	GetFontList,<pFontBuf>	; Get fonts
	push	ss			; ES:DI ->  fonts
	pop	es
	mov	si,dataOffset handAltFnt1 ; Alt font data starts here
	mov	cx,6			; Up to 6 alt fonts
FontLp:
	push	cx
	cmp	byte ptr es:[di],0	; Font?
	jz	NextFnt 		; No
	push	es
	regptr	pAltFnt,es,di
	cCall	AddFontResource,<pAltFnt>
	pop	es
	or	ax,ax
	jz	SetDefFnt		; no, set to default font
    ;
    ; Set the parms of this alt font. We do this like CONTROL panel does
    ;	to get the real parameters out of the font file
    ;
	xor	ax,ax
	mov	hModule,ax
	mov	hResource,ax
	push	es
	regptr	pAltFnt,es,di
	cCall	LoadLibrary,<pAltFnt>
	pop	es
	or	ax,ax
	jz	DoFontOldWay
	mov	hModule,ax
	push	es
	lea	bx,FntDirNm
	regptr	pFDir,ss,bx
	cCall	FindResource,<ax,pFDir,0,RT_FONTDIR>
	or	ax,ax
	jz	DoFontOldWayFLibP
	cCall	LoadResource,<hModule,ax>
	or	ax,ax
	jz	DoFontOldWayFLibP
	mov	hResource,ax
	cCall	GlobalLock,<hResource>
	mov	cx,dx
	or	cx,ax
	jz	DoFontOldWayFLibP
	mov	es,dx
	mov	bx,ax
	cmp	word ptr es:[bx],1		; Must be at least one font
	jb	DoFontOldWayFLibPUnl
;;;;	    inc     bx				    ; Skip over count
;;;;	    inc     bx
;;;;	    inc     bx				    ; Skip over resource index
;;;;	    inc     bx				    ;	  (two bytes)
	lea	bx,[bx+4]
    ;
    ; ES:BX now points to a font dir info structure which looks like this
    ;	and has the device and face name strings tacked onto the end of it.
    ;

FntFFh	struc

    dfVersion		    dw	    ?
    dfSize		    dd	    ?
    dfCopyright 	    db	    60 dup (?)
    dfType		    dw	    ?
    dfPoints		    dw	    ?
    dfVertRes		    dw	    ?
    dfHorizRes		    dw	    ?
    dfAscent		    dw	    ?
    dfInternalLeading	    dw	    ?
    dfExternalLeading	    dw	    ?
    dfItalic		    db	    ?
    dfUnderline 	    db	    ?
    dfStrikeOut 	    db	    ?
    dfWeight		    dw	    ?
    dfCharSet		    db	    ?
    dfPixWidth		    dw	    ?
    dfPixHeight 	    dw	    ?
    dfPitchAndFamily	    db	    ?
    dfAvgWidth		    dw	    ?
    dfMaxWidth		    dw	    ?
    dfFirstChar 	    db	    ?
    dfLastChar		    db	    ?
    dfDefaultCHar	    db	    ?
    dfBreakChar 	    db	    ?
    dfWidthBytes	    dw	    ?
    dfDevice		    dd	    ?
    dfFace		    dd	    ?
    dfBitsPointer	    dd	    ?

FntFFh	ends

OUT_DEFAULT_PRECIS	EQU	0
CLIP_DEFAULT_PRECIS	EQU	0
DEFAULT_QUALITY 	EQU	0
FIXED_PITCH		EQU	1
VARIABLE_PITCH		EQU	2
NEW_FONT_VERSION	EQU	0300h
SMART_FONT_VERSION	EQU	0200h
FONT_MAN_VERSION	EQU	0100h

	cmp	es:[bx.dfVersion],SMART_FONT_VERSION
	je	short OkFontV
	cmp	es:[bx.dfVersion],FONT_MAN_VERSION
	je	short OkFontV
	cmp	es:[bx.dfVersion],NEW_FONT_VERSION
	jne	DoFontOldWayFLibPUnl
OkFontV:
	push	di
	lea	di,LogFBuf2
	mov	ax,es:[bx.dfPixHeight]
	mov	ss:[di.lfHeight],ax
	mov	ax,es:[bx.dfAvgWidth]
	mov	ss:[di.lfWidth],ax
	mov	ss:[di.lfEscapement],0
	mov	ss:[di.lfOrientation],0
	mov	ax,es:[bx.dfWeight]
	mov	ss:[di.lfWeight],ax
	mov	al,es:[bx.dfItalic]
	mov	ss:[di.lfItalic],al
	mov	al,es:[bx.dfUnderline]
	mov	ss:[di.lfUnderline],al
	mov	al,es:[bx.dfStrikeOut]
	mov	ss:[di.lfStrikeOut],al
	mov	al,es:[bx.dfCharSet]
	mov	ss:[di.lfCharSet],al
	mov	ss:[di.lfOutPrecision],OUT_DEFAULT_PRECIS
	mov	ss:[di.lfClipPrecision],CLIP_DEFAULT_PRECIS
	mov	ss:[di.lfQuality],DEFAULT_QUALITY
	mov	al,es:[bx.dfPitchAndFamily]
	and	al,0F0h
	test	es:[bx.dfPitchAndFamily],1
	jnz	short SetVar
	or	al,FIXED_PITCH
	jmp	short SetFam

SetVar:
	or	al,VARIABLE_PITCH
SetFam:
	mov	ss:[di.lfPitchAndFamily],al
	lea	di,[di.lfFaceName]
	lea	bx,[bx.(SIZE FntFFh)]
    ;
    ; Skip over device name string
    ;
SkipDev:
	mov	al,byte ptr es:[bx]
	inc	bx
	or	al,al
	jnz	short SkipDev
    ;
    ; Copy face name
    ;
	mov	cx,LF_FACESIZE
CopyFace:
	mov	al,byte ptr es:[bx]
	mov	byte ptr ss:[di],al
	or	al,al
	jz	short CFDone
	inc	bx
	inc	di
	loop	CopyFace
CFDone:
	pop	di
	cCall	GlobalUnlock,<hResource>
	cCall	FreeResource,<hResource>
	cCall	FreeLibrary,<hModule>
	pop	es
	lea	bx,LogFBuf2
	jmp	short CrtFnt

DoFontOldWayFLibPUnl:
	cCall	GlobalUnlock,<hResource>
DoFontOldWayFLibP:
	pop	es
DoFontOldWayFLib:
	push	es
	cmp	hResource,0
	je	short SkipRes
	cCall	FreeResource,<hResource>
SkipRes:
	cmp	hModule,0
	je	short SkipMod
	cCall	FreeLibrary,<hModule>
SkipMod:
	pop	es
DoFontOldWay:
	lea	bx,LogFBuf
	mov	ax,word ptr es:[di.13]	; Get height
	mov	[bx.lfHeight],ax
	mov	[si.FontHgt],ax
	mov	ax,word ptr es:[di.15]	; Get width
	mov	[bx.lfWidth],ax
	mov	[si.FontWid],ax
CrtFnt:
	push	es
	cCall	CreateFontIndirect,<pLOGFONT>
	or	ax,ax
	jz	short SetDefFntP
	mov	[si.FontHand],ax	; Set handle
    ;
    ; Set the owner of this FONT to WOA task handle because we be slimey.
    ;	We share these fonts amoung all our instances, we need to set
    ;	a bogus owner so that Mr. GDI doesn't get bent with us.
    ;
	push	ax
	push	ax
	cCall	GetModuleHandle,<0,[hInst]>
	pop	dx
	cCall	SetObjectOwner,<dx,ax>
	pop	ax
	cmp	hIDC,0
	jz	short SetDefFntP	; Hmmm... Can't
	cCall	SelectObject,<hIDC,ax>
	or	ax,ax
	jz	short SetDefFntP	; Hmmm... Can't
	lea	bx,TextMBuf
	regptr	pTEXTMETRIC,ss,bx
	cCall	GetTextMetrics,<hIDC,pTEXTMETRIC>
	lea	bx,TextMBuf
	or	ax,ax
	jz	short SetDefFntP	; Hmmm... Can't
	mov	ax,[bx.tmMaxCharWidth]
	mov	[si.FontWid],ax
	mov	ax,[bx.tmHeight]
	mov	[si.FontHgt],ax
	pop	es
	jmp	short NextFnt

SetDefFntP:
	pop	es
SetDefFnt:
	mov	ax,[hFont]
	mov	[si.FontHand],ax	; Set handle
	mov	ax,[CharWidth]
	mov	[si.FontWid],ax 	; Set width
	mov	ax,[CharHeight]
	mov	[si.FontHgt],ax 	; Set height
NextFnt:
	pop	cx
	add	si,SIZE PNTFONTSTRUC	; Next font
	add	di,17			; Next font
	dec	cx
	jnz	FontLp
    ;
    ; Release the DC if we have it
    ;
	cmp	hIDC,0
	jz	short SkipRelDC
	cCall	SelectObject,<hIDC,hFont>
	cCall	ReleaseDC,<0,hIDC>
	mov	hIDC,0
SkipRelDC:
    ;
    ; Get scroll bar dimensions (have to diddle with borders too)
    ;
	cCall	GetSystemMetrics,<SM_CXVSCROLL>
	mov	[VScrollWid],ax
	cCall	GetSystemMetrics,<SM_CXBORDER>
	sub	[VScrollWid],ax 		; Scroll bar laps border
	cCall	GetSystemMetrics,<SM_CYHSCROLL>
	mov	[HScrollHigt],ax
	cCall	GetSystemMetrics,<SM_CYBORDER>
	sub	[HScrollHigt],ax		; Scroll bar laps border
	cCall	GetSystemMetrics,<SM_CYCAPTION>
	mov	[TitleHigt],ax
	cCall	GetSystemMetrics,<SM_CYSCREEN>
	mov	si,ax
	cCall	GetSystemMetrics,<SM_CYFRAME>
	shl	ax,1			; Times 2
	add	si,ax
	mov	[MaxWndHigt],si
	cCall	GetSystemMetrics,<SM_CXSCREEN>
	mov	si,ax
	cCall	GetSystemMetrics,<SM_CXFRAME>
	shl	ax,1			; Times 2
	add	si,ax
	mov	[MaxWndWid],si
    ;
    ; Set my instance handle in the class structure
    ;
	mov	si,dataOffset TTYClass
	mov	ax,hInstan
	mov	[si.clsHInstance],ax
    ;
    ;  Set the class cursor to the arrow
    ;
	cCall	LoadCursor,<0,0,IDC_ARROW>
	mov	[si.clsHCursor],ax
	or	ax,ax
	mov	ax,msgNoMem
	jz	InitBomb			; barf, No Mem
    ;
    ; Set our class ICON to "NONE" (we paint our own)
    ;
	mov	[si.clsHIcon],0
    ;
    ; Set class name
    ;
	mov	word ptr [si.clsLpszClassName],cdataOffset TTYName
	mov	word ptr [si.clsLpszClassName+2],SEG _CDATA
    ;
    ; Set class WndProc
    ;
	mov	word ptr [si.clsLpfnWndProc],codeOffset TTYWndProc
	mov	word ptr [si.clsLpfnWndProc+2],SEG _TEXT
    ;
    ; Set class style to do redraw, no scroll bars
    ;
	mov	[si.clsStyle],CS_VREDRAW+CS_HREDRAW+CS_BYTEALIGNCLIENT
    ;
    ; Register the class with Windows
    ;
	regptr	pTTYClass,ds,si
	cCall	RegisterClass,<pTTYClass>
ttyDlg1:
    ;
    ; For the first instance copy fonts to OriginalFonts and for
    ; each additional instance copies this table to font table so
    ; that every DOS Box starts with defaults fonts....
    ;

	cCall	FontDlgInit,<hPrev>

    ;
    ; Process the command line
    ;
	les	si,lpParms
	mov	word ptr [prevParms],si 	; Save our command line here
	mov	word ptr [prevParms+2],es
    ;
    ; Parse the command line, and find the PIF info for the app given
    ;
	call	ParseComLine			; Sets pFileSpec
	cCall	GetPIFData,<pFileSpec>		; Get PIF info
	or	ax,ax				; did we succeed?
	jnz	short InitDone			; No, nothing more to do
    ;
    ; Upper case the path name
    ;
	mov	di,dataOffset pifPathname
	regptr	ssdi,ss,di
	cCall	AnsiUpper,<ssdi>		; Upper case the name

InitDoneOK:
	xor	ax,ax
InitDone:
cEnd

sEnd		init

sBegin	pmseg
	assumes cs,pmseg

cProc	WinoldPM,<FAR,PUBLIC>,<fs,gs,ds,es,si,di>
	ParmW	hWnd
	ParmW	wMsg
	ParmW	wParam
	ParmD	lParam

cBegin
    assumes ds,nothing
    assumes ss,nothing
    assumes es,nothing
	cCall	PostMessage,<hWnd,wMsg,wParam,lParam>
cEnd

sEnd	pmseg


sBegin	code
	assumes cs,code

IFDEF DDEDEBUG

externNP	PutHexWord

ENDIF

	public	DestroyExit
	public	MyDestroyWindow
	public	MemoryError

;**
;
; WinMain - Windows start up proceedure
;
; ENTRY:
;	DS = Data for new instance of WINOLDAP
; EXIT:
;	Indicated old app started, run, and exited
; USES:
;	ALL but DS,ES,SS,SI,DI,BP (C standard)
;
cProc	WinMain,<NEAR,PUBLIC>,<si,di>
	ParmW	hInstan
	ParmW	hPrev
	ParmD	lpParms
	ParmW	cmdShow

	LocalV	DDESrvHnds,(MAX_DDESERV*2)
	LocalW	hAtomSrv
	LocalW	hAtomTop
	LocalW	hAtomIcItem
	LocalW	hAtomTtItem
	LocalW	hAtomWdItem
cBegin
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Init frame vars
    ;
	xor	ax,ax
	mov	hAtomSrv,ax
	mov	hAtomTop,ax
	mov	hAtomIcItem,ax
	mov	hAtomTtItem,ax
	mov	hAtomWdItem,ax
	push	ss
	pop	es
	lea	di,DDESrvHnds
	mov	[DDESrvArrPtr],di
	mov	cx,MAX_DDESERV
	cld
	rep	stosw

	cCall	WinOldINIT,<hInstan,hPrev,lpParms,cmdShow>
	or	ax,ax
	jz	short InitOK
	mov	si,MB_OK+MB_ICONEXCLAMATION+MB_SYSTEMMODAL ; select "Ok" menu
	call	ShowMessage2
	jmp	DestroyExit		; Blast me and croak

InitOK:
    ;
    ; Create the Window for the app.
    ;	NOTE: We ALWAYS create a Window, even for apps that don't run in a
    ;	      window. The reason is that when an old app that doesn't run
    ;	      in a Window is ICONIC, it DOES have a Window (the ICON).
    ;
	mov	di,dataOffset pifTitle	; get pointer to program title
	regptr	pName,ds,di
	mov	ax,SEG _CDATA
	mov	si,cdataOffset TTYName	; Class name
	regptr	pTTY,ax,si
	xor	bx,bx
	cCall	CreateWindow,<pTTY,pName,WS_TILEDWINDOW+WS_VSCROLL+WS_HSCROLL,bx,CW_USEDEFAULT,bx,CW_USEDEFAULT,bx,bx,bx,hInstan,bx,bx>
	mov	[hTTYWnd],ax		; Save handle
	mov	[CRVMdata.VD_WindHand],ax
	mov	[hBoxParent],ax 	; Set = hTTYWnd
	call	MemoryError		; Check for barf, no return if error
    ;
    ; If I am the first guy, set me up as the Hot Key Master
    ;
	mov	cx,SEG _CDATA
	mov	es,cx
    assumes es,cdata
	cmp	[HwndHKMaster],0
	jne	short GotMaster
	mov	[HwndHKMaster],ax
	cCall	RegisterShellHook,<ax,1>; Enable my hot key message hook
    assumes es,nothing
GotMaster:
    ;
    ; Wew created the window with scroll bars cause we might need 'em later.
    ;	But for now we'll blast our scroll bars.
    ;
	cCall	SetScrollRange,<hTTYWnd,SB_HORZ,0,0,0>
	cCall	SetScrollRange,<hTTYWnd,SB_VERT,0,0,0>
    ;
    ; Send a WM_SETHOTKEY message to ourselves with a wParam of 0 to set
    ;	the PIF hot key. This takes care of two problems:
    ;
    ;  o Hosebag old windows 3.00 SHELLs (like Norton Desktop) that don't
    ;	 know about this hot key stuff.
    ;
    ;  o LOAD=,RUN= where progman/winfile doesn't send this message.
    ;
    ; If there is a hot key, progman/winfile will send this message to us
    ; again with the proper wParam later and we'll change the PIF hot key
    ; to the proper setting.
    ;
	cCall	SendMessage,<[hTTYWnd],WM_SETHOTKEY,0,0,0>
    ;
    ; DO DDE to "SHELL" DDE Server(s) to find out what my ICON is
    ;	and set MyIcon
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
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	regptr	Atmptr,es,ax
	mov	ax,cdataOffset DDESrvNm
	push	es
	cCall	GlobalAddAtom,<Atmptr>
	pop	es
	or	ax,ax
	jz	DDEDefIconSetProb
	mov	hAtomSrv,ax
	mov	ax,cdataOffset DDETopic
	push	es
	cCall	GlobalAddAtom,<Atmptr>
	pop	es
	or	ax,ax
	jz	DDEDefIconSetProb
	mov	hAtomTop,ax
	mov	ax,cdataOffset DDEIcItem
	push	es
	cCall	GlobalAddAtom,<Atmptr>
	pop	es
	or	ax,ax
	jz	DDEDefIconSetProb
	mov	hAtomIcItem,ax
	mov	ax,cdataOffset DDETtItem
	push	es
	cCall	GlobalAddAtom,<Atmptr>
	pop	es
	or	ax,ax
	jz	DDEDefIconSetProb
	mov	hAtomTtItem,ax
	mov	ax,cdataOffset DDEWdItem
	push	es
	cCall	GlobalAddAtom,<Atmptr>
	pop	es
	or	ax,ax
	jz	DDEDefIconSetProb
	mov	hAtomWdItem,ax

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
	cCall	SendMessage,<0FFFFh,WM_DDE_INITIATE,[hTTYWnd],hAtomTop,hAtomSrv>

	push	ss
	pop	es
    assumes es,nothing
	lea	di,DDESrvHnds
	mov	cx,MAX_DDESERV
	xor	ax,ax
	cld
	repe	scasw
	je	DDEDefIcon		; No SHELL DDE servers responded
	lea	si,DDESrvHnds
	mov	cx,MAX_DDESERV
AskSrvLp:
	push	cx
	lods	word ptr ss:[si]
	or	ax,ax
	jz	short NxtSrv
	mov	di,ax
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
	cCall	PostMessage,<di,WM_DDE_REQUEST,[hTTYWnd],hAtomIcItem,hInstan>
	cCall	PostMessage,<di,WM_DDE_REQUEST,[hTTYWnd],hAtomTtItem,hInstan>
	cCall	PostMessage,<di,WM_DDE_REQUEST,[hTTYWnd],hAtomWdItem,hInstan>
NxtSrv:
	push	si
	cCall	Yield
	call	FlushMessageDDE
	cCall	Yield
	call	FlushMessageDDE
	cCall	Yield
	pop	si
	pop	cx
	dec	cx
	jnz	AskSrvLp
    ;
    ; Make ONE MORE attempt at DDE message before "timing out" the ICON.
    ;
	cCall	Yield
	call	FlushMessageDDE
	cCall	Yield
	call	FlushMessageDDE
	cCall	Yield
	cmp	[MyIcon],0
	jne	short DDEChkErr
IFDEF DDEDEBUG
	pushad
	push	es
	push	ds
	pop	es
	lea	di,[DebStrng5 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng5
	regptr	Debstrng,ds,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF
	jmp	short DDEDefIcon

DDEDefIconSetProb:
	bts	[StatusFlags2],fIconProbBit
DDEDefIcon:
	cmp	[MyIcon],0
	jne	short DDECleanUp
	mov	ax,SEG _CDATA
	mov	es,ax
	mov	cx,cdataOffset ICOName
	regptr	icoptr,es,cx
	cCall	LoadIcon,<hInstan,icoptr>
	mov	[MyIcon],ax
	or	ax,ax
	jz	short DDECleanUp
DDEChkErr:
	bt	[StatusFlags2],fIconProbBit
	jnc	short DDECleanUp
	mov	ax,msgIconProb
	call	ShowError
DDECleanUp:
	lea	si,DDESrvHnds
	mov	cx,MAX_DDESERV
TermDDE:
	xor	ax,ax
	xchg	ax,word ptr ss:[si]
	or	ax,ax
	jz	short SkipTerm
	push	cx
IFDEF DDEDEBUG
	pushad
	push	es
	push	ds
	pop	es
	lea	di,[DebStrng4 + INSTOFF]
	mov	ax,[hInst]
	call	PutHexWord
	mov	ax,dataoffset DebStrng4
	regptr	Debstrng,ds,ax
	cCall	OutputDebugString,<Debstrng>
	pop	es
	popad
ENDIF

	cCall	PostMessage,<ax,WM_DDE_TERMINATE,[hTTYWnd],0,0>

	pop	cx
SkipTerm:
	lea	si,[si+2]
	loop	TermDDE
	xor	ax,ax
	mov	[DDESrvArrPtr],ax
	xchg	ax,hAtomSrv
	or	ax,ax
	jz	short SkipAtom1
	cCall	GlobalDeleteAtom,<ax>
SkipAtom1:
	xor	ax,ax
	xchg	ax,hAtomTop
	or	ax,ax
	jz	short SkipAtom2
	cCall	GlobalDeleteAtom,<ax>
SkipAtom2:
	xor	ax,ax
	xchg	ax,hAtomIcItem
	or	ax,ax
	jz	short SkipAtom3
	cCall	GlobalDeleteAtom,<ax>
SkipAtom3:
	xor	ax,ax
	xchg	ax,hAtomTtItem
	or	ax,ax
	jz	short SkipAtom4
	cCall	GlobalDeleteAtom,<ax>
SkipAtom4:
	xor	ax,ax
	xchg	ax,hAtomWdItem
	or	ax,ax
	jz	short SkipAtom5
	cCall	GlobalDeleteAtom,<ax>
SkipAtom5:
	mov	ax,[MyIcon]
	call	MemoryError
    ;
    ; Get a handle to the system menu
    ;
	cCall	GetSystemMenu,<hTTYWnd,0> ; get handle to system menu
	mov	[hMenu],ax		; Save handle
	call	MemoryError		; Check for barf, no return if error

    ;
    ; Get the data from the INI file BEFORE showing the window
    ;
        cCall   GetINIData,<pFileSpec, cmdShow>    ; Gets font
                                        ; Returns the NEW cmdShow value in AX
    ;
    ; Set the show parameter to show the window and init the menu
    ;
	mov	[ShowParm],ax
	call	TTYInit 		; Initialize screen
    ;
    ; Fill up Inbuf with parameters if approp
    ;
	cmp	byte ptr [InBuf],-1	; Need to dialog?
	jnz	short cn7		; No, have parms
	call	GetCommandLine		; Dialog for parms
cn7:
    ;
    ; Post a message to myself to set the initial hot key state. Need
    ;	this because TTYOtherWndCrtDest ignores create destroy of
    ;	old apps. This causes us to properly set the initial hot key
    ;	state up. NOTE that the wParam is 0, this causes TTYRefreshHotKeys
    ;	to think this is NOT an old app window and will force the
    ;	update to occur.
    ;
	cCall	PostMessage,<[hTTYWnd],WM_USER+11,0,0,0>
    ;
    ; Parse the FCBs for EXEC from the command line
    ;
	mov	si,dataOffset Inbuf+1
	mov	di,dataOffset FCB1
	push	ds
	pop	es
    assumes es,data
	mov	ax,2901h
	int	21h

	mov	di,dataOffset FCB2
	mov	ax,2901h
	int	21h
    ;
    ; "EXEC" the old app into a VM
    ;
	les	dx,[pFileSpec]
    assumes es,nothing
	mov	bx,dataOffset MyParmBlock
    ;
    ; start up the guy
    ; This call will only "return" if there is an
    ;	error, or EXEC of interesting files which start a new MSDOS.
    ;	For correct startup of normal old apps, this call never returns.
    ;
	regptr	pPthname,es,dx
	regptr	pParmBlk,ds,bx
	cCall	MyWinExec,<pPthname,pParmBlk>
	errn$	DestroyExit	; Fall into Destroyexit
;**
;
; DestroyExit - Blast my Window and Exit
;
;    NOTE: Can get here during startup so code must be safe from doing
;		invalid calls because stuff is not set up.
;
; ENTRY:
;	DS = Data of app ending
; EXIT:
;	App Window destroyed
;	DOES NOT RETURN, issues DOS EXIT system call
; USES:
;	ALL but DS,ES,SI,DI,SS,BP
;
DestroyExit:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	xor	ax, ax			; MyDestroyWindow frees objects, so
	mov	es, ax			; make sure that es doesn't point to one
	call	MyDestroyWindow
_exit:					; Needs to be defined for Runtime
	mov	ah,4CH
	mov	al,[ExitCode]
	int	21h
_MAllOC:				; Stubbed out for runtime
__CINIT:				; Stubbed out for runtime
__SETARGV:				; Stubbed out for runtime
__SETENVP:				; Stubbed out for runtime
	ret
cEnd	noGen

;**
;
; MyDestroyWindow - Blast my Window
;
;    NOTE: This call can be made during startup so it must be safe from doing
;		invalid calls because stuff is not set up.
;
; ENTRY:
;	DS SS = Data
; EXIT:
;	Window destroyed, other stuff cleaned up as needed
; USES:
;	ALL but ES,DS,SI,DI
;
MyDestroyWindow:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	es
	push	si
	push	di
    ;
    ; WARNING!!!!! ReturnKeyBrd calls SetPhysState which relies on
    ;	ThisPhysEnt being set!!!!!
    ;
	cmp	[ThisPhysEnt],0
	jz	short SkipRetK
    ;
    ; Keyboard back to Windows
    ;
	call	ReturnKeyBrd
SkipRetK:
    ;
    ; Blast my timer if I have one...
    ;
	mov	ax,-1
	xchg	ax,[TimerID]
	inc	ax
	jz	short SkipTimer
	dec	ax
	cCall	KillTimer,<[hTTYWnd],ax>
SkipTimer:
    ;
    ; If I am the hot key master, pass off this job to someone else,
    ;	otherwise, disable (last instance leaving)
    ;
	cmp	[hTTYwnd],0		; Did we get a Window made?
	jz	SkipDW			; No
	mov	cx,SEG _CDATA
	mov	es,cx
    assumes es,cdata
	mov	ax,[hTTYwnd]
	cmp	ax,[HwndHKMaster]
	jne	short NotMaster
	push	ax
	push	es
	cCall	RegisterShellHook,<ax,0>; Disable my hot key message hook
	pop	es
	pop	ax
	xor	cx,cx			; Assume I am last guy
	mov	si,cdataOffset PhysVMTable
Lloopg:
	cmp	si,cdataOffset PhysVMTableEnd
	jae	short SetNewMaster	; Didn't find anyone, I must be last guy
	cmp	es:[si.Phys_VM_Whnd],0
	je	short NextPg
	cmp	es:[si.Phys_VM_Whnd],ax ; Found myself?
	je	short NextPg		; Yes, I am going away
	mov	cx,es:[si.Phys_VM_Whnd]
	jmp	short SetNewMaster

NextPg:
	add	si,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopg

SetNewMaster:
	mov	[HwndHKMaster],cx
	jcxz	NotMaster
	cCall	RegisterShellHook,<cx,1>; Enable new hot key message hook
NotMaster:
    assumes es,nothing
    ;
    ; If I still have DDE in progress, terminate it.
    ;
	xor	si,si
	xchg	si,[DDESrvArrPtr]
	or	si,si
	jz	short NoDDE
	mov	cx,MAX_DDESERV
TermDDE2:
	xor	ax,ax
	xchg	ax,word ptr [si]
	or	ax,ax
	jz	short SkipTerm2
	push	cx

	cCall	PostMessage,<ax,WM_DDE_TERMINATE,[hTTYWnd],0,0>

	pop	cx
SkipTerm2:
	lea	si,[si+2]
	loop	TermDDE2
NoDDE:
    ;
    ; Blast my Window if I have one.
    ;
	cCall	DestroyWindow,<[hTTYwnd]>
    ;
    ; Free any stuff associated with the grabber
    ;
	mov	bx,dataOffset WinEXTP
	regptr	pPntStruc,ds,bx
	cCall	ScreenFree,<pPntStruc>
SkipDW:
    ;
    ; Cleanup any font dialog stuff that may have been allocated
    ;
        cCall   FontDlgCleanup, <1>     ;Call and flag as an aborted run

    ;
    ; Clear my entry in PhysVMTable if I have one
    ;
	xor	cx,cx
	xchg	cx,[ThisPhysEnt]
	jcxz	short SkipPhys
	mov	di,cx
	mov	cx,SEG _CDATA
	mov	es,cx
    assumes es,cdata
	cmp	[NumOldApps],0
IFDEF DEBUG
	jne	short CNTOK
	mov	esi,codeOffset BadCntErr
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short CNTOK

BadCntErr  db	"NumOldApps cnt = 0 at destroy time ThisPhysEnt was != 0",0

CNTOK:
	cmp	[NumOldApps],0
ENDIF
	je	short SkipDec
	dec	[NumOldApps]
SkipDec:
	mov	cx,SIZE Phys_VM_Ent
	xor	ax,ax
	cld
	rep	stosb
SkipPhys:
    ;
    ; The following instruction "invalidates" our instance data. This
    ;	prevents a race condition bug. There are some cases where another
    ;	instance of WINOLDAP gets started and is passed as hPrevInst a handle
    ;	of a VMDOSAPP instance that has executed through this MyDestroyWindow
    ;	code already!!!
    ;
    ;	Bad, busted, broken. We use the VM1_Handle variable to mark this
    ;	case. We must make sure that no code after this point uses VM1_Handle
    ;
	mov	[VM1_Handle],0		; Flag our data as INVALID
    ;
    ; See if I am the last WINOLDAP by getting my module usage count.
    ;
	cCall	GetModuleUsage,<cs>
    assumes es,nothing
	dec	ax			; Last WINOLDAP?
	jnz	short me1p		; No
LastWO: 				; Yes
    ;
    ; Last WINOLDAP is exiting, Clean Up Font stuff
    ;
	mov	si,dataOffset handAltFnt1 ; Alt font data starts here
	mov	cx,6			; Up to 6 alt fonts
FontLpD2:
	push	cx
	mov	cx,[si.FontHand]	; Get handle
	jcxz	short NextFntD2 	; No font
	cCall	DeleteObject,<cx>
NextFntD2:
	pop	cx
	add	si,SIZE PNTFONTSTRUC	; Next font
	loop	FontLpD2

	sub	sp,((13+2+2)*6)
	mov	di,sp
	regptr	pFontBuf,ss,di
	cCall	GetFontList,<pFontBuf>	; Get fonts
	push	ss			; ES:DI ->  fonts
	pop	es
	mov	cx,6
FontLpD:
	push	cx
	cmp	byte ptr es:[di],0	; Font?
	jz	short NextFntD		; No, next
	push	es
	regptr	pAltFnt,es,di
	cCall	RemoveFontResource,<pAltFnt>
	pop	es
NextFntD:
	pop	cx
	add	di,17			; Next font
	loop	FontLpD
	add	sp,((13+2+2)*6)
dw1:
    ;
    ; Tell the SHELL we're gone (if we can)
    ;
	cmp	[ShellCallAddr],0
	jz	short dw2
	mov	edx,SHELL_VMDA_Exit
	call	[ShellCallAddr]
dw2:
    ;
    ; UnWire the postmessage seg (if approp.)
    ;
	mov	ax,SEG _CDATA
	mov	es,ax
    assumes es,cdata
	xor	ax,ax
	xchg	ax,[WiredPmSeg]
	or	ax,ax
	jz	short me1p
	cCall	GlobalUnWire,<ax>
    assumes es,nothing
me1p:
	pop	di
	pop	si
	pop	es
me1:	ret

;**
;
; MemoryError - Check for and handle memory error on FATAL errors
;
; ENTRY:
;	Entry of DestroyExit
;	AX is return from a memory call, AX == 0 if no memory error
; EXIT:
;	If it returns, no error
;	Else it DOES NOT return, but jumps to DestroyWindow to end the app
; USES:
;	FLAGS
;
MemoryError:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	or	ax,ax		; Ok?
	jnz	short me1	; Yes
	mov	[ExitCode],VMDA_EXIT_NoMem
	mov	ax,msgNoMem	; ID for no memory error
	call	ShowError	; Show it
	jmp	DestroyExit	; and bomb out

sEnd	code

	end
