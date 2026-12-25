;--------------------------------------------------------------------------;
; Module Name: DumpUtil.asm
;	This file contains dump code related utility routines. There are
;   adapted from UNIDRV code.
;
;   Copyright (C) 1990-1991 by Microsoft Corp.
;									   ;
;--------------------------------------------------------------------------;

	title	Raster Graphics Printing helper routines
	%out	Unidrv
        page    ,132


.xlist

        include cmacros.inc
	include gdidefs.inc

externFP    <WriteSpoolBuf>
ExternA         <__AHINCR>

.xall
.list
CreateSeg _DUMP,nres,byte,public,CODE

assumes cs,nres
assumes ds,data

sBegin	data
sEnd	data

;----------------------------------------------------------------------------
; Processor information:
;   enter the appropriate directive and CPU constant for the intended
;   class of CPU's below
;----------------------------------------------------------------------------
	.8086
CPU	equ	86

;----------------------------------------------------------------------------
; shiftr and shiftl macros taken from macros.mac by tonyp
; (changed so that CPU = 186 produces same code as 286 and 386)
;----------------------------------------------------------------------------

shiftl	macro	DEST,COUNT
if (CPU eq 186) or (CPU eq 286) or (CPU eq 386)
	shl	DEST,COUNT
else
	REPT	COUNT
	shl	DEST,1
	ENDM
endif
	endm

shiftr	macro	DEST,COUNT
if (CPU eq 186) or (CPU eq 286) or (CPU eq 386)
	shr	DEST,COUNT
else
	REPT	COUNT
	shr	DEST,1
	ENDM
endif
	endm
;----------------------------------------------------------------------------

sBegin	nres

;----------------------------------------------------------------------------
; LPBYTE  FAR  PASCAL GetNextSegment(LPBYTE, WORD);
; LPBYTE lpBits		// pointer to current scanline in bitmap
; WORD wAhIncr		// amount to increment segment
;
; This routine returns a long pointer to the first scanline in the next
; segment of lpBmp
;
; Assumptions:	huge bitmap
;
;----------------------------------------------------------------------------

cProc	 GetNextSegment,<FAR,PUBLIC>

	 ParmD	     lpBits
	 ParmW	     wAhIncr

cBegin
	 les	     ax,lpBits
	 xor	     ax,ax		; set offset to zero
	 mov	     dx,es
	 add	     dx,wAhIncr		; inc segment by wAhIncr
cEnd	 GetNextSegment


