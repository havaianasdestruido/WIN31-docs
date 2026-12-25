title	Font Engine Object Management Support Module
if1
%out	Font Engine 3  Object Management
endif

;********************************Module*Header*********************************
;This file contains functions related to realized scalable font object
;management.
;
;Created by Gunter Zieber [GunterZ] some time during the summer of 1990
;******************************************************************************

.286
.xlist
include cmacros.inc
include gdimem.inc
include gdimacro.inc
include gditype.inc
include gdilfont.inc
include fontdefs.inc
include gdidc.inc
include gdiinfo.inc
include gdifeng.inc
.list

externFP    GlobalAlloc 		;in KERNEL
externFP    GlobalReAlloc
externFP    GlobalLock
externFP    GlobalUnlock
externFP    GlobalFlags
externFP    GetProfileInt
externFP    GetProfileString
externFP    WriteProfileString

externNP    FillFontTransform		;in FONTENG1.ASM
externNP    DiscardEngineFont		; in delfont.asm
externFP    GDIFindAtom 		;in HELPER.ASM
externFP    GDIGetAtomName		;in HELPER.ASM

ifdef	DEBUG
externFP    OutputDebugString
externFP    RealGlobalFree
else
externFP    GlobalFree
endif

MIN_CACHE_SIZE	    equ 1024

sBegin	Data
globalW hEFTHandle, 0			;handle to EFT
externW Num_PF_Instances		;# of entries in PFI
externW hScreenDC			;in DCMAN1.ASM
sEnd	Data


createSeg _INIT,FontEngineInit,byte,public,CODE
sBegin	FontEngineInit
assumes cs,FontEngineInit
assumes ds,Data

cProc	InitEFT, <NEAR, PUBLIC>
cBegin
	assumes ds, Data
	push	GMEM_MOVEABLE + GMEM_ZEROINIT + GMEM_SHARE
	push	0
	push	(eftEntries + NEW_ENTRIES*(size EFTEntry) + 0fh) and 0fff0h
	cCall	GlobalAlloc
	or	ax, ax
	jz	IEFTExit		;error exit if alloc failed
	mov	[hEFTHandle], ax
	push	ax			;for GlobalUnlock later on
	cCall	GlobalLock, <ax>
	mov	es, dx
	assumes es, nothing
	mov	bx, ax			;ES:BX-->EFTHeader
	mov	es:[bx].eftMaxCount, NEW_ENTRIES ;have 8 entries to start with
	cCall	GlobalUnlock
	mov	ax, 1			;AX==1
IEFTExit:
cEnd
sEnd	FontEngineInit			;_INIT segment


createSeg _FONTRES,Res,byte,public,CODE
sBegin	Res
assumes cs,Res
assumes ds,data

ifdef	DEBUG

cProc	GlobalFree, <FAR, PUBLIC>
	parmW	hMem
cBegin
	assumes ds, nothing
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	mov	cx, hEFTHandle		;global variable
	jcxz	GFRealFree
	push	cx			;for GlobalUnlock later on
	cCall	GlobalLock, <cx>
	mov	es, dx
	mov	bx, ax			;ES:BX-->EFT
	mov	cx, es:[bx].eftMaxCount ;CX: Max # of entries in EFT
	lea	bx, [bx].eftEntries	;ES:BX-->first entry in EFT
	mov	ax, hMem
GFBrowseLoop:
	cmp	es:[bx].eftHandle, ax
	je	GFBadNews
GFContinue:
	add	bx, size EFTEntry
	loop	GFBrowseLoop
	jmps	GFCleanUp

GFBadNews:
	int	3
	jmps	GFContinue

GFCleanUp:
	cCall	GlobalUnlock		;arg on stack
GFRealFree:
	cCall	RealGlobalFree, <hMem>
cEnd

szBadEFT    db	'Corrupted EFT!', 10, 13, 0

cProc	CheckEFT, <FAR, PUBLIC>
cBegin	<nogen>
	push	si
	push	di
	push	cx

	mov	si, eftEntries
	sub	di, di
	mov	cx, ds:[eftMaxCount]
CEFTLoop:
	cmp	[si].eftHandle, 0
	jz	CEFTLoopLogic
	inc	di
CEFTLoopLogic:
	add	si, size EFTEntry
	loop	CEFTLoop

	cmp	ds:[eftCount], di
	je	CkEFTExit

	push	cs
	push	ResOFFSET szBadEFT
	cCall	OutputDebugString
	int	3
CkEFTExit:
	pop	cx
	pop	di
	pop	si
	retf
cEnd	<nogen>
endif

cProc	ChangePFontFlags, <NEAR>
	localW	wFlags
cBegin
	push	ax			;pass arg to GlobalUnlock
	mov	wFlags, cx		;flags are passed in CX
	cCall	GlobalLock, <ax>	;save it for unlock later on
	mov	es, dx
	mov	bx, ax			;ES:BX-->EFont
	push	es:[bx].erhPFont	;AX: handle to physical font object
	push	es:[bx].erSizePFont.lo
	push	es:[bx].erSizePFont.hi
	push	wFlags
	cCall	GlobalReAlloc
	cCall	GlobalUnlock
cEnd

cProc	DeleteEngineFontFar, <FAR, PUBLIC>
	parmW	hEFont
cBegin
	cCall	DeleteEngineFont, <hEFont>
cEnd

;******************************Public*Routine**********************************
;this function is called from ScanPFI (DELFONT.ASM) only if the font to be
;deleted was realized by a font engine.  First all objects allocated by GDI
;are freed and then the font engine is called to get rid of the object it
;created in response to a RealizeEngineFont call.
;******************************************************************************

cProc	DeleteEngineFont, <NEAR, PUBLIC>,<si>
	parmW	hEFont
cBegin
	assumes ds, Data
	cCall	GlobalLock, <hEFTHandle>
	push	ds			; save data segment

	mov	ds, dx
	assumes ds, nothing
ifdef	DEBUG
	cCall	CheckEFT
endif
	mov	si, ax			;DS:SI-->EFT Header
	mov	cx, [si].eftCount	;CX: # of entries in EFT
	mov	bx, hEFont		;BX: handle, is in AX after next call
	add	si, eftEntries		;DS:SI-->1st EFT entry
	cCall	<far ptr FindEFTIndexByHandleFar> ;DS:SI-->EFT entry for handle
	inc	ax			;is it a valid index?
	jz	font_deleted

	cmp	[si].eftUseCount, 0	;make sure font is not selected anymore
	jne	font_deleted		;oh no! font is still selected!
	mov	cx, GMEM_MODIFY or GMEM_DISCARDABLE
	cCall	ChangePFontFlags	;mark PFont discardable

font_deleted:
ifdef	DEBUG
	cCall	CheckEFT
endif
	pop	ds			; restore data segment
	assumes	ds,Data
	cCall	GlobalUnlock, <hEFTHandle>
cEnd

cProc	CompactEFT, <NEAR, PUBLIC>, <ds, si, di>
	localW	hEFT
	localW	nCopy
	localW	nCount
	LocalW	selData
cBegin
	assumes ds, Data
	mov	selData,ds
	mov	ax, hEFTHandle
	mov	hEFT, ax
	cCall	GlobalLock, <ax>
	mov	ds, dx
	assumes ds, nothing
ifdef	DEBUG
	cCall	CheckEFT
endif
	mov	di, ax			;DS:DI-->EFT Header
	mov	cx, [di].eftMaxCount	;determine the number of bytes to move
	dec	cx			;when compacting the EFT.  We assume
	mov	ax, size EFTEntry	;the worst case since there may be
	mul	cx			;holes in the EFT
	mov	nCopy, ax
	mov	cx, [di].eftCount	;CX: # of entries in EFT
	jcxz	DEFCompactDone_10	;no entries--nothing to do
	mov	nCount, cx		;save locally
	add	di, eftEntries		;DS:DI-->1st EFT entry
