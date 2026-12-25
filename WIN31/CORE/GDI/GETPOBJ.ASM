	Title	Get Physical Object
	%out	GetPObj
	page	,132
;-------------------------Begin-Module-Header---------------------------;
; Module Name: getpobj.asm
;
; Brief Description: Get physical object.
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
;-------------------------End-Module-Header-----------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include gdiinfo.inc
	include gdiobj.inc
	include gdixform.inc
	include gdibrush.inc
	include gdipen.inc
	include gdidc.inc
	include gdibitm.inc
	include gdipal.inc
	include gdimem.inc
	.286p
	.list

	ExternFP GlobalAlloc
	ExternFP GlobalFree
	ExternFP GlobalLock
	ExternFP GlobalUnlock
	ExternFP FreeObject		;Free a local handle
	ExternFP CreateDIBitmap
	ExternFP DeleteObject

	ExternNP GDILocalAlloc		;Allocate local  object
	ExternFP MulDiv
	ExternFP LockBitmap
	ExternFP UnlockBitmap
	ExternFP SetBitmapBits

	ExternNP PalIndexToPhysical	; get current physical palette color

	extrn	LocalDispose:near

wp	equ	word ptr
NEW_UNREALIZE   equ 1

sBegin	data
	extrn	hBogusPen:word
	extrn	hBogusBrush:word


	ExternW		hForePalette		; current foreground palette
	ExternW		hCurPalette		; currently realized palette
	ExternW		LDefaultPalette		; handle to default palette
sEnd	data


sBegin	code
assumes cs,code
assumes ds,data
page
;--------------------------Public-Routine-------------------------------;
; GetPBitmap
;
; try to realize a physical bitmap on devices that support this feature.
; this function only called once we know device supports bitmap realization.
;
; Entry: per parameters.
;
; Returns:
;		success:
;		  DX:AX = handle to new memory (DX = 0)
;		failure:
;		  DX:AX = 0 --> bitmap not eligible for realization
;		  DX:AX=0x8000:0000 --> something bad.  can't realize
;
; Warnings:
;
; Effects:
;
; History:
;-----------------------------------------------------------------------;

cProc	GetPBitmap,<FAR,PUBLIC>,<si,di>

	ParmW	hDC
	ParmD	lpObj			; logical bitmap

	LocalW	hBitMem

cBegin
;for non-createcompatiblebitmap case, the DC passed in needs to be
;RELATED to the DC which is having the bitmap selected.

	xor	ax,ax
	cwd				; DX:AX = 0 for error return
	les	di,lpObj

	cmp	word ptr es:[di].bmPlanes,0101h	; mono bitmap?
	.errnz	bmBitsPixel-bmPlanes-1
	jnz	no_realize
	jmp	PBitmap_exit			;   yes.  don't realize

