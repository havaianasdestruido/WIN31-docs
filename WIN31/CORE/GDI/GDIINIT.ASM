	title	GDI Initialization Code
	%out	GDIInit
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: gdiinit.asm
;
; GDI initialization code.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;
; History:
;   August 15, 1991	-by-	Murray Sargent III [v-murrs]
;	added GetDC GetProcAddress for allowing debugger to invert regions
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdimem.inc
	include gdistock.inc
	include gdiobj.inc
	include gditype.inc
	include	gdidc.inc
	include gdibrush.inc
	include gdipen.inc
	include gdibitm.inc
	include gdilfont.inc
	include gdimeta.inc
	include gdipal.inc
	include gdifeng.inc
RC_INVOKED equ 1
        include gdirc.inc
	.list

;	Memory allocated within this routine

	public	hStaticBitmap		;Static 1 bit bitmap for memory DCs
	public	StockObj		;Start of stock objects
	public	LDefaultPalette		; handle to default palette
	public	lHollowBrush		; handle to a stock brush

	public	VGAPalette		; default VGA palette
	public	LPalVGAPalette		; VGA pal as logical device palette


;	Imported Kernel Routines

	ExternA  __WinFlags
	ExternFP LocalInit		;Initialize local heap
	ExternFP LocalAlloc		;Get some local memory
	ExternFP LocalSize		;Figure out size of that local memory
	ExternFP GetModuleHandle	;Get handle to module
	ExternFP FindResource		;Find a resource
	ExternFP LoadResource		;Load a resource
        ExternFP LockResource           ;Lock a resource
	ExternFP FreeResource		;Free a resource
	ExternFP GDIAddAtom		;Add an atom
	ExternFP GetProfileString	;Get "stuff" from win.ini
        ExternFP GetProfileInt                  
	ExternFP GetProcAddress
	ExternFP AllocSelector
	ExternFP GlobalUnlock
	ExternFP GlobalWire
	ExternFP GlobalUnWire
	ExternFP GlobalPageLock

;	Other GDI Routines

	ExternFP CreatePenIndirect	;Create logical pen
	ExternFP CreateBrushIndirect	;Create logical brush
	ExternFP CreateFontIndirect	;Create logical font
	ExternFP CreateBitmapIndirect	;Create physical memory bitmap
	ExternFP farGDILocalAlloc	;Get some local, moveable space
	ExternNP InitFonts		;Initialize the font tables
	ExternNP InitNameSubst		;in INITFONT.ASM
	ExternNP SystemFontStockObject	; create logical system font 
	ExternFP CreatePalette
	ExternNP InitFontEngine 	;in FONTENG1.ASM initialize FE interface
	ExternFP CreateDC
	ExternNP InitAtomHeap		;in HELPER.ASM

	ExternNP TapIdleThread		;in INT2F.ASM

	ExternNP pmodeOverflow		; in XLATE.ASM

;----------------------------------------------------------------------------
sBegin	data

; When we use C6.0 compiler, we must have the following defined; Otherwise,
; the first 16 bytes of the data segment are not initialised properly;
ExternW	 <__acrtused>

ExternW pCharXlateTable                 ; ANSI -> UNICODE table

; define two buffers to hold the caption and error message that we display
; during a GP fault in the rasterizer.

		public	T2FaultCaption
		public	T2FaultMessage

T2FaultCaption	db	SIZE_T2FLTCAPTION dup (?)
T2FaultMessage  db	SIZE_T2FLTMESSAGE dup (?)
GlobalB bNoT2Strings,0			; will be true if error strings loaded


globalW MGXWMFAtom,0			;Handle to the atom "MGXWMF.DRV"
globalW DisplayAtom,0			;Handle to the atom "DISPLAY"
globalW NullPortAtom,0			;Atom of the "None" Port
globalW fInitFinished,0
globalW ScratchSel,0			;Scratch selector for meta stuff
globalW ScratchSel2,0			;Scratch selector for meta stuff

globalW hDIBDC,0			;a DIB DC


;	The static bitmap will be set in all memory DCs at creation
;	so that there will always be a valid bitmap in them.

hStaticBitmap	dw	dataOFFSET StaticBitmap    ;Handle to a 1x1 bitmap



;	The stock objects are a space saver for GDI.  By having some
;	objects that everyone can use, the number of pens/brushes/fonts
;	will be cut down.


StockObj	label	word		;Stock objects start here

LWhiteBrush	dw	dataOFFSET WhiteBrush
		.errnz	hLWhiteBrush

LltGreyBrush	dw	dataOFFSET ltGreyBrush
		.errnz	hLltGreyBrush-hLWhiteBrush-2

