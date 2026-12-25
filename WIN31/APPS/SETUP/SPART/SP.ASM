	TITLE	Assembler helper routines for spart.c

PAGE	58,132


memC	EQU	1		; Compact model
?PLM	=	0		; C calling convention
?WIN	=	0		; Not windows

include cmacros.inc
include spart.inc
include dpb.inc
include dirent.inc

;extern char		 IsPartDrv(int);
;extern int		 GetDrvParms(int,DParms *);
;extern unsigned long	 ReadFAT(int,unsigned char huge *,DParms *);
;extern int		 WriteFAT(int,unsigned char huge *,DParms *);
;extern int		 FixPartFile(unsigned int,char *,DParms *,unsigned int,unsigned long);
;extern unsigned int	 CheckDOS(void);
;extern unsigned int	 GetDOSSector(unsigned int,unsigned long,unsigned int,unsigned char *);
;extern char far *	 AllocFatBuffer(void);
;extern unsigned long	 SetMaxMMGRBytes(void);

DIRBUFSZ	equ	1024 * 8

sBegin	DATA

Extrn	__osmajor:byte
Extrn	__osversion:word

	public	SecBuf,DOS4_INT2526Buf

EntPerSec	dw	?
SecBuf		db	DIRBUFSZ dup (?)

DOS4_INT2526Buf ABS_32RW <>

sEnd	DATA

sBegin	CODE

assumes CS, CODE

cProc int1, <PUBLIC>

cBegin
	int	1
cEnd


;**	CheckW386 - See if under WIN386
;
;  ENTRY:
;	None
;  EXIT:
;	AX = 0 if not under WIN386
;	AX = 1 if under WIN386
;  USES:
;	Standard 'C'
;
cProc CheckW386, <PUBLIC>, <si,di>

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,1600h
	int	2fh
	or	al,al
	jnz	Win386Err
	xor	ax,ax
	jmp	short OkDOS
Win386Err:
	mov	ax,1
OkDOS:
cEnd


; constants used by _get_ext

CMOS_PORT	equ	70H
CMOS_DATA	equ	71H
CMOS_REG_D2	equ	1AH
CMOS_EXT_STF	equ	1718H



;***************************************************************************
; Get extended memory amount.
;---------------------------------------------------------------------------

cProc  get_ext, <NEAR, PUBLIC>
cBegin

       MOV        AX, CMOS_EXT_STF
       CALL       CMOS_READ
       XCHG       AL, AH
       CALL       CMOS_READ
  
cEnd   get_ext



;***************************************************************************
; very similar to IBM AT Technical Reference BIOS listing
; determine total extended memory by looking at the CMOS RAM.
;---------------------------------------------------------------------------

CMOS_POPF       PROC NEAR
       IRET
CMOS_POPF       ENDP

CMOS_READ       PROC NEAR
       PUSHF
       ROL      AL, 1
       STC
       RCR      AL, 1
       CLI
       OUT      CMOS_PORT, AL
       NOP

       IN       AL, CMOS_DATA
       PUSH     AX
       MOV      AL, CMOS_REG_D2
       RCR      AL, 1
       OUT      CMOS_PORT, AL
       POP      AX
       PUSH     CS
       CALL     CMOS_POPF
       RET

CMOS_READ       ENDP




;** SetMaxMMGRBytes - Set Max size of partition file needed by WIN386 MMGR
;
;  ENTRY:
;	NONE
;  EXIT:
;	DX:AX = #bytes required for MMGR in partition file
;	      = 0 if no memory
;	      = 1 if the XMS driver is not found
;	      = 2 if the XMS driver version is bad
;  USES:
;	Standard 'C'
;
cProc SetMaxMMGRBytes, <PUBLIC>, <si,di>

	localD	XMSCallAddr

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ax,4300h
	int	2Fh
	cmp	al,80h
	mov	ax,1		; No XMS error
	jne	SetMMGRBad
	mov	ax,4310h
	int	2Fh
	mov	OFF_XMSCallAddr,bx
	mov	SEG_XMSCallAddr,es
	mov	ax,0000h
	call	XMSCallAddr
	cmp	ax,0200h
	mov	ax,2		; Bad XMS
	jb	SetMMGRBad
	mov	ax,0800h
	xor	bx,bx
	call	XMSCallAddr
	cmp	bl,80h		; func not implemented?
	mov	ax,2		
	je	SetMMGRBad
	mov	ax,dx
	sub	ax,WIN386VMMSIZE
	jc	SetNoMem
	xor	dx,dx
