	Title	GDI Inquire Object - Part 1
	%out	GDIInq1
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: gdiinq1.asm
;
; GDI inquire object - part 1.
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
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdiobj.inc
	include gditype.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdibitm.inc
	.list


	ExternFP GlobalLock		;Lock a global object
	ExternFP GlobalUnlock		;Unlock a global object
	ExternFP LockBitmap		;Lock a bitmap into place
	ExternFP UnlockBitmap		;Unlock a bitmap

wp	equ	word ptr
bptr	equ	byte ptr

extrn	__ahincr:ABS

sBegin	code
assumes cs,code
assumes ds,data

page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetDeviceCapabilities(HDC,short)
; HDC	hDC;
; short index;
;
; Get device capabilities.
; The desired value is returned from the GDIInfo block.
; Return: AX = 0 if error, else AX = desired value.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetDeviceCaps,<FAR,PUBLIC,LOADDS>

	parmw	hDC
	parmw	index

cBegin

	xor	ax,ax			;Assume they gave an index too big
	cmp	index,(SIZE GDIInfo)-2
	ja	ExitGetDeviceCaps	;  They did, return error

	Valid?	hDC,ExitGetDeviceCaps,OBJ_DC,OBJ_METAFILE

; if hDC is a metafile, return appropriate dpTechnology, but
; return 0 for everything else.

        mov     cx,[bx].ilObjType
        and     cx,NOT OBJ_FLAGS
	cmp	cx,OBJ_METAFILE
	jne	not_metafile
	cmp	index,dpTechnology
	jne	ExitGetDeviceCaps	; only check TECHNOLOGY on metafile
	mov	ax,DT_METAFILE		; return metafile technology
	jmps	ExitGetDeviceCaps

not_metafile:
	mov	bx,pPDeviceBlock[bx]

; if asking for version 300 info (palette stuff), but this is a 
; version 200 info block, return error

	cmp	[bx].dpVersion,0300h
	jge	big_version

	cmp	index,dpNumPalReg-2	; is index past start of 300 stuff
	ja	ExitGetDeviceCaps	;   yes.  error

big_version:
	add	bx,index
	mov	ax,wp [bx]
	errnz	PhysGDIInfo

ExitGetDeviceCaps:

cEnd 
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL CopyNormalizedSI()
;
; The given bytes are copied.  The source and or destination
; may span a segment boundary.	Segment selectors are assumed
; to be contiguous and 64K in length.
;
;	Entry:	ds:si --> source bytes
;		  if si = 0, then the next selector is set in ds
;		es:di --> destination bytes
;		dx:ax  =  byte count
;		  dx:ax must be non-zero
;
;	Exit:	ds:si --> past source bytes
;		  if si = 0, then the next segment selector must
;		  be loaded for the pointer to point to the next byte
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	CopyNormalizedSI,<FAR,PUBLIC>

cBegin	<nogen>

	or	si,si			;Update source selector?
	jnz	CopyNormalized		;  No
	mov	bx,ds			;  Yes, compute next
	add	bx,__ahincr		;  adjust segment
	mov	ds,bx
;	jmp	CopyNormalized
	errn$	CopyNormalized

cEnd	<nogen>

;--------------------------Public-Routine-------------------------------;
; CopyNormalized
;
; The given bytes are copied.  The source and or destination
; may span a segment boundary.	Segment selectors are assumed
; to be contiguous and 64K in length.
;
; Entry: DS:SI => source bytes.
;	 ES:DI => destination bytes.
;	 DX:AX = byte count.
;
; Returns: DS:SI => past source bytes.	if SI = 0, then the next segment
;	   selector must be loaded for the pointer to pont to the next byte.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, CX, DX, DI, ES, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

CopyNormalized	proc	near

;	Figure out how many bytes are remaining in the source and
;	destination segments.  We want the smallest of these.
;
;	An offset of 0000 indicates that there are 65536 bytes
;	left in the segment.

	mov	cx,si			;An offset of 0 indicates
	mov	bx,di			; 65536 bytes left
	not	cx			;Work with 1's complement
	not	bx
	cmp	cx,bx			;Want smallest in cx
	jb	SmallestInCX
	xchg	cx,bx

