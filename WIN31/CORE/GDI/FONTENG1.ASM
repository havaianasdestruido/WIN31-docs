title	Font Engine Top Level Module
if1
%out	Font Engine 1--interface to GDI's internal font related functions
endif

;********************************Module*Header*********************************
;This file contains functions that implement core support for scalable fonts
;in GDI.  An IFI interface is used to communicate with some external rasterizer
;or any other source of fonts.
;
;Created by Gunter Zieber [GunterZ] some time during the summer of 1990
;******************************************************************************

.286
.xlist
include cmacros.inc
include gdimem.inc
include gdimacro.inc
include gditype.inc
include gdidc.inc
include gdiinfo.inc
include gdilfont.inc
include gdipfont.inc
include fontdefs.inc
include gdifeng.inc
include gdixform.inc
include gdipen.inc
include gdibitm.inc
include gdirgn.inc
include gdiobj.inc
.list

externFP	GetProfileString	;in KERNEL
externFP	GetProfileInt
externFP	GetPrivateProfileString
externFP	GetProcAddress
externFP	GlobalAlloc
externFP	GlobalReAlloc
externFP	GlobalLock
externFP	GlobalUnlock
externFP	GlobalFree
externFP	GlobalFix
externFP	GlobalUnfix
externFP	LongPtrAdd
externFP	AllocSelector
externFP	FreeSelector
externFP	GetSelectorBase
externFP	SetSelectorBase
externFP	GetSystemDirectory
externFP	GetWindowsDirectory
externFP	FindResource
externFP	LoadResource
externFP	FreeResource
externFP	GetCurrentTask
ifdef		DEBUG
externFP	OutputDebugString	;only in debug version of GDI
endif
externNP	InitEFT 		;in FONTENG3.ASM
externNP	ScanEFT
externNP	AddEFTEntry
externNP	CreatePFont
externFP	SetFontContextFar	;in FONTENG4.ASM
externFP	InitCharWidths
externNP	LockBits
externNP	UnlockBits
externNP	EngineMakeWidthArray
externNP	BltBmp			;in PATBL.ASM
externFP	BltBmpFar		;in PATBL.ASM
externNP	DoPFontStuff		;in FONTENG3.ASM
externFP	DrawOutline		;in SCAN.C
externFP	SimExtTextOut		;in TEXTSIMS.C
externFP	GDIAddAtom		;in HELPER.ASM
externFP	GDIFindAtom
externFP	GDIGetAtomName
externFP	PolygonGuts2		;in POLYHELP.C
externFP	RSin			;in TRIG.ASM
externFP	RCos
externFP	MulDiv			;in MULDIV.ASM

externFP	FracSqrtFar		;in THUNK16.ASM
externFP	Em2FontHeight

externFP	GetTextColor
externFP	GetBkColor
externFP	GetNearestColor
externFP	CreateSolidBrush
externFP	CreatePen
externFP	SelectObject
externFP	DeleteObject
externNP	LPtoSP
ExternFP	IsColorPaletteBased	; in COLOR.ASM

externFP	SetBkColor
externFP	SetTextColor

externFP	SetMapMode
externFP	SaveDC
externFP	RestoreDC

ifdef	INTERNAL
externFP    FdEnable
externFP    FdLoadFontFile
externFP    FdQueryFaces
externFP    FdQueryCharAttr
if1
%out	Rasterizer internal to GDI in this version!
endif
else
externFP	LoadLibrary
endif

ifdef	DBCS
externFP    IsDBCSLeadByte
endif

;misc. definitions used only in this file.

FILENAME_INDEX		equ 1		;resource index of TT file name
RT_FILENAME		equ 0CCH	;type of predefinded, user defined res.
INT0TRAP		=   0		;if debug and set, re-route div by 0
PATH_LENGTH		equ 128
SIZE_COUNTRY_NAME	equ 4
SIZE_LANGUAGE_STRING	equ 128
MAGIC_THRESHOLD 	equ 256
PATBLT_HI		equ 00f0h
PATBLT_LO		equ 0021h
STACK_SLOP		equ 1024	;want to leave 1K to display driver
STACK_TOP		equ 000Ah	;defined in ...\core\kernel\KDATA.ASM
POINT_SIZE		equ 24		;enumerate fonts at 24 points


sBegin	Data
GlobalW 	hEngineHeap, 0
GlobalW 	TNR_atom,0
GlobalW 	Arial_atom,0
GlobalW 	Courier_atom,0
GlobalW 	nLanguageCode, 0	;default to USA
ifdef	IDEBUG
GlobalW 	    wNoise, 0
endif
GlobalW 	    wRasterizerEnabled, 0
GlobalW 	    nOutlineThreshold, MAGIC_THRESHOLD
ifndef	INTERNAL			;if rasterizer is external define
	GlobalW     hRasterizer, 0	;handle to rasterizer
	GlobalD     lpfnLoadFontFile, 0 ;next 10 entries must be in this order
	GlobalD     lpfnUnloadFontFile, 0
	GlobalD     lpfnQueryFaces, 0
	GlobalD     lpfnOpenFontContext, 0
	GlobalD     lpfnSetFontContext, 0
	GlobalD     lpfnCloseFontContext, 0
	GlobalD     lpfnQueryFaceAttr, 0
	GlobalD     lpfnQueryCharAttr, 0
	GlobalD     lpfnQueryMetrics, 0
	GlobalD     lpfnConvertFile, 0
public	NUM_ENTRY_POINTS
NUM_ENTRY_POINTS    equ ($-offset lpfnLoadFontFile) shr 2
endif
externW 	DeviceFontVersion
externW 	hEFTHandle		;in FONTENG3.ASM
externW 	pCharXlateTable 	;in FONTENG4.ASM
externD 	hFontContext		;in FONTENG4.ASM
externW 	Symbol_atom		;in INITFONT.ASM
externW 	ZapfDingbats_atom	;in INITFONT.ASM



sEnd	Data

createSeg _DATA_T2, T2Data, byte, public, FAR_DATA
sBegin	T2Data
sEnd	T2Data


createSeg _INIT,FontEngineInit,byte,public,CODE
sBegin	FontEngineInit
assumes cs,FontEngineInit
assumes ds,Data

cProc	GetAtomForName, <NEAR, PUBLIC>, <ds, es>
cBegin
	push	ds
	push	si			;pass name to GDIAddAtom

        smov    es, ds
        xchg    di, si
        xor     ax, ax
        mov     cx, -1
        repnz   scasb
        xchg    di, si

	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cCall	GDIAddAtom
cEnd

szTrueType	db  'TrueType', 0
ifndef	INTERNAL
szRasterizer	db  'T2.DLL', 0
endif
szTTEnable	db  'TTEnable', 0
szTTOnly	db  'TTOnly', 0
szChooseTTCol	db  'TTIfCollisions',0
szChooseTTNoFN	db  'TTIfNoFontname',0
szOutlineThr	db  'OutlineThreshold', 0
ifdef	IDEBUG
szNoise 	db  'EnableNoise', 0
endif
szIntl		db  'intl', 0
szsLanguage	db  'sLanguage', 0
szUSA		db  'USA', 0
szLanguage	db  'language', 0
szSetupInf	db  'setup.inf', 0
LEN_SETUPINF	equ $-offset szSetupInf
szTNR		db  'Times New Roman',0
szArial 	db  'Arial',0
szCourier	db  'Courier New',0

;********************************Public*Routine********************************
;this function is called from AddFontResource to install an engine font.
;on entry: ES:SI-->font directory--resource index
;
;Returns: index of entry where font was added
;Error return: -1
;******************************************************************************

cProc   AddEngineFont, <NEAR, PUBLIC>,<si,di,ds>
	parmW	nFonts
	parmW	hResource

	localD	lpResource
	localW	hResTTFName
	localW	aFileNameAtom
	localW	SymbolAtom
	localW	ZapfAtom
	localW	aFamily
	localW	nCount
	LocalW	nAddIndex
	localB	bIFIFlags
cBegin
	assumes ds, Data
	mov	hResTTFName, 0
	test	[wRasterizerEnabled], RASTERIZER_ENABLED ;is rasterizer enabled?
	jz	AEFFatalError_00	;no.  Cannot load this font.
	cld				;take no chances
	mov	ax,Symbol_atom		;get atom for "Symbol"
	mov	SymbolAtom,ax		;make local copy
	mov	ax,ZapfDingbats_atom	;get atom for "ZapfDingBats"
	mov	ZapfAtom,ax
	mov	lpResource.sel, es	;save ptr for resource locally
	mov	lpResource.off, si

;Verify Windows and GDI (current release number) version numbers.  If the
;release number in the font resource is less than what this version of GDI
;requires the font resource will not be loaded and the API returns failure.

	lea	di, [si].rfhHeader.fhCopyright
	sub	ax, ax
	mov	cx, fhType-fhCopyright
repne	scasb
	cmp	word ptr es:[di], WIN_VERSION
	jb	AEFFatalError_00
	cmp	word ptr es:[di][2], GDI_VERSION
	jb	AEFFatalError_00

	mov	ax, RT_FILENAME 	;equ 10
	cwd				;makes DX==0
	.errnz	RT_FILENAME and 8000h
	mov	bx, FILENAME_INDEX
	cCall	FindResource, <hResource, dx, bx, dx, ax>
	or	ax, ax
	jz	AEFFatalError_00
	cCall	LoadResource, <hResource, ax>
	or	ax, ax
	jnz	AEFCopyName
AEFFatalError_00:
	jmp	AEFFatalError

AEFCopyName:
	mov	hResTTFName, ax 	;save this handle for exit cleanup
        mov     si, ax                  ;save handle to resource in si
	cCall	GlobalLock, <ax>
	or	dx, dx
        jz      AEFFatalError_00

        push    hEngineHeap             ;save the handle to heap in di
        push    si                      ;resource id parameter to GlobalUnlock
	mov	ds, dx
	assumes ds, nothing
        mov     si, ax                  ;DS:SI-->file name of TT font file
        lea     di, [si][1]
	cCall	GetAtomForName
        mov     bh, -1                  ;need to mark case where an abs path
        mov     bl, [di]                ;is given.  In that case clear MSB of
        sub     bl, ':'                 ;file name atom.
        neg     bl                      ;sets CY if not absolute path
        rcr     bh, 1                   ;clears MSB of BH if not absolute path
        and     ah, bh                  ;clear MSB of atom of abs path
	mov	aFileNameAtom, ax
        cCall   GlobalUnlock
        assumes ds, Data
        pop     ds                      ;hEngineHeap
        sub     si, si                  ;DS:SI == pEngineHeap
	lodsw				;AX: # of fonts in data base
	.errnz	efhNumEntries
	mov	cx, ax			;save it in CX
	mov	nCount, ax
	lodsw				;AX: general flags for FE data base
	.errnz	efhFlags-efhNumEntries-2
	test	ax, FE_PACKED_DENSLY
	jz	AEFFindEntry

	lodsw				;AX: # of entries we have room for
	.errnz	efhMaxEntries-efhFlags-2
	.errnz	(size EFontFEHeader)-6
	cmp	ax, cx			;is there enough room left?
	ja	AEFHaveRoom		;yes
AEFGrowTable:
	mov	ax, size EFontBasicData ;first get current size of heap, then
	mul	nCount			;add how much to grow it by
	add	ax, FE_HEAP_INCREMENT * (size EFontBasicData)
	add	ax,(size EFontFEHeader)	; need room for header, too
        cCall   GlobalReAlloc, <ds,dx,ax,GMEM_MOVEABLE+GMEM_ZEROINIT>
	or	ax, ax
	jz	AEFFatalError_1

        mov     si, efhMaxEntries       ;DS:SI-->max # entries in FE data base
	add	word ptr [si], FE_HEAP_INCREMENT
	inc	si
	inc	si			;DS:SI-->1st entry in FE Data Base
	.errnz	(size EFontFEHeader)-6
	mov	cx, nCount
AEFHaveRoom:
	mov	ax, size EFontBasicData
	mul	cx
	add	si, ax			;DS:SI-->where to put this entry
        sub     bx, bx
	mov	nAddIndex,cx		; index for this guy
	jmps	AEFHavePtr

AEFFindEntry:
	lodsw				;AX: max # of entries in FE table
	.errnz	efhMaxEntries-efhFlags-2
	.errnz	(size EFontFEHeader)-6
	mov	cx, ax			;make that the loop count
	mov	nAddIndex,ax		; need this for getting real index
        sub     bx, bx                  ;need to get at header soon
	sub	ax, ax			;if name==0 then have vacant entry
AEFFindEntryLoop:
	cmp	[si].efbSizeEM, ax
	je	AEFEntryFound
	add	si, size EFontBasicData
	loop	AEFFindEntryLoop
					;no empty slot found.  Mark table as
	or	[bx].efhFlags, FE_PACKED_DENSLY
	jmps	AEFGrowTable		; densly packed and make more entries

AEFFatalError_1:
AEFFatalError:
	mov	ax,-1			; error return
	jmp	AEFExit

AEFEntryFound:
	sub	nAddIndex,cx		; index for this guy
	dec	cx			;check if table densly packed (CX==1)
	jnz	AEFHavePtr		;not packed densly

	or	[bx].efhFlags, FE_PACKED_DENSLY
AEFHavePtr:				;DS:SI-->where to put this entry
	inc	[bx].efhNumEntries	;account for new entry

	mov	bx, si			;save offset to beginning of entry
	mov	di, si			;DS:DI-->where to store FE DB entry
	.errnz	efbType
	smov	es, ds			;ES:DI-->where to store FE data base
	assumes es, nothing		; entry
	lds	si, lpResource		;DS:SI-->font dir entry for this font
	lea	si, [si].rfhHeader.fhType
	mov	dx, si			;save offset to fhType of font dir
	sub	ax, ax
	movsw				;copy type field
	.errnz	efbType
	movsw				;copy point size==Em[N]
	.errnz	efbSizeEM-efbType-2
	stosw				;placeholder for hFF
	stosw
	.errnz	efbHff-efbSizeEM-2
	.errnz	efbAscent-efbHff-4
	add	si, 4			;skip meaningless Hff field
	mov	cx, (fhWidthBytes-fhAscent) shr 1
rep	movsw				;copy efbType through efbBreakChar
if ((fhWidthBytes-fhAscent) and 1)
	movsb
endif
	.errnz	(fhWidthBytes-fhAscent)-(efbFlags-efbAscent)
	stosb				;add filler byte
	.errnz	efbFlags-efbBreakChar-1
	.errnz	efbMinSize and 1	;want to be word aligned in data struct

	add	si, fhBitsPointer-fhWidthBytes
	movsw
	.errnz	efbMinSize-efbFlags-1
	movsw
	.errnz	efbCharBias-efbMinSize-2
	mov	si, dx			;DS:SI-->fhType
	mov	al, byte ptr [si].efbType[1]	;AL: IFI bold/italic/etc bits
	mov	bIFIFlags, al		;save for later

	mov	si, [si][fhFace-fhType] ;DS:SI-->Name strings
	cCall	GetAtomForName
	stosw
	mov	aFamily, ax		;keep atom for family name

; force correct charset for Symbol and ZapfDingBats.
;
; -amitc- 01/08/92.

	cmp	ax,SymbolAtom		; Symbol and Zapf Dingbats may
	jz	@F			;  have the wrong charset, so
	cmp	ax,ZapfAtom		;  we force them to symbol charset
	jnz	no_force
@@:	mov	byte ptr es:[di].[efbCharSet-efbFaceAtom],SYMBOL_CHARSET
no_force:

	.errnz	efbFamilyAtom-efbCharBias-2
	cCall	GetAtomForName
	stosw
	.errnz	efbFaceAtom-efbFamilyAtom-2
	cCall	GetAtomForName
	stosw
	.errnz	efbSubFaceAtom-efbFaceAtom-2
	mov	ax, aFileNameAtom
	stosw
	.errnz	efbFileNameAtom-efbSubFaceAtom-2

