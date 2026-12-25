;	AMACROS.INC


;Written by Murray Sargent (v-murrs) July 19, 1991

ifdef	N386
.386p

ifndef ?BeQuiet
	%out	Some 386 enhancements enabled
endif

es_bx	equ	[ebx]
es_di	equ	[edi]

_eax	equ	eax
_ebx	equ	ebx
_ecx	equ	ecx
_edx	equ	edx
_esi	equ	esi
_edi	equ	edi
_ebp	equ	ebp

_edw	macro	x
	dd	x
	endm

_FDW	macro	x
	df	x
	endm

movm	macro	x,y		;x = y
	ife	type y		;NOTE: don't use with [reg]
	mov	x,y
	else
	mov	eax,y
	mov	x,eax
	endif
	endm

addm	macro	x,y,z		;x += y
	ifnb	<z>		;x = y + z
	mov	eax,y
	add	eax,z
	mov	x,eax
	else

	ife	type y		;NOTE: don't use with [reg]
	add	x,y
	else
	mov	eax,y
	add	x,eax
	endif

	endif
	endm

subm	macro	x,y,z		;x -= y
	ifnb	<z>		;x = y - z
	mov	eax,y
	sub	eax,z
	mov	x,eax
	else

	ife	type y
	sub	x,y
	else
	mov	eax,y
	sub	x,eax
	endif

	endif
	endm

cmpm	macro	x,y		;Compare x to y, setting CF and ZF accordingly
	ife	type y		;Is y a constant?
	cmp	x,y
	else
	mov	eax,x
	cmp	eax,y
	endif
	endm

incm	macro	x		;Increment x
	inc	x
	endm

decm	macro	x		;decrement x (affects CF)
	dec	x
	endm

negm	macro	x		;Negate x
	neg	x
	endm

xchgm	macro	x,y		;exchange x and y
	ifidn	<x>,<dxax>
	xchg	eax,y
	else
	mov	eax,x
	xchg	eax,y
	mov	x,eax
	endif
	endm

adrovr	macro			;Address override for 32-bit addressing
	db	67h
	endm

oprovr	macro			;Address override for 32-bit addressing
	db	66h
	endm

cwdx	macro
	cwde
	endm

_movzx	macro	ereg,rm
	movzx	ereg,rm
	endm

repmovs	macro
	shr	ecx,2
	rep	movsd
	endm

repcmps	macro
	shr	ecx,2
	repe	cmpsd
	endm

repscas	macro
	shr	ecx,2
	repe	scasd
	endm

eLMHtoP	macro	r1,r2
ifnb <r2>
	movzx	e&r1,[r2]
else
	movzx	e&r1,[r1]
endif
	endm

else				;N386: 8086 macro expansions follow

es_bx	equ	es:[bx]
es_di	equ	es:[di]
_eax	equ	ax
_ebx	equ	bx
_ecx	equ	cx
_edx	equ	dx
_esi	equ	si
_edi	equ	di
_ebp	equ	bp

_edw	macro	x
	dw	x
	endm

_FDW	macro	x
	dw	x
	endm

movm	macro	x,y		;x = y
	ife	type y
	mov	word ptr x,y
	mov	word ptr x+2,0	;Need 32-bit extension
	else
	mov	ax,word ptr y
	mov	word ptr x,ax
	mov	ax,word ptr y+2
	mov	word ptr x+2,ax
	endif
	endm

addm	macro	x,y,z		;x += y
	ifnb	<z>		;x = y + z
	mov	ax,word ptr y
	add	ax,word ptr z
	mov	word ptr x,ax
	mov	ax,word ptr y+2
	adc	ax,word ptr z+2
	mov	word ptr x+2,ax
	else

	ife	type y
	add	word ptr x,y
	adc	word ptr x+2,0	;Need 32-bit extension
	else
	mov	ax,word ptr y
	add	word ptr x,ax
	mov	ax,word ptr y+2
	adc	word ptr x+2,ax
	endif

	endif
	endm

