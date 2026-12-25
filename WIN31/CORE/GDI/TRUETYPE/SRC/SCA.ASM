         page    ,132
;---------------------------Module-Header------------------------------------------
; Module Name: SCA.ASM
;
; Contains Code moved from C to assembly to speed up the True type scan
; converter.
;
; Created:  Mon 10-June-1991
; Author:   Amit Chatterjee [amitc]
;
;         Copyright (c) Microsoft Corporation 1987, 1989, 1990, 1991
;         All Rights Reserved
;----------------------------------------------------------------------------------

	.xlist
        .286
	.list

ifdef	PROFILE

	public	SCM_Profile_1
	public	SCM_Profile_2
	public	SCM_Profile_3
	public	SCM_Profile_4
	public	SCM_Profile_5
	public	SCM_Profile_6
	public	SCM_Profile_7
	public	SCM_Profile_8
	public	SCM_Profile_9
	public	SCM_Profile_10
	public	SCM_Profile_11
	public	SCM_Profile_12
	public	SCM_Profile_13
	public	SCM_Profile_14
	public	SCM_Profile_15
	public	SCM_Profile_16
	public	SCM_Profile_17
	public	SCM_Profile_18
	public	SCM_Profile_19
	public	SCM_Profile_20
	public	SCM_Profile_21
	public	SCM_Profile_22

endif


;----------------------------------------------------------------------------------
; define mappings necessary for different memory models.
;----------------------------------------------------------------------------------

ifdef   MemL
_near   equ <far>
else
_near   equ <near>
endif

;----------------------------------------------------------------------------------
; define segment names.
;----------------------------------------------------------------------------------

ifdef   WINDOWS
  SEG_TEXT_NAME equ _SCAN_T2
  SEG_DATA_NAME equ _DATA_T2
  CLASS_DATA    equ WORD PUBLIC 'FAR_DATA'
else
  SEG_TEXT_NAME equ _TEXT
  SEG_DATA_NAME equ _DATA
  CLASS_DATA    equ WORD PUBLIC 'DATA'
endif

;----------------------------------------------------------------------------------
; start of data segment.
;----------------------------------------------------------------------------------

SEG_DATA_NAME SEGMENT CLASS_DATA

ifdef       IN_ASM

;----------------------------------------------------------------------------------
; declare global variables. these are currently defined in SC.C
;----------------------------------------------------------------------------------

extern	_jx		:word  		;current integer x value
extern	_jy		:word  		;current integer y value
extern	_endx		:word  		;end integer x value
extern	_endy		:word  		;end integer y value
extern	_px		:word  		;2 indirections to array for _jx
extern	_py		:word  		;2 indirectios to array for _jy
extern	_wideX		:word  		;byte offset to OFF part of array for _jx
extern	_wideY		:word  		;byte offset to OFF part of array for _jy
extern	_incX		:dword 		;error update in x
extern	_incY		:dword 		;error update in y
extern	_xBase		:word  		;pointer to pointer to start of X array
extern	_yBase		:word  		;pointer to pointer to start of Y array
extern	_marktype 	:word		;offset in DDA table.

;----------------------------------------------------------------------------------
; define the jump tables for the case where only Y crossings are both required first
; and follow it with the ones which are used for both X and Y crossings. Note
; that, the routines for 4th quadrants are repeated twice for efficient access,
; look at the code which accesses the function for clarity.
;----------------------------------------------------------------------------------

DDA_Funcs	label	word
		dw	@DDA_1_Y	;for 1st quadrant
		dw	@DDA_2_Y	;for 2ndt quadrant
		dw	@DDA_3_Y	;for 3rd quadrant
		dw	@DDA_4_Y	;for 4th quadrant (will not be accessed)
		dw	@DDA_4_Y	;for 4th quadrant

		dw	@DDA_1_XY	;for 1st quadrant
		dw	@DDA_2_XY	;for 2ndt quadrant
		dw	@DDA_3_XY	;for 3rd quadrant
		dw	@DDA_4_XY	;for 4th quadrant (will not be accessed)
		dw	@DDA_4_XY	;for 4th quadrant

;----------------------------------------------------------------------------------

endif

SEG_DATA_NAME ENDS
;----------------------------------------------------------------------------------
; start of the code segment.
;----------------------------------------------------------------------------------

ifdef       IN_ASM

SEG_TEXT_NAME    segment word public 'CODE'

            assume cs:SEG_TEXT_NAME
            assume ds:SEG_DATA_NAME
            assume es:nothing

;----------------------------------------------------------------------------------
; define constants
;----------------------------------------------------------------------------------

HALF 		equ	020h		;0.5 in F26Dot6 notation
HALFM 		equ	01Fh		;just less than HALF
FRACPART 	equ	03Fh		;fractional bits in F26Dot6
INTPART 	equ	-64		;integer bits in F26Dot6

; CAUTION: THE VALUE OF DO_STUBS IS SPECIALLY CHOSEN TO BE THE OFFSET TO THE
; START OF @DDA_1_XY IN THE DDA FUNCTION TABLE. PLEASE BE VERY CAREFUL WHEN
; CHANGING THIS VALUE. ALSO REFER TO THE WAY IT IS DEFINED IN SC.C

DO_STUBS	equ	10		;start off set DDA_1_XY

F_Q1		equ	0001h		;1st quadrant
F_Q2		equ	0002h		;2nd quadrant
F_Q3		equ	0004h		;3rd quadrant
F_Q4		equ	0008h		;4th quadrant
F_INTERIOR	equ	0010h		;INTERIOR
F_V_LINEAR	equ	0020h		;yb = y0 = y1
F_H_LINEAR	equ	0040h		;xb = x0 = x1
F_ONCOL		equ	0080h		;LINE (x0) is true
F_ONROW		equ	0100h		;LINE (y0) is true

QUADRANT_BITS	equ	F_Q1+F_Q2+F_Q3+F_Q4

;----------------------------------------------------------------------------------
; define macros.
;----------------------------------------------------------------------------------

		;---------------------------------------------;
		; ON:					      ;
		; mark ON transitions. 			      ;
		; pntr -> a reg pointer to pointer to array   ;
		; val  -> value of the marking		      ;
		;---------------------------------------------;
		
ON	macro	pntr, value

	mov	bx,[pntr]		;;abolute address to ON count
	inc	word ptr [bx]		;;another ON transition
	mov	cx,[bx]			;;get the count
	shl	cx,1			;;each is a word
	add	bx,cx			;;position to correct slot
	mov	cx,value		;;get the value
	mov	[bx],cx			;;save the value

	endm
		
		;---------------------------------------------;
		; ON_R					      ;
		; mark ON transitions. 			      ;
		; pntr -> a reg pointer to pointer to array   ;
		; reg  -> value of the marking		      ;
		;---------------------------------------------;
		
ON_R	macro	pntr, reg

	mov	bx,[pntr]		;;abolute address to ON count
	inc	word ptr [bx]		;;another ON transition
	mov	cx,[bx]			;;get the count
	shl	cx,1			;;each is a word
	add	bx,cx			;;position to correct slot
	mov	[bx],reg 		;;save the value

	endm

		;---------------------------------------------;
		; OFF:					      ;
		; mark OFF transitions. 		      ;
		; pntr  -> a reg pointer to pointer to array  ;
		; width -> offset to OFF part of array (bytes);
		; val   -> value of the marking		      ;
		;---------------------------------------------;

OFF	macro	pntr, width, value

	mov	bx,width		;;offset to end of OFF transitions
	add	bx,[pntr] 		;;absolute address to OFF count
	inc	word ptr [bx]		;;one more OFF transition
	mov	cx,[bx]			;;get the count
	shl	cx,1			;;each is a word
	sub	bx,cx			;;bx points to next OFF location
	mov	cx,value		;;get the crossing value
	mov	[bx],cx			;;save it.

	endm

		;---------------------------------------------;
		; OFF_R:				      ;
		; mark OFF transitions. 		      ;
		; pntr  -> a reg pointer to pointer to array  ;
		; width -> offset to OFF part of array (bytes);
		; reg    -> value of the marking		      ;
		;---------------------------------------------;

