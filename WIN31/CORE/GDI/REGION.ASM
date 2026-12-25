	title   Region Manager
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: region.asm
;
; Brief Description: Various region creation and modification routines
;
; Publics:
; WORD	NEAR	 AndSpecialCase	()		// inherits CombineRgn stack
; short	API	 ICombineRgn	(HRGN hDstRgn, HRGN hSrcRgn1, HRGN hSrcRgn1,
;				 short style)
; HRGN  API      CreateRectRgn (short x1, short y1, short x2, short y2)
; HRGN	API	 ICreateRectRgnIndirect (LPRECT lpRect)
; HRGN	API	 ISetRectRgn	(HRGN hRgn, short x1, short y1,
;					    short x2, short y2)
; BOOL	NEAR	 RGCopy		(HRGN hDstRgn, HRGN hSrcRgn)
; HRGN	FAR	 RGNew		(void)
; HRGN	NEAR 	 RGRect		(LPRECT lpRect)
; HRGN	NEAR	 RGRectBody	(LPRECT lpRect)
; BOOL	FAR	 UnionRectRgn	(HRGN hRgn, short X1, short Y1,
;					    short X2, short Y2);
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; History:
;  July 23, 1991  Murray Sargent III [v-murrs]	set up separate region heap,
;		  cleaned up and commented code.  Some 16/32 code
;		  implemented to use dword string ops
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdiobj.inc
	include gdixform.inc
	include gditype.inc
	include gdirgn.inc
	include gdimem.inc
	include amacros.inc
	.list

;FIREWALLS	=	1

	externFP LocalAlloc
	externFP LocalReAlloc
	externFP GetCurrentTask

	externNP MergeRgn
	externNP RGNType
	externNP UpdateRgn
	externFP FreeObject

ifdef	FIREWALLS
	externFP OutputDebugString
endif

MinRgnSize  equ RECTRGNSIZE
INITDSTSIZE equ 256			;Initial destination size
.erre	INITDSTSIZE GE RECTRGNSIZE	;must have this minimum

sBegin  data

externW htempRgn
externW htempRgnSize
externD ObjectCount

zeroRect    RECT    <0,0,0,0>

sEnd    data

page
sBegin  code
assumes cs,code
assumes ds,data

;-----------------------------------------------------------------------;
ifdef	FIREWALLS
allocfail:	db	"CombineRgn: Initial LocalAlloc failure",13,10,0
reallocfail:	db	"CombineRgn: LocalReAlloc failure",13,10,0
mergefail:	db	"CombineRgn: MergeRgn failure",13,10,0	
unionfail:	db	"UnionRectRegion: Failure",13,10,0
endif
;-----------------------------------------------------------------------;


;--------------------------Public-Routine-------------------------------;
;
; short API ICombineRgn (HRGN hDstRgn,HRGN hSrcRgn1,HRGN hSrcRgn1,short style)
;
; SDK function to convert the region hDstRgn into a combination of the
; two source regions hSrcRgn1 and hSrcRgn2.  The method used to combine
; the regions is specified by the style (nCombineMode) parameter defined by
;
;			1 = AND			(RGN_AND)
;			2 = OR			(RGN_OR)
;			3 = XOR			(RGN_XOR)
;			4 = Diff (A - B)	(RGN_DIFF)
;			5 = Copy		(RGN_COPY)
;
; See SDK Reference for further info.
;
; Warnings:
;
; Effects:
;
; History:
;  Jan 21, 1987  	-by-	Hock Lee	    [hockl]
;	Changed 2 stack parameters of MergeRgn to register parameters.
;  12-Jan-1987		-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICombineRgn,<FAR,PUBLIC,LOADDS>,<si,di>

	parmW	hDstRgn 		; handle to destination region.
	parmW	hSrcRgn1		; handle to source region 1.
	parmW	hSrcRgn2		; handle to source region 2.
	parmW	style			; region combining style.
					;   1 = AND
					;   2 = OR
					;   3 = XOR
					;   4 = Diff (A - B)
					;   5 = Copy.
	localW	hTempoRgn
	localW	hTempoRgnSize
        localW  RegionFlags

        ifdef   DEBUG
        localW  hTask
        endif;  DEBUG

