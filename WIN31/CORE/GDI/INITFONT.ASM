	title	Font Manager Initialization
	%out	Font Initialization
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: initfont.asm
;
; InitFonts.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Routine for initializing font manager.
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include	gdimacro.inc
	include	gditype.inc
        include gdimem.inc

	include	gdipfont.inc
	include	gdilfont.inc
	include	fontdefs.inc
	.list
page
	ExternFP	GDIAddAtom
	ExternFP	GDIGetAtomName

        ExternFP        GlobalAlloc             ;in KERNEL
        ExternFP        GlobalLock
	ExternFP	GlobalUnlock
	ExternFP	GlobalFree
	ExternFP	LocalAlloc
	ExternFP	GetProfileString
	ExternFP	GetProfileInt
	ExternFP	GetPrivateProfileString

	ExternFP	CreateFontIndirect
	ExternFP	AddFontResource 	; addfontr.asm
	ExternFP	GetSubstituteNameAtomFar ; findpfon.asm

; maximum number of bytes in a NULL-terminated file name (with path)
MAX_FILE_NAME	equ	64

sBegin	data

; define the global variables for the font manager tables
GlobalW		Res_Table,0 	; handle to the resource table
GlobalW		PF_Inst_Tab,0	; physical font instance table
GlobalW		PFont_Table,0	; physical font table
GlobalD 	lpPFont_Table,0 ; far pointer to physical font table

; all the size globals start out with a fixed and known initial size
GlobalW		Size_Res_Tab,RT_GROW_SIZE*10
GlobalW		Size_PFont_Tab,PFT_GROW_SIZE*10
GlobalW		Size_PF_Inst_Tab,PFI_GROW_SIZE

; define and initialize the table content counts to 0
GlobalW		Num_Resources,0	
GlobalW		Num_Phys_Fonts,0
GlobalW		Num_PF_Instances,0

; index used to identify system font.
GlobalW		SystemFontIndex,0

; index used to identify the fixed-pitch system font
GlobalW		SystemFixedFontIndex,0

; atom used to keep track of "Terminal", et al., as a font face name
GlobalW		TerminalFontAtom,0
GlobalW 	SmallSan_atom,0
GlobalW 	SmallSerif_atom,0
GlobalW 	Symbol_atom,0
GlobalW 	ZapfDingbats_atom,0
GlobalW 	Zapf_Dingbats_atom,0
GlobalW 	Helv_atom,0
GlobalW 	TmsRmn_atom,0
GlobalW 	Tms_Rmn_atom,0
GlobalW 	System_atom,0
GlobalW 	FixedSys_atom,0
GlobalW		MS_Serif_atom,0
GlobalW		MS_Sans_Serif_atom,0

; font mapper weight table
public	BigWeightTable
BigWeightTable	label	word
	dw	65000		;PCharSet	    0
	dw	19000		;POutPrecisMismatch 1
ifdef	JAPAN
	dw	  350		;PPitchFixed	    2
else
	dw	15000		;PPitchFixed	    2
endif
	dw	10000		;PFaceName	    3
	dw	  500		;PFaceNameSubst     4
	dw	 9000		;PFamily	    5
	dw	 8000		;PFamilyUnknown     6
	dw	   50		;PFamilyUnlikely    7
	dw	  600		;PHeightBigger	    8
	dw	  350		;PPitchVariable     9
	dw	  150		;PFHeightSmaller    10
	dw	  150		;PFHeightBigger     11
	dw	   50		;PFWidth	    12
	dw	   50		;PSizeSynth	    13
	dw	    4		;PFUnevenSizeSynth  14
	dw	   20		;PFIntSizeSynth     15
	dw	   30		;PFAspect	    16
	dw	    4		;PItalic	    17
	dw	    1		;PItalicSim	    18
	dw	    3		;PFWeight	    19
	dw	    3		;PUnderline	    20
	dw	    3		;PStrikeOut	    21
	dw	    1		;PDefaultPitchFixed 22
	dw	    1		;PSmallPenalty	    23
	dw	    2		;PFVHeightSmaller   24
	dw	    1		;PFVHeightBigger    25
	dw	    2		;DeviceFavor	    26
	dw	    1		;PFVertical	    27	 !!! is this the right
							;!!! weight ???
	dw	1		;PFWeightNumer	    28
	dw	10		;PFWeightDenom	    29

