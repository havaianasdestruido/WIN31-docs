
;--------------------------include files---------------

include	switch.inc

;------------------------Data------------------------

gresSwitchInfo		db SIZE Switch_Info DUP(?)
GlobalSwitcherId	dw ?
GMReserved		db 0
sinfo			db SIZE Win386_Startup_Info_Struc DUP(?)
iinfo			db SIZE Instance_Item_Struc *2 DUP(0)

Next_Responder		dd	0
Entry_Responder		dd	0
SuspendedSwitcher 	dd	0
int2fcall		dd	0

	assume	ds:_TEXT

;-----------------------------------------------------------------------------
;
; DoGet_Ith_Program_Entry:
;
; Entry:
; 	ds:di -> Switch_Info struct
;	bl = index to the program array
; Exit:
;	ds:si -> bl'th program entry
;
; Uses:	ax 
;
;-----------------------------------------------------------------------------

DoGet_Ith_Program_Entry proc

     mov al,SIZE Switch_Entry	;get size of switch entry.
     mul bl    			;ax= offset of ith entry
     lea si,[di].Program_List	;get the first position
     add si,ax			;ds:si bl'th first entry in list

     ret

DoGet_Ith_Program_Entry endp


;-----------------------------------------------------------------------------
; Get_Ith_List_Program_Entry:
;
; Entry:
;	ds:di -> Switch_Info struct
;	bl = index to the program in the linked list
; Exit:
;	ds:si -> bl'th program entry
;
; Uses:	AX,CX
;	  
;-----------------------------------------------------------------------------

Get_Ith_List_Program_Entry proc

      xor ch,ch
      mov cl,bl					;save bl
      mov bl,[di].First_In_List
      call DoGet_Ith_Program_Entry		;Get the first entry.
      or cx,cx					;Did we want first entry ?
      jz got_ith				;yes

walk_link:
      mov bl,[si].Next_In_List			;Get the next entry
      call DoGet_Ith_Program_Entry
      loop walk_link				;is this the right one ?

got_ith:
     ret					;return

Get_Ith_List_Program_Entry endp


;--------------------------------------------------------------------------
;
; _TOTOP_ITH_LIST_PROGRAM_ENTRY
;
; Entry:
;	ds:di -> Switch_Info struct
;	bl = index to the program in the linked list
; Exit:
;	es:si -> bl'th program entry and that is moved to the top
;
; Uses:  ax,dx 
;
;--------------------------------------------------------------------------

_TOTOP_ITH_LIST_PROGRAM_ENTRY proc 

      push bx		       		;save logical node number
      or   bl,bl			;is it already at top ?
      jz   totop_exit			;yes, not much to do 

      cmp  bl,[di].Num_Programs		;last in the list ?
      jnz  neither_first_nor_last	;no.
      dec  bl				;previous node
      call Get_Ith_List_Program_Entry	;DS:SI -> previous node.
      mov  al,[si].Next_In_List	        ;node # of node we wanna move to top
      mov  [di].First_In_List,al	;new top node all other links OK
      xor  bl,bl			;need pointer to top node
      jmp  short totop_exit		;done

neither_first_nor_last:

      push bx				;save
      mov  bl,[di].Num_Programs		;last node in list
      call Get_Ith_List_Program_Entry	;DS:SI -> last node in the list
      mov  dx,si			;save pointer
      pop  bx				;restore
      push dx				;save pointer to last node

; get a pointer to the desired node.

      push bx				;save
      call Get_Ith_List_Program_Entry	;DS:SI -> node we want to move to top
      pop  bx				;get back node number
      mov  al,[si].Next_In_List	   	;get the node following it

; link the previous node to the next node.

      push si				;save the pointer to the node.
      push ax			   	;al has pointer to next node
      dec  bl				;prev node, can't be < 0
      call Get_Ith_List_Program_Entry	;ptr to prev node
      pop  ax				;get back saved ptr to next node
      mov  ah,[si].Next_In_List		;get the physical node num of this node
      mov  [si].Next_In_List,al		;link prev to next, skiping this node

; make the desired node the head of the list.

      mov  al,ah			;save desired nodes physical index
      xchg [di].First_In_List,ah	;point start to this node

