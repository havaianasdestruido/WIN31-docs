	.xlist
	include cmacros.inc
	include	gdimisc.h
	include	gdimacro.inc
	include	gdiobj.inc
	include	gdiio.inc
	include	gditype.inc
	include	gdidc.inc
	include gdimeta.inc
	include	gdimetas.inc
	include	gdirgn.inc
	include	gdistock.inc
	include	gdixform.inc
	include gpfix.inc		;from main INC directory
	.list


	ExternFP AllocSelector
	ExternFP FreeSelector
	ExternFP IsBadHugeReadPtr

	externFP farGDIGlobalAlloc
	externFP GlobalAlloc
	externFP GlobalLock
	externFP GlobalUnlock
	externFP GlobalFree

	ExternFP GlobalFix
	ExternFP GlobalUnFix

	externFP PrestoChangoSelector
	externFP OpenFile
	externFP _lread
	externFP _lclose
	externFP IsValidMetaFile
	externFP CreateRectRgn
	externFP CombineRgn
        externFP OffsetRgn
        externFP GetDCOrg
	externFP GetEvent
	externFP RestoreDC
	externFP PlayMetaFileRecord
	externFP SelectObject
	externFP SelectClipRgn
	externFP GetStockObject
	externFP GetViewPortExt
	externFP GetWindowExt
	externFP SetMapMode
	externFP DeleteObject
	externFP SetWindowExt
	externFP SetViewPortExt
	externFP LongPtrAdd

HANDLE	struc
	dw	?
HANDLE	ends

OF_READ	equ	0

extrn	__ahincr:ABS

sBegin DATA
	externW ScratchSel
	externW ScratchSel2
	ExternD	lpfnSelectPal
sEnd DATA


createSeg _METAPLAY,nres,byte,public,CODE
sBegin      nres

	assumes	cs,nres
	assumes ds,nothing
	assumes es,nothing

;-----------------------------------------------------------------------;
; GetMetaFile
;
; Gets a handle to a disk metafile
;
; Entry:
;
; Returns:
;
; Registers Destroyed:
;
; History:
;
;  Tue 29-Oct-1991 11:37:00  -by-  Amit Chatterjee [amitc]
;      If a region has a NULL region in it, we now restore the NULL region
;      back after we are done playing the metafile.
;
;  Wed 19-Jun-1991 09:56:00  -by-  Amit Chatterjee [amitc]
;      Open the file in READ_ONLY mode. In any case it is not allowed to
;      modify a disk based metafile. This will allow us to play read only
;      metafiles.
;
;  Wed 22-Jun-1988 18:16:27  -by-  David N. Weise  [davidw]
;
;-----------------------------------------------------------------------;
cProc	IGetMetaFile,<PUBLIC,FAR,LOADDS>,<di,si>
	parmD	lpFilename

	localW	hMF
cBegin

	mov	ax,SIZE METAFILE
	cwd
	cCall	farGDIGlobalAlloc,<dx,ax>	; allocate space for the header
	mov	hMF,ax
	or	ax,ax
	jz	gmf_error_return_0

	cCall	GlobalLock,<ax> 		; get the header address
	or	dx,dx
	jz	gmf_error_return_1
	mov	di,dx

	mov	si,MetaFileBuffer
	mov	bx,OF_PROMPT or OF_CANCEL or OF_EXIST
	farptr	lpMFB,di,si
	cCall	OpenFile,<lpFilename,lpMFB,bx>	; see if the file exists
	inc	ax
	jz	gmf_error_return_1

	mov	bx,OF_PROMPT or OF_REOPEN or OF_READ
	cCall	OpenFile,<lpFilename,lpMFB,bx>	; see if the file exists
	inc	ax
	jz	gmf_error_return_1
	dec	ax
	mov	si,ax

