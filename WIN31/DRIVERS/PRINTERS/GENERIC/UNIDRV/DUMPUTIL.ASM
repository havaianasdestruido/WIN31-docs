;--------------------------------------------------------------------------;
; Module Name: DumpUtil.asm
;   contains routines called from dump.c, resides in DUMP code segment
;
;   Created: 07/09/90   t-andal
;									   ;
;   Copyright (C) 1990 by Microsoft Inc.				   ;
;									   ;
;--------------------------------------------------------------------------;

	title	Generic Library helper routines
	%out	Unidrv
        page    ,132


;	This file contains dump code related utility routines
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
; LPSTR	FAR  PASCAL GetScanAdr(LPBITMAP, WORD)
; LPBITMAP lpBmp
; WORD iScan
;
; This routine returns the address of iScan th scanline
;
; Assumptions:	huge bitmap
;
; Warnings:
;
; Effects:
;
; History:
;----------------------------------------------------------------------------
cProc	GetScanAdr, <FAR, PUBLIC>, <si,di>

	parmd	lpBmp			; long pointer to bitmap
	parmw	iScan			; Scanline

cBegin	GetScanAdr
	push	ds
	lds	si,lpBmp		; load bitmap pointer into es:di
	les	di,bmBits[si]		; get bitmap buffer in es:di
	xor	ah,ah
	mov	al,bmPlanes[si]
	mul	bmWidthBytes[si]	; total width of each scanline
	mov	bx,ax			; bx: total width of scanline
	mov	ax,iScan
	div	bmScanSegment[si]	; ax: segment number
	mov	cx,dx			; save remaining scanlines in cx
	mul	bmSegmentIndex[si]	; multiply quotient by AHINCR
	mov	dx,es			;
	add	ax,dx			; add HIWORD(bmBits)
	xchg	ax,cx			; save segment address in cx
	mul	bx			; ax: remainder scan address
	add	ax,di			; add LOWORD(bmBits)
	mov	dx,cx			; dx <- segment address from cx
					; return value in dx:ax
	pop	ds

cEnd	GetScanAdr

;----------------------------------------------------------------------------
; DWORD	FAR  PASCAL l_mul(WORD, WORD)
; WORD x, y
;
; This routine returns a dword which is the product of x * y.
;
; Assumptions:	both x and y are unsigned.
;
; Warnings:
;
; Effects:
;
; History: added Oct 18, 1990 by PeterWo
;----------------------------------------------------------------------------
cProc	l_mul, <FAR, PUBLIC>

	parmW	x
	parmW	y

cBegin	l_mul
	mov	ax, x
	mul	y			; result placed in DX:AX

cEnd	l_mul


;----------------------------------------------------------------------------
; WORD	FAR  PASCAL l_div(DWORD, WORD)
; DWORD x
; WORD  y
;
; This routine returns a word which is the quotient of x / y.
;
; Assumptions:	both x and y are unsigned.
;
; Warnings:
;
; Effects:
;
; History: added Nov 28, 1990 by PeterWo
;----------------------------------------------------------------------------
cProc	l_div, <FAR, PUBLIC>

	parmW	xmsw            ; most sigificant WORD of x
	parmW	xlsw            ; least sigificant WORD of x
	parmW	y

cBegin	l_div
	mov	ax,  xlsw
        mov     dx,  xmsw
	div	y			; result placed in DX:AX

cEnd	l_div

; -------------------* pseudocode for Unterlace *----------------
;
; void  Unterlace(lpBuffer, rows, columns)
; LPBYTE  lpBuffer;
; WORD  rows, columns;
; {
;    //  interlace each group of bytes in the same column.
;    //  when calling: 
;    //      set rows = interlace
;    //      columns = PhysBlockSize
;    //  limitations:  rows 2 or 3 .
;    
;
;    WORD  i, j, k, PBS2;
;    register  al, ah, ax, bl, bh;
;    BYTE  tgt[4];  // holds interleaved bytes
;
;    k = 0;
;
;    if(rows == 2)
;    {
;        for(i = 0 ; i < columns ; i++, lpBuffer += 2)
;        {
;            ah = lpBuffer[0];
;            al = lpBuffer[columns];  //  hardcoded loading
;
;
;            for(j = 0 ; j < 8 ; j++)
;            {
;                shl     ax, 1
;                shl     bh
;                shl     ax, 1
;                shl     bl
;            }
;            lpBuffer[0] = bh;
;            lpBuffer[columns] = bl;
;        }
;    }
;    
;    else if(rows == 3)
;    {
;        PBS2 = columns << 1;
;
;        for(i = 0 ; i < columns ; i++, lpBuffer += 3)
;        {
;            ah = lpBuffer[0];
;            al = lpBuffer[columns];  //  hardcoded loading
;
;
;            for(j = 0 ; j < 16 ; )
;            {
;                shl     ax, 1
;                shl     tgt[k++]
;                k = (k > 2) ? 0 : k;
;            }
;            al = lpBuffer[PBS2];
;
;            for( ; j < 24 ; )
;            {
;                shl     al, 1
;                shl     tgt[k++]
;                k = (k > 2) ? 0 : k;
;            }
;            lpBuffer[0] = tgt[0];
;            lpBuffer[columns] = tgt[1];
;            lpBuffer[PBS2] = tgt[2];
;        }
;    }
;}
;--------------------------------------------------------------


;-------------------* Unterlace() *----------------------------
;
; void  FAR  PASCAL  Unterlace(lpBuffer, rows, columns)
; LPBYTE  lpBuffer;
; WORD  rows, columns;
; 
; action: interlaces bytes in array lpBuffer
;      see Pseudocode for details
;
; limitations:  row must be 2 or 3
;              lpBuffer  must reside within a segment
;----------------------------------------------------------------

cProc  Unterlace, <FAR, PUBLIC>, <es, di, si>  ; don't bother saving ax, bx, cx, dx

        parmD   lpBuffer
        parmW   rows
        parmW   columns

        LocalW  pbs2
        LocalV  tgt, 4          ; 4 byte array

cBegin  Unterlace

        les     di, lpBuffer  ; load segment register only once
        mov     cx, columns
                        ; initialize loop count to process each column

        cmp     rows, 2
        jne     interlace3

eachCol2:
        mov     di, WORD  PTR (lpBuffer)  ; load address into di
        mov     ah, ES:[di]
        add     di, columns
        mov     al, ES:[di]

        xchg    cx, dx          ; save outer loop count
        mov     cx, 8           ; initialize inner loop count

eachBit2:
        shl     ax, 1
        rcl     bh, 1
        shl     ax, 1
        rcl     bl, 1

        loop    eachBit2

        xchg    cx, dx          ; restore outer loop count

        mov     di, WORD  PTR (lpBuffer)  ; load address into di
        mov     ES:[di], bh
        add     di, columns
        mov     ES:[di], bl
        add     WORD  PTR (lpBuffer), 2         ; increment offset by 2

        loop    eachCol2