DEFCompactEFT:				;time to walk the EFT and compact it
	cmp	[di].eftUseCount, 0	;if select count!=0, cannot discard
	jne	DEFNextIteration_10
	mov	cx, [di].eftHandle	;if handle==0, inc count (by not dec)
	jcxz	DEFCompactIt		; and compact EFT
	cCall	GlobalLock, <cx>
	mov	es, dx
	xchg	ax, bx			;ES:BX-->EFont
	mov	si, es:[bx].erhPFont	;SI: hPFont
	test	es:[bx].erFlags, TT_GEN_ERROR	;check if EFont is okay
	jnz	DEFEFontDefective	;some error occured earlier

	cCall	GlobalFlags, <si>
	test	ah, GMEM_DISCARDED shr 8;has PFont been discarded?
	jz	DEFNextIteration	;no
DEFEFontDefective:
	cCall	GlobalFree, <si>	;free selector
	cCall	GlobalUnlock, <[di].eftHandle>
ifdef	DEBUG
	cCall	RealGlobalFree, <[di].eftHandle>
else
	cCall	GlobalFree, <[di].eftHandle>
endif

; remove from instance list
	cCall	DiscardEngineFont,<[di].eftHandle,selData>
	mov	[di].eftHandle,0	; mark it as a non-font

	dec	nCount			;one font less to go
	dec	ds:[0].eftCount 	;one font less in list now
DEFCompactIt:
	cmp	nCount, 0		;is there anything to move?
	jz	DEFCompactDone		;no.  We're done.
	mov	cx, nCopy
	lea	si, [di][(size EFTEntry)]
	smov	es, ds			;DS:SI-->next entry, ES:DI-->current
	shr	cx, 1			;if CX==0 nothing will be moved.
	push	di			;save current offset into EFT
rep	movsw
if ((size EFTEntry) and 1)		;need the following code only if
	jnc	@f			;CX could have been odd
	movsb
@@:
endif
	pop	di			;DS:DI-->next EFT entry
	sub	nCopy, size EFTEntry
	jmps	DEFCompactEFT		;at least one more entry to do

DEFCompactDone_10:
	jmps	DEFCompactDone

DEFNextIteration:
	cCall	GlobalUnlock, <[di].eftHandle>
DEFNextIteration_10:
	add	di, size EFTEntry	;DS:DI-->next EFT entry
	sub	nCopy, size EFTEntry	;update # of elements to copy
	dec	nCount			;update loop count
	jnz	DEFCompactEFT		;test next EFont if it is still around
	jmps	DEFCompactDone

DEFSetMinCount:
	mov	si, NEW_ENTRIES
	jmps	DEFHaveMaxCount

DEFCompactDone:
	mov	si, ds:[eftCount]
	mov	cx, si
	dec	si
	js	DEFSetMinCount
	and	si, not (NEW_ENTRIES-1)
	add	si, NEW_ENTRIES 	;SI: new max count
DEFHaveMaxCount:
	imul	di, ds:[eftMaxCount], size EFTEntry
	add	di, eftEntries+0fh
	and	di, 0fff0h		;DI: end of alocated area
	imul	dx, cx, size EFTEntry
	add	dx, eftEntries		;DX: offset where to start blank stuff
	mov	cx, di
	sub	cx, dx
	jz	DEFCheckSize
	shr	cx, 1
	mov	di, dx
	sub	ax, ax
	smov	es, ds
rep	stosw
DEFCheckSize:
	mov	di, ds:[eftMaxCount]	;DI: current max count
	mov	ds:[eftMaxCount], si	;update max count
	cCall	GlobalUnlock, <hEFT>	;always need to unlock EFT first
	cmp	di, si
	je	DEFDone
	imul	ax, si, size EFTEntry
	add	ax, eftEntries + 0fh	;AX: new size
	and	al, 0f0h		;round up to next paragraph
	push	hEFT
	push	0
	push	ax
	push	GMEM_MOVEABLE
	cCall	GlobalReAlloc
DEFDone:
ifdef	DEBUG
	mov	ds, hEFT
	cCall	CheckEFT
endif
cEnd
sEnd	Res


sBegin	Code
assumes cs, Code
assumes ds, Data
assumes es, nothing

cProc	DoPFontStuffFar, <FAR, PUBLIC>
cBegin	<nogen> 			;Don't want any of that prolog stuff
	cCall	DoPFontStuff
	retf
cEnd	<nogen>

;***********************************Public*Routine*****************************
;Creates a discardable PFont if necessary.
;On entry:
;   ES:BX-->EFont
;Return:
;   AX:     handle to PFont (unlocked, movable, discadable) or NULL
;	    in case of an error
;******************************************************************************

cProc	DoPFontStuff, <NEAR, PUBLIC>
	localD	lpEFont
	localW	wRetVal
cBegin					;ES:BX-->EFont on entry
	mov	lpEFont.sel, es
	mov	lpEFont.off, bx 	;save far ptr to EFont
	mov	ax, es:[bx].erhPFont	;CX: handle to PFont or NULL
	mov	wRetVal, ax
	or	ax, ax			;do we have a PFont already?
	jz	DPSMakePFont		;no
DPSHavePFont:
	push	es:[bx].erhPFont	;possible arg for GlobalFree
	cCall	GlobalFlags, <es:[bx].erhPFont>
	test	ax, GMEM_DISCARDED
	jz	DPSReallyHavePFont

	cCall	GlobalFree		;arg already on stack
	les	bx, lpEFont		;ES:BX-->engine realized font
	mov	es:[bx].erhPFont, 0	;have no PFont to start with

DPSMakePFont:				;ES:BX-->EFont
	cCall	<far ptr MakePFont>, <es, bx>	;far call--saves DS
	or	ax, ax			;did it succeed?
	jz	DPSExit 		;no!
	mov	wRetVal, ax		;save return value
	push	ax			;arguments for GlobalReAlloc
	push	0
	push	0
	push	GMEM_MODIFY+GMEM_MOVEABLE+GMEM_DISCARDABLE
	cCall	GlobalUnlock, <ax>	;unlock PFont first
	cCall	GlobalReAlloc		;now mark it as discardable
	sub	sp, 2			;this will save us a jump

DPSReallyHavePFont:
	add	sp, 2			;get that handle off the stack
	mov	ax, wRetVal		;show success
DPSExit:
cEnd

cProc	FindEFTIndexByHandleFar, <FAR, PUBLIC>
cBegin	nogen
	mov	ax, bx			;put handle to EFont into AX now.
	call	FindEFTIndexByHandle	;do our thing
	retf
cEnd	nogen

cProc	FindEFTIndexByHandle, <NEAR>
cBegin
	mov	dx, cx			;save loop count in DX
FBHLoop:
	mov	bx, [si].eftHandle	;BX: handle to an EFont or 0
	cmp	ax, bx			;is it the handle we wanted?
	je	FBHComputeIndex 	;yes, entry found
	add	si, size EFTEntry	;nope, keep going
	neg	bx			;if handle is 0, increment CX by 1
	cmc
	adc	cx, 0
	loop	FBHLoop
	sub	ax, ax			;handle was not in EFT
	dec	ax			;-1L is error return value
	cwd
	jmps	FBHExit

FBHComputeIndex:
	sub	dx, cx			;index in DX, DS:SI-->that EFT entry
FBHExit:
cEnd

cProc	LockEFTFar, <FAR, PUBLIC>
cBegin	nogen
	call	LockEFT
	retf
cEnd	nogen

cProc	LockEFT, <NEAR>
	localW	hEFT
