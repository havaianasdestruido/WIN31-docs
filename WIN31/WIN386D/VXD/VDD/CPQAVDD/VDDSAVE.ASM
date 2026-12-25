       TITLE   VDD - Virtual Display Device for EGA   version 3.0  1/89
;******************************************************************************
;
;VDDSAVE - Virtual Display Device VM Save/Restore
;
;   Author: MDW
;
;   (C) Copyright MICROSOFT Corp. 1986-1989
;
;
;DESCRIPTION:
;	This module uses the VDD control block structure to save and restore
;	a VM to/from the physical video.  This includes the video controller as
;	well as the video RAM.	Note that restoring the 2nd half EGA VM
;	means restoring a subset of the controller registers and offsetting
;	the video memory(into the "2nd half").
;
;******************************************************************************

	.386p

	INCLUDE VMM.INC
	INCLUDE EGA.INC
	INCLUDE SHELL.INC
	INCLUDE VDD.INC
	INCLUDE VDDGRB.INC
	INCLUDE VGA.INC
	INCLUDE DEBUG.INC
	INCLUDE TIMER.INC

WAIT_TIME	Equ	750		; Wait time in milliseconds (750)
MILLISECOND	Equ	04A9h		; Counts per millisecond value
LATCH_TIMER	Equ	SELECT_0 + COUNT_LATCH

;******************************************************************************
; EXTRN routines
;
VxD_CODE_SEG
	EXTRN	VDD_Msg_NoCopyMem:NEAR
	EXTRN	VDD_Msg_NoMainMem:NEAR
	EXTRN	VDD_Msg_CannotGrab:NEAR
	EXTRN	VDD_VMDA_Grab:NEAR
	EXTRN	VDD_IO_SetTrap:NEAR
	EXTRN	VDD_Mem_Disable:NEAR
	EXTRN	VDD_Mem_Physical:NEAR
	EXTRN	VDD_Mem_Physical2:NEAR
	EXTRN	VDD_Mem_Chg:NEAR
	EXTRN	VDD_Mem_Null:NEAR
	EXTRN	VDD_Mem_AMain:NEAR
	EXTRN	VDD_Mem_ACopy:NEAR
	EXTRN	VDD_Mem_DCopy:NEAR
	EXTRN	VDD_Mem_Test_256k:NEAR
	EXTRN	VDD_State_Update:NEAR
	EXTRN	VDD_Scrn_Size:NEAR
	EXTRN	VDD_Get_Mode:NEAR
	EXTRN	VDD_Mem_UpdOff:NEAR
	EXTRN	VDD_Mem_MakeCopy:NEAR
	EXTRN	VDD_SetCopyMask:NEAR
	EXTRN	VDD_SaveCtlr:NEAR
	EXTRN	VDD_Rest_DAC:NEAR

VxD_CODE_ENDS

;******************************************************************************
;
VxD_DATA_SEG
	Extern_vgVDD
	EXTRN	VDD_CB_Off:DWORD
	EXTRN	VDD_Focus_VM:DWORD
	EXTRN	VDD_Msg_VM:DWORD
	EXTRN	VDD_Scrn_Attr:BYTE
	EXTRN	VDD_SGx_JTab:DWORD
	EXTRN	VDD_SG2_JTab:DWORD

	EXTRN	Cpq_Flags:BYTE

IFDEF	DEBUG
Latches_VM dd  0
ENDIF

PUBLIC VDD_Msg_Pseudo_VM, VDD_Msg_Pseudo_CB
VDD_Msg_Pseudo_VM   dd OFFSET32 VDD_Msg_Pseudo_CB
VDD_Msg_Pseudo_CB   db SIZE CB_EGA_Struc DUP (?)

FontLen 	    EQU 1024*8		 ; 8k font
VDD_MsgFont	    DB	FontLen DUP (?)

PUBLIC	VDD_Rest_Event_Handle, VDD_Rest2_Event_Handle
VDD_Rest_Event_Handle DD  ?
VDD_Rest2_Event_Handle DD  ?

; Save/restore addresses initialized by Sys_Critical_Init
PUBLIC	VDD_PhysA0000, VDD_Latch_Addr
VDD_PhysA0000	    DD	?		; Address of physical mem at A0000
VDD_Latch_Addr	    DD	?		; Address to save/restore latches

PUBLIC	VDD_Phys2EGA, VDD_2EGA_Start
VDD_Phys2EGA	    DD	?		; Address of physical mem at 2EGA_Start
VDD_2EGA_Start	    DD	?		; Start of "2nd EGA"

; Mask for 1st half video memory restore
; Mode B has Mode 3 mask to support BIOS call 1C01/1C02H
VDD_RestMsk	label	dword
	dd	000FFFFFFh		; mode 0, not supported [Mode 1 used]
	dd	000FFFFFFh		; mode 1
	dd	000FFFFFFh		; mode 2, not supported [Mode 3 used]
	dd	000FFFFFFh		; mode 3
	dd	00000FFFFh		; mode 4
	dd	00000FFFFh		; mode 5
	dd	00000FFFFh		; mode 6
	dd	000FFFFFFh		; mode 7
	dd	000000000h		; mode 8, not supported
	dd	000000000h		; mode 9, not supported
	dd	000000000h		; mode A, not supported
	dd	000FFFFFFh		; mode B, not supported
	dd	000000000h		; mode C, not supported
	dd	0FFFFFFFFh		; mode D
	dd	0FFFFFFFFh		; mode E
	dd	000FF00FFh		; mode F
	dd	0FFFFFFFFh		; mode 10
	dd	0000000FFh		; mode 11
	dd	0FFFFFFFFh		; mode 12
	dd	0000000FFh		; mode 13
;*!A + insertion begins
	dd	000000000h		; mode 14, not supported
	dd	000000000h		; mode 15, not supported
	dd	000000000h		; mode 16, not supported
	dd	000000000h		; mode 17, not supported
	dd	000FFFFFFh		; mode 18
	dd	000FFFFFFh		; mode 19
	dd	000FFFFFFh		; mode 1A
	dd	000FFFFFFh		; mode 1B
	dd	000FFFFFFh		; mode 1C
	dd	000000000h		; mode 1D, not supported
	dd	000000000h		; mode 1E, not supported
	dd	000000000h		; mode 1F, not supported
	dd	000000000h		; mode 20, not supported
	dd	000000000h		; mode 21, not supported
	dd	000FFFFFFh		; mode 22
	dd	000FFFFFFh		; mode 23
	dd	000FFFFFFh		; mode 24
	dd	000000000h		; mode 25, not supported
	dd	000000000h		; mode 26, not supported
	dd	000FFFFFFh		; mode 27
	dd	000FFFFFFh		; mode 28
	dd	0FFFFFFFFh		; mode 29
	dd	000000000h		; mode 2A, not supported
	dd	000000000h		; mode 2B, not supported
	dd	000000000h		; mode 2C, not supported
	dd	000000000h		; mode 2D, not supported
	dd	0FFFFFFFFh		; mode 2E
;*!A + insertion ends


; Mask for 2nd half video memory restore
VDD_Rest2Msk	label	dword
	dd	000000000h		; mode 0, not supported [Mode 1 used]
	dd	000000000h		; mode 1
	dd	000000000h		; mode 2, not supported [Mode 3 used]
	dd	000000000h		; mode 3
	dd	000000000h		; mode 4
	dd	000000000h		; mode 5
	dd	000000000h		; mode 6
	dd	000000000h		; mode 7
	dd	000000000h		; mode 8, not supported
	dd	000000000h		; mode 9, not supported
	dd	000000000h		; mode A, not supported
	dd	000000000h		; mode B, not supported
	dd	000000000h		; mode C, not supported
	dd	0FFFFFFFFh		; mode D
	dd	0FFFFFFFFh		; mode E
	dd	000FF00FFh		; mode F
	dd	0FFFFFFFFh		; mode 10
	dd	000000003h		; mode 11
	dd	0FFFFFFFFh		; mode 12
	dd	0000000FFh		; mode 13
;*!A + insertion begins
	dd	000000000h		; mode 14, not supported
	dd	000000000h		; mode 15, not supported
	dd	000000000h		; mode 16, not supported
	dd	000000000h		; mode 17, not supported
	dd	000000000h		; mode 18
	dd	000000000h		; mode 19
	dd	000000000h		; mode 1A
	dd	000000000h		; mode 1B
	dd	000000000h		; mode 1C
	dd	000000000h		; mode 1D, not supported
	dd	000000000h		; mode 1E, not supported
	dd	000000000h		; mode 1F, not supported
	dd	000000000h		; mode 20, not supported
	dd	000000000h		; mode 21, not supported
	dd	000000000h		; mode 22
	dd	000000000h		; mode 23
	dd	000000000h		; mode 24
	dd	000000000h		; mode 25, not supported
	dd	000000000h		; mode 26, not supported
	dd	000000000h		; mode 27
	dd	000000000h		; mode 28
	dd	0FFFFFFFFh		; mode 29,
	dd	000000000h		; mode 2A, not supported
	dd	000000000h		; mode 2B, not supported
	dd	000000000h		; mode 2C, not supported
	dd	000000000h		; mode 2D, not supported
	dd	0FFFFFFFFh		; mode 2E
;*!A + insertion ends

Public VDD_Grb_MskTab
; Mask for memory to save for a grab
VDD_Grb_MskTab	LABEL DWORD
	DD	000000001h		; mode 0, not supported [Mode 1 used]
	DD	000000001h		; mode 1, 40x25 alpha, 2 bytes/char
	DD	000000001h		; mode 2, not supported [Mode 3 used]
	DD	000000001h		; mode 3, 80x25 alpha, 2 bytes/char
	DD	00000000Fh		; mode 4, 320x200x2 graphics
	DD	00000000Fh		; mode 5, 320x200x2 graphics
	DD	00000000Fh		; mode 6, 640x200x1 graphics
	DD	00000000Fh		; mode 7, 80x25 alpha, 2 bytes/char
	DD	000000000h		; mode 8, not supported
	DD	000000000h		; mode 9, not supported
	DD	000000000h		; mode A, not supported
	DD	000000000h		; mode B, not supported
	DD	000000000h		; mode C, not supported
	DD	003030303h		; mode D, 320x200 graphics, 4 32k planes
	DD	00F0F0F0Fh		; mode E, 640x200 graphics, 4 32k planes
	DD	0007F007Fh		; mode F, 640*350 graphics, 2 28k planes
	DD	07F7F7F7Fh		; mode 10,640*350 graphics, 4 28k planes
	DD	0000000FFh		; mode 11, 640x480 graphics, 1 38k pln
	DD	0FFFFFFFFh		; mode 12, 640x480 graphics, 4 38k plns
	DD	0000000FFh		; mode 13, 320x200x8 graphics, 1 64k pln
;*!A + insertion begins
	dd	000000000h		; mode 14, not supported
	dd	000000000h		; mode 15, not supported
	dd	000000000h		; mode 16, not supported
	dd	000000000h		; mode 17, not supported
	dd	0000000FFh		; mode 18, 132x43 alpha, 2 bytes/char
	dd	0000000FFh		; mode 19, 132x25 alpha, 2 bytes/char
	dd	0000000FFh		; mode 1A, 132x28 alpha, 2 bytes/char
	dd	0000000FFh		; mode 1B, 132x50 alpha, 2 bytes/char
	dd	0000000FFh		; mode 1C, 132x60 alpha, 2 bytes/char
	dd	000000000h		; mode 1D, not supported
	dd	000000000h		; mode 1E, not supported
	dd	000000000h		; mode 1F, not supported
	dd	000000000h		; mode 20, not supported
	dd	000000000h		; mode 21, not supported
	dd	0000000FFh		; mode 22, not supported [Mode 18 used]
	dd	0000000FFh		; mode 23, not supported [Mode 19 used]
	dd	0000000FFh		; mode 24, not supported [Mode 1A used]
	dd	000000000h		; mode 25, not supported
	dd	000000000h		; mode 26, not supported
	dd	0000000FFh		; mode 27, not supported [Mode 1B used]
	dd	0000000FFh		; mode 28, not supported [Mode 1C used]
	dd	0FFFFFFFFh		; mode 29, 800x600 graphics, 4 60k plns
	dd	000000000h		; mode 2A, not supported
	dd	000000000h		; mode 2B, not supported
	dd	000000000h		; mode 2C, not supported
	dd	000000000h		; mode 2D, not supported
	dd	0FFFFFFFFh		; mode 2E, 640x480x8 graphics, ? 64k pln
;*!A + insertion ends

VxD_DATA_ENDS

VxD_CODE_SEG
;******************************************************************************
;VDD_Save		Save display state
;
;DESCRIPTION:
;	Saves memory and current controller state when detaching VM from
;	physical display adapter.
;
;ENTRY: EBX = VM_Handle
;	EDI = VDD control block data ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI
;
;==============================================================================
BeginProc VDD_Save,PUBLIC

Assert_VDD_ptrs ebx,edi

; Save video state
	call	VDD_Scrn_Off			; Turn off screen
	call	VDD_SR_Setup			; Get set for save
	call	VDD_Get_Mode			; VDD_ModeEGA = mode
	VMMCall Test_Sys_VM_Handle		; Q: SYS VM?
	jz	SHORT VS_Ex			;   Y: Don't save memory
	mov	esi,[VDD_PhysA0000]
	stc
	call	VDD_SRAM			;   N: Save VM's memory
VS_Ex:
	ret
EndProc VDD_Save