; Since MetaFileHeader is 0, we could use shortcuts, such as xor bx,bx
; if this is done, make sure to use  errnz MetaFileHeader in case it
; is moved.  t-kensy

	mov	bx,MetaFileHeader
	mov	cx,SIZE METAHEADER
	farptr	lpMFM,di,bx
	cCall	_lread,<ax,lpMFM,cx>		; read the header into memory
	push	ax
	cCall	_lclose,<si>
	pop	ax
	cmp	ax,SIZE METAHEADER
	jnz	gmf_error_return_1
	mov	es,di
	mov	es:[MetaFileHeader].mtType,DISKMETAFILE
	mov	si,hMF
	cCall	GlobalUnlock,<si>
	mov	ax,si
	jmps	gmf_exit

gmf_error_return_1:
	cCall	GlobalUnlock,<hMF>
	cCall	GlobalFree,<hMF>

gmf_error_return_0:
	xor	ax,ax
gmf_exit:
cEnd

;-----------------------------------------------------------------------;
; DeleteBandingMetaFile
;
;
; Entry:
;
; Returns:
;
; Registers Destroyed:
;
; History:
;  Wed 22-Jun-1988 18:16:27  -by-  David N. Weise  [davidw]
;
;-----------------------------------------------------------------------;

	assumes ds,nothing
	assumes es,nothing

cProc	DeleteBandingMetaFile,<PUBLIC,FAR,NODATA>,<di>
	parmW	hMF
cBegin
	mov	ax,hMF
	or	ax,ax
	jz	dbmf_error_return
	mov	di,ax
	cCall	GlobalLock,<ax>
	cmp	ax,dx
	jz	dbmf_error_return
	mov	ax,MetaFileBuffer.szPathName
	mov	bx,MetaFileBuffer
	mov	cx,OF_PROMPT or OF_DELETE
	farptr	lpMFBN,dx,ax
	farptr	lpMFB,dx,bx
	cCall	OpenFile,<lpMFBN,lpMFB,cx>
	cCall	GlobalUnlock,<di>
	cCall	GlobalFree,<di>
dbmf_error_return:
cEnd

;-----------------------------------------------------------------------;
; DeleteMetaFile
;
;
; Entry:
;
; Returns:
;
; Registers Destroyed:
;
; History:
;  Wed 22-Jun-1988 18:16:27  -by-  David N. Weise  [davidw]
;
;-----------------------------------------------------------------------;

	assumes ds,nothing
	assumes es,nothing

cProc	IDeleteMetaFile,<PUBLIC,FAR,NODATA>
	parmW	hMF
cBegin
	mov	ax,hMF
	or	ax,ax
	jz	dmf_exit
	cCall	GlobalFree,<ax>
	mov	ax,1			; return success
dmf_exit:

cEnd
;----------------------------------------------------------------------------;
; BOOL FAR FixUpBogusPublisherMetaFile (LPMETAFILE lpMF, BOOL bUpdateSize)   ;
;									     ;
; Returns: 1     if size was valid.					     ;
;	   0	 if size was not valid at entry. Size is patched up to	     ;
;	   	 be valid on exit if bUpdateSize is true.		     ;
;	  -1     if we get a protection violation while walking the chain of ;
;	 	 records. Nothing is done to the metafile in this case.	     ;
;	  -2     if the input is not a memory metafile. Nothing is fixed up. ;
;									     ;
; History:								     ;
;	This function was added for Windows 3.1 to patch up metafiles 	     ;
;	passed by MS PUBLISHER that had an incorrect size in the header.     ;
;	This function is called from USER at GetClipboardData time	     ;
;									     ;
;       10/30/91 -amitc-  Wrote it.					     ;
;----------------------------------------------------------------------------;
cProc	FixUpBogusPublisherMetaFile,<FAR,PASCAL,PUBLIC>,<si,di>

	parmD	FBPM_lpMF 		;pointer to metafile buffer.
	parmW	bUpdateSize		;update size or not.

	localW	FBPM_bRet		;return status

