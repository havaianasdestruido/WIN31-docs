PAGE 58,132
;******************************************************************************
TITLE VTD.ASM - Windows/386 Virtual Timer Device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1987, 1988, 1989
;
;   Title:	VTD.ASM - Windows/386 Virtual Timer Device
;
;   Version:	3.00
;
;   Date:	22-Feb-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   22-Feb-1989 RAL Cleaned up old 1.xx code and added new services
;   16-Aug-1989 RAL Fixed bug in Set_Min_Int_Period
;   16-Aug-1989 RAL Fixed yet another bug in Set_Min_Int_Period
;   18-Sep-1989 RAL Don't request ints for VMs that are suspended
;   20-Nov-1989 RAL Fix for the DOS date roll over bug
;   05-Jan-1990 RAL Added TimerCriticalSecton system.ini switch
;   13-Jan-1990 RAL Give interrupts to current VM if focus has overflowed
;   05-Oct-1990 AC  Timer ints will be only be given to VMs having hooked timer
;   05-Oct-1990 AC  Added V86 mode INT 8/1CH hooks to prevent int 8 flooding
;   09-Oct-1990 AC  Added VTD API services for PM and V86 modes
;   07-Jan-1991 AC  Reset IRQ 0 latch on MCA machines at SYS_CRITICAL_INIT
;   22-Feb-1991 AC  'Trap_System_Clock_Port' set counter_value when a period
;		    of 10 is forced (Fix for Win 3.1 bug # 3091)
;   27-Feb-1991 AC  Added processing for 'IdleVMWakeUpTime' switch to force
;		    periodic timer INTs into VM that are ignored because they
;		    have not hooked the timer interrupt vectors.
;   04-Mar-1991 AC  Save/Restore EBX in VTD_CalledAtTaskSwitch.
;   04-Mar-1991 AC  Added equates for Major/Minor version numbers.
;   08-Mar-1991 AC  Bug fix in 'VTD_Int' Windows got INT 8 twice if it was the
;		    CurVM and DisplayOwner but not ExecutionFocus.
;
;==============================================================================

        .386p


;******************************************************************************
;				I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE VPICD.Inc
	INCLUDE DOSMGR.Inc
	.LIST

	Create_VTD_Service_Table EQU TRUE

	INCLUDE VTD.Inc
	INCLUDE SYSINFO.INC

; have equates for version number.

VTD_Major_Ver	    EQU     03h
VTD_Minor_Ver	    EQU     0Ah


VTD_Out MACRO	S
IFDEF	VTD_TRACE
	Trace_Out <S>
ELSE
	Queue_Out <S>
ENDIF
	ENDM

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device VTD, VTD_Major_Ver, VTD_Minor_Ver, VTD_Control, \
                       VTD_Device_ID, VTD_Init_Order, \
                       VTD_V86_And_PM_API_Handler, VTD_V86_And_PM_API_Handler
                  

;******************************************************************************
;			       E Q U A T E S
;******************************************************************************


;
;   Port equates
;
System_Clock_Port   EQU 40h			; Counter 0 port
Sys_Clock_Ctrl_Port EQU 43h			; Counter control port

;
;   Default counter state
;
Def_Cntr_Value	    EQU 0000h			; Counter = 64K (18.2 Hz)
Def_Cntr_Mode	    EQU 3			; Mode 3 (square wave)
Def_Ctrl_State	    EQU 3			; Read LSB/MSB
Def_Mode_Command    EQU 00110110b		; Set counter 0 to mode 3

;
;   Masks for testing validity of controller state
;
Counter_Mask	    EQU 11000000b		; Bits select counter
Read_Write_Mask     EQU 00110000b		; Bits select read/write op
Mode_Mask	    EQU 00001110b		; Bits select counter mode
Countdown_Mask	    EQU 00000001b		; Bits select BCD or binary

Read_Back_Cmd	    EQU 11000000b		; Read back command if both set
Read_Back_Count     EQU 00100000b		; Read back count if 0
Read_Back_Status    EQU 00010000b		; Read back status if 0
Read_Back_Cnt_0     EQU 00000010b		; Read back counter 0 if 1

;
;   Output latch states
;
Output_LSB	    EQU 0
Output_MSB	    EQU 1

;
;   Read latch states
;
No_Value_Latched    EQU 0
Latch_MSB	    EQU 1
Latch_LSB	    EQU 2
Latch_Status	    EQU 3

;
;   Counter frequency information
;
VTD_1Mil_Sec_Counter	    EQU    1193 	   ; 1.193 MHz counter
VTD_Fastest_Possible_Period EQU    1		   ; 1 ms interrupt minimum
VTD_Lowest_Possible_Period  EQU    54		   ; 54 ms interrupt maximum
VTD_Default_Tick_Period     EQU    VTD_Lowest_Possible_Period
VTD_Fastest_Possible_Count  EQU    (VTD_Fastest_Possible_Period * VTD_1Mil_Sec_Counter)
VTD_Slowest_Possible_Count  EQU    (VTD_Lowest_Possible_Period * VTD_1Mil_Sec_Counter)
;
;   Point at which we will begin to throw interrupts away if a VM's counter
;   exceeds this value.
;
VTD_Max_Counter_Val EQU 1FFFFh

VTD_Sync_Time_Threshold EQU	5	; Int 8 rate (in ms) at which to check
					;   synchronization with CMOS clock
VTD_Drift_Threshold	EQU	37	; Difference (in timer ticks) at which
					;   time will be updated--18*2+1--2 sec

;******************************************************************************
;	A P I   F U N C T I O N   C O D E   E Q U A T E S
;******************************************************************************

VTD_API_GET_VERSION		equ	000h	; get version
VTD_API_GET_TIME		equ	100h	; get time

; sub codes for VTD_API_GET_TIME

VTD_API_GET_TIME_IN_CLOCK_TICKS equ	0	; time in clock ticks
VTD_API_GET_TIME_IN_MS		equ	1	; time in milliseconds
VTD_API_GET_VM_EXEC_TIME	equ	2	; current VM's execution time

;******************************************************************************
;		       D A T A	 S T R U C T U R E S
;******************************************************************************

;
;   Per-VM control block data structure
;
VTD_CB_Struc STRUC
VTDCB_Count	    dd		0		; Initial count
VTD_Counter_Value   dw		?		; Counter value
VTD_Latch_Value     dw		?		; Latch value
VTD_Output_State    db		?		; State of counter write
VTD_Latch_State     db		?		; State of latched read
VTD_Disable_Count   dw		0		; # times VTD_Disable_Trap
VTD_Special_Period  dw		?		; Special int Period for VM
VTD_Suspend_Period  dw		?		; Spcl Int period when suspended
VTD_New_Period	    dw		?		; Pending new Int period
VTD_Flags	    db		0		; State flags
VTD_Flags2	    db		0		; More State Flags
VTD_Eat_Int_8_Cur   db		0		; # Int 8's being eaten by VM
VTD_Eat_Int_8_Last  db		0		; # Int 8's eaten last time
VTD_Latch_Status    db		0		; Latched status byte
VTD_CB_Struc ENDS

;
;   Flag equates for VTD_Flags
;

VTDF_In_Crit	       EQU 	00000001b
VTDF_In_Crit_Bit       EQU 	0
VTDF_PM_8_Hooked       EQU 	00000010b	; VM has hooked INT 8 in PMode
VTDF_PM_8_Hooked_Bit   EQU	1		
VTDF_PM_1C_Hooked      EQU 	00000100b	; VM has hooked INT 1C in PMode
VTDF_PM_1C_Hooked_Bit  EQU	2
VTDF_V86_8_Hooked      EQU	00001000b	; VM has hooked INT 8 in V86Mode
VTDF_V86_8_Hooked_Bit  EQU	3
VTDF_V86_1C_Hooked     EQU 	00010000b	; VM has hooked INT 1C in V86Mode
VTDF_V86_1C_Hooked_Bit EQU	4
VTDF_Eating_Int_8      EQU	00100000b	; VM is eating Int 8 interrupts
VTDF_Eating_Int_8_Bit  EQU	5
VTDF_Recalibrated      EQU	01000000b	; VM timer period recalibrated
VTDF_Recalibrated_Bit  EQU	6
VTDF_Had_Spcl_Period   EQU	10000000b	; VM ever had special Int Period

VTDF_TimerHooked       EQU	00011110b	; VM interested in timer ticks

;   Flag equates for VTD_Flags2

VTDF2_Disable_Trap     EQU	00000001b	; Disable Port trapping when
VTDF2_Disable_Trap_Bit EQU	0		;   current port I/O done
VTDF2_Reached_Hook     EQU	00000010b	; Int reached global Int 8 Hook
VTDF2_Reached_Hook_Bit EQU	1


;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VxD_IDATA_SEG

EXTRN Sync_Time_String:BYTE
EXTRN Timer_Int_Period_String:BYTE
EXTRN Timer_Crit_String:BYTE
EXTRN Trap_Timer_Ports_String:BYTE
EXTRN IdleVMWakeUpTime_String:BYTE

VTD_IRQ_Descriptor VPICD_IRQ_Descriptor <0,,OFFSET32 VTD_INT, \
	   OFFSET32 VTD_VIRT_INT,OFFSET32 VTD_EOI,,OFFSET32 VTD_IRET>

; define a node for AddInstanceItem service.

VTD_InstItemNode  InstDataStruc <>

VxD_IDATA_ENDS
;==============================================================================

VxD_LOCKED_DATA_SEG

VTD_CB_Offset		dd  ?			; Control block

VTD_IRQ_Handle		dd  ?			; Handle for talking to VPICD

VTD_Kbd_Owner		dd  ?
VTD_Display_Owner	dd  ?			; Display owner gets all ints
VTD_Sys_VM_Handle	dd  ?

VTD_Per_Tick_Mil_Sec	dd  0
VTD_Timer_Resolution	dd  VTD_Default_Tick_Period * VTD_1Mil_Sec_Counter

VTD_Lowest_Count	dd  0			; Lowest timer value seen

VTD_Last_Ms_Count	dd  0
VTD_Real_Time_Counter	dw  0
VTD_Partial_Tick_Counter dw 0

Lo_VTD_Num_Ticks      	dd  0			; Lo dword actual tick count
Hi_VTD_Num_Ticks	dd  0			; Hi dword of actual tick count


VTD_V86_Orig_Int_08		dd	?
VTD_V86_Orig_Int_1C		dd	?
VTD_V86_Hook_Lin_Addr		dd	?
VTD_V86_Hook_8_SegOff		dd	?
VTD_V86_Hook_1C_SegOff		dd	?
VTD_First_V86_Segment		dd	0
Addr_VTD_V86_CurVTDVM		dd	0
Addr_VTD_V86_Num182Ticks	dd	?
Addr_VTD_V86_ReachedHook	dd	?
VTD_R0_Num182Ticks		dd	0
VTD_Default_PM_8_Hook_CS      	dw	?
VTD_Default_PM_8_Hook_EIP     	dd	?
VTD_Default_PM_1C_Hook_CS     	dw	?
VTD_Default_PM_1C_Hook_EIP    	dd	?
VTD_Actual_Set_PM_Int		dd	?

IdleVMWakeUpMask	dd  ?
VTD_Last_Check_Time	dd  0
VTD_Tick_Count		dd  ?
VTD_Forced_Period	dd  0
VTD_Roll_Over		db  ?

VTD_Trap_Ports		db  0		; NZ if trapping timer ports in ALL VMs
VTD_Sync_Time		db  0FFh	; NZ if sync'ing time to CMOS clock
VTD_Recalibrating	db  0FFh	; 0FFh when not recalibrating
VTD_Recal_Tries 	db  ?		; Count of recalibration attemts

	PUBLIC	VTD_Recalibrated

VTD_Recalibrated	dd  0		; # times VTD_Recalibrate executed
VTD_Recal_Failed	dd  0		; # times recalibration failed

VTD_Miscl_Flags 	db  0		; miscellaneos flags

VTD_TIMER_INT_HAPPENED	equ 1h		; a timer interrupt has occured
VTD_MUST_PROGRAM_TIMER	equ 2h		; must program timer ports
VTD_MUST_PROGRAM_Bit	equ 1
VTD_SYNC_TIME_REQ	equ 4h		; need to sync time with CMOS
VTD_SYNC_TIME_REQ_Bit	equ 2
VTD_Date_Rollover	EQU 8h		; Date rollover has occured
VTD_Date_Rollover_Bit	EQU 3

VxD_LOCKED_DATA_ENDS


BIOS_Tick_Count_Addr	EQU 46Ch
BIOS_Roll_Over_Addr	EQU 470h

VxD_DATA_SEG

;
;   The following is a table of byte counters.	The first entry indicates
;   the number of times Begin_Min_Int_Period was called with EAX = 1, etc.
;

VTD_Int_Period_Table	  db  VTD_Lowest_Possible_Period dup (0)

VxD_DATA_ENDS

;******************************************************************************
;				C O D E
;******************************************************************************

VxD_ICODE_SEG
;******************************************************************************
; VTD_V86_TimerHook:							     ;
;									     ;
; This is a V86 mode timer hook which ensures that the global software does  ;
; not get a timer interrupt faster than the 18.2 ticke per second rate.      ;
;								             ;
; It also ensures that if we are trying to nest timer interrupts into the    ;
; global software, the nesting is done in the context of the VM with which   ;
; the nesting started.							     ;
;									     ;
; Since we are including a V86 mode code sequence in a 32 bit segment, we    ;
; will have to include the code bytes to avoid spurios data/address overrides;
;									     ;
; NOTE: the offsets to data items like Num182Ticks are hardcoded in the      ;
; following code.  This requires that the hook code be aligned on a	     ;
; paragraph boundry.							     ;
;									     ;
;----------------------------------------------------------------------------;
VTD_V86_TimerHook proc near

db 2Eh,0C6h,6,80h,0,0FFh ;mov	 byte ptr cs:[ReachedHook], 0FFh ;let VTD know we saw this int

; if no '18.2/sec timer interrupts have occured since we last chained a timer
; interrupt down, we should simply 'eat up' the interrupt.

db 50h			;push	ax
db 52h			;push	dx				;save

; get the number of pending 18.2 ticks/sec ticks in DX:AX

db 2Eh,0A1h,8ch,0h	;mov	ax,word ptr cs:[Num182Ticks]
db 2Eh,8Bh,16h,8eh,0h	;mov	dx,word ptr cs:[Num182Ticks+2]

; if DX:AX is 0, we should 'eat' the interrupt.

db 0Bh,0C2h		;or	ax,dx				;is it 0
db 74h,4Fh		;jz	VTDV86TH_EatIt			;no, eat the interrupt.

; if the crrent owner VM is the same as the current VM, we should jump to the
; global hook.

db 2Eh,0A1h,88h,0h	;mov	ax,word ptr cs:[OwnerVTDVM]
db 2Eh,8Bh,16h,8ah,0h	;mov	dx,word ptr cs:[OwnerVTDVM+2]
db 2Eh,3Bh,06h,84h,0h	;cmp	ax,word ptr cs:[CurVTDVM]
db 75h,07h		;jnz	VTDV86TH_OwnerCurDiff		;they are different
db 2Eh,3Bh,16h,86h,0h	;cmp	dx,word ptr cs:[CurVTDVM+2]
db 74h,41h		;jz	VTDV86TH_JmpToChain		;they are same, jump downstream

;VTDV86TH_OwnerCurDiff:

; if the current owner is != 0, we should eat the interrupt.

db 0Bh,0c2h		;or	ax,dx				;is the owner VM = 0 ?
db 75h,34h		;jnz	VTDV86TH_EatIt			;we have made a call, eat this interrupt

; we are going to chain down this interrupt.

db 2Eh,0a1h,84h,0h	;mov	ax,word ptr cs:[CurVTDVM]	;get the current VM value
db 2Eh,8bh,16h,86h,0h	;mov	dx,word ptr cs:[CurVTDVM+2]	;DX:AX has CurVM
db 2Eh,0a3h,88h,0h	;mov	word ptr cs:[OwnerVTDVM],ax
db 2Eh,89h,16h,8ah,0h	;mov	word ptr cs:[OwnerVTDVM+2],dx	;new owner

db 2Eh,83h,2eh,8ch,0h,1 ;sub	word ptr cs:[Num182Ticks],1
db 2Eh,83h,1eh,8eh,0h,0 ;sbb	word ptr cs:[Num182Ticks+2],0
db 9Ch			;pushf					;part of call-iret protocol
db 2Eh,0ffh,1eh,90h,0h	;call	cs:[ActualInt08]		;chain down stream
db 2Eh,0c7h,6,88h,0,0,0 ;mov	word ptr cs:[OwnerVTDVM],0	;reset the owner field
db 2Eh,0c7h,6,8ah,0,0,0 ;mov	word ptr cs:[OwnerVTDVM+2],0	;reset the owner field
db 0EBH,6		;jmp	short VTDV86TH_Exit		;exit w/o EOI

;VTDV86TH_EatIt:

db 0CDh,1Ch		;int	1ch				;do the software int though
db 0B0h,20h	        ;mov	al,20h				;EOI code
db 0E6h,20h		;out	20h,al				;PIC EOI-ed

;VTDV86TH_Exit:

db 5Ah			;pop	dx
db 58h			;pop	ax				;restore
db 0CFh			;iret					;out of our hook.

;VTDV86TH_JmpToChain:

db 5Ah			;pop	dx
db 58h			;pop	ax
db 2Eh,83h,2eh,8ch,0,1	;sub	word ptr cs:[Num182Ticks],1
db 2Eh,83h,1eh,8eh,0,0	;sbb	word ptr cs:[Num182Ticks+2],0
db 2Eh,0ffh,2eh,90h,0	;jmp	cs:[ActualInt08]		;jump 'downstream'

VTD_V86_TimerHook endp
;----------------------------------------------------------------------------;
; define data areas that are needed by the above hook.			     ;
;----------------------------------------------------------------------------;

ReachedHook	dd	0FFh		;Z if interrupt is expected *instanced*
CurVTDVM	dd	?		;ID of the current VM	    *instanced*

OwnerVTDVM	dd	?		;ID of the VM which current owns the int
Num182Ticks	dd	0		;number of pending 18.2 tic/sec ticks
ActualInt08	dd	?		;original INT 08 vector.
ActualInt1C	dd	?		;original INt 1C vector.

;----------------------------------------------------------------------------;
; VTD_V86_Int1CHook:							     ;
;									     ;
; This hooks the INT 1CH vector in V86 mode and if the CurVTDVM != OwnerVTDVM;
; it iret, else it chains it on.                                             ;
;----------------------------------------------------------------------------;
VTD_V86_Int1CHook proc near
			
db 50h			;push	ax
db 52h			;push	dx				;save

; check to see if the current VM is the owner of the timer interrupt.

db 2Eh,0A1H,88h,0	;mov	ax,word ptr cs:[OwnerVTDVM]
db 2Eh,8Bh,16h,8ah,0	;mov	dx,word ptr cs:[OwnerVTDVM+2]
db 2Eh,3Bh,6,84h,0	;cmp	ax,word ptr cs:[CurVTDVM]
db 75h,7		;jnz	VTDV86I1CH_OwnerCurDiff		;they are different
db 2Eh,3Bh,16H,86h,0	;cmp	dx,word ptr cs:[CurVTDVM+2]
db 74h,04		;jz	VTDV86I1CH_JmpToChain		;they are same, jump downstream

VTDV86I1CH_OwnerCurDiff:

; if the current owner is != 0, we should eat the interrupt.

db 0Bh,0C2h		;or	ax,dx				;is the owner VM = 0 ?
db 75h,7		;jnz	VTDV86I1CH_EatIt       		;we have made a call, eat this interrupt
	
; we are going to chain down this interrupt.

;VTDV86I1CH_JmpToChain:

db 5Ah			;pop	dx
db 58h			;pop	ax
db 2Eh,0FFh,2Eh,94h,0	;jmp	cs:[ActualInt1C]		;jump 'downstream'

;VTDV86I1CH_EatIt:

db 5Ah			;pop	dx
db 58h			;pop	ax				;restore
db 0Cfh			;iret					;out of our hook.

VTD_V86_Int1CHook endp

VTD_V86_TimerHookSize equ $ - VTD_V86_TimerHook
;******************************************************************************
;
;   NAME:
;	VTD_Sys_Critical_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM 1 handle
;
;   EXIT:
;       CF set if error
;
;   USES:
;	Every register
;
;******************************************************************************


BeginProc VTD_Sys_Critical_Init

;
;   Set display/kbd owner to system VM
;
	mov	[VTD_Kbd_Owner], ebx
	mov	[VTD_Display_Owner], ebx
	mov	[VTD_Sys_VM_Handle], ebx

;
;   Allocate portion of each VM's control block for VTD
;
	push	ebx
	VMMCall _Allocate_Device_CB_Area, <<SIZE VTD_CB_Struc>, 0>
	test	eax, eax
IFDEF DEBUG
	jnz	short VTDD10
	Debug_Out "VTD ERROR:  Could not alloc control block data area space"
VTDD10:
ENDIF
	jz	VTD_Init_Fatal
	mov	[VTD_CB_Offset], eax
	pop	ebx

;
;   Initialize VM 1's control block
;
	call	VTD_Create_VM			; Initialize VM1's control blk
						; (All regs trashed)

; 
; Read System.Ini to get a value for "IdleVMWakeUpTime". If a VM has not hooked
; the TimerInterrupts (8 or 1Ch) in either protected or V86 modes, we will
; normally not force a timer interrupt into the VM if that VM is not the 
; current VM. However, we will use the value of the above switch to periodically
; force an interrupt into the VM to wake it up. We will however not accept
; all values of IdleVMWakeUpTime. We will use values 1,2,4,8,16,32 or 64 etc
; This is so that we can decide whether it is time to wake up a VM with an 
; easy test of the BIOS tick count. Also, we will simply things	further by 
; assuming a tick rate of 16 per second. 


	xor	esi, esi			;read [386Enh] section
	mov	edi, OFFSET32 IdleVMWakeUpTime_String
	mov	eax, 8				;default value approx 8 sec
	VMMCall Get_Profile_Decimal_Int 	; Get System.Ini entry (if any)

; round it to the nearest power of 2.

	bsr	ebx,eax				;get most significant set bit
	jz	SHORT VTD_SCI_SetWakeUpMask  	;set up the mask
	xor	eax,eax				;ignore value
	bts	eax,ebx				;set the bit in eax

VTD_SCI_SetWakeUpMask:

; multiply by 16 to get the number of ticks in the chosen wakeup interval and
; subtract 1 to set a mask.  (approximate with 16 ticks/sec)

	shl	eax,4				;eax has num ticks
	dec	eax				;eax has the mask
	mov	[IdleVMWakeUpMask], eax

;   Check for Micro Channel architecture machine.  If we are running on one
;   then change the address of the hardware interrupt routine to perform
;   a special EOI.
;
	VMMcall Get_Machine_Info		; ECX -> System config table
	test	ebx, GMIF_MCA			; Q: Micro channel?
	jz	SHORT VTD_Test_Critical 	;    N: IRQ handle is OK

	mov	[VTD_IRQ_Descriptor.VID_Hw_Int_Proc], OFFSET32 VTD_Micro_Channel_Int

; we need to do special stuff for PS/2 EOI here. This is actually needed on
; Tandy Micro Channel PCs. We need to reset the IRQ 0 latch by seting the MSB
; of port 61h.

	in	al, PS2_SysCtrlPortB
	or	al, 80h
	IO_Delay
PS2_SysCtrlPortB    equ 61h	; IBM PS2 System Control Port B
	out	PS2_SysCtrlPortB, al


;
;   See if we need to enter a critical section on timer interrupts
;
VTD_Test_Critical:
	xor	esi, esi
	mov	edi, OFFSET32 Timer_Crit_String
	xor	eax, eax
	VMMCall Get_Profile_Decimal_Int 	; Get Win.Ini entry (if any)
	test	eax, eax			; Q: Critical timer ints?
	jz	SHORT VTD_Virt_IRQ		;    N: Virtualize it now

	mov	[VTD_IRQ_Descriptor.VID_Virt_Int_Proc], OFFSET32 VTD_Critical_Int
	mov	[VTD_IRQ_Descriptor.VID_IRET_Proc], OFFSET32 VTD_End_Crit_IRET
	mov	[VTD_IRQ_Descriptor.VID_IRET_Time_Out], eax

;
;   Set up return for simulated interrupts
;
VTD_Virt_IRQ:
	mov	edi, OFFSET32 VTD_IRQ_Descriptor
	VxDCall VPICD_Virtualize_IRQ
	jc	VTD_Init_Error			; Blow up if error
	mov	[VTD_IRQ_Handle], eax		; Save IRQ handle

	VxDcall VPICD_Physically_Unmask 	; Always unmasked!

;   Read SYSTEM.INI to see if VTD should synchronize time with CMOS clock

	mov	al, -1
	xor	esi, esi
	mov	edi, OFFSET32 Sync_Time_String
	VMMcall Get_Profile_Boolean
	mov	[VTD_Sync_Time], al

;   Read SYSTEM.INI to see if VTD should always trap system timer ports.

	mov	al, TRUE
	xor	esi, esi
	mov	edi, OFFSET32 Trap_Timer_Ports_String
	VMMcall Get_Profile_Boolean
	mov	[VTD_Trap_Ports], al
;
;   Globally Trap clock I/O ports
;
	mov	edx, Sys_Clock_Ctrl_Port
	mov	esi, OFFSET32 VTD_Trap_Sys_Clock_Ctrl_Port
	VMMCall Install_IO_Handler
	mov	edx, System_Clock_Port
	mov	esi, OFFSET32 VTD_Trap_System_Clock_Port
	VMMCall Install_IO_Handler
;
;   Get the default timer speed from win.ini
;
	xor	esi, esi
	mov	edi, OFFSET32 Timer_Int_Period_String
	mov	eax, VTD_Default_Tick_Period
	VMMCall Get_Profile_Decimal_Int 	; Get Win.Ini entry (if any)
	test	eax, eax
	jz	SHORT VTD_Init_Use_Def_Int_Period
	cmp	eax, VTD_Lowest_Possible_Period
	jb	SHORT VTD_Init_Set_Int_Period
VTD_Init_Use_Def_Int_Period:
	mov	eax, VTD_Default_Tick_Period
VTD_Init_Set_Int_Period:
	VxDcall VTD_Begin_Min_Int_Period

;
;   Hook real-time clock int 1A services to prevent VMs from re-entering
;
	mov	eax, 1Ah
	mov	esi, OFFSET32 VTD_Int_1A
	VMMcall Hook_V86_Int_Chain

;
;   Hook software int 1C to keep system VM time.
;
	mov	eax, 1Ch
	mov	esi, OFFSET32 VTD_Int_1C
	VMMcall Hook_V86_Int_Chain

;
;   Get the current tick count and roll over flag from the BIOS
;
	mov	eax, DWORD PTR ds:[BIOS_Tick_Count_Addr]
	mov	[VTD_Tick_Count], eax
	mov	al, BYTE PTR ds:[BIOS_Roll_Over_Addr]
	mov	[VTD_Roll_Over], al

;
;   Fix DOS bug with date by hooking the Windows idle call-back
;   This hook will do a DOS Get Date (AH=xx) every day.
;
	mov	esi, OFFSET32 VTD_Fix_DOS_Date
	VMMcall Call_When_Idle

;
;   Force the real time clock interrupt to be global
;
	mov	eax, 8
	xor	ebx, ebx
	VxDcall VPICD_Force_Default_Owner

;   Determine upper limit of where global Int 8 hooks could live

	VMMcall _GetFirstV86Page
	shl	eax, 8				; page # to V86 paragraph/seg
	mov	[VTD_First_V86_Segment], eax

;
;   Return with no error
;

        clc
        ret

VTD_Init_Error:
	Debug_Out "Unable to initialize timer IRQ"
VTD_Init_Fatal:
	VMMcall Fatal_Memory_Error

EndProc VTD_Sys_Critical_Init

;******************************************************************************
;
;   NAME:
;	VTD_Device_Init
;
;   DESCRIPTION:
;
;	This code hooks the timer interrupt (INT 08H) in V86 mode and installs
;	a V86 mode hook. It has to allocate V86 memory for the hook and copies
;	the service routine from the IDATA segment.
;
;	It also places the current VM handle in the CurVTDVM variable and 
;	instances the corresponding area in the V86 hook.
;
;   ENTRY:
;	EBX = VM 1 handle
;
;   EXIT:
;       CF set if error
;
;   USES:
;	Every register
;
;******************************************************************************

BeginProc VTD_Device_Init

; save the current VM handle in the block containing the hook code

	mov	CurVTDVM,ebx

; get the original INT 08 vector and save it in the hook's area.

	mov	eax, 8h				;Software interrupt #
	VMMcall Get_V86_Int_Vector		;vector in CX:DX
	shl	ecx, 16	    			
	mov	cx, dx				;ECX = vector seg:offset
	mov	[ActualInt08], ecx		;save it for chaining down
	mov	[VTD_V86_Orig_Int_08],ecx	;save it here too.

; get the original INT 1CH vector and save it in hook's area.

	mov	eax, 1Ch				;Software interrupt #
	VMMcall Get_V86_Int_Vector		;vector in CX:DX
	shl	ecx, 16	    			
	mov	cx, dx				;ECX = vector seg:offset
	mov	[ActualInt1C], ecx		;save it for chaining down
	mov	[VTD_V86_Orig_Int_1C],ecx	;save it here too.

; allocate V86 memory for the timer hooks -- the timer hook code has
; hardcoded offsets which require that it be aligned on a paragraph
; boundry.

	VMMcall _Allocate_Global_V86_Data_Area, <VTD_V86_TimerHookSize, GVDAParaAlign>
	test	eax, eax		    	;did allocation succeed ?
	jz	VTD_Init_Fatal			;no, bomb out

; save the linear address for accessing this area later

	mov	VTD_V86_Hook_Lin_Addr,eax

; convert the linear address to seg:off form and set the vector in V86 mode

	mov	edi, eax
	shl	eax, 12
	shr	ax, 12
	movzx	edx, ax
	shr	eax, 16
	mov	ecx, eax
	mov	eax, 08h			;vector to hook
	VMMcall Set_V86_Int_Vector

; save the segment offset of the hook.

	push	ecx				;save
	shl	ecx,16				;get the segment in hiword
	mov	cx,dx				;ecx has seg:offset
	mov	VTD_V86_Hook_8_SegOff,ecx	;save it
	pop	ecx				;restore

; hook the INT 1C vector

	mov	eax,OFFSET32 VTD_V86_Int1CHook
	sub	eax,OFFSET32 VTD_V86_TimerHook	;relative dist, hiword will be 0
	add	dx,ax
	mov	eax, 1Ch			;vector to hook
	VMMcall Set_V86_Int_Vector

; save the seg:off form of the current interrupt vector

	shl	ecx,16				;get the segment in hiword
	mov	cx,dx				;ecx has seg:offset
	mov	VTD_V86_Hook_1C_SegOff,ecx	;save it

; now move the code to its place.

	mov	esi, OFFSET32 VTD_V86_TimerHook
	cld
	mov	ecx, VTD_V86_TimerHookSize
	Begin_Touch_1st_Meg
	rep movsb
	End_Touch_1st_Meg

; prepare the linear address of CurVDTVM, Num182Ticks and ReachedHook.

	mov	eax, VTD_V86_Hook_Lin_Addr	;start of the hook
	push	eax				;save it
	add	eax,OFFSET32 CurVTDVM		;current address
	sub	eax,OFFSET32 VTD_V86_TimerHook	;final address
	mov	Addr_VTD_V86_CurVTDVM,eax      	;address in V86 mode
	Begin_Touch_1st_Meg
	mov	dword ptr [eax],ebx		;Set cur VM in V86 hook
	End_Touch_1st_Meg
						; to the sys VM
	pop	eax				;restore
	push	eax				;save it
	add	eax,OFFSET32 Num182Ticks	;current address
	sub	eax,OFFSET32 VTD_V86_TimerHook	;final address
	mov	Addr_VTD_V86_Num182Ticks,eax 	;save it

	pop	eax				;restore
	add	eax,OFFSET32 ReachedHook	;current address
	sub	eax,OFFSET32 VTD_V86_TimerHook	;final address
	mov	Addr_VTD_V86_ReachedHook,eax	;save it

; now instance the address containing the 'CurVTDVM' and 'ReachedHook' vars.

	mov	esi,OFFSET32 VTD_InstItemNode
	mov	[esi.InstLinkF],0		;initialize
	mov	[esi.InstLinkB],0		;initialize
	mov	eax, Addr_VTD_V86_ReachedHook	;address to instance
	.errnz	CurVTDVM - ReachedHook - 4
	mov	[esi.InstLinAddr],eax		;save liner address
	mov	[esi.InstSize],8		;two dwords
	mov	[esi.InstType],ALWAYS_Field	;always instance
	VMMcall	_AddInstanceItem,<esi,0>
	test	eax, eax			;Add instance worked?
	jz	VTD_Init_Fatal			;no, bomb out

; get the current PM INT 8 and INT 1CH vectors and save them

	mov	eax,8				;int #
	VMMCall	Get_PM_Int_Vector		;get the vector
	mov	[VTD_Default_PM_8_Hook_CS],cx	;save CS of hook
	mov	[VTD_Default_PM_8_Hook_EIP],edx	;save EIP of hook

	mov	eax,1Ch				;int #
	VMMCall	Get_PM_Int_Vector		;get the vector
	mov	[VTD_Default_PM_1C_Hook_CS],cx	;save CS of hook
	mov	[VTD_Default_PM_1C_Hook_EIP],edx;save EIP of hook   

; hook the Set_PM_Int_Vector service so that we can watch for VM seting
; any of the above two vectors.

	mov	eax,Set_PM_Int_Vector		;service # we want to hook
	mov	esi,OFFSET32 VTD_Set_PM_Int	;our hook
	VMMcall	Hook_Device_Service		;hook the service
	mov	[VTD_Actual_Set_PM_Int],esi	;save original address

; register a procedure that will be called whenever a task switch occurs.

	mov	esi,OFFSET32 VTD_CalledAtTaskSwitch
	VMMCall Call_When_Task_Switched

; disable timer port trapping in Sys VM if not always trapping

	cmp	[VTD_Trap_Ports], 0
	jne	SHORT VTD_DI_Sync

	mov	ebx, [VTD_Sys_VM_Handle]
	VxDcall VTD_Disable_Trapping

; Synchronize time with system CMOS timer

VTD_DI_Sync:
	cmp	[VTD_Sync_Time], 0		;synchronization enabled?
	jz	SHORT VTD_DI_Ret

	call	VTD_Check_Time			;try to sync clock
	jnc	SHORT VTD_DI_Ret
	mov	[VTD_Sync_Time], 0		;don't try again if it failed

	Trace_Out "VTD: Initial Sync Time Failed!"

VTD_DI_Ret:
	clc
	ret

EndProc VTD_Device_Init				

VxD_ICODE_ENDS

;******************************************************************************
;			       S E R V I C E S
;******************************************************************************

VxD_CODE_SEG
			       
BeginDoc
;******************************************************************************
;
;   VTD_Get_Version
;
;   DESCRIPTION:
;	This service returns the version number and the range of interrupt
;	Periods allowable by this device.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Version number (AH = Major, AL = Minor)
;	EBX = Fastest possible interrupt Period in miliseconds
;	ECX = Slowest possible interrupt Period in miliseconds
;	Carry flag clear
;
;   USES:
;	EAX, EBX, ECX, Flags
;
;==============================================================================
EndDoc

BeginProc VTD_Get_Version, Service

	mov	eax, VTD_Major_Ver * 100h + VTD_Minor_Ver
	mov	ebx, 1
	mov	ecx, VTD_Lowest_Possible_Period
	clc
	ret

EndProc VTD_Get_Version

VxD_CODE_ENDS


VxD_LOCKED_CODE_SEG

BeginDoc
;******************************************************************************
;
;   VTD_Update_System_Clock
;
;   DESCRIPTION:
;	THIS SERVICE SHOULD ONLY BE CALLED BY THE VMM.	Devices should call
;	the Get_System_Time VMM service.  The VMM will then call this service
;	to update the system clock.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VTD_Update_System_Clock, Async_Service

	cmp	[VTD_Per_Tick_Mil_Sec], 1
	jbe	SHORT VTD_USC_Quick_Exit

	push	eax
	push	ebx
	push	ecx
	pushfd
	cli

	xor	eax, eax
	mov	ebx, eax

	out	Sys_Clock_Ctrl_Port, al 	; Latch counter 0
	in	al, System_Clock_Port		; Read LSB
	movzx	ecx, al
	in	al, System_Clock_Port		; Read MSB
	mov	ch, al				; ECX = Count (High word 0)

	mov	eax, [VTD_IRQ_Handle]		; Get timer IRQ handle
	VxDcall VPICD_Test_Phys_Request 	; Q: Is phys int request set?
	jnc	SHORT VTD_USC_Calc_Elapsed_Time ;    N: Good!  No rollover

	cmp	ecx, VTD_1Mil_Sec_Counter
	jb	SHORT VTD_USC_Calc_Elapsed_Time

	mov	ebx, [VTD_Per_Tick_Mil_Sec]

VTD_USC_Calc_Elapsed_Time:
	sub	ecx, [VTD_Timer_Resolution]
	jle	SHORT VTD_USC_Valid_Count
	xor	ecx, ecx
	jmp	SHORT VTD_USC_Adjust_For_Rollover
VTD_USC_Valid_Count:
	neg	ecx
	shr	ecx, 10 			; Divide by 1024
	mov	eax, ecx
	shr	eax, 3				; Divide by 8192
	sub	ecx, eax			; Time = (X/1024)-(X/8192)
VTD_USC_Adjust_For_Rollover:
	add	ecx, ebx
	cmp	ecx, [VTD_Last_Ms_Count]
	jle	SHORT VTD_USC_Exit
	mov	ebx, ecx
	xchg	ebx, [VTD_Last_Ms_Count]
	sub	ecx, ebx
	VMMcall Update_System_Clock

VTD_USC_Exit:
	popfd
	pop	ecx
	pop	ebx
	pop	eax
VTD_USC_Quick_Exit:
	ret

EndProc VTD_Update_System_Clock

VxD_LOCKED_CODE_ENDS


VxD_CODE_SEG

BeginDoc
;******************************************************************************
;
;   VTD_Get_Interrupt_Period
;
;   DESCRIPTION:
;	This service will return the current timer interrupt frequency.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Length of time between ticks in miliseconds
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VTD_Get_Interrupt_Period, Service

	mov	eax, [VTD_Per_Tick_Mil_Sec]
	ret

EndProc VTD_Get_Interrupt_Period


BeginDoc
;******************************************************************************
;
;   VTD_Begin_Min_Int_Period
;
;   DESCRIPTION:
;	This service is used by VxDs to ensure a minimum accuracy for system
;	timing.  When this service is called, if the interrupt Period specified
;	is lower than the current timer interrupt frequency, the interrupt
;	Period will be set to the new frequency.
;
;	Until a matching "VTD_End_Min_Int_Period" call is made, the timer
;	interrupt frequency is guaranteed to never be slower than the value
;	specified.
;
;	A VxD should call this service only once before calling
;	"VTD_End_Min_Int_Period".
;
;	Typically the Begin/End_Min_Int_Period services are used by devices
;	such as execution profilers that need extremely accuPeriod timing.
;	VMM system time-out services rely on the VTD to keep time.  Therefore,
;	more frequent the timer interrupts, will allow the time-out services
;	to be more accuPeriod.
;
;	WARNING!  Fast timer interrupt Periods can be very, very expensive
;	in terms of total system performance.  For example, on some machines
;	a timer interrupt of 1ms will degrade total machine throughput by
;	10% and disk I/O by up to 50%.
;
;   ENTRY:
;	EAX = Desired interrupt Period
;
;   EXIT:
;	If carry clear then
;	    Interrupt Period set
;	else
;	    Specified interrupt Period is not valid
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VTD_Begin_Min_Int_Period, Service

	cmp	eax, VTD_Lowest_Possible_Period
	ja	SHORT VTD_BMIR_Invalid
	inc	VTD_Int_Period_Table[eax-1]
	call	VTD_Set_Interrupt_Period
	clc
	ret

VTD_BMIR_Invalid:
	stc
	ret

EndProc VTD_Begin_Min_Int_Period


BeginDoc
;******************************************************************************
;
;   VTD_End_Min_Int_Period
;
;   DESCRIPTION:
;	This service allows a device to "un-request" a timer interrupt
;	Period that it set earlier through the VTD_Begin_Min_Int_Period service.
;	See the documentation for VTD_Begin_Min_Int_Period for more information
;	on the proper use of this service.
;
;   ENTRY:
;	EAX = Value passed earlier to Begin_Begin_Min_Int_Period
;
;   EXIT:
;	If carry clear then
;	    Interrupt Period request removed successfully
;	else
;	    Specified interrupt Period is not valid
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VTD_End_Min_Int_Period, Service

	push	eax
	dec	eax
	cmp	eax, VTD_Lowest_Possible_Period
	jae	SHORT VTD_EMIR_Invalid
	cmp	VTD_Int_Period_Table[eax], 0
	je	SHORT VTD_EMIR_Dec_Through_0
	dec	VTD_Int_Period_Table[eax]

	call	VTD_Set_Interrupt_Period
	pop	eax

; If the period just ended was low enough, indicate that the time may need
; to be resynchronized with the CMOS clock.  Slower machines can lose time
; with very fast interrupt rates.

	cmp	eax, VTD_Sync_Time_Threshold		; CY clear if above
	jnc	SHORT VTD_EMIR_Ret
	or	[VTD_Miscl_Flags], VTD_SYNC_TIME_REQ	; also clears CY

VTD_EMIR_Ret:
;;;	clc
	ret

VTD_EMIR_Dec_Through_0:
	Debug_Out "ERROR:  Unmatched calls to begin/end min int Period!"

VTD_EMIR_Invalid:
	Debug_Out "VTD_End_Min_Int_Period failed!"
	pop	eax
	stc
	ret


EndProc VTD_End_Min_Int_Period


BeginDoc
;******************************************************************************
;
;   VTD_Disable_Trapping
;
;   DESCRIPTION:
;	This service will force VTD to stop I/O trapping on the timer ports
;	for a specified virtual machine.  VTD_Enable_Trapping must be called
;	once for every call made to this service.
;
;	It is sometimes necessary to temporarily disable I/O trapping for
;	virtual machine code that reads the timer in extremely tight timing
;	loops.	A good example is the hard disk BIOS code that reads the
;	ports hundreds of times per disk transfer.  The overhead of servicing
;	the I/O traps would cause disk performance to slow to a crawl.
;
;	If this service is called N times, then VTD_Enable_Trapping must
;	also be called N times before trapping is re-enabled.  This allows
;	nested calls to this service by more than one VxD.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VTD_Disable_Trapping, Service

	Assert_VM_Handle ebx

	push	edx
	mov	edx, Sys_Clock_Ctrl_Port
	VMMCall Disable_Local_Trapping
	mov	edx, System_Clock_Port
	VMMCall Disable_Local_Trapping
	mov	edx, [VTD_CB_Offset]
	inc	[ebx+edx.VTD_Disable_Count]
	pop	edx

VTD_DT_Exit:
	ret

EndProc VTD_Disable_Trapping


BeginDoc
;******************************************************************************
;
;   VTD_Enable_Trapping
;
;   DESCRIPTION:
;	This service must be called to re-enable timer I/O port trapping
;	after calling VTD_Disable_Trapping.  Note that this call must be
;	made once for every call to VTD_Disable_Trapping.  Only when every
;	"disable" call has been matched by a call to this service will
;	port trapping be re-enabled.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc VTD_Enable_Trapping, Service

	Assert_VM_Handle ebx


	push	edx
	mov	edx, [VTD_CB_Offset]
	dec	[ebx+edx.VTD_Disable_Count]
	jl	SHORT VTD_ET_Error
	jnz	SHORT VTD_ET_Exit
	mov	edx, Sys_Clock_Ctrl_Port
	VMMCall Enable_Local_Trapping
	mov	edx, System_Clock_Port
	VMMCall Enable_Local_Trapping
VTD_ET_Exit:
	pop	edx
	ret

VTD_ET_Error:
	Debug_Out "ERROR:  Dec through 0 in VTD_Enable_Trapping"
	inc	[ebx+edx.VTD_Disable_Count]
	pop	edx
	ret

EndProc VTD_Enable_Trapping

BeginDoc
;******************************************************************************
;   VTD_Get_Real_Time:
;
;   DESCRIPTION:
;	This service returns the number of real time clock ticks that have
;  	elapsed since the current Windows session was started. 
;
;   ENTRY:
;	None
;
;   EXIT:
;       EDX:EAX = Current system time based on an unit of 0.8 microseconds. 
;		  EDX will provide the high DWORD of the time and EAX the 
;		  low DWORD. 
;   USES:
;	EAX,EDX and flags.
;
;==============================================================================
EndDoc

BeginProc VTD_Get_Real_Time, Service

	push	ecx				;save

VTD_GRT_ReadLatch:

; reset the flag bit which is set every time we get a timer interrupt. The
; state of this flag bit will later tell us whether we got a timer interrupt
; in the middle of our calculations.

	and	[VTD_Miscl_Flags],NOT VTD_TIMER_INT_HAPPENED

; latch the TIMER Channel 0 so that we can read the count.

	xor	eax,eax				;code to latch counter 0.
	out     Sys_Clock_Ctrl_Port, al		;current count has been latched

; now read the latched int time, we may take interrupts at this point. The 
; current count would be read into ECX register.

	jmp     short $+2			;I/O delay
	in	al, System_Clock_Port		;read the low byte of cur count
	jmp     short $+2			;I/O delay
	movzx	ecx,al				;count will be saved in ECX
	in	al, 40h				;read high byte of the count
	jmp     short $+2			;I/O delay
	mov     ch, al				;ECX has current count

; now check to see whether an intruupt happend while we were reading in the 
; count.

	test	[VTD_Miscl_Flags],VTD_TIMER_INT_HAPPENED
	jnz     VTD_GRT_ReadLatch     		;yes, we must re-read the count.

; we need to calculate the time that has elapsed since the current cycle
; of down counts began.

	sub	ecx,VTD_Timer_Resolution	;starting count
	neg	ecx				;staring count will be larger

; get the current count of the number of ticks that we have actually seen 
; elapse.
	
	mov	edx,Hi_VTD_Num_Ticks		;get the high word of cur tick time
	mov	eax,Lo_VTD_Num_Ticks		;and the low word of cur tick time

; add in the number of real time clock ticks that have elapsed since.

	add	eax,ecx				;add in the count we read
	adc	edx,0				;update the hiword.

; EDX:EAX has the real time in real-time clock ticks.

	pop	ecx				;restore
	ret

EndProc VTD_Get_Real_Time
;------------------------------------------------------------------------------

VxD_CODE_ENDS
;******************************************************************************
;	      V 8 6    A N D   P M   A P I   H A N D L E R S
;******************************************************************************
VxD_CODE_SEG

;******************************************************************************
;
;   VTD_V86_And_PM_API_Handler
;
;   DESCRIPTION:
;	Handles the API calls supported by the VTD. As the supported APIs are
;	exactly the same in both V86 and Proctected modes, we have a single
;	handler.
;
;   ENTRY:
;	EBX = Handle of VM that called API
;	EBP -> Client register structure
;
;   EXIT:
;	Client registers and flags may be altered
;
;   USES:
;	All registers and flags
;
;==============================================================================

BeginProc VTD_V86_And_PM_API_Handler

; get the API function number from the client register frame.

	movzx	eax, [ebp.Client_AX]

; branch off based on the API code.

	cmp	eax, VTD_API_GET_VERSION	;Get Version call ?
	jz	SHORT VTD_API_Get_Ver_Proc	;yes.
	push	eax				;save
	and 	eax,0ffffff00h			;mask off minor code in AL
	cmp	eax, VTD_API_GET_TIME		;Get time services ?
	pop	eax				;restore
	jz	SHORT VTD_API_Get_Time_Proc	;yes

; illegal API number, we must return with carry set

VTD_API_Failure:

	or	[ebp.Client_EFlags], CF_Mask
	ret

VTD_API_Success:
	and	[ebp.Client_EFlags], NOT CF_Mask
	ret

EndProc VTD_V86_And_PM_API_Handler
;******************************************************************************
;
;   VTD_API_Get_Ver_Proc
;
;   DESCRIPTION:
;	Return the VTD version.
;
;   ENTRY:
;	EAX = Client_AX = VTD_API_GET_VERSION
;
;   EXIT:
;
;   USES:
;	EAX, Client_AX and Client_Flags
;==============================================================================

BeginProc VTD_API_Get_Ver_Proc

	push	ebx
	push	ecx				;save
	VxDcall	VTD_Get_Version		 	;call our own service
	mov	[ebp.Client_AX],ax		;save version info
	pop	ecx
	pop	ebx				;restore
	jmp	SHORT VTD_API_Success  		;return back with success

EndProc VTD_API_Get_Ver_Proc

;******************************************************************************
;
;   VTD_API_Get_Time_Proc
;
;   DESCRIPTION:
;	Based on a sub function code in Client_AL, this function returns the
;	following results:
;	
;	Client_AL =
;		     VTD_API_GET_TIME_IN_CLOCK_TICKS
;			Client_EDX:Client_EAX returns 64 bit clock tick count
;			that has elapsed since enhanced Windows was started.
;
;		     VTD_API_GET_TIME_IN_MS
;			Client_EAX returns the elapsed time in milliseconds
;			since enhanced Windows was started.
;
;		     VTD_API_GET_VM_EXEC_TIME
;			Client_EAX returns amount of time in milliseconds
;			that the VM has executed
;   ENTRY:
;	EAX = Client_AX = VTD_API_GET_VERSION
;	EBX = VM handle
;
;   EXIT:
;
;   USES:
;	EAX, Client_EAX, Client_EDX and Client_Flags
;==============================================================================

BeginProc VTD_API_Get_Time_Proc

; parse the minor code in AL.

	and	eax,0ffh	 		;retail all but AL
	cmp	eax, VTD_API_GET_TIME_IN_CLOCK_TICKS
	jz	SHORT VTD_API_GTICT
	cmp	eax, VTD_API_GET_TIME_IN_MS
	jz	SHORT VTD_API_GTIM
	cmp	eax, VTD_API_GET_VM_EXEC_TIME
	jz	SHORT VTD_API_GTVET

; we have an invalid sub function code, return with carry set.

	jmp	SHORT VTD_API_Failure  		;return back with failure

VTD_API_GTICT:

	VxDcall	VTD_Get_Real_Time		;time is in EDX,EAX
	mov	[ebp.Client_EDX],edx		;save high 32 bit of time
	mov	[ebp.Client_EAX],eax		;save low 32 bits of time
	jmp	SHORT VTD_API_Success		;return with success

VTD_API_GTIM:

	VMMCall	Get_System_Time			;get time in ms
	mov	[ebp.Client_EAX],eax		;save the system time
	jmp	SHORT VTD_API_Success		;return with success

VTD_API_GTVET:

	VMMCall	Get_VM_Exec_Time		;get VM's execution time
	mov	[ebp.Client_EAX],eax		;save VM's exec time
	jmp	SHORT VTD_API_Success		;return with success

EndProc VTD_API_Get_Time_Proc
;==============================================================================
VxD_CODE_ENDS

VxD_LOCKED_CODE_SEG
;******************************************************************************
;
;   VTD_Control
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Control ID
;	Other registers parameters as specified by control call
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VTD_Control

	Control_Dispatch Sys_Critical_Init, VTD_Sys_Critical_Init
	Control_Dispatch Device_Init, VTD_Device_Init
	Control_Dispatch Create_VM, <SHORT VTD_Create_VM>
	Control_Dispatch VM_Suspend, VTD_Suspend_VM
	Control_Dispatch VM_Resume, VTD_Resume_VM
	Control_Dispatch VM_Not_Executeable, <SHORT VTD_Destroy_VM>
	Control_Dispatch Sys_Critical_Exit, <VTD_Sys_Critical_Exit>
	Control_Dispatch Set_Device_Focus, <VTD_Set_Device_Focus>

IFDEF DEBUG
	Control_Dispatch Debug_Query, VTD_Debug_Query
ENDIF

	clc
	ret

EndProc VTD_Control

VxD_LOCKED_CODE_ENDS

VxD_CODE_SEG
;******************************************************************************
;
;   NAME:
;	VTD_Create_VM
;
;   DESCRIPTION:
;       This interface initializes the control block for the current VM.
;
;   ENTRY:
;       EBX = Handle of VM to initialize
;
;   EXIT:
;       CF = 0
;
;   USES:
;	EAX, EBX, ECX, ESI, Flags
;
;   TOP-DOWN DESIGN:
;       Initialize the current VM's control block
;       Return with CF = 0
;
;******************************************************************************

BeginProc VTD_Create_VM

; initialize the cur VM value in the V86 mode timer hook area
;
; NOTE That this routine is CALLED in SYS_Critical_Init before
; Addr_VTD_V86_CurVTDVM is set. This is why we must have the zero check
; so we don't scribble on V86 INT 0. Create_VM isn't called a lot, so the
; slowness this causes isn't a problem.
;
	mov	esi,Addr_VTD_V86_CurVTDVM    	;get the address
	or	esi,esi 			;Set?
	jz	short SkipVmSet 		;No, skip this for now.
	mov	[esi],ebx			;save the VM value
SkipVmSet:
	add	ebx, [VTD_CB_Offset]
	mov	[ebx.VTD_Counter_Value], Def_Cntr_Value
	mov	[ebx.VTD_Output_State], Output_LSB
	mov	[ebx.VTD_Latch_State], No_Value_Latched

	clc
        ret

EndProc VTD_Create_VM
;******************************************************************************
;
;   NAME:
;	VTD_Destroy_VM
;
;   DESCRIPTION:
;	If the VM being destroyed owns the current timer tick then this
;	procedure will set the tick owner to VM1.  This prevents an interrupt
;	from being reflected into a non-existant VM.
;
;   ENTRY:
;	EBX = Handle of VM being destroyed
;
;   EXIT:
;	Carry cleared
;
;   USES:
;	Flags
;
;   TOP-DOWN DESIGN:
;	If VM being destroyed = Tick owner then
;	    Configure timer for VM1 (VM1 owns tick)
;	Return with carry flag = 0
;
;******************************************************************************
;
BeginProc VTD_Destroy_VM

	pushfd
	cli

;
;   If VM has set special interrupt Period then turn it off.  A value of
;   zero in VTD_Special_Period indicates that the VM has the timer running
;   at normal speed.  This value can be passed to VTD_End_Min_Int_Period
;   which will ignore it.
;
	mov	esi, [VTD_CB_Offset]	    ; ESI = Offset into control block
	movzx	eax, [ebx+esi.VTD_Special_Period]
	test	eax, eax
	jz	SHORT VTD_DV_Reset_Int_Req
	VxDcall VTD_End_Min_Int_Period

;
;   If an interrupt is requested for this VM then clear the request.
;   allocate the time to the system VM.
;
VTD_DV_Reset_Int_Req:
	mov	eax, [VTD_IRQ_Handle]	    ; EAX = IRQ handle for timer
	VxDCall VPICD_Clear_Int_Request     ; Clear any pending request

	cmp	ebx, [VTD_Display_Owner]
	jne	SHORT VTD_DV_Chk_Kbd
	VMMcall Get_Sys_VM_Handle
	mov	[VTD_Display_Owner], ebx

VTD_DV_Chk_Kbd:
	cmp	ebx, [VTD_Kbd_Owner]
	jne	SHORT VTD_DV_Exit
	xor	eax, eax
	mov	[VTD_Kbd_Owner], eax

VTD_DV_Exit:
	popfd
	clc
	ret

EndProc VTD_Destroy_VM

;******************************************************************************
;
;   NAME:
;	VTD_Suspend_VM
;
;   DESCRIPTION:
;	End a special min interrupt period for the VM being suspended.
;
;   ENTRY:
;	EBX = Handle of VM to suspend.
;
;   EXIT:
;
;   USES:
;	EAX, ESI, Flags
;
;
;******************************************************************************

BeginProc VTD_Suspend_VM

	pushfd
	cli

;   If VM has set special interrupt Period then turn it off but save it
;   so it can be restored when the VM is resumed.

	xor	eax, eax
	mov	esi, [VTD_CB_Offset]
	xchg	ax, [ebx+esi.VTD_Special_Period]
	mov	[ebx+esi.VTD_Suspend_Period], ax
	test	eax, eax
	jz	SHORT VTD_SV_Exit

	VxDcall VTD_End_Min_Int_Period

VTD_SV_Exit:

	popfd
	ret


EndProc VTD_Suspend_VM

;******************************************************************************
;
;   NAME:
;	VTD_Resume_VM
;
;   DESCRIPTION:
;	Restore a special min interrupt period for the resumed VM (if
;	it has one).
;
;   ENTRY:
;	EBX = Handle of VM to resume.
;
;   EXIT:
;
;   USES:
;	EAX, ESI, Flags
;
;
;******************************************************************************

BeginProc VTD_Resume_VM

	pushfd
	cli

;   If VM has set special interrupt Period then turn it off but save it
;   so it can be restored when the VM is resumed.

	mov	esi, [VTD_CB_Offset]
	movzx	eax, [ebx+esi.VTD_Suspend_Period]
	test	eax, eax
	jz	SHORT VTD_RV_Exit

	mov	[ebx+esi.VTD_Special_Period], ax
	VxDcall VTD_Begin_Min_Int_Period

VTD_RV_Exit:

	popfd
	clc
	ret


EndProc VTD_Resume_VM


;******************************************************************************
;   VTD_Set_PM_Int
;
;   Watches for a VM trying to program vector 8 0r 1Ch and if the vectors are
;   being hooked back to the default then a the VTD_Flags bit which says that
;   the vector is hooked by the VM is reset. If the vector is actually being
;   hooked, the corresponding flag bit is set.
;
;   DESCRIPTION:
;
;   ENTRY:
;	   EAX = Interrupt #
;	   CX  = CS of the hook
;	   EDX = EIP of the hook
;   
;   EXIT:
;
;   MAY DESTROY:
;		 None
;
;   USES:
;
;******************************************************************************
BeginProc VTD_Set_PM_Int,PUBLIC

	cmp	eax,8				;INT 8 being hooked ?
	jz	SHORT VTD_SPI_8			;we are interested in this
	cmp	eax,1Ch				;INT 1CH being hooked ?
	jz	SHORT VTD_SPI_1C		;we are interested in this too

VTD_SPI_ChainOn:

	jmp	[VTD_Actual_Set_PM_Int]		;chain on

VTD_SPI_8:

	push	ebx				
	VMMCall	Get_Cur_VM_Handle		;EBX = VM's handle
	add	ebx, [VTD_CB_Offset]		;EBX -> Per VM data
	and	[ebx.VTD_Flags], NOT VTDF_PM_8_Hooked
	cmp	cx, [VTD_Default_PM_8_Hook_CS]  ;is it the default ?
	jnz	SHORT VTD_SPI_8_Set	       	;no, set flag.
	cmp	edx,[VTD_Default_PM_8_Hook_EIP]	;default vector ?
	jnz	SHORT VTD_SPI_8_Set		;no.

	call	VTD_Clear_Special_Period	      ;clear specl timer period
	and	[ebx.VTD_Flags],NOT VTDF_Eating_Int_8 ;assume no longer eating
	jmp	short VTD_SPI_PopChain		;pop and chain on

VTD_SPI_8_Set:

	or	[ebx.VTD_Flags],VTDF_PM_8_Hooked;vector has been hooked
	jmp	short VTD_SPI_PopChain		;pop and chain on

VTD_SPI_1C:

	push	ebx				
	VMMCall	Get_Cur_VM_Handle		;EBX = VM's handle
	add	ebx, [VTD_CB_Offset]		;EBX -> Per VM data
	and	[ebx.VTD_Flags], NOT VTDF_PM_1C_Hooked
	cmp	cx, [VTD_Default_PM_1C_Hook_CS]  ;is it the default ?
	jnz	SHORT VTD_SPI_1C_Set		;no, set flag.
	cmp	edx,[VTD_Default_PM_1C_Hook_EIP];default vector ?
	jnz	SHORT VTD_SPI_1C_Set		;no.
	jmp	short VTD_SPI_PopChain		;pop and chain on

VTD_SPI_1C_Set:

	or	[ebx.VTD_Flags],VTDF_PM_1C_Hooked;vector has been hooked

VTD_SPI_PopChain:

	pop	ebx				;restore
	jmp	DEBFAR VTD_SPI_ChainOn		;chain on

EndProc VTD_Set_PM_Int 
;******************************************************************************
;   VTD_CalledAtTaskSwitch:						     
;
;   DESCRIPTION:
;
;    Checks to see whether the VM, which is being switched out, has INT 08 or
;    INT 1CH hooked or not. If they have been hooked, we should set 
;    appropriate flags in the control block area, else, those flags should 
;    be reset.
;
;    (Note: If we find that INT 8 has been hooked, we do not bother to
;     check the INT 1CH vector).
;
;    NOTE: This is called at task switch time!!! We need to be very careful
;	   not to touch instance pages and cause instance faults!!!!!!!
;	   This is why we check the VM going out, he is the guy who owns
;	   instance page 0, and why we touch him at High Linear instead
;	   of at his low address.
;
;   ENTRY:
;	   EAX = Handle of VM switching away from
;	   EBX = new current VM
;   
;   EXIT:
;
;   MAY DESTROY:
;		 EAX,EBX,ECX,EDX,ESI,EDI and Flags
;  
;   NOTE:  EBX must be saved to work around a bug in the Windows 3.0
;          Scheduler which did not restore EBX after the last routine
;	   that it called at task switch time. This is done to ensure
;	   that the 3.1 VTD can be used with Windows 3.0
;
;   USES:
;	   All but SEGS EBX,EBP
;
;******************************************************************************
BeginProc VTD_CalledAtTaskSwitch,PUBLIC

	push	ebx				;save (read NOTE above)
	mov	ebx, eax
	mov	eax, [ebx.CB_High_Linear]
	add	ebx, [VTD_CB_Offset]		;EBX -> Per VM data
	mov	ch, [ebx.VTD_Flags]
	and	[ebx.VTD_Flags], NOT (VTDF_V86_8_Hooked+VTDF_V86_1C_Hooked)
	mov	cl, VTDF_V86_8_Hooked		;assume INT 8 will be hooked
	mov	edx, dword ptr [eax + (8*4)]	;get the INT 8 vector
	cmp	edx, VTD_V86_Hook_8_SegOff	;was it hooked over us ?
	jnz	SHORT VTD_CATS_OrInNewFlags  	;yes, set flag

; Int 08 isn't hooked now, but if it was, call VTD_Clear_Special_Period
; to remove any special time period the VM may have set.  If they don't
; have an Int 08 hook, they must be expecting ints at the standard rate.

	test	ch, VTDF_V86_8_Hooked
	jz	SHORT VTD_CATS_Chk_1C
	call	VTD_Clear_Special_Period
	and	[ebx.VTD_Flags],NOT VTDF_Eating_Int_8

VTD_CATS_Chk_1C:
	shl	cl,1				;bit for INT 1C hook
	.errnz	(VTDF_V86_8_Hooked SHL 1) - (VTDF_V86_1C_Hooked)
	mov	edx,dword ptr [eax + (1CH*4)]	;get the INT 1C vector
	cmp	edx, VTD_V86_Hook_1C_SegOff	;was it hooked over us ?
	jnz	SHORT VTD_CATS_OrInNewFlags   	;yes.
	pop	ebx				;restore (read NOTE above)
	ret					;no flag bit set

VTD_CATS_OrInNewFlags:

	or	[ebx.VTD_Flags],cl		;set new flags
	pop	ebx				;restore (read NOTE above)
	ret

EndProc VTD_CalledAtTaskSwitch


;******************************************************************************
;
;   VTD_Check_Time
;
;   DESCRIPTION:
;	This routine is reads the system's CMOS clock and updates the
;	BIOS tick count if the time has drifted.
;
;   ENTRY:
;
;   EXIT: CY set if Int 1A/AH=2 fails, clear otherwise (time may or may not
;	  have be updated if clear).
;
;   USES: Flags
;
;==============================================================================

BCD2BIN MACRO			; convert packed BCD byte to binary
	shl	eax, 4
	shr	al, 4
	aad
	ENDM

BeginProc VTD_Check_Time

	cmp	[VTD_Sync_Time], 0	; Skip it if function turned off
	jz	VTD_CT_Quick_Ret

	pushad

; Don't do this more than once a minute, otherwise an app that frequently
; changes the timer rate low/high (like a sound driver) could incur quite
; a bit of overhead.

	mov	eax, [VTD_Tick_Count]
	mov	edx, eax
	sub	eax, [VTD_Last_Check_Time]
	cmp	eax, 18*60			; approx 18 ticks per minute
	jb	DEBFAR VTD_CT_Pop_Ret_Clr_CY
	mov	[VTD_Last_Check_Time], edx

; Read the CMOS clock with Int 1A/AH=2.  Small incompatibilites in hardware
; prevent us from reading the clock directly.  We know it's safe to do
; an Int 1Ah here because this routine is called from VTD_IRET when an
; app has just IRET from a virtual Int 08h.

	mov	ah, 02
	VxDint	1Ah
	jc	DEBFAR VTD_CT_Pop_Ret

	movzx	eax, ch 			; hours
	movzx	ebx, cl 			;   minutes
	movzx	ecx, dh 			;     seconds

	VTD_Out "VTD: CMOS time=#AL:#BL:#CL"

	pushfd
	cli
	mov	esi, [VTD_Tick_Count]	; VTD controled tick count

; Convert CMOS time into a tick count

	BCD2BIN
	imul	eax, 60 		; convert hours to minutes
	xchg	eax, ebx
	BCD2BIN
	add	eax, ebx		; add minutes from current hour
	imul	eax, 60 		; convert minutes to seconds
	xchg	eax, ecx
	BCD2BIN
	add	eax, ecx		; eax = # seconds since midnight
	mov	ebx, 1820648		; 18.20648 ticks/second
	mul	ebx
	mov	ebx, 100000
	div	ebx

	mov	ebx, eax
	sub	eax, esi
	jnc	SHORT VTD_CT_Chk_Diff
	neg	eax

VTD_CT_Chk_Diff:

	cmp	eax, VTD_Drift_Threshold	; diff big enough to cause
	jb	SHORT VTD_CT_Popf_Ret		;   time update?

	cmp	eax, 1800b0h / 4		; don't update if difference
	jae	SHORT VTD_CT_Popf_Ret		;   > 1/4 day--avoids date
						;   roll over complexity

	mov	[VTD_Tick_Count], ebx		; diff in range, update ticks

	VTD_Out "VTD: ticks=#EBX, VTD ticks=#ESI, diff=#EAX"

VTD_CT_Popf_Ret:
	popfd

VTD_CT_Pop_Ret_Clr_CY:
	clc

VTD_CT_Pop_Ret:
	popad

VTD_CT_Quick_Ret:
	ret

EndProc VTD_Check_Time


;******************************************************************************
;
;   VTD_Sys_Critical_Exit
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

BeginProc VTD_Sys_Critical_Exit

	mov	ecx, [VTD_V86_Orig_Int_08]
	jecxz	SHORT VTD_SCE_Cont_1
	movzx	edx, cx
	shr	ecx, 16
	mov	eax, 08h
	VMMcall Set_V86_Int_Vector

VTD_SCE_Cont_1:

	mov	ecx, [VTD_V86_Orig_Int_1C]
	jecxz	SHORT VTD_SCE_Cont_2
	movzx	edx, cx
	shr	ecx, 16
	mov	eax, 1Ch
	VMMcall Set_V86_Int_Vector

VTD_SCE_Cont_2:

	mov	eax, [VTD_Tick_Count]
	mov	DWORD PTR ds:[BIOS_Tick_Count_Addr], eax
	mov	al, [VTD_Roll_Over]
	mov	BYTE PTR ds:[BIOS_Roll_Over_Addr], al

	pushfd
	cli

	mov	al, Def_Mode_Command		    ; Set counter 0 to mode 3
	out	Sys_Clock_Ctrl_Port, al

	.ERRNZ Def_Cntr_Value
	xor	al, al
	out	System_Clock_Port, al
	IO_Delay
	out	System_Clock_Port, al
	popfd

	ret

EndProc VTD_Sys_Critical_Exit
;******************************************************************************
;
;   VTD_Set_Device_Focus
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

BeginProc VTD_Set_Device_Focus

	test	edx, edx
	jz	SHORT VTD_SDF_Set_Kbd
	cmp	edx, VKD_Device_ID
	jne	SHORT VTD_SDF_Chk_Display_1

VTD_SDF_Set_Kbd:
	cmp	ebx, [VTD_Kbd_Owner]		; Don't repeat if setting
	je	SHORT VTD_SDF_Chk_Display	;   kbd focus to same VM
	call	VTD_Set_Kbd_Focus

VTD_SDF_Chk_Display:
	test	edx, edx
	jz	SHORT VTD_SDF_Set_Display

VTD_SDF_Chk_Display_1:
	cmp	edx, VDD_Device_ID
	jne	SHORT VTD_SDF_Ret

VTD_SDF_Set_Display:
	mov	[VTD_Display_Owner], ebx

VTD_SDF_Ret:
	clc
	ret

EndProc VTD_Set_Device_Focus

;******************************************************************************
;
;   VTD_Set_Kbd_Focus
;
;   DESCRIPTION:
;	VTD allows the VM with the keyboard focus to run 'full speed' by
;	disabling timer port trapping when a VM gets the focus.  Trapping
;	is reenabled for the VM which just lost the focus.
;
;   ENTRY:
;	EBX = VM handle of new Kbd Focus
;
;   EXIT:
;
;   USES: Flags
;
;==============================================================================

BeginProc VTD_Set_Kbd_Focus

	cmp	[VTD_Trap_Ports], 0		; Do nothing if timer ports
	jne	SHORT VTD_SKF_Ret		;   always trapped globally

IFDEF DEBUG
	push	eax
	mov	eax, [VTD_Kbd_Owner]
	VTD_Out "VTD Set Kbd focus #EAX -> #EBX"
	pop	eax
ENDIF
	pushad

	; Clr old kbd owner while enabling trapping so VTD_INT doesn't
	; mistake the current owner and recalibrate needlessly (if a timer
	; interrupt should occur in this routine).

	xor	ebx, ebx
	xchg	ebx, [VTD_Kbd_Owner]		; Get/clr old kbd owner
	mov	esi, [VTD_CB_Offset]

	test	ebx, ebx			; Skip enable if no current
	jz	SHORT VTD_SKF_Disable		;   kbd owner (unlikely)

	; VTDF2_Disable_Trap will be set if we never actually got around to
	; disabling port trapping in the VM.  In this case, don't bother
	; reenabling or recalibrating since the interval couldn't have changed.

	btr	[ebx+esi.VTD_Flags2], VTDF2_Disable_Trap_Bit
	jc	SHORT VTD_SKF_Disable

	VxDcall VTD_Enable_Trapping		; Enable trapping on old owner

	; There is a small chance the previous VM changed the timer interval,
	; but we haven't detected it yet.  Make sure we know what the VM's
	; timer interval is by recalibrating it now.  Since the keyboard
	; focus doesn't change often, this isn't too expensive.

	call	VTD_Recalibrate

VTD_SKF_Disable:

	mov	ebx, [esp.Pushad_EBX]		; New owner...
	mov	[VTD_Kbd_Owner], ebx

	Assert_VM_Handle ebx

	; Don't actually disable trapping now if we just happened to catch
	; the VM while it was doing trapped I/O.  We'll set a flag and
	; disable trapping when current I/O is complete.

	cmp	[ebx+esi.VTD_Output_State], 0			; writing?
	jne	SHORT VTD_SKF_Disable_Later
	cmp	[ebx+esi.VTD_Latch_State], No_Value_Latched	; reading?
	jne	SHORT VTD_SKF_Disable_Later

	VxDcall VTD_Disable_Trapping		; No I/O, disable now
	jmp	SHORT VTD_SKF_Exit

VTD_SKF_Disable_Later:

	VTD_Out "#EBX Disable trapping delayed"

	or	[ebx+esi.VTD_Flags2], VTDF2_Disable_Trap	; later

VTD_SKF_Exit:
	popad
VTD_SKF_Ret:
	ret

EndProc VTD_Set_Kbd_Focus


;******************************************************************************
;
;   VTD_Set_Interrupt_Period
;
;   DESCRIPTION:
;	Program the system timer to interrupt at the fastest interrupt rate
;	selected via VTD_Begin_Min_Int_Period.
;
;	VTD_Per_Tick_Mil_Sec is check to avoid needlessly reprogramming the
;	timer if the fastest rate is already set.
;
;	NOTE: this routine may be called from a H/W interrupt handler!
;
;   ENTRY:
;	None.
;
;   EXIT:
;	Period set to minimum
;
;   USES:
;
;==============================================================================

BeginProc VTD_Set_Interrupt_Period

	pushad

	xor	eax, eax
VTD_SIP_Loop:
	inc	eax
	cmp	VTD_Int_Period_Table[eax-1], 0
	je	VTD_SIP_Loop
	cmp	eax, VTD_Lowest_Possible_Period
	jbe	SHORT VTD_SIP_Set_This_Period

;
;   No period set!  Set to lowest possible int period.
;
	mov	eax, VTD_Lowest_Possible_Period
	inc	VTD_Int_Period_Table[eax-1]

	Debug_Out "ERROR:  Unmatched calls to begin/end min int Period!"

VTD_SIP_Set_This_Period:

	btr	[VTD_Miscl_Flags], VTD_MUST_PROGRAM_Bit ; Must program if
	jc	SHORT VTD_SIP_Program_Timer		;   timer recalibrated

	cmp	eax, [VTD_Per_Tick_Mil_Sec]	; Don' reprogram if same period
	je	SHORT VTD_SIR_Exit		;   as already set

VTD_SIP_Program_Timer:

	pushfd
	cli

     ;;;;;   call    VTD_Update_System_Clock

	mov	[VTD_Per_Tick_Mil_Sec], eax
	imul	ebx, eax, VTD_1Mil_Sec_Counter

IFDEF DEBUG
	test	ebx, 0FFFF0000h
	jz	SHORT VTD_SIR_Speed_OK
	Debug_Out "ERROR:  Interrupt Period too large"
VTD_SIR_Speed_OK:
ENDIF
	movzx	ebx, bx
	mov	[VTD_Timer_Resolution], ebx

	mov	ecx, ebx			; Set low water mark to
	mov	edx, 100h			;   1/2 of the resolution,
	shr	ecx, 1				;   or 100h, whichever is
	cmp	ecx, edx			;   higher.  This is used
	jae	SHORT VTD_SIR_Set_Low_Water	;   to determine if a VM
	mov	ecx, edx			;   has set the timer very
VTD_SIR_Set_Low_Water:				;   low.
	mov	[VTD_Lowest_Count], ecx

	mov	al, 00110100b			; Set counter 0 to mode 2
	out	43h, al

	mov	al, bl
	out	System_Clock_Port, al
	IO_Delay
	mov	al, bh
	out	System_Clock_Port, al
	popfd

VTD_SIR_Exit:
	popad
	ret

EndProc VTD_Set_Interrupt_Period

;******************************************************************************
;
;   VTD_Recalibrate
;
;   DESCRIPTION:
;	This routine determines what the current system timer interval is
;	physically set to and adjusts VTD parameters accordingly.  This
;	allows us to leave the system timer ports untrapped (a performance
;	win for certain types of applications) and still maintain accurate
;	time.
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;
;   USES: flags
;
;==============================================================================

BeginProc VTD_Recalibrate

	Assert_VM_Handle ebx

	pushfd
	pushad
	add	ebx, [VTD_CB_Offset]		; ebx -> VTD's VM data

	inc	[VTD_Recalibrating]		; don't reenter this routine
	jnz	VTD_Rc_Ret

	inc	[VTD_Recalibrated]		; Nice to know
	or	[ebx.VTD_Flags], VTDF_Recalibrated  ; this VM recalibrated

	xor	eax, eax			; If a special period is
	xchg	eax, [VTD_Forced_Period]	;   wanted, use it without
	test	eax, eax			;   wasting time calculating
	jnz	SHORT VTD_Rc_Use_Forced_Period	;   new period

; Determine what the current system timer period is by reading the
; counter until it wraps--this can waste a lot of time so this routine
; shouldn't be called often.

	mov	[VTD_Recal_Tries], -2

VTD_Rc_Find_Period:
	or	cl, 1				; Int's disabled flag
	mov	edx, 10000h			; last read value

VTD_Rc_Read_Timer:
	xor	eax, eax
	out	Sys_Clock_Ctrl_Port, al 	; Latch system timer
	IO_Delay
	in	al, System_Clock_Port		; Get LSB of latched value
	mov	ah, al				; Move byte into AH temporarily
	IO_Delay
	in	al, System_Clock_Port		; Get MSB of latched value
	xchg	ah, al				; AX = Latched value

	cmp	edx, eax			; got the period when eax wraps
	jc	SHORT VTD_Rc_Got_Period

	mov	edx, eax			; save last read value
	jecxz	VTD_Rc_Read_Timer		; ecx==0 means ints disabled

	cmp	ah, 01				; physically disable ints when
	ja	SHORT VTD_Rc_Read_Timer 	;   count < 200h so we don't
	cli					;   miss the wrap due to other
	xor	ecx, ecx			;   int processing
	jmp	SHORT VTD_Rc_Read_Timer

VTD_Rc_Use_Forced_Period:

	cli					; VTD_Forced_Period may have
	movzx	eax, ax 			;   high bits set
	xor	ecx, ecx

VTD_Rc_Got_Period:

	jecxz	VTD_Rc_Check_4_Same	    ; if ecx != 0, ints wern't disabled
					    ;	so period is not accurate--redo

	inc	[VTD_Recal_Failed]	    ; nice to know...

	inc	[VTD_Recal_Tries]	    ; Failsafe, don't try this forever!
	jnz	SHORT VTD_Rc_Find_Period
	jmp	DEBFAR VTD_Rc_Ret	    ; Couldn't recalibrate, assume okay

; Check to see if the calculated value is close ( <= 10h difference) to our
; current resolution.  If so, the value hasn't changed and there isn't
; anything to do.

VTD_Rc_Check_4_Same:

	mov	edx, eax
	sub	edx, [VTD_Timer_Resolution]
	jg	SHORT VTD_Rc_Different
	add	edx, 10h
	jns	SHORT VTD_Rc_Ret

VTD_Rc_Different:

; Applications often program the timer to some power of two value.
; If the value selected above is close to a power of two, assume that's
; what they wrote.  The value read above will always be <= the value
; actually programmed.

	mov	edx, eax
	add	ax, 10h 		; 10h counts is 'close'
	and	ax, NOT 1Fh
	test	ax, 1FFh		; if this went to 0 we'll say it's
	jz	SHORT VTD_Rc_Use_This	;   close enough, otherwise go
	mov	eax, edx		;   back to what was read

VTD_Rc_Use_This:

IFDEF	DEBUG
	push	ebx
	sub	ebx, [VTD_CB_Offset]
	VTD_Out "VM #EBX new timer interval = #AX (#DX)"
	pop	ebx
ENDIF
	mov	[ebx.VTD_Counter_Value], ax	; save VM's timer value

; 0000h is so common it gets special cased.  If a VM programs the timer to
; 0, they don't have any special interrupt rate needs and we can assume
; they will not eat Int 8 interrupts.

	test	ax, ax					; programmed to 0?
	jnz	SHORT VTD_Rc_Start_Special_Period

	and	[ebx.VTD_Flags], NOT VTDF_Eating_Int_8	; safe assumption

; If the VM currently has a special period set, go remove it.  Otherwise
; force the timer to be reporgrammed since the VM must have poked it with
; 0000 for no obvious reason.

	cmp	ax, [ebx.VTD_Special_Period]	; ax has 0000
	jnz	SHORT VTD_Rc_Set_Period
	jmp	SHORT VTD_Rc_Fix_Timer

; Convert timer value to milliseconds and make it the new timer interval

VTD_Rc_Start_Special_Period:

	cmp	eax, VTD_Fastest_Possible_Count ; don't set a physical count
	jae	SHORT VTD_Rc_Slow_Enough	;   faster than this
	mov	eax, VTD_Fastest_Possible_Period
	jmp	SHORT VTD_Rc_Set_Period

VTD_Rc_Slow_Enough:

	xor	edx, edx
	mov	esi, VTD_1Mil_Sec_Counter
	idiv	esi				; eax = # ms per interval

VTD_Rc_Set_Period:

	mov	[ebx.VTD_New_Period], ax	 ; shedule an event to actually
	mov	edx, ebx			 ;   change the period since
	mov	esi, OFFSET32 VTD_Set_Int_Period ;   we're calling a service
	VMMcall Schedule_Global_Event		 ;   to do it.

	inc	[VTD_Recalibrating]	; don't recalibrate until event occurs

; Restore the timer to our last selected values so we can acurately calculate
; the time during HW interrupts until the global event occurs and the new
; period is established.

VTD_Rc_Fix_Timer:

	or	[VTD_Miscl_Flags], VTD_MUST_PROGRAM_TIMER
	call	VTD_Set_Interrupt_Period

VTD_Rc_Ret:
	popad
	popfd

	dec	[VTD_Recalibrating]		; can reenter now

	ret

EndProc VTD_Recalibrate


;******************************************************************************
;
;   VTD_Set_Int_Period
;
;   DESCRIPTION:
;	Call-Back routine to set the timer period for a given VM.  Scheduled
;	by VTD_Recalibrate when VM has changed system timer. This routine
;	will establish a new timer period and/or remove an existing period.
;
;   ENTRY:
;	EBX -> Cur VM Handle
;	EDX -> VTD data in CB of VM to set timer for.
;
;   EXIT:
;
;   USES: flags
;
;==============================================================================

BeginProc VTD_Set_Int_Period

	xor	eax, eax
	xchg	ax, [edx.VTD_New_Period]	; Establish new period (if any)
	test	eax, eax
	jz	SHORT VTD_SIP_End_Old_Period

	VxDcall VTD_Begin_Min_Int_Period

	or	[edx.VTD_Flags], VTDF_Had_Spcl_Period

VTD_SIP_End_Old_Period:

	xchg	ax, [edx.VTD_Special_Period]	; End VM's last special period
	test	ax, ax				;   if it had one
	jz	SHORT VTD_SIP_Finished

	VxDcall VTD_End_Min_Int_Period

VTD_SIP_Finished:

	dec	[VTD_Recalibrating]	; can enter VTD_Recalibrate now
	ret

EndProc VTD_Set_Int_Period


;******************************************************************************
;
;   VTD_Clear_Special_Period
;
;   DESCRIPTION:
;	This routine clears the special system timer period for a specific
;	VM (if any).  Called when the VM removes it's Int 8 hook.
;
;   ENTRY:
;	EBX -> VTD data in VM's Control Block
;
;   EXIT:
;
;   USES: flags
;
;==============================================================================

BeginProc VTD_Clear_Special_Period

	push	eax

	mov	word ptr [ebx.VTD_Eat_Int_8_Cur], 0
	.errnz	(VTD_Eat_Int_8_Last - VTD_Eat_Int_8_Cur - 1)

	movzx	eax, [ebx.VTD_Special_Period]	;0 means no special period set
	test	eax, eax
	jnz	SHORT VTD_CSP_End_Period

; Some apps (Word Perfect by name!) poke a value into the timer when they
; exit.  They calculate a bogus value on startup, poke that (which we
; detect 'cause they do eat some ints then), and stop eating ints (which we
; also detect and end their special period then).  When they exit, they
; poke the same value again but don't eat any ints (they think its the
; value the timer is already programed at).  The following call to
; Set_Interrupt_Period recovers from this--we do this for any app that ever
; had a special period when it removes it's Int 8 hook.

	test	[ebx.VTD_Flags], VTDF_Had_Spcl_Period
	jz	SHORT VTD_CSP_Exit

	or	[VTD_Miscl_Flags], VTD_MUST_PROGRAM_TIMER
	call	VTD_Set_Interrupt_Period
	jmp	SHORT VTD_CSP_Exit

