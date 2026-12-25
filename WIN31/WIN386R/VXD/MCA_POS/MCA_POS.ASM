PAGE 58,132
;******************************************************************************
TITLE mca_pos.asm -
;******************************************************************************
;
;   Copyright (C) MICROSOFT Corp., . All rights reserved.1989
;
;   Title:	mca_pos.asm - MCA POS management
;
;   Version:	1.00
;
;   Date:	12-Oct-1989
;
;   Author:	RJW
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   12-Oct-1989 RJW Moved MCA POS routines from SCSI.ASM. All comments and
;		    dsign stolen from Aaron. This device will be unnecessary
;		    when the services are incorporated into EBIOS.386
;
;==============================================================================

;==============================================================================
;
;   DESCRIPTION:
;
;	This device provides services for management of the MCA Adapter POS
;	byte information.
;
;	Provide for virtualization of POS information so that VxDs can:
;
;	    Prevent V86 code from detecting that the adapter is present
;
;	    Fool V86 mode code into thinking that a different adapter
;	    is present
;
;	    Allow VxDs to assign a slot to the VxD so that other VxDs can
;	    detect that someone has already claimed responsibility for the
;	    adapter.
;
;	POS manipulation code only exists in one area instead of being
;	duplicated in multiple VxDs.
;
;   POS:
;
;	The following info. is from the PS/2 HW tech. ref. It is not
;	guaranteed to apply to a non-PS/2 MCA machine
;
;	POS eliminates the need for switches from the system board and
;	adapters on MCA machies by replacing their function with
;	programmable registers.
;
;	On all known PS/2 MCA machines, the adapter and the system board setup
;	functions all share the same IO address space (0100H - 0107H). Adapter
;	setup functions respond to these IO addresses only when their unique
;	setup signal is active. The Adapter enable/setup state and the system
;	board enable/setup state are controlled by the Adapter Enable/Setup
;	register (096H) and the System Board Enable/Setup register (094H)
;	respectively. If an adapter and the system board are in setup mode at
;	the same time, contention will occur and physical damage can occur.
;
;	Adapter Enable/Setup Register (096H)
;
;	bit 7	 channel reset	    when set, this bit activates the channel
;				    reset signal to ALL adapters
;
;	bit 3	 card setup enable  when set, this bit enables the -card setup
;				    signal selected by bits 2-0
;
;	bit 2-0  channel select     these bits are the address bits for the
;				    card setup signal.
;
;	During adapter setup, bit 3 in the Adapter Enable/Setup register must
;	be set to 1. Bits 5 and 7 in the System Board Enable/Setup register
;	must be set to avoid driving a setup signal to the video subsystem or
;	a system board function
;
;	System Board Enable/Setup Register (094H)
;
;	bit 7	enable/-setup system board functions
;	bit 5	enable/-setup video subsystem
;
;	Card Selected Feedback Register (091H)
;
;	When an adapter is addressed, it responds by setting the -card selected
;	feedback signal to active. The signal is latched and can be read
;	from bit 0 of the CSF register
;
;	After setup op's are complete, the Adapter Enable/Setup register should
;	be set to 00H and the System Board Enable/Setup register should be set
;	to 0FFH. The channel reset bit in the Adapter Enable/Setup register
;	must be 0 to program the adapters.
;
;   WARNING: The current version of this device may have PS/2 dependencies.
;	     It is not guaranteed to work on any MCA box.
;
;******************************************************************************

    .386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

    .XLIST
    INCLUDE VMM.Inc
    INCLUDE Debug.Inc
    INCLUDE SYSINFO.INC
    Create_MCA_POS_Service_Table   EQU	   TRUE
    INCLUDE MCA_POS.inc
    .LIST

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device MCA_POS, 3, 0, MCA_POS_Control, MCA_POS_Device_ID, \
                       MCA_POS_Init_Order


;******************************************************************************
;				 E Q U A T E S
;******************************************************************************


;   POS REGISTERS AND POS BIOS EQUATES


Max_Adapter		    EQU 8		; max of 8 adapters

POS_BASE_PORT		    EQU 100H		; base location of POS registers
						; for selected adapter on a PS/2

ADAPTER_SETUP_PORT	    EQU 096H		; adapter select and
						; setup/enable port on PS/2

SYSTEM_SETUP_PORT	    EQU 094H		; system board select and
						; setup/enable port on PS/2

