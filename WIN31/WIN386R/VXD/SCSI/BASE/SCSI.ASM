PAGE 58,132
;******************************************************************************
TITLE scsi.asm - SCSI VxD
;******************************************************************************
;
;   Copyright (C) Microsoft Corporation 1985-1990. All rights reserved.
;
;   Title:	scsi.asm - support for IBM MCA SCSI adapters.
;
;   Version:	1.00
;
;   Date:	18-Sep-1989
;
;   Author:	RJW
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   18-Sep-1989 RJW First Version - simply detects what adapters are present
;		    and serializes access to them at the BIOS and I/O port
;		    level.
;   16-Oct-1989 RJW Defined first pass at SCSI APIs - Added queueing
;		    code based on Ralph's Fastdisk for Compaq
;   29-Oct-1990 AC  Adopted code for Windows 3.1
;   12-Nov-1990 AC  SCB_Enable_CH was not being set for chained SCBs
;   18-Nov-1990 AC  Changes version # in 'declare' to use equates
;
;==============================================================================

BeginDoc
;******************************************************************************
;   DESCRIPTION
;
;     This device virtualizes SCSI SCB adapters.
;
;	The IBM TRIBBLE Adapter is an 8032 based MCA busmaster device
;
;	The IBM SPOCK Adapter is an 80188 based MCA busmaster device
;
;   The SCSI VxD executes SCSI operations on behalf of a device-specific
;   VxD.
;
;	To access a SCSI device:
;
;	    Determine that the SCSI VxD version is compatible
;
;	    Determine the correct device(s) using the device parameter
;	    services (Adapter/PUN/LUN)
;
;	    Obtain a SCSI device handle for each device(s) using the
;	    SCSI_Get_Device_Handle service
;
;	    Use the SCSI_Allocate_Request_Handle service to obtain 'n' SCSI
;	    request handles, where n is the maximum number of outstanding SCSI
;	    requests that the VxD can have outstanding at any time. A callback
;	    function to be called when the request completes can be specified
;	    when the handle is allocated. At no point will the SCSI VxD block
;	    the client VxD so the callback function can be used by the client
;	    to signal semaphores etc.
;
;	To issue a request:
;
;	    Build a list of requests using the SCSI_Describe_Request
;	    service then call the SCSI_Exec_Request service to execute
;	    the request list as a single SCB command list
;	    The request list will be queued and control will pass
;	    back to the caller immediately. The
;	    SCSI VxD does NOT block the caller. The request handle call-back
;	    will be called when the request has completed or when an error that
;	    kills the request occurs.
;
;   The device handle does not give a client VxD exclusive access to a
;   device. This capability may be added at a future date if it becomes
;   necessary
;
;   The SCSI VxD also provides a number of other services for changing various
;   physical device parameters. These are described in the service comment
;   descriptors

EndDoc

	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.INC
	INCLUDE DEBUG.INC
	INCLUDE VPICD.INC			; for PIC service defn's
	INCLUDE SYSINFO.INC			; for system feature equates
	INCLUDE MCA_POS.INC			; for POS service def'ns
	INCLUDE BLOCKDEV.INC			; for registering with BlockDev

	Create_SCSI_Service_Table   EQU     TRUE
	INCLUDE SCSI.inc

	.LIST

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device SCSI, SCSI_Major_Ver, SCSI_Minor_Ver, SCSI_Control, \
                       SCSI_Device_ID, SCSIMaster_Init_Order

	.XLIST
	INCLUDE SCSIINTR.inc
	.LIST

;******************************************************************************
;			  I N I T   D A T A   S E G
;******************************************************************************


VxD_IDATA_SEG

PUBLIC SCSI_BIOS_Seg

; The SCSI BIOS Segment is determine by reading POS register 2 of the
; adapter. In a perfect world we would be indendent of the SCSI BIOS
; but for now we have to hack around inside the BIOS segment to determine
; the assignment mapping of the adapter. SCSI_BIOS_Seg is exported for
; BIOS.ASM

SCSI_BIOS_Seg		    dd	0


Adapter_ID_Table	    db	Max_Adapter DUP (0)
Adapter_Count		    dw	0

VxD_IDATA_ENDS

;******************************************************************************
;			      D A T A	S E G
;******************************************************************************

VxD_LOCKED_DATA_SEG

; a variable to store the VPICD IRQ handle for thehard disk

SCSI_IRQ_Handle		    dd  ?

; list of the devices on all the SCSI adapters.

SCSI_Device_List	    dd	?

; list of SCSI request structures. Requests are allocated using this
; list handle but are always queued in the request list of a specific
; device.

SCSI_Request_List	    dd	?

; list of free SCSI Allocation Blocks.	SABs are placed on this list
; whenever a SCSI request handle is deallocated.

SCSI_SAB_List		    dd	?

; list of installed error handlers

SCSI_Error_Handler_List     dd	?

; bit vector used to determine which SCSI adapters are present. The
; adapter index is related to the IO address range it occupies, not the
; MCA slot it occupies. The hardware physically limits the number of IO
; ranges the adapter can occupy to 8 so the high word of the vector should
; always be 0

SCSI_IO_Vector		    dd	0

; These variables are used to allocate blocks out of a contiguous, locked
; area of memory (allocated using pageallocate).
;  Pool_Space is the number of free bytes remaining.
;  Pool_Lin is the linear address of the first free byte.
;  Pool_Phys is the physical address of the first free byte.

Pool_Space                  dd  0
Pool_Lin		    dd	0
Pool_Phys		    dd	0

; Flag that gets set when the device has been initialized.

Services_Inited 	    db	0

; define a space for a dummy BDD block so that the SCSI master will be called
; at hardware int time

SCSI_BDD  BlockDev_Device_Descriptor <>

; define a name for the VxD.

SCSIMasterName	db	'IBMSCSIMASTER',0

VxD_LOCKED_DATA_ENDS

;******************************************************************************
;			      C O D E	S E G
;******************************************************************************

VxD_ICODE_SEG

EXTRN SCSI_BIOS_Init:NEAR
EXTRN SCSI_BIOS_Get_Device_Code:NEAR
EXTRN SCSI_BIOS_Presence_Test:NEAR

;******************************************************************************
; SCSI_Device_Init
;
; DESCRIPTION  This procedure determines what SCSI adapters are	present and 
;              whether the SCSI CBIOS is enabled.
;
;	       If the machine is not a PS/2 then the SCSI VxD is never called
;	       again
;
;	       If the Generic SCSI CBIOS is present then bit 1 of location 
;	       40:7BH in the BIOS Data Area will be set and so we hook the 
;	       appropriate int 4B functions.
;
;	       If the POS address map check finds any SCSI adapters then the
;	       relevant IO ports are hooked
;
; ENTRY:
;    EBX:  System VM handle
;
; EXIT:
;    Carry Set - Initialization failed, abort device load
;    Carry Clr - Initialization succeeded
;
; USES:
;    FLAGS, EAX, EBX, ECX, EDX, ESI, EDI
;******************************************************************************

BeginProc SCSI_Device_Init

    push    edx 			    ; Save the reference data.

    SCSI_Trace_Out "INIT"

    cmp     [Services_Inited],0 	    ; Q: Already inited services?
    je	    short SCSI_Do_Init		    ;	 N: Do the device init.

    pop     edx 			    ;	 Y: return with success.
    clc
    ret

SCSI_Do_Init:

    inc     [Services_Inited]		    ; Flag that services are now OK.

    VxDcall MCA_POS_Get_Version 	    ; Check for MCA_POS services.
    cmp     eax,0			    ; Q: Enabled?


IFDEF DEBUG

    jne     SHORT SCSI_Init_MCA_POS_OK
    SCSI_Debug_out "Error during init - The MCA_POS VxD is not loaded."

SCSI_Init_MCA_POS_OK:

ENDIF

    je	    SCSI_Init_AbortLoad 	    ;  N: No POS services or not MCA.

; Create a list for storing the state of all SCSI devices.  Note that
; the list does NOT need to have the "LF_Async" flag set since it does
; not do alloc/dealloc during ints. All of the Add/Remove operations
; will be atomic since this code will call the list procedures with
; interrupts disabled.

    mov     eax, LF_Use_Heap OR LF_Alloc_Error
    mov     ecx, SIZE SCSI_Device
    VMMcall List_Create

IFDEF DEBUG

    jnc     SHORT SCSI_Init_Check_Dev_List
    SCSI_Debug_out "Error during init - Failed to allocate device list"

SCSI_Init_Check_Dev_List:

ENDIF

    jc	    SCSI_Init_AbortLoad
    mov     [SCSI_Device_List], esi

; Create a list for SCSI requests.

    mov     eax, LF_Use_Heap OR LF_Alloc_Error
    mov     ecx, SIZE SCSI_Request
    VMMcall List_Create

IFDEF DEBUG

    jnc     SHORT SCSI_Init_Check_Req_List
    SCSI_Debug_out "Error during init - Failed to allocate request list"

SCSI_Init_Check_Req_List:

ENDIF

    jc	    SCSI_Init_AbortLoad
    mov     [SCSI_Request_List], esi

; Create a list for storing free SABs.

    mov     eax, LF_Use_Heap OR LF_Alloc_Error
    mov     ecx, SIZE SAB
    VMMcall List_Create

IFDEF DEBUG

    jnc     SHORT SCSI_Init_Check_FreeSAB_List
    SCSI_Debug_out "Error during init - Failed to allocate SAB free list"

SCSI_Init_Check_FreeSAB_List:

ENDIF

    jc	    SCSI_Init_AbortLoad
    mov     [SCSI_SAB_List], esi

; Create a list for error handlers

    mov     eax, LF_Use_Heap OR LF_Alloc_Error
    mov     ecx, SIZE SCSI_Error_Handler_Struc
    VMMcall List_Create

IFDEF DEBUG

    jnc     SHORT SCSI_Init_Check_ErrorHandler_List
    SCSI_Debug_out "Error during init - Failed to allocate Error Handler list"

SCSI_Init_Check_ErrorHandler_List:

ENDIF

    jc	    SCSI_Init_AbortLoad
    mov     [SCSI_Error_Handler_List], esi

; Scan the adapter slots looking for SCSI Adapters.

; Note: This will need to be modified to find the MPC SCSI Adapter.

    xor     ecx,ecx			    ; ECX = current MCA slot number

SCSI_Init_Loop:

    VxDcall MCA_POS_Get_MCA_Adapter_ID

IFDEF DEBUG

    jnc     SHORT SCSI_Init_Check_ID
    or	    eax,eax			    ; Q: Is the machine MCA?
    jnz     SCSI_Init_Adapters_Checked	    ;	 Y: therefore no more slots

