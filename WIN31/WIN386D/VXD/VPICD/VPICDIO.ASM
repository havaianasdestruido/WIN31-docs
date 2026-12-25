PAGE 58,132
;******************************************************************************
TITLE VPICDIO.ASM - I/O Emulation for PIC Ports
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	VPICDIO.ASM - I/O Emulation for PIC Ports
;
;   Version:	3.00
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
;   10-Aug-1989 RAL Broken apart from VPICD.ASM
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

EXTRN VPICD_Set_Virt_Mask:NEAR
EXTRN VPICD_Adjust_Pri_Boost:NEAR

VxD_LOCKED_CODE_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_DATA_SEG

EXTRN VPICD_Hardware_IRR:WORD
EXTRN VPICD_IRQ_Convert:DWORD
EXTRN VPICD_CB_Offset:DWORD

VxD_LOCKED_DATA_ENDS



VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   VPICD_Trap_Port_0
;   Entry points are VPICD_Trap_SP0 and VPICD_Trap_MP0
;
;   DESCRIPTION:
;	Virtualize PIC I/O port 0
;
;	Note that the entry points are distributed to maximize execution
;	speed for the most common operations (output to port 20h).
;
;   ENTRY:
;	AL = Byte to be output to PIC (if output)
;	EBX = VM handle
;	EDX = Port address
;	ECX = 0 for byte input, 4 for byte output, others emulated
;
;   EXIT:
;
;   USES:
;	Everything
;
;==============================================================================

;
;   It's pretty strange for a VM to do non-byte I/O to a PIC port so this
;   can be as slow as necessary.
;
BeginProc VPICD_Simulate_IO_0

	VxDjmp	Simulate_IO

EndProc VPICD_Simulate_IO_0


IFNDEF PCXT

BeginProc VPICD_Trap_SP0, High_Freq

	mov	edi, [VPICD_CB_Offset]
	lea	edi, [ebx+edi+1]

	cmp	ecx, Byte_Output
	je	DEBFAR VPICD_Out_0
	ja	SHORT VPICD_Simulate_IO_0

	Assumes_Fall_Through VPICD_In_0

EndProc VPICD_Trap_SP0

ENDIF

;==============================================================================
;
;				 Port 0 Read
;
;------------------------------------------------------------------------------

BeginProc VPICD_In_0

	Assert_Ints_Enabled
	cli

	test	BYTE PTR [edi.VM_PIC_Flags], VPF_Read_ISR ; Q: Read ISR ?
	jz	SHORT VPICD_I0_Read_IRR 	    ;	    N: Read IRR
						    ;	    Y: Return ISR
	mov	al, BYTE PTR [edi.VM_PIC_ISR]	    ; AL = ISR (master or slave)

	sti
	ret


;
;   Read virtual Interrupt Request Register.
;   NOTE:  It would normally be necessary to set the IRR bit for IRQ 2 if
;	   any interrupt was requested on the slave except that we allow
;	   VMs to read the actual hardware IRR for IRQ 2.  Therefor, this
;	   code does not need to do anything special for the slave cascade
;	   IRQ.
;
VPICD_I0_Read_IRR:				    ; Return IRR
	mov	al, OCW3_Rd_IRR 		    ; Read IRR command
	out	dx, al				    ; Send command to PIC
	IO_Delay				    ; Wait for slow hardware
	in	al, dx				    ; AL = REAL IRR
	mov	bl, BYTE PTR [edi.VM_PIC_IRR]	    ; BL = Virt requests for VM
IFDEF PCXT
	mov	cl, BYTE PTR [VPICD_Hardware_IRR]   ; These bits from real IRR
ELSE
.ERRNZ (MP0 SHR 7)
.ERRNZ (SP0 SHR 7) - 1
	mov	ecx, edx			    ; ECX = Port
	shr	ecx, 7				    ; ECX = 0-Master, 1-Slave
	mov	cl,BYTE PTR [VPICD_Hardware_IRR][ecx];These bits from real IRR
ENDIF
	and	al, cl				    ; Reset all virt req bits
	not	cl				    ; 1 = Use virt request bit
	and	bl, cl				    ; Turn off non-virtual bits
	or	al, bl				    ; Get virt req from BL

	sti
	ret

EndProc VPICD_In_0



;------------------------------------------------------------------------------