interlace3:

        cmp     rows, 3
        je      cont3
        jmp     unterlaceExit

cont3:
        mov     ax, columns
        shl     ax, 1         ; multiply by 2
        mov     pbs2, ax

eachCol3:
        mov     di, WORD  PTR (lpBuffer)  ; load address into di
        mov     ah, ES:[di]
        add     di, columns
        mov     al, ES:[di]

        xchg    cx, dx          ; save outer loop count
        mov     cx, 16           ; initialize inner loop count
        xor     si, si          ; use si to index tgt array
eachBit3:
        shl     ax, 1
        rcl     BYTE  PTR tgt[si], 1
        inc     si
        cmp     si, 2
        jle     noreset
        xor     si, si
noreset:
        loop    eachBit3

        ; another loop for 16 to 24th bits.

        mov     di, WORD  PTR (lpBuffer)  ; load address into di
        add     di, pbs2
        mov     al, ES:[di]
        mov     di, 8           ; initialize inner loop count
eachBit3b:
        shl     al, 1
        rcl     BYTE  PTR tgt[si], 1
        inc     si
        cmp     si, 2
        jle     noresetb
        xor     si, si
noresetb:
        loop    eachBit3b

        xchg    cx, dx          ; restore outer loop count

        ; write out interleaved bytes into lpBuffer

        mov     di, WORD  PTR (lpBuffer)  ; load address into di
        mov     al, BYTE  PTR tgt[0]
        mov     ES:[di], al
        add     di, columns
        mov     al, BYTE  PTR tgt[1]
        mov     ES:[di], al
        add     di, columns
        mov     al, BYTE  PTR tgt[2]
        mov     ES:[di], al
        add     WORD  PTR (lpBuffer), 3         ; increment offset by 3
        loop    eachCol3

unterlaceExit:
cEnd    Unterlace

; StripBlanks: return the length (in bytes) of the first non-zero
; bits segment which exceeds the mini stretch threshold.
;
; Created: PeterWo
; Modified:
;   08/13/91 ZhanW
;	make sure the returned length is never zero, i.e. skip any zero
;	at the beginning even though their length exceeds the threshold.
;	This is necessary to accomodate bad threshold (too small) value
;	compounded by the coarse X movement units.

cProc   stripBlanks, <NEAR, PASCAL, PUBLIC>,<si,di,ds>
    parmW   plpBufPos       ; this pointer is updated to point to
                            ; next group of non - blank bytes.
                            ; note is a near pointer to a far pointer
    parmW   pBytesRemain    ; number of source bytes remaining in buffer
    parmW   threshold       ; number of blank bytes encountered before
                            ; they are replaced by a cursor movement.


    localW  <bytesRead, nBlank>  ; number of nonblank bytes 
                                 ; number of contiguous blank bytes

    ;  ax   holds value of blank char  or  size of run of zeros.
    ;  bx   holds offset to BytesRemain
    ;  cx   holds current value of BytesRemain.
    ;  dx   holds value of cx when run of zeros is encountered.
    ;  ES:di   holds pointer to an element in lpBufPos

cBegin
    cld
    mov  bx, plpBufPos
    les  di, SS:[bx]    ; apply indirection to plpBufPos  (bx)
                        ; so that ES:di  contains lpBufPos

    mov  bx, pBytesRemain       ; offset to BytesRemain.
    mov  cx, SS:[bx]   ; BytesRemain

SBstartloop:
    cmp  cx, threshold
    jb  SBterminate    ; not enough bytes to continue processing
    xor  ax, ax        ; character to match is zero
    
SBLookForBlankChar:
    cmp  al, ES:[di]    
    jz   SBFoundBlank    ; ES:di  points to first blank char
    inc  di            ; points to next char
    loop  SBLookForBlankChar

SBFoundBlank:     
    cmp  cx, threshold ; are there enough bytes left to exceed threshold?
    jb  SBterminate     ; no

    mov  dx, cx         ; store old cx

SBLookForNonBlank:
    cmp  al, ES:[di]
    jnz  SBFoundNonBlank  ; ES:di points to first non blank char (if any)
    inc  di            ; points to next char
    loop  SBLookForNonBlank

SBFoundNonBlank:
    mov  ax, dx         ; preserve dx for possible future reference
    sub  ax, cx         ; how many zero bytes do we have?
    cmp  ax, threshold
    jae  SBexitloop     ; run of blanks is large enough to move cursor
    
    jmp  SBstartloop

SBexitloop:
    mov  ax, SS:[bx]    ; BytesRemain
    
    sub  ax, dx         ; returnvalue = bytesRemain - oldCX;
			; this is number of non zero bytes to transmit
    jz	 SBstartloop	; if len = 0, continue. (ZhanW 08/13/91)

    mov  SS:[bx], cx    ; new value for BytesRemain
    mov  bx, plpBufPos
    mov  SS:[bx], di    ; store new offset into lpBufPos
    jmp   SBexit

SBterminate:    ; not enough bytes to exceed theshold
    mov  ax, SS:[bx]  ; Transmit all bytes in buffer, unable to 
                      ; find a stretch of blanks large enough
                      ; to justify moving cursor.
    mov  WORD  PTR  SS:[bx], 0   ; clear  BytesRemain

SBexit:
cEnd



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
; Warnings:
;
; Effects:
;
; History:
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


; ========================================================================
; BOOL FAR PASCAL TransposeBitmap(LPSTR, LPSTR, WORD, WORD, WORD, WORD)
;
; This function transposes a column of bytes in the landscape-mode
; bitmap for a band, 8 * heightbytes scanlines high, into a scanline
; buffer of 8 scanlines by heightbytes bytes per scanline.
; note because of the need to perform transpose in blocks of 8 x 8 bits
; we must processes scanlines in groups of 8.  so any leftover scanlines
; will be ignored.  The width of each output scanline will be precisely
; heightbytes.
;
; taken from peterbe's  HPPCL dumputil.a
; fixed up and modified to perform 90 or 270 degree transpose
;       by PeterWo  01-09-91
;       added checks for pure whiteness or blackness.
;       if entire column of bytes is pure white or black,
;       no transpose is performed, just copy heightbytes * 8 bytes
;       to output buffer.
; ========================================================================

cProc TransposeBitmap, <FAR, PUBLIC>,<si,di>

	parmD	lpBM			; top of column in landscape bitmap
                                        ; assume this points in the first
                                        ; scanline of the segment.
	parmD	lpBuf			; origin of buffer.
	parmW	widthbytes		; width of band bitmap in bytes
	parmW	heightbytes		; height of band / 8.
	parmW	lastline		; offset of last valid scanline
                                        ; in the segment.
					; 04 apr 90 peterbe & t-bobp
					;	    for huge bitmaps
        parmW   chirality               ; 90  for Laserjet
                                        ; 270 for Paintjet