SmallestInCX:
	xor	bx,bx			;Want a double word result incase
	add	cx,1			;  value is 65536
	adc	bx,bx


;	The smallest of the number of bytes remaining in either the
;	destination or source segments is in bx:cx.  It is an inclusive
;	count.	Now compute the minimum of this count for the number of
;	bytes to copy this time.


	sub	ax,cx			;Update byte count, and see if
	sbb	dx,bx			;  there are enough bytes in source
	jnc	HaveTheCount		;There are enough bytes in the source
	add	cx,ax			;New count has to be less than 64K
	xor	bx,bx
	xor	ax,ax			;Show no more bytes remaining
	xor	dx,dx


;	The number of bytes to move is in bx:cx.  The number of bytes
;	that will be left to move after this block is moved is in dx:ax.


HaveTheCount:
	shr	bx,1			;Compute word count
	rcr	cx,1			;'C' set if odd byte to move
	cld
	rep	movsw			;Move as many words a possible
	jnc	SeeAboutNext		;No odd byte to move
	movsb				;Move the odd byte




;	If there are no more bytes to be moved, then we don't want
;	to update the segment registers.  Doing so could cause an
;	exception if the next segment selector loaded was invalid.


SeeAboutNext:
	mov	cx,dx			;Don't update if no more bytes
	or	cx,ax
	jz	ExitCopy		;All bytes have been moved

	or	di,di
	jnz	CopyNormalizedSI
	mov	bx,es
	add	bx,__ahincr		;  adjust segment
	mov	es,bx
	jmp	CopyNormalizedSI


ExitCopy:
	ret
CopyNormalized	endp

page

;--------------------------Public-Routine-------------------------------;
; long FAR PASCAL GetBitmapBits(HBITMAP,long,LPSTR)
; HBITMAP hPhysBitmap;
; long	  count;
; LPSTR   lpBits;
;
; The bits of the bitmap are returned to the caller, up to
; the count specified. Number of bytes returned is returned in
; DX:AX if OK, else DX:AX = 0.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetBitmapBits,<FAR,PUBLIC,LOADDS>

;	parmw	hPhysBitmap		;Handle to physical bitmap
;	parmd	count			;Max number of bytes to xfer
;	parmd	lpBits			;Long pointer where bits go


cBegin	<nogen>

	mov	cx,codeOFFSET CopyFrom	;Copy from bitmap
	jmp	short Bitmapbits

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; long FAR PASCAL SetBitmapBits(HBITMAP,long,LPSTR)
; HBITMAP hPhysBitmap;
; long	  count;
; LPSTR   lpBits;
;
; The given bits are stuffed into the given bitmap, up to
; the count specified.	The number of bytes set is returned in DX:AX
; if OK, else DX:AX = 0.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetBitmapBits,<FAR,PUBLIC,LOADDS>

;	parmw	hPhysBitmap		;Handle to physical bitmap
;	parmd	count			;Max number of bytes to xfer
;	parmd	lpBits			;Long pointer where bits go

cBegin	<nogen>

	mov	cx,codeOFFSET CopyTo	;Copy into bitmap
;	jmp	BitmapBits
	errn$	BitmapBits

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; long FAR PASCAL BitmapBits(HBITMAP,long,LPSTR)
; HBITMAP hPhysBitmap;
; long	  count;
; LPSTR   lpBits;
;
; BitmapBits is the common routine for setting or getting
; the bits of a bitmap.
;
; The bits of the bitmap will either be copied into user space,
; or copied from user space.  The maximum number of bits to copy
; is given by the user.
; Return: DX:AX = count of bytes processed.
;	  DX:AX = 0 if no bytes copied.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	BitmapBits,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hPhysBitmap		;Handle to physical bitmap
	parmd	count			;Max number of bytes to xfer
	parmd	lpBits			;Long pointer where bits go/are

	locald	lpBitmapBits		;Long pointer to bitmap bits
	locald	BytesMoved		;# bytes actually copied
	localw	WidthBytes		;Width on one scan line
	localw	Height			;Height of one plane
	localw	ScansSeg		;Number of scans in a segment
	localw	tHeight 		;Down counter
	localw	tScansSeg		;Down counter
	localw	NextScan		;Offset to next scan of a plane
	localb	NumPlanes		;# planes
	localW	BBProc			;Address of copy routine
	localW	BBProcCmp		; Address to cmp against...



