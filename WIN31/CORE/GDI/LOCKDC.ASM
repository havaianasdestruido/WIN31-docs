        TITLE   Lock/Unlock DC
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: lockdc.asm
;
; Lock/unlock display context.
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
        include gdidc.inc
        include gdibitm.inc
        include gdipen.inc
        include gdibrush.inc
        include gdipfont.inc
        include fontdefs.inc
	include gdirgn.inc
        .list

        externFP LockBitmap             ;Lock a Bitmap
        externFP UnlockBitmap           ;Unlock a Bitmap
        externFP LockResource           ;Lock down a discardable resource

sBegin  data

        Externw hStaticBitmap

;       The overheads are used to bias some of the pointers to point to
;       the OEM physical data of certain objects.

Overheads label word
        dw      0                       ;LDevice
        dw      0                       ;RaoClip
        dw      0                       ;PDeviceBlock
        dw      ipPenOverhead           ;Pen
        dw      ipBrushOverhead         ;Brush
        dw      0                       ;Font transform

	.errnz	hRaoClip-hLDevice-2
	.errnz	hPDeviceBlock-hRaoClip-2
	.errnz	hPPen-hPDeviceBlock-2
	.errnz	hPBrush-hPPen-2
	.errnz	hPFontTrans-hPBrush-2

sEnd    data

sBegin  code
assumes cs,code
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; short NEAR PASCAL UnlockDC()
;
; The DC is unlocked.  If the new level of the DC becomes 0 then the
; physical objects will be unlocked also.
;
; Entry: DI = hDC.
;
; Warnings:
;	DI,ES,BX,CX,DX destroyed after call
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987	-by-	Hock Lee	[hockl]
; Changed stack parameter to register parameter.
; Changed from far to near function.
; DI is not preserved.
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	UnlockDC,<NEAR,PUBLIC>

cBegin nogen

        xor     cx,cx
        jmpnext

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; short NEAR PASCAL LockDC()
;
; The DC is locked down in place.  If the current
; level of the DC is locked, then only the lock count will
; be incremented.  If the current level isn't locked down,
; the all of the required physical pointers will be generated.
;
; No error checking will be done.  Everything that's in the DC
; will have been allocated, and if it isn't there anymore, then
; the entire system is corrupt and will die shortly anyway.
; The refernece count in the logical object will be checked
; for overflow, and no increment done if at the maximum.
;
; We want this to be reasonably fast.
;
; Entry: DI = hDC.
;
; Warnings:
;	DI,ES,BX,CX,DX destroyed after call
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987	-by-	Hock Lee	[hockl]
; Changed stack parameter to register parameter.
; Changed from far to near function.
; DI is not preserved.
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	LockDC,<NEAR,PUBLIC>

cBegin nogen

        mov     cl,1
        jmpnext stop
;       jmp     LockUnlock
        errn$   LockUnlock

cEnd nogen

;--------------------------Public-Routine-------------------------------;
; short NEAR PASCAL LockUnlock()
;
; The internal routine which actually does the locking/unlocking
; of the Display Context.
;
; Entry: DI = hDC
;	 CX = lock/unlock flag	     0 if unlock
;
; Warnings:
;	DI,ES,BX,CX,DX destroyed after call
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987	-by-	Hock Lee	[hockl]
; Changed stack parameter to register parameter.
; Changed from far to near function.
; DI is not preserved.
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   LockUnlock,<NEAR,PUBLIC>,<si>

;;;;	request passed in CX

cBegin
        LMHtoP  si,di                   ;si --> the DC
        xor     ax,ax                   ;Assume not a DC
        mov     bx,ilObjType[si]        ;Make sure this is a DC
        and     bx,NOT OBJ_FLAGS
        cmp     bx,OBJ_DC
	jb	@F
        cmp     bx,OBJ_METADC
	jbe	Lock5
@@:
	jmp	LockUnlockExit
	.errnz	OBJ_IC-OBJ_DC-1
	.errnz	OBJ_DISABLED_DC-OBJ_IC-1
	.errnz	OBJ_METADC-OBJ_DISABLED_DC-1

Lock3:	jmp	Unlock10		;Vector to unlock code

Lock5:	mov	bx,DCLockCount		;Set index to the lock count
        mov     ax,word ptr [bx][si]    ;Get the lock count
        jcxz    Lock3                   ;Request is to unlock the DC