; for the lpPDevice, we want to pass in lp to the actual device,
; not a possible bitmap patched up as the DC's PDevice.  get the
; pointer to the real PDevice (we know it's locked) to pass down.
no_realize:
	mov	si,hDC
	LMHtoP	si
	cCall	GlobalLock,<[si].hPDevice>
	push	dx
	push	ax			; lpPhysDevice
	cCall	GlobalUnlock,<[si].hPDevice>

	mov	cx,OBJ_BITMAP-MIN_OBJ+1 ; OEM object ID
	push	cx			; bitmap object
	push	lpObj.sel
	push	di			; lpLogBrush
	xor	ax,ax
	push	ax
	push	ax			; no phys device
	push	ax
	push	ax			; no font xform

	mov	bx,pLDevice[si]
	cCall	OEMRealizeO[bx]
	mov	cx,ax
	or	cx,dx			; DWORD 0 return?
	jz	PBitmap_exit		; yes.  no allocation

	farptr	dwSize,dx,ax
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_SHARE,dwSize>
	or	ax,ax
	jz	PBitmap_bad_exit

	mov	hBitMem,ax
	cCall	GlobalLock,<ax>

;?????? what if there is no memory?  do we fail here and try allocating
;?????? up above again?  or do some sort of complete failure?

	push	[si].lpPDevice.sel
	push	[si].lpPDevice.off
	mov	cx,OBJ_BITMAP-MIN_OBJ+1 ; OEM object ID
	push	cx
	push	lpObj.sel
	push	di			; lpLogBitmap
	push	dx
	push	ax			; lp to new memory for bitmap
	xor	cx,cx
	push	cx
	push	cx			; no font transform

	mov	bx,pLDevice[si]
	cCall	OEMRealizeO[bx]

	push	ax			; remember return value
	cCall	GlobalUnlock,<hBitMem>
	pop	ax

	or	ax,ax			; did realization succeed?
	jnz	happy_bitmap		;   yup.  return new memory

	cCall	GlobalFree,<hBitMem>	;   no.  free memory and fail 
	
PBitmap_bad_exit:
	mov	dx,08000h		; indicate failure with bitmap
	xor	ax,ax
	jmps	PBitmap_exit

happy_bitmap:
	mov	ax,hBitMem		; successful realization.
	xor	dx,dx

PBitmap_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; MakeBitmapCompatible
;
; take a non-device bitmap and make it into a device bitmap, preserving
; the bits if needed.
;
; the logical bitmap handle must remain the same, so we only play with
; the hBits of the bitmap.
;
; Entry: 
;	ASSUME: hBitDude is not mono
;		hBitDude is not already a device bitmap
;		hDC can do device bitmap
;
; Returns:
;		void
;
; Warnings:
;
; Effects:
;
; History:
;-----------------------------------------------------------------------;

cProc	MakeBitmapCompatible,<FAR,PUBLIC>,<si,di>

	ParmW	hDC
	ParmW	hBitDude
	ParmW	bSaveBits

	LocalW	holdBits
	LocalW	holdPlane

cBegin
	cCall	LockBitmap,<hBitDude>

	push	dx
	push	ax			; save lp to bitmap
	farptr	lpHead,dx,ax
	cCall	GetPBitmap,<hDC,lpHead>
	pop	bx			; restore lp to bitmap
	pop	es

	or	dx,dx
	jnz	cant_make_compatible
	or	ax,ax
	jz	cant_make_compatible

	mov	si,hBitDude
	LMHtoP	si
	xchg	[si].bmhBits,ax		; new handle to bits!
	mov	holdBits,ax

	xor	ax,ax
	xchg	[si].bmhPlane,ax	; no hPlane on new one
	mov	holdPlane,ax

	or	[si].bmFlags,BITMAP_DEVICE	; this is now a device bitmap
	mov	di,hDC
	LMHtoP	di
	mov	ax,[di].hPDevice
	mov	[si].bmhPDevice,ax
	mov	ax,[di].pLDevice
	mov	[si].bmpLDevice,ax

	cmp	bSaveBits,0		; do we copy over old bits?
	jz	free_old_bits		;   no.  just lose the memory

; if we need to preserve the old bits, use SetBitmapBits to copy
; over the lump hunk of them.

	xor	ax,ax
	cwd				; start with nothing
	xor	cx,cx
	mov	cl,es:[bx].bmPlanes
plane_loop:
	add	ax,es:[bx].bmWidthPlanes.lo	
	adc	dx,es:[bx].bmWidthPlanes.hi
	loop	plane_loop

; copy bits from the old bitmap to the new one.  it could have
; something meaningful?

	push	hBitDude
	push	dx
	push	ax			; num bytes of bitmap information
	push	es:[bx].bmBits.sel
	push	es:[bx].bmBits.off	; lp to original bits
	cCall	SetBitmapBits

; free up the old bit repositories.  don't need them no more

free_old_bits:
	cCall	GlobalFree,<holdBits>
	cmp	holdPlane,0		; was there a plane hunk?
	jz	cant_make_compatible	;   if not, nothing to do
	cCall	GlobalFree,<holdPlane>	;   if so, free it

cant_make_compatible:
	cCall	UnlockBitmap,<hBitDude>
cEnd


;--------------------------Public-Routine-------------------------------;
; short NEAR PASCAL GetPBrush(HDC,HANDLE)
; HDC	 hDC;
; HANDLE hLObject;
;
; Get physical brush (hDC).  Assumes Display Context has logical
; brush set.
;
; Entry: per parameters.
;
; Returns: AX = hDC if OK.
;	   AX = 0 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	GetPBrush,<NEAR,PUBLIC>,<si,di>

	ParmW	hDC
	ParmW	hLObject

	LocalW	hBits		;Bitmap if brush is pattern
	LocalW	hPD		;Physical Device
	LocalW	hPB		;Physical Brush
	LocalD	lpTextXForm	;Text Xform pointer for OEM realize.
	LocalV	tempLBrush,%(SIZE ilBrushBLK)	;Logical Brush to pass to the OEM
	LocalW	HatchBrush	;0 for hatch non-0 for non-hatch
	LocalW	LockedLbrush	;Physical Device
        LocalW  hPrev           ; ptr to previous in the chain
	LocalW	hExDIB		; handle to device-dependent version of DIB
	LocalW	bFunkorama
	LocalD	Color0
	LocalD	Color1

cBegin

;	Grovel over the chain of brushes until one is
;	found that matches the current physical device.

	mov	hExDIB,0		; assume no DIB->dependent copy

	mov	si,hDC
	LMHtoP	si			; --> DC
	mov	di,pPDeviceBlock[si]
	mov	ax,dpNumBrushes[di]
	or	ax,ax
	mov	di,hBogusBrush
        jz      GetPBrush3

	mov	ax,wp ilObjCount[si]	;Save ID in ax for chain running
	mov	bx,hLObject
	LMHtoP	bx			; --> logical object

	mov	cx,ilBrushOverhead.lbStyle[bx]
	sub	cx,BS_HATCHED
	mov	HatchBrush,cx
	mov	dx,bx			;Save --> logical brush

GetPBrush10:
        mov     hPrev,bx
	mov	di,[bx] 		;Get handle to next on the chain
	or	di,di			;End of chain?
	jz	MakeBrush		;  Yes, will have to realize the brush

	LMHtoP	bx,di			;--> physical brush
	cmp	ax,wp ipBrushDevice[bx] ;Does physical brush's ID match DC's?
	jne	GetPBrush10		;  No, check next brush
	mov	cx,HatchBrush
	or	cx,cx			;Are we dealing with a Hatched Brush?
	jne	GotPBrush		;  No, we have a match
	mov	cx,wp phDrwMode.BkColor[si]
	cmp	cx,wp ipBrushBkColor[bx]   ;Does physical color match?
	jne	GetPBrush10		;  No, check next brush
	mov	cx,wp phDrwMode.BkColor+2[si]
	cmp	cx,wp ipBrushBkColor+2[bx] ;Does physical color match?
	jne	GetPBrush10		;  No, check next brush

GotPBrush:				;Gets here if we have a match
if  NEW_UNREALIZE
        mov     ax,wp ipBrushUnrel[bx]
        or      ax,ax                   ; is the unrealize flag set
        jz      GetPBrush3
        mov     ax, BrushOrgX[si]
        cmp     wp ipBrushOrg[bx], ax
        jnz     GetPBrush1
        mov     ax, BrushOrgY[si]
        cmp     wp ipBrushOrg+2[bx],ax
        jz      GetPBrush2

GetPBrush1:
        mov     ax,[bx]                 ; get ptr to the next
        mov     bx,hPrev

;       mov     bx,[bx]                 ; get ptr to pbject

;----------------------------------------------------------------------------
; The following two lines used to be in the code. The intent was to check
; for the lock count in the handle. However, presumable a long time back, 
; we had deferenced the handle in bx so that LMHLockCount[bx] was actually
; looking at the hibyte of the object-type field. Note, the line above this
; comment block was commented out when this change was made (atleast before
; 3.0 shipped.).
;
; Till very recently, object-types would be smalle numbers with the high
; byte always zero. The two lines of code below would thus always think
; that the object was unlocked at re-realize this. This now breaks because
; we now have a '4F' in the hibyte of object-type.
;
; To fix this and be compatible with 3.0 behaviour, the check for lock count
; is being removed.
;
;        cmp     LMHLockCnt[bx],0        ; is the object locked
;        jnz     GetPBrush2
;
; -by- amitc. 7/30/91.
;-----------------------------------------------------------------------------

        mov     bx,hPrev
        xchg    [bx],ax                 ; delete this object;
        push    dx                      ; save logical brush
        push    ax
	cCall	FreeObject		;Free the object
        pop     dx
        jmp     short MakeBrush         ; realize the brush

GetPBrush2:
        xor     ax,ax                   ; clear unrealize flag
        mov     ipBrushUnrel[bx],ax

GetPBrush3:
endif
	mov	ax,di			;Set return value
	jmp	exitGetPBrush

;	Bummer - now we have to do some real work to have the device
;	realize a brush for us.

MakeBrush:
	mov	cx,BrushOrgX[si]	;Save X origin
	mov	OFF_lpTextXForm,cx
	mov	cx,BrushOrgY[si]	;Save Y origin
	mov	SEG_lpTextXForm,cx
	mov	cx,wp phDrwMode.BkColor[si]
	mov	wp tempLBrush.ilBrushBkColor,cx
	mov	cx,wp phDrwMode.BkColor+2[si]
	mov	wp tempLBrush.ilBrushBkColor+2,cx
	mov	cx,pLDevice[si]

	mov	si,dx			;--> logical brush

	mov	cx,ss			;mov logical brush onto stack so
	mov	es,cx			;we can add the phys color
	lea	di,tempLBrush.ilBrushOverhead
	cld
	add	si,ilBrushOverhead
	movsw

; if we have a palette index instead of an RGB, convert it properly

	lodsw
	mov	dx,ax
	lodsw
	xchg	ax,dx
	or	dh,dh			; high byte set to indicate index?
	jz	brush_non_palette_color

	mov	cx,peForeIndex
	farptr	dwRGB,dx,ax
	cCall	PalIndexToPhysical,<hDC, dwRGB, cx>

brush_non_palette_color:
	stosw
	xchg	ax,dx
	stosw

	movsw
	.errnz	lbStyle
	.errnz	lbColor-lbStyle-2
	.errnz	lbHatch-lbColor-4

	sub	si,ilBrushOverhead+8

	errnz  <(SIZE LogBrush) - 8>

	mov	di,dx			;--> logical brush

	xor	ax,ax
	mov	hBits,ax		;Assume this isn't a pattern brush
	mov	hPB,ax			;Assume realisation will fail

	cmp	ilBrushOverhead.lbStyle[si],BS_PATTERN
	jne	not_simple_pattern
	jmp	GetPBrushPattern

not_simple_pattern:
	cmp	ilBrushOverhead.lbStyle[si],BS_DIBPATTERN
	je	GetPBrushDIBPat
	jmp	GetPBrush50		;This isn't a pattern brush

; The brush is a DIB pattern brush.
;
; before sending things down to the device, we need to get the 
; DIB into a device-dependent form.
;
; first, pretend this is a normal pattern brush for the device

GetPBrushDIBPat:
	mov	tempLBrush.ilBrushOverhead.lbStyle,BS_PATTERN

	cCall	GlobalLock,<[si].ilBrushOverhead.lbHatch>

; we need to compute a pointer to the bits from the packed DIB format

	mov	es,dx
	mov	bx,ax
	mov	dx,ilBrushOverhead.lbColor[si].lo	; wUsage for brush

	cmp	es:[bx].biSize.lo,(SIZE BitmapCoreHeader)
	jne	new_style_header

	mov	cx,es:[bx].bcBitCount
	cmp	cx,NO_COLOR_TABLE
	jge	get_offset_to_bits	; no colors (AX=0)
	mov	ax,1
	shl	ax,cl			; number of colors

	cmp	dx,DIB_PAL_COLORS
	je	palette_color_table

	mov	cx,ax			; remember number of colors
	shl	ax,1
	add	ax,cx			; colors * 3 bytes per color
	.errnz	((SIZE RGBTriple)-3)
	jmps	get_offset_to_bits	

new_style_header:
	mov	ax,es:[bx].biClrUsed.lo
	or	ax,ax
	jnz	get_new_byte_count

	mov	cx,es:[bx].biBitCount
	cmp	cx,NO_COLOR_TABLE
	jge	get_offset_to_bits	; no colors (AX=0)
	inc	ax
	shl	ax,cl			; number of colors

get_new_byte_count:
	mov	cx,ax			; remember number of colors
	cmp	dx,DIB_PAL_COLORS	; palette index table?
	je	palette_color_table	;  yes.  1 WORD entries

	shl	ax,1
palette_color_table:			; palette entries are 1 word each
	shl	ax,1
	.errnz	((SIZE RGBQuad)-4)

; 2-color DIB pattern brushes are kind of ugly (3.0 version at least) 
; in that when used on a mono device, the foreground/background information 
; is lost, the colors being converted on luminance intead.  after 
; conversion, the brush is treated as a mono pattern brush.
;
; to adjust for this, we patch up the DIB's color table so that color 0
; is black and color 1 is white.  this will allow the fore/back information
; to be maintained during conversion to device dependent bitmaps.
;
; this will get done if
;	1) there are only 2 colors
;	2) color table is in DIB_RGB_COLORS
;	3) the DC is monochrome
;

