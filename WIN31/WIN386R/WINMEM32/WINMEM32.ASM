;-----------------------------------------------------------------------------
;
;   WINMEM32 DLL Version 1.01
;
;
;    (C) Copyright MICROSOFT Corp. 1990,1991,1992
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;
;-----------------------------------------------------------------------------

.386p
?386 = 1

memS	equ	1

	;;;;.xlist

	include wcmacros.inc

	NOTEXT		= 1
	NOGDICAPMASKS	= 1
	NOMB		= 1
	NOVK		= 1
	NOWH		= 1
	NOMST		= 1
	NOMETAFILE	= 1
	NOWM		= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include    windows.inc
	include    winmem32.inc

;
; Ordinal values for the PORTHOLE API entry points
;
ordGetWinMem32Version	  equ	8001
ordGlobal32Alloc	  equ	8002
ordGlobal32Realloc	  equ	8003
ordGlobal32Free 	  equ	8004
ordGlobal16PointerAlloc   equ	8005
ordGlobal16PointerFree	  equ	8006
ordGlobal32CodeAlias	  equ	8007
ordGlobal32CodeAliasFree  equ	8008

	.list

IF1
    IFDEF DEBUG
	%out DEBUG VERSION!!!!!
    ENDIF
ENDIF

;
; For each Global32 object one of these. HandleList points to list of them
;
;   These objects are linked in a doubly linked list. NextHnd = 0FFFFh in
;   the last HandleStr in the list, PrevHnd = 0FFFFh in the first HandleStr
;   in the list.
;
HandleStr	STRUC
MxSz		    dd	    ?		; Max size of object in bytes
NextHnd 	    dw	    ?		; Link to next HandleStr
PrevHnd 	    dw	    ?		; Link to previous HandleStr
KHandle 	    dw	    ?		; Kernel memory handle of object
HandSel 	    dw	    ?		; Base selector handed out
ObjSel		    dw	    ?		; Actual selector of memory object
Tile016AliasSel     dw	    ?		; USE16 alias for TILE 0
Code32AliasSel	    dw	    ?		; USE32 code alias
PrivAliasList	    dw	    ?		; List of special private USE16 aliases
HandleStr	ENDS

;
; For each Global16Pointer alias that doesn't resolve to a standard tile
;   one of these is created. PrivAliasList in HandleStr points to list of them
;
;   These objects are linked in a doubly linked list. NextAlias = 0FFFFh in
;   the last PrivAliasStr in the list, PrevAlias = 0FFFFh in the first
;   PricAliasStr in the list.
;
PrivAliasStr	STRUC
AliasOff	    dd	    ?		; Offset of first byte of alias
AliasSize	    dd	    ?		; Size in bytes of alias
NextAlias	    dw	    ?		; Pointer to next PrivAliasStr
PrevAlias	    dw	    ?		; Pointer to previous PrivAliasStr
AliasSel	    dw	    ?		; Selector of alias
PrivAliasStr	ENDS

;-----------------------------------------------------------------------------
;
; External Windows Procedures
;
externFP	GetWinFlags
externFP	GlobalAlloc
externFP	GlobalRealloc
externFP	GlobalFix
externFP	GlobalUnFix
externFP	GlobalLock
externFP	GlobalUnLock
externFP	GlobalFree
externFP	GlobalHandle
externFP	GlobalSize
externFP	AllocDStoCSAlias
externFP	FreeSelector
externFP	SelectorAccessRights
externFP	SetSelectorLimit
externFP	GetSelectorBase
externFP	SetSelectorBase
externFP	LocalAlloc
externFP	LocalLock
externFP	LocalUnLock
externFP	LocalHandle
externFP	LocalFree
externFP	LocalInit
externFP	AllocSelectorArray
externFP	GetProcAddress
externFP	GetModuleHandle

sBegin		data

;
; Far pointers to Porthole API entry points
;
GlobalD 	pfnGetWinMem32Version, 0
GlobalD 	pfnGlobal32Alloc, 0
GlobalD 	pfnGlobal32Realloc, 0
GlobalD 	pfnGlobal32Free, 0
GlobalD 	pfnGlobal16PointerAlloc, 0
GlobalD 	pfnGlobal16PointerFree, 0
GlobalD 	pfnGlobal32CodeAlias, 0
GlobalD 	pfnGlobal32CodeAliasFree, 0

GlobalW 	HandleList,0FFFFh	; Pointer to head of handle list
GlobalB 	Enabled,0		; == 0 if DLL is disabled
					; == 1 if DLL is enabled, NOT PORTHOLE
					; == 2 if DLL is enabled, UNDER PORTHOLE

GlobalB 	pszKernelName,<"KERNEL",0>

dataend 	label byte		; Label used to compute size of data seg

sEnd		data

sBegin	code
	assumes cs,code


;*****************************************************************************
;
; Global32Alloc
;
;     Global32Alloc(DWORD Csize, LPWORD pHand, DWORD Maxsize, WORD flags)
;
; METHOD:
;	Allocate local object in DLL DS (HandleStr) for new object
;	GlobalAlloc the object at current size
;	Create a selector array for the object consistent with its MAX size
;	    We need this because the Base Selector for an object can change
;	    when we GlobalRealloc the object. The selector array we create
;	    never moves so the selector(s) remain constant.
;	Copy the KERNEL selector array for the object into our selector array
;	    Adjust the base selector in the array to be BIG
;	Initialize extra selectors in our selector array to invalid
;	Link the HandleStr into the object data base
;	Return base selector of our selector array as the object
;
; ENTRY:
;	Csize	- Size of object to allocate (bytes)
;	pHand	- FAR Pointer to WORD to place resultant selector at
;	Maxsize - Maximum size object will ever be grown to (bytes)
;	flags	- Currently must be 0
;
; EXIT:
;	AX = 0 is success
;	    pHand filled in with selector for object
;	Else AX = error code
;	    pHand filled in with 0
;
; USES:
;	C Standard
;
;*****************************************************************************
cProc  Global32Alloc,<FAR,PUBLIC>,<si,di>

	ParmD	Csize
	ParmD	pHand
	ParmD	Maxsize
	ParmW	flags

	LocalW	NExtraTiles
	LocalW	CurMxTiles
	LocalW	AFlags

GA_FrstTl		equ	0000000000000001b	; First Tile flag
GA_FrstTlBit		equ	0

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check whether we are running in enhanced mode
    ;
	cmp	[Enabled],0
	jne	short Do1		; MUST BE SHORT!!!!!
	jmp	InvFuncErr1