.erre INIT_OVER_COMMIT EQ 4
	mov	cx,12		; SHL by 10 to mult by 1024, Plus 2 for
				;   INIT_OVER_COMMIT
ShftLp:
	shl	ax,1
	rcl	dx,1
	loop	ShftLp
    ;
    ; Round up to next mult of 4Meg which = 400000h
    ;
	add	ax,0FFFFh
	adc	dx,003Fh
	xor	ax,ax
	and	dx,0FFC0h
	jmp	short SetMMGRDone

SetNoMem:
	xor	ax,ax
SetMMGRBad:
	xor	dx,dx
SetMMGRDone:
cEnd

;**	IsPartDrv - See if the indicated drive is suitable for partition
;			consideration
;
;  ENTRY:
;	Number of drive (A=0)
;  EXIT:
;	AX = 1 if drive is worthy of consideration
;	else AX = 0
;  USES:
;	Standard 'C'
;
cProc IsPartDrv, <PUBLIC>, <si,di>

ParmW DrvNum

LocalW CurDrv

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	ah,19H
	int	21H
	mov	CurDrv,ax
    ;
    ; Check if drive is valid
    ;
	mov	dx,DrvNum
	mov	ah,0EH
	int	21H
	mov	ah,19H
	int	21H
	xor	ah,ah
	cmp	ax,DrvNum
	jnz	BadDrv		; Drive is not even valid
    ;
    ; Check if drive is Network
    ;
	mov	ax,4409H
	mov	bx,DrvNum
	inc	bl		; A=1 for this call
	int	21H
	jc	CheckRem
	test	dx,1000H
	jnz	BadDrv		; Drive is Network
    ;
    ; Check if drive is non-removeable
    ;
CheckRem:
	mov	ax,4408H
	mov	bx,DrvNum
	inc	bl		; A=1 for this call
	int	21H
	jc	BadDrv
	cmp	ax,1
	jz	Done		; Drive is OK
BadDrv:
	xor	ax,ax
Done:
	push	ax
	mov	dx,CurDrv
	mov	ah,0EH
	int	21H
	pop	ax
cEnd

;**	GetDrvParms - Get Disk Free Space parameters
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to DParms structure
;  EXIT:
;	AX = -1 if can't get it
;  USES:
;	Standard 'C'
;
cProc GetDrvParms, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD DParmPt

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, DATA
	mov	dx,DrvNum
	inc	dl		; A = 1
	mov	ax,3600H
	int	21H
	lds	si,DParmPt
    assumes DS, NOTHING
	mov	[si.FreeClus],bx
	mov	[si.TotalClus],dx
	mov	[si.BytesPerSect],cx
	mov	[si.SectPerClus],ax

if 0
	; now do this at init time

	;
	; NOTE: this check should not really be here.  it should be
	; in the low level OEM code.  BUT, since this easy to do here
	; we will do this test here.
	;
	; Q: is this some hosebag disk parititioning driver? that will
	; cause us to destroy the FAT?

	cmp	cx, 512d
	jne	BadDrvX		; yes, don't touch this drive
endif

	push	ax
	mul	cx		; AX is bytes per cluster
	mul	bx		; DX:AX is free bytes
	mov	word ptr [si.FreeBytes],ax
	mov	word ptr [si.FreeBytes.2],dx

	mov	dx,DrvNum
	inc	dl		; A = 1
	mov	ax,3200H
	push	ds
	int	21H
	push	ds
	pop	es
	pop	ds
	cmp	al,-1
	jz	BadDrvX
	cmp	byte ptr [__osmajor],4
	jae	Dos4DPB
