PAGE 58,132
;******************************************************************************
TITLE INT31.ASM - Protected Mode API via Int 31h
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	INT31.ASM - Protected Mode API via Int 31h
;
;   Version:	3.00
;
;   Date:	16-May-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   16-May-1989 RAL Moved from VEXECD
;   05-Jun-1989 RAL Fixed bugs in translation services
;   08-Jun-1989 RAL Added memory managment functions
;   19-Jul-1989 RAL Fixed bugs in translation services
;   16-Aug-1989 RAL Added demand paging tuning and physical mapping services
;   11-Sep-1989 RAL Real mode call back addresses work
;   18-Oct-1989 FJ  Fix Allocate & Free DOS memory. Wrote Resize DOS memory
;   12-Dec-1989 FJ  Add memory handle linked list & clean up after App exits
;   14-Dec-1989 FJ  Various protection checks in selector management
;   06-Nov-1990 RAL Added MS-DOS DPMI Extension for 3.1
;   17-Dec-1990 RAP Added Math Coprocessor DPMI Extension for 3.1
;   07-Feb-1991 ERH Added debug register support (function 0Bh)
;   19-Dec-1991 RAL Fixed bug in debug breakpoint code (bug #s 4838 & 10164)
;
;==============================================================================
;
; NOTE: Future additions to int31:
;	- All locked memory for a VM should be unlocked when the VM is
;	  is suspended. The data structure for this can be added to the
;	  memory handle linked list (see note on DOSMGR below)
;	- When accessing a descriptor (especially writing it), make sure the
;	  base address is within the memory owned by the App.
;	- On a similar note, don't free or modify selectors that the App
;	  has not allocated (don't let it touch someone else's selectors)
;	- When an app exits, free all the selectors is has allocated but not
;	  freed (should be fairly easy if the above two points have already
;	  been implemented)
;	- Make the DOSMGR use int31 services (use VxDint) to allocated
;	  memory (it does _PageAllocate calls right now). Then int31 can keep
;	  track of ALL memory owned by an app, and lock/unlock it etc. Also,
;	  we can then remove the code within DOSMGR which keeps track of the
;	  memory blocks allocated, since int31 does this also.
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE Int31.Inc
	INCLUDE DebugSys.Inc
	INCLUDE PageSwap.Inc
	INCLUDE VNETBIOS.Inc
	INCLUDE VPICD.Inc
	INCLUDE OptTest.Inc
	INCLUDE VMCPD.Inc
	.LIST


;******************************************************************************
;		       D A T A	 S T R U C T U R E S
;******************************************************************************

;
;   Real mode call back list structure
;
Real_Mode_CB_Struc STRUC
RMCB_Break_Point	dd	?
RMCB_Proc_Offset	dd	?
RMCB_Struc_Offset	dd	?
RMCB_Proc_Seg		dw	?
RMCB_Struc_Seg		dw	?
RMCB_Stack_Sel		dw	?
Real_Mode_CB_Struc ENDS

;
;   PM App Control Block Structure
;
I31_PM_App_CB_Struc	STRUC
I31_Mem_Block_List	dd	?	; handle to list of mem block handles
I31_DOS_Mem_List	dd	?	; handle to list of DOS mem selectors
I31_PM_App_CB_Struc	ENDS

;
;   Structure for node of Memory Handle List. Used in I31_Mem_Management
;   (Also used for DOS memory selectors - selectors are extended to a DWORD)
;
I31_Mem_List_Node STRUC
	I31_Memory_Handle	dd	?
I31_Mem_List_Node ENDS



;******************************************************************************
;				 R E C O R D S
;******************************************************************************

;
; The following record defines the debug status register.
;
DBG6 RECORD	d6_r1:16,d6_bt:1,d6_bs:1,d6_bd:1,d6_r2:9,d6_b3:1,d6_b2:1,d6_b1:1,d6_b0:1
DBG6_RESERVED	EQU	(MASK d6_r1) OR (MASK D6_r2)

;
; The following record defines the debug control register.
;
DBG7 RECORD	d7_ln3:2,d7_rw3:2,d7_ln2:2,d7_rw2:2,d7_ln1:2,d7_rw1:2,d7_ln0:2,d7_rw0:2,d7_rs:6,d7_ge:1,d7_le:1,d7_g3:1,d7_l3:1,d7_g2:1,d7_l2:1,d7_g1:1,d7_l1:1,d7_g0:1,d7_l0:1
DBG7_RESERVED	EQU	(MASK d7_rs)

;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VMM_DATA_SEG

	EXTRN Debug_Installed:BYTE

IFDEF DEBUG
Extrn	Inv_Trapped_Faults:dword
ENDIF

I31_Fault_Hook_BPs	dd	20h dup (0)

I31_Call_Back_Free_List dd	?

I31_PM_App_CB_Offset	dd	?

I31_Real_To_PM_BP	dd	?
I31_PM_To_Real_BP	dd	?

I31_Real_State_Save_BP	dd	?
I31_PM_State_Save_BP	dd	?


PUBLIC Debug_Regs
;
; A memory image of the debug registers.  The first version assumes
; that we have complete control over the debug registers, so only
; one copy is needed.
;
Debug_Regs	LABEL	DWORD

Num_Watchpoints EQU 4	    ; Only 4 live watchpoints in 386, 486.

DD_DR0		dd	0
DD_DR1		dd	0
DD_DR2		dd	0
DD_DR3		dd	0

DD_DR6		dd	0
DD_DR7		dd	0

VMM_DATA_ENDS


;******************************************************************************
;		   I N I T I A L I Z A T I O N	 C O D E
;******************************************************************************

VMM_ICODE_SEG

;******************************************************************************
;
;   Int31_Sys_Critical_Init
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

BeginProc Int31_Sys_Critical_Init
;
;   Allocate an area in the PM_App_CB_Area for memory block management
;   We need to store the handle to a linked list of memory block handles
;
	mov	ecx, SIZE I31_PM_App_CB_Struc
	VMMcall Allocate_PM_App_CB_Area
	test	eax, eax
	jnz	SHORT I31_PM_App_CB_OK
	Debug_Out "Int31 Mapper ERROR: Could not alloc PM app control block area"
	VMMcall	Fatal_Memory_Error

I31_PM_App_CB_OK:
;
;   Save the offset to the PM app control block
;
	mov	[I31_PM_App_CB_Offset], eax
;
;   Hook the protected mode int 31h vector -- No need to chain since we
;   know we are first (no devices have been called).
;
	mov	esi, OFFSET32 Int31
	VMMcall Allocate_PM_Call_Back
	mov	ecx, eax
	movzx	edx, cx
	shr	ecx, 10h
	mov	eax, 31h
	VMMcall Set_PM_Int_Vector
;
;   Create a list for call back addresses
;
	mov	eax, LF_Alloc_Error
	mov	ecx, SIZE Real_Mode_CB_Struc
	VMMcall List_Create
	mov	[I31_Call_Back_Free_List], esi

;
;   Set first 10h protected mode interrupts to interrupt gates
;
	mov	ecx, 10h
	xor	eax, eax
	or	edx, -1
I31_SCI_Set_Int_Loop:
	VMMcall Set_PM_Int_Type
	inc	eax
	loopd	I31_SCI_Set_Int_Loop

;
;   Allocate call-back break points for translation services
;
	xor	edx, edx			; REF DATA MUST BE ZERO!

	mov	esi, OFFSET32 I31_Real_To_PM_Switch
	VMMcall Allocate_V86_Call_Back
	mov	[I31_Real_To_PM_BP], eax

	mov	esi, OFFSET32 I31_PM_To_Real_Switch
	VMMcall Allocate_PM_Call_Back
	mov	[I31_PM_To_Real_BP], eax

;
;   Allocate state save break point call-backs
;
	mov	esi, OFFSET32 I31_Save_State
	VMMcall Allocate_V86_Call_Back
	mov	[I31_Real_State_Save_BP], eax
	VMMcall Allocate_PM_Call_Back
	mov	[I31_PM_State_Save_BP], eax

;
; Initialize debug registers from data segment memory image.
;
	mov	eax, dr6	    ; load status register
	test	eax, MASK d6_bd     ; ICE-386 active?
	jnz	short Cant_Load_DBG_Regs  ; Guess so.

	call	Load_DBG_Regs	    ; load from data segment image.

Cant_Load_DBG_Regs:

	clc
	ret

EndProc Int31_Sys_Critical_Init

VMM_ICODE_ENDS


;******************************************************************************
;			      M A I N	C O D E
;******************************************************************************

VMM_CODE_SEG

	EXTRN	Get_LDT_Base_Sel:NEAR

;******************************************************************************
;
;   Int31_VM_Not_Executeable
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

BeginProc Int31_VM_Not_Executeable

	pushad
	mov	esi, [ebx.CB_I31_CB_List]
	test	esi, esi
	jz	SHORT I31_VNE_Exit

I31_VNE_Free_Loop:
	VMMcall List_Remove_First
	jz	SHORT I31_VNE_Nuke_List
	call	I31_Free_Real_Mode_Call_Back
	jmp	I31_VNE_Free_Loop

I31_VNE_Nuke_List:
	VMMcall List_Destroy
I31_VNE_Exit:
	popad
	ret

EndProc Int31_VM_Not_Executeable


;******************************************************************************
;
;   Int_31h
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

VMM_DATA_SEG

I31_Jump_Table LABEL DWORD
	dd	OFFSET32 I31_Selector_Management    ;[0]
	dd	OFFSET32 I31_DOS_Mem_Mgt	    ;[1]
	dd	OFFSET32 I31_Int_Serv		    ;[2]
	dd	OFFSET32 I31_Trans_Serv 	    ;[3]
	dd	OFFSET32 I31_Get_Version	    ;[4]
	dd	OFFSET32 I31_Mem_Managment	    ;[5]
	dd	OFFSET32 I31_Page_Lock		    ;[6]
	dd	OFFSET32 I31_Demand_Page_Tuning     ;[7]
	dd	OFFSET32 I31_Phys_Addr_Mapping	    ;[8]
	dd	OFFSET32 I31_Virt_Interrrupt_State  ;[9]
	dd	OFFSET32 I31_Not_Supported	    ;[A]
	dd	OFFSET32 I31_Debug_Register_Support ;[B]
	dd	OFFSET32 I31_Not_Supported	    ;[C]
	dd	OFFSET32 I31_Not_Supported	    ;[D]
	dd	OFFSET32 I31_MCP_Control	    ;[E]

I31_Max_Valid_AH EQU ($-I31_Jump_Table) / 4 - 1

VMM_DATA_ENDS

BeginProc Int31

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	VMMcall Simulate_Iret			; Pop return CS:IP and flags

	mov	eax, [ebp.Client_EAX]
	movzx	ecx, ah
	cmp	cl, I31_Max_Valid_AH
	ja	SHORT I31_Not_Supported
	jmp	I31_Jump_Table[ecx*4]

I31_Failed:
I31_Not_Supported:
	Assert_Client_Ptr ebp
IFDEF	DEBUG
	pushad
	mov	ax,[ebp.Client_AX]
	Trace_Out "Note: INT 31h function #AX failed"
	popad
ENDIF
	or	[ebp.Client_Flags], CF_Mask
	ret

I31_Success:
	Assert_Client_Ptr ebp
	and	[ebp.Client_Flags], NOT CF_Mask
	ret

EndProc Int31


;******************************************************************************
;
;   Int_31h_Begin_PM_App
;
;   DESCRIPTION:
;	This will be called whenever a PM app starts execution.
;	It initializes the PM App Control Block for various memory
;	management tasks (ie: keep track of the memory allocated to
;	this app, and de-allocate it when the app terminates).
;
;   ENTRY:
;	edi -> Current PM App CB Area
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Int_31h_Begin_PM_App

	push	eax
	push	ecx
	push	edi
	push	esi
;
; Create the Mem_Handle list (for I31_Mem_Management)
;
	mov	eax, LF_Alloc_Error	; Flags: return carry if alloc error
	mov	ecx, SIZE I31_Mem_List_Node	; size of nodes for this list
	VMMcall List_Create
	jc	SHORT Int_31h_Begin_PM_App_Exit
;
; Save list handle in PM App Control Block
;
	add	edi, [I31_PM_App_CB_Offset]
	mov	[edi.I31_Mem_Block_List], esi
;
; Create the DOS_Mem_Selector list (for I31_DOS_Mem_Mgmt)
;
	mov	eax, LF_Alloc_Error
	mov	ecx, SIZE I31_Mem_List_Node
	VMMcall	List_Create
	jc	SHORT Int_31h_Begin_PM_App_Exit
;
; Save list handle in PM App Control Block
;
	mov	[edi.I31_DOS_Mem_List], esi

Int_31h_Begin_PM_App_Exit:
	pop	esi
	pop	edi
	pop	ecx
	pop	eax
	ret

EndProc Int_31h_Begin_PM_App


;******************************************************************************
;
;   Int_31h_End_PM_App
;
;   DESCRIPTION:
;	This routine is called when a PM app terminates.
;	We can clean up memory blocks which have been allocated but not
;	de-allocated.
;
;   ENTRY:
;	edi -> Current PM App CB Area
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Int_31h_End_PM_App

	pushad

	add	edi, [I31_PM_App_CB_Offset]
	mov	esi, [edi.I31_Mem_Block_List]
;
; Just in case an app did not go through Begin_PM_App - test the list 
; handle
;
	test	esi, esi
	jz	DEBFAR Int_31h_End_PM_App_Error
;
; Clean up any remaining memory blocks allcated through I31
;
I31_End_PM_App_Walk_List:
	VMMcall List_Remove_First
	jz	SHORT I31_End_PM_App_Destroy
	mov	ecx, [eax]			; get memory block handle
IFDEF DEBUG
	push	ebx
    ;
    ; Prevent annoying "bug reports" about the fact that KRNL386 is a hosebag
    ;	DPMI app that doesn't free its memory.
    ;
	VMMCall Get_Cur_VM_Handle
	VMMCall Test_Sys_VM_Handle
	je	short DoNot
	Trace_Out "Int 31h: App. did not de-allocate memory block #ecx!!!"
DoNot:
	pop	ebx
ENDIF
	VMMcall List_Deallocate			; free node memory
	VMMcall _PageFree, <ecx, 0>		; free memory block
	test	eax, eax			; Q: did it work ?
	jnz	SHORT I31_End_PM_App_Walk_List	;    Y: Good, next mem block
						;    N: oh, oh, error!
IFDEF DEBUG
	Debug_Out "Int_31h_End_PM_App: PageFree Failed."
ENDIF


I31_End_PM_App_Destroy:
	VMMcall List_Destroy
IFDEF DEBUG
	mov	[edi.I31_Mem_Block_List], 0	; just to make sure
ENDIF
;
; Clean up any DOS memory blocks allocated through I31
;
	mov	esi, [edi.I31_DOS_Mem_List]

I31_End_PM_App_Walk_Other:
	VMMcall	List_Get_First
	jz	SHORT I31_End_PM_App_Done
	mov	edx, [eax]			; get DOS mem block selector
IFDEF DEBUG
	push	ebx
    ;
    ; Prevent annoying "bug reports" about the fact that KRNL386 is a hosebag
    ;	DPMI app that doesn't free its memory.
    ;
	VMMCall Get_Cur_VM_Handle
	VMMCall Test_Sys_VM_Handle
	je	short DoNot2
	Trace_Out "Int 31h: App did not de-allocate DOS mem, selector=#edx !!!"
DoNot2:
	pop	ebx
ENDIF
	push	eax
	mov	eax, (Int31_DOS_Mem_Mgt * 0100h) + DOSMem_Free
	VxDint	31h				; int31h to free DOS memory
	pop	eax
	jnc	SHORT I31_End_PM_App_Walk_Other	; It worked, next mem block

; Free DOS mem block failed :
IFDEF DEBUG
	Debug_Out "Int_31h_End_PM_App: PageFree Failed."
ENDIF

I31_End_PM_App_Done:
	VMMcall List_Destroy
IFDEF DEBUG
	mov	[edi.I31_DOS_Mem_List], 0	; just to make sure
ENDIF

I31_End_PM_App_Exit:
	popad
	ret

Int_31h_End_PM_App_Error:
	Trace_Out "Int31_End_PM_App: list handles not allocated!!!"
	jmp	SHORT I31_End_PM_App_Exit

EndProc Int_31h_End_PM_App


;******************************************************************************
;
;   I31_Selector_Management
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

PUBLIC I31_SM_Alloc_Sel
PUBLIC I31_SM_Free_Sel
PUBLIC I31_SM_Seg_To_Sel
PUBLIC I31_SM_Get_Next_Sel_Val
PUBLIC I31_SM_Lock_Sel
PUBLIC I31_SM_Unlock_Sel
PUBLIC I31_SM_Get_Base
PUBLIC I31_SM_Set_Base
PUBLIC I31_SM_Set_Limit
PUBLIC I31_SM_Set_Acc_Bits
PUBLIC I31_SM_Alias_Sel
PUBLIC I31_SM_Get_Desc
PUBLIC I31_SM_Set_Desc
PUBLIC I31_SM_Alloc_Specific_Sel

VMM_DATA_SEG

I31_Sel_Mgt_Jump_Table LABEL DWORD
	dd	OFFSET32 I31_SM_Alloc_Sel
	dd	OFFSET32 I31_SM_Free_Sel
	dd	OFFSET32 I31_SM_Seg_To_Sel
	dd	OFFSET32 I31_SM_Get_Next_Sel_Val
	dd	OFFSET32 I31_SM_Lock_Sel
	dd	OFFSET32 I31_SM_Unlock_Sel
	dd	OFFSET32 I31_SM_Get_Base
	dd	OFFSET32 I31_SM_Set_Base
	dd	OFFSET32 I31_SM_Set_Limit
	dd	OFFSET32 I31_SM_Set_Acc_Bits
	dd	OFFSET32 I31_SM_Alias_Sel
	dd	OFFSET32 I31_SM_Get_Desc
	dd	OFFSET32 I31_SM_Set_Desc
	dd	OFFSET32 I31_SM_Alloc_Specific_Sel

VMM_DATA_ENDS


BeginProc I31_Selector_Management

	cmp	al, SelMgt_Get_Spec_Sel
	ja	I31_Not_Supported
	movzx	eax, al
	jmp	I31_Sel_Mgt_Jump_Table[eax*4]

EndProc I31_Selector_Management


;==============================================================================
;
;   Allocate LDT Selectors
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Alloc_Sel

	VMMcall _BuildDescriptorDWORDs, <0, 0, App_RW_Data, D_GRAN_BYTE, 0>
	movzx	ecx, [ebp.Client_CX]		; ECX = Number of sels to alloc
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, ecx, 0>
	test	eax, eax			; Q: Did it work
	jz	I31_Failed			;    N: Return error
	mov	[ebp.Client_AX], ax
	jmp	I31_Success

EndProc I31_SM_Alloc_Sel


;==============================================================================
;
;   Free LDT Selectors
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Free_Sel

	movzx	ecx, [ebp.Client_bx]
	and	ecx, NOT (011b)			; mask off RPL bits
	call	Get_LDT_Base_Sel
	and	eax, NOT (011b)			; mask off RPL bits
	cmp	ax, cx				; Q: same selector ?
	jne	SHORT VI31_OKsel		;    N: OK, try to free it
	Trace_Out "Int31 Free LDT Selector : *E R R O R* !!!"
	Trace_Out "    You have tried to free the LDT base selector."
	Trace_Out "    We will NOT allow you to do this, and you MUST NOT try."
	Trace_Out "    You may find a way to circumvent this protection mechanism,"
	Trace_Out "    however, we GUARANTEE that all loop-holes will be closed"
	Trace_Out "    by the next rev, and your app. will NOT WORK !!!"
	Debug_Out "****"
	jmp	I31_Failed

VI31_OKsel:
	VMMcall _Free_LDT_Selector, <ebx, ecx, 0>
	test	eax, eax
	jz	I31_Failed
	mov	ax, [ebp.Client_bx]
	cmp	ax, [ebp.Client_DS]
	jne	short VI31_OKDS
	Trace_Out	"Int31_Int31: Freeing Client DS!!!"
	mov	[ebp.Client_DS], 0		; Let him fault, not us!
VI31_OKDS:
	cmp	ax, [ebp.Client_ES]
	jne	I31_Success
	Trace_Out	"Int31_Int31: Freeing Client ES!!!"
	mov	[ebp.Client_ES], 0		; Let him fault, not us!
	jmp	I31_Success

EndProc I31_SM_Free_Sel


;==============================================================================
;
;   Segment to Selector
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Seg_To_Sel

	movzx	eax, [ebp.Client_BX]		; "Segment"
	shl	eax, 4
	mov	ecx, 0FFFFh			; Limit of 64K
	VMMcall Map_Lin_To_VM_Addr		; Q: Can we get the sel?
	jc	I31_Failed			;    N: Return failure
	mov	[ebp.Client_AX], cx		;    Y: Return to client
	jmp	I31_Success

EndProc I31_SM_Seg_To_Sel


;==============================================================================
;
;   Get Increment Value for Next LDT Selector
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Get_Next_Sel_Val

	mov	[ebp.Client_AX], 8
	jmp	I31_Success

EndProc I31_SM_Get_Next_Sel_Val


;==============================================================================
;
;   Lock Selector Memory
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Lock_Sel

	call	I31_SM_Get_Sel_Range
	jc	I31_Failed
	VMMCall _LinPageLock, <eax, esi, 0>
	or	eax, eax
	jz	I31_Failed
	jmp	I31_Success

EndProc I31_SM_Lock_Sel


;==============================================================================
;
;   Unlock Selector Memory
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Unlock_Sel

	call	I31_SM_Get_Sel_Range
	jc	I31_Failed
	VMMCall _LinPageUnlock, <eax, esi, 0>
	or	eax, eax
	jz	I31_Failed
	jmp	I31_Success

EndProc I31_SM_Unlock_Sel


;------------------------------------------------------------------------------
;
;   Called internally by Lock/Unlock selector memory
;
;------------------------------------------------------------------------------


BeginProc I31_SM_Get_Sel_Range

	movzx	esi, [ebp.Client_BX]
	test	esi, 0100b			; Q: is this a GDT selector ?
	jz	SHORT I31_SM_Get_Sel_Range_Error ;   Y: error, can't touch GDT
						;    N: OK, get range...
	VMMCall _SelectorMapFlat, <ebx, esi, 0>
	lsl	esi, esi
IFDEF DEBUG
	jz	SHORT I31_SM_GSL_OK
	Debug_Out "ERROR:  Can not load limit of selector #SI for lock/unlock segment"
I31_SM_GSL_OK:
ENDIF
	jnz	SHORT I31_SM_Error
	add	esi, eax			; Last byte in segment
	shr	eax, 12				; First Page
	shr	esi, 12				; Last Page
	sub	esi, eax
	inc	esi				; Number of pages in segment
	clc
	ret

I31_SM_Get_Sel_Range_Error:
	Trace_Out "Int31 Error : Attempt to Lock/Unlock a GDT selector."
I31_SM_Error:
	stc
	ret

EndProc I31_SM_Get_Sel_Range


;==============================================================================
;
;   Get Selector Base Address
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Get_Base

	movzx	eax, [ebp.Client_BX]
	test	eax, 0100b			; Q: Is this a GDT selector ?
	jz	I31_SM_GDT_Selector		;    Y: go print error, etc.

	VMMcall _SelectorMapFlat, <ebx, eax, 0>
	cmp	eax, -1
	je	I31_Failed
	mov	esi, [ebx.CB_High_Linear]
	cmp	eax, esi			; Q: Below VM's high lin addr?
	jb	SHORT I31_SM_GB_Have_Base	;    Y: Have base
	lea	ecx, [esi+3FFFFFh]		; ECX = High Linear + 4Meg-1
	cmp	eax, ecx			; Q: Above VM's high lin addr?
	ja	SHORT I31_SM_GB_Have_Base	;    Y: Have base
	sub	eax, esi			;    N: Subtract high lin
I31_SM_GB_Have_Base:
	mov	[ebp.Client_DX], ax
	shr	eax, 16
	mov	[ebp.Client_CX], ax
	jmp	I31_Success

EndProc I31_SM_Get_Base


;==============================================================================
;
;
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Set_Base

	movzx	edi, [ebp.Client_BX]
	test	edi, 0100b			; Q: Is this a GDT selector ?
	jz	I31_SM_GDT_Selector		;    Y: go print error, etc.

	VMMcall _GetDescriptor, <edi, ebx, 0>
	mov	ecx, eax
	or	ecx, edx
	jz	I31_Failed
	ror	eax, 16
	mov	ax, [ebp.Client_DX]
	ror	eax, 16
	mov	dl, [ebp.Client_CL]
	rol	edx, 8
	mov	dl, [ebp.Client_CH]
	ror	edx, 8
	VMMcall _SetDescriptor, <edi, ebx, edx, eax, 0>
	test	eax, eax
	jz	I31_Failed
	jmp	I31_Success


EndProc I31_SM_Set_Base


;==============================================================================
;
;   Set Selector Limit (AX=0008h)
;
;------------------------------------------------------------------------------


BeginProc I31_SM_Set_Limit

	mov	si, [ebp.Client_CX]		; high bits of limit
	shl	esi, 16
	mov	si, [ebp.Client_DX]		; low bits of limit

	movzx	edi, [ebp.Client_BX]
	test	edi, 0100b			; Q: Is this a GDT selector ?
	jz	I31_SM_GDT_Selector		;    Y: go print error, etc.

	VMMcall _GetDescriptor, <edi, ebx, 0>
	mov	ecx, eax
	or	ecx, edx
	jz	I31_Failed

	cmp	esi, 100000h			; Q: is limit > 1Mb ?
	jb	SHORT I31_SM_SL_ByteG 		;    N: make it byte granular
						;    Y: page gran. but first:
	push	esi
	and	esi, 0FFFh			; keep low 12 bits
	cmp	esi, 0FFFh			; Q: all low 12 bits set ?
	pop	esi
	jne	I31_Failed			;    N: not pg aligned, ERROR
						;    Y: adjust to pg granular:
	shr	esi, 12				; ESI = # of pages
	bts	edx, 23				; set G-bit (page granular)
	jmp	SHORT I31_SM_SL_Set_Descriptor

	
I31_SM_SL_ByteG:
	btr	edx, 23				; reset G-bit (byte granular)

I31_SM_SL_Set_Descriptor:
	mov	ax, si				; low 16 bits of limit 
	and	esi, 0F0000h			; keep only bits 16 to 19

	and	edx, NOT 0F0000h		; make space for bits 16 to 19
	or	edx, esi
	VMMcall _SetDescriptor, <edi, ebx, edx, eax, 0>
	test	eax, eax
	jz	I31_Failed
	jmp	I31_Success

EndProc I31_SM_Set_Limit


;==============================================================================
;
;   Set Selector Access Rights (AX = 0009h)
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Set_Acc_Bits

	movzx	edi, [ebp.Client_BX]
	test	edi, 0100b			; Q: Is this a GDT selector ?
	jz	I31_SM_GDT_Selector		;    Y: go print error, etc.

	VMMcall _GetDescriptor, <edi, ebx, 0>
	mov	ecx, eax
	or	ecx, edx
	jz	I31_Failed
	mov	ecx, [ebp.Client_ECX]
;
; Test the TYPE and DPL fields, make sure this is a correct descriptor
;
	test	ecx, 010000b			; Q: Data or Code segment ?
	jz	I31_SM_Invalid_Type_DPL		;    N: error

	mov	esi, ecx
	shr	esi, 5			; bring DPL bits to start of byte
	and	esi, 011b		; keep only DPL bits
	cmp	esi, App_Priv_Level		; Q: Is this correct DPL ?
	jne	I31_SM_Invalid_Type_DPL		;    N: error

	mov	dh, cl
	and	ecx, 0F000h
	shl	ecx, 8
	and	edx, NOT 0F00000h
	or	edx, ecx
	VMMcall _SetDescriptor, <edi, ebx, edx, eax, 0>
	test	eax, eax
	jz	I31_Failed
	jmp	I31_Success

EndProc I31_SM_Set_Acc_Bits


;==============================================================================
;
;   Create data segment alias for code segment
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Alias_Sel

	movzx	edi, [ebp.Client_BX]
	VMMcall _GetDescriptor, <edi, ebx, 0>
	mov	ecx, eax
	or	ecx, edx
	jz	I31_Failed
	and	dh, NOT 1111b
	or	dh, 0010b
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, 1, 0>
	test	eax, eax
	jz	I31_Failed
	mov	[ebp.Client_AX], ax
	jmp	I31_Success

EndProc I31_SM_Alias_Sel


;==============================================================================
;
;   Get Descriptor
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Get_Desc

	movzx	eax, [ebp.Client_BX]
	test	eax, 0100b			; Q: Is this a GDT selector ?
	jz	I31_SM_GDT_Selector	;    Y: go print error, etc.

	VMMcall _GetDescriptor, <eax, ebx, 0>
	mov	ecx, eax
	or	ecx, edx
	jz	I31_Failed

	Client_Ptr_Flat edi, es, di
	cld
	stosd
	mov	DWORD PTR [edi], edx
	jmp	I31_Success

EndProc I31_SM_Get_Desc


;==============================================================================
;
;   Set Descriptor
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Set_Desc

	Client_Ptr_Flat esi, es, di
	cld
	lodsd
	mov	edx, DWORD PTR [esi]
;
; Test the TYPE and DPL fields, make sure this is a correct descriptor
;
	test	dh, 010000b		; Q: System segment ?
	jz	I31_SM_Invalid_Type_DPL ;Y: Error

	mov	esi, edx
	shr	esi, 13 		; bring DPL bits to start of byte
	and	esi, 011b		; keep only DPL bits
	cmp	esi, App_Priv_Level	; Q: Is this correct DPL ?
	jne	I31_SM_Invalid_Type_DPL ;N: error

	movzx	ecx, [ebp.Client_BX]
	test	ecx, 0100b		; Q: Is this a GDT selector ?
	jz	I31_SM_GDT_Selector	;Y: go print error, etc.

	VMMcall _SetDescriptor, <ecx, ebx, edx, eax, 0>

	test	eax, eax
	jz	I31_Failed
	jmp	I31_Success

EndProc I31_SM_Set_Desc


;
; The app tried to access a GDT selector. This is not allowed.
;
IFDEF DEBUG
I31_SM_GDT_Selector:
	Trace_Out "Int31 Error: Attempt to access (read or write) a GDT selector."
	jmp	I31_Failed
ELSE
I31_SM_GDT_Selector	EQU	I31_Failed
ENDIF
;
; The app tried to set a descriptor other than code/data or tried to set
; an invalid DPL (ie: not their own CPL).
;
IFDEF DEBUG
I31_SM_Invalid_Type_DPL:
	Trace_Out "Int31 Error: Attempt to set non-code/data selector or "
	Trace_Out "             invalid DPL field."
	jmp	I31_Failed
ELSE
I31_SM_Invalid_Type_DPL	EQU	I31_Failed
ENDIF


;==============================================================================
;
;   AX = 000Dh -- Allocate Specific Selector
;
;------------------------------------------------------------------------------

BeginProc I31_SM_Alloc_Specific_Sel

	VMMcall _BuildDescriptorDWORDs, <0, 0, App_RW_Data, D_GRAN_BYTE, 0>
	movzx	ecx, [ebp.Client_BX]		; ECX = Selector to allocate
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, ecx, ALDTSpecSel>
	test	eax, eax			; Q: Did it work
	jz	I31_Failed			;    N: Return error
	jmp	I31_Success

EndProc I31_SM_Alloc_Specific_Sel


;******************************************************************************
;
;   I31_DOS_Mem_Mgt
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

BeginProc I31_DOS_Mem_Mgt

	cmp	al, DOSMem_Resize
	ja	I31_Not_Supported
	VMMcall Begin_Nest_V86_Exec
	cmp	al, DOSMem_Free
	je	I31_Release_DOS_Block
	ja	I31_Resize_DOS_Block


;------------------------------------------------------------------------------
;
;   AX = 0100h - Allocate DOS memory block
;
;------------------------------------------------------------------------------

	mov	[ebp.Client_AH], 48h
	mov	eax, 21h
	VMMcall Exec_Int
	TestMem [ebp.Client_Flags], CF_Mask	; Q: Did it work?
	jnz	I31_DMM_Error			;    N: Done!  Return error!
						;    Y: Build the selector
	movzx	esi, [ebp.Client_AX]
	movzx	edi, [ebp.Client_BX]
	shl	esi, 4
	shl	edi, 4

	test	edi, edi
	jz	SHORT I31_DMM_Have_Limit
	dec	edi

I31_DMM_Have_Limit:
	VMMcall _BuildDescriptorDWORDs, <esi, edi, App_RW_Data, D_GRAN_BYTE, 0>
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT I31_DMM_32bit_App

; This is a 16-bit app, so we may need to allocate several LDT selectors
; So, determine number of 64K blocks requested (rounding up)
	mov	ecx, edi
	shr	ecx, 16
	inc	ecx
	jmp	SHORT I31_DMM_Alloc_Sels

I31_DMM_32bit_App:
	mov	ecx, 1				; only need to allocate 1 sel.

I31_DMM_Alloc_Sels:
	push	ecx
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, ecx, 0>
	pop	ecx
	test	eax, eax
	jz	I31_DMM_Error
	mov	[ebp.Client_DX], ax
;
; Add the selector to the linked list (used to clean up after the app
; terminates). List handle is in the PM App Control Block
;
	push	edi
	push	esi
	push	ecx
	mov	ecx, eax			; ecx = selector
	VMMcall Get_Cur_PM_App_CB
	add	edi, [I31_PM_App_CB_Offset]
	mov	esi, [edi.I31_DOS_Mem_List]
	VMMcall List_Allocate
	jc	I31_DMM_Error
	mov	[eax], ecx			; save selector in list node
	VMMcall List_Attach
	mov	eax, ecx			; restore selector
	pop	ecx
	pop	esi
	pop	edi

;
;   Set the base of any additional selectors we allocated
;
I31_DMM_Set_Base_Loop:
	dec	ecx				; no. of additional selectors
	jz	I31_DMM_Done			; =0, then all selectors set
     	add  	eax, 8				; next selector
     	add	esi, 10000h			; next base: add 64K
     	push	ecx

	sub	edi, 10000h			; limit = limit - 64K
	mov	ecx, edi			; edi is new limit if...
	cmp	ecx, 10000h			; ...it is < 64K
	jb	SHORT I31_DMM_Change_Descriptor
	mov	ecx, 0FFFFh			; ...else limit is 64K - 1
I31_DMM_Change_Descriptor:
	push	eax				; save selector
	VMMcall _BuildDescriptorDWORDs, <esi, ecx, App_RW_Data, D_GRAN_BYTE, 0>
	mov	ecx, [esp]			; selector to ecx
     	VMMcall _SetDescriptor, <ecx, ebx, edx, eax, 0 >
	pop	eax				; restore selector
	pop	ecx				; restore no. of selectors left
	jmp	SHORT I31_DMM_Set_Base_Loop


;------------------------------------------------------------------------------
;
;   AX =0101h - Release DOS memory block
;
;------------------------------------------------------------------------------

I31_Release_DOS_Block:
;
; Find the list node which describes this DOS memory block and remove it.
; List handle is in the PM App Control Block Area
;
	VMMcall Get_Cur_PM_App_CB
	add	edi, [I31_PM_App_CB_Offset]
	mov	esi, [edi.I31_DOS_Mem_List]
	movzx	ecx, [ebp.Client_DX]		; selector to remove from list
	call	I31_List_Search

IFDEF DEBUG
	jnc	SHORT I31_DMM_Release_DbgOK
	Debug_Out "Int31 Free DOS Mem Block: Block not allocated through Int 31!"
I31_DMM_Release_DbgOK:
ENDIF
	jc	I31_DMM_Error
;
; Remove the node from the list and free up the node memory
;
	VMMcall List_Remove
	VMMcall List_Deallocate
;
; Now perform actual memory block release...
;
	VMMcall _SelectorMapFlat, <ebx, ecx, 0>
	shr	eax, 4
	mov	[ebp.Client_ES], ax
	mov	cx, 4900h
	xchg	cx, [ebp.Client_AX]
	mov	eax, 21h
	VMMcall Exec_Int
	TestMem [ebp.Client_Flags], CF_Mask	; Q: Did it work?
	jnz	I31_DMM_Error			;    N: Done!  Return error!

	mov	[ebp.Client_AX], cx		; Restore original AX
	movzx	esi, [ebp.Client_DX]

	mov	edi, 1
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT I31_RDB_Free_Sel_Loop	; if 32-bit, free only 1 sel
						; else, compute number of									    	
	lsl	edi, esi			; selectors to free
	shr	edi, 16
	inc	edi

I31_RDB_Free_Sel_Loop:
	VMMcall _Free_LDT_Selector, <ebx, esi, 0>
	add	esi, 8
	dec	edi
	jnz	I31_RDB_Free_Sel_Loop
	jmp	I31_DMM_Done

;------------------------------------------------------------------------------
;
;   AX = 0102h - Resize DOS memory block
;
;------------------------------------------------------------------------------

I31_Resize_DOS_Block:

	mov	edi, [ebp.Client_EDX]
	VMMcall _SelectorMapFlat, <ebx, edi, 0>
	mov	esi, eax  		       ; save linear address
	shr	eax, 4			       ; ax contains real-mode segment
	mov	[ebp.Client_ES], ax

	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT I31_DMM_Do_Resize	; if 32-bit, go straight to resize
					; else, we may have to free some sels.

	lsl	ecx, edi		; get current block size (in bytes)
	shr	ecx, 16			; look at high-word (# of 64K blocks)
	mov	edx, [ebp.Client_ebx]	; this is requested size (in para.)
	shr	edx, 12			; # of 64K blocks requested
	push	ecx			; save current # of selectors
	sub	ecx, edx		; # of 64K blocks to remove or...
	pop	edx			; (restore current # of selectors)
	jb	I31_DMM_Grow_Extra_Sel  ; ...add (ie: grew past a 64K limit)

	je	SHORT I31_DMM_Do_Resize	; no selectors to remove

; Release the extra selector(s) (memory block was shrunk past a/several
; 64k limit(s) )

	lea	edx, [edi + edx*8]	; get last LDT selector to block
I31_DMM_Resize_Free_Sel:
	push	edx			; Free_LDT_Selector modifies EDX
	VMMcall	_Free_LDT_Selector, <ebx, edx, 0 >
	pop	edx
	jz	I31_DMM_Error
	sub	edx, 8			; previous selector
	dec	ecx			; number of selctrs to free
	jnz	SHORT I31_DMM_Resize_Free_Sel	; more sels to free

I31_DMM_Do_Resize:
	mov	cx, 4A00h
	xchg	cx, [ebp.Client_AX]
	mov	eax, 21h
	VMMcall Exec_Int
	TestMem [ebp.Client_Flags], CF_Mask	; Q: Did it work?
	jnz	I31_DMM_Error			;    N: Done!  Return error!

; Set new limit on descriptor (if several descriptors: new limit on
; first and last ones)

	mov	eax, esi			; get linear address of base
	mov	edx, [ebp.Client_EBX]		; new size of block (in paras)
	shl	edx, 4				; size in bytes
	dec	edx				; limit = size - 1
	push	edx

	VMMcall _BuildDescriptorDWORDS, <eax, edx, APP_RW_DATA, D_GRAN_BYTE, 0 >
	VMMcall _SetDescriptor, <edi, ebx, edx, eax, 0 >

	pop	edx

	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT I31_DMM_Done	; if 32-bit, we are done!

	mov	eax, esi		; linear address of base
	mov	esi, edx		; get a copy of size of block
	shr	esi, 16			; # of 64K blocks - 1
	jz	SHORT I31_DMM_Done     	; if only 1 block, we are done!

	lea	ecx, [edi + esi*8]	; load sel. to last 64K block
	shl	esi, 16			; multiply by 1K
	lea	eax, [eax + esi]	; base address of last 64K block
	and	edx, 0FFFFh		; size of last block ( < 64K )

	push	ecx			; gets modified by following call!
	VMMcall _BuildDescriptorDWORDS, <eax, edx, APP_RW_DATA, D_GRAN_BYTE, 0 >
	pop	ecx
	VMMcall _SetDescriptor, <ecx, ebx, edx, eax, 0 >


I31_DMM_Done:
	VMMcall End_Nest_Exec
	jmp	I31_Success


I31_DMM_Grow_Extra_Sel:
	Debug_Out "Error -- Can't grow memory block past 64K limit!"
	jmp	SHORT I31_DMM_Error


I31_DMM_Error:
	VMMcall End_Nest_Exec
	jmp	I31_Failed

EndProc I31_DOS_Mem_Mgt



;******************************************************************************
;
;   I31_Int_Serv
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

BeginProc I31_Int_Serv

	cmp	al, Int_Set_PMode_Vec
	ja	I31_Not_Supported
	je	I31_IS_Set_PM_Vector

	cmp	al, Int_Set_Excep_Vec
	ja	I31_IS_Get_PM_Vector
	je	I31_IS_Set_Excep_Vec

	cmp	al, Int_Set_Real_Vec
	ja	SHORT I31_IS_Get_Excep_Vec
	je	SHORT I31_IS_Set_Real_Vec

;------------------------------------------------------------------------------
;
;   AX = 0200h - Get Real Mode Interrupt Vector
;
;------------------------------------------------------------------------------

	movzx	eax, [ebp.Client_BL]
	mov	ecx, DWORD PTR [eax*4]
	mov	[ebp.Client_DX], cx
	shr	ecx, 16
	mov	[ebp.Client_CX], cx
	jmp	I31_Success

;------------------------------------------------------------------------------
;
;   AX = 0201h - Set Real Mode Interrupt Vector
;
;------------------------------------------------------------------------------

I31_IS_Set_Real_Vec:
	mov	cx, [ebp.Client_CX]
	shl	ecx, 16
	mov	cx, [ebp.Client_DX]
	movzx	eax, [ebp.Client_BL]
	mov	DWORD PTR [eax*4], ecx
	jmp	I31_Success

;------------------------------------------------------------------------------
;
;   AX = 0202h - Get Processor Exception Handler Vector
;
;------------------------------------------------------------------------------

I31_IS_Get_Excep_Vec:
	movzx	edx, [ebp.Client_BL]
	cmp	edx, 20h
	jae	I31_Failed
	lea	edi, [edx*2][edx]
	shl	edi, 1
	cmp	WORD PTR [ebx.CB_I31_Fault_Hook][edi][4], 0
	jne	SHORT I31_IS_Hooked
	mov	eax, I31_Fault_Hook_BPs[edx*4]
	test	eax, eax
	jnz	SHORT I31_IS_Have_Hook_BP
	mov	esi, OFFSET32 I31_Fault_Hook_Tail
	VMMcall Allocate_PM_Call_Back
	jc	I31_Failed
	mov	I31_Fault_Hook_BPs[edx*4], eax

I31_IS_Have_Hook_BP:
	movzx	esi, ax
	shr	eax, 16
	mov	WORD PTR [ebx.CB_I31_Fault_Hook][edi][4], ax
	mov	DWORD PTR [ebx.CB_I31_Fault_Hook][edi], esi

I31_IS_Hooked:
	mov	eax, DWORD PTR [ebx.CB_I31_Fault_Hook][edi]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jz	SHORT I31_IS_16_Bit_Call
	mov	[ebp.Client_EDX], eax
	jmp	SHORT I31_IS_Return_Seg

I31_IS_16_Bit_Call:
	mov	[ebp.Client_DX], ax

I31_IS_Return_Seg:
	mov	ax, WORD PTR [ebx.CB_I31_Fault_Hook][edi][4]
	mov	[ebp.Client_CX], ax
	jmp	I31_Success

;------------------------------------------------------------------------------
;
;   AX = 0203h - Set Processor Exception Handler Vector
;
;------------------------------------------------------------------------------

I31_IS_Set_Excep_Vec:
	movzx	edx, [ebp.Client_BL]
	cmp	edx, 20h
	jae	I31_Failed
	lea	edi, [edx*2][edx]
	shl	edi, 1
	mov	eax, [ebp.Client_EDX]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT I31_IS_32_Bit_Call
	movzx	eax, ax
I31_IS_32_Bit_Call:
	mov	DWORD PTR [ebx.CB_I31_Fault_Hook][edi], eax
	mov	ax, [ebp.Client_CX]
	mov	WORD PTR [ebx.CB_I31_Fault_Hook][edi][4], ax
	jmp	I31_Success


;------------------------------------------------------------------------------
;
;   AX = 0204h - Get Protected Mode Interrupt Vector
;
;------------------------------------------------------------------------------

I31_IS_Get_PM_Vector:
	movzx	eax, [ebp.Client_BL]
	VMMcall Get_PM_Int_Vector
	mov	[ebp.Client_CX], cx
	mov	[ebp.Client_DX], dx
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jz	I31_Success
	mov	[ebp.Client_EDX], edx
	jmp	I31_Success

;------------------------------------------------------------------------------
;
;   AX = 0205h - Set Protected Mode Interrupt Vector
;
;------------------------------------------------------------------------------

I31_IS_Set_PM_Vector:
	movzx	eax, [ebp.Client_BL]
	movzx	ecx, [ebp.Client_CX]
	mov	edx, [ebp.Client_EDX]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT I31_IS_SPV_Set_Now
	movzx	edx, dx
I31_IS_SPV_Set_Now:
	VMMcall Set_PM_Int_Vector
	jmp	I31_Success

EndProc I31_Int_Serv



;******************************************************************************
;
;   I31_PM_Fault_Hook
;
;   DESCRIPTION:
;
;   ENTRY:
;	ESI = 4 * Fault number
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc I31_PM_Fault_Hook

	mov	edx, esi
	shr	edx, 2
IFDEF DEBUG
	cmp	edx,11h
	jae	short Inv_Flt_NoStop
    ;
    ; Invalid NMI GP PF are handled by guys who call us
    ;
	cmp	dl,02h
	je	short Inv_Flt_NoStop
	cmp	dl,0Dh
	je	short Inv_Flt_NoStop
	cmp	dl,0Eh
	je	short Inv_Flt_NoStop
	bt	[Inv_Trapped_Faults],edx
	jnc	short Inv_Flt_NoStop
	debug_out "Invalid PM fault #DX trapped at start of I31 fault hook dispatch"
Inv_Flt_NoStop:
ENDIF
	lea	edi, [edx][edx*2]
	shl	edi, 1
	cmp	WORD PTR [ebx.CB_I31_Fault_Hook][edi][4], 0
	je	I31_Fault_Not_Hooked

	mov	eax, DWORD PTR [ebp.Client_SS]
	mov	ecx, [ebp.Client_ESP]
	mov	edx, DWORD PTR [ebp.Client_CS]
	mov	esi, [ebp.Client_EIP]

	VMMcall Begin_Nest_Exec

	sub	[ebp.Client_ESP], 20h

	VMMcall Simulate_Push
	mov	eax, ecx
	VMMcall Simulate_Push

	mov	eax, [ebp.Client_EFlags]
	VMMcall Simulate_Push
	VMMcall Disable_VM_Ints
	ClrFlag [ebp.Client_EFlags], TF_Mask

	mov	eax, edx
	VMMcall Simulate_Push
	mov	eax, esi
	VMMcall Simulate_Push

	mov	eax, [ebp.Client_Error]
	VMMcall Simulate_Push

	mov	edx, DWORD PTR [ebx.CB_I31_Fault_Hook][edi]
	movzx	ecx, WORD PTR [ebx.CB_I31_Fault_Hook][edi][4]
	VMMcall Simulate_Far_Call
	VMMcall Resume_Exec

	VMMcall Simulate_Pop			; Ignore error code

	VMMcall Simulate_Pop
	push	eax
	VMMcall Simulate_Pop
	push	eax

;
;   Restore the flags
;
	VMMcall Simulate_Pop
	mov	ecx, [ebp.Client_EFlags]
	and	ecx, (IF_Mask OR NT_Mask OR RF_Mask OR IOPL_Mask)
	mov	edx, eax
	and	edx, NOT (IF_Mask OR NT_Mask OR RF_Mask OR IOPL_Mask)
	or	ecx, edx
	mov	[ebp.Client_EFlags], ecx
	test	eax, IF_Mask
	jz	SHORT I31_PFH_Disable_Ints
	VMMcall Enable_VM_Ints
	jmp	SHORT I31_PFH_Restore_State

I31_PFH_Disable_Ints:
	VMMcall Disable_VM_Ints

I31_PFH_Restore_State:
	pop	edx
	pop	ecx

	VMMcall Simulate_Pop
	mov	esi, eax
	VMMcall Simulate_Pop

	add	[ebp.Client_ESP], 20h

	VMMcall End_Nest_Exec

	TestMem [ebx.CB_VM_Status], VMStat_PM_Use32
	jnz	SHORT I31_PFH_Restore_Regs
	lar	edi, edx
	test	edi, (D_DEF32 SHL 16)
	jz	SHORT I31_PFH_Restore_Regs
IFDEF DEBUG
	cmp	[ebp.Client_CS], dx
	jne	SHORT I31_PFH_Not_Same
	cmp	[ebp.Client_IP], cx
	jne	SHORT I31_PFH_Not_Same
	cmp	[ebp.Client_SS], ax
	jne	SHORT I31_PFH_Not_Same
	cmp	[ebp.Client_SP], si
	je	SHORT I31_PFH_Are_Same
I31_PFH_Not_Same:
	Debug_Out "WARNING:  CS:EIP or SS:ESP different at end of PM fault hook return to USE32 CS #DX"
I31_PFH_Are_Same:
ENDIF
	jmp	SHORT I31_PFH_Exit

I31_PFH_Restore_Regs:
	mov	[ebp.Client_EIP], ecx
	mov	[ebp.Client_CS], dx
	mov	[ebp.Client_ESP], esi
	mov	[ebp.Client_SS], ax

I31_PFH_Exit:
	ret

;
;   Fault has not been hooked -- Reflect interrupt or crash VM depending
;   on type of fault.
;
I31_Fault_Not_Hooked:
IFDEF DEBUG
	cmp	edx, 0Dh			; Q: General protection fault?
	jne	SHORT I31_Not_GP_Fault		;    N: Just nuke the VM

	Trace_Out "GENERAL PROTECTION VIOLATION"

	cmp	[Debug_Installed], 0
	je	I31_FHT_Crash_VM

	mov	cx, [ebp.Client_CS]
	mov	ebx, [ebp.Client_EIP]
	mov	ax, DS_FORCEDGO
	int	Debug_Serv_Int
	ret

I31_Not_GP_Fault:
ENDIF
	cmp	edx, 7
	ja	I31_FHT_Fatal
	cmp	edx, 6
	je	I31_FHT_Fatal
	mov	eax, edx
	VMMjmp	Simulate_Int

EndProc I31_PM_Fault_Hook


;******************************************************************************
;
;   I31_Fault_Hook_Tail
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM Handle
;	EDX = Fault number
;	EBP -> Client register structure
;
;   EXIT:
;	May reflect int to VM or may crash current VM depending upon fault
;
;   USES:
;
;==============================================================================

Use_16_Frame STRUC
U16_Ret_IP  dw	    ?
U16_Ret_CS  dw	    ?
U16_Error   dw	    ?
U16_IP	    dw	    ?
U16_CS	    dw	    ?
U16_Flags   dw	    ?
U16_SP	    dw	    ?
U16_SS	    dw	    ?
Use_16_Frame ENDS


Use_32_Frame STRUC
U32_Ret_EIP dd	    ?
U32_Ret_CS  dd	    ?
U32_Error   dd	    ?
U32_EIP     dd	    ?
U32_CS	    dd	    ?
U32_EFlags  dd	    ?
U32_ESP     dd	    ?
U32_SS	    dd	    ?
Use_32_Frame ENDS

BeginProc I31_Fault_Hook_Tail

	cmp	edx, 7
	ja	I31_FHT_Fatal
	cmp	edx, 6
	je	I31_FHT_Fatal

	push	fs
	push	gs

	mov	ax, [ebp.Client_SS]
	mov	esi, [ebp.Client_ESP]
	mov	fs, ax
	lsl	eax, eax
	cmp	eax, 10000h
	jae	SHORT I31_FHT_Build_Frame
	movzx	esi, si

I31_FHT_Build_Frame:
	mov	eax, edx
	VMMcall Get_PM_Int_Vector		; CX:EDX = PM int vector

	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT I31_FHT_Use_32

;
;   Special hack for faults from a USE32 code or stack segment while in a
;   16-bit application.  We will always stay in nested execution and reflect
;   the interrupt instead of returning to the original stack.  This will
;   allow the End_Use_Locked_PM_Stack service to correctly restore the
;   original EIP.
;
	push	eax				; Save number of interrupt
	lar	eax, DWORD PTR [esi.U16_SS]
	lar	edi, DWORD PTR [esi.U16_CS]
	or	edi, eax
	test	edi, (D_DEF32 SHL 16)
	pop	eax				; EAX = # of int to reflect
	jnz	SHORT I31_FHT_Nested_Reflect	; If USE32 then nest exec
						; else reflect on app's stack
	mov	gs, fs:[esi.U16_SS]
	movzx	edi, fs:[esi.U16_SP]
	sub	edi, 6
	mov	fs:[esi.U16_SP], di

	xchg	dx, fs:[esi.U16_IP]
	mov	WORD PTR gs:[edi], dx

	xchg	cx, fs:[esi.U16_CS]
	mov	WORD PTR gs:[edi+2], cx

	mov	ax, fs:[esi.U16_Flags]
	mov	WORD PTR gs:[edi+4], ax
	and	fs:[esi.U16_Flags], NOT IF_Mask

	jmp	SHORT I31_FHT_Exit


I31_FHT_Use_32:
	mov	gs, WORD PTR fs:[esi.U32_SS]
	mov	edi, fs:[esi.U32_ESP]
	sub	edi, 12
	mov	fs:[esi.U32_ESP], edi

	xchg	edx, DWORD PTR fs:[esi.U32_EIP]
	mov	DWORD PTR gs:[edi], edx

	xchg	cx, WORD PTR fs:[esi.U32_CS]
	mov	WORD PTR gs:[edi+4], cx

	mov	eax, fs:[esi.U32_EFlags]
	mov	DWORD PTR gs:[edi+8], eax
	and	fs:[esi.U32_EFlags], NOT IF_Mask

I31_FHT_Exit:
	pop	gs
	pop	fs
	VMMjmp	Simulate_Far_Ret

;
;   This interrupt must be reflected on the locked PM stack since the app
;   that caused the exception was a 16-bit app but running on a USE32 code
;   or stack segment.  At this point, EAX = # of interrupt to reflect.
;
I31_FHT_Nested_Reflect:
	VMMcall Begin_Nest_Exec
	VMMcall Exec_Int
	VMMcall End_Nest_Exec
	jmp	I31_FHT_Exit


;
;   Evil bad naughty fault.  Crash current VM.
;
I31_FHT_Fatal:
IFDEF DEBUG
	cmp	edx, 0Dh			; Q: General protection fault?
	jne	SHORT I31_FHT_Crash_VM		;    N: Just nuke the VM

	Trace_Out "GENERAL PROTECTION VIOLATION"
	cmp	[Debug_Installed], 0
	je	SHORT I31_FHT_Crash_VM

;
;   Do a forced go for GP faults.
;

	push	fs
	push	gs

	mov	ax, [ebp.Client_SS]
	mov	esi, [ebp.Client_ESP]
	mov	fs, ax
	lsl	eax, eax
	cmp	eax, 10000h
	jae	SHORT I31_Debug_Test_Mode
	movzx	esi, si

I31_Debug_Test_Mode:
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT I31_Debug_Use_32

	mov	cx, fs:[esi.U16_CS]
	movzx	ebx, fs:[esi.U16_IP]
	jmp	SHORT I31_Debug_Forced_Go

I31_Debug_Use_32:
	mov	cx, WORD PTR fs:[esi.U32_CS]
	mov	ebx, fs:[esi.U32_EIP]

I31_Debug_Forced_Go:
	mov	ax, DS_FORCEDGO			; Stop at faulting instruction
	int	Debug_Serv_Int
	jmp	I31_FHT_Exit

I31_FHT_Crash_VM:
	Debug_Out "ERROR:  VM #EBX caused fault ##DL while executing in protected mode"
ENDIF
	VMMCall Get_Cur_VM_Handle

	mov	eax,GSDVME_InvalInst
	cmp	dl, 06h 			; Q: Invalid Op code?
	je	short I31GtErr			;  Yes
	mov	eax,GSDVME_InvalGpFlt
	cmp	dl, 0Dh 			; Q: General protection fault?
	je	short I31GtErr			;  Yes
	mov	eax,GSDVME_InvalPgFlt
	cmp	dl, 0Eh 			; Q: Page fault?
	je	short I31GtErr			;  Yes
	mov	eax,GSDVME_InvalFlt
I31GtErr:
	xor	edx,edx
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError		; Set Error

	mov	ebx, [Cur_VM_Handle]		; Nuke me!
	xor	ecx, ecx			; Don't keep running me
	mov	eax, 3000			; Wait up to 3 seconds
	VMMjmp	Close_VM

EndProc I31_Fault_Hook_Tail


I31_State_Save_Size EQU SIZE Client_Reg_Struc - Client_Alt_EIP

;******************************************************************************
;
;   I31_Trans_Serv
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc I31_Trans_Serv

	cmp	al, Trans_Get_Sw_Addr		; 6?
	ja	I31_Not_Supported		; 7 or greater unsupported
	je	I31_TS_Get_Switch_Addrs 	; 6 = Get mode switch addresses

	cmp	al, Trans_Free_CB		; 4?
	ja	I31_TS_Get_Save_Addrs		; 5 = Get state save addrs
	je	I31_TS_Free_Call_Back		; 4 = Free call-back

	cmp	al, Trans_Call_Back		; 3
	je	I31_TS_Alloc_Call_Back		; 3 = Allocate call-back
						; Else 0, 1, or 2
;
;   Call real mode functions (0, 1, and 2)
;
	Client_Ptr_Flat esi, ES, DI
	Client_Ptr_Flat edx, SS, SP
	mov	bl, al
	mov	bh, [ebp.Client_BL]		; Get int # before it's nuked
	shl	ebx, 16
	mov	bx, [ebp.Client_CX]

	Push_Client_State
	VMMcall Begin_Nest_V86_Exec

	push	esi
	call	I31_Copy_Into_Cli_Struc

	movzx	ecx, bx 			; ECX = # stack words to copy
	jecxz	I31_Call_V86_Code		; If none then call now
	add	bx, bx				; Words * 2 = Bytes
	sub	[ebp.Client_SP], bx		; Make room for data on stack
	mov	esi, edx			; ESI -> Protected mode stack
	Client_Ptr_Flat edi, SS, SP		; EDI -> V86 stack
	cld
	rep movsw

I31_Call_V86_Code:
	pop	esi				; Restore ptr to call struc
	shr	ebx, 16
	cmp	bl, Trans_Sim_Int
	je	SHORT I31_Simulate_Int
	movzx	ecx, [esi.RealMode_CS]
	movzx	edx, [esi.RealMode_IP]
	cmp	bl, Trans_Far_Call
	je	SHORT I31_Sim_Far_Call

	VMMcall Build_Int_Stack_Frame
	jmp	SHORT I31_Do_It

I31_Sim_Far_Call:
	VMMcall Simulate_Far_Call
	jmp	SHORT I31_Do_It

I31_Simulate_Int:
	movzx	eax, bh
	VMMcall Simulate_Int

I31_Do_It:
	VMMcall Resume_Exec

	mov	edi, esi
	call	I31_Copy_Out_Of_Cli_Struc

	VMMcall End_Nest_Exec
	Pop_Client_State

	jmp	I31_Success

;
;   AX = 0303h -- Allocate real mode call-back address
;
I31_TS_Alloc_Call_Back:
	mov	esi, [I31_Call_Back_Free_List]
	VMMcall List_Remove_First
	jnz	SHORT I31_TS_ACB_Have_Node
	VMMcall List_Allocate
	jc	I31_Failed
	push	eax
	mov	edx, eax
	mov	esi, OFFSET32 I31_Real_Mode_Call_Back
	VMMcall Allocate_V86_Call_Back
	mov	[edx.RMCB_Break_Point], eax
	pop	eax

I31_TS_ACB_Have_Node:
	mov	esi, [ebx.CB_I31_CB_List]
	test	esi, esi
	jnz	SHORT I31_TS_ACB_Have_List
	push	eax
	mov	eax, LF_Alloc_Error
	mov	ecx, SIZE Real_Mode_CB_Struc
	VMMcall List_Create
	pop	eax
	jc	SHORT I31_TS_ACB_Free_Again
	mov	[ebx.CB_I31_CB_List], esi

I31_TS_ACB_Have_List:
	mov	edi, eax
	VMMcall _BuildDescriptorDWORDs, <0, 0FFFFh, App_RW_Data, D_GRAN_BYTE, 0>
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, 1, 0>

	xchg	eax, edi
	test	edi, edi
	jz	SHORT I31_TS_ACB_Free_Again

	VMMcall List_Attach

	mov	[eax.RMCB_Stack_Sel], di

	mov	esi, [ebp.Client_ESI]
	mov	edi, [ebp.Client_EDI]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT I31_TS_ACB_Have_Offs
	movzx	esi, si
	movzx	edi, di
I31_TS_ACB_Have_Offs:
	mov	[eax.RMCB_Proc_Offset], esi
	mov	[eax.RMCB_Struc_Offset], edi
	mov	di, [ebp.Client_DS]
	mov	[eax.RMCB_Proc_Seg], di
	mov	di, [ebp.Client_ES]
	mov	[eax.RMCB_Struc_Seg], di

	mov	edi, [eax.RMCB_Break_Point]
	mov	[ebp.Client_DX], di
	shr	edi, 16
	mov	[ebp.Client_CX], di
	jmp	I31_Success


;
;   Could not create a list for this VM.  Put this node back on the free list.
;
I31_TS_ACB_Free_Again:
	mov	esi, [I31_Call_Back_Free_List]
	VMMcall List_Attach
	jmp	I31_Failed

;
;   AX = 0304h -- Free a real mode call-back
;
I31_TS_Free_Call_Back:
	mov	esi, [ebx.CB_I31_CB_List]
	test	esi, esi
	jz	I31_Failed

	mov	cx, [ebp.Client_CX]
	shl	ecx, 16
	mov	cx, [ebp.Client_DX]

	VMMcall List_Get_First
	jz	I31_Failed
I31_TS_FCB_Search:
	cmp	[eax.RMCB_Break_Point], ecx
	je	SHORT I31_TS_FCB_Found_It
	VMMcall List_Get_Next
	jnz	I31_TS_FCB_Search
	jmp	I31_Failed

I31_TS_FCB_Found_It:
	VMMcall List_Remove
	call	I31_Free_Real_Mode_Call_Back
	jmp	I31_Success


;
;   AX = 0305h -- Return addresses for state save and restore
;
I31_TS_Get_Save_Addrs:
	mov	[ebp.Client_AX], I31_State_Save_Size

	mov	eax, [I31_Real_State_Save_BP]
	mov	[ebp.Client_CX], ax
	shr	eax, 16
	mov	[ebp.Client_BX], ax

	mov	eax, [I31_PM_State_Save_BP]
	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_SI], ax

I31_TS_Zero_EDI_32:
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jz	I31_Success
	mov	WORD PTR [ebp.Client_DI+2], 0
	jmp	I31_Success


;
;   AX = 0306h -- Return addresses for raw mode switch
;
I31_TS_Get_Switch_Addrs:
	mov	eax, [I31_Real_To_PM_BP]
	mov	[ebp.Client_CX], ax
	shr	eax, 16
	mov	[ebp.Client_BX], ax

	mov	eax, [I31_PM_To_Real_BP]
	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_SI], ax

	jmp	I31_TS_Zero_EDI_32

EndProc I31_Trans_Serv


;******************************************************************************
;
;   I31_Copy_Out_Of_Cli_Struc
;
;   DESCRIPTION:
;	Copies the entire contents of the client register structure to a
;	real mode call structure except for the Client_CS:IP and
;	Client_SS:SP.  These fields are not modified in the real mode
;	call structure
;
;   ENTRY:
;	EBP -> Client register structure
;	EDI -> Real mode call structure
;
;   EXIT:
;
;   USES:
;	EAX, ECX, ESI, EDI, Flags
;
;==============================================================================

BeginProc I31_Copy_Out_Of_Cli_Struc

	lea	esi, [ebp.Client_EDI]
	mov	ecx, 8
	cld
	rep movsd
	mov	ax, [ebp.Client_Flags]
	stosw
	lea	esi, [ebp.Client_ES]
	mov	ecx, 4
I31_Copy_Segs_Back:
	lodsd
	stosw
	loopd	I31_Copy_Segs_Back
	ret

EndProc I31_Copy_Out_Of_Cli_Struc


;******************************************************************************
;
;   I31_Copy_Into_Cli_Struc
;
;   DESCRIPTION:
;	This procedure copies the entire contents of a real mode call structure
;	into the client register structure with the following exceptions:
;	    Client_CS:IP is not changed (ignores real mode struc CS:IP)
;	    If real mode SS:SP is 0:0 then Client_SS:SP is not changed
;
;   ENTRY:
;	EBP -> Client register structure
;	ESI -> Real mode call structure
;
;   EXIT:
;
;   USES:
;	EAX, ECX, ESI, EDI, Flags
;
;==============================================================================

BeginProc I31_Copy_Into_Cli_Struc

	mov	edi, ebp
	mov	ecx, 8
	cld
	rep movsd

	xor	eax, eax
	lodsw
	mov	ecx, eax
	and	[ebp.Client_Flags], IF_Mask OR IOPL_Mask OR NT_Mask
	and	ax, NOT (IF_Mask OR IOPL_Mask OR NT_Mask)
	or	[ebp.Client_Flags], ax
	test	cx, IF_Mask
	jz	SHORT I31_CICS_Disable_Ints
	VMMcall Enable_VM_Ints
	jmp	SHORT I31_CICS_Copy_Segs

I31_CICS_Disable_Ints:
	VMMcall Disable_VM_Ints

I31_CICS_Copy_Segs:
	lea	edi, [ebp.Client_ES]
	mov	ecx, 4
I31_CICS_Copy_Seg_Loop:
	lodsw
	stosd
	loopd	I31_CICS_Copy_Seg_Loop

	add	esi, 4
	mov	ecx, DWORD PTR [esi]
	jecxz	SHORT I31_CICS_SSSP_Set
	mov	[ebp.Client_SP], cx
	shr	ecx, 16
	mov	[ebp.Client_SS], cx

I31_CICS_SSSP_Set:
	ret

EndProc I31_Copy_Into_Cli_Struc



;******************************************************************************
;
;   I31_Save_State
;
;   DESCRIPTION:
;	This procedure is called from either a V86 break point or a PM
;	break point.  It saves or restores the state of the alternate
;	registers in a buffer provided by the user.
;
;   ENTRY:
;	Client_ES:(E)DI -> Buffer to save state information
;	Client_AL = 0 if state to be copied into buffer
;		 != 0 if state to be copied into client register structure
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	None (Executes far RET to client)
;
;   USES:
;	ECX, ESI, EDI, Client_SS:ESP, Client_CS:EIP
;
;==============================================================================

BeginProc I31_Save_State, High_Freq


	Client_Ptr_Flat edi, ES, DI

	lea	esi, [ebp.Client_Alt_EIP]

	cmp	[ebp.Client_AL], 0
	je	SHORT I31_Copy_State
	xchg	esi, edi

I31_Copy_State:
	mov	ecx, I31_State_Save_Size / 4
	cld
	rep movsd

	VMMjmp	Simulate_Far_Ret

EndProc I31_Save_State


;******************************************************************************
;
;   I31_Real_To_PM_Switch
;   I31_PM_To_Real_Switch
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;	EDX = 0
;	EBP -> Client register structure
;	Client_AX  = New DS
;	Client_CX  = New ES
;	Client_DX  = New SS
;	Client_EBX = New ESP
;	Client_SI  = New CS
;	Client_EDI = New EIP
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc I31_Real_To_PM_Switch, High_Freq

	VMMcall Set_PM_Exec_Mode

	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT I31_Mode_Switch_32

I31_Mode_Switch_16:
	mov	WORD PTR [ebp.Client_DI+2], dx
	mov	WORD PTR [ebp.Client_BX+2], dx

I31_Mode_Switch_32:
	mov	[ebp.Client_FS], dx
	mov	[ebp.Client_GS], dx

	lea	esi, [ebp.Client_EDI]
	lea	edi, [ebp.Client_EIP]
	cld
	movsd				; Copy EIP
	movsd				; Copy CS
	add	esi, 8			; Skip EBP and garbage ESP
	add	edi, 4			; Slip flags
	mov	ecx, 4
	rep movsd			; Copy ESP, SS, ES, and DS

	ret

EndProc I31_Real_To_PM_Switch

;------------------------------------------------------------------------------

BeginProc I31_PM_To_Real_Switch, High_Freq

	VMMcall Set_V86_Exec_Mode
	jmp	I31_Mode_Switch_16

EndProc I31_PM_To_Real_Switch


;******************************************************************************
;
;   I31_Real_Mode_Call_Back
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

BeginProc I31_Real_Mode_Call_Back

;
;   Calculate linear address of real mode call strcture
;
	mov	edi, edx
	movzx	eax, [edi.RMCB_Struc_Seg]
	VMMcall _SelectorMapFlat, <ebx, eax, 0>
	mov	esi, eax
	add	esi, [edi.RMCB_Struc_Offset]

;
;   Copy client registers into the real mode call structure
;
	pushad
	mov	edi, esi
	call	I31_Copy_Out_Of_Cli_Struc
	popad
	mov	ax, [ebp.Client_CS]
	mov	[esi.RealMode_CS], ax
	mov	ax, [ebp.Client_IP]
	mov	[esi.RealMode_IP], ax
	mov	ax, [ebp.Client_SS]
	mov	[esi.RealMode_SS], ax
	mov	ax, [ebp.Client_SP]
	mov	[esi.RealMode_SP], ax

;
;   Switch into protected mode
;
	VMMcall Begin_Nest_Exec
	push	DWORD PTR [ebp.Client_DS]
	push	DWORD PTR [ebp.Client_ES]
	push	DWORD PTR [ebp.Client_FS]
	push	DWORD PTR [ebp.Client_GS]

;
;   Set the DS descriptor to point to real mode SS
;
	movzx	ecx, [esi.RealMode_SS]
	shl	ecx, 4
	push	ecx

	movzx	ecx, [edi.RMCB_Stack_Sel]
	VMMcall _GetDescriptor, <ecx, ebx, 0>
IFDEF DEBUG
	mov	ecx, eax
	or	ecx, edx
	jnz	SHORT Get_SS_Worked
	Debug_Out "ERROR:  Unable to get descriptor for SS"
Get_SS_Worked:
ENDIF

	pop	ecx				; Base addr of real mode SS

	push	eax				; Save old descriptor dwords
	push	edx

	ror	eax, 16 			; Set new base of selector
	mov	ax, cx
	ror	eax, 16
	shr	ecx, 16
	mov	dl, cl
	rol	edx, 8
	mov	dl, ch
	ror	edx, 8
	movzx	ecx, [edi.RMCB_Stack_Sel]
	mov	[ebp.Client_DS], cx
	VMMcall _SetDescriptor, <ecx, ebx, edx, eax, 0>

	movzx	ecx, [esi.RealMode_SP]
	mov	[ebp.Client_ESI], ecx

	mov	cx, [edi.RMCB_Struc_Seg]
	mov	[ebp.Client_ES], cx
	mov	ecx, [edi.RMCB_Struc_Offset]
	mov	[ebp.Client_EDI], ecx

	mov	cx, [edi.RMCB_Proc_Seg]
	mov	edx, [edi.RMCB_Proc_Offset]
	VMMcall Build_Int_Stack_Frame
	VMMcall Resume_Exec

	pop	edx
	pop	eax

	movzx	ecx, [edi.RMCB_Stack_Sel]
	VMMcall _SetDescriptor, <ecx, ebx, edx, eax, 0>

	mov	esi, [ebp.Client_EDI]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT I31_RMCB_Have_Offset
	movzx	esi, si
I31_RMCB_Have_Offset:
	VMMcall _SelectorMapFlat, <ebx, <DWORD PTR [ebp.Client_ES]>, 0>
	add	esi, eax

	pop	DWORD PTR [ebp.Client_GS]
	pop	DWORD PTR [ebp.Client_FS]
	pop	DWORD PTR [ebp.Client_ES]
	pop	DWORD PTR [ebp.Client_DS]
	VMMcall End_Nest_Exec

	pushad
	call	I31_Copy_Into_Cli_Struc
	popad

	mov	ax, [esi.RealMode_CS]
	mov	[ebp.Client_CS], ax
	movzx	eax, [esi.RealMode_IP]
	mov	[ebp.Client_EIP], eax
	mov	ax, [esi.RealMode_SS]
	mov	[ebp.Client_SS], ax
	movzx	eax, [esi.RealMode_SP]
	mov	[ebp.Client_ESP], eax

	ret

EndProc I31_Real_Mode_Call_Back


;******************************************************************************
;
;   I31_Free_Real_Mode_Call_Back
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Real mode call-back list node to free
;	EBX = Handle of VM that owned call-back
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc I31_Free_Real_Mode_Call_Back

	Assert_VM_Handle ebx

	pushad
	mov	esi, [I31_Call_Back_Free_List]
	VMMcall List_Attach
	movzx	eax, [eax.RMCB_Stack_Sel]
	VMMcall _Free_LDT_Selector, <ebx, eax, 0>
	popad
	ret

EndProc I31_Free_Real_Mode_Call_Back


;******************************************************************************
;
;   I31_Get_Version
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

BeginProc I31_Get_Version

	test	al, al
	jnz	I31_Not_Supported

	mov	[ebp.Client_AX], 0090		; Version 00.90 DECIMAL!
	mov	[ebp.Client_BX], 101b		; Virt mem + 80386 DPMI

	xor	eax, eax
	VxDcall VPICD_Convert_IRQ_To_Int
	mov	[ebp.Client_DH], al		; Master PIC mapping

	mov	[ebp.Client_DL], 0		; Assume no slave PIC
	mov	eax, 8
	VxDcall VPICD_Convert_IRQ_To_Int
	jc	SHORT I31_GV_Detect_486
	mov	[ebp.Client_DL], al		; Slave PIC mapping

I31_GV_Detect_486:
	mov	[ebp.Client_CL], 03h		; Assume 80386
	VMMcall Get_Machine_Info
	test	ebx, GMIF_80486
	jz	SHORT I31_GV_Test_NetBIOS
	inc	[ebp.Client_CL] 		; Client CX = 4 for 80486

I31_GV_Test_NetBIOS:
	VxDcall VNETBIOS_Get_Version		; Get info from NetBIOS VxD
	test	eax, eax			; Q: Is the NetBIOS device here?
	jz	I31_Success			;    N: Done!
	test	ebx, 1				; Q: Does this ver support PM
	jz	I31_Success			;    N: That's OK
	or	[ebp.Client_BX], 1000b		; Indicate NetBIOS from PM OK
	jmp	I31_Success			; And return

EndProc I31_Get_Version


;******************************************************************************
;
;   I31_Mem_Managment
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

BeginProc I31_Mem_Managment

	cmp	al, MemMgt_Resize
	ja	I31_Not_Supported
	je	I31_MM_Resize
	cmp	al, MemMgt_Allocate
	je	SHORT I31_MM_Allocate
	ja	I31_MM_Free

;------------------------------------------------------------------------------
;
;   AX = 0500h - Get Free Memory Information
;
;------------------------------------------------------------------------------

	Client_Ptr_Flat edi, es, di

	VMMcall _PageGetAllocInfo, <0>

	cld
	shl	eax, 12
	stosd
	shr	eax, 12
	stosd
	mov	eax, edx
	stosd

	sub	esp, SIZE DemandInfoStruc
	mov	esi, esp
	VMMcall _GetDemandPageInfo, <esi, 0>

	cld
	mov	eax, [esi.DILin_Total_Count]
	stosd
	mov	eax, [esi.DIUnlock_Count]
	stosd
	mov	eax, [esi.DIFree_Count]
	stosd
	mov	eax, [esi.DIPhys_Count]
	stosd
	mov	eax, [esi.DILin_Total_Free]
	stosd
	add	esp, SIZE DemandInfoStruc

	xor	ecx, ecx			; Assume NOT installed
	push	edi				; Paranoia
	VxDcall PageSwap_Get_Version
	mov	eax, ecx
	pop	edi

	cld					; More paranoia...
	stosd					; Save size of paging file

	mov	ecx, 3				; 3 dwords of -1 for the
	or	eax, -1 			; reserved area of this data
	rep stosd				; structure

	jmp	I31_Success


;------------------------------------------------------------------------------
;
;   AX = 0501h - Allocate Memory Block
;
;------------------------------------------------------------------------------

I31_MM_Allocate:
	mov	cx, [ebp.Client_BX]
	shl	ecx, 16
	mov	cx, [ebp.Client_CX]
	add	ecx, 0FFFh
	shr	ecx, 12
	VMMcall _PageAllocate, <ecx, PG_VM, ebx, 0, 0, 0, 0, 0>
	test	eax, eax
	jz	I31_Failed
;
; Save memory handle in a list, so we can clean up when App terminates.
; List handle is kept in PM App Control Block
;
	VMMcall Get_Cur_PM_App_CB
	add	edi, [I31_PM_App_CB_Offset]
	mov	esi, [edi.I31_Mem_Block_List]
	mov	ecx, eax			; ecx = mem block handle
	VMMcall List_Allocate
	jc	SHORT I31_MM_Allo_Error
	mov	[eax], ecx			; save handle in list node
	VMMcall List_Attach
	mov	eax, ecx			; restore mem block handle

	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_SI], ax
	mov	[ebp.Client_CX], dx
	shr	edx, 16
	mov	[ebp.Client_BX], dx
	jmp	I31_Success