; We shouldn't be able to get here unless the MCA machine check in
; MCA_POS_Get_Version is flakey.

    SCSI_Debug_Out "This is not an MCA machine!"
    jmp     SCSI_Init_Adapters_Checked	    ; Y: no more slots.

ELSE

    jc	    SCSI_Init_Adapters_Checked

ENDIF

SCSI_Init_Check_ID:

    cmp     ax,SCSI_ADAPTER_ID		    ; Q: Is this a tribble adapter?
    jnz     SCSI_Init_Next_Adapter	    ;	 N: Check next slot.
    push    ecx 			    ;	 Y: Save slot number and
    VxDcall MCA_POS_Get_MCA_Adapter_POS     ;	    Read the POS registers

IFDEF DEBUG

; This is a h/w problem so it might be wise to display a configuration
; message here.

    jnc     SHORT SCSI_Init_Got_POS	    ; Did we get the POS bytes?
    SCSI_Debug_out "Error during initialization - Failed to read POS bytes, slot #ECX"

SCSI_Init_Got_POS:

ENDIF

    jc	    SCSI_Init_Next_Adapter

    test    ecx, SCSI_BIOS_ENABLED_MASK     ; Determine whether this is the
    jz	    SHORT SCSI_Init_No_ROM_Bios     ;  active adapter. If so, read its
    xor     eax, eax			    ;  BIOS segment.
    mov     al, bl			    ; POS Reg. 2 (BL) contains BIOS addr
    shr     eax, 4			    ; in bits 7 - 4
    shl     eax, SCSI_BIOS_FACTOR	    ; size of BIOS
    add     eax, SCSI_BIOS_BASE 	    ; base of BIOS
    mov     [SCSI_BIOS_Seg], eax	    ; assume only BIOS enabled.

SCSI_Init_No_ROM_Bios:

    pop     ecx 			    ; Calculate IO base addr.
    shr     bl,1			    ; Move the Card I/O addr select
    and     ebx,SCSI_IO_MASK		    ;  field into bits 0,1,2 and mask
    bts     [SCSI_IO_Vector], ebx	    ;  all the other bits.

IFDEF DEBUG

; This is a h/w problem so it might be wise to display a configuration
; message here.

    jnc     SHORT SCSI_Init_No_Conflict
    SCSI_Debug_out "Error during initialization - I/O Port Conflict"

SCSI_Init_No_Conflict:

ENDIF

    jc	    SHORT SCSI_Init_Next_Adapter

; ASSUMING the BIOS adapter # returned from the get data service is
; based on the card slot scanning order, e.g. adapter 0 is in a lower slot
; than adapter 1, we need a way to map it to the adapter IO range which
; is used throughout this VxD. The way I do this is that I build a table
; of io ranges here then do an xlat when I do the device inquiries

    movzx  eax, [Adapter_Count]
    mov    Adapter_ID_Table[eax], bl
    inc    eax
    mov    [Adapter_Count], ax

; Hook the POS address space of the adapter.

    mov     esi,OFFSET32 SCSI_POS_Trap
    VxDcall MCA_POS_Virtualize_MCA_Adapter  ; We now own the adapter POS
					    ; registers.

IFDEF DEBUG

    jnc     SHORT SCSI_Init_Hook_Ports
    SCSI_Debug_out "Error #EAX while hooking POS"

SCSI_Init_Hook_Ports:

ENDIF

; Hook the I/O address space of the adapter.

    xor     edx,edx
    movzx   dx,bl
    call    SCSI_Init_Trapping

IFDEF DEBUG

    jnc     SHORT SCSI_Init_Trapped
    SCSI_Debug_out "Error during initialization - Adapter #DX I/O trapping failed"

SCSI_Init_Trapped:

ENDIF

SCSI_Init_Next_Adapter:

    inc     ecx
    jmp     SCSI_Init_Loop

SCSI_Init_Adapters_Checked:

    mov     eax,SCSI_IO_Vector
    or	    eax,eax

IFDEF DEBUG

    jnz     SHORT SCSI_Init_Adapters_Present
    SCSI_Trace_Out "No Adapters found during device initialization"

SCSI_Init_Adapters_Present:

ENDIF

; at this point initialize the BDD and register this device with BlockDev.
; This is done with the sole purpose of being called at the disk hardware
; interrupt time. Everything but for the hardware int proc, version and 
; name should be made null.

 	mov	edi,OFFSET32 SCSI_BDD		;point to the BDD
	mov	[edi.BDD_Flags], 0		;will never get called
	mov	[edi.BDD_Name_Ptr], OFFSET32 SCSIMasterName
	mov	[edi.BDD_Sector_Size], 0
	mov	[edi.BDD_Int_13h_Number], 0
	mov	[edi.BDD_Device_Type], BDT_Fixed_Disk
	mov	[edi.BDD_Command_Proc], 0
	mov	[edi.BDD_Sync_Cmd_Proc], OFFSET32 SCSI_Sync_Command
	mov	[edi.BDD_Hw_Int_Proc], OFFSET32 SCSI_HW_Int
	mov	[edi.BDD_Num_Cylinders],0
	mov	[edi.BDD_Num_Heads], 0
	mov	[edi.BDD_Num_Sec_Per_Track],0
	mov	dword ptr [edi.BDD_Max_Sector], 0

; now register the device with BlockDev

	VxDCall	BlockDev_Register_Device	;register the device

IFDEF DEBUG

    jnc     SHORT SCSI_Init_IRQ_Virt_OK
    SCSI_Debug_out "Error during init - Cant register with BlockDev."

SCSI_Init_IRQ_Virt_OK:

ENDIF

    jc	    SHORT SCSI_Init_AbortLoad

; Create device structures for any devices out there.

    call    Build_SCSI_Device_List

; Call the Int 4B init function to hook the BIOS

    pop     edx 			    ; Restore reference data
    CallRet SCSI_BIOS_Init

SCSI_Init_AbortLoad:

    pop     edx 			    ; Restore the reference data to EDX
    SCSI_Trace_Out "Init - FATAL ERROR!!! SCSI device not loaded"
    stc 				    ; Tell VMM to never call us again
    ret

EndProc SCSI_Device_Init

;******************************************************************************
; Build_SCSI_Device_List
;
; DESCRIPTION  Build_SCSI_Device_List | This function determines what SCSI 
;	       devices are present and specific information such as the device 
;	       type.
;
; ENTRY:
;    None
;
; EXIT:
;     Carry Clr: Succeeded
;     Carry Set: Failed
;
; USES:
;    FLAGS
;
; NOTES:
;	    If NO BIOS (unimplemented case !!!) : The device specifics should be
;	    determined using the Device Inquiry command. For each possible
;	    PUN/LUN, an immediate assign command is issued and then a Device Inquiry command
;	    should be issued to the device using the device code specified in
;	    the assign command. When the adapter interrupts the system to
;	    indicate the command is complete, the Device Inquiry Data Block
;	    has been transferred to the system via DMA to the buffer specified
;	    in the SCB.
;	    If a physical device is not installed at the requested address,
;	    then a Command Complete with Failure status byte is returned in
;	    the ISR with Command Complete Status and TSB indicating Selection
;	    Timeout. If the logical unit specified in the Device Inquiry command
;	    SCB is not supported by an attached SCSI physical device then the
;	    device inquiry data block device type bit will be set to 07FH.
;
;	    If BIOS: The above technique cannot be used because when WIN386
;	    exits, the assignment map MUST match what the BIOS expects. Since
;	    the adapter's assignment map is write-only, a BIOS specific routine
;	    is required to get the assignment for a given device. At the present
;	    time there is NO DOCUMENTED WAY to get this information.
;
; XREF:
;    SCSI_BIOS_Get_Device_Code
;******************************************************************************

BeginProc Build_SCSI_Device_List

    pushad
    call    SCSI_BIOS_Presence_Test	    ; Q:Is the BIOS enabled?
    jc	    BSD_No_BIOS 		    ;	N: Do everything ourselves
					    ;	Y: Use BIOS services to
					    ;	   determine devices.
    mov     ecx, SCSI_IO_Vector
    VMMcall Get_Cur_VM_Handle

BSD_Disable_Loop:

    bsf     dx, cx
    jz	    SHORT SCSI_BSD_All_Disabled
    btr     cx, dx
    call    SCSI_Disable_Trapping
    jmp     SHORT BSD_Disable_Loop

SCSI_BSD_All_Disabled:

    mov     ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
    VMMcall Begin_Critical_Section
    Push_Client_State
    VMMcall Begin_Nest_V86_Exec
    mov     ebp, [ebx.CB_Client_Pointer]
    xor     ecx, ecx
    mov     cl, SCSI_Max_Peripheral_Type    ; ECX = # of types to check
    xor     edx, edx			    ; EDX = current device type

BSD_DevCnt_Loop:

; Call the BIOS with all possible device types to get the number of devices
; of a given type

    mov     [ebp.Client_AH], SCSI_BIOS_FN
    mov     [ebp.Client_AL], SCSI_BIOS_GET_DEVICE_COUNT
    mov     [ebp.Client_DL], dl 	    ; device type
    mov     eax, SCSI_BIOS_INTERRUPT
    VMMcall Exec_Int
    test    [ebp.Client_Flags], CF_Mask
    jnz     SHORT BSD_DevCnt_Next
    push    ecx

    mov     cl,[ebp.Client_CL]		    ; CL = # of devices of the type
    jecxz   BSD_DevCnt_Next

BSD_DevCreate_Loop:

; For each device of the current type call the BIOS device data service

    mov     [ebp.Client_AH], SCSI_BIOS_FN
    mov     [ebp.Client_AL], SCSI_BIOS_GET_DEVICE_DATA
    mov     [ebp.Client_DH], cl 	    ; device index
    mov     [ebp.Client_DL], dl 	    ; device type
    mov     eax, SCSI_BIOS_INTERRUPT
    VMMcall Exec_Int

; Allocate a new device handle and initialize the struct

    call    SCSI_Allocate_Device_Handle
    jc	    BSD_Alloc_Error

    push    edx 			    ; device type

    mov     [eax.SCSI_Dev_Flags], 0
    mov     [eax.SCSI_Dev_Type], dl
    mov     [eax.SCSI_Dev_Index], cl
    call    SCSI_BIOS_Get_Device_Code
    jnc     SHORT BSD_Got_Device_Code
    pop     edx
    jmp     SHORT BSD_Alloc_Error

BSD_Got_Device_Code:

    mov     [eax.SCSI_Dev_Code], dl
    pop     edx
    mov     bl, [ebp.Client_AL] 	    ; Client_AL is dev. status
    mov     [eax.SCSI_Dev_Status], bl

