	title	Device Independent Bitmaps
	%out	Device Independent Bitmaps
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: dibitm.asm
;
; Set and Get Device Independent Bitmaps on devices that can deal 
; with it.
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

	ExternFP	GlobalFree
	ExternFP	GlobalLock
	ExternFP	GlobalUnLock

	ExternFP	CreateCompatibleDC
	ExternFP	DeleteDC
	ExternFP	SelectObject
	ExternFP	DeleteObject

	ExternFP	CheckMetaFile
	ExternFP	LockBitmap
	ExternFP	UnLockBitmap
	ExternFP	CreateCompatibleBitmap
	ExternFP	RgnWalk
	ExternFP	RonHatesThis
	ExternFP	ColorMatch
	externFP	farLPtoSP		; XLATE.ASM
	externFP	LPtoDP			; XLATE.ASM
        externFP        farLC2DC                ; XLATE.ASM

	ExternFP	SaveDC
	ExternFP	RestoreDC
	ExternFP	SetMapMode
	ExternFP	IntersectClipRect

	ExternFP	SimSetDIBits
	ExternFP	SimGetDIBits

extrn	__ahincr:ABS		; increment to get to next segment

sBegin	data
	ExternB		VGAPalette
	ExternW		LPalVGAPalette
sEnd

createSeg _DIBITMAP,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;----------------------------------------------------------------------------;
;	P A R A M E T E R    V A L I D A T I O N   R O U T I N E S	     ;
;----------------------------------------------------------------------------;

; DIB validation flag constants. Do not change these constants without 
; changing them in GDI.API.

DIB_RGB_COLORS		equ	0 
DIB_VALIDATE_COLOR	equ	1
DIB_VALIDATE_RW		equ	2
DIB_PTR0		equ	4
DIB_FULL_DIB		equ	8
DIB_FULL_COLOR		equ	16
DIB_RECT_DIB		equ	32
DIB_PART_DIB		equ	64

; derived DIB flag constants

DIB_PTR_CLP		equ	0
DIB_NO_COLOR		equ	0
DIB_PTR_LP		equ	DIB_VALIDATE_RW
DIB_PTR_CLP0		equ	DIB_PTR0
DIB_PTR_LP0		equ	DIB_VALIDATE_RW+DIB_PTR0
ERR_BAD_PTR		equ 	07007h
DIB_DIBTODEV		equ	DIB_PART_DIB+DIB_RECT_DIB


externFP	IsBadReadPtr		;(KERNEL)
externFP	IsBadWritePtr		;(KERNEL)
externFP	IsBadHugeReadPtr	;(KERNEL)
externFP	IsBadHugeWritePtr	;(KERNEL)
externNP	Inval_Param_DIBITMAP	;(LAYER.INC)


;----------------------------------------------------------------------------;
; ValidateDIBHeader:							     ;
;									     ;
; This routine validates the DIB header:				     ;
;									     ;
; Entry:								     ;
;	CX:AX -- pointer to DIB header (either core or info header)	     ;
;	DX:   -- wUsage parameter					     ;
;	DI:   -- Flags:							     ;
;		 BIT0 - (DIB_VALIDATE_COLOR) set if no color table validatio ;
;			to be done.	                                     ;
;		 BIT1 - (DIB_VALIDATE_RW) set if R-W validation to be done.  ;
;		 BIT2 _ (DIB_PTR0)        set if NULL pointer OK             ;
;		 BIT3 _ (DIB_FULL_DIB)    set if complete DIB (not used here);
;		 BIT4 - (DIB_FULL_COLOR)  ignore biClrUsed if set.	     ;
; Returns:								     ;
;	AX = 0 if valid header.						     ;
; 	DI:SI: will point just past the end of the buffer.		     ;
;									     ;
; Uses:									     ;
;	Free to use AX,BX,CX,DX,SI,DI and ES.				     ;
;									     ;
;----------------------------------------------------------------------------;

public FarValidateDIBHeader
FarValidateDIBHeader proc far

	call	ValidateDIBHeader	;validate the header
	ret

FarValidateDIBHeader endp
;----------------------------------------------------------------------------;
public	ValidateDIBHeader
ValidateDIBHeader proc near


; the header must atleast be the size of COREHEADER.

	mov	bx,SIZE BitmapCoreHeader
	push	cx
	push	ax			;save the pointer to header
	call	DIB_Validate_Pointer	;is it a valid pointer ?
	or	ax,ax
	pop	ax
	pop	cx			;restore pointer
	jz	VDH_cont		;base size ok
	jmp	VDH_bad_header		;invalid size

VDH_cont:

; now it is safe to load the pointer to the header and validate the actual
; size.

	mov	es,cx
	mov	bx,ax				;es:bx -> dib header
	mov	si,word ptr es:[bx].biSize	;load and keep the size
	mov	cx, SIZE RGBTriple	 	;assume  COREHEADER.
	cmp	si,SIZE BitmapCoreHeader 	;COREHEADER ?
	jz	VDH_core			;it is a core header
	mov	cx, SIZE RGBQuad	 	;assume  INFOHEADER
	cmp	si, SIZE BitmapInfoHeader	;is it an info header ?
	jnz	VDH_bad_header			;header is not right.

; we have a new header. Make sure that some of the fields that the code
; expects to be 0 are 0.
				       	
	xor	ax,ax		      	;need zeros.
	cmp	word ptr es:[bx].biHeight+2,ax
	jne	VDH_bad_header		;invalid
	cmp	word ptr es:[bx].biWidth+2,ax
	jne	VDH_bad_header		;invalid

VDH_get_bit_count:
	cmp	es:[bx].biPlanes,1
	jne	VDH_bad_header			;no.
	mov	ax,es:[bx].biBitCount		;load the bits per pel
	jmp	short VDH_check_color		;validate color

VDH_core:
	cmp	es:[bx].bcPlanes,1
	jne	VDH_bad_header			;no.
	mov	ax,es:[bx].bcBitCount		;load the bits per pel

VDH_check_color:	      

; if the bits per pel is >= NO_COLOR_TABLE, we do not have a color table in 
; the DIB.

	cmp	ax,NO_COLOR_TABLE
	jae	VDH_no_color_table

; if color table validation is not needed, we can return if the header is 
; a core header (we have validated size) or validate the size of the 
; basic header and return.

	test	di, DIB_VALIDATE_COLOR		;color validation needed ?
	jnz	VDH_validate_color		;yes.

VDH_no_color_table:

; color table validation is not needed. We are done if this is a core header.

	cmp	si, SIZE BitmapCoreHeader	;core header ?
	jz	VDH_return_OK			;is, validation done. valid.
	mov	ax,bx				;get offset 
	mov	bx,si				;get base header size
	jmp	short VDH_validate_size		;validate the total size

VDH_bad_header:

	mov	ax,1				;return from here with error
	jmp	short VDH_return		;error return


VDH_validate_color:
	cmp	dx,DIB_RGB_COLORS		;is the usage RGB values
	jz	VDH_color_entry_size_in_cx	;cx has size of each entry
	mov	cx,2				;size per entry for palettes

VDH_color_entry_size_in_cx:
	mov	dx,ax				;get the bit count in dx

; if DIB_FULL_COLOR bit is set, we will ignore the value if biClrUsed.

	test	di,DIB_FULL_COLOR		;validate complete color table ?
	jnz	VDH_get_num_colors		;yes.

; check out the biClrUsed value.

	cmp	si, SIZE BitmapInfoHeader	;is this an info header ?
	jnz	VDH_get_num_colors		;no.
	mov	ax,word ptr es:[bx].biClrUsed  	;is this specified ?
	or	ax,ax
	jnz	VDH_num_colors_got		;yes. ax has num colors

VDH_get_num_colors:
	xchg	dx,cx
	mov	ax,1
	shl	ax,cl				;number of color entries in ax
	xchg	dx,cx

VDH_num_colors_got:
	mul	cx				;cx had size of each entry
	add	ax,si				;add size of header
	xchg	ax,bx				;size in bx, offset in ax

VDH_validate_size:
	mov	cx,es				;cx:ax has ptr, bx has size

; store the pointer past the header in DI:SI 

	mov	di,cx
	mov	si,ax
	add	si,bx				;past the end. Assume no wrap
	call	DIB_Validate_Pointer		;validate pointer 
	jmp	short VDH_return		;ax has status

VDH_return_OK:
	xor	ax,ax				;valid return

VDH_return:
	ret

ValidateDIBHeader endp
;----------------------------------------------------------------------------;
; ValidateDIBSize:							     ;
;									     ;
; Validates the size of the DIB bits.					     ;
;									     ;
; Entry:								     ;
;	DI:SI -- pointer to DIB bits (either core or info header)	     ;
;	ES:BX -- pointer to DIB header (already validated)		     ;
;	DX:   -- num scans. 						     ;
;	CX:   -- Flags:							     ;
;		 BIT1 - (DIB_VALIDATE_RW) set if R-W validation to be done.  ;
;		 BIT2 _ (DIB_PTR0)        set if NULL pointer OK             ;
;		 BIT3 - (DIB_FULL_DIB) set if full DIB bit size to be        ;
;		        validated.					     ;
; Returns:								     ;
;	AX = 0 if valid header.						     ;
;									     ;
; Uses:									     ;
;	Free to use AX,BX,CX,DX,SI,DI and ES.				     ;
;									     ;
; Assumes:								     ;
;      Caller has done a PUSH SI/PUSH DI on the frame.                       ;
;----------------------------------------------------------------------------;

public FarValidateDIBSize
FarValidateDIBSize proc far

	call	ValidateDIBSize		;validate the header
	ret				;status in ax

FarValidateDIBSize endp
;----------------------------------------------------------------------------;
public ValidateDIBSize
ValidateDIBSize proc near

	push	cx				;save
	cmp	word ptr es:[bx].biSize, SIZE BitmapInfoHeader
	jz	VDB_info			;info header
	mov	cx,es:[bx].bcBitCount		;get the bit count
	mov	ax,es:[bx].bcWidth		;and width in pels
	jmp	short VDB_get_scan_size		;calculate scan size