;now check if this is a bold or italic font.  If so, check if it is the first
;one for this font family.  In that case proceed normally.  Otherwise, set
;a flag that will cause this font to be enumerated by face name only.

	sub	di, size EFontBasicData ;ES:DI-->start of the entry
	mov	al, bIFIFlags		;AL: IFI bold/italic/etc bits
	mov	ah, IFIMETRICS_ITALIC or IFIMETRICS_BOLD or IFIMETRICS_REGULAR
        mov     si, size EFontFEHeader  ;ES:SI-->base of FE data base
	and	al, ah			;AL: secondary search key
        jz      AEFSpecialFont          ;not a regular or bold or italic font
AEFBrowseFonts:
	mov	cx, nCount		;CX: loop count-1
	inc	cx			;CX: loop count
	mov	dx, aFamily		;DX: primary search key
	sub	si, size EFontBasicData ;have ptr update logic at top of loop

AEFScanLoop:
	add	si, size EFontBasicData
	mov	bx, es:[si].efbFamilyAtom
	cmp	bx, dx			;check if family atoms are the same
	je	AEFCheck2ndKey		;yes. Now check attributes
	neg	bx			;if BX==0 skip this entry all together
	jnc	AEFScanLoop		;next entry and keep loop counter
AEFContinueScan:
	loop	AEFScanLoop		;next entry and update loop counter
	jmps	AEFCheckEmbedding	;no dupe found

AEFSpecialFont:
	or	es:[di].efbFlags, ENUM_THIS_ONE or ENUM_FACE_ONLY
        jmps    AEFBrowseFonts

AEFCheck2ndKey:
	mov	bl, byte ptr es:[si].efbType[1] ;now check 2nd key
	and	bl, ah
	cmp	bl, al
	je	AEFCheckIfCurrentEntry
	loop	AEFScanLoop		;next entry and update loop counter
	jmps	AEFCheckEmbedding	;no dupe found

AEFCheckIfCurrentEntry:
	cmp	di, si
	je	AEFContinueScan
AEFEnumByFace:
	mov	al, es:[di].efbFlags
        and     al, not ENUM_THIS_ONE
        or      al, ENUM_FACE_ONLY
        mov     es:[di].efbFlags, al

AEFCheckEmbedding:
	xor	ax,ax
	test	es:[di].efbType, PF_ENCAPSULATED
	jz	@F
	push	es
	call	GetCurrentTask
	pop	es
@@:	mov	es:[di].efbPixWidth,ax	;!!! change the name of the element

	mov	ax, nAddIndex
AEFExit:
	mov	cx, hResTTFName
	jcxz	@f
	save	<ax>
	cCall	FreeResource, <cx>
@@:
cEnd

;*******************************Public*Routine*********************************
;In this routine we look for all engine-font faces available in the system.
;Data structures are set up for each font available.
;DS is locked on entry.
;This routine is called from GDIINIT
;******************************************************************************


wNull   dw      0

cProc	InitFontEngine, <NEAR, PUBLIC>, <si, di>
	localW	iLoop
	localV	pCountryCode, SIZE_COUNTRY_NAME
	localV	pLanguageString, SIZE_LANGUAGE_STRING
	localV	pSysDirString, PATH_LENGTH
	localV	pWinDirString, PATH_LENGTH
cBegin
	assumes ds, Data
	cld
	mov	si, FontEngineInitOFFSET szTrueType
	mov	ax, FontEngineInitOFFSET szTTEnable
	cCall	GetProfileInt, <cs,si, cs,ax, 1> ;by default enable rasterizer
	neg	ax
	and	ax, RASTERIZER_ENABLED
ifndef	INTERNAL
	jnz	@f
	jmp	ErrorExit_00

@@:
else
	jz	ErrorExit_00
endif
	mov	[wRasterizerEnabled], ax

	mov	ax, FontEngineInitOFFSET szTTOnly
	cCall	GetProfileInt, <cs, si, cs, ax, 0>
	neg	ax
	and	ax,USE_TT_ONLY
	or	[wRasterizerEnabled], ax

	mov	ax, FontEngineInitOFFSET szChooseTTCol
	cCall	GetProfileInt, <cs, si, cs, ax, 0>
	neg	ax
	and	ax,TTF_COLLISION_TO_TT
	or	[wRasterizerEnabled], ax

	mov	ax, FontEngineInitOFFSET szChooseTTNoFN
	cCall	GetProfileInt, <cs, si, cs, ax, 0>
	neg	ax
	and	ax,TTF_NO_NAME_TO_TT
	or	[wRasterizerEnabled], ax

	push	cs
	push	si
	push	cs
	push	FontEngineInitOFFSET szOutlineThr
	push	MAGIC_THRESHOLD
	cCall	GetProfileInt
	mov	[nOutlineThreshold], ax

ifdef	IDEBUG
	mov	ax, FontEngineInitOFFSET szNoise
	cCall	GetProfileInt, <cs, si, cs, ax, di>
	mov	[wNoise], ax		;save flag to output debug string
endif
ifndef	INTERNAL
	mov	ax, FontEngineInitOFFSET szRasterizer
	cCall	LoadLibrary, <cs, ax>
	cmp	ax, 32
	jb	ErrorExit_0

	mov	[hRasterizer], ax	;save module handle to rasterizer
	mov	iLoop, NUM_ENTRY_POINTS ;need to addresses for 10 entry points
	mov	di, DataOFFSET lpfnLoadFontFile
	mov	si, 100 		;ordinal of 1st entry point
IFEGetEntryPointsLoop:
        push    hRasterizer
        push    cs
        push    offset cs:wNull
        push    si
        cCall   GetProcAddress
	mov	[di], ax		;save offset to entry point
	mov	[di][2], dx		;save selector to entry point
	inc	si			;get ready for next entry point
	add	di, 4
	dec	iLoop
	jnz	IFEGetEntryPointsLoop
else
	cCall	FdEnable		; need to enable for static link
endif
	cCall	InitEFT 		;initialize house keeping data base
	or	ax, ax			;was it successful?
	jnz	IFEPreProcOkay		;yes
ErrorExit_00:
	jmps	ErrorExit_0		;NO!  Exit now--don't install FE

ErrorExit_1:
	cCall	GlobalFree, <hEFTHandle>
	mov	[hEFTHandle], 0
ErrorExit_0:
	sub	ax, ax			;show failure
	mov	[hEngineHeap], ax	;show engine not initialized
	mov	[wRasterizerEnabled], ax  ;cannot use rasterizer
	jmp	IFEExit

IFEPreProcOkay:
	push	GMEM_MOVEABLE or GMEM_ZEROINIT or GMEM_SHARE
	push	0
	push	FE_INIT_HEAP_SIZE
	cCall	GlobalAlloc
	or	ax, ax
	jz	ErrorExit_1

        mov     [hEngineHeap], ax       ;save handle to data base in GDI's DS
        push    ds                      ;save data segment

        assumes ds, nothing             ;DS: newly created FE data base
        mov     ds, ax                  ;DS:0-->FE data base header
        sub     bx, bx                  ;initialize FE data base header
        sub     ax, ax
        mov     [bx].efhMaxEntries, FE_HEAP_INCREMENT
        mov     [bx].efhNumEntries, ax   ;no entries added yet
	inc	ax			;AX: 1
	.errnz	FE_PACKED_DENSLY-01
        mov     [bx].efhFlags, ax        ;set "densly packed" flag
	pop	ds			;restore DS=Data and clean up after
	assumes ds, Data		; ourselves.

	push	cs
	push	FontEngineInitOFFSET szIntl
	push	cs
	push	FontEngineInitOFFSET szsLanguage
	push	cs
	push	FontEngineInitOFFSET szUSA
	lea	si, pCountryCode	;SS:SI-->where to store country code
	push	ss
	push	si
	push	SIZE_COUNTRY_NAME
	cCall	GetProfileString	;get country code string

	push	cs
	push	FontEngineInitOFFSET szLanguage
	push	ss
	push	si
	push	cs
	push	offset cs:wNull 	;SS:AX-->default string==NULL
	lea	ax, pLanguageString
	push	ss
	push	ax
	push	SIZE_LANGUAGE_STRING
	lea	di, pSysDirString
	push	ss			;pass string to fully qualified path
	push	di			;to SETUP.INF
	cCall	<far ptr GetSysDirStringFar>	;get system directory string
	mov	si, FontEngineInitOFFSET szSetupInf
	mov	cx, LEN_SETUPINF shr 1
rep	movs	word ptr es:[di], word ptr cs:[si]
if (LEN_SETUPINF and 1)
	movs	byte ptr es:[di], byte ptr cs:[si]
endif
	cCall	GetPrivateProfileString
	lea	di, pLanguageString
	smov	es, ss			;ES:DI-->language ID string
	sub	ax, ax			;get string length first
	mov	cx, -1
repne	scasb
	not	cx			;CX: string length INCL. NULL
	lea	di, pLanguageString
	mov	al, ','
repne	scasb
	jcxz	IFEGoodExit
repne	scasb
	jcxz	IFEGoodExit
	mov	si, di			;SS:SI-->language code # string
	mov	bx, 2000h+'0'
IFEAtoILoop:
	lods	byte ptr ss:[si]
	cmp	al, bh			;is it a space or anything less?
	jbe	IFENextIteration
	sub	al, bl
	imul	di, [nLanguageCode], 10
	add	di, ax
	mov	[nLanguageCode], di
IFENextIteration:
	loop	IFEAtoILoop

;At this point we need to check if we're on a regular Windows installation
;or on a network installation.	If the Windows dir string is a subset of the
;system dir string then we're in a regular setup.

	lea	si, pWinDirString
	cCall	GetWindowsDirectory, <ss, si, PATH_LENGTH>
	mov	cx, ax
	jcxz	IFEGoodExit
	smov	es, ss
	lea	di, pSysDirString
repe	cmps	byte ptr ss:[si], byte ptr es:[di]
	jnz	IFEGoodExit		;not a regular Windows setup
	or	[wRasterizerEnabled], REGULAR_SETUP
IFEGoodExit:
	push	cs				; can't get cmacros
	push	FontEngineInitOFFSET szTNR	;  to push just the
	cCall	GDIAddAtom			;  offset!
	mov	TNR_atom,ax
	push	cs
	push	FontEngineInitOFFSET szArial
	cCall	GDIAddAtom
	mov	Arial_atom,ax
	push	cs
	push	FontEngineInitOFFSET szCourier
	cCall	GDIAddAtom
	mov	Courier_atom,ax
	mov	ax, 1			;show success
IFEExit:
cEnd

sEnd	FontEngineInit


createSeg _FONTINQ,FontInquery,byte,public,CODE
sBegin	FontInquery
assumes cs,FontInquery
assumes ds,data

cProc	EnumerateEngineFonts, <NEAR, PUBLIC>, <si, di>
	parmW	pDC
	parmD	lpFaceName
	parmD	lpCallBackFunc
	parmD	lpDeviceData
	parmW	wDFlag
	parmW	nEnumTypeFlag

	localW	wHorzRes
	localW	wVertRes
	localW	wRetVal
cBegin
	assumes ds, Data
	sub	ax, ax			;in case we fail
	inc	ax			;return a 1
	test	[wRasterizerEnabled], ax;is FE enabled?
	.errnz	RASTERIZER_ENABLED-1
        jz      EEFExit                 ;no.  No can enumerate
	mov	cx, [hEngineHeap]

	mov	si, pDC 		;DS:SI-->DC
	or	si,si			;test for null pDC
	jne	EEFHasDC		;Has DC
	mov	wHorzRes, 300		;assume 300 DPI device
	mov	wVertRes, 300		;incorrect calls to this function
	jmps	EEFReallyEnumIt
EEFHasDC:
	mov	si, [si].pPDeviceBlock
	test	[si].PhysGDIINFO.dpCaps1, TC_TT_ABLE
	jnz	EEFEnumIt
	test	[si].PhysGDIINFO.dpText, TC_RA_ABLE ;can device do raster fonts??
EEFExit_10:
	jz	EEFExit 		;no, just exit w/o enumerating anything
EEFEnumIt:
        mov     di, [si].dpLogPixelsX
        mov     wHorzRes, di
	mov	di, [si].dpLogPixelsY
        mov     wVertRes, di
EEFReallyEnumIt:
	push	ds			;save GDI's DS=Data
        mov     di, ds                  ;needed in call-back function

	assumes ds, nothing
        mov     ds, cx                  ;
        sub     si, si                  ;DS:SI-->engine font data base

	cmp	[si].efhNumEntries, 0	;are there any faces in here?
        jz      EEFExitCleanup          ;no.  No FE fonts installed.
	arg	<di,wHorzRes,wVertRes,wDFlag,lpFaceName,lpCallBackFunc,lpDeviceData,nEnumTypeFlag>
	cCall	EnumerateEFonts
EEFExitCleanup:
	pop	ds
	assumes ds, Data
EEFExit:
cEnd

;*******************************Public*Routine*********************************
;If lpFaceName is zero enumerate all the face names.  In case that several
;fonts have the same facename pick one of those at random.  If lpFaceName is
;a valid pointer to a facename enumerate all fonts for that given facename.
;On Entry: DS:SI-->engine font data base header.  This header is just one
;word and contains the number of fonts the engine has.
;******************************************************************************

cProc	EnumerateEFonts, <NEAR, PUBLIC>
	parmW	wGDIDataSel
	parmW	wHorzRes
	parmW	wVertRes
	parmW	wDFlag
	parmD	lpszFaceName
	parmD	lpfnCallBack
	parmD	lpDeviceData
	parmW	nEnumTypeFlag

	localW	wNumActualFonts
	localW	aFaceAtom
	localW	wLastRetVal
	localV	szFaceName, LF_FACESIZE ;storage area for facename
cBegin
	cld				;auto increment pointers
	mov	wLastRetVal, 1		;initialize return value to one (okay)
	lodsw				;get the number of actual fonts
	or	ax, ax			;are there any entries in the table?
	jz	EEFDone_10		;no
	add	si, (size EFontFEHeader)-2
	.errnz	efhNumEntries
	.errnz	efhFlags-efhNumEntries-2
	mov	wNumActualFonts, ax	;and store them locally
	mov	di, si			;DS:DI-->1st entry in TT font data base
	cmp	lpszFaceName.sel, 0	;face name enumeration?
	jnz	EEFFaceNameGiven	;no. per face enumeration
	sub	ax, ax
	jmps	EEFSetFaceAtom

EEFSkipEntry:
	add	si, size EFontBasicData ;skip over hole in FE data base
	jmps	EEFEnumerationLoop	;do next enttry

EEFFaceNameGiven:
	push	ds
	mov	ds, wGDIDataSel
	assumes ds, Data
	cCall	GDIFindAtom, <lpszFaceName>
	pop	ds
	assumes ds, nothing
	or	ax, ax			;do we have a font with this name?
	jz	EEFDone_10		;no. exit

EEFSetFaceAtom:
	mov	aFaceAtom, ax		;either 0 or actual atom for fam name

EEFEnumerationLoop:
	cmp	[si].efbSizeEM, 0	;is this a valid entry?
	jz	EEFSkipEntry		;no.  Skip this one
	test	[si].efbType, PF_ENCAPSULATED ;is this a secret entry?
	jz	@F
	jmp	EEFNextIteration	;yes.  Skip this one
@@:	cmp	aFaceAtom, 0		;facename given? (AX!=0)
	jz	EEFDoFamEnumeration
	mov	ax, aFaceAtom		;AX: search key (family name atom)
	mov	cx, wNumActualFonts	;CX: loop counter
EEFScanLoop:
	cmp	[si].efbFamilyAtom, ax	;check if family names match
	je	EEFDoEnumeration_10
        cmp     [si].efbFaceAtom, ax    ;check if face names match
	je	EEFDoEnumeration_10
EEFContinueScan:
	add	si, size EFontBasicData ;DS:SI-->next FE DB entry
	loop	EEFScanLoop