OFF_R	macro	pntr, width, reg

	mov	bx,width		;;offset to end of OFF transitions
	add	bx,[pntr] 		;;absolute address to OFF count
	inc	word ptr [bx]		;;one more OFF transition
	mov	cx,[bx]			;;get the count
	shl	cx,1			;;each is a word
	sub	bx,cx			;;bx points to next OFF location
	mov	[bx],reg		;;save it.

	endm

		;---------------------------------------------;
		; DROUND:				      ;
		; takes a register in F26Dot6 format and round;
		; it such that HALF is rounded down.	      ;
		;---------------------------------------------;

DROUND	macro	reg

	add	reg, HALFM		;;HALF-DELTA
	and	reg, INTPART		;;retain only integer part

	endm

		;---------------------------------------------;
		; LINE:					      ;
		; takes a memory variable in F26Dot6 format & ;
		; and retruns Z set if the FRAC part is HALF  ;
		; it uses CX.				      ;
		;---------------------------------------------;
		
LINE	macro	val

	mov	cx,val			;;load the value
	and	cx,FRACPART		;;isolate fraction
	cmp	cx,HALF			;;Z set if LINE is true 

	endm

		;---------------------------------------------;
		; SHIFTL6:				      ;
		; shifts AX by 6 bits into DX:AX. AX is a     ;
		; signed value.				      ;
		;---------------------------------------------;

SHIFTL6	macro	

	cwd				;;get sign into reg2
	mov	dl,ah			;;get high nibble
	sar	dx,2			;;get high 6 bits into dx
	shl	ax,6			;;position the low 10 bits

	endm

		;---------------------------------------------;
		; DSTOS:				      ;
		; stores DX:AX in a dword memory variable.    ;
		;---------------------------------------------;
		
DSTOS	macro	mem

	mov	word ptr mem, ax	;;store low word
	mov	word ptr mem+2,dx	;;store high word

	endm
		;---------------------------------------------;

;----------------------------------------------------------------------------------

;----------------------------------------------------------------------------------
; @sc_mark:
;
; This routine takes the following parameters:
;
;	int16	      *pntbx	- pointer to first xb
;	int16	      *pntby	- pointer to first yb
;	int16	      *pntx	- pointer to x0,x1,x2 etc.
;	int16	      *pnty	- pointer to y0, y1, y2 etc.
;	int16	      *pnte	- pointer to yn (last y)
;
; It takes the end points of a line generates x crossings for all scan lines 
; that cross the line. The start point of the previous line is used in case 
; the current line starts on a row or coloumn scan line and a special decision
; is made about how to handle the starting point.
;
; The data variables that are defined in the data segment of this file are 
; assumed to be all set appropriately.
;
; In case '_marktype' is DO_STUBS, the procedure also generates y crossings for 
; all veritical scan lines that intersect the line. '_marktype' has the offset
; to the start of either the set of routines that generate only Y crossings,
; or the set that does bot X and Y crossings.
;----------------------------------------------------------------------------------

; The first three parameters are passed in registers as :
;
;  BX has pntbx ;
;  AX has pntby ;
;  DX has pntx ;

@sc_mark proc _near PASCAL PUBLIC uses di si, pnty:near ptr word, pnte:near ptr word

;----------------------------------------------------------------------------------
; declare local variables
;----------------------------------------------------------------------------------

	local	x0	:word
	local	y0	:word
	local	x1	:word
	local   y1	:word
	local	xb	:word
	local	pntx	:near ptr word
	local	yb	:word
	local	pend	:near ptr word
	local	rx0	:word
	local	ry0	:word
	local	delx	:word
	local	dely	:word
	local	rhi	:dword
	local	rlo	:dword
	local	flags	:word
	local	yHALF	:word
	local	xHALF	:word

SCM_Profile_1 label near

; load xb, yb 

	mov	bx,[bx]			;get xb
	mov	xb,bx			;save it
	mov	bx,ax			;pntby
	mov	bx,[bx]			;get yb
	mov	yb,bx			;save it

; load x0, y0. Preserve x0 in CX and y0 in DX

	mov	si,dx			;get pntx
	mov	cx,[si]			;get x0
	add	si,2			;bump up.
	mov	di,pnty			;get pnty
	mov	dx,[di]			;get y0
	add	di,2			;bump up.

; if (x0,y0) is equal to (xb,yb) and (LINE x0 || LINE y0) is true, we will
; fail the call as we cannot handle this degenerate case at the start of
; the loop. Some day we should fix this.

	cmp	bx,dx			;is yb = y0
	jnz	SCM_loop		;no.
	cmp	cx,xb			;x0 = xb
	jnz	SCM_loop		;points are not equal

; (x0,y0) and (xb,yb) coincide. We will fail the call if (LINE y0) is TRUE.

	mov	bx,dx			;load the value
	and	bx,FRACPART		;isolate fraction
	cmp	bx,HALF			;Z set if LINE is true 
	jz	SCM_Err			;fail the call.

; if we are not doint stub control, we need not check for (LINE x0).

	cmp	_marktype,DO_STUBS	;x arrays to be done ?
	jnz	SCM_loop		;no.

; (x0,y0) and (xb,yb) coincide and we are going to do stub control, fail
; the call is (LINE x0) is true.

	mov	bx,cx			;load the value
	and	bx,FRACPART		;isolate fraction
	cmp	bx,HALF			;Z set if LINE is true 
	jnz	SCM_loop		;fail the call.

; we are going to fail the call. Consequently, the sc_ScanChar call would
; be failed and we will not rasterize the glyph.

SCM_Err:
	xor	ax,ax			;error code
	ret

SCM_Profile_2 label near
SCM_loop:

; load x1, y1. Keep x1 in BX and y1 in AX,

	mov	bx,[si]			;get x1
	mov	ax,[di]			;get y1.

; save x0,y0,x1,y1 and updated pntx, pnty.

	mov	x0,cx			;save
	mov	y0,dx			;save
	mov	x1,bx			;save
	mov	y1,ax			;save
	add	si,2			;bump pntx
	mov	pntx,si			;save
	add	di,2			;bump pnty
	mov	pnty,di			;save

;----------------------------------------------------------------------------------
; calculate the x and y slopes, delx and dely respectively and take an early 
; exit if the line is just a point.
;----------------------------------------------------------------------------------

	sub	bx,cx			;bx has delx
	sub	ax,dx			;ax has dely
	mov	dx,bx			;get delx
	or	dx,ax			;is it a point
	jz	SCM_Point		;get to next line

; save delx and dely

	mov	delx,bx
	mov	dely,ax

SCM_Profile_3 label near

;----------------------------------------------------------------------------------
; round the end points and obtain the integer values from them.
;----------------------------------------------------------------------------------

; round x0

	mov	cx,x0			
	DROUND	cx			;round x0 (0.5 rounded down)
	mov	rx0,cx			;rounded x0
	sar	cx,6			;get the integer part
	mov	_jx,cx			;save integer version of start x

; set a pointer to the array to hold y crossings corresponding to scan line
; x = _jx .

	shl	cx,1			;each entry is a word
	add	cx,_xBase		;locate correct entry
	mov	_px,cx			;and save it.

; round y0

	mov	cx,y0			
	DROUND	cx			;round y0 (0.5 rounded down)
	mov	ry0,cx			;rounded y0
	sar	cx,6			;get the integer part
	mov	_jy,cx			;save integer version of start y
	