cBegin
	assumes ds, Data
	mov	ax, hEFTHandle
	mov	hEFT, ax
	cCall	GlobalLock, <ax>
	mov	ds, dx
	mov	si, ax			;DS:SI-->EFT header
	mov	cx, ds:[si].eftCount	;return # of EFT entries in CX
	add	si, eftEntries		;return DS:SI-->1st EFT entry
	mov	ax, hEFT		;return handle to EFT in AX
cEnd

;****************************Public*Routine************************************
;This function is called from GetPFont to decrement the use count of the given
;font by one and if the use count is now zero the PFont object will be marked
;as moveable and discardable.
;******************************************************************************

cProc	UpdateEFTOldFont, <NEAR, PUBLIC>, <ds, si, di>
	parmW	hOldHandle		;handle to font just deselected, if!=0
	parmD	lpOldFont

	localW	hEFT
cBegin
	cCall	LockEFT 		;DS:SI-->1st entry in EFT
	assumes ds, nothing
	mov	hEFT, ax		;save handle to EFT
	mov	ax, hOldHandle
	or	ax, ax
	jz	UEFTExit
	cCall	FindEFTIndexByHandle
	inc	ax			;AX should NEVER be zero now
	jz	UEFTExit		;to avoid serious crashes
	dec	[si].eftUseCount	;EFont is now in 1 fewer DC
	jnz	UEFTExit		;font is still selected, can't discard
	les	bx, lpOldFont
	arg	<es:[bx].erhPFont, 0, 0>
	cCall	GlobalReAlloc, <GMEM_MODIFY+GMEM_MOVEABLE+GMEM_DISCARDABLE>
UEFTExit:
	cCall	GlobalUnlock, <hEFT>
cEnd

;****************************Public*Routine************************************
;This function is called from GetPFont to increment the use count of the given
;font by one and if the initial use count of this font is zero the PFont
;object will be marked as moveable but not discardable.
;******************************************************************************

cProc	UpdateEFTNewFont, <NEAR, PUBLIC>, <ds, si>
	parmW	hEFnt
	parmD	lpEFont
	parmW	wMemFlgs

	localW	hEFT
cBegin
	cCall	LockEFT
	mov	hEFT, ax
	mov	ax, hEFnt
	cCall	FindEFTIndexByHandle
	inc	ax			;is it a valid index?
	jz	UUCExit 		;no! return error code of 0 in AX
	cmp	[si].eftUseCount, 0	;is font not yet selected anywhere?
	jne	UUCIncrementCount	;yes.  PFont is not discardable now
	test	wMemFlgs, GMEM_DISCARDABLE
	jz	UUCIncrementCount	;PFont is not discardable
	les	bx, lpEFont
	arg	<es:[bx].erhPFont, 0, 0>
	cCall	GlobalReAlloc, <GMEM_MODIFY+GMEM_MOVEABLE>
UUCIncrementCount:
	inc	[si].eftUseCount
	cCall	GlobalUnlock, <hEFT>
UUCExit:
cEnd

sEnd	Code
;----------------------------------------------------------------------------;
if 0
createSeg _ENGINE_MISC, EngineMiscSeg, byte, public, CODE
sBegin	EngineMiscSeg
assumes cs, EngineMiscSeg

;********************************Public*Routine********************************
;Exported function.  This function is called when the system is shut down
;in an orderly fashion.  It is used to update a section in WIN.INI that
;lists the scalable fonts that are to be preloaded during the next Windows
;session.
;******************************************************************************

szFonts 	db  'PreLoadFonts'
pNull		db  0
szNumFonts	db  'nNumFonts', 0
szTemplate	db  'Font'
SIZE_TEMPLATE	equ $-offset szTemplate

DEFAULT_FONTS	equ 24
KEYSIZE_HI	equ 0
KEYSIZE_LO	equ 0ffe0h
MAX_STRING	equ 100 		;64 should be the absolute max.
MIN_STRING	equ 15
EMIT		equ 01h
DONE		equ 02h

PreLoadList	struc
    pllKey	dw  0
    pllHeight	dw  0
    pllWidth	dw  0
    pllEsc	dw  0
    pllWeight	dw  0
    pllItalic	dw  0
    pllCharSet	dw  0
    pllPitch	dw  0
    pllFlags	dw  0
    pllFaceAtom dw  0
PreLoadList	ends

DEFTNoEntries_0:
	jmp	DEFTNoEntries

cProc	DumpEFT, <FAR, PUBLIC, EXPORTED>, <si, di>
	localW	wDataSel
	localW	hEFT
	localW	nEFTEntries
	localW	nINIEntries
	localW	<iLoop1, iLoop2>
	localW	hKeys
	localD	lpKeys
	localW	nSizeKeys
	localW	<iNumKeys, iCurrentKey>
	localW	nLastEntry
	localW	hTable
	localD	lpTable
	localV	pResSpot, 12
	localV	pStringBuffer, MAX_STRING
	localV	pTempKey, %(SIZE_TEMPLATE+6)
cBegin
	assumes ds, Data
	mov	wDataSel, ds		;need this later
	mov	iNumKeys, 0		;initialize local variable
	mov	bx, hScreenDC
	LMHtoP	bx			;DS:BX-->screen DC
	mov	bx, [bx].pPDeviceBlock
	lea	si, [bx].PhysGDIINFO.dpLogPixelsX
	smov	es, ss
	lea	di, pResSpot		;ES:DI-->resolution+spot size array
	lodsw
	movsw				;copy logical rasterization in Y and X
	stosw
	.errnz	dpLogPixelsY-dpLogPixelsX-2
	add	si, dpSpotSizeX-dpDCManage
	movsw				;copy spot size of display device.
	movsw
	movsw
	movsw

;Proceed by getting the number of possible entries and enumerate all existing
;keys.

	push	cs
	push	EngineMiscSegOFFSET szFonts
	push	cs
	push	EngineMiscSegOFFSET szNumFonts
	push	DEFAULT_FONTS
	cCall	GetProfileInt
	or	ax, ax			;is this feature enabled?
	jz	DEFTNoEntries_0 	;no
	mov	nINIEntries, ax 	;save # of WIN.INI entries possible
	mov	iLoop2, ax		;may need that value much later
	push	GMEM_SHARE or GMEM_MOVEABLE
	push	KEYSIZE_HI
	push	KEYSIZE_LO
	cCall	GlobalAlloc
	or	ax, ax
	jz	DEFTNoEntries_0
	mov	hKeys, ax
	cCall	GlobalLock, <ax>	;DX:AX-->where to put key names
	mov	lpKeys.sel, dx
	mov	lpKeys.off, ax		;save ptr locally
	imul	bx, nINIEntries, (size PreLoadList)
	lea	ax, [bx][-(size PreLoadList)]
	mov	nLastEntry, ax		;save offset to last table entry
	push	GMEM_SHARE or GMEM_MOVEABLE or GMEM_ZEROINIT
	push	0
	push	bx
	cCall	GlobalAlloc
	or	ax, ax
	jz	DEFTNoTable_0
	mov	hTable, ax
	cCall	GlobalLock, <ax>
	mov	lpTable.sel, dx
	mov	lpTable.off, ax
	push	cs
	push	EngineMiscSegOFFSET szFonts
	push	0
	push	0
	push	cs
	push	EngineMiscSegOFFSET pNull
	cCall	GetProfileString, <lpKeys, KEYSIZE_LO>
	mov	nSizeKeys, ax		;save number of bytes for keys
	push	lpTable.off		;save for later
	or	ax, ax
	jz	DEFTNoPrevEntries

;There may already be some fonts listed in WIN.INI that are to be preloaded
;during the next Windows session.  All entries are parsed and the ones that
;are valid descriptions of scalable fonts are entered into a table to be
;merged with the current list of fonts in the system at this point.

	les	di, lpKeys
