	title	DIB mono simulations
	%out	DIB mono simulations
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: dibsims.asm
;
; Set and Get Device Independent Bitmaps simulations in monochrome
; for those device that don't support DIBs
; 
; Created:
; Author:
; Modified: 15 Nov 90 Don Corbitt [donc] - support for >64K mono src/dest
;
;
; Copyright (c) 1986, 1987, 1988  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include gdidc.inc
	include	gdiinfo.inc

	include	gdibitm.inc
	.list

	ExternFP	BitBlt
	ExternFP	GetBWValue

	ExternFP	CreateBitmap
	ExternFP	CreateCompatibleDC
	ExternFP	LockBitmap
	ExternFP	UnLockBitmap
	ExternFP	SelectObject
	ExternFP	DeleteObject

	ExternFP	RLEBitBlt

extrn	__ahincr:ABS		; increment to get to next segment

createSeg _DIBSIMS,nres,byte,public,CODE
.286p
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; DoRLEThing
;
; This converts from RLE bitmap to normal bitmap, so
; we can operate on it more conveniently
;
; Entry:
;
; Returns: 	
;
; Error Returns: 
;
; Registers Destroyed:

; Registers Preserved:
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;
cProc	DoRLEThing,<NEAR,PUBLIC>

	ParmD	lpMonoBits
	ParmW	wGetOrSet
	ParmW	nStartScan
	ParmW	nNumScans
	ParmD	lpBits
	ParmD	lpBitmapInfo

	LocalV	ClipRect,(%SIZE Rect)

cBegin
	les	bx,lpBitmapInfo
	xor	ax,ax
	mov	ClipRect.left,ax
	mov	ClipRect.top,ax

	mov	cx,es:[bx].biWidth.lo
	mov	ClipRect.right,cx
	mov	dx,nNumScans
	mov	ClipRect.bottom,dx

; pretend StartScan=0 to line up with bitmap

	lea	bx,ClipRect
	farptr	lpClipRect,ss,bx
	Arg	<lpMonoBits,ax,ax,cx,dx,ax,nNumScans,wGetOrSet>
	Arg	<lpClipRect,lpBitmapInfo,lpBits>
	cCall	RLEBitBlt
cEnd
;----------------------------------------------------------------------------;
; SimValidateInfo:							     ;
; 									     ;
; Validates that the bits per pixel are 1, 4, 8 or 24 and that biCompression ;
; has a hiword of 0 and a loword of 0, BI_RLE8 or BI_RLE4. If this conditions;
; are met, we return with AX set to 1, else AX is 0.			     ;
;----------------------------------------------------------------------------;

cProc SimValidateInfo, <NEAR,PUBLIC,PASCAL>,<si,di,bx>
	
	parmD	lpInfo

cBegin
	les	si, lpInfo		;es:si-> info buffer.
	xor	ax,ax			;assume invalid info buffer
	cmp	es:[si].biCompression.hi,ax
	jnz	SVI_Done		;invalid
	mov	bx, es:[si].biBitCount	;bits per pel
	mov	di, es:[si].biCompression.lo
	or	di,di			;0 ?
	.errnz	BI_RGB
	jz	SVI_validate_bits_per_pel
	cmp	di,BI_RLE8		;8 bit RLE encoding ?
	jz	SVI_RLE8		;yes 
	cmp	di,BI_RLE4		;4 bit RLE encoding ?
	jnz	SVI_Done		;invalid. AX is 0.

; for 4 RLE, biBitCount should be 4.

	cmp	bx,4			;4 bits per pel ?
	jnz	SVI_Done		;invalid, ax is 0
	inc	ax			;valid format
	jmp	short SVI_Done

SVI_RLE8:
	cmp	bx,8			;8 bits per pel ?
	jnz	SVI_Done		;invalid, ax is 0
	inc	ax			;valid format
	jmp	short SVI_Done

SVI_validate_bits_per_pel:
	inc	ax			;assume valid format
	cmp	bx,1			;1 bit per pel
	jz	SVI_Done		;valid
	cmp	bx,4			;4 bit per pel
	jz	SVI_Done		;valid
	cmp	bx,8			;8 bit per pel
	jz	SVI_Done		;valid
	cmp	bx,24			;24 bit per pel
	jz	SVI_Done		;valid

SVI_invalid:
	xor	ax,ax			;invalid format

SVI_Done:

cEnd
;--------------------------Public-Routine-------------------------------;
; SimSetDIBits
;
; simulate DIB setting for devices that can't do it.
;
; the only conversion that we can simulate
; ourselves is monochrome bitmaps.
;
; SetBits:
;	regenerate the bitmap as a standard monochrome by casting
;	all of the colors to either black or white.  make an official
;	bitmap out of this (with CreateBitmap).  select that into a 
;	DC and BitBlt the needed parts to the destination DC.
;
; Entry notes: 	
;	all coordinates are in device units.  all DC's are expected
;	to be using MM_TEXT mapping modes.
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
;-----------------------------------------------------------------------;
cProc	SimSetDIBits,<FAR,PUBLIC>,<si,di,ds>

	ParmW	hDC
	ParmW	DestX
	ParmW	DestY
	ParmW	ExtX
	ParmW	ExtY

	ParmW	SrcX
	ParmW	SrcY
	ParmW	nStartScan
	ParmW	nNumScans
	ParmD	lpBitsBuffer
	ParmD	lpBitmapInfo