EEFDone_10:
	jmps	EEFDone 		;no match found

EEFDoFamEnumeration:
	cmp	nEnumTypeFlag, 0
	jne	@f
	test	[si].efbFlags, ENUM_FACE_ONLY
	jnz	EEFDoEnumeration	;always want to enumerate this font
@@:
	mov	bx, di			;DS:BX-->1st entry in data base
	mov	ax, [si].efbFamilyAtom	;candidate family name atom
EEFScanFamLoop:
	cmp	bx, si			;loop logic
	je	EEFDoEnumeration
	cmp	nEnumTypeFlag, 0
	jne	@f
	test	[bx].efbFlags, ENUM_FACE_ONLY
	jnz	EEFContinueFamScan	;this font doesn't count
@@:
	test	[bx].efbType, PF_ENCAPSULATED ; is this font secret?
	jnz	EEFContinueFamScan	      ;  yes, ignore
	cmp	[bx].efbFamilyAtom, ax	;have we enumerated this family before?
	je	EEFNextIteration	;yes
EEFContinueFamScan:
	add	bx, size EFontBasicData
	jmps	EEFScanFamLoop

EEFDoEnumeration_10:
	cmp	nEnumTypeFlag, 0
        jne     @f
        test    [si].efbFlags, ENUM_THIS_ONE
        jnz     @f
	test	[si].efbFlags, ENUM_FACE_ONLY
	jnz	EEFContinueScan 	;if some sort of dupe, don't enumerate
@@:
	mov	wNumActualFonts, cx	;save how many fonts are left in DB

EEFDoEnumeration:
	arg	<wGDIDataSel,wHorzRes,wVertRes,wDFlag,lpfnCallBack,lpDeviceData,nEnumTypeFlag>
	cCall	EnumerateFonts
	mov	wLastRetVal, ax 	;save return value
	or	ax, ax
	jz	EEFDone
EEFNextIteration:
	add	si, size EFontBasicData ;DS:SI-->next FE DB entry
	dec	wNumActualFonts
	jz	EEFDone
	jmp	EEFEnumerationLoop
EEFDone:
	mov	ax, wLastRetVal 	;return whatever callback fnct returned
cEnd

cProc	EnumerateFonts, <NEAR, PUBLIC>, <si, di>
	parmW	wDataSel
	parmW	wHorzRes
	parmW	wVertRes
	parmW	wDeviceFlag
	parmD	lpfnCallBack
	parmD	lpDeviceData
	parmW	nEnumTypeFlag

	localW	nNum
	localV	TextMet, %(size NEWTEXTMETRIC)
	localV	LogFnt, %((size LogFont)+(2*LF_FACESIZE)+(LF_TT_FACESIZE))
	localV	ERFont, %(size ERealizedFont)
cBegin
	push	ss
	pop	es			;now let's make a LogFont struct on the
	lea	di, ERFont
	mov	cx, wVertRes
	sub	sp, 4			;MUST provide this space for optimization
	push	POINT_SIZE
	push	cx
	push	72
	cCall	MulDiv
	push	ax
	push	cx
	push	wHorzRes
	push	UNITY
	mov	al, [si].efbItalic
	push	ax
	push	0			;want default width

	cCall	<far ptr EfbToDfFar>

	mov	bx, si			;save current offset (efb) in BX
	lea	di, LogFnt		;ES:DI-->log font structure to fill
	lea	si, ERFont		;SS:SI-->EFont header (scaled)

	add	si, erPixHeight-erType
	movs	word ptr es:[di], word ptr ss:[si]
	.errnz	erPitchAndFamily-erPixHeight-2
	.errnz	lfHeight
	lods	byte ptr ss:[si]	;AL: pitch and family
	mov	cl, al			;save for later
	.errnz	erAvgWidth-erPitchAndFamily-1
	movs	word ptr es:[di], word ptr ss:[si]
	.errnz	lfWidth - lfHeight - 2
	.errnz	erMaxWidth-erAvgWidth-2

	xor	ax,ax			;enum TT fonts as unrotated
	stosw
	.errnz	lfEscapement - lfWidth - 2
	stosw
	.errnz	lfOrientation - lfEscapement - 2

	add	si, erWeight-erMaxWidth
	movs	word ptr es:[di], word ptr ss:[si]
	.errnz	lfWeight - lfOrientation - 2
	.errnz	erCharSet-erWeight-2
	lods	byte ptr ss:[si]
	.errnz	erPixWidth-erCharSet-1
	mov	ch, al

	add	si, erItalic-erPixWidth
	movs	word ptr es:[di], word ptr ss:[si]
	.errnz	lfItalic - lfWeight - 2
	.errnz	lfUnderline - lfItalic - 1
	.errnz	efbUnderline - efbItalic - 1
	.errnz	erStrikeOut-erUnderline-1

	lods	byte ptr ss:[si]
	.errnz	erWeight-erStrikeOut-1
	mov	ah, ch			;AH: character set of font
	stosw	
	.errnz	lfStrikeOut - lfUnderline - 1
	.errnz	lfCharSet - lfStrikeOut - 1

	mov	al,OUT_STROKE_PRECIS
	mov	ah,CLIP_STROKE_PRECIS
	stosw
	.errnz	lfOutPrecision - lfCharSet - 1
	.errnz	lfClipPrecision - lfOutPrecision - 1

	mov	ah, cl
	and	ah, 0f1h		;convert tmPitchAndFamily to log font
	inc	ah			; counterpart
	mov	al,DRAFT_QUALITY

        .errnz  FIXED_PITCH-1
        .errnz  VARIABLE_PITCH-2

	stosw	
	.errnz	lfQuality - lfClipPrecision - 1
	.errnz	lfPitchAndFamily - lfQuality - 1

; with the logical font structure all filled in, we need to fill in the
; font's text metric

	lea	di, TextMet
	add	si, erPixHeight-erWeight
	mov	ax, LogFnt.lfHeight
	lods	word ptr ss:[si]
	stosw
	mov	dx, ax
	.errnz	tmHeight
	.errnz	erPitchAndFamily-erPixHeight-2

	lods	byte ptr ss:[si]	;AL: pitch and family
	mov	cl, al			;save for later
	.errnz	erAvgWidth-erPitchAndFamily-1

	add	si, erAscent-erAvgWidth
	lods	word ptr ss:[si]
	.errnz	erInternalLeading-erAscent-2
	stosw
	.errnz	tmAscent - tmHeight - 2

	sub	ax, dx
	neg	ax
	stosw
	.errnz	tmDescent - tmAscent - 2

	movs	word ptr es:[di], word ptr ss:[si]
	.errnz	tmInternalLeading - tmDescent - 2
	.errnz	erExternalLeading-erInternalLeading-2

	movs	word ptr es:[di], word ptr ss:[si]
	.errnz	tmExternalLeading - tmInternalLeading - 2
	.errnz	erItalic-erExternalLeading-2

	add	si, erAvgWidth-erItalic
	movs	word ptr es:[di], word ptr ss:[si]
	.errnz	tmAveCharWidth - tmExternalLeading - 2
	.errnz	erMaxWidth-erAvgWidth-2

	movs	word ptr es:[di], word ptr ss:[si]
	.errnz	tmMaxCharWidth - tmAveCharWidth - 2
	.errnz	erFirstChar-erMaxWidth-2

	mov	ax, [bx].efbWeight
	stosw
	.errnz	tmWeight - tmMaxCharWidth - 2

	mov	ax, word ptr [bx].efbItalic
	stosw
	.errnz	tmItalic - tmWeight - 2
	.errnz	tmUnderlined - tmItalic - 1
	.errnz	efbUnderline - efbItalic - 1

	mov	al, [bx].efbStrikeOut
	stosb
	.errnz	tmStruckOut - tmUnderlined - 1

	lods	word ptr ss:[si]
	stosw
	.errnz	tmFirstChar - tmStruckOut - 1
	.errnz	tmLastChar - tmFirstChar - 1
	.errnz	erLastChar-erFirstChar-1
	.errnz	erDefaultChar-erLastChar-1

	mov	ah,al				;bias by first char
	add	ax, word ptr ss:[si]
	stosw					; AL = default, AH = break
	.errnz	tmDefaultChar - tmLastChar - 1
	.errnz	tmBreakChar - tmDefaultChar - 1 
	.errnz	erBreakChar-erDefaultChar-1

	mov	al, cl
	or	al, PF_ENGINE_TYPE shl PANDFTYPESHIFT
	mov	ah, [bx].efbCharSet
	stosw
	.errnz	tmPitchAndFamily - tmBreakChar - 1
	.errnz	tmCharSet - tmPitchAndFamily - 1

	xor	ax,ax
	stosw				; no overhang for base fonts
	.errnz	tmOverhang - tmCharSet - 1

	mov	ax, wVertRes
	stosw
	.errnz	tmDigitizedAspectX - tmOverhang - 2

	mov	ax, wHorzRes
	stosw
	.errnz	tmDigitizedAspectY - tmDigitizedAspectX - 2

	mov	al, byte ptr [bx].efbType[1]
	sub	ah, ah
	stosw				;store low word of flags
	xor	ax, ax
	stosw				;high word of flags is zero
	.errnz	ntmFlags-tmDigitizedAspectY-2
	lea	si, [bx].efbSizeEM
	movsw
	.errnz	ntmSizeEM-ntmFlags-4
	lea	si, [bx].efbPixHeight
	movsw
	.errnz	ntmCellHeight-ntmSizeEM-2
	lea	si, [bx].efbAvgWidth
	movsw
	.errnz	ntmAvgWidth-ntmCellHeight-2
	mov	si, bx			;restore offset to base of EFB entry

; now actually call back the supplied user routine.  it gets passed all
; of the information that we just collected.

	push	ds			;save our current DS
	lea	ax, LogFnt.lfFaceName	;SS:AX-->where to put face name
	cmp	nEnumTypeFlag, 0
	jne	EFEnumFontsCorrectly

	mov	dx, [si].efbFamilyAtom
	test	[si].efbFlags, ENUM_FACE_ONLY
	jz	@f
	mov	dx, [si].efbFaceAtom
@@:
	mov	ds, wDataSel		;DS: GDI's data selector
	assumes ds, Data

	push	dx			;pass family or face name atom
	push	ss			;pass dest array
	push	ax
	push	LF_FACESIZE		;BX: max # of chars to get
	cCall	GDIGetAtomName		;go get the atom
	jmps	EFMakeCallBack

EFEnumFontsCorrectly:
	push	[si].efbFamilyAtom
	push	ss			;pass dest array for family name
	push	ax
	push	LF_FACESIZE		;BX: max # of chars to get
	add	ax, LF_FACESIZE
	push	[si].efbFaceAtom
	push	ss			;pass dest array for face name
	push	ax
	push	LF_TT_FACESIZE		;BX: max # of chars to get
	add	ax, LF_TT_FACESIZE
	push	[si].efbSubFaceAtom
	push	ss			;pass dest array subfamily name
	push	ax
	push	LF_FACESIZE		;BX: max # of chars to get
	mov	ds, wDataSel		;DS: GDI's data selector
	assumes ds, Data
	cCall	GDIGetAtomName		;go get the subfamily atom
	cCall	GDIGetAtomName		;go get the face atom
	cCall	GDIGetAtomName		;go get the family atom

EFMakeCallBack:
	lea	ax, LogFnt		;pass log font
	push	ss
	push	ax

	lea	ax, TextMet		;pass text metrics
	push	ss
	push	ax

	mov	ax, ENGINE_FONTTYPE	;set font type
	or	ax, wDeviceFlag
	push	ax			; font type
	
	push	seg_lpDeviceData	;pass client data
	push	off_lpDeviceData
	
	cCall	lpfnCallBack		;make the callback
	pop	ds			;restore DS to FE data base
	assumes ds, nothing
EFDone:
cEnd
sEnd	FontInquery

ifdef	DEBUG
if	INT0TRAP
sBegin	Code
assumes cs, Code

IntZeroProc proc    far 		;Int 0 (div by 0) handler
	int	3			;force breakpoint
	iret				;return to function that caused fault
IntZeroProc endp
sEnd	Code
endif
endif


createSeg _FONTLOAD,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,Data

;***************************Public*Routine*************************************
;this routine is used to fill in the font transform data structure given
;the engine font data structure and some flags indicating the italic,
;underline, and strikeout that may need to be simulated by GDI at TextOut
;time.
;On entry:  DS:SI-->EFont
;	    ES:DI-->Font transform structure to be filled in
;******************************************************************************

cProc	FillFontTransform, <NEAR, PUBLIC>
cBegin
	mov	ax, [si].erPixHeight
	stosw				;copy font height in FT
	.errnz	ftHeight
	mov	ax, [si].erAvgWidth
	stosw				;copy font width into FT
	.errnz	ftWidth-ftHeight-2
	mov	ax, [si].erEscapement
	stosw				;zero escapement for this font
	.errnz	ftEscapement-ftWidth-2
	stosw				;orientation=escapment
	.errnz	ftOrientation-ftEscapement-2
	mov	ax, [si].erWeight
	stosw
	.errnz	ftWeight-ftOrientation-2
	mov	ax, word ptr [si].erItalic
	stosw
	.errnz	ftItalic-ftWeight-2
	.errnz	ftUnderline-ftItalic-1
	.errnz	erUnderline-erItalic-1
	mov	al, [si].erStrikeOut
	stosb
	.errnz	ftStrikeOut-ftUnderline-1
	.errnz	ftOutPrecision-ftStrikeOut-1
	xor	ax,ax
	stosw
	.errnz	ftClipPrecision-ftOutPrecision-1 ; these 2 fields not used
	stosw
	.errnz	ftAccelerator-ftClipPrecision-1
	stosw
	.errnz	ftOverhang-ftAccelerator-2
cEnd

public	GetSysDirStringFar
GetSysDirStringFar  proc far
	call	GetSysDirString
	retf
GetSysDirStringFar  endp

cProc	GetSysDirString, <NEAR, PUBLIC>
cBegin
	assumes ds, nothing
	push	ss
	push	di
	push	PATH_LENGTH
	cCall	GetSystemDirectory
	smov	es, ss
	mov	cx, -1
	sub	ax, ax
ifdef	DBCS
	push	dx
	mov	dx,di
endif
repne	scasb				;want to find length of string
	not	cx			;INCLUDING terminating NULL in CX

ifdef	DBCS

; Let it be back to previous character. We cannot use AnsiPrev since kernel
; isn't ready yet at this boot stage.  YutakaN 8 Dec 1991 <MSKK>

	push	ax
	push	si		
	push	bx
	dec	di			; es:di --> terminating NULL
	mov	si,dx			; load string start address
ScanLoop:
	mov	bx,si			; save current pointer to bx
	mov	al,es:[bx]		; load 1 byte
	cCall	IsDBCSLeadByte,<ax>	; DBCS LeadByte?
	cmc				; if yes 	si+=2
	adc	si, 1			; otherwise 	si+=1
        cmp	si,di			; leach to the end?
        jb	ScanLoop		; no, next byte
	mov	di,bx			; yes, store the result to di
	pop	bx			; now es:di --> the char before NULL
	pop	si
	pop	ax
	pop	dx
	mov	al,'\'			; check if it is the root
	cmp	es:[di],al		;
	inc	di			; set di to pos to store
else
	dec	di			;ES:DI-->terminating NULL
	mov	al, '\'
	cmp	es:[di][-1], al 	;check if it's the root
endif ; DBCS

	je	@f			;is fine as is
	stosw				;append \ and NULL
	inc	cx			;update our count as well
@@:
	dec	di			;ES:DI-->terminating NULL
cEnd

ifdef	IDEBUG
szDBString_0	db  'Entering RealizeEngineFont', 10, 13, 0
szDBString_1	db  'Leaving  RealizeEngineFont', 10, 13, 0
endif

ifdef	DEBUG
szBogusFont	db  'This font is faulty!!! Average width of zero!?!',10,13,0
endif

