PAGE 58,132
;******************************************************************************
TITLE INT21MAP.ASM - DOS Int 21h API Mapper
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	INT21MAP.ASM - DOS Int 21h API Mapper
;
;   Version:	2.00
;
;   Date:	07-Apr-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   07-Apr-1989 RAL Rewrite
;   05-May-1989 RAL Changes for 32-bit DOS calls
;   20-Jul-1989 RAL Fixed Get/Set Country (AH = 38h)
;   11-Aug-1989 RAL Support for Get Device Parameter Block
;   27-Aug-1989 RAL Int 25h and Int 26h work
;   07-Sep-1989 RAL Return DTA address in ES:BX not DX!
;   18-Oct-1989 FJ  Wrote Memory Block Alloc, Free and Resize
;   10-Nov-1989 FJ  IOCTL call support
;   06-Dec-1989 FJ  Split DOSMAPPE.ASM into INT21MAP.ASM and OTHERMAP.ASM
;   12-Dec-1989 RAL Removed unnecessarey interrupt hook code
;   13-Jan-1990 RAL Exec, TSR, Terminate all work as documented for DPMI
;   21-Mar-1990 RAL Fixed bugs in DOS memory alloc/resize/free calls
;
;==============================================================================


	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

.XLIST
	INCLUDE VMM.Inc
	INCLUDE opttest.inc
	INCLUDE Debug.Inc
	INCLUDE V86MMGR.Inc
	INCLUDE DMLocal.Inc
	INCLUDE PDB.Inc
	INCLUDE DPL.asm
	INCLUDE DSTACK.asm
	INCLUDE dosmgr.inc
.LIST

;******************************************************************************
;******************************************************************************

VxD_CODE_SEG

EXTRN	DOSMGR_Read_Or_Write_File:NEAR
EXTRN	DOSMGR_IOCTL:NEAR

EXTRN	DOSMGR_Int_25h_And_26h:NEAR

VxD_CODE_ENDS

VxD_DATA_SEG

EXTRN	DM_CB_Offset:DWORD
EXTRN	DM_PM_App_CB_Offset:DWORD

EXTRN	DM_Exec_Mem_Ptr:DWORD

EXTRN	Int_23_Call_Back:DWORD
EXTRN	Int_24_Call_Back:DWORD

EXTRN	Disk_Info_Cache_Enabled:BYTE


DOS_Major_Ver		db  ?
DOS_Minor_Ver		db  ?


DOSMGR_XLat_Table LABEL BYTE
	db	Sort_Of_Terminate		; 00h - Terminate process
	db	No_Translation			; 01h - Char input with echo
	db	No_Translation			; 02h - Character output
	db	No_Translation			; 03h - Auxiliary input
	db	No_Translation			; 04h - Auxiliary output
	db	No_Translation			; 05h - Print character
	db	No_Translation			; 06h - Direct console I/O
	db	No_Translation			; 07h - Unfiltered char input
	db	No_Translation			; 08h - Char input w/o echo
	db	Display_String			; 09h - Display "$" term string
	db	Buffered_Keyboard_Input 	; 0Ah - Buffered keyboard input
	db	No_Translation			; 0Bh - Check keyboard status
	db	Flush_Buff_Read_Kbd		; 0Ch - Flush buff, Read kbd
	db	No_Translation			; 0Dh - Disk reset
	db	No_Translation			; 0Eh - Select disk
	db	Not_Supported_FCB		; 0Fh * Open file with FCB
	db	Not_Supported_FCB		; 10h * Close file with FCB
	db	Find_File_FCB			; 11h - Find First File
	db	Find_File_FCB			; 12h - Find Next File
	db	Map_FCB 			; 13h - Delete File
	db	Not_Supported_FCB		; 14h * Sequential Read
	db	Not_Supported_FCB		; 15h * Sequential Write
	db	Not_Supported_FCB		; 16h * Create File With FCB
	db	Rename_FCB			; 17h - Rename File With FCB
	db	No_Translation			; 18h - UNUSED
	db	No_Translation			; 19h - Get Current Disk
	db	Set_DTA 			; 1Ah - Set DTA Address
	db	Get_Drive_Data			; 1Bh - Get Default Drive Data
	db	Get_Drive_Data			; 1Ch - Get Drive Data
	db	No_Translation			; 1Dh - UNUSED
	db	No_Translation			; 1Eh - UNUSED
	db	Get_Drive_Data			; 1Fh - Get Drive Parameter Blk
	db	No_Translation			; 20h - UNUSED
	db	Not_Supported_FCB		; 21h * Random Read
	db	Not_Supported_FCB		; 22h * Random Write
	db	Not_Supported_FCB		; 23h * Get File Size
	db	Not_Supported_FCB		; 24h * Set Relative Record
	db	Set_Int_Vector			; 25h - Set interrupt vector
	db	Create_PSP			; 26h - Create PSP
	db	Not_Supported_FCB		; 27h * Random block read
	db	Not_Supported_FCB		; 28h * Random block write
	db	Parse_Filename			; 29h - Parse filename
	db	No_Translation			; 2Ah - Get date
	db	No_Translation			; 2Bh - Set date
	db	No_Translation			; 2Ch - Get time
	db	No_Translation			; 2Dh - Set time
	db	No_Translation			; 2Eh - Set/Reset verify flag
	db	Get_DTA 			; 2Fh - Get DTA address
	db	No_Translation			; 30h - Get DOS version
	db	TSR				; 31h - Terminate and Stay Res
	db	Get_Dev_Param_Block		; 32h - Get device parameter blk
	db	No_Translation			; 33h - Get/Set Control-C Flag
	db	Return_ESBX			; 34h - Get Address of InDOS
	db	Get_Int_Vector			; 35h - Get Interrupt Vector
	db	No_Translation			; 36h - Get Disk Free Space
	db	No_Translation			; 37h - Char Oper
	db	Get_Set_Country 		; 38h - Get/Set Current Country
	db	Map_ASCIIZ_DS_DX		; 39h - Create Directory
	db	Map_ASCIIZ_DS_DX		; 3Ah - Remove Directory
	db	Map_ASCIIZ_DS_DX		; 3Bh - Change Current Directory
	db	Map_ASCIIZ_DS_DX		; 3Ch - Create File with Handle
	db	Map_ASCIIZ_DS_DX		; 3Dh - Open File with Handle
	db	No_Translation			; 3Eh - Close File with Handle
	db	Read_Write_File 		; 3Fh - Read File or Device
	db	Read_Write_File 		; 40h - Write File or Device
	db	Map_ASCIIZ_DS_DX		; 41h - Delete File
	db	Move_File_Pointer		; 42h - Move file pointer
	db	Map_ASCIIZ_DS_DX		; 43h - Get/Set File Attributes
	db	IOCTL				; 44h - IOCTL
	db	No_Translation			; 45h - Duplicate File Handle
	db	No_Translation			; 46h - Force Duplicate Handle
	db	Get_Current_Directory		; 47h - Get Current Directory
	db	Allocate_Memory_Block		; 48h - Allocate Memory Block
	db	Free_Memory_Block		; 49h - Free Memory Block
	db	Resize_Memory_Block		; 4Ah - Resize Memory Block
	db	Load_Exec			; 4Bh - Load and Exec Program
	db	Terminate			; 4Ch - Terminate with Ret Code
	db	No_Translation			; 4Dh - Get Ret Code Child Proc
	db	Find_First_File_Handle		; 4Eh - Find First File
	db	Find_Next_File_Handle		; 4Fh - Find Next File
	db	Set_PSP 			; 50h - Set PSP Segment
	db	Get_PSP 			; 51h - Get PSP Segment
	db	Return_ESBX			; 52h - Get List of Lists (invars)
	db	Translate_BPB			; 53h - Translate BPB
	db	No_Translation			; 54h - Get Verify Flag
	db	Create_PSP			; 55h - Create PSP
	db	Rename_File			; 56h - Rename File
	db	No_Translation			; 57h - Get/Set Date/Time File
	db	No_Translation			; 58h - Get/Set Alloc Strategy
	db	No_Translation			; 59h - Get Extended Error Info
	db	Create_Temp_File		; 5Ah - Create Temporary File
	db	Map_ASCIIZ_DS_DX		; 5Bh - Create New File
	db	No_Translation			; 5Ch - Lock/Unlock File Region
	db	Func_5Dh			; 5Dh - Server DOS call
	db	Func_5Eh			; 5Eh - Net Name/Printer Setup
	db	Func_5Fh			; 5Fh - Network redir stuff
	db	Not_Supported_Bad		; 60h - NameTrans
	db	No_Translation			; 61h - UNUSED
	db	Get_PSP 			; 62h - Get PSP Address
ifdef DBCS
	db	Return_DSSI			; 63h - Get DBCS Vector
else
	db	Not_Supported_Better		; 63h - Hangool call
endif
	db	Not_Supported_Bad		; 64h - Set Prn Flag
	db	Get_Extended_Country_Info	; 65h - Get Extended Country Info
	db	No_Translation			; 66h - Get/Set Global Code Page
	db	No_Translation			; 67h - Set Handle Count
	db	No_Translation			; 68h - Commit File
	db	No_Translation			; 69h -
	db	No_Translation			; 6Ah -
	db	No_Translation			; 6Bh -
	db	Map_ASCIIZ_DS_SI		; 6Ch - Extended open
	.ERRNZ $-DOSMGR_XLat_Table-Max_Supported_DOS_Call-1

Create_API_Entry MACRO Name
	Name = ($-DOSMGR_API_Table) / 4
	dd	OFFSET32 Name&_API
	ENDM

	ALIGN	4

DOSMGR_API_Table LABEL DWORD
	Create_API_Entry No_Translation
	Create_API_Entry NOT_WORKING
	Create_API_Entry Display_String
	Create_API_Entry Buffered_Keyboard_Input
	Create_API_Entry Flush_Buff_Read_Kbd
	Create_API_Entry Map_ASCIIZ_DS_DX
	Create_API_Entry Get_Dev_Param_Block
	Create_API_Entry Get_Set_Country
	Create_API_Entry Find_File_FCB
	Create_API_Entry Map_FCB
	Create_API_Entry Rename_FCB
	Create_API_Entry Set_DTA
	Create_API_Entry Get_DTA
	Create_API_Entry Get_Drive_Data
	Create_API_Entry Return_ESBX
	Create_API_Entry Parse_Filename
	Create_API_Entry Not_Supported_Bad
	Create_API_Entry Not_Supported_Better
	Create_API_Entry Not_Supported_FCB
	Create_API_Entry Set_Int_Vector
	Create_API_Entry Get_Int_Vector
	Create_API_Entry Rename_File
	Create_API_Entry Get_Current_Directory
	Create_API_Entry Read_Write_File
	Create_API_Entry IOCTL
	Create_API_Entry Find_First_File_Handle
	Create_API_Entry Find_Next_File_Handle
	Create_API_Entry Allocate_Memory_Block
	Create_API_Entry Free_Memory_Block
	Create_API_Entry Func_5Dh
	Create_API_Entry Resize_Memory_Block
	Create_API_Entry Func_5Eh
	Create_API_Entry Func_5Fh
	Create_API_Entry Set_PSP
	Create_API_Entry Get_PSP
	Create_API_Entry Translate_BPB
	Create_API_Entry Create_PSP
	Create_API_Entry Create_Temp_File
	Create_API_Entry Load_Exec
	Create_API_Entry Sort_Of_Terminate
	Create_API_Entry Terminate
	Create_API_Entry Get_Extended_Country_Info
	Create_API_Entry TSR
	Create_API_Entry Move_File_Pointer
	Create_API_Entry Map_ASCIIZ_DS_SI
ifdef DBCS
	Create_API_Entry Return_DSSI
endif

PUBLIC NOT_WORKING_API
PUBLIC No_Translation_API


NOT_WORKING_API:
IFDEF DEBUG
	Xlat_API_Jmp_To_Proc DOSMGR_Debug_FixMe_Warn
ENDIF
Not_Supported_FCB_API:
IFDEF DEBUG
	Xlat_API_Jmp_To_Proc DOSMGR_Debug_FCB_Warn