LGreyBrush	dw	dataOFFSET GreyBrush
		.errnz	hLGreyBrush-hLltGreyBrush-2

LdkGreyBrush	dw	dataOFFSET dkGreyBrush
		.errnz	hLdkGreyBrush-hLGreyBrush-2

LBlackBrush	dw	dataOFFSET BlackBrush
		.errnz	hLBlackBrush-hLdkGreyBrush-2

LHollowBrush	dw	dataOFFSET HollowBrush
		.errnz	hLHollowBrush-hLBlackBrush-2

LWhitePen	dw	dataOFFSET WhitePen
		.errnz	hLWhitePen-hLHollowBrush-2

LBlackPen	dw	dataOFFSET BlackPen
		.errnz	hLBlackPen-hLWhitePen-2

LNullPen	dw	dataOFFSET NullPen
		.errnz	hLNullPen-hLBlackPen-2

LDotMarker	dw	dataOFFSET NullPen	   ;Just a pen now, but someday ...
		.errnz	hLDotMarker-hLNullPen-2

LOEMFixedFont	dw	dataOFFSET FontModule	   ;Offset to the font mod string
		.errnz	hLOEMFixedFont-hLDotMarker-2

LAnsiFixedFont	dw	0
		.errnz	hLAnsiFixedFont-hLOEMFixedFont-2

LAnsiVarFont	dw	0
		.errnz	hLAnsiVarFont-hLAnsiFixedFont-2

LSystemFont	dw	0
		.errnz	hSystemFont-hLAnsiVarFont-2

LDevDefaultFont dw	0
		.errnz	hDevDefaultFont-hSystemFont-2
					                                                     
LDefaultPalette dw	0
		.errnz	hDefaultPalette-hDevDefaultFont-2

LSystemFixedFont dw	0
		.errnz	hSystemFixedFont-hDefaultPalette-2


globalW hBogusPen,0
globalW hBogusBrush,0
globalD ObjectCount,0

;	The remaining data isn't needed after initialization, so it will
;	be overlayed with the meta function table address.

		public	metaFunction
metaFunction	label	dword	;Meta function vectors start here


WhiteBrush	LogBrush	<BS_SOLID,0FFFFFFH,0>
ltGreyBrush	LogBrush	<BS_SOLID,0C0C0C0H,0>
GreyBrush	LogBrush	<BS_SOLID,0808080H,0>
dkGreyBrush	LogBrush	<BS_SOLID,0404040H,0>
BlackBrush	LogBrush	<BS_SOLID,0000000H,0>
HollowBrush	LogBrush	<BS_HOLLOW,000000H,0>
WhitePen	LogPen		<LS_SOLID,0,0,0FFFFFFH>
BlackPen	LogPen		<LS_SOLID,0,0,0000000H>
NullPen 	LogPen		<LS_NOLINE,0,0,0FFFFFFH>
StaticBitmap	BITMAP		<0,1,1,2,1,1,0>

DevDefaultFont	LogFont 	<0,0,0,0,0,0,0,0,0,0,0,0,FIXED_PITCH,>

FontModule	db		'DISPLAY',0
FontResName	db		'fonts',0
FontResType	db		'oembin',0
WindowsText	db		'windows',0
DebugText       db              'debug',0
FullDCText      db              'FullDCWalk',0
ObjDeSelText    db              'DeSelectObjects',0
NullPortText	db		'nullport',0
NullPortDefault db		'none',0
szMGXWMF	db		'MGXWMF.DRV',0
SizeNullBuffer	equ		40




;	Allocate enough space to fill out the meta file vector table.

if	((OFFSET $)-(OFFSET metaFunction))-(METAVECTORTABLESIZE*4) AND 8000h
db	((METAVECTORTABLESIZE*4)-((OFFSET $)-(OFFSET metaFunction))) dup (?)
endif

globalW hGDIModule,0
globalW tempDrive,0
globalW htempRgn,0		; buffer for CombineRgn
globalW htempRgnSize,0		; due to rounding in local alloc ...

ExternW SystemFontIndex
ExternW SystemFixedFontIndex

IFDEF REGION_MADNESS
GlobalD	lpfnGetDC,0		; "GetDC" function (USER)
GlobalD	lpfnReleaseDC,0		; "ReleaseDC" function (USER)
ENDIF
GlobalD	lpfnRealizePal,0	; "RealizePalette" function (USER)
GlobalD lpfnSelectPal,0 	; "SelectPalette" function (USER)
GlobalD lpfnSysErrorBox,0	; "SysErrorBox" function (USER)
ifdef DEBUG
GlobalD	lpfnwsprintf,0		; "wsprintf" function (USER)
endif
GlobalD lpfnLoadString,0 	; "LoadString" function (USER)