I31_MM_Allo_Error:
	pop	eax				; restore mem block handle
	VMMcall _PageFree, <eax, 0>
	jmp	I31_Failed

;------------------------------------------------------------------------------
;
;   AX = 0502h - Free Memory Block
;
;------------------------------------------------------------------------------

I31_MM_Free:
	mov	cx, [ebp.Client_SI]
	shl	ecx, 16
	mov	cx, [ebp.Client_DI]
;
; Find the list node which describes this memory block and remove it
; List handle is in the PM App Control Block Area
;
	VMMcall Get_Cur_PM_App_CB
	add	edi, [I31_PM_App_CB_Offset]
	mov	esi, [edi.I31_Mem_Block_List]
	call	I31_List_Search

IFDEF DEBUG
	jnc	SHORT I31_MM_Free_DbgOK
	Debug_Out "Int31 Free Mem Block: Block not allocated through Int 31!"
I31_MM_Free_DbgOK:
ENDIF
	jc	I31_Failed

;
; Remove the node from the list, free up the node memory, and free the
; actual memory block
;
	VMMcall List_Remove
	VMMcall List_Deallocate

	VMMcall _PageFree, <ecx, 0>
	test	eax, eax
	jz	I31_Failed
	jmp	I31_Success



;------------------------------------------------------------------------------
;
;   AX = 0503h - Resize Memory Block
;
;------------------------------------------------------------------------------