; locals most used in set_mono_from_color

	LocalW	hMonoDC
	LocalW	hMonoBits
	LocalD	lpMonoBits
	LocalW	NumScansDone

	LocalW	ScansLeftInSeg
	LocalW	NumScansInSeg

	LocalW	Dib24Bytes		; temp for 24 bit DIB
	LocalB	Dib24Bits		; temp for 24 bit DIB
	LocalW	dibWid			; bytes (incl pad) in DIB width
	LocalW	dibUsed			; bytes (no pad) in DIB width
	LocalW	bitAlign		; bytes to pad bitmap to word
	LocalW	dibBits			; bits/pixel in current DIB
	LocalW	dibFunc			; func to call to convert DIB to bitmap
	LocalW	scanWidth		; pixels in scanline
	LocalW	height			; scanlines left to process
	LocalV	ColTab,256		; max size color table
bx_ColTab	equ	byte ptr ss:[0]	; kludge to force SS: override of xlatb

	LocalV	buf, 24			; for huge pixel copies

cBegin
	mov	NumScansDone,0		; assume nothing got done

; ensure that the biCompression and biBitCount fields are valid. These
; were not checked in the validation code.

	cCall	SimValidateInfo,<lpBitmapInfo>
	or	ax,ax			;valid ?
	jnz	SSD_valid_header	;yes
	jmp	SetDIBSim_exit		; startscan not valid

SSD_valid_header:
	les	bx,lpBitmapInfo

; insure that numscans coming in is legitimate

	mov	ax,es:[bx].biHeight.lo
	sub	ax,nStartScan		; number of scans possible
	jg	ok_start_scan
	jmp	SetDIBSim_exit		; startscan not valid
ok_start_scan:
	cmp	ax,nNumScans		; is given numscans too big?
	jge	ok_numscans
	mov	nNumScans,ax		; actual number of scans possible

ok_numscans:
	mov	ax,1
	cwd				; make DX=0
	farptr	lpNULL,dx,dx
	cCall	CreateBitmap,<es:[bx].biWidth.lo,nNumScans,ax,ax,lpNULL>
	mov	hMonoBits,ax
	or	ax,ax
	jnz	bitmap_ok
	jmp	SetDIBsim_error1

bitmap_ok:
	cCall	CreateCompatibleDC,<hDC>
	mov	hMonoDC,ax
	or	ax,ax
	jnz	dc_ok
	jmp	SetDIBSim_error2

dc_ok:
	les	bx,lpBitmapInfo
	cmp	es:[bx].biCompression.lo,0
	jz	no_rle_stuff

;
; doing an RLE setting, so we need to copy what was there in case there
; are some deltas in the RLE.
;
; don't do this kind of thing unless we are going to a display, because
; what does it mean to blt FROM a printer?
;
	mov	bx,hDC
	LMHtoP	bx
	mov	bx,[bx].pPDeviceBlock
	cmp	[bx].dpTechnology,DT_RASDISPLAY
	jnz	no_rle_stuff

	cCall	SelectObject,<ax, hMonoBits>
	push	ax			; remember old bitmap

	farptr	dwSrcCopy,00CCH,0020H
	cCall	BitBlt,<hMonoDC,SrcX,SrcY,ExtX,ExtY,hDC,DestX,DestY,dwSrcCopy>

	pop	ax
	cCall	SelectObject,<hMonoDC, ax>

no_rle_stuff:
	cCall	LockBitmap,<hMonoBits>
	mov	lpMonoBits.sel,dx
	mov	lpMonoBits.off,ax

	les	bx,lpBitmapInfo
	cmp	es:[bx].biCompression.lo,0
	jz	non_rle_set

	Arg	<lpMonoBits,DIBB_SET,nStartScan,nNumScans,lpBitsBuffer,lpBitmapInfo>
	cCall	DoRLEThing
	jmps	done_with_sim_setting

non_rle_set:
	push	ds
	cCall	set_mono_from_color	; >>>>This does the actual work<<<<
	pop	ds
	assumes	ds,data

done_with_sim_setting:
	mov	NumScansDone,ax		; need to return the count
	cCall	UnlockBitmap,<hMonoBits>

	cCall	SelectObject,<hMonoDC,hMonoBits>
	push	ax			; remember old bitmap handle

	farptr	dwSrcCopy,00CCH,0020H
	cCall	BitBlt,<hDC,DestX,DestY,ExtX,ExtY,hMonoDC,SrcX,SrcY,dwSrcCopy>

	pop	ax			; old bitmap handle
	cCall	SelectObject,<hMonoDC, ax>
	cCall	DeleteObject,<hMonoDC>
SetDIBSim_error2:
	cCall	DeleteObject,<hMonoBits>
SetDIBSim_error1:
SetDIBSim_exit:
	mov	ax,NumScansDone
cEnd

;-------------------- Inner loops of set_mono_from_color -----------;
; Calling convention
;	DS:SI points to non-rle DIB scanline
;	ES:DI points to mono bitmap scanline
;	CX is number of pixels to process, and is >=0
;	direction flag is clear (increasing)
; All registers except DS, ES, BP, SP are modified
; At end, DS:SI and ES:DI are ready to continue operation
; If count is not aligned, results are undefined
; The destination always starts at an 8-bit boundary (byte aligned),
; to reduce the startup overhead.

;--------- Dib 1 to Bit XXX - convert mono DIB to bitmap
; There are four possible mappings from mono source DIB to mono dest bitmap
; BW to BW (copy), BW to WB (xor), BW to WW (set), BW to BB (clear)
; The setup code decides what our mapping is, and then calls the
; proper routine below for each scanline.

;--------- Dib 1 to Bit Set - both colors of DIB are white
Dib1ToBitSet:
	mov	ax, -1
	add	cx, 7		; round up to byte boundary
	shiftr	cx, 4		; convert to word count, set Carry if odd
	rep	stosw
	adc	cx, cx
	rep	stosb		; if last byte is odd
	ret