; set a pointer to the array to hold x crossings corresponding to scan line
; y = _jy .

	shl	cx,1			;each entry is a word
	add	cx,_yBase		;locate correct entry
	mov	_py,cx			;and save it.

; round x1 and save the integer part only.

	mov	cx,x1			
	DROUND	cx			;round x1 (0.5 rounded down)
	sar	cx,6			;get the integer part
	mov	_endx,cx 		;save integer version of end x

; round y1 and save the integer part only.

	mov	cx,y1			
	DROUND	cx			;round y1 (0.5 rounded down)
	sar	cx,6			;get the integer part
	mov	_endy,cx 		;save integer version of end y

SCM_Profile_4 label near

;----------------------------------------------------------------------------------
; compute the quadrant that the line lies in and set flag bits accordingly. 
; Also, do the following to bump the end conditions for quadrants 2, 3 or 4:
;
; if (QUAD_2OR3 && LINE (x1)) ++endx ;
; if (QUAD_3OR4 && LINE (y1)) ++endy ;
;
; More over set yHALF and xHALF to either HALF or -HALF depending on the 
; direction of progress.
;----------------------------------------------------------------------------------

; at this point AX has dely and BX has delx.

	mov	dx,F_Q1			;assume quadrant 1.
	mov	si,HALF			;value of yHALF
	mov	di,si			;value of xHALF

; delx > 0 and dely >= 0 means Quadrant 1.

	or	bx,bx			;delx > 0 ?
	jle	SCM_Not_Q1		;no, not in quadrant 1.
	or	ax,ax			;is dely >= 0 ?
	jge	SCM_Set_Q		;yes, we are quadrant 1.

SCM_Not_Q1:

	shl	dx,1			;assume quadrant 2
	.errnz	F_Q2 - (F_Q1 SHL 1)
	neg	di			;-HALF for xHALF

; delx <= 0 and dely > 0 means Quadrant 2.

     	or	bx,bx			;delx <= 0 ?
	jg	SCM_Not_Q2		;no.
	or	ax,ax			;dely > 0 ?
	jg	SCM_Set_Q_S23		;yes, it is in quadrant 2

SCM_Not_Q2:

	shl	dx,1			;assume quadrant 3
	.errnz	F_Q3 - (F_Q2 SHL 1)
	neg	si			;-HALF for yHALF

; delx < 0 and dely <= 0 means Quadrant 3.

     	or	bx,bx			;delx < 0 ?
	jge	SCM_Not_Q3		;no.
	or	ax,ax			;dely > 0 ?
	jle	SCM_Set_Q_S23		;yes, it is in quadrant 3

SCM_Not_Q3:

	shl	dx,1			;must be in quadrant 4
	.errnz	F_Q4 - (F_Q3 SHL 1)
	neg	di			;HALF for xHALF

SCM_Set_Q_S34:

; if (LINE (y1)) ++endy 

	LINE	y1			;end on a row ?
	jnz	SCM_Set_Q		;no.
	inc	_endy			;++endy
	jmp	SCM_Set_Q		;set the quadrant.

SCM_Set_Q_S23:

; if (line (x1)) ++endx ; 

	LINE	x1			;ends on an x scan ?
	jnz	SCM_Set_Q_S3		;no.
	inc	_endx			;endx++

SCM_Set_Q_S3:

	test	dx,F_Q3			;quadrant 3 ?
	jnz	SCM_Set_Q_S34		;some more special case needed

SCM_Set_Q:

	mov	flags,dx		;save the quadrant information.
	mov	yHALF,si		;needed in calculation of r
	mov	xHALF,di		;needed in calculation of r

SCM_Profile_5 label near

;----------------------------------------------------------------------------------
; check to see if lines start on a row or a coloumn.
;----------------------------------------------------------------------------------

	LINE	y0			;does it start on a row ?
	jnz	SCM_Not_OnRow		;no.
	or	dx,F_ONROW		;does start on a row 

SCM_Not_OnRow:

	LINE	x0			;does it start on a col ?
	jnz	SCM_Not_OnCol		;no.
	or	dx,F_ONCOL		;does start on a coloumn.

SCM_Not_OnCol:

; if neither onrow nor oncol is set, we can bypass the initial conditions.

	test	dx,(F_ONROW+F_ONCOL)	;either one set ?
	jz	SCM_Test_Horizontal	;neither set.
	mov	flags,dx		;save
	
SCM_Profile_6 label near

;----------------------------------------------------------------------------------
; calculate some other attributes like INTERIOR, F_V_LINEAR or F_H_LINEAR
;----------------------------------------------------------------------------------

; F_INTERIOR is set if (x0-xb)*dy < (y0-yb)*dx. We always assume that the
; area on the right of the direction of progress is going to be filled and
; this flag is set, if the filled are is contained by an angle less than 180
; degress as defined by the three points.

	mov	si,ax			
	mov	di,bx			;DI = delx and SI = dely
	mov	ax,x0			
	sub	ax,xb			;AX = (x0 - xb)
	imul	si			;DX:AX = (x0-xb)*dy
	mov	bx,dx
	mov	cx,ax			;BX:CX has previous result.
	mov	ax,y0
	sub	ax,yb			;AX = (y0 - yb)
	imul	di			;DX:AX = (y0-yb)*dx
	sub	cx,ax
	sbb	bx,dx			;compute the difference
	mov	dx,flags		;get the flags
	jge	SCM_Test_VL		;not interior.
	or	dx,F_INTERIOR		;set flag

SCM_Profile_7 label near

SCM_TEST_VL:

; set F_V_LINEAR if yb = y0 = y1. At this time, SI has dely

	or	si,si			;is y0 = y1 ?
	jnz	SCM_Test_HL		;not horizontally linear
	mov	si,yb
	cmp	si,y0			;yb = y0 ?
	jnz	SCM_Test_HL		;not horizontally linear
	or	dx,F_V_LINEAR		;y0 = y1 = yb

SCM_TEST_HL:

; set F_H_LINEAR if xb = x0 = x1. At this time, DI has delx

	or	di,di			;is x0 = x1 ?
	jnz	SCM_Initial_Cond	;not horizontally linear
	mov	di,xb
	cmp	di,x0			;xb = x0 ?
	jnz	SCM_Initial_Cond	;not horizontally linear
	or	dx,F_H_LINEAR		;x0 = x1 = xb

SCM_Profile_8 label near

SCM_Initial_Cond:

;----------------------------------------------------------------------------------
; DX has the flags. If the starting point starts on a row or a coloumn, we 
; will decide here whether we need to generate 1, 2 or no crossings for the
; start point.
;----------------------------------------------------------------------------------

; if onrow is not set, skip this

	test	dx,F_ONROW		;starts on a row ?
	jz	SCM_First_Point_X	;no.

;----------------------------------------------------------------------------------
; the starting point is on a row. The logic for the start point in C code is
; as follows:
;
; Shift = 0;
; if (onrow) 
; {
;	if (oncol) Shift = 1 ;
;
;	if ((INTERIOR || VERT) && (((yb > y0) && QUAD_1OR2) || ((yb < y0) && QUAD_3OR4)))
;	{
;		SET (py, jx)
;	 	OFFY (jx+Shift)
;	}
;	else
;		if ((INTERIOR && QUAD_1OR2) || BOT_TO_TOP || (HORIZ && (xb > x0) && QUAD_1))
;			SET (py, jx)
;		else
;			if ((INTERIOR && QUAD_3OR4) || TOP_TO_BOT || (HORIZ && (x0 > xb) && QUAD_3))
;	 			OFFY (jx+Shift)
; }
;----------------------------------------------------------------------------------

SCM_Profile_9 label near

	mov	bx,yb			;load yb
	mov	cx,y0			;load y0
	mov	ax,xb			;load xb
	mov	di,x0			;load x0
	mov	si,_py			;[si] points to intersection array

SCM_Start_Y_1:

; the first set of conditions to test are:
; if ((INTERIOR || VERT) && (((yb > y0) && QUAD_1OR2) || ((yb < y0) && QUAD_3OR4)))

	test	dx,F_INTERIOR		;INTERIOR ?
	jnz	SCM_Start_Y_11		;yes, test the other parts of 1st cond
	test	dx,F_H_LINEAR		;VERT ?
	jz	SCM_Start_Y_2		;1st set of conditions fail.

SCM_Start_Y_11:

; check for (yb > y0 && QUAD_1OR2). Note, if QUAD_1OR2 fails, then QUAD_3OR4
; must hold in the next test and if it succeedes then QUAD_3OR4 will fail
; in the next test. 

	test	dx,(F_Q1+F_Q2)		;quadrants 1 or 2 
	jz	SCM_Start_Y_13		;no, test the next part 
	cmp	bx,cx			;is (yb > y0)
	jg	SCM_Start_Y_1_Set	;first condition satisfied.
	jmp	SCM_Start_Y_2		;go to the second set.

SCM_Start_Y_13:

; check for (yb < y0 && QUAD_3OR4). We will come here only when QUAD_1OR2 
; is false, so we need not test for QUAD_3OR4. 

	cmp	bx,cx			; is (yb < y0)
	jl	SCM_Start_Y_1_Set	;first condition satisfied.

SCM_Start_Y_2:

; the second set of conditions to test are:
; if ((INTERIOR && QUAD_1OR2) || BOT_TO_TOP || (HORIZ && (xb > x0) && QUAD_1))

	test	dx,(F_Q1+F_Q2)		;quadrants 1 or 2 ?
	jz	SCM_Start_Y_22		;test for BOT_TO_TOP
	test	dx,F_INTERIOR		;INTERIOR ?
	jnz	SCM_Start_Y_2_Set	;second set satisfied.

SCM_Start_Y_21:

; test for HORIZ && xb > x0 && QUAD_1. We skip this test if QUAD_1OR2 is zero
; as tested above.

	test	dx,F_V_LINEAR		;HORIZ ?
	jz	SCM_Start_Y_22		;test for BOT_TO_TOP
	test	dx,F_Q1			;quadrant 1 ?
	jz	SCM_Start_Y_22		;test for BOT_TO_TOP
	cmp	ax,di			;is xb > x0 ?
	jg	SCM_Start_Y_2_Set	;second set satisfied.

SCM_Start_Y_22:

; test for BOT_TO_TOP ie, (yb < y0 < y1). BX has yb, CX has y0

	cmp	bx,cx			;is yb < y0
	jge	SCM_Start_Y_3		;no, check next condition.
	cmp	cx,y1			;is y0 < y1 ?
	jl	SCM_Start_Y_2_Set	;2nd set of conditions met.

SCM_Start_Y_3:

; the third set of conditions to test are:
; if ((INTERIOR && QUAD_3OR4) || TOP_TO_BOT || (HORIZ && (x0 > xb) && QUAD_3))

	test	dx,(F_Q3+F_Q4)		;quadrants 3 or 4 ?
	jz	SCM_Start_Y_32		;test for TOP_TO_BOTTOM
	test	dx,F_INTERIOR		;INTERIOR ?
	jnz	SCM_Start_Y_3_Set	;third set satisfied

SCM_Start_Y_31:

; test for HORIZ && xb < x0 && QUAD_3. We skip this test if QUAD_3OR4 is 0
; as tested above.

	test	dx,F_V_LINEAR		;HORIZ ?
	jz	SCM_Start_Y_32		;test for TOP_TO_BOTTOM
	test	dx,F_Q3			;quadrant 3 ?
	jz	SCM_Start_Y_32		;test for TOP_TO_BOTTOM
	cmp	ax,di			;is xb > x0 ?
	jl	SCM_Start_Y_3_Set	;third set satisfied.

SCM_Start_Y_32:

; test for TOP_TO_BOT ie, (y1 < y0 < yb)

	cmp	bx,cx			;is yb > y0
	jle	SCM_First_Point_X	;none of the three conds match.
	cmp	cx,y1			;is y0 > y1 ?
	jg	SCM_Start_Y_3_Set	;3rd set of conditions met.
	jmp	SCM_First_Point_X	;none of the three conds match.

SCM_Start_Y_1_Set:

; SET (py, jx) and OFFY (jx+shift). [SI] points to array for _jy.

	ON	si, _jx			;set one ON transition.
	jmp	SCM_Start_Y_3_Set	;record an OFF transition also.

SCM_Start_Y_2_Set:

; SET (py, jx).

	ON	si, _jx			;set one ON transition.
	jmp	SCM_First_Point_X	;none of the three conds match.

SCM_Start_Y_3_Set:

; OFFY (py, jx+shift)

; get the crossing value and adjust it if the start point also falls on a 
; coloumn scan line.

	mov	ax, _jx			;value of the intersection
	test	dx,F_ONCOL		;does it start on a col too ?
	jz	SCM_Start_Y_3_Set_1	;no.
	inc	ax			;we must include the crossing.

SCM_Start_Y_3_Set_1:

	OFF_R	si, _wideY, ax		;mark an OFF transition.

;----------------------------------------------------------------------------------
; If _marktype is DO_STUBS, we need to special case the starting point for the 
; x scan line array if the first point is also on a coloumn scan line.
;----------------------------------------------------------------------------------

SCM_First_Point_X:

;		DX  has flags

	test	dx,F_ONCOL		;starts on a coloumn ?
	jz	SCM_Test_Horizontal	;no.
	cmp	_marktype,DO_STUBS	;x arrays to be done ?
	jnz	SCM_Test_Horizontal	;no.

; we need to find out if any special markings are needed for the X scan lines
; for the first point.

;----------------------------------------------------------------------------------
; the starting point is on a col. The logic for the start point in C code is
; as follows:
;
; Shift = 0 ;
; if (oncol && _marktype == DO_STUBS)
; {
;	if (onrow) Shift = 1 ;
;
;	if ((INTERIOR || HORIZ) && (((xb > x0) && QUAD_1OR4) || ((xb < x0) && QUAD_2OR3)))
;	{
;		SET (px, jy)
;	 	OFFX (jy+Shift)
;	}
;	else
;		if ((INTERIOR && QUAD_2OR3) || RGHT_TO_LFT || (VERT && (yb > y0) && QUAD_2))
;			SET (px, jy)
;		else
;			if ((INTERIOR && QUAD_1OR4) || LFT_TO_RGHT || (VERT && (y0 > yb) && QUAD_4))
;	 			OFFX (jy+Shift)
; }
;----------------------------------------------------------------------------------

SCM_Profile_10 label near

	mov	bx,yb			;load yb
	mov	cx,y0			;load y0
	mov	ax,xb			;load xb
	mov	di,x0			;load x0
	mov	si,_px			;[si] points to intersection array

SCM_Start_X_1:

; the first set of conditions to test are:
; if ((INTERIOR || HORIZ) && (((xb > x0) && QUAD_1OR4) || ((xb < x0) && QUAD_2OR3)))

	test	dx,F_INTERIOR		;INTERIOR ?
	jnz	SCM_Start_X_11		;yes, test the other parts of 1st cond
	test	dx,F_V_LINEAR		;HORIZ ?
	jz	SCM_Start_X_2		;1st set of conditions fail.

SCM_Start_X_11:

; check for (xb > x0 && QUAD_1OR4). Note, if QUAD_1OR4 fails, then QUAD_2OR3
; must hold in the next test and if it succeedes then QUAD_2OR3 will fail
; in the next test. 

	test	dx,(F_Q1+F_Q4)		;quadrants 1 or 4 
	jz	SCM_Start_X_13		;no, test the next part 
	cmp	ax,di			;is (xb > x0)
	jg	SCM_Start_X_1_Set	;first condition satisfied.
	jmp	SCM_Start_X_2		;go to the second set.

