PAGE 58,132
;******************************************************************************
TITLE VPICSERV.ASM - Service procedures for Virtual PIC Device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	VPICSERV.ASM - Service procedures for Virtual PIC Device
;
;   Version:	1.00
;
;   Date:	10-Aug-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   10-Aug-1989 RAL Broken up from VPICD.ASM
;   03-Dec-1989 RAL Device requests are maintained on a per-VM basis
;   11-Dec-1990 RAL Speed improvements to Get_Status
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
	.LIST

;******************************************************************************
;		   E X T E R N A L   D E C L A R A T I O N S
;******************************************************************************

VxD_LOCKED_CODE_SEG

EXTRN VPICD_State_Change_Event:NEAR
EXTRN Default_INT:NEAR
EXTRN Default_Shared_EOI:NEAR
EXTRN Default_Shared_IRET:NEAR
EXTRN Def_Int_Share_Error:NEAR

IFDEF DEBUG
EXTRN VPICD_Bad_IRQ_Handle:NEAR
ENDIF

VxD_LOCKED_CODE_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_DATA_SEG

EXTRN VPICD_Phys_IMR:WORD
EXTRN VPICD_Phys_ISR:WORD
EXTRN VPICD_Inst_Swap_Mask:WORD
EXTRN VPICD_Hardware_IRR:WORD
EXTRN VPICD_Def_IMR:WORD
EXTRN VPICD_Hw_Int_Filter:DWORD
EXTRN VPICD_Priority_XRef:DWORD
EXTRN VPICD_IRQ_Convert:DWORD
EXTRN VPICD_CB_Offset:DWORD
EXTRN VIRQ_0:DWORD
EXTRN VIRQ_15:DWORD
EXTRN VPICD_SIRQ_Alloc_List:DWORD

VxD_LOCKED_DATA_ENDS


;******************************************************************************
;		      E X P O R T E D	S E R V I C E S
;******************************************************************************

VxD_LOCKED_CODE_SEG

BeginDoc
;******************************************************************************
;
;   VPICD_Get_Version
;
;   DESCRIPTION:
;	This service returns the VPICD major and minor version numbers.
;
;   ENTRY:
;	None
;
;   EXIT:
;	AH = Major version
;	AL = Minor version
;	EBX = Flags
;	    Bit 0 = 1 - Master/Slave PC/AT type configuration
;		    0 - PC/XT type single PIC configuration
;	    Other bits reserved for future versions.
;	ECX = Maximum IRQ supported (07h or 0Fh)
;	Carry flag clear
;
;   USES:
;	EAX, EBX, ECX, Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Get_Version, Service

	mov	eax, VPICD_Major_Ver*100h + VPICD_Minor_Ver
	mov	ecx, PIC_Last_IRQ
IFDEF PCXT
	xor	ebx, ebx
ELSE
	mov	ebx, 01b
ENDIF
	clc
	ret

EndProc VPICD_Get_Version


BeginDoc
;******************************************************************************
;
;   VPICD_Virtualize_IRQ
;
;   DESCRIPTION:
;	THIS IS NOT AN ASYNC SERVICE
;
;	This service is used to gain access to specified virtual Interrupt
;	ReQuest.  The caller passes this procedure a pointer to the IRQ
;	descriptor (structure declared in VPICD.INC) which specifies:
;	    IRQ number (required)
;	    Options
;	    Hardware interrupt handler (required)
;	    Virtual interrupt handler
;	    Virtual EOI handler
;	    Virtual mask change handler
;	    Virtual IRET handler
;	    Virtual IRET time-out (0 for no time-out)
;
;	For more information on the various options and parameters to this
;	service please refer to the DDK documention under the "hardware
;	interrupts" section.
;
;	When this service returns, if carry is set then the IRQ could not
;	be virtualized, otherwise EAX contains an IRQ handle.  This handle
;	is used for all subsequent communication with VPICD.
;
;	If every device that virtualizes the IRQ has the "Can_Share" option set
;	then the IRQ can be shared by up to 32 devices.
;
;
;   ENTRY:
;	EDI -> VPICD_IRQ_Descriptor
;
;   EXIT:
;	If carry clear then
;	    EAX = IRQ Handle
;	else
;	    Error -- Handle already allocated or invalid IRQ #
;
;   USES:
;	EAX, Flags
;
;------------------------------------------------------------------------------
EndDoc

