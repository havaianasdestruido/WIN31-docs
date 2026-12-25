PAGE 58,132
;******************************************************************************
TITLE FASTDISK.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	FASTDISK.ASM -
;
;   Version:	1.00
;
;   Date:	28-Apr-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   28-Apr-1989 RAL
;   06-Jun-1989 RAL Call-back VxD when read/write completes
;   20-Dec-1989 RJW SCSI Version
;   19-Oct-1990 AC  Removed link to the local INT 13H translator
;   19-Oct-1990 AC  Interfaced with BlockDev
;   29-Oct-1990 AC  BDDs now allocated dynamically
;   12-Nov-1990 AC  Bug fixes in VHD_Read_Write procedure
;   12-Nov-1990 AC  Added VHD_Chain_Command procedure
;
;==============================================================================

    .386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

    .XLIST
    INCLUDE VMM.INC
    INCLUDE VPICD.INC
    INCLUDE DEBUG.INC
    INCLUDE SCSI.INC
    INCLUDE VDMAD.INC
    INCLUDE BLOCKDEV.INC
    .LIST

;    Create_VHD_Service_Table EQU True

    INCLUDE FASTDISK.INC

    PUBLIC  VHD_Drive_Info
    PUBLIC  VHD_First_Drive
    PUBLIC  VHD_Drive_Count
    PUBLIC  VHD_System_Drive_Count

;******************************************************************************
;	       V I R T U A L   D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device SCSIFD, VHD_Major_Ver, VHD_Minor_Ver, VHD_Control, \
                       SCSIFD_Device_ID, SCSIFD_Init_Order


;******************************************************************************
;			       E Q U A T E S
;******************************************************************************


;******************************************************************************


VxD_LOCKED_DATA_SEG

; VHD_SRDS : Ptr to a SCSI_Request_Descriptor_Struc. (See SCSI.INC). All
;	    requests to SCSI hard drives are described using this
;	    structure.

VHD_SRDS		    dd	    0

; VHD_EDDS : A VDMAD EDDS structure block. This block is used to build up
;	     Scatter-Gather lists before moving them over to the SRDS

VHD_EDDS		    dd	    0

; Num_SABs: Maximum number of SABs that will be built into one Rquest handle.
;	    We will set this value so that we can cover all INT 13h calls
;	    by one request to the SCSI Master. Other commands may have to
;	    be broken up into multiple requests.

Num_SABs		    dd	    ?

; SG_Max :  Maximum number of Address/Length pairs allowed in a SCSI Request
;	    Descriptor. Returned by SCSI_Get_Version

SG_Max			    dd	    ?

; VHD_Drive_Handles : Array of SCSI Device Handles for all devices of
;	    peripheral type 0 (Direct Access) with the IBM compatible flag set

VHD_Drive_Handles	    dd	    ?

; VHD_Drive_Count : Number of handles in VHD_Drive_Handles

VHD_Drive_Count 	    dd	    0

; VHD_First_Drive : INT 13 drive index of first IBM compatible SCSI drive
;	     in system.

VHD_First_Drive 	    dd	    80H

; VHD_System_Drive_Count : Number of IBM compatible hard drives in system

VHD_System_Drive_Count	    dd	    0H

; VHD_Drive_Info : Array of Drive_Info structures for ALL drives in system

VHD_Drive_Info		    dd	    ?

; Services_Inited : Flag set if VxD has been initialized

Services_Inited 	    db	    0

; define drive names and a table to access them based on a drive index

IBMSCSI_Name_0		db	"IBMSCSI0", 0
IBMSCSI_Name_1		db	"IBMSCSI1", 0

SCSIDriveNameTable label dword

	dd	OFFSET32 IBMSCSI_Name_0
	dd	OFFSET32 IBMSCSI_Name_1

;----------------------------------------------------------------------------;

VxD_LOCKED_DATA_ENDS




;==============================================================================

VxD_ICODE_SEG

;******************************************************************************
;
; @doc	    INTERNAL	VHD	(SCSI)
;
; @asm	    VHD_Device_Init | VxD Device Init Function
;
;   @reg      EBX | System VM handle
;
; @rdesc    Register values at return:
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	Carry Clear | Initialization Succeeded
;
;     @flag	Carry Set | Initialialization Failed - abort device load
;
; @uses   ALL
;
;******************************************************************************

BeginProc VHD_Device_Init

    cmp     [Services_Inited],0 	    ; Q: Already inited services?
    je	    short VDI_Do_Init		    ;  N: Proceed with initialization
    jl	    [VHD_Init_AbortLoad]	    ;  Y: Previous init failed. return
					    ;	  w /error
    clc 				    ;  Y: return, no error
    ret

VDI_Do_Init:

; Get the INT 13 info. for each of the drives in the system. Currently,
; this must be done before the SCSI VxD is initialized since the SCSI
; BIOS queries the SCSI adapter which would cause a fault if the SCSI
; VxD had already trapped the ports.

    call    VHD_Init_Drive_Strucs
    jc	    VHD_Init_AbortLoad

; Call the BlockDev VxD to check that it is around and initialized

    VxDcall BlockDev_Get_Version 	;get BlockDev version number
    cmp     eax,0			;is it around ?

IFDEF DEBUG

    jne     SHORT VHD_Init_BlockDev_OK	;yes blockdev is present
    Debug_out "Error during FastDisk Init - The BlockDev VxD is not loaded."

VHD_Init_BlockDev_OK:

ENDIF

    je	    VHD_Init_AbortLoad		;cannot proceed without blockdev

; Call SCSI VxD to check that it is around and initialized.

    VxDcall SCSI_Get_Version
    cmp     eax,0

IFDEF DEBUG

    jne     SHORT VHD_Init_SCSI_OK
    Debug_out "Error during FastDisk Init - The SCSI VxD is not loaded."

VHD_Init_SCSI_OK:

ENDIF

    je	    VHD_Init_AbortLoad