externW wRasterizerEnabled	;in FONTENG1.ASM FE enable flag

ifdef PRINTER_WARNING
public bCheckPrinter
public lpfnCheckPrinter

bCheckPrinter		dw	0	; 1--> need to check, 0--> no need
lpfnCheckPrinter	dd	0	;"CheckPrinterSetup" function (USER)
endif

ifdef DEBUG
globalW fFullDCWalk,0           ;TRUE if RemoveObjFromAllDCs should be called
                                ;regardless of object selection count
globalW fDeselectObjs,0         ;TRUE if RemoveObjFromAllDCs should deselect
                                ;the object before allowing it to be deleted.
endif;DEBUG

public fTrapping0
GlobalW	fTrapping0,0FFFFh	; status of trap0:
				; 0FFFFh ==> rmode, trap on need
				; 0 ==> pmode trapping, no need right now
				; 1 ==> pmode trapping, during transformation
GlobalD	fpTrap0,0		; fp to real exception handler


ifdef DBCS
GlobalD lpfnAnsiNext, 0 	;entry point to AnsiNext()
endif
; colors for VGA-default palette

LPalVGAPalette	dw	16	; num entries
		dw	16	; num reserved
		dw	16	; num dev reserved

VGAPalette	db	0,   0,   0,   PC_USED	; 0 
		db	080h,0,   0,   PC_USED	; 1
		db	0,   080h,0,   PC_USED	; 2
		db	080h,080h,0,   PC_USED	; 3
		db	0,   0,   080h,PC_USED	; 4
		db	080h,0,   080h,PC_USED	; 5
		db	0,   080h,080h,PC_USED	; 6
		db	0C0h,0C0h,0C0h,PC_USED	; 7

		db	080h,080h,080h,PC_USED	; 8 
		db	0FFh,0,   0,   PC_USED	; 9 
		db	0,   0FFh,0,   PC_USED	; 10
		db	0FFh,0FFh,0,   PC_USED	; 11
		db	0,   0,   0FFh,PC_USED	; 12
		db	0FFh,0,   0FFh,PC_USED	; 13
		db	0,   0FFh,0FFh,PC_USED	; 14
		db	0FFh,0FFh,0FFh,PC_USED	; 15
.errnz	ldpNumEntries
.errnz	ldpNumReserved-ldpNumEntries-2
.errnz	ldpNumDevRes-ldpNumReserved-2
.errnz	ldpColors-ldpNumDevRes-2
.errnz	pcRed
.errnz	pcGreen-pcRed-1
.errnz	pcBlue-pcGreen-1
.errnz	pcFlags-pcBlue-1


sEnd	data

createSeg _INIT,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

; 
; the color values for the default color palette.
;
; all palette devices are expected to have these colors matched in their
; reserved palette entries.  they must also be in the same order.
;
logDefaultPal	dw	300h		; version number
		dw	20		; number of entries
		db	0,   0,   0,   0	; 0 
		db	080h,0,   0,   0	; 1
		db	0,   080h,0,   0	; 2
		db	080h,080h,0,   0	; 3
		db	0,   0,   080h,0	; 4
		db	080h,0,   080h,0	; 5
		db	0,   080h,080h,0	; 6
		db	0C0h,0C0h,0C0h,0	; 7

		db	192, 220, 192, 0	; 8
		db	166, 202, 240, 0	; 9
		db	255, 251, 240, 0	; 10
		db	160, 160, 164, 0	; 11

		db	080h,080h,080h,0	; 12
		db	0FFh,0,   0,   0	; 13
		db	0,   0FFh,0,   0	; 14
		db	0FFh,0FFh,0,   0	; 15
		db	0,   0,   0FFh,0	; 16
		db	0FFh,0,   0FFh,0	; 17
		db	0,   0FFh,0FFh,0	; 18
		db	0FFh,0FFh,0FFh,0	; 19

.errnz piVersion
.errnz piNumEntries-piVersion-2
.errnz piColors-piNumEntries-2
.errnz pcRed
.errnz pcGreen-pcRed-1
.errnz pcBlue-pcGreen-1
.errnz pcFlags-pcBlue-1

szDIB		db	'DIB',0		; for initing DIB driver

; structure for list of procedures to get address of 
; proc_ord == -1 means end-of-list
PROCLIST struc
proc_ord        dw      ?
proc_ptroffset  dw      ?
PROCLIST ends

szUser		db	'USER',0	;so we can get a hold of USER

FIRST_PROCLIST  label   word            ; start with USER

