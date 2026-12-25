ALLASYNC EQU 1
ADJUSTPRI EQU 0
SIGNON EQU 0
PAGE 58,132
;******************************************************************************
TITLE DECNB.ASM - Virtual Network BIOS Device
;*****************************************************************************
;*                                                                           *
;*  (C) Copyright MICROSOFT Corp., 1989                                      *
;*  Copyright (c) 1990,1991                                                  *
;*  by DIGITAL Equipment Corporation, Maynard, Mass.  All Rights Reserved.   *
;*                                                                           *
;*  This software is furnished under a license and may be used and  copied   *
;*  only  in  accordance  with  the  terms  of  such  license and with the   *
;*  inclusion of the above copyright notice.  This software or  any  other   *
;*  copies  thereof may not be provided or otherwise made available to any   *
;*  other person.  No title to and ownership of  the  software  is  hereby   *
;*  transferred.                                                             *
;*                                                                           *
;*  The information in this software is subject to change  without  notice   *
;*  and  should  not  be  construed  as  a commitment by DIGITAL Equipment   *
;*  Corporation.                                                             *
;*                                                                           *
;*  DIGITAL assumes no responsibility for the use or  reliability  of  its   *
;*  software on equipment which is not supplied by DIGITAL.                  *
;*                                                                           *
;*  This software module is a derivative of a module from Microsoft          *
;*  Corporation's VNETBIOS sources.                                          *
;*****************************************************************************
;==============================================================================
;
;   This virtual device serves two purposes:  It buffers asynchronous
;   network requests and translates netbios calls for protected mode apps
;
;------------------------------------------------------------------------------

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE DOSMGR.Inc
	INCLUDE NBLocal.Inc
	INCLUDE Int2FAPI.Inc
	INCLUDE V86MMGR.Inc
	INCLUDE SYSINFO.Inc
	INCLUDE VDMAD.InC
	INCLUDE SHELL.Inc
	.LIST

	Create_VNetBIOS_Service_Table EQU True

	INCLUDE VNETBIOS.Inc

;------------------------------------------------------------------------------


	PUBLIC	VN_CB_Offset

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device DECNB, 3, 0, VNETBIOS_Control, VNETBIOS_Device_ID, \
		       VNETBIOS_Init_Order

;******************************************************************************
;				E Q U A T E S
;******************************************************************************


VxD_ICODE_SEG
	EXTRN	NetBuff_Init_Complete:NEAR
VxD_ICODE_ENDS


VxD_CODE_SEG
	EXTRN	NetBuff_Map_Buffer:NEAR
	EXTRN	NetBuff_Release_Buffer:NEAR
	EXTRN	NetBuff_Alloc_HCB:NEAR
	EXTRN	NetBuff_Free_HCB:NEAR
IFDEF DEBUG
	EXTRN	VNETBIOS_Dump_Debug:NEAR
ENDIF
VxD_CODE_ENDS

VxD_IDATA_SEG
	EXTRN	DMA_Net_String:BYTE
	EXTRN	Min_Net_Buf_Str:BYTE
	EXTRN	Token_Ring_Search_Str:BYTE
	EXTRN	Time_Out_Str:BYTE
	EXTRN	Map_Non_Buff_Str:BYTE
        EXTRN   Make_Sync_Async_Str:BYTE
VxD_IDATA_ENDS

VxD_DATA_SEG
	EXTRN	HCB_Segment:WORD
	EXTRN	VNETBIOS_Cant_Nuke_VM:BYTE
	EXTRN	VNETBIOS_Stupid_User:BYTE
	EXTRN	VNETBIOS_Big_Huge_Error:BYTE
	EXTRN	VNETBIOS_Min_Buff_Size:WORD
	EXTRN	VNETBIOS_Insuff_Buff_Msg:BYTE
	EXTRN	VNETBIOS_Hang_Err_Msg:BYTE
VxD_DATA_ENDS


;******************************************************************************


VxD_DATA_SEG

VN_CB_Offset		dd	?
VN_Free_Hook_List	dd	0
VN_Post_Hook_CSIP	dd	?
VN_Exit_Msg		dd	?

VN_Orig_PM_2A_Seg	dd	0
VN_Orig_PM_2A_Off	dd	0

VN_Crit_Time_Out	dd	5000
VN_Time_Out_Handle	dd	?
VN_Crit_VM_Handle	dd	?
VN_Crit_Count		dd	0
VN_FirstV86Addr         dd      0

VN_Unknown		EQU	00h
VN_No_Map		EQU	04h
VN_Map_In		EQU	08h
VN_Map_Out		EQU	0Ch
VN_Map_In_Out		EQU	10h
VN_Chain_Send		EQU	14h
VN_Cancel		EQU	18h
VN_Buffer_In		EQU	1Ch
VN_Buffer_Out		EQU	20h
VN_Buffer_In_Out	EQU	24h

;
;   Table of pointers to mapping procedures.
;
VN_Map_Proc_Table LABEL DWORD
	dd	OFFSET32 VNETBIOS_Unknown
	dd	OFFSET32 VNETBIOS_No_Map
	dd	OFFSET32 VNETBIOS_Map_In
	dd	OFFSET32 VNETBIOS_Map_Out
	dd	OFFSET32 VNETBIOS_Map_In_Out
	dd	OFFSET32 VNETBIOS_Chain_Send
	dd	OFFSET32 VNETBIOS_Cancel
	dd	OFFSET32 VNETBIOS_Buffer_In
	dd	OFFSET32 VNETBIOS_Buffer_Out
	dd	OFFSET32 VNETBIOS_Buffer_In_Out

VN_API_Def_Table LABEL BYTE
	db	VN_Unknown			; 00h - Probably 802.2 command
	db	VN_Unknown			; 01h - Probably 802.2 command
	db	VN_Unknown			; 02h - Probably 802.2 command
	db	VN_Unknown			; 03h - Probably 802.2 command
	db	VN_Unknown			; 04h - Probably 802.2 command
	db	VN_Unknown			; 05h - Probably 802.2 command
	db	VN_Unknown			; 06h - Probably 802.2 command
	db	VN_Unknown			; 07h - Probably 802.2 command
	db	VN_Unknown			; 08h - Probably 802.2 command
	db	VN_Unknown			; 09h - Probably 802.2 command
	db	VN_Unknown			; 0Ah - Probably 802.2 command
	db	VN_Unknown			; 0Bh - Probably 802.2 command
	db	VN_Unknown			; 0Ch - Probably 802.2 command
	db	VN_Unknown			; 0Dh - Probably 802.2 command
	db	VN_Unknown			; 0Eh - Probably 802.2 command
	db	VN_Unknown			; 0Fh - Probably 802.2 command
	db	VN_No_Map			; 10h - Call
	db	VN_No_Map			; 11h - Listen
	db	VN_No_Map			; 12h - Hang up
	db	VN_Unknown			; 13h -
	db	VN_Buffer_In			; 14h - Send
	db	VN_Buffer_Out			; 15h - Receive
	db	VN_Buffer_Out			; 16h - Receive any
	db	VN_Chain_Send			; 17h - Chain send
	db	VN_Unknown			; 18h -
	db	VN_Unknown			; 19h -
	db	VN_Unknown			; 1Ah -
	db	VN_Unknown			; 1Bh -
	db	VN_Unknown			; 1Ch -
	db	VN_Unknown			; 1Dh -
	db	VN_Unknown			; 1Eh -
	db	VN_Unknown			; 1Fh -
	db	VN_Buffer_In			; 20h - Send datagram
	db	VN_Buffer_Out			; 21h - Receive datagram
	db	VN_Buffer_In			; 22h - Send broadcast datagram
	db	VN_Buffer_Out			; 23h - Receive broadcast dgram
	db	VN_Unknown			; 24h -
	db	VN_Unknown			; 25h -
	db	VN_Unknown			; 26h -
	db	VN_Unknown			; 27h -
	db	VN_Unknown			; 28h -
	db	VN_Unknown			; 29h -
	db	VN_Unknown			; 2Ah -
	db	VN_Unknown			; 2Bh -
	db	VN_Unknown			; 2Ch -
	db	VN_Unknown			; 2Dh -
	db	VN_Unknown			; 2Eh -
	db	VN_Unknown			; 2Fh -
	db	VN_No_Map			; 30h - Add name
	db	VN_No_Map			; 31h - Delete name
	db	VN_No_Map			; 32h - Reset
	db	VN_Map_Out			; 33h - Adapter status
	db	VN_Map_Out			; 34h - Session status
	db	VN_Cancel			; 35h - Cancel
	db	VN_No_Map			; 36h - Add group name
	db	VN_Unknown			; 37h -
	db	VN_Unknown			; 38h -
	db	VN_Unknown			; 39h -
	db	VN_Unknown			; 3Ah -
	db	VN_Unknown			; 3Bh -
	db	VN_Unknown			; 3Ch -
	db	VN_Unknown			; 3Dh -
	db	VN_Unknown			; 3Eh -
	db	VN_Unknown			; 3Fh -
	db	VN_Unknown			; 40h -
	db	VN_Unknown			; 41h -
	db	VN_Unknown			; 42h -
	db	VN_Unknown			; 43h -
	db	VN_Unknown			; 44h -
	db	VN_Unknown			; 45h -
	db	VN_Unknown			; 46h -
	db	VN_Unknown			; 47h -
	db	VN_Unknown			; 48h -
	db	VN_Unknown			; 49h -
	db	VN_Unknown			; 4Ah -
	db	VN_Unknown			; 4Bh -
	db	VN_Unknown			; 4Ch -
	db	VN_Unknown			; 4Dh -
	db	VN_Unknown			; 4Eh -
	db	VN_Unknown			; 4Fh -
	db	VN_Unknown			; 50h -
	db	VN_Unknown			; 51h -
	db	VN_Unknown			; 52h -
	db	VN_Unknown			; 53h -
	db	VN_Unknown			; 54h -
	db	VN_Unknown			; 55h -
	db	VN_Unknown			; 56h -
	db	VN_Unknown			; 57h -
	db	VN_Unknown			; 58h -
	db	VN_Unknown			; 59h -
	db	VN_Unknown			; 5Ah -
	db	VN_Unknown			; 5Bh -
	db	VN_Unknown			; 5Ch -
	db	VN_Unknown			; 5Dh -
	db	VN_Unknown			; 5Eh -
	db	VN_Unknown			; 5Fh -
	db	VN_Unknown			; 60h -
	db	VN_Unknown			; 61h -
	db	VN_Unknown			; 62h -
	db	VN_Unknown			; 63h -
	db	VN_Unknown			; 64h -
	db	VN_Unknown			; 65h -
	db	VN_Unknown			; 66h -
	db	VN_Unknown			; 67h -
	db	VN_Unknown			; 68h -
	db	VN_Unknown			; 69h -
	db	VN_Unknown			; 6Ah -
	db	VN_Unknown			; 6Bh -
	db	VN_Unknown			; 6Ch -
	db	VN_Unknown			; 6Dh -
	db	VN_Unknown			; 6Eh -
	db	VN_Unknown			; 6Fh -
	db	VN_No_Map			; 70h - Unlink
	db	VN_Unknown			; 71h -
	db	VN_No_Map			; 72h - Ungerman Bass Register
	db	VN_Buffer_In			; 73h - Ungerman Bass SendNmc
	db	VN_No_Map			; 74h - Ungerman Bass Callniu
	db	VN_No_Map			; 75h - Ungerman Bass Calladdr
	db	VN_No_Map			; 76h - Ungerman Bass Listenaddr
	db	VN_Buffer_In			; 77h - Ungerman Bass SendPkt
	db	VN_Buffer_Out			; 78h - Ungerman Bass RcvPkt
	db	VN_Buffer_In			; 79h - Ungerman Bass SendAttn
	db	VN_Buffer_Out			; 7Ah - Ungerman Bass RcvAttn
	db	VN_Buffer_Out			; 7Bh - Ungerman Bass Listenniu
	db	VN_Buffer_Out			; 7Ch - Ungerman Bass RcvRaw
	db	VN_Buffer_In			; 7Dh - Ungerman Bass SendNmc2
	db	VN_Unknown			; 7Eh -
	db	VN_No_Map			; 7Fh - Install check

