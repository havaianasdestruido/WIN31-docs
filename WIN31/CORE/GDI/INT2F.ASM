title	Windows idle thread processing
if1
%out	Idle Thread Processing and Management
endif

.xlist
include cmacros.inc
include gditype.inc
include gdimacro.inc
include gdifeng.inc
include gdimem.inc
.286p
.list

GET_VECT	equ 35h
SET_VECT	equ 25h
INT_2F		equ 2fh
IDLE_TOKEN      equ 1689h

; No idle thread, if the idle thread is set, be sure to change the def file

IDLE_THREAD=0

DirFileHeader	struc
    dfhSizeHeader   dw	0
    dfhNumEntries   dw	0
    dfhFlags	    dd	0
DirFileHeader	ends

DirFileEntry	struc
    dfeFileName     db	12 dup(0)
    dfeResX	    dw	0
    dfeResY	    dw	0
    dfeFaceName     db	32 dup(0)
DirFileEntry	ends

DirTableEntry	struc
    dteEntry	    db	(size DirFileEntry) dup(0)
    dteFlags	    dw	0
DirTableEntry	ends

WidthFileHeader struc
    wfhSizeHeader   dw	0
    wfhFlags	    dd	0
    wfhResX	    dw	0
    wfhResY	    dw	0
    wfhFaceName     db	32 dup(0)
WidthFileHeader ends

externFP    _lopen			;in KERNEL
externFP    _lread
externFP    _lwrite
externFP    _llseek
externFP    _lclose
externFP    GlobalAlloc
externFP    GlobalReAlloc
externFP    GlobalLock
externFP    GlobalUnlock
externFP    GlobalFree

externFP    GetSysDirStringFar		;in FONTENG1.ASM

sBegin  Data

if      IDLE_THREAD

GlobalD lpfnPrevHandler, 0

endif

GlobalW hFile, -1
externW wRasterizerEnabled
sEnd	Data

if      IDLE_THREAD

createSeg   _TRUETYPE, TTSeg, byte, public, CODE
sBegin	TTSeg

assumes cs, TTSeg

public	IdleThreadProc
IdleThreadProc	proc far
	assumes ds, nothing
	sub	sp, 4			;where to put far ret address
	push	ds			;save current DS
	push	bp			;will use BP
	push	dx			;will use DX as well
	mov	bp, sp			;SS:BP-->where to put addr of next proc
	add	bp, 6			;in this chain
	mov	dx, DataBASE
	mov	ds, dx
	assumes ds, Data
	mov	dx, lpfnPrevHandler.off ;store address of next function in
	mov	[bp], dx		;chain on stack such that a simple
	mov	dx, lpfnPrevHandler.sel ;retf will go to that function
	mov	[bp][2], dx

	cmp	ax, IDLE_TOKEN		;is it actually an idle thread we're
	jne	ITPExit 		;looking at?

	cCall	RealIdleThreadProc	;Do our thing
	mov	ax, IDLE_TOKEN		;restore AX
ITPExit:
	pop	dx
	pop	bp
	pop	ds
	assumes ds, nothing
	ret				;go to next guy in this chain
IdleThreadProc	endp

cProc	RealIdleThreadProc, <NEAR, PUBLIC>
cBegin

cEnd

sEnd	TTSeg

endif

createSeg _INIT, FontEngineInit, byte, public, CODE
sBegin	FontEngineInit
assumes cs, FontEngineInit
assumes ds, Data

szWidthDirFile	    db	'__GDIScl.dir', 0
WIDTHDIRFILELEN     equ $-offset szWidthDirFile

pInitDirFileHeader  dw	8, 0, 0, 0

cProc	TapIdleThread, <NEAR, PUBLIC>
	localW	pFileName
	localW	iLoop
	localW	hDirFile
	localW	hWidthDir
	localD	lpWidthDir
	localW	hWidthFileHandle
	localW	wFlag1
	localV	pDirFile, PATH_LENGTH
	localV	pDirFileHeader, %(size DirFileHeader)
	localW	pWidthFileHeader, %(size WidthFileHeader)
cBegin
	assumes ds, Data
	cld
	lea	di, pDirFile		;first get "\" terminated sys dir string
	push	di			;save ptr to start of string
	cCall	GetSysDirStringFar	;ES:DI-->terminating NULL in sys dir str
	pop	bx			;SS:BX-->file name
	mov	pFileName, di		;save offset to where to put file name
	mov	si, FontEngineInitOFFSET szWidthDirFile
	mov	cx, WIDTHDIRFILELEN / 2
rep	movs	word ptr es:[di], word ptr cs:[si]
if	(WIDTHDIRFILELEN and 1)
	movs	byte ptr es:[di], byte ptr cs:[si]
endif
	mov	ax, OF_READWRITE	;open width file dir file
	cCall	_lopen, <ss, bx, ax>
	cmp	ax, -1
	jz	TITErrorExit_00

	mov	hDirFile, ax		;save handle to dir file locally
