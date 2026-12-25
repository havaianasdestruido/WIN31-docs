PAGE 58,132
;******************************************************************************
TITLE BDDEBUG.ASM -- Debugging code for BlockDev virtual device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	BDDEBUG.ASM -- Debugging code for BlockDev virtual device
;
;   Version:	3.10
;
;   Date:	24-Aug-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   24-Aug-1990 RAL Original
;
;==============================================================================


	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE BlockDev.Inc
	.LIST


IFDEF DEBUG


VxD_DATA_SEG

;
;   The IRQ handle use for communication with VPICD for hard disk interrupts
;
EXTRN BD_IRQ_Handle:DWORD

;
;   Used to restore the V86 Int 15h interrupt vector to it's original value
;
EXTRN BD_Orig_V86_Int_15_Vec:DWORD

;
;   Pointer to head of device list
;
EXTRN BD_Dev_List_Head:DWORD

;
;   Flag that specifies if VHIRQ handling is turned on
;
EXTRN BD_VHDIRQ_On:BYTE

VxD_DATA_ENDS



VxD_CODE_SEG

;******************************************************************************
;
;   BlockDev_Debug_Query
;
;   DESCRIPTION:
;	This procedure is called from WDEB386 when the user types ".BLOCKDEV".
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc BlockDev_Debug_Query

	mov	eax, [BD_IRQ_Handle]
	Trace_Out "BlockDev IRQ handle     = #EAX"

	mov	eax, [BD_Orig_V86_Int_15_Vec]
	mov	ebx, eax
	shr	ebx, 16
	Trace_Out "Original Int 15h vector = #BX:#AX"

	mov	edi, [BD_Dev_List_Head]
	Trace_Out "Block Device list head  = #EDI"

	mov	al, [BD_VHDIRQ_On]
	Trace_Out "Virtual HD IRQ is ", NO_EOL
	or	al, al
	jz	SHORT BD_DQ_VHIRQD_Off
	Trace_Out "enabled"
	jmp	SHORT BD_DQ_Show_Dev_List
BD_DQ_VHIRQD_Off:
	Trace_Out "disabled"

BD_DQ_Show_Dev_List:
	Trace_Out " "

	test	edi, edi
	jz	BD_DQ_No_Block_Devices

	call	BlockDev_Debug_Show_BDD

	jmp	BD_DQ_Exit



BD_DQ_No_Block_Devices:
	Trace_Out "No block device drivers registered"

BD_DQ_Exit:
	ret

EndProc BlockDev_Debug_Query



;******************************************************************************
;
;   BlockDev_Debug_Show_BDD
;
;   DESCRIPTION:
;
;   ENTRY:
;	EDI -> BDD
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc BlockDev_Debug_Show_BDD

	pushad

	Trace_Out "Device name = ", NO_EOL
	mov	esi, [edi.BDD_Name_Ptr]
	VMMcall Out_Debug_String
	Trace_Out " "


	mov	ax, WORD PTR [edi.BDD_BD_Major_Ver]
	mov	bl, ah
	Trace_Out "Version              = #BL:#AL"

	mov	al, [edi.BDD_Device_Type]
	Trace_Out "Device type          = #AL"

	mov	eax, [edi.BDD_Flags]
	test	eax, BDF_Int13_Drive
	jnz	SHORT BD_DSB_Is_Int13
	Trace_Out "Device is not an Int 13h drive"
	jmp	SHORT BD_DSB_Show_Flags

BD_DSB_Is_Int13:
	mov	bl, [edi.BDD_Int_13h_Number]
	Trace_Out "Int 13h drive number = #BL"

BD_DSB_Show_Flags:
	mov	ebx, eax
	VMMcall Debug_Convert_Hex_Binary
	Trace_Out "Device flags         = #EAXb"

	mov	eax, DWORD PTR [edi.BDD_Max_Sector]
	mov	edx, DWORD PTR [edi.BDD_Max_Sector+4]
	Trace_Out "Max sector value     = #EDX#EAX"

	mov	eax, [edi.BDD_Sector_Size]
	Trace_Out "Sector size          = #EAX"

	mov	eax, [edi.BDD_Num_Heads]
	Trace_Out "Number of heads      = #EAX"

	mov	eax, [edi.BDD_Num_Cylinders]
	Trace_Out "Num_Cylinders        = #EAX"

	mov	eax, [edi.BDD_Num_Sec_Per_Track]
	Trace_Out "Sectors per track    = #EAX"

	mov	eax, [edi.BDD_Sync_Cmd_Proc]
	Trace_Out "Synchronous cmd proc = ?EAX"

	mov	eax, [edi.BDD_Command_Proc]
	Trace_Out "Command procedure    = ?EAX"

	mov	eax, [edi.BDD_Hw_Int_Proc]
	Trace_Out "Hardware int proc    = ?EAX"


	popad
	ret

EndProc BlockDev_Debug_Show_BDD



VxD_CODE_ENDS

ENDIF

	END