cBegin	

	mov	FBPM_bRet,-2		;assume invalid metafile format

; exit if the metafile is not a memory metafile.

beg_fault_trap FBPM_Fault

	les	bx,FBPM_lpMF		;es:di -> metafile buffer
	cmp	es:[bx].MetaFileHeader.mtType,MEMORYMETAFILE
	jz	FBPM_Continue		;
	jmp	FBPM_Done		;exit.

FBPM_Continue:

	mov	FBPM_bRet,1		;assume success

; get pointer to start of first record and the size of the header.

	mov	di,es:[bx].MetaFileHeader.mtHeaderSize
	add	bx,di
	add	bx,di			;es:bx -> start of first record.

end_fault_trap

	mov	dx,es			;dx:bx has start of next record
	xor	si,si			;si:di starts with size of header

; walk the records accumulationg the size of each.

FBPM_AddSizeLoop:

; we will enclose the code that accesses the record within a GP fault 
; handler so that we can recover when there is a bad record in the file.

beg_fault_trap	FBPM_Fault

	mov	es,dx

; add the size of the next record. We will accumulate the size in words.
; Be carefull of record spanning segment boundaries. We are assured that
; the first word of the size will atleast always be in current segment.

	mov	ax,es:[bx].rdSize.lo
	cmp	bx, 0FFFAH		;we need to access 2 more words
	ja	FBPM_SegCrossing	;will cross segment.
	mov	dx,es:[bx].rdSize.hi
	mov	cx,es:[bx].rdFunction	;load opcode.

FBPM_UpdateSize:
	add	di,ax
	adc	si,dx

; break out of the loop if the terminator record has been reached.

	jcxz	FBPM_OutOfLoop		;yes.

end_fault_trap

; update pointer to the start of the next record. DX:AX has size in words

	shl	ax,1
	rcl	dx,1			;dx:ax has size in bytes

; es:bx has current pointer. Update the pointer

	add	bx,ax			;update offset
	adc	dx,0			;update segment for overflow
	mov	ax,__ahincr		;selector increment for next 64k seg
	mul	dx			;AX has total selector inc needed
	mov	dx,es			;get base selector
	add	dx,ax			;new selector
	jmp 	short FBPM_AddSizeLoop	;keep going.

FBPM_SegCrossing:

beg_fault_trap	FBPM_Fault_ES_Pushed
	push	es

; we assume that the high word of size can never be as big as 0xffff.

	mov	dx,0ffffh		;assume 2nd word of size in new seg
	cmp	bx, 0FFFCH		
	ja	FBPM_SizeSpansSeg
 	mov	dx,es:[bx].rdSize.hi

FBPM_SizeSpansSeg:

	.errnz  rdSize - 0
	.errnz  rdFunction - 4

	mov	cx,es			;get current selector
	add	cx,__ahincr		;update to next segment
	mov	es,cx			;load segment
	mov	cx,bx			;save current pointer
	xor	bx,bx			;start of segment.
	inc	dx			;was 2nd word of size loaded ?
	jnz	FBPM_LoadOpCode		;yes.
	mov	dx, word ptr es:[bx]	;load 2nd word of size
	inc	dx			;for the dec below
	add	bx,2			;point to the opcode

FBPM_LoadOpCode:
	dec	dx			;compensate for inc done above
	mov	bx,es:[bx]		;load opcode.
	xchg	bx,cx			;cx has opcode, bx original pointer
	pop	es			;restore original es
	jmp	FBPM_UpdateSize		;back into the loop

end_fault_trap

FBPM_OutOfLoop:

; SI:DI has the cumulative size of the records. Compare with the size in the
; header.

beg_fault_trap FBPM_Fault

	les	bx,FBPM_lpMF		;es:bx -> header
	cmp	es:[bx].MetaFileHeader.mtSize.lo,di
	jnz	FBPM_PatchHeaderSize	;bad size in header field
	cmp	es:[bx].MetaFileHeader.mtSize.hi,si
	jz	FBPM_Done		;size is OK. Clean up and return.

