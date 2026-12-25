PAGE 58,132
;******************************************************************************
TITLE VPICDAPI.ASM -- API Handler for Ring 0 Interrupt Handlers
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	VPICDAPI.ASM -- API Handler for Ring 0 Interrupt Handlers
;
;   Version:	1.00
;
;   Date:	14-Nov-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   14-Nov-1990 RAL
;
;==============================================================================

	.386p



;******************************************************************************
;			      I N C L U D E S
;******************************************************************************


	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE VPICD.Inc
	INCLUDE VPICDLOC.Inc
	INCLUDE BIMODINT.Inc
	INCLUDE OptTest.Inc
	.LIST

;******************************************************************************
;******************************************************************************


VxD_DATA_SEG

	EXTRN	VPICD_Phys_IMR:WORD
	EXTRN	VPICD_Phys_ISR:WORD

VPICD_Jump_Flat_Addr LABEL FWORD
VPICD_Jump_Flat_Offset	dd	OFFSET32 VPICD_API_Jump_Flat
VPICD_Jump_Flat_CS	dw	?


VPICD_16Bit_Callable_Adr label dword
			dw	0
VPICD_16Bit_Callable_CS dw	?

VPICD_16Bit_Iret_Adr	label dword
			dw	0
VPICD_16Bit_Iret_CS	dw	?

VPICD_API_IRQ_Descriptor VPICD_IRQ_Descriptor <,VPICD_Opt_Can_Share, \
					       OFFSET32 VPICD_Common_API_Int>

VxD_DATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   VPICD_API_Init
;
;   DESCRIPTION:
;	This procedure is called during Sys_Critical_Init.  It creates
;	GDT descriptors to point to various entry points in this module
;
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VPICD_API_Init

	mov	[VPICD_Jump_Flat_CS], cs

	VMMcall _BuildDescriptorDWORDs, <<OFFSET32 VPICD_API_Call_From_Use16>, 1000h, Code_Type, D_DEF32, BDDExplicitDPL>
	VMMcall _Allocate_GDT_Selector, <edx, eax, 0>
	mov	[VPICD_16Bit_Callable_CS], ax

	VMMcall _BuildDescriptorDWORDs, <<OFFSET32 VPICD_API_Iret_From_Use16>, 1000h, Code_Type, D_DEF32, BDDExplicitDPL>
	VMMcall _Allocate_GDT_Selector, <edx, eax, 0>
	mov	[VPICD_16Bit_Iret_CS], ax

	clc
	ret

EndProc VPICD_API_Init

VxD_ICODE_ENDS

VxD_CODE_SEG

;******************************************************************************
;
;   VPICD_API
;
;   DESCRIPTION:
;	This procedure is called whenever an application program calls the
;	VPICD API entry point from either V86 or protected mode.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VPICD_API

	mov	eax, [ebp.Client_EAX]
	test	eax, eax
	jz	VPICD_API_Get_Version
	%OUT Support more stuff!!!
	cmp	ax, VPICD_Install_Handler
	je	short VPICD_API_Install_Handler
	cmp	ax, VPICD_Remove_Handler
	jne	VPICD_API_Return_Error

;
;   Remove an interrupt handler
;
	Client_Ptr_Flat esi, es, di
	mov	eax, [esi.BIS_Reserved1]	; get IRQ handle from BIS

	VxDcall VPICD_Force_Default_Behavior

;
; free allocated GDT selectors
;
	xor	eax, eax
	xchg	ax, [esi.BIS_Super_Mode_CS]
	VMMCall _Free_GDT_Selector, <eax, 0>
	xor	eax, eax
	xchg	ax, [esi.BIS_Super_Mode_DS]
	VMMCall _Free_GDT_Selector, <eax, 0>

	movzx	ebx, [esi.BIS_Descriptor_Count]
	test	ebx, ebx
	jz	SHORT rh_no_extra_selectors
	lea	edi, [esi.BIS_Sel_Table]
rh_free_extra_sels:
	xor	eax, eax
	xchg	ax, [edi.EBIS_Super_Mode_Sel]
	VMMCall _Free_GDT_Selector, <eax, 0>
	add	edi, SIZE EBIS_Sel_Struc
	dec	ebx
	jnz	rh_free_extra_sels
rh_no_extra_selectors:

	jmp	VPICD_API_Return_Success