;******************************************************************************
;VDD_Backgrnd_Event
;
;DESCRIPTION:
;	Informs VM that it is not running with the display (System VM only!)
;
;ENTRY: EBX = VM_Handle
;	EDI = VDD control block data ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI
;
;==============================================================================
BeginProc VDD_Backgrnd_Event

	pushad
	mov	edi,edx
	cmp	ebx,[Vid_VM_Handle]		; Q: VM still attached?
	jnz	SHORT VEB_Detached		;   N: Set up before INT 2F

	btr	[Vid_Flags],fVid_CritBit	; Q: In VDD critical section?
	jnc	SHORT VEB_Normal		;   N: Normal INT 2F
	mov	eax, -Critical_Section_Boost
	VMMCall Adjust_Exec_Priority		;   Y: End Critical section

VEB_Detached:
	call	VDD_Mem_Chg
	call	VDD_Mem_Null			; Null mem for bogus INT 2F
	call	VEB_CallApp
	call	VDD_Mem_Disable 		; Force remap later
	popad
	ret

VEB_Normal:
	mov	eax,(Time_Critical_Boost - 1)
	VMMCall Adjust_Exec_Priority
	call	VEB_CallApp

; Save the state of the attached VM
;   Note that the Vid_VM_Handle must not be cleared until the attached
;	VM's state is saved.
	call	VDD_Save			; Save attached VM's state
	mov	[Vid_VM_Handle],0

; Set up for background
	call	VDD_IO_SetTrap			; Set up IO trapping
	call	VDD_Mem_Disable 		; Force remap of memory

; Set up restore event for VM with focus
	call	VDD_Do_Restore
	mov	eax,-(Time_Critical_Boost - 1)
	VMMCall Adjust_Exec_Priority

	popad
	ret

VEB_CallApp:
	Push_Client_State
	VMMcall Begin_Nest_Exec
	mov	[ebp.Client_AX], 4001h
	mov	eax,2Fh
	VMMcall Exec_Int			; VM detaches from display
	VMMcall End_Nest_Exec
	Pop_Client_State
	ret
EndProc VDD_Backgrnd_Event


;******************************************************************************
;VDD_Restore		Restore the display state
;
;DESCRIPTION:
;	This routine sets up an event to restore the video state for the
;	focus VM.
;
;ENTRY: EBX = focus VM handle
;	EDI = focus VM VDD CB ptr
;
;EXIT:	none
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_Restore,PUBLIC

Assert_VDD_ptrs ebx,edi
IFDEF	DEBUG
	cmp	ebx, [VDD_Focus_VM]
	je	SHORT VR_D00
Debug_Out "VDD:Restore called with vm #ebx which isn't the focus!!"
VR_D00:
ENDIF

	btr	[edi.VDD_Flags],fVDD_WaitAttBit
	jnc	SHORT VSF_03
	VMMCall Resume_VM
IFDEF	DEBUG
	jnc	SHORT VSF_D0
Debug_Out "ERROR: VDD:Cannot resume VM with focus!!"
VSF_D0:
ENDIF
VSF_03:
	cmp	[VDD_Rest_Event_Handle],0	; Q: Restore pending?
	jnz	SHORT VR_Exit			;   Y: All done
	push	edx
	push	esi
	mov	edx,edi
	mov	esi,OFFSET32 VDD_Restore_Event
	VMMCall Schedule_VM_Event
	mov	[VDD_Rest_Event_Handle],esi
	pop	esi
	pop	edx
VR_Exit:
	ret
EndProc VDD_Restore


;******************************************************************************
;VDD_Do_Restore
;
;DESCRIPTION:
;	This routine cancels the DON'T RESTORE request.
;
;ENTRY: none
;
;EXIT:	none
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_Do_Restore,PUBLIC
	mov	[VDD_Rest_Event_Handle],0	; Disable restore events
	jmp	VDD_Global_Restore
EndProc VDD_Do_Restore

;******************************************************************************
;VDD_Dont_Restore
;
;DESCRIPTION:
;	This routine cancels any restore event for the specified VM and prevents
;	further restore events.
;
;ENTRY: none
;
;EXIT:	none
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_Dont_Restore,PUBLIC
	pushad
	mov	ebx,[VDD_Focus_VM]
	call	VDD_Cancel_Restore
	or	eax,-1
	mov	[VDD_Rest_Event_Handle],eax	; Disable restore events
	popad
	ret
EndProc VDD_Dont_Restore

;******************************************************************************
;VDD_Cancel_Restore
;
;DESCRIPTION:
;	This routine cancels any restore event for the specified VM.
;
;ENTRY: EBX = VM handle of current or previous focus VM, which might have
;	      a restore event scheduled.
;
;EXIT:	none
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_Cancel_Restore,PUBLIC
	push	esi
	xor	esi,esi
	xchg	esi,[VDD_Rest_Event_Handle]
	inc	esi
	jz	SHORT VCR_No_Event
	dec	esi
	jz	SHORT VCR_No_Event
	VMMCall Cancel_VM_Event 		; Cancel restore of attached VM
VCR_No_Event:
	pop	esi
	ret
EndProc VDD_Cancel_Restore

;******************************************************************************
;VDD_Restore_Event	Restore the display state
;
;DESCRIPTION:
;	This routine is a VM event procedure. It is called for a VM that
;	needs to be restored. By examining the VDD state, it will decide to
;	restore the memory or the controller state.
;	If the current VM is the one to be restored, this routine can be
;	called directly, short circuiting the event mechanism.
;
;ENTRY: EBX = current VM handle
;	EDX = current VM VDD ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI, EDI
;
;==============================================================================
BeginProc VDD_Restore_Event

	mov	[VDD_Rest_Event_Handle],0
Assert_VDD_ptrs ebx,edx
	mov	edi,edx
	cmp	[VDD_Msg_VM], 0 		; Q: Message mode?
	jnz	VRE_Exit			;   Y: Do nothing
	cmp	ebx,[Vid_VM_HandleRun]		; Q: Already restored state?
	jz	VRE_Exit			;   Y: Do nothing
	cmp	ebx,[Vid_VM_Handle]		; Q: Just the controller state?
	jz	VRE_04				;   Y: Do ctlr state restore
IFDEF	DEBUG
	cmp	[Vid_VM_Handle],0
	jz	SHORT VRE_D01
Debug_Out   "VDD: Restore when another VM attached to display!!"
VRE_D01:
ENDIF
	mov	[Vid_VM_Handle],ebx		; Set new handle
	call	VDD_SR_Setup			; Set up for restore
	call	VDD_Scrn_Off			; Turn off the CRT
	call	VDD_IO_SetTrap			; Set up I/O trapping
	call	VDD_Get_Mode			; AL = mode
	call	VDD_Mem_Physical		; Remap physical memory
	call	VDD_RestCRTC			; Restore display (CRTC)
	mov	esi,[VDD_PhysA0000]		; EDI = start of VRAM
	movzx	eax,[edi.VDD_ModeEGA]
	VMMCall Test_Sys_VM_Handle		;Q: SYS VM?
	jnz	SHORT VRE_00			;   N: Restore the memory
	call	VDD_Clear_RAM			;   Y: Just clear the memory
	jmp	SHORT VRE_02
VRE_00:
	xor	edx,edx 			; assume only first 32k
	test	[edi.VDD_Flags],fVDD_256	; Q: Special 256k VM?
	jz	SHORT VRE_01			;   N: Restore <4*32k
	mov	edx,VDD_Rest2Msk[eax*4] 	;   Y: EDX = extended pages mask
VRE_01:
	push	ebp
	mov	ebp,VDD_RestMsk[eax*4]		; Get mask for first 32k pages
	call	VDD_Restore_RAM
	pop	ebp

VRE_02:
	and	[Vid_Flags],NOT fVid_DOff	; Cancel global display off
	call	VDD_RestCtlr			; Restore mem access, indices
	mov	[edi.VDD_DirtyPages],0		; Clear pages mod'd
	mov	[edi.VDD_DirtyPages2],0
	call	VDD_Global_Restore		; If necessary, set 2nd EGA

	VMMCall Test_Sys_VM_Handle
	jne	SHORT skip_bkgnd_notify2

	xor	eax,eax 			; No priority boost
						; EBX = VM handle
	mov	ecx, PEF_Wait_For_STI+PEF_Wait_Not_Crit
	mov	edx,ebx 			; EDX = VM handle
	mov	esi,OFFSET32 VDD_FGrnd_Notify
	VMMCall Call_Priority_VM_Event

skip_bkgnd_notify2:
	and	[edi.VDD_Flags],NOT fVDD_NTSave ; Reinitialize saved flag
VRE_Exit:
	ret

VRE_04:
; Restore just the registers modified by background VMs
	call	VDD_SR_Setup			; Set up for restore
	call	VDD_RestCtlr			; Restore mem access, indices

	jmp	VRE_Exit
;
; Tell app no longer in background
BeginProc VDD_FGrnd_Notify
	mov	ebx,edx
	Push_Client_State
	VMMcall Begin_Nest_Exec
	mov	[ebp.Client_AX], 4002h
	mov	eax,2Fh
	VMMcall Exec_Int			; VM reinitializes display
	VMMcall End_Nest_Exec
	Pop_Client_State
	ret
EndProc VDD_FGrnd_Notify



EndProc VDD_Restore_Event

;******************************************************************************
;VDD_Save2		 Save 2nd EGA display state
;
;DESCRIPTION:
;	Saves the state of the 2nd EGA.
;
;ENTRY: EDI = VDD CB ptr of VM running in 2nd EGA
;
;EXIT:	none
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_Save2, PUBLIC

Assert_VDD_ptrs ebx,edi
; For notrap case, tell VM to save registers
	pushad
	mov	ebx,edi
	sub	ebx,[VDD_CB_Off]		; EBX = VM handle
	call	VDD_SR_Setup			; Get set for save
	call	VDD_Get_Mode			; VDD_ModeEGA = mode
	mov	esi,[VDD_Phys2EGA]		; ESI = start of physical VRAM
	stc
	call	VDD_SRAM			; EGA mode save
VS2_Exit:
	popad
	ret
EndProc VDD_Save2


;******************************************************************************
;VDD_Restore2		Restore the 2nd EGA display state
;
;DESCRIPTION:
;	This routine sets up an event to restore the video state for the
;	2nd EGA VM
;
;ENTRY: EBX = VM handle to be attached to 2nd EGA
;	EDI = VM VDD CB ptr
;
;EXIT:	none
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_Restore2,PUBLIC

	cmp	[VDD_Rest2_Event_Handle],0
	jnz	SHORT VR2_Exit
	push	edx
	push	esi
	mov	edx,edi
	mov	esi,OFFSET32 VDD_Restore2_Event
	VMMCall Schedule_VM_Event
	mov	[VDD_Rest2_Event_Handle],esi
	pop	esi
	pop	edx
VR2_Exit:
	ret
EndProc VDD_Restore2

;******************************************************************************
;VDD_Cancel_Restore2
;
;DESCRIPTION:
;	This routine cancels the restore event for 2nd EGA VM.
;
;ENTRY: EBX = VM handle that was attached to 2nd EGA
;	EDI = VM VDD CB ptr
;
;EXIT:	none
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_Cancel_Restore2,PUBLIC
	push	esi
	xor	esi,esi
	xchg	esi,[VDD_Rest2_Event_Handle]
	VMMCall Cancel_VM_Event 		; Cancel restore of attached VM
	pop	esi
	ret
EndProc VDD_Cancel_Restore2

;******************************************************************************
;VDD_Restore2_Event
;
;DESCRIPTION:
;	This routine is a VM event procedure. It is called for a VM that needs
;	to be restored to the 2nd EGA. By examining the VDD state, it will
;	decide to restore the memory, controller state or part of the
;	controller state. If the current VM is the one to be restored,
;	this routine can be called directly, short circuiting the event
;	mechanism.
;
;ENTRY: EBX = current VM handle
;	EDX = current VM VDD ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI, EDI
;
;==============================================================================
BeginProc VDD_Restore2_Event,PUBLIC

	mov	[VDD_Rest2_Event_Handle],0
	mov	edi,edx
IFDEF	DEBUG
	sub	edx,[VDD_CB_Off]
	cmp	edx,ebx
	jz	SHORT VER2_D000
Debug_Out   "VDD: Restore2 to not current VM!?!?!?!"
VER2_D000:
ENDIF
	cmp	ebx,[Vid_VM_HandleRun]		; Q: Already restored state?
	jz	DEBFAR VER2_Exit		;   Y: Do nothing
	cmp	ebx,[Vid_VM_Handle2]		; Q: Just the controller state?
	jz	SHORT VER2_01			;   Y: Do ctlr state restore
IFDEF	DEBUG
	cmp	[Vid_VM_Handle2],0
	jz	SHORT VER2_D01
Debug_Out   "VDD: Restore2 when another VM attached to 2nd EGA!!"
VER2_D01:
ENDIF
	call	VDD_SR_Setup			; Set up for restore
	call	VDD_IO_SetTrap			; Set up I/O trapping
	call	VDD_Get_Mode			; AL = mode
	movzx	eax,[edi.VDD_ModeEGA]
	xor	edx,edx 			; Get mask for extended pages
	push	ebp
	mov	ebp,VDD_RestMsk[eax*4]		; Get mask for first 32k pages
	mov	esi,[VDD_Phys2EGA]		; ESI = start of physical VRAM
	call	VDD_Restore_RAM 		; Restore 2nd EGA RAM
	pop	ebp
	mov	[Vid_VM_Handle2],ebx
	mov	[edi.VDD_DirtyPages],0		; Clear pages mod'd
	mov	[edi.VDD_DirtyPages2],0
	jmp	SHORT VER2_02			; Skip SaveCtlr2(done above)