;--------- Dib 1 to Bit Clear - both colors of DIB are black
Dib1ToBitClr:
	xor	ax, ax
	add	cx, 7		; round up to byte boundary
	shiftr	cx, 4		; convert to word count, set Carry if odd
	rep	stosw
	adc	cx, cx
	rep	stosb		; if last byte is odd
	ret

;--------- Dib 1 to Bit Copy - black->black, white->white
Dib1ToBitCpy:
	add	cx, 7		; round up to byte boundary
	shiftr	cx, 4		; convert to word count, set Carry if odd
	rep	movsw
	adc	cx, cx
	rep	movsb		; if last byte is odd
	ret

;--------- Dib 1 to Bit Xor - invert color from DIB to bitmap
Dib1ToBitXor:
	add	cx, 7		; round up to byte boundary
	shiftr	cx, 4		; convert to word count, set Carry if odd
	sbb	dx, dx		; 0 if even
	jcxz	Dib1XorLast
Dib1XorWord:
	lodsw
	not	ax
	stosw
	loop	Dib1XorWord
Dib1XorLast:
	or	dx, dx
	jz	Dib1XorDone
	lodsb
	not	al
	stosb
Dib1XorDone:
	ret

;---------- Dib4ToBit - convert 4 bit DIB to mono bitmap
; must have set up ColTab to convert two pixels at a time

Dib4ToBit:
	lea	bx, ColTab		; note - SS relative
	mov	ah, cl			; Save low 3 bits
	and	ah, 7

	shiftr	cx, 3			; Find whole bytes to store
	jcxz	Dib4Last
	mov	dx, cx
Dib4Outer:
	mov	cx, 6			; CL is shift, CH is accum
Dib4Inner:
	lodsb				; get two pixels
	xlatb	bx_ColTab		; convert to two bits
	shl	al, cl			; put in position
	or	ch, al			; accumulate
	sub	cl, 2			; new shift value
					; finished destination byte?
	jnc	Dib4Inner		;   no, get another

	mov	al, ch			;   yes, store it
	stosb
	dec	dx
	jnz	Dib4Outer

Dib4Last:	; if any partial pixels, process them
	add	ah, 1
	shr	ah, 1			; convert to di-bit count
	jz	Dib4Done		; no partial to convert

	mov	cx, 6
Dib4LastInner:
	lodsb				; get two pixels
	xlatb	bx_ColTab		; convert to two bits
	shl	al, cl			; put in position
	or	ch, al			; accumulate
	sub	cl, 2			; new shift value
	dec	ah			; finished destination byte?
	jnz	Dib4LastInner		;   no, get another

	mov	al, ch			;   yes, store it
	stosb
Dib4Done:
	ret

;--------- Dib8ToBit - convert 8 bit dib to mono bitmap
Dib8ToBit:
	lea	bx, ColTab		; ColTab holds FF or 00
	mov	ah, cl
	and	ah, 7			; AH is saved low bits
	shiftr	cx, 3			; CX is dest byte count
	jcxz	Dib8Last
Dib8Outer:
	mov	dx, 8000h		; DH is bitmask, DL is accum
Dib8Inner:
	lodsb				; Get 8 bit DIB
	xlatb	bx_ColTab		; Get FF or 00
	and	al, dh
	or	dl, al
	shr	dh, 1
	jnc	Dib8Inner		; Will set carry after 8 bits

	mov	al, dl
	stosb
	loop	Dib8Outer

Dib8Last:
	mov	cl, ah			; CX is count (CH is 0 from loop)
	mov	dx, 8000h
	jcxz	Dib8Done
Dib8LastInner:
	lodsb				; Get 8 bit DIB
	xlatb	bx_ColTab		; Get FF or 00
	and	al, dh
	or	dl, al
	shr	dh, 1
	loop	Dib8LastInner		; up to 7 bits processed

	mov	al, dl
	stosb

Dib8Done:
	ret

;--------- Dib24ToBit - convert 24 bit DIB to bitmap
Dib24ToBit:
; Warning - I assume that GetBWValue preserves CX.  (Docs say it does....)
	mov	ax, cx			; save
	and	al, 7			; keep bit count of last partial byte
	mov	[Dib24Bits], al
	shiftr	cx, 3
	jcxz	Dib24Last
	mov	[Dib24Bytes], cx

Dib24Outer:
	mov	cx, 8000h		; CL is accum, CH is mask/sentinel
