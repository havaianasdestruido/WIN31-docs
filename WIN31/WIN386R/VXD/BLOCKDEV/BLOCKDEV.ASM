PAGE 58,132
;******************************************************************************
TITLE BLOCKDEV.ASM - Block Device Driver support VxD
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	BLOCKDEV.ASM - Block Device Driver support VxD
;
;   Version:	3.10 -- Replaces VHD version 3.00
;
;   Date:	23-Aug-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   23-Aug-1990 RAL Original -- Replaces VHD.386
;   04-Oct-1990 RAL Fixed a few bugs, updated documentation
;   07-Oct-1990 RAL More bug fixes, more documentation updates
;
;==============================================================================


	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE OptTest.Inc
	INCLUDE VPICD.Inc
	INCLUDE VDMAD.Inc
	INCLUDE SysInfo.Inc
	INCLUDE SmartDrv.Inc
	INCLUDE Int13.Inc
	INCLUDE Power.Inc
	.LIST

;******************************************************************************
;	    I N C L U D E   C R E A T E S   S E R V I C E   T A B L E
;******************************************************************************

	Create_BlockDev_Service_Table EQU TRUE

	INCLUDE BlockDev.Inc

	INCLUDE BDLocal.Inc


;******************************************************************************
;	       V I R T U A L   D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device BLOCKDEV, BD_Major_Ver, BD_Minor_Ver, BlockDev_Control, \
		       BlockDev_Device_ID, BlockDev_Init_Order


;******************************************************************************
;		    E X T E R N A L   P R O C E D U R E S
;******************************************************************************

VxD_ICODE_SEG

EXTRN	BlockDev_Device_Init:NEAR
EXTRN	BlockDev_Hook_BIOS_Int_13h:NEAR

VxD_ICODE_ENDS


VxD_CODE_SEG

EXTRN	BlockDev_V86_Int_13h_Chain:NEAR
EXTRN	BlockDev_Int13_BIOS_Hook:NEAR
EXTRN	BlockDev_System_Exit:NEAR

IFDEF DEBUG
EXTRN	BlockDev_Debug_Query:NEAR		; Debug information procedure
ENDIF

VxD_CODE_ENDS



;******************************************************************************
;		    I N I T I A L I Z A T I O N   D A T A
;******************************************************************************

VxD_IDATA_SEG

;
;   String to look for to turn on/off hard disk interrupt virtualization.
;
EXTRN	BD_VHIRQ_String:BYTE

;
;   String used to adjust default DMA buffer size.
;
EXTRN	BD_DMA_Buff_String:BYTE

;
;   Call-back address for Int 13h
;
EXTRN	I13_Call_Back:DWORD

;
;   Temp variable to save reference data
;
BD_Ref_Data	    dd	    ?

;
;   This IRQ descriptor is used to virtualize the hard disk IRQ.
;
BD_IRQ_Descriptor VPICD_IRQ_Descriptor <HD_IRQ_Num,,OFFSET32 BlockDev_Hw_Int, , OFFSET32 BlockDev_Virt_EOI>

;
;   Flag indicates if IRQ has been hooked already
;
BD_IRQ_Hooked	    db	    False

VxD_IDATA_ENDS


;******************************************************************************
;			   L O C K E D	 D A T A
;******************************************************************************

	PUBLIC	BD_IRQ_Handle
	PUBLIC	BD_Orig_V86_Int_15_Vec
	PUBLIC	BD_Dev_List_Head
	PUBLIC	BD_VHDIRQ_On

VxD_DATA_SEG

;
;   The IRQ handle use for communication with VPICD for hard disk interrupts
;
BD_IRQ_Handle	    dd	    0

;
;   Used to restore the V86 Int 15h interrupt vector to it's original value
;
BD_Orig_V86_Int_15_Vec	dd  ?

;
;   Pointer to head of device list
;
BD_Dev_List_Head    dd	    0

;
;   Flag that specifies if VHIRQ handling is turned on
;
BD_VHDIRQ_On	    db	    False

VxD_DATA_ENDS


;******************************************************************************
;	      R E A L	M O D E   I N I T I A L I Z A T I O N
;******************************************************************************

VxD_REAL_INIT_SEG

;
;   DATA FOR REAL MODE INIT CODE
;
SmartDrv_Name		db	SD_DEV_NAME
SmartDrv_Read_Buffer	db	SIZE SD_IOCTL_Read dup (?)


;******************************************************************************
;
;   BlockDev_Real_Mode_Init
;
;   DESCRIPTION:
;	This code attempts to detect wether or not SmartDrv is using
;	double buffering.
;
;   ENTRY:
;	CS, DS, ES = Real mode segment
;	AX = Win386 version number
;	BX = Flags
;	SI = Environment segment (not used)
;
;   EXIT:
;	If this is a duplicate device then
;	    AX = 8001h -- Don't load VxD and don't print warning message
;	else
;	    If not version 3.10 or later of Windows then
;		AX = 0001h -- Don't load VxD and print warning message
;	    else
;		AX = 0 -- Load device driver
;		BX = 0 (no instance data)
;		SI = 0 (no pages to reserve)
;		EDX = Flags (see doc for RF_xxx equates for more info)
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc BlockDev_Real_Mode_Init

;
;   If another BlockDev VxD is loaded then don't load -- Just abort our load
;
	test	bx, Duplicate_From_INT2F OR Duplicate_Device_ID
	jz	SHORT BD_RI_Not_Dup
	mov	ax, Abort_Device_Load + No_Fail_Message
	jmp	SHORT BD_RI_Exit

;
;   Make sure that we're running on Windows/386 version 3.10 or later.
;   If not, abort the load of this device with a warning message.
;
BD_RI_Not_Dup:
	cmp	ax, 030Ah
	jae	SHORT BD_RI_Win_Ver_OK
	mov	ax, Abort_Device_Load
	jmp	SHORT BD_RI_Exit


;------------------------------------------------------------------------------
;
;   Now we need to detect if SmartDrv is installed and double buffering
;   disk I/O.  Open the SmartDrv device driver for IOCTL reads, read
;   the info into a buffer, and check for double buffering enabled.
;
;------------------------------------------------------------------------------

BD_RI_Win_Ver_OK:
	xor	esi, esi			; ESI = Ref data (no flags set)

	mov	ax, 3D00h			; Open file as read-only
	mov	dx, OFFSET SmartDrv_Name	; DS:DX -> File name
	int	21h				; Q: Is it installed?
	jc	SHORT BD_RI_Test_Hook_13	;    N: Load with flag clear
						;    Y: Try to do IOCTL reads
	mov	bx, ax				; BX = File handle
	mov	ax, 4400h			; Get Device Data IOCTL
	int	21h				; Q: Did IOCTL work?
	jc	SHORT BD_RI_Close_File		;    N: Close file & exit
	test	dx, 80h 			;    Y: Q: Is it a device?
	jz	SHORT BD_RI_Close_File		;	   N: Not SmartDrv
						;	   Y: Read IOCTL data
	mov	dx, OFFSET SmartDrv_Read_Buffer ; DS:DX -> Buffer to read into
	mov	cx, SIZE SD_IOCTL_Read		; CX = Size of read
	mov	ax, 4402h			; AX = IOCTL read command
	int	21h				; Q: Did that work?
	jc	SHORT BD_RI_Close_File		;    N: We're screwed!