; strings for getting information on the user-defined system font

szWindows		db	"windows",0
szBoot			db	"boot",0
szFixedFon		db	"fixedfon.fon",0
szSystemIni		db	"system.ini",0
szNULL			db	0
szSystemFont		db	"SystemFont",0
szSystemFontSize	db	"SystemFontSize",0

GlobalW 	hSubstTable, 0
GlobalW 	nSubstTableEntries, 0
sEnd	data


createSeg _INIT,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

; NULL-terminated strings used solely by this init code

SystemFontFile		db	"FONTS.FON",0
OemFontFile		db	"OEMFONTS.FON",0

szTerminal		db	"Terminal",0
szSmallSan		db	"Small Fonts",0
szSmallSerif		db	"MS Serif",0
szSymbol		db	"Symbol",0
szZapfDingbats		db	"ZapfDingbats",0
szZapf_Dingbats		db	"Zapf Dingbats",0
szHelv			db	"Helv",0
szTmsRmn		db	"TmsRmn",0
szTms_Rmn		db	"Tms Rmn",0
szSystem		db	"System",0
szFixedSys		db	"FixedSys",0
szMSSanSerif		db	"MS Sans Serif",0
szMSSerif		db	"MS Serif",0

;--------------------------Public-Routine-------------------------------;
; InitFonts
;
; Set up the font manager and load up the system and terminal fonts.
;
; Entry: 
;
; Returns: 	AX != 0 if everything successful
;
; Error Returns: 
;		AX = 0 if something went wrong.  can't do fonts.
;
; Registers Destroyed: AX
;
; Registers Preserved: 
;
; Calls: LocalAlloc
;	 GlobalAlloc
;	 AddFontResource
;	 GDIAddAtom
;
; History:
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; InitFonts
; {
; }
;-----------------------------------------------------------------------;
cProc   InitFonts,<NEAR,PUBLIC>

	LocalV	FontName,MAX_FILE_NAME

cBegin

; allocate all of the needed tables

	TABLESIZE = (SIZE PFInst) * PFI_GROW_SIZE
	cCall	LocalAlloc,<LMEM_MOVEABLE, TABLESIZE>	; instance table
	or	ax,ax 	
	jnz	good_instance_alloc
jmpIF_exit:
	jmp	IF_exit			; can't allocate.  exit with error

good_instance_alloc:
	mov	PF_Inst_Tab,ax		; remember the handle

	TABLESIZE = (SIZE FontRes) * RT_GROW_SIZE * 10
	cCall	LocalAlloc,<LMEM_MOVEABLE, TABLESIZE>	; resource table
	or	ax,ax 	
	jz	jmpIF_exit		; can't allocate.  exit with error
	mov	Res_Table,ax		; remember the handle
	
	TABLESIZE = (SIZE PFont) * PFT_GROW_SIZE * 10
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_SHARE,0,TABLESIZE> ; font table
	or	ax,ax 	
	jz	jmpIF_exit		; can't allocate.  exit with error
	mov	PFont_Table,ax		; remember the handle
	cCall	GlobalLock,<ax>
	mov	lpPFont_Table.hi,dx
	mov	lpPFont_Table.lo,ax

; time to load the system font.  we look in the WIN.INI file to see
; if there is a user-specified file that we should be using.  if not,
; we load the file FONTS.FON.
;
; if there is a user-defined system font, we will load it instead.

	mov	ax,MAX_FILE_NAME
	mov	bx,dataoffset szWindows
	mov	cx,dataoffset szSystemFont
	lea	dx,FontName

	push	ds
	push	bx			; "windows"
	push	ds
	push	cx			; "SystemFont"
	mov	bx,dataoffset szNULL
	push	ds
	push	bx			; "" (default string)

	push	ss	
	push	dx			; --> our name buffer
	push	ax

	cCall	GetProfileString
	or	ax,ax			; anything there?
	jnz	hard_way_to_system	; yes.  load user's font

