	title	Helper Routines
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: helper.asm
;
; Helper routines.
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
?HELPER = 1			; Dont define ValidateHandle
	include gdimacro.inc
	include gdiobj.inc
        include gdistock.inc
	include gditype.inc
	include gdiinfo.inc
	include gdibitm.inc
	include gdidc.inc
	include	gdipal.inc
	include gdimem.inc
        include gpfix.inc
	.286p
	.list

INITATOMHEAPSIZE    equ 1024
NUM_ATOM_BINS	    equ 101
	externFP LocalInit
	externFP LocalAlloc		;Allocate a local object
	externFP LocalFree		;Free a local object
	externFP GlobalAlloc		;Allocate a global object
	externFP GlobalReAlloc		;Reallocate a global object
	externFP LocalShrink
	externFP LocalCountFree 	; count # free bytes in heap
	externFP LocalHeapSize

	externFP GlobalLock
	externFP GlobalUnlock
	externFP AddAtom
	externFP DeleteAtom
	externFP FindAtom
	externFP GetAtomName
	externFP InitAtomTable
	externFP RealizeDefaultPalette	; realize the default palette
        externFP SelectObject
ifdef DEBUG
	externFP FatalExit
	externFP LocalLock
	externFP LocalUnlock
        externFP LocalReAlloc
	externFP OutputDebugString
endif

;
; GP fault exception handler table definition
;
sBegin  GPFIX0
__GP	label	word
public __GP
sEnd    GPFIX0

sBegin  GPFIX1
gpend	dw	0
sEnd    GPFIX1


sBegin	data

	externW hStaticBitmap
	externW hCurPalette		; currently realized palette
	externW rgn_data
        externW StockObj

	GlobalW hGDIAtoms, 0		;handle to GDI's atom segment
	GlobalW pGDIAtoms, 0		;selector to GDI's atom segment

ifdef DEBUG
;
; Free object cache -- freed objects are added to this list rather than
; actually freed.  If an object is added on top of another object, then
; the old object is freed.  Helps quickly catch handle reuse bugs.
;
CPOBJFREECACHE   = 32

globalW fNoFree,0                   ; Set to TRUE to suppress all FREEs.
globalW apobjFreeCache,0,CPOBJFREECACHE
globalW ppobjFreeCache,0

        externW hFirstDC
        externW fDeselectObjs

endif   ; DEBUG

sEnd	data

sBegin	code
assumes cs,code
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; WEP
;
; Returns:	AX=1
;
; History:
;  Thursday 22-February-1990 16:19   -by-   Ron Gery [rong]
; put it in
;-----------------------------------------------------------------------;
cProc	WEP,<FAR,PUBLIC>
	;ParmW	stuff
cBegin	nogen
if 0
	cCall	DumpEFT
endif
	mov	ax,1
	retf 2
cEnd	nogen

;--------------------------Public-Routine-------------------------------;
; BOOL IsGDIObject(HANDLE h)
;
; Returns TRUE (nonzero, actually) if h is a valid GDI object handle.
;
; The return value is actually an object type, whose value starts from
; 1, in the order defined in gdiobj.inc.  For now this is not documented.
; Although USER depends on this return value as of 11/1/91. DavidDS.
;
; History:
;-----------------------------------------------------------------------;

cProc	IsGDIObject,<FAR,PUBLIC>
	;parmw	h
cBegin	nogen
	pop	cx		; pop off return address
	pop	dx

	pop	bx		; bx = handle

	push	dx		; replace return address
	push	cx

	or	bx,bx		; reject handle == NULL
        jz      IGOfail

beg_fault_trap  IGOfault

	mov	ax,_DATA	; ax = DS value
	mov	es,ax		; es = GDI data segment

ifdef REGION_MADNESS		; for regions in own segment remove the ifdef!
	assumes es,data
        test    bl,1b           ; is it a region?
        jz      @F
        mov     es,es:rgn_data
	assumes es,nothing
@@:
endif
        mov     bx,es:[bx]      ; LMHtoP, taking into account the -1 offset.
        mov     ax,es:[bx].ilObjType
	and	ah,high(not OBJ_FLAGS)  ; strip off object flags
	errnz	low(Stock)