VPICD_API_Install_Handler:
;
;   Install a new interrupt handler
;

	Client_Ptr_Flat esi, es, di

	mov	edi, OFFSET32 VPICD_API_IRQ_Descriptor
	mov	ax, [esi.BIS_IRQ_Number]
	mov	[edi.VID_IRQ_Number], ax

	VxDcall VPICD_Virtualize_IRQ
	jc	VPICD_API_Return_Error

	mov	[esi.BIS_Reserved1], eax	    ; save IRQ handle in BIS
	movzx	ecx, [ebp.Client_DI]		    ; save client's ES:DI ptr
	mov	word ptr [esi.BIS_Reserved2], cx    ;	to BIS in the BIS
	movzx	ecx, [ebp.Client_ES]
	mov	word ptr [esi.BIS_Reserved2+2], cx
	mov	[eax.SIRQ_BIH_Addr], esi	    ; save BIS ptr in IRQ struc

	mov	eax, [VPICD_16Bit_Callable_Adr]
	mov	[esi.BIS_Super_Mode_API], eax

	movzx	eax, [esi.BIS_User_Mode_CS]
	mov	ecx, eax
	call	VPICD_API_Convert_LDT_To_GDT
	or	eax, eax
	jz	short APII_failed_CS
	mov	[esi.BIS_Super_Mode_CS], ax
	cmp	cx, [ebp.Client_ES]		;Q: BIS in client's CS?
	jne	short APII_notcs		;   N:
	mov	word ptr [esi.BIS_Reserved2+2], ax ;Y: save alias
APII_notcs:

	movzx	eax, [esi.BIS_User_Mode_DS]
	mov	ecx, eax
	call	VPICD_API_Convert_LDT_To_GDT
	or	eax, eax
	jz	short APII_failed_DS
	mov	[esi.BIS_Super_Mode_DS], ax
	cmp	cx, [ebp.Client_ES]		;Q: BIS in client's DS?
	jne	short APII_notds		;   N:
	mov	word ptr [esi.BIS_Reserved2+2], ax ;Y: save alias
APII_notds:

;
; allocate extra selectors, if needed
;
	movzx	ecx, [esi.BIS_Descriptor_Count]
	jecxz	short APII_no_extra_sels

	lea	edi, [esi.BIS_Sel_Table]
APII_alloc_sels:
	movzx	eax, [edi.EBIS_User_Mode_Sel]
	call	VPICD_API_Convert_LDT_To_GDT
	or	eax, eax
	jz	short APII_failed_extra
	mov	[edi.EBIS_Super_Mode_Sel], ax
	add	edi, SIZE EBIS_Sel_Struc
	loop	APII_alloc_sels
APII_no_extra_sels:


	%OUT ONLY WORKS FOR PM INTS NOW
	%OUT Call control proc to say "IM ALIVE"

	jmp	short VPICD_API_Return_Success


VPICD_API_Get_Version:
	mov	[ebp.Client_AX], VPICD_Major_Ver*100h + VPICD_Minor_Ver

VPICD_API_Return_Success:
	ClrFlag [ebp.Client_Flags], CF_Mask
	ret

IFDEF DEBUG
APII_failed_CS:
	Debug_Out "VPICD: Failed to allocate GDT selector for PM's CS"
	jmp	short APII_free_IRQ

APII_failed_DS:
	Debug_Out "VPICD: Failed to allocate GDT selector for PM's DS"
	jmp	short APII_free_CS
ENDIF

APII_failed_extra:
	Debug_Out 'VPICD: Failed to allocate all the requested extra selectors'
%OUT very odd case - if we can't alloc GDT selectors, we're probably going to
%OUT die anyway, so let's not bother to try to free any extra we might have gotten

IFNDEF DEBUG
APII_failed_DS:
ENDIF
APII_free_CS:
	xor	eax, eax
	xchg	ax, [esi.BIS_Super_Mode_CS]
	VMMCall _Free_GDT_Selector, <eax, 0>

IFNDEF DEBUG
APII_failed_CS:
ENDIF
APII_free_IRQ:
	mov	eax, [esi.BIS_Reserved1]	; get IRQ handle from BIS
	VxDcall VPICD_Force_Default_Behavior

VPICD_API_Return_Error:
	SetFlag [ebp.Client_Flags], CF_Mask
	ret

EndProc VPICD_API