Do1:
;
;*************** 386 instructions now OK ************************
;
    ;
    ; If Porthole, call through to API
    ;
	cmp	[Enabled],2
	je	Callthrough1
    ;
    ; Init local vars
    ;
	mov	AFlags,0
    ;
    ; Validate flags value (check for illegal bits)
    ;
	mov	ax,WM32_Invalid_Flags
	cmp	flags,0
	je	short FlgsOK
	cmp	flags,GMEM_DDESHARE
	jne	Err1
FlgsOK:
    ;
    ; Validate size parameters
    ;
	mov	eax,Csize
	mov	edx,Maxsize
	or	eax,eax 		; Cannot be 0
	jz	InvArg1
	or	edx,edx
	jz	InvArg1
	cmp	eax,04000000h		; Must be <= 64Meg
	ja	InvArg1
	cmp	edx,04000000h
	ja	InvArg1
	cmp	eax,edx 		; Csize must be <= Maxsize
	ja	InvArg1
    ;
    ; Allocate the HandleStr
    ;
	mov	ax,LMEM_FIXED+LMEM_ZEROINIT
	mov	cx,SIZE HandleStr

	cCall	LocalAlloc,<ax,cx>

	or	ax,ax
	jz	InsMem1
	mov	di,ax

	cCall	LocalLock,<di>

	or	ax,ax
	jz	InsMem1FL
	mov	di,ax
    ;
    ; Allocate the object
    ;
	mov	ax,flags
	and	ax,GMEM_DDESHARE
	or	ax,GMEM_MOVEABLE

	cCall	GlobalAlloc,<ax,Csize>

	or	ax,ax
	jz	InsMem1FL2
	mov	si,ax
    ;
    ; Fix the object and get its selector
    ;
	cCall	GlobalFix,<si>

	cCall	GlobalLock,<si>

	mov	[di.KHandle],si
	mov	si,dx
	mov	[di.ObjSel],si
    ;
    ; Now build the alias selector array for this object consistent
    ;	with size of Maxsize.
    ;
    ; First compute the size of the array to be copied (CurMxTiles),
    ;	and the number of unused selectors off the end of the array
    ;	(NExtraTiles).
    ;
	mov	eax,Maxsize
	mov	edx,Csize
	add	eax,0000FFFFh
	add	edx,0000FFFFh
	shr	eax,16			; number of tiles for MaxSize
	shr	edx,16			; Current number of tiles
	mov	cx,ax			; Save number of tiles for array
	sub	eax,edx
	mov	NExtraTiles,ax
	mov	CurMxTiles,dx
    ;
    ; Allocate the alias array
    ;
	cCall	AllocSelectorArray,<cx>

	or	ax,ax
	jz	FreeGag
    ;
    ; Initialize the tile array by copying the object selector array
    ;
	push	di			; HandleStr pointer
	push	ax			; Selector of copy array
	mov	di,ax			; SI = First sel of object
					; DI = First sel of array
	and	AFlags,NOT GA_FrstTl
	mov	cx,CurMxTiles
CopyTilesA:
	push	cx

	cCall	GetSelectorBase,<si>

	shl	edx,16
	mov	dx,ax				; EDX is BASE
	lar	eax,esi 			; High 16 bits of esi don't care
	shr	eax,8				; AX is access rights
	lsl	ecx,esi 			; High 16 bits of esi don't care
	test	ax,8000h
	jz	short NotPGran2A
	shr	ecx,12
NotPGran2A:					; ECX is limit
	push	ax
	push	edx

	cCall	SetSelectorLimit,<di,ecx>	; Copy limit

	pop	eax

	cCall	SetSelectorBase,<di,eax>	; Copy base

	pop	ax
	bts	AFlags,GA_FrstTlBit
	jc	short NotFrstTlA
	or	ax,4000h			; Turn on D bit in first tile
NotFrstTlA:

	cCall	SelectorAccessRights,<di,1,ax>	; Copy bits

	add	si,8				; next sel
	add	di,8				; next sel
	pop	cx
	loop	CopyTilesA
    ;
    ; Initialize the balance of the selector array to invalid.
    ;
    ;	NOTE that di is the selector to start at.
    ;
	mov	cx,NExtraTiles
	jcxz	NoExtraTls
AInitInvTiles:
	push	cx
	xor	eax,eax

	cCall	SetSelectorLimit,<di,eax>	; Limit 0

	xor	eax,eax
	dec	eax

	cCall	SetSelectorBase,<di,eax>	; Base invalid

	add	di,8				; next sel
	pop	cx
	loop	AInitInvTiles
NoExtraTls:
	pop	si				; Selector of copy array
	pop	di				; HandleStr pointer
    ;
    ; Initialize other values in HandleStr and link the object into the
    ;	data base.
    ;
	xor	ax,ax
;;;;	    mov     [di.Tile016AliasSel],ax
;;;;	    mov     [di.Code32AliasSel],ax
	dec	ax
	mov	[di.PrevHnd],ax
	mov	[di.PrivAliasList],ax
	mov	[di.HandSel],si
	mov	eax,Maxsize
	mov	[di.MxSz],eax
	mov	ax,[HandleList]
	mov	[di.NextHnd],ax
	inc	ax
	jz	short IsFrst
	dec	ax
	mov	bx,ax
	mov	[bx.PrevHnd],di
IsFrst:
	mov	[HandleList],di
    ;
    ; Set success return
    ;
	les	di,pHand
	mov	word ptr es:[di],si
	xor	ax,ax
	jmp	short Done1

FreeGag:
	cCall	GlobalUnLock,<[di.KHandle]>
	cCall	GlobalUnFix,<[di.KHandle]>
	cCall	GlobalFree,<[di.KHandle]>
	cCall	LocalHandle,<di>
	mov	di,ax
	cCall	LocalUnlock,<di>
	cCall	LocalFree,<di>
InsSel1:
	mov	ax,WM32_Insufficient_Sels
	jmp	short Err1

InsMem1FL2:
	cCall	LocalHandle,<di>
	mov	di,ax
	cCall	LocalUnlock,<di>
InsMem1FL:
	cCall	LocalFree,<di>
InsMem1:
	mov	ax,WM32_Insufficient_Mem
	jmp	short Err1

InvArg1:
	mov	ax,WM32_Invalid_Arg
	jmp	short Err1

Callthrough1:

	cCall	[pfnGlobal32Alloc],<Csize,pHand,Maxsize,flags>

	jmp	short Done1

;*************
;  NO 386 instructions!!!!
;
InvFuncErr1:
	mov	ax,WM32_Invalid_Func
Err1:
	les	di,pHand
	mov	word ptr es:[di],0
Done1:
cEnd