I31_MM_Resize:
	mov	ax, [ebp.Client_BX]
	shl	eax, 16
	mov	ax, [ebp.Client_CX]
	add	eax, 0FFFh
	shr	eax, 12
	jz	I31_Failed

	mov	cx, [ebp.Client_SI]
	shl	ecx, 16
	mov	cx, [ebp.Client_DI]

	push	0  			; push params to _PageReAllocate
	push	eax
	push	ecx
;
; Before we call _PageReAllocate, find the node which describes this
; memory block. Keep the pointer to the node: we will have to change
; the handle
;
	VMMcall Get_Cur_PM_App_CB
	add	edi, [I31_PM_App_CB_Offset]
	mov	esi, [edi.I31_Mem_Block_List]
	call	I31_List_Search

IFDEF DEBUG
	jnc	SHORT I31_MM_Resize_DbgOK
	Debug_Out "Int31 Resize Mem Block: Block not allocated through Int 31!"
I31_MM_Resize_DbgOK:
ENDIF
	jc	I31_Failed
	mov	edi, eax		; keep pointer in edi

	VMMcall _PageReAllocate
	add	esp, 3*4		; remove params from stack
	test	eax, eax
	jz	I31_Failed
	mov	[edi], eax		; save mem handle in list node
	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_SI], ax
	mov	[ebp.Client_CX], dx
	shr	edx, 16
	mov	[ebp.Client_BX], dx
	jmp	I31_Success