VTD_CSP_End_Period:

	VxDcall VTD_End_Min_Int_Period

VTD_CSP_Exit:
	xor	eax, eax
	mov	[ebx.VTD_Special_Period], ax
	mov	[ebx.VTD_Counter_Value], ax
	mov	[ebx.VTD_New_Period], ax

	pop	eax
	ret

EndProc VTD_Clear_Special_Period


VxD_CODE_ENDS


VxD_LOCKED_CODE_SEG

;******************************************************************************
;==============================================================================
;------------------------------------------------------------------------------

;******************************************************************************
;
;   VTD_Int_1A
;
;   DESCRIPTION:
;	Int 1Ah is the real time clock BIOS interrupt.	Since the BIOS
;	is not reentrant, this procedure enters a critical section to
;	prevent multiple VMs from reading the clock at the same time.
;
;	WARNING!  SideKick plus uses Int 1Ah for dyna-link stuff.  If you
;	hook the iret (with Call_When_VM_Returns) for an interrupt with
;	AL > 10h then SideKick plus WILL NOT WORK!
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VTD_Int_1A, High_Freq

	cmp	[ebp.Client_AH], 10h		; Q: Handled by BIOS?
	jb	SHORT VTD_I1A_BIOS_Call 	;    Y: Handle or go into crit