;       Lock the DC
;
;       If the DC is already locked at this level, then just increment
;       the lock count without actually locking anything else.

        inc     ax
	mov	[bx][si],ax
        dec     ax
	jz	@F
        jmp     LockUnlockGoodExit      ;Already locked, return new level
@@:
        LLock   di                      ;Lock the DC into place

;       If the DC has the PartialDC flag set, then the logical objects
;       are not locked down, only the LDeviceBlock and the PDevice are
;       locked.  The logical objects haven't been selected into a
;       PartialDC yet, so they are skipped.

;       Lock the global stuff.
;
;       First lock down the physical device and save the pointer in the DC.
;       If the physical device is a bitmap, then the bmBits pointer will
;       have to be set up along with the bmlpPDevice pointer.

        GDIGLOBALLOCK   hPDevice[si]    ;Lock the device
	mov	[si].lpPDevice.off,ax	;Set the pointer in the DC
	mov	[si].lpPDevice.sel,dx
	mov	di,WORD PTR DCFlags[si] ;only interested in LSB
        test    di,DCisMem
        jz      Lock20                  ;Is a physical device

        mov     bx,hBitmap[si]          ;Is a bitmap.  Lock down bitmap,
        LMHtoP  bx                      ;  set the bmBits pointer, and the
        inc     bmCount[bx]             ;  bmlpPDevice
        cCall   LockBitmap,<hBitmap[si]>;Lock the bitmap

;       Since this could have a discardable bitmap selected into it,
;       we must test for a failure of the lock.  If the lock does
;       fail, then return the big 0.

        jcxz    errorLockDC

        mov     es,dx                   ;Set bmBits pointer
        mov     bx,ax

	xchg	[si].lpPDevice.off,ax	;Set the pointer in the DC
	xchg	[si].lpPDevice.sel,dx
        mov     cx,hBitmap[si]          ;If this is the static bitmap,
        cmp     cx,[hStaticBitmap]      ;  set the address to zero
        jne     Lock10
        xor     ax,ax
        cwd

Lock10: mov	es:[bx].bmlpPDevice.off,ax ;Set bmlpPDevice
	mov	es:[bx].bmlpPDevice.sel,dx

Lock20:
	mov	bx,hRaoClip-hLDevice	;Set loop count and index (partial)
        .errnz	hRaoClip-hLDevice-2     ;Only want these two objects
        test    di,PartialDC            ;Clear 'Z' if partial DC
	jnz	Lock40			;Is partial, skip font

	cCall   LockResource,<hPFont[si]>    ;Lock the physical font
	mov	[si].lpPFont.sel,dx	; ...offset stays the same

if 0
        test    DCFlags2[si],dfFont
        jz      Lock25
        add     ax,fhType

Lock25:
        mov     bx,ax

	mov	[si].lpPFont.off,ax	;Set the pointer in the DC
	mov	[si].lpPFont.sel,dx
        push    ds

        mov     ds,dx                   ;  the physical font if needed
	mov	ax,[bx].ffhBitsOffset.lo
	mov	cx,[bx].ffhBitsOffset.hi
        test    byte ptr fhType[bx],PF_BITS_IS_ADDRESS
        jnz     Lock30                  ;It is an actual address
        add     ax,bx                   ;Add offset into phsyical address
        add     cx,dx

Lock30:
	mov	[bx].fhBitsPointer.off,ax
	mov	[bx].fhBitsPointer.sel,cx
        pop     ds
endif
        mov     bx,hPFontTrans-hLDevice ;Set loop count and index (not partial)

Lock40: mov	di,hLDevice[si][bx]	;Lock down next object
	cmp	bx,2			;Bypass pRaoClip (ptr's always deref'd
	jz	Lock50			; by routine, so pRaoClip not used)
        LLock   di
        LMHtoP  di			;Dereference object handle
	add	di,ds:Overheads[bx]	;Skip any overhead on objects
        mov     pLDevice[si][bx],di	;Store object ptr
Lock42: dec	bx			;--> next object to lock
        dec     bx
        jns     Lock40                  ;More to lock
	jmps	LockUnlockGoodExit