;!!!! future: same loss of info will happen with >2 colors in the DIB.
;!!!! we need a mechanism for sending the DIB brush directly down to the 
;!!!! device for realization.

get_offset_to_bits:
; CX = number of colors
; DX = wUsage
; ES:BX --> BITMAPINFO or BITMAPCORE
	mov	bFunkorama,0
	cmp	cx,2
	jnz	normal_stuff
	cmp	dx,DIB_PAL_COLORS	; palette index table?
	je	normal_stuff

	push	bx
	mov	bx,hDC
	LMHtoP	bx
	cmp	word ptr [bx].dcPlanes,0101h	; mono DC?
	pop	bx
	jnz	normal_stuff		; not mono.  no special work

	mov	bFunkorama,1		; 0x0001 if INFO header
	cmp	es:[bx].biSize.lo,(SIZE BITMAPCOREHEADER)
	jne	not_old_stuff
	neg	bFunkorama		; 0xFFFF if CORE header

; patch up the color table so that color 0 is black and color 1 is white
; save the old values for restoration later.  some messing around needs
; to be done to deal with TRIPLEs (save 3 words) instead of QUADs (save
; 4 words).

not_old_stuff:
	push	bx
	add	bx,es:[bx].biSize.lo
	xor	dx,dx
	xchg	dx,es:[bx]		; word 0 = 0
	mov	Color0.lo,dx

	mov	dx,bFunkorama
	xor	dl,dl			; 0000h if INFO header, FF00h if CORE
	xchg	dx,es:[bx][2]		; word 1 = 0 for INFO, FF00h for CORE
	mov	Color0.hi,dx
	mov	dx,0FFFFh
	xchg	dx,es:[bx][4]		; word 2 = FFFFh
	mov	Color1.lo,dx

	cmp	bFunkorama,1
	jnz	color_fake_finished
	mov	dx,00FFh
	xchg	dx,es:[bx][6]		; word 3 = 00FFh if INFO
	mov	Color1.hi,dx
