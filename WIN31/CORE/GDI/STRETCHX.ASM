	title	Stretch Routines
	%out	Stretch
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: stretchx.asm
;
; Stretch routines.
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
	include gditype.inc
	include gdiinfo.inc
	include gdixform.inc
	include gdiobj.inc
	include gdibitm.inc
	include gdidc.inc
	.list


wp		equ	word ptr
I_cmpAXwordI	equ	03Dh		;CMP	ax,word immediate


page
createSeg _STRETCHBLT,nres,byte,public,CODE

sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; VOID NEAR MonoStretchBlt(WORD,WORD,INTEGER,INTEGER,INTEGER,INTEGER,WORD,
;			   WORD,IPBITMAP FAR *,IPBITMAP FAR *,WORD,BYTE FAR *)
; WORD		xs;
; WORD		ys;
; INTEGER	sxe;
; INTEGER	sye;
; INTEGER	dxe;
; INTEGER	dye;
; WORD		dytop;
; WORD		dybottom;
; IPBITMAP FAR *lpbmSrc;
; IPBITMAP FAR *lpbmDst;
; WORD          mode;
; BYTE FAR     *lpWorkSpace;
;
; Fast StretchBlt for monochrome bitmap (less than 64k).
; Src bitmap can start at any position but it always blts to Dst 
; bitmap starting at (0,0).
; Dytop must be 0 for non-banding case, it will be relative to the first
; dest scanline if we are doing banding here since we have to calculate
; the initial y dda at current scanline.
; Total number of scanlines blted to dst bitmap is (Dybottom - Dytop + 1)
;
; Warnings:
;
; Effects:
;
; History:
;  Wed Feb 15 11:31:28 1989     -by-    Amit Chatterjee [amitc]
;  MonoStretchBlt now handles arbitrary scale ratios and will do shrinking
;  or stretching in X or Y directions.
;
;  Fri Jan 27 11:54:25 1989     -by-	Amit Chatterjee [amitc]
;  The X DDA for mono stretch blt is now run length slice type
;  The Y DDA remains the same because of banding
;
;  Wed Feb 11 13:48:52 1987  	-by-	Hock Lee	[hockl]
; Wrote it!
;-----------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; The New X DDA:							     ;
;									     ;
; Say, the destination X extent is X1 and the source X extent is X2. (X1>X2) ;
; Let Q = quotient (X2/X1) and R = remainder (X2/X1).			     ;
;								             ;
; So every source bit will be copied into Q + R/Q destination bits.          ;
; So we will have to chose from Q and (Q+1) such that ulimately X2 bits are  ;
; copied.							             ;
;									     ;
; The DDA is:							             ;
;  		Set Error = 0						     ;
;               do following block X2 times				     ;
;               [                                              		     ;
;	          Count = Q   ;						     ;
;		  if (Error > 0)					     ;
;		     {						             ;
;		      Count++  ;					     ;
;		      Error -= X2 ;					     ;
;		     }							     ;
;		  Error += R ;						     ;
;		  combine current source bit into Count destination bits     ;
;		]							     ;
;									     ;
; for the case of shrinking, the role of source and destination will be      ;
; changed above. 						             ;
;									     ;
; for stretching the combination rop is just a duplication where as for      ;
; shrinking the combination method is one of AND,OR or IGNORE depending on   ;
; the value of the mode parameter (1,2 or 3). Ignore means we duplicate the  ;
; first bit but ignore the rest of the bits in the slice.		     ;
;								             ;
; Note: the selection condition is (Error > 0) rather than (Error >= 0) .    ;
;       this is done so that R=0 can also fit in w/o special checks.         ;
;									     ;
; Amit Chatterjee.							     ;
;
; The algorithm generates on scan line at a time for the destination.
;
; For stretching:
;
; The first source scan line is run through the XDDA and shrunk/stretched
; into a scan for the destination.
; The subsequent scans in the destination that correspond to the same source
; scan (as decided by the Y dda) are simply copied from the first destination
; scan in the slice.
;
; For Shrinking:
; 
; All the source scan lines that correspond to one destination scan line are
; first combined into one combined source scan line (using AND,OR or IGNORE
; - as specified in the mode parameter). The X dda is then run to stretch or
; shrink the modified source scan line into one scan line for the destination.
;
; The caller to this routine passes a free area which is used to combine the
; source scans.
;
;-----------------------------------------------------------------------;

