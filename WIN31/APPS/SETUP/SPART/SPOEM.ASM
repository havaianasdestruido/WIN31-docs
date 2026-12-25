	TITLE	Assembler helper routines for spoem.c

PAGE	58,132


memC	EQU	1		; Compact model
?PLM	=	0		; C calling convention
?WIN	=	0		; Not windows

include cmacros.inc
include spoem.inc
include spart.inc
include genioctl.inc

;extern int	       ClearScreen();
;extern unsigned int   GetINT13Parms(unsigned int,INT13DrvParms *);
;extern unsigned int   GetPartition(unsigned int,unsigned char *);
;extern unsigned int   SetPartition(unsigned int,unsigned char *);
;extern unsigned int   GetIOCTLDrvParms(unsigned int,A_deviceParameters *))
;extern PartitionRec * ShufflePart(HFPartition	*);
;extern void	       SetINT13DriveArray(unsigned int,char *,unsigned char *,unsigned long *);


sBegin	DATA

Extrn	SecBuf:byte

INT13Drv	db	?
INT13Flag	db	0
INT13Cyln	dw	?
INT13Head	dw	?
INT13Sect	dw	?

OldINT13Ptr	dd	?


sEnd	DATA


sBegin	CODE

Extrn	DoINT25:Near

assumes CS, CODE
assumes DS, DATA

;**	ClearScreen - Clear the screen and home the cursor
;
;  ENTRY:
;	None
;  EXIT:
;	Screen cleared
;	Cursor homed
;  USES:
;	Standard 'C'
;
cProc ClearScreen, <PUBLIC>, <si,di>

cBegin
assumes DS, DATA
assumes ES, NOTHING
assumes SS, DATA
	mov	ah,15
	int	10h
	xor	ah,ah
	cmp	al,7
	jz	setmonomode
	mov	ax,0003H
setmonomode:
	int	10H
	xor	dx,dx
	xor	bx,bx
	mov	ax,0200H
	int	10H
cEnd

;**	SetINT13DriveArray - Get INT 13 fixed disk drives
;				and hidden sectors count for them
;
;  ENTRY:
;	TotHDisks = Total number of hard disks detected
;	DOSDrvArrayPtr -> Char array with non-zero values in "valid" drive spots.
;	INT13DrvArrayPtr -> Char array to initialize
;	INT13HidSecArrPtr -> dword array to initialize
;  EXIT:
;	None
;  USES:
;	Standard 'C'
;
;  This will put a Zero in DOSDrvArray for any drive which is not an INT 13
;	drive.
;  This will put a 0FFh in INT13DrvArray for any drive which is not an INT 13
;	drive, else it will contain the INT 13 DRIVE number.
;  This will put sector number INT13HidSecArr for any drive which is an INT 13
;	drive.
;

NoDrvj:
	jmp	NoDrv

ZapDrvj:
	jmp	ZapDrv

cProc SetINT13DriveArray, <PUBLIC>, <ds,si,di>

ParmW  TotHDisks
ParmD  DOSDrvArrayPtr
ParmD  INT13DrvArrayPtr
ParmD  INT13HidSecArrPtr

LocalW DrvCntDown
LocalV I13DParms,<(SIZE INT13DrvParms)>

cBegin
assumes DS, DATA
assumes ES, NOTHING
assumes SS, DATA
    ;
    ; Put in INT 13 hook.
    ;
	mov	[INT13Flag],0
	push	ds
	mov	ax,3513h
	int	21h
	mov	word ptr [OldINT13Ptr],bx
	mov	word ptr [OldINT13Ptr.2],es
	push	cs
	pop	ds
assumes DS, CODE
	mov	dx,codeOffset INT13Handler
	mov	ax,2513h
	int	21h
	pop	ds
assumes DS, DATA
	mov	ax,TotHDisks
	mov	DrvCntDown,ax
	les	di,INT13DrvArrayPtr
	mov	cx,26/2
	mov	ax,0FFFFh
	cld
	rep	stosw
	lds	si,DOSDrvArrayPtr
	les	di,INT13DrvArrayPtr
