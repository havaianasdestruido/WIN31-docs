PAGE 58,132
;******************************************************************************
TITLE VMTRAP.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	VMTRAP.ASM - Trap all IDT faults from protected & real mode
;
;   Version:	2.00
;
;   Date:	13-May-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   13-May-1988 RAL Allow hooking of IDT
;   15-Jun-1988 RAL Moved exit event handling to this file (from Exit_To_VM)
;   21-Jun-1988 RAP debugging hooks to DebugTR.ASM for tracing exceptions
;   16-Nov-1988 RAL Fix for protected mode interrupt call-backs
;   16-Nov-1988 RAL Improved dyna link error message
;   01-Dec-1988 RAL Hook_Device_Service
;   06-Dec-1988 RAL Added profiling to debug version
;   08-Dec-1988 RAL Added Call_Device_Service
;   31-Jan-1989 RAL Split fault table into 3 tables
;   06-Mar-1989 RAL Quick-out for iret to transfer space or V86 break points
;   12-Apr-1989 RAL Removed Call_Device_Service
;   26-Apr-1989 RAL Poll interrupts if VMStat_VxD_Exec flag set
;   04-Aug-1989 RAL Faster + added debugging code for dynalink profiling
;   08-Aug-1989 RAL Optimize, optimize, optimize!
;   12-Mar-1990 ARR Split file up, move stuff to DYNALINK.ASM and VMMVER.ASM
;   16-May-1990 RAL Changes for new faster interrupt reflection code
;   21-Aug-1990 AC  Transfer_Space_Fault made the 5th way to enter ring 0. Code
;                   added to make related changes.
;                                                                         
;==============================================================================

	.386p


	PUBLIC	V86_Fault_Table
	PUBLIC	PM_Fault_Table
	PUBLIC	VMM_Fault_Table
	PUBLIC	IDT_High_Entry_Base

	PUBLIC	V86_Inv_Opcode_Chain
	PUBLIC	V86_GP_Fault_Chain
	PUBLIC	V86_Page_Fault_Chain
	PUBLIC	PM_GP_Fault_Chain
	PUBLIC	PM_Page_Fault_Chain
	PUBLIC	VMM_Page_Fault_Chain
	PUBLIC	Specific_Fault_Dispatch


;==============================================================================
;		  P U B L I C S   F O R   V M M   O N L Y
;------------------------------------------------------------------------------

	PUBLIC	Return_To_VM
	PUBLIC	VMM_Reenter_Count
	PUBLIC	Crit_Poll_Ptr


;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSys.Inc
	INCLUDE ListMacs.Inc
	INCLUDE OptTest.Inc
IFDEF TEFTI
	INCLUDE Tefti.Mac
ENDIF
	.LIST

VMM_CODE_SEG
	EXTRN	V86_GP_Fault_Handler:NEAR	; (GPFAULT.ASM)
	EXTRN	PM_GP_Fault_Handler:NEAR	; (GPFAULT.ASM)
	EXTRN	Page_Fault:NEAR 		; (PFAULT.ASM)
	EXTRN	Schedule_NMI_Event:NEAR 	; (EVENT.ASM)
	EXTRN	Process_NMI_Events:NEAR 	; (EVENT.ASM)
	EXTRN	V86_Invalid_Opcode:NEAR 	; (VMMUTIL.ASM)
	EXTRN	Transfer_Space_Fault_Stack_Set:NEAR; (VMMUTIL.ASM)
	EXTRN	I31_PM_Fault_Hook:NEAR		; (INT31.ASM)
	EXTRN	Dyna_Link:NEAR			; (DYNALINK.ASM)
	EXTRN	Em_V86_Int_Common:NEAR
	EXTRN	Emulate_V86_Int:NEAR
VMM_CODE_ENDS

VMM_DATA_SEG
	EXTRN	System_Time:DWORD
	EXTRN	V86_Int_Table:DWORD
	EXTRN	Inst_Page_Owner:DWORD
	EXTRN	Scheduled_AE_Counts:DWORD
	EXTRN	Global_AE_Count:WORD
	EXTRN	Local_AE_Count:WORD
	EXTRN	Global_Event_List:DWORD
	EXTRN	GC_Owner:DWORD
	EXTRN	GP_Decode_Exc_Handler:DWORD
	EXTRN	GP_Decode_Prefix_Exc:DWORD

IFDEF DEBUG
	EXTRN	GC_Claim_Count:DWORD
ENDIF
VMM_DATA_ENDS


VMM_DATA_SEG

Exception_Handler_List	dd	0
VMM_Reenter_Count	dd	0
V86_Inv_Opcode_Chain	dd	?
V86_GP_Fault_Chain	dd	?
V86_Page_Fault_Chain	dd	?
PM_GP_Fault_Chain	dd	?
PM_Page_Fault_Chain	dd	?
VMM_Page_Fault_Chain	dd	?

;------------------------------------------------------------------------------

V86_Fault_Table LABEL DWORD
	dd	OFFSET32 Reflect_V86_Int	; 00h - Divide by 0
	dd	OFFSET32 Reflect_V86_Int	; 01h - Single step
	dd	OFFSET32 Non_Maskable_Int	; 02h - NMI
	dd	OFFSET32 Reflect_V86_Int	; 03h - Breakpoint
	dd	OFFSET32 Reflect_V86_Int	; 04h - Into Detected Overflow
	dd	OFFSET32 Reflect_V86_Int	; 05h - Bound Range Exceeded
	dd	OFFSET32 Bad_V86_Fault		; 06h - Invalid opcode
	dd	OFFSET32 Reflect_V86_Int	; 07h - Coprocessor not avail
	dd	OFFSET32 Bad_V86_Fault		; 08h - Double fault
	dd	OFFSET32 Bad_V86_Fault		; 09h - Coprocessor seg overrun
	dd	OFFSET32 Bad_V86_Fault		; 0Ah - Invaid TSS
	dd	OFFSET32 Bad_V86_Fault		; 0Bh - Segment not present
	dd	OFFSET32 Bad_V86_Fault		; 0Ch - Stack fault
	dd	OFFSET32 Bad_V86_Fault		; 0Dh - General Protection fault
	dd	OFFSET32 Bad_V86_Fault		; 0Eh - Page fault
REPT Num_IDT_Entries - (($-V86_Fault_Table) / 4)
	dd	OFFSET32 Bad_V86_Fault
ENDM

;------------------------------------------------------------------------------


PM_Fault_Table LABEL DWORD
	dd	OFFSET32 I31_PM_Fault_Hook
	dd	OFFSET32 I31_PM_Fault_Hook
	dd	OFFSET32 Non_Maskable_Int	; 02h - NMI
	dd	1Dh dup (OFFSET32 I31_PM_Fault_Hook)
REPT Num_IDT_Entries - (($-PM_Fault_Table) / 4)
	dd	OFFSET32 Bad_PM_Fault
ENDM

;------------------------------------------------------------------------------


VMM_Fault_Table LABEL DWORD
	dd	OFFSET32 Bad_VMM_Fault		; 00h - Divide by 0
	dd	OFFSET32 Ignore_Fault		; 01h - Single step
	dd	OFFSET32 Non_Maskable_Int	; 02h - NMI
	dd	OFFSET32 Ignore_Fault		; 03h - Breakpoint
	dd	OFFSET32 Bad_VMM_Fault		; 04h - Into Detected Overflow
	dd	OFFSET32 Bad_VMM_Fault		; 05h - Bound Range Exceeded
	dd	OFFSET32 Bad_VMM_Fault		; 06h - Invalid opcode
	dd	OFFSET32 Bad_VMM_Fault		; 07h - Coprocessor not avail
	dd	OFFSET32 Bad_VMM_Fault		; 08h - Double fault
	dd	OFFSET32 Bad_VMM_Fault		; 09h - Coprocessor seg overrun
	dd	OFFSET32 Bad_VMM_Fault		; 0Ah - Invaid TSS
	dd	OFFSET32 Bad_VMM_Fault		; 0Bh - Segment not present
	dd	OFFSET32 Bad_VMM_Fault		; 0Ch - Stack fault
	dd	OFFSET32 Bad_VMM_Fault		; 0Dh - General Protection fault
	dd	OFFSET32 Bad_VMM_Fault		; 0Eh - Page fault
	dd	OFFSET32 Bad_VMM_Fault		; 0Fh - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 10h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 11h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 12h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 13h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 14h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 15h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 16h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 17h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 18h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 19h - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 1Ah - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 1Bh - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 1Ch - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 1Dh - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 1Eh - Intel reserved
	dd	OFFSET32 Bad_VMM_Fault		; 1Fh - Intel reserved
	dd	OFFSET32 Dyna_Link		; 20h - VMM dyna link interrupt
	dd	OFFSET32 Bad_VMM_Fault		; 21h

.errnz Win386_Query_Int - 22h
IFDEF DEBUG
VMM_CODE_SEG
EXTRN	Deb_Server:NEAR
VMM_CODE_ENDS
	dd	OFFSET32 Deb_Server		; 22h - Debug service interrupt
ELSE
	dd	OFFSET32 Ignore_Fault		; 22h - Ignore in non-debug
ENDIF

REPT Num_IDT_Entries - (($-VMM_Fault_Table) / 4)
	dd	OFFSET32 Bad_VMM_Fault
ENDM


NMI_Stack	dd	NMI_Stack_Size dup (?)
NMI_Stack_Top	LABEL DWORD
NMI_Handler	dd	OFFSET32 Bogus_NMI_Handler
NMI_Save_ESP	dd	?
NMI_Save_SS	dw	?

Bogus_Crit_Word 	dw	0

Crit_Poll_Ptr		dd	OFFSET32 Bogus_Crit_Word




IFDEF DEBUG
	EXTRN	V86_Int_Count:DWORD

	PUBLIC	V86_Int_Profile
	PUBLIC	PM_Int_Profile
	PUBLIC	VMM_Int_Profile
    ALIGN 4

V86_Int_Profile dd  Num_IDT_Entries dup (0)
PM_Int_Profile dd  Num_IDT_Entries dup (0)
VMM_Int_Profile dd  Num_IDT_Entries dup (0)

