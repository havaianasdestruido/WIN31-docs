PAGE 58,132
;******************************************************************************
TITLE PFAULT.ASM - Windows/386 Page Fault Handler
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	PFAULT.ASM - Windows/386 Page Fault Handler
;
;   Version:	2.00
;
;   Date:	23-Feb-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   23-Feb-1989 RAL Complete rewrite (version 2.0)
;
;==============================================================================

	.386p


;******************************************************************************
;				I N C L U D E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE opttest.Inc


;******************************************************************************
;		     E X T E R N A L   R E F E R E N C E S
;******************************************************************************


VMM_CODE_SEG

EXTRN	Swap_Instance_Page:NEAR
EXTRN	Transfer_Space_Fault:NEAR
EXTRN	VMPFault:NEAR
EXTRN	Map_VM_Page_Fault:NEAR
EXTRN	_MMGR_DP_Fault:NEAR
EXTRN	MMGR_Get_NUL_PTE:NEAR

VMM_CODE_ENDS



;******************************************************************************
;			       E Q U A T E S
;******************************************************************************
;
; NOTE: Do not make the mistake of saying "hooked pages only apply to the
;	video memory region so I'll change PF_Hook_TabEnd to 0C0H"!
;
;	o There are some advanced video adaptors (8514) which have video
;	    memory in non-video mem reserved areas (C6800-C7FFF and
;	    CA000-CA7FF for 8514).
;
;	o Hooked pages provide a way for a device to implement INSTANCE PAGES
;	    above Last_VM_Page. This is effectively what the VDD uses hooked
;	    pages for. All video memory is is "VDD instance data" which the
;	    VDD manages itself via hooked pages.
;
PF_Hook_TabStart    equ MIN_PAGEABLE_PAGE	; First allowed hooked page num
PF_Hook_TabEnd	    equ WRAP_MAX_V86_PAGE	; Last allowed hooked page num
PF_Hook_TabSize     equ PF_Hook_TabEnd-PF_Hook_TabStart

;******************************************************************************
;		       D A T A	 S T R U C T U R E S
;******************************************************************************

;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VMM_DATA_SEG

Extrn	Last_VM_Page:dword	; page # for VM's last "free" linear page
Extrn	VMM_Page_Fault_Chain:dword
Extrn	V86_Page_Fault_Chain:dword
Extrn	PM_Page_Fault_Chain:dword
Extrn	VMM_Reenter_Count:dword
IFDEF DEBUG
Extrn	Inv_Trapped_Faults:dword
ENDIF

ALIGN 4
	public	PF_Call_List
PF_Call_List	dd	0

PF_Dispatch_Table LABEL DWORD
	dd	OFFSET32 _MMGR_DP_Fault 	; PG_VM
	dd	OFFSET32 _MMGR_DP_Fault 	; PG_SYS
	dd	OFFSET32 Bad_Page_Fault 	; PG_RESERVED1
	dd	OFFSET32 Bad_Page_Fault 	; PG_PRIVATE
	dd	OFFSET32 Bad_Page_Fault 	; PG_RESERVED2
	dd	OFFSET32 VMPFault		; PG_RELOCK
	dd	OFFSET32 Swap_Instance_Page	; PG_INSTANCE
	dd	OFFSET32 Hooked_Page_Fault	; PG_HOOKED

	.erre	PG_VM		EQ 0
	.erre	PG_SYS		EQ 1
	.erre	PG_RESERVED1	EQ 2
	.erre	PG_PRIVATE	EQ 3
	.erre	PG_RESERVED2	EQ 4
	.erre	PG_RELOCK	EQ 5
	.erre	PG_INSTANCE	EQ 6
	.erre	PG_HOOKED	EQ 7


ALIGN 4
PF_Hook_Table	dd  PF_Hook_TabSize DUP (OFFSET32 Bad_Page_Fault)

;
;
;
IFDEF DEBUG
	PUBLIC PD0_Debug_Enabled

PD0_Debug_Enabled  db	False

ENDIF

VMM_DATA_ENDS

;******************************************************************************
;				  C O D E
;******************************************************************************

VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   Hook_Invalid_Page_Fault
;
;   DESCRIPTION:
;	This service hooks invalid page faults which are not handled by
;	the system page fault handler.
;
;   ENTRY:
;	ESI -> Procedure to call when an invalid page fault occurs
;
;   EXIT:
;	If carry flag clear
;	    Success
;	else
;	    Error (probably out of memory)
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	Interrupts enabled
;	EBX = Current VM handle
;	EDI -> IPF_Data structure (see VMM.INC)
;
;   CALL-BACK EXIT:
;	If carry flag is clear then
;	    Called procedure has handled page fault
;	else
;	    Procedure did not correct page fault -- Chain to next handler
;
;   CALL-BACK USES:
;	All but SEGS
;
;==============================================================================
EndDoc

BeginProc Hook_Invalid_Page_Fault, Service

	push	eax
	push	esi

	mov	esi, [PF_Call_List]
	or	esi, esi
IFDEF DEBUG
	jnz	short HIPFD10
	debug_out "Hook_Invalid_Page_Fault before list set up"
HIPFD10:
ENDIF
	jz	short HIPF_Error

	VMMcall List_Allocate
	jc	short HIPF_Error

	VMMcall List_Attach

	pop	esi
	mov	DWORD PTR [eax], esi
	clc
HIPF_Done:
	pop	eax
	ret

HIPF_Error:
	stc
	pop	esi
	jmp	short HIPF_Done

EndProc Hook_Invalid_Page_Fault


BeginDoc
;******************************************************************************
;
;   Unhook_Invalid_Page_Fault
;
;   DESCRIPTION:
;	This service removes an invalid page fault hook set with the
;	Hook_Invalid_Page_Fault service.
;
;   ENTRY:
;	ESI -> Address of hook procedure to remove from chain
;
;   EXIT:
;	If carry flag clear then
;	    Hook removed
;	else
;	    Error (could not find hook in chain)
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Unhook_Invalid_Page_Fault, Service

	pushad

	mov	ecx, [PF_Call_List]
	jecxz	UIPF_Error
	xchg	ecx, esi
	VMMcall List_Get_First
	jz	SHORT UIPF_Error
UIPF_Loop:
	cmp	DWORD PTR [eax], ecx
	je	SHORT UIPF_Found_It
	VMMcall List_Get_Next
	jnz	UIPF_Loop

UIPF_Error:
	stc
	jmp	short UIPF_Done

UIPF_Found_It:
	VMMcall List_Remove
	VMMcall List_Deallocate
	clc
UIPF_Done:
	popad
	ret

EndProc Unhook_Invalid_Page_Fault


;******************************************************************************
;
;   Page_Fault
;
;   DESCRIPTION:
;
;	Procedures called by this dispatch routine will be called with the
;	following parameters:
;	    EAX = Faulting linear address (what was in CR2 at fault)
;	    EBX = Current VM handle
;	    ECX = Page index of fault
;	    EDX = Linear address of page table entry
;	    EDI -> to IPF_Data structure to fill in for invalid faults
;	    Interrupts enabled
;	    Synchronous services can be called EVEN IF fault from VMM
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;	EBP -> Client registers (MAY POINT TO RING 0 REG STRUCTURE!)
;
;   EXIT:
;	If it returns, Page fault resolved
;
;   USES:
;	All but SEGS
;
;==============================================================================

BeginProc Page_Fault, High_Freq, PUBLIC

	Assert_Cur_VM_Handle ebx

	sub	esp,SIZE IPF_Data
	mov	edi,esp
	mov	[edi.IPF_Flags],0
	mov	[edi.IPF_FaultingVM],ebx