VTD_I1A_Exit:					;    N: Ignore this one
	stc
	ret

VTD_I1A_BIOS_Call:
	cmp	[ebp.Client_AH], 1		; Q: Get or set time?
	ja	SHORT VTD_I1A_Critical
	jb	SHORT VTD_I1A_Get_Time
	mov	ax, [ebp.Client_CX]
	shl	eax, 10h
	mov	ax, [ebp.Client_DX]
	mov	[VTD_Tick_Count], eax
	mov	[VTD_Roll_Over], 0
	clc
	ret

VTD_I1A_Get_Time:
	mov	eax, [VTD_Tick_Count]
	mov	[ebp.Client_DX], ax
	shr	eax, 10h
	mov	[ebp.Client_CX], ax
	xor	al, al

	VxDcall DOSMGR_Get_DOS_Crit_Status	; Q: Is DOS calling us?
	jz	SHORT VTD_I1A_Ignore_Rollover	;    N: Ignore roll-over
						;    Y: Give DOS real roll-over
	xchg	al, [VTD_Roll_Over]

	; If rollover has occured, but someone has cleared the BIOS roll
	; over flag between the last Int 1Ch and now, clear our own roll
	; over flag.

	btr	dword ptr [VTD_Miscl_Flags], VTD_Date_Rollover_Bit
	jnc	SHORT VTD_I1a_Ignore_Rollover

	Begin_Touch_1st_Meg
	test	BYTE PTR ds:[BIOS_Roll_Over_Addr], 0FFh
	End_Touch_1st_Meg
	jnz	SHORT VTD_I1A_Ignore_Rollover

	xor	al, al