;
;   This variable is only used if we can not satisfy a network request because
;   we are out of buffer space.  It is used to inform the user of a minimum
;   required network buffer configuration.  Once the dialogue box is displayed
;   once this variable will be set to 0 so that we will not constantly anoy
;   the user with the same message.
;
VNETBIOS_Req_Buff   db	    ?			; # buffer pages requeste


;
;   If this is true then net requests that can't be buffered will be mapped
;
VN_Crit_If_No_Buff  db	    False

;
;   If this is true, make all asynchronous requests asynchronous so we
;   never block (unless the above flag makes us block for a time)
;

VN_Make_Sync_Async  db      1

VN_SYSVM            dd      ?
VxD_DATA_ENDS


;******************************************************************************
;		    I N I T I A L I Z A T I O N   C O D E
;******************************************************************************



VxD_ICODE_SEG


;******************************************************************************
;
;   VNETBIOS_Sys_Critical_Init
;
;   DESCRIPTION:
;	The real mode portion of this device has already determined that
;	NetBIOS is present on this machine.  This code allocates a DMA
;	buffer on Micro Channel machines (32K default) and hooks the
;	protected mode Int 2Ah and 5Ch vectors.  Note that it will NEVER
;	chain to any other Int 5Ch protected mode hook since this code
;	expects to translate all NetBIOS calls to V86 mode.  Therefore, if
;	other devices want to hook the 5Ch vector, they should do so after
;	Sys_Critical_Init (Device_Init is a good time).
;
;   ENTRY:
;	EBX = System VM Handle
;
;   EXIT:
;	Carry clear (can not fail)
;
;   USES:
;	EAX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc VNETBIOS_Sys_Critical_Init

	VMMcall Get_Machine_Info

	xor	eax, eax			; Assume we want 0 K DMA buffer

	test	ebx, GMIF_MCA			; Q: Micro channel?
	jz	SHORT VN_SCI_Test_Ini_File	; If not micro channel skip
	mov	eax, 32 			; else assume 32K DMA buffer

VN_SCI_Test_Ini_File:
	xor	esi, esi
	mov	edi, OFFSET32 DMA_Net_String
	VMMcall Get_Profile_Decimal_int

	add	eax, 3				; Round up to next highest page
	shr	eax, 2				; Convert to 4K pages
	jz	SHORT VH_SCI_Hook_Ints
	xor	ecx, ecx
	VxDCall VDMAD_Reserve_Buffer_Space

;
;   Hook Ints 2Ah and 5Ch in the protected mode interrupt VECTORS.  Note that
;   we will chain on Int 2Ah but if Int 5Ch was ever hooked, the previous
;   hook will be ignored.
;
VH_SCI_Hook_Ints:
	mov	eax, 2Ah
	VMMcall Get_PM_Int_Vector
	mov	[VN_Orig_PM_2A_Seg], ecx
	mov	[VN_Orig_PM_2A_Off], edx
	mov	esi, OFFSET32 VNETBIOS_PM_Int_2Ah
	VMMcall Allocate_PM_Call_Back
	mov	ecx, eax
	movzx	edx, cx
	shr	ecx, 16
	mov	eax, 2Ah
	VMMcall Set_PM_Int_Vector

IFDEF DEBUG
	mov	eax, 5Ch
	VMMcall Get_PM_Int_Vector
	jz	SHORT VN_PM5C_OK
	Debug_Out "WARNING:  VNETBIOS about to hook Int 5Ch which is already hooked -- WONT CHAIN!"
VN_PM5C_OK:
ENDIF
	mov	esi, OFFSET32 VNETBIOS_PM_Int_5Ch
	VMMcall Allocate_PM_Call_Back
	mov	ecx, eax
	movzx	edx, cx
	shr	ecx, 16
	mov	eax, 5Ch
	VMMcall Set_PM_Int_Vector
;
;   Done!  Return with carry clear to indicate success.
;
	clc
	ret

EndProc VNETBIOS_Sys_Critical_Init


;******************************************************************************
;
;   VNETBIOS_Device_Init
;
;   DESCRIPTION:
;	This procedure allocates a control block region for storing per-VM
;	data and queries the real NetBIOS handler for a table of extended
;	NetBIOS commands (see header for details).  It also reserves mapping
;	buffer space from the
;
;   ENTRY:
;	EBX = Current VM Handle
;
;   EXIT:
;	Carry clear to indicate success
;
;   USES:
;
;==============================================================================

BeginProc VNETBIOS_Device_Init

;
;   Detect and exclude Token Ring adapter memory from the V86MMGR's high
;   memory scan if one exists.
;
	call	VNETBIOS_Exclude_Token_Ring
	Assert_Cur_VM_Handle ebx

;
;   Allocate a structure in each VM control block.
;
	VMMCall _Allocate_Device_CB_Area, <<SIZE VNetBIOS_CB_Struc>, 0>
	mov	[VN_CB_Offset], eax

;
;   Request information about network extensions
;
	Push_Client_State
	VMMcall Begin_Nest_V86_Exec		; Only 8086 mode software!
	Assert_Client_Ptr ebp
	mov	[ebp.Client_AX], (W386_Int_Multiplex SHL 8h) + W386_Device_Broadcast
	mov	[ebp.Client_BX], VNETBIOS_Device_ID
	xor	eax, eax
	mov	[ebp.Client_CX], ax
	mov	[ebp.Client_ES], ax
	mov	[ebp.Client_DI], ax
	mov	eax, W386_API_Int
	VMMcall Exec_Int
	mov	ax, [ebp.Client_ES]
	or	ax, [ebp.Client_DI]
	jz	SHORT VNETBIOS_I_Table_Done

	Client_Ptr_Flat esi, es, di
	mov	edi, OFFSET32 VN_API_Def_Table
	mov	ecx, 128/4
	cld
	rep movsd

VNETBIOS_I_Table_Done:
	VMMcall End_Nest_Exec
	Pop_Client_State

	mov	eax, 3*4			; Assume minimum of 3 buffers
	xor	esi, esi			; Windows/386 section
	mov	edi, OFFSET32 Min_Net_Buf_Str	; Look for this string
	VMMcall Get_Profile_Decimal_Int 	; EAX = Minimum network buffs
	add	eax, 3				; Round up to next 4K
	shr	eax, 2				; And convert to pages

	mov	[VNETBIOS_Req_Buff], al 	; Save this so in case we
						; can't satisfy a request we
						; can tell the user a reasonable
						; number to set

	mov	bx, 1				; 1 private buffer (for HCBs)
	mov	bh, al				; BH = Min shared buffers
	mov	cl, 10h 			; but prefer 10h pages
	xor	eax, eax			; No copy buffer needed
	VxDcall V86MMGR_Set_Mapping_Info	; Request the mapping area


;
;   Get handle for system VM
;
        VMMcall Get_Sys_VM_Handle               ; returned in ebx
        mov     [VN_SYSVM], ebx                 ; save it away    

;
;   Get critical section hang time-out value
;
	mov	eax, 5000			; Default to 5 seconds
	mov	ecx, 3				; 3 decimals
	xor	esi, esi			; From [386ENH] section
	mov	edi, OFFSET32 Time_Out_Str	; Find this string
	VMMcall Get_Profile_Fixed_Point 	; Get fixed point integer
	mov	[VN_Crit_Time_Out], eax

;
;   Get flag that allows user to force NetBIOS request that can't be buffered
;   to be forced into a critical section instead of failed.
;
	xor	eax, eax			; Default to false
	xor	esi, esi
	mov	edi, OFFSET32 Map_Non_Buff_Str
	VMMcall Get_Profile_Boolean
	mov	[VN_Crit_If_No_Buff], al

;
;   Get flag to make all synchronous requests asynchronous
;

	mov	eax, 1				; Default to true
	xor	esi, esi
	mov	edi, OFFSET32 Make_Sync_Async_Str
	VMMcall Get_Profile_Boolean
	mov	[VN_Make_Sync_Async], al
;
;   Return with carry clear to indicate success
;
	clc
	ret

EndProc VNETBIOS_Device_Init


;******************************************************************************
;
;   VNETBIOS_Exclude_Token_Ring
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

BeginProc VNETBIOS_Exclude_Token_Ring

	push	ebx

	VMMcall Get_Machine_Info
	test	ebx, GMIF_MCA			; Q: Micro channel?
	jnz	SHORT VN_ETR_Exit		; If micro channel skip