erStore_FIELD_PREV = -2
erStore_SIZE_PREV = 2

;*******************************Public*Routine*********************************
;This routine generates an engine font object for a given logical font and
;font data base engine font index.
;Assume the data segment is locked down at the time we are called.
;It returns an unlocked handle to an EFont or zero in case this function failed
;******************************************************************************

erStoreInner macro       dest, src, prev, size_, code_asm

  ifnb <size_>
    erStore_SIZE = size_
  else
    erStore_SIZE = 2
  endif

  ifnb <prev>
    erStore_P = er&prev&
    erStore_SIZE_PREV = 2
  else
    erStore_P= erStore_FIELD_PREV
  endif

  ifnb <src>
    ifidn <size_>, <1>
                mov     al, src
    else
                mov     ax, src
    endif
  endif

  irp   line_asm, <code_asm>
        line_asm
  endm

  ifidn <size_>, <1>
                stosb
  else
                stosw
  endif
                .errnz  er&dest& - erStore_P - erStore_SIZE_PREV

  erStore_FIELD_PREV = er&dest&
  erStore_SIZE_PREV = erStore_SIZE

endm

erStore macro dest, src, prev, size_

  erStoreInner <dest>, <src>, <prev>, <size_>

endm

erScalX macro dest, src, prev, size_

  push      src
  push      cx
  push      wEmX
  call      MulDiv                      ;;perform scaling
  erStoreInner <dest>,, <prev>, <size_>

endm

erScalY macro dest, src, prev, size_

  push      src
  push      cx
  push      bx
  call      MulDiv                      ;;perform scaling
  erStoreInner <dest>,, <prev>, <size_>

endm

cProc	EfbToDfFar, <FAR, PUBLIC>
	parmD	lpRetAdx		;caller must provide this space
	parmW	ppEm			;declare arguments only for cosmetic
	parmW	nDpiY			;reasons.
	parmW	nDpiX
	parmW	nScalX
	parmW	wItalic
	parmW	wFntWid
cBegin	<nogen>
	pop	ax			;get far return address off stack
	pop	dx
	mov	bx, sp
	mov	ss:[bx][12], ax
	mov	ss:[bx][14], dx
	cCall	EfbToDf
	retf				;callee cleaned stack already
cEnd	<nogen>

;***************************Public*Routine*************************************
;Used to convert the content of a selected efb entry into a device font
;header like structure.  Note: the device font structure will only be filled
;up to the break character entry.
;
;On entry:
;   DS:SI --> efbType
;   ES:DI --> erType
;On exit:
;   DS:SI --> efbType (no change)
;   ES:DI --> erWidthBytes
;******************************************************************************

cProc	EfbToDf, <NEAR, PUBLIC>
	parmW	ppEm
	parmW	nDpiY
	parmW	nDpiX
	parmW	nScalX
	parmW	wItalic
	parmW	wFntWid

	localW	wEmX
cBegin
        erStore Type, PF_RASTER_TYPE    ;now fill in this structure
	mov	cx, ppEm		;compute corresponding point size
	mov	ax, 72			;72 points per inch
	mul	cx			;* font height, no need to be accurate
	div	nDpiY			;AX: point size of font to create
        erStore Points                  ;save point size in e-font header
	erStore VertRes, nDpiY		;save vertical resolution in pels
	erStore HorizRes, nDpiX 	;save horizontal resolution in pels

	add	si, efbSizeEM		;  CX: ppEm
	lodsw				;AX: Em[N]
	.errnz	efbHff-efbSizeEM-2
	mov	bx, ax			;BX: Em[N]
	mov	ax, nDpiX
	mul	nScalX
	mov	al, ah
	mov	ah, dl			;AX: dpiX * ScaleX
	cCall	MulDiv, <bx, nDpiY, ax>
	mov	wEmX, ax		;compute wEmX

	add	si, efbAscent-efbHff
	lodsw				;AX: Ascent[N]
	.errnz	efbInternalLeading-efbAscent-2
	erScalY Ascent, ax		;can't pass a macro into another macro
	inc	di			;fill in internal leading later
	inc	di
	.errnz	erInternalLeading-erAscent-2
	inc	si
	inc	si
	.errnz	efbExternalLeading-efbInternalLeading-2

	lodsw				;AX: ExternalLeading[N]
	.errnz	efbItalic-efbExternalLeading-2
	erScalY ExternalLeading, ax, InternalLeading

	mov	al, byte ptr wItalic[0]
	erStore Italic,,,1
	inc	si
	.errnz	efbUnderline-efbItalic-1
	movsw				;copy strikeout and underline
	.errnz	erUnderline-erItalic-1
	.errnz	erStrikeOut-erUnderline-1
	.errnz	efbStrikeOut-efbUnderline-1
	.errnz	efbWeight-efbStrikeOut-1
	movsw				;copy weight of font
	.errnz	erWeight-erStrikeOut-1
	.errnz	efbCharSet-efbWeight-2
	movsb				;copy character set flag of font
	.errnz	erCharSet-erWeight-2
	.errnz	efbPixWidth-efbCharSet-1

	sub	ax, ax
	stosw
	.errnz	erPixWidth-erCharSet-1

	inc	si
	inc	si
	.errnz	efbPixHeight-efbPixWidth-2
	lodsw
	.errnz	efbPitchAndFamily-efbPixHeight-2
	sub	ax, word ptr [si][efbAscent-efbPitchAndFamily]
	cCall	MulDiv, <ax, cx, bx>	;AX: scaled descender value
	add	ax, es:[di][erAscent-erPixHeight]
	erStore PixHeight,,PixWidth
	mov	dx, ax			;DX: cell height of font
	sub	dx, ppEm		;DX: internal leading
	mov	word ptr es:[di][erInternalLeading-erPitchAndFamily], dx

	movsb
	.errnz	erPitchAndFamily-erPixHeight-2
	.errnz	efbAvgWidth-efbPitchAndFamily-1

	lodsw
	.errnz	efbMaxWidth-efbAvgWidth-2
	cmp	wFntWid, 0
	jz	REFHaveNotionalWidth
	mov	ax, wFntWid		;AX: given font width
	jmps	REFHaveWidth
REFHaveNotionalWidth:
	cCall	MulDiv, <ax, cx, wEmX>	;AX: scaled average width of font
REFHaveWidth:
	stosw
	.errnz	erAvgWidth-erPitchAndFamily-1

	lodsw
	.errnz	efbFirstChar-efbMaxWidth-2
	erScalX MaxWidth, ax, AvgWidth
	movsw				;copy first and last character
	.errnz	erFirstChar-erMaxWidth-2
	.errnz	erLastChar-erFirstChar-1
	.errnz	efbLastChar-efbFirstChar-1
	.errnz	efbDefaultChar-efbLastChar-1
	movsw				;copy default and break character
	.errnz	erDefaultChar-erLastChar-1
	.errnz	erBreakChar-erDefaultChar-1
	.errnz	erWidthBytes-erBreakChar-1
	.errnz	efbBreakChar-efbDefaultChar-1
	.errnz	efbFlags-efbBreakChar-1
	sub	si, efbFlags		;DS:SI-->beginning of efb entry
cEnd

;*******************************Public*Routine*********************************
;This routine generates an engine font object for a given logical font and
;font data base engine font index.
;Assume the data segment is locked down at the time we are called.
;It returns an unlocked handle to an EFont or zero in case this function failed
;******************************************************************************

cProc	RealizeEngineFont, <NEAR, PUBLIC>, <si, di>
	parmD	lpLogMapFont		;logical font to realize
	parmD	lpFEDataEntry		;FE DB entry of font to realize
	parmD	lpFontTransform 	;font transform to fill in--some fields
	parmD	lpOutObj		;obj to use when realizing for a device
	parmW	wHorzRes		;device's horizontal rasterization
	parmW	wVertRes		;device's vertical rasterization
	parmW	nIndex			;corresponding FE DB index
	parmD	dwSpotSizeX
	parmD	dwSpotSizeY
	parmW	nScaleX 		;width scaling factor

	localW	<hEFT, wOutlineThreshold>
	localW	wLogFontHeight
	localW	<wFontHeight, wFontWidth>
	localW	wEmX
	localW	wCharOffsetSize
	localW	wHeaderSize
	localW	nVersion
	localV	pIfiMetrics, %(size IFIMETRICS)
	localW	hEFont
	localD	lpEFont
	localW	hPhysFont
	localB	bItalic
	localV	pEFTStuff, %(size EFTEntry)
ifndef	INTERNAL
	localD	lpfnFdQueryFaces
endif
cBegin
	assumes ds, Data		;DS: GDI's Data segment
ifdef	IDEBUG
	cmp	[wNoise], 0
	je	@f
	push	ax
	mov	ax, nresOFFSET szDBString_0
	cCall	OutputDebugString, <cs, ax>
	pop	ax
@@:
endif
ifdef	DEBUG
if	INT0TRAP
	push	ds
	mov	ax, CodeBASE
	mov	dx, CodeOFFSET IntZeroProc
	mov	ds, ax
	mov	ax, 2500h
	int	21h
	pop	ds
endif
endif
ifndef	INTERNAL
	mov	ax, lpfnQueryFaces.sel	;copy entry point to rasterizer
	mov	lpfnFdQueryFaces.sel, ax
	mov	ax, lpfnQueryFaces.off
	mov	lpfnFdQueryFaces.off, ax
endif
        mov     ax, nOutlineThreshold   ;ds is going to change save
        mov     wOutlineThreshold, ax   ;the wOutlineThreshold in SS

	mov	ax, [hEFTHandle]
	mov	hEFT, ax
	mov	hPhysFont, 0		;will need this much later

	mov	ax, size NormalCharOffset
	mov	cx, fsCharOffset-EXTRA_HEADER_STUFF
	mov	dx, DeviceFontVersion	;this is a sleazy hack to which version
	cmp	dx, 0300h		;font to realize.  We're only looking
	jb	REFSetFlag		;at the display driver's capabilities
	mov	ax, size BigCharOffset
	add	cx, EXTRA_HEADER_STUFF	;it's a BigFont
REFSetFlag:
	mov	wCharOffsetSize, ax
	mov	wHeaderSize, cx 	;store value for later use
	mov	nVersion, dx		;save font version number

	mov	di, lpLogMapFont.off	;SS:DI-->map log font
        mov     ax, ss:[di].mlfHeight   ;AX: logical font height in pels
	mov	pEFTStuff.eftLogHeight, ax  ;save height of logical font for EFT
	neg	ax
	mov	wFontHeight, ax 	;save ppEm locally

        mov     cx, ss:[di].mlfWidth    ;real width or zero
        mov     wFontWidth, cx          ;save locally

	mov	ax, ss:[di].mlfEscapement
	or	ax, ax
	jz	REFHaveOrientation	;normal (0 degree) escapement
	mov	cx, 3600		;need to adjust escapement to modulo
	cwd				;360 degrees
	idiv	cx
        mov     ax, dx                  ;AX: escapement%360 degrees
        or      ax, ax
        jns     REFHaveOrientation
        add     ax, cx

REFHaveOrientation:
	mov	pEFTStuff.eftEscapement, ax
	mov	pEFTStuff.eftFlags, 0	;no flags set to begin with
	mov	ax, nIndex
	mov	pEFTStuff.eftIndex, ax
	lea	di, pEFTStuff.eftScaleX
	smov	es, ss			;ES:DI-->ScaleX in local EFT entry
	mov	ax, nScaleX		;finish filling in info
	stosw
	.errnz	eftDigitY-eftScaleX-2
	mov	ax, wVertRes
	stosw
	.errnz	eftDigitX-eftDigitY-2
	mov	ax, wHorzRes
	stosw
	.errnz	eftSpotSizeX-eftDigitX-2
	mov	ax, dwSpotSizeX.lo
	stosw
	mov	ax, dwSpotSizeX.hi
	stosw
	.errnz	eftSpotSizeY-eftSpotSizeX-4
	mov	ax, dwSpotSizeY.lo
	stosw
	mov	ax, dwSpotSizeY.hi
	stosw

	push	ds			;save GDI's data selector on stack
	lds	si, lpFEDataEntry	;DS:SI-->FE DB entry of font to realize
	assumes ds, nothing
	mov	di, lpLogMapFont.off	;SS:DI-->map log font
	mov	al, [si].efbItalic	;AL: 0 or -1
	cmp	ss:[di].mlfItalic, 0	;want italic font?
	jz	@f			;no
	or	al, al			;is selected TT font italic?
	jnz	@f			;yes
	dec	al			;claim font is italic
	mov	pEFTStuff.eftFlags, SYNTH_ITALIC ;need to synthesize italicness
@@:
	mov	bItalic, al

	cmp	lpOutObj.sel, 0 	;realized for someone else?
	jne	REFRealizeIt		;yes, can't take shortcut via EFT
	lea	ax, pEFTStuff
	arg	<hEFT, lpFontTransform, ax>
	cCall	ScanEFT 		;check if EFont is already realized
	inc	ax			;did re-realization of PFont fail?
	je	REFErrorExit_1		;yes.  Unlock FE DB and restore DS

	dec	ax			;was font in EFT?
	jz	REFRealizeIt		;no.  Need to do all the work
	pop	ds			;restore GDI's Data segment in DS
	assumes ds, Data		;AX: hEFont, DX: EFT index
	jmp	REFExit

REFErrorExit_1:
REFErrorExit_2:
	pop	ds			;restore DS=Data (GDI)
	assumes ds, Data
	sub	ax, ax			;return no success
	jmp	REFExit

REFRealizeIt:
	assumes ds, nothing
	sub	dx, dx			;DX: start index
	lea	bx, pIfiMetrics 	;SS:BX-->where to put engine font metrics
	push	[si].efbHff.hi
	push	[si].efbHff.lo
	push	dx
	push	dx
	push	ss
	push	bx
	push	dx
	push	size IFIMETRICS
	push	dx
	push	1
	push	dx
	push	dx
ifndef	INTERNAL
	cCall	lpfnFdQueryFaces
else
	cCall	FdQueryFaces
endif
	and	ax, dx			;this call can actually fail.  Look out
	inc	ax			;for that and fail realization in that
	jz	REFErrorExit_1		;case.
	mov	dx, lpOutObj.sel	;if an output object was provided, use
	mov	ax, lpOutObj.off	;it to store engine realized font
	or	dx, dx			;is the output obj already provided?
	jnz	REFLoadPtr
	push	GMEM_MOVEABLE or GMEM_ZEROINIT or GMEM_SHARE
	push	dx
	push	(size ERealizedFont)	;allocate memory for engine realized fnt
	cCall	GlobalAlloc
	or	ax, ax			;did allocation succeed?
	jz	REFErrorExit_1		;no.  Cannot realize, exit.
	mov	hEFont, ax		;save handle to e-font locally
	cCall	GlobalLock, <ax>	;DX:AX-->engine font structure
REFLoadPtr:
	mov	lpEFont.sel, dx 	;save ptr to e-font struct.
	mov	lpEFont.off, ax
	mov	es, dx
	mov	di, ax			;ES:DI-->engine realized font structure
	mov	ax, pEFTStuff.eftFlags
	and	al, SYNTH_ITALIC
	cmp	pEFTStuff.eftEscapement, 0
	jz	@f
	or	al, ROTATED
@@:
	cmp	nVersion, 0300h
	jb	@f
	or	al, BIGFONT