VTD_I1A_Ignore_Rollover:
	mov	[ebp.Client_AL], al
	clc
	ret


VTD_I1A_Critical:
	VMMcall Get_Crit_Section_Status 	; Q: Already in crit section?
	jc	VTD_I1A_Exit			;    Y: Don't need to hook iret!
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	mov	eax, 500			; 1/2 second time-out
	mov	esi, OFFSET32 VTD_Iret_1A
	VMMcall Call_When_VM_Returns
	stc
	ret

EndProc VTD_Int_1A

;------------------------------------------------------------------------------


BeginProc VTD_Iret_1A, High_Freq

	VMMjmp	End_Critical_Section

EndProc VTD_Iret_1A



;******************************************************************************
;
;   VTD_Fix_DOS_Date
;
;   DESCRIPTION:
;	This procedure is called whenever Windows and all old applications
;	are idle (waiting for the user to do something).  If the roll over
;	flag is non-zero then this procedure will do a DOS get date call
;	to force the DOS to update the time.  This fixes a bug in DOS that
;	causes the date to be updated incorrectly if you leave a machine
;	on for more than two days.
;
;   ENTRY:
;	EBX = System VM Handle
;	EBP -> Client register structure
;
;   EXIT:
;	Carry SET if this proc did nothing
;	Carry CLEAR if this proc called DOS (ate the idle call)
;
;   USES:
;	EAX, ECX, EDX, Flags
;
;==============================================================================

