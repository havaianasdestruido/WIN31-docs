title	Font Engine Top Level Module--exported functions/entry points
if1
%out	Font Engine 2  Exported Functions/Entry Points
endif

;********************************Module*Header*********************************
;This file contains entry points to scalable font related APIs and DDIs.
;
;Created by Gunter Zieber [GunterZ] some time during the summer of 1990
;******************************************************************************

.xlist
include cmacros.inc
include gdimacro.inc
include gditype.inc			;RECT and PTTYPE definitions
include gdidc.inc
include gdiinfo.inc
include gdilfont.inc
include gdipfont.inc
include gdiefont.inc
include fontdefs.inc
include gdifeng.inc
include gdimem.inc
include gdibitm.inc
include gdiobj.inc
include gdixform.inc
include mapper.inc
.list

SLIME = 1	; This is to turn on/off the education of people who hook
		;  what they shouldn't!

sBegin	Data
globalW hCurrentDC,0			;place to get the DC handle we'll need
globalB mat2Xform, -1, %(size MAT2)
externD hFontContext			;in FONTENG1.ASM
ifndef	INTERNAL
externW hRasterizer
externD lpfnLoadFontFile		;those 10 variables have to be defined
externD lpfnUnloadFontFile		;in this order!
externD lpfnQueryFaces
externD lpfnOpenFontContext
externD lpfnSetFontContext
externD lpfnCloseFontContext
externD lpfnQueryFaceAttr
externD lpfnQueryCharAttr
externD lpfnQueryMetrics
externD lpfnConvertFile
endif
externW wRasterizerEnabled
externW hEngineHeap
externW pCharXlateTable
externW wFontIndex
externW wOrientation
externW wEnumType			;in ENUMFONT.ASM
externW nLanguageCode			;in FONTENG1.ASM
externW wFontResY			;in FONTENG4.ASM
externW wFontResX
externW wEm
externW TNR_atom
externW Arial_atom
externW Tms_Rmn_atom
externW TmsRmn_atom
externW Helv_atom
externW MS_Serif_atom
externW MS_Sans_Serif_atom

if SLIME
externW scratchsel
endif

sEnd	Data

ifdef	INTERNAL
externFP    FdLoadFontFile		;in case the rasterizer gets linked
externFP    FdUnloadFontFile		; into GDI, this are the functions
externFP    FdQueryFaces		; that need to be declared.
externFP    FdOpenFontContext
externFP    FdSetFontContext
externFP    FdCloseFontContext
externFP    FdQueryCharAttr
externFP    FdQueryMetrics
;;;;;;******** removed for static-link T2
;;;;;;******** externFP    FdConvertFile
else
externA NUM_ENTRY_POINTS
endif

externFP    GlobalAlloc 		;in KERNEL
externFP    GlobalFree			;in KERNEL
externFP    GlobalLock
externFP    GlobalUnlock
externFP    GlobalReAlloc
externFP    GlobalFlags
externFP    LoadLibrary
externFP    GetProcAddress
externFP    _lclose
externFP    _lcreat
externFP    _lopen
externFP    _llseek
externFP    _lwrite
ifdef	DEBUG
externFP    OutputDebugString
endif
if SLIME
externFP    PrestoChangoSelector
endif

externNP    EnumerateEngineFonts	;in FONTENG1.ASM
externNP    RealizeEngineFont
externNP    EngineCharWidth
externNP    SetFontContext
externFP    SetFontContextFar
externFP    MakePFont

externFP    CreateCompatibleDC
externFP    CreateCompatibleBitmap
externFP    DeleteObject
externFP    DeleteDC
externFP    DPtoLP
externFP    ExtTextOut
externFP    GetTextMetrics
externFP    PatBlt
externFP    SelectObject
externFP    SetBkMode
externFP    SetROP2
externFP    SetBkColor
externFP    SetTextColor
externNP    FontFit			;in FONTFIT.C
externNP    SetMapperWeights		;in MAPFONT.ASM
externFP    GDIFindAtom
externFP    GDIGetAtomName
externNP    EngineExtTextOutI		;in FONTENG1.ASM
externFP    EngineGetBasicExtentFar
externNP    DoPFontStuff		;in FONTENG3.ASM
externFP    DoPFontStuffFar
externFP    UnicodeToAnsi		;in XLATE.ASM
externFP    MulDiv			;in MULDIV.ASM
externFP    GetWindowsDirectory
externNP    GetSysDirString
externFP    Em2FontHeight		;in RASTERIZER
externFP    XTrans
externFP    YTrans
externNP    GetSubstituteNameAtom


ifdef       DEBUG
externFP    DebugFillBuffer
endif;      DEBUG

DEF_BRK_CHARACTER   equ 0201h		;default character in all TT fonts

createSeg _MISC, MiscSeg, byte, public, CODE
sBegin	MiscSeg
assumes cs, MiscSeg

R2_COPYPEN	=   13
BLACKNESS_LO	=   0042h
BLACKNESS_HI	=   0000h

ifdef	DEBUG
szNever     db	'This string should never appear!  Bug in EngineGetGlyphBmp',10,13,0
endif

cProc	EngineGetGlyphBmp, <FAR, PUBLIC,EXPORTED>, <si, di>
	parmW	hDC
	parmD	lpEFont
	parmW	nChar
	parmW	wQueryType
	parmD	lpBitmap
	parmD	dwSizeBmp
	parmD	lpBmpMetrics

	localV	pCharAttr, %(size CHARATTR)
	localW	nAscent
	localW	nStartX
	localW	nStartY
	localW	hBmp
	localW	hOldBmp
	localD	dwRetVal
	localW	nWidth
	localW	nHeight
	localW	nDestBytesScan
	localD	lpSrcBmp
	localD	lpSavePFont
	localW	nSavePFTIndex
	localW	<nSegmentIndex, nScanSegment, nScansLeft>
	localW	hFakeFont
	localW	<hFontXForm, pFontXForm>
	localB	bScanConvert
	localB	bSaveDCFlags2
cBegin
	assumes ds, Data		;on entry: DS: Data

; This API is valid for Truetype fonts only. Make sure that the TT rasterizer
; is still enabled (it gets disabled once we detect a GP fault in it). If we
; decide to fail the call, we must zero out the BITMAPMETRICS structure 
; before returning.

	test	[wRasterizerEnabled],RASTERIZER_ENABLED
	jz	EGBErrorExit_0		;TT disabled, fail the call.

	sub	ax, ax			;need to pad a few DWORDs with zeros
	mov	pCharAttr.caSize.lo, size CHARATTR
	mov	bScanConvert, al	;assume small glyph bmp or outline
	mov	pCharAttr.caSize.hi, ax
	mov	pCharAttr.iQuery.hi, ax
	mov	si, nChar		;translate character to get to unicode
	les	bx, lpEFont		;ES:BX-->engine realized device font
	mov	cx, es:[bx].erCharBias
	jcxz	EGBIsAnsi

	add	si, cx
	jmps	EGBHaveCharCode

EGBIsAnsi:
	shl	si, 1
	mov	si, [si].pCharXlateTable
EGBHaveCharCode:
	mov	pCharAttr.gi, si
	mov	ax, dwSizeBmp.lo	;copy buffer size
	mov	pCharAttr.dwBufferLen.lo, ax
	mov	ax, dwSizeBmp.hi
	mov	pCharAttr.dwBufferLen.hi, ax
	mov	ax, lpBitmap.off	;copy pointer to buffer
	mov	pCharAttr.lpBuffer.off, ax
	mov	ax, lpBitmap.sel
	mov	pCharAttr.lpBuffer.sel, ax
	mov	ax, wQueryType		;AX: either get bitmap or get outline
	cmp	ax, FD_QUERY_OUTLINE
	je	EGBRasterizeGlyph
	test	es:[bx].erFlags, USE_OUTLINE_FORMAT
	jnz	EGBOutlineStuff
EGBRasterizeGlyph_10:
	jmps	EGBRasterizeGlyph

EGBErrorExit_0:
	mov	ax, -1
	cwd				;return -1L error value
	jmps	EGBExitZeroMetrics	;set the BITMAPMETRICS to 0

EGBOutlineStuff:

;Bad news.  The glyph to rasterize is so big that it can only be rendered in
;outline format and GDI has to perform the scan conversion.  This is some
;work and it is quite slow.  However, it is transparent to the device.

	mov	dwRetVal.lo, -1 	;assume failure
	mov	dwRetVal.hi, -1
	mov	ax, es:[bx].erAscent	;need ascender later on
	mov	nAscent, ax		;save locally
	cCall	DoPFontStuffFar		;create PFont if it doesn't already exist
	or	ax, ax			;is it a good handle?
	jz	EGBErrorExit_0

	cCall	GlobalLock, <ax>	;need to lock PFont--is discardable
	mov	bScanConvert, 01h	;signal that GDI performs scan conversion
	sub	ax, ax			;now get ready to get the black box dim.

EGBRasterizeGlyph:
        or      ax, FD_QUERY_BITMAPMETRICS or FD_QUERY_LINEAR_THRESHOLD ;always want bmp metrics
	mov	pCharAttr.iQuery.lo, ax ;copy flags into header
	lea	ax, pCharAttr
	arg	<hFontContext,ss,ax,lpBmpMetrics>
ifndef	INTERNAL
	cCall	lpfnQueryCharAttr
else
	cCall	FdQueryCharAttr
endif
	cmp	bScanConvert, 0 	;was small bmp or outline requested?
	jne	EGBScanConvert		;no

; if the rasterizer has resturned an error, it is possible that it has gp
; faulted. For safety, we will fill the return the BITMAPMETRICS as 0s.

; was there really an error ?

	mov	bx, ax			;check return value
	and	bx, dx
	inc	bx   			;bx = 0 if DX:AX was - 1.
	jne	EGBExitRelay		;no. All's OK.

EGBExitZeroMetrics:

; we need tp patch up the lpBmpMetrics with all zeros.

	les	di,lpBmpMetrics		;es:bx -> metric buffer.
	xor	ax,ax			;need to fill in zeros.
	mov	cx,SIZE BITMAPMETRICS/2	;size of the structure
	cld
	rep	stosw			;stuff with zero.
	dec	ax			;set resturn code to -1, DX is -1 too
	.errnz  ((SIZE BITMAPMETRICS) AND 1)

EGBExitRelay:
	jmp	EGBExit 		;yes

EGBScanConvert:
	mov	bx, ax			;check return value
	and	bx, dx
	inc	bx
	jz	EGBCleanUp_300		;rasterizer error.  Clean up and exit
	mov	bx, hDC
	or	bx, bx			;do we have a DC?
	jz	EGBCleanUp_300		;no hDC--no can do.
	LMHtoP	bx			;lock object
	mov	ax, [bx].ilObjType	;check that it is really a DC
	and	ax, not OBJ_FLAGS	;mask off any flags
	cmp	ax, OBJ_DC		;only accept DC, IC, DISABLED_DC,
	jb	EGBCleanUp_300		;and METADC objects
	cmp	ax, OBJ_METADC
	ja	EGBCleanUp_300

;Now we have a PFont, an outline on poly-polygon format, and the dimensions of
;the glyph's black box.  That is all we need to perform the scan conversion
;in GDI.  Note: this is a terrible hack to work around some bad inadequateness
;in the rasterizer.  This is something that must be fixed in a later release!

	les	bx, lpBmpMetrics	;ES:BX-->metrics for glyph just loaded
	assumes es, nothing
	mov	cx, word ptr es:[bx].sizlExtent
	jcxz	EGBNullGlyph
	mov	nWidth, cx		;save width in pels locally
	mov	ax, es:[bx].pfxOrigin.pt_x.value
	mov	dx, es:[bx].pfxOrigin.pt_x.fract
	add	dx, HALF16DOT16
	adc	ax, 0			;AX: UL corner of black box wrt org in X
	neg	ax			;want to start drawing at (0,0) in bmp
	mov	nStartX, ax		;save starting point for X
	mov	ax, es:[bx].pfxOrigin.pt_y.value
	mov	dx, es:[bx].pfxOrigin.pt_y.fract
	add	dx, HALF16DOT16
	adc	ax, 0			;AX: UL corner of black box wrt org in Y
	sub	ax, nAscent		;AX: starting pos Y for drawing at (0,0)
	mov	nStartY, ax		;save locally
	add	cx, 01fh		;round up to DWORD boundary
	and	cl, 0e0h
	shr	cx, 3			;8 pels to a byte
	mov	nDestBytesScan, cx	;save # of bytes per scan line locally

	cmp	lpBitmap.sel, 0 	;only size requested?
	jnz	EGBFinishMetrics
	mov	ax, word ptr es:[bx].sizlExtent[4]
	mov	nHeight, ax		;AX: # of scans to convert
	jmp	EGBComputeSize

EGBNullGlyph:				;some exit vectors
	mov	dwRetVal.hi, cx
	mov	dwRetVal.lo, cx
EGBCleanUp_300: 			;error exit vector
	jmp	EGBCleanUp_30

EGBCleanUp_200:
	jmp	EGBCleanUp_20

EGBFinishMetrics:
	mov	ax, dwSizeBmp.lo
	mov	dx, dwSizeBmp.hi
	div	cx			;AX: # of scans dest buffer can hold
	sub	ax, word ptr es:[bx].sizlExtent[4]
	cwd				;compute min(# scans in dest buffer,
	and	ax, dx			; height of black box) in AX
	add	ax, word ptr es:[bx].sizlExtent[4]
	mov	nHeight, ax		;AX: # of scans to convert

	or	wRasterizerEnabled, NO_DC or NO_FONTCONTEXT
	mov	bx, hDC
	LMHtoP	si, bx			;DS:SI-->pDC
	mov	ax, [si].hPFontTrans
	mov	hFontXForm, ax
	mov	ax, [si].pPFontTrans
	mov	pFontXForm, ax
	mov	ax, [si].hPFont
	mov	hFakeFont, ax
	cCall	CreateCompatibleDC, <bx>
	or	ax, ax			;is it a good DC?
	jz	EGBCleanUp_300		;no
	mov	si, ax			;SI: handle to mem DC

	cCall	CreateCompatibleBitmap, <si, nWidth, nHeight>
	or	ax, ax			;is it a good handle?
	jz	EGBCleanUp_200		;no.
	mov	hBmp, ax		;save handle locally for Delete later on
	cCall	SelectObject, <si, ax>
	mov	hOldBmp, ax		;save handle to default bmp
	mov	ax, OPAQUE		;need to set bkMode to opaque
	cCall	SetbkMode, <si, ax>
	mov	ax, R2_COPYPEN		;AX=0dh==SRCCOPY
	cCall	SetROP2, <si, ax>	;want to copy bmp into dest buffer
	sub	ax, ax			;want white text on black background
	cCall	SetBkColor, <si, ax, ax>
	mov	ax, -1
	mov	dx, 0ffh
	cCall	SetTextColor, <si, dx, ax>
	sub	ax, ax
	mov	bx, BLACKNESS_LO
	mov	cx, BLACKNESS_HI
	cCall	PatBlt, <si, ax, ax, nWidth, nHeight, cx, bx>
	LMHtoP	di, si			;DS:DI-->memory DC
	mov	al, [di].DCFlags2
	mov	bSaveDCFlags2, al
	and	al, not dfFont		;not a device font any more
	or	al, deFont		;treat as engine font
	mov	[di].DCFlags2, al
	mov	ax, lpEFont.sel
	xchg	ax, [di].lpPFont.sel	;patch up DC such that the currently
	mov	lpSavePFont.sel, ax	;selected PFont is the device/engine
	mov	ax, lpEFont.off 	;font that was passed into this call
	xchg	ax, [di].lpPFont.off
	mov	lpSavePFont.off, ax
	mov	ax, ENGINE_FONT
	xchg	ax, [di].nPFTIndex
	mov	nSavePFTIndex, ax
	mov	ax, hFakeFont
	xchg	ax, [di].hPFont
	mov	hFakeFont, ax
	mov	ax, hFontXForm
	xchg	ax, [di].hPFontTrans
	mov	hFontXForm, ax
	mov	ax, pFontXForm
	xchg	ax, [di].pPFontTrans
	mov	pFontXForm, ax
	sub	ax, ax			;need a lot of zeros
	lea	bx, nChar		;SS:BX-->character
	mov	cx, 1			;count of 1
	cCall	ExtTextOut, <si,nStartX,nStartY,ax,ax,ax,ss,bx,cx,ax,ax>
	mov	ax, [di].lpPDevice.sel	;copy ptr to bmp containing glyph
	mov	lpSrcBmp.sel, ax	;image
	mov	ax, [di].lpPDevice.off
	mov	lpSrcBmp.off, ax
	lea	di, [di].hPFontTrans	;DS:DI-->lpPFont entry in DC
	smov	es, ds			;time to restore DC to the state we
	assumes es, Data		;found it in before we delete it.
	mov	ax, hFontXForm
	stosw
	.errnz	hPFont-hPFontTrans-2
	mov	ax, hFakeFont
	stosw
	.errnz	lpPDevice-hPFont-2
	add	di, pPFontTrans-lpPDevice
	mov	ax, pFontXForm
	stosw
	mov	ax, lpSavePFont.off	;This restore MUST be done or the
	stosw				;wrong objects get deleted when this
	mov	ax, lpSavePFont.sel	;DC is destroyed.
	stosw
	mov	ax, nSavePFTIndex
	stosw
	.errnz	lpPFont-pPFontTrans-2
	.errnz	nPFTIndex-lpPFont-4
	.errnz	Translate-nPFTIndex-2
	cCall	SelectObject, <si, hOldBmp>
	push	si			;save hMemDC
	push	ds			;save our Data selector
	lds	si, lpSrcBmp		;DS:SI-->SRC bmp header
	cmp	[si].bmType, 0		;is this really a bitmap?
	jne	EGBCleanup_10		;no.  nothing we can do
	cmp	word ptr [si].bmPlanes, 0101h
	jne	EGBCleanup_10		;is not in monochrome format