FBPM_PatchHeaderSize:

; patch the size only if bUpdateSize is true.

	mov	FBPM_bRet,0		;size was invalid.
	cmp	bUpdateSize,0		;do we need to update size ?
	jz	FBPM_Done		;no.

; store the correct size in the header. Will return 0 in this case.

	mov	es:[bx].MetaFileHeader.mtSize.lo,di
	mov	es:[bx].MetaFileHeader.mtSize.hi,si
	jmp	short FBPM_Done

end_fault_trap

FBPM_Fault_ES_Pushed:

; we come here if we ever GP fault while trying to access the data records.
; which span a segment. In this case ES has been pushed on the stack.
; Return a -1 in this case. Fix the stack too.

	fault_fix_stack
	pop	ax			;balance the stack
	jmp	short FBPM_RetErr	;error.

FBPM_Fault:

; we come here if we ever GP fault while trying to access the data records.
; Return a -1 in this case. Fix the stack too.

	fault_fix_stack

FBPM_RetErr:
	mov	FBPM_bRet,-1		;invalid metafile

FBPM_Done:
	mov	ax,FBPM_bRet		;load the return value.

cEnd
;-----------------------------------------------------------------------;
; PlayMetaFile
;
;
; Entry:
;
; Returns:
;
; Registers Destroyed:
;
; History:
;  Wed 22-Jun-1988 19:22:07  -by-  David N. Weise  [davidw]
;
;-----------------------------------------------------------------------;

	assumes ds,data
	assumes es,nothing

cProc	IPlayMetaFile,<PUBLIC,FAR,LOADDS>,<di,si>
	parmW	hDC
	parmW	hMF

	localW	bPrint
	localW	noObjs
	localW	hObject
	localW	p_hLBrush
	localW	p_hLPen
	localW	p_hLFont
	localW	p_hLPal
	localW	hRegion
	localW	oldMapMode
	localD	lpMF
	localD	lpHandleTable
	localD	lpMR
	localD	oldVprtExt
	localD	oldWndExt
	localW	pDC
	localW	hHandleTable
	localW	p_hClipRgn
	LocalW	bRealDCDest
cBegin
        Valid?  hDC,pmf_error_return,OBJ_DC,OBJ_METAFILE

	xor	ax,ax
	mov	lpMR.hi,ax		; initialize to null
	mov	lpMR.lo,ax
	mov	hHandleTable,ax
	mov	bRealDCDest,ax		; assume playing to a metafile
	inc	ax
	mov	bPrint,ax		; assume success
	dec	ax
	dec	ax
	mov	oldMapMode,ax
	mov	ax,hMF
	or	ax,ax
	jnz	hMF_okay
	jmp	pmf_error_return
hMF_okay:
	mov	si,ax
if 0	; checked by validation layer
	cCall	IsValidMetaFile,<ax>
	or	ax,ax
	jnz	MetaFile_okay
	jmp	pmf_error_return
MetaFile_okay:
endif