SCM_Start_X_13:

; check for (xb < x0 && QUAD_2OR3). We will come here only when QUAD_1OR4 
; is false, so we need not test for QUAD_2OR3. 

	cmp	ax,di			; is (xb < x0)
	jl	SCM_Start_X_1_Set	;first condition satisfied.

SCM_Start_X_2:

; the second set of conditions to test are:
; if ((INTERIOR && QUAD_2OR3) || RGHT_TO_LFT || (VERT && (yb > y0) && QUAD_2))

	test	dx,(F_Q2+F_Q3)		;quadrants 2 or 3 ?
	jz	SCM_Start_X_22		;test for RGHT_TO_LFT
	test	dx,F_INTERIOR		;INTERIOR ?
	jnz	SCM_Start_X_2_Set	;second set satisfied

SCM_Start_X_21:

; test for VERT && (yb > y0) && QUAD_2. We skip this test if QUAD_2OR3 is 
; tested false above.

	test	dx,F_V_LINEAR		;HORIZ ?
	jz	SCM_Start_X_22		;try next part
	test	dx,F_Q2			;quadrant 2 ?
	jz	SCM_Start_X_22		;try third set
	cmp	bx,cx			;is yb > y0 ?
	jg	SCM_Start_X_2_Set	;second set satisfied.

SCM_Start_X_22:

; test for RGHT_TO_LFT, ie, x1 < x0 < xb 

	cmp	ax,di			;is xb > x0
	jle	SCM_Start_X_3		;no, check third set
	cmp	di,x1			;is x0 > x1 ?
	jg	SCM_Start_X_2_Set	;2nd set of conditions met.

SCM_Start_X_3:

; the third set of conditions to test are:
; if ((INTERIOR && QUAD_1OR4) || LFT_TO_RGHT || (VERT && (y0 > yb) && QUAD_4))

	test	dx,(F_Q1+F_Q4)		;quadrants 1 or 4 ?
	jz	SCM_Start_X_32		;test for LFT_TO_RGHT
	test	dx,F_INTERIOR		;INTERIOR ?
	jnz	SCM_Start_X_3_Set	;third set satisfied

SCM_Start_X_31:

; test for VERT && y0 > yb && QUAD_4. We skip this test if QUAD_1OR4 is 0
; as tested above.

	test	dx,F_H_LINEAR		;VERT ?
	jz	SCM_Start_X_32		;test for LFT_TO_RGHT
	test	dx,F_Q4			;quadrant 4 ?
	jz	SCM_Start_X_32		;test for LFT_TO_RGHT
	cmp	cx,bx			;is y0 > yb ?
	jg	SCM_Start_X_3_Set	;third set satisfied.

SCM_Start_X_32:

; test for LFT_TO_RGHT ie, (xb < x0 < x1)

	cmp	ax,di			;is xb < x0 ?
	jge	SCM_Test_Horizontal	;none of the three conds match.
	cmp	di,x1			;is x0 < x1 ?
	jl	SCM_Start_X_3_Set	;3rd set of conditions met.
	jmp	SCM_Test_Horizontal	;none of the three conds match.

SCM_Start_X_1_Set:

; SET (px, jy) and OFFX (jy+shift). [SI] points to array for _jx.

	ON	si, _jy			;set one ON transition.
	jmp	SCM_Start_X_3_Set	;record an OFF transition also.

SCM_Start_X_2_Set:

; SET (px, jy).

	ON	si, _jy			;set one ON transition.
	jmp	SCM_Test_Horizontal	;proceed ahead

SCM_Start_X_3_Set:

; OFFY (px, jy+shift)

; get the crossing value and adjust it if the start point also falls on a 
; coloumn scan line.

	mov	ax, _jy			;value of the intersection
	test	dx,F_ONROW		;does it start on a col too ?
	jz	SCM_Start_X_3_Set_1	;no.
	inc	ax			;we must include the crossing.

SCM_Start_X_3_Set_1:

	OFF_R	si, _wideX, ax		;mark an OFF transition.

;--------------------TEST FOR HORIZONTAL LINES-------------------------------------
;----------------------------------------------------------------------------------
; special case horizontal lines. We do not need any DDA for this.
;----------------------------------------------------------------------------------
SCM_Profile_11 label near
SCM_Test_Horizontal:

	mov	ax,_jy			;start integer y
	cmp	ax,_endy		;same as end integer y 
	jnz	SCM_Test_Vertical      	;not a horizontal line.

SCM_Profile_12 label near
;----------------------------------------------------------------------------------
; if we are not doing drop-out and stub control, we do not have to deal with
; horizontal lines.
;----------------------------------------------------------------------------------

	cmp	_marktype,DO_STUBS	;stubs and drop-out control needed ?
	jnz	SCM_Next		;next line

;----------------------------------------------------------------------------------
; DX has flags, for Quadrants 2 and 3 x will proceed in negative direction 
; and for Quadrants 1 and 4 it will go in the positive X direction. Separate
; these cases.
;----------------------------------------------------------------------------------

	mov	si,_px			;[si] points to array for _jx
	test	dx,(F_Q1+F_Q4)		;quadrants 1 or 4?
	jnz	SCM_H_1OR4		;yes.

SCM_H_2OR3:

; pend = _xBase + endx

	mov	bx,_endx		;last x coordinate
	shl	bx,1			;each is for a word
	add	bx,_xBase		;get the adress of the first pointer
	mov	di,bx			;value of _pend

; px--

	sub	si,2			;px--

SCM_H_2OR3_Loop:
SCM_Profile_13 label near

; record _jy for all x scan lines till _endx is reached.

	cmp	si,di			;check end condition 
	jb	SCM_Next		;next line

; SET (px, jy)	DI points to proper array, ax has _jy.

	ON_R	si, ax			;set another ON crossing, val in AX

; --px;

	sub	si,2			;go to previous line.
	jmp	SCM_H_2OR3_Loop		;continue

SCM_H_1OR4:

; if (onrow && QUAD_1) ++jy ; AX has _jy

	test	dx,F_ONROW		;on a row ?
	jz	SCM_H_1OR4_1		;no.
	test	dx,F_Q1			;QUAD_1 ?
	jz	SCM_H_1OR4_1		;no.
	inc	ax			;bump it up.

SCM_H_1OR4_1:
	
; if (oncol) ++px ;   SI has _px.

	test	dx,F_ONCOL		;oncol ?
	jz	SCM_H_1OR4_2		;no.
	add	si,2			;++px 

SCM_H_1OR4_2:

; pend = _xBase + endx

	mov	bx,_endx		;last x coordinate
	shl	bx,1			;each is for a word
	add	bx,_xBase		;get the adress of the first pointer
	mov	di,bx			;value of _pend 

SCM_H_1OR4_Loop:
SCM_Profile_14 label near

; while (px < pend)

	cmp	si,di			;still  more to go ?
	jae	SCM_Next		;next line

; OFFX (jy). ax has _jy

	OFF_R	si, _wideX, ax		;another OFF crossing, ax has value.

; ++px 

	add	si,2			;next array pointer location
	jmp	SCM_H_1OR4_Loop
	
;--------------------TEST FOR VERTICAL LINES-------------------------------------
;----------------------------------------------------------------------------------
; special case vertical lines. We do not need any DDA for this.
;----------------------------------------------------------------------------------

SCM_Profile_15 label near
SCM_Test_Vertical:

	mov	ax,_jx			;start integer x
	cmp	ax,_endx		;same as end integer x 
	jnz	SCM_Set_DDA      	;not a vertical line.

;----------------------------------------------------------------------------------
; DX has flags, for Quadrants 1 and 2 y will proceed in positive direction 
; and for Quadrants 2 and 3 it will go in the negative direction. Separate
; these cases.
;----------------------------------------------------------------------------------