BeginProc VTD_Fix_DOS_Date

	cmp	[VTD_Roll_Over], 0
	jne	SHORT VTD_FDD_Call_DOS_Now
	stc
	ret

VTD_FDD_Call_DOS_Now:
	Trace_Out "VTD INFO:  Updating DOS date now..."
	mov	ah, 2Ah
	VxDint	21h
	clc
	ret

EndProc VTD_Fix_DOS_Date


;------------------------------------------------------------------------------
;==============================================================================
;******************************************************************************


;******************************************************************************
;
;   NAME:
;       VTD_Trap_Sys_Clock_Ctrl_Port
;
;   DESCRIPTION:
;       This I/O trap for port 43H will reflect all input and output to the
;       port that does not attempt to alter the value of the system timer.  If
;	a control byte that will change the counter 0 state is output it MUST
;	be equal to the default control byte or the offending VM will be
;	crashed.  A control byte that latches counter 0 will be output and
;	the entire latch will take place -- the latched value will be saved
;	in the VM's control block and will be given to the VM when it attempts
;	to read from the system clock port.
;
;   ENTRY:
;       AL = Byte output
;       BH = 0 if read, <> 0 if write
;
;   EXIT:
;       If read then AL = byte read
;       CF = 0
;
;   USES:
;       Flags, BL, EDX
;
;******************************************************************************

