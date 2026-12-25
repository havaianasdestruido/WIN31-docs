PAGE 58,132
;******************************************************************************
TITLE APIBUFF.ASM -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	APIBUFF.ASM
;
;   Version:	2.00
;
;   Date:	07-Apr-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   07-Apr-1989 RAL Rewrite
;
;==============================================================================


	.386p

	PUBLIC	V86_Copy_Buff_Start
	PUBLIC	V86_Copy_Buff_Size

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

.XLIST
	INCLUDE VMM.Inc
	INCLUDE opttest.Inc
	INCLUDE Debug.Inc
	INCLUDE V86MMGR.Inc
	INCLUDE V86LOC.Inc
.LIST


VxD_IDATA_SEG
VxD_IDATA_ENDS


VxD_DATA_SEG
	EXTRN	V86_CB_Offset:DWORD

V86_Free_Buff_Exception Exception_Handler_Struc<,OFFSET32 V86_FB_Fault_Start,OFFSET32 V86_FB_Fault_End,OFFSET32 V86MMGR_Free_Buff_Exception>


V86_Xlat_Segment    dw	    ?	    ; MUST STAY TOGETHER


V86_Copy_Buff_Start db	    ?
V86_Copy_Buff_Size  db	    ?

VxD_DATA_ENDS




Alt_Reg_Off EQU Client_Alt_GS-Client_GS

VxD_ICODE_SEG

;******************************************************************************
;
;   V86MMGR_API_Buff_Init
;
;   DESCRIPTION:
;	Installs an exception handler for V86MMGR_Free_Buffer copy code.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	None
;
;   USES:
;	ESI, Flags
;
;==============================================================================

BeginProc V86MMGR_API_Buff_Init

	mov	esi, OFFSET32 V86_Free_Buff_Exception
	VMMcall Install_Exception_Handler
	jmp	V86MMGR_API_Buff_Create_VM

EndProc V86MMGR_API_Buff_Init


VxD_ICODE_ENDS

;------------------------------------------------------------------------------

VxD_CODE_SEG

;******************************************************************************
;
;   V86MMGR_API_Buff_Create_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc V86MMGR_API_Buff_Create_VM

	Assert_VM_Handle ebx

	pushad
	mov	esi, [V86_CB_Offset]
	movzx	edi, [V86_Copy_Buff_Size]
	xor	eax, eax
	mov	ecx, eax			; Assume not system VM
	VMMcall Test_Sys_VM_Handle
	jne	SHORT V86MMGR_ABCV_Allocate
	or	ecx, PageFixed
V86MMGR_ABCV_Allocate:
	VMMcall _PageAllocate, <edi,PG_VM,ebx,eax,eax,eax,eax,ecx>
	test	eax, eax
	jz	SHORT V86MMGR_ABCV_Error
	mov	[ebx+esi.V86_CB_Xlat_Buff_Handle], eax
	movzx	ecx, [V86_Copy_Buff_Start]
	VMMcall _MapIntoV86, <eax, ebx, ecx, edi, 0, 0>

	movzx	eax, [V86_Copy_Buff_Start]
	shl	eax, 8
	mov	[ebx+esi.V86_CB_Xlat_V86_Seg], ax
	shl	eax, 4
	add	eax, [ebx.CB_High_Linear]
	mov	[ebx+esi.V86_CB_Xlat_Buff_Lin], eax
	movzx	eax, [V86_Copy_Buff_Size]
	shl	eax, 12
	mov	[ebx+esi.V86_CB_Xlat_Buff_Ptr], eax
	mov	[ebx+esi.V86_CB_Xlat_Buff_Size], eax

	popad
	clc
	ret

V86MMGR_ABCV_Error:
	stc
	popad
	ret

EndProc V86MMGR_API_Buff_Create_VM


;******************************************************************************
;
;   V86MMGR_API_Buff_Not_Exec
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle
;	ESI = Offset in control block of V86MMGR per-vm data
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc V86MMGR_API_Buff_Not_Exec

	Assert_VM_Handle ebx

	pushad
	xor	ecx, ecx
	xchg	ecx, [ebx.esi.V86_CB_Xlat_Buff_Handle]
	jecxz	V86MMGR_ABNE_Exit
	VMMcall _PageFree, <ecx, 0>