end_fault_trap
	sub	ax,MIN_OBJ-1	; map to 1-based index
        jbe     IGOfail         ; if (MIN_OBJ <= ilObjType <= MAX_OBJ)
	cmp	ax,(MAX_OBJ-MIN_OBJ)+1
        ja      IGOfail
	retf			; return non-zero, 1-based object type
cEnd	nogen

IGOfault:
        fault_fix_stack
IGOfail:
	xor	ax,ax
	retf

;--------------------------Public-Routine-------------------------------;
; ValidateHandle
;
; short description of the procedure.
;
; Entry:
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; History:
;  Wed 17-Dec-1986 13:18:21	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ValidateHandle,<FAR,PUBLIC>,<cx,dx,es>

	parmw	Handle
	parmw	LowLimit
	parmw	UpLimit
cBegin
	mov	bx,Handle
	or	bx,bx
	jz	NoLockFatal

        mov     bx,[bx]

        mov     al,1                            ; assume success
	mov	cx,ilObjType[bx]
	and	ch,high(not OBJ_FLAGS)
	errnz	low(Stock)
	cmp	cx,LowLimit
	jl	Fatal
	cmp	cx,UpLimit
	jg	Fatal

ValidateHandle_cleanup:

ifdef DEBUG
        cCall   LocalLock,<Handle>
        mov     bx,ax
        or      ax,ax
        jz      Fatal
        save    <bx>
        cCall   LocalUnlock,<Handle>
        mov     al,1                            ; assume success
endif

        or      ax,ax                           ; clear ZR flag

exitValidateHandle:
cEnd

NoLockFatal:

ifdef DEBUG
	cCall	FatalExit,<bx>			; NULL handle!!!
endif
        xor     ax,ax                           ; set ZR flag
	jmp	exitValidateHandle

Fatal:

ifdef DEBUG
	cCall	FatalExit,<LowLimit>
endif
        xor     ax,ax                           ; set ZR flag
	jmp	exitValidateHandle

;--------------------------Public-Routine-------------------------------;
; HowLongIsIt
;
; Returns the length of the given ascii string.
;
; Entry: ES:DI => start of string.
;
; Returns: CX = length of string (NULL string returns CX = 1).
;	   ES:DI => end of string + 1 (past NULL).
;
; Error Returns: None.
;
; Registers Destroyed: AX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	HowLongIsIt,<NEAR,PUBLIC>

cBegin nogen

	mov	cx,0FFFFH
	xor	ax,ax			; AL = NULL terminator;
	cld
	repnz	scasb			; find the null terminator
	neg	cx			; give a positive result.
	dec	cx			; discard null terminator.
	ret				; return length in CX.

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL farHowLongIsIt(LPSTR)
; LPSTR string;
;
; Returns length of the given ascii string in CX.
; Entry: ES:DI => start of string.
;
; Return: CX = length of string (a null string will return 1)
;	  ES:DI => end of string + 1 (past null)
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farHowLongIsIt,<FAR,PUBLIC>

cBegin
	call	HowLongIsIt		;es:di set

cEnd

;--------------------------Public-Routine-------------------------------;
; HANDLE FAR PASCAL farGDIFixedAlloc(short)
; short AllocSize;
;
; Allocate local fixed zero-initialized storage.  Returns handle in AX.
; This routine is just a space saver to the real LocalAlloc.
; Return: AX = handle.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farGDIFixedAlloc,<FAR,PUBLIC>

;	parmw	AllocSize

cBegin nogen

	mov	dx,LMEM_FIXED+LMEM_ZEROINIT	;Set the type
	jmps	farGDILocalAlloc1	;Finish here

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; HANDLE FAR PASCAL farGDILocalAlloc(short)
; short AllocSize;
;
; Allocate local storage, return the handle in AX.
; This routine is just a space saver to the real LocalAlloc routine.
; Return: AX = handle.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farGDILocalAlloc,<FAR,PUBLIC>

;	parmW	AllocSize