; because we are going to be aliasing a selector off of this block,
; we need it to REALLY be locked.  GlobalLock won't do the trick in
; pmode, so we use GlobalFix instead.  since this routine does
; not actually return an lp, we need to "build" one (DX is properly
; set with the selector, AX = offset needs to be 0.
	cCall	GlobalFix,<si>	; REALLY lock the block
	xor	ax,ax
	mov	lpMF.hi,dx
	mov	lpMF.lo,ax
	cmp	ax,dx
	jnz	lpMF_test_size
	jmp	pmf_error_return


lpMF_test_size:

; make sure that the buffer is big enough to hold the entire metafile. Assume
; that it is at least big enough to hold the header. Validate the size for
; memory metafiles only.

	mov	es,dx
	xor	di,di
	cmp	es:[di].mtType,DISKMETAFILE

IFDEF	DEBUG
	jnz	@f
	jmp	lpMF_okay
@@:
ELSE
	jz	lpMF_okay
ENDIF
	push	dx			;save
	mov	ax,word ptr es:[di].MetaFileHeader.mtSize
	mov	dx,word ptr es:[di].MetaFileHeader.mtSize+2

; convert the size in word to size in bytes.

	shl	ax,1
	rcl	dx,1			;dx:ax has size in bytes

	farptr	lpMem,es,di
	farptr	dwSize,dx,ax
	save	<es>			;es:di has pointer. Save it
	cCall	IsBadHugeReadPtr,<lpMem,dwSize>
	pop	dx			;restore selector
	or	ax,ax			;is it valid

IFDEF	DEBUG
	jnz	@f
	jmp	lpMF_okay		;it's ok
@@:
ELSE
	jz	lpMF_okay		;it's ok
ENDIF

        DebugErr DBF_WARNING, "Metafile has incorrect size"

; the size in the header could be invalid. Verify this by calling 
; FixUpBogusPublisherMetafile. If this function returns a negative value it
; would mean that we will not be able to get to the end of the buffer 
; without GP faulting. In this case we will fail the call. Otherwise, we
; will continue with the call and ignore the fact that the size was wrong.
; (the play code itself does not care about the size).

; FixUpBogusPublisherMetafile will be called with a second parameter of zero
; which will instruct it to not update the size. We do not need to do this
; in this case.
;
; -amitc- 12/13/91.

	
	farptr	lpMem,es,di
	save	<dx>			;save selector
	cCall	FixUpBogusPublisherMetafile,<lpMem,0>
	or	ax,ax			;negative return ?
	jge	lpMF_okay		;no. continue

        DebugErr DBF_WARNING, "Metafile is not terminated properly"

; we really need to fail this call, else we will fault as the metafile 
; buffer does not have a terminator record.

	xor	ax,ax			;error in function.
	mov	bPrint,ax		;return code
	jmp	ABORT2			;unlock and leave

lpMF_okay:
	mov	es,dx
	xor	di,di
	mov	ax,es:[di].MetaFileHeader.mtNoObjects
	mov	noObjs,ax
	cwd				; DX:AX = 0 if no object table
	or	ax,ax
	jz	no_handle_table_required

;!!! since the size of a handle is 2 bytes, the mul could be replaced
;!!! by a shift, as well as some other optimizations.  Make sure to use
;!!! a errnz SIZE HANDLE - 2 if this is done.

	mov	bx,SIZE HANDLE
	mul	bx
	add	ax,bx
	mov	bx,GMEM_ZEROINIT+GMEM_MOVEABLE
	cCall	GlobalAlloc,<bx,dx,ax>
	or	ax,ax
	jnz	alloc_okay
        mov     bPrint,ax
	jmp	ABORT2
alloc_okay:
	mov	hHandleTable,ax
	cCall	GlobalLock,ax
	cmp	ax,dx
	jnz	lock_okay
        mov     bPrint,ax
	jmp	ABORT2
lock_okay:
no_handle_table_required:
	mov	lpHandleTable.hi,dx
	mov	lpHandleTable.lo,ax

	mov	bx,hDC			; save the old objects so
	mov	si,[bx] 		; we can put them back

; if we are playing into another metafile, don't save any objects

        mov     cx,[si].MrDCHead.ilObjType
        and     cx,NOT OBJ_FLAGS
	cmp	cx,OBJ_METAFILE
	je	no_region_to_mess_with

	mov	bRealDCDest,1		; NOT playing to a metafile
	mov	ax,[si].hLPen
	mov	p_hLPen,ax
	mov	ax,[si].hLBrush
	mov	p_hLBrush,ax
	mov	ax,[si].hLFont
	mov	p_hLFont,ax
	mov	ax,[si].dchPal
	mov	p_hLPal,ax
	mov	p_hClipRgn,di 		;will stay 0 if rgn is currently NULL
	mov	di,[si].hClipRgn
	or	di,di
	jz	no_region_to_mess_with
	xor	ax,ax
	cCall	CreateRectRgn,<ax,ax,ax,ax>
	or	ax,ax
	jz	no_region_to_mess_with
	mov	p_hClipRgn,ax
	mov	bx,RGN_COPY
	cCall	CombineRgn,<ax,di,di,bx>

no_region_to_mess_with:
play_loop:
	xor	ax,ax
	.errnz	FALSE
	cCall	GetEvent,<lpMF,lpMR, ax>
	mov	lpMR.hi,dx
	mov	lpMR.lo,ax
	cmp	ax,dx
	jz	no_more_events

	cmp	bRealDCDest,0		; going to a metafile?
	jz	no_print_proc		;   yes.  there is no PrintProc
	mov	ax,[si].lpPrintProc.lo
	or	ax,[si].lpPrintProc.hi
	jz	no_print_proc
	xor	ax,ax
	cCall	<[si].lpPrintProc>,<hDC,ax>
	or	ax,ax
	jnz	no_failure

; something went wrong!

	mov	bPrint,ax
	cCall	GetEvent,<lpMF,lpMR,si>
	xor	ax,ax
	cCall	RestoreDC,<hDC,ax>
	jmp	ABORT

no_failure:
no_print_proc:
	cCall	PlayMetaFileRecord,<hDC,lpHandleTable,lpMR,noObjs>
	jmp	play_loop

no_more_events:
ABORT:

; If we fail restoring an object, we need to select some default object
;  so that we can DeleteObject any Metafile-selected objects.

; put the pen back in

	mov	si,hDC
	LMHtoP	bx,si

; if we are playing into another metafile, we do not do any object saving
; or restoring.  skip over normal restoration and make sure map mode
; doesn't get messed with 

	mov	cx,[bx].MrDCHead.ilObjType
        and     cx,NOT OBJ_FLAGS
	cmp	cx,OBJ_METAFILE
	jne	not_playing_into_metafile
	mov	oldMapMode,0
	jmp	no_hClip

not_playing_into_metafile:
	cCall	SelectObject,<si,p_hLPen>
	or	ax,ax
	jnz	pen_back_in
	mov	ax,BLACK_PEN
	cCall	GetStockObject,<ax>
	cCall	SelectObject,<si,ax>
pen_back_in:

; put the pen brush in

	cCall	SelectObject,<si,p_hLBrush>
	or	ax,ax
	jnz	brush_back_in
	mov	ax,BLACK_BRUSH
	cCall	GetStockObject,<ax>
	cCall	SelectObject,<si,ax>
brush_back_in:
	xor	ax,ax
	cCall	lpfnSelectPal,<si,p_hLPal,ax>

; put the font back in

	cCall	SelectObject,<si,p_hLFont>
	or	ax,ax
	jnz	font_back_in

; If we cannot select the original font back in, we select the system font.
;  This will allow us to delete the metafile font selected.  To insure
;  that the system font gets selected, we reset the DC's transform to
;  default.  After the selection, we restore this stuff.

	cCall	GetViewportExt,<si>
	mov	oldVprtExt.hi,dx
	mov	oldVprtExt.lo,ax
	cCall	GetWindowExt,<si>
	mov	oldWndExt.hi,dx
	mov	oldWndExt.lo,ax
	mov	ax,MM_TEXT
	cCall	SetMapMode,<si,ax>
	mov	oldMapMode,ax

	mov	ax,SYSTEM_FONT
	cCall	GetStockObject,<ax>
	cCall	SelectObject,<si,ax>

	cCall	SetMapMode,<si,oldMapMode>
	cCall	SetWindowExt,<si,(oldWndExt.lo),(oldWndExt.hi)>
	cCall	SetViewportExt,<si,(oldVprtExt.lo),(oldVprtExt.hi)>
font_back_in:

; NOTE: if p_hClipRgn is NULL, the DC had a NULL region to start with. In 
; this case we need to select a NULL region back in.
;
; -amitc- 10/29/91.

	mov	di,p_hClipRgn
	or	di,di
	jz	select_hClip

        cCall   GetDCOrg,<si>           ; translate by -DCOrg to compensate
                                        ; for translation in SelectObject
        neg     ax
        neg     dx
        cCall   OffsetRgn,<di,ax,dx>

select_hClip:
	cCall	SelectClipRgn,<si,di>	; this call allows a NULL
	or	di,di			; was a NULL region ?
	jz	no_hClip		; nothing to delete.
	cCall	DeleteObject,<di>
no_hClip:

	les	di,lpMF
	mov	cx,es:[di].MetaFileHeader.mtNoObjects
	jcxz	done_with_handletable
	les	di,lpHandleTable
free_all_objects:
	mov	ax,es:[di]
	or	ax,ax
	jz	nothing_to_free
	push	cx
	push	es
	cCall	DeleteObject,<ax>
	pop	es
	pop	cx
nothing_to_free:
	inc	di
	inc	di
	.errnz	SIZE HANDLE - 2
	loop	free_all_objects
	    
; If we fiddled with the map mode because we could not restore
;  the original font, then maybe we can restore the font now.

done_with_handletable:
	cmp	oldMapMode,0
	jbe	dint_fiddle
	cCall	SelectObject,<si,p_hLFont>
dint_fiddle:
	mov	di,hHandleTable
	or	di,di
	jz	no_hhandletable
	cCall	GlobalUnlock,<di>
	cCall	GlobalFree,<di>
no_hhandletable:

ABORT2:
; unlock the metafile.  use GlobalUnFix because we used GlobalFix
; to lock it down (see above)
	cCall	GlobalUnFix,<hMF>
       mov	ax,bPrint
pmf_error_return:
cEnd

;--------------------------Public-Routine-------------------------------;
; ReadMetaMagicList
;  
; Description: Searches a list of magic numbers for a match of the
;	parameter.  The list contains all magic numbers handled by the
;	default case of IPlayMetaFileRecord.  If the magic # is not
;	found (and it is not a special case in IPlayMetaFileRecord)
;	then it is not a supported magic #.
;	NOTE: 0 is not a valid magic #.  It will always fail.  (So do not
;	add it as the first byte of MetaMagicList!)
;
; Entry: 	
;
; Returns: 	magic	: if success
;		0	: if failure
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: 
;
; History:
; 4 Dec 91	-by-	Raymond E. Endres	[rayen]
;	Wrote it.
;-----------------------------------------------------------------------;