cProc	MonoStretchBlt,<NEAR,PUBLIC>,<si,di>

	parmw	xs		;src x start
	parmw	ys		;src y start
	parmw	sxe		;src x extent
	parmw	sye		;src y extent
	parmw	dxe		;dst x extent
	parmw	dye		;dst y extent
	parmw	dytop		;top of dst rect relative to first dst scanline
				;this field is used to run the y dda before 
				;  blting to dst bitmap, is 0 if no banding
	parmw	dybottom	;bottom of dst rect relative to first dst scanln
	parmd	lpbmSrc		;src bitmap
	parmd	lpbmDst		;dst bitmap
	parmw	mode		;stretchblt mode for shrinking
	parmd	lpWorkSpace	;buffer to hold one source scan line

	localw	sbmwb		;src bitmap bytes per scanline
	localw	dbmwb		;dst bitmap bytes per scanline
	localw	xinitdda	;initial x running dda
	localw	ycurdda		;current y running dda
	localw	cydda		;number of times y dda has been run
	localw	xsbyte		;src byte offset relative
				;  to begin of scan
	localb	FirstScanInSlice;first scan in fresh slice
	localb	xsbit		;src bit pos
	
	localW	wAddToErr	;add term to error after each slice
	localW	wSlice		;length of a slice
	localW	wLoopCount	;the loop count

        localW  BandingProc     ;address of appropriate banding routine
	localW	ProcessX	;address of appropriate X convert routine
	localW	ProcessY	;address of appropriate Y convert routine
	localW	UpdateY		;update Y err and pointers
	localW	PreProcess	;compresses slices

	localW	SmallerXExtent	;smaller of two X extents
	localW	LargerXExtent	;larger of the two X extents
	localW	SmallerYExtent	;smaller of the two Y extents
	localW	LargerYExtent	;larger of the two Y extents

cBegin	MonoStretchBlt

	cld
	push	ds

; Initialization

	les	di,lpbmSrc		;get src bitmap
	mov	ax,es:bmWidthBytes[di]
	mov	sbmwb,ax		;src scanline width in bytes
	mul	ys
	add	ax,ipBits
	add	OFF_lpbmSrc,ax		;save src scanline pointer

	les	di,lpbmDst		;get dst bitmap
	mov	ax,es:bmWidthBytes[di]	;dst scanline width in bytes
	mov	dbmwb,ax
	add	OFF_lpbmDst,ipBits	;save dst scanline pointer
					;always blt to first dst bitmap scanline

	mov	ax,xs			;src x start
	mov	cl,al
	shr	ax,1
	shr	ax,1
	shr	ax,1
	mov	xsbyte,ax		;src byte offset
	and	cl,7
	mov	dl,80h
	shr	dl,cl
	mov	xsbit,dl		;src bit pos

; set SmallerXExtent = min (sxe,dxe), LargerXExtent = max (sxe,dxe) 

	mov	cx,nresOFFSET stretch_in_X 
	mov	dx,mode			;stretch blt mode

; assume that we will be stretching in X

	mov	ax,dxe
	mov	bx,sxe
	cmp	ax,bx
	jae     bx_has_min_x		;will be stretching in x
	xchg	ax,bx			;will actually be shrinking in x
	mov	cx,nresOFFSET shrink_in_X_AND
	cmp	dx,BLACKONWHITE		;black on white has ROP = AND
	jz	bx_has_min_x		;cx has correct address
	mov	cx,nresOFFSET shrink_in_X_OR
	cmp	dx,WHITEONBLACK		;white on black has ROP = OR
	jz	bx_has_min_x		;cx has the correct address
	mov	cx,nresOFFSET shrink_in_X_COLORONCOLOR

bx_has_min_x:
	mov	SmallerXExtent,bx	;the smaller of the two X extents
	mov	LargerXExtent,ax	;the larger of	the two X extents
	mov	ProcessX,cx		;routine to handle X