Dos3DPB:
	mov	ax,es:[bx.dpb3_root_entries]
	mov	[si.RootDirSize],ax
	mov	ax,es:[bx.dpb3_dir_sector]
	mov	word ptr [si.RootDirSect],ax
	mov	word ptr [si.RootDirSect.2],0
	mov	al,es:[bx.dpb3_FAT_size]
	xor	ah,ah
	mov	[si.SectPerFat],ax
	jmp	short GoodDrv

Dos4DPB:
	mov	ax,es:[bx.dpb4_root_entries]
	mov	[si.RootDirSize],ax
	mov	ax,es:[bx.dpb4_dir_sector]
	mov	word ptr [si.RootDirSect],ax
	mov	word ptr [si.RootDirSect.2],0
	mov	ax,es:[bx.dpb4_FAT_size]
	mov	[si.SectPerFat],ax
	jmp	short GoodDrv

BadDrvX:
	pop	ax
	mov	ax,-1
	push	ax
GoodDrv:
	pop	ax
cEnd

;** ReadFAT - Read in FAT
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to buffer for FAT
;	Pointer to drive params
;  EXIT:
;	DX:AX = 0 if can't read FAT
;	Else
;	   Buffer contains FAT and DPB is reset for free count and next free
;	   DX:AX = First sector of first cluster
;  USES:
;	Standard 'C'
;
cProc ReadFAT, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD FATBuf
ParmD DParmPt

LocalW FATRdLimit
LocalW FATRdSecond

cBegin
    assumes DS, NOTHING
    assumes ES, NOTHING
    assumes SS, DATA
	mov	FATRdSecond,0
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	mov	dx,DrvNum
	inc	dl		; A = 1
	mov	ax,3200H
	push	ds
	int	21H
	push	ds
	pop	es
	pop	ds
	cmp	al,-1
	jz	BadDrv2jk
	cmp	byte ptr [__osmajor],4
	jb	Dos3DPB2
	jmp	Dos4DPB2

BadDrv2jk:
	jmp	BadDrv2

Dos3DPB2:
	mov	dx,1
	xor	ax,ax
	mov	cx,es:[bx.dpb3_sector_size]
	div	cx		; AX = Number of sectors in 64K
	mov	FATRdLimit,ax
	xor	cx,cx
	mov	cl,es:[bx.dpb3_FAT_size]
	mov	dx,es:[bx.dpb3_first_FAT]
	xor	di,di
	mov	es:[bx.dpb3_free_cnt],-1
	mov	es:[bx.dpb3_next_free],0
	cmp	cx,FATRdLimit
	jbe	short FatRdOK1
	sub	cx,FATRdLimit
	mov	FATRdSecond,cx
	mov	cx,FATRdLimit
FatRdOK1:
	push	bx
	push	es
	push	ds
	mov	ax,DrvNum
	lds	bx,FATBuf
	call	DoINT25
	pop	ds
	pop	es
	pop	bx
	jc	BadDrv2j
	cmp	FATRdSecond,0
	jz	NoSecond1
	push	bx
	push	es
	push	ds
	mov	ax,es:[bx.dpb3_sector_size]
	mov	cx,FATRdLimit
	mul	cx
	mov	si,SEG_FATBuf
	xor	di,di
	mov	cx,4
ShfLp2:
	shl	si,1
	rcl	di,1
	loop	ShfLp2
	add	si,OFF_FATBuf
	adc	di,0
	add	si,ax
	adc	di,dx
	mov	dx,si
	and	dx,000Fh
	mov	cx,4