cBegin TransposeBitmap

	push	ds
	lds	si,lpBM			; point to top of column in band
	mov	dx,widthbytes		; get dimensions in registers, too.
	mov	cx,heightbytes
	jcxz	TBExitA 		; if (heightbytes == 0) exit
    REPT  3
        shl     cx, 1                   ; cx contains number of bytes in col.
    ENDM
	mov	al, byte ptr ds:[si]	; is this pure white or black?
        cmp     al, 0FFh                ; if so, all subsequent bytes 
        je      TBchkTheRest            ; must match this one 
        cmp     al, 0h
        jne     ChiralCheck             ; otherwise start transpose

TBchkTheRest:
        dec     cx                      ; already read one byte
TBLoopA:
        ;  if entire column is comprised of NULL bytes,
        ;  don't bother with transposing.
	cmp	si, lastline		; check if at last line
	jae	TBNextSegA		; move to next segment if so
	add	si, dx			; SI += widthbytes
	cmp	byte ptr ds:[si], al	; check for match
	jne	ChiralCheck		; if no match, start transpose
	loop	TBLoopA 		; go to next byte
        jmp     TBclone                 ; clone al to output buffer

TBNextSegA:
	mov	si, word ptr[lpBM]	; offset of first line in segment
	mov	bx, ds			; reset data segment
	add	bx, __AHINCR		; move by segment increment index
	mov	ds, bx			; set data segment
	cmp	byte ptr ds:[si], al	; check for match
	jne	ChiralCheck		; if no match, start transpose
	loop	TBLoopA 		; go to next byte
        jmp     TBclone                 ; clone al to output buffer

TBExitA:
        xor     ax, ax
        jmp     TBExit                  ; return (0)

TBclone:                 ; write al to output buffer heightbytes * 8 times
        cld                             ; process string from low to high
	les	di,lpBuf		; origin of output bitmap.
	mov	cx,heightbytes
    REPT  3
        shl     cx, 1                   ; cx contains number of bytes in col.
    ENDM
        rep     stosb                   ; write al to output buffer
        jmp     TBFound                 ; exit

ChiralCheck:    ;  rotate 90 or 270 degrees counterclockwise?
        mov     ax, 90
        cmp     ax, chirality
        je      TBrot90                 ; if not 90, assume user wants 270.
        jmp     TBrot270
TBrot90:
        ;  perform landscape rotation for Laserjets (90 deg counterclockwise)
	lds	si,lpBM			; point to top of column in band
	les	di,lpBuf		; origin of output bitmap.
	mov	dx,widthbytes		; get dimensions in registers, too.
	mov	bx,heightbytes
	mov	cx,bx			; move height count into cx

TB90LoopY:				; do this heightbytes times
	mov	heightbytes, cx 	; .. handles 8 x 8 pixel block.
	mov	cx,8			; do 8 byte of input at a time
TB90Loop8:
	push	di			; save dest. offset
	mov	al,byte ptr ds:[si]	; get byte from input
    REPT 8				; shift 8 bits from bmp. to scanlines.
	shr	al,1			; (1) right bit of input -> carry
	rcl	byte ptr es:[di],1	; rotate carry into scanline byte.
	add	di,bx			; DI += heightbytes
    ENDM
	pop	di			; reset DI for next horiz. line
        cmp     cx, 1                   ; if we have processed all bytes
        jne     TB90notFinished         ; no need to access another segment.
        mov     ax, heightbytes         ; peek also at outer loop count
        cmp     ax, 1
        je      TB90noSeg
TB90notFinished:                        
        cmp	si, lastline
	jae	TB90NextSeg
TB90noSeg:
	add	si, dx			; SI += widthbytes
	loop	TB90Loop8		; go do next byte ...
	inc	di			; next byte in output scanlines..
	mov	cx, ax
	loop	TB90LoopY		; go do next 8 x 8 pixel block ...
	jmp	TBFound		        ; Quit function
TB90NextSeg:
	mov	si, word ptr[lpBM]	; offset of first line in segment
	mov	ax, ds			; reset data segment
	add	ax, __AHINCR		; move by segment increment index
	mov	ds, ax			; set data segment
	loop	TB90Loop8		; go do next byte ...
	inc	di			; next byte in output scanlines..
	mov	cx, heightbytes
	loop	TB90LoopY		; go do next 8 x 8 pixel block ...
	jmp	TBFound		        ; Quit function

TBrot270:       
        ;  perform  landscape rotation for Paintjets (270 deg CCW)
	lds	si,lpBM			; point to top of column in band
	les	di,lpBuf		; origin of output bitmap.
        add     di, heightbytes
        dec     di                      ; move to end of dest scanline
	mov	dx,widthbytes		; get dimensions in registers, too.
	mov	bx,heightbytes
	mov	cx,bx			; move height count into cx

TB270LoopY:				; do this heightbytes times
	mov	heightbytes, cx 	; .. handles 8 x 8 pixel block.
	mov	cx,8			; do 8 byte of input at a time
TB270Loop8:
	push	di			; save dest. offset
	mov	al,byte ptr ds:[si]	; get byte from input
    REPT 8				; shift 8 bits from bmp. to scanlines.
	shl	al,1			; (1) right bit of input -> carry
	rcr	byte ptr es:[di],1	; rotate carry into scanline byte.
	add	di,bx			; DI += heightbytes
    ENDM
	pop	di			; reset DI for next horiz. line
        cmp     cx, 1                   ; if we have processed all bytes
        jne     TB270notFinished        ; no need to access another segment.
        mov     ax, heightbytes         ; peek also at outer loop count
        cmp     ax, 1
        je      TB270noSeg
TB270notFinished:                        
	cmp	si, lastline
	jae	TB270NextSeg
TB270noSeg:
	add	si, dx			; SI += widthbytes
	loop	TB270Loop8			; go do next byte ...
	dec	di			; next byte in output scanlines..
	mov	cx, ax
	loop	TB270LoopY		; go do next 8 x 8 pixel block ...
	jmp	TBFound		        ; Quit function
TB270NextSeg:
	mov	si, word ptr[lpBM]	; offset of first line in segment
	mov	ax, ds			; reset data segment
	add	ax, __AHINCR		; move by segment increment index
	mov	ds, ax			; set data segment
	loop	TB270Loop8		; go do next byte ...
	dec	di			; next byte in output scanlines..
	mov	cx, heightbytes
	loop	TB270LoopY	        ; go do next 8 x 8 pixel block ...
        
TBFound:
	mov	ax, 1			; return: data found
TBExit:
	pop	ds

cEnd TransposeBitmap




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
; Warnings:
;
; Effects:
;
; History:
;  Created from dmTranspose in Brute.asm:
;    Fri 23-Jan-1987 09:58:32	-by-	Kent Settle	    [kentse])
; Update:
;  Added sSkipBytes param to leave room in dest for multiple bytes per pin pass
;    07/10/90  t-andal
;----------------------------------------------------------------------------