EndProc I31_Mem_Managment


;******************************************************************************
;
;   I31_List_Search
;
;   DESCRIPTION:
;	Searches through a list (specified by a list handle) for the
;	given memory block handle.
;	Returns a pointer to the node or carry if not found.
;
;   ENTRY:
;	esi = list handle
;	ecx = search key (memory block handle)
;
;   EXIT:
;	if carry set
;		search key not found
;	else
;		eax -> node containing search key
;
;   USES:
;
;==============================================================================

BeginProc I31_List_Search

	VMMcall List_Get_First
	jz	SHORT I31_List_Search_Not_Found

I31_List_Search_Loop:
	cmp	[eax], ecx
	je	SHORT I31_List_Search_Found
	VMMcall List_Get_Next
	jnz	SHORT I31_List_Search_Loop

I31_List_Search_Not_Found:
	stc
	ret

I31_List_Search_Found:
	clc
	ret

EndProc I31_List_Search


;******************************************************************************
;
;   I31_Page_Lock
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

BeginProc I31_Page_Lock

	cmp	al, Get_Page_Size
	ja	I31_Not_Supported
	je	I31_PL_Get_Page_Size

	mov	cx, [ebp.Client_SI]
	shl	ecx, 16
	mov	cx, [ebp.Client_DI]
	mov	dx, [ebp.Client_BX]
	shl	edx, 16
	mov	dx, [ebp.Client_CX]

	cmp	al, Mark_Pageable
	jae	SHORT I31_PL_Set_Pageable

	lea	ecx, [ecx+edx-1]		; Last byte in range
	shr	ecx, 12				; Last page in range
	shr	edx, 12				; First page in range
	sub	ecx, edx
	inc	ecx				; Include first page

	cmp	al, Unlock_Region
	je	SHORT I31_PL_Unlock

