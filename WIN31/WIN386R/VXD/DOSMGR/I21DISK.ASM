PAGE 58,132
;******************************************************************************
TITLE DOSDISK.ASM - DOS Disk-related functions (file and IOCTL)
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	DOSDISK.ASM - DOS Disk-related functions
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
;   06-Dec-1989 FJ  Split DOSMAPPE.ASM into:
;                   INT21MAP.ASM, OTHERMAP.ASM and DOSDISK.ASM
;
;==============================================================================


	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

.XLIST
	INCLUDE VMM.Inc
	include opttest.inc
	INCLUDE Debug.Inc
	INCLUDE V86MMGR.Inc
	INCLUDE DMLocal.Inc
;;	INCLUDE PDB.Inc
;;	INCLUDE DPL.asm
;;	INCLUDE DSTACK.asm
	INCLUDE dosmgr.inc
.LIST

;******************************************************************************
;******************************************************************************

VxD_CODE_SEG
EXTRN DOSMGR_Update_Disk_Info_Cache:NEAR
VxD_CODE_ENDS

VxD_DATA_SEG

EXTRN	NOT_WORKING_API:DWORD
EXTRN	No_Translation_API:DWORD
EXTRN	DM_CB_Offset:DWORD


IOCTL_Map_2_Bytes:
	Xlat_API_Fixed_Len   ds, dx, 2
	Xlat_API_Exec_Int    21h

IOCTL_Map_4_Bytes:
	Xlat_API_Fixed_Len   ds, dx, 4
	Xlat_API_Exec_Int    21h

IOCTL_Control_Data:
	Xlat_API_Jmp_To_Proc DOSMGR_IOCTL_Control_Data

IOCTL_Block_Devs:
	Xlat_API_Jmp_To_Proc DOSMGR_IOCTL_Blk_Dev

IOCTL_Get_Dev_Param:
	Xlat_API_Fixed_Len   ds, dx, 38
	Xlat_API_Exec_Int    21h

IOCTL_Set_Dev_Param:
	Xlat_API_Calc_Len    ds, dx, DOSMGR_IOCTL_Calc_ParamSize
	Xlat_API_Exec_Int    21h

IOCTL_Format_Verify:
	Xlat_API_Fixed_Len   ds, dx, 5
	Xlat_API_Exec_Int    21h

Map_DS_DX_Len_CX:
	Xlat_API_Var_Len     ds, dx, cx
	Xlat_API_Exec_Int    21h


VxD_DATA_ENDS

VxD_CODE_SEG

EXTRN	DOSMGR_Get_Disk_Info:NEAR
EXTRN	DOSMGR_Reflect_Int_21h:NEAR
EXTRN	DOSMGR_Get_Sel_Base:NEAR

;******************************************************************************
;
;   DOSMGR_Read_Or_Write_File
;
;   DESCRIPTION:
;	This procedure translates the DOS file handle read and write calls
;	(AH = 3Fh and 40h) from protected mode calls to V86 DOS calls.	It
;	splits transfers larger than 4K into 4K pieces.
;
;   ENTRY:
;	EBX = Current VM Handle
;	EBP -> Client register structure
;	Client_AH = 3Fh for read file
;		    40h for write file
;	Client_BX = File handle
;	Client_(E)CX = Number of bytes to read or write.  For 16-bit programs
;		    the high word of ECX is ignored thus restricting DOS
;		    transfers to 64K.  If the DOS call came from a 32-bit
;		    program then all 32-bits of ECX are used and so a read or
;		    write can be up to 4G in size.
;
;   EXIT:
;
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_Read_Or_Write_File, PUBLIC

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	pushad

	mov	ecx, [ebp.Client_ECX]			; Assume 32-bit program
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; Q: Is it 32-bits?
	jnz	SHORT ROWF_Length_Valid 		;    Y: Use ECX
	movzx	ecx, cx 				;    N: Zero high word
ROWF_Length_Valid:
	test	ecx, ecx
	jz	ROWF_No_Translation		; If zero bytes then
						; just reflect to DOS

	push	fs
	push	[ebp.Client_ECX]
	push	[ebp.Client_EDX]

	push	ecx
	VxDcall V86MMGR_Get_Xlat_Buff_State
	xchg	ecx, DWORD PTR [esp]		; Put buff size on stack