DEFTReadTable:
	push	cs
	push	EngineMiscSegOFFSET szFonts
	push	es
	push	di
	push	cs
	push	EngineMiscSegOFFSET pNull
	lea	si, pStringBuffer
	cCall	GetProfileString, <ss, si, MAX_STRING>
	cmp	ax, MIN_STRING
	jl	DEFTNextKey

	lea	ax, [di][1]		;AX: offset to current key plus one
	les	di, lpTable		;ES:DI-->table entry to fill in
	stosw				;save offset to key
	mov	cx, (',' shl 8)+7	;seven numerical values follow
DEFTParseLoop:
	sub	ax, ax
	cwd				;compose value in DX
DEFTNextByte:
	lods	byte ptr ss:[si]	;AL: next byte in string
	cmp	al, ch			;end of this entry?
	je	DEFTNextEntry		;yes
	sub	al, '0'
	jb	DEFTInvalidEntry
	cmp	al, 10
	jae	DEFTInvalidEntry
DEFTHaveHex:
	imul	dx, 10
	add	dx, ax
	jmps	DEFTNextByte

DEFTNoTable_0:
	jmp	DEFTNoTable

DEFTNextEntry:
	xchg	ax, dx
	stosw
	dec	cl
	jnz	DEFTParseLoop

	inc	di			;skip over pllFlags for now
	inc	di
	push	es
	cCall	GDIFindAtom, <ss, si>
	pop	es
	stosw				;save family name atom locally
	mov	lpTable.off, di 	;save pointer to next table entry

	inc	iNumKeys
DEFTInvalidEntry:
DEFTNextKey:
	mov	ax, iNumKeys		;don't overfill our array
	cmp	ax, nINIEntries
	jae	DEFTConnectEFT
	les	di, lpKeys		;ES:DI-->array of key strings
	sub	ax, ax
	mov	cx, nSizeKeys
repne	scasb
	jcxz	DEFTConnectEFT
	mov	nSizeKeys, cx
	mov	lpKeys.off, di
	jmps	DEFTReadTable

DEFTCleanup_0:
	jmp	DEFTCleanup

DEFTFillTableEFT_0:
	jmp	DEFTFillTableEFT

;The WIN.INI entries, if any, have been read, parsed, and stored in a table.
;Next, the table entries are compared to the fonts currently in the EFT and
;each font that is both in the EFT and listed in WIN.INI is flaged.

DEFTConnectEFT:
DEFTNoPrevEntries:
	pop	lpTable.off		;restore variable containing table offs
	mov	ax, iNumKeys		;need the number of existing keys in
	mov	iCurrentKey, ax 	;order to generate new keys if needed

;Now get a hold of the EFT and see if there are any entries in it.

	cCall	LockEFTFar 		;DS:SI-->DS:SI-->1st EFT entry
	assumes ds, nothing
	mov	nEFTEntries, cx
	mov	iLoop1, cx
	mov	hEFT, ax
	jcxz	DEFTCleanup_0

	push	si			;keep offset to start of EFT
DEFTNextEntry_1:
	dec	iLoop1			;loop logic
	jl	DEFTFillTableEFT_0
	smov	es, ss
	lea	di, pResSpot		;ES:DI-->screen font resolution + spot
	lodsw				;AX: handle to EFont
	.errnz	eftHandle
	.errnz	eftFlags-eftHandle-2
	mov	bx, si			;DS:BX-->eftFlags
	add	si, eftDigitY-eftFlags	;DS:SI-->digitization in Y
	mov	cx, 6
rep	cmpsw
	lea	si, [bx][size EFTEntry][-2]
	jnz	DEFTNextEntry_1
	or	word ptr [bx], IS_SCREEN_FONT	;this is a screen font
	cmp	iNumKeys, 0		;are there any entries?
	jz	DEFTNextEntry_1
	push	ax			;pass EFont handle to GlobalUnlock
	push	ax			;pass EFont handle to GlobalLock
	cCall	GlobalLock		;arg already on stack
	mov	es, dx
	mov	di, ax			;ES:DI-->EFont
	push	ds
	push	es
	mov	ax, es:[di].erFace.lo	;ES:AX-->face name string
	mov	ds, wDataSel
	assumes ds, Data
	cCall	GDIFindAtom, <es, ax>	;AX: atom for family/face name of font
	pop	es			;ES:DI-->EFont
	lds	bx, lpTable		;DS:BX-->table of WIN.INI entries
	assumes ds, nothing
	mov	cx, iNumKeys
DEFTBrowseTableLoop_1:
	test	[bx].pllFlags, DONE	;check if this entry was already matched
	jnz	DEFTNextEntry_2 	;to some EFT entry
	cmp	[bx].pllFaceAtom, ax	;same face name?
	jnz	DEFTNextEntry_2
	mov	dx, [bx].pllHeight
	neg	dx
	cmp	dx, es:[di].erHeightEM
	jnz	DEFTNextEntry_2
	mov	dx, [bx].pllWidth
	cmp	dx, es:[di].erAvgWidth
	jnz	DEFTNextEntry_2
	mov	dx, [bx].pllEsc
	cmp	dx, es:[di].erEscapement
	jnz	DEFTNextEntry_2
	mov	dx, [bx].pllWeight
	cmp	dx, es:[di].erWeight
	jnz	DEFTNextEntry_2
	mov	dx, [bx].pllItalic
	cmp	dl, es:[di].erItalic
	jnz	DEFTNextEntry_2
	mov	dx, [bx].pllCharSet
	cmp	dl, es:[di].erCharSet
	jnz	DEFTNextEntry_2
	mov	dx, [bx].pllPitch
	cmp	dl, es:[di].erPitchAndFamily
	jnz	DEFTNextEntry_2

	or	[bx].pllFlags, DONE
	dec	nINIEntries		;update # of table entries left open
	jmps	DEFTSetFlags

DEFTNextEntry_2:
	add	bx, size PreLoadList
	loop	DEFTBrowseTableLoop_1
DEFTSetFlags:
	pop	ds			;DS:SI-->next EFT entry
	assumes ds, nothing
	jcxz	DEFTNoFlags		;if CX==0 no match was found
	or	[si][-(size EFTEntry)].eftFlags, LINKED
DEFTNoFlags:
	cCall	GlobalUnlock		;arg already on stack
	jmp	DEFTNextEntry_1 	;browse entire EFT

DEFTCleanup_00:
	jmp	DEFTCleanup

;Now that any linkage between fonts listed in WIN.INI and the EFT has been
;established, the remaining slots for listing in WIN.INI, if any, are used
;to list TT fonts used in this session of Windows.

DEFTFillTableEFT:
	pop	si			;DS:SI-->EFT (1st entry)
	mov	cx, nINIEntries 	;CX: # of table entries left
	jcxz	DEFTCleanup_00		;done if no entries left
DEFTBrowseTableLoop_2:
	mov	ax, [si].eftFlags
	and	[si].eftFlags, not LINKED
	test	ax, LINKED
	jnz	DEFTNextEntry_3
	test	ax, IS_SCREEN_FONT
	jz	DEFTNextEntry_3

	mov	ax, [si].eftHandle
	push	ax			;for GlobalUnlock later on
	cCall	GlobalLock, <ax>
	push	si
	push	ds
	mov	ds, dx
	xchg	si, ax			;DS:SI-->EFont
	assumes ds, nothing
	les	di, lpTable		;ES:DI-->table
	add	di, nLastEntry