VER2_01:
; Restore just the registers modified by background VMs
	call	VDD_SR_Setup			; Set up for restore
VER2_02:
	call	VDD_Mem_Physical2		; Remap physical memory
	jmp	VDD_RestCtlr			; Restore mem access, indices
VER2_Exit:
	ret
EndProc VDD_Restore2_Event

;******************************************************************************
;VDD_Grab
;
;DESCRIPTION:
;	Copy the physical screen to pages indentified by VDD_CPg
;	and copy ctrlr state in VDD_Stt to VDD_SttCpy
;
;ENTRY: EBX = VM Handle of current VM
;
;EXIT:	If error (memory allocation), does nothing.
;	Physical VRAM saved in VRAM copy, controller state in state copy
;	Event set up for VMDOSAPP
;
;USES:	Flags, EAX, ECX, EDX, ESI, EDI
;
;==============================================================================
BeginProc VDD_Grab,PUBLIC

	mov	edi,ebx
	add	edi,[VDD_CB_Off]
	cmp	ebx,[Vid_VM_Handle]    ; Q: Attached VM?
	jnz	VG_WindGrab	       ;   N: Windowed grab
; Full screen grab
	call	VDD_Get_Mode
	cmp	eax,013h	       ; Q: Mode 13 grab?
	je	VG_GrabNotSup	       ;   Y: not allowed

	cmp	eax,02Eh	       ; Q: Mode 2E grab?
	je	SHORT VG_GrabNotSup    ;   Y: not allowed

	cmp	eax,012h
	jne	SHORT VG_ModeOK
	test	[edi.VDD_Stt.G_Misc],02h ; Q: Odd planes chained to even planes?
	jnz	SHORT VG_GrabNotSup	 ;   Y: strange mode 12 - no grabs

VG_ModeOK:
	cmp	eax,07
	je	SHORT VG_FSText
	cmp	eax,03
	ja	SHORT VG_FSGrfx

VG_FSText:
	call	VDD_SaveRegs			; Read all untrapped regs
	call	VDD_GrabTextMode
	jc	SHORT VG_Exit
	call	VDD_State_Update		; save ctrlr state in copy
	call	VDD_VMDA_Grab			; Tell VMDA about grab
	bt	DWORD PTR [edi.VDD_Stt.A_Indx],fVAI_ScOnBit
	cmc					; Q: attached VM CRT on?
	jmp	VDD_RestIndx			; Restore indices
; Graphics mode grab
VG_FSGrfx:
	call	VDD_SR_Setup			; Set up for save
	call	VDD_Get_Mode			; Need to set AL and CB.VDD_ModeEGA
						; trashed by previous call
	lea	esi,[edi.VDD_CPg]
	mov	[esi.VPH_Mode],al		; Save for VMDOSAPP
	lea	edx,[edi.VDD_Stt.CRTC]
	call	VDD_Scrn_Size			; Calculate screen size
	clc
	mov	esi,[VDD_PhysA0000]
	call	VDD_SRAM			; EGA/VGA mode grab
	jc	SHORT VG_NoGrab
	call	VDD_State_Update		; save ctrlr state in copy
	call	VDD_Mem_UpdOff
	call	VDD_RestCtlr			; Restore running VM's state
	jmp	VDD_VMDA_Grab			; Tell VMDA about grab
VG_NoGrab:
	call	VDD_RestCtlr			; Restore running VM's state
VG_Exit:
	ret

VG_GrabNotSup:
	call	VDD_Msg_CannotGrab		; on grab supported in this mode
	ret


; Grab of non-attached VM, copy memory and video state
VG_WindGrab:
Debug_Out "Windowed GRAB - should not get this - GRAB IGNORED!!"
	ret
EndProc VDD_Grab

;******************************************************************************
;
; VDD_GrabTextMode - called for text mode FS VM grabs only
;
; ENTRY: EAX = video mode
;	 EBX = Vm Handle
;	 EDI = CB ptr
;
; EXIT: CF = 1 if grab not successful (out of memory)
;	Setup VDD_CPg, copy diplayed pages into VDD_CPg
;
; USES: ECX, EDX, ESI, EAX
;
BeginProc VDD_GrabTextMode

	lea	esi,[edi.VDD_Pg]
	call	VDD_Mem_UpdOff
	movzx	eax,[esi.VPH_Mode]
	mov	[edi.VDD_CPg.VPH_Mode],al

	xor	edx,edx
	call	VDD_SetCopyMask 		; ECX = Mask for copy pages
	mov	[edi.VDD_CPg.VPH_PgAccMsk],ecx
	mov	[edi.VDD_CPg.VPH_Pg2AccMsk],edx
IFDEF	DEBUG
;Trace_Out   "VDD: Full Screen VM, Mode = #AX, Alloc mask = #ECX"
ENDIF
	push	ecx
	push	edx
	call	VDD_Mem_ACopy			; Allocate copy mem
	pop	edx
	pop	ecx
	jc	SHORT VGT_NoGrab		; No memory, exit
	call	VDD_Scrn_Off
	mov	eax,ecx
	call	VDD_CopyTextPages
;
; [esi.VPHMode] may be trashed by previous two calls - restore it.
;
	call	VDD_Get_Mode
	mov	[edi.VDD_CPg.VPH_Mode],al		; Save for VMDOSAPP
	and	[Vid_Flags],NOT fVid_DOff	; Cancel global display off
	clc
	ret
VGT_NoGrab:
	stc
	ret
EndProc VDD_GrabTextMode

;******************************************************************************
;VDD_CopyTextPages - Used for Full Screen VM grabs,text mode only
;
;DESCRIPTION:
;	    Copy displayed pages to copy memory.
;	    Copies from physical text mem to VDD_CPg pages according to mask
;	    in EAX
;
;ENTRY: EAX = Pages to copy
;	EDI = VDD CB ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI
;
BeginProc VDD_CopyTextPages

	lea	esi,[edi.VDD_CPg]		; ESI = VPH for copy pages

; Copy page at a time according to page mask in EAX
	push	ebx
	mov	ebx,edi 			; EBX = VDD CB ptr
	movzx	edi,[ebx.VDD_CPg.VPH_MState.VDA_Mem_DispPag]
	movzx	esi,[ebx.VDD_Pg.VPH_MState.VDA_Mem_DispPag]
	cld
VCTP_01:
	shr	eax,1
	jnc	SHORT VCTP_03

	push	esi
	push	edi

; ESI = address of text mode memory
	shl	esi,12
	add	esi,[VDD_PhysA0000]
	add	esi,10000H			; Assume text memory at B0000h
	cmp	[ebx.VDD_ModeEGA],7		; Q: Mono mode?
	je	SHORT VCTP_02			;   Y: memory at B0000h
	add	esi,8000H			;   N: memory at B8000h
VCTP_02:
; EDI = address of place to save memory
	movzx	edi,[ebx.VDD_CPg.VPH_MState.VDA_Mem_PgMap][edi]
IFDEF DEBUG
	cmp	edi, 0FFh
	jne	short VCTP_D01
	Debug_Out "VDD_CopyTextPages - invalid page index"
VCTP_D01:
ENDIF
	shl	edi,12
	add	edi,[ebx.VDD_CPg.VPH_MState.VDA_Mem_Addr]

	mov	ecx,1000h/4
	rep movsd				; Copy one page of memory
	pop	edi
	pop	esi
VCTP_03:
	inc	esi
	inc	edi
	or	al,al				; Q: More pages to copy?
	jnz	VCTP_01 			;   Y: go do it

	mov	edi,ebx
	pop	ebx
	ret
EndProc VDD_CopyTextPages

;******************************************************************************
;VDD_SR_Setup
;
;DESCRIPTION: Save any controller state not trapped for VM running in EGA,
;	save latches and set up registers for EGA memory access if running
;	in modes with memory addressed at A0000h or no changes if memory
;	accessed at B8000h. This is called by Save and Restore routines
;
;ENTRY: EBX = VM_Handle
;	EDI = VDD control block data ptr
;
;EXIT:	none
;
;USES:	none
;
;==============================================================================
BeginProc VDD_SR_Setup

Assert_VDD_ptrs ebx,edi, Pseudo_OK
	cmp	[Vid_VM_HandleRun],0		; Q: Running VM to save?
	jz	VDD_Pre_SR			;   N: Do Save/Restore setup
	push	ebx
	push	edi
	mov	ebx,[Vid_VM_HandleRun]
	mov	edi,ebx
	add	edi,[VDD_CB_Off]
	cmp	ebx,[Vid_VM_Handle2]		; Q: 2nd EGA app running?

	jz	SHORT VSS_00			;   Y: already have all regs
	cmp	ebx, [VDD_Msg_Pseudo_VM]	; Q: msg mode VM?
	jz	SHORT VSS_00			;   Y: already have all regs
	call	VDD_SaveRegs			;   N: Read all untrapped regs
	jc	SHORT VSS_01			; If latches saved, only setup
VSS_00:
	call	VDD_Pre_SR			; Do Save/Restore setup
	call	VDD_Save_Latches		; Save latches
	pop	edi
	pop	ebx
	ret
VSS_01:
	pop	edi
	pop	ebx
	jmp	VDD_Pre_SR			; Do Save/Restore setup
EndProc VDD_SR_Setup


;******************************************************************************
;VDD_SRAM
;
;DESCRIPTION:
;	Save physical Video RAM in main memory.
;	In odd/even plane modes, the odd planes will not be allocated since
;	the save/restore algorithm will save/recreate plane 1 from plane 0.
;
;ENTRY: EBX = VM_Handle
;	EDI = VDD control block data ptr
;	ESI = Physical start address to save from
;	CF = 1 indicates copy to VDD_Pg(Physical VM detach)
;	CF = 0 indicates copy to VDD_CPg(Physical VM Grab, mode > 6)
;
;EXIT:	CF = 1 indicates unable to save the RAM(out of memory)
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_SRAM

Assert_VDD_ptrs ebx,edi
	push	eax
	push	ecx
	push	edx
	push	esi
	jnc	VSRAM_Grab

	cmp	[edi.VDD_ModeEGA],2Eh
	jne	Short VSRAM_0

	call	Special_Save

VSRAM_0:

	call	VDD_Mem_Chg			; Q: Pages changed?
	mov	ecx,eax 			; ECX = changed memory mask
	pushfd
	call	VDD_Mem_Test_256k		; EDX = 2nd 128k pages mask
VSRAM_S0:
	popfd
	jnz	SHORT VSRAM_DoSave		;   Y: do save
	test	edx,edx 			; Q: pages changed?
	jz	SHORT VSRAM_Exit		;   N: No save
VSRAM_DoSave:					;   Y: set up for RAM save
	push	ebx
	push	esi
	lea	esi,[edi.VDD_Pg]
	movzx	eax,[edi.VDD_ModeEGA]
	push	edx
	push	ecx
	cmp	al,0Fh				; Q: Mode F save?
	je	SHORT VSRAM_Pln02		;   Y: Alloc 2 planes
	cmp	al,07h				; Q: Mode 7 save?
	je	SHORT VSRAM_Pln02		;   Y: Alloc 2 planes
	cmp	al,3				; Q: Text mode save?
	jbe	SHORT VSRAM_Pln02		;   Y: Alloc 2 planes

	cmp	al,0Bh				; Q: Text mode save?
	je	SHORT VSRAM_Pln02		;   Y: Alloc 2 planes

;*!A + insertion begins
	cmp	al,18h			;
	jb	Short VSRAM_nonSD	;

	cmp	al,29h			;
	jb	SHORT VSRAM_Pln02	;

VSRAM_nonSD:
;*!A + insertion ends

	cmp	al,6				; Q: Mode 4,5 or 6?
	ja	SHORT VSRAM_NotOddEven		;   N: Alloc all accessed
	and	ecx,0000000FFh			;   Y: Alloc only plane 0
VSRAM_Pln02:
	and	ecx,000FF00FFh			; Alloc plane 0 and 2
	xor	edx,edx 			; Don't save 2nd 32k
VSRAM_NotOddEven:
	or	[esi.VPH_PgAccMsk],ecx		; Indicate memory accessed
	or	[esi.VPH_Pg2AccMsk],edx
IFDEF	DEBUG
;	mov	edx,[esi.VPH_PgAllMsk]
;Trace_Out   "VDD:Save RAM, Mode = #AX, Dirty = #ECX, Alloc'd = #EDX"
ENDIF
	movzx	eax,[edi.VDD_ModeEGA]
	call	VDD_Mem_AMain			; Q: Allocate main mem?
	jnc	SHORT VSRAM_SaveMain		;   Y: go save it
	call	VDD_Msg_NoMainMem		;   N: Tell user save incomp.

; [esp] = flags
; [esp+4] = pages to save mask
; [esp+8] = pages to save mask
; [esp+12] = Save physical address
; [esp+16] = VM handle
VSRAM_SaveMain:
	mov	eax,[edi.VDD_Pg.VPH_PgAllMsk]
	not	eax
	and	[edi.VDD_DirtyPages],eax	; Clear mask of mod'd dirty
	mov	eax,[edi.VDD_Pg.VPH_Pg2AllMsk]	;	pages we will save
	not	eax
	and	[edi.VDD_DirtyPages2],eax
	mov	ebx,esi 			; EBX = VPH struc to save into
	pop	ecx				; ECX,EDX = save mask
	pop	edx
	pop	esi				; ESI = start of physical VRAM
