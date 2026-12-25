PAGE 58,132
;******************************************************************************
TITLE INT13.ASM -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	INT13.ASM - BIOS Disk Software Interrupt Services
;
;   Version:	1.00
;
;   Date:	08-May-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   08-May-1989 RAL
;
;==============================================================================

	.386p

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE VPICD.INC
	INCLUDE VTD.Inc
	INCLUDE Debug.Inc
	INCLUDE VHD.Inc
	INCLUDE FastDisk.Inc
	.LIST

;******************************************************************************
;			       E Q U A T E S
;******************************************************************************


;;;;;;;;Cache_Segs	EQU	2000
;;;;;;;;Hash_Buckets	EQU	100h
;;;;;;;;Hash_Mask	EQU	Hask_Buckets-1
;;;;;;;;
;;;;;;;;I13F_In_Use	    EQU     00000001b
;;;;;;;;I13F_In_Use_Bit     EQU     0
;;;;;;;;I13F_Accessed	    EQU     00000010b
;;;;;;;;I13F_Accessed_Bit
;;;;;;;;
;;;;;;;;
;;;;;;;;Sector_Struc STRUC
;;;;;;;;SS_Next 	dd	0
;;;;;;;;SS_Number	dd	0
;;;;;;;;SS_Flags	dd	0
;;;;;;;;SS_Data 	db	512 dup (?)
;;;;;;;;Sector_Struc ENDS
;;;;;;;;
;;;;;;;;
;;;;;;;;VxD_LOCKED_DATA_SEG
;;;;;;;;
;;;;;;;;I13_Hash	dd	Hash_Buckets dup (0)
;;;;;;;;
;;;;;;;;I13_Cache	db	Cache_Segs * SIZE Sector_Struc dup (0)
;;;;;;;;
;;;;;;;;I13_Victim_Ptr	dd	OFFSET32 I13_Cache
;;;;;;;;
;;;;;;;;VxD_LOCKED_DATA_ENDS
;;;;;;;;
;;;;;;;;
;;;;;;;;%OUT Init all seg numbers to 0!
;;;;;;;;


VxD_LOCKED_DATA_SEG

	EXTRN	VHD_Drive_0:DWORD
	EXTRN	VHD_Drive_1:DWORD

I13_Patch_13_Addr	dd	?
I13_Orig_13_Jmp 	dd	?
I13_Disk_Handle 	dd	?


I13_Disk_Ready_Sem	dd	?
I13_Reenter_Sem 	dd	?

I13_DOS_Dev_Seg 	dw	?

VxD_LOCKED_DATA_ENDS




VxD_ICODE_SEG

;******************************************************************************
;
;   Int_13h_Init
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

BeginProc Int_13h_Init, PUBLIC


;
;   Hook the interrupt at the Fast Disk DOS device driver level first
;

	mov	esi, OFFSET32 Int_13h
	VMMcall Allocate_V86_Call_Back
	%OUT Check for errors
	movzx	esi, dx
	shr	edx, 16
	mov	[I13_DOS_Dev_Seg], dx
	shl	edx, 4
	add	edx, esi
	xchg	DWORD PTR [edx], eax
	mov	[I13_Patch_13_Addr], edx
	mov	[I13_Orig_13_Jmp], eax

;
;   Hook the VxD interrupt chain to do critical section handling
;
	mov	esi, OFFSET32 Int_13h_VxD_Int_Hook
	mov	eax, 13h
	VMMcall Hook_V86_Int_Chain

;
;   Allocate a VHD handle for Int 13h reads and writes
;
	mov	esi, OFFSET32 Int13_Disk_Call_Back
	VxDcall VHD_Allocate_Handle
	mov	[I13_Disk_Handle], eax

;
;   Get some semaphores
;
	xor	ecx, ecx
	VMMcall Create_Semaphore
	mov	[I13_Disk_Ready_Sem], eax

	inc	ecx
	VMMcall Create_Semaphore
	mov	[I13_Reenter_Sem], eax

	clc
	ret

EndProc Int_13h_Init


VxD_ICODE_ENDS


VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   I13_Sys_Crit_Exit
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

BeginProc I13_Sys_Crit_Exit

	mov	edx, [I13_Patch_13_Addr]
	mov	eax, [I13_Orig_13_Jmp]
	mov	DWORD PTR [edx], eax

	clc
	ret

EndProc I13_Sys_Crit_Exit





;******************************************************************************
;
;   Int_13h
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