BeginProc VTD_Trap_Sys_Clock_Ctrl_Port, High_Freq

	Dispatch_Byte_IO <SHORT VTD_Read_Ctrl_Port>, Fall_Through

	push	eax
	and	al, Read_Back_Cmd OR Read_Back_Cnt_0	; 8254 read back cmd
	cmp	al, Read_Back_Cmd OR Read_Back_Cnt_0	;   for counter 0?
	pop	eax
	je	SHORT VTD_Read_Back_0

	test	al, Counter_Mask	    ; Q: Is control byte for cntr 0?
	jnz	SHORT VTD_Dont_Virt_Output  ;	 N: No need to virtualize
	test	al, Read_Write_Mask	    ; Q: Is this a latch read?
	jnz	SHORT VTD_Ctrl_Trap_Exit    ;	 N: Ignore it!
					    ;	 Y: Do entire latch right now
;
;   Latch counter 0
;
	add	ebx, [VTD_CB_Offset]
	CallRet VTD_Latch_Counter	    ; Latch the system timer

;
;   Output byte to the control port
;
VTD_Dont_Virt_Output:
	out	dx, al			    ; Output the byte to the port
	ret

;   Read back command for channel 0

VTD_Read_Back_0:

	pushfd
	cli
	out	dx, al			    ; Issue the read back cmd
	add	ebx, [VTD_CB_Offset]
	mov	[ebx.VTD_Latch_Status], 0   ; we know status will not be 0
	test	al, Read_Back_Status	    ; status bit is active LOW
	jnz	SHORT VTD_RB_Cnt
	mov	ah, al
	in	al, System_Clock_Port	    ; get counter 0 status
	IO_Delay
	mov	[ebx.VTD_Latch_Status], al
	mov	al, ah
VTD_RB_Cnt:
	test	al, Read_Back_Count	    ; count bit is active LOW
	jnz	SHORT VTD_RB_No_Count
	call	VTD_Latch_Read_Back_Counter ; latch the 16 bit count
	cmp	[ebx.VTD_Latch_Status], 0   ; Q: was status also read?
	jz	SHORT VTD_RB_Exit
	inc	[ebx.VTD_Latch_State]	    ; Y: 1 more byte of latched data
	.errnz	Latch_Status - Latch_LSB - 1
VTD_RB_Exit:
	popfd
	ret

VTD_RB_No_Count:
	mov	al, [ebx.VTD_Latch_Status]  ; Q: no count, was status read?
	or	al, al
	jz	SHORT VTD_RB_Exit	    ; N: strange, no count or status!
	mov	BYTE PTR [ebx.VTD_Latch_Value+1], al	; fake status as last
	mov	[ebx.VTD_Latch_State], Latch_MSB	;   byte of count
	.errnz	Latch_MSB - 1
	jmp	SHORT VTD_RB_Exit

;
;   Read a byte from the control port
;
VTD_Read_Ctrl_Port:
	in	al, dx			    ; Input a byte from the port
VTD_Ctrl_Trap_Exit:
	ret

EndProc VTD_Trap_Sys_Clock_Ctrl_Port


;******************************************************************************
;
;   NAME:
;       VTD_Trap_System_Clock_Port
;
;   DESCRIPTION:
;	This procedure will simulate input from the port if the counter has
;	been latched and the two latched bytes have not been read.  If the
;	counter has not been latched then any input will be emulated.
;	It will never allow data to be output to the port.  Output to this port
;	will change the value for counter 0 as determined by the Output State.
;	Any changes to the physical timer will be made immediately following
;	a timer interrupt.
;
;   ENTRY:
;
;   EXIT:
;       If read then AL = byte read
;
;   USES:
;	Flags, EAX, EBX, EDX, Flags
;
;==============================================================================

BeginProc VTD_Trap_System_Clock_Port, High_Freq

	add	ebx, [VTD_CB_Offset]
	Dispatch_Byte_IO <SHORT VTD_Read_Clock_Port>, Fall_Through

	pushfd
	cli
	xor	[ebx.VTD_Output_State], 1   ; Toggle output state
	jnz	SHORT Change_LSB	    ; If state WAS 0 then output to LSB
	mov	BYTE PTR [ebx.VTD_Counter_Value+1], al	; Simulate out MSB
	;;;Trace_Out "Timer MSB = #AL"
	movzx	eax, [ebx.VTD_Counter_Value]
	dec	ax			    ; if ax = 0, then ax = -1
					    ;		 else ax=ax-1
	inc	eax			    ; if ax = -1, then eax = 00010000h
					    ;		  else eax = ax
	xor	edx, edx
	mov	esi, VTD_1Mil_Sec_Counter
	idiv	esi

