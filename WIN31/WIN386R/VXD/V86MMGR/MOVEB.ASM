PAGE	58,132
;******************************************************************************
TITLE	MOVEB - move block emulator
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MOVEB - Move Block code for V86MMGR
;
;   Version:  1.01
;
;   Date:     October 10, 1986
;
;   Author:
;
;******************************************************************************
;
;   CHANGE LOG:
;     DATE     VERSION	   Description
;   --------  --------	  --------------------------------------------------
;   10/10/86  1.00	  From MEMM source
;   05/13/88  1.01	  New parity error handling
;   07/25/88  1.02	  rewrote to use normal selectors VMM_DSEL and PHYS_SEL
;			  instead of modifying the GDT
;   12/12/88  1.03	  Moved to V86MMGR device from VMM
;
;******************************************************************************

	.386p

	INCLUDE VMM.Inc
	INCLUDE opttest.Inc
	INCLUDE Debug.Inc

VxD_DATA_SEG

VxD_DATA_ENDS

;******************************************************************************
;			   C O D E    S E G M E N T
;******************************************************************************

VxD_CODE_SEG

Extrn	V86MMGRMove:near
Extrn	V86MMGR_HMA_Info:near

;******************************************************************************
;
;   Soft_Int_15
;
;   DESCRIPTION:    int 15h hooker to virtualize MoveBlock (func 87h)
;			and Get Extended Memory Size (func 88h)
;
;   ENTRY:	    ebp points to client frame
;		    ebx = VM handle
;		    ds, es -> DGROUP
;
;   EXIT:	    Carry set if handler didn't handle the int
;
;   USES:	    can use anything
;
;==============================================================================

BeginProc Soft_Int_15, PUBLIC, High_Freq

	cmp	[ebp.Client_AH], 87h		; Q: Is this a move block call?
	je	SHORT SI15_Move_Block		;    Y: Do it ourselves
	cmp	[ebp.Client_AH], 88h		; Q: Is this a extended mem sz?
	je	SHORT SI15_ExtMemSize		;    Y: Do it ourselves
	stc					;    N: Reflect to next handler
	ret					; Bye!

;
; NOTE: The move block function doesn't rely on this but the XMS driver does.
;	Better to hook this in one place as it's faster than having two
;	separate hooks.
;
SI15_ExtMemSize:
	mov	[ebp.Client_AX],0		; No extended mem available
	clc					; DON'T chain to next handler
	ret

SI15_Move_Block:
	movzx	esi, [ebp.Client_SI]		; ESI = User's SI
	movzx	ecx, [ebp.Client_ES]		; ECX = ES seg addr
	shl	ecx, 4				; para -> byte
	add	esi, ecx			; ESI -> user's ES:SI

	Assert_VM_Handle ebx

	add	esi, [ebx.CB_High_Linear]	; Bias up to high linear
	movzx	ecx, [ebp.Client_CX]		; ECX = Users CX
	call	Move_Block			; Move block function
	clc					; DON'T chain to next handler
	ret

EndProc Soft_Int_15


;******************************************************************************
;
;   Move_Block - Mimics the 286 ROM function Move Block ( int15h AH=87h ).
;		Move a block of data (copy it) to/from anywhere in
;		24bits of linear address space.  Normally used to move
;		data to/from extended memory (past 1M) since real mode
;		can only address the first meg of memory.
;
;
;	ENTRY	PROTECTED MODE
;		ECX = # of words to move ( max 8000h ).
;		DS,ES -> DGROUP (0)
;		ESI -> descriptor table containing segment descriptors
;			for the source and target memory of the transfer.
;		EBX = VM Handle
;		ebp points to client frame
;
;	EXIT	PROTECTED MODE
;		user's AH = 00 if OK
;		     01 if parity error 	*** currently not checked ***
;		     02 if exception error
;		     03 if gate address bit A20 fails.
;		if no error:
;			ZF and NC in client's flags
;		if error:
;			NZ and CY in client's flags
;
;
;	USES	can use anything
;
;		Descriptor Table Format
;	ES:SI  --->	+-------------------------------+
;			|	Dummy descriptor	|
;			+-------------------------------+
;			|	GDT descriptor		|
;			+-------------------------------+
;			| Source segment descriptor	|
;			+-------------------------------+
;			| Target segment descriptor	|
;			+-------------------------------+
;
;*************************************************************************

MB_GDT	struc		; format of move block descriptor table passed on entry
MG_dummy	dd 2 dup (?)		; dummy descriptor entry
MG_GDT		dd 2 dup (?)		; GDT entry
MG_Source	dd 2 dup (?)		; source segment entry
MG_Target	dd 2 dup (?)		; target segment entry
MB_GDT	ends

SEG_Desc_struc struc
LIMIT		dw	0	; offset of last byte in segment
BASE_LOW	dw	0	; Low 16 bits of 24 bit base address
BASE_HIGH	db	0	; High 8 bits of 24 bit base address
RIGHTS		db	0	; access rights
GD_LIM16	db	0	; Granularity, Default OpSize, & Hi Limit
BASE_XHI	db	0	; High 8 bits of 32 bit base address
SEG_Desc_struc ends

BeginProc Move_Block

	Assert_VM_Handle ebx

	pushfd
	sti				; Enable interrupts