;
; If memory is in first meg, we do not need the Xlat buffer
;
	mov	ax, [ebp.Client_DS]		; AX = Segment to xfer to
	mov	edx, [ebp.Client_EDX]
	call	DOSMGR_Get_Sel_Base		; Q: Is it in the first meg?
	jnc	SHORT ROWF_Must_Buffer		;    N: Use copy buffer

	cmp	ecx, 0FFFFh			; Q: Can this be 1 DOS read?
	ja	SHORT ROWF_Must_Buffer		;    N: Hack it up
						;    Y: Send straight to DOS
;
;   Since this will read directly into the memory (not through the buffer),
;   we have to lock the pages.
;
	mov	esi, eax			; Save lin addr in ESI
	mov	edi, ecx			; Save size in case lock fails

	dec	ecx
	and	eax, 0FFFh
	add	ecx, eax
	shr	ecx, 12
	inc	ecx
	mov	eax, esi
	shr	eax, 12

	push	0				; Push params for lock ...
	push	ecx				; ... and also unlock
	push	eax

	VMMcall _LinPageLock			; Lock the memory
	test	eax, eax			; Q: Did we lock it?
	jnz	SHORT ROWF_Memory_Locked	;    Y: Good -- Read/write now
	mov	ecx, edi			;    N: Buffer the I/O
	add	esp, 3*4
	jmp	SHORT ROWF_Must_Buffer

ROWF_Memory_Locked:
	shl	esi, 12
	shr	si, 12
	mov	[ebp.Client_DX], si
	shr	esi, 16
	xchg	[ebp.Client_Alt_DS], si 	; Get old/Set new V86 DS
	call	DOSMGR_Reflect_Int_21h
	mov	[ebp.Client_Alt_DS], si 	; Restore original V86 DS

;
;   Parameters to _LinPageUnlock are already pushed on the stack.
;
	VMMcall _LinPageUnlock
	add	esp, 3*4

	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; Q: Is it 32-bits?
	jz	ROWF_Length_Set 			;    N: AX returned OK
	mov	WORD PTR [ebp.Client_EAX+2], 0		;    Y: Zero high word
	jmp	ROWF_Length_Set

;
;   Must read/write data through translation buffer.
;   At this point ECX = Number of bytes to read/write
;
ROWF_Must_Buffer:
	mov	eax, (Client_DS*100h)+Client_DX ; Pointer is in DS:(E)DX
	VxDcall V86MMGR_Load_Client_Ptr 	; FS:ESI -> Client_Buffer

	mov	edx, [ebp.Client_EBX]
	mov	edi, [DM_CB_Offset]
	add	edi, ebx
	cmp	[edi.DM_CB_Last_File_Handle], dx
	jne	SHORT ROWF_Do_IO

	mov	eax, [edi.DM_CB_Last_Seek]
	mov	edx, eax
	add	eax, ecx
	mov	[edi.DM_CB_Last_Seek], eax

	cmp	ecx, DWORD PTR [esp]		; Q: Is this a small IO?
	jbe	SHORT ROWF_Do_IO		;    Y: Don't adjust it

	and	edx, 1FFh			; Q: Is it 512 byte aligned?
	jz	SHORT ROWF_Do_IO		;    Y: Don't adjust it
						;    N: Change read size
	mov	edi, ecx
	mov	ecx, DWORD PTR [esp]
	sub	ecx, edx
	mov	eax, [ebp.Client_EAX]
	mov	edx, ecx

	call	DOSMGR_Read_Write_Block 	; Do it
	jc	SHORT ROWF_Error_Exit		; If error then exit
	xchg	edx, ecx			; Get stuff in right regs
	cmp	edx, ecx			; Q: Read the whole thing?
	jb	SHORT ROWF_Worked		;    N: Then we're done!
	sub	edi, edx			; EDI = Bytes remaining
	mov	ecx, DWORD PTR [esp]		; ECX = Full block size
	jmp	SHORT ROWF_Xfer_Next_Block

ROWF_Do_IO:
	mov	eax, [ebp.Client_EAX]		; Restore client's EAX
	xor	edx, edx			; Total bytes read/written

	cmp	ecx, DWORD PTR [esp]		; Q: All fit in one buffer?
	jbe	SHORT ROWF_Map_Tail		;    Y: Just do it now.

	mov	edi, ecx			; Save remaining count
	mov	ecx, DWORD PTR [esp]		; Read/write chunks

