PAGE 58,132
;******************************************************************************
TITLE PARITY.ASM - Parity detection
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	PARITY.ASM - Parity detection
;
;   Version:	1.00
;
;   Date:	19-Dec-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   19-Dec-1988 RAL From MoveB.Asm
;
;==============================================================================

	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE shell.Inc


;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device PARITY, 1, 0, Parity_Control, Parity_Device_ID, Parity_Init_Order


;******************************************************************************
;			   PPI port bit definitions
;******************************************************************************

PPI			equ	61h
PPO			equ	61h
PPO_MASK_IOCHECK	equ	04h	; disable system brd MEM parity check
PPO_MASK_PCHECK 	equ	08h	; disable IO "channel" parity check

PPI_IOCHECK		equ	40h	; IO "channel" parity bit
PPI_PCHECK		equ	80h	; system brd MEM parity bit

RTC_CMD 		equ	70h	; Real Time Clock cmd port
RTC_DATA                equ     71h     ; Real Time Clock data port
DISABLE_NMI		equ	80h	; mask bit for NMI
ENABLE_NMI		equ	00h	; this command to RTC_CMD enables NMI

MCA_ARB_CTRL		equ	90h	; MCA "central arbitration control" port
MCA_ARB_BUSTO		equ	20h	; MCA "bus timeout" status (read)
MCA_ARB_NMIMSK		equ	40h	; MCA "Arbtrtn Mask by NMI" status (read)
MCA_ARB_ARBMSK		equ	40h	; MCA "Arbtrtn Mask bit (write)

MCA_SYSCA		equ	92h	; MCA "System Control Port A"
MCA_WATCHDOG		equ	10h	; MCA watchdog status

VxD_LOCKED_DATA_SEG

EXTRN Parity_Error_Text:BYTE
EXTRN Parity_Caption:BYTE
EXTRN PS2Bus_Error_Text:BYTE

Next_Handler		dd	?
MachType		dd	?

VxD_LOCKED_DATA_ENDS

;******************************************************************************
;		   I N I T I A L I Z A T I O N	 C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   Parity_Init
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

BeginProc Parity_Init

    ;
    ; Get machine info is a sync service, we can't call it at interrupt time.
    ;
	VMMcall Get_Machine_Info

	mov	[MachType],ebx

	VMMcall Get_NMI_Handler_Addr
	mov	[Next_Handler], esi

	mov	esi, OFFSET32 Parity_NMI
	VMMcall Set_NMI_Handler_Addr

	clc
	ret

EndProc Parity_Init

VxD_ICODE_ENDS

;------------------------------------------------------------------------------

VxD_CODE_SEG

;******************************************************************************
;
;   Parity_Control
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

BeginProc Parity_Control

	Control_Dispatch Sys_Critical_Init, Parity_Init
	clc
	ret

EndProc Parity_Control

VxD_CODE_ENDS


VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   Parity_NMI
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

BeginProc Parity_NMI

;
;   Actual parity test code
;
	push	eax
	in	al, PPI
	test	al, PPI_PCHECK			; Parity NMI?
	jz	SHORT Parity_ChkMCA		; No.
	IO_Delay
	or	al, PPO_MASK_PCHECK
	out	PPO, al 			; Disable Parity
	IO_Delay
	and	al, NOT PPO_MASK_PCHECK
	out	PPO, al 			; Enable parity
	IO_Delay				; Parity now reset


	in	al,PPI				; Get parity error flags again
	test	al, PPI_PCHECK			; Q: Any parity errors still?
	jnz	SHORT Parity_Error		;    Y: Parity Error!!!
						;    N: Ignore it

Parity_ChkMCA:
	test	[MachType],GMIF_MCA
	jz	short Parity_Exit
    ;
    ; On PS/2s a "bus timeout" error or watchdog also causes an NMI
    ;	If this is a watchdog NMI, we will just ignore it.
    ;
    ;	Also NMIs, from most causes, disable Arbitration which we
    ;	also need to reset.
    ;
	IO_Delay
	in	al, MCA_ARB_CTRL
	test	al, MCA_ARB_BUSTO
	jz	short Parity_ExitMCA
	Debug_Out "PS2 BUS TIMEOUT ERROR!"
	mov	ecx, offset32 PS2Bus_Error_Text
	jmp	short Parity_Error2

Parity_ExitMCA:
	test	al, MCA_ARB_NMIMSK
	jz	short Parity_Exit
	and	al, NOT(MCA_ARB_ARBMSK) 	; Turn Bus arbitration back on
	out	MCA_ARB_CTRL, al
	IO_Delay
Parity_Exit:
    ;
    ; AT-compatibles have a latch that must be reset to allow any further
    ; NMIs.  We reset it to make life simpler for other NMI handlers, and
    ; since the CPU won't let any more NMIs through until the next IRET
    ; anyway, this feature should be transparent to them.  By the time any
    ; NMI *event* handlers are called however, an IRET for an INT 20h or
    ; VxD_Int might well have been executed, *before* the IRET for the actual
    ; NMI was performed.  So, VxDs should be aware that their NMI interrupt
    ; handler could be called several times before their event handler is
    ; ever called, and that there is a potential for these nested NMIs
    ; to cause a stack overrun.
    ;
        mov     al,DISABLE_NMI
        out     RTC_CMD,al
        IO_Delay
        in      al, RTC_DATA                    ; IBM PS/2 doc claims we must
        IO_Delay                                ;  access 71h after 70h
	in	al, PPI
        IO_Delay
        or      al, PPO_MASK_IOCHECK or PPO_MASK_PCHECK
        out     PPO, al                         ; Disable I/O check
	IO_Delay
        and     al, NOT (PPO_MASK_IOCHECK or PPO_MASK_PCHECK)
        out     PPO, al                         ; Enable I/O check
        IO_Delay                                ; I/O check now reset
        mov     al,ENABLE_NMI+0Dh               ; IBM PS/2 doc claims CMOS addr
        out     RTC_CMD,al                      ;  should be left at 0Dh
        IO_Delay                                ; IBM PS/2 doc claims we must
        in      al, RTC_DATA                    ;  access 71h after 70h
        pop     eax
	jmp	DWORD PTR [Next_Handler]

Parity_Error:
	Debug_Out "PARITY ERROR!"
    ;
    ; WE MUST NOT FATAL ERROR HERE!!!!!! Parity error requires an IMMEDIATE
    ; shutdown with as short a code path as possible. Fatal_Error will
    ; run through the exit code and touch the hard disk for instance.
    ;
    ; We will do a hanging message mode.
    ;
	mov	ecx,offset32 Parity_Error_Text
Parity_Error2:
    ;
    ; If this is an MCA, get bus arbitration turned back on even in error case!
    ;
	test	[MachType],GMIF_MCA
	jz	short NoArbReset2
	in	al, MCA_ARB_CTRL
	and	al, NOT(MCA_ARB_ARBMSK)
	IO_Delay
	out	MCA_ARB_CTRL, al
NoArbReset2:

	VMMCall Get_Cur_VM_Handle

	mov	eax,MB_OK+MB_ICONHAND+MB_SYSTEMMODAL+MB_ASAP+MB_NOWINDOW+MB_HANGSYS
	mov	edi,offset32 Parity_Caption

	VxDCall SHELL_SYSMODAL_Message		; This should not return

	cli
hangit:
	jmp	short hangit

EndProc Parity_NMI

VxD_LOCKED_CODE_ENDS


	END
