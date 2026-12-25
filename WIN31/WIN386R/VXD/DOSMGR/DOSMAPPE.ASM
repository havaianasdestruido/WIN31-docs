PAGE 58,132
;******************************************************************************
TITLE OTHERMAP.ASM - DOS API Mapper - all ints except int 21h
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	OTHERMAP.ASM - DOS API Mapper (not int 21h)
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
	INCLUDE dosmgr.inc
.LIST

;******************************************************************************
;******************************************************************************

VxD_DATA_SEG

DOSMGR_Int256_Max_Transfer	dw	?


;------------------------------------------------------------------------------
;			    D E B U G	D A T A
;------------------------------------------------------------------------------

IFDEF DEBUG

EXTRN Debug_DOS_Call_Count:DWORD
EXTRN Debug_DOS_Call_Time:DWORD
EXTRN Debug_DOS_Read_Size:DWORD
EXTRN Debug_DOS_Write_Size:DWORD
EXTRN Debug_DOS_Buff_Read_Size:DWORD
EXTRN Debug_DOS_Buff_Read_Count:DWORD
EXTRN Debug_DOS_Buff_Write_Size:DWORD
EXTRN Debug_DOS_Buff_Write_Count:DWORD

EXTRN Debug_Trace_Level:BYTE
EXTRN Debug_Call_Start_Time:DWORD
EXTRN Debug_Total_Time:DWORD

PUBLIC Debug_In_Int_24h
Debug_In_Int_24h    db	    0

ENDIF

VxD_DATA_ENDS



VxD_CODE_SEG



;******************************************************************************
;
;   DOSMGR_PM_Int_23_Hook
;
;   DESCRIPTION:
;	Called from Int 23h v86 call-back.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_PM_Int_23_Hook

	mov	eax, 23h
	VMMcall Get_PM_Int_Vector
	jz	SHORT DOSMGR_I23_Not_Hooked

	VMMcall Begin_Nest_Exec
	mov	si, [ebp.Client_SP]
	VMMcall Exec_Int
	cmp	si, [ebp.Client_SP]
	je	SHORT DOSMGR_I23_Ignore_Int
	VMMcall Simulate_Pop

IFDEF DEBUG
	testmem [ebp.Client_Flags], CF_Mask
	jz	SHORT DM_I32_Not_Abort
	Debug_Out "Attempt to abort program from Int 23h will be ignored for PM program"
DM_I32_Not_Abort:
ENDIF

DOSMGR_I23_Ignore_Int:
	VMMcall End_Nest_Exec

DOSMGR_I23_Not_Hooked:
	VMMcall Simulate_Iret			; Iret NEVER aborts
	ret

EndProc DOSMGR_PM_Int_23_Hook


;******************************************************************************
;
;   DOSMGR_PM_Int_24_Hook
;
;   DESCRIPTION:
;	Called from Int 24h v86 call-back.
;
;   ENTRY:
;	Iret frame on client stack + Int 24h structure as documented in
;	MSDOS encyclopedia.
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_PM_Int_24_Hook

	VMMcall Simulate_Iret

	mov	eax, 24h
	VMMcall Get_PM_Int_Vector
	jz	DOSMGR_I24_Not_Hooked

	Client_Ptr_Flat esi, ss, sp

	Push_Client_State
	VMMcall Begin_Nest_Exec

	movzx	eax, [ebp.Client_BP]
	shl	eax, 4
	movzx	ecx, [ebp.Client_SI]
	mov	[ebp.Client_ESI], ecx		; 0 high word in case 32-bit app
	add	ecx, 12h			; Limit = device header + 12
	VMMcall Map_Lin_To_VM_Addr		; CX = Selector to dev header
	mov	[ebp.Client_BP], cx		; BP:(E)SI -> Device header

	sub	[ebp.Client_ESP], 12*2		; Make room for 12 words
	Client_Ptr_Flat edi, ss, sp		; EDI -> Prot Mode stack

	mov	ecx, 12/2			; Copy 12 words (6 DWORDS)
	cld
	rep movsd

IFDEF DEBUG
	inc	[Debug_In_Int_24h]
ENDIF

	mov	eax, 24h			; Simulate an Int 24h
	VMMcall Exec_Int