; chain the desired node to the original top of the list

      pop  si				;get back ptr to this node
      mov  [si].Next_In_List,ah 	;chain to the original top node

; make last node point to the desired node.

      pop  si				;was pushed into DX, ptr to last node
      mov  [si].Next_In_List,al		;last points to new first

; need pointer to top node.

      xor  bl,bl			;now the node is at top

totop_exit:

      call Get_Ith_List_Program_Entry	;get back a pointer to the top node
      pop  bx				;restore original node number
      mov  dx,ds			;get the ptr to the node in dx:ax
      mov  ax,si
      ret

_TOTOP_ITH_LIST_PROGRAM_ENTRY endp

;-----------------------------------------------------------------------
;
; _GO_Z_NEXT:
;
; Reorder the program list such that the next Z order program is
; brought to front and the Z order is maintained.
; ie first in list is second and second is first
; 	Entry:
;		ds:di -> Switch_Info struct
;	Exit:
;		NO CY
;		ds:di -> Switch_Info struct
;		CY
;	        Less than two programs in list
;	Uses:
;		ax,bx,cx,dx
;
;------------------------------------------------------------------------
_GO_Z_NEXT proc
	cmp [di].Num_Programs,1
	jb  outofhere			;if Num of pgms less than one NO ACTION
	mov bl,[di].First_In_List	
	call DoGet_Ith_Program_Entry	;ds:si -> first in list.
	mov bl,[si].Next_In_List	;get second
	mov al,SIZE Switch_Entry
	mul bl	 			;ax=offset in pgm list of second entry
	lea bp,[di].Program_List
	add bp,ax  			;ds:bp holds second entry in list
	xchg si,bp			;ds:si -> 2nd entry.ds:bp->first in list
	mov cl,[si].Next_In_List	;get 3rd in list.
	xchg si,bp			;again ds:bp -> 2nd entry.ds:si->first
	mov dl,[si].Next_In_List	;cl = 3rd, dl = 2nd
	mov [si].Next_In_List,cl	;link first point to third.

;HEAD -> SI=First->third ; BP=Second->third	

	mov al,[di].First_In_List	;get first.
	xchg si,bp			;ds:bp ->first,ds:si->2nd
	mov [si].Next_In_List,al	;make second point to first.
	xchg si,bp			;ds:bp->2nd, ds:si->1st

;HEAD -> SI=First->third ; BP=Second->First

	mov [di].First_In_List,dl	;make 2nd entry first.
	clc				;no error

;HEAD=Second -> SI=First->third ;
;set that last guy to point to front

	mov bl, [di].Num_Programs	;prepare to get last program.
	push dx	
	call Get_Ith_List_Program_Entry	;get it
	pop dx
	mov [si].Next_In_List,dl	;ds:si->last, make it point to first.

outofhere:

	ret
_GO_Z_NEXT endp


;---------------------------------------------------------------------------
;
; _Delete_Program_From_List
; 	Entry:
;		ds:di -> Switch_Info struct
;		bl = index in the list of the element to delete.
;	Exit:
;		None
;	Uses:
;		BUGBUG
;	
;---------------------------------------------------------------------------
	
_DELETE_PROGRAM_FROM_LIST proc
    or bl,bl
    jz special					;if deleting F_I_L,special case
    dec bl					;dec index
dodelete:
    call Get_Ith_List_Program_Entry		;get the predecessor pgm entry
    mov bl,[si].Next_In_List			;get entry index(to be deleted)
    mov bp,si					;save previous address
    call DoGet_Ith_Program_Entry		;get entry ds:si(to be deleted)
    mov dl,[si].Next_In_List			;save the successor
    mov [si].Program_Flags,F_FREE		;free the entry
    mov word ptr [si].Program_Id,0		;some initialization
    mov byte ptr [si].Path_Id,0			;
    mov si,bp					;ds:si -> predecessor
    mov [si].Next_In_List,dl			;prdecessor -> successor.
    dec [di].Num_Programs			;reflect the deletion
    ret						;get out.
special:
    call _GO_Z_NEXT				;switch 1st and second entries.
    mov bl,0					;Now case similar to deleting
    jmp short dodelete				;second entry.
_DELETE_PROGRAM_FROM_LIST endp