;======================================================================
IFDEF TEFTI

	EXTRN	ExcepCnt:DWORD
	PUBLIC	VMM_Time_Flags, VMM_Time_Max_Time, VMM_Time_ExcepCnt

VMM_Time_Flags	       dd      0
VMM_Time_Max_Time      dd      3*1000	       ; 3 milliseconds (in microsec)
VMM_Time_ExcepCnt      dd      0

VMM_TF_Disabled 	equ	1		; VM has ints disabled
VMM_TF_Disabled_Bit	equ	0
VMM_TF_Timing		equ	2		; Timin' be happenin'
VMM_TF_Timing_Bit	equ	1

ENDIF
;======================================================================

ENDIF

VMM_DATA_ENDS

VMM_ICODE_SEG

;******************************************************************************
;
;   Fault_Hook_Init
;
;   DESCRIPTION:
;	This procedure is called immediately after the Sys_Critical_Init
;	control call has been made to all devices.  It hooks all processor
;	faults that Win386 wants to see.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Fault_Hook_Init

	pushad

	mov	eax, OFFSET32 V86_Invalid_Opcode
	xchg	eax, V86_Fault_Table[06h*4]
	mov	[V86_Inv_Opcode_Chain], eax

	mov	eax, OFFSET32 V86_GP_Fault_Handler
	xchg	eax, V86_Fault_Table[0Dh*4]
	mov	[V86_GP_Fault_Chain], eax

	mov	eax, OFFSET32 Page_Fault
	xchg	eax, V86_Fault_Table[0Eh*4]
	mov	[V86_Page_Fault_Chain], eax

	mov	eax, OFFSET32 PM_GP_Fault_Handler
	xchg	eax, PM_Fault_Table[0Dh*4]
	mov	[PM_GP_Fault_Chain], eax

	mov	eax, OFFSET32 Page_Fault
	xchg	eax, PM_Fault_Table[0Eh*4]
	mov	[PM_Page_Fault_Chain], eax

	mov	eax, OFFSET32 Page_Fault
	xchg	eax, VMM_Fault_Table[0Eh*4]
	mov	[VMM_Page_Fault_Chain], eax


	mov	esi, OFFSET32 GP_Decode_Exc_Handler
	VMMcall Install_Exception_Handler

	mov	esi, OFFSET32 GP_Decode_Prefix_Exc
	VMMcall Install_Exception_Handler

	popad
	ret

EndProc Fault_Hook_Init



VMM_ICODE_ENDS



;******************************************************************************
;
;   Process_Enter_Crit_Poll (MACRO)
;
;   DESCRIPTION:
;	This macro is used by all entry points from V86 mode to poll the
;	low critical section status and, if necessary, to enter the critical
;	section for the current VM.
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	None (Crit section may be claimed)
;
;   USES:
;	EDI, ECX, Flags
;
;==============================================================================

Process_Enter_Crit_Poll MACRO
	LOCAL	Crit_State_OK, Dont_Enter_Crit, Crit_Claim_OK, My_Claim_OK, D_S

	mov	edi, [Crit_Poll_Ptr]
	mov	cx, WORD PTR [edi]	; CL = Claim, CH = Taken ID

IFDEF DEBUG
	cmp	ch, cl
	je	SHORT Crit_State_OK
	or	cl, cl
	jz	SHORT Crit_State_OK
	or	ch, ch
	jz	SHORT Crit_State_OK
	Debug_Out "ERROR IN CRIT POLL STATE:  Claim = #CX, Cur VM = #EBX"
Crit_State_OK:
ENDIF
	cmp	ch, cl				; Q: The same?
	je	SHORT Dont_Enter_Crit		;    Y: Done
	or	cl, cl				;    N: Q: Leaving crit?
	jz	SHORT Dont_Enter_Crit		;	   Y: Do at Return_To_Vm

IFDEF DEBUG
;;;;	Queue_Out "Entering crit, status = #AX", ecx
	cmp	[GC_Owner], 0
	je	SHORT Crit_Claim_OK
	cmp	[GC_Owner], ebx
	je	SHORT Crit_Claim_OK
	Debug_Out "ERROR:  About to block VM #EBX on crit from low crit poll!"
Crit_Claim_OK:
ENDIF
	mov	BYTE PTR [edi+1], cl		; Set new owner
	xor	ecx, ecx			; No flags
	VMMcall Begin_Critical_Section		; Claim the crit section

Dont_Enter_Crit:

	ENDM


VMM_CODE_SEG

;******************************************************************************
;
;   Hooked_Int_Dispatch
;
;   DESCRIPTION:
;	This is the main entry point for software interrupts from V86 mode
;	that are hooked by a VxD.  A 2nd entry point:
;	    Int_Dispatch_Must_Do_Crit_Poll
;	is jumped to from the Int_Dispatch code if the crit poll state is not
;	correct.
;
;   ENTRY:
;	Directly from V86 mode through IDT gate
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Hooked_Int_Dispatch, High_Freq

	pushad

;
;   2nd entry point, PUSHAD already done.
;
Int_Dispatch_Must_Do_Crit_Poll LABEL NEAR	; Client EAX already trashed

	mov	eax, [esp.Client_Error]
	sub	eax, OFFSET32 IDT_High_Entry_Base - (0Fh * 8)
	shr	eax, 3

	mov	ebp, esp

IFDEF DEBUG
	.ERRNZ VM_Bit - 11h
	test	BYTE PTR [ebp.Client_EFlags+2],2; Q: Did int come from V86 mode
	jz	ID_From_PMode			;    N: Protected mode fault
ENDIF

	mov	bx, VMM_DSEL
	mov	ds, ebx
	mov	es, ebx
	mov	ebx, [Cur_VM_Handle]
	xchg	esp, [ebx.CB_Task_ESP]
	sti

	Disable_1st_Meg

	Process_Enter_Crit_Poll


IFDEF DEBUG
      ;;;  Queue_Out "V86 Int #AL"


PUBLIC V86_Log_QIn_Hooked_Call
V86_Log_QIn_Hooked_Call:			; debugTr.ASM modified when
	EXTRN	Log_V86_QuickInt_In:NEAR
	call	Log_V86_QuickInt_In		; in logging mode
;;	cmp	eax, OFFSET32 Log_V86_QuickInt_In ; debugTr.ASM modified
IFDEF TEFTI
	call	VMM_Time_In
ENDIF
	inc	V86_Int_Count[eax*4]
	inc	V86_Int_Profile[eax*4]
	call	V86_Int_Table[eax*4]
	jmp	Return_To_VM
ELSE
	push	OFFSET32 Return_To_VM
	jmp	V86_Int_Table[eax*4]
ENDIF


%OUT Ignores VMM doing interrupt!!!!!

IFDEF DEBUG
ID_From_PMode:
	Debug_Out "ERROR: we got here from Pmode while using V86 IDT"
	Fatal_Error
ENDIF

EndProc Hooked_Int_Dispatch




;******************************************************************************
;
;   Int_Dispatch
;
;   DESCRIPTION:
;	This code will reflect an interrupt to V86 mode using the shortest
;	possible code path.  This will only be called for interrupt gates
;	that have priv level 3 and for interrupts that have not been hooked.
;	Note that although it does not enable interrupts, it is possible to
;	page fault and thus enable interrupts.	Therefore, this code must
;	be prepared to process any outstanding events.
;
;	WARNING:  Remember that it is possible to page fault on the move
;		  from the interrupt vector table AND on the client's stack.
;		  Therefore it is possible to have events pending when
;		  we iret even though we never enable interrupts.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

%OUT   FIX THIS CODE LATER!!! old STUFF USED BY SLOW INT REFLECT CODE
%OUT This needs to understand that only SS is loaded!!
IFDEF DEBUG
;;;;Extrn   Log_V86_QuickInt_In:near
PUBLIC	V86_Log_Quick_In_Call
V86_Log_Quick_In_Call:				; debugTr.ASM modified when
;;;;	    call    Log_V86_QuickInt_In 	    ; in logging mode
	cmp	eax, OFFSET32 Log_V86_QuickInt_In ; debugTr.ASM modified
ENDIF
;;;;
;;;;	    call    Emulate_V86_Int
;;;;
IFDEF DEBUG
Extrn	Log_V86_Excep_Out:near
PUBLIC	V86_Log_Quick_Out_Call
;;;;
V86_Log_Quick_Out_Call:
;;;;	    call    Log_V86_Excep_Out
      cmp     eax, OFFSET32 Log_V86_Excep_Out ; debugTr.ASM modified
ENDIF


;------------------------------------------------------------------------------


BeginProc ID_Stack_Wrap

	mov	ax, VMM_DSEL
	mov	ds, ax
	mov	es, ax

	mov	eax, [ebp.Client_Error]
	sub	eax, OFFSET32 IDT_High_Entry_Base - (0Fh * 8)
	shr	eax, 3
IFDEF DEUBG
	call	Emulate_V86_Int
	jmp	ID_Did_Interrupt
ELSE
	push	OFFSET32 ID_Did_Interrupt
	jmp	Emulate_V86_Int
ENDIF

EndProc ID_Stack_Wrap



BeginProc Int_Dispatch, High_Freq

	pushad

;------------------------------------------------------------------------------

	mov	eax, ss:[Crit_Poll_Ptr]
	mov	ax, WORD PTR ss:[eax]
	cmp	ah, al
	jne	DEBFAR Int_Dispatch_Must_Do_Crit_Poll

;------------------------------------------------------------------------------

	mov	ebp, esp

	mov	ebx, ss:[Cur_VM_Handle]
	xchg	esp, ss:[ebx.CB_Task_ESP]

	sti

	movzx	edi, WORD PTR [ebp.Client_ESP]	; EDI -> Client ESP
	sub	edi, 6				; Q: Will stack wrap?
	jb	SHORT ID_Stack_Wrap		;    Y: Take slow code path
						;    N: Reflect interrupt now
;
;   We can reflect this interrupt right now
;
	mov	[ebp.Client_ESP], edi

	movzx	eax, [ebp.Client_SS]
	shl	eax, 4
	add	edi, eax

	mov	eax, [ebp.Client_Error]
	sub	eax, OFFSET32 IDT_High_Entry_Base - (0Fh * 8)
	shr	eax, 1			; EAX = Int # * 4