MetaMagicList	db	001h,002h,003h,004h,005h,006h,007h,008h,009h,00ah
		db	00bh,00ch,00dh,00eh,00fh,010h,011h,012h,013h,014h
		db	015h,016h,017h,018h,019h,01ah,01bh,01ch,01dh,01eh
		db	01fh,020h,027h,02ch,02eh,030h,031h,048h,04ch,04dh
		db	04fh,050h,052h,05eh,0f8h,0fdh,0feh
MMStopFlag	db	000h
MMListLength	equ	MMStopFlag - MetaMagicList + 1


cProc	ReadMetaMagicList,<NEAR,PUBLIC>,<si,di>

	ParmW	magic

cBegin
	cld
	push	cs
	pop	es			; get the code segment
	lea	di,MetaMagicList	; get the table
	mov	cx,MMListLength		; get the table length
	mov	ax,magic		; get the parm (see NOTE above for 0)
	repne	scasb			; search for the parm (AL - ES:[DI])
	jcxz	MMFailed
	jmps	MMSuccess
MMFailed:
	xor	ax,ax	 		; fail returns 0
MMSuccess:

cEnd


;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL CallMetaFunction(HDC,DWORD,short,LPSTR)
; HDC	hDC;
; DWORD metaFunction;
; short count;
; LPSTR lpParms;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   CallMetaFunction,<FAR,PUBLIC>,<si,di>

	parmw	hDC
	parmd	metaFunction
	parmw	count
	parmd	lpParms

