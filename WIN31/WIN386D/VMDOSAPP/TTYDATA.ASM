;-------------------------------------------------------------------------
;
; MODULE TTYDATA.ASM - Definition of WINOLDAP data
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
	include wshelloc.inc
	include vmda.inc
	include grabpnt.inc
	include pifoff.inc
	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA
createSeg _INIT,INIT,BYTE,PUBLIC,CODE

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	GetInstanceData

;-----------------------------------------------
;
; External WINOLDAP Procedures
;

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

;***************************************************
;**						  **
;**						  **
;**	WARNING!!!!! WATCH THE ALIGNMENT!!!!!!!   **
;**	If you keep word data word aligned	  **
;**	things work a whole lot better!!!!	  **
;**						  **
;**						  **
;***************************************************

;***************************************************
;***************************************************

globalB 	Signature,'CP'	; indicates old app DS	;**  Must be first

;***************************************************
;***************************************************

globalD 	pFileSpec,?		; Pointer to program name
globalD 	StatusFlags2,0		; More status flags

globalW 	hndDC,? 		; DC handle

globalW 	hMenu,0 		; Handle to system menu of app
globalW 	hHeirMenu,0		; Handle to system menu popup of app
globalW 	ShowParm,0		; Arg to ShowWindow


;
; EXEC parameter block for EXEC function call 0
;
		public	MyParmBlock
MyParmBlock	label word
globalW 	EnviroSeg,0
		dd	InBuf		; Command line ends up here
		dd	FCB1
		dd	FCB2