VN_ETR_Test_Ini_File:
	mov	al, 1				; Assume we will do search
	xor	esi, esi			; Use [386ENH] section
	mov	edi, OFFSET32 Token_Ring_Search_Str
	VMMcall Get_Profile_Boolean
	test	eax, eax			; Q: Does user want search?
	jz	SHORT VN_ETR_Exit		;    N: Done!

	push	ebp
	sub	esp, 9*4
	mov	ebp, esp

	VMMcall _Get_Device_V86_Pages_Array, <0, ebp, 0>

	mov	edx, 0A20h
	call	VNETBIOS_Test_Token_Addr
	jc	SHORT VN_ETR_Nope

	mov	edx, 0A24h
	call	VNETBIOS_Test_Token_Addr

VN_ETR_Nope:
	add	esp, 9*4
	pop	ebp

VN_ETR_Exit:
	pop	ebx
	ret

EndProc VNETBIOS_Exclude_Token_Ring


;******************************************************************************
;
;   VNETBIOS_Test_Token_Addr
;
;   DESCRIPTION:
;
;   ENTRY:
;	EDX = Primary Adapter Address (PIO port) for setup read 1
;	EBP -> Device V86 pages array
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VNETBIOS_Test_Token_Addr

	in	al, dx

	mov	esi, eax
	and	esi, 011111100b
	or	esi, 100000000b
	shl	esi, 11
	cmp	esi, 0A0000h
	jb	VN_TTA_Not_Token_Ring
	cmp	esi, 0EFFFFh
	ja	VN_TTA_Not_Token_Ring

;
;   Make sure that the I/O we got wasn't just bus noise.  Read 5 more times.
;
	mov	ah, al
	mov	ecx, 5
VN_TTA_IO_Noise_Loop:
	IO_Delay
	in	al, dx
	cmp	al, ah
	jne	VN_TTA_Not_Token_Ring
	loopd	VN_TTA_IO_Noise_Loop

;
;   OK.  We'll believe it's a token ring so far.  Make sure that the MMIO has
;   not already been excluded.	If it has then we'll just punt.
;
	mov	eax, esi
	shr	eax, 12
	mov	ecx, 2
	call	VNETBIOS_Test_Page_Region
	jc	DEBFAR VN_TTA_Not_Token_Ring

;
;   The 8K of what we think is the MMIO has not been claimed.  Now make sure
;   that it really is a MMIO region.  This test will perform a checksum on
;   the first 31h NIBBLES (silly, but true!) of the Adapter Identification
;   Area.  This is from offset 1F00h - 1F60h in the API.
;
	mov	edi, 1F00h
	xor	eax, eax
VN_TTA_Checksum_Loop:
	mov	ah, BYTE PTR [esi+edi]
	and	ah, 1111b
	add	al, ah
	add	edi, 2
	cmp	edi, 1F60h
	jbe	SHORT VN_TTA_Checksum_Loop
	and	al, 1111b
	jnz	SHORT VN_TTA_Not_Token_Ring

;
;   The checksum worked!  Now we'll get the RAM Relocation Register (RRR)
;   values.  The byte at offset 1E00h defines the page and the byte at
;   1E01h defines the size.
;
	mov	al, BYTE PTR [esi+1E00h]
	and	eax, 11111110b
	cmp	al, 0A0h
	jb	SHORT VN_TTA_Not_Token_Ring
	cmp	al, 0EFh
	ja	SHORT VN_TTA_Not_Token_Ring

	mov	cl, BYTE PTR [esi+1E01h]
	shr	ecx, 2
	and	ecx, 11b
	mov	edi, 2
	shl	edi, cl
	mov	ecx, edi
	push	eax
	push	ecx
	call	VNETBIOS_Test_Page_Region
	pop	ecx
	pop	eax
	jc	SHORT VN_TTA_Not_Token_Ring

;
;   The memory is OK,  Not claimed, in a reasonable area.  We'll assume
;   that this is a token ring adapter and exclude the two memory regions.
;
	Trace_Out "IBM Token Ring Adapter detected.  Excluding memory regions"
	Trace_Out "MMIO located at page #ESI.  #CL pages of shared RAM located at page #AL"

	VMMcall _Assign_Device_V86_Pages, <eax, ecx, 0, 0>
	; Ignore errors -- This call should really never fail

	shr	esi, 12
	VMMcall _Assign_Device_V86_Pages, <esi, 2, 0, 0>
	; Ignore errors here too -- Same reason as above

	clc
	ret

VN_TTA_Not_Token_Ring:
	stc
	ret

EndProc VNETBIOS_Test_Token_Addr


;******************************************************************************
;
;   VNETBIOS_Test_Page_Region
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;	EAX, EDX
;
;==============================================================================

BeginProc VNETBIOS_Test_Page_Region

VNETBIOS_TPR_Loop:
	mov	edx, eax
	push	eax
	and	eax, 1Fh
	shr	edx, 5
	bt	DWORD PTR [ebp+edx], eax
	pop	eax
	jc	SHORT VNETBIOS_TPR_Exit
	inc	eax
	loop	VNETBIOS_TPR_Loop
	clc

VNETBIOS_TPR_Exit:
	ret

EndProc VNETBIOS_Test_Page_Region


;******************************************************************************
;
;   VNETBIOS_Init_Complete
;
;   DESCRIPTION:
;	We have to delay until this point before calling the V86MMGR to
;	allocate mapping regions.  This procedure first calls NetBuff to
;	intialize the free pool of Hook Control Blocks.  If that is successful
;	then we hook the V86 mode 2Ah and 5Ch interrupt chanins and allocate
;	a V86 call-back address to use for hooking POST call-backs.
;
;   ENTRY:
;	EBX = System VM Handle
;
;   EXIT:
;	If carry flag clear then
;	    Successful initialization
;	else
;	    VNETBIOS device could not initialize and we will not receive
;	    any more system control messages.
;
;   USES:
;	All registers and flags
;
;==============================================================================

BeginProc VNETBIOS_Init_Complete

;
;   Allocate the Hook Control Blocks first.
;   NOTE:  This call trashes all regs.
;
	call	NetBuff_Init_Complete		; Q: Everything OK?
	jc	SHORT VN_IC_Exit		;    N: Abort load!

;
;   Hook software interrupts 2Ah and 5Ch to watch network activity
;
	mov	eax, 2Ah
	mov	esi, OFFSET32 VNETBIOS_Int_2Ah
	VMMcall Hook_V86_Int_Chain

	mov	eax, 5Ch
	mov	esi, OFFSET32 VNETBIOS_Hook_NCB
	VMMcall Hook_V86_Int_Chain

;
;   Allocate a call-back CS:IP to hook NCB POST routines
;
	mov	esi, OFFSET32 VNETBIOS_Post_Hook
	VMMcall Allocate_V86_Call_Back
	mov	[VN_Post_Hook_CSIP], eax

	clc					; Carry clear = Success!

VN_IC_Exit:
	ret


EndProc VNETBIOS_Init_Complete


VxD_ICODE_ENDS

;==============================================================================

VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   VNETBIOS_Get_Version
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	AH = Major version number
;	AL = Minor version number
;	EBX = Flags
;	      Bit 0 = 1 if protected mode netbios calls allowed
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc VNETBIOS_Get_Version, Service

	mov	eax, 300h
	mov	ebx, 1
	clc
	ret

EndProc VNETBIOS_Get_Version



;******************************************************************************
;
;   VNETBIOS_Control
;
;   DESCRIPTION:
;	This is the main control procedure for the VNETBIOS device.
;
;   ENTRY:
;	EAX = System control message
;	Other registers may contain parameters.  See DDK for details of each
;	system control call.
;
;   EXIT:
;	Standard system control exit (usually, carry set indicates error)
;
;   USES:
;	See individual procedures for details.
;
;==============================================================================

BeginProc VNETBIOS_Control

	Control_Dispatch Sys_Critical_Init, VNETBIOS_Sys_Critical_Init
	Control_Dispatch Device_Init, VNETBIOS_Device_Init
	Control_Dispatch Init_Complete, VNETBIOS_Init_Complete
	Control_Dispatch VM_Terminate, <SHORT VNETBIOS_VM_Terminate>
	Control_Dispatch Sys_VM_Terminate, <SHORT VNETBIOS_Sys_VM_Terminate>
	Control_Dispatch VM_Not_Executeable, <SHORT VNETBIOS_VM_Not_Exec>
	Control_Dispatch Query_Destroy, VNETBIOS_Query_Destroy
IFDEF DEBUG
	Control_Dispatch Debug_Query, VNETBIOS_Dump_Debug
ENDIF
	clc
	ret

EndProc VNETBIOS_Control

VxD_LOCKED_CODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   VNETBIOS_VM_Terminate
;   VNETBIOS_Sys_VM_Terminate
;   VNETBIOS_VM_Not_Exec
;
;   DESCRIPTION:
;	This procedure attempts to cancel any network requests that are pending
;	for the dead VM.  It will be called from the VM_Terminate, Sys_VM_-
;	Terminate, and VM_Not_Executeable control calls.  Note that when a
;	VM crashes or is terminated by the user we will be forced to cancel
;	pending network requests in a VM other than the one in which they
;	were submitted since we will never get a "VM Terminate" control call.
;
;   ENTRY:
;	EBX = Handle of VM being terminated/destroyed
;
;   EXIT:
;	Carry clear
;
;   USES:
;	All registers and flags
;
;==============================================================================

BeginProc VNETBIOS_VM_Terminate

VNETBIOS_VM_Not_Exec LABEL NEAR
VNETBIOS_Sys_VM_Terminate LABEL NEAR

;
;   Set the "VM Dead" flag so that any future network activity such as POST
;   call-backs received for this VM will be ignored.
;
	mov	edi, [VN_CB_Offset]
	or	[ebx+edi.VN_CB_Flags], VNF_VM_Dead

;
;   Test for any pending network requests.
;
	cmp	[ebx+edi.VN_CB_Hook_List], 0	; Q: Anything happening?
	je	VNETBIOS_VT_Quick_Exit		;    N: Good!


IFDEF DEBUG
    	Debug_Out "Terminating VM #EBX with outstanding NETBIOS requests"
ENDIF

;
;   Set up initial warning message.  This message assumes that we will be
;   able to cancel any NCBs that are pending.  If we can not then we will
;   display a more forceful message.
;
	mov	[VN_Exit_Msg], OFFSET32 VNETBIOS_Stupid_User