VSRAM_Save:
;;;Debug_Out "VDD: Save #ECX,#EDX at #ESI into #EBX"
	call	VDD_Save_RAM
	pop	ebx
VSRAM_Exit:
	clc
VSRAM_Quit:
	pop	esi
	pop	edx
	pop	ecx
	pop	eax
	ret					; Exit, all done saving RAM

; Here on out of memory for allocation of main memory for video save
VSRAM_NoMain:
	or	[edi.VDD_EFlags],fVDE_NoMain	; Missing main memory
	cmp	[edi.VDD_CPg.VPH_PgCnt],0	; Q: Any copy mem allocated?
	jz	SHORT VSRAM_SaveMain		;   N: No recovery possible
	call	VDD_Mem_DCopy			; Delete all of the copy mem
	bts	[edi.VDD_EFlags],fVDE_NoCopyBit ; Missing copy memory
	jc	SHORT VSRAM_NM0 		; User already told
	call	VDD_Msg_NoCopyMem		; Tell user missing copy memory
VSRAM_NM0:
	movzx	eax,[edi.VDD_ModeEGA]
	call	VDD_Mem_AMain			; Q: Allocate main mem success?
	jnc	SHORT VSRAM_SaveMain		;   Y: Go save the memory
	call	VDD_Msg_NoMainMem		;   N: Tell the user and then
	jmp	VSRAM_SaveMain			;	Go save the memory

; Set up RAM for grab
VSRAM_Grab:
	mov	ecx,VDD_Grb_MskTab[eax*4]
	xor	edx,edx
	cmp	al, 11h
	jb	short vga_msk_done
	mov	edx,03
	je	short vga_msk_done
	mov	edx, 03030303h
vga_msk_done:
	mov	[edi.VDD_CPg.VPH_PgAccMsk],ecx	; Alloc just enough
	mov	[edi.VDD_CPg.VPH_Pg2AccMsk],edx
IFDEF	DEBUG
;Trace_Out   "VDD:Grab RAM, Mode = #AX, Alloc mask = #ECX"
ENDIF
	push	ebx
	push	esi
	push	edx
	push	ecx
	call	VDD_Mem_ACopy			; Allocate copy mem
	jc	SHORT VSRAM_NoGrab		; No memory, exit
	call	VDD_Scrn_Off			; Turn off the CRT
	and	[Vid_Flags],NOT fVid_DOff	; Video on when restore ctlr
	movzx	eax,WORD PTR [edi.VDD_Stt.C_AddrH]
	xchg	ah,al				; ECX = display start w/in plane
	pop	ecx				; ECX,EDX = save mask
	pop	edx
	pop	esi				; ESI = start of physical VRAM
	add	esi,eax 			; ESI = display start address
	lea	ebx,[edi.VDD_CPg]		; EBX = where to save it
	cmp	[edi.VDD_ModeEGA],6		; Q: Odd/Even mode?
	jae	VSRAM_Save			;   N: Go do save
	mov	ch,cl				;   Y: Save even plane also
	jmp	VSRAM_Save
; Not enough grab memory, return error
VSRAM_NoGrab:
	add	esp,16
	stc
	jmp	VSRAM_Quit
EndProc VDD_SRAM

;******************************************************************************
;VDD_Save_RAM	    Save video RAM
;
;DESCRIPTION:
;	In odd/even plane modes, the odd planes will not be allocated since
;	the save/restore algorithm will save/recreate plane 1 from plane 0.
;
;ENTRY: EBX = VPH structure pointer
;	EDI = VDD control block data ptr
;	ESI = Video RAM address
;	ECX,EDX = bit map of pages to save
;	DS, ES = valid segment selectors
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI
;
;==============================================================================
BeginProc VDD_Save_RAM
;Trace_Out "Save_Ram #EDI"
	push	ebp
	push	edi
	mov	ebp,ecx
	push	esi				; [esp] = VRAM address
	mov	al,[edi.VDD_ModeEGA]
	mov	[ebx.VPH_Mode],al		; Mem will be this mode
	mov	eax,ebp
	and	ebp,[ebx.VPH_PgAllMsk]		; Only save pages that exist
	and	edx,[ebx.VPH_Pg2AllMsk]

;*!A + insertion begins
	cmp	[ebx.VPH_Mode],18h	;
	jb	Short srer_nonSD	;

	cmp	[ebx.VPH_Mode],28h	;
	jbe	SHORT srer00		;

srer_nonSD:
;*!A + insertion ends

	cmp	[ebx.VPH_Mode],7		; Q: odd/even mode?
	je	SHORT srer00			;   Y: Save odd plane also
	cmp	[ebx.VPH_Mode],0Bh		; Q: odd/even mode?
	je	SHORT srer00			;   Y: Save odd plane also
	cmp	[ebx.VPH_Mode],6		; Q: odd/even mode?
	jae	SHORT srer0			;   N: continue with mask
srer00:
	xor	edx,edx
	and	eax,0FF00h			;   Y: Save odd plane also
	shr	eax,8
	and	eax,[ebx.VPH_PgAllMsk]		; Save existing plane 0 pgs.
	shl	eax,8
	or	ebp,eax 			;   but set save mask to both

srer0:
						; [esp+4] = VRAM address
	push	edx				; [esp] = extended mask
	cmp	[ebx.VPH_Mode], 13h
	jne	SHORT srer0a
	mov	edx, pSeqIndx
	mov	al, 4
	out	dx, al
	IO_Delay
	inc	dl
	in	al, dx
	IO_Delay
	or	al, fSeq4Chain4
	out	dx, al
	IO_Delay
srer0a:
	mov	edx,pGrpIndx
	xor	eax,eax 			; Start with plane 0
	cld

srer1:
	;
	; select next plane
	;
	mov	al,4
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,ah
	out	dx,al
	IO_Delay
	dec	dl

	xor	al,al				; Zeroeth page in plane
	mov	esi,[esp+4]			; ESI = VRAM address
srer2:
	shr	ebp,1				; Q: This page modified?
	jnc	SHORT srer5			;   N: go do next
	cmp	ah,1				; Q: Plane one?
	jz	srerOddEven			;   Y: Check for odd/even mode
srer3:
	push	eax
	xor	al,al
	shr	eax,5				; EAX = 8*plane number
	add	al, BYTE PTR [esp]		; Add in page within plane
	mov	al,[ebx.VPH_MState.VDA_Mem_PgMap][eax]
						; EAX = page number desired
IFDEF	DEBUG
	test	al,al
	jns	SHORT srer_dbg0
Debug_Out   "Save to unallocated extended memory page"
srer_dbg0:
ENDIF
	shl	eax,12				; EAX = linear offset to page
	mov	edi,eax
	add	edi,[ebx.VPH_MState.VDA_Mem_Addr] ; EDI = destination
	mov	ecx,1000h			; ECX = count of bytes
	rep movsb				; Move the memory
	sub	esi,1000h
	pop	eax
srer5:
	add	esi,1000h			; ESI = next page address
srer6:
	inc	al
	cmp	al,8				; Q: done with all pages?
	jb	SHORT srer2			;   N: go do next
; Now do extended memory, ESI = start of 32k boundary
	xchg	ebp,[esp]
	or	ebp,ebp 			; Q: any extended mem to save?
	jz	SHORT srer9			;   N: skip
	xor	al,al				; 2nd 32k, same plane
srer7:
	shr	ebp,1				; Q: This page modified?
	jnc	SHORT srer8			;   N: go do next
	push	eax
	xor	al,al
	shr	eax,5				; EAX = 8*HRTCEnd
	add	al, BYTE PTR [esp]		; add in page within plane
	mov	al,[ebx.VPH_MState.VDA_Mem_Pg2Map][eax]
						; EAX = page number desired
IFDEF	DEBUG
	test	al,al
	jns	SHORT srer_dbg1
Debug_Out   "Save to unallocated extended memory page"
srer_dbg1:
ENDIF
	shl	eax,12				; EAX = linear offset to page
	mov	edi,eax
	add	edi,[ebx.VPH_MState.VDA_Mem_Addr] ; EDI = destination
	mov	ecx,1000h			; ECX = count of bytes
	rep movsb				; Move the memory
	sub	esi,1000h
	pop	eax
srer8:
	add	esi,1000h			; EDI = next page address
	inc	al
	cmp	al,8				; Q: done with all pages?
	jnz	SHORT srer7			;   N: go do next
srer9:
	xchg	ebp,[esp]
	inc	ah
	cmp	ah,4				; Q: Last plane?
	jnz	srer1				;   N: next

	cmp	[ebx.VPH_Mode], 13h
	jne	SHORT srer9a
	mov	edx, pSeqIndx
	mov	al, 4
	out	dx, al
	IO_Delay
	inc	dl
	in	al, dx
	IO_Delay
	and	al, NOT fSeq4Chain4
	out	dx, al
	IO_Delay
srer9a:
	add	esp,4
	pop	esi
	pop	edi
	pop	ebp
	ret
; Merge planes 0 and one(odd/even mode)
srerOddEven:

;*!A + insertion begins
	cmp	[ebx.VPH_Mode],18h
	jb	short srerOE_nonSD

	cmp	[ebx.VPH_Mode],29h
	jb	short srer10

srerOE_nonSD:
;*!A + insertion ends

	cmp	[ebx.VPH_Mode],7		; Q: odd/even mode?
	je	SHORT srer10				;   Y: save odd bytes in plane 0
	cmp	[ebx.VPH_Mode],0Bh		; Q: odd/even mode?
	je	SHORT srer10				;   Y: save odd bytes in plane 0
	cmp	[ebx.VPH_Mode],6		; Q: odd/even mode?
	jae	srer3				;   N: continue with normal save
srer10: 					;   Y: save odd bytes in plane 0
	push	eax
	xor	ah,ah
	mov	al,[ebx.VPH_MState.VDA_Mem_PgMap][eax]
						; EAX = page number desired
IFDEF	DEBUG
	test	al,al
	jns	SHORT srer_dbg3
Debug_Out   "Save to unallocated memory page, text plane 1"
srer_dbg3:
ENDIF
	shl	eax,12				; EAX = linear offset to page
	xchg	edi,eax
	add	edi,[ebx.VPH_MState.VDA_Mem_Addr] ; EDI = destination
	mov	ecx,1000h/2
srerOE_Lp:
	inc	edi
	movsb					; move an odd byte
	inc	esi
	loopd	srerOE_Lp
	pop	eax
	jmp	srer6
EndProc VDD_Save_RAM

;******************************************************************************
;VDD_Clear_RAM	  Clear EGA video RAM
;
;DESCRIPTION:
;	Clears the physical VRAM. The application has indicated that it
;	can save/restore its entire state. We clear the RAM for esthetics.
;	Assume that VM displays the first page of memory (A0000-A7FFF) and
;	in some modes overflowing to the second page
;
;ENTRY: EBX = VM_Handle
;	EDI = VDD control block data ptr
;	ESI = address of physical video RAM
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX
;
;==============================================================================
BeginProc VDD_Clear_RAM, PUBLIC

Assert_VDD_ptrs ebx,edi
	push	edi
	mov	edx,pSeqIndx
	mov	al,2
	out	dx,al
	inc	dl
	IO_Delay
	mov	al,0Fh				; Write to all planes
	out	dx,al
	IO_Delay
	mov	ecx,8000h			; Clear 32k
	mov	edi,esi
; Note that we assume that VM is not displaying 2nd 32k!!
	call	VDD_Get_Mode
	cmp	al, 10h 			;Q: hi-res VGA graphics mode?
	jb	short do_clear			;   N:
	mov	ecx, 9600h			;   Y: clear for mode 12,13
	cmp	al, 13h 			;Q: 256 color VGA mode?
	jb	short do_clear			;   N:
	add	ecx, 0FA00h			;   Y: clear for mode 13
;	test	[Vid_Flags], fVid_450		;Q: 450 line Windows driver?
;	jz	short do_clear			;   Y:
;	mov	ecx, 9000h			;   N: clear another page
do_clear:
	xor	eax,eax
	cld
	rep stosb				; Bytes so DMA can function
	pop	edi
	ret
EndProc VDD_Clear_RAM

;******************************************************************************
;VDD_Restore_RAM    Restore EGA video RAM
;
;DESCRIPTION:
;	Restores physical VRAM from VDD_Pg. Note that we don't care
;	that this sets the access bit since it is at a different PTE than
;	the one associated with the VM
;	In odd/even plane modes, the odd planes will not be allocated since
;	the save/restore algorithm will save/recreate plane 1 from plane 0.
;
;ENTRY: EBX = VM_Handle
;	EDI = VDD control block data ptr
;	ESI = address of physical video RAM
;	EBP, EDX = mask for pages of RAM to restore
;
;EXIT:
;
;USES:	Flags, EAX, ECX, EDX, ESI, EDI, EBP
;
;==============================================================================
BeginProc VDD_Restore_RAM, PUBLIC

Assert_VDD_ptrs ebx,edi
;Trace_Out "Restore_Ram #EDI"
	push	ebx				; Save VM handle
	push	edi				; Save VM's VDD CB ptr
	push	esi				; Save VRAM address
	lea	ebx,[edi.VDD_Pg]		; EBX = VPH struc ptr
	mov	eax,ebp
	and	ebp,[ebx.VPH_PgAllMsk]
	and	edx,[ebx.VPH_Pg2AllMsk]