DEFTScanTableLoop_2:
	lea	ax, [di][-(size PreLoadList)]
	test	es:[di].pllFlags, DONE or EMIT
	xchg	di, ax
	jnz	DEFTScanTableLoop_2

	xchg	di, ax
	inc	di
	inc	di			;skip over key offset+1
	.errnz	pllHeight-pllKey-2
	mov	ax, [si].erHeightEM
	neg	ax
	stosw
	add	si, erAvgWidth
	movsw
	.errnz	pllWidth-pllHeight-2
	.errnz	erMaxWidth-erAvgWidth-2
	add	si, erEscapement-erMaxWidth
	movsw
	.errnz	pllEsc-pllWidth-2
	.errnz	erScaleX-erEscapement-2
	add	si, erWeight-erScaleX
	movsw
	.errnz	pllWeight-pllEsc-2
	.errnz	erCharSet-erWeight-2
	add	si, erItalic-erCharSet
	movsb
	inc	di
	.errnz	pllItalic-pllWeight-2
	.errnz	erUnderline-erItalic-1
	add	si, erCharSet-erUnderline
	movsb
	inc	di
	.errnz	pllCharSet-pllItalic-2
	.errnz	erPixWidth-erCharSet-1
	add	si, erPitchAndFamily-erPixWidth
	movsb
	inc	di
	.errnz	pllPitch-pllCharSet-2
	.errnz	erAvgWidth-erPitchAndFamily-1
	or	byte ptr es:[di], EMIT	;set EMIT flag for this entry
	inc	di
	inc	di			;skip over flags
	.errnz	pllFlags-pllPitch-2
	add	si, erFace-erAvgWidth
	push	es
	push	ds
	push	[si]
	mov	ds, wDataSel
	assumes ds, Data
	cCall	GDIFindAtom
	pop	es
	stosw
	.errnz	pllFaceAtom-pllFlags-2

	pop	ds
	pop	si			;DS:SI-->EFT entry
	assumes ds, nothing
	cCall	GlobalUnlock		;arg is already on stack
	dec	nINIEntries
	jz	DEFTEmitTable
DEFTNextEntry_3:
	add	si, size EFTEntry
	dec	nEFTEntries
	jnz	DEFTBrowseTableLoop_2

DEFTEmitTable:

;At last we have compiled a table of WIN.INI entries that reflect the usage
;of TT fonts during the current session.  Now it is time to emit those
;entries in case they have changed since the last session.

	lds	si, lpTable		;DS:SI-->table of used TT fonts
DEFTEmissionLoop:
	test	[si].pllFlags, EMIT
	jz	DEFTNextEntry_4

	inc	si
	inc	si
	.errnz	pllHeight-pllKey-2
	mov	cx, (pllFlags-pllHeight) shr 1
	smov	es, ss
	lea	di, pStringBuffer	;ES:DI-->where to store ProfileString
DEFTitoaLoop:
	lodsw				;fetch next numeric entry
	cCall	WtoA
	mov	byte ptr es:[di][-1], ','
	loop	DEFTitoaLoop

	push	ds
	push	word ptr [si][2]
	push	es
	push	di
	lea	bx, pStringBuffer[MAX_STRING]
	sub	bx, di			;need to compute the number of bytes
	push	bx			;left in the string buffer
	mov	ds, wDataSel
	assumes ds, Data
	cCall	GDIGetAtomName
	pop	ds
	assumes ds, nothing

	push	cs			;time to start passing arguments to
	push	EngineMiscSegOFFSET szFonts	;to WriteProfileString
	mov	ax, [si][pllKey-pllFlags]
	or	ax, ax
	jnz	DEFTHaveKey

	lea	di, pTempKey
	smov	es, ss
	push	ss			;pass ptr to where key will be composed
	push	di			;ES:DI-->tmp key
	mov	bx, si
	mov	si, EngineMiscSegOFFSET szTemplate
	mov	cx, SIZE_TEMPLATE
rep	movs	byte ptr es:[di], byte ptr cs:[si]
	lea	si, [bx][pllKey-pllFlags]
	mov	ax, iCurrentKey
	inc	iCurrentKey
	cCall	WtoA
	jmps	DEFTPassString
DEFTHaveKey:
	add	si, pllKey-pllFlags
	push	lpKeys.sel
	dec	ax
	push	ax
DEFTPassString:
	lea	ax, pStringBuffer
	push	ss
	push	ax
	cCall	WriteProfileString

DEFTNextEntry_4:
	add	si, size PreLoadList
	dec	iLoop2
	jnz	DEFTEmissionLoop

DEFTCleanup:
	mov	ds, wDataSel
	assumes ds, Data
	cCall	GlobalUnlock, <hEFT>
	cCall	GlobalUnlock, <hTable>
	cCall	GlobalFree, <hTable>
DEFTNoTable:
	cCall	GlobalUnlock, <hKeys>
	cCall	GlobalFree, <hKeys>
DEFTNoEntries:
cEnd

cProc	WtoA, <NEAR, PUBLIC>
cBegin
	mov	bx, 10
	push	0			;end of string delimiter
WTAConvert:
	sub	dx, dx
	div	bx
	add	dx, '0'
	push	dx
	or	ax, ax
	jnz	WTAConvert
WTAStringStoreLoop:
	pop	ax
	stosb
	or	ax, ax
	jnz	WTAStringStoreLoop
cEnd

sEnd	EngineMiscSeg

endif ;0
;----------------------------------------------------------------------------;
createSeg _FONTLOAD, nres, byte, public, CODE
sBegin	nres
assumes cs, nres
assumes ds, Data

;*****************************Public*Routine***********************************
;This routine is called from RealizeEngineFont to add the newly created EFont
;to the EFT.
;******************************************************************************

cProc	AddEFTEntry, <NEAR, PUBLIC>, <ds, si, di>
	parmW	hEFT
	parmW	pEFTStuff
	parmW	nIndex
cBegin
	assumes ds, Data
AEEBegin:
	cCall	GlobalLock, <hEFT>
	add	ax, eftEntries		;skip over object header
	mov	di, ax			;ES:DI-->1st entry in EFT
	mov	es, dx
	assumes es, nothing
ifdef	DEBUG
	push	ds
	smov	ds, es
	cCall	CheckEFT
	pop	ds
endif
	mov	ax, nIndex		;AX: index into EFT where to put this
	or	ax, ax			; entry if != -1
	jz	AEENewEntry		;get ready to add 1st entry
	inc	ax
	jz	AEEAppend
	dec	ax			;put this entry in this place
AEEComputeOffset:
	mov	bx, size EFTEntry
	mul	bx
	add	di, ax			;ES:DI-->current EFT entry
AEEFillEFTEntry:
	mov	cx, (size EFTEntry) shr 1
	mov	si, pEFTStuff
rep	movs	word ptr es:[di], word ptr ss:[si]
	mov	ax, 1			;show success
	jmps	AEEExit 		;we're done

AEENewEntry:
	inc	es:[0].eftCount 	;increment count (to 1)
	jmps	AEEFillEFTEntry 	;fill this first entry

AEEAppend:
	assumes ds, Data
	inc	es:[eftCount]		;assume success
	mov	cx, es:[0].eftMaxCount	;before growing the EFT try to find a
AEEFindHoleLoop:			; hole in it first
	cmp	es:[di].eftHandle, 0
	je	AEEFillEFTEntry
	add	di, size EFTEntry
	loop	AEEFindHoleLoop

	dec	es:[0].eftCount 	;undo object count update--need to
	mov	bx, hEFT		; grow EFT first and then add new entry

	imul	si, es:[0].eftMaxCount, size EFTEntry
	add	es:[0].eftMaxCount, NEW_ENTRIES
	add	si, eftEntries		;SI: offset to end of current table
	lea	ax, [si][NEW_ENTRIES*(size EFTEntry)]
	add	ax, 0fh 		;round size up to next paragraph
	and	al, 0f0h		;AX: new size
	push	bx			;pass old handle
	push	0
	push	ax			;pass new size to global-realloc
	push	GMEM_MOVEABLE or GMEM_ZEROINIT
	cCall	GlobalUnlock, <bx>	;first unlock EFT
	cCall	GlobalReAlloc		;grow EFT
	mov	[hEFTHandle], ax	;save handle to new block for EFT
	mov	hEFT, ax
