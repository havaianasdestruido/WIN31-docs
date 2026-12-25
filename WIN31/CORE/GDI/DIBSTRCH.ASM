	title	DIB stretching
	%out	DIB stretching
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: dibstrch.asm
;
; code for StretchDIBits
; 
; Created:
; Author:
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
	include	gdiobj.inc
	include gdidc.inc
	include gdimeta.inc
	include	gdiinfo.inc
	include	gdirgn.inc
	include	gdixform.inc

	include	gdibitm.inc
	include	gdipal.inc
	.list

	ExternFP	GlobalLock
	ExternFP	GlobalUnlock

	ExternFP	DeleteDC
	ExternFP	SelectObject
	ExternFP	DeleteObject
	ExternFP	StretchBlt

	ExternFP	CheckMetaFile
	ExternFP	CreateCompatibleDC
	ExternFP	RgnWalk
	externFP	farLPtoSP		; XLATE.ASM
	ExternFP	GDISelectPalette

	ExternNP	ConvertPM11toPM20
	ExternFP	MakePhysicalIndexTable
	ExternFP	MakeRGBColorTable
	ExternNP	PrepareBitmapInfo
	ExternFP	SetDIBitsToDevice
	ExternFP	CreateDIBitmap

createSeg _DIBITMAP,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; StretchDIBits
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
;  Saturday 17-February-1990 13:52   -by-   Ron Gery [rong]
; added it to win3 at the last possible moment.  
;-----------------------------------------------------------------------;

cProc	IStretchDIBits,<FAR,PUBLIC,LOADDS>,<si,di>
	
	ParmW	hDC
	ParmW	DestX
	ParmW	DestY
	ParmW	DestXE
	ParmW	DestYE
	ParmW	SrcX
	ParmW	SrcY
	ParmW	SrcXE
	ParmW	SrcYE
	ParmD	lpBitsBuffer
	ParmD	lpBitmapInfo
	ParmW	wUsage
	ParmD	dwROP

	LocalW	NumScansDone
	LocalW	wColorTableSize
	LocalV	LocalState,%(SIZE RGNSTATE)

	LocalW	nTranslateSize
	LocalD	lpTranslate	
	LocalW	hLogPal24
	LocalD	lpMyInfo

	LocalW	hTempBitmap
	LocalW	hOldBitmap
	LocalW	hTempDC
	LocalW	hOldPal
	LocalW	DevDXE
	LocalW	DevDYE
	LocalW  bRegionEmpty 
	LocalV	DevDest,%(SIZE RECT)		; dest in device coords

cBegin	
	mov	si,hDC
        Valid?  si,StretchDIB_exit,OBJ_DC,OBJ_METAFILE
	TMetaFile? si,METASTRETCHDIB,StretchDIB_exit
	VNotify? si,bx

	xor	ax,ax
	mov	NumScansDone,ax
	mov	wColorTableSize,ax
	mov	nTranslateSize,ax
	mov	lpTranslate.sel,ax
	mov	lpTranslate.off,ax
	mov	hLogPal24,ax
	dec	ax				;get -1
	mov	bRegionEmpty,ax			;assume none of it is visible.

	les	bx,lpBitmapInfo
	mov	lpMyInfo.off,bx
	mov	lpMyInfo.sel,es
	LMHtoP	si

; convert destination coordinates to screen

	mov	ax,DestX
	mov	DevDest.left,ax
	add	ax,DestXE
	mov	DevDest.right,ax
	mov	ax,DestY
	mov	DevDest.top,ax
	add	ax,DestYE
	mov	DevDest.bottom,ax

	lea	bx,DevDest
	farptr	lpDevDest,ss,bx
	mov	ax,2			; two points here
	cCall	farLPtoSP,<hDC,lpDevDest,ax>

	mov	dx,DevDest.right
	sub	dx,DevDest.left
	mov	DevDXE,dx		; (negative extent is OK)

	mov	ax,DevDest.bottom
	sub	ax,DevDest.top
	mov	DevDYE,ax		; (negative extent is OK)

; can device do this call?

	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_STRETCHDIB
	jnz	device_do_stretchdibs
	jmp	simulate_stretch	; device can't do it at all

; 
; device has StretchDIBits capabilities.  prepare the info header
; and make the call.
;

device_do_stretchdibs:
	cCall	PrepareBitmapInfo,<lpBitmapInfo,wUsage>
	mov	wColorTableSize,ax

	or	dx,dx
	jnz	make_header

;
; setting a 24-bitcount bitmap on a palette device.
; need to set the color matching works into motion.
;
	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	jz	make_header

	sub	sp,(SIZE Set24Info)
	mov	lpTranslate.sel,ss
	mov	lpTranslate.off,sp
	mov	nTranslateSize,(SIZE Set24Info)

	push	ax			; don't lose this size info

	mov	bx,[si].dchPal
	LMHtoP	bx
	mov	ax,[bx].ilphPal
	mov	hLogPal24,ax

	cCall	GlobalLock,<ax>

	mov	bx,lpTranslate.off
	mov	ss:[bx].s24Index,peForeIndex	; want the foreground index
	mov	ss:[bx].s24lpLogPal.sel,dx
	mov	ss:[bx].s24lpLogPal.off,ax
	
	xor	dx,dx			; DX=0 ==> 24-bitcount
	pop	ax			; restore size info