cBegin  CombineRgn

	cld
	GDIRequestSem
	mov	ax,htempRgn
	mov	hTempoRgn,ax		;hTempoRgn = handle to temp buffer
	mov	ax,htempRgnSize
	mov	hTempoRgnSize,ax
	stupds				;ds:RGNDATA

	Valid?	hDstRgn,cr_exit,OBJ_RGN
	Valid?	hSrcRgn1,cr_exit,OBJ_RGN
	cmp	style,RGN_COPY		;Copy source region?
	jl	short CombineRgn5	;Nope
	mov	si,hDstRgn		;Yup
	cCall	RGCopy,<si,hSrcRgn1>	;Copy source region 1 to dest region
	or	ax,ax
	jz	short @F		;Failed: return ax = 0
	cCall	RGNType,<si>		;Succeeded: return region type
@@:	jmp	cr_exit 		; jump to exit.

CombineRgn5:				;Option other than copy
	Valid?	hSrcRgn2,cr_exit,OBJ_RGN
	call	AndSpecialCase		;Make AND rect intersection specl case
	shl     ax,4			;Not AND rect, ax = (style - 1) << 4
	mov     style,ax                
        
        ;CAREFUL! ax used in call to MergeRgn

        ifdef   DEBUG
        mov     bx,hDstRgn
        LMHtoP  bx
        mov     bx,[bx].ilObjTask       ; get owner for later
        mov     hTask,bx                ;
        endif

        mov     bx,hDstRgn              ; get region flags for later
        LMHtoP  bx
        mov     bx,[bx].ilObjType
        mov     RegionFlags,bx

;Merge regions with style into temp region of initialsize INITDSTSIZE

	cCall	MergeRgn,<hTempoRgn,hSrcRgn1,hSrcRgn2,ax,INITDSTSIZE>
	or	ax,ax
	jz	cr_error_exit

DoneMerging:
	cmp     ax,RECTRGNSIZE
	jg	short CombineRgn15
	mov     ax,RECTRGNSIZE

CombineRgn15:
	mov	si,hTempoRgn		;Get handle of temp region
	mov     di,hDstRgn            	;Point to destination
	eLMHtoP si			;*_esi = temporary region
	eLMHtoP	di			;*_edi = destination region
	
;Manipulate region data

	mov     dx,[_edi]              	;Save the link (es=ds, so no override)
	mov     [_esi],dx		;Put in temp so we copy it over
        mov     dx,RegionFlags          ;restore flags to previous value
	mov     [_esi].ilObjType,dx
	mov     [_esi].ilObjMetaList,0	; no MetaList
	mov     [_esi].rgnSize,ax	;Remember number of bytes to move
	LMPsize cx,di                 	;Compute size of destination arena entry
	sub     cx,di
	sub     cx,ax                 	;Realloc only if shrinking by more than
	cmp	cx,2*RECTRGNSIZE	;2*RECTRGNSIZE or growing by any size
	jb      short CombineRgn20	;No, skip realloc

	mov     di,hDstRgn            	;No, Realloc destination to size
	cCall	LocalReAlloc,<di,ax,LMEM_MOVEABLE>; returned by MergeRgn
	jcxz	short cr_error_exit
	eLMHtoP di			;_movzx _edi,[di]
	mov	si,hTempoRgn		;deref temp region handle again
	eLMHtoP si


CombineRgn20:
	_movzx	_ecx,[_esi].rgnSize	;_ecx = # bytes to move
	push    ds
	pop     es			;es = ds:RGNDATA
	mov	ax,[_edi].ilObjMetaList ;Save destination region's metalist
	mov	_ebx,_edi		;Save ptr to destination region
	repmovs				;Move new into old (dwords ifdef N386)
	mov	[_ebx].ilObjMetaList,ax	;Restore destination region's metalist

	dsEQdgp				;ds:dgroup

ifdef	N386
	mov	eax,ObjectCount		;More space/speed efficient than 
	mov	es:[ebx].ilObjCount,eax	; movsd (here)
	inc	ObjectCount
else
	mov	si,dataOFFSET ObjectCount
	lea     di,[bx].ilObjCount
	movsw
	movsw
	add	ObjectCount.lo,1
	adc	ObjectCount.hi,0
endif

        ifdef   DEBUG
        mov     bx,hDstRgn              ; put owner field back!
        LMHtoP  bx
        mov     ax,hTask
        mov     [bx].ilObjTask,ax
        endif;  DEBUG

	cCall   RGNType,<hDstRgn>	;Return ax = region type
	jmps	cr_exit

cr_error_exit:
	xor	ax,ax			;Set the error condition