BeginProc VPICD_Trap_MP0, High_Freq

	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]

	cmp	ecx, Byte_Output
	jb	SHORT VPICD_In_0
	ja	DEBFAR VPICD_Simulate_IO_0

	Assumes_Fall_Through VPICD_Out_0

EndProc VPICD_Trap_MP0


;==============================================================================
;
;				 Port 0 Write
;
;------------------------------------------------------------------------------

BeginProc VPICD_Out_0

	Assert_Ints_Enabled
	cli

	cmp	al, 20h 			; Q: Is this a non-specific EOI?
	jne	SHORT VPICD_O0_Test_Cmd 	;    N: Test for other stuff

;
;   Non-specific EOI.  This is the most common command to the PIC.
;
VPICD_O0_Non_Spec_EOI:
	movzx	eax, BYTE PTR [edi.VM_PIC_ISR]	; EAX = Virt In Serv Reg
	bsf	eax, eax			; EAX = Highest pri in serv
	jz	SHORT VPICD_O0_Exit		; If none in serv then exit

Assumes_Fall_Through VPICD_O0_SPEC_EOI

;
;   Specific EOI.  At this point EAX = Number of IRQ to EOI based at 0 from
;   the current PIC (in other words, IRQ 8 would be 0 here).  EDX = Port #
;
VPICD_O0_Spec_EOI:
	mov	eax, VPICD_IRQ_Convert[eax*4]	; EAX = IRQ handle
IFNDEF PCXT
	cmp	edx, MP0			; Q: EOI to master PIC?
	je	SHORT VPICD_O0_Reset_ISR	;    Y: OK -- Reset the ISR
	add	eax, (SIZE VIRQ_Struc * PIC_IRQ_Slave_Begin)
	dec	edi
VPICD_O0_Reset_ISR:
ENDIF
	mov	cx, [eax.IRQ_Reg_Mask]		; CX = Bits to clear
	not	ecx				; CX = Bits to keep
	and	[edi.VM_PIC_ISR], cx		; Reset appropriate bit

	push	edi				; Save this for later

	mov	eax, [eax.IRQ_Device_List]
VPICD_O0_Call_Loop:
	mov	ecx, [eax.SIRQ_EOI_Proc]
	jecxz	SHORT VPICD_O0_Next_Device
	push	eax
	push	ebx
	call	ecx
	cli
	pop	ebx
	pop	eax
VPICD_O0_Next_Device:
	mov	eax, [eax.SIRQ_Next_Device]
	test	eax, eax
	jnz	SHORT VPICD_O0_Call_Loop

;
;   Now adjust the VM's priority if necessary -- This may also simulate
;   another interrupt.
;
	pop	edi				; EDI -> Per VM PIC data
	Assert_VM_Handle ebx			; Paranoia...
	mov	edx, ebx			; Needed by Adjust_Pri_Boost
	CallRet VPICD_Adjust_Pri_Boost		; Adjust priority boost & try to
						; simulate ints (enables ints!)


;------------------------------------------------------------------------------
;
;   Every command that is NOT a non-specific EOI with int level 0 comes here.
;
;------------------------------------------------------------------------------

VPICD_O0_Test_Cmd:
	test	al, ICW1_Mask			; Q: Init Ctl Word 1?
	jnz	SHORT VPICD_O0_Init		;    Y: Init this sequence
	test	al, OCW3_Mask			;    N: Q: OCW3?
	jz	SHORT VPICD_O0_OCW2		;	   N: must be OCW2
						;	   Y: emulate OCW3 write
;
; Emulate OCW3 write
;
	test	al, OCW3_RR			; Q: Readreg command?
	jz	SHORT VPICD_O0_Spec_Chk 	;    N: Check other bits
						;    Y: Chk ISR/IRR
	and	BYTE PTR [edi.VM_PIC_Flags], NOT VPF_Read_ISR ; Assume IRR
	test	al, OCW3_RIS			; Q: Read ISR ?
	jz	SHORT VPICD_O0_Spec_Chk 	;    N: OK
	or	BYTE PTR [edi.VM_PIC_Flags], VPF_Read_ISR   ;	 Y: Set bit
