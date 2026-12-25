        TITLE   GDI Display Context Manager - SaveDC, RestoreDC, DeleteDC
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: dcman2.asm
;
; GDI display context manager-SaveDC, RestoreDC, DeleteDC.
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
;
; History:
;  August 6, 1991	-by-	Murray Sargent III
;	Redirected region references to separate segment
;-----------------------------------------------------------------------;

        .xlist
        include cmacros.inc
	include gdimem.inc
        include gdiobj.inc
        include gdixform.inc
        include gdimacro.inc
        include gditype.inc
        include gdiinfo.inc
        include gdidc.inc
        include gdirgn.inc
        include gdimeta.inc
        .list

;       Imported Memory Manager routines

	ExternFP FreeObject		;Free an object
ifdef DEBUG
        ExternFP DebugLocalFree              ;Free a local handle
        LocalFree   equ <DebugLocalFree>
else
        ExternFP LocalFree
endif
        ExternFP GlobalFree             ;Free a global handle
        ExternFP GlobalLock             ;Lock a global handle
        ExternFP GlobalUnlock           :Unlock a global handle
        ExternFP CheckMetaFile		;Record into metafile

        ExternFP lstrcpy                ;Copy a string
        ExternFP lstrcat                ;Concat two strings

;       Other GDI routines assembled elsewhere

	externNP ComputeRaoRgn		;Recompute the Rao Region
        externNP RGNType                ;Find the type of the region
	externFP LocalAlloc		;Allocate local heap space
        externFP DeleteBandingMetaFile  ;Delete a metafile
        externFP CloseMetaFile          ;Close a metafile
        externNP LockDC                 ;Lock a DC
        externNP UnlockDC               ;Unlock a DC
        externFP DeleteFontByDevice     ;Delete physical fonts
        externFP SetDCOrg               ;Set DC origin
        externFP SetBrushOrg            ;set brush origin
        externNP WalkStock              ;Walk stock objects, deleteing them

	externFP GDIRealizePalette	; realpal.asm
	externFP CleanupStockInst	; delfont.asm
	externNP MyDeleteAtom		;Deleted an atom
	externNP FreeHandles		;Free a block of handles
	externNP CopyRgnNew		;Allocate and copy a region
	externNP UpdateEFTNewFont	;in FONTENG3.ASM
	externNP UpdateEFTOldFont	;in FONTENG3.ASM

sBegin  data

	ExternW hLDevHead		; Handle to first logical device
	ExternW LDefaultPalette 	; handle to default palette

ifdef DEBUG
        ExternW hFirstDC                ; handle to first DC
endif;DEBUG

sEnd    data


sBegin  code
assumes cs,code
assumes ds,data


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SaveDC(HDC)
; HDC hDC;
;
; The state of the workstation will be saved and the save level will
; be returned.	All allocations for the DC will be made before the
; save is actually done.  Once the save is done, a lock will be
; performed on the new level.
;
; Entry: DC is locked.
;
; Return: AX = 0 if error, else
;	  AX = old save level so they can restore.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISaveDC,<FAR,PUBLIC,LOADDS>,<si,di>

        Parmw   hDC                     ; Handle to DC
cBegin
        GDIRequestSem
        mov     si,hDC
        Valid?  si,sdcexit,OBJ_DC,OBJ_METAFILE
        TAltMetaFile? si,METASAVEDC,sdcexit ; Log the save if a metafile

	cCall	SaveDCState,<si>
        or      ax,ax                   ; error of some kind?
        jz      sdcexit                 ; yep: get out.

        LMHtoP  si
	mov	[si],ax 		; store link to next in chain
        mov     ax,DCSaveLevel[si]      ; Get save level to return
        inc     DCSaveLevel[si]         ; Show new save level

sdcexit:
        GDIClearSem

cEnd


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetDCState(HDC)
; HDC hDC;
;
;  Saves the DC state.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	GetDCState,<PUBLIC,FAR,EXPORTED>

	ParmW	hDC
cBegin
        GDIRequestSem

	cCall	SaveDCState,<hDC>

        GDIClearSem
cEnd

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetDCState(HDC,HDC)
; HDC hDC;
; HDC hDCS;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987  	-by-	Hock Lee	[hockl]
; Changed LockDC stack parameter to register.
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SetDCState,<PUBLIC,FAR,EXPORTED>,<di>

	ParmW	hDC
	ParmW	hDCS
cBegin
        GDIRequestSem

        mov     di,hDC
        ValidDebug? di,OBJ_DC,OBJ_METAFILE

        LMHtoP  bx,di
        push    DCSaveLevel[bx]         ; preserve DC save level
        push    [bx]                    ; and next save block ptr

        xor     ax,ax
	cCall	<FAR PTR RestoreDCState>,<di,hDCS,ax>

; Since we're making a copy of the saved state, we must physically lock it again.

        LMHtoP  bx,di
	push	bx			; save -> hDC
        mov     DCLockCount[bx],0       ; zero lock count so LockDC will

        mov     bx,hRaoClip[bx]         ; unlock hRaoClip since it'll get
	stupds	,es
	LUnlockES bx			; locked again by LockDC.

        cCall   LockDC			; physically lock DC again.
					; di as parameter, destroyed after call

	pop	bx			; restore -> hDC
        pop     [bx]                    ; restore DC save level
        pop     DCSaveLevel[bx]         ; and save block ptr

        GDIClearSem