; do the same for Y extents
	
	mov	cx,nresOFFSET shrink_slice_ret
	mov	di,nresOFFSET update_y_for_stretch
	mov	dx,nresOFFSET banding_for_stretch
	mov	si,nresOFFSET convert_y_stretch
	mov	ax,dye
	mov	bx,sye
	cmp	ax,bx
	jae     bx_has_min_y		;will be stretching in Y
	xchg	ax,bx			;will actually be shrinking in Y
	mov	di,nresOFFSET update_y_for_shrink
	mov	dx,nresOFFSET banding_for_shrink
	mov	si,nresOFFSET convert_y_shrink
	mov	cx,nresOFFSET shrink_slice

bx_has_min_y:
	mov	SmallerYExtent,bx	;the smaller of the two X extents
	mov	LargerYExtent,ax	;the larger of	the two X extents
        mov     BandingProc,dx          ;code for banding
	mov	ProcessY,si		;code for updating subsequent Y scans
	mov	UpdateY,di		;update Y dda
	mov	PreProcess,cx		;code to do shrinking in Y


; get the slice length and initial error term for X stretch/shrink
	
	xor	dx,dx
	mov	ax,LargerXExtent 	;DX:AX = dividend
	div	SmallerXExtent		;get quotient and remainder dxe/sxe
	mov	wSlice,ax		;the quotient is the nominal slice 
	mov	wAddToErr,dx		;the add term is always the remainder


; Process an ascending Dy-major vector.

DyMajor:
			      
;set initial running remainder for Y stretch/shrink

	mov	ax,LargerYExtent
	add	ax,ax			;    error = Larger - Smaller/2
	sub	ax,SmallerYExtent
	sar	ax,1
	mov	ycurdda,ax

	mov	FirstScanInSlice,1 	;initialize for first run
	mov	cydda,0			;has not run any y dda yet

skip_past_banding:

;----------------------------------------------------------------------------;
; If not enough memory is available to do the stretch/shrink onto the temp   ;
; bitmap in one shot the caller resorts to banding. Thus this might be a call;
; where we have a band at the top on the source which has already been conve-;
; -rted. So we must first skip over that.			             ;
;----------------------------------------------------------------------------;

; go past band in source if any running the Y DDA at the same time.

        call    BandingProc

; cydda now has the current error term for the Y DDA

;----------------------------------------------------------------------------;

convert_y_loop:

	mov	bx,cydda		;number of scans done till now
	cmp	bx,dybottom		;Done?
	ja	MonoStretchBltExitRelay

; do an X scan converison and update error term for Y DDA

	les	di,lpbmDst		;get dst bitmap scanline
	lds	si,lpbmSrc		;get src bitmap scanline

	add	si,xsbyte		;si = src byte pointer
	mov	dl,xsbit		;dl = current source bitposition

	call	PreProcess		;do shrinking in Y if needed

	call	ProcessX		;call appropriate convert routine

	call	UpdateY			;update err term and pointers

; if possible try to do subsequent Y scans in same DDA slice w/o doing further
; X conversions.

	call	ProcessY

; continue the sequnce till all scans are converted

	jmp	short convert_y_loop   

MonoStretchBltExitRelay:
	jmp	MonoStretchRet
;----------------------------------------------------------------------------;
; now follow the various update and banding routines for stretch and shrink  ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
;	banding routine for stretch / shrink case.				     ;
;----------------------------------------------------------------------------;

band_compare	macro
	mov	bx,cydda		;;currenr position 
	cmp	bx,dytop		;;top of band
	jae	banding_return		;;banding done
	endm

y_error_update 	macro  continue
	sub	ax,SmallerYExtent 
	jge	continue	  	;;we are still in same slice
	add	ax,LargerYExtent	;;update error term for next slice
	endm

update_src_ptr	macro
	mov	bx,sbmwb		;;width of source scan in bytes
	add	OFF_lpbmSrc,bx		;;update pointer
	endm

update_dst_ptr	macro
	mov	bx,dbmwb		;;width of destination scan in bytes
	add	OFF_lpbmDst,bx		;;update to next scan line
	endm

; 	-----------------------------------------
;	do the banding for the case of stretching
;	-----------------------------------------

banding_for_stretch:
	band_compare			;exit if banding is done
	inc	cydda			;one for scan done in destination for band
	y_error_update banding_for_stretch