ENDIF
Not_Supported_Bad_API:
IFDEF DEBUG
	Xlat_API_Jmp_To_Proc DOSMGR_Debug_NS_Bad_Warn
ENDIF
Not_Supported_Better_API:
IFDEF DEBUG
	Xlat_API_Jmp_To_Proc DOSMGR_Debug_NS_Better_Warn
ENDIF
No_Translation_API:
	Xlat_API_Exec_Int    21h

Buffered_Keyboard_Input_API:
	Xlat_API_Calc_Len    ds, dx, DOSMGR_Calc_Input_Buff_Size
	Xlat_API_Exec_Int    21h

Display_String_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Display_String

Flush_Buff_Read_Kbd_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Flush_Read

Map_FCB_API:
	Xlat_API_Calc_Len    ds, dx, DOSMGR_Calc_FCB_Size
	Xlat_API_Exec_Int    21h

Find_File_FCB_API:
	Xlat_API_Jmp_To_Proc DOSMGR_FCB_Find_Copy_DTA

Return_ESBX_API:
	Xlat_API_Return_Ptr  es, bx
	Xlat_API_Exec_Int    21h

ifdef DBCS
Return_DSSI_API:
	Xlat_API_Return_Ptr  ds, si
	Xlat_API_Exec_Int    21h
endif

Parse_Filename_API:
	Xlat_API_Calc_Len    es, di, DOSMGR_Calc_FCB_Size
	Xlat_API_Jmp_To_Proc DOSMGR_Parse_Filename

Map_ASCIIZ_DS_DX_API:
	Xlat_API_ASCIIZ      ds, dx
	Xlat_API_Exec_Int    21h

Get_Dev_Param_Block_API:
	Xlat_API_Return_Ptr  ds, bx
	Xlat_API_Exec_Int    21h

Get_Set_Country_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Get_Set_Country

Rename_FCB_API:
	Xlat_API_Fixed_Len   ds, dx, 25h
	Xlat_API_Exec_Int    21h

Set_DTA_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Set_DTA

Get_DTA_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Get_DTA

Get_Drive_Data_API:
	Xlat_API_Return_Ptr  ds, bx
	Xlat_API_Exec_Int    21h

Rename_File_API:
	Xlat_API_ASCIIZ      ds, dx
	Xlat_API_ASCIIZ      es, di
	Xlat_API_Exec_Int    21h

Set_Int_Vector_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Set_Interrupt_Vector

Get_Int_Vector_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Get_Interrupt_Vector

Read_Write_File_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Read_Or_Write_File

IOCTL_API:
	Xlat_API_Jmp_To_Proc DOSMGR_IOCTL

Get_Current_Directory_API:
	Xlat_API_Fixed_Len   ds, si, 64
	Xlat_API_Exec_Int    21h

Func_5Dh_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Func_5Dh

Func_5Eh_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Func_5Eh

Func_5Fh_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Func_5Fh

Allocate_Memory_Block_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Allo_Mem_Block

Free_Memory_Block_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Free_Mem_Block

Resize_Memory_Block_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Resize_Mem_Block

Find_First_File_Handle_API:
	Xlat_API_ASCIIZ      ds, dx
Find_Next_File_Handle_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Find_File_Copy_DTA

Set_PSP_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Set_PSP

Get_PSP_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Get_PSP

Translate_BPB_API:
	Xlat_API_Calc_Len    ds, si, DOSMGR_Calc_BPB_Size
	Xlat_API_Fixed_Len   es, bp, 33
	Xlat_API_Exec_Int    21h

Create_PSP_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Create_PSP

Create_Temp_File_API:
	Xlat_API_Calc_Len    ds, dx, DOSMGR_Calc_Tmp_Filename_Size
	Xlat_API_Exec_Int    21h

Sort_Of_Terminate_API:
	XLAT_API_Jmp_To_Proc DOSMGR_Sort_Of_Terminate

Terminate_API:
	XLAT_API_Jmp_To_Proc DOSMGR_Terminate


Get_Extended_Country_Info_API:
	Xlat_API_Var_Len     es, di, cx
	Xlat_API_Exec_Int    21h

Move_File_Pointer_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Move_File_Pointer

TSR_API:
	Xlat_API_Jmp_To_Proc DOSMGR_TSR

;------------------------------------------------------------------------------

Net_Func_2_3_And_5:
	Xlat_API_Fixed_Len   ds, si, 16
	Xlat_API_Fixed_Len   es, di, 128
	Xlat_API_Exec_Int    21h

Map_ASCIIZ_DS_SI_API:
	Xlat_API_ASCIIZ      ds, si
	Xlat_API_Exec_Int    21h

Get_Machine_Name_API:
	Xlat_API_Fixed_Len   ds, dx, 16
	Xlat_API_Exec_Int    21h

Get_Printer_Setup_API:
	Xlat_API_Var_Len     ds, si, cx
	Xlat_API_Exec_Int    21h

Set_Printer_Setup_API:
	Xlat_API_Fixed_Len   es, di, 64
	Xlat_API_Exec_Int    21h

Get_Country_API:
	Xlat_API_Fixed_Len   ds, dx, 34
	Xlat_API_Exec_Int    21h

Map_DPL_API:
	Xlat_API_Fixed_Len   ds, dx, <(SIZE DPL)>
	Xlat_API_Exec_Int    21h

Load_Exec_API:
	Xlat_API_Jmp_To_Proc DOSMGR_Load_Exec

;------------------------------------------------------------------------------

	ALIGN	4

Func_5Dh_Xlat_Table LABEL DWORD
	dd	OFFSET32 Not_Supported_Bad_API	; 0
	dd	OFFSET32 Map_DPL_API		; 1
	dd	OFFSET32 Not_Supported_Bad_API	; 2
	dd	OFFSET32 Map_DPL_API		; 3
	dd	OFFSET32 Map_DPL_API		; 4
	dd	OFFSET32 Not_Supported_Bad_API	; 5
	dd	OFFSET32 Not_Supported_Bad_API	; 6
	dd	OFFSET32 No_Translation_API	; 7
	dd	OFFSET32 No_Translation_API	; 8
	dd	OFFSET32 No_Translation_API	; 9
	dd	OFFSET32 Map_DPL_API		; 10
	dd	OFFSET32 Not_Supported_Bad_API	; 11
	Max_5Dh_Func EQU ($-Func_5Dh_Xlat_Table) / 4 - 1

Func_5Eh_Xlat_Table LABEL DWORD
	dd	OFFSET32 Get_Machine_Name_API
	dd	OFFSET32 Map_ASCIIZ_DS_DX_API
	dd	OFFSET32 Get_Printer_Setup_API
	dd	OFFSET32 Set_Printer_Setup_API
	Max_5Eh_Func EQU ($-Func_5Eh_Xlat_Table) / 4 - 1


;------------------------------------------------------------------------------
;			    D E B U G	D A T A
;------------------------------------------------------------------------------

IFDEF DEBUG

	PUBLIC Debug_DOS_Call_Count
	PUBLIC Debug_DOS_Call_Time
	PUBLIC Debug_Trace_Level
	PUBLIC Debug_Call_Start_Time
	PUBLIC Debug_Total_Time
	PUBLIC Debug_DOS_Read_Size
	PUBLIC Debug_DOS_Write_Size

	PUBLIC Debug_DOS_Buff_Read_Size
	PUBLIC Debug_DOS_Buff_Read_Count
	PUBLIC Debug_DOS_Buff_Write_Size
	PUBLIC Debug_DOS_Buff_Write_Count


	ALIGN	4
Debug_DOS_Call_Count	dd	Max_Supported_DOS_Call+1 DUP (0)
Debug_DOS_Call_Time	dd	Max_Supported_DOS_Call+1 DUP (0)

Debug_DOS_Read_Size	dd	0
Debug_DOS_Write_Size	dd	0

Debug_DOS_Buff_Read_Size    dd	0
Debug_DOS_Buff_Read_Count   dd	0
Debug_DOS_Buff_Write_Size   dd	0
Debug_DOS_Buff_Write_Count  dd	0

Debug_Call_Start_Time	dd	?
Debug_Total_Time	dd	0

Debug_Trace_Level	db	0

Debug_Trace_Str db "DOSTRACELEVEL", 0

ENDIF

VxD_DATA_ENDS

VxD_IDATA_SEG
EXTRN INICacheDriveData:BYTE
VxD_IDATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   DOSMGR_Int21_API_Map_Crit_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;	Assumes nothing
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, Flags
;
;==============================================================================

BeginProc DOSMGR_Int21_API_Map_Crit_Init, PUBLIC

	mov	eax, 21h
	mov	esi, OFFSET32 DOSMGR_Int_21_Mapper
	call	DOSMGR_Init_Hook_Int

	mov	eax, 25h
	mov	esi, OFFSET32 DOSMGR_Int_25h_And_26h
	call	DOSMGR_Init_Hook_Int

	mov	eax, 26h
	mov	esi, OFFSET32 DOSMGR_Int_25h_And_26h
	call	DOSMGR_Init_Hook_Int

	clc
	ret

EndProc DOSMGR_Int21_API_Map_Crit_Init


;******************************************************************************
;
;   DOSMGR_Init_Hook_Int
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

BeginProc DOSMGR_Init_Hook_Int

IFDEF DEBUG
	VMMcall Get_PM_Int_Vector
	jz	SHORT DOSMGR_IHI_Vector_Not_Hooked
	Debug_Out "WARNING:  DOSMGR will hook PMode interrupt #AL which is now hooked & will not chain!"
DOSMGR_IHI_Vector_Not_Hooked:
ENDIF

	mov	edx, eax
	VMMcall Allocate_PM_Call_Back
	mov	ecx, eax
	xchg	edx, eax
	movzx	edx, dx
	shr	ecx, 10h
	VMMjmp	Set_PM_Int_Vector

EndProc DOSMGR_Init_Hook_Int


;******************************************************************************
;
;   DOSMGR_Int21_API_Map_Dev_Init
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

BeginProc DOSMGR_Int21_API_Map_Dev_Init

IFDEF DEBUG
	pushad
	mov	eax, 1
	xor	esi, esi
	mov	edi, OFFSET32 Debug_Trace_Str
	VMMcall Get_Profile_Decimal_Int
	mov	[Debug_Trace_Level], al
	popad
ENDIF

	pushad
	Push_Client_State
	VMMcall Begin_Nest_V86_Exec
	mov	[ebp.Client_AX], 3000h		; Get DOS version
	mov	eax, 21h
	VMMcall Exec_Int
	mov	eax, [ebp.Client_EAX]
	mov	[DOS_Major_Ver], al
	mov	[DOS_Minor_Ver], ah
	VMMcall End_Nest_Exec
	Pop_Client_State

;
;   Check for System.Ini entry that disables the drive info cache
;
	mov	edi,offset32 INICacheDriveData
	xor	esi, esi
	mov	al, [Disk_Info_Cache_Enabled]
	VMMcall Get_Profile_Boolean
	mov	[Disk_Info_Cache_Enabled], al

	popad
	clc
	ret

EndProc DOSMGR_Int21_API_Map_Dev_Init


VxD_ICODE_ENDS



VxD_CODE_SEG

;******************************************************************************
;
;   DOSMGR_Int_21_Mapper
;
;   DESCRIPTION:
;
;   ENTRY:
;
;
;   EXIT:
;
;   USES:
;
;
;==============================================================================

BeginProc DOSMGR_Int_21_Mapper

	VMMcall Simulate_Iret
	movzx	eax, [ebp.Client_AH]
	DM_DC_Queue_Out "Last DOS call = #AX"

	cmp	eax, Max_Supported_DOS_Call
	ja	DEBFAR DOSMGR_I21_Unknown
	movzx	edx, DOSMGR_XLat_Table[eax]
	mov	edx, DOSMGR_API_Table[edx*4]

;------------------------------------------------------------------------------
IFDEF DEBUG
VxD_DATA_SEG
EXTRN Debug_In_Int_24h:BYTE
VxD_DATA_ENDS

	cmp	[Debug_In_Int_24h], 0
	je	SHORT Debug_Not_Bogus_24h
	cmp	eax, 51h
	je	SHORT Debug_Not_Bogus_24h
	cmp	eax, 50h
	je	SHORT Debug_Not_Bogus_24h
	cmp	eax, 59h
	je	SHORT Debug_Not_Bogus_24h
	cmp	eax, 12
	jbe	SHORT Debug_Not_Bogus_24h
	Debug_Out "ERROR!  DOS call #AL while processing an Int 24h!"
