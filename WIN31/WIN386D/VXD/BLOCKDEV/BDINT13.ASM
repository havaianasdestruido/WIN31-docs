PAGE 58,132
;******************************************************************************
TITLE BDINT13.ASM -- BlockDev Int 13h Hooks
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	BDINT13.ASM -- BlockDev Int 13h Hooks
;
;   Version:	1.00
;
;   Date:	08-Oct-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   08-Oct-1990 RAL Taken from Int13.386
;   31-Jan-1991 RAL Added more documentation
;
;==============================================================================

	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE VTD.Inc
	INCLUDE OptTest.Inc
	INCLUDE BlockDev.Inc
	INCLUDE BDLocal.Inc
	INCLUDE Int13.Inc
	.LIST

;******************************************************************************
;			       P U B L I C S
;******************************************************************************

	PUBLIC	I13_Call_Back
	PUBLIC	I13_Hook_State


;******************************************************************************
;			   L O C K E D	 D A T A
;******************************************************************************

VxD_DATA_SEG

;
;   V86 call-back address used for BIOS Int 13h hook
;
I13_Call_Back	     dd      ?

;
;   Holders for CS:IP of DOS Int 13h interrupt vectors
;
I13_Orig_DOS_BIOS_13 dd      ?
I13_Orig_ROM_BIOS_13 dd      ?


;
;   Flag byte for state of Int 13h hook.  See BDLOCAL.INC for equates.
;
I13_Hook_State	     db      HSF_Not_Init

VxD_DATA_ENDS


;******************************************************************************
;	       D E V I C E   C O N T R O L   H A N D L E R S
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   BlockDev_Device_Init
;
;   DESCRIPTION:
;	This procedure will hook the BIOS Int 13h chain if the hook was
;	delayed during system initialization.  Since we know that it is now
;	safe to reflect an interrupt, this procedure sets the "Can_Hook"
;	flag and then, if necessary, calls the Hook_BIOS_Int_13h procedure.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	Carry flag clear to indicate success
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc BlockDev_Device_Init

	mov	al, [I13_Hook_State]
	and	al, NOT HSF_Not_Init		; Got init
	or	al, HSF_Can_Hook		; It is OK to hook now
	mov	[I13_Hook_State], al		; Save new flags
	test	al, HSF_Need_Hook		; Q: Do we need to hook it now?
	jz	SHORT BD_DI_Exit		;    Y:

	call	BlockDev_Hook_BIOS_Int_13h

BD_DI_Exit:
	clc
	ret

EndProc BlockDev_Device_Init


VxD_ICODE_ENDS

VxD_CODE_SEG

;******************************************************************************
;
;   BlockDev_System_Exit
;
;   DESCRIPTION:
;	This procedure will unhook Int 13h using the DOS Int 2Fh interface
;	if it is currently hooked.
;
;   ENTRY:
;	EBX = System VM handle
;
;   EXIT:
;	Carry clear to indicate success.
;
;   USES:
;	May use EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc BlockDev_System_Exit

	or	[I13_Hook_State], HSF_Exiting
	call	BlockDev_Unhook_BIOS_Int_13h
	clc
	ret

EndProc BlockDev_System_Exit


;******************************************************************************
;			L O C A L   P R O C E D U R E S
;******************************************************************************

;******************************************************************************
;
;   BlockDev_V86_Int_13h_Chain
;
;   DESCRIPTION:
;	This interrupt hook is called every time a Int 13h is executed in
;	or reflected to V86 mode in a VM.  Note that if a FastDisk is installed
;	this code will NOT call it.  All Int 13h calls must be reflected
;	through the real mode interrupt chain first and all FastDisk
;	translation will happen in the BlockDev_Int13_BIOS_Hook call-back.
;
;	This procedure forces the current VM to own the critical section,
;	disables trapping of the timer I/O ports to prevent poor performance
;	with some BIOS code, and reflects the interrupt to virtual mode.
;
;	Note that if the Int 13h chain has not yet been hooked through the
;	DOS Int 2Fh, this procedure will force it to be hooked.  Note that
;	it is important to check for this at all times since we may unhook
;	the BIOS handler at exit time and then need to re-install our hook
;	temporarily.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	Carry set to indicate that interrupt should be reflected
;
;   USES:
;	EAX, ECX, ESI
;
;==============================================================================

BeginProc BlockDev_V86_Int_13h_Chain, High_Freq

	test	[I13_Hook_State],HSF_Need_Hook	; Q: Need to hook behind DOS?
	jnz	SHORT BD_VI13_Hook_Behind_DOS	;    Y: Do that now
						;    N: Enter crit section
