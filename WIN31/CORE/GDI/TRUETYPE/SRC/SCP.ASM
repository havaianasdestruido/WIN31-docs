         page    ,132
;---------------------------Module-Header------------------------------------------
; Module Name: SCP.ASM
;
; Contains Code moved from C to assembly to speed up the True type scan
; converter.
;
; Created:  2 October 1991
; Author:   Raymond Endres (rayen)
;
;         Copyright (c) Microsoft Corporation 1987, 1989, 1990, 1991
;         All Rights Reserved
;----------------------------------------------------------------------------------

	.xlist
        .286
	.list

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
  SEG_TEXT386	equ _SCAN_386
  SEG_TEXT286	equ _SCAN_286		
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

ifdef		IN_ASM
;----------------------------------------------------------------------------------
; declare external variables.
;----------------------------------------------------------------------------------

extrn	IsNot386:word			;assumes 486 is treated like 386!


;----------------------------------------------------------------------------------
; declare global variables. 
;----------------------------------------------------------------------------------


endif		; IN_ASM

SEG_DATA_NAME ENDS
;----------------------------------------------------------------------------------
; start of the code segment.
;----------------------------------------------------------------------------------

ifdef       IN_ASM

SEG_TEXT_NAME    segment word public 'CODE'

            assume cs:SEG_TEXT_NAME
            assume ds:SEG_DATA_NAME
            assume es:nothing

@sc_DrawParabola proc _near PASCAL PUBLIC 

	push	ds
	pop	es			;set ES and DS to be same
	cld				;set proper direction flag

; set up a far return frame.

	pop	cx			;get the return address
	push	cs
	push	cx			;put far return address on stack.

; based on the type of the processor jump to appropriate code.


	cmp	IsNot386,0		;extern flag
	jnz	Slow286			;have to use 286 code

	jmp	@sc_DrawParabola32	;use 32 bit code

Slow286:
	jmp	@sc_DrawParabola16	;use 16 bit code.

@sc_DrawParabola endp


SEG_TEXT_NAME ends

;----------------------------------------------------------------------------------
; define constants
;----------------------------------------------------------------------------------

PIXELSIZE	equ	64		;CAN WE GET THESE FROM SC.H?
ERRDIV		equ	16		;IT WOULD SAVE MAKING TWO COPIES.
MAXGY		equ	5
MAXMAXGY	equ	8	
MAXVECTORS	equ	(1 SHL MAXMAXGY)+1

;----------------------------------------------------------------------------------
; define macros.
;----------------------------------------------------------------------------------

		;-----------------------------------------------;
		; SHL_CX:				      	;
		; shifts DX:AX left by CX bits.			;
		; the shift is unsigned.		      	;
		;-----------------------------------------------;

SHL_CX	macro
	local	ShlLp

ShlLp:
	shl	ax,1
	rcl	dx,1
	loop	ShlLp	

	endm

		;-----------------------------------------------;
		; SAR_CX:					;
		; shifts DX:AX right by CX bits.		;
		; the shift is signed.				;
		;-----------------------------------------------;

SAR_CX	macro
	local	SarLp

SarLp:
	sar	dx,1
	rcr	ax,1
	loop	SarLp

	endm

SEG_TEXT386    segment word public 'CODE'

            assume cs:SEG_TEXT386
            assume ds:SEG_DATA_NAME
            assume es:nothing