color_fake_finished:
	pop	bx

normal_stuff:
	add	ax,es:[bx].biSize.lo

; create a device-dependent bitmap to match

	push	es
	push	bx			; remember these

	push	hDC
	push	es
	push	bx			; lp to bitmap info

	mov	cx,CBM_INIT
	cwd
	push	dx
	push	cx			; dwUsage to indicate initialize

	push	es
	push	ax			; lp to the bits

	push	es
	push	bx			; lp to the bitmapinfo

	push	ilBrushOverhead.lbColor[si].lo	; wUsage

	cCall	CreateDIBitmap
	pop	bx
	pop	es			; ES:BX --> bitmapinfo header

; if we messed with the color table of the DIB, we now need to restore
; it to its original state.  restore 4 words if INFO, 3 words if CORE.

	cmp	bFunkorama,0
	jz	no_funk
	add	bx,es:[bx].biSize.lo	; get to color table
	mov	dx,Color0.lo
	mov	es:[bx],dx
	mov	dx,Color0.hi
	mov	es:[bx][2],dx
	mov	dx,Color1.lo
	mov	es:[bx][4],dx
	cmp	bFunkorama,1		; if CORE, only copy 3 words
	jnz	no_funk
	mov	dx,Color1.hi		; INFO has a 4th word to copy
	mov	es:[bx][6],dx

