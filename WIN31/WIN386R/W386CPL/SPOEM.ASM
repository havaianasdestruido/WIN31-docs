	TITLE	Assembler helper routines for spoem.c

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
include spoem.inc
include spart.inc

;
; C prototypes of these routines.
;
;extern unsigned int near    GetINT13Parms(unsigned int,INT13DrvParms far *);
;extern void near	     SetINT13DriveArray(unsigned int,char far *,
;						unsigned char far *,
;						unsigned long far *);
;extern int near	     LockMeDown(unsigned int);
;extern void near	     UnLockMeDown(unsigned int);
;

IFDEF WINAPP

ExternFP	GlobalDOSAlloc,PASCAL
ExternFP	GlobalDOSFree,PASCAL
ExternFP	GlobalPageLock,PASCAL
ExternFP	GlobalPageUnLock,PASCAL

ENDIF


sBegin	DATA

Extrn	SecBuf:byte
Extrn	_Non13DriveArray:byte


IFDEF WINAPP

DPMICStruc	label DWORD
DPMICedi	dd	0
DPMICesi	dd	0
DPMICebp	dd	0
		dd	0
DPMICebx	dd	0
DPMICedx	dd	0
DPMICecx	dd	0
DPMICeax	dd	0
DPMICflags	dw	0
DPMICes 	dw	0
DPMICds 	dw	0
DPMICfs 	dw	0
DPMICgs 	dw	0
DPMICip 	dw	0
DPMICcs 	dw	0
DPMICsp 	dw	0
DPMICss 	dw	0

ENDIF

    PUBLIC _HidSecINT13Array,_TotHfile,_DrvNumINT13Array,_DrvNum13Set

_HidSecINT13Array	dd	26 dup (0)
_TotHfile		dw	0
_DrvNumINT13Array	db	26 dup (0)
_DrvNum13Set		db	0

sEnd	DATA


IFDEF WINAPP

createSeg _SCODE,SCODE,BYTE,PUBLIC,CODE

sBegin	SCODE

assumes CS, SCODE

ELSE

sBegin	CODE

assumes CS, CODE

ENDIF

Extrn	DoINT25:Near


;
; NOTE VERY CAREFULLY!!! THIS INT13Handler must be TOTALLY IP relative
;   including all data references. This allows it to be moved to
;   arbitrary locations at arbitrary IP values, or run in place
;   whereever it is in the code segment.
;
;
INT13HndStrt label byte

INT13Drv	db	?
INT13Flag	db	0
INT13Cyln	dw	?
INT13Head	dw	?
INT13Sect	dw	?
OldINT13Ptr	dd	?

LowINT13Drv	EQU	(offset INT13Drv    - offset INT13HndStrt)
LowINT13Flag	EQU	(offset INT13Flag   - offset INT13HndStrt)
LowINT13Cyln	EQU	(offset INT13Cyln   - offset INT13HndStrt)
LowINT13Head	EQU	(offset INT13Head   - offset INT13HndStrt)
LowINT13Sect	EQU	(offset INT13Sect   - offset INT13HndStrt)
LowOldINT13Ptr	EQU	(offset OldINT13Ptr - offset INT13HndStrt)

PUBLIC INT13Handler

INT13Handler proc far
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	push	ax
	push	ax
	push	ds
	push	bp
	push	ax
	push	si
	mov	bp,sp

EntrySI  equ	word ptr [bp]
EntryAX  equ	word ptr [bp+2]
EntryBP  equ	word ptr [bp+4]
EntryDS  equ	word ptr [bp+6]
FARRETIP equ	word ptr [bp+8]
FARRETCS equ	word ptr [bp+10]

	mov	ax,cs
	mov	ds,ax
	call	GetMyip
GetMyip:

; NOTE THAT THE FOLLOWING OFFSETS ARE ALL NEGATIVE WHICH IS CORRECT