;----------------------------------------------------------------------------------
; @sc_DrawParabola:
;
; The purpose of @sc_DrawParabola is to break up a parabola defined by three
; points (R,S,T) into connecting straight line vectors.  Points R and T are
; assumed to be on the curve and point S is the control point.  The 
; maximum error is (1/resolution)*(1/ERRDIV).  ERRDIV and other essential
; constants are defined in sc.h.
;
; NOTE:
;
; The original code was inherited from Apple and was poorly commented.
; Therefore, I am unable to give in depth explanations of the error 
; and the rationale for choosing the number of subdivisions.  If the
; heuristic is found, it will be appended.
;
;                 S
;		 / \
;	       /     \
;	     /         \
;         MRS 	 MM	MST
;	 /		  \
;      /  		    \
;    R			      T
;
; NOTATION:
;
; The point R is broken up into 2 dwords: rx,ry.  x and y 
; designate the coordinates.  S,T,MM,G,DG, and DD are broken up the
; same way.
; MRS is the midpoint of R and S.
; MST is the midpoint of S and T.
; MM is the midpoint of MRS and MST.
; (There is no storage set aside for MRS and MST, however, because they
;  are used as soon as the values are calculated.)
; 
; EQUATIONS:
;
; The equation of the parabola is F(t).
; F(t) = (1-t)^2*R + 2*t*(1-t)*S + t*t*S, t=0..1
;      = t*t*(R-2*S+T) + t*(2*S-2*R) + R
;      = alfa*t*t + beta*t + R
; Now we transform F(t) to G(s) where s=0..N and t=s/N.
; set: G(s) = N*N*F(s/N)
; G(s) = s*s*(R-2*S+T) + 2*s*N*(S-R) + N*N*R
; Which gives us
; G(0) = N*N*R
; G(1) = (R-2*S+T) + 2*N*(S-R) + G(0)
; G(2) = 3*(R-2*S+T) + 2*N*(S-R) + G(1)
; Now we calculate the 1st and 2nd order differences of G.
; DG(0) = G(1) - G(0) = (R-2*S+T) + 2*N*(S-R)
; DG(1) = G(2) - G(1) = 3*(R-2*S+T) + 2*N*(S-R)
; DD(G) = DG(1) - DG(0) = 2*(R-2*S+T)
; Also, error = DD(G)/8	
; Also, a subdivided DD = old DD/4
;
; OTHER PARAMETERS:
; 
; ppx, ppy are pointers to an array of words where the straight line
;   vectors will be put, point by point.
; PCOUNT is a ptr to how much data has been put into PPX and PPY.
; inGy is equivalent to the incoming CSUB (count of subdivisions).
;   If inGy == -1 (as in the original call), then CSUB must be determined.
;   Else CSUB is set equal to inGY (as in the recursive calls).
;
;----------------------------------------------------------------------------------

; The first three parameters are passed in registers as :
;
;  AX has rxl 
;  DX has ryl 
;  BX has sxl 

@sc_DrawParabola32 proc far PASCAL PUBLIC uses di si, syl:word, txl:word,
		tyl:word, ppx:near ptr word, ppy:near ptr word,
		pcount:near ptr word, inGy: word 

;----------------------------------------------------------------------------------
; explain conditional directives

; These two make comparisons in the 286 easier.
; If removed, the comparison code involving these constants must be changed.
ifdef		ERRSHIFT
.errnz	(PIXELSIZE SHL (5-ERRSHIFT)) GT 65535
else
.errnz	((PIXELSIZE SHL 5)/(ERRDIV)) GT 65535
endif

; These 3 ensure reasonable high but allowable limits.
.errnz	MAXMAXGY GT 15
.errnz	MAXGY GT 15
.errnz	MAXVECTORS GT 65535

; WARNING: The following constants are defined in SC.H and if they are
; changed, they could break the function @sc_DrawParabola.
; constants: PIXELSIZE,ERRSHIFT,ERRDIV,MAXMAXGY,MAXVECTORS,MAXGY

; REASON: By assuming the domain of the above constants, I can limit
; the size of the following variables to a single word which 
; simplifies and speeds up the 286 coding.
; variables: CSUB,CVEC,inGy

; ALSO: It seems to be unreasonable that these variables would need
; to be larger than a single word... {eg. csub itself is used to produce
; a value equal to (1 << 2*csub) which would be an overflow if csub exceeded
; 15.  It is also used to shift left, values larger than 1 so these
; are reasonable limits.}

;----------------------------------------------------------------------------------
; declare local variables

	local rx		: dword		;point R {presumably on the curve}
	local ry		: dword		
	local sx		: dword		;point S {control point}
	local sy		: dword
	local tx		: dword		;point T {on curve}
	local ty		: dword

	local gx		: dword		;value of function G
	local gy		: dword
	local dgx		: dword		;1st order difference DG
	local dgy		: dword
	local ddx		: dword		;2nd order difference DD
	local ddy		: dword

	local mmx		: dword		;midpoint x coord
	local mmy		: dword		;midpoint y coord

	local csub		: word		;count of subdivisions
	local cvec		: word		;count of vectors
	local nsq		: word		;N squared (in bitshifts)