; we come here only at the switch over to next slice

	update_src_ptr			;one scan done in src band, update to next

	jmp	short banding_for_stretch


;	----------------------------------------
;	do the banding for the case of shrinking
;	----------------------------------------

banding_for_shrink:
	band_compare			;exit if banding is done
	update_src_ptr			;one source scan shrunk
	y_error_update banding_for_shrink

; we come here only at switch over to next slice

	inc	cydda			;one shrunk destination scan done
	jmp	short banding_for_shrink


;	---------------------------------------------
;	common return point for both cases of banding
;	---------------------------------------------

banding_return:
	mov	ycurdda,ax		;save the Y error term
	ret

;----------------------------------------------------------------------------;
;	routines to convert Y scans in a slice after the first has been done ;
;----------------------------------------------------------------------------;
	
;	---------------------------------------------
;	for stretch case subsequent scans in Y can be
;       copied from one converted Y scan.	    
;	---------------------------------------------

convert_y_stretch:
	cmp	FirstScanInSlice,1	;first scan always has to be converted
	je	convert_y_stretch_ret	;do the x conversion on it.

; now copy the previous scan in the destination buffer

	mov	es,SEG_lpbmDst		;get the segment
	push	es
	pop	ds			;make dst seg = src seg
y_stretch_loop:
	mov	di,OFF_lpbmDst		;offset of new dst scan
	mov	cx,dbmwb		;length in bytes of dst scan
	mov	si,di
	sub	si,cx			;ds:si points to previous scan
	shr	cx,1			;num bytes in complte scan always even
	rep	movsw			;done.

;  now update the Y error term and the number of scans completed

	call	update_y_for_stretch

; if we have still not hit next slice or end continue here

	cmp	FirstScanInSlice,1
	je	convert_y_stretch_ret

	mov	bx,cydda		;no of scans done
	cmp	bx,dybottom		;compare against last scan in band
	jle	y_stretch_loop		;band is yet to be completed

convert_y_stretch_ret:
	ret


;	----------------------------------------
;	for shrinking case this routine is a nop
;	----------------------------------------

convert_y_shrink:
	ret

;----------------------------------------------------------------------------;
; routines to update Y error term and req. src/dst ptrs for stretch/shrink   ;
;----------------------------------------------------------------------------;

;	------------------------------------------
;	update the error term and ptrs for stretch
;	------------------------------------------

update_y_for_stretch:
	inc	cydda			;one more Y scan done in dst
	update_dst_ptr			;point to next destination scan
	mov	FirstScanInSlice,0	;indicate that first scan in slice done

; update the error term

	mov	dx,ycurdda		;current error term
	sub	dx,SmallerYExtent 
	jge	in_same_stretch_slice	;continue with same scan in source
	add	dx,LargerYExtent

; update the source pointer

	update_src_ptr			;point to next source scan
	mov	FirstScanInSlice,1	;indicate first scan in slice to start

in_same_stretch_slice:
	mov	ycurdda,dx		;save new error term
	ret

;	--------------------------------------------
;	update the error term an pointers for shrink
;	--------------------------------------------

update_y_for_shrink:
	
; source pointer and error terms have been updated by preprocessor

; update the number of destination scans converted and update dst ptr
	
	inc	cydda			;one more scan done
	update_dst_ptr			;point to next scan
	ret

;----------------------------------------------------------------------------;
;   	now start the series of X conversion routines for various cases      ;
;----------------------------------------------------------------------------;

; at entry to all these routines, the following registers are valid

;	ES:DI	----  first byte of destination scan
;	DS:SI	----  first byte of source scan blt area
;	   DL	----  starting bit position in source scan
;		      (dst area always starts at first bit position)

;	---------------------------------------
;	X conversion routine for stretching in X
;	---------------------------------------

stretch_in_x:

	cmp	FirstScanInSlice,1
	jnz	st_stretch_return
	mov	dh,dl			;have source bit mask in dh
	mov	dl,80h			;starting mask for destination
	mov	ah,[si]			;load first byte of source
	mov	al,0ffh			;load all 1's for destination
	
	xor	bx,bx			;start with 0 error
	mov	cx,SmallerXExtent	;outer loop count
	jcxz	st_stretch_return	;nothing to convert
	mov	wLoopCount,cx		;save it

