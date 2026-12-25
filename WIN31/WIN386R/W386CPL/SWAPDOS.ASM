	TITLE	Assembler helper routines for spart.c

PAGE	58,132

;
; NOTE that we are actually LARGE model, this decl doesn't actually
; do much of anything in our case.
;
memC	EQU	1		; Compact model
?PLM	=	0		; C calling convention
?WIN	=	0		; Not windows
.286

include cmacros.inc

ExternFP	SwapFile,PASCAL

; WORD FAR PASCAL SwapFile(HWND,HANDLE,BOOL,BOOL,unsigned char,ULONG,
;			   BOOL,LPSTR,ULONG,unsigned char)

STACK  SEGMENT STACK WORD 'stack'
	DB 8192 DUP (0)
StackTop label word
	DW	0
	DW	0
STACK  ENDS

sBegin	DATA

ExternW fSetup

SizeParm	dd	0

DrvLet		db	0

DelFlg		db	0

;
; Bogus message like Winstub has, with space for translation.
;
BogusMes	DB	"This program requires Microsoft Windows.",13,10,"$"
TranslatePad	DB	"                                        "

Delname 	db	128 DUP(0)

sEnd	DATA

sBegin	CODE

assumes CS, CODE

;**	DOSSpartStart - Startup routine - DOS VERSION ONLY
;
;   This module is NO LINKED into the windows version
;
DOSSpartStart proc far
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
    ;
    ; Set the stack up so that DS == SS. We are compiled LARGE MODEL SS != DS
    ;	but if SS acually == DS, so what.
    ;
	mov	ax,SEG DGROUP
	mov	ss,ax
    assumes ss,DGROUP
	mov	sp,offset DGROUP:StackTop
	mov	es,ax
    assumes es,DGROUP
    ;
    ; Parse the args. WE ARE VERY FUSSY ABOUT THESE, to make the parsing simple.
    ;  We KNOW how the guy who runs us, WIN386.EXE, behaves, we do not care
    ;  about there actually being a "user" interface to this thing.
    ;
    ; TWO FORMS
    ;
    ;	/c /dX /snnnn	Create, on Drive X, Size nnnn K.
    ;
    ;	/d /f:X:\...	Delete, SPART.PAR WFP file name.
    ;
	mov	si,80h
	xor	cx,cx
	cld
	lodsb
	mov	cl,al
	jcxz	DoBogusJ
SkipLead:
	lodsb
	cmp	al,' '
	je	Doskip1
	cmp	al,09h
	jne	GotChr
Doskip1:
	loop	SkipLead
DoBogusJ:
	jmp	DoBogus

GotChr:
	cmp	al,'/'
	jne	DoBogusJ
	lodsw
	sub	cx,3
	jbe	DoBogusJ
	cmp	ax," d"
	je	DoDelete
	cmp	ax," c"
	jne	DoBogusJ
	sub	cx,6
	jbe	DoBogusJ
	lodsw
	cmp	ax,"d/"
	jne	DoBogusJ
	lodsw
	cmp	ah,' '
	jne	DoBogusJ
	cmp	al,'A'
	jb	DoBogusJ
	cmp	al,'Z'
	ja	DoBogusJ
	mov	[DrvLet],al
	lodsw
	cmp	ax,"s/"
	jne	DoBogusJ
.386
	xor	eax,eax 			; Result = 0
ConvSize:
	movzx	ebx, BYTE PTR [si]		; ECX = Next char in string
	sub	bl, '0' 			; ECX = 0-9
	jc	SHORT DoBogusJ			; If carry then not a digit
	cmp	bl, 9				; Q: Greater than 9?
	ja	SHORT DoBogusJ			;    Y: Not a digit
	shl	eax, 1
	mov	edx, eax			; EDX = EAX * 2
	shl	eax, 2				; EAX = EAX * 8
	add	eax, edx			; (EAX*8) + (EAX*2) = EAX*10
	add	eax, ebx			; Put digit in place
	inc	si				; Increment string pointer
	dec	cx
	jnz	SHORT ConvSize			; And continue evaluation
	mov	edx,eax
	shr	edx,16
.286
	cmp	byte ptr [si],0Dh
	jne	DoBogusJ
	mov	word ptr [SizeParm],ax
	mov	word ptr [SizeParm+2],dx
	jmp	short ArgsDone

DoDelete:
	sub	cx,6
	jbe	DoBogus
	lodsw
	cmp	ax,"f/"
	jne	DoBogus
	lodsb
	cmp	al,':'
	jne	DoBogus
	mov	di,offset DGROUP:Delname
	lodsw
	stosw
	cmp	ah,':'
	jne	DoBogus
	lodsb
	stosb
	cmp	al,'\'
	jne	DoBogus
CpyDelfl:
	rep	movsb
	cmp	byte ptr [si],0Dh
	jne	DoBogus
	inc	[DelFlg]
ArgsDone:
    ;
    ; All set call swapfile.
    ;
	mov	ax,SEG DGROUP
	mov	ds,ax
    assumes ds,DGROUP
	mov	di,word ptr [SizeParm]
	mov	si,word ptr [SizeParm+2]
	xor	dx,dx
	mov	dl,[DrvLet]
	xor	cx,cx
	mov	cl,[DelFlg]
	regptr	Rsz,si,di
	mov	bx,offset DGROUP:Delname
	regptr	DelFl,ds,bx
	xor	ax,ax
	mov	[fSetup],0

	cCall	SwapFile,<ax,ax,ax,1,dx,Rsz,cx,DelFl,ax,ax,ax>

Done:
	mov	ah,4Ch
	int	21h

;
; Something BOGUS, pretend like we're the WINSTUB.
;
DoBogus:
	mov	ax,SEG DGROUP
	mov	ds,ax
	mov	dx,offset DGROUP:BogusMes
	mov	ax,0900h
	int	21h
	mov	al,0FFh
	jmp	short Done

DOSSpartStart endp

sEnd	CODE

	end	DOSSpartStart