;
;   Get a HCB to use to cancel this VM's pending requests.
;
	call	NetBuff_Alloc_HCB		; Q: Any free HCBs?
	jc	VNETBIOS_VT_Cant_Cancel 	;    N: Error!
						;    Y: EAX -> HCB we can use
;
;   Prepare to cancel the network requests by entering nested V86 execution.
;
	Push_Client_State
	VMMcall Begin_Nest_V86_Exec

;
;   Loop to cancel every pending request.
;
VNETBIOS_VT_Cancel_More:
	mov	ecx, [ebx+edi.VN_CB_Hook_List]	; ECX -> HCB to cancel
IFDEF DEBUG
	test	ecx, ecx
	jz	VNETBIOS_VT_Exit
ELSE
	jecxz	VNETBIOS_VT_Exit
ENDIF
	bts	[ecx.HCB_Flags], HF_Canceled_Bit; Q: Already canceled?
	jc	DEBFAR VNETBIOS_VT_Free_It	;    Y: Just free the HCB

	or	[ecx.HCB_Flags], HF_Canceling	; HCB is busy and won't be freed

;
;   Set the client ES:BX to point to our HCB (in EAX) and point the buffer
;   pointer in our HCB to point to the HCB to cancel.
;
	push	edi
	movzx	edi, [HCB_Segment]
	mov	[eax.NCB_Buffer_Seg], di
	mov	[ebp.Client_ES], di
	shl	edi, 4
	push	ecx
	sub	ecx, edi
	mov	[eax.NCB_Buffer_Off], cx
	mov	ecx, eax
	sub	ecx, edi
	mov	[ebp.Client_BX], cx
	pop	ecx
	push	ecx
	mov	cl, [ecx.NCB_Lana_Num]
	mov	[eax.NCB_Lana_Num], cl
	pop	ecx
	pop	edi
	mov	[eax.NCB_Command], Cancel
;
;   Reflect an Int 2Ah or 5Ch to cancel the request.
;
	push	eax
	mov	eax, 5Ch
	test	[ecx.HCB_Flags], HF_From_Int2A
	jz	SHORT VNETBIOS_VT_Cancel_It
	mov	eax, 2Ah
	mov	[ebp.Client_AH], 1
VNETBIOS_VT_Cancel_It:
	VMMcall Exec_Int
	pop	eax

;
;   If the return code is 0 or 24h then we are happy campers.  Otherwise
;   we were unable to cancel the net request and we'll put up a VERY nasty
;   message for the user.
;
	cmp	[ebp.Client_AL], RC_Good
	je	SHORT VNETBIOS_VT_Free_It
	cmp	[ebp.Client_AL], RC_Pending
	je	SHORT VNETBIOS_VT_Free_It

	mov	[VN_Exit_Msg], OFFSET32 VNETBIOS_Big_Huge_Error
	Debug_Out "ERROR:  Could not cancel HCB for dead VM #EBX"

;
;   The HCB in ECX is now dead.  Free the HCB and unmap any buffers.
;
VNETBIOS_VT_Free_It:
	xchg	eax, ecx			; EAX = HCB to free
	call	VNETBIOS_Free_HCB		; Free HCB and buffer space
	mov	eax, ecx			; EAX = HCB used to cancel

	jmp	VNETBIOS_VT_Cancel_More 	; Cancel the rest

;
;   Done!  All HCBs have been freed.  Exit nested execution, restore the
;   client register state, and free the HCB we used to cancel.
;
VNETBIOS_VT_Exit:
	VMMcall End_Nest_Exec
	Pop_Client_State
	call	NetBuff_Free_HCB		; Free HCB in EAX

;
;   Tell the user that he/she has done something very stupid.
;
VNETBIOS_VT_Warn_User:
	mov	eax, MB_OK OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL OR MB_ASAP
	mov	ecx, [VN_Exit_Msg]
	xor	edi, edi
	xor	esi, esi
	VxDcall Shell_Sysmodal_Message

VNETBIOS_VT_Quick_Exit:
	clc
	ret

;
;   Wow!  Danger!  Absolutely NO free HCBs.  Just punt and warn the user.
;   This code frees HCBs without canceling them.
;
VNETBIOS_VT_Cant_Cancel:
	Debug_Out "ERROR:  Unable to cancel outstanding HCBs for VM #EBX"
	mov	[VN_Exit_Msg], OFFSET32 VNETBIOS_Big_Huge_Error
VNETBIOS_VT_Free_Loop:
	mov	eax, [ebx+edi.VN_CB_Hook_List]
	test	eax, eax
	jz	SHORT VNETBIOS_VT_Warn_User
	call	VNETBIOS_Free_HCB
	jmp	VNETBIOS_VT_Free_Loop

EndProc VNETBIOS_VM_Terminate


;******************************************************************************
;
;   VNETBIOS_Query_Destroy
;
;   DESCRIPTION:
;	This procedure is called when the user chooses to close a VM using
;	the Windows Close option (not exiting normally).  If there are any
;	HCB's in use by this VM then the destroy will be failed and a dialogue
;	box will be displayed informing the user that they should exit the
;	VM normally.
;
;   ENTRY:
;	EBX = Handle of VM that is about to be nuked
;
;   EXIT:
;	If carry clear then
;	    OK to nuke the VM
;	else
;	    Can't close VM now -- Dialogue box will be displayed
;
;   USES:
;	EAX, ECX, EDI, ESI, Flags
;
;==============================================================================

BeginProc VNETBIOS_Query_Destroy

	mov	ecx, [VN_CB_Offset]
	cmp	[ebx+ecx.VN_CB_Hook_List], 0	; Q: Any requests?
	je	SHORT VN_QD_OK_To_Nuke		;    N: OK to quit this VM
						;    Y: Tell user "NO!"
	mov	eax, MB_OK OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL
	mov	ecx, OFFSET32 VNETBIOS_Cant_Nuke_VM
	xor	edi, edi			; Standard caption
	xor	esi, esi			; No call back

	VxDcall SHELL_Message

	stc
	ret


VN_QD_OK_To_Nuke:
	clc
	ret

EndProc VNETBIOS_Query_Destroy


;******************************************************************************
;		       I N T E R R U P T   H O O K S
;******************************************************************************

;******************************************************************************
;
;   VNETBIOS_PM_Int_2Ah
;   VNETBIOS_PM_Int_5Ch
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

BeginProc VNETBIOS_PM_Int_2Ah

	mov	eax, 2Ah			; Interrrupt to reflect
	cmp	[ebp.Client_AH], 1		; Q: Special REDIR call
	je	SHORT VNETBIOS_Eat_PM_Int	;    Y: Hook it now
	cmp	[ebp.Client_AH], 4		; Q: Net BIOS command?
	je	SHORT VNETBIOS_Eat_PM_Int	;    Y: Pretend it's a 5Ch

;##############################################################################
;   Check for DEC-specific NETBIOS call        
;##############################################################################

        cmp     [ebp.CLIENT_AH], 0DCh           ; DEC-specific call?
        je      SHORT VNETBIOS_Eat_PM_Int       ; yes, handle it too
        
;##############################################################################
;   End DEC-specific code
;##############################################################################

	mov	ecx, [VN_Orig_PM_2A_Seg]
	mov	edx, [VN_Orig_PM_2A_Off]
	mov	eax, ecx
	or	eax, edx
	jz	SHORT VN_PI2A_Reflect_To_V86
	VMMjmp	Simulate_Far_Jmp

VN_PI2A_Reflect_To_V86:
	VMMcall Simulate_Iret
	VMMcall Begin_Nest_V86_Exec
	mov	eax, 2Ah
	VMMcall Exec_Int
	VMMjmp	End_Nest_Exec

EndProc VNETBIOS_PM_Int_2Ah

;==============================================================================

BeginProc VNETBIOS_PM_Int_5Ch

	mov	eax, 5Ch
VNETBIOS_Eat_PM_Int:
	VMMcall Simulate_Iret
	jmp	HNCB_Hook_Now

EndProc VNETBIOS_PM_Int_5Ch


;******************************************************************************
;
;   VNETBIOS_Int_2Ah
;
;   DESCRIPTION:
;	Since network commands can be executed through Int 2Ah, AH = 1, this
;	procedure will call the Int 5Ch code whenever a NETBIOS command is
;	issued through Int 2Ah.  Note that this makes it necessary for the
;	Int 5Ch layer to test every NCB to see if it has alreay been "hooked".
;
;   ENTRY:
;	EAX = Interrupt #
;	EBX = Current VM handle
;
;   EXIT:
;	Carry always set (reflect to next handler in Int 2Ah chain)
;
;   USES:
;	Same as VNETBIOS_Hook_NCB
;
;==============================================================================

BeginProc VNETBIOS_Int_2Ah, High_Freq

	cmp	[ebp.Client_AH], 1		; Q: Special REDIR call
	je	SHORT VNETBIOS_Hook_NCB 	;    Y: Hook it now
	cmp	[ebp.Client_AH], 4		; Q: Net BIOS command?
	je	SHORT VNETBIOS_Hook_NCB 	;    Y: Pretend it's a 5Ch

;##############################################################################
;   Check for DEC-specific NETBIOS call        
;##############################################################################

        cmp     [ebp.CLIENT_AH], 0DCh           ; DEC-specific call?
        je      SHORT VNETBIOS_Hook_NCB         ; yes, handle it too
        
;##############################################################################
;   End DEC-specific code
;##############################################################################

	stc					;    N: Just reflect interrupt
	ret

EndProc VNETBIOS_Int_2Ah




;******************************************************************************
;
;   VNETBIOS_Hook_NCB
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Interrupt #
;	EBX = Current VM handle
;	EBP -> Client register structure
;	Client_ES:BX -> NCB
;
;   EXIT:
;	CARRY FLAG IS ALWAYS CLEAR EVEN IF CALL FAILS
;	This procedure is used to hook the V86 Int 5Ch chain and it must return
;	with carry clear to indicate that the interrupt has been eaten.
;
;   USES:
;	All registers and flags.
;
;==============================================================================

BeginProc VNETBIOS_Hook_NCB, High_Freq

	Assert_Cur_VM_Handle ebx

	mov	si, [HCB_Segment]
	cmp	[ebp.Client_ES], si
	jne	SHORT HNCB_Not_Hooked
	cmp	[ebp.Client_BX], 1000h
	jae	SHORT HNCB_Not_Hooked