cBegin nogen

	mov	dx,LMEM_MOVEABLE	;Set the type

farGDILocalAlloc1:
	pop	bx			;Get return address
	pop	cx
	jmp	short GDILocalAlloc2	;Allocate the space

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL GDILocalAlloc(short)
; short AllocSize;
;
; Allocate local storage.  This routine is just a space saver to the
; real LocalAlloc.
; Return: AX = handle.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	GDILocalAlloc,<NEAR,PUBLIC>

;	parmW	AllocSize

cBegin nogen

	mov	dx,LMEM_MOVEABLE	;Set the type

GDILocalAlloc1:
	pop	bx			;Get return address
	mov	cx,cs

GDILocalAlloc2:
	pop	ax			;Get size of object
	push	dx			;Push the type
	push	ax			;Push the size
	push	cx			;Set FAR return address
	push	bx
	jmp	LocalAlloc		;Allocate the space

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL GDIFixedAlloc(short)
; short AllocSize;
;
; Allocate local fixed zero-initialized storage and return the handle in AX.
; This routine is just a space saver to the real LocalAlloc routine.
; Return: AX = handle.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	GDIFixedAlloc,<NEAR,PUBLIC>

;	parmW	AllocSize

cBegin nogen

	mov	dx,LMEM_FIXED+LMEM_ZEROINIT    ;Set the type
	jmp	GDILocalAlloc1		;Finish here

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; HANDLE NEAR PASCAL GDIGlobalAlloc(DWORD)
; DWORD amount;
;
; The given amount of global storage is allocated and the handle is
; returned in AX.  The ID field is set to be anonymous so that it
; won't be flushed.
; Return: AX = handle or error.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	GDIGlobalAlloc,<NEAR,PUBLIC>

	parmd	amount
cBegin
	cCall	GlobalAlloc,<GMEM_SHARE+GMEM_MOVEABLE, amount>
cEnd

;--------------------------Public-Routine-------------------------------;
; HANDLE NEAR PASCAL farGDIGlobalAlloc(DWORD)
; DWORD amount;
;
; Global storage is allocated.	The ID field is set to be anonymous
; so it won't be flushed.
; Return: AX = handle or error.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farGDIGlobalAlloc,<FAR,PUBLIC>

	parmd	amount
cBegin
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_SHARE,amount>
cEnd

;--------------------------Public-Routine-------------------------------;
; HANDLE NEAR PASCAL farGDIGlobalReAlloc(DWORD)
; DWORD amount;
;
; Global storage is allocated.	The ID field is set to be anonymous
; so it won't be flushed.
; Return: AX = handle or error.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	farGDIGlobalReAlloc,<FAR,PUBLIC>

	parmw	handle
	parmd	amount
cBegin
	cCall	GlobalReAlloc,<handle,amount,GMEM_MOVEABLE>
cEnd

;--------------------------Public-Routine-------------------------------;
; HANDLE NEAR PASCAL AllocFrame(WORD)
; WORD amount;
;
; "Allocates" memory from the frame by adjusting SP by the proper amount.
;
; Return: DX:AX --> buffer
;
; Warnings:
;	FreeFrame is used to reset the stack.  If not used, you got problems
;	no check is made for end of stack
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;	GDI cannot link to the library containing the
;	definitions for the stack probe locations, so they
;	have to be defined here.

stack_top	equ	000Ah		;Topmost location of stack
stack_bot	equ	000Eh		;Bottom  location of stack
stack_min	equ	000Ch		;Smaller top value

cProc	AllocFrame,<NEAR,PUBLIC>

;	parmW	amount

cBegin nogen
	pop	bx			; get return address
	pop	ax			; get the amount
	sub	sp,ax			; make the memory
	mov	ax,sp			; point to it
	mov	dx,ss
	jmp	bx			; return
cEnd nogen

cProc	FreeFrame,<NEAR,PUBLIC>

;	parmW	amount

cBegin nogen
	pop	bx			; get return address
	pop	ax			; get the amount
	add	sp,ax			; take away the memory
	jmp	bx			; return
cEnd nogen