; Here is the other half of the BIOS hack mentioned earlier in which
; the adapter # is interpreted

    push    eax

    mov     bl, [ebp.Client_BH] 	    ; bh is SCB compat. and adapter
    and     bl, 0FH			    ; adapter index in low 4 bits
    mov     al,bl

    mov     ebx, OFFSET32 Adapter_ID_Table
    xlat

    mov     bl, al			    ; bl is adapter IO range
    pop     eax

    mov     [eax.SCSI_Dev_Adapter],bl
    mov     bl, [ebp.Client_BL] 	    ; LUN (7-4) and PUN (3-0)
    mov     [eax.SCSI_Dev_PUNLUN], bl
    mov     bl, [ebp.Client_BH] 	    ; SCB compat. from BIOS
    shr     bl, 4
    mov     [eax.SCSI_Dev_SCB_Level], bl
    mov     bl, [ebp.Client_CL] 	    ; timeout value from BIOS
    mov     [eax.SCSI_Dev_Timeout], bl

BSD_DevCreate_Next:

    loop    BSD_DevCreate_Loop

BSD_DevCnt_Next:

    pop     ecx
    inc     edx
    sub     ecx,1
    ja	    BSD_DevCnt_Loop

BSD_Exit:

    VMMcall End_Nest_Exec
    Pop_Client_State
    VMMcall End_Critical_Section

    mov     ecx, SCSI_IO_Vector
    VMMcall Get_Cur_VM_Handle

BSD_Enable_Loop:

    bsf     dx, cx
    jz	    SHORT SCSI_BSD_All_Enabled
    btr     cx, dx
    call    SCSI_Enable_Trapping
    jmp     BSD_Enable_Loop

SCSI_BSD_All_Enabled:

    popad
    clc
    ret

BSD_Alloc_Error:

    pop     ecx
    SCSI_Debug_Out "Error while building device structure"
    jmp     BSD_Exit

BSD_No_BIOS:

    SCSI_Debug_Out "BIOS needed for now"
    popad
    stc
    ret

EndProc Build_SCSI_Device_List

;******************************************************************************
; SCSI_Allocate_Device_Handle
;
; DESCRIPTION:  This function allocates a new device handle
;
; ENTRY:
;    None
;
; EXIT:
;    Carry Set - Error
;    Carry Clr
;	 EAX: SCSI Device handle
;
; USES:
;    FLAGS, EAX
;
; XREF:
;    SCSI_Get_Device_Handle
;******************************************************************************

BeginProc SCSI_Allocate_Device_Handle

    pushad

; Create a new device structure

    mov     esi, [SCSI_Device_List]
    VMMcall List_Allocate
    jc	    SHORT SCSI_Alloc_Dev_Error
    VMMcall List_Attach
    mov     edx, eax
    mov     ecx, SIZE SCSI_Device		; Zero Init the struc
    mov     edi, eax
    xor     eax, eax
    cld
    rep stosb

; Create a list for requests

    mov     eax, LF_Use_Heap OR LF_Alloc_Error
    mov     ecx, SIZE SCSI_Request
    VMMcall List_Create
    jc	    SHORT SCSI_Alloc_Dev_Dealloc
    mov     [edx.SCSI_Dev_Req_List], esi	; Save the request list

    clc

SCSI_Alloc_Dev_Exit:

    mov     [esp.Pushad_EAX], edx
    popad
    ret

SCSI_Alloc_Dev_Dealloc:

    mov     eax, edx
    mov     esi,[SCSI_Device_List]
    VMMCall List_Remove_First
    VMMcall List_Deallocate


SCSI_Alloc_Dev_Error:

    SCSI_Debug_Out "Failing device handle allocation."
    stc
    jmp     SCSI_Alloc_Dev_Exit

EndProc SCSI_Allocate_Device_Handle

;******************************************************************************
; SCSI_Init_Trapping
;
; DESCRIPTION:  This function hooks the I/O address space of the specified 
;               adapter.
;
; ENTRY:
;    EDX:  Adapter Index (0 based)
;
; EXIT:
;    Carry Set: Failed
;    Carry Clr: Successful
;
; USES:     
;    FLAGS, EDX
;
; XREF:
;    SCSI_Enable_Trapping, SCSI_Disable_Trapping
;******************************************************************************

BeginProc SCSI_Init_Trapping

    Validate_Adapter_Index

    shl     edx, SCSI_Per_Adapter_Shift
    add     edx, SCSI_Base_IO_Addr

    push    esi
    push    ecx
    mov     esi, OFFSET32 SCSI_IO_Trap	    ; ESI -> Procedure to call
    mov     ecx, SCSI_Ports_Per_Adapter     ; ECX = # of ports to hook

SCSI_Init_Trap_Loop:

    VMMcall Install_IO_Handler		    ; Install port hook
    jc	    SHORT Exit_Init_Trap
    inc     edx 			    ; EDX = Next LPT port to hook
    loopd   SCSI_Init_Trap_Loop 	    ; Loop until all hooked

Exit_Init_Trap: 			    ; leave carry flag the way it

    pop     ecx 			    ; was at loop exit
    pop     esi
    ret

EndProc SCSI_Init_Trapping

;******************************************************************************
; SCSI_Enable_Trapping
;
; DESCRIPTION This function enables trapping of the specified SCSI adapter 
;	      I/O address range for the given VM
;
; ENTRY:
;    EDX: Adapter Index (0 based)
;    EBX: VM Handle
;
; EXIT:
;    Carry Clr: Port trapping enabled
;    Carry Set: Failed. Port trapping state is undefined
;
; USES:
;    FLAGS, EDX
;
; XREF:
;    SCSI_Init_Trapping, SCSI_Disable_Trapping
;******************************************************************************

BeginProc SCSI_Enable_Trapping

    Validate_Adapter_Index

    shl     edx, SCSI_Per_Adapter_Shift
    add     edx, SCSI_Base_IO_Addr

    push    ecx
    mov     ecx, SCSI_Ports_Per_Adapter     ; ECX = # of ports to hook

SCSI_Enable_Trap_Loop:

    VMMcall Enable_Local_Trapping	    ; Install port hook
    inc     edx 			    ; EDX = Next LPT port to hook
    loopd   SCSI_Enable_Trap_Loop	    ; Loop until all enabled

    pop     ecx
    ret

EndProc SCSI_Enable_Trapping

;******************************************************************************
; SCSI_Disable_Trapping
; 
; DESCRIPTION  This function disables trapping of the specified SCSI adapter 
;              I/O address range for the given VM
;
; ENTRY:
;    EDX: Adapter Index (0 based)
;    EBX: VM Handle
;
; EXIT:
;    Carry Clr: Port trapping disabled
;    Carry Set: Failed. Port trapping state undefined
;
; USES:
;    FLAGS, EDX
;
; XREF:
;    SCSI_Init_Trapping, SCSI_Enable_Trapping
;******************************************************************************

BeginProc SCSI_Disable_Trapping

    Validate_Adapter_Index

    shl     edx, SCSI_Per_Adapter_Shift
    add     edx, SCSI_Base_IO_Addr

    push    ecx
    mov     ecx, SCSI_Ports_Per_Adapter     ; ECX = # of ports to hook

SCSI_Disable_Trap_Loop:

    VMMcall Disable_Local_Trapping	    ; Install port hook
    inc     edx 			    ; EDX = Next LPT port to hook
    loopd   SCSI_Disable_Trap_Loop	    ; Loop until all disabled

    pop     ecx
    ret

EndProc SCSI_Disable_Trapping

VxD_ICODE_ENDS

VxD_LOCKED_CODE_SEG

;******************************************************************************
; SCSI_Pool_Init
;
; DESCRIPTION  This function allocates a fixed block of memory of the 
;              specified size rounded up to the nearest page.
;
; ENTRY:
;    ECX: Pool Size in Bytes
;
; EXIT:
;    Carry Clr: Succeeded in initializing pool
;    Carry Set: Failed to initialize pool
;
; USES:
;    FLAGS
;
; XREF:
;    SCSI_Allocate_From_Pool
;******************************************************************************

BeginProc SCSI_Pool_Init

    push    ecx
    push    edx
    push    eax
    push    edi

    shr     ecx, 12			    ; # of pages in request
    add     ecx, 1			    ; # of pages req'd

    mov     edi, OFFSET32 Pool_Phys

    push    ecx
    VMMCall _PageAllocate <ecx, PG_SYS, 0, 0, 0, 0FFFFFFFFh, edi, PageUseAlign+PageContig+PageFixed+PageZeroInit>
    pop     ecx

    test    eax,eax			    ; Q: Were the pages allocated?
    jz	    SHORT PI_Fail		    ; N: failed to alloc pages

    mov     [Pool_Lin], edx		    ; Y: save lin. addr. of base page
    shl     ecx, 12			    ; Free space is pg count * 4096
    clc

PI_Exit:

    mov     [Pool_Space], ecx		    ; Store amount of free space
    pop     edi
    pop     eax
    pop     edx
    pop     ecx
    ret

PI_Fail:

    xor     ecx, ecx			    ; Set free space to 0
    stc
    jmp     PI_Exit

EndProc SCSI_Pool_Init

;******************************************************************************
; SCSI_Allocate_From_Pool
;
; DESCRIPTION  This function returns the physical and logical address of a 
;              fixed block of memory of the requested size.
;
; ENTRY:
;    EAX: Non-zero means OK to allocate more memory to meet  request. 
;         A page fault can occur in this case.
;    ECX: Requested block size in BYTES.
;
; EXIT:
;    Carry Clr: Allocation Succeeded
;	 ESI: Linear address of the block
;        EDI: Physical address of the block
;    Carry Set: Allocation failed
;
; USES:
;    FLAGS, EDI, ESI
;
; XREF:
;    SCSI_Pool_Init
;******************************************************************************

BeginProc SCSI_Allocate_From_Pool

    cmp     ecx, [Pool_Space]		    ; Q: Request size < Free Space?
    jbe     SHORT PA_Enough_Room	    ;	 Y: Allocate from current pool
    or	    eax, eax			    ;	 Q: Can we allocate more pages?
    jz	    SHORT PA_Fail		    ;	    N: Fail the request
    call    SCSI_Pool_Init		    ; Allocate a new set of pages.
    jc	    SHORT PA_Fail		    ; CY if SCSI_Pool_Init fails

PA_Enough_Room: 			    ; Pool now has space for request

    mov     esi, [Pool_Lin]		    ; ESI = lin. addr. for new block
    mov     edi, [Pool_Phys]		    ; EDI = phys. addr. for new block
    add     [Pool_Lin], ecx		    ; update the free memory position
    add     [Pool_Phys], ecx
    sub     [Pool_Space], ecx		    ; update free space
    clc
    ret

PA_Fail:

    stc
    ret

