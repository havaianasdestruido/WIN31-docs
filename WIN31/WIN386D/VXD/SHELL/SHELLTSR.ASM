PAGE 58,132
;******************************************************************************
TITLE SHELLTSR.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	SHELLTSR.ASM -	TSR program detector manager for SHELL
;
;   Version:	2.01
;
;   Date:	20-Jun-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   10-Jan-1988 RAL Rewrite to use installable hooked software interrupts
;   20-Jun-1988 RAL Moved software int stuff from VMM\VMSOFT.ASM
;   09-Sep-1988 RAL Changes default drive/directory on exec
;   12-Sep-1988 RAL Added VMCtl_Not_Executeable
;   30-Nov-1988 ARR Split from VMCTRL
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE opttest.Inc
	INCLUDE wshelloc.inc
	INCLUDE DOSMGR.Inc

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

VxD_CODE_ENDS


VxD_CODE_SEG

VxD_CODE_ENDS

VxD_DATA_SEG

Extrn	SH_CB_Offset:dword
Extrn	TSR_Instruct:byte

VxD_DATA_ENDS

VxD_IDATA_SEG

VxD_IDATA_ENDS


page
;******************************************************************************
;
;******************************************************************************

VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   TSR_Wait_Loop
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX is VM Handle EXITing
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc TSR_Wait_Loop, PUBLIC

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	pushad

	mov	ecx, [SH_CB_Offset]
	testmem [ebx+ecx.SH_CB_Flags], SH_CB_F_One_TSR
	jnz	SHORT DoTSRPop

	testmem [ebx+ecx.SH_CB_VMDesc.VD_Flags], VD_F_IsBatch
	jz	TSRNotAuto

	testmem [ebx+ecx.SH_CB_Flags], SH_CB_F_And_One_Terminate
	jz	TSRNotAuto

DoTSRPop:
	SetFlag [ebx+ecx.SH_CB_VMDesc.VD_Flags], VD_F_ExitClose
	Push_Client_State

	VMMcall Begin_Nest_Exec
	VMMcall Enable_VM_Ints			; Enable interrupts in VM

	mov	edx, OFFSET32 TSR_Instruct
TSR_Print_Banner_Loop:
	mov	al, BYTE PTR [edx]
	cmp	al, "$"
	je	SHORT TSR_WL_Wait_For_CtrlC
	mov	[ebp.Client_AH], 02h
	mov	[ebp.Client_DL], al
	mov	eax, 21h
	VMMcall Exec_Int
	inc	edx
	jmp	SHORT TSR_Print_Banner_Loop

TSR_WL_Wait_For_CtrlC:
	mov	[ebp.Client_AH], 1
	mov	eax, 16h
	VMMcall Exec_Int
	test	[ebp.Client_EFlags], ZF_Mask
	jz	SHORT TSR_Have_Char
	mov	eax, 28h
	VMMcall Exec_Int
	VMMcall Release_Time_Slice
	jmp	SHORT TSR_WL_Wait_For_CtrlC

TSR_Have_Char:
	mov	[ebp.Client_AX], 0
	mov	eax, 16h
	VMMcall Exec_Int
	cmp	[ebp.Client_AL], 3
	jne	TSR_WL_Wait_For_CtrlC

	VMMcall End_Nest_Exec
	Pop_Client_State

	jmp	short NoTSRExit

TSRNotAuto:
	testmem [ebx+ecx.SH_CB_Flags],SH_CB_F_Ever_TSR
	jz	short NoTSRExit
	testmem [ebx+ecx.SH_CB_VMDesc.VD_Flags], VD_F_ExitClose
	jz	DoTSRPop
NoTSRExit:
	popad
	ret

EndProc TSR_Wait_Loop


;******************************************************************************
;
;			T S R	D E T E C T I O N
;
;******************************************************************************

BeginProc Int_20_TSR_Detection, PUBLIC

	call	Process_Terminate		; Remember this interesting fact
	stc					; Pass soft int to next handler
	ret

EndProc Int_20_TSR_Detection



BeginProc Int_21_TSR_Detection, PUBLIC, High_Freq

	mov	ah, [ebp.Client_AH]

	test	ah, ah				; Terminate call
	jz	SHORT Int21_Terminate
	cmp	ah, 04Ch			; Another terminate call
	je	SHORT Int21_Terminate
	cmp	ah, 031h			; Terminate & Stay Resident call
	je	SHORT Int21_TSR
I21TD_Chain:
	stc					; Pass soft int to next handler
	ret

Int21_Terminate:
	call	Process_Terminate		; Set TSR state
	jmp	I21TD_Chain			; Chain to next handler

Int21_TSR:
	call	Process_TSR
	jmp	I21TD_Chain			; Chain to next handler

EndProc Int_21_TSR_Detection

;******************************************************************************


BeginProc Int_27_TSR_Detection, PUBLIC

	call	Process_TSR
	stc					; Pass soft int to next handler
	ret

EndProc Int_27_TSR_Detection



;******************************************************************************
;
;   Process_Terminate
;
;   DESCRIPTION:
;	This procedure is called whenever a terminate system call is made.
;	It will set the appropriate state for the VM.
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;
;   USED:
;	ECX, Flags
;
;******************************************************************************

BeginProc Process_Terminate

	mov	ecx, [SH_CB_Offset]
	btr	[ebx.ecx.SH_CB_Flags], SH_CB_F_One_TSRBit
	jnc	short Reset_State
	SetFlag [ebx.ecx.SH_CB_Flags], SH_CB_F_And_One_Terminate
	ret

Reset_State:
	ClrFlag [ebx.ecx.SH_CB_Flags], SH_CB_F_And_One_Terminate
	ret

EndProc Process_Terminate

;******************************************************************************
;
;   Process_TSR
;
;   DESCRIPTION:
;	This procedure is called whenever a TSR DOS Exit call is made
;	It will set the appropriate state for the VM.
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;
;   USED:
;	ECX, Flags
;
;******************************************************************************

BeginProc Process_TSR

	mov	ecx, [SH_CB_Offset]
	ClrFlag [ebx.ecx.SH_CB_Flags], (SH_CB_F_And_One_Terminate)
	SetFlag [ebx.ecx.SH_CB_Flags], (SH_CB_F_Ever_TSR+SH_CB_F_One_TSR)
	ret

EndProc Process_TSR


VxD_CODE_ENDS


	END