;-----------------------------------------------------------------------------
;
; _GO_Z_PREV
;
; Reorder the program list such that the previous Z order program is
; brought to front and the Z order is maintained.
; ie last goes to first
; 	Entry:
;		ds:di -> Switch_Info struct
;	Exit:
;		NO CY
;		ds:di -> Switch_Info struct
;		CY
;	        Less than two programs in list
;	Uses:
;		ax,bx,cx,dx
;
;-----------------------------------------------------------------------------

_GO_Z_PREV proc
    mov bl,[di].Num_Programs			;how many pgms ?
    cmp bl,1					;if less than 1 no action
    jb prevout
    dec bl					;dec index
    mov dl,[di].First_In_List			;get first guy
    call Get_Ith_List_Program_Entry		;ds:si -> penultimate entry ?
    mov bl,[si].Next_In_List			;get index of last entry.
    mov [di].First_In_List,bl			;make last entry first
    clc
prevout:
    ret
_GO_Z_PREV endp


;-----------------------------------------------------------------------
;
; _GO_NEXT
;
; Reorder the program list such that the previous Z order program is
; brought to front and the Z order is maintained.
; ie last goes to first
;	Entry:
;		ds:di -> Switch_Info struct
;	Exit:
;		NO CY
;		ds:di -> Switch_Info struct
;		CY
;		Less than two programs in list
;	Uses:
;		ax,bx,cx,dx
;-----------------------------------------------------------------------

_GO_NEXT proc
       mov cl,[di].Num_Programs
       cmp cl,1
       jb nextout			;if only one pgm in list getout
       mov bl,[di].First_In_List	
       call DoGet_Ith_Program_Entry	;ds:si -> first entry
       mov al,[si].Next_In_List		;get second entry
       mov [di].First_In_List,al	;make it first.
nextout:
    ret
_GO_NEXT endp

;-----------------------------------------------------------------------
;
; _GET_LIST_LENGTH
;
;	Entry:
;		ds:di -> Switch_Info struct
;	Exit:
;		ax = number of items in list (zero based,  -1 == 0)
;
;	Uses:	None
;-----------------------------------------------------------------------

_GET_LIST_LENGTH proc
       xor ax,ax
       mov al,[di].Num_Programs		;return #programs (base 0)
       mov ah,[di].Num_Wpgms		;return dummy entries created by windows

       ret
_GET_LIST_LENGTH endp

;-----------------------------------------------------------------------
;
; _GET_GLOBAL_SWITCH_DATA
;
;	Entry:
;		ds:di -> Switch_Info struct
;	Exit:
;		dx:ax -> global data structure
;	Uses:	NONE
;-----------------------------------------------------------------------

_GET_GLOBAL_SWITCH_DATA proc
	mov dx,ds		;This was set-up on entry. Swap ds and get out
        mov ax,di	
	ret
_GET_GLOBAL_SWITCH_DATA endp


;------------------------------------------------------------------------
;
; _GET_ITH_ENTRY_DATA
;
;	Entry:
;		ds:di -> switcher info struct
;		bl = the index in the list
;
;	Exit:
;		dx:ax -> ith entry.	BUGBUG es:si -> ith entry
;
;	Uses:	same as Get_Ith_List_Program_Entry
;
;-------------------------------------------------------------------------
_GET_ITH_ENTRY_DATA proc

      	call Get_Ith_List_Program_Entry
   	push ds				
	pop es
	mov	ax,si
	mov	dx,ds
     ret
_GET_ITH_ENTRY_DATA endp

handle_identify proc

	push	si
	push	ds				;make ds address data
	push	cs
	pop	ds
	lea	si,sinfo			;ds:si -> scbi_entry
	mov	word ptr [si].SIS_Next_Dev_Ptr,bx
	mov	word ptr [si].SIS_Next_Dev_Ptr+2,es
	mov	bx,ds
	mov	es,bx
	mov	bx,si
	pop	ds
	pop	si
	ret

handle_identify endp


chain_int2f DD	?

;-----------------------------------------------------------------------
;
; Switcher_Unhook:
;	Entry: ds->data
;-----------------------------------------------------------------------

Switcher_UnHook proc