; In the defining equations above, s = t/N.  N is equal to 2 ^(csub).
; N squared is equal to 2 ^(2*csub).  Both N and N^2 are stored
; as the number of bitshifts.

;----------------------------------------------------------------------------------

.386
; Start calculating the 1st and 2nd order differences of G.
; Do equations:
;   DG = R - S
;   DD = R - 2*S + T

	cwde
	mov	rx,eax			;save 32bit Rx
	xchg	eax,ebx			;ebx has Rx
	cwde
	mov	sx,eax			;save 32bit Sx
	xchg	eax,edx			;edx has Sx
	cwde
	mov	ry,eax			;save 32bit Ry
	mov	ax,txl
	cwde	
	mov	tx,eax			;save 32bit Tx
	sub	ebx,edx
	mov	dgx,ebx			;DGx=Rx-Sx
	sub	ebx,edx
	add	ebx,eax
	mov	ddx,ebx			;DDx=Rx-2Sx+Tx
	mov	edx,ebx			;store DDx in edx

	mov	ecx,ry			;ecx has Ry
	mov	ax,syl
	cwde
	mov	sy,eax			;save 32bit Sy
	mov	ebx,eax			;ebx has Sy
	mov	ax,tyl
	cwde
	mov	ty,eax			;save 32bit Ty
	sub	ecx,ebx
	mov	dgy,ecx			;DGy=Ry-Sy
	sub	ecx,ebx
	add	ecx,eax	
	mov	ddy,ecx			;DDy=Ry-2Sy+Ty
	
	cmp	inGy,0			;see if recursive (if pos)
	jge	Use_inGy		;recursive, use inGy

; Setup:
; csub is now determined according to the 2nd order difference of G.
; Ideally, csub is proportional to { sqrt(DDx*DDx + DDy*DDy) }
; but we approximate it with { abs(DDx) + abs(DDy) + Max(abs(DDx),abs(DDy)) }
; where both DDx and DDy are only half of their final values.
; csub is actually incremented while this approx is >>2 until the approx
; becomes less than a certain constant value.

	or	ecx,ecx			;is DDy>0 {DDy still in ecx}
	jge	PosDDy
	neg	ecx    			;if not, negate it
PosDDy:
	or	edx,edx			;if DDx>0 {DDx still in edx}
	jge	PosDDx
	neg	edx			;if not, negate it
PosDDx:
	cmp	ecx,edx			;is abs(DDy)>abs(DDx)
	jae	Gry
	shl	edx,1
	add	edx,ecx			;edx has 2abs(DDx)+abs(DDy)
	jmp	short GrDone
Gry:
	shl	ecx,1
	add	edx,ecx			;edx has abs(DDx)+2abs(DDy)
GrDone:

	mov	cx,1			;set up csub
CsubLp:
ifdef		ERRSHIFT
	cmp	edx,(PIXELSIZE SHL (5 - ERRSHIFT))
	jbe	CsubDone
else
	cmp	edx,((PIXELSIZE SHL 5) / ERRDIV)
	jbe	CsubDone
endif		; ERRSHIFT
	inc	cx			;inc csub each time through loop
	sar	edx,2
	jmp	short CsubLp		;shift right 2bits until csub established
CsubDone:

	cmp	cx,MAXMAXGY		;cap csub at MAXMAXGY
	jle	Capped
	mov	cx,MAXMAXGY
Capped:

	mov	dx,1
	shl	dx,cl			;cvec = 1<<csub
	mov	di,pcount
	add	[di],dx			;*pcount += cvec
	cmp	word ptr [di],MAXVECTORS
	jbe	Subdivide		;the count is acceptable, subdivide
	mov	ax,1
	jmp	Return 			;exit with error

Use_inGy:
	mov	cx,WORD PTR inGy
	mov	dx,1
	shl	dx,cl			;cvec=1<<inGy

Subdivide:
	cmp	cx,MAXGY		;is csub>MAXGY
	jle	Iterate			;csub is low enough to iterate