;
;   SmartDrv responded, now make sure that it's at least version 3 and
;   that double buffering will be enabled
;
	cmp	[SmartDrv_Read_Buffer.SD_IR_Minor_Ver], 3
	jb	SHORT BD_RI_Close_File
	cmp	[SmartDrv_Read_Buffer.SD_IR_Double_Buffer], 0
	je	SHORT BD_RI_Close_File
	or	esi, RF_Double_Buffer

BD_RI_Close_File:
	mov	ah, 3Eh
	int	21h


;------------------------------------------------------------------------------
;
;   Now make sure that we can use Int 2Fh to hook the Int 13h chain behind
;   DOS.  For this test we'll just set the vector to point to a bogus hook
;   that sets carry and returns, then we'll immediately set it back to it's
;   original value.
;
;------------------------------------------------------------------------------

BD_RI_Test_Hook_13:
	push	ds
	push	es

	mov	bx, OFFSET Temp_Bogus_Int13	; ES:BX -> Fake Int 13h hook
	mov	dx, OFFSET Temp_Bogus_Int13	; DS:DX -> Fake Int 13h hook
	mov	ah, 13h 			; Try to hook in behind DOS
	int	2Fh

	mov	ax, ds
	mov	cx, cs
	cmp	ax, cx				; Q: Did call change DS?
	jne	SHORT BD_RI_Int_Hook_Worked	;    Y: The call worked!
	cmp	dx, OFFSET Temp_Bogus_Int13	;    N: Q: Did call change DX?
	je	SHORT BD_RI_Pop_And_Exit	;	   N: Too bad

BD_RI_Int_Hook_Worked:
	mov	ah, 13h 			; Regs are set up so just exec
	int	2Fh				; Int 2Fh again to restore value
	or	esi, RF_DOS_Hook_Works		; Flag that this function works

BD_RI_Pop_And_Exit:
	pop	es
	pop	ds


;
;   OK to load.  At this point, ESI contains the reference data to pass to
;   the protected mode portion of BlockDev.
;
	mov	edx, esi			; Move ref data to edx
	xor	ax, ax				; Indicate load OK
	.ERRNZ Device_Load_OK

;
;   At this point AX contains load flags.  Zero pointers to inicate no
;   instance data or private pages.
;
BD_RI_Exit:
	xor	bx, bx
	xor	si, si
	ret

;------------------------------------------------------------------------------

Temp_Bogus_Int13:
	stc
	retf	2


EndProc BlockDev_Real_Mode_Init



VxD_REAL_INIT_ENDS


;******************************************************************************
;	       D E V I C E   C O N T R O L   P R O C E D U R E
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   BlockDev_Control
;
;   DESCRIPTION:
;	Device control procedure for the BlockDev Virtual Device
;
;   ENTRY:
;	EAX = Control call ID
;
;   EXIT:
;	If carry clear then
;	    Successful
;	else
;	    Control call failed
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc BlockDev_Control

	Control_Dispatch Sys_Critical_Init, BlockDev_Sys_Crit_Init
	Control_Dispatch Device_Init,	    BlockDev_Device_Init
	Control_Dispatch System_Exit,	    BlockDev_System_Exit
	Control_Dispatch Sys_Critical_Exit, <SHORT BlockDev_Sys_Crit_Exit>
	Control_Dispatch Power_Event,	    <SHORT BlockDev_Power_Mgmt>

IFDEF DEBUG
	Control_Dispatch Debug_Query, BlockDev_Debug_Query
ENDIF

	clc
	ret


EndProc BlockDev_Control


VxD_CODE_ENDS

;******************************************************************************
;     V 8 6   M O D E	C O D E   U S E D   B Y   S Y S   C R I T   I N I T
;******************************************************************************


;******************************************************************************
;
;   BlockDev_V86_Int_15_Hook
;
;   DESCRIPTION:
;	This procedure is only used if VirtualHDIRQ handling is enalbed.
;	This code will be copied to V86 mode during Sys_Critical_Init to
;	disable the Int 15h disk multi-tasking hooks.  This is necessary
;	because Compaq BIOSs do pushf/calls to simulate the Int 15h's.
;	It is important to catch all multi-tasking signals so that software
;	that uses them will never see a begin without an end (or an end
;	without a begin).
;
;	Note that this is treated as initialization data so that it can
;	be discarded after initialization is complete.	The code is
;	copied to V86 memory and is only executed in V86 mode.
;
;   ENTRY:
;	In V86 mode from Int 15h.
;	AX = Multiplex
;
;   EXIT:
;	If AH=90h or AH=91h then interrupt is eaten and appropriate parameters
;	are returned, otherwise chain to next Int 15h handler.
;
;   USES:
;	If AH=90h then AH=0, carry flag clear, interrupts enabled
;	If AH=91h then AH=0, flags restored by iret
;	Else chain to next Int 15h handler
;
;==============================================================================

VxD_IDATA_SEG

BlockDev_V86_Int_15_Hook LABEL NEAR
	cmp	ah, 90h
	jb	SHORT VI15_Chain
	je	SHORT VI15_Fix_Flags
	cmp	ah, 91h
	ja	SHORT VI15_Chain
	xor	ah, ah
	iretd
VI15_Fix_Flags:
	xor	ah, ah
	clc
	sti
	retf 2

;
;   The sys critical init code that copies this code fragment into V86
;   memory will patch the address of the original Int 15h vector
;   here to create an immediate far jump instruction.
;
VI15_Chain:
	db	0EAh				; Far JMP instruction
VI15_Chain_Addr dd  ?				; This will be patched

BlockDev_V86_Hook_Size EQU $-BlockDev_V86_Int_15_Hook

VxD_IDATA_ENDS


;******************************************************************************
;		    I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   BlockDev_Sys_Crit_Init
;
;   DESCRIPTION:
;	This procedure initializes the BlockDev VxD.  It will allocate a
;	64K DMA buffer on some machines.
;
;   ENTRY:
;	EBX = System VM handle
;	EDX = Reference data from real mode init code
;
;   EXIT:
;	Carry flag clear to indicate success
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc BlockDev_Sys_Crit_Init

;
;   Save reference data for use later
;
	mov	[BD_Ref_Data], edx

;
;   Get machine information
;
BD_SCI_Get_Machine_Info:
	VMMcall Get_Machine_Info		; Get info