;    ds:si = src byte pointer
;	dh = src bit position
;	ah = cur src byte
;    es:di = dst byte pointer
;	dl = dst bit position
;	al = cur dst byte
;	bx = current error term
;	cx = loop count

st_stretch_x_loop:

	mov	cx,wSlice		;get the slice length
	cmp	bx,0			;treat 0 as negative
	jle	st_normal_x_slice	;slice length = wSlice
	inc	cx			;one more point for this slice
	sub	bx,SmallerXExtent		;reduce error if positive
st_normal_x_slice:
	add	bx,wAddToErr		;normal add term to error
	test	ah,dh			;test whether bits are to set off/on
	jnz	st_set_dest_x_on	;set bit on

st_set_x_bit_off:
	xor	al,dl			;set current bit off
	shr	dl,1			;next bit mask
	jc	st_save_dest_byte_1	;save the byte
	loop	st_set_x_bit_off	;continue the slice
	jmp	short st_next_source_x_bit;go for the next slice
st_save_dest_byte_1:			
	rcr	dl,1			;continue mask from left end
	stosb				;save the byte
	mov	al,0ffh			;default value of bits are one
	loop	st_set_x_bit_off	;continue in slice
	jmp	short st_next_source_x_bit;go for next slice

st_set_dest_x_on:
	shr	dl,1			;bits are on by default
	jc	st_save_dest_byte_2	;go to next byte
	loop	st_set_dest_x_on	;continue on this slice
	jmp	short st_next_source_x_bit;go for next slice
st_save_dest_byte_2:			
	rcr	dl,1			;continue mask from left end
	stosb				;save the byte
	mov	al,0ffh			;default value of bits are one
	loop	st_set_dest_x_on	;continue within slice

st_next_source_x_bit:
	shr	dh,1			;next bit position for source
	jc	st_next_source_x_byte	;have to go to next byte
	dec	wLoopCount		;one more byte done
	jnz	st_stretch_x_loop	;continue till all done
	jmp	short st_x_scan_done
st_next_source_x_byte:
	rcr	dh,1			;set mask to start at left end
	inc	si			;point to next byte
	mov	ah,[si]			;get next source byte
	dec	wLoopCount		;one more byte done
	jnz	st_stretch_x_loop	;do the slices again

st_x_scan_done:
	shl	dl,1			;last dst byte dirty?
	jc	st_stretch_return
	stosb				; yes, store last dst byte

st_stretch_return:

	ret


;	----------------------------------------------------
;	conversion routine for shrinking in X with ROP = AND
;	----------------------------------------------------

shrink_in_X_AND:

	lodsb				;al = src byte

	mov	dh,80h			;dh = dst bit pos, always starts from 0
	xor	ah,ah			;initialize to all zeros

	xor	bx,bx			;start with 0 error

	mov	cx,SmallerXExtent	;outer loop count
	jcxz	sa_shrink_return	;nothing to convert
	mov	wLoopCount,cx		;set up


;    ds:si = src byte pointer
;	dl = src bit position
;	al = cur src byte
;    es:di = dst byte pointer
;	dh = dst bit position
;	ah = cur dst byte
;	bx = current error term
;	cx = loop count

sa_shrink_x_loop:
	mov	cx,wSlice		;get the slice length
	cmp	bx,0			;treat 0 as negative
	jle	sa_normal_x_slice 	;slice length = wSlice
	inc	cx			;one more point for this slice
	sub	bx,SmallerXExtent	;reduce error if positive
sa_normal_x_slice:
	add	bx,wAddToErr		;normal add term to error
sa_test_source_bits:

;----------------------------------------------------------------------------;
; we are shrinking the source into the destination and the logic is that we  ;
; will be ANDing the source bits to generate one destination bit. Thus the   ;
; momment we hit a OFF bit in the loop for the source bits below we can exit ;
; out of the loop and set the destination bit off.                            ;
;----------------------------------------------------------------------------;

	test	al,dl			;test if bit is on or off
	jz	sa_make_dest_0		;destination bit to be set off