; The curve will be split as follows
;   sc_DrawParabola(Rx,Ry,MRSx,MRSy,MMx,MMy,ppx,ppy,pcount,csub-1);
;   sc_DrawParabola(MMx,MMy,MSTx,MSTy,Tx,Ty,ppx,ppy,pcount,csub-1);

	dec	cx			;for recursive calls
	mov	csub,cx			;store csub so all regs are free
	mov	eax,ry
	mov	ebx,sy
	add	eax,ebx
	add	eax,1
	mov	ecx,eax			;ecx has (Ry+Sy+1)		     
	sar	ecx,1
	push	cx			;push MRSy=(Ry+Sy+1)>>1
	add	eax,ebx
	add	eax,1
	add	eax,ty
	sar	eax,2			;eax has MMy=(Ry+2Sy+Ty+2)>>2
	mov	mmy,eax			;also save MMy for 2nd call
	
	mov	edx,rx
	mov	ecx,sx
	add	edx,ecx
	add	edx,1
	mov	ebx,edx			;make a copy
	sar	ebx,1  			;ebx has MRSx=(Rx+S+1)>>1 
	add	edx,ecx
	add	edx,1
	add	edx,tx
	sar	edx,2
	push	dx			;push MMx=(Rx+2Sx+Tx)>>2
	mov	mmx,edx			;also save MMx for 2nd call
	push	ax			;now, push MMy
	
	push	ppx
	push	ppy
	push	pcount
	push	csub
	mov	eax,rx
	mov	edx,ry
	call	@sc_drawparabola32	;{MRSx still in bx} 1st call

	mov	eax,sy
	add	eax,ty
	add	eax,1
	sar	eax,1
	push	ax			;push MSTy=(Sy+Ty+1)>>1
	mov	ebx,sx
	add	ebx,tx
	add	ebx,1
	sar	ebx,1			;bx has MSTx=(Sx+Tx+1)>>1 for 2nd call
	push	WORD PTR tx
	push	WORD PTR ty
	push	ppx
	push	ppy
	push	pcount
	push	csub
	mov	eax,mmx
	mov	edx,mmy
	call	@sc_DrawParabola32	;2nd call {bx has MSTx}
	xor	ax,ax
	jmp	Return

Iterate:

; First, the 1st and 2nd order differences are finished.
; They will have
;   DG = (R - 2*S + T) + 2*N*(S - R)
;   DD = 2*(R -2*S + T)

	mov	cvec,dx
	inc	cx			;inc csub for equations
	mov	eax,dgx
	shl	eax,cl
	mov	ebx,ddx
	sub	ebx,eax
	mov	dgx,ebx			;DGx=DDx-(DGx<<(csub+1))
	shl	ddx,1			;DDx+=DDx

	mov	eax,dgy
	shl	eax,cl
	mov	ebx,ddy
	sub	ebx,eax
	mov	dgy,ebx			;DGy=DDy-(DGy<<(csub+1))
	shl	ddy,1			;DDy+=DDy

; Set up the arrays to store the points.

	mov	di,ppx			;word **ppx
	mov	di,[di]			;DI -> X array
	mov	si,ppy
	mov	si,[si]			;SI -> Y array

; Initialize variables for the iterate loop.

	dec	cx			;need original csub for nsq
	shl	cx,1			;cl has nsq = 2*csub
	mov	edx,ry
	shl	edx,cl
	mov	gy,edx			;Gy = Ry<<nsq
	mov	edx,rx
	shl	edx,cl			;Gx = Rx<<nsq {keep in edx}

	dec	cx
	mov	ebx,1
	shl	ebx,cl			;tmp = 1<<(nsq-1) {keep in ebx}
	inc	cx			;loop needs full nsq

; tmp is use for rounding.  The equation (Gx+tmp)>>nsq can be though of as
; ( Ax*N*N + N*N/2) / N*N.  This way we can see that it prevents rounding
; error.

IterLp:
	add	edx,dgx			;Gx+=DGx
	mov	eax,edx
	add	eax,ebx			
	sar	eax,cl			;eax=(Gx+tmp)>>nsq
	mov	[di],ax			;**ppx = (Gx+tmp)>>nsq
	add	di,2			;inc ptr for next word
	mov	eax,ddx
	add	dgx,eax			;DGx+=DDx
	mov	eax,gy
	add	eax,dgy
	mov	gy,eax			;Gy+=DGx
	add	eax,ebx
	sar	eax,cl			;eax=(Gy+tmp)>>nsq
	mov	[si],ax			;**ppy = (Gy+tmp)>>nsq
	add	si,2			;inc ptr for next word
	mov	eax,ddy
	add	dgy,eax			;DGy+=DDy
	dec	cvec			;scratch off another vector
	jne	IterLp			;loop if there are more vectors