IF 0			;------------------------------------------------

; if the period is being set to too small a value, our performce would be
; severely affected. We will set a threshold value of 10.

	cmp	eax, 10
	jae	SHORT Tick_Period_OK

	dec	eax			; force an interval of 0 up
	jns	SHORT @f		;   to 1 ms
	inc	eax
@@:
	inc	eax

	push	ebx			; allow shorter time values if
	sub	ebx, [VTD_CB_Offset]	;   this is the system VM so that
	VMMcall Test_Sys_VM_Handle	;   the sound driver will operate
	pop	ebx			;   semi-okay with it's quick
	jz	SHORT Tick_Period_OK	;   timer value

; since we are going to use the threshold value, we must go back and change
; the value of the VTD_Counter_Value variable in the CB area to correspond
; to the threhold.

	mov	eax, 10
	mov	[ebx.VTD_Counter_Value],VTD_1Mil_Sec_Counter * 10

ELSE	;----------------------------------------------------------------

	cmp	eax, VTD_Fastest_Possible_Period    ; Don't start an interval
	jae	SHORT Tick_Period_OK		    ;	faster than this

	mov	eax, VTD_Fastest_Possible_Period

ENDIF	;----------------------------------------------------------------

Tick_Period_OK:
	VxDcall VTD_Begin_Min_Int_Period
	xchg	ax, [ebx.VTD_Special_Period]
	test	eax, eax
	jz	SHORT VTD_Clock_IO_Done
	VxDcall VTD_End_Min_Int_Period
	jmp	SHORT VTD_Clock_IO_Done

Change_LSB:
	mov	BYTE PTR [ebx.VTD_Counter_Value], al	; Simulate out LSB
	;;;Trace_Out "Timer LSB = #AL"
	jmp	SHORT VTD_Clock_IO_Done

;
;   Perform input from clock port
;
VTD_Read_Clock_Port:

	pushfd
	cli
	cmp	[ebx.VTD_Latch_State], Latch_Status	; latched status to rd?
	jnz	SHORT VTD_Rd_Latched_Count
	mov	al, [ebx.VTD_Latch_Status]		; Y:
	dec	[ebx.VTD_Latch_State]			; LSB of count is next
	.errnz	Latch_Status - Latch_LSB - 1
	jmp	SHORT VTD_Clock_IO_Done
VTD_Rd_Latched_Count:
	call	VTD_Latch_Counter
	mov	ax, WORD PTR [ebx.VTD_Latch_Value]
	.ERRNZ Latch_MSB - 1
	dec	[ebx.VTD_Latch_State]	    ; Decrement latch read state
	jnz	SHORT VTD_Clock_IO_Done     ; If state > 0 then in LSB (AL ok)
	mov	al, ah

VTD_Clock_IO_Done:

	; If disabling timer port trapping was delayed before and we're
	; now finished reading/writing the ports, disable trapping now

	test	[ebx.VTD_Flags2], VTDF2_Disable_Trap
	jz	SHORT VTD_Clock_IO_Exit

	cmp	[ebx.VTD_Output_State], 0		    ; writing?
	jne	SHORT VTD_Clock_IO_Exit
	cmp	[ebx.VTD_Latch_State], No_Value_Latched     ; reading?
	jne	SHORT VTD_Clock_IO_Exit

	push	ebx
	sub	ebx, [VTD_CB_Offset]
	VxDcall VTD_Disable_Trapping		; No I/O, disable now
	pop	ebx

	and	[ebx.VTD_Flags2], NOT VTDF2_Disable_Trap

VTD_Clock_IO_Exit:
	popfd
	ret

EndProc VTD_Trap_System_Clock_Port



;******************************************************************************
;
;   VTD_Latch_Counter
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

BeginProc VTD_Latch_Counter

IFDEF DEBUG
	push	edx
	mov	edx, ebx
	sub	edx, [VTD_CB_Offset]
	Assert_VM_Handle edx
	pop	edx
ENDIF

	pushfd
	cli
	cmp	[ebx.VTD_Latch_State], No_Value_Latched  ; Q: Latch read in progress?
	jne	SHORT VTD_LC_Exit	    ;	 Y: Do nothing
	xor	eax, eax
	out	43h, al 		    ; Latch system timer
	jmp	SHORT VTD_LC_LSB	    ; IO_Delay

VTD_Latch_Read_Back_Counter	LABEL	NEAR	; 2ND ENTRY POINT!!!
	pushfd
	cli
	xor	eax, eax

VTD_LC_LSB:
	in	al, System_Clock_Port	    ; Get LSB of latched value
	mov	ah, al			    ; Move byte into AH temporarily
	IO_Delay
	in	al, System_Clock_Port	    ; Get MSB of latched value
	xchg	ah, al			    ; AX = Latched value
	add	ax, [VTD_Real_Time_Counter]
	cmp	[ebx.VTD_Counter_Value], 0  ; Q: Default counter value?
	je	SHORT VTD_LC_Save_Latch     ;	 Y: Use EAX
					    ;	 N: Do some math
	push	ecx
	push	edx
	movzx	ecx, [ebx.VTD_Counter_Value]
	xor	edx, edx
	idiv	ecx
	mov	eax, edx		    ; EAX = Real count MOD VM counter
	pop	edx
	pop	ecx

VTD_LC_Save_Latch:
	mov	[ebx.VTD_Latch_Value], ax   ; Save latch value
	mov	[ebx.VTD_Latch_State], Latch_LSB  ; Set latch state
VTD_LC_Exit:
	popfd
	ret

EndProc VTD_Latch_Counter


;******************************************************************************
;
;   NAME:
;	VTD_INT
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = IRQ Handle
;	EBX = Handle of current VM
;
;   EXIT:
;
;   USES:   EAX, EBX, EDX, Flags
;
;   CALLS:
;	VTD_Test_And_Configure
;
;------------------------------------------------------------------------------

BeginProc VTD_Micro_Channel_Int, High_Freq

;
;   Special stuff for PS/2 EOI
;
	in	al, PS2_SysCtrlPortB
	or	al, 80h
	IO_Delay
	out	PS2_SysCtrlPortB, al


BeginProc VTD_INT, High_Freq

; If timer ports are not being trapped, detect of the system timer period
; has been increased by reading the current count.  If it's ever larger
; than our timer resolution, someone has changed it.

	cmp	[VTD_Trap_Ports], 0	    ; skip it if ports always trapped
	jnz	SHORT VTD_Int_Period_Okay

	mov	ebx, [VTD_Kbd_Owner]	    ; Only this VM can poke timer ports
	test	ebx, ebx		    ;	without being trapped
	jz	SHORT VTD_Int_Period_Okay

	xor	eax, eax
	out	Sys_Clock_Ctrl_Port, al     ; Latch system timer
	IO_Delay
	in	al, System_Clock_Port	    ; Get LSB of latched value
	movzx	edx, al
	IO_Delay
	in	al, System_Clock_Port	    ; Get MSB of latched value
	mov	dh, al			    ; edx = Latched value

	mov	ecx, [VTD_Lowest_Count]     ; latched value seem too low?
	cmp	edx, ecx
	jb	SHORT VTD_INT_Too_Low

	cmp	edx, [VTD_Timer_Resolution] ; larger than our resolution?
	ja	SHORT VTD_INT_New_Period    ;	Yes
	jmp	SHORT VTD_INT_Period_Okay   ;	No

VTD_INT_Too_Low:
	mov	[VTD_Lowest_Count], edx     ; update lowest seen so far

VTD_INT_New_Period:

	cmp	edx, VTD_Slowest_Possible_Count ; optimization: if count is >
	jbe	SHORT VTD_INT_Not_0		;  our max, consider it = 0000h
	mov	[VTD_Forced_Period], 10000h	;  force VTD_Recalibrate to use
VTD_INT_Not_0:					;  that without wasting time.

IFDEF DEBUG
	push	eax
	mov	eax, [VTD_Timer_Resolution]
	VTD_Out "VM #EBX interval change? #DX (#CX,#AX)"
	pop	eax
ENDIF
	pushfd				; VTD_Recalibrate can burn some
	sti				;   time so enable other interrupts

	call	VTD_Recalibrate 	; check/fix timer resolution
	popfd

VTD_INT_Period_Okay:

	VMMcall Get_Execution_Focus

; Phys EOI the interrupt -- performed after call to VTD_Recalibrate which
; is called with int's enabled.  Waiting on the EOI until after recalibrate
; prevents reentry of timer interrupts.

	mov	eax, [VTD_IRQ_Handle]
	VxDCall VPICD_Phys_EOI			; EOI the physical interrupt

; set a flag to indicate that another timer interrupt has happened. This is 
; necessary for the Get_Real_Time servie.

	or	[VTD_MiscL_Flags],VTD_TIMER_INT_HAPPENED

	mov	esi, [VTD_Timer_Resolution]
	sub	[VTD_Real_Time_Counter], si

; update the actual number of ticks that have been counted down including the
; the current cycle.

	add	Lo_VTD_Num_Ticks,esi		;update low DWORD
	adc	Hi_VTD_Num_Ticks,0		;and the hi DWORD

	mov	edi, [VTD_CB_Offset]

	add	[VTD_Partial_Tick_Counter], si
	jnc	VTD_INT_Alloc_Ticks
	inc	VTD_R0_Num182Ticks
	inc	[VTD_Tick_Count]
	cmp	[VTD_Tick_Count], 1800b0h
	jb	SHORT VTD_INT_Alloc_Background
	mov	[VTD_Tick_Count], 0
	mov	[VTD_Roll_Over], 1

;
;   Allocate timer ticks to all background VMs (and ALWAYS the sytem VM)
;   unless the focus VM is exclusive AND it is the only VM scheduled.  High
;   priority background VMs could be running even if the focus is exclusive.
;
VTD_INT_Alloc_Background:

	test	[VTD_Tick_Count], 1111b
	jnz	SHORT VTD_INT_Alloc_Ticks
	test	[ebx.CB_VM_Status], VMStat_Exclusive
	jz	SHORT VTD_INT_Do_Bkgd_Alloc
	push	eax
	push	ebx
	VMMcall Get_Time_Slice_Info
	cmp	eax, 1
	pop	ebx
	pop	eax
	je	SHORT VTD_INT_Alloc_Ticks

VTD_INT_Do_Bkgd_Alloc:
	mov	esi, ebx
VTD_INT_Bkgd_Alloc_Loop:
	VMMcall Get_Next_VM_Handle
	cmp	ebx, esi
	je	SHORT VTD_INT_Bkgd_Alloc_Done
	cmp	ebx, [VTD_Display_Owner]
	je	SHORT VTD_INT_Bkgd_Alloc_Loop
	cmp	ebx, [VTD_Sys_VM_Handle]
	je	SHORT VTD_INT_Always_Bkgd_Alloc
	test	[ebx.CB_VM_Status], VMStat_TS_Sched
	jz	SHORT VTD_INT_Bkgd_Alloc_Loop

; if the VM has not hooked INT 8 or 1Ch in either V86 or PMode, it is really
; not interested in seeing timer ticks and we should unnecessarily schedule
; timer interrupts for him.

	test	[ebx.edi.VTD_Flags],VTDF_TimerHooked;is this VM interested in the timer ?
	jnz	SHORT VTD_INT_Always_Bkgd_Alloc	    ;interested in timer

	mov	edx, [IdleVMWakeUpMask]
	test	[VTD_Tick_Count], edx
	jnz	SHORT VTD_INT_Bkgd_Alloc_Loop	;not interested in timer

VTD_INT_Always_Bkgd_Alloc:

	cmp	[ebx.edi.VTDCB_Count], VTD_Max_Counter_Val
	jae	SHORT VTD_INT_Bkgd_Alloc_Loop
	add	[ebx.edi.VTDCB_Count], 10000h
	call	VTD_Test_Int_Request
	jmp	SHORT VTD_INT_Bkgd_Alloc_Loop

VTD_INT_Bkgd_Alloc_Done:
	mov	esi, [VTD_Timer_Resolution]

VTD_INT_Alloc_Ticks:				; ebx = exec focus VM handle

	mov	ecx, [ebx.edi.VTDCB_Count]
	add	ecx, esi
	cmp	ecx, VTD_Max_Counter_Val	; Q: Focus time overflow?
	ja	SHORT VTD_Give_To_Cur_VM	;    Y: Give to current VM

	Test	[ebx.CB_VM_Status], VMStat_Idle ;Q: Focus idle?
	jnz	SHORT VTD_Give_To_Focus_VM	;   Y: go ahead and give tick
						;	 to wake it up again

; if the execution focus VM is not interested in seeing timer ticks, we should
; not unnecessarily try to force a tick into him, but rather give it to the
; current VM.

	test	[ebx.edi.VTD_Flags],VTDF_TimerHooked;is this VM interested in the timer ?
	jnz	SHORT VTD_Give_To_Focus_VM	;yes, give it to it

; if it is time for a wakeup call, as decided by SYSTEM.INI variable 
; IdleVMWakeUpTime, we must simulate a timer interrupt.	The constant in
; the following instruction will be patched up at run time.

	mov	edx, [IdleVMWakeUpMask]
	test	[VTD_Tick_Count], edx
	jnz	SHORT VTD_Give_To_Cur_VM	;not time to wake up

VTD_Give_To_Focus_VM:

	mov	[ebx.edi.VTDCB_Count], ecx	;    N: Give to focus
	call	VTD_Test_Int_Request
	jmp	SHORT VTD_Give_Disp_Owner_Time

VTD_Give_To_Cur_VM:

	VMMcall Get_Cur_VM_Handle
	add	[ebx.edi.VTDCB_Count], esi
	call	VTD_Test_Int_Request

; leave EBX having the handle of the current VM. We want to make sure that
; we do not give any VM an interrupt twice.


VTD_Give_Disp_Owner_Time:
	cmp	ebx, [VTD_Display_Owner]
	je	SHORT VTD_Update_Time
	mov	ebx, [VTD_Display_Owner]
	mov	ecx, [ebx.edi.VTDCB_Count]
	add	ecx, esi
	cmp	ecx, VTD_Max_Counter_Val	; Q: Dsp focus time overflow?
	ja	SHORT VTD_Update_Time		;    Y: we're done

; if the display focus VM is not interested in seeing timer ticks, we should
; not unnecessarily try to force a tick into him.

	test	[ebx.edi.VTD_Flags],VTDF_TimerHooked  ;is this VM interested in the timer ?
	jnz	SHORT VTD_Give_To_Display_Focus_VM    ;yes, give it to it

; if it is time for a wakeup call, as decided by SYSTEM.INI variable 
; IdleVMWakeUpTime, we must simulate a timer interrupt.	The constant in
; the following instruction will be patched up at run time.

	mov	edx, [IdleVMWakeUpMask]
	test	[VTD_Tick_Count], edx
	jnz	SHORT VTD_Update_Time		    ;not time to wake up

VTD_Give_To_Display_Focus_VM:

	mov	[ebx.edi.VTDCB_Count], ecx
	call	VTD_Test_Int_Request

VTD_Update_Time:
	mov	ecx, [VTD_Per_Tick_Mil_Sec]
	sub	ecx, [VTD_Last_Ms_Count]
	jle	SHORT VTD_INT_Tick_Rollover
	mov	[VTD_Last_Ms_Count], 0
	VMMjmp	Update_System_Clock

VTD_INT_Tick_Rollover:
	neg	ecx
	mov	[VTD_Last_Ms_Count], ecx
	ret

EndProc VTD_INT

EndProc VTD_Micro_Channel_Int



;******************************************************************************
;
;   VTD_Critical_Int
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

