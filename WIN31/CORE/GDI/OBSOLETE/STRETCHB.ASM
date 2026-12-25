


FIREWALLS = 0

	.xlist
	include	cmacros.inc
	include njmp.mac
	include	gditype.inc
	include	gdiobj.inc
	include	gdidc.inc
	include	gdiinfo.inc
	include	gdirgn.inc
	include	gdibitm.inc
	include gdixform.inc
	include	gdimacro.inc

	include	gdipal.inc
	.list

GLOBALMOVEABLE	equ	2010h

	externFP	CreateCompatibleBitmap
	externFP	LockBitmap
	externFP	UnlockBitmap
	externFP	GlobalAlloc
	externFP	GlobalLock
	externFP	RGNWalk
	externNP	MonoStretchBlt
	externFP	LVBUnion
	externFP	DeleteObject
	externFP	GlobalUnlock
	externFP	GlobalFree
	externFP	CreateCompatibleDC
	externFP	DeleteDC
	externFP	SelectObject
	externFP	SimpleBitBlt
	externFP	SetDIBits
	externFP	GetDIBits


	ExternNP	TransferPelAnd1
	ExternNP	TransferPelAnd24
	ExternNP	TransferPelAnd4
	ExternNP	TransferPelAnd8
	ExternNP	TransferPelOr1
	ExternNP	TransferPelOr24
	ExternNP	TransferPelOr4
	ExternNP	TransferPelOr8
	ExternNP	TransferPelIgnore1
	ExternNP	TransferPelIgnore24
	ExternNP	TransferPelIgnore4
	ExternNP	TransferPelIgnore8
	ExternNP	DMajorAscendDDA
	ExternNP	DMajorDescendDDA
	ExternNP	SMajorAscendDDA
	ExternNP	SMajorDescendDDA

	public	get_DIB_format
	public	ebb_create_bitmap
	public	ebb_create_bm_good
	public	well_order_rect
	public	y_well_ordered
	public	x_well_ordered
	public	DWalkNBlt
	public	infotable_freed
	public	dshadow_dc_freed
	public	sshadow_dc_freed
	public	same_surfaces
	public	overlap_determined
	public	source_freed
	public	work_freed
	public	dest_freed
	public	deallocate_buffers
	public	done_with_stretchblt
	public	StretchBitBltDeAlloc
	public	StretchBitBltErr
	public	StretchBltRet
	public	done_with_source_batch
	public	done_with_work_batch
	public	do_destination_batch
	public	going_up
	public	going_down
	public	have_first_work_scan
	public	no_mirror_work_scan
	public	get_next_dest_batch
	public	converted_bits
	public	y_shrink_scan_done
	public	y_shrink_next_scan
	public	y_elim_scan_done
	public	y_elim_next_scan
	public	y_shrink
	public	y_stretch_copy_scan
	public	y_stretch_scan_done
	public	y_stretch_next_scan
	public	have_dest_start_scan
	public	work_initialized
	public	have_source_bits
	public	get_next_work_batch
	public	have_source_batch
	public	get_next_source_batch
	public	shadow_dc_for_destination
	public	get_info_from_sshadow
	public	created_dest_shadow
	public	cant_create_dest_shadow
	public	dest_shadow_too_big
	public	create_dest_shadow
	public	have_work
	public	cant_create_work
	public	try_smaller_work
	public	work_too_big
	public	have_work_size
	public	need_big_work
	public	create_work
	public	ebb_have_source_shadow
	public	created_source_shadow
	public	cant_create_source_shadow
	public	source_shadow_too_big
	public	create_source_shadow
	public	ebb_need_source_shadow
	public	ebb_have_s_pels
	public	ebb_have_d_pels
	public	ebb_have_info_table
	public	ebb_have_shadow_format
	public	ebb_have_roundup
	public	ebb_y_stretch
	public	ebb_have_dda_proc
	public	ebb_source_major
	public	cannot_special_case
	public	do_next_mono_band
	public	mono_bitblt_the_band
	public	new_mono_rect
	public	use_full_mono_buffer
	public	mono_scan_convert
	public	shadow_creation_end
	public	make_shadow_blt
	public	pass_dst_draw_mode
	public	device_ptr_in_es_bx
	public	mono_work_allocated
	public	next_size_with_shadow
	public	mono_shadow_allocate
	public	mono_DC_in_AX
	public	no_mono_source_shadow
	public	mono_source_shadow_needed
	public	test_size_of_destination
	public	device_in_DC_ok
	public	check_difference_of_1_in_y
	public	test_1_blt_in_Y
	public	special_cased_by_BLT_done
	public	test_diff_of_1_succeeded
	public	test_diff_of_1_fails

; the following macro will push the params and make the bitblt call.

MakeBitBlt	macro	pDC, Params

	push	es			;;save 
	push	si			;;save
	push	ss
	pop	es			;;params in stack
	mov	si,pDC			;;get pointer to some DC
	lea	di,Params		;;ES:DI points to the parameters

;; push the parameters.

	push	wptr es:[di].bbp_lpDstPD+2
	push	wptr es:[di].bbp_lpDstPD
	push	es:[di].bbp_DstX
	push	es:[di].bbp_DstY
	push	wptr es:[di].bbp_lpSrcPD+2
	push	wptr es:[di].bbp_lpSrcPD
	push	es:[di].bbp_SrcX
	push	es:[di].bbp_SrcY
	push	es:[di].bbp_SrcXE
	push	es:[di].bbp_SrcYE
	push	wptr es:[di].bbp_rop+2
	push	wptr es:[di].bbp_rop
	push	wptr es:[di].bbp_lpBrush+2
	push	wptr es:[di].bbp_lpBrush
	push	wptr es:[di].bbp_lpDrwMode+2
	push	wptr es:[di].bbp_LpDrwMode

;; now make the BitBlt call.

	mov	si,[si].pLDevice	;;get pointer to thusnk address block
	cCall	[si].OEMBitBlt		;;make the call

	pop	si
	pop	es

	endm


sBegin	Data

;;;;        ExternW	GLOBALMOVEABLE

sEnd	Data

createSeg _STRETCHBLT,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data


TransferPelProcTable	label word
	dw		nresOFFSET TransferPelAnd1
	dw		nresOFFSET TransferPelAnd24
	dw		nresOFFSET TransferPelAnd4
	dw		nresOFFSET TransferPelAnd8
	dw		nresOFFSET TransferPelOr1
	dw		nresOFFSET TransferPelOr24
	dw		nresOFFSET TransferPelOr4
	dw		nresOFFSET TransferPelOr8
	dw		nresOFFSET TransferPelIgnore1
	dw		nresOFFSET TransferPelIgnore24
	dw		nresOFFSET TransferPelIgnore4
	dw		nresOFFSET TransferPelIgnore8


;---------------------------Exported-Routine---------------------------------;
; BOOL StretchBitBlt (hDDC,dRect,hSDC,sRect,rop)			     ;
;									     ;
; A rectangle of Bitmap source data is stretched/shrunk in X and or Y and    ;
; combined with a rectangle of destination bitmap data using the specified   ;
; rop.									     ;
;									     ;
; The source and destination may refer to the same DC and mirroring may take ;
; place during the stretching or the shrinking. The source and target rects  ;
; may even overlap.							     ;
;									     ;
; An overview of the algorithm:						     ;
;   We use two shadow bitmaps (source and dest) and one memory buffer	     ;
;   in this algorithm.	Here's what happens, assuming enough memory:	     ;
;									     ;
;    1. A source memory shadow bitmap is created which is big enough	     ;
;	to hold a phase-aligned copy of the source rect.  If the source	     ;
;	passed in IS a memory bitmap which is no bigger in the x dimension   ;
;	than the shadow bitmap would be, it is used directly.  This is an    ;
;	important (common) special case to consider.			     ;
;									     ;
;       A source shadow is required even when the source is a memory bitmap  ;
;       because the DIB calls currently donot recognize a rectangle in the   ;
;       source but are capable of doing banding in Y. Thus if the x ext of   ;
;       the source happens to be equal to the x extent of the bitmap, the    ;
;       case is similar to having a band and it would work.		     ;
;      									     ;
;									     ;
;    2. The source rect is bitblted into the source shadow bitmap.	     ;
;	(a phase-aligned blt with no partial start/end byte).		     ;
;									     ;
;    3. GetBitmapBits is used to copy the bits into the buffer.  The	     ;
;	bits are loaded so that they are at the end of the buffer.	     ;
; 									     ;
;    4. The buffer is updated in place to the bits needed for the dest	     ;
;	shadow bitmap.	This involves:					     ;
;									     ;
;	    stretching/shrinking in x dimension				     ;
;	    stretching/shrinking in y dimension				     ;
;	    mirroring in x direction					     ;
;	    mirroring in y direction					     ;
;	    phase alignment						     ;
;	    logical operation (AND/OR/IGNORE)				     ;
;									     ;
;	Note:  Since the logical operations are being performed on color     ;
;	indices, rather than on the colors themselves, the results may	     ;
;	differ from the previous algorithm (and from the spec).		     ;
;									     ;
;    5. The bits are transferred to the dest shadow bitmap using	     ;
;	SetBitmapBits.							     ;
;									     ;
;    6. The dest shadow bitmap is bitblted into the dest DC/rect.	     ;
;	(a phase-aligned blt).						     ;
;									     ;
; If there is not enough memory, batching is done.  The batching is	     ;
; done at three levels: source -> source shadow, source shadow -> buffer,    ;
; and buffer -> dest shadow.						     ;
;									     ;
; Determining the sizes of the shadow bitmaps and buffers is done	     ;
; by attempting full allocations, and, if this fails, iteratively	     ;
; trying smaller sizes (1/2, 1/4, 1/8, etc).  This is done because the	     ;
; size of the device-created bitmaps can not be predicted by the engine	     ;
; and so the engine can not know whether the allocation will succeed	     ;
; or fail without trying (in fact, no system memory at all may be needed     ;
; by the driver - it may be able to use off-screen memory for example).	     ;
; Since three objects are to be allocated, each with its own required	     ;
; minimum size, we must be prepared to backtrack if necessary and reallocate ;
; a prior successful allocation in order to free up more memory for	     ;
; subsequent allocations.  This is best illustrated by a low-memory example: ;
; suppose we have 1000 bytes available.  say our memory requirements	     ;
; for the various memory objects are:					     ;
;									     ;
;		    optimal size   minimal size				     ;
;		    ------------   ------------				     ;
;   source shadow	1600		200				     ;
;   work buffer 	400		100				     ;
;   dest shadow 	300		150				     ;
;									     ;
; Here's what would happen:						     ;
;									     ;
;	1.  Try to allocate the source shadow at 1600 bytes. Fail (1000 free);
;	2.  Try to allocate the source shadow at 800 bytes.Succeed (200 free);
;	3.  Try to allocate the work buffer at 400 bytes.  Fail (200 free)   ;
;	4.  Try to allocate the work buffer at 200 bytes.  Succeed (0 free)  ;
;	5.  Try to allocate the dest shadow at 300 bytes.  Fail (0 free)     ;
;	6.  Try to allocate the dest shadow at 150 bytes.  Fail (0 free)     ;
;	7.  Free the work buffer. (200 free)				     ;
;	9.  Try to allocate the work buffer at 100 bytes.  Succeed (100 free);
;	10. Try to allocate the dest shadow at 300 bytes.  Fail (100 free)   ;
;	11. Try to allocate the dest shadow at 150 bytes.  Fail (100 free)   ;
;	12. Free the work buffer. (100 free)				     ;
;	13. Free the source shadow. (900 free)				     ;
;	14. Try to allocate the source shadow at 400 bytes.Succeed (500 free);
;	15. Try to allocate the work buffer at 400 bytes.  Succeed (100 free);
;	16. Try to allocate the dest shadow at 300 bytes.  Fail (100 free)   ;
;	17. Try to allocate the dest shadow at 150 bytes.  Fail (100 free)   ;
;	18. Free the work buffer. (500 free)				     ;
;	19. Try to allocate the work buffer at 200 bytes.  Succeed (300 free);
;	20. Try to allocate the dest shadow at 300 bytes.  Succeed (0 free)  ;
;									     ;
; For simplicity, this example does not show the logic that keeps later	     ;
; allocations from being needlessly big ... ie later allocations always	     ;
; correspond to less than or the same number of original source scans as     ;
; earlier ones.								     ;
;									     ;
; If we are unable to allocate our shadows and work buffer so that we can    ;
; send 1 source scan through the pipeline, we return an out-of-memory error. ;
;									     ;
; There are some cases involving overlap (especially with mirroring) in	     ;
; which batching becomes very difficult or impossible.	Because of	     ;
; this, batching is not done in cases involving overlap.  It is assumed	     ;
; that this is not a frequent case - to maintain image quality, an	     ;
; off-screen bitmap would be used when rubber-banding bitmaps, for example.  ;
;									     ;
; Returns:								     ;
;	1 if success , 0 on failure 					     ;
;									     ;
; Registers Preserved:							     ;
;	SI,DI,DS,BP,SS,SP						     ;
;								             ;
; Registers Destroyed:							     ;
;	AX,BX,CX,DX,ES,FLAGS						     ;
;									     ;
; History:								     ;
;									     ;
;  Fri 28-Apr-1989 03:55:48     -by-    Amit Chatterjee [amitc]		     ;
;  SetDIBits and GetDIBits are now called at GDI's level, because some of the;
;  printer drivers do not support DIB calls yet.			     ;
;									     ;
;  Fri 17-Feb-1989 06:58:10     -by-    Amit Chatterjee [amitc]	             ;
;  Written from scratch. Though most of the code was developed for PM and    ;
;  been retained after making changes where ever it was necessary.           ;
;									     ;
;  The code in PM was developed by Brian Conte with modifications done by    ;
;  Walt Moore and Bob Grudem.						     ;
;----------------------------------------------------------------------------;


	assumes ds,nothing
	assumes	es,nothing

