	title	stretchs

;----------------------------Module-Header------------------------------;
;
; Module Name: stretchs.asm
;
; This file has the DDA related routines for the general case stretch blt.
;
; SMajorAscendDDA 
; SMajorDescendDDA 
; DMajorAscendDDA 
; DMajorDescendDDA 
; TransferPelOr1 
; TransferPelAnd1 
; TransferPelIgnore1 
; TransferPelOr4 
; TransferPelAnd4 
; TransferPelIgnore4 
; TransferPelOr8 
; TransferPelAnd8 
; TransferPelIgnore8 
; TransferPelOr24 
; TransferPelAnd24 
; TransferPelIgnore24 
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; History:
;
;  August 2, 1991  -by-  Murray Sargent III [v-murrs]
;	added this comment block and deleted include gdirgn.inc
;
;-----------------------------------------------------------------------;

	page	,132

FIREWALLS = 0

	.xlist
	.286
	include	cmacros.inc
	include njmp.mac
	include	gditype.inc
	include	gdiobj.inc
	include	gdidc.inc
	include	gdiinfo.inc
	include	gdibitm.inc
	include gdixform.inc
	include gdirgn.inc
	include	gdimacro.inc
	include	gdipal.inc
	.list
	
	public	SMajorAscendDDA 
	public	SMajorDescendDDA 
	public	DMajorAscendDDA 
	public	DMajorDescendDDA 
	public	TransferPelOr1 
	public	TransferPelAnd1 
	public	TransferPelIgnore1 
	public	TransferPelOr4 
	public	TransferPelAnd4 
	public	TransferPelIgnore4 
	public	TransferPelOr8 
	public	TransferPelAnd8 
	public	TransferPelIgnore8 
	public	TransferPelOr24 
	public	TransferPelAnd24 
	public	TransferPelIgnore24 

createSeg _STRETCHBLT,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

	assumes ds,nothing
	assumes	es,nothing

;!!!CAUTION: Any time you change the local fram or the 'cProc' declaration 
;line, make the exact same change to the frame in "stretchb.asm".

cProc	DummyStretchBitBlt,<FAR,PUBLIC,LOADDS>,<si,di>
	include stretch.inc
cBegin
cEnd

;----------------------------------------------------------------------------;
; NEAR SMajorAscendDDA							     ;
;									     ;
; This performs a source major ascending DDA.  TransferPelProc is called     ;
; for each pel.								     ;
;									     ;
; Entry:								     ;
;	DS = segment of work buffer					     ;
;	ES = segment of work buffer					     ;
;	SI = start of source scan					     ;
;	DI = start of dest scan						     ;
;	BP ->StretchBitblt frame					     ;
;									     ;
; Calls:								     ;
;	[TransferPelProc] to transfer each pel.				     ;
;									     ;
; Registers Preserved:							     ;
;	CX,DX,SI,DI,ES,DS						     ;
;									     ;
; Registers Destroyed:							     ;
;	AX,BX								     ;
;									     ;
;----------------------------------------------------------------------------;


SMajorAscendDDA proc near

;align	4

	push	cx
	push	dx			;save
	mov	ax,SrcXE		; major axis extent is loop count
	mov	DDACount,ax
	xor	bx,bx			;source shadow starts at bit 0
	xor	dx,dx			;destination also at phase 0
	mov	cx,XErrorTerm

;
; The DDA loop is unfolded to amortize its overhead over several pixels
; First we need to decide where to jump into the loop.
;

	add	DDACount,3
	shr	DDACount,1
	jc	sa_count_was_even

;align	2

sa_count_was_odd:
	shr	DDACount,1
	jc	sa_pel1
	jmp	short sa_pel3

;align	4
sa_count_was_even:
	shr	DDACount,1
	jnc	sa_pel2

;
; In the DDA loop:
;   BX = source x, DX = dest x, CX = error term
;   DS:SI -> start of source scan, ES:DI -> start of dest scan
;

;align	2
sa_pel0:
	call	[TransferPelProc]	    ; transfer a pel
	inc	bx			    ; step major axis
	sub	cx,DstXE		    ; subtract minor axis extent
	jge	sa_pel1 		    ; step minor axis?
	add	cx,SrcXE		    ; yes, add major axis
	inc	dx			    ; step it

