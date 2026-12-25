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
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE VPICD.INC
	INCLUDE VTD.Inc
	INCLUDE Debug.Inc
	.LIST

	Create_VHD_Service_Table EQU True

	INCLUDE VHD.Inc
	INCLUDE FastDisk.Inc


	PUBLIC	VHD_Drive_0
	PUBLIC	VHD_Drive_1

;******************************************************************************
;	       V I R T U A L   D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device VHD, 3, 0, VHD_Control, VHD_Device_ID, VHD_Init_Order


;******************************************************************************
;			       E Q U A T E S
;******************************************************************************


VHState_Idle		EQU	00h
VHState_Read		EQU	01h
VHState_Write		EQU	02h


VHF_Busy		EQU	00000001b
VHF_Busy_Bit		EQU	0

VHIO_Data_Off		EQU	0
VHIO_Error_Off		EQU	1
VHIO_Precomp_Off	EQU	1
VHIO_Sector_Cnt_Off	EQU	2
VHIO_Sector_Num_Off	EQU	3
VHIO_Cly_Low_Off	EQU	4
VHIO_Cly_High_Off	EQU	5
VHIO_Sec_Size_Off	EQU	6
VHIO_Status_Off 	EQU	7
VHIO_Command_Off	EQU	7
VHIO_Alt_Stat_Off	EQU	3F6h-1F0h
VHIO_Drive_Control_Off	EQU	3F6h-1F0h
VHIO_Drive_Address_Off	EQU	3F7h-1F0h


VHStat_Error		EQU	00000001b
VHStat_Index		EQU	00000010b
VHStat_ECC_Corrected	EQU	00000100b
VHStat_DRQ		EQU	00001000b
VHStat_Seek_Complete	EQU	00010000b
VHStat_Write_Fault	EQU	00100000b
VHStat_Ready		EQU	01000000b
VHStat_Busy		EQU	10000000b



Fixed_Disk_Parameter_Table STRUC
FDPT_Max_Cyl		dw	?
FDPT_Max_Heads		db	?
			dw	?
FDPT_Write_Precom_Cyl	dw	?
FDPT_Max_ECC_Burst	db	?
FDPT_Drive_Control	db	?
			db	3 dup (?)
FDPT_Landing_Zone_Cyl	dw	?
FDPT_Sec_Per_Track	db	?
			db	?
Fixed_Disk_Parameter_Table ENDS


VHD_Disk_Handle STRUC

DH_Status	dd	?
DH_Call_Back	dd	0
DH_Drive	dd	?
DH_Buffer_Ptr	dd	?
DH_Sector_Count db	?
DH_State	db	?

DH_Cmd_Sec_Cnt	db	?
DH_Cmd_Sec_Num	db	?
DH_Cmd_Cyl_Low	db	?
DH_Cmd_Cyl_High db	?
DH_Cmd_Head	db	?
DH_Cmd_Command	db	?

VHD_Disk_Handle ENDS

DH_Cmd_Sequence EQU	DH_Cmd_Sec_Cnt
Cmd_Sequence_Len = 6

;******************************************************************************


VxD_IDATA_SEG

VHD_IRQ_Desc VPICD_IRQ_Descriptor <0Eh,,OFFSET32 VHD_Hw_Interrupt>

Begin_VxD_IO_Table  VHD_IO_Table
	VxD_IO	1F0h, VHD_IO_Error
	VxD_IO	1F1h, VHD_IO_Error
	VxD_IO	1F2h, VHD_IO_Error
	VxD_IO	1F3h, VHD_IO_Error
	VxD_IO	1F4h, VHD_IO_Error
	VxD_IO	1F5h, VHD_IO_Error
	VxD_IO	1F6h, VHD_IO_Error
	VxD_IO	1F7h, VHD_IO_Error
	VxD_IO	3F6h, VHD_IO_Error
End_VxD_IO_Table    VHD_IO_Table

VxD_IDATA_ENDS

;==============================================================================

VxD_LOCKED_DATA_SEG

VHD_Drive_0	    VHD_Disk_Info_Struc<>
VHD_Drive_1	    VHD_Disk_Info_Struc<>



VHD_IRQ_Handle		dd	?

VHD_Handle_List 	dd	?

VxD_LOCKED_DATA_ENDS




;==============================================================================

VxD_ICODE_SEG
	EXTRN	Int_13h_Init:NEAR



;******************************************************************************
;
;   VHD_Sys_Critical_Init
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

BeginProc VHD_Sys_Critical_Init

	push	edx

	mov	edi, OFFSET32 VHD_IRQ_Desc	; EDI -> IRQ Descriptor
	VxDCall VPICD_Virtualize_IRQ		; Get ready for ints
	jnc	SHORT VHD_Init_OK
	Debug_Out "ERROR: VHD could not virtualize IRQ"
	Fatal_Error