cProc	StretchBitBlt,<FAR,PUBLIC>,<si,di>
	include stretch.inc
cBegin


; get the pointers to the two device blocks

	mov	si,hSDC			;handle to source device context
	mov	si,[si]			;retrieve the pointer to DC block
	mov	pSDC,si			;save pointer
	mov	di,hDDC			;handle to dest device context
	mov	di,[di]			;retrieve the pointer to DC block
	mov	pDDC,di			;save pointer


; if both source and destination devices are palette devices, 
; then we can be faster by using palette indices instead of RGBs
; when gettting and setting DIBs

	mov	wUsage,DIB_RGB_COLORS	; assume RGB colors
	mov	bx,pPDeviceBlock[si]
	test	[bx].dpRaster,RC_PALETTE
	jz	usage_ready		; source not palette
	mov	bx,pPDeviceBlock[di]
	test	[bx].dpRaster,RC_PALETTE
	jz	usage_ready		; destination not palette

; if palettes all the way around, both palettes have to be the same
; for us to use palette indices

	mov	bx,pSDC
	mov	ax,[bx].dchPal
	mov	bx,pDDC
	cmp	ax,[bx].dchPal
	jne	usage_ready

	mov	wUsage,DIB_PAL_COLORS	; use palette indices!

; get the type of source and destination -- (device or memory)

usage_ready:
	mov	bl,[si].DCFlags
	and	bl,DCisMem		;will be 1 if memory device
	xor	bl,1			;bl will be 1 if physical device
	.errnz	(DCisMem - 00000001b)
	.errnz	(SRC_IS_DEVICE - 10000000b)

; get type of destination DC

	mov	al,[di].DCFlags		
	and	al,DCisMem
	shr	al,1			;get bit into carry
	cmc				;carry set if it is a phy device
	rcl	bl,1			;accumulate in bl
	.errnz	(DCisMem - 00000001b)
	.errnz	(DST_IS_DEVICE - 01000000b)

; get information about source color

	mov	al,[si].dcPlanes	;get number of planes
	or	al,[si].dcBitsPixel	;or in bits per pixel
	dec	al			;it is color if al > 0
	cmp	al,1			;carry flag set for monochrome
	cmc				;carry flag set for color
	rcl	bl,1			;accumulate source color bit flag
	.errnz	(SRC_IS_COLOR - 00100000b)

; get information about destination color

	mov	al,[di].dcPlanes	;get number of planes
	or	al,[di].dcBitsPixel	;or in bits per pixel
	dec	al			;it is color if al > 0
	cmp	al,1			;carry flag set for monochrome
	cmc				;carry flag set for color
	rcl	bl,1			;accumulate destination color bit flag
	.errnz	(DST_IS_COLOR - 00010000b)

; now shift the above 4 flags to their actual position, currently the
; DST_IS_COLOR flag is at the LSB poition

	 shiftl	bl,4
	.errnz	(DST_IS_COLOR -  00010000b)
	.errnz	(SRC_IS_COLOR -  00100000b)
	.errnz	(DST_IS_DEVICE - 01000000b)
	.errnz	(SRC_IS_DEVICE - 10000000b)

	mov	OpcodeFlags,bl		;save partial flags.
				       
; we will now reorder the source and destination rectangles to ensure that
; left !> right and top !> bottom.



; first the source parameters.

	push	si			;save pSDC
	lea	si,sRect		;the source rectangle
	call	well_order_rect		; this does the job.

; the above routine also returns X in AX, XE in BX, Y in CX, YE in DX

	mov	SrcX,ax
	mov	SrcXE,bx  		
	mov	SrcY,cx
	mov	SrcYE,dx		;save the reordered values

; we will set up the following values which we need only if we do the special
; case mono BLT.
; for the source to shadow BM BitBlt, the X origin is SrcX and the x extent
; is SrcXE. The destination x origin is 0. Set these values in the parameter
; block. The destination Y also is 0

	mov	SSBBP.bbp_SrcX,ax
	mov	SSBBP.bbp_SrcXE,bx
	mov	SSBBP.bbp_DstX,0
	mov	SSBBP.bbp_DstY,0

; we do the same for the target rectangle.

; do the same for the destination rectangle.

	lea	si,dRect		;destination rectangle
	call	well_order_rect		;reorder the rectangle

; save the ordered values

	mov	DstX,ax
	mov	DstXE,bx
	mov	DstY,cx
	mov	DstYE,dx		;reordered parameters

; save the x atributes of dest rect in State array

	mov	ax,dRect.left		;left x of Dst rectangle
	mov	State.rgsInterRect.left,ax
	mov	ax,dRect.right		
	mov	State.rgsInterRect.right,ax


	pop	si			;restore back pushed value.

; now the YSHRINK and OVERLAP flags have to be computed.

	mov	ax,DstYE		;get the destination Y extent
	cmp	ax,SrcYE		;compare with source.

; only if the Destination is smaller is the carry set

	mov	al,OpcodeFlags		;get the partial flags
	adc	al,1			;if carry is set we set the YSHRINK on
	and	al,not OVERLAP		;in case it was not YSHRINK
	.errnz	(YSHRINK - 00000010b)
	mov	OpcodeFlags,al

; if the two display surfaces are not the same, overlap need not be found

; SI has pSDC and DI has pDDC .

	push	si
	push	di

	cmp	si,di			;are they the same device ?
	jz	same_surfaces		;so we may overlap
	mov	ax,wptr [si].lpPDevice	;pointer to the surface descriptor
	cmp	ax,wptr [di].lpPDevice	;same as destination
	jne	overlap_determined	;surfaces are differnt.
	mov	ax,wptr [si].lpPDevice+2;comapare segments
	cmp	ax,wptr [di].lpPDevice+2
	jne	overlap_determined	;they do not overlap

; we are on the same surface. Set the overlap flag if rectangles do overlap
	
same_surfaces:

; when ever we jump to no_overlap case we will ensure that carry is reset

	mov	ax,sRect.left		;left of source
	cmp	ax,dRect.right		;compares with right of destination
	jae	overlap_determined	;no overlap
	mov	ax,dRect.left		;left of destination
	cmp	ax,sRect.right		;compares with right of source
	jae	overlap_determined	;no overlap
	mov	ax,sRect.top		;top of source
	cmp	ax,dRect.bottom		;with bottom of destination
	ja	overlap_determined	;no overlap
	mov	ax,dRect.top		;top of destination
	cmp	ax,sRect.bottom		;compares with bottom of source
	ja	overlap_determined	;no overlap
	or	OpcodeFlags,OVERLAP	;the rectangles do overlap
overlap_determined:
	pop	di			;get back pointer to destination DC
	pop	si			;get back pointer to source DC


; if the source and destination are both physical devices, they must be the
; same device.

	mov	bl,OpcodeFlags		;load for tests below
	and	bl,11000000b		;mask of device flag bits
	.errnz	(SRC_IS_DEVICE - 10000000b)
	.errnz	(DST_IS_DEVICE - 01000000b)
	cmp	bl,11000000b
	jne	device_in_DC_ok

; handle to phsyical device must be equal

	mov	ax,[si].hPDevice	;handle to source device
	cmp	ax,[di].hPDevice	;handle to physical device
	njne	StretchBitBltErr	;error! devices can't be different

device_in_DC_ok:
	
; get the stretchblt mode and also set up the pointer to the destination 
; clip region into the State variable.

	mov	ax,[di].StretchBltMode

;----------------------------------------------------------------------------;
; Only modes 1 2 and 3 are valid, but the SetStretchBltMode call would accept;
; any mode and set it up, we do a table look up based on mode and want to be ;
; sure that we donot get passed an invalid mode, so we validate the mode here;
; and will choose WHITEONBLACK if mode is invalid.			     ;
;----------------------------------------------------------------------------;

	.errnz	(BLACKONWHITE - 1)
	.errnz	(WHITEONBLACK - 2)
	.errnz	(COLORONCOLOR - 3)

	cmp	ax,BLACKONWHITE		;is mode 1
	jl	invalid_mode		;unacceptable
	cmp	ax,COLORONCOLOR
	jle	mode_is_valid		;this i a valid mode
invalid_mode:
	mov	ax,WHITEONBLACK		;the default choice
mode_is_valid:
	mov	mode,ax
;----------------------------------------------------------------------------;
	mov	ax,[di].pRaoClip	;pointer to clip region
	mov	State.rgsPRgn,ax