sa_pel1:
	call	[TransferPelProc]	    ; transfer a pel
	inc	bx			    ; step major axis
	sub	cx,DstXE		    ; subtract minor axis extent
	jge	sa_pel2 		    ; step minor axis?
	add	cx,SrcXE		    ; yes, add major axis
	inc	dx			    ; step it

sa_pel2:
	call	[TransferPelProc]	    ; transfer a pel
	inc	bx			    ; step major axis
	sub	cx,DstXE		    ; subtract minor axis extent
	jge	sa_pel3 		    ; step minor axis?
	add	cx,SrcXE		    ; yes, add major axis
	inc	dx			    ; step it

sa_pel3:
	call	[TransferPelProc]	    ; transfer a pel
	inc	bx			    ; step major axis
	sub	cx,DstXE		    ; subtract minor axis extent
	jge	sa_pel_batch_done	    ; step minor axis?
	add	cx,SrcXE		    ; yes, add major axis
	inc	dx			    ; step it

sa_pel_batch_done:
	dec	DDACount
	jnz	sa_pel0
	pop	dx
	pop	cx
	ret

SMajorAscendDDA endp


;----------------------------------------------------------------------------;
; SMajorDescendDDA							     ;
;									     ;
; This performs a source major ascending DDA.  TransferPelProc is called     ;
; for each pel.								     ;
;									     ;
; Entry:								     ;
;	DS = segment of work buffer					     ;
;	ES = segment of work buffer					     ;
;	SI = start of source scan					     ;
;	DI = start of dest scan						     ;
;	BP ->Bitblt frame						     ;
;									     ;
; Calls:								     ;
;	[TransferPelProc] to transfer each pel.				     ;
;									     ;
; Registers Preserved:							     ;
;	CX,DX,SI,DI,ES,DS						     ;
;									     ;
; Registers Destroyed:							     ;
;	AX,BX								     ;
;									     ;
;----------------------------------------------------------------------------;


SMajorDescendDDA proc near
	assumes ds,nothing
	assumes es,nothing

	push	cx
	push	dx
	mov	ax,SrcXE		    ; major axis extent is loop count
	mov	DDACount,ax
	xor	bx,bx			    ;we start at pel zero on shadow
	add	bx,ax			    ;go to the end pel of the scan
	dec	bx
	xor	dx,dx
	mov	cx,XErrorTerm

;
; The DDA loop is unfolded to amortize its overhead over several pixels
; First we need to decide where to jump into the loop.
;

	add	DDACount,3
	shr	DDACount,1
	jc	sd_count_was_even

;align	2
sd_count_was_odd:
	shr	DDACount,1
	jc	sd_pel1
	jmp	short sd_pel3

;align	4
sd_count_was_even:
	shr	DDACount,1
	jnc	sd_pel2

;
; In the DDA loop:
;   BX = source x, DX = dest x, CX = error term
;   DS:SI -> start of source scan, ES:DI -> start of dest scan
;

;align	2
sd_pel0:
	call	[TransferPelProc]	    ; transfer a pel
	dec	bx			    ; step major axis
	sub	cx,DstXE		    ; subtract minor axis extent
	jge	sd_pel1 		    ; step minor axis?
	add	cx,SrcXE		    ; yes, add major axis
	inc	dx			    ; step it

sd_pel1:
	call	[TransferPelProc]	    ; transfer a pel
	dec	bx			    ; step major axis
	sub	cx,DstXE		    ; subtract minor axis extent
	jge	sd_pel2 		    ; step minor axis?
	add	cx,SrcXE		    ; yes, add major axis
	inc	dx			    ; step it

sd_pel2:
	call	[TransferPelProc]	    ; transfer a pel
	dec	bx			    ; step major axis
	sub	cx,DstXE		    ; subtract minor axis extent
	jge	sd_pel3 		    ; step minor axis?
	add	cx,SrcXE		    ; yes, add major axis
	inc	dx			    ; step it

sd_pel3:
	call	[TransferPelProc]	    ; transfer a pel
	dec	bx			    ; step major axis
	sub	cx,DstXE		    ; subtract minor axis extent
	jge	sd_pel_batch_done	    ; step minor axis?
	add	cx,SrcXE		    ; yes, add major axis
	inc	dx			    ; step it