assumes DS, NOTHING
assumes ES, NOTHING
	mov	cx,26
DrvLp:
	cld
	lodsb
	or	al,al
	jz	NoDrvj
	cmp	DrvCntDown,0
	jz	ZapDrvj
	push	di
	push	si
	push	cx
	push	es
	push	ds
	mov	ax,si
	dec	ax
	sub	ax,OFF_DOSDrvArrayPtr	; AL = DOS drive # (A: = 0)
	mov	cx,1			; Read one sector
	xor	dx,dx			; Sector 0
	xor	di,di
	push	ss
	pop	ds
assumes DS, DATA
	mov	bx,dataOffset SecBuf	; Transfer address
	mov	[INT13Drv],0FFh
	mov	[INT13Flag],1
	call	DoINT25
	mov	[INT13Flag],0
	pop	ds
assumes DS, NOTHING
	pop	es
	pop	cx
	pop	si
	pop	di
	mov	al,[INT13Drv]
	xor	ah,ah
	mov	byte ptr es:[di],al
	inc	al
	jz	ZapDrv
	dec	al
	push	cx
	push	es
	push	di
	push	si
	lea	si,I13DParms
	regptr	I13ParmPtr,ss,si
	cCall	GetINT13Parms,<ax,I13ParmPtr>
	mov	ax,di
	sub	ax,OFF_INT13DrvArrayPtr
	shl	ax,1
	shl	ax,1
	les	di,INT13HidSecArrPtr
	add	di,ax
	mov	ax,ss:[si.MaxHead]
	inc	ax
	mov	cx,ss:[si.MaxSec]
	mul	cx			; AX = Sectors per cylinder
	mov	cx,[INT13Cyln]
	mul	cx			; DX:AX = Cylinder offset
	mov	word ptr es:[di],ax
	mov	word ptr es:[di.2],dx
	mov	ax,[INT13Head]
	mov	cx,ss:[si.MaxSec]
	mul	cx
	add	word ptr es:[di],ax
	adc	word ptr es:[di.2],dx
	mov	ax,[INT13Sect]
	dec	ax
	add	word ptr es:[di],ax
	adc	word ptr es:[di.2],0
	pop	si
	pop	di
	pop	es
	pop	cx
	jmp	short NoDrv

DrvLpj:
	jmp	DrvLp

ZapDrv:
	mov	byte ptr [si-1],0
NoDrv:
	inc	di
	loop	DrvLpj
    ;
    ; Take out INT 13 hook.
    ;
	lds	dx,[OldINT13Ptr]
	mov	ax,2513h
	int	21h
SetDrvADone:
cEnd

;** GetIOCTLDrvParms - Get generic IOCTL drive parameters
;
;  ENTRY:
;	DOS drive number (A = 0)
;	Pointer to genioctl parameters structure
;  EXIT:
;	AX == 0 if failed
;	AX != ) and parameter structure filled in
;  USES:
;	Standard 'C'
;
cProc GetIOCTLDrvParms, <PUBLIC>, <ds,si,di>

ParmW  DrvNum
ParmD  ParmPtr

cBegin
assumes DS, DATA
assumes ES, NOTHING
assumes SS, DATA
	les	di,ParmPtr
	xor	al,al
	mov	cx,SIZE A_deviceParameters
	cld
	rep	stosb
	lds	dx,ParmPtr
assumes DS, NOTHING
	mov	bx,dx
	mov	[bx.AD_SpecialFunctions],00000101b
	mov	ax,440Dh
	mov	bx,DrvNum
	inc	bl		; A = 1
	mov	cx,0860h
	int	21h
	mov	ax,0FFFFh	; DO NOT XOR!!!!
	jnc	GIODone
	inc	ax
GIODone:
cEnd