;------------------------------------------------------------------------------
;
;   If double buffering is enabled then we don't need to reserve DMA buffer
;   space.  Otherwise, we will request a 64K DMA buffer for some machine
;   types.  However, we will always allow the user to override the default.
;
;------------------------------------------------------------------------------

	xor	eax, eax			; Assume no DMA buffer needed
	TestMem [BD_Ref_Data], RF_Double_Buffer ; Q: Is double buffering on?
	jnz	SHORT BD_SCI_Test_DMA_Setting	;    Y: No DMA buffer needed
						;    N: Check machine type
	jecxz	SHORT BD_SCI_Test_DMA_Setting	; If no sys config table then OK
	TestMem [ecx.SD_Feature1], <SF1_FD_uses_DMA3 OR SF1_MicroChnPresent>
	jz	SHORT BD_SCI_Test_DMA_Setting	; If not microchanel assume 0
						; else assume need 64K buffer
	mov	eax, 64 			; New default

;
;   Now make sure that the user has not overridden our default value.
;   At this point EAX already contains the default value.
;
BD_SCI_Test_DMA_Setting:
	xor	esi, esi			; Use [386ENH] section
	mov	edi, OFFSET32 BD_DMA_Buff_String; EDI -> String to look for
	VMMcall Get_Profile_Decimal_Int 	; Get Win.Ini entry (if any)
	test	eax, eax			; Q: Is buffer size 0?
	jz	SHORT BD_SCI_Test_VHIRQ 	;    Y: Don't reserve nothin'

;
;   Need to reserve DMA buffer.  Round request up to nearest page size.
;
	add	eax, 3				; Round up by 3K
	shr	eax, 2				; Divide by page size (4K)
	xor	ecx, ecx			; No restrictions on buffer addr
	VxDcall VDMAD_Reserve_Buffer_Space	; Reserve the buffer


;------------------------------------------------------------------------------
;
;   Now test to see if we should turn on Virtual HD IRQ handling.  If so,
;   we need to force the hard disk IRQ virtualization.	We must also turn off
;   the multi tasking hooks so we will hook the Int 15h interrupt chain in V86
;   mode and we will also hook it using the Hook_V86_Int_Chain service.  See
;   the description of BlockDev_V86_Int_15_Hook for more information.
;
;------------------------------------------------------------------------------

BD_SCI_Test_VHIRQ:
	xor	eax, eax			; Assume we don't want VHDIRQ
	cmp	bl, 0Fch			; Q: Is it a PC/AT architecture
	jne	SHORT BD_SCI_Test_Ini_Setting	;    N: Default off
	test	ebx,GMIF_MCA			; MCA bus AT machine?
	jnz	SHORT BD_SCI_Test_Ini_Setting	;    Y: Default off
	dec	eax				;    N: Default = ON

BD_SCI_Test_Ini_Setting:
	xor	esi, esi			; Use [386ENH] section
	mov	edi, OFFSET32 BD_VHIRQ_String	; EDI -> String to look for
	VMMcall Get_Profile_Boolean		; Get Win.Ini entry (if any)
	test	eax, eax			; Q: VHIRQ ON?
	jz	DEBFAR BD_SCI_Hook_Int13	;   NO, is off
	mov	al,'v'				; check debug options
	VMMcall	Get_Debug_Options
	jz	DEBFAR BD_SCI_Hook_Int13	; v == (VirtualHDIRQ = OFF)

BD_SCI_HDIRQ_On:

;
;   VirtualHDIRQ is on!  Hook the hard disk interrupt.
;
	call	BlockDev_Hook_HD_IRQ		; This does the right stuff
IFDEF DEBUG
	jnc	SHORT BD_SCI_Int_Hook_Worked
	Debug_Out "BLOCKDEV ERROR:  Unable to virtualize hard disk IRQ -- VirtualHDIRQ disabled"
	jmp	SHORT BD_SCI_Hook_Int13
BD_SCI_Int_Hook_Worked:
ELSE
	jc	SHORT BD_SCI_Hook_Int13
ENDIF

;
;   Since we were able to hook the interrupt, we'll set the VHDIRQ flag
;
	mov	[BD_VHDIRQ_On], al		; Set flag to true


;
;   Hook Int 15h by calling Hook_V86_Int_Chain AND with code in V86 mode.
;   Allocate some global V86 memory to copy the BlockDev_V86_Int_15_Hook
;   code into, and change the Int 15h vector to point to our hook.
;
	mov	eax, 15h
	mov	esi, OFFSET32 BlockDev_VxD_Int_15_Hook
	VMMcall Hook_V86_Int_Chain

	VMMcall _Allocate_Global_V86_Data_Area, <BlockDev_V86_Hook_Size, 0>
	test	eax, eax
IFDEF DEBUG
	jnz	SHORT BD_SCI_Got_V86_Mem
	Debug_Out "BLOCKDEV ERROR:  Unable to allocate V86 memory for Int 15h hook"
	jmp	SHORT BD_SCI_Hook_Int13
BD_SCI_Got_V86_Mem:
ELSE
	jz	SHORT BD_SCI_Hook_Int13
ENDIF

	Begin_Touch_1st_Meg
	mov	edi, eax			; EDI -> Destination of copy
	shl	eax, 12
	shr	ax, 12				; EAX = Seg:Offset of buffer
	xchg	eax, DWORD PTR ds:[15h*4]	; Set vector/Get old value
	mov	[BD_Orig_V86_Int_15_Vec], eax	; Save this for later
	mov	[VI15_Chain_Addr], eax		; Create a far jmp to chain
	mov	esi, OFFSET32 BlockDev_V86_Int_15_Hook
	mov	ecx, BlockDev_V86_Hook_Size
	cld
	rep movsb				; Copy proc to V86 memory
	End_Touch_1st_Meg


;------------------------------------------------------------------------------
;
;   Hook the Int 13h interrupt chain for all virtual mode interrupts.  Note
;   that this hook is always in front of any real mode interrupt hooks since
;   these interrupts are intercepted by traping the actual Int instruction.
;   Also, allocate a call-back address to use for hooking the BIOS Int 13h
;   chain through the DOS Int 2Fh.
;
;------------------------------------------------------------------------------

BD_SCI_Hook_Int13:
	mov	eax, 13h
	mov	esi, OFFSET32 BlockDev_V86_Int_13h_Chain
	VMMcall Hook_V86_Int_Chain

	TestMem [BD_Ref_Data],RF_DOS_Hook_Works ; Q: Can we hook BIOS int?
	jz	SHORT BD_SCI_Exit		;    N: Don't allocate hook
						;    Y: Alloc call-back for hook
	VxDcall Int13_Get_Version		; Get version and entry point
	test	eax, eax			; Q: Is Int13.386 installed?
	jz	SHORT BD_SCI_Exit		;    N: No need to do this
						;    Y: Get call-back for hook
	mov	esi, OFFSET32 BlockDev_Int13_BIOS_Hook
	VMMcall Allocate_V86_Call_Back		; Allocate the call-back
	mov	[I13_Call_Back], eax		; and save it
	jnc	short BD_SCI_Exit		; Success if no carry flag
	VMMcall Fatal_Memory_Error		; else blow up and die

