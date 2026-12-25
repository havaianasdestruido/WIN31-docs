PAGE 58,132
;******************************************************************************
TITLE DEFINT.ASM - Default interrupt handlers
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	DEFINT.ASM - Default interrupt handlers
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
;   12-Oct-1989 RAL Automatic IRQ 9 detection code
;   16-Oct-1989 RAL Ignore PM int hooking for IRQ9 if IRQ is virtualized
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
	INCLUDE SHELL.Inc
	INCLUDE OptTest.Inc
	.LIST


IFNDEF PCXT
	PUBLIC	Orig_V86_Int_0Ah_Vector
	PUBLIC	Orig_V86_Int_71h_Vector
	PUBLIC	Orig_PM_Int_0Ah_Vector
	PUBLIC	Orig_PM_Int_71h_Vector
	PUBLIC	Def_Int_PM_Set_Vec_Chain

VxD_DATA_SEG

EXTRN VIRQ_9:DWORD
EXTRN SIRQ_9:DWORD
EXTRN SIRQ_2:DWORD
EXTRN VPICD_SIRQ_Alloc_List:DWORD
EXTRN VPICD_CB_Offset:DWORD
EXTRN Non_Sys_VM_IRQ_Conflict:BYTE
EXTRN Sys_VM_IRQ_Conflict:BYTE


Orig_V86_Int_0Ah_Vector dd	?
Orig_V86_Int_71h_Vector dd	?
Orig_PM_Int_0Ah_Vector	df	?
Orig_PM_Int_71h_Vector	df	?


Def_Int_PM_Set_Vec_Chain dd	0	; MUST BE 0 IF NOT AUTO DETECTING IRQ9

VxD_DATA_ENDS
ENDIF

VxD_DATA_SEG
EXTRN VPICD_IRQ_Convert:DWORD
VxD_DATA_ENDS


VxD_LOCKED_CODE_SEG

;******************************************************************************
;     S E R V I C E S	D E A L I N G	W I T H   D E F A U L T   I N T S
;******************************************************************************



BeginDoc
;******************************************************************************
;
;   VPICD_Force_Default_Owner
;
;   DESCRIPTION:
;	This service is used to force VPICD's default interrupt handler
;	to direct a specified IRQ to a particular VM or to make the IRQ
;	"global" so that any VM can receive the interrupt.
;
;   ENTRY:
;	EAX = IRQ number
;	EBX = Handle of VM to "own" IRQ or 0 to force global ownership
;
;   EXIT:
;	If carry is clear
;	    Ownership set successfully
;	else
;	    ERROR:  Could not set owner -- IRQ has been virtualized or
;		    IRQ number is invalid
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Force_Default_Owner, Async_Service

IFDEF DEBUG
	test	ebx, ebx
	jz	SHORT VPICD_FDO_Handle_OK
	Assert_VM_Handle ebx
VPICD_FDO_Handle_OK:
ENDIF

	pushad
	pushfd
	cli
	cmp	eax, PIC_Last_IRQ
	ja	SHORT VPICD_FDO_Error

	mov	edx, VPICD_IRQ_Convert[eax*4]
	TestMem [edx.IRQ_Flags], IRQF_Virtualized
	jnz	SHORT VPICD_FDO_Error

	mov	ecx, ebx
	xchg	ecx, [edx.IRQ_Owner]

	cmp	ebx, ecx			; Q: Same owner
	je	SHORT VPICD_FDO_Success 	;    Y: Simple enough

	.ERRNZ	DI_Global
	jecxz	VPICD_FDO_Success		; If global then done
	cmp	ecx, DI_Not_Owned		; Q: Was int unowned?
	je	SHORT VPICD_FDO_Success 	;    Y: Do nothing

	test	ebx, ebx			; Q: Is new owner global?
	jz	SHORT VPICD_FDO_Success 	;    Y: Done!