OFFINT13Drv	EQU	(offset INT13Drv    - offset GetMyip)
OFFINT13Flag	EQU	(offset INT13Flag   - offset GetMyip)
OFFINT13Cyln	EQU	(offset INT13Cyln   - offset GetMyip)
OFFINT13Head	EQU	(offset INT13Head   - offset GetMyip)
OFFINT13Sect	EQU	(offset INT13Sect   - offset GetMyip)
OFFINT13Ptr	EQU	(offset OldINT13Ptr - offset GetMyip)

	pop	si		; Ret address which is pointer to this
				;   instruction
	mov	ax,EntryAX
	cmp	ah,2
	jnz	ChainIt
	cmp	byte ptr [si.OFFINT13Flag],0
	jz	ChainIt
	cmp	byte ptr [si.OFFINT13Drv],0FFh
	jz	short Setit
	cmp	dl,byte ptr [si.OFFINT13Drv]
	jz	short ChainIt
	int	1
	mov	byte ptr [si.OFFINT13Drv],0FFh
	jmp	short ChainIt

Setit:
	mov	byte ptr [si.OFFINT13Drv],dl
	mov	byte ptr [si.OFFINT13Head],dh
	mov	byte ptr [si.OFFINT13Head.1],0
	mov	byte ptr [si.OFFINT13Sect],cl
	and	word ptr [si.OFFINT13Sect],003Fh
	mov	ax,cx
	xchg	ah,al
	shr	ah,1
	shr	ah,1
	shr	ah,1
	shr	ah,1
	shr	ah,1
	shr	ah,1
	mov	word ptr [si.OFFINT13Cyln],ax
ChainIt:
	mov	ax,word ptr [si.OFFINT13Ptr]
	mov	FARRETIP,ax
	mov	ax,word ptr [si.OFFINT13Ptr.2]
	mov	FARRETCS,ax
	pop	si
	pop	ax
	pop	bp
	pop	ds
	ret

INT13Handler	endp

EndInt13	label byte


SZLOW13HAND	EQU	(offset EndInt13 - offset INT13HndStrt)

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
;	drive. This is the "partition offset" for the drive.
;

DealWithNuisances   proc    near
    pusha
    mov     ah, 0FEh		; multiplex number
    mov     si, 4346h		; who knows
    mov     di, 4E55h		; just to be random
    stc 			;
    int     2Fh 		; is there anybody out there?
    popa			; don't really care
    ret
DealWithNuisances   endp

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
LocalW DSeg
LocalW GlobalDOSSel
LocalW GlobalDOSSeg

cBegin
    ;
    ;	Tell NCACHE, etc to get the HELL OUT OF THE WAY!!!!!
    ;
	mov	al, 2
	call	DealWithNuisances

    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	DSeg,ds
	mov	ax,TotHDisks
	mov	DrvCntDown,ax
	les	di,INT13DrvArrayPtr
	mov	cx,26/2
	mov	ax,0FFFFh
	cld
	rep	stosw
IFDEF WINAPP
	mov	ax,SZLOW13HAND
	xor	dx,dx
	regptr	Sz13,dx,ax

	cCall	GlobalDOSAlloc,<Sz13>

	mov	cx,ax
	or	cx,dx
	jnz	GotGDA
	jmp	SetDrvADone

GotGDA:
	mov	GlobalDOSSel,ax
	mov	GlobalDOSSeg,dx
    ;
    ; To prevent paging from interfering with what we're trying to do,
    ;	we must make sure that everything touched during this sequence
    ;
    ;	  mov	  byte ptr es:[bx.LowINT13Flag],1
    ;	  mov	  bx,dataOffset SecBuf	  ; Transfer address
    ;	  call	  DoINT25
    ;	  xor	  bx,bx
    ;	  mov	  byte ptr es:[bx.LowINT13Flag],0
    ;
	cCall	LockMeDown,<ax>
	or	ax,ax
	jz	FreeGDAJ

	mov	es,GlobalDOSSel
	xor	di,di
	push	cs
	pop	ds
    assumes ds,nothing