sd_pel_batch_done:
	dec	DDACount
	jnz	sd_pel0
	pop	dx
	pop	cx
	ret

SMajorDescendDDA endp

;----------------------------------------------------------------------------;
; DMajorAscendDDA							     ;
;									     ;
; This performs a dest major ascending DDA.  TransferPelProc is called	     ;
; for each pel.								     ;
;									     ;
; Entry:								     ;
;	DS = segment of work buffer					     ;
;	ES = segment of work buffer					     ;
;	SI = start of source scan					     ;
;	DI = start of dest scan						     ;
;	BP ->Bitblt frame						     ;
;									     ;
; Calls:								     ;
;	[TransferPelProc] to transfer each pel.				     ;
;									     ;
; Registers Preserved:							     ;
;	CX,DX,SI,DI,ES,DS						     ;
;									     ;
; Registers Destroyed:							     ;
;	AX,BX								     ;
;									     ;
;----------------------------------------------------------------------------;


DMajorAscendDDA proc near
	assumes ds,nothing
	assumes es,nothing

;align	4

	push	cx
	push	dx
	mov	ax,DstXE		    ; major axis extent is loop count
	mov	DDACount,ax
	xor	bx,bx			    ;we start at pel 0 on source
	xor	dx,dx		            ;we start at pel 0 for dest too
	mov	cx,XErrorTerm

;
; The DDA loop is unfolded to amortize its overhead over several pixels
; First we need to decide where to jump into the loop.
;

	add	DDACount,3
	shr	DDACount,1
	jc	da_count_was_even

;align	2
da_count_was_odd:
	shr	DDACount,1
	jc	da_pel1
	jmp	short da_pel3

;align	4
da_count_was_even:
	shr	DDACount,1
	jnc	da_pel2

;
; In the DDA loop:
;   BX = source x, DX = dest x, CX = error term
;   DS:SI -> start of source scan, ES:DI -> start of dest scan
;

;align	2
da_pel0:
	call	[TransferPelProc]	    ; transfer a pel
	inc	dx			    ; step major axis
	sub	cx,SrcXE		    ; subtract minor axis extent
	jge	da_pel1 		    ; step minor axis?
	add	cx,DstXE		    ; yes, add major axis
	inc	bx			    ; step it

da_pel1:
	call	[TransferPelProc]	    ; transfer a pel
	inc	dx			    ; step major axis
	sub	cx,SrcXE		    ; subtract minor axis extent
	jge	da_pel2 		    ; step minor axis?
	add	cx,DstXE		    ; yes, add major axis
	inc	bx			    ; step it

da_pel2:
	call	[TransferPelProc]	    ; transfer a pel
	inc	dx			    ; step major axis
	sub	cx,SrcXE		    ; subtract minor axis extent
	jge	da_pel3 		    ; step minor axis?
	add	cx,DstXE		    ; yes, add major axis
	inc	bx			    ; step it

da_pel3:
	call	[TransferPelProc]	    ; transfer a pel
	inc	dx			    ; step major axis
	sub	cx,SrcXE		    ; subtract minor axis extent
	jge	da_pel_batch_done	    ; step minor axis?
	add	cx,DstXE		    ; yes, add major axis
	inc	bx			    ; step it

da_pel_batch_done:
	dec	DDACount
	jnz	da_pel0
	pop	dx
	pop	cx
	ret

DMajorAscendDDA endp

;----------------------------------------------------------------------------;
; DMajorDescendDDA							     ;
;									     ;
; This performs a dest major descending DDA.  TransferPelProc is called	     ;
; for each pel.								     ;
;									     ;
; Entry:								     ;
;	DS = segment of work buffer					     ;
;	ES = segment of work buffer					     ;
;	SI = start of source scan					     ;
;	DI = start of dest scan						     ;
;	BP ->Bitblt frame						     ;
;									     ;
; Calls:								     ;
;	[TransferPelProc] to transfer each pel.				     ;
;									     ;
; Registers Preserved:							     ;
;	CX,DX,SI,DI,ES,DS						     ;
;									     ;
; Registers Destroyed:							     ;
;	AX,BX								     ;
;									     ;
;----------------------------------------------------------------------------;