cr_exit:
	push	ax			; preserve return
	stupds
	mov	di,hTempoRgn
	eLMHtoP si,di
	LMPsize cx,si			;keep size to INITDSTSIZE
	sub	cx,si
	cmp	cx,hTempoRgnSize
	je	short @F		;equal, skip realloc
	cCall	LocalReAlloc,<di,INITDSTSIZE,LMEM_MOVEABLE>
@@:	pop	ax

	GDIClearSem

cEnd


;-------------------------Private-Routine-------------------------------;
;
; WORD NEAR AndSpecialCase()
;
; handles special case intersection of rectangular regions.
;
; Entry:
;	inherits ICombineRgn() stack:
;	style = type of region combination as described above.
;	hSrcRgn1 = handle to source region 1.
;	hSrcRgn2 = handle to source region 2.
;	hDstRgn = handle to destination region.
;
; Returns:
;	if style != (AND) then ax = zero based style.
;	else doesn't return: instead performs intersection and jumps
;	to CombineRgn40 (to return from CombineRgn()).
;
; Error Returns:
;
; Registers Destroyed: AX, BX, CX, DX, DI, SI, ES, flags.
;
; Registers Preserved:
;
; Calls: LocalReAlloc
;
; History:
;  Mon 12-Jan-1987 13:56:59	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

	return				;Initialize conditional return macros

AndSpecialCase	proc	near

	mov     ax,style		;Get some style
	dec     ax
	rnz				;Not AND, return ax = style - 1
	mov     si,hSrcRgn1		;Get pointers to sources in si and di
	LMHtoP  si			;*si = source region 1
	cmp     [si].rgnSize,RECTRGNSIZE ;Is region rectangular ?
	rnz				;No
	mov     di,hSrcRgn2
	LMHtoP  di			;*si = source region 2
	cmp     [di].rgnSize,RECTRGNSIZE ;Second region rectangular ?
	rnz				;No


;AND option with both regions rectangular. Special case code...
;
;Manipulate region data

	smov	es,ds			;es:RGNDATA

	mov     ax,[si].rgnBBox.left	;ax = region 1 BBox.left
	mov     cx,[di].rgnBBox.left	;cx = region 2 BBox.left
	cmp     cx,ax
	jg      short AndSp4		;cx = max left
	xchg    cx,ax

AndSp4:	mov     ax,[si].rgnBBox.right	;ax = region 1 BBox.right
	mov     dx,[di].rgnBBox.right	;dx = region 2 BBox.right
	cmp     dx,ax
	jl	short AndSp5		;dx = min right
	xchg    dx,ax
AndSp5:	cmp     cx,dx			;max left >= min right?
	jge     short AndSp8		;Yes, signal empty intersection

	mov     ax,[si].rgnBBox.top	;Similarly,
	mov     bx,[di].rgnBBox.top	; set bx = max(rc1.top, rc2.top)
	cmp     bx,ax
	jg      short AndSp6
	xchg    bx,ax

AndSp6:	mov     ax,[si].rgnBBox.bottom	;Set si = min(rc1.bottom, rc2.bottom)
	mov     si,[di].rgnBBox.bottom
	cmp     si,ax
	jl	short AndSp7
	xchg    si,ax

AndSp7:	cmp     bx,si			;max top >= min bottom?

AndSp8:	mov     di,hDstRgn		;DON'T change flags up to jge...
	LMHtoP  di			;*di = destination region
	push	di			;Save ptr to destination region
	lea	di,[di].rgnSize		;Set dest region = intersecting rect
	mov     ax,RECTRGNSIZE		;Store same size for both empty and
	stosw				; nonempty intersections
	jge     short rcempty		;Go store empty intersection info


;Define the RGN and SCAN structures for simple rectangular region consisting
;of intersection of the two source rectangles.  Nice example of RGN and SCAN

SetDest:
	mov     ax,1
	stosw				;rgnSCnt = 1
	inc     ax
	stosw				;rgnMaxScan = 2
	mov     ax,cx			;rgnBBox.left	= max(rgn1BBx.left,
	stosw				;		      rgn2BBx.left)
	mov     ax,bx			;rgnBBox.top	= max(rgn1BBx.top,
	stosw				;		      rgn2BBx.top)
	mov     ax,dx			;rgnBBox.right	= min(rgn1BBx.right,
	stosw				;		      rgn2BBx.right)
	mov     ax,si			;rgnBBox.bottom	= max(rgn1BBx.bottom,
	stosw				;		      rgn2BBx.bottom)
	mov     ax,2
	stosw				;scnPntCnt = 2
	xchg	ax,bx			;bx = 2
	stosw				;scnPntTop = rgnBBox.top
	xchg	ax,si
	stosw				;scnPntBottom = rgnBBox.bottom
	xchg	ax,cx
	stosw				;scnPntsX_left = rgnBBox.left
	xchg	ax,dx
	stosw				;scnPntsX_right = rgnBBox.right
	xchg	ax,bx			;ax = 2
	stosw				;scnPtCntToo = scnPntCnt = 2
	jmps	AndExit 		;Return rectangular region (ax = 2)