;------------------------------------------------------------------------------
;
;   AX = 0600h - Lock Linear Region
;
;------------------------------------------------------------------------------

I31_PL_Lock:
	VMMcall _LinPageLock, <edx, ecx, 0>
	jmp	SHORT I31_PL_Exit

;------------------------------------------------------------------------------
;
;   AX = 0601h - Unlock Linear Region
;
;------------------------------------------------------------------------------

I31_PL_Unlock:
	VMMcall _LinPageUnlock, <edx, ecx, 0>
I31_PL_Exit:
	test	eax, eax
	jz	I31_Failed
	jmp	I31_Success

;------------------------------------------------------------------------------
;
;   AX = 0602h - Mark Real Mode Region as Pageable
;   AX = 0603h - Relock Real Mode Region
;
;------------------------------------------------------------------------------

I31_PL_Set_Pageable:
	lea	ecx, [ecx+edx]			; byte after last byte in range
	shr	ecx, 12 			; page after range (rnd down)
	add	edx, 0FFFh			; Round start up to next page
	shr	edx, 12 			; First page in range (rnd up)
	sub	ecx, edx			; Can go NEGATIVE!
	jle	SHORT I31_PL_Exit		; If < 0 exit (AX != 0 so OK!)
	cmp	al, Mark_Not_Pageable
	je	SHORT I31_PL_Page_Relock