make_header:
	or	ax,ax
	jz	put_dib_to_device	; must be straight RGB-->RGB

	sub	sp,ax			; make room on the stack
	mov	di,sp

	or	dx,dx			; is there a color table
	jz	make_new_header		;   no.  make new header

	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	jz	handle_RGB_table

	mov	bx,1			; use current index
	xor	ax,ax			; not doing a setting to mono
	cCall	MakePhysicalIndexTable,<lpBitmapInfo,wUsage,dx,ax>
	jmps	new_info_built

;
; device does not do palettes, BUT if app is doing a palette-based 
; color table, we need to work backwards and get the RGBs back
;

handle_RGB_table:
	cmp	wUsage,DIB_RGB_COLORS
	je	make_new_header

	cCall	MakeRGBColorTable,<lpBitmapInfo,wUsage,dx>
	jmps	new_info_built

make_new_header:
	push	ds
	push	si

	xor	ax,ax

	lds	si,lpBitmapInfo
	assumes	ds,nothing

	smov	es,ss			; ES:DI --> new bitmap info

	cCall	ConvertPM11toPM20	; (preserved dx)

; need to copy the colors and convert from triple to quads

	mov	cx,dx			; number of colors in table
	add	si,(SIZE BitmapCoreHeader) ; DS:SI --> triples in original
	xor	ax,ax

copy_colors_loop2:
	movsw				; copy the color info
	movsb
	stosb				; zero reserved byte
	loop	copy_colors_loop2

	pop	si
	pop	ds
	assumes	ds,data

new_info_built:
	mov	lpMyInfo.sel,ss
	mov	lpMyInfo.off,sp

;
; header information is all set.  now it is time to do the real work.
;

put_dib_to_device:
	lea	di,LocalState
	smov	es,ss
	mov	ax,[si].hRaoClip
	stosw				;rgsHRgn
	.errnz	rgsHRgn
	mov	ax,WALKUP + WALKRIGHT + DOINTERSECTION + STARTWALK
	stosw				;rgsFlags
	.errnz	rgsFlags-rgsHRgn-2

        mov     ax,DevDest.left
        mov     bx,DevDest.right
        cmp     ax,bx
        jl      @F
        xchg    ax,bx
@@:
        mov     cx,DevDest.top
        mov     dx,DevDest.bottom
        cmp     cx,dx
        jl      @F
        xchg    cx,dx
@@:
        stosw                           ;rgsInterRect.left
        mov     ax,cx                   ;rgsInterRect.top
        stosw                           ;
        mov     ax,bx                   ;rgsInterRect.right
        stosw                           ;
        mov     ax,dx                   ;rgsInterRect.bottom
        stosw                           ;

	.errnz	rgsInterRect-rgsFlags-2
	.errnz	rgsRetRect-rgsInterRect-8

	lea	di,LocalState

DIB_to_screen_loop:
	cCall	RgnWalk,<di>
	jnz	make_DTD_call

; it is possible that the first RgnWalk call itself returned 0. This would
; mean that the entire image resion was obscured. In this case, if we return
; 0 (since 0 scans needed to be done), the caller might get confused and 
; think that this was an error. If the entire region is obscured, we will
; return DevDYE as the return value.
; -by- Amit Chatterjee. Fix for bug #9128.

	cmp	bRegionEmpty,0		;was the entire region obscured ?
	jnz	STS_totally_obscured	;yes.
	jmp	STS_done_with_it	;atleast part of it was visible

STS_totally_obscured:

	mov	ax,SrcYE		;get the entry value
	mov	NumScansDone,ax		;return value as if all was done.
	jmp	STS_done_with_it


make_DTD_call:
	push	[si].lpPDevice.sel
	push	[si].lpPDevice.off

	mov	ax,DIBB_SET
	push	ax			; this is a SET happening

	push	DevDest.left
	push	DevDest.top
	push	DevDXE
	push	DevDYE

	push	SrcX
	push	SrcY
	push	SrcXE
	push	SrcYE

	push	lpBitsBuffer.sel
	push	lpBitsBuffer.off

	push	lpMyInfo.sel
	push	lpMyInfo.off

	push	lpTranslate.sel
	push	lpTranslate.off		; translate table (for 24-bitcount)

	push	dwROP.hi
	push	dwROP.lo

	push	ds
	push	[si].pPBrush		; lp to physical brush

	lea	ax,[si].phDrwMode
	push	ds
	push	ax			; lp to draw mode

	lea	ax,LocalState.rgsRetRect
	push	ss
	push	ax			; lp to clipping rectangle

	mov	bx,[si].pLDevice	; for driver call

	cCall	[bx].OEMStretchDIB	; have device do it!
	cmp	ax,-1
	jz	simulate_stretch
	mov	NumScansDone,ax
	jmps	DIB_to_screen_loop