rcempty:
	mov     cx,(RECTRGNSIZE-rgnSCnt)/2
	xor     ax,ax			;Zero out from rgnSCnt to end of
	rep     stosw			; solo SCAN node
	mov     ax,NULLREGION		;Return null region code

AndExit:
	pop	si			;*si = destination region
	push    ax			;Save return code
	LMPsize cx,si			;Compute size of destination region
	sub     cx,si
	cmp	cx,3*RECTRGNSIZE	;2*RECTRGNSIZE or growing by any size
	jb      short NoReAlloc		;No, skip realloc
	cCall	LocalReAlloc,<hDstRgn,RECTRGNSIZE,LMEM_MOVEABLE>

NoReAlloc:
	pop     ax			;ax = return value
	pop     bx			;Suppress return to caller
	jmp	cr_exit

AndSpecialCase	endp

page

;-------------------------Private-Routine-------------------------------;
;
; BOOL NEAR RGCopy (HRGN hDstRgn, HRGN hSrcRgn)
;
; Copies hSrcRgn to hDstRgn.  Returns ax = 0 if failure.
;
; Effects:
;
; History:
;  Mon 22-Dec-1986 17:08:55	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc RGCopy,<NEAR,PUBLIC>,<si,di,ds>

	parmw   hDstRgn
	parmw   hSrcRgn

        ifdef   DEBUG
        localW  hTask
        endif;  DEBUG

        localW  RegionFlags

cBegin  RGCopy

	GDIRequestSem
	mov	si,hSrcRgn		;si = source-region handle
	mov	di,hDstRgn

;Manipulate region data

	stupds				;ds:RGNDATA
	eLMHtoP	si			;*_esi = source region
	eLMHtoP	di			;*_edi = destination

        ifdef   DEBUG
        mov     ax,[di].ilObjTask       ; save owner
        mov     hTask,ax
        endif;  DEBUG

        mov     ax,[di].ilObjType       ; save type flags
        mov     RegionFlags,ax

	_movzx	_ecx,[_esi].rgnSize	;_ecx = # bytes in source region

	LMPsize ax,di			;ax = size of destination arena entry
	sub     ax,di
	sub     ax,cx			;Realloc only if shrinking by more than
	cmp     ax,2*RECTRGNSIZE	;2*RECTRGNSIZE or growing by any size?
	jb      short RGCopy10		;No, skip realloc

	cmp	cx,RECTRGNSIZE
	jg	short RGCopy9
	mov	cx,RECTRGNSIZE		;Size must be at least rectangular

RGCopy9:
	cCall	LocalReAlloc,<hDstRgn,cx,LMEM_MOVEABLE>
	jcxz    short RGCopy20		;Failed, exit with ax = 0

;Get new pointers to source and destination regions

	mov	di,ax			;di = handle to destination region

        mov     hDstRgn,ax              ; save new dest rgn handle

	eLMHtoP	di			;*_edi = destination region
	mov	si,hSrcRgn		;si = source-region handle
	eLMHtoP	si			;*_esi = source region
	_movzx	_ecx,[_esi].rgnSize	;_ecx = size of source region

RGCopy10:
	push	ds
	pop	es			;es:RGNDATA
	mov	ax,[_edi].ilObjMetaList	;Save dest's metalist
	mov	_ebx,_edi		;Save dest's ptr
	cld
	repmovs				;rep movsw/movsd depending on N386
	mov	[_ebx].ilObjMetaList,ax	;Restore dest's metalist

	mov	di,hDstRgn              ;di = handle to destination region
	eLMHtoP	di			;*_edi = destination region

        ifdef   DEBUG
        mov     bx,hTask                ; stuff owner back
        mov     [_edi].ilObjTask,bx     ;
        endif;  DEBUG

        mov     bx,RegionFlags          ; restore object flags
        mov     [_edi].ilObjType,bx

	mov     al,1			;Return al = 1, i.e., success

