;-------------------------------------------------------------------------
;
; MODULE TTYMEM.ASM - Helper routines for global memory management
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;

	.xlist
	include tty.inc
	include wcmacros.inc

	NOTEXT		= 1
	NOGDICAPMASKS	= 1
	NOMB		= 1
	NOVK		= 1
	NOWH		= 1
	NOMST		= 1
	NORASTOPS	= 1
	NOMETAFILE	= 1
	NOWM		= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc

	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	GlobalLock
externFP	GlobalAlloc
externFP	GlobalUnLock
externFP	GlobalCompact

;-----------------------------------------------
;
; External WINOLDAP Procedures
;

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externW 	Handle

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

sEnd	cdata

sBegin	code
	assumes cs,code

	public	MyUnLock
	public	MyAlloc
	public	MyAllocDW
	public	MyLockObject
	public	Allocate
	public	GetFreeMem
	public	GetParagraphs
	public	GetBytes

;**
;
; MyUnlock - Unlock the object allocated by prev call to MyAlloc
;
; ENTRY:
;	DS = Data of app that owns object
;	Handle is its handle
; EXIT:
;	AX = Handle
; USES:
;	ALL but DX,DS,ES,SI,BP,SS
;
MyUnlock:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	dx
	mov	di,[Handle]
	cCall	GlobalUnLock,<di>
	mov	ax,di
	pop	dx
gsl3:	ret

;**
;
; MyAlloc MyAllocDW - Allocate a global object of indicated size and lock it
;
; ENTRY:
;	DS = Data of app for which alloc is being performed
;   For MyAlloc
;	AX is size in bytes to alloc WARNING DANGER: HIGH BIT MUST BE CLEAR!!!!
;   For MyAllocDW
;	DX:AX is size in bytes to alloc
; EXIT:
;	Zero Set
;	    Memory could not be allocated
;	Zero re-Set
;	    Object allocated and LOCKED
;	    DX:AX is its address
;	    Handle is its global handle
;	    DIRECTION FLAG CLEARED!!!!!
; USES:
;	ALL but DS,ES,SS,BP,SI,DI	(C standard)
;
MyAlloc:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cwd
MyAllocDW:
	regptr	ddSize,dx,ax
	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_ZEROINIT+GMEM_DDESHARE,ddSize>
	or	ax,ax
	jz	short mlo1
	errn$	MyLockObject		; Fall into MyLockObject
;**
;
; MyLockObject - Lock the handle in AX
;
; ENTRY:
;	DS = Data of app which owns object
;	AX is handle of object to lock
; EXIT:
;	Zero re-set
;	DX:AX is address of locked object
;	Handle = Input AX
; USES:
;	ALL but DS,ES,SS,DI,SI,BP (C standard)
;
MyLockObject:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	[Handle],ax
	cCall	GlobalLock,<ax>
	cld
	or	dx,dx			; re-set zero
mlo1:	ret

;**
;
; Allocate - Allocate a global FIXED memory object of the indicated size
;
; ENTRY:
;	DX:AX is size to allocate in bytes
; EXIT:
;	Zero set
;	    Allocation failed
;	Zero Re-Set
;	    AX is handle (address since FIXED) of allocated block
; USES:
;	ALL but BX,DS,SS,BP,SI,DI
;
Allocate:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	push	bx		; allocate the memory
	regptr	dxax,dx,ax
	cCall	GlobalAlloc,<GMEM_FIXED+GMEM_DDESHARE,dxax>
	pop	bx
	or	ax,ax
	ret

;**
;
; GetFreeMem - Get size in para of max amount of memory we can allocate
;
; ENTRY:
;	None
; EXIT:
;	BX is number of paras of available memory
; USES:
;	ALL but DS,SS,BP
;
GetFreeMem:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	xor	bx,bx
	cCall	GlobalCompact,<bx,bx>	; get number of free bytes
	errn$	GetParagraphs		; Fall into getparagraphs
;**
;
; GetParagraphs - Convert byte count to paragraph count
;
; ENTRY:
;	DX:AX is count of bytes
; EXIT:
;	BX is number of paras == FFFFH if byte count > FFFF0H
; USES:
;	AX,BX,CX,DX,FLAGS
;
GetParagraphs:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	add	ax,15			; Para round up
	adc	dx,0
	mov	cl,4			; DIV by 16
	ror	ax,cl
	ror	dx,cl
	and	ah,00001111b
	and	dh,11110000b
	mov	bx,ax
	or	bx,dx		; bx = number of paragraphs
	ret

;**
;
; GetBytes - Convert para count to byte count
;
; ENTRY:
;	BX is number of paras
; EXIT:
;	DI:SI is count of bytes
; USES:
;	CX,SI,DI,FLAGS
;
GetBytes:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,nothing
	mov	cl,4
	mov	si,bx
	mov	di,bx
	rol	di,cl
	rol	si,cl
	and	si,1111111111110000b
	and	di,0000000000001111b
	ret

sEnd	code
	end