;**	GetINT13Parms - Get INT 13 fixed disk parameters
;
;  ENTRY:
;	INT 13 drive number
;	Pointer to drive parameters structure
;  EXIT:
;	AX = -1 if error
;	else AX = Number of consecutive acknowledging Fixed drives
;	    and INT13 drive parametrs filled in
;  USES:
;	Standard 'C'
;
cProc GetINT13Parms, <PUBLIC>, <ds,si,di>

ParmW  DrvNum
ParmD  ParmPtr

cBegin
assumes DS, DATA
assumes ES, NOTHING
assumes SS, DATA
	mov	dx,DrvNum
	lds	si,ParmPtr
assumes DS, NOTHING
	mov	ah,8
	int	13h
	jc	BadDrv
	xor	ax,ax
	mov	al,dh
	mov	[si.MaxHead],ax
	mov	al,cl
	and	al,00111111B
	mov	[si.MaxSec],ax
	mov	ah,cl
	mov	cl,6
	shr	ah,cl
	mov	al,ch
	mov	[si.MaxCyln],ax
	mov	al,dl
	xor	ah,ah
	jmp	short GoodDrv

BadDrv:
	mov	ax,-1
GoodDrv:
cEnd


;**	GetPartition - Read in Partition table
;
;  ENTRY:
;	INT13 Drive number
;	Pointer to buffer than can hold the partition
;  EXIT:
;	AX = 0 if error
;  USES:
;	Standard 'C'
;
cProc GetPartition, <PUBLIC>, <ds,si,di>

ParmW  DrvNum
ParmD  BufPointer

cBegin
assumes DS, DATA
assumes ES, NOTHING
assumes SS, DATA
	mov	dx,DrvNum
	xor	dh,dh
	mov	ax,0201H
	mov	cx,1
	lds	bx,BufPointer
assumes DS, NOTHING
	push	ds
	pop	es
	int	13H
	mov	ax,1
	jnc	GoodDrv3
BadDrv3:
	xor	ax,ax
GoodDrv3:
cEnd

;**	SetPartition - Write out Partition table
;
;  ENTRY:
;	INT13 Drive number
;	Pointer to buffer than holds the partition
;  EXIT:
;	AX = 0 if error
;  USES:
;	Standard 'C'
;
cProc SetPartition, <PUBLIC>, <ds,si,di>

ParmW  DrvNum
ParmD  BufPointer

cBegin
assumes DS, DATA
assumes ES, NOTHING
assumes SS, DATA
	mov	dx,DrvNum
	xor	dh,dh
	mov	ax,0301H
	mov	cx,1
	lds	bx,BufPointer
assumes DS, NOTHING
	push	ds
	pop	es
	int	13H
	mov	ax,1
	jnc	GoodDrv4
BadDrv4:
	xor	ax,ax
GoodDrv4:
cEnd

ShuffleTable	label	word
	dw	codeOffset BadDrv5		; 0000
	dw	codeOffset Shuffle432Ret4	; 0001
	dw	codeOffset Shuffle43Ret4	; 0010
	dw	codeOffset Shuffle43Ret4	; 0011
	dw	codeOffset Shuffle4Ret4 	; 0100
	dw	codeOffset Shuffle4Ret4 	; 0101
	dw	codeOffset Shuffle4Ret4 	; 0110
	dw	codeOffset Shuffle4Ret4 	; 0111
	dw	codeOffset RetP4		; 1000
	dw	codeOffset RetP4		; 1001
	dw	codeOffset RetP4		; 1010
	dw	codeOffset RetP4		; 1011
	dw	codeOffset RetP3		; 1100
	dw	codeOffset RetP3		; 1101
	dw	codeOffset RetP2		; 1110
	dw	codeOffset RetP4		; 1111

;**	ShufflePart - Create/find a free partition record
;
;  ENTRY:
;	Pointer to HFPartition structure
;  EXIT:
;	AX = -1 if error
;	Else AX points to found free PartitionRec in the HFPartition
;  USES:
;	Standard 'C'
;
cProc ShufflePart, <PUBLIC>, <ds,si,di>

ParmD  PartPtr