cEnd

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL RestoreDCState(HDC,HDC,BOOL)
; HDC  hDC;
; HDC  hDCS;
; BOOL fRestoreHRaoClip		      j
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987  	-by-	Hock Lee	[hockl]
; Changed UnlockDC stack parameter to register.
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	RestoreDCState,<FAR,PUBLIC,EXPORTED>,<si,di>
        ParmW   hDC
        ParmW   hDCS                    ; DC state block handle
        ParmB   fRestoreHRaoClip

        LocalW  xDCOrg
        LocalW  yDCOrg
	LocalW	hOldPal

cBegin  RestoreDCState

        xor     ax,ax                   ; assume error
        mov     di,hDC
        or      di,di
	jnz	@F
	jmp	rdsexit
@@:	VNotify? di,bx

        mov     si,bx                   ; DC is locked, so won't move

	mov	ax,[si].dchPal
	mov	hOldPal,ax

;
; Force unlock of the DC to ensure that objects really get unlocked
;
        mov     DCLockCount[si],1       ; Unlock this level (force it w/ 1)
        cCall   UnlockDC		; di as parameter, destroyed after call

; see full comment in getpfont.asm.
;
; if the old logical font is a stock object
;   AND its transform has a 0 lock count (no other font is based
;		on this transform-instance pair).
; then we might need to clean up an undeleteable instance block and
; transform for this font

	mov	di,[si].hPFontTrans	; this is the old transform
	LLocked? di			; is the transform locked?
	jnz	@F			;   yes.  someone else is using it

	mov	bx,[si].hLFont
	LMHtoP	bx
	test	ilObjType[bx],Stock	; old font a stock font?
	jz	@F			;   no.  no special cleanup

	cCall	CleanupStockInst,<di>
@@:

; Update the selection count to compensate for the SaveDC and/or the
; deselection of objects after the SaveDC.
;
; Note: This code depends on the save block start at the beginning of
;       the DC.  This probably won't change but just in case...
; At this point, SI == pDC

	test	[si].DCFlags2, deFont	;was a TT font selected?
	jz	@f			;no
	push	[si].hPFont
	push	[si].lpPFont.sel
	push	[si].lpPFont.off
	cCall	UpdateEFTOldFont
@@:

ifdef	DEBUG

; RDS_compare_obj_loop depends on the objects to be in order in
; the DC...

        .errnz  hLBrush-hLPen-2
        .errnz  hLFont-hLBrush-2
        .errnz  hBitmap-hLFont-2
        .errnz  dchPal-hBitmap-2

        mov     bx,dchPal
RDS_compare_obj_loop:
        mov     ax,[si][bx]             ; get object in DC
        or      ax,ax                   ; make sure non-zero
        jz      @F                      ;

        mov     di,ax                   ; decrement state block count
        LMHtoP  di                      ;
        dec     [di].ilObjSelCount      ;

        CatchUnderOverflow

@@:
        dec     bx                      ; move to next index
        dec     bx                      ;
        cmp     bx,hLPen                ;
        jns     RDS_compare_obj_loop    ;

endif;	DEBUG

; Current level's been unlocked, now copy new level in.

        mov	di,si			; di --> DC
        mov     si,hDCS
        LMHtoP  si                      ; si --> state block contents

        cmp     fRestoreHRaoClip,0      ; save the bitmap surface if called
        jne     @F                  	;  from SetDCState so we can restore 
	push	[di].lpPDevice.sel	;  it later
	push	[di].lpPDevice.off
	push	hBitmap[di]
@@:
        push    hRaoClip[di]            ; push these for possible reuse later
        push    hClipRgn[di]