ifdef	DEBUG
	push	ds			;check if GlobalReAlloc corrupted EFT
	mov	ds, ax
	cCall	CheckEFT
	pop	ds
endif
	jmp	AEEBegin		;start from the top

AEEExit:
ifdef	DEBUG
	push	ds
	smov	ds, es
	cCall	CheckEFT
	pop	ds
endif
	cCall	GlobalUnlock, <hEFT>
cEnd

;**********************************Public*Routine******************************
;For a given face name atom, log font and logical resolution in X and Y, this
;function will search the engine font table (EFT) if the requested font
;already exists.  If a matching EFont is found, it is verified that the
;corresponding PFont exists as well.  In case the PFont was discarded, an
;atempt is made to re-create that PFont.  Should that fail as well, the
;EFont is deleted and its corresponding EFT entry freed, and an error is
;returned indicating that it is impossible to realize the desired font.
;
;Return Values:
;   AX==0   no matching engine font found in EFT
;   AX==-1  PFont re-realization failed, abort realization all together
;   else    handle to EFont to use.
;******************************************************************************

cProc	ScanEFT, <NEAR, PUBLIC>, <ds, si, di>
	parmW	hEFT
	parmD	lpTextXForm
	parmW	pEFTStuff

	localW	hEFont
	localW	nCount
	localW	nIndex
	localD	lpEFTEntry
cBegin
	cCall	GlobalLock, <hEFT>
	mov	ds, dx
	assumes ds, nothing
ifdef	DEBUG
	cCall	CheckEFT
endif
	mov	si, ax			;DS:SI-->EFT header
	mov	cx, [si].eftCount	;CX: # of entries in EFT
	jcxz	SEFTExit_10
	mov	nCount, cx
	add	si, eftEntries+eftIndex ;DS:SI-->font index of 1st EFT entry
	mov	bx, si			;save that offset in BX
	mov	di, pEFTStuff
	add	di, eftIndex		;want to compare starting at Index
	smov	es, ss			;ES:DI-->eft stuff to compare to
	mov	dx, di
	mov	ax, cx			;AX: outer loop count

SEFTSearchLoop:
	mov	cx, [si][-eftIndex].eftHandle
	neg	cx			;should the handle to the EFont
	cmc				;be 0, inc AX by one to skip over this
	adc	ax, 0			;entry
	jcxz	SEFTResume		;invalid entry.  Just update pointers
	mov	cx, ((size EFTEntry) - eftIndex) shr 1
repe	cmpsw
	jz	SEFTVerify

SEFTResume:
	lea	si, [bx][size EFTEntry] ;DS:SI-->next entry in EFT
	mov	bx, si
	mov	di, dx			;ES:DI-->beginning of stuff to compare
	dec	ax			;update loop count
	jnz	SEFTSearchLoop

SEFTExit_10:
	mov	hEFont, 0		;return handle of 0--entry not found
	jmp	SEFTUnlockEFT

SEFTVerify:				;ES:DI-->past EFTEntry
	mov	cl, byte ptr es:[di][-(size EFTEntry)].eftFlags[0]
	mov	ch, byte ptr [bx][-eftIndex].eftFlags[0]
	and	cx, (SYNTH_ITALIC shl 8) or SYNTH_ITALIC
	cmp	cl, ch			;check if relevant flags are identical
	jne	SEFTResume

	lea	si, [bx][-eftIndex]	;DS:SI-->base of this EFT entry
	mov	dx, nCount		;found font we wanted
	sub	dx, ax			;compute index into EFT for this font
	mov	nIndex, dx		;and save it locally

	mov	di, [si].eftUseCount	;DI: # of DCs font is curr. sel. into
	mov	ax, [si].eftHandle	;get handle to EFont
	mov	hEFont, ax		;save it locally
	mov	lpEFTEntry.sel, ds	;save far ptr to this EFT entry
	mov	lpEFTEntry.off, si	; in local stack frame
	cCall	GlobalLock, <ax>
	mov	ds, dx
	assumes ds, nothing
	mov	si, ax			;DS:SI-->EFont
	or	di, di			;is font in any DC right now?
	jnz	SEFTGetFontXForm	;yes, that means PFont exists
	cCall	GlobalFlags, <[si].erhPFont>
	test	ax, GMEM_DISCARDED	;is PFont still around?
	jz	SEFTPFontExists 	;yes!  Mark PFont as non-discardable

;If we get to this point then we need to create the PFont anew.  First we need
;to get some version specific info and then go ahead and create the PFont.

	cCall	GlobalFree, <[si].erhPFont>
	push	ds			;Pass EFont (1st argument in
	push	si			; CreatePFont())

	cCall	GetVersionStuff, <ds, si>
	cCall	CreatePFont, <lpTextXForm, dx, bx, si, ax, cx>
	or	ax, ax			;did allocation of PFont succeed?
	jnz	SEFTUnlockPFont 	;yes! Party out of here!

	lds	si, lpEFTEntry		;DS:SI-->EFT entry of interest
	assumes ds, nothing		;changed DS here
	cCall	GlobalUnlock, <hEFont>	;unlock EFont
ifdef	DEBUG
	cCall	RealGlobalFree, <hEFont>
else
	cCall	GlobalFree, <hEFont>	;delete EFont
endif
	mov	[si].eftHandle, 0	;mark entry as vacant
	mov	[si].eftIndex, -1
	dec	ds:[0].eftCount 	;decrement # of entries in EFT by one
	mov	hEFont, -1		;return -1 to indicate PFont failed
	jmps	SEFTUnlockEFT

SEFTPFontExists:
	mov	cx, GMEM_MODIFY or GMEM_MOVEABLE    ;make non-discardable
	cCall	GlobalReAlloc, <[si].erhPFont, 0, 0, cx>
	mov	[si].erhPFont, ax	;save handle to non-discardable object
	jmps	SEFTGetFontXForm

SEFTUnlockPFont:
	cCall	GlobalUnlock, <ax>	;unlock PFont
	jmps	SEFTUnlockEFont

SEFTGetFontXForm:
	les	di, lpTextXForm 	;DS:SI-->EFont, ES:DI-->lpTextXForm
	cCall	FillFontTransform
SEFTUnlockEFont:
	cCall	GlobalUnlock, <hEFont>	;unlock EFont
SEFTUnlockEFT:
ifdef	DEBUG
	push	ds
	mov	ds, hEFT
	cCall	CheckEFT
	pop	ds
endif
	cCall	GlobalUnlock, <hEFT>	;unlock EFT
	mov	ax, hEFont		;return handle to EFont in AX
	mov	dx, nIndex		;return corresponding index in EFT in DX

ifdef	IDEBUG				;PFont verification code goes here
	cld
	cmp	ax, -1
	je	SEFTExit
	or	ax, ax
	jz	SEFTExit
	push	dx
	push	ax
	cCall	GlobalLock, <hEFont>
	mov	ds, dx
	mov	si, ax			;DS:SI-->EFont
	cCall	GlobalLock, <[si].erhPFont>
	mov	es, dx
	mov	di, ax			;ES:DI-->PFont
	mov	bx, si
	mov	si, [si].erFace.lo	;DS:SI-->face name in EFont
	mov	di, es:[di].fhFace.lo	;ES:DI-->face name in PFont
	sub	ax, ax
	mov	cx, -1
repne	scasb				;find length of name in PFont
	not	cx			;CX: length of face name INCL NULL
	sub	di, cx			;restore ptr to start of name
repe	cmpsb
	jcxz	SEFTCheckLastByte

public	SEFTSeriousTrouble
SEFTSeriousTrouble:
	int	3			;something went VERY wrong!
	jmps	SEFTCleanup