;--------------------------Public-Routine-------------------------------;
; DebugLocalFree(HLOCAL h)
;
; This routine is used in place of LocalFree() to help detect
; handle-reuse errors.  It doesn't actually free the supplied handle;
; instead it keeps handles in a FIFO list.
;
; Entry: h = local handle to free.
;
; Returns: 0 if successful
;
; Error Returns: h is returned if an error occurs (just like LocalFree)
;
; Registers Destroyed: Usual C registers
;
; Calls: LocalFree
;
; History:
;-----------------------------------------------------------------------;
ifdef DEBUG

cProc   DebugLocalFree,<FAR, PASCAL, PUBLIC>
ParmW   h
cBegin
        mov     ax,ds                   ; don't cache anything but our DS
        cmp     ax,_DATA
        jnz     dfnocache

        cmp     [fNoFree],0             ; If "no free" flag is set, just realloc
        jnz     dfrealloc

        mov     bx,[ppobjFreeCache]     ; get cache pointer & advance
        or      bx,bx                   ; if no cache, skip this.
        jz      dfnocache
        cmp     word ptr [bx],0         ; handle already stored there?
        jz      @F
        push    bx                      ; yes: free it.
        push    [bx]
        call    LocalFree               ; free the object there.
        pop     bx
@@:
        mov     ax,h
        mov     [bx],ax

        add     bx,2                    ; advance pobjFreeCache pointer
        cmp     bx,dataOffset apobjFreeCache+CPOBJFREECACHE*2
        jnz     @F
        mov     bx,apobjFreeCache
@@:
        mov     [ppobjFreeCache],bx

dfrealloc:
        push    h                       ; LocaReAlloc(h, 4, 0x0000);
        push    4
        push    0
        call    LocalReAlloc            ; Realloc it down to a small size

        xor     ax,ax                   ; return success
        jmp     short dfexit

dfnocache:
        cCall   LocalFree,<h>
dfexit:
cEnd

endif   ;DEBUG

;--------------------------Public-Routine-------------------------------;
; LocalDispose
;
; Dispose of a chain of handles.  The given chain of local blocks
; threaded through the first word of each block and terminated with a
; null is freed.
;
; Entry: BX = handle to first block.
;
; Returns: None.
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, CX, DX, DI, SI, ES, flags.
;
; Registers Preserved: None.
;
; Calls: LocalFree
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	LocalDispose,<NEAR,PUBLIC>

cBegin nogen

	mov	si,bx			;More efficient to have handle here

LDisposeLoop:
	or	si,si			;End of the list?
	je	LocalDisposeExit	;  Yes, all done
ifndef DEBUG
	cmp	LMHLockCnt[si],0
	jne	LocalDisposeExit
endif
	mov	dx,si			;Save handle
	LMHtoP	si			;Get next handle

	mov	[si].ilObjType,0	;Zap the object type so it no
					; longer looks like a valid object
	mov	si,word ptr [si]	;Get Handle to next on chain
ifdef DEBUG
        cCall   DebugLocalFree,<dx>          ;Free the object
else
	cCall	LocalFree,<dx>		;Free the object
endif
	jmp	LDisposeLoop		;Until all processed

LocalDisposeExit:
	ret

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; HANDLE FreeObject(HANDLE hObject)
;
; Free the handle of a GDI object.  Zaps the ilObjType field so that
; handle will no longer look like a valid GDI object, then calls LocalFree.
;
; Entry: hOobject = handle of object to free.
;
; Returns: None.
;
; Error Returns: None.
;
; Registers Destroyed: Usual C registers
;
; Calls: LocalFree
;
; History:
;-----------------------------------------------------------------------;

cProc	FreeObject,<FAR,PUBLIC>
;ParmW	h
cBegin	nogen
	mov	bx,sp			; fetch argument off stack
	mov	bx,ss:[bx+4]
	LMHtoP	bx
	mov	[bx].ilObjType,0	; Zap object type so it no longer
					; looks like a valid object
ifdef DEBUG
        jmp     DebugLocalFree
else
	jmp	LocalFree		; Now free the object (params on stack)
endif

cEnd	nogen