DMajorDescendDDA proc near
	assumes ds,nothing
	assumes es,nothing

;align	4

	push	cx
	push	dx
	mov	ax,DstXE		    ; major axis extent is loop count
	mov	DDACount,ax
	xor	bx,bx			    ;we start at pel 0 of source
	add	bx,SrcXE
	dec	bx
	xor	dx,dx			    ;start at pel 0 of destination too
	mov	cx,XErrorTerm

;
; The DDA loop is unfolded to amortize its overhead over several pixels
; First we need to decide where to jump into the loop.
;

	add	DDACount,3
	shr	DDACount,1
	jc	dd_count_was_even

;align	2
dd_count_was_odd:
	shr	DDACount,1
	jc	dd_pel1
	jmp	short dd_pel3

;align	4
dd_count_was_even:
	shr	DDACount,1
	jnc	dd_pel2

;
; In the DDA loop:
;   BX = source x, DX = dest x, CX = error term
;   DS:SI -> start of source scan, ES:DI -> start of dest scan
;

;align	2
dd_pel0:
	call	[TransferPelProc]	    ; transfer a pel
	inc	dx			    ; step major axis
	sub	cx,SrcXE		    ; subtract minor axis extent
	jge	dd_pel1 		    ; step minor axis?
	add	cx,DstXE		    ; yes, add major axis
	dec	bx			    ; step it

dd_pel1:
	call	[TransferPelProc]	    ; transfer a pel
	inc	dx			    ; step major axis
	sub	cx,SrcXE		    ; subtract minor axis extent
	jge	dd_pel2 		    ; step minor axis?
	add	cx,DstXE		    ; yes, add major axis
	dec	bx			    ; step it

dd_pel2:
	call	[TransferPelProc]	    ; transfer a pel
	inc	dx			    ; step major axis
	sub	cx,SrcXE		    ; subtract minor axis extent
	jge	dd_pel3 		    ; step minor axis?
	add	cx,DstXE		    ; yes, add major axis
	dec	bx			    ; step it

dd_pel3:
	call	[TransferPelProc]	    ; transfer a pel
	inc	dx			    ; step major axis
	sub	cx,SrcXE		    ; subtract minor axis extent
	jge	dd_pel_batch_done	    ; step minor axis?
	add	cx,DstXE		    ; yes, add major axis
	dec	bx			    ; step it

dd_pel_batch_done:
	dec	DDACount
	jnz	dd_pel0
	pop	dx
	pop	cx
	ret

DMajorDescendDDA endp


;---------------------------Private-Routine------------------------------;
; TranserPelOr1
;
; This transfers a 1 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "or" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelOr1 proc near

	push	bx
	xchg	ax,cx			    ; save CX
	mov	cx,1000000000000111b
	and	cl,bl			    ; get bit offset in source byte
	shiftr	bx,3
	shr	ch,cl
	test	[si+bx],ch		    ; test the bit in source byte
	jz	o1_its_zero		    ; it was zero, do nothing

;align	4
o1_its_one:				    ; the bit was a one
	mov	bx,dx
	mov	cx,1000000000000111b
	and	cl,bl			    ; get bit offset in source byte
	shiftr	bx,3
	shr	ch,cl
	or	[di+bx],ch		    ; "or" it into dest byte

o1_its_zero:				    ; the bit was a zero
	xchg	ax,cx
	pop	bx
	ret

TransferPelOr1 endp


;---------------------------Private-Routine------------------------------;
; TranserPelAnd1
;
; This transfers a 1 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "and" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelAnd1 proc near

	push	bx
	xchg	ax,cx			    ; save CX
	mov	cx,1000000000000111b
	and	cl,bl			    ; get bit offset in source byte
	shiftr	bx,3
	shr	ch,cl
	test	[si+bx],ch		    ; test the bit in source byte
	jnz	a1_its_one		    ; it was a one, do nothing

a1_its_zero:				    ; the bit was a zero
	mov	bx,dx
	mov	cx,0111111100000111b
	and	cl,bl			    ; get bit offset in source byte
	shiftr	bx,3
	ror	ch,cl
	and	[di+bx],ch		    ; "and" it into dest byte