VDB_info:
	cmp	word ptr es:[bx].biCompression+2,0
	jnz	VDB_check_size_image
	cmp	word ptr es:[bx].biCompression, BI_RGB
	jz	VDB_not_rle			;not an RLE DIB

VDB_check_size_image:
	mov	ax,word ptr es:[bx].biSizeImage
	mov	cx,ax
	or	cx,word ptr es:[bx].biSizeImage+2
	jz	VDB_unknown_size		;unknown size
	pop	cx				;restore saved cx
	mov	dx,word ptr es:[bx].biSizeImage+2
	jmp	short VDB_validate_size		;size is in dx:ax

VDB_unknown_size:
	mov	ax,1				;validate for 1byte
	cwd
	pop	cx				;restore flags
	jmp	short VDB_validate_size		

VDB_not_rle:
; calculate the size of the scan. Assume that the width is a word

	mov	cx,es:[bx].biBitCount
	mov	ax,word ptr es:[bx].biWidth

VDB_get_scan_size:

	push	dx				;save
	mul	cx				;dx:ax = num of bits
	add	ax,31
	adc	dx,0
	and	ax, NOT 31			;round up to multiple of 32
	ror	dx,3				;get ls 3 bits into upper byte
	and	dh,0e0h				;keep the ms 3 bits
	shr	ax,3				;ignore ls 3 bits
	or	ah,dh				;ax = num bytes per scan
	pop	dx

VDB_scan_width_in_ax:

	pop	cx				;restore flags
	xchg	cx,dx				;get flags into dx, scan in cx

 	push	di				;save
 	mov	di,word ptr es:[bx].bcHeight	;assume core header
	cmp	word ptr es:[bx].biSize, SIZE BitmapCoreHeader
 	jz	VDB_total_scans_in_di		;di has total height of DIB
 	mov	di,word ptr es:[bx].biHeight	;get low word of height

VDB_total_scans_in_di:
	mov	bx,di				;get total height in BX
	pop	di				;restore
	test	dx,DIB_FULL_DIB			;is full DIB to be validated ?
	jnz	VDB_num_scans_in_bx		;yes, bx has num scans.

; when we are validating partial DIBs, we want to make sure that the
; numScan parameter passed in (now in cx) is not greater than the total
; height. If it is, we will simply validate for the full DIB.

	cmp	cx,bx				;is numScan > total scans ?
	ja	VDB_num_scans_in_bx		;yes, invalid numScans. Use total scans
	mov	bx,cx				;use numScans

VDB_num_scans_in_bx:
	push	dx				;save flags
	mul	bx				;dx:ax has size
	pop	cx				;get the flags in cx

VDB_validate_size:

; dx:ax has size of the buffer.	di:si is the ptr, cx has flags.

	call	DIB_Validate_Huge_Pointer
	ret

ValidateDIBSize endp
;----------------------------------------------------------------------------;
; DIB_Validate_Pointer:							     ;
;									     ;
; Validates the size and access of a pointer.				     ;
;									     ;
; Entry:								     ;
;	CX:AX	-- pointer to be validate				     ;
;	BX:	-- size of buffer					     ;
;	DI:	-- flags:						     ;
;		 BIT1 - (DIB_VALIDATE_RW) set if R-W validation to be done.  ;
;		 BIT2 _ (DIB_PTR0)        set if NULL pointer OK             ;
;									     ;
; Uses: None								     ;	
;       returns AX = 0 if valid.					     ;
; 									     ;
;----------------------------------------------------------------------------;

public	DIB_Validate_Pointer
DIB_Validate_Pointer proc near

	test	di,DIB_PTR0		;NULL pointer allowed ?
	jz	DBP_not_null		;no.
	push	ax			;save
	or	ax,cx			;is the pointer NULL ?
	pop	ax			;restore
	jz	DBP_return_ok		;pointer is NULL and is valid

DBP_not_null:

	push	cx
	push	ax
	push	bx
	test	di, DIB_VALIDATE_RW	;read/write validation ?
	jnz	DBP_rw_validation	;yes.

; do read only validation:

	call	IsBadReadPtr
	jmp	short DBP_return

DBP_rw_validation:
	call	IsBadWritePtr
	jmp	short DBP_return

DBP_return_ok:
	xor	ax,ax			;valid pointer

DBP_return:
	ret

DIB_Validate_Pointer endp
;----------------------------------------------------------------------------;
; DIB_Validate_Huge_Pointer:  						     ;
;									     ;
; Validates the size and access of a pointer.				     ;
;									     ;
; Entry:								     ;
;	DI:SI	-- pointer to be validate				     ;
;	DX:AX	-- size of buffer					     ;
;	CX:	-- flags:						     ;
;		 BIT1 - (DIB_VALIDATE_RW) set if R-W validation to be done.  ;
;		 BIT2 _ (DIB_PTR0)        set if NULL pointer OK             ;
;									     ;
; Uses: None								     ;	
;       returns AX = 0 if valid.					     ;
; 									     ;
;----------------------------------------------------------------------------;

public	DIB_Validate_Huge_Pointer
DIB_Validate_Huge_Pointer proc near

	test	cx,DIB_PTR0		;NULL pointer allowed ?
	jz	DBPH_not_null		;no.
	push	si			;save
	or	si,di			;is the pointer NULL ?
	pop	si			;restore
	jz	DBPH_return_ok		;pointer is NULL and is valid

DBPH_not_null:

	push	di
	push	si			;ds:si is pointer to bits
	push	dx
	push	ax			;dx:ax is the dword size
	test	cx, DIB_VALIDATE_RW	;read/write validation ?
	jnz	DBPH_rw_validation	;yes.

; do read only validation:

	call	IsBadHugeReadPtr
	jmp	short DBPH_return

DBPH_rw_validation:
	call	IsBadHugeWritePtr
	jmp	short DBPH_return

DBPH_return_ok:
	xor	ax,ax			;valid pointer

DBPH_return:
	ret

DIB_Validate_Huge_Pointer endp
;-----------------------------------------------------------------------;
;	The black/white threshold is used to determine the split
;	between black and white when summing an RGB Triplet
;-----------------------------------------------------------------------;
BW_THRESHOLD	equ	((8*0FFh + 1))/2

;--------------------------Public-Routine-------------------------------;
; GetBWValue
;
; given RGB value, map it to either white or black.
;
; Entry: 	
;		BL:DH:DL = R:G:B
;
; Returns: 	
;		AX = 0 if black is proper mapping
;		AX = FF if white is better
;
; Error Returns: 
;
; Registers Destroyed:	BX
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;  Monday 10-October-1988 17:28   -by-   Ron Gery [rong]
; wrote original code
;-----------------------------------------------------------------------;

cProc	GetBWValue,<FAR,PUBLIC>
				      
cBegin	

; Graphics masters would be happiest if we mixed about 11% Blue 
; with 30% Red and 59% Green to get the Mono Brightness.  For 
; simplicity here we will approximate this as B/8 + 2R/8 + 5G/8,
; i.e. 12.5%, 25%, 62.5%

	xor	bh,bh
	xor	ax,ax
	xchg	al,dh

; now BX:AX:DX = R:G:B
; We want to produce
; 2 parts R
; 5 parts G
; 1 parts B

        add     dx,bx           ; 1 part  Red, 1 part blue
        add     dx,bx           ; 2 parts Red, 1 part clue
        add     dx,ax           ; 1 part Green
        add     ax,ax
        add     ax,ax
        add     dx,ax           ; 4 more parts Green

; Gives 8*((2/8)R + (5/8)G + (1/8)B)

	xor	ax,ax			; assume black
	cmp	dx,BW_THRESHOLD
	adc	ax,-1			; AX = FF if white, 0 if black
cEnd


;--------------------------Public-Routine-------------------------------;
; ConvertPM11toPM20
;
; converts PM1.1 version bitmap header (BitmapCoreHeader) into
; a PM2.0 version header (BitmapInfoHeader).
;
; Entry: 	
;		ES:DI --> where 2.0 version header will reside
;		DS:SI --> where 1.1 version header exists
;
; Returns: 	
;		ES:DI --> end of 2.0 version header
;
; Error Returns: 
;
; Registers Destroyed: AX,CX
;
; Registers Preserved: DS,SI,DX
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	ConvertPM11toPM20,<NEAR,PUBLIC>
cBegin	
	mov	ax,SIZE BitmapInfoHeader
	stosw
	xor	ax,ax
	stosw
	.errnz	biSize

	mov	ax,[si].bcWidth
	stosw
	xor	ax,ax
	stosw
	.errnz	biWidth-biSize-4

	mov	ax,[si].bcHeight
	stosw
	xor	ax,ax
	stosw
	.errnz	biHeight-biWidth-4

	mov	ax,[si].bcPlanes
	stosw
	.errnz	biPlanes-biHeight-4
	mov	ax,[si].bcBitCount
	stosw
	.errnz	biBitCount-biPlanes-2
	.errnz	(SIZE BitmapCoreHeader)-bcBitCount-2

	mov	cx,((SIZE BitmapInfoHeader)-biCompression)/2
	.errnz	biCompression-biBitCount-2
	xor	ax,ax
	rep	stosw			; fill in rest with 0's
cEnd

ifdef   DEBUG
;--------------------------Public-Routine-------------------------------;
; GetDIBSize
;
; Calculate a minimum size of partial or entire DIB
;
;
; Entry: 	
;               lpInfo --> a valid BitmapInfoHeader structure
;               nStart --  The first scan
;               nNumScans -- The number of scans requested
;
; Returns: 	
;		DX:AX = size in bytes for DIB
;
; Error Returns: 
;               None
;
; Registers Destroyed:
;               flags
;
; Registers Preserved:
;               BX,CX,DS,ES,SI,DI
;
; History:
;   Mon 13-May-1991 15:16:54    -by-    Viroon  Touranachun [viroont]
; Created.
;-----------------------------------------------------------------------;

cProc	GetDIBSize,<NEAR,PUBLIC>,<bx,cx,es>
        parmD   lpInfo
        parmW   nStart
        parmW   nNumScans

cBegin
	xor	ax,ax			; assume NULL
        cwd
        les     bx,lpInfo

; Check for the compression scheme.