V86MMGR_ABNE_Exit:
	popad
	ret

EndProc V86MMGR_API_Buff_Not_Exec


BeginDoc
;******************************************************************************
;
;   V86MMGR_Load_Client_Ptr
;
;   DESCRIPTION:
;	This  service  will  load  FS:ESI  with  the  specified
;	Client_Seg:Offset.   If the  VM  is  running  a  16-bit
;	protected mode	then the high word of the offset in ESI
;	will be  zeroed.   Otherwise, if  the VM  is running  a
;	32-bit program	or is  in VxD_Exec_Mode  then the  high
;	word of  ESI will  not be  zeroed.   This  allows  most
;	translation procedures to operate correctly without the
;	need to test the execution mode of the current VM.
;
;	The value passed in AX should be formed from the Client
;	Register Structure  equates.   For example, to load the
;	VM's DS:(E)DX you would use the following code:
;
;		mov	ax, (Client_DS * 100h) + Client_DX
;		VxDcall V86MMGR_Load_Client_Ptr
;		(FS:ESI -> Same address as Client_DS:(E)DX).
;
;   ENTRY:
;	VM must be in protected mode
;	AH = Client segment register equate
;	AL = Client offset register equate
;	EBX = Current VM Handle
;	EBP -> Client register structure
;
;   EXIT:
;	FS:ESI -> Client's buffer
;
;   USES:
;	FS, ESI, Flags
;
;==============================================================================
EndDoc

BeginProc V86MMGR_Load_Client_Ptr, Service

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	push	ecx

	movzx	ecx, ah
	mov	fs, WORD PTR [ebp+ecx]

	movzx	ecx, al
	mov	esi, DWORD PTR [ebp+ecx]

	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT V86_LCP_Offset_Valid
	movzx	esi, si
V86_LCP_Offset_Valid:

	pop	ecx
	ret

EndProc V86MMGR_Load_Client_Ptr

BeginDoc
;******************************************************************************
;
;   V86MMGR_Allocate_Buffer
;
;   DESCRIPTION:
;	Allocates a  portion of  the current  VM's  translation
;	buffer and  optionally copies  data from the PM pointer
;	in FS:ESI into the allocated buffer.
;
;	Note that  this service  will map  fewer bytes than the
;	value specified  in the  ECX parameter if the length of
;	the buffer  would extend  past the  FS	segment  limit.
;	Therefore, you	need to  preserve the value returned in
;	ECX from  this service	to use	when  deallocating  the
;	buffer using V86MMGR_Free_Buffer.
;
;	The buffers  are maintained as a stack.  Therefore, the
;	last buffer allocated must be the first buffer freed.
;
;   ENTRY:
;	Current VM must be in protected mode
;	EBX = Current VM Handle
;	EBP -> Client register structure
;	ECX = Number of bytes to allocate
;	FS:ESI = Pointer to extended memory to copy
;	If carry flag is set then
;	     Source buffer will be copied into V86 buffer
;	else
;	     Source buffer will not be copied into V86 memory
;
;   EXIT:
;	If carry set then
;	     ERROR:  Could not allocate buffer (out of space)
;	else
;	     ECX  =   Actual  number  of  bytes  allocated  (<=
;	original ECX)
;	     High word	of EDI	= V86  segment	of  translation
;	buffer
;	     Low word of EDI = Offset of allocated buffer
;
;   USES:
;	ECX, EDI, Flags
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Allocate_Buffer, High_Freq, Service

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	push	eax
	pushfd

	mov	ax, fs				; AX = Selector to map
	lsl	eax, eax			; EAX = Selector limit
	inc	eax				; EAX = # of bytes in segment
	jz	SHORT V86_AB_Length_Valid	; Flat selector -- Length OK!
	sub	eax, esi			; EAX = Max mapable length
	cmp	eax, ecx			; Q: Is this <= amount requested
	jae	SHORT V86_AB_Length_Valid	;    Y: Good!  Map right length
	mov	ecx, eax			;    N: Force to this length