SCM_Profile_16 label near

	mov	si,_py			;[si] points to array for _jy
	test	dx,(F_Q3+F_Q4)		;quadrants 3 or 4?
	jnz	SCM_V_3OR4		;yes.

; we have a vertical line in quadrants 1 or 2. Adjust the the start y coord 
; if we start on a row as we have already processed it.

	test	dx,F_ONROW		;starting on a row ?
	jz	SCM_V_1OR2		;no.
	add	si,2			;start at next scan

SCM_V_1OR2:

; pend = _yBase + endy

	mov	bx,_endy		;last y coordinate
	shl	bx,1			;each is for a word
	add	bx,_yBase		;get the adress of the first pointer
	mov	di,bx			;value of _pend 

SCM_V_1OR2_Loop:
SCM_Profile_17 label near

; while (py < endy)

	cmp	si,di			;check end condition 
	jae	SCM_Next		;next line

; SET (py, jx)	SI points to proper array, ax has _jx.

	ON_R	si, ax			;set another ON crossing, val in AX

; ++py;

	add	si,2			;go to next scan's array
	jmp	SCM_V_1OR2_Loop		;continue

SCM_V_3OR4:

; if (oncol && QUAD_4) ++jx ; AX has _jx

	test	dx,F_ONCOL		;on a col ?
	jz	SCM_V_3OR4_1		;no.
	test	dx,F_Q4			;QUAD_4 ?
	jz	SCM_V_3OR4_1		;no.
	inc	ax			;bump it up.

SCM_V_3OR4_1:
	
; pend = _yBase + endy

	mov	bx,_endy		;last y coordinate
	shl	bx,1			;each is for a word
	add	bx,_yBase		;get the adress of the first pointer
	mov	di,bx			;value of _pend

; --py

	sub	si,2			;--py ;

SCM_V_3OR4_Loop:
SCM_Profile_18 label near

; while (py >= pend)

	cmp	si,di			;still  more to go ?
	jb	SCM_Next		;next line

; OFFY (jx). ax has _jx

	OFF_R	si, _wideY, ax		;another OFF crossing, ax has value.

; --py 

	sub	si,2			;next array pointer location
	jmp	SCM_V_3OR4_Loop

;-------------------------INITIAL CONDS FOR DDA------------------------------------
;----------------------------------------------------------------------------------	
; set up the initial conditions for the DDA.
;----------------------------------------------------------------------------------	

SCM_Set_DDA:
SCM_Profile_19 label near

	mov	si,_py			;[si] points to array for _jy
	mov	di,_px			;[di] points to array fot _jx
	mov	bx,dx			;have the flags in here

;----------------------------------------------------------------------------------	
; compute _incX and _incY
;----------------------------------------------------------------------------------	

; _incX = LSH (delx)

	mov	ax,delx			;load delx
	SHIFTL6				;dx:ax has result
	DSTOS	_incX			;save it.

; _incX = LSH (dely)

	mov	ax,dely			;load dely
	SHIFTL6				;dx:ax has result
	DSTOS	_incY			;save it.

;----------------------------------------------------------------------------------	
; adjust the starting and ending conditions where necessary: We also want to
; update xHALF and yHALF so that rhi and rlo can be computed once for all 
; cases. The logic is:
;
; if (QUAD_1OR2 && onrow)
;    ++jy, ++py, yHALF += (HALF+HALF) ;
; if (QUAD_1OR4 && oncol)
;    ++jx, ++px, xHALF += (HALF+HALF) ;
;
;----------------------------------------------------------------------------------	


	test	bx,F_ONROW		;starts on a row ?
	jz	SCM_Set_DDA_1		;no.
	test	bx,F_Q1+F_Q2		;quadrants 1 or 2 ?
	jz	SCM_Set_DDA_1		;no.

; ++jy, ++py, yHALF += HALF+HALF

	inc	_jy			;++jy
	add	si,2			;++py
	add	yHALF,HALF+HALF		;update yHALF
	jmp	SCM_Set_DDA_r		;compute r

SCM_Set_DDA_1:

	test	bx,F_ONCOL		;starts on a col ?
	jz	SCM_Set_DDA_r		;no.
	test	bx,F_Q1+F_Q4		;quadrants 1 or 4 ?
	jz	SCM_Set_DDA_r		;no.

; ++jx, ++px, xHALF += HALF+HALF

	inc	_jx			;++jx
	add	di,2			;++px
	add	xHALF,HALF+HALF		;update xHALF

SCM_Set_DDA_r:
;----------------------------------------------------------------------------------	
; compute r as follows:
;
; 	rhi = (ry0 - y0 + HALF) * dx
;	rlo = (rx0 - x0 + HALF) * dy
;	r   = rhi - rl0
;----------------------------------------------------------------------------------	

	push	bx			;save flags

; compute rlo

	mov	ax,rx0			;rx0
	sub	ax,x0			;rx0 - x0
	add	ax,xHALF		;rx0 - x0 + xHALF
	imul	dely			;rlo
	mov	cx,dx			

; compute rhi

	mov	bx,ax			;CX:BX has rlo
	mov	ax,ry0			;ry0
	sub	ax,y0			;ry0 - y0
	add	ax,yHALF		;ry0 - y0 + yHALF
	imul	delx			;rhi

; compute r = rhi - rlo and keep results in DX:AX

	sub	ax,bx			;subtract low word
	sbb	dx,cx			;DX:AX has r

	pop	bx			;restore flags

;----------------------NOW INVOKE THE PROPER DDA-----------------------------------
;----------------------------------------------------------------------------------
; BX still has the flag, get the address of the appropriate DDA function and
; call it. 
;----------------------------------------------------------------------------------

SCM_Start_DDA:
SCM_Profile_20 label near

; _r is in DX:AX, _py is in SI and _px is in DI. These values are assumed 
; by all the DDA routines. Also, _marktype is either 0 or 5*2, so that 
; adding it to BX & ((QUADRANT_BITS SHR 1) SHL 1) will give us the correct
; table address.

	
	and	bx,((QUADRANT_BITS SHR 1) SHL 1)
	add	bx,_marktype		;position to correct address
	call	DDA_Funcs[bx]		;call DDA

SCM_Next:
SCM_Profile_21 label near

; if there are more line, we should proceed ahead.

	mov	di,pnty			;get the pointer to next y
	cmp	di,pnte			;gone past the end ?
	ja	SCM_Ret			;yes.

; for next line, xb = x0, yb = y0, x0 = x1, y0 = y1, x1 = *pntx++, y1 = *pnty++
; update xb, yb and go back to scm_loop with new x0 in cx and newy y0 in dx
; and pntx in SI, pnty in DI

	mov	cx,x0			;load x0
	mov	xb,cx			;new xb
	mov	cx,x1			;new x0
	mov	dx,y0			;load y0
	mov	yb,dx			;new yb
	mov	dx,y1			;new y0
	mov	si,pntx			;pointer to x1
	jmp	scm_loop		;carry on.

SCM_Point:

; we come here when (x0,y0) is equal to (x1,y1) and we have a point. We 
; will ignore the point. However, for the next iteration we will not 
; update (xb,yb) else (xb,yb) will be the same as (x0,y0) and we will 
; actually have 2 instead of 3 distinct point for the next iteration and
; the INTERIOR calculation would get messed up.

	mov	di,pnty			;get the pointer to next y
	cmp	di,pnte			;gone past the end ?
	ja	SCM_Ret			;yes.

; for next line, x0 = x1, y0 = y1, x1 = *pntx++, y1 = *pnty++. xb, yb remain
; unchanged. Go back to scm_loop with new x0 in cx and newy y0 in dx
; and pntx in SI, pnty in DI

	mov	cx,x1			;new x0
	mov	dx,y1			;new y0
	mov	si,pntx			;pointer to x1
	jmp	scm_loop		;carry on.