ShfLp3:
	shr	di,1
	rcr	si,1
	loop	ShfLp3
	mov	di,dx		; SI:DI -> Buffer
	mov	cx,FATRdSecond
	mov	dx,es:[bx.dpb3_first_FAT]
	mov	ds,si		;; bug fix.  don't trash these guys
	mov	bx,di
	xor	di,di
	add	dx,FATRdLimit
	adc	di,0
	mov	ax,DrvNum
	call	DoINT25
	pop	ds
	pop	es
	pop	bx
	jc	BadDrv2j
NoSecond1:
	mov	ax,es:[bx.dpb3_first_sector]
	jmp	Dnx

BadDrv2j:
	jmp	BadDrv2

Dos4DPB2:
	mov	dx,1
	xor	ax,ax
	mov	cx,es:[bx.dpb4_sector_size]
	div	cx		; AX = Number of sectors in 64K
	mov	FATRdLimit,ax
	mov	cx,es:[bx.dpb4_FAT_size]
	mov	dx,es:[bx.dpb4_first_FAT]
	xor	di,di
	mov	es:[bx.dpb4_free_cnt],-1
	mov	es:[bx.dpb4_next_free],0
	cmp	cx,FATRdLimit
	jbe	short FatRdOK2
	sub	cx,FATRdLimit
	mov	FATRdSecond,cx
	mov	cx,FATRdLimit
FatRdOK2:
	mov	ax,DrvNum
	push	bx
	push	es
	push	ds
	lds	bx,FATBuf
	call	DoINT25
	pop	ds
	pop	es
	pop	bx
	jc	BadDrv2
	cmp	FATRdSecond,0
	jz	NoSecond2
	push	bx
	push	es
	push	ds
	mov	ax,es:[bx.dpb4_sector_size]
	mov	cx,FATRdLimit
	mul	cx
	mov	si,SEG_FATBuf
	xor	di,di
	mov	cx,4
ShfLp4:
	shl	si,1
	rcl	di,1
	loop	ShfLp4
	add	si,OFF_FATBuf
	adc	di,0
	add	si,ax
	adc	di,dx
	mov	dx,si
	and	dx,000Fh
	mov	cx,4
ShfLp5:
	shr	di,1
	rcr	si,1
	loop	ShfLp5
	mov	di,dx		; SI:DI -> Buffer
	mov	cx,FATRdSecond
	mov	dx,es:[bx.dpb4_first_FAT]
	mov	ds,si
	mov	bx,di
	xor	di,di
	add	dx,FATRdLimit
	adc	di,0
	mov	ax,DrvNum
	call	DoINT25
	pop	ds
	pop	es
	pop	bx
	jc	BadDrv2
NoSecond2:
	mov	ax,es:[bx.dpb4_first_sector]
	jmp	short Dnx

BadDrv2:
	xor	ax,ax
Dnx:
	push	ax
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	pop	ax
	or	ax,ax
	jz	Dnx2
	cmp	byte ptr [__osmajor],4
	jae	Dos4DPB5
Dos3DPB5:
	mov	dx,es:[bx.dpb3_max_cluster]
	jmp	short Dnx2

Dos4DPB5:
	mov	dx,es:[bx.dpb4_max_cluster]
Dnx2:
	CMP	dx,4096-10
	jae	dnx3		; 16 bit fat
	push	ax
	lds	si,FATBuf
	call	Conv12to16
	pop	ax
Dnx3:
	xor	dx,dx
cEnd

;** WriteFAT - Write out FAT
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to buffer for FAT
;  EXIT:
;	AX = 0 if can't write FAT
;	Else
;	   FAT written out
;  USES:
;	Standard 'C'
;
cProc WriteFAT, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD FATBuf
ParmD DParmsPt

LocalW FATWrLimit
LocalW FATWrSecond

cBegin
    assumes DS, NOTHING
    assumes ES, NOTHING
    assumes SS, DATA
	mov	dx,DrvNum
	inc	dl		; A = 1
	mov	ax,3200H
	push	ds
	int	21H
	push	ds
	pop	es
	pop	ds
	cmp	al,-1
	jz	BadDrv3J
	cmp	byte ptr [__osmajor],4
	jae	Dos4DPB6