EndProc SCSI_Allocate_From_Pool
;******************************************************************************
; SCSI_Allocate_SAB
;
; DESCRIPTION  This function allocates and initializes an SCB/TSB/SG block. 
;              The SCB, TSB and Scatter/Gather list are guaranteed to be in 
;              contiguous memory. Do not assume that the SCB, TSB and S/G 
;              list will be contiguous to each other
;
; ENTRY:
;    EAX: Non-zero means ok to allocate more memory to meet request
;    ESI: SAB list to allocate onto
;
; EXIT:
;    Carry Clr: Allocation Succeeded
;       EAX: Pointer to a SAB structure (see scsiintr.inc)
;    Carry Set: Allocation Failed
;
; USES:
;    FLAGS
;******************************************************************************

BeginProc SCSI_Allocate_SAB


    push    ecx
    push    edi
    push    esi

    push    eax
    mov     esi, [SCSI_SAB_List]
    VMMcall List_Get_First
    jz	    Allocate_New_SAB
    add     esp, 4
    jmp     SAB_Alloc_Exit

Allocate_New_SAB:

    pop     eax
    mov     esi, [esp]
    mov     ecx, (SIZE SCSI_SCB) + (SIZE SCSI_TSB) + (SCSI_SG_MAX * 8)
    call    SCSI_Allocate_From_Pool	    ; allocate memory for SCB, TSB
					    ; and S/G list.
    push    esi 			    ; save linear address of block
    jc	    SHORT Sab_Alloc_Fail	    ; fail if memory was not avail.

    mov     esi, [esp+4]		    ; allocate the SAB using the given
    VMMCall List_Allocate		    ; list.
    jc	    SHORT SAB_Alloc_Fail
    pop     esi 			    ; restore linear address of block

; ESI = Linear Address of the block
; EDI = Physical Address of the block
; EAX -> SAB

; Fill in the SAB

    mov     [eax.SAB_SCB_Phys], edi	    ; save physaddr of SCB in SAB
    mov     [eax.SAB_SCB_Lin], esi	    ; save linaddr. of SCB in SAB

    add     edi, SIZE SCSI_SCB
    mov     [esi.SCB_TSB_Phys], edi	    ; save physaddr. of TSB in SCB

    add     esi, SIZE SCSI_SCB
    mov     [eax.SAB_TSB_Lin], esi	    ; save linaddr. of TSB in SAB

    add     edi, SIZE SCSI_TSB
    mov     [eax.SAB_SG_Phys], edi	    ; save physaddr. of S/G in SAB

    add     esi, SIZE SCSI_TSB
    mov     [eax.SAB_SG_Lin], esi	    ; save linaddr. of EDDS in SAB
    clc

SAB_Alloc_Exit:

    pop     esi
    pop     edi
    pop     ecx
    ret

SAB_Alloc_Fail:

    pop     esi
    stc
    jmp     Sab_Alloc_Exit

EndProc SCSI_Allocate_SAB
;******************************************************************************
; SCSI_Control
;
; DESCRIPTION  This is the Virtual SCSI Device's control procedure.
;
; ENTRY:
;     EAX: Control call ID
;
; EXIT:
;    Carry Clr: Success
;    Carry Set: Control call Failed
;
; USES:
;    FLAGS
;******************************************************************************

BeginProc SCSI_Control

    Control_Dispatch Device_Init, SCSI_Device_init

IFDEF DEBUG

    Control_Dispatch Debug_Query, SCSI_Debug_Query

ENDIF

    clc
    ret

EndProc SCSI_Control
;******************************************************************************
;
;   SCSI_Sync_Command
;
;   DESCRIPTION:
;	This procedure is called for synchronous commands.  It currently
;	only supports the get physical drive characteristics call and get
;	version.
;
;   ENTRY:
;	AX = Command (equates begin with BD_SC_xxx)
;	Other registers defined by specific API call
;
;   EXIT:
;	If function is successful:
;	Carry flag is clear
;	Registers modified as specified by API call
;
;   USES:
;	Flags, any register defined as modified by API
;
;==============================================================================

BeginProc SCSI_Sync_Command

	.ERRNZ BD_SC_Get_Version

	or	ax, ax
	jnz	SHORT SCSI_SC_Return_Error
;
;   Get version call
;
	mov	ax, (SCSI_Major_Ver*100h)+SCSI_Minor_Ver
	clc
	ret

;
;   Command not supported by this device
;
SCSI_SC_Return_Error:
	stc
	ret

EndProc SCSI_Sync_Command
;******************************************************************************
; SCSI_IO_Trap
;
; DESCRIPTION:
;
; 	    This function traps access to the IBM SCSI adapter I/O
;	    address space. Unless trapping of the ports is disabled by a call
;	    to SCSI_Disable_Trapping, this routine will get called on any
;	    attempt by a VM to access the ports and will normally crash the
;	    VM. If anyone tries to read the state of the adapter using the
;	    BSR we will always return that it is idle. This is to stop the
;	    BIOS IRQ handler (which will get called on non-SCSI interrupts since
;	    it is in the VMs IRQ chain) from thinking that the interrupt is for
;	    him (in which case he might try to issue an EOI)
;
; ENTRY:
;    EAX: (If Output): Data output to port
;    EBX: Current VM Handle
;    ECX: Type of I/O
;    EDX: Port number
;
; EXIT:
;    AL: Data input from port (If input)
;******************************************************************************

BeginProc SCSI_IO_Trap

    Dispatch_Byte_IO	Fall_Through, Default_Out_IO

    mov     eax, edx
    and     eax, 111B		       ; assumes 8 or less ports per adapter
    xor     eax, 111B		       ; SCSI_BSR_Off = 7
    jz	    SHORT Fake_It
    in	    al, dx
    ret

Fake_It:

    mov     eax, SCSI_BSR_CIR_Empty_Mask
    ret

Default_Out_IO:

    SCSI_Debug_out "Error - Invalid access to IO port #EDX! Crashing current VM!"
    VMMjmp Crash_Cur_VM
    ret

EndProc SCSI_IO_Trap

;******************************************************************************
; SCSI_POS_Trap
;
; DESCRIPTION
;
; 	    This routines traps access to the POS registers
;	    of slots with IBM SCSI adapters. It will allow the POS bytes to be
;	    read but not written
;
; ENTRY:
;    EBX: Current VM handle
;    ECX: Type of I/O
;    EDX: Port number
;    EBP: Ptr to client register structure
;    EDI: Reference data (= slot number of adapter)
;    EAX: (If Output) | Data output to port
;
; EXIT:
;    EAX: (If Input): callback must return EAX/AX/AL for data input
;	  from port
;
;******************************************************************************

BeginProc SCSI_POS_Trap

    Dispatch_Byte_IO	Fall_Through, Default_Out_POS

    in	    al, dx
    ret

Default_Out_POS:

    SCSI_Debug_out "Error - Invalid access to POS #EDX! Crashing current VM!"
    VMMjmp Crash_Cur_VM
    ret

EndProc SCSI_POS_Trap


;******************************************************************************
;
; @doc	    INTERNAL	    SCSI
;
; @asm	    SCSI_Int_Clear | EOI an IBM adapter SCSI interrupt. This routine is called
;	    from the HW interrupt handler only.
;
;   @reg    EDX | Adpater index (BL) and device code (BH)
;
; @uses     FLAGS EAX EDX
;
; @xref     SCSI_HW_Int
;
;******************************************************************************

BeginProc SCSI_Int_Clear, High_Freq

    push    edx 			    ; save adapter index and device code
    and     dx, 0FFH			    ; EDX = adapter
    shl     dx, SCSI_Per_Adapter_Shift	    ; Calculate base IO port
    add     dx, SCSI_Base_IO_Addr	    ; for the adapter
    push    edx
    add     dx, SCSI_BSR_Off

Int_Test_Busy_Status:			    ; Should be some timeout code
					    ; here
    in	    al, dx			    ; Read BSR
    test    al, SCSI_BSR_Busy_Mask
    jz	    SHORT Int_Adapter_Not_Busy	    ; Q: Is SCSI_BSR_Busy_Mask Set?
    jmp     Int_Test_Busy_Status	    ; why do this.. we're only user

Int_Adapter_Not_Busy:			    ; N: OK to EOI

    pop     edx 			    ; Base IO addr
    add     dx, SCSI_AR_Off
    pop     eax 			    ; AX = device code and adapter
    shr     ax, 8			    ; AL = device code
    or	    al, SCSI_AR_EOI
    out     dx,al			    ; Load Request Code and
					    ; Device Select Code to AR 
; now EOI the VPIC.

    mov     eax,[SCSI_IRQ_Handle]	    ; get the IRQ handle 
    VxDjmp  VPICD_Phys_EOI		    ; EOI the PIC


EndProc SCSI_Int_Clear

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI
;
; @asm	    SCSI_HW_Int | This function gets called when the IBM SCSI adapter
;	    interrupts the system.
;
;   @reg      EAX | IRQ handle
;
;   @reg      EBX | VM Handle
;
; @xref     SCSI_Int_Clear, SCSI_Process_Next_Request
;
; @comm     This interrupt procedure gets called whenever a IRQ 0EH occurs.
;	    The services that this procedure is allowed to call are limited
;	    because it is possible for an interrupt to occur while executing
;	    in the VMM but the VMM is not generally reentrant.
;
;	    Sequence for processing a SCSI interrupt:
;
;	    Read ISRs to determine interrupting adapter, device and status.
;	    Translate device code to device handle.
;	    Check Error Status and query TSB/CCSB if necessary.
;	    Set state and status in request struct.
;	    Remove Request from device's outstanding request list.
;	    Read BSR.
;	    Check SCSI_BSR_Busy_Mask not set.
;	    Load EOI Request Code and Device Select Code to AR.
;	    Call Process_Next_SCSI_Event.
;	    Call request call-back routine.
;	    EOI the interrupt.
;
;	    Busy bit should clear within 400 uS (30 s for adapter reset)
;
;******************************************************************************

BeginProc SCSI_HW_Int, High_Freq

    pushad

    Assert_Ints_Disabled

    mov	    [SCSI_IRQ_Handle],eax		; save the IRQ handle
    xor     ebx, ebx
    xor     edx, edx
    mov     ecx, SCSI_IO_Vector

; Determine the adapter which generated the interrupt