;
;   That's it!  Return with carry clear to indicate success
;
BD_SCI_Exit:
	clc
	ret

EndProc BlockDev_Sys_Crit_Init


;******************************************************************************
;
;   BlockDev_Hook_HD_IRQ
;
;   DESCRIPTION:
;	This procedure virtualizes the hard disk IRQ.  If the interrupt has
;	already been hooked then this procedure does nothing and returns
;	with carry clear.  Otherwise it calls VPICD to hook the interrupt.
;	This procedure will be called if VirtualHDIRQ=On or if any async
;	block device is installed.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry flag set if unable to hook IRQ
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc BlockDev_Hook_HD_IRQ

	cmp	[BD_IRQ_Hooked], True		; Q: Already virtualized?
	je	SHORT BD_HIRQ_Success		;    Y: We're done!
						;    N: Hook it now
	push	eax
	push	edi

	mov	edi, OFFSET32 BD_IRQ_Descriptor ; EDI -> Descriptor for IRQ
	VxDcall VPICD_Virtualize_IRQ		; Try to hook the interrupt
IFDEF DEBUG
	jnc	SHORT VD_HIRQ_Worked
	Debug_Out "ERROR:  BlockDev could not hook hard disk IRQ"
VD_HIRQ_Worked:
ENDIF
	jc	SHORT BD_HIRQ_Pop_And_Exit	; Skip if it didn't work
	mov	[BD_IRQ_Handle], eax		; Else save handle
	mov	[BD_IRQ_Hooked], True		; And remember we did this
BD_HIRQ_Pop_And_Exit:
	pop	edi
	pop	eax
	ret

BD_HIRQ_Success:
	clc
	ret

EndProc BlockDev_Hook_HD_IRQ

VxD_ICODE_ENDS


;******************************************************************************
;	       D E V I C E   C O N T R O L   H A N D L E R S
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   BlockDev_Sys_Crit_Exit
;
;   DESCRIPTION:
;	This procedure restores the Int 15h vector to its original value if
;	VirtualHDIRQ was enabled.
;
;   ENTRY:
;	EBX = System VM handle (not used)
;
;   EXIT:
;	Carry clear to indicate success
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc BlockDev_Sys_Crit_Exit

	cmp	[BD_VHDIRQ_On], False		; Q: Is VHDIRQ off?
	je	SHORT BD_SCE_Exit		;    Y: We're done
						;    N: Restore orig Int 15h
	mov	eax, [BD_Orig_V86_Int_15_Vec]	; EAX = Original Int 15h vector
	Begin_Touch_1st_Meg
	mov	DWORD PTR ds:[15h*4], eax	; Slam it in the int table
	End_Touch_1st_Meg

BD_SCE_Exit:
	clc					; Success
	ret

EndProc BlockDev_Sys_Crit_Exit


;******************************************************************************
;
;   BlockDev_Power_Mgmt
;
;   DESCRIPTION:
;	This system control handler will refuse the PWR_SUSPENDREQUEST
;	control call if any block device that is using serialized commands
;	has a command in progress.
;
;   ENTRY:
;	EBX = NULL
;	ESI = PWR_xxx notification value
;	EDI = Pointer to DWORD return value
;
;   EXIT:
;	If any block device is executing a command then
;	    Dword at [EDI] will have PWR_FAIL set
;	Carry flag always clear
;
;   USES:
;
;==============================================================================

BeginProc BlockDev_Power_Mgmt

	cmp	esi, PWR_SUSPENDREQUEST
	jne	SHORT BD_PM_Exit

	mov	ecx, [BD_Dev_List_Head] 	; ECX = Ptr to first BDD

BD_PM_Loop:
	jecxz	BD_PM_Exit
	TestMem [ecx.BDD_Flags], BDF_Serial_Cmd ; Q: Commands serialized?
	jz	SHORT BD_PM_Try_Next		;    N: Keep looking
	cmp	[ecx.BDP_Current_Command], 0
	je	SHORT BD_PM_Try_Next
	or	DWORD PTR [edi], PWR_FAIL
	jmp	SHORT BD_PM_Exit

BD_PM_Try_Next:
	mov	ecx, [ecx.BDD_Next]		; ECX -> Next BDD in list
	jmp	BD_PM_Loop

BD_PM_Exit:
	clc
	ret

EndProc BlockDev_Power_Mgmt


;******************************************************************************
;			     S E R V I C E S
;******************************************************************************

BeginDoc
;******************************************************************************
;
;   BlockDev_Get_Version
;
;   DESCRIPTION:
;	This procedure returns the version number for the BlockDev virtual
;	device as well as a dword of flags.
;
;   ENTRY:
;	No parameters
;
;   EXIT:
;	EAX = Version number
;	ECX = Flags
;	      Bit 0 = 0 -- Reserved, must be 0 for compatibility with 3.00
;	      All other bits currently reserved and will be 0
;
;   USES:
;	EAX, ECX
;
;==============================================================================
EndDoc

BeginProc BlockDev_Get_Version, Service

	mov	eax, BD_Major_Ver*100h+BD_Minor_Ver
	xor	ecx, ecx
	ret

EndProc BlockDev_Get_Version


VxD_CODE_ENDS


VxD_ICODE_SEG
BeginDoc
;******************************************************************************
;
;   BlockDev_Register_Device (INITIALIZATION ONLY)
;
;   DESCRIPTION:
;	Block device VxDs call this service to register their presence,
;	usually during the Sys_Critical_Init phase of device initialization.
;
;   ENTRY:
;	EDI -> Block Device Descriptor structure
;
;   EXIT:
;	If carry flag is clear then
;	    Success -- Block Device registered
;	else
;	    Error:  Duplicate Int 13h drive, Int 13h VxD not installed, or
;
;   USES:
;
;==============================================================================
EndDoc

BeginProc BlockDev_Register_Device, Service

	pushad

	mov	eax, edi			; EAX -> This BDD
	xchg	eax, [BD_Dev_List_Head] 	; Get old head/Set new one
	mov	[edi.BDD_Next], eax		; Set next ptr in BDD

	push	edi
	lea	edi, [edi.BDD_Reserved_BlockDev]
	mov	ecx, BD_Priv_Data_Size/4
	xor	eax, eax
	cld
	rep stosd
	pop	edi

;------------------------------------------------------------------------------
;
;   If this block device uses the standard hard disk interrupt then make
;   sure the IRQ is hooked.  If it can't be hooked then don't install this
;   device and return an error.
;
;------------------------------------------------------------------------------

	cmp	[edi.BDD_Hw_Int_Proc], 0
	je	SHORT BD_RD_Test_Int13
	call	BlockDev_Hook_HD_IRQ
	jc	SHORT BD_RD_Cant_Init