BeginProc VPICD_Virtualize_IRQ, Service

	pushfd
	cli
	pushad

	movzx	ecx, [edi.VID_IRQ_Number]	; ECX = IRQ #
	cmp	ecx, PIC_Last_IRQ		; Q: Valid IRQ?
	ja	VPICD_VI_Error			;    N: Return error

	mov	esi, VPICD_IRQ_Convert[ecx*4]	    ; ESI = IRQ handle
	test	[esi.IRQ_Flags], IRQF_Virtualized   ; Q: Virtualized already?
	jz	SHORT VPICD_VI_First_Virt	    ;	 N: No problem
	test	[esi.IRQ_Flags], IRQF_Shared
	jz	VPICD_VI_Error
	test	[edi.VID_Options], VPICD_Opt_Can_Share	; Q: Can device share?
	jz	VPICD_VI_Error				;    N: Error

;
;   Allocate a new Shared IRQ Handle for this IRQ.
;
VPICD_VI_Alloc_Another_SIRQ:
	mov	ebx, [esi.IRQ_Device_List]	; EBX -> First shared IRQ
	mov	ebx, [ebx.SIRQ_Device_Mask]	; EBX = Device mask
	shl	ebx, 1				; Q: Out of masks (> 32)?
	jc	VPICD_VI_Error			;    Y: Error - Can't virt
						;    N: EBX = Our mask
	push	esi
	mov	esi, [VPICD_SIRQ_Alloc_List]	; ESI -> List to alloc from
	VMMcall List_Allocate			; Q: Did we get the memory?
	pop	esi
	jc	VPICD_VI_Error			; N: Error!
						;    Y: Everything OK
	mov	[eax.SIRQ_Real_Handle], esi
	mov	edx, eax
	xchg	edx, [esi.IRQ_Device_List]
	mov	[eax.SIRQ_Next_Device], edx
	mov	[eax.SIRQ_Device_Mask], ebx
	jmp	SHORT VPICD_VI_Set_Time_Out

;
;   This is the first time this IRQ has been virtualized.
;
VPICD_VI_First_Virt:
	mov	bx, [edi.VID_Options]
	.ERRNZ VPICD_Opt_Can_Share - IRQF_Shared
	and	bx, (VPICD_Opt_Read_Hw_IRR OR VPICD_Opt_Can_Share)
	or	bx, IRQF_Virtualized+IRQF_Auto_Masking
	mov	[esi.IRQ_Flags], bx
	mov	eax, [esi.IRQ_Device_List]	; EAX -> Default int IRQ handle

	test	bx, VPICD_Opt_Can_Share 	; Q: Can this IRQ be shared?
	jz	SHORT VPICD_VI_Cant_Share	;    N: No default handlers!

;
;   This IRQ can be shared.  Set up the default interrupt handlers.  We need
;   to set the default interrupt handler in case this is IRQ9 so that it won't
;   point to the automatic ownership detection code anymore.  If the IRQ is
;   global then the default interrupt code will continue to function.  If
;   it is not then hardware interrupts will be treated as errors and all
;   EOIs and IRETs will be ignored.
;
	xor	ecx, ecx
	mov	[eax.SIRQ_Mask_Proc], ecx	; No default mask proc anymore
	mov	[eax.SIRQ_Hw_Int_Proc], OFFSET32 Default_Int
	mov	[eax.SIRQ_EOI_Proc], OFFSET32 Default_Shared_EOI
	mov	[eax.SIRQ_IRET_Proc], OFFSET32 Default_Shared_IRET
	cmp	[esi.IRQ_Owner], DI_Global	; Q: Globally owned?
	je	VPICD_VI_Alloc_Another_SIRQ	;    Y: Keep default stuff
	mov	[eax.SIRQ_EOI_Proc], ecx	;    N: Disable default stuff
	mov	[eax.SIRQ_IRET_Proc], ecx
	mov	[eax.SIRQ_Hw_Int_Proc], OFFSET32 Def_Int_Share_Error
	push	ebx
	mov	ebx, [esi.IRQ_Owner]
	cmp	ebx, DI_Not_Owned
	je	SHORT VPICD_VI_Req_Clear
	Trace_Out "VPICD INFO:  Default int request on local shareable IRQ #EAX being reset"
	VxDcall VPICD_Clear_Int_Request 	; Clear any request for IRQ
VPICD_VI_Req_Clear:
	pop	ebx
	jmp	VPICD_VI_Alloc_Another_SIRQ

;
;   This IRQ can not be shared.  Slam the new stuff over the default SIRQ info.
;
VPICD_VI_Cant_Share:
	mov	[esi.IRQ_IRET_Time_Out], 0	; Set to 0 so will always reset

;
;   Set the time-out to the largest value seen so far
;
VPICD_VI_Set_Time_Out:
	mov	ecx, [edi.VID_IRET_Time_Out]
	cmp	ecx, [esi.IRQ_IRET_Time_Out]
	jb	SHORT VPICD_VI_Fill_SIRQ
	mov	[esi.IRQ_IRET_Time_Out], ecx

