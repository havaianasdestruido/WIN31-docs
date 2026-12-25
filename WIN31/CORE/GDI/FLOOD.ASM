        title	Flood
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: flood.asm
;
; Flood fill routines
; 
; Created:
; Author:  Ken Shirriff [t-kens]
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; History:
;   August 15, 1991	-by-	Murray Sargent III [v-murrs]
;	Redirected region references to separate segment
;-----------------------------------------------------------------------;

        .286
	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include gdirgn.inc
	include gdidc.inc
	include gdiobj.inc
	include gdimeta.inc
	include	gdiout.inc
	include gdiinfo.inc
        include gdimem.inc
	.list
page

;FIREWALLS	=	1

createSeg _FLOODFILL,nres,byte,public,code

	externFP	CheckMetaFile
        externFP        GlobalAlloc
        externFP        GlobalFree
	externFP	farLPtoSP
	externFP	LVBUnion

	ExternFP farPalIndexToPhysical	; get current physical palette color

ifdef	FIREWALLS
	externFP	OutputDebugString
endif


MAXINT  equ     7fffh
MININT  equ     8000h

IS_LEFT	equ	2h
IS_RIGHT	equ 0h
IS_BORDER	equ 1h
IS_NOTBORDER	equ 0h

;!!! These should be defined in windows.inc & windows.h
FLOODFILLBORDER         equ     0
FLOODFILLSURFACE        equ     1

BELOW		equ	1
NOTBELOW	equ	0
TRUE		equ	1
FALSE		equ	0

STACKSIZE	equ	8000
MINSTACKSIZE    equ     200h

HEADD	struc
  n		 dw	 ?
  y		 dw	 ?
HEADD	ends

BODYY	struc
  xLeft 	 dw	 ?
  xRight	 dw	 ?
BODYY	  ends

STACKENTRYa	struc
  head	db	SIZE HEADD dup(?)
STACKENTRYa	ends

STACKENTRYb	struc
  body	db	SIZE BODYY dup(?)
STACKENTRYb	ends

BOTTOP	struc
  BotPos	dw	?
  TopPos	dw	?
BOTTOP	ends
  
STACK          struc                                                        
  StkYMin        dw      ?                 ;minimum y size         : INTEGER
  StkYMax        dw      ?                 ;maximum y size         : INTEGER
  StkXMin        dw      ?                 ;minimum x size         : INTEGER
  StkXMax        dw      ?                 ;maximum x size         : INTEGER
  StkSize        dw      ?                 ;size of stack          : INTEGER
  StkTop         dw      ?                 ;top of stack           : INTEGER
  StkBot         dw      ?                 ;bottom of stack        : INTEGER
  StkB           dd      ?                 ;border colour value    : LONG   
  StkS           dd      ?                 ;first stack entry      :
STACK           ends


sBegin	nres
assumes	cs,nres
assumes ds,data
page


;*************************Begin*Proc*Header*****************************\
; ExtFloodFill
;
; Fills in a bordered region
;
; The basic idea of this algorithm is to keep a stack of scanlines
; going up, and a scanline going down.
; The scanline going down progresses down.  If there is any spillage
; to going up, the scan going up is added to the stack.
; If there is no more to do going down, then the bottom scanline going up
; is moved up.  If there is any spillage down, it is processed.
; If the scanline going up meets another up scanline on the stack,
; they are merged together.
;
; The scanline down is at the bottom of the stack, and the scanlines
; up are at the top.   A scanline consists of a head entry on the stack
; giving the y position and the number of runs, and then that number of
; body entries giving the two endpoints of the run, the start of the run
; and the end+1.  All runs are specified by the first nonborder pixel
; and the pixel after the last nonborder pixel.
;
; Linkage:
;
; Arguments:	hDC	-	device context handle
;		px, py	-	start point
;		rgbBorder -	test colour
;               wStyle  -       FLOODFILLBORDER to fill out to test color
;                               FLOODFILLSURFACE to fill while on test color
;
; Returns: status - TRUE if fill completed successfully.
;
; Error Returns: FALSE if unable to complete fill, the starting point
;			already has the border color, or the starting
;			point is outside the clipping region.
;
; Side Effects: fills in region on screen
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:  OEMScanLR uses -1 to signify failure of the scan.  If -1 is
;   an actual coordinate returned by OEMScanLR, then the floodfill will
;   fail.  Thus, device coordinates should be positive to ensure no problems
;   result.
;
; Calls: Startup, ExtendLine
;
; History: Modified by Ken Shirriff [t-kens] June 1988
;          ExtFloodFill support by Ken Sykes [kensy] September 1989
;
;*************************End*Proc*Header*******************************/

cProc	IExtFloodFill,<FAR,PUBLIC,LOADDS>,<di,si>
	parmW	hDC
	parmW	px
	parmW	py
	parmD	rgbBorder
        parmW   wStyle

	localV	pt,%(SIZE PTTYPE)
	localW	retVal
        localW  nStkEntries

cBegin
	xor	ax,ax
	mov	retVal,ax	;retval = FALSE
.errnz	FALSE
	mov	si,hDC		;SI = hDC
	Valid?	si,FloodExit,OBJ_DC,OBJ_METAFILE
	TMetaFile?	si,METAEXTFLOODFILL,FloodExit
	VNotify? si,bx

; figure out how big to make stack and put in nStkEntries
        mov     nStkEntries,STACKSIZE

; compute total memory size for stack structure
AllocStack:
        mov     ax,nStkEntries
        dec     ax              ; one stack entry included in STACK already
        shl     ax,2
        add     ax,(SIZE STACK)

.errnz	SIZE STACKENTRYa - 4	;lots of things count on this
.errnz	SIZE STACKENTRYb - 4
        xor     dx,dx
        farptr  dwSize,dx,ax
        cCall   GlobalAlloc,<GMEM_MOVEABLE,dwSize>
        or      ax,ax
        jne     EFF_lock_data

; not enough memory for stack.  Try smaller size unless already at smallest
; MIN size.
        mov     ax,nStkEntries
        shr     ax,1            ; cut # entries in half
        mov     nStkEntries,ax
        cmp     ax,MINSTACKSIZE ; try again unless at smallest
        jae     AllocStack

        jmp     FloodExit

ToFloodExit:
	jmp	FloodExit       ;couldn't allocate stack

EFF_lock_data:

; no need to lock data in pmode. we will use ax:0 as the address.

	xor	di,di	
        mov     es,ax           ;ES:DI = pStack

	farLockDataSegment

	mov	ax,px		;pt = (px,py)
	mov	pt.xCoord,ax
	mov	ax,py
	mov	pt.yCoord,ax
	lea	ax,pt
	farptr	lpPoints,ss,ax
        save    <es>
	cCall	farLPtoSP,<si,lpPoints,1> ; one point

        cld
	push	di
	mov	ax,MAXINT
.errnz	StkYMin
	stosw			;pStack->StkYMin = MAXINT
	inc	ax
.errnz	MAXINT+1-MININT
	stosw			;pStack->StkYMax = MININT
.errnz	StkYMax-StkYMin-2
	dec	ax
	stosw			;pStack->StkXMin = MAXINT
.errnz	StkXMin-StkYMax-2
	inc	ax
	stosw			;pStack->StkXMax = MININT
