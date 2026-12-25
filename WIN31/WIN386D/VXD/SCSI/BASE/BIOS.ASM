PAGE 58,132
;******************************************************************************
TITLE BIOS.ASM -
;******************************************************************************
;
;   Copyright (C) Microsoft Corporation 1985-1990. All rights reserved.
;
;   Title:	bios.asm - SCSI BIOS Software Interrupt Trapping/Translation
;			    Routines
;
;   Version:	1.00
;
;   Date:	19-Oct-1989
;
;   Author:	RJW
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   19-Oct-1989 RJW
;
;==============================================================================
;
;   DESCRIPTION:
;
;   CBIOS SERVICE INTERRUPT 4BH
;
;     The Tribble CBIOS provides a set of services for communicating with the
;     adapter. To determine whether the SCSI CBIOS is present, bit 1 of the byte
;     at location 47BH should be tested. If it is 1, the SCSI CBIOS is present
;     and is accessed through INT 4BH with AH = 80H.
;
;   The services provided by the Tribble CBIOS are:
;
;
;   AL = 00H - Get Device Count
;
;	This fn returns the total count of SCSI devices installed
;
;	(DL) - device type indicator
;	       bit 7	 removable media
;	       bit 6-0	 scsi peripheral type (need list)
;
;	on return:
;
;	CF   - set if status is non-zero
;	(AH) - status
;	(CL) - device count
;
;   AL = 01H - Get Device Data
;
;	This fn returns data on the specified SCSI device
;
;	(DL) - device type indicator
;	       bit 7	 removable media
;	       bit 6-0	 scsi peripheral type (need list)
;	(DH) - device index (1 to device count, 0 = first available)
;
;	on return:
;
;	CF   - set if status is non-zero
;	(AH) - status
;	(AL) - device status
;	       bit 5	 set if device allocated
;	       bit 4	 intelligent buffer enabled
;	       bit 3	 IBM type hard disk
;	       bit 2	 Removable media
;	       bit 1	 Defective Device
;	       bit 0	 Device not powered on
;	(BH) - level
;	       bits 7-4  SCB compatibility level (0)
;	       bits 3-0  Adapter Number
;	(BL) - unit number
;	       bits 7-4  physical unit number
;	       bits 3-0  logical unit number
;	(CL) - timeout value
;	       bit 7	 set if count in minutes. clear if count in seconds
;	       bit 6-0	 timeout count
;
;   AL = 02H - Allocate Device
;
;	This fn returns a device key for the specified SCSI device.
;
;	(DL) - device type indicator
;	       bit 7	 removable media
;	       bit 6-0	 scsi peripheral type (need list)
;	(DH) - device index (1 to device count, 0 = first available)
;
;	on return:
;
;	CF   - set if status is non-zero
;	(AH) - status
;	(DX) - device key
;
;   AL = 03H - Deallocate Device
;
;	This fn frees the device associated with the specified key
;
;	(DX) - device key
;
;	on return:
;
;	CF   - set if status is non-zero
;	(AH) - status
;
;   AL = 04H - Send Device SCB
;
;	This fn sends an SCB command to the specified device
;
;	(CL) - SCB type indicator
;	       bit 0	 set for Send Long SCB. clear for send SCB
;	(DX) - device key
;	(ES:BX) - pointer to SCSI Command block.
;
;	on return:
;
;	CF   - set if status is non-zero
;	(AH) - status
;	(AL) - error status
;
;   AL = 05H - Send Device Immediate
;
;	This fn sends an immediate command to the specified device
;
;	(CX,BX) - immediate command (BX contains command word, CX contains
;		  option word)
;	(DX) - device key
;
;	on return:
;
;	CF   - set if status is non-zero
;	(AH) - status
;	(AL) - error status
;
;   AL = 06H - Reset Adapter
;
;	This fn issues a hardware reset to the adapter associated with the
;	specified device.
;
;	(DX) - device key
;
;	on return:
;
;	CF   - set if status is non-zero
;	(AH) - status
;	(AL) - error status
;
;   AL = 07H - Set Timeout Value
;
;	This fn specifies the max. amount of time that the adapter will
;	wait for a device to complete a command.
;
;	(CL) - timeout value
;	       bit 7	 set if count in minutes. clear if count in seconds
;	       bit 6-0	 timeout count (if all 0 - no timeout)
;
;	on return:
;
;	CF   - set if status is non-zero
;	(AH) - status
;	(AL) - error status
;
;   status values
;
;	0	No Error
;	1	Invalid CBIOS function or parameter
;	2	Device Not Allocated
;	3	Device Already Allocated
;	4	Set Feature Control Command Not Allowed - Use Set Timeout
;	5	Adapter Unusable - Adapter Reset Required
;	6	Request Ended In Error - Examine AL
;	7	Adapter Reset Failed - Examine AL
;	8	Adapter Reconfiguration Failed After Reset
;	9	Adapter Timeout Error
;	A	Adapter In Use
;
;   error values
;
;	bit 7	Reset adapter before attempting next command
;	bit 6	Request Command Complete Status to get additional error status
;	bit 5	Reserved
;	bit 4	Bits 3-0 contain Interrupt ID Code
;	bit 3-0 Interrupt ID Code
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.INC
	INCLUDE DEBUG.INC
	INCLUDE VDMAD.INC			; for DMA service defn's
	INCLUDE SCSI.INC
	INCLUDE SCSIINTR.INC
	.LIST