; SCSI_Get_Version returns the max. number of addr./length pairs per
; request in EDX.

    mov     [SG_Max], edx

; Allocate memory for the SCSI Request Descriptor. Note that the  SRDS
; is identical to an Extended DMA Descriptor Structure from SRDS_Size on
; down. This means that you can do scatter/gather locks without copying
; buffer info. around

    push    edx
    shl     edx, 3			    ; each addr/length pair is 8 bytes
    add     edx, SIZE SCSI_Request_Descriptor_Struc
    VMMcall _HeapAllocate <edx, HeapZeroInit>
    pop     edx
    or	    eax, eax
    jz	    VHD_Init_AbortLoad
    mov     [VHD_SRDS], eax

; allocate a EDDS block

    push    eax
    push    edx				    ;save
    shl	    edx,3			    ;each addr/length pair is 8 bytes
    add	    edx, SIZE Extended_DDS_Struc
    VMMcall _HeapAllocate <edx, HeapZeroInit>
    mov	    [VHD_EDDS],eax		    ;save address
    or	    eax,eax			    ;could an allocation be made ?
    pop	    edx				    ;get back the SG_Max value
    mov     [eax.DDS_Avail], dx		    ;Addr/Length pairs	available in EDDS
    pop	    eax				    ;restore registers
    jz	    VHD_Init_AbortLoad		    ;alloc failed, can't continue

; Initialize the bits of the SRDS which don't change.

    mov     [eax.SRDS_Avail], dx	    ; Addr/Length pairs
    mov     [eax.SRDS_Block_Len], 512	    ; All IBM drives
    mov     [eax.SRDS_Type], SRDS_Type_SCB  ; All read and write requests are
					    ; SCB requests

; Get the SCSI device handle for each IBM type, SCSI fixed disk in the
; system. First, get the number of SCSI fixed disks or to be more
; precise, the number of SCSI direct-access devices (Peripheral Type 0)

    xor     eax, eax			    ; device type = Direct-Access = 0
    VxDCall SCSI_Get_Peripheral_Count
    or	    eax, eax

IFDEF DEBUG

    jnz     SHORT VHD_Init_SCSI_Drives_NZ
    Debug_Out " There are no SCSI Hard Drives in your System."

VHD_Init_SCSI_Drives_NZ:

ENDIF

    jz	    SHORT VHD_Init_AbortLoad		    ; NO SCSI Drives!!
    mov     [VHD_Drive_Count], eax

; ASSUME that the SCSI drives are the LAST drives in the system so the
; first SCSI drive has index
;
;      80H + # of drives in system - # of SCSI drives in system
;
; This assumption may not hold on systems with SCSI drives and some
; other drives other than ESDI.

    sub     [VHD_First_Drive], eax

; Allocate memory for storing the SCSI device handles of the drives.
; Note that the VHD_Drive_Info array contains parametes for EVERY INT13
; drive in the system but the drive handle array is only for SCSI drives.

    shl     eax, 2			    ; A handle is a DWORD
    VMMCall _HeapAllocate <eax,HeapZeroInit>
    or	    eax, eax
    jz	    SHORT VHD_Init_AbortLoad

    mov     [VHD_Drive_Handles], eax
    mov     ebx, eax			    ; Preserve address of array
    mov     ecx, [VHD_Drive_Count]

; For each SCSI drive, get the corresponding device handle from the SCSI
; VxD. This handle must be given when submitting requests to the SCSI VxD.
; We will also register each SCSI drive with the BlockDev VxD

VHD_Init_Get_Device_Loop:

    xor     eax, eax			    ; EAX = device type = 0
    VxDCall SCSI_Get_Device_Handle

IFDEF DEBUG

    jnc     SHORT VHD_Init_Handle_Chk
    Debug_Out "Error during FastDisk Init - Drive count does not match drives available"

VHD_Init_Handle_Chk:

ENDIF

    jc	    SHORT VHD_Init_AbortLoad
    push    ecx 			    ; current drive index
    push    ebx 			    ; Drive_Handle Array
    push    eax 			    ; device handle
    VxDCall SCSI_Get_Device_Parameters
    test    eax, 1000B			    ; Q:IBM type bit set in status?
    pop     eax
    pop     ebx
    pop     ecx
    jz	    SHORT VHD_Init_Get_Next_Device  ;  N: try next drive
    mov     [ebx][ecx*4-4], eax 	    ;  Y: save handle. Note first
					    ;	  index is 1 not 0
VHD_Init_Get_Next_Device:

    loop    VHD_Init_Get_Device_Loop

; now initialize the BDDs and register the SCSI devices with the BlockDev VxD

    call    VHD_Init_BDDs		    ; initialize all SCSI BDDs
    jc	    SHORT VHD_Init_AbortLoad  	    ; something went wrong!
    inc     [Services_Inited]		    ; Flag that services are now OK
    clc					    ; successful
    ret					    ; done.

VHD_Init_AbortLoad:

    mov     [Services_Inited], -1
    stc 				    ; Tell VMM to never call us
    ret

EndProc VHD_Device_Init
;******************************************************************************
;
; @doc	    INTERNAL	VHD	(SCSI)
;
; @asm	    VHD_Init_Drive_Strucs | Allocates and initializes the
;	    VHD_Drive_Info array.
;
;   @reg    ECX | SYSTEM (INT 13) drive count
;
;   @reg      FLAGS | Flags defined at return:
;
;     @flag	Carry Clear | Initialization Succeeded
;
;     @flag	Carry Set | Initialialization Failed - abort device load
;
; @uses     FLAGS EAX EBX ECX EDX
;
;******************************************************************************

BeginProc VHD_Init_Drive_Strucs

; get the total number of hard disks in the system first

    mov     ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
    VMMcall Begin_Critical_Section
    Push_Client_State
    VMMcall Begin_Nest_V86_Exec