VHD_Init_OK:
	mov	[VHD_IRQ_Handle], eax
	VxDcall VPICD_Physically_Unmask


	mov	edi, OFFSET32 VHD_IO_Table
	VMMcall Install_Mult_IO_Handlers
	%OUT Check for errors

;
;   Initialize data structures for both drives
;
	mov	eax, 41h*4
	mov	edx, 1F0h
	mov	edi, OFFSET32 VHD_Drive_0
	call	VHD_Init_Drive_Struc
	mov	eax, 46h*4
	mov	edx, 1F0h
	mov	edi, OFFSET32 VHD_Drive_1
	call	VHD_Init_Drive_Struc

;
;   Create a list of disk handles.  Note that the list does NOT need to have
;   the "LF_Async" flag set since it does not do alloc/dealloc during ints.
;   All of the Add/Remove operations will be atomic since this code will call
;   the list procedures with interrupts disabled.
;
	mov	eax, LF_Use_Heap OR LF_Alloc_Error
	mov	ecx, SIZE VHD_Disk_Handle
	VMMcall List_Create
	;;;;~~jc error
	mov	[VHD_Handle_List], esi

;
;   Initialize the Int 13h handler
;
	pop	edx
	CallRet Int_13h_Init

EndProc VHD_Sys_Critical_Init


;******************************************************************************
;
;   VHD_Init_Drive_Struc
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX -> CS:IP of table that contains disk info
;	DX = Base I/O port for drive
;	EDI -> VHD_Drive_Info_Struc
;
;   EXIT:
;
;   USES:
;	EAX, ECX, Flags
;
;==============================================================================

BeginProc VHD_Init_Drive_Struc

	mov	eax, DWORD PTR [eax]
	movzx	ecx, ax
	shr	eax, 16
	shl	eax, 4
	add	eax, ecx			; EAX -> Fixed disk parameters

	mov	[edi.DIS_Base_IO_Port], dx

	movzx	ecx, [eax.FDPT_Max_Cyl]
	mov	[edi.DIS_Max_Cyl], ecx
	movzx	ecx, [eax.FDPT_Max_Heads]
	mov	[edi.DIS_Num_Heads], ecx
	movzx	ecx, [eax.FDPT_Sec_Per_Track]
	mov	[edi.DIS_Sec_Per_Track], ecx
	mov	cx, [eax.FDPT_Write_Precom_Cyl]
	cmp	cx, -1
	jne	SHORT VHD_IDS_Set_Precom
	xor	cx, cx
VHD_IDS_Set_Precom:
	shr	cx, 2
	mov	[edi.DIS_Write_Precom], cl
	mov	cl, [eax.FDPT_Drive_Control]
	mov	[edi.DIS_Drive_Control], cl

	ret

EndProc VHD_Init_Drive_Struc


VxD_ICODE_ENDS


VxD_LOCKED_CODE_SEG

	EXTRN	I13_Sys_Crit_Exit:NEAR

;******************************************************************************
;
;   VHD_Control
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

BeginProc VHD_Control

	Control_Dispatch Sys_Critical_Init, VHD_Sys_Critical_Init
	Control_Dispatch Sys_Critical_Exit, I13_Sys_Crit_Exit
	clc
	ret


EndProc VHD_Control


;******************************************************************************
;
;   VHD_Get_Version
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	AH = Major version, AL = Minor version
;	ECX = Flags
;	      Bit 0 = 1 if direct to hardware services provided
;
;   USES:
;
;==============================================================================

BeginProc VHD_Get_Version, Service

	mov	eax, 300h
	mov	ecx, 1
	clc
	ret

EndProc VHD_Get_Version



BeginDoc
;******************************************************************************
;
;   VHD_Allocate_Handle
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ESI = Address to call when operation complete (0 if none)
;
;   EXIT:
;	If carry set then
;	    ERROR:  Could not allocate handle
;	else
;	    EAX = Disk handle
;
;   USES:
;
;==============================================================================
EndDoc

BeginProc VHD_Allocate_Handle, Service

	push	esi
	mov	esi, [VHD_Handle_List]
	VMMcall List_Allocate
	jc	SHORT VHD_AH_Error
	push	eax
	push	ecx
	push	edi
	mov	ecx, SIZE VHD_Disk_Handle
	mov	edi, eax
	xor	al, al
	cld
	rep stosb
	pop	edi
	pop	ecx
	pop	eax
	pop	esi
	mov	[eax.DH_Call_Back], esi
	clc
	ret

VHD_AH_Error:
	pop	esi
	ret

EndProc VHD_Allocate_Handle