ROWF_Loop:
	call	DOSMGR_Read_Write_Block 	; Do it
	jc	SHORT ROWF_Error_Exit		; If error then exit
	add	edx, ecx			; else add to count
	cmp	ecx, DWORD PTR [esp]		; Q: Read a full 4K
	jb	SHORT ROWF_Worked		;    N: Then we're done!
	sub	edi, ecx			;    Y: Subtract hunk from count

ROWF_Xfer_Next_Block:
	cmp	edi, ecx			;    Q: More than a hunk left?
	ja	SHORT ROWF_Loop 		;	Y: Loop again
	mov	ecx, edi			;	N: Read just this much

ROWF_Map_Tail:
	jecxz	SHORT ROWF_Worked		; If 0 more bytes then done
	call	DOSMGR_Read_Write_Block 	; else read/write last bytes
	jc	SHORT ROWF_Error_Exit		; If error don't change AX
	add	edx, ecx			; else add on num bytes read

ROWF_Worked:
	mov	[ebp.Client_AX], dx			; Assume 16-bit program
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask	; Q: Is it 32-bits?
	jz	SHORT ROWF_Length_Set			;    N: AX returned OK
	mov	[ebp.Client_EAX], edx			;    Y: Ret len in EAX

ROWF_Length_Set:
ROWF_Error_Exit:
	add	esp, 4
	pop	[ebp.Client_EDX]		; Restore client's original
	pop	[ebp.Client_ECX]		; values for EDX and ECX

	pop	fs
	popad
	ret

;
;   Zero length read or write.	Just reflect this one to DOS.
;
ROWF_No_Translation:
	call	DOSMGR_Reflect_Int_21h
	popad
	ret

EndProc DOSMGR_Read_Or_Write_File


;******************************************************************************
;
;   DOSMGR_Read_Write_Block
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Client's original EAX
;	EBX = Current VM handle
;	ECX = Number of bytes to read
;	EBP -> Client register structure
;	FS:ESI -> Buffer to read/write
;
;   EXIT:
;	If carry set then
;	    Error during read/wrie
;	else
;	    ECX = Actual number of bytes read/written
;	    ESI points past amount read/written
;
;   USES:
;	Flags, ECX
;
;==============================================================================

BeginProc DOSMGR_Read_Write_Block

	push	edi
	bt	eax, 8
	cmc					; Carry set if WRITE
	VxDcall V86MMGR_Allocate_Buffer
	mov	[ebp.Client_ECX], ecx
	mov	[ebp.Client_DX], di
	shr	edi, 16
	xchg	[ebp.Client_Alt_DS], di 	; Get old/Set new DS
	mov	[ebp.Client_EAX], eax
	call	DOSMGR_Reflect_Int_21h
	mov	[ebp.Client_Alt_DS], di 	; Restore original V86 DS

	TestMem [ebp.Client_Flags], CF_Mask
	jnz	SHORT DOSMGR_RWB_Error_IO
	cmp	[ebp.Client_AX], cx		; Q: Full I/O completed?
	jne	SHORT DOSMGR_RWB_Not_Full_IO	;    N: Handle short read

	bt	eax, 8				; Carry set if READ
DOSMGR_RWB_Free_Buff:
	VxDcall V86MMGR_Free_Buffer
	bt	[ebp.Client_Flags], CF_Bit
	jc	SHORT RWB_Exit
	movzx	ecx, [ebp.Client_AX]
	add	esi, ecx
	clc
RWB_Exit:
	pop	edi
	ret


DOSMGR_RWB_Error_IO:
	clc					; Don't copy to user buffer
	jmp	DOSMGR_RWB_Free_Buff


DOSMGR_RWB_Not_Full_IO:
	bt	eax, 8				; Q: Is this a read
	jnc	SHORT DOSMGR_RWB_Free_Buff	;    N: Free full buff

	push	eax
	movzx	eax, [ebp.Client_AX]		; EAX = Number of bytes read
	test	eax, eax			; Q: Any data read?
	jz	SHORT DOSMGR_RWB_Free_And_Dont_Copy ; N: Just free the buffer
	push	ecx
	mov	ecx, eax
	stc
	VxDcall V86MMGR_Free_Buffer
	pop	ecx
	sub	ecx, eax