;---------------------------Pseudo-Code---------------------------------;
; VOID FAR PASCAL bmTranspose(LPSTR,LPSTR,short, short)
; LPSTR lpSrc, lpDst;
; short sWidthBytes;
; short sSkipBytes;	// sSkipBytes = BytesPerPinPass - 1
; {
;   DS:SI => lpSrc;
;   ES:DI => lpDst;
;
;   scancount = ABS(sWidthBytes);
;
;   pscan => lpSrc;  // temporary pointer //
;
;   if (sWidthBytes < 0)     // if sWidthBytes < 0, work backwards
;   {			    // from the end of the lpSrc //
;	pscan => last byte of lpSrc;
;   }
;
; Load8:
;   bytecount = 8;
;
;   starting with pscan, load every sWidthBytes byte into AL,AH,BL,BH,
;    CL,CH,DL,DH;
;
;   SI = AX;
;   AH = AL;
;
;   while (bytecount--)
;   {
;	rotate the most significant bits from the 8 bytes just read
;	in into AX;
;
;	ES:DI = AX;		// store the byte, inc DI //
;	ES:DI += sSkipBytes;	// skip bytes that will be filled by subsequent
;				//   calls to bmTranspose
;   }
;
;   if (scancount > 0)	// more scans to do //
;   {
;	pscan++;
;	jump to Load8;	// go do the next set of bytes //
;   }
; }
;-----------------------------------------------------------------------;

cProc	bmTranspose,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpSrc
	parmD	lpDst
	parmW	sWidthBytes
	parmW	sSkipBytes	;bytes to skip after writing dest byte
				; (BytesPerPinPass - 1)

	LocalW	scancount	;bytes in a scan
	LocalW	bytecount	;inner loop count
	LocalW	pscan		;temp source pointer

cBegin	dmTranspose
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

cEnd	dmTranspose