;
;   Setting this IRQ to a new owner.  If the old owner had the interrupt
;   requested then set it for the new owner.
;
	mov	ebx, ecx			; EBX = Old owner
	mov	eax, [edx.IRQ_Device_List]	; EAX -> First shared IRQ
	VxDcall VPICD_Get_Complete_Status
	TestReg ecx, VPICD_Stat_Virt_Req	; Q: Requested for old owner?
	jz	SHORT VPICD_FDO_Success 	;    N: Done
	VxDcall VPICD_Clear_Int_Request 	;    Y: Clear old owner's
	mov	ebx, [edx.IRQ_Owner]		;	And set new
	VxDcall VPICD_Set_Int_Request

VPICD_FDO_Success:
	popfd
	popad
	clc
	ret


VPICD_FDO_Error:
	popfd
	popad
	stc
	ret

EndProc VPICD_Force_Default_Owner


BeginDoc
;******************************************************************************
;
;   VPICD_Force_Default_Behavior
;
;   DESCRIPTION:
;	This service "un-virtualizes" an IRQ.  This allows devices to
;	stop virtualizing an IRQ during System_Exit time.
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;	Old IRQ handle is invalid and should not be used again
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VPICD_Force_Default_Behavior, Async_Service

	Assert_IRQ_Handle eax

	pushad
	pushfd
	cli

	mov	edi, [eax.SIRQ_Real_Handle]	; EDI -> VIRQ handle
	TestMem [edi.IRQ_Flags], IRQF_Shared	; Q: IRQ shared?
	jz	SHORT VPICD_FDB_Set_Init_State	;    N: Reset SIRQ to default

	lea	ecx, [edi.IRQ_Device_List-SIRQ_Next_Device]
VPICD_FDB_Find_Node_Loop:
	mov	edx, [ecx.SIRQ_Next_Device]	; EDX -> Next SIRQ handle
	cmp	edx, eax			; Q: Found the right one?
	je	SHORT VPICD_FDB_Found_Node	;    Y: Remove it from list
	mov	ecx, edx			;    N: Try the next one
	jmp	VPICD_FDB_Find_Node_Loop

VPICD_FDB_Found_Node:
	mov	edx, [edx.SIRQ_Next_Device]	; EDX -> Node past EAX
	mov	[ecx.SIRQ_Next_Device], edx	; Remove it from list

	mov	esi, [VPICD_SIRQ_Alloc_List]	; ESI -> List to return node to
	VMMcall List_Deallocate 		; Free dead SIRQ handle

	mov	eax, [edi.IRQ_Device_List]	; EAX -> First SIRQ on list
	cmp	[eax.SIRQ_Device_Mask], 1	; Q: Is this the default SIRQ
	jne	SHORT VPICD_FDB_Exit

;------------------------------------------------------------------------------
;
;   At this point, EAX -> SIRQ handle to restore to the default interrupt
;   handling state.  EDI -> Real IRQ handle
;
;------------------------------------------------------------------------------

VPICD_FDB_Set_Init_State:
	xor	ecx, ecx
	mov	[eax.SIRQ_Hw_Int_Proc], OFFSET32 Default_Int
	mov	[eax.SIRQ_Virt_Int_Proc], ecx
	mov	[eax.SIRQ_Mask_Proc], OFFSET32 Default_Mask
	mov	[eax.SIRQ_EOI_Proc], OFFSET32 Default_EOI
	mov	[eax.SIRQ_IRET_Proc], OFFSET32 Default_IRET

	mov	[edi.IRQ_IRET_Time_Out], Def_IRET_Time_Out
	mov	[edi.IRQ_Flags], IRQF_Auto_Masking

IFNDEF PCXT
	cmp	edi, OFFSET32 VIRQ_9		; Q: Is this IRQ 9?
	jne	SHORT VPICD_FDB_Exit		;    N: Exit
	mov	[eax.SIRQ_EOI_Proc], OFFSET32 Default_IRQ9_EOI

	cmp	[Def_Int_PM_Set_Vec_Chain], ecx ; Q: Auto IRQ9 owner detection?
	je	SHORT VPICD_FDB_Exit		;    N: Done!
	.ERRNZ DI_Global
	cmp	[edi.IRQ_Owner], ecx		; Q: Any VM own this IRQ?
	jne	SHORT VPICD_FDB_Exit		;    Y: Done!
						;    N: Reset auto detection
	mov	[eax.SIRQ_Hw_Int_Proc], OFFSET32 Def_Int_IRQ9_Owner_Detect