CARD_SELECT_FEEDBACK_PORT   EQU 091H		; card selected feedback port
						; on a PS/2. CUrrently, I
						; don't use this port - I just
						; query until Max_Adapter

CARD_SETUP_ENABLE_BIT	    EQU 3H		; if this bit of the adapter
						; setup port is set, the
						; adapter is put in setup mode

CARD_SELECTED_BIT	    EQU 0H		; if this bit of the CSF reg. is
						; set, there is an adapter in
						; the addressed slot.

ADAPTER_SETUP_MASK	    EQU 00001000B	; setup bit

CHANNEL_SELECT_MASK	    EQU 00000111B


;******************************************************************************
;			     S T R U C T U R E S
;******************************************************************************

;******************************************************************************
;			   F L A G   E Q U A T E S
;******************************************************************************

OUT_OF_RANGE_ERR	    EQU 01H

;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VxD_IDATA_SEG

Begin_VxD_IO_Table  MCA_POS_IO_Table
	VxD_IO	94h,  MCA_POS_IO_System
	VxD_IO	96h,  MCA_POS_IO_Adapter
	VxD_IO	100h, MCA_POS_IO
	VxD_IO	101h, MCA_POS_IO
	VxD_IO	102h, MCA_POS_IO
	VxD_IO	103h, MCA_POS_IO
	VxD_IO	104h, MCA_POS_IO
	VxD_IO	105h, MCA_POS_IO
	VxD_IO	106h, MCA_POS_IO
	VxD_IO	107h, MCA_POS_IO
End_VxD_IO_Table    MCA_POS_IO_Table

VxD_IDATA_ENDS

VxD_DATA_SEG

IO_Proc_Table dd Max_Adapter dup (OFFSET32 Default_IO_Trap)
IO_Ref_Table  dd Max_Adapter dup (0)

Current_Adapter db 0

Adapter_Select	db 0

Services_Inited db 0

VxD_DATA_ENDS


VxD_LOCKED_DATA_SEG

VxD_LOCKED_DATA_ENDS



;******************************************************************************
;	       D E V I C E   C O N T R O L   P R O C E D U R E
;******************************************************************************

VxD_LOCKED_CODE_SEG

;*****************************************************************************
; 
; MCA_POS_Control
;
; DESCRIPTION: This is the MCA POS device's control procedure.
; 
; ENTRY:
;    EAX:  Control call ID
;    EBP:  Pointer to client register structure
; 
; EXIT:
;   FLAGS:
;     Carry Clear: Control call succeeded
;     Carry Set:   Control call failed
;
; USES:
;    FLAGS EAX EBX ECX EDX ESI EDI
; 
;*****************************************************************************

BeginProc MCA_POS_Control

	Control_Dispatch Sys_Critical_Init, MCA_POS_Sys_Critical_Init

IFDEF DEBUG
	Control_Dispatch Debug_Query, MCA_POS_Debug_Query
ENDIF

	clc					; Ignore other control calls
	ret

EndProc MCA_POS_Control

;*****************************************************************************
; MCA_POS_IO_Adapter
;
; DESCRIPTION: Trap access to the MCA POS Adapter Enable/Setup reg
;
; ENTRY:
;    EBX: Current VM handle.
;    ECX: Type of I/O.
;    EDX: Port number.
;    EBP: Pointer to client register structure.
;    EAX/AX/AL: If output then data to be output to port.
;
; EXIT:
;    On input, callback must return data input from port
;    EAX/AX/AL: If input then data input to port.
;
; USES:
;    FLAGS EAX
;*****************************************************************************

BeginProc MCA_POS_IO_Adapter

	Dispatch_Byte_IO Fall_Through, Adapter_Check_Enable_Bit

	in	al, dx				; Read port into AL
	ret

Adapter_Check_Enable_Bit:

	bt	al,CARD_SETUP_ENABLE_BIT	; Q: Card setup being enabled?
	jc	SHORT Adapter_Save_Channel	; Y: save slot number
	mov	Adapter_Select,0		; N: clear Current_Adapter
	jmp	SHORT Adapter_Out_Data

Adapter_Save_Channel:

	push	eax
	mov	Adapter_Select,1
	and	al,CHANNEL_SELECT_MASK
	mov	Current_Adapter,al
	pop	eax

Adapter_Out_Data:

	out	dx, al
	ret

EndProc MCA_POS_IO_Adapter

