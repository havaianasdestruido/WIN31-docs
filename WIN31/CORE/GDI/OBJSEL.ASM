        Title   GDI Select Object
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: objsel.asm
;
; GDI select object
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
        include gdixform.inc
        include gditype.inc
        include gdiinfo.inc
        include gdiobj.inc
        include gdidc.inc
        include gdipen.inc
        include gdibrush.inc
        include gdibitm.inc
        include gdimeta.inc
	include gdirgn.inc
        .list

	ExternNP    ComputeRaoRgn
        ExternFP    SetRectRgn

        ExternFP    LockBitmap             ;Lock a Bitmaps
        ExternFP    UnlockBitmap           ;Unlock a Bitmap

        externFP    GetBkColor
        externFP    SetBkColor
        externFP    GetTextColor
        externFP    SetTextColor
        externFP    CreateRectRgn
        externFP    SelectVisRgn
        externFP    SelectClipRgn
        externNP    GetPBrush
        externFP    GetPPen
        externFP    GetPFont
        externFP    CheckMetaFile

	ExternFP    MakeBitmapCompatible

;***        externFP    SelectPalette

sBegin  data

	ExternW hStaticBitmap

sEnd    data

sBegin  code
assumes cs,code
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; HANDLE SelectObject(HDC, HANDLE)
; HDC hDC;
; HANDLE hObj;
;
; The given object is selected.  If the object is a bitmap, it must
; have a color format compatible with the DC.
; Return: AX = 0 if error, else AX = old object.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 29-Aug-1991 21:25:45  -by-  David N. Weise  [davidw]
; Cleaned up the spagetti code and replaced it with a jump
; table. What a concept.
;
; -by- amitc 7/30/91.
; The optimization for doing nothing if new objectis the same as the
; old object is being taken out as it makes us incompatible with
; 3.0 and does not seem to give us any significant performance gains.
; Powerpoint columbus.ppt (full color one) is only 1.2 percent faster
; with this optimization.
;
;  Mon 12-Jan-1987 14:54:13	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SelectBitmap,<FAR,PUBLIC,EXPORTED>,<si,di>

        ParmW   hDC
        ParmW   hObj

	LocalW	hGBitmap
	LocalW	AssocPDevice		;PDevice associated with the bitmap
	LocalW	RasterCaps
	LocalW  DontClip
cBegin

; This function is called by our trusted USER, there is no need to validate
; in retail

        ValidDebug? hDC,OBJ_DC

	mov	di,hObj
	or	di,di
	jnz	HaveBitmap
	mov	di,hStaticBitmap
HaveBitmap:

        ValidDebug? hObj,OBJ_BITMAP
	mov	ax,1
	jmp	SelectBitmap1
cEnd

select_table	label word

	dw	select_pen
	dw	select_brush
	dw	select_font
	dw	select_palette
	dw	select_bitmap
	dw	select_clip_rgn

	.errnz	OBJ_BRUSH   - OBJ_PEN	  -1
	.errnz	OBJ_FONT    - OBJ_BRUSH   -1
	.errnz	OBJ_PALETTE - OBJ_FONT	  -1
	.errnz	OBJ_BITMAP  - OBJ_PALETTE -1
	.errnz	OBJ_RGN     - OBJ_BITMAP  -1

cProc	ISelectObject,<FAR,PUBLIC,LOADDS>,<si,di>

        ParmW   hDC
        ParmW   hObj

	LocalW	hGBitmap
	LocalW	AssocPDevice		;PDevice associated with the bitmap
	LocalW	RasterCaps
	LocalW  DontClip
cBegin
        GDIRequestSem
        Valid?  hDC,exitSelectObject,OBJ_DC,OBJ_METAFILE
        mov     di,hObj                     ;Get type of the object
        Valid?  di,exitSelectObject,OBJ_PEN,OBJ_RGN

        TAltMetaFile? hDC,METASELECTOBJECT,exitSelectObject ;Check if the DC is a metafile
	VNotify? hDC,bx

	xor	ax,ax			; assume failure
	LMHtoP	bx,di			; BX => handle of the object.
	mov	si,hDC
	LMHtoP	si
        mov     bx,ilObjType[bx]
	and	bx,NOT OBJ_FLAGS        ;ignore object flags
	cmp	bx,OBJ_RGN
        jbe     @F
        jmp     exitSelectObject
@@:
	sub	bx,MIN_OBJ
	shl	bx,1
	jmp	select_table[bx]

select_clip_rgn:
	cCall	SelectClipRgn,<hDC,di>	;  Region, select it in as user clip
	jmp	exitSelectObject	; local way out to exit.

select_palette:
;**	cCall	SelectPalette,<hDC,di>	; this should be done thru USER
	jmps	exitSelectObject	; local way out to exit.

select_brush:
        cCall   GetPBrush,<hDC,di>
        or      ax,ax
        jz      exitSelectObject

        mov     di,hPBrush[si]
        or      di,di
	jz	@F
	LUnlock di			;unlock the old pBrush