;******************************************************************************
;			       E Q U A T E S
;******************************************************************************

P2L EQU 1

VBIOS_No_error				    EQU 0
VBIOS_Invalid_BIOS_fn			    EQU 1
VBIOS_Device_not_allocated		    EQU 2
VBIOS_Device_already_allocated		    EQU 3
VBIOS_Function_not_allowed		    EQU 4
VBIOS_Adapter_unusable			    EQU 5
VBIOS_Request_ended_in_error		    EQU 6
VBIOS_Adapter_Reset_Failed		    EQU 7
VBIOS_Adapter_reconfig_failed_after_reset   EQU 8
VBIOS_Adapter_Timeout_Error		    EQU 9
VBIOS_Adapter_in_use			    EQU 0AH

;******************************************************************************
;			      D A T A	S E G
;******************************************************************************

VxD_IDATA_SEG

EXTRN SCSI_BIOS_Seg:DWORD

;
; If the following string is located in the SYSTEM.INI file, then we
; assume that ALL addresses and addresses in data structures passed to the
; Generic SCSI BIOS (INT 4BH, FN 80H) are VM linear. Otherwise we assume
; that ALL the addresses are Phyiscal. i.e. That all SCSI DOS device drivers
; in the system are either buffering through a PHYS=LINEAR buffer or are
; calling the Microsoft DMA services.
;

%out internationalize

SCSI_BIOS_Ini_String db "LINEAR_SCSI_INTERFACE", 0

VxD_IDATA_ENDS

VxD_LOCKED_DATA_SEG

IFDEF DEBUG
SCSI_BIOS_Present_Flag	    dd	    0
ENDIF

IFDEF P2L

I4B_Linear		    dd	    0

ENDIF

I4B_Device_Ready_Sem	    dd	    ?
I4B_Reenter_Sem 	    dd	    ?
I4B_SCSI_Handle 	    dd	    ?
I4B_SRDS		    dd	    ?
I4B_ISR 		    db	    ?
I4B_Return_AH		    db	    ?
I4B_Return_Flags	    dw	    ?

BIOS_Key_List		    dd	    ?
Handle_List		    dd	    ?

Alloc_Count		    dd	    ?
Max_Devices		    EQU     32

VBIOS_FN_Table LABEL DWORD

	dd	offset32 VBIOS_Get_Device_Count
	dd	offset32 VBIOS_Get_Device_Data
	dd	offset32 VBIOS_Fn_Not_Supported
	dd	offset32 VBIOS_Fn_Not_Supported
	dd	offset32 VBIOS_Send_SCB
	dd	offset32 VBIOS_Send_Immediate
	dd	offset32 VBIOS_Fn_Not_Supported
	dd	offset32 VBIOS_Fn_Not_Supported

VBIOS_Fn_Max	EQU ($-VBIOS_Fn_Table)/4

VxD_LOCKED_DATA_ENDS

;******************************************************************************
;				  C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
; @doc	    INTERNAL   SCSI	  INIT
;
; @asm	    SCSI_BIOS_Init | Initializes interrupt hooks etc. required to
;	    virtualize the SCSI BIOS
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SCSI_BIOS_Init

; Save the reference data.

    push    edx

