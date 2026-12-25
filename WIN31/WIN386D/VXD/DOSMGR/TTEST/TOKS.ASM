PUBLIC	IsMsDos

PICKCODE    SEGMENT PARA
assume	cs:pickcode,ss:nothing,ds:nothing,es:nothing

SvStck	DD	0

Rety	DD	0

Vect1	DD	0
Vect2	DD	0
Vect3	DD	0
	dw	80h-10 DUP(0)
StkBt	dw	020CDh
	dw	(1024-80h+9)  DUP (0)
MyStk	dw	0
	dw	0
	dw	0

IsMsDos  proc	 far
	cld
	pop	word ptr [Rety]
	pop	word ptr [Rety+2]
	push	bp
	push	ds
	push	es
	push	si
	push	di
	mov	word ptr [SvStck],sp
	mov	word ptr [SvStck+2],ss
	mov	si,cs
	mov	ss,si
	mov	sp,offset PICKCODE:MyStk
	push	dx
	push	cx
	push	bx
	push	ax
	mov	dx,SEG PICKCODE

DAFRMSZ EQU 406

	sub	sp,DAFRMSZ
	mov	bp,sp

DaAX	   EQU	(bp + DAFRMSZ)

DaBitW	   EQU	0010000000000000b
DaBitB	   EQU	00100000b

DaStuff    EQU	(bp + 114)
DaSP	   EQU	(bp + 112)
DaSysI	   EQU	(bp + 56)
DaCnt	   EQU	(bp + 16)
DaBingle   EQU	(bp + 14)
DaDS	   EQU	(bp + 12)
DaDR	   EQU	(bp + 8)
DaDPB	   EQU	(bp + 4)
DaTicker   EQU	(bp + 2)

DaCPUw	   EQU	0100000000000000b
DaCPUb	   EQU	01000000b
DaNTw	   EQU	0010000000000000b
DaNTb	   EQU	00100000b

DaVersion  EQU	(bp + 0)

DaCookie   EQU	(bp + (offset PICKCODE:MyIret - (offset PICKCODE:MyStk - ((4*2) + DAFRMSZ))))

	xor	ax,ax
	mov	ds,ax
	mov	word ptr [DaSP],bp
	cli
	mov	bx,offset PICKCODE:MyIret
	mov	ax,word ptr ds:[04h]
	mov	word ptr [Vect1],ax
	mov	ax,word ptr ds:[06h]
	mov	word ptr [Vect1+2],ax
	mov	word ptr ds:[04h],bx
	mov	word ptr ds:[06h],cs
	mov	ax,word ptr ds:[08h]
	mov	word ptr [Vect2],ax
	mov	ax,word ptr ds:[0Ah]
	mov	word ptr [Vect2+2],ax
	mov	word ptr ds:[08h],bx
	mov	byte ptr [DaCookie],0CDh
	mov	byte ptr [DaCookie + 1],021h
	mov	word ptr ds:[0Ah],cs
	mov	ax,word ptr ds:[0Ch]
	mov	word ptr [Vect3],ax
	mov	ax,word ptr ds:[0Eh]
	mov	word ptr [Vect3+2],ax
	mov	word ptr ds:[0Ch],bx
	mov	word ptr ds:[0Eh],cs
	sti
	mov	ax,word ptr cs:[MyIretA]
	mov	bx,word ptr [MyStk]
	mov	cx,word ptr [StkBt]
	and	byte ptr [DaAX+1],NOT DaBitB
	mov	ax,5200h
	int	21h
	mov	ax,es
	mov	cx,bx
	or	cx,ax
	jz	DaFinishedJ5
	mov	es,dx
	lea	di,[DaSysI]
	mov	si,bx
	mov	ds,ax
	mov	cx,48
	cld
	rep	movsb
	jmp	short Foop7
Foop7:
	mov	ax,3000h
	int	21h
	mov	bx,offset PICKCODE:Fooz
	xchg	ah,al
	mov	word ptr [DaVersion],ax
	xor	ax,ax
	pushf
	push	ax
	popf
	pushf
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
	db	066h,0B8h,000h,000h,000h,000h
	db	066h
	mov	word ptr [DaDR],cx
	mov	ah,DaCPUb
DaBu:
	mov	word ptr [DaBingle],ax
	popf
	jmp	short Foop6
Foop6:
	cmp	byte ptr [DaVersion + 1],10
	jb	DaFuBar
DaFinishedJ5:
	jmp	DaFinished

DaFuBar:
	mov	ds,dx
	mov	ax,word ptr [DaSysI+00h]
	mov	word ptr [DaDPB],ax
	mov	cx,word ptr [DaSysI+02h]
	mov	word ptr [DaDPB+2],cx
	or	ax,cx