RGCopy20:
	GDIClearSem

cEnd


;-------------------------Private-Routine-------------------------------;
;
; HRGN NEAR RGRect (LPRECT lpRect)
;
; Top end routine for entering RGRectBody.  The given points are
; in screen coordinates.  Creates a rectangular region corresponding to
; the rectangle *LPRECT.
;
; Called by routines in region.asm and clipman.asm
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 12-Jan-1987 16:47:04	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   RGRect,<NEAR,PUBLIC>

cBegin  nogen

	xor     dx,dx			;Signal need to allocate a rect region
	errn$	RGRectBody

cEnd    nogen
page


;-------------------------Private-Routine-------------------------------;
;
; HRGN NEAR RGRectBody (LPRECT lpRect)
;
; Create a rectangular region (dx = 0) or redefine the region with the
; handle dx to be rectangular.
;
; Entry: dx = 0 means to allocate a rect region
;	 dx != 0 is handle to a rect region
;
; Warnings:
;
; Effects:
;
; Returns: ax = handle to rect region
;
; History:
;  Mon 12-Jan-1987 16:46:37	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	RGRectBody,<NEAR,PUBLIC>,<si,di,ds>
	parmd   lpRect

ifdef   DEBUG
	localw  hTask
endif;  DEBUG

        localW  RegionFlags

cBegin  RGRectBody

	GDIRequestSem
	lds     si,lpRect		;Check for null rect
	mov     di,NULLRGNSIZE		;Default null region
	lodsw				;ax = left
	cmp     ax,[si+2]		;left >= right ?
	jge     short RGRect20		;Yes, go signal null region
	lodsw				;ax = top
	cmp     ax,2[si]		;top >= bottom ?
;	jge     short RGRect20		;What's going on here??? 15-aug-1991
;Shouldn't one be able to define the rectangle using 2 points in any order??

	mov     di,RECTRGNSIZE		;No, rect region

RGRect20:
        mov     RegionFlags,OBJ_RGN     ;assume destination region will be created

	stupds				;ds:RGNDATA
	or      dx,dx			;dx = handle to region ?
        jz      RGAlloc                 ;nope, allocate it

        mov     bx,dx                   ;fetch destination's object type
        LMHtoP  bx                      
        mov     ax,[bx].ilObjType
        mov     RegionFlags,ax

        ifdef   DEBUG
        mov     ax,[bx].ilObjTask       ;fetch owner
        mov     hTask,ax                ;
        endif

        jmp     RGRect25                ; skip alloc

RGAlloc:

ifdef   DEBUG
	cCall   GetCurrentTask
	or      ax,ax
	jz      RGRect50
	mov     hTask,ax
endif;  DEBUG

	cCall   LocalAlloc,<LMEM_MOVEABLE,MinRgnSize> ;Alloc space for region
	jcxz    RGRect50
	xchg	dx,ax			;Save handle in dx


;Manipulate region data

RGRect25:
	smov	es,ds			;es:RGNDATA
	mov     cx,di			;cx = size of object
	mov     di,dx			;di = region handle
	eLMHtoP	di			;*di = region
	cld
	xor     ax,ax			;Set up region header
	stosw				;No ptr to next object in chain
	mov     ax,RegionFlags          ;set region type field
	stosw
	dsEQdgp				;ds:dgroup
        mov     si,dataOFFSET ObjectCount
        movsw				;Move over current object count
        movsw
        add     word ptr ObjectCount,1	;ObjectCount++
        adc     word ptr ObjectCount+2,0
	xor	ax,ax
	stosw				;No metaList at the start
	.errnz	ilObjType-2
	.errnz	ilObjCount-ilObjType-2
	.errnz	ilObjMetaList-ilObjCount-4

ifdef   DEBUG
        stosw                           ; 0 selection count
        .errnz  ilObjSelCount-ilObjMetaList-2

        mov     ax,hTask                ;Get Current task handle
        stosw
	.errnz	ilObjTask-ilObjSelCount-2