;------------------------------------------------------------------------------
;
;   We got the IRQ virtualized.  Now we need to tell VPICD that the interrupt
;   should be automatically masked when instance data is being swapped.  This
;   allows block devices to safely transfer data into instance pages at
;   interrupt time.
;
;------------------------------------------------------------------------------

	mov	eax, [BD_IRQ_Handle]
	VxDcall VPICD_Auto_Mask_At_Inst_Swap

;------------------------------------------------------------------------------
;
;   If this block device is an Int 13h drive then the Int 13h BIOS hooking
;   device must be installed and able to work with the device.	Call the
;   Int 13h VxD get version service to make sure it's installed and then
;   call it's Device_Registered service to notify it of the new FastDisk.
;   Hook the Int 13h interrupt chain if necessary (and possible).
;
;------------------------------------------------------------------------------

BD_RD_Test_Int13:
	TestMem [edi.BDD_Flags],BDF_Int13_Drive ; Q: Is this an Int 13h drive?
	jz	SHORT BD_RD_Exit		;    N: Done

	VxDcall Int13_Get_Version		; Returns version 0 if not here
	test	eax, eax			; Q: Is the Int 13h VxD around?
	jz	SHORT BD_RD_Cant_Init		;    N: Return error
						;    Y: Inform it of new VxD
	VxDcall Int13_Device_Registered 	; Q: Does Int 13h VxD like it?
	jc	SHORT BD_RD_Cant_Init		;    N: Return error
						;    Y: We're happy
	call	BlockDev_Hook_BIOS_Int_13h	; Hook the Int 13h chain

BD_RD_Exit:
	clc					; Success!
	popad
	ret

;------------------------------------------------------------------------------
;
;   For some reason we could not initialize this block device driver.
;   Remove it from the device list and return with carry set to indicate an
;   error.
;
;------------------------------------------------------------------------------

BD_RD_Cant_Init:
	Debug_Out "ERROR:  Unable to intialize block device #EDI"
	mov	eax, [edi.BDD_Next]
	mov	[BD_Dev_List_Head], eax
	stc
	popad
	ret

EndProc BlockDev_Register_Device


BeginDoc
;******************************************************************************
;
;   BlockDev_Find_Int13_Drive (INITIALIZATION ONLY)
;
;   DESCRIPTION:
;	This service will return a pointer to the Block Device Descriptor
;	for a specified Int 13h drive.
;
;   ENTRY:
;	AL = Int 13h drive number to locate
;
;   EXIT:
;	If carry flag is clear then
;	    EDI -> Block Device Descriptor for specified Int 13h drive
;	else
;	    Error:  Int 13h block device driver not installed
;
;   USES:
;	EDI, Flags
;
;==============================================================================
EndDoc

BeginProc BlockDev_Find_Int13_Drive, Service

	mov	edi, [BD_Dev_List_Head] 	; EDI = Ptr to first BDD

BD_F13_Find_Drive_Loop:
	test	edi, edi			; Q: Any more devices?
	jz	SHORT BD_F13_Error		;    N: Not found
	TestMem [edi.BDD_Flags], BDF_Int13_Drive; Q: Is this an Int 13h drive?
	jz	SHORT BD_F13_Try_Next		;    N: Keep looking
	cmp	[edi.BDD_Int_13h_Number], al	;    Y: Q: The right one?
	je	SHORT BD_F13_Have_BDD_Ptr	;	   Y: Got it
BD_F13_Try_Next:				;	   N: Keep looking
	mov	edi, [edi.BDD_Next]		; EDI -> Next BDD in list
	jmp	BD_F13_Find_Drive_Loop

BD_F13_Error:					; Did not find BDD
	stc
	ret

BD_F13_Have_BDD_Ptr:				; Found BDD
	clc
	ret

EndProc BlockDev_Find_Int13_Drive


VxD_ICODE_ENDS

VxD_CODE_SEG

BeginDoc
;******************************************************************************
;
;   BlockDev_Get_Device_List
;
;   DESCRIPTION:
;	This service is used by VxDs that need to talk directly to a block
;	device driver to scan the list of installed block device VxDs to
;	locate it's Block Device Descriptor.  Once the appropriate BDD has
;	been located, commands may be send to the device using the
;	BlockDev_Send_Command service.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EDI -> First BDD in list (0 if none)
;
;   USES:
;	ECX
;
;==============================================================================
EndDoc

BeginProc BlockDev_Get_Device_List, Service

	mov	edi, [BD_Dev_List_Head]
	ret

EndProc BlockDev_Get_Device_List



BeginDoc
;******************************************************************************
;
;   BlockDev_Send_Command
;
;   DESCRIPTION:
;	This service may be called at interrupt time.
;
;	Virtual devices use this service to send one or more commands to
;	a block device driver.	The parameter passed in EDI is a pointer
;	to the Block Device Descriptor for the block device to send the
;	command(s) to.	The parameter in ESI points to the head of a null
;	terminated list of commands to send to the device.
;
;   ENTRY:
;	EDI -> Block Device Descriptor
;	ESI -> Command block list
;
;   EXIT:
;	No return values.  All command status is returned to the Cmd_Cplt_-
;	Call_Back procedure specified in the Command Block.
;	Interrupts will be enabled!
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc BlockDev_Send_Command, High_Freq, Async_Service

	cli
	TestMem [edi.BDD_Flags], BDF_Serial_Cmd
	jnz	SHORT BD_SC_Must_Serialize
	call	[edi.BDD_Command_Proc]
	sti
	ret

;------------------------------------------------------------------------------
;
;   This device is not smart enough to deal with chained commands.  We'll
;   have to queue the commands up.
;
;------------------------------------------------------------------------------

BD_SC_Must_Serialize:
	pushad

BD_SC_Cmd_Loop:
	mov	ecx, [esi.BD_CB_Next]

	mov	ax, [esi.BD_CB_Command]
	cmp	ax, BDC_Cancel
	je	DEBFAR BD_SC_Cancel

;------------------------------------------------------------------------------
;
;   DEBUG ONLY CODE
;
;   WARNING:  Do not ever attempt to fail commands that have an "invalid"
;   sector number since many machines BIOS's are configured incorrectly so
;   that the BIOS thinks the drive has X cyls when it actually has X+Y cyls.
;
;   For read, write, and verify commands, we need to verify the command
;   parameters so the block device driver dosen't need to worry about this.
;
;------------------------------------------------------------------------------

IFDEF DEBUG
	pushad
	.ERRNZ BDC_Read
	.ERRNZ BDC_Write-1
	.ERRNZ BDC_Verify-2
	cmp	ax, BDC_Verify
	ja	SHORT BD_SC_Params_OK

	test	[esi.BD_CB_Flags], BDCF_Scatter_Gather
	jz	SHORT BD_SC_Use_Std_Count
	mov	edi, [esi.BD_CB_Buffer_Ptr]
	xor	eax, eax

BD_SC_Find_Count_Loop:
	mov	edx, DWORD PTR [edi]
	test	edx, edx
	jz	SHORT BD_SC_Test_Valid_Sector
	add	eax, edx
	add	edi, 8
	jmp	BD_SC_Find_Count_Loop