ENDIF

VPICD_FDB_Exit:
	popfd
	popad
	ret

EndProc VPICD_Force_Default_Behavior



;******************************************************************************
;      S L A V E   C A S C A D E   O W N E R S H I P   D E T E C T I O N
;******************************************************************************

IFNDEF PCXT
;******************************************************************************
;
;   Def_Int_IRQ9_Owner_Detect
;
;   DESCRIPTION:
;	This procedure is called the first time we get an interrupt on IRQ 9.
;	Since this IRQ is always unmasked
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Def_Int_IRQ9_Owner_Detect

	mov	esi, OFFSET32 Def_Int_Detect_IRQ9_Event
	mov	edx, eax
	sti
	VMMjmp	Call_Global_Event

EndProc Def_Int_IRQ9_Owner_Detect


BeginProc Def_Int_Detect_IRQ9_Event

	Assert_Cur_VM_Handle ebx

	xor	edi, edi			; No VM has hooked int
DID9_VM_Loop:
;
;   Check to see if it has been hooked in protected mode first
;
	mov	ecx, [VPICD_CB_Offset]
	TestMem [ebx+ecx.VM_PIC_Flags], <(VPF_Hooked_IRQ9 OR VPF_Hooked_IRQ2)>
	jnz	SHORT DID9_Hooked

;
;   Wasn't hooked in protected mode so we must examine the VM's interrupt
;   vectors.  However, we must not touch a suspended VM's memory because
;   an instance fault would occur.  Note that this leaves a small hole
;   in this logic but since there are about 100000 other holes, I don't
;
	TestMem [ebx.CB_VM_Status],VMStat_Suspended ; Could break if ALT+TAB
	jnz	SHORT DID9_Next_VM		    ; before 1st int!!!

	mov	ecx, [ebx.CB_High_Linear]
	mov	eax, DWORD PTR [ecx][0Ah*4]
	cmp	eax, [Orig_V86_Int_0Ah_Vector]	; Q: Did VM hook IRQ2?
	jne	SHORT DID9_Hooked		;    Y: Set VM hook handle
	mov	eax, DWORD PTR [ecx][71h*4]
	cmp	eax, [Orig_V86_Int_71h_Vector]	; Q: Did VM hook IRQ9?
	je	SHORT DID9_Next_VM		;    N: Check next VM

DID9_Hooked:					;    Y: Set VM hook handle
	test	edi, edi			; Q: More than 1 VM hooked?
	jnz	SHORT DID9_Must_Be_Global	;    Y: Not local
	mov	edi, ebx			;    N: Remember VM handle

DID9_Next_VM:
	VMMcall Get_Next_VM_Handle		; EBX -> Next VM handle
	VMMcall Test_Cur_VM_Handle		; Q: Gone through all VMs?
	jne	DID9_VM_Loop			;    N: Keep looking

DID9_Set_Info:
	mov	eax, edx			; EAX = IRQ handle
	pushfd					; Disable ints
	cli
	mov	ecx, OFFSET32 Default_Int	; Put in reg for smaller code
	mov	[eax.SIRQ_Hw_Int_Proc], ecx
	mov	edx, [eax.SIRQ_Real_Handle]
	mov	[edx.IRQ_Owner], edi
	Trace_Out "Automatic IRQ 9 detection assigning ownership to VM #EDI"
	VMMcall Get_Cur_VM_Handle		; Parameter to Default_Int
	call	ecx				; Call Default_Int
	popfd
	ret

DID9_Must_Be_Global:				; Force IRQ to be global
	.ERRNZ DI_Global
	xor	edi, edi
	jmp	DID9_Set_Info

EndProc Def_Int_Detect_IRQ9_Event


