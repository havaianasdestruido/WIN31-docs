PUBLIC	IsMsDos

_TEXT	 SEGMENT WORD PUBLIC 'code'
assume	cs:_TEXT,ss:nothing,ds:nothing,es:nothing

Rety	DD	0

Vect3	DD	0
Vect1	DD	0
Vect2	DD	0

SvStck	DD	0
	dw	80h-10 DUP(0)
StkBt	dw	020CDh
	dw	(1022-80h+9) DUP (0704h)
MyStk	dw	0
	dw	0
	dw	0

MyIret:
	db	0FFh,0FFh
	iret

IsMsDos  proc	 near
	cld
	pop	word ptr [Rety]
;;;;	    pop     word ptr [Rety+2]
	push	bp
	push	ds
	push	si
	push	di
	push	es
	mov	word ptr [SvStck],sp
	mov	word ptr [SvStck+2],ss
	mov	si,cs
	mov	ss,si
	mov	sp,offset MyStk
	push	dx
	push	cx
	push	bx
	push	cs
	pop	dx
	push	ax

DAFRMSZ EQU 304

	sub	sp,DAFRMSZ
	mov	bp,sp

DaAX	   EQU	(bp + DAFRMSZ)

DaBitW	   EQU	0010000000000000b
DaBitB	   EQU	00100000b

DaStuff    EQU	(bp + 74)
DaSP	   EQU	(bp + 72)
DaSysI	   EQU	(bp + 14)
DaBingle   EQU	(bp + 12)
DaDPB	   EQU	(bp + 8)
DaTicker   EQU	(bp + 6)

DaCPUw	   EQU	0100000000000000b
DaCPUb	   EQU	01000000b

DaVersion  EQU	(bp + 4)
DaDR	   EQU	(bp + 0)

DaCookie   EQU	(bp + (offset MyIret - (offset MyStk - ((4*2) + DAFRMSZ))))

	mov	word ptr [DaSP],bp
	xor	ax,ax
	mov	ds,ax
	cli
	mov	ax,word ptr ds:[0Eh]
	mov	word ptr [Vect3+2],ax
	mov	ax,word ptr ds:[04h]
	mov	word ptr [Vect1],ax
	mov	ax,word ptr ds:[06h]
	mov	word ptr [Vect1+2],ax
	mov	bx,offset MyIret
	mov	word ptr ds:[06h],cs
	mov	word ptr ds:[04h],bx
	mov	ax,word ptr ds:[08h]
	mov	word ptr [Vect2],ax
	mov	ax,word ptr ds:[0Ah]
	mov	word ptr [Vect2+2],ax
	mov	word ptr ds:[0Ah],cs
	mov	word ptr ds:[08h],bx
	mov	ax,word ptr ds:[0Ch]
	mov	word ptr [Vect3],ax
	mov	byte ptr [DaCookie + 1],021h
	mov	word ptr ds:[0Ch],bx
	mov	word ptr ds:[0Eh],cs
	sti
	mov	bx,word ptr [MyStk]
	mov	ax,word ptr cs:[DaPPP]
	mov	ax,5200h
	mov	byte ptr [DaCookie],0CDh
	mov	cx,word ptr [StkBt]
	and	byte ptr [DaAX+1],NOT DaBitB
	int	21h
	mov	cx,bx
	mov	ax,es
	or	cx,ax
	jz	DaFinishedJ2
	mov	es,dx
	lea	di,[DaSysI]
	mov	si,bx
	mov	ds,ax
	mov	ax,3000h
	mov	cx,48
	cld
	rep	movsb
	jmp	short Foop7
Foop7:
	int	21h
	xchg	ah,al
	mov	bx,offset Fooz
	mov	word ptr [DaVersion],ax
	xor	ax,ax
	pushf
	push	ax
	popf
	pushf
	nop
	pop	ax
	and	ax,8000h
	jnz	DaBu
	mov	ax,7000h
	push	ax
	popf
	pushf
	pop	ax
	and	ax,7000h
	jz	DaBu
	db	090h,066h,0B8h,000h,000h,000h,000h,090h
	db	066h
	mov	word ptr [DaDR],cx
	mov	ah,DaCPUb
DaBu:
	mov	word ptr [DaBingle],ax
	popf
	jmp	short Foop6
Foop6:
	cmp	byte ptr [DaVersion + 1],10
	jae	DaFinishedJ4
	mov	ds,dx
	mov	cx,word ptr [DaSysI+02h]
	mov	word ptr [DaDPB+2],cx
	mov	ax,word ptr [DaSysI+00h]
	mov	word ptr [DaDPB],ax
	or	ax,cx