SCM_Ret:
SCM_Profile_22 label near

; all done.
	mov	ax,1			;successful.
	ret

@sc_mark endp

;---------------------START OF THE 8 DDAS------------------------------------------

@DDA_1_XY   proc _near pascal public uses bp

        align   2

; DX:AX has error, SI has _py and DI has _px

	mov	bp,_jy			;load one of the crossings
	or	dx,dx			;check hiword of error 
	jl	@DDA_1_XY_Neg_Err	;r < 0
	jg	@DDA_1_XY_Pos_Err	;r > 0

@DDA_1_XY_Loop:

	or	ax,ax			;check loword
	je	@DDA_1_XY_Neg_Err	;r <= 0

@DDA_1_XY_Pos_Err:


; r > 0. 
; if (jx == endx) we are done.

	mov	cx,_jx			;current x scan value
	cmp	cx, _endx		;are we done ?
	jz	@DDA_1_XY_Ret		;yes.

; mark another off transition

	OFF_R	di, _wideX, bp		;mark off another OFF transition

; update to the next scan line.

	add	di,2			;next x scan line
	inc	_jx			;next x value.

; update the error term in DX:AX

	sub	ax, word ptr _incY
	sbb	dx, word ptr _incY+2 

; back to the start of the loop.

	jg	@DDA_1_XY_Pos_Err	;r > 0
	je	@DDA_1_XY_Loop		;yet to decide sign of r

; fall through if r negative

@DDA_1_XY_Neg_Err:

; r <= 0 

	cmp	bp,_endy		;are we done ?
	jz	@DDA_1_XY_Ret		;yes.

; SET (py, jx)

	ON	si, _jx			;mark another ON transition.

; update to the next y scan line.

	add	si,2			;next y scan line
	inc	bp			;next y value

; update the error term

	add	ax, word ptr _incX
	adc	dx, word ptr _incX+2

; back to the start of the loop.

	jl	@DDA_1_XY_Neg_Err	;r < 0
	jg	@DDA_1_XY_Pos_Err	;r > 0
	jmp	@DDA_1_XY_Loop		;still to decide sign of r

@DDA_1_XY_Ret:

	ret

@DDA_1_XY endp
;----------------------------------------------------------------------------------
@DDA_2_XY   proc _near pascal public uses bp

        align   2


; DX:AX has error, SI has _py and DI has _px

	mov	bp,_jy			;load one of the crossings
	or	dx,dx			;check hiword of error 
	jg	@DDA_2_XY_Pos_Err	;r > 0
	jl	@DDA_2_XY_Neg_Err	;r < 0

@DDA_2_XY_Loop:

	or	ax,ax			;r = 0 ?
	jne	@DDA_2_XY_POS_Err	;r > 0

@DDA_2_XY_Neg_Err:

; r <= 0. 
; if (jx == endx) we are done.

	mov	cx,_jx			;current x scan value
	cmp	cx, _endx		;are we done ?
	jz	@DDA_2_XY_Ret		;yes.

; update the scanline variables.

	sub	di,2			;previous x scan line pointer
	dec	_jx			;previous x scan line value
	ON_R	di, bp			;mark another ON transition.

; update the error term in DX:AX

	add	ax, word ptr _incY
	adc	dx, word ptr _incY+2 

; back to the start of the loop.

	jl	@DDA_2_XY_Neg_Err	;r < 0
	je	@DDA_2_XY_Loop		;undecided yet

@DDA_2_XY_Pos_Err:

; r > 0 

	cmp	bp,_endy		;are we done ?
	jz	@DDA_2_XY_Ret		;yes.

; SET (py, jx)

	ON	si, _jx			;mark another ON transition.

; update to the next y scan line.

	add	si,2			;next y scan line
	inc	bp			;next y value

; update the error term

	add	ax, word ptr _incX
	adc	dx, word ptr _incX+2

; back to the start of the loop.

	jg	@DDA_2_XY_Pos_Err	;r > 0
	jl	@DDA_2_XY_Neg_Err	;r < 0
	jmp	@DDA_2_XY_Loop		;decide sign of r

@DDA_2_XY_Ret:

	ret

@DDA_2_XY endp
;----------------------------------------------------------------------------------
@DDA_3_XY   proc _near pascal public uses bp

        align   2

; DX:AX has error, SI has _py and DI has _px

	mov	bp,_jy			;load one of the crossings
	or	dx,dx			;check hiword of error 
	jl	@DDA_3_XY_Neg_Err	;r < 0
	jg	@DDA_3_XY_Pos_Err	;r > 0

@DDA_3_XY_Loop:

	or	ax,ax			;check loword
	je	@DDA_3_XY_Neg_Err	;r <= 0

@DDA_3_XY_Pos_Err:

; r > 0. 
; if (jx == endx) we are done.

	mov	cx,_jx			;current x scan value
	cmp	cx, _endx		;are we done ?
	jz	@DDA_3_XY_Ret		;yes.

; update the scanline variables.

	sub	di,2			;previous x scan line pointer
	dec	_jx			;previous x scan line value
	ON_R	di, bp			;mark another ON transition.

; update the error term in DX:AX

	add	ax, word ptr _incY
	adc	dx, word ptr _incY+2 

; back to the start of the loop.

	jg	@DDA_3_XY_Pos_Err	;r > 0
	je	@DDA_3_XY_Loop		;undecided about r

; fall through for r < 0

@DDA_3_XY_Neg_Err:

; r <= 0 

	cmp	bp,_endy		;are we done ?
	jz	@DDA_3_XY_Ret		;yes.

; update the scan line variables.

	sub	si,2			;pointer to previous y scan line
	dec	bp			;value of previous y scan line 
	OFF	si, _wideY, _jx		;mark another OFF transition.

; update the error term

	sub	ax, word ptr _incX
	sbb	dx, word ptr _incX+2

; back to the start of the loop.

	jg	@DDA_3_XY_Pos_Err	;r > 0
	jl	@DDA_3_XY_Neg_Err	;r < 0
	jmp	@DDA_3_XY_Loop		;decide on sign of r

@DDA_3_XY_Ret:

	ret

@DDA_3_XY endp
;----------------------------------------------------------------------------------
@DDA_4_XY   proc _near pascal public uses bp

        align   2

; DX:AX has error, SI has _py and DI has _px

	mov	bp,_jy			;load one of the crossings
	or	dx,dx			;check hiword of error 
	jl	@DDA_4_XY_Neg_Err	;r < 0
	jg	@DDA_4_XY_Pos_Err	;r > 0

@DDA_4_XY_Loop:

	or	ax,ax			;check loword
	jne	@DDA_4_XY_Pos_Err	;r > 0

@DDA_4_XY_Neg_Err:


; r <= 0. 
; if (jx == endx) we are done.

	mov	cx,_jx			;current x scan value
	cmp	cx, _endx		;are we done ?
	jz	@DDA_4_XY_Ret		;yes.

	OFF_R	di, _wideX, bp		;mark another OFF transition.

; update the scanline variables.

	add	di,2			;next x scan line pointer
	inc	_jx			;next x scan line value

; update the error term in DX:AX

	sub	ax, word ptr _incY
	sbb	dx, word ptr _incY+2 

; back to the start of the loop.

	jl	@DDA_4_XY_Neg_Err	;r < 0
	je	@DDA_4_XY_Loop		;undecided about r

; fall through and decide sign of r

@DDA_4_XY_Pos_Err:

; r > 0 

	cmp	bp,_endy		;are we done ?
	jz	@DDA_4_XY_Ret		;yes.

; update the scan line variables.

	sub	si,2			;pointer to previous y scan line
	dec	bp			;value of previous y scan line 
	OFF	si, _wideY, _jx		;mark another OFF transition.