;*!A + insertion begins
	cmp	[ebx.VPH_Mode],18h
	jb	short vrer_nonSD

	cmp	[ebx.VPH_Mode],29h
	jb	short vrer000

	cmp	[ebx.VPH_Mode],2Eh
	jne	short vrer00

	call	Special_Restore

	jmp	vrer9
vrer_nonSD:
;*!A + insertion ends

	cmp	[ebx.VPH_Mode],7		; Q: odd/even mode?
	je	SHORT vrer000			;   Y: Restore odd plane also
	cmp	[ebx.VPH_Mode],0Bh		; Q: Mode 0B?
	je	SHORT vrer000			;   Y: treat like text mode

	cmp	[ebx.VPH_Mode],6		; Q: odd/even mode?
	jae	SHORT vrer00			;   N: continue with mask
vrer000:
	xor	edx,edx
	and	eax,0FF00h			;   Y: Restore odd plane also
	shr	eax,8
	and	eax,[ebx.VPH_PgAllMsk]		; Save existing plane 0 pgs.
	shl	eax,8
	or	ebp,eax
vrer00:
	push	edx				; Save extended RAM mask
; [ESP+4] = VRAM start address
; [ESP] = page mask for 2nd 32k pages
	mov	edx,pSeqIndx

	mov	ah,1				; AH = plane mask
	mov	al, [edi.VDD_ModeEGA]
	cmp	al, 11h
	jb	SHORT restore_by_plane
	je	SHORT restore_4_planes
	cmp	al, 13h
	jne	SHORT restore_by_plane

	mov	al, 4
	out	dx, al
	IO_Delay
	inc	dl
	in	al, dx
	or	al, fSeq4Chain4
	IO_Delay
	out	dx, al
	IO_Delay
	dec	dl

restore_4_planes:
	mov	ah, 0Fh 			; if mode 11 or 13 then restore
						; the 1 saved plane into all
						; 4 planes
restore_by_plane:

	cld
vrer0:
	;
	; select next plane
	;
	mov	al,2
	out	dx,al
	inc	dl
	IO_Delay
	mov	al,ah
	out	dx,al
	IO_Delay
	dec	dl
	xor	al,al				; Zeroeth page in plane
	mov	edi,[esp+4]			; EDI = addr of physical mem

;*!A + insertion begins
	cmp	[ebx.VPH_Mode],18h
	jb	Short vrerOE_nonSD

	cmp	[ebx.VPH_Mode],29h
	jb	vrerOddEven

vrerOE_nonSD:
;*!A + insertion ends

	cmp	[ebx.VPH_Mode],7		; Q: Odd/even restore?
	je	vrerOddEven			;   Y: copy plane 0 to plane 1
	cmp	[ebx.VPH_Mode],0Bh		; Q: Mode 0B?
	je	vrerOddEven			;   Y: treat like text mode
	cmp	[ebx.VPH_Mode],6		; Q: Odd/even restore?
	jb	vrerOddEven			;   Y: copy plane 0 to plane 1
vrer1:
	shr	ebp,1				; Q: This page modified?
	jnc	SHORT vrer3			;   N: go do next
	xchg	ah,al				; AH=page, AL=plane mask
	push	eax
	bsf	eax,[esp]			; Convert map mask to plane
	shl	eax,3				; EAX = 8*plane number
	add	al, BYTE PTR [esp+1]		; add in page within plane
	mov	al,[ebx.VPH_MState.VDA_Mem_PgMap][eax]
						; EAX = page number desired
IFDEF	DEBUG
	test	al,al
	jns	SHORT vrer_dbg1
Debug_Out   "Restore from unallocated memory page"
vrer_dbg1:
ENDIF
	shl	eax,12				; EAX = linear offset to page
	mov	esi,eax
	add	esi,[ebx.VPH_MState.VDA_Mem_Addr] ; EDI = destination
	mov	ecx,1000h			; ECX = count of bytes
	rep movsb				; Move the mem(byte reps to EGA!)
	sub	edi,1000h
	pop	eax
	xchg	ah,al
vrer3:
	add	edi,1000h			; EDI = next page address
	inc	al
	cmp	al,8				; Q: done with all pages?
	jb	vrer1				;   N: go do next
vrer4:
	xchg	ebp,[esp]
	or	ebp,ebp 			; Q: Any extended pages?
	jz	SHORT vrer7			;   N: done this plane
; Now do the extended pages
	xor	al,al				; 2nd 32k, same plane
vrer5:
	shr	ebp,1				; Q: This page modified?
	jnc	SHORT vrer6			;   N: go do next
	xchg	ah,al				; AH=page, AL=plane mask
	push	eax
	bsf	eax,[esp]			; Convert map mask to plane
	shl	eax,3				; EAX = 8*plane number
	add	al, BYTE PTR [esp+1]		; add in page within plane
	mov	al,[ebx.VPH_MState.VDA_Mem_Pg2Map][eax]
						; EAX = page number desired
IFDEF	DEBUG
	test	al,al
	jns	SHORT vrer_dbg2
Debug_Out   "Restore from unallocated extended memory page"
vrer_dbg2:
ENDIF
	shl	eax,12				; EAX = linear offset to page
	mov	esi,eax
	add	esi,[ebx.VPH_MState.VDA_Mem_Addr] ; ESI = destination
	mov	ecx,1000h			; ECX = count of bytes
	rep movsb				; Move the mem(byte reps to EGA!)
	sub	edi,1000h
	pop	eax
	xchg	ah,al				; AH=page, AL=plane mask
vrer6:
	add	edi,1000h			; EDI = next page address
	inc	al
	cmp	al,8				; Q: done with all pages?
	jnz	vrer5				;   N: go do next
vrer7:
	xchg	ebp,[esp]
	shl	ah,1
	cmp	ah,10h				; last plane?
	jb	vrer0				; next
	cmp	[edi.VDD_ModeEGA], 13h
	jne	SHORT vrer8

	mov	edx,pSeqIndx
	mov	al, 4
	out	dx, al
	IO_Delay
	inc	dl
	in	al, dx
	and	al, NOT fSeq4Chain4
	IO_Delay
	out	dx, al
	IO_Delay
vrer8:
	add	esp,4
vrer9:
	pop	esi
	pop	edi
	pop	ebx
	ret

; Map plane 0 to plane 1
vrerOddEven:
	test	ah,010b 			; Q: Plane 1?
	jz	vrer1				;   N: Proceed normally
vrerOE1:
	shr	ebp,1				; Q: This page modified?
	jnc	SHORT vrerOE3			;   N: go do next
	push	eax
	xor	ah,ah				; Always page 0 memory
	mov	al,[ebx.VPH_MState.VDA_Mem_PgMap][eax]
						; EAX = page number desired
IFDEF	DEBUG
	test	al,al
	jns	SHORT vrer_dbg3
Debug_Out   "Restore from unallocated memory page (text page 1)"
vrer_dbg3:
ENDIF
	shl	eax,12				; EAX = linear offset to page
	xchg	esi,eax
	add	esi,[ebx.VPH_MState.VDA_Mem_Addr] ; ESI = source
	inc	esi
	mov	ecx,0FFFh			; ECX = count of bytes
	rep movsb				; Move mem(byte reps to EGA!)
	sub	edi,0FFFh
	pop	eax
vrerOE3:
	add	edi,1000h			; EDI = next page address
	inc	al
	cmp	al,8				; Q: done with all pages?
	jnz	SHORT vrerOE1			;   N: go do next
	jmp	vrer4				; Proceed
EndProc VDD_Restore_RAM


;******************************************************************************
;VDD_MsgRestFontAndClear
;
;DESCRIPTION:
;	This is used in message mode to restore the font and clear the memory
;
;ENTRY: none
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI
;
;==============================================================================
BeginProc VDD_MsgRestFontAndClear

	push	edi
	mov	edx,pSeqIndx
	cld
	mov	al,2
	out	dx,al
	inc	dl
	IO_Delay
	mov	al,4
	out	dx,al
	mov	esi,OFFSET32 VDD_MsgFont
	mov	edi,[VDD_PhysA0000]
	mov	ecx,FontLen/4
	rep	movsd

; Initialize memory to blanks with backgnd of [VDD_Scrn_Attr]
	mov	al,1
	out	dx,al
	mov	edi,[VDD_PhysA0000]
	mov	al, ' '
	mov	ecx,25*80*2
	rep stosb

	mov	al,10b
	out	dx,al
	mov	edi,[VDD_PhysA0000]
	mov	al, [VDD_Scrn_Attr]
	mov	ecx,25*80*2
	rep stosb

	pop	edi
	ret
EndProc VDD_MsgRestFontAndClear


;******************************************************************************
;VDD_MsgSaveFont   Save EGA font RAM
;
;DESCRIPTION:
;	This is used to save the font for message mode
;
;ENTRY: none
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI
;
;==============================================================================
BeginProc VDD_MsgSaveFont

	push	edi
	mov	edx,pGrpIndx

	cld
	mov	al,4
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,2
	out	dx,al
	mov	edi,OFFSET32 VDD_MsgFont
	mov	esi,[VDD_PhysA0000]		; EDI = start of VRAM
	mov	ecx,FontLen/4
	rep	movsd
	pop	edi
	ret
EndProc VDD_MsgSaveFont


;******************************************************************************
;VDD_RestCRTC Restore Display (CRTC) state
;
;DESCRIPTION:
;	Restore physical CRTC controller.  For paradise, there are four CRTC
;	states to restore based on all combinations of scrambled and
;	locked states.
;
;ENTRY: EBX = VM_Handle
;	EDI = VDD control block data ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX
;
;==============================================================================
BeginProc VDD_RestCRTC

Assert_VDD_ptrs ebx,edi,Pseudo_OK
	Queue_Out "VDD_RestCRTC #ebx"
	push	ebp
	push	esi
	lea	esi, [edi.VDD_Stt]

;*******
; Enable access
	mov	edx,pVGAEna
	in	al,dx
	IO_Delay
	mov	[edi.VDD_STT.V_VGAEna],al
	or	al,fVGAEna			; Make sure enable is true

	out	dx,al
	IO_Delay

	bt	[Cpq_Flags],fCPQ_ARIESBit	; Check for Aries ASIC
	jnc	Short Skip_DAC			; Jump if no Aries ASIC

	mov	edx,pGrpIndx			; Setup to graphics controller
	mov	ax,050Fh			; Setup to unlock registers
	out	dx,ax				; Unlock the COMPAQ registers
	IO_Delay				; Allow some breathing room
	mov	ah,[esi.G_SetRst][10h]		; Get the bitblt control reg.
	or	ah,08h				; Make sure all regs. unlocked
	mov	al,10h				; Setup the correct register
	out	dx,ax				; Unlock all the registers
	IO_Delay				; Allow some breathing room
	mov	edx,pDAC1			; Get the DAC 1 register port
	mov	al,[esi.VDD_CPQDAC1]		; Get the DAC 1 port value
	out	dx,al				; Setup DAC 1 port value
	IO_Delay				; Allow some breathing room
	mov	edx,pDAC2			; Get the DAC 2 register port
	mov	al,[esi.VDD_CPQDAC2]		; Get the DAC 2 port value
	out	dx,al				; Setup DAC 2 port value
	IO_Delay				; Allow some breathing room
Skip_DAC:

; Sequencer and Miscellaneous output first
	mov	edx,pSeqIndx
	cld
	xor	eax,eax
	out	dx,al
	IO_Delay
	mov	al,01				; Reset sequencer
	inc	dl
	out	dx,al
	IO_Delay
	inc	ah
	dec	dl
	push	esi
	lea	esi,[esi.S_ClMode]
	mov	ecx,S_MMode-S_ClMode+1
	mov	ebp,5				; Program ClMode and ChMap
	call	VDD_OutC_Ctrlr			;   skip Mask and MMode
	pop	esi

	xor	eax,eax
	mov	dl,(pSeqIndx AND 0FFh)
	out	dx,al
	IO_Delay
	mov	al,[esi.S_Rst]
	inc	dl
	out	dx,al				; Enable sequencer
	IO_Delay

	test	[Cpq_Flags],fCPQ_DUST + fCPQ_ARIES
	jz	Short Skip_Control		; Jump if no StarDust/Aries ASIC

	mov	edx,pGrpIndx			; Setup to graphics controller
	mov	ax,050Fh			; Setup to unlock registers
	out	dx,ax				; Unlock the COMPAQ registers
	IO_Delay				; Allow some breathing room
	mov	ah,[esi.G_SetRst][10h]		; Get the bitblt control reg.
	or	ah,08h				; Make sure all regs. unlocked
	mov	al,10h				; Setup the correct register
	out	dx,ax				; Unlock all the registers
	IO_Delay				; Allow some breathing room

	mov	ah,[esi.VDD_CPQGrp][0h] 	; Get control reg. 0 value
	mov	al,40h				; Setup the correct register
	out	dx,ax				; Setup correct control value
	IO_Delay				; Allow some breathing room
	bt	[Cpq_Flags],fCPQ_ARIESBit
	jnc	Short Skip_Control		; Jump if no Aries ASIC

	mov	edx,pControl1			; Get the control reg. port
	mov	al,[esi.VDD_CPQCTRL1]		; Get the control port value
	out	dx,al				; Setup control 1 port value
	IO_Delay				; Allow some breathing room
Skip_Control:

	mov	edx,pMiscEGA
	mov	al,[esi.V_Misc]
	out	dx,al				; Program misc output
	IO_Delay

; CRT controller
	Set3DxPorts				; Set 3Dx addressing
	or	ebp,-1				; All regs unscr, unlocked

	cld
	push	esi