Int_Try_Next_Adapter:

    bsf     dx, cx			    ; dx is current adapter index
    jz	    Int_Not_Ours		    ; no more adapters to check!
    btr     cx, dx			    ; don't check same adapter again
    mov     bx, dx
    shl     dx, SCSI_Per_Adapter_Shift	    ; Calculate base IO port
    add     dx, SCSI_Base_IO_Addr	    ; for the adapter
    push    edx
    add     dx, SCSI_BSR_Off		    ; Read ISR
    in	    al, dx
    pop     edx
    test    al, SCSI_BSR_Int_Req_Mask	    ; Q: Is this the one?
    jz	    Int_Try_Next_Adapter	    ;	N: The BSR is clear

    add     dx, SCSI_ISR_Off		    ;	Y: ISR contains device and
    in	    al, dx			    ;	   status.
    mov     dl, bl			    ; DL = adapter
    mov     dh, al
    and     dh, 0FH			    ; DH = device code
    mov     bl, al
    shr     bl, 4			    ; BL = interrupt code

; find the device structure and set up for new request. For now, I trace
; down the device list since in general there are no more than two or
; three devices.

    mov     esi, [SCSI_Device_List]
    VMMcall List_Get_First
    jz	    Int_Bogus_Error

Int_Scan_List_Loop:

    cmp     dl, [eax.SCSI_Dev_Adapter]
    jne     SHORT Int_Check_Next_Device
    cmp     dh, [eax.SCSI_Dev_Code]
    je	    SHORT Int_Check_State

Int_Check_Next_Device:

    VMMcall List_Get_Next
    jnz     Int_Scan_List_Loop

    SCSI_Trace_Out "Interrupt for unknown device"

    jmp     Int_Bogus_Error	      ; Weird - Device Not Found!

Int_Check_State:

    test    [eax.SCSI_Dev_State], SCSI_Dev_Stat_Busy

IFDEF DEBUG

    jnz     SHORT Int_State_Okay
    SCSI_Trace_Out "Interrupt while device not busy"

Int_State_Okay:

ENDIF

    jz	    SHORT Int_Bogus_Error	    ; Weird - Device Not Busy!

    mov     edi, eax
    mov     esi, [edi.SCSI_Dev_Req_List]
    VMMcall List_Get_First		    ; EAX is first Request

IFDEF DEBUG

    jnz     SHORT Int_Requests_Okay
    SCSI_Trace_Out "Interrupt while no requests outstanding"

Int_Requests_Okay:

ENDIF

    jz	    SHORT Int_Bogus_Error	    ; Weird - No Requests outstanding!

; At this point, we know that the adapter/device was busy performing a
; request for some client VxD so we can shift the blame (error recovery
; strategy) to the client if necessary.

; EDI contains the device handle of interrupting device
; EBX contains interrupt ID (BL)
; EDX contains adapter id (DL) and device code (DH)
; EAX contains request handle

    and     [edi.SCSI_Dev_State], NOT SCSI_Dev_Stat_Busy
    and     [eax.SR_State], NOT SCSI_Req_Stat_Busy
    VMMcall List_Remove_First
    mov     [eax.SR_SCB_Phys], 0
    mov     [eax.SR_Type], 0
    mov     [eax.SR_SAB_Curr], 0
    push    [eax.SR_Call_Back]
    push    [eax.SR_Ref_Data]
    push    eax
    call    SCSI_Int_Clear

    cmp     bl, [edi.SCSI_Dev_Expected]     ; Q:Is this the expected result?
    jne     SHORT Int_Check_Retry_Condition ;	N: real error to handle

Int_Kick:

    mov     edx, edi
    call    SCSI_Process_Next_Request

    pop     eax 			    ; EAX = request handle.
    pop     edx 			    ; EDX = reference data.
    pop     ecx 			    ; ECX = call back address.
    jecxz   SHORT Int_Done
    pushfd
    sti
    call    ecx
    popfd

Int_Done:

    clc
    popad
    ret

; Not our interrupt. Let VPICD pass it on to next VxD as appropriate.

Int_Not_Ours:

    stc
    popad
    ret

; Error Case - unknown device or request - probable glitch

Int_Bogus_Error:

    call    SCSI_Int_Clear
    jmp     Int_Done

; Error Case - a real error of some kind!

Int_Check_Retry_Condition:

    cmp     [edi.SCSI_Dev_Expected], SCSI_ISR_SCB_Success
    jne     SHORT Int_Real_Error
    cmp     bl, SCSI_ISR_SCB_Retries
    jne     SHORT Int_Real_Error

IFDEF DEBUG

    inc     [edi.SCSI_Dev_Retry_Count]	    ; number of times that we succeeded
					    ; on a retry

ENDIF

    jmp     Int_Kick

Int_Real_Error:

    pop     eax
    pop     edx
    call    SCSI_Error_Handler
    push    edx
    push    eax
    jmp     Int_Kick

EndProc SCSI_HW_Int

;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    SCSI_Error_Handler | Implements error handling for a SCSI error
;
;   @reg    EAX | Request Handle
;
;   @reg    EDX | Reference Data
;
;   @reg    BL | ISR interrupt type
;
; @uses     FLAGS
;
; @xref     SCSI_Install_Error_Handler, SCSI_HW_Int
;
;******************************************************************************

BeginProc SCSI_Error_Handler

    SCSI_Trace_Out "Request ended in error."
    pushad
    xor     edi, edi			    ; assume no TSB
    cmp     bl, SCSI_ISR_Failure	    ; Q: Is this a real failed command?
    jne     SCSI_EH_TSB_Done		    ;  N: Adapter or S/W error. No TSB
    mov     esi, [eax.SR_SAB_List]	    ;  Y: Find quilty SCB
    VMMCall List_Get_First
    jz	    SCSI_EH_Done

SCSI_EH_TSB_Loop:

    mov     edi, [eax.SAB_TSB_Lin]
    cmp     [edi.TSB_EndStatus], 0
    jne     SCSI_EH_TSB_Done

    VMMCall List_Get_Next
    jnz     SCSI_EH_TSB_Loop
    xor     edi, edi

SCSI_EH_TSB_Done:

    mov     esi, [SCSI_Error_Handler_List]
    VMMCall List_Get_First
    jz	    SCSI_EH_Done

SCSI_EH_Loop:

    cmp     [eax.SCSI_EH_Device], edx
    je	    SCSI_Call_EH
    cmp     [eax.SCSI_EH_Device], 0
    jne     SCSI_EH_Next

SCSI_Call_EH:

    push    edi
    push    eax 			    ; Current list element
    push    ebx 			    ; ISR
    push    edx 			    ; Device Handle
    push    esi 			    ; List Handle
    pushfd
    sti
    call    [eax.SCSI_EH_Call_Back]
    popfd
    pop     esi
    pop     edx
    pop     ebx
    pop     eax
    pop     edi

SCSI_EH_Next:

    VMMCall List_Get_Next
    jnz     SCSI_EH_Loop

SCSI_EH_Done:

    or	    edi, edi
    jz	    SCSI_EH_OutaHere
    mov     [edi.TSB_EndStatus], 0

SCSI_EH_OutaHere:

    popad
    ret

EndProc SCSI_Error_Handler

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI
;
; @asm	    SCSI_Process_Next_Request | This function checks the request list
;	    for the specified device to see if a request can be initiated
;
;   @reg    EDX | device handle
;
; @uses     FLAGS
;
; @xref     SCSI_Send_Command
;
; @comm     Interrupts must always be disabled when this routine is called
;	    otherwise the list routines will blow up.
;
;******************************************************************************

BeginProc SCSI_Process_Next_Request, High_Freq

    Assert_Ints_Disabled

    push    esi
    push    eax

SCSI_PNE_Start_Next_Req:

    mov     esi, [edx.SCSI_Dev_Req_List]
    VMMcall List_Get_First		    ; EAX -> First Request
    jz	    SHORT SCSI_PNE_Exit 	    ; no outstanding requests.

    bts     [edx.SCSI_Dev_State], SCSI_Dev_Stat_Busy_Bit
    jc	    SHORT SCSI_PNE_Exit

    push    ebx
    push    edx
    push    edi

    mov     edi, [eax.SR_SCB_Phys]
    mov     eax, [eax.SR_Type]
    cmp     al, SCSI_AR_Immediate_Cmd
    jne     SHORT SCSI_PNE_Expect_SCB
    mov     [edx.SCSI_Dev_Expected], SCSI_ISR_Immediate
    jmp     SHORT SCSI_PNE_Dev_Code

SCSI_PNE_Expect_SCB:

    mov     [edx.SCSI_Dev_Expected], SCSI_ISR_SCB_Success

SCSI_PNE_Dev_Code:

    or	    al, [edx.SCSI_Dev_Code]	    ; the device code must be loaded
					    ; into the low nibble of the AR
    mov     ebx, edx
    xor     edx, edx
    mov     dl, [ebx.SCSI_Dev_Adapter]	    ; EDX = adapter index

    call    SCSI_Send_Command

    pop     edi
    pop     edx
    pop     ebx

SCSI_PNE_Exit:

    pop     eax
    pop     esi
    ret

EndProc SCSI_Process_Next_Request

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI
;
; @asm	    SCSI_Send_Command | This function sends a Subsystem Control Block
;	    (SCB) or an immediate command to the specified device
;
;   @reg      EAX | device request and device select code (AL)
;
;   @reg      EDX | adapter index
;
;   @reg      EDI | contents of command register
;
; @uses     FLAGS
;
; @comm     Sequence For issuing Command:
;
;		Disable System Interrupts
;		Read BSR
;		Q: Is SCSI_BSR_Busy_Mask Set
;		Y: Enable System Interrupts, try again
;		N: Load CIR
;		Load Request Code and Device Select Code to AR
;		Enable System Interrupts
;
;	    Busy bit should clear within 400 uS (30 s for adapter reset)
;
;******************************************************************************

BeginProc SCSI_Send_Command, High_Freq

    Assert_Ints_Disabled

    Validate_Adapter_Index

    push    ebx
    push    edx
    push    eax

    shl     dx, SCSI_Per_Adapter_Shift		; Calculate base IO port
    add     dx, SCSI_Base_IO_Addr		; for the adapter
    mov     bx,dx

    add     dx, SCSI_BSR_Off

Test_Busy_Status:				; Should be some timeout code
						; here
    in	    al, dx				; Read BSR
    test    al, SCSI_BSR_Busy_Mask
    jz	    SHORT Adapter_Not_Busy		; Q: Is SCSI_BSR_Busy_Mask Set?
    jmp     Test_Busy_Status

Adapter_Not_Busy:				; N: OK to send SCB

    mov     dx,bx
    add     dx, SCSI_CIR_Low_Off		; Load CIR
    mov     eax,edi
    out     dx,eax				; check 32 bit out works

    mov     dx,bx				; redundant if 'know' CIR_Off = 0
    add     dx, SCSI_AR_Off
    mov     eax,[esp]				; restore original eax


    out     dx,al				; Load Request Code and
						; Device Select Code to AR

    pop     eax
    pop     edx
    pop     ebx
    ret