; get the number of INT 13H drives first.

    mov     [ebp.Client_AH], 08H	     	;INT 13H/Get Drive Parameters
    mov     [ebp.Client_DL], 80h		;for hard disks
    mov     eax, 13H				;interrupt number
    VMMcall Exec_Int

; get the number of drives and save the value.

    movzx   ecx, [ebp.Client_DL]		;get number of drives
    mov     [VHD_System_Drive_Count], ecx   	; Save the number of drives.

; Set VHD_First_Drive to the index of the last drive in the
; system + 1. ie. assume no SCSI drives.

    add     [VHD_First_Drive], ecx	

; end the critical section and nested execution.

    VMMcall End_Nest_Exec
    Pop_Client_State
    VMMcall End_Critical_Section

; Allocate the array for storing the information about the drives

    mov     eax, SIZE VHD_Disk_Info_Struc
    mul     ecx
    mov     ebx, ecx			    ; Preserve the drive count

    VMMCall _HeapAllocate <eax,HeapZeroInit>
    or	    eax, eax
    jnz     SHORT VIDS_Array_NZ
    Debug_Out "Disk Info Array Allocation Failed"
    stc
    ret

VIDS_Array_NZ:

    mov     VHD_Drive_Info, eax

; Use the BIOS to get the drive parameters for each INT 13 Drive

    mov     ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
    VMMcall Begin_Critical_Section
    Push_Client_State
    VMMcall Begin_Nest_V86_Exec

    mov     ecx, ebx

VIDS_Int13_Loop:

    jecxz   VIDS_Int13_Loop_Done	    ; no more INT 13H drives
    dec     ecx
    lea     ebx, [ecx+80h]

; Call INT 13, function 8 to get drive parameters.

    mov     [ebp.Client_AH], 08H
    mov     [ebp.Client_DL], bl
    mov     eax, 13H
    VMMcall Exec_Int

; calculate offset to drive info structure wuithin the block we allocated

    mov     eax, SIZE VHD_Disk_Info_Struc
    mul     ecx
    mov     ebx, eax			    ; EBX = offset to drive info
    add     ebx, [VHD_Drive_Info]

; save the parameters returned from the INT 13H call.
;  The low 8 bits of the max. cylinder are in clients CH and the high order
;  2 bits are in client CLs high bits.
;  The max. sector value is in the low 6 bits of clients CL
;  The max. head number is in clients DH

    movzx   eax, [ebp.Client_CX]	    ; get max. cyl.
    mov     edx, eax
    shr     al, 6
    ror     ax, 8
    add	    eax,2
    mov     [ebx.DIS_Max_Cyl], eax

    and     edx, 111111b		    ; get max. sector
    mov     [ebx.DIS_Sec_Per_Track], edx

    movzx   eax, [ebp.Client_DX]	    ; get max. head
    shr     ax, 8
    inc     eax
    mov     [ebx.DIS_Num_Heads], eax

    jmp     VIDS_Int13_Loop

VIDS_Int13_Loop_Done:

    VMMcall End_Nest_Exec
    Pop_Client_State
    VMMcall End_Critical_Section

    clc
    ret

EndProc VHD_Init_Drive_Strucs
;****************************************************************************
; VHD_Init_BDDs:								
;		
; This routine registers all the SCSI drives with the BlockDev.
;----------------------------------------------------------------------------
BeginProc VHD_Init_BDDs,PUBLIC

	pushad				;save registers

; get the INT 13H ID of the first SCSI drive and the number of SCSI drives

	mov	ebx,[VHD_First_Drive]	;ID of first SCSI drive
	sub	ebx,80h			;convert it to a index startint at 0
	mov	ecx,[VHD_DRIVE_COUNT]	;number of SCSI drives

VHD_IBDD_Loop:

; allocate a fresh BDD for this SCSI drive.

	push	ecx
	mov	eax,SIZE VHD_Private_BDD
    	VMMCall _HeapAllocate <eax,HeapZeroInit>
	pop	ecx
	or	eax, eax
	jz	VHD_Init_BDDs_Err		;cannot proceed.
	mov	edi,eax				;have the address in EDI

;------------------------------------------------------------------------------
;   Fill in the easy parts first
;------------------------------------------------------------------------------

	mov	esi,[SCSIDriveNameTable][ebx]	;get the name for the drive
	mov	[edi.BDD_Flags], BDF_Int13_Drive OR BDF_Writeable OR BDF_Serial_Cmd
	mov	DWORD PTR [edi.BDD_Name_Ptr], esi
	mov	[edi.BDD_Sector_Size], 512
	add	bl,80h							
	mov	[edi.BDD_Int_13h_Number], bl
	sub	bl,80h
	mov	[edi.BDD_Device_Type], BDT_Fixed_Disk
	mov	[edi.BDD_Command_Proc], OFFSET32 VHD_Command
	mov	[edi.BDD_Sync_Cmd_Proc], OFFSET32 VHD_Sync_Command

;------------------------------------------------------------------------------
;
;   Now suck information out of the VHD_Disk_Info_Struc and fill in the rest.
;
;------------------------------------------------------------------------------
	
   	mov     eax, SIZE VHD_Disk_Info_Struc	;size of the structure
    	mul     ebx				;current SCSI drive number	
        add     eax, [VHD_Drive_Info]		;EAX = actual address
	
; get the information about the number of cylinders, heads and sects/track

	mov	edx, [eax.DIS_Max_Cyl] 		;get the max Cylinder number
	inc	edx				;BlockDev expects this (????)
	mov	[edi.BDD_Num_Cylinders],edx	;save in the BDD
	mov	edx, [eax.DIS_Num_Heads] 	;# of heads
	mov	[edi.BDD_Num_Heads], edx 	;save it
	mov	edx, [eax.DIS_Sec_Per_Track]	;# sects/track
	mov	[edi.BDD_Num_Sec_Per_Track],edx	;save it