DOSMGR_RWB_Free_And_Dont_Copy:
	pop	eax
	clc
	jmp	DOSMGR_RWB_Free_Buff

EndProc DOSMGR_Read_Write_Block


;******************************************************************************
;
;   DOSMGR_IOCTL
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

VxD_DATA_SEG


IOCTL_Map_Table LABEL DWORD
	dd	OFFSET32 No_Translation_API	  ; 00 - Get Device Data
	dd	OFFSET32 No_Translation_API	  ; 01 - Set Device Data
	dd	OFFSET32 IOCTL_Control_Data	  ; 02 - Receive Ctrl Chr Data
	dd	OFFSET32 IOCTL_Control_Data	  ; 03 - Send Ctrl Chr Data
	dd	OFFSET32 Map_DS_DX_Len_CX	  ; 04 - Receive Ctrl Block Data
	dd	OFFSET32 Map_DS_DX_Len_CX	  ; 05 - Send Ctrl Block Data
	dd	OFFSET32 No_Translation_API	  ; 06 - Check Input Status
	dd	OFFSET32 No_Translation_API	  ; 07 - Check Output Status
	dd	OFFSET32 No_Translation_API	  ; 08 - Check Block Dev Removable
	dd	OFFSET32 No_Translation_API	  ; 09 - Check Block Dev Remote
	dd	OFFSET32 No_Translation_API	  ; 0A - Check if Handle Remote
	dd	OFFSET32 No_Translation_API	  ; 0B - Change sharing retry cnt
	dd	OFFSET32 IOCTL_Map_2_Bytes	  ; 0C - MAP DS:DX LENGTH 2!
	dd	OFFSET32 IOCTL_Block_Devs	  ; 0D - Generic IOCTL to blk dev
	dd	OFFSET32 No_Translation_API	  ; 0E - Get Logical Drive Map
	dd	OFFSET32 No_Translation_API	  ; 0F - Set Logical Drive Map


VxD_DATA_ENDS


BeginProc DOSMGR_IOCTL, PUBLIC

	movzx	edx, [ebp.Client_AL]
	cmp	edx, 0Fh
	ja	SHORT IOCTL_Not_Working
	mov	edx, IOCTL_Map_Table[edx*4]
IOCTL_Xlat_API:
	VxDjmp	V86MMGR_Xlat_API

IOCTL_Not_Working:
	Debug_Out "IOCTL DOS CALL NOT SUPPORTED!"
	mov	edx, OFFSET32 NOT_WORKING_API
	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_IOCTL


;******************************************************************************
;
;   DOSMGR_IOCTL_Control_Data
;
;   DESCRIPTION:
;	IOCTL call, subfunctions 02h and 03h : Receive and Send Control
;	Data from Character Device
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_IOCTL_Control_Data

	mov	ax, [ebp.Client_DS]  		; Selector of data buffer
	mov	edx, [ebp.Client_EDX]		; Offset of data buffer
	call	DOSMGR_Get_Sel_Base		; Q: buffer in V86 memory ?
	jnc	SHORT IOCTL_CD_Must_Buffer	;    N: use our own buffer
						;    Y: pass it to DOS:
;
; Buffer in first meg, we can use it directly. First, we must lock the memory
;
	mov	esi, eax
	mov	ecx, [ebp.Client_ECX]		; # of bytes (assume 32-bit)
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask ; Q: 32-bit ?
	jnz	SHORT IOCTL_CD_32_Bit		;          Y: # bytes correct
	movzx	ecx, cx				;          N: kill high-word

IOCTL_CD_32_Bit:

; Compute number of pages to lock
	dec	ecx
	and	eax, 0FFFh
	add	ecx, eax
	shr	ecx, 12
	inc	ecx
	mov	eax, esi
	shr	eax, 12

	push	0				; Push params for lock ...
	push	ecx				; ... and also unlock
	push	eax

	VMMcall _LinPageLock			; Lock the memory
	test	eax, eax			; Q: Did we lock it?
	jnz	SHORT IOCTL_CD_Memory_Locked	;    Y: Good -- Read/write now
	add	esp, 3*4			;    N: must use buffer then
	jmp	SHORT IOCTL_CD_Must_Buffer