;*****************************************************************************
;
; Global32Realloc(WORD handle, DWORD Nsize, WORD flags)
;
; METHOD:
;	GlobalRealloc the object to new size
;	Copy the KERNEL selector array for the object into our selector array
;	    Adjust the base selector in the array to be BIG
;	Initialize extra selectors in our selector array to invalid
;
; ENTRY:
;	handle	- Selector of object
;	Nsize	- New size of object (bytes)
;	flags	- Currently must be 0
;
; EXIT:
;	AX = 0 is success
;	Else AX = error code
;
; USES:
;	C Standard
;
;*****************************************************************************
cProc  Global32Realloc,<FAR,PUBLIC>,<si,di>

	ParmW	handle
	ParmD	Nsize
	ParmW	flags

	LocalD	ReOldSz
	LocalD	ReOldBase
	LocalD	ReNewBase
	LocalW	ReFlags

GR_Failed		equ	0000000000000001b	; Realloc failed
GR_FailedBit		equ	0
GR_FrstTl		equ	0000000000000010b	; First Tile flag
GR_FrstTlBit		equ	1

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check whether we are running in enhanced mode
    ;
	cmp	[Enabled],0
	jne	short Do2		; MUST BE SHORT!!!!!
	jmp	InvFuncErr2

Do2:
;
;*************** 386 instructions now OK ************************
;
    ;
    ; If Porthole, call through to API
    ;
	cmp	[Enabled],2
	je	Callthrough2
    ;
    ; Initialize local variables
    ;
	mov	ReFlags,0
    ;
    ; Validate flags value (check for illegal bits)
    ;
	mov	ax,WM32_Invalid_Flags
	cmp	flags,0
	jne	Done2
    ;
    ; Validate the handle argument
    ;
	mov	si,handle

	call	GetHandleStr

	jc	InvArg2

	cCall	GlobalHandle,<[si.ObjSel]>

	mov	di,ax
	or	ax,ax
	jz	InvArg2
	cmp	di,[si.KHandle]
	jne	InvArg2
    ;
    ; Validate that new size is > 0 and <= Maxsize set when object alloced
    ;
	mov	eax,Nsize
	or	eax,eax
	jz	InvArg2
	cmp	eax,[si.MxSz]
	ja	InvArg2
    ;
    ; Get current size and base and save them.
    ;
	cCall	GlobalSize,<di>

	shl	edx,16
	mov	dx,ax
	mov	ReOldSz,edx

	cCall	GetSelectorBase,<[si.ObjSel]>

	shl	edx,16
	mov	dx,ax
	mov	ReOldBase,edx
    ;
    ; Unfix and Unlock the object and try the realloc
    ;
	cCall	GlobalUnLock,<di>

	cCall	GlobalUnFix,<di>

	cCall	GlobalRealloc,<di,Nsize,GMEM_MOVEABLE>

	or	ax,ax
	jnz	short ReallSetSel
	or	ReFlags,GR_Failed		; Flag failure
	mov	eax,ReOldSz
	mov	Nsize,eax			; Size hasn't changed
	mov	ax,di				; Object handle hasn't changed
ReallSetSel:
    ;
    ; ReFix and Lock the object
    ;
	mov	[si.KHandle],ax

	cCall	GlobalFix,<ax>			; Re FIX the object

	cCall	GlobalLock,<[si.KHandle]>	; Re LOCK the object to get its
						;   new selector
	mov	[si.ObjSel],dx
	mov	di,dx

	cCall	GetSelectorBase,<di>

	shl	edx,16
	mov	dx,ax
	mov	ReNewBase,edx
    ;
    ; Fix up the aliased Tile array consistent with new base and limit
    ;	for object
    ;
	push	si
	mov	si,[si.HandSel]
	xchg	si,di				; SI is new obj sel, DI is HandSel
	mov	ecx,Nsize
	add	ecx,0000FFFFh
	shr	ecx,16				; Number of tiles in new object
	and	ReFlags,NOT GR_FrstTl
CopyTiles:
	push	cx

	cCall	GetSelectorBase,<si>

	shl	edx,16
	mov	dx,ax				; EDX is BASE
	lar	eax,esi 			; High 16 bits of esi don't care
	shr	eax,8				; AX is access rights
	lsl	ecx,esi 			; High 16 bits of esi don't care
	test	ax,8000h
	jz	short NotPGran2
	shr	ecx,12
NotPGran2:					; ECX is limit
	push	ax
	push	edx

	cCall	SetSelectorLimit,<di,ecx>	; Copy limit

	pop	eax

	cCall	SetSelectorBase,<di,eax>	; Copy base

	pop	ax
	bts	ReFlags,GR_FrstTlBit
	jc	short NotFrstTl
	or	ax,4000h			; Turn on D bit in first tile
NotFrstTl:

	cCall	SelectorAccessRights,<di,1,ax>	; Copy bits

	add	si,8				; next sel
	add	di,8				; next sel
	pop	cx
	loop	CopyTiles
    ;
    ; If this is a shrink need to re-initialize the balance of the selector
    ;	array to invalid.
    ;
    ;	NOTE that di is the selector to start at.
    ;
	pop	si
	mov	eax,Nsize
	mov	ecx,ReOldSz
	cmp	eax,ecx 			; Shrink?
	jae	short ReNotShrnk		; No
	add	eax,0000FFFFh
	add	ecx,0000FFFFh
	shr	eax,16
	shr	ecx,16
	sub	cx,ax				; cx is tile shrink delta count
	jbe	short ReNotShrnk		; Tile count didn't change
ReInitInvTiles:
	push	cx
	xor	eax,eax

	cCall	SetSelectorLimit,<di,eax>	; Limit 0

	xor	eax,eax
	dec	eax

	cCall	SetSelectorBase,<di,eax>	; Base invalid

	add	di,8				; next sel
	pop	cx
	loop	ReInitInvTiles
ReNotShrnk:
    ;
    ; Fix up the aliases, we need to scan even if the base has not changed
    ;	in case some of the aliases have limit changes, or are now invalid.
    ;
	mov	di,[si.Tile016AliasSel]
	or	di,di
	jz	short NoTile0A

	cCall	SetSelectorBase,<di,ReNewBase>

	mov	dx,[si.ObjSel]
	lar	eax,edx 			; High 16 bits of edx don't care
	shr	eax,8				; AX is access rights

	and	ax,NOT 0C008h			; Turn off G, D and "code" bit

	cCall	SelectorAccessRights,<di,1,ax>

	mov	eax,0000FFFFh
	cmp	eax,Nsize
	jb	short LimOk2
	mov	eax,Nsize
	dec	eax
LimOk2:
	cCall	SetSelectorLimit,<di,eax>