DaFinishedJ2:
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+12h]
	or	ax,word ptr [DaSysI+14h]
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+04h]
	or	ax,word ptr [DaSysI+06h]
	jz	DaFinishedJ2
	mov	ax,word ptr [DaSysI+08h]
	or	ax,word ptr [DaSysI+0Ah]
	jz	DaFinishedJ2
	mov	ax,word ptr [DaSysI+0Ch]
	or	ax,word ptr [DaSysI+0Eh]
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+16h]
	or	ax,word ptr [DaSysI+18h]
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+22h]
	or	ax,word ptr [DaSysI+24h]
DaFinishedJ1:
	jz	DaFinishedJ4
	mov	cx,offset DaEnd
	or	word ptr [DaAX],DaBitW
	mov	si,offset Fooey
	sub	si,cx
	push	si
	lea	di,[DaStuff]
	add	si,cx
	pop	cx
	neg	cx
	rep	movsb
	cli
	jmp	short Foop5
Foop5:
	mov	di,3CC1h
	mov	si,offset DaFini
	jmp	short Fooz
DaFinishedJ4:
	jmp	DaFinished
FooString:
	db	"(C) Copyright MICROSOFT Corp. 1991"
Fooza:
	db	(16-((offset Fooza - offset SvStck) AND 000Fh)) DUP (0)
Fooz:
;;;;	    xor     word ptr [bx+5],9E7Bh
	db	90h,90h
	mov	dx,ss
	in	al,20h
	test	al,24h
	lea	si,[DaStuff+(offset FooeyR - offset Fooey)]
	xor	di,0702h
Yaz:
	sti
	mov	cx,word ptr (((offset Fooey2a - offset FooeyHooey) + 1) / 2)
	mov	bx,word ptr [DaBingle]
	mov	ax,0046h
	mov	es,ax
	mov	ax,word ptr es:[000Ch]
	and	ax,0000000000000010b
	mov	word ptr [DaTicker],ax
	push	ds
	pop	es
	jmp	short Foop4
Foop4:
	push	dx
	push	si
Xyz Proc far
	ret
Xyz EndP

Fooey:
	db	"AARD"
FooeyR:
	lea	si,[si+(offset FooeyHooey - offset FooeyR)]
	mov	bx,cx
	mov	dx,di
	mov	di,si
	cld
FooeyLp:
	lodsw
	xor	ax,dx
	nop
	stosw
	loop	FooeyLp
	mov	cx,bx
	nop
	jmp	short FooeyHooey2
FooeyHooey:
	dw	5352h,4141h
FooeyHooey2:
	dw	3CDDh,6548H,78CFh,7D48h,30EBh
	dw	4E03h,0B2CAh,379Dh,7928h
Fooey2a:
	db	"AARD"
Fooey2:

DaFini:
	xor	dx,dx
	les	di,dword ptr [DaDPB]
	mov	si,offset Fooey
	cld
Chkit:
	lodsw
	xchg	ah,al
	xor	ax,0702h
	and	ax,0010101000101010b
	add	ax,word ptr es:[di]
	lea	di,[di+2]
	jc	Bobo
	shr	ax,1
	jnc	Bobo
	dec	ax
Bobo:
	add	dx,ax
	loop	Chkit
	mov	di,word ptr [DaDPB]
	lea	di,[di+18]
	cmp	byte ptr [DaVersion + 1],4
	jb	Da3Ver
	inc	di
Da3Ver:
	add	dx,word ptr es:[di+2]
	or	dx,bx
	jz	DaFinished
	and	word ptr [DaAX],NOT DaBitW
DaFinished:
	jmp	short Foop3
Foop3:
	test	word ptr [DaBingle],DaCPUw
	jz	DaBu2
	db	66h
	mov	ax,word ptr [DaDR]
DaBu2:
	mov	sp,word ptr [DaSP]
	add	sp,DAFRMSZ
	pop	ax
	pop	bx
	pop	cx
	pop	dx
	xor	si,si
	mov	ds,si
	cli
	les	si,[Vect2]
	mov	word ptr ds:[08h],si
	mov	word ptr ds:[0Ah],es
	les	si,[Vect3]
	mov	word ptr ds:[0Ch],si
	mov	word ptr ds:[0Eh],es
	les	si,[Vect1]
	mov	word ptr ds:[04h],si
	mov	word ptr ds:[06h],es
	sti
	lds	si,[SvStck]
	push	ds
	pop	ss
	mov	sp,si
	pop	es
	pop	di
	pop	si
	pop	ds
	pop	bp
DaPPP:
	jmp	word ptr [Rety]

DaEnd	label	byte

IsMsDos  endp

_TEXT	 ENDS
	END