.ERRE	(C_HTotal EQ 0) AND (CRTC EQ 0)

	mov	ecx,C_LnCmp-C_HTotal+1
	mov	dl,(pIndx6845Colr AND 0FFh)

; enable access CRTC
	mov	al, 11h
	out	dx, al
	IO_Delay
	inc	edx
	in	al, dx
	IO_Delay
	and	al, 7Fh
	out	dx, al
	IO_Delay
	dec	edx
	xor	eax,eax
	call	VDD_OutC_Ctrlr			; Program CRTC cond'l on EBP
	pop	esi

	test	[Cpq_Flags],fCPQ_DUST + fCPQ_ARIES
	jz	Short Skip_Overflow		; Jump if no StarDust/Aries

	mov	edx,pGrpIndx			; Setup to graphics controller
	mov	ah,[esi.VDD_CPQGrp][02h]	; Get overflow 1 register value
	mov	al,42h				; Get overflow 1 index
	out	dx,ax				; Setup overflow register 1
	IO_Delay				; Allow some breathing room

	test	[Cpq_Flags],fCPQ_ARIES		; Check for Aries ASIC
	jz	Short Skip_Overflow		; Jump if no Aries ASIC

	mov	ah,[esi.VDD_CPQGrp][11h]	; Get overflow 2 register value
	mov	al,51h				; Get overflow 2 index
	out	dx,ax				; Setup overflow register 2
	IO_Delay				; Allow some breathing room
Skip_Overflow:

;*******
; Attribute controller regs 10,12,13
	mov	edx,pAttrEGA
	mov	al,A_Mode-A_Pal
	mov	ah,[esi.A_Mode]
	call	Attr_Out
	mov	al,A_PlEna-A_Pal
	mov	ah,[esi.A_PlEna]
	call	Attr_Out
	mov	al,A_HPan-A_Pal
	mov	ah,[esi.A_HPan]
	call	Attr_Out

;*******
; Attribute controller regs 14,0-F, 11

	mov	al,A_Color-A_Pal
	mov	ah,[esi.A_Color]
	call	Attr_Out

	mov	ax,0011h			; Clear out the
	call	Attr_Out			;		overscan color

	mov	dl,(pSeqIndx AND 0FFh)
	mov	al,1
	out	dx,al
	mov	al,[esi.S_ClMode]
	inc	edx
	or	al,20h				; Turn screen on
	out	dx,al

	mov	dl,(pAttrEGA AND 0FFh)
	push	esi
	lea	esi,[esi.A_Pal]
	mov	ecx,A_Mode-A_Pal
	xor	ah,ah
	cld
VVRStt_0:
	lodsb					; Get a value
	xchg	ah,al
	call	Attr_Out			; Program it
	xchg	ah,al
	inc	ah				; next register index
	loopd	VVRStt_0			; Program next attribute
	pop	esi

	mov	al,A_OvScn-A_Pal
	mov	ah,[esi.A_OvScn]
	call	Attr_Out

;*!A - insertion begins
	push	edx			;don't destroy anything - don't know
	push	eax			;what's being used or how

	mov	dx,83C6h		;restore additional Palette controls
	mov	al,[esi.VDD_CPQPAL]	;
	out	dx,al			;

	pop	eax			;restore what we damaged
	pop	edx			;
;*!A - insertion ends

	call	VDD_Rest_DAC
	mov	dl,(pSeqIndx AND 0FFh)

	mov	al,1
	out	dx,al
	mov	al,[esi.S_ClMode]
	inc	edx
	out	dx,al				; Restore clocking mode

	Rest3?xPorts [esi.V_Misc]		; Restore 3Dx/3Bx addressing

	pop	esi
	pop	ebp
	ret

;Program palette only when CRTC not accessing it(during VRTC)
Attr_Out:
	push	eax
	push	ecx
	push	edx
	xor	ecx,ecx
	mov	edx,pStatColr
Attr_O0:
	in	al,dx				; Reset address toggle
	IO_Delay
	test	al,8
	loopdz	SHORT Attr_O0			; Only write during VRTC
	pop	edx
	pop	ecx
	pop	eax
	out	dx,al
	IO_Delay
	xchg	al,ah
	out	dx,al
	IO_Delay
	xchg	al,ah
	ret


EndProc VDD_RestCRTC


;******************************************************************************
;VDD_OutC_Ctrlr    Output values to a set of video controller regisers
;
;DESCRIPTION:
;	Outputs to video registers in sequence conditionally on bits in EBP
;
;ENTRY: AH  = controller index
;	ECX = number of registers
;	EDX = controller port
;	EBP = controller port index bit mask
;	ESI = controller registers values ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, ESI
;
;==============================================================================
BeginProc VDD_OutC_Ctrlr, PUBLIC

	cld
VDD_PSc0:
	lodsb
	shr	ebp,1
	jnc	SHORT VDD_PSc1
	xchg	ah,al
	out	dx,al				; Set index register
	IO_Delay
	xchg	ah,al
	inc	dl
	out	dx,al				; Set data register
	dec	dl
VDD_PSc1:
	inc	ah
	loopd	VDD_PSc0
	ret
EndProc VDD_OutC_Ctrlr

;******************************************************************************
;VDD_Scrn_Off		    Turn off video display for EGA
;
;DESCRIPTION:
;	turns off CRT
;
;ENTRY: EBX = VM_Handle
;
;EXIT:	none
;
;USES:	Flags, EAX
;
;==============================================================================
BeginProc VDD_Scrn_Off, PUBLIC
	push	ebx
	push	edx
	push	edi
	mov	edx,pMiscVGAIn
	in	al,dx
	mov	dl,(pStatColr AND 0FFh) 	; Assume color port addr(3Dx)
	test	al,1
	jnz	SHORT VSO_0
	mov	dl,(pStatMono AND 0FFh)
VSO_0:
	in	al,dx				; Set attribute reg to index
	IO_Delay
	mov	dl,(pAttrEGA AND 0FFh)
	cmp	[Vid_VM_HandleRun],0
	jz	SHORT VSO_01
	mov	ebx,[Vid_VM_HandleRun]
IFDEF DEBUG
	cmp	ebx, [VDD_Msg_Pseudo_VM]
	je	SHORT VSO_D00
Assert_VM_Handle ebx
VSO_D00:
ENDIF
	mov	edi,ebx
	add	edi,[VDD_CB_Off]
	bts	[Vid_Flags],fVid_DOffBit	; Q: Globally turned off?
	jc	SHORT VSO_01			;   Y: don't read the index
	in	al,dx				; Get current index
	bts	[edi.VDD_Flags],fVDD_AXRdBit	; Video saved?
	jc	SHORT VSO_01			; Already saved, don't save
	and	[edi.VDD_Stt.A_Indx],fVAI_Indx
	and	al,NOT fVAI_Indx
	or	[edi.VDD_Stt.A_Indx],al 	; Save it, preserving fVAI_Indx
VSO_01:
	xor	al,al
	out	dx,al				; Turn off the video
	IO_Delay
	pop	edi
	pop	edx
	pop	ebx
	ret
EndProc VDD_Scrn_Off


;******************************************************************************
;VDD_RestIndx	       Restore video index registers
;
;DESCRIPTION:
;	Restores video index registers, optionally leaving video off.  Leaves
;	video off when CF=1 and when CF=0 and restoring SYS VM index registers.
;
;ENTRY: EBX = VM_Handle, EDI = VM's VDD CB ptr
;	CF=1	indicates leave video off, CF = 0 indicates turn video on
;
;EXIT:
;
;USES:	Flags, EAX
;
;==============================================================================
BeginProc VDD_RestIndx, PUBLIC

Assert_VDD_ptrs ebx,edi, Pseudo_ok
;Trace_Out "RestIndx #EDI"
	push	edx
	pushfd
	and	[edi.VDD_Flags],NOT fVDD_AXRd	; indicate index reg restore
	mov	edx,pMiscVGAIn
	in	al,dx
	mov	edx,pIndx6845Colr
	test	al,1
	jnz	SHORT VRI_0
	mov	dl,(pIndx6845Mono AND 0FFh)
VRI_0:

	mov	al,[edi.VDD_Stt.C_Indx]
	out	dx,al				; Update CRTC index
	IO_Delay
	mov	dl,(pGrpIndx AND 0FFh)
	mov	al,[edi.VDD_Stt.G_Indx]
	out	dx,al				; Update Graphics ctrlrs index
	IO_Delay

	mov	dl,(pStatColr AND 0FFh) 	; Assume color port addr(3Dx)
; ZF = value tested for above (color or B/W)
	jnz	SHORT VRI_1
	mov	dl,(pStatMono AND 0FFh) 	; Assume color port addr(3Dx)
VRI_1:
	in	al,dx				; Reset Attr index/reg toggle
	IO_Delay
	mov	al,[edi.VDD_Stt.A_Indx]
	and	al,mAIndx			; assume leave video off
	popfd					; Q: Leave video off?
	push	edx
	mov	dl,(pAttrEGA AND 0FFh)
	jc	SHORT Dspy_Off			;   Y: leave video off
	test	[Vid_Flags],fVid_DOff		; Q: Globally turned off?
	jnz	SHORT Dspy_Off			;   Y: leave video off
	or	al,fVAI_ScOn			;   Y: leave video on
Dspy_Off:
	out	dx,al
	IO_Delay
	pop	edx
	test	[edi.VDD_Stt.A_Indx],fVAI_Indx	; Q: ctrlr expecting data?
	jz	SHORT Dspy_On_1 		;   Y: Leave ctrlr rdy for data
	in	al,dx				;   N: leave ctrlr rdy for index
	IO_Delay
Dspy_On_1:
	mov	dl,(pSeqIndx AND 0FFh)
	mov	al,[edi.VDD_Stt.S_Indx]
	out	dx,al				; Update Sequencer index reg.
	IO_Delay

;*******
; Restore VGA enable bit
	mov	edx,pVGAEna
	mov	al,[edi.VDD_STT.V_VGAEna]
	out	dx,al

	pop	edx
	ret

EndProc VDD_RestIndx


;******************************************************************************
;VDD_Global_Restore
;
;DESCRIPTION:
;	This routine will set up VM events to restore the VM state. It is
;	called when VDD modifies the video registers.  Note that when VDD
;	modifies the video registers, the Vid_VM_HandleRun is cleared.	It
;	will disable the 2nd EGA VM's memory, so that if the VM accesses the
;	memory, then VDD_PFault can make sure that the memory access registers
;	are reprogrammed correctly.
;
;ENTRY: none
;
;EXIT:	none
;
;USES:	Flags
;
;==============================================================================
BeginProc VDD_Global_Restore,PUBLIC
;Trace_Out "Global Restore"
	pushad

	cmp	[VDD_Msg_VM], 0 		;Q: message mode?
	jne	SHORT VGR_01			;   Y: No restore necessary

	mov	ebx,[VDD_Focus_VM]
	cmp	ebx,[Vid_VM_HandleRun]		; Q: Focus VM in registers?
	jz	SHORT VGR_01			;   Y: No restore necessary
	mov	edi,ebx
	add	edi,[VDD_CB_Off]
	call	VDD_Restore			;   N: Set up event to restore
VGR_01:
	mov	ebx,[Vid_VM_Handle2]
	or	ebx, ebx			; Q: 2nd EGA running?
	jz	SHORT VGR_02			;   N: All done
						;   Y: restore regs later
; We need to restore 2nd EGA VM to registers before any memory access is done

	cmp	ebx,[Vid_VM_HandleRun]		; Q: 2nd EGA VM in registers?
	jz	SHORT VGR_02			;   Y: All done
	mov	edi,ebx
	add	edi,[VDD_CB_Off]
	call	VDD_Mem_Chg			; Remember pages modified
	call	VDD_Mem_Disable 		; Force trap w/mem access
VGR_02:
	popad
	ret
EndProc VDD_Global_Restore

;******************************************************************************
;VDD_Pre_SR		      Set up EGA for video RAM Save/Restore
;
;DESCRIPTION:
;	Programs registers that affect CPU addressing, ready for saving or
;	restoring the video memory.
;
;ENTRY: [Vid_VM_Handle] = VM with CRT
;	EDI = VDD CB ptr for VM we are saving or restoring
;
;EXIT:	none
;
;USES:	Flags, EAX, EDX
;
;==============================================================================
BeginProc VDD_Pre_SR
IFDEF DEBUG
	push	ebx
	mov	ebx, edi
	sub	ebx, [VDD_CB_Off]
Assert_VDD_ptrs ebx,edi,Pseudo_OK
	pop	ebx
ENDIF

	push	ebx
	mov	ebx,edi
	cmp	[Vid_VM_Handle],0		; Q: Attached VM exist?
	jz	SHORT VPSR_00			;   N: Use running VM bits
	mov	ebx,[Vid_VM_Handle]
	add	ebx,[VDD_CB_Off]		;   Y: EBX = VDD ptr attached VM
VPSR_00:
;Trace_Out "Pre_SR #EBX"

	btr	[Vid_Flags], fVid_MsgRBit	; out of msg mode
	jc	SHORT VPSR_restore
	xor	eax, eax
	xchg	eax, [Vid_VM_HandleRun] 	; No VM owns regs now
	or	eax, eax
	jz	SHORT VPSR_01
VPSR_restore:
	call	VDD_Global_Restore