@@:
	mov	es:[di].erFlags, al	;start out by setting flags

	mov	al, bItalic
	arg	<wFontHeight, wVertRes, wHorzRes, nScaleX, ax, wFontWidth>
	cCall	EfbToDf

	add	di, (erFace - erWidthBytes) ;make WidthBytes entry 0, no dev name
	erStore Face, erFacename, Device+2  ;!!!offset to facename from start of
					    ;!!!structure
	add	di, (erUnderlinePos-erFace)-2
        erScalY UnderlinePos,pIfiMetrics.ifmsUnderscorePosition,Flags-1

        mov     ax, pIfiMetrics.ifmsUnderscoreSize
        or      ax, ax
        jnz     REFScaleAndStoreUnderscore

        mov     ax, pIfiMetrics.ifmsYMin;Fake a thickness and position
	mov	dx, ax
        sub     dx, pIfiMetrics.ifmsYMax;Makes this number negative
        sar     dx, 4                   ;the thickness is nMaxBaselineExt / 16
        mov     ax, dx                  ;position to baseline + 2 * thickness
        add     ax, ax
        dec     di                      ; go back to UnderscorePosition
        dec     di

        push    dx
	erScalY UnderlinePos,ax,Flags-1
        pop     ax

REFScaleAndStoreUnderscore:
	erScalY UnderlineThick, ax
	cmp	word ptr es:[di][-2], 0 ;was there no thickness at all?
	jne	@f			;no.  Everything is fine
	mov	word ptr es:[di][-2], 1 ;set thickness to 1
@@:
        erScalY StrikeoutPos, pIfiMetrics.ifmsStrikeoutPosition
	mov	ax, pIfiMetrics.ifmsStrikeoutSize
        or      ax, ax
        jnz     REFScaleAndStoreStrikeout

	mov	dx, pIfiMetrics.ifmsYMax
	sub	dx, pIfiMetrics.ifmsYMin;Fake a thickness and position
        shr     dx, 4                   ;the thickness is nMaxBaselineExt / 16
        push    dx
	mov	ax, pIfiMetrics.ifmsAscender
        shr     ax, 1                   ;Pos is Ascent / 2
        mov     dx, ax                  ;
        shr     dx, 1                   ;
        add     ax, dx                  ;                   + Ascent / 4
        dec     di                      ; go back to UnderscorePosition
        dec     di

	erScalY StrikeoutPos,ax,UnderlineThick
        pop     ax

REFScaleAndStoreStrikeout:
	erScalY StrikeoutThick, ax
	cmp	word ptr es:[di][-2], 0 ;was there no thickness at all?
	jne	@f			;no.  Everything is fine
	mov	word ptr es:[di][-2], 1 ;set thickness to 1
@@:
	erStore EFontIndex, nIndex	;index for font FE database
        erStore EM, pIfiMetrics.ifmsEmSquare
        erStore SpotSizeX.lo, dwSpotsizeX.lo
        erStore SpotSizeX.hi, dwSpotsizeX.hi
        erStore SpotSizeY.lo, dwSpotsizeY.lo
        erStore SpotSizeY.hi, dwSpotsizeY.hi
	erStore Escapement, pEFTStuff.eftEscapement
	erStore ScaleX, nScaleX
	erStore HeightEM, wFontHeight
	erStore CharBias, [si].efbCharBias
	erStore hFontFile.lo, [si].efbHff.lo
	erStore hFontFile.hi, [si].efbHff.hi

	mov	di, lpEFont.off 	;ES:DI-->beginning of EFont

;Now is a good time to check whether the VDMX table needs to be used to
;get the exact values for Em, YMin, and YMax which will affect font
;height, internal leading, and ascent.

	cmp	pEFTStuff.eftEscapement, 0  ;rotated font?
	jnz	REFHaveAllMetrics	;yes--no VDMX
	test	pEFTStuff.eftFlags, SYNTH_ITALIC    ;synth italic font?
	jnz	REFHaveAllMetrics	;yes--no VDMX

	mov	ax, nScaleX
	mul	es:[di].erHorizRes
	mov	al, ah
	mov	ah, dl			;AX: rasterization in X incl. X scaling
	push	es			;save selector for EFont around call
	push	[si].efbHff.hi
	push	[si].efbHff.lo
	push	ax
	push	wVertRes
	push	pEFTStuff.eftLogHeight
	cCall	Em2FontHeight
	pop	es			;DX: YMax, AX: yMin/Em, ES:DI-->EFont
	mov	cx, ax			;check if successful
	add	cx, dx			;CX: real cell height
	jcxz	REFHaveAllMetrics
	mov	es:[di].erAscent, dx	;patch ascent
	mov	es:[di].erPixHeight, cx ;CX: cell height
	sub	cx, es:[di].erHeightEm	;CX: internal Leading
        mov     es:[di].erInternalLeading, cx

; Adjust the underline and strike out position

REFHaveAllMetrics:
        mov     ax, es:[di].erAscent    ;Ascent
        neg     es:[di].erStrikeoutPos
        add     es:[di].erStrikeoutPos, ax ;adjust the strikeout position
        neg     es:[di].erUnderlinePos
        add     es:[di].erUnderlinePos, ax ;adjust the underline position

	add	di, erFacename		;ES:DI-->face name field in EFont
	mov	ax, [si].efbFamilyAtom
	pop	ds
	assumes ds, Data
	mov	dx, LF_FACESIZE
	cCall	GDIGetAtomName, <ax, es, di, dx>
	push	ds
	mov	ds, lpFEDataEntry.sel	;DS:SI-->FE data base entry to realize
        assumes ds, nothing

	push	lpEFont.sel
	push	lpEFont.off
	push	pEFTStuff.eftEscapement
	cCall	SetFontContextFar

;if AX==0 the font can be rendered as a bitmap.
;if AX==1 the font must be rendered as an outline
;if AX==-1 an error occured.  Cannot realize this font.

	inc	ax			;to assure successful subsequent use
        jz      REFErrorExit_3          ;of this font.

        and     al, 2                   ;is a bitmap available ?
        shl     al, 4                   ;move the bit to USE_OUTLINE_FORMAT
	or	al, byte ptr pEFTStuff.eftFlags[0]  ;Add the other flags
	les	bx, lpEFont		;ES:BX-->just realized EFont
        or      es:[bx].erFlags, al

        .errnz   USE_OUTLINE_FORMAT-20h


	cmp	lpOutObj.sel, 0 	;if out obj given-->no PFont
	jne	REFGetFontXForm 	;just get the font transform

	mov	bx, word ptr [si].efbFirstChar
	.errnz	efbLastChar-efbFirstChar-1
	sub	ax, ax
	xchg	bh, al			;AX: last char, BX: first char
	arg	<lpEFont, lpFontTransform, nVersion, ax, bx>
	arg	<wCharOffsetSize, wHeaderSize>
	cCall	CreatePFont		;AX: handle to PFont
	or	ax, ax			;valid handle?
	jnz	REFCleanUp		;yes

REFErrorExit_3: 			;error exit vector
	mov	cx, hPhysFont		;did we already create the PFont?
	jcxz	REFSeeIfExternal	;no
	cCall	GlobalUnlock, <cx>	;unlock PFont
	cCall	GlobalFree, <hPhysFont> ;get rid of PFont
REFSeeIfExternal:
	cmp	lpOutObj.sel, 0
	jnz	REFErrorExit_20
	mov	ds, lpOutObj.sel	;put zero in DS for GlobalFree
	cCall	GlobalUnlock, <hEFont>	;unlock EFont structure
	cCall	GlobalFree, <hEFont>	;free the memory that was used for it
REFErrorExit_20:
	jmp	REFErrorExit_2		;realization for this font failed

REFGetFontXForm:
	lds	si, lpEFont
	les	di, lpFontTransform
	cCall	FillFontTransform
	sub	ax, ax			;want NULL handle for PFont

REFCleanUp:
	mov	hPhysFont, ax		;save handle to PFont

	pop	ds			;restore GDI's data segment
	assumes ds, Data
	mov	ax, size ERealizedFont	;assumes EFont obj was passed in
	cmp	lpOutObj.sel, 0 	;was EFont object provided?
	jne	REFExit 		;yes, we're done now.

	cCall	GlobalUnlock, <hPhysFont>   ;unlock PFont structure
	mov	si, hEFont		;need to return handle to EFont struct
	mov	pEFTStuff.eftHandle, si
	mov	pEFTStuff.eftUseCount, 0
	lea	ax, pEFTStuff
	cCall	AddEFTEntry, <hEFT, ax, -1>
	cCall	GlobalUnlock, <si>	;unlock EFont structure
	mov	ax, si			;return handle to EFont in AX
	errn$	REFExit
REFExit:
ifdef	IDEBUG
	cmp	[wNoise], 0
	je	@f
	push	ax
	mov	ax, nresOFFSET szDBString_1
	cCall	OutputDebugString, <cs, ax>
	pop	ax
@@:
endif
cEnd

;*****************************Public*Routine***********************************
;This routine returns an array of character widths for a font engine
;generated font.  Its functionality is very similar to that implemented in
;display drivers.
;
;Entry: DS:DI-->DC
;Exit:	AX:	return code
;******************************************************************************

ifdef	IDEBUG
szDBString_2	db  'Entering EngineCharWidth', 10, 13, 0
szDBString_3	db  'Leaving  EngineCharWidth', 10, 13, 0
endif

cProc	GetAspectScaleFactor, <FAR, PUBLIC>
	parmW	nDpiY
	parmW	nDpiX
	parmW	nEsc
cBegin
	mov	ax, UNITY		;compute AspectYX in 8.8 notation
	mul	nDpiY
	mov	cx, nDpiX
	mov	si, cx
	shr	si, 1
	add	ax, si
	adc	dx, 0
	div	cx
	cCall	RSin, <ax, nEsc>
	imul	ax
	mov	di, dx
	mov	si, ax
	cCall	RCos, <UNITY, nEsc>
	imul	ax
	add	si, ax
	adc	di, dx
	mov	ax, T2DataBASE		;need DS to point to rasterizers data
	mov	ds, ax			; segment.
	assumes ds, nothing
	cCall	FracSqrtFar, <di, si>	;aspect ratio correction in 9.23
	shl	ax, 1
	rcl	dx, 1			;DX: aspect ratio correction in 8.8
cEnd

cProc	EngineCharWidth, <NEAR, PUBLIC>, <ds, si, di>
	parmD	lp_device
	parmD	lp_buffer
	parmW	wFirstChar
	parmW	wLastChar
	parmD	lpFont
	parmD	lp_draw_mode
	parmD	lp_font_trans

	localW	hPhysFont
	localW	nPixWidth
	localW	pCharIncTable
	localW	nEscapement
	localD	lpPhysFont
	localB	<bFirstChar, bLastChar, bDefaultChar, bFontFlags>
cBegin
	cld				;increment pointers in string ops
	assumes ds, nothing
ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, nresOFFSET szDBString_2
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	assumes ds, nothing
	pop	ax
endif
	les	di, lpFont		;ES:DI-->engine font header
	mov	al, es:[di].erFlags	;need those flags in a moment
	mov	si, ax
	mov	ax, es:[di].erhPFont	;AX: handle to actual physical font
	mov	hPhysFont, ax		;save for unlock at exit time
	cCall	GlobalLock, <ax>	;DX:AX-->physical font
	mov	lpPhysFont.sel, dx
	mov	lpPhysFont.off, ax
	test	si, CHAR_WIDTHS_LOADED
	jnz	ECWGetCharWidth
	mov	es, lpFont.sel		;needed for InitCharWidths
	cCall	<far ptr InitCharWidths>,<es,di,dx,ax>
ECWGetCharWidth:
	lds	bx, lpFont		;DS:BX-->EFont
	assumes ds, nothing		;need to check flag at this point since
	mov	al, [bx].erFlags	;error flag could be set after ICW()
	test	al, TT_GEN_ERROR
	jnz	ECWErrorExit
	mov	bFontFlags, al		;save flags locally
	mov	ax, word ptr [bx].erFirstChar
	.errnz	erLastChar-erFirstChar-1
	mov	bFirstChar, al
	mov	bLastChar, ah
	mov	al, [bx].erDefaultChar
	mov	bDefaultChar, al
	mov	ax, [bx].erPixWidth
	mov	nPixWidth, ax
	mov	ax, [bx].erWidthTable
	mov	pCharIncTable, ax
	mov	ax, [bx].erEscapement
	mov	nEscapement, ax
	mov	ds, lpPhysFont.sel
	assumes ds, nothing

	xor	cx,cx			;0 = error return code
	mov	si,wFirstChar		;Keep first character in si
	mov	ax,wLastChar		;Compute number of widths to return
	sub	ax,si
	jl	exit_get_widths_node	;Negative range, treat as an error
	inc	ax			;Inclusive of the last character
	cld
	les	di,lp_buffer		;Widths will be returned here
	assumes es,nothing

	mov	cx, nPixWidth		;If width field is non-zero, then
	jcxz	get_prop_widths 	;  this is a fixed pitch font
	xchg	ax,cx			;CX = # widths, AX = width
	jmps	rep_store_and_exit

ECWErrorExit:				;bad font (error flag set) exit vector
;	int	3			;force break point here
	sub	cx, cx			;this will be returned in AX
exit_get_widths_node:
	jmps	exit_get_widths

get_prop_widths:
	xor	bx, bx			;Get the width of the default character
	mov	bl, bDefaultChar
	shl	bx, 1
	add	bx, pCharIncTable
	mov	cx, [bx]
	mov	bx, ax			;Save buffer size/count in BX


;	Compute the number of characters outside the range of the first
;	character and return the default character's width for them.

first_default_widths:
	xor	ax,ax
	mov	al, bFirstChar		;If caller is asking for characters
	sub	si,ax			;  before first valid character, then
	jge	proceess_valid_chars	;  give him that many default widths
	xor	ax,ax			;First real char will be index 0
	xchg	ax,si			;Get number of default widths to
	neg	ax			;  return
	min_ax	bx
	sub	bx,ax			;Update room left in buffer
	xchg	ax,cx			;AX = default width, CX = count
rep	stosw
	xchg	ax,cx			;CX = default width


;	Compute the number of characters which reside in the font
;	that are to be returned to the caller, and return them.
;	At this time, SI = (first char asked for - 1st char in font) if
;	first char asked for is > first char in font, else 0.

proceess_valid_chars:
	xor	ax,ax			;The number of valid widths is
	mov	al, bLastChar		;  whatever remains in the font or
	sub	al, bFirstChar		;(num chars in the font - 1)
	sub	ax,si			;  however much room is left in the
	jl	last_default_widths	;  buffer
	inc	ax			;Inclusive of last character
	min_ax	bx
	sub	bx,ax			;Set number of last defaults
	xchg	ax,cx			;CX = # to move, AX = default width
	jcxz	done_with_valid_widths
	shl	si, 1
	add	si, pCharIncTable	;DS:SI-->char inc table entry to start
rep	movsw				; with.  Move widths

done_with_valid_widths:
	xchg	ax,cx

last_default_widths:
	xchg	ax,cx			;AX = default width
	mov	cx,bx			;Set remaining buffer slots

rep_store_and_exit:
	rep	stosw			;Leaves CX = 0
	inc	cx			;CX = 1 to show success

exit_get_widths:
	jcxz	all_done

;in case of rotated fonts on a none 1:1 aspect ratio device, character widths
;need to be scaled according to the escapement of the font.
;At this point: ES:DI-->past the end of the width array
;		DS:	PFont selector

	test	bFontFlags, ROTATED	;rotated font?
	jz	all_done		;no
	mov	bx, ds:[0].fhVertRes
	cmp	bx, ds:[0].fhHorizRes	;1:1 aspect ratio?
	je	all_done		;yes

;need to do some serious work to perform aspect ratio specific corrections

	cCall	GetAspectScaleFactor, <bx, ds:[0].HorizRes, nEscapement>
	mov	bx, dx			;BX: aspect correction in [8.8]

	mov	cx, wLastChar		;compute # of entries to munge
	sub	cx, wFirstChar		;range was checked earlier
	inc	cx			;CX: loop count
	les	di, lp_buffer		;ES:DI-->buffer of widths
	mov	si, di			;ES:SI-->buffer of widths

scale_widths_loop:
	lods	word ptr es:[di]
	mul	bx
	add	ax, (UNITY shr 1)
	adc	dx, 0
	mov	al, ah
	mov	ah, dl
	stosw
	loop	scale_widths_loop
	inc	cx			;return success