a1_its_one:				    ; the bit was a one
	xchg	ax,cx
	pop	bx
	ret

TransferPelAnd1 endp


;---------------------------Private-Routine------------------------------;
; TranserPelIgnore1
;
; This transfers a 1 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "ignore" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelIgnore1 proc near

	push	bx
	xchg	ax,cx			    ; save CX
	mov	cx,1000000000000111b
	and	cl,bl			    ; get bit offset in source byte
	shiftr	bx,3
	shr	ch,cl
	test	[si+bx],ch		    ; test the bit in source byte
	jnz	i1_its_one

i1_its_zero:				    ; the bit was a zero
	mov	bx,dx
	mov	cx,0111111100000111b
	and	cl,bl			    ; get bit offset in source byte
	shiftr	bx,3
	ror	ch,cl
	and	[di+bx],ch		    ; "and" it into dest byte
	xchg	ax,cx
	pop	bx
	ret

;align	4
i1_its_one:				    ; the bit was a one
	mov	bx,dx
	mov	cx,1000000000000111b
	and	cl,bl			    ; get bit offset in source byte
	shiftr	bx,3
	shr	ch,cl
	or	[di+bx],ch		    ; "and" it into dest byte
	xchg	ax,cx
	pop	bx
	ret

TransferPelIgnore1 endp


;---------------------------Private-Routine------------------------------;
; TransferPelOr4
;
; This transfers a 4 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "or" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelOr4 proc near
	assumes ds,nothing
	assumes es,nothing

	push	bx
	mov	ah,0f0h
	shr	bx,1
	mov	al,[si+bx]
	mov	bx,dx
	jc	o4_src_low

o4_src_high:
	shr	bx,1
	jnc	o4_src_high_dest_high

o4_src_high_dest_low:
	shiftr	al,4
	or	[di+bx],al
	pop	bx
	ret

;align	4
o4_src_high_dest_high:
	and	al,ah
	or	[di+bx],al
	pop	bx
	ret

;align	4
o4_src_low:
	shr	bx,1
	jnc	o4_src_low_dest_high

o4_src_low_dest_low:
	not	ah
	and	al,ah
	or	[di+bx],al
	pop	bx
	ret

;align	4
o4_src_low_dest_high:
	shiftl	al,4
	or	[di+bx],al
	pop	bx
	ret

TransferPelOr4 endp


;---------------------------Private-Routine------------------------------;
; TransferPelAnd4
;
; This transfers a 4 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "and" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelAnd4 proc near
	assumes ds,nothing
	assumes es,nothing

	push	bx
	mov	ah,0f0h
	shr	bx,1
	mov	al,[si+bx]
	mov	bx,dx
	jc	a4_src_low

a4_src_high:
	shr	bx,1
	jnc	a4_src_high_dest_high

a4_src_high_dest_low:
	shiftr	al,4
	or	al,ah
	and	[di+bx],al
	pop	bx
	ret

;align	4
a4_src_high_dest_high:
	not	ah
	or	al,ah
	and	[di+bx],al
	pop	bx
	ret

;align	4
a4_src_low:
	shr	bx,1
	jnc	a4_src_low_dest_high

a4_src_low_dest_low:
	or	al,ah
	and	[di+bx],al
	pop	bx
	ret

;align	4
a4_src_low_dest_high:
	or	al,ah
	rol	al,4
	and	[di+bx],al
	pop	bx
	ret

TransferPelAnd4 endp


;---------------------------Private-Routine------------------------------;
; TransferPelIgnore4
;
; This transfers a 4 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "ignore" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelIgnore4 proc near
	assumes ds,nothing
	assumes es,nothing

	push	bx
	mov	ah,0f0h
	shr	bx,1
	mov	al,[si+bx]
	mov	bx,dx
	jc	i4_src_low

i4_src_high:
	shr	bx,1
	jnc	i4_src_high_dest_high

i4_src_high_dest_low:
	shiftr	al,4
	and	ah,[di+bx]
	or	al,ah
	mov	[di+bx],al
	pop	bx
	ret

;align	4
i4_src_high_dest_high:
	mov	[di+bx],al
	pop	bx
	ret

;align	4
i4_src_low:
	shr	bx,1
	jnc	i4_src_low_dest_high