; Check whether the BIOS is loaded. If it is, hook int 4B.

    call    SCSI_BIOS_Presence_Test
    jnc     SHORT SBI_BIOS_Present
    pop     edx
    jmp     SBI_Exit

SBI_BIOS_Present:

; Create a semaphore for blocking on int 4B requests and a
; semaphore for avoiding reentrancy problems.

    xor     ecx, ecx
    VMMcall Create_Semaphore
    mov     [I4B_Device_Ready_Sem], eax

    inc     ecx
    VMMcall Create_Semaphore
    mov     [I4B_Reenter_Sem], eax

    push    edx
    xor     edx, edx
    mov     esi, OFFSET32 SCSI_BIOS_Error_Handler
    VxDCall SCSI_Install_Error_Handler
    pop     edx

; Allocate a SCSI request handle for Int 4Bh requests.

    mov     esi, OFFSET32 SCSI_BIOS_Call_Back
    VxDcall SCSI_Allocate_Request_Handle

IFDEF DEBUG

    jnc     SHORT SBI_Got_Handle
    SCSI_Debug_Out "Could not allocate request handle"

SBI_Got_Handle:

ENDIF

    mov     [I4B_SCSI_Handle], eax

; Allocate a SRDS (request descriptor) to go with the request handle. A
; request can have a whole list of descriptors attached to it but for all
; the BIOS requests, we need just one descriptor (except if we're doing
; phys to linear conversion but since this is hack code, we'll only handle
; cases which require a single SRDS)

    mov     eax, SIZE SCSI_Request_Descriptor_Struc + SCSI_SG_Max * 8
    VMMCall _HeapAllocate <eax,HeapZeroInit>

IFDEF DEBUG

    jnc     SHORT SBI_Got_SRDS
    SCSI_Debug_Out "Could not allocate SRDS"

SBI_Got_SRDS:

ENDIF

    mov     [eax.SRDS_Avail], SCSI_SG_Max
    mov     [I4B_SRDS], eax

    push    eax
    push    esi
    mov     eax, 4Bh			    ; # of interrupt to hook
    mov     esi, OFFSET32 SCSI_Int_4BH	    ; Where to call
    VMMcall Hook_V86_Int_Chain		    ; Hook the interrupt
    pop     esi
    pop     eax

IFDEF P2L

; Try to find the "SCSILINEAR" entry in the System.Ini file.  If it is not
; found then assume the addresses passed to the INT 4B interface are physical
; and don't need conversion. Otherwise, assume the addresses are linear
; and do need lin->phys and locking. This code should be junked - it's only in
; here 'cause the early IBM device drivers don't call the DMA services

    push    eax
    push    esi
    push    edi
    push    edx
    mov     edx, [I4B_Linear]
    xor     esi, esi				 ; Look in [WIN386] section
    mov     edi, OFFSET32 SCSI_BIOS_Ini_String	 ; Look for this entry
    VMMcall Get_Profile_String
    mov     [I4B_Linear], edx
    pop     edx
    pop     edi
    pop     esi
    pop     eax

ENDIF

; Get Device handles for any device for which we know the allocation handle

    pop     edx 			    ; Seg:Off of count of allocations
    pushad