cBegin	BitmapBits

	GDIRequestSem

;;;
%OUT	Offset Fixup!!!
	call	x
x:	pop	ax			; Get true address of x
	sub	ax, codeOFFSET x	; What linker thought it was
	mov	BBProcCmp, cx
	add	cx, ax			; adjust address we were given
	mov	BBProc, cx
;;;

	xor	ax,ax
	mov	OFF_BytesMoved,ax	;Show no bytes moved (or error)
	mov	SEG_BytesMoved,ax
	mov	NextScan,ax		;Assume mono bitamp

	Valid?	hPhysBitmap,BitmapBits70,OBJ_BITMAP

BitmapBits20:
	test	[bx].bmFlags,BITMAP_DEVICE
	jz	non_device_bitmap	; not device bitmap.  

; this is a device bitmap, so the device needs to do the Set/Get

	mov	si,DBB_SET		; assume SET
	cmp	BBProc,codeOFFSET CopyFrom
	jnz	device_bitmap_action
	mov	si,DBB_GET		; it is a GET

device_bitmap_action:
	cCall	LockBitmap,<hPhysBitmap>
	xor	cx,cx

	farptr	lpBitmap,dx,ax
	farptr	dwFlags,cx,si

	mov	bx,hPhysBitmap
	LMHtoP	bx
	mov	bx,[bx].bmpLDevice
	cCall	[bx].OEMBitmapBits,<lpBitmap,dwFlags,count,lpBits>

	cCall	UnlockBitmap,<hPhysBitmap>
	jmps	endit


BitmapBits10:
	jmp	BitmapBits70		;Error, exit

non_device_bitmap:
	cCall	LockBitmap,<hPhysBitmap>;Lock bitmap segment(s)
	jcxz	BitmapBits10		;Lock failed, return error
	push	ds

	mov	ds,dx			;--> the bitmap
	mov	si,ax
	mov	ax,wp bmBits[si]	;--> the actual bits
	mov	OFF_lpBitmapBits,ax
	mov	ax,wp bmBits+2[si]
	mov	SEG_lpBitmapBits,ax



;	Compute the number of bytes to move.  This will be the minimum
;	of the count specified by the caller or the number of bytes in
;	the bitmap.


	mov	ax,wp bmWidthPlanes[si] ;Compute size of the bitmap
	mov	dx,wp bmWidthPlanes+2[si]
	mov	bl,bmPlanes[si]
	cmp	bl,1			;Do a 24*8 multiply
	je	BitmapBits30		;One plane. Skip the multiplication
	mov	cx,dx
	xor	bh,bh
	mul	bx
	jcxz	BitmapBits30		;Width was <64K, dx:ax = size
	xchg	ax,cx			;Width was >=64K, finish computation.
	mov	di,dx			;
	mul	bx
	xchg	ax,dx
	add	dx,di
	xchg	cx,ax

BitmapBits30:
	mov	bx,OFF_count		;Compute total bytes that can be moved
	mov	cx,SEG_count
	sub	bx,ax			;Compute minimum of user's count
	sbb	cx,dx			;  and bytes in the bitmap
	jc	BitmapBits40		;Can move all user requested
	mov	OFF_count,ax		;Can only move what's in the bitmap
	mov	SEG_count,dx

BitmapBits40:
	mov	cx,bmSegmentIndex[si]	;Huge or small bitmap?
	jcxz	BitmapBits50		;  Small bitmap
	call	BitmapBits100		;  Huge bitmap
	jmp	short BitmapBits60

BitmapBits50:
	call	LoadPointers
	mov	ax,OFF_count		;Set number of bytes to move
	mov	dx,SEG_count
	call	BBProc			;Copy the bits

BitmapBits60:
	pop	ds
	cCall	UnlockBitmap,<hPhysBitmap>