Dib24Inner:
	lodsw				; first two bytes
	mov	dx,ax
	lodsb				; last byte
	mov	bx,ax			; (can't pass parm in AX)
	cCall	GetBWValue		; this call/ret in prot mode doubles
	and	al, ch			;   time required (inline would be good)
	or	cl, al
	shr	ch, 1
	jnc	Dib24Inner

	mov	al, cl
	stosb
	dec	[Dib24Bytes]
	jnz	Dib24Outer

Dib24Last:
	cmp	[Dib24Bits], 0
	jz	Dib24Done

	mov	cx, 8000h		; CL is accum, CH is mast/sentinel
Dib24LastInner:
	lodsw				; first two bytes
	mov	dx,ax
	lodsb				; last byte
	mov	bx,ax			; (can't pass parm in AX)
	cCall	GetBWValue
	and	al, ch
	or	cl, al
	shr	ch, 1
	dec	[Dib24Bits]
	jnz	Dib24LastInner

	mov	al, cl
	stosb

Dib24Done:
	ret


;-------- DibToBitSetup
;void DibToBit(char huge *dibSrc, char huge *bitDest, int ScanWidth, int height) {
DibToBitSetup:
;    /* these values are what we add to the pointer to get the next line */
;  int dibUsed = (scanWidht * dibBits + 7) >> 3;	/* bytes actually used */
	mov	ax, scanWidth
	mov	bx, ax
	mul	dibBits
	add	ax, 7
	mov	cl, 3
	shr	ax, cl
	mov	dibUsed, ax
;  int dibWid = (dibUsed+3) & ~3;			/* dword boundary */
	add	ax, 3
	and	ax, 0fffch
	mov	dibWid, ax
;  int bitAlign = ((scanWidth+7) >> 3) & 1;		/* word boundary */
	add	bx, 7
	shr	bx, cl
	and	bx, 1
	mov	bitAlign, bx

;  void (*dibFunc)(char huge *src, char huge *dest, int cnt);

	mov	ax, dibBits		;  switch (dibBits) {
	cmp	ax, 8
	jz	SetupDib8
	jg	SetupDib24
	cmp	ax, 4
	jz	SetupDib4

SetupDib1:				;    case 1:
; For single bit DIBs, I try to process 16 bits in parallel.  Depending
; on what the two LUT colors are, a 0 can map to 0 or 1, and a 1 can
; map to a zero or one.  In other words, 01 can map to 00, 01, 10, or 11.
; Depending on what it maps to, I can call the mapping function
; Set, Clr, Copy, or Xor.  The first three can be performed with
; x86 REP instructions.  Xor requires a software loop, but can still be done
; 16 bits at a time.
	mov	ax, word ptr [ColTab]	;      switch (*(word *)ColTab) {
	cmp	ax, -1
	jz	SD1FF			; 01 -> 11 (set)
	jl	SD1F0			; 01 -> 01 (copy)
	or	ax, ax
	jnz	SD10F			; 01 -> 10 (xor)
					; 01 -> 00 (clear)
SD100:					;	case 0x0000:
	mov	ax, offset Dib1ToBitClr	;	  dibFunc = Dib1ToBitClr;
	ret				;	  break;
SD10F:					;	case 0x00ff:
	mov	ax, offset Dib1ToBitXor	;	  dibFunc = Dib1ToBitXor;
	ret				;	  break;
SD1F0:					;	case 0xff00:
	mov	ax, offset Dib1toBitCpy	;	  dibFunc = Dib1ToBitCpy;
	ret				;	  break;
SD1FF:					;	case 0xffff:
	mov	ax, offset Dib1ToBitSet	;	  dibFunc = Dib1ToBitSet;
	ret				;	  break;
					;      }
					;      break;

SetupDib8:				;    case 8:
	mov	ax, offset Dib8ToBit	;      dibFunc = Dib8ToBit;
	ret				;      break;

SetupDib24:  				;    case 24:
	mov	ax, offset Dib24ToBit	;      dibFunc = Dib24ToBit;
	ret				;      break;

SetupDib4:				;    case 4:
; We set up ColTab to hold 256 values.  Each value is two bits corresponding
; to the two 4-bit pixels that make up its address.  This way, we can
; index the table with an 8 bit value (two pixels), and get two monochrome
; bits back in a single operation.  This makes conversion more than twice
; as fast, since it avoids shifts and masks on the value loaded from memory

; First, mask out all but lsb in first 16 entries
	smov	es, ss
	smov	ds, ss
	mov	cx, 8			;      for (i=0; i<16; i++) {
	lea	bx, ColTab
SD4a:	and	word ptr [bx], 0101h	;	ColTab[i] &= 1;
	add	bx, 2
	loop	SD4a			;      }

; Then, duplicate these 16 entries in rest of table
	lea	si, ColTab
	lea	di, ColTab+16
	mov	cx, 120
	rep	movsw

; Now, OR the lsb of each of the 16 entries into bit 1 of the corresponding
; block of 16.  (ColTab[15] -> ColTab[240]..ColTab[255], etc)
	mov	si, 15			;      for (i=255; i>=0; i--) {
	lea	di, ColTab+240
SD4b:	mov	al, ColTab[si]
	mov	ah, al			; do two entries at a time
	shl	ax, 1
	or	[di], ax		;	ColTab[i] = ColTab[i & 0xf] 
	or	[di+2], ax		;	     | (ColTab[i >> 4] << 1);
	or	[di+4], ax		; unroll inner loop 16 times
	or	[di+6], ax
	or	[di+8], ax
	or	[di+10], ax
	or	[di+12], ax
	or	[di+14], ax
	sub	di, 16
	sub	si, 1
	jnc	SD4b			;      }
	mov	ax, offset Dib4ToBit	;      dibFunc = Dib4ToBit;
	ret				;      break;

; how should we handle case of		;    default:
; source DIB not 1, 4, 8, 24 bits?	;      abort();
					;  }

;-------- Split3Ways - process scan line in 3 pieces, since src is huge
Split3Ways:
; since this scanline spans a segment boundary, I will process it in
; three steps.
; 1) Find out how many whole destination bytes can be written,
;    and process that many pixels.  This is done by computing
;    bytes_left_in_source * 8 (bits/byte) / dibBits, to get
;    the number of pixels left in source segment.  This is then truncated
;    to the nearest value of 8 to keep the destination byte aligned.
	mov	ax, si			;	part1 = (-ptr)*8/dibBits & ~7;
	neg	ax
	mov	dx, 8
	mul	dx			; I multiply here to avoid overflow,
	div	dibBits			;   and set DX for division
	and	ax, 0fff8h		; first process this many pixels
	push	ax
	mov	cx, ax
	call	dibFunc			;	(*line)(dibSrc, bitDest, temp);
; 2) Then, copy the 8 pixels spanning the segment to a temporary array,
;    and convert that array to the destination.  If fewer than 8 pixel remain,
;    just copy whatever is available.
	pop	ax			; part1
	mov	bx, scanWidth
	sub	bx, ax			;	part3 = scanWidth - part1
	mov	cx, bx			;	part2 = min(8, part3);
	cmp	cx, 8
	jl	LessThan8
	mov	cx, 8
LessThan8:
	sub	bx, cx			; 	part3 -= part2
	push	bx			; save part3
	mov	bx, cx

	mov	ax, cx			; bytes = (pixels * dibBits + 7)/8
	mul	dibBits			; find byte count to copy
	add	ax, 7
	shiftr	ax, 3

; at this point, AX is the number of bytes to copy to buf[], DS:SI is
; the source DIB, ES:DI is the destination bitmap, BX is the number of
; pixels to process in part2

	push	es			; save pointer to dest bitmap
	push	di
	smov	es, ss			; copy to buf[]
	lea	di, buf
	mov	cx, si 			; first, copy bytes left in end of seg
	neg	cx			; bytes left in old segment
	sub	ax, cx			; ax now part of buf to get from new seg
	rep	movsb			; avoid temptation of movsw
	mov	cx, ax			; rest of part 2

	mov	ax, ds			; increment segment register
	add	ax, __ahincr
	mov	ds, ax

	rep	movsb			; copy any bytes in start of next seg
	pop	di
	pop	es
	push	ds
	push    si
	smov	ds, ss
	lea	si, buf
	mov	cx, bx
	call	dibFunc			; process 8 pixels
	pop	si
	pop	ds
; 3) Now, copy part 3 if any left
	pop	cx
	call	dibFunc
	ret