;
;   A little paranoia code for the copy code below.  This makes sure that
;   the SIRQ and VID structures are identical for the fields that will be
;   copied.
;
	VPIC_Struc_Off=VID_Hw_Int_Proc-SIRQ_Hw_Int_Proc
	.ERRNZ VID_Virt_Int_Proc - SIRQ_Virt_Int_Proc - VPIC_Struc_Off
	.ERRNZ VID_EOI_Proc - SIRQ_EOI_Proc - VPIC_Struc_Off
	.ERRNZ VID_Mask_Change_Proc - SIRQ_Mask_Proc - VPIC_Struc_Off
	.ERRNZ VID_Iret_Proc - SIRQ_Iret_Proc - VPIC_Struc_Off
;
;   Copy the data from the IRQ descriptor into the IRQ handle
;
VPICD_VI_Fill_SIRQ:
	lea	esi, [edi.VID_Hw_Int_Proc]
	lea	edi, [eax.SIRQ_Hw_Int_Proc]
	mov	ecx, (VID_IRET_Proc-VID_Hw_Int_Proc)/4 + 1
	cld
	rep movsd

	mov	[esp.Pushad_EAX], eax
	popad
	popfd
	clc
	ret

VPICD_VI_Error:
	popad
	popfd
	stc
	ret

EndProc VPICD_Virtualize_IRQ


BeginDoc
;******************************************************************************
;
;   VPICD_Set_Int_Request
;
;   DESCRIPTION:
;	This service will set the virtual interrupt request for the specified
;	IRQ and VM.  It may cause an interrupt to be simulated immediately but
;	in many cases, the interrupt will be NOT be simulated until a later
;	point in time.	The interrupt will not be simulated immediately if:
;
;	    The virtual machine has interrupts disabled
;	    The virtual machine has masked the IRQ
;	    A higher priority virtual IRQ is in service
;	    It is not possible to run the specified VM (it is suspended, etc)
;	    There are several other reasons the interrupt may be postponed
;
;	However, since the interrupt MAY be simulated immediately, virtual
;	devices that have a virtual interrupt handler must be able to handle
;	the case when their virtual interrupt procedure is called BEFORE this
;	service returns.
;
;	Setting an interrupt request in not a guarantee that the interrupt will
;	ever be simulated.  For example, if the VM has masked the interrupt and
;	never unmasks it, the interrupt will never be simulated.  Also, a call
;	to VPICD_Clear_Int_Request that is made before the virtual interrupt
;	is simulated will prevent the interrupt simulation.
;
;	It is important to keep in mind that VPICD simulates a level triggered
;	PIC.  This means that once a virtual EOI occurs, another interrupt will
;	be simultated immediately unless the virtual interrupt request is
;	cleared.
;
;   ENTRY:
;	EAX = IRQ handle
;	EBX = VM handle
;
;   EXIT:
;	Virtual IRQ request is set
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Set_Int_Request, High_Freq, Async_Service

	Assert_IRQ_Handle eax			    ; Debugging
	Assert_VM_Handle  ebx

	push	edx
	push	esi
	pushfd
	cli

	mov	esi, ebx			    ; ESI = VM handle
	add	esi, [VPICD_CB_Offset]		    ; ESI -> VM's CB structure

	mov	edx, [eax.SIRQ_Real_Handle]
	mov	edx, [edx.IRQ_Number]

	push	eax
	mov	eax, [eax.SIRQ_Device_Mask]
	or	[esi.VM_PIC_Dev_Requests][edx*4], eax
	pop	eax

	bts	[esi.VM_PIC_IRR], dx
	jc	SHORT VPICD_SIR_Done

	cmp	[esi.VM_PIC_SC_Handle], 0	    ; Q: Pending state change?
	jne	SHORT VPICD_SIR_Done		    ;	 Y: Don't need another
	cmp	[esi.VM_PIC_Int_Sched], TRUE	    ; Q: Interrupt already sched?
	je	SHORT VPICD_SIR_Done		    ;	 Y: Nothing to do
						    ;	 N: Set up event
	mov	edx, ebx			    ; Ref data = VM handle
	push	esi				    ; Save for after call
	mov	esi, OFFSET32 VPICD_State_Change_Event; Call this procedure
	VMMcall Schedule_Global_Event		    ; Do it as soon a possible
	pop	edx				    ; EDX -> Per VM PIC data
	mov	[edx.VM_PIC_SC_Handle], esi	    ; Save handle so can cancel

VPICD_SIR_Done:
	popfd
	pop	esi
	pop	edx
	ret

EndProc VPICD_Set_Int_Request