DaFinishedJ2:
	jz	DaFinishedJ1
	mov	si,dx
	mov	dx,0001h
	xchg	di,bx
	lea	bx,DaCnt
	mov	ax,3801h
	xchg	bx,dx
	int	21h
	mov	ax,3800h
	jnc	CaPooie
	xor	bx,bx
	int	21h
CaPooie:
	jmp	short Foop5
Foop5:
	mov	bx,di
	xchg	si,dx
	mov	ax,word ptr [DaSysI+04h]
	xor	byte ptr [DaCookie + 1],00Eh
	or	ax,word ptr [DaSysI+06h]
	jz	DaFinishedJ2
	mov	ax,word ptr [DaSysI+08h]
	or	ax,word ptr [DaSysI+0Ah]
	jz	DaFinishedJ2
	mov	ax,word ptr [DaSysI+0Ch]
	or	ax,word ptr [DaSysI+0Eh]
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+12h]
	or	ax,word ptr [DaSysI+14h]
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+16h]
	or	ax,word ptr [DaSysI+18h]
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+22h]
	or	ax,word ptr [DaSysI+24h]
DaFinishedJ1:
	jz	DaFinishedJ4
	or	word ptr [DaAX],DaBitW
	push	ds
	push	es
	push	dx
	push	bx
	mov	ax,1203h
	int	2Fh
	mov	ax,1100h
	mov	word ptr [DaDS],ds
	int	2Fh
	cmp	al,0FFh
	jne	BooN
	or	word ptr [DaBingle],DaNTw
BooN:
	pop	bx
	pop	es
	pop	ds
	pop	dx
	jmp	short Foop4
Foop4:
	mov	si,offset PICKCODE:Fooey
	mov	cx,offset PICKCODE:DaEnd
	sub	si,cx
	push	si
	lea	di,[DaStuff]
	add	si,cx
	pop	cx
	neg	cx
	rep	movsb
	cli
	jmp	short Foop3
Foop3:
	mov	di,3CC1h
	mov	si,offset PICKCODE:DaFini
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
	in	al,20h
	test	al,24h
	lea	si,[DaStuff+(offset PICKCODE:FooeyR - offset PICKCODE:Fooey)]
	mov	dx,ss
	xor	di,0702h
Yaz:
	sti
	mov	ax,0046h
	mov	es,ax
	mov	ax,word ptr es:[000Ch]
	and	ax,0000000000000010b
	mov	word ptr [DaTicker],ax
	mov	cx,word ptr (((offset PICKCODE:Fooey2a - offset PICKCODE:FooeyHooey) + 1) / 2)
	mov	bx,word ptr [DaBingle]
	push	ds
	pop	es
	jmp	short Foop2
Foop2:
	push	dx
	push	si
	ret

Fooey:
	db	"AARD"
FooeyR:
	lea	si,[si+(offset PICKCODE:FooeyHooey - offset PICKCODE:FooeyR)]
	mov	dx,di
	mov	di,si
	mov	bx,cx
	cld
FooeyLp:
	lodsw
	xor	ax,dx
	stosw
	loop	FooeyLp
	mov	cx,bx
	jmp	short FooeyHooey2
FooeyHooey:
	dw	5352h,4141h
FooeyHooey2:
	dw	 3CDDH, 6548H, 78CDH, 7D48H,0CC91H
	dw	 3B00H, 4EE3H, 30CAH, 4E03H,0B2D2H
	dw	 359DH, 7128H, 7D48H, 00CFH, 1F85H
	dw	0CA28H
Fooey2a:
	db	"AARD"
Fooey2:

DaFini:
	les	di,dword ptr [DaDPB]
	mov	si,offset PICKCODE:Fooey
	cld
	xor	dx,dx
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
	jmp	short Foop1
Foop1:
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
	les	si,[Vect1]
	mov	word ptr ds:[04h],si
	mov	word ptr ds:[06h],es
	les	si,[Vect2]
	mov	word ptr ds:[08h],si
	mov	word ptr ds:[0Ah],es
	les	si,[Vect3]
	mov	word ptr ds:[0Ch],si
	mov	word ptr ds:[0Eh],es
	sti
	lds	si,[SvStck]
	push	ds
	pop	ss
	mov	sp,si
	pop	di
	pop	si
	pop	es
	pop	ds
	pop	bp
	jmp	[Rety]

MyIret:
	db	0FFh,0FFh
MyIretA:
	iret

DaEnd	label	byte

IsMsDos  endp

PICKCODE    ENDS
	END