V86_AB_Length_Valid:
	mov	eax, [V86_CB_Offset]		    ; EAX = DOS MGR's CB offset
	mov	edi, [ebx+eax.V86_CB_Xlat_Buff_Ptr]  ; Get the current buffer ptr
	sub	edi, ecx			    ; Zap ECX bytes
	jb	SHORT V86_AB_Alloc_Failed	   ; If < 0 then can't do it
	mov	[ebx+eax.V86_CB_Xlat_Buff_Ptr], edi  ; else store new pointer

	popfd					; Q: Should we copy buffer?
	jnc	SHORT V86_AB_Allocate_Done	;    N: DONE!

	push	esi				; WATCH OUT!  ESP relative
	push	edi				; references below must change
	push	ecx				; if push order changes.

;
;   Now copy the sucker into the buffer.
;
	cld
	add	edi, [ebx+eax.V86_CB_Xlat_Buff_Lin]

	Begin_Touch_1st_Meg
	shr	ecx, 2
	rep	movs DWORD PTR es:[edi], DWORD PTR fs:[esi]
	mov	ecx, DWORD PTR [esp]
	and	ecx, 11b
	rep	movs BYTE PTR es:[edi], BYTE PTR fs:[esi]
	End_Touch_1st_Meg

	pop	ecx
	pop	edi
	pop	esi

V86_AB_Allocate_Done:
	.ERRNZ V86_CB_Xlat_V86_Seg-V86_CB_Seg_Overlay-2
	or	edi, DWORD PTR [ebx+eax.V86_CB_Seg_Overlay]
	pop	eax
	clc
	ret


V86_AB_Alloc_Failed:
	Debug_Out "V86MMGR Warning:  Unable to allocate mapping buffer"
	popfd
	pop	eax
	stc
	ret

EndProc V86MMGR_Allocate_Buffer


BeginDoc
;******************************************************************************
;
;   V86MMGR_Free_Buffer
;
;   DESCRIPTION:
;	Deallocates  a	 buffer  that	was  allocated	by  the
;	V86MMGR_Allocate_Buffer service.   It  will  optionally
;	copy data  from the  translation buffer  to the  buffer
;	pointed to by FS:ESI.
;
;	The buffers  are maintained as a stack.  Therefore, the
;	last buffer allocated must be the first buffer freed.
;
;   ENTRY:
;	Current VM must be in protected mode
;	EBX = Current VM Handle
;	EBP -> Client register structure
;	ECX  =	 Number  of   bytes  to   free	(returned  from
;	Allocate_Buffer)
;	FS:ESI = Pointer to extended memory buffer
;	If carry flag is set then
;	     Buffer will  be  copied  from  V86  memory  before
;	buffer freed
;	else
;	     Buffer will not be copied
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Free_Buffer, Service

	Assert_Cur_VM_Handle ebx

	jnc	SHORT V86_FB_Skip_Copy

;
;   NOTE:  To copy the data back to a selector, you can't use the client's
;   selector since it may be a CODE SEGMENT.  To avoid a GP fault we have
;   to use the _SelectorMapFlat service to get the linear address of the
;   segment.  We use the LAR instruction to see if this uglieness is necessary.
;
	pushad
	Begin_Touch_1st_Meg

	mov	edi, fs
	lar	edx, edi
	test	dh, D_CODE			    ; Q: Is this a code segment?
	jnz	SHORT V86_FB_Disgusting_Slow_Path   ;	 Y: Be real slow
	test	dh, D_W 			    ;	 N: Q: Writeable?
	jz	SHORT V86_FB_Disgusting_Slow_Path   ;	       N: Damn
	mov	es, edi 			    ;	 N: Change ES to segment
	mov	edi, esi			    ;	    Set dest copy offset