; calculate the last sector number.

	mov	eax, [edi.BDD_Num_Cylinders]
	imul	eax, [edi.BDD_Num_Heads]
	imul	eax, [edi.BDD_Num_Sec_Per_Track]
	dec	eax		   	    	;total number of sectors
	mov	dword ptr [edi.BDD_Max_Sector],eax;save it in BDD

; now allocate a request handle for this drive from the SCSI master.

	push	ecx				;save # devices

; allocate a Error_Handler for the device.

	mov	edx,[VHD_Drive_Handles]		;array containing device handles
	mov	edx,[eax+ebx*4]			;associated device handle
	mov	esi,OFFSET32 VHD_Error_Handler	;our error handler
	VxDcall	SCSI_Install_Error_Handler	;install the handler
	jnc	SHORT VHD_I_BDDs_EH_Installed	;Error Handler installed.

; we failed to install an error handler. We cannot proceed.

	Debug_Out "SCSIFD: Error Handler cannot be installed"
	pop	ecx				;balance the stack
	jmp	SHORT Vhd_Init_BDDs_Err		;exit

VHD_I_BDDs_EH_Installed:

; we will allocate the number of SABs such that the largest INT 13H request
; can be satisfied in one request. We can specify upto 255 sectors on an 
; int 13 read and this could span 33 pages. The number of scatter-gather
; nodes in a SAB is [SG_Max]. Based on this we will calculate the number
; of SABs that are required.

	mov	eax,33				;33 pages for max INt 13H call
	xor	edx,edx				;for the 'IDIV'
	idiv	[SG_Max]			;get number of SABs
	inc	eax				;round it up.
	mov	[Num_SABs],eax			;save it
	mov	ecx,eax			        ;parameter in ECX
	mov	esi,OFFSET32 VHD_Cmd_Complete	;call back address
	VxDCall	SCSI_Allocate_Request_Handle	;allocate a request handle
	mov	[edi.BDP_Request_Handle],eax	;save the handle


; now register the device with BlockDev

	VxDCall	BlockDev_Register_Device	;register the device
	pop	ecx				;get back number of devices

; do the same for the other SCSI drives in the system

	inc	ebx				;next SCSI drive
	dec	ecx				;one more drive done
	jnz	VHD_IBDD_Loop			;do for all the drives
	popad					;reatore all registers
	clc					;successful
	ret

VHD_Init_BDDs_Err:

	popad					;restore saved registers
	stc					;error return
	ret

EndProc VHD_Init_BDDs
;*******************************************************************************


VxD_ICODE_ENDS


VxD_LOCKED_CODE_SEG


;******************************************************************************
;
; @doc	    INTERNAL	VHD	(SCSI)
;
; @asm	    VHD_Control | Your average VxD control function
;
; @uses
;
;******************************************************************************

BeginProc VHD_Control

    Control_Dispatch Device_Init, VHD_Device_Init
    clc
    ret

EndProc VHD_Control
;******************************************************************************
;
;   VHD_Sync_Command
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

BeginProc VHD_Sync_Command

	.ERRNZ BD_SC_Get_Version

	or	ax, ax
	jnz	SHORT VHD_SC_Return_Error
;
;   Get version call
;
	mov	ax, (VHD_Major_Ver*100h)+VHD_Minor_Ver
	clc
	ret

;
;   Command not supported by this device
;
VHD_SC_Return_Error:
	stc
	ret

EndProc VHD_Sync_Command
;******************************************************************************
; VHD_Command:								     
;
; DESCRIPTION:
;	This is the entry point called by BlockDev when a command is sent 
;       to one of the SCSI drives. We will handle only READ/WRITE commands.
;
; ENTRY:
;	EDI -> Block Device Descriptor
;	ESI -> Command block
;==============================================================================

BeginProc VHD_Command, PUBLIC

	pushad					;save all resgistes

; fill in the pointer to the the current command in the private part of the
; BDD. Also, initialize the BDP_Next_Scatter_Gather_Node to 0.

	mov	[edi.BDP_Command_Block],esi	;save command block pointer

; parse the command and call the internal routines

	cmp	[esi.BD_CB_Command],BDC_Cancel	;cancel or higher ?
	jae	SHORT VHD_Command_Err	    	;error.

; we are going to access the disk, turn the disk light on.
		     
	in	al,92h				;get the value of the port
	or	al,40h				;bit to set disk light on
	out	92h,al				;disk lights set on.

; reset the status field in the command block to 0.

	mov	[esi.BD_CB_Cmd_Status],0	;start with no error

; depending on the command, execute either a read or a write request

	cmp	[esi.BD_CB_Command],BDC_Read	;read request ?
	jz	SHORT VHD_Command_Read		;yes.

	mov	edx, SCSI_Cmd_Wr_Data		;write request
	call	VHD_Read_Write			;call local service
	jmp	SHORT VHD_Command_Ret		;done.

VHD_Command_Read:

	mov	edx,SCSI_Cmd_Rd_Data		;assume read
	call	VHD_Read_Write			;call local service

VHD_Command_Ret:

; did we succeed in geting the command through to the SCSI master ?

	jnc	SHORT VHD_Command_Done		;yes.

VHD_Command_Err:

; we could not submit the command to the SCSI VxD. Fill in an appropriate
; error return code and jump off to the command complete code.

	Trace_Out "SCSIFD: Command for block #ESI can't be processed"
	popad					;restore
	mov	[esi.BD_CB_Cmd_Status],BDS_Invalid_Command
	mov	edx,edi				;pointer to BDD as ref data
	jmp	VHD_Cmd_Complete		;clean up

VHD_Command_Done:

	popad					;restore
	clc					;successful
	ret

EndProc VHD_Command
;******************************************************************************
; VHD_Chain_Command:								     
;
; DESCRIPTION:
;	This is an entry point scheduled as an event from the VHD_Cmd_Complete
;  	routine when we are breaking up a long request into sub requests 
;	because we have run out of SABs. This will simply jump off to 
;	VHD_Command after setting up EDI and ESI to what VHD_Command expects
;
; ENTRY:
;	EDX -> Block Device Descriptor
; EXIT:
;	Jmps off to VHD_Command
;==============================================================================
BeginProc VHD_Chain_Command,PUBLIC