;*****************************************************************************
; MCA_POS_IO_System
;
; DESCRIPTION: Trap access to the MCA POS System Enable/Setup reg
;
; ENTRY:
;    EBX: current VM handle.
;    ECX: type of I/O.
;    EDX: port number.
;    EBP: Pointer to client register structure.
;    EAX/AX/AL: if output then data to be output to port.
;
; EXIT:
;    On input, callback must return data input from port
;    EAX/AX/AL: If input then data input to port.
;
; USES:
;    FLAGS EAX
;*****************************************************************************

BeginProc MCA_POS_IO_System

	Dispatch_Byte_IO Fall_Through, System_Check

	in	al,  dx 			; Read port into AL
	ret

System_Check:

IFDEF DEBUG
	cmp	al,0FFH
	je	SHORT System_Out_Data
        test    Adapter_Select,1
	jz	SHORT System_Out_Data
Debug_Out   "Warning : System planar in setup at same time as an adapter"
ENDIF

System_Out_Data:

	pop	ebx
	out	dx, al
	ret

EndProc MCA_POS_IO_System


;*****************************************************************************
; MCA_POS_IO
; 
; DESCRIPTION: Callback procedure for access to the MCA POS IO registers
; 
; ENTRY:
;    EBX: current VM handle.
;    ECX: type of I/O.
;    EDX: port number.
;    EBP: Pointer to client register structure.
;    EAX/AX/AL: If output then data output to port.
;
; EXIT:
;    On input, callback must return data input from port
;    EAX/AX/AL: If input then data input to port.
; 
; USES:
;    FLAGS ESI EDI EAX
;*****************************************************************************

BeginProc MCA_POS_IO

        test    Adapter_Select,1
	jz	SHORT Default_POS_IO
        Assert_Cur_VM_Handle ebx
	xor	edi,edi
	movzx	di,Current_Adapter
	mov	esi, IO_Proc_Table[edi*4]
	mov	edi,IO_Ref_Table[edi*4]
	CallRet esi

Default_POS_IO:

        jmp     Default_IO_Trap

EndProc MCA_POS_IO


;*****************************************************************************
; Default_IO_Trap
;
; DESCRIPTION: Handles IO to 100-107H when no other VxD has virtualized the 
;              current slot or when no adapter is selected
;
; ENTRY:
;    EBX: current VM handle.
;    ECX: type of I/O.
;    EDX: port number.
;    EBP: Pointer to client register structure.
;    EAX/AX/AL: if output then data output to port.
;
; EXIT:
;    On input, callback must return data input from port
;    EAX/AX/AL: If input then data input to port.
;
; USES:
;    FLAGS EAX
;*****************************************************************************

BeginProc Default_IO_Trap

        Dispatch_Byte_IO    Fall_Through, Default_Out_Data
	in	al, dx
        ret

Default_Out_Data:

	out	dx, al
        ret

EndProc Default_IO_Trap


VxD_LOCKED_CODE_ENDS

;******************************************************************************
;		    I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
; MCA_POS_Sys_Critical_Init
;
; DESCRIPTION:  Initializes the VxD
;
; ENTRY:
;    EBP | Pointer to client register structure
;
; EXIT:
;    FLAGS:
;       Carry Clear: init succeeded
;       Carry Set:   init failed
;
; USES:
;    FLAGS
;******************************************************************************

BeginProc MCA_POS_Sys_Critical_Init


	cmp	[Services_Inited],0	; Already inited services?
	jne	short MPCIDone		; Yes, nothing to do
	inc	[Services_Inited]	; Flag that services are now OK

	push	ecx
	VMMcall Get_Machine_Info
	jecxz	MPCIDone		; ECX is 0 if not PS/2 or EBIOS
	test	[ecx.SD_feature1], SF1_MicroChnPresent
	jz	SHORT MPCIDone		; if not MCA then don't virt.
	pop	ecx

	Trace_Out "MCA_POS for development use only"

	mov	edi, OFFSET32 MCA_POS_IO_Table
	VMMcall Install_Mult_IO_Handlers
	%OUT Check for errors

MPCIDone:

	clc
	ret

EndProc MCA_POS_Sys_Critical_Init


VxD_ICODE_ENDS


;******************************************************************************
;			      S E R V I C E S
;******************************************************************************

VxD_CODE_SEG
  