;
;   Unlock the memory
;
	VMMcall _SetResetV86Pageable, <ebx, edx, ecx, PageSetV86Pageable>
	VMMcall _SetResetV86Pageable, <ebx, 0, 0, PageSetV86IntsLocked>
	jmp	I31_PL_Exit

;
;   Lock the memory
;
I31_PL_Page_Relock:
	VMMcall _SetResetV86Pageable, <ebx, edx, ecx, PageClearV86Pageable>
	VMMcall _SetResetV86Pageable, <ebx, 0, 0, PageClearV86IntsLocked>
	jmp	I31_PL_Exit


;------------------------------------------------------------------------------
;
;   AX = 0604h - Get Page Size
;
;------------------------------------------------------------------------------

I31_PL_Get_Page_Size:
	mov	[ebp.Client_BX], 0
	mov	[ebp.Client_CX], 1000h
	jmp	I31_Success

EndProc I31_Page_Lock


;******************************************************************************
;
;   I31_Demand_Page_Tuning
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

BeginProc I31_Demand_Page_Tuning

	xor	edx, edx			; Assume zero flags
	cmp	al, Page_Discard		; Q: Which function?
	ja	SHORT I31_Doc_DPMI_Functions	;    New DPMI functions
	jb	SHORT I31_DPT_Have_Right_Flags	;    Zero -- Candidates
	or	edx, PageDiscard		;    Discard -- Set flag