no_funk:
	push	ax
	cCall	GlobalUnlock,<ilBrushOverhead.lbHatch[si]>
	pop	ax
	or	ax,ax
	jnz	setup_pattern_brush
	jmp	GetPBrush110		;  No, abort

setup_pattern_brush:
	mov	hExDIB,ax
        mov     bx,ax
        LMHtoP  bx
        mov     ax,bmhBits[bx]
	jmps	do_pattern_brush

;	The brush that is about to be realized is a pattern brush.
;	Lock down the bitmap for the pattern so that it can be passed
;	to the OEM.
;
;	Since GDI copies the bitmaps into local space when the brush
;	is created, it is known that the bitmap is a memory bitmap.

GetPBrushPattern:
	mov	ax,ilBrushOverhead.lbHatch[si]

do_pattern_brush:
	mov	hBits,ax
	GDIGLOBALLOCK ax
	mov	wp (tempLBrush.ilBrushOverhead.lbColor),ax
	mov	wp (tempLBrush.ilBrushOverhead.lbColor+2),dx
	mov	es,dx			;es:bx --> bitmap descriptor
	mov	bx,ax
	or	dx,ax			;Was the lock successful?
	jnz	GetPBrush40		;  Yes
	jmp	GetPBrush110		;  No, abort

GetPBrush40:
	add	ax,ipBits		;Set the bits pointer within the
	mov	wp es:bmBits[bx],ax	;brush bitmap descriptor
	mov	wp es:bmBits+2[bx],es

;	You don't really want to know this, but if the current DC is a
;	physical DC, then the bmlpBits field can come from the lpPDevice
;	field of the DC, otherwise we must reach into the bitmap of the
;	DC and grab the bmlpPDevice field from there.  At least we don't
;	have to worry about this being the static bitmap.

	mov	si,hDC			;--> to the DC
	LMHtoP	si
	mov	ax,wp lpPDevice[si]	;Assume phsyical device
	mov	cx,wp lpPDevice+2[si]
	test	byte ptr DCFlags[si],DCisMem
	jz	GetPBrush45		;Is a physical device
	push	es			;Is a bitmap.  Get lpPDevice
	push	bx			;  out of the bitmap
	mov	bx,ax
	mov	es,cx
	mov	ax,wp es:bmlpPDevice[bx]
	mov	cx,wp es:bmlpPDevice+2[bx]
	pop	bx
	pop	es

GetPBrush45:
	mov	wp es:bmlpPdevice[bx],ax;Stuff pointer to PDevice
	mov	wp es:bmlpPdevice+2[bx],cx


GetPBrush50:
	regptr	rLB,ss,di		;lpLogicalBrush
	lea	di,tempLBrush.ilBrushOverhead

	LockDataSegment

;	Find out how much space the device needs to realize a brush.
;	The rotations for the brush must be passed in to the inquire
;	as well as the realize.

	mov	si,hDC
	LMHtoP	si
	mov	bx,pLDevice[si]
	mov	ax,OBJ_BRUSH-MIN_OBJ+1	; OEM object ID
	xor	cx,cx
	regptr	rNil,cx,cx		;nil pointer

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice

	cCall	OEMRealizeO[bx],<lpPhysDevice,ax,rLB,rNil,lpTextXForm>,no
	or	ax,ax
	jnz	GetPBrush60
	jmp	short GetPBrush65	;Inquire failed

GetPBrush60:
	add	ax,ipBrushOverhead	;Add in our overhead
	cCall	GDILocalAlloc,<ax>
	or	ax,ax
	jnz	GetPBrush70

GetPBrush65:
	jmp	GetPBrush100		;Allocation failed

GetPBrush70:
	push	ax			;Save handle to Pen
	mov	bx,ax
	LLock	bx			;Lock down the allocated pPen block
	LMHtoP	ax,bx