;
; check word count field
;
	cmp	ecx,8000h		;Q: word count too high
	ja	MB_Excp_Error		;  Y: report exception error

;
; check source and target descriptor's lengths against transfer count
;   only need check low word since caller set up a 286 descriptor
;
	mov	eax,ecx
	shl	eax,1			; EAX = # of bytes to transfer(0=>8000h)
	dec	eax			; convert to seg limit type value
					;  ( 0FFFFh => 64K )
    ;
    ; Note that since move block is restricted to motion of only up to
    ;	10000h bytes (64K) we only need to check against the low 16 bits
    ;	of the limit field
    ;
	cmp	ax,[esi.MG_Source.LIMIT] ;Q: source seg limit low ?
	ja	MB_Excp_Error		;   Y: return excp error.

	cmp	ax,[esi.MG_Target.LIMIT] ;Q: tar seg too small ?
	ja	MB_Excp_Error		;   Y: return excp error

;
;   MOVE the BLOCK - dwords
;
;   NOTE that we actually build from 386 descriptor form. We do this
;    for the EISA machines which use the 386 form on INT 15 Block move.
;    This is OK for the 286 form because the high WORD of 286 descriptors
;    is required to be 0 as speced in the 286 processor manual.
;    We ASSUME that the G bit is CLEAR, and high 4 bits of the limit are 0.
;    This is reasonable because the INT 15 block move function is speced as
;    moving at most 64K bytes (8000h words).
;
	mov	dl, [esi.MG_Target.BASE_HIGH]
	mov	dh, [esi.MG_Target.BASE_XHI]
	movzx	edi, dx
	shl	edi, 16
	mov	di, [esi.MG_Target.BASE_LOW]	; edi is base of target
	mov	dl, [esi.MG_Source.BASE_HIGH]
	mov	dh, [esi.MG_Source.BASE_XHI]
	shl	edx, 16
	mov	dx, [esi.MG_Source.BASE_LOW]	; edx is base of source
	mov	esi,edx 			; Source linear to esi

	shl	ecx,1			; Word count to byte count
	cmp	edi,0110000h		; Phys addr???
	jae	short PhysTarget	; Yes...
	mov	eax,edi
	add	eax,ecx
	cmp	eax,0100000h
	jbe	short LowTarget
    ; Know END of move is > 1Meg, start of move is < 1Meg+64k
	cmp	edi,0100000h
	jb	MB_Excp_Error		; Can't Span 1 Meg Point......
    ; Know END of move is > 1Meg, start of move is >= 1Meg, < 1Meg+64k
	call	V86MMGR_HMA_Info
	jc	short PhysTarget
	jnz	MB_Excp_Error		; Bad
	xchg	eax,edi
	add	eax,ecx
	cmp	eax,0110000h
	ja	DEBFAR MB_Excp_Error	; Can't SPAN HMA boundaries
	jmp	short LowTargetSet

PhysTarget:
	push	ecx

	VMMCall _MapPhysToLinear,<edi,ecx,0>
IFDEF DEBUG
	inc	eax
	jnz	short FOOD10
	debug_out "INT 15 MoveBlock _MapPhysToLinear Fail 1"
FOOD10:
	dec	eax
ENDIF

	mov	edi,eax
	pop	ecx
	jmp	short LowTargetSet

LowTarget:
	add	edi,[ebx.CB_High_Linear]
LowTargetSet:
	cmp	esi,0110000h		; Phys addr???
	jae	short PhysSource	; Yes...
	mov	edx,esi
	add	edx,ecx
	cmp	edx,0100000h
	jbe	short LowSource
    ; Know END of move is > 1Meg, start of move is < 1Meg+64k
	cmp	esi,0100000h
	jb	short MB_Excp_Error	; Can't Span 1 Meg Point......
    ; Know END of move is > 1Meg, start of move is >= 1Meg, < 1Meg+64k
	call	V86MMGR_HMA_Info
	jc	short PhysSource
	jnz	short MB_Excp_Error	; Bad
	cmp	edx,0110000h
	ja	short MB_Excp_Error	; Can't SPAN HMA boundaries
	mov	esi,eax
	jmp	short LowSourceSet

PhysSource:
	push	ecx

	VMMCall _MapPhysToLinear,<esi,ecx,0>
IFDEF DEBUG
	inc	eax
	jnz	short FOOD20
	debug_out "INT 15 MoveBlock _MapPhysToLinear Fail 2"
FOOD20:
	dec	eax
ENDIF

	mov	esi,eax
	pop	ecx
	jmp	short LowSourceSet

LowSource:
	add	esi,[ebx.CB_High_Linear]
LowSourceSet:

	cCall	V86MMGRMove,<edi,ds,esi,ds,ecx>

	mov	[ebp.Client_AH], 0		    ; OK
	setflag [ebp.Client_Flags],ZF_Mask	    ; ZR
	clrflag [ebp.Client_Flags],CF_Mask	    ; NC
Move_Block_Done:
	popfd
	ret

;
;   Error reporting
;
MB_Excp_Error:
	mov	[ebp.Client_AH], 2		    ; Exception error
	clrflag [ebp.Client_Flags],ZF_Mask	    ; NZ
	setflag [ebp.Client_Flags],CF_Mask	    ; CY
	jmp	short Move_Block_Done

EndProc Move_Block


VxD_CODE_ENDS

	END