; update pointers and return.

	mov	bx,ppx
	mov	[bx],di			;update x pointer
	mov	bx,ppy
	mov	[bx],si			;update y pointer
	
	xor	ax,ax			;return value in ax (0=success)

Return:
	ret

.286
@sc_DrawParabola32 endp
SEG_TEXT386 ends


;----------------------------------------------------------------------------------
; The following is the 286 version.

SEG_TEXT286    segment word public 'CODE'

            assume cs:SEG_TEXT286
            assume ds:SEG_DATA_NAME
            assume es:nothing

; The first three parameters are passed in registers as :
;
;  AX has rxl 
;  DX has ryl 
;  BX has sxl 

@sc_DrawParabola16 proc far PASCAL PUBLIC uses di si, syl:word, txl:word,
		tyl:word, ppx:near ptr word, ppy:near ptr word,
		pcount:near ptr word, inGy: word 

;----------------------------------------------------------------------------------
; declare local variables

	local rx		: dword		;point R {presumably on the curve}
	local ry		: dword		
	local sx		: dword		;point S {control point}
	local sy		: dword
	local tx		: dword		;point T {on curve}
	local ty		: dword

	local gx		: dword		;value of function G
	local gy		: dword
	local dgx		: dword		;1st order difference DG
	local dgy		: dword
	local ddx		: dword		;2nd order difference DD
	local ddy		: dword

	local mmx		: dword		;midpoint x coord
	local mmy		: dword		;midpoint y coord

	local csub		: word		;count of subdivisions
	local cvec		: word		;count of vectors
	local nsq		: word		;N squared {expl. above.}
	

;----------------------------------------------------------------------------------

.286

; save values passed in registers as 32 bit variables
; start calculating the 1st and 2nd order differences
; do partial equations:
;   DGx = Rx - Sx
;   DDx = Rx - 2Sx + Tx

	mov	WORD PTR rx,ax		;save low Rx
	mov	WORD PTR ry,dx		;save low Ry

	mov	ax,bx			;get Sx
	cwd
	mov	WORD PTR sx,ax		;save Sx
	mov	WORD PTR sx+2,dx
	mov	ax,txl		   	;get Tx
	cwd
	mov	WORD PTR tx,ax		;save Tx
	mov	WORD PTR tx+2,dx
	mov	ax,WORD PTR rx 		;get Rx
	cwd
	mov	WORD PTR rx+2,dx	;save Rx
	sub	ax,WORD PTR sx
	sbb	dx,WORD PTR sx+2
	mov	WORD PTR dgx,ax		;DGx=Rx-Sx 
	mov	WORD PTR dgx+2,dx
	sub	ax,WORD PTR sx
	sbb	dx,WORD PTR sx+2
	add	ax,WORD PTR tx
	adc	dx,WORD PTR tx+2
	mov	WORD PTR ddx,ax		;DDx=Rx-2Sx+Tx
	mov	WORD PTR ddx+2,dx

; do equations:
; DGy = Ry - Sy
; DDy = Ry - 2Sy + Ty

	mov	ax,tyl			;get Ty
	cwd
	mov	WORD PTR ty,ax		;save Ty
	mov	WORD PTR ty+2,dx
	mov	ax,syl			;get Sy
	cwd
	mov	WORD PTR sy,ax		;save Sy
	mov	WORD PTR sy+2,dx	
	mov	ax,WORD PTR ry		;get Ry
	cwd
	mov	WORD PTR ry+2,dx	;save Ry
	sub	ax,WORD PTR sy
	sbb	dx,WORD PTR sy+2
	mov	WORD PTR dgy,ax		;DGy=Ry-Sy
	mov	WORD PTR dgy+2,dx
	sub	ax,WORD PTR sy
	sbb	dx,WORD PTR sy+2
	add	ax,WORD PTR ty
	adc	dx,WORD PTR ty+2	
	mov	WORD PTR ddy,ax		;DDy=Ry-2Sy+Ty
	mov	WORD PTR ddy+2,dx