;
; device does not do StretchDIBits for some reason
;
; if we are essentially doing a DIBToDevice call (to surface, device can
; do the call, extents are 1-to-1 and non-negative AND dwROP=SRCCOPY),
; the make that call.
;

public simulate_stretch
simulate_stretch:
	test	[si].DCFlags,DCisMem	; is DC memory DC?
	jnz	no_oldDIBToDev		; yes.  can't do old DIBToDevice

	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_DIBTODEV
	jz	no_oldDIBToDev

	mov	ax,DevDXE
	cmp	ax,SrcXE
	jnz	no_oldDIBToDev
	cmp	ax,0
	jz	no_oldDIBToDev		; don't allow negative extents
	mov	ax,DevDYE
	cmp	ax,SrcYE
	jnz	no_oldDIBToDev
	cmp	ax,0
	jz	no_oldDIBToDev		; don't allow negative extents

	cmp	dwROP.lo,0020h
	jnz	no_oldDIBToDev		; don't allow non-SRCCOPY
	cmp	dwROP.hi,00CCh
	jnz	no_oldDIBToDev

	push	hDC
	push	DestX
	push	DestY
	push	SrcXE
	push	SrcYE
	push	SrcX
	push	SrcY

	xor	ax,ax
	push	ax
	les	bx,lpBitmapInfo

; get the right height value based on whether it is a CORE or an INFOHEADER

	mov	ax,es:[bx].bcHeight	;assume COREHEADER
	cmp	es:[bx].biSize.lo, (SIZE BITMAPCOREHEADER)
	jz      ss_push_height
	mov	ax,es:[bx].biHeight.lo	;it is an INFOHEADER
ss_push_height:
	push	ax			;push the height value
	push	lpBitsBuffer.sel
	push	lpBitsBuffer.off
	push	es
	push	bx
	push	wUsage
	cCall	SetDIBitsToDevice
	mov	NumScansDone,ax
jmpSTS_done_with_it:
	jmp	STS_done_with_it

;
; need to do full stretchblt simulation.
; 
; set the DIB into a bitmap, select it into a DC (with proper palette),
; and do a normal stretchblt.
;
;!!!! this could recover in low memory by banding the bitmap setting,
;!!!! but there is no time right now.

public no_oldDIBToDev
no_oldDIBToDev:
	cCall	CreateCompatibleDC,<hDC>
	or	ax,ax
	jz	jmpSTS_done_with_it
	mov	hTempDC,ax

	mov	ax,CBM_INIT
	cwd				; DX = 0
	farptr	dwBMINIT,dx,ax
	Arg	<hDC,lpBitmapInfo,dwBMINIT,lpBitsBuffer,lpBitmapInfo,wUsage>
	cCall	CreateDIBitmap
	or	ax,ax
	jnz	got_temp_bitmap
	jmp	outta_here_2
got_temp_bitmap:
	mov	hTempBitmap,ax

	cCall	SelectObject,<hTempDC,hTempBitmap>
	or	ax,ax
	jz	outta_here_3
	mov	hOldBitmap,ax		; hold on to this

	mov	ax,1
	cCall	GDISelectPalette,<hTempDC,[si].dchPal,ax>
	mov	hOldPal,ax

	les	bx,lpBitmapInfo
	mov	ax,es:[bx].biHeight.lo	; assume INFOHEADER

	cmp	es:[bx].biSize.lo,(SIZE BITMAPCOREHEADER)
	jnz	got_height
	mov	ax,es:[bx].bcHeight	; actually a COREHEADER
	.erre	(biHeight LT (SIZE BITMAPCOREHEADER))

got_height:
	sub	ax,SrcY
	sub	ax,SrcYE		; account for upside-down DIB coords

	Arg	<hDC,DestX,DestY,DestXE,DestYE>
	Arg	<hTempDC,SrcX,ax,SrcXE,SrcYE,dwROP>
	cCall	StretchBlt
	or	ax,ax
	jz	outta_here_4

	mov	ax,SrcYE		; number of scans dealt with
	mov	NumScansDone,ax

outta_here_4:
	mov	ax,1
	cCall	GDISelectPalette,<hTempDC,hOldPal,ax>	; restore old pal
	cCall	SelectObject,<hTempDC,hOldBitmap>	; restore old bitmap
outta_here_3:
	cCall	DeleteObject,<hTempBitmap>
outta_here_2:
	cCall	DeleteDC,<hTempDC>

STS_done_with_it:
	add	sp,wColorTableSize	; restore stack
	add	sp,nTranslateSize	; restore stack

	cmp	hLogPal24,0
	jz	DTD_all_clean

	cCall	GlobalUnlock,<hLogPal24>

DTD_all_clean:
	mov	ax,NumScansDone

StretchDIB_exit:

cEnd

sEnd	nres
end