BD_SC_Use_Std_Count:
	mov	eax, DWORD PTR [esi.BD_CB_Count]
	xor	edx, edx

BD_SC_Test_Valid_Sector:
	test	eax, eax
	jz	SHORT BD_SC_Invalid_Sector

	add	eax, DWORD PTR [esi.BD_CB_Sector]
	adc	edx, DWORD PTR [esi.BD_CB_Sector][4]

	cmp	edx, DWORD PTR [edi.BDD_Max_Sector][4]
	jb	SHORT BD_SC_Params_OK
	ja	SHORT BD_SC_Invalid_Sector
	cmp	eax, DWORD PTR [edi.BDD_Max_Sector]
	jbe	SHORT BD_SC_Params_OK

BD_SC_Invalid_Sector:
	Debug_Out "BLOCKDEV WARNING:  Invalid selector/count for command #ESI to BDD #EDI"

BD_SC_Params_OK:
	popad
ENDIF

;------------------------------------------------------------------------------
;
;   Now put the command in the queue.
;
;------------------------------------------------------------------------------

	cmp	[edi.BDP_Cmd_Queue_Head], 0
	je	SHORT BD_SC_Only_Cmd

	TestMem [esi.BD_CB_Flags], BDCF_High_Priority
	jz	SHORT BD_SC_Put_At_Tail

	mov	eax, esi
	xchg	eax, [edi.BDP_Cmd_Queue_Head]
	mov	[esi.BD_CB_Next], eax
	jmp	DEBFAR BD_SC_Next_Command

BD_SC_Put_At_Tail:
	mov	eax, esi
	xchg	eax, [edi.BDP_Cmd_Queue_Tail]
	mov	[eax.BD_CB_Next], esi
	jmp	SHORT BD_SC_Zero_Next

BD_SC_Only_Cmd:
	mov	[edi.BDP_Cmd_Queue_Head], esi
	mov	[edi.BDP_Cmd_Queue_Tail], esi

BD_SC_Zero_Next:
	mov	[esi.BD_CB_Next], 0
	jmp	short BD_SC_Next_Command


;------------------------------------------------------------------------------
;
;   This is a cancel command.
;
;------------------------------------------------------------------------------

BD_SC_Cancel:
	pushad
	mov	eax, [esi.BD_CB_Buffer_Ptr]	; EAX -> Command to cancel
	cmp	eax, [edi.BDP_Current_Command]	; Q: Is this the cur command?
	je	SHORT BD_SC_In_Progress 	;    Y: Can't cancel--in prog
						;    N: Try to find & cancel
	mov	ecx, [edi.BDP_Cmd_Queue_Head]	; ECX -> First command
	jecxz	BD_SC_Invalid_Cancel		; If none in queue then error
	cmp	ecx, eax			; Q: Cancel head?
	jne	SHORT BD_SC_Find_Cancel_Loop	;    N: Find command to cancel
						;    Y: Remove head command
	mov	edx, [ecx.BD_CB_Next]		; Get new head pointer
	mov	[edi.BDP_Cmd_Queue_Head], edx	; Set new head pointer
	jmp	SHORT BD_SC_Cancel_Now		; Do the cancel now

BD_SC_Find_Cancel_Loop:
	mov	ebx, ecx			; EBX -> Previous command
	mov	ecx, [ecx.BD_CB_Next]		; ECX -> Next command to check
	jecxz	BD_SC_Invalid_Cancel		; If end 'o list then error
	cmp	ecx, eax			; Q: Is this cmd to cancel?
	jne	BD_SC_Find_Cancel_Loop		;    N: Keep looking

BD_SC_Found_Cancel:
	mov	edx, [ecx.BD_CB_Next]
	mov	[ebx.BD_CB_Next], edx

	cmp	[edi.BDP_Cmd_Queue_Tail], eax	; Q: Killing the tail command?
	jne	SHORT BD_SC_Cancel_Now		;    N: Done!
	mov	[edi.BDP_Cmd_Queue_Tail], ebx	;    Y: Set tail to previous