IFDEF DEBUG
	inc	ss:V86_Int_Count[eax]
	inc	ss:V86_Int_Profile[eax]
ENDIF
	mov	eax, ss:[eax]		; EAX = CS:IP of real mode int vector

	xchg	ax, [ebp.Client_IP]	; Set new IP, AX = IRET Client IP
	ror	eax, 16 		; AX = INT handler vector's CS
	xchg	ax, [ebp.Client_CS]	; Set new CS, AX = IRET Client CS
	ror	eax, 16 		; EAX = Old CS:IP
	mov	DWORD PTR ss:[edi], eax ; Set return CS:IP on Client's stack
	mov	eax, [ebp.Client_EFlags]; Flags
	mov	ss:[edi+4], ax		; To Client's stack
;
;   Change IF and TF flags like the hardware would.  At this point AX contains
;   the Client flags.
;
	and	ah, NOT ((TF_Mask OR IF_Mask) SHR 8)
	mov	BYTE PTR [ebp.Client_EFlags+1], ah

ID_Did_Interrupt:
	cli
	cmp	ss:[Scheduled_AE_Counts], 0	; Q: Any events scheduled?
	jne	SHORT ID_Must_Process_Events	;    Y: Process them

	xchg	esp, ss:[ebx.CB_Task_ESP]

	popad

	add	esp, 4
	iretd

;
;   An event has been scheduled while we were simulating the interrupt.
;   This can only be caused by taking a page fault or by an NMI.  In any
;   case, we need to set up a proper client frame and load the DS and ES
;   registers before returning to the VM.
;
ID_Must_Process_Events:
	mov	ax, VMM_DSEL
	mov	ds, eax
	mov	es, eax
	Assert_Cur_VM_Handle ebx

	Disable_1st_Meg

;
;   NOTE:  THIS JUST JUMP TO RETURN_TO_VM, NOT PROCESS_EVENTS, SO THAT ANY
;	   CRITICAL SECTION LEAVE PROCESSING CAN COMPLETE!
;
	jmp	Return_To_VM

EndProc Int_Dispatch


;******************************************************************************
;
;   Process_Events
;
;   NOTE:
;	This procedure would logically belong in the file EVENT.ASM, but
;	in order to minimize code size (and hopefully, execution time),
;	this procedure was placed here so that all jumps to it will be short.
;
;   DESCRIPTION:
;	This procedure is called from VMTrap every time we are about to
;	iret to a virtual machine.  It first services any global events
;	then any NMI events, and finally any VM events scheduled for the
;	current VM.
;
;	NOTE ABOUT NMI EVENTS:	An NMI event is scheduled by incrementing
;	the Global_AE_Count variable but NO EVENT IS PLACED IN THE LIST.
;	this means that, even though the Global_AE_Count > 0, there is
;	actually no event node in the global event list.  This was done
;	because scheduling a NMI event must be an atomic operation.  Whenever
;	Global_AE_Count is modified it must be done by an atomic operation
;	such as inc or dec.
;
;   WARNINGS:
;	This procedure may be re-entered since an event may call Resume_Exec
;	which will call this Return_To_VM which calls this procedure.  Any
;	modification to this code must take this into account.
;
;	THE EVENT PROCEDURES THAT THIS PROCEDURE CALLS MAY NEVER RETURN!
;	Nested execution event handlers "throw away" the contents of the
;	stack.	Be careful to take this into consideration if you change
;	this procedure.
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	Interrupts are disabled
;	All events have been processed.
;
;   USES:
;	Every register and flags
;
;==============================================================================

BeginProc Process_Events, High_Freq

	Assert_Ints_Disabled
	Assert_Cur_VM_Handle ebx

	push	OFFSET32 Return_To_VM		; Event will "return" here
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	cmp	[Global_AE_Count], 0		; Q: Any global events?
	je	SHORT PE_VM_Events		;    N: Test the per-VM events
						;    Y: Process it
	mov	esi, [Global_Event_List]	; Get event from this list
	List_Remove_1st_And_Dealloc edx, edi
	jz	DEBFAR PE_NMI_Event		; If empty then NMI global event
	mov	edi, [eax.AE_Proc_Addr] 	; EDI = Addr of proc to call
	mov	edx, [eax.AE_Ref_Data]		; EDX = Reference data
	dec	[Global_AE_Count]		; One less event
	sti					; Enable interrupts
	jmp	edi				; "Call" the procedure

PE_VM_Events:
	mov	esi, [ebx.CB_VM_Event_List]	; Get event from this list
	List_Remove_1st_And_Dealloc edx, edi
IFDEF DEBUG
	jnz	SHORT PE_Event_List_OK
	Debug_Out "ERROR:  Attempt to remove VM event from empty list!"
	Fatal_Error
PE_Event_List_OK:
ENDIF
	mov	edi, [eax.AE_Proc_Addr] 	; EDI = Addr of proc to call
	mov	edx, [eax.AE_Ref_Data]		; EDX = Reference data
	dec	[Local_AE_Count]		; One less event
	dec	[ebx.CB_AE_Count]		; One less for cur_vm
	sti					; Enable interrupts
	jmp	edi				; "Call" the procedure


;
;   An NMI event was scheduled.  Call all NMI event handlers.
;
PE_NMI_Event:
	mov	[Global_AE_Count], 0		; Nuke NMI events
	jmp	Process_NMI_Events

EndProc Process_Events



;******************************************************************************
;
;   Fault_Dispatch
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

BeginProc Fault_Dispatch, High_Freq, NO_LOG

	pushad
	mov	esi, [esp.Client_Error]
	sub	esi, OFFSET32 IDT_High_Entry_Base - (0Fh * 8)
	shr	esi, 1
;
;   This is a second entry point.  At this point, ESI=4*Fault number and
;   ESP-> Client register structure.
;
Specific_Fault_Dispatch LABEL NEAR
	mov	ebp, esp
	mov	di, VMM_DSEL
	TestMem [ebp.Client_EFlags], VM_Mask	; Q: Did int come from V86 mode
	jz	DEBFAR PMode_Fault		;    N: Protected mode fault

	mov	ds, edi 			; Set DS and ES
	mov	ebx, [Cur_VM_Handle]
	mov	es, edi
	xchg	esp, [ebx.CB_Task_ESP]

	Disable_1st_Meg

	Process_Enter_Crit_Poll
	Assert_Ints_Disabled


IFDEF DEBUG
Extrn	Log_V86_Excep_In:near
PUBLIC	V86_Log_In_Call

V86_Log_In_Call:				; debugTr.ASM modified when
	call	Log_V86_Excep_In		; in logging mode
;;	cmp	eax, OFFSET32 Log_V86_Excep_In	; debugTr.ASM modified
	inc	V86_Int_Profile[esi]
IFDEF TEFTI
	call	VMM_Time_In
ENDIF
ENDIF

	call	V86_Fault_Table[esi]

;------------------------------------------------------------------------------
;
;   This label is jumped to by LOTS of different code.	It processes events
;   and returns to virtual mode.
;
;------------------------------------------------------------------------------
Return_To_VM LABEL NEAR
	mov	ebx, [Cur_VM_Handle]		; This will be used by proc evnt

IFDEF DEBUG
	VMMcall Test_Reenter			; Make sure state OK
	testmem [ebx.CB_VMM_Flags],VM_PostCritInit
	jnz	short RVMD10
	trace_out "At Return_To_VM VM #EBX has not completed Critical Init."
	trace_out "    It is suspected that some VxD is trying to do an Exec_Int"
	trace_out "    before a VM is ready to have interrupts enabled. Do .DS"
	debug_out "    to find out who the culprit is."
RVMD10:
ENDIF


;
;   Check to see if we need to leave the critical section.
;   NOTE:  Changes to this code will require changing Update_Crit_Section_Stat
;	   also!
;
	mov	edi, [Crit_Poll_Ptr]
	mov	cx, WORD PTR [edi]

	cmp	ch, cl				; Q: Taken = Current low claim?
	je	SHORT Check_Events		;    Y: Nothing to do
						;    N: Should need to exit
IFDEF DEBUG
	or	cl, cl
	jnz	SHORT Leave_State_Incorrect
	or	ch, ch
	jnz	SHORT Leave_State_Correct
Leave_State_Incorrect:
	Debug_Out "ERROR AT RETURN_TO_VM:  Crit poll state = #CX -- Invalid"
Leave_State_Correct:
	cmp	[GC_Claim_Count], 0
	jne	SHORT Leave_In_Crit
	Debug_Out "ERROR:  Crit section not claimed at poll exit free crit"
Leave_In_Crit:
ENDIF
;
;   We may have switched away from the VM that wants to leave the critical
;   section.  In this case, we will wait until returning to that VM before
;   leaving the crit section
;
	cmp	ebx, [GC_Owner] 		; Q: Returning to crit owner?
	jne	SHORT Check_Events		;    N: Do nothing

IFDEF DEBUG
	cmp	ch, BYTE PTR [ebx.CB_VMID]
	je	SHORT Leave_ID_OK
	Debug_Out "ERROR: Current crit claim ID invalid, state #CX"
Leave_ID_OK:
ENDIF

	mov	BYTE PTR [edi+1], cl		; Zero taken ID
	VMMcall End_Critical_Section		; Leave this here crit

;
;   Check for events to process
;
Check_Events:
	cli					; Critical section!
	cmp	[Scheduled_AE_Counts], 0	; Q: Any events scheduled?
	%OUT TRY TO GET THIS TO BE A SHORT JUMP!
	jne	Process_Events			;    Y: Process them
						;    N: Return with CLI

;
;   Under the debug version we always need to make sure that page directory
;   entry 0 is forced present.
;
IFDEF DEBUG
	cmp	[PD0_Debug_Enabled], True
	jne	SHORT Dont_Restore_PD0

	pushad
	cmp	[ebx.CB_PD0_Enable_Count], 0
	je	SHORT Reasonable_Count
       %OUT Put this debug-out back in when everything works properly
       ;;; Debug_Out "ERROR:  PD0 enable count is not 0 at return to VM #EBX"