BeginDoc
;*****************************************************************************
;
; MCA_POS_Get_Version
; 
; DESCRIPTION:  This service returns the version number of the VxD. Any VxD
;               which calls a MCA_POS service MUST first call this service 
;               to make sure the MCA_POS VxD is loaded and initialized.
;
; ENTRY:
;    None
;
; EXIT:
;    EAX != 0
;	 AH = Major version number
;        AL = Minor version number
;    EAX == 0
;   	 This is not a MCA machine - no other MCA_POS calls should be made
;
; USES:
;    FLAGS, EAX
;*****************************************************************************
EndDoc

BeginProc MCA_POS_Get_Version, Service

	cmp	[Services_Inited],0	; Services Inited
	jne	short MPSrvOK		; Yes, OK to proceed

	Trace_Out "MCA POS initialized from Service"
	pushad
	VMMcall Get_Cur_VM_Handle
	mov	ebp, [ebx.CB_Client_Pointer]
	call MCA_POS_Sys_Critical_Init
	popad

MPSrvOK:

	push	ecx
	VMMcall Get_Machine_Info
	jecxz	Version_NotMCA		 ; ECX is 0 if not PS/2 or EBIOS
	test	[ecx.SD_feature1], SF1_MicroChnPresent
	jz	SHORT Version_NotMCA	 ; no MCA, no service
	pop	ecx

	mov	eax, 300H
	jmp	SHORT Version_Exit

Version_NotMCA:

	pop	ecx
	xor	eax,eax

Version_Exit:

	clc
	ret

EndProc MCA_POS_Get_Version

; MCA adapter routines that are eventually going to be EBIOS services
; but needed now - comments stolen from Aaron

BeginDoc
;*****************************************************************************
; MCA_POS_Get_MCA_Adapter_ID
; 
; DESCRIPTION: Return MCA Adapter IDs by Slot Number
; 
; ENTRY:
;    ECX:  Slot Number (first slot is slot 0).
;
; EXIT:
;    Carry Set - ERROR
;        EAX == 0 Machine is not an MCA Machine.
;        EAX == 1 Input Slot Number is out of range (no more slots).
; 
;    Carry Clear
;        EAX  (low 16 bits) is adapter ID of adapter in this slot. This
;             value is obtained by putting the adapter in setup mode,
;             reading POS[0] and POS[1] bytes, then taking the slot out of
;             setup mode.
;
;        EDX  Port number of BASE port of POS array for this slot.
;             In other words, this is the PORT address of the POS[0] I/O
;             port. This value is used to convert the PORT number that
;             is passed to the Virtualize_MCA_Adapter call-back routine
;             into a 0-based POS byte INDEX. NOTE that different slots MAY
;             return different port numbers (is this true?)
; 
; USES:
;    FLAGS, EAX, EDX
;
; NOTES:
;     This service is used to detect whether a particular adapter is
;     installed. To examine all slots, start calls with ECX = 0 and
;     continue by incrementing ECX on each call until an error is
;     returned. The value returned by an empty slot is TYPICALLY 0FFFFH.
;     This is a characteristic of the MCA implementation and is machine
;     dependent.
;*****************************************************************************
EndDoc

BeginProc MCA_POS_Get_MCA_Adapter_ID, Service

	push	ecx
	VMMcall Get_Machine_Info
	jecxz	Get_ID_NotMCA			; ECX is 0 if not PS/2 or EBIOS
	test	[ecx.SD_feature1], SF1_MicroChnPresent
	jz	SHORT Get_ID_NotMCA		; no MCA, no service
	pop	ecx				; restore slot number to ecx

	pushfd					; paranoia: disable interrupts
	cli					; while cards in setup mode
						; - is this necessary?

; check that the Slot Number in ECX is valid - At a future date Max_Adapter
; should be either fished out of the system.ini or finagled from the machine
; somehow - should check how the bios does this

	cmp	ecx,Max_Adapter
	jae	SHORT Get_ID_RangeError

; enable the system board and put the adapter in slot CL into setup mode

	mov	eax,0FFH
	out	SYSTEM_SETUP_PORT,al		; this selects the adapter and
	mov	al,cl
	or	al,ADAPTER_SETUP_MASK		; set setup bit
	out	ADAPTER_SETUP_PORT,al		; enables its POS registers

; read the adapter ID POS registers - At a future date POS_BASE_PORT
; should be either fished out of the system.ini or finagled from the machine
; somehow

Get_ID_Read_ID:

	xor	eax,eax
	mov	edx,POS_BASE_PORT+1
	in	al, dx
	shl	ax,8
	mov	edx,POS_BASE_PORT
	in	al, dx