USER_PROCS      dw      nresOFFSET szUser    ; offset of module name

                dw      282             ; ordinal for SelectPalette()
                dw      dataOFFSET lpfnSelectPal

	        dw      283		; ordinal for RealizePalette()
	        dw      dataOFFSET lpfnRealizePal

	        dw	176		; ordinal for LoadString()
	        dw      dataOFFSET lpfnLoadString
      

ifdef REGION_MADNESS
                dw      66              ; ordinal for GetDC()
	        dw      dataOFFSET lpfnGetDC

	        dw      68		; ordinal for ReleaseDC()
	        dw      dataOFFSET lpfnReleaseDC
endif
ifdef DBCS
                dw      472             ; AnsiNext
                dw      dataOFFSET lpfnAnsiNext
endif
ifdef DEBUG
	        dw	420		; ordinal for wsprintf()
	        dw	dataOFFSET lpfnwsprintf
endif
ifdef PRINTER_WARNING
	        dw      342		;ordinal for "CheckPrinterSetup"
	        dw	dataOFFSET lpfnCheckPrinter
endif

		dw	320		;ordinal for "SysErrorBox"
		dw	dataOFFSET lpfnSysErrorBox

                dw      -1              ; list terminator
                dw      0               ; no more proc tables either


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GDIInit()
;
; To ease the pains of implementing additional initialization
; code, all initialization code will be written as subroutines,
; and those subroutines called from this here routine.
;
; The data segment will be locked for the duration of the
; initialization procedure.  All procedures must return
; with the 'Z' flag set to indicater an error occured and
; that an abort should occur.
;
; Since any initialization code is truncated from the GDI module,
; this code can be as verbose as desired.
; Entry: CX = size of heap.
;	 DI = module handle.
;	 DS = automatic data segment.
;	 ES:SI = address of command line (not used)
;
; Return: AX = 0 if error.
;	  AX != 0 if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	GDIInit,<FAR,PUBLIC>,<si,di>

	localV	NullBuffer,SizeNullBuffer

cBegin
	mov	hGDIModule,di		;Save module handle
	xor	ax,ax
        or      cx,cx
        jnz     @F
        jmp     GDIInitExit
@@:
	cCall	LocalInit,<ax,ax,cx>
        or      cx,cx
        jnz     @F
	jmp	GDIInitExit		;Fail if no heap
@@:

	cCall	InitAtomHeap
	or	ax,ax
        jnz     @F
	jmp	GDIInitExit		;fail if no atom heap allocated
@@:
	cCall	LocalAlloc,<LMEM_MOVEABLE+LMEM_ZEROINIT,256>

	or	ax,ax			; get a buffer for the region
	jz	GDIInitExit		;  routines
	mov	htempRgn,ax
	cCall	LocalSize,ax
	mov	htempRgnSize,ax

	cCall	AllocSelector,<0>
	mov	ScratchSel,ax

	cCall	AllocSelector,<0>
	mov	ScratchSel2,ax

	xor	ax,ax
	mov	ObjectCount.lo,ax
	mov	ObjectCount.hi,ax

	call	InitFonts		;Initialize for Font manager
	or	ax,ax			;Error?
	jz	GDIInitExit		;  Yes, abort
	call	InitNameSubst		;init face name substitution data struc
	call	ObjInit 		;Initialize for Object manager
	jz	GDIInitExit		;Error, abort
	call	BogusObjInit
	jz	GDIInitExit		;Error, abort
	call	InitFontEngine		;start the font-engine (if present)

	cCall	GlobalUnlock,<ds>	; undo work by LocalInit

; load the DIB driver as a DC.
; NOTE: there is no error checking.  if it doesn't load, Brute
;       will have to bag out itself

;;;;; removed 1/9/91
if 0
	lea	ax,szDIB
	farptr	lpszDIB,cs,ax
	xor	dx,dx
	farptr	dwNULL,dx,dx
	cCall	CreateDC,<lpszDIB,dwNULL,dwNULL,dwNULL>
	mov	hDIBDC,ax
endif

        ifdef   DEBUG
        ; determine if DeleteObject should always walk DC list
        push    ds
        push    dataOFFSET DebugText
        push    ds
        push    dataOFFSET FullDCText
        push    0
        call    GetProfileInt
        mov     fFullDCWalk,ax

        ; determine if RemoveObjFromAllDCs should deselect the object
        push    ds
        push    dataOFFSET DebugText
        push    ds
        push    dataOFFSET ObjDeSelText
        push    0
        call    GetProfileInt
        mov     fDeselectObjs,ax

        endif;  DEBUG

	mov	ax,ds			;Initialize meta vectors to null
	mov	es,ax
	mov	di,dataOFFSET metaFunction
	mov	cx,METAVECTORTABLESIZE*2
	xor	ax,ax
	rep	stosw
	not	ax			;Return success

	cCall	InitTrap0