BitmapBits70:
	mov	ax,OFF_BytesMoved	;Set # of bytes moved
	mov	dx,SEG_BytesMoved

	GDIClearSem
endit:
cEnd

;--------------------------Public-Routine-------------------------------;
; BitmapBits100
;
; The bitmap is a huge bitmap.	If the bitmap only has a single
; plane, then the scans are contiguous within each segment, and
; can be copied as such.  If multiple planes, then the scans are
; interleaved and cannot be copied directly.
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
; Calls: LoadPointers
;	 LoadNextBitmapPtr
;	 BBProc
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

BitmapBits100	proc	near
	xor	dh,dh
	mov	dl,bmPlanes[si] 	;Single plane?
	cmp	dl,1
	jne	BitmapBits200		;No

	xor	ax,ax			;Compute number of bytes
	sub	ax,bmFillBytes[si]	;  in a segment
	sbb	dl,dh
	call	LoadPointers
	jmp	short BitmapBits140

BitmapBits120:
	call	LoadNextBitmapPtr	;--> next segment of the bitmap

BitmapBits140:
	push	dx			;Save number of bytes in
	push	ax			;  one 64K segment
	call	BBProc			;Copy as many bits from segment as
	pop	ax			;  possible
	pop	dx
	or	cx,cx
	jnz	BitmapBits120
	ret

;	The bitmap is a huge bitmap with multiple planes.  Copy
;	one scan at a time.  This will be slow, but then copying
;	bits in/out of bitmaps is discouraged anyway.

BitmapBits200:
	mov	NumPlanes,dl		;Save plane loop count
	mov	ax,bmWidthBytes[si]	;Save width of a scan
	mov	WidthBytes,ax
	dec	dx			;Compute index to next scan line
	mul	dx			;  of the plane
	mov	NextScan,ax
	mov	ax,bmHeight[si] 	;Save height of the plane
	mov	Height,ax
	mov	ax,bmScanSegment[si]	;Save # scans per segment
	mov	ScansSeg,ax
	call	LoadPointers

BitmapBits220:
	mov	ax,Height		;Set height of one plane
	mov	tHeight,ax

BitmapBits240:
	mov	ax,ScansSeg		;Compute # of scans remaining in
	sub	tHeight,ax		;  the plane
	jnc	BitmapBits260		;Remaining height >= scans per segment
	add	ax,tHeight		;Set count to remaining scans
	mov	tHeight,0		;Show no more remain after these

BitmapBits260:
	mov	tScansSeg,ax		;Set loop count for this segment

BitmapBits280:
	mov	ax,WidthBytes		;Set number of bytes to copy
	xor	dx,dx
	call	BBProc			;Copy the bytes
	jcxz	BitmapBits340		;All bytes have been moved
	dec	tScansSeg		;Any more scans in this segment?
	jnz	BitmapBits280		;  Yes
	mov	ax,tHeight		;Any more scans in the plane?
	or	ax,ax
	jz	BitmapBits300		;No more scans
	call	LoadNextBitmapPtr	;Load next bitmap pointer
	jmp	BitmapBits240

BitmapBits300:
	dec	NumPlanes		;Any more planes?
	jz	BitmapBits340		;  No
	mov	ax,WidthBytes		;--> scan 0 of next plane
	add	OFF_lpBitmapBits,ax
	cmp	BBProcCmp,codeOFFSET CopyTo;--> start of the next plane
	jne	BitmapBits320
	les	di,lpBitmapBits
	jmp	BitmapBits220

BitmapBits320:
	lds	si,lpBitmapBits
	jmp	BitmapBits220

BitmapBits340:
	ret
BitmapBits100	endp

;--------------------------Public-Routine-------------------------------;
; CopyTo
;
; The given bits are copied into the bitmap.
;
; Entry: DX:AX = number of bytes to move.
;	 DS:SI => user source.
;	 ES:DI => next scan of the bitmap.
;
; Returns: CX = 0 if no more bytes to be copied.
;	   DS:SI => user source.
;	   ES:DI => bitmap.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, DX, flags.
;
; Registers Preserved: None.
;
; Calls: CompCountAndCopy
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