;
;   Find out which page caused the page fault.
;
	mov	esi, [PhysLinearBase]		; Phys Lin base used twice

	mov	edx, cr3			; EDX = Phys addr of page dir
	and	edx, 0FFFFF000h 		; Throw away useless bits
	add	edx, esi			; EDX = Linear addr of page dir
	mov	eax, cr2			; EAX = Linear addr of fault
	mov	[edi.IPF_LinAddr],eax
	mov	ecx, eax
	shr	ecx, 22 			; ECX = Index into page dir
	mov	edx, DWORD PTR [edx][ecx*4]	; EDX = Page dir entry
	testreg edx, P_Pres			; Q: Is dir entry present?
	jz	SHORT PF_Invalid_PD_Entry	;    N: HORRIBLE ERROR!
						;    Y: Find the

	mov	ecx, eax			; ECX -> Faulting lin addr
	shr	ecx, 12 			; ECX = Index (toss low bits)
	mov	[edi.IPF_MapPageNum],ecx
	lea	edi, [ecx*4]			; EDI = Index * 4
	and	edi, 0FFCh			; Mod 4meg for each page table
	and	dx, 0F000h			; Throw away non-address bits
	add	edx, edi			; EDX = Phys addr of PT entry
	add	edx, esi			; EDX = Lin addr of PT entry
	mov	edi,esp
	mov	esi, DWORD PTR [edx]		; Get page table entry
	mov	[edi.IPF_PTEEntry],esi
	testreg esi, P_Pres			; Q: Is page present?
	jnz	PF_Access_Violation		;    Y: Access rights violation

	and	esi, PG_Type			; Mask off all except type bits
PF_Access_Hooked:
;;;;	    shr     esi, 9			    ; Page type index
;;;;	    shl     esi, 2			    ; *4 bytes per table entry
;;;; Combine above
	shr	esi, 7				; ESI = Page type * 4
	push	ecx				; Save this puppy
	VMMcall Begin_Reentrant_Execution	; ECX = Current re-enter count
	xchg	ecx, DWORD PTR [esp]		; Restore ECX / Save count
	sti					; Enable interrupts!
	call	PF_Dispatch_Table[esi]		; Call the handler
	lahf					; Save carry
	pop	ecx
	VMMCall End_Reentrant_Execution 	; Restore old re-enter count
	sahf					; recover carry
	jc	short Inv_Page_Fault
PF_Continue:
	add	esp,SIZE IPF_Data
	ret

;
;   Page directory entry not present.
;
PF_Invalid_PD_Entry:
IFDEF DEBUG
	test	ecx, ecx
	jz	PF_1st_PD_Not_Pres
ENDIF

	Debug_Out "ERROR:  Fault on not present page DIRECTORY entry.  (Lin addr = #EAX)"
	setflag [edi.IPF_Flags],IPF_PgDir
	xor	eax,eax
	mov	[edi.IPF_PTEEntry],eax
	mov	eax,[edi.IPF_LinAddr]
	shr	eax,12
	mov	[edi.IPF_MapPageNum],eax
Inv_Page_Fault:
IFDEF DEBUG
	bt	[Inv_Trapped_Faults],0Eh
	jnc	short Inv_P_NoStop
	debug_out "Invalid page fault trapped at start of fault hook dispatch"
Inv_P_NoStop:
ENDIF
	mov	edi,esp
	mov	ebx, [Cur_VM_Handle]
	cmp	[VMM_Reenter_Count], 0		; Fault from VMM?
	je	SHORT PF_Not_VMM
	SetFlag [edi.IPF_Flags], IPF_VMM
	jmp	SHORT PF_Call_Chain


PF_Not_VMM:
.ERRNZ	IPF_PM-(IPF_V86 SHR 1)
	mov	ecx, IPF_PM
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT PF_Set_Flags
	add	ecx, ecx
PF_Set_Flags:
	or	[edi.IPF_Flags], ecx
PF_Call_Chain:
	mov	esi, [PF_Call_List]
	or	esi, esi
	jz	short PF_Chain_Done
	VMMCall List_Get_First
	jz	SHORT PF_Chain_Done
PF_Call_Loop:
	pushad
	call	DWORD PTR [eax]
	popad					; Q: Did it handle the fault?
	jnc	DEBFAR PF_Continue		;    Y: Good!  Done
	VMMcall List_Get_Next			;    N: Q: More in chain?
	jnz	SHORT PF_Call_Loop		;	   Y: Keep calling
    ;
    ; Nobody in the invalid Page fault hook chain did anything with this fault.  Now chain to the
    ; Call old-style 3.0 handlers (probably the DPMI reflector code).
    ;