BeginDoc
;******************************************************************************
;
;   VHD_Read
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = VHD handle
;	EBX = Starting sector
;	 CL = Sector count (0 = 256 sectors)
;	 CH = Drive number
;	ESI = Address of buffer (must be locked)
;
;   EXIT:
;
;   USES:
;
;==============================================================================
;******************************************************************************
;
;   VHD_Write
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
EndDoc

BeginProc VHD_Read, Service

	push	edx
	mov	dl, 20h
	mov	dh, VHState_Read
	jmp	SHORT VHD_Read_Write_Common_Code

EndProc VHD_Read



BeginProc VHD_Write, Service


	push	edx
	mov	dl, 30h
	mov	dh, VHState_Write

VHD_Read_Write_Common_Code:
IFDEF DEBUG
	pushad
	cmp	esi, 100000h
	ja	SHORT VHD_RW_Address_OK
	Debug_Out "ERROR:  Linear address passed to fastdisk read/write below 1Mb."
VHD_RW_Address_OK:
	popad
ENDIF


	pushfd
	cli
	bts	[eax.DH_Status], VHD_Stat_Busy_Bit
IFDEF DEBUG
	jnc	SHORT VHD_RW_Not_Busy
	Debug_Out "ERROR:  VHD called with handle #EAX while handle in use"
VHD_RW_Not_Busy:
ENDIF
	jc	SHORT VHD_RW_Error

	pushad
	mov	[eax.DH_State], dh
	mov	[eax.DH_Cmd_Command], dl
	mov	[eax.DH_Cmd_Sec_Cnt], cl
	mov	[eax.DH_Sector_Count], cl
	mov	[eax.DH_Buffer_Ptr], esi


	.ERRNZ SIZE VHD_Disk_Info_Struc - 16
	movzx	edi, ch
	shl	edi, 4
	add	edi, OFFSET32 VHD_Drive_0
	mov	[eax.DH_Drive], edi

	xchg	eax, ebx

	xor	edx, edx
	idiv	[edi.DIS_Sec_Per_Track]
	mov	ecx, edx			; Remainder = Starting sector
	xor	edx, edx
	idiv	[edi.DIS_Num_Heads]
	;   ECX = Sector # (0 BASED!)
	;   EDX = Starting head
	;   EAX = Cylinder number


	inc	cl
	mov	[ebx.DH_Cmd_Sec_Num], cl
	.ERRNZ DH_Cmd_Cyl_High - DH_Cmd_Cyl_Low - 1
	mov	WORD PTR [ebx.DH_Cmd_Cyl_Low], ax
	or	dl, 10100000b
	cmp	edi, OFFSET32 VHD_Drive_0
	je	SHORT VHD_RW_Have_Right_Drive
	or	dl, 00010000b
VHD_RW_Have_Right_Drive:
	mov	[ebx.DH_Cmd_Head], dl

	mov	eax, ebx
	mov	esi, [VHD_Handle_List]
	VMMcall List_Attach_Tail
	call	VHD_Process_Next_Disk_Event

	popad

VHD_RW_Error:
	popfd
	pop	edx
	stc
	ret



EndProc VHD_Write


;******************************************************************************
;
;   VHD_Get_Status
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

BeginProc VHD_Get_Status, Service

	mov	ecx, [eax.DH_Status]
	ret

EndProc VHD_Get_Status


;******************************************************************************
;
;   VHD_Process_Next_Disk_Event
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

BeginProc VHD_Process_Next_Disk_Event

	Assert_Ints_Disabled

	mov	esi, [VHD_Handle_List]
	VMMcall List_Get_First
	jz	SHORT VHD_PNDE_Exit
	mov	ebx, eax

	bts	[ebx.DH_Status], VHD_Stat_In_Progress_Bit
	jc	SHORT VHD_PNDE_Exit

	mov	edx, [ebx.DH_Drive]
	mov	al, [edx.DIS_Drive_Control]
	mov	ah, [edx.DIS_Write_Precom]
	mov	dx, [edx.DIS_Base_IO_Port]

	push	edx
	add	dx, VHIO_Drive_Control_Off
	out	dx, al
	pop	edx

	inc	dx				; DX -> Write procomp port
	mov	al, ah
	out	dx, al
	inc	dx				; DX -> Sector count port

	lea	esi, [ebx.DH_Cmd_Sequence]
	mov	ecx, Cmd_Sequence_Len
	cld
VHD_PNDE_Loop:
	lodsb
	out	dx, al
	inc	dx
	loopd	VHD_PNDE_Loop

	cmp	[ebx.DH_State], VHState_Write
	jne	SHORT VHD_PNDE_Exit

	mov	edi, [ebx.DH_Drive]
	call	VHD_Write_Sector

VHD_PNDE_Exit:
	ret

EndProc VHD_Process_Next_Disk_Event


;******************************************************************************
;
;   VHD_Hw_Interrupt
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = VHD_IRQ_Handle
;	EBX = Current VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================