;******************************************************************************
;
;   Def_Int_PM_Vec_Hook
;
;   DESCRIPTION:
;	This procedure is used to hook the Set_PM_Int_Vector service to
;	watch for a protected mode application hooking the
;
;   ENTRY:
;	EAX = Number of interrupt to hook
;	 CX = Segment of interrupt hook
;	EDX = Offset of interrupt hook
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Def_Int_PM_Vec_Hook, Service

	pushad

	VMMcall Get_Cur_VM_Handle
	VxDcall VPICD_Convert_Int_To_IRQ	; Q: Is this a Hw int vector?
	jc	SHORT DI_PVH_Exit		;    N: Exit
						;    Y: EAX = IRQ #
	cmp	al, 2
	je	SHORT DI_PVH_Setting_IRQ2

	cmp	al, 9
	jne	SHORT DI_PVH_Exit

	mov	si, WORD PTR [Orig_PM_Int_71h_Vector+4]
	mov	edi, DWORD PTR [Orig_PM_Int_71h_Vector+4]
	mov	ax, VPF_Hooked_IRQ9
	jmp	SHORT DI_PVH_Set_Or_Reset

DI_PVH_Setting_IRQ2:
	mov	si, WORD PTR [Orig_PM_Int_0Ah_Vector+4]
	mov	edi, DWORD PTR [Orig_PM_Int_0Ah_Vector+4]
	mov	ax, VPF_Hooked_IRQ2

DI_PVH_Set_Or_Reset:
	add	ebx, [VPICD_CB_Offset]

	cmp	cx, si
	jne	SHORT DI_PVH_Hooking
	cmp	edi, edi
	jne	SHORT DI_PVH_Hooking

	not	eax
	and	[ebx.VM_PIC_Flags], ax
	jmp	SHORT DI_PVH_Exit

DI_PVH_Hooking:
	or	[ebx.VM_PIC_Flags], ax

DI_PVH_Exit:
	popad					; Restore caller's registers
	jmp	[Def_Int_PM_Set_Vec_Chain]	; and chain to real handler

EndProc Def_Int_PM_Vec_Hook


;******************************************************************************
;		  M O R E   H A C K S	F O R	I R Q 9
;******************************************************************************

;******************************************************************************
;
;   Default_IRQ9_EOI
;
;   DESCRIPTION:
;	This procedure is called whenever the default IRQ 9 handler is EOIed.
;	It just sets a flag so that the physical EOI will be done when the
;	master cascade IRQ (IRQ 2) is EOIed.
;
;   ENTRY:
;	EAX -> SIRQ_9
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	EBX, Flags
;
;==============================================================================

BeginProc Default_IRQ9_EOI

IFDEF DEBUG
	Assert_Cur_VM_Handle ebx
	cmp	eax, OFFSET32 SIRQ_9
	je	SHORT DI9_EOI_Handle_OK
	Debug_Out "ERROR!  I didn't get called with EAX=SIRQ_9 at Default_IRQ9_EOI"
DI9_EOI_Handle_OK:
ENDIF

	VxDcall VPICD_Clear_Int_Request

	mov	eax, OFFSET32 SIRQ_2
	VxDcall VPICD_Get_Status
	TestReg ecx, VPICD_Stat_In_Service
	jnz	SHORT DIRQ9_EOI_Dont_Phys_EOI
	mov	eax, OFFSET32 SIRQ_9
	VxDjmp	VPICD_Phys_EOI

DIRQ9_EOI_Dont_Phys_EOI:
	add	ebx, [VPICD_CB_Offset]
	SetFlag [ebx.VM_PIC_Flags], VPF_IRQ9_EOIed
	ret

EndProc Default_IRQ9_EOI


;******************************************************************************
;
;   Default_Cascade_EOI
;
;   DESCRIPTION:
;	This procedure is called when IRQ 2 is eoied. If the default handler
;	is installed for IRQ 9 and the IRQ9_EOIed_Bit is set then this
;	procedure will physically EOI IRQ 9.
;
;   ENTRY:
;	EAX = SIRQ 2
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc Default_Cascade_EOI, High_Freq

	TestMem [VIRQ_9.IRQ_Flags], IRQF_Virtualized
	jnz	SHORT Default_Cascade_EOI_Ignore

	add	ebx, [VPICD_CB_Offset]
	btr	[ebx.VM_PIC_Flags], VPF_IRQ9_EOIed_Bit
	jnc	SHORT Default_Cascade_EOI_Ignore

	mov	eax, OFFSET32 SIRQ_9
	VxDjmp	VPICD_Phys_EOI