Debug_Not_Bogus_24h:
	inc	[Debug_DOS_Call_Count][eax*4]
	cmp	[Debug_Trace_Level], 0
	je	DM_I21_No_Trace
	pushad


	cmp	[Debug_Trace_Level], 2
	jb	DM_I21_Get_Time

	movzx	eax, [ebp.Client_AH]
	EXTRN	Debug_Name_Off_Table:DWORD
	mov	esi, DWORD PTR Debug_Name_Off_Table[eax*4]
	xor	ecx, ecx
	cmp	eax, 4Eh			; Find first
	je	SHORT DM_I21_Is_ASCIIZ
	cmp	eax, 56h			; Rename file
	je	SHORT DM_I21_Is_ASCIIZ
	cmp	DOSMGR_XLat_Table[eax], Map_ASCIIZ_DS_DX
	jne	SHORT DM_I21_Display_Call
DM_I21_Is_ASCIIZ:
	Client_Ptr_Flat ecx, ds, dx

DM_I21_Display_Call:
	cmp	[Debug_Trace_Level], 2
	je	SHORT DM_I21_Show_Debug_Term

	pushad
	VMMcall Out_Mono_String
	popad
	jecxz	SHORT DM_I21_End_Mono_Line
	Mono_Out " ", NO_EOL
	pushad
	mov	esi, ecx
	VMMcall Out_Mono_String
	popad

DM_I21_End_Mono_Line:
	Mono_Out " "


DM_I21_Show_Debug_Term:
	test	ecx, ecx
	jz	DM_I21_Term_Out_Done
	pushad
	VMMcall Out_Debug_String
	popad
	Trace_Out " ", NO_EOL
	pushad
	mov	esi, ecx
	VMMcall Out_Debug_String
	popad
	cmp	eax, 56h			; Rename file
	jne	SHORT DM_I21_Check_Find_First
	Trace_Out " to ", No_EOL

	pushad
	Client_Ptr_Flat esi, es, di
	VMMcall Out_Debug_String
	popad
	Trace_Out " "

	jmp	SHORT DM_I21_Term_Out_Done


DM_I21_Check_Find_First:
	cmp	eax, 4Eh
	jne	SHORT DM_I21_Term_Out_Done
	mov	eax, [ebp.Client_ECX]
	test	al, 10b
	jz	SHORT Foo1
	Trace_Out " Hidden", No_EOL
Foo1:
	test	al, 100b
	jz	SHORT Foo2
	Trace_Out " System", No_EOL
Foo2:
	test	al, 1000b
	jz	SHORT Foo3
	Trace_Out " Volume-Label", No_EOL
Foo3:
	test	al, 10000b
	jz	SHORT Foo4
	Trace_Out " Subdir", No_EOL
Foo4:
	Trace_Out " "


DM_I21_Term_Out_Done:
	cmp	[Debug_Trace_Level], 2
	je	SHORT DM_I21_Get_Time

	mov	eax, [ebp.Client_EAX]
	mov	ebx, [ebp.Client_EBX]
	mov	ecx, [ebp.Client_ECX]
	mov	edx, [ebp.Client_EDX]
	mov	edi, [ebp.Client_EDI]
	mov	esi, [ebp.Client_ESI]
	Mono_Out "AX=#AX  BX=#BX  CX=#CX  DX=#DX  SI=#SI  DI=#DI  ",No_EOL

	mov	cx, [ebp.Client_DS]
	mov	dx, [ebp.Client_ES]
	Mono_Out "DS=#CX  ES=#DX"

	mov	al, [Debug_Trace_Level]
	cmp	al, 4
	jb	SHORT DM_I21_Get_Time
	cmp	al, 5
	je	short DM_I21_Get_Time

	mov	eax, [ebp.Client_EAX]
	Debug_Out "Start of call #AX"

DM_I21_Get_Time:
	VMMcall Get_System_Time
	mov	[Debug_Call_Start_Time], eax

	popad
	pushad

	VxDcall V86MMGR_Xlat_API

	popad
	pushad

	mov	ecx, [Debug_Call_Start_Time]
	VMMcall Get_System_Time
	mov	ebx, eax
	sub	ebx, ecx
	mov	edx, [Debug_Total_Time]
	add	edx, ebx
	mov	[Debug_Total_Time], edx


	TestMem [ebp.Client_EFlags], CF_Mask
	jnz	SHORT DM_I21_Ignore_It

	movzx	edi, [ebp.Client_AX]
	cmp	[esp.Pushad_EAX], 3Fh
	je	SHORT DM_I21_It_Be_A_Read
	cmp	[esp.Pushad_EAX], 40h
	jne	SHORT DM_I21_Ignore_It

	add	[Debug_DOS_Write_Size], edi
	pushad
	VMMcall Get_Cur_VM_Handle
	mov	ax, [ebp.Client_DS]
	movzx	edx, [ebp.Client_DX]
	call	DOSMGR_Get_Sel_Base
	popad
	jc	SHORT DM_I21_Ignore_It
	add	[Debug_DOS_Buff_Write_Size], edi
	inc	[Debug_DOS_Buff_Write_Count]
	jmp	SHORT DM_I21_Ignore_It

DM_I21_It_Be_A_Read:
	add	[Debug_DOS_Read_Size], edi
	pushad
	VMMcall Get_Cur_VM_Handle
	mov	ax, [ebp.Client_DS]
	movzx	edx, [ebp.Client_DX]
	call	DOSMGR_Get_Sel_Base
	popad
	jc	SHORT DM_I21_Ignore_It
	add	[Debug_DOS_Buff_Read_Size], edi
	inc	[Debug_DOS_Buff_Read_Count]

DM_I21_Ignore_It:
	mov	edi, [esp.Pushad_EAX]
	add	[Debug_DOS_Call_Time][edi*4], ebx

	cmp	[Debug_Trace_Level], 1
	je	DM_I21_Trace_Done

	cmp	DOSMGR_XLat_Table[edi], Map_ASCIIZ_DS_DX
	jne	SHORT DM_I21_Finish_Trace
	mov	edi, [ebp.Client_EAX]
	TestMem [ebp.Client_EFlags], CF_Mask
	jnz	SHORT DM_I21_Trace_Fail
	Trace_Out " - WORKED #DI"
	jmp	SHORT DM_I21_Finish_Trace

DM_I21_Trace_Fail:
	Trace_Out " - FAILED #DI"


DM_I21_Finish_Trace:
	cmp	[Debug_Trace_Level], 2
	je	DM_I21_Trace_Done

	pushad

	mov	eax, [ebp.Client_EAX]
	mov	ebx, [ebp.Client_EBX]
	mov	ecx, [ebp.Client_ECX]
	mov	edx, [ebp.Client_EDX]
	mov	edi, [ebp.Client_EDI]
	mov	esi, [ebp.Client_ESI]
	Mono_Out "   #AX     #BX     #CX     #DX     #SI     #DI  ",No_EOL

	mov	cx, [ebp.Client_DS]
	mov	dx, [ebp.Client_ES]
	Mono_Out "   #CX     #DX     ", No_EOL

	TestMem [ebp.Client_Flags], CF_Mask
	jnz	short DM_I21_Carry_Is_Set
	Mono_Out "NC"
	jmp	short DM_I21_Dump_Times
DM_I21_Carry_Is_Set:
	Mono_Out "CY"

DM_I21_Dump_Times:
	popad

	VMMcall Debug_Convert_Hex_Decimal
	mov	edi, eax			; EDI = Current time

	mov	eax, ecx
	VMMcall Debug_Convert_Hex_Decimal
	mov	ecx, eax			; ECX = Start time

	mov	eax, ebx
	VMMcall Debug_Convert_Hex_Decimal
	mov	ebx, eax			; EBX = Elapsed time

	mov	eax, edx
	VMMcall Debug_Convert_Hex_Decimal	; EAX = Total elapsed

	Mono_Out "   Start=#ECX    Return=#EDI    Total=#EAX    Elapsed=#BX"

	cmp	[Debug_Trace_Level], 5
	jb	SHORT DM_I21_Trace_Done

	mov	eax, [ebp.Client_EAX]
	Debug_Out "Returned from call #AX"

DM_I21_Trace_Done:
	popad
	ret

;------------------------------------------------------------------------------
DM_I21_No_Trace:
ENDIF
	VxDjmp	V86MMGR_Xlat_API

;
;   DOS call value in AH is not recognized.
;
DOSMGR_I21_Unknown:
IFDEF DEBUG
	cmp	eax, 0DCh			; Q: Novell installation check?
	je	SHORT DM_I21M_Dont_Whine
	Trace_Out "WARNING:  Unknown DOS call AH=#AL will not be translated"
DM_I21M_Dont_Whine:
ENDIF
	mov	edx, OFFSET32 No_Translation_API
	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Int_21_Mapper

IFDEF DEBUG

;******************************************************************************
;
;   DOSMGR_Debug_NS_Better_Warn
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

BeginProc DOSMGR_Debug_NS_Better_Warn

	mov	dx,[ebp.Client_AX]

	trace_out "WARNING: DOS INT 21 call AX=#DX will not be translated."
	trace_out "         Use of this call by a Prot Mode app is not"
	trace_out "         appropriate. There is a better INT 21 call, or a"
	debug_out "         Windows call which should be used instead of this."

	mov	edx,offset32 No_Translation_API

	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Debug_NS_Better_Warn

;******************************************************************************
;
;   DOSMGR_Debug_NS_Bad_Warn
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

BeginProc DOSMGR_Debug_NS_Bad_Warn

	mov	dx,[ebp.Client_AX]

	trace_out "WARNING: DOS INT 21 call AX=#DX will not be translated."
	trace_out "         Use of this call is not supported from Prot"
	debug_out "         mode applications."

	mov	edx,offset32 No_Translation_API

	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Debug_NS_Bad_Warn

;******************************************************************************
;
;   DOSMGR_Debug_FixMe_Warn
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

BeginProc DOSMGR_Debug_FixMe_Warn

	mov	dx,[ebp.Client_AX]

	trace_out "WARNING: DOS INT 21 call AX=#DX will not be translated."
	debug_out "         Implementation of this call is not complete."

	mov	edx,offset32 No_Translation_API

	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Debug_FixMe_Warn

;******************************************************************************
;
;   DOSMGR_Debug_FCB_Warn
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

BeginProc DOSMGR_Debug_FCB_Warn

	mov	dx,[ebp.Client_AX]

	trace_out "WARNING: DOS INT 21 call AX=#DX will not be translated."
	trace_out "         Protected mode applications should not be using"
	trace_out "         this type of FCB call. Convert this application"
	debug_out "         to use the handle calls."

	mov	edx,offset32 No_Translation_API

	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Debug_FCB_Warn

ENDIF

;******************************************************************************
;
;   DOSMGR_Display_String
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

BeginProc DOSMGR_Display_String

	push	fs
	push	eax
	push	esi
	push	[ebp.Client_EAX]
	push	[ebp.Client_EDX]
	mov	eax, (Client_DS SHL 8)+Client_DX
	VxDcall V86MMGR_Load_Client_Ptr
	mov	[ebp.Client_AH], 2
DS_Loop:
	Begin_Touch_1st_Meg
	mov	al, fs:[esi]
	End_Touch_1st_Meg
	cmp	al, "$"
	je	SHORT DS_Exit
	mov	[ebp.Client_DL], al
	call	DOSMGR_Reflect_Int_21h
	inc	esi
	jmp	DS_Loop

DS_Exit:
	pop	[ebp.Client_EDX]
	pop	[ebp.Client_EAX]
	pop	esi
	pop	eax
	pop	fs

	ret

EndProc DOSMGR_Display_String


;******************************************************************************
;
;   DOSMGR_Calc_Input_Buff_Size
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

BeginProc DOSMGR_Calc_Input_Buff_Size

	Begin_Touch_1st_Meg
	movzx	ecx, BYTE PTR fs:[esi]
	End_Touch_1st_Meg
	add	ecx, 2
	ret