all_done:
	mov	si, cx			;Return code was in CX
	cCall	GlobalUnlock, <hPhysFont>   ;unlock physical font
	mov	ax, si			;AX: return value

ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cmp	[wNoise], 0
	je	@f
	mov	ax, nresOFFSET szDBString_3
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
cEnd
sEnd	nres

sBegin	Code			;all the stuff called from ExtTextOut goes
assumes cs, Code		;into the fixed code segment
assumes ds, Data
assumes es, nothing

ifdef	IDEBUG

pHexToASCII db	30h, 31h, 32h, 33h, 34h, 35h, 36h, 37h
	    db	38h, 39h, 'A', 'B', 'C', 'D', 'E', 'F'

cProc	ShowHex, <NEAR, PUBLIC>, <ax, bx, cx, dx, es, di>
	parmW	nHexNum

	localV	pLocString, 6
cBegin
	mov	bx, CodeOFFSET pHexToASCII
	mov	dx, nHexNum
	mov	ah, 0fh
	mov	cx, 4
	smov	es, ss
	lea	di, pLocString
	push	ss
	push	di
SHConversionLoop:
	rol	dx, 4
	mov	al, dl
	and	al, ah
	xlatb	cs:[bx]
	stosb
	loop	SHConversionLoop
	mov	byte ptr es:[di], 0
	cCall	OutputDebugString
cEnd
endif

cProc	RotateExtTextOutI, <NEAR, PUBLIC>
cBegin	<nogen>
	mov	bx, sp			;want to get arguments off the stack
	mov	bx, ss:[bx][22h]	;DS:BX-->DC
	mov	es, [bx].lpPFont.sel
	mov	bx, [bx].lpPFont.off	;ES:BX-->EFont
	cCall	DoPFontStuff		;create a PFont, if necessary
	jmps	EngineExtTextOutI	;do the actual work now.
cEnd	<nogen>

;********************************Public*Routine********************************
;EngineExtTextOut()
;will build a dx array and call the device driver with it.  All that is
;necessary to have ABC spacing in GDI without updating the device drivers.
;After the dx has been generated, the background mode is inspected: if it is
;opaque, depending on the options and the presence of an opaquing rectangle
;the text rectangle will be drawn and the text will be drawn into it
;afterwards.  In transparent mode the device driver is called with the dx
;array that was just generated.
;******************************************************************************

ifdef	IDEBUG
szDBString_4	db  'Entering EngineExtTextOut', 10, 13, 0
szDBString_5	db  'Leaving  EngineExtTextOut', 10, 13, 0
endif

pfnDrawFunctions    label   word
	dw	SlowDrawRect
	dw	DrawRect

cProc	EngineExtTextOutI, <NEAR, PUBLIC>, <ds, si, di>
	parmW	hDC
	parmD	lpPhysDevice
	parmW	pDC
	parmW	wX
	parmW	wY
	parmD	lpClipRect
	parmD	lpString
	parmW	wCount
	parmD	lpDrawMode
	parmD	lpFontXform
	parmD	lpDx
	parmD	lpOpaqueRect
	parmW	wOptions

	localB	<bDrawFlag, bOutputFlag>
	localB	bFontFlags
	localW	pfnDraw
	localW	pWidthArray
	localW	wStackTop
	localW	<wA0, wAN_1>
	localW	nSavedDC
	localD	ptOrg
	localD	lpEFont
	localD	lpPhysFont
	localV	pRect, %(size RECT)
	localV	pDrawMode, %(size DRAWMODE)
	localW	hBrush
	localW	hPen
	localW	nCountAndFlag

	localW	<nDestX, nDestY>
	localW	<nAspectXY, nAspectYX>
	localW	nEscapement
	localD	dwRop3
	localD	oldBkColor
	localD	oldTextColor
	localW	wDataSel
	localW	hPhysFont
	localD	dwPFontBase
	localV	pSrcDev, %(size ipBitmap)
	localV	pPolyPoints, %(size POLYRECT)
cBegin
	assumes ds, Data
ifdef	IDEBUG
	cmp	[wNoise], 0
	je	@f
	push	ax
	mov	ax, CodeOFFSET szDBString_4
	cCall	OutputDebugString, <cs, ax>
	pop	ax
@@:
endif

; if the rasterizer has faulted already, do not continue. In this case the
; RASTERIZER_ENABLED bit would be 0 in [wRasterizerEnabled]

	test	[wRasterizerEnabled],RASTERIZER_ENABLED
	jz	EETErrorExit_1		;Rasterizer is disabled, do not continue.

	mov	hBrush, 0		;init to NULL--no brush
	mov	hPen, 0 		; and no pen
	mov	bx, pDC 		;DS:BX-->DC
	mov	es, [bx].lpPFont.sel
	mov	di, [bx].lpPFont.off	;ES:DI-->EFont
	mov	cl, es:[di].erFlags	;AL: EFont flags
	test	cl, TT_GEN_ERROR	;is it a valid font?
	jz	@f			;good font--keep going
EETErrorExit_1:
	sub	ax, ax			;return error code in DX:AX
	mov	dx, 8000h
	jmp	EETExit
@@:
	test	cl, ROTATED
	jz	@f

	mov	ax, UNITY		;need to compute aspect ratios for
	mul	es:[di].erHorizRes	;correct rendering of rotated fonts
	mov	si, es:[di].erVertRes	;these numbers are in 8.8 fixed point
	mov	cx, si			;format
	shr	si, 1
	add	ax, si
	adc	dx, 0
	div	cx
	mov	nAspectXY, ax
	mov	ax, UNITY
	mul	cx
	mov	si, es:[di].erHorizRes
	mov	cx, si
	shr	si, 1
	add	ax, si
	adc	dx, 0
	div	cx
	mov	nAspectYX, ax
	mov	cl, es:[di].erFlags
@@:
	mov	ax, es:[di].erEscapement;may need escapement later on
	mov	nEscapement, ax
	mov	bFontFlags, cl		;save font flags for later
	mov	lpEFont.sel, es 	;save ptr to EFont
	mov	lpEFont.off, di
	mov	si, [bx].pPDeviceBlock	;DS:SI-->GDIINFO block of PDevice
	mov	dl, [bx].DCFlags2	;get the flags

;This is a good time to compute if there is enough stack space to process
;this string.  If there is not enough room set the count to: (stack space-
;SLOP)/4.

	mov	ax, sp
	sub	ax, ss:[STACK_TOP]	;AX: stack space in bytes

; we are assuming that the SP value was atleast > ss:[STACK_TOP].
;
; -amitc- 01/09/92.

	cmp	ax, STACK_SLOP		;is there enough room
	jb	EETErrorExit_1		;no, bail out
	sub	ax, STACK_SLOP
	sar	ax, 2			;AX: max count
	mov	bx, wCount
	cmp	ax, bx			;is there enough room for this string?
	jae	EET_EnoughStackSpace	;yes

; we are going to truncate the string, print out a debug message. Some day 
; we may want to change this and allocate space for the entire DX array if
; the stack does not have enough space. Too late for 3.1
; 
; -amitc- 01/25/92.

        DebugErr DBF_WARNING, "not enough stack space for DX array. String truncated."

	mov	bx, ax			;no.  Set count to max count that is
	mov	wCount, ax		;safe.

EET_EnoughStackSpace:

	mov	ax, [si].dpRaster	;AX: PDevice's raster capabilities
	test	cl, USE_OUTLINE_FORMAT	;use outline format?
	jnz	EETOutlinePreProc	;yes.  Do outline pre processing
	test	cl, ROTATED		;rotated text?
	jnz	EETNoDxMod		;yes, no 'A'/'C' adjustment on DX array
	test	dl, TT_NO_DX_MOD	;'A'/'C' adjustments explicitly disabled ?
	jz	EETSaveFlags		;no
	jmps	EETNoDXMod		;want cell widths only, no 'A'/'C' adj.

EETOutlinePreProc:
	and	ax, not (RC_GDI20_OUTPUT or RC_OP_DX_OUTPUT)

EETNoDXMod:
	neg	bx			;only

EETSaveFlags:
	mov  	nCountAndFlag, bx
	mov	dx, ax			;save raster capabilies in DX
	and	ax, RC_GDI20_OUTPUT	;see if device can do ExtTextOut
	neg	ax
	sbb	ax, ax			;AX: -1 if ExtTextOut capable, else 0
	and	ax, 02h 		;make it an index in tbl of words
	add	ax, CodeOFFSET pfnDrawFunctions
	mov	si, ax
	lods	word ptr cs:[si]	;get offset to proper draw routine
	mov	pfnDraw, ax		;save offset to drawing function

	and	dx, RC_OP_DX_OUTPUT
	neg	dx
	sbb	al, al			;AL: -1 if dx array and opaque capable
	mov	bOutputFlag, al 	;save locally

	mov	bDrawFlag, 02h		;assume transparent DC
	cCall	LockBits, <lpEFont, lpString, wCount>

; if the rasterizer faults, it is possible to get back here with a NULL
; pointer. Check for this.

	mov	cx,dx
	or	cx,ax			;has the rasterizer failed ?
	jnz	EETContinue		;no.

; unlock the bits and bail out.

	cCall	UnlockBits, <lpEFont>
	sub	ax, ax			;return error code in DX:AX
	mov	dx, 8000h
	jmp	EETExit
	
EETContinue:
	mov	lpPhysFont.sel, dx
	mov	lpPhysFont.off, ax
	mov	cx, wCount
	mov	wStackTop, sp		;keep current SP
	jcxz	EETZeroCount

	sub	sp, cx			;allocate room for dx array on stack
	sub	sp, cx			;this is an array of WORDs
	mov	pWidthArray, sp

	push	ds			;save our ds to Data
	lds	si, lpDrawMode		;DS:SI-->draw mode structure
	assumes ds, nothing
	lea	di, pDrawMode
	mov	bx, ss
	mov	es, bx			;ES:DI-->where to put copy of DrMd
	sub	ax, ax
	mov	cx, TBreakExtra / 2	;note: all entries in DM must be word
rep	movsw				;aligned!!!
	mov	cl, (LbkColor-TBreakExtra) / 2
rep	stosw
	mov	cl, ((size DRAWMODE)-LbkColor) / 2
	add	si, LbkColor-TBreakExtra
rep	movsw

	cCall	EngineMakeWidthArray, <pDC,lpString,ss,pWidthArray,nCountAndFlag,lpDx>
	mov	wA0, ax
	mov	wAN_1, dx
	pop	ds
	assumes ds, Data

	cmp	pDrawMode.bkMode, OPAQUE    ;is DC actually opaque?
	jne	EETIsTransparent_10	;no.  everything is fine as is.
	test	bFontFlags, ROTATED	;always do sims if rotated text
	jnz	EETOpaqueSims		;Need to simulate opaquing stuff
	cmp	bOutputFlag, 0		;can dev do dx array in opaque mode?
	jz	EETOpaqueSims		;no.  Need to simulate
	test	wOptions, 6		;did caller supply opaquing rect?
	jz	EETOpaqueSims		;no.  Need O.R. for text rect
	mov	bDrawFlag, 0cah 	;yes.  Set flags and have driver party
	jmp	EETDrawString		;on that string

EETZeroCount:
	mov	wA0, 0			;must set this variable to zero.
	mov	bDrawFlag, 0c2h 	;yes.  Set flags and have driver party
	jmp	EETDrawString

EETIsTransparent_10:
	jmp	EETIsTransparent

EETHaveRect_10:
	jmp	EETHaveRect

EETPegRight:
	mov	dx, 7fffh		;max pos int
	sub	dx, wX			;will add this later on
	jmps	EETHaveExtent

EETOpaqueSims:
	mov	bDrawFlag, 1		;assume opaque and text rect are needed
	mov	si, sp			;SS:SI-->char widths
	mov	cx, wCount
	mov	dx, wA0 		;want width of string in DX
	sub	dx, wAN_1		;initialize to adjustment error
EETGetWidthLoop:
	lods	word ptr ss:[si]
	add	dx, ax
	jo	EETPegRight
	loop	EETGetWidthLoop
	mov	ax, dx			;make sure LR of rect is positive
	add	ax, wX
	jo	EETPegRight
EETHaveExtent:
	les	si, lpEFont		;ES:SI-->engine font
	mov	di, es:[si].erPixHeight ;DI: height of font in pels
	mov	ax, wY			;AX: text rect.top
	mov	cx, wX			;CX: text rect.left
	test	bFontFlags, ROTATED	;check if text rect needs to be rotated
	jz	EETHaveRect_10		;no

;need to compute the four polygon points that correspond to the rotated text
;rectangle.  Assuming that the point in the upper left hand corner has the
;coordinates P0=(X0, Y0) and subsequent points are enumerated in clockwise
;order, then P0 through P3 are defined as follows:
;   X0=wX				Y0=wY
;   X1=X0+ExtX*Cos(esc) 		Y1=Y0-ExtX*Sin(esc)
;   X2=X1+ExtY*Sin(esc) 		Y2=Y1+ExtY*Cos(esc)
;   X3=X0+ExtY*Sin(esc) 		Y3=Y0+ExtY*Cos(esc)
;At this point:
;   AX: wY, CX: wX, DX: ExtX,	DI: ExtY

	mov	pPolyPoints.prCount, 4	;total of 4 points
	mov	pPolyPoints.prPoints.xcoord, cx     ;set X0
	mov	pPolyPoints.prPoints.ycoord, ax     ;set Y0
	mov	pPolyPoints.prPoints[(size PTTYPE)].xcoord, cx
	mov	pPolyPoints.prPoints[(size PTTYPE)].ycoord, ax
	mov	pPolyPoints.prPoints[3*(size PTTYPE)].xcoord, cx
	mov	pPolyPoints.prPoints[3*(size PTTYPE)].ycoord, ax
	push	dx			;pass arguments to RCos() function
	push	nEscapement
	mov	ax, nAspectYX		;need to apply aspect ratio correction
	imul	dx
	mov	al, ah
	mov	ah, dl
	push	ax
	push	nEscapement
	cCall	RSin
	sub	pPolyPoints.prPoints[(size PTTYPE)].ycoord, ax
	mov	ax, pPolyPoints.prPoints[(size PTTYPE)].ycoord
	mov	pPolyPoints.prPoints[2*(size PTTYPE)].ycoord, ax
	cCall	RCos
	add	pPolyPoints.prPoints[(size PTTYPE)].xcoord, ax
	mov	ax, pPolyPoints.prPoints[(size PTTYPE)].xcoord
	mov	pPolyPoints.prPoints[2*(size PTTYPE)].xcoord, ax
	mov	ax, nAspectXY		;need to apply aspect ratio correction
	imul	di
	mov	al, ah
	mov	ah, dl
	cCall	RSin, <ax, nEscapement>
	add	pPolyPoints.prPoints[2*(size PTTYPE)].xcoord, ax
	add	pPolyPoints.prPoints[3*(size PTTYPE)].xcoord, ax
	cCall	RCos, <di, nEscapement>
	add	pPolyPoints.prPoints[2*(size PTTYPE)].ycoord, ax
	add	pPolyPoints.prPoints[3*(size PTTYPE)].ycoord, ax

;The polygon points are now computed.  Time to set up the proper brush and
;pen and finally draw the polygon.

	cCall	<far ptr GetBkColoredBrushFar>	;want to draw four sided polygon based
	cCall	<far ptr GetNullPenFar> ;on current text rect points
	lea	ax, pPolyPoints 	;SS:AX-->rotated rect points
	cCall	PolygonGuts2, <hDC, ss, ax, 0, 0, WINDING>
	cmp	wOptions, 0
	jz	EETIsTransparent_20
	cmp	lpOpaqueRect.sel, 0	;is there an opaquing rect?
	jz	EETIsTransparent_20	;draw string of text next

	les	bx, lpOpaqueRect	;ES:BX-->opaquing rect points
	push	pDC
	mov	ax, es:[bx].right
	mov	dx, es:[bx].bottom
	mov	cx, es:[bx].top
	mov	bx, es:[bx].left
	push	bx
	push	cx
	sub	ax, bx
	mov	pSrcDev.bmWidth, ax
	sub	dx, cx
	mov	pSrcDev.bmHeight, dx
	lea	ax, pSrcDev
	cCall	BltBmp, <ax, PATBLT_HI, PATBLT_LO>
