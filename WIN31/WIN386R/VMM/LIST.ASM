PAGE 58,132
;******************************************************************************
TITLE LIST.ASM - Linked List Services
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	LIST.ASM - Linked List Services
;
;   Version:	1.00
;
;   Date:	09-Nov-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   09-Nov-1988 RAL Original
;   13-Nov-1988 RAL Added List_Find and changed create
;   19-Dec-1988 RAL Added List_Insert
;   06-Mar-1989 RAL List_Allocate fails correctly
;   26-Jul-1989 RAL Don't fatal error on list remove (now crash cur VM)
;   16-Aug-1989 RAL Clear carry on List_Allocate when from pool
;
;==============================================================================

	.386p


;******************************************************************************
;			       I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE ListMacs.Inc
	INCLUDE OptTest.Inc
	.LIST

;******************************************************************************
;		 S T R U C T U R E S   A N D   E Q U A T E S
;******************************************************************************


;******************************************************************************
;				    D A T A
;******************************************************************************


VMM_DATA_SEG

extrn	VMM_DDB:byte

Free_Pools_List dd	?

VMM_DATA_ENDS


;==============================================================================


;------------------------------------------------------------------------------

;==============================================================================

VMM_ICODE_SEG

;******************************************************************************
;
;   List_Init
;
;   DESCRIPTION:
;	This procedure is called during VMM critical initialization.  It
;	initializes the free pool list.
;
;   ENTRY:
;	(No entry parameters)
;
;   EXIT:
;	(No results)
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc List_Init, PUBLIC

	pushad

	mov	ecx, SIZE Free_Pool		; Create a free pool of free
	call	List_Create_Free_Pool		; pools! (ECX -> Free pool)
	jc	SHORT LI_Out_Of_Mem		; If error then die
	push	ecx
	VMMcall _HeapAllocate, <<SIZE List_Struc>, HeapZeroInit>
	test	eax, eax			; Q: Did we get the memory?
	jnz	SHORT LI_Alloc_Worked		;    Y: Good!
	Debug_Out "VMM list services unable to initialize"
LI_Out_Of_Mem:
	VMMjmp	Fatal_Memory_Error

LI_Alloc_Worked:
	pop	ecx
	mov	[eax.LS_Free_Pool], ecx 	; Set the free pool pointer
	mov	[eax.LS_Head], ecx
	mov	[eax.LS_Node_Size], SIZE Free_Pool+List_Node_Head_Size
	mov	[Free_Pools_List], eax		; Save pointer to pool list
IFDEF DEBUG
	mov	[eax.LS_Signature], List_Signature
ENDIF
	popad
	ret

EndProc List_Init


VMM_ICODE_ENDS

VMM_CODE_SEG

;******************************************************************************
;
;   List_Create_Free_Pool
;
;   DESCRIPTION:
;
;   ENTRY:
;	ECX = Size of list node in bytes + List_Node_Head_Size (already added)
;
;   EXIT:
;	If carry set then
;	    ERROR: Out of memory
;	else
;	    ECX -> Free pool of nodes (used as param to List_Create)
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc List_Create_Free_Pool

	push	eax
	push	edx

	push	ecx
	cCall	_AllocateBytes, <<SIZE Free_Pool+List_Node_Head_Size>, HeapZeroInit>
	test	eax, eax			; Q: Did we get the memory?
	jz	SHORT LCFP_Error		;    N: Return error
	lea	ecx, [eax+List_Node_Head_Size]	;    Y: ECX -> New pool
	pop	[ecx.FP_Node_Size]		;	Set pool node size
	clc					; Success!

LCFP_Exit:
	pop	edx
	pop	eax
	ret

;
;   Out of memory.  Return with carry flag set.
;
LCFP_Error:
	pop	ecx
	stc
	jmp	LCFP_Exit


EndProc List_Create_Free_Pool


;******************************************************************************
;			     S E R V I C E S
;******************************************************************************