; advance mask to the next source bit
	
	shr	dl,1
	jc	sa_next_source_byte	;get the next source byte
	loop	sa_test_source_bits	;continue within the same byte
	jmp	short sa_set_dest_bit

sa_make_dest_0:

; bit in destination was loaded with 0

sa_skip_over_source:
	shr	dl,1			;next source bit position
	jc	sa_get_next_byte
	loop	sa_skip_over_source
	jmp	short sa_exit_loop
sa_get_next_byte:
	rcr	dl,1
	lodsb
	loop	sa_skip_over_source
	jmp	short sa_exit_loop

sa_next_source_byte:
	rcr	dl,1			;mask back to start of byte
	lodsb				;get next byte
	loop	sa_test_source_bits
sa_set_dest_bit:

; we are here becaus all the souce bits to be shrunk into the next destination
; bit were 1 and current destination bit thus has to be set

	or	ah,dh			;set the bit on

sa_exit_loop:
	
; shift mask to next destination bit, store and move to next byte at the
; byte boundary.

	shr	dh,1			;go to next bit for destination
	jnc	sa_same_dest_byte		;we shall still be in the same byte

; adjust mask to begining of byte, store byte and initialize for next byte

	rcr	dh,1			;move mask back to start of byte
	mov	es:[di],ah		;save byte
	inc	di			;point to next byte
	xor	ah,ah			;load all bits with 0
sa_same_dest_byte:
	dec	wLoopCount		;one more byte done
	jnz	sa_shrink_x_loop	;continue till all done

sa_x_scan_done:
	shl	dh,1			;last dst byte dirty?
	jc	sa_shrink_return	;return
	mov	es:[di],ah		;yes, store last destination byte

; End of Current Scanline

sa_shrink_return:
	ret
	

;	---------------------------------------------------
;	conversion routine for shrinking in X with ROP = OR
;	---------------------------------------------------

shrink_in_X_OR:

	lodsb				;al = src byte

	mov	dh,80h			;dh = dst bit pos, always starts from 0
	xor	ah,ah			;load all bits with 0

	xor	bx,bx			;start with 0 error

	mov	cx,SmallerXExtent	;outer loop count
	jcxz	so_shrink_return	;nothing to convert
	mov	wLoopCount,cx		;set up


;    ds:si = src byte pointer
;	dl = src bit position
;	al = cur src byte
;    es:di = dst byte pointer
;	dh = dst bit position
;	ah = cur dst byte
;	bx = current error term
;	cx = loop count

so_shrink_x_loop:
	mov	cx,wSlice		;get the slice length
	cmp	bx,0			;treat 0 as negative
	jle	so_normal_x_slice 	;slice length = wSlice
	inc	cx			;one more point for this slice
	sub	bx,SmallerXExtent	;reduce error if positive
so_normal_x_slice:
	add	bx,wAddToErr		;normal add term to error
so_test_source_bits:

;----------------------------------------------------------------------------;
; we are shrinking the source into the destination and the logic is that we  ;
; will be ORing the source bits to generate one destination bit. Thus the    ;
; momment we hit a ON bit in the loop for the source bits below we can exit  ;
; out of the loop and set the destination bit on.                            ;
;----------------------------------------------------------------------------;

	test	al,dl			;test if bit is on or off
	jnz	so_make_dest_1		;destination bit to be set on

; advance mask to the next source bit
	
	shr	dl,1
	jc	so_next_source_byte	;get the next source byte
	loop	so_test_source_bits	;continue within the same byte
	jmp	short so_reset_dest_bit

so_make_dest_1:
	or	ah,dh			;reset destination bit
so_skip_over_source:
	shr	dl,1			;next source bit position
	jc	so_get_next_byte
	loop	so_skip_over_source
	jmp	short so_exit_loop
so_get_next_byte:
	rcr	dl,1
	lodsb
	loop	so_skip_over_source
	jmp	short so_exit_loop

so_next_source_byte:
	rcr	dl,1			;mask back to start of byte
	lodsb				;get next byte
	loop	so_test_source_bits
so_reset_dest_bit:

; we are here becaus all the souce bits to be shrunk into the next destination
; bit were 0 and current destination bit was loade with 0

so_exit_loop:
	
