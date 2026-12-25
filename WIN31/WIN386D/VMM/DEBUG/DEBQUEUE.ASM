PAGE 58,132
;******************************************************************************
TITLE debqueue.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	debqueue.asm -
;
;   Version:	1.00
;
;   Date:	07-Dec-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   07-Dec-1988 RAP
;
;==============================================================================

	.386p


;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc


IFDEF DEBUG	; THIS ENTIRE FILE IS DEBUGGING ONLY CODE

VMM_DATA_SEG

Debug_Msg   STRUC
msg_ptr     dd	?
queue_vm    dd	?
value_eax   dd	?
value_ebx   dd	?
trace_idx   dd	?
Debug_Msg   ENDS

Queue_Size  equ 2000

	PUBLIC	Debug_Msg_Queue, Debug_Next_Msg, Debug_Queue_Wrapped

Debug_Msg_Queue db (SIZE Debug_Msg) * Queue_Size DUP(?)

Debug_Next_Msg	      dd  OFFSET32 Debug_Msg_Queue
Debug_Queue_Wrapped   dd  0

EXTRN	ExcepCnt:DWORD

VMM_DATA_ENDS


VMM_CODE_SEG


BeginDoc
;******************************************************************************
;
;   Queue_Debug_String
;
;   DESCRIPTION:
;
;   ENTRY:	    ESI points to string,
;		    2 value parameters are on the stack
;
;		    stack frame:    [ebp+0]   old ebp
;				    [ebp+4]   return address
;				    [ebp+8]   value 2
;				    [ebp+12]  value 1
;
;   EXIT:
;
;   USES:	    flags
;
;==============================================================================
EndDoc
;==============================================================================
;
;   WARNING:	    Note the NO_LOG option on the BeginProc declaration.  This
;		    is very important.	Since procedure logging calls this
;		    service, we would recurse ourselves to death if logging
;		    were enabled in this procedure.  Also, this procedure must
;		    never call a procedure that does not specify the NO_LOG
;		    option.
;
;------------------------------------------------------------------------------

BeginProc Queue_Debug_String, ASYNC_SERVICE, NO_LOG

	push	ebp
	mov	ebp, esp
	push	eax
	push	ebx
	mov	ebx, [Debug_Next_Msg]
	mov	[ebx.msg_ptr], esi
	mov	eax, [ebp+12]
	mov	[ebx.value_eax], eax
	mov	eax, [ebp+8]
	mov	[ebx.value_ebx], eax
	mov	eax, [ExcepCnt]
	mov	[ebx.trace_idx], eax
	mov	eax, [Cur_VM_Handle]
	mov	[ebx.queue_vm], eax
	add	ebx, SIZE Debug_Msg
	cmp	ebx, OFFSET32 Debug_Next_Msg  ;Q: need to wrap queue?
	jb	short no_wrap		      ;   N:
	mov	ebx, OFFSET32 Debug_Msg_Queue ;   Y: wrap to start of queue
	mov	[Debug_Queue_Wrapped], 1      ;      flag wrap
no_wrap:
	mov	[Debug_Next_Msg], ebx
	pop	ebx
	pop	eax
	pop	ebp
	ret	8			    ; remove 2 parameters from stack

EndProc Queue_Debug_String


EXTRN chk_more:NEAR

;******************************************************************************
;
;   Show_Queued_String
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX points to Debug_Msg struc of message to display
;
;   EXIT:	    Z flag set if user aborted
;
;   USES:
;
;==============================================================================

BeginProc Show_Queued_String

	pushfd
	push	eax
	push	ebx
	push	esi
	mov	esi, [ebx.msg_ptr]
	mov	eax, [ebx.value_eax]
	mov	ebx, [ebx.value_ebx]
	pushad
	VMMCall Out_Debug_String
	popad
	pop	esi
	pop	ebx
	pop	eax
	popfd
	call	chk_more
	ret

EndProc Show_Queued_String


;******************************************************************************
;
;   Display_Queued_Strings
;
;   DESCRIPTION:    dump all queued strings that go with the specified
;		    exception #
;
;   ENTRY:	    EAX = exception #
;
;   EXIT:	    Z flag set if user aborted
;
;   USES:
;
;==============================================================================

BeginProc Display_Queued_Strings, PUBLIC

	push	ebx

	mov	ebx, [Debug_Next_Msg]
srch_lp:
	cmp	ebx, OFFSET32 Debug_Msg_Queue ;Q: start of queue?
	ja	short prev_msg
	cmp	[Debug_Queue_Wrapped], 0    ;Q: queue wrapped?
	je	short dq_exit		    ;	N: done searching
	mov	ebx, OFFSET32 Debug_Next_Msg
prev_msg:
	sub	ebx, SIZE Debug_Msg
	cmp	eax, [ebx.trace_idx]	    ;Q: msg for this exception?
	ja	short dq_exit		    ;	N: exception above last queued
					    ;	   msg, so exit
	jne	srch_lp 		    ;	N: keep searching
	call	Show_Queued_String	    ;	Y: show this msg
	jz	short dq_abort
	jmp	srch_lp 		    ;	   keep searching

dq_exit:or	bl, 1			    ; ensure that Z flag is clear
dq_abort:
	pop	ebx
	ret

EndProc Display_Queued_Strings


;******************************************************************************
;
;   Dump_Queue_List
;
;   DESCRIPTION:    dump all queued strings
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Dump_Queue_List, PUBLIC

	push	ebx

	mov	ebx, [Debug_Next_Msg]
l_srch_lp:
	cmp	ebx, OFFSET32 Debug_Msg_Queue ;Q: start of queue?
	ja	short l_prev_msg
	cmp	[Debug_Queue_Wrapped], 0    ;Q: queue wrapped?
	je	short dql_exit		    ;	N: done searching
	mov	ebx, OFFSET32 Debug_Next_Msg
l_prev_msg:
	sub	ebx, SIZE Debug_Msg
	mov	eax, [ebx.trace_idx]
	mov	ecx, [ebx.queue_vm]
	Trace_Out "#eax: [#ecx] " /noeol
	call	Show_Queued_String	    ;	Y: show this msg
	jz	short dql_exit
	jmp	l_srch_lp		    ;	   keep searching

dql_exit:
	pop	ebx
	ret

EndProc Dump_Queue_List


VMM_CODE_ENDS

ENDIF

	END