.errnz	StkXMax-StkXMin-2
	mov	ax,nStkEntries
        stosw                   ;pStack->StkSize = nStkEntries
.errnz  StkSize-StkXMax-2
	stosw			;pStack->StkTop = nStkEntries
.errnz	StkTop-StkSize-2
	xor	ax,ax
	stosw			;pStack->StkBot = 0
.errnz	StkBot-StkTop-2

	LMHtoP	si		;SI = pDC

	mov	dx,di		;ES:DX = pStack->StkB
.errnz StkB-StkBot-2
	pop	di

	mov	bx,[si].pPDeviceBlock	;bx = pDC->pPDeviceBlock
	cmp	[bx].PhysGDIINFO.dpTechnology,DT_RASDISPLAY
	jz	ok_raster
	jmp	Abort
ok_raster:
	test	[bx].PhysGDIINFO.dpRaster,RC_BANDING
	jz	FloodCont
	test	[si].DCFlags,DCisMem
	jnz	FloodCont
        jmp     Abort

FloodCont:
	cmp	byte ptr SEG_rgbBorder[1],0	; palette index?
	je	normal_rgb_color	; no.  everything old-fashioned

	push	dx			; preserve ES:DX --> B value on stack
        save    <es>
	cCall	farPalIndexToPhysical,<hDC, rgbBorder>
	mov	OFF_rgbBorder,ax
	mov	SEG_rgbBorder,dx
	pop	dx			; restore ES:DX --> B value on stack

normal_rgb_color:
lpPhysDevice	equ	[si].lpPdevice
	defd	lpPhysDevice

	mov	bx,[si].pLDevice

	farptr	pStackB,es,dx	;ES:DX = &pStack->B (RGB value)

        save    <es>
	cCall	OEMColorInf[bx],<lpPhysDevice,rgbBorder,pStackB>

        mov     ax,wStyle       ; make sure style is really FLOODFILLSURFACE
        or      ax,ax           ; or FLOODFILLBORDER
        jz      @F              ;
        mov     ax,FLOODFILLSURFACE
@@:
        mov     wStyle,ax

	ptx	equ	pt.xCoord
	pty	equ	pt.yCoord

	cCall	Startup,<si,di,ptx,pty,wStyle>

	or	ax,ax
	je	Abort

FloodLoop:
	xor	ax,ax		;AX = 0
	or	es:[di].StkBot,ax	;See if anything on up stack
	je	FloodDown
	inc	ax		;AX = BELOW
.errnz	BELOW-1
	jmps	FloodExtend
FloodDown:
	mov	bx,es:[di].StkTop	;See if anything on down stack
	cmp	bx,es:[di].StkSize
	je	FloodFinished	;Floodfill finished
.errnz	NOTBELOW
FloodExtend:
	cCall	ExtendLine,<si,di,ax,TRUE,wStyle> ; Extend the scan line
	or	ax,ax

        jnz     FloodLoop       ; keep looping if no error
        jmps    Abort           ; error, get out

FloodFinished:
	test	[si].globalDCFlags,LVBEnable+BoundsEnable
	jz	FloodFinished1
	cCall	LVBUnion,<si,es:[di].StkXMin,es:[di].StkYMin,es:[di].StkXMax,es:[di].StkYMax>
FloodFinished1:
	inc	retVal
.errnz	TRUE-1
Abort:
	farUnlockDataSegment
        mov     si,es
        xor     ax,ax
        mov     es,ax
	cCall	GlobalFree,<si> 	;ES:DI = pStack

FloodExit:
	mov	ax,retVal	;return retVal
cEnd


cProc	IFloodFill,<FAR,PUBLIC,EXPORTED>,<di,si>
	parmW	hDC
	parmW	px
	parmW	py
	parmD	rgbBorder
cBegin 

;        FLOODFILLBORDER     ; simulate old FloodFill functionality
	cCall	IExtFloodFill,<hDC,px,py,rgbBorder,FLOODFILLBORDER>
cEnd

;*************************Begin*Proc*Header*****************************\
; Reverse
;
; Reverse the stack elements between iMin and iMax
;
; Linkage:
;
; Arguments:	pStack	- pointer to the stack
;		iMin	- first element
;		iMax	- last element+1
;
; Returns:
;
; Error Returns:
;
; Side Effects: reverses entries on stack
;
; Registers preserved: si, di, ds, es, cx, dx
;
; Registers destroyed: ax, bx
;
; Calls:
;
; History:
;*************************End*Proc*Header*******************************/

cProc	Reverse,<NEAR,PUBLIC>,<di,si>
	parmW	pStack
	parmW	iMin
	parmW	iMax

cBegin
        push    ds
        smov    ds,es

	mov	bx,pStack
	mov	si,iMin
	shl	si,2
	lea	si,[bx][si].StkS	; si = pStack->S[iMin]
	mov	di,iMax
	shl	di,2
	lea	di,[bx][di].StkS	; di = pStack->S[iMax]
Reverse_loop:
	sub	di,4
	cmp	si,di
	jae	Reverse_out
	mov	ax,[si].xLeft			; swap *SI and *DI
	xchg	ax,[di].xLeft
	mov	[si].xLeft,ax
	mov	ax,[si].xRight
	xchg	ax,[di].xRight
	mov	[si].xRight,ax
	add	si,4
	jmps	Reverse_loop

Reverse_out:
        pop     ds
cEnd

;*************************Begin*Proc*Header*****************************\
; ColourOver
;
; colour in a scan line specified on the stack
;
; Linkage:
;
; Arguments:	pDC	- pointer to device context
; 		pStack	- pointer to the stack
;		bBelow	- BELOW if scanline from down stack to be used
;			  otherwise scanline from up stack is used
;
; Returns:
;
; Error Returns:
;
; Side Effects: colours in scanline
;
; Registers preserved: si, di, ds, es
;
; Registers destroyed: ax, bx, cx, dx
;
; Calls: OEMOutput
;
; History: Modified by Ken Shirriff [t-kens] July, 1988
;*************************End*Proc*Header*******************************/

cProc	ColourOver,<NEAR,PUBLIC>,<di,si>
	parmW	pDC
	parmW	pStack
	parmW	bBelow

cBegin
	mov	bx,pStack
	mov	di,pDC
	xor	si,si
	test	bBelow,BELOW
.erre	BELOW
	jnz	ColourBelow
	mov	si,es:[bx].StkTop	;si = (bBelow==BELOW)?0:pStack->StkTop
	shl	si,2
ColourBelow:
	lea	si,es:[bx][si].StkS	;si = &pStack->s[si]  (stack entry)
	mov	cx,es:[si].head.n		;cx = pStack->s[iTop].head.n

ifdef SCANRECT
.err	;SCANRECT code is not implemented:

	tRect.top = pStack->s[iTop].head.y
	tRect.bottom = pStack->s[iTop].head.y+1
	tRect.left = pStack->s[iTop+1].body.xLeft
	tRect.right = pStack->s[iTop+pSXtack->s[iTop].head.n].body.xRight
endif

	test	[di].globalDCFlags,LVBEnable+BoundsEnable
	jz	ColourNobox

	mov	ax,es:[si].head.y		;if StkYMin > S[iTop].head.y ...
	cmp	ax,es:[bx].StkYMin
	jge	ColourT1
	mov	es:[bx].StkYMin,ax		;StkYMin = head.y