if   NEW_UNREALIZE
        mov     bx,ax
        xor     ax,ax
        mov     ipBrushUnrel[bx],ax
        mov     ax,BrushOrgX[si]
        mov     wp ipBrushOrg[bx],ax

        mov     ax,BrushOrgY[si]
        mov     wp ipBrushOrg+2[bx],ax
        mov     ax,bx
endif

	regptr	rPB,ds,ax		;Realize the object for the device
	mov	bx,pLDevice[si] 	;Save address of logical device
	mov	dx,ax			;Save address of physical brush
	add	ax,ipBrushOverhead	;Add in our overhead
	mov	cx,OBJ_BRUSH-MIN_OBJ+1	; OEM object ID
	Save	<dx>
	cCall	OEMRealizeO[bx],<lpPhysDevice,cx,rLB,rPB,lpTextXForm>,no
	pop	bx			;Get back hPBrush
	or	ax,ax
	jnz	GetPBrush80
	mov	si,bx			;Remove hPBrush
	jmp	GetPBrush90		;Free pBrush and unlock everything


;	The physical brush has been realized by the device.  Now thread the
;	brush onto our chain of brushes.
;
;	Currently:	di = pointer to logical brush + GDI overhead
;			si = pointer to the DC physical brush
;			dx --> PPen
;			bx = hPPen


GetPBrush80:
	mov	ax,word ptr ilObjCount[si]  ;Set the ID for the physicalBrush
	mov	cx,word ptr ilObjCount+2[si]
	mov	si,dx
	mov	di,hLObject
	LMHtoP	di
	mov	wp ipBrushDevice[si],ax
	mov	wp ipBrushDevice+2[si],cx
	mov	ax,wp tempLBrush.ilBrushBkColor
	mov	wp ipBrushBkColor[si],ax
	mov	ax,wp tempLBrush.ilBrushBkColor+2
	mov	wp ipBrushBkColor+2[si],ax
	mov	hPB,bx			;Save handle to physical brush
	mov	cx,bx			;  and save a copy for later
	xchg	bx,[di] 		;Stuff in logical brush as head of chain
	mov	[si],bx 		;Link up old head

	xor	si,si			;Do not free hPBrush
	mov	bx,cx			;Set hPBrush for unlocking

GetPBrush90:
	LUnlock bx			;Unlock the Physical Brush

	or	si,si			;Deallocate physical brush?
	jz	GetPBrush100		;  No
	cCall	FreeObject,<si> 	;Free allocated brush

GetPBrush100:
	UnlockDataSegment

	mov	ax,hBits		;Unlock pattern bits only if
	or	ax,ax			;  a pattern was involved
	jz	GetPBrush110		;No pattern was involved
	GDIGLOBALUNLOCK hBits

	cmp	hExDIB,0		; was there a dev-dep version?
	je	GetPBrush110		;  no.  don't delete it

	cCall	DeleteObject,<hExDIB>	; say bye to dev-dep version

GetPBrush110:
	mov	ax,hPB			;Return handle to physical brush
					;  or an error
ExitGetPBrush:

CEND

page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetPPen(HDC)
; HDC hDC;
;
; Get physical pen (hDC). Assumes Display Context has a logical
; pen set.
;
; Entry: per parameters.
;
; Returns: AX = handle to physical pen if OK.
;	   AX = 0 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 30 October 1991		-by-	Raymond E. Endres	[rayen]
; Changed the mapping from logical distance to device distance.
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	GetPPen,<FAR,PUBLIC>,<si,di>

	ParmW	hDC

	LocalV	temp,%(SIZE RECT)     ;For translating some points
	Localv	tempPen,%(SIZE LogPen)	;Temp logical pen
	LocalW	hPP			;Physical Pen
	LocalW	hLP			;Physical Pen
	LocalD	PDevice 		;Pointer to physical device block


cBegin

;	Grovel over the current physical pens on the chain looking for
;	one for the correct device and of the correct physical width.

;	Convert the logical pen width to a pixel width

	mov	bx,hDC
	LMHtoP	bx
	mov	si,pPDeviceBlock[bx]
	mov	ax,dpNumPens[si]
	or	ax,ax
	mov	di,hBogusPen
	mov	si,bx
	jz	GotPPen

	mov	si,hLPen[bx]
	mov	hLP,si
	LMHtoP	si		       ;--> logical pen
	add	si,ilPenOverhead
	mov	dx,lopnWidth[si]	;Get logical pen width

	lea	di,tempPen		;Copy the pen to temp space
	mov	ax,ss
	mov	es,ax

	movsw
	movsw
	movsw
	.errnz	lopnStyle
	.errnz	lopnWidth-lopnStyle-2
	.errnz	lopnColor-lopnWidth-4