VPSR_01:

	cmp	[ebx.VDD_ModeEGA],2Eh
	jne	Short Pre_SR_Cont

	mov	edx,pGrpIndx		; Get graphics controller index port
	mov	al,40h			; Point to COMPAQ
	out	dx,al			;		  control register
	inc	dl			; Increment to the data port
	in	al,dx			; Read the current control value
	and	al,0FDh 		; Make sure
	or	al,01h			;	    view is
	out	dx,al			;		    packed pixel (256)

	jmp	Pre_SR_Exit

Pre_SR_Cont:
	lea	ebx,[ebx.VDD_Stt]
;*******
; Enable access to VGA
	mov	edx,pVGAEna
	in	al,dx
	IO_Delay
	mov	[edi.VDD_STT.V_VGAEna],al
	or	al,fVGAEna			; Make sure enable is true
	out	dx,al
	IO_Delay

; Set up Sequencer for sequential addressing at A000 for 64k
	mov	edx,pSeqIndx
	mov	al,04h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[ebx.S_MMode]
	and	al,1
	or	al,06h
	out	dx,al
	IO_Delay

; set enable Set/Reset to disable(write CPU data)
	mov	edx,pGrpIndx
	mov	al,01h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,00h
	out	dx,al
	IO_Delay
	dec	dl

; set raster OP to write data unmodified
	mov	al,03h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,00h
	out	dx,al
	IO_Delay
	dec	dl

; set read mode 0, write mode 0
	mov	al,05h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[ebx.G_Mode]
	and	al,60h				; Preserve CRTC Shift bit
						;   and Shift 256 bit
	out	dx,al
	IO_Delay
	dec	dl

; set map to start at A0000H
	mov	al,06h
	out	dx,al
	IO_Delay
	inc	dl

	mov	al,[ebx.G_Misc]
	and	al,1				; Preserve grap/char mode bit
	or	al,04h
;	mov	al,05h				; for bug in Tseng Lab VGA
	out	dx,al
	IO_Delay
	dec	dl

; set bit mask to write all CPU data bits
	mov	al,08h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,0FFh
	out	dx,al
	IO_Delay
	dec	dl
Pre_SR_Exit:
	pop	ebx

	ret
EndProc VDD_Pre_SR

;******************************************************************************
;VDD_SaveMsgStt
;
;DESCRIPTION:
;	Updates VDD_MsgStt with current VM state and VDD_MsgFont with FONT RAM.
;
;ENTRY: EBX = Handle of VM being saved/restored
;	EDI = VDD ptr of VM being saved/restored
;
;EXIT:	none
;
;USES:	Flags, EAX, EDX
;
;==============================================================================
BeginProc VDD_SaveMsgStt, PUBLIC
	pushad
	call	VDD_Scrn_Off			; Turn off the CRT
	call	VDD_SR_Setup			; Set up calls VDD_SaveRegs

	push	edi
	lea	esi,[edi.VDD_DAC]
	lea	edi, [VDD_Msg_Pseudo_CB.VDD_DAC]
	mov	ecx, (VDD_DAC_Pad2+2-VDD_DAC) / 4
.ERRNZ (VDD_DAC_Pad2+2-VDD_DAC) MOD 4
	cld
	rep movsd				; Save DAC regs
	mov	edi, [esp]			; restore edi value
	lea	esi,[edi.VDD_Stt]
	lea	edi, [VDD_Msg_Pseudo_CB.VDD_Stt]
	mov	ecx, (SIZE EGA_State_struc) / 4
.ERRNZ (SIZE EGA_State_struc) MOD 4
	rep movsd				; Save adapter regs
	pop	edi
	call	VDD_MsgSaveFont 		; Save the font

	and	[Vid_Flags],NOT fVid_DOff	; Cancel global display off
	call	VDD_RestCtlr			; Restore mem access, indices
	popad
	ret
EndProc VDD_SaveMsgStt

;******************************************************************************
;VDD_RestMsgStt
;
;DESCRIPTION:
;	Restores VDD_MsgStt to video adapter
;
;ENTRY: EBX = Handle of VM being switched to message mode
;	EDI = VDD ptr of VM being switched to message mode
;
;EXIT:	none
;
;USES:	Flags, EAX, EDX
;
;==============================================================================
BeginProc VDD_RestMsgStt, PUBLIC

	or	[Vid_Flags],fVid_MsgA		; Set message mode Init
	call	VDD_Scrn_Off			; Turn off the CRT
	call	VDD_SR_Setup			; Set up for restore
	call	VDD_RestCRTC			; Set display for msg mode
	call	VDD_MsgRestFontAndClear 	; Restore the font and clear mem
	call	VDD_Global_Restore		; If necessary, set 2nd EGA
	and	[Vid_Flags],NOT fVid_DOff	; Cancel global display off
	call	VDD_RestCtlr			; Restore mem access, indices

; When in message state, use pseudo VM handle

	mov	eax, [VDD_Msg_Pseudo_VM]
	mov	[Vid_VM_Handle], eax

	ret
EndProc VDD_RestMsgStt


;******************************************************************************
;VDD_Save_Latches	      Set up EGA for video RAM save
;
;DESCRIPTION:
;	Writes latches at VDD_Latch_Addr then does reads them from each
;	of the four planes and saves the values. Assumes that
;	VDD_Pre_SR has been called to set up registers.
;
;ENTRY: [Vid_VM_Handle] = VM with CRT
;	EDI = VDD ptr of VM to save latches to (most recently running VM)
;
;EXIT:
;
;USES:	Flags, EAX, EDX
;
;==============================================================================
BeginProc VDD_Save_Latches

	test	[edi.VDD_Stt.G_Misc],8		; Q: Graphics mode, not CGA?
	jz	SHORT VSL_01			;   Y: Save latches
VSL_00:
	ret					;   N: Skip save latches
VSL_01:
	push	ebx
	push	ecx
	push	esi
	push	edi
	mov	ebx,[Vid_VM_Handle]
	add	ebx,[VDD_CB_Off]		; EBX = VDD ptr attached VM
	lea	ebx,[ebx.VDD_Stt]
	cmp	[Vid_VM_Handle],0		; Q: Attached VM exist?
	jnz	SHORT VSL_02			;   Y: attached or msg VM bits
	lea	ebx,[edi.VDD_Stt]		;   N: Use running VM bits
VSL_02:
;;;	jmp	SHORT VSL_032
;;;	VMMCall Begin_Critical_Section
VSL_032:
;Trace_Out "SaveLatches #EBX"
IFDEF	DEBUG
	mov	[Latches_VM],ebx
ENDIF

; set write to all planes
	mov	edx,pSeqIndx
	mov	al,02h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,0Fh				; Write mask for all planes
	out	dx,al
	IO_Delay
	dec	dl

; set write mode 1
	mov	edx,pGrpIndx
	mov	al,05h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[ebx.G_Mode]
	and	al,60h				; Preserve CRTC Shift bit
						;   and Shift 256 bit
	or	al,1				; Set write mode 1
	out	dx,al
	IO_Delay
	dec	dl
	mov	esi,[VDD_Latch_Addr]		; ESI = place to save latches
	mov	[esi],al			; Write the latches

; set read mode 0, write mode 0
	mov	al,05h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[ebx.G_Mode]
	and	al,60h				; Preserve CRTC Shift bit
						;   and Shift 256 bit
	out	dx,al
	IO_Delay
	dec	dl

; read the latches
	mov	al,4
	out	dx,al
	IO_Delay
	inc	dl
	xor	ecx,ecx 			; Start with plane 0
VSL_0:
; select next plane
	mov	al,cl
	out	dx,al
	IO_Delay

; Read and save the latch
	mov	al,[esi]

	mov	[edi.VDD_Latches][ecx],al
	inc	ecx
	cmp	cl,3
	jbe	VSL_0

VSL_Skip_Latches:
; Restore plane select
;	mov	al,[ebx.G_MSlct]
;	out	dx,al
;	IO_Delay
;	dec	dl
;;;	jmp	SHORT VSL_033
;;;	VMMCall End_Critical_Section
VSL_033:
IFDEF	DEBUG
	cmp	[Latches_VM],ebx
	jz	SHORT VSL_Exit
Debug_Out "Reentered save latches"
VSL_Exit:
ENDIF
	pop	edi
	pop	esi
	pop	ecx
	pop	ebx
	ret
EndProc VDD_Save_Latches

;******************************************************************************
;VDD_Restore_Latches	       Restore EGA memory latches
;
;DESCRIPTION:
;	Writes saved values into each of the four planes at VDD_Latch_Addr and
;	then does read to put them into the physical latches. Assumes that
;	VDD_Pre_SR has been called to set up registers.
;
;ENTRY: EDI = VDD CB ptr of VM being restored to EGA
;
;EXIT:	none
;
;USES:	Flags, EAX, EDX
;
;==============================================================================
BeginProc VDD_Restore_Latches

Assert_VDD_ptrs ebx,edi
;Trace_Out "Restore_Latches #EDI"
IFDEF	DEBUG
	mov	[Latches_VM],ebx
ENDIF
	test	[edi.VDD_Stt.G_Misc],8		; Q: Graphics mode, not CGA?
	jnz	SHORT VRL_Skip_Latches		;   N: Skip restore latches

;;;	jmp	SHORT VRL_032
;;;	VMMCall Begin_Critical_Section
VRL_032:

	push	esi
	push	ecx
	mov	esi,[VDD_Latch_Addr]		; ESI = place to save latches

; Write all four latches
	mov	edx,pSeqIndx
	mov	al,2
	out	dx,al
	IO_Delay
	inc	dl
	xor	ecx,ecx 			; Plane 0 index
	mov	ah,1				; Plane 0 write mask
VRL_00:
	mov	al,ah
	out	dx,al				; select next plane for write
	IO_Delay

	mov	al,[edi.VDD_Latches][ecx]
	mov	[esi],al			; write this plane's latch value

	inc	cl
	shl	ah,1
	cmp	cl,3
	jbe	VRL_00

; Read into latches
	mov	al,[esi]			; Read data into latches

;;;	jmp	SHORT VRL_033
;;;	VMMCall End_Critical_Section
VRL_033:
	pop	ecx
	pop	esi
VRL_Skip_Latches:
IFDEF	DEBUG
	cmp	[Latches_VM],ebx
	jz	SHORT VRL_Exit
Debug_Out "Reentered restore latches"
VRL_Exit:
ENDIF
	ret
EndProc VDD_Restore_Latches


;******************************************************************************
;VDD_RestCtlr	      Restore EGA controller registers
;
;DESCRIPTION:
;	Restores the state of the VM with a couple of bits in the
;	controllers taken from the attached VM's ctrlr state.
;
;ENTRY: EBX = VM_Handle of VM to restore to EGA
;	EDI = VDD CB ptr of VM to restore to EGA
;
;EXIT:	[Vid_VM_HandleRun] = EBX
;
;USES:	Flags, EAX, ECX, EDX
;
;CALLS:
;
;==============================================================================
BeginProc VDD_RestCtlr
Assert_VDD_ptrs ebx,edi, Pseudo_OK

	mov	eax, [Vid_VM_Handle2]
	cmp	ebx, eax
	je	SHORT VRC_restoring_2nd
	or	eax, eax
	jz	SHORT VRC_000
	add	eax, [VDD_CB_Off]
	mov	[eax.VDD_Routine],OFFSET32 VDD_SGx_JTab ; Set up trap rtns
	jmp	SHORT VRC_000
VRC_restoring_2nd:
	mov	[edi.VDD_Routine],OFFSET32 VDD_SG2_JTab ; Set up trap rtns

VRC_000:
	push	esi

	cmp	ebx, [VDD_Msg_Pseudo_VM]	;Q: restoring msg mode state?
	jne	SHORT VRC_not_msg
	mov	[Vid_VM_HandleRun], 0		;   Y: clear HandleRun
	or	[Vid_Flags], fVid_MsgR		;      set msg mode state   
	jmp	SHORT VRC_msg
VRC_not_msg:
	mov	[Vid_VM_HandleRun],ebx		;   N: Save handle of VM on EGA
	and	[Vid_Flags], NOT fVid_MsgR	;      clear msg mode state bit
VRC_msg:

	mov	esi,[Vid_VM_Handle]		; ESI = VM attached to scrn
	or	esi,esi
	jnz	SHORT VRC_00
	mov	esi,ebx
VRC_00:
	add	esi,[VDD_CB_Off]

	mov	edx,pVGAEna
	in	al,dx
	IO_Delay
	mov	[edi.VDD_STT.V_VGAEna],al
	or	al,fVGAEna			; Make sure enable is true
	out	dx,al
	IO_Delay

	cmp	ebx, [VDD_Msg_Pseudo_VM]	;Q: restore msg mode state?
	je	SHORT VRC_01			;   Y: don't use latches

	call	VDD_Restore_Latches		; Restore the memory latches
VRC_01:
	push	edi

;*!C + insertion begins
	mov	al,[edi.VDD_ModeEGA]	;
	push	eax			;
;*!C + insertion ends

	lea	edi,[edi.VDD_Stt]
	lea	esi,[esi.VDD_Stt]

	mov	edx,pSeqIndx
;*******
; Restore Sequencer write mask
	mov	al,02h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.S_Mask]
	out	dx,al
	IO_Delay
	dec	dl

;*******
; Restore Sequencer memory mode
	mov	al,04h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.S_MMode]
	and	al,0FEh 			; strip CRT font select bit
	mov	ah,[esi.S_MMode]
	and	ah,1
	or	al,ah				; Add bit from focus VM
	out	dx,al
	IO_Delay

;*******
; pass through Set/Reset
;
	mov	edx,pGrpIndx
	mov	al,0
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_SetRst]
	out	dx,al
	IO_Delay
	dec	dl