V86_FB_Do_Copy:
	add	ebx, [V86_CB_Offset]		    ; EBX -> V86MMGR's CB data
	mov	esi, [ebx.V86_CB_Xlat_Buff_Ptr]     ; Get current buff pointer
	add	esi, [ebx.V86_CB_Xlat_Buff_Lin]     ; ESI -> Linear buff addr

	cld

;
;   NOTE:  Exception handler spans this code so we don't need to do limit
;	   checking on ES
;
V86_FB_Fault_Start LABEL NEAR
	mov	eax, ecx
	shr	ecx, 2
	rep	movsd
	mov	ecx, eax
	and	ecx, 11b
	rep	movsb
V86_FB_Fault_End LABEL NEAR

	mov	ax, ds				    ; Restore ES to proper value
	mov	es, ax

	End_Touch_1st_Meg
	popad

V86_FB_Skip_Copy:
	push	ebx
	add	ebx, [V86_CB_Offset]		    ; EBX -> V86MMGR's CB data
	add	[ebx.V86_CB_Xlat_Buff_Ptr], ecx     ; Return buff space to stack
	pop	ebx
	ret

V86_FB_Disgusting_Slow_Path:
	VMMcall _SelectorMapFlat, <ebx, fs, 0>	    ; Get base of dest segment
	mov	ecx, [esp.Pushad_ECX]		    ; Was trashed by proc call
	lea	edi, [eax+esi]			    ; Offset = base+offset
	jmp	V86_FB_Do_Copy

EndProc V86MMGR_Free_Buffer

;******************************************************************************
;
;   V86MMGR_Free_Buff_Exception
;
;   DESCRIPTION:
;	This is the exception handler for V86MMGR_Free_Buffer.	Under the
;	retail build of Win386, the exception will jump directly to the label
;	V86_FB_Fault_End.  This handler is only used for debugging
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

IFDEF DEBUG
BeginProc V86MMGR_Free_Buff_Exception

	Debug_Out "V86MMGR_Free_Buffer exception:  Fault copying to user's memory"
	jmp	V86_FB_Fault_End

EndProc V86MMGR_Free_Buff_Exception
ELSE
V86MMGR_Free_Buff_Exception EQU V86_FB_Fault_End
ENDIF


;******************************************************************************


Jmp_Tab_Entry MACRO Name
	.ERRNZ Name*4 - ($-V86_Xlat_Call_Table)
	dd	OFFSET32 V86MMGR_&Name
	ENDM

VxD_DATA_SEG
V86_Xlat_Call_Table LABEL DWORD
	Jmp_Tab_Entry Xlat_Exec_Int
	Jmp_Tab_Entry Xlat_Fixed_Len
	Jmp_Tab_Entry Xlat_Var_Len
	Jmp_Tab_Entry Xlat_Calc_Len
	Jmp_Tab_Entry Xlat_ASCIIZ
	Jmp_Tab_Entry Xlat_Jmp_To_Proc
	Jmp_Tab_Entry Xlat_Return_Ptr
	Jmp_Tab_Entry Xlat_Return_Seg
V86_Xlat_Table_Size	EQU	($-V86_Xlat_Call_Table)/4
VxD_DATA_ENDS

PURGE Jmp_Tab_Entry

BeginDoc
;******************************************************************************
;
;   V86MMGR_Xlat_API
;
;   DESCRIPTION:
;	This service  is actually  a  simple  interpreter  that
;	executes scripts  that are created using macros defined
;	in V86MMGR.INC.   The  macros are  described in  detail
;	in V86MMGR.DOC
;
;   ENTRY:
;	EBX = Current VM Handle
;	EBP -> Client register structure
;	EDX -> Script to translate
;
;   EXIT:
;	 EDX is destroyed
;	 If carry set then
;	      Error while executing script
;	 else
;	      Script has been executed successfully
;
;   USES:
;	EDX,FLAGS
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Xlat_API, Service

	push	eax
	movzx	eax, BYTE PTR [edx]
IFDEF DEBUG
	cmp	eax, V86_Xlat_Table_Size
	jb	SHORT V86MMGR_Xlat_API_OK
	Debug_Out "Error: invalid API script passed to V86MMGR_Xlat_API"
