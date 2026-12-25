;***********************************************************************;
;* Find Pixel & Find Not Pixel	      (c) 1988 Texas Instruments, Inc  *;
;***********************************************************************;
;* These two macros are designed to be used in place of the proposed   *;
;* find_pixel and find not pixel instructions in the 34020. Once the   *;
;* implied operands are set, one of these macro calls is performed in  *;
;* in leiu of the actual opcode.				       *;
;*								       *;
;* On return, the B file registers and status reflect the results.     *;
;*								       *;
;* Implied Operands (B file registers)				       *;
;*								       *;
;*   B2 (SADDR)  - Pixel run starting address			       *;
;*   B7 (DYDX)	 - Maximum distance to search, in pixels	       *;
;*   B8 (COLOR0) - Target value 				       *;
;*								       *;
;*  Note: If the distance (DYDX) is zero, no search is performed.      *;
;*	  A positive distance indicates a right search (ascending).    *;
;*	  A negative distance indicates a left search (descending)     *;
;*								       *;
;*  Initially, the search direction was controlled by the PBH bit      *;
;*  in the control register, but due to lower overhead, especially     *;
;*  for routines such as seedfill--which alternate search direction    *;
;*  frequently, the sign of the distance was chosen.		       *;
;*								       *;
;*   B8 (COLOR0) - Target value 				       *;
;*   B10-B14	 - Reserved registers				       *;
;*								       *;
;* Implied Operands (I/O Registers)				       *;
;*   0C00000150h - PSIZE   - Pixel size, 1,2,4,8,16,32		       *;
;*								       *;
;* After Execution:						       *;
;*   B4 (DADDR)  - Terminating address				       *;
;*   B7 (DYDX)	 - Updated count				       *;
;*   STATUS BITS - Z - If 1, pixel was found			       *;
;*   B10-B14	 - Intermediate values				       *;
;*								       *;
;*  Note: All other registers are unchanged. ie: SADDR, DYDX, COLOR1   *;
;*								       *;
;* History:							       *;
;*  2/07/88...J.G.Littleton					       *;
;***********************************************************************;
PBH	.set	0100h
ZBIT	.set	20000000h

findp	$MACRO
	getst	B14		;save status
	andni	ZBIT,B14	;reset Z bit
	setf	16,0,0
	move	SADDR,DADDR
	move	@PSIZE,B11,0	;set field size 0
	move	B11,B13
	exgf	B11,0		;  to pixel size
	move	COLOR0,B11
	zext	B11,0
	move	DYDX,DYDX
	jrz	exit_findp?
	jrnn	search_rgt?
	neg	DYDX
;
;  SADDR = Address,
;  B11	 = Target value
;  B12	 = distance
;  B13	 = pixel size
;
search_lft?
	add	B13,DADDR
lft_loop?
	move	*-DADDR,B10,0
	xor	B11,B10
	dsjne	DYDX,lft_loop?
	add	B13,DADDR
	move	DYDX,DYDX
	jrz	exit_findp?
	neg	DYDX
	movi	ZBIT,B12
	jruc	exit_findp?
;
;  SADDR = Address,
;  B11	 = Target value
;  B12	 = distance
;  B13	 = pixel size
;
search_rgt?
	move	*DADDR+,B10,0
	xor	B11,B10
	dsjne	DYDX,search_rgt?
	sub	B13,DADDR
	move	DYDX,DYDX
	jrz	exit_findp?
	movi	ZBIT,B12
exit_findp?
	or	B12,B14
	putst	B14
	$END

findnp	$MACRO
	getst	B14		;save status
	andni	ZBIT,B14	;reset Z bit
	setf	16,0,0
	move	SADDR,DADDR
	move	@PSIZE,B11,0	;set field size 0
	move	B11,B13
	exgf	B11,0		;  to pixel size
	move	COLOR0,B11
	zext	B11,0
	move	DYDX,DYDX
	jrz	exit_findnp?
	jrnn	nsearch_rgt?
;
;  SADDR = Address,
;  B11	 = Target value
;  B12	 = distance
;  B13	 = pixel size
;
	neg	DYDX
	add	B13,DADDR
nsearch_left?
	move	*-DADDR,B10,0
	xor	B11,B10
	dsjne	DYDX,nsearch_left?
	add	B13,DADDR
	move	DYDX,DYDX
	jrz	exit_findnp?
	neg	DYDX
	movi	ZBIT,B12
	jruc	exit_findp?
;
;  SADDR = Address,
;  B11	 = Target value
;  B12	 = distance
;  B13	 = pixel size
;
nsearch_rgt?
	move	*DADDR+,B10,0
	xor	B11,B10
	dsjne	DYDX,nsearch_rgt?
	sub	B13,DADDR
	move	DYDX,DYDX
	jrz	exit_findnp?
	movi	ZBIT,B12
exit_findnp?
	or	B12,B14
	putst	B14
	$END