endif;  DEBUG

	xchg	ax,cx			;ax = NULLRGNSIZE or RECTRGNSIZE
	stosw				;rgnSize = ax
	sub	ax,NULLRGNSIZE
	jz      short RGRect30		;Null region: go zero out region body
	mov     ax,1			;Set 1 scan rectangle
	stosw				;rgnSCnt = 1
	inc	ax
	stosw				;rgnMaxScan = 2, i.e., 2 X coordinates
        lds     si,lpRect
	movsw				;Copy the rect to rgnBBox
	movsw
	movsw
	movsw
	stosw				;scnPntCnt = 2
	mov     ax,[si].(top-SIZE RECT)
	stosw				;scnPntTop = rect.top
	mov     ax,[si].(bottom-SIZE RECT)
	stosw				;scnPntBottom = rect.bottom
	mov     ax,[si].(left-SIZE RECT)
	stosw				;Xinterval_left = rect.left
	mov     ax,[si].(right-SIZE RECT)
	stosw				;Xinterval_right = rect.right
	mov     ax,2
	stosw				;scnPtCntToo = scnPntCnt = 2
	jmps	RGRect40

RGRect30:				;Store null region data
	mov     cx,((rgnScnList-rgnSCnt)+SIZE SCAN)/2
	rep     stosw			;Set count, rect and scan to zero

RGRect40:
	.errnz	ilObjType-2
	.errnz	rgnSize-(SIZE ilObjHead)
	.errnz	rgnSCnt-rgnSize-2
	.errnz	rgnMaxScan-rgnSCnt-2
	.errnz	rgnBBox-rgnMaxScan-2

	.errnz	scnPntTop-scnPntCnt-2
	.errnz	scnPntBottom-scnPntTop-2
	.errnz	scnPntsX-scnPntBottom-2

	xchg	ax,dx			;return the saved handle
RGRect50:
	GDIClearSem

cEnd

page

;-------------------------Private-Routine-------------------------------;
; HRGN FAR RGNew()
;
; Create new region initialized with a rectangle of zeros
;
; Perhaps this should just do an alloc and a rep stosw or jump into
; RGRectBody somewhere
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 12-Jan-1987 16:46:37	-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

cProc RGNew,<FAR, PUBLIC>

cBegin nogen
	mov	bx,dataOFFSET zeroRect	;lptRect => structure for a
	regptr	lptRect,ds,bx		; rectangle of zeros
	cCall	RGRect,<lptRect>	;Create rectangular region
	ret
cEnd nogen


;--------------------------Public-Routine-------------------------------;
;
; HRGN API CreateRectRgn (short x1, short y1, short x2, short y2)
;
; SDK function to create a rectangle region with upper-left corner
; (x1, y1) and lower right corner (x2, y2).
;
; See SDK Reference for further info.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 12-Jan-1987 16:46:37	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   CreateRectRgn,<FAR,PUBLIC,LOADDS>,<di>

	parmw	x1			;Coordinates defining rectangle
	parmw   y1
	parmw   x2
	parmw   y2

cBegin

	mov	ax,x1			;Reorder coordinates into rect struc
	xchg	ax,y2			;i.e., y2,x2,y1,x1 -> x1,y1,x2,y2
	mov	x1,ax
	mov     ax,y1
	xchg	ax,x2
	mov	y1,ax
	lea	di,y2
	regptr	lpRgnRect,ss,di 	;lpRgnRect => rectangular region
	cCall	RGRect,<lpRgnRect>	;Create the region

cEnd

;--------------------------Public-Routine-------------------------------;
;
; HRGN API CreateRectRgnIndirect (LPRECT lpRect)
;
; SDK function to create a rectangular region indirectly.
;
; Return: ax = handle for newly created region.
;	  ax = 0 if rectangular region not created.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 17-Dec-1986 17:40:19	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateRectRgnIndirect,<FAR,PUBLIC,LOADDS>

	parmd   lpRect
cBegin
	cCall	RGRect,<lpRect>     ;call routine to create rectangular region
cEnd


;--------------------------Public-Routine-------------------------------;
;
; HRGN API ISetRectRgn (HRGN hRgn, short x1, short y1, short x2, short y2)
;
; SDK function to create a rectangular region with upper-left corner
; (x1, y1) and lower right corner (x2, y2). Unlike CreateRectRgn,
; however, it does not call the local memory manager; instead, it uses
; the space allocated for the region with the handle hRgn.
;
; See SDK Reference for further info.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 12-Jan-1987 16:46:37	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetRectRgn,<FAR,PUBLIC,LOADDS>,<di>

	parmw	hRgn			; handle to region.
	parmw	x1			; coordinates defining rectangle.
	parmw   y1
	parmw   x2
	parmw   y2