;--------------------------Public-Routine-------------------------------;
; set_mono_from_color
;
; PROBLEMS:
;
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
;  Monday 24-October-1988 10:19   -by-   Ron Gery [rong]
; wrote it.
;  Sunday 30-October-1988 18:59   -by-   Ron Gery [rong]
; added VERY rudimentary >64K handling
;  Friday 26-May-1989 11:38   -by-   Ron Gery [rong]
; PM2.0 bitmap format
;  Monday 30-April-1990 10:09   -by-   Ron Gery [rong]
; added >64K support for destination
;-----------------------------------------------------------------------;

set_mono_from_color	proc	near
	lds	bx,lpBitmapInfo
	assumes	ds,nothing

	mov	ax, [bx].biWidth.lo
	mov	scanWidth, ax

	mov	cx, [bx].biBitCount
	mov	dibBits, cx

	cmp	cx,NO_COLOR_TABLE
	jge	time_for_conversion

	mov	ax,1
	shl	ax,cl

	mov	cx,[bx].biClrUsed.lo	; is color table a diff size?
	or	cx,cx	
	jnz	set_color_calculated	; yes.  use that size

	mov	cx,ax			; default number of colors in table

set_color_calculated:
	mov	si,bx
	add	si,[si].biSize.lo	; DS:SI --> color table

; make a color --> bw conversion table.
	smov	es,ss

	lea	di,ColTab		; ES:DI --> local color table
	push	bx

make_bw_table_loop:
	lodsw
	mov	dx,ax			; low two bytes
	lodsw				; high byte & reserved
	mov	bx,ax			; (can't pass parm in AX)
	.errnz	(SIZE RGBQuad)-4

	cCall	GetBWValue
	stosb				; 0 or FF in new table
	loop	make_bw_table_loop
	pop	bx

; have a conversion table.

time_for_conversion:

	call	DibToBitSetup		; set dibUsed, dibWid, bitAlign, ....
	mov	[dibFunc], ax		; choose dibFunc

	mov	cx, nNumScans
	mov	height, cx
	les	bx,lpMonoBits
	mov	ax, es:[bx].bmSegmentIndex
	or	ax, ax
	jz	NotHugeDest
	mov	cx, es:[bx].bmScanSegment
NotHugeDest:
	mov	NumScansInSeg, cx

; need to get to OUR scan where the transfers will start.  since we
; are getting the DIB in reverse order, we need to start at bottom.

	mov	ax, nNumScans
	dec	ax			; dibSrc += dibWid*(height-1)
	mul	dibWid			; DX != 0 if huge DIB
	add	off_lpBitsBuffer, ax	; Carry if huge DIB
	adc	dx, 0
	jz	NotHugeSrc

	mov	ax, __ahincr
	mul	dx
	add	seg_lpBitsBuffer, ax
NotHugeSrc:
	les	di, es:[bx].bmBits

WhileHeight:				;  while (height) {
	mov	ax, height		;    int ScansLeftInSeg =
	cmp	ax, NumScansInSeg	;	min(height, NumScansInSeg);
	jl	SetScansLeft
	mov	ax, NumScansInSeg
SetScansLeft:
	mov	ScansLeftInSeg, ax

	sub	height, ax		;    height -= ScansLeftInSeg;

WhileScansLeft:				;    while (ScansLeftInSeg--) {
					;      oldDibSrc = dibSrc;
	lds	si, lpBitsBuffer	;      ptr = FP_OFF(dibSrc);
	; (should try to avoid extra seg loads - oh well)
	mov	ax, dibUsed		;      if (Carry(ptr + dibUsed)) {
	add	ax, si
	jnc	NoHugeThisLine		;	 /* if this line spans segment */
	jz	NoHugeThisLine		;	 /* exactly aligned to 64K */
	call	Split3Ways		;        Split3Ways(dibSrc, bitDest, width);
	jmps	DidThisLine

NoHugeThisLine:				;      } else
	mov	cx, scanWidth
	call	dibFunc			;	 (*line)(dibSrc, bitDest, width);

DidThisLine:
	mov	ax, dibWid		;      dibSrc = oldDibSrc - dibWid;
	sub	off_lpBitsBuffer, ax
	jnc	NoSrcOverflow
	sub	seg_lpBitsBuffer, __ahincr
NoSrcOverflow:
	add	di, bitAlign		;      bitDest += bitAlign;
	dec	ScansLeftInSeg		;    }
	jnz	WhileScansLeft

	cmp	height, 0		;  }
	jz	set_mono_from_color_done

; Only two cases in which ScansLeftInSeg == 0, either done with current
; segment and need to increment segreg, or done with entire operation.
; Don't confuse these, it could be painful.

	mov	ax, es			;     bitDest = MK_FP(FP_SEG(bitDest)
	add	ax, __ahincr		;                + segIndex, 0);
	mov	es, ax			; (don't exec this line if no lines left
	xor	di, di			;  it could cause GP fault in prot mode)

; We set offset to zero, as per definition of huge bitmaps (never have
; segment break in mid scanline).

	jmp	WhileHeight

set_mono_from_color_done:
	mov	ax, nNumScans		;  }
	ret