EndProc SCSI_Send_Command

IFDEF DEBUG

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	(DEBUG ONLY)
;
; @asm	    SCSI_Debug_Query | This function normally gets called from the
;	    debugger.
;
;******************************************************************************

BeginProc SCSI_Debug_Query

Dump_Var MACRO Var_Name

IF SIZE Var_Name EQ 4
    mov     edx, [Var_Name]
ELSE
    movzx   edx, [Var_Name]

ENDIF

    Trace_Out "#EDX   &Var_Name"
    ENDM

    pushad
    call	SCSI_Dbg_Pool
    call	SCSI_Dbg_Continue
    jz		SCSI_Dbg_Done
    call	SCSI_Dbg_Device_List

SCSI_Dbg_Done:

    popad
    ret

EndProc SCSI_Debug_Query

BeginProc SCSI_Dbg_Continue

    push	eax
    Trace_Out " "
    Trace_Out "Press any key to continue, [ESC] to quit...", NO_EOL
    VMMcall In_Debug_Chr
    Trace_Out " "
    pop 	eax
    ret

EndProc SCSI_Dbg_Continue

BeginProc SCSI_Dbg_Pool

    Dump_Var	SCSI_IO_Vector		    ; bit vector of adapters
    Trace_Out	" "
    Trace_Out	"----Pool Info----"
    Trace_Out	" "
    Dump_Var	Pool_Space
    Dump_Var	Pool_Lin
    Dump_Var	Pool_Phys
    ret

EndProc SCSI_Dbg_Pool

BeginProc SCSI_Dbg_Device_List

    push	esi
    push	eax
    mov 	esi, [SCSI_Device_List]
    VMMcall	List_Get_First
    jz		SCSI_Dbg_DL_Done

    Trace_Out	" "
    Trace_Out	"----Device List----"

SCSI_Dbg_DL_Loop:

    Trace_Out	" "
    Trace_Out	"#EAX Device Handle"
    mov 	edx, [eax.SCSI_Dev_State]
    Trace_Out	"#EDX SCSI_Dev_State"
    mov 	dl, [eax.SCSI_Dev_Type]
    Trace_Out	"#DL SCSI_Dev_Type"
    mov 	dl, [eax.SCSI_Dev_Index]
    Trace_Out	"#DL SCSI_Dev_Index"
    mov 	dl, [eax.SCSI_Dev_Flags]
    Trace_Out	"#DL SCSI_Dev_Flags"
    mov 	dl, [eax.SCSI_Dev_Expected]
    Trace_Out	"#DL SCSI_Dev_Expected"
    mov 	dl, [eax.SCSI_Dev_Adapter]
    Trace_Out	"#DL SCSI_Dev_Adapter"
    mov 	dl, [eax.SCSI_Dev_Code]
    Trace_Out	"#DL SCSI_Dev_Code"
    mov 	dl, [eax.SCSI_Dev_PUNLUN]
    Trace_Out	"#DL SCSI_Dev_PUNLUN"
    mov 	dl, [eax.SCSI_Dev_Status]
    Trace_Out	"#DL SCSI_Dev_Status"
    mov 	dl, [eax.SCSI_Dev_Timeout]
    Trace_Out	"#DL SCSI_Dev_Timeout"
    mov 	dl, [eax.SCSI_Dev_SCB_Level]
    Trace_Out	"#DL SCSI_Dev_SCB_Level"
    mov 	edx, [eax.SCSI_Dev_Req_List]
    Trace_Out	"#EDX SCSI_Dev_Req_List"
    call	SCSI_Dbg_Req_List
    call	SCSI_Dbg_Continue
    jz		SCSI_Dbg_DL_Done

    VMMcall	List_Get_Next
    jnz 	SCSI_Dbg_DL_Loop

SCSI_Dbg_DL_Done:

    pop 	eax
    pop 	esi
    ret

EndProc SCSI_Dbg_Device_List

BeginProc SCSI_Dbg_Req_List

    push	esi
    push	eax
    mov 	esi, [eax.SCSI_Dev_Req_List]
    VMMcall	List_Get_First
    jz		SCSI_Dbg_RL_Done

    Trace_Out	" "
    Trace_Out	"----Request List----"

SCSI_Dbg_RL_Loop:

    Trace_Out	" "
    Trace_Out	"#EAX Request Handle"
    mov 	edx, [eax.SR_State]
    Trace_Out	"#EDX SR_State"
    mov 	edx, [eax.SR_Call_Back]
    Trace_Out	"#EDX SR_Call_Back"
    mov 	edx, [eax.SR_SAB_Curr]
    Trace_Out	"#EDX SR_SAB_Curr"
    mov 	edx, [eax.SR_SCB_Phys]
    Trace_Out	"#EDX SR_SCB_Phys"
    mov 	edx, [eax.SR_Type]
    Trace_Out	"#EDX SR_Type"
    mov 	edx, [eax.SR_SAB_List]
    Trace_Out	"#EDX SR_SAB_List"
    call	SCSI_Dbg_SAB_List
    VMMcall	List_Get_Next
    jnz 	SCSI_Dbg_RL_Loop

SCSI_Dbg_RL_Done:

    pop 	eax
    pop 	esi
    ret

EndProc SCSI_Dbg_Req_List

BeginProc SCSI_Dbg_SAB_List

    push	esi
    push	eax
    mov 	esi, [eax.SR_SAB_List]
    VMMcall	List_Get_First
    jz		SHORT SCSI_Dbg_SL_Done

SCSI_Dbg_SL_Loop:

    Trace_Out	" "
    Trace_Out	"   #EAX SAB Handle"
    mov 	edx, [eax.SAB_SCB_Phys]
    Trace_Out	"   #EDX SAB_SCB_Phys"
    mov 	edx, [eax.SAB_SCB_Lin]
    Trace_Out	"   #EDX SAB_SCB_Lin"
    mov 	edx, [eax.SAB_TSB_Lin]
    Trace_Out	"   #EDX SAB_TSB_Lin"
    mov 	edx, [eax.SAB_SG_Phys]
    Trace_Out	"   #EDX SAB_SG_Phys"
    mov 	edx, [eax.SAB_SG_Lin]
    Trace_Out	"   #EDX SAB_SG_Lin"
    VMMcall	List_Get_Next
    jnz 	SCSI_Dbg_SL_Loop

SCSI_Dbg_SL_Done:

    pop 	eax
    pop 	esi
    ret

EndProc SCSI_Dbg_SAB_List

ENDIF

;******************************************************************************
;				S E R V I C E S
;******************************************************************************

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	   SERVICE
;
; @asm	    SCSI_Get_Version | This service returns the version number of the
;	    VxD. Any VxD which calls a SCSI service should first call this
;	    service to make sure the SCSI VxD is loaded since it will only be
;	    loaded on a subset of machines. Specifically, the machine must have
;	    at least one SPOCK or TRIBBLE adapter and the following devices
;	    must also be loaded
;
;	    a. VDMAD
;	    b. MCA_POS (EBIOS  once the MCA POS services are added)
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Device Available
;
;     @flag	CY | Device Not Available
;
;   @cond   NC (Carry Clear)
;
;   @reg      EAX | Version Number (AH = Major, AL = Minor)
;
;   @reg      EDX | max. # of address/length pairs in an
;	      Scatter/Gather list. A value of zero indicates that the VxD
;	      does not support scatter/gather. Note that it is the client
;	      VxD's responsibility to do the actual locking and building
;	      of the Scatter/Gather list elements. If the SCSI adapter
;	      is not a busmaster DMA device, then Scatter/Gather capability
;	      does not apply and EDX will be zero.
;
; @uses     FLAGS EAX EDX
;
;******************************************************************************

BeginProc SCSI_Get_Version, Service

IFDEF DEBUG

    cmp     [Services_Inited],0 	     ; Q: Services Inited?
    jne     short SCSI_Services_OK	     ;	  Y: OK to proceed

    Trace_Out "SCSI VxD initialization called from service"

    pushad				     ;	  N: Initialize SCSI VxD
    VMMcall Get_Cur_VM_Handle
    mov     ebp, [ebx.CB_Client_Pointer]
    mov     edx, [SCSI_DDB.DDB_Reference_Data]
    call    SCSI_Device_Init
    popad
    jnc     SCSI_Services_OK
    xor     eax, eax
    ret

SCSI_Services_OK:

ENDIF

    mov 	eax, SCSI_Major_Ver*100h + SCSI_Minor_Ver

; The IBM SCSI Adapter supports Scatter/Gather so return the maximum
; number of elements in a Scatter/Gather list.

    mov 	edx, SCSI_SG_MAX
    ret

EndProc SCSI_Get_Version


;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	    SERVICE
;
; @asm	    SCSI_Get_Peripheral_Count | This service returns the number of
;	    SCSI devices of a given type in the system.
;
;   @reg      EAX | Device Type
;
;     @flag	0h | Direct access device
;
;     @flag	1h | Sequential access device
;
;     @flag	2h | Printer device
;
;     @flag	3h | Processor device
;
;     @flag	4h | WORM device
;
;     @flag	5h | Read only direct access device
;
;     @flag	6h-7Eh | Reserved
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded
;
;     @flag	CY | Failed
;
;   @cond   NC (Carry Clear)
;
;     @reg	EAX | Device Count
;
; @uses     FLAGS EAX
;
;******************************************************************************

BeginProc SCSI_Get_Peripheral_Count, SERVICE

    push    esi
    push    ebx
    push    ecx
    push    edx
    mov     edx, eax			    ; EDX = device type to look for
    xor     ecx, ecx			    ; ECX = count of matching devices
    mov     esi, [SCSI_Device_List]
    VMMCall List_Get_First
    jz	    SHORT GPC_Done

GPC_Loop:

    cmp     [eax.SCSI_Dev_Type], dl
    jne     SHORT GPC_Next
    inc     ecx

GPC_Next:

    VMMCall List_Get_Next
    jnz     GPC_Loop

GPC_Done:

    mov     eax, ecx
    pop     edx
    pop     ecx
    pop     ebx
    pop     esi
    clc
    ret

EndProc SCSI_Get_Peripheral_Count

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	   SERVICE
;
; @asm	    SCSI_Allocate_Request_Handle | This service allocates a SCSI
;	    request handle. A VxD must obtain a request handle in order to
;	    queue a SCSI request and be called back when the request completes.
;
;   @reg      ESI | Address to call when operation complete (0 if none)
;
;   @reg      ECX | Maximum Request Queue length.
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded. Handle allocated.
;
;     @flag	CY | Failed to allocate handle.
;
;   @cond   NC (Carry Clear)
;
;     @reg	EAX | SCSI Request handle
;
; @comm     Each Request handle can be used for a single request.
;
; @uses     FLAGS EAX ECX
;
;******************************************************************************