;first we de-allocate our switcher_id, if we have one

    	cmp	GlobalSwitcherId,0
    	jnz 	noIDfree  			;we were handling IDs
    	mov 	ax,SWTCH_FREE_SWTCH_ID
    	xor 	bx,bx
    	mov 	es,bx
    	mov 	di,bx
    	mov 	bl,gresSwitchInfo.Switcher_Id
    	int 	2fh    				;do free_switcher id
noIDfree:
	mov	ax,SWTCH_BUILD_CALLOUT		;build call out chain.
	xor	bx,bx
	mov	es,bx
	mov	cx,bx
	mov	dx,bx
	int	2fh				;build call out chain
	mov	ax,es
	or	ax,bx
	jz	SU_GetOut			;No responders
Callout_Loop:
	mov	ax,es:[bx]
	mov	word ptr Next_Responder,ax
	mov	ax,es:[bx+2]
	mov	word ptr Next_Responder+2,ax
	mov	ax,es:[bx+4]
	mov	word ptr Entry_Responder,ax
	mov	ax,es:[bx+6]
	mov	word ptr Entry_Responder+2,ax
	xor	di,di
	mov	es,di		
	mov	bx,di
	cmp	GlobalSwitcherID,0		;were we handling switcher ids
	jz	@F				;some other switcher handling them
	mov	bx,1	
@@:
	mov	ax,SWTCH_SWITCHER_EXIT		; make the switcher call.
	call	dword ptr cs:Entry_Responder	;make the call.

	mov	bx,word ptr Next_Responder+2
	mov	es,bx
	or	bx,word ptr Next_Responder
	jz	SU_GetOut
	mov	bx,word ptr Next_Responder
	jmp	CallOut_Loop
SU_GetOut:

	mov	ax, word ptr SuspendedSwitcher
	or	ax, word ptr SuspendedSwitcher+2
	jz	@F				;No switcher was suspended.
	mov	ax,SWTCH_RESUME_SWITCHER	;resume old switcher.
	xor	di,di
	mov	es,di
	call	dword ptr cs:SuspendedSwitcher
@@:
    	lds 	dx, chain_int2f
    	mov  	ax, 252fh
    	int  	21h				;Restore old int 2f handler
	mov	ax,cs
	mov	ds,ax
    	ret

Switcher_UnHook endp


TaskListHandler LABEL WORD
	DW	    _GO_Z_NEXT
	DW	    _GO_Z_PREV
	DW	    _DELETE_PROGRAM_FROM_LIST
	DW	    _GO_NEXT
	DW	    _GET_LIST_LENGTH
	DW	    _GET_GLOBAL_SWITCH_DATA
	DW	    _GET_ITH_ENTRY_DATA
        DW          _TOTOP_ITH_LIST_PROGRAM_ENTRY


FunctionList	LABEL	BYTE

	dw	SWTCH_STRUCT_HANDLE	;switcher manipulation umbrella
	dw	do_handleit		;the handler
	dw	SWTCH_ALLOC_SWTCH_ID
	dw	alloc_id		;alloc id
	dw	SWTCH_FREE_SWTCH_ID
	dw	free_id			;free id
	dw	SWTCH_IDENTIFY_INSTANCE_DATA
	dw	Identify_Instance	;identify instance
	dw	GET_GM_DISPATCHER
	dw	Get_Dispatch_Addr	;gets the dispatcher address
	dw	INSTALLATION_CHECK	
	dw	Identify				
DefaultAction:
	dw	0
	dw	Chain_On		;We don't handle it.

;-----------------------------------------------------------------------
;
; handle_lists:
;
;	ISR of stub for int 2fh
;
;	Entry:
;		ax = code
;		
;	Exit:
;		Depends on ax
;
;	Uses:	
;		Depends on ax
;		
;-----------------------------------------------------------------------

handle_lists proc far

	cmp	word ptr cs:[int2fcall+2],0	; is there anyone to be called
	jz	SHORT @F
	call	cs:[int2fcall]
@@:
	cmp	ax,W386_Restart_Cmd		; special code?
	jne	SHORT @F
	jmp	Do_RC
@@:
	push	ds
	push	bp
	
	push	cs
	pop	ds

	mov	word ptr ds:[DefaultAction],ax	;jam it with current code
	lea	bp,FunctionList			;prepare to compare ax