;
;   This interrupt has already been hooked by VNETBIOS.  Just reflect the int.
;
	stc
	ret


HNCB_Not_Hooked:
;
;   Point ESI at the NCB
;
	movzx	esi, [ebp.Client_ES]
	shl	esi, 4
	movzx	ecx, [ebp.Client_BX]
	add	esi, ecx

;##############################################################################
;   If int 2A was entered with AH = DCh, this is a DEC-private function
;   All of these are synchronous and return 'immediately', so all we need
;   is a critical-section call around it.
;##############################################################################

        cmp     [ebp.CLIENT_AH], 0DCh           ; DEC-specific call?
        je      HNCB_Dont_Hook                  ; yes


;##############################################################################
;   End of DEC-specific code
;##############################################################################

;
;   Commands 00h-0Fh are reserved by IBM for the 802.2 layer.  These are
;   not NetBIOS commands!  The only thing we want to do is to enter a
;   critical section around these Int 5Cs.  However, if the net translation
;   table entry for any of these commands is anything other than Unknown
;   then we will continue to map them as we would any other NCB.
;
	movzx	ecx, [esi.NCB_Command]		; ECX = Command byte of NCB
	and	ecx, NOT NoWait 		; Reset high bit
	cmp	ecx, 0Fh			; Q: Is this an 802.2 command?
	ja	SHORT HNCB_Test_Global		;    N: Map it normally
	cmp	[VN_API_Def_Table][ecx], VN_Unknown; Y: Q: Unknown command?
	je	HNCB_Dont_Hook  		;	   Y: Don't hook it

;
;   See if this request is comming from "global" memory.  If it is then
;   don't hook the interrupt.
;
HNCB_Test_Global:
	push	eax
;
;   Compare against FirstV86Page, to protect against QEMM bogosity
;
        mov     eax, [VN_FirstV86Addr]
        or      eax,eax
        jnz     SHORT HNCB_GotFirstV86Addr
        VMMcall _GetFirstV86Page
        shl     eax,12              ; convert to address
        mov     [VN_FirstV86Addr], eax

HNCB_GotFirstV86Addr:
        cmp     esi, eax
        jb      SHORT HNCB_TestGlobal
        cmp     esi, 0A0000H        ; UMB, EMS, or HMA?
        jae     SHORT HNCB_PopJTestCritical ; assume global if so
HNCB_PopJHook_Now:
        pop     eax
        jmp     HNCB_Hook_Now

HNCB_PopJTestCritical:
        pop     eax
        jmp     SHORT HNCB_TestCritical

HNCB_TestGlobal:        
	VMMcall _TestGlobalV86Mem, <esi, <SIZE NCB_Struc>, 0>
	test	eax, eax
	pop	eax
	jz	HNCB_Hook_Now

HNCB_TestCritical:
;
;   The NCB resides in global V86 memory.  If we are in DOS then we will
;   make the potentially dangerous assumption that this call is from the
;   redirector.  This is important since the redir does HUGE receives
;   that we do not want to hook.
;
	VxDcall DOSMGR_Get_DOS_Crit_Status	; Q: Is this from DOS?
	jnz	SHORT HNCB_Dont_Hook		;    Y: No need to hook it

;
;   We're not in DOS so we need to make sure the buffer is in global memory.
;
	movzx	edi, [esi.NCB_Command]		; EDI = Command
	and	edi, NOT NoWait 		; Turn off No Wait bit
	cmp	VN_API_Def_Table[edi],VN_No_Map ; Q: Does this cmd have a buff?
	je	SHORT HNCB_Dont_Hook		;    N: Don't hook it
	cmp	VN_API_Def_Table[edi],VN_Unknown; Q: Do we know about this one?
	jne	SHORT HNCB_Test_Buff_Addr	;    Y: Test buffer address
						;    N: Make our best guess!
	cmp	[esi.NCB_Buffer_Ptr], 0 	; Q: Is the buffer addr 0?
	je	SHORT HNCB_Dont_Hook		;    Y: ASSUME it has no buffer
	cmp	[esi.NCB_Length], 0		; Q: Is the length field 0?
	je	SHORT HNCB_Dont_Hook		;    Y: PROBABLY no buffer
						;    N: Assume it has a buffer
HNCB_Test_Buff_Addr:
	push	eax
	movzx	eax, [esi.NCB_Buffer_Seg]
	shl	eax, 4
	movzx	ecx, [esi.NCB_Buffer_Off]
	add	eax, ecx			; EAX = Linear addr of buffer

        ; extra test to defend against QEMM
        cmp     eax, 0A0000h                    ; above 640k mark?
        jae     SHORT HNCB_TestGlobal_Buffer
        cmp     eax, [VN_FirstV86Addr]
        jae     SHORT HNCB_PopJHook_Now

HNCB_TestGlobal_Buffer:

	movzx	ecx, [esi.NCB_Length]		; ECX = Size of buffer
	VMMcall _TestGlobalV86Mem, <eax, ecx, 0>; Q: Is this global memory?
	test	eax, eax
	pop	eax
	jz	SHORT HNCB_Hook_Now		;    N: Must hook it

;
;   Don't need to hook this interrupt BUT if the VNETBIOS has not entered
;   the critical section for this VM then we need to go into a crit section
;   now.
;
HNCB_Dont_Hook:
	Assert_Cur_VM_Handle ebx
	mov	edi, [VN_CB_Offset]		; Set EDI to control blk offset
	bts	[ebx+edi.VN_CB_Flags], VNF_In_Crit_Bit
	jc	SHORT HNCB_In_Crit_Section
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	xor	eax, eax
	mov	esi, OFFSET32 VNETBIOS_End_Critical
	VMMcall Call_When_VM_Returns
HNCB_In_Crit_Section:
	stc
	ret


;
;   2ND ENTRY POINT!  Jumped to from PM interrupt hooks!
;   At this point, EAX = Interrupt number
;   We must hook this network control block.
;
HNCB_Hook_Now:
	mov	edx, eax			; Save interrupt # in edx
	mov	edi, [VN_CB_Offset]		; Set EDI to control blk offset

	mov	cx, [ebp.Client_ES]
	shl	ecx, 16
	mov	cx, [ebp.Client_BX]		; ECX = NCB's CS:IP

;
;   Debug sanity check.  Scan all the Hook Control Blocks to make sure that
;   we don't have an ACTIVE HCB that points to the same NCB.
;
IFDEF DEBUG
	pushad
	mov	eax, [ebx+edi.VN_CB_Hook_List]
HNCB_Search_Loop:
	test	eax, eax
	jz	SHORT HNCB_Alloc_New
	cmp	[eax.HCB_Real_NCB], ecx
	je	SHORT HNCB_Test_Active
HNCB_Test_Next:
	mov	eax, [eax.HCB_Next]
	jmp	SHORT HNCB_Search_Loop

HNCB_Test_Active:
	test	[eax.HCB_Flags], HF_NCB_Active
	jz	SHORT HNCB_Test_Next
	Debug_Out "ERROR:  Hook control block #EAX active for NCB #ECX which is being re-used"
	jmp	SHORT HNCB_Test_Next

HNCB_Alloc_New:
	popad
ENDIF

;
;   ESI -> Network control block
;
	Client_Ptr_Flat esi, ES, BX

;
;   Make sure it's OK to do HOOKED network activity on this VM.  If the
;   VM is exiting then fail all requests.
;
	test	[ebx+edi.VN_CB_Flags], VNF_VM_Dead
	jnz	HNCB_Failed

;
;   It's OK to do this network request.  Try to allocate a Hook Control Block.
;
	call	NetBuff_Alloc_HCB		; Q: Did we get a HCB?
	jc	HNCB_Failed		;    N: Error

;
;   Initialize lots 'o fields in the Hook Control Block
;
	mov	[eax.HCB_Real_NCB], ecx 	; Save SEG:OFF of real NCB
	xor	ecx, ecx
	mov	[eax.HCB_Buf1_Handle], ecx	; No buffers
	mov	[eax.HCB_Buf2_Handle], ecx
	mov	[eax.HCB_VM_Handle], ebx	; This VM owns HCB
	mov	[eax.HCB_Flags], HF_Wait_For_IRET OR HF_NCB_Active
	mov	[eax.HCB_NCB_Lin_Addr], esi	; Save lin addr
	cmp	edx, 2Ah
	jne	SHORT HNCB_Test_Exec_Mode
	or	[eax.HCB_Flags], HF_From_Int2A
HNCB_Test_Exec_Mode:
	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT HNCB_Add_To_List
	or	[eax.HCB_Flags], HF_From_PM

;
;   Add the HCB to the VM's list.
;
HNCB_Add_To_List:
	mov	ecx, eax			; ECX -> Hook Ctrl Block
	xchg	ecx, [ebx+edi.VN_CB_Hook_List]	; Set new head/Get old head
	mov	[eax.HCB_Next], ecx		; Link HCB into list

;
;   Copy the NCB into the HCB
;
	mov	edi, eax
	cld
	mov	ecx, SIZE NCB_Struc / 4
	rep movsd

IF ALLASYNC
;
;   If NoWait command then hook the POST procedure
;
	test	[eax.NCB_Command], NoWait
        jnz     SHORT HNCB_Setup_Post

        xor     cx,cx
        mov     cl, [VN_Make_Sync_Async]
        jcxz    SHORT HNCB_Map_Call
        cmp     ebx, [VN_SYSVM]                 ; is this the system VM?
        jz      SHORT HNCB_Map_Call             ; yes, don't even try it
;
;   Make this request asynchronous, and make VM wait until completion
;
	or      [eax.HCB_Flags], HF_Suspend_Until_Post
	or	[eax.NCB_Command], NoWait
ELSE        
	test	[eax.NCB_Command], NoWait
	jnz	SHORT HNCB_Map_Call
ENDIF

HNCB_Setup_Post:
	or	[eax.HCB_Flags], HF_Wait_For_POST OR HF_Wait_For_Sim_POST
	mov	ecx, [VN_Post_Hook_CSIP]
	mov	[eax.NCB_POST_Ptr], ecx

;
;   Okie Dokie, do the call now.  At this point EDX = # of int to reflect
;   EBX = Cur_VM_Handle, and  EAX -> HCB.
;
HNCB_Map_Call:
	movzx	edi, [eax.NCB_Command]
	and	edi, NOT NoWait