set_mono_from_color	endp


;--------------------------Public-Routine-------------------------------;
; BigBitmapCheck
;
; look at the mono bitmap dimensions and figure out if it going to 
; be >64K.
;
; Entry:
;	AX = width
;	CX = height
;
; Returns:
;		NC --> bitmap is < 64K
;		CY --> bitmap is >= 64K
;		(how do we handle == 64K? donc)
;
; Error Returns: 
;
; Registers Destroyed: AX,DX
;
; Registers Preserved:
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;
public BigBitmapCheck
BigBitmapCheck	proc	near
	add	ax,15
	shr	ax,1
	shr	ax,1
	shr	ax,1		; AX = width in bytes (word-aligned)
	mul	cx
	jo	very_big		; carry set if overflow
	add	ax,(SIZE ipBitmap)	; carry set if overflow
very_big:
	ret
BigBitmapCheck	endp

;--------------------------Public-Routine-------------------------------;
; SimGetDIBits
;
; simulate DIB getting for devices that can't do it.
;
; the only conversion that we can simulate ourselves is monochrome bitmaps.
;
; GetBits:
;	CreateBitmap a mono bitmap and select into a DC.  BitBlt from
;	the device to the bitmap--> mono bitmap.  generate a DIB with
;	a 1 plane, 1 bitcount table and convert each bit value into
;	a word index into this new 2 entry table.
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
;-----------------------------------------------------------------------;
cProc	SimGetDIBits,<FAR,PUBLIC>,<si,di,ds>

	ParmW	hDC
	ParmW	hBitm
	ParmW	nStartScan
	ParmW	nNumScans
	ParmD	lpBitsBuffer
	ParmD	lpBitmapInfo

	LocalW	hTempDC
	LocalW	hBitsDC
	LocalW	hTempBitmap
	LocalD	lpTempBits
	LocalW	hOldBitmap
	LocalW	nBitCount
	LocalW	nWordWidth
	LocalW	Wide
	LocalW	Tallness
	LocalW	ScanWidth
	LocalW	DwordAlign
	LocalW	pCurScan
	LocalW	nNumScansGot
	LocalW	SegFillBytes		; bytes at end of mono segment

cBegin
	mov	nNumScansGot,0

; ensure that the biCompression and biBitCount fields are valid. These
; were not checked in the validation code.

	cCall	SimValidateInfo,<lpBitmapInfo>
	or	ax,ax			;valid ?
	jnz	SGD_valid_header	;yes
	jmp	GetDIBSim_exit		; startscan not valid

SGD_valid_header:
	les	si,lpBitmapInfo
	mov	ax,lpBitsBuffer.off
	or	ax,lpBitsBuffer.sel
	jnz	real_getting

; caller just wants the size of the image, not the actual bits

	cmp	es:[si].biCompression.lo,0
	jnz	rle_size_getting
	
	mov	ax,es:[si].biBitCount
	mul	es:[si].biWidth.lo	; width in bits
	add	ax,31
	and	ax,0FFC0h		; DWORD align width
	shr	ax,1
	shr	ax,1
	shr	ax,1			; width in bytes of each scanline
	mul	es:[si].biHeight.lo	; total size in bytes
	mov	es:[si].biSizeImage.lo,ax
	mov	es:[si].biSizeImage.hi,dx
	jmp	GetDIBSim_exit		; done with size getting

real_getting:
	mov	ax,es:[si].biHeight.lo
	sub	ax,nStartScan		; number of scans possible
	jg	legit_start_scan
	jmp	GetDIBSim_exit		; improper start scan

rle_size_getting:
	mov	ax,es:[si].biHeight.lo
	mov	nNumScans,ax		; want to get size on whole bitmap

legit_start_scan:
	cmp	ax,nNumScans		; is given numscans too big?
	jge	established_numscans
	mov	nNumScans,ax		; actual number of scans possible

established_numscans:
	mov	ax,es:[si].biWidth.lo
	mov	cx,nNumScans
	cCall	BigBitmapCheck
	jc	jmpGetDIBSim_exit

	mov	ax,1
	cwd				; make DX=0
	farptr	lpNULL,dx,dx
	cCall	CreateBitmap,<es:[si].biWidth.lo,nNumScans,ax,ax,lpNULL>
	mov	hTempBitmap,ax
	or	ax,ax			; did creation work right?
	jnz	we_got_our_bitmap
jmpGetDIBSim_exit:
	jmp	GetDIBSim_exit

we_got_our_bitmap:
	cCall	CreateCompatibleDC,<hDC>
	mov	hTempDC,ax
	or	ax,ax
	jnz	good_temp_dc
	jmp	GetDIBSim_error1

good_temp_dc:
	cCall	CreateCompatibleDC,<hDC>
	mov	hBitsDC,ax
	or	ax,ax
	jnz	good_bits_dc
	jmp	GetDIBSim_error2