ColourT1:
	cmp	ax,es:[bx].StkYMax		;if StkYMax < S[iTop].head.y ...
	jle	ColourT2
	mov	es:[bx].StkYMax,ax		;StYMax = S[iTop].head.y
ColourT2:
	mov	ax,es:[si][4].body.xLeft	;if StkXMin > S[iTop+1].body.xLeft ...
	cmp	ax,es:[bx].StkXMin
	jge	ColourT3
	mov	es:[bx].StkXMin,ax		;StkXMin = body.xLeft
ColourT3:
	push	bx			;sure'd be nice to have another register
	mov	bx,cx
	shl	bx,2 			;BX = s[iTop].head.n * 4
	mov	ax,es:[si][bx].body.xRight	;if StkXMax < pStack->S[BX] ...
	pop	bx
	cmp	ax,es:[bx].StkXMax
	jle	ColourNobox
	mov	es:[bx].StkXMax,ax		;StkXMax = S[si]

ColourNobox:

;DI = pDC
;SI = &pStack->s[iTop]
	inc	cx			;CX = s[iTop].head.n + 1
	mov	bx,[di].pLDevice	;BX = pLDevice

	farptr	lpNull,ax,ax

	farptr	lpPoints,es,si

	farptr	lpBrush,ds,[di].pPbrush

	lea	dx,[di].phDrwMode	;DX = &phDrwMode
	farptr	lpDraw,ds,dx

;****************************** WARNING **********************************
; The push instructions are part of the parameter passing for the 
; OEMOutput call.  Make sure that you do not disturb the stack 
; inside this block of code!
;****************************** WARNING **********************************

        push    es
	push	[di].lpPDevice.hi	;push lpPDevice
	push	[di].lpPDevice.lo
	push	OS_SCANLINES		;push OS_SCANLINES
	xor	ax,ax			;AX = NULL
	cCall	OEMOutput[bx],<cx,lpPoints,lpNull,lpBrush,lpDraw,lpNull>,no
        pop     es

.errdef SCANRECT	;last argument should be (RECT FAR *) &trect

cEnd