cBegin
	push	hDC		;push the hDC since its always the first arg
	mov	cx,count	;get the word count and check if its zero
	or	cx,cx
	jz	callFun

	mov	bx,ds		;save ds for a moment
	lds	si,lpParms

	mov	ax,ss		;move the contents of lpParms to the stack
	mov	es,ax		;moving the stack pointer
	sub	sp,cx
	sub	sp,cx
	mov	di,sp
	cld
	rep	movsw
	mov	ds,bx		;restore ds

callFun:
	cCall	metaFunction	;jump off to the function

cEnd


;-----------------------------------------------------------------------;
; DIIA
;
; Do It In Assembly, 'cause it's easier!
; We have the probelm of dealing with metafiles that are bigger
; than 64K, a record may stradle the the 64K boundary.	We
; use the scratch selector to rove through the block.  This rountine
; initializes the scratch selector.
;
; Entry:
;	lpMR = pointer to start of metafile records
;
; Returns:
;	DX:AX = same as above, but using scratch selector
;
; Registers Destroyed:
;	BX,CX,ES
;
; History:
;  Sun 18-Dec-1988 19:42:13  -by-  David N. Weise  [davidw]
; Wrote it!
;-----------------------------------------------------------------------;

	assumes ds,data
	assumes es,nothing