good_bits_dc:
	cCall	SelectObject,<hBitsDC,hBitm>
	mov	hOldBitmap,ax		; old default bitmap

	cCall	SelectObject,<hTempDC,hTempBitmap> ; select temp bitmap

; get the bits into our temporary bitmap

	les	si,lpBitmapInfo
	mov	bx,es:[si].biHeight.lo
	sub	bx,nStartScan
	sub	bx,nNumScans		; sourceY

	xor	ax,ax
	mov	cx,00CCh
	mov	dx,0020h
	farptr	dwSrcCopy,cx,dx
	Arg	<hTempDC,ax,ax,es:[si].biWidth.lo,nNumScans>
	Arg	<hBitsDC,ax,bx,dwSrcCopy>
	cCall	BitBlt

	cCall	SelectObject,<hTempDC,hOldBitmap>
	cCall	SelectObject,<hBitsDC,hOldBitmap>

	cCall	LockBitmap,<hTempBitmap>	; lock down scratch bm
	mov	lpTempBits.sel,dx
	mov	lpTempBits.off,ax

	les	bx,lpBitmapInfo
	cmp	es:[bx].biCompression.lo,0
	jz	non_rle_get

	mov	ax,DIBB_GET
	Arg	<lpTempBits,ax,nStartScan,nNumScans,lpBitsBuffer,lpBitmapInfo>
	cCall	DoRLEThing
	jmps	done_with_sim_getting

non_rle_get:
	push	ds
	call	get_bwcolor_from_color
	pop	ds
	assumes	ds,data

done_with_sim_getting:
	mov	nNumScansGot,ax

	cCall	UnlockBitmap,<hTempBitmap>

	cCall	DeleteObject,<hBitsDC>
GetDIBSim_error2:
	cCall	DeleteObject,<hTempDC>
GetDIBSim_error1:
	cCall	DeleteObject,<hTempBitmap>

GetDIBSim_exit:
	mov	ax,nNumScansGot
cEnd

;--------------------------Public-Routine-------------------------------;
; get_bwcolor_from_color
;
; PROBLEMS:
;   does not handle >64K source
;   does not properly handle 24 bitcount bitmaps pixel over 64K boundary 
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
;  Monday 24-October-1988 10:19   -by-   Ron Gery [rong]
; wrote it.
;  Sunday 30-October-1988 18:59   -by-   Ron Gery [rong]
; added VERY rudimentary >64K handling
;-----------------------------------------------------------------------;


getting_table	label	word
	dw	get_bit1_to_mono
	dw	get_bit4_to_mono
	dw	get_bit8_to_mono

	dw	get_bit8_to_mono		; fillers
	dw	get_bit8_to_mono
	dw	get_bit8_to_mono

	dw	get_bit24_to_mono


get_bwcolor_from_color	proc	near

	les	bx,lpBitmapInfo

	mov	cx,es:[bx].biBitCount
	mov	nBitCount,cx
	shr	nBitCount,1		; used for indexing 'getting_table'
	cmp	cx,NO_COLOR_TABLE
	jge	GB_color_table_ready

	mov	ax,1
	shl	ax,cl
	mov	cx,ax			; number of colors in table

; fill in the color table to handle the BW needs:
;
; index 0 --> BLACK
; index 1 --> WHITE
; rest (if any) --> BLACK

	mov	di,bx
	add	di,es:[di].biSize.lo	; ES:DI --> color table

	shr	cx,1			; number of color pairs

	xor	ax,ax
	stosw				; index 0 is BLACK
	stosw				; 0 out reserved byte, too
	not	ax			
	stosw				; index 1 is WHITE
	stosb
	not	ax
	stosb				; 0 out reserved byte, too

	dec	cx			; one pair done
	jcxz	GB_color_table_ready

	shl	cx,1
	shl	cx,1
	.errnz	((SIZE RGBQuad)-4)

fill_table_with_black:
	stosw				; a word of 0s
	loop	fill_table_with_black

GB_color_table_ready:

; calculate how many bytes we need to add at the end of a scanline
; to achieve dword alignment

	mov	ax,es:[bx].biWidth.lo
	mov	Wide,ax
	mul	es:[bx].biBitCount

	add	ax,7
	mov	cl,3
	shr	ax,cl			; round off to bytes
	mov	dx,ax

	add	dx,3
	and	dx,0FFFCh

	sub	dx,ax			; # bytes to align to DWORD
	mov	DwordAlign,dx

; load up source bitmap, getting to the first scan to be copied.
; we must, of course, remember that it is upside-down.  

	mov	ax,Wide
	add	ax,15

	shr	ax,1
	shr	ax,1
	shr	ax,1
	and	ax,0FFFEh
	mov	ScanWidth,ax		; word aligned scan width

	lds	bx,lpTempBits
	assumes	ds,nothing

	cmp	[bx].bmSegmentIndex,0
	jnz	huge_src

	mov	cx,nNumScans
	dec	cx
	mul	cx			; offset to last scan

	lds	si, [bx].bmBits

	add	si,ax			; DS:SI --> last scan in OUR bitmap
	jmps	source_ready

;---------------------------------------

public huge_src
huge_src:
	mov	ax, [bx].bmFillBytes
	mov	SegFillBytes, ax
	mov	ax, [bx].bmScanSegment
	mov	NumScansInSeg,ax

	lds	si, [bx].bmBits

	mov	ax,nNumScans
	xor	dx,dx
	div	NumScansInSeg

	mov	cx, dx			; number of scans in last seg
	mov	ScansLeftInSeg, dx

	mov	dx,__ahincr
	mul	dx
	mov	dx,ds
	add	ax,dx
	mov	ds,ax			; DS --> last segment in our hunk

	mov	ax,ScanWidth
	dec	cx			; number of scans in last seg
	mul	cx			; offset to last scan in last seg
	mov	si,ax			; (offset from 0)