NoTile0A:
	mov	di,[si.Code32AliasSel]
	or	di,di
	jz	short NoCodeA

	cCall	SetSelectorBase,<di,ReNewBase>

	mov	dx,[si.ObjSel]
	lar	eax,edx 			; High 16 bits of edx don't care
	shr	eax,8				; AX is access rights
	lsl	ecx,edx 			; High 16 bits of edx don't care
	test	ax,8000h
	jz	short NotPGran3
	shr	ecx,12
NotPGran3:					; ECX is limit
	push	ax

	cCall	SetSelectorLimit,<di,ecx>	; Copy limit

	pop	ax
	or	ax,4008h			; Turn on D and "code" bits

	cCall	SelectorAccessRights,<di,1,ax>	; Copy bits

NoCodeA:
	mov	di,[si.PrivAliasList]
PrivAliasLp2:
	inc	di
	jz	short PrivAliasDn2
	dec	di
	mov	si,[di.AliasSel]
	mov	eax,[di.AliasOff]
	mov	edx,eax
	mov	ecx,[di.AliasSize]
	add	edx,ecx
	cmp	eax,Nsize
	jae	short InvalThisAlias
	sub	edx,Nsize
	jbe	short NoLimAdj
	sub	ecx,edx
	mov	[di.AliasSize],ecx
	dec	ecx
	push	eax

	cCall	SetSelectorLimit,<si,ecx>

	pop	eax
NoLimAdj:
	add	eax,ReNewBase

	cCall	SetSelectorBase,<si,eax>

	jmp	short NextAliasSel

InvalThisAlias:
	xor	eax,eax

	cCall	SetSelectorLimit,<si,eax>	; Limit 0

	xor	eax,eax
	dec	eax

	cCall	SetSelectorBase,<si,eax>	; Base invalid

NextAliasSel:
	mov	di,[di.NextAlias]
	jmp	short PrivAliasLp2

PrivAliasDn2:
    ;
    ; All done, see if realloc worked or not and set return
    ;
	test	ReFlags,GR_Failed
	jnz	short InsMem2
	xor	ax,ax
	jmp	short Done2

InsMem2:
	mov	ax,WM32_Insufficient_Mem
	jmp	short Done2

InvArg2:
	mov	ax,WM32_Invalid_Arg
	jmp	short Done2

Callthrough2:

	cCall	[pfnGlobal32Realloc],<handle,Nsize,flags>

	jmp	short Done2

;*************
;  NO 386 instructions!!!!
;
InvFuncErr2:
	mov	ax,WM32_Invalid_Func
Done2:
cEnd

;*****************************************************************************
;
; Global32Free(WORD handle, WORD flags)
;
; METHOD:
;	Free the object, any outstanding aliases, and the local HandleStr
;	    for the object after unlinking it from the object data base.
;
; ENTRY:
;	handle	- Selector of object
;	flags	- Currently must be 0
;
; EXIT:
;	AX = 0 is success
;	Else AX = error code
;
; USES:
;	C Standard
;
;*****************************************************************************
cProc  Global32Free,<FAR,PUBLIC>,<si,di>

	ParmW	handle
	ParmW	flags

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check whether we are running in enhanced mode
    ;
	cmp	[Enabled],0
	je	short InvFuncErr3	; MUST BE SHORT!!!!!
;
;*************** 386 instructions now OK ************************
;
    ;
    ; If Porthole, call through to API
    ;
	cmp	[Enabled],2
	je	short Callthrough3
    ;
    ; Validate flags value (check for illegal bits)
    ;
	mov	ax,WM32_Invalid_Flags
	cmp	flags,0
	jne	short Done3
    ;
    ; Validate the handle argument
    ;
	mov	si,handle

	call	GetHandleStr

	jc	short InvArg3

	cCall	GlobalHandle,<[si.ObjSel]>

	mov	di,ax
	or	ax,ax
	jz	short InvArg3
	cmp	di,[si.KHandle]
	jne	short InvArg3
    ;
    ; Clean up my aliases
    ;
	call	InternalFree
    ;
    ; Free the object
    ;
	cCall	GlobalUnLock,<di>

	cCall	GlobalUnFix,<di>

	cCall	GlobalFree,<di>

	or	ax,ax
	jz	short Done3
InvArg3:
	mov	ax,WM32_Invalid_Arg
	jmp	short Done3

Callthrough3:

	cCall	[pfnGlobal32Free],<handle,flags>

	jmp	short Done3

;*************
;  NO 386 instructions!!!!
;
InvFuncErr3:
	mov	ax,WM32_Invalid_Func
Done3:
cEnd

;*****************************************************************************
;
; InternalFree - Free aliases and HandleStr for an object
;
; ENTRY:
;	SI -> HandleStr of object
;
; EXIT:
;	None  NOTE that input SI is no longer valid after this call
;
; USES:
;	AX,BX,CX,DX,SI,FLAGS
;
;*****************************************************************************
PUBLIC	InternalFree

InternalFree  proc near
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
    ;
    ; Free the Tile 0 USE16 alias
    ;
	push	di
	xor	cx,cx
	xchg	cx,[si.Tile016AliasSel]
	jcxz	NoTAlias

	cCall	FreeSelector,<cx>