Dos3DPB6:
	mov	dx,es:[bx.dpb3_max_cluster]
	jmp	short CheckConv

BadDrv3J:
	jmp	BadDrv3

Dos4DPB6:
	mov	dx,es:[bx.dpb4_max_cluster]
CheckConv:
	CMP	dx,4096-10
	jae	Not12bitFat
	push	ds
	lds	si,FATBuf
	call	Conv16to12
	pop	ds
Not12bitFat:
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	cmp	byte ptr [__osmajor],4
	jae	Dos4DPB3
Dos3DPB3:
	mov	dx,1
	xor	ax,ax
	mov	cx,es:[bx.dpb3_sector_size]
	div	cx		; AX = Number of sectors in 64K
	mov	FATWrLimit,ax
	mov	es:[bx.dpb3_free_cnt],-1	 ; Blast free info
	mov	es:[bx.dpb3_next_free],0
	mov	dx,es:[bx.dpb3_first_FAT]
	xor	cx,cx
	mov	cl,es:[bx.dpb3_FAT_count]
	mov	di,cx
	mov	cl,es:[bx.dpb3_FAT_size]
	jmp	short FATLP

Dos4DPB3:
	mov	dx,1
	xor	ax,ax
	mov	cx,es:[bx.dpb4_sector_size]
	div	cx		; AX = Number of sectors in 64K
	mov	FATWrLimit,ax
	mov	es:[bx.dpb4_free_cnt],-1	 ; Blast free info
	mov	es:[bx.dpb4_next_free],0
	mov	dx,es:[bx.dpb4_first_FAT]
	xor	cx,cx
	mov	cl,es:[bx.dpb4_FAT_count]
	mov	di,cx
	mov	cx,es:[bx.dpb4_FAT_size]
FATLP:
	mov	FATWrSecond,0
	cmp	cx,FATWrLimit
	jbe	short FatWrOK
	sub	cx,FATWrLimit
	mov	FATWrSecond,cx
	mov	cx,FATWrLimit
FatWrOK:
	mov	ax,DrvNum
	push	di
	push	bx
	push	es
	push	ds
	push	dx
	lds	bx,FATBuf
	xor	di,di
	call	DoINT26
	pop	dx
	pop	ds
	pop	es
	pop	bx
	pop	di
	jc	BadDrv3j2
	cmp	FATWrSecond,0
	jz	NoSecondWr
	push	di
	push	bx
	push	es
	push	ds
	push	dx
	cmp	byte ptr [__osmajor],4
	jae	Dos4DPB7
	mov	ax,es:[bx.dpb3_sector_size]
	jmp	short Dos3DPB7

BadDrv3j2:
	jmp	short BadDrv3

Dos4DPB7:
	mov	ax,es:[bx.dpb4_sector_size]
Dos3DPB7:
	mov	cx,FATWrLimit
	mul	cx
	mov	si,SEG_FATBuf
	xor	di,di
	mov	cx,4
ShfLp6:
	shl	si,1
	rcl	di,1
	loop	ShfLp6
	add	si,OFF_FATBuf
	adc	di,0
	add	si,ax
	adc	di,dx
	mov	dx,si
	and	dx,000Fh
	mov	cx,4
ShfLp7:
	shr	di,1
	rcr	si,1
	loop	ShfLp7
    ; SI:DX -> Buffer
	mov	ds,si
	mov	bx,dx
	mov	cx,FATWrSecond
	pop	dx
	push	dx
	xor	di,di
	add	dx,FATWrLimit
	adc	di,0
	mov	ax,DrvNum
	call	DoINT26
	pop	dx
	pop	ds
	pop	es
	pop	bx
	pop	di
	jc	BadDrv3
NoSecondWr:
	cmp	byte ptr [__osmajor],4
	jae	Dos4DPB4