I31_DPT_Have_Right_Flags:
	mov	ax, [ebp.Client_BX]
	shl	eax, 16
	mov	ax, [ebp.Client_CX]
	mov	cx, [ebp.Client_SI]
	shl	ecx, 16
	mov	cx, [ebp.Client_DI]
	VMMCall _PageDiscardPages, <eax, [Cur_VM_Handle], ecx, edx>
	test	eax, eax
	jz	I31_Failed
	jmp	I31_Success


;------------------------------------------------------------------------------
;
;------------------------------------------------------------------------------

I31_Doc_DPMI_Functions:
	cmp	al, DPMI_Discard
	ja	I31_Failed
	jb	SHORT I31_DPMI_DPT_Have_Flags
	or	edx, PageDiscard		;    Discard -- Set flag

I31_DPMI_DPT_Have_Flags:
	mov	ax, [ebp.Client_BX]
	shl	eax, 16
	mov	ax, [ebp.Client_CX]
	mov	cx, [ebp.Client_SI]
	shl	ecx, 16
	mov	cx, [ebp.Client_DI]

	test	ecx, ecx			; Q: Stupid 0 count?
	jz	I31_Success			;    Y: Ignore this call

;
;   At this point, EAX = Start of linear address, ECX = Size of region.
;   Convert these values to page numbers.
;
	lea	esi, [eax+ecx-1000h]		; Round last byte down 1 page
	add	eax, 0FFFh			; Round first byte up 1 page

	shr	eax, 12 			; Discard low bits to convert
	shr	esi, 12 			; to page numbers
	sub	esi, eax
	jb	I31_Success			; If ESI < EAX then exit

	inc	esi				; Bump page count
	VMMCall _PageDiscardPages, <eax, [Cur_VM_Handle], esi, edx>
	test	eax, eax
	jz	I31_Failed
	jmp	I31_Success

EndProc I31_Demand_Page_Tuning


;******************************************************************************
;
;   I31_Phys_Addr_Mapping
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

BeginProc I31_Phys_Addr_Mapping

	test	al, al
	jnz	I31_Failed

	mov	ax, [ebp.Client_BX]
	shl	eax, 16
	mov	ax, [ebp.Client_CX]

;
;   If the address is in the first meg then don't change the value.  Just
;   return the linear address.	This prevents idiots that try to use this
;   service to get at display memory from getting a pointer to the physical
;   display.  Note that we do NOT look for the HMA region since there may
;   be some odd machine that has hardware at this address.
;
	cmp	eax, 100000h			; Q: Within V86 range?
IFDEF DEBUG
	jae	SHORT I32_PAM_Valid_Addr
	Debug_Out "VERY ODD!  I32_Phys_Addr_Mapping called with lin addr #EAX"
I32_PAM_Valid_Addr:
ENDIF
	jb	I31_Failed			;    Y: Don't change a thing!
						;    N: Really map this one
	mov	cx, [ebp.Client_SI]
	shl	ecx, 16
	mov	cx, [ebp.Client_DI]
	VMMcall _MapPhysToLinear, <eax, ecx, 0>
	cmp	eax, -1
	je	I31_Failed

	mov	[ebp.Client_CX], ax
	shr	eax, 16
	mov	[ebp.Client_BX], ax
	jmp	I31_Success

EndProc I31_Phys_Addr_Mapping


;******************************************************************************
;
;   I31_Virt_Interrrupt_State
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

BeginProc I31_Virt_Interrrupt_State

	cmp	al, Get_Int_State
	ja	I31_Failed

	mov	ecx, [ebp.Client_EFlags]
	shr	ecx, IF_Bit
	and	cl, 1
	mov	[ebp.Client_AL], cl

	cmp	al, Get_Set_Int_State
	ja	I31_Success
	jb	SHORT I31_VIS_Disable_Ints
	or	[ebp.Client_Flags], IF_Mask
	jmp	I31_Success

I31_VIS_Disable_Ints:
	and	[ebp.Client_Flags], NOT IF_Mask
	jmp	I31_Success

EndProc I31_Virt_Interrrupt_State


;******************************************************************************
;
;   I31_MCP_Control
;
;   DESCRIPTION:    1.0 Extension for Math Coprocessor support
;
;   ENTRY:	    Client_AX = 0E00h (Get Coprocessor Status)
;
;		    Client_AX = 0E01h (Set Emulation)
;		    Client_BX = flags
;				bit 0 = new value for MP bit
;					 0 = enable coprocessor
;					 1 = disable coprocessor
;				bit 1 = new value for EM bit
;					 0 = host should handle exceptions
;					 1 = client will handle exceptions
;
;   EXIT:	    Carry clear, if successful
;		    If Get Coprocessor Status call, then
;			Client_AX = flags
;				    bit 0 = virtual MP bit
;						0 = coprocessor is enabled
;						1 = coprocessor is disabled
;				    bit 1 = virtual EM bit
;						0 = host handles exceptions
;						1 = client handles exceptions
;				    bit 2 = actual ring 0 MP bit
;						0 = no coprocessor present
;						1 = coprocessor present
;				    bit 3 = actual ring 0 EM bit
;						0 = emulation disabled
;						1 = emulation enabled
;				    bits 4-7 = coprocessor type
;						0 = none
;						2 = 80287
;						3 = 80387
;
;   USES:
;
;==============================================================================
BeginProc I31_MCP_Control

	mov	dl, al
	VxDCall VMCPD_Get_Version
	jc	I31_Failed
;
; No CoProcessor => ecx=0, 387=> ecx=3 else 2
;
	cmp	dl, Set_Emulation
	ja	I31_Failed
	jb	SHORT I31_MCP_Get_State