;##############################################################################
;   Check for DEC-specific call
;##############################################################################

        cmp     [ebp.CLIENT_AH], 0DCh           ; DEC-specific call?
        jne     SHORT HNCB_Standard_Call        ; no

        call    VNETBIOS_Map_DSCB               ; call our special routine
        clc
        ret

HNCB_Standard_Call:
;##############################################################################
;   End DEC-specific code
;##############################################################################

	movzx	edi, VN_API_Def_Table[edi]
	call	VN_Map_Proc_Table[edi]

HNCB_Abort:
	clc
	ret


;
;   Fail this call.  Either we could not allocate a HCB or the VM is about
;   to exit and we can't allow any more net requests.  It is assumed at this
;   point the ESI -> real NCB.
;
HNCB_Failed:
	mov	al, RC_Max_Cmd			; "Too many commands" error
	mov	[esi.NCB_RetCode], al
	mov	[esi.NCB_Cmd_Cplt], al
	mov	[ebp.Client_AL], al
	jmp	HNCB_Abort

EndProc VNETBIOS_Hook_NCB


;******************************************************************************
;
;   VNETBIOS_End_Critical
;
;   DESCRIPTION:
;	This procedure is called when a VM returns from a NetBIOS call that
;	was not hooked.  It exits the critical section and resets the
;	flag in the control block that indicates that we are in a network
;	critical section.
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	EBX
;
;==============================================================================

BeginProc VNETBIOS_End_Critical

	add	ebx, [VN_CB_Offset]		; EBX -> VNETBIOS crtl blk
	and	[ebx.VN_CB_Flags], NOT VNF_In_Crit
	VMMjmp	End_Critical_Section		; Reset flag and end crit

EndProc VNETBIOS_End_Critical


;******************************************************************************
;
;   VNETBIOS_No_Map
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX -> HCB
;	EBX = Cur_VM_Handle
;	EDX = # of interupt to simulate
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;	ESI, EDI, Flags
;
;==============================================================================

BeginProc VNETBIOS_No_Map

IFDEF DEBUG
	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp
	cmp	edx, 5Ch
	je	SHORT VN_NM_Int_OK
	cmp	edx, 2Ah
	je	SHORT VN_NM_Int_OK
	Debug_Out "STRANGE!  VNETBIOS_No_Map called with EDX=#EDX (should be 5Ch or 2Ah)"
VN_NM_Int_OK:
ENDIF

	mov	edi, eax

	VMMcall Begin_Nest_V86_Exec

	push	ecx
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	pop	ecx

	push	DWORD PTR [ebp.Client_ES]
	push	[ebp.Client_EBX]

	movzx	esi, [HCB_Segment]
	mov	[ebp.Client_ES], si
	shl	esi, 4
	sub	eax, esi
	mov	[ebp.Client_BX], ax

	mov	eax, edx
	VMMcall Exec_Int

	mov	eax, edi

	pop	[ebp.Client_EBX]
	pop	DWORD PTR [ebp.Client_ES]

	VMMcall End_Critical_Section

	VMMcall End_Nest_Exec

	and	[eax.HCB_Flags], NOT HF_Wait_For_IRET
	cmp	[ebp.Client_AL], 0
	jne	SHORT VN_NM_Error_Update        ; request failed

IF ALLASYNC
        test    [eax.HCB_FLAGS], HF_Suspend_Until_Post
        jz      SHORT VN_NM_Update

IF ADJUSTPRI
        push    eax
        mov     eax, VN_Completion_Boost
        neg     eax
        VMMcall Adjust_Exec_Priority
        pop     eax
ENDIF
VN_NM_poll_loop:
        cmp     [eax.NCB_Cmd_Cplt], 0FFh
        jnz     SHORT VN_NM_done_polling
	VMMcall Begin_Nest_V86_Exec
        VMMcall Resume_Exec
	VMMcall End_Nest_Exec
        VMMCall Release_Time_Slice
        jmp     SHORT VN_NM_poll_loop
VN_NM_done_polling:
        ret                                     ; should be all done
ENDIF

;
; Here on immediately-failed request
; callback will never happen, so clean up now
;

VN_NM_Error_Update:
	and	[eax.HCB_Flags], NOT (HF_Wait_For_Sim_POST OR HF_Wait_For_POST)
	call	VNETBIOS_Clear_Post_Crit

VN_NM_Update:
	CallRet Update_NCB

EndProc VNETBIOS_No_Map


;******************************************************************************
;
;   VNETBIOS_Unknown
;
;   DESCRIPTION:
;	This is a bad place to end up.	If we see a NetBIOS call that we
;	don't know how to translate, we come here.
;
;   ENTRY:
;	EAX -> HCB
;	EBX = Cur_VM_Handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================


BeginProc VNETBIOS_Unknown

IFDEF DEBUG
	pushad
	mov	cl, [eax.NCB_Command]
	Debug_Out "Warning:  Unknown network command #CL.  Hook Ctrl Blk = #EAX"
	popad
ENDIF
	cmp	[eax.NCB_Buffer_Ptr], 0 	; Q: Is the buffer addr 0?
	je	VNETBIOS_No_Map 		;    Y: ASSUME it has no buffer
	cmp	[esi.NCB_Length], 0		; Q: Is the length field 0?
	je	VNETBIOS_No_Map 		;    Y: PROBABLY no buffer
	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jz	DEBFAR VNETBIOS_Buffer_In_Out
	lar	cx, [eax.NCB_Buffer_Seg]	; Q: Valid selector
	jz	DEBFAR VNETBIOS_Buffer_In_Out	;    Y: ASSUME it has a buffer
	Debug_Out "WARNING:  Buffer pointer in unknown command is non-zero with INVALID SELECTOR in buffer pointer"
	jmp	VNETBIOS_No_Map

EndProc VNETBIOS_Unknown


;******************************************************************************
;
;   VNETBIOS_Map_In_Out
;
;   DESCRIPTION:
;	This procedure is used for NCB APIs that have buffers but that
;	will return quickly enough that they do not need to be mapped into
;	global memory.	However, if the Int 5Ch came from a protected mode
;	application then we must map the buffers.
;
;   ENTRY:
;	EAX -> HCB
;	EBX = Cur_VM_Handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VNETBIOS_Map_In_Out

VNETBIOS_Map_In 	LABEL NEAR
VNETBIOS_Map_Out	LABEL NEAR

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT VNETBIOS_Must_Buffer
	test	[eax.NCB_Command], NoWait
	jz	VNETBIOS_No_Map
	or	[eax.HCB_Flags], HF_POST_Crit
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	inc	[VN_Crit_Count] 		; In crit section again
	cmp	[VN_Crit_Count], 1		; Q: First crit call?
	ja	VNETBIOS_No_Map 		;    N: Ignore this one
						;    Y: Schedule time-out
	mov	[VN_Crit_VM_Handle], ebx
	mov	esi, [VN_CB_Offset]
	test	[ebx+esi.VN_CB_Flags], VNF_Timed_Out
	jnz	VNETBIOS_No_Map
	push	eax
	mov	eax, [VN_Crit_Time_Out]
	test	eax, eax
	jz	SHORT VNETBIOS_MIO_Timeout_Set
	mov	esi, OFFSET32 VNETBIOS_Hang_Error
	VMMcall Set_Global_Time_Out
	mov	[VN_Time_Out_Handle], esi
VNETBIOS_MIO_Timeout_Set:
	pop	eax
	jmp	VNETBIOS_No_Map

EndProc VNETBIOS_Map_In_Out


;******************************************************************************
;
;   VNETBIOS_Buffer_In_Out
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX -> HCB
;	EBX = Cur_VM_Handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VNETBIOS_Buffer_In_Out

VNETBIOS_Buffer_In	LABEL NEAR
VNETBIOS_Buffer_Out	LABEL NEAR

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT VNETBIOS_Must_Buffer
	test	[eax.NCB_Command], NoWait
	jz	VNETBIOS_No_Map

VNETBIOS_Must_Buffer:
	movzx	ecx, [eax.NCB_Length]
	mov	esi, [eax.NCB_Buffer_Ptr]
	call	NetBuff_Map_Buffer
	jc	SHORT VNETBIOS_Buff_Error
	mov	[eax.NCB_Buffer_Ptr], edi
	mov	[eax.HCB_Buf1_Handle], esi

	CallRet VNETBIOS_No_Map

;
;   WARNING:  CAN BE JUMPED TO BY VNETBIOS_CHAIN_SEND!
;   Can't allocate a buffer.  If the user has specified that large requests
;   should be MAPPED then do so.  Otherwise, fail the command.
;
VNETBIOS_Buff_Error:
	cmp	[VN_Crit_If_No_Buff], False	; Q: User want this mapped?
	je	SHORT VNETBIOS_Fail_Command	;    N: Fail the command
	test	[ebx.CB_VM_Status], VMStat_PM_Exec ; Y: Q: In PMode?
	jnz	SHORT VNETBIOS_Fail_Command	;	   Y: FAIL IT ANYWAY!
						;	   N: Map this one
	xor	esi, esi			; Must release buf2 in case this
	xchg	esi, [eax.HCB_Buf2_Handle]	; failed in 2nd part of chain
	call	NetBuff_Release_Buffer		; send command
	mov	esi, [eax.HCB_NCB_Lin_Addr]
	mov	esi, [esi.NCB_Buffer2_Ptr]	; Restore this hunk of the NCB
	mov	[eax.NCB_Buffer2_Ptr], esi	; in case it was a chain send
	jmp	VNETBIOS_Map_In_Out		; Map the command

;
;   Could not map the buffer in extended memory.  Return "too many commands"
;   and free the HCB.  We do this buy placing the error return condition in
;   the HCB, resetting all the busy flags and then calling Update_NCB.	Note
;   that any map handles that are valid will be freed by Update_NCB
;
;   At this point, ECX = Size of buffer request that failed.
;
VNETBIOS_Fail_Command:
	mov	[eax.NCB_RetCode], RC_Max_Cmd
	mov	[eax.NCB_Cmd_Cplt], RC_Max_Cmd
	mov	[ebp.Client_AL], RC_Max_Cmd

	and	[eax.HCB_Flags], NOT (HF_Wait_For_IRET OR HF_Wait_For_Sim_POST OR HF_Wait_For_POST)
	call	VNETBIOS_Clear_Post_Crit