BeginDoc
;******************************************************************************
;
;   VPICD_Clear_Int_Request
;
;   DESCRIPTION:
;	This service resets an IRQ request that was previously set by a call
;	to VPICD_Set_Int_Request.  If the IRQ is being shared with another
;	device then this service may not reset the virtual request if another
;	device has also set the virtual IRQ.  However, the request will be
;	cleared when all devices that have called "Set_Int_Request" call
;	this service.
;
;   ENTRY:
;	EAX = IRQ handle
;	EBX = VM handle
;
;   EXIT:
;	Virtual IRQ request is cleared
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Clear_Int_Request, High_Freq, Async_Service

	Assert_IRQ_Handle eax			    ; Debugging
	Assert_VM_Handle  ebx

	push	edx
	push	esi
	pushfd
	cli

	mov	esi, ebx			    ; ESI = VM handle
	add	esi, [VPICD_CB_Offset]		    ; ESI -> VM's CB structure

	mov	edx, [eax.SIRQ_Real_Handle]
	mov	edx, [edx.IRQ_Number]

	push	eax
	mov	eax, [eax.SIRQ_Device_Mask]
	not	eax
	and	[esi.VM_PIC_Dev_Requests][edx*4], eax
	pop	eax
	jnz	SHORT VPICD_CIR_Done

	btr	[esi.VM_PIC_IRR], dx
	jnc	SHORT VPICD_CIR_Done

	cmp	[esi.VM_PIC_SC_Handle], 0	    ; Q: Pending state change?
	jne	SHORT VPICD_CIR_Done		    ;	 Y: Don't need another
	cmp	[esi.VM_PIC_Int_Sched], TRUE	    ; Q: Interrupt already sched?
	je	SHORT VPICD_CIR_Done		    ;	 Y: Nothing to do
						    ;	 N: Set up event
	mov	edx, ebx			    ; Ref data = VM handle
	push	esi				    ; Save for after call
	mov	esi, OFFSET32 VPICD_State_Change_Event; Call this procedure
	VMMcall Schedule_Global_Event		    ; Do it as soon a possible
	pop	edx				    ; EDX -> Per VM PIC data
	mov	[edx.VM_PIC_SC_Handle], esi	    ; Save handle so can cancel

VPICD_CIR_Done:
	popfd
	pop	esi
	pop	edx
	ret

EndProc VPICD_Clear_Int_Request


BeginDoc
;******************************************************************************
;
;   VPICD_Get_Complete_Status
;   VPICD_Get_Status
;
;   DESCRIPTION:
;	These services return the status of a virtual IRQ for a specified VM.
;	The status returned in ECX is defined by equates in the VPICD.INC
;	include file.  VPICD_Get_Status will only return the In_Service and
;	IRET_Pending status bits.  VPICD_Get_Complete_Status will return with
;	all status bits defined.  The shorter version is supplied because it
;	is much faster and the status returned contains the most commonly used
;	information.
;
;
;   ENTRY:
;	EAX = IRQ handle
;	EBX = VM handle
;
;   EXIT:
;	ECX = Status flags (equates provided in VPICD.INC):
;		BIT MEANING
;		--- --------------------------------------------------
;		0=1 A virtual IRET is pending	    (Get_Status returns only)
;		1=1 The IRQ is virtually in service (the first two status flags)
;		2=1 The IRQ is physically masked
;		3=1 The IRQ is physically in service
;		4=1 VM has masked the IRQ
;		5=1 The virtual interrupt request set for VM (any VxD)
;		6=1 Physical interrupt request is set
;		7=1 The calling VxD's virtual interrupt request is set
;
;   USES:
;	ECX, Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Get_Complete_Status, High_Freq, Async_Service

	Assert_IRQ_Handle eax			; Debugging
	Assert_VM_Handle  ebx

	push	eax
	push	ebx

	add	ebx, [VPICD_CB_Offset]		; EBX -> VPICD CB structure
	xor	ecx, ecx			; Zero ECX

;
;   Set VPICD_Stat_Virt_Dev_Req only if specific device has set interrupt
;   request.  The VPICD_Stat_Virt_Req will be set if ANY device has set the
;   request for this IRQ.
;
	.ERRNZ	VPICD_Stat_Virt_Dev_Req-10000000b
	push	eax
	push	edx
	mov	edx, [eax.SIRQ_Device_Mask]
	mov	eax, [eax.SIRQ_Real_Handle]
	mov	eax, [eax.IRQ_Number]		; EAX = IRQ number
	test	[ebx.VM_PIC_Dev_Requests][eax*4], edx
	jz	SHORT VPICD_GCS_Test_IRR
	inc	ecx
