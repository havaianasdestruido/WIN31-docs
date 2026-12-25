PAGE 58,132
;******************************************************************************
TITLE DNETBUFF.ASM - Network buffer allocation services
;******************************************************************************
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

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************
	.xlist
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE V86MMGR.Inc
	INCLUDE Shell.Inc
        INCLUDE DN.INC
        INCLUDE DECNET.INC
	.list
;******************************************************************************

	PUBLIC	HCB_Segment

;==============================================================================


VxD_IDATA_SEG

	EXTRN NetBuff_Error_Title:BYTE
	EXTRN NetBuff_Error_Text:BYTE

VxD_IDATA_ENDS



VxD_DATA_SEG

	EXTRN	VDNET_CB_Offset:DWORD


HCB_Free_List	dd	0			; Init to 0 in case can't alloc
Free_HCB_Next_Ptr   EQU DWORD PTR [0]

HCB_Segment	dw	?


VxD_DATA_ENDS


;******************************************************************************
;		  I N I T I A L I Z A T I O N	C O D E
;******************************************************************************


VxD_ICODE_SEG

;******************************************************************************
;
;   NetBuff_Init_Complete
;
;   DESCRIPTION:
;	Called from the "Init_Complete" system control call.  This procedure
;	allocates a page for hook control blocks, maps it into global V86
;	address space, and adds every HCB to a free list.
;
;   ENTRY:
;	EBX = System VM Handle
;
;   EXIT:
;	If carry flag is clear then
;	    Initialized successfully (Hook Control Blocks allocated)
;	else
;	    ERROR:  Could not allocate memory for / Could not map HCB page
;
;   USES:
;	All except EBX
;
;==============================================================================

BeginProc NetBuff_Init_Complete

;
;   Allocate space for the hook control blocks.
;
	VMMcall _PageAllocate, <1,PG_SYS,0,0,0,0,0,PageLocked>
	test	eax, eax
	jz	SHORT NB_IC_Cant_Alloc
	mov	esi, edx			; ESI = Linear addr to map
	mov	ecx, 1000h			; One full page
	VxDcall V86MMGR_Map_Pages		; Map it
	jc	SHORT NB_IC_Cant_Map
	shr	edi, 4
	mov	[HCB_Segment], di
	shl	edi, 4

;
;   Create a linked list of Hook Control Blocks.
;
	lea	eax, [edi+1000h-SIZE NIOCB_STRUC]
	add	edi, HCB_Header_Size
	mov	[HCB_Free_List], edi
NBI_Free_Loop:
	lea	ecx, [edi+HCB_Size]
	cmp	ecx, eax
	jae	SHORT NBI_End_Free_List
	mov	[edi.HCB_Next], ecx
	mov	edi, ecx
	jmp	NBI_Free_Loop

NBI_End_Free_List:
	mov	[edi.HCB_Next], 0

	clc
	ret


;
;   Unable to map the page.  Handle is in EAX.	Free it and display error msg.
;
NB_IC_Cant_Map:
	VMMcall _PageFree, <eax, 0>

NB_IC_Cant_Alloc:
	mov	eax, MB_OK + MB_ICONEXCLAMATION
	mov	edi, OFFSET32 NetBuff_Error_Title
	mov	ecx, OFFSET32 NetBuff_Error_Text
	xor	esi, esi
	VxDcall Shell_Message

	stc
	ret

EndProc NetBuff_Init_Complete


VxD_ICODE_ENDS


;******************************************************************************
;	   " S E R V I C E S "	 C A L L E D   B Y   V N E T B I O S
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   NetBuff_Alloc_HCB
;
;   DESCRIPTION:
;	This procedure allocates a hook control block.	It does not copy
;	any data into the HCB.	Note that the linear address will be in the
;	first Mb but it will be valid in all VM contexts since the HCB
;	memory is mapped globally.
;
;   ENTRY:
;	None
;
;   EXIT:
;	If carry clear the
;	    EAX -> Hook control block
;	else
;	    Error -- Could not allocate HCB
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc NetBuff_Alloc_HCB, PUBLIC

	mov	eax, [HCB_Free_List]		; EAX -> HCB to allocate
	test	eax, eax			; Q: Empty list?
	jz	SHORT NB_AHCB_Error		;    Y: No free HCBs!
						;    N: Remove it from list
	push	[eax.HCB_Next]			; Put next ptr on stack
	pop	[HCB_Free_List] 		; First free = EAX.Next
	clc					; Success
	ret