;	/* Only shrink the heap if there is more than 4K free */
;	if ((cFree = LocalCountFree()) > 4096) {
;           /* We are going to shrink the heap.  Leave at least 1K
;	     * free so we don't start intermixing fixed and moveable.
;	     */
;	    cHeap = LocalHeapSize() - (cFree - 1024);
;	    LocalShrink(NULL, cHeap);
;	}

cProc	ShrinkGDIHeap,<FAR,PUBLIC,EXPORTED>,<di,si>
cBegin
	cCall	LocalCountFree	    ; ax = # bytes free in local heap
	cmp	ax,4096
	jbe	noshrink	    ; no shrink needed
	mov	bx,ax
	cCall	LocalHeapSize
	sub	ax,bx
	add	ah,4		    ; add in 400h = 1024
	xor	bx,bx
	cCall	LocalShrink,<bx,ax>
noshrink:
cEnd

;--------------------------Public-Routine-------------------------------;
; HANDLE FAR PASCAL InquireVisRgn(HDC)
; HDC hDC;
;
; Inquire visible region's handle.  This call is intended for Windows
; only.  The handle of the current visible region is returned.
; Return: AX = handle to visible region.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	InquireVisRgn,<FAR,PUBLIC,EXPORTED>

	parmw	hDC			;Handle to DC
cBegin
	ValidDebug?	hDC,OBJ_DC
	VNotify? hDC,bx

	xor	ax,ax
	mov	bx,hDC			;Get pointer to DC
	or	bx,bx
	jz	exitInquireVisRgn
	LMHtoP	bx			;--> DC
	mov	ax,hVisRgn[bx]		;Return the handle to the vis region

exitInquireVisRgn:

cEnd

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL itoa(short,LPSTR)
; short n;
; LPSTR lpDest;
;
; Convert integer to ascii.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	itoa,<FAR,PUBLIC>

	parmW	n			;a 16 bit unsigned number
	parmD	lpDest			;a buffer for the ascii string
cBegin
	xor	cx,cx			;Set initial character count
	mov	bx,10
	mov	ax,n

itoa10: xor	dx,dx			;Unsigned divide
	div	bx
	add	dl,'0'
	push	dx
	inc	cx
	or	ax,ax
	jnz	itoa10

	mov	ax,cx			;Set # digits for return
	les	bx,lpDest

itoa20: pop	dx
	mov	byte ptr es:[bx],dl
	inc	bx
	loop	itoa20
	mov	byte ptr es:[bx],cl	;Stuff null terminator
cEnd


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL Death(HDC)
; HDC hDC;
;
; Death - A Close Approximation
;
; The OEM Display Driver must be coereced into disabling the
; display so that windows can be cleaned out of memory and a
; bad application run.	Windows will pass in a hDC for the
; display device, and the display's disable called directly.
;
; The data structures will be left intact so when windows
; calls the ressurection routines, life can continue as
; before.  The same pDevice will be used for both calls.
;
;
; NOTE that the DC that is passed in from windows must
; have been locked down else this call will fail drastically.
; Also, since nothing in GDI's data segment is being passed
; out, there is no need to lock it down.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	Death,<FAR,PUBLIC,EXPORTED>,<si>

	parmw	hDC
cBegin
	ValidDebug?	hDC,OBJ_DC
;	VNotify? hDC,bx		

	xor	ax,ax
	mov	bx,hDC			;--> the DC so we can get the show
	or	bx,bx
	jz	exitDeath
	LMHtoP	bx			;  on the road
	mov	si,pLDevice[bx] 	;--> the logical device block
ptr1	equ	lpPDevice[bx]
	defd	ptr1
	cCall	OEMDisable[si],<ptr1>,IHateUnderscoresSoLeaveThemOff

exitDeath:

cEnd

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL Resurrection(HDC)
; HDC	hDC;
; LPSTR lpDeviceName, lpDOSFileName, lpStuff;
;
; Resurrection - Another Close Approximation
;
; The OEM Display Driver must be coereced into enabling the
; display so that windows can be restored in memory after a
; bad application has run.  Windows will pass in a hDC for the
; display device, and the original strings passed in when the
; display was enabled.
;
; Take note that since windows is nice enough to do this, no
; groveling through the environment table is required.
;
; The data structures were left intact so when windows
; calls the ressurection routine, life could continue as
; before.  The same pDevice will be used for both calls.
;
;
; NOTE that the DC that is passed in from windows must
; have been locked down else this call will fail drastically.
; Also, since nothing in GDI's data segment is being passed
; out, there is no need to lock it down.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	Resurrection,<FAR,PUBLIC,EXPORTED>,<si>

	parmW	hDC			;DC so the pDevice can be fetched
	parmD	lpDeviceName		;Driver to use	(i.e HP7470)
	parmD	lpDOSFileName		;DOS File name for output (or null)
	parmD	lpStuff 		;Device specific stuff

cBegin
	ValidDebug?	hDC,OBJ_DC
;	VNotify? hDC,bx			

	xor	ax,ax
	mov	bx,hDC			;--> the DC so we can get the show
	or	bx,bx
	jz	exitResurrection

	LMHtoP	bx			;  on the road
	mov	si,pLDevice[bx] 	;--> the logical device block
ptr1	equ	lpPDevice[bx]
	defd	ptr1
	xor	cx,cx			;Enable device
	cCall	OEMEnable[si],<ptr1,cx,lpDeviceName,lpDOSFileName,lpStuff>,no

; if this is a palette device, we need to set up the palette to the
; state that it was before we switched out.

	mov	bx,hDC
	LMHtoP	bx
	mov	bx,[bx].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; palette capable?
	jz	exitResurrection

	push	ax				; remember return
	cCall	GlobalLock,<[si].hPhysPalette>
	mov	es,dx
	mov	bx,ax				; ES:BX --> cur phys palette
	mov	ax,es:[bx].ldpNumEntries
	xor	cx,cx				
	add	bx,ldpColors
	farptr	lpEntries,es,bx
	cCall	[si].OEMSetPalette,<cx,ax,lpEntries>	; set the palette
	cCall	GlobalUnlock,<[si].hPhysPalette>

	mov	hCurPalette,0
	cCall	RealizeDefaultPalette,<hDC>	; set the identity translate
	pop	ax				; restore return from Enable

exitResurrection:

cEnd

cProc	GDIAddAtom, <FAR, PUBLIC>, <ds>
	parmD	lpString
cBegin
	mov	ax,lpString.sel 	; Return NULL if NULL string
	or	ax,lpString.off
	jz	@F
	mov	ds,pGDIAtoms
	cCall	AddAtom, <lpString>
@@:
cEnd

cProc	GDIDeleteAtom, <FAR, PUBLIC>, <ds>
	parmW	aAtom
cBegin
	mov	ax,aAtom		; return NULL if passed NULL atom
	or	ax,ax
	jz	@F
	mov	ds,pGDIAtoms
	cCall	DeleteAtom, <aAtom>
@@:
cEnd

cProc	GDIFindAtom, <FAR, PUBLIC>, <ds>
	parmD	lpStr
cBegin
	mov	ds,pGDIAtoms
	cCall	FindAtom, <lpStr>
cEnd

cProc	GDIGetAtomName, <FAR, PUBLIC>, <ds>
	parmW	aAtom
	parmD	lpBuffer
	parmW	nSize
cBegin
	mov	ds,pGDIAtoms
	cCall	GetAtomName, <aAtom, lpBuffer, nSize>
cEnd


;**************************Private*Routine*******************************\
; HANDLE FAR PASCAL GetStockFromType(HANDLE hObj)
;
; Returns a stock object that matches the object type of hObj
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Wed 11-Dec-1991 10:40:00  -by-  Ken Sykes [kensy]
; Creation
;***********************************************************************/

ObjTypeToStockObj       dw      hLBlackPen,hLWhiteBrush,hDevDefaultFont
                        dw      hDefaultPalette

cProc   GetStockFromType,<FAR,PUBLIC>,<si,di>
        parmW   RODC_hObj