IFDEF WINAPP
	mov	si,scodeoffset INT13HndStrt
ELSE
	mov	si,codeoffset INT13HndStrt
ENDIF
	mov	cx,SZLOW13HAND
	cld
	rep	movsb
	xor	bx,bx
	mov	word ptr es:[bx.LowINT13Flag],0
	mov	ax,0200h
	mov	bl,13h
	int	31h
	jc	UnlAllJ
	xor	bx,bx
	mov	word ptr es:[bx.LowOldINT13Ptr],dx
	mov	word ptr es:[bx.LowOldINT13Ptr+2],cx
	mov	ax,0201h
	mov	bl,13h
	mov	cx,GlobalDOSSeg
IFDEF WINAPP
	mov	dx,scodeoffset INT13Handler - scodeoffset INT13HndStrt
ELSE
	mov	dx,codeoffset INT13Handler - codeoffset INT13HndStrt
ENDIF
	int	31h
	jnc	GDAOk
UnlAllJ:
	jmp	UnlAll

FreeGDAJ:
	jmp	FreeGDA

GDAOk:
	lds	si,DOSDrvArrayPtr
	les	di,INT13DrvArrayPtr
assumes DS, NOTHING
assumes ES, NOTHING
	mov	cx,26
DrvLp:
	cld
	lodsb
	or	al,al
	jz	NoDrvj2
	cmp	DrvCntDown,0
	jnz	NoZap
	jmp	ZapDrv

NoDrvj2:
	jmp	NoDrv

NoZap:
	push	ds
	push	di
	push	si
	push	cx
	push	es
	mov	ax,si
	dec	ax
	sub	ax,OFF_DOSDrvArrayPtr	; AL = DOS drive # (A: = 0)
	mov	cx,1			; Read one sector
	xor	dx,dx			; Sector 0
	xor	di,di
	mov	ds,DSeg
assumes DS, DATA
	mov	es,GlobalDOSSel
	xor	bx,bx
	mov	byte ptr es:[bx.LowINT13Drv],0FFh
	mov	byte ptr es:[bx.LowINT13Flag],1
	mov	bx,dataOffset SecBuf	; Transfer address
	call	DoINT25
	xor	bx,bx
	mov	byte ptr es:[bx.LowINT13Flag],0
	mov	al,byte ptr es:[bx.LowINT13Drv]
	pop	es
	pop	cx
	pop	si
	pop	di
	pop	ds
assumes DS, NOTHING
	xor	ah,ah
	mov	byte ptr es:[di],al
	inc	al
	jz	ZapDrv
	dec	al
	push	cx
	push	ds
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
	mov	ds,GlobalDOSSel
	add	di,ax
	mov	ax,ss:[si.MaxHead]
	inc	ax
	mov	cx,ss:[si.MaxSec]
	mul	cx			; AX = Sectors per cylinder
	xor	bx,bx
	mov	cx,word ptr ds:[bx.LowINT13Cyln]
	mul	cx			; DX:AX = Cylinder offset
	mov	word ptr es:[di],ax
	mov	word ptr es:[di.2],dx
	mov	ax,word ptr ds:[bx.LowINT13Head]
	mov	cx,ss:[si.MaxSec]
	mul	cx
	add	word ptr es:[di],ax
	adc	word ptr es:[di.2],dx
	mov	ax,word ptr ds:[bx.LowINT13Sect]
	dec	ax
	add	word ptr es:[di],ax
	adc	word ptr es:[di.2],0
	pop	si
	pop	di
	pop	es
	pop	ds
assumes DS, NOTHING
	pop	cx
	jmp	short NoDrv

DrvLpj:
	jmp	DrvLp