;*******
; pass through enable Set/Reset
;
	mov	al,1
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_SREna]
	out	dx,al
	IO_Delay
	dec	dl

;*******
; pass through Color Compare
;
	mov	al,2
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_CComp]
	out	dx,al
	IO_Delay
	dec	dl

;*******
; pass through Raster OP function
;
	mov	al,3
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_Func]
	out	dx,al
	IO_Delay
	dec	dl

;*******
; pass through Read Map Select
;
	mov	al,4
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_MSlct]
	out	dx,al
	IO_Delay
	dec	dl

;*******
; Preserve Mode Odd/Even bits bit from attached VM
;
	mov	al,5
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_Mode]
	mov	ah,[esi.G_Mode]
	and	al,NOT 60h			; strip shift bits
	and	ah,60h				; Preserve CRTC Shift bit
						;   and Shift 256 bit
	or	al,ah
	out	dx,al
	IO_Delay
	dec	dl

;*******
; Preserve Misc. Text/Graphics bit from attached VM
;
	mov	al,6
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_Misc]
	and	al,0FEh 			; strip odd/even bits bit
	mov	ah,[esi.G_Misc]
	and	ah,01h				; Add in bit from focus VM
	or	al,ah
	out	dx,al
	IO_Delay
	dec	dl

;*******
; pass through Color Don't Care
;
	mov	al,7
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_DCare]
	out	dx,al
	IO_Delay
	dec	dl


;*******
; pass through bit mask
;
	mov	al,08h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.G_Mask]
	out	dx,al
	IO_Delay
	dec	dl

;*!C + insertion begins
	pop	eax			;
	test	[Cpq_Flags],fCPQ_LIGHT + fCPQ_DUST + fCPQ_ARIES
	jz	vrc_dontdoit		; Jump if no bitblt engine
;*!C + insertion ends
;*!B + insertion begins
	mov	al,0Fh			;unlock/enable Stardust specific regs.
	mov	ah,05h			;
	out	dx,ax			;
	IO_Delay			;

	push	edi			;

	lea	edi,[edi.VDD_CPQGrp]	;
	mov	al,40h			;
	push	ecx			;
	mov	ecx,10			;
vrc_cpqloop:
	mov	ah,[edi]		;
	out	dx,ax			;
	IO_Delay			;
	inc	edi			;
	inc	al			;
	loop	vrc_cpqloop		;

	pop	ecx			;
	pop	edi			;

	mov	ah,[edi.G_SetRst+10h]	;
	or	ah,08h			; Make sure bitblt registers unlocked
	mov	al,10h			;
	out	dx,ax			;
	IO_Delay			;

	mov	edx,pSrc
	mov	ax,[edi.VDD_CPQBLT.BLT_SRC]
	out	dx,ax
	IO_Delay

	mov	edx,pWidth
	mov	al,[edi.VDD_CPQBLT.BLT_WIDTH]
	out	dx,al
	IO_Delay

	mov	edx,pHeight
	mov	ax,[edi.VDD_CPQBLT.BLT_HEIGHT]
	out	dx,ax
	IO_Delay

	mov	edx,pPitch
	mov	ax,[edi.VDD_CPQBLT.BLT_PITCH]
	out	dx,ax
	IO_Delay

	mov	edx,pDest
	mov	ax,[edi.VDD_CPQBLT.BLT_DEST]
	out	dx,ax
	IO_Delay

	mov	edx,pStart
	mov	al,[edi.VDD_CPQBLT.BLT_START]
	out	dx,al
	IO_Delay

	mov	edx,pEnd
	mov	al,[edi.VDD_CPQBLT.BLT_END]
	out	dx,al
	IO_Delay

	mov	edx,pRop0
	mov	al,[edi.VDD_CPQBLT.BLT_ROP0]
	out	dx,al
	IO_Delay

	mov	edx,pRop1
	mov	al,[edi.VDD_CPQBLT.BLT_ROP1]
	out	dx,al
	IO_Delay

	mov	edx,pRop2
	mov	al,[edi.VDD_CPQBLT.BLT_ROP2]
	out	dx,al
	IO_Delay

	mov	edx,pRop3
	mov	al,[edi.VDD_CPQBLT.BLT_ROP3]
	out	dx,al
	IO_Delay

	mov	edx,pRot
	mov	al,[edi.VDD_CPQBLT.BLT_ROT]
	out	dx,al
	IO_Delay

	mov	edx,pSkew
	mov	al,[edi.VDD_CPQBLT.BLT_SKEW]
	out	dx,al
	IO_Delay

	mov	edx,pPlane0
	mov	al,[edi.VDD_CPQBLT.BLT_PLANE0_SEC]
	out	dx,al
	IO_Delay
	mov	al,[edi.VDD_CPQBLT.BLT_PLANE0]
	out	dx,al
	IO_Delay

	mov	edx,pPlane1
	mov	al,[edi.VDD_CPQBLT.BLT_PLANE1_SEC]
	out	dx,al
	IO_Delay
	mov	al,[edi.VDD_CPQBLT.BLT_PLANE1]
	out	dx,al
	IO_Delay

	mov	edx,pPlane2
	mov	al,[edi.VDD_CPQBLT.BLT_PLANE2_SEC]
	out	dx,al
	IO_Delay
	mov	al,[edi.VDD_CPQBLT.BLT_PLANE2]
	out	dx,al
	IO_Delay

	mov	edx,pPlane3
	mov	al,[edi.VDD_CPQBLT.BLT_PLANE3_SEC]
	out	dx,al
	IO_Delay
	mov	al,[edi.VDD_CPQBLT.BLT_PLANE3]
	out	dx,al
	IO_Delay

	mov	edx,pCmd1
	mov	al,[edi.VDD_CPQBLT.BLT_CMD1]
	out	dx,al
	IO_Delay

	mov	edx,pCmd0
	mov	al,[edi.VDD_CPQBLT.BLT_CMD0]

	and	al,0FEh

	out	dx,al
	IO_Delay

	mov	edx,pSeqIndx
;*******
; Restore Sequencer write mask
	mov	al,02h
	out	dx,al
	IO_Delay
	inc	dl
	mov	al,[edi.S_Mask]
	out	dx,al
	IO_Delay

	mov	edx,pGrpIndx
	mov	ah,[edi.G_SetRst+10h]	;
	mov	al,10h			;
	out	dx,ax			;
	IO_Delay			;

	mov	ah,[edi.G_SetRst+0Fh]	;
	mov	al,0Fh			;
	out	dx,ax			;
	IO_Delay			;

;*!B + insertion ends
vrc_dontdoit:				;*!C

	pop	edi

;*******
; Restore indices
	bt	DWORD PTR [esi.A_Indx],fVAI_ScOnBit
	cmc					; Q: attached VM CRT on?
	pop	esi
	jmp	VDD_RestIndx			; Restore indices
EndProc VDD_RestCtlr

;******************************************************************************
;VDD_SaveRegs_Event
;
;DESCRIPTION:
;	This routine is called to update any registers in the controller
;	data structure that are not correct for the VM running in the
;	EGA or VGA.
;
;ENTRY: EBX = running VM handle
;	EDX = VDD CB ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX, ESI, EDI
;
;==============================================================================
BeginProc VDD_SaveRegs_Event,PUBLIC

	mov	edi,edx

EndProc VDD_SaveRegs_Event

;******************************************************************************
;VDD_SaveRegs
;
;DESCRIPTION:
;	This routine is called to update any registers in the controller
;	data structure that are not correct for the VM running in the
;	EGA or VGA.
;
;ENTRY: EBX = running VM handle
;	EDI = VDD CB ptr
;
;EXIT:	CF = 0 indicates latches not saved
;	CF = 1 indicates latches saved
;
;USES:	Flags, EAX, ECX, EDX, ESI
;
;==============================================================================
BeginProc VDD_SaveRegs,PUBLIC

	cmp	ebx,[Vid_VM_Handle]		; Q: running VM attached?
	jnz	SHORT VSR_Exit			;   N: skip reg save
	call	VDD_SaveCtlr			;Read VGA registers
VSR_Exit:
	clc					; Did not save latches
	ret

EndProc VDD_SaveRegs
	Subttl	Special_Save		Special Mode 2E Save Routine
	Page	+
;******************************************************************************
;
;  Routine Functional Description
;
;	Special_Save()
;
;		Save the required registers
;
;
;
;
;		Restore the required registers
;		Return control to the caller
;
;	Registers on Entry:
;
;		EBX = VM_Handle
;		ESI = Physical start address to save from
;		EDI = VDD control block data ptr
;
;	Registers on Exit:
;
;		CF = 1 indicates unable to save the RAM (out of memory)
;
;******************************************************************************
BeginProc	Special_Save,PUBLIC	; Start of special save procedure
	push	esi			; Save the required
	push	edi			;		    registers
	xor	eax,eax 		; Setup to
	xor	edx,edx 		;	   perform the
	dec	edx			;		       page allocate
	VMMCall _PageAllocate,<128,PG_VM,ebx,eax,eax,edx,eax,PageLocked>
	mov	[edi.VDD_hMem],eax	; Save the memory handle value
	mov	[edi.VDD_Addr],edx	; Save the memory linear address
	or	eax,eax 		; Check for memory allocated
	stc				; Set carry in case allocation failed
	jz	Short Save_Exit 	; Jump if no memory was allocated
	push	eax			; Save memory handle for page unlock
	mov	edi,edx 		; Setup the destination address
	mov	edx,pGrpIndx		; Get graphics controller index port
	mov	al,45h			; Setup to output
	out	dx,al			;		  to page register
	inc	dx			; Increment to the data port
	mov	eax,128 		; Get the number of pages to save
Save_Loop:
	push	esi			; Save the starting address value
	dec	eax			; Decrement the page number (Zero based)
	out	dx,al			; Output the new page number (4K page)
	mov	ecx,4096 / 4		; Get the number of Dwords to move
	rep	movsd			; Save this page of memory
	pop	esi			; Restore the starting address value
	or	eax,eax 		; Check for more memory to save
	jnz	Save_Loop		; Jump if more memory pages to save
	pop	eax			; Restore the memory handle
	VMMCall _PageUnlock,<eax,128,0,0>
	clc				; Clear carry indicating no errors
Save_Exit:
	pop	edi			; Restore the
	pop	esi			;	      required registers
	ret				; Return control to the caller
EndProc 	Special_Save		; End of the Special_Save procedure

	Subttl	Special_Restore 	Special Mode 2E Restore Routine
	Page	+
;******************************************************************************
;
;  Routine Functional Description
;
;	Special_Restore()
;
;		Save the required registers
;
;
;
;
;		Restore the required registers
;		Return control to the caller
;
;	Registers on Entry:
;
;		EBX = VM_Handle
;		ESI = Physical start address to restore to
;		EDI = VDD control block data ptr
;
;	Registers on Exit:
;
;		None
;
;******************************************************************************
BeginProc	Special_Restore,PUBLIC	; Start of special restore procedure
	push	ebx			; Save the
	push	esi			;	   required
	push	edi			;		    registers
	mov	ebx,edi 		; Save the VM control block address
	mov	edi,esi 		; Get starting restore address
	mov	esi,[ebx.VDD_Addr]	; Get the memory linear address
	or	esi,esi 		; Check for memory allocated
	jz	Restore_Exit		; Jump if no memory was allocated
	mov	eax,[ebx.VDD_hMem]	; Get the memory handle value
	VMMCall _PageLock,<eax,128,0,0>
	mov	edx,pGrpIndx		; Get graphics controller index port
	mov	ax,0FF08h		; Setup to modify bitmask register
	out	dx,ax			; Make sure all bits are enabled
	mov	al,40h			; Setup to modify
	out	dx,al			;		  control register
	inc	dx			; Increment to the data port
	in	al,dx			; Get the current control register
	or	al,1			; Make sure view is packed pixel
	out	dx,al			; Change the view to packed pixel
	mov	edx,pSeqIndx		; Get sequencer controller index port
	mov	ax,0FF02h		; Setup to write map mask register
	out	dx,ax			; Make sure all the planes are enabled
	mov	ax,0E04h		; Setup to write memory mode register
	out	dx,ax			; Make sure memory mode is correct
	mov	edx,pGrpIndx		; Get graphics controller index port
	mov	al,45h			; Setup to output
	out	dx,al			;		  to page register
	inc	dx			; Increment to the data port
	mov	eax,128 		; Get the number of pages to restore
Restore_Loop:
	push	edi			; Save the starting restore address
	dec	eax			; Decrement the page number (Zero based)
	out	dx,al			; Output the new page number (4K page)
	mov	ecx,4096 / 4		; Get the number of Dwords to move
	rep	movsd			; Restore this page of memory
	pop	edi			; Restore the starting restore address
	or	eax,eax 		; Check for more memory to restore
	jnz	Restore_Loop		; Jump if more memory pages to restore
	mov	esi,[ebx.VDD_hMem]	; Setup to perform the page unlock/free
	VMMCall _PageUnlock,<esi,128,0,0>
	VMMCall _PageFree,<esi,0>
	xor	eax,eax 		; Setup to clear memory values
	mov	[ebx.VDD_hMem],eax	; Clear the saved
	mov	[ebx.VDD_Addr],eax	;		  memory values
Restore_Exit:
	pop	edi			; Restore
	pop	esi			;	  the required
	pop	ebx			;		       registers
	ret				; Return control to the caller
EndProc 	Special_Restore 	; End of the Special_Restore procedure

VxD_CODE_ENDS

	END