Reasonable_Count:
	mov	eax, cr3
	mov	edx, eax			; EDX = Phys addr of page dir
	and	edx, 0FFFFF000h 		; Throw away useless bits
	add	edx, [PhysLinearBase]		; EDX = Linear addr of page dir
	or	DWORD PTR [edx][0*4], P_Pres	; Make PD present
	mov	cr3, eax

	popad
Dont_Restore_PD0:
ENDIF

;
;   Now, with interrupts DISABLED, iret to the VM
;
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	DEBFAR Return_To_PM

;
;   Returning to V86 mode.
;
IFDEF DEBUG
PUBLIC	V86_Log_Out_Call

V86_Log_Out_Call:
	EXTRN	Log_V86_Excep_Out:NEAR
	call	Log_V86_Excep_Out
;;	cmp	eax, OFFSET32 Log_V86_Excep_Out ; debugTr.ASM modified

;;	  test	  [ebp.Client_EFlags], IF_Mask
;;	  jz	  SHORT DontCheckIOPL
;;	  test	  [ebp.Client_EFlags], IOPL_Mask
;;	  jnz	  SHORT DontCheckIOPL
;;	  Debug_Out "ERROR:  VM Ints enabled at Return_To_VM and IOPL is 0!"
;;DontCheckIOPL:
IFDEF TEFTI
	EXTRN	VMM_DDB:BYTE
	bt	[VMM_DDB.DDB_Flags], DDB_Sys_Crit_Init_Done_Bit
	jnc	SHORT RVM_Dont_Set_IOPL
	testmem [ebp.Client_EFlags], IF_Mask	    ; if VM has int's disabled,
	jnz	SHORT RVM_Dont_Set_IOPL 	    ;	set IOPL = 0 so we see
	and	[ebp.Client_EFlags], NOT IOPL_Mask  ;	it enable ints for
RVM_Dont_Set_IOPL:				    ;	timing
	call	VMM_Time_Out
ENDIF
ENDIF


	xchg	esp, [ebx.CB_Task_ESP]

IFDEF DEBUG
    ;
    ; ON DOS 5.0 the min possible valid CS value is 0001h
    ;
	mov	eax, DWORD PTR [esp.Client_CS]
	or	ax,ax
	jnz	SHORT IRET_Valid_CS
	Debug_Out "OOOOPPPPSSSS!  V86 CS = #AX.  Probably not valid!"
IRET_Valid_CS:
ENDIF

	popad
	add	esp, 4
	iretd


;
;   Interrupt came from protected mode
;
PMode_Fault:
	mov	ebx, cs:[Cur_VM_Handle]
	cmp	ebp, cs:[ebx.CB_Client_Pointer]
	jne	DEBFAR Reenter_VMM
	mov	DWORD PTR [ebp.Client_DS], ds
	mov	ds, edi
	mov	DWORD PTR [ebp.Client_ES], es
	mov	es, edi
	mov	DWORD PTR [ebp.Client_FS], fs
	mov	fs, edi
	mov	DWORD PTR [ebp.Client_GS], gs
	mov	gs, edi

	xchg	esp, [ebx.CB_Task_ESP]

	Disable_1st_Meg

IFDEF DEBUG
Extrn	Log_PM_Excep_In:near
PUBLIC	PM_Log_In_Call

PM_Log_In_Call: 				; debugTr.ASM modified when
	call	Log_PM_Excep_In 		; in logging mode
;;	cmp	eax, OFFSET32 Log_PM_Excep_In	; debugTr.ASM modified
IFDEF TEFTI
	call	VMM_Time_In
ENDIF
	inc	PM_Int_Profile[esi]
	call	PM_Fault_Table[esi]
	jmp	Return_To_VM
ELSE
	push	OFFSET32 Return_To_VM
	jmp	PM_Fault_Table[esi]
ENDIF

Return_To_PM:

IFDEF DEBUG
Extrn	Log_PM_Excep_Out:near
PUBLIC	PM_Log_Out_Call

PM_Log_Out_Call:
	call	Log_PM_Excep_Out
IFDEF TEFTI
	call	VMM_Time_Out
ENDIF
;;	cmp	eax, OFFSET32 Log_PM_Excep_Out	; debugTr.ASM modified
ENDIF

	Assert_Ints_Disabled
	Assert_Cur_VM_Handle ebx    

	xchg	esp, [ebx.CB_Task_ESP]

;
;   Quick-out for transfer space faults.
;
	cmp	[esp.Client_CS], PM_Call_Back_CS
	je	SHORT IRET_To_PM_Transfer_Space

Start_PM_Iret LABEL NEAR
PMIRET_Load_DS:
	mov	ds, DWORD PTR [esp.Client_DS]
PMIRET_Load_ES:
	mov	es, DWORD PTR [esp.Client_ES]
PMIRET_Load_FS:
	mov	fs, DWORD PTR [esp.Client_FS]
PMIRET_Load_GS:
	mov	gs, DWORD PTR [esp.Client_GS]
	popad
	add	esp, 4
PMIRET_Iret_Instruction:
	iretd
End_PM_Iret LABEL NEAR


IRET_To_PM_Transfer_Space:
	mov	ebp, esp
	mov	eax, [esp.Client_EIP]		; Param to next jump
	jmp	Transfer_Space_Fault_Stack_Set

;
;   VMM has been reentered by interrupt within VMM
;
Reenter_VMM:
	cmp	esi, 0Dh*4			; Q: Is this a GP fault?
	je	DEBFAR Reenter_GP_Fault 	; Yes

Reenter_GP_Not_From_IRET:
	push	ds
	mov	ds, edi
	inc	[VMM_Reenter_Count]		; Increment reentrancy flag

	push	es
	mov	es, edi
;
;   NOTE:  We will preserve and restore FS and GS, but there is no need to
;	   set them to any new value.
;
	push	fs
	push	gs


;
;   Part of the
;

IFDEF DEBUG
Extrn	Log_VMM_Excep_In:near, Log_VMM_Excep_Out:near
PUBLIC	VMM_Log_In_Call, VMM_Log_Out_Call

VMM_Log_In_Call:				; debugTr.ASM modified when
	call	Log_VMM_Excep_In		; in logging mode
;;	cmp	eax, OFFSET32 Log_VMM_Excep_In	; debugTr.ASM modified

	push	esi
	push	[ebx.CB_PD0_Enable_Count]
	mov	[ebx.CB_PD0_Enable_Count], 0
	cmp	esi, 0Eh*4			; Q: Page fault?
	je	SHORT Skip_Enable
	cmp	[PhysLinearBase], 0
	je	SHORT Skip_Enable

	%OUT Randomness on re-entrant call for now!
      ;  push	 eax
      ;  push	 edx
      ;  mov	 eax, cr3
      ;  mov	 edx, eax			 ; EDX = Phys addr of page dir
      ;  and	 edx, 0FFFFF000h		 ; Throw away useless bits
      ;  add	 edx, [PhysLinearBase]		 ; EDX = Linear addr of page dir
      ;  or	 DWORD PTR [edx][0*4], P_Pres
      ;  mov	 cr3, eax
      ;  pop	 edx
      ;  pop	 eax

Skip_Enable:

;;	  Disable_1st_Meg
;;Skip_Disable:



	inc	VMM_Int_Profile[esi]
	call	VMM_Fault_Table[esi]


	mov	ebx, [Cur_VM_Handle]
	pop	[ebx.CB_PD0_Enable_Count]

	cmp	[PD0_Debug_Enabled], True
	jne	SHORT PD0_In_Correct_State
	cmp	[PhysLinearBase], 0
	je	SHORT PD0_In_Correct_State
	mov	eax, cr3
	mov	edx, eax			; EDX = Phys addr of page dir
	and	edx, 0FFFFF000h 		; Throw away useless bits
	add	edx, [PhysLinearBase]		; EDX = Linear addr of page dir
	and	DWORD PTR [edx][0*4], NOT P_Pres; Make direecotry entry not pres
	cmp	[ebx.CB_PD0_Enable_Count], 0
	je	SHORT PD0_Must_Reload_CR3
	or	DWORD PTR [edx][0*4], P_Pres
PD0_Must_Reload_CR3:
	mov	cr3, eax

PD0_In_Correct_State:
	pop	esi

VMM_Log_Out_Call:
	call	Log_VMM_Excep_Out
;;	cmp	eax, OFFSET32 Log_VMM_Excep_Out ; debugTr.ASM modified
ELSE
	call	VMM_Fault_Table[esi]
ENDIF

	cli					; Close interrupt window
	dec	[VMM_Reenter_Count]		; Decrement reentrancy count
	pop	gs
	pop	fs
	pop	es
	pop	ds
	popad
	add	esp, 4
	iretd

;
;   A GP fault has occurred inside of Win386.  We will check for GP faults
;   during our IRET processing here.  If the GP did not occur there then
;   we will send the GP fault down the fault chain.
;
Reenter_GP_Fault:
	cmp	[ebp.Client_EIP], OFFSET32 Start_PM_Iret
	jb	Reenter_GP_Not_From_IRET
	cmp	[ebp.Client_EIP], OFFSET32 End_PM_Iret
	jae	Reenter_GP_Not_From_IRET


IFDEF DEBUG
	push	ds
	push	es
	push	fs
	push	gs
	mov	ds, edi
	mov	es, edi
	xchg	esp, [ebx.CB_Task_ESP]
	pushad


	shr	esi, 4
	Trace_Out "ERROR:  GP Fault from VMM when attempting to return to protected mode app"
	cmp	[ebp.Client_EIP], OFFSET32 PMIRET_Iret_Instruction
	je	SHORT Reenter_GP_Ugly
	Trace_Out "        Fault occurred while loading a segment register."
	Trace_Out "        Segment register will be zeroed."
	jmp	SHORT Show_A_Blank_Line
Reenter_GP_Ugly:
	Trace_Out "        Fault occurred at IRET.  Will crash VM"
Show_A_Blank_Line:
	Trace_Out " "

	EXTRN	Show_VM_Debug_Info:NEAR
	call	Show_VM_Debug_Info

	int	1

	popad
	xchg	esp, [ebx.CB_Task_ESP]
	pop	gs
	pop	fs
	pop	es
	pop	ds