IOCTL_CD_Memory_Locked:
	mov	ecx, [ebp.Client_ECX]		; save this
	shl	esi, 12
	shr	si, 12
	xchg	[ebp.Client_DX], si		; real-mode offset
	ror	esi, 16
	xchg	[ebp.Client_Alt_DS], si		; real-mode segment (save old)
	
	call	DOSMGR_Reflect_Int_21h

	mov	[ebp.Client_Alt_DS], si 	; restore
	shr	esi, 16
	mov	[ebp.Client_DX], si
	mov	[ebp.Client_ECX], ecx		; restore

;
;   Parameters to _LinPageUnlock are already pushed on the stack.
;
	VMMcall _LinPageUnlock
	add	esp, 3*4

	ret


IOCTL_CD_Must_Buffer:
	mov	edx, OFFSET32 MAP_DS_DX_Len_CX
	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_IOCTL_Control_Data




;******************************************************************************
;
;   DOSMGR_IOCTL_Blk_Dev
;
;   DESCRIPTION:
;	Support for IOCTL Block Device calls:
;	    int 21h
;	    function 44H
;	    subfunction 0Dh
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_IOCTL_Blk_Dev

	cmp	[ebp.Client_CL], 40h
	jb	IOCTL_Not_Working
	je	SHORT IOCTL_BD_Set_Dev_Params

	cmp	[ebp.Client_CL], 42h
	jb	SHORT DOSMGR_IOCTL_RW_Track
	je	SHORT IOCTL_BD_Format_Verify

	cmp	[ebp.Client_CL], 60h
	jb	IOCTL_Not_Working		; Nothing between 42h and 60h
	je	SHORT IOCTL_BD_Get_Dev_Params

	cmp	[ebp.Client_CL], 62h
	jb	SHORT DOSMGR_IOCTL_RW_Track
	je	SHORT IOCTL_BD_Format_Verify

	cmp	[ebp.Client_CL], 68h
	je	SHORT IOCTL_BD_Media_Sense

	jmp	IOCTL_Not_Working

IOCTL_BD_Get_Dev_Params:
	mov	edx, OFFSET32 IOCTL_Get_Dev_Param
	jmp	SHORT IOCTL_BD_Get_Set_Dev

IOCTL_BD_Set_Dev_Params:
	mov	edx, OFFSET32 IOCTL_Set_Dev_Param
IOCTL_BD_Get_Set_Dev:
	VxDcall V86MMGR_Xlat_API
	CallRet DOSMGR_Update_Disk_Info_Cache

IOCTL_BD_Format_Verify:
	mov	edx, OFFSET32 IOCTL_Format_Verify
	VxDjmp	V86MMGR_Xlat_API

IOCTL_BD_Media_Sense:
	mov	edx, OFFSET32 IOCTL_Map_4_Bytes
	VxDjmp	V86MMGR_Xlat_API

EndProc DOSMGR_IOCTL_Blk_Dev



;******************************************************************************
;
;   DOSMGR_IOCTL_Calc_ParamSize
;
;   DESCRIPTION:
;
;   ENTRY:
;	fs:esi points to the parameter block
;
;   EXIT:
;	ecx is the # of bytes to map
;
;   USES:
;
;==============================================================================

BeginProc DOSMGR_IOCTL_Calc_ParamSize

	Begin_Touch_1st_Meg
	movzx	ecx, WORD PTR fs:[esi+26h]
	End_Touch_1st_Meg
	shl	ecx, 2				; * 4
	add	ecx, 28h			; length of buffer before
	ret

EndProc	DOSMGR_IOCTL_Calc_ParamSize



;******************************************************************************
;
;   DOSMGR_IOCTL_RW_Track
;
;   DESCRIPTION:
;	See DOS documentation for Parameter Block structure.
;	Now note that this structure applies to 16-bit apps.
;	For 32-bit app, the last field (32-bit pointer to transfer buffer)
;	is CHANGED TO:
;		an FWORD pointer, ie:
;		32-bit offset, 16-bit segment (in that order!)
;
;   ENTRY:
;	EBP -> client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================