BeginDoc
;******************************************************************************
;
;   List_Create
;
;   DESCRIPTION:
;	This service is used to create a new list structure.  This service
;	will return a list handle that is used when calling all subsequent
;	list services.
;
;	Lists normally allocate nodes from a "pool" of free nodes.  This
;	prevents the overhead that would be incured by calling _HeapAlloc
;	and _HeapFree for every list allocation and deallocation.  Once
;	a node is created it is never destroyed.  Instead, List_Deallocate
;	will place the node back in the free pool.  The node can then quickly
;	be reclaimed when List_Allocate is called.
;
;	If the size of the list nodes are large then you should force them
;	to be allocated from the system heap by setting the LF_Use_Heap flag.
;	All allocate/deallocate calls for lists created in this way will
;	use _HeapAlloc and _HeapFree to create and destroy nodes.
;
;	If you want to be able to access a list during hardware interrupts
;	you should set the LF_Async flag.  This forces list operations to
;	be atomic operations (they can't be re-entered).  If you select this
;	option you must call list services with INTERRUPTS DISABLED or an
;	error will occur.  You must disable interrupts even if you are not
;	calling the list service from an interrupt.  Remember, always
;	use pushf/cli/popf to disable interrupts.  Never explicitly use
;	sti unless other documentation states that this is premissable.
;	Note that since _HeapAllocate and _HeapFree can not be called from
;	a hardware interrupt, you can not select this option and LF_Use_Heap.
;
;	The LF_Alloc_Error flag should be used if you would like to recover
;	from an allocation error (out of memory).  The default behavior
;	for a failed allocation is to crash the current VM.  However, if
;	your VxD would like have the allocation return an error, set this flag.
;	If this option is selected, then List_Allocate will return with the
;	carry flag set when an allocation fails.  Otherwise it will crash the
;	current virtual machine whenever it can not allocate a new node.
;
;   ENTRY:
;	EAX = Flags
;	    LF_Use_Heap - All data on system heap (Can't use with LF_Async)
;	    LF_Async - List services can be called at interrupt time
;	    LF_Alloc_Error - Return from alloc with carry set if can't allocate
;	ECX = Node size
;
;   EXIT:
;	If Carry Flag is clear then
;	    ESI = List handle
;	else
;	    Error: Unable to create list
;
;   USES:
;	ESI, Flags
;
;==============================================================================
EndDoc

BeginProc List_Create, Service

	pushad

IFDEF DEBUG
	push	eax
	and	eax, NOT (LF_Use_Heap OR LF_Async OR LF_Alloc_Error)
	pop	eax
	jz	SHORT LC_Valid_Flags
	Debug_Out "ERROR:  Invalid flags #EAX passed to List_Create"
LC_Valid_Flags:
ENDIF

;
;   Allocate the actual list structure.
;
	VMMcall _HeapAllocate, <<SIZE List_Struc>, HeapZeroInit>
	test	eax, eax			; Q: Did we get it?
	jz	SHORT LC_Error			;    N: Return with carry set
	mov	[esp.Pushad_ESI], eax		; Caller's ESI -> new list
	mov	edx, [esp.Pushad_ECX]		; Get the node size
	add	edx, List_Node_Head_Size
	mov	[eax.LS_Node_Size], edx 	; Save in new list structure
	mov	ecx, [esp.Pushad_EAX]		; Get the flags
	mov	[eax.LS_Flags], ecx		; Save them
	TestReg ecx, LF_Use_Heap		; Q: Does list use heap?
	jnz	SHORT LC_Worked 		;    Y: DONE!

;
;   Try to locate a free pool.	If none exists then create a new one.
;
	mov	esi, [Free_Pools_List]
	VMMcall List_Get_First
	jz	SHORT LC_Create_New_Pool
LC_Search_Loop:
	cmp	[eax.FP_Node_Size], edx
	je	SHORT LC_Set_Free_Pool
	VMMcall List_Get_Next
	jnz	LC_Search_Loop

LC_Create_New_Pool:
	mov	ecx, edx
	call	List_Create_Free_Pool
	jc	SHORT LC_Cant_Create_Pool
	mov	eax, ecx
	VMMcall List_Attach

LC_Set_Free_Pool:
	mov	esi, [esp.Pushad_ESI]
	mov	[esi.LS_Free_Pool], eax

LC_Worked:
IFDEF DEBUG
	mov	esi, [esp.Pushad_ESI]
	mov	[esi.LS_Signature], List_Signature
ENDIF
	clc
	popad
	ret

;
;   Not enough memory to create pool of nodes.	Free list struc and ret error.
;
LC_Cant_Create_Pool:
	mov	eax, [esp.Pushad_ESI]
	VMMcall _HeapFree, <eax, 0>

;
;   Not enough memory.	Return with carry set to indicate error
;
LC_Error:
	stc
	popad
	ret

EndProc List_Create


BeginDoc
;******************************************************************************
;
;   List_Destroy
;
;   DESCRIPTION:
;	This service will deallocate all nodes on a list and destroy
;	the list handle.  Once a list has been destroyed it's handle
;	handle is no longer valid.
;
;   ENTRY:
;	ESI = List handle
;
;   EXIT:
;	ESI is undefined
;	List is destroyed, all nodes deallocated.
;
;   USES:
;	ESI, Flags
;
;==============================================================================
EndDoc

BeginProc List_Destroy, Service

	Assert_List_Handle esi

	push	eax
	push	ecx
	push	edx

LD_Free_List:
	VMMcall List_Remove_First		; Free head node
	jz	SHORT LD_List_Empty		; If end then done
	VMMcall List_Deallocate 		; else deallocate node
	jmp	LD_Free_List			; and loop until deallocated all

LD_List_Empty:
	VMMcall _HeapFree, <esi, 0>		; Free the list structure

	pop	edx
	pop	ecx
	pop	eax
	ret

EndProc List_Destroy


BeginDoc
;******************************************************************************
;
;   List_Allocate
;
;   DESCRIPTION:
;	This service will allocate a new node for the list specified by ESI.
;	The contents of the node are undefined (probably non-zero).  Normally
;	a node is immediately attached to the list through the List_Attach
;	or List_Insert services after it has been allocated.
;
;   ENTRY:
;	ESI = List handle
;
;   EXIT:
;	If list was created with LF_Alloc_Error flag then
;	    If carry clear then
;		EAX -> New node
;	    else
;		Error:	Could not allocate node
;	else
;	    EAX -> New node
;	    (Current VM crashed if node can not be allocated -- Service
;	    never returns to caller)
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc List_Allocate, High_Freq, Async_Service

	Assert_List_Handle esi

	push	ecx
	mov	ecx, [esi.LS_Free_Pool]
	jecxz	SHORT LA_Use_Heap		; If no pool the alloc from heap
	pushfd
	cli
	mov	eax, [ecx.FP_Free_Ptr]		; EAX -> First free node
	test	eax, eax			; Q: Any free nodes?
	jz	SHORT LA_New_Node		;    N: Allocate a new one
						;    Y: Remove from list
	push	[eax.LN_Next]			; Push pointer to next free
	pop	[ecx.FP_Free_Ptr]		; Set new head
	popfd
	clc
	pop	ecx
	ret

LA_New_Node:
	push	edx
	cCall	_AllocateBytes, <[esi.LS_Node_Size], 0>
	test	eax, eax
	jz	SHORT LA_Pool_Error
	add	eax, List_Node_Head_Size
	pop	edx
	popfd
	clc
	pop	ecx
	ret

LA_Pool_Error:
	Debug_Out "Unable to allocate list node"
	TestMem [esi.LS_Flags], LF_Alloc_Error
	jz	SHORT LA_Crash_VM
	pop	edx
	popfd
	pop	ecx
	stc
	ret

;
;
;
LA_Use_Heap:
IFDEF DEBUG
	VMMcall Test_Reenter			; Die if called from interrupt
ENDIF
	push	edx
	VMMcall _HeapAllocate, <[esi.LS_Node_Size], 0>
	test	eax, eax
	jz	SHORT LA_Heap_Error
	add	eax, List_Node_Head_Size
	pop	edx
	pop	ecx
	clc
	ret

LA_Heap_Error:
	Debug_Out "Unable to allocate list node from heap"
	TestMem [esi.LS_Flags], LF_Alloc_Error
	jz	SHORT LA_Crash_VM
	pop	edx
	pop	ecx
	stc
	ret

;
;   Default error action is to crash current VM
;
LA_Crash_VM:
	VMMCall Get_Cur_VM_Handle

	mov	eax,GSDVME_DevNuke
	lea	edx,[VMM_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError	; Set Error

	VMMjmp	Crash_Cur_VM

EndProc List_Allocate


BeginDoc
;******************************************************************************
;
;   List_Attach
;
;   DESCRIPTION:
;	This service will attach a list node to the head (front) of a list.
;	Note that EAX must point to a node that was allocated using List_-
;	Allocate.
;
;	Nodes can be attached to any list that has the same size node.	This
;	can be used, for example, to move a node from one list to another.
;
;   EXAMPLE:
;	Assume we have the following list:
;
;	    +---+---+	  +---+---+	+---+---+
;	    | X | --|---> | Y | --|---> | Z | / |
;	    +---+---+	  +---+---+	+---+---+
;
;				 +---+---+
;	List_Attach with EAX --> | Q |	 |
;				 +---+---+
;
;	Produces the following list:
;
;	    +---+---+	  +---+---+	+---+---+     +---+---+
;	    | Q | --|---> | X | --|---> | Y | --|---> | Z | / |
;	    +---+---+	  +---+---+	+---+---+     +---+---+
;
;   ENTRY:
;	ESI = List handle
;	EAX -> Node
;
;   EXIT:
;	Node attached to list
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc List_Attach, High_Freq, Async_Service

List_Attach_Local:
	Assert_List_Handle esi

	push	[esi.LS_Head]			; Push old head pointer
	pop	[eax.LN_Next]			; Point this node to old head
	mov	[esi.LS_Head], eax		; Set new head pointer
	ret

EndProc List_Attach


BeginDoc
;******************************************************************************
;
;   List_Insert
;
;   DESCRIPTION:
;	This service will insert a node at a specified point in a list.  The
;	caller must specify two nodes:	The node to be inserted in EAX, and
;	a position to insert the node AFTER in ECX.  This means that node EAX
;	will occupy the position in the list immediately after node ECX.  If
;	ECX is zero then node EAX will be inserted at the head of the list.
;
;	Nodes can be inserted in any list that has the same size node.	This
;	can be used, for example, to move a node from one list to another.
;
;   EXAMPLE:
;	Assume we have the following list:
;
;	    +---+---+	  +---+---+	+---+---+
;	    | X | --|---> | Y | --|---> | Z | / |
;	    +---+---+	  +---+---+	+---+---+
;			  ^
;			  |
;			  |
;	List_Insert with ECX
;				 +---+---+
;		    and  EAX --> | Q |	 |
;				 +---+---+
;
;	Produces the following list:
;
;	    +---+---+	  +---+---+	+---+---+     +---+---+
;	    | X | --|---> | Y | --|---> | Q | --|---> | Z | / |
;	    +---+---+	  +---+---+	+---+---+     +---+---+
;
;
;   ENTRY:
;	ESI = List handle
;	EAX -> Node to insert
;	ECX -> Node to insert after (0 to attach to head)
;
;   EXIT:
;	Node inserted in list
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc List_Insert, High_Freq, Async_Service

	Assert_List_Handle esi

	jecxz	List_Attach_Local

	push	[ecx.LN_Next]
	pop	[eax.LN_Next]
	mov	[ecx.LN_Next], eax
	ret

EndProc List_Insert

BeginDoc
;******************************************************************************
;
;   List_Attach_Tail
;
;   DESCRIPTION:
;	This service will attach a list node to the tail (end) of a list.
;	EAX must point to a node that was allocated using List_Allocate.
;
;	Nodes can be attached to any list that has the same size node.	This
;	can be used, for example, to move a node from one list to another.
;
;   EXAMPLE:
;	Assume we have the following list:
;
;	    +---+---+	  +---+---+	+---+---+
;	    | X | --|---> | Y | --|---> | Z | / |
;	    +---+---+	  +---+---+	+---+---+
;
;				      +---+---+
;	List_Attach_Tail with EAX --> | Q |   |
;				      +---+---+
;
;	Produces the following list:
;
;	    +---+---+	  +---+---+	+---+---+     +---+---+
;	    | X | --|---> | Y | --|---> | Z | --|---> | Q | / |
;	    +---+---+	  +---+---+	+---+---+     +---+---+
;
;   ENTRY:
;	ESI = List handle
;	EAX -> Node to insert
;
;   EXIT:
;	Node inserted at tail (end) of list
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc List_Attach_Tail, High_Freq, Async_Service

	Assert_List_Handle esi

	push	ecx
	push	esi

	lea	esi, [esi.LS_Head-LN_Next]
LAT_Find_Tail:
	mov	ecx, [esi.LN_Next]
	jecxz	LAT_Found_Tail
	mov	esi, ecx
	jmp	LAT_Find_Tail

LAT_Found_Tail:
	mov	[esi.LN_Next], eax
	mov	[eax.LN_Next], ecx

	pop	esi
	pop	ecx
	ret

EndProc List_Attach_Tail


BeginDoc
;******************************************************************************
;
;   List_Remove
;
;   DESCRIPTION:
;	This service will remove a specified node from a list.	The node
;	will NOT deallocated by this service.  It is up to the caller to
;	deallocate the node or attach it to another list (it can only be
;	attached to a list with node size equat to the original list).
;
;   EXAMPLE:
;	Assume we have the following list:
;
;	    +---+---+	  +---+---+	+---+---+
;	    | X | --|---> | Y | --|---> | Z | / |
;	    +---+---+	  +---+---+	+---+---+
;			  ^
;			  |
;			  |
;	List_Remove with EAX
;
;	Produces the following list:
;
;	    +---+---+	  +---+---+
;	    | X | --|---> | Z | / |
;	    +---+---+	  +---+---+
;
;   ENTRY:
;	ESI = List handle
;	EAX -> Node to remove from list
;
;   EXIT:
;	If carry flag is clear
;	    Node removed from list
;	else
;	    ERROR: Node not in list
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc List_Remove, High_Freq, Async_Service

	Assert_List_Handle esi

	push	ecx
	push	esi

	lea	esi, [esi.LS_Head-LN_Next]
LR_Find_Node:
	mov	ecx, [esi.LN_Next]
	cmp	ecx, eax
	je	SHORT LR_Found_Pos
	jecxz	LR_Error
	mov	esi, ecx
	jmp	LR_Find_Node

LR_Found_Pos:
	mov	ecx, [eax.LN_Next]
	mov	[esi.LN_Next], ecx
	clc
LR_Exit:
	pop	esi
	pop	ecx
	ret

LR_Error:
	Debug_Out "ERROR: Unable to locate node in list to remove!"
	stc
	jmp	LR_Exit

EndProc List_Remove


BeginDoc
;******************************************************************************
;
;   List_Deallocate
;
;   DESCRIPTION:
;	This service will place a list node in the free memory pool.  Once
;	a node has been deallocted, it should not be referenced again.
;
;   ENTRY:
;	ESI = List handle
;	EAX -> List node
;
;   EXIT:
;	EAX is undefined
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc List_Deallocate, High_Freq, Async_Service

	Assert_List_Handle esi

	push	ecx
	mov	ecx, [esi.LS_Free_Pool] 	; ECX -> List's free pool
	jecxz	SHORT LD_Use_Heap		; If none then use heap
	pushfd
	cli
	push	[ecx.FP_Free_Ptr]		; Push the old head
	mov	[ecx.FP_Free_Ptr], eax		; Set head to this node
	pop	[eax.LN_Next]			; Set Node.Next to old free head
	popfd
	pop	ecx
	ret

;
;   This list has no free pool.
;
LD_Use_Heap:
IFDEF DEBUG
	VMMcall Test_Reenter			; Die if called from interrupt
ENDIF
	push	edx
	sub	eax, List_Node_Head_Size
	VMMcall _HeapFree, <eax, 0>
	pop	edx
	pop	ecx
	ret

EndProc List_Deallocate


BeginDoc
;******************************************************************************
;
;   List_Get_First
;
;   DESCRIPTION:
;	This service will return a pointer to the first node in a list.  If
;	the list is empty then it will return 0 and the Zero Flag will be set.
;
;   ENTRY:
;	ESI = List handle
;
;   EXIT:
;	If ZF is clear (non-zero) then
;	    EAX -> First node in list
;	else
;	    List is empty.  EAX = 0.
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc List_Get_First, High_Freq, Async_Service

	Assert_List_Handle esi

	mov	eax, [esi.LS_Head]
	test	eax, eax
	ret

EndProc List_Get_First


BeginDoc
;******************************************************************************
;
;   List_Get_Next
;
;   DESCRIPTION:
;	This service will return the next node in a list.  It is used to
;	traverse the list when searching for a specific element.  If the
;	end of the list is reached the it will return 0 and the Zero Flag
;	will be set.
;
;	Typically this service is used in conjunction with List_Get_First
;	to scan an entire list.
;
;   EAXMPLE:
;	BeginProc Scan_My_List
;		mov	esi, [My_List_Handle]
;		VMMcall List_Get_First
;		jz	SHORT Scan_Done
;	Scan_Loop:
;		(Do something with EAX here)
;		VMMcall List_Get_Next
;		jnz	Scan_Loop
;	Scan_Done:
;		ret
;	EndProc Scan_My_List
;
;
;   ENTRY:
;	ESI = List handle
;	EAX -> Node
;
;   EXIT:
;	If ZF is clear (non-zero) then
;	    EAX -> Next node in list
;	else
;	    End of list reached.  EAX = 0.
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc List_Get_Next, High_Freq, Async_Service

	Assert_List_Handle esi

	mov	eax, [eax.LN_Next]		; EAX -> Next node
	test	eax, eax
	ret

EndProc List_Get_Next


BeginDoc
;******************************************************************************
;
;   List_Remove_First
;
;   DESCRIPTION:
;	This service removes the first node from a list.  Note that the
;	node is NOT deallocated by this service.  It is up to the caller
;	to deallocate the node or attach it to another list (it can only be
;	attached to a list with equal node size of the original list).
;
;   EXAMPLE:
;	Assume we have the following list:
;
;	    +---+---+	  +---+---+	+---+---+
;	    | X | --|---> | Y | --|---> | Z | / |
;	    +---+---+	  +---+---+	+---+---+
;
;	List_Remove_First produces the following list:
;
;	    +---+---+	  +---+---+
;	    | Y | --|---> | Z | / |
;	    +---+---+	  +---+---+
;
;		    +---+---+
;	and EAX --> | X |   |
;		    +---+---+
;
;   ENTRY:
;	ESI = List handle
;
;   EXIT:
;	If Zero Flag is clear (non-zero) then
;	    EAX -> Node that has been removed from list
;	else
;	    List is empty and EAX = 0
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc List_Remove_First, High_Freq, Async_Service

	Assert_List_Handle esi

	mov	eax, [esi.LS_Head]		; EAX = First node
	test	eax, eax			; Q: Is there a first node?
	jz	SHORT LRF_Exit			;    N: Exit with ZF set
						;    Y: Remove from head of list
;
;   The following code relys on the fact that PUSH and POP do not change
;   the flags.	If any change is made to this code be sure to return with the
;   Zero flag clear (it is clear at this point).
;
	push	[eax.LN_Next]			; Push pointer to next node
	pop	[esi.LS_Head]			; Make it the new head

LRF_Exit:
	ret

EndProc List_Remove_First


VMM_CODE_ENDS

	END