; if we have a palette index instead of an RGB, convert it properly

	lodsw
	mov	dx,ax
	lodsw
	xchg	ax,dx
	or	dh,dh			; high byte set to indicate index?
	jz	pen_non_palette_color

	mov	cx,peForeIndex
	farptr	dwRGB,dx,ax
	save	<bx>			;BX points to pDC, save it.
	cCall	PalIndexToPhysical,<hDC, dwRGB, cx>

pen_non_palette_color:
	stosw
	xchg	ax,dx
	stosw

	mov	ax,lopnWidth[si-(SIZE LogPen)]	;Get logical pen width
	cCall	MulDiv,<ax, [bx].ViewportExtX, [bx].WindowExtX>
	ABS					;ABS of transformed width
	mov	cx,[bx].PostScaleX		;Get post-scaling factor
	sar	ax,cl				;scale pen to device res.

GetPPen0:
	mov	tempPen.lopnWidth,ax	;Save the physical width

	mov	si,hDC
	LMHtoP	si
	mov	cx,word ptr ilObjCount[si]

GetPPen1:
	mov	bx,hLP			;Walk pen chain looking for pen
	LMHtoP	bx
	mov	ax,tempPen.lopnWidth

GetPPen2:
	mov	di,[bx] 		;Get handle to next on the chain
	or	di,di			;End of chain?
	jz	GetPPen3		;  Yes, will have to realize the Pen

	LMHtoP	bx,di			;--> physical Pen
	cmp	cx,wp ipPenDevice[bx]	;Does physical Pen's device match DC's?
	jne	GetPPen2		;  No, check next Pen
	cmp	ax,ipWidthPixelsX[bx]	;Does physical Pen's width match?
	jne	GetPPen2		;  No, check next Pen
GotPPen:
	mov	ax,di			;Set return value
	jmp	exitGetPPen


;	Bummer - now we have to do some real work to have the device
;	realize a Pen for us.

GetPPen3:
	xor	ax,ax
	mov	hPP,ax			;Assume realization will fail

	mov	bx,pLDevice[si]
	mov	dx,OBJ_PEN-MIN_OBJ+1	; OEM object ID
	xor	cx,cx
	regptr	rNil,cx,cx		;nill pointer

	lea	di,TempPen
	regptr	rLP,ss,di		;lpLogicalPen

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice

	cCall	OEMRealizeO[bx],<lpPhysDevice,dx,rLP,rNil,rNil>,dontunderline
	or	ax,ax
	jnz	GetPPen8
	jmp	GetPPen22		;Inquire failed

GetPPen8:
	add	ax,ipPenOverhead	;Add in our overhead
	cCall	GDILocalAlloc,<ax>
	or	ax,ax
	jnz	GetPPen9
	jmp	GetPPen22		;Allocation failed

GetPPen9:
	push	ax			;Save handle to Pen
	mov	bx,ax

	LLock	bx
	LMHtoP	ax,bx

GetPPen10:
	LockDataSegment

	mov	 si,hDC
	LMHtoP	si
	regptr	rPP,ds,ax		;Realize the object for the device
	add	ax,ipPenOverhead	;Add in our overhead
	mov	cx,OBJ_PEN-MIN_OBJ+1	; OEM object ID
	mov	bx,pLDevice[si]
	cCall	OEMRealizeO[bx],<lpPhysDevice,cx,rLP,rPP,rPP>,dontunderline

	UnlockDataSegment

	pop	bx			;Get back hPPen
	or	ax,ax
	jnz	GetPPen11
	mov	si,bx			;Remove hPPen
	jmp	GetPPen20		;Free pPen and unlock everything

;	The physical Pen has been realized by the device.  Now thread the
;	Pen onto our chain of Pens.
;
;	Currently:	bx = hPPen
;			si = pointer DC

GetPPen11:
	mov	hPP,bx			;Save handle to physical Pen
	LMHtoP	bx
	mov	ax,word ptr ilObjCount[si]	   ;Set the ID for the physicalPen
	mov	wp ipPenDevice[bx],ax
	mov	ax,word ptr ilObjCount+2[si]	     ;Set the ID for the physicalPen
	mov	wp ipPenDevice+2[bx],ax

	mov	ax,tempPen.lopnWidth	;Get physical width
	mov	ipWidthPixelsX[bx],ax	;Set physical sizes of pen


	mov	di,pPDeviceBlock[si]

	errnz	PhysGDIInfo

wptr1	equ	dpAspectX[di]
wptr2	equ	dpAspectY[di]
	defw	wptr1
	defw	wptr2
	Save	<bx>
	cCall	MulDiv,<ax,wptr1,wptr2>
	mov	ipWidthPixelsY[bx],ax

	mov	di,hPP			;Get handle to physical pen
	LMHtoP	si,di			;si --> physical pen
	mov	bx,hLP			;bx --> logical pen
	LMHtoP	bx

	mov	cx,di			;Save a copy of physical pen handle
	xchg	di,[bx] 		;Stuff in logical Pen as head of chain
	mov	[si],di 		;Link up old head

	xor	si,si			;Do not free hPPen
	mov	bx,hPP			;Set hPPen for unlocking