VPICD_GCS_Test_IRR:
	pop	edx
	pop	eax

	.ERRNZ	VPICD_Stat_Phys_Req-01000000b
	VxDcall VPICD_Test_Phys_Request 	; Carry set if phys IRR set
	adc	ecx, ecx			; Rotate status into ECX

	mov	eax, [eax.SIRQ_Real_Handle]
	mov	eax, [eax.IRQ_Number]		; EAX = IRQ number

	.ERRNZ	VPICD_Stat_Virt_Req-00100000b
	bt	[ebx.VM_PIC_IRR], ax		; Carry set if virt requested
	adc	ecx, ecx			; Rotate status into ECX

	.ERRNZ	VPICD_Stat_Virt_Mask-00010000b
	bt	[ebx.VM_PIC_IMR], ax		; Carry set if virt masked
	adc	ecx, ecx			; Rotate status into ECX


	.ERRNZ	VPICD_Stat_Phys_In_Serv-00001000b
	bt	[VPICD_Phys_ISR], ax		; Carry set if phys in service
	adc	ecx, ecx			; Rotate status into ECX

	.ERRNZ	VPICD_Stat_Phys_Mask-00000100b
	bt	[VPICD_Phys_IMR], ax		; Carry set if phys masked
	adc	ecx, ecx			; Rotate status into ECX

	jmp	SHORT VPICD_GS_Test_In_Service	; Get the last two status bits


;------------------------------------------------------------------------------

BeginProc VPICD_Get_Status, High_Freq, Async_Service

	Assert_IRQ_Handle eax			; Debugging
	Assert_VM_Handle  ebx

	push	eax
	push	ebx

	mov	eax, [eax.SIRQ_Real_Handle]

	add	ebx, [VPICD_CB_Offset]		; EBX -> VPICD CB structure
	mov	eax, [eax.IRQ_Number]		; EAX = IRQ number
	xor	ecx, ecx			; Zero ECX
;
; Test for VM servicing this IRQ. (Status bit 1)
;
	.ERRNZ VPICD_Stat_In_Service-00000010b
VPICD_GS_Test_In_Service:
	bt	[ebx.VM_PIC_ISR], ax		; Carry set if ISR set
	adc	ecx, ecx			; Rotate status into ECX

;
; Test for IRET pending for this IRQ. (Status bit 0)
;
;
	.ERRNZ VPICD_Stat_IRET_Pending-00000001b
	cmp	[ebx.VM_PIC_Pending_IRET][eax*2], 1 ; Carry CLEAR if any pending
	cmc
	adc	ecx, ecx			; Rotate status into ECX

	pop	ebx
	pop	eax
	ret

EndProc VPICD_Get_Status

EndProc VPICD_Get_Complete_Status


BeginDoc
;******************************************************************************
;
;   VPICD_Test_Phys_Request
;
;   DESCRIPTION:
;	This service will return with carry set if the physical (hardware PIC)
;	interrupt request is set for the specified IRQ.
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;	Carry flag = Physical Interrupt Request state
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Test_Phys_Request, Async_Service

	Assert_IRQ_Handle eax

	push	eax
	push	edx

	mov	eax, [eax.SIRQ_Real_Handle]
	mov	edx, [eax.IRQ_Number]

	mov	al, OCW3_Rd_IRR 		; AL = Read IRR command
IFNDEF PCXT
	cmp	edx, PIC_IRQ_Slave_Begin	; Q: On master pic?
	jb	SHORT VPICD_TPR_Read_Master	;    Y: Then read the master
	out	SP0, al
	IO_Delay
	in	al, SP0
	mov	ah, al				; Move IRR into AH so bit test
	jmp	SHORT VPICD_TPR_Test_Phys	; will work correctly
ENDIF

VPICD_TPR_Read_Master:
	out	MP0, al
	IO_Delay
	in	al, MP0

VPICD_TPR_Test_Phys:
	bt	eax, edx			; Carry set if phys req high

	pop	edx
	pop	eax
	ret

EndProc VPICD_Test_Phys_Request


BeginDoc
;******************************************************************************
;
;   VPICD_Phys_EOI
;
;   DESCRIPTION:
;	Calling this procedure will end a physical interrupt and will allow
;	further hardware interrupts from the specified IRQ.  Note that an
;	interrupt that is physically in service will NOT suppress interrupts
;	to "lower priority" IRQs since VPICD does not prioritize hardware
;	interrupts.  Therefore, it is acceptable for an interrupt to be
;	physically in service for any arbitrary length of time.
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Phys_EOI, High_Freq, Async_Service

	Assert_IRQ_Handle eax			; Debugging

	push	eax				; Save handle
	push	edx
	pushfd
	cli					; Critical section

	mov	eax, [eax.SIRQ_Real_Handle]
	mov	dx, [eax.IRQ_Reg_Mask]
	not	edx
	and	[VPICD_Phys_ISR], dx		; Clear the physical ISR

	VPICD_Set_Phys_Mask			; Change phys mask (uses EAX)

	popfd
	pop	edx
	pop	eax
	ret					; That's all there is to it