GDIInitExit:

cEnd

;--------------------------Public-Routine-------------------------------;
; InitTrap0
;
; in the case of pmode, set up our int0 vector once at the beginning.
; when we actually want to trap, a flag is set so that our exception
; handler knows the fault is actually ours and deals with it.
;
; Entry: None
;
; Returns: 
;
; Error Returns: 
;
; Registers Destroyed: 
;
; Registers Preserved: 
;
; Calls:
;-----------------------------------------------------------------------;

cProc	InitTrap0,<NEAR,PUBLIC>
	
cBegin
	mov	ax,0202h
	xor	bx,bx		; want fault 0
	int	31h		; get processor exception handler vector

	mov	fpTrap0.sel,cx	; save the previous vector
	mov	fpTrap0.off,dx

	mov	fTrapping0,0	; 0 ==> yes special trapping, but not in use

	mov	ax,0203h	; set processor handler vector
	xor	bx,bx		; fault 0
	mov	cx,_TEXT
	mov	dx,codeOFFSET pmodeOverflow

	int	31h		; set processor exception handler vector
cEnd

;-----------------------------------------------------------------------
;
; FinalGDIInit -
;
;This function is called once the system is fully loaded so that entry
;points into USER or other modules can be fixed up.
;
;-----------------------------------------------------------------------

cProc	FinalGDIInit,<FAR,PUBLIC,EXPORTED>, <si, di>
	parmW	hBrush
cBegin
	assumes ds, Data
        mov     fInitFinished,1

	mov	ax,__Winflags
	test	ax,WF_WIN386
	jz	no_386p_messing
	test	ax,WF_PMODE
	jz	no_386p_messing

	cCall	GlobalPageLock,<ds>

	mov	bx,hBrush
	LMHtoP	bx
	cmp	[bx].ilBrushOverhead.lbStyle,BS_PATTERN
	jne	no_386p_messing

	mov	si,[bx].ilBrushOverhead.lbHatch

	cCall	GlobalWire,<si>
	cCall	GlobalPageLock,<si>
	cCall	GlobalUnWire,<si>	; undo extra lock from wiring

no_386p_messing:

        mov     si,nresOFFSET FIRST_PROCLIST

OuterGetProcLoop:
        mov     ax,cs:[si]              ; get offset of module name
        regptr  lpszModule,cs,ax
        cCall   GetModuleHandle,<lpszModule>
        mov     di,ax                   ; save module handle in di

        inc     si                      ; move to start of table
        inc     si

GetProcLoop:
        mov     ax,cs:[si].proc_ord     ; get next ordinal
        cmp     ax,-1                   ; check for end-of-list
        je      DoneGetProcTable        ; yup, see if there are more tables

	cwd				; get the proc address
        farptr  proc_ordinal,dx,ax
	cCall	GetProcAddress, <di, proc_ordinal>

        mov     bx,cs:[si].proc_ptroffset       ; get address to save into
	mov	[bx].sel, dx	        ;save entry point
	mov	[bx].off, ax

        add     si,size PROCLIST
        jmps    GetProcLoop

DoneGetProcTable:
        mov     si,cs:[si].proc_ptroffset       ; get offset of next table
        or      si,si
        jne     OuterGetProcLoop

; Load in ANSI->UNICODE table from resource (if it exists) and replace
; pCharXlateTable

        mov     ax,RT_RCDATA                    
        mov     bx,TABLE_CHARXLATETABLE
        xor     cx,cx
        regptr  lpszResType,cx,ax
        regptr  lpszResName,cx,bx

        cCall   FindResource,<hGDIModule,lpszResName,lpszResType>
        or      ax,ax
        je      FinishedLoadingTable

        cCall   LoadResource,<hGDIModule,ax>
        mov     si,ax                   ; keep resource handle around

        cCall   LockResource,<si>   ; DX:AX will point to table

        ; copy table from dx:ax to ds:pCharXlateTable

        mov     bx,ds
        mov     es,bx
        mov     bx,si
        mov     di,dataOFFSET pCharXlateTable

        mov     ds,dx
        mov     si,ax
        mov     cx,256                  ; 256 word entries

        cld
        rep     movsw
        
        ; restore ds,si

        mov     ax,es
        mov     ds,ax
        mov     si,bx

        cCall   GlobalUnlock,<si>       ; get rid of resource
        cCall   FreeResource,<si>


FinishedLoadingTable:

; if the rasterizer is enabled, load the strings for the fault caption and
; fault message.

	test	wRasterizerEnabled, RASTERIZER_ENABLED	;check if okay to hook
	jz	FGINoRasterizer		;rasterizer is not enabled.