GetPPen20:
	LUnlock bx			;Unlock the Physical Pen

GetPPen21:
	or	si,si			;Deallocate physical Pen?
	jz	GetPPen22		;  No
	cCall	FreeObject,<si> 	 ;Free allocated Pen

GetPPen22:
	mov	ax,hPP			;Return handle to physical Pen
	or	ax,ax
	jz	errGetPPen

	mov	si,hDC
	LMHtoP	si
					;  or an error
exitGetPPen:
	mov	bx,hPPen[si]		;Unloc the old
	or	bx,bx
	jz	exitGetPPen10
	LUnlock bx

exitGetPPen10:
	mov	hPPen[si],ax		;Set the new
	mov	di,ax
	LLock	di			;Lock the new pen down
	LMHtoP	bx,di

	mov	dx,ipWidthPixelsX[bx]
	mov	PenWidthX[si],dx
	mov	dx,ipWidthPixelsY[bx]
	mov	PenWidthY[si],dx

	add	bx,ipPenOverhead
	mov	pPPen[si],bx		;put the new pen in place
	and	DCFlags[si],NOT PenDirty

errGetPPen:
cEnd

page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetBrushOrg(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; The new Brush Origin will be set. The old Brush Origin is returned
; in AX and DX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetBrushOrg,<FAR,PUBLIC,LOADDS>

	parmw	hDC
	parmw	x
	parmw	y

cBegin
	Valid?	hDC,exitSetBrushOrg,OBJ_DC,OBJ_METADC
	mov	ax,x
	mov	dx,y
	xchg	BrushOrgX[bx],ax
	xchg	BrushOrgY[bx],dx

exitSetBrushOrg:

cEnd
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL UnrealizeObject(HANDLE)
; HANDLE hObject;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;  Monday 11-December-1989 16:50   -by-   Ron Gery [rong]
; added unrealizing a palette
;-----------------------------------------------------------------------;

cProc	IUnrealizeObject,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hObject

cBegin
        ValidDebug?  hObject,OBJ_BRUSH,OBJ_PALETTE

        mov     bx,hObject
        or      bx,bx
        jz      UnrealizeObjectError
        LMHtoP  di,bx
        mov     dx,ilObjType[di]
	or	dx,dx			; test ilObjType[di],Stock
	js	UnrealizeObjectError	; stock object: return error.
	errnz	Stock-8000h
	and	dx,NOT OBJ_FLAGS

        cmp     dx,OBJ_BRUSH
	jz	unrealize_brush
        cmp     dx,OBJ_PALETTE
        jnz	UnrealizeObjectError

; unrealizing a palette
; if this palette was the foreground palette, we need to re-realize the
; foregound palette.  indicate by invalidating the current palette.
; if it was not the foreground, but was the current palette, then we
; simply need to invalidate the current palette.

	cmp	bx,LDefaultPalette	; is it the default palette
        jz	UnrealizeObjectError	;   yes.  don't change
	mov	[di].ilpFlags,PR_CHANGED	; need re-realizing

	cmp	bx,hForePalette
	je	invalidate_current_pal
	cmp	bx,hCurPalette
	jnz	palette_unrealized

invalidate_current_pal:
	mov	hCurPalette,0		; invalidate current palette
palette_unrealized:
	mov	ax,1			; successful return
	jmps	UnrealizeObject30

unrealize_brush:
        mov     bx,[di]                 ;Get handle to first physical object

UnrealizeObject10:
        or      bx,bx                   ;End of chain?
        jz      UnrealizeObject20       ;  Yes, can dispose of all phys objects
        cmp     LMHLockCnt[bx],1        ;Physical object locked down?
        LMHtoP  bx                      ;Get next object handle
        jnc     UnrealizeObjectNext
;       jnc     UnrealizeObjectError    ;  Yes, return an error


if   NEW_UNREALIZE
        inc     wp ipBrushUnrel[bx]   ; set the iunrealize falg
endif
UnrealizeObjectNext:
        mov     bx,[bx]
        jmp     UnrealizeObject10

UnrealizeObject20:

ife  NEW_UNREALIZE
        mov     bx,[di]                 ;Get the first handle on the object
        call    LocalDispose
        xor     ax,ax
        mov     word ptr [di],ax        ;zero out the link
        inc     ax                      ;return success
else

;---------------------------------------------------------------------------
; The following line of code actually thrashed ds:ipBrushUnrel, since BX
; is zero when control gets here. This line is being removed:
;
;        mov     wp ipBrushUnrel[bx],bx  ; set the unrealize flag
;
; -by- amitc. 7/30/91.
;---------------------------------------------------------------------------

        mov     ax,di                   ; di is non null(hlobject)
endif

UnrealizeObject30:
cEnd


        public  UnrealizeObjectError
UnrealizeObjectError:
        xor     ax,ax
        jmp     UnrealizeObject30

sEnd	code
end