EndProc DOSMGR_Calc_Input_Buff_Size


;******************************************************************************
;
;   DOSMGR_Set_DTA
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

BeginProc DOSMGR_Set_DTA

	push	eax
	push	ebx

	mov	eax, [ebp.Client_EDX]
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT SDTA_Save_Offset
	movzx	eax, ax

SDTA_Save_Offset:
	add	ebx, [DM_CB_Offset]

	mov	[ebx.DM_CB_DTA_Offset], eax
	mov	ax, [ebp.Client_DS]
	mov	[ebx.DM_CB_DTA_Selector], ax

;
;   Reset the pointer to the last real mode DTA so we will always reset it.
;
	xor	eax, eax
	mov	[ebx.DM_Last_DTA_Buffer], eax

	pop	ebx
	pop	eax
	ret

EndProc DOSMGR_Set_DTA


;******************************************************************************
;
;   DOSMGR_Get_DTA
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

BeginProc DOSMGR_Get_DTA

	push	eax
	push	ebx

	add	ebx, [DM_CB_Offset]

	movzx	eax, [ebx.DM_CB_DTA_Selector]

;
;   Some hosebag programs set the DTA to a selector that they later free!
;   This test makes sure that this does not cause us to crash.
;
	verw	ax
	jz	SHORT GDTA_Sel_OK
	Debug_Out "ERROR:  Selector #AX is invalid and set to current DTA! -- DTA set to 0!"
	xor	eax, eax
	mov	[ebx.DM_CB_DTA_Selector], ax
	mov	[ebx.DM_CB_DTA_Offset], eax

GDTA_Sel_OK:
	mov	[ebp.Client_ES], ax

	mov	eax, [ebx.DM_CB_DTA_Offset]
	mov	[ebp.Client_BX], ax
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jz	SHORT GDTA_Exit
	mov	[ebp.Client_EBX], eax

GDTA_Exit:
	pop	ebx
	pop	eax
	ret

EndProc DOSMGR_Get_DTA


;******************************************************************************
;
;   DOSMGR_Calc_FCB_Size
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

BeginProc DOSMGR_Calc_FCB_Size

	mov	ecx, 25h			; Assume standard FCB
	Begin_Touch_1st_Meg
	cmp	BYTE PTR fs:[esi], 0FFh 	; Q: Extended?
	End_Touch_1st_Meg
	je	SHORT CFS_Extended_FCB		;    Y: Bigger!
	ret					;    N: ECX is right

CFS_Extended_FCB:
	add	ecx, 7				; Ext FCBs are 7 bytes bigger
	ret

EndProc DOSMGR_Calc_FCB_Size

;******************************************************************************
;
;   DOSMGR_FCB_Find_Copy_DTA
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

BeginProc DOSMGR_FCB_Find_Copy_DTA

	push	fs
	pushad

	mov	eax, (Client_DS*100h)+Client_DX
	VxDcall V86MMGR_Load_Client_Ptr
	call	DOSMGR_Calc_FCB_Size

	jmp	SHORT FF_Do_Find

EndProc DOSMGR_FCB_Find_Copy_DTA


;******************************************************************************
;
;   DOSMGR_Find_File_Copy_DTA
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

BeginProc DOSMGR_Find_File_Copy_DTA

	push	fs
	pushad

	mov	ecx, 43

FF_Do_Find:
	mov	eax, [DM_CB_Offset]

	mov	fs, [ebx+eax.DM_CB_DTA_Selector]
	mov	esi, [ebx+eax.DM_CB_DTA_Offset]
	stc					; COPY IT IN!
	VxDcall V86MMGR_Allocate_Buffer

	cmp	[ebx+eax.DM_Last_DTA_Buffer], edi
	je	SHORT FF_Same_As_Last_Time
	mov	[ebx+eax.DM_Last_DTA_Buffer], edi

	push	DWORD PTR [ebp.Client_Alt_DS]
	push	[ebp.Client_EAX]
	push	[ebp.Client_EDX]

	mov	[ebp.Client_DX], di
	shr	edi, 16
	mov	[ebp.Client_Alt_DS], di
	mov	[ebp.Client_AH], 1Ah

	call	DOSMGR_Reflect_Int_21h

	pop	[ebp.Client_EDX]
	pop	[ebp.Client_EAX]
	pop	DWORD PTR [ebp.Client_Alt_DS]

FF_Same_As_Last_Time:
	cmp	[ebp.Client_AH], 12h
	ja	SHORT FF_Not_FCB

	mov	edx, OFFSET32 Map_FCB_API
	VxDcall V86MMGR_Xlat_API
	jmp	SHORT FF_Release_DTA_Buffer

FF_Not_FCB:
	call	DOSMGR_Reflect_Int_21h

FF_Release_DTA_Buffer:
	stc
	VxDcall V86MMGR_Free_Buffer

	popad
	pop	fs
	ret

EndProc DOSMGR_Find_File_Copy_DTA


;******************************************************************************
;
;   DOSMGR_Flush_Read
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

BeginProc DOSMGR_Flush_Read

	mov	edx, OFFSET32 No_Translation_API
	cmp	[ebp.Client_AL], 0Ah
	jne	SHORT FR_Xlat_API
	mov	edx, OFFSET32 Buffered_Keyboard_Input_API
FR_Xlat_API:
	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Flush_Read

;******************************************************************************
;
;   DOSMGR_Get_Interrupt_Vector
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

BeginProc DOSMGR_Get_Interrupt_Vector

	Assert_Cur_VM_Handle ebx

	pushad
	movzx	eax, [ebp.Client_AL]
	VMMcall Get_PM_Int_Vector
	mov	[ebp.Client_ES], cx
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT DOSMGR_GIV_32_Bit
	mov	[ebp.Client_BX], dx
	popad
	ret

DOSMGR_GIV_32_Bit:
	mov	[ebp.Client_EBX], edx
	popad
	ret

EndProc DOSMGR_Get_Interrupt_Vector


;******************************************************************************
;
;   DOSMGR_Set_Interrupt_Vector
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

BeginProc DOSMGR_Set_Interrupt_Vector

	Assert_Cur_VM_Handle ebx

	movzx	eax, [ebp.Client_AL]
	movzx	ecx, [ebp.Client_DS]
	mov	edx, [ebp.Client_EDX]

	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT DOSMGR_SIV_Set_Now
	movzx	edx, dx

DOSMGR_SIV_Set_Now:
	VMMjmp	Set_PM_Int_Vector

EndProc DOSMGR_Set_Interrupt_Vector


;******************************************************************************
;
;   DOSMGR_Parse_Filename
;
;   DESCRIPTION:
;	At this point, the FCB has been mapped.  This procedure will map
;	the file name and then return with (E)SI pointing past the parsed
;	string.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	Client_ESI incremented past part of string parsed
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Parse_Filename

	push	fs
	pushad

	mov	ax, (Client_DS * 100h) + Client_SI
	VxDcall V86MMGR_Load_Client_Ptr 	; FS:ESI -> Buffer to Xlat

	mov	ecx, 20 			; Max of 20 bytes
	stc					; Copy the data in
	VxDcall V86MMGR_Allocate_Buffer 	; Copy the sucker to V86 land
						; EDI = Seg:Offset of buffer
	mov	eax, edi			; Will destroy eax

	mov	[ebp.Client_SI], ax		; Set new offset for V86 mode

	shr	eax, 16
	xchg	[ebp.Client_Alt_DS], ax 	; Set V86 segment

	call	DOSMGR_Reflect_Int_21h		; Do the interrupt

	stc					; Copy the data back out
	VxDcall V86MMGR_Free_Buffer		; Copy data back to PM

	mov	[ebp.Client_Alt_DS], ax 	; Restore original V86 segment

	movzx	ecx, [ebp.Client_SI]		; ECX = New SI (moved by DOS)
	sub	cx, di				; ECX = # bytes incremented

	add	esi, ecx			; Increment PM ESI by same val
	mov	[ebp.Client_ESI], esi		; And restore new value

	popad
	pop	fs
	ret

EndProc DOSMGR_Parse_Filename


;******************************************************************************
;
;   DOSMGR_Get_Set_Country
;
;   DESCRIPTION:
;	Handler for DOS call AH = 38h.	Get/Set country.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Get_Set_Country

	mov	edx, OFFSET32 No_Translation_API
	cmp	[ebp.Client_DX], 0FFFFh
	je	SHORT DOSMGR_GSC_Translate
	mov	edx, OFFSET32 Get_Country_API
DOSMGR_GSC_Translate:
	VxDjmp	V86MMGR_Xlat_API


EndProc DOSMGR_Get_Set_Country


;******************************************************************************
;
;   DOSMGR_Func_5Dh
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

BeginProc DOSMGR_Func_5Dh

	mov	edx, OFFSET32 NOT_WORKING_API
	cmp	[ebp.Client_AL], Max_5Dh_Func
	ja	SHORT F5D_Xlat_Now
	movzx	edx, [ebp.Client_AL]
	mov	edx, Func_5Dh_Xlat_Table[edx*4]
F5D_Xlat_Now:
	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Func_5Dh

;******************************************************************************
;
;   DOSMGR_Func_5Eh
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

BeginProc DOSMGR_Func_5Eh

	mov	edx, OFFSET32 NOT_WORKING_API
	cmp	[ebp.Client_AL], Max_5Eh_Func
	ja	SHORT F5E_Xlat_Now
	movzx	edx, [ebp.Client_AL]
	mov	edx, Func_5Eh_Xlat_Table[edx*4]
F5E_Xlat_Now:
	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Func_5Eh


;******************************************************************************
;
;   DOSMGR_Func_5Fh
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

BeginProc DOSMGR_Func_5Fh

	push	eax
	mov	eax, [ebp.Client_EAX]
	cmp	al, 4
	je	SHORT F5F_Func_4
	mov	edx, OFFSET32 Net_Func_2_3_And_5
	cmp	al, 2
	je	SHORT F5F_Map_Subfunc
	cmp	al, 3
	je	SHORT F5F_Map_Subfunc
	cmp	al, 5
	je	SHORT F5F_Map_Subfunc
IFDEF DEBUG
	cmp	al, 30h
	jne	SHORT DOSMGR_5F_Unknown
	mov	edx, OFFSET32 No_Translation_API
	jmp	SHORT F5F_Map_Subfunc
DOSMGR_5F_Unknown:
ENDIF
	mov	edx, OFFSET32 NOT_WORKING_API
	jmp	SHORT F5F_Map_Subfunc

F5F_Func_4:
	mov	edx, OFFSET32 Map_ASCIIZ_DS_SI_API
F5F_Map_Subfunc:
	pop	eax
	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_Func_5Fh



;******************************************************************************
;
;   DOSMGR_Allo_Mem_Block
;
;   DESCRIPTION:
;	A "Mem_Block_Struc" is tacked on to the start of each block 
;	allocated. This is used to keep the memory handle of the block
;	itself (so that we can PageFree), and to maintain a list of
;	allocated blocks for the app. Then, when the app terminates
;	without releasing all its allocated memory, we can go through
;	the list and clean up.
;
;	COMPTAIBILITY NOTE:  Under Windows 3.0 this call zeroes the high
;	    word of the EBX register.  For compatibility reasons it must
;	    continue to zero the high word of EBX.  Therfore, 16-bit DPMI
;	    apps will always have the high word of EBX cleared even though
;	    the spec says that the high word is preserved
;	    
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Allo_Mem_Block

	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT DOSMGR_Allo_32bit_Size
; 16-bit app, so only look at BX. Then zero-extend into EBX for later.
	movzx	edi, [ebp.Client_BX]		; requested size, in paras
	mov	[ebp.Client_EBX],edi		; store "extended" size
	cmp	di, NOT 0			; -1 is actully an "info" call
	je	DOSMGR_Allo_Error
	jmp	SHORT DOSMGR_Allo_Allocate

DOSMGR_Allo_32bit_Size:
	mov	edi, [ebp.Client_EBX]		; get 32-bit size
	cmp	edi, NOT 0			; -1 is actully an "info" call
	je	DOSMGR_Allo_Error