; leave system in a known state with everything enabled.

	push	eax
	xor	al,al
	out	ADAPTER_SETUP_PORT,al
	mov	al,0FFH
	out	SYSTEM_SETUP_PORT,al
	pop	eax

	popfd
	clc

Get_ID_Exit:

	ret

Get_ID_RangeError:

	mov    eax,OUT_OF_RANGE_ERR
	popfd
	stc
	jmp Get_ID_Exit

Get_ID_NotMCA:

	xor    eax,eax
	pop    ecx
	stc
	jmp Get_ID_Exit

EndProc MCA_POS_Get_MCA_Adapter_ID

BeginDoc
;*****************************************************************************
; Get_MCA_Adapter_POS
;
; DESCRIPTION:  Return MCA Adapter POS byte information
;
; ENTRY:
;    ECX: Slot Number
;
; EXIT:
;    Carry Set - ERROR
;        EAX = 0  Machine is not an MCA Machine.
;        EAX = 1  Input Slot Number is out of range (no more slots).
;    Carry Clear
;   	 AL: POS[0] (Adapter ID Low)
;        AH: POS[1] (Adapter ID High)
;        BL: POS[2] (Data 1 - Bit 0 is Card Enable)
;        BH: POS[3] (Data 2)
;        CL: POS[4] (Data 3)
;        CH: POS[5] (Data 4 - bit 7 is Channel Check Active, bit 6 is Channel 
                     Check Status)
;        DL: POS[6]  (Subaddress extension Low)
;        DH: POS[7] (Subaddress extension High)
;
; USES:
;    FLAGS, ECX, EAX, EBX, EDX
; 
; NOTES:
;    This call assumes the caller is calling a slolt with an adapter
;    in it. Calling this on an empty slot may yield random results
; 
;    This call assumes the caller KNOWS how the adapter will behave.
;    Some MCA Adapters react strangely when put into setup mode or
;    when the POS bytes are read while the card is active.
;*****************************************************************************
EndDoc

BeginProc MCA_POS_Get_MCA_Adapter_POS,Service

	push	ecx
	VMMcall Get_Machine_Info
	jecxz	Get_POS_NotMCA			; ECX is 0 if not PS/2 or EBIOS
	test	[ecx.SD_feature1], SF1_MicroChnPresent
	jz	SHORT Get_POS_NotMCA		; no mca, no service
	pop	ecx				; restore slot number

	pushfd					; paranoia: disable interrupts
	cli					; while cards in setup mode
						; - is this necessary?

; check that the Slot Number in ECX is valid - At a future date Max_Adapter
; should be either fished out of the system.ini or finagled from the machine
; somehow - should check how the bios does this

	cmp	ecx,Max_Adapter
	jae	SHORT Get_POS_RangeError

; enable the system board and put the adapter in slot CL into setup mode

	mov	eax,0FFH
	out	SYSTEM_SETUP_PORT,al		; this selects the adapter and
	mov	al,cl
	or	al,ADAPTER_SETUP_MASK		; set setup bit
	out	ADAPTER_SETUP_PORT,al		; enables its POS registers

	mov	ecx,4				; loop through POS IO space
	mov	edx,POS_BASE_PORT+7		; a word at a time

Get_POS_Loop:

	in	al,dx
	dec	dx
	shl	ax,8
	in	al,dx
	dec	dx
	push	eax
	loop	Get_POS_Loop

; leave system in a known state with everything enabled.

	xor	al,al
	out	ADAPTER_SETUP_PORT,al
	mov	al,0FFH
	out	SYSTEM_SETUP_PORT,al

	pop	eax				; pop POS 0 and 1
	pop	ebx				; pop POS 2 and 3
	pop	ecx				; pop POS 4 and 5
	pop	edx				; pop POS 6 and 7

	popfd
	clc

Get_POS_Exit:

	ret

Get_POS_RangeError:

	mov    eax,OUT_OF_RANGE_ERR
	popfd
	stc
	jmp Get_POS_Exit

Get_POS_NotMCA:

	xor    eax,eax
	pop    ecx
	stc
	jmp Get_POS_Exit

EndProc MCA_POS_Get_MCA_Adapter_POS