ZapDrv:
	cmp	byte ptr [si-1],0
	je	NoDrv
	mov	byte ptr [si-1],0
    ;
    ; Mark removed drives in the Non13DriveArray
    ;
	mov	bx,si
	dec	bx
	sub	bx,OFF_DOSDrvArrayPtr	; AL = DOS drive # (A: = 0)
	add	bx,dataoffset _Non13DriveArray
	push	ds
	mov	ds,DSeg
	inc	byte ptr [bx]
	pop	ds
NoDrv:
	inc	di
	loop	DrvLpj
	mov	ds,GlobalDOSSel
	xor	bx,bx
	mov	dx,word ptr ds:[bx.LowOldINT13Ptr]
	mov	cx,word ptr ds:[bx.LowOldINT13Ptr+2]
	mov	ax,0201h
	mov	bl,13h
	int	31h
UnlAll:
	mov	ds,DSeg
assumes DS, DATA
	cCall	UnLockMeDown,<GlobalDOSSel>
FreeGDA:
	cCall	GlobalDOSFree,<GlobalDOSSel>
ELSE
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
    ;
    ; Put in INT 13 hook.
    ;
	mov	cs:[INT13Flag],0
	mov	ax,3513h
	int	21h
	mov	word ptr cs:[OldINT13Ptr],bx
	mov	word ptr cs:[OldINT13Ptr.2],es
	push	cs
	pop	ds
    assumes DS, NOTHING
IFDEF WINAPP
	mov	dx,scodeOffset INT13Handler
ELSE
	mov	dx,codeOffset INT13Handler
ENDIF
	mov	ax,2513h
	int	21h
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
	push	ds
	push	di
	push	si
	push	cx
	push	es
	mov	ax,si
	dec	ax
	sub	ax,OFF_DOSDrvArrayPtr	; AL = DOS drive # (A: = 0)
	mov	cx,1			; Read one sector
	xor	dx,dx			; Sector 0
	xor	di,di
	mov	ds,DSeg
    assumes DS, DATA
	mov	bx,dataOffset SecBuf	; Transfer address
	mov	cs:[INT13Drv],0FFh
	mov	cs:[INT13Flag],1
	call	DoINT25
	mov	cs:[INT13Flag],0
	pop	es
	pop	cx
	pop	si
	pop	di
	mov	al,cs:[INT13Drv]
	pop	ds
    assumes DS, NOTHING
	xor	ah,ah
	mov	byte ptr es:[di],al
	inc	al
	jz	ZapDrv
	dec	al
	push	cx
	push	ds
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
	mov	cx,cs:[INT13Cyln]
	mul	cx			; DX:AX = Cylinder offset
	mov	word ptr es:[di],ax
	mov	word ptr es:[di.2],dx
	mov	ax,cs:[INT13Head]
	mov	cx,ss:[si.MaxSec]
	mul	cx
	add	word ptr es:[di],ax
	adc	word ptr es:[di.2],dx
	mov	ax,cs:[INT13Sect]
	dec	ax
	add	word ptr es:[di],ax
	adc	word ptr es:[di.2],0
	pop	si
	pop	di
	pop	es
	pop	ds
    assumes DS, NOTHING
	pop	cx
	jmp	short NoDrv

DrvLpj:
	jmp	DrvLp

ZapDrv:
	cmp	byte ptr [si-1],0
	je	NoDrv
	mov	byte ptr [si-1],0
    ;
    ; Mark removed drives in the Non13DriveArray
    ;
	mov	bx,si
	dec	bx
	sub	bx,OFF_DOSDrvArrayPtr	; AL = DOS drive # (A: = 0)
	add	bx,dataoffset _Non13DriveArray
	push	ds
	mov	ds,DSeg
	inc	byte ptr [bx]
	pop	ds
NoDrv:
	inc	di
	loop	DrvLpj
    ;
    ; Take out INT 13 hook.
    ;
	lds	dx,cs:[OldINT13Ptr]
	mov	ax,2513h
	int	21h
ENDIF
    assumes DS, NOTHING
SetDrvADone:

    ;
    ;	now reenable all those annoying caches
    ;
	mov	al, 1
	call	DealWithNuisances