Default_Cascade_EOI_Ignore:
	ret

EndProc Default_Cascade_EOI

ENDIF


;******************************************************************************
;	   D E F A U L T   I N T E R R U P T   R O U T I N E S
;******************************************************************************

;******************************************************************************
;
;   Default_INT
;
;   DESCRIPTION:
;	This is the default interrupt code for any interrupt that has not
;	been virtualized using VPICD_Virtualize_IRQ.  It will set the virtual
;	interrupt request for the interrupt owner or, if the interrupt is
;	globally owned, it will set the virtual interrupt request for the
;	currently scheduled VM.
;
;   ENTRY:
;	EAX = IRQ Handle
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	EBX, EDX, ESI, Flags
;
;------------------------------------------------------------------------------

BeginProc Default_INT, High_Freq

	mov	edx, [eax.SIRQ_Real_Handle]
	mov	ebx, [edx.IRQ_Owner]		; EBX = IRQ owner
	.ERRNZ DI_Global
	test	ebx, ebx			; Q: Is this globally owned?
	jz	SHORT DI_Reflect_To_CS_Owner	;    Y: Figure out which VM
						;    N: Request for int owner
	cmp	ebx, DI_Not_Owned		; Q: Unowned IRQ?
IFDEF DEBUG
	jne	SHORT DI_Owned			;    N: GOOD!
	Debug_Out "VPICD ERROR:  Interrupt on MASKED default interrupt!"
DI_Owned:
ENDIF
	je	SHORT DI_Reflect_Current_VM	; If unowned just reflect anyway
	VxDjmp	VPICD_Set_Int_Request		; Else give to this VM

;
;   This code is expecting EBX = 0 here !!!
;
DI_Reflect_To_CS_Owner:
	.ERRNZ DI_Global
	or	ebx, [edx.IRQ_Last_Def_VM]
	jnz	SHORT DI_Reflect_To_This_VM
	VMMcall Get_Crit_Status_No_Block
	mov	[edx.IRQ_Last_Def_VM], ebx
DI_Reflect_To_This_VM:
	mov	[edx.IRQ_Last_Def_Req], ebx
	VxDjmp	VPICD_Set_Int_Request

;
;   This code is only executed when an UNOWNED interrupt occurs.  (error)
;
DI_Reflect_Current_VM:
	VMMcall Get_Cur_VM_Handle
	mov	[edx.IRQ_Last_Def_VM], ebx
	VxDjmp	VPICD_Set_Int_Request

EndProc Default_Int


;******************************************************************************
;
;   Default_EOI
;
;   DESCRIPTION:
;	This procedure is called when a VM attempts to EOI the PIC.  This
;	will physically EOI the interrupt and clear the interrupt request
;	on the virtual PIC.
;
;   ENTRY:
;	EAX = IRQ Handle
;	EBX = VM Handle
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;------------------------------------------------------------------------------

BeginProc Default_EOI, High_Freq

	VxDcall VPICD_Clear_Int_Request 	; Clear interrupt request
	VxDjmp	VPICD_Phys_EOI			; Physical end of interrupt

EndProc Default_EOI


;******************************************************************************
;
;   Default_Shared_EOI
;
;   DESCRIPTION:
;	If the default interrupt handler has requested an interrupt on this
;	IRQ then clear the request ON THE REQUESTED VM (that may NOT be the
;	current VM).  If we didn't request it then just do a physical EOI.
;	Otherwise clear the request and do an EOI.
;
;   ENTRY:
;	EAX = IRQ handle that is being EOIed
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	ECX, EDX, EDI, Flags
;
;==============================================================================

BeginProc Default_Shared_EOI, High_Freq

	mov	edx, [eax.SIRQ_Real_Handle]
	xor	ebx, ebx
	xchg	ebx, [edx.IRQ_Last_Def_Req]
	test	ebx, ebx
	jnz	Default_EOI
	VxDjmp	VPICD_Phys_EOI