; load the two strings. First the error caption.

	lea	di,T2FaultCaption	;buffer for the caption
	push	hGDIModule		;GDI's module handle
	push	SP_ERRT2FLTCAPTION	;String ID
	push	ds
	push	di			;ds:di -> buffer
	push	SIZE_T2FLTCAPTION	;max size of string
	call	lpfnLoadString		;load the string
	or	ax,ax			;did it fail ?
	jz	FGISetT2StringStatus	;mark failure to load string

; next load the error message.

	lea	di,T2FaultMessage	;buffer for the message
	push	hGDIModule		;GDI's module handle
	push	SP_ERRT2FLTMESSAGE	;String ID
	push	ds
	push	di			;ds:di -> buffer
	push	SIZE_T2FLTMESSAGE	;max size of string
	call	lpfnLoadString		;load the string

FGISetT2StringStatus:

	mov	bNoT2Strings,al		;non zero if both strings loaded

FGINoRasterizer:
        
ifdef PRINTER_WARNING

; start out checking the printer setup.  USER will tell us when we
; no longer need to do this, and the flag can be FALSEd

	mov	bCheckPrinter,1
endif
	test	wRasterizerEnabled, PRE_BUILD_ENABLED	;check if okay to hook
	jz	FGIExit 		;out INT 2Fh.  No, pre-building is off
	cCall	TapIdleThread		;go and hook out int 2f
FGIExit:
cEnd


;--------------------------Public-Routine-------------------------------;
; ObjInit
;
; All the stock objects in GDI will be created.  These objects are the
; stock brushes, pens, and fonts, and the static bitmap.
;
; Entry: None.
;
; Returns: AX = handle to object.
;
; Error Returns: AX = 0.
;
; Registers Destroyed: AX, BX, CX, DX, DI, SI, flags.
;
; Registers Preserved: None.
;
; Calls: GDIAddAtom
;	 GetProfileString
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ObjInit,<NEAR,PUBLIC>

cBegin nogen
 
	lea	ax,FontModule		;Create the display atom
	farptr	aFarPtr,ds,ax
	cCall	GDIAddAtom,<aFarPtr>
	mov	DisplayAtom,ax

; create an atom for the device "MGXWMF". Micrografx applications use this
; device to create Metafiles. We need to set the TT_NO_DX_MOD bit in the 
; DC structure for a DC created for this device. Later, at ExtTextOut time,
; GDI will not adjust the DX array for 'A' and 'C' widths when this bit is
; set. This is to prevent the adjustments from being done twice when the
; metafile created by this device is played into another device.
;
; -amitc- 01/04/92.

	lea	ax,szMGXWMF		;Create atom for Micrografx device
	farptr	aFarPtr,ds,ax
	cCall	GDIAddAtom,<aFarPtr>
	mov	MGXWMFAtom,ax

; Search win.ini for the none entry and add whatever atom is returned

	lea	ax,WindowsText		;Get the none port from win.ini
	lea	bx,NullPortText
	lea	cx,NullPortDefault
	lea	si,NullBuffer
	mov	dx,SizeNullBuffer

	farptr	lpAppName,ds,ax
	farptr	lpKeyName,ds,bx
	farptr	lpDefault,ds,cx
	farptr	lpReturned,ss,si

	cCall	GetProfileString,<lpAppName,lpKeyName,lpDefault,lpReturned,dx>
	cCall	GDIAddAtom,<lpReturned>
	mov	NullPortAtom,ax

	lea	di,hStaticBitmap	;--> first object to create
	xor	si,si			;Set object type

ObjInit1:
	mov	cx,cs:ObjCount[si]	;Set count for next object
	jcxz	ObjInit4		;Time to do the fonts


;	There is an object to be created.  Simulate a call to the
;	CreateXXXXXXIndirect routine.  By pushing things ourselves,
;	a lot of space will be saved.  The call will basically
;	be
;
;		save	cx
;		farPtr	ptr1,ds,<word ptr [di]>
;		cCall	<ObjProc[si],<ptr1>
;
;	PLM is assumed in the code.  If this ever changes, then
;	the code will have to pop off the long pointer.


ObjInit2:
	push	cx			;Save loop count
	push	ds			;Call the indirect routine
	push	word ptr [di]		;  for the object with a single
	push	cs			;  long pointer and FAR return ;  address
	mov	word ptr [di],0 	;(Hack: static bitmap fixed allocation)
	call	cs:ObjProc[si]
	pop	cx
	or	ax,ax			;Error occured?
	jz	ObjInit3		;  Yes, error, abort
	mov	word ptr [di],ax	;Save handle to object
	inc	di			;--> where next object goes
	inc	di
	mov	bx,ax			;Set the Stock bit in the object
	LMHtoP	bx
	or	byte ptr (ilObjType+1[bx]),HIGH Stock
	loop	ObjInit2		;Until all objects processed
	inc	si			;Increment object index
	inc	si
	jmp	ObjInit1