TITGetDirFileHeader:
	lea	bx, pDirFileHeader	;read dir file header now
	mov	cx, size DirFileHeader
	cCall	_lread, <ax, ss, bx, cx>
	cmp	ax, -1
	jz	TITErrorExit_01

	or	ax, ax
	jnz	TITHaveDirFileHeader
	mov	ax, FontEngineInitOFFSET pInitDirFileHeader
	mov	cx, size DirFileHeader
	cCall	_lwrite, <hDirFile, cs, ax, cx>
	sub	ax, ax			;reset file ptr to beginning of file
	cwd
	mov	bx, SEEK_BEG
	cCall	_llseek, <hDirFile, dx, ax, bx>
	mov	ax, hDirFile
	jmps	TITGetDirFileHeader

TITErrorExit_00:
	jmp	TITErrorExit_0

TITDirFileVerified_0:
	jmp	TITDirFileVerified

TITErrorExit_01:
	jmp	TITErrorExit_1

TITHaveDirFileHeader:
	mov	wFlag1, 0		;initially, no flags are set
	mov	cx, pDirFileHeader.dfhNumEntries
	jcxz	TITDirFileVerified_0	;zero entries, no verification needed

	mov	iLoop, cx		;save # of entries in dir file
	mov	ax, size DirTableEntry
	mul	cx			;DX:AX-->amount of mem to store all enties
	add	ax, size DirFileHeader	;want to store header as well
	mov	cx, GMEM_SHARE+GMEM_MOVEABLE
	cCall	GlobalAlloc, <cx, dx, ax>
	or	ax, ax
	jz	TITErrorExit_01

	mov	hWidthDir, ax		;save handle to mem block for width file
	cCall	GlobalLock, <ax>	; directory
	add	ax, size DirFileHeader	;first fill in entries, then header
	mov	lpWidthDir.sel, dx	;save far ptr
	mov	lpWidthDir.off, ax
	mov	si, size DirFileEntry	;the # of bytes to read
	mov	di, hDirFile		;need that handle a lot
TITReadDirLoop:
	cCall	_lread, <di, lpWidthDir, si>
	cmp	ax, -1
	je	TITErrorExit_2
	add	lpWidthDir.off, size DirTableEntry
	dec	iLoop
	jnz	TITReadDirLoop

	mov	ax, pDirFileHeader.dfhNumEntries
	mov	iLoop, ax		;restore value of iLoop
	cCall	_lclose, <di>
	mov	wFlag1, WIDTH_HAVE_STD_SIZE
	push	ds			;save our Data selector
	lds	si, lpWidthDir		;DS:SI-->width file dir
	.errnz	dfeFileName		;DS:SI-->1st file name in dir
	.errnz	dteEntry
TITVerifyLoop:
	mov	cx, dfeResX-dfeFileName ;want to copy file name
	smov	es, ss
	mov	di, pFileName
	mov	bx, si
TITAppendFileNameLoop:
	lodsb				;append file name to path name string
	stosb
	neg	al
	jz	TITHaveFullName
	loop	TITAppendFileNameLoop
	sub	ax, ax			;make sure there is a terminating NULL
	stosb				;need terminating NULL
TITHaveFullName:
	mov	si, bx
	mov	ax, OF_READ		;AX: read-write flag
	lea	bx, pDirFile		;SS:BX-->full qualified path to file
	cCall	_lopen, <ss, bx, ax>
	cmp	ax, -1
	jnz	TITFileOpened

TITReallyBadWidthFile:
	inc	ax			;AX: 0
	mov	[si].dfeResX, ax	;blow away res X and Y to mark bad file
	mov	[si].dfeResY, ax
	add	si, size DirTableEntry
	jmps	TITNextIteration

TITBadWidthFile:
	mov	[bx][+2], ax		;resolution doesn't match so mark this
	mov	[bx], ax		;entry as "don't use"
	mov	dx, WIDTH_HAVE_STD_SIZE ;don't want to screw up our flags
TITGoodWidthFile:
	and	wFlag1, dx		;this is our check for std sizes
	lea	si, [bx][(size DirTableEntry)-dfeResX]
	cCall	_lclose, <hWidthFileHandle>
TITNextIteration:
	dec	iLoop
	jnz	TITVerifyLoop
	jmp	TITDirFileVerified

TITErrorExit_2: 			;some error exit vectors
	cCall	GlobalUnlock, <hWidthDir>
	cCall	GlobalFree, <hWidthDir>
TITErrorExit_1:
	cCall	_lclose, <hDirFile>
TITErrorExit_0:
	sub	ax, ax			;show failure to hook idle thread
	jmp	TITExit 		;get out of here

TITFileOpened:
	mov	hWidthFileHandle, ax	;save handle to width file locally
	mov	cx, size WidthFileHeader
	lea	di, pWidthFileHeader	;SS:DI-->where to put width file header
	cCall	_lread, <ax, ss, di, cx>
	cmp	ax, -1
	je	TITReallyBadWidthFile

	mov	ax, pWidthFileHeader.wfhFlags.lo
	mov	[si].dteFlags, ax	;copy low word of flags into table
	sub	ax, ax
	smov	es, ss			;ES:DI-->width file header
	add	di, wfhResX		;ES:DI-->res X in width file
	add	si, dfeResX		;DS:SI-->res X in dir file entry
	mov	bx, si
	cmpsw				;compare resolution in X
	jne	TITBadWidthFile
	.errnz	(dfeResY-dfeResX)-(wfhResY-wfhResX)
	cmpsw				;compare resolution in Y
	jne	TITBadWidthFile
	mov	cx, (size DirFileEntry)-dfeFaceName
	push	di			;save ptr to dest string
	.errnz	(dfeFaceName-dfeResY)-(wfhFaceName-wfhResY)