EndProc VPICD_Phys_EOI


BeginDoc
;******************************************************************************
;
;   VPICD_Convert_IRQ_To_Int
;
;   DESCRIPTION:
;	This service accepts an IRQ NUMBER and returns a interrupt vector
;	number for a specified VM.  For example, typically IRQ 0 will be
;	converted to interrupt 8 on a IBM PC.  However, VMs are allowed to
;	remap the virtual PIC to any interrupt vector they wish so devices
;	should never make assumptions about which interrupt vector a
;	particular IRQ is mapped to.
;
;   ENTRY:
;	EAX = IRQ number -- NOT HANDLE!
;	EBX = VM handle
;
;   EXIT:
;	If carry set then
;	    Invalid IRQ number
;	else
;	    EAX = Interrupt vector
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Convert_IRQ_To_Int, Async_Service

	Assert_VM_Handle ebx

	cmp	eax, PIC_Last_IRQ
	ja	SHORT VPICD_Not_Valid_IRQ

	push	ecx
	mov	ecx, [VPICD_CB_Offset]
IFNDEF PCXT
	.ERRNZ PIC_IRQ_Slave_Begin - 8
	btr	eax, 3				; AX = 0-7
	adc	ecx, 0				; If slave then increment ECX
ENDIF
	add	al, BYTE PTR [ebx+ecx.VM_PIC_Base_Int]
	pop	ecx
	clc
	ret

VPICD_Not_Valid_IRQ:
	stc
	ret

EndProc VPICD_Convert_IRQ_To_Int


BeginDoc
;******************************************************************************
;
;   VPICD_Convert_Int_To_IRQ
;
;   DESCRIPTION:
;	This service takes an interrupt vector number and returns the number
;	of the IRQ that is mapped to that interrupt.  For example, interupt
;	8 will typically be converted to IRQ 0.  However, VMs are allowed to
;	remap the virtual PIC to any interrupt vector they wish so devices
;	should never make assumptions about which interrupt vector a
;	particular IRQ is mapped to.
;
;   ENTRY:
;	EAX = Interrupt vector number
;
;   EXIT:
;	If carry is clear then
;	    EAX = IRQ number
;	else
;	    Interrupt vector not mapped to any IRQ
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Convert_Int_To_IRQ, Async_Service

	Assert_VM_Handle ebx

	cmp	eax, 0FFh			; Q: Reasonable interrupt?
	ja	SHORT VPICD_CITI_No_IRQ 	;    N: Return with carry set

	push	ecx
	push	ebx
	push	edx

	add	ebx, [VPICD_CB_Offset]
	mov	dx, [ebx.VM_PIC_Base_Int]
	xor	ecx, ecx
	call	VPICD_CITI_Test_Range
IFNDEF PCXT
	jnc	SHORT VPICD_CITI_Exit
	mov	ecx, PIC_IRQ_Slave_Begin
	mov	dl, dh
	call	VPICD_CITI_Test_Range
ENDIF

VPICD_CITI_Exit:
	pop	edx
	pop	ebx
	pop	ecx
	ret

VPICD_CITI_No_IRQ:
	stc
	ret

;------------------------------------------------------------------------------

BeginProc VPICD_CITI_Test_Range

	sub	al, dl				; Q: AL < base interrupt
	jc	SHORT VPICD_CITI_TR_Not_Found	;    Y: Not found
	cmp	al, 7				;    N: Q: Within range
	ja	SHORT VPICD_CITI_TR_Not_Found	;	   N: Not found
	add	eax, ecx			;	   Y: Convert for slave
	clc					; WORKED!
	ret

VPICD_CITI_TR_Not_Found:
	add	al, dl				; Restore AL to original value
	stc
	ret

EndProc VPICD_CITI_Test_Range

EndProc VPICD_Convert_Int_To_IRQ