subm	macro	x,y,z		;x -= y
	ifnb	<z>		;x = y - z
	mov	ax,word ptr y
	sub	ax,word ptr z
	mov	word ptr x,ax
	mov	ax,word ptr y+2
	sbb	ax,word ptr z+2
	mov	word ptr x+2,ax
	else

	ife	type y
	sub	word ptr x,y
	sbb	word ptr x+2,0	;Need 32-bit extension
	else
	mov	ax,word ptr y
	sub	word ptr x,ax
	mov	ax,word ptr y+2
	sbb	word ptr x+2,ax
	endif

	endif
	endm

cmpm	macro	x,y		;Compare x to y, setting CF and ZF accordingly
	local	cmpmcnt
	ife	type y		;Is y a constant?
	cmp	word ptr x+2,0	;Yes. Need 32-bit extension
	jnz	cmpmcnt
	cmp	word ptr x,y
	else
	mov	ax,word ptr x+2	;No, y is a variable
	cmp	ax,word ptr y+2
	jnz	cmpmcnt
	mov	ax,word ptr x
	cmp	ax,word ptr y
	endif
cmpmcnt:
	endm

incm	macro	x		;Increment x
	local	incmcnt
	inc	word ptr x
	jnz	incmcnt
	inc	word ptr x+2
incmcnt:
	endm

decm	macro	x		;decrement x (affects CF)
	local	decmcnt
	sub	word ptr x,1
	ja	decmcnt
	sbb	word ptr x+2,0
decmcnt:
	endm

negm	macro	x		;Negate x
	xor	ax,ax
	sub	ax,word ptr x
	mov	word ptr x,ax
	mov	ax,0
	sbb	ax,word ptr x+2
	mov	word ptr x+2,ax
	endm

xchgm	macro	x,y		;exchange x and y
	ifidn	<x>,<dxax>
	xchg	ax,word ptr y
	xchg	dx,word ptr y+2
	else
	mov	ax,word ptr x
	xchg	ax,word ptr y
	mov	word ptr x,ax
	mov	ax,word ptr x+2
	xchg	ax,word ptr y+2
	mov	word ptr x+2,ax
	endif
	endm

adrovr	macro			;No override for 16-bit addressing
	endm

oprovr	macro			;Address override for 32-bit addressing
	endm

_movzx	macro	ereg,rm
	mov	ereg,rm
	endm

repmovs	macro
	shr	cx,1
	rep	movsw
	endm

repcmps	macro
	shr	cx,1
	repe	cmpsw
	endm

repscas	macro
	shr	cx,1
	repe	scasw
	endm

eLMHtoP	macro	r1,r2
	LMHtoP r1,r2		;; Local Movable Handle to pointer
	endm

endif				;N386


;8080-style return macros due to Greg Whitten (gregw)

genrcc	macro	cc
r&cc	&macro	labl
if	$-___ret gt 126d
	jn&cc	$+3		;;Skip around ret
___ret	= $
	ret
else
	j&cc	___ret		;;jmp to last ret
endif
	&endm

rn&cc	&macro	labl
if	$-___ret gt 126d
	j&cc	$+3		;;Skip around ret
___ret	= $
	ret
else
	jn&cc	___ret		;;jmp to last ret
endif
	&endm

;Conditional call/jmp macros due to Murray Sargent (v-murrs)

call&cc	&macro	labl
	jn&cc	$+5		;;Skip around call
	call	labl
	&endm

calln&cc	&macro	labl
	j&cc	$+5		;;Skip around call
	call	labl
	&endm

ifdef	N386
jmp&cc	&macro	labl
	j&cc	labl
	&endm

jmpn&cc	&macro	labl
	jn&cc	labl
	&endm

else
jmp&cc	&macro	labl
	local	jmpcc
	jn&cc	short jmpcc	;;Skip around jmp
	jmp	labl
jmpcc:
	&endm

jmpn&cc	&macro	labl
	local	jmpncc
	j&cc	short jmpncc	;;Skip around jmp
	jmp	labl
jmpncc:
	&endm
endif				;;N386
	endm


;rcc, rncc, callcc, callncc, jmpcc, and jmpncc macro generators

genrcc	a
genrcc	ae
genrcc	b
genrcc	be
genrcc	c
genrcc	e
genrcc	g
genrcc	ge
genrcc	l
genrcc	le
genrcc	o
;genrcc  s	    ; stupid thing conflicts with jmps for 'jmp short'!!!!
genrcc	z

return	macro
___ret	= $
	ret
	endm

?BeQuiet	equ	1