ObjInit3:
	ret				;Return an error ('Z' set)


;	Create the stock fonts.  The stock fonts are part of the resources
;	in the display driver, and should really be called stock display
;	fonts.
;
;	Currently:	si = object type index
;			di --> font entry in the stock objects which has
;			       the offset of the font module string from DS
;
;
;	It is real tempting to clean up after ourselves if one of the calls
;	here fails, but since we'll show the load proc as failing, then
;	GDI and everything else will be blown out of memory so why bother.


ObjInit4:
	farPtr	disPtr,ds,<word ptr [di]>
	cCall	GetModuleHandle,<disPtr>
	if 0
	jcxz	ObjInit3		;Wasn't found, error
	else
	or	ax,ax
	jz	ObjInit3
	endif

ObjInit5:
	mov	si,ax			;Save the module handle in si

;    Find out if this display driver supports multiple resolutions; if so,
;    it must have an entry point that maps resource ids to actual ids;
;    The ordinal number of this function is 450;
;    If this function does not exist, use "fonts" as the name of the resource;
;    If this function exists, call it to map res id '3' to the actual id and 
;    use this mapped id in the FindResource call.
;    -- Fix for Bug #6808 -- SANKAR -- 05/01/91 --

	; Check if the driver has "GetDriverResourceId()" function
	mov	ax, 450		; Ordinal for GetDriverResourceId()
	cwd
	cCall	GetProcAddress, <si, dx, ax>
	or	dx, dx
	jz	PushResName	; Nope! Call FindResource() directly.

	push	dx	; save the proc address of GetDriverResourceId()
	push	ax	
	mov	bx, sp	; ss:[bx] contains the address of GetDriverResourceId()

	; Call GetDriverResourceId()
	mov	ax, 3	; The resource id for 'font' is 3.
	lea	cx,FontResType
	farPtr  ResType,ds,cx
	cCall	<dword ptr ss:[bx]>, <ax, ResType>
	pop	bx		; Remove the address of GetDriverResourceId()
	pop	bx

	push	si		; Module handle
	cwd			; AX has the new Res Id returned by Disp Driver.
	push	dx		
	push	ax		; Res Name.
	jmps	PushResType

PushResName:
	push	si		; Module handle
	lea	bx,FontResName
	push	ds
	push	bx		; Res Name.

PushResType:
	lea	cx,FontResType
	push	ds
	push	cx		; Restype

	; FindResource(hModule, lpResName, lpResType)
	call	FindResource
	if 0
	jcxz	ObjInit3		;Wasn't found, error
	else
	or	ax,ax
	jz	ObjInit3		;Wasn't found, error
	endif

	cCall	LoadResource,<si,ax>
	if 0
	jcxz	ObjInit3		;Wasn't found, error
	else
	or	ax,ax
	jz	ObjInit3		;Wasn't found, error
	endif

	push	ax			;Save the resource handle
	GDIGLOBALLOCK	ax		;Lock the resource
	jcxz	ObjInit7		;Lock failed, error
	mov	si,ax			;Save pointer to the resource
	mov	es,dx

ObjInit6:
	SAVE	<es>			;Save that which will change
	farPtr	fontptr,es,si		;--> the font resource
	cCall	CreateFontIndirect,<fontptr>
	mov	word ptr [di],ax	;Save handle to the font
	or	ax,ax
	jz	ObjInit7		;Error, abort

	mov	bx,ax			;Show font as a stock object
	LMHtoP	bx
	or	byte ptr (ilObjType+1[bx]),HIGH Stock
	add	si,lfFaceName		;--> font facename
	xchg	si,di
	xor	al,al
	mov	cx,0ffffh
	repnz	scasb			;scan for the zero byte in the facename
	xchg	si,di

	inc	di			;--> where next font goes
	inc	di
;**	cmp	di,dataOFFSET LSystemFont
	cmp	di,dataOFFSET LAnsiVarFont
	jle	ObjInit6		;Haven't done last display font yet

; system font is a bit more special.  need to see if the user 
; wants something different to be loaded.

	cCall	SystemFontStockObject,<SystemFontIndex>

ifdef JAPAN
	; to set default character set for DEFAULT_FONT stocked object.
	; DL register keeps return value of SystemFontStockObject.
	; See initfont.asm to recognize how value was returned.
	; Dec.28, 1990 AkiraK

	mov	DevDefaultFont.lfCharSet,dl