CopyTo	proc	near
	call	CompCountAndCopy	;Do all the dirty work here
	add	di,NextScan		;Skip over other colors to next scan
	jcxz	CopyTo10		;No more bytes to copy
	or	si,si			;Update user's segment register?
	jnz	CopyTo10		;  No
	mov	ax,ds
	add	ax,__ahincr		;  adjust segment
	mov	ds,ax

CopyTo10:
	ret
CopyTo	endp

;--------------------------Public-Routine-------------------------------;
; CopyFrom
;
; The given bits are copied from the bitmap.
;
; Entry: DX:AX = number of bytes to move.
;	 DS:SI => bitmap.
;	 ES:DI => user source.
;
; Returns: CX = 0 if no more bytes to be copied.
;	   DS:SI => user source.
;	   ES:DI => bitmap.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, DX, flags.
;
; Registers Preserved: None.
;
; Calls: CompCountAndCopy
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

CopyFrom    proc    near
	call	CompCountAndCopy	;Do all the dirty work here
	add	si,NextScan		;Skip over other colors to next scan
	jcxz	CopyFrom10
	or	di,di			;Update user's segment register?
	jnz	CopyFrom10		;  No
	mov	ax,es
	add	ax,__ahincr		;  adjust segment
	mov	es,ax

CopyFrom10:
	ret
CopyFrom    endp

;--------------------------Public-Routine-------------------------------;
; CompCountAndCopy
;
; Compute number of bytes to copy and copy them.
;
; Entry: DX:AX = number of bytes to try and copy.
;	 DS:SI => source.
;	 ES:DI => destination.
;
; Returns: DS:SI => source.
;	   ES:DI => destination.
;	   CX = 0 if no more bytes to copy.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, DX, flags.
;
; Registers Preserved: None.
;
; Calls: CopyNormalized
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

CompCountAndCopy    proc    near
	mov	bx,OFF_count		;Compute # bytes to move this time
	mov	cx,SEG_count
	sub	bx,ax			;Compute minimum of count and bytes
	sbb	cx,dx			;  in the bitmap/plane
	jnc	CompCountAndCopy10	;Can move all the bytes
	add	ax,bx			;Not all will fit, subtract off portion
	adc	dx,cx			;  that wouldn't fit.

CompCountAndCopy10:
	sub	OFF_count,ax		;Update the count
	sbb	SEG_count,dx
	add	OFF_BytesMoved,ax	;Update # bytes moved
	adc	SEG_BytesMoved,dx
	call	CopyNormalized
	mov	cx,OFF_count		;Set cx = 0 if no more bytes to copy
	or	cx,SEG_count
	ret
CompCountAndCopy    endp

;--------------------------Public-Routine-------------------------------;
; LoadPointers
;
; The source and destination pointers are loaded based on the
; address of BBProc.
;
; Entry: None.
;
; Returns: DS:SI => source for the copy.
;	   ES:DI => destination for the copy.
;
; Error Returns: None.
;
; Registers Destroyed: None.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

LoadPointers	proc	near

; load the sourc and destination pointers based on whether we are
; copying to or from the bitmap.

	cmp	BBProcCmp,codeOFFSET CopyTo    ; copying to bitmap?
	jne	LoadPointers10		    ; jump if not.
	lds	si,lpBits		    ; DS:SI = lpBits.
	les	di,lpBitmapBits 	    ; ES:DI = lpBitmpaBits.
	ret				    ; done.

LoadPointers10: 			    ; copying from bitmap.
	les	di,lpBits		    ; ES:DI = lpBits.
	lds	si,lpBitmapBits 	    ; DS:SI = lpBitmapBits.
	ret				    ; done.
LoadPointers	endp

;--------------------------Public-Routine-------------------------------;
; LoadNextBitmapPtr
;
; The pointer to the next segment of the bitmap is loaded.
; The offset portion is always taken from the original pointer
; so that successive planes can be processed.
;
; Entry: OFF_lpBitmapBits = OFFSET into segment of plane.
;
; Returns: ES:DI updated if copying into the bitmap.
;	   DS:SI updated if copying from the bitmap.
;
; Error Returns: None.
;
; Registers Destroyed: BX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