VNETBIOS_Buff_Err_Free_HCB:
	push	ecx
	call	Update_NCB
	pop	ecx

;
;   Tell the user that something bad has happened
;
	movzx	eax, [VNETBIOS_Req_Buff]
	test	eax, eax
	jz	SHORT VNETBIOS_Buff_Err_Exit

	lea	edi, [VNETBIOS_Min_Buff_Size]	; Set buffer size field of msg
	cld					; Clear dir flag for stosbs

	mov	[VNETBIOS_Req_Buff], 0
	add	ecx, 0FFFh			; Round up to next page
	shr	ecx, 12 			; and convert to pages
	add	eax, ecx
	shl	eax, 2				; Convert to K
	mov	esi, eax			; Save for later
	xor	edx, edx
	mov	ecx, 100
	idiv	ecx
	test	al, al				; Q: Is high digit 0?
	jz	SHORT VNETBIOS_Try_2nd_Char
	add	al, "0"
	stosb

VNETBIOS_Try_2nd_Char:
	mov	eax, edx
	aam					; AX = BCD buffer size
	add	eax, ("0" * 100h) + "0" 	; Convert to ASCII
	cmp	esi, 10 			; Q: Is # at least 10
	jb	SHORT VNETBIOS_Put_Digit	;    N: Set single digit
	xchg	ah, al
	stosb
	mov	al, ah

VNETBIOS_Put_Digit:
	stosb					; Slap the low digit into buff

	Assert_VM_Handle ebx

	mov	eax, MB_OK OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL
	mov	ecx, OFFSET32 VNETBIOS_Insuff_Buff_Msg
	xor	edi, edi			; Standard caption
	xor	esi, esi			; No call back

	VxDcall SHELL_Message

VNETBIOS_Buff_Err_Exit:
	ret

EndProc VNETBIOS_Buffer_In_Out



;******************************************************************************
;
;   VNETBIOS_Chain_Send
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

BeginProc VNETBIOS_Chain_Send

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT VN_CS_Must_Buffer
	test	[eax.NCB_Command], NoWait
	jz	VNETBIOS_No_Map

VN_CS_Must_Buffer:
	movzx	ecx, [eax.NCB_Length2]
	mov	esi, [eax.NCB_Buffer2_Ptr]
	call	NetBuff_Map_Buffer
	jc	VNETBIOS_Buff_Error
	mov	[eax.NCB_Buffer2_Ptr], edi
	mov	[eax.HCB_Buf2_Handle], esi

	jmp	VNETBIOS_Must_Buffer


EndProc VNETBIOS_Chain_Send



;******************************************************************************
;
;   VNETBIOS_Cancel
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

BeginProc VNETBIOS_Cancel

	mov	edi, [eax.NCB_Buffer_Ptr]

	mov	ecx, [VN_CB_Offset]
	mov	ecx, [ecx+ebx.VN_CB_Hook_List]
VN_C_Search_Loop:
	jecxz	SHORT VN_C_Not_Found
	cmp	[ecx.HCB_Real_NCB], edi
	je	SHORT VN_C_Found_Hook
	mov	ecx, [ecx.HCB_Next]
	jmp	VN_C_Search_Loop

VN_C_Found_Hook:
	test	[ecx.HCB_Flags], HF_Wait_For_Sim_Post
	jz	SHORT VN_C_Really_Cancel
	test	[ecx.HCB_Flags], HF_Wait_For_Post
	jnz	SHORT VN_C_Really_Cancel
	or	[ecx.HCB_Flags], HF_Canceled
	and	[ecx.HCB_Flags], NOT HF_NCB_Active
;
;   Now update the current NCB (the one doing the cancel)
;
	mov	[eax.NCB_RetCode], 0
	mov	[eax.NCB_Cmd_Cplt], 0
	mov	[ebp.Client_AL], 0
	and	[eax.HCB_Flags], NOT (HF_Wait_For_POST OR HF_Wait_For_Sim_POST)
	call	VNETBIOS_Clear_Post_Crit
VH_C_Quick_Exit:
	ret


VN_C_Not_Found:
	Trace_Out "Can't find HCB for canceled NCB (Usually NOT an error)"
	jmp	VNETBIOS_No_Map


VN_C_Really_Cancel:
	movzx	esi, [HCB_Segment]
	mov	[eax.NCB_Buffer_Seg], si
	shl	esi, 4
	push	ecx
	sub	ecx, esi
	mov	[eax.NCB_Buffer_Off], cx
	pop	ecx

	or	[ecx.HCB_Flags], HF_Canceling
	call	VNETBIOS_No_Map
	cmp	[ebp.Client_AL], 0
	jne	SHORT VN_C_Exit
	and	[ecx.HCB_Flags], NOT HF_Canceling OR HF_Wait_For_Post OR HF_Wait_For_Sim_Post
	xchg	eax, ecx
	call	VNETBIOS_Clear_Post_Crit
	xchg	eax, ecx

VN_C_Free_Canceled_HCB:
	test	[ecx.HCB_Flags], HF_Busy_Mask
	jnz	SHORT VN_C_Exit
	xchg	eax, ecx
	call	VNETBIOS_Free_HCB
	xchg	eax, ecx

VN_C_Exit:
	ret

EndProc VNETBIOS_Cancel

;##############################################################################
;  Map DEC-specific calls - all of the data is in the DSCB in all cases
;  All calls return and complete immediately.  There are no callbacks.
;  We will never be here unless the call was from protected mode,
;  because virtual-mode calls will not be mapped
;
;  In one case - READ_ALL_REMOTE, the size of the DSCB is variable
;
;      EAX -> HCB
;      EDI = function code
;      EBP -> client register structure
;
;  uses EDI, ESI
;

BeginProc VNETBIOS_Map_DSCB

        mov     esi, [eax.HCB_Real_NCB]
        mov     ecx, SIZE DSCB_Struc
        cmp     edi, 25                 ; READ_ALL_REMOTE
        jnz     SHORT VN_MD_Map_it
        movzx   ecx, [eax.dscb_acc_len] ; get length of DSCB
VN_MD_Map_it:
        push    eax
        push    DWORD PTR [ebp.Client_ES] ; Save real DSCB address
        push    [ebp.Client_EBX]          ;
        call    NetBuff_Map_Buffer
	jc	VNETBIOS_Buff_Error

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
        VMMCall Begin_Critical_Section
        VMMCall Begin_Nest_V86_Exec

        ; point ES:BX at the mapped version of the real DSCB
        ; EDI contains the pointer
        ; the HCB is only used for housekeeping on this call

        mov     [eax.HCB_Buf1_Handle], esi
	mov	[ebp.Client_BX], di
        shr     edi, 16
        mov     [ebp.Client_ES], di

        mov     eax, 02Ah
        VMMCall Exec_Int
        VMMCall End_Nest_Exec
        VMMCall End_Critical_Section

        pop     [ebp.Client_EBX]          ;
        pop     DWORD PTR [ebp.Client_ES] ; restore pointer to real DSCB
        pop     eax
        call    VNETBIOS_Free_HCB       ; free the HCB
        clc
        ret

EndProc VNETBIOS_Map_DSCB
;
;  End DEC-specific Code
;##############################################################################


;******************************************************************************
;
;   VNETBIOS_Post_Hook
;
;   DESCRIPTION:
;	This procedure is called for every POST to a HCB.  Note that it
;	DOES NOT update the NCB at this point even if the NCB does not have
;	a POST call-back.  This is so that we can leave the NCB unlocked.
;	If the NCB memory is not present then we must not touch it until the
;	priority VM event is processed.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	Client_ES:BX -> Hook Control Block
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VNETBIOS_Post_Hook

	VMMcall Simulate_Iret

	movzx	edx, [HCB_Segment]
IFDEF DEBUG
	cmp	dx, [ebp.Client_ES]
	je	SHORT VN_PH_Segment_OK
	Debug_Out "ERROR:  Invalid segment on POST!"
VN_PH_Segment_OK:
ENDIF
	shl	edx, 4
	movzx	esi, [ebp.Client_BX]
	add	edx, esi			; EAX -> Hook control block

	and	[edx.HCB_Flags], NOT HF_Wait_For_POST

	mov	ebx, [edx.HCB_VM_Handle]	; We'll call this guy
	mov	edi, [VN_CB_Offset]		; as long has he's not dead
	test	[ebx+edi.VN_CB_Flags], VNF_VM_Dead
	jnz	SHORT VN_PH_Exit

IF ALLASYNC
        btr     [edx.HCB_Flags], HF_Suspend_Until_POST_Bit
        jnc     SHORT VN_PH_wake_up

IF ADJUSTPRI
; restore priority that we took away while blocked

        mov     eax, [VN_Completion_Boost]
        VMMCall Adjust_Exec_Priority
ENDIF
        
VN_PH_wake_up:
ENDIF
;
;   Tell the time-slicer to run this VM again
;
	VMMcall Wake_Up_VM

test_cur:
	VMMcall Test_Cur_VM_Handle
	je	SHORT VNETBIOS_Post_Event

	mov	esi, OFFSET32 VNETBIOS_POST_Event
	mov	ecx, PEF_Wait_For_STI
	mov	eax, High_Pri_Device_Boost
	VMMjmp	Call_Priority_VM_Event

VN_PH_Exit:
	ret

EndProc VNETBIOS_Post_Hook


;******************************************************************************
;
;   VNETBIOS_POST_Event
;
;   DESCRIPTION:
;	Note that this procedure resets the HF_NCB_Active flag AFTER updating
;	the NCB.  Although Update_NCB may free the hook control block, it
;	is OK to reset the flag since the HCB would not have yet been removed
;	from the free list.
;
;   ENTRY:
;	EBX = Current VM Handle
;	EDX -> Hook Control Block
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc VNETBIOS_POST_Event

	mov	edi, [VN_CB_Offset]
	test	[ebx+edi.VN_CB_Flags], VNF_VM_Dead
	jnz	VN_PE_Exit

	mov	eax, edx

	and	[eax.HCB_Flags], NOT HF_Wait_For_Sim_Post
	call	VNETBIOS_Clear_Post_Crit