BD_VI13_Enter_Crit:
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section		; Enter a critical section

	VxDCall VTD_Disable_Trapping		; Disable timer port trapping

	xor	eax, eax
	mov	esi, OFFSET32 BlockDev_Int13_Iret
	VMMCall Call_When_VM_Returns		; Hook the return

	stc
	ret

;------------------------------------------------------------------------------
;
;   We have gotten an Int 13h, an async block device is installed, but we
;   have not hooked in "behind" the DOS Int 13h hook yet.  Do it now.
;
;------------------------------------------------------------------------------

BD_VI13_Hook_Behind_DOS:
	or	[I13_Hook_State], HSF_Can_Hook	; It is OK to hook now
	call	BlockDev_Hook_BIOS_Int_13h	; Hook the interrupt now
	jmp	BD_VI13_Enter_Crit

EndProc BlockDev_V86_Int_13h_Chain


;******************************************************************************
;
;   BlockDev_Int13_Iret
;
;   DESCRIPTION:
;	The current VM has returned from an Int 13h.  This code will exit
;	the critical section and re-enable timer port trapping.  If we are
;	in the process of exiting Windows, we will unhook the BIOS Int 13h
;	chain if necessary.  We will also unhook the Int 13h chain if we
;	have not been initialized yet since we will never get an exit
;	call if the system crashes before we are initialized (and we would
;	not unhook).
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc BlockDev_Int13_Iret

;
;   Unhook at init or exit time (see header for details)
;
	test	[I13_Hook_State], HSF_Exiting OR HSF_Not_Init
	jnz	SHORT BD_I13I_Reset_DOS_Hook	; Unhook if at fringes

BD_I13I_End_Crit:
	VxDcall VTD_Enable_Trapping		; Port trapping back on
	VMMjmp	End_Critical_Section		; Leave crit section and ret

BD_I13I_Reset_DOS_Hook:
	call	BlockDev_Unhook_BIOS_Int_13h
	jmp	BD_I13I_End_Crit

EndProc BlockDev_Int13_Iret


;******************************************************************************
;
;   BlockDev_Hook_BIOS_Int_13h
;
;   DESCRIPTION:
;	This procedure can be called at any point in time to make sure that
;	the Int 13h interrupt chain is hooked at the BIOS level.  If it is
;	already hooked, or it can't be hooked (since we are initializing and
;	can't reflect an interrupt yet) or if it dosen't need to be hooked
;	(because no Int 13h FastDisks have been installed) then it just returns.
;	If the interrupt can be hooked, it sets the BIOS hook to point to the
;	Int 13h callback address, and calls the Int 13h translator VxD.
;
;	This procedure should never be called unless the Int 13 translator VxD
;	is installed AND there is an Int 13h FastDisk installed.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc BlockDev_Hook_BIOS_Int_13h

	pushad

	SetFlag [I13_Hook_State], HSF_Need_Hook ; Set flag so that we can delay
						; the hook if necessary

;------------------------------------------------------------------------------
;
;   Make sure we can/want to hook the interrupt now.
;
;------------------------------------------------------------------------------

	test	[I13_Hook_State], HSF_Can_Hook	; It is OK to hook now
	jz	SHORT BD_HBI13_Exit

	ClrFlag [I13_Hook_State], HSF_Need_Hook ; We'll hook it now if not
						; hooked already
	bts	[I13_Hook_State], HSF_Hooked_Bit; Q: Is is already hooked?
	jc	SHORT BD_HBI13_Exit		;    Y: Simple!  Done!
						;    N: Do it now

;------------------------------------------------------------------------------
;
;   Hook it now
;
;------------------------------------------------------------------------------

	mov	eax, [I13_Call_Back]		; EAX = CS:IP of our call-back
	mov	ecx, eax			; So does ECX
	call	BlockDev_Set_BIOS_Hook		; Set the DOS chain now
	mov	[I13_Orig_DOS_BIOS_13], eax	; and save the original values
	mov	[I13_Orig_ROM_BIOS_13], ecx

;------------------------------------------------------------------------------
;
;   Strange test for strange code:  On some machines (older Compaqs and some
;   other machines), DOS hooks the DOS_BIOS Int 13h value and points it to
;   a hunklett of patch code.  On these machines the 2 hooks do *not* point
;   to the same address and we want to let DOS call the DOS_BIOS address
;   which will, in turn, call the ROM_BIOS address.  If this is the case
;   we only want to hook the ROM_BIOS address and so we'll set the DOS_BIOS
;   address back to it's original value.
;
;   However, under QEMM 6.0, WDCTRL will load, the hooks will point to two
;   different addresses, but if we call the DOS_BIOS address, QEMM will chain
;   the call on to the ROM which will cause problems.  Under QEMM we want
;   to set both addresses to point to our call-back.  Therefore, we will only
;   check to see if the *segment* of the addresses is different.  If they
;   are the same, we will leave both addresses hooked.	If not then we'll
;   unhook only the DOS address.
;
;------------------------------------------------------------------------------

	mov	edx, eax
	xor	edx, ecx
	test	edx, 0FFFF0000h 		; Q: Code segments the same?
	jz	SHORT BD_HBI13_Tell_Mr_Int13	;    Y: Leave both hooked
						;    N: Only hook ROM BIOS
	pushad
	mov	ecx, [I13_Call_Back]
	call	BlockDev_Set_BIOS_Hook		; Set the DOS chain now
	popad