endif;JAPAN

	mov	word ptr [di],ax	;Save handle to the font
	or	ax,ax
	jz	ObjInit7		;Error, abort

	mov	bx,ax			;Show font as a stock object
	LMHtoP	bx
	or	byte ptr (ilObjType+1[bx]),HIGH Stock

ObjInit7:
	pop	di			;Get handle to the resource
	jz	ObjInit8		;Aborting, don't unlock and free it

	GDIGLOBALUNLOCK di		;Unlock and free resource
	cCall	FreeResource,<di>

	mov	ax,dataOFFSET DevDefaultFont
	farptr	someptr,ds,ax
	cCall	CreateFontIndirect,<someptr>
	or	ax,ax
	jz	ObjInit8		;Font creation failed, return error
	mov	[LDevDefaultFont],ax
	mov	bx,ax			;Show font as a stock object
	LMHtoP	bx
	or	byte ptr (ilObjType+1[bx]),HIGH Stock

; get the default system fixed-pitch font

	mov	ax,SystemFixedFontIndex
	cmp	ax,SystemFontIndex	; is there a fixed-pitch system font?
	je	no_system_fixed_font	;  nope... use standard system

	cCall	SystemFontStockObject,<ax>	; make fixed pitch sys font
	mov	[LSystemFixedFont],ax
	or	ax,ax
	jz	no_system_fixed_font	; recover gracefully (no death)

	mov	bx,ax			;Show font as a stock object
	LMHtoP	bx
	or	byte ptr (ilObjType+1[bx]),HIGH Stock
	jmps	get_default_palette

no_system_fixed_font:
	mov	ax,[LSystemFont]	; if no fixedfont, use system
	mov	[LSystemFixedFont],ax

; get the default palette

get_default_palette:
	lea	ax,logDefaultPal
	farptr	lpDefPal,cs,ax
	cCall	CreatePalette,<lpDefPal>
	or	ax,ax
	jz	ObjInit8

	mov	[LDefaultPalette],ax
	mov	bx,ax			;Show palette as a stock object
	LMHtoP	bx
	or	byte ptr (ilObjType+1[bx]),HIGH Stock

ObjInit8:
	ret				;Done at last

cEnd nogen



;	The ObjProc table contains the code offsets of the routine that
;	is called to jump off to the different create indirect routines
;
;	It would be nice if the table could be a bunch of DDs, but static
;	code segment definitions are a no-no.
;
;	ObjCount contains the number of each object that will be created.


ObjCount label	word
	dw	1			;One bitmap
	dw	6			;Six brushes
	dw	4			;Three pens and a marker that is really a pen
	dw	0			;Terminater


;	The vectors are just jumps off to the various create routines.
;	Since they will be in different segments, they must be long jumps.


vectBitmap:
	jmp	CreateBitmapIndirect

vectBrush:
	jmp	CreateBrushIndirect

vectPen:
	jmp	CreatePenIndirect


ObjProc label	word
	dw	nresOFFSET vectBitmap
	dw	nresOFFSET vectBrush
	dw	nresOFFSET vectPen



;	Now come the dependancies.  lots of them since all this looping
;	is very dependant on how many of what and where.  If anything changes,
;	then everything in this file will change.  GAG!


	.errnz	LWhiteBrush-hStaticBitmap-2
	.errnz	LltGreyBrush-LWhiteBrush-2
	.errnz	LGreyBrush-LltGreyBrush-2
	.errnz	LdkGreyBrush-LGreyBrush-2
	.errnz	LBlackBrush-LdkGreyBrush-2
	.errnz	LHollowBrush-LBlackBrush-2
	.errnz	LWhitePen-LHollowBrush-2
	.errnz	LBlackPen-LWhitePen-2
	.errnz	LNullPen-LBlackPen-2
	.errnz	LDotMarker-LNullPen-2
	.errnz	LOEMFixedFont-LDotMarker-2
	.errnz	LAnsiFixedFont-LOEMFixedFont-2
	.errnz	LAnsiVarFont-LAnsiFixedFont-2
	.errnz	LSystemFont-LAnsiVarFont-2

;--------------------------Public-Routine-------------------------------;
; BogusObjInit
;
; short description of the procedure.
;
; Entry:
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls:
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	BogusObjInit,<NEAR,PUBLIC>

cBegin nogen

	mov	ax,ilPenOverhead+1
	cCall	farGDILocalAlloc,<ax>
	mov	hBogusPen,ax
	or	ax,ax
	jz	errBogusObjInit
	mov	ax,ilBrushOverhead+1
	cCall	farGDILocalAlloc,<ax>
	or	ax,ax
	mov	hBogusBrush,ax
errBogusObjInit:
	ret

cEnd nogen

sEnd	nres

end  GDIInit