BeginDoc
;*****************************************************************************
; Virtualize_MCA_Adapter
;
; DESCRIPTION: Set up a virtualization for an MCA adapters POS information
;
; ENTRY:
;     ECX  Slot Number.
;     ESI  Virtualization call back procedure. <f POSCallback>.
;     EDX  Reference Data for call back.
;
; EXIT:
;    Carry Set - ERROR
;        EAX = 0 Machine is not an MCA machine.
;        EAX = 1 Input Slot Number is out of range.
;        EAX = 2 Slot is already virtualized.
;        EAX = 3 Insufficient memory to set up virtualization.	
;    Carry Clear
;	 Virtualization of this slots POS information defined.
; 
; NOTES:
;    What you are virtualizing is V86 or PM application attempts to
;    read/write the POS information for the slot. This causes all I/O
;    to the POS ports to call the callback when the adapter in this slot
;    is put into setup mode.
; 
;    The callback is free to do whatever it wants. It can return altered
;    information of any type.
;    It may call Get_MCA_Adapter_POS to read the actual POS
;    information from the adapter.
;
; CALL-BACK:
;     POSCallback | This call back looks just like a normal I/O trapping
;     callback with the addition of the reference data in EDI. The call
;     back is effectively jumped to by the I/O trapping routine for
;     the POS byte when the adapter in the virtualized slot is in
;     setup mode. Port number indicates which POS byte (0-7) is being
;     accessed.
; 
;  EDI:  Reference Data (NOTE Ref. Data is in EDI NOT EDX).
;  EBX:  Current VM Handle.
;  ECX:  Type of I/O.
;  EDX:  Port Number.
;  EBP:  Pointer to Client Register Structure.
;  If output then
;      EAX/AX/AL: If output then Data Output to port.
;  else (input)
;      Call-back must EAX/AX/AL for data input from port
;*****************************************************************************
EndDoc

BeginProc MCA_POS_Virtualize_MCA_Adapter, Service

	pushad

	push	ecx
	VMMcall Get_Machine_Info
	jecxz	Virt_POS_NotMCA 		; ECX is 0 if not PS/2 or EBIOS
	test	[ecx.SD_feature1], SF1_MicroChnPresent
	jz	SHORT Virt_POS_NotMCA		; no mca, no service
	pop	ecx

; check that the Slot Number in ECX is valid - At a future date Max_Adapter
; should be either fished out of the system.ini or finagled from the machine
; somehow - should check how the bios does this

	cmp	ecx,Max_Adapter
	jae	SHORT Virt_POS_RangeError

	cmp	IO_Proc_Table[ecx*4], OFFSET32 Default_IO_Trap	; Q: virtualized?
	jne	SHORT Virt_POS_AlreadyError	;    Y: already virt

	mov	IO_Proc_Table[ecx*4], esi	; Save procedure address
	mov	IO_Ref_Table[ecx*4], edx	; and ref. data

	clc					; Success!

Virt_POS_Exit:

	popad
	ret

Virt_POS_RangeError:

	mov    eax,OUT_OF_RANGE_ERR
	stc
	jmp    Virt_POS_Exit

Virt_POS_NotMCA:

	xor    eax,eax
	pop    ecx
	stc
	jmp    Virt_POS_Exit

Virt_POS_AlreadyError:

	mov    eax,2
	stc
	jmp    Virt_POS_Exit

EndProc MCA_POS_Virtualize_MCA_Adapter


VxD_CODE_ENDS
;******************************************************************************
;		       D E B U G G I N G   C O D E
;******************************************************************************

IFDEF DEBUG

VxD_LOCKED_CODE_SEG

;******************************************************************************
;
; @doc      INTERNAL    MCA_POS     DEBUG ONLY
;
; @asm      MCA_POS_Debug_Query | Debug routine
;
;   @reg      EAX = Debug_Query (equate)
;
; @uses     FLAGS EBX ECX EDX ESI
;
;******************************************************************************

BeginProc MCA_POS_Debug_Query

	Trace_Out "Slot#    Owner       Ref Data"

	mov	ecx, 0				; ECX = LPT #

MCA_DQ_Loop:

	mov	ebx, IO_Proc_Table[ecx*4]
	mov	edx, IO_Ref_Table[ecx*4]
	Trace_Out " #CL     #EBX        #EDX"
	inc	ecx				; Inc counter
	cmp	ecx, Max_Adapter		; Q: End of list?
	jb	MCA_DQ_Loop			;    N: Loop

	Trace_Out " "

MCA_DQ_Exit:

	ret

EndProc MCA_POS_Debug_Query

VxD_LOCKED_CODE_ENDS

ENDIF



	END