EndProc Default_Shared_EOI


;******************************************************************************
;
;   Default_MASK
;
;   DESCRIPTION:
;	This procedure attempts to intelligently assign ownership of IRQs.
;	Note that it is also called by VPICD_Not_Executeable with ECX <> 0
;	if the dead VM owns an IRQ when it becomes not executeable.  Mask
;	handlers in other VxD's will NOT be called by the VPICD_VM_Not_Exec
;	code.
;
;   ENTRY:
;	EAX = IRQ Handle
;	EBX = VM Handle (Will NOT be current VM handle if VM_Not_Exec)
;	ECX = 0 if IRQ is being unmasked
;	   <> 0 if IRQ is being masked
;
;   EXIT:
;	None
;
;   USES:
;	EDI, EDX, Flags
;
;------------------------------------------------------------------------------

BeginProc Default_MASK, High_Freq

	mov	edi, [eax.SIRQ_Real_Handle]
	mov	edx, [edi.IRQ_Owner]		; EDX = IRQ owner
	jecxz	SHORT DM_Unmask 		; If unmask then jump
						; else IRQ is being masked
	cmp	edx, ebx			; Q: Current VM own IRQ?
	jne	SHORT DM_Phys_Mask		;    N: Must be globally owned
	mov	[edi.IRQ_Owner], DI_Not_Owned	;    Y: Dosen't own it now
IFNDEF PCXT
	cmp	eax, OFFSET32 SIRQ_9
	jne	SHORT DM_Phys_Mask
	cmp	[Def_Int_PM_Set_Vec_Chain], 0	; Q: Auto IRQ9 owner detection?
	je	SHORT DM_Phys_Mask		;    N: Done!
;
;   Note that we DO NOT physically mask the IRQ if auto detection is enabled
;
	Trace_Out "Returning IRQ9 to automatic ownership detection mode"
	mov	[edi.IRQ_Owner], DI_Global
	mov	[eax.SIRQ_Hw_Int_Proc], OFFSET32 Def_Int_IRQ9_Owner_Detect
	ret
ENDIF

DM_Phys_Mask:
	VxDjmp	VPICD_Physically_Mask		; Mask it on physical PIC

DM_Unmask:
	cmp	edx, DI_Global			; Q: Globally owned?
	je	SHORT DM_Phys_Unmask		;    Y: Do physical unmask
						;    N: Let's check it out
	cmp	edx, DI_Not_Owned		; Q: Owned by another VM?
	jne	SHORT DM_Two_Owners		;    Y: Very strange!
	mov	[edi.IRQ_Owner], ebx		;    N: This VM owns it now
DM_Phys_Unmask:
	VxDjmp	VPICD_Physically_Unmask 	; Unmask on physical PIC & ret

;
;   Note that an IRQ can be owned
;
DM_Two_Owners:
	cmp	ebx, edx			; Q: Does VM already own it?
	je	DM_Phys_Unmask			;    Y: Strange but OK!

	Assert_Ints_Disabled
	Debug_Out "IRQ conflict.  VM #EBX accessed IRQ #EAX owned by #EDX"

	mov	edi, [VPICD_CB_Offset]
	bts	[ebx+edi.VM_PIC_Flags], VPF_Contention_Bit
	jc	SHORT DM_Contention_OK

	sti
	xor	edi, edi
	mov	eax, MB_SYSTEMMODAL OR MB_ASAP OR MB_ICONEXCLAMATION

	VMMcall Test_Sys_VM_Handle
	je	SHORT DM_Sys_VM_Msg
	mov	ecx, OFFSET32 Non_Sys_VM_IRQ_Conflict
	or	eax, (MB_YESNO OR MB_DEFBUTTON1)
	jmp	SHORT DM_Display_Message

DM_Sys_VM_Msg:
	mov	ecx, OFFSET32 Sys_VM_IRQ_Conflict
	or	eax, MB_OK

DM_Display_Message:
	push	ecx
	xor	ecx, ecx
	VMMcall Begin_Critical_Section
	pop	ecx
	VxDcall SHELL_SYSMODAL_Message
	VMMcall End_Critical_Section
	cmp	eax, IDNO
	je	SHORT DM_Crash_VM
	cli