DOSMGR_Allo_Allocate:
	shl	edi, 4				; size in bytes
	add	edi, SIZE Mem_Block_Struc	; reserve space for structure
	shr	edi, 12				; size in 4K pages
	inc	edi				; round up

	VMMcall _PageAllocate, <edi, PG_VM, ebx,0,0,0,0, 0 >

	test	edx, eax
	jz	DOSMGR_Allo_Error		; allocation failed

; Save memory handle in structure, add block to the list of allocated blocks
; for this app. (easiest is to add to head of list)
	mov	[edx.mem_block_handle], eax

	VMMcall Get_Cur_PM_App_CB
	add	edi, [DM_PM_App_CB_Offset]
	mov	ecx, [edi.DM_Mem_Block_List]
	mov	[edx.next_mem_blck_addr], ecx
	mov	[edi.DM_Mem_Block_List], edx

; Modify address of block to point past structure, so that the user can not
; access it.
	add	edx, SIZE Mem_Block_Struc
	mov	esi, edx

; Compute last addressable byte of block
	mov	edi, [ebp.Client_EBX]		; correct even for 16-bit apps
	shl	edi, 4				; size in bytes
	dec	edi

	mov	ecx, edi			; Parameter to Build_Desc call
	call	DOSMGR_Build_Descriptor

	mov	ecx, 1
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT DOSMGR_Allo_Alloc_Sels		; only allocate 1 sel.

; This is a 16-bit app, so we may need to allocate several LDT selectors
; So, determine number of 64K blocks requested (rounding up)
	mov	ecx, edi
	shr	ecx, 16
	inc	ecx

DOSMGR_Allo_Alloc_Sels:
	push	ecx
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, ecx, 0>
	pop	ecx
	test	eax, eax
	jz	SHORT DOSMGR_Allo_Free_And_Error
	mov	[ebp.Client_AX], ax
;
; Save the selector in the memory block structure (used if we must free
; this block, see DOSMGR_End_PM_App)
;
	push	esi			; save lin. addr. of mem block
	sub	esi, SIZE Mem_Block_Struc	; get lin. addr. of structure
	mov	[esi.mem_block_selector], ax	; save selector
	pop	esi			; restore
	
;
;   Set the base of any additional selectors we allocated
;
	and	edi, 0FFFFh			; limit is less than 64K

DOSMGR_Allo_Set_Base_Loop:
	dec	ecx				; no. of additional selectors
	jz	SHORT DOSMGR_Allo_Done 		; =0, then all selectors set
     	add  	eax, 8				; next selector
     	add	esi, 10000h			; next base: add 64K
     	push	ecx

	cmp	ecx, 1				; check if last selector
	mov	ecx, edi			; edi is new limit if...
	je	SHORT DOSMGR_Allo_Change_Desc	; ...this is the last sel.
	mov	ecx, 0FFFFh			; ...else limit is 64K - 1
DOSMGR_Allo_Change_Desc:
	push	eax				; save selector
	call	DOSMGR_Build_Descriptor
	mov	ecx, [esp]			; selector to ecx
     	VMMcall _SetDescriptor, <ecx, ebx, edx, eax, 0 >
	pop	eax				; restore selector
	pop	ecx				; restore no. of selectors left
	jmp	SHORT DOSMGR_Allo_Set_Base_Loop

DOSMGR_Allo_Done:
	clrflag [ebp.Client_Flags], CF_Mask	; It worked
	ret


DOSMGR_Allo_Free_And_Error:
	sub	esi, 4				; address of memory handle
	VMMcall	_PageFree, <[esi], 0 >		; free block

DOSMGR_Allo_Error:
; Return the number of free paragraphs available. Return no more than FFFEh
; paras, since FFFFh is a "information request" call. (So if we return this
; value as available, the app tries to allocate it, we consider it an info
; request and do not allocate, etc.)

	VMMcall _PageGetAllocInfo, <0>		; eax = # of available pages
	test	eax, eax
	jz	short DOSMGR_Allo_ErrReturn
	shl	eax, 8				; available mem. in paras
	sub	eax, (SIZE Mem_Block_Struc+10h)/10h ; must reserve these bytes
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT DOSMGR_Allo_ErrReturn	; if 32-bit, return full size

	cmp	eax, 0FFFFh			; make size fit in 16 bits
	jb	SHORT DOSMGR_Allo_ErrReturn
	mov	eax, 0FFFEh			; can't return -1

DOSMGR_Allo_ErrReturn:	
	mov	[ebp.Client_EBX], eax		; # of avail. paragraphs
	mov	[ebp.Client_AX], 08		; Error Code 
	setflag [ebp.Client_Flags], CF_Mask	; Return error
	ret

EndProc DOSMGR_Allo_Mem_Block



;******************************************************************************
;
;   DOSMGR_Free_Mem_Block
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

BeginProc DOSMGR_Free_Mem_Block

	xor	edi, edi
	xchg	di, [ebp.Client_ES]

	testreg edi, 0100b			; Q: is it GDT selector ?
	jz	DEBFAR DOSMGR_Free_Error	;    Y: can not free !!!
;
; this is an entry point for "internal use"; called by DOSMGR_End_PM_App,
; if the app has not cleaned up after itself.
; 
; ENTRY : edi is selector
;

DOSMGR_Free_Mem_Block_Internal:

IFDEF DEBUG
; In Debug, check that no segment register contains this selector (if one
; does, there will be a GP fault when the VM is restored)
	cmp	di, [ebp.Client_CS]
	je	SHORT DOSMGR_Free_Warning
	cmp	di, [ebp.Client_SS]
	jne	SHORT DOSMGR_Free_No_Warns

DOSMGR_Free_Warning:
	Trace_Out "DOSMGR_Free_Mem: you are freeing selector #edi"
	Debug_Out "But another segment reg. contains this selector!!!"
	jmp	SHORT DOSMGR_Free_Error

DOSMGR_Free_No_Warns:
ENDIF

;
;   Zero any segment registers that contain the selector we are about to free.
;
	lea	esi, [ebp.Client_DS]
	mov	ecx, 3
DOSMGR_Zero_Seg_Loop:
	cmp	WORD PTR [esi], di
	jne	SHORT DOSMGR_Zero_Next
	mov	WORD PTR [esi], 0
DOSMGR_Zero_Next:
	add	esi, 4
	loopd	DOSMGR_Zero_Seg_Loop

	call	DOSMGR_Unlink_Mem_Block
	jc	SHORT DOSMGR_Free_Error

	VMMcall	_PageFree, <[edx.mem_block_handle], 0 >
	jz	SHORT DOSMGR_Free_Error

	mov	esi, 1
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT DOSMGR_Free_Sel_Loop	; if 32-bit, free only 1 sel
						; else, compute number of									    	
	lsl	esi, edi			; selectors to free
	shr	esi, 16
	inc	esi

DOSMGR_Free_Sel_Loop:
	VMMcall _Free_LDT_Selector, <ebx, edi, 0>
	add	edi, 8
	dec	esi
	jnz	SHORT DOSMGR_Free_Sel_Loop

	clrflag [ebp.Client_Flags], CF_Mask		; clear carry
	ret

DM_Free_Not_Found:
	Debug_Out "DOSMGR_Free_Mem: selector #edi not allocated through int21h. Can't free!"

DOSMGR_Free_Error:
	mov	[ebp.Client_AX], 9
	setflag [ebp.Client_Flags], CF_Mask		; set carry
	ret

EndProc DOSMGR_Free_Mem_Block



;******************************************************************************
;
;   DOSMGR_Resize_Mem_Block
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