; set up EDI to point to BDD, ESI to the partially completed command block
; and jump off to VHD_Command

	mov	edi,edx				;points to BDD
	mov	esi,[edi.BDP_Command_Block]	;-> partial command block
	jmp	SHORT VHD_Command		;complete the command

EndProc VHD_Chain_Command
;******************************************************************************
;
; VHD_Read/VHD_Write:
;
;   DECSRIPTION: 
;
;	These routine call the SCSI Master VxD to read or write a series of 
;	sectors from the SCSI fast disk. 
;
;   ENTRY:
;	
;	EDX - Command Code (SCSI_Cmd_Rd_Data | SCSI_Cmd_Wr_Data)
;	EDI - BDD identifying the disk drive on which the operation is to
;	      be carried out.
;	ESI - Command Block identifying the details of the operation.
;
;   EXIT:
;
;	CF Clr - On Success.
;	CF Set - On Error.
;
;	EDX    - Command Code
;	EDI    - Entry tine BDD. Private portion of the BDD modified to 
;		 reflect completion status of the entire command and 
;		 start state for the next call to this function in case 
;		 of partial execution.
;	ESI    - Command Block
;
;   USES:
;	
;	Flags.
;
;******************************************************************************

BeginProc VHD_Read_Write, PUBLIC

    	enter  36,0

; define the local variables.

VHD_RW_Num_Sectors 	equ dword ptr [ebp-4]	;number of sectors to read
VHD_RW_Lin_Addr		equ dword ptr [ebp-8]	;linear address of buffer
VHD_RW_Next_Node	equ dword ptr [ebp-12]  ;pointer to next node
VHD_RW_Tot_Sects_Done	equ dword ptr [ebp-16]	;tot num of sects done 
VHD_RW_Num_SABs		equ dword ptr [ebp-20]	;num of SABs still available
VHD_RW_SRDS_SG_Nodes	equ dword ptr [ebp-24]	;number of S-G nodes left in SRDS
VHD_RW_SRDS_Next_List	equ dword ptr [ebp-28]	;next avail S-G slot in SRDS
VHD_RW_BDD_Ptr		equ dword ptr [ebp-32]	;address of BDD
VHD_RW_VDMAD_Flag	equ dword ptr [ebp-36]	;flag used for scatter unlock

	pushad					;save all registers

; initialize the local variables.

	xor	eax,eax				;initialize to 0
	mov	VHD_RW_Next_Node,eax		;no next node
	mov	VHD_RW_Num_Sectors,eax		;number of sectors in 1st node
	mov	[VHD_RW_Tot_Sects_Done],eax	;# of sects done in this pass

; save the BDD pointer.

	mov	[VHD_RW_BDD_Ptr],edi		;will thrash edi at some pt

; disable interrupts so that we won't go reentrant on the completion of
; some random paging request.

	pushfd
    	cli

; get ready to prepare the SRDS. Fill in the portions that we know about

	mov	ebx,[VHD_SRDS]			;load pointer to SRDS
	mov	[ebx.SRDS_Cmd],edx		;save the command word
	mov	[ebx.SRDS_Blocks],0		;total # sects described in SRDS

; we have a write request (read from memory) we will have to tell the VDMAD
; device to not set the dirty bits explicitly. This needs a flag value of 
; EAX=4. Where as for a read request (write to memory) we need a flag of 0.
; Prepare the flag value now based on the command type.

	xor	eax,eax				;assume disk read
	cmp	edx,SCSI_Cmd_Rd_Data		;assumption correct ?
	jz	SHORT VHD_RW_Set_VDMAD_Flag	;save the flag value
	mov	eax,4				;dirt page processing not needed

VHD_RW_Set_VDMAD_Flag:

	mov	[VHD_RW_VDMAD_Flag],eax		;set it

; if the actual command is being broken up into pieces and this is one of the
; middle pieces, we need to get the current state from the private portions 
; of the BDD

	test	[edi.BDP_Flags], BDP_F_PARTIAL	;is it a partial command ?
	jnz	SHORT VHD_RW_Partial 		;yes

; this is the first attempt at processing the command. We need to get various
; information from the original command block.

	mov	eax,dword ptr [esi.BD_CB_Sector];get the start sector number
	mov	[ebx.SRDS_LBA],eax		;set the start sector number

; depending on whether scatter-gather option is on or not, get the address 
; and size in sectors of the next buffer for the command.

	mov	eax,[esi.BD_CB_Buffer_Ptr]	;load the buffer ptr
	test	[esi.BD_CB_Flags],BDCF_Scatter_Gather
	jnz	SHORT VHD_RW_SG			;this is a Scatter-Gather case

; this is not a scatter_gather case. Get the linear address and the size of
; the buffer.

	mov	[VHD_RW_Lin_Addr],eax		;save linear address
	mov	eax,[esi.BD_CB_Count]		;get number of sectors
	mov	[VHD_RW_Num_Sectors],eax	;number of sectors in request
	jmp	SHORT VHD_RW_Process_Request	;further processing

VHD_RW_SG:

	Trace_Out "VHD_R_W: Logical Scatter-Gather in Command"

; get the first node of the scatter_gather list (pointer in eax) and save the
; next node pointer.

	mov	edx,[eax]			;get the number of sectors
	mov	[VHD_RW_Num_Sectors],edx	;number of sectors in request
	mov	edx,[eax.4]			;get the linear address
	mov	[VHD_RW_Lin_Addr],edx		;save linear address
	add	eax,8				;next node.
	cmp	dword ptr [eax],0		;end of node ?
	jz	SHORT VHD_RW_Process_Request	;yes.
	mov	[VHD_RW_Next_Node],eax		;pointer to next node
	jmp	SHORT VHD_RW_Process_Request	;continue