Lock50: stupds	,es
	LLockES di
	jmp	Lock42

	.errnz	hRaoClip-hLDevice-2
	.errnz	hPDeviceBlock-hRaoClip-2
	.errnz	hPPen-hPDeviceBlock-2
	.errnz	hPBrush-hPPen-2
	.errnz	hPFontTrans-hPBrush-2

;	.errnz	pRaoClip-pLDevice-2
;	.errnz	pPDeviceBlock-pRaoClip-2
	.errnz	pPDeviceBlock-pLDevice-4
	.errnz	pPPen-pPDeviceBlock-2
	.errnz	pPBrush-pPPen-2
	.errnz	pPFontTrans-pPBrush-2

;       Like, all's been done that needs to be done.   Return to
;       the caller with non-zero to show all is OK.

LockUnlockGoodExit:
        mov     al,1
	jmps	LockUnlockExit

errorLockDC:
        LUnlock di                      ;Unlock the DC once
        xor     ax,ax                   ;Show error

LockUnlockExit:

cEnd

;--------------------------Public-Routine-------------------------------;
; Unlock10
;
; Unlocks the given DC.
;
; Entry: AX = reference count.
;	 BX = offset to DCLockCount.
;	 SI = pDC;
;	 DI = hDC;
;
; Returns: AX = 0 if unlock is not performed.
;	   AX = 1 if unlock is performed.
;
; Error Returns: None.
;
; Registers Destroyed: BX, DI, flags.
;
; Registers Preserved: None.
;
; Calls: UnlockBitmap.
;
; History:
;  Thu 05-Feb-1987 14:59:10	-by-	Kent Settle	    [kentse]
; Added header and pseudo-code.
;-----------------------------------------------------------------------;

Unlock10	proc	near
        or      ax,ax
        jz      LockUnlockExit          ;Already unlocked
        dec     ax
	mov	[bx][si],ax
        jnz     LockUnlockExit          ;Not time to unlock everything

;       Unlock the Global stuff first.

	GDIGLOBALUNLOCK  hPFont[si]         ;Unlock the physical font

        GDIGLOBALUNLOCK  hPDevice[si]       ;Unlock the device
        test    DCFlags[si],DCIsMem
        jz      Unlock20                    ;Is a physical device
        mov     bx,hBitmap[si]              ;Is a bitmap
        LMHtoP  bx
        dec     bmCount[bx]
        cCall   UnlockBitmap,<hBitmap[si]>  ;Unlock the bitmap
	.errnz	DCIsMem-00000001b

;       All the local pointers can be rolled and unlocked
;       without calling the Kernel.

Unlock20:
        LUnlock di                           ;Unlock the DC itself
        mov     bx,hPFontTrans-hLDevice      ;Set loop count and index

Unlock30:
        mov     di,hLDevice[si][bx]     ;Lock down the next object
	cmp	bx,2			;Bypass hRaoClip (ptr's always deref'd
	jz	Unlock50		; by routine, so pRaoClip not used)
        LUnlock di
Unlock42:
	dec     bx                      ;--> next object to unlock
        dec     bx
        jns     Unlock30                ;More to unlock

        .errnz   hRaoClip-hLDevice-2
        .errnz   hPDeviceBlock-hRaoClip-2
        .errnz   hPPen-hPDeviceBlock-2
        .errnz   hPBrush-hPPen-2
        .errnz   hPFontTrans-hPBrush-2

        jmp     LockUnlockGoodExit      ;All done

Unlock50:
	stupds	,es
	LUnlockES di
	jmp	Unlock42

Unlock10	endp

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL farUnLockDC()
;
; far access to LockDC()
; History:
;  Wed 10-Oct-1990 11:00:00	-by-	Lin Shaw	    [Lins]
;	    Put in this call so ResetDC can call it from ESC segment
;-----------------------------------------------------------------------;

cProc	farUnlockDC,<FAR,PUBLIC>,<di>
	parmw	hDC

cBegin
	mov	di, hDC
	cCall	UnLockDC
cEnd

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL farLockDC()
;
; far access to UnLockDC()
;
;-----------------------------------------------------------------------;

cProc	farLockDC,<FAR,PUBLIC>,<di>
	parmw	hDC

cBegin
	mov	di, hDC
	cCall	LockDC
cEnd

sEnd    code
end