; shift mask to next destination bit, store and move to next byte at the
; byte boundary.

	shr	dh,1			;go to next bit for destination
	jnc	so_same_dest_byte		;we shall still be in the same byte

; adjust mask to begining of byte, store byte and initialize for next byte

	rcr	dh,1			;move mask back to start of byte
	mov	es:[di],ah		;save byte
	inc	di			;point to next byte
	xor	ah,ah			;load bits with 0
so_same_dest_byte:
	dec	wLoopCount		;one more byte done
	jnz	so_shrink_x_loop	;continue till all done

so_x_scan_done:
	shl	dh,1			;last dst byte dirty?
	jc	so_shrink_return	;return
	mov	es:[di],ah		;yes, store last destination byte

; End of Current Scanline

so_shrink_return:
	ret


;	-------------------------------------------------------------
;	conversion routine for shrinking in X with ROP = COLORONCOLOR
;	-------------------------------------------------------------

shrink_in_X_COLORONCOLOR:

	cmp	FirstScanInSlice,0	;conver only for first slice
	jz	sc_shrink_return	;no conversions
	
	lodsb				;al = src byte

	mov	dh,80h			;dh = dst bit pos, always starts from 0
	mov	ah,0ffh			;load all bits with 1 

	xor	bx,bx			;start with 0 error

	mov	cx,SmallerXExtent	;outer loop count
	jcxz	sc_shrink_return	;nothing to convert
	mov	wLoopCount,cx		;set up


;    ds:si = src byte pointer
;	dl = src bit position
;	al = cur src byte
;    es:di = dst byte pointer
;	dh = dst bit position
;	ah = cur dst byte
;	bx = current error term
;	cx = loop count

sc_shrink_x_loop:
	mov	cx,wSlice		;get the slice length
	cmp	bx,0			;treat 0 as negative
	jle	sc_normal_x_slice 	;slice length = wSlice
	inc	cx			;one more point for this slice
	sub	bx,SmallerXExtent	;reduce error if positive
sc_normal_x_slice:
	add	bx,wAddToErr		;normal add term to error
sc_test_source_bits:

	test	al,dl			;test if bit is on or off
	jnz	sc_skip_over_source	;destination bit already 1

; make destination 0

	xor	ah,dh	  		;set bit off
sc_skip_over_source:
	shr	dl,1			;next source bit position
	jc	sc_get_next_byte
	loop	sc_skip_over_source
	jmp	short sc_exit_loop
sc_get_next_byte:
	rcr	dl,1
	lodsb
	loop	sc_skip_over_source
	jmp	short sc_exit_loop

sc_exit_loop:
	
; shift mask to next destination bit, store and move to next byte at the
; byte boundary.

	shr	dh,1			;go to next bit for destination
	jnc	sc_same_dest_byte	;we shall still be in the same byte

; adjust mask to begining of byte, store byte and initialize for next byte

	rcr	dh,1			;move mask back to start of byte
	mov	es:[di],ah		;save byte
	inc	di			;point to next byte
	mov	ah,0ffh			;load byte with all 1's
sc_same_dest_byte:
	dec	wLoopCount		;one more byte done
	jnz	sc_shrink_x_loop	;continue till all done

sc_x_scan_done:
	shl	dh,1			;last dst byte dirty?
	jc	sc_shrink_return	;return
	mov	es:[di],ah		;yes, store last destination byte

; End of Current Scanline

sc_shrink_return:

	ret

;----------------------------------------------------------------------------;
; the following routine combines mutiple scans from the source into one scan ;
; in a work buffer for shrinking in Y direction. The X conversion routine    ;
; then works on this scan in the work buffer. The address of the scan for the;
; next slice is updated as is the error term for the Y dda		     ;
;									     ;
; for color on color case we still have to run the ydda to take the source to;
; the start of the next scan. To check for coloroncolor we will have to add  ;
; extra code. So we let it pass through the routine with just the first scan ;
; being copied to the workspace. Here some speed is being traded for codesize;
;----------------------------------------------------------------------------;

shrink_slice:
	push	es
	push	di			;save es:di
	sub	si,xsbyte		;take back src ptr to start of scan
	les	di,lpWorkSpace		;scratch area equal in size to src scan
	mov	cx,sbmwb		;bytes in one scan
	push	di			;save
	rep	movsb			;copythe first scan
	pop	di
	mov	bx,ycurdda		;get the current error term