ENDIF

	mov	eax, [ebp.Client_EIP]
	mov	ebp, ss:[ebx.CB_Client_Pointer]

	lea	esi, [ebp.Client_DS]
	cmp	eax, OFFSET32 PMIRET_Load_DS
	je	SHORT FD_Reset_Segment
	lea	esi, [ebp.Client_ES]
	cmp	eax, OFFSET32 PMIRET_Load_ES
	je	SHORT FD_Reset_Segment
	lea	esi, [ebp.Client_FS]
	cmp	eax, OFFSET32 PMIRET_Load_FS
	je	SHORT FD_Reset_Segment
	lea	esi, [ebp.Client_GS]
	cmp	eax, OFFSET32 PMIRET_Load_GS
	jne	SHORT FD_Must_Be_From_Iret

FD_Reset_Segment:
	mov	WORD PTR ss:[esi], 0
	popad
	add	esp, 4
	iretd


FD_Must_Be_From_Iret:
	mov	ds, edi
	mov	es, edi
	mov	ebp, [ebx.CB_Client_Pointer]
	mov	esp, ebp
	xchg	esp, [ebx.CB_Task_ESP]

	sti
	mov	eax, 5000h
	xor	ecx, ecx
	VMMcall Close_VM

EndProc Fault_Dispatch




Gen_No_Error_Fault MACRO Fault_Num

BeginProc Trap_&Fault_Num, High_Freq, PUBLIC
	sub	esp, 4
	pushad
	mov	esi, 0&Fault_Num&h*4
	jmp	Specific_Fault_Dispatch
EndProc Trap_&Fault_Num

	ENDM


Gen_Error_Fault MACRO Fault_Num

BeginProc Trap_&Fault_Num, High_Freq, PUBLIC
	pushad
	mov	esi, Fault_Num&h*4
	jmp	Specific_Fault_Dispatch
EndProc Trap_&Fault_Num

	ENDM

Gen_No_Error_Fault 00
Gen_No_Error_Fault 01
;;;Gen_No_Error_Fault 02
Gen_No_Error_Fault 03
Gen_No_Error_Fault 04
Gen_No_Error_Fault 05
Gen_No_Error_Fault 06
Gen_No_Error_Fault 07
Gen_Error_Fault    08
Gen_No_Error_Fault 09
Gen_Error_Fault    0A
Gen_Error_Fault    0B
Gen_Error_Fault    0C
Gen_Error_Fault    0D
IFNDEF DEBUG
Gen_Error_Fault    0E
ELSE
BeginProc Trap_0E, High_Freq, PUBLIC
%OUT generating page_fault handler for faults while on WDEB386's stack
	pushfd
	push	eax
	mov	ax, ss
	cmp	ax, 50h
	jne	skip_deb_chk
	push	ds
	mov	ax, 30h
	mov	ds, ax
	mov	ax, [esp+0]
	Trace_Out 'pfault from debugger  ds = #ax', /nocrlf
	mov	eax, [esp+4]
	Trace_Out 'eax = #eax'
	push	ebx
	push	ebp
	lea	ebp, [esp+16]

	mov	eax, [ebp]
	mov	ebx, [ebp+4]
	Trace_Out '#ebp  #eax #ebx', /nocrlf
	mov	eax, [ebp+8]
	mov	ebx, [ebp+12]
	Trace_Out ' #eax #ebx'
	add	ebp, 16

	mov	eax, [ebp]
	mov	ebx, [ebp+4]
	Trace_Out '#ebp  #eax #ebx', /nocrlf
	mov	eax, [ebp+8]
	mov	ebx, [ebp+12]
	Trace_Out ' #eax #ebx'
	add	ebp, 16

	mov	eax, [ebp]
	mov	ebx, [ebp+4]
	Trace_Out '#ebp  #eax #ebx', /nocrlf
	mov	eax, [ebp+8]
	mov	ebx, [ebp+12]
	Trace_Out ' #eax #ebx'
	add	ebp, 16

	mov	eax, [ebp]
	mov	ebx, [ebp+4]
	Trace_Out '#ebp  #eax #ebx', /nocrlf
	mov	eax, [ebp+8]
	mov	ebx, [ebp+12]
	Trace_Out ' #eax #ebx'
	add	ebp, 16

	pop	ebp
	pop	ebx
	int 1
skip_deb_chk:
	pop	eax
	popfd
	pushad
	mov	esi, 0Eh*4
	jmp	Specific_Fault_Dispatch
EndProc Trap_0E
ENDIF
Gen_No_Error_Fault 0F

PURGE Gen_Error_Fault
PURGE Gen_No_Error_Fault


;******************************************************************************
;
;   Trap_02
;
;   DESCRIPTION:
;	This is the IDT handler for the Non Maskable Interrupt.  It must
;	test to make sure that the current thread of execution is on the
;	Windows/386 stack.  If it is not then it jumps directly to the NMI
;	stack switch code.  Otherwise, it goes thorough the normal fault
;	dispatch code.	This will allow events to be processed normally
;	from NMI faults.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Trap_02, High_Freq, PUBLIC
	sub	esp, 4				; Fake the error code
	pushad					; Save all registers
	mov	bx, ss				; BX = Current stack segment
	cmp	bx, VMM_DSEL			; Q: Win386 stack?
	jne	SHORT NMI_From_Other_Ring0_Stack;    N: Probably on debugger's
	mov	esi, 02h*4			;    Y: Dispatch normally
	jmp	Specific_Fault_Dispatch

;
;   NMI in Ring 0 on stack other than Win386 stack.
;
NMI_From_Other_Ring0_Stack:
	push	ds				; Save all seg registers
	push	es
	push	fs
	push	gs
	mov	bx, VMM_DSEL			; Seg DS, ES = VMM_DSEL
	mov	ds, bx
	mov	es, bx
	xor	ebx, ebx			; Zero FS and GS
	mov	fs, bx
	mov	gs, bx
	call	Non_Maskable_Int		; Handle NMI
	pop	gs				; Done!  Iret immediately
	pop	fs
	pop	es
	pop	ds
	popad
	add	esp, 4
	iretd

EndProc Trap_02




;******************************************************************************
;
;   NOTE:  TRANSFER_SPACE_FAULT is the fifth possible method of entering
;	   ring 0.  All code is in VMMUTIL.ASM for efficency.
;
;******************************************************************************



;******************************************************************************
;
;   WARNING: Be careful about changing the size of the following table or the
;	     macro that generates the entry points.  Hook_V86_Int_Vector
;	     modifies this code at run time when interrupts are hooked!
;
;==============================================================================



Int_Entry_Point MACRO Fault_Num, Type

	nop
	nop
	nop
BeginProc Trap_&Fault_Num, PUBLIC, NO_LOG
	call	NEAR PTR Type&_Dispatch
EndProc Trap_&Fault_Num

	ENDM


IDT_High_Entry_Base LABEL NEAR
	Int_Entry_Point 10, Int
	Int_Entry_Point 11, Int
	Int_Entry_Point 12, Int
	Int_Entry_Point 13, Int
	Int_Entry_Point 14, Int
	Int_Entry_Point 15, Int
	Int_Entry_Point 16, Int
	Int_Entry_Point 17, Int
	Int_Entry_Point 18, Int
	Int_Entry_Point 19, Int
	Int_Entry_Point 1A, Int
	Int_Entry_Point 1B, Int
	Int_Entry_Point 1C, Int
	Int_Entry_Point 1D, Int
	Int_Entry_Point 1E, Int
	Int_Entry_Point 1F, Int
	Int_Entry_Point 20, Fault
	Int_Entry_Point 21, Int
	Int_Entry_Point 22, Fault
	Int_Entry_Point 23, Int
	Int_Entry_Point 24, Int
	Int_Entry_Point 25, Int
	Int_Entry_Point 26, Int
	Int_Entry_Point 27, Int
	Int_Entry_Point 28, Int
	Int_Entry_Point 29, Int
	Int_Entry_Point 2A, Int
	Int_Entry_Point 2B, Int
	Int_Entry_Point 2C, Int
	Int_Entry_Point 2D, Int
	Int_Entry_Point 2E, Int
	Int_Entry_Point 2F, Int
	Int_Entry_Point 30, Int
	Int_Entry_Point 31, Int
	Int_Entry_Point 32, Int
	Int_Entry_Point 33, Int
	Int_Entry_Point 34, Int
	Int_Entry_Point 35, Int
	Int_Entry_Point 36, Int
	Int_Entry_Point 37, Int
	Int_Entry_Point 38, Int
	Int_Entry_Point 39, Int
	Int_Entry_Point 3A, Int
	Int_Entry_Point 3B, Int
	Int_Entry_Point 3C, Int
	Int_Entry_Point 3D, Int
	Int_Entry_Point 3E, Int
	Int_Entry_Point 3F, Int
	Int_Entry_Point 40, Fault
	Int_Entry_Point 41, Fault
	Int_Entry_Point 42, Int
	Int_Entry_Point 43, Fault
	Int_Entry_Point 44, Fault
	Int_Entry_Point 45, Fault
	Int_Entry_Point 46, Fault
	Int_Entry_Point 47, Fault
	Int_Entry_Point 48, Fault
	Int_Entry_Point 49, Fault
	Int_Entry_Point 4A, Fault
	Int_Entry_Point 4B, Fault
	Int_Entry_Point 4C, Fault
	Int_Entry_Point 4D, Fault
	Int_Entry_Point 4E, Fault
	Int_Entry_Point 4F, Fault
	Int_Entry_Point 50, Fault
	Int_Entry_Point 51, Fault
	Int_Entry_Point 52, Fault
	Int_Entry_Point 53, Fault
	Int_Entry_Point 54, Fault
	Int_Entry_Point 55, Fault
	Int_Entry_Point 56, Fault
	Int_Entry_Point 57, Fault
	Int_Entry_Point 58, Fault
	Int_Entry_Point 59, Fault
	Int_Entry_Point 5A, Fault
	Int_Entry_Point 5B, Fault
	Int_Entry_Point 5C, Fault
	Int_Entry_Point 5D, Fault
	Int_Entry_Point 5E, Fault
	Int_Entry_Point 5F, Fault