; The equations calculated above are useful intermediate results.
; They will be finished later if necessary.

; Check if the number of subdivisions (inGy) has been specified.
; Default value -1 means it has not and it must be determined.
; Else assume the current value of inGy is valid.

	cmp	WORD PTR inGy,0		;is inGy<0
	jl	Setup286		;setup inGy
	jmp	Use_inGy286		;use current val of inGy

; Setup is going to calculate:
;   csub : the number of subdivisions needed
;   cvec : the number of vectors needed (1 << csub)
; gx and gy will be used as temporary variables to hold
; the absolute values of ddx and ddy.

Setup286:
	or	dx,dx			;is ddy>0  {ddy is in DX:AX}
	jge	Pos_ddy286		;already positive
	neg	ax
	adc	dx,0
	neg	dx
Pos_ddy286:
	mov	WORD PTR gy,ax		;gy=abs(ddy)
	mov	WORD PTR gy+2,dx
	mov	bx,ax			;put gy in CX:BX for optimization
	mov	cx,dx

	mov	ax,WORD PTR ddx
	mov	dx,WORD PTR ddx+2
	or	dx,dx			;is ddx > 0
	jge	Pos_ddx286		;already positive
	neg	ax
	adc	dx,0
	neg	dx
Pos_ddx286:
	mov	WORD PTR gx,ax		;gx=abs(ddx)
	mov	WORD PTR gx+2,dx

; gx is again used as a temporary to approximate
;   sqrt(ddx*ddx + ddy*ddy) = Euclidean distance
; Remember, ddx is only half of its full value here.  {full = 2(R-2S+T)}

	cmp	cx,dx		;is abs(ddy)>abs(ddx)
	jg	Gr_y286		;ddy is greater
	jl	Gr_x286		;ddx is greater
	cmp	bx,ax
	jae	Gr_y286
Gr_x286:
	shl	ax,1
	rcl	dx,1	      
	add	ax,bx
	adc	dx,cx
	mov	WORD PTR gx,ax		;gx=2gx+gy
	mov	WORD PTR gx+2,dx
	jmp	Gr_done286
Gr_y286:
	shl	bx,1
	rcl	cx,1
	add	WORD PTR gx,bx		;gx=gx+2gy
	adc	WORD PTR gx+2,cx
	mov	ax,WORD PTR gx
	mov	dx,WORD PTR gx+2
Gr_done286:

; ORIGINAL COMMENTS: 
; the error involved is gx/8 
; but since csub = 1 below, error = gx/8/4 = gx >> 5
; therefore gx = error << 5

	mov	cx,1			;initialize number of subdivisions
Subdiv_lp286:				;the Subdivision loop
ifdef		ERRSHIFT
	cmp	dx,0			;0 because of .errnz above
	jl	Subdiv_done286
	jg	Subdiv_work286
	cmp	ax,(PIXELSIZE SHL (5-ERRSHIFT))		
	jbe	Subdiv_done286
else
	cmp	dx,0
	jl	Subdiv_done286
	jg	Subdiv_work286
	cmp	ax,((PIXELSIZE SHL 5)/ERRDIV)	       
	jbe	Subdiv_done286
endif
Subdiv_work286:
	inc	cx			;will become csub when loop is done			
	sar	dx,1			
	rcr	ax,1   
	sar	dx,1			
	rcr	ax,1
	jmp	short Subdiv_lp286	;gx >>= 2 until csub established
Subdiv_done286:

; Now cx (csub) contains the amount of subdivisions necessary.
; Number of vectors = (1 << gy).

; cap csub at MAXMAXGY and check for pcount overflow
	
	cmp	cx,MAXMAXGY		;cap csub
	jle	Cap_done286
	mov	cx,MAXMAXGY
Cap_done286:	

	mov	csub,cx			;actually save csub
	mov	ax,1
	shl	ax,cl			;cvec=1<<csub
	mov	cvec,ax			
	mov	di,pcount		;di=pcount
	add	ax,[di]			;count+=vec
	mov	[di],ax
	cmp	ax,MAXVECTORS
	jbe	Subdivide286		;low enough so skip to subdivision
	mov	ax,1			
	jmp	Return			;else return failure
	
; use inGy as the number of subdivisions