IFDEF DEBUG
	dec	[Debug_In_Int_24h]
ENDIF

	add	[ebp.Client_ESP], 12*2		; Junk stuff on stack

	VMMcall End_Nest_Exec

	mov	eax, [ebp.Client_EAX]
	Pop_Client_State

	cmp	al, 2
	jne	SHORT DOSMGR_I24_Set_Ret_Code
	Debug_Out "Attempt to abort from Int 24h ignored -- Call will be failed"
	mov	al, 3

DOSMGR_I24_Set_Ret_Code:
	mov	[ebp.Client_AL], al
	ret

;
;   No protected mode Int 24h hook -- Fail the call.
;
DOSMGR_I24_Not_Hooked:
	mov	[ebp.Client_AL], 3		; Fail return
	ret

EndProc DOSMGR_PM_Int_24_Hook



;******************************************************************************
;	       I N T   2 5   A N D   2 6   R O U T I N E S
;******************************************************************************

DOS4_I25_I26_Struc STRUC
DI256_Sector	dd	?
DI256_Count	dw	?
DI256_Pointer	dd	?
DOS4_I25_I26_Struc ENDS



;******************************************************************************
;
;   DOSMGR_Int_25h_And_26h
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

BeginProc DOSMGR_Int_25h_And_26h

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section
	
	push	fs				; We use this so save it
	push	edx				; Save int number (25 or 26)

;
;   Figure out how big the sectors are for this drive
;
	movzx	edx, [ebp.Client_AL]	; drive number, 0-based
	inc	edx			; make it 1-based
	call	DOSMGR_Get_Disk_Info	; ECX = sector size in bytes
	jnc	SHORT Have_Sector_Size	; No error - we have info