PF_Chain_Done:
	add	esp, SIZE IPF_Data
	mov	esi, 14 * 4			; Page fault is exception 14
	cmp	[VMM_Reenter_Count], 0
	je	SHORT PF_Chain_V86_Or_PM
	jmp	[VMM_Page_Fault_Chain]

PF_Chain_V86_Or_PM:
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT PF_Chain_PM
	jmp	[V86_Page_Fault_Chain]

PF_Chain_PM:
	jmp	[PM_Page_Fault_Chain]

;
;   Access rights violation.
;
PF_Access_Violation:
	and	esi, PG_Type			; Mask off all except type bits
	cmp	esi, PgT_HOOKED 		; Q: Is it a HOOKED page?
	je	PF_Access_Hooked		;    Y: Treat like not present
	trace_Out "ERROR:  Access rights violation page fault at lin addr #EAX"
	debug_out "        non-hooked page"
	setflag [edi.IPF_Flags],IPF_InvTyp
	jmp	Inv_Page_Fault

IFDEF DEBUG
;------------------------------------------------------------------------------
;
;   DEBUG ONLY CODE.  If a page fault occurs on the first page directory entry
;   under debug it is due to the 3.1 low memory access stray pointer code.
;   This code will warn the user about the faulting instruction.
;
;   If no debugger is installed, this debug feature will automatically turn
;   itself off so that 1000000 debug-outs don't go to the user's terminal.
;
;------------------------------------------------------------------------------

PF_1st_PD_Not_Pres:
	pushad
	%OUT Don't always do this by default!
	mov	[PD0_Debug_Enabled], False

	mov	ecx, cr3
	mov	edx, ecx			; EDX = Phys addr of page dir
	and	edx, 0FFFFF000h 		; Throw away useless bits
	add	edx, [PhysLinearBase]		; EDX = Linear addr of page dir
	or	DWORD PTR [edx][0*4], P_Pres	; EDX = Page dir entry
	mov	cr3, ecx

	mov	ecx, [ebp.Client_EIP]
	Trace_Out "WARNING!  Ring 0 access to linear address #EAX"
	Trace_Out "          by ?ECX (#ECX)"

	VMMcall Test_Debug_Installed
	jz	SHORT PF_No_Debugger

	int 1
     ;;;   jmp	   SHORT PF_Reset_1st_Meg

PF_No_Debugger:
	Trace_Out "Since no debugger is loaded, the 1st meg page fault debug feature will be"
	Trace_Out "automatically disabled.  PLEASE EXAMINE THE FAULTING CODE AND FIX IT!"

	mov	[PD0_Debug_Enabled], False

PF_Low_Debug_Exit:
	popad

	add	esp,SIZE IPF_Data
	ret

ENDIF

EndProc Page_Fault



;******************************************************************************
;
;   Bad_Page_Fault
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Faulting linear address (what was in CR2 at fault)
;	EBX = Current VM handle
;	ECX = Page index of fault
;	EDX = Linear address of page table entry
;	EDI -> to IPF_Data structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Bad_Page_Fault

	debug_out "Bad page type, or invalid Hooked page Lin addr #EAX Bad_Page_Fault"
	setflag [edi.IPF_Flags],IPF_InvTyp
	stc
	ret

EndProc Bad_Page_Fault

;******************************************************************************
;
;   Hooked_Page_Fault
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Faulting linear address (what was in CR2 at fault)
;	EBX = Current VM handle
;	ECX = Page index of fault
;	EDX = Linear address of page table entry
;	EDI -> to IPF_Data structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Hooked_Page_Fault, High_Freq

	push	edx
	call	Map_VM_Page_Fault
	pop	edx
	jc	short MMGR_DP_FaultJmp	; Hmm, go try demand page fault for
					;  High fault on Demand handle
	mov	eax, ecx		;  eax = faulting page number
					;   for input to handler
	sub	ecx,PF_Hook_TabStart
	jc	short PF_Hooked_Err
	cmp	ecx,PF_Hook_TabSize
	jae	short PF_Hooked_Err
	call	PF_Hook_Table[ecx*4]	; Exec handler routine
	clc
PF_Done:
	ret