cEnd

;**	GetINT13Parms - Get INT 13 fixed disk parameters
;
;  ENTRY:
;	INT 13 drive number
;	Pointer to drive parameters structure
;
;  EXIT:
;	AX = -1 if error
;	else AX = Number of consecutive acknowledging Fixed drives
;	    and INT13 drive parametrs filled in
;
;  USES:
;	Standard 'C'
;
cProc GetINT13Parms, <PUBLIC>, <ds,si,di>

ParmW  DrvNum
ParmD  ParmPtr

cBegin
    assumes DS, NOTHING     ; This is called internally from above
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	dx,DrvNum
	lds	si,ParmPtr
IFDEF WINAPP
	mov	ax,SEG _DATA
	mov	es,ax
    assumes ES, DATA
	mov	[DPMICss],0
	mov	[DPMICsp],0
	mov	word ptr [DPMICedx],dx
	mov	byte ptr [DPMICeax.1],8 ; AH = 'Get Drive Parameters'
	xor	cx,cx
	mov	di,dataoffset DPMICStruc
	mov	bx,0013h
	mov	ax,0300h
	int	31h
	jc	BadDrv
	test	[DPMICflags],0001H	; Carry set?
	jnz	BadDrv			; Yes, no hard drives
	mov	dx,word ptr [DPMICedx]
	mov	cx,word ptr [DPMICecx]
    assumes ES, NOTHING
ELSE
	mov	ah,8
	int	13h
	jc	BadDrv
ENDIF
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

;** LockMeDown UnLockMeDown - Set up for CRITICAL code execution
;
; This routine page locks a bunch of things and enters the critical
; section. This protects a sequence of DANGEROUS code from getting
; hammered while in progress by paging.
;
; Routine is a NOP in DOS VERSION.
;
; The argument is an extra memory handle to lock down in addition
; to the standard stuff. This may be 0 to indicate nothing extra
;
; DS MUST = DATA SEGMENT TO BE LOCKED!!!!!!
;
; MAKE SURE you call UnLockMeDown for ALL possible exit paths!!!!
;
; LockMeDown
;   The return is a boolean indicating success or failure
;
; UnLockMeDown
;   No return WARNING: DO NOT CALL THIS UNLESS PRECEEDED BY A SUCCESFUL
;		       CALL TO LockMeDown
;
cProc LockMeDown,<PUBLIC>, <si,di>

ParmW EtraDHand

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	xor	di,di				; Flag FAILURE
IFDEF WINAPP
	mov	ax,1681h
	int	2fh

	mov	ax,EtraDHand
	or	ax,ax
	jz	NoExtra

	cCall	GlobalPageLock,<ax>

	or	ax,ax
	jz	UndoCrit
NoExtra:

	cCall	GlobalPageLock,<cs>

	or	ax,ax
	jz	UnlGDA

	cCall	GlobalPageLock,<ds>

	or	ax,ax
	jz	UnlCS

	cCall	GlobalPageLock,<ss>

	or	ax,ax
	jz	UnlDS
ENDIF
	inc	di				; Flag success
	mov	ax,di
cEnd

cProc UnLockMeDown,<PUBLIC>, <si,di>

ParmW EtraDHand

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, NOTHING
	mov	di,1		; Set to OK
IFDEF WINAPP
	cCall	GlobalPageUnLock,<ss>
UnlDS:
	cCall	GlobalPageUnLock,<ds>
UnlCS:
	cCall	GlobalPageUnLock,<cs>
UnlGDA:
	mov	ax,EtraDHand
	or	ax,ax
	jz	UndoCrit
	cCall	GlobalPageUnLock,<ax>
UndoCrit:
	mov	ax,1682h
	int	2fh
ENDIF
	mov	ax,di
cEnd

IFDEF WINAPP

sEnd SCODE

ELSE

sEnd CODE

ENDIF

	end