repne	scasb				;first find terminating NULL
	neg	cx
	add	cx, (size DirFileEntry)-dfeFaceName
	pop	di			;restore ptr to start of face name
repe	cmpsb				;compare the two strings
	cmp	[si][-1], al		;must be NULL
	jne	TITBadWidthFile
	mov	dx, pWidthFileHeader.wfhFlags.lo
	and	dx, WIDTH_HAVE_STD_SIZE
	jcxz	TITGoodWidthFile	;strings match
	jmp	TITBadWidthFile 	;strings don't match

TITSkipEntry:
	dec	cx			;update loop counter
	jcxz	TITReallocDirTable	;done?	shrink table now
	mov	bx, size DirTableEntry
	lea	si, [di][bx]		;DS:SI-->subsequent entry in table
	mov	ax, bx
	mov	bx, di			;save ptr where next entry will be
	mul	cx			;AX: # of bytes to move
	shr	ax, 1			;AX: # of words to move
	.errnz	(size DirTableEntry) and 1
	xchg	ax, cx			;CX: # of words to move, AX: loop count
rep	movsw				;compact table
	xchg	ax, cx			;AX: zero, CX: loop count
	mov	di, bx			;DS:DI-->next entry
	jmps	TITCompactDirLoop

TITErrorExit_3:
	cCall	GlobalUnlock, <hWidthDir>
TITErrorExit_4:
	cCall	GlobalFree, <hWidthDir>
	jmps	TITErrorExit_0

TITDirFileVerified:
	smov	es, ds
	mov	di, lpWidthDir.off	;DS:DI-->width file dir
	mov	cx, pDirFileHeader.dfhNumEntries
	sub	ax, ax			;need to compare things to zero a lot
	mov	iLoop, ax		;Want to store # of actual entries here
TITCompactDirLoop:
	cmp	[di].dfeResX, ax	;is resolution valid?
	je	TITSkipEntry		;no.  Go overwrite this entry
	add	di, size DirTableEntry	;get ready to check next entry
	inc	iLoop			;one more valid entry
	loop	TITCompactDirLoop	;do entire table

TITReallocDirTable:
	pop	ds			;restore DS to Data
	assumes ds, Data
	mov	cx, iLoop		;CX: # of valid entries
	jcxz	TITErrorExit_3		;no entries left-->no can do
	cmp	cx, pDirFileHeader.dfhNumEntries
	je	TITSizeOkay		;all entries valid? Size is fine as is!

	mov	si, cx			;save # of actual entries in SI
	mov	di, hWidthDir
	cCall	GlobalUnlock, <di>
	mov	ax, size DirTableEntry
	mul	si
	add	ax, size DirFileHeader
	cCall	GlobalReAlloc, <di, dx, ax, GMEM_SHARE+GMEM_MOVEABLE>
	or	ax, ax
	je	TITErrorExit_4		;this should NEVER happen

	mov	hWidthDir, ax
	cCall	GlobalLock, <ax>
	add	ax, size DirFileHeader
	mov	lpWidthDir.off, ax
	mov	lpWidthDir.sel, dx
TITSizeOkay:
	les	di, lpWidthDir		;ES:DI-->width directory entries
	mov	ax, size DirFileHeader
	sub	di, ax			;ES:DI-->header of width dir block
	stosw				;save size of header
	.errnz	dfhSizeHeader
	mov	ax, iLoop		;save number of actual entries
	stosw
	.errnz	dfhNumEntries-dfhSizeHeader-2
	mov	ax, wFlag1		;save "have standard sizes" flag
	stosw
	sub	ax, ax			;there are no other flags to set (yet)
	stosw				;set flags to zero.
	.errnz	dfhFlags-dfhNumEntries-2
	cCall	GlobalUnlock, <hWidthDir>

if      IDLE_THREAD

	push	ds			;save our DS
	mov	ax, (GET_VECT shl 8)+INT_2F
	cli				;disable interrupts
	int	21h			;get current INT 2F handler
	mov	lpfnPrevHandler.sel, es ;save in our data segment
	mov	lpfnPrevHandler.off, bx

	mov	dx, TTSegOFFSET IdleThreadProc
	mov	ax, TTSegBASE
	mov	ds, ax			;DS:DX-->handler we want to add to chain
	assumes ds, TTSeg
	mov	ax, (SET_VECT shl 8)+INT_2F
	int	21h			;add our handler to chain
	pop	ds			;restore DS
	assumes ds, Data
        sti                             ;turn interrupts back on

endif

	mov	ax, 1			;sweet success
TITExit:
cEnd

sEnd	FontEngineInit
end