; update the y dda

scan_copy_loop:
	sub	bx,SmallerYExtent	
	jl	shrink_slice_done	;done with this slice

; now depending on the mode AND or OR in the next source scan
	

	push	di			;save start of work space
	mov	cx,sbmwb		;no of bytes to process

	cmp	mode,BLACKONWHITE	;AND ?
	jz	and_copy_loop		;yes

	cmp	mode,WHITEONBLACK	;OR ?
	jz	or_copy_loop		;yes

; mode is COLORONCOLOR, simply take source ptr to start of next scan

	add	si,cx			;next scan
	pop	di			;restore
	jmp	short scan_copy_loop



; or the next source into the work space

or_copy_loop:
	lodsb				;get the next source byte
	or	es:[di],al		;or it in to what is cuurently there
	inc	di			;next destination byte
	loop	or_copy_loop
	pop	di			;back to start of buffer
	jmp	short scan_copy_loop	;merge in all scans in the slice

and_copy_loop:
	lodsb
	and	es:[di],al		;and in the byte 
	inc	di			;next byte
	loop	and_copy_loop
	pop	di			;back to the start of temp buffer
	jmp	short scan_copy_loop

shrink_slice_done:

	add	bx,LargerYExtent	;update the error term
	mov	ycurdda,bx		;save the updated error term

; current value of si is for next pass

	mov	OFF_lpbmSrc,si		;update source pointer
	lds	si,lpWorkSpace		;work buffer
	add	si,xsbyte		;start area in scan

	pop	di
	pop	es			;restore destination values
shrink_slice_ret:
	ret


;----------------------------------------------------------------------------;

MonoStretchRet:
	pop	ds

cEnd	MonoStretchBlt


page

;--------------------------Public-Routine-------------------------------;
; NEAR InitBitmap(IPBITMAP FAR *,short)
; IPBITMAP FAR * lpBitmap;
; short 	 fill;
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

cProc	InitBitmap,<NEAR,PUBLIC>,<ds,si,di>

	parmD	    lpBitmap
	parmW	    fill

cBegin	InitBitmap

	cld
	lds	si,lpBitmap		;--> bitmap data
	les	di,bmBits[si]		;Get pointer to actual bits
	mov	ax,wp bmWidthPlanes[si] ;Assume small bitmap
	mov	cx,bmSegmentIndex[si]	;Is this a huge bitmap?
	jcxz	InitBitmap40		;  No, less than 64K

	mov	ax,bmHeight[si] 	;Compute number of 64K blocks
	cwd				;  and remaining scans in the
	div	bmScanSegment[si]	;  last segment
	or	ax,ax			;Incase it somehow came out zero
	jz	InitBitmap30

	mov	bx,ax			;Set loop count for number of segments
	db	I_cmpAXwordI		;CMP AX,word immediate
	errnz	InitBitmap20-$-2	;Must be skipping two bytes

InitBitmap10:
	mov	es,ax			;Set new segment selector

InitBitmap20:
	mov	ax,fill 		;Set fill value
	mov	cx,8000h		;Set fill count
	rep	stosw			;Fill 64K worth
	mov	ax,es			;Compute next segment's selector
	add	ax,bmSegmentIndex[si]
	dec	bx			;Any more 64K segments?
	jnz	InitBitmap10		;  Yes, fill them
	or	dx,dx			;Any partial bytes?
	jz	InitBitmap60		;  No, all done
	mov	es,ax			;Set selector of last segment

Initbitmap30:
	xchg	ax,dx			;Get count of remaining scans
	mul	bmWidthBytes[si]	;Compute size of the last plane

InitBitmap40:
	mov	cl,bmPlanes[si] 	;Get number of planes
	dec	cx
	jz	InitBitmap50		;Don't multiply by 1 (usual case)
	inc	cl
	mul	cx

InitBitmap50:
	xchg	ax,cx			;FIll for (ax) bytes
	shr	cx,1
	mov	ax,fill
	rep	stosw

InitBitmap60:


cEnd

sEnd
end

