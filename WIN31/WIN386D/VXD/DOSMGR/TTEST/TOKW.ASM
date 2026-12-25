PUBLIC	IsMsDos

_TEXT	 SEGMENT WORD PUBLIC 'CODE'
assume	cs:_TEXT,ss:nothing,ds:nothing,es:nothing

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
;;	  pop	  word ptr [Rety+2]
	push	bp
	push	ds
	push	es
	push	si
	push	di
	mov	word ptr [SvStck],sp
	mov	word ptr [SvStck+2],ss
	mov	si,cs
	mov	ss,si
	mov	sp,offset _TEXT:MyStk
	push	dx
	push	cs
	pop	dx
	push	cx
	push	bx
	push	ax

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

DaCookie   EQU	(bp + (offset _TEXT:MyIret - (offset _TEXT:MyStk - ((4*2) + DAFRMSZ))))

	xor	ax,ax
	mov	ds,ax
	cli
	mov	word ptr [DaSP],bp
	mov	ax,word ptr ds:[04h]
	mov	word ptr [Vect1],ax
	mov	ax,word ptr ds:[06h]
	mov	word ptr [Vect1+2],ax
	mov	bx,offset _TEXT:MyIret
	mov	word ptr ds:[04h],bx
	mov	word ptr ds:[06h],cs
	mov	byte ptr [DaCookie + 1],021h
	mov	ax,word ptr ds:[08h]
	mov	word ptr [Vect2],ax
	mov	ax,word ptr ds:[0Ah]
	mov	word ptr [Vect2+2],ax
	mov	word ptr ds:[08h],bx
	mov	byte ptr [DaCookie],0CDh
	mov	word ptr ds:[0Ah],cs
	mov	ax,word ptr ds:[0Ch]
	mov	word ptr [Vect3],ax
	mov	ax,word ptr ds:[0Eh]
	mov	word ptr [Vect3+2],ax
	mov	word ptr ds:[0Eh],cs
	mov	word ptr ds:[0Ch],bx
	sti
	mov	ax,word ptr cs:[MyIretA]
	mov	ax,5200h
	mov	bx,word ptr [MyStk]
	mov	cx,word ptr [StkBt]
	and	byte ptr [DaAX+1],NOT DaBitB
	int	21h
	mov	ax,es
	mov	cx,bx
	or	cx,ax
	mov	cx,48
	mov	es,dx
	jz	DaFinishedJ5
	lea	di,[DaSysI]
	mov	ds,ax
	mov	si,bx
	cld
	rep	movsb
	jmp	short Foop7
Foop7:
	mov	ax,3000h
	int	21h
	mov	bx,offset _TEXT:Fooz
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
	mov	ax,3801h
	lea	bx,DaCnt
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
	mov	ax,word ptr [DaSysI+12h]
	or	ax,word ptr [DaSysI+14h]
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+16h]
	or	ax,word ptr [DaSysI+18h]
	jz	DaFinishedJ1
	mov	ax,word ptr [DaSysI+0Ch]
	or	ax,word ptr [DaSysI+0Eh]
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
	pop	bx
	pop	es
	cmp	al,0FFh
	jne	BooN
	or	word ptr [DaBingle],DaNTw
BooN:
	pop	ds
	pop	dx
	jmp	short Foop4
Foop4:
	mov	si,offset _TEXT:Fooey
	mov	cx,offset _TEXT:DaEnd
	sub	si,cx
	push	si
	add	si,cx
	lea	di,[DaStuff]
	pop	cx
	neg	cx
	rep	movsb
	mov	si,offset _TEXT:DaFini
	cli
	jmp	short Foop3
Foop3:
	mov	di,3CC1h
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
	mov	dx,ss
	test	al,24h
	lea	si,[DaStuff+(offset _TEXT:FooeyR - offset _TEXT:Fooey)]
	xor	di,0702h
Yaz:
	sti
	mov	ax,0046h
	mov	es,ax
	mov	ax,word ptr es:[000Ch]
	and	ax,0000000000000010b
	mov	word ptr [DaTicker],ax
	mov	cx,word ptr (((offset _TEXT:Fooey2a - offset _TEXT:FooeyHooey) + 1) / 2)
	mov	bx,word ptr [DaBingle]
	push	ds
	pop	es
	push	dx
	push	si
	jmp	short Foop2
Foop2:
	ret

Fooey:
	db	"AARD"
FooeyR:
	lea	si,[si+(offset _TEXT:FooeyHooey - offset _TEXT:FooeyR)]
	mov	dx,di
	mov	bx,cx
	mov	di,si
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
	mov	si,offset _TEXT:Fooey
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
	les	si,[Vect2]
	cli
	mov	word ptr ds:[08h],si
	mov	word ptr ds:[0Ah],es
	les	si,[Vect1]
	mov	word ptr ds:[04h],si
	mov	word ptr ds:[06h],es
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
	jmp	word ptr [Rety]

MyIret:
	db	0FFh,0FFh
MyIretA:
	iret

DaEnd	label	byte

IsMsDos  endp

_TEXT	 ENDS
	END