NoTAlias:
    ;
    ; Free the USE32 code alias
    ;
	xor	cx,cx
	xchg	cx,[si.Code32AliasSel]
	jcxz	NoCodeAlias
    ;
    ; Before we free this selector we need to make its byte limit <= FFFFh
    ;	because otherwise FreeSelector will think it is a tiled selector
    ;	and try to free the tiles (which aren't there).
    ;	We will set the limit to 1. If the selector is byte granular, byte
    ;	limit will be 1, if the selector is page granular, byte limit will
    ;	be 1FFF.
    ;
	push	cx
	mov	eax,1
	cCall	SetSelectorLimit,<cx,eax>
	pop	cx
	cCall	FreeSelector,<cx>

NoCodeAlias:
    ;
    ; Free the non tiled aliases
    ;
	mov	bx,[si.PrivAliasList]
PrivAliasLp:
	inc	bx
	jz	short PrivAliasDn
	dec	bx
	push	bx

	cCall	FreeSelector,<[bx.AliasSel]>

	pop	bx
	push	[bx.NextAlias]

	cCall	LocalHandle,<bx>
	push	ax			; ARGUMENT TO LocalFree****
	cCall	LocalUnlock,<ax>
	cCall	LocalFree

	pop	bx
	jmp	short PrivAliasLp

PrivAliasDn:
    ;
    ; Unlink my handle structure from the data base
    ;
	mov	ax,[si.NextHnd]
	mov	cx,[si.PrevHnd]
	inc	cx
	jz	short SetHd
	dec	cx
	mov	bx,cx
	mov	[bx.NextHnd],ax
	inc	ax
	jz	short FreeHnd
	dec	ax
	mov	bx,ax
	mov	[bx.PrevHnd],cx
	jmp	short FreeHnd

SetHd:
	mov	[HandleList],ax
	inc	ax
	jz	short FreeHnd
	dec	ax
	mov	bx,ax
	mov	[bx.PrevHnd],0FFFFh
FreeHnd:
    ;
    ; Free the Alias array. We do this by resetting the limit on the base
    ;	selector of the selector array to the MAX and calling FreeSelector
    ;
	xor	di,di
	xchg	di,[si.HandSel]
	lar	eax,edi 		; high 16 bits of edi don't matter
	shr	eax,8
	or	ax,8000h		; Turn on G bit

	cCall	SelectorAccessRights,<di,1,ax>

	mov	eax,[si.MxSz]
	dec	eax
	shr	eax,12

	cCall	SetSelectorLimit,<di,eax>

	cCall	FreeSelector,<di>

    ;
    ; Free my handle structure
    ;
	cCall	LocalHandle,<si>
	mov	si,ax
	cCall	LocalUnlock,<si>
	cCall	LocalFree,<si>
	pop	di
	ret

InternalFree  endp

;*****************************************************************************
;
; Global16PointerAlloc(WORD handle, DWORD off32, LPDWORD pbuffer,
;		       DWORD ssize, WORD flags)
;
; METHOD:
;	If region is within a standard 64K tile, use the tile for the alias
;	    adjusting the offset appropriately. If tile is tile 0, need to
;	    create a SMALL alias for tile 0 since the base of our selector
;	    array is of type BIG which is incorrect.
;	else
;	    Allocate local object in DLL DS (PrivAliasStr) for new alias
;	    Construct a new selector alias for the region
;	    Link PrivAliasStr into the private alias list in HandleStr
;		for the object
;
; ENTRY:
;	handle	- Selector of object to alias
;	off32	- Offset in object of first byte to alias
;	pbuffer - Pointer to a dword pointer (location to store alias)
;	ssize	- size of alias (bytes)
;	flags	- Currently must be 0
;
; EXIT:
;	AX = 0 is success
;	    pbuffer filled in with 16:16 pointer which aliases region
;	Else AX = error code
;	    pbuffer filled in with 0:0
;
; USES:
;	C Standard
;
;*****************************************************************************
cProc  Global16PointerAlloc,<FAR,PUBLIC>,<si,di>

	ParmW	handle
	ParmD	off32
	ParmD	pbuffer
	ParmD	ssize
	ParmW	flags

	LocalD	CurSz
cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check whether we are running in enhanced mode
    ;
	cmp	[Enabled],0
	jne	short Do4		; MUST BE SHORT!!!!!
	jmp	InvFuncErr4

Do4:
;
;*************** 386 instructions now OK ************************
;
    ;
    ; If Porthole, call through to API
    ;
	cmp	[Enabled],2
	je	Callthrough4
    ;
    ; Validate flags value (check for illegal bits)
    ;
	mov	ax,WM32_Invalid_Flags
	cmp	flags,0
	jne	Err4
    ;
    ; Validate the handle argument
    ;
	mov	si,handle

	call	GetHandleStr

	jc	InvArg4
;
; Don't do this slow stuff in an attempt to speed this call up
;
;;;;	    cCall   GlobalHandle,<[si.ObjSel]>
;;;;
;;;;	    mov     di,ax
;;;;	    or	    ax,ax
;;;;	    jz	    InvArg4
;;;;	    cmp     di,[si.KHandle]
;;;;	    jne     InvArg4
	mov	di,[si.KHandle]
;;;;
    ;
    ; Validate size is proper for USE16
    ;
	mov	ecx,ssize
	or	ecx,ecx
	jz	InvArg4
	cmp	ecx,00010000h
	ja	InvArg4
    ;
    ; Validate size is within current object limits
    ;
;
; Don't do this slow stuff in an attempt to speed this call up
;
;;;;	    cCall   GlobalSize,<di>
;;;;
;;;;	    shl     edx,16
;;;;	    mov     dx,ax
	mov	ax,[si.ObjSel]
	lsl	edx,eax 		; High 16 bits of eax don't matter
					;  Note that this loads a BYTE limit
					;  even for a page granular selector
	inc	edx			; LIMIT -> SIZE
;;;;
	mov	CurSz,edx
	mov	eax,off32		; Offset of first byte of alias
	cmp	eax,edx
	jae	InvArg4
	mov	ebx,eax
	add	ebx,ssize
	jc	InvArg4
	dec	ebx			; Last byte of alias
	cmp	ebx,edx
	jae	InvArg4
    ;
    ; See if standard tile can be used for alias, are first and last byte
    ;	in same tile?
    ;
	shr	eax,16			; 64k tile of first byte of alias
	shr	ebx,16			; 64k tile of last byte of alias
	cmp	eax,ebx
	jne	short BuildAlias
    ;
    ; EAX is the "tile offset" into the object of the first byte
    ;
	or	ax,ax			; Tile 0?
	je	short Tile0Alias	; Yes, special case
	test	eax,0FFFFE000h		; Make sure shift won't "carry"
	jnz	InvArg4
	shl	ax,3			; Times 8 bytes per descriptor
	add	ax,handle		; Selector of alias
SetAliasRetA:
	mov	edx,off32		; DX is "offset" of alias
SetAliasRet:
	les	di,pbuffer
	mov	word ptr es:[di],dx
	mov	word ptr es:[di.2],ax
	xor	ax,ax
	jmp	Done4

;
; The tile 0 selector was changed to BIG by Global32Alloc. The selectors
;     returned by this call need to be SMALL (USE16), so we need to alias
;     the tile 0 selector and clear its D bit.
;
Tile0Alias:
	mov	ax,[si.Tile016AliasSel]
	or	ax,ax
	jnz	short SetAliasRetA
    ;
    ; We DO NOT want to call AllocSelector here because that will alias all
    ;	the TILES as well as the base selector. Instead we will create a
    ;	CODE alias then change it back to a data alias.
    ;
	cCall	AllocDStoCSAlias,<handle>

	or	ax,ax
	jz	InsSel4
	push	si
	mov	si,ax
	lar	eax,esi 		; high 16 bits of esi don't matter
	shr	eax,8
	and	ax,NOT 0C008h		; Turn off G, D and "code" bit

	cCall	SelectorAccessRights,<si,1,ax>

	mov	eax,0000FFFFh
	cmp	eax,CurSz
	jb	short LimOk
	mov	eax,CurSz
	dec	eax
LimOk:
	cCall	SetSelectorLimit,<si,eax>

	mov	ax,si
	pop	si
	mov	[si.Tile016AliasSel],ax
	jmp	short SetAliasRetA

    ;
    ; Alias crosses a tiling boundary, so standard tiles can't be used.
    ;	Build an alias and save it in the object data base.
    ;
BuildAlias:
	mov	ax,LMEM_FIXED+LMEM_ZEROINIT
	mov	cx,SIZE PrivAliasStr

	cCall	LocalAlloc,<ax,cx>

	or	ax,ax
	jz	InsMem4
	mov	di,ax

	cCall	LocalLock,<di>

	or	ax,ax
	jz	short InsMem4FL
	mov	di,ax
    ;
    ; We DO NOT want to call AllocSelector here because that will alias all
    ;	the TILES as well as the base selector. Instead we will create a
    ;	CODE alias then change it back to a data alias.
    ;
	cCall	AllocDStoCSAlias,<handle>

	or	ax,ax
	jz	short InsSel4FL2
	mov	[di.AliasSel],ax
	mov	bx,[si.PrivAliasList]
	mov	[si.PrivAliasList],di
	mov	[di.NextAlias],bx
	mov	[di.PrevAlias],0FFFFh
	inc	bx
	jz	short LnkDn
	dec	bx
	mov	[bx.PrevAlias],di
LnkDn:
	mov	si,ax
	mov	eax,off32
	mov	[di.AliasOff],eax
	mov	eax,ssize
	mov	[di.AliasSize],eax
	lar	eax,esi 		; high 16 bits of esi don't matter
	shr	eax,8
	and	ax,NOT 0C008h		; Turn off D bit, G bit, and "code" bit

	cCall	SelectorAccessRights,<si,1,ax>

	cCall	GetSelectorBase,<si>

	shl	edx,16
	mov	dx,ax
	add	edx,off32

	cCall	SetSelectorBase,<si,edx>

	mov	eax,ssize
	dec	eax

	cCall	SetSelectorLimit,<si,eax>

	mov	ax,si
	xor	dx,dx
	jmp	SetAliasRet

InsMem4FL:
	cCall	LocalFree,<di>
InsMem4:
	mov	ax,WM32_Insufficient_Mem
	jmp	short Err4

InvArg4:
	mov	ax,WM32_Invalid_Arg
	jmp	short Err4

InsSel4FL2:
	cCall	LocalHandle,<di>
	mov	di,ax
	cCall	LocalUnlock,<di>
	cCall	LocalFree,<di>
InsSel4:
	mov	ax,WM32_Insufficient_Sels
	jmp	short Err4

Callthrough4:

	cCall	[pfnGlobal16PointerAlloc],<handle,off32,pbuffer,ssize,flags>

	jmp	short Done4

;*************
;  NO 386 instructions!!!!
;
InvFuncErr4:
	mov	ax,WM32_Invalid_Func
Err4:
	les	di,pbuffer
	mov	word ptr es:[di],0
	mov	word ptr es:[di.2],0
Done4:
cEnd

;*****************************************************************************
;
; Global16PointerFree(WORD handle, DWORD Alias16, WORD flags)
;
; METHOD:
;	If alias is a private alias
;	    Free the alias
;	    Free the PrivAliasStr after linking it out of the alias list
;		in HandleStr for object
;	Else
;	    nothing, is a standard tile alias
;
; ENTRY:
;	handle	- Selector of object alias was created for
;	Alias16 - Alias returned by Global16PointerAlloc
;	flags	- Currently must be 0
;
; EXIT:
;	AX = 0 is success
;	Else AX = error code
;
; USES:
;	C Standard
;
;*****************************************************************************
cProc  Global16PointerFree,<FAR,PUBLIC>,<si,di>

	ParmW	handle
	ParmD	Alias16
	ParmW	flags

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check whether we are running in enhanced mode
    ;
	cmp	[Enabled],0
	jne	short Do5		; MUST BE SHORT!!!!!
	jmp	InvFuncErr5

Do5:
;
;*************** 386 instructions now OK ************************
;
    ;
    ; If Porthole, call through to API
    ;
	cmp	[Enabled],2
	je	Callthrough5
    ;
    ; Validate flags value (check for illegal bits)
    ;
	mov	ax,WM32_Invalid_Flags
	cmp	flags,0
	jne	Done5
    ;
    ; Validate the handle argument
    ;
	mov	si,handle

	call	GetHandleStr

	jc	short InvArg5
;
; Don't do this slow stuff in an attempt to speed this call up
;
;;;;	    cCall   GlobalHandle,<[si.ObjSel]>
;;;;
;;;;	    mov     di,ax
;;;;	    or	    ax,ax
;;;;	    jz	    short InvArg5
;;;;	    cmp     di,[si.KHandle]
;;;;	    jne     short InvArg5
	mov	di,[si.KHandle]
;;;;
    ;
    ; Quick out the standard tiles. If offset part is != 0, then
    ;	this must be a standard tile alias.
    ;
	cmp	OFF_Alias16,0
	jne	short Done5OK
    ;
    ; Quick out the tile 0 alias
    ;
	mov	bx,SEG_Alias16
	cmp	bx,[si.Tile016AliasSel]
	je	short Done5OK
;;;;
    ;
    ; Search the private alias list for the alias, free it if found.
    ;	If we don't find it return success anyway.
    ;
    ;	We cannot reliably detect invalid aliases here because of the
    ;	fact that we use the standard tiles for lots of aliases. Thus
    ;	this call may succeed when it shouldn't. TOUGH COOKIES!
    ;
	mov	di,[si.PrivAliasList]
SelSCanLp:
	inc	di
	jz	short Done5OK
	dec	di
	cmp	bx,[di.AliasSel]
	je	short ThisOne
	mov	di,[di.NextAlias]
	jmp	short SelSCanLp

ThisOne:
	cmp	OFF_Alias16,0
	jne	short InvArg5

	cCall	FreeSelector,<bx>

	mov	ax,[di.NextAlias]
	mov	cx,[di.PrevAlias]
	inc	cx
	jz	short SetHdA
	dec	cx
	mov	bx,cx
	mov	[bx.NextAlias],ax
	inc	ax
	jz	short FreeAli
	dec	ax
	mov	bx,ax
	mov	[bx.PrevAlias],cx
	jmp	short FreeAli

SetHdA:
	mov	[si.PrivAliasList],ax
	inc	ax
	jz	short FreeAli
	dec	ax
	mov	bx,ax
	mov	[bx.PrevAlias],0FFFFh
FreeAli:
	cCall	LocalHandle,<di>
	mov	di,ax
	cCall	LocalUnlock,<di>
	cCall	LocalFree,<di>
Done5OK:
	xor	ax,ax
	jmp	short Done5

InvArg5:
	mov	ax,WM32_Invalid_Arg
	jmp	short Done5

Callthrough5:

	cCall	[pfnGlobal16PointerFree],<handle,Alias16,flags>

	jmp	short Done5

;*************
;  NO 386 instructions!!!!
;
InvFuncErr5:
	mov	ax,WM32_Invalid_Func
Done5:
cEnd

;*****************************************************************************
;
; Global32CodeAlias(WORD handle, LPWORD AliasPt, WORD flags)
;
; METHOD:
;	If already have a USE32 code alias, return it.
;	else build a USE32 code alias and store it in HandleStr for the object
;
; ENTRY:
;	handle	- Selector of object to alias
;	AliasPt - Pointer to word where code alias will be placed
;	flags	- Currently must be 0
;
; EXIT:
;	AX = 0 is success
;	    AliasPt filled in with code alias selector for object
;	Else AX = error code
;	    AliasPt filled in with 0
;
; USES:
;	C Standard
;
;*****************************************************************************
cProc  Global32CodeAlias,<FAR,PUBLIC>,<si,di>

	ParmW	handle
	ParmD	AliasPt
	ParmW	flags

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check whether we are running in enhanced mode
    ;
	cmp	[Enabled],0
	je	short InvFuncErr6	; MUST BE SHORT!!!!!
;
;*************** 386 instructions now OK ************************
;
    ;
    ; If Porthole, call through to API
    ;
	cmp	[Enabled],2
	je	short Callthrough6
    ;
    ; Validate flags value (check for illegal bits)
    ;
	mov	ax,WM32_Invalid_Flags
	cmp	flags,0
	jne	short Err6
    ;
    ; Validate the handle argument
    ;
	mov	si,handle

	call	GetHandleStr

	jc	short InvArg6

	cCall	GlobalHandle,<[si.ObjSel]>

	mov	di,ax
	or	ax,ax
	jz	short InvArg6
	cmp	di,[si.KHandle]
	jne	short InvArg6
    ;
    ; If we already have a code alias, done
    ;
	mov	ax,[si.Code32AliasSel]
	or	ax,ax
	jnz	short RetCAlias
    ;
    ; Create the alias. Make a data alias, set its D bit and change it
    ;	to CODE.
    ;
	cCall	AllocDStoCSAlias,<handle>

	mov	di,ax
	mov	ax,WM32_Insufficient_Sels
	or	di,di
	jz	short Err6
	lar	eax,edi 		; high 16 bits of edi don't matter
	shr	eax,8
	or	ax,4000h	; Turn on D bit

	cCall	SelectorAccessRights,<di,1,ax>

	mov	[si.Code32AliasSel],di
	mov	ax,di
RetCAlias:
	les	di,AliasPt
	mov	word ptr es:[di],ax
	xor	ax,ax
	jmp	short Done6

InvArg6:
	mov	ax,WM32_Invalid_Arg
	jmp	short Err6

Callthrough6:

	cCall	[pfnGlobal32CodeAlias],<handle,AliasPt,flags>

	jmp	short Done6

;*************
;  NO 386 instructions!!!!
;
InvFuncErr6:
	mov	ax,WM32_Invalid_Func
Err6:
	les	di,AliasPt
	mov	word ptr es:[di],0
Done6:
cEnd

;*****************************************************************************
;
; Global32CodeAliasFree(WORD handle, WORD CAlias, WORD flags)
;
; METHOD:
;	If there is a USE32 code alias free it and mark HandleStr as "no
;	    USE32 code alias"
;
; ENTRY:
;	handle	- Selector of object alias was created for
;	CAlias	- The code alias returned from Global32CodeAlias
;	flags	- Currently must be 0
;
; EXIT:
;	AX = 0 is success
;	Else AX = error code
;
; USES:
;	C Standard
;
;*****************************************************************************
cProc  Global32CodeAliasFree,<FAR,PUBLIC>,<si,di>

	ParmW	handle
	ParmW	CAlias
	ParmW	flags

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check whether we are running in enhanced mode
    ;
	cmp	[Enabled],0
	je	short InvFuncErr7	; MUST BE SHORT!!!!!
;
;*************** 386 instructions now OK ************************
;
    ;
    ; If Porthole, call through to API
    ;
	cmp	[Enabled],2
	je	short Callthrough7
    ;
    ; Validate flags value (check for illegal bits)
    ;
	mov	ax,WM32_Invalid_Flags
	cmp	flags,0
	jne	short Done7
    ;
    ; Validate the handle argument
    ;
	mov	si,handle

	call	GetHandleStr

	jc	short InvArg7

	cCall	GlobalHandle,<[si.ObjSel]>

	mov	di,ax
	or	ax,ax
	jz	short InvArg7
	cmp	di,[si.KHandle]
	jne	short InvArg7
    ;
    ; Check that CAlias argument IS the code alias
    ;
	mov	ax,CAlias
	cmp	ax,[si.Code32AliasSel]
	jne	short InvArg7
    ;
    ; Free the alias
    ;
	xor	ax,ax
	xchg	ax,[si.Code32AliasSel]
    ;
    ; Before we free this selector we need to make its byte limit <= FFFFh
    ;	because otherwise FreeSelector will think it is a tiled selector
    ;	and try to free the tiles (which aren't there).
    ;	We will set the limit to 1. If the selector is byte granular, byte
    ;	limit will be 1, if the selector is page granular, byte limit will
    ;	be 1FFF.
    ;
	mov	eax,1

	cCall	SetSelectorLimit,<CAlias,eax>

	cCall	FreeSelector,<CAlias>

	or	ax,ax
	jz	short Done7
InvArg7:
	mov	ax,WM32_Invalid_Arg
	jmp	short Done7

Callthrough7:

	cCall	[pfnGlobal32CodeAliasFree],<handle,CAlias,flags>

	jmp	short Done7

;*************
;  NO 386 instructions!!!!
;
InvFuncErr7:
	mov	ax,WM32_Invalid_Func
Done7:
cEnd

;*****************************************************************************
;
; GetHandleStr - Locate handle in object data base
;
; ENTRY:
;	SI = Selector of object (handle)
;
; EXIT:
;	Carry Clear
;	    SI -> HandleStr for object
;	Carry Set
;	    Object not in data base
;	    AX = WM32_Invalid_Arg
;
; USES:
;	AX,BX,SI,FLAGS
;
;*****************************************************************************
PUBLIC GetHandleStr

GetHandleStr proc near
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
	mov	ax,WM32_Invalid_Arg
	mov	bx,[HandleList]
SrchLp:
	inc	bx
	stc
	jz	short GHDone
	dec	bx
	cmp	si,[bx.HandSel]
	je	short GHGotHnd
	mov	bx,[bx.NextHnd]
	jmp	short SrchLp

GHGotHnd:
	mov	si,bx
	clc
GHDone:
	ret

GetHandleStr endp

;*****************************************************************************
;
; GetWinMem32Version - Return API version
;
;
; ENTRY:
;	None
;
; EXIT:
;	AH = Major version (currently 1)
;	AL = Minor version (currently 0)
;
; USES:
;	C Standard
;
;*****************************************************************************
cProc  GetWinMem32Version,<FAR,PUBLIC>

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; If Porthole, call through to API
    ;
	cmp	[Enabled],2
	jne	short DoVer

	cCall	[pfnGetWinMem32Version]

	jmp	short VerDone

DoVer:
	mov	ah,01h
	mov	al,01h
VerDone:
cEnd

;*****************************************************************************
;
; WEP - DLL Exit proc, If there are outstanding objects, clean them up.
;
;
; ENTRY:
;	fSysExit word param != 0 if System Exit as opposed to just LIB exit
; EXIT:
;	None
; USES:
;	FLAGS
;
;*****************************************************************************
cProc	Wep,<FAR,PUBLIC>,<si,di>

	ParmW fSysExit
cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check whether we are running in enhanced mode
    ;
	cmp	[Enabled],0
	je	short InvFuncErr8	; MUST BE SHORT!!!!!
;
;*************** 386 instructions now OK ************************
;
FreeLp:
	mov	si,[HandleList]
	inc	si
	jz	short Done8
	dec	si
    ;
    ; NOTE that at WEP time the KHandle object has already been freed by
    ;	KERNEL since it belonged to the app which called us. Therefore
    ;	all that is left for us to clean up is the alias stuff and the
    ;	local handles associated with the object.
    ;
	call	InternalFree

	jmp	short FreeLp

;*************
;  NO 386 instructions!!!!
;
InvFuncErr8:
	mov	ax,WM32_Invalid_Func
Done8:
cEnd

;*****************************************************************************
;
; InitWinMem32 - Library Initialization Routine
;
; METHOD:
;	If in enhanced mode, set Enabled and initialize DLL local heap
;	else, leave enabled set to false.
;
; ENTRY:
;	DI = Module handle of the library
;	CX = Size of local heap
;	DS = Seg addr of library data segment
; EXIT:
;	AX == 0
;	  Init Error
;	AX != 0
;	  OK
; USES:
;	AX, FLAGS
;
;*****************************************************************************
cProc	InitWinMem32,<FAR,PUBLIC,NODATA>,<si,di>

cBegin
    assumes ds,data
    assumes es,nothing
    assumes ss,nothing
;*************
;  NO 386 instructions!!!!
;
    ;
    ; Check that we are running Enhanced Mode. Set Enabled if we are. Also
    ;	initialize the HEAP in my DS.
    ;
	cCall	GetWinFlags

	and	ax,WF_PMODE + WF_ENHANCED
	cmp	ax,WF_PMODE + WF_ENHANCED
	je	short doEnable		; MUST BE SHORT
	jmp	noEnable

;**************
; 386 instructions now OK.
;
doEnable:
	inc	[Enabled]		; INC to 1
    ;
    ; Check if this is actually PORTHOLE we are running under by checking
    ;	if the "KERNEL" exports for these functions exist.
    ;
	mov	bx,dataOffset pszKernelName
	regptr	Libnmpt,ds,bx

	cCall	GetModuleHandle,<Libnmpt>

	or	ax,ax
	jz	ItsWindows
	mov	di,ax			; Kernel module handle to di

	cCall	GetProcAddress,<di,0,ordGetWinMem32Version>

	mov	WORD PTR [pfnGetWinMem32Version], ax
	mov	WORD PTR [pfnGetWinMem32Version+2], dx
	or	ax,dx
	jz	ItsWindowsF

	cCall	GetProcAddress,<di,0,ordGlobal32Alloc>

	mov	WORD PTR [pfnGlobal32Alloc], ax
	mov	WORD PTR [pfnGlobal32Alloc+2], dx
	or	ax,dx
	jz	ItsWindowsF

	cCall	GetProcAddress,<di,0,ordGlobal32Realloc>

	mov	WORD PTR [pfnGlobal32Realloc], ax
	mov	WORD PTR [pfnGlobal32Realloc+2], dx
	or	ax,dx
	jz	short ItsWindowsF

	cCall	GetProcAddress,<di,0,ordGlobal32Free>

	mov	WORD PTR [pfnGlobal32Free], ax
	mov	WORD PTR [pfnGlobal32Free+2], dx
	or	ax,dx
	jz	short ItsWindowsF

	cCall	GetProcAddress,<di,0,ordGlobal16PointerAlloc>

	mov	WORD PTR [pfnGlobal16PointerAlloc], ax
	mov	WORD PTR [pfnGlobal16PointerAlloc+2], dx
	or	ax,dx
	jz	short ItsWindowsF

	cCall	GetProcAddress,<di,0,ordGlobal16PointerFree>

	mov	WORD PTR [pfnGlobal16PointerFree], ax
	mov	WORD PTR [pfnGlobal16PointerFree+2], dx
	or	ax,dx
	jz	short ItsWindowsF

	cCall	GetProcAddress,<di,0,ordGlobal32CodeAlias>

	mov	WORD PTR [pfnGlobal32CodeAlias], ax
	mov	WORD PTR [pfnGlobal32CodeAlias+2], dx
	or	ax,dx
	jz	short ItsWindowsF

	cCall	GetProcAddress,<di,0,ordGlobal32CodeAliasFree>

	mov	WORD PTR [pfnGlobal32CodeAliasFree], ax
	mov	WORD PTR [pfnGlobal32CodeAliasFree+2], dx
	or	ax,dx
	jz	short ItsWindowsF

	inc	[Enabled]		; INC to 2, flag PORTHOLE

	jmp	short noEnable

ItsWindowsF:

ItsWindows:
    ;
    ; Init the heap so we can use local heap routines
    ;
	mov	ax,dataoffset dataend
	add	ax,10h
	mov	dx,ax
	add	dx,4096

	cCall	LocalInit,<ds,ax,dx>

;*************
;  NO 386 instructions!!!!
;
noEnable:
	xor	ax,ax
	inc	ax			; Set non-zero return
cEnd


sEnd	code

	end	InitWinMem32