LoadNextBitmapPtr   proc    near

; the pointer to the next segment of the bitmap is loaded.  this is done
; differently depending on whether we are copying to or from the bitmap.

	cmp	BBProcCmp,codeOFFSET CopyTo    ; copying to bitmap?
	jne	LoadNextBitmapPtr10	    ; jump if not.
	mov	bx,es
	add	bx,__ahincr		    ; ES --> next segment
	mov	es,bx
	mov	di,OFF_lpBitmapBits	    ; DI = OFF_lpBitmapBits.
	ret				    ; done.

LoadNextBitmapPtr10:			    ; copying from bitmap.
	mov	bx,ds
	add	bx,__ahincr		    ; DS --> next segment
	mov	ds,bx
	mov	si,OFF_lpBitmapBits	    ; SI = OFF_lpBitmapBits.
	ret				    ; done.
LoadNextBitmapPtr   endp


;--------------------------Public-Routine-------------------------------;
; CopyBitmap
;
; 	given two bitmap handles, copy the bits from one to the other.
;
; Entry: 	
;
; Returns: 	
;		DX:AX = number of bytes copied between bitmaps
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
cProc	CopyBitmap,<FAR,PUBLIC>

	ParmW	hDestBitmap
	ParmW	hSrcBitmap

cBegin
	cCall	LockBitmap,<hSrcBitmap>

	mov	bx,hSrcBitmap
	LMHtoP	bx
	test	[bx].bmFlags,BITMAP_DEVICE
	jz	copy_src_not_dev

; for device bitmaps, use the special OEM call to do the copy

	push	dx
	push	ax
	cCall	LockBitmap,<hDestBitmap>
	pop	cx
	pop	es

	push	dx
	push	ax			; lpDestBitmap

	mov	ax,DBB_COPY
	cwd
	push	dx
	push	ax			; bitmap to bitmap copy

	push	dx
	push	dx			; count is meaningless

	push	es
	push	cx			; lpSrcBitmap

	mov	bx,hSrcBitmap
	LMHtoP	bx
	mov	bx,[bx].bmpLDevice
	cCall	[bx].OEMBitmapBits

	push	ax
	push	dx			; save the return!
	cCall	UnlockBitmap,<hDestBitmap>
	jmps	CB_cleanup

; straight copy between bitmaps
	
copy_src_not_dev:
	mov	es,dx
	mov	bx,ax

; get total byte count of the bitmap for normal SetBitmapBits
	xor	ax,ax
	cwd				; start with nothing
	xor	cx,cx
	mov	cl,es:[bx].bmPlanes
plane_loop:
	add	ax,es:[bx].bmWidthPlanes.lo
	adc	dx,es:[bx].bmWidthPlanes.hi
	loop	plane_loop

	push	hDestBitmap
	push	dx
	push	ax
	push	es:[bx].bmBits.sel
	push	es:[bx].bmBits.off
	cCall	ISetBitmapBits

	push	ax
	push	dx

CB_cleanup:
	cCall	UnlockBitmap,<hSrcBitmap>
	pop	dx
	pop	ax
cEnd

sEnd


	ifdef	DEBUG
	public	ExitGetDeviceCaps
	public	CopyNormalized
	public	SmallestInCX
	public	HaveTheCount
	public	SeeAboutNext
	public	ExitCopy
	public	BitmapBits10
	public	BitmapBits20
	public	BitmapBits30
	public	BitmapBits40
	public	BitmapBits50
	public	BitmapBits60
	public	BitmapBits70
	public	BitmapBits100
	public	BitmapBits120
	public	BitmapBits140
	public	BitmapBits200
	public	BitmapBits220
	public	BitmapBits240
	public	BitmapBits260
	public	BitmapBits280
	public	BitmapBits300
	public	BitmapBits320
	public	BitmapBits340
	public	CopyTo
	public	CopyTo10
	public	CopyFrom
	public	CopyFrom10
	public	CompCountAndCopy
	public	CompCountAndCopy10
	public	LoadPointers
	public	LoadPointers10
	public	LoadNextBitmapPtr
	public	LoadNextBitmapPtr10
	endif

end