;******************************************************************************
;
;   VPICD_API_Convert_LDT_To_GDT
;
;   DESCRIPTION:
;
;   ENTRY:	    AX = LDT selector
;
;   EXIT:	    AX = GDT alias of LDT selector
;
;   USES:	    EAX, Flags
;
;==============================================================================

BeginProc VPICD_API_Convert_LDT_To_GDT

	Assert_Cur_VM_Handle ebx

	push	ecx
	push	edx
	VMMcall _GetDescriptor, <eax, ebx, 0>
	test	dh, D_CODE
	jz	short cvt_not_code
	and	dh, NOT D_DPL3
cvt_not_code:
	ror	eax, 16
	rol	edx, 8
	mov	cl, dh
	mov	ch, dl
	shl	ecx, 16
	mov	cx, ax			; ecx = base
	cmp	ecx, 10ffffh		;Q: low address?
	ja	short cvt_high
	add	ecx, [ebx.CB_High_Linear]
cvt_high:
	mov	ax, cx
	shr	ecx, 16
	mov	dh, cl
	mov	dl, ch
	ror	edx, 8
	rol	eax, 16
	VMMcall _Allocate_GDT_Selector, <edx, eax, 0>
	pop	edx
	pop	ecx
	ret

EndProc VPICD_API_Convert_LDT_To_GDT


;******************************************************************************
;
;   VPICD_Common_API_Int
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = SIRQ handle
;	EBX = Current VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VPICD_Common_API_Int

	mov	esi, [eax.SIRQ_BIH_Addr]
	mov	ecx, [ebx.CB_VMID]
	mov	[esi.BIS_VM_ID], cx
	mov	[esi.BIS_Mode], 4
	%OUT Equates for mode

;
; convert 32-bit near return addr to far return for getting back to flat
; 32-bit code when the RETF is executed at VPICD_API_Iret_From_Use16
;
	pop	ecx		; pop return address
	push	cs
	push	ecx

	push	eax		; save some things across call
	push	ebx
	push	esi
	push	es
	push	ds
;
; push 16-bit far return addr which points to VPICD_API_Iret_From_Use16 to
; get from 16-bit user code to VPICD 32-bit code which will do a far ret
; to get back to the caller of this routine in flat 32-bit code
;
	push	[VPICD_16Bit_Iret_Adr]
;
; push 32-bit far return addr to get down to 16-bit user code
;
	movzx	ecx, [esi.BIS_Super_Mode_CS]
	push	ecx
	movzx	ecx, [esi.BIS_Entry]
	push	ecx
	mov	di, word ptr [esi.BIS_Reserved2]
	mov	es, word ptr [esi.BIS_Reserved2+2]
	retf

VPICD_API_Iret_From_Use16:
	pop	ds
	pop	es
	pop	esi
	pop	ebx
	pop	eax
	mov	[esi.BIS_Mode], 0
	retf

EndProc VPICD_Common_API_Int


;******************************************************************************
;
;   VPICD_API_Call_From_Use16
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================


VxD_DATA_SEG

VPICD_BIH_API_Table LABEL DWORD
	dd	OFFSET32 VPICD_BIH_EOI
	dd	OFFSET32 VPICD_BIH_Mask
	dd	OFFSET32 VPICD_BIH_Unmask
	dd	OFFSET32 VPICD_BIH_Get_Mask
	dd	OFFSET32 VPICD_BIH_Get_IRR
	dd	OFFSET32 VPICD_BIH_Get_ISR
	dd	OFFSET32 VPICD_BIH_Call_Back_PM

VxD_DATA_ENDS


BeginProc VPICD_API_Call_From_Use16, High_Freq, No_Log

	push	ebp
	mov	ebp, esp
	and	esp, NOT 11b
	push	ds
	push	es
	pushad

	movzx	ecx, ax
	mov	eax, es:[di.BIS_Reserved1]

	mov	dx, ss
	mov	ds, dx
	mov	es, dx

	jmp	FWORD PTR [VPICD_Jump_Flat_Addr]

;
;   Hoooorrrraaayy!!! Back in the real world!
;
VPICD_API_Jump_Flat:
	mov	ebp, esp

	cmp	cx, BIH_API_Call_Back
	ja	SHORT VPICD_C16_Exit
	call	VPICD_BIH_API_Table[ecx*4]

VPICD_C16_Exit:
	popad
	pop	es
	pop	ds
	mov	esp, ebp
	pop	ebp

	db	66h				; Operand size override!
	retf


EndProc VPICD_API_Call_From_Use16