BeginProc VTD_Critical_Int, High_Freq

	mov	esi,Addr_VTD_V86_Num182Ticks
	xor	ecx,ecx
	xchg	ecx,VTD_R0_Num182Ticks
	Begin_Touch_1st_Meg
	add	[esi],ecx
	End_Touch_1st_Meg

	add	ebx, [VTD_CB_Offset]		; EBX -> Per VM data

;   Want to know if recalibration happens during VM's Int 8 processing

	and	[ebx.VTD_Flags], NOT VTDF_Recalibrated
	and	[ebx.VTD_Flags2], NOT VTDF2_Reached_Hook

	bts	[ebx.VTD_Flags], VTDF_In_Crit_Bit
	jc	SHORT VTD_CI_Exit

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMjmp	Begin_Critical_Section

VTD_CI_Exit:
	ret

EndProc VTD_Critical_Int
;******************************************************************************
;
;   VTD_Virt_Int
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

BeginProc VTD_Virt_Int, High_Freq

	mov	esi,Addr_VTD_V86_Num182Ticks
	xor	ecx,ecx
	xchg	ecx,VTD_R0_Num182Ticks
	Begin_Touch_1st_Meg
	add	[esi],ecx
	End_Touch_1st_Meg

;   Want to know if recalibration happens during VM's Int 8 processing

	mov	ecx, [VTD_CB_Offset]
	and	[ebx+ecx.VTD_Flags], NOT VTDF_Recalibrated
	and	[ebx+ecx.VTD_Flags2], NOT VTDF2_Reached_Hook

	ret

EndProc VTD_Virt_Int

;******************************************************************************
;
;   NAME:
;	VTD_EOI
;
;   DESCRIPTION:
;	This procedure will be called when a VM EOIs the timer interrupt.
;	It will clear the virtual interrupt request even if more timer
;	interrupts are pending for the VM (they will be requested at the
;	IRET).
;
;   ENTRY:
;	EAX = IRQ Handle
;	EBX = Handle of VM doing EOI
;
;   USES:
;      EAX, EBX, ESI, Flags
;
;------------------------------------------------------------------------------

BeginProc VTD_EOI, High_Freq

	VxDCall VPICD_Clear_Int_Request 	; Clear the int request
	mov	esi, [ebx.CB_Client_Pointer]	; ESI -> Client Register
	add	ebx, [VTD_CB_Offset]		; EBX -> Per VM data

	bt	[esi.Client_EFlags], VM_bit	; V86 mode?
	jnc	SHORT VTD_EOI_Skip_Hook
	movzx	edx, [esi.Client_CS]
	cmp	edx, 0A000h			; In adapter region?
	jae	SHORT VTD_EOI_At_Hook
	cmp	edx, [VTD_First_V86_Segment]	; In low global code?
	jae	SHORT VTD_EOI_Skip_Hook
%OUT this code assumes no timer hook in a local UMB

VTD_EOI_At_Hook:
	or	[ebx.VTD_Flags2], VTDF2_Reached_Hook   ; Must have reached hook
VTD_EOI_Skip_Hook:

	mov	edx, 10000h
	movzx	ecx, [ebx.VTD_Counter_Value]
	jecxz	SHORT VTD_EOI_Dec_Count
	mov	edx, ecx
VTD_EOI_Dec_Count:
	sub	[ebx.VTDCB_Count], edx
	jge	SHORT VTD_EOI_Exit		; If no underflow exit
	mov	[ebx.VTDCB_Count], 0		; else reset count to 0
VTD_EOI_Exit:
	ret

EndProc VTD_EOI


;******************************************************************************
;
;   VTD_End_Crit_IRET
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

BeginProc VTD_End_Crit_IRET, High_Freq

	mov	ecx, ebx
	add	ecx, [VTD_CB_Offset]		; ECX -> Per VM data
	btr	[ecx.VTD_Flags], VTDF_In_Crit_Bit
	jnc	SHORT VTD_IRET_Common
	VMMcall End_Critical_Section
	jmp	SHORT VTD_IRET_Common

EndProc VTD_End_Crit_IRET



;******************************************************************************
;
;   NAME:
;	VTD_IRET
;
;   DESCRIPTION:
;	If there are more pending interrupts for the current VM then this
;	procedure will set the interrupt reqest.  It also checks for VMs
;	that are eating Int 8 interrupts under the assumption any such
;	software has almost certainly changed the system timer interval.
;
;   ENTRY:
;	EAX = IRQ Handle
;	EBX = Handle of VM to request interrupt for
;
;   USES:
;	ECX, EDX, Flags
;
;------------------------------------------------------------------------------

BeginProc VTD_Test_Int_Request, High_Freq

       VxDcall	VPICD_Get_Status
       test	ecx, VPICD_Stat_IRET_Pending
       jnz	VTD_TIR_Exit

	mov	ecx, ebx
	add	ecx, [VTD_CB_Offset]		; ECX -> Per VM data

	jmp	VTD_TIR_Past_Hook_Check

;
;   Normal IRETs enter here
;
	 PUBLIC VTD_IRET
VTD_IRET LABEL	NEAR

	mov	ecx, ebx
	add	ecx, [VTD_CB_Offset]		; ECX -> Per VM data

;
;   IRETS from ints that were in critical sections enter here
;
VTD_IRET_Common LABEL NEAR

	btr	[VTD_Miscl_Flags], VTD_SYNC_TIME_REQ_Bit ; update time if fast
	jnc	SHORT VTD_TIR_Time_Okay 		 ;   int period was in
	call	VTD_Check_Time				 ;   effect.

VTD_TIR_Time_Okay:
	btr	[ecx.VTD_Flags], VTDF_Recalibrated_Bit	; recalc during VM's
	jc	SHORT VTD_TIR_Already_Recalibrated	;   int processing?

;   Check to see if this VM is eating Int 8 interrupts--if so they have
;   likely messed with the system timer interval.

	test	[ecx.VTD_Flags], VTDF_Eating_Int_8  ; Is this VM known to
	jnz	SHORT VTD_TIR_Known_Trouble_Maker   ;	be eating Int 8's?

	test	[ecx.VTD_Flags2], VTDF2_Reached_Hook ; No, did int make it to
	jnz	DEBFAR VTD_TIR_Past_Hook_Check	     ;	 our global hook?

;   This VM has started eating Int 8's--recalibrate the timer so we calculate
;   correct time.

	VTD_Out "VM #EBX now eating Int 08!"

	or	[ecx.VTD_Flags], VTDF_Eating_Int_8	; For future reference
	mov	word ptr [ecx.VTD_Eat_Int_8_Cur], 1	; Cur = 1, Last = 0
	.errnz	(VTD_Eat_Int_8_Last-VTD_Eat_Int_8_Cur-1)

VTD_TIR_Recalibrate:

	cmp	[VTD_Trap_Ports], 0		; VM can't mess up timer if
	jnz	SHORT VTD_TIR_Past_Hook_Check	;   port trapping on

	pushfd					; VTD_Recalibrate burns some
	sti					;   time so enable interrupts
	call	VTD_Recalibrate
	popfd
	jmp	SHORT VTD_TIR_Past_Hook_Check

;   Recalibration occured during VM's int rpocessing--zero eating counters
;   so new eat count gets determined.

VTD_TIR_Already_Recalibrated:

	mov	word ptr [ecx.VTD_Eat_Int_8_Cur], 0	; Cur = 0, Last = 0
	.errnz	(VTD_Eat_Int_8_Last-VTD_Eat_Int_8_Cur-1)
	jmp	SHORT VTD_TIR_Past_Hook_Check


;   This VM has been eating Int 08's.  Determine the number of consecutive
;   interrupts eaten.  If this changes, the VM may have changed the timer
;   interval again.

VTD_TIR_Known_Trouble_Maker:

	test	[ecx.VTD_Flags2], VTDF2_Reached_Hook	; Did int make it to
	jz	SHORT VTD_TIR_Ate_Another		;   our global hook?

	xor	edx, edx			; Yes, get & clear current
	xchg	[ecx.VTD_Eat_Int_8_Cur], dl	;   eat count
	mov	dh, dl
	xchg	[ecx.VTD_Eat_Int_8_Last], dl	; Last = current
	test	edx, edx			; If (last == cur == 0) then
	jz	SHORT VTD_TIR_Not_Eating	;   VM isn't eating Int 08's
	test	dl, dl				; First time?
	jz	SHORT VTD_TIR_Past_Hook_Check	;   Yes, nothing to check yet
	cmp	dh, dl				; Last == current?
	jz	SHORT VTD_TIR_Past_Hook_Check	;   Yup, interval not changed

	VTD_Out "VM #EBX changed interval (cur/last=#DX)"

	mov	word ptr [ecx.VTD_Eat_Int_8_Cur], 0	; Cur = 0, Last = 0
	.errnz	(VTD_Eat_Int_8_Last-VTD_Eat_Int_8_Cur-1)
	jmp	SHORT VTD_TIR_Recalibrate

VTD_TIR_Not_Eating:

	VTD_Out "VM #EBX no longer eating Int 08"

	xchg	ebx, ecx
	call	VTD_Clear_Special_Period
	xchg	ebx, ecx
	and	[ecx.VTD_Flags], NOT VTDF_Eating_Int_8
	jmp	SHORT VTD_TIR_Past_Hook_Check

VTD_TIR_Ate_Another:

	inc	[ecx.VTD_Eat_Int_8_Cur] 	; VM ate another Int 8


; Determine if another interrupt should be reflected into the VM

VTD_TIR_Past_Hook_Check:
	mov	edx, [ecx.VTDCB_Count]
	.ERRNZ VTD_Max_Counter_Val - 1FFFFh
	and	edx, 1FFFFh
	mov	[ecx.VTDCB_Count], edx
	movzx	ecx, [ecx.VTD_Counter_Value]
	jecxz	SHORT VTD_TIR_Full_Tick
	cmp	edx, ecx
	jge	SHORT VTD_TIR_Set_Request
VTD_TIR_Exit:
	ret

VTD_TIR_Full_Tick:
	cmp	edx, 10000h
	jb	VTD_TIR_Exit

VTD_TIR_Set_Request:
	VxDjmp	VPICD_Set_Int_Request

VTD_Test_Int_Request ENDP



;******************************************************************************
;
;   VTD_Int_1C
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

BeginProc VTD_Int_1C, High_Freq

	Begin_Touch_1st_Meg
	mov	eax, [VTD_Tick_Count]
	mov	DWORD PTR ds:[BIOS_Tick_Count_Addr], eax
	movzx	ecx, [VTD_Roll_Over]
	mov	BYTE PTR ds:[BIOS_Roll_Over_Addr], cl
	End_Touch_1st_Meg
	jecxz	VTD_1C_Ret
	or	[VTD_Miscl_Flags], VTD_Date_Rollover
VTD_1C_Ret:
	stc
	ret

EndProc VTD_Int_1C


VxD_LOCKED_CODE_ENDS


VxD_CODE_SEG
;******************************************************************************
;			D E B U G G I N G   C O D E
;******************************************************************************

IFDEF DEBUG
;******************************************************************************
;
;   VTD_Debug_Query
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

Dump_Var MACRO Var_Name
IF SIZE Var_Name EQ 4
	mov	eax, [Var_Name]
ELSE
	movzx	eax, [Var_Name]
ENDIF
	Trace_Out "#EAX   &Var_Name"
	ENDM

BeginProc VTD_Debug_Query

	Dump_Var VTD_CB_Offset
	Dump_Var VTD_IRQ_Handle
	Dump_Var VTD_Timer_Resolution
	Dump_Var VTD_Per_Tick_Mil_Sec
	Dump_Var VTD_Lowest_Count
	Dump_Var VTD_Last_Ms_Count
	Dump_Var VTD_Real_Time_Counter
	Dump_Var VTD_Trap_Ports
	Dump_Var VTD_Recalibrated
	Dump_Var VTD_Recal_Failed

;   Dump the status for every VM

	VMMcall Get_Cur_VM_Handle
VTD_Debug_VM_Loop:
	Trace_Out " "
	push	ebx
	call	VTD_Dump_VM_Info
	pop	ebx
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT VTD_Debug_Exit
	Trace_Out "[more]", x
	VMMcall In_Debug_Chr
	jnz	VTD_Debug_VM_Loop

VTD_Debug_Exit:

	ret

EndProc VTD_Debug_Query

BeginProc VTD_Dump_VM_Info

	Trace_Out "Status for VM #EBX, Flags ",/noeol
	add	ebx, [VTD_CB_Offset]
	mov	al, [ebx.VTD_Flags]
	mov	cl, [ebx.VTD_Flags2]
	Trace_Out "#AL, Flags2 #CL"

	.errnz	(VTD_Eat_Int_8_Last - VTD_Eat_Int_8_Cur - 1)
	mov	eax, [ebx.VTDCB_Count]
	movzx	ecx, [ebx.VTD_Counter_Value]
	movzx	edx, [ebx.VTD_Special_Period]
	Trace_Out "  Count              = #EAX"
	Trace_Out "  Counter_Value      = #CX"
	Trace_Out "  Special_Period     = #DX"
	movzx	eax, [ebx.VTD_Suspend_Period]
	movzx	ecx, [ebx.VTD_New_Period]
	Trace_Out "  Suspend_Period     = #AX"
	Trace_Out "  New_Period         = #CX"
	mov	al, [ebx.VTD_Eat_Int_8_Cur]
	mov	cl, [ebx.VTD_Eat_Int_8_Last]
	Trace_Out "  Eat_Int_8_Cur/Last = #AL/#CL"

	ret

EndProc VTD_Dump_VM_Info

ENDIF

VxD_CODE_ENDS


;******************************************************************************
;==============================================================================
;------------------------------------------------------------------------------
IFDEF NeverUseThisCode

IFDEF TimeoutTest
	Trace_out "Time-out test! -- Remove it!"
	mov	eax, 2000
	mov	esi, OFFSET32 Time_Out_Test
	call	Set_Global_Time_Out
ENDIF

IFDEF TimerTest
VxD_DATA_SEG
TimeTestTable dd 1000 dup (?)
VxD_DATA_ENDS
TimerTest:
	sti
	int 1
	xor	eax, eax
	xor	ecx, ecx
OuterLoop:
	xor	esi, esi
	mov	ebx, eax
InnerLoop:
	VMMcall Get_System_Time
	cmp	eax, ebx
	jne	SHORT Changed
	inc	esi
	jmp	InnerLoop
Changed:
	mov	WORD PTR TimeTestTable[ecx*8], ax
	mov	TimeTestTable[ecx*8][4], esi
	cli
	push	eax
	in	al, 40h
	mov	ah, al
	in	al, 40h
	xchg	al, ah
	mov	WORD PTR TimeTestTable[ecx*8][2], ax
	pop	eax
	sti
	inc	ecx
	cmp	ecx, 500
	jb	OuterLoop

	xor	ecx, ecx
PrintLoop:
	mov	ax, WORD PTR TimeTestTable[ecx*8]
	mov	dx, WORD PTR TimeTestTable[ecx*8][2]
	mov	ebx, TimeTestTable[ecx*8][4]
	Trace_Out "#CX:  #AX #DX #EBX"
	inc	ecx
	cmp	ecx, 500
	jb	PrintLoop

	int 1
	jmp	TimerTest

ENDIF

IFDEF TimeOutTest

BeginProc Time_Out_Test

   ;;;	   Debug_Out "Time-out #ECX"
   ;;;	   inc	   edx
	VMMCall Get_System_Time
	Trace_Out "The current time = #EAX"
	xor	edx, edx
	mov	ecx, 1000
	idiv	ecx
	Trace_Out "Seconds = #EAX, Ms = #DX"
	Trace_Out "----------------------------------------------------------------------------"

	mov	eax, 500
	mov	esi, OFFSET32 Time_Out_Test
	CallRet Set_Global_Time_Out

EndProc Time_Out_Test

ENDIF



ENDIF



        end