DM_Contention_OK:
	ret

DM_Crash_VM:
	mov	eax, 3000			    ; Wait for up to 3 seconds
	VMMcall Get_Cur_VM_Handle
	xor	ecx, ecx
	VMMcall Close_VM			    ; Will not return

EndProc Default_MASK



;******************************************************************************
;
;   Default_Iret
;
;   DESCRIPTION:
;	This procedure clears the Last_Def_VM field so that the IRQ can
;	be reflected to any VM.
;
;   ENTRY:
;	EAX = IRQ handle
;	EBX = VM handle (not used)
;
;   EXIT:
;	None
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc Default_Iret

	mov	eax, [eax.SIRQ_Real_Handle]
	mov	[eax.IRQ_Last_Def_VM], 0
	ret

EndProc Default_Iret


;******************************************************************************
;
;   Default_Shared_IRET
;
;   DESCRIPTION:
;	This procedure is called for IRETs from global, shared IRQs.  If
;	the interrupt is still virtually in service when the VM IRETs then
;	we will assume that this was a spurious interrupt, clear the virtual
;	in service status, and physically EOI the interrupt.
;
;	This is a really ugly, slimy hack that was put in to fix problems
;	with spurious interrupts on IBM Model P70 machines that have a UB
;	network card sharing IRQ 0Ch with the AUX mouse.  At times, you will
;	get an interrupt on these machines and neither device (net or mosuse)
;	indicate that they are requesting an interrupt.  Eventually, one
;	device will wake up and indicate that the interrupt was for it.
;
;   ENTRY:
;	EAX = IRQ handle
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	ESI, Flags
;
;==============================================================================

BeginProc Default_Shared_IRET

	push	eax
	mov	eax, [eax.SIRQ_Real_Handle]
	mov	[eax.IRQ_Last_Def_VM], 0

	mov	esi, [VPICD_CB_Offset]		; ESI+EBX -> VPICD CB structure
	mov	eax, [eax.IRQ_Number]		; EAX = IRQ number
	btr	[ebx+esi.VM_PIC_ISR], ax	; Carry set if ISR set
	jc	SHORT DSI_Spurious
	pop	eax
	ret

;
;   VM's In Service Register indicated that the interrupt was in service.
;
DSI_Spurious:
	cmp	eax, PIC_IRQ_Slave_Begin	; Q: On slave PIC?
	jb	SHORT DSI_ISR_Is_Clear		;    N: Int has been EOIed
	and	[ebx+esi.VM_PIC_ISR], NOT (1 SHL PIC_IRQ_Cascade); Y: EOI Master

DSI_ISR_Is_Clear:
	Queue_Out "WARNING:  EOIing shared IRQ #EAX since VM returned with int in service"
	pop	eax				; Restore handle
	VxDcall VPICD_Clear_Int_Request 	; Clear default int request
	VxDjmp	VPICD_Phys_EOI			; Throw interrupt away

EndProc Default_Shared_IRET



;******************************************************************************
;
;   Def_Int_Share_Error
;
;   DESCRIPTION:
;	This procedure is only called when a shareable IRQ hardware interrupt
;	has been passed through all VxD handlers and no VxD has serviced
;	the interrupt.	This code attempts to EOI the hardware interrupt
;	and gives a warning message in debug mode.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Def_Int_Share_Error

IFDEF DEBUG
	pushad
	VxDcall VPICD_Get_Complete_Status
	TestReg ecx, VPICD_Stat_Phys_In_Serv
	jz	SHORT DISE_Dont_Bitch
	mov	edx, [eax.SIRQ_Real_Handle]
	mov	edx, [edx.IRQ_Number]
	Debug_Out "VPICD ERROR:  Default Int Handler called on non-global shared IRQ handle #EAX (##DL)"
DISE_Dont_Bitch:
	popad
ENDIF
	VxDjmp	VPICD_Phys_EOI

EndProc Def_Int_Share_Error


VxD_LOCKED_CODE_ENDS

	END