EGBComputeSize:
	mov	bx, nDestBytesScan	;BX: destination ptr increment
	mov	ax, nHeight		;compute the number of bytes to be
	mul	bx			;copied into dest buffer
	mov	dwRetVal.lo, ax 	;save until needed
	mov	dwRetVal.hi, dx
	cmp	lpBitmap.sel, 0
	jnz	EGBCopyBmp
	jmp	EGBCleanUp_30

EGBCleanup_10:
	jmps	EGBCleanup

EGBCopyBmp:
	mov	ax, -1			;assume small source bitmap
	mov	cx, [si].bmSegmentIndex ;these values are needed for huge
	jcxz	EGBHaveScanSegment
	mov	nSegmentIndex, cx	;only needed if huge bitmap
	mov	ax, [si].bmScanSegment
EGBHaveScanSegment:
	mov	nScanSegment, ax	;save -1 or actual # of scans/segment
	mov	nScansLeft, ax		;update this value in loop
	mov	ax, [si].bmWidthBytes	;AX: # of bytes per src scan line
	lds	si, [si].bmBits 	;DS:SI-->SRC bitmap
	les	di, lpBitmap		;ES:DI-->DST bitmap
	sub	bx, ax			;BX: dest scanline padding
	shr	ax, 1			;want to copy words

EGBCopyLoop:
	mov	cx, ax			;CX: # of bytes to transfer
rep	movsw				;DS:SI-->next src scanline
EGBCopyLoopLogic:
	dec	nHeight 		;loop logic
	jz	EGBCleanup
EGBCheckSrcBuffer:
	dec	nScansLeft		;one more source scan done
	jz	EGBUpdateSource 	;was the last one in this segment
EGBCheckDestBuffer:
	add	di, bx			;ES:DI-->next dst scanline
	jz	EGBUpdateDestPtr	;if DI==0 at this point
	mov	cx, di			;will dest buffer cross segment
	add	cx, nDestBytesScan	;boundary in next scan line?
	jz	EGBCopyLoop		;no
	jnc	EGBCopyLoop		;no

;This is the huge segment handling code.  Thanks to the brain-dead 8086
;architecture this code is triple the size than the actual copy loop.

	mov	cx, ax			;perform slow copy in this scan line
EGBSlowCopyLoop:
	movsw
	or	di, di
	jz	EGBNextDestSel_1
	loop	EGBSlowCopyLoop
EGBUpdatePtr:
	mov	dx, di			;check if seg boundary crossing in
	add	dx, bx			;padding
	jnc	EGBCopyLoopLogic
ifdef	DEBUG
	push	cs
	push	MiscSegOFFSET szNever
	cCall	OutputDebugString
endif
	cCall	UpdateDestPtr
	jmps	EGBCopyLoopLogic
					;DI!=0 at this point
EGBUpdateDestPtr:
	cCall	UpdateDestPtr
	jmps	EGBCopyLoop

EGBNextDestSel_1:
	cCall	UpdateDestPtr
	loop	EGBSlowCopyLoop
	jmps	EGBUpdatePtr

EGBUpdateSource:
	mov	cx, ds			;bump to next segment
	add	cx, nSegmentIndex
	mov	ds, cx
	mov	cx, nScanSegment	;update scan/segment counter
	mov	nScansLeft, cx
	sub	si, si
	jmps	EGBCheckDestBuffer	;back into loop

EGBCleanup:
	pop	ds
	assumes ds, Data
	pop	si			;SI: hMemDC
	cCall	DeleteObject, <hBmp>
EGBCleanUp_20:
	cCall	DeleteDC, <si>
	and	wRasterizerEnabled, not (NO_DC or NO_FONTCONTEXT)
EGBCleanUp_30:
	les	bx,lpEFont
	cCall	GlobalUnlock, <es:[bx].erhPFont>
	mov	ax, dwRetVal.lo 	;return to caller what we got back from
	mov	dx, dwRetVal.hi 	;rasterizer
EGBExit:
cEnd

cProc	UpdateDestPtr, <NEAR, PUBLIC>
cBegin					;use stack frame of caller above
	mov	dx, es
	add	dx, nSegmentIndex
	mov	es, dx
cEnd


ScalableFontInfo    struc
    sfiSize	    dw	0
    sfiFlags	    dw	0
    sfiLanguageID   dw	0
ScalableFontInfo    ends

TT_FONTS_PRESENT    equ 1

cProc	GetRasterizerCaps, <FAR, PUBLIC, EXPORTED>, <si, di>
	parmD	lpInfo
	parmW	nNumBytes
	localV	pLocInfo, %(size ScalableFontInfo)
cBegin
	assumes ds, Data
	cld				;take no chances with this flag
	sub	ax, ax			;in case we fail this call
	cmp	nNumBytes, ax
	jle	GRCExit 		;verify count
	mov	cx, [hEngineHeap]
	jcxz	GRCHaveFlags
	mov	si, [wRasterizerEnabled];accumulate flags in AX
	and	si, RASTERIZER_ENABLED	;set enabled bit
	.errnz	RASTERIZER_ENABLED-1
	shl	si, 1			;put it in the right place
        mov     es, cx
        sub     bx, bx                  ;ES:BX-->FE data base
	mov	ax, es:[bx].efhNumEntries
	neg	ax
	sbb	ax, ax
        and     ax, TT_FONTS_PRESENT
        or      ax, si
GRCHaveFlags:
	mov	pLocInfo.sfiSize, size ScalableFontInfo
	mov	pLocInfo.sfiFlags, ax
	mov	ax, [nLanguageCode]
	mov	pLocInfo.sfiLanguageID, ax
	lea	si, pLocInfo
	les	di, lpInfo
	mov	cx, nNumBytes		;copy # of bytes requested
rep	movs	byte ptr es:[di], byte ptr ss:[si]
GRCExit:
cEnd

cProc	ConvertOutlineFontFile, <FAR, PUBLIC,EXPORTED>
	parmD	lpSrc
	parmD	lpDstDir
	parmD	lpDstName
cBegin
	assumes ds, Data
ifndef	INTERNAL
	cCall	lpfnConvertFile, <lpSrc, lpDstDir, lpDstName>
else
;;;;;;;;;******* removed for static-link T2
;;;;;;;;;******* cCall	 FdConvertFile, <lpSrc, lpDstDir, lpDstName>
endif
cEnd

cProc	IGetFontData, <FAR, PUBLIC, LOADDS>
	parmW	hDC
	parmD	dwTable
	parmD	dwStart
	parmD	lpDataBuffer
	parmD	dwCount
cBegin
	assumes ds, Data
	Valid?	hDC, GOD_error_exit,OBJ_DC, OBJ_METADC ;want to RIP in case of bogus DC handle
	VNotifyPtr? bx,hDC

        xor     ax,ax                   ;assume error

; This API is valid for Truetype fonts only. Make sure that the TT rasterizer
; is still enabled (it gets disabled once we detect a GP fault in it).

	test	[wRasterizerEnabled],RASTERIZER_ENABLED
	jz	GOD_error_exit		;TT disabled, fail the call.

	test	[bx].DCFlags2, deFont	;make sure this is a TT font
	jz	GOD_error_exit 		;not a scalable font in DC: exit

	les	bx, [bx].lpPFont	;ES:BX-->EFont
	push	es:[bx].erhFontFile.hi	;now call the rasterizer
	push	es:[bx].erhFontFile.lo	;pass handle to font file
ifndef	INTERNAL
	cCall	lpfnQueryMetrics, <dwTable, dwStart, lpDataBuffer, dwCount>
else
	cCall	FdQueryMetrics, <dwTable, dwStart, lpDataBuffer, dwCount>
endif
GODExit:
cEnd

GOD_error_exit:
        dec     ax
        cwd
        jmp     GODExit

GLYPHDATAINFO	struc
    gdihPolyPolygonData     dw	0	;handle to buffer to fill
    gdidwSizeBuffer	    dd	0	;initial size of buffer
    gdimat2Xform	    db	size MAT2 dup(0)
GLYPHDATAINFO	ends

GET_BITMAP	equ 1
GET_RAW_OUTLINE equ 2
QUERY_MASK	equ 3
IS_UNICODE	equ 4
GLYPH_OPTIONS	equ 0

pSpaceMetrics	dw  0, 0, 0, 0, 8, 0
SIZESPACEMETRICS    equ $-offset pSpaceMetrics