IFDEF rpT
.RADIX 16
?fault = 10
REPT Num_IDT_Entries - 10
Gen_No_Error_Fault %?fault
?fault = ?fault + 1
ENDM
.RADIX 10
ENDIF

PURGE Int_Entry_Point

;******************************************************************************
;
;   Non_Maskable_Int
;
;   DESCRIPTION:
;	This code makes use of the fact that NMIs will not nest.  It switches
;	stacks to a special NMI stack and calls the first NMI handler.	It
;	then schedules an NMI event, switchs back to the original stack, and
;	returns.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Every register and flags.
;
;==============================================================================

BeginProc Non_Maskable_Int

IFDEF DEBUG
	bt	[Inv_Trapped_Faults],02h
	jnc	short Inv_NMI_NoStop
	debug_out "Invalid NMI fault trapped at start of fault hook dispatch"
Inv_NMI_NoStop:
ENDIF
	mov	[NMI_Save_ESP], esp
	mov	[NMI_Save_SS], ss
	mov	esp, OFFSET32 NMI_Stack_Top
	mov	ax, ds
	mov	ss, ax
	mov	eax, [System_Time]
	call	DWORD PTR [NMI_Handler]
	call	Schedule_NMI_Event
	mov	ss, [NMI_Save_SS]
	mov	esp, [NMI_Save_ESP]
	ret

EndProc Non_Maskable_Int



;******************************************************************************
;
;   Reflect_V86_Int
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

BeginProc Reflect_V86_Int

	sti

	mov	eax, esi
	shr	eax, 2
IFDEF DEBUG
	cmp	eax,11h
	jae	short Inv_NoStop
	bt	[Inv_Trapped_Faults],eax
	jnc	short Inv_NoStop
	debug_out "Invalid V86 fault #AX trapped at start of int simulation"
Inv_NoStop:
ENDIF
	VMMjmp	Simulate_Int

EndProc Reflect_V86_Int



;******************************************************************************
;
;   Bad_V86_Fault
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

BeginProc Bad_V86_Fault

	shr	esi, 2
IFDEF DEBUG
	cmp	esi,11h
	jae	short Inv_Bad_NoStop
	bt	[Inv_Trapped_Faults],esi
	jnc	short Inv_Bad_NoStop
	debug_out "Invalid V86 fault #SI trapped at start of fault hook dispatch"
	jmp	short Inv_Bad_Done

Inv_bad_NoStop:
	Debug_Out "BAD FAULT #SI from V86 mode"
Inv_Bad_Done:
Extrn	StandAloneDebugDump:near
	call	StandAloneDebugDump
ENDIF
	jmp	short Set_Bad_Fault

EndProc Bad_V86_Fault

;******************************************************************************
;
;   Bad_PM_Fault
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES
;
;==============================================================================

BeginProc Bad_PM_Fault

	shr	esi, 2
IFDEF DEBUG
	cmp	esi,11h
	jae	short Inv_Bad_NoStop2
	bt	[Inv_Trapped_Faults],esi
	jnc	short Inv_Bad_NoStop2
	debug_out "Invalid PM fault #SI trapped at start of fault hook dispatch"
	jmp	short Inv_Bad_Done2

Inv_bad_NoStop2:
	Debug_Out "BAD FAULT #SI from protected mode app"
Inv_Bad_Done2:
	call	StandAloneDebugDump
ENDIF
Set_Bad_Fault:
	VMMCall Get_Cur_VM_Handle

	mov	eax,GSDVME_InvalInst
	cmp	esi, 06h			; Q: Invalid Op code?
	je	short BFGtErr			;  Yes
	mov	eax,GSDVME_InvalGpFlt
	cmp	esi, 0Dh			; Q: General protection fault?
	je	short BFGtErr			;  Yes
	mov	eax,GSDVME_InvalPgFlt
	cmp	esi, 0Eh			; Q: Page fault?
	je	short BFGtErr			;  Yes
	mov	eax,GSDVME_InvalFlt
BFGtErr:
	xor	edx,edx
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError	; Set Error

	VMMjmp	Crash_Cur_VM

EndProc Bad_PM_Fault



BeginDoc
;******************************************************************************
;
;   Install_Exception_Handler
;
;   DESCRIPTION:
;	This service installs a ring 0 exception handler
;
;   ENTRY:
;	ESI -> Exception handler structure
;
;   EXIT:
;	Carry clear if exception handler could be installed correctly
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	Exception handler will be called with stack and all registers in same
;	state as when exception occurred.
;
;==============================================================================
EndDoc

BeginProc Install_Exception_Handler, Service

	push	eax
	mov	eax, esi
	xchg	eax, [Exception_Handler_List]
	mov	[esi.EH_Reserved], eax
	pop	eax
	clc
	ret

EndProc Install_Exception_Handler


BeginDoc
;******************************************************************************
;
;   Remove_Exception_Handler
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
EndDoc

BeginProc Remove_Exception_Handler, Service

	push	eax
	mov	eax, [Exception_Handler_List]
	cmp	eax, esi
	je	SHORT REH_Remove_Head

REH_Loop:
	test	eax, eax
	jz	SHORT REH_Bad_Pointer
	cmp	[eax.EH_Reserved], esi
	je	SHORT REH_Found_It
	mov	eax, [eax.EH_Reserved]
	jmp	SHORT REH_Loop

REH_Found_It:
	push	[esi.EH_Reserved]
	pop	[eax.EH_Reserved]
	jmp	SHORT REH_Success

REH_Remove_Head:
	mov	eax, [eax.EH_Reserved]
	mov	[Exception_Handler_List], eax
REH_Success:
	pop	eax
	clc
	ret

REH_Bad_Pointer:
	Debug_Out "Bogus exception handler pointer #ESI passed to Remove_Exception_Handler"
	pop	eax
	stc
	ret

EndProc Remove_Exception_Handler


;******************************************************************************
;
;   Bad_VMM_Fault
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

BeginProc Bad_VMM_Fault


	pushad
	mov	eax, [ebp.Client_EIP]
	mov	ecx, [Exception_Handler_List]

BVF_Except_Loop:
	jecxz	Bad_VMM_Is_Really_Bad
	cmp	eax, [ecx.EH_Start_EIP]
	jb	SHORT BVF_Try_Next
	cmp	eax, [ecx.EH_End_EIP]
	ja	SHORT BVF_Try_Next
	Trace_Out "WARNING:  Fault #SI from ring 0 will be handled by exception handler"
	Debug_Out "          #ECX.  Faulting EIP = #EAX"
	mov	eax, [ecx.EH_Handler]
	mov	[ebp.Client_EIP], eax
	popad
	ret

BVF_Try_Next:
	mov	ecx, [ecx.EH_Reserved]
	jmp	BVF_Except_Loop

Bad_VMM_Is_Really_Bad:
	popad

	shr	esi, 2
IFDEF DEBUG
	cmp	esi,11h
	jae	short Inv_Bad_NoStop3
	bt	[Inv_Trapped_Faults],esi
	jnc	short Inv_Bad_NoStop3
	debug_out "Invalid VMM fault #SI trapped at start of fault hook dispatch"
	jmp	short Inv_Bad_Done3

Inv_bad_NoStop3:
	Debug_Out "BAD FAULT #SI from VMM!"
Inv_Bad_Done3:
	EXTRN	Dump_PM_Frame:NEAR
	call	Dump_PM_Frame
Extrn	StandAloneDebugDumpPause:near
	call	StandAloneDebugDumpPause
ENDIF
	jmp	Set_Bad_Fault

EndProc Bad_VMM_Fault


;******************************************************************************
;
;   Ignore_Fault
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

BeginProc Ignore_Fault

IFDEF DEBUG
	push	esi
	shr	esi, 2
	cmp	esi,11h
	jae	short Inv_Bad_NoStop4
	bt	[Inv_Trapped_Faults],esi
	jnc	short Inv_Bad_NoStop4
	debug_out "Ignoring fault #SI trapped in Ignore_Fault"
Inv_bad_NoStop4:
	pop	esi
ENDIF
	ret

EndProc Ignore_Fault


BeginDoc
;******************************************************************************
;
;   Get_Fault_Hook_Addrs
;
;   DESCRIPTION:
;	Returns the address of the V86 mode, PM app, and VMM re-enter
;	fault handlers for a specified fault.  If the fault does not
;	have a handler then this procedure will return 0.  You can not
;	get the hook address for interrupt 2 (NMI).  You must use the
;	Get/Set_NMI_Handler_Addr services to hook interrupt 2.
;
;   ENTRY:
;	EAX = Interrupt number
;
;   EXIT:
;	If carry clear then
;	    EDX = Address of V86 Mode App fault handler (0 if none installed)
;	    ESI = Address of Prot Mode App fault handler (0 if none installed)
;	    EDI = Address of VMM Re-enter fault handler (0 if none installed)
;	else
;	    ERROR:  Invalid fault number
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Get_Fault_Hook_Addrs, Service

	cmp	eax, Num_IDT_Entries
	jae	SHORT GFHA_Error
	cmp	eax, 2
	je	SHORT GFHA_Error

	mov	edx, V86_Fault_Table[eax*4]
	mov	esi, PM_Fault_Table[eax*4]
	mov	edi, VMM_Fault_Table[eax*4]

	cmp	edx, OFFSET32 Bad_V86_Fault
	je	SHORT GFHA_Zero_V86
	cmp	edx, OFFSET32 Reflect_V86_Int
	jne	SHORT GFHA_Test_PM
GFHA_Zero_V86:
	xor	edx, edx
GFHA_Test_PM:
	cmp	esi, OFFSET32 Bad_PM_Fault
	jne	SHORT GFHA_Test_VMM
	xor	esi, esi
GFHA_Test_VMM:
	cmp	edi, OFFSET32 Bad_VMM_Fault
	je	SHORT GFHA_Zero_VMM
	cmp	edi, OFFSET32 Ignore_Fault
	jne	SHORT GFHA_Exit
GFHA_Zero_VMM:
	xor	edi, edi
GFHA_Exit:
	clc
	ret

GFHA_Error:
	stc
	ret

EndProc Get_Fault_Hook_Addrs

;
;   NOTE: If this .ERRNZ fails then you should change it AND fix the
;   documentation below!
;
.ERRNZ Num_IDT_Entries - 60h