BD_HBI13_Tell_Mr_Int13:
	VxDcall Int13_Hooking_BIOS_Int		; Tell the Int 13h VxD about it

BD_HBI13_Exit:
	popad
	ret

EndProc BlockDev_Hook_BIOS_Int_13h


;******************************************************************************
;
;   BlockDev_Unhook_BIOS_Int_13h
;
;   DESCRIPTION:
;	This procedure will unhook the Int 13h chain if it has been hooked
;	and notify the Int 13h translator VxD that the interrupt is no longer
;	hooked.  It is called at System_Exit time and may also be called from
;	an Int 13h iret while exiting.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc BlockDev_Unhook_BIOS_Int_13h

	pushad

	btr	[I13_Hook_State], HSF_Hooked_Bit; Q: Have we hooked it?
	jnc	SHORT BD_UBI13_Exit		;    N: Nothing to do

	mov	eax, [I13_Orig_DOS_BIOS_13]	; Get the original address
	mov	ecx, [I13_Orig_ROM_BIOS_13]	; Get # 2 also

	pushad					; Pushall since it is SMALL
	VxDcall Int13_Unhooking_BIOS_Int	; Tell Mr. Int 13h VxD
	popad					; Restore EAX and ECX

	call	BlockDev_Set_BIOS_Hook		; Set the interrupt back

	or	[I13_Hook_State], HSF_Need_Hook ; Need to hook again if any
						; more Int 13h's executed

BD_UBI13_Exit:
	popad
	ret

EndProc BlockDev_Unhook_BIOS_Int_13h


;******************************************************************************
;
;   BlockDev_Set_BIOS_Hook
;
;   DESCRIPTION:
;	This procedure does the guts of the work for the Hook/Unhook_Int_13h
;	procedures.  It uses the DOS Int 2Fh, AH=13h interface to shove
;	two values in the DOS Int 13h interrupt chain.
;
;   ENTRY:
;	EAX = New CS:IP of DOS Int 13h hook 1
;	ECX = New CS:IP of DOS Int 13h hook 2
;
;   EXIT:
;	EAX = Old CS:IP of DOS Int 13h hook 1
;	ECX = Old CS:IP of DOS Int 13h hook 2
;
;   USES:
;	EAX, ECX, Flags
;
;==============================================================================

BeginProc BlockDev_Set_BIOS_Hook

	Push_Client_State
	VMMcall Begin_Nest_V86_Exec

	mov	[ebp.Client_AH], 13h
	mov	[ebp.Client_DX], ax
	shr	eax, 16
	mov	[ebp.Client_DS], ax
	mov	[ebp.Client_BX], cx
	shr	ecx, 16
	mov	[ebp.Client_ES], cx

	mov	eax, 2Fh
	VMMcall Exec_Int

	mov	ax, [ebp.Client_DS]
	shl	eax, 16
	mov	ax, [ebp.Client_DX]
	mov	cx, [ebp.Client_ES]
	shl	ecx, 16
	mov	cx, [ebp.Client_BX]

	VMMcall End_Nest_Exec
	Pop_Client_State

	ret

EndProc BlockDev_Set_BIOS_Hook


;******************************************************************************
;
;   BlockDev_Int13_BIOS_Hook
;
;   DESCRIPTION:
;	This prcedure is called when DOS chains to the Int 13h call-back
;	address.  It calls the Int 13h translation VxD to let it handle the
;	request.  If the Int 13h is not handled by the translator then it is
;	reflected to the original BIOS handler.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	Client_CS:IP will be updated.  The Translator VxD may also change
;	other client registers and flags.
;
;   USES:
;	May modify EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc BlockDev_Int13_BIOS_Hook

	VxDcall Int13_Translate_VM_Int
	jnc	SHORT BD_I13BH_Exit

	Assert_Client_Ptr ebp

	mov	eax, [I13_Orig_ROM_BIOS_13]
	mov	[ebp.Client_IP], ax
	shr	eax, 16
	mov	[ebp.Client_CS], ax

BD_I13BH_Exit:
	ret

EndProc BlockDev_Int13_BIOS_Hook


VxD_CODE_ENDS


	END