;
; Set by Windows startup code (WINSTART.ASM)
;
globalW 	__psp,0 		; psp:0 (paragraph #)

globalW 	DialogID,?		; Storage for ID of current dialog
globalW 	Anchor,-1		; Flag used in selection logic
					;   -1 means no selection started
					;   0080H means selection going, but
					;     no rect yet
globalW 	Handle,0		; Storage for handles to lock/unlock

globalW 	TimerID,-1		; Storage for timer ID of FlashWindow code
globalW 	FlashToggle,0		; Flag for flash window stuff
globalW 	MyIcon,0		; Handle to my icon
globalW 	DDESrvArrPtr,0		; Pointer to DDE server array on WinMain
					;    stack
;
; Rectangle structure for intersection computations in select code
;
	public	InterRect
InterRect	label	word
globalW 	InterLeft,?
globalW 	InterTop,?
globalW 	InterRight,?
globalW 	InterBottom,?

ifdef	DBCS
;rectangle to keep track each character row bounds in selection area
	public	DBCSRect
DBCSRect	RECT	<>
endif	; DBCS

;
; Variables used by the TTYCLIP code
;
globalW 	BMmmWidth,?
globalW 	BMmmHeight,?

;
; The following rectangle is set up by the TTYSize code to the dimensions
;   of the client area. Other folks get client area dimensions from it.
;   This saves the time to call windows to get the client area size.
;
globalW 	WinRect,?,4		; Rectangle structure for main Window

;
; Various Window values
;
globalW 	XMaxCol,80		; Max col for Char mode screens
globalW 	YMaxLine,25		; Max line for Char mode screens
globalW 	WinHeight,0		; Range of Vert scroll bar (=0 if none)
globalW 	WinWidth,0		; Range of Horz scroll bar (=0 if none)
globalW 	ScrHeight,0		; Screen height
globalW 	ScrWidth,0		; Screen width
globalW 	FullScrHeight,0 	; Full Screen height
globalW 	FullScrWidth,0		; Full Screen width

;
; Flags that indicate the ICONIC state of the app
;
globalW 	fIcon,SIZEICONIC	; Current state
globalW 	prevFicon,SIZEICONIC	; Storage for prev value of fIcon

globalW 	TitleAdjust,0		; Indicates title slide for maximized
					;   Window
;
; Location on physical screen of Mark Caret
;
globalW 	mCaretX,-1		; Screen X coord of Mark Caret
globalW 	mCaretY,-1		; Screen Y coord of Mark Caret

globalW		PXPos,-1		; current Xpos for mouse in char cells
globalW		PYPos,-1		; current Ypos for mouse in char cells
globalW		Button_State,0		; Which mouse buttons are pressed
globalB		gMode,0			; graphics mode?
globalB		Filler,0		; USE ME...

;
; Pointer to this entry in PhysVMTable for VM
;
globalW 	ThisPhysEnt,0		; Pointer to Phys VM Table entry for this app

;*********************************************************************
;
; The following set of variables forms the EXTPAINTSTRUCT passed to
;   the grabbers for re-paint.
;   DO NOT DISTURB ORDER OR CONTENT WITHOUT CHANGE TO GRABPNT.INC!!!!!
;
	public	WinEXTP
WinEXTP 	Label Byte

globalB 	lpPS,?,%(SIZE PAINTSTRUCT) ; Paint structure

;
; Rectange for graphics paints, is Phys screen version of the paint rect
;
globalW 	GLeft,?
globalW 	GTop,?
globalW 	GRight,?
globalW 	GBottom,?
;
; Positions of the scroll bars
;
globalW 	HPSpos,?		; Horz scroll pos
globalW 	VPSpos,?		; Vert scroll pos
;
; Origin of the display on the physical screen
;
globalW 	VisiCol,0		; Display X origin in 80X25 screen
globalW 	VisiRow,0		; Display Y origin in 80X25 screen

GlobalInstanceData2	label	byte

globalD 	VM1_Handle,0		; VM1 VM Handle

;
; array of 7 PNTFONTSTRUC, one for def font, 6 for grabber fonts
;   DO NOT CHANGE ORDER OF THESE WITHOUT CHANGING GRABPNT.INC
;

globalW 	hFont,? 		; Font handle
globalW 	CharHeight,8		; Pix height of lines in def font
globalW 	CharWidth,8		; Pix width of chars in def font
globalW 	handAltFnt1,0
globalW 	AltCharHeight1,0
globalW 	AltCharWidth1,0
globalW 	handAltFnt2,0
globalW 	AltCharHeight2,0
globalW 	AltCharWidth2,0
globalW 	handAltFnt3,0
globalW 	AltCharHeight3,0
globalW 	AltCharWidth3,0
globalW 	handAltFnt4,0
globalW 	AltCharHeight4,0
globalW 	AltCharWidth4,0
globalW 	handAltFnt5,0
globalW 	AltCharHeight5,0
globalW 	AltCharWidth5,0
globalW 	handAltFnt6,0
globalW 	AltCharHeight6,0
globalW 	AltCharWidth6,0

;
; Handles of the black and white stock brushes
;
globalW 	hbrWhite,?		; Brushes
globalW 	hbrBlack,?
globalW 	Ring1DSSel,0		; Alias for WIN386 DS
globalD 	ShellCallAddr,0 	; Address to call shell at
;
; Global import area reserved for grabber
;
		public	GlblGrbArea
GlblGrbArea	db	GLOBALGRBSIZEMAX dup (0)

GlobalInstanceSize2	equ	$-GlobalInstanceData2
;
; Rectangle which represents the paint rect for Text mode screens. Its edges
;    have been rounded to character boundaries.
;
globalW 	TLeft,?
globalW 	TTop,?
globalW 	TRight,?
globalW 	TBottom,?
;
; Origin of the paint rect on the screen
;
globalW 	XLeft,?
globalW 	YTop,?
;
; Height and width of the font currently being used to paint text mode screens
;
globalW 	PCharHeight,8
globalW 	PCharWidth,8

globalD 	ThisVM,0		; VM_HANDLE of this VM
globalW 	hTTYWnd,0		; Window handle of app
globalW 	hBoxParent,0		; Window handle dialog box parent

globalW 	hInst,? 		; Instance handle

;
; Selection structure for grabber
;
	public	selection
Selection	TTYSelect	<>
;
; Storage for Video modified state
;
	public	DispMod
DispMod 	db	VDD_MOD_MAX dup (0)
;
; Prvate storage for the grabber
;
globalB 	GrabDTA,0,128		; Private area for grabber
;
; Status Flags
;
globalD 	StatusFlags,0
;
; Buffer for version type strings
;
globalB 	VerTypeStrng,0,8
;
;*************************************************************************
IF 2
    IF ($- WinEXTP) NE SIZE EXTPAINTSTRUCT
	%out ERROR!!!!!!! Data of EXTPAINTSTRUCT not set correctly!!!!!!!!
	Syntax Error
    ENDIF
ENDIF

GlobalInstanceData	label	byte
globalW 	msgOthWndCrt,0
globalW 	msgOthWndDst,0
globalW 	VScrollWid,?		; Width of verticle scroll bar
globalW 	HScrollHigt,?		; Height of horizontal scroll bar
globalW 	TitleHigt,?		; Height of title bar
globalW 	MaxWndHigt,?		; Height of Maximized window (WindowRect)
globalW 	MaxWndWid,?		; Width of Maximized window (WindowRect)
globalD 	prevParms,?		; Parms
globalD 	VKDCallAddr,0		; Address to call VKD at
globalD		VMDCallAddr,0		; Address to call VMD at
globalB 	NoMemMsg,?,msgMax	; Pre-load no memory message
globalB 	NoMemMsgnc,?,msgMax	; Pre-load no memory message
;
; Copy of the main font table used to correctly instance the windowed VM for
;  multiple fonts.  Current font + 6 Alt fonts, 3 WORDs each
;
        public OriginalFonts
OriginalFonts   DW      (6 + 1) * 3 DUP (0)

GlobalInstanceSize	equ	$-GlobalInstanceData

;
; Vars used in screen grab event processing
;
globalW 	GrabwParam,-1		; wparam to grabber
globalD 	GrablParam,0		; lparam to grabber

;
; Message structure for calls to Get/PeekMessage etc.
;
globalB 	Msg,?,%(SIZE MSG)
globalB 	Msg2,?,%(SIZE MSG)

;
; Class structure for class registration
;
globalB 	TTYClass,?,%(SIZE WNDCLASS)  ; Class structure

;
; Selection structure
;
	public	prevSelection
prevSelection	TTYSelect	<>

;
; Create VM data block
;
	public	CRVMdata
CRVMdata	VM_Descriptor  <>

;
; VMDA_Init data block
;
	public	VMDIStr
VMDIStr VMDA_Init_Struc <>

;
; WARNING....DANGER.....WARNING
;
;    BEFORE CHANGING THE RELATIVE ORDER OF ANY OF THESE PIF
;    VARIABLES, CAREFULLY CHECK THE CODE IN TTYPIF.ASM
;    AROUND THE gpf8b: LABEL. MANY OF THESE VARIABLES ARE SET
;    OUT OF THE PIF FILE IN HUNKS (many variables set simultaniously
;    using string move instructions).
;
globalW 	pifDrive,0		; Drive of program
globalB 	pifPathname,0,PPATHLEN+1; Name of program
	public	pifTitle		; Title of program
pifTitle	db	"System Error"	; Set to this for initialization errors
		db	(PTITLELEN+1-12) dup (0)
globalB 	pifInitialDir,0,PATHMAX+1 ; Initial dir
globalW 	pifSysMem,?		; Behavior
globalB 	pifBehavior,?		; Behavior
globalB 	pifFlags,?		; Behavior
globalB 	pifMsFlags,?		; Behavior

globalD 	pifW386Flags,?		; even more flags

;
; String buffers for contention event
;
globalB 	ContpifTitle,0,PTITLELEN+1 ; Name of contention VM
globalB 	Contdev,0,9		; Contention device name

;
; DOS FCB do-dads for EXEC calls
;
globalB 	FCB1,?,12
globalB 	FCB2,?,12

;
; State flags
;
globalB 	MouseDown,0		; Storage for mouse state

globalB 	ExitCode,VMDA_EXIT_NoFile ; Exit code

;
; Char output buffer
;
globalB 	OutBuf,?,MaxCol

;
; Internal buffer
;
globalB 	InBuf,?,256

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;

sBegin	cdata

sEnd	cdata

sBegin	code
	assumes cs,code

IFNDEF DEBUG
FarRet	proc far
	ret
FarRet	endp
ENDIF

sEnd	code


sBegin	init
	assumes cs,init

	public	ImportInstanceData

;**
;
; ImportInstanceData - Import Instance Data
;
; ENTRY:
;	SI = hPrev instance
;	SS = DS = Data
; EXIT:
;	Instance data imported into DS,SS
;	Zero Set
;	    BOGUS instance data, prev instance has done MyDestroyWindow
;		or is stopped in the WinoldInit process somewhere.
;	Zero ReSet
;	    Good instance data imported
; USES:
;	ALL but DS,SI,BP
;
ImportInstanceData:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Import the global data from prev instance
    ;
	mov	di,dataOffset GlobalInstanceData
	cCall	GetInstanceData,<si,di,GlobalInstanceSize>
	mov	di,dataOffset GlobalInstanceData2
	cCall	GetInstanceData,<si,di,GlobalInstanceSize2>
	cmp	[VM1_Handle],0		; Did we get reasonable DATA from
					;  The prev instance?
	ret

sEnd	init
	end