Use_inGy286:
	mov	cx,WORD PTR inGy
	mov	csub,cx

	mov	ax,1
	shl	ax,cl			;cvec=1<<csub
	mov	cvec,ax	

; do we need to subdivide the curve?

Subdivide286:
	cmp	csub,MAXGY		;is csub>MAXGY
	jle	Iterate286		;csub is low enough to iterate

; The curve will be split as follows
;   sc_DrawParabola(Rx,Ry,MRSx,MRSy,MMx,MMy,ppx,ppy,pcount,csub-1);
;   sc_DrawParabola(MMx,MMy,MSTx,MSTy,Tx,Ty,ppx,ppy,pcount,csub-1);

	mov	ax,WORD PTR rx
	mov	dx,WORD PTR rx+2
	add	ax,WORD PTR sx
	adc	dx,WORD PTR sx+2
	add	ax,1	   		;the 1 is for rounding
	adc	dx,0
	mov	WORD PTR mmx,ax		;save partial mmx=rx+sx+1
	mov	WORD PTR mmx+2,dx	
	sar	dx,1
	rcr	ax,1
	mov	cx,ax			;save mrsx=(rx+sx+1)>>1 in cx

	mov	ax,WORD PTR ry
	mov	dx,WORD PTR ry+2
	add	ax,WORD PTR sy
	adc	dx,WORD PTR sy+2
	add	ax,1
	adc	dx,0
	mov	WORD PTR mmy,ax		;save partial mmy=ry+sy+1
	mov	WORD PTR mmy+2,dx
	sar	dx,1
	rcr	ax,1
	push	ax			;push mrsy=(ry+sy+1)>>1

	mov	ax,WORD PTR mmx
	mov	dx,WORD PTR mmx+2
	add	ax,WORD PTR sx
	adc	dx,WORD PTR sx+2
	add	ax,WORD PTR tx
	adc	dx,WORD PTR tx+2
	add	ax,1
	adc	dx,0
	sar	dx,1
	rcr	ax,1
	sar	dx,1
	rcr	ax,1
	push	ax			;push mmx=(rx+2sx+tx+2)>>2
	mov	WORD PTR mmx,ax		;also save mmx for 2nd call

	mov	ax,WORD PTR mmy
	mov	dx,WORD PTR mmy+2
	add	ax,WORD PTR sy
	adc	dx,WORD PTR sy+2
	add	ax,WORD PTR ty
	adc	dx,WORD PTR ty+2
	add	ax,1
	adc	dx,0
	sar	dx,1
	rcr	ax,1
	sar	dx,1
	rcr	ax,1
	push	ax			;push mmy=(ry+2sy+ty+2)>>2
	mov	WORD PTR mmy,ax		;also save mmy for 2nd call

	push	ppx
	push	ppy
	push	pcount
	dec	csub			;pass csub-1 to recursive calls
	push	csub			
	mov	ax,WORD PTR rx
	mov	dx,WORD PTR ry
	mov	bx,cx
	call	@sc_DrawParabola16	;first call with (R,MRS,MM)

	mov	ax,WORD PTR sy
	mov	dx,WORD PTR sy+2
	add	ax,WORD PTR ty
	adc	dx,WORD PTR ty+2
	add	ax,1
	adc	dx,0
	sar	dx,1
	rcr	ax,1
	push	ax			;push msty=(sy+ty+1)>>1

	push	WORD PTR tx
	push	WORD PTR ty
	push	ppx
	push	ppy
	push	pcount
	push	csub
	mov	ax,WORD PTR sx 
	mov	dx,WORD PTR sx+2
	add	ax,WORD PTR tx
	adc	dx,WORD PTR tx+2
	add	ax,1
	adc	dx,0
	sar	dx,1
	rcr	ax,1
	mov	bx,ax			;now bx has MSTx=(Sx+Tx+1)>>1
	mov	ax,WORD PTR mmx
	mov	dx,WORD PTR mmy
	call	@sc_DrawParabola16	;second half with (mm,mst,t)
	xor	ax,ax
	jmp	Return			;return success

Iterate286:
	mov	ax,csub			;shifting by csub = multiplying by n
	shl	ax,1
	mov	nsq,ax			;shifting by nsq = mult. by n*n
	inc	csub

