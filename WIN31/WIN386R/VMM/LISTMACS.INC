;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1988-1990
;
;   Title:  LISTMACS.INC - Free node list macros
;
;   Ver:    1.00
;
;   Date:   Feb. 18, 1986
;
;   Author: RAL
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   02/18/88  1.00
;   27-Feb-1989 RAL	Returns error status (Node = 0 if error)
;
;==============================================================================
;******************************************************************************

;******************************************************************************
;
;   Allocate_Node
;
;   DESCRIPTION:
;	Allocates a free node from the specified list.	If no node is available
;	then it allocates memory for a new node.
;
;   PARAMETERS:
;	Node_Ptr - Register that will point to node at exit from macro
;	List_Ptr - Address of pointer to list (any DWORD pointer)
;	Node - A structure name which will determine the amount of memory
;	       allocated for each node.
;
;******************************************************************************

Allocate_Node MACRO Node_Ptr, List_Ptr, Node
	LOCAL	Out_Of_Memory, Get_New_Node, Got_Node

	mov	Node_Ptr, [List_Ptr]
	test	Node_Ptr, Node_Ptr
	jz	SHORT Get_New_Node
	push	Node_Ptr
	mov	Node_Ptr, DWORD PTR [Node_Ptr]
	mov	[List_Ptr], Node_Ptr
	jmp	SHORT Got_Node

Out_Of_Memory:
	Debug_Out "ERROR:  Out of memory -- Crashing current VM"
	VMMcall Crash_Cur_VM

Get_New_Node:
	sub	esp, 4
	push	eax
	push	ecx
	push	edx
	cCall	_AllocateBytes, <<SIZE Node>, 0>
	mov	[esp+0Ch], eax
	pop	edx
	pop	ecx
	pop	eax
Got_Node:
	pop	Node_Ptr

	ENDM


;******************************************************************************
;
;   Deallocate_Node
;
;   DESCRIPTION:
;	Returns a node to a pool of free nodes.
;
;   PARAMETERS:
;	Node_Ptr - Register pointer to the node to return to free pool
;	List_Ptr - Address of pointer to list (any DWORD pointer)
;
;******************************************************************************

Deallocate_Node MACRO Node_Ptr, List_Ptr

	push	[List_Ptr]
	pop	DWORD PTR [Node_Ptr]
	mov	[List_Ptr], Node_Ptr

	ENDM



;******************************************************************************
;		 S T R U C T U R E S   A N D   E Q U A T E S
;******************************************************************************

;
;   Warning:  Some VMM modules other than the "LIST.ASM" module access list
;	      structures directly -- They do not use macros or call services.
;	      If you change the basic structure of these lists you should
;	      change the names of all these equates and structures so that
;	      all of these pieces of slimy (but very fast) code can be fixed.
;


Free_Pool STRUC
FP_Free_Ptr	dd	0
FP_Node_Size	dd	?
Free_Pool ENDS

List_Struc STRUC
LS_Head 	dd	0
LS_Free_Pool	dd	0
LS_Flags	dd	?
LS_Node_Size	dd	?
IFDEF DEBUG
LS_Signature	dd	?
ENDIF
List_Struc ENDS

List_Signature	EQU	'RAL '


;
;   List Node header equates (can't be a structure since negative offsets)
;
IFDEF DEBUG
LN_Next 	    EQU DWORD PTR -8
LN_Signature	    EQU DWORD PTR -4
List_Node_Head_Size EQU 8
Active_List_Node    EQU 12345678h
Inactive_List_Node  EQU 1BAD2BADh
ELSE
LN_Next EQU DWORD PTR -4
List_Node_Head_Size EQU 4
ENDIF


;******************************************************************************
;			D E B U G G I N G   M A C R O S
;******************************************************************************

Assert_List_Handle MACRO Reg
	LOCAL	Valid_List_Handle
IFDEF DEBUG
	pushfd
	push	esi
	cmp	[esi.LS_Signature], List_Signature
	je	SHORT Valid_List_Handle
	Debug_Out "ERROR:  Invalid list handle #ESI"
Valid_List_Handle:
	pop	esi
	popfd
ENDIF
	ENDM



;******************************************************************************
;
;   List_Alloc_And_Attach
;
;******************************************************************************



List_Alloc_And_Attach MACRO JR1, JR2
	LOCAL	Allocate_New_Node, Allocate_Done

	Assert_Ints_Disabled
	Assert_List_Handle esi

	mov	JR1, [esi.LS_Free_Pool] 	; Junk Reg 1 -> Free pool
	mov	eax, [JR1.FP_Free_Ptr]		; EAX -> First free node
	test	eax, eax			; Q: Any free nodes?
	jz	SHORT Allocate_New_Node 	;    N: Allocate a new one
						;    Y: Remove from list
	mov	JR2, eax			; Junk Reg 2 -> Node
	xchg	JR2, [esi.LS_Head]		; Set to head, Get old head
	xchg	JR2, [eax.LN_Next]		; Set next ptr, Get next free
	mov	[JR1.FP_Free_Ptr], JR2		; Set new free pointer
	jmp	SHORT Allocate_Done

Allocate_New_Node:
	VMMcall List_Allocate
	VMMcall List_Attach

Allocate_Done:

	ENDM


;******************************************************************************
;
;   List_Remove_1st_And_Deallocate
;
;******************************************************************************

List_Remove_1st_And_Dealloc MACRO JR1, JR2
	LOCAL	Remove_Done

	Assert_Ints_Disabled
	Assert_List_Handle esi

	mov	eax, [esi.LS_Head]		; EAX = First node
	test	eax, eax			; Q: Is there a first node?
	jz	SHORT Remove_Done		;    N: Exit with ZF set
						;    Y: Remove from head of list
;;
;;  The following code relys on the fact that MOV does not change
;;  the flags.	If any change is made to this code be sure to return with the
;;  Zero flag clear (it is clear at this point).
;;
	mov	JR1, [esi.LS_Free_Pool] 	; Junk register 1 -> Free pool
	mov	JR2, eax
	xchg	JR2, [JR1.FP_Free_Ptr]
	xchg	JR2, [eax.LN_Next]
	mov	[esi.LS_Head], JR2

Remove_Done:

	ENDM