V86MMGR_Xlat_API_OK:
ENDIF

	inc	edx
	mov	eax, V86_Xlat_Call_Table[eax*4]
	xchg	eax, DWORD PTR [esp]
	ret

EndProc V86MMGR_Xlat_API


;******************************************************************************
;     P R O C E D U R E S   U S E D   B Y   V 8 6 M M G R___X L A T___A P I
;******************************************************************************

;******************************************************************************
;
;   V86MMGR_Xlat_Exec_Int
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

BeginProc V86MMGR_Xlat_Exec_Int

	push	eax
	movzx	eax, BYTE PTR [edx]
	VMMcall Begin_Nest_V86_Exec
	VMMcall Exec_Int
	pop	eax
	VMMjmp	End_Nest_Exec

EndProc V86MMGR_Xlat_Exec_Int


;******************************************************************************
;
;   V86MMGR_Xlat_Jmp_To_Proc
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

BeginProc V86MMGR_Xlat_Jmp_To_Proc

	add	edx, 4
	jmp	DWORD PTR [edx-4]

EndProc V86MMGR_Xlat_Jmp_To_Proc


;******************************************************************************
;
;   V86MMGR_Xlat_Fixed_Len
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

BeginProc V86MMGR_Xlat_Fixed_Len

	push	ecx
	movzx	ecx, WORD PTR [edx]
	add	edx, 2
	call	V86MMGR_Xlat_Pointer_Len_ECX
	pop	ecx
	ret

EndProc V86MMGR_Xlat_Fixed_Len


;******************************************************************************
;
;   V86MMGR_Xlat_Var_Len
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

BeginProc V86MMGR_Xlat_Var_Len

	push	ecx
	movzx	ecx, BYTE PTR [edx]
	mov	cx, WORD PTR [ebp+ecx]
	inc	edx
	call	V86MMGR_Xlat_Pointer_Len_ECX
V86MMGR_Restore_ECX:
	pop	ecx
	ret

EndProc V86MMGR_Xlat_Var_Len


;******************************************************************************
;
;   V86MMGR_Xlat_Calc_Len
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

BeginProc V86MMGR_Xlat_Calc_Len

	push	ecx
	push	OFFSET32 V86MMGR_Restore_ECX

	push	fs				; These are popped by other proc
	push	eax
	push	esi

	movzx	eax, WORD PTR [edx+4]
	VxDcall V86MMGR_Load_Client_Ptr
	call	DWORD PTR [edx]

	add	edx, 4
	jmp	SHORT V86MMGR_Xlat_FS_ESI_Loaded; POPS 2 REGISTERS AND "RETURNS"
						; TO A POP ECX/RET ABOVE!

EndProc V86MMGR_Xlat_Calc_Len


;******************************************************************************
;
;   V86MMGR_Xlat_Pointer_Len_ECX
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

BeginProc V86MMGR_Xlat_Pointer_Len_ECX

	push	fs
	push	eax
	push	esi

	mov	ax, WORD PTR [edx]
	VxDcall V86MMGR_Load_Client_Ptr 	; FS:ESI -> Buffer to Xlat

;
;   2nd ENTRY POINT!  Called from V86MMGR_Xlat_Calc_Len with FS, EAX
;   and ESI already pushed on stack.  AH=Client_Seg offset, AL=Client_Off
;
V86MMGR_Xlat_FS_ESI_Loaded:
	push	edi
	stc					; Copy the data in
	VxDcall V86MMGR_Allocate_Buffer 	; Copy the sucker to V86 land

	movzx	eax, al 			; EAX = Client off reg offset
	add	eax, ebp			; EAX -> Client offset reg
	push	DWORD PTR [eax] 		; Save original offset
	mov	WORD PTR [eax], di		; Set new one for V86 mode
	push	eax

	movzx	eax, BYTE PTR [edx+1]		; AH = Cli Seg, AL = Cli Off
	shr	edi, 16
	xchg	[eax+ebp+Alt_Reg_Off], di	; Seg V86 segment

	add	edx, 2				; Bump EDX to next Xlat code
	VxDcall V86MMGR_Xlat_API		; Recurse!

	mov	[eax+ebp+Alt_Reg_Off], di	; Restore original V86 segment

	pop	eax
	pop	DWORD PTR [eax] 		; Restore original offset
	stc					; Copy the data back out
	VxDcall V86MMGR_Free_Buffer		; Copy data back to PM

	pop	edi

	pop	esi
	pop	eax
	pop	fs
	ret