Dos3DPB4:
	xor	cx,cx
	mov	cl,es:[bx.dpb3_FAT_size]
	jmp	short SzAdj

Dos4DPB4:
	mov	cx,es:[bx.dpb4_FAT_size]
SzAdj:
	add	dx,cx
	dec	di
	jnz	FATLPJ
	mov	ax,1
	jmp	short Dnx4

FATLPJ:
	jmp	FATLP

BadDrv3:
	xor	ax,ax
Dnx4:
	push	ax
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	pop	ax
cEnd

;** Conv12to16/Conv16to12 - Convert fats
;
;  ENTRY:
;	DX = dpb?_Max_Cluster
;	DS:SI -> Fat buffer SI MUST = 0!!!!!!!!!!!!!
;  EXIT:
;	None
;  USES:
;	All but DS,ES,BX,SS,BP
;
	public	Conv12to16,Conv16to12
Conv12to16 proc    near
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	or	si,si
Stall1: jnz	Stall1
	push	es
	push	bx
	inc	dx		; DX = # of entries in FAT
	push	ds
	pop	es
	push	ds
	pop	es
	mov	di,si		; ds:si,es:di -> FAT
	mov	cx,dx

	shl	dx,1
	sub	dx,2
	add	di,dx		; es:di -> last entry (16 bit)

	mov	dx,cx
	dec	dx		; DX is cluster number of last (current) cluster
	mov	ax,dx
	shr	ax,1
	add	ax,dx
	add	si,ax		; ds:si -> last entry (12 bit)

	mov	dx,cx
	dec	dx		; DX is cluster number of last (current) cluster
	cld			; go forward
ConvLp1:
	lodsw
	test	dx,1
	jz	Lowbits
	shr	ax,1
	shr	ax,1
	shr	ax,1
	shr	ax,1
Lowbits:
	and	ax,00FFFh
	cmp	ax,00FF7h
	jb	noext
	or	ax,0F000h
noext:
	stosw
	sub	di,4		; Next 16 bit cluster
	dec	dx		; next cluster
	mov	si,dx
	shr	si,1
	add	si,dx		; Next 12 bit cluster
	loop	ConvLp1
	pop	bx
	pop	es
	ret

Conv12to16 endp

Conv16to12 proc    near
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	or	si,si
Stall2: jnz	Stall2
	push	es
	push	bx
	inc	dx		; DX = # of entries in FAT
	push	ds
	pop	es
	mov	di,si		; ds:si,es:di -> FAT
	mov	cx,dx
	cld
	xor	dx,dx		; Start at cluster 0
ConvLp2:
	lodsw
	and	ax,00FFFh
	test	dx,1
	jz	EvenClus
	shl	ax,1
	shl	ax,1
	shl	ax,1
	shl	ax,1
	and	word ptr [di],0000Fh
	or	word ptr [di],ax
	jmp	short NextClus

EvenClus:
	and	word ptr [di],0F000h
	or	word ptr [di],ax
NextClus:
	inc	dx
	mov	di,dx
	shr	di,1
	add	di,dx		; Next 12 bit cluster
	loop	ConvLp2
	pop	bx
	pop	es
	ret

Conv16to12 endp

;** FixPartFile - Fix up directory entry for partition file
;
;  ENTRY:
;	Number of drive (A=0)
;	Pointer to 11 char name to look for
;	Pointer to DParms structure
;	First Cluster number to stuff in directory entry
;	File size to stuff in directory entry
;  EXIT:
;	AX = 0 if error
;	Else
;	   File fixed
;  USES:
;	Standard 'C'
;
cProc FixPartFile, <PUBLIC>, <ds,si,di>

ParmW DrvNum
ParmD FnamePt
ParmD DParmPt
ParmW FirstClus
ParmD FileSz

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, DATA
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	lds	bx,DParmPt
    assumes DS, NOTHING
	mov	ax,[bx.BytesPerSect]
	xor	dx,dx
	xor	di,di
	cmp	ax,DIRBUFSZ
	jbe	SzOk
	jmp	BadDir