BeginDoc
;******************************************************************************
;
;   VPICD_Get_IRQ_Complete_Status
;
;   DESCRIPTION:
;	This service is similar to VPICD_Get_Complete_Status except that
;	it takes an IRQ number as a parameter instead of an IRQ handle.
;	This is useful for devices to inspect an IRQ before attempting
;	to virtualize it or for inspecting the state of another device's
;	interrupt.  Also, since it indicates wether an IRQ has been virtualized
;	already, it can be used by devices to prevent conflicts when more
;	than one device may want to use an IRQ.
;
;   ENTRY:
;	EAX = IRQ number
;
;   EXIT:
;	ECX = Status as described for VPICD_Get_Complete_Status
;	If the carry flag is set then
;	    The IRQ has been virtualized
;	else
;	    The IRQ has not been virtualized
;
;   USES:
;	ECX, Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Get_IRQ_Complete_Status, Async_Service

	Assert_IRQ_Number eax

	push	eax
	mov	eax, VPICD_IRQ_Convert[eax*4]
	push	eax
	mov	eax, [eax.IRQ_Device_List]	; EAX -> First shared IRQ
	VxDcall VPICD_Get_Complete_Status	; Get the status
	and	ecx, NOT VPICD_Stat_Virt_Dev_Req; Reset undefined status bit
	pop	eax
	bt	[eax.IRQ_Flags], IRQF_Virtualized_Bit
	pop	eax
	ret

EndProc VPICD_Get_IRQ_Complete_Status


BeginDoc
;******************************************************************************
;
;   VPICD_Convert_Handle_To_IRQ
;
;   DESCRIPTION:
;	Returns the number of the IRQ for the IRQ handle in EAX
;
;   ENTRY:
;	EAX = IRQ Handle
;
;   EXIT:
;	ESI = IRQ Number
;
;   USES:
;	ESI, Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Convert_Handle_To_IRQ, Async_Service

	Assert_IRQ_Handle eax			; Debugging

	mov	esi, [eax.SIRQ_Real_Handle]
	mov	esi, [esi.IRQ_Number]		; ESI = IRQ number
	ret

EndProc VPICD_Convert_Handle_To_IRQ


BeginDoc
;******************************************************************************
;
;   VPICD_Physically_Mask
;
;   DESCRIPTION:
;	This service will mask the specified IRQ on the hardware PIC.  This
;	will suppress all hardware interrupts on the IRQ until VPICD_Physically_
;	Unmask or VPICD_Set_Auto_Masking is called.
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;	IRQ is masked
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Physically_Mask, High_Freq, Async_Service

	Assert_IRQ_Handle eax			; Debugging

	push	eax
	push	edx
	pushfd
	cli

	mov	eax, [eax.SIRQ_Real_Handle]
	and	[eax.IRQ_Flags], NOT IRQF_Auto_Masking
	mov	dx, [eax.IRQ_Reg_Mask]
	or	[VPICD_Phys_IMR], dx

	VPICD_Set_Phys_Mask
						; (Uses EAX)
	popfd
	pop	edx
	pop	eax
	ret

EndProc VPICD_Physically_Mask


BeginDoc
;******************************************************************************
;
;   VPICD_Physically_Unmask
;
;   DESCRIPTION:
;	This service will unmask the specified IRQ on the hardware PIC regard-
;	less of the mask state of virtual machines.  This means that even if
;	every VM has masked the virtual IRQ, the physical IRQ will remain
;	unmasked.
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;	IRQ is masked
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Physically_Unmask, High_Freq, Async_Service

	Assert_IRQ_Handle eax			; Debugging

	push	eax
	push	edx
	pushfd
	cli

	mov	eax, [eax.SIRQ_Real_Handle]
	and	[eax.IRQ_Flags], NOT (IRQF_Auto_Masking)
	mov	dx, [eax.IRQ_Reg_Mask]
	not	edx
	and	[VPICD_Phys_IMR], dx

	VPICD_Set_Phys_Mask			; (Uses EAX)

	popfd
	pop	edx
	pop	eax
	ret

EndProc VPICD_Physically_Unmask


BeginDoc
;******************************************************************************
;
;   VPICD_Set_Auto_Masking
;
;   DESCRIPTION:
;	Automatic masking is the default state for every IRQ.  It can be
;	overridden by VPICD_Physically_Mask/Unmask.  When automatic masking
;	is used, the state of the physical mask is determined by the state
;	of every virtual machine's virtual mask.  If at least one VM has the
;	IRQ unmasked then the physical IRQ will remain unmasked, otherwise
;	the IRQ will be masked on the hardware PIC.
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;	IRQ will be physically unmasked IFF at least one VM has unmasked the IRQ
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Set_Auto_Masking, High_Freq, Async_Service

	Assert_IRQ_Handle eax			; Debugging

	push	eax
	push	edx
	pushfd
	cli

	mov	eax, [eax.SIRQ_Real_Handle]
	or	[eax.IRQ_Flags], IRQF_Auto_Masking
	mov	dx, [eax.IRQ_Reg_Mask]
	cmp	[eax.IRQ_Unmask_Count], 0
	je	SHORT VPICD_SAM_Mask
	not	edx
	and	[VPICD_Phys_IMR], dx
	jmp	SHORT VPICD_SAM_Set_Phys