EndProc V86MMGR_Xlat_Pointer_Len_ECX




;******************************************************************************
;
;   V86MMGR_Xlat_ASCIIZ
;
;   DESCRIPTION:
;
;   NOTE:
;	DOS has a tendency to look one byte past the end of the string "\"
;	to look for ":\" followed by a zero.  For this reason, we always
;	map three extra bytes of every string.	We don't want DOS reading
;	random memory since it will possibly mess up adapters such as the
;	IBM Token Ring adapter if the memory configuration is just right.
;	Note that strings that terminate at the last byte of segment will
;	be handled properly by the V86MMGR_Allocate_Buffer service.  In
;	this (very unlikely) case, the extra byte will not be copied.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc V86MMGR_Xlat_ASCIIZ

	push	fs
	push	eax
	push	ecx
	push	esi
	push	edi

	mov	ax, WORD PTR [edx]		; AH = Cli Seg, AL = Cli Off
	VxDcall V86MMGR_Load_Client_Ptr 	; FS:ESI -> Buffer to Xlat

;
;   Compute the length of the string.
;
	Begin_Touch_1st_Meg
	push	es

	mov	ax, fs
	mov	es, ax
	mov	edi, esi

	lsl	ecx, eax			; ECX = Segment limit (max len)
	sub	ecx, edi			; Knock off starting offset
	inc	ecx
	cld
	xor	al, al
	repne scasb				; Look for a zero byte
	pop	es
	je	SHORT V86_ASCIIZ_OK
	Debug_Out "ERROR:  Unable to map ASCIIZ string -- Cant find null terminator.  Will copy 100h bytes"
	lea	edi, [esi+100h] 		; Copy 100h bytes by default!
V86_ASCIIZ_OK:
	sub	edi, esi			; EDI = Total length
	lea	ecx, [edi+3]			; ECX = Number of bytes to copy
						; SEE NOTE FOR EDI+3 EXPLANATION
	End_Touch_1st_Meg


;
;   Copy the buffer into V86 memory
;
	stc					; Copy into the buffer
	VxDcall V86MMGR_Allocate_Buffer 	; Copy the sucker to V86 land

	movzx	eax, BYTE PTR [edx]		; EAX = Client off reg offset
	add	eax, ebp			; EAX -> Client offset reg
	push	DWORD PTR [eax] 		; Save original offset
	mov	WORD PTR [eax], di		; Set new one for V86 mode
	push	eax

	movzx	eax, BYTE PTR [edx+1]		; AH = Cli Seg, AL = Cli Off
	shr	edi, 16
	xchg	[eax+ebp+Alt_Reg_Off], di	; Set V86 segment

	add	edx, 2				; Bump EDX to next Xlat code
	VxDcall V86MMGR_Xlat_API		; Recurse!

	mov	[eax+ebp+Alt_Reg_Off], di	; Restore original V86 segment

	pop	eax
	pop	DWORD PTR [eax] 		; Restore original offset
	clc					; DON'T COPY DATA OUT!
	VxDcall V86MMGR_Free_Buffer		; Release the memory

	pop	edi
	pop	esi
	pop	ecx
	pop	eax
	pop	fs
	ret

EndProc V86MMGR_Xlat_ASCIIZ


;******************************************************************************
;
;   V86MMGR_Xlat_Return_Ptr
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;	EDX, Flags
;
;==============================================================================