BeginProc DOSMGR_Resize_Mem_Block


	movzx	edi, [ebp.Client_ES]

	call	DOSMGR_Unlink_Mem_Block
	jc	DOSMGR_Resize_Err

	mov	esi, eax  		       ; save linear address

	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT DOSMGR_Do_Resize	; if 32-bit, go straight to resize
					; else, we may have to free some sels.

	lsl	ecx, edi		; get current block size (in bytes)
	shr	ecx, 16			; look at high-word (# of 64K blocks)
	movzx	edx, [ebp.Client_BX]	; this is requested size (in para.)
	mov	[ebp.Client_EBX], edx	; store "extended" size for later
	shr	edx, 12			; # of 64K blocks requested
	push	ecx			; save current # of selectors
	sub	ecx, edx		; # of 64K blocks to remove or...
	pop	edx			; (restore current # of selectors)
	jb	DOSMGR_Grow_Extra_Sel	; ...add (ie: grew past a 64K limit)

	je	SHORT DOSMGR_Do_Resize	; no selectors to remove

; Release the extra selector(s) (memory block was shrunk past a/several
; 64k limit(s) )

	lea	edx, [edi + edx*8]	; get last LDT selector to block
DOSMGR_Resize_Free_Sel:
	push	edx			; Free_LDT_Selector modifies EDX
	VMMcall	_Free_LDT_Selector, <ebx, edx, 0 >
	pop	edx
	jz	DOSMGR_Resize_Err
	sub	edx, 8			; previous selector
	dec	ecx			; number of selctrs to free
	jnz	SHORT DOSMGR_Resize_Free_Sel	; more sels to free

DOSMGR_Do_Resize:
; Memory block is prefixed by an internally-used structure
	sub	esi, SIZE Mem_Block_Struc	; address of structure

	mov	ecx, [ebp.Client_EBX]	; new size in paragraphs	
	shl	ecx, 4	  		; size in bytes
	push	ecx			; save size in bytes
	add	ecx, SIZE Mem_Block_Struc	; reserve space for structure
	shr	ecx, 12	  		; size in 4K pages
	inc	ecx	  		; round up

	VMMcall _PageReAllocate, < [esi], ecx, 0 >
	test	edx, eax
	pop	ecx			; back to size in bytes
	jz	DOSMGR_Resize_Err
	dec	ecx			; limit = size - 1

; Save memory handle in structure, add block to the list of allocated blocks
; for this app. (easiest is to add to head of list)
	mov	[edx.mem_block_handle], eax

	push	edi
	push	ecx
	VMMcall Get_Cur_PM_App_CB
	add	edi, [DM_PM_App_CB_Offset]
	mov	ecx, [edi.DM_Mem_Block_List]
	mov	[edx.next_mem_blck_addr], ecx
	mov	[edi.DM_Mem_Block_List], edx
	pop	ecx
	pop	edi

; Modify address of block to point past structure, so that the user can not
; access it.
	add	edx, SIZE Mem_Block_Struc
	mov	esi, edx

; Set new base and limit on descriptor (if several descriptors: new limit on
; first and last ones, new base on all)

	push	ecx			; gets trashed by c-proc call
	call	DOSMGR_Build_Descriptor
	VMMcall _SetDescriptor, <edi, ebx, edx, eax, 0 >
	pop	ecx

	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT DOSMGR_Resize_Done	; if 32-bit, we are done!

	shr	ecx, 16			; # of 64K blocks - 1
	jz	SHORT DOSMGR_Resize_Done ; if only 1 block, we are done!


DOSMGR_Resize_Set_Base_Loop:
     	add  	edi, 8				; next selector
     	add	esi, 10000h			; next base: add 64K
     	push	ecx				; # of selectors to resize

	cmp	ecx, 1				; check if last selector
	je	SHORT DOSMGR_Resize_Set_Limit	; yes, so set new limit
	mov	ecx, 0FFFFh			; ...else limit is 64K - 1
	jmp	SHORT DOSMGR_Resize_Change_Desc

DOSMGR_Resize_Set_Limit:
	mov	ecx, [ebp.Client_EBX]	
	shl	ecx, 4				; size in bytes
	dec	ecx				; limit = size - 1
	and	ecx, 0FFFFh			; limit < 64K

DOSMGR_Resize_Change_Desc:
	call	DOSMGR_Build_Descriptor
     	VMMcall _SetDescriptor, <edi, ebx, edx, eax, 0 >
	pop	ecx				; restore no. of selectors left
	dec	ecx				; any more selectors?
	jnz	SHORT DOSMGR_Resize_Set_Base_Loop ; ... YES

DOSMGR_Resize_Done:
	clrflag [ebp.Client_Flags], CF_Mask	; clear carry
	ret


DOSMGR_Grow_Extra_Sel:
IFDEF DEBUG
	Debug_Out "DOSMGR_Resize: Can not grow past 64K block limit"
ENDIF


DOSMGR_Resize_Err:
; Return the number of free paragraphs available. Return no more than FFFEh
; paras, since FFFFh is a "information request" call. (So if we return this
; value as available, the app tries to allocate it, we consider it an info
; request and do not allocate, etc.)

	VMMcall	_GetFreePageCount, <0>		; eax = # of available pages
	shl	eax, 8				; available mem. in paras
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT DOSMGR_Resize_ErrReturn	; 32-bit: return full size

	cmp	eax, 0FFFFh			; make size fit in 16 bits
	jb	SHORT DOSMGR_Resize_ErrConstrain
	mov	eax, 0FFFEh

DOSMGR_Resize_ErrConstrain:
; We can not allow a 16-bit application to grow past a 64K boundary
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; check for 32bit app
	jnz	SHORT DOSMGR_Resize_ErrReturn	; if 32-bit, no constraint

	lsl	ecx, edi		; get current block size (in bytes)
	mov	cx, 0FFFFh		; ecx = max size in bytes within
					;       the current # of 64K blocks
	shr	ecx, 4			; size in paragraphs
	cmp	ecx, eax		; Is this larger than available mem?
	ja	SHORT DOSMGR_Resize_ErrReturn ;	Y: Then OK.
	mov	eax, ecx		;	N: Return largest size that
					;          does not go past 64K limit	

DOSMGR_Resize_ErrReturn:	
	mov	[ebp.Client_EBX], eax		; # of avail. paragraphs
	mov	[ebp.Client_AX], 08		; Error Code 
	setflag [ebp.Client_Flags], CF_Mask	; Return error
	ret


EndProc DOSMGR_Resize_Mem_Block


;******************************************************************************
;
;   DOSMGR_Unlink_Mem_Block
;
;   DESCRIPTION:
;	This routine will remove a memory block (specified by its linear
;	address) from the linked list of block allocated through int 21h.
;	If the block is not found in the list (ie: was not allocated 
;	through the int 21h mapper), we return with carry.
;
;   ENTRY:
;	ebx = VM handle
;	edi = selector to mem block (note: selector actually points past
;	      the mem block struc., which is invisible to the user)
;
;   EXIT:
;	eax = lin. addr. equivalent to selector
;	edx = lin. addr. of mem block (with mem block struc.)
;
;	if carry set:
;		can not remove block (not in list)
;	else
;		block removed from linked list
;
;   USES:
;	ECX
;
;==============================================================================

BeginProc DOSMGR_Unlink_Mem_Block

	VMMcall _SelectorMapFlat, <ebx, edi, 0>
	push	eax				; save lin. addr.

; The memory block is prefixed by a mem_block_struc which we need to access

	sub	eax, SIZE Mem_Block_Struc	; address of structure
	mov	edx, eax

;
; We want to delete this block from the linked list of allocated mem blocks.
; We will step through the list, comparing linear addrs. If we do not find 
; the block, then the selector is not ours to free.

	push	edi
	VMMcall Get_Cur_PM_App_CB
	mov	eax, edi
	pop	edi
	add	eax, [DM_PM_App_CB_Offset]
	cmp	[eax.DM_Mem_Block_List], 0	; Q: are there any blocks ?
	jz	SHORT DM_Unlink_Not_Found	;    N: can't free then!!!
	cmp	[eax.DM_Mem_Block_List], edx	;    Y: Q: is ours the first?
	jz	SHORT DM_Unlink_First_Block	;       Y: go remove it
	mov	eax, [eax.DM_Mem_Block_List]	;       N: look at next node

DM_Unlink_List_Search:
	cmp	[eax.Next_Mem_Blck_Addr], edx	; Q: point to our block ?
	je	SHORT DM_Unlink_Found_Block	;    Y: go remove it
	mov	eax, [eax.Next_Mem_Blck_Addr]	;    N: step through list
	test	eax, eax			; Q: any blocks left ?
	jnz	SHORT DM_Unlink_List_Search	;    Y: continue
	jmp	SHORT DM_Unlink_Not_Found 	;    N: block not found

DM_Unlink_First_Block:
; Our block is the first in the list.
; eax points to the PM_App_CB area of this app.
	mov	ecx, [edx.Next_Mem_Blck_Addr]
	mov	[eax.DM_Mem_Block_List], ecx
	clc					; show success
	jmp	SHORT DM_Unlink_Exit

DM_Unlink_Found_Block:
; eax points to	block which precedes our block in the list.
; Make this point to the block which follows ours, and ours is 
; effectively deleted.
	mov	ecx, [edx.Next_Mem_Blck_Addr]
	mov	[eax.Next_Mem_Blck_Addr], ecx
	clc					; show success

DM_Unlink_Exit:
	pop	eax
	ret

DM_Unlink_Not_Found:
	stc    					; show error
	jmp	SHORT DM_Unlink_Exit

EndProc DOSMGR_Unlink_Mem_Block


;******************************************************************************
;
;   DOSMGR_Build_Descriptor
;
;   DESCRIPTION:
;	This procedure will create the approprite type of data selector
;	based on the size of the limit.  If the limit is > 1Mb then the
;	selector will be page granular, otherwise it will be byte granular.
;
;   ENTRY:
;	ESI = Base
;	ECX = Limit (limit of 0=1 byte limit)
;
;   EXIT:
;	EDX:EAX = Descriptor DWORDS (0:0 if fails)
;
;   USES:
;	EAX, ECX, EDX, Flags
;
;==============================================================================

BeginProc DOSMGR_Build_Descriptor

	cmp	ecx, 0FFFFFh
	ja	SHORT DM_BD_Big_Sel
	VMMcall _BuildDescriptorDWORDs, <esi, ecx, RW_Data_Type, D_GRAN_BYTE, 0>
	ret

DM_BD_Big_Sel:
	add	ecx, 0FFFh
	shr	ecx, 12
	VMMcall _BuildDescriptorDWORDs, <esi, ecx, RW_Data_Type, D_GRAN_PAGE, 0>
	ret

EndProc DOSMGR_Build_Descriptor



;******************************************************************************
;
;   DOSMGR_Set_PSP
;
;   DESCRIPTION:
;	Test the selector, and if valid, pass it to Set PSP DOS function.
;	A copy of the selector is kept within the vm's CB. This is used
;	by the Get PSP function call.
;	A null selector is valid for this routine: it will not be passed
;	to DOS, however it _is_ saved in the CB.
;	An application loader should get the current PSP and save it in
;	its own data space, set the PSP to the desired value. Then, when
;	the loader is about to exit, it should restore the old PSP.
;	Since a PSP of 0 can be set, this will never fail.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Set_PSP

	pushad

	mov	eax, [ebp.Client_EBX]		; This is the sel

	xor	edx, edx
	call	DOSMGR_Get_Sel_Base		; Q: Is it < 1Mb?
	jnc	SHORT SP_Error			;    N: Error
						;    Y: Convert to V86 seg

	shr	eax, 4
	xchg	eax, [ebp.Client_EBX]
	call	DOSMGR_Reflect_Int_21h
	mov	[ebp.Client_EBX], eax

	add	ebx, [DM_CB_Offset]
	mov	[ebx.DM_CB_PSP_Selector], ax
	mov	[ebx.DM_CB_Last_File_Handle], 0

	popad
	ret

SP_Error:
	Debug_Out "ERROR IN SET PSP!"
	setflag [ebp.Client_Flags], CF_Mask	; Return error
	popad
	ret

EndProc DOSMGR_Set_PSP


;******************************************************************************
;
;   DOSMGR_Get_PSP
;
;   DESCRIPTION:
;	The initial value for the protected mode PSP must be set by the
;	device that loads a protected mode app.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Get_PSP

	pushad

	mov	esi, [DM_CB_Offset]
	movzx	eax, [ebx.esi.DM_CB_PSP_Selector]
	mov	edi, eax			; Remember this for later
	xor	edx, edx
	test	eax, eax			; Q: Is selector null?
	jz	SHORT DM_GP_Must_Update 	;    Y: 0 will force an update
	call	DOSMGR_Get_Sel_Base

DM_GP_Must_Update:
	mov	ecx, eax
	shr	ecx, 4				; ECX = Real mode seg of PSP

	VMMcall Begin_Nest_V86_Exec
	mov	eax, 21h
	VMMcall Exec_Int
	VMMcall End_Nest_Exec

	cmp	cx, [ebp.Client_BX]		; Q: Has PSP moved?
	jne	SHORT DOSMGR_Get_PSP_Update	;    Y: Strange!  Reset stuff

	mov	[ebp.Client_BX], di		; Return selector

DOSMGR_GPSP_Success:
	clrflag [ebp.Client_Flags], CF_Mask	; And carry clear

	popad
	ret


;
;   The real mode PSP dosen't match our PMode one -- Fix it
;
DOSMGR_Get_PSP_Update:
	Trace_Out "WARNING:  PM PSP and DOS PSP did not match at Get PSP from PM App"

	movzx	eax, [ebp.Client_BX]		; EAX = PSP segment
	shl	eax, 4				; * 16h for linear address
	mov	ecx, 0FFh			; Limit of 100h bytes
	VMMcall Map_Lin_To_VM_Addr		; CX = New selector
	mov	[ebx+esi.DM_CB_PSP_Selector], cx
	mov	[ebp.Client_BX], cx
	jmp	DOSMGR_GPSP_Success

EndProc DOSMGR_Get_PSP


;******************************************************************************
;
;   DOSMGR_Create_PSP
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

BeginProc DOSMGR_Create_PSP

	pushad

	mov	eax, [ebp.Client_EDX]		; This is the sel
	xor	edx, edx
	call	DOSMGR_Get_Sel_Base		; Q: Is it < 1Mb?
	jnc	SHORT CP_Error			;    N: Error
						;    Y: Convert to V86 seg
	shr	eax, 4
	xchg	eax, [ebp.Client_EDX]
	call	DOSMGR_Reflect_Int_21h
	mov	[ebp.Client_EDX], eax
	popad
	ret

CP_Error:
	Debug_Out "ERROR IN CREATE PSP!"
	popad
	ret

EndProc DOSMGR_Create_PSP

;******************************************************************************
;
;   DOSMGR_Calc_BPB_Size
;
;   DESCRIPTION:
;	This function is used for DOS call 53h -- Translate BIOS Parameter
;	Block.	Under DOS versions 3.x and lower the BPB size in 19 (dec)
;	bytes.	Under DOS 4 it is 6 bytes larger.
;
;   ENTRY:
;	None
;
;   EXIT:
;	ECX = Size of BPB to copy in bytes
;
;   USES:
;	ECX, Flags
;
;==============================================================================

BeginProc DOSMGR_Calc_BPB_Size

	mov	ecx, 19
	cmp	[DOS_Major_Ver], 4
	jb	SHORT DOSMGR_CBS_Exit
	add	ecx, 6
DOSMGR_CBS_Exit:
	ret

EndProc DOSMGR_Calc_BPB_Size


;******************************************************************************
;
;   DOSMGR_Calc_Tmp_Filename_Size
;
;   DESCRIPTION:
;	This function is used for DOS call 5Ah -- Create Temp File
;	Client's DS:DX points to an ASCIIZ path ending with a backslash.
;	There must be 13 bytes after the string to hold the filename.
;
;   ENTRY:
;	None
;
;   EXIT:
;	ECX = Size of string to copy (including the 13 extra bytes)
;
;   USES:
;	ECX, Flags
;
;==============================================================================

BeginProc DOSMGR_Calc_Tmp_Filename_Size

	push	eax
	push	esi
	push	fs

	mov	ecx, 1
	mov	eax, (Client_DS * 100h) + Client_DX
	VxDcall V86MMGR_Load_Client_Ptr	   	; ptr in fs:esi

DOSMGR_CTmpfn_Loop:
	Begin_Touch_1st_Meg
	cmp	BYTE PTR fs:[esi], 0 		; Q: end of string ?
	End_Touch_1st_Meg
	je	SHORT DOSMGR_CTmpfn_Exit	;    Y: finished counting
	inc	ecx				;    N: increment count
	inc	esi
	jmp	SHORT DOSMGR_CTmpfn_Loop	

DOSMGR_CTmpfn_Exit:
	add	ecx, 13				; 13 bytes for filename
	pop	fs
	pop	esi
	pop	eax
	ret

EndProc DOSMGR_Calc_Tmp_Filename_Size

;******************************************************************************
;
;   DOSMGR_Move_File_Pointer
;
;   DESCRIPTION:
;	This DOS call is always passed through with no translation, but
;	absolute positions are remembered for one file handle so that
;	the file read code can break up large reads on sector boundaries.
;
;	Note that even though this is not 100% foolproof, the worst case
;	is that a large read would not be sector aligned (which is what
;	would have happened anyway if we weren't doing this).  It WILL work
;	as intended in almost all circumstances.  Note that the Set_PSP call
;	will reset the file handle to 0 to prevent inappropriate seek positions.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	No exit return values
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc DOSMGR_Move_File_Pointer

	add	ebx, [DM_CB_Offset]
	cmp	[ebp.Client_AL], 0
	je	SHORT DOSMGR_MFP_Remember_This
	mov	[ebx.DM_CB_Last_File_Handle], 0
	CallRet DOSMGR_Reflect_Int_21h

DOSMGR_MFP_Remember_This:
	mov	eax, [ebp.Client_EBX]
	mov	[ebx.DM_CB_Last_File_Handle], ax
	mov	eax, [ebp.Client_ECX]
	shl	eax, 16
	mov	ax, [ebp.Client_DX]
	mov	[ebx.DM_CB_Last_Seek], eax
	CallRet DOSMGR_Reflect_Int_21h

EndProc DOSMGR_Move_File_Pointer


;******************************************************************************
;
;   DOSMGR_Load_Exec
;
;   DESCRIPTION:
;	Called for int 21h, function 4Bh - exec
;	Checks for a valid sub-function. Only load and exec is supported
;	(ie: Overlay does NOT WORK - it returns invalid sub-function).
;
;   ENTRY:
;	ebp -> client structure
;
;   EXIT:
;	client carry flag set if error
;	else: control is passed to DOSMGR_Exec
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Load_Exec

	cmp	[ebp.Client_AL], 0		; Q: Is this an EXEC?
	jne	SHORT DOSMGR_LE_Failed		;    N: Overlay not supported

	CallRet SHORT DOSMGR_Exec

DOSMGR_LE_Failed:
	setflag [ebp.Client_Flags], CF_Mask
	mov	[ebp.Client_AL], 1		; Invalid function
	ret

EndProc DOSMGR_Load_Exec


;******************************************************************************
;
;   DOSMGR_Exec
;
;   DESCRIPTION:
;	Client DS:DX points to an ASCIIZ pathname for the program to execute.
;
;	Client ES:BX (or Client ES:EBX for 32-bit apps) points to the 
;	param block.
;	Note: if the exec is called from a 32-bit app, the param block
;	is structured differently:
;		FWORD - 48-bit pointer to command tail
;		DWORD - 32-bit pointer to FCB (ignored)
;		DWORD - 32-bit pointer to FCB (ignored)
;
;	Note that in all cases, the child inherits the parent enviro, and
;	the FCB pointers are ignored. (ie: the only valid field in the
;	param block is the command tail pointer. All other fields are
;	zeroed out or ignored).
;
;	The entire param block, and the ASCIIZ path is copied into a V86
;	memory block (globally allocated during init).
;	This V86 area is instanced, so we need not worry about interference
;	from EXECs in other VMs.
;	The param block is only necessary at the start of the EXEC, hence
;	overwriting it during a nested EXEC call is not a problem.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

Param_Block_16bit STRUC
	Enviro_Seg		dw	?
	Command_Tail_Dword	dd	?
	FCB_5CH_Ptr1		dd	?
	FCB_6CH_Ptr1		dd	?
Param_Block_16bit ENDS

Param_Block_32bit STRUC
	Command_Tail_Fword	df	?
	FCB_5CH_Ptr2		dd	?
	FCB_6CH_Ptr2		dd	?
Param_Block_32bit ENDS

BeginProc DOSMGR_Exec

	pushad

	Push_Client_State

	push	0			; param to VxDcall: null initdrv ptr
;
; Get linear address of program pathname
;
	Client_Ptr_Flat esi, DS, DX

	push	esi			; param to VxDcall: ptr to pgm name
;
; Get pointer to client param block (so we can extract pointer to command
; tail - all other fields are ignored)
;
	mov	ax, (Client_ES * 100h) + Client_BX
	push	fs
	VxDcall V86MMGR_Load_Client_Ptr 		; pointer in fs:esi
;
; Get pointer to command tail
;
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; Q: 32-bit app?
	jnz	SHORT DOSMGR_Exec_32_Bit		;    Y:	use fs:esi
							;    N: use fs:si
	Begin_Touch_1st_Meg
	mov	eax, fs:[esi.Command_Tail_Dword]
	End_Touch_1st_Meg
	movzx	esi, ax					; esi = offset
	shr	eax, 16
	mov	fs, ax					; fs = segment
	jmp	SHORT DOSMGR_Exec_Have_Cmd_Tail

DOSMGR_Exec_32_Bit:
	Begin_Touch_1st_Meg
	lfs	esi, fs:[esi.Command_Tail_Fword]
	End_Touch_1st_Meg

DOSMGR_Exec_Have_Cmd_Tail:
;
; command tail pointer is in fs:esi - make this into a linear address
;
	VMMcall _SelectorMapFlat, <ebx, fs, 0 >	; base addr. now in eax
	pop	fs
	add	eax, esi		; base + offset = linear address

	push	eax			; param to VxDcall : ptr to cmd. tail
	push	ebx			; param to VxDcall : VM handle	
;
; Set up param block structure in low memory
;
	VxDcall _DOSMGR_Set_Exec_VM_Data

	add	esp, 4*4		; remove params from stack
;
; get pointer to Exec structure
;
	mov	edx, [DM_Exec_Mem_Ptr]
;
; Store program name pointer in Client regs (DS:DX)
;
	lea	eax, [edx.DME_Program_Str]
	shl	eax, 12
	shr	ax, 12
	mov	[ebp.Client_DX], ax
	shr	eax, 16
	mov	[ebp.Client_Alt_DS], ax
;
; Store pointer to param block in Client regs (ES:BX)
;
	lea	eax, [edx.DME_Exec_Param]
	shl	eax, 12
	shr	ax, 12
	mov	[ebp.Client_BX], ax		; offset of param block
	shr	eax, 16
	mov	[ebp.Client_Alt_ES], ax 	; segment of param block

;
; Restore the environment pointer to a real mode selector
;
	call	DOSMGR_Restore_Env_Sel		; Returns with AX = Cur SELECTOR

;
; Reflect int to DOS
;
	call	DOSMGR_Reflect_Int_21h

;
; Point EBX to DOSMGR local CB data
;
	Assert_Cur_VM_Handle ebx
	add	ebx, [DM_CB_Offset]

;
; Restore the environment pointer to a protecte mode selector
;
	push	fs
	mov	fs, [ebx.DM_CB_PSP_Selector]
	Begin_Touch_1st_Meg
	mov	fs:[PDB_environ], ax		; Restore sel in AX to PSP
	End_Touch_1st_Meg
	pop	fs

;
; Reset Prev DTA pointer so that we will reset it properly
;
	xor	eax, eax
	mov	[ebx.DM_Last_DTA_Buffer], eax

;
; Restore Client Regs and return
;
	mov	eax, [ebp.Client_EAX]
	mov	ecx, [ebp.Client_EFlags]
	Pop_Client_State
	mov	[ebp.Client_AX], ax
	clrflag [ebp.Client_Flags], CF_Mask
	and	ecx, CF_Mask
	jz	SHORT DM_Exec_Done
	or	[ebp.Client_EFlags], ecx

DM_Exec_Done:
	popad
 	ret

EndProc DOSMGR_Exec	



;******************************************************************************
;
;   DOSMGR_Sort_Of_Terminate (DOS CALL 0!)
;
;   DESCRIPTION:
;	This procedure handles the DOS terminate with return code call in
;	a very, special, slimy way for Windows.  It calls terminate for the
;	current PSP and then RETURNS TO THE CALLER!!!  The caller must then
;	do appropriate SET PSP calls to clean everything up.
;
;	Windows/386 devices that load protected mode applications must either
;	hook Int 21h and watch for the 4Ch call so the device can clean up
;	the protected mode portion of the application or must provide an
;	alternate API for terminating the protected mode program.
;
;	We make a nasty assumption that the PDB_Parent_PID field contains
;	a SELECTOR
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Sort_Of_Terminate

	pushad
	Push_Client_State

	VMMcall Begin_Nest_V86_Exec

	mov	edi, [DM_CB_Offset]

	xor	eax, eax
	mov	ax, [ebx+edi.DM_CB_PSP_Selector]
IFDEF DEBUG
	test	eax, eax
	jnz	SHORT DOSMGR_SOT_Seg_OK
	Debug_Out "STRANGE!  Current PSP = 0 at DOS terminate call"
DOSMGR_SOT_Seg_OK:
ENDIF
	push	fs
	push	gs
	mov	fs, ax
	mov	ax, [ebp.Client_CS]
	shl	eax, 16
	mov	ax, [ebp.Client_IP]

	Begin_Touch_1st_Meg
	mov	fs:[PDB_Exit], eax
	mov	gs, fs:[PDB_Parent_PID]
	mov	[ebx+edi.DM_CB_PSP_Selector], gs
;
;   Set the Int 23h and Int 24h vectors in the terminating PSP to
;   point to our break points so that the INT 23 and 24 vectors will
;   not actually be changed by DOS when it "terminates" the program.
;
	mov	eax, [Int_23_Call_Back]
	mov	fs:[PDB_Ctrl_C],eax
	mov	eax, [Int_24_Call_Back]
	mov	fs:[PDB_Fatal_abort],eax
	mov	ax, [ebp.Client_SS]
	shl	eax, 16
	mov	ax, [ebp.Client_SP]
	sub	ax, SIZE user_environ	; "PUSH" DOS system call stack frame
	mov	gs:[PDB_User_stack], eax
	End_Touch_1st_Meg

	mov	ax, gs
	xor	edx, edx
	call	DOSMGR_Get_Sel_Base
IFDEF DEBUG
	jc	SHORT DOSMGR_SOT_Parent_OK
	Debug_Out "ERROR ON DOS TERMINATE:  Parent PID field of child PSP is not a valid selector"
DOSMGR_SOT_Parent_OK:
ENDIF
	shr	eax, 4
	Begin_Touch_1st_Meg
	mov	fs:[PDB_Parent_PID], ax
	End_Touch_1st_Meg

	pop	fs
	pop	gs

	mov	[ebp.Client_AH], 4Ch	; Convert it to a 4Ch call

	mov	eax, 21h
	VMMcall Exec_Int


;
;   Set the Int 23h and Int 24h vectors to point to our break points.
;   These will have been changed by DOS when it "terminates" the program.
;
	mov	eax, [Int_23_Call_Back]
	mov	DWORD PTR ds:[23h*4], eax
	mov	eax, [Int_24_Call_Back]
	mov	DWORD PTR ds:[24h*4], eax


	VMMcall End_Nest_Exec
	Pop_Client_State
	popad

	clrflag [ebp.Client_Flags], CF_Mask
	ret

EndProc DOSMGR_Sort_Of_Terminate



;******************************************************************************
;
;   DOSMGR_Begin_PM_App
;
;   DESCRIPTION:
;	This procedure is called whenever the Begin_PM_App control call is
;	made.  It sets the client's ES to point to the current V86 app's
;	PSP.
;
;   ENTRY:
;	EBX = Current VM handle
;	EDI -> New protected mode control block
;	EDX = Flags
;	      Bit 0 = 1 if 32-bit app
;
;   EXIT:
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc DOSMGR_Begin_PM_App

	add	edi, [DM_PM_App_CB_Offset]	; EDI -> Our state info

;
;   Determine type of selectors to allocate
;
	.ERRNZ	D_GRAN_BYTE
	xor	esi, esi
	testreg edx, BPA_32_Bit
	jz	SHORT DOSMGR_Get_Sels
	or	esi, D_DEF32


;
;   Call DOS to get the PSP and DTA addresses
;
DOSMGR_Get_Sels:
	Push_Client_State
	VMMcall Begin_Nest_V86_Exec

	mov	[ebp.Client_AH], 62h
	mov	eax, 21h
	VMMcall Exec_Int
	movzx	edx, [ebp.Client_BX]		; EDX = PSP segment

	mov	[edi.DM_PACB_Real_PSP_Seg], dx

	mov	eax, edx
	shl	eax, 4				; EAX = Linear addr of PSP
	mov	ecx, 0FFh
	call	DOSMGR_Alloc_Selector		; AX = PSP selector
	jc	DM_BPA_Error
	push	eax				; Push PSP selector

	mov	eax, edx
	shl	eax, 4				; EAX = Lin addr of PSP
	movzx	eax, [eax.PDB_environ]		; EAX = Environment segment
	shl	eax, 4				; EAX = Lin addr of environ
	mov	ecx, 0FFFFh
	call	DOSMGR_Alloc_Selector
	jc	DM_BPA_Free_PSP_Sel
	push	eax				; Push Environment ptr

	mov	[ebp.Client_AH], 2Fh
	mov	eax, 21h
	VMMcall Exec_Int

	cmp	dx, [ebp.Client_ES]		; Q: DTA Segment = PSP seg?
	jne	SHORT DM_BPA_Alloc_DTA_Sel	;    N: Allocate another seg
	cmp	[ebp.Client_BX], 80h		;    Y: Q: Offset right?
	jne	SHORT DM_BPA_Alloc_DTA_Sel	;	   N: New seg
	mov	eax, DWORD PTR ss:[esp+4]	; Use PSP sel for DTA
	jmp	SHORT DM_BPA_Have_Sels

DM_BPA_Alloc_DTA_Sel:
	movzx	eax, [ebp.Client_ES]
	shl	eax, 4
	mov	ecx, 0FFFFh
	call	DOSMGR_Alloc_Selector
	jc	DM_BPA_Free_Environ_Sel

;
;   We won't fail it now!  Set up stuff for entering PMode
;   At this point, AX = Selector of DTA.  Client_BX = Offset of DTA
;
DM_BPA_Have_Sels:
	mov	esi, [DM_CB_Offset]
	add	esi, ebx

	xchg	ax, [esi.DM_CB_DTA_Selector]
	movzx	ecx, [ebp.Client_BX]
	xchg	ecx, [esi.DM_CB_DTA_Offset]

	mov	WORD PTR [edi.DM_PACB_Prev_DTA+4], ax
	mov	DWORD PTR [edi.DM_PACB_Prev_DTA], ecx

	xor	eax, eax
	mov	[esi.DM_Last_DTA_Buffer], eax

	mov	eax, 23h
	VMMcall Get_PM_Int_Vector
	mov	WORD PTR [edi.DM_PACB_Prev_23h+4], cx
	mov	DWORD PTR [edi.DM_PACB_Prev_23h], edx

	mov	eax, 24h
	VMMcall Get_PM_Int_Vector
	mov	WORD PTR [edi.DM_PACB_Prev_24h+4], cx
	mov	DWORD PTR [edi.DM_PACB_Prev_24h], edx

	pop	eax				; EAX = Environ selector
	pop	edx				; EDX = PSP selector

	push	fs
	mov	fs, dx
	Begin_Touch_1st_Meg
	mov	fs:[PDB_environ], ax		; Set the environment selector
	End_Touch_1st_Meg
	pop	fs

	mov	eax, edx
	xchg	ax, [esi.DM_CB_PSP_Selector]	; Get old/set new PSP selector
	mov	[edi.DM_PACB_Prev_PSP_Sel], ax	; Save old PSP so we can restore

;
;   Set the Int 23h and Int 24h vectors to point to our break points.
;
	mov	eax, [Int_23_Call_Back]
	mov	DWORD PTR ds:[23h*4], eax
	mov	eax, [Int_24_Call_Back]
	mov	DWORD PTR ds:[24h*4], eax

	VMMcall End_Nest_Exec
	Pop_Client_State

;
;   It is the DOSMGR's responsibility to set the caller's ES to a selector
;   that points to the PSP.  Note that we need to do this AFTER the Pop_Client_
;   State or else it will be trashed.
;
	mov	[ebp.Client_ES], dx		; Set PSP sel in client regs

	clc					; SUCCESS!
	ret


;
;   FAILED!  Free any allocated selectors and return with carry set.
;
DM_BPA_Free_Environ_Sel:
	pop	eax
	VMMcall _Free_LDT_Selector, <ebx, eax, 0>
DM_BPA_Free_PSP_Sel:
	pop	eax
	VMMcall _Free_LDT_Selector, <ebx, eax, 0>
DM_BPA_Error:
	VMMcall End_Nest_Exec
	Pop_Client_State
	stc
	ret

EndProc DOSMGR_Begin_PM_App


;******************************************************************************
;
;   DOSMGR_End_PM_App
;
;   DESCRIPTION:
;	Checks if the app has released all its memory blocks.
;	If it hasn't, we clean up.
;
;   ENTRY:
;	EBX = VM handle
;	edi -> PM_App_CB area
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_End_PM_App

	mov	esi, [DM_CB_Offset]
	add	esi, ebx
	add	edi, [DM_PM_App_CB_Offset]

	call	DOSMGR_Reset_Ints_23_And_24
	call	DOSMGR_Restore_Env_Sel

	mov	ax, [edi.DM_PACB_Prev_PSP_Sel]
	mov	[esi.DM_CB_PSP_Selector], ax

	mov	ax, WORD PTR [edi.DM_PACB_Prev_DTA+4]
	mov	[esi.DM_CB_DTA_Selector], ax
	mov	eax, DWORD PTR [edi.DM_PACB_Prev_DTA]
	mov	[esi.DM_CB_DTA_Offset], eax

	xor	eax, eax
	mov	[esi.DM_Last_DTA_Buffer], eax


;
;   Free any memory allocated by the program
;
DOSMGR_End_PM_App_Loop:
	mov	eax, [edi.DM_Mem_Block_List]	; ptr to first block (if any)
	test	eax, eax			; Q: are there any blocks ?
	jz	SHORT DOSMGR_End_PM_App_Exit	;    N: Done!

	push	edi
	movzx	edi, [eax.mem_block_selector]	; sel. of block to free
	call	DOSMGR_Free_Mem_Block_Internal
	pop	edi
	jmp	SHORT DOSMGR_End_PM_App_Loop

DOSMGR_End_PM_App_Exit:
	clc
	ret

EndProc DOSMGR_End_PM_App


;******************************************************************************
;
;   DOSMGR_Alloc_Selector
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;	EAX = Linear address of selector to allocate
;	ECX = Limit of selector
;	ESI = Flags to allocation (Use 32 or Use 16)
;
;   EXIT:
;	If carry set then
;	    ERROR:  Could not allocate selector
;	else
;	    EAX = Selector
;
;   USES:
;	ECX, Flags
;
;==============================================================================

BeginProc DOSMGR_Alloc_Selector

	push	edx

	VMMcall _BuildDescriptorDWORDs, <eax, ecx, RW_Data_Type, esi, 0>
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, 1, 0>
	pop	edx
	test	eax, eax
	jz	SHORT DOSMGR_AS_Error
	clc
	ret

DOSMGR_AS_Error:
	stc
	ret

EndProc DOSMGR_Alloc_Selector


;******************************************************************************
;
;   DOSMGR_Reset_Ints_23_And_24
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle
;	EDI -> PM app control block + DM_PM_App_CB_Offset
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Reset_Ints_23_And_24

	Assert_VM_Handle ebx

	pushad

	mov	cx, WORD PTR [edi.DM_PACB_Prev_23h+4]
	mov	edx, DWORD PTR [edi.DM_PACB_Prev_23h]
	mov	eax, 23h
	VMMcall Set_PM_Int_Vector

	mov	cx, WORD PTR [edi.DM_PACB_Prev_24h+4]
	mov	edx, DWORD PTR [edi.DM_PACB_Prev_24h]
	mov	eax, 24h
	VMMcall Set_PM_Int_Vector

	popad
	ret

EndProc DOSMGR_Reset_Ints_23_And_24


;******************************************************************************
;
;   DOSMGR_Restore_Env_Sel
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	AX = Selector that was in PSP
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Restore_Env_Sel

	Assert_Cur_VM_Handle ebx

	push	edx
	push	fs

	mov	edx, [DM_CB_Offset]
	mov	fs, [ebx+edx.DM_CB_PSP_Selector]
	Begin_Touch_1st_Meg
	movzx	eax, fs:[PDB_environ]
	End_Touch_1st_Meg
	VMMcall _SelectorMapFlat, <ebx, eax, 0>
	cmp	eax, [ebx.CB_High_Linear]
	jb	SHORT DOSMGR_RES_Set_Environ
	sub	eax, [ebx.CB_High_Linear]
DOSMGR_RES_Set_Environ:
	shr	eax, 4
	Begin_Touch_1st_Meg
	xchg	fs:[PDB_environ], ax
	End_Touch_1st_Meg

	pop	fs
	pop	edx
	ret

EndProc DOSMGR_Restore_Env_Sel


;******************************************************************************
;
;   DOSMGR_TSR
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_TSR

	pushad

	VMMcall Get_Cur_PM_App_CB
	add	edi, [DM_PM_App_CB_Offset]

	call	DOSMGR_Reset_Ints_23_And_24
	call	DOSMGR_Restore_Env_Sel

	mov	eax, 21h
	VMMcall Simulate_Int

	popad
	ret

EndProc DOSMGR_TSR


;******************************************************************************
;
;   DOSMGR_Terminate
;
;   DESCRIPTION:
;
;   ENTRY:
;	VM is in protected mode execution
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Terminate

	pushad
	VMMcall Get_Cur_PM_App_CB
	mov	eax, End_PM_App
	VMMcall System_Control
	mov	eax, 21h
	VMMcall Simulate_Int
	popad
	ret

EndProc DOSMGR_Terminate


;******************************************************************************
;
;   DOSMGR_Reflect_Int_21h
;
;   DESCRIPTION:
;	Reflects an Int 21h into V86 mode
;
;   ENTRY:
;	No entry parameters
;
;   EXIT:
;	No exit values
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc DOSMGR_Reflect_Int_21h, High_Freq

	push	eax
	VMMcall Begin_Nest_V86_Exec
	mov	eax, 21h
	VMMcall Exec_Int
	VMMcall End_Nest_Exec
	pop	eax
	ret

EndProc DOSMGR_Reflect_Int_21h



;******************************************************************************
;
;   DOSMGR_Get_Sel_Base
;
;   DESCRIPTION:
;
;   ENTRY:
;	AX = Selector (High word ignored)
;	EBX = Current VM Handle
;	EDX = Offset (Hiword ignored if VM is 16 bit)
;
;   EXIT:
;	EAX = Selector linear address
;	If carry flag SET! then
;	    Address is in current VM's V86 memory address space (< 1Mb)
;	    Value in EAX <= 1Mb even if selector base set to high linear
;	else
;	    Address is not withing VM's V86 address space
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc DOSMGR_Get_Sel_Base

	Assert_Cur_VM_Handle ebx

	push	ecx
	push	edx
	VMMcall _SelectorMapFlat, <ebx, eax, 0>
	pop	edx
	testmem [ebx.CB_VM_Status], VMSTAT_Use32_Mask
	jnz	SHORT DM_Add_Offset
	movzx	edx, dx
DM_Add_Offset:
	add	eax, edx
	cmp	eax, 100000h
	jc	SHORT DM_GSB_Exit

	sub	eax, [ebx.CB_High_Linear]
	jc	SHORT DM_GSB_Not_High
	cmp	eax, 100000h
	jc	SHORT DM_GSB_Exit
DM_GSB_Not_High:
	add	eax, [ebx.CB_High_Linear]
	clc

DM_GSB_Exit:
	pop	ecx
	ret

EndProc DOSMGR_Get_Sel_Base

VxD_CODE_ENDS

	END