SzOk:
	mov	cx,SIZE dir_entry
	div	cx
	mov	[EntPerSec],ax
	mov	dx,word ptr [bx.RootDirSect]
	mov	di,word ptr [bx.RootDirSect.2]
	mov	cx,[bx.RootDirSize]
	mov	bx,dataOffset SecBuf
	push	ss
	pop	ds
    assumes DS, DATA
NextRSec:
	push	cx
	push	bx
	push	dx
	push	di
	push	es
	mov	ax,DrvNum
	mov	cx,1
	call	DoINT25
	pop	es
	pop	di
	pop	dx
	pop	bx
	pop	cx
	jc	BadDir
	mov	ax,[EntPerSec]
	cmp	cx,ax
	jae	OK
	mov	ax,cx
OK:
	push	cx
	push	di
	mov	cx,ax
	mov	si,bx
	les	di,FnamePt
LookLoop:
	push	cx
	push	di
	push	si
	mov	cx,11
	repe	cmpsb
	pop	si
	pop	di
	pop	cx
	jz	Gotent
	add	si,SIZE dir_entry
	loop	LookLoop
	pop	di
	pop	cx
	add	dx,1
	adc	di,0
	sub	cx,[EntPerSec]
	jae	NextRSec
	jmp	short BadDir

Gotent:
	pop	di		; DI:DX is sector number
	pop	cx
	mov	ax,FirstClus
	mov	[si.dir_first],ax
	mov	ax,OFF_FileSz
	mov	[si.dir_size_l],ax
	mov	ax,SEG_FileSz
	mov	[si.dir_size_h],ax
	mov	[si.dir_attr],attr_hidden + attr_system
	mov	ax,DrvNum
	mov	cx,1
	push	es
	call	DoINT26
	pop	es
	inc	ax		; Doesn't effect carry, makes AX non zero
	jnc	OkDir
BadDir:
	xor	ax,ax
OkDir:
	push	ax
	mov	ah,0DH		; Flush, invalidate DOS buffers
	int	21H
	pop	ax
cEnd


;**	GetDOSSector - Read in a DOS sector from disk
;
;  ENTRY:
;	DOS Drive number (0 = A)
;	Sector number of first sector to read
;	Number of sectors to read
;	Pointer to buffer than can hold that many sectors
;  EXIT:
;	AX = 0 if error
;	AX = Number of sectors read
;  USES:
;	Standard 'C'
;
cProc GetDOSSector, <PUBLIC>, <ds,si,di>

ParmW  DrvNum
ParmD  StartSector
ParmW  NumSectors
ParmD  BufPointer

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, DATA
	mov	ax,DrvNum
	mov	cx,NumSectors
	jcxz	Baddrv2G
	mov	dx,OFF_StartSector
	mov	di,SEG_StartSector
	lds	bx,BufPointer
    assumes DS, NOTHING
	call	DoINT25
	jc	BadDrv2G
	mov	ax,NumSectors
	jmp	short GoodDrv2

BadDrv2G:
	xor	ax,ax
GoodDrv2:
cEnd

	public	DoINT25,DoINT26
; **
;
;  DoINT25 -- Perform an abs disk read
;
;  ENTRY:
;	AL = Drive Number (A=0)
;	CX is sector count
;	DI:DX is start sector #
;	DS:BX is transfer address
;	SS = DATA
;  EXIT:
;	Carry Set
;	    AX = INT 25 Error code
;	Carry Clear
;	    OK
;
;  USES:
;	All but DS,ES,BP
;
DoINT25 proc	near

    assumes ds,nothing
    assumes es,nothing
    assumes ss,data

	push	bp
	push	ds
	push	es
	cmp	byte ptr [__osmajor],4
	jae	DOS4Read1
	cmp	[__osversion],1E03h	; Below 3.30
	jbe	Do251			; Yes, not rando bigfoot
	push	ax			; Save stuff
	push	dx
	push	di
	push	cx
	push	bx
	int	25h
	pop	dx			; Flags
	jnc	NotRandoBigFoot
	cmp	ax,0207h		; Rando MS-DOS BIGFOOT error?
	jz	MSDOSBF 		; Yes, do like DOS 4.X
	cmp	ax,0408h		; Rando COMPAQ BIGFOOT error?
	jnz	Bad25P			; No ????????
	pop	bx
	pop	cx
	pop	di
	pop	dx
	pop	ax
	or	al,80h			; Set high bit of drive for randoBigFoot
	jmp	short Do251