;
; Copy saved DC stuff in
;
	smov	es,ds
        mov     cx,hVisRgn/2            ; things above hVisRgn don't change
	.errnz	hVisRgn AND 1		; Must be an even count
        cld
        rep     movsw                   ; copy the DC level

        sub     di,hVisRgn              ; restore di --> DC

        pop     cx                      ; get hClipRgn
        pop     hRaoClip[di]            ; (don't want them trashed)

; If the current level has a clip rgn, then we must destroy it.

	jcxz	@F
	cCall	FreeObject,<cx> 	; free the old rgn (note: ax==0)

@@:	.errnz	DCOrgX-hVisRgn-2
	.errnz	DCOrgY-hVisRgn-4
	lodsw				; get the DC org that this level
	mov	xDCOrg,ax		;  was saved at
	lodsw
	mov	yDCOrg,ax
	lodsw
	mov	hClipRgn[di],ax 	; save the real clip region

	cmp	fRestoreHRaoClip,0	; Need to bother with hRaoClip?
	jnz	@F

; ok, we don't need to screw with the rao clip, but we DO need to make
; sure we haven't touched the hBitmap in the hDC -- we pushed the relevant 
; information a while back

	pop	hBitmap[di]
	pop	[di].lpPDevice.off
	pop	[di].lpPDevice.sel

@@:	mov	si,hDC
	mov	bx,hRaoClip[di]
	stupds	,es
	LLockES bx			; lock hRaoClip down

        mov     ax,xDCOrg               ; see if DC org has changed
        mov     dx,yDCOrg               ; since the Save was performed.
        cmp     ax,DCOrgX[di]
        jnz     rds620
        cmp     dx,DCOrgY[di]
        jz      rds640

; The DC org has changed since we did the save.  So, we must
; reset our state based on the new DC org.  We temporarily set it
; to the old pos, then call SetDCOrg to get it to the new place.

rds620: xchg	ax,DCOrgX[di]
        xchg    dx,DCOrgY[di]
	push	si			; args for the setbrushorg
	push	ax
	push	dx
        cCall   SetDCOrg,<si, ax, dx>
	cCall	SetBrushOrg		; set the brush origin also
rds640:
	cCall	ComputeRaoRgn,<si>
        and     DCFlags[di],NOT ClipDirty ; clear DC dirty flag

	mov	ax,[di].dchPal
	cmp	ax,hOldPal
	jz	no_pal_change

	cmp	ax,LDefaultPalette
	jnz	no_pal_change
	
	cCall	GDIRealizePalette,<si>

no_pal_change:
        mov     al,1                    ; return TRUE
rdsexit:
cEnd


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SaveVisRgn(HDC)
; HDC hDC;
;
; The visible region will be saved.
;
; Return: AX = 0 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SaveVisRgn,<FAR,PUBLIC,EXPORTED>,<si,di>

        parmw   hDC                     ;Handle to DC

cBegin

        GDIRequestSem
        mov     si,hDC
        ValidDebug?  si,OBJ_DC,OBJ_METADC
        or      si,si
        jz      svrexit                 ; if hdc == NULL, just return
	VNotify? si,bx
        LMHtoP  si                      ; si --> DC
        lea     di,hVisRgn[si]
        mov     si,[di]                 ;Get handle to old vis region
        mov     ax,si
        call    CopyRgnNew              ;Make a copy of region
        jz      svrexit                 ;Copy failed, return an error
;
; Because hVisRgn may be locked, we link the new rgn between current
; rgn and its next:
;
        mov     bx,ax                   ;bx = handle to new region
	stupds				;ds:RGNDATA
        LMHtoP  bx                      ;*bx = new rgn
        LMHtoP  si                      ;*si = current rgn

        xchg    ax,[si]                 ; ax = cur->next, cur->next = new
        mov     [bx],ax                 ; new->next = cur->next

svrexit:
        GDIClearSem

cEnd
	assumes ds,data

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL RestoreVisRgn(HDC)
; HDC hDC;
;
; If there is a previous visible region, the DC will be
; restored to it.  The new physical clip region will be
; computed.  The saved levels of the DC will be walked
; and the ClipDirty flag set at each level below this one.
;
; Entry: DC is locked.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	RestoreVisRgn,<FAR,PUBLIC,EXPORTED>,<si,di>

        parmw   hDC                     ;Handle to DC

cBegin  RestoreVisRgn

        GDIRequestSem
        mov     si,hDC
        ValidDebug?  si,OBJ_DC,OBJ_METADC
        or      si,si
        jz      rvrexit                 ; if hdc == NULL, just return
	VNotify? si,bx
        LMHtoP  si                      ; si --> DC
        lea     di,hVisRgn[si]
        mov     bx,[di]                 ;bx = handle to current visrgn
	stupds	,es			;es:RGNDATA
	LMHtoPES bx			;*bx = current region (and link)
        mov     ax,-1                   ;Assume no region to restore to
	mov	cx,es:[bx]		;cx = link
        jcxz    rvrexit                 ;No link: return error
        mov     bx,[di]                 ; get old visrgn
	push	bx			; push arg for FreeObject
        cmp     bx,hRaoClip[si]         ; old same as hRaoClip?
        jnz     rvr200                  ; (i.e., hClipRgn == NULL)
	LUnlockES bx			; yes: then unlock
        mov     bx,cx                   ; get new rgn again
        mov     hRaoClip-hVisRgn[di],bx ; set hRaoClip == hVisRgn
	LLockES bx			; lock hRaoClip
rvr200:
        mov     [di],cx                 ; store new vis rgn
	cCall	FreeObject		; Free the region (arg already pushed)

        call    InvalidateClip          ;Invalidate lower level clip regions
	cCall	ComputeRaoRgn,<hDC>	;Compute new clip physical region
        cCall   RGNType,<[di]>          ;Return type of new region
rvrexit:
        GDIClearSem

cEnd

;--------------------------Public-Routine-------------------------------;
; InvalidateClip
;
; All lower levels of the DC will have their clip regions
; invalidated via the ClipDirty flag.
;
; Entry: SI => current level of the Display Context.
;
; Returns: SI => current level of the Display Context.
;
; Error Returns:
;
; Registers Destroyed: BX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;


        Public  InvalidateClip

InvalidateClip  proc    near

        mov     bx,si                   ;Will use bx

InvalidateClip1:
	mov	bx,[bx] 		;Get handle to next level
        or      bx,bx                   ;If null, then done.
        jz      InvalidateClip2         ;Done last level
        LMHtoP  bx                      ;--> next saved level
        or      DCFlags[bx],ClipDirty   ;Show clip must be recomputed
        jmp     InvalidateClip1         ;See about next level

InvalidateClip2:
        ret

InvalidateClip  endp


;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL DeleteDC(HDC)
; HDC hDC;
;
; If there are no more DCs outstanding for a given PDevice, the
; Logical Device's disable routine will be called with the PDevice
; to terminate the physical device.  Since the PDevice is passed
; off for memory bitmaps, the device cannot be disabled when there
; are any outstanding memory DCs.
;
; If there are no more DCs outstanding for a logical device, the
; logical device will be freed and all space allocated with it
; returned to the free pool.
;
; Entry: DC locked or unlocked.
;
; Return: AX = 0 if error, else
;	  AX != 0.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987  	-by-	Hock Lee	[hockl]
; Changed LockDC/UnlockDC stack parameter to register.
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

DelPhys equ     10000000b               ;Delete physical device block
DelLog  equ     01000000b               ;Delete logical device block

ExternD DeleteDC_lpfnFreeLibrary	; See ATM hack comments in dcman1.asm

cProc	IDeleteDC,<FAR,PUBLIC,LOADDS>,<si,di>

        parmw   hDC

        localv  tempFile,20             ;Room for temp file name
        localw  hPhysicalD              ;Handle to physical device block if <>0
        localb  DeleteFlags             ;Just some flags
        locald  PhysID                  ;Physical ID for walk
cBegin
        GDIRequestSem
        Valid?  hDC,OBJ_DC,OBJ_METADC
	Notify? hDC,DCHR_DELETE,0,0,DeleteDC20

        xor     ax,ax                   ;Set possible error code
        mov     si,hDC                  ;--> DC
        or      si,si
        jz      DeleteDC20

        LMHtoP  di,si

DeleteDC10:
        mov     hPhysicalD,ax           ;Show keep physical device block
        mov     cx,ilObjType[di]        ;Get object type
        test    cx,ObjPrivate           ;if it is private don't Delete it!
        jnz     DeleteDC21
        and     cx,NOT OBJ_FLAGS        ;
	cmp	cx,OBJ_METADC		;Is this really a DC?
	je	DeleteDC30		;  Yes, go delete its metafile
	ja	DeleteDC20		;not an object we can delete
	cmp	cx, OBJ_DC		;Is this really a DC or IC?
	jae	DeleteDC40		;  Yes, a real DC or IC

DeleteDC20:
        jmp     DeleteDC140             ;Return an error to caller

DeleteDC21:
        DebugErr DBF_ERROR,"Attempt to delete object owned by system"

        mov     ax,1
        jmp     DeleteDC140

;       The DC is to a banding device.  Close and delete its metafile

DeleteDC30:
        cCall   CloseMetaFile,<hMetaFile[di]>
        or      ax,ax
        jz      DeleteDC20              ;see if we failed and bail out if so
        cCall   DeleteBandingMetaFile,<ax>
        LMHtoP  di,si
        mov     ilObjType[di],OBJ_DC

DeleteDC40:
        xor     ax,ax                   ;Restore the DC to level 0 (0=>1)
        mov     DeleteFlags,al          ;Initialize the delete flags

; We need to set the DC level back to 0 so that the objects can be 
; properly freed.  If the DC was already at level 0 then the call is
; harmless.  [kensy]

        cCall   <FAR PTR IRestoreDC>,<hDC,0>

        mov     di,hDC			
        cCall   LockDC			;Lock the DC for a bit

;       Now go off to the physical device block and decrement the
;       DC reference count.  If this is the last DC for the phsyical
;	block, call the driver's disable routine and dispose of any
;       memory associated with the physical instance.

        LMHtoP  si                      ;--> the DC
        mov     di,pPDeviceBlock[si]    ;--> Physical Device Block

	mov	ax,[di].PDevCount.lo	;Save Physical object count
        mov     OFF_PhysID,ax           ;  for walking the stock objects
	mov	ax,[di].PDevCount.hi
        mov     SEG_PhysID,ax
        mov     bl,DCFlags[si]          ;Mask DC type for indexing
        and     bx,DCisMem
        add     bx,bx
        mov     dx,PDevRefCnt[bx][di]   ;Get reference count
	.errnz	PDevMemRefCnt-PDevRefCnt-2
        dec     dx
        js      DeleteDC50              ;Was zero or less, something is wrong
        mov     PDevRefCnt[bx][di],dx   ;Set new count

DeleteDC50:
        xor     bl,DCisMem SHL 1        ;See if any more DCs outstanding
	.errnz	DCisMem-00000001b
	.errnz	PDevMemRefCnt-PDevRefCnt-2
        or      dx,PDevRefCnt[bx][di]
        jz      DeleteDC55              ;No more DCs outstanding
        call    DeleteDC200             ;Unlock the DC
        jmp     DeleteDC80              ;More DCs outstanding.

;	This is the last physical device.  Call the logical device's disable
;       routine and then dispose of the physical device block, PDevice, ...

DeleteDC55:
	regptr	lpPDev,dx,ax		;disable the device

        cCall   GlobalLock,<hPDevice[si]>
        mov     bx,pLDevice[si]
        cCall   OEMDisable[bx],<lpPDev>,no
        cCall   GlobalUnlock,<hPDevice[si]>

;       All the blocks in the DC can now be unlocked.  We want to
;       force the unlocking of the objects, so the reference count
;       in the DC will be set to 1.

        call    DeleteDC200             ;Unlcok the DC
        or      DeleteFlags,DelPhys     ;Show physical is to be deleted
        mov     dx,hPDeviceBlock[si]    ;Get handle to Physical Device Block
        mov     bx,pLDevice[si]         ;Set back link
        lea     bx,hPDevBlock[bx]

;       Walk the chain of physical device blocks for this
;       logical device looking for the physical device.
;
;       What:   bx --> previous link's address (back pointer)
;               dx  =  hPDevice for match

DeleteDC60:
	cmp	[bx],dx 		;Correct physical block?
        je      DeleteDC70              ;  Yes
	mov	bx,[bx] 		;Get next handle to check
        LMHtoP  bx
        lea     bx,hNextPhysDev[bx]
        jmp     DeleteDC60              ;Check out the next one

;       The correct PhysDeviceBlock link has been found.  Remove it from
;       the list and flag it for deletion.  Also set up hPDevice for deletion

DeleteDC70:
        mov     dx,hNextPhysDev[di]     ;Get handle to next PDeviceBlock
	mov	[bx],dx 		;Remove this link from the chain
        mov     ax,hPDevData[di]        ;Set handle of PDevice for deletion
        mov     hPhysicalD,ax

;       The physical device has been taken care of.  If this was the
;       last DC for the logical device, then free the logical module
;
;       Currently:      si --> the DC

DeleteDC80:
        mov     di,hLDevice[si]         ;Get handle of logical device block
        LMHtoP  di                      ;--> logical device block
        dec     DevDCRefCnt[di]         ;Show one less DC outstanding
        jnz     DeleteDC110             ;Not time to throw out device
	cCall	DeleteDC_lpfnFreeLibrary,<hModule[di]>;Free the module
        or      DeleteFlags,DelLog      ;Show logical must go

;       Remove this logical device from the chain of logical devices.

        mov     bx,dataOFFSET hLDevHead ;Set back pointer
        mov     di,hLDevice[si]         ;Set handle to search for

DeleteDC90:
	cmp	[bx],di 		;Found a match yet?
        je      DeleteDC100             ;  yes
	mov	bx,[bx] 		;Get handle of next logical device
        LMHtoP  bx                      ;--> next logical device
        lea     bx,hNextLogDev[bx]
        jmp     DeleteDC90              ;Check out next device

DeleteDC100:
        LMHtoP  di                      ;--> into logical block being deleted
        mov     di,hNextLogDev[di]      ;Get its handle to next
	mov	[bx],di 		;And stuff it in previous block

ifdef DEBUG
; Now we need to remove the DC from the DC chain
DeleteDC110:
        mov     ax,hDC                  ;value to search for
        cmp     hFirstDC,ax             ;see if value we are deleting is at
        jne     WalkDCChain             ;head of list.  If not, walk it!

        mov     bx,hFirstDC             ;get first object 
        NextDC  bx                      ;get next object in list
        mov     hFirstDC,bx             ;point head to this object
        jmps    DeleteDC110A            ;continue on

WalkDCChain:
        mov     bx,hFirstDC
WalkDCChainLoop:
        or      bx,bx                   ;are we at end of list?
        jz      WalkDCChainFailed       ;oops.  not there!
        mov     cx,bx                   ;save previous object in CX
        NextDC  bx                      ;point to next object
        cmp     bx,ax                   ;have we found DC?
        je      FoundDCInChain          ;yup
        jmps    WalkDCChainLoop         ;nope, keep going
    
FoundDCInChain:
        NextDC  bx                      ;get the next handle
        mov     ax,bx                   ;save it
        mov     bx,cx                   ;fill in the next pointer
        LMHtoP  bx                      ;
        mov     [bx].hNextDC,ax         ;
        jmps    DeleteDC110A            ;

WalkDCChainFailed:
ifdef DEBUG
        int     1
endif
        
; Now we need to decrement the selection count of all the logical objects
; in the DC since it isn't a requirement to deselect all the objects before
; deleting a DC.  No need to worry about clipping region since DCs always 
; contain a COPY of the selected region.

DeleteDC110A:
        mov     bx,[si].hLPen
        LMHtoP  bx
        dec     [bx].ilObjSelCount

        CatchUnderOverflow

        mov     bx,[si].hLBrush
        LMHtoP  bx
        dec     [bx].ilObjSelCount

        CatchUnderOverflow

        mov     bx,[si].hLFont
        LMHtoP  bx
        dec     [bx].ilObjSelCount

        CatchUnderOverflow

        mov     bx,[si].hBitmap
        LMHtoP  bx
        dec     [bx].ilObjSelCount

        CatchUnderOverflow

        mov     bx,[si].dchPal
        LMHtoP  bx
        dec     [bx].ilObjSelCount

        CatchUnderOverflow
else;DEBUG

DeleteDC110:                            ; put back old label 

endif;DEBUG

;       All that remains is deleteing the DC, the handles and atoms
;       contained within the DC, and possibly the logical and physical
;       blocks.
;
;       Currently:      si --> the DC

DeleteDC110B:
	test	[si].DCFlags2, deFont	;if a TT font was still selected in
	jz	@f			;this DC it is time to decrement its
	push	[si].hPFont		;select count now.
	push	[si].lpPFont.sel
	push	[si].lpPFont.off
	cCall	UpdateEFTOldFont
@@:
        push    DCLogAtom[si]           ;Push the atoms to delete
        push    DCPhysAtom[si]
        push    DCFileAtom[si]

        mov     di,sp                   ;Save old stack pointer
        mov     bx,hDC                  ;Unlock the DC now
        LUnlock bx
        push    bx                      ;Free the DC

        push    hClipRgn[si]            ;May be null, but that's OK
;
; Delete hRaoClip & hVisRgn.  If hRaoClip == hVisRgn, then push
; NULL instead of hVisRgn (so it doesn't get deleted twice)
;
        mov     ax,hRaoClip[si]
        push    ax
        xor     ax,hVisRgn[si]
        jz      DeleteDC112             ; hRaoClip == hVisRgn? if so, push NULL
        mov     ax,hVisRgn[si]          ; nope, push hVisRgn.
DeleteDC112:
        push    ax

DeleteDC115:
        test    DeleteFlags,DelPhys     ;Delete physical block?
        jz      DeleteDC120             ;  No
        push    hPDeviceBlock[si]       ;  Yes

DeleteDC120:
        test    DeleteFlags,DelLog      ;Delete logical block?
        jz      DeleteDC130             ;  No
        push    hLDevice[si]            ;  Yes

	mov	bx,[si].hLDevice
	LMHtoP	bx
	cmp	[bx].hPhysPalette,0	; is there a palette?
	jz	DeleteDC130		;   no.  nothing to delete
	cCall	GlobalFree,<[bx].hPhysPalette>	; free the physical palette

DeleteDC130:
        mov     si,sp                   ;--> where handles start
        push    di                      ;Save old stack pointer
        sub     di,si                   ;Set count of handles
        shr     di,1
        call    Freehandles
        pop     sp                      ;Remove handles from stack
        mov     cx,hPhysicalD           ;Delete the physical device?
        jcxz    DeleteDC135             ;  No
        cCall   GlobalFree,<cx>         ;  Yes
        mov     si,OFF_PhysID           ;  Delete fonts and stock objects
        mov     di,SEG_PhysID
        farptr  lpPhysID,di,si
        cCall   WalkStock,<lpPhysID>
        cCall   DeleteFontByDevice,<lpPhysID>
        inc     si                      ;No do it for the bitmaps
        adc     di,0
        cCall   WalkStock,<lpPhysID>
        cCall   DeleteFontByDevice,<lpPhysID>

DeleteDC135:
;       cCall   MyDeleteAtom,<DCFileAtom[si]>
;       cCall   MyDeleteAtom,<DCPhsyAtom[si]>
;       cCall   MyDeleteAtom,<DCLogAtom[si]>

        cCall   MyDeleteAtom            ;Parameters already pushed on stack
        cCall   MyDeleteAtom
        cCall   MyDeleteAtom

        mov     al,1                    ;Show success

DeleteDC140:
        GDIClearSem

cEnd

;--------------------------Public-Routine-------------------------------;
; DeleteDC200
;
; Force the unlocking of the lowest level of the DC, then lock
; down the DC itself.
;
; Entry: None.
;
; Returns: SI = pDC.
;
; Error Returns:
;
; Registers Destroyed: BX.
;
; Registers Preserved: None.
;
; Calls: UnlockDC
;
; History:
;  Wed 04-Feb-1987 14:13:21	-by-	Kent Settle	    [kentse]
; Added header and pseudo-code.
;-----------------------------------------------------------------------;

;       Force the unlocking of the lowest level of the DC, then lock
;       down the DC itself.

DeleteDC200	proc	near
	push	di
        mov     si,hDC                  ;Get back hDC
        LMHtoP  bx,si
        mov     DCLockCount[bx],1       ;Force handles to be unlocked
        mov     di,si			;di as parameter, destroyed after call
        cCall   UnlockDC                ;Don't need it locked anymore
        LLock   si                      ;Leave the DC itself lock for a bit
        LMHtoP  si                      ;--> the DC
	pop	di
        ret
DeleteDC200	endp


        if      1
        public  InvalidateClip1
        public  InvalidateClip2
        public  DeleteDC10
        public  DeleteDC20
        public  DeleteDC30
        public  DeleteDC40
        public  DeleteDC50
        public  DeleteDC55
        public  DeleteDC60
        public  DeleteDC70
        public  DeleteDC80
        public  DeleteDC90
        public  DeleteDC100
        public  DeleteDC110
        public  DeleteDC120
        public  DeleteDC130
        public  DeleteDC135
        public  DeleteDC140
        public  DeleteDC200

        ifdef   DEBUG
        public  DeleteDC110A
        public  DeleteDC110B
        endif;  DEBUG

        endif



;--------------------------Public-Routine-------------------------------;
; HANDLE FAR PASCAL GetPhysicalFontHandle(HDC)
; HDC hDC;
;
; The global handle to the physical font that is currently selected
; in the specified DC is returned.
;
; Returns: AX = font handle if OK.
;	   AX = 0 if error.
;
; Warnings:
;	This routine is intended solely for those who wish to reallocate
;	the physical font to NONDISCARDABLE or back to DISCARDABLE for
;	efficiency (thrashing) reasons.  It is an undocumented call.
;
; Effects:
;
; History:
;  Wed 22-Apr-1987 11:58:00p	-by-	R.E.O. SpeedWagon   [-???-]
; Wrote the routine.
;-----------------------------------------------------------------------;

cProc	GetPhysicalFontHandle,<FAR,PUBLIC,EXPORTED>

        parmw   hDC                     ;--> to a real DC
cBegin
	xor	ax,ax			; assume error

        Valid?  hDC,GPFH_exit,OBJ_DC,OBJ_METAFILE
	mov	ax,hPFont[bx]		;Get physical font handle

GPFH_exit:

cEnd


;--------------------------Public-Routine-------------------------------;
; short NEAR PASCAL SaveDCState(HDC)
; HDC  hDC;
; BOOL fSavehRaoClip;
;
; Given an HDC, this routine allocates a state block and saves the specified
; DC's state into it.  The save block handle is returned in AX if OK, else
; zero is returned in AX.
;
; Entry: DC is locked.
;	 GDI Semaphore entered.
;	 SI = hDC.
;
; Return: AX = 0 if error, else
;	  AX = save block handle.
;
;	Format of DC save block:
;
;	# bytes:  description:
;
;	hRgnVis   Saved part of DC (part after hRgnVis is not saved)
;	4	  DCOrgX, DCOrgY of this level when it was saved
;	2	  cbClipRgn (size of clip region data)
;	cbClipRgn Clip region data
;
; Warnings: Upon entering, the DC must be locked, and GDI semaphore
;	    entered.
;
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987  	-by-	Hock Lee	[hockl]
; Changed LockDC stack parameter to register.
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SaveDCState,<NEAR,PUBLIC,>,<si,di>

        ParmW   hDC
cBegin
        xor     ax,ax                   ; assume error
        mov     si,hDC
        or      si,si                   ; return 0 if null HDC
        jnz     @F
        jmp      sdsexit
@@:
	VNotify? si,bx			; make sure visrgns are ok

        mov     si,bx                   ; si --> DC
	cCall	LocalAlloc,<LMEM_MOVEABLE, hVisRgn+2*4> ; min size of save block
	jcxz	sdsexit0	       ; error: return NULL

; The space for the DC has been allocated.
; Copy the current DC into the space just allocated.

        push    ax                      ; save block handle on stack
        xchg    ax,di                   ; di == save block handle

	LLock	di
        LMHtoP  di
	smov	es,ds
        cld
        mov     bx,si                   ; Save pointer to current DC
        mov     cx,(hVisRgn)/2
        rep     movsw                   ; Copy the DC
	.errnz	(hVisRgn) AND 1
;
; Store DC org that clip rgns are aligned to
; We use this later to realign saved state on restore if needed.
;
        mov     ax,DCOrgX[bx]
        stosw
        mov     ax,DCOrgY[bx]
        stosw

        mov     si,hClipRgn[bx]
        call    AppendRgn               ; copy data
	jcxz	sdsClean

; Zero lock count so that LockDC will physically lock objects again

        mov     si,hRaoClip[bx]         ; unlock hRaoClip since it'll get
	stupds	,es
	LUnlockES si			; locked again by LockDC.

	mov	DCLockCount[bx],0	; Zero lock count for this level
	test	[bx].DCFlags2, deFont	;if a TT font was selected into
	jz	@f			;this DC it is time to increment its
	push	[bx].hPFont		;select count now.
	push	[bx].lpPFont.sel
	push	[bx].lpPFont.off
	push	0			;if already selected==>not discardable
	cCall	UpdateEFTNewFont
@@:
        mov     di,hDC			; di as parameter, destroyed after call
	call	LockDC			; Lock the new level

	test	[si].DCFlags2, deFont	;if a TT font was still selected in
; Time to make sure that any selected objects have their selection count
; incremented. [kensy]
; 

ifdef	DEBUG

        ; SDS_inc_selcount_loop depends on the objects to be in order in
        ; the DC...

        .errnz  hLBrush-hLPen-2
        .errnz  hLFont-hLBrush-2
        .errnz  hBitmap-hLFont-2
        .errnz  dchPal-hBitmap-2

        mov     di,hDC
        LMHtoP  di                      ; di --> DC
        mov     dx,dchPal
SDS_inc_selcount_loop:
        mov     bx,dx                   ; use bx for actual indexing
        mov     ax,[di][bx]             ; get object in DC in ax
        or      ax,ax                   ; make sure non-zero
        jz      @F                      ;

        mov     bx,ax                   ; increment object selection count
        LMHtoP  bx                      ;
        inc     [bx].ilObjSelCount      ;

        CatchUnderOverflow

@@:
        dec     dx                      ; move to next index
        dec     dx                      ;
        cmp     dx,hLPen                ;
        jns     SDS_inc_selcount_loop   ;

endif;	DEBUG

	pop	bx			; reget block handle for return
	LUnlock bx
	mov	ax,bx
sdsexit0:
	jmps	sdsexit

sdsClean:
	pop	bx
	LUnlock bx
	cCall	LocalFree,<bx>
	xor	ax,ax			; Return error.

sdsexit:

cEnd


;--------------------------Public-Routine-------------------------------;
; AppendRgn
;
; Makes a copy of the current rgn and stores the handle in the copy
; of the DC. Must preserve BX.
;
; Entry: BX = hDC.
;	 SI = hClipRgn.
;	 ES:DI = place to record rgn.
;
; Returns:
;	CX != 0
;
; Error Returns:
;	CX == 0
;
; Registers Destroyed: AX, flags
;
; Registers Preserved:
;
; Calls: None.
;
; History:
;  August 6, 1991	-by-	Murray Sargent III [v-murrs]
;	Redirected region references to separate segment
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; AppendRgn
; {
;   hNewRgn == 0
;   if (!hClipRgn)
;      if (!hNewRgn = CopyRgnNew()) return FAILURE
;   store hNewRgn
;   return SUCCESS
; }
;-----------------------------------------------------------------------;

AppendRgn   proc    near
	mov	ax,si			; Set AX for CopyRgnNew
        or      si,si
	jz	ar_no_rgn		; go copy data if valid handle.

	push	bx			; Save BX and ES:DI
	push	es
	push	di
	LLock	si			; copy rgn new allocates local mem!
	call	CopyRgnNew
	LUnlock si
	pop	di
	pop	es
	pop	bx

	xor	cx,cx			;assume CopyRgn failed
	or	ax,ax			;did it fail ?
	jz	arfail			;yes. Copy failed 
ar_no_rgn:
	stosw				; AX (new region) => ES:DI
	mov	cx,1			; Works until proven wrong.
arfail: ret

AppendRgn   endp


;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL RestoreDC(HDC,short)
; HDC	hDC;
; short lev;
;
; The specified Display Context will be reset to a previous state.
; If the specified level to restore to is negative one, one level
; should be restored.  If the level is positive, then it is the
; level to restore to.
;
; A request to restore to level 0 is considered a request to restore
; to the very first level of the DC.  New save level is returned in AX
; if everything is OK, else zero is returned in AX.
;
; Entry: DC is locked.
;
; Return: AX = 0 if error, else
;	  AX = new save level.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IRestoreDC,<FAR,PUBLIC,LOADDS>,<si,di>

        parmw   hDC                     ;Handle to DC
        parmw   lev                     ;Level to be restored, -1 indicates pop
cBegin
        GDIRequestSem

        mov     si,hDC                  ;Get pointer to DC to be restored
        Valid?  si,rdcexit,OBJ_DC,OBJ_METAFILE
        TAltMetaFile? si,METARESTOREDC,rdcexit  ;Log it if metafile

        xor     ax,ax                   ;Assume error
        LMHtoP  di,si                   ;DC is locked, so won't move

        mov     dx,lev                  ;Set desired level
        or      dx,dx                   ;Restore to a specific level?
        jge     rdc100                  ;  Yes
        add     dx,DCSaveLevel[di]      ;  No, back up a level or more
        jge     rdc100                  ;Error, can't restore to negative
rdc050:
        jmp     rdcexit

rdc100:
        cmp     dx,1                    ;Map a request for level 0 to be
        adc     dx,ax                   ;  a request for level 1
        cmp     DCSaveLevel[di],dx      ;Already at the correct level?
        jle     rdcexit                 ;  Yes: nothing to do.

rdc200:
        push    dx                      ; save desired level
        mov     cx,[di]                 ; get state block handle
        push    cx
        mov     al,1                    ; fRestoreHRaoClip == TRUE
        cCall	<FAR PTR RestoreDCState>,<si,cx,ax>
        pop     cx                      ; reget state block handle
        push    ax                      ; save result
	cCall	LocalFree,<cx>
        pop     ax                      ; get back RestoreDCState result
        pop     dx                      ; get back requested level
        or      ax,ax
        jz      rdcexit                 ; RestoreDCState error?

        mov     ax,DCSaveLevel[di]      ; get save level to return
        cmp     ax,dx
        jg      rdc200                  ; not there yet: restore to next level
rdcexit:
        GDIClearSem
cEnd
sEnd    code

end