VHD_RW_Partial:

	Trace_Out "VHD_R_W: Partial command being processed"

; we have already executed a part of the command in a previous invocation
; of this call. Get the current state.

	mov	eax,[edi.BDP_Start_Sector]	;get the start sector
	mov	[ebx.SRDS_LBA],eax		;save it.
	mov	eax,[edi.BDP_Num_Sectors]	;# sectors in current 1st node
	mov	[VHD_RW_Num_Sectors],eax	;save it
	mov	eax,[edi.BDP_Lin_Addr]		;corresponding lin addr
	mov	[VHD_RW_Lin_Addr],eax		;save it
	mov 	eax,[edi.BDP_Next_Node]		;pointer to next node
	mov	[VHD_RW_Next_Node],eax		;save it

VHD_RW_Process_Request:

; set a local copy of the number of SABs that are vailable to us for a single
; request.

	mov	eax,[Num_SABs]			;number of SABs / request
	mov	[VHD_RW_Num_SABs],eax		;num of SABs still available

VHD_RW_Another_SRDS:

; initialize various values in the EDDS and the SRDS

	mov	edi,[VHD_EDDS]			;get pointer to S-G block
	mov	esi,[VHD_SRDS]			;get address of SRDS block
	mov	eax,[SG_Max]			;S-G nodes / SAB
	mov	[VHD_RW_SRDS_SG_Nodes],eax	;number available in 1 SRDS

; update the SRDS_LBA field. This has the start sector number. We should 
; add the value of SRDS_Blocks from the last iteration to the current 
; value of SRDS_LBA. For the first pass through this loop, SRDS_Blocks
; would have been initialized to 0.

	movzx	eax,[esi.SRDS_Blocks]		;number completed in last SRDS
	add	[esi.SRDS_LBA],eax		;start sector for this SCB

; now initialize the fileds that must be zero at the start of each iteration.

	xor	eax,eax				;need zeros for init
	mov	[esi.SRDS_Used],ax		;initialize
	mov	[esi.SRDS_Size],eax		;total size of S-G list in SRDS
	mov	[esi.SRDS_Blocks],ax		;total # sects described in SRDS

; convert the current linear address into a scatter-gather list.
       
	lea	esi,[esi.SRDS_Size]		;start of the EDDS structure in SRDS
	add	esi,SIZE Extended_DDS_Struc 	;start of S-G list
	mov	[VHD_RW_SRDS_Next_List],esi	;start of S-G list in SRDS

VHD_RW_Fill_SRDS_Loop:

	mov	[edi.DDS_used],0		;initialize
	mov	eax,[VHD_RW_Lin_Addr]		;get the linear address
	mov	[edi.DDS_linear],eax		;save linear address
	mov	eax,[VHD_RW_Num_Sectors]	;get the number of sectors
	shl	eax,9				;each sector is 512 bytes
	mov	[edi.DDS_size],eax		;save the size
	xor	eax,eax				;want physical addresses

; We will do a Scatter_Lock call to get the region list. However, it is 
; not really necessary for us to keep the region lock, because, the 
; region would already have been locked by the caller. So we will do a 
; Scatter_Unlock call right away. Also, if the original command is a write
; command (read from memory), we will set a flag to say that the VDMAD does
; not need to do mark the pages as dirty.


	push	ebx				;save
        VMMCall Get_Cur_VM_Handle		;get the current VM
        VxDcall VDMAD_Scatter_Lock		;get the S-G list
	pushfd					;save the flag from lock
	mov	eax,[VHD_RW_VDMAD_Flag]		;get the flag for unlock
	VxDCall	VDMAD_Scatter_Unlock		;unlock the region
	popfd					;get the Scatter_Lock flags
	pop	ebx				;restore
	jc	VHD_RW_Error			;failure to lock

; check to see if all of the S-G entries obtained will fit in the SRDS

       	movzx	eax,[edi.DDS_used]		;number of nodes obtained.
	cmp	eax,[VHD_RW_SRDS_SG_Nodes] 	;will all fit ?
	ja	VHD_RW_SRDS_Overflow		;no more space in SRDS

VHD_RW_Xfer_To_SRDS:

; We may have gotten a partial list, as there was not enough space in the
; SRDS to fill in the complete S-G List. In this case the DDS_size value
; would have been appropriately adjusted. Based on what we get back in the
; DDS_size field, update our current state.

	mov	eax,[edi.DDS_size]		;get size that is locked
	shr	eax,9				;get number of sects it is
	add	[ebx.SRDS_Blocks],ax		;EAX more sects.
	add	[VHD_RW_Tot_Sects_Done],eax	;total number done
	sub	[VHD_RW_Num_Sectors],eax	;sectors still left
	shl	eax,9				;size in bytes
	add	[ebx.SRDS_Size],eax		;add to the size
	add	VHD_RW_Lin_Addr,eax		;for next iteration

	movzx	eax,[edi.DDS_used]		;get back the number of entries
	add	[ebx.SRDS_used],ax		;update the value in SRDS

; there is space in the SRDS to take the complete list, xfer the list.

	push	edi				;save pointer to EDDS
	mov	esi,[VHD_RW_SRDS_Next_List]	;next position in SRDS
	xchg	esi,edi				;ESI->EDDS,EDI->SRDS next S-G node
	add	esi,SIZE Extended_DDS_Struc 	;start of S-G list
	mov	ecx,eax				;number of nodes to xfer
	shl	ecx,1				;2 DWORDS per node
	rep	movsd				;transferred
	mov	[VHD_RW_SRDS_Next_List],edi	;next available SRDS S-G Node
	pop	edi				;restore pointer to EDDS
	sub	[VHD_RW_SRDS_SG_Nodes],eax	;these many used up