source_ready:

	les	di,lpBitsBuffer		; ES:DI --> destination

; 
; do the getting
;
	
	mov	ax,nNumScans
	mov	Tallness,ax
	mov	bx,nBitCount		; index into getting table

get_next_scan_pixels:
	mov	cx,Wide
	mov	pCurScan,si

get_next_16_pixels:
	mov	nWordWidth,16
	lodsw
	mov	dx,ax			; so we can mess with AX
	xchg	dh,dl

get_next_pixel:
	xor	al,al			; people below expect this
	shl	dx,1			; CF = 0 if black, CF = 1 if white

	jmp	cs:getting_table[bx]

;
; bitcount 24: fill the three bytes with either FF or 00.
;

get_bit24_to_mono:
;	adc	al,07Fh			; set AL's high bit based on CF
;	cbw				; AH = 0 if black, AH = FF if white
;	mov	al,ah
	sbb	ax, ax

	cmp	di, 0fffeh		; check for pixel spanning segment
	jae	seg24
	stosw
	stosb
	jmps	GB_one_more_pixel_done

; There are three possible cases for segment alignment problems with 24 bit
; pixels. The case where the pixel is aligned with the segment is taken care
; of by the per-pixel loop code.  We just need to worry about a pixel spanning
; a segment boundary.  We write one or two bytes at the end of the old segment,
; then always write two bytes at the start of the next.  (This is safe, since
; the alignment is to a 4 byte boundary, and the next pixel written will
; overwrite a possibly incorrect extra byte).
; We then add 3 to DI, so it is ready for next pixel.

seg24:
	jnz	do_one			; if DI != fffe then must be ffff
	mov	es:[0fffeh], al		; else it was fffe, and write two bytes
do_one:
	mov	es:[0ffffh], al
	push	ax
	mov	ax, es
	add	ax, __ahincr
	mov	es, ax
	pop	ax
	mov	es:[0], ax
	add	di, 3
	jmps	GB_one_more_pixel_done


;
; bitcount 1:
;
; there's really no need to do anything tricky here.  basically the two
; formats are interchangeable (with index 0 = black, 1 = white) except
; for aligning one on word boundaries and the other on dwords and the 
; fact that the scan order is reversed.
;
; so copy things literally, word by word.
;

get_bit1_to_mono:
	dec	si
	dec	si			; get back to where we started
	xor	ax,ax			; for dword padding

get_bit1_next_scan:
	mov	cx,Wide
	mov	pCurScan,si

;keep_getting_1bit:
	add	cx, 15
	shiftr	cx, 4
	rep	movsw
;	sub	cx,16
;	jg	keep_getting_1bit

	cmp	DwordAlign,2		; need to compensate 2 bytes or more?
	jl	get1_scan_done		; no.  no padding needed

	stosw				; pad to dword boundary

get1_scan_done:
	dec	Tallness
	jnz	get1_scan_ok
	jmps	all_gotten
get1_scan_ok:
	mov	si,pCurScan
	sub	si,ScanWidth
	jnc	get_bit1_next_scan	; if carry, then huge src, must fixup
	mov	si, ds			; point to previous segment
	sub	si, __ahincr
	mov	ds, si
	mov	si, SegFillBytes	; skip fill of _previous_ segment
	neg	si
	jmps	get_bit1_next_scan


;
; bitcount 8: 1 byte = 1 index
;

get_bit8_to_mono:
	adc	al,0			; index 1 if white, 0 if black
	stosb
	jmps	GB_one_more_pixel_done

;
; bitcount 4: set 1 byte in destination that has two nibble indices.
;

get_bit4_to_mono:
	adc	al,0
	shl	al,1
	shl	al,1
	shl	al,1
	shl	al,1			; index for one pixel

	dec	cx
	dec	nWordWidth

	shl	dx,1			; CF = 0 if black, CF = 1 if white
	adc	al,0			; index for the second
	stosb

GB_one_more_pixel_done:

; check to see if we stepped over 64K boundary.  if so, adjust DS

	cmp	di,0
	ja	dest_segment_ok
	mov	ax,es
	add	ax,__ahincr		; move on to next 64K chunk
	mov	es,ax

dest_segment_ok:
	dec	cx
	jle	GB_another_scan_done

	dec	nWordWidth
	jnz	JMP_get_next_pixel
	jmp	get_next_16_pixels
JMP_get_next_pixel:
	jmp	get_next_pixel

; need to DWORD align the destination

GB_another_scan_done:
	dec	Tallness		; any scans left?
	jle	all_gotten
	mov	si,pCurScan
	sub	si,ScanWidth		; next scan in source
	jnc	GB_scan_ok		; if carry, then huge src, must fixup

	mov	si, ds			; point to previous segment
	sub	si, __ahincr
	mov	ds, si
	mov	si, SegFillBytes	; skip fill of _previous_ segment
	neg	si

GB_scan_ok:
	add	di,DwordAlign		; dword align the destination

	jmp	get_next_scan_pixels	; yes.  start on next scan

all_gotten:
; all is copied and done.

	mov	ax,nNumScans
	ret

get_bwcolor_from_color	endp
ifdef	DEBUG
	public	Dib1ToBitSet,Dib1ToBitClr,Dib1ToBitCpy,Dib1ToBitXor
	public	Dib4ToBit, Dib8ToBit, Dib24ToBit, DibToBitSetup
	public	Split3Ways, time_for_conversion, WhileHeight, WhileScansLeft
endif

sEnd	nres
end