BeginProc DOSMGR_IOCTL_RW_Track, PUBLIC

	push	fs
	push	[ebp.Client_EDX]
	push	DWORD PTR [ebp.Client_Alt_DS]

	movzx	edx, [ebp.Client_BL]	; drive number, 1-based
	call	DOSMGR_Get_Disk_Info
	jc	IOCTL_RW_Info_Error

	push	eax			; save max # of sectors
	push	edx			; save number of heads
	push	ecx			; save sector size

	mov	ax, (Client_DS * 100h) + Client_DX
	VxDcall V86MMGR_Load_Client_Ptr

	mov	ecx, 13			; size of param block
	stc
	VxDcall V86MMGR_Allocate_Buffer
	jc	IOCTL_RW_Allo_Error

	mov	[ebp.Client_DX], di
	movzx	edx, di
	shr	edi, 16
	mov	[ebp.Client_Alt_DS], di
	shl	edi, 4
	add	edi, edx		; EDI -> param block in V86 memory

	movzx	eax, WORD PTR [edi+7]	; Get number of sectors
	mul	DWORD PTR [esp]	     	; sector size on stack
	mov	ecx, eax	     	; ECX = number of bytes

	Begin_Touch_1st_Meg
	testmem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT IOCTL_RW_32_Bit

	movzx	edx, WORD PTR fs:[esi+9]	; Offset of transfer buffer
	mov	ax, WORD PTR fs:[esi+11]	; Segment of transfer buffer
	jmp	SHORT IOCTL_RW_Get_Sel_Base

IOCTL_RW_32_Bit:
	mov	edx, DWORD PTR fs:[esi+9]	; 32-bit Offset first...
	mov	ax, WORD PTR fs:[esi+13]	; ...then 16-bit segment

IOCTL_RW_Get_Sel_Base:
	End_Touch_1st_Meg
	call	DOSMGR_Get_Sel_Base
	mov	esi, eax			; ESI -> transfer buffer
	jnc	SHORT IOCTL_RW_Must_Buffer	; Buffer not in first Meg
;
; Buffer in first meg, we can use it directly. First, we must lock the memory
;

	push	eax
	push	ecx				; save, in case lock fails

; Compute number of pages to lock
	dec	ecx
	and	eax, 0FFFh
	add	ecx, eax
	shr	ecx, 12
	inc	ecx
	mov	eax, esi
	shr	eax, 12

	push	0				; Push params for lock ...
	push	ecx				; ... and also unlock
	push	eax

	VMMcall _LinPageLock			; Lock the memory
	test	eax, eax			; Q: Did we lock it?
	jnz	SHORT IOCTL_RW_Memory_Locked	;    Y: Good -- Read/write now
	add	esp, 3*4
	pop	ecx				; restore number of bytes
	pop	eax				; restore lin addr of buff.
	jmp	SHORT IOCTL_RW_Must_Buffer

IOCTL_RW_Memory_Locked:
	shl	esi, 12
	shr	si, 12
	mov	[edi+9], si			; real-mode offset
	shr	esi, 16
	mov	[edi+11], si			; real-mode segment
	
	call	DOSMGR_Reflect_Int_21h

;
;   Parameters to _LinPageUnlock are already pushed on the stack.
;
	VMMcall _LinPageUnlock
	add	esp, 5*4
	jmp	SHORT IOCTL_RW_Exit


IOCTL_RW_Must_Buffer:
;
; Find out how much buffer space we can use
;
	mov	ax, ds
	mov	fs, ax

	VxDcall V86MMGR_Get_Xlat_Buff_State
	mov	eax, ecx			; EAX = total bytes free
	xor	edx, edx
	div	DWORD PTR [esp]			; bytes per sector on stack
	movzx	ecx, WORD PTR [edi+7]  		; total requested transfer
	
IOCTL_RW_Loop:
	mov	edx, ecx		; Assume we can transfer all remaining
	cmp	ecx, eax 		; Q: can we transfer all ?
	jbe	SHORT IOCTL_RW_Do_Xfer	;    Y: go ahead and transfer
	mov	edx, eax		;    N: Xfer maximum possible

IOCTL_RW_Do_Xfer:
	call	IOCTL_RW_Read_Or_Write
	jc	SHORT IOCTL_RW_Exit
	sub	ecx, edx		; Update # of sectors read
	jz	SHORT IOCTL_RW_Exit	; ...no sectors left --> DONE
	add	[edi+5], dx		; Increment sector number