load_fonts_fon:
	push	cs
	push	nresoffset SystemFontFile ; push lp to "FONTS.FON"
	cCall	AddFontResource 	  ; args on stack, add the system font
	or	ax,ax
	jz	jmpIF_exit		; couldn't load

	les	ax,lpPFont_Table	; SystemFontIndex = AX = 0
	jmps	finish_system_setup

;
; system font specified in WIN.INI.  get the pertinent data and load
; that font file.  if the loading fails, load FONTS.FON.
;
; with a file specification, the user also gives us a font height.
; this is used to determine which font in the file is the one to be
; used as the system font.  this "size" is compared to the PixHeight
; of every font that was present in that file.  the first match is the
; one used.  if there is no match, we use the first font in the file.
;

hard_way_to_system:
	lea	bx,FontName
	
	farptr	lpFontFile,ss,bx
	cCall	AddFontResource,<lpFontFile> ; add the system font
	or	ax,ax
	jz	load_fonts_fon		; couldn't load.  load default

; what size font is needed?

	xor	ax,ax			; default to size 0
	mov	bx,dataoffset szWindows
	mov	cx,dataoffset szSystemFontSize

	farptr	lpszWindows,ds,bx
	farptr	lpszSystemFontSize,ds,cx

	cCall	GetProfileInt,<lpszWindows, lpszSystemFontSize, ax>

	les	bx,lpPFont_Table
	mov	cx,Num_Phys_Fonts