SEFTCheckLastByte:
	cmp	[si][-1], al		;check that names are same length
	jne	SEFTSeriousTrouble

SEFTCleanup:
	cCall	GlobalUnlock, <[bx].erhPFont>
	cCall	GlobalUnlock, <hEFont>
	pop	ax
	pop	dx
SEFTExit:
endif
cEnd

cProc	CleanEFT, <FAR, PUBLIC>, <ds, si>
	parmW	hEFnt

	localW	hEFT
cBegin
	cCall	LockEFTFar		;DS:SI-->1st EFT entry
	assumes ds, nothing
ifdef	DEBUG
	cCall	CheckEFT
endif
	mov	hEFT, ax		;save handle to EFT locally
	mov	bx, hEFnt		;BX: handle; is in AX after call
	cCall	FindEFTIndexByHandleFar ;DS:SI-->EFT entry matching handle
	inc	ax			;was proper entry found?
	jz	CEFTExit		;NO!  Exit carefully

CEFTDeleteEntry:
	mov	[si].eftHandle, 0	;delete entry
	mov	[si].eftIndex, 0
	dec	ds:[0].eftCount 	;decrement # of fonts in table
CEFTExit:
ifdef	DEBUG
	cCall	CheckEFT
endif
	cCall	GlobalUnlock, <hEFT>
cEnd

cProc	CleanPFI, <FAR, PUBLIC>, <ds, si, di>
	parmW	hEFnt
	parmW	pPFI
cBegin
	assumes ds, Data		;need to address stuff in Data segment
	mov	ax, hEFnt		;AX: handle to font--delete entries w/
	mov	cx, Num_PF_Instances	;that handle.  CX: # of entries in PFI
	jcxz	CPFIExit		;sanity check
	mov	di, pPFI		;DS:DI-->PF Instance table
	smov	es, ds
	assumes es, Data
CPFILoop:
	cmp	ax, [di].PFont_Handle	;is this the EFont we want to delete?
	je	CPFICompactIt		;yes.  Go throw it out of PFI
	add	di, size PFInst 	;DS:DI-->next entry in PFI
	loop	CPFILoop		;check all entries in PFI
	jmps	CPFIExit

CPFICompactIt:
	dec	Num_PF_Instances	;update # of PFonts realized.
	dec	cx			;if this was the last font in the list
	jcxz	CPFIExit		; then there is nothing to do
	mov	ax, size PFinst
	mul	cx
	lea	si, [di][(size PFInst)] ;DS:SI-->next entry in PFInst
	mov	bx, di			;DS:BX-->next entry when we're done here
	mov	dx, cx			;save loop count in DX
	mov	cx, ax			;want to move words
	shr	cx, 1
rep	movsw
	jnc	@f
	movsb
@@:
	mov	di, bx			;DS:DI-->next entry in PFI to look at
	mov	cx, dx			;CX: updated loop count
	jmps	CPFILoop
CPFIExit:
cEnd

;**********************************Public*Routine******************************
;For a given EFont, this routine leaves the following font version specific
;info in those fine registers:
;
;On Exit:   ES:DI   EFont
;	    AX	    size of one Char-Offset entry in bytes
;	    BX	    last character in font
;	    CX	    PFont header size
;	    DX	    PFont version number
;	    SI	    first character in font
;
;This function also resets any flags in erFlags in the EFont which are
;all with respect to the PFont.  This routine is called in preparation to
;creating the PFont object.
;******************************************************************************

cProc	GetVersionStuff, <NEAR, PUBLIC>
	parmD	lpEFont
cBegin
	les	di, lpEFont		;ES:DI-->efont
	assumes es, nothing
	mov	ax, size NormalCharOffset
	mov	cx, fsCharOffset-EXTRA_HEADER_STUFF
	mov	dx, 0200h
	test	es:[di].erFlags, BIGFONT
	jz	@f
	mov	dx, 0300h		;it's a BigFont
	mov	ax, size BigCharOffset
	add	cx, EXTRA_HEADER_STUFF
@@:
	sub	bx, bx
	mov	bl, es:[di].erFirstChar
	mov	si, bx			;SI: wFirstChar
	mov	bl, es:[di].erLastChar	;BX: wLastChar
	and	es:[di].erFlags, not (CHAR_WIDTHS_LOADED or ABC_WIDTHS_LOADED)
cEnd					;clear all previously set flags

;*******************************Public*Routine*********************************
;This routine gets called when an engine font is re-used after it hadn't been
;selected into any DC and the corresponding PFont got discarded.  This
;routine just sets up all the parameters to call CreatePFont() which does the
;actual work.
;******************************************************************************

cProc	MakePFont, <FAR, PUBLIC>, <si, di>
	parmD	lpEFont
cBegin
	cCall	GetVersionStuff, <lpEFont>
	sub	di, di
	cCall	CreatePFont, <lpEFont,di,di,dx,bx,si,ax,cx>
cEnd


szCopyright	db  'MicroSoft (c) 1990 - This is an awesome engine font!', 0
CopyrightLen	equ $-szCopyright
pInitCacheSize	dw  20,20, 35,15, 60,10, 90,5, 150,3, -1,1

;******************************Public*Routine**********************************
;After generating an engine font object, this routine is used to generate and
;initialize the physical font object.
;This routine computes the amount of memory needed for the physical font.
;This size varies depending on the height of the font.
;
;On entry:  ES:     EFont segment
;On exit:   ES:     PFont segment, if successful
;	    AX:     handle to locked PFont object if successful, 0 else
;******************************************************************************

cProc	CreatePFont, <NEAR, PUBLIC>
	parmD	lpEFont
	parmD	lpFontTransform
	parmW	nVersion
	parmW	nLastChar
	parmW	nFirstChar
	parmW	wCharOffsetSize
	parmW	wHeaderSize

	localW	wWidthOffset
	localW	wACOffset
	localW	wFaceOffset
	localW	wTempOffset
	localW	wTempBufferSize
	localW	wBitsOffset
	localD	dwGlyphCacheInc
	localD	dwFontSize
cBegin
	mov	ax, nLastChar
	sub	ax, nFirstChar
	inc	ax			;# of characters in font
	mov	cx, ax			;need those in a moment
	inc	ax			;include room for NULL character
	mul	wCharOffsetSize 	;AX: size needed for char offset table
	add	ax, wHeaderSize
	mov	wWidthOffset, ax	;this is where the width table will go
	shl	cx, 1
	add	ax, cx			;add size of width array
	mov	wACOffset, ax		;where to put A and C spaces (2 bytes)
	add	ax, cx			;make room for AC space array
	mov	wFaceOffset, ax 	;needed when copying facename to PFont
	add	ax, LF_FACESIZE
	mov	wTempOffset, ax 	;needed for PFont as well
	mov	bx, ax			;BX: size of fnt hdr+char offset+name
	mov	di, lpEFont.off 	;ES:DI-->start of font header
	test	es:[di].erFlags, USE_OUTLINE_FORMAT
	jz	CPFBitmapFormat

;Glyphs are to be rendered in outline format.  That means a much smaller
;initial cache size than indicated by the point size and there is no need
;to stick the scratchpad into the fontfile itself.

;;;;;;; sub	wFaceOffset, cx 	;no A or C widths are needed to render
;;;;;;; sub	wTempOffset, cx 	;glyphs in outline format--no need to
;;;;;;; sub	bx, cx			;allocate room for AC table
	mov	wTempBufferSize, 0	;no scratch pad inside font
	mov	wBitsOffset, bx
	mov	ax, MIN_CACHE_SIZE	;DX:AX initial cache size and cache
	cwd				;increment
	jmps	CPFSaveCacheIncSize

CPFBitmapFormat:
	sub	ax, ax			;assume rotated font-->no tmp buffer
	test	es:[di].erFlags, ROTATED
	jnz	CPFNoTmpBuffer		;no need to compute temp buffer size
	mov	ax, es:[di].erMaxWidth	;add memory for scratch area where