IOCTL_RW_Check_Sector:
	movzx	edx, WORD PTR [edi+5]
	sub	edx, [esp+8]		; Q: are we past max sector # ?
	jb	SHORT IOCTL_RW_Loop	;    N: transfer next chunk
	mov	[edi+5], dx		;    Y: reduce modulo Max-sector-#
	inc	WORD PTR [edi+1]     	; Step to next head
	mov	edx, [esp+4]		; Max head #
	cmp	[edi+1], dx		; Q: are we past max head # ?
	jb	SHORT IOCTL_RW_Check_Sector ; N: go back, check sector number
	mov	WORD PTR [edi+1], 0	;     Y: reset head to 0
	inc	WORD PTR [edi+3]	; Step to next cylinder
	jmp	SHORT IOCTL_RW_Check_Sector


IOCTL_RW_Exit:
	mov	ecx, 13
	clc				; do NOT copy anything back
	VxDcall V86MMGR_Free_Buffer	; free param block xlat buffer

	add	esp, 3*4		; drive parameters were on stack
	pop	DWORD PTR [ebp.Client_Alt_DS]
	pop	[ebp.Client_EDX]
	pop	fs

	ret

IOCTL_RW_Allo_Error:
	add	esp, 3*4
IOCTL_RW_Info_Error:
	pop	DWORD PTR [ebp.Client_Alt_DS]
	pop	[ebp.Client_EDX]
	pop	fs

	mov	[ebp.Client_AX], 02	; Invalid drive (!)
	setflag [ebp.Client_Flags], CF_Mask

	ret

EndProc	DOSMGR_IOCTL_RW_Track



;******************************************************************************
;
;   IOCTL_RW_Read_Or_Write
;
;   DESCRIPTION:
;	Performs the actual read/write of a chunk of sectors.
;	The routine allocates all required V86 memory, and frees it.
;
;   ENTRY:
;	fs:esi -> transfer buffer
;	EDI -> param block
;	EBP -> Client Structure
;	EDX = number of sectors to transfer
;	[ESP+4] = sector size in bytes
;
;   EXIT:
;	if carry clear, no error:
;	    fs:esi points past transfered bytes
;	else error:
;	    Client_AX = error code
;	    Client_Flags: Carry bit set
;
;   USES:
;
;==============================================================================

BeginProc IOCTL_RW_Read_Or_Write

	push	eax
	push	ecx

	push	[ebp.Client_EAX]	; we may want to restore this later

	mov	[edi+7], edx		; # sectors to transfer

	mov	eax, edx
	push	edx			; save: it will be affected by mul
	mul	DWORD PTR [esp+20]	; [esp+20] = # of bytes per sector
	pop	edx			; restore this
	mov	ecx, eax		; ECX = # of bytes to transfer

	push	edi
	bt	[ebp.Client_ECX], 5	; bit set if read (so now carry set)
	cmc				; carry set if write
	VxDcall V86MMGR_Allocate_Buffer
	jc	SHORT IOCTL_RWROR_Error

	mov	eax, edi		; save seg:offset of V86 buffer
	pop	edi			; restore ptr to param block
	mov	[edi+9], eax		; give DOS a ptr to V86 memory

	VMMcall Begin_Nest_V86_Exec
	mov	eax, 21h
	VMMcall Exec_Int
	VMMcall End_Nest_Exec

	bt	[ebp.Client_ECX], 5	; carry set if read
	VxDcall V86MMGR_Free_Buffer

	add	esi, ecx

IOCTL_RWROR_Exit:

	bt	[ebp.Client_FLAGS], CF_Bit	; carry set if error
	jc	SHORT IOCTL_Exit_Dont_Restore
	pop	[ebp.Client_EAX]		; restore Client EAX
	jmp	SHORT IOCTL_Exit_Pop_Others
IOCTL_Exit_Dont_Restore:
	add	esp, 4				; don't restore client EAX
						; (it contains error code)
IOCTL_Exit_Pop_Others:
	pop	ecx
	pop	eax
	ret
	
IOCTL_RWROR_Error:
	pop	edi
	setflag [ebp.Client_FLAGS], CF_Mask
	mov	[ebp.Client_AX], 2		; Invalid drive (!)
	jmp	SHORT IOCTL_RWROR_Exit
	

EndProc IOCTL_RW_Read_Or_Write

VxD_CODE_ENDS

	END