VPICD_SAM_Mask:
	or	[VPICD_Phys_IMR], dx

VPICD_SAM_Set_Phys:
	VPICD_Set_Phys_Mask			; (Uses EAX)

	popfd
	pop	edx
	pop	eax
	ret

EndProc VPICD_Set_Auto_Masking


BeginDoc
;******************************************************************************
;
;   VPICD_Call_When_Hw_Int
;
;   DESCRIPTION:
;	YOU MUST CALL THIS PROCEDURE WITH INTERRUPTS DISABLED.	This service
;	allows other VxDs to be notified when EVERY hardware interrupt occurs.
;	It is intended to be used by the Virtual DMA Device (VDMAD) to detect
;	when a DMA transfer is complete.  However, any VxD can use this service
;	but it should be noted that since your call-back will be called for
;	every hardware interrupt it could have a major performance impact
;	on systems with devices that interrupt frequently.  Therefore, you
;	should avoid using this service.
;
;	A call-back installed by this service is responsible for chaining
;	to the next handler in the interrupt filter chain and it must preserve
;	the EBX register for the next handler.
;
;	    Sample_Hook_Init:
;		    pushfd
;		    cli
;		    mov     esi, OFFSET32 My_Int_Hook
;		    VxDcall VPICD_Call_When_Hw_Int
;		    popfd
;		    mov     [Next_Int_Hook_Addr], esi
;		    clc
;		    ret
;
;	    My_Int_Hook:
;		    push    ebx
;		    (Do something useful here)
;		    pop     ebx
;		    jmp     [Next_Int_Hook_Addr]
;
;   ENTRY:
;	ESI -> Procedure to call
;
;   EXIT:
;	ESI -> Procedure to chain to
;
;   USES:
;	ESI, Flags
;
;   CALL-BACK:
;	EBX = Current VM Handle
;
;==============================================================================
EndDoc

BeginProc VPICD_Call_When_Hw_Int, Async_Service

	Assert_Ints_Disabled
	xchg	esi, [VPICD_Hw_Int_Filter]

BeginProc VPICD_Bogus_Hw_Filter
	ret
EndProc VPICD_Bogus_Hw_Filter

EndProc VPICD_Call_When_Hw_Int


BeginDoc
;******************************************************************************
;
;   VPICD_Auto_Mask_At_Inst_Swap
;
;   DESCRIPTION:
;	This service can not be called at interrupt time.  It sets the
;	state of an IRQ so that it will automatically be masked when
;	the memory manager is swapping data in an instance page.  This allows
;	VxDs to touch instance memory at interrupt time.
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;	If carry clear
;	    Function was successful
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Auto_Mask_At_Inst_Swap, Service

	Assert_IRQ_Handle eax

	push	edx
	mov	edx, [eax.SIRQ_Real_Handle]
	and	[edx.IRQ_Flags], NOT IRQF_Auto_Masking
	mov	edx, [edx.IRQ_Number]
	bts	[VPICD_Inst_Swap_Mask], dx
	pop	edx
	VxDcall VPICD_Physically_Unmask
	clc
	ret

EndProc VPICD_Auto_Mask_At_Inst_Swap


;******************************************************************************
;
;   VPICD_Begin_Inst_Page_Swap
;   VPICD_End_Inst_Page_Swap
;
;   DESCRIPTION:
;	THESE SERVICES SHOULD ONLY BE CALLED BY THE VIRTUAL MACHINE MANAGER'S
;	INSTANCE PAGE SWAP CODE.  They inform VPICD to mask interrupts that
;	must be held off until instance data copies are complete.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Interrupts are enabled
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VPICD_Begin_Inst_Page_Swap, High_Freq, Service

	cli
	push	eax
	mov	ax, [VPICD_Inst_Swap_Mask]
	or	[VPICD_Phys_IMR], ax
	jmp	SHORT VPICD_Inst_Swap_Common

EndProc VPICD_Begin_Inst_Page_Swap

;------------------------------------------------------------------------------

BeginProc VPICD_End_Inst_Page_Swap, High_Freq, Service

	cli
	push	eax
	mov	ax, [VPICD_Inst_Swap_Mask]
	not	eax
	and	[VPICD_Phys_IMR], ax

VPICD_Inst_Swap_Common LABEL NEAR
	VPICD_Set_Phys_Mask
	pop	eax
	sti
	ret

EndProc VPICD_End_Inst_Page_Swap


;******************************************************************************
;
;   NOTE:  There are two other VPICD services that deal with the default
;	   interrupt behavior.	These procedures are located in the DefInt
;	   module.
;
;******************************************************************************


VxD_LOCKED_CODE_ENDS

	END