; update the error term

	sub	ax, word ptr _incX
	sbb	dx, word ptr _incX+2

; back to the start of the loop.

	jl	@DDA_4_XY_Neg_Err	;r < 0
	jg	@DDA_4_XY_Pos_Err	;r > 0
	jmp	@DDA_4_XY_Loop		;decide on sign of r

@DDA_4_XY_Ret:

	ret

@DDA_4_XY endp
;----------------------------------------------------------------------------------
@DDA_1_Y   proc _near pascal public uses bp

        align   2

; DX:AX has error, SI has _py and DI has _px

	mov	bp,_jx			;load the current crossing value
	mov	di,_jy			;value of current scan line
	or	dx,dx			;check hiword of error 
	jl	@DDA_1_Y_Neg_Err	;r < 0
	jg	@DDA_1_Y_Pos_Err	;r > 0

@DDA_1_Y_Loop:

	or	ax,ax			;check loword
	je	@DDA_1_Y_Neg_Err	;r <= 0

@DDA_1_Y_Pos_Err:


; r > 0. 
; if (jx == endx) we are done.

	cmp	bp, _endx		;are we done ?
	jz	@DDA_1_Y_Ret		;yes.
	inc	bp			;jx++

; update the error term in DX:AX

	sub	ax, word ptr _incY
	sbb	dx, word ptr _incY+2 

; back to the start of the loop.

	jg	@DDA_1_Y_Pos_Err	;r > 0
	je	@DDA_1_Y_Loop		;decide on sign of r

; fall through for r < 0

@DDA_1_Y_Neg_Err:

; r <= 0 

	cmp	di,_endy		;are we done ?
	jz	@DDA_1_Y_Ret		;yes.
	ON_R	si, bp			;another ON transition.

; update the scan line variables.

	add	si,2			;pointer to next y scan line
	inc	di			;next y scan line

; update the error term

	add	ax, word ptr _incX
	adc	dx, word ptr _incX+2

; back to the start of the loop.

	jl	@DDA_1_Y_Neg_Err	;r < 0
	jg	@DDA_1_Y_Pos_Err	;r > 0
	jmp	@DDA_1_Y_Loop		;decide on sign of r

@DDA_1_Y_Ret:

	ret

@DDA_1_Y endp
;----------------------------------------------------------------------------------
@DDA_2_Y   proc _near pascal public uses bp

        align   2

; DX:AX has error, SI has _py and DI has _px

	mov	bp,_jx			;load the current crossing value
	mov	di,_jy			;value of current scan line
	or	dx,dx			;check hiword of error 
	jl	@DDA_2_Y_Neg_Err	;r < 0
	jg	@DDA_2_Y_Pos_Err	;r > 0

@DDA_2_Y_Loop:

	or	ax,ax			;check loword
	jne	@DDA_2_Y_Pos_Err	;r > 0

@DDA_2_Y_Neg_Err:

; r <= 0. 
; if (jx == endx) we are done.

	cmp	bp, _endx		;are we done ?
	jz	@DDA_2_Y_Ret		;yes.
	dec	bp			;jx--

; update the error term in DX:AX

	add	ax, word ptr _incY
	adc	dx, word ptr _incY+2 

; back to the start of the loop.

	jl	@DDA_2_Y_Neg_Err	;r < 0
	je	@DDA_2_Y_Loop		;undecided about r

; decide sign of r

@DDA_2_Y_Pos_Err:

; r > 0 

	cmp	di,_endy		;are we done ?
	jz	@DDA_2_Y_Ret		;yes.
	ON_R	si, bp			;another ON transition.

; update the scan line variables.

	add	si,2			;pointer to next y scan line
	inc	di			;next y scan line

; update the error term

	add	ax, word ptr _incX
	adc	dx, word ptr _incX+2

; back to the start of the loop.

	jl	@DDA_2_Y_Neg_Err	;r < 0
	jg	@DDA_2_Y_Pos_Err	;r > 0
	jmp	@DDA_2_Y_Loop		;decide on sign of r

@DDA_2_Y_Ret:

	ret

@DDA_2_Y endp
;----------------------------------------------------------------------------------
@DDA_3_Y   proc _near pascal public uses bp
	   
        align   2

; DX:AX has error, SI has _py and DI has _px

	mov	bp,_jx			;load the current crossing value
	mov	di,_jy			;value of current scan line
	or	dx,dx			;check hiword of error 
	jl	@DDA_3_Y_Neg_Err	;r < 0
	jg	@DDA_3_Y_Pos_Err	;r > 0

@DDA_3_Y_Loop:

	or	ax,ax			;check loword
	je	@DDA_3_Y_Neg_Err	;r <= 0

@DDA_3_Y_Pos_Err:

; r > 0. 
; if (jx == endx) we are done.

	cmp	bp, _endx		;are we done ?
	jz	@DDA_3_Y_Ret		;yes.
	dec	bp			;jx--

; update the error term in DX:AX

	add	ax, word ptr _incY
	adc	dx, word ptr _incY+2 

; back to the start of the loop.

	jg	@DDA_3_Y_Pos_Err	;r > 0
	je	@DDA_3_Y_Loop		;undecided about r

; fall through for r < 0

@DDA_3_Y_Neg_Err:

; r <= 0 

	cmp	di,_endy		;are we done ?
	jz	@DDA_3_Y_Ret		;yes.

; update the scan line variables.

	sub	si,2			;pointer to previous y scan line
	dec	di			;previous y scan line
	OFF_R	si, _wideY, bp		;another ON transition.

; update the error term

	sub	ax, word ptr _incX
	sbb	dx, word ptr _incX+2

; back to the start of the loop.

	jl	@DDA_3_Y_Neg_Err	;r < 0
	jg	@DDA_3_Y_Pos_Err	;r > 0
	jmp	@DDA_3_Y_Loop		;decide on sign of r

@DDA_3_Y_Ret:

	ret

@DDA_3_Y endp
;----------------------------------------------------------------------------------
@DDA_4_Y   proc _near pascal public uses bp

        align   2

; DX:AX has error, SI has _py and DI has _px

	mov	bp,_jx			;load the current crossing value
	mov	di,_jy			;value of current scan line
	or	dx,dx			;check hiword of error 
	jl	@DDA_4_Y_Neg_Err	;r < 0
	jg	@DDA_4_Y_Pos_Err	;r > 0

@DDA_4_Y_Loop:

	or	ax,ax			;check loword
	jne	@DDA_4_Y_Pos_Err	;r > 0

@DDA_4_Y_Neg_Err:

; r <= 0. 
; if (jx == endx) we are done.

	cmp	bp, _endx		;are we done ?
	jz	@DDA_4_Y_Ret		;yes.
	inc	bp			;jx++

; update the error term in DX:AX

	sub	ax, word ptr _incY
	sbb	dx, word ptr _incY+2 

; back to the start of the loop.

	jl	@DDA_4_Y_Neg_Err	;r < 0
	je	@DDA_4_Y_Loop		;undecided about r

; decide on sign of r

@DDA_4_Y_Pos_Err:

; r <= 0 

	cmp	di,_endy		;are we done ?
	jz	@DDA_4_Y_Ret		;yes.

; update the scan line variables.

	sub	si,2			;pointer to previous y scan line
	dec	di			;previous y scan line
	OFF_R	si, _wideY, bp	   	;another OFF transition.

; update the error term

	sub	ax, word ptr _incX
	sbb	dx, word ptr _incX+2

; back to the start of the loop.

	jl	@DDA_4_Y_Neg_Err	;r < 0
	jg	@DDA_4_Y_Pos_Err	;r > 0
	jmp	@DDA_4_Y_Loop		;decide on sign of r

@DDA_4_Y_Ret:

	ret

@DDA_4_Y endp
;----------------------------------------------------------------------------------


SEG_TEXT_NAME ends

endif

        end

	