;----------------------------------------------------------------------------
; VOID	FAR  PASCAL Invert(LPBYTE, WORD)
; LPBYTE lpBits
; WORD wByteCount
;
; This routine inverts (1's complement) the bits at lpBits for wByteCount bytes
;
; Assumptions: OFFSET lpBits + wByteCount < 64k,
;
;----------------------------------------------------------------------------

cProc	Invert,<FAR,PUBLIC>,<ds,si>

	parmD	lpBits
	parmW	wByteCount

cBegin	Invert

	mov	cx,wByteCount
	cmp	cx, 0
	je	InvExit

	lds	si,lpBits		; ds:si = lpBits	
	mov	ax,2

	shr	cx,1
	jnc	InvLoop

	; Process extra byte if wByteCount odd
	not	BYTE PTR [si]
	inc	si
	cmp	cx,0
	je	InvExit

InvLoop:
	not	WORD PTR [si]
	add	si,ax
	loop	InvLoop

InvExit:

cEnd	Invert

;----------------------------------------------------------------------------
; VOID FAR PASCAL bmTranspose(LPSTR,LPSTR,short,short)
; LPSTR lpSrc, lpDst;
; short sWidthBytes;
; short sSkipBytes;
;
; This routine copies 8*sWidthBytes from the source pointer
; to the dest pointer transposing the bits as it goes. ie the
; most significant bits of the first bytes of the 8 scan lines
; make up the first byte. the next MSB of the first bytes make
; up the next byte and so on.
; sWidthBytes is allowed to be negative to reverse the order in
; which the scanlines are packed into the byte thusly:
;	    ....
;	    ....
;	    ....
;	    1 <-- if this is first bit of lpSrc
;	    0...
;	    1...			    positive sWidthBytes
;	    1...			    yields 10110001
;	    0...
;	    0...
;	    0...			    negative sWidthBytes
;	    1...			    yields 10001101
;	    ....
;	    ....
;	    ....
;
; Assumptions:	  neither source nor destination are greater than one
;		      64K segment
;		  the two bitmaps, lpSrc and lpDst are disjoint
;
;----------------------------------------------------------------------------

cProc	bmTranspose,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpSrc
	parmD	lpDst
	parmW	sWidthBytes
	parmW	sSkipBytes	;bytes to skip after writing dest byte
				; (BytesPerPinPass - 1)

	LocalW	scancount	;bytes in a scan
	LocalW	bytecount	;inner loop count
	LocalW	pscan		;temp source pointer

cBegin	bmTranspose
	cld
	lds	si,lpSrc	; DS:SI => lpSrc.
	les	di,lpDst	; ES:DI => lpDst.

	mov	ax,sWidthBytes	; scancount = ABS(sWidthBytes)
	cwd
	xor	ax,dx
	sub	ax,dx
	mov	scancount,ax

	mov	pscan,si	; pscan => lpSrc.
	or	dx,dx		;negative sWidthBytes means start
	jz	Load8		; at the 8th scan line and work
	sub	si,ax		; backwards
	shiftl	ax,3
	add	si,ax
	mov	pscan,si	; pscan => end of lpSrc.
	jmp	short Load8

Next8:
	dec	scancount
	jle	exit		; exit when no more scans to process.
	mov	si,pscan	; update pscan.
	inc	si
	mov	pscan,si

Load8:
	mov	ax,8
	mov	bytecount,ax	; bytecount = 8.
	mov	dx,sWidthBytes

	mov	al,[si] 	; load the most significant byte from each
	add	si,dx		; scan line in to AL,AH,BL,BH,CL,CH,DL,DH,
	mov	ah,[si] 	; 8 bytes at a time.
	add	si,dx

	mov	bh,[si]
	add	si,dx
	mov	bl,[si]
	add	si,dx

	mov	ch,[si]
	add	si,dx
	mov	cl,[si]
	add	si,dx

	mov	dh,[si]
	add	si,sWidthBytes
	mov	dl,[si]

	mov	si,ax
	mov	ah,al

Dump8:
	dec	bytecount   	; rotate the byte bytecount times.
	jl	next8	    	; then go get new bytes.

	rol	ax,1	    	; rotate the 8 most significant bits from
	shl	si,1	    	; the 8 bytes just read in and put them
	rcl	al,1	    	; in AX.

	shl	bh,1
	rcl	al,1
	shl	bl,1
	rcl	al,1

	shl	ch,1
	rcl	al,1
	shl	cl,1
	rcl	al,1

	shl	dh,1
	rcl	al,1
	shl	dl,1
	rcl	al,1

	stosb		    	; store each byte in lpDst, inc DI by 1 (CLD)
	add	di,sSkipBytes	; leave room for more bytes on this pass
	jmp	Dump8

exit:

cEnd	bmTranspose

;----------------------------------------------------------------------------
; BOOL	FAR PASCAL IsHorizBandWhite (LPBYTE, WORD)
; LPBYTE lpBits
; WORD	wByteCount
;
; This routine returns TRUE if every byte in miniband 
; (lpBits to lpBits + wByteCount, contiguous) has the value 0xFF (white)
;
;
; Pictoral view of bitmap in memory:
;
;           <------------------ x ----------------------->
;           ++++++++++++++++++++++++++++++++++++++++++++++
;           +                                            +
;           +                                            +
;           +                                            +
; lpBits--> +--------------------------------------------+<-
;           +                                            + |
;           +      Horizontal Mini-Band                  + y 
;           +         x * y = wByteCount bytes           + |
;           +--------------------------------------------+<-
;           +                                            +
;           +                                            +
;           +                                            +
;           +--------------------------------------------+
;           +                                            +
;           +                                            +
;           +                                            +
;           ++++++++++++++++++++++++++++++++++++++++++++++
;
;
; Assumptions:	wByteCount < 64k, wByteCount divisible by 8
;
;----------------------------------------------------------------------------

cProc	IsHorizBandWhite,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpBits
	parmW	wByteCount

cBegin	IsHorizBandWhite

	lds	si,lpBits		; ds:si = lpBits 

	mov	cx,wByteCount		; free up bp register for use as
	push	bp			; general index register
	
	shiftr	cx,2			; cx = wByteCount/4

	mov	di,si			; position four pointers
	add	di,cx			; (si, di, bp, bx) to beginning,
	mov	bp,di			; 1/4, 2/4, and 3/4 of data
	add	bp,cx			; respectively
	mov	bx,bp			;
	add	bx,cx			;

	mov	dx,0FFFFh		; dx = 0xFFFF = white (on screen)

	shr	cx,1			; set loop count for words (not bytes)
	mov	ax,2			; ax = 2 byte pointer increment (word)

CheckPtrs:
	and	dx,[si]
	and	dx,[di]
	and	dx,ds:[bp]
	and	dx,[bx]
	cmp	dx,0FFFFh
	jne	IsHorizExitFalse	; exit if any pointer non-white

	add	si,ax
	add	di,ax
	add	bp,ax
	add	bx,ax			; increment pointers

	loop	CheckPtrs		; loop through whole miniband

	mov	ax,1			; return TRUE
	jmp	IsHorizExit

IsHorizExitFalse:
	xor	ax,ax			; return FALSE

IsHorizExit:
	pop	bp			; restore bp

cEnd	IsHorizBandWhite

;----------------------------------------------------------------------------
; BOOL	FAR PASCAL IsVertBandWhite (LPBYTE, WORD, WORD, WORD, WORD, WORD, WORD)
; LPBYTE lpBits
; WORD wWidthOffset	\\ offset from lpBits to beginning of band
; WORD wVertBandWidth
; WORD wWidthBytes	\\ amount to add to pointer to advance to next scanline
; WORD wScanCount	\\ physical number of scanlines (includes color mult.)
; WORD wScansPerSeg	\\ physical number of scanlines per segment -
;			\\    set equal to wScanCount if only one segment
; WORD wSegmentInc
;
; This routine returns TRUE if every byte in vertical band 
; (beginning: lpBits + wWidthOffset, height: wScanCount, width: wVertBandWidth)
; has the value 0xFF (white)
;
;
; Pictoral view of bitmap in memory:
;
;           <---------------wWidthBytes------------------>
;          wWidthOffset wVertBandWidth
;           <----------><----->
; lpBits--> ++++++++++++++++++++++++++++++++++++++++++++++<- <-
;           +     |     |     |     |     |     |     |  + |  |
;           +     |     | V   |     |     |     |     |  + |  | wScansPerSeg
;           +     |     | e   |     |     |     |     |  + |  |
;           +     |     | r   |     |     |     |     |  + |  |
; Segment-> +-----|-----|-t---|-----|-----|-----|-----|--+ | <-
; Boundary  +     |     | i   |     |     |     |     |  + |
;           +     |     | c   |     |     |     |     |  + |
;           +     |     | a   |     |     |     |     |  + | wScanCount
;           +     |     | l   |     |     |     |     |  + |
;           +-----|-----|-----|-----|-----|-----|-----|--+ |
;           +     |     | M   |     |     |     |     |  + |
;           +     |     | i B |     |     |     |     |  + |
;           +     |     | n a |     |     |     |     |  + |
;           +     |     | i n |     |     |     |     |  + |
;           +-----|-----|---d-|-----|-----|-----|-----|--+ |
;           ++++++++++++++++++++++++++++++++++++++++++++++<-
;
;
;----------------------------------------------------------------------------

cProc	IsVertBandWhite,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpBits
	parmW	wWidthOffset
	parmW	wVertBandWidth
	parmW	wWidthBytes
	parmW	wScanCount
	parmW	wScansPerSeg
	parmW	wSegmentInc

cBegin	IsVertBandWhite

	lds	si,lpBits		; ds:si = lpBits
	add	si,wWidthOffset

	mov	ax,wScanCount
	mov	bx,ax			; bx = wScanCount
	sub	ax,wScansPerSeg		; ax = wScanCount - wScansPerSeg

	mov	di,wWidthBytes
	sub	di,wVertBandWidth	; di = wWidthBytes - wVertBandWidth

	mov	dl,0FFh			; dl = 0xFF (white)


VHeightLoop:
	mov	cx,wVertBandWidth

VWidthLoop:
	cmp	[si],dl
	jne	IsVertExitFalse         ; Exit FALSE if non-white byte
	inc	si
	loop	VWidthLoop

	dec	bx
	jz	IsVertExitTrue          ; Exit TRUE if all bytes are white

	cmp	bx,ax
	je	VSeg                    ; new segment?

	add	si,di                   ; reset & inc scanline pointer
	jmp	VHeightLoop

VSeg:	sub	ax, wScansPerSeg        ; set next segment index

	mov	cx,ds
	add	cx,wSegmentInc
	mov	ds,cx                   ; increment segment
	mov	si,wWidthOffset         ; set offset
	jmp	VHeightLoop

IsVertExitFalse:
	xor	ax,ax			; return FALSE
	jmp	IsVertExit

IsVertExitTrue:
	mov	ax,1			; return TRUE

IsVertExit:

cEnd	IsVertBandWhite


;-----------------------* TIFF_Comp *---------------------------------------
;
;  The HP TIFF spec provides for two different encoding methods:
;  (1) a string of n literal bytes is transmitted as is
;  preceeded by a control byte with the value (n - 1).
;
;  (2) a string of n characters all the same, is transmitted as
;  that character preceeded by a control byte with the value -(n - 1)
; 
;  In both cases n <= 127.
;
;  A string of 2 or more identical characters is most efficiently
;  processed in compressed format except if a pair of characters
;  is preceeded and followed by non-repeating characters.
;
;  This function will produce a maximally compressed string.
;
;  The main parsing of the string is performed in the LITERAL block.
;  this block identifies occurances of REPEAT strings and XMITS
;  whatever has been processed to that point.
;  REPEAT processing results if the first two bytes in an input block
;  are identical.
;
;  Thus the LITERAL BLOCK  will terminate literal processing when:
;
;  129 chars have been assembled, or:
;  no chars remain in SrcBuffer, or:
;  a string of three or more identical chars is encountered, or:
;  if the last two chars in the block are pairs, they are not XMITTED
;  with the rest of the literal block.
;
;  Action:  reads in data from lpSrcBuf and applies TIFF compression
;           writing the result to lpTgtBuf.
;
;  return value:  number of bytes written to lpTgtBuf
;-------------------------------------------------------------------------


cProc TIFF_Comp   <FAR, PUBLIC>, <ds,es,di,si>

    parmD   lpSrcBuf
    parmD   lpTgtBuf
    parmW   nSrcBytes       ;  also tracks number of unprocessed SrcBytes

    ; reg bx  is used to hold an adjustment to the number of bytes
    ; accumulated in the current block.  This adjustment will be used
    ; to determine the number of bytes transmitted, to exclude terminating
    ; pairs and triples from the literal block.
    ;
    ; reg dx will hold nSrcBytes  for more speed

cBegin TIFF_Comp

    cld                     ; process strings from low to high memory
    mov     dx, nSrcBytes
    lds     si, lpSrcBuf
    les     di, lpTgtBuf
ECnewBlock:
    cmp     dx, 1           ;  are there two or more bytes to process?
    ja      ECaskIsPair     ;  yes - see if first two are identical
    jne     ECzeroBytes     ;  not above nor equal to 1, must be zero
    mov     ah, DS:[si]     ;  no - just one byte, load this into ah
    xor     al, al          ;  load control byte value of zero in al
    stosw                   ;  write both bytes out
ECzeroBytes:
    jmp     ECexit          ;  we are finished

ECaskIsPair:                ;  are the first two bytes identical?
    mov     WORD PTR (lpSrcBuf), si    ; save pointer to beginning of block
    lodsW                   ;  load byte1 into al, byte2 into ah
    cmp     ah, al          ;  is this a Pair?
    jne     ECliteral       ;  perform LITERAL block processing

; REPEAT Block processing
    mov     cx, 126         ;  assume we will have a full block
    cmp     dx, 128         ;  are there enough bytes for a full block?
    jae     ECrepeat        ;  yes - cx is correct
    cmp     dx, 2           ;  no - are there just two bytes?
    je      ECxmitRepeat    ;  yes - then xmit these two
    mov     cx, dx          ;  no - block size will be nSrcBytes 
    sub     cx, 2           ;  of which 2 have already been processed
ECrepeat:                   ;  count number of repeated bytes
    lodsb                   ;  load new byte in al
    cmp     al, ah          ;  is this the same as the prevs byte?
    je      ECmatches       ;  yes
    dec     si              ;  si points to first non-matching char
    mov     cx, 1           ;  break out of loop
ECmatches:
    loop    ECrepeat

ECxmitRepeat:
    mov     bx, si          ; repeated char is already in ah
    sub     bx, WORD PTR (lpSrcBuf)  ; bx is number of bytes in repeat block
    sub     dx, bx          ; update dx    
    mov     al, bl          ; hopefully less than or equal to 128
    dec     al              ; determine control byte -(n - 1)
    neg     al              ; and store in al
    stosw                   ; store both the control byte and char
    jmp     ECnewBlock      ; ready to process another block
                            ; dx is updated and SI points to new src byte
ECliteral:
    xor     bx, bx          ;  bx will be used to reduce BlockSize
                            ;  to exclude Triples and terminating Pairs
    mov     cx, 127         ;  assume we will have a full block
    cmp     dx, 129          ;  are there enough bytes for a full block?
    jae     EClitEntry      ;  yes - cx is correct
    cmp     dx, 2           ;  no - are there just two bytes?
    je      ECXMIT          ;  yes - then xmit just these two
    mov     cx, dx          ;  no - block size will be nSrcBytes
    sub     cx, 2           ;  of which 2 have already been processed
EClitEntry:
    mov     al, ah          ;  move byte2 back al
EClitLoop:
    mov     ah, al
    lodsb
    cmp     ah, al          ; is this a Pair?
    jne     ECEndIfPair
    cmp     cx, 1           ;  any more chars to process in block?
    ja      ECaskIsTriple   ;  yes - see if this is a Triple
    mov     bx, 2           ;  don't include pair in literal block
    jmp     ECXMIT          ;  transmit block up to the terminating pair
ECaskIsTriple:
    lodsb                   ;  grab another byte from block
    dec     cx
    cmp     al, ah          ;  do we have a Triple?
    jne     ECEndIfPair     ;  no - pretend we never saw that pair
; Triple Exists
    mov     bx, 3           ;  don't include triple in literal block
    jmp     ECXMIT          ;  transmit block up to the triple.
ECEndIfPair:
    loop    EClitLoop       ;  nothing special happenned

ECXMIT:                     ; outputs literal string to lpTgtBuf
                            ; assume lpSrcBuf points to start of literal bytes
    mov     cx, si          ;  how many bytes are in this block?
    sub     cx, WORD PTR (lpSrcBuf)  ; place the answer in cx
    sub     cx, bx          ;  make adjustments for termination due to pairs
                            ;  and triples
    cmp     cx, 128         ;  if blocksize is > 128 we must truncate
    jbe     ECblockSizOK
    mov     cx, 128         ; reduce blocksize to maximum allowed
ECblockSizOK:
    mov     si, WORD  PTR  (lpSrcBuf)   ; reset si to start of the block
    sub     dx, cx          ; update number of bytes to be processed
    mov     ax, cx          ; determine control byte value
    dec     ax
    stosb                   ; transmit control byte  (nBytes - 1)
    rep     movsb           ; si now points to first byte of the new block
    jmp     ECnewBlock

ECexit:                     ; return number of bytes output 
    mov     ax, di
    sub     ax, WORD  PTR  (lpTgtBuf)

cEnd TIFF_Comp

;--------------------------* Copy *-----------------------------------------
;	Copy:	copy 'cnt' number of bytes from 'src' to 'dst'
;---------------------------------------------------------------------------

cProc   Copy, <FAR, PUBLIC>, <si,di>

        parmd   dst             ;long destination pointer
        parmd   src             ;long source pointer
        parmw   cnt             ;cnt of bytes

cBegin  Copy
        push    ds
        mov     cx,cnt
        les     di,dst
        lds     si,src
        cld
        rep     movsb
        pop     ds
cEnd    Copy

sEnd nres

END