VPICD_O0_Spec_Chk:
	test	al, OCW3_ESMM			; Q: Potential SMM enable ?
	jz	SHORT VPICD_O0_Chk_P		;    N: Check poll cmd bit
	test	al, OCW3_SMM			;    Y: Q: SMM enable ?
	jnz	VPICD_Not_Supported		;	   Y: Not supported
VPICD_O0_Chk_P: 				;	   N: Check poll bit
	test	al, OCW3_P			; Q: Poll mode requested ?
	jnz	VPICD_Not_Supported		;    Y: Not supported
						;    N: OK, exit
VPICD_O0_Exit:
	sti
	ret


;
; Verify this ICW1 supported
;
VPICD_O0_Init:
	and	al, ICW1_Test_Mask
	cmp	al, ICW1_Test			; Q: OK ?
	jne	VPICD_Not_Supported		;    N: this mode not supported
						;    Y: begin init sequence
	mov	BYTE PTR [edi.VM_PIC_State], VPICD_St_Init2  ; init state on
	sti
	ret					; That's all folks


;
; EOI simulation code -- VM has output an OCW2.  VPICD only supports
; specific and non-specific EOI OCW2 I/O.  Attempts to change the mode
; will be ignored.  Note that the test for a non-specific EOI by the
; command OUT 20h, 20h has already been tested for at the beginning of
; this procedure.  However, it is allowable (but strange) to issue a
; non-specific EOI with the interrupt level bits (low 3 bits) non-zero.
; At this point we know that bits 3 and 4 of AL are zero.
;
VPICD_O0_OCW2:
	movzx	ecx, al 			; ECX = Command (high 0)
	and	eax, 00000111b			; AL = Interrupt level
	sub	ecx, eax			; Chop off int level bits
	cmp	ecx, 01100000b			; Q: Specific EOI command?
	je	VPICD_O0_Spec_EOI		;    Y: Do the specific EOI
	cmp	ecx, 00100000b			;    N: Q: Non-spec EOI?
	je	VPICD_O0_Non_Spec_EOI		;	   Y: Strange int level!
						;	   N: Ignore the command
IFDEF DEBUG
	add	ecx, eax
	Debug_Out "VPICD WARNING:  Command #CL to port #DL will be ingored!"
ENDIF
	sti
	ret

EndProc VPICD_Out_0


;******************************************************************************
;
;   VPICD_Trap_Port_1
;
;   DESCRIPTION:
;	Virtualize PIC I/O port 1
;	    ~~~
;		pic1_Out - write to PIC port 1 (initializing PIC or set IMR.)
;		If PICS_STATE AND ICW_NEED_MASK is non-zero, we are in the
;		process of initializing the PIC and save the current ICWn and
;		set up for next ICWn.  Otherwise, we are setting the IMR via
;		OCW1.
;
;   ENTRY:
;	AL = Byte to be output to PIC (if output)
;	EBX = VM handle
;	EDX = Port address
;	ECX = 0 for byte input, 4 for byte output, others emulated
;
;   EXIT:
;	To VM
;	If input then client's AL on Client stack will be changed
;
;   USES:
;	Everything
;
;------------------------------------------------------------------------------


BeginProc VPICD_Simulate_IO_1

	VxDjmp	Simulate_IO

EndProc VPICD_Simulate_IO_1


IFNDEF PCXT

BeginProc VPICD_Trap_SP1, High_Freq

	mov	edi, [VPICD_CB_Offset]
	lea	edi, [ebx+edi+1]

	cmp	ecx, Byte_Output
	je	SHORT VPICD_Out_1
	ja	SHORT VPICD_Simulate_IO_1
	Assumes_Fall_Through VPICD_In_1

EndProc VPICD_Trap_SP1

ENDIF

;------------------------------------------------------------------------------


;==============================================================================
;
;				 Port 1 Read
;
;------------------------------------------------------------------------------

BeginProc VPICD_In_1

	mov	al, BYTE PTR [edi.VM_PIC_IMR]
	ret

EndProc VPICD_In_1


;------------------------------------------------------------------------------

BeginProc VPICD_Trap_MP1, High_Freq

	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]

	cmp	ecx, Byte_Output
	jb	SHORT VPICD_In_1
	ja	SHORT VPICD_Simulate_IO_1
	Assumes_Fall_Through VPICD_Out_1

EndProc VPICD_Trap_MP1