;==============================================================================

BeginProc VPICD_BIH_EOI, High_Freq

	VxDjmp	VPICD_Phys_EOI

EndProc VPICD_BIH_EOI


;==============================================================================


BeginProc VPICD_BIH_Mask, High_Freq

	VxDjmp	VPICD_Physically_Mask

EndProc VPICD_BIH_Mask


;==============================================================================

BeginProc VPICD_BIH_Unmask, High_Freq

	VxDjmp	VPICD_Physically_Unmask

EndProc VPICD_BIH_Unmask



;==============================================================================

BeginProc VPICD_BIH_Get_Mask, High_Freq

	mov	bx, [VPICD_Phys_IMR]

VPICD_BHI_Test_Bit:
	mov	eax, [eax.SIRQ_Real_Handle]
	mov	eax, [eax.IRQ_Number]		; EAX = IRQ number
	bt	bx, ax
	ret

EndProc VPICD_BIH_Get_Mask


;==============================================================================

BeginProc VPICD_BIH_Get_IRR, High_Freq

	VxDjmp	VPICD_Test_Phys_Request

EndProc VPICD_BIH_Get_IRR


;==============================================================================

BeginProc VPICD_BIH_Get_ISR, High_Freq

	mov	bx, [VPICD_Phys_ISR]
	jmp	VPICD_BHI_Test_Bit

EndProc VPICD_BIH_Get_ISR


;==============================================================================

BeginProc VPICD_BIH_Call_Back_PM, High_Freq

	mov	esi, OFFSET32 VPICD_BHI_Call_PM_Event

VPICD_BHI_Call_Back_Common:
	mov	edi, [ebp.Pushad_ECX]
	shl	edi, 16
	mov	di, WORD PTR [ebp.Pushad_EDX]
	mov	edx, [eax.SIRQ_BIH_Addr]
	mov	[edx.BIS_Reserved3], edi	; save call back addr
	movzx	eax, WORD PTR [ebp.Pushad_EBX]
	VMMcall Get_Sys_VM_Handle

VPICD_BH_CB_Find_VM_Loop:
	cmp	eax, [ebx.CB_VMID]
	je	SHORT VPICD_BHI_CB_Found_VM_Handle
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Sys_VM_Handle
	jne	VPICD_BH_CB_Find_VM_Loop
	Debug_Out "Invalid VM ID passed to VPICD Call Back function from ring 0 int handler"
	ret


VPICD_BHI_CB_Found_VM_Handle:
	%OUT EQUATES!!!!!
	movzx	ecx, WORD PTR [ebp.Pushad_ESI]
	mov	eax, Time_Critical_Boost
	cmp	ecx, 3
	jae	SHORT VPICD_BIH_CB_Get_Addr
	mov	eax, High_Pri_Device_Boost
	cmp	ecx, 2
	je	SHORT VPICD_BIH_CB_Get_Addr
	mov	eax, Low_Pri_Device_Boost
	cmp	ecx, 1
	je	SHORT VPICD_BIH_CB_Get_Addr
	mov	eax, ecx

VPICD_BIH_CB_Get_Addr:
	mov	ecx, PEF_Wait_For_STI OR PEF_Always_Sched

	VMMjmp	Call_Priority_VM_Event

EndProc VPICD_BIH_Call_Back_PM

;******************************************************************************


BeginProc VPICD_BHI_Call_PM_Event

	test	[ebx.CB_VM_Status], VMStat_Idle
	jz	SHORT VPICD_BHI_Not_Idle
	VMMcall Wake_Up_VM
VPICD_BHI_Not_Idle:

	Push_Client_State
	VMMcall Begin_Nest_Exec
VPICD_BHI_Call_Event_Common:
	mov	edi, edx
	mov	cx, word ptr [edi.BIS_Reserved2]
	mov	[ebp.Client_DI], cx
	mov	cx, word ptr [edi.BIS_Reserved2+2]
	mov	[ebp.Client_ES], cx
	movzx	edx, word ptr [edi.BIS_Reserved3]
	movzx	ecx, word ptr [edi.BIS_Reserved3+2]
	VMMcall Simulate_Far_Call
	VMMcall Resume_Exec
	VMMcall End_Nest_Exec
	Pop_Client_State
	VMMjmp	Enable_VM_Ints

EndProc VPICD_BHI_Call_PM_Event


VxD_CODE_ENDS


	END