;
; call VMCPD to set virtual state
;
	movzx	eax, [ebp.Client_BL]	; bit 0 = MPv, bit 1 = EMv
	and	al,3			; isolate bits
	VxDCall VMCPD_Set_Virt_State
	jmp	I31_Success

;
; call VMCPD to get state
;
I31_MCP_Get_State:
	shl	cl,4			; 4-7 bits = coprocessor type
	or	cl,cl			; coprocessor present ?
	jz	SHORT @F		; no emulation
	or	cl, 4			; Coprocessor actually present
@@:
	VxDCall VMCPD_Get_Virt_State
	and	eax, 3			; clear all but bits 0 & 1
	or	ecx, eax
	mov	[ebp.Client_AX], cx
	jmp	I31_Success

EndProc I31_MCP_Control


;******************************************************************************
;******************************************************************************


;******************************************************************************
;
;   DPMI_MS_DOS_Extension
;
;   DESCRIPTION:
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

BeginProc DPMI_MS_DOS_Extension

	VMMcall Simulate_Far_Ret

	movzx	eax, [ebp.Client_AX]
	test	eax, eax
	jnz	SHORT DMDE_Test_Get_LDT
	mov	[ebp.Client_AX], 0100h
	jmp	SHORT DMDE_Success

DMDE_Test_Get_LDT:
	cmp	ax, 100h
	jne	SHORT DMDE_Return_Error
	cmp	ebx, [Sys_VM_Handle]
	jne	SHORT DMDE_Return_Error

	call	Get_LDT_Base_Sel
	mov	[ebp.Client_AX], ax

DMDE_Success:
	ClrFlag [ebp.Client_Flags], CF_Mask
	ret

DMDE_Return_Error:
	SetFlag [ebp.Client_Flags], CF_Mask
	ret

EndProc DPMI_MS_DOS_Extension


;******************************************************************************
;
;   I2F_Get_LDT_Base_Sel
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	Carry flag clear to eat interrupt
;
;   USES:
;
;==============================================================================

BeginProc I2F_Get_LDT_Base_Sel

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT I2F_GLBS_Exit

	cmp	[ebp.Client_BX], 0BADh
	jne	SHORT I2F_GLBS_Exit

	mov	[ebp.Client_AX], 0


I2F_GLBS_Exit:
	clc
	ret

EndProc I2F_Get_LDT_Base_Sel


;******************************************************************************
;
; I31_Debug_Register_Support
;
; ENTRY: AL = Function code
;	    01 -- Set debug watchpoint
;		BX:CX = linear address of watchpoint
;		DL    = size of watchpoint (1, 2, or 4)
;		DH    = type of watchpoint
;			0 = Execute
;			1 = Write
;			2 = Read/Write
;
;		Returns
;			BX = debug watchpoint handle
;
;	    02 -- Clear debug watchpoint
;		BX    = debug watchpoint handle
;
;	    03 -- Get state of debug watchpoint
;		BX    = debug watchpoint handle
;
;	    04 -- Reset debug watchpoint
;		BX    = debug watchpoint handle
;
; EXIT: Carry clear in client flags if successful
;	Carry set in client flags if not
;
; USES: EDI, EAX, ECX, EDX, ESI
;
; History:
;   08-Feb-1991 -- ERH wrote it.
;
; NOTE: This function is replicated in DXINT31.ASM in the DOSX project.
;	Please propagate any bug fixes and revisions there.
;
;******************************************************************************
BeginProc   I31_Debug_Register_Support

	call	Store_DBG_Regs			; make copy of debug regs.

	test	[DD_DR6],MASK d6_bd
	jnz	DD_I31_Error			; ICE-386 is active!
	and	[ebp.Client_Flags],NOT CF_MASK

	mov	eax, [ebp.Client_EAX]
	cmp	al, 03h
	ja	DD_I31_Error
	je	DD_I31_Reset_Watchpoint
	cmp	al, 01h
	ja	DD_I31_Get_Status
	je	DD_I31_Clear_Watchpoint

;
;   Function AX = 0A00h -- Set Debug Watchpoint
;
PUBLIC DD_I31_Set_Watchpoint
DD_I31_Set_Watchpoint:
	xor	ecx, ecx
	mov	edx,(MASK d7_l0) OR (MASK d7_g0); EDX = DR0 enable bits
DD_I31_Search_Loop:
;
; Look for an unused breakpoint.  In order for a breakpoint to be
; unused, the corresponding global and local enable bits must be clear.
;
	test	[DD_DR7],edx
	jz	SHORT DD_I31_SW_Found_One
DD_I31_SkipIt:
	shl	edx,2			; EDX = next BP's enable bits
	inc	ecx
	cmp	ecx, Num_Watchpoints
	jb	DD_I31_Search_Loop
	jmp	DD_I31_Error

DD_I31_SW_Found_One:
	mov	esi, OFFSET32 Debug_Regs
	mov	eax,ecx
	shl	eax,2
	add	esi,eax				; ESI -> BP address buffer
	mov	ax, [ebp.Client_BX]
	shl	eax, 16
	mov	ax, [ebp.Client_CX]		; EAX = linear address
	mov	dword ptr [esi],eax		; record address
	or	[DD_DR7],edx			; enable the break point

	mov	edx,NOT((MASK d7_ln0) OR (MASK d7_rw0))
	shl	cl,2
	rol	edx,cl
	shr	cl,2
	and	[DD_DR7],edx			; clear type and size bits
;
; Client_DX =
;	DH = 0 : execute
;	DH = 1 : write
;	DH = 2 : read/write
;
;	DL = 1 : byte
;	DL = 2 : word
;	DL = 4 : dword
;
	movzx	edx,[ebp.Client_DX]		; load BP size and type
	cmp	dh,0				; execute?
	jne	SHORT @F			; no
	mov	dl,1				; yes, force size zero
@@:

	cmp	dl,4				; check for valid values
	ja	DD_I31_Error			; size in dl is 1, 2, or 4
	cmp	dl,3
	je	DD_I31_Error
	dec	dl				; DL = 0, 1, or 3 for DR7
	js	DD_I31_Error			; len field

	cmp	dh,2				; type in dh is 0, 1, or 2
	ja	DD_I31_Error

	jne	SHORT @F
	inc	dh				; 386 wants 3, not 2
@@:						; DH = RWn field
	shl	dl,2
	or	dl,dh
	xor	dh,dh
	shl	edx,d7_rw0
	shl	cl,2
	shl	edx,cl
	or	[DD_DR7],edx			; set size, type
	shr	cl,2

	mov	edx,NOT (MASK d6_b0)		; clear triggered bit
	rol	edx,cl				; EDX = mask to clear hit
	and	[DD_DR6],edx			; clear triggered bit
	mov	[ebp.Client_BX],cx		; return address register
						; number as BP handle
	or	[DD_DR7],(MASK d7_ge) OR (MASK d7_le)
						; enable debugging
	call	Load_DBG_Regs		; load changes into debug registers
	ret
;
;   Function AX = 0A01h -- Clear Debug Watchpoint
;
;   Error if Watchpoint not previously set.  In that case, do nothing.
;   If Watchpoint was set, then clear enable bits, triggered bit, and
;   breakpoint address.
;
PUBLIC DD_I31_Clear_Watchpoint
DD_I31_Clear_Watchpoint:
	movzx	ecx,[ebp.Client_BX]
	cmp	ecx, Num_Watchpoints
	jnb	DD_I31_Error

	mov	edx,(MASK d7_l0) OR (MASK d7_g0); EDX = enable DR0 mask
	shl	edx,cl
	shl	edx,cl				; EDX = enable DRn mask
	test	[DD_DR7],edx			; BP set?
	jz	DD_I31_Error			; No, error.
	not	edx
	and	[DD_DR7],edx			; disable the BP
	mov	edx,NOT (MASK d6_b0)		; EDX = DR0 not hit
	rol	edx,cl				; EDX = DRn not hit
	and	[DD_DR6],edx			; clear triggered bit
	mov	esi, OFFSET32 Debug_Regs	; ESI -> DRn table
	shl	ecx,2				; ECX = DWORD offset
	add	esi,ecx 			; ESI -> DRn
	mov	dword ptr [esi],0		; clear address
	mov	edx,NOT((MASK d7_ln0) OR (MASK d7_rw0))
	rol	edx,cl
	and	[DD_DR7],edx
;
; Test whether this leaves any breakpoints active.  If not, disable
; the exact match condition.  Note: the following is a long line.
;
	test	[DD_DR7],(MASK d7_g3) OR (MASK d7_l3) OR (MASK d7_g2) OR (MASK d7_l2) OR (MASK d7_g1) OR (MASK d7_l1) OR (MASK d7_g0) OR (MASK d7_l0)
	jne	SHORT @F
	and	[DD_DR7],NOT ((MASK d7_ge) OR (MASK d7_le))
@@:
	call	Load_DBG_Regs		; load changes into debug registers
	ret
;
;   Function AX = 0A02h -- Get Status of Debug Watchpoint
;
PUBLIC DD_I31_Get_Status
DD_I31_Get_Status:
	movzx	ecx,[ebp.Client_BX]
	cmp	ecx, Num_Watchpoints
	jnb	SHORT DD_I31_Error

	mov	edx,(MASK d7_g0) OR (MASK d7_l0); EDX = DR0 enable bits
	shl	edx,cl
	shl	edx,cl				; EDX = DRn enable bits
	test	[DD_DR7],edx			; DRn enabled?
	jz	SHORT DD_I31_Error		; No, error.
	mov	edx,MASK d6_b0			; EDX = DR0 hit mask
	shl	edx,cl				; EDX = DRn hit mask
	xor	eax,eax
	test	[DD_DR6],edx			; DRn hit?
	jz	SHORT @F			; no
	inc	al				; yes, store result
@@:
	mov	[ebp.Client_AX],ax
	ret
;
;   Function AX = 0A03h -- Reset Debug Watchpoint
;
PUBLIC DD_I31_Reset_Watchpoint
DD_I31_Reset_Watchpoint:
	movzx	ecx,[ebp.Client_BX]
	cmp	ecx, Num_Watchpoints
	jnb	SHORT DD_I31_Error

	mov	edx,(MASK d7_g0) OR (MASK d7_l0); EDX = DR0 enable bits
	shl	edx,cl
	shl	edx,cl				; EDX = DRn enable bits
	test	[DD_DR7],edx			; DRn enabled?
	jz	SHORT DD_I31_Error		; No, error.
	mov	edx,NOT (MASK d6_b0)		; EDX = DR0 hit mask
	rol	edx,cl				; EDX = DRn hit mask
	and	[DD_DR6],edx			; clear triggered bit
	call	Load_DBG_Regs		; load changes into debug registers
	ret

DD_I31_Error:
	Assert_Client_Ptr ebp
	or	[ebp.Client_Flags], CF_Mask
	ret

EndProc	 I31_Debug_Register_Support

;******************************************************************************
;
; Load_DBG_Regs - Load debug registers from memory.
;		  Do not change undefined bits.
;
; ENTRY: NONE
; EXIT: Memory image copied to debug registers, undefined bits unchanged.
; USES: NONE
;
;******************************************************************************

BeginProc Load_DBG_Regs

	push	esi
	push	edx
	push	eax

	cld

	mov	esi,OFFSET32 Debug_Regs
	lods	dword ptr ds:[esi]
	mov	dr0, eax
	lods	dword ptr ds:[esi]
	mov	dr1, eax
	lods	dword ptr ds:[esi]
	mov	dr2, eax
	lods	dword ptr ds:[esi]
	mov	dr3, eax
	lods	dword ptr ds:[esi]
	and	eax,NOT DBG6_RESERVED
	mov	edx,dr6
	and	edx,DBG6_RESERVED
	or	eax,edx
	mov	dr6, eax
.ERRNZ	dd_dr6 - dd_dr3 - 4
	lods	dword ptr ds:[esi]
	and	eax,NOT DBG7_RESERVED
	mov	edx,dr7
	and	edx,DBG7_RESERVED
	or	eax,edx
	mov	dr7, eax

	pop	eax
	pop	edx
	pop	esi

	ret

EndProc Load_DBG_Regs

;******************************************************************************
;
; Store_DBG_Regs - Copy debug registers to memory.
;
; ENTRY: NONE
; EXIT: Debug registers copied to memory image.
;	Undefined bits = don't care.
; USES: NONE
;
;******************************************************************************

BeginProc Store_DBG_Regs

	push	eax
	push	edi

	cld

	mov	edi,OFFSET32 Debug_Regs
	mov	eax, dr0
	stos	dword ptr es:[edi]
	mov	eax, dr1
	stos	dword ptr es:[edi]
	mov	eax, dr2
	stos	dword ptr es:[edi]
	mov	eax, dr3
	stos	dword ptr es:[edi]
	mov	eax, dr6
.ERRNZ	dd_dr6 - dd_dr3 - 4
	stos	dword ptr es:[edi]
	mov	eax, dr7
	stos	dword ptr es:[edi]

	pop	edi
	pop	eax

	ret

EndProc Store_DBG_Regs



VMM_CODE_ENDS

	END