;==============================================================================
;
;				 Port 1 Write
;
;------------------------------------------------------------------------------

BeginProc VPICD_Out_1

	Assert_Ints_Enabled
	cli

	movzx	ecx, BYTE PTR [edi.VM_PIC_State] ; Get current state
IFDEF DEBUG
	cmp	ecx, VPICD_St_Max		; Q: Valid state?
	jbe	SHORT VPICD_O1_State_OK 	;    Y: Good!
	Debug_Out "ERROR:  Invalid VPICD internal state #ECX"
	Fatal_Error
VPICD_O1_State_OK:
ENDIF
	jmp	VPICD_O1_Jump[ecx]		;    Y: Jump to handle trap

VxD_LOCKED_DATA_SEG
VPICD_O1_Jump	LABEL  DWORD
	dd	OFFSET32 VPICD_O1_IMR		; IDLE => write to IMR
	dd	OFFSET32 VPICD_O1_ICW2		; Init2 => write to ICW2
	dd	OFFSET32 VPICD_O1_ICW3		; Init3 => write to ICW3
	dd	OFFSET32 VPICD_O1_ICW4		; Init4 => write to ICW4
VxD_LOCKED_DATA_ENDS

;
; Write to IMR
;
VPICD_O1_IMR:
IFNDEF PCXT
	cmp	edx, MP1			; Q: Master PIC output?
	jne	SHORT VPICD_O1_IMR_Slave	;    N: Output to slave
	mov	ah, BYTE PTR [edi.VM_PIC_IMR+1]
	jmp	SHORT VPICD_O1_IMR_Change
VPICD_O1_IMR_Slave:
	mov	ah, al				; AH = New slave mask
	mov	al, BYTE PTR [edi.VM_PIC_IMR-1] ; AL = Original master mask
VPICD_O1_IMR_Change:
ENDIF
	xor	esi, esi			; Tell VxD about mask change
	call	VPICD_Set_Virt_Mask		; Change it (trashes all regs)
	sti
	ret

;
; Write to ICW2
;
VPICD_O1_ICW2:
	and	al, ICW2_T_Mask 		    ; Mask off unused bits
	mov	BYTE PTR [edi.VM_PIC_Base_Int], al  ; Save base interrupt #
	mov	cl, VPICD_St_Init3		    ; Next output to ICW3
	jmp	SHORT VPICD_O1_Init_Done	    ; That's it

;
; Write to ICW3
;
VPICD_O1_ICW3:
	mov	cl, VPICD_St_Init4		; This is the next state
IFNDEF PCXT
	cmp	edx, MP1			; Q: Master PIC ?
	jne	SHORT VPICD_O1_I3_ChkS		;    N: Must be slave PIC
ENDIF
	cmp	al, ICW3_Test_Master		;    Y: Q: Proper value for master?
	jne	SHORT VPICD_Not_Supported	;	   N: error
	jmp	SHORT VPICD_O1_Init_Done	;	   Y: Ignore it!
IFNDEF PCXT
VPICD_O1_I3_ChkS:
	cmp	al, ICW3_Test_Slave		; Q: Is this proper value for slave?
	jne	SHORT VPICD_Not_Supported	;    N: Error
	jmp	SHORT VPICD_O1_Init_Done	;    Y: Ignore it!
ENDIF

;
; Write to ICW4
;
VPICD_O1_ICW4:
	and	al, ICW4_Test_Mask		; Mask off uninteresting bits
	cmp	al, ICW4_Test			; Q: OK ?
	jne	SHORT VPICD_Not_Supported	;    N: error
						;    Y: Ignore it!
	mov	cl, VPICD_St_Idle		; Go idle now

VPICD_O1_Init_Done:
	mov	BYTE PTR [edi.VM_PIC_State], cl
	sti
	ret

EndProc VPICD_Out_1


;******************************************************************************
;
;   VPICD_Not_Supported -- Attempt to set PIC to unsupported mode.
;
;   This code assumes that it will be jumped to with be a return address
;   on the stack.  It enables interrupts and returns.
;
;------------------------------------------------------------------------------

BeginProc VPICD_Not_Supported

	Trace_Out "VPICD WARNING:  Output #AL to port #DL will be ingored!"
	sti
	ret

EndProc VPICD_Not_Supported


VxD_LOCKED_CODE_ENDS

	END