NB_AHCB_Error:
	Debug_Out "ERROR:  Unable to allocate Hook Control Block"
	stc
	ret

EndProc NetBuff_Alloc_HCB


;******************************************************************************
;
;   NetBuff_Free_HCB
;
;   DESCRIPTION:
;	This procedure places an HCB back in the free pool.
;
;   ENTRY:
;	EAX -> Allocated HCB
;
;   EXIT:
;	None
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc NetBuff_Free_HCB, PUBLIC

	push	[HCB_Free_List]
	mov	[HCB_Free_List], eax
	pop	[eax.HCB_Next]
	ret

EndProc NetBuff_Free_HCB


;******************************************************************************
;
;   NetBuff_Map_Buffer
;
;   DESCRIPTION:
;	This procedure maps a specified memory range into an addess space
;	that is addressable in every virtual machine.  If it is successful
;	then it returns a map handle and the V86 Segment:Offset of the
;	mapped memory.
;
;   ENTRY:
;	ECX = Size of buffer in bytes
;	EBX = Cur_VM_Handle
;	ESI = Seg:Offset of buffer to map (Seg in high word, Off in low word)
;	VM in proper state (PM exec or V86 exec) to match ESI
;
;   EXIT:
;	If carry clear
;	    High word of EDI = V86 segment of mapped buffer
;	    Low word of EDI  = V86 offset of mapped buffer
;	    ESI = Map handle (0 if failed)
;	else
;	    ERROR:  Could not map buffer
;
;   USES:
;	EDI, ESI, Flags
;
;==============================================================================

BeginProc NetBuff_Map_Buffer, PUBLIC

	pushad

	Assert_Cur_VM_Handle ebx

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT NB_MB_PM_Pointer

	movzx	eax, si
	shr	esi, 16
	shl	esi, 4
	add	esi, eax
	add	esi, [ebx.CB_High_Linear]
	jmp	SHORT NB_MB_Have_Lin_Addr

NB_MB_PM_Pointer:
	movzx	edi, si
	shr	esi, 16
	push	ecx
	VMMcall _SelectorMapFlat, <ebx, esi, 0>
	pop	ecx
	lea	esi, [eax+edi]

NB_MB_Have_Lin_Addr:
	VxDcall V86MMGR_Map_Pages
	jc	SHORT NB_MB_Error

	mov	[esp.Pushad_ESI], esi
	shl	edi, 12
	shr	di, 12
	mov	[esp.Pushad_EDI], edi

	popad
	clc
	ret

NB_MB_Error:
	Debug_Out "ERROR:  Unable to map network buffer"
	popad
	xor	esi, esi
	stc
	ret

EndProc NetBuff_Map_Buffer


;******************************************************************************
;
;   NetBuff_Release_Buffer
;
;   DESCRIPTION:
;	This procedure "unmaps" memory that was mapped using NetBuff_Map_-
;	Buffer.  Note that it is OK to pass a map handle of zero.  A zero
;	handle will be ignored.
;
;   ENTRY:
;	ESI = Map handle (0 is OK and ignored)
;
;   EXIT:
;	No failure -- Assumes caller knows what he's doing.
;
;   USES:
;	Nothing
;
;==============================================================================

BeginProc NetBuff_Release_Buffer, PUBLIC

	test	esi, esi
	jz	SHORT NB_RB_Exit

	VxDcall V86MMGR_Free_Page_Map_Region

NB_RB_Exit:
	ret

EndProc NetBuff_Release_Buffer



VxD_CODE_ENDS

	END