; update the sector count, linear address and next_node pointers for the next
; iteration.

	cmp	[VHD_RW_Num_Sectors],0		;will we have a partial node ?
	jnz	SHORT VHD_RW_Itr_Vars_Updated	;yes, all vars are up-to-date

; move on to the next node. Check to see if there is any.

	mov	eax,[VHD_RW_Next_Node]		;pointer to next node
	or	eax,eax				;there isn't any ?
	jz	SHORT VHD_RW_Describe_Request 	;we are done.

; get the number of sectors and the next linear address from the node.

	mov	edx,[eax]			;number of sectors
	mov	[VHD_RW_Num_Sectors],edx	;save for next iteration
	mov	edx,[eax.4]			;linear address
	mov	[VHD_RW_Lin_Addr],edx  		;save for next iteration
	mov	[VHD_RW_Next_Node],0		;assume no more nodes
	add	eax,8				;node after this one.
	cmp	dword ptr [eax],0	       	;is there another ?
	jz	SHORT VHD_RW_Itr_Vars_Updated	;no.
	mov	[VHD_RW_Next_Node],eax		;there is one more, save addr

VHD_RW_Itr_Vars_Updated:

; we have updated all variables for the next iteration to fill in the SRDS.
; However, we may have already filled up the SRDS. In this case we must 
; describe the partial request to the SCSI Master VxD and start with a 
; fresh SRDS.

	cmp	[VHD_RW_SRDS_SG_Nodes],0	;have we used up all ?
	ja	VHD_RW_Fill_SRDS_Loop		;no.

IFDEF DEBUG

	jz	SHORT VHD_RW_Describe_Request	;describe the request

; we should never get to this point. Apparantly we have used up more entries
; than there are in the SRDS.

	Debug_Out "SCSIFD: SRDS being packed beyond capacity!"
	jmp	SHORT VHD_RW_Describe_Request	;carry on any ways.

ELSE

	jmp	VHD_RW_Describe_Request		;describe the request

ENDIF	;DEBUG

VHD_RW_SRDS_OverFlow:

	Trace_Out "VHD_R_W: SRDS overflows"

; There are more entries in the EDDS than will fit in the current SRDS. In 
; this case, adopting the simplest approach, we will adjust the DDS_size 
; field to include the size of only the number of S-G entries that the SRDS
; can still hold. We will ignore the rest and those will be included in the
; next iteration.

	mov	ecx,[VHD_RW_SRDS_SG_Nodes]	;no of nodes left in SRDS
	mov	[edi.DDS_used],cx		;ignore actual value, use ECX
	push	edi				;save pointer to EDDS
	add	edi,SIZE Extended_DDS_Struc	;start of S-G List
	xor	eax,eax				;will hold size of ECX entries

VHD_RW_Adjust_DDS_Size_Loop:

	add	eax,[edi.4]			;add the size of the node
	add	edi,8				;next entry
	loop	SHORT VHD_RW_Adjust_DDS_Size_Loop
	pop	edi				;restore pointer to EDDS

; update the size in the EDDS

	mov	[edi.DDS_size],eax		;save updated size
	jmp	VHD_RW_Xfer_To_SRDS		;fill up next part of SRDS

VHD_RW_Describe_Request:

; The SRDS has been prepared. We must describe this request.

	mov	edi,[VHD_RW_BDD_Ptr]		;get back pointer to BDD
	mov	eax,[edi.BDP_Request_Handle]	;get the request handle
	mov	edi,[VHD_SRDS]			;address of request descriptor
	VxDcall	SCSI_Describe_Request		;register the request

; is the request completed yet ? We had already updated the number of sectors
; for the next iteration. If this variable is 0, we are done with the request.

	mov	edi,[VHD_RW_BDD_Ptr]		;get back the pointer to BDD
	cmp	[VHD_RW_Num_Sectors],0		;are we done ?
	jz	SHORT VHD_RW_Request_Completed	;yes.

; the previous request to the SCSI master would have used up another SAB. 
; If we have run out of available SABs, we must break up the original 
; request at this point.

	dec	[VHD_RW_Num_SABs]		;one more SAB used up
	ja	VHD_RW_Another_SRDS		;we have more, continue

; As the command has not been completed, we should update the private variables
; in the BDD so that we can continue with the rest of the request once the
; current request is done.

	mov	eax,[VHD_RW_Tot_Sects_Done]	;total # sect done in this pass
	mov	esi,[VHD_SRDS]			;get pointer to current SRDS
	add	eax,[esi.SRDS_LBA]		;add start sector for this pass
	add	[edi.BDP_Start_Sector],eax	;addr of start sect in nxt pass
	mov	eax,[VHD_RW_Num_Sectors]      	;get # sects left in last node
	mov	[edi.BDP_Num_Sectors],eax	;num sectors in first node
	mov	eax,[VHD_RW_Lin_Addr]		;start linear address 
	mov	[edi.BDP_Lin_Addr],eax		;save it
	mov	eax,[VHD_RW_Next_Node]		;address of next node
	mov	[edi.BDP_Next_Node],eax		;save it.
	or	[edi.BDP_Flags],BDP_F_PARTIAL	;we have done it partially.
	jmp	SHORT VHD_RW_Exec_Request	;execute the request

VHD_RW_Request_Completed:

; reset the flag bit in the BDP which says that a partial command is in 
; progress. Also clear out the state variables kept in the private portion
; of the BDD.

	xor	eax,eax				;need zeros to initialize
	mov	[edi.BDP_Start_Sector],0	;start sector for partial cmd
	mov	[edi.BDP_Num_Sectors],0		;need only for partial commands
	mov	[edi.BDP_Lin_Addr],0		;need only for partial commands
	mov	[edi.BDP_Next_Node],0		;need only for partial commands
	and	[edi.BDP_Flags], NOT BDP_F_PARTIAL

VHD_RW_Exec_Request:

; either we are all done or we have used up all S-G nodes that we had allocated.
; In either case we must now submit the request to the SCSI Master VxD.

	movzx	ebx,[edi.BDD_Int_13h_Number]	;get the INT 13 drive number
	sub	ebx,[VHD_First_Drive]		;index of SCSI drive (0,1...)
	mov	edx,[VHD_Drive_Handles]		;list of device handles
	mov	edx,[edx+ebx*4]			;get handle for this disk
	mov	eax,[edi.BDP_Request_Handle]	;get the request handle
	mov	ebx,edi				;reference data
	VxDcall	SCSI_Exec_Request		;execute the request

; restore entry time register and return with carry clear.

	popfd					;restore flags
	popad					;restore the other saved regs
	clc					;successful completion
	leave
	ret	

VHD_RW_Error:

	Debug_Out "VHD_R_W: Error! Scatter_Lock failed"

; We cannot proceed with the request. Set carry and return.

	popfd					;restore flags
	popad					;restore other saved regs
	stc					;error return.
	leave
	ret

EndProc VHD_Read_Write
;==============================================================================
;******************************************************************************
; VHD_Cmd_Complete:						
;
; DESCRIPTION:
;	This routine is called by the SCSI Master VxD when a command list
;	marked against one request handle is completed. 
;
;	If the original command has been completed only partially, this 
;	routine will internally call the VHD_Command routine again.
;
;	If the entire command has been completed, it jumps off to the 
;	BlockDev_Command_Complete service.
;
; ENTRY:
;	EDX - pointer to BDD.
; EXIT:
;	JMPs off to BlockDev_Command_Complete
;==============================================================================

BeginProc VHD_Cmd_Complete, PUBLIC

; turn the disk light off.

	push	eax				;save
	in	al,92h				;get the value of the port
	and 	al,NOT 40H			;turn off the required bit
	out	92h,al				;disk lights set off
	pop	eax				;restore

	mov	edi,edx				;pointer to BDD
	mov	esi,[edi.BDP_Command_Block]	;pointer to command

; did the command complete with failure ?

	cmp	[esi.BD_CB_Cmd_Status],BDS_First_Error_Code
	jae	SHORT VHD_CC_End		;yes, cannot continue.

; has the original command been completed ?

	test	[edi.BDP_Flags],BDP_F_PARTIAL	;partially done ?
	jz	SHORT VHD_CC_End 		;no, we are done.
	mov	[esi.BD_CB_Cmd_Status],0	;reset this

; we must schedule an event to jump off to VHD_Command. We cannot do this 
; now as we are called from within an interrupt (SCSI_Hw_Int) and VHD_Command
; calls synchronous VMM services.

	mov	esi,OFFSET32 VHD_Chain_Command	;address of event
	mov	edx,edi				;pointe to BDD
	VMMcall	Call_Global_Event		;call event before ret to any VM
	ret					;return from here

VHD_CC_End:

; the command has been completed totally, with or without error.
; Notify BlockDev about this.

	mov	esi,[edi.BDP_Command_Block]	;pointer to command block
	VxDjmp	BlockDev_Command_Complete	;notify BlockDev

EndProc VHD_Cmd_Complete
;*****************************************************************************
; VHD_Error_Handler:
;
; DESCRIPTION:
;	This routine is called directly by the SCSI Master VxD when a 
;	particular request for a particular SCSI HardDisk ends in an
;	error. This routine places an appropriate error code in the 
;	associated BlockDev Command Block structure.
;
; ENTRY:
;	EDX - pointer to BDD.
;	EDI - TSB of the failed request. 0 if no TSB.
;	BL  - The adapter failure code, retrieved by the SCSI Master VxD 
;	      at hardware interrupt time.
; EXIT:
;	'BD_CB_Cmd_Status' field in associated CommandBlock filled up with
;	an appropriate command code.
;
; USES:
;	Flags.
;==============================================================================

BeginProc VHD_Error_Handler,PUBLIC

	push	esi				;save
	mov	esi,[edi.BDP_Command_Block]	;get pointer to command block
	cmp	bl, SCSI_ISR_IMMEDIATE		;immediate command failure ?
	je	SHORT VHD_EH_Set_Invalid	;yes, invalid function
	cmp     bl, SCSI_ISR_Cmd_Err	    	;Invalid Parameter ?
	je	SHORT VHD_EH_Set_Invalid	;yes.
	cmp     bl, SCSI_ISR_SW_Sequence_Err    ;Software Sequencing Error ?
	jne     SHORT VHD_EH_Test_For_Fail	;no, do more tests

VHD_EH_Set_Invalid:

	mov     [esi.BD_CB_Cmd_status], BDS_Invalid_Command
	jmp	SHORT VHD_EH_Ret		;return back

VHD_EH_Test_For_Fail:

	cmp     bl, SCSI_ISR_Failure		;completed with failure ?
	jne     SHORT VHD_EH_Test_For_HW   	;No. Test HardWare failure
	mov     [esi.BD_CB_Cmd_Status], BDS_Media_Error
	jmp	SHORT VHD_EH_Ret		;return back

VHD_EH_Test_For_HW:

	cmp     bl, SCSI_ISR_HW_Failure		;is it a hardware error ?
	jne     SHORT VHD_EH_Test_Success  	;no, check for others.
	mov     [esi.BD_CB_Cmd_Status], BDS_Device_Error
	jmp	SHORT VHD_EH_Ret		;return back

VHD_EH_Test_Success:

	cmp	bl,SCSI_ISR_SCB_RETRIES		;completed after retries ?
	jnz	SHORT VHD_EH_No_Error		;no error.
	mov     [esi.BD_CB_Cmd_Status], BDS_Success_With_Retries
	jmp	SHORT VHD_EH_Ret		;return back

VHD_EH_No_Error:

    	mov     [esi.BD_CB_Cmd_status], 0 	;no error (strange!)

VHD_EH_Ret:

	pop	esi				;restore
    	ret

EndProc VHD_Error_Handler
;==============================================================================

VxD_LOCKED_CODE_ENDS

	END 