@@:	mov	hPBrush[si],ax		;Set the new pBrush
        mov     di,ax
	LLock	di			;lock the brush down and add
        LMHtoP  di
	add	di,ipBrushOverhead	;add in our overhead so we're
					;pointing at the OEM data
	mov	pPBrush[si],di		;Set the physical brush

        mov     ax,hObj
        xchg    hLBrush[si],ax          ;Set the new logical object
	jmps	so_return_success

select_pen:
	xchg	di,hLPen[si]		;xchng new and old
	cCall	GetPPen,<hDC>
	or	ax,ax			;Check the return value
	mov	ax,di
	jnz	so_return_success
	xchg	hLPen[si],di		;Set the old object back
	xor	ax,ax
	jmps	exitSelectObject

select_font:
	xchg	di,hLFont[si]		;xchng new and old
        cCall   GetPFont,<hDC,di>
	or	ax,ax			;Check the return value
        mov     ax,di
	jnz	so_return_success
	xchg	hLFont[si],di		;Set the old object back
        xor     ax,ax
	jmps	exitSelectObject

so_return_success:

        ifdef   DEBUG

        ; increment the select count of the new object
        mov     bx,hObj
        LMHtoP  bx
        inc     [bx].ilObjSelCount

        CatchUnderOverFlow

        ; decrement the select count of the old object
        mov     bx,ax
        or      bx,bx                   ;make sure old object != NULL
        je      @F                      ;(this happens at boot time)
        LMHtoP  bx
        dec     [bx].ilObjSelCount

        CatchUnderOverFlow

        endif;  DEBUG

@@:
	or	ax,ax			;and return the old
	jnz	exitSelectObject	;Make sure walt gets a return value
	inc	ax

exitSelectObject:
        GDIClearSem

cEnd


errSelectObject:
        xor     ax,ax
	jmps	exitSelectObject

Public	    select_bitmap

select_bitmap:

;       A bitmap is to be selected (if the handle is to a memory bitmap).
;       The selection will be allowed only if the color format of the
;       bitmap is the same as the DC's, and only if the DC is to a bitmap.

	xor	ax,ax
SelectBitmap1:
	mov	DontClip,ax		;Assume we set up visrgn
        xor     ax,ax
	mov	AssocPDevice,ax 	;Assume static bitmap

	mov	bx,hDC			;Only allow if the DC is
        mov     cx,bx
        jcxz    errSelectObject
	LMHtoP	bx			;  to a memory bitmap
        test    DCFlags[bx],DCisMem
	jz	errSelectObject 	;Error, not a memory DC

	mov	si,pPDeviceBlock[bx]	;Get color format for device
	mov	dx,dpRaster[si] 	;remember the raster caps in case
	mov	RasterCaps,dx		; don't lose 'em for a while

        mov     al,byte ptr dpPlanes[si]
        mov     ah,byte ptr dpBitsPixel[si]
	.errnz	bmBitsPixel-bmPlanes-1	;Planes is LSB

	LMHtoP	si,di			;--> object
	cmp	di,hStaticBitmap	;only the stock bitmap can be
	je	SelectBitmap5		; selected more than once

	test	bmFlags[si],BITMAP_64K	;if the bitmap is not >64k just
	jz	SelectBitmap3		;   press on

	test	dx,RC_BITMAP64		;else its an error if the driver
	jz	errSelectObject 	;   doesn't support >64 bitmaps

SelectBitmap3:
	mov	dx,hPDevice[bx] 	;Save PDevice for later
        mov     AssocPDevice,dx

	cmp	bmCount[si],0		;the bitmap is selected into
	je	SelectBitmap5		;only one DC at a time

	cmp	cx,bmhDC[si]		;if its selected make sure
	je	SelectBitmap5		;its selected into this dc.

        GdiLogError DBF_WARNING,ERR_SELBITMAP,"Bitmap already selected" ; Or else, log error.
sberr0:
        jmp     errSelectObject

SelectBitmap5:
	push	di			;push handle for LockBitmap
	mov	di,ax			;Save the color info in di

	cCall	LockBitmap ;,<hObj>	;(bitmap handle pushed above)
        jcxz    sberr0                  ;  No, hosed

	mov	es,dx			;es:di --> bitmap
	xchg	di,ax			;Get the color info of the device back

; if device bitmap, need to make sure that the bitmap belongs to the 
; device to which it is being selected.

	test	[si].bmFlags,BITMAP_DEVICE ; is this a device bitmap?
	jz	not_dev_specific		
	mov	dx,[si].bmhPDevice	;   yes.  make sure it's
	cmp	dx,AssocPDevice 	;   correct device
	jz	SelectBitmap10
	jmps	errSelectBitmap 	; incorrect device.  error

not_dev_specific:
        mov     dx,es:bmType[di]
	or	dx,dx			;Memory bitmap?
	jnz	errSelectBitmap 	;  No, don't allow it

	mov	si,es:word ptr (bmPlanes[di]) ;Get color format of the bitmap
	.errnz	bmBitsPixel-bmPlanes-1
	cmp	si,0101H		;Everyone can do monochrome
	jz	SelectBitmap10		;
	cmp	si,ax			;Well, is it in the device's format?
	jnz	errSelectBitmap

	test	RasterCaps,RC_DEVBITS
	jz	SelectBitmap10