cBegin
        mov     di,RODC_hObj            

        LMHtoP  bx,di                   ; convert type to index & get
        mov     bx,[bx].ilObjType
        and     bx,NOT OBJ_FLAGS        

ifdef DEBUG
        cmp     bx,OBJ_DC               ; make sure type is in expected range
        jb      @F
        int     1
@@:
endif
        cmp     bx,OBJ_BITMAP
        jb      GSFT_lookup
        jne     GSFT_Rgn                ; must be region if not equal
        mov     bx,hStaticBitmap        ; pass back static bitmap for OBJ_BITMAP
        jmps    @F
GSFT_Rgn:
        xor     bx,bx                   ; default region is NULL
        jmps    @F

GSFT_lookup:
        sub     bx,MIN_OBJ
        add     bx,bx                   ; now BX is index into table
        mov     bx,cs:ObjTypeToStockObj[bx]     
        mov     bx,StockObj[bx]         ; lookup stock object

@@:
        mov     ax,bx                   ; get return value in ax
cEnd

        ifdef   DEBUG

;**************************Private*Routine*******************************\
; int FAR PASCAL RemoveObjFromAllDCs(HANDLE hObj)
;
; walks the DC list and deselects the object from every DC it's currently
; selected into.
;
; Effects: Returns count of DCs that had object selected
;
; Warnings: ?
;
; History:
;  Wed 11-Dec-1991 10:20:00  -by-  Ken Sykes [kensy]
; Creation
;***********************************************************************/

ObjTypeToDCOffset       dw      hLPen,hLBrush,hLFont,dchPal,hBitMap
szDSONoClean            db      'GDI: Unable to deselect %04X',0

cProc   RemoveObjFromAllDCs,<FAR,PUBLIC>,<si,di>
        parmW   RODC_hObj

        localW  RODC_DCOffset
        localW  RODC_iDCCount
        localW  RODC_StockObj
cBegin
        mov     RODC_iDCCount,0              
        mov     di,RODC_hObj            ; get search value

        cCall   GetStockFromType,<di>   ; get the correct object to select
        mov     RODC_StockObj,ax        ; save for loop

        LMHtoP  bx,di                   ; convert type to index & get DC offset
        mov     bx,[bx].ilObjType
        and     bx,NOT OBJ_FLAGS        

ifdef DEBUG
        cmp     bx,OBJ_RGN              ; make sure type is in expected range
        jb      @F
        int     1
@@:
endif
        sub     bx,MIN_OBJ
        add     bx,bx                   ; now BX is index into table
        mov     bx,cs:ObjTypeToDCOffset[bx]     ; now BX has DC offset!
        mov     RODC_DCOffset,bx        ; save in local for loop

        mov     si,hFirstDC

RODC_Walk_loop:
        or      si,si                   ; see if at end of list
        jnz     @F
        jmp     RODC_Done_Walking       ; yup, get out of here
@@:

        LMHtoP  bx,si                   ; see if object is selected
        add     bx,RODC_DCOffset        ;
        cmp     [bx],di                 ; does DC contain object
        jne     RODC_Check_SaveState    ; no, see if it is in save state chain
                                        ; from a SaveDC call...

        cmp     fDeselectObjs,0         ; see if we should cleanup
        je      @F
        cCall   SelectObject,<si,RODC_StockObj>    ; select in stock object/deselect hObj
@@:
        inc     RODC_iDCCount

RODC_Check_SaveState:
        push    si
        LMHtoP  si                      ;initialize SI to first state handle
        mov     si,[si]                 ;

RODC_SaveState_Loop:
        or      si,si                   ;if save block is zero we're done
        jz      RODC_Done_SaveState     ;

        LMHtoP  bx,si                   ;get pointer to save block in bx
        mov     si,[bx]                 ;get next save block in si
        add     bx,RODC_DCOffset        ;add in offset to object header
        cmp     [bx],di                 ; does DC contain object
        jne     RODC_SaveState_Loop     ;nope, keep going

        inc     RODC_iDCCount           ;yup.  Also give special RIP since
                                        ;this is particularly nasty situation