BD_SC_Cancel_Now:
	push	esi
	mov	esi, eax
	mov	[esi.BD_CB_Cmd_Status], BDS_Canceled
	VxDcall BlockDev_Command_Complete	; WILL ENABLE INTS (that's OK)
	pop	esi
	mov	[esi.BD_CB_Cmd_Status], BDS_Success
	jmp	SHORT BD_SC_Complete_Cancel


;
;   Attempt to cancel a command that is not in the queue.
;
BD_SC_Invalid_Cancel:
	Trace_Out "BLOCKDEV INFO:  Attempt to cancel command #EAX which is not in queue"
	mov	[esi.BD_CB_Cmd_Status], BDS_Invalid_Cmd_Ptr
	jmp	SHORT BD_SC_Complete_Cancel

;
;   Attempt to cancel a command that is in progress.  Return proper error
;   status for the cancel command cmd block.
;
BD_SC_In_Progress:
	mov	[esi.BD_CB_Cmd_Status], BDS_Cmd_In_Progress

BD_SC_Complete_Cancel:
	VxDcall BlockDev_Command_Complete	; WILL ENABLE INTS (that's OK)

BD_SC_Cancel_Done:
	popad


;------------------------------------------------------------------------------
;
;   Process all the remaining commands
;
;------------------------------------------------------------------------------

BD_SC_Next_Command:
	sti					; Open an interrupt window
	mov	esi, ecx
	test	esi, esi
	cli					; and close it again
	jnz	BD_SC_Cmd_Loop

	popad
	CallRet <DEBFAR BlockDev_Send_Next_Cmd> ; Will enable interrupts

EndProc BlockDev_Send_Command


BeginDoc
;******************************************************************************
;
;   BlockDev_Command_Complete
;
;   DESCRIPTION:
;	This service is only called by block device drivers.  The driver will
;	call this service when a command has completed.  This service will
;	then call the Cmd_Cplt_Call_Back procedure for the command block.
;
;	If there are any pending commands for devices that only handle one
;	command at a time (they have the BDF_Serial_Cmd flag set in their BDD)
;	then the next command will be sent to the device's command procedure
;	before this service returns.
;
;   ENTRY:
;	EDI -> Block Device Desctiptor
;	ESI -> Command block list
;
;   EXIT:
;	All registers returned from Cmd_Cplt_Call_Back preserved except for
;	ESI and EDI (which are unchanged).
;	Interrupts will be enabled
;
;   USES:
;	EAX, EBX, EDX returned from client, Flags
;
;==============================================================================
EndDoc

BeginProc BlockDev_Command_Complete, High_Freq, Async_Service

;
;   DO NOT REMOVE THIS CODE!
;   This is a complete HACK to prevent task switches from occuring at command
;   completion time.  To force this to happen we simply force the VMM_Reenter_
;   Count to 1 greater than it is currently set to.  This is done so that
;   we will always get back from this service so that the caller can do
;   whatever clean-up is necessary.  Failure to do this can cause deadlock:
;	VM 1 does some I/O and blocks on semaphore A
;	VM 2 runs, gets a hw int, cmd completes, signals semaphore A, task sw
;	VM 1 wakes up and suspends VM 2
;	The current command will never "complete" until VM 2 runs again!
;
	push	ecx
	VMMcall Begin_Reentrant_Execution
	push	ecx
	inc	ecx
	VMMcall End_Reentrant_Execution

	push	esi				; Save command pointer
	push	edi				; Save BDD pointer
	cli
	call	[esi.BD_CB_Cmd_Cplt_Proc]	; Call command complete proc
	pop	edi				; EDI -> BDD
	pop	esi				; ESI -> Command that completed
	cmp	esi, [edi.BDP_Current_Command]	; Q: Is this the current cmd?
	jne	SHORT BD_CC_Exit		;    N: Done! (Probably cancel)
						;    Y: Send next cmd to device
	TestMem [edi.BDD_Flags], BDF_Serial_Cmd ; Q: Does dev handle mult cmds?
	jz	SHORT BD_CC_Exit		;    Y: We're done
						;    N: Send next cmd if any
	cli					; Send_Next_Cmd needs this
	mov	[edi.BDP_Current_Command], 0	; No current command
	call	BlockDev_Send_Next_Cmd		; Send next one to device

BD_CC_Exit:
;
;   Now undo the slime we did at the start of this routine to restore the
;   reentrant execution count.
;
	pop	ecx
	VMMcall End_Reentrant_Execution
	pop	ecx
	sti
	ret

EndProc BlockDev_Command_Complete


BeginDoc
;******************************************************************************
;
;   BlockDev_Synchronous_Command
;
;   DESCRIPTION:
;	This service sends a synchronous command to a specified block device.
;	The AX register contains a command number and EDI must point to a
;	valid Block Device Descriptor.	All other registers may be used as
;	parameters for specific commands.
;
;   ENTRY:
;	AX = Command
;	EDI -> Block Device Descriptor
;
;   EXIT:
;	If command was successful then
;	    Carry flag is clear
;	    EAX, EBX, ECX, EDX, ESI, EDI, and flags modified as defined by cmd
;	else
;	    Carry flag is set
;	    AX = Error number
;
;   USES:
;	Registers defined by command and flags
;
;==============================================================================
EndDoc

BeginProc BlockDev_Synchronous_Command, Service, High_Freq

	CallRet [edi.BDD_Sync_Cmd_Proc]

EndProc BlockDev_Synchronous_Command


;******************************************************************************
;			L O C A L   P R O C E D U R E S
;******************************************************************************

;******************************************************************************
;
;   BlockDev_Send_Next_Cmd
;
;   DESCRIPTION:
;	This procedure is called whenever a new command is inserted into
;	the command queue for a device and whenever a command is completed
;	for devices that do not handle chained commands.
;
;   ENTRY:
;	EDI -> Block Device Descriptor
;
;   EXIT:
;	No exit return values
;	Interrupts will be enabled
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc BlockDev_Send_Next_Cmd, High_Freq

	Assert_Ints_Disabled

	cmp	[edi.BDP_Current_Command], 0	; Q: Is any command in progress?
	jne	SHORT BD_SNC_Busy		;    Y: Don't send another one
						;    N: OK to send pending cmds

	push	ecx				; We always nuke this one
	mov	ecx, [edi.BDP_Cmd_Queue_Head]	; ECX -> First cmd to send
	jecxz	SHORT BD_SNC_Nothing_To_Do	;    N: Easy!
						;    Y: Remove from queue
	pushad					; We trash everything

;------------------------------------------------------------------------------
;
;   Figure out which command to send next by looking for the next highest
;   sector number for the current priority.
;
;------------------------------------------------------------------------------

	xor	esi, esi			; Pointer to best one so far
	or	ebx, -1
	or	ebp, -1 			; EBP:EBX = Best delta so far

BD_SNC_Try_Next:
	mov	eax, DWORD PTR [ecx.BD_CB_Sector]
	sub	eax, DWORD PTR [edi.BDP_Current_Position]
	mov	edx, DWORD PTR [ecx.BD_CB_Sector+4]
	sbb	edx, DWORD PTR [edi.BDP_Current_Position+4]
	jb	SHORT BD_SNC_Not_This_One

	cmp	edx, ebp
	ja	SHORT BD_SNC_Not_This_One
	jb	SHORT BD_SNC_Is_This_One
	cmp	eax, ebx
	jae	SHORT BD_SNC_Not_This_One
BD_SNC_Is_This_One:
	mov	ebp, edx
	mov	ebx, eax
	mov	esi, ecx			; This is the best one so far

BD_SNC_Not_This_One:
	mov	eax, [ecx.BD_CB_Flags]		; Really interested in priority
	mov	ecx, [ecx.BD_CB_Next]		; ECX -> Next dude in list
	jecxz	SHORT BD_SNC_End_O_List 	; If end of list
	xor	eax, [ecx.BD_CB_Flags]		; Pri flag 1 if different
	test	eax, BDCF_High_Priority 	; Q: Is this the same priority?
	jz	BD_SNC_Try_Next 		;    Y: Keep looking

BD_SNC_End_O_List:
	test	esi, esi
	jnz	SHORT BD_SNC_Remove_This_One
	mov	DWORD PTR [edi.BDP_Current_Position], esi
	mov	DWORD PTR [edi.BDP_Current_Position+4], esi
	mov	ecx, [edi.BDP_Cmd_Queue_Head]
	jmp	BD_SNC_Try_Next

BD_SNC_Remove_This_One:
	lea	eax, [edi.BDP_Cmd_Queue_Head-BD_CB_Next]

BD_SNC_Remove_Loop:
	mov	ecx, [eax.BD_CB_Next]
	cmp	ecx, esi
	je	SHORT BD_SNC_Remove_It_Now
	mov	eax, ecx
	jmp	BD_SNC_Remove_Loop

BD_SNC_Remove_It_Now:
	mov	ecx, [ecx.BD_CB_Next]
	mov	[eax.BD_CB_Next], ecx

;
;   NOTE:  If we are removing the only entry in the list, the tail pointer will
;	   be set the point to the middle of the DDB.  This is OK since if the
;	   head pointer is 0, all other code will ignore the tail pointer
;
	cmp	esi, [edi.BDP_Cmd_Queue_Tail]
	jne	SHORT BD_SNC_Removed
	mov	[edi.BDP_Cmd_Queue_Tail], eax

BD_SNC_Removed:
	mov	[edi.BDP_Current_Command], esi	; Set current command pointer
	mov	eax, DWORD PTR [esi.BD_CB_Sector]
	mov	DWORD PTR [edi.BDP_Current_Position], eax
	mov	eax, DWORD PTR [esi.BD_CB_Sector+4]
	mov	DWORD PTR [edi.BDP_Current_Position+4], eax

	call	[edi.BDD_Command_Proc]		; Send command to device

	popad

BD_SNC_Nothing_To_Do:
	pop	ecx				; Always restore after popad
BD_SNC_Busy:
	sti					; Make sure ints are on
	ret

EndProc BlockDev_Send_Next_Cmd


;******************************************************************************
;
;   BlockDev_Hw_Int
;
;   DESCRIPTION:
;	This procedure is called by VPICD when a hardware interrupt occurs
;	on the standard hard disk IRQ (0Eh).
;
;   ENTRY:
;	EAX = IRQ handle for IRQ 0Eh
;	EBX = Current VM handle (not really very interesting)
;
;   EXIT:
;	No exit parameters -- Can not share hard disk IRQ
;
;   USES:
;	ECX, Flags
;
;==============================================================================

BeginProc BlockDev_Hw_Int, High_Freq

	mov	edi, [BD_Dev_List_Head] 	; EDI -> First block device
	test	edi, edi			; Q: Any block devices
	jz	SHORT BD_HI_Handle_Myself	;    N: Test VHDIRQ state
						;    Y: Call them first
	push	eax				; Save IRQ handle
	push	ebx				; and VM handle

BD_HI_Call_Loop:
	push	[edi.BDD_Next]			; Save ptr to next dev on stack
	mov	ecx, [edi.BDD_Hw_Int_Proc]	; ECX -> This dev's int proc
	jecxz	SHORT BD_HI_Try_Next		; If none then try next device
	call	ecx				; Q: Did this device handle it?
	jnc	SHORT BD_HI_Ate_It		;    Y: We be done
BD_HI_Try_Next: 				;    N: Try next device
	pop	edi				; EDI -> Next BDD
	mov	ebx, DWORD PTR [esp]		; Restore VM handle
	mov	eax, DWORD PTR [esp+4]		; and IRQ handle
	test	edi, edi			; Q: Any more devices?
	jnz	BD_HI_Call_Loop 		;    Y: Try again
						;    N: Handle it ourselves
	add	esp, 8				; Clear pushed regs from stack

;------------------------------------------------------------------------------
;
;   No block device was interested in this interrupt.  If VHD IRQ is enabled
;   then set the BIOS disk ready flag and physically EOI the interrupt.
;   Otherwise, reflect the interrupt to the current critical section owner
;   VM.
;
;------------------------------------------------------------------------------

BD_HI_Handle_Myself:
	cmp	[BD_VHDIRQ_On], False		; Q: Is Virtual HD IRQ enabled?
	je	SHORT BD_HI_Reflect_Interrupt	;    N: Reflect int to V86 code
						;    Y: Handle it ourselves
	VxDcall VPICD_Phys_EOI			; End of this int
	mov	esi, OFFSET32 BlockDev_Set_Flag_Event
	VMMjmp	Call_Global_Event		; Set flag when time right


;------------------------------------------------------------------------------
;
;   VirtualHDIRQ is disabled.  Reflect interrupt to critical section owner.
;
;------------------------------------------------------------------------------

BD_HI_Reflect_Interrupt:
	VMMcall Get_Crit_Status_No_Block	; EBX = Crit section owner
	VxDjmp	VPICD_Set_Int_Request		; Request an interrupt for VM


;------------------------------------------------------------------------------
;
;   Interrupt handled by block device driver.  Clear stack and return.
;
;------------------------------------------------------------------------------

BD_HI_Ate_It:
	add	esp, 0Ch
	ret

EndProc BlockDev_Hw_Int


;******************************************************************************
;
;   BlockDev_Set_Flag_Event
;
;   DESCRIPTION:
;	This event handler is called by BlockDev_Hw_Int whenever Virtual HD IRQ
;	support is enabled and an interrupt occurs that is not handled by
;	a block device driver.	Since devices are not allowed to access VM
;	memory at interrupt time, this event handler is called to set the BIOS
;	hard disk interrupt status flag when it is acceptable to touch VM
;	memory.
;
;	If the current VM is idle then this procedure will wake the VM up.
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	EBX, ECX, Flags
;
;==============================================================================

BeginProc BlockDev_Set_Flag_Event

	Begin_Touch_1st_Meg
	mov	BYTE PTR ds:[48Eh], 0FFh	; Set Int occurance
	End_Touch_1st_Meg
	VMMcall Get_Crit_Status_No_Block	; EBX = Crit section owner
	TestMem [ebx.CB_VM_Status], VMStat_Idle ; Q: Is this guy idle?
	jz	SHORT BD_SFE_Exit		;    N: Done
	VMMjmp	Wake_Up_VM			;    Y: Wake him up
BD_SFE_Exit:
	ret

EndProc BlockDev_Set_Flag_Event


;******************************************************************************
;
;   BlockDev_Virt_EOI
;
;   DESCRIPTION:
;	This procedure is only called when VirtualHDIRQ is disabled and
;	BlockDev has reflected an interrupt to a V86 handler and that
;	handler has issued an EOI.
;
;   ENTRY:
;	EAX = IRQ handle
;	EBX = Handle of current VM (VM that executed EOI)
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc BlockDev_Virt_EOI

	VxDcall VPICD_Clear_Int_Request
	VxDjmp	VPICD_Phys_EOI

EndProc BlockDev_Virt_EOI



;******************************************************************************
;
;   BlockDev_VxD_Int_15_Hook
;
;   DESCRIPTION:
;	This procedure will only be called if VirtualHDIRQ is enabled.
;	It consumes the BIOS multi-tasking hook interrupts.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	Client_AX = Multiplex
;
;   EXIT:
;	If AH=90h then AH=0, carry flag clear, interrupts enabled
;	If AH=91h then AH=0, flags restored by iret
;	Else chain to next Int 15h handler
;
;   USES:
;	EAX, Flags, Client_AH, Client_Flags
;
;==============================================================================

BeginProc BlockDev_VxD_Int_15_Hook, High_Freq

	mov	ah, [ebp.Client_AH]
	cmp	ah, 90h
	jb	SHORT SI15_Not_Disk_Mult_Task
	je	SHORT SI15_Fix_Flags
	cmp	ah, 91h
	ja	SHORT SI15_Not_Disk_Mult_Task
	mov	[ebp.Client_AH], 0		; Does this in the ROM
	clc					; DON'T chain to next handler
	ret

SI15_Fix_Flags:
	and	[ebp.Client_Flags], NOT CF_Mask ; Clear client carry flag
	VMMcall Enable_VM_Ints			; Return with ints enabled
	mov	[ebp.Client_AH], 0		; Does this in the ROM
	clc					; DON'T chain to next handler
	ret

SI15_Not_Disk_Mult_Task:
	stc					; Chain to next int handler
	ret


EndProc BlockDev_VxD_Int_15_Hook


VxD_CODE_ENDS

	END	BlockDev_Real_Mode_Init