;----------------------------------------------------------------------------
; VOID FAR PASCAL bmUnInterlace (LPBYTE,WORD,WORD,WORD,WORD,WORD,WORD,WORD)
; LPBYTE lpBits
; WORD wWidthOffset
; WORD wBytesPerNPins
; WORD wBytesPerPinPass
; WORD wWidthBytes
; WORD wScanCount	\\ physical number of scanlines (includes color mult.)
; WORD wScansPerSeg	\\ physical number of scanlines per segment -
;			\\    set equal to wScanCount if only one segment
; WORD wSegmentInc
;
; This routine "uninterlaces" bytes for printer output.  The data is split
; into n ( = interlace factor) sections, each of which is composed of every
; nth pixel.  The sections are sent to the printer in consecutive passes, 
; each offset one pixel lower than the previous.  In this manner, the original
; image is realized in n times the resolution that is possible in a single
; pin head pass.
;
; The routine loops through the height (# of scanlines) of the bitmap and
; uninterlaces BytesPerNPins bytes on each scanline.  The calling routine
; loops in the width direction, and passes the appropriate offset.
;
; Assumptions:  wWidthBytes is a multiple of wBytesPerNPins
;
; Warnings:
;
; Effects:
;
; History: Created 7/14/90   t-andal
;          Update  8/3/90    t-andal
;            Changed to include multi-segment bitmaps
;----------------------------------------------------------------------------

cProc	bmUnInterlace, <FAR, PUBLIC>, <si,di,ds>

	parmD	lpBits
	parmW	wWidthOffset
	parmW	wBytesPerNPins
	parmW	wBytesPerPinPass
	parmW	wWidthBytes
	parmW	wScanCount
	parmW	wScansPerSeg
	parmW	wSegmentInc

	LocalB	bInterlace		; interlace factor
	LocalB	bICount			; local counter (bInterlace)
	LocalW	iNextSeg		; index of scanline on next segment boundary

cBegin	bmUnInterlace

	cld
	mov	ax,wScanCount
	sub	ax,wScansPerSeg
	mov	iNextSeg,ax		; iNextSeg = wScanCount - wScansPerSeg

	cmp	wBytesPerNPins,2
	jne	General
	jmp	SCase2			; use fast code for special case

General:
	mov	di,sp			; use buffer on stack
	mov	ax,ss
	mov	es,ax			; ...and reference via es:di

	mov	ax,wBytesPerNPins
	mov	bx,wBytesPerPinPass
	div	bl			; assume one byte
	mov	bInterlace,al		; bInterlace = bICount =
	mov	bICount,al		;        wBytesPerNPins/wBytesPerPinPass


	lds	ax,lpBits
	add	ax,wWidthOffset		; ax = first bitmap byte offset

YLoop:
	mov	cx,wBytesPerNPins
	mov	bx,ax			; bx = last bitmap byte offset
	add	bx,cx

	mov	si,ax
	sub	di,cx
	rep	movsb			; copy to local buffer
	mov	si,ax
	sub	di,wBytesPerNPins	; reset pointers
UIBytes:
	mov	cx,8			; set bit counter
	mov	dl,es:[di]		; dl = buffer value
	
UIBits:
	mov	dh,[si]			; dh = bitmap value
	shl	dl,1			; shift bit off of buffer
	rcl	dh,1			; rotate into source
	mov	[si],dh			; put back in bitmap
	add	si,wBytesPerPinPass	; rotate bitmap pointer
	cmp	si,bx			; at last byte?
	jb	NxtBit

	mov	si,ax			; reset bitmap pointer
NxtBit:	loop	UIBits

	inc	di
	dec	bICount
	jnz	NxtBte			; current bitmap byte finished?
	inc	ax			; update bitmap reset
	mov	si,ax			; reset bitmap pointer
	mov	dl,bInterlace
	mov	bICount,dl		; reset bInterlace Count

NxtBte:	cmp	di,sp
	jne	UIBytes			; loop for wBytesPerNPins bytes

	dec	wScanCount
	jz	UnIntExit

	mov	cx,wScanCount
	cmp	cx,iNextSeg
	je	UISeg			; new segment?

	mov	ax,bx			; no new segment: reset & inc pointers
	sub	ax,wBytesPerNPins
	add	ax,wWidthBytes
	jmp	YLoop

UISeg:	mov	cx,wScansPerSeg
	sub	iNextSeg,cx		; iNextSeg -= wScansPerSeg
	mov	cx,ds
	add	cx,wSegmentInc
	mov	ds,cx			; increment segment
	mov	ax,wWidthOffset		; set offset
	jmp	YLoop

; Fast code for special case, wBytesPerNPins = 2
; (similar to general case, but uses only registers)

SCase2:
	mov	dx,wScanCount
	lds	si,lpBits
	add	si,wWidthOffset

YLoop2:
	mov	al,[si+1]
	mov	ah,[si]
	mov	cx,8
UIBits2:
	shl	ax,1
	rcl	bl,1
	shl	ax,1
	rcl	bh,1

	loop	UIBits2
	
	mov	[si],bx
	dec	dx
	jz	UnIntExit

	cmp	dx,iNextSeg
	je	UISeg2

	add	si,wWidthBytes
	jmp	YLoop2

UISeg2:	mov	cx,wScansPerSeg
	sub	iNextSeg,cx		; iNextSeg -= wScansPerSeg
	mov	cx,ds
	add	cx,wSegmentInc
	mov	ds,cx
	mov	si,wWidthOffset
	jmp	YLoop2

UnIntExit:

cEnd	bmUnInterlace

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
; Warnings:
;
; Effects:
;
; History: Created 7/16/90   t-andal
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
; Assumptions:
;
; Warnings:
;
; Effects:
;
; History: Created 7/30/90   t-andal
;----------------------------------------------------------------------------
;                              Pseudo-code
;----------------------------------------------------------------------------
;
;   lpBits += wWidthOffset;
;   iNextSeg = wScanCount - wScansPerSeg;
;   for (iScan = wScanCount;;)
;       {
;       for (iByte = wVertBandWidth; iByte; --iByte)
;           if (*lpBits++ != 0xFF)
;               return(FALSE);
;
;       if (!(--iScan))
;           return(TRUE);
;
;       if (!(iScan == iNextSeg))
;           lpBits += (wWidthBytes - wVertBandWidth);
;       else
;           {
;           iNextSeg -= wScansPerSeg;
;           lpBits = (DS + wSegmentInc):(wWidthOffset);
;           }
;       }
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

;----------------------------------------------------------------------------
; VOID	FAR  PASCAL ConvertColor(LPBYTE,LPBYTE,LPBYTE,WORD,WORD,WORD,WORD);
;
; LPBITMAP lpBmp		// pointer to bitmap structure
; LPBYTE lpBlack		// pointer to black (dest) buffer
; LPBYTE lpCyan			// pointer to cyan (dest) buffer
; WORD wYOffset			// offset in scanline for red (source) pointer
; WORD wblocklen		// dest plane separation
; WORD wBytesPerPinPass
; WORD wInterlace
;
; This routine converts (r)ed, (g)reen, and (b)lue planes to (c)yan, (m)agenta, 
; (y)ellow, and blac(k) planes (without inversion), re-ordering bytes for
; dot-matrix printer format.  For a given bit, if all (r,g,b) planes are 0, 
; then the bit is set to 0 in the k plane and 1 in (c,m,y) planes, otherwise 
; the bit is set to 1 in the k plane and to (r,g,b) in (c,m,y) planes.  
;
; Assumptions: called from HCDump, landscape only (huge color landscape)
;
; Warnings: this routine does NOT invert bits, but DOES re-order bytes  
;           for printer ready output
;
; Effects:
;
; History: Created 7/19/90   t-andal
;          Major Update 7/25/90   t-andal
;            Changed to include outer (scanlines) loop
;----------------------------------------------------------------------------
;                              Pseudo-code
;----------------------------------------------------------------------------
;
;   // set initial pointer values
;   lpr = lpBmp->bmBits + wYOffset;
;   lpc = lpCyan + wblocklen - wBytesPerPinPass;
;   lpk = lpBlack + wblocklen - wBytesPerPinPass;
;
;   // convert RGB color model to CMYK model, starting from
;   // the upper right corner of the band to the left
;
;   iNextSeg = lpBmp->bmHeight - wScansPerSeg;
;   for (iScan = lpBmp->bmHeight;;)
;   // decrement & check at end of loop
;       {
;       //fill buffers from right to left, each time for sNPins.
;       for (wICount = wInterlace; wICount > 0; --wICount)
;           {
;           // convert byte by byte.
;           for (wByteCount = BytesPerPinPass; wByteCount > 0; --wByteCount)
;               {
;               *lpk = *lpr | *(lpr + wWidthBytes) | *(lpr + 2*wWidthBytes);
;               *lpc = *lpr | ~*lpk;
;               *(lpc + wblocklen) = *(lpr + wWidthBytes) | ~*lpk;
;               *(lpc + 2*wblocklen) = *(lpr + 2*wWidthBytes) | ~*lpk;
;
;               lpr++;
;               lpc++;
;               lpk++;
;               }
;           // reset & increment buffer pointers for the next pass
;           lpk += (wblocklen - wBytesPerPinPass);
;           lpc += (wblocklen * lpBmp->bmPlanes - wBytesPerPinPass);
;           }
;       // reset & increment buffer pointers for the next pass
;       lpk -= (wblocklen * wInterlace + wBytesPerPinPass);
;       lpc -= (wblocklen * wInterlace * lpBmp->bmPlanes + wBytesPerPinPass);
;
;       if (!(--iScan))
;           break;
;
;       if (!(iScan == iNextSeg))
;           lpr += (wWidthBytes * bmPlanes - wBytesPerPinPass * wInterlace)
;       else
;           {
;           iNextSeg -= wScansPerSeg;
;           lpr = (DS + wSegmentInc):(wYOffset);
;           }
;
;       }
;
;----------------------------------------------------------------------------

cProc	ConvertColor,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpBmp
	parmD	lpBlack
	parmD	lpCyan
	parmW	wYOffset
	parmW	wblocklen
	parmW	wBytesPerPinPass
	parmW	wInterlace

	LocalW	wByteCount	; wBytesPerPinPass counter
	LocalW	kSeg		; stores black pointer segment
	LocalW	iScan		; scanline index
	LocalW	iNextSeg	; index of scanline on next segment boundary
	LocalW	wICount		; wInterlace counter
	LocalW	wScansPerSeg
	LocalW	wWidthBytes
	LocalW	wSegmentInc	; amount to inc bitmap segment by

; The following locals hold constant values used to reset a pointer after
; an inner loop termination and increment or decrement the pointer for the 
; enclosing loop.  They are calculated once, at the beginning of the routine 
; for maximum speed.  (Increments are added and Decrements are subtracted)
;
; Notation: (pointer)Res(Inc/Dec)(inner loop name)

	LocalW	kResIncByteOR
	LocalW	cResIncByteOR
	LocalW	kResDecILoop
	LocalW	cResDecILoop
	LocalW	rResIncILoop

cBegin	ConvertColor

	lds	si,lpBmp

; Define Locals for convenient access:
	mov	ax,bmWidthBytes[si]
	mov	wWidthBytes,ax

	mov	ax,bmScanSegment[si]
	mov	wScansPerSeg,ax

	mov	ax,bmHeight[si]
	mov	iScan,ax

	mov	ax,bmSegmentIndex[si]
	mov	wSegmentInc,ax

; Define Reset & Inc/Dec constants:
	mov	bx,wblocklen
	mov	cx,wBytesPerPinPass
	xor	dh,dh
	mov	dl,bmPlanes[si]
	mov	di,dx

	mov	ax,bx
	sub	ax,cx
	mov	kResIncByteOR,ax; kResIncByteOR = - (wBytesPerPinPass) 
				;                 + (wblocklen)

	mov	ax,bx
	mul	di
	sub	ax,cx
	mov	cResIncByteOR,ax; cResIncByteOR = - (wBytesPerPinPass)
				;                 + (wblocklen*bmPlanes)

	mov	ax,bx
	mul	wInterlace
	mov	dx,ax
	add	ax,cx
	mov	kResDecILoop,ax	; kResDecILoop = + (wblocklen*wInterlace)
				;                + (wBytesPerPinPass)
	
	mov	ax,dx
	mul	di
	add	ax,cx
	mov	cResDecILoop,ax	; cResDecILoop = + (wblocklen*wInterlace*bmPlanes)
				;                + (wBytesPerPinPass)	

	mov	ax,cx
	mul	wInterlace
	mov	cx,ax
	mov	ax,wWidthBytes
	mul	di
	sub	ax,cx
	mov	rResIncILoop,ax	; rResIncILoop = - (wBytesPerPinPass*wInterlace)
				;                + (wWidthBytes*bmPlanes)

; Set initial pointers for lpRed, lpBlack, lpCyan

	lds	di,bmBits[si]	; ds = SEGMENT lpRed
	mov	si,di
	add	si,wYOffset	; si = lpRed + wYOffset

	sub	bx,wBytesPerPinPass
	les	di,lpCyan
	add	di,bx		; di = OFFSET lpCyan + wblocklen-wBytesPerPinPass
	mov	dx,es		; dx = SEGMENT lpCyan

	les	cx,lpBlack
	add	cx,bx		; cx = OFFSET lpBlack + wblocklen-wBytesPerPinPass
	mov	kSeg,es		; kSeg = SEGMENT lpBlack

	mov	ax,iScan
	sub	ax,wScansPerSeg
	mov	iNextSeg,ax	; iNextSeg = iScan - wScansPerSeg

SLoop:
	mov	ax,wInterlace
	mov	wICount,ax	; reset wICount

ILoop:
	mov	ax,wBytesPerPinPass
	mov	wByteCount,ax	; reset wByteCount

ByteOR:
	mov	bx,wWidthBytes
	mov	al,[si]		; al = *lpRed
	or	al,[si+bx]	; al = al | *lpGreen
	shl	bx,1
	or	al,[si+bx]	; al = al | *lpBlue
	mov	es,kSeg
	mov	bx,cx
	mov	es:[bx],al	; *lpBlack = *lpRed | *lpGreen | *lpBlue

	not	al		; al = ~*lpBlack

	mov	ah,al
	or	ah,[si]
	mov	es,dx
	mov	es:[di],ah	; *lpCyan = *lpRed | ~*lpBlack

	mov	bx,wWidthBytes
	mov	ah,al
	or	ah,[si+bx]
	mov	bx,wblocklen
	mov	es:[di+bx],ah	; *lpMagenta = *lpGreen | ~*lpBlack

	mov	bx,wWidthBytes
	shl	bx,1
	mov	ah,al
	or	ah,[si+bx]
	mov	bx,wblocklen
	shl	bx,1
	mov	es:[di+bx],ah	; *lpYellow = *lpBlue | ~*lpBlack

	inc	si
	inc	di
	inc	cx

	dec	wByteCount
	jnz	ByteOR

	; Reset & inc ptr offsets after ByteOR:
	add	cx,kResIncByteOR
	add	di,cResIncByteOR

	dec	wICount
	jnz	ILoop

	; Reset & dec ptr offsets after ILoop (lpBlack, lpCyan):
	sub	cx,kResDecILoop
	sub	di,cResDecILoop

	dec	iScan
	jz	ConvColExit

        ; Compute next lpRed
	mov	ax,iScan
	cmp	ax,iNextSeg
	je	CCSeg		; new segment?

	add	si,rResIncILoop	; no new segment: reset & inc si
        jmp     SLoop

CCSeg:	sub	ax,wScansPerSeg
	mov	iNextSeg,ax	; iNextSeg -= wScansPerSeg

	mov	ax,ds
	add	ax,wSegmentInc
	mov	ds,ax		; increment segment
	mov	si,wYOffset	; reset offset
	jmp	SLoop

ConvColExit:

cEnd	ConvertColor

;----------------------------------------------------------------------------
; VOID	FAR  PASCAL RemoveBlack(LPBYTE, LPBYTE, WORD, WORD);
; LPBYTE lpRed			// Pointer to red plane
; LPBYTE lpBlack		// Pointer to black plane
; WORD wPlaneSep		// separation between r,g,b bits
; WORD wByteCount
;
; This routine removes black bits from (r,g,b) planes, and puts them in the
; k plane.  For a given bit, if all (r,g,b) planes are 0, then the bit is set
; to 0 in the k plane and 1 in (r,g,b) planes, otherwise the bit is set to 1 
; in the k plane and unchanged in (r,g,b) planes.
;
; Assumptions: 
;
; Warnings: this routine does NOT invert bits or re-order bytes for 
;           printer ready output
;
; Effects:
;
; History: Created 7/21/90   t-andal
;----------------------------------------------------------------------------

cProc	RemoveBlack,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpRed
	parmD	lpBlack
	parmW	wPlaneSep
	parmW	wByteCount

cBegin	RemoveBlack

	lds	si,lpRed	; ds = SEGMENT lpRed, si = OFFSET lpRed
	les	di,lpBlack	; es = SEGMENT lpBlack, di = OFFSET lpBlack

	mov	cx,wByteCount
	mov	bx,wPlaneSep	; bx = 1 x wPlaneSep
	mov	dx,bp		; save bp in dx
	mov	bp,bx
	shl	bp,1		; bp = 2 x wPlaneSep

	shr	cx,1		; cx = wByteCount / 2, CF = wByteCount % 2
	jnc	WordOR

; wByteCount not divisible by 2, process extra byte, then process by word:
	mov	al,[si]		; al = *lpRed
	or	al,[si+bx]	; al = al | *lpGreen
	or	al,ds:[si+bp]	; al = al | *lpBlue
	mov	es:[di],al	; *lpBlack = *lpRed | *lpGreen | *lpBlue

	cmp	al,0FFh		; all white/
	je	Skip1		; no black...

	not	al		; al = ~*lpBlack

	or	[si],al		; *lpRed = *lpRed | ~*lpBlack
	or	[si+bx],al	; *lpGreen = *lpGreen | ~*lpBlack
	or	ds:[si+bp],al	; *lpBlue = *lpBlue | ~*lpBlack

Skip1:	inc	si
	inc	di
	cmp	cx,0
	je	RemBlkExit	; only one byte...

WordOR:
	mov	ax,[si]		; ax = *lpRed
	or	ax,[si+bx]	; ax = ax | *lpGreen
	or	ax,ds:[si+bp]	; ax = ax | *lpBlue
	mov	es:[di],ax	; *lpBlack = *lpRed | *lpGreen | *lpBlue

	cmp	ax,0FFFFh	; all white/
	je	Skip2		; no black...

	not	ax		; ax = ~*lpBlack

	or	[si],ax		; *lpRed = *lpRed | ~*lpBlack
	or	[si+bx],ax	; *lpGreen = *lpGreen | ~*lpBlack
	or	ds:[si+bp],ax	; *lpBlue = *lpBlue | ~*lpBlack

Skip2:	add	si,2
	add	di,2

	loop	WordOR

RemBlkExit:
	mov	bp,dx		; restore bp

cEnd	RemoveBlack


;----------------------------------------------------------------------------
; WORD	FAR  PASCAL FindLeftBound(LPBYTE, WORD, WORD)
; LPBYTE lpBits
; WORD wWidthBytes
; WORD wScanlines
;
; This routine returns the number of bytes  from
; the lefthand side of the bitmap of the first non-white data
;
;
; Assumptions: OFFSET lpBits + wScanlines * wWidthBytes < 64k,
;              wWidthBytes > 1
;
; Warnings: 
;
; Effects:
;
; History: Created 7/30/90   t-andal
;       modified  5/13/91   peterwo     returns value to nearest byte.
;----------------------------------------------------------------------------

cProc	FindLeftBound,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpBits			; long pointer to bitmap bytes
	parmW	wWidthBytes		; #bytes per scanline
	parmW	wScanlines		; scanlines in this segment

cBegin	FindLeftBound

	lds	di,lpBits		; ds:di = lpBits	

	mov	bx,wWidthBytes
	mov	dx,0FFFFh
	xor	ax,ax

	shr	bx,1
	jnc	FLBEven

	; Process extra byte if wWidthBytes odd
	rcl	bx,1
	mov	cx,wScanlines
	mov	si,di

ByteColumnLoop:
	cmp	[si],dl
	jne	FndLftBndExit		; exit when pointer non-white
	add	si,bx			; advance to next row in column
	loop	ByteColumnLoop

	inc	ax
	jmp	RowLoop

FLBEven:
	shl	bx,1
RowLoop:
	mov	cx,wScanlines
	mov	si,di
	add	si,ax

ColumnLoop:
	cmp	[si],dx
	jne	IsColWhiteLoop		; now check low byte of column
	add	si,bx			; advance to next row in column
	loop	ColumnLoop

	;Left bound not in this column...
	add	ax,2			; advance to next column
	cmp	ax,bx
	jb	RowLoop
        jmp     FndLftBndExit

                                        ; we're not finished yet
	                                ; see if the low column
IsColWhiteLoop:	                        ; has any nonwhite bytes.
	cmp	[si],dl
	jne	FndLftBndExit		; exit when pointer non-white
	add	si,bx			; advance to next row in column
	loop	IsColWhiteLoop

        inc     ax                      ; the lower byte is all white.
FndLftBndExit:

cEnd	FindLeftBound

;----------------------------------------------------------------------------
; VOID	FAR  PASCAL Invert(LPBYTE, WORD)
; LPBYTE lpBits
; WORD wByteCount
;
; This routine inverts (1's complement) the bits at lpBits for wByteCount bytes
;
; Assumptions: OFFSET lpBits + wByteCount < 64k,
;
; Warnings: 
;
; Effects:
;
; History: Created 7/31/90   t-andal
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
; VOID	FAR  PASCAL ResetAdjacent(LPBYTE, WORD, WORD)
; LPBYTE lpBits
; WORD wByteCount
; WORD wBytesPerPinPass
;
; This routine resets adjacent dots so that three consequtive dots will 
; not be printed.  To do this three bytes are examined:
; PREVS, MIDDLE, NEXT.  the MIDDLE byte is modified according to:
; MIDDLE = MIDDLE  and  (PREVS  nand  NEXT).
;
; Remember: a byte in memory is output vertically to the printer,
; so adjacent output dots are corresponding bits separated by wBytePerPinPass
; bytes in memory.
;
; Assumptions: OFFSET lpBits + wByteCount < 64k,
;
; Warnings: 
;
; Effects: modifies buffer in lpBits with new data.
;
; Registers:  cx  - outer loop count: initially wBytesPerPinPass
;                   inner loop count: initially wByteCount/wBytesPerPinPass
;             bx  - initial value for inner loop count
;             al  - current (middle) Byte
;             dl  - previous Byte
;             dh  - next Byte
;             di  - points to current Byte  (used to write modified byte
;                       to lpBits)
;             si  - points to next Byte  (used to read in next Byte)
;
; History: Created 8/16/90   t-andal
;               modified 4/30/91  peterwo   to permit printing of
;                       two pixel wide objects.
;----------------------------------------------------------------------------

cProc	ResetAdjacent,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpBits
	parmW	wByteCount
	parmW	wBytesPerPinPass

cBegin	ResetAdjacent


        xor     dx, dx                  ; clear high word of dividend
	mov	ax,wByteCount           ; low word of dividend
	mov	cx,wBytesPerPinPass     ; divisor
        div     cx                      ; ax is the inner loop count
        sub     ax, 2                   ; don't twiddle bytes at each end
        jc      RAterminate             ; ax went negative, must terminate
        jz      RAterminate             ; ax is zero, must terminate
        mov     bx, ax                  ; bx stores inner loop count

RAouterLoop:                            ; cx holds count of BytesPerPinPass
	lds	si,lpBits		; ds:si = lpBits	
        inc     WORD PTR (lpBits)       ; points to next byte in the first
                                        ; slice (if any)
        mov     dl, [si]                ; load dl with previous byte.
        add     si, wBytesPerPinPass
        mov     di, si                  ; di points to current byte
        add     si, wBytesPerPinPass    ; si points to next byte
        mov     al, [di]                ; al holds current byte;
        push    cx
        mov     cx, bx                  ; load inner loop count

RAinnerLoop:                            ; for each slice
        mov     dh, [si]                ; dh holds next byte;
        and     dl, dh
        not     dl                      ; dl = dl  NAND  dh
        and     dl, al                  ; dl holds revised current byte.
        mov     [di], dl                ; store new value of current byte
                                        ; this is the previous byte next time
        mov     al, dh                  ; todays next byte is tommorrows
                                        ; current byte.
        mov     di, si                  ; the next byte becomes the current one
        add     si, wBytesPerPinPass    ; si points to next byte
        loop    RAinnerLoop

        pop     cx                      ; restore outer loop count
        loop    RAouterLoop

RAterminate:
cEnd	ResetAdjacent




;----------------------------------------------------------------------------
; VOID	FAR  PASCAL shiftbits(LPDV, LPBYTE, WORD)
; LPDV lpdv
; LPBYTE lpBits
; WORD wByteCount
;
; This routine transforms 24 pin 3 byte output (8 pins per byte) to 4 byte
; output (6 pins per byte).  Data is read in the 3 byte form from lpBits,
; and output 4 bytes at a time by calling WriteSpoolBuf.
;
; Assumptions: OFFSET lpBits + wByteCount < 64k,
;              wByteCount divisible by 3
;
; Warnings: does not deal with noadjacent dots
;
; Effects:
;
; History: Created 8/16/90   t-andal
;----------------------------------------------------------------------------

cProc	shiftbits,<FAR,PUBLIC>,<ds,si,di>

	parmD	lpdv
	parmD	lpBits
	parmW	wByteCount

	LocalD	rgchOut			; local buffer

cBegin	shiftbits

	lds	si,lpBits		; ds:si = lpBits
	lea	di,rgchOut		; ss:di = &rgchOut
	mov	cx,wByteCount

sbLoop:
	mov	ah,[si]
	mov	al,[si+1]
	mov	bh,al
	mov	bl,[si+2]

	shiftl	bx,2
	and	bh,00111111b
	shiftr	bl,2
	shiftr	ax,2
	shiftr	al,2

	; fill buffer bytes (left to right):
	mov	ss:[di],ah
	mov	ss:[di+1],al
	mov	ss:[di+2],bh
	mov	ss:[di+3],bl

	push	cx
	mov	dx,4
	Arg	<lpdv,ss,di,dx>
	cCall	<far ptr WriteSpoolBuf>
	pop	cx

	add	si,3
	sub	cx,3
	jg	sbLoop

cEnd	shiftbits





;-----------------------* LJ_IIP_Comp *----------------------------------
;
;  The HP Tiff spec provides for two different
;  encoding methods:
;  a string of n literal bytes is transmitted as is
;  preceeded by a control byte with the value (n - 1).
;
;  a string of n characters all the same, is transmitted as
;  that character preceeded by a control byte with the value -(n - 1)
; 
;  in both cases n <= 127.
;
;  a string of 2 or more identical characters is most efficiently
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
;  129 chars have been assembled
;  no chars remain in SrcBuffer
;  a string of three or more identical chars is encountered
;  if the last two chars in the block are pairs, they are not XMITTED
;  with the rest of the literal block.
;
;  Action:  reads in data from lpSrcBuf and applies TIFF compression
;           writing the result to lpTgtBuf.
;
;  WORD  FAR  PASCAL  LJ_IIP_Comp(lpSrcBuf, lpTgtBuf, nSrcBytes)
;       LPBYTE  lpSrcBuf
;       LPBYTE  lpTgtBuf
;       WORD    nSrcBytes
;
;  return value:  number of bytes written to lpTgtBuf
;-------------------------------------------------------------------------


cProc LJ_IIP_Comp   <FAR, PUBLIC>, <ds,es,di,si>

    parmD   lpSrcBuf
    parmD   lpTgtBuf
    parmW   nSrcBytes       ;  also tracks number of unprocessed SrcBytes

    ; reg bx  is used to hold an adjustment to the number of bytes
    ; accumulated in the current block.  This adjustment will be used
    ; to determine the number of bytes transmitted, to exclude terminating
    ; pairs and triples from the literal block.
    ;
    ; reg dx will hold nSrcBytes  for more speed

cBegin LJ_IIP_Comp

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

cEnd LJ_IIP_Comp










;----------------------------------------------------------------------------
; short FAR  PASCAL NewSetBound (LPBYTE FAR *, LPSHORT, WORD, WORD)
; LPBYTE FAR *lplpBuf		\\ pointer to pointer to buffer
; LPSHORT lplen 		\\ pointer to length of non-matching portion
; WORD fFunc;
; WORD wPattern;		\\ the 16-bit pattern to check against
;
; This routine removes contiguous bytes which match the given pattern
; from both sides of lpBuf, and returns the x value (in bytes) from
; the lefthand side of the scanline to the first non-matching data. Normally,
; the pattern is "0xFFFF" which represents "white" in B/W printing.
;
; Assumptions:
;
; Warnings: 
;
; Effects:
;
; History: Created 7/27/90   t-andal
;----------------------------------------------------------------------------
RES_BO_LEADING_BLNKS    equ     1h
RES_BO_TRAILING_BLNKS   equ     2h

cProc	NewSetBound,<FAR,PUBLIC>,<ds,si,di>

	parmD	lplpBuf
	parmD	lplen
	parmW	fFunc
	parmW	wPattern

        localW  fRightOnly

cBegin	NewSetBound

        mov     ax, fFunc
        test    ax, RES_BO_LEADING_BLNKS
        jz      SBNoLeadingBlnks
        test    ax, RES_BO_TRAILING_BLNKS
        jz      SBLeadingOnly
        xor     ax, ax
        mov     fRightOnly, ax          ; remove blanks from both ends
        jmp     SetBound                ; by clearing fRightOnly
SBLeadingOnly:        ; cannot string only leading blanks!
        xor     ax, ax
        jmp     SBerror                 ;  return 0

SBNoLeadingBlnks:
        test    ax, RES_BO_TRAILING_BLNKS
        jz      SBLeadingOnly           ;  do nothing by request.
        mov     ax, 1
        mov     fRightOnly, ax          ;  remove blanks from right side only

SetBound:
	les	di,lplpBuf
	lds	si,es:[di]		; ds:si = *(lplpBuf)

	les	di,lplen		; es:di = lplen

	mov	bx,es:[di]		; bx = *(lplen)

	xor	ax,ax			; ax = 0
	mov	dx,wPattern		; dx = 0xFFFF (white) or
					; 0x0000 (no invert)
	mov	di,2			; di = 2 (word increment)

	add	si,bx			; si = *(lplpBuf) + *(lplen)

	shr	bx,1			; check if bx even...
	jnc	SBEven

	; Process extra byte if *(lplen) odd
	dec	si
	cmp	[si],dl			; look at last byte...
	je	SBEven			; if white, continue from right

	inc	si			; otherwise, restore si
	shl	bx,1			; ...and bx
	add	bx,1
	jmp	RightLoopDone		; ...and skip loop from right

SBEven:	
	shl	bx,1
	add	bx,di
RightLoop:
	sub	bx,di
	jle	SetBndExit
	sub	si,di
	cmp	[si],dx
	je	RightLoop

        inc     si                      ; assume only the low byte is
        dec     bx                      ; non blank
        cmp     [si],dh
        je      RightLoopDone           ; correct... high byte is blank.
        inc     si                      ; wrong ... add 2 to si and
        inc     bx                      ; restore bx.

RightLoopDone:
	cmp	fRightOnly,ax
	jne	SetBndExit		; only set bound on right

	sub	si,bx			; reset si = *(lplpBuf)
LeftLoop:
	cmp	[si],dx
	jne	LeftLoopDone

	add	ax,di			; return value in ax
	add	si,di
	sub	bx,di			; if this branch is executed, then
	jmp	LeftLoop		;   lpBuf is not all white

LeftLoopDone:

	les	di,lplpBuf		; es:di = lplpBuf
	mov	es:[di],si		; LOWORD(*(lplpBuf)) = si

SetBndExit:

	les	di,lplen		; es:di = lplen
	mov	es:[di],bx		; *(lplen) = bx
SBerror:
cEnd	NewSetBound



sEnd nres

END