; if carry is returned, IOCTL failed. Assume 512-byte sectors
; (more sludge for drives which don't support IOCTL!!!)
	mov	ecx, 200h
;
;   Load the client's DS:BX into FS:ESI
;
Have_Sector_Size:
	mov	ax, (Client_DS * 100h) + Client_BX
	VxDcall V86MMGR_Load_Client_Ptr

	push	ecx
	VxDcall	V86MMGR_Get_Xlat_Buff_State
	lea	eax,[ecx-SIZE DOS4_I25_I26_Struc];EAX = # bytes available
;
; We must limit to 4K transfers because V86MMGR_Allocate_Buffer is limited
; to size <= 4K.
;
	cmp	eax, 4096			; More than 4K?
	jbe	short AvlSzOK			; No, OK
	mov	eax, 4096			; Limit to 4K transfers
AvlSzOK:
	xor	edx, edx			; clear high dword of accum.
	pop	ecx				; restore sector size in bytes
	div	ecx				; # of sectors we can transfer
	mov	[DOSMGR_Int256_Max_Transfer], ax

	pop	eax				; EAX = interrupt #


;
;   Save all client registers
;
	push	DWORD PTR [ebp.Client_Alt_DS]
	push	[ebp.Client_EAX]
	push	[ebp.Client_EBX]
	push	[ebp.Client_ECX]
	push	[ebp.Client_EDX]
	push	[ebp.Client_ESI]
	push	[ebp.Client_EDI]
	push	[ebp.Client_EBP]

	cmp	[ebp.Client_CX], -1
	je	SHORT DOS4_Type_Read_Write

;
;   This is a DOS 3 type Int 25h or Int 26h
;
DOSMGR_I256_Next_Sector:
	push	[ebp.Client_EAX]
	push	[ebp.Client_ECX]
	push	[ebp.Client_EDX]

	mov	dx, [DOSMGR_Int256_Max_Transfer] ; Get Max # of sectors
	cmp	dx, [ebp.Client_CX]		; Q: is this >= requested #
	jae	SHORT DOSMGR_I256_Got_NumSects	;    Y: transf. all requested
	mov	[ebp.Client_CX], dx		;    N: transf. max possible

DOSMGR_I256_Got_NumSects:

	mov	edx, [ebp.Client_ECX]		; make sure EDX = # sectors
	call	DOSMGR_Read_Write_Sector
	jc	SHORT DOSMGR_I256_Returned_Error

	pop	[ebp.Client_EDX]		; Restore original client regs
	pop	[ebp.Client_ECX]
	pop	[ebp.Client_EAX]
	add	[ebp.Client_DX], dx 		; Next sector number
	sub	[ebp.Client_CX], dx 		; Decrement sector count
	ja	DOSMGR_I256_Next_Sector 	; If count > 0 then do more
	clc					; No error!
	jmp	DOSMGR_I256_Done

DOSMGR_I256_Returned_Error:
	add	esp, 4*3			; Toss pushed client registers
	stc
	jmp	DOSMGR_I256_Done		; Done!

;
;   This is a DOS 4 type Int 25h or Int 26h
;
DOS4_Type_Read_Write:
	push	ecx				; Save sector size
	mov	ecx, SIZE DOS4_I25_I26_Struc
	stc					; Copy buffer in
	VxDcall V86MMGR_Allocate_Buffer
	pop	ecx				; ECX = Sector size
	jc	DOSMGR_I256_DoneSetErr

	mov	[ebp.Client_BX], di
	movzx	edx, di
	shr	edi, 16
	mov	[ebp.Client_Alt_DS], di
	shl	edi, 4
	add	edx, edi

	Begin_Touch_1st_Meg
	movzx	edi, fs:[esi.DI256_Count]

	push	fs
	push	esi
	push	eax
	mov	ax, WORD PTR fs:[esi.DI256_Pointer][2]
	movzx	esi, WORD PTR fs:[esi.DI256_Pointer]
	mov	fs, ax
	pop	eax
	End_Touch_1st_Meg

DOSMGR_I256_DOS4_Next:
	push	eax
	mov	ax, [DOSMGR_Int256_Max_Transfer] ; Get Max # of sectors
	cmp	ax, [edx.DI256_Count]		; Q: is this >= requested #
	jae	SHORT DOSMGR_I256_DOS4_NumSects	;    Y: transf. all requested	
	mov	[edx.DI256_Count], ax		;    N: transf. max possible

DOSMGR_I256_DOS4_NumSects:
	pop	eax

	push	[ebp.Client_EAX]
	push	[ebp.Client_EBX]
	mov	[ebp.Client_CX], -1
	call	DOSMGR_Read_Write_Sector
	jc	SHORT DOSMGR_I256_DOS4_Error

	pop	[ebp.Client_EBX]
	pop	[ebp.Client_EAX]
	push	eax
	movzx	eax, [edx.DI256_Count]
	sub	edi, eax
	jz	SHORT DOSMGR_I256_Release_Block ; Carry clear if jump
	cmc					; Turn JB into JA
	jnc	SHORT DOSMGR_I256_Release_Block
	add	[edx.DI256_Sector], eax
	mov	[edx.DI256_Count], di		; Remaining # of sectors
	pop	eax
	jmp	SHORT DOSMGR_I256_DOS4_Next

DOSMGR_I256_DOS4_Error:
	add	esp, 4*2			; Discard saved client regs
	push	eax				; Reset stack for following POPs
	stc

DOSMGR_I256_Release_Block:
	pop	eax
	pop	esi
	pop	fs
	pushfd					; Save carry flag
	mov	ecx, SIZE DOS4_I25_I26_Struc
	clc
	VxDcall V86MMGR_Free_Buffer
	popfd					; Restore carry (error) flag

DOSMGR_I256_Done:
	pop	[ebp.Client_EBP]
	pop	[ebp.Client_EDI]
	pop	[ebp.Client_ESI]
	pop	[ebp.Client_EDX]
	pop	[ebp.Client_ECX]
	pop	[ebp.Client_EBX]
	pop	eax
	pop	DWORD PTR [ebp.Client_Alt_DS]
	jc	SHORT DOSMGR_Exit
	mov	[ebp.Client_EAX], eax
DOSMGR_Exit:
	VMMcall Simulate_Far_Ret		; LEAVE FLAGS ON STACK!!!
	pop	fs
	VMMjmp	End_Critical_Section		; ret is implied
	
DOSMGR_I256_DoneSetErr:
	or	[ebp.Client_Flags], CF_Mask
	mov	[ebp.Client_EAX],00000204h	; Simulated error
	stc
	jmp	short DOSMGR_I256_Done

EndProc DOSMGR_Int_25h_And_26h


;******************************************************************************
;
;   DOSMGR_Read_Write_Sector
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Number of interrupt to simulate (25h or 26h)
;	EBX = Current VM handle
;	ECX = Sector size
;	EBP -> Client register structure
;	FS:ESI -> Buffer to read/write
;	If Client_CX = -1 then EDX -> DOS4_I25_I26_Struc
;
;   EXIT:
;	If carry set then
;	    Error during read/write
;	else
;	    ESI points past amount read/written
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc DOSMGR_Read_Write_Sector

	push	eax
	push	edi
	push	ecx

	push	eax
	push	edx				; edx affected by 'mul'
	mov	eax, ecx			; sector size in bytes
	cmp	[ebp.Client_CX], -1		; Q: DOS 4 type read/write?
	jne	SHORT DOSMGR_RWS_Use_CX		;    N: # sects. in ECX

	mul	[edx.DI256_Count]	  	;    Y: # sects. in structure
	jmp	SHORT DOSMGR_RWS_AFTER_MUL

DOSMGR_RWS_Use_CX:
	mul	[ebp.Client_CX]			; mult. by # of sectors

DOSMGR_RWS_AFTER_MUL:
	pop	edx				; restore ptr to struc. (DOS4)
	mov	ecx, eax			; ECX = # bytes to allocate
	pop	eax

	bt	eax, 0
	cmc			       		; Carry set if WRITE
	VxDcall V86MMGR_Allocate_Buffer
	jc	short RWS_ExitSetErr

	cmp	[ebp.Client_CX], -1
	jne	SHORT DOSMGR_RWS_Old_Format

	mov	[edx.DI256_Pointer], edi
	jmp	SHORT DOSMGR_RWS_Do_Int_Now

DOSMGR_RWS_Old_Format:
	mov	[ebp.Client_BX], di
	shr	edi, 16
	mov	[ebp.Client_Alt_DS], di

DOSMGR_RWS_Do_Int_Now:
	VMMcall Begin_Nest_V86_Exec
	VMMcall Exec_Int
	add	[ebp.Client_SP], 2		; Throw away the flags
	VMMcall End_Nest_Exec
	bt	eax, 0				; Carry set if READ
	VxDcall V86MMGR_Free_Buffer
	bt	[ebp.Client_Flags], CF_Bit
	jc	SHORT RWS_Exit
	add	esi, ecx
	clc
RWS_Exit:
	pop	ecx
	pop	edi
	pop	eax
	ret

RWS_ExitSetErr:
	or	[ebp.Client_Flags], CF_Mask
	mov	[ebp.Client_EAX],00000204h	; Simulated error
	stc
	jmp	short RWS_Exit

EndProc DOSMGR_Read_Write_Sector




;******************************************************************************
;
;   DOSMGR_Get_Disk_Info
;
;   DESCRIPTION:
;	This procedure returns information about a specified drive.  It caches
;	information on two drives so that repeated accesses via IOCTL or Int
;	25h/26h will be fast for operations such as a disk to disk copy.
;
;   ENTRY:
;	EDX = drive number (1-based, ie: a: = 1, b: = 2, etc)
;
;   EXIT:
;	If carry set then
;	    Error during IOCTL
;	else
;	    EAX = max number of sectors
;	    ECX = bytes per sector (sector size)
;	    EDX = max number of heads
;
;   USES:
;	Flags
;
;==============================================================================

Disk_Info_Cache_Struc STRUC
DIC_Drive_Num		db	0
			db	3 dup (?)   ; dword align
DIC_Max_Sectors 	dd	?
DIC_Sector_Size 	dd	?
DIC_Num_Heads		dd	?
Disk_Info_Cache_Struc ENDS

VxD_DATA_SEG
PUBLIC Disk_Info_Cache0
PUBLIC Disk_Info_Cache1
PUBLIC Disk_Info_Cache_Enabled

Disk_Info_Cache0 Disk_Info_Cache_Struc<>
Disk_Info_Cache1 Disk_Info_Cache_Struc<>
Disk_Info_Cache_Enabled  db	 0FFh
VxD_DATA_ENDS


BeginProc DOSMGR_Get_Disk_Info

	push	edi
	push	esi
	push	fs

	cmp	[Disk_Info_Cache_Enabled], FALSE
	je	SHORT DM_GDI_Skip_Cache

	or	dl, dl				; Q: Current drive?
	jz	SHORT DM_GDI_Skip_Cache 	;    Y: Skip cache

	mov	esi, OFFSET32 Disk_Info_Cache0
	cmp	[esi.DIC_Drive_Num], dl
	je	DOSMGR_GDI_Get_From_Cache

	mov	esi, OFFSET32 Disk_Info_Cache1
	cmp	[esi.DIC_Drive_Num], dl
	je	DOSMGR_GDI_Get_From_Cache

DM_GDI_Skip_Cache:
	mov	ecx, 40
	mov	ax, ds
	mov	fs, ax
	; It dosen't matter what ESI points to!  We never copy the buffer!
	xor	esi, esi
	clc
	VxDcall V86MMGR_Allocate_Buffer
	jc	SHORT DOSMGR_Get_Disk_Info_Exit

	Push_Client_State
	VMMcall Begin_Nest_V86_Exec
	movzx	eax, di
	mov	[ebp.Client_DX], di
	shr	edi, 16
	mov	[ebp.Client_DS], di
	shl	edi, 4
	add	edi, eax
	mov	ax, 440Dh
	xchg	ax, [ebp.Client_AX]
	mov	[ebp.Client_BL], dl
	mov	[ebp.Client_CX], 0860h
	mov	eax, 21h
	VMMcall Exec_Int
	call	DOSMGR_Update_Disk_Info_Cache	; Update cache contents
	VMMcall End_Nest_Exec
	testmem [ebp.Client_Flags], CF_Mask	; Q: Did IOCTL call fail?
	jnz	SHORT DOSMGR_Get_Disk_Info_Error ;   Y: go return error
						; N: We can return good info.
	Pop_Client_State

	movzx	eax, WORD PTR [edi+7+0Dh]	; Max sectors per track
	movzx	edx, WORD PTR [edi+7+0Fh]	; Max number of heads
	movzx	esi, WORD PTR [edi+7]		; Bytes per sector

	clc
	VxDcall V86MMGR_Free_Buffer

	mov	ecx, esi			; ECX = Sector size in bytes

DOSMGR_Get_Disk_Info_Exit:
	pop	fs
	pop	esi
	pop	edi
	ret

DOSMGR_GDI_Get_From_Cache:
	mov	eax, [esi.DIC_Max_Sectors]
	mov	ecx, [esi.DIC_Sector_Size]
	mov	edx, [esi.DIC_Num_Heads]
	jmp	DOSMGR_Get_Disk_Info_Exit

DOSMGR_Get_Disk_Info_Error:
	Pop_Client_State
	clc
	VxDcall V86MMGR_Free_Buffer
	stc
	jmp	SHORT DOSMGR_Get_Disk_Info_Exit

EndProc DOSMGR_Get_Disk_Info



;******************************************************************************
;
;   DOSMGR_Update_Disk_Info_Cache
;
;   DESCRIPTION:
;	This procedure is called whenever a DPMI client calls an IOCTL
;	to Get or Set disk information.  If the call succeeds then the
;	information is stored in the disk info cache.  This procecedure is
;	also called by DOSMGR_Get_Disk_Info to add information to the cache.
;
;   ENTRY:
;	EBP -> Client register structure *after* IOCTL call
;	Client_EFlags (carry flag) indicates status of call
;	Client_BL = Drive number
;	Client_DS:DX -> Drive table information
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc DOSMGR_Update_Disk_Info_Cache

	cmp	[Disk_Info_Cache_Enabled], FALSE
	je	SHORT DM_UDIC_Exit

	TestMem [ebp.Client_EFlags], CF_Mask
	jnz	SHORT DM_UDIC_Exit

	pushad

	mov	ebx, [ebp.Client_EBX]
	test	bl, bl				; Q: Is it the default drive?
	jz	SHORT DOSMGR_UDIC_Invalidate	;    Y: Invalidate cache

	Client_Ptr_Flat edi, ds, dx

	movzx	eax, WORD PTR [edi+7+0Dh]	; Max sectors per track
	movzx	edx, WORD PTR [edi+7+0Fh]	; Max number of heads
	movzx	ecx, WORD PTR [edi+7]		; Bytes per sector

	mov	esi, OFFSET32 Disk_Info_Cache0
	cmp	[esi.DIC_Drive_Num], bl
	je	SHORT DOSMGR_UDIC_Update_Entry0

;
;   Update the cache.  Move data from Disk Info Cache entry 0 to entry 1.
;
	mov	edi, OFFSET32 Disk_Info_Cache1
	.ERRNZ SIZE Disk_Info_Cache_Struc - 16
	cld
	movsd
	movsd
	movsd
	movsd
	sub	esi, 16
DOSMGR_UDIC_Update_Entry0:
	mov	[esi.DIC_Drive_Num], bl
	mov	[esi.DIC_Max_Sectors], eax
	mov	[esi.DIC_Sector_Size], ecx
	mov	[esi.DIC_Num_Heads], edx

DM_UDIC_Pop_Exit:
	popad

DM_UDIC_Exit:
	ret

DOSMGR_UDIC_Invalidate:
	Trace_Out "DOSMGR WARNING:  Invalidating disk info cache"
	mov	[Disk_Info_Cache0.DIC_Drive_Num], bl
	mov	[Disk_Info_Cache1.DIC_Drive_Num], bl
	jmp	DM_UDIC_Pop_Exit

EndProc DOSMGR_Update_Disk_Info_Cache


;******************************************************************************
;		       D E B U G G I N G   C O D E
;******************************************************************************




IFDEF DEBUG

;******************************************************************************
;
;   DOSMGR_DOS_Mapper_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	If carry set then
;	    User hit ESC -- Abort info dump
;	else
;	    Display other DOSMGR info
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_DOS_Mapper_Info

	mov	al, [Debug_Trace_Level]

	Trace_Out "DOSMGR DOS trace level info."
	Trace_Out "   [1]  Display DOS trace profile"
	Trace_Out "   [2]  Reset DOS trace profile"
	Trace_Out "   [3]  Set trace level (currently #AL)"
	Trace_Out "   Any other key, return to previous menu."
	Trace_Out " "
	Trace_Out "Enter selection or [Esc] to exit DOSMGR debug querry: ", No_EOL
	VMMcall In_Debug_Chr
	jz	DOSMGR_DMI_Abort
	Trace_Out " "
	Trace_Out " "
	sub	al, "1"
	cmp	al, 2
	ja	DOSMGR_DMI_Show_Other_Stuff
	je	DOSMGR_DMI_Set_New_Level

	test	al, al
	jz	DOSMGR_DMI_Dump_Info

;
;
;
DOSMGR_DMI_Reset_Profile:
	Trace_Out "Do you want to reset the DOS profile (Y/N)? ", No_EOL

	VMMcall In_Debug_Chr
	and	al, not ("y"-"Y")
	cmp	al, "Y"
	jne	SHORT DOSMGR_DMI_No

	Trace_Out "Yes"

	cld
	xor	eax, eax
	mov	ecx, Max_Supported_DOS_Call
	mov	edi, OFFSET32 Debug_DOS_Call_Count
	rep stosd
	mov	ecx, Max_Supported_DOS_Call
	mov	edi, OFFSET32 Debug_DOS_Call_Time
	rep stosd
	mov	[Debug_Total_Time], eax
	mov	[Debug_DOS_Read_Size], eax
	mov	[Debug_DOS_Write_Size], eax
	mov	[Debug_DOS_Buff_Read_Size], eax
	mov	[Debug_DOS_Buff_Read_Count], eax
	mov	[Debug_DOS_Buff_Write_Size], eax
	mov	[Debug_DOS_Buff_Write_Count], eax

	jmp	SHORT DOSMGR_DMI_Menu_Again


DOSMGR_DMI_No:
	Trace_Out "No"
DOSMGR_DMI_Menu_Again:
	Trace_Out " "
	Trace_Out " "
	jmp	DOSMGR_DOS_Mapper_Info


;
;
;
DOSMGR_DMI_Set_New_Level:
	Trace_Out "Level 0 = Only LOG # times each call is made"
	Trace_Out "Level 1 = Log # times each call is made + total time for calls"
	Trace_Out "Level 2 = Log time for calls + dump ASCIIZ strings to debug terminal"
	Trace_Out "Level 3 = Dump complete profile data to monochrome display for each call"
	Trace_Out "Level 4 = Same as 3 except stops before reflecting call to V86 mode"
	Trace_Out "Level 5 = Same as 3 except stops after call returns from V86 mode"
	Trace_Out "Level 6 = Same as 4 and 5 combined"
	Trace_Out "Use system.ini variable DosTraceLevel=X to do this automatically (default=2)"
	Trace_Out " "
	Trace_Out "Enter new level or [Esc] to quit: ", No_EOL
DOSMGR_DMI_Invalid:
	VMMcall In_Debug_Chr
	jz	DOSMGR_DMI_Abort
	sub	al, "0"
	cmp	al, 6
	ja	DOSMGR_DMI_Invalid
	Trace_Out "#AL"
	Trace_Out " "
	mov	[Debug_Trace_Level], al
	jmp	DOSMGR_DMI_Reset_Profile


;
;
;	 ALIGN	 4
;Debug_DOS_Call_Count	 dd	 Max_Supported_DOS_Call+1 DUP (0)
;Debug_DOS_Call_Time	 dd	 Max_Supported_DOS_Call+1 DUP (0)
;Debug_Trace_Level	 db	 0
;
;
DOSMGR_DMI_Dump_Info:
	xor	ecx, ecx
	xor	esi, esi
	xor	edi, edi
DOSMGR_DMI_Calc_Loop:
	add	esi, Debug_DOS_Call_Count[ecx*4]
	add	edi, Debug_DOS_Call_Time[ecx*4]
	inc	ecx
	cmp	ecx, Max_Supported_DOS_Call
	jbe	DOSMGR_DMI_Calc_Loop

	test	esi, esi
	jnz	SHORT DOSMGR_DMI_Have_Some
	Trace_Out "0 DOS calls have been profiled"
	jmp	DOSMGR_DMI_Menu_Again

DOSMGR_DMI_Have_Some:
	Trace_Out "All values except call number (AH value) are in decimal"
	Trace_Out " "
	mov	eax, esi
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "Total DOS calls = #EAX"

	test	edi, edi
	jz	SHORT DOSMGR_Dump_Info
	mov	eax, edi
	VMMcall Debug_Convert_Hex_Decimal
	mov	edx, eax
	and	edx, 0FFFh
	shl	edx, 4
	shr	eax, 12
	Trace_Out "Time for calls  = #AX.#DX"
	Trace_Out " "

DOSMGR_Dump_Info:
	pushad
	mov	ecx, Debug_DOS_Call_Count[3Fh*4]
	mov	eax, [Debug_DOS_Read_Size]
	mov	ebx, Debug_DOS_Call_Time[3Fh*4]
	mov	esi, [Debug_DOS_Buff_Read_Size]
	mov	edi, [Debug_DOS_Buff_Read_Count]
	Trace_Out "Read stats:  ", No_EOL
	call	DOSMGR_Dump_RW_Stats

	mov	ecx, Debug_DOS_Call_Count[40h*4]
	mov	eax, [Debug_DOS_Write_Size]
	mov	ebx, Debug_DOS_Call_Time[40h*4]
	mov	esi, [Debug_DOS_Buff_Write_Size]
	mov	edi, [Debug_DOS_Buff_Write_Count]
	Trace_Out "Write stats: ", No_EOL
	call	DOSMGR_Dump_RW_Stats
	Trace_Out " "
	popad

	xor	ecx, ecx
	mov	ebp, 5
	jmp	SHORT DOSMGR_Next_Line

DOSMGR_Next_Screen:
	xor	ebp, ebp

DOSMGR_Next_Line:
	mov	eax, Debug_DOS_Call_Count[ecx*4]
	test	eax, eax
	jz	DOSMGR_Try_Next


	mov	ebx, eax
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "#CL   #EAX  ", No_EOL
	imul	eax, ebx, 100
	xor	edx, edx
	idiv	esi
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "#AL%   ", No_EOL

	test	edi, edi
	jz	SHORT DOSMGR_Did_A_Line
	mov	eax, Debug_DOS_Call_Time[ecx*4]
	mov	ebx, eax
	VMMcall Debug_Convert_Hex_Decimal
	mov	edx, eax
	and	edx, 0FFFh
	shl	edx, 4
	shr	eax, 12
	Trace_Out "#AX.#DX  ", NO_EOL
	imul	eax, ebx, 100
	xor	edx, edx
	idiv	edi
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "#AL%   ", No_EOL

	mov	eax, Debug_DOS_Call_Time[ecx*4]
	xor	edx, edx
	idiv	Debug_DOS_Call_Count[ecx*4]
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "#AX   ", NO_EOL

	pushad
	movzx	esi, cl
	EXTRN	Debug_Name_Off_Table:DWORD
	mov	esi, DWORD PTR Debug_Name_Off_Table[esi*4]
	VMMcall Out_Debug_String
	popad

DOSMGR_Did_A_Line:
	Trace_Out " "
	inc	ebp
	test	ebp, 1111b
	jnz	SHORT DOSMGR_Try_Next
	VMMcall In_Debug_Chr
	jz	SHORT DOSMGR_DMI_Abort

DOSMGR_Try_Next:
	inc	ecx
	cmp	ecx, Max_Supported_DOS_Call
	jb	DOSMGR_Next_Line

	and	ebp, 1111b
	cmp	ebp, 10
	jb	DOSMGR_DMI_Menu_Again
	VMMcall In_Debug_Chr
	jz	SHORT DOSMGR_DMI_Abort
	jmp	DOSMGR_DMI_Menu_Again


DOSMGR_DMI_Show_Other_Stuff:
	clc
	ret

DOSMGR_DMI_Abort:
	Trace_Out " "
	stc
	ret

EndProc DOSMGR_DOS_Mapper_Info



;******************************************************************************
;
;   DOSMGR_Dump_RW_Stats
;
;   DESCRIPTION:
;
;   ENTRY:
;	ECX = # of calls
;	EAX = Total transfer size of all calls
;	EBX = Time for all calls
;	ESI = Size of all calls that were buffered
;	EDI = # buffered I/O calls
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Dump_RW_Stats

	test	ecx, ecx
	jz	DM_DRS_None

	pushad

	test	ebx, ebx
	jnz	SHORT DM_DRS_Have_Full_Stats
	mov	eax, ecx
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "#EAX calls"
	jmp	DM_DRS_Exit


DM_DRS_Have_Full_Stats:
	VMMcall Debug_Convert_Hex_Decimal
	mov	esi, eax

	mov	eax, ecx
	VMMcall Debug_Convert_Hex_Decimal
	mov	edi, eax

	mov	eax, ebx
	VMMcall Debug_Convert_Hex_Decimal
	mov	edx, eax
	and	edx, 0FFFh
	shl	edx, 4
	shr	eax, 12

	Trace_Out "#edi calls, #esi bytes, #AX.#DX seconds"

	mov	eax, [esp.Pushad_EAX]

	xor	edx, edx
	idiv	ecx				; EAX = Total size / # calls
	VMMcall Debug_Convert_Hex_Decimal
	mov	esi, eax

	mov	eax, [esp.Pushad_EAX]

	xor	edx, edx
	mov	ecx, 1000
	imul	ecx
	idiv	ebx

	VMMcall Debug_Convert_Hex_Decimal

	Trace_Out "             #esi avg I/O size, #eax bytes/second"

	mov	edi, [esp.Pushad_EDI]		; EDX = # buffered calls
	test	edi, edi
	jnz	SHORT DM_DRS_Have_Buff
	Trace_Out "             No I/O was buffered"
	jmp	short DM_DRS_Exit

DM_DRS_Have_Buff:
	mov	eax, [esp.Pushad_ESI]
	VMMcall Debug_Convert_Hex_Decimal
	mov	esi, eax
	mov	eax, edi
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "             #ax calls buffered, #esi bytes buffered"

DM_DRS_Exit:
	popad
	ret

DM_DRS_None:
	Trace_Out "(none)"
	ret

EndProc DOSMGR_Dump_RW_Stats


ENDIF


VxD_CODE_ENDS

	END