GDS_check_compression:
        cmp     ax,es:[bx].biCompression.lo
        jz      GDS_normal_DIB

; It's an RLE bitmap, we only know the size of the entire bitmap.

GDS_RLE:
        cmp     ax,nStart               ; an entire bitmap starts from 0th scan
        jne     GDS_exit
        mov     cx,es:[bx].biHeight.lo  ; and cover full height
        cmp     cx,nNumScans
        jne     GDS_exit
        mov     ax,es:[bx].biSizeImage.lo; then we know its size
        mov     dx,es:[bx].biSizeImage.hi
        jmp     GDS_exit

; It's a normal DIB, calculate its size

GDS_normal_DIB:
        mov     ax,es:[bx].biWidth.lo
        mov     cx,es:[bx].biBitCount
        mul     cx
        add     ax,31                   ; make a DWORD alignment
        adc     dx,0
        shr     dx,1
        rcr     ax,1
        shr     dx,1
        rcr     ax,1
        shr     dx,1
        rcr     ax,1
        and     al,0FCh                 ; AX = Byte count per scan

; Consider the number of scans requested

        mov     cx,es:[bx].biHeight.lo
        mov     dx,nStart
        add     dx,nNumScans
        cmp     cx,dx
        jae     @F
        mov     dx,cx                   ; truncate to the height
@@:
        sub     dx,nStart               ; DX = Number of scans we can give
        mul     dx                      ; DX:AX = requested DIB size

GDS_exit:

cEnd

endif;  DEBUG

;--------------------------Public-Routine-------------------------------;
; GetIndexFromRGB
;
; extract a color table of logical palette indices from an RGB table
; used for GetDIBits.
;
; Entry: 	
;		SI --> DC
;		ES:DI --> bitmap's Info block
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
;-----------------------------------------------------------------------;

cProc	GetIndexFromRGB,<NEAR,PUBLIC>
	
	LocalW	hLogPal
	LocalD	lpLogPal
	LocalW	NumColors

cBegin	
	mov	bx,[si].dchPal
	LMHtoP	bx
	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	push	es
	cCall	GlobalLock,<hLogPal>
	pop	es

	mov	lpLogPal.sel,dx
	mov	lpLogPal.off,ax

	mov	cx,es:[di].biClrUsed.lo
	or	cx,cx			; non-default number of color?
	jnz	get_indices		;   yes.

	mov	ax,1
	mov	cx,es:[di].biBitCount
	shl	ax,cl
	mov	cx,ax			; default number of colors
	
get_indices:
	mov	NumColors,cx
	add	di,es:[di].bcSize.lo	; ES:DI --> color table

	push	ds			; remember data segement

	smov	ds,es
	assumes	ds,nothing
	mov	si,di			; DS:SI --> RGB color table

index_from_rgb_loop:
	lodsw
	mov	dx,ax			; DL = blue
	lodsw
	mov	ah,dh			; AH = green, AL = red

	farptr	dwRGB,dx,ax
	push	cx
	cCall	RonHatesThis,<dwRGB,lpLogPal>
	pop	cx

	stosw
	loop	index_from_rgb_loop

	pop	ds			; restore data segment
	assumes	ds,data

	cCall	GlobalUnLock,<hLogPal>
cEnd

;--------------------------Public-Routine-------------------------------;
; MakePhysicalIndexTable
;
; Construct an index table for a palette device out of either an RGB
; table or a logical palette index table.
;
; Entry: 	
;		BX = 0 if foreground index is to be used
;		   = 1 if current index is to be used
;		SI --> DC
;		SS:DI --> location for new info block with index table
;
; Returns: 	
;
; Error Returns: 
;
; Registers Destroyed:	ES,DI
;
; Registers Preserved:	SI,DS (far call)
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	MakePhysicalIndexTable,<FAR,PUBLIC>,<si,ds>
	
	ParmD	lpBitmapInfo
	ParmW	wUsage
	ParmW	NumColors
	ParmW	bMonoSetting		; 1 --> setting to mono bitmap

	LocalW	hLogPal
	LocalW	StartOfPalette
	LocalW	diffRGBSize
	LocalW	nNumLogEntries

cBegin	

; a bit of sleaze.  if we want to get the foreground index (forecur=0),
; we mark the start of the palette properly.  if we want to get the
; current index, we mark the start of the palette off by a word, allowing
; all calculations to really point at the current index.
;

	mov	StartOfPalette,phColors		; assume foreground
	or	bx,bx
	jz	do_the_stuff

	inc	StartOfPalette
	inc	StartOfPalette
	.errnz	peForeIndex			; important for below, too
	.errnz	peCurIndex-peForeIndex-2

do_the_stuff:
	mov	bx,[si].dchPal

	LMHtoP	bx
	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	lds	si,lpBitmapInfo
	assumes	ds,nothing

; fill in header

	smov	es,ss			; ES:DI --> palette-ized BitmapInfo

; diffRGBSize is another hack.  it is designed to compensate for the
; fact that PM1.1 color tables are triple and  PM2.0 tables are DWORDS.
; we will read a triple and then add this value to SI: for PM1.1 we
; will add 0, for PM2.0 we will add 1

	mov	diffRGBSize,1		; assume this is new style header
	.errnz	((SIZE RGBQuad)-(SIZE RGBTriple)-1)

	cmp	[si].biSize.lo,SIZE BitmapCoreHeader ; PM1.1 version header?
	je	old_to_new_copy

	mov	cx,[si].biSize.lo
	shr	cx,1			; get word count
	rep	movsw			; copy over the header
	jmps	header_ready

; we have a bitmap with a BitmapCoreHeader only.  we need to fill in
; the rest of the stuff

old_to_new_copy:
	cCall	ConvertPM11toPM20

	dec	diffRGBSize		; it's PM1.1 (diff is 0)
	add	si,(SIZE BitmapCoreHeader)	; DS:SI --> color table

;
; fill in the color index table
;
; DS:SI --> original color table
; ES:DI --> new color table
;

header_ready:
	cCall	GlobalLock,<hLogPal>	; lock logical palette
	mov	es,dx
	mov	bx,ax			; ES:BX --> logical palette

	mov	ax,es:[bx].phNumEntries
	mov	nNumLogEntries,ax	; number of entries in log palette

	mov	cx,NumColors

get_palette_index_loop:
	lodsw

	cmp	wUsage,DIB_PAL_COLORS	; logical indices in table?
	jne	match_for_index		;   no.  color match

	cmp	ax,nNumLogEntries	; legitimate index?
	jb	logical_index_found	;   yes.  use it
	xor	ax,ax			;   no.  cast down to index 0
	jmps	logical_index_found

match_for_index:
	mov	dx,ax			; DL = blue
	lodsb				; AH = green, AL = red
; diffRGBSize is used to adjust for the fact that we could be reading
; either a triple OR a quad at this point.
	add	si,diffRGBSize		; adjust for either triple or quad

	cmp	bMonoSetting,0
	jne	mono_from_rgb_map

	farptr	dwRGB,dx,ax
	xor	bx,bx
	farptr	lpLogPal,es,bx

	push	cx
	cCall	RonHatesThis,<dwRGB,lpLogPal>
	pop	cx

logical_index_found:
	mov	dx,SIZE PaletteEntry
	mul	dx			; --> matched log pal entry 
	mov	bx,ax			; ES:BX+phColors --> log pal entry

	cmp	bMonoSetting,0
	je	extract_normal_index

	add	bx,phColors		; line up to pal entry
	mov	dx,word ptr es:[bx].peColor.pcRed
	mov	al,es:[bx].peColor.pcBlue
	xchg	bl,al			; get right RGB ordering