BeginDoc
;******************************************************************************
;
;   Hook_V86_Fault, Hook_PM_Fault, Hook_VMM_Fault
;
;   DESCRIPTION:
;	These services replace the fault handler procedure address with
;	the procedure supplied.  They will return the old fault handler's
;	address or 0 to indicate that there was no previous fault handler.
;	If the value returned in ESI is non-zero then you may chain to
;	the next handler with ALL REGISTERS PRESERVED.	Your handler can
;	"eat" a fault without chaining by executing a near return (not an
;	iret) and can modify EAX, EBX, ECX, EDX, ESI, and EDI.
;
;	If you hook a fault during the Sys_Critical_Init phase of device
;	initialization, your fault handler will be "behind" any VMM fault
;	handler.  If the VMM can not properly handle a fault (for example,
;	a General Protection fault) then it will chain to the next handler.
;	By hooking GP faults during Sys_Critical_Init your VxD can intercept
;	any GP fault that would otherwise crash the current VM.  Any hooks
;	installed after Sys_Critical_Init will be placed "in front of" the
;	default VMM fault handlers.  This allows devices to examine faults
;	before they are processed by the VMM.
;
;	Note that the processor Non Maskable Interrupt (NMI) must be hooked
;	using the Get/Set_NMI_Addr services (do not call Hook_xxx_Fault with
;	EAX = 2).  Also, hardware interrupts should be hooked using the
;	Virtual Programmable Interrupt Controller Device (VPICD).  A VxD
;	should NOT attempt to circumvent the VPICD using these services.
;
;	For version 3.0 of Windows/386 the largest interrupt number available
;	is 4Fh.  Interrupts 00h-1Fh are reserved by Intel for processor faults.
;	Interrupts 20h-3Fh are reserved by Windows/386.  Interrupts 50h-5Fh
;	are used by the VPICD.	Interrupts 40h and 41h are used by the debugger.
;	Interrupts 42h-4Fh are free for use by VxDs.
;
;   ENTRY:
;	EAX = Interrupt number
;	ESI = Procedure offset
;
;   EXIT:
;	If carry clear then
;	    ESI = Old procedure offset (0 if none)
;	else
;	    ERROR:  Invalid fault number in EAX
;
;   USES:
;	ESI, Flags
;
;   CALL-BACK:
;	Interupts disabled
;	EBX = Current VM handle
;	If fault from V86 or PM app then
;	    EBP -> Client_Register_Strucuture
;	else
;	    VMM reentered -- Only asynchronous services may be called.
;	    EBP -> VMM re-entrant fault stack frame
;	If your handler chains then it must preserve ALL registers (even
;	registers NOT documented as entry conditions to this call-back).
;
;==============================================================================
EndDoc

Gen_Hook_Service MACRO Mode

BeginProc Hook_&Mode&_Fault, Service

	cmp	eax, Num_IDT_Entries
	jae	SHORT Hook_&Mode&_Fault_Error
	cmp	eax, 2
	je	SHORT Hook_&Mode&_Fault_Error
	xchg	esi, Mode&_Fault_Table[eax*4]
	cmp	esi, OFFSET32 Bad_&Mode&_Fault
IFIDNI <Mode>, <PM>
	jne	SHORT Hook_&Mode&_Fault_Exit
ELSE
	je	SHORT Hook_&Mode&_Zero_Ret
IFIDNI <Mode>, <VMM>
	cmp	edi, OFFSET32 Ignore_Fault
ELSE
	cmp	esi, OFFSET32 Reflect_&Mode&_Int
ENDIF
	jne	SHORT Hook_&Mode&_Fault_Exit
ENDIF
Hook_&Mode&_Zero_Ret:
	xor	esi, esi

Hook_&Mode&_Fault_Exit:
	clc
	ret

Hook_&Mode&_Fault_Error:
	stc
	ret

EndProc Hook_&Mode&_Fault

	ENDM

;------------------------------------------------------------------------------

Gen_Hook_Service V86
Gen_Hook_Service PM
Gen_Hook_Service VMM

PURGE Gen_Hook_Service

BeginDoc
;******************************************************************************
;
;   Get_NMI_Handler_Addr
;
;   DESCRIPTION:
;	If a VxD needs to hook the Non Maskable Interrupt it must first
;	call this service to get the current NMI handler address, save the
;	address so the current handler can be chained to, and then set the
;	new address.
;
;	Note that your NMI interrupt handler can only touch local data in the
;	device's VxD_LOCKED_DATA_SEG.  It can not touch memory in a VM handle,
;	V86 memory, or any other memory.  It also can not call ANY services
;	INCLUDING services that can be called during normal hardware
;	interrupts.  Because an NMI can occur at any time it is difficult
;	to do much of anything during interrupt time that is guaranteed not
;	to reenter a non-reentrant procedure or muck with a data structure.
;
;	Most NMI handlers will want to have an NMI event handler.  This
;	handler is similar to a normal event handler except that you only
;	need to hook the NMI event chain once instead of scheduling an
;	event every time.  Every NMI event handler will be called every
;	time an NMI occurs.  Thus, most NMI interrupt routines simply
;	detect that the NMI is for them and set a variable which their
;	NMI event handler uses to perform some function.  For example:
;
;	    Initialization:
;		VMMcall Get_NMI_Handler_Addr
;		mov	[NMI_Chain_Addr], esi
;		mov	esi, OFFSET32 My_NMI_Handler
;		VMMcall Set_NMI_Handler_Addr
;		mov	esi, OFFSET32 My_NMI_Event
;		VMMcall Hook_NMI_Event
;		clc
;		ret
;
;
;	    My_NMI_Handler:
;		in	al, My_Stat_Port
;		test	al, My_Int_Mask
;		jz	SHORT MNH_Exit
;		inc	[NMI_From_Me]
;	    MNH_Chain:
;		jmp	[NMI_Chain_Addr]
;
;
;	    My_NMI_Event:
;		xor	al, al
;		xchg	al, [NMI_From_Me]
;		test	al, al
;		jz	SHORT NME_Exit
;		(Do something here -- NMI from my device)
;	    MNE_Exit:
;		ret
;
;       PCs have a latch (port 70h) that must be reset to enable further
;       NMIs.  The PARITY VxD automatically resets this latch to simplify
;       NMI processing for other NMI handlers.  Since the CPU ignores
;       further NMIs until an IRET has been executed for the current NMI,
;       NMI handlers will not be re-entered.  The same guarantee does not
;       hold true for NMI event handlers however.
;
;   ENTRY:
;	None
;
;   EXIT:
;	ESI = Offset of current NMI handler
;
;   USES:
;	ESI, Flags
;
;==============================================================================
EndDoc

BeginProc Get_NMI_Handler_Addr, Service

	mov	esi, [NMI_Handler]
	ret

EndProc Get_NMI_Handler_Addr


BeginDoc
;******************************************************************************
;
;   Set_NMI_Handler_Addr
;
;   DESCRIPTION:
;	See documentation for Get_NMI_Handler_Addr for information on
;	this service.
;
;   ENTRY:
;	ESI = Offset of new NMI handler
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Set_NMI_Handler_Addr, Service

	mov	[NMI_Handler], esi
Bogus_Near_Ret LABEL NEAR
	ret

EndProc Set_NMI_Handler_Addr




BeginDoc
;******************************************************************************
;
;   Get_VMM_Reenter_Count
;
;   DESCRIPTION:
;	This service is used to detemine if the VMM has been re-entered from
;	an interrupt.  The normal situation for re-entering the VMM is from
;	a hardware interrupt, page fault or other processor exception.	Since
;	most VMM services are non-reentrant, this test should be used to
;	determine if other VMM services can be called or wether a global event
;	should be scheduled.  Note that the Call_Global_Event service tests
;	this condition automatically and will schedule an event if the VMM has
;	been re-entered.
;
;   ENTRY:
;	None
;
;   EXIT:
;	ECX = 0 indicates VMM has NOT been re-entered.	If != 0 then
;	ECX = # of times re-entered
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Get_VMM_Reenter_Count, High_Freq, Async_Service

	mov	ecx, [VMM_Reenter_Count]
	ret

EndProc Get_VMM_Reenter_Count


BeginDoc
;******************************************************************************
;
;   Begin_Reentrant_Execution
;
;   DESCRIPTION:
;	THIS IS A VERY DANGEROUS SERVICE.  BE VERY CAREFUL WHEN CALLING IT.
;	Most virtual devices have no reason to use this service.  Do NOT use
;	this service to avoid scheduling events on hardware interrupts.
;
;	It is intended to be used by devices that hook VMM Faults (re-entrant
;	processor exeptions) that must call non-asynchronous VMM or VxD services
;	or execute a VM.  This would be valid to use, for example, if a
;	VxD provided a ring 0 software interrupt interface (although this is NOT
;	RECOMMENDED -- You should provide device services through the Win386
;	dynamic-linking mechanism).  It would be INVALID to use this service
;	during a hardware interrupt (such as a timer or disk interrupt).
;
;   ENTRY:
;	None
;
;   EXIT:
;	ECX = Old reentrancy count (must be passed to End_Reentrant_Execution)
;
;   USES:
;	ECX, Flags
;
;==============================================================================
EndDoc

BeginProc Begin_Reentrant_Execution, Async_Service

	xor	ecx, ecx
	xchg	ecx, [VMM_Reenter_Count]
	ret

EndProc Begin_Reentrant_Execution


BeginDoc
;******************************************************************************
;
;   End_Reentrant_Execution
;
;   DESCRIPTION:
;	A VxD that calls Begin_Reentrant_Execution must call this service
;	before returning.
;
;   ENTRY:
;	ECX = Reentrancy count returned from Begin_Reentrant_Execution
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc End_Reentrant_Execution, Async_Service

	mov	[VMM_Reenter_Count], ecx
	ret

EndProc End_Reentrant_Execution

;------------------------------------------------------------------------------
;
;
;
;------------------------------------------------------------------------------
IFDEF DEBUG

;******************************************************************************
;
;   Bogus_NMI_Handler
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

BeginProc Bogus_NMI_Handler

	Debug_Out "ERROR:  Got to bogus NMI handler"
	ret