;----------------------------------------------------------------------------;
; If the x and y extents of the source and destination rectangle differ by   ;
; nomore than one pel/scan, we will complete the job using upto 3 bitblts.   ;
; In this situation to stretch by one pel or scan we simply copy the left    ;
; edge or the bottom scan of the source again. To shrink, we copy one edge or;
; scan less.								     ;
;									     ;
; Steps:							             ;
;        if (diff (SrcXE,DstXE) <= 1 && diff (SrcYE,DstYE) <= 1)	     ;
;           {							             ;
;               x = min (SrcXE,DstXE) ;					     ;
;	        y = min (SrcYE,DstYE) ;				             ;
;               BitBlt (hDDC,DstX,DstY,x,y,hSDC,SrcX,SrcY,rop) ;             ;
;               if (DstXE > SrcXE)			 		     ;
;                   BitBlt(hDDC,DstX+x,DstY,1,y,hSDC,SrcX+x-1,SrcY,rop) ;    ;
;               if (DstYE > SrcYE)					     ;
;		   {							     ;
;		       BitBlt (hDDC,DstX,DstY+y,x,1,hSDC,SrcX,SrcY+y-1,rop) ;;
;		       if (DstXE > SrcXE)				     ;
;                         BitBlt (hDDC,DstX+x,DstY+y,1,1,hSDC,SrcX+x-1,      ;
;			         SrcY+y-1,rop) ;   		             ;
;		   }							     ;
;	     }							             ;
;									     ;
; Note: In case of a stretch by 1 in both x and y, we need to do an extra Blt;
; for the point at the bottom right hand corner. (We could have avoided this ;
; if we used hDDC for both source and destination DC for the Y stretch, but  ;
; we cannot do so because a rop code has been specified.		     ;
;									     ;
; we will only try to use this special cae if mirroring is not present.      ;
;----------------------------------------------------------------------------;

; test to see if we are doing mirroring

	test	OpcodeFlags,MIRROR_X + MIRROR_Y
	njnz	test_diff_of_1_fails	;cannot special case with blts

; test to see if x extents differ by 1 or less.

	mov	ax,SrcXE
	mov	bx,DstXE		;get the source and dest x extents
	mov	cx,ax			;assume source extent is smaller
	sub	ax,bx			;if equal, x satisfies test
	jz	check_difference_of_1_in_y
	add	ax,1			;if 0, then differnce was -1
	jz	check_difference_of_1_in_y
	sub	ax,2			;if 0, then differnce was 1
	njnz	test_diff_of_1_fails	;we cannot special case
	mov	cx,bx			;destination extent was smaller

check_difference_of_1_in_y:

	mov	ax,SrcYE
	mov	bx,DstYE		;get the source and dest y extents
	mov	dx,ax			;assume source extent is smaller
	sub	ax,bx			;if equal, y satisfies test
	jz	test_diff_of_1_succeeded;we can special case
	add	ax,1			;if 0, then differnce was -1
	jz	test_diff_of_1_succeeded;we can special case
	sub	ax,2			;if 0, then differnce was 1
	njnz	test_diff_of_1_fails	;we cannot special case
	mov	dx,bx			;destination extent was smaller

test_diff_of_1_succeeded:

	mov	si,cx			;si has min of x extents
	mov	di,dx			;di has min of y extents

; do a blt of the area common to the two rectangles

	cCall 	SimpleBitBlt,<hDDC,DstX,DstY,si,di,hSDC,SrcX,SrcY,rop>

; if we are stretching in X, copy the left edge of the source

	mov	ax,SrcXE
	cmp	ax,DstXE
	jae	test_1_blt_in_Y		;we donot stretch in x

; blt the left edge of the source on the left edge of the destination

	mov	ax,DstX
	add	ax,si			;position of left edge in destination
	mov	bx,SrcX
	add	bx,si
	dec	bx			;position of left edge in source
	mov	cx,1
	cCall	SimpleBitBlt,<hDDC,ax,DstY,cx,di,hSDC,bx,SrcY,rop>

; process Y

test_1_blt_in_Y:

	mov	ax,SrcYE
	cmp	ax,DstYE
	jae	special_cased_by_BLT_done

; blt the bottom scan of the source on the bottom scan of the destinatio

	mov	ax,DstY
	add	ax,di			;position of bottom edge in destination
	mov	bx,SrcY
	add	bx,di
	dec	bx			;position of bottom edge in source
	mov	cx,1
	cCall	SimpleBitBlt,<hDDC,DstX,ax,si,cx,hSDC,SrcX,bx,rop>
                                   
; if x was stretched, we need to fill in a dot.

	mov	ax,SrcXE
	cmp	ax,DstXE
	jae	special_cased_by_BLT_done

; blt the bottom right corner of the source, to the bottom right corner of dest

	mov	ax,DstX
	add	ax,si			;position of left edge in destination
	mov	bx,SrcX
	add	bx,si
	dec	bx			;position of left edge in source
	mov	cx,DstY
	add	cx,di			;position of bottom edge in destination
	mov	dx,SrcY
	add	dx,di
	dec	dx			;position of bottom edge in source
	mov	si,1
	cCall	SimpleBitBlt,<hDDC,ax,cx,si,si,hSDC,bx,dx,rop>

special_cased_by_BLT_done:
	jmp	StretchBltRet		;return code returned by BitBlt

test_diff_of_1_fails:
;----------------------------------------------------------------------------;

; 
; if the device can do a stretchblt on its own, let it do so.  if
; not, we will have to simulate
;

	mov	bx,[di].pPDeviceBlock
	test	[bx].dpRaster,RC_STRETCHBLT
	jz	full_stretchblt_simulation

	push	di
	smov	es,ss
	lea	di,State.rgsInterRect

	mov	ax,DstX			; destination rectangle
	stosw	
	mov	dx,DstY
	xchg	ax,dx
	stosw

	xchg	ax,dx
	add	ax,DstXE
	stosw
	xchg	ax,dx
	add	ax,DstYE
	stosw
	.errnz	rgsInterRect-rgsPRgn-2

	add	di,(SIZE RECT)		; skip over return rect
	.errnz	rgsRetRect-rgsInterRect-8

	mov	ax,WALKDOWN + WALKRIGHT
	stosw
	.errnz	rgsDirection-rgsRetRect-8

	xor	ax,ax
	stosw				; start at beginning
	.errnz	rgsScan-rgsDirection-2

	stosw				; dummy filler
	.errnz	rgsXInterval-rgsScan-2

	inc	ax
	stosw				; do the intersection
	.errnz	rgsDoIntersection-rgsXInterval-2

	pop	di			; source DC

device_stretch_loop:
	lea	ax,State
	farptr	lpRgnWalkState,ss,ax
	cCall	RgnWalk,<lpRgnWalkState>
	or	ax,ax
	jnz	device_stretchbltcall

	inc	ax
	jmp	StretchBltRet

device_stretchbltcall:
	
	push	[di].lpPDevice.sel	; destination PDevice
	push	[di].lpPDevice.off

	push	DstX			; destination rectangle
	push	DstY
	push	DstXE
	push	DstYE

	push	[si].lpPDevice.sel	; source PDevice
	push	[si].lpPDevice.off

	push	SrcX			; source rectangle
	push	SrcY
	push	SrcXE
	push	SrcYE

	push	rop.hi			; raster op
	push	rop.lo

	push	ds			; lp to physical brush
	push	[di].pPBrush

	push	ds			; lp to the draw mode
	lea	ax,[di].phDrwMode
	push	ax

	lea	ax,State.rgsRetRect
	push	ss			; lp to clipping rectangle
	push	ax

	mov	bx,[di].pLDevice
	cCall	[bx].OEMStretchBlt
	or	ax,ax		
	js	full_stretchblt_simulation  ; device can't do it. simulate
	jmp	device_stretch_loop


;----------------------------------------------------------------------------;
; we will special case mono stretch blt if all the following conditions hold ;
; good.									     ;
;      . no mirroring in x or y				             	     ;
;      . either the source or the destination is monochrome		     ;
;      . either the source is device or the source memory bitmap is not huge ;
;      . the size of the destination rectangle is not huge		     ;
;----------------------------------------------------------------------------;

full_stretchblt_simulation:
	mov	cl,OpcodeFlags		;get the flag byte
	test	cl,MIRROR_X		;mirroring in X ?
	njnz	cannot_special_case	
	test	cl,MIRROR_Y		;mirroring in Y ?
	njnz	cannot_special_case
	mov	al,cl			;get a copy of the flag
	and	al,SRC_IS_COLOR		;isolate source color flag
	shr	al,1			;bring it into position of DST_IS_COLOR
	.errnz	(SRC_IS_COLOR - 00100000b)
	.errnz	(DST_IS_COLOR - 00010000b)
	and	al,cl
	xor	al,DST_IS_COLOR		;now if al is 0 both were color
	or	al,al
	njz	cannot_special_case
	test	cl,SRC_IS_DEVICE
	jnz	test_size_of_destination	

; the source is a memory device so the selected BM should not be huge.

	mov	bx,[si].hBitmap		;get the handle to the bitmap descriptor
	mov	bx,[bx]			;get the pointer to the descriptor
	mov	ax,[bx].bmFlags		;get the bitmap flag
	test	ax,BITMAP_64K		;is it huge ?
	njnz	cannot_special_case	;cant special case

test_size_of_destination:
; source is < 64k, the destination size if DstXE and DstYE were to be the 
; dimensions of a bitmap should not exceed 64k

	mov	ax,DstXE		;destination x extent
	add	ax,15			;for word allignment
	shiftr	ax,3			;get no of bytes in source scan
	mul	DstYE			;mul by destination y extent
	njo	cannot_special_case	;size exceeds 64k

;----------------------------------------------------------------------------;
; we have a stretchblt involving mono bitmaps that can be special cased.     ;
;									     ;
; We definately need a buffer to hold the converted destination, but we even ;
; may need a shadow for the source.					     ;
;									     ;
; The source shadow will be needed if any of the following conditions hold:  ;
; 	. source is a device.						     ;
;       . source is a color bitmap					     ;
;       . souce and memory bitmaps are the same and they overlap.	     ;
;----------------------------------------------------------------------------;

; cl still has the OpcodeFlags byte.

	mov	ShadowNeeded,0		;assume no shadow is necessary
	xor	bx,bx			;assume no shadow is needed
	test	cl,SRC_IS_DEVICE	;is source a device ?
	jnz	mono_source_shadow_needed
	test	cl,SRC_IS_COLOR		;color bitmap ?
	jnz	mono_source_shadow_needed
	mov	ax,[si].hBitmap		;handle of source bitmap
	cmp	ax,[di].hBitmap		;same as handle of destination map ?
	jnz	no_mono_source_shadow	;shadow not necessary
	test	cl,OVERLAP		;rectangles overlap
	jz	no_mono_source_shadow

; a shadow for the source is necessary

mono_source_shadow_needed:

	mov	bx,1			;an extra scan to allocates
	mov	ShadowNeeded,bx		;save it

no_mono_source_shadow:



;----------------------------------------------------------------------------;
; we have to set up a shadow memory bitmap. The size of the map is:	     ;
; if (shadow is not necessary) size = (DstXE,DstYE).		             ;
; else size = (max(DstXE,SrcXE),max(DstYE,SrcYE) + 1)                        ;
;								             ;
; The souce shadow will be loaded at the bottom of the buffer and the source ;
; will be converted and stored from the top of the buffer. If not enough mem-;
; -ory is available we will band for the destinatio but this algorithm will  ;
; not band for the source shadow.					     ;
;----------------------------------------------------------------------------;

	maxintoax	SrcXE,DstXE	;the width of the bitmap
	mov	MonoWorkX,ax
	maxintoax	SrcYE,DstYE	;the height of the bitmap
	add	ax,ShadowNeeded		;extra scan for if source shadow 
	mov	MonoWorkY,ax

; get the handle of a mono DC

	mov	cl,OpcodeFlags
	mov	ax,hSDC			;the source DC
	test	cl,SRC_IS_COLOR		;is the source color
	jz	mono_DC_in_AX		;no
	mov	ax,hDDC			;the destination DC then has to be mono
mono_DC_in_AX:
	mov	MonoWorkDC,ax		;save it
	
mono_shadow_allocate:

; try to allocate shadow bitmap

	cCall	CreateCompatibleBitmap,<MonoWorkDC,MonoWorkX,MonoWorkY>
	or	ax,ax
	jnz	mono_work_allocated  	;handle of BM in AX

; this allocation failed. We have to reduce the number of scans. But if a
; source shadow has to be allocated, ensure that total source can be allocated

	mov	bx,ShadowNeeded	
	mov	ax,MonoWorkY
	or	bx,bx			;shadow present
	jnz	next_size_with_shadow	;yes

	shr	ax,1		
	adc	ax,0			;halve the allocation
	njz	StretchBitBltErr	;memory allocation failure
	mov	MonoWorkY,ax
	jmp	short mono_shadow_allocate

next_size_with_shadow:
	add	bx,SrcYE		;source Y extent
	cmp	ax,bx
	njbe	StretchBitBltErr	;could not allocate memory
	shr	ax,1
	adc	ax,0
	max_ax	bx 			;get the maximum of them two in ax
	mov	MonoWorkY,ax
	jmp	short mono_shadow_allocate

mono_work_allocated:
	mov	hMonoWorkBM,ax		;save the handle

; lock the bitmap and get a pointer to its structure

	cCall	LockBitmap,<ax>		;lock the bitmap
	mov	SEG_lpMonoWorkBM,dx
	mov	OFF_lpMonoWorkBM,ax	;save the pointer to its structure

; make the pointer to the phsyical device in the work BM same as that in the
; source device context

	les	di,lpMonoWorkBM
	push	es			;save
	mov	si,pSDC			;get the pointer to source DC
	mov	cl,OpcodeFlags		;get the opcode flags
	les	bx,[si].lpPDevice	;get the pointer to device or BM

; save the pointer to the sources device structure

	mov	SEG_lpSDevice,es
	mov	OFF_lpSDevice,bx

; if the source DC is a device DC then ES:BX does point to the device
; structure else it points to the memory bitmap structure and we will have
; to extract the associated device structure from the BM structure

	test	cl,SRC_IS_DEVICE	;is the source a device
	jnz	device_ptr_in_ES_BX	;yes, so have the pointer

; ES:DI points to a memory bitmap structure, so get the device associated
; from this structure

	les	bx,es:[bx].bmlpPDevice	;es:bx points to source device
device_ptr_in_es_bx:

; save the source device pointer into the appropriate field of the WorkBM

	mov	ax,es			;save segment of device structure
	pop	es			;es:di points to WorkBM structure
	mov	word ptr es:[di].bmlpPDevice,bx
	mov	word ptr es:[di].bmlpPDevice+2,ax

; if a source shadow is required, prepare it by blting the source rectangle
; at the bottom of the workbuffer.

	cmp	ShadowNeeded,0		;0 => no source shadow.
	jz	shadow_creation_end


; bitblt the source rectangle from the source device to the end of the
; buffer in the targer device. We shall call the BitBlt routine at the
; driver level.

	mov	si,pSDC			;get the source DC block pointer

; for shadowed source the source BM descriptor is the one that describes
; the work buffer.

	les	di,lpMonoWorkBM		;es:di points to the work BM descriptor
	mov	SEG_lpSDevice,es
	mov	OFF_lpSDevice,di

; push the parameters onto the stack

	push	SEG_lpMonoWorkBM  	;destination BM descriptor
	push	OFF_lpMonoWorkBM

	xor	bx,bx
	push	bx			;destination X origin is 0

	mov	ax,MonoWorkY		;number of scans allocated
	sub	ax,SrcYE		;will blt to bottom of buffer
	push	ax			;destination Y origin

	push	word ptr [si].lpPDevice+2
	push	word ptr [si].lpPDevice	;source BM descriptor

	push	SrcX			;source X origin
	push	SrcY			;source Y origin
	push	SrcXE			;source X extent
	push	SrcYE			;source Y extent

; the ROP code for this BLT is SRCCOPY = 00cc0020h

	mov	ax,0cch
	push	ax
	mov	ax,020h
	push	ax

; a brush is not going to be needed so push a NULL

       	push	bx
	push	bx			;push a long NULL for the brush

; if the source is COLOR then pass the drawmode of the source else of the
; destination.

	test	cl,SRC_IS_COLOR	
	jz	pass_dst_draw_mode	;no.

; pass in a long pointer to the source draw mode
	
	lea	ax,[si].phDrwMode	;get the offset to it
	push	ds
	push	ax
	jmp	short make_shadow_blt

pass_dst_draw_mode:
	
	mov	si,pDDC
	lea	ax,[di].phDrwMode
	push	ds
	push	ax

make_shadow_blt:

; get the address of the bitblt routine

	mov	di,[si].pLDevice	;get the pointer to the Device Block
	cCall	[di].OEMBitBlt

; the shadow has been created, the source is now in the shadow so modify
; it's parameters

	mov	SrcX,0			;source x origin is 0
	mov	ax,MonoWorkY		;the number of scans in the buffer
	sub	ax,SrcYE		;start scan number for src shadow
	mov	SrcY,ax			;new source Y origin

shadow_creation_end:

; now allocate a work buffer which can hold one scan of the source BM

	mov	ax,GLOBALMOVEABLE
	push	ax

	les	di,lpSDevice		;es:di points to source BM descriptor
	mov	ax,es:[di].ilBitmapOverhead.bmWidthBytes

; in the MonoStretchBlt convert loop we access a freh byte and then check to see
; whether we have completed a loop or not, this would GP in protected mode
; so we will allocate a byte extra

	inc	ax			;to avoid last byte access problem
	xor	dx,dx

	push	dx
	push	ax

	cCall	GlobalAlloc
	or	ax,ax			;get the handle to the work space
	njz	StretchBitBltErr	;no memory
	mov	hWorkSpace,ax

; lock and get a pointer to the work space

	cCall	GlobalLock,<ax>
	mov	SEG_lpWorkSpace,dx
	mov	OFF_lpWorkSpace,ax
	or	ax,dx			;could not lock ?
	njz	StretchBitBltErr	;will not proceed
	
; now the actual loop starts

	xor	bx,bx			;number of destination scans done = 0
	mov	Mono_i,bx		;value of i

; set up the directions for the traversal of the region

	mov	State.rgsDirection,WALKDOWN+WALKRIGHT
	mov	State.rgsDoIntersection,1;want intersection


mono_scan_convert:

; calculate the number of scans we can do in this pass	

; The size of the buffer that is available is MonoWorkY - SrcYE. However if
; 'i' destination scans have been converted the 'i*SrcYE/DstYE' scans can also
; be used from the top of the source shadow part in the buffer.

	mov	ax,MonoWorkY		;assume whole of buffer can be used
	cmp	ShadowNeeded,0		
	jz	use_full_mono_buffer	;use the total buffer

; if the buffer size 1 more than DstYE then also we can use the total buffer

	push	ax
	dec	ax
	cmp	ax,DstYE
	pop	ax			;restore buffer size
	jge	use_full_mono_buffer	

; we have to select the maximum posible band out of the buffer

	sub	ax,SrcYE		;leave aside the source buffer part

; now add in the number of scans in the source shadow that already have been
; converted.

	mov	bx,Mono_i		;no of scans already converted
	xchg	ax,bx			;ax now has scans converted
	mul	SrcYE			; i * SrcYE
	xor	dx,dx
	div	DstYE			;ax gets quotient, forget remainder
	add	ax,bx			;ax has no of scans to use

use_full_mono_buffer:
	mov	MonoBandSize,ax		;band size for this pass


; initialize the region state variable for region walk

	mov	State.rgsScan,0		;for the first walk
	mov	ax,DstY			;Y origin in destination
	add	ax,Mono_i		;'i' scans have already been converted
	mov	State.rgsInterRect.top,ax
	add	ax,MonoBandSize		;height of intersecting rectangle

; the bottom should not go past the end of the actual rectangle

	mov	cx,DstY
	add	cx,DstYE		;actual bottom of the destination rect
	min_ax	cx			;get minimum of ax and cx
	mov	State.rgsInterRect.bottom,ax

; initialize the variable to hold the last scans seen.

mono_scan_rgn_walk:
	xor	ax,ax
	mov	LastYTop,ax
	mov	LastYBottom,ax

; reapeatedly walk the clipping region and as long as the walk returns a
; rectangle. StretchBlt it.

	lea	di,State		;the address of the state variable
	farPtr	lpRgnWalkState,ss,di	;make a long pointer
	cCall	RgnWalk,<lpRgnWalkState>;do one walk
	or	ax,ax			;check for intersection
	njz	do_next_mono_band	;this band is done.

; we always do the stretchblt for complete scans in the band and then let
; the subsequent BitBlt call do the clipping in X, so if the return rectangle
; has the same Y scan positions as the last walk but differs only in X we
; need not do the stretchblt of the rectangle again - it is already in the
; work buffer and BitBlt will take out the the rectangle returned

	mov	ax,State.rgsRetRect.top	;top of the intersecting rectangle
	mov	bx,State.rgsRetRect.bottom

	sub	bx,ax			; the band size is only as big
	mov	MonoBandSize,bx		; as the rectangle RgnWalk gave us

	mov	bx,State.rgsRetRect.bottom
	cmp	ax,LastYTop		;compare with last top
	jnz	new_mono_rect
	cmp	bx,LastYbottom
	jz	mono_bitblt_the_band	;we just need to do a bitblt

new_mono_rect:
	mov	LastYTop,ax
	mov	LastYBottom,bx		;will become last scans for next pass

; now call the special case MonoStretchBlt to do the job.

	sub	ax,DstY			;no of scans in band portion of Dst
	sub	bx,DstY
	dec	bx			;last scan to convert in the destination
	
	arg	SrcX			;source X origin
	arg	SrcY			;source Y origin
	arg	SrcXE			;source X extent
	arg	SrcYE			;source Y extent
	arg	DstXE			;destination X extent
	arg	DstYE			;destination Y extent
	arg	ax			;no of scans in destintion band
	arg	bx			;last y scan in destination
	arg	lpSDevice		;src BM descriptor
	arg	lpMonoWorkBM		;Dst work buffer BM desriptor
	arg	mode			;shrink mode
	arg	lpWorkSpace		;area to hold one source scan
	cCall	MonoStretchBlt		;do the stretchblt into work buffer

mono_bitblt_the_band:

; the rectangle returned by the RegionWalk has been stretchBlted to the work 
; buffer - now BitBlt it onto the actual destination.

	mov	di,pDDC			;destination DC block pointer

; push BitBlt parameters

	push	wptr [di].lpPDevice+2	;segment of DST BM descriptor
	push	wptr [di].lpPDevice	;and it's offset

	push	State.rgsRetRect.left	;x origin of destination
	push	State.rgsRetRect.top	;y origin of destination
	push	SEG_lpMonoWorkBM	;source BM desriptor
	push	OFF_lpMonoWorkBM

	mov	ax,State.rgsRetRect.left
	sub	ax,DstX			
	push	ax			;x origin of source
	xor	ax,ax
	push	ax			;y origin of source always 0
	mov	ax,State.rgsRetRect.right
	sub	ax,State.rgsRetRect.left;source x extent
	push	ax
	mov	ax,State.rgsRetRect.bottom
	sub	ax,State.rgsRetRect.top	;source y extent
	push	ax
	push	SEG_rop			;desired rop
	push	OFF_rop

; next param is a long pointer to a physical brush structure

	push	ds
	push	[di].pPBrush

; final parameter is a long pointer to the draw mode structure

	push	ds
	lea	si,[di].phDrwMode	;get the address, it resides in DC
	push	si

; now call the BitBlt routine

	mov	si,[di].pLDevice	;get the pointer to the thunk block
	cCall	[si].OEMBitBlt

do_next_mono_band:

; we have completed one more band. If any more scans are left over for the
; destination we have to redo it till all are done.
	
	mov	ax,Mono_i		;no of scan done before this pass
	add	ax,MonoBandSize		;no of Scans done now
	mov	Mono_i,ax		;no of scans done till now
	cmp	ax,DstYE		
	njl	mono_scan_rgn_walk	;we still have to do.

; we are done but now add the rectangle to the dirty region for the DC and
; set the dirtybit on.

	push	pDDC			;destination DC block pointer
	push	wptr dRect.left		;pass in rectangle parameters
	push	wptr dRect.top
	push	wptr dRect.right
	push	wptr dRect.bottom
	cCall	LVBUnion

; finally delete the Work Buffers

	cCall	UnlockBitmap,<hMonoWorkBM>
	cCall	DeleteObject,<hMonoWorkBM>
	cCall	GlobalUnlock,<hWorkSpace>
	cCall	GlobalFree,<hWorkSpace>

	mov	ax,1			;show success
	jmp	StretchBltRet

cannot_special_case:

	mov	AllocFlags,0		;reset flag bits
;----------------------------------------------------------------------------;
; It is posiible that we have come here bwcause of mirroring.		     ;
; At this point, reorder the source and destination rectangles .             ;
;----------------------------------------------------------------------------;


; get the PDevice pointer of the actual source and save in BitBlt param block

	mov	si,pSDC			;source DC block pointer
	mov	ax,wptr [si].lpPDevice
	mov	dx,wptr [si].lpPDevice+2
	mov	wptr SSBBP.bbp_lpSrcPD,ax
	mov	wptr SSBBP.bbp_lpSrcPD+2,dx

; set the rop code in the BitBlt parameter block for the src-shadow Blt to
; SRC copy and set the Brush pointer to Null here.

	mov	ax,0cch
	mov	wptr SSBBP.bbp_rop+2,ax
	mov	ax,020h
	mov	wptr SSBBP.bbp_rop,ax

; set the brush pointer to null.

	mov	wptr SSBBP.bbp_lpBrush,0
	mov	wptr SSBBP.bbp_lpBrush+2,0

; set the draw mode structure ptr to point to the structure for the source

	lea	ax,[si].phDrwMode	;near pointer to draw mode
	mov	wptr SSBBP.bbp_lpDrwMode,ax
	mov	wptr SSBBP.bbp_lpDrwMode+2,ds

; set up the DstPD pointer, pointer to the brush and the drawmode and the 
; final rop in the shadow to dst blt parameter block.

	mov	si,pDDC			;pointer to the destination DC block
	mov	ax,wptr [si].lpPDevice
	mov	dx,wptr [si].lpPDevice+2
	mov	wptr DSBBP.bbp_lpDstPD,ax
	mov	wptr DSBBP.bbp_lpDstPD+2,dx

; set the rop code.	

	mov	ax,SEG_rop
	mov	wptr DSBBP.bbp_rop+2,ax
	mov	ax,OFF_rop
	mov	wptr DSBBP.bbp_rop,ax

; set the pointer to the brush.

	mov	ax,[si].pPBrush		;near pointer to the brush
	mov	wptr DSBBP.bbp_lpBrush,ax
	mov	wptr DSBBP.bbp_lpBrush+2,ds

; and set the pointer to the destinations draw mode structure

	lea	ax,[si].phDrwMode	;near pointer to draw mode
	mov	wptr DSBBP.bbp_lpDrwMode,ax
	mov	wptr DSBBP.bbp_lpDrwMode+2,ds


;----------------------------------------------------------------------------;
; This is the portion for the general purpose StretchBltCode. The steps to be;
; followed are:								     ;
;		1.  Create a source shadow and blt the source rectangle to   ;
;		    (0,0) of this source shadow. The source shadow is not    ;
;		    needed if SrcXE = width of source map.		     ;
;									     ;
;		2.  Create a shadow for the destination map.		     ;
;									     ;
;		3.  Create a work buffer and 'GetDIB' the source rectangle   ;
;		    into the work buffers top part (remember GetDIB inverts  ;
;		    the rectangle in Y.					     ;
;									     ;
;		4.  StretchBlt the rectangle in the work buffer.	     ;
;		    						             ;
;		5.  'SetDIB' the stretched bits into the destination shadow. ;
;									     ;
;	 	6.  Find out all the intersections of the destination shadow ;
;  		    with  clipping region and BitBlt them to the actual      ;
;		    destination.					     ;
;----------------------------------------------------------------------------;


;----------------------------------------------------------------------------;
; Calculate XDDAProc and initial X error term.				     ;
;									     ;
; BX = SXExt, DX = DXExt						     ;
;----------------------------------------------------------------------------;
	mov	bx,SrcXE		;source X extent
	mov	dx,DstXE		;destination X extent
	cmp	bx,dx
	jge	ebb_source_major	       
	xchg	bx,dx			;get the major x extent

; get the address of the routine which runs the X dda.

	mov	di,nresOFFSET DMajorAscendDDA
	test	OpcodeFlags,MIRROR_X	;are we going to mirror the rect in X?
	jz	ebb_have_dda_proc	;no
	mov	di,nresOFFSET DMajorDescendDDA
	jmp	short ebb_have_dda_proc

; the operation is a shrink in X and the source has the major x

ebb_source_major:
	mov	di,nresOFFSET SMajorAscendDDA
	test	OpcodeFlags,MIRROR_X
	jz	ebb_have_dda_proc
	mov	di,nresOFFSET SMajorDescendDDA
ebb_have_dda_proc:
	mov	XDDAProc,di		;save address of X DDA proc
	shr	dx,1			;Initial error = MajExt - MinExt/2
	neg	dx
	add	bx,dx
	mov	XErrorTerm,bx		;save the intial X error

;----------------------------------------------------------------------------;
; Calculate initial Y error term.					     ;
;----------------------------------------------------------------------------;
	mov	cx,SrcYE		;source Y extent
	mov	ax,DstYE		;destination Y extent
	mov	dx,ax                   ;Save these
	mov	bx,cx
	cmp	cx,ax			;find out which is major in y
	jbe	ebb_y_stretch
	xchg	ax,cx			;get the major extent in ax
ebb_y_stretch:
	shr	cx,1			;Initial error = MajExt - MinExt/2
	neg	cx
	add	ax,cx
	mov	YErrorTerm,ax		;save initial y error term

;----------------------------------------------------------------------------;
; When allocation of shadow memory fails for a particular size of source, we ;
; try to allocate half of it and take the ceiling of the division by 2.      ;
; Corresponding to this smaller allocation we also have to do a half alloc.  ;
; for the destintion. On the source we do a SHR ..,1 and ADC ..,0 but corres-;
; -ponding to the addition of the carry (1 scan) we have to add DstYE/SrcYE  ;
; scans for the destination. This value will be kept in the var DVRoundUp    ;
;----------------------------------------------------------------------------;

	xor	ax,ax			;assume round up = 0
	cmp	bx,dx			;BX = SrcYE, DX = DstYE

; the round up value will be zero if DstYE > SrcYE

	ja	ebb_have_roundup
	xchg	ax,dx			;get DstYE in AX
	div	bx			;get DstYE/SrcYE ratio

ebb_have_roundup:
	inc	ax
	mov	DVRoundUp,ax

;----------------------------------------------------------------------------;
; Figure out what the transfer pel is going to be in the DIB format.         ;
; we will select a format which is atleast as informative as the greater of  ;
; the two formats. We also will set up CX as follows:			     ;
;
;*** NO need to maximize bitcount.  use the format of the source DC
;!!! would we be OK minimizing the bitcount?
;									     ;
;	CH = bits per pel for DIBs (1,4,8 04 24).			     ;
;       CL = 0 if 1 bits per pel (CH = 1)				     ;
;	   = 2 if 4 bits per pel (CH = 4)				     ;
;	   = 3 if 8 or 24 bits per pel (CH = 8 or CH = 24).		     ;
;									     ;
;----------------------------------------------------------------------------;


get_DIB_format:

	mov	si,pSDC			;pointer to source DC block
	xor	ah,ah
	mov	al,[si].dcPlanes	;number of planes in source
	mul	[si].dcBitsPixel	;number of bits per pixel

	mov	cx,0100h		;assume 1 bits per pel.
	cmp	ax,1			;is max format value = 1
	je	ebb_have_shadow_format	;yes DIB format = 1 bits per pel
	mov	cx,0402h		;assume 4 bits per pel
	cmp	ax,4			;is max format value <= 4 but > 1
	jbe	ebb_have_shadow_format	;yes. DIB format = 4 bits per pel
	mov	cx,0803h		;assume 8 bits per pel
	cmp	ax,8			;is max format value <= 8 but > 4
	jbe	ebb_have_shadow_format	;yes. DIB format = 8 bits per pel
	mov	cx,1801h		;DIB format will be 24 bits per pel

ebb_have_shadow_format:
	mov	bl,cl			; get the bitcount ID
	mov	ax,mode			;get the stretchblt mode
	mov	bh,al			;the style is in the low byte 
	dec	bh			;make AND=0, OR=1 and IGNORE=2
	.errnz	(BLACKONWHITE - 1)
	.errnz	(WHITEONBLACK - 2)
	.errnz	(COLORONCOLOR - 3)

	and	bh,00000011b		;Only leave 2 bits at end
	add	bh,bh
	add	bh,bh			;transfer info to D3,D2
	or	bl,bh			;D1,D0 has Bits/pel code
	xor	bh,bh			;zeroize hight byte
	add	bx,bx			;will index into a word table
	mov	ax,TransferPelProcTable[bx]
	mov	TransferPelProc,ax	;have the correct trasfer proc address


;----------------------------------------------------------------------------;
; Set up an InfoTable.	If the shadow has 1, 4, or 24 bit pixels, use        ;
; the one in our frame (we just need a header for the case of 24 bit	     ;
; pixels).  If it has 8 bit pixels, allocate one.			     ;
;----------------------------------------------------------------------------;

	lea	ax,DIBInfo   		;address of the INFO header in stack
	mov	OFF_lpDIBInfo,ax	;set up a long pointer to it
	mov	SEG_lpDIBInfo,ss
	cmp	ch,8			;is it 8 bits / pel ?
	jne	ebb_have_info_table	;no so we don't need to alloc header

; we have to allocate a DIB info header for 8 bits / pel
	
	push	cx			;save DIB format information
	mov	ax,SIZE BitmapInfoHeader + ((SIZE RGBQuad) * 256)
	xor	dx,dx

	mov	bx,GLOBALMOVEABLE
	push	bx
	push	dx			;dx:ax is required size
	push	ax
	cCall	GlobalAlloc		;try to allocate memory
	pop	cx			;get back DIB format
	or	ax,ax			;success
	njz	StretchBitBltDeAlloc	;cannot proceed, low on memory

; we have allocated the INFO block.

	mov	hDIBInfo,ax		;save handle to memory
	or	AllocFlags,MADE_INFOTABLE

; loct the memory and get back a long pointer to it.

	push	cx			;save DIB format
	push	ax			;pass the handle
	cCall	GlobalLock		;lock the buffer
	mov	SEG_lpDIBInfo,dx
	mov	OFF_lpDIBInfo,ax	;save the long pointer
	pop	cx			;get back DIB format
	or	ax,dx			;NULL pointer passed back
	njz	StretchBitBltDeAlloc	;should never happen

ebb_have_info_table:
; set the the field in the BITMAPINFO table

	les	si,lpDIBInfo   		;ES:SI points to the Info table
	assumes es,nothing

	xor	ax,ax

	mov	wptr es:[si].biSize.lo,(size BitmapInfoHeader) 
	mov	wptr es:[si].biSize.hi,ax

	push	cx

	lea	di,[si].biCompression
	mov	cx,((SIZE BitmapInfoHeader)-biCompression)/2
	rep	stosw			; zero out rest of fields

	pop	cx

	mov	al,ch			;the number of bits / pel
	xor	ah,ah
	mov	es:[si].biBitCount,ax
	mov	es:[si].biPlanes,1	;set number of planes as 1

; the other fields in the header will be set up once we know the size of the
; map.

;----------------------------------------------------------------------------;
; get the scan sizes of the source and destination DIBs			     ;
;----------------------------------------------------------------------------;

	mov	bx,DstXE		;destination DIB pel extent
	shl	bx,cl			;cl has code for bits/pel
	cmp	ch,24			;ch has bits per pel
	jne	ebb_have_d_pels
	mov	dx,bx
	add	dx,dx
	add	bx,dx			;multiply by 3

ebb_have_d_pels:			
	add	bx,31			;for DWORD allignment
	shiftr	bx,3			;get number of bytes
	and	bl,11111100b
	mov	DScanSize,bx		;this is the destination DIB scan size

; now do the calculations for the source DIB

	mov	bx,SrcXE		;source DIB pel extent
	shl	bx,cl			;cl has code for bpp (1-0,24-1,4-2,8-3)
	cmp	ch,24			;ch has bits per pel (bpp)
	jne	ebb_have_s_pels
	mov	dx,bx
	add	dx,dx
	add	bx,dx			;multiply extent by 3 for 24 bpp

ebb_have_s_pels:
	add	bx,31			;for DWORD allignment
	shiftr	bx,3			;get number of bits
	and	bl,11111100b
	mov	SScanSize,bx		;source DIB scan size

;----------------------------------------------------------------------------;
; See about creating a source shadow bitmap				     ;
;----------------------------------------------------------------------------;

ebb_need_source_shadow:
	mov	SShadowYStart,0

; create a DC compatible to the source dc  and one for the target dc

	cCall	CreateCompatibleDC,<hSDC>
	or	ax,ax			;check for error
	njz	StretchBitBltDeAlloc	;can't proceed

; set the shadow DC creation bit on

	or	AllocFlags,MADE_SSHADOWDC
	mov	SShadowDC,ax		;save DC

; create one compatible to destination DC
	cCall	CreateCompatibleDC,<hDDC>
	or	ax,ax			;check for error
	njz	StretchBitBltDeAlloc	;can't proceed

; set the shadow DC creation bit on

	or	AllocFlags,MADE_DSHADOWDC
	mov	DShadowDC,ax		;save DC


;----------------------------------------------------------------------------;
; We have to see how big of a source shadow bitmap we can allocate.	     ;
; The only reasonable sizes are all 1/2, 1/3, 1/4, etc.  For efficiency	     ;
; we'll try just 1, 1/2, 1/4, 1/8, etc.  (We can use the extra space	     ;
; for the buffer and dest shadow anyway).  If we can't even allocate	     ;
; a source shadow bitmap corresponding to one dest scan, we return an	     ;
; error.								     ;
;									     ;
; The shadow will be created in the same format as the source surface.	     ;
;----------------------------------------------------------------------------;

	mov	si,SrcYE
	mov	di,DstYE
	mov	ax,hSDC			;handle for source DC
	mov	ShadowDC,ax		;used for creation  of shadow

create_source_shadow:
	xor	ax,ax
	mov	bx,SrcXE
	mov	ShadowWidth,bx		;required width of map
	mov	ShadowHeight,si		;save width and height
	call	ebb_create_bitmap	;create a compatible shadow BM
	jnc	created_source_shadow	;source shadow created

source_shadow_too_big:
	test	OpcodeFlags,OVERLAP	;full shadow required for overlaps
	jnz	cant_create_source_shadow
	shr	si,1			;try half allocation
	jz	cant_create_source_shadow
	adc	si,0			;take ceiling of half
	shr	di,1			;half destination as well
	jz	cant_create_source_shadow
	adc	di,DVRoundUp		;round up destination
	jmp	create_source_shadow

; If we get here we don't even have enough memory to do one source or dest
; scan, or one scan requires more than 64k.  Return an out-of-memory error.

cant_create_source_shadow:
	jmp	StretchBitBltErr

created_source_shadow:
	or	AllocFlags,MADE_SSHADOWBM
	mov	SShadowBM,ax		 ;handle of shadow BM
	mov	SShadowV,si		 ;save source shadow height
	mov	DestV,di		 ;and corresponding ht of dst shadow
ebb_have_source_shadow:


;----------------------------------------------------------------------------;
; Here SI = SShadowV and DI = DestV					     ;
;									     ;
; At this point I have a source shadow (possibly the original source	     ;
; bitmap).  Now I need to allocate my work buffer and get the bitmap	     ;
; bits.									     ;
;									     ;
; The size of the work buffer is calculated as follows:			     ;
;									     ;
;   if (y mirroring is being done)					     ;
;	Size=SScanSize*WorkSV+DScanSize*WorkDV;	      ---- (A)		     ;
;   else								     ;
;	/* changed 11/27/89 */
;	Size=max(SScanSize,DScanSize)*(max(WorkSV,WorkDV) + 1);
;									     ;
; where WorkSV and WorkDV are varied until the allocation succeeds.	     ;
;									     ;
; SI = WorkSV, DI = WorkDV						     ;
;									     ;
; Note: If no Y mirroring is being done we need to allocate much less memory ;
;       because while we are stretching/shrinking the DIB we can use the     ;
;       portion occupied by the source scans that have already been converted;
;       for storing the destination scans. But there is another angle to this;
;		For the AND and OR rop codes, we need to initialize the area ;
;               occupied by each destination scan to either all 1's or all 0s;
;		But use the converted portion of the source buffer for the   ;
;		destination, then we will have to do the initialization of   ;
;		scans while running the DDA and this would be slow. Where as ;
;		if the source and destination buffers are disjoint, then we  ;
;		can initialize the complete destination buffer in one shot   ;
;		even before the DDA starts.				     ;
; 	Thus even if we have no Y mirroring, we will allocate buffer acc. to ;
;	eqn. (A) above except for COLORONCOLOR rops which do not need any    ;
;	initialization and hence can use overlapping buffers.		     ;
;									     ;
;----------------------------------------------------------------------------;

create_work:
	mov	ax,SScanSize
	mov	bx,DScanSize
	push	ax			;save
	max_ax	bx			;get max of the two scan sizes
	mov	cx,ax			;save in cx
	pop	ax			;restore source scan size
	mul	si
	jo	work_too_big		;Can't allocate > 64k
	mov	WorkSSize,ax		;Save for later
	xchg	ax,bx
	mul	di
	jo	work_too_big		;Can't allocate > 64k
	mov	WorkDSize,ax		;Save for later
	test	OpcodeFlags,MIRROR_Y
	jnz	need_big_work
	cmp	mode,COLORONCOLOR
	jne	need_big_work

	mov	ax,si
	max_ax	di			; AX = max Y
	inc	ax			; add in an extra scan's worth
	mul	cx			; max X * max Y
	jo	work_too_big		;Can't allocate > 64k
	jmp	short have_work_size

need_big_work:
	add	ax,bx
	jc	work_too_big		;Can't allocate > 64k

have_work_size:
	mov	WorkSize,ax
	inc	ax			;Avoid last byte problems

;----------------------------------------------------------------------------;
; allocate the work buffer and get back a long pointer to it.		     ;
;----------------------------------------------------------------------------;
	
	mov	bx,GLOBALMOVEABLE
	push	bx
	xor	dx,dx			;will allocate < 64k anyways
	push	dx
	push	ax
	cCall	GlobalAlloc		;try to allocate work buffer
	or	ax,ax
	jnz	have_work		;we could allocate

; this size for the work buffer was too big. Try next size

work_too_big:
	test	OpcodeFlags,OVERLAP
	jz	try_smaller_work
	test	AllocFlags,MADE_SSHADOWBM
	jnz	try_smaller_work

;----------------------------------------------------------------------------;
; This is an overlap case and we're using the original bitmap.  We can't     ;
; batch in this case.  Return the out-of-memory error from DosAllocSeg.	     ;
;----------------------------------------------------------------------------;

	jmp	StretchBitBltErr

try_smaller_work:
	shr	si,1			;next size is half
	jz	cant_create_work
	adc	si,0			;round up to one more scan
	shr	di,1			;next size is half
	jz	cant_create_work
	adc	di,DVRoundUp		;round up proportionally
	jmp	create_work

cant_create_work:
	test	AllocFlags,MADE_SSHADOWBM
	njz	StretchBitBltDeAlloc

; delete the shadow memory bitmap

	cCall	DeleteObject,<SShadowBM>
	and	AllocFlags,not MADE_SSHADOWBM
	mov	si,SShadowV
	mov	di,DestV
	jmp	source_shadow_too_big	;retry the next size for source shadow

have_work:
	mov	hWork,ax		;save handle to work
	or	AllocFlags,MADE_WORK
      	mov	WorkSV,si
	mov	WorkDV,di

;-----------------------------------------------------------------------;
; DI = DShadowV
;-----------------------------------------------------------------------;

	mov	ax,hDDC			; assume no special mono-mapping

; there is a special case here.  if the source is a monochrome bitmap,
; we want the destination shadow to be monochrome as well to preserve
; foreground/background coloring

	mov	bx,pSDC
	cmp	word ptr [bx].dcPlanes,0101h
	.errnz	dcBitsPixel-dcPlanes-1
	jne	shadow_dc_chosen	; not monochrome.
	mov	ax,hSDC			; force mono shadow dest

shadow_dc_chosen:
	mov	ShadowDC,ax		;use this for shadow creation
create_dest_shadow:
	xor	ax,ax
	mov	bx,DstXE
	mov	ShadowWidth,bx	     	;width of shadow BM
	mov	ShadowHeight,di		;height of the shadow BM
	call	ebb_create_bitmap	;create the shadow
	jnc	created_dest_shadow

dest_shadow_too_big:
	shr	di,1			;try half the size
	jz	cant_create_dest_shadow	
	adc	di,0			;This one doesn't have to use integral
	jmp	create_dest_shadow	;  number of stretched source scans

cant_create_dest_shadow:
	cCall	GlobalFree,<hWork>	;deallocate the work buffer
	mov	si,WorkSV		;load back the last sizes tried
	mov	di,WorkDV
	jmp	work_too_big		;try to create a smaller work buffer

created_dest_shadow:
	or	AllocFlags,MADE_DSHADOWBM
	mov	DShadowBM,ax
	mov	DShadowV,di		;Save dest shadow height


;----------------------------------------------------------------------------;
; Everything's all allocated.  Select the source bitmap into the shadow DC.  ;
;----------------------------------------------------------------------------;

;initialize few variables

	xor	ax,ax
	mov	SDoneV,ax
	mov	DDoneV,ax		;no source or destinations scans done

; lock the work BM and get a selector for it.

	cCall	GlobalLock,<hWork>	;lock the work

; This returns a long pointer in DX:AX. But we know that GlobalAlloc for 
; GMEM_FIXED always allocates a complete segment. So we will assume the segment
; to be zero and just use the segment selector.

	mov	WorkSel,dx		;the work buffer selector

	test	AllocFlags,MADE_SSHADOWBM
	jnz	get_info_from_sshadow	;we did allocate a source shadow

; we dont't have a source shadow. So the actual source will be posing as a
; shadow.

	mov	ax,SrcYE		;height of source rectangle
	mov	SShadowBatchV,ax	;source poses as complete shadow
	jmp	shadow_dc_for_destination

get_info_from_sshadow:

; we have a source shadow. So the source rect has to blt'ed to the shadow 
; and then we will be using the shadow.
; now select the source shadow BM into the ShadowBM and get a pointer to the
; PDevice for the shadow DC.

	cCall	SelectObject,<SShadowDC,SShadowBM>
	mov	SShadowBMOld,ax		;save original BM

; now get the pointer to shadowDC's device block and then to its PDevice

	mov	si,SShadowDC		;the shadowDC
	mov	si,[si]			;pointer to shadowDC's DC block
	mov	pSSDC,si		;save it

; save a pinter to the shadow DC BM descriptor in the BitBlt parameter block

	mov	ax,wptr [si].lpPDevice
	mov	wptr SSBBP.bbp_lpDstPD,ax
	mov	ax,wptr [si].lpPDevice+2
	mov	wptr SSBBP.bbp_lpDstPD+2,ax


shadow_dc_for_destination:

	cCall	SelectObject,<DShadowDC,DShadowBM>
	mov	DShadowBMOld,ax		;save original BM

; now get the pointer to shadowDC's device block and then to its PDevice

	mov	si,DShadowDC		;the shadowDC
	mov	si,[si]			;pointer to shadowDC's DC block
	mov	pDSDC,si		;save it

; save a pinter to the shadow DC BM descriptor in the BitBlt parameter block

	mov	ax,wptr [si].lpPDevice
	mov	wptr DSBBP.bbp_lpSrcPD,ax
	mov	ax,wptr [si].lpPDevice+2
	mov	wptr DSBBP.bbp_lpSrcPD+2,ax

; create a shadow DC for the destination and select in the dest shadow BM
; into it.

get_next_source_batch:

;----------------------------------------------------------------------------;
; We have a source bitmap (and a DC), and a source shadow DC and a bitmap    ;
; Blt the next batch of y scans from the source to the source shadow.        ;
;----------------------------------------------------------------------------;


	mov	bx,sDoneV		;batch size already done
	mov	ax,sRect.top		;top of the source rectangle
	add	ax,bx			;skip past the batch already done

; save as the Y origin in the BitBlt parameter block

	mov	SSBBP.bbp_SrcY,ax	;source Y origin for src-shadow blt

; set the Y extent of the src-shadow blt

	mov	ax,SrcYE
	sub	ax,bx			;portion of the source left
	min_ax	SShadowV		;compare with height of shadow
	mov	SShadowBatchV,ax	;the batch size in use
	mov	SSBBP.bbp_SrcYE,ax	;source extent of blt

; now Blt the batch to the source shadow.

	MakeBitBlt pSDC, SSBBP		;this macro does the blt
	or	ax,ax			;test for success of blt
	njz	StretchBitBltDeAlloc	;could not blt source batch

have_source_batch:
	mov	SShadowDoneV,0		;no of scans done from source shadow

get_next_work_batch:

; GetDIB from the source shadow to the top part of the work buffer.


;----------------------------------------------------------------------------;
; We will make the DIB calls at GDI's level rather than the drivers level    ;
; because some drivers, like printer drivers, do not support DIBs and GDI    ;
; would do a simulation.						     ;
;----------------------------------------------------------------------------;

; deselect the source shadow BM from the shadow DC.

	cCall	SelectObject,<SShadowDC,SShadowBMOld>

; start pushing the parameters. First the source shadow DC & bitmap

	push	hSDC
	push	SShadowBM		;the bitmap handle

; the start scan is SShadowDoneV

	push	SShadowDoneV		;this many scans has already been done

; the number of scans is the size of the sources part

	mov	di,SShadowV  		;number of scans in sources shadow
	sub	di,SShadowDoneV		;number of scans already done
	xchg	ax,di
	min_ax	WorkSV			;should not exceed no allocated in buf
	xchg	ax,di
	mov	WorkBatchSV,di		;the no of scans to GetDIB
	push	WorkBatchSV

; push the long pointer to the start of the work buffer.

	push	WorkSel			;the segment
	xor	ax,ax
	push	ax			;the offset

; push the address of the header table

	push	SEG_lpDIBInfo
	push	OFF_lpDIBInfo

	push	wUsage

; set up the extents of the source DIB in the DIB info header.

	les	di,lpDIBInfo		;the info block
	mov	cx,SrcXE		;x extent is same as source
	mov	es:[di].biWidth.lo,cx	;set width of DIB
	mov	es:[di].biWidth.hi,ax	;set width of DIB
	mov	cx,SShadowV		;height of source shadow
	mov	es:[di].biHeight.lo,cx	
	mov	es:[di].biHeight.hi,ax	

; now do the GetDIB call

	cCall	GetDIBits		;do the call at GDI's level
	push	ax			;save the return code

; select back the shadow bitmap into the shadow dc

	cCall	SelectObject,<SShadowDC,SShadowBM>
	pop	ax
	or	ax,ax			;check for error
	njz	StretchBitBltDeAlloc	;will not procedd with error


;----------------------------------------------------------------------------;
; At this point the work buffer has a batch of bits from the source or its   ;
; shadow.								     ;
;----------------------------------------------------------------------------;

have_source_bits:

; remember DIB calls invert the rectangle. So we start with the last scan in
; the DIB buffer and work our way up.

	mov	ax,WorkSel		
	mov	es,ax			;destination will also be in same buf
	assumes	es,nothing

;----------------------------------------------------------------------------;
; Initialize the work buffer for AND and OR rops.			     ;
;----------------------------------------------------------------------------;

	mov	di,WorkSize		;the total buffer size
	sub	di,WorkDSize		;the portion for the destination
	mov	ax,mode			;get stretchblt mode
	cmp	al,COLORONCOLOR		;ignore mode ?
	jz	work_initialized	;no need for initialization.
	dec	al			;make AND = 0, OR = 1
	.errnz	(BLACKONWHITE - 1)
	.errnz	(WHITEONBLACK - 2)
	ror	al,1			;sign set for OR
	xor	al,80h			;sign set for AND
	cbw				;ah = 0ffh for AND, 00h for OR
	mov	al,ah			;ax = 0ffffh for AND, 0000h for OR
	mov	cx,WorkDSize		;size of buffer (always even)
	shr	cx,1			;so can do stosw
	rep	stosw			;initialize
work_initialized:

	mov	ax,WorkBatchSV		;no of scans obtained
	dec	ax
	mul	SScanSize		;multiply by size of each scan
	mov	si,ax			;DS:SI points to start of scan

	assumes ds,nothing
	assumes es,nothing

; position the pointer for the destination DIB. Normally it will start
; at the lst scan of the work buffer. But for Mirroring in Y it will start
; at the top of the Destination DIB area

	mov	di,WorkSize		;size of work buffer
	mov	ax,DScanSize
	neg	ax			;we will be moving up
	add	di,ax			;assume no mirroring
	test	OpcodeFlags,MIRROR_Y	;Are we mirroring in y?
	jz	have_dest_start_scan

; we have mirroring so we have to start at the top of the destination DIB 
; area and work down
	
	mov	di,WorkSize
	sub	di,WorkDSize
	neg	ax	    		;we will be moving down

;----------------------------------------------------------------------------;
; Munge the bits.  Do the DDA in the y direction.  For each scan, call	     ;
; [XDDAProc] to do the DDA in the X direction.				     ;
;----------------------------------------------------------------------------;

have_dest_start_scan:			;ES:DI --> first dest scan
	mov	GDIData,ds		;save it
	mov	ds,WorkSel
	mov	DInc,ax
	mov	cx,WorkBatchSV		;Loop count
	mov	ConvertedDV,0		;number of destination scans done
	mov	dx,YErrorTerm		;initial Y error term
	test	OpcodeFlags,YSHRINK
	jnz	y_shrink		;we have a shrink blt case

y_stretch_next_scan:

	call	[XDDAProc]		;convert one scan for the destination

y_stretch_scan_done:
	add	di,DInc			;point to next destination scan
	inc	ConvertedDV		;one more scan done
	sub	dx,SrcYE		;Subtract minor axis extent
;with a jge, we could step one too many times
	jg	y_stretch_copy_scan	;copy the next scan
	add	dx,DstYE		;make error positive
	sub	si,SScanSize	        ;move up to the next src scan
	loop	y_stretch_next_scan	;convert all the source scans
	jmp	converted_bits	;this batch is done

y_stretch_copy_scan:
	mov	ax,cx	 		;save the loop count
	mov	bx,si			;save source pointer
	mov	si,di			;the new destination scan
	sub	si,DInc			;go back to previous destination scan
	mov	cx,DScanSize		;number of bytes to copy
	shr	cx,1			;this is always even
	push	di			;save destination pointer
	rep	movsw			;copy the scan
	pop	di			;restore destination pointer
	mov	si,bx			;restore source pointer
	mov	cx,ax			;restore actual loop count
	jmp	y_stretch_scan_done	;one more destination scan converted

y_shrink:				;Source is major axis
	inc	ConvertedDV		;one more destination scan done
	cmp	mode,COLORONCOLOR	;ignore ?
	jne	y_shrink_next_scan	;no
	call	[XDDAProc]		;convert the first scan
	dec	cx			;decrement outer loop count
	jz	converted_bits		;all scans done

y_elim_next_scan:
	sub	si,SScanSize		;go to next source scan
	sub	dx,DstYE		;Subtract minor axis extent
	jg	y_elim_scan_done	;this slice done
	add	dx,SrcYE		;make error positive
	add	di,DInc			;next destination scan
	call	[XDDAProc]		;convert it
	inc	ConvertedDV		;one more scan done

y_elim_scan_done:
	loop	y_elim_next_scan	;go on converting
	jmp	short converted_bits	;done with this batch

y_shrink_next_scan:

	call	[XDDAProc]		;convert the scan
	sub	si,SScanSize	        ;go to next source scan
	sub	dx,DstYE		;Subtract minor axis extent
	jg	y_shrink_scan_done	;continue over same destination scan
	add	dx,SrcYE		;make error positive
	add	di,DInc			;next destination scan
	inc	ConvertedDV		;one more scan converted

	loop	y_shrink_next_scan	;convert all the scans
	dec	ConvertedDV
	jmp	short converted_bits	;continue

y_shrink_scan_done:
	loop	y_shrink_next_scan
	errn$	converted_bits

converted_bits:
	mov	ds,GDIData
	mov	YErrorTerm,dx		;we will need this in the next pass
	mov	WorkDoneV,0		;initialize for destination batching

get_next_dest_batch:
	mov	ax,WorkDoneV		;number of scans done in previous pass
	mov	bx,ConvertedDV		;no of scans converted
	sub	bx,ax			;number of scans in SetDIB
	push	ax
	mov	ax,bx
	min_ax	DShadowV		;should not exceed dest shadow size
	mov	bx,ax
	pop	ax
	mov	DShadowBatchV,bx	;number of scans to SetDIBlt

; assume no mirroring, so we start from te bottom of work buffer

	test	OpcodeFlags,MIRROR_Y	;are we mirroring in Y ?
	jz	no_mirror_work_scan	

; we are mirroring in Y. so We start from the top of the portion of
; the work buffere reserved for the destination

	mul	DscanSize		;ax had num of scans converted.
	sub	ax,WorkDSize
	add	ax,Worksize		;ax points to the start offset
	jmp	have_first_work_scan

no_mirror_work_scan:

; no mirroring, so we start from the bottom, ax has no of scans done, bx
; has no of scans in this blt so the no of scans from the bottom is at ax+bx

	add	ax,bx
	mul	DScanSize
	neg	ax
	add	ax,WorkSize		;ax has the pointer to the bits

have_first_work_scan:

; set the bits into the device specific format.

;----------------------------------------------------------------------------;
; we will do the SetDIBits call at the level of GDI, becausesome drivers,like;
; printer drivers, may not support thi call and then GDI would do the simula-;
; -tion for them.							     ;
;----------------------------------------------------------------------------;

; to do the SetDIBits call, the destination shadow  bitmap must be deselected
; from the dc.

	save	<ax>			;have relevant information
	cCall	SelectObject,<DShadowDC,DShadowBMOld>

; start pushing the parameters. First the DC and the bitmap

	push	hDDC
	push	DShadowBM		;the destination shadow bitmap


; the start scan is 0

	xor	bx,bx
	push	bx

; the number of scans is DShadowBatchV

	push	DShadowBatchV		;the number of scans in the blt

; push the long pointer to the start of the work buffer.

	push	WorkSel			;the segment
	push	ax			;the offset

; push the address of the header table

	push	SEG_lpDIBInfo
	push	OFF_lpDIBInfo

	push	wUsage

; set up the extents of the source DIB in the DIB info header.

	xor	ax,ax			; for high words
	les	di,lpDIBInfo		;the info block
	mov	cx,DstXE		;x extent is same as destination
	mov	es:[di].biWidth.lo,cx	;set width of DIB
	mov	es:[di].biWidth.hi,ax
	mov	cx,DShadowBatchV	;height of the estination shadow
	mov	es:[di].biHeight.lo,cx
	mov	es:[di].biHeight.hi,ax

; now do the SetDIB call at GDIs level

	cCall	SetDIBits
	push	ax			;save the status code

; now re-select the destination shadow bitmap into the destinetion shadow DC

	cCall	SelectObject,<DShadowDC,DShadowBM>
	pop	ax			;get back the status code

	or	ax,ax			;check for error
	njz	StretchBitBltDeAlloc	;will not procedd with error

;----------------------------------------------------------------------------;
; Now the destination shadow has small rectangle from (0,0) thru (0,DShadowB-;
; -atchV). This will have to be placed over the actual destination and care  ;
; has to be taken about the clipping region.				     ;
;----------------------------------------------------------------------------;

; the source rectangle in the destination shadow starts at (0,0) and has
; extents (DstXE,DShadowBatchV). DDoneV scans have been done for the actual
; destination.

	test	OpcodeFlags,MIRROR_Y
	jnz	going_up		;we have to Blt from top to bottom

going_down:

	mov	State.rgsDirection,WALKDOWN+WALKRIGHT
	mov	State.rgsDoIntersection,1;want intersection
	mov	State.rgsScan,0		;for the first walk of the region

; set the IntersectionRectangle to the portion of the destination rectangle
; where the shadow is to be blitted.

	mov	ax,DstY
	add	ax,DstYE
	sub	ax,DDoneV
	mov	State.rgsInterRect.top,ax
	mov	State.rgsInterRect.bottom,ax

; DShadowBatchV has number of scans we need to blt
;***	sub	ax,DstY			; AX = extent left in image
;***	min_ax	DShadowBatchV	;no of scans in shadow
	mov	ax,DShadowBatchV	; we already have correct value

	mov	si,ax			;save no of scans being blt'ed
	sub	State.rgsInterRect.top,ax
	jmp	do_destination_batch

going_up:

; we are mirroring in Y so on the destination we traverse bottom to top

	mov	State.rgsDirection,WALKUP+WALKRIGHT
	mov	State.rgsDoIntersection,1;want intersection
	mov	State.rgsScan,0		;for the first walk of the region

; set the IntersectionRectangle to the portion of the destination rectangle
; where the shadow is to be blitted.

	mov	ax,DstY			;origin of destination rectangle
	add	ax,DDoneV		;origin for this blt
	mov	State.rgsInterRect.top,ax
	mov	State.rgsInterRect.bottom,ax

; DShadowBatchV has number of scans we need to blt
;***	mov	ax,DstYE		;the xetent of the destination
;***	sub	ax,DDoneV		;no of scans left
;***	min_ax	DShadowBatchV	;no of scans in shadow1
	mov	ax,DShadowBatchV	; we already have correct value

	mov	si,ax			;save no of scans being blt'ed
	add	State.rgsInterRect.bottom,ax

; the interesecting rectangle is set.

do_destination_batch:

	lea	di,State		;the state variable
	call	DWalkNBlt		;walk region and Blt shadow
	jc	StretchBitBltDeAlloc	;can't proceed because of error

; this batch for the destination is done.

	add	DDoneV,si  		;update number of scans done
	mov	ax,DstYE		;total scans to be done
	cmp	DDoneV,ax
	jge	done_with_stretchblt	;we have completed the blt
	add	si,WorkDoneV		;add the scans done in last passes
	cmp	si,ConvertedDV		;comp against num scans in buf
	jge	done_with_work_batch
	mov	WorkDoneV,si		;update number of scans done
	jmp	get_next_dest_batch

done_with_work_batch:
	mov	ax,SShadowDoneV		;# of s shadow scans done earlier
	add	ax,WorkBatchSV		;# of s shadow scans done now
	cmp	ax,SShadowBatchV	;comp against # of scans in s shadow
	jge	done_with_source_batch	;we have completed the source batch
	mov	SShadowDoneV,ax		;save number of source scans done
	jmp	get_next_work_batch

done_with_source_batch:
	mov	ax,SDoneV		;# of source scans done earlier
	add	ax,SShadowBatchV	;number of source scans done now
	cmp	ax,SrcYE		;compare against total number to do
	jge	done_with_stretchblt	;we have completed
	mov	SDoneV,ax		;update.
	jmp	get_next_source_batch

;----------------------------------------------------------------------------;
; Now we have the task of undoing everything we did.			     ;
;----------------------------------------------------------------------------;

done_with_stretchblt:

	mov	ReturnCode,1		;success

; we are done but now add the rectangle to the dirty region for the DC and
; set the dirtybit on.

	push	pDDC			;destination DC block pointer
	push	wptr dRect.left		;pass in rectangle parameters
	push	wptr dRect.top
	push	wptr dRect.right
	push	wptr dRect.bottom
	cCall	LVBUnion
	jmp	deallocate_buffers

StretchBitBltDeAlloc:
	mov	ReturnCode,0		;error in Blt
	jmp	deallocate_buffers

deallocate_buffers:
	test	AllocFlags,MADE_DSHADOWBM
	jz	dest_freed		 ;destination shadow was not allocated

; delete the destination shadow BM  after deselecting it from Shadow DC

	cCall	SelectObject,<DShadowDC,DShadowBMOld>
	cCall	DeleteObject,<DShadowBM>
dest_freed:

	test	AllocFlags,MADE_WORK
	jz	work_freed		;work buffer was not allocated

; unlock and free the work buffer

	cCall	GlobalUnlock,<hWork>	;unlock the work buffer
	cCall	GlobalFree,<hWork>	;release the buffer

work_freed:

	test	AllocFlags,MADE_SSHADOWBM
	jz	source_freed 		;no source shadow to free

; select back the original BM into the ShadowDC

	cCall	SelectObject,<SShadowDC,SShadowBMOld>

; now delete the source shadow BM

	cCall	DeleteObject,<SShadowBM>

source_freed:

	test	AllocFlags,MADE_SSHADOWDC
	jz	sshadow_dc_freed		;no source shadow DC to free

; delete the source shadow DC

	cCall	DeleteDC,<SShadowDC>

sshadow_dc_freed:

	test	AllocFlags,MADE_DSHADOWDC
	jz	dshadow_dc_freed		;no destination shadow DC

; delete the destination shadow dc

	cCall	DeleteObject,<DShadowDC>

dshadow_dc_freed:

	test	AllocFlags,MADE_INFOTABLE
	jz	infotable_freed		 ;no DIB info table to free

; free the DIB info table

	cCall	GlobalUnlock,<hDIBInfo>	;unlock the buffer
	cCall	GlobalFree,<hDIBInfo>	;free the buffer

infotable_freed:

; go back with the return code

	mov	ax,ReturnCode		;success or failure
	jmp	short StretchBltRet

StretchBitBltErr:
	xor	ax,ax			;show failure
StretchBltRet:

cEnd

;----------------------------------------------------------------------------;
; This routine repeatedly finds out the intersection of the InterRect in the ;
; state variable with the clipping region, finds out the mapping rectangle   ;
; on the shadow and the bitblts it. It returns once all the intersecting     ;
; rectangles have been done.					             ;
;----------------------------------------------------------------------------;

DWalkNBlt proc	near

	farPtr	lpRgnWalkState,ss,di	;make a long pointer
	cCall	RgnWalk,<lpRgnWalkState>;get the next rectangle
	or	ax,ax
	njz	DWalkDone

; the State variable has the intersecting rectangle. Get the portion in the
; shadow source that this corresponds to.

	mov	ax,State.rgsRetRect.left
	mov	DSBBP.bbp_DstX,ax	;target origin of blt
	mov	bx,ax			;save
	sub	ax,State.rgsInterRect.left;this is the X origin in shadow
	mov	DSBBP.bbp_SrcX,ax	
	mov	ax,State.rgsRetRect.right
	sub	ax,bx			;the x extent of the intersecting rect
	mov	DSBBP.bbp_SrcXE,ax	;set extent of blt
	mov	ax,State.rgsRetRect.top
	mov	DSBBP.bbp_DstY,ax	;destination y origin
	mov	bx,ax			;save
	sub	ax,State.rgsInterRect.top;this is the Y origin in shadow
	mov	DSBBP.bbp_SrcY,ax
	mov	ax,State.rgsRetRect.bottom
	sub	ax,bx			;the y extent of the blt
	mov	DSBBP.bbp_SrcYE,ax	;save it

; blt the portion of the shadow onto the rectangle returned by the region walk

	push	di			;save ptr to state
	MakeBitBlt pDDC,DSBBP
	pop	di			;restore pointer to state
;***	or	ax,ax			;check for success
;***	jz	DWalkErr		;cannot proceed
	njmp	DWalkNBlt		;continue doing this

DWalkDone:
	clc				;clear carry for success
	ret
DWalkErr:
	stc				;set carry for error
	ret

DWalkNBlt endp
;----------------------------------------------------------------------------;
; This routine takes a pointer to a rectangle structure and reorders the att-;
;-ributes suct that left <= right and top <= bottom. It returns	the following;
;	AX --  ordered left						     ;
;	BX --  X extent (>= 0)						     ;
;	CX --  ordered top					             ;
;	DX --  Y extent (>=0)						     ;
;----------------------------------------------------------------------------;

;--------------------------------------------------------------------
; 9/15/89 took out clipping of negative points.  we can't do any
; clipping like that because it messes up the extents.
;--------------------------------------------------------------------
well_order_rect	proc	near
	
	push	es			;save
	push	ss
	pop	es			;we will access stack
	mov	ax,es:[si].left

left_edge_positive:
	mov	bx,es:[si].right	;left and right of rectangle
	cmp	ax,bx			;is it well ordered ?
	jle	x_well_ordered		;yes
	sub	bx,ax			;this is the acual extent
	neg	bx			;make extent positive

; for mirroring case, left becomes right and right is left

	xchg	bx,ax			;bx has correct,right but inclusive
	inc	bx			;make right exclusive
	sub	ax,bx			
	neg	ax			;ax has left
	xor	OpcodeFlags,MIRROR_X	;will be 0 if both src,dst mirror
x_well_ordered:
	mov	es:[si].left,ax
	mov	es:[si].right,bx	;save the reordered values
	sub	bx,ax			;right - left is x extent

; now check the Y

	mov	cx,es:[si].top
	mov	dx,es:[si].bottom	;top and bottom of rectangle
	cmp	cx,dx			;is this weel ordered ?
	jle	y_well_ordered		;yes.
	sub	dx,cx			;this is the actual extent
	neg	dx			;make extent positive

; for mirroring case, top becomes bottom and bottom become top

	xchg	dx,cx			;dx has correct	bottom, but inclusive
	inc	dx			;bake bottome exclusive
	sub	cx,dx			
	neg	cx			;cx has top
	xor	OpcodeFlags,MIRROR_Y	;will be 0 if both mirror
y_well_ordered:
	mov	es:[si].top,cx
	mov	es:[si].bottom,dx	;save the reordered values
	sub	dx,cx			;bottom - top is y extent
	pop	es			;restore
	ret

well_order_rect	endp


;----------------------------------------------------------------------------;
; ebb_create_bitmap							     ;
;									     ;
; A bitmap of the given format is created				     ;
;									     ;
; ShadowDC	-      The DC compatible to which the BM is to be created    ;
; ShadowWidth   -      Desired width of the map.			     ;
; ShadowHeight  -      Desired height of the map.			     ;
;									     ;
; Returns:								     ;
;	'C' clear							     ;
;	 AX = hbm							     ;
; Error Returns:							     ;
;	'C' set if error						     ;
; Registers Preserved:							     ;
;	SI,DI,DS,BP,SS,SP						     ;
; Registers Destroyed:							     ;
;	AX,BX,CX,DX,ES,FLAGS						     ;
;----------------------------------------------------------------------------;

	assumes ds,nothing
	assumes es,nothing

ebb_create_bitmap proc	near

	cCall	CreateCompatibleBitmap,<ShadowDC,ShadowWidth,ShadowHeight>
	or	ax,ax			;success
	jnz	ebb_create_bm_good	;yes
	stc				;set carry for error
	ret
ebb_create_bm_good:
	clc				;no error
	ret

ebb_create_bitmap endp

sEnd	nres
end






	
	
	






