BeginProc Int_13h, High_Freq

	mov	edi, OFFSET32 VHD_Drive_0
	cmp	[ebp.Client_DL], 80h
	je	SHORT I13_Ours
	mov	edi, OFFSET32 VHD_Drive_1
	cmp	[ebp.Client_DL], 81h
	je	SHORT I13_Ours

	mov	ecx, [I13_Orig_13_Jmp]
	movzx	edx, cx
	shr	ecx, 16
	VMMjmp	Simulate_Far_Jmp


I13_Ours:
	mov	eax, [I13_Reenter_Sem]
	mov	ecx, 1
	VMMcall Wait_Semaphore

	cmp	[ebp.Client_AH], 2
	jb	I13_Not_Supported
	cmp	[ebp.Client_AH], 3
	ja	I13_Not_Supported

;
;   Calculate the sector to read using:
;	(((CylNum * NumHeads) + StartHead) * SecPerTrack) + StartSector - 1
;
	movzx	eax, [ebp.Client_CX]
	mov	ecx, eax
	shr	al, 6
	ror	ax, 8				; EAX = Starting Cylinder
	imul	eax, [edi.DIS_Num_Heads]
	movzx	edx, [ebp.Client_DH]
	add	eax, edx
	imul	eax, [edi.DIS_Sec_Per_Track]
	and	ecx, 111111b
	add	eax, ecx
	lea	ebx, [eax-1]			; EBX = # of sector to read

;
;   Get a pointer to the buffer
;
	Client_Ptr_Flat eax, es, bx
	mov	esi, eax

;
;   Lock the memory
;
	movzx	ecx, [ebp.Client_AL]
	shl	ecx, 9				; * 512
	dec	ecx
	and	eax, 0FFFh
	add	ecx, eax
	shr	ecx, 12
	inc	ecx
	mov	eax, esi
	shr	eax, 12
;;;;;;;;VMMcall _LinPageLock, <eax, ecx, 0>
	push	0
	push	ecx
	push	eax
	VMMcall _LinPageLock

;
;   Actaully read/write the sector
;
	mov	eax, [I13_Disk_Handle]		; EAX = Disk handle

	mov	cl, [ebp.Client_AL]		; CL = Number to read/write
	mov	ch, [ebp.Client_DL]		; CH = Drive # (High bit set)
	and	ch, NOT 80h			; Reset the high bit

	cmp	[ebp.Client_AH], 2
	je	SHORT I13_Read

	VxDcall VHD_Write
	jmp	SHORT I13_Wait

I13_Read:
	VxDcall VHD_Read			; Do it

I13_Wait:
	mov	eax, [I13_Disk_Ready_Sem]
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Wait_Semaphore


	VMMcall Simulate_Iret

	VMMcall _LinPageUnlock
	add	esp, 3*4

	%OUT Test for and return error!
	mov	[ebp.Client_AH], 0
	and	[ebp.Client_Flags], NOT CF_Mask

	mov	eax, [I13_Reenter_Sem]
	VMMcall Signal_Semaphore

	ret

;******************************************************************************

I13_Not_Supported:
	%OUT Support more here
	Debug_Out "ERROR:  Invalid Int 13h!"
	VMMjmp	Crash_Cur_VM

EndProc Int_13h



;******************************************************************************
;
;   Int13_Disk_Call_Back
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

BeginProc Int13_Disk_Call_Back

	mov	eax, [I13_Disk_Ready_Sem]
	mov	ebx, DWORD PTR [eax]
	Queue_Out "Int 13 call-back about to signal semaphore #EAX, #EBX"
	VMMjmp	Signal_Semaphore

EndProc Int13_Disk_Call_Back


;******************************************************************************
;
;   Int_13h_VxD_Int_Hook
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

BeginProc Int_13h_VxD_Int_Hook

   ;;;	   cmp	   [ebp.Client_DL], 80h
   ;;;	   jb	   SHORT I13_VIH_Reflect
   ;;;	   cmp	   [ebp.Client_DL], 81h
   ;;;	   ja	   SHORT I13_VIH_Reflect
   ;;;	   mov	   ax, WORD PTR ds:[13h*4][2]
   ;;;	   cmp	   ax, [I13_DOS_Dev_Seg]
   ;;;	   jne	   SHORT I13_VIH_Reflect
   ;;;
   ;;;	  VMMcall
;;;I13_VIH_Reflect:

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	VxDcall VTD_Disable_Trapping
	mov	esi, OFFSET32 I13_Iret
	VMMcall Call_When_VM_Returns
	stc
	ret

EndProc Int_13h_VxD_Int_Hook




;******************************************************************************
;
;   I13_Iret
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

BeginProc I13_Iret, High_Freq

	VxDcall VTD_Enable_Trapping
	VMMjmp	End_Critical_Section

EndProc I13_Iret




VxD_LOCKED_CODE_ENDS


	END