; At this point we know that someone did something like the following:
; SelectObject(hDC,hObj)
; SaveDC(hDC)
; SelectObject(hDC,hObj2)  (where hObj2 is same type as hObj)
; DeleteObject(hObj);
; Tell the developer this to give a better clue where the object is...

        DebugErr DBF_ERROR,"Attempt to delete object still selected in SaveDC stack"
        jmps    RODC_SaveState_Loop

RODC_Done_SaveState:
        pop     si

RODC_Next_DC:
        NextDC  si
        jmp     RODC_Walk_loop

RODC_Done_Walking:

ifdef DEBUG
        mov     bx,di
        LMHtoP  di                      ; see if count is 0 now. (better be!)
        cmp     [di].ilObjSelCount,0    ;
        je      @F                      ;

        push    ax
        push    bx
        push    cs
        push    CODEoffset szDSONoClean
        push    DBF_GDI+DBF_WARNING
        call    DebugOutput
        add     sp,8                    ; pop off args
        pop     ax
@@:
endif
        mov     ax,RODC_iDCCount        ; get return value in AX
cEnd

        endif;  DEBUG

sEnd	code

createSeg   _FONTLOAD, gdifont, byte, public, CODE
sBegin	gdifont
assumes cs, gdifont
assumes ds, Data

;**************************Public*Routine*******************************\
; ATOM PASCAL FAR GetAtom(lpName)
; FARP	  lpName;
;
; Gets the atom for this string.
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Wed 02-Oct-1991 14:39:06  -by-  David N. Weise  [davidw]
; Removed the addition of the atom if it doesn't exist.
;
;     04/04/91	-by-	Gunter Zieber	[GunterZ]
;			converted to assembly from C
;     06-Feb-1985 12:00:00  -by-    McGreagor
; Edited
;	 1984 12:00:00	-by-	Scott McGregor
; Creation
;***********************************************************************/

cProc	GetAtom, <FAR, PUBLIC>, <ds>

	parmD	lpName
cBegin
	mov	ds,pGDIAtoms
	cCall	FindAtom,<lpName>
cEnd

sEnd	gdifont

createSeg _INIT,gdiinit,byte,public,CODE
sBegin	gdiinit
assumes cs,gdiinit
assumes ds,data

cProc	InitAtomHeap, <NEAR, PUBLIC>, <ds>
cBegin
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_SHARE+GMEM_ZEROINIT, 0, INITATOMHEAPSIZE>
	or	ax,ax
	jz	IAHExit
	mov	hGDIAtoms,ax		;save handle to atom heap
	cCall	GlobalLock,<ax>
	mov	pGDIAtoms,dx		;save selector to atom heap
	mov	ds,dx
	assumes ds,nothing
	cCall	LocalInit, <ds, 0, INITATOMHEAPSIZE-16>
	cCall	InitAtomTable, <NUM_ATOM_BINS>	;initialize atom heap

IAHExit:
cEnd

sEnd	gdiinit

createSeg _SPOOL,nres,byte,public,CODE
assumes cs,nres
sBegin	nres


;--------------------------Public-Routine-------------------------------;
; VOID FAR PASCAL Copy(LPSTR,LPSTR,short)
; LPSTR dst;
; LPSTR src;
; short cnt;
;
; Copy cnt bytes from source to destination.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	Copy,<FAR, PUBLIC>,<di,si>

	parmD	dst		;long destination pointer
	parmD	src		;long source pointer
	parmW	cnt		;cnt of bytes
cBegin
	mov	cx,cnt
	les	di,dst
	lds	si,src
	rep	movsb
cEnd

;--------------------------Public-Routine-------------------------------;
; WORD FAR PASCAL IsCharDevice(WORD handle)
;
; Call DOS to determine if a handle refers to a character or a block device
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 28-Aug-1989 15:16:00	-by-	Craig Critchley     [craigc]
;   added
;-----------------------------------------------------------------------;

cProc	IsCharDevice, <FAR, PUBLIC>

    parmW   handle

cBegin
    mov     ax, 4400h		; get device info function
    mov     bx, handle
    int     21h 		; call DOS
    and     ax, 0080h		; return the character bit only
cEnd

sEnd	nres

end