; Get the linear address of the DOS device driver info. (the seg:offset was
; is passed as ref. data

    movzx   esi, dx
    shr     edx, 16
    shl     edx, 4
    add     edx, esi			    ; edx is linear address of count

; Allocate memory for a copy of the key list and copy it

    movzx   eax, WORD PTR [edx] 	     ; count of allocations in bytes
    mov     Alloc_Count, eax
    or	    eax, eax
    jz	    SBI_Alloc_Done
    push    edx

    VMMCall _HeapAllocate <eax,HeapZeroInit> ; BIOS handle to VxD handle

IFDEF DEBUG

    or	    eax, eax
    jnz     SHORT SBI_BIOS_Keys_OK

    SCSI_Debug_Out "Heap call failed during init"

SBI_BIOS_Keys_OK:

ENDIF

    mov     [BIOS_Key_List], eax

    mov     ecx, Alloc_Count
    shr     ecx, 1
    mov     edx, [esp]
    add     edx, 2			    ; edx -> driver's BIOS Key List
    mov     esi, edx
    mov     edi, [BIOS_Key_List]
    cld
    rep     movsw

; Allocate memory for the device handles

    mov     eax, Alloc_Count		    ; count of allocations
    shl     eax, 1			    ; device keys are dwords
    VMMCall _HeapAllocate <eax,HeapZeroInit> ; BIOS handle to VxD handle

IFDEF DEBUG

    or	    eax, eax
    jnz     SHORT SBI_Dev_Keys_OK

    SCSI_Debug_Out "Heap call failed during init"

SBI_Dev_Keys_OK:

ENDIF

    mov     [Handle_List], eax

; find the device type list

    pop     edx
    add     edx, 2
    add     edx, Max_Devices * 2
    mov     ecx, Alloc_Count
    shr     ecx, 1
    mov     edi, Handle_List		    ; edi -> Handle List

SBI_AllocMap_Loop:

    jecxz   SBI_Alloc_Done
    push    ecx
    movzx   eax, WORD PTR [edx] 	    ; get device type and index
    mov     ecx, eax
    and     eax, 0FFH			    ; device type in AL
    shr     ecx, 8

    VxDCall SCSI_Get_Device_Handle

IFDEF DEBUG

    jnc     SHORT SBI_Got_Dev_Handle

    SCSI_Debug_Out "Could not locate device"

SBI_Got_Dev_Handle:

ENDIF

    pop     ecx
    dec     ecx

SBI_Alloc_Next:

    mov     [edi], eax
    add     edi, 4
    add     edx, 2
    jmp     SBI_AllocMap_Loop

SBI_Alloc_Done:

    popad
    clc

SBI_Exit:

    ret

EndProc SCSI_BIOS_Init

;******************************************************************************
;
; @doc	    INTERNAL	SCSI	    INIT
;
; @asm	    SCSI_BIOS_Presence_Test
;
; @rdesc    Register values at return
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	Carry Clear | SCSI BIOS enabled
;
;     @flag	Carry Set | SCSI BIOS disabled
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SCSI_BIOS_Presence_Test

    push    edx
    mov     dl, BYTE PTR ds:[SCSI_BIOS_PRESENT]
    bt	    dl, SCSI_BIOS_PRESENT_BIT	   ; Q: Is the BIOS present
    jnc     SHORT SCSI_BIOS_Presence_Exit	;    N: return

IFDEF DEBUG

    mov     SCSI_BIOS_Present_Flag, 1

ENDIF

SCSI_BIOS_Presence_Exit:

    pop     edx
    cmc
    ret

EndProc SCSI_BIOS_Presence_Test

;******************************************************************************
;
; @doc	    INTERNAL	SCSI	    INIT
;
; @asm	    SCSI_BIOS_Get_Device_Code | Given a device type and a device index,
;	    this function returns the corresponding adapter device code
;
;   @reg      EDX | Device Type
;
;   @reg      ECX | Device Index. Specifies the nth device with the given
;	    peripheral type.
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	Carry Clear | Succeeded. Got code
;
;     @flag	Carry Set | Failed. Couldn't get code
;
;   @reg      EDX w/Carry Clear | Device Code
;
;   @reg      EDX w/Carry Set | Return Codes
;
;     @flag	SCSI_RC_Dev_Not_Avail | Device Not Available
;
; @uses     FLAGS
;
; @comm     For now, this routine mucks about in the BIOS data segment to
;	    get the required information. THIS IS NOT RELEASABLE CODE
;
;******************************************************************************

%OUT SCSI_BIOS_Get_Device_Code is BIOS specific - development code only !!!

BeginProc SCSI_BIOS_Get_Device_Code

RMB_Flag  EQU	  <DWORD PTR [EBP-4]>

    enter   4,0
    pushad

    ; Munge around in BIOS DS and SCSI BIOS CS to get the SCSI BIOS DS

    xor     eax, eax
    xor     ecx, ecx

    mov     edi, [SCSI_BIOS_Seg]
    shl     edi, 4
    add     edi, 10AH
    movzx   edi, WORD PTR [edi]
    shl     edi, 4
    add     edi, 0EH
    movzx   edi, WORD PTR [edi]
    shl     edi, 4
    movzx   esi, [edi+0B4H]
    shl     esi, 4
    add     edi, esi			    ; edi -> base of SCSI BIOS data


    ; Search type/count list to find device data - should check weirder cases

    xor     ebx, ebx
    movzx   esi, WORD PTR [edi+0CH]	    ; esi -> first non-direct access device
    test    dl, BIOS_RMB_Mask
    jz	    SHORT SB_GDC_Not_RMB
    mov     ebx, 800H

SB_GDC_Not_RMB:

    mov     RMB_Flag, ebx

    xor     ebx, ebx
    and     dx, 07FH			    ; Q: looking for direct access dev?
    jnz     SHORT SB_GDC_Not_DA 	    ;	 N: search thru type, count list
    add     dh, BYTE PTR [edi+7H]	    ;	 Y: DH is count of direct access
    jz	    SHORT SB_GDC_Not_DA
    movzx   esi, WORD PTR [edi+0AH]	    ; esi -> first direct access device

SB_GDC_Not_DA:

    mov     cl, BYTE PTR [edi+12H]	    ; cl is count of non-direct access
    jecxz   SB_GDC_SearchData		    ; no non-direct access
    movzx   ebx, WORD PTR [edi+14h]	    ; bx -> first device type/count pair

SB_GDC_Type_Loop:

    cmp     [edi][ebx], dl		    ; Q: right device type?
    jz	    SHORT SB_GDC_Got_Type	    ; Y:
    add     al, [edi][ebx]+1		    ; N: al = count devices checked so far
    add     ebx, 2			    ; check next type/count pair
    loop    SB_GDC_Type_Loop
    jmp     SHORT SB_GDC_SearchData	    ; check direct access devices

SB_GDC_Got_Type:

    add     dh, [edi][ebx]+1		    ; dh is count of devices
    shl     eax, 2			    ; bytes of device data to skip
    add     esi, eax			    ; esi = offset of correct device data

    ; Scan device data for matching device

SB_GDC_SearchData:

    add     esi, edi			    ; esi -> correct device data
    mov     cl, dh			    ; CL = device count
    jecxz   SB_GDC_Failed		    ; Any devices of the type?
    xor     ebx, ebx
    mov     eax, RMB_Flag

SB_GDC_Search_RMB:

    mov     al, [esi]			    ; byte 1 of device data has flags
    and     al, 8			    ; in low nibble
    cmp     al, ah			    ; Q: does the RMB flag match?
    jnz     SHORT SB_GDC_NextData	    ;  N: try next device of this type
    inc     ebx 			    ;  Y: test device index
    cmp     ebx, [esp.Pushad_ECX]	    ; Q: is this the requested index?
    je	    SHORT SB_GDC_Found		    ;  Y: we've done it

SB_GDC_NextData:

    add     esi, 4			    ; try next
    loop    SB_GDC_Search_RMB

SB_GDC_Failed:

    popad
    stc
    leave
    ret

SB_GDC_Found:

    xor     edx, edx
    mov     dl, BYTE PTR [esi]		    ; byte 1 has assign code in upper
    shr     dl, 4			    ; nibble
    mov     [esp.Pushad_EDX], edx
    popad
    clc
    leave
    ret

EndProc SCSI_BIOS_Get_Device_Code


VxD_ICODE_ENDS

VxD_LOCKED_CODE_SEG

;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    SCSI_Int_4BH | This procedure virtualizes the SCSI BIOS services
;
;   @reg    EAX | 4Bh (interrupt #)
;
;   @reg    EBX | Current VM handle
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	Carry Clear | Interrupt Eaten
;
;     @flag	Carry Set | Reflect Interrupt to current VM
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SCSI_Int_4BH, High_Freq

    Assert_Cur_VM_Handle ebx

    cmp     [ebp.Client_AH], SCSI_BIOS_FN   ; Q: SCSI BIOS call?
    jne     SHORT I4B_Reflect		    ;	 N: Just reflect it
    cmp     [ebp.Client_AL], SCSI_BIOS_MAX  ; Q: Valid BIOS call?
    jae     SHORT I4B_Reflect		    ;	 N: Just reflect it
					    ;	 Y: Queue the request
IFDEF DEBUG

    mov     ax,[ebp.Client_AX]
    Queue_Out "SCSI BIOS call - #AX"

ENDIF

    mov     eax, [I4B_Reenter_Sem]
    mov     ecx, 1
    VMMcall Wait_Semaphore

; jump to the correct routine to handle the call

    cmp     [ebp.Client_AL], VBIOS_Fn_Max
    ja	    SHORT VBIOS_Fn_Not_Supported
    xor     eax, eax
    mov     al, [ebp.Client_AL]
    mov     [ebp.Client_AX], 0
    and     [ebp.Client_Flags], NOT CF_Mask
    mov     eax, VBIOS_FN_Table[eax*4]
    call    eax
    jnc     SHORT SCSI_I4BH_Done
    or	    [ebp.Client_Flags], CF_Mask

SCSI_I4BH_Done:

    mov     eax, [I4B_Reenter_Sem]
    VMMcall Signal_Semaphore
    clc
    ret

I4B_Reflect:

    stc
    ret

VBIOS_Fn_Not_Supported:

    SCSI_Debug_Out "ERROR:  Unsupported Generic SCSI BIOS function"
    VMMjmp  Crash_Cur_VM

EndProc SCSI_Int_4Bh

;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    SCSI_BIOS_Call_Back |  This function gets called by the SCSI
;	    request services when an INT 4B request has completed
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SCSI_BIOS_Call_Back

    mov     [I4B_ISR], bl			   ; ISR
    mov     eax, [I4B_Device_Ready_Sem]
    mov     ebx, DWORD PTR [eax]
    Queue_Out "Int 4B call-back about to signal semaphore #EAX, #EBX"
    VMMjmp  Signal_Semaphore

EndProc SCSI_BIOS_Call_Back

;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    SCSI_BIOS_Error_Handler |  This function gets called by the SCSI
;	    device when a scsi request fails.
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc SCSI_BIOS_Error_Handler

    mov     [I4B_Return_Flags], CF_Mask
    cmp     bl, SCSI_ISR_Cmd_Err	    ; Invalid Parameter
    je	    SCSI_BIOS_EH_Set_Invalid
    cmp     bl, SCSI_ISR_SW_Sequence_Err    ; Software Sequencing Error
    jne     SCSI_BIOS_EH_Test_For_Fail

SCSI_BIOS_EH_Set_Invalid:

    mov     [I4B_Return_AH], SCSI_BIOS_RC_INVALID_FN
    ret

SCSI_BIOS_EH_Test_For_Fail:

    cmp     bl, SCSI_ISR_Failure
    jne     SCSI_BIOS_EH_Test_For_HW
    mov     [I4B_Return_AH], SCSI_BIOS_RC_REQ_ERROR
    ret

SCSI_BIOS_EH_Test_For_HW:

    cmp     bl, SCSI_ISR_HW_Failure
    jne     SCSI_BIOS_EH_No_Error
    mov     [I4B_Return_AH], SCSI_BIOS_RC_INVALID_FN
    ret

SCSI_BIOS_EH_No_Error:

    mov     [I4B_Return_AH], 0
    ret

EndProc SCSI_BIOS_Error_Handler


;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    VBIOS_Get_Device_Count
;
;   @reg    ebp | Client Registers
;
; @rdesc
;
;   @reg
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc VBIOS_Get_Device_Count

    push    eax
    push    ebx
    xor     eax, eax
    xor     ebx, ebx
    mov     al, [ebp.Client_DL]
    VxDCall SCSI_Get_Peripheral_Count
    mov     [ebp.Client_CL], al
    pop     ebx
    pop     eax
    clc
    ret

EndProc VBIOS_Get_Device_Count

;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    VBIOS_Get_Device_Data
;
;   @reg    ebp | Client Registers
;
; @rdesc
;
;   @reg
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc VBIOS_Get_Device_Data

    push    eax
    push    ebx
    push    ecx
    push    edx

    xor     eax, eax
    xor     ebx, ebx
    xor     ecx, ecx
    mov     al, [ebp.Client_DL]
    mov     cl, [ebp.Client_DH]
    VxDCall SCSI_Get_Device_Handle
    jc	    SHORT VGDD_Failed
    VxDCall SCSI_Get_Device_Parameters
    mov     [ebp.Client_AL],al
    mov     [ebp.Client_BX],bx
    mov     [ebp.Client_CL],cl
    clc

VGDD_Exit:

    pop     edx
    pop     ecx
    pop     ebx
    pop     eax
    ret

VGDD_Failed:

    mov     [ebp.Client_AH], VBIOS_Invalid_BIOS_fn
    stc
    jmp     VGDD_Exit

EndProc VBIOS_Get_Device_Data

;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    VBIOS_Send_SCB | Handle a BIOS SCB request
;
;   @reg    EBP | Client Registers
;
; @rdesc
;
;   @reg
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc VBIOS_Send_SCB

; Translate the BIOS handle to it's SCSI VxD device handle equivalent

    push    eax
    push    ebx
    push    ecx
    push    edx
    push    edi
    push    esi

    mov     ax, [ebp.Client_DX] 	    ; EAX = BIOS device key
    call    Convert_Key_2_Handle	    ; find the corresponding device
					    ; handle
    jc	    SHORT VSS_Exit		    ; invalid device key
    mov     edx, eax			    ; EDX = Device Handle

    mov     edi, [I4B_SRDS]		    ; EDI -> request descriptor

IFDEF P2L

    cmp     [I4B_Linear], 0		    ; Q: Do we have to do phys->lin?
    jne     SHORT VSS_P2L		    ; Y: convert SCBs to requests
					    ; N: pt. SRDS at SCB
ENDIF

    bt	    [ebp.Client_CL], 0		    ; Long SCB or normal SCB?
    jnc     SHORT VSS_Client_SCB		       ; Normal SCB
    mov     [edi.SRDS_Type], SRDS_Type_Client_Long_SCB ; Long SCB
    jmp     SHORT VSS_Send_Client

VSS_Client_SCB:

    mov     [edi.SRDS_Type], SRDS_Type_Client_SCB

VSS_Send_Client:

    Client_Ptr_Flat esi, es, bx 	    ; Get a pointer to the SCB

    mov     [edi.SRDS_SCB_Addr], esi

    VMMcall Get_Cur_VM_Handle
    call    VSS_Exec
    clc

VSS_Exit:

    pop     esi
    pop     edi
    pop     edx
    pop     ecx
    pop     ebx
    pop     eax

    ret

IFDEF P2L

VSS_P2L:


; Note : I don't handle TSB right!

    Client_Ptr_Flat esi, es, bx 	    ; Get a pointer to the SCB

    test    [esi.SCB_Enable], SCB_Enable_PT ; Does this command have an S/G list?
    jnz     VSS_Not_Supported
    cmp     [esi.SCB_Next_Phys], 0	    ; Is the command linked
    jne     VSS_Not_Supported

    bt	    [ebp.Client_CL], 0		    ; SCB or long SCB
    jnc     SHORT VSS_SCB
    mov     [edi.SRDS_Type], SRDS_Type_Long_SCB
    mov     ecx, [esi.SCB_LBA]		    ; SCSI command length
    push    edi
    push    esi
    lea     edi, [edi.SRDS_SOSC]
    lea     esi, [esi.SCB_Blocks]
    cld
    rep     movsb
    pop     esi
    pop     edi

    jmp     SHORT VSS_Send_SRDS

VSS_SCB:

    mov     [edi.SRDS_Type], SRDS_Type_SCB  ; Copy SCB info to the SRDS
    mov     eax, DWORD PTR [esi.SCB_Blocks]
    mov     DWORD PTR [edi.SRDS_Blocks], eax

VSS_Send_SRDS:

    mov     eax, DWORD PTR [esi.SCB_Command]
    mov     [edi.SRDS_Cmd], eax
    mov     eax, DWORD PTR [esi.SCB_LBA]
    mov     [edi.SRDS_LBA], eax

; Get a pointer to the xfer buffer

    mov     eax, [esi.SCB_Buff_Phys]
    add     eax, [ebx.CB_High_Linear]	    ; assumes coming from V86 mode!

;   Lock the memory

    mov     [edi.SRDS_Linear], eax
    mov     eax, [esi.SCB_Data_Len]
    or	    eax, eax
    jz	    VSS_No_Scatter
    mov     [edi.SRDS_Size], eax

    push    edi 			    ; save the ptr to the SRDS
    push    edx
    lea     edi, [edi.SRDS_Size]	    ; set EDI to pt to the EDDS
    VMMcall Get_Cur_VM_Handle
    xor     eax, eax
    VxDcall VDMAD_Scatter_Lock

IFDEF DEBUG

    jnc     SHORT VSS_Scatter_OK
    Debug_Out "Error during scatter_lock in INT 4B emulator"

VSS_Scatter_OK:

ENDIF

    pop     edx
    pop     edi

VSS_No_Scatter:

    call    VSS_Exec

    lea     edi, [edi.SRDS_Size]	    ; set EDI to pt to the EDDS
    or	    edi, edi
    clc
    jz	    VSS_Exit
    xor     eax, eax
    VxDCall VDMAD_Scatter_Unlock

    clc
    jmp     VSS_Exit


ENDIF

VSS_Not_Supported:

    SCSI_Debug_Out "ERROR: Can't translate SCB!"
    VMMCall Crash_Cur_VM
    jmp     VSS_Exit

EndProc VBIOS_Send_SCB


;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    VSS_Exec | Executes a SCSI request then blocks until it completes
;
;   @reg    EDX | Device Handle
;
;   @reg    EDI | SRDS
;
; @uses     FLAGS EAX ECX
;
;******************************************************************************

BeginProc VSS_Exec

    push    ebx

    mov     [I4B_Return_Flags], 0
    mov     [I4B_Return_AH], 0

    mov     eax, [I4B_SCSI_Handle]
    VxDcall SCSI_Describe_Request
    VxDCall SCSI_Exec_Request

; Wait for it to complete

    mov     eax, [I4B_Device_Ready_Sem]
    mov     ecx, (Block_Svc_Ints OR Block_Enable_Ints)
    VMMCall Wait_Semaphore

    pop     ebx
    mov     ecx, [ebx.CB_Client_Pointer]
    mov     al, [I4B_ISR]
    mov     [ecx.Client_AL], al
    or	    [ecx.Client_AL], 10000B
    mov     al, [I4B_Return_AH]
    mov     [ecx.Client_AH], al
    mov     ax, [I4B_Return_Flags]
    or	    [ecx.Client_Flags], ax

EndProc VSS_Exec


;******************************************************************************
;
; @doc	    INTERNAL	    SCSI
;
; @asm	    Convert_Key_2_Handle | Convert a BIOS key into a SCSI VxD
;	    device handle ( this may be a macro someday)
;
;   @reg    AX | BIOS Key
;
;   @reg    EBP | client registers
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	Carry Clear | BIOS Handle Returned.
;
;     @flag	Carry Set | Invalid BIOS Handle
;
;   @reg      EAX w/ Carry Clear | Device Handle
;
; @uses     FLAGS EAX
;
;******************************************************************************

BeginProc Convert_Key_2_Handle

    push    ecx
    push    edi
    mov     ecx, Alloc_Count
    mov     edi, BIOS_Key_List
    repne   scasw
    jnz     SHORT Convert_Failed
    dec     edi
    dec     edi 		    ; edi -> key
    sub     edi, BIOS_Key_List	    ; edi = offset of key in words
    shl     edi, 1		    ; convert to dwords
    add     edi, Handle_List
    mov     eax, [edi]
    clc

Convert_Exit:

    pop     edi
    pop     ecx
    ret

Convert_Failed:

    mov     [ebp.Client_AH], VBIOS_Invalid_BIOS_fn
    stc
    jmp     Convert_Exit

EndProc Convert_Key_2_Handle

;******************************************************************************
;
; @doc	    INTERNAL	SCSI
;
; @asm	    VBIOS_Send_Immediate
;
;   @reg    ebp | Client Registers
;
; @rdesc
;
;   @reg
;
; @uses     FLAGS
;
;******************************************************************************

BeginProc VBIOS_Send_Immediate

; Translate the BIOS handle to it's SCSI VxD device handle equivalent

    push    eax
    push    ecx
    push    edx
    push    edi
    push    esi

    mov     ax, [ebp.Client_DX] 	    ; EAX = BIOS device key
    call    Convert_Key_2_Handle	    ; find the corresponding device
					    ; handle
    jc	    SHORT VSI_Exit		    ; invalid device key
    mov     edx, eax			    ; edx = Device Handle

    mov     edi, [I4B_SRDS]

    mov     [edi.SRDS_Type], SRDS_Type_Immediate

    shrd    esi, ebx, 16
    shrd    esi, ecx, 16

    mov     [edi.SRDS_Immediate], esi

    VMMcall Get_Cur_VM_Handle
    call    VSS_Exec
    clc

VSI_Exit:

    pop     esi
    pop     edi
    pop     edx
    pop     ecx
    pop     eax
    ret

EndProc VBIOS_Send_Immediate



VxD_LOCKED_CODE_ENDS


	END