; we know: 
;	device is a device-bitmap kind of guy
;	bitmap is not a device bitmap and is not monochrome.
; so let's try to make the bitmap a device bitmap.

	cCall	UnlockBitmap,<hObj>
	mov	ax,1			; save bits in conversion
	cCall	MakeBitmapCompatible,<hDC,hObj,ax>
	cCall	LockBitmap,<hObj>	; possible new location
	mov	es,dx			; es:di --> bitmap
        mov	di,ax
        jmps	SelectBitmap10

errSelectBitmap:
	cCall	UnlockBitmap,<hObj>	;Unlock the bitmap and return error
        jmp     errSelectObject

SelectBitmap10:

;       Have to generate the bmlpPDevice pointer.  We know that the PDevice
;       is locked down, we just don't know what it's address is.  Lock
;       and unlock the hPDevice to get the address

	push	es			;Save segment of bitmap
        xor     ax,ax
        cwd
	mov	cx,AssocPDevice 	;Static bitmap?
	jcxz	SelectBitmap12		;  Yes, skip this
        save    <cx>
        GDIGLOBALLOCK   cx
        push    dx
        push    ax
        GDIGLOBALUNLOCK cx
        pop     ax
        pop     dx

SelectBitmap12:
        pop     es
	mov	es:[di].bmlpPDevice.off,ax
	mov	es:[di].bmlpPDevice.sel,dx

        mov     bx,hDC
	LMHtoP	bx			; --> DC

;
; In the case where hVisRgn == hRaoClip (hClipRgn == NULL), hVisRgn may
; be locked.  So we must unlock and lock hRaoClip around the SetRectRgn
; call here.  pRaoClip will get set up properly if it moved when we call
; ComputeRaoRgn later.
;
	mov	ax,DontClip		;don't bother if we're not
	or	ax,ax			; supposed to touch the visrgn
	jnz	SelectBitmap13

	push	es			; save these registers
        push    bx

	mov	cx,hVisRgn[bx]		; get copy of hVisRgn
	mov	bx,hRaoClip[bx] 	; get hRaoClip
	push	bx			; save it for lock...
	push	es
	stupds	,es			; ES:RGNDATA
	LUnlockES bx			; and unlock it.
	pop	es

arg1	equ	es:bmWidth[di]		;Right
arg2	equ	es:bmHeight[di] 	;Bottom
        cCall   SetRectRgn,<cx,ax,ax,arg1,arg2> ;Set the new clip rgn (note: ax=0)
	pop	bx			; get back hRaoClip
	stupds	,es			; ES:RGNDATA
	LLockES bx			; and lock it back down

	pop	bx			; restore these guys
        pop     es

SelectBitmap13:
	mov	word ptr (dcPlanes[bx]),si ;Set the new color format
	.errnz	dcBitsPixel-dcPlanes-1

; if device is a DEVBITS kind of device, it wants to know about the
; new selection.  so tell it.

        mov     si,pPDeviceBlock[bx]
	test	[si].dpRaster,RC_DEVBITS
	jz	no_device_select

	push	bx			; remember pDC
	push	es			; remember selector of bitmap

	push	es:[di].bmlpPDevice.sel
	push	es:[di].bmlpPDevice.off ; lpPDevice of actual device
	push	[bx].lpPDevice.sel
	push	[bx].lpPDevice.off	; lp to former bitmap
	push	es
	push	di			; lp to new bitmap
	xor	ax,ax
	push	ax
	push	ax			; 0 flags

	mov	si,pLDevice[bx]
	cCall	OEMSelBitmap[si]	; Mr. Device: new selection!
	pop	es
	pop	bx

no_device_select:
	mov	[bx].lpPDevice.off,di	;Set the new pDevice
	mov	[bx].lpPDevice.sel,es

	mov	si,hObj 		;Get handle to bitmap
	xchg	hBitmap[bx],si		;Set to new value, save old

	mov	di,si			;Save the old handle while we set some colors
        or      si,si
        jz      SelectBitmap20
        cCall   UnlockBitmap,<si>
        LMHtoP  si
        dec     bmCount[si]

SelectBitmap20:
        mov     si,hObj
        LMHtoP  si
        inc     bmCount[si]
        mov     ax,hDC
        mov     bmhDC[si],ax
	mov	si,ax			;SI = hDC

	cmp	DontClip,0
	jne	SelectBitmap30

	regptr	regColor,dx,ax		;Set current colors

        cCall   GetBkColor,<si>
        cCall   SetBkColor,<si, regColor>
        cCall   GetTextColor,<si>
        cCall   SetTextColor,<si, regColor>
	cCall	ComputeRaoRgn,<si>

SelectBitmap30:
	mov	ax,di			;return old value
        jmp     so_return_success       ;and return the old

sEnd    Code
end