; The 1st and 2nd order differences are finished now.
; They will have
;   DG = (R - 2*S + T) + 2*N*(S - R)
;   DD = 2*(R -2*S + T)

	mov	ax,WORD PTR dgx
	mov	dx,WORD PTR dgx+2
	mov	cx,csub
	SHL_CX
	mov	bx,WORD PTR ddx
	mov	cx,WORD PTR ddx+2
	sub	bx,ax
	sbb	cx,dx
	mov	WORD PTR dgx,bx		;dx=ddx-(dx<<csub)
	mov	WORD PTR dgx+2,cx

	shl	WORD PTR ddx,1		;ddx+=ddx
	rcl	WORD PTR ddx+2,1	

	mov	ax,WORD PTR dgy
	mov	dx,WORD PTR dgy+2
	mov	cx,csub
	SHL_CX
	mov	bx,WORD PTR ddy
	mov	cx,WORD PTR ddy+2
	sub	bx,ax
	sbb	cx,dx
	mov	WORD PTR dgy,bx		;dy=ddy-(dy<<csub)
	mov	WORD PTR dgy+2,cx

	shl	WORD PTR ddy,1		;ddy+=ddy
	rcl	WORD PTR ddy+2,1

; Set up the arrays to store the points.
	
	mov	di,ppx			;word **ppx
	mov	di,[di]			;DI -> X array
	mov	si,ppy
	mov	si,[si]			;SI -> Y array

; Initialize variables for the iterate loop.

	mov	ax,WORD PTR rx
	mov	dx,WORD PTR rx+2
	mov	cx,nsq
	SHL_CX
	mov	WORD PTR gx,ax		;gx=rx<<nsq
	mov	WORD PTR gx+2,dx

	mov	ax,WORD PTR ry
	mov	dx,WORD PTR ry+2
	mov	cx,nsq
	SHL_CX
	mov	WORD PTR gy,ax		;gy=ry<<nsq
	mov	WORD PTR gy+2,dx

; now we have finished calculating the 1st and 2nd order differences
; and can proceed with the forward differencing loop.

	mov	ax,1
	cwd
	mov	cx,nsq
	dec	cx		      
	SHL_CX				;tmp = 1<<(nsq-1)
	mov	bx,ax			;put tmp in CX:BX for the loop
	mov	cx,dx

IterLp286:
	mov	ax,WORD PTR gx
	mov	dx,WORD PTR gx+2
	add	ax,WORD PTR dgx
	adc	dx,WORD PTR dgx+2
	mov	WORD PTR gx,ax		;gx+=dgx
	mov	WORD PTR gx+2,dx
	
	add	ax,bx
	adc	dx,cx
	push	cx			;save cx before macro
	mov	cx,nsq
	SAR_CX
	pop	cx			;restore cx
	stosw				;**ppx = (gx+tmp)>>nsq
					;stosw = [di]+ax,add si,2
	mov	ax,WORD PTR ddx
	mov	dx,WORD PTR ddx+2
	add	WORD PTR dgx,ax
	adc	WORD PTR dgx+2,dx	;dgx+=ddx

	mov	ax,WORD PTR gy
	mov	dx,WORD PTR gy+2
	add	ax,WORD PTR dgy
	adc	dx,WORD PTR dgy+2
	mov	WORD PTR gy,ax		;gy+=dgy
	mov	WORD PTR gy+2,dx	

	add	ax,bx
	adc	dx,cx
	push	cx			;store cx before macro
	mov	cx,nsq
	SAR_CX
	pop	cx			;restore cx
	mov	[si],ax			;**ppy = (gy+tmp)>>nsq
	add	si,2			;inc ptr to next word
	
	mov	ax,WORD PTR ddy
	mov	dx,WORD PTR ddy+2
	add	WORD PTR dgy,ax		;dgy+=ddy
	adc	WORD PTR dgy+2,dx

	dec	cvec  			;dec # of vectors
	jne	IterLp286		;iterate again if not 0

; update pointers and return.

	mov	bx,ppx
	mov	[bx],di			;update x pointer
	mov	bx,ppy
	mov	[bx],si			;update y pointer
	
	xor	ax,ax			;return value in ax (0=success)

Return:
	ret

@sc_DrawParabola16 endp


SEG_TEXT286 ends

endif

        end

	