;*****************************Public*Routine***********************************
;BOOL FAR PASCAL GetGlyphOutline()		 exported entry point.
;This function will return a set of PolyPolygon points for the requested
;character.  Note: the Y values for those points are transformed (Y'=Ascent-Y)
;such that the glyph will appear right side up in MM_TEXT mapping mode.  To
;be consistent with glyph placement rules that apply for ExtTextOut(), the
;character origin is the upper left hand corner of the character cell.	Y is
;measured downward and X is measured L to R.
;Return value:
;   DX:AX	number of bytes copied or size needed for buffer or -1L to
;		indicate an error
;******************************************************************************

cProc	IGetGlyphOutline, <FAR, PUBLIC,LOADDS>, <si, di>
	parmW	hDC
	parmW	nChar
	parmW	wFlags
	parmD	lpMetrics
	parmD	dwSizeBuffer
	parmD	lpPointsBuffer
	parmD	lpXForm

	localD	dwRetVal
	localW	pDC
	localW	nQuery
	localV	pCharAttr, %(size CHARATTR)
	localW	nLocalFlags
	localV	pBmpMetrics, %(size BITMAPMETRICS)
	localV	pContextInfo, %(size CONTEXTINFO)
	localD	lpLocEFont
	localV	pTempMat2, %(size MAT2)
	localD	lhFontContext
	localW	pFlags
ifndef	INTERNAL
	localD	lpfnFdQueryCharAttr
endif
	localW	hData
	localW	hPFnt
	localW	nAscent
	localD	dwCurrOffset
	localD	dwFreeSize
	localD	dwSizePFont
	localD	dwBlockSizeInc
	localD	lpData
cBegin
	assumes ds, Data
	Valid?	hDC, GGOExit, OBJ_DC, OBJ_METADC ;want to RIP in case of bogus DC handle
	VNotifyPtr? bx,hDC

	cld				;take no chances
	mov	ax, hFontContext.lo	;copy handle to font context to
	mov	lhFontContext.lo, ax	;local variable frame
	mov	ax, hFontContext.hi
	mov	lhFontContext.hi, ax
	mov	nLocalFlags, 0
	mov	bx, hDC
	LMHtoP	bx			;DS:BX-->DC
	mov	dwRetVal.lo, -1 	;initialize return value in case we fail
	mov	dwRetVal.hi, -1
	test	[bx].DCFlags2, dfFont or deFont
	jz	GGOExit_10
	mov	es, [bx].lpPFont.sel
	mov	di, [bx].lpPFont.off	;ES:DI-->EFont structure
	assumes es, nothing
	test	[bx].DCFlags2, deFont	;is an engine font selected now?
	jnz	GGOIsEngineFont 	;yes.  Do our thing
	mov	ax, es:[di].erType	;font?
	and	al, PF_TYPE_MASK
	cmp	al, PF_ENGINE_TYPE
	je	GGOIsEngineFont 	;yes

GGOExit_10:				;exit vector
	jmp	GGOExit

GGOSpecialSpace:			;special space has no glyph image
	les	di, lpMetrics		;ES:DI-->metrics to return
	mov	si, MiscSegOFFSET pSpaceMetrics
	mov	cx, SIZESPACEMETRICS shr 1
rep	movs	word ptr es:[di], word ptr cs:[si]
	sub	ax, ax			;return 0L (no glyph image)
	cwd
	jmp	GGODone 		;and exit

GGOResetQuery:
	mov	wFlags, 0		;0 is default for invalid queries

GGOIsEngineFont:
	mov	pDC, bx 		;save offset to DC
	mov	ax, wFlags		;0--metrics only, 1--bitmap, 2--outline
	test	ax, (not GLYPH_OPTIONS) and (not QUERY_MASK)
	jnz	GGOResetQuery
	and	ax, QUERY_MASK
	cmp	al, QUERY_MASK
	jae	GGOResetQuery
	mov	nQuery, ax
	.errnz	FD_QUERY_CHARIMAGE - GET_BITMAP
	.errnz	FD_QUERY_OUTLINE   - GET_RAW_OUTLINE

	mov	bx, nChar		;BX: character
	cmp	es:[di].erFirstChar, bl ;is it the special space character?
	je	GGOSpecialSpace 	;yes

ifndef	INTERNAL
	mov	ax, lpfnQueryCharAttr.off
	mov	lpfnFdQueryCharAttr.off, ax ;copy ptr to rasterizer entry point
	mov	ax, lpfnQueryCharAttr.sel
	mov	lpfnFdQueryCharAttr.sel, ax
endif

;Get EFont structure and perform ANSI to UNICODE conversion, if necessary.

	mov	lpLocEFont.sel, es	;copy ptr to EFont into local stack
	mov	lpLocEFont.off, di	; frame
	test	es:[di].erFlags, TT_GEN_ERROR
	jnz	GGOExit_10		;bad font--rasterizer is screwed up

;We start out by checking if the current font transform still applies.	If it
;isn't up to date it will be set.

	mov	si, di			;ES:SI-->EFont
	mov	ax, es:[si].erVertRes	;load key parameters for EFont ID into
	mov	bx, es:[si].erHorizRes	;registers
	mov	dx, es:[si].erHeightEM
	push	es:[si].erEFontIndex
	les	di, lpXForm		;ES:DI-->callers 2x2 transform
	mov	si, DataOFFSET mat2Xform    ;DS:SI-->saved 2x2 transfrom
	mov	cx, (size MAT2) shr 1	;CX: # of words in transform structure
repe	cmpsw
	pop	cx			;CX: index into efb
	jnz	GGOSetTransform

	cmp	ax, wFontResY		;EFont is uniquely identified by
	jne	GGOSetTransform 	;rasterization in X and Y, Em size
	cmp	bx, wFontResX		;in device units, and its index in
	jne	GGOSetTransform 	;the scalable font data base.
	cmp	dx, wEm
	jne	GGOSetTransform
	cmp	cx, wFontIndex
	jne	GGOSetTransform

	mov	nLocalFlags, 1		;caller's Xform and font haven't changed
	cmp	wOrientation, -1	;transform still valid?
	jne	GGOSetTransform 	;no.  Need to recompute font transform
	jmp	GGOSetAttributes

GGOSetTransform:
	mov	wFontResY, ax		;update values in cache
	mov	wFontResX, bx
	mov	wEm, dx
	smov	es, ds
	assumes es, Data
	lds	si, lpXForm		;DS:SI-->callers 2x2 transform
	mov	di, DataOFFSET mat2Xform    ;ES:DI-->where to save 2x2 transform
	mov	cx, (size MAT2) shr 1	;CX: # of words in transform structure
rep	movsw				;copy Xform to GDI's save area
	smov	ds, es
	assumes ds, Data
        les     di, lpLocEFont          ;ES:DI-->EFont structure

	push	es			;save selector to EFont
	mov	ax, es:[di].erEFontIndex
	cmp	ax, [wFontIndex]	;is the currently set font context
	je	GGOSetFC		; the correct one for this font?

	mov	[wFontIndex], ax
	push	es:[di].erhFontFile.hi	;pass arguments to FdOpenFontContext
	push	es:[di].erhFontFile.lo
	push	0			;font index in file (must be zero)
	push	0
ifndef	INTERNAL
	cCall	lpfnCloseFontContext, <hFontContext>
	cCall	lpfnOpenFontContext
else
	cCall	FdCloseFontContext, <hFontContext>
	cCall	FdOpenFontContext
endif
	mov	hFontContext.hi, dx
	mov	hFontContext.lo, ax
	mov	bx, sp
	mov	es, ss:[bx]		;restore selector of EFont
GGOSetFC:
	mov	ax, hFontContext.lo	;copy handle to font context to
	mov	lhFontContext.lo, ax	;local variable frame
	mov	ax, hFontContext.hi
	mov	lhFontContext.hi, ax
	mov	[wOrientation], -1	;this is a new font context

	mov	ax, es:[di].erSpotSizeX.lo	;set spot size
	mov	bx, es:[di].erSpotSizeX.hi
	mov	cx, es:[di].erSpotSizeY.lo
	mov	dx, es:[di].erSpotSizeY.hi
	mov	pContextInfo.pfxSpot.pt_x.value, bx
	mov	pContextInfo.pfxSpot.pt_x.fract, ax
	mov	pContextInfo.pfxSpot.pt_y.value, dx
	mov	pContextInfo.pfxSpot.pt_y.fract, cx

	mov	pContextInfo.cb.lo, size CONTEXTINFO
	sub	ax, ax
	mov	pContextInfo.cb.hi, ax
	mov	pTempMat2.eM12.fract, ax    ;set initial 2x2 transform
	mov	pTempMat2.eM21.fract, ax
	mov	pTempMat2.eM11.fract, ax
	mov	pTempMat2.eM22.fract, ax
	mov	pTempMat2.eM21.value, ax
	mov	pTempMat2.eM12.value, ax
	mov	ax, es:[di].erHeightEM
	mov	pTempMat2.eM11.value, ax
	mov	pTempMat2.eM22.value, ax

	cmp	es:[di].erScaleX, UNITY
	je	SFCScalingApplied

	mov	ax, es:[di].erScaleX
	imul	pTempMat2.eM11.value
	mov	byte ptr pTempMat2.eM11.value[0], ah
	mov	byte ptr pTempMat2.eM11.value[1], dl
	cmp	pTempMat2.eM12.value, 0
	je	SFCScalingApplied
	mov	ax, es:[di].erScaleX
	imul	pTempMat2.eM12.value
	mov	byte ptr pTempMat2.eM12.value[0], ah
	mov	byte ptr pTempMat2.eM12.value[1], dl
SFCScalingApplied:
	mov	si, es:[di].erHorizRes	;SI: dpi in X
	cmp	si, es:[di].erVertRes	;need to munge Xform?
	je	GGOHaveTransform	;no. 1 to 1 aspect ratio device

	mov	ax, pTempMat2.eM11.value
	imul	si
	mov	bx, es:[di].erVertRes
	mov	cx, bx
	shr	cx, 1			;for rounding
	add	ax, cx
	idiv	bx
	mov	pTempMat2.eM11.value, ax
	mov	ax, pTempMat2.eM12.value
	or	ax, ax
	jz	GGOHaveTransform
	imul	si
	add	ax, cx
	idiv	bx
	mov	pTempMat2.eM12.value, ax

GGOHaveTransform:
	les	si, lpXForm		;ES:SI-->caller's 2x2 transform
	lea	di, pTempMat2.eM11
	cCall	ComputeMat2Element
	mov	pContextInfo.matXform.eM11.fract, bx
	mov	pContextInfo.matXform.eM11.value, cx
	lea	di, pTempMat2.eM12
	cCall	ComputeMat2Element
	mov	pContextInfo.matXform.eM12.fract, bx
	mov	pContextInfo.matXform.eM12.value, cx
	add	si, (eM21-eM11)
	lea	di, pTempMat2.eM11
	cCall	ComputeMat2Element
	mov	pContextInfo.matXform.eM21.fract, bx
	mov	pContextInfo.matXform.eM21.value, cx
	lea	di, pTempMat2.eM12
	cCall	ComputeMat2Element
	mov	pContextInfo.matXform.eM22.fract, bx
	mov	pContextInfo.matXform.eM22.value, cx
GGOSetFontXForm:
	lea	ax, pContextInfo	;SS:AX-->context info structure
ifndef	INTERNAL
	cCall	lpfnSetFontContext, <hFontContext, ss, ax>
else
	cCall	FdSetFontContext, <hFontContext, ss, ax>
endif
	add	sp, 2			;remove selector to EFont from stack
	and	ax, dx			;make sure the rasterizer didn't
	inc	ax			;screw up on us
	jz	GGOExit 		;rasterizer screwed up.  Exit

GGOSetAttributes:
	lea	si, pBmpMetrics 	;SS:SI-->glyph metrics
	arg	<hDC, lpLocEFont, nChar, nQuery, lpPointsBuffer, dwSizeBuffer>
	cCall	EngineGetGlyphBmp, <ss, si>
	xchg	ax, bx
	les	di, lpMetrics
	movs	word ptr es:[di], word ptr ss:[si]
	inc	si
	inc	si
	movs	word ptr es:[di], word ptr ss:[si]
	inc	si
	inc	si
	mov	cx, 4
GGORoundingLoop:
	lods	word ptr ss:[si]
	.errnz	fract
	add	ax, HALF16DOT16
	lods	word ptr ss:[si]
	.errnz	value-fract-2
	adc	ax, 0
	stosw
	loop	GGORoundingLoop
	xchg	ax, bx
	jmps	GGODone 		;DX:AX has return value

GGOExit:
	mov	ax, dwRetVal.lo
	mov	dx, dwRetVal.hi 	;DX:AX: return value
GGODone:
cEnd

if 0
cProc	TransformPoints, <NEAR, PUBLIC>, <ds>
	parmD	lpPoints
	parmW	nPoints
	parmW	hDC

	localD	ptOrg
cBegin
	mov	word ptr ptOrg[0], 0
	mov	word ptr ptOrg[2], 0
	lea	bx, ptOrg		;SS:BX-->how (0,0) will transform
	mov	ax, 1
	cCall	DPtoLP, <hDC, ss, bx, ax>
	cCall	DPtoLP, <hDC, lpPoints, nPoints>
	les	si, lpPoints		;ES:SI-->transformed points
	mov	di, si			;ES:DI-->Xformed PolyPolygon data
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	mov	bx, hDC
	LMHtoP	bx			;DS:BX-->DC
	mov	ax, [bx].WindowExtY
	xor	ax, [bx].ViewportExtY
	cwd				;DX==-1 if sign of Y flipped
	mov	cx, nPoints		;CX: loop counter
	mov	bx, word ptr ptOrg[0]	;BX: X component to offset of origin

TPOriginFixLoop:
	lods	word ptr es:[si]
	sub	ax, bx
	stosw
	lods	word ptr es:[si]
	sub	ax, word ptr ptOrg[2]	;offset by Y component to offset of origin
	xor	ax, dx
	sub	ax, dx			;flip sign in Y if necessay
	stosw
	loop	TPOriginFixLoop
cEnd
endif

cProc	ComputeMat2Element, <NEAR, PUBLIC>
	localD	dwTmp
cBegin
	mov	dx, es:[si].eM11.value
	mov	ax, es:[si].eM11.fract
	mov	cx, ss:[di].eM11.value
	mov	bx, ss:[di].eM11.fract
	cCall	GDIidmul
	mov	dwTmp.hi, cx
	mov	dwTmp.lo, bx
	mov	dx, es:[si].eM12.value
	mov	ax, es:[si].eM12.fract
	mov	cx, ss:[di].eM21.value
	mov	bx, ss:[di].eM21.fract
	cCall	GDIidmul
	add	bx, dwTmp.lo
	adc	cx, dwTmp.hi
cEnd

UQUAD	struc
uq0     dw      ?
uq1     dw      ?
uq2     dw      ?
uq3     dw      ?
UQUAD	ends

;---------------------------Public-Routine------------------------------;
; GDIidmul
;
; This is an extended precision multiply routine, intended to emulate
; 80386 imul instruction.
;
; Entry:
;       DX:AX = LONG
;       CX:BX = LONG
; Returns:
;       DX:CX:BX:AX = QUAD product
; Registers Destroyed:
;       none
; History:
;  Tue 26-Jan-1988 23:47:02  -by-  Charles Whitmer [chuckwh]
; Wrote it.
;-----------------------------------------------------------------------;
        assumes ds,nothing
        assumes es,nothing

cProc   GDIidmul,<PUBLIC,NEAR>,<si,di>
        localQ  qTemp
cBegin

; put one argument in safe registers

        mov     si,dx
        mov     di,ax

; do the low order unsigned product

        mul     bx
        mov     qTemp.uq0,ax
        mov     qTemp.uq1,dx

; do the high order signed product

        mov     ax,si
        imul    cx
        mov     qTemp.uq2,ax
        mov     qTemp.uq3,dx

; do a mixed product

        mov     ax,si
        cwd
        and     dx,bx
        sub     qTemp.uq2,dx            ; adjust for sign bit
        sbb     qTemp.uq3,0
        mul     bx
        add     qTemp.uq1,ax
        adc     qTemp.uq2,dx
        adc     qTemp.uq3,0

; do the other mixed product

        mov     ax,cx
        cwd
	and	dx,di
        sub     qTemp.uq2,dx
        sbb     qTemp.uq3,0
        mul     di

; pick up the answer

        mov     bx,ax
        mov     cx,dx
        xor     dx,dx

        mov     ax,qTemp.uq0
        add     bx,qTemp.uq1
        adc     cx,qTemp.uq2
        adc     dx,qTemp.uq3
cEnd

cProc	GetIFIString, <NEAR, PUBLIC>
	parmW	pString
	parmD	lHff
cBegin
	assumes ds, Data
;	 mov	 cx, 2 * LF_FACESIZE
;	 sub	 ax, cx 		 ;want min AX, CX in AX
;	 cwd
;	 and	 ax, dx
;	 add	 ax, cx 		 ;AX: # of bytes to fetch
ifndef	INTERNAL
	cCall	lpfnQueryFaces, <lHff,di,pString,ss,bx,di,ax,di,si,di,di>
else
	cCall	FdQueryFaces, <lHff,di,pString,ss,bx,di,ax,di,si,di,di>
endif
	and	ax, dx
	inc	ax
cEnd

;********************************Public*Routine********************************
;This function is used to create a font directory for a given engine font file
;in it's native format.  This font directory can be used to create .FON like
;DLLs.
;Returns:   DX:AX   # of bytes copied into lpFontDir buffer or -1L in case of
;		    some error.
;
; GDI uses the Serif Style value in the Panose record of the OS/2 table to
; drive the Font Family for Windows. This is based on a simple table look
; up and the current mapping is as follows:
;
; Serif Style				   Font Family
; ----------------------------------------------------------------
; 0 (Any)				     FF_DONTCARE
; 1 (No Fit)				     FF_DONTCARE
; 2 (Cove)				     FF_ROMAN
; 3 (Obtuse Cove)			     FF_ROMAN
; 4 (Square Cove)			     FF_ROMAN
; 5 (Obtuse Square Cove)		     FF_ROMAN
; 6 (Square)				     FF_ROMAN
; 7 (Thin)				     FF_ROMAN
; 8 (Bone)				     FF_ROMAN
; 9 (Exaggerated)			     FF_ROMAN
;10 (Triangle)				     FF_ROMAN
;11 (Normal Sans)			     FF_SWISS
;12 (Obtuse Sans)			     FF_SWISS
;13 (Perp Sans) 			     FF_SWISS
;14 (Flared)				     FF_SWISS
;15 (Rounded)				     FF_SWISS
;
;******************************************************************************

ifndef	INTERNAL
szRasterizer	db  'T2.DLL', 0
endif

pPansoseSerifXlate	db  2 dup(FF_DONTCARE)
			db  9 dup(FF_ROMAN)
			db  5 dup(FF_SWISS)
pHeaderStuff	dw  1, 0, 200h, ((size FFH)+4+LF_FACESIZE), 0
szCopyRight	db  'Windows! Windows! Windows!', 0
		dw  WIN_VERSION, GDI_VERSION	;version stamps
COPYRIGHTLEN	equ $-szCopyRight
HEADERSTUFFLEN	equ $-pHeaderStuff
pPM2WinWeight	dw 0, 100, 200, 300, 350, 400, 600, 700, 800, 900
MAXPMWEIGHT equ ($ - pPM2WinWeight)/2 - 1

cProc	EngineMakeFontDir, <FAR, PUBLIC,EXPORTED>, <si, di>
	parmW	fEmbed
	parmD	lpFontDir
	parmD	lpCurrentPath

	localW	nNamesLength
	localW	iLoop
	localW	wNull
	localW	wCharBias
	localW	pFntCharSet
	localD	lhFontFile
	localV	pIfiMetrics, %(size IFIMETRICS)
	localV	pNames, %(2*2*LF_FACESIZE + 2*LF_TT_FACESIZE) ;unicode!
cBegin
	assumes ds, Data
	test	[wRasterizerEnabled], RASTERIZER_ENABLED ;use FE?
ifndef	INTERNAL
	je	MFDErrorExit1		;no.  Cannot load TT fonts.
	cmp	[hRasterizer], 0	;FE already installed?
	jnz	MFDHaveFE		;yes.  have FE

	mov	ax, MiscSegOFFSET szRasterizer
	cCall	LoadLibrary, <cs, ax>
	cmp	ax, 32
	jb	MFDErrorExit1		;cannot load rasterizer

	mov	[hRasterizer], ax	;save module handle to rasterizer
	mov	wNull, 0		;need a word of zero
	mov	iLoop, NUM_ENTRY_POINTS ;need to addresses for 10 entry points
	mov	di, DataOFFSET lpfnLoadFontFile
	mov	si, 100 		;ordinal of 1st entry point
MFDGetEntryPointsLoop:
	cCall	GetProcAddress, <hRasterizer, wNull, si>
	mov	[di], ax		;save offset to entry point
	mov	[di][2], dx		;save selector to entry point
	inc	si			;get ready for next entry point
	add	di, 4
	dec	iLoop
	jnz	MFDGetEntryPointsLoop
	jmps	MFDHaveFE
else
	jnz	MFDHaveFE		; all set to go
	errn$	MFDErrorExit1		; not all set to go
endif

MFDErrorExit1:
	mov	ax, -1			;no FE
	cwd				;return -1L error value
	jmp	MFDExit

MFDErrorExit2:
;	 DebugErr DBF_ERROR, "TTF name strings bad."
	mov	si, -1			;this will be transformed into -1L
	jmp	MFDUnloadEFont		; in DX:AX before we return to caller

MFDHaveFE:
	assumes ds, Data
	push	lpCurrentPath.sel
	push	lpCurrentPath.off
	push	0			;DWORD padding
	push	[nLanguageCode] 	;language code
ifndef	INTERNAL
	cCall	lpfnLoadFontFile
else
	cCall	FdLoadFontFile
endif
	mov	bx, ax			;if return value==-1L then this is not
	and	bx, dx			;a T2 font file.
	inc	bx
	jz	MFDErrorExit1

	mov	lhFontFile.hi, dx	;save handle to font file locally
	mov	lhFontFile.lo, ax
	lea	bx, pIfiMetrics 	;SS:BX-->where to put engine font metr.
	mov	cx, size IFIMETRICS	;CX: # of bytes to return in IFIMETRICS
	sub	di, di			;DI: zero, also start index
	mov	si, 1			;SI: one, # of fonts to get metrics for
ifndef	INTERNAL
	cCall	lpfnQueryFaces, <dx, ax, di, di, ss, bx, di, cx, di, si, di, di>
else
	cCall	FdQueryFaces, <dx, ax, di, di, ss, bx, di, cx, di, si, di, di>
endif
	and	ax, dx			;check if return value was -1L (error)
	inc	ax
MFDErrorExit20:
	jz	MFDErrorExit2

	mov	ax, pIfiMetrics.ifmsFamilynameLength
	cmp	ax, 2*LF_FACESIZE
	ja	MFDErrorExit2
	lea	bx, pNames		;SS:BX-->where to put family name
	push	pIfiMetrics.ifmpFamilyname
	cCall	GetIFIString, <lhFontFile>
	jz	MFDErrorExit2

	mov	ax, pIfiMetrics.ifmsFacenameLength
	cmp	ax, 2*LF_TT_FACESIZE
@@:	ja	MFDErrorExit2
	lea	bx, pNames[2*LF_FACESIZE] ;SS:BX-->where to put face name
	push	pIfiMetrics.ifmpFacename
	cCall	GetIFIString, <lhFontFile>
	jz	MFDErrorExit2

	mov	ax, pIfiMetrics.ifmsStyleNameLength
	cmp	ax, 2*LF_FACESIZE
	ja	@B
	lea	bx, pNames[2*LF_FACESIZE + 2*LF_TT_FACESIZE] ;SS:BX-->where to put style name string
	push	pIfiMetrics.ifmpStyleName
	cCall	GetIFIString, <lhFontFile>
	jz	MFDErrorExit20

	les	di, lpFontDir		;ES:DI-->where to put font dir info
	mov	si, MiscSegOFFSET pHeaderStuff
	mov	cx, HEADERSTUFFLEN/2
rep	movs	word ptr es:[di], word ptr cs:[si]
if	(HEADERSTUFFLEN and 1)
	movs	byte ptr es:[di], byte ptr cs:[si]
endif
	add	di, 60-COPYRIGHTLEN	;ES:DI-->dfType
	mov	al, PF_ENGINE_TYPE	;time to fill device header
	cmp	fEmbed, 0		;did the app want R/O encapsulation
	jz	@F
	or	al, PF_ENCAPSULATED
@@:	mov	ah, byte ptr pIfiMetrics.ifmfsSelection
	stosw
	.errnz	efbType

	mov	ax, pIfiMetrics.ifmsEmSquare
	stosw
	mov	dx, ax			;need this in a little while
	.errnz	efbSizeEM-efbType-2	;verify assumptions
	mov	ax, 72			;assume 72 dpi device
	stosw				;use vert and horiz res for hFF
	stosw
	.errnz	efbHff-efbSizeEM-2
	mov	ax, pIfiMetrics.ifmsYMax
	stosw
	.errnz	efbAscent-efbHff-4
	sub	ax, pIfiMetrics.ifmsYMin
	mov	cx, ax			;CX: cell height[N]
	sub	ax, dx
	stosw				;store internal leading
	.errnz	efbInternalLeading-efbAscent-2
	mov	ax, pIfiMetrics.ifmsMacLineGap
	add	ax, pIfiMetrics.ifmsMacAscender
	sub	ax, pIfiMetrics.ifmsMacDescender
	sub	ax, cx
	cwd				;force external leading to be non-
	not	dx			;negative.
	and	ax, dx
	stosw				;store external leading
	.errnz	efbExternalLeading-efbInternalLeading-2

	mov	dx, pIfiMetrics.ifmfsSelection
	shr	dx, 1			;parse info about italic, underline,
	sbb	al, al			;and strike out in fsSelection and
	.errnz	IFIMETRICS_ITALIC-0001h ;store result in local data base.
	shr	dx, 1
	sbb	ah, ah
	.errnz	IFIMETRICS_UNDERSCORE-0002h
	stosw				;store flag
	.errnz	efbItalic-efbExternalLeading-2
	.errnz	efbUnderline-efbItalic-1
	shiftr	dx, 3
	.errnz	(IFIMETRICS_OVERSTRUCK shr 4)-1
	sbb	al, al
	stosb				;store flag
	.errnz	efbStrikeOut-efbUnderline-1

	mov	bx, pIfiMetrics.ifmusWeightClass

; Because winword shipped early TT fonts, - only index usWeightClass
; if between 0 and 9.  If above 9 then treat as a normal Windows lfWeight.

	cmp	bx,MAXPMWEIGHT
	ja	@f			;jmp if weight is ok as is
	shl	bx, 1			;make it an offset into table of WORDs
	mov	bx, cs:[bx].pPM2WinWeight
@@:	xchg	ax, bx
	stosw				;store font weight
	.errnz	efbWeight-efbStrikeOut-1
	mov	al, SYMBOL_CHARSET	;assume this font is an SYMBOL char set
	cmp	pIfiMetrics.ifmPanose.bFamilyKind, PANOSE_FK_PICTORIAL
	jz	@F			;set it if it does
	mov	al, ANSI_CHARSET	;this font has an ANSI char set
@@:	mov	pFntCharSet, di 	;save offset to char set entry
	stosb
	.errnz	efbCharSet-efbWeight-2
	sub	ax, ax
	stosw
	.errnz	efbPixWidth-efbCharSet-1
	xchg	ax, cx			;AX: notional cell height
	stosw				;save font height in pels
	.errnz	efbPixHeight-efbPixWidth-2

; record family type

	mov	ah, pIfiMetrics.ifmPanose.bFamilyKind
	or	ah,ah
	jz	@F
	.errnz	0 - PANOSE_FK_ANY
	dec	ah
	jz	@F
	.errnz	1 - PANOSE_FK_NOFIT
	dec	ah
	jz	@F
	.errnz	2 - PANOSE_FK_TEXT
	mov	al, FF_SCRIPT
	dec	ah
	jz	MFDSetFamily
	.errnz	3 - PANOSE_FK_SCRIPT
	mov	al, FF_DECORATIVE
	dec	ah
	jz	MFDSetFamily
	.errnz	4 - PANOSE_FK_DECORATIVE
	.errnz	5 - PANOSE_FK_PICTORIAL
@@:
	mov	al, FF_MODERN
	cmp	pIfiMetrics.ifmPanose.bProportion, PANOSE_FIXED_PITCH
	jz	MFDSetFamily
	mov	al, pIfiMetrics.ifmPanose.bSerifStyle
	sub	ah, ah
	mov	si, ax
	add	si, MiscSegOFFSET pPansoseSerifXlate
	mov	al, cs:[si]		;get serif style
MFDSetFamily:
	cmp	pIfiMetrics.ifmPanose.bProportion, PANOSE_FIXED_PITCH
	je	@f
;	 test	 pIfiMetrics.fsType, IFIMETRICS_FIXED
;	 jnz	 @F
	inc	al			;hack: var pitch: 1, fixed pitch: 0
	.errnz	VARIABLE_PITCH-FIXED_PITCH-1
@@:
	or	al, PF_ENGINE_TYPE SHL PANDFTYPESHIFT ;mark font as engine
	stosb				;copy pitch and font family info
	.errnz	efbPitchAndFamily-efbPixHeight-2


	mov	ax, pIfiMetrics.ifmsAveCharWidth
	or	ax, ax			;is it non-zero?
	jnz	@f			;yes

	mov	ax, pIfiMetrics.ifmsMaxCharInc
	shr	ax, 1			;use 1/2 max char inc as default avg width
@@:
	stosw				;save average width in pels
	.errnz	efbAvgWidth-efbPitchAndFamily-1
	mov	ax, pIfiMetrics.ifmrcFontBox.right  ;wait for working rasterizer
	sub	ax, pIfiMetrics.ifmrcFontBox.left
	stosw
	.errnz	efbMaxWidth-efbAvgWidth-2

	mov	wCharBias, 0		;assume this is an ANSI font
	mov	ax, pIfiMetrics.ifmgiFirstChar
	mov	bx, 255 		;need that a few times
	mov	cx, ' ' 		;CX: ASCII for space character
	mov	dx, pIfiMetrics.ifmgiLastChar
	cmp	dx, bx			;OEM or ANSI font?
	jbe	MFDIsAnsiFont2
	cmp	ax, bx
	jbe	MFDIsAnsiFont1

	mov	si, pFntCharSet 	;is a Symbol font
	mov	byte ptr es:[si], SYMBOL_CHARSET
	sub	dx, ax			;unbias last char in font
	cmp	dx, 223 		;max. char range possible for windows
	jb	@f			; OEM font
	mov	dx, 223
@@:
	sub	ax, cx			;non ANSI font.  Force 1st char to 20h
	mov	wCharBias, ax		;save corresponding offset
	add	dx, cx			;last char
	mov	ax, cx
	jmps	MFDSaveDefaultChar

MFDIsAnsiFont1:
	mov	dx, bx			;Can't have more than 256 chars in Win
MFDIsAnsiFont2:
	cmp	ax, cx			;does 1st character need to be clipped?
	ja	MFDSaveDefaultChar	;no
	mov	ax, cx			;set 1st char to 20h
MFDSaveDefaultChar:
	dec	ax			;decrement 1st character for default
	dec	ax			;char and guaranteed space char
	mov	ah, dl			;AH: last character (clipped)
	stosw
	.errnz	efbFirstChar-efbMaxWidth-2
	.errnz	efbLastChar-efbFirstChar-1
	mov	ax, DEF_BRK_CHARACTER
	stosw
	.errnz	efbDefaultChar-efbLastChar-1
	.errnz	efbBreakChar-efbDefaultChar-1
	.errnz	efbFlags-efbBreakChar-1

	.errnz	dfWidthBytes-efbFlags	;make sure device font header and
	.errnz	dfType			;efb structures are in synch.

	add	di, 6			;make WidthBytes entry 0, no dev name
	.errnz	dfWidthBytes-dfBreakChar-1
	.errnz	dfDevice-dfWidthBytes-2 ;for control panel, leave 1 byte (NULL)
	.errnz	dfFace-dfDevice-4	;gap between end of header and face name
	mov	bx, di			;ES:BX==fhFace+4 (current abs position)
	add	bx, 1+(size FFH)-fhFace ;ES:BX-->where to put face name
	mov	ax, bx			;AX: offset to facename within segment
	stosw				;save offset to face name
	inc	di			;high word is zero
	inc	di
	.errnz	fhBitsPointer-fhFace-4	;use BitsPointer field to store lower
	mov	ax, pIfiMetrics.ifmusMinimumPPEM
	stosw				;and lower rasterization thresholds.
	mov	ax, wCharBias
	stosw

	mov	di, bx			;ES:DI-->where to put face name
	lea	si, pNames		;SS:SI-->family, face, and style names

        regptr  lpszUnicode,ss,si
        regptr  lpszAnsi,es,di
	mov	word ptr ss:[si][2*LF_FACESIZE-2], 0
	cCall	UnicodeToAnsi,<lpszUnicode,lpszAnsi>
        add     di,ax                   ; update dest ptr 
	mov	nNamesLength, ax
	add	si, 2*LF_FACESIZE	;SS:SI-->next name

	mov	word ptr ss:[si][2*LF_TT_FACESIZE-2], 0
        cCall   UnicodeToAnsi,<lpszUnicode,lpszAnsi>
        add     di,ax                   ; update dest ptr 
	add	nNamesLength, ax	; update count
	add	si, 2*LF_TT_FACESIZE	   ;SS:SI-->next name

	mov	word ptr ss:[si][2*LF_FACESIZE-2], 0
        cCall   UnicodeToAnsi,<lpszUnicode,lpszAnsi>
        add     di,ax                   ; update dest ptr 
	add	ax, nNamesLength	; update count

	mov	si, ax
	add	si, (size FFH)+4+1	;SI: # of bytes copied
MFDUnloadEFont:

ifndef	INTERNAL
	cCall	lpfnUnloadFontFile, <lhFontFile>
else
	cCall	FdUnloadFontFile, <lhFontFile>
endif
	mov	ax, si			;success is sweet
	cwd				;return # of bytes copied as DWORD
MFDExit:
cEnd

ALIGNMENTSHIFT	equ 4
ALIGNMENTCOUNT	equ 1 shl ALIGNMENTSHIFT
CODE_OFFSET	equ 512
RESOURCE_OFFSET equ 1024
PRIVRESSIZE	equ 80h
FONTDIRSIZINDEX equ 6
NEMAGIC 	equ 454eh
NE_WINDOWS	equ 2

NewExe	struc
    ne_magic	    dw	0		;magic number 'NE'
    ne_ver	    db	0		;version number
    ne_rev	    db	0		;revision number
    ne_enttab	    dw	0		;offset to entry table
    ne_cbenttab     dw	0		;number of bytes in entry table
    ne_crc	    dd	0		;checksum of whole file
    ne_flags	    dw	0		;flag word
    ne_autodata     dw	0		;automatic data segment number
    ne_heap	    dw	0		;initial heap allocation
    ne_stack	    dw	0		;initial stack allocation
    ne_csip	    dd	0		;initial CS:IP setting
    ne_sssp	    dd	0		;initial SS:SP setting
    ne_cseg	    dw	0		;Count of file segments
    ne_cmod	    dw	0		;entries in module reference table
    ne_cbnrestab    dw	0		;size of non-resident name table
    ne_segtab	    dw	0		;offset to segment table
    ne_rsrctab	    dw	0		;offset to resource table
    ne_restab	    dw	0		;offset to resident name table
    ne_modtab	    dw	0		;offset to module reference table
    ne_imptab	    dw	0		;offset to imported names table
    ne_nrestab	    dd	0		;offset to non-resident name table
    ne_cmovent	    dw	0		;count of movable entries
    ne_align	    dw	0		;segment alignment shift count
    ne_cres	    dw	0		;count of resource segments
    ne_exetyp	    db	0		;target operating system
    ne_flagsothers  db	0		;other .EXE flags
    ne_pretthunks   dw	0		;offset to return thunks
    ne_psegrefbytes dw	0		;offset to segment ref. bytes
    ne_swaparea     dw	0		;minimum code swap area size
    ne_expver	    dw	0		;expected Windows version number
NewExe	ends

pExeHeader	db  4dh, 5ah, 1, 0, 2, 0, 0, 0
		db  4, 0, 0fh, 0, 0ffh, 0ffh, 0, 0
		db  0b8h, 0, 0, 0, 0, 0, 0, 0
		db  40h, 0, 0, 0, 0, 0, 0, 0
		db  24 dup(0)
		db  0, 0, 0, 0, 80h, 0, 0, 0
		db  0eh, 1fh, 0bah, 0eh, 0, 0b4h, 9, 0cdh
		db  21h, 0b8h, 1, 4ch, 0cdh, 21h
		db  'This is a TrueType font, not a program.', 0dh, 0dh, 0ah
		db  24h, 0, 4bh, 69h, 65h, 73h, 61h, 0
SIZEEXEHEADER	equ $-offset pExeHeader

pNewExe 	dw  NEMAGIC		;magic number
		db  5, 10h		;version #, revision #
		dw  -1			;offset to table entry (to be filled)
		dw  2			;# of bytes in entry table
		dd  0			;checksum of whole file
		dw  8000h, 0, 0, 0
		dd  0, 0
		dw  0, 0
		dw  -1			;size of non-resident name table
		dw  (size NewExe)	;offset to segment table
		dw  (size NewExe)	;offset to resource table
		dw  (size NewExe)+SIZEFAKERESTBL    ;off to resident name table
		dw  -1			;offset to module reference table
		dw  -1			;offset to imported names table
		dd  0ffffh		;offset to non-resident names table
		dw  0, ALIGNMENTSHIFT, 2
		db  NE_WINDOWS, 0
		dw  0, 0, 0, 300h
SIZENEWEXE	equ $-offset pNewExe

pFakeResTable	dw  ALIGNMENTSHIFT, 8007h, 1, 0, 0
		dw  (RESOURCE_OFFSET+PRIVRESSIZE) shr ALIGNMENTSHIFT
		dw  (90h shr ALIGNMENTSHIFT), 0c50h
		dw  2ch, 0, 0, 80cch, 1, 0, 0
		dw  RESOURCE_OFFSET shr ALIGNMENTSHIFT
		dw  (PRIVRESSIZE shr ALIGNMENTSHIFT), 0c50h, 8001h, 0, 0, 0
		dw  4607h, 4e4fh, 4454h, 5249h
SIZEFAKERESTBL	equ $-offset pFakeResTable

OFF_FONTDIRSIZINDEX equ (2*FONTDIRSIZINDEX)+SIZEEXEHEADER+SIZENEWEXE

;pToddLa		db  'TrueType_'
;TODDLA_LENGTH	equ $ - pToddla

pFontRes	db  'FONTRES:'
SIZEFONTRES	equ $-offset pFontRes

cProc	ICreateScalableFontResource, <FAR, PUBLIC,LOADDS>, <si, di>
	parmW	fEmbed			;flag to create font hidden (embedded)
	parmD	lpResFileName		;path+name for file to create
	parmD	lpFntFileName		;name of file name alone
	parmD	lpCurrentPath		;path to scalable font file

	localW	wRetVal
	localW	nIsNotFullPath
	localW	nFileNameLength
	localW	nFullPathLength
	localW	nModuleNameLength
	localD	lpModuleName
	localW	wFullPath
	localW	<hFontDir, hOutObj>
	localW	nSizeFontDir
	localW	nFaceNameLength
	localD	lpFaceName
	localD	<lpFontDir, lpOutObj>
	localW	hResFile
	localV	pFullPath, PATH_LENGTH
cBegin
	assumes ds, Data
;	 Valid?  hDC, CSFExit, OBJ_DC, OBJ_METADC ;want to RIP in case of bogus DC handle
	cld				;take no chances

	sub	cx, cx
	sub	dx, dx
	mov	wRetVal, dx
	mov	nIsNotFullPath, dx
	lea	di, pFullPath
	smov	es, ss
	cmp	lpCurrentPath.sel, dx
	je	CSFAppendFileName
	lds	si, lpCurrentPath
	assumes ds, nothing
CSFCopyPathLoop:
	lodsb
	stosb
	inc	cx
	or	al, al
	jnz	CSFCopyPathLoop
	dec	di			;ES:DI-->terminating NULL
	dec	cx			;CX: # of non-NULL bytes copied
	jcxz	CSFAppendFileName

	inc	nIsNotFullPath		;is NOT a full path
	mov	ax, '\'
	cmp	es:[di][-1], al 	;check if it's the root
	je	CSFAppendFileName	;is fine as is
	stosw				;append \ and NULL
	dec	di			;ES:DI-->terminating NULL
	inc	cx
CSFAppendFileName:
	add	dx, cx
	lds	si, lpFntFileName	;DS:SI-->name of .TTF file
	assumes ds, nothing
	sub	cx, cx
CSFAppendNameLoop:
	lodsb
	stosb
	inc	cx
	or	al, al
	jnz	CSFAppendNameLoop
	add	dx, cx			;DX: length of full path

;At this point: ES:DI-->NULL at end of full path name for .TTF file

	mov	nFullPathLength, cx	;CX: len of full path or just file name
	mov	bx, di			;BX: offset to end of full path string
	mov	lpModuleName.sel, ss	;need this far ptr later on
	std				;decrement on string instructions
	mov	cx, dx			;CX: length of full path of .TTF file
	mov	al, '\'
	dec	di			;point to the null!
repne	scasb				;scan for first backslash from end
	neg	cx			;if no backslash found DI+=1 else
	adc	di, 1			;DI+=2
	cld				;want to inc on string instructions
	mov	lpModuleName.off, di	;save offset to module name
	mov	cx, bx
	sub	cx, di			;CX: length of filename.ext
	mov	dx, cx			;save this length in DX for now
	mov	nFileNameLength, cx	;save locally
	mov	al, '.' 		;now look for period
repne	scasb
	sub	dx, cx
	neg	cx
	sbb	dx, 8			;DX length of module name
	sbb	cx, cx			;want to make this length no longer
	and	dx, cx			;than 8
	add	dx, 8 ;+ TODDLA_LENGTH
	mov	nModuleNameLength, dx	;save locally

	lea	bx, pFullPath		;assume full path was given
	mov	ax, nFullPathLength	;SS:BX-->full path name
	cmp	nIsNotFullPath, 0	;full path given?
	je	@f			;no.  just a relative path

	mov	bx, lpModuleName.off
	mov	ax, nFileNameLength
@@:
	mov	nFullPathLength, ax
	mov	wFullPath, bx		;save offset to path to use

	push	GMEM_MOVEABLE or GMEM_ZEROINIT
	push	0
	push	(size FFH)+(2*LF_FACESIZE)+(LF_TT_FACESIZE)+10
	cCall	GlobalAlloc		;allocate room for font directory
	or	ax, ax
	jz	CSFErrorExit_0

	mov	hFontDir, ax
	cCall	GlobalLock, <ax>
	mov	lpFontDir.sel, dx
	mov	lpFontDir.off, ax
	lea	bx, pFullPath
	cCall	EngineMakeFontDir, <fEmbed, dx, ax, ss, bx>
	cmp	ax, 0
	jg	CSFHaveFontDir

CSFErrorExit_0:
	jmp	CSFErrorExit_10

CSFHaveFontDir:
	mov	nSizeFontDir, ax	;save size of font directory

	les	di, lpFontDir
	mov	di, word ptr es:[di].fhFace[4]	;ES:DI-->family name of font
	sub	ax, ax			;need to find length of face name string
	mov	cx, -1
repne	scasb				;skip over family name
	mov	lpFaceName.off, di	;save offset to face name
	mov	lpFaceName.sel, es
	mov	cx, -1
repne	scasb
	not	cx
	dec	cx			;don't include terminating NULL
	mov	nFaceNameLength, cx	;save locally

	push	GMEM_MOVEABLE or GMEM_ZEROINIT
	push	0
	push	(size FFH)+(2*LF_FACESIZE)+(LF_TT_FACESIZE)+PRIVRESSIZE+1024+16
	cCall	GlobalAlloc
	or	ax, ax
	jz	CSFErrorExit_0

	mov	hOutObj, ax
	cCall	GlobalLock, <ax>
	mov	lpOutObj.sel, dx
	mov	lpOutObj.off, ax
	mov	es, dx
	mov	di, ax			;ES:DI-->mem image of .FON file

	mov	si, MiscSegOFFSET pExeHeader
	mov	cx, (SIZEEXEHEADER+SIZENEWEXE+SIZEFAKERESTBL) shr 1
rep	movs	word ptr es:[di], word ptr cs:[si]
if (SIZEEXEHEADER+SIZENEWEXE+SIZEFAKERESTBL) and 1
	movs	byte ptr es:[di], byte ptr cs:[si]
endif
	.errnz	(offset pNewExe)-((offset pExeHeader)+SIZEEXEHEADER)
	.errnz	(offset pFakeResTable)-((offset pNewExe)+SIZENEWEXE)

	mov	bx, ax			;ES:BX-->mem image of .FON file
	mov	ax, nSizeFontDir	;patch face resource table
	add	ax, ALIGNMENTCOUNT-1	;paragraph align size of font dir
	shr	ax, ALIGNMENTSHIFT
	mov	es:[bx][OFF_FONTDIRSIZINDEX], ax    ;save this in our res table

	add	bx, SIZEEXEHEADER	;ES:BX-->new exe header
	mov	ax, es:[bx].ne_restab	;time to do the patching
	add	ax, nModuleNameLength
	add	ax, 6
	mov	es:[bx].ne_imptab, ax	;patch offset to imported names table
	mov	es:[bx].ne_modtab, ax	;patch offset to module reference table
	inc	ax
	add	ax, nFileNameLength
	mov	es:[bx].ne_enttab, ax	;patch offset to entry table
	add	ax, SIZEEXEHEADER+4
	mov	es:[bx].ne_nrestab.lo, ax   ;patch offs. non-res. name table
	mov	dx, SIZEFONTRES+4
	add	dx, nFaceNameLength
	mov	es:[bx].ne_cbnrestab, dx    ;patch size of non-res. name table

	mov	ax, nModuleNameLength
	stosb				;save length of what will be module name
;	mov	cx, TODDLA_LENGTH
;	sub	ax, cx
;	smov	ds, cs
;	mov	si, offset pToddLa
;rep	movsb				;copy module name

	lds	si, lpModuleName	;DS:SI-->file/module name
	mov	cx, ax
rep	movsb				;copy module name
	add	di, 5			;need to pad with 5 bytes of zeros
	mov	ax, nFileNameLength
	stosb				;store file name length
	mov	si, lpModuleName.off	;copy file name
	mov	cx, ax
rep	movsb
	add	di, 4			;need to pad with 4 bytes of zeros
	mov	ax, dx			;AX: size of non-resident name table
	stosb
	mov	si, MiscSegOFFSET pFontRes
	mov	cx, SIZEFONTRES
rep	movs	byte ptr es:[di], byte ptr cs:[si]
	lds	si, lpFaceName
	mov	cx, nFaceNameLength
rep	movsb
	add	di, 8			;two times 4 bytes padding
	lea	di, [bx][-SIZEEXEHEADER][CODE_OFFSET]
	mov	ax, 0c3h		;OpCode for RET instruction
	stosw
	add	di, (RESOURCE_OFFSET-CODE_OFFSET)-2
	mov	si, wFullPath		;SS:SI-->name to use for file name res
	mov	cx, nFullPathLength	;CX: size of that resource
	mov	ax, PRIVRESSIZE
	sub	ax, cx
rep	movs	byte ptr es:[di], byte ptr ss:[si]
	add	di, ax			;pad with zeros to paragraph boundary
	lds	si, lpFontDir		;lastly copy font directory
	mov	cx, nSizeFontDir
rep	movsb

	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data		;or else GlobalFree will barf
	mov	ax, OF_READ		;check if file already exists
	cCall	_lopen, <lpResFileName, ax>
	inc	ax
	jz	CSFCreateResFile	;no such file.	Go create it

	dec	ax			;file already exists
	cCall	_lclose, <ax>		;close it
	jmps	CSFErrorExit		;return

CSFCreateResFile:
	cCall	_lcreat, <lpResFileName, ax>	;AX=0==read/write
	cmp	ax, -1
	je	CSFErrorExit

	push	ax			;pass handle for res file for close
	push	ax			;pass handle for write
	push	lpOutObj.sel
	push	lpOutObj.off
	sub	di, lpOutObj.off	;DI: size of file to write
	add	di, 16			;add a one paragraph padding of zeros
	push	di
	cCall	_lwrite
	cCall	_lclose
	mov	wRetVal, 1
CSFErrorExit:
	cCall	GlobalUnlock, <hOutObj>
	cCall	GlobalFree, <hOutObj>
CSFErrorExit_10:
	cCall	GlobalUnlock, <hFontDir>    ;we don't need this font dir any
	cCall	GlobalFree, <hFontDir>	    ; longer
	mov	ax, wRetVal		;return success
CSFExit:
cEnd

cProc	IGetOutlineTextMetrics, <FAR, PUBLIC,LOADDS>, <si, di>
	parmW	hDC
	parmW	nLength
	parmD	lpETMBuffer

	localW	nMap
	localW	wStackTop
	localW	iLoop
	localW	wRound
ifndef	INTERNAL
	localD	lpfnFdQueryFaces
endif
	localV	pIfiMetrics, %(size IFIMETRICS)
	localV	tm, %(size TEXTMETRIC)
cBegin
	assumes ds, Data		;this better be true

ifdef   DEBUG
	mov	cx, lpETMBuffer.sel
	jcxz	@f
        cCall   DebugFillBuffer,<lpETMBuffer,nLength>
@@:
endif;  DEBUG

	Valid?	hDC, EGMExit, OBJ_DC, OBJ_METADC ;want to RIP in case of bogus DC handle
	VNotifyPtr? bx,hDC

; This API is valid for Truetype fonts only. Make sure that the TT rasterizer
; is still enabled (it gets disabled once we detect a GP fault in it).

	test	[wRasterizerEnabled],RASTERIZER_ENABLED
	jz	EGMExit_10		;TT disabled, fail the call.

	mov	cx, lpETMBuffer.sel
	jcxz	@f
	lea	ax, tm
	cCall	GetTextMetrics, <hDC, ss, ax>
	mov	bx, hDC
	LMHtoP	bx			;DS:BX-->DC
@@:
ifndef	INTERNAL
	mov	ax, lpfnQueryFaces.sel	;copy function pointer to rasterizer
	mov	lpfnFdQueryFaces.sel, ax
	mov	ax, lpfnQueryFaces.off
	mov	lpfnFdQueryFaces.off, ax
endif
	mov	ax, [bx].MapMode
	mov	nMap, ax		;save current mapping mode locally
	sub	ax, ax			;need that in case we fail
	mov	dl,[bx].DCFlags2

	test	dl, deFont   ;is this an engine font?
	mov	si, [bx].lpPFont.off	;DS:SI-->EFont
	mov	ds, [bx].lpPFont.sel
	assumes ds, nothing

	jnz	EGMIsIFIFont		;yes

	test	dl, dfFont		;is it a device font?
	jz	EGMExit_10		;no

	test	[si].dfType, PF_ENGINE_TYPE ;Check if the device font is a TT font
	jz	EGMExit_10

;we are dealing with a real scalable font.  This means it is time to get all
;those metrics, scale them, if necessary, and lastly copy the temp buffer
;to the caller supplied one.

EGMIsIFIFont:
	mov	bx, 1			;BX: one, # of fonts to get metrics for
	push	[si].erhFontFile.hi	;always need to pass handle to font file
	push	[si].erhFontFile.lo
	lea	dx, pIfiMetrics 	;SS:DX-->where to put engine font metr.
	mov	cx, size IFIMETRICS	;CX: # of bytes to return in IFIMETRICS
ifndef	INTERNAL
	cCall	lpfnFdQueryFaces, <ax,ax,ss,dx,ax,cx,ax,bx,ax,ax>
else
	cCall	FdQueryFaces, <ax,ax,ss,dx,ax,cx,ax,bx,ax,ax>
endif
	and	ax, dx			;check if return value was -1L (error)
	inc	ax			;error?
	jz	EGMExit_10		;ooops

	cmp	lpETMBuffer.sel, 0	;are we to get the size needed for struc
	jne	EGMGetMetrics		;no.  Go get the metrics now

	cCall	GetOTMSize
EGMExit_10:
	jmp	EGMExit

EGMGetMetrics:
	lea	di, pIfiMetrics 	;assume no names to be copied
	mov	wStackTop, sp		;save current SP
	cmp	nLength, otmpFamilyName ;any strings needed?
	jbe	EGMHaveMetrics		;no.

	mov	ax, pIfiMetrics.ifmsFamilynameLength
	add	ax, pIfiMetrics.ifmsStyleNameLength
	add	ax, pIfiMetrics.ifmsFacenameLength
	add	ax, pIfiMetrics.ifmsUniqueNameLength
	add	ax, size IFIMETRICS	;AX: number of bytes to read whole thing
	sub	sp, ax			;allocate IFIMetric+names on stack
	mov	di, sp			;SS:DI-->IFIMETRICS
	sub	bx, bx			;need a lot of zeros

	push	[si].erhFontFile.hi	;always need to pass handle to font file
	push	[si].erhFontFile.lo
	push	bx			;get ready to call rasterizer again
	push	bx			;pass some DWORD of zero
	push	ss			;pass long ptr to return buffer
	push	di
	push	bx			;pass number of bytes to read
	push	ax
	push	bx
	push	1
	push	bx
	push	bx
ifndef	INTERNAL
	cCall	lpfnFdQueryFaces
else
	cCall	FdQueryFaces
endif

EGMHaveMetrics:
	cCall	GetOTMSize		;AX: size needed for this structure
	mov	dx, [si].erHeightEM
	mov	bx, [si].erEM		;CX/BX: N to D scaling quotient
	mov	si, di			;SS:SI-->IFIMETRICS
	inc	ax			;round # of bytes needed up to next
	and	al, 0feh		;even byte boundary (word align)
	sub	sp, ax			;allocate temp array to hold struct
	mov	di, sp			; on stack
	smov	es, ss			;ES:DI-->temp array on stack
	push	di			;save offset to start of temp array
	stosw				;size of this stucture
	.errnz	otmSize

	lea	si, [si].ifmPanose
	mov	cx, (ifmsAscender-ifmPanose) shr 1
rep	movs	word ptr es:[di], word ptr ss:[si]
if (ifmsAscender-ifmPanose) and 1
	movs	byte ptr es:[di], byte ptr ss:[si]
endif
	shr	bx, 1			;1/2 denom: for rounding
	mov	wRound, bx		;save rounding value locally
	rcl	bx, 1			;restore denominator
	mov	iLoop, (ifmpFamilyName-ifmsAscender) shr 1
	mov	cx, dx
EGMNtoDLoop:				;notional to device units conversion
	lods	word ptr ss:[si]	; loop.  Assume that OUTLINETEXTMETRICS
	imul	cx			; and IFIMETRICS have the elements
	add	ax, wRound		; Ascender through Superscript offset
	adc	dx, 0			; in identical order.
	idiv	bx
	stosw
	dec	iLoop
	jnz	EGMNtoDLoop

;At this point: SS:SI-->offset to family name
;		SS:DI-->otmpFamilyname
;first check if any names need to be copied, and if so go copy them.  For that
;purpose advance dest ptr past defined fields of OutlineTextMetrics structure.

	cmp	nLength, otmpFamilyName ;any strings needed?
	jbe	EGMCopyBuffer

	mov	bx, di			;SS:BX-->otmFamilyName
	add	di, (size OutlineTextMetrics)-otmpFamilyName
	lea	ax, [di][-(size OutlineTextMetrics)]
	push	ax
	mov	iLoop, 4		;need to transfer 4 names
	lea	dx, [si][-ifmpFamilyname]   ;SS:DX-->start of this structure
EGMCopyNamesLoop:
	push	si
	mov	cx, ss:[si][2]		;CX: # of bytes in string
	shr	cx, 1			;CX: # of words in string
	mov	si, ss:[si]		;SS:SI-->offset to face name
	add	si, dx			;SS:SI-->bits for name string
	mov	ss:[bx], di		;set near ptr to family name string
	inc	bx			;point to next name ptr
	inc	bx
EGMLoop:
	lods	word ptr ss:[si]
	stosb
	neg	ax
	jz	EGMDone
	loop	EGMLoop
	mov	byte ptr es:[di][-1], 0
EGMDone:
	pop	si
	add	si, 4
	dec	iLoop
	jnz	EGMCopyNamesLoop

	pop	ax			;SS:AX-->start of OTM copy
	sub	ss:[bx][-2], ax 	;make all ptrs to strings relative
	sub	ss:[bx][-4], ax 	;to beginning of this structure.
	sub	ss:[bx][-6], ax
	sub	ss:[bx][-8], ax

EGMCopyBuffer:
	mov	bx, (size TEXTMETRIC)+1 ;need that value a lot
	mov	ax, di
	les	di, lpETMBuffer 	;ES:DI-->where to copy metrics to
	pop	si			;SS:SI-->temp buffer
	sub	ax, si			;AX: # of bytes in array
	add	ax, bx			;include text metrics
	mov	cx, nLength		;CX: # of bytes caller wants
	sub	cx, ax			;want to compute CX=MIN(AX, CX)
	sbb	dx, dx
	and	cx, dx
	add	cx, ax
	jcxz	EGMExit_1		;nothing to copy?
	cmp	cx, 2			;enough room for size?
	jl	EGMFinalCopy		;no
	movs	word ptr es:[di], word ptr ss:[si]  ;copy size
	dec	cx
	dec	cx			;adjust byte counter
	mov	dx, si			;save current offset to PANOSE number
	lea	si, tm			;SS:SI-->text metrics of font
	cmp	cx, bx			;will entire text metrics fit?
	jl	EGMFinalCopy		;no
	xchg	cx, bx
rep	movs	byte ptr es:[di], byte ptr ss:[si]
	mov	cx, bx			;restore remaining count value
	sub	cx, (size TEXTMETRIC)+1 ;have text metrics and size copied
	mov	si, dx
EGMFinalCopy:
	jcxz	EGMExit_1		;exit if nothing left
rep	movs	byte ptr es:[di], byte ptr ss:[si]
EGMExit_1:
	mov	sp, wStackTop		;get rid of temp data structures
	cmp	nMap, MM_TEXT		;are we in device units?
	je	EGMFinished

	mov	si, lpETMBuffer.off
	sub	nLength, otmAscent	;nothing to XForm up this point
	jl	EGMFinished		;exit if fewer bytes are in buffer
	add	si, otmAscent		;SI: offset to Ascent
	mov	iLoop, (otmusMinimumPPEM-otmAscent) shr 1
	mov	di, 0f5fh		;1: scale in Y, 0: scale in X
	cCall	ScaleThisShit
	jl	EGMFinished
	sub	nLength, otmptSubscriptSize-otmusMinimumPPEM
	jl	EGMFinished
	mov	di, 0fffh
	add	si, otmptSubscriptSize-otmusMinimumPPEM
	mov	iLoop, (otmpFamilyname-otmptSubscriptSize) shr 1
	cCall	ScaleThisShit

EGMFinished:
	mov	ax, 1			;show sweet success
EGMExit:
cEnd

cProc	GetOTMSize, <NEAR, PUBLIC>
cBegin
	mov	ax, pIfiMetrics.ifmsFamilynameLength
	add	ax, pIfiMetrics.ifmsStyleNameLength
	add	ax, pIfiMetrics.ifmsFacenameLength
	add	ax, pIfiMetrics.ifmsUniqueNameLength
	shr	ax, 1
	add	ax, size OutlineTextMetrics
cEnd

cProc	ScaleThisShit, <NEAR, PUBLIC>
cBegin	<nogen>
STSLoop:
	sub	nLength, 2
	jl	STSExit
	push	hDC
	push	lpETMBuffer.sel
	push	si
	push	1
	inc	si
	inc	si
	shr	di, 1
	jnc	STSInX
	cCall	XFormY
STSLoopLogic:
	dec	iLoop
	jnz	STSLoop
STSExit:
	retn
STSInX:
	cCall	XFormX
	jmps	STSLoopLogic
cEnd	<nogen>

cProc	XFormX, <NEAR, PUBLIC>, <ds, di>
	parmW	hDC
	parmD	lpWidths
	parmW	nCount
cBegin
	assumes ds, nothing
	mov	cx, nCount
	jcxz	XFXExit
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data

	les	di, lpWidths		;ES:DI-->widths to transform
XFXLoop:
	cCall	XTrans, <hDC, es:[di]>
	cmp	word ptr es:[di], 0
	jns	@f
	neg	ax
@@:
	stosw
	loop	XFXLoop
XFXExit:
cEnd

cProc	XFormY, <NEAR, PUBLIC>, <ds, di>
	parmW	hDC
	parmD	lpHeights
	parmW	nCount
cBegin
	assumes ds, nothing
	mov	cx, nCount
	jcxz	XFYExit
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	les	di, lpHeights		;ES:DI-->widths to transform
XFYLoop:
	cCall	YTrans, <hDC, es:[di]>
	cmp	word ptr es:[di], 0
	jns	@f
	neg	ax
@@:
	stosw
	loop	XFYLoop
XFYExit:
cEnd

;********************************Helper*Routine********************************
;This function performs the nominal units to device units transform of an
;unsigned integer value in AX.	The numerator and denominator for the
;transform are assumed to be in CX and BX respectively.  Also, it is assumed
;that SI contains the rounding value when this
;function is called.  Lastly, it is assumed that ES:DI points to the location
;where the scaled value is to be stored.
;******************************************************************************

cProc	XformAndStore, <NEAR, PUBLIC>
cBegin
	mul	cx
	add	ax, si
	adc	dx, 0
	div	bx
	stosw
cEnd

cProc	IGetCharABCWidths, <FAR, PUBLIC, LOADDS>, <si, di>
	parmW	hDC
	parmW	nFirstChar
	parmW	nLastChar
	parmD	lpABCBuffer

	localW	<nFntFirstChar, nFntLastChar>
	localW	wRetVal
	localW	hPhysFont
	localW	pWidthTable
	localW	pACTable
	localW	nPostPaddCnt
	localW	nMapMode
	localW	<wDefAWidth, wDefBWidth, wDefCWidth>
	localD	lpEFont
	localB	<bFlags, bDefaultChar>
cBegin
	assumes ds, Data
	mov	si, hDC
	Valid?	si, EGWFinalExit, OBJ_DC, OBJ_METADC ;want to RIP in case of bogus DC handle
	VNotifyPtr? bx,si

; This API is valid for Truetype fonts only. Make sure that the TT rasterizer
; is still enabled (it gets disabled once we detect a GP fault in it).

	test	[wRasterizerEnabled],RASTERIZER_ENABLED
	jz	EGWNotEngineExit	;TT disabled, fail the call.

	mov	si,bx			;DS:SI-->DC
	mov	ax, [si].MapMode
	mov	nMapMode, ax		;save DC's mapping mode locally
	mov	wRetVal, 1		;assume success
	mov	di, [si].lpPFont.off
	mov	es, [si].lpPFont.sel	;ES:DI-->current PFont, could be EFont
	mov	al, es:[di].erDefaultChar
	mov	bDefaultChar, al	;save default char index locally
	mov	ax, word ptr es:[di].erFirstChar
	.errnz	erLastChar-erFirstChar-1
	sub	bx, bx
	mov	nPostPaddCnt, bx	;init this var
	xchg	bl, ah			;AX: FirstChar, BX: last char of font
	mov	nFntFirstChar, ax
	mov	nFntLastChar, bx	;saved those guys locally
	mov	ax, es:[di].erType	;type of font in AX
	test	[si].DCFlags2, deFont	;is it an engine font?
	jnz	EGWIsEngineFont 	;yes!

	test	[si].DCFlags2, dfFont	;is it a device font?
	jnz	EGWTryForDevTT	 	;  yes.	see if it is really a TT font

EGWNotEngineExit:			;error exit vector
	mov	wRetVal, 0		; plain old raster/vector
	jmp	EGWExit 		; fail

EGWTryForDevTT:
;We're dealing with a device font.  Let's check if this font is secretly
;a TT font.

	and	al, PF_TYPE_MASK	;AL: low byte of dfType
	cmp	al, PF_ENGINE_TYPE	;is it a TT font after all?
	jnz	EGWNotEngineExit 	;no.

	mov	bx, di			;ES:BX-->EFont
	push	es
	cCall	DoPFontStuffFar 	;make sure we have a PFont for this op
	pop	es

EGWIsEngineFont:
	mov	lpEFont.sel, es
	mov	lpEFont.off, di 	;save locally
	mov	ax, es:[di].erWidthTable
	mov	pWidthTable, ax
	mov	ax, es:[di].erACTable
	mov	pACTable, ax
	mov	al, es:[di].erFlags
	mov	bFlags, al
	mov	ax, es:[di].erhPFont
	mov	hPhysFont, ax		;save locally for later unlock
	cCall	GlobalLock, <ax>	;lock down PFont
	mov	ds, dx
	assumes ds, nothing
	mov	si, ax			;DS:SI-->Physical engine font
	mov	al, bFlags
	test	al, TT_GEN_ERROR	;has the rasterizer gone crazy on us?
	jnz	EGWErrorExit_10 	;yes.  There is nothing we can do.
	test	al, ABC_WIDTHS_LOADED	;are ABC widths already loaded?
	jnz	EGWCopyABCWidths	;yes.  No need to load them again.
	cCall	LoadABCWidth, <lpEFont, ds, si> ;this will load ABC widths into PFont
	jmps	EGWCopyABCWidths

EGWErrorExit_10:
	mov	wRetVal, 0		;we failed this call
	jmp	EGWUnlockPFont

EGWCopyABCWidths:
	mov	bl, bDefaultChar
	sub	bh, bh			;BX: default char index
	shl	bx, 1			;we're dealing with tables of WORDs
	add	bx, si
	mov	di, pACTable
	mov	ax, [bx][di]		;AL: A width, AH: C width of def. char
	mov	dx, ax
	cbw
	mov	wDefAWidth, ax
	mov	al, dh
	cbw
	mov	wDefCWidth, ax
	mov	di, pWidthTable
	mov	cx, [bx][di]		;CX: A+B+C width
	sub	cx, ax
	sbb	cx, wDefAWidth		;CX: B width
	mov	wDefBWidth, cx
	les	di, lpABCBuffer 	;ES:DI-->where to put ABC widths

; check for the case where nFirstChar and nLastChar are either both before
; the first character in the font or both after the last character.

	mov	ax,nFirstChar		;first char specified
	mov	cx,nLastChar		;last char specified
	cmp	ax,cx			;last should be >= first
	ja	EGWErrorExit_10 	;invalid range (1st > last).

	cmp	ax,nFntFirstChar	;lower than the first fnt char ?
	jae	EGWX_CheckRightClip
	cmp	cx,nFntFirstChar	;last char also less then 1st fnt char?
	jae	EGWX_NotTotalClip	;not totally clipped.

EGWX_TotalClip:
	sub	cx,ax			;get the number
	inc	cx			;include both first and last
	jmp	short EGWX_PadTotalClip	;totally clipped case.

EGWX_CheckRightClip:
	cmp	ax,nFntLastChar		;beyond right edge ?
	ja	EGWX_TotalClip		;totally clipped case.

EGWX_NotTotalClip:
	mov	cx, ax			;now want max(nFirstChar, nFntFirstChar)
	sub	cx, nFntFirstChar
	jns	EGWNoPrePadding
	neg	cx
	cCall	FillDefaultWidths	;leaves CX==0
EGWNoPrePadding:
	add	cx, nFntFirstChar	;CX: max(nFirstChar, nFntFirstChar)

	mov	ax, cx
	sub	ax, nFntFirstChar
	shl	ax, 1
	add	si, ax			;SI: biased to start char

	mov	bx, nLastChar		;want min(nLastChar, nFntLastChar)
	sub	bx, nFntLastChar
	js	EGWNoPostPadding
	mov	nPostPaddCnt, bx
	sub	bx, bx
EGWNoPostPadding:
	add	bx, nFntLastChar	;BX: min(nLastChar, nFntLastChar)
	neg	cx
	add	cx, bx
	js	EGWErrorExit_10

	inc	cx			;CX: # of ABC widths to copy
	mov	bx, si
	add	si, pWidthTable 	;DS:SI-->char inc table
	add	bx, pACTable		;DS:BX-->AC width table
	push	bp			;need bp as a scratch register
EGWCopyABCWidthsLoop:
	mov	al, [bx]		;AL: A width
	inc	bx			;DS:BX-->C Width
	cbw				;AX: A width
	stosw				;save in buffer
	mov	dx, ax			;save in DX
	mov	al, [bx]		;AL: C width
	inc	bx			;DS:BX-->next A width
	cbw				;AX: C width
	mov	bp, ax			;save for now in BP
	lodsw				;AX: A+B+C width (char increment)
	sub	ax, dx			;subtract A width
	sub	ax, bp			;subtract C width
	stosw				;save B width in AX
	mov	ax, bp			;AX: C width
	stosw				;save C width
	loop	EGWCopyABCWidthsLoop

	pop	bp			;restore base pointer
	mov	cx, nPostPaddCnt
	jcxz	EGWUnlockPFont

EGWX_PadTotalClip:
	cCall	FillDefaultWidths

EGWUnlockPFont:
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	cCall	GlobalUnlock, <hPhysFont>

	cmp	nMapMode, MM_TEXT
	je	EGWExit

	mov	ax, nLastChar
	sub	ax, nFirstChar
	inc	ax
	mov	bx, ax
	shl	ax, 1
	add	ax, bx			;AX: # of widths to transform
	cCall	XFormX, <hDC, lpABCBuffer, ax>
EGWExit:
	mov	ax, wRetVal		;return "engine font"
EGWFinalExit:
cEnd

cProc	LoadABCWidth, <NEAR, PUBLIC>, <ds, si>
	parmD	lpEFont
	parmD	lpPhysFont

	localW	<pCharInc, pACTable>
	localW	gDefaultChar
	localW	iLoop
	localW	wHeight
	localW	wDenominator
	localW	wFlag
	localW	<wDefaultInc, wDefaultAC>
	localW	nCurrChar
	localW	wCharBias
ifndef	INTERNAL
	localD	lpfnFdQueryCharAttr
endif
	localD	lhFontContext
	localV	pBmpMetrics, %(size BITMAPMETRICS)
	localV	pCharAttr, %(size CHARATTR)
	localV	pLocXlate, 512
cBegin					;on entry: ES:DI-->EFont
	mov	ax, DataBASE
	mov	ds, ax
	assumes ds, Data
	les	di, lpEFont		;ES:DI-->engine font structure
	assumes es, nothing
	or	es:[di].erFlags, ABC_WIDTHS_LOADED
	lea	si, [di].erWidthTable
	lods	word ptr es:[si]
	add	ax, 2			;skip over sentinel (first char in font)
	mov	pCharInc, ax
	lods	word ptr es:[si]
	add	ax, 2			;skip over sentinel (first char in font)
	mov	pACTable, ax
	.errnz	erACTable-erWidthTable-2
	sub	ax, ax
	sub	bx, bx
	mov	bl, es:[di].erFirstChar
	mov	al, es:[di].erDefaultChar
	add	al, bl			;get absolute default char index
	mov	gDefaultChar, ax	;save it locally
	mov	al, es:[di].erLastChar
	lea	si, [bx][1]		;save first char past sentinel in SI
	sub	ax, bx			;AX: loop count w/o sentinel
	mov	iLoop, ax		;loop count=# of chars in font

;At this point: AX contains the number of characters in the font.  This value
;is also stored locally.  SI contains the first character in the font.	The
;offsets to the character width table and the A and C width table are copied
;to the local stack frame.  Now it is time to decide whether to use linear
;scaling or to use the rasterizer to get the widths.

ifndef	INTERNAL
	mov	ax, lpfnQueryCharAttr.sel   ;copy far pointer into local
	mov	lpfnFdQueryCharAttr.sel, ax ;stack frame
	mov	ax, lpfnQueryCharAttr.off
	mov	lpfnFdQueryCharAttr.off, ax
endif
	mov	cx, es:[di].erCharBias
	mov	wCharBias, cx
	jcxz	LAWIsAnsi

	add	si, cx
	mov	ax, si
	jmps	LAWHaveCharCode

LAWIsAnsi:
	shl	si, 1			    ;translate 1st character to unicode
	mov	nCurrChar, si		    ;also save this value locally
	mov	ax, [si].pCharXlateTable
LAWHaveCharCode:
	mov	pCharAttr.gi, ax
	sub	ax, ax			;need to store a lot of zeros now
	mov	wFlag, ax		;have not yet used default char
	mov	pCharAttr.caSize.lo, size CHARATTR
	mov	pCharAttr.iQuery.lo, FD_QUERY_BITMAPMETRICS or FD_QUERY_LINEAR_THRESHOLD
	mov	pCharAttr.caSize.hi, ax
	mov	pCharAttr.iQuery.hi, ax
	mov	pCharAttr.lpBuffer.off, ax
	mov	pCharAttr.lpBuffer.sel, ax
	mov	pCharAttr.dwBufferLen.lo, ax
	mov	pCharAttr.dwBufferLen.hi, ax
	cCall	SetFontContextFar, <es,di,0>
	and	ax, dx
	inc	ax
	jz	LAWError_10

	smov	es, ss			;copy char remap table into local stack
	lea	di, pLocXlate		;frame.  Start with 2nd char requested
	mov	cx, 256 		;from caller
	mov	si, DataOFFSET pCharXlateTable
rep	movsw
	mov	ax, hFontContext.hi	;SetFontContext may have changed
	mov	lhFontContext.hi, ax	;this handle, so copy it AFTER
	mov	ax, hFontContext.lo	;setting the FC
	mov	lhFontContext.lo, ax
	mov	ds, lpPhysFont.sel
	assumes ds, nothing
	mov	si, pCharInc		;DS:SI-->width table (A+B+C)
	mov	di, pACTable		;DS:DI-->A and C widths table
LAWGetCharWidthsLoop:
	lea	ax, pCharAttr
	lea	bx, pBmpMetrics
ifndef	INTERNAL
	cCall	lpfnFdQueryCharAttr, <lhFontContext, ss, ax, ss, bx>
else
	cCall	FdQueryCharAttr, <lhFontContext, ss, ax, ss, bx>
endif
LAWCheckIfValid:
	and	ax, dx
	inc	ax
	jz	LAWUseDefault

	mov	ax, pBmpMetrics.pfxCharInc.pt_x.value
	add	pBmpMetrics.pfxCharInc.pt_x.fract, HALF16DOT16
	adc	ax, 0
	mov	[si], ax		;save character increment (cell width)
	inc	si			;update ptr
	inc	si
	mov	bx, pBmpMetrics.pfxOrigin.pt_x.value
	add	pBmpMetrics.pfxOrigin.pt_x.fract, HALF16DOT16
	adc	bx, 0
	mov	[di], bl		;save A width (X origin in cell)
	inc	di
	sub	ax, bx			;AX: B+C
	sub	ax, pBmpMetrics.sizlExtent.lo
	mov	[di], al		;AL: C width: cell width-org X-bmp width
	inc	di
	test	wFlag, 01h		;just rasterized the default widths?
	jnz	LAWSaveDefaultWidths	;yes.  need to copy widths
LAWKeepGoing:
	cmp	wCharBias, 0
	je	LAWXlateNext
	inc	pCharAttr.gi
	jmps	LAWLoopLogic

LAWError_10:
	jmps	LAWError

LAWXlateNext:
	lea	bx, pLocXlate
	add	nCurrChar, 2		;update to next character to get
	add	bx, nCurrChar
	mov	ax, ss:[bx]		;translate to unicode
	mov	pCharAttr.gi, ax	;save in char attr structure
LAWLoopLogic:
	and	wFlag, 0fffeh		;clear "something went wrong" flag.
	dec	iLoop			;update loop counter
	jnz	LAWGetCharWidthsLoop	;do all characters in font
	jmps	LAWExit

LAWUseDefault:
	mov	ax, wFlag
	or	wFlag, 01h		;indicate "something went wrong"
	test	al, 01h 		;did getting the default char fail?
	jnz	LAWError		;yes.  There is nothing we can do now.
	test	al, 02h 		;did we rasterize default char before?
	jnz	LAWCopyDefaultWidth	;yes.  Copy widths
	or	wFlag, 02h		;no.  Need to get default width now
	mov	ax, gDefaultChar	;exchange current glyph with default
	xchg	ax, pCharAttr.gi	;character
	mov	gDefaultChar, ax
	lea	ax, pCharAttr		;get ready to call the rasterizer again
	lea	bx, pBmpMetrics
ifndef	INTERNAL
	cCall	lpfnFdQueryCharAttr, <lhFontContext, ss, ax, ss, bx>
else
	cCall	FdQueryCharAttr, <lhFontContext, ss, ax, ss, bx>
endif
	mov	bx, gDefaultChar	;exchange current glyph with default
	xchg	bx, pCharAttr.gi	;character
	mov	gDefaultChar, bx	;now we restored the current glyph
	jmp	LAWCheckIfValid

LAWSaveDefaultWidths:
	mov	ax, [si][-2]
	mov	wDefaultInc, ax
	mov	ax, [di][-2]
	mov	wDefaultAC, ax
	jmps	LAWKeepGoing

LAWCopyDefaultWidth:
	mov	ax, wDefaultInc
	mov	[si], ax
	inc	si
	inc	si
	mov	ax, wDefaultAC
	mov	[di], ax
	inc	di
	inc	di
	jmp	LAWKeepGoing

LAWError:
	les	di, lpEFont		;ES:DI-->engine font
	or	es:[di].erFlags, TT_GEN_ERROR
;	int	3			;force break point
LAWExit:
cEnd

cProc	FillDefaultWidths, <NEAR, PUBLIC>
cBegin
	mov	ax, wDefAWidth		;AX: default A width
	mov	bx, wDefBWidth		;BX: default B width
	mov	dx, wDefCWidth		;DX: default C width
FDWPaddingLoop:
	stosw				;store default A width
	xchg	ax, bx			;AX: B, BX: A
	stosw				;store default B width
	xchg	ax, dx			;AX: C, BX: A, DX: B
	stosw				;store default C width
	xchg	ax, bx			;AX: A, BX: C
	xchg	bx, dx			;AX: A, BX: B, DX: C
	loop	FDWPaddingLoop		;leaves CX==0
cEnd

sEnd	MiscSeg


;*****************************Printer*Driver*DDI*******************************
;What's following are the DDIs to print TT fonts on devices only capable of
;printing device fonts.  These DDIs provide means of enumerating,
;realizing, and deleting TT fonts, as well as a mechanism to get character
;widths, and set the font transform and get glyph images (outlines or bmp)
;for incremental downloading of TT fonts.
;******************************************************************************

createSeg _FONTINQ, FontInquery, byte, public, CODE
sBegin	FontInquery
assumes cs, FontInquery
assumes ds, Data

cProc	EngineEnumerateFont, <FAR, PUBLIC,EXPORTED>, <si>
	parmD	lpFaceName
	parmD	lpfnCallBack
	parmD	lpDevData

	localW	wTextCaps
cBegin
	farLockDataSegment
	mov	bx, [hCurrentDC]	;BX: handle to current DC
	or	bx, bx			;is this a bogus call
	jne	HASDC			;ok
	push	bx			;pDC is null
	mov	si,bx
	jmps	NODC
HASDC:
	LMHtoP	bx			;BX:-->DC
	push	bx			;pass first argument: pDC
	mov	si, [bx].pPDeviceBlock	;DS:SI-->devices GDIINFO block
	mov	ax, [si].dpText 	;save device's actual text caps.
	mov	wTextCaps, ax
	or	ax, TC_RA_ABLE		;pretend it can do raster fonts
	mov	[si].dpText, ax 	;save in device's GDI info block
NODC:
	push	lpFaceName.sel
	push	lpFaceName.off
	push	lpfnCallBack.sel
	push	lpfnCallBack.off
	push	lpDevData.sel
	push	lpDevData.off
	push	DEVICE_FONTTYPE
	push	[wEnumType]		;how to enumerate face/family
	cCall	EnumerateEngineFonts
	push	ax			;save return value
	or	si,si
	je	NODC2
	mov	ax, wTextCaps		;restore device's text capabilities
	mov	[si].dpText, ax
NODC2:
	pop	ax			;restore rturn value 
	farUnlockDataSegment
cEnd

cProc	EngineSetFontContext, <FAR, PUBLIC,EXPORTED>
	parmD	lpEFont
	parmW	wCharRot
cBegin
	cCall	SetFontContextFar, <lpEFont, wCharRot>
cEnd

sEnd	FontInquery

createSeg _FONTRES, Res, byte, public, CODE
sBegin	Res
assumes cs, Res
assumes ds, Data

cProc	EngineDeleteFont, <FAR, PUBLIC,EXPORTED>
	parmD	lpEFont
cBegin
	les	bx, lpEFont

        ; make sure we own the font before deleting it.  This fixes
        ; FaceLift and possibly ATM which pass printer drivers -OBJ_FONT
        ; with fonts they didn't create. [kensy]

        mov     al,byte ptr es:[bx].erType
        and     al,PF_TYPE_MASK
        cmp     al,PF_ENGINE_TYPE
        jne     EDFDone

	lea	ax, [bx].erFacename	;AX: offset to face name in TT font
	cmp	es:[bx].erFace.lo, ax	;must match if TT font
	jne	EDFDone

	mov	cx, es:[bx].erhPFont
	jcxz	EDFDone 		;if there is a PFont obj
	mov	es:[bx].erhPFont, 0	;make sure handle is gone
	cCall	GlobalFree, <cx>	;to delete it
EDFDone:
	mov	ax, 1			;show success
cEnd
sEnd	Res


createSeg _FONTLOAD, nres, byte, public, CODE
sBegin	nres
assumes cs, nres
assumes ds, Data

;*****************************Public*Routine***********************************
;This function performs the mapping of GDI scalable fonts.
;The caller passes in a variable that serves as the return value (success/fail)
;
;on Entry:
;	DS:	Data
;	  :SI	pPDeviceBlock
;on Exit:
;	AX:	low word of realized font's error term
;	DX:	handle to realized font
;	ES:DI	scalable font data base entry for realized font
;******************************************************************************

cProc	LoadScalableFontFile, <NEAR, PUBLIC>, <si, di>
	parmW	aFileName
	localV	pszSystemDir, PATH_LENGTH
cBegin
	assumes ds, Data

	mov	dx, hFontContext.lo
	mov	bx, hFontContext.hi
	mov	ax, dx
	or	ax, bx
	jz	@f
	cCall	FdCloseFontContext, <bx, dx>
	mov	hFontContext.lo, 0	;reset font context
	mov	hFontContext.hi, 0
	mov	wOrientation, -2	;reset FC cache
	mov	wFontIndex, -2
@@:
	mov	si, aFileName
	lea	di, pszSystemDir	;where to put "\" terminated sys dir str
	push	ss			;pass file name string to LoadFontFile
	push	di			;function further down the line
	test	si, 8000h		;is it an absolute path
	jnz	LFFIsRelativePath	;no

	or	si, 8000h		;make content of SI an atom
	mov	ax, PATH_LENGTH 	;AX: max length of obj we could get
	jmps	LFFGetFileName

LFFIsRelativePath:
	test	[wRasterizerEnabled], REGULAR_SETUP
	jnz	LFFSysDirOnly

	push	ss
	push	di
	push	PATH_LENGTH
	cCall	GetWindowsDirectory
	smov	es, ss
	mov	cx, -1
	sub	ax, ax
repne	scasb				;want to find length of string
	not	cx			;INCLUDING terminating NULL in CX
	dec	di			;ES:DI-->terminating NULL
	mov	al, '\'
	cmp	es:[di][-1], al 	;check if it's the root
	je	@f			;is fine as is
	stosw				;append \ and NULL
	inc	cx			;update our count as well
@@:
	dec	di			;ES:DI-->terminating NULL
	cCall	GDIGetAtomName, <si, ss, di, FILENAME_SIZE>
	push	0
	push	nLanguageCode
	cCall	FdLoadFontFile
	mov	bx, ax
	and	bx, dx
	inc	bx
	jnz	LFFHaveFontFileHandle

	lea	di, pszSystemDir
	push	ss
	push	di

LFFSysDirOnly:
	cCall	GetSysDirString
	mov	ax, FILENAME_SIZE
LFFGetFileName:
	cCall	GDIGetAtomName, <si, ss, di, ax>
	push	0			;make a DWORD
	push	nLanguageCode		;country code
ifndef	INTERNAL
	cCall	lpfnLoadFontFile
else
	cCall	FdLoadFontFile
endif
LFFHaveFontFileHandle:
	mov	bx, ax
	and	bx, dx
	inc	bx			;set ZR if error, NZ else
cEnd

IS_LARGE	equ 1
IS_SMALL	equ 2

cProc	MapScalableFont, <NEAR, PUBLIC>

	parmW	iKnownIndex
	parmW	pMagicalWeights
	parmD	lpTrans
	parmD	lpOutObj
	parmD	dwFontPenalty
	parmW	pMLFont
	parmW	pRetVal
	parmD	lBestValue
	parmW	pDC

	localW	pFEData
	localD	lpFEData
	localW	iLoop
	localW	iIndex
	localW	iMapIndex
	localW	nSubstHeight
	localD	dwEMinMapVal
	localW	hEFont
	localW	nTrialHeight
	localW	wFlags
	localW	nScaleX
	localV	LocalValues, %(size FontValues)
cBegin
	assumes ds, Data
	test	[wRasterizerEnabled],RASTERIZER_ENABLED
	jz	MSFNoEngineFont		;rasterzier not enabled
	mov	cx, [hEngineHeap]	;handle to FE data base
	jcxz	MSFNoEngineFont 	;No FE installed
	push	ds			;save our DS==Data
	assumes ds, nothing
        mov     ds, cx
        sub     bx, bx                  ;DS:BX-->FE DB header
        mov     pFEData, bx             ;save ptr to FE data base locally
	mov	di, pMLFont		;SS:DI-->map log font

	mov	cx, iKnownIndex 	;do we already know which font
	jcxz	@F			; we want?
	dec	cx			; was 1-based, need 0-based
	mov	iMapIndex,cx
	mov	lpFEData.sel,ds
	xor	ax,ax
	mov	nSubstHeight,ax
	mov	dwEMinMapVal.lo,ax
	mov	dwEMinMapVal.hi,ax
	pop	ds
	mov	si,pDC
	mov	si,ds:[si].pPDeviceBlock
	jmp	MSFEFontBetter

@@:	mov	cx, [bx].efhNumEntries	;CX: # of TT fonts installed
	jcxz	MSFNoEngineFonts	;don't scan FE if there are no fonts
	mov	iLoop, cx		;this will be our loop counter
	mov	iIndex, 0		;start with 1st font in data base
	add	bx, size EFontFEHeader	;DS:BX-->1st entry in FE data base
	mov	lpFEData.sel, ds	;save far ptr to 1st entry of FE Data
	mov	lpFEData.off, bx
	sub	ax, ax
	mov	LocalValues.fvInternalLeading, ax
	mov	ss:[di].mlfLogicalWidth, ax
	mov	ss:[di].mlfLogicalHeight, ax
	mov	ax, ss:[di].mlfWidth	;force zero error for width mapping
	mov	LocalValues.fvWidth, ax
	mov	ax, ss:[di].mlfHeight	;AX: map log font height

	and	ah, 0c0h		;AX: map log font width
	jz	MSFFixLogFont		;fail this call if ABS(mlfHeight) > 16k
	xor	ah, 0c0h
	jz	MSFFixLogFont
	errn$	MSFNoEngineFonts

MSFNoEngineFonts:
	pop	ds
	assumes ds, Data
MSFNoEngineFont:
	xor	ax,ax
	cwd				; no font chosen
	jmp	MSFExit

MSFBadEntry:
	inc	iLoop			;don't count this entry
	jmp	MSFENextIteration

MSFFixLogFont:
	smov	es, ds			;ES:BX-->1st entry in FE data base
	pop	ds			;restore DS to Data
	assumes ds, Data
	mov	dwEMinMapVal.hi, FONT_UNUSABLE_hi
	mov	dwEMinMapVal.lo, FONT_UNUSABLE_lo
	mov	cx, 3
MSFFixLogFontLoop:
	mov	al, ss:[di].mlfItalic
	neg	al
	sbb	al, al
	mov	ss:[di].mlfItalic, al
	inc	di
	loop	MSFFixLogFontLoop
	.errnz	mlfUnderline-mlfItalic-1
	.errnz	mlfStrikeOut-mlfUnderline-1
	sub	di, 3			;SS:DI-->maplogfont

MSFMapEngineFontLoop:
	cmp	es:[bx].efbSizeEM, 0	;is this a valid entry?
	jz	MSFBadEntry		;no.

	mov	ax,es:[bx].efbType	; embedding bits must match
	mov	ah,ss:[di].mlfClipPrecision
	and	ax,(CLIP_EMBEDDED SHL 8) OR PF_ENCAPSULATED
	xor	ah,al
	jnz	MSFENextIteration

	mov	LocalValues.fvHeight, 0
	mov	ax, word ptr es:[bx].efbItalic
	mov	word ptr LocalValues.fvItalic,ax
	.errnz	ftUnderline - ftItalic - 1
	.errnz	fvUnderline - fvItalic - 1
	.errnz	efbUnderline-efbItalic-1
	mov	al, es:[bx].efbStrikeOut
	mov	LocalValues.fvStrikeOut,al
	mov	ax, es:[bx].efbWeight
	mov	LocalValues.fvWeight, ax
	.errnz	efbType 		;ES:BX-->engine font data structure

; make the call to FontFit with the engine-realized font data

	push	pMLFont 		;pass near ptr to maplogfont
	push	es			;pass e-font candidate
	push	bx
	lea	ax,LocalValues
	push	ax			;pass near ptr to localvalues
	push	1			;is like device font
	push	0			; not scalable in raster-sense

	push	[si].PhysGDIInfo.dpText
	push	[si].PhysGDIInfo.dpAspectX
	push	[si].PhysGDIInfo.dpAspectY

	push	0			; meaningless PFT index (0)

	push	pMagicalWeights 	;pass near ptr to magical weights
	push	dwEMinMapVal.hi 	;pass currently smallest error term
	push	dwEMinMapVal.lo

ifdef	JAPAN 	; for NEC
	mov	bx,pDC
	push    word ptr [bx].dcMapperFlags.2
	push    word ptr [bx].dcMapperFlags.0
endif
	cCall	FontFit			; DX:AX = weighting

	cmp	dx, dwEMinMapVal.hi	;compare result from this iteration
	ja	MSFENextIteration	;to the best error term we had so far
	jb	MSFEUpdateMinMapVal	;and update this error term if needed

	cmp	ax, dwEMinMapVal.lo
	jae	MSFENextIteration
MSFEUpdateMinMapVal:
	mov	dwEMinMapVal.lo, ax	;update min error term
	mov	dwEMinMapVal.hi, dx
	mov	bx, iIndex		;keep index to that font as well
	mov	iMapIndex, bx
	mov	bx, LocalValues.fvHeight
	mov	nSubstHeight, bx
	or	ax, dx
	jz	MSFHaveExactMatch
MSFENextIteration:
	inc	iIndex
	les	bx, lpFEData		;ES:BX-->FE data base
	add	bx, size EFontBasicData ;get next font
	mov	lpFEData.off, bx	;save offset to this font
	dec	iLoop
	jz	@F
	jmp	MSFMapEngineFontLoop
@@:

;At this point we have found the engine font that fits the given log font the
;best.	Now let's compare the error term for the best scalable font to the
;error term of the best matching raster font.  Should the engine font turn
;out to be the best font tested so far, we'll chose it and lastly check the
;device font, if there is any.

	mov	ax, dwEMinMapVal.lo
	mov	dx, dwEMinMapVal.hi	;DX:AX: error term of best EFont
	cmp	dx, FONT_UNUSABLE_hi	;check if valid
	je	MSFGDIFontBetter_10
MSFHaveExactMatch:
	add	ax, dwFontPenalty.lo	;add extra mapping bias
	adc	dx, dwFontPenalty.hi

	cmp	dx, lBestValue.hi
	ja	MSFGDIFontBetter_10
	jb	MSFEFontBetter
	cmp	ax, lBestValue.lo
	jb	MSFEFontBetter
MSFGDIFontBetter_10:
	jmp	MSFGDIFontBetter

MSFSetLogFontHeight:
	mov	ax, nSubstHeight
	mov	ss:[di].mlfHeight, ax	;adjust height to minPPEM of font
	jmps	MSFHaveHeight

MSFEFontBetter:

;Now we need to realize the font we just selected.  If that fails return an
;error.  Start out by computing the scalable font data base entry of the font
;to be realized.  Then, if there is a non-default width, scale raserization
;in X to perform necessary stretching or shrinking.  This way the caching
;algorithm already in place can distinguish this font from a font that has
;the same dimensions except that is also has default width.

	mov	ax, size EFontBasicData
	mul	iMapIndex
	add	ax, size EFontFEHeader
	add	ax, pFEData		;AX: offset to FE data base entry to
	mov	lpFEData.off, ax	; realize.  Save this offset

	cmp	nSubstHeight, 0 	;is this font smaller than minPPEM?
	jnz	MSFSetLogFontHeight	;yes.  Need to patch MapLogFont
MSFHaveHeight:				;always come through here.
	assumes ds, Data
	les	bx, lpFEData		;ES:BX-->FE DB entry of font to realize
	mov	ax, es:[bx].efbHff.lo	;check if Hff present
	or	ax, es:[bx].efbHff.hi
	jnz	MSFHaveHff

	cCall	LoadScalableFontFile, <es:[bx].efbFileNameAtom>
	jz	MSFGDIFontBetter_10	;check if error occured
	les	bx, lpFEData
	mov	es:[bx].efbHff.lo, ax	;save handle to scalable font file
	mov	es:[bx].efbHff.hi, dx

public	MSFHaveHff
MSFHaveHff:
	mov	ax, ss:[di].mlfHeight	;SS:DI-->map log font
	cwd				;compute absolute value of font log
	xor	ax, dx			; font height
	sub	ax, dx
	inc	dx			;if ppEm: DX==0, else DX==1
	jz	MSFHaveppEm_10

	cCall	CheckVdmx		;AX: cell height
	mov	cx, ax			;DX: YMax, AX: ppEm
	or	cx, dx			;check if successful
	jnz	MSFHaveppEm

	mov	wFlags, 0
	push	ss:[di].mlfHeight	;no VDMX.  convert cell height
	push	es:[bx].efbSizeEM
	push	es:[bx].efbPixHeight
	cCall	MulDiv			;AX: trial ppEm
	mov	cx, ax			;CX: trial ppEm
MSFTrialppEm:
	push	cx			;save trial ppEm
	mov	ax, cx
	neg	ax			;AX: -ppEm
	cCall	CheckVdmx		;DX: yMax, AX: yMin
	pop	cx			;restore registers
	add	ax, dx			;AX: cell height
	jnz	MSFCheckThisSize

	push	cx
	push	es:[bx].efbAscent
	push	es:[bx].efbSizeEM
	cCall	MulDiv			;AX: Ascent[p]
	mov	nTrialHeight, ax	;save value of Ascent
	push	cx
	mov	ax, es:[bx].efbPixHeight
	sub	ax, es:[bx].efbAscent
	push	ax
	push	es:[bx].efbSizeEM
	cCall	MulDiv			;AX: Descent[p]
	add	ax, nTrialHeight	;AX: scaled Height
MSFCheckThisSize:
	cmp	ax, ss:[di].mlfHeight	;compare to given height
	je	MSFSetppEm		;match; have ppEm in CX
	ja	MSFTooLarge

	test	wFlags, IS_LARGE	;was trial ppEm too large last time?
	jnz	MSFSetppEm		;yes. this is the right ppEm then
	inc	cx			;increment trial ppEm
	mov	wFlags, IS_SMALL
	jmps	MSFTrialppEm

MSFHaveppEm_10:
	jmps	MSFHaveppEm

MSFTooLarge:
	dec	cx			;decrement trial ppEm
	test	wFlags, IS_SMALL	;was trial ppEm too small last time?
	jnz	MSFSetppEm		;yes.  This is the right ppEm then

	mov	wFlags, IS_LARGE
	jmps	MSFTrialppEm


MSFBadWidth:				;we get here in case of bogus log width
	mov	ss:[di].mlfWidth, 0	;patch up bad width to 0.
	jmp	MSFHaveScaleFactor

MSFSetppEm:
	mov	ax, cx

MSFHaveppEm:				;AX: ppEm
	mov	cx, ax			;patch mlfHeight to contain -ppEm
	neg	cx
	mov	ss:[di].mlfHeight, cx

	mov	nScaleX, UNITY
	cmp	ss:[di].mlfWidth, 0	;assume default width is requested
	jz	MSFHaveScaleFactor

	arg	<es:[bx].efbSizeEM,[si].PhysGDIInfo.dpLogPixelsY>
	cCall	MulDiv, <[si].PhysGDIInfo.dpLogPixelsX>
	neg	cx			;CX: ppEm
	cCall	MulDiv, <es:[bx].efbAvgWidth, cx, ax>
	mov	cx, ax			;CX: default width in device units
	jcxz	MSFBadWidth		;*very* skinny font.  Nothing we can do

; 12 jan 92 DNW added for pagemaker bug fix
	mov	ax, dwEMinMapVal.lo	;now it's time to take care of
	test	ax, SYNTHBOLD		;embolding, underline and strikeout
	jz	@F			;simulations.
	dec	ss:[di].mlfWidth
@@:
	mov	ax, UNITY
	mul	ss:[di].mlfWidth	;DX:AX: UNITY[8.8]*log width
	cmp	dx, cx			;check for excessively large values
	jae	MSFBadWidth
	mov	bx, cx			;log font width over default width
	shr	cx, 1			;this needs to be done in this order
	add	ax, cx			;to account for rounding errors!
	adc	dx, 0
	div	bx			;AX: width scaling factor in 8.8
	or	ax, ax			;is it zero (bad case)
	jz	MSFBadWidth		;yes.  Reset to default width
	mov	nScaleX, ax		;save locally

ifdef	IDEBUG
	cmp	ax, UNITY
	je	bp_here
        DebugErr DBF_WARNING, "Non-unity width scaling"
bp_here:
endif

MSFHaveScaleFactor:
	push	ss			;pass map log font
	push	di
	push	lpFEData.sel		;pass far ptr to DB entry to realize
	push	lpFEData.off
	push	lpTrans.sel		;pass far ptr to font transform to fill
	push	lpTrans.off
	push	lpOutObj.sel		;output object or NULL
	push	lpOutObj.off
	push	[si].PhysGDIInfo.dpLogPixelsX
	push	[si].PhysGDIInfo.dpLogPixelsY
	push	iMapIndex		;FE DB index of font
	push	[si].PhysGDIInfo.dpSpotSizeX.hi
	push	[si].PhysGDIInfo.dpSpotSizeX.lo
	push	[si].PhysGDIInfo.dpSpotSizeY.hi
	push	[si].PhysGDIInfo.dpSpotSizeY.lo
	push	nScaleX 		;pass scale factor in X
	cCall	RealizeEngineFont
	or	ax, ax			;did realization succeed?
	jz	MSFGDIFontBetter	;no.  use GDI font

	mov	hEFont, ax		;save handle to EFont we just realized
	mov	bx, pRetVal		;SS:BX-->callers return value variable
	mov	ss:[bx], ENGINE_FONT	;return PFT index for engine font
MSFGDIFontBetter:
	les	di, lpFEData		;ES:DI-->EFont structure
	add	di, (efbType-pfType)	;bias ptr as if PFT entry
	mov	dx, hEFont		;DX: handle to engine font we realized
	mov	ax, dwEMinMapVal.lo	;AX: low word of error term of realized
	and	ax, not SynthItalic	; font.  Do our own simulations
MSFExit:
cEnd

cProc	CheckVdmx, <NEAR, PUBLIC>
cBegin	<nogen>
	cmp	ss:[di].mlfEscapement, 0
	jne	CVExit
	push	es:[bx].efbHff.hi
	push	es:[bx].efbHff.lo
	push	[si].PhysGDIInfo.dpLogPixelsX
	push	[si].PhysGDIInfo.dpLogPixelsY
	push	ax
	cCall	Em2FontHeight
	les	bx, lpFEData
	ret
CVExit:
	sub	ax, ax
	cwd
	ret
cEnd	<nogen>

;*****************************Public*Routine***********************************
;This function is part of the DDI for scalable font support through GDI at the
;device driver level.
;This routine is used to create (realize) a device font look alike that can
;later be used to set font contexts and download glyphs.  Note:  This
;function performs font mapping using FontFit.
;******************************************************************************

cProc	EngineRealizeFont, <FAR, PUBLIC,EXPORTED>, <si, di>
	parmD	lpLogFont
	parmD	lpTextTransform
	parmD	lpFont

	localW	wRetVal
	localW	pPDeviceInfo
	localW	pDC
	localV	MapLogFnt, %(size MapLogFont)
	localV	MapWeights, %(NUM_WEIGHTS * 4)
cBegin
	assumes ds, Data
	sub	ax, ax
	mov	cx, [hEngineHeap]	;is FE installed and ready?
	jcxz	ERFErrorExit		;no.  Just exit now.
	les	di, lpLogFont		;ES:DI-->log font to realize
	cmp	es:[di].lfFaceName, al	;is there a non-null facename?
	jnz	@F
        cmp	es:[di].lfHeight, ax
	jz      ERFErrorExit		;no.  Exit
;	.errnz	lfFaceName-mlfFaceAtom	;assume log font and map log font are
	.errnz	lfHeight-mlfHeight	; the same WRT those offsets.
@@:	cmp	lpFont.sel, ax		;need to realize for real?
	jnz	ERFRealize		;yes

; need to determine if we can realize at all.  if we have any fonts
; we can, otherwise no can do.

;!!!!!! removed due to incompatibility with some pscript stuff
if 0
        mov     es,cx
        sub     bx,bx                   ;DS:BX-->FE DB header
	mov	si,es:[bx].efhNumEntries
	mov	ax,si			; AX = number of fonts in table
	or	ax,ax
	jz	ERFErrorExit		; indeed, no fonts
endif
	mov	ax, size ERealizedFont	; there are fonts --> we can realize
ERFErrorExit:
	jmp	ERFExit

IF SLIME

fool:	enter	0D8h,0
	push	ds
	mov	ds,ax
	push	si
	push	di
	sub	ax,ax
FOOL_LENGTH	equ	$ - fool

ENDIF
	
ERFRealize:

IF SLIME
	push	di
	push	si
	push	ds
	smov	ds,cs
	smov	es,cs
	mov	si,offset fool
	mov	di,offset EngineRealizeFont + 3
	mov	cx,FOOL_LENGTH
	cld
	rep	cmpsb
	jz	@F
	pop	ds
	cCall	PrestoChangoSelector,<cs,scratchsel>
	push	ds
	smov	ds,cs
	mov	es,ax
	mov	si,offset fool
	mov	di,offset EngineRealizeFont + 3
	mov	cx,FOOL_LENGTH
	rep	movsb

@@:	pop	ds
	pop	si
	pop	di

		
ENDIF
	assumes ds, Data
	mov	ax, lpLogFont.off
	add	ax, lfFaceName		;AX: offset to face name in log font
	cCall	GDIFindAtom, <seg_lpLogFont, ax>
	push	ds			;save our DS==Data
	smov	es, ss			;its time to create a map log font
	lds	si, lpLogFont		;DS:SI-->original log font
	assumes ds, nothing
	lea	di, MapLogFnt		;ES:DI-->map log font
	mov	cx, (lfFaceName-lfHeight) shr 1
rep	movsw
if ((lfFaceName-lfHeight) and 1)
	movsb
endif
	pop	ds
	assumes ds, Data
	add	di,LF_TT_FACESIZE
	stosw				;store face name atom
	.errnz	mlfFaceAtom-(lfFaceName+LF_TT_FACESIZE)
	cCall	GetSubstituteNameAtom
;	mov	bx, MS_Serif_atom	; this commented out hack is for
;	mov	dx, TNR_atom		;  forcing silly device drivers
;	cmp	ax, Tms_Rmn_atom	;  to do the right thing but i
;	jz	ERF_hum			;  need a bit more cooperation
;	cmp	ax, TmsRmn_atom		;  than i'm liable to get right now
;	jz	ERF_hum
;	cmp	ax, Helv_atom
;	jnz	ERF_no_foolin
;	mov	bx, MS_Sans_Serif_atom
;	mov	dx, Arial_atom
;ERF_hum:
;	cmp	cx, bx
;	jnz	ERF_no_foolin
;	mov	cx, dx
;ERF_no_foolin:
	sub	ax, ax
	stosw				;don't care about logical height and
	stosw				; width
	mov	ax, cx
	stosw			       	;store substitute face atom
	.errnz	mlfLogicalHeight-mlfFaceAtom-2
	.errnz	mlfLogicalWidth-mlfLogicalHeight-2
	.errnz	mlfSubstAtom-mlfLogicalWidth-2
	mov	wRetVal, ax		;initialize return value variable
	mov	bx, [hCurrentDC]
	or	bx, bx			;check for null hCurrentDC
	je	ERFErrorExit		;no DC--fail this call AX is zero

	LMHtoP	bx			;DS:BX-->currentDC
	mov	ax, [bx].pPDeviceBlock
	mov	pPDeviceInfo, ax	;DS:AX-->PDevice's GDIINFO block
	mov	pDC, bx
	lea	cx, MapWeights		;SS:CX-->local mapper weights
	push	0			;1st argument for MapScalableFont
	push	cx			;2nd argument for MapScalableFont
	cCall	SetMapperWeights, <bx, ss, cx>
	lea	bx, MapLogFnt
	lea	cx, wRetVal
	push	lpTextTransform.sel
	push	lpTextTransform.off
	push	lpFont.sel
	push	lpFont.off
	push	0
	push	0
	push	bx
	push	cx
	push	07fffh			;previously best value.hi
	push	0ffffh			;previously best value.lo
	push	pDC
	mov	si, pPDeviceInfo	;DS:SI-->PDevice's GDIINFO block
	cCall	MapScalableFont 	;DX: retval from RealizeEngineFont
	mov	ax, wRetVal		;AX: zero (fail) or ENGINE_FONT
	cmp	ax, ENGINE_FONT 	;did realize succeed?
	jne	ERFExit 		;no.  Exit with error set
	les	di, lpFont		;need to patch type of font realized
	mov	byte ptr es:[di].dfType, PF_ENGINE_TYPE

	imul	bx,es:[di].erEFontIndex,SIZE eFontBasicData
	mov	cx,MapLogFnt.mlfSubstAtom
	push	dx
	push	es
	mov	es,hEngineHeap
	cmp	cx,es:[bx][+ SIZE EFontFEHeader].efbFamilyAtom
	jz	@F
	cmp	cx,es:[bx][+ SIZE EFontFEHeader].efbFaceAtom
	jnz	ERFERF

@@:
	pop	es
	push	es
	push	MapLogFnt.mlfFaceAtom
	push	es
	mov	bx, es:[di].erFace.lo
	add	bx, di
	push	bx
	push	LF_FACESIZE_FENG
	cCall	GDIGetAtomName ;,<MapLogFnt.mlfFaceAtom, cx, erFaceName, LF_FACESIZE_FENG>

ERFERF:	pop	es
	pop	dx
	test	es:[di].erFlags, ROTATED
	jz	ERFDone 		;not rotated-->we're done
	mov	bx, pDC 		;DS:BX-->DC
	mov	bx, [bx].pPDeviceBlock	;DS:BX-->PhysGDIINFO
	test	[bx].PhysGDIINFO.dpCaps1, C1_TT_CR_ANY
	jnz	ERFDone 		;device will do all the work.
	mov	bx, lpLogFont.off	;SS:BX-->log font
	mov	cx, word ptr ss:[bx].lfUnderline
	jcxz	ERFDone 		;no underline or strikeout
	.errnz	lfStrikeOut-lfUnderline-1
	les	di, lpTextTransform	;ES:DI-->font X form
	or	cl, cl			;need to perform underline sims?
	jz	@f			;no
	or	es:[di].ftAccelerator, TC_UA_ABLE
@@:
	or	ch, ch			;need to perform strikeout sims?
	jz	ERFDone 		;no
	or	es:[di].ftAccelerator, TC_SO_ABLE
ERFDone:
	mov	ax, dx
ERFExit:
	cwd				;DX:AX size of EFont to realize
cEnd

cProc	EngineGetCharWidth, <FAR, PUBLIC,EXPORTED>, <si>
	parmD	lpEFont
	parmW	nFirst
	parmW	nLast
	parmD	lpWidths
cBegin
	assumes ds, Data
	lds	si, lpEFont		;DS:SI-->engine font
	assumes ds, nothing
	mov	ax, [si].erhPFont	;check if we already have a PFont
	or	ax, ax
	jnz	ECWHavePFont
ECWMakePFont:
	cCall	MakePFont, <ds, si>	;resets erFlags as well
	or	ax, ax			;did we get a PFont?
	jz	ECWExit 		;no.

	push	ax			;pass args to GlobalReAlloc
	push	0
	push	0
	push	GMEM_MODIFY or GMEM_DISCARDABLE or GMEM_MOVEABLE
	cCall	GlobalUnlock, <ax>	;unlock PFont object.
	cCall	GlobalReAlloc		;args already on stack
	jmps	ECWReallyHavePFont
ECWHavePFont:
	cCall	GlobalFlags, <[si].erhPFont>
	test	ax, GMEM_DISCARDED
	jz	ECWReallyHavePFont

	cCall	GlobalFree, <[si].erhPFont>
	mov	[si].erhPFont, 0
	jmps	ECWMakePFont

ECWReallyHavePFont:			;DX:AX-->PFont; ptr is not needed here
	sub	ax, ax			;need a lot of zeros
	farPtr	lpNull, ax, ax
	cCall	EngineCharWidth,<lpNull,lpWidths,nFirst,nLast,ds,si,lpNull,lpNull>
ECWExit:
cEnd
sEnd	nres

;----------------------------------------------------------------------------;
sBegin	Code
assumes cs, Code

;*******************************Public*Routine*********************************
;This function is called from a device driver to draw a string of characters
;directly into a driver supplied bitmap.
;To make all of this work we need to patch the DC to select the bitmap
;that is passed in for this call to be the current PDevice.
;******************************************************************************

cProc	EngineExtTextOut, <FAR, PUBLIC,EXPORTED>, <si>
	parmW	hDC
	parmD	lpPhysDevice
	parmW	wX
	parmW	wY
	parmD	lpClipRect
	parmD	lpString
	parmW	wCount
	parmD	lpEFont
	parmD	lpDrawMode
	parmD	lpFontXform
	parmD	lpDx
	parmD	lpOpaqueRect
	parmW	wOptions

	localD	lpSavePDevice
	localB	bDCSaveFlags
cBegin
	assumes ds, Data
	les	bx, lpEFont		;ES:BX-->engine realized font
	cCall	DoPFontStuff		;create PFont if it doesn't exist already
	or	ax, ax			;do we have a PFont?
	jz	ETOExit_10		;no
	mov	bx, hDC
	LMHtoP	si, bx			;DS:SI-->pDC
	cmp	wCount, 0		;if count<0 then just get basic text
	jge	ETODoTheWork		;extent
	neg	wCount
	cCall	EngineGetBasicExtentFar, <si, lpString, lpDx, wCount>
ETOExit_10:
	jmps	ETOExit

ETODoTheWork:
	mov	ax, lpPhysDevice.off	;patch DC as if passed in bitmap is
	mov	dx, lpPhysDevice.sel	;current PDevice
	xchg	[si].lpPDevice.off, ax
	xchg	[si].lpPDevice.sel, dx
	mov	lpSavePDevice.sel, dx
	mov	lpSavePDevice.off, ax
	mov	al, [si].DCFlags	;get current DC flags
	mov	bDCSaveFlags, al
	or	[si].DCFlags, DCisMem
	arg	<bx,lpPhysDevice,si,wX,wY,lpClipRect,lpString,wCount>
	arg	<lpDrawMode,lpFontXform,lpDx,lpOpaqueRect,wOptions>
	cCall	EngineExtTextOutI
	mov	dx, lpSavePDevice.sel	;restore PDevice in DC to its original
	mov	ax, lpSavePDevice.off	;value
	mov	[si].lpPDevice.off, ax
	mov	[si].lpPDevice.sel, dx
	mov	al, bDCSaveFlags	;restore proper DC flags
	mov	[si].DCFlags, al
ETOExit:
cEnd

sEnd	Code
end