;************************Begin*Proc*Header*****************************\
; Breakup
;
; breaks up a scanline region into spans
;
; This routine takes a left and right position and breaks this interval
; up into the runs present.  These runs are put on the stack.  Breakup
; checks to make sure the run isn't already on the stack, if this can
; happen.  The new border is returned in xNew.
;
; Linkage:
;
; Arguments:	py -	the upper y position
;		down -	indicates if extending up or down
;		pPos	- pointer into stack segment
;			(points to (iBot,iTop)
;		xLeft, xRight -	scanline interval to be broken up
;		dir -	indicates if breakup to the left or right
;		iSeg, iLast -	pointers into scan list
;		bBelow - indicates direction of ExtendLine
;		xNew - indicates edge to get updated
;               wStyle - fill style
;
; Returns:
;
; Error Returns: FALSE if stack overflow
;
; Side Effects: modifies the stack
;
; Registers preserved: si, di, ds, es
;
; Registers destroyed: ax, bx, cx, dx
;
; Calls: ScanLRReg
;
; History:
;          ExtFloodFill support by Ken Sykes [kensy] September 1989
;*************************End*Proc*Header*******************************/

ifdef FIREWALLS
;-----------------------------------------------;
Break_stk:					;
	db	"Breakup: stack overflow",13,10,0	;
Break_scn:					;
	db	"Breakup: stack scan fault",13,10,0	;
endif						;
;-----------------------------------------------;

cProc	Breakup,<NEAR,PUBLIC>,<di,si>
	parmW	pDC
	parmW	pStack
	parmW	py
	parmW	down
	parmW	pPos
	parmW	xLeftP
	parmW	xRightP
	parmW	dir
	parmW	iSeg
	parmW	iLast
	parmW	bBelow
	parmW	xNewP
        parmW   wStyle

cBegin
	mov	dx,down
	add	py,dx		;py += down

	mov	di,pPos		;DI = iStk = down ? iBot : iTop (stack pointer)
.errnz	BotPos
	or	dx,dx
	jne	Break1
.errnz	TopPos-2
	add	di,2		;DI = &iTop
Break1:

BreakLoop:
; DX = down
	mov	ax,xLeftP	;while (xLeft < xRight) ...
	cmp	ax,xRightP
	jl	BreakLoop1
	jmp	BreakExitTrue

BreakLoop1:
	mov	bx,pPos		;if *iTop-1 <= *iBot, stack overflow
	mov	cx,SS:[bx][2]	;cx = iTop - 1
	dec	cx		;(no worry about wraparound since iTop>=1)
ifdef FIREWALLS
;-----------------------------------------------;
	cmp	cx,SS:[bx]			;
	ja	Break_out1			;
	mov	ax,offset _FLOODFILL:Break_stk	;
        push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
Break_out1:					;
endif						;
;-----------------------------------------------;
	cmp	cx,SS:[bx]	;compare to iBot
	ja	BreakCont
	xor	ax,ax		;return FALSE
.errnz	FALSE
	jmp	BreakExit
BreakCont:
	or	dx,dx		;if (!down) [DI]--
	jne	BreakCont1
	dec	word ptr SS:[di]
BreakCont1:
	mov	bx,pStack
	mov	si,SS:[di]
	shl	si,2
	lea	si,es:[si][bx].StkS	;SI = pStack->[*iStk]
	test	dir,IS_LEFT		;if dir = LEFT ...
	jz	BreakRight

;BX = pStack
	mov	ax,xRightP		;AX = xRight
	mov	es:[si].body.xRight,ax	;SI->body.xRight = xRight
	dec	ax			;AX = xRight-1
;AX = last nonborder pixel of run
;want to find left edge of run
	cCall	ScanLRReg,<pDC,bx,ax,py,IS_BORDER+IS_LEFT,wStyle>	;find border
	inc	ax			;AX = newLeft
	mov	es:[si].body.xLeft,ax	;SI->body.xLeft = newLeft
	mov	bx,xNewP		;*xNew = newLeft
	mov	ss:[bx],ax
	dec	ax			;AX = newLeft-1
;if newLeft-1 > xLeft, there could be another run
	cmp	ax,xLeftP		;if newLeft-1 > xLeft ...
	jle	BreakLeftEnd
	dec	ax			;AX = newLeft-2
;There may be another run, so find the left edge of the border pixels
	cCall	ScanLRReg,<pDC,pStack,ax,py,IS_NOTBORDER+IS_LEFT,wStyle>	;find new xRight
	inc	ax			;AX = new xRight
BreakLeftEnd:
	mov	xRightP,ax		;store AX
	jmp	BreakLoopEnd

BreakRight:
;AX = xLeft
;SI = pStack->S[iStk]
;DX = down
;DI = iStk
	cmp	dx,bBelow		;if (down == bBelow) goto ScanCont3
	je	BreakScanOut
;Check if the scan is already on the stack
;If so, don't add it to the stack
;iSeg is the current segment on the stack, iLast is the last segment
BreakScanLoop:
	mov	cx,iSeg
	mov	bx,cx
	shl	bx,2
	add	bx,pStack 		;BX = pStack->[iSeg]
;see how xLeft compares with the segment on the stack
	cmp	ax,es:[bx].StkS.body.xLeft
	jl	BreakScanOut		;xLeft is not on the stack
	je	BreakScanSkip		;xLeft is on the stack
	cmp	cx,iLast
	je	BreakScanOut
ifdef FIREWALLS
;-----------------------------------------------;
	ja	Break_scn_err			;
endif						;
;-----------------------------------------------;
	inc	iSeg
	jmp	BreakScanLoop

;Run is already on stack, so set iStk back and skip over putting on stack
BreakScanSkip:
	mov	ax,es:[bx].StkS.body.xRight	;AX = S[iSeg].body.xRight
	shl	dx,1			;if (down) (*iStk)--
	dec	dx			;else (*iStk)++
	sub	ss:[di],dx
	jmp	BreakSkip

;Run is not on the stack, so put it there
BreakScanOut:
;AX = left edge of the run
;SI = pStack->S[iStk]
ifdef FIREWALLS
;-----------------------------------------------;
;Check that the stack scan is valid		;
	mov	dx,down				;
	cmp	dx,bBelow			;
	je	Break_out2			;
	mov	bx,iSeg				;
	shl	bx,1				;
	shl	bx,1				;
	add	bx,pStack			;
	cmp	ax,es:[bx].StkS.body.xLeft		;
	jl	Break_out2			;
	cmp	ax,es:[bx].StkS.body.xRight	;
	jge	Break_out2			;
Break_scn_err:					;
	mov	ax,offset _FLOODFILL:Break_scn	;
        push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
Break_out2:					;
endif						;
;-----------------------------------------------;
	mov	es:[si].body.xLeft,ax
	inc	ax			;xRight must be > xLeft, so add 1
;Find border at right edge of run
	cCall	ScanLRReg,<pDC,pStack,ax,py,IS_BORDER+IS_RIGHT,wStyle>	;get newRight
	mov	es:[si].body.xRight,ax	;SI->body.xRight = newRight

BreakSkip:
	mov	bx,xNewP
	mov	ss:[bx],ax		;*xNew = newRight
	inc	ax			;AX = newRight+1
;If newRight+1 >= xRight, no room for another run
	cmp	ax,xRightP		;if newRight+1 < xRight ...
	jge	BreakRightEnd
;Otherwise find nonborder pixel that starts next run
	cCall	ScanLRReg,<pDC,pStack,ax,py,IS_NOTBORDER+IS_RIGHT,wStyle>	;get new xLeft

BreakRightEnd:
	mov	xLeftP,ax		;store xLeft

BreakLoopEnd:
	mov	dx,down
	add	word ptr ss:[di],dx	;if (down) (*iStk)++
ToBreakLoop:
	jmp	BreakLoop

BreakExitTrue:
	mov	ax,TRUE		;return TRUE
BreakExit:
cEnd

;************************Begin*Proc*Header*****************************\
; ExtendLine
;
; Extends a scanline up or down
; The old scanline is coloured in and popped off the stack.
;
; The algorithm here is (assuming extending down):
;   For each run in the scanline:
;    The maximum width reachable on the scanline below from the run 
;       is obtained.
;    A check is made if a spill from below back up to the scanline is
;       possible on the left.
;    If so, the reachable interval on the scanline is computed and
;       broken up.  Then it loops to check if another spill is possible.
;    Then the region below is broken up into runs.
;    Then the loop for spilling is done on the right.
;
; Linkage:
;
; Arguments:	pDC	- pointer to device context
;		ES:pStack	- pointer to stack
;		bBelow	- BELOW for extending down, NOTBELOW for up
;
; Returns: TRUE if no error
;
; Error Returns: FALSE if stack overflow
;
; Side Effects: Colours in a line on the screen
;		Pops old line off the stack and adds new ones
;
; Calls: Breakup, ColourOver, Merge, Reverse, ScanLRReg
;
; History:
;*************************End*Proc*Header*******************************/

ifdef FIREWALLS
;-----------------------------------------------;
Extend_empty:					;
	db	"Extend: stack unexpectedly empty",13,10,0	;
Extend_nonempty:					;
	db	"Extend: stack unexpectedly nonempty",13,10,0	;
Extend_top:					;
	db	"Extend: iTop/iBot don't match stack ",13,10,0	;
Extend_tb:					;
	db	"Extend: stkTop/stkBot wrong",13,10,0;
Extend_ovf:					;
	db	"Extend: stack overflow",13,10,0;
endif						;
;-----------------------------------------------;

cProc	ExtendLine,<NEAR,PUBLIC>,<di,si>
	parmW	pDC
	parmW	pStack
	parmW	bBelow
	parmW	bPaint
        parmW   wStyle

	localD	iBottop
	localW	pyt
	localW	i
	localW	iLast
	localW	oldLeft
	localW	oldRight
	localW	newLeft
	localW	newRight
	localW	down
iBot1	equ	iBottop.BotPos
iTop1	equ	iBottop.TopPos
cBegin
	mov	di,pStack
	mov	ax,MININT
	mov	newRight,ax	;newRight = MININT
	mov	ax,es:[di].StkBot
	inc	ax
	mov	iBot1,ax	;iBot1 = pStack->StkBot + 1
	mov	ax,es:[di].StkTop
	mov	iTop1,ax	;AX (=iFirst) = bBelow ? 0 : iTop
	cmp	bBelow,0
	je	Extend1
	xor	ax,ax
Extend1:
	mov	i,ax		;i = iFirst
	mov	bx,ax
	shl	bx,2
	add	ax,es:[bx][di].StkS.head.n	
	mov	iLast,ax	;iLast = iFirst + pStack->s[iFirst].head.n
	mov	ax,es:[bx][di].StkS.head.y
	dec	ax
	add	ax,bBelow
	mov	pyt,ax		;pyt = pStack->S[iFirst].head.y+bBelow-1

ExtendLoop:
	inc	i		;i runs from iFirst+1 to iLast
	mov	bx,i
	cmp	bx,iLast	;loop while i <= iLast
	jbe	ExtendLoopa
	jmp	ExtendLoopExit
ExtendLoopa:
	shl	bx,2
	mov	si,es:[bx][di].StkS.body.xLeft	;SI = pStack->S[i].body.xLeft
	cmp	si,newRight
	jl	ExtendLoop	;if (xLeft < newRight) continue

	mov	ax,1		;down = 1-bBelow
	sub	ax,bBelow
	mov	down,ax
	mov	ax,es:[bx][di].StkS.body.xRight
	mov	oldRight,ax	;oldRight = pStack->S[i].body.xRight

;Find the left hand side of the span below the current span
	mov	dx,pyt
	add	dx,bBelow
	push	dx		;DX = pyt+bBelow
	cCall	ScanLRReg,<pDC,di,si,dx,IS_BORDER+IS_LEFT,wStyle>
	pop	dx
	inc	ax
	cmp	ax,si
	jle	ExtendLoop1
	cCall	ScanLRReg,<pDC,di,ax,dx,IS_NOTBORDER+IS_RIGHT,wStyle>
ExtendLoop1:
	mov	oldLeft,ax
	mov	newLeft,ax
	
;Check for spill to the left
	push	iTop1
	push	iBot1
ExtendLeftLoop:
	dec	si			;SI = xLeft-1
	cmp	si,newLeft
	jle	ExtendLeftDone		;if (xLeft-1 <= newLeft) exit loop
	mov	cx,pyt
	add	cx,down
	cCall	ScanLRReg,<pDC,di,si,cx,IS_NOTBORDER+IS_LEFT,wStyle>
	inc	ax			;AX = newRight
	mov	si,newLeft
	cmp	ax,si
	jle	ExtendLeftDone		;exit if (newRight <= newLeft)
	lea	bx,iBotTop
	lea	cx,newLeft
	cCall	Breakup,<pDC,di,pyt,down,bx,newLeft,ax,IS_LEFT,i,iLast,bBelow,cx,wStyle>
	or	ax,ax
	jne	ExtendLefta
	pop	bx			;get rid of iTop1,iBot1
	pop	bx
	jmp	ExtendExit
ExtendLefta:
	xor	down,1			;down = !down
	jmp	ExtendLeftLoop

ExtendLeftDone:
;reverse the spans
	pop	bx			;get old iBot1
	cCall	Reverse,<di,bx,iBot1>
	pop	bx			;get old iTop1
	cCall	Reverse,<di,iTop1,bx>

;Breakup segment below
	lea	bx,iBotTop
	lea	ax,oldRight
	cCall	Breakup,<pDC,di,pyt,bBelow,bx,oldLeft,oldRight,IS_RIGHT,i,iLast,bBelow,ax,wStyle>
	or	ax,ax
	je	ToExtendExit

;Check for spill to the right
	mov	ax,1
	sub	ax,bBelow
	mov	down,ax
	mov	bx,i
	shl	bx,2
	mov	si,es:[di][bx].StkS.body.xRight	;SI = pStack->S[i].body.xRight
	mov	ax,oldRight
	mov	newRight,ax
ExtendRightLoop:
	inc	si			;SI = xRight+1
	mov	ax,newRight
	cmp	ax,si
	jle	ToExtendLoop
	mov	bx,pyt
	add	bx,down
	cCall	ScanLRReg,<pDC,di,si,bx,IS_NOTBORDER+IS_RIGHT,wStyle>
	cmp	ax,newRight
	jge	ToExtendLoop
	mov	si,newRight
	lea	bx,iBotTop
	lea	cx,newRight
	cCall	Breakup,<pDC,di,pyt,down,bx,ax,si,IS_RIGHT,i,iLast,bBelow,cx,wStyle>
	or	ax,ax
	jne	ExtendRight1
ToExtendExit:
	jmp	ExtendExit
ExtendRight1:
	xor	down,1		;down = !down
	jmp	ExtendRightLoop

ToExtendLoop:

	jmp	ExtendLoop
	
;Fix up the stack
ExtendLoopExit:

ifdef FIREWALLS
;-----------------------------------------------;
; Check for stack overflow			;
; (Breakup should have caught it)		;
	mov	ax,es:[di].StkTop			;
	dec	ax				;
	cmp	ax,es:[di].StkBot			;
	jae	Extend_out3			;
	mov	ax,offset _FLOODFILL:Extend_ovf	;
	push    es
	push	cs				;
	push	ax				;
        call	OutputDebugString		;
        pop     es
	int	3				;
Extend_err1:					;
	mov	ax,offset _FLOODFILL:Extend_top	;
	push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
Extend_out3:					;
endif						;
;-----------------------------------------------;


;if (bPaint) ColourOver(pDC,di,bBelow ? BELOW : NOTBELOW)
	cmp	bPaint,0
	je	ExtendDownFix
.errnz	NOTBELOW
.errnz	BELOW-1
	cCall	ColourOver,<pDC,di,bBelow>

ExtendDownFix:
;Update the down stack
	mov	bx,es:[di].StkBot		;BX = iBot
	mov	cx,iBot1
	sub	cx,bx
	dec	cx			;CX = iBot1-iBot-1
	jne	ExtendDownMove		;if (iBot1-iBot-1 == 0)

;if iBot1-iBot == 1, there is nothing new, so clear the stack
	mov	es:[di].StkBot,cx		;  pStack->StkBot = 0
	jmp	ExtendUpFix

ExtendDownMove:				;else ...
;Otherwise, move the new entries down over the old entries
	or	bx,bx			;See if iBot == 0
	je	ExtendSkipMove		;if so, skip the move
	shl	bx,2
	lea	si,es:[bx][di][4].StkS	;SI = pStack->S[iBot+1]
	push	di
	lea	di,es:[di][4].StkS		;DI = pStack->S[1]
	push	cx
	shl	cx,1			;CX = # words to move
	cld
        push    ds
	smov	ds,es			;move the stack entry
	rep	movsw
        pop     ds
	pop	cx			;get back CX and DI
	pop	di

ExtendSkipMove:
	mov	es:[di].StkS[0].head.n,cx	;pStack->S[0].head.n = CX
	inc	cx
	mov    	es:[di].StkBot,cx		;pStack->StkBot = CX+1
	mov	ax,pyt
	inc	ax
	mov	es:[di].StkS[0].head.y,ax	;pStack->S[0].head.y = pyt+1

ExtendUpFix:
;Fix up the up stack
;Tasks:	Pop the old scanline entry if bBelow==0
;	Create the header if there is a new entry (iTop != iTop1)

	cCall	Reverse,<di,iTop1,es:[di].StkTop>
ifdef FIREWALLS
;-----------------------------------------------;
;if we are using the top stack, it should not	;
;be empty					;
	mov	ax,es:[di].StkSize			;
	cmp	ax,es:[di].StkTop			;
	jne	Extend_out4			;
	mov	ax,offset _FLOODFILL:Extend_empty	;
        push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
Extend_out4:					;
endif						;
;-----------------------------------------------;
	mov	ax,iTop1		;AX = iTop
	mov	bx,es:[di].StkTop		;BX = iTop
	mov	cx,bx
	sub	cx,ax			;CX = iTop - iTop1
	dec	ax			;AX = iTop1-1
;AX points to the position for the new header
;CX is the size of the new entry
	cmp	bBelow,0
	jne	ExtendUpHeader
	mov	ax,bx			;AX = iTop
	shl	bx,2
	add	ax,es:[di][bx].StkS.head.n	;AX = iTop+pStack->S[iTop].head.n
;AX points above the old stack entry
	jcxz	ExtendPopNoNew		;jump out if no new entry
;the +2 is so we're pointing at the last word of the two
	lea	si,es:[di][bx][-4].StkS+2	;SI = pStack->S[iTop-1]+2
;SI points to the last word of the new entry
	mov	bx,ax
	shl	bx,2
	push	di
	lea	di,es:[di][bx].StkS+2	;DI = pStack->S[AX]+2
	sub	ax,cx 			;AX = iTop1+pStack->S[iTop].head.n
	push	cx
	shl	cx,1			;CX = # words to move
	std				;move from top to bottom
        push    ds
	smov	ds,es
;move the new entry over the old entry
	rep	movsw			;move stack entry
	cld
        pop     ds
	pop	cx
	pop	di
	
ExtendUpHeader:
;AX points to header of new stack entry
;CX = iTop - iTop1
;update the stack pointers
	jcxz	ExitTrue		;exit if no new entry and no pop
	mov	es:[di].StkTop,ax		;pStack->StkTop = newTop
	mov	bx,ax
	shl	bx,2
	mov	es:[di][bx].StkS.head.n,cx	;pStack->S[newTop].head.n = iTop-iTop1
	mov	ax,pyt
	mov	es:[di][bx].StkS.head.y,ax	;pStack->S[newTop].head.y = pyt

	cCall	Merge,<di>		;merge new stack entries
	jmp	ExtendExit		;return with merge's return value
	
ExtendPopNoNew:
;No new entry, so just adjust Top to pop the old entry
;AX = iTop+pStack->S[iTop].head.n
	inc	ax
	mov	es:[di].StkTop,ax		;if no new entry, adjust Top

ExitTrue:
	mov	ax,TRUE
	jmp	ExtendExit
ExitFalse:
	xor	ax,ax
.errnz	FALSE
ExtendExit:
ifdef FIREWALLS
;-----------------------------------------------;
;Check that StkTop/StkBot are not junk		;
;if StkTop>[di].StkSize or StkTop = [di].StkSize-1 or	;
;StkBot = 1, this is bad.			;
	push	ax				;
	mov	ax,es:[di].StkSize			;
	sub	ax,es:[di].StkTop			;
	jl	Extend_tberr			;
	dec	ax				;
	je	Extend_tberr			;
	mov	ax,es:[di].StkBot			;
	cmp	ax,1				;
	je	Extend_tberr			;
	jne	Extend_out5			;
Extend_tberr:					;
	mov	ax,offset _FLOODFILL:Extend_tb	;
        push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
Extend_out5:					;
	pop	ax				;
endif						;
;-----------------------------------------------;
cEnd

;*************************Begin*Proc*Header*****************************\
; Merge
;
; Merge top two stack entries on the up stack if they are on the
; same scanline
;
; Linkage:
;
; Arguments: pStack - pointer to the stack
;
; Returns:
;
; Error Returns: FALSE if stack overflow
;
; Side Effects: merges two stack entries, updates stack
;
; Registers preserved: si, di, ds, es
;
; Registers destroyed: ax, bx, cx, dx
;
; Calls:
;
; History:
;*************************End*Proc*Header*******************************/

cProc	Merge,<NEAR,PUBLIC>,<di,si>
	parmW	pStack

cBegin
        push    ds
	smov	ds,es			; for the rep movsw's to come
	mov	bx,pStack
	mov	ax,[bx].StkSize
	mov	cx,[bx].StkTop
	mov	di,cx
	cmp	di,ax
	jnz	merge_1			; (prevent jump out of range)
	jmp	exit			; stack is empty
merge_1:
	mov	si,di
	shl	di,2
	lea	di,[bx][di].StkS	; DI = iTop1'
	add	si,[di].head.n
	inc	si			; SI = iTop2
	cmp	si,ax
	jz	exit			; only one interval
	shl	si,2
	lea	si,[bx][si].StkS	; SI = iTop2'
	mov	ax,[di].head.y
	cmp	ax,[si].head.y
	jnz	exit			; interval not the same
	push	ax			; save for new head
	inc	cx			; compute new StkTop
	mov	[bx].StkTop,cx
	mov	cx,[di].head.n
	add	cx,[si].head.n
	push	cx			; save for the new head.n
	push	cx			; save for the actual merge
	inc	cx			; add in iTop1 header
	inc	cx			; add in iTop2 header
	shl	cx,1			; get count of words to move
	sub	si,di			; get new iTop2'
	mov	ax,si
	mov	si,di
	mov	di,[bx].Stkbot
	shl	di,2
	lea	di,[bx][di].StkS
	mov	dx,di			; DI = DX = StkBot'
	add	ax,di			; AX = top of iTop1''
	cld
	rep	movsw			; move the blocks on down

	pop	cx			; regain count of spans
	mov	bx,di
	dec	bx
	dec	bx			; BX = top of iTop2''
	mov	di,si
	dec	di
	dec	di			; DI = destination
	mov	si,ax			; SI = top of iTop1''
	dec	si
	dec	si
	inc	ax			; AX = end of iTop2''
	inc	ax
	inc	dx			; DX = end of iTop1''
	inc	dx
	std
	push	bp			;save BP

merge_em_all:
	cmp	bx,di			;if BX==DI, not enough room
	jz	err_exit
	cmp	bx,ax
	jz	short_shrift2		;if first entry done, copy second

	cmp	si,dx
	jz	short_shrift1		;if second entry done, copy first

	mov	bp,[si-2].xRight	;compare
	cmp	bp,[bx-2].xRight
	jg	merge1			;move the second entry
	xchg	si,bx
	movsw
	movsw
	xchg	si,bx
	loop	merge_em_all
	jmps	merge_done

merge1:
	movsw				;move the first entry
	movsw
	loop	merge_em_all
	jmps	merge_done

short_shrift1:
	mov	si,bx			;copy from bx
short_shrift2:
	shl	cx,1			;copy the rest
	rep	movsw

merge_done:
	pop	bp
	pop	[di-2].head.n		;update header
	pop	[di-2].head.y

ifdef FIREWALLS
;-----------------------------------------------;
	call	firewall_chk			;
endif						;
;-----------------------------------------------;

exit:
	mov	ax,TRUE			;return TRUE
exit1:
        pop     ds
	cld
cEnd
err_exit:
	pop	bp
        add     sp,4                    ; get rid of head values on stack
                                        ; (see merge_done)

	xor	ax,ax			;return FALSE
.errnz FALSE
	jmp	exit1


ifdef FIREWALLS
;-----------------------------------------------;
firewall_chk:					;
; Make sure the merge was completed properly	;
	dec	di				;
	dec	di				;
; Check that pStack->top is correct		;
	mov	bx,pStack			;
	mov	si,[bx].StkTop			;
	shl	si,1				;
	shl	si,1				;
	lea	si,[bx][si].StkS		;
	cmp	si,di				;
	jne	merge_err2			;
; Scan through the stack entries, making sure	;
; they are in increasing order			;
merge_test:					;
	mov	cx,[di].head.n			;
	shl	cx,1				;
	.errnz xLeft				;
	.errnz xRight-2				;
	dec	cx				;
	add	di,4	; move to first entry	;
merge_test_loop:				;
	mov	ax,[di]				;
	inc	di				;
	inc	di	; compare with next	;
	cmp	ax,[di]				;
	jge	merge_err1			;
	loop	merge_test_loop			;
	jmp	merge_out			;
						;
merge_ooo:					;
	db	"Merge: entries out of order",13,10,0	;
merge_top:					;
	db	"Merge: top of stack wrong",13,10,0	;
						;
merge_err1:					;
	mov	ax,offset _FLOODFILL:merge_ooo	;
        push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
merge_err2:					;
	mov	ax,offset _FLOODFILL:merge_top	;
        push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
						;
merge_out:					;
	ret					;
endif						;
;-----------------------------------------------;

;*************************Begin*Proc*Header*****************************\
; Startup
;
; Starts the flood fill by putting a scanline on the stack
;
; Linkage:
;
; Arguments: px, py - the start point
;
; Returns: FALSE if stack overflow, starting point is outside clipping
;		region, or starting point already has border color.
;
; Error Returns:
;
; Side Effects: puts an entry on the stack going up
;		puts an entry on the stack going down, if up entry is
;		    not at bottom
;
; Registers preserved: si, di, es
;
; Registers destroyed: ax, bx, cx, dx
;
; Calls: ExtendLine, Merge, ScanLRReg
;
; History:
;*************************End*Proc*Header*******************************/
ifdef FIREWALLS
;-----------------------------------------------;
su_exerr:					;
	db	"Startup: Extend returns error",13,10,0	;
su_err:						;
	db	"Startup: error return",13,10,0		;
su_stk0:					;
	db	"Startup: empty stack returned",13,10,0	;
endif						;
;-----------------------------------------------;

cProc	Startup,<NEAR,PUBLIC>,<di,si>
	parmW	pDC
	parmW	pStack
	parmW	px
	parmW	py
        parmW   wStyle
cBegin

	cld
	mov	si,pStack

	mov	es:[si].StkS.[0].head.n,1	; initialize first head
	mov	ax,py
	mov	es:[si].StkS.[0].head.y,ax

; Find the extent of the scanline around the start point.

	cCall	ScanLRReg,<pDC, si, px, ax, IS_BORDER+IS_LEFT,wStyle>
	inc	ax
	mov	di,ax			; DI = xLeft
	cCall	ScanLRReg,<pDC, si, px, py, IS_BORDER+IS_RIGHT,wStyle>

	cmp	di,ax
	jge	su_error_return

	mov	es:[si].StkS.[4].body.xLeft,di	; initialize first body
	mov	es:[si].StkS.[4].body.xRight,ax
	mov	es:[si].StkBot,2

; Put it on top for going up.

	mov	bx,es:[si].StkTop
	dec	bx
	dec	bx
	mov	es:[si].StkTop,bx			;StkTop -= 2
	mov	cx,di
	shl	bx,2
        push    ds
	smov	ds,es
	push	ax
	push	di
	lea	di,es:[si].StkS[bx]		;DI = &pStack.StkS[StkTop]
	.errnz	head.n
	.errnz	head.y - 2
	.errnz	body.xLeft
	.errnz	body.xRight - 2
        cld
	mov	ax,1
	stosw					;*DI++ = 1 (head.n)
	mov	ax,py
	stosw					;*DI++ = py (head.y)
	pop	ax
	stosw					;*DI++ = xLeft (body.xLeft)
	pop	ax
	stosw					;*DI++ = xRight (body.xRight)
        pop     ds

; Extend it below, but don't paint it.

	mov	ax,BELOW
	xor	bx,bx
	.errnz	FALSE
	cCall	ExtendLine,<pDC, si, ax, bx, wStyle>
	or	ax,ax
ifdef FIREWALLS
;-----------------------------------------------;
; Quit if ExtendLine returns an error		;
	jnz	su_ok				;
	mov	ax,offset _FLOODFILL:su_exerr	;
	jmp	su_errorp			;
su_ok:						;
endif						;
;-----------------------------------------------;
	jz	su_error_return

; Merge the up entries if necessary.

	cCall	Merge,<si>
	jmps	su_exit

su_error_return:
	xor	ax,ax
su_exit:

ifdef FIREWALLS
;-----------------------------------------------;
; Check if an error encountered			;
	or	ax,ax				;
	jne	su_exit2			;
	mov	ax,offset _FLOODFILL:su_err	;
	jmp	su_errorp			;
su_exit2:					;
; Check that stack is nonempty			;
	mov	si,pStack			;
	mov	bx,es:[si].StkTop	   	;
	cmp	bx,es:[si].StkSize	   	;
	or	bx,bx				;
	jne	su_exit3			;
	mov	ax,offset _FLOODFILL:su_stk0	;
su_errorp:					;
        push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
su_exit3:					;
endif						;
;-----------------------------------------------;

cEnd

;--------------------------Public-Routine-------------------------------;
; NEAR ScanLRReg(pDC, pStack, px, py, dirStyle);
; DCTYPE	*pDC;
; PSTACK	pStack
; INTEGER	px;
; INTEGER	py;
; INTEGER	dirStyle;
;
; ScanLRReg scans the device surface in a left or right direction
; from the given pixel looking for the first pixel having (or not
; having) the given border color.
;
; ScanLRReg is similar to OEMScanLR, except it takes into account
; clipping regions.  Anything outside the region is considered border.
;
; Entry:
;	pDC	pointer to device context.  Used to obtain device.
;	pStack	pointer to flood stack.  Used to obtain border color.
;	px,py	start pixel
;	dirStyle direction and style.  If bit 0 is set, scan for a
;		pixel matching the border color or outside the region.
;		If bit 0 is clear, scan for a pixel not matching the
;		border color and inside the region.
;		If bit 1 is set, scan to the left.  If bit 1 is clear,
;		scan to the right.
;
; Returns:	AX holds the position of the pixel if one is found.
;		AX returns MININT if searching to the left for nonborder
;		and none is found.  AX returns MAXINT if searching to
;		the right for nonborder and none is found.
;
; Registers preserved: si,di,es
;
; Registers destroyed: ax, bx, cx, dx
;
; History:	Modified by Ken Shirriff [t-kens], June 1988
;-----------------------------------------------------------------------;

cProc	ScanLRReg,<NEAR,PUBLIC>,<si,di,ds>

	parmw	pDC
	parmdp	pStack
	parmw	px
	parmw	py
	parmw	dirStyle
        parmw   wNewStyle
cBegin
        mov     ax, dirStyle            ; combine flood style with dir. style
        xor     wNewStyle, ax           ; and save for OEMScanLR

	mov	ax, px
	mov	dx, py
	mov	di, pDC			;set pRgn to Clip Region
	mov	si, [di].hRaoClip
	stupds				;ds:RGNDATA
	LMHtoP	si			;*si = RaoClip region
	mov	cx, [si].rgnSCnt	;get number of scans
	jcxz	DoneScan		;leave if no scans
	lea	si,[si].rgnScnList	;si = pScan

; Check if the point is inside the clipping region
; If searching for nonborder, need only to find if point's
; scanline intersects the region.
;
; loop exits:
;    DoneScan if point is not in region
;    InRegion if looking for border and point is inside region
;    NotBorder if looking for notborder and inside region scanline

; registers at this point
; ax = px
; cx = cScns
; dx = py
; si = pScan
; di = pDC

;Loop to find a scan containing py
ScanLoop:
	cmp	[si].scnPntBottom,dx
	jg	ScanFound		;Bottom>py so continue searching

ScanNext:				;move to next scan
	mov	bx,[si].scnPntCnt	;bx = # X points (words)
	add	bx,bx			;bx = # bytes of X points
	lea	si,[bx+si+8]		;*si = next scan node
;	add	si,bx
;	add	si,bx
;	add	si,8
	loop	ScanLoop		;and continue

DoneScan:
	test	dirstyle,IS_BORDER	;point is not in the region
	jne	ScanEnd1
	jmp	offscreen		;if not looking for border, offscreen
ScanEnd1:
	jmp	ScanEnd			;if looking for border return point

ScanFound:
	cmp	[si].scnPntTop,dx	
	jg	DoneScan		;Top>Py so we're too far

; Bottom > py >= Top, so point is in scan vertically

	test	dirStyle,IS_BORDER	;see if searching for nonborder
.erre	IS_BORDER
.erre	IS_LEFT
	jnz	LookBorder		;(avoid jump out of range)
	jmp	NotBorder

LookBorder:
;-----------------------------------
;
; looking for border, so need to test if point is inside region

	lea	di,[si].scnPntsX	;di = pRun = run list
	mov	cx,[si].scnPntCnt	;cx = cRuns = run counter

RunLoop:
	cmp	[di][2],ax		;if px>=xMax continue
	jle	NextRun
	cmp	[di][0],ax		;if px<xMin give up
	jle	InRegion		;otherwise in region
	jmps	ScanEnd1

NextRun:
	add	di,4			;move to next run
	dec	cx
	loop	RunLoop			;and continue
	jmp	short DoneScan		;until done

;-----------------------------------
;
; We are looking for a border pixel and the point is inside the region

; registers at this point
; ax = px,	dx = py
; si = pScan
; rgndata:di => xMin, xMax (size of region interval)

InRegion:

lpPhysDevice	equ	[bx].lpPDevice
	defd	lpPhysDevice

physColour	equ	es:[si].StkB
	defd	physColour

	dsEQdgp				;ds:dgroup
	push	di			;Save rgndata offset
	mov	bx,pDC
	mov	di,[bx].pLDevice
	mov	si,pStack
        save    <es>
	cCall	OEMScanLR[di],<lpPhysDevice,ax,dx,physColour,wNewStyle>,no
	pop	di
	stupds				;ds:RGNDATA

; ax = new border point
; if ax outside region, return edge of region (xMin-1 or xMax)
; otherwise return ax

	test	dirStyle,IS_LEFT	;check if scanning left
	je	notleft
	mov	bx,[di][0]		;bx = xMin
	cmp	ax,bx			;if xNew < xMin, return xMin-1
	jl	retbxMin1
	cmp	ax,-1			;if xNew = -1, return xMin-1
	je	retbxMin1
	jmps	ScanEnd1		;otherwiser return xNew

retbxMin1:
	dec	bx			;return bx-1
retbx:
	mov	ax,bx			;return bx
	jmps	ScanEnd1

notleft:				;scanning right
	mov	bx,[di][2]		;bx = xMax
	cmp	ax,bx			;if xNew>xMax return xMax
	jg	retbx
	cmp	ax,-1			;if xNew=-1, return xMax
	je	retbx
	jmps	ScanEnd1		;otherwise return xNew

;------------------------------
;
; We are looking for a nonborder point
; (Loop entry is NotBorder)
;
; At this point, the point is inside the clipping region
; Now, OEMScanLR is called to find a nonborder point
; If this point is inside the clipping region, we're done
; Otherwise, PushX pushes the point into the next part of the
; clipping region and we loop back here.
;
; Registers:
; ax = px, si=pScan, di=pDC

; We are scanning for a nonborder pixel and we are in the
; scanline intersecting the region.
;
; registers at this point
; ax = px
; si = pScan
; di = pDC

NotBorder:
	mov	bx,si			;[bx].scnPntsX = first run
	mov	si,pStack		;SI = pStack
	mov	cx,[bx].scnPntCnt	;cx = run counter
	test	dirStyle,IS_LEFT	;if left...
	jz	NotBorder1
	sub	bx,4			;pRun += cRun - 2
	add	bx,cx			;[bx].scnPntsX = last run
	add	bx,cx
NotBorder1:
	call	PushX			;move AX into region
	jcxz	offscreen		;offscreen if outside region

NotBorderLoop:

lpPhysDev	equ	[di].lpPDevice
	defd	lpPhysDev

	dsEQdgp				;ds:dgroup
	push	bx
	push	cx
	mov	bx,[di].pLDevice	;BX = pDC->pLDevice

; move to a nonborder point
        save    <es>
	cCall	OEMScanLR[bx],<lpPhysDev,ax,py,physColour,wNewStyle>,no
	pop	cx
	pop	bx
	stupds				;ds:RGNDATA

        if      0
	cmp	ax,-1			;if no point, offscreen
	je	offscreen
        else

	cmp	ax,-1			;if no point, offscreen
	jne	ok1
        test    dirStyle,IS_LEFT
        jz      adjr
        mov     ax,[bx].scnPntsX[0]      ; clip to min
        jmps    ok1
adjr:	mov     ax,[bx].scnPntsX[2]
        dec     ax
ok1:
        endif

	mov	dx,ax
	call	PushX			;push AX into clipping region
	jcxz	offscreen
	cmp	ax,dx			;see if already there
	je	ScanEnd			;if so, return
	jmps	NotBorderLoop		;otherwise keep trying

offscreen:			;point is off screen
	mov	ax,MININT	;if LEFT, return MININT
	test	dirStyle,IS_LEFT
	jnz	ScanEnd
	dec	ax		;else return MAXINT
	.errnz	MININT-1-MAXINT
ifdef FIREWALLS
;-----------------------------------------------;
; Skip point check if offscreen			;
	jmp	scan_out1			;
endif						;
;-----------------------------------------------;


ScanEnd:			;return ax
ifdef FIREWALLS
;-----------------------------------------------;
; Check that if we're looking for nonborder, we	;
; have nonborder.				;
	test	dirStyle,IS_BORDER		;
	jnz	scan_out1			;
	push	ax				;
	mov	bx,pDC				;
	mov	di,[bx].pLDevice		;
	mov	si,pStack			;
        save    <es>
	cCall	OEMScanLR[di],<lpPhysDevice,ax,py,physColour,wNewStyle>,no ;
	mov	bx,ax				;
	pop	ax				;
	cmp	ax,bx				;
	je	scan_out1			;
	jne	scan_error			;
scan_bad:					;
	db	"ScanLRReg: wrong type point returned",13,10,0 ;
scan_error:					;
	mov	ax,offset _FLOODFILL:scan_bad	;
        push    es
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
        pop     es
	int	3				;
scan_out1:					;
endif						;
;-----------------------------------------------;
cEnd

;*************************Begin*Proc*Header*****************************\
; PushX
;
; Push the point into the clipping region, in the direction specified
; by dirStyle
;
; Linkage: subroutine call
;
; Arguments:	bx = pointer to the run
;		cx = run counter
;		ax = x position
;
; Returns:	ax = new x position
;
; Error Returns: cx = 0 if point outside region
;
; Side Effects:
;
; Registers preserved: dx, si, di, ds, es
;
; Registers destroyed: ax, bx, cx
;
; Calls:
;
; History:
;*************************End*Proc*Header*******************************/

PushX:
	test	dirStyle,IS_LEFT	;if left...
	jz	PushX_right

PushX_left:
	cmp	ax,[bx].scnPntsX[2]	;if px>=xMax, move to xMax-1
	jge	PushX_max1
	cmp	ax,[bx].scnPntsX[0]	;if px>=xMin, inside run
	jge	PushX_ret		;so exit PushX
	sub	bx,4			;otherwise pRun -= 2
	dec	cx
	loop	PushX_left		;loop to check next run
	ret				;or quit if no more

PushX_right:
	cmp	ax,[bx].scnPntsX[0]	;if px<xMin, move to xMin
	jl	PushX_min
	cmp	ax,[bx].scnPntsX[2]	;if px<xMax, inside run
	jl	PushX_ret		;so exit PushX
	add	bx,4			;otherwise pRun += 2
	dec	cx
	loop	PushX_right		;loop to check next run
	ret				;or quit if no more

PushX_max1:
	mov	ax,[bx].scnPntsX[2]	;move to xMax-1 (right edge)
	dec	ax
	ret				;exit

PushX_min:
	mov	ax,[bx].scnPntsX[0]	;move to xMin (left edge)
PushX_ret:
	ret				;exit

;end of PushX

sEnd
end