cBegin
assumes DS, DATA
assumes ES, NOTHING
assumes SS, DATA
	cld
	lds	si,PartPtr
assumes DS, NOTHING
	push	ds
	pop	es
	xor	bx,bx
	xor	ax,ax
	lea	di,[si.Partition1]
	mov	cx,SIZE PartitionRec
Loop1:
	cmp	byte ptr [di],al
	jnz	Look2
	inc	di
	loop	Loop1
	or	bl,01H
Look2:
	lea	di,[si.Partition2]
	mov	cx,SIZE PartitionRec
Loop2:
	cmp	byte ptr [di],al
	jnz	Look3
	inc	di
	loop	Loop2
	or	bl,02H
Look3:
	lea	di,[si.Partition3]
	mov	cx,SIZE PartitionRec
Loop3:
	cmp	byte ptr [di],al
	jnz	Look4
	inc	di
	loop	Loop3
	or	bl,04H
Look4:
	lea	di,[si.Partition4]
	mov	cx,SIZE PartitionRec
Loop4:
	cmp	byte ptr [di],al
	jnz	LookDn
	inc	di
	loop	Loop4
	or	bl,08H
LookDn:
	shl	bx,1
	jmp	cs:[bx.ShuffleTable]


Shuffle43Ret4:
	lea	di,[si.Partition2]
	lea	si,[si.Partition3]
	mov	cx,(SIZE PartitionRec)*2
	jmp	short ZP4

Shuffle432Ret4:
	lea	di,[si.Partition1]
	lea	si,[si.Partition2]
	mov	cx,(SIZE PartitionRec)*3
	jmp	short ZP4


Shuffle4Ret4:
	lea	di,[si.Partition3]
	lea	si,[si.Partition4]
	mov	cx,SIZE PartitionRec
ZP4:
	rep	movsb
	lds	si,PartPtr
	lea	di,[si.Partition4]
	mov	cx,SIZE PartitionRec
	xor	ax,ax
	rep	stosb
RetP4:
	lea	ax,[si.Partition4]
	jmp	short GoodDrv5

RetP2:
	lea	ax,[si.Partition2]
	jmp	short GoodDrv5

RetP3:
	lea	ax,[si.Partition3]
	jmp	short GoodDrv5

BadDrv5:
	mov	ax,-1
GoodDrv5:
cEnd


INT13Handler proc far
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	push	ax
	push	ax
	push	ds
	push	bp
	push	ax
	mov	bp,sp

EntryAX  equ	word ptr [bp]
EntryBP  equ	word ptr [bp+2]
EntryDS  equ	word ptr [bp+4]
FARRETIP equ	word ptr [bp+6]
FARRETCS equ	word ptr [bp+8]

	mov	ax,SEG DGROUP
	mov	ds,ax
    assumes ds,DATA
	mov	ax,EntryAX
	cmp	ah,2
	jnz	ChainIt
	cmp	[INT13Flag],0
	jz	ChainIt
	cmp	[INT13Drv],0FFh
	jz	short Setit
	cmp	dl,[INT13Drv]
	jz	short ChainIt
	int	1
	mov	[INT13Drv],0FFh
	jmp	short ChainIt

Setit:
	mov	[INT13Drv],dl
	mov	byte ptr [INT13Head],dh
	mov	byte ptr [INT13Head.1],0
	mov	byte ptr [INT13Sect],cl
	and	[INT13Sect],003Fh
	mov	ax,cx
	xchg	ah,al
	shr	ah,1
	shr	ah,1
	shr	ah,1
	shr	ah,1
	shr	ah,1
	shr	ah,1
	mov	[INT13Cyln],ax
ChainIt:
	mov	ax,word ptr [OldINT13Ptr]
	mov	FARRETIP,ax
	mov	ax,word ptr [OldINT13Ptr.2]
	mov	FARRETCS,ax
	pop	ax
	pop	bp
	pop	ds
	ret

INT13Handler	endp


sEnd	CODE

	end