Bad25P:
	add	sp,5*2
	stc
	jmp	short Do251OK

NotRandoBigFoot:
	add	sp,5*2
	clc
	jmp	short Do251OK

MSDOSBF:
	pop	bx
	pop	cx
	pop	di
	pop	dx
	pop	ax
DOS4Read1:
	push	bx
	mov	bx,dataOffset DOS4_INT2526Buf
	pop	word ptr ss:[bx.Big32BufPtr]
	mov	word ptr ss:[bx.Big32BufPtr.2],ds
	push	ss
	pop	ds
	mov	[bx.Big32Count],cx
	mov	cx,0FFFFh
	mov	word ptr [bx.Big32Sector],dx
	mov	word ptr [bx.Big32Sector.2],di
Do251:
	int	25h
	pop	dx			; Flags
Do251OK:
	pop	es
	pop	ds
	pop	bp
	ret

DoINT25 endp

; **
;
;  DoINT26 -- Perform an abs disk write
;
;  ENTRY:
;	AL = Drive Number (A=0)
;	CX is sector count
;	DI:DX is start sector #
;	DS:BX is transfer address
;	SS = DATA
;  EXIT:
;	Carry Set
;	    AX = INT 26 Error code
;	Carry Clear
;	    OK
;
;  USES:
;	All but DS,ES,BP
;
DoINT26 proc	near

    assumes ds,nothing
    assumes es,nothing
    assumes ss,data

	push	bp
	push	ds
	push	es
	cmp	byte ptr [__osmajor],4
	jae	DOS4Write1
	cmp	[__osversion],1E03h	; Below 3.30
	jbe	Do261			; Yes, not rando bigfoot
	push	ax			; Save stuff
	push	dx
	push	di
	push	cx
	push	bx
	int	26h
	pop	dx			; Flags
	jnc	NotRandoBigFoot2
	cmp	ax,0207h		; Rando MS-DOS BIGFOOT error?
	jz	MSDOSBF2		; Yes, do like DOS 4.X
	cmp	ax,0408h		; Rando COMPAQ BIGFOOT error?
	jnz	Bad26P			; No ????????
	pop	bx
	pop	cx
	pop	di
	pop	dx
	pop	ax
	or	al,80h			; Set high bit of drive for randoBigFoot
	jmp	short Do261

Bad26P:
	add	sp,5*2
	stc
	jmp	short Do261OK

NotRandoBigFoot2:
	add	sp,5*2
	clc
	jmp	short Do261OK

MSDOSBF2:
	pop	bx
	pop	cx
	pop	di
	pop	dx
	pop	ax
DOS4Write1:
	push	bx
	mov	bx,dataOffset DOS4_INT2526Buf
	pop	word ptr ss:[bx.Big32BufPtr]
	mov	word ptr ss:[bx.Big32BufPtr.2],ds
	push	ss
	pop	ds
	mov	[bx.Big32Count],cx
	mov	cx,0FFFFh
	mov	word ptr [bx.Big32Sector],dx
	mov	word ptr [bx.Big32Sector.2],di
Do261:
	int	26h
	pop	dx			; Flags
Do261OK:
	pop	es
	pop	ds
	pop	bp
	ret

DoINT26 endp

sEnd	CODE

	end