BeginProc VHD_Hw_Interrupt

	Assert_Ints_Disabled

	mov	esi, [VHD_Handle_List]
	VMMcall List_Get_First
	mov	ebx, eax

	mov	edi, [ebx.DH_Drive]

	mov	dx, [edi.DIS_Base_IO_Port]
	add	dx, VHIO_Status_Off
	in	al, dx
    ;;;;;~~~~~~~~    mov     [ebx.DH_Last_Status], al

	test	al, VHStat_Error
	jnz	DEBFAR VHD_HI_Error

	mov	ah, [ebx.DH_State]
	cmp	ah, VHState_Read
	jne	SHORT VHD_HI_Test_Write

;------------------------------------------------------------------------------



;
;   Read or read long.
;
      ;;;;  Queue_Out "Read data"
	mov	dx, [edi.DIS_Base_IO_Port]
	mov	edi, [ebx.DH_Buffer_Ptr]
	mov	ecx, 100h
	.ERRNZ	VHIO_Data_Off
	cld
	rep insw
	mov	[ebx.DH_Buffer_Ptr], edi
	dec	[ebx.DH_Sector_Count]
	jz	SHORT VHD_HI_Go_Idle
	jmp	SHORT VHD_HI_Exit


;
;   Write or write long.
;
VHD_HI_Test_Write:
	cmp	ah, VHState_Write
	jne	SHORT VHD_HI_Error

	cmp	[ebx.DH_Sector_Count], 0
	je	SHORT VHD_HI_Go_Idle
	call	VHD_Write_Sector

VHD_HI_Exit:
	mov	eax, [VHD_IRQ_Handle]
	VxDjmp	VPICD_Phys_EOI


;
;   Command complete
;
VHD_HI_Go_Idle:
	mov	[ebx.DH_State], VHState_Idle
	and	[ebx.DH_Status], NOT (VHD_Stat_Busy OR VHD_Stat_In_Progress)
	mov	esi, [VHD_Handle_List]
	VMMcall List_Remove_First
	push	[eax.DH_Call_Back]

	mov	eax, [VHD_IRQ_Handle]
	VxDcall VPICD_Phys_EOI
	call	VHD_Process_Next_Disk_Event

	pop	ecx
	jecxz	SHORT VHD_HI_Call_Done
	pushfd
	sti
	call	ecx
	popfd

VHD_HI_Call_Done:
	ret


VHD_HI_Error:
	Debug_Out "ERROR IN HARD DISK HARDWARE INT !"
	Fatal_Error

EndProc VHD_Hw_Interrupt




;******************************************************************************
;
;   VHD_Write_Sector
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Disk handle
;	EDI = Drive structure
;
;   EXIT:
;
;   USES:
;	ECX, EDX, ESI, Flags
;
;==============================================================================

BeginProc VHD_Write_Sector


     ;;;;   Queue_Out "Write data"

	mov	esi, [ebx.DH_Buffer_Ptr]
	mov	ecx, 100h
	mov	dx, [edi.DIS_Base_IO_Port]
	.ERRNZ	VHIO_Data_Off
	cld
	rep outsw
	mov	[ebx.DH_Buffer_Ptr], esi
	dec	[ebx.DH_Sector_Count]
	ret

EndProc VHD_Write_Sector


;******************************************************************************
;
;   VHD_IO_Error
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

BeginProc VHD_IO_Error

	Debug_Out "ERROR:  I/O to hard disk port!  Crashing current VM!"
	VMMjmp	Crash_Cur_VM

EndProc VHD_IO_Error


VxD_LOCKED_CODE_ENDS


VxD_REAL_INIT_SEG


;******************************************************************************
;
;   VHD_Real_Mode_Init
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

BeginProc VHD_Real_Mode_Init

	test	bx, Loading_From_INT2F
	jz	SHORT VHD_RMI_Error

	xor	bx, bx
	xor	si, si
	mov	ax, Device_Load_Ok
	ret

;
;   Not loaded from Int 2Fh -- Can't do this!
;
VHD_RMI_Error:
	mov	dx, OFFSET Error_Message
	mov	ah, 9
	int	21h

	xor	bx, bx
	xor	si, si
	mov	ax, Abort_Win386_Load + No_Fail_Message
	ret


%OUT Internationalize!
Error_Message	db  "ERROR:  You can not load FastDisk from SYSTEM.INI.  You should add it to your", 0Ah, 0Dh
		db  '        CONFIG.SYS file as "DEVICE=FASTDISK.386" and reboot your computer.', 0Ah, 0Dh, "$"

EndProc VHD_Real_Mode_Init

VxD_REAL_INIT_ENDS

;------------------------------------------------------------------------------

	END VHD_Real_Mode_Init