EETIsTransparent_20:
	cCall	CleanUpPenAndBrush
	jmp	EETIsTransparent	;draw string of text next

EETSinglePass:
	lea	ax, pRect		;SS:AX-->text bounding rect
	mov	lpOpaqueRect.sel, ss
	mov	lpOpaqueRect.off, ax
	mov	wOptions, 2
	mov	bDrawFlag, 0cah 	;yes.  Set flags and have driver party
	jmp	EETDrawString		;on that string

public	EETHaveRect
EETHaveRect:
	add	dx, cx			;DX: text rect.right
	add	di, ax			;DI: text rect.bottom
	mov	pRect.top, ax		;save text rect locally
	mov	pRect.left, cx
	mov	pRect.right, dx
	mov	pRect.bottom, di
	cmp	bOutputFlag, 0
	jnz	EETSinglePass

	test	wOptions, 2		;draw opaque rect?
	jz	EETDrawTextRect 	;no
	cmp	lpOpaqueRect.sel, 0	;is there an opaquing rect?
	jz	EETDrawTextRect 	;no.  just do text rect
	les	si, lpOpaqueRect	;ES:SI-->opaquing rect (if any)
	mov	bx, ax			;CX: text rect.top
	lods	word ptr es:[si]	;AX: opaque rect.left
	cmp	ax, cx			;is text rect inside opaque rect?
	jg	EETDrawOpaqueRect
	lods	word ptr es:[si]	;AX: opaque rect.top
	cmp	ax, bx
	jg	EETDrawOpaqueRect
	lods	word ptr es:[si]	;AX: opaque rect.right
	cmp	ax, dx
	jl	EETDrawOpaqueRect
	lods	word ptr es:[si]	;AX: opaque rect.bottom
	cmp	ax, di
	jl	EETDrawOpaqueRect
	mov	bDrawFlag, 0		;text rect inside opaque rect
EETDrawOpaqueRect:
	or	bDrawFlag, 80h		;draw opaquing rect
	cCall	pfnDraw
	and	bDrawFlag, 7fh		;once is enough
EETDrawTextRect:
	test	bDrawFlag, 01h		;need to draw text rect?
	jz	EETIsTransparent	;no
	test	wOptions,4		;Does app want text clipped to opaque rect?
	jz	EETNoIntersect		;no.
	cmp	lpOpaqueRect.sel,0
	jz	EETNoIntersect
	lea	di,pRect		;ss:di ^ es:si = ss:di
	les	si,lpOpaqueRect
	call	far ptr IntersectRect	;ss:di--> intersected rect.
	jc	EETIsTransparent	;if intersection failed, draw nothing
EETNoIntersect:
	cCall	pfnDraw 		;yes.  need to draw text rect as well
EETIsTransparent:
	test	bFontFlags, USE_OUTLINE_FORMAT
	jnz	EETNormalOutput
	test	bFontFlags, ROTATED	;need to use special output routine
	jz	EETNormalOutput 	;if text is rotated
	cCall	RotatedOutput
	jmps	EETCleanUp