i4_src_low_dest_low:
	not	ah
	and	al,ah
	not	ah
	and	ah,[di+bx]
	or	al,ah
	mov	[di+bx],al
	pop	bx
	ret

;align	4
i4_src_low_dest_high:
	shiftl	al,4
	mov	[di+bx],al
	pop	bx
	ret

TransferPelIgnore4 endp


;---------------------------Private-Routine------------------------------;
; TransferPelOr8
;
; This transfers a 8 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "or" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelOr8 proc near
	assumes ds,nothing
	assumes es,nothing

	mov	al,[si+bx]
	xchg	bx,dx
	or	[di+bx],al
	xchg	bx,dx
	ret

TransferPelOr8 endp


;---------------------------Private-Routine------------------------------;
; TranserPelAnd8
;
; This transfers a 8 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "and" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelAnd8 proc near
	assumes ds,nothing
	assumes es,nothing

	mov	al,[si+bx]
	xchg	bx,dx
	and	[di+bx],al
	xchg	bx,dx
	ret

TransferPelAnd8 endp


;---------------------------Private-Routine------------------------------;
; TranserPelIgnore8
;
; This transfers a 8 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "ignore" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelIgnore8 proc near
	assumes ds,nothing
	assumes es,nothing

	mov	al,[si+bx]
	xchg	bx,dx
	mov	[di+bx],al
	xchg	bx,dx
	ret

TransferPelIgnore8 endp

;---------------------------Private-Routine------------------------------;
; TranserPelOr24
;
; This transfers a 24 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "or" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelOr24 proc near
	assumes ds,nothing
	assumes es,nothing

	push	bx
	push	dx
	mov	ax,bx
	shl	bx,1
	add	bx,ax
	mov	ax,dx
	shl	dx,1
	add	dx,ax
	mov	ax,[si+bx]
	xchg	bx,dx
	or	[di+bx],ax
	xchg	bx,dx
	mov	al,[si+bx+2]
	xchg	bx,dx
	or	[di+bx+2],al
	pop	dx
	pop	bx
	ret

TransferPelOr24 endp


;---------------------------Private-Routine------------------------------;
; TranserPelAnd24
;
; This transfers a 24 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "and" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelAnd24 proc near
	assumes ds,nothing
	assumes es,nothing

	push	bx
	push	dx
	mov	ax,bx
	shl	bx,1
	add	bx,ax
	mov	ax,dx
	shl	dx,1
	add	dx,ax
	mov	ax,[si+bx]
	xchg	bx,dx
	and	[di+bx],ax
	xchg	bx,dx
	mov	al,[si+bx+2]
	xchg	bx,dx
	and	[di+bx+2],al
	pop	dx
	pop	bx
	ret

TransferPelAnd24 endp


;---------------------------Private-Routine------------------------------;
; TranserPelIgnore24
;
; This transfers a 24 bit pel from a source x to a dest x.  The routine
; can assume that the dest pixels will be transfered in ascending order.
;
; The pel is transfered in "ignore" mode.
;
; Entry:
;	DS = segment of work buffer
;	ES = segment of work buffer
;	SI = start of source scan
;	DI = start of dest scan
;	BX = source x
;	DX = dest x
;	BP ->Bitblt frame
;
; Registers Preserved:
;	BX,CX,DX,SI,DI,ES,DS
;
; Registers Destroyed:
;	AX
;
; Note:
;  For performance reasons this routine has multiple exits.  Therefore
;  cProc's were not used.
;
; History:
;  Tue 01-Mar-1988 20:45:09	-by-	Brian Conte	[brianc]
; Created.
;-----------------------------------------------------------------------;

TransferPelIgnore24 proc near
	assumes ds,nothing
	assumes es,nothing

	push	bx
	push	dx
	mov	ax,bx
	shl	bx,1
	add	bx,ax
	mov	ax,dx
	shl	dx,1
	add	dx,ax
	mov	ax,[si+bx]
	xchg	bx,dx
	mov	[di+bx],ax
	xchg	bx,dx
	mov	al,[si+bx+2]
	xchg	bx,dx
	mov	[di+bx+2],al
	pop	dx
	pop	bx
	ret

TransferPelIgnore24 endp
;----------------------------------------------------------------------------;

sEnd	nres
end