mono_from_rgb_map:
	mov	bx,ax			; (can't pass parm in AX)
	cCall	GetBWValue
	jmps	set_physical_index

extract_normal_index:
	add	bx,StartOfPalette	; line up to proper index
	mov	ax,es:[bx]		; !!! see sleaze comment above
	.errnz	peForeIndex

set_physical_index:
	mov	ss:[di],ax
	inc	di
	inc	di

	loop	get_palette_index_loop

	cCall	GlobalUnlock,<hLogPal>
cEnd

;--------------------------Public-Routine-------------------------------;
; MakeRGBColorTable
;
; Construct an RGB table from a logical palette index table.
;
; Entry: 	
;		SI --> DC
;		SS:DI --> location for new info block with index table
;
; Returns: 	
;
; Error Returns: 
;
; Registers Destroyed:	ES,DI
;
; Registers Preserved:	SI,DS (far call)
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	MakeRGBColorTable,<FAR,PUBLIC>,<si,DS>
	
	ParmD	lpBitmapInfo
	ParmW	wUsage
	ParmW	NumColors

	LocalW	hLogPal
	LocalW	trackdataseg
	LocalW	nNumLogEntries		; num entries in logical palette

cBegin	
	mov	bx,[si].dchPal
	LMHtoP	bx
	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	mov	trackdataseg,ds

	lds	si,lpBitmapInfo
	assumes	ds,nothing

	smov	es,ss			; ES:DI --> new bitmap location

; fill in header

	cmp	[si].biSize.lo,SIZE BitmapCoreHeader ; PM1.1 version header?
	je	old_to_new

	mov	cx,[si].biSize.lo
	shr	cx,1			; get word count
	rep	movsw			; copy over the header
	jmps	RGBheader_ready

; we have a bitmap with a BitmapCoreHeader only.  we need to fill in
; the rest of the stuff

old_to_new:
	cCall	ConvertPM11toPM20

	add	si,(SIZE BitmapCoreHeader)	; DS:SI --> color table

;
; fill in the color index table
;

RGBheader_ready:
	cCall	GlobalLock,<hLogPal>	; lock logical palette
	mov	es,dx
	mov	bx,ax			; ES:BX --> logical palette

	mov	ax,es:[bx].phNumEntries
	mov	nNumLogEntries,ax
	mov	cx,NumColors

get_logical_RGB_loop:
	lodsw

	cmp	ax,nNumLogEntries	; legal index?
	jb	legit_pal_index 	;   yes.  use it
	xor	ax,ax			;   no.  use 0

legit_pal_index:
	mov	dx,SIZE PaletteEntry
	mul	dx			; --> matched log pal entry 
	add	ax,(SIZE PaletteHeader)-1
	mov	bx,ax			; ES:BX --> log pal entry

	test	es:[bx].peColor.pcFlags,PC_EXPLICIT
	jz	non_explicit_colors

	mov	bx,word ptr es:[bx].peColor.pcRed	; explicit index
	and	bx,0Fh			; we only pretend palette to 16
	shl	bx,1
	shl	bx,1			; index into DWORD array

	push	ds
	mov	ds,trackdataseg
	assumes	ds,data

; get "explicit" colors from the default palette 

	mov	ax,word ptr VGAPalette[bx].lo
	mov	ss:[di][2],al
	mov	ss:[di][1],ah
	mov	ax,word ptr VGAPalette[bx].hi
	mov	ss:[di][0],al

	pop	ds
	assumes	ds,nothing
	jmps	get_next_rgb

non_explicit_colors:
	mov	al,es:[bx].peColor.pcRed
	mov	ss:[di][2],al

	mov	al,es:[bx].peColor.pcGreen
	mov	ss:[di][1],al

	mov	al,es:[bx].peColor.pcBlue
	mov	ss:[di][0],al

get_next_rgb:
	xor	al,al
	mov	ss:[di][3],al		; zero out the reserved byte

	add	di,(SIZE RGBQuad)

	loop	get_logical_RGB_loop

	cCall	GlobalUnlock,<hLogPal>
cEnd



;--------------------------Public-Routine-------------------------------;
; PrepareBitmapInfo
;
; do we need to make a temp copy of the BitmapInfo?  if so, how big
; do we need to make it?
;
; Entry: 	
;		SI --> DC
;
; Returns: 
;		AX = # bytes used off of stack
;		DX = # colors in table
;		ES:DI --> BitmapInfo (side effect)
;
; Error Returns: 
;
; Registers Destroyed:
;
; Registers Preserved: SI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	PrepareBitmapInfo,<NEAR,PUBLIC>,<si>

	ParmD	lpBitmapInfo
	ParmW	wUsage
	
	LocalW	StackUsed
	LocalW	NumColors
				      
cBegin	
	xor	ax,ax
	mov	StackUsed,ax		; assume nothing done on stack
	mov	NumColors,ax		; assume no color table

	les	di,lpBitmapInfo

; find out the default number of colors

	cmp	es:[di].biSize.lo,(SIZE BitmapCoreHeader)
	jne	not_pm11_colors

	mov	cx,es:[di].bcBitCount
	jmps	standard_colors

not_pm11_colors:
	mov	cx,es:[di].biBitCount	; calculate size of default table
	mov	ax,es:[di].biClrUsed.lo

; CX = bitcount
; AX = color table size
standard_colors:
	cmp	cx,NO_COLOR_TABLE
	jge	nothing_to_prepare	; 24-bitcount don't deal w/ colors

	or	ax,ax			; unique table size?
	jnz	num_colors_calced	;   yes.  ax = num colors

	inc	ax
	shl	ax,cl			; default number of colors

num_colors_calced:
	mov	NumColors,ax
	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	jz	RGB_type_call

	mov	cx,1			; size of index = 2 bytes
	jmps	fini

RGB_type_call:
	cmp	wUsage,DIB_RGB_COLORS
	je	nothing_to_prepare

	mov	cx,2			; size of color = 4 bytes
	.errnz	(SIZE RGBQuad)-4
	jmps	fini


; either 24-bitcount bitmap or RGB-->RGB

nothing_to_prepare:
	cmp	es:[di].biSize.lo,(SIZE BitmapInfoHeader)
	je	size_calculated

	mov	cx,2			; size of color = 4 bytes
	.errnz	(SIZE RGBQuad)-4

fini:
	mov	ax,NumColors
	shl	ax,cl			; size of color table in bytes
	add	ax,SIZE BitmapInfoHeader

	mov	StackUsed,ax		; size of stack chunk

size_calculated:
	mov	ax,StackUsed
	mov	dx,NumColors
cEnd

;--------------------------Public-Routine-------------------------------;
; SetDIBits
;
; Entry: 
;
; Returns: 	
;		AX = number of scans copied
;
; Error Returns: 
;		AX = 0 if something went wrong
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: 
;
; History:
;  Monday 10-October-1988 17:28   -by-   Ron Gery [rong]
; wrote original code
;-----------------------------------------------------------------------;

cProc	ISetDIBits,<FAR,PUBLIC>
	
;	ParmW	hDC
;	ParmW	hBitm
;	ParmW	nStartScan
;	ParmW	nNumScans
;	ParmD	lpBitsBuffer
;	ParmD	lpBitmapInfo
;	ParmW	wUsage

;	LocalD	lpPhysDev
;	LocalW	hTempDC
;	LocalW	hBitsDC
;	LocalW	hTempBitmap
;	LocalW	ScanWidth
;	LocalW	GetOrSet
;	LocalW	NumScansHandled
;	LocalW	nIndexTableSize
;	LocalW	nGetTranslateSize
;	LocalD	lpTempBitmapInfo
;	LocalD	lpGetTranslate
;	LocalW	hLogPal24
				      
cBegin nogen
	mov	cl,DIBB_SET			; indicate SET bitmap bits
	jmpnext
	errn$	IGetDIBits
cEnd nogen

;--------------------------Public-Routine-------------------------------;
; GetDIBits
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
;  Monday 10-October-1988 17:28   -by-   Ron Gery [rong]
; wrote original code
;-----------------------------------------------------------------------;

cProc	IGetDIBits,<FAR,PUBLIC>
	
;	ParmW	hDC
;	ParmW	hBitm
;	ParmW	nStartScan
;	ParmW	nNumScans
;	ParmD	lpBitsBuffer
;	ParmD	lpBitmapInfo
;	ParmW	wUsage

;	LocalD	lpPhysDev
;	LocalW	hTempDC
;	LocalW	hBitsDC
;	LocalW	hTempBitmap
;	LocalW	ScanWidth
;	LocalW	GetOrSet
;	LocalW	NumScansHandled
;	LocalW	nIndexTableSize
;	LocalW	nGetTranslateSize
;	LocalD	lpTempBitmapInfo
;	LocalD	lpGetTranslate
;	LocalW	hLogPal24

cBegin nogen
	mov	cl,DIBB_GET		; indicate GET bitmap bits
	jmpnext stop
	errn$	DIBitmapBits
cEnd nogen

;--------------------------Public-Routine-------------------------------;
; DIBitmapBits
;
; Entry: 	
;
; Returns: 	
;
; Error Returns: 
;		AX = 0 if something went wrong
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: 
;
; History:
;  Monday 10-October-1988 17:28   -by-   Ron Gery [rong]
; wrote original code
;  Friday 2-December-1988 15:42   -by-   Ron Gery [rong]
; added palette support
;-----------------------------------------------------------------------;

cProc	DIBitmapBits,<FAR,PUBLIC,LOADDS>,<si,di>
	
	ParmW	hDC
	ParmW	hBitm
	ParmW	nStartScan
	ParmW	nNumScans
	ParmD	lpBitsBuffer
	ParmD	lpBitmapInfo
	ParmW	wUsage

	LocalD	lpPhysDev
	LocalW	hTempDC
	LocalW	hBitsDC
	LocalW	hTempBitmap
	LocalW	ScanWidth
	LocalW	GetOrSet
	LocalW	NumScansHandled
	LocalW	nIndexTableSize
	LocalW	nGetTranslateSize
	LocalD	lpTempBitmapInfo
	LocalD	lpGetTranslate
	LocalW	hLogPal24

cBegin
	xor	ch,ch
	mov	GetOrSet,cx

	xor	ax,ax
	mov	nIndexTableSize,ax	; assume no need for temp space
	mov	nGetTranslateSize,ax	; assume no need for temp space
	mov	NumScansHandled,ax	; assume nothing happened
	mov	hLogPal24,ax		; assume no need for logpal

	mov	lpGetTranslate.sel,ax	; assume no GET translation
	mov	lpGetTranslate.off,ax

        Valid?  hBitm,DIBB_exit,OBJ_BITMAP
	mov	si,hDC
        Valid?  si,DIBB_exit,OBJ_DC,OBJ_METAFILE
	VNotifyPtr? bx,si

	LMHtoP	si

; save a copy of the lpPDevice. We will need it while  making the call to
; the device.  Make sure that we have an actual Pdevice and not another 
; bitmap!
;
; -amitc- 9/26/91.

        les     bx,[si].lpPDevice
        mov     ax,es                   ; skip walk if pointer is NULL
        or      ax,ax
        jz      found_bm_PDevice
walk_bm_PDevice_chain:
        cmp     word ptr es:[bx],0
        jne     found_bm_PDevice
        cmp     es:[bx].bmlpPDevice.hi,0
        je      found_bm_PDevice
        les     bx,es:[bx].bmlpPDevice
        jmps    walk_bm_pdevice_chain
found_bm_PDevice:
	mov	lpPhysDev.off,bx
	mov	lpPhysDev.sel,es

	les	bx,lpBitmapInfo

	cmp	GetOrSet,DIBB_SET
	jne	do_header_for_get
	jmp	do_header_for_set

;
; we are doing a GET.
;
; time to fill in the color table.
;

do_header_for_get:
	les	di,lpBitmapInfo
	cmp	es:[di].biSize.lo,(SIZE BitmapInfoHeader)
	jne	need_to_change_header

	mov	ax,lpBitmapInfo.sel	
	mov	lpTempBitmapInfo.sel,ax
	mov	ax,lpBitmapInfo.off	
	mov	lpTempBitmapInfo.off,ax
	jmp	get_no_header_change

need_to_change_header:
	xor	ax,ax
	mov	cx,es:[di].bcBitCount
	cmp	cx,NO_COLOR_TABLE
	jge	figure_total_size

	inc	ax
	shl	ax,cl			; the default table size

	shl	ax,1
	shl	ax,1			; # bytes in color table
	.errnz	(SIZE RGBQUAD)-4

figure_total_size:
	add	ax,(SIZE BitmapInfoHeader)
	mov	nIndexTableSize,ax
	sub	sp,ax			; make room on the stack
	mov	lpTempBitmapInfo.sel,ss
	mov	lpTempBitmapInfo.off,sp

	push	ds
	push	si

	lds	si,lpBitmapInfo
	assumes	ds,nothing
	les	di,lpTempBitmapInfo

	cCall	ConvertPM11toPM20

	pop	si
	pop	ds

get_no_header_change:

	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; palette device?
	jz	jmpheader_mush_over	;  no. call down for the GET

; we are going to have a translate table for the getting.  make
; room for it, and fill it up with meaningful data.

	les	di,lpTempBitmapInfo
	mov	ax,1
	cmp	es:[di].biBitCount,NO_COLOR_TABLE
	jl	make_translate_table

	mov	ax,4

make_translate_table:
	mul	[bx].dpNumPalReg	; number of entries in device palette

	mov	nGetTranslateSize,ax	; remember this space for later
	sub	sp,ax			; make room on the stack
	mov	lpGetTranslate.sel,ss
	mov	lpGetTranslate.off,sp

	cCall	PrepareForPaletteGet,<lpTempBitmapInfo,lpGetTranslate,wUsage,hBitm>

jmpheader_mush_over:
	jmp	header_mush_over

;
; doing a SET
;
; need to convert the header for the device at hand.
;

do_header_for_set:
	cCall	PrepareBitmapInfo,<lpBitmapInfo,wUsage>
	mov	nIndexTableSize,ax

	or	dx,dx
	jnz	set_process_header

;
; setting a 24-bitcount bitmap on a palette device.
; need to set the color matching works into motion.
;
	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	jz	set_process_header

	sub	sp,(SIZE Set24Info)
	mov	lpGetTranslate.sel,ss
	mov	lpGetTranslate.off,sp
	mov	nGetTranslateSize,(SIZE Set24Info)

	push	ax			; don't lose this size info

	mov	bx,[si].dchPal
	LMHtoP	bx
	mov	ax,[bx].ilphPal
	mov	hLogPal24,ax

	cCall	GlobalLock,<ax>

	mov	bx,lpGetTranslate.off
	mov	ss:[bx].s24Index,peForeIndex	; want the foreground index
	mov	ss:[bx].s24lpLogPal.sel,dx
	mov	ss:[bx].s24lpLogPal.off,ax
	
	xor	dx,dx			; DX=0 ==> 24-bitcount
	pop	ax			; restore size info

;
; continue with normal header processing.
;

set_process_header:
	or	ax,ax
	jz	no_header_change	; must be straight RGB-->RGB

	sub	sp,ax			; make room on the stack
	mov	lpTempBitmapInfo.sel,ss
	mov	lpTempBitmapInfo.off,sp
	mov	di,sp


	or	dx,dx			; is there a color table
	jz	core_to_full_header	;   no.  make new header

	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	jz	no_palette_conversion


	push	dx			; save num colors in DIB

	cCall	LockBitmap,<hBitm>
	mov	es,dx
	mov	bx,ax			; AX = 0;  assume not mono setting

	cmp	word ptr es:[bx].bmPlanes,0101h
        errnz   bmBitsPixel-bmPlanes-1
	jne	not_mono_setting

	inc	ax			; setting to a monochrome bitmap

not_mono_setting:
	pop	dx			; restore num colors in DIB
	xor	bx,bx			; use foreground index
	cCall	MakePhysicalIndexTable,<lpBitmapInfo,wUsage,dx,ax>

	cCall	UnlockBitmap,<hBitm>

	jmps	header_mush_over

;
; device does not do palettes, BUT if app is doing a palette-based 
; color table, we need to work backwards and get the RGBs back
;

no_palette_conversion:
	or	dx,dx			; is there a color table
	jz	core_to_full_header	;   no.  make new header

	cmp	wUsage,DIB_RGB_COLORS
	je	core_to_full_header

	cCall	MakeRGBColorTable,<lpBitmapInfo,wUsage,dx>
	jmps	header_mush_over

no_header_change:
	mov	ax,lpBitmapInfo.sel	
	mov	lpTempBitmapInfo.sel,ax
	mov	ax,lpBitmapInfo.off	
	mov	lpTempBitmapInfo.off,ax
	jmps	header_mush_over

core_to_full_header:
	push	ds
	push	si

	lds	si,lpBitmapInfo
	assumes	ds,nothing
	les	di,lpTempBitmapInfo

	cCall	ConvertPM11toPM20

; need to copy the colors and convert from triple to quads

	mov	cx,dx			; number of colors in table
	jcxz	done_oldnew_color_copy	; no colors to copy
	add	si,(SIZE BitmapCoreHeader) ; DS:SI --> triples in original
	xor	ax,ax

copy_colors_loop:
	movsw				; copy the color info
	movsb
	stosb				; zero reserved byte
	loop	copy_colors_loop

done_oldnew_color_copy:
	pop	si
	pop	ds
	assumes	ds,data

;
; ready for call to device!
;
; if device cannot do it, simulate!
;

header_mush_over:
	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_DI_BITMAP	; device capable?
	jz	do_our_own_mono_conversion	;   no.  simulate

; device will do it 

make_DIB_call:

; At the point of calling the device, we will patch the 'bmlpPDeviec' field
; of the bitmap with the lpPDevice value in the DC which we have already saved
; in lpPhysDev.
;
; -amitc- 9/26/91.

	cCall	LockBitmap,<hBitm>

; patch up bmlpPDevice in the BITMAP structure. To do this swap the value
; in bmlpPDevice with lpPhysDev so that we can restore the value later.

	mov	es,dx
	mov	bx,ax			;es:bx has the pointer to BITMAP
	mov	cx,lpPhysDev.off
	xchg	word ptr es:[bx].bmlpPDevice,cx
	mov	lpPhysDev.off,cx		;save old value
	mov	cx,lpPhysDev.sel
	xchg	word ptr es:[bx].bmlpPDevice.sel,cx
	mov	lpPhysDev.sel,cx		;save old value
	push	es
	push	bx			;retain the pointer to BITMAP struc
	
	lea	cx,[si].phDrwMode
	farptr	lpDrawMode,ds,cx

	farptr	lpDevice,dx,ax
	mov	bx,[si].pLDevice
	Arg	<lpDevice,GetOrSet,nStartScan,nNumScans,lpBitsBuffer>
	Arg	<lpTempBitmapInfo,lpDrawMode,lpGetTranslate>
	cCall	[bx].OEMDIBBits

; now restore the bmlpPDevice pointer. The pointer to the bitmap structure
; was saved on the stack.

	pop	bx
	pop	es		    

; swap the bmlpPDevice value in the structure with the value in lpPhysDev

	mov	cx,lpPhysDev.off
	xchg	word ptr es:[bx].bmlpPDevice,cx
	mov	lpPhysDev.off,cx	     
	mov	cx,lpPhysDev.sel
	xchg	word ptr es:[bx].bmlpPDevice.sel,cx
	mov	lpPhysDev.sel,cx	     

	push	ax			; remember return
	cCall	UnLockBitmap,<hBitm>
	pop	ax

	cmp	ax,-1			; does d   evice need help?
	jz	do_our_own_mono_conversion

	mov	NumScansHandled,ax	; return value
	jmp	finished_with_getset

; the device does not know how to deal with DIBs.  so we need to do 
; some conversion instead.  
;
; for a Set, we attach the given bitmap to a DC and use that as the
; destination for the final blt that gets done within the simulations.

public do_our_own_mono_conversion
do_our_own_mono_conversion:
	cmp	GetOrSet,DIBB_SET
	jne	sim_get_stuff

	cCall	CreateCompatibleDC,<hDC>
	mov	hTempDC,ax
	or	ax,ax
	jnz	good_dc
	jmp	DIBB_exit		; total fail here...

good_dc:
	cCall	SelectObject,<hTempDC,hBitm>
        or      ax,ax
        jz      exit_sim_dibits

	push	ax			; remember original bitmap

	les	bx,lpTempBitmapInfo
	xor	ax,ax

	mov	cx,es:[bx].biHeight.lo
	sub	cx,nStartScan
	sub	cx,nNumScans		; flipped Y adjustment of DestY

	Arg	<hTempDC,ax,cx,es:[bx].biWidth.lo,nNumScans>
	Arg	<ax,ax,nStartScan,nNumScans,lpBitsBuffer,lpTempBitmapInfo>
	cCall	SimSetDIBits
	mov	NumScansHandled,ax

	pop	ax			; original default bitmap
	cCall	SelectObject,<hTempDC,ax>

exit_sim_dibits:
	cCall	DeleteDC,<hTempDC>
	jmp	DIBB_exit

sim_get_stuff:
	Arg	<hDC,hBitm,nStartScan,nNumScans,lpBitsBuffer,lpTempBitmapInfo>
	cCall	SimGetDIBits
	mov	NumScansHandled,ax
	jmps	muck_with_get_return

; 
; work is done.  if doing a GET, we need to re-align all of the headers.
;

finished_with_getset:
	cmp	GetOrSet,DIBB_GET	; doing a GET?
	je	muck_with_get_return	;   yup. mess around before leaving
	jmp	done_with_processing	;   no. we are done.

; if we are doing a GET, we might need to do some more conversion work
; on the color table to get it into the proper format

muck_with_get_return:
	les	di,lpTempBitmapInfo
	mov	cx,es:[di].biBitCount
	cmp	cx,NO_COLOR_TABLE
	jge	jmpfaraway		; no color table to convert either way

	mov	si,hDC
	LMHtoP	si

	cmp	wUsage,DIB_RGB_COLORS
	jne	get_pal_indices

; we have RGBs.  if the asked-for info is old style triples, we
; need to make them out of quads.

all_in_RGB_already:
	les	bx,lpBitmapInfo
	cmp	es:[bx].biSize.lo,(SIZE BitmapCoreHeader)
	jne	done_with_color_get

	push	ds
	lds	si,lpTempBitmapInfo
	assumes	ds,nothing
	mov	di,bx				; ES:DI --> bitmapcoreinfo

	mov	ax,1
	mov	cx,[si].biBitCount
	shl	ax,cl
	mov	cx,ax

	add	di,(SIZE BitmapCoreHeader)	; ES:DI --> color table
	add	si,(SIZE BitmapInfoHeader)	; DS:SI --> color table

quad_to_triple_loop:
	movsw
	movsb
	inc	si			; skip over reserved byte
	loop	quad_to_triple_loop

	pop	ds
	assumes	ds,data
jmpfaraway:
	jmp	DIBB_exit

; we want logical palette indices.  there is work to be done.
; SI = pDC
; ES:DI --> BitmapInfo
;
; if palette device and we are getting 8bitcount, we are already done

get_pal_indices:
	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_PALETTE	; device capable?
	jz	really_get_indices
	cmp	es:[di].biBitcount,8
	je	done_with_color_get

really_get_indices:
	cCall	GetIndexFromRGB

done_with_color_get:
	mov	cx,nIndexTableSize
	jcxz	done_with_processing	; no temp header.  we are done

; need to copy all of the gotten info back to app's space

	push	ds

	lds	si,lpTempBitmapInfo
	assumes	ds,nothing
	les	di,lpBitmapInfo

	cmp	es:[di].biSize.lo,(SIZE BitmapCoreHeader)
	jz	no_size_info_to_copy

	mov	ax,[si].biSizeImage.lo
	mov	es:[di].biSizeImage.lo,ax
	mov	ax,[si].biSizeImage.hi
	mov	es:[di].biSizeImage.hi,ax

no_size_info_to_copy:
	mov	ax,[si].biSize.lo	; size of full header
	add	si,ax			; skip over header
	add	di,es:[di].biSize.lo	; skip over header
	sub	cx,ax			; CX = bytes in color table

	shr	cx,1
	rep	movsw

	pop	ds
	assumes	ds,data

done_with_processing:

DIBB_exit:
	cmp	hLogPal24,0
	je	no_logpal_clean

	cCall	GlobalUnlock,<hLogPal24>	; don't leave this locked

no_logpal_clean:
	add	sp,nGetTranslateSize	; restore stack (or leave same)
	add	sp,nIndexTableSize	; restore stack (or leave same)

	mov	ax,NumScansHandled
cEnd

;--------------------------Public-Routine-------------------------------;
; CreateDIBitmap
;
; Entry: 	
;
; Returns: 	
;		AX = handle of new bitmap
;
; Error Returns: 
;		AX = 0
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: 
;
; History:
;  Wednesday 26-October-1988 10:30   -by-   Ron Gery [rong]
; wrote it
;-----------------------------------------------------------------------;

cProc	ICreateDIBitmap,<FAR,PUBLIC,LOADDS>
	
	ParmW	hDC
	ParmD	lpInfoHeader
	ParmD	dwUsage
	ParmD	lpInitBits
	ParmD	lpInitInfo
	ParmW	wUsage

	LocalW	hNewBitmap
	LocalW	nNumScans

cBegin	
        Valid?  hDC,CreateDIB_exit,OBJ_DC,OBJ_METAFILE
	VNotifyPtr? bx,hDC

;	mov	bx,[bx].pPDeviceBlock
;	test	[bx].dpRaster,RC_DI_BITMAP	; device capable?
;	jz	create_bitmap_old_way
        errn$   create_bitmap_old_way

; 
; device has some DIB capabilties.  can it create our bitmap?
;


; 
; either the device does not have any DIB capabilities or it does not
; have enough memory for the bitmap.  either way, we create the bitmap
; the old-fashioned way!
;

create_bitmap_old_way:
	les	bx,lpInfoHeader

	cmp	es:[bx].biSize.lo,(SIZE BitmapCoreHeader)
	jne	new_style_head

	mov	ax,es:[bx].bcWidth
	mov	cx,es:[bx].bcHeight
	jmps	create_the_bitmap

new_style_head:
	mov	ax,es:[bx].biWidth.lo
	mov	cx,es:[bx].biHeight.lo

create_the_bitmap:
	mov	nNumScans,cx		; remember for possible setting
	cCall	CreateCompatibleBitmap,<hDC,ax,cx>
	or	ax,ax
	jz	CreateDIB_exit

; bitmap created.  do we need to set the bits?

	test	dwUsage.lo,CBM_INIT	
	jz	CreateDIB_exit		; no desire to set bits

	mov	hNewBitmap,ax

	xor	cx,cx			; start scan
	cCall	ISetDIBits,<hDC,ax,cx,nNumScans,lpInitBits,lpInitInfo,wUsage>
	or	ax,ax
	jnz	CreateDIB_good_return

	cCall	DeleteObject,<hNewBitmap>	; clean up our work
	xor	ax,ax			; error return
	jmps	CreateDIB_exit

CreateDIB_good_return:
	mov	ax,hNewBitmap

CreateDIB_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; SetDIBitsToDevice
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
;  Friday 16-December-1988 16:53   -by-   Ron Gery [rong]
; wrote it.
;-----------------------------------------------------------------------;

cProc	ISetDIBitsToDevice,<FAR,PUBLIC,LOADDS>,<si,di>
	
	ParmW	hDC
	ParmW	DestX
	ParmW	DestY
	ParmW	ExtX
	ParmW	ExtY
	ParmW	SrcX
	ParmW	SrcY
	ParmW	nStartScan
	ParmW	nNumScans
	ParmD	lpBitsBuffer
	ParmD	lpBitmapInfo
	ParmW	wUsage

	LocalW	NumScansDone
	LocalW	hMonoBits
	LocalW	hMonoDC
	LocalW	wColorTableSize
	LocalW	nDPtoSPX
	LocalW	nDPtoSPY
	LocalW  bRegionEmpty 
	LocalV	LocalState,%(SIZE RGNSTATE)

	LocalW	nTranslateSize
	LocalD	lpTranslate	
	LocalW	hLogPal24

	LocalV	DevDest,%(SIZE PTTYPE)		; dest in device coords

cBegin	
	xor	ax,ax
	mov	NumScansDone,ax

	mov	nTranslateSize,ax
	mov	lpTranslate.sel,ax
	mov	lpTranslate.off,ax
	mov	hLogPal24,ax
	dec	ax				;get -1
	mov	bRegionEmpty,ax			;assume none of it is visible.

	mov	si,hDC
        Valid?  si,DIBToDev_exit,OBJ_DC,OBJ_METAFILE
	TMetaFile? si,METASETDIBTODEV,DIBtoDev_exit
	VNotify? si,bx

	les	bx,lpBitmapInfo
	LMHtoP	si

	test	[si].DCFlags,DCisMem	; is DC memory DC?
	jz	not_memory_dc		;   no.  it is legit for this call
	jmp	DIBtoDev_exit		;   yes.  can't do this call

; get destination coordinates to actual display locations

not_memory_dc:
	mov	ax,DestX
	mov	DevDest.xcoord,ax
	mov	ax,DestY
	mov	DevDest.ycoord,ax

	lea	bx,DevDest
	farptr	lpDevDest,ss,bx
	mov	ax,1			; only one point
	cCall	farLPtoSP,<hDC,lpDevDest,ax>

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

	cCall	ConvertPM11toPM20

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
	mov	lpBitmapInfo.sel,ss
	mov	lpBitmapInfo.off,sp

put_dib_to_device:
	mov	bx,[si].pPDeviceBlock
	test	[bx].dpRaster,RC_DIBTODEV	; device capable?
	jnz	device_do_dibs
	jmp	major_bummer

device_do_dibs:
	les	di,lpBitmapInfo
	mov	dx,es:[di].biHeight.lo
	lea	di,LocalState
	smov	es,ss
	mov	ax,[si].hRaoClip
	stosw				;rgsHRgn
	mov	ax,WALKDOWN + WALKRIGHT + DOINTERSECTION + STARTWALK
	stosw				;rgsFlags
	.errnz	rgsHRgn
	.errnz	rgsFlags-rgsHRgn-2

; With the use of a clipping rectangle, we can eliminate the need for
; the srcX and srcY passed in.  We re-map things so that the source
; coordinates are (0,0).  The destination is offset accordingly, and a
; clipping rectangle is set up to mark off the desired area of operation.

	mov	cx,DevDest.xcoord
	sub	cx,SrcX			;cx = X origin of DIB on device
	xchg	cx,DevDest.xcoord	;New DestX
	mov	ax,cx
	stosw				;rgsInterRect.left
	sub	dx,SrcY
	sub	dx,ExtY
	sub	dx,DevDest.ycoord
	neg	dx			;dx = DestY - (height - (SrcY+ExtY))
	xchg	dx,DevDest.ycoord	;New DestY
	mov	ax,dx
	stosw				;rgsInterRect.top
	mov	ax,ExtX
	add	ax,cx
	stosw				;rgsInterRect.right
	mov	ax,ExtY
	add	ax,dx
	stosw				;rgsInterRect.bottom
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
; return nNumScans as the return value.
; -by- Amit Chatterjee. Fix for bug #9128.

	cmp	bRegionEmpty,0		;was the entire region obscured ?
	jnz	STS_totally_obscured	;yes.
	jmp	STS_done_with_it	;atleast part of it was visible

STS_totally_obscured:

	mov	ax,nNumScans		;get the entry value
	mov	NumScansDone,ax		;return value as if all was done.
	jmp	STS_done_with_it

make_DTD_call:

	mov	bRegionEmpty,0		;atleast a part of region is visible.
	push	[si].lpPDevice.sel
	push	[si].lpPDevice.off

	push	DevDest.xcoord
	push	DevDest.ycoord

	push	nStartScan
	push	nNumScans

	lea	ax,LocalState.rgsRetRect
	push	ss
	push	ax			; lp to clipping rectangle

	lea	ax,[si].phDrwMode
	push	ds
	push	ax

	push	lpBitsBuffer.sel
	push	lpBitsBuffer.off

	push	lpBitmapInfo.sel
	push	lpBitmapInfo.off

	push	lpTranslate.sel
	push	lpTranslate.off		; translate table (for 24-bitcount)

	mov	bx,[si].pLDevice	; for driver call

	cCall	[bx].OEMDIBtoScreen	; have device do it!
	or	ax,ax
	js	major_bummer
	mov	NumScansDone,ax
	jmps	DIB_to_screen_loop

; device does not do DIBitsToDevice...  
;
; set up the DC to use MM_TEXT.  then overlay the DIB over the full
; destination, setting up a clip region on the DC to account for 
; the dest being off of the actual overlay.

public major_bummer
major_bummer:

; for simulations we really want points in DP, not SP.  so let's
; do the mapping again.

        push    si
        push    di

	mov	ax,DestX
	mov	DevDest.xcoord,ax
	mov	ax,DestY
	mov	DevDest.ycoord,ax
	lea	di,DevDest
        smov    es,ss
        mov     si,hDC
        LMHtoP  si
	mov	cx,1			; only one point
        xor     bx,bx
	cCall	farLC2DC

        pop     di
        pop     si

; need to save/restore the mapping mode and the clipping region

	cCall	SaveDC,<hDC>
	mov	ax,MM_TEXT
	cCall	SetMapMode,<hDC,ax>

	mov	ax,DevDest.xcoord
	mov	cx,DevDest.ycoord
	push	hDC
	push	ax
	push	cx
	add	ax,ExtX
	push	ax
	add	cx,ExtY
	push	cx
	cCall	IntersectClipRect

	xor	cx,cx

	les	bx,lpBitmapInfo
	mov	ax,es:[bx].biHeight.lo
	sub	ax,nStartScan
	sub	ax,nNumScans		; DestY in relation to overlay origin

	add	ax,DevDest.ycoord
	sub	ax,SrcY			; "absolute" DestY 

	push	hDC
	push	DevDest.xcoord		; destX
	push	ax			; destY
	push	ExtX			; extX
	push	nNumScans		; extY
	push	SrcX			; srcX
	push	cx			; SrcY
	push	nStartScan
	push	nNumScans
	push	lpBitsBuffer.hi
	push	lpBitsBuffer.lo
	push	lpBitmapInfo.hi
	push	lpBitmapInfo.lo
	cCall	SimSetDIBits
	mov	NumScansDone,ax		; need to return the count

	mov	ax,-1
	cCall	RestoreDC,<hDC,ax>

STS_done_with_it:
	add	sp,wColorTableSize	; restore stack
	add	sp,nTranslateSize	; restore stack

	cmp	hLogPal24,0
	jz	DTD_all_clean

	cCall	GlobalUnlock,<hLogPal24>

DTD_all_clean:
	mov	ax,NumScansDone

DIBtoDev_exit:

cEnd


;--------------------------Public-Routine-------------------------------;
; PrepareForPaletteGet
;
; A GetDIBits is being done on a palette device.  This routine builds 
; the color table and translate table for this operation.
;
; for 1-bitcount DIB, an RGB table of black and white is built, and the
; 	translate table maps the 256 foreground-physical indices to them.
; for 4-bitcount DIB, an RGB table of the 16 VGA colors is built, and 
;	the translate table maps to those 16 colors.
; for 24-bitcount DIB, there is no color table, and we build a translate
;	table specifying the RGB that each foreground-physical index
;	corresponds to.
; for 8-bitcount DIBs, the translate table is the identity table.  we
;	build the color table to either indices or RGBs, depending on
;	what the caller wants.
;
; NOTE:
;	assumption is made that the palette device has 256 colors.
; 
; Entry: 	
;		DS:SI --> DC
;
; Returns: none
;
; Registers Destroyed:
;
; Registers Preserved: DS, SI
;
; History:
;  Thursday 21-September-1989 7:20   -by-   Ron Gery [rong]
; wrote it.
;-----------------------------------------------------------------------;

get_res_trans_table	label	word
	dw	get_bit1_trans
	dw	get_bit4_trans
	dw	get_res_bit8_trans

	dw	get_bit4_trans		; fillers
	dw	get_bit4_trans
	dw	get_bit4_trans

	dw	get_bit24_trans

get_trans_table	label	word
	dw	get_bit1_trans
	dw	get_bit4_trans
	dw	get_bit8_trans

	dw	get_bit4_trans		; fillers
	dw	get_bit4_trans
	dw	get_bit4_trans

	dw	get_bit24_trans

assumes	ds,data

cProc	PrepareForPaletteGet,<NEAR,PUBLIC>,<ds,si>

	ParmD	lpBitmapInfo
	ParmD	lpTranslate
	ParmW	wDIBorRGB
	ParmW	hSrcBitm

	LocalW	nBitCount		; index into the above table
	LocalW	RealBitCount
	LocalW	pDC
	LocalW	hPhysPal
	LocalW	NowIndex
	LocalW	NumNotReserved
	LocalW	HalfReserveCount
	LocalW	NumLogEntries

	LocalW	hLogPal
	LocalD	lpLogPal
	LocalD	lpPhysPal

cBegin
	mov	pDC, si

	les	di,lpBitmapInfo
	mov	cx,es:[di].biBitCount
	mov	RealBitCount,cx
	add	di,es:[di].biSize.lo	; ES:DI --> color table

	shr	cx,1
	mov	nBitCount,cx

; color table can be built up right now for 4 bitcount and 1 bitcount DIBs.
; 8 bitcount tables get a blacked-out table, and 24 bitcount DIBs don't 
; have tables. 

	jcxz	bitcount1_build_table	; 1 bitcount
	cmp	cx,2
	je	bitcount4_build_table
	cmp	cx,4
	jg	color_table_built

bitcount8_build_table:
	xor	ax,ax
	mov	cx,256*(SIZE RGBQuad)/2
	rep	stosw			; black out all the entries

; in the case where we are getting from a mono, we need white sitting
; as the last color.  fill it in now and don't deal later

	dec	ax			; make last entry white
	sub	di,4			; ES:DI --> last color
	stosw				; blue&green
	stosb				; red...

	les	di,lpTranslate
	mov	cx,256
	xor	ax,ax

fill_8_trans:
	stosb				; build up identitity translate 
	inc	al
	loop	fill_8_trans

	jmps	color_table_built

bitcount4_build_table:
	lea	si,VGAPalette		; DS:SI --> VGAPalette
	mov	cx,16			; 16 standard colors for 4-bit table

; copy VGA colors into color table.  note that we have to switch
; the RGB order to match the DIB order.

VGA_color_copy_loop:
	lodsw	
	mov	dx,ax			; DX = rg
	lodsw				; AX = bf
	mov	ah,dh			; AX = bg
	stosw				; store blue/green
	mov	ax,dx
	xor	ah,ah			; flags should be nothing
	stosw				; store red/flags
	loop	VGA_color_copy_loop
	.errnz	rgbBlue
	.errnz	rgbGreen-rgbBlue-1
	.errnz	rgbRed-rgbGreen-1
	.errnz	rgbReserved-rgbRed-1
	.errnz	pcRed
	.errnz	pcGreen-pcRed-1
	.errnz	pcBlue-pcGreen-1
	.errnz	pcFlags-pcBlue-1

	mov	si,pDC
	jmps	color_table_built


bitcount1_build_table:
	xor	ax,ax
	stosw	
	stosw				; index 0 is black
	dec	ax
	stosw
	xor	ah,ah			; zero out the flags
	stosw				; index 1 is white
	.errnz	(SIZE RGBQuad)-4

; if we are getting from a mono bitmap, our translate table only needs
; to have two values.  set them up.

color_table_built:
	cCall	LockBitmap,<hSrcBitm>
	mov	es,dx
	mov	bx,ax
	mov	di,word ptr es:[bx].bmPlanes
	.errnz	bmBitsPixel-bmPlanes-1
	cCall	UnlockBitmap,<hSrcBitm>

	cmp	di,0101h		; mono source bitmap?
	jne	full_color_get

	xor	ax,ax
	les	di,lpTranslate
	cmp	nBitCount,(NO_COLOR_TABLE/2)
	jae	mono_to_24

	stosb				; 0 goes to entry 0 (black)
	mov	cx,RealBitCount
	inc	ax
	shl	ax,cl
	dec	ax			; ==> 0x1, 0xF, or 0xFF
	stosb				; 1 goes to highest entry (white)
	jmp	prepareget_exit

mono_to_24:
	stosw	
	stosw				; 0 goes to black
	not	ax
	stosw
	xor	ah,ah			; zero out flags
	stosw				; 1 goes to white
	jmp	prepareget_exit

; now we are ready to do the real work of getting out the colors from
; the bitmap.  
;
; knock off the reserved colors first

full_color_get:
	mov	bx,[si].dchPal
	LMHtoP	bx
	mov	ax,[bx].ilphPal
	mov	hLogPal,ax

	cCall	GlobalLock,<ax>
	mov	lpLogPal.off,ax
	mov	lpLogPal.sel,dx

	mov	bx,[si].pLDevice
	mov	ax,[bx].hPhysPalette	; get physical palette handle
	mov	hPhysPal,ax
	cCall	GlobalLock,<ax>

	mov	lpPhysPal.off,ax	; needed for 8-bit PC_EXPLICIT RGBs
	mov	lpPhysPal.sel,dx

	mov	ds,dx
	assumes	ds,nothing

	cmp	nBitCount,4		; if 8 bitcount get
	jne	non_8bitcount_get

; 8 bitcount bitmaps
;
; this is a special case.  
;
; for RGB's we fill in the reserved colors and then map the rest.
; 
; for pal indices, we want to do mapping on ALL of the colors,
; not just the non-reserved colors (we don't need that info for the
; translate table like the other formats do).  so we patch up things
; to do mapping on ALL of the physical palette entries

	les	di,lpBitmapInfo
	add	di,es:[di].biSize.lo	; ES:DI --> color table of bitmapinfo
	
	cmp	wDIBorRGB,DIB_PAL_COLORS
	jne	get_reserved_stuff

	mov	NumNotReserved,256
	mov	HalfReserveCount,0
	jmps	do_nonreserved_get

;
; fill in translate table off of the reserved entries for non-8 DIBs
;

non_8bitcount_get:
; ES:DI --> entry to be set in translate table throughout all 3 loops
	les	di,lpTranslate		; ES:DI --> translate table 

get_reserved_stuff:
	mov	si,ax			; DS:SI --> physical palette
	mov	cx,[si].ldpNumReserved

	mov	ax,ds:[0].ldpNumEntries
	sub	ax,cx			; number of non-reserved
	mov	NumNotReserved,ax

	shr	cx,1			; first half of reserved
	mov	HalfReserveCount,cx
	mov	bx,cx			; remember half of reserved

	add	si,ldpColors

	mov	NowIndex,0

first_half_loop:
	mov	bx,nBitCount
	call	cs:get_res_trans_table[bx]

	inc	NowIndex
	add	si,(SIZE PaletteColor)	; next color
	loop	first_half_loop


	mov	ax,NumNotReserved
	add	NowIndex,ax
	shl	ax,1
	shl	ax,1
	.errnz	((SIZE PaletteColor)-4)
	.errnz	((SIZE RGBQuad)-4)
	add	si,ax			; DS:SI --> last half of reserved
	mov	ax,NumNotReserved

	cmp	nBitCount,4		; doing 8 or 24-bit get?
	jl	non24_align		;   no.  byte table

	shl	ax,1			; 24-bit has DWORDs in trans table
	shl	ax,1			; 8-bit has DWORD in color table

non24_align:
	add	di,ax			; ES:DI --> next translate to fill
	mov	cx,HalfReserveCount

second_half_loop:
	mov	bx,nBitCount
	call	cs:get_res_trans_table[bx] ; each format does its own thing

	inc	NowIndex
	add	si,(SIZE PaletteColor)	; next color
	loop	second_half_loop

	cmp	nBitCount,4
	jne	non_reserved_non_8

; for 8-bitcount case, reset ES:DI to start of color table

	les	di,lpBitmapInfo
	add	di,es:[di].biSize.lo	; ES:DI --> color table of bitmapinfo
	jmps	do_nonreserved_get

; for non-8 cases, ES:DI points to the translate table entry to be set

non_reserved_non_8:
	les	di,lpTranslate
	mov	ax,HalfReserveCount
	cmp	nBitCount,12
	jne	non24_trans

	shl	ax,1
	shl	ax,1			; DWORD entries

non24_trans:
	add	di,ax	; ES:DI --> translate entry to set

; 
; time for the non-reserved colors
;
; for the non-reserved colors, we need to find out which logical palette
; entry got mapped to that color.  that entry then becomes the mapping
; used for the translate table (or the RGB/index for 8-bitcount color table).
;
; if more than one logical entry maps to a physical entry, we end up 
; using the first one in the logical palette with that mapping.
;

do_nonreserved_get:
	mov	cx,ds:[0].ldpNumEntries
;!!! another implicit assumption that the phys palette is 256 entries
	mov	ax,HalfReserveCount
	mov	NowIndex,ax

	lds	si,lpLogPal
	mov	cx,[si].phNumEntries
	mov	NumLogEntries,cx

fill_middle_loop:
	mov	cx,NumLogEntries
	mov	si,phColors		; start at start of palette

find_RGB_loop:
	mov	ax,[si].peForeIndex
	cmp	ax,NowIndex
	je	found_RGB
	add	si,SIZE PaletteEntry
	loop	find_RGB_loop

	jmps	bottom_of_fill_middle	; skip over unmatched entry

found_RGB:
	add	si,peColor		; DS:SI --> RGB of entry
	mov	bx,nBitCount
	call	cs:get_trans_table[bx]	; each format does its own thing

bottom_of_fill_middle:
	inc	NowIndex		; try to find next index
	dec	NumNotReserved
	jg	fill_middle_loop

	cCall	GlobalUnlock,<hLogPal>
	cCall	GlobalUnlock,<hPhysPal>

prepareget_exit:
cEnd

;-----------------------------------------------------------------------;
; get_bitn_trans
;
; format-specific routines for building up the translate table 
; (for 1,4, & 24 bitcount) or the color table (for 8-bitcount).
;
; Entry: 	
;	DS:SI --> RGB color to use
;	NowIndex index of color table being set
;	ES:DI --> translate table for 1, 4, and 24 bitcount
;	      --> bitmapinfo color table for 8 bitcount
;	CX = loop counter into log pal when match was found
;	wDIBorRGB
;
; Returns: DI advanced to next translate table entry
;
; Registers Destroyed: AX,DX,BX
;
; Registers Preserved: DS, SI, ES, CX
;-----------------------------------------------------------------------;

; map to either 0 (black) or 1 (white)

get_bit1_trans	proc	near
	mov	dx,word ptr [si].pcRed
	mov	bl,[si].pcBlue
	xchg	bl,dl			; get right RGB ordering
	cCall	GetBWValue
	neg	ax			; FF --> 1, 0 --> 0
	stosb
	ret
get_bit1_trans	endp	

; get the actual RGB into the translate table

get_bit24_trans	proc	near
	mov	al,[si].pcBlue
	stosb
	mov	ax,word ptr [si].pcRed
	xchg	al,ah
	stosw
	xor	al,al
	stosb				; 0 out the high byte

	.errnz	rgbBlue
	.errnz	rgbGreen-rgbBlue-1
	.errnz	rgbRed-rgbGreen-1
	.errnz	rgbReserved-rgbRed-1

	.errnz	pcRed
	.errnz	pcGreen-pcRed-1
	.errnz	pcBlue-pcGreen-1
	.errnz	pcFlags-pcBlue-1

	ret
get_bit24_trans	endp	

; map to one of the 16 VGA colors.  use a pretend physical palette
; of the 16 colors for the mapping.
 
get_bit4_trans	proc	near
	mov	ax,word ptr [si].pcRed
	mov	dl,[si].pcBlue
	xor	dh,dh
		     
	push	cx
	push	es

	mov	cx,_DATA
	mov	bx,dataoffset LPalVGAPalette
	farptr	dwRGB,dx,ax
	farptr	lpVGAPal,cx,bx
	cCall	ColorMatch,<dwRGB,lpVGAPal>
	pop	es
	pop	cx

	stosb				; matched index into table
	ret
get_bit4_trans	endp	

; set a reserved color into the BitmapInfo color table of an
; 8-bitcount DIB.  we know we are getting RGB's

public get_res_bit8_trans
get_res_bit8_trans	proc	near
	mov	ax,word ptr [si].pcGreen
	xchg	al,ah
	stosw
	mov	al,[si].pcRed
	xor	ah,ah
	stosw
	ret

	.errnz	rgbBlue
	.errnz	rgbGreen-rgbBlue-1
	.errnz	rgbRed-rgbGreen-1
	.errnz	rgbReserved-rgbRed-1

	.errnz	pcRed
	.errnz	pcGreen-pcRed-1
	.errnz	pcBlue-pcGreen-1
	.errnz	pcFlags-pcBlue-1
get_res_bit8_trans	endp

; either get the RGB being used or the logical index that corresponds 
; to it.
;
; if getting an RGB from a PC_EXPLICIT entry, get the RGB from the
; appropriate physical palette entry.

public get_bit8_trans
get_bit8_trans	proc	near
	cmp	wDIBorRGB,DIB_PAL_COLORS
	je	bitcount8_pal_colors

	push	ds			; save values around explicit case
	push	si

	test	[si].pcFlags,PC_EXPLICIT
	jz	bitcount8_non_explicit

	mov	ax,word ptr [si].pcRed	; get explicit index
	shl	ax,1
	shl	ax,1
	.errnz	(SIZE PaletteColor)-4

	lds	si,lpPhysPal		; DS:SI --> physical palette
	add	si,ldpColors
	add	si,ax			; DS:SI --> explicit entry in PhysPal

bitcount8_non_explicit:
	mov	bx,NowIndex
	shl	bx,1
	shl	bx,1
	.errnz	(SIZE RGBQuad)-4

	add	bx,di			; ES:BX --> color table entry to set
	mov	al,[si].pcRed
	mov	es:[bx].rgbRed,al
	mov	al,[si].pcGreen
	mov	es:[bx].rgbGreen,al
	mov	al,[si].pcBlue
	mov	es:[bx].rgbBlue,al
	xor	al,al
	mov	es:[bx].rgbReserved,al

	pop	si
	pop	ds

	jmps	bitcount8_exit

bitcount8_pal_colors:
	mov	ax,NumLogEntries
	sub	ax,cx			; AX = log index found for this entry
	mov	bx,NowIndex
	shl	bx,1			; size of index is 1 WORD
	add	bx,di			; ES:BX --> color table entry to get
	mov	es:[bx],ax		; set the index

bitcount8_exit:
	ret
get_bit8_trans	endp	

;--------------------------Public-Routine-------------------------------;
; DeviceColorMatch
;
; Given an RGB and a Set24Info block, matches the RGB to the logical
; palette an returns the appropriate physical index to use for that color.
;
; Called by palette devices attempting to set a 24-bitcount DIB.
;
; Entry: 	
;
; Returns: 
;		AX = physical index to use for given color
;
; Error Returns: 
;		none
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	DeviceColorMatch, <FAR, PUBLIC,EXPORTED>

	ParmD	dwColor
	ParmD	lpInfo

cBegin
	mov	dx,dwColor.off		; DL = blue
	mov	ax,dwColor.sel
	mov	ah,dh			; AH = green, AL = red
	xor	dh,dh			; zero out high byte
	.errnz	rgbBlue
	.errnz	rgbGreen-rgbBlue-1
	.errnz	rgbRed-rgbGreen-1
	.errnz	rgbReserved-rgbRed-1

	.errnz	pcRed
	.errnz	pcGreen-pcRed-1
	.errnz	pcBlue-pcGreen-1
	.errnz	pcFlags-pcBlue-1

	les	bx,lpInfo

	farptr	dwColor,dx,ax
	farptr	lpLogPal,es:[bx].s24lpLogPal.sel,es:[bx].s24lpLogPal.off
	cCall	RonHatesThis,<dwColor,lpLogPal>

	les	bx,lpInfo
	mov	cx,es:[bx].s24Index
	les	bx,es:[bx].s24lpLogPal

	mov	dx,(SIZE PaletteEntry)
	mul	dx			; AX --> offset into pal entries
	add	bx,phColors
	add	bx,ax			; ES:BX --> entry selected

	add	bx,cx			; ES:BX --> index to grab
	mov	ax,es:[bx]		; get cur or fore index and return

cEnd

sEnd	nres
end