cBegin  SetRectRgn

	Valid?  hRgn, srr_exit, OBJ_RGN

	mov	ax,x1			;Reorder coordinates into rect struc
	xchg	ax,y2			;i.e., y2,x2,y1,x1 -> x1,y1,x2,y2
	mov	x1,ax
	mov     ax,y1
	xchg	ax,x2
	mov	y1,ax
	lea	di,y2
	mov	dx,hRgn 		;dx = region handle
	regptr	lpRgnRect,ss,di 	;lpRgnRect => rectangular region.
	cCall	RGRectBody,<lpRgnRect>	;Create the region

        ifdef   DEBUG

        endif;  DEBUG

srr_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
;
; BOOL FAR UnionRectRgn (HRGN hRgn, short X1, short Y1, short X2, short Y2);
;
; Add the rectangle (X1,Y1,X2,Y2) to the region hRgn.
;
; Returns: ax = TRUE if success, FALSE if failure
;
; Warnings:
;
; Effects:
;
; History:
;  July, 1988	Ken Shirriff [t-kens]  Converted to assembler
;  Mon 12-Jan-1987 16:46:37	-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; BOOL FAR UnionRectRgn (HRGN hRgn, short X1, short Y1, short X2, short Y2)
; {
;   AX = FALSE
;   SI = hRgn
;   if (SI == 0) return(FALSE)
;   AX = TRUE
;   if (X1 >= X2) return(TRUE)
;   if (Y1 >= Y2) return(TRUE)
;   if (DI->rgnSCnt < 2) goto UnionViaCombine
;   if (Y1 >= DI->rgnBBox.bottom) goto NewLine
;   if (Y2 != DI->rgnBBox.bottom) goto UnionViaCombine
;   // try to add the new run to the end of the last scanline in the region //
;   if (X1 <= last x in region) goto UnionViaCombine
;   DI+BX = pointer to last scan
;   if (top of last scan != Y1) goto UnionViaCombine
;   if (!SI=LocalReAlloc(hRgn, rgnSize+4, LMEM_MOVEABLE)) return(FALSE)
;   BX = LMHtoP(SI)
;   BX->rgnSCnt --
;   SI = BX+BX->rgnSize	//SI points to end of old scan //
;   DI = SI-2		// DI points to scnPtCntToo //
;   SI -= *DI - SIZE SCAN +4	// SI points to start of scan //
;   goto Union Update
; NewLine:
; // we want to add a new scan to the end of the region //
;   if (!SI=LocalReAlloc(hRgn, rgnSize+sizeof(SCAN),LMEM_MOVEABLE) return(FALSE)
;   BX = LMHtoP(SI)
;   DI = BX + BX->rgnSize	// DI => end of region //
;   DX = 2
;   DI++
;   *DI++ = Y1
;   *DI++ = Y2
; UnionUpdate:
;   *DI++ = X1
;   *DI++ = X2
;   *DI++ = DX	// point count //
;   get old DI	// pointer to start of scan //
;   SI = pointer to start of previous scan
;   call UpdateRgn	// merge regions, update bounding box, etc //
;   BX->rgnSize = DI-BX	// get new region size //
;   return(TRUE)
;
; UnionViaCombine:
; // use CombineRgn to combine the regions //
;   DI = AX = CreateRectRgn(X1,Y1,X2,Y2)
;   if (!AX) return(FALSE)
;   AX = CombineRgn(SI,SI,DI,RGN_OR)
;   FreeObject(DI)
;   return(AX)
; }
;-----------------------------------------------------------------------;

cProc UnionRectRgn,<FAR,PUBLIC>,<si,di>

	parmw	hRgn			; handle to region.
	parmw	x1			; coordinates defining rectangle.
	parmw   y1
	parmw   x2
	parmw   y2

cBegin
	cld
	xor	ax,ax			;AX = FALSE
	mov	si,hRgn			;SI = hRgn
	or	si,si			;exit if hRgn == 0
	je	short jUnionRet
	inc	ax			;AX = TRUE
	mov	cx,x1			;exit if X1 >= X2
	cmp	cx,x2
	jge	short jUnionRet
	mov	dx,y1			;exit if Y1 >= Y2
	cmp	dx,y2
	jl	short Union1

jUnionRet:
	jmp	UnionRet

Union1:
	stupds				;push ds and set ds:RGNDATA
	LMHtoP	di,si			;*di = region

	cmp	[di].rgnSCnt,2		;use CombineRgn if < 2 scans already
	jb	short jUnionViaCombine
	mov	ax,[di].rgnSize
	cmp	dx,[di].rgnBBox.bottom
	jge	short NewLine		;if new top >= bottom, new scanline
	mov	cx,y2
	cmp	cx,[di].rgnBBox.bottom
	jne	short jUnionViaCombine	;if new bottom != bottom, use CombineRgn

;see if we can add to the current scanline

	mov	bx,ax			;BX = rgnSize
	mov	cx,x1
	cmp	cx,[di][bx-4]		;compare new x with last x
	jle	short jUnionViaCombine	;can't stick on end, so skip out
	mov	cx,[di][bx]-2		;CX = scnPtCntToo
	sub	bx,cx
	sub	bx,cx			;DI+BX => second x value
	mov	cx,[di][bx].(scnPntTop-scnPntsX-2)  ;CX = top of scan
	cmp	cx,y1			;compare with top of new entry
	jne	short jUnionViaCombine	;if not equal, give up
	add	ax,4			;add two more words to the scan
	cCall	LocalReAlloc,<si,ax,LMEM_MOVEABLE>	;resize region
	or	ax,ax
	je	short jeUnionRet
	LMHtoP	di,si			;get new address pointer
	mov	bx,di			;BX => beginning of region
	dec	[bx].rgnSCnt		;not adding another scan
	add	di,[bx].rgnSize
	mov	si,di			;SI => end of scan
	dec	di
	dec	di			;DI => scnPtCntToo
	mov	ax,[di]			;AX = scnPtCntToo
	mov	dx,ax
	inc	dx			;DX = new scnPtCntToo
	inc	dx
	sub	si,ax
	sub	si,ax
	sub	si,SIZE SCAN - 4	;SI => start of scan
	push	si
	smov	es,ds
	jmps	UnionUpdate

jUnionViaCombine:
	jmps	UnionViaCombine

;we are going to add a new scanline to the end of the region
;AX = pRgn->rgnSize
;SI = hRgn
;DI = pRgn
NewLine:
	add	ax,SIZE SCAN		;find new size of region
	cCall	LocalReAlloc,<si,ax,LMEM_MOVEABLE>	;resize region
	or	ax,ax
jeUnionRet:
	je	short UnionRet		;return if error
	LMHtoP	di,si			;get new address pointer
	mov	bx,di			;BX => beginning of region
	smov	es,ds			;ES:DI => end of region
	add	di,[bx].rgnSize
	mov	dx,2
	push	di

	.errnz scnPntCnt - 0
	.errnz scnPntTop - 2
	.errnz scnPntBottom - 4
	.errnz scnPntsX - 6
	.errnz scnPtCntToo - 0ah

	stosw				;skip over scnPntCnt
	mov	ax,y1
	stosw				;scnPntTop = Y1
	mov	ax,y2
	stosw				;scnPntBottom = Y2

UnionUpdate:
	mov	ax,x1
	stosw				;scnPntsX[0] = X1
	mov	ax,x2
	stosw				;scnPntsX[1] = X2
	mov	ax,dx
	stosw				;scnPntCntToo = 2
	pop	di			;DI => start of last scan
	mov	cx,[di]-2		;CX = scnPtCntToo
	add	cx,cx
	mov	si,di
	sub	si,cx
	sub	si,SIZE SCAN - 4	;si => start of last scan
					;bx => beginning of region
					;si => start of penultimate scan
	call	UpdateRgn		;do a merge if necessary
	sub	di,bx			;find size
	mov	[bx].rgnSize,di
	jmps	UnionRetTrue

UnionViaCombine:
        cCall   CreateRectRgn,<x1,y1,x2,y2>
	or	ax,ax
	je	short UnionRet		;exit if error
	mov	di,ax			;DI = hTempRgn
	cCall	ICombineRgn,<si,si,di,RGN_OR>	;add new region to old region
	push	ax			;remember status of CombineRgn
	cCall	FreeObject,<di> 	;free temp region
	pop	ax
UnionRet:

ifdef FIREWALLS
;-----------------------------------------------;
	or	ax,ax				;
	jne	union_ok			;
union_error:					;
	mov	ax,offset unionfail		;
	push	cs				;
	push	ax				;
	call	OutputDebugString		;
	int	3				;
union_ok:					;
endif						;
;-----------------------------------------------;
cEnd

UnionRetTrue:
	mov	ax,1
	jmp	UnionRet

sEnd    Code
end