@@:
	cmp	word ptr ds:[bp],ax
	jz	@F				;if ax is same as code, get out
	add	bp,4				;compare next code.
	jmp	@B
@@:
	add	bp,2				;now jump to ds:[bp]
	jmp	ds:[bp]

chain_on:					;if code is not handled.
	pop	bp
	pop	ds
    	jmp 	DWORD PTR cs:[chain_int2f]

do_handleit:

    	cmp 	si,MAX_HANDLER_CALL
    	ja	chain_on
	
    	push 	bx
    	push 	cx

	clc					;assume no error.
    	lea 	di,gresSwitchInfo
    	shl 	si,1
    	call 	cs:TaskListHandler[si]

    	pop 	cx
    	pop 	bx
	jmp	short APIexit_NOXOR	

alloc_id:

    	cmp 	GlobalSwitcherId,0
    	je	chain_on  			;we arent' handling them
    	call 	Alloc_Switcher_Id
    	jmp 	short APIexit

free_id:
    	cmp 	GlobalSwitcherId,0
    	je	chain_on  			;we arent' handling them
    	call 	Free_Switcher_Id
    	jmp 	short APIexit

identify_instance:
	
	pop	bp
	pop	ds
	pushf
	call	DWORD PTR cs:[chain_int2f]	;call handler below us.
	call	handle_identify			;do our handling
	xor	ax,ax				;no error
	jnc	@F

Identify:
	
	mov	bx,VERSION31
	mov	cx,ds:whichmode
	jmp	short APIexit

Get_Dispatch_Addr:

	cmp	ds:GMReserved,1
	jnz	APIexit_NOXOR			;no global memory was reserved.
	mov	bx,ds
	mov	es,bx
	lea	bx,GM_Dispatcher

APIexit:

    	xor 	ax,ax  				;carry cleared

APIexit_NOXOR:
	pop	bp
	pop	ds
@@:
    	iret	
       
handle_lists endp



;------------------------------------------------------------------------
;
; Alloc_Switcher_Id:
;
;	Entry:
;		none
;	Exit:
;		bx =	new id (or zero if none allocated)
; 	Uses:
;		AX 
;------------------------------------------------------------------------

Alloc_Switcher_Id proc near

	push 	dx

    	mov 	ax,GlobalSwitcherId
    	cmp 	ax,0FFFFh			;are there any free ids?
    	je  	no_free_ids			;no, error out

    	mov 	dx,1 
    	mov 	bx,dx  			;bx is the id counter; 1 is our ID!
next_id:

    	shl 	dx,1			;because we are ID 1, we start with 2
    	inc 	bx			;NOTE we are ID 1
    	test 	ax,dx
    	jz 	do_alloc_id
    	jmp	short next_id
do_alloc_id:
    	or 	ax,dx
    	mov 	cs:GlobalSwitcherId,ax  ;bx holds return ID
done_alloc_id:
    	pop 	dx
    	ret	      
no_free_ids:
    	xor 	bx,bx
	jmp 	short done_alloc_id		

Alloc_Switcher_Id endp

;------------------------------------------------------------------------
;
; Free Switcher_Id
;
;	Entry:
;  		bx = ID to free
;	Exit:
;		bx = 0 if ID freed
;	     	bx = -1 if ID not freed
;	Uses:
;		AX 
;-------------------------------------------------------------------------

Free_Switcher_Id proc near
    	push 	dx
    	cmp 	bx,1   				;id 1 is us!
    	jbe 	invalid_id
    
    	cmp 	bx,16
    	ja  	invalid_id 			;only 16 valid ids

    	mov 	ax,GlobalSwitcherId
    	mov 	dx,1
skip_id:
    	dec	bx     				;bx is not 1 (our id)
    	jz  	dofree_id
    	shl 	dx,1
    	jmp 	short skip_id
dofree_id:
    	test 	ax,dx
    	jz 	invalid_id 			;this is was not set!
 
    	not 	dx 				;make a mask
    	and 	ax,dx
    	xor 	bx,bx	
done_free:
    	pop 	dx
    	ret
invalid_id:
    	mov 	bx,-1
    	jmp 	short done_free

Free_Switcher_Id endp