BeginProc V86MMGR_Xlat_Return_Ptr

	push	eax
	push	esi

	movzx	eax, WORD PTR [edx]		; Suck out Seg:Off info
	movzx	esi, ah
	push	DWORD PTR [ebp+esi+Alt_Reg_Off] ; Save current V86 segment

	add	edx, 2				; Bump EDX to next Xlat code
	VxDcall V86MMGR_Xlat_API		; Recurse!

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	pop	edx				; DX = Original V86 segment
	xchg	dx, WORD PTR [ebp+esi+Alt_Reg_Off]
	movzx	edx, dx 			; EDX = New V86 segment register
	shl	edx, 4				; EDX = Lin addr to map
	pop	esi				; Restore ESI

	testmem [ebx.CB_VM_Status], VMStat_VxD_Exec
	jnz	SHORT V86MMGR_XRP_From_VxD

	testmem [ebx.CB_VM_Status], VMStat_PM_Use32
	jnz	SHORT V86MMGR_XRP_Use_32

;
;   16-bit program.  Must create/find an appropriate selector.
;
	push	eax
	call	V86MMGR_Get_Selector
	pop	edx
	movzx	edx, dh
	mov	WORD PTR [ebp+edx], ax
	jmp	SHORT V86MMGR_XRP_Exit


V86MMGR_XRP_Use_32:
	push	eax
	movzx	eax, al
	movzx	eax, WORD PTR [ebp+eax]
	add	edx, eax
	mov	DWORD PTR [ebp+eax], edx
	VxDcall V86MMGR_Get_VM_Flat_Sel
	pop	edx
	movzx	edx, ah
	mov	WORD PTR [ebp+edx], ax
	jmp	SHORT V86MMGR_XRP_Exit

V86MMGR_XRP_From_VxD:
	movzx	eax, al
	movzx	eax, WORD PTR [ebp+eax]
	add	edx, eax
	mov	DWORD PTR [ebp+eax], edx

V86MMGR_XRP_Exit:
	pop	eax
	ret

EndProc V86MMGR_Xlat_Return_Ptr


;******************************************************************************
;
;   V86MMGR_Xlat_Return_Seg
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

BeginProc V86MMGR_Xlat_Return_Seg

	testmem [ebx.CB_VM_Status], VMStat_VxD_Exec
	jnz	SHORT V86MMGR_XRS_Cant_Work

	push	eax

	movzx	eax, BYTE PTR [edx]		; Suck out Seg:Off info
	push	eax
	cmp	eax, Client_EIP
	jb	SHORT V86MMGR_XRS_Get_Seg
	add	eax, Alt_Reg_Off
V86MMGR_XRS_Get_Seg:
	push	DWORD PTR [ebp+eax]		; Save V86 seg on stack

	inc	edx				; Bump EDX to next Xlat code
	VxDcall V86MMGR_Xlat_API		; Recurse!

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	pop	edx
	xchg	dx, WORD PTR [ebp+eax]		; EDX = V86 val / Restore old
	movzx	edx, dx
	shl	edx, 4
	call	V86MMGR_Get_Selector
	pop	edx				; Get real seg/reg offset
	mov	WORD PTR [ebp+edx], ax

	pop	eax
	ret

V86MMGR_XRS_Cant_Work:
	Debug_Out "ERROR:  VxD_Exec_Int can not return a segment from V86 Mode!"
	ret

EndProc V86MMGR_Xlat_Return_Seg



;******************************************************************************
;
;   V86MMGR_Get_Selector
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

BeginProc V86MMGR_Get_Selector

	push	ecx
	push	edx

	mov	eax, edx
	mov	ecx, 0FFFFh
	VMMcall Map_Lin_To_VM_Addr
	movzx	eax, cx

	pop	edx
	pop	ecx
	ret

EndProc V86MMGR_Get_Selector