PF_Hooked_Err:
	Debug_Out "Page fault - bad hooked page number #EAX"
PF_Hooked_Err2:
	setflag [edi.IPF_Flags],IPF_InvTyp
	stc
	jmp	short PF_Done

MMGR_DP_FaultJmp:
    ;
    ; Call to Map_VM_Page_Fault nukes EBX if it fails.
    ;
	mov	ebx,[Cur_VM_Handle]
	testmem [edx],P_PRES		; Was this an access rights violation?
IFDEF DEBUG
	jz	short HPFD10
	debug_out "Hooked page access rights page fault on non v86 addr #EAX"
HPFD10:
ENDIF
	jnz	short PF_Hooked_Err2	; Yes, it's an error
	jmp	_MMGR_DP_Fault

EndProc Hooked_Page_Fault


BeginDoc
;******************************************************************************
;
;   Hook_V86_Page
;
;   DESCRIPTION:
;	This service allows VxDs to intercept page faults in portions
;	of the V86 address space of every virtual machine.  It is used
;	by devices such as the Virtual Display Device to detect when
;	particular address ranges are accessed.
;
;	You must specify a page number and address of a call-back routine
;	to this service.  If it is installed successfully, your "hook"
;	will be called every time a page fault occurs in ANY VM on that
;	page.  See the memory manager _Modify_Pages documentation for
;	making hooked pages not present and for registering ownership of
;	pages.
;
;	The call-back routine is responsible for mapping an memory at the
;	location of the page fault or crashing the VM.	In unusual
;	circumstances it may be appropriate to map a null page at the faulting
;	faulting address page. See the memory manager documentation for
;	details on mapping memory and mapping null pages.
;
;	NOTE: Do not rely on the contents of the CR2 (page fault) register.
;	Use the value passed to your call-back in EAX.
;
;   ENTRY:
;	EAX = Page number (Last_VM_Page - 0FFh)
;	ESI = Address of trap routine
;
;   EXIT:
;	If carry flag set then
;	    ERROR:  Invalid page number or page already hooked
;	else
;	    Page hooked
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EAX = Faulting page number
;	EBX = Current VM handle
;	EBP does NOT point to the client register structure.
;
;******************************************************************************
EndDoc

BeginProc Hook_V86_Page, Service

	push	eax
	cmp	eax, [Last_VM_Page]
	jbe	short PF_Hook_Err
	sub	eax, PF_Hook_TabStart
	jc	SHORT PF_Hook_Err
	cmp	eax, PF_Hook_TabSize
	jae	short PF_Hook_Err
	cmp	PF_Hook_Table[eax*4], OFFSET32 Bad_Page_Fault
	jne	short PF_Hook_Err		; If already hooked, err
	mov	PF_Hook_Table[eax*4], esi	; else save rtn addr
	clc
HVMPDone:
	pop	eax
	ret

PF_Hook_Err:
IFDEF DEBUG
	pop	eax
	push	eax
	Debug_Out   "Hook with bad page #EAX, or already hooked"
ENDIF
	stc
	jmp	short HVMPDone

EndProc Hook_V86_Page


;******************************************************************************
;			   D E B U G   O N L Y
;******************************************************************************

IFDEF DEBUG

;******************************************************************************
;
;   PF_ValidateHookPage
;
;	ENTRY:	EAX	= page number(LastV86Page - FFh)
;
;	EXIT:	Carry set if no hook for page
;
;	USES:	Flags
;
;******************************************************************************

BeginProc PF_ValidateHookPage, PUBLIC

	push	eax
	sub	eax, PF_Hook_TabStart
	jc	SHORT PF_VHook_Err
	cmp	eax, PF_Hook_TabSize
	jae	short PF_VHook_Err
	cmp	PF_Hook_Table[eax*4], OFFSET32 Bad_Page_Fault
	je	short PF_VHook_Err
	clc
	jmp	short PF_VHookDn

PF_VHook_Err:
	stc
PF_VHookDn:
	pop	eax
	ret

EndProc   PF_ValidateHookPage

ENDIF


VMM_CODE_ENDS

VMM_ICODE_SEG

VMM_ICODE_ENDS

	END