EndProc Bogus_NMI_Handler


ELSE
Bogus_NMI_Handler	EQU Bogus_Near_Ret

ENDIF

;==============================================================================

IFDEF DEBUG
IFDEF TEFTI

BeginProc VMM_Time_In, PUBLIC, NO_LOG

	pushfd
	btr	[VMM_Time_Flags], VMM_TF_Timing_Bit	; timing active?
	jnc	SHORT TI_Done

	push	eax
	push	ecx
	push	edx
	timer_end
	shl	edx, 16
	mov	dx, ax
	cmp	edx, [VMM_Time_Max_Time]
	jbe	SHORT TI_In_Range
	mov	eax, [VMM_Time_ExcepCnt]
	mov	ecx, [ExcepCnt]
	Debug_Out "Ints disabled for #EDX us @ #EAX - #ECX"
TI_In_Range:
	pop	edx
	pop	ecx
	pop	eax
TI_Done:
	popfd
	ret

EndProc VMM_Time_In


BeginProc VMM_Time_Out, PUBLIC, NO_LOG

	pushfd
	push	ebx
	btr	[VMM_Time_Flags], VMM_TF_Timing_Bit	; unkn entry to VMM
	jc	SHORT TO_Done				;   if timing flag set
	mov	ebx, [Cur_VM_Handle]
	testmem [ebx.CB_VMM_Flags],VM_PostCritInit
	jz	short TO_Done
	mov	ebx, [ebx.CB_Client_Pointer]	; EBX -> Client frame
	testmem [ebx.Client_EFLAGS], IF_Mask	; Don't time if Int's
	jnz	SHORT TO_Done			;   enabled in VM

	; Ints disabled in VM, start timing

	bts	[VMM_Time_Flags], VMM_TF_Timing_Bit
	push	eax
	push	edx
	mov	eax, [ExcepCnt]
	mov	[VMM_Time_ExcepCnt], eax
	timer_begin
	pop	edx
	pop	eax

TO_Done:
	pop	ebx
	popfd

	ret

EndProc VMM_Time_Out

ENDIF
ENDIF

;==============================================================================


IFDEF DEBUG

VMM_DATA_SEG
	PUBLIC	Inv_Trapped_Faults

Inv_Trapped_Faults	dd	0

FaultNmTable	label	dword
	dd	offset32 Fault00Nm
	dd	offset32 Fault01Nm
	dd	offset32 Fault02Nm
	dd	offset32 Fault03Nm
	dd	offset32 Fault04Nm
	dd	offset32 Fault05Nm
	dd	offset32 Fault06Nm
	dd	offset32 Fault07Nm
	dd	offset32 Fault08Nm
	dd	offset32 Fault09Nm
	dd	offset32 Fault0aNm
	dd	offset32 Fault0bNm
	dd	offset32 Fault0cNm
	dd	offset32 Fault0dNm
	dd	offset32 Fault0eNm
	dd	offset32 Fault0fNm
	dd	offset32 Fault10Nm

Fault00Nm db	 "Divide error    ",0
Fault01Nm db	 "Debug exception ",0
Fault02Nm db	 "Non Mask Int    ",0
Fault03Nm db	 "Debug BreakPnt  ",0
Fault04Nm db	 "Overflow        ",0
Fault05Nm db	 "Bounds Check    ",0
Fault06Nm db	 "Invalid Opcode  ",0
Fault07Nm db	 "Coprocessor     ",0
Fault08Nm db	 "Double Fault    ",0
Fault09Nm db	 "Coprocessor SEG ",0
Fault0aNm db	 "Invalid TSS     ",0
Fault0bNm db	 "Segment Not Prs ",0
Fault0cNm db	 "Stack exception ",0
Fault0dNm db	 "Gen Protection  ",0
Fault0eNm db	 "Page Fault      ",0
Fault0fNm db	 "Reserved        ",0
Fault10Nm db	 "Coprocessor Err ",0

VMM_DATA_ENDS

PUBLIC Dump_Fault_Int_Info

;******************************************************************************
;
;   Dump_Fault_Int_Info
;
;   DESCRIPTION:
;	See documentation for Get_NMI_Handler_Addr for information on
;	this service.
;
;   ENTRY:
;	ESI = Offset of new NMI handler
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Dump_Fault_Int_Info

	pushad

VMM_DF_Agn:
	Trace_Out " "
	trace_out "Select desired Fault Hook function:"
	trace_out "  [0] Print out fault hook information"
	trace_out "  [1] Set invalid fault trap"
	trace_out "        WIN386 allows all sorts of people to hook invalid faults. Unfortunately"
	trace_out "        many fault handlers have bugs in them. This allows you to set a state"
	trace_out "        where invalid faults will stop at an INT 1 inside WIN386 before the"
	trace_out "        dispatch to the fault hooks commences. This allows you to trap invalid"
	trace_out "        faults at the lowest level and trace into the fault handler."
	trace_out "        PLEASE NOTE: With the exception of GP fault, Invalid Opcode fault, and"
	trace_out "        Page fault, exceptions are pretty much invalid if they occur and the"
	trace_out "        default handler gets control. Also note that folks like the debugger"
	trace_out "        who hook faults by changing the IDT entry will disable this."
	trace_out " ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	VMM_DF_Exit
	cmp	al,'0'
	je	VMM_DF_DispHooks
	cmp	al,'1'
	jne	VMM_DF_Agn
	mov	edx,[Inv_Trapped_Faults]
	mov	ecx,11h
	mov	edi, offset32 FaultNmTable
VMM_DF_ChkEnab:
	mov	ebx,ecx
	dec	ebx
	trace_out "Inv Flt trap #BL ",NO_EOL
	mov	esi,dword ptr [edi][ebx*4]
	VMMCall Out_Debug_String	; Print string ESI points to
	bt	edx,ebx
	jnc	short VMM_DF_NotEnab
	trace_out "ENABLED  ",NO_EOL
	jmp	short VMM_DF_SetF

VMM_DF_NotEnab:
	trace_out "DISABLED ",NO_EOL
VMM_DF_SetF:
	trace_out "(D)isab,(E)nab,(S)kp,ESC if done)? ",NO_EOL
	VMMcall In_Debug_Chr
	lahf
	VMMcall Out_Debug_Chr
	Trace_Out " "
	sahf
	jz	VMM_DF_Exit
	or	al,20h
	cmp	al,'s'
	je	short VMM_DF_NoChng
	cmp	al,'d'
	je	short VMM_DF_Disab
	cmp	al,'e'
	jne	short VMM_DF_NoChng
	bts	[Inv_Trapped_Faults],ebx
	jmp	short VMM_DF_NoChng

VMM_DF_Disab:
	btr	[Inv_Trapped_Faults],ebx
VMM_DF_NoChng:
	dec	ecx
	jnz	VMM_DF_ChkEnab
	jmp	VMM_DF_Exit

VMM_DF_DispHooks:
	trace_out	" "
	trace_out	" "
	trace_out	"    V 8 6   F A U L T   H O O K S"
	trace_out	"----------------------------------------"
	trace_out	"FAULT DESCRIPTION       VxD HOOK"
	trace_out	"----------------------------------------"

	mov	esi, offset32 V86_Fault_Table
	mov	edi, offset32 FaultNmTable
	xor	edx, edx
	mov	ecx, 11h
V86FLp:
	cld
	lodsd
	trace_out " #DL   ",NO_EOL
	pushad
	mov	esi,dword ptr [edi][edx*4]
	VMMCall Out_Debug_String	; Print string ESI points to
	popad
	trace_out "  ?EAX"
	inc	edx
	loop	V86FLp

	trace_out	" "
	Trace_Out "[ESC] to exit, anything else for PM fault hooks", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	VMM_DF_Exit

	trace_out	" "
	trace_out	" "
	trace_out	"    P M   F A U L T   H O O K S   C U R R E N T   V M"

	mov	ebx,[Cur_VM_Handle]

	trace_out	"VM #EBX"
	trace_out	"------------------------------------------------------------"
	trace_out	"FAULT DESCRIPTION       VxD HOOK                 PM APP HOOK"
	trace_out	"------------------------------------------------------------"

	lea	ebx, [ebx.CB_I31_Fault_Hook]

	mov	esi, offset32 PM_Fault_Table
	mov	edi, offset32 FaultNmTable
	xor	edx, edx
	mov	ecx, 11h
PMFLp:
	cld
	lodsd
	trace_out " #DL   ",NO_EOL
	pushad
	mov	esi, dword ptr [edi][edx*4]
	VMMCall Out_Debug_String	; Print string ESI points to
	popad

	trace_out <"  ?EAX",09>,NO_EOL

	push	edi
	mov	edi, edx

     ; multiply fault # by 6 bytes per FWORD in CB_I31_Fault_Hook table

	shl	edi, 2			; * 4
	add	edi, edx		; * 5
	add	edi, edx		; * 6

	mov	eax, dword ptr [ebx.edi]
	movzx	edi, word ptr [ebx.edi+4]

	or	edi,edi 		; Hooked?
	jz	short NotHked		; No

	trace_out " (#DI:#EAX) ?DI:EAX",NO_EOL

NotHked:
	pop	edi
	trace_out " "
NextPM:
	inc	edx
	loop	PMFLp

	trace_out	" "
	Trace_Out "[ESC] to exit, anything else for VMM fault hooks", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	VMM_DF_Exit

	trace_out	" "
	trace_out	" "
	trace_out	"    V M M   F A U L T   H O O K S"
	trace_out	"----------------------------------------"
	trace_out	"FAULT DESCRIPTION       VxD HOOK"
	trace_out	"----------------------------------------"

	mov	esi, offset32 VMM_Fault_Table
	xor	edx, edx
	mov	ecx, 11h
VMMFLp:
	cld
	lodsd
	trace_out " #DL   ",NO_EOL
	pushad
	mov	esi,dword ptr [edi][edx*4]
	VMMCall Out_Debug_String	; Print string ESI points to
	popad
	trace_out "  ?EAX"
	inc	edx
	loop	VMMFLp

VMM_DF_Exit:
	popad
	ret

EndProc Dump_Fault_Int_Info

ENDIF

VMM_CODE_ENDS

	END