BeginDoc
;******************************************************************************
;
;   V86MMGR_Get_Xlat_Buff_State
;
;   DESCRIPTION:
;	This service  returns  information  about  the	current
;	mapping buffer status.
;
;	WARNING:   Always call this service to find the segment
;	of the	translation buffer.   Since the buffer can move
;	at any time you should never make any assumptions about
;	the size or location of the buffer.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	EAX = V86 segment of translation buffer (high word 0)
;	ECX = Number of bytes of buffer not in use
;	EDX = Total size of buffer in bytes (max size 10000h)
;
;   USES:
;	EAX, ECX, EDX, Flags
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Get_Xlat_Buff_State, Service

	Assert_VM_Handle ebx

	mov	eax, [V86_CB_Offset]
	add	eax, ebx
	mov	ecx, [eax.V86_CB_Xlat_Buff_Ptr]
	mov	edx, [eax.V86_CB_Xlat_Buff_Size]
	movzx	eax, [eax.V86_CB_Xlat_V86_Seg]

	ret

EndProc V86MMGR_Get_Xlat_Buff_State


BeginDoc
;******************************************************************************
;
;   V86MMGR_Set_Xlat_Buff_State
;
;   DESCRIPTION:
;	This service  is used to switch to an alternate mapping
;	buffer.   This feature	is provided  for protected mode
;	T&SR programs  which may  need to  switch to  a private
;	translation buffer  before executing protected mode DOS
;	calls since the default buffer may be full.
;
;	You should  get the  current translation  buffer state,
;	set the  new state,  perform any DOS call, and then set
;	the state back to the original values.
;
;  ENTRY:
;	EBX = VM handle (any VM handle valid)
;	EAX = V86 segment of translation buffer (high word 0)
;	ECX = Number of bytes of buffer not in use
;	EDX = Total size of buffer in bytes (max size 10000h)
;
;  EXIT:
;	None
;
;  USES:
;	Flags
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Set_Xlat_Buff_State, Service

	Assert_VM_Handle ebx

	push	edi
	mov	edi, [V86_CB_Offset]
	add	edi, ebx

	mov	[edi.V86_CB_Xlat_Buff_Ptr], ecx
	mov	[edi.V86_CB_Xlat_Buff_Size], edx
	mov	[edi.V86_CB_Xlat_V86_Seg], ax

	push	eax
	movzx	eax, ax
	shl	eax, 4
	add	eax, [ebx.CB_High_Linear]
	mov	[edi.V86_CB_Xlat_Buff_Lin], eax
	pop	eax

	pop	edi

	ret

EndProc V86MMGR_Set_Xlat_Buff_State


BeginDoc
;******************************************************************************
;
;   V86MMGR_Get_VM_Flat_Sel
;
;   DESCRIPTION:
;	 This service returns a selector that points to the base
;	 of the  specified VM's  V86 address  space.    This  is
;	 useful for  32-bit applications since this selector can
;	 be used to point to any address in the VM's V86 address
;	 space.   The selector	is writeable  and has a limit of
;	 11000h bytes  so that	the high  memory  area	is  also
;	 addressable.
;
;	 The selector  returned is  in the  specified VM's  LDT.
;	 Therefore, the  selector is  only valid to use when the
;	 VM is running (is the current VM).
;
;   ENTRY:
;	 EBX = VM handle (any VM handle is valid)
;
;   EXIT:
;	 EAX =	Selector with  base at	high linear  addr of V86
;	 memory (high word 0)
;
;   USES:
;	 EAX, Flags
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Get_VM_Flat_Sel, Service

	Assert_VM_Handle ebx

	mov	eax, [V86_CB_Offset]
	movzx	eax, [ebx.eax.V86_CB_Flat_Map_Sel]
	test	eax, eax
	jz	SHORT V86MMGR_GVFS_Create
	ret

V86MMGR_GVFS_Create:
	push	ecx
	push	edx
	VMMcall _BuildDescriptorDWORDs, <[ebx.CB_High_Linear], 0FFFFFh, RW_Data_Type, D_GRAN_BYTE, 0>
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, 1, 0>
	mov	edx, [V86_CB_Offset]
	mov	[ebx.edx.V86_CB_Flat_Map_Sel], ax
	pop	edx
	pop	ecx
	ret

EndProc V86MMGR_Get_VM_Flat_Sel



VxD_CODE_ENDS

	END