cProc	DIIA,<PUBLIC,FAR>,<di,si>
	parmD	lpMR
cBegin
	cCall	PrestoChangoSelector,<SEG_lpMR,ScratchSel>
	mov 	ScratchSel,ax
	cCall	PrestoChangoSelector,<Scratchsel,ScratchSel2>
	mov	dx,ax
	mov	ax,OFF_lpMR
cEnd


;-----------------------------------------------------------------------;
; FakePtrAdd
;
; Entry:
;
; Returns:
;
; Registers Destroyed:
;
; History:
;-----------------------------------------------------------------------;

cProc	FakePtrAdd,<PUBLIC,FAR>

	parmD	lpStuff
	parmD	dwOffset

cBegin
	mov	ax,dwOffset.hi

	mov	cx,OFF_lpStuff
	add	cx,dwOffset.lo
	
	adc	ax,0			; AX = # 64K chunks over base
	mov	dx,__ahincr
	mul	dx

	mov	dx,SEG_lpStuff
	add	dx,ax			; new selector
	mov	ax,cx			; new offset 
cEnd

;-----------------------------------------------------------------------;
; AllocSelectorBlock
;
; allocate a selector to use for accessing what the given lp is
; referencing.
;
; Entry:
;
; Returns: 
;		DX:AX = lp using the newly allocated selector
;
; Registers Destroyed:
;
; History:
;-----------------------------------------------------------------------;

cProc	AllocSelectorBlock,<PUBLIC,FAR>

	ParmD	lpStuff

cBegin
	cCall	AllocSelector,<SEG_lpStuff>
	mov	dx,ax			; new selector
	mov	ax,OFF_lpStuff		; offset to match passed in offset
cEnd


;-----------------------------------------------------------------------;
; FreeSelectorBlock
;
; free the selector associated with the given long pointer.
;
; Entry:
;
; Returns:
;
; Registers Destroyed: ES
;
; History:
;-----------------------------------------------------------------------;

cProc	FreeSelectorBlock,<PUBLIC,FAR>

	ParmD	lpStuff

cBegin
	xor	ax,ax
	mov	es,ax			; make sure ES != freed selector
	cCall	FreeSelector,<SEG_lpStuff>
cEnd

sEnd nres
end