VN_PE_Test_Canceled:
	test	[eax.HCB_Flags], HF_Canceled
	jnz	VN_PE_Canceled

	mov	ecx, [eax.HCB_NCB_Lin_Addr]
	mov	ecx, [ecx.NCB_Post_Ptr]
	test	ecx, ecx
	jz	VN_PE_Dont_Sim_Post

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	Push_Client_State

	test	[eax.HCB_Flags], HF_From_PM
	jnz	SHORT VN_PE_Set_To_PMode
	VMMcall Begin_Nest_V86_Exec
	jmp	SHORT VN_PE_Exec_Nested
VN_PE_Set_To_PMode:
	VMMcall Begin_Nest_Exec

VN_PE_Exec_Nested:
	mov	esi, [eax.HCB_NCB_Lin_Addr]
	mov	esi, [esi.NCB_POST_Ptr]

	mov	edx, [eax.HCB_Real_NCB]
	mov	[ebp.Client_BX], dx
	shr	edx, 16
	mov	[ebp.Client_ES], dx
	mov	dl, [eax.NCB_RetCode]
	mov	[ebp.Client_AL], dl

	call	Update_NCB			; May FREE HCB but it is OK
	and	[eax.HCB_Flags], NOT HF_NCB_Active  ; to reset flag since HCB free

	mov	ecx, esi
	movzx	edx, cx 			; EDX = Offset to call
	shr	ecx, 10h			; CX = Segment to call
	VMMcall Build_Int_Stack_Frame

;
;   Disgusting, horrible slime hack for LANMAN bug.  The direction flag
;   must be clear when calling the post procedure or it will DIE.
;
	and	[ebp.Client_Flags], NOT DF_Mask
	VMMcall Resume_Exec

	VMMcall End_Nest_Exec
	Pop_Client_State

	VMMjmp	End_Critical_Section

;
;   No need to simulate a POST for the NCB.
;
VN_PE_Dont_Sim_Post:
	call	Update_NCB
	and	[eax.HCB_Flags], NOT HF_NCB_Active
VN_PE_Exit:
	ret

;
;   This HCB was canceled.  If it's not busy (waiting for IRET) then free it.
;   DO NOT UPDATE THE NCB since the cancel came AFTER the real POST but BEFORE
;   we posted to it (so we won't post to it).
;
VN_PE_Canceled:
	test	[eax.HCB_Flags], HF_Busy_Mask
	jnz	SHORT VN_PE_Exit
	CallRet VNETBIOS_Free_HCB

EndProc VNETBIOS_POST_Event


;******************************************************************************
;
;   VNETBIOS_Clear_Post_Crit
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

BeginProc VNETBIOS_Clear_Post_Crit

	btr	[eax.HCB_Flags], HF_Post_Crit_Bit
	jnc	SHORT VN_CPC_Exit

	dec	[VN_Crit_Count]
	jnz	SHORT VN_CPC_End_Crit
	push	esi
	xor	esi, esi
	xchg	esi, [VN_Time_Out_Handle]
	VMMcall Cancel_Time_Out
	pop	esi

VN_CPC_End_Crit:
	VMMcall End_Critical_Section

VN_CPC_Exit:
	ret

EndProc VNETBIOS_Clear_Post_Crit


;******************************************************************************
;
;   VNETBIOS_Hang_Error
;
;   DESCRIPTION:
;	This procedure is called when a time-out occurs in a VM that is in
;	a critical section.  We will only display this error once per VM.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VNETBIOS_Hang_Error

	Trace_Out "VNETBIOS WARNING:  Time-out for critical section ownership"

	mov	[VN_Time_Out_Handle], 0

;
;   If the VM causing the hang is exclusive and the focus VM and the only
;   VM scheduled then we won't print the message.
;
	VMMcall Get_Time_Slice_Info
	cmp	eax, 1
	ja	SHORT VNETBIOS_HE_Print_Msg
	cmp	ebx, [VN_Crit_VM_Handle]
	jne	SHORT VNETBIOS_HE_Print_Msg
	test	[ebx.CB_VM_Status], VMStat_Exclusive
	jnz	SHORT VNETBIOS_HE_Exit

VNETBIOS_HE_Print_Msg:
	mov	ebx, [VN_Crit_VM_Handle]
	mov	eax, MB_YESNO OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL
	mov	ecx, OFFSET32 VNETBIOS_Hang_Err_Msg
	xor	edi, edi			; Standard caption
	xor	esi, esi			; No call back

	VxDcall SHELL_Sysmodal_Message

	cmp	eax, IDYES
	jne	SHORT VNETBIOS_HE_Force_Focus
	xor	ecx, ecx
	mov	[VN_Crit_VM_Handle], ecx
	mov	[VN_Crit_Count], ecx
	VMMcall Nuke_VM
	jmp	SHORT VNETBIOS_HE_Exit

VNETBIOS_HE_Force_Focus:
	mov	esi, 00000001H			; Special "Must stay there" flag
	xor	edi, edi			; No "VM causing trouble" parm
	xor	edx, edx
	mov	eax, Set_Device_Focus
	VMMcall System_Control
	add	ebx, [VN_CB_Offset]
	or	[ebx.VN_CB_Flags], VNF_Timed_Out

VNETBIOS_HE_Exit:
	ret

EndProc VNETBIOS_Hang_Error


;******************************************************************************
;
;   Update_NCB
;
;   DESCRIPTION:
;	If the HCB is still active (HF_NCB_Active bit is set) then this procedure
;	will copy the contents of the HCB to it's NCB.  If the HCB is no longer
;	busy (even if the HF_NCB_Active bit is set), the HCB will be freed.
;
;   ENTRY:
;	EAX -> HCB
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Update_NCB

	pushad

	test	[eax.HCB_Flags], HF_NCB_Active
	jz	SHORT UNCB_Copied

	mov	edi, [eax.HCB_NCB_Lin_Addr]
	mov	esi, eax
	cld
	movsd				; Copy command, ret code, LSN, Num
	add	esi, 4			; Skip the buffer pointer
	add	edi, 4
	movsw				; Copy the buffer length
	mov	bl, [eax.NCB_Command]
	and	ebx, 7Fh
	cmp	ebx, ChainSend
	je	SHORT UNCB_Chain_Send
	mov	ecx, 34 / 2		; Move CallName, Name, RTO, STO (words)
	jmp	SHORT UNCB_Move_Middle

UNCB_Chain_Send:
	add	esi, 16 		; Skip CallName
	add	edi, 16
	mov	ecx, 18 / 2		; Move Name, RTO, STO (words)

UNCB_Move_Middle:
	rep movsw
	add	esi, 4			; Skip the POST address
	add	edi, 4
	mov	ecx, 16 / 4
	rep movsd			; Copy LanA_Num, Cmd_Cplt, Reserved

UNCB_Copied:
	test	[eax.HCB_Flags], HF_Busy_Mask
	jnz	SHORT UNCB_Exit

;
;   This network control block is done!  Free our HCB and release any
;   buffer space we have allocated.
;
	call	VNETBIOS_Free_HCB

UNCB_Exit:
	popad
	ret


EndProc Update_NCB


;******************************************************************************
;
;   VNETBIOS_Free_HCB
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX -> Hook Control Block
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VNETBIOS_Free_HCB

	push	ebx
	push	esi

	mov	esi, [eax.HCB_Buf1_Handle]
	call	NetBuff_Release_Buffer
	mov	esi, [eax.HCB_Buf2_Handle]
	call	NetBuff_Release_Buffer

	mov	ebx, [eax.HCB_VM_Handle]
	add	ebx, [VN_CB_Offset]
	lea	ebx, [ebx+VN_CB_Hook_List-HCB_Next]
FHCB_Loop:
	cmp	[ebx.HCB_Next], eax
	je	SHORT FHCB_Found_HCB
	mov	ebx, [ebx.HCB_Next]
	test	ebx, ebx
	jnz	FHCB_Loop
	Debug_Out "VNETBIOS INTERNAL STATE ERROR"
	jmp	SHORT FHCB_Exit

FHCB_Found_HCB:
	mov	esi, [eax.HCB_Next]
	mov	[ebx.HCB_Next], esi

	call	NetBuff_Free_HCB

FHCB_Exit:
	pop	esi
	pop	ebx
	ret

EndProc VNETBIOS_Free_HCB



VxD_CODE_ENDS


;******************************************************************************
;	  R E A L   M O D E   I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_REAL_INIT_SEG

;
;   Network Control Block for testing if NetBIOS is installed
;
Test_NCB    NCB_Struc <7Fh>

;******************************************************************************
;
;   VNETBIOS_Real_Init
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

IF SIGNON
vxdver	DB	'DECNB.386  V4.1.03'
	DB	" ",0Dh, 0Ah, '$'

copyr	DB	"Copyright (c) Digital Equipment Corporation. "
	DB	"1990, 1991. All Rights Reserved."
	DB	" ",0Dh, 0Ah, '$'
ENDIF

BeginProc VNETBIOS_Real_Init

;
;   If another netbios is loaded then don't load -- Just abort our load
;
	test	bx, Duplicate_From_INT2F OR Duplicate_Device_ID
	jnz	SHORT VNETBIOS_RI_Abort_Load

;
;   Make sure the network is here by this logic:
;	If Int 5C vector = 0 then
;	    Abort load
;	else
;	    If NetBIOS command 7Fh returns "Invalid command" error (3) then
;		Load us
;	    else
;		Abort load
;
	mov	ax, 355Ch
	int	21h
	mov	ax, es
	or	ax, bx
	jz	SHORT VNETBIOS_RI_Abort_Load

	push	cs
	pop	es
	mov	bx, OFFSET Test_NCB
	xor	ax, ax
	int	5Ch
	cmp	al, RC_Invalid
	jne	SHORT VNETBIOS_RI_Abort_Load
	
IF SIGNON
	mov	ah,0Fh
	int	10h
	cmp	al,3
	je	SHORT mode_ok
	mov	ax,3
	int	10h
mode_ok:
	mov	ax,0900h
	mov	dx,OFFSET vxdver
	int	21h
	mov	ax,0900h
	mov	dx,OFFSET copyr
	int	21h
ENDIF

	xor	bx, bx
	xor	si, si
	mov	ax, Device_Load_Ok
	ret

VNETBIOS_RI_Abort_Load:
	xor	bx, bx
	xor	si, si
	mov	ax, Abort_Device_Load + No_Fail_Message
	ret

EndProc VNETBIOS_Real_Init


VxD_REAL_INIT_ENDS

;------------------------------------------------------------------------------

	END	VNETBIOS_Real_Init