EETNormalOutput:
	mov	pDrawMode.bkMode, TRANSPARENT
	or	bDrawFlag, 0f8h 	;set flags to `output real string now'
EETDrawString:
	mov	ax, wA0
	add	wX, ax			;adjust X origin by A(0)
	cCall	pfnDraw 		;output the string now
EETCleanUp:
	cCall	UnlockBits, <lpEFont>
	mov	sp, wStackTop		;free width array
;	cCall	CleanUpPenAndBrush
EETExit:
ifdef	IDEBUG
	push	ax
	push	ds
	mov	ax, DataBASE
	mov	ds, ax
	cmp	[wNoise], 0
	je	@f
	mov	ax, CodeOFFSET szDBString_5
	cCall	OutputDebugString, <cs, ax>
@@:
	pop	ds
	pop	ax
endif
cEnd

cProc	CleanUpPenAndBrushFar, <FAR, PUBLIC>
cBegin	<nogen>
	cCall	CleanUpPenAndBrush
	retf
cEnd	<nogen>

cProc	CleanUpPenAndBrush, <NEAR, PUBLIC>
cBegin
	mov	cx, hBrush		;restore initial brush, if it had been
	jcxz	@f			;changed
	cCall	SelectObject, <hDC, cx>
	cCall	DeleteObject, <ax>
	mov	hBrush, 0		;show that object does not exist
@@:
	mov	cx, hPen		;restore initial pen, if it had been
	jcxz	CPBExit 		;changed
	cCall	SelectObject, <hDC, cx>
	cCall	DeleteObject, <ax>
	mov	hPen,0			; pen no longer exists
CPBExit:
cEnd

;----------------------------------------------------------------------------;
cProc	SlowDrawRect, <NEAR, PUBLIC>
cBegin
	call	far ptr SlowDrawRectFar
cEnd

; CAUTION: SlowDrawRectFar lives in a different segment, but uses the stack
; frame of the caller. We will define it right below SlowDrawRect so that 
; all refernces to the variables on the callers stack will be valid. Be sure
; not to add any stack frame to the far function.
;----------------------------------------------------------------------------;
sEnd	Code

createSeg _ENGINE_MISC, EngineMiscSeg, byte, public, CODE
sBegin	EngineMiscSeg
assumes cs, EngineMiscSeg

; CAUTION: These routines work on the stack frame of the callers. Be sure not
; to add a stack frame to this routine.

cProc	GetNullPenFar, <FAR, PUBLIC>
cBegin	<nogen>
	cCall	GetNullPen
	retf
cEnd	<nogen>

cProc	GetNullPen, <NEAR, PUBLIC>
cBegin
	xor	ax,ax
	mov	cx,LS_NOLINE		; want a NULL pen
	farptr	dwBlack,ax,ax
	cCall	CreatePen,<cx,ax,dwBlack>
	cCall	SelectObject, <hDC, ax>
	mov	hPen,ax 		; save old pen
cEnd

cProc	GetBkColoredBrushFar, <FAR, PUBLIC>
cBegin	<nogen>
	cCall	GetBkColoredBrush
	retf
cEnd	<nogen>

cProc	GetBkColoredBrush, <NEAR, PUBLIC>
cBegin
	cCall	GetBkColor, <hDC>
	jmps	DoColorStuff
cEnd	<nogen>

;----------------------------------------------------------------------------;
cProc	GetTextColoredBrush, <NEAR, PUBLIC>
cBegin
	cCall	GetTextColor, <hDC>	;get current text color
DoColorStuff:
	farptr	dwColor,dx,ax
	push	ax
	push	dx			; save old color
	cCall	IsColorPaletteBased,<hDC, dwColor>
	or	al,al			; is color palette-based?
	pop	dx
	pop	ax			; restore old color
	jnz	make_brush		;   yes palette --> no NearestColor
	cCall	GetNearestColor,<hDC, dwColor>

make_brush:
	cCall	CreateSolidBrush, <dwColor>
	cCall	SelectObject, <hDC, ax>
	mov	hBrush, ax		;save previously selected brush
cEnd

PATCPY_HI	equ 00f0h
PATCPY_LO	equ 0021h

cProc	BkRect, <NEAR, PUBLIC>
cBegin
	cCall	GetBkColoredBrush	;create and select Bk colored brush
	test	bDrawFlag, 80h		;do we want the opaquing rect?
	jz	@f
	les	si, lpOpaqueRect	;ES:SI-->opaquing rect
	jmps	BKRHaveRect		;yes
@@:	smov	es, ss
	lea	si, pRect		;ES:SI-->text rect
BKRHaveRect:
	mov	cx, 4			;loop count
	add	si, (size RECT)-2
	std
BKRCopyLoop:
	lods	word ptr es:[si]
	push	ax
	loop	BKRCopyLoop
	cld
	mov	di, sp			;SS:DI-->copied rect
	les	si, lpClipRect		;ES:SI-->clip rect
	cCall	<far ptr IntersectRect> ;SS:DI-->intersected rect
	jc	BKRCleanup		;NULL intersection?
	mov	bx, pDC 		;DS:BX-->DC
	push	lpPhysDevice.sel	;lpDPDevice
	push	lpPhysDevice.off
	mov	ax, ss:[di].left
	mov	cx, ss:[di].top
	push	ax			;pass dest X
	push	cx			;pass dest Y
	neg	ax
	neg	cx
	add	ax, ss:[di].right	;AX: ext X
	add	cx, ss:[di].bottom	;CX: ext Y
	sub	dx, dx
	push	dx			;NULL src device
	push	dx
	push	dx			;no SRC X
	push	dx			;no SRC Y
	push	ax			;pass ext X
	push	cx			;pass Ext Y
	push	PATCPY_HI		;pass ternary rop
	push	PATCPY_LO
	push	ds			;pass physical brush
	push	[bx].pPBrush.lo
	lea	ax,[bx].phDrwMode	;DS:AX-->drawmode of dest device
	push	ds			;pass draw mode structure to driver
	push	ax
	mov	bx,[bx].pLDevice
	call	[bx].OEMBitBlt		; call OEMBitBlt indirect

BKRCleanup:
	cCall	SelectObject, <hDC, hBrush>
	cCall	DeleteObject, <ax>	;delete bk colored brush
	add	sp, 8			;remove temp rect from stack
	mov	hBrush, 0		;pretend this brush never existed
cEnd

cProc	SlowDrawRectFar, <FAR, PUBLIC>
cBegin	<nogen>
	assumes ds, Data
	mov	cl, bDrawFlag
	mov	ch, cl
	and	cl, 78h
	cmp	cl, 78h 		;want to draw real text string?
	je	SDRDrawText		;yes

	cCall	BkRect			;draw opaquing or text rect
SDRExit:
	cCall	CleanUpPenAndBrushFar
	retf				;and exit

SDRDrawText:
	test	ch, 80h 		;want to draw an opaquing rect?
	jz	SDRTextOutput		;no
	test	wOptions, 2		;make sure options ask for opaquing
	jz	SDRTextOutput
	cCall	BkRect			;draw that opaquing rect

SDRTextOutput:
	push	ds			;start out by copying the clipping
	smov	es, ss			;rectangle into the local stack frame
	lea	di, pRect
	lds	si, lpClipRect
	mov	cx, (size RECT) shr 1
rep	movsw
	pop	ds
	assumes ds, Data
	test	wOptions, 4		;need to intersect clipping rect
	jz	SDRSetupLoop
	les	si, lpOpaqueRect	;ES:SI-->src rect
	sub	di, size RECT		;SS:DI-->dest rect
	cCall	<far ptr IntersectRect> ;SS:DI-->intersected rect
	jc	SDRExit 		;exit in case of NULL intersection

; There are two different paths that lead to this code: (1) the output
; device is not ExtTextOut capable.  In that case all necessary simulations
; have been applied already and all that is left is to output the string of
; text.  (2) We're to render a font in outline format.

SDRSetupLoop:
	test	bFontFlags, USE_OUTLINE_FORMAT
	jz	@f
	cCall	GetTextColoredBrush	;we're dealing with an outline font
	cCall	GetNullPen		;create and select pen and brush
@@:
	les	bx, lpEFont		;ES:BX-->engine realized font
	assumes es, nothing
	mov	di, es:[bx].erAscent	;DI: ascent of font
	push	di			;move starting drawing position to
	push	nEscapement		;baseline of first glyph to draw.
	mov	ax, nAspectXY		;need to apply aspect ratio correction
	mul	di			;when computing baseline position in X
	mov	al, ah			;based on ascent of font
	mov	ah, dl
	push	ax
	push	nEscapement
	cCall	RSin
	add	ax, wX
	mov	nDestX, ax		;save initial drawing position locally
	cCall	RCos
	sub	di, ax
	mov	ax, wY
	sub	ax, di
	mov	nDestY, ax

	cCall	MungeDX 		;make DX array an array of distances
					;SS:DI-->total advance array
SDROutputLoop:
	dec	wCount			;loop logic
	jl	SDRExit 		;count could be zero.

	test	bFontFlags, USE_OUTLINE_FORMAT
	jz	SDRPassPDevice
	push	hDC
	push	pDC
	jmps	SDRPassRest
SDRPassPDevice:
	push	lpPhysDevice.sel
	push	lpPhysDevice.off
SDRPassRest:
	cCall	GetX
	push	ax			;pass X
	cCall	GetY
	push	ax			;pass Y
	push	ss
	lea	ax, pRect
	push	ax
	push	lpString.sel
	push	lpString.off
	inc	lpString.off		;update ptr to string to next char
	push	1			;count
	test	bFontFlags, USE_OUTLINE_FORMAT
	jz	SDRTextOut

	cCall	<far ptr EnginePolygonOut>   ;go draw the glyph in outline format
	jmps	SDROutputLoop
SDRTextOut:
	push	lpPhysFont.sel
	push	lpPhysFont.off
	lea	ax, pDrawMode
	push	ss			;pass copy of draw mode
	push	ax
	push	lpFontXform.sel
	push	lpFontXform.off 	;push font transform
	mov	bx, pDC 		;get ready to call OEMStrBlt
	mov	bx, [bx].pLDevice
	cCall	[bx].OEMStrBlt
	jmps	SDROutputLoop
cEnd	<nogen>

sEnd	EngineMiscSeg
;----------------------------------------------------------------------------;
sBegin	Code
assumes cs, Code

cProc	DrawRect, <NEAR, PUBLIC>
cBegin
	mov	bx, pDC 		;DS:BX-->DC
	mov	cl, bDrawFlag		;will be used a lot
	push	lpPhysDevice.sel
	push	lpPhysDevice.off
	push	wX
	push	wY
	push	lpClipRect.sel
	push	lpClipRect.off
	push	lpString.sel
	push	lpString.off
	test	cl, 40h 		;pass count or zero?
	jnz	DRPassCount
	sub	ax, ax
	push	ax			;push count of zero
	jmps	DRFont
DRPassCount:
	push	wCount
DRFont:
	push	lpPhysFont.sel
	push	lpPhysFont.off
	lea	ax, pDrawMode
	push	ss			;pass copy of draw mode
	push	ax
	push	lpFontXform.sel
	push	lpFontXform.off 	;push font transform
	test	cl, 08h 		;use width array?
	jnz	DRPassWidthArray
	sub	ax, ax
	push	ax
	push	ax			;NULL for dx array
	jmps	DROpaquingRect
DRPassWidthArray:
	push	ss
	push	pWidthArray
DROpaquingRect:
	test	cl, 80h 		;push opaquing rect?
	jnz	DRPassOpaquingRect	;yes
	lea	ax, pRect		;pass text rect
	push	ss
	push	ax
	jmps	DROptions
DRPassOpaquingRect:
	push	lpOpaqueRect.sel
	push	lpOpaqueRect.off
DROptions:
	test	cl, 02h 		;is DC transparent?
	jnz	DRPassOptions		;yes pass options that were provided
	test	cl, 10h 		;opaque DC. pass options of 0 or 2?
	jnz	DRNoOptions
	mov	ax, 6
	push	ax			;options: draw opaquing rect
	jmps	DRMakeCall
DRNoOptions:
	mov	ax,wOptions
	and	ax,not 2		;Don't draw opaqueing rect.
	push	ax
	jmps	DRMakeCall
DRPassOptions:
	push	wOptions
DRMakeCall:
	mov	bx, [bx].pLDevice
	cCall	<dword ptr [bx].OEMExtTextOut>
cEnd

IntersectRect	proc	far
;-----------------------------------------------------------------
;Entry:
;      es:si-->rect1
;      ss:di-->rect2
;Returns:
;      ss:di-->rect2 intersected with rect1.
;      CARRY SET if NULL intersection
;-by-
; Ray Patrick [raypat]
;-----------------------------------------------------------------
	mov	ax, ss:[di].left	;Rect2
	mov	bx, ss:[di].right	;Rect2
	mov	cx, es:[si].left	;Rect1
	mov	dx, es:[si].right	;Rect1
	call	IntersectLines
	jc	IRDone
	mov	ss:[di].left, cx	;Rect2
	mov	ss:[di].right, dx	;Rect2

	mov	ax, ss:[di].top		;Rect2
	mov	bx, ss:[di].bottom	;Rect2
	mov	cx, es:[si].top		;Rect1
	mov	dx, es:[si].bottom	;Rect1
	call	IntersectLines
	jc	IRDone
	mov	ss:[di].top, cx		;Rect2
	mov	ss:[di].bottom, dx	;Rect2
IRDone:
	retf
IntersectRect	endp
;-----------------------------------------------------------------
;-----------------------------------------------------------------
IntersectLines	proc	near
	cmp	ax, cx
	je	ILCheckHiLimit
	jl	ILCheckLoLimit
	cmp	ax, dx
	jge	ILErrorExit
	mov	cx, ax			;clip src rhs to dst rhs
ILCheckHiLimit:
	cmp	bx, dx
	jge	ILDone			;i.e., NC
	mov	dx, bx
	clc
	jmp	short ILDone

ILCheckLoLimit:
	cmp	bx, cx
	jle	ILErrorExit
	jmp	short ILCheckHiLimit

ILErrorExit:
	stc
ILDone:	
	ret
IntersectLines	endp

cProc	RotatedOutput, <NEAR, PUBLIC>
cBegin
	call	far ptr RotatedOutputFar
cEnd

sEnd	Code

;----------------------------------------------------------------------------;
createSeg _ENGINE_MISC, EngineMiscSeg, byte, public, CODE
sBegin	EngineMiscSeg
assumes cs, EngineMiscSeg

cProc	MungeDX, <NEAR, PUBLIC>
cBegin
	mov	cx, wCount		;# of characters in string
	jcxz	MDXExit
	mov	di, pWidthArray 	;SS:DI-->dx array for horizontal spacing
	sub	ax, ax
	cwd
MDXMungeDXLoop:
	xchg	ax, ss:[di]
	add	dx, ax
	mov	ax, dx
	inc	di
	inc	di
	loop	MDXMungeDXLoop
MDXExit:
	mov	di, pWidthArray 	;SS:DI-->DX for absolute horiz. spacing

cEnd

cProc	GetX, <NEAR, PUBLIC>
cBegin
	cCall	RCos, <ss:[di], nEscapement>
	add	ax, nDestX
cEnd

cProc	GetY, <NEAR, PUBLIC>
cBegin
	mov	ax, nAspectYX
	mul	word ptr ss:[di]
	mov	al, ah
	mov	ah, dl
	cCall	RSin, <ax, nEscapement>
	neg	ax
	add	ax, nDestY
	inc	di
	inc	di			;advance to next width value
cEnd

pRop2toRop3Transparent	label	dword
	dd  00220326h, 002606c8h, 002a0cc9h, 002e064ah
	dd  00620786h, 00660046h, 006a01e9h, 006e1e28h
	dd  00a20e09h, 00a60706h, 00aa0029h, 00ae0b06h
	dd  00e20746h, 00e61ce8h, 00ea02e9h, 00ee0086h

; CAUTION: The following routine works on the stack frame of the caller. 
; Be sure not to add any stack frame on this function.

cProc	RotatedOutputFar, <NEAR, PUBLIC>
cBegin	<nogen>
	assumes ds, Data
	mov	bx, pDrawMode.Rop2	;first compute ROP3 from given ROP2
	dec	bx			;for transparent background operation
	and	bx, 0fh
	shl	bx, 2			;address DWORDs
	mov	ax, cs:[bx].pRop2toRop3Transparent.lo
	mov	dx, cs:[bx].pRop2toRop3Transparent.hi
	mov	dwRop3.lo, ax
	mov	dwRop3.hi, dx		;save ROP3 to use locally
	cCall	GetTextColoredBrush	;Set up brush to use

	push	hDC
	push	000FFh			; set background color to white
	push	0FFFFh
	cCall	SetBkColor
	mov	oldBkColor.sel,dx
	mov	oldBkColor.off,ax
	push	hDC
	push	0			; set text color to black
	push	0
	cCall	SetTextColor
	mov	oldTextColor.sel,dx
	mov	oldTextColor.off,ax

	mov	pSrcDev.bmType, 0	;set up bitmap header of face source
	mov	word ptr pSrcDev.bmPlanes, 0101h    ;monochrome bitmap
	.errnz	bmBitsPixel-bmPlanes-1
	mov	bx, pDC 		;DS:BX-->DC
	mov	ax, [bx].lpPDevice.off
	mov	dx, [bx].lpPDevice.sel	;DX:AX-->PDevice
	mov	pSrcDev.bmlpPDevice.off, ax
	mov	pSrcDev.bmlpPDevice.sel, dx
	mov	pSrcDev.bmSegmentIndex, 0   ;assume small (<64k) glyph images
	mov	pSrcDev.bmScanSegment, -1
	mov	pSrcDev.bmFillBytes, 0

	les	bx, lpEFont		;ES:BX-->engine realized font
	assumes es, nothing
	push	es:[bx].erAscent	;move starting drawing position to
	push	nEscapement		;baseline of first glyph to draw.
	mov	ax, nAspectXY		;need to apply aspect ratio correction
	mul	es:[bx].erAscent	;when computing baseline position in X
	mov	al, ah			;based on ascent of font
	mov	ah, dl
	push	ax
	push	nEscapement

	mov	ax, es:[bx].erhPFont	;need to fix PFont in physical memory
	mov	hPhysFont, ax		;save handle to PFont locally
	cCall	GlobalFix, <ax>
	mov	lpPhysFont.sel, dx	;save this as selector to PFont

	cCall	RSin
	add	ax, wX
	mov	nDestX, ax		;save initial drawing position locally
	cCall	RCos
	add	ax, wY
	mov	nDestY, ax

	push	lpPhysFont.sel		;arg for AllocSelector
	cCall	AllocSelector
	mov	pSrcDev.bmBits.sel, ax	;save alias for PFont selector
	cCall	GetSelectorBase, <seg_lpPhysFont>
	mov	dwPFontBase.lo, ax
	mov	dwPFontBase.hi, dx	;save PFont's physical selector base
	mov	wDataSel, ds		;save selector to Data segment
	cCall	MungeDX 		;SS:DI-->DX for absolute horiz. spacing

	lds	si, lpString
	assumes ds, nothing

ROBigOutputLoop:
	push	pDC			;pass pDC to BltBmp
	cCall	GetX
	push	ax			;pass dest. X to BltBmp
	cCall	GetY
	push	ax			;pass dest. Y to BltBmp
	push	pSrcDev.bmBits.sel	;first set selector base
	cCall	SetSelectorBase, <dwPFontBase>
	les	bx, lpPhysFont		;ES:BX-->physical font
	lodsb				;AL: next character to show
	cmp	al, es:[bx].dfFirstChar
	jb	ROUseDefaultChar
	cmp	al, es:[bx].dfLastChar
	jbe	ROHaveChar
ROUseDefaultChar:
	mov	al, es:[bx].dfDefaultChar
	add	al, es:[bx].dfFirstChar
ROHaveChar:
	sub	al, es:[bx].dfFirstChar
	sub	ah, ah
	mov	bx, fsFlags		;assume version 2.X font
	shl	ax, 1
	add	bx, ax
	mov	cl, bFontFlags
	and	cx, BIGFONT
	jz	@f
	add	bx, EXTRA_HEADER_STUFF
	shl	ax, 1
@@:
	add	bx, ax			;ES:BX-->offset to glyph metrics, bits
	sub	dx, dx			;assume 2.X version fonts again
	mov	ax, es:[bx][2]		;AX low word of offset to bits
	jcxz	@f			;if CX==0==>is version 2.X font
	mov	dx, es:[bx][4]		;version 3.X font
@@:
	mov	bx, dx			;check for NULL offset==>non-resident
	or	bx, ax			; glyph==>no can do
	jz	ROUpdateNoOutput
	push	pSrcDev.bmBits.sel	;pass arguments to LongPtrAdd
	push	0
	push	dx
	push	ax
	cCall	LongPtrAdd		;DX:AX-->glyph metrics and bits
	mov	es, dx
	mov	bx, ax			;ES:BX-->glyph metrics and bits

	lea	ax, [bx][size GLYPHMETRICS]
	mov	pSrcDev.bmBits.off, ax	;ES:AX-->glyph bits==bmp bits
	mov	ax, es:[bx].gmBlackBoxX
	mov	pSrcDev.bmWidth, ax	;this will be the with of bitmap
	add	ax, 1fh 		;round up to next DWORD boundary
	and	al, 0e0h
	shr	ax, 3			;AX: # of bytes per scan line
	jz	ROUpdateNoOutput	;cannot output zero size bmp
	mov	pSrcDev.bmWidthBytes, ax
	mov	cx, es:[bx].gmBlackBoxY ;CX: height of black box
	mov	pSrcDev.bmHeight, cx	;this will be height of bitmap
	mul	cx			;DX:AX: # of bytes per bit plane
	mov	pSrcDev.bmWidthPlanes.lo, ax
	mov	pSrcDev.bmWidthPlanes.hi, dx
	mov	ax, es:[bx].gmGlyphOriginX
	mov	dx, es:[bx].gmGlyphOriginY
	mov	bx, sp			;SS:BX-->dest. Y
	sub	ss:[bx], dx		;account for glyph origin in Y
	add	ss:[bx][2], ax		;account for glyph origin in X

	mov	ds, wDataSel
	assumes ds, Data
	lea	ax, pSrcDev
	cCall	BltBmpFar, <ax, dwRop3>
	mov	ds, lpString.sel
	assumes ds, nothing
ROUpdateLoop:
	dec	wCount
	jz	RODone
	jmp	ROBigOutputLoop

ROUpdateNoOutput:
	add	sp, 6			;remove arguments from stack
	jmps	ROUpdateLoop		;do the loop logic

RODone:
	cCall	GlobalUnFix, <hPhysFont>
	push	pSrcDev.bmBits.sel
	cCall	FreeSelector
	cCall	SelectObject, <hDC, hBrush>
	cCall	DeleteObject, <ax>	;get rid of text colored brush now

	cCall	SetBkColor,<hDC,oldBkColor>	; restore bk/text colors
	cCall	SetTextColor,<hDC,oldTextColor>

	mov	hBrush, 0
	retf
cEnd	<nogen>

;****************************Public*Function***********************************
;This function is called to render glyphs as polypolygons.  The arguments
;passed to this function are similar to StrBlt.  The background mode is always
;transparent when this function is called.  Mapping mode is MM_TEXT.
;******************************************************************************

cProc	EnginePolygonOut, <FAR, PUBLIC>, <ds, si, di>
	parmW	hDC
	parmW	pDC
	parmW	nDestX
	parmW	nDestY
	parmD	lpClip
	parmD	lpStr
	parmW	nCount

	localD	lpEFont
	localD	ptOrigin
	localW	hPhysFnt
	localW	nWindowOffsetX
	localW	nWindowOffsetY
	localW	<wPFontSel, wPFontAlias>
	localB	<bFirst, bLast, bDefault, bShiftFactor>
cBegin
	assumes ds, Data
	push	ds			;save our Data selector
	mov	bx, pDC
	mov	si, [bx].lpPFont.off
	mov	ds, [bx].lpPFont.sel	;DS:SI-->EFont
	assumes ds, nothing
	mov	lpEFont.sel, ds
	mov	lpEFont.off, si
	assumes ds, nothing
	mov	cx, nDestX
	mov	nWindowOffsetX, cx
	mov	cx, nDestY
	mov	nWindowOffsetY, cx	;save locally
	mov	ax, [si].erhPFont	;AX: handle to PFont
	mov	hPhysFnt, ax		;save locally
	cCall	GlobalFix, <ax> 	;DX:AX-->PFont
	mov	wPFontSel, dx		;save selector for PFont
	mov	ax, fsCharOffset-EXTRA_HEADER_STUFF
	sub	bx, bx
	test	[si].erFlags, BIGFONT
	jz	EPOHaveHeaderSize
	add	ax, EXTRA_HEADER_STUFF
	inc	bx
EPOHaveHeaderSize:
	mov	di, ax			;DX:DI-->PFont's char offset table
	mov	bShiftFactor, bl
	mov	ax, word ptr [si].erFirstChar
	.errnz	erLastChar-erFirstChar-1;copy first, last, and default char
	sub	ah, al			; to local stack frame
	mov	bFirst, al
	mov	bLast, ah
	mov	al, [si].erDefaultChar
	mov	bDefault, al
	cCall	AllocSelector, <dx>
	mov	wPFontAlias, ax
	pop	ds			;need DS=Data when calling output stuff
	assumes ds, Data
;	jmps	EPOOutputLoop
	errn$	EPOOutputLoop

EPOOutputLoop:
	dec	nCount			;loop logic--need to handle case of
	jl	EPOLoopFinished 	; count==0
	cCall	GetSelectorBase, <wPFontSel>
	cCall	SetSelectorBase, <wPFontAlias, dx, ax>
	les	si, lpStr
	lods	byte ptr es:[si]	;AL: next character
	mov	lpStr.off, si
	cmp	al, 01Eh		; no output for special "blank"
	je	EPOOutputLoop
	sub	al, bFirst		;un-bias
	cmp	al, bLast		;range check
	ja	EPOUseDefaultChar	;default character?
EPOComputeOffset:
	mov	es, wPFontSel
	assumes es, nothing
	sub	ah, ah			;compute offset into char-offset table
	shl	ax, 1
	mov	bx, ax
	mov	cl, bShiftFactor
	shl	ax, cl
	add	bx, ax			;BX: index into char offset table
	mov	cx, es:[di][bx][2]	;need to check if glyph cached
	sub	dx, dx			;assume this is a small font
	cmp	es:[fhVersion], 0300h	;does this font have DWORD offsets?
	jb	@f			;no
	mov	dx, es:[di][bx][4]	;get high word of offset
	or	cx, dx			;check of offset is non-zero
@@:
	jcxz	EPOOutputLoop		;No.  Glyph has no outline form (blank)
	push	hDC			;pass arguments to PolyPolygonOut
	push	nWindowOffsetX
	push	nWindowOffsetY
	mov	ax, es:[di][bx] 	;AX: cell width of glyph
	add	nWindowOffsetX, ax	;advance draw position

	cCall	LongPtrAdd, <wPFontAlias, 0, dx, es:[bx][di][2]>
	cCall	PolyPolygonOut, <dx, ax, lpClip>
	jmp	EPOOutputLoop

EPOUseDefaultChar:
	mov	al, bDefault		;use default char instead of requested
	jmps	EPOComputeOffset

EPOLoopFinished:
	cCall	GlobalUnfix, <hPhysFnt>
	cCall	FreeSelector, <wPFontAlias>
cEnd

cProc	PolyPolygonOut, <NEAR, PUBLIC>, <di>
	parmW	hDC
	parmW	nDrawX
	parmW	nDrawY
	parmD	lpPolyPoints
	parmD	lpClipRect

	localW	nPoints
	localW	wStackTop
	localW	nOldVal
cBegin
	assumes ds, Data
	mov	bx, hDC
	LMHtoP	bx			;DS:BX-->DC
	push	bx			;pass pointer to DC
	push	nDrawX
	push	nDrawY
	push	dx
	push	ax
	add	ax, size GLYPHMETRICS
	push	dx
	push	ax
	push	lpClipRect.sel
	push	lpClipRect.off
	cCall	DrawOutline
cEnd
;----------------------------------------------------------------------------;
sEnd EngineMiscSeg
end