; scan the PFT for our font (it contains only what was in the font file
; we just loaded.

look_for_magic_font:
	cmp	es:[bx].PixHeight,ax	; is this our font?
	je	found_our_font

	add	bx,SIZE PFont		; move on to next entry
	loop	look_for_magic_font

	mov	cx,Num_Phys_Fonts	; default to first one in list

found_our_font:
	sub	cx,Num_Phys_Fonts
	neg	cx			; this be the font index

	mov	ax,cx

; AX = index of THE SYSTEM FONT
;
; we need to remember this for later purposes.

finish_system_setup:
	mov	SystemFontIndex,ax

	mov	cx,SIZE PFont
	mul	cx

	mov	bx,ax			; ES:BX --> system PFont
	mov	es:[bx].PID_Handle,0	; can you say "below the line"?
					; !!!EMS stuff that should die!!!

; need to look for fixed-pitch system font, if there is one.  
; if win.ini tells us to read one, we get it out of the appropriate
; file and set up the index to it.  if not, it is made to look like
; the standard system font (gets done in gdiinit.asm).

fixed:
public fixed
	xor	ax,ax
	lea	bx,FontName
	mov	ss:[bx],ax		; NULL character for default string

	mov	cx,dataoffset szBoot
	push	ds
	push	cx			; "windows"
	mov	cx,dataoffset szFixedFon
	push	ds
	push	cx			; search string
	push	ss
	push	bx			; NULL string default

	push	ss
	push	bx			; return room for file name

	mov	ax,MAX_FILE_NAME-1
	push	ax

	mov	cx,dataoffset szSystemIni
	push	ds
	push	cx

	cCall	GetPrivateProfileString

	lea	bx,FontName		; SS:BX --> returned string
	cmp	byte ptr ss:[bx],0
	je	no_fixed_system_font

	farptr	lpFontFile,ss,bx
	cCall	AddFontResource,<lpFontFile> ; add the fixed pitch font
	or	ax,ax			; did things load successfully?
	jnz	@F
	jmp	IF_exit 		; couldn't load
@@:
	mov	dx,Num_Phys_Fonts
	dec	dx			; 0-based index to font
	jmps	set_fixed_system_font

no_fixed_system_font:
	mov	dx,SystemFontIndex

set_fixed_system_font:
	mov	SystemFixedFontIndex,dx

; now add the terminal font

	push	cs
	push	nresOFFSET OemFontFile	; push lp to "OEMFONTS.FON"
	cCall	AddFontResource 	; args on stack, add the terminal font
	or	ax,ax
	jz	IF_ext			; couldn't load

; now we add the atom "Terminal" to the atom table.  this is done so 
; that we can easily identify a Terminal font during later processing

	push	cs
	push	nresOFFSET szTerminal	; get lp to "Terminal"
	cCall	GDIAddAtom		; add the Terminal atom
	mov	TerminalFontAtom,ax	; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_ext			; couldn't add

; now we add the atom "Small San Serif" to the atom table.

	push	cs
	push	nresOFFSET szSmallSan	; get lp to "Small San Serif"
	cCall	GDIAddAtom		; add the Small San Serif atom
	mov	SmallSan_atom,ax	; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_ext			; couldn't add

; now we add the atom "Small Serif" to the atom table.

	push	cs
	push	nresOFFSET szSmallSerif ; get lp to "Small San Serif"
	cCall	GDIAddAtom		; add the Small Serif atom
	mov	SmallSerif_atom,ax	; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_ext	 		; couldn't add

; now we add the atom "Symbol" to the atom table.

	push	cs
	push	nresOFFSET szSymbol	; get lp to "Symbol"
	cCall	GDIAddAtom		; add the Symbol atom
	mov	Symbol_atom,ax		; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_ext			; couldn't add

; now we add the atom "ZapfDingbats" to the atom table.

	push	cs
	push	nresOFFSET szZapfDingbats ; get lp to "ZapfDingbats"
	cCall	GDIAddAtom		; add the ZapfDingbats atom
	mov	ZapfDingbats_atom,ax	; 0 ==> error,	nonzero ==> success
	or	ax,ax
IF_ext:	jz	IF_exit 		; couldn't add

; now we add the atom "Zapf Dingbats" to the atom table.

	push	cs
	push	nresOFFSET szZapf_Dingbats ; get lp to "Zapf Dingbats"
	cCall	GDIAddAtom		; add the Zapf Dingbats atom
	mov	Zapf_Dingbats_atom,ax	; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_exit 		; couldn't add

; now we add the atom "Helv" to the atom table.

	push	cs
	push	nresOFFSET szHelv	; get lp to "Helv"
	cCall	GDIAddAtom		; add the Helv atom
	mov	Helv_atom,ax		; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_exit 		; couldn't add

; now we add the atom "TmsRmn" to the atom table.

	push	cs
	push	nresOFFSET szTmsRmn	; get lp to "TmsRmn"
	cCall	GDIAddAtom		; add the Helv atom
	mov	TmsRmn_atom,ax		; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_exit 		; couldn't add

; now we add the atom "Tms Rmn" to the atom table.

	push	cs
	push	nresOFFSET szTms_Rmn	; get lp to "Tms Rmn"
	cCall	GDIAddAtom		; add the Helv atom
	mov	Tms_Rmn_atom,ax 	; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_exit 		; couldn't add

; now we add the atom "MS Serif" to the atom table.

	push	cs
	push	nresOFFSET szMSSerif	; get the lp to "MS Sans Serif"
	cCall	GDIAddAtom
	mov	MS_Serif_atom, ax
	or	ax, ax
	jz	IF_exit

; now we add the atom "MS Sans Serif" to the atom table.

	push	cs
	push	nresOFFSET szMSSanSerif	; get the lp to "MS Sans Serif"
	cCall	GDIAddAtom
	mov	MS_Sans_Serif_atom, ax
	or	ax, ax
	jz	IF_exit

; now we add the atom "System" to the atom table.

	push	cs
	push	nresOFFSET szSystem	; get lp to "System"
	cCall	GDIAddAtom		; add the System atom
	mov	System_atom,ax		; 0 ==> error,	nonzero ==> success
	or	ax,ax
	jz	IF_exit 		; couldn't add

; now we add the atom "FixedSys" to the atom table.

	push	cs
	push	nresOFFSET szFixedSys	; get lp to "FixedSys"
	cCall	GDIAddAtom		; add the FixedSys atom
	mov	FixedSys_atom,ax	; 0 ==> error,	nonzero ==> success

IF_exit:
cEnd

; We do default font substitutions because it's the right thing
;  to do. Basically we want it as easy as possible to get
;  TrueType fonts.
;
;ATM			Win Vector		Win TrueType
;-------		----------------	------------
;ArialPS					Arial
;TimesNewRomanPS				Times New Roman
;			Roman			Times New Roman
;			Modern			Arial
;			Script			Lucida Calligraphy
;
;Mac TrueType/PS	Win PS driver
;------------------	----------------
;Helvetica		Helvetica		Arial
;Times			Times			Times New Roman
;Courier		Courier 		Courier New
;Symbol 		Symbol			Symbol
;Bookman		Bookman 		Bookman Old Style
;Palatino		Palatino		Book Antiqua
;Avant Garde		AvantGarde		Century Gothic
;New Century Schlbk	NewCenturySchlbk	Century Schoolbook
;Helvetica Narrow	Helvetica-Narrow	Arial Narrow
;Zapf Chancery		ZapfChancery		Monotype Corsiva
;Zapf Dingbats		ZapfDingbats		Monotype Sorts

ICOUNT = 0			; used to calculate size needed for subst table

SubIt	macro	subbee,subber
db	&subbee,0, &subber,0
ICOUNT = ICOUNT + 1
endm

hey_boy:
SubIt 'Helv',		    'MS Sans Serif'
SubIt 'TmsRmn', 	    'MS Serif'
SubIt 'Tms Rmn',	    'MS Serif'
SubIt 'ArialPS',	    'Arial'
SubIt 'Arial MT',           'Arial'
SubIt 'TimesNewRomanPS',    'Times New Roman'
;SubIt 'Roman', 	     'Times New Roman'	; Excel uses charset of 0!
;SubIt 'Modern',	     'Arial'
;SubIt 'Script',	     'Lucida Calligraphy'
SubIt 'Helvetica',	    'Arial'
SubIt 'Times',		    'Times New Roman'
SubIt 'Times Roman',	    'Times New Roman'
SubIt 'Bookman',	    'Bookman Old Style'
SubIt 'Palatino',	    'Book Antiqua'
SubIt 'AvantGarde',	    'Century Gothic'
SubIt 'Avant Garde',	    'Century Gothic'
SubIt 'New Century Schlbk', 'Century Schoolbook'
SubIt 'NewCenturySchlbk',   'Century Schoolbook'
SubIt 'NHelvetica Narrow',  'Arial Narrow'
SubIt 'Helvetica-Narrow',   'Arial Narrow'
SubIt 'Zapf Chancery',	    'Monotype Corsiva'
SubIt 'ZapfChancery',	    'Monotype Corsiva'
SubIt 'Zapf Dingbats',	    'Monotype Sorts'
SubIt 'ZapfDingbats',	    'Monotype Sorts'
SubIt 'Prev',		    'Preview'
wNull		db  0			;NULL string MUST BE AFTER ABOVE
szSubstitute	db  'FontSubstitutes', 0

cProc	InitNameSubst, <NEAR, PUBLIC>, <si, di>
	localW	pStackTop
	localW	iLoop
	localW	nTableSize
	localD	lpKeyNames
	localV	pReplacementName, LF_TT_FACESIZE
cBegin
	assumes ds, Data
        cld                             ;don't take any chances

	cCall	GlobalAlloc, <GMEM_MOVEABLE+GMEM_SHARE, 0, 4096>
        or      ax, ax                  ;allocate memory for all key names
        jz      INSExit_0               ;make sure its a valid handle

        mov     si, ax
        sub     di, di                  ;SI:DI-->key names
        mov     lpKeyNames.sel, ax      ;save far ptr to key names array
        mov     lpKeyNames.off, di      ;

        push    cs
        push    nresOFFSET szSubstitute
        push    di
        push    di
        push    cs
        push    offset cs:wNull
        push    si
        push    di
        push    word ptr 4096
        cCall   GetProfileString
	or	ax, ax
	jnz	EESetPtr
        jmp     INSExit_2

INSExit_0:
        jmp     INSExit

EESetPtr:
        mov     es, si
        mov     cx, ax
        sub     ax, ax                  ;ES:DI-->given names array
	cwd
INSFindEntriesLoop:
        repnz   scasb
        inc     dx                      ;accumulate # of key names in DX
        or      cx, cx
        jnz     INSFindEntriesLoop

	mov	iLoop, dx
	shl	dx, 1
	mov	pStackTop, sp		;create array of string lengths on
	sub	sp, dx			;stack
	mov	si, sp			;SS:SP-->base of str len array
	shl	dx, 1
	mov	nTableSize, dx
	.errnz	(size NameSubstData)-4
        mov     di, ax                  ;ES:DI-->given names array
	mov	dx, iLoop
INSFindLengthsLoop:
	mov	cx, -1
repne	scasb				;find terminating NULL
	not	cx			;CX: length of string incl term. NULL
	mov	ss:[si], cx		;save this length
	inc	si
	inc	si
	dec	dx
	jnz	INSFindLengthsLoop

	add	nTableSize, ICOUNT * 4
	cCall	LocalAlloc, <LMEM_MOVEABLE, nTableSize>
	or	ax, ax			;did allocation succeed?
	jnz	@F
	jmp	INSExit_1		;no.  No face name substitution
@@:
	mov	[hSubstTable], ax	;save handle to this table
	mov	di, ax
	LLock	di
	LMHtoP	di			;DS:DI-->given/subst name atom table
	mov	si, sp			;SS:SI-->str length array
	mov	ax, iLoop		;save # of entries in table globally
	mov	[nSubstTableEntries], ax
INSFillTableLoop:
        push    cs
        push    nresOFFSET szSubstitute
        push    seg_lpKeyNames
        push    off_lpKeyNames
        push    cs
        push    offset cs:wNull
        push    ss
        lea     ax, pReplacementName
        push    ax
	push	LF_TT_FACESIZE
        cCall   GetProfileString
	or	ax, ax
        jz      INSSetSubstAtom
        lea     cx, pReplacementName
        cCall   GDIAddAtom, <ss, cx>
INSSetSubstAtom:
	mov	[di].nsdReplacementName, ax
	cCall	GDIAddAtom, <lpKeyNames>
	mov	[di].nsdGivenName, ax
	add	di, size NameSubstData
	lods	word ptr ss:[si]	;AX: length of last used key name
	add	lpKeyNames.off, ax	;point to next name
	dec	iLoop
	jnz	INSFillTableLoop

; now init the default entries

	mov	si,di
	mov	di,offset cs:hey_boy
INS_default_loop:
	cCall	GDIAddAtom,<cs,di>	;get atom for subbee name
	cCall	GetSubstituteNameAtomFar,<ax> ;is there already an entry?
	mov	dx,ax
	mov	bx,cx
	xor	al,al
	smov	es,cs
	mov	cx,-1
	repnz	scasb			;point to subber name
	or	bx,bx
	jnz	INS_sub_exists

INS_add_default:
	inc	iLoop
	mov	[si].nsdGivenName, dx
	cCall	GDIAddAtom,<cs,di>
	mov	[si].nsdReplacementName, ax
	add	si, size NameSubstData

INS_sub_exists:
	xor	al,al
	smov	es,cs
	mov	cx,-1
	repnz	scasb
	cmp	cs:[di],al		; are we done yet?
	jnz	INS_default_loop
	mov	ax, ICOUNT
	add	[nSubstTableEntries],ax

	mov	bx, [hSubstTable]
	LUnlock bx
INSExit_1:
        mov     sp, pStackTop
INSExit_2:
	cCall	GlobalFree,<seg_lpKeyNames>	;selector already in the stack
INSExit:
cEnd

;--------------------------Public-Routine-------------------------------;
; SystemFonStockObject
;
; Make a Logical font corresponding to the system font.
;
; To do this, we need to build up a LogFont with info that is identical
; to the PFont entry.
;
; Entry: 
;
; Returns:	
;			AX = handle of system logical font object
;
; Error Returns: 
;			AX = 0
;
; Registers Destroyed: 
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	SystemFontStockObject,<NEAR,PUBLIC>,<si,di>

	ParmW	FontIndex		; index to font's PFT entry

	LocalV	MrLogFont,%((SIZE LogFont)+LF_FACESIZE)

cBegin
	push	ds			; remember data segment
	mov	ds,lpPFont_Table.hi
	assumes	ds,nothing

	mov	ax,SIZE PFont
	mul	FontIndex
	mov	si,ax			; DS:SI --> system font's PFT entry
	
	lea	di,MrLogFont
	smov	es,ss			; ES:DI --> start of logfont

;!!!!!!!! code stolen from EnumFonts.  we should make into subroutine
	mov	ax,[si].PixHeight
	stosw
	.errnz	lfHeight

	mov	ax,[si].AvgWidth
	stosw
	.errnz	lfWidth - lfHeight - 2

	xor	ax,ax
	stosw
	.errnz	lfEscapement - lfWidth - 2
	stosw
	.errnz	lfOrientation - lfEscapement - 2

; by new request, leave it with its own weight problem
;**; by request from BobGu, always make the system font bold
;**	mov	ax,FW_BOLD
	mov	ax,[si].Weight
	stosw
	.errnz	lfWeight - lfOrientation - 2

	mov	ax,word ptr [si].Italic
	stosw
	.errnz	lfItalic - lfWeight - 2
	.errnz	lfUnderline - lfItalic - 1
	.errnz	Underline - Italic - 1

	mov	al,[si].StrikeOut
	mov	ah,[si].CharSet
	stosw	
	.errnz	lfStrikeOut - lfUnderline - 1
	.errnz	lfCharSet - lfStrikeOut - 1

	mov	al,OUT_STRING_PRECIS	; assume raster font
	mov	cx,[si].pfType
	and	cx,PF_TYPE_MASK		; get the font type
	cmp	cx,PF_VECTOR_TYPE
	jne	logical_outprecis

	mov	al,OUT_STROKE_PRECIS	; looks like vector font

logical_outprecis:
	mov	ah,CLIP_STROKE_PRECIS
	stosw	
	.errnz	lfOutPrecision - lfCharSet - 1
	.errnz	lfClipPrecision - lfOutPrecision - 1

; pretend this font is PROOF_QUALITY for a very special reason: we don't
; want anyone scaling a STOCK system font.  this is important if an app
; alters the logical/device mapping ratio, but is using the STOCK system
; font.  in this case, the numbers are not really logical units at all
; and should not be considered for scaling purposes.

	mov	ax,PROOF_QUALITY OR (VARIABLE_PITCH SHL 8) ; assume var pitch

	mov	cl,[si].PitchAndFamily
	test	cl,1
	jnz	set_pitch_etc

	mov	ah,FIXED_PITCH		; looks like fixed pitch

set_pitch_etc:
	and	cl,0f0h
	or	ah,cl			; get family of font

	stosw	
	.errnz	lfQuality - lfClipPrecision - 1
	.errnz	lfPitchAndFamily - lfQuality - 1

; we still need to copy the face name into the LogFont

	mov	si,[si].FN_Index	; atom for font name

	pop	ds			; restore DS for globals, etc.
	assumes	ds,data

	farptr	lpLogicalFaceName,ss,di
	cCall	GDIGetAtomName,<si,lpLogicalFaceName,LF_FACESIZE>   ; get name
	.errnz	lfFaceName - lfPitchAndFamily - 1

	lea	ax,MrLogFont
	farptr	lpLogFont,ss,ax
	cCall	CreateFontIndirect,<lpLogFont>	; create the object

ifdef	JAPAN	;to return default character set Dec.28, 1990
	mov	dl,MrLogFont.lfCharSet
	xor	dh,dh
endif

cEnd

sEnd	nres
end