BeginProc SCSI_Allocate_Request_Handle, SERVICE

    push    esi
    push    ecx
    jecxz   SCSI_Alloc_Req_Error

    mov     esi, [SCSI_Request_List]		; Allocate the request struc
    VMMcall List_Allocate
    jc	    SHORT SCSI_Alloc_Req_Error
    push    eax 				; Zero Init the struc
    push    edi
    mov     ecx, SIZE SCSI_Request
    mov     edi, eax
    xor     al, al
    cld
    rep stosb
    pop     edi

    mov     eax, LF_Use_Heap OR LF_Alloc_Error	; Allocate a SAB list
    mov     ecx, SIZE SAB
    VMMcall List_Create
    pop     eax
    jc	    SHORT SCSI_Alloc_Req_Error
    mov     [eax.SR_SAB_List], esi
    pop     ecx
    push    eax

SCSI_Alloc_Req_Build:

    xor     eax, eax				; Allocate the SABs
    inc     eax
    call    SCSI_Allocate_SAB
    VMMcall List_Attach_Tail
    jc	    SHORT SCSI_Alloc_Req_Error_2
    loop    SCSI_Alloc_Req_Build

    pop     eax
    pop     esi
    mov     [eax.SR_Call_Back], esi		; Save the call-back
    clc
    ret

SCSI_Alloc_Req_Error:

    pop     ecx

SCSI_Alloc_Req_Error_2:

    pop     esi
    stc
    ret

EndProc SCSI_Allocate_Request_Handle

;******************************************************************************
;
; @doc	    INTERNAL	    SCSI	SERVICE
;
; @asm	    SCSI_Deallocate_Request_Handle | This service will deallocate a
;	    request handle. Once deallocated, a request handle can never be used
;	    again.
;
;   @reg    EAX | Request Handle to deallocate
;
; @rdesc    Register Values at return:
;
;   @reg    FLAGS | Flags defined at return
;
;     @flag CY | The request handle could not be deallocated
;
;     @flag NC | The request handle has been deallocated
;
; @uses     FLAGS EAX
;
;******************************************************************************

BeginProc SCSI_Deallocate_Request_Handle, SERVICE

    pushfd
    cli
    bt	   [eax.SR_State], SCSI_Req_Stat_Busy_Bit

IFDEF DEBUG

    jnc     SHORT SCSI_Dealloc_Not_Busy
    Debug_Out "ERROR  - SCSI_Deallocate_Request called with handle #EAX while handle in use."

SCSI_Dealloc_Not_Busy:

ENDIF

    jc	    SHORT SCSI_Dealloc_Error
    push    esi
    push    eax
    push    edi
    mov     esi, [eax.SR_SAB_List]
    mov     edi, [SCSI_SAB_List]

Dealloc_SAB_Loop:

    VMMCall List_Get_First
    jz	    SCSI_Dealloc_Request
    VMMCall List_Remove
    xchg    esi, edi
    VMMCall List_Attach_Tail
    xchg    esi, edi
    jmp     Dealloc_SAB_Loop

    pop     edi

SCSI_Dealloc_Request:

    pop     eax
    mov     esi, [SCSI_Request_List]
    VMMCall List_Remove
    pop     esi
    popfd
    clc
    ret

SCSI_Dealloc_Error:

    popfd
    stc
    ret

EndProc SCSI_Deallocate_Request_Handle



;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	   SERVICE
;
; @asm	    SCSI_Get_Device_Handle | This service returns a handle for the
;	    SCSI device specified.  The device handle provides a mapping
;	    between  device type/device index and device code. The device
;	    handle must be specified every time a request is queued.
;
;	    Multiple handles to the same device can be allocated. This
;	    service does not provide exclusive access to a device. If
;	    this becomes a requirement (eg. some VxD wants to do a format
;	    sequence or needs to ensure that a set of scsi commands
;	    gets executed without interruption) then a Lock/Unlock_Device
;	    service will be added.
;
;
;   @reg      EAX | Device Type
;
;     @flag	0h | Direct access device
;
;     @flag	1h | Sequential access device
;
;     @flag	2h | Printer device
;
;     @flag	3h | Processor device
;
;     @flag	4h | WORM device
;
;     @flag	5h | Read only direct access device
;
;     @flag	6h-7Eh | Reserved
;
;   @reg      ECX | Device Index. Specifies the nth device with the given
;	    peripheral type.
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded. Got handle
;
;     @flag	CY | Failed. Couldn't get handle to device
;
;   @cond   NC (Carry Clear)
;
;   @reg      EAX | Device Handle
;
; @uses     FLAGS EAX ESI
;
;******************************************************************************

BeginProc SCSI_Get_Device_Handle, Service

; find the device structure and set up for new request
; for now, I trace down the device list since in general there
; are no more than two or three devices.

    push    edx
    mov     edx, eax
    mov     esi, [SCSI_Device_List]
    VMMcall List_Get_First			; EAX -> first device
    jz	    SHORT SCSI_GDH_No_Match		; No Devices found!
    push    edi

SCSI_GDH_Scan_List_Loop:

    cmp     dl, [eax.SCSI_Dev_Type]
    jne     SHORT SCSI_GDH_Check_Next_Device
    cmp     cl, [eax.SCSI_Dev_Index]
    je	    SHORT SCSI_GDH_Got_It
    or	    cl, cl
    jnz     SHORT SCSI_GDH_Check_Next_Device

    test    [eax.SCSI_Dev_State], SCSI_Dev_Stat_Allocated
    jz	    SHORT SCSI_GDH_Got_It

SCSI_GDH_Check_Next_Device:

    VMMcall List_Get_Next
    jnz     SCSI_GDH_Scan_List_Loop
    pop     edi

SCSI_GDH_No_Match:

    pop     edx
    stc
    ret

SCSI_GDH_Got_It:

    or	    [eax.SCSI_Dev_State], SCSI_Dev_Stat_Allocated
    pop     edi
    pop     edx
    clc
    ret

EndProc SCSI_Get_Device_Handle


;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	  SERVICE
;
; @asm	    SCSI_Get_Device_Parameters | This service returns various
;	    parameters for the SCSI device indicated and the adapter to which
;	    it is connected. It requires device allocation before it may be
;	    executed
;
;   @reg      EAX | device handle
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded. Parameters returned
;
;     @flag	CY | Failed to get parameters.
;
;   @cond   NC (Carry Clear)
;
;     @reg	AL  | Device Status
;
;     @reg	AH  | Device Flags
;
;     @reg	BH  | SCB Architecture Compatibility level (7-4)
;		and Adapter Number (3-0)
;
;     @reg	BL  | Unit Number
;
;     @reg	CL  | Timeout Value
;
;     @reg	CH  | Device Code
;
;     @reg	DH  | Device Type
;
;     @reg	DL  | Device Index
;
; @uses     FLAGS EAX EBX ECX EDX
;
;******************************************************************************

BeginProc SCSI_Get_Device_Parameters, Service

    push    edi
    mov     edi, eax
    mov     bh,  [edi.SCSI_Dev_SCB_Level]
    shl     bh,  4
    or	    bh,  [edi.SCSI_Dev_Adapter]
    mov     bl,  [edi.SCSI_Dev_PUNLUN]
    mov     ch,  [edi.SCSI_Dev_Code]
    mov     cl,  [edi.SCSI_Dev_Timeout]
    mov     dh,  [edi.SCSI_Dev_Type]
    mov     dl,  [edi.SCSI_Dev_Index]
    mov     al,  [edi.SCSI_Dev_Status]
    mov     ah,  [edi.SCSI_Dev_Flags]
    pop     edi
    clc
    ret

EndProc SCSI_Get_Device_Parameters

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	    SERVICE
;
; @asm	    SCSI_Exec_Request | This function sends a request to the SCSI device
;	    indicated.
;
;   @reg      EAX | Request Handle
;
;   @reg      EDX | Device Handle
;
;   @reg      EBX | Reference Data to pass to call back fn
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded in queueing requests
;
;     @flag	CY | Failed to queue requests
;
; @uses     FLAGS
;
; @comm     Translate Request (build S/G if necessary)
;	    Add Request to Device Queue
;	    Initiate any outstanding requests that can be started
;
; @xref     SCSI_Process_Next_Request
;
;******************************************************************************

BeginProc SCSI_Exec_Request, Service, High_Freq

    pushfd
    cli
    bts     [eax.SR_State], SCSI_Req_Stat_Busy_Bit

IFDEF DEBUG

    jnc     SHORT SCSI_Req_Not_Busy
    Debug_Out "ERROR  - SCSI_Exec_Request called with handle #EAX while handle in use."

SCSI_Req_Not_Busy:

ENDIF

    jc	    SHORT SCSI_Req_Error

    mov     [eax.SR_Ref_Data], ebx
    push    esi
    mov     esi, [edx.SCSI_Dev_Req_List]
    VMMcall List_Attach_Tail		    ; attach request to device
    pop     esi 			    ; restore original ESI
    call    SCSI_Process_Next_Request

    popfd
    clc
    ret

SCSI_Req_Error:

    popfd
    stc
    ret

EndProc SCSI_Exec_Request

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	   SERVICE
;
; @asm	    SCSI_Describe_Request | This function takes a SCSI request
;	    descriptor, translates it into a SAB and adds it to the
;	    given request.
;
;   @reg    EAX | request handle
;
;   @reg    EDI | pts to SCSI_Request_Descriptor_Struc
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded
;
;     @flag	CY | Failed
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SCSI_Describe_Request, SERVICE

    pushfd
    cli
    bt	    [eax.SR_State], SCSI_Req_Stat_Busy_Bit

IFDEF DEBUG

    jnc     SHORT SDR_Req_Not_Busy
    Debug_Out "ERROR  - SCSI_Describe_Request called with handle #EAX while handle in use."

SDR_Req_Not_Busy:

ENDIF

    jc	    SHORT SCSI_Req_Error

    push    esi
    push    ebx
    push    ecx
    push    eax

    mov     esi, [eax.SR_SAB_List]
    mov     ecx, [eax.SR_SAB_Curr]	; Q: first description?
    jecxz   SDR_Do_First		; Y: First SAB

; Some request types can't be combined in the same list as any others.

    cmp     [edi.SRDS_Type], SRDS_Type_Immediate
    jae     SHORT SDR_Fail
    mov     eax, ecx
    VMMcall List_Get_Next

IFDEF	DEBUG
   
    jnz	    SHORT SDR_LGN_OK

    Trace_Out "SCSI: Can't get next SAB in list"
    jmp	    SHORT SDR_Fail

SDR_LGN_OK:

ENDIF

    jz	    SHORT SDR_Fail


    mov     ebx, edi			; copy the description to the SAB
    call    SRDS_2_SAB
    jc	    SHORT SDR_Fail

    mov     ebx, eax			; EBX -> SAB
    pop     eax 			; EAX -> request
    mov     ecx, [eax.SR_SAB_Curr]	; ECX -> previous SAB
    mov     [eax.SR_SAB_Curr], ebx
    mov     ecx, [ecx.SAB_SCB_Lin]	; ECX -> previous SCB
    mov     ebx, [ebx.SAB_SCB_Phys]
    mov     [ecx.SCB_Next_Phys], ebx

; we need to set the "chain SCB" option in the previos SCB

    or	    [ecx.SCB_Enable],SCB_Enable_CH

SDR_Done:

    pop     ecx
    pop     ebx
    pop     esi
    popfd
    clc
    ret

SDR_Do_First:

    cmp     [eax.SR_SCB_Phys], 0
    jne     SHORT SDR_Fail
    mov     ebx, [edi.SRDS_Type]
    mov     [eax.SR_Type], ebx

    cmp     [edi.SRDS_Type], SRDS_Type_Immediate
    jb	    SHORT SDR_SAB
    mov     ebx, [edi.SRDS_SCB_Addr]
    mov     [eax.SR_SCB_Phys],ebx
    pop     eax
    jmp     SDR_Done

SDR_SAB:

    VMMcall List_Get_First
    jz	    SHORT SDR_Fail
    mov     ebx, edi			; copy the description to the SAB
    call    SRDS_2_SAB
    jc	    SHORT SDR_Fail
    mov     ebx, eax
    pop     eax
    mov     [eax.SR_SAB_Curr], ebx
    mov     ebx,[ebx.SAB_SCB_Phys]
    mov     [eax.SR_SCB_Phys],ebx
    jmp     SDR_Done

SDR_Fail:

    pop     eax
    pop     ecx
    pop     ebx
    pop     esi
    popfd
    stc
    ret

EndProc SCSI_Describe_Request

;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    SRDS_2_SAB | translates an SRDS into a SAB
;
;   @reg    EAX | pointer to SAB
;
;   @reg    EBX | pointer to SRDS
;
; @rdesc    Register Values at return
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded
;
;     @flag	CY | Failed
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SRDS_2_SAB

    Assert_Ints_Disabled

    push    esi
    push    edi
    push    edx
    push    ecx
    push    eax

; copy the command and lba

    mov     edi, [eax.SAB_SCB_Lin]
    mov     ecx, [ebx.SRDS_Cmd]
    mov     DWORD PTR [edi.SCB_Command], ecx
    mov     ecx, [ebx.SRDS_LBA]
    mov     [edi.SCB_LBA], ecx
    xor     ecx, ecx
    mov     [edi.SCB_Next_Phys], ecx

; copy the three SOSC dwords

    lea     edi, [edi.SCB_Blocks]
    lea     esi, [ebx.SRDS_SOSC]
    mov     ecx,3
    cld
    rep     movsd

    mov     edi, [eax.SAB_SCB_Lin]
    lea     esi, [ebx+SIZE SCSI_Request_Descriptor_Struc]

; copy the buffer addresses

    cmp     [ebx.SRDS_Used], 1		    ; Q: is this a contiguous buffer
    je	    SHORT S2S_Contig_Buffer	    ;	 Y: copy the address

    push    eax 			    ;	 N: copy the S/G list
    mov     ax, [edi.SCB_Command]
    and     eax, 0111111B		    ; mask ND and NS
    cmp     eax, SCSI_Cmd_Rd_Data AND 0111111B
    je	    SHORT S2S_List_OK
    cmp     eax, SCSI_Cmd_Wr_Data AND 0111111B
    je	    SHORT S2S_List_OK
    cmp     eax, SCSI_Cmd_Send_Other_Cmd AND 0111111B
    je	    SHORT S2S_List_OK

    SCSI_Debug_Out "Command cannot take a list of regions."

    pop     eax
    jmp     SHORT S2S_Failed

S2S_Contig_Buffer:

    mov     ecx, [esi]
    mov     [edi.SCB_Buff_Phys], ecx
    mov     ecx, [esi+4]
    mov     [edi.SCB_Data_Len], ecx
    and     [edi.SCB_Enable], NOT SCB_Enable_PT
    jmp     SHORT S2S_Done

S2S_List_OK:

    pop     eax
    or	    [edi.SCB_Enable], SCB_Enable_PT
    mov     ecx, [eax.SAB_SG_Phys]
    mov     [edi.SCB_Buff_Phys], ecx
    movzx   ecx, WORD PTR [ebx.SRDS_Used]
    cmp     ecx, SCSI_SG_Max
    jg	    SHORT S2S_Failed
    shl     ecx, 3			    ; ECX = # of bytes in list
    mov     [edi.SCB_Data_Len], ecx
    shr     ecx, 2
    mov     edi, [eax.SAB_SG_Lin]
    cld
    rep     movsd			    ; copy S/G list

S2S_Done:

    clc

S2S_Exit:

    pop     eax
    pop     ecx
    pop     edx
    pop     edi
    pop     esi
    ret

S2S_Failed:

    stc
    jmp     S2S_Exit

EndProc SRDS_2_SAB

;******************************************************************************
;
; @doc	    INTERNAL	    SCSI	SERVICE
;
; @asm	    SCSI_Get_Request_Status | Returns the status of a SCSI request.
;
;   @reg      EAX | Request Handle
;
; @rdesc    Register Values at return:
;
;   @reg      ECX | Request Status
;
;     @flag	SCSI_Req_Stat_Busy | The busy bit is set between the point
;		at which SCSI_Exec_Request is called (successfully) and the
;		point at which the request is completed and the callback
;		(if there is one) is called.
;
; @uses     FLAGS ECX
;
;******************************************************************************

BeginProc SCSI_Get_Request_Status, SERVICE

    mov     ecx, [eax.SR_State]
    clc
    ret

EndProc SCSI_Get_Request_Status

;******************************************************************************
;
; @doc	    INTERNAL	    SCSI    SERVICE
;
; @asm	    SCSI_Install_Error_Handler | This service allows a client (such
;	    as the BIOS emulator to install a routine which will get called
;	    back when an error occurs on a particular or all devices. The
;	    call back can be called at interrupt time so it must not use
;	    any non-reentrant VMM services.
;
;   @reg      EDX | Device Handle (0 to install on all devices)
;
;   @reg      ESI | Address to call when error occurs. The call back will be
;	      called with EDX set to the ref. data passed to exec_request,
;	      EDI pointing to the TSB of the failed request and BL set to the ISR
;
; @rdesc    Register Values at return:
;
;   @reg    FLAGS | Flags defined at return:
;
;     @flag	CY | Could not install handler
;
;     @flag	NC | handler installed
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SCSI_Install_Error_Handler, SERVICE

    push    eax
    pushfd
    cli
    push    esi
    mov     esi, [SCSI_Error_Handler_List]
    VMMCall List_Allocate
    jc	    SCSI_Install_EH_Error
    VMMCall List_Attach
    mov     [eax.SCSI_EH_Device], edx
    pop     [eax.SCSI_EH_Call_Back]
    popfd
    pop     eax
    clc
    ret

SCSI_Install_EH_Error:

    popfd
    pop     eax
    stc
    ret

EndProc SCSI_Install_Error_Handler


;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	   SERVICE
;
; @asm	    SCSI_Reset_Device | This service issues a reset to the physical
;	    device implied by the device handle. All logical units on the
;	    device are affected. The client VxD assumes all responsibility
;	    for blowing all users of the device pretty much out of the water!
;
;	    This command will skip the devices request queue. The client
;	    will be called back when the reset has been issued
;
;   @reg      EAX | Request Handle
;
;   @reg      EDX | Device Handle
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded. Reset will be issued
;
;     @flag	CY | Failed. Reset not issued
;
;   @reg      EAX | Return Codes TBD
;
; @uses     FLAGS EAX
;
;******************************************************************************

BeginProc SCSI_Reset_Device, Service

    stc
    ret

EndProc SCSI_Reset_Device

;******************************************************************************
;
; @doc	    INTERNAL	  SCSI	   SERVICE
;
; @asm	    SCSI_Set_Device_Timeout | This service sets the adapter timeout
;	    value allowed for the device to complete a command. It does not
;	    affect any other device on the adapter.
;
;	    This command will skip the devices request queue. The client
;	    will be called back when the timeout has been set
;
;   @reg      EAX | Request Handle
;
;   @reg      EDX | Device Handle
;
;   @reg      ECX | Timeout Value  (A timeout value of 0 specifies NO TIMEOUT)
;
;   @reg      EDX | Timeout flags
;
;     @flag	SCSI_Flag_Minutes | Minutes/Seconds flag
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	NC | Succeeded. Timeout will be set
;
;     @flag	CY | Failed. Timeout not set
;
;   @reg      EAX | Return Codes TBD
;
; @uses     FLAGS EAX
;
;******************************************************************************

BeginProc SCSI_Set_Device_Timeout, Service

    stc
    ret

EndProc SCSI_Set_Device_Timeout

VxD_LOCKED_CODE_ENDS

VxD_REAL_INIT_SEG


;******************************************************************************
;
; @doc	    INTERNAL	SCSI	INIT
;
; @asm	    SCSI_Real_Mode_Init | Routine to ensure that we are loading
;	    from a device driver not system.ini
;
;   @reg    AX | VMM VersionNumber
;
;   @reg    EDX | Ref. Data from INT 2F response or 0
;
; @rdesc    Register values at return:
;
;   @reg    EDX | Ref. Data to pass to p-mode init.
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SCSI_Real_Mode_Init



    test    bx, Loading_From_INT2F
    jz	    SHORT SCSI_RMI_Error

    xor     bx, bx
    xor     si, si
    mov     ax, Device_Load_Ok
    ret

;   Not loaded from Int 2Fh -- Can't do this!

SCSI_RMI_Error:

    mov     dx, OFFSET Error_Message
    mov     ah, 9
    int     21h

    xor     bx, bx
    xor     si, si
    mov     ax, Abort_Win386_Load + No_Fail_Message
    ret


%out internationalize here
Error_Message	db  'WINDOWS/386 Configuration Error. You can not load the SCSI Manager device', 0Ah, 0Dh
		db  'from SYSTEM.INI.  To load the SCSI Manager, add it to your CONFIG.SYS file', 0Ah, 0Dh
		db  'as "DEVICE=SCSI.386" and reboot your computer.', 0Ah, 0Dh, "$"



EndProc SCSI_Real_Mode_Init


VxD_REAL_INIT_ENDS

	END