;;;;;;;	add	ax, 1fh 		;glyph bmp will be loaded when fetching
	add	ax, 3fh 		; force scratch space on bitmap
	shiftr	ax, 3			;the "unsliced" bmp from the rasterizer
	and	al, 0fch		;need to DWORD align
	mul	es:[di].erPixHeight	;AX: size of scratch area in bytes
CPFNoTmpBuffer:
	mov	wTempBufferSize, ax	;need to store this in EFont struct
	add	bx, ax			;BX: fixed amount needed for font
	mov	wBitsOffset, bx 	;needs to be put into font header later
	mov	ax, es:[di].erAvgWidth	;need to compute the initial size of
	add	ax, 07h 		;the glyph bitmap cache.
	shiftr	ax, 3
	mul	es:[di].erPixHeight	;AX: avg. # of bytes per glyph
	mov	bx, nresOFFSET pInitCacheSize
	mov	cx, es:[di].erPoints	;now get the number of glyphs the
CPFFindInitSizeLoop:			;cache can intially hold depending on
	cmp	cx, cs:[bx]		;the point size of the font.
	jb	CPFGetInitSize
	add	bx, 4
	jmps	CPFFindInitSizeLoop

CPFGetInitSize:
	mov	cx, cs:[bx][2]		;CX: init # of glyphs for room in cache
	mov	bx, wBitsOffset 	;restore what was in BX
	mul	cx			;DX:AX # of bytes for glyph bmps
	jo	CPFSaveCacheIncSize	;more than 64k
	cmp	ax, MIN_CACHE_SIZE	;have at least min. cache size?
	jae	CPFSaveCacheIncSize	;yes
	mov	ax, MIN_CACHE_SIZE

CPFSaveCacheIncSize:
	mov	dwGlyphCacheInc.lo, ax	;this will be size of glyph cache
	mov	dwGlyphCacheInc.hi, dx	; increments
	add	ax, bx			;add on size of header and stuff
	adc	dx, 0
	jz	CPFSizeOkay		;<64k to allocate, size okay as is
	cmp	nVersion, 300h		;is device bigfont capable?
	jae	CPFSizeOkay		;yes, leave size as is
	mov	ax, 0ffffh		;no allocate 64k-1 bytes total
	sub	dx, dx
CPFSizeOkay:				;DX:AX total amount of mem to allocate
	push	GMEM_MOVEABLE or GMEM_ZEROINIT or GMEM_SHARE
	push	dx			;pass arguments to global alloc call
	push	ax			;flags+amount of memory required
	mov	dwFontSize.lo, ax	;this size needs to be placed into the
	mov	dwFontSize.hi, dx	; PFont structure a little later
	sub	ax, bx			;compute glyph bmp cache size only
	sbb	dx, 0			;DX:AX size of glyph cache
	mov	di, erCurrOffset
	xchg	ax, bx			;AX: header+stuff size, BX: lo word c.
	stosw				;save offset where to put 1st bmp
	sub	ax, ax			;hi word of start offset is zero
	stosw
	.errnz	erFreeSize-erCurrOffset-4
	mov	ax, bx			;DX:AX size of bmp cache
	stosw				;initial amount of free memory=total
	mov	ax, dx			;amount of cache memory
	stosw
	.errnz	erFacename-erFreeSize-4

	cCall	GlobalAlloc		;AX: handle to PFont structure
	or	ax, ax			;is it a valid handle?
	jnz	CPFPFontAllocOkay	;yes!
	sub	ax, ax
	jmp	CPFExit

CPFPFontAllocOkay:
	lds	si, lpEFont		;DS:SI-->engine realized font structure
	mov	[si].erhPFont, ax	;save handle to physical font
	mov	cx, wTempOffset 	;save offset to area where glyph bmp
	mov	[si].erTempOffset, cx	;is initially loaded by rasterizer
	mov	cx, wTempBuffersize	;save size of that buffer
	mov	[si].erTempBufferSize, cx
	mov	cx, wWidthOffset	;store offset to width table in EFont
	mov	[si].erWidthTable, cx
	mov	cx, wACOffset
	mov	[si].erACTable, cx
	mov	cx, ax			;CX: handle to PFont object
	mov	ax, dwFontSize.lo	;copy size of PFont into EFont for
	mov	[si].erSizePFont.lo, ax ;object management support
	mov	ax, dwFontSize.hi
	mov	[si].erSizePFont.hi, ax
	mov	ax, dwGlyphCacheInc.lo
	mov	[si].erBlockSizeInc.lo, ax
	mov	ax, dwGlyphCacheInc.hi
	mov	[si].erBlockSizeInc.hi, ax
	cmp	lpFontTransform.sel, 0	;is font transform given?
	je	@f			;no.  Don't fill it in then!
	les	di, lpFontTransform	;time to fill in FT structure
	cCall	FillFontTransform
@@:

;Now that we're done filling out the font tranform structure it's time to
;allocate the memory for the physical font and fill in all the header info.

	cCall	GlobalLock, <cx>	;DX:AX-->physical font
	mov	es, dx
	mov	di, ax			;ES:DI-->Physical font
	mov	bx, si			;BX: beginning of engine font structure
	mov	ax, nVersion		;now fill in the physical font struct.
	stosw
	.errnz	fsVersion
	mov	ax, dwFontSize.lo
	stosw
	mov	ax, dwFontSize.hi
	stosw
	.errnz	fsSize-fsVersion-2
	mov	cx, CopyrightLen
	mov	ax, nresOFFSET szCopyright
	xchg	si, ax
rep	movs	byte ptr es:[di], byte ptr cs:[si]
	xchg	si, ax
	add	di, fsType-fsCopyright-CopyrightLen
	.errnz	fsCopyright-fsSize-4
	.errnz	fsType-fsCopyright-60
	mov	cx, erDevice-erType
	.errnz	erType			;PFont struct is filled in up to
rep	movsb				; fsDevice (excl.)
	or	byte ptr es:[di][erPitchAndFamily-erDevice], 01h
	add	di, 4			;time to copy facename offset
	add	si, 4			;DS:SI-->facename offset in EFont
	.errnz	erFace-erDevice-4
	.errnz	fsFace-fsDevice-4
	lodsw				;AX: offset to facename
	mov	si, ax			;DS:SI-->facename string
	mov	ax, wFaceOffset
	stosw
	push	di
	mov	di, ax			;ES:DI--> where to put facename
CPFCopyFacenameLoop:
	lodsb
	stosb
	or	al, al
	jnz	CPFCopyFacenameLoop
	pop	di
	add	di, 6
	.errnz	fsBitsPointer-fsFace-4
	.errnz	fsBitsOffset-fsBitsPointer-4
	mov	ax, wBitsOffset
	stosw

	mov	dx, wTempOffset 	;sentinel points to scratch area
	mov	di, wWidthOffset	;initialize sentinel
	mov	ax, 8
	mov	es:[di],ax
	sub	di, wCharOffsetSize	;ES:DI-->sentinel in char-offset table
	stosw				;has width 8
	xchg	ax, dx			;DX=8
	stosw				;offset to space character
	mov	di, wHeaderSize 	;ES:DI-->1st entry in CharOffset table
	xchg	ax, dx			;duplicate sentinel entry (blank glyph)
	stosw				;for GDI so that there is always a
	xchg	ax, dx			;space like character (blank) in the
	stosw				;font.
	mov	di, wACOffset		;ES:DI-->AC width table
	mov	es:[di], 0800h		;set A=0 and C=8
	mov	ax, [bx].erhPFont	;AX: handle to locked PFont
CPFExit:
cEnd

sEnd	nres				;_FONTLOAD segment
end
