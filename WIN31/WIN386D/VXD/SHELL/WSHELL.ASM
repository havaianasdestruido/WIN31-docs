PAGE 58,132
;******************************************************************************
TITLE WSHELL.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	WSHELL.ASM -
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
;   21-Aug-1989 ARR Split off Hot key handlers
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE opttest.Inc
	INCLUDE wshelloc.Inc
	INCLUDE shhotkey.inc
	INCLUDE vmda.Inc
	INCLUDE V86MMGR.Inc
	INCLUDE VKD.Inc
	INCLUDE VDD.Inc
	INCLUDE DOSMGR.Inc
	INCLUDE VMPOLL.INC

	Create_SHELL_Service_Table EQU TRUE

	INCLUDE SHELL.Inc

;MSGTEST EQU 1

;******************************************************************************

Declare_Virtual_Device SHELL, 3, 0, SHELL_Sys_Control, SHELL_Device_ID, \
		       SHELL_Init_Order, , VMDA_Svc_Call

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************

.erre VDAE_PrivInst	EQ	GSDVME_PrivInst
.erre VDAE_InvalInst	EQ	GSDVME_InvalInst
.erre VDAE_InvalPgFlt	EQ	GSDVME_InvalPgFlt
.erre VDAE_InvalGpFlt	EQ	GSDVME_InvalGpFlt
.erre VDAE_InvalFlt	EQ	GSDVME_InvalFlt
.erre VDAE_UserNuke	EQ	GSDVME_UserNuke
.erre VDAE_DevNuke	EQ	GSDVME_DevNuke
.erre VDAE_DevNukeHdwr	EQ	GSDVME_DevNukeHdwr
.erre VDAE_NukeNoMsg	EQ	GSDVME_NukeNoMsg
.erre VDAE_OkNukeMask	EQ	GSDVME_OkNukeMask
.erre VDAE_InsMemV86	EQ	GSDVME_InsMemV86
.erre VDAE_InsV86Space	EQ	GSDVME_InsV86Space
.erre VDAE_InsMemXMS	EQ	GSDVME_InsMemXMS
.erre VDAE_InsMemEMS	EQ	GSDVME_InsMemEMS
.erre VDAE_InsMemV86Hi	EQ	GSDVME_InsMemV86Hi
.erre VDAE_InsMemVid	EQ	GSDVME_InsMemVid
.erre VDAE_InsMemVM	EQ	GSDVME_InsMemVM
.erre VDAE_InsMemDev	EQ	GSDVME_InsMemDev
.erre VDAE_CrtNoMsg	EQ	GSDVME_CrtNoMsg

VxD_CODE_SEG

Extrn	VMDA_Svc_Call:near
Extrn	VMDA_EnQueue_Event:near
Extrn	TSR_Wait_Loop:near
Extrn	Int_20_TSR_Detection:near
Extrn	Int_21_TSR_Detection:near
Extrn	Int_27_TSR_Detection:near
Extrn	VMDA_Clipboard_Event:near
Extrn	_RegisterVMHotKey:near
Extrn	_RegisterStdHotKeys:near
Extrn	VMDA_Set_Focus_Internal:near
Extrn	VMDA_Destroy_VM_Internal:near
Extrn	_SHELL_DisplayMessage:near
Extrn	Shell_CancelPaste:near
Extrn	Shell_TaskMan:near
Extrn	Shell_PRTSCN:near
Extrn	Shell_ALTSPC_ENT:near
Extrn	Shell_ALTSPC_ENT:near
Extrn	Shell_ALTTAB_ESC:near
Extrn	Shell_ALTTAB_ESC:near
Extrn	Shell_HotKey:near
Extrn	TerminateSwitcherScreen:near
Extrn	Set_Focus_SYS_VM_Adjust:near

VxD_CODE_ENDS

VxD_ICODE_SEG

Extrn _SHELL_Msg_Init:near

VxD_ICODE_ENDS

;******************************************************************************
;   Global Data used to initialize and maintain trapping and version reporting
;******************************************************************************

VxD_DATA_SEG

Extrn	Win86_Load_Error_MsgGen:byte
Extrn	Win86_Load_Error_MsgFnF:byte
Extrn	Win86_Load_Error_MsgPnF:byte
Extrn	Win86_Load_Error_MsgOF:byte
Extrn	Win86_Load_Error_MsgAcc:byte
Extrn	Win86_Load_Error_MsgInv:byte
Extrn	Win86_Load_Error_MsgShr:byte
Extrn	Win86_Exec_Mem_Error:byte
Extrn	WindowsVMName:byte
Extrn	HotKeyHandleTable:dword
Extrn	WSH_Hot_Key_Prob:byte
Extrn	GlobalBoostFlags:dword
Extrn	MessgBackColor:dword
Extrn	MessageEventProcSeg:word
Extrn	SYS_VM_TrueBPri:dword
Extrn	SYS_VM_TrueFPri:dword
Extrn	SYS_VM_BPriAdjusted:byte
Extrn	SYS_VM_FPriAdjusted:byte
Extrn	SwitcherList:dword
Extrn	SwitcherLastWhnd:dword
Extrn	SwitcherLastVM:dword
Extrn	SwitcherNextWhnd:dword
Extrn	SwitcherNextVM:dword
Extrn	SwitcherScreenVMHand:dword
Extrn	SwitcherType:byte
Extrn	SwitcherCycleRet:word
Extrn	SwitcherDirection:byte
Extrn	SwitcherFlags:byte
Extrn	InMessageMode:byte
Extrn	LastWndTaskCnt:dword
Extrn	User_Busy_Event_Queue:dword
Extrn	User_Busy_Flgs:byte
Extrn	Ugly_TSR_Name:byte

ALIGN 4

	public	SH_CB_Offset
SH_CB_Offset		dd	?

Message_Start_Time	dd	?

SYSTrueVM_Size label dword
SYSMaxVM_Size		dd	?
SYSMinVM_Size		dd	?

SYSVMStartHand		dd	0

		public	VDD_Grab_Addr
VDD_Grab_Addr		dd	0FFFFFFFFh

SYS_VM_Excl_Flg 	dd	0	; Will get set to VMStat_Exclusive

		public All_VM_Excl_Flg
All_VM_Excl_Flg 	dd	0	; Will get set to VMStat_Exclusive

		public	ListHndConten,ListHndClip,ListHndEvent,ListHndMsg
		public	ListHndTerm
ListHndConten		dd	0
ListHndClip		dd	0
ListHndEvent		dd	0
ListHndMsg		dd	0
ListHndTerm		dd	0


I24Wait_Last_VM 	dd	0
I24Wait_Last_Event	dd	0
I24Wait_Last_wParm	dw	0

VMStart struc
VM_PName    db	128 DUP (0)
VM_CommT    db	128 DUP (0)
VM_DrvDir   db	64+3 DUP (0)
VMStart ends

IFDEF DEBUG
	public	SH_D_QFlag
SH_D_QFlag	db	0
ENDIF

VxD_DATA_ENDS

VxD_IDATA_SEG

VxD_IDATA_ENDS


page
;******************************************************************************
;
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   NAME:
;	SHELL_Sys_Critical_Init
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM1 handle
;
;   EXIT:
;       CF set if error
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc SHELL_Sys_Critical_Init

	VMMCall _Allocate_Device_CB_Area, <<SIZE SH_Control_Blk_Struc>, 0>
	test	eax, eax
	jnz	SHORT SH_CB_OK
	Debug_Out "SHELL ERROR:  Could not alloc control block data area space"
SH_CI_Fatal:
	VMMcall Fatal_Memory_Error

SH_CB_OK:
	mov	[SH_CB_Offset], eax
;
;   TSR detection
;
	mov	eax, 20h
	mov	esi, offset32 Int_20_TSR_Detection
	VMMcall Hook_V86_Int_Chain

	mov	eax, 21h
	mov	esi, offset32 Int_21_TSR_Detection
	VMMcall Hook_V86_Int_Chain

	mov	eax, 27h
	mov	esi, offset32 Int_27_TSR_Detection
	VMMcall Hook_V86_Int_Chain
;
; Install Clipboard API hook
;
	mov	eax, 2Fh
	mov	esi, offset32 SHELL_Int_2F_V86
	VMMCall Hook_V86_Int_Chain

	clc
	ret

EndProc SHELL_Sys_Critical_Init


;******************************************************************************
;
;   SHELL_Device_Init
;
;   DESCRIPTION:
;	Now we can simulate interrupts into the system VM.  Set up the
;	exec name for SYS VM
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

VxD_IDATA_SEG

Extrn	SYSVMLocked:byte
Extrn	Win_Max_Mem_Size_Str:byte
Extrn	Win_Min_Mem_Size_Str:byte
Extrn	Win_Exclusive_Str:byte
Extrn	All_Exclusive_Str:byte

SH_VMEI_ErrorProcAddr	dd	offset32 SH_VMEI_ErrorProc

Sys_VM_Exec_Name LABEL BYTE
	db "KRNL386.EXE",0

VxD_IDATA_ENDS

BeginProc SHELL_Device_Init

	push	esi				; Save pointer to command tail
    ;
    ; See if there is a "NO DOS APPS" TSR around. If there is, get
    ; his name for later.
    ;
	push	ebx

	VMMCall Get_Name_Of_Ugly_TSR

	jz	short NoUTsr
	mov	edi,offset32 Ugly_TSR_Name
	cld
	stosd
	mov	eax,ebx
	stosd
NoUTsr:
	pop	ebx
    ;
    ; Create the lists for the various VMDOSAPP events
    ;
	mov	ecx,SIZE ContentionStruc
	mov	eax,LF_Alloc_Error

	VMMCall List_Create

IFDEF DEBUG
	jnc	short SH_CI_1
	debug_out "SHELL ERROR: Could not create contention list"
SH_CI_1:
ENDIF
	jc	SH_CI_Fatal
	mov	[ListHndConten],esi

	mov	ecx,SIZE ClipEventStruc
	mov	eax,LF_Alloc_Error

	VMMCall List_Create

IFDEF DEBUG
	jnc	short SH_CI_2
	debug_out "SHELL ERROR: Could not create clipboard list"
SH_CI_2:
ENDIF
	jc	SH_CI_Fatal
	mov	[ListHndClip],esi

	mov	ecx,SIZE EventIDStructure
	mov	eax,LF_Alloc_Error

	VMMCall List_Create

IFDEF DEBUG
	jnc	short SH_CI_3
	debug_out "SHELL ERROR: Could not create event list"
SH_CI_3:
ENDIF
	jc	SH_CI_Fatal
	mov	[ListHndEvent],esi

	mov	ecx,SIZE MessgStructure
	mov	eax,LF_Alloc_Error

	VMMCall List_Create

IFDEF DEBUG
	jnc	short SH_CI_4
	debug_out "SHELL ERROR: Could not create message list"
SH_CI_4:
ENDIF
	jc	SH_CI_Fatal
	mov	[ListHndMsg],esi

	mov	ecx,SIZE TermStruc
	mov	eax,LF_Alloc_Error

	VMMCall List_Create

IFDEF DEBUG
	jnc	short SH_CI_5
	debug_out "SHELL ERROR: Could not create Term/Crash list"
SH_CI_5:
ENDIF
	jc	SH_CI_Fatal
	mov	[ListHndTerm],esi
    ;
    ; Set FAILURE (crash) exit code of -1
    ;
	mov	al,-1

	VMMCall Set_System_Exit_Code

	xor	eax,eax
	xor	esi,esi
	mov	edi,offset32 Win_Exclusive_Str
	VMMCall Get_Profile_Boolean
	or	eax,eax
	jz	short SYSVMNotExcl
	SetFlag [SYS_VM_Excl_Flg],VMStat_Exclusive
SYSVMNotExcl:
	xor	eax,eax
	xor	esi,esi
	mov	edi,offset32 All_Exclusive_Str
	VMMCall Get_Profile_Boolean
	or	eax,eax
	jz	short AllVMNotExcl
	SetFlag [All_VM_Excl_Flg],VMStat_Exclusive
AllVMNotExcl:
    ;
    ; See if SYS vm V86 memory is locked
    ;
	xor	eax,eax
	xor	esi,esi
	mov	edi,offset32 SYSVMLocked
	VMMCall Get_Profile_Boolean
	or	eax,eax
	jz	short SYSVMNormal

	Assert_VM_Handle ebx

	mov	edx, [SH_CB_Offset]
	SetFlag [ebx.edx.SH_CB_VMDesc.VD_Flags],VD_F_VMLocked
SYSVMNormal:
    ;
    ; Allocate Switcher Screen list.
    ;
	mov	ecx,SIZE SwitcherStruc
	mov	eax,LF_Alloc_Error

	VMMCall List_Create

IFDEF DEBUG
	jnc	short SDID10
	debug_out "Could not allocate switcher list SHELL_Device_Init"
SDID10:
ENDIF
	jc	short SDINoList
	mov	[SwitcherList],esi
SDINoList:
    ;
    ; Get the memory size for the System VM
    ;
	mov	eax, 0000FFFFh
	xor	esi, esi			; WIN386 section
	mov	edi, offset32 Win_Max_Mem_Size_Str
	VMMCall Get_Profile_Decimal_Int
	movzx	eax,ax
	mov	[SYSMaxVM_Size], eax

	mov	eax, 256
	xor	esi, esi			; WIN386 section
	mov	edi, offset32 Win_Min_Mem_Size_Str
	VMMCall Get_Profile_Decimal_Int
	movzx	eax,ax
	mov	[SYSMinVM_Size], eax
    ;
    ; Set up the EXEC name for SYSTEM VM
    ;
	VMMCall _HeapAllocate,<<SIZE VMStart>,HeapZeroInit>
	or	eax,eax
	jz	SDEFatal

	mov	[SYSVMStartHand],eax

	mov	edi,[SYSVMStartHand]
	lea	edi, [edi.VM_PName]
	mov	edx,offset32 Sys_VM_Exec_Name

	VMMCall OpenFile

	pop	esi				; ESI -> Command tail
	jnc	short SDIOfOk
	jmp	[SH_VMEI_ErrorProcAddr] 	; MASM doesn't like this
						;   if you try to jump
						;   directly?????
SDIOfOk:
	push	eax				; File handle

	VMMcall Begin_Nest_Exec

	VMMcall Get_Cur_VM_Handle

	mov	ebp,[ebx.CB_Client_Pointer]
	pop	eax				; File handle
	mov	[ebp.Client_AX], 3E00h		; Close
	mov	[ebp.Client_BX], ax
	mov	eax, 21h

	VMMCall Exec_Int

	mov	edi,[SYSVMStartHand]
	lea	edi, [edi.VM_CommT]
	mov	ecx, (SIZE VM_CommT)/4		; ECX = # dwords to move
	cld
	rep movsd				; Copy it

	mov	edi,[SYSVMStartHand]
	lea	edi, [edi.VM_DrvDir]

	mov	[ebp.Client_AH], 19h
	mov	eax, 21h
	VMMCall Exec_Int

	mov	al,[ebp.Client_AL]
	mov	dl,al
	add	al,'A'
	cld
	stosb
	mov	ax,"\:"
	stosw

	push	edx		; Save drive
	VMMCall _Allocate_Temp_V86_Data_Area,<64,0>
	pop	edx
	or	eax,eax
	jnz	short SDIOK
	debug_out "SHELL Couldn't INIT, could not get TempVM"
	VMMcall Fatal_Memory_Error

SDIOK:
	mov	esi,eax
	mov	[ebp.Client_AH], 47h
	inc	dl		; Zero based drive # to 1 based drive #
	mov	[ebp.Client_DL], dl
	shl	eax, 12
	shr	ax, 12
	mov	[ebp.Client_SI], ax
	shr	eax, 16
	mov	[ebp.Client_DS], ax
	mov	eax, 21h
	VMMCall Exec_Int
	mov	ecx,64/4
	cld
	rep	movsd
	VMMCall _Free_Temp_V86_Data_Area

	VMMcall End_Nest_Exec

	clc
	ret

SDEFatal:
	Debug_Out "SHELL ERROR:  Could not alloc VM Start buffer"
	VMMcall Fatal_Memory_Error


EndProc SHELL_Device_Init

VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   SHELL_Int_2F_V86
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

BeginProc SHELL_Int_2F_V86, High_Freq

	mov	eax, [ebp.Client_EAX]
	cmp	ah, 17h
	jz	short I2FVM_ClipAPI
;-----------------------------------------------------------------------------
;
; REFLECT this INT 2F Multiplex
;
I2FVM_Reflect_Int:
	stc					; Reflect int to next handler
	ret					; Return without doing anything

I2FVM_ClipAPI:
	call	VMDA_Clipboard_Event
I2FVM_Consume_Int:
	clc					; Don't reflect/Chain int
	ret

EndProc SHELL_Int_2F_V86

BeginDoc
;******************************************************************************
;
;   SHELL_Get_Version
;
;   DESCRIPTION:
;
;   ENTRY:
;	None
;
;   EXIT:
;	AH = Major version
;	AL = Minor version
;	Carry Clear
;
;   USES:
;	FLAGS,EAX
;
;==============================================================================
EndDoc

BeginProc SHELL_Get_Version, Service

	mov	eax,SHELL_Cur_Version
	clc
	ret

EndProc SHELL_Get_Version

;******************************************************************************
;
;   SHELL_Event
;	See VMDAUTIL.ASM
;
;==============================================================================
BeginProc SHELL_Event, Service

	jmp	VMDA_EnQueue_Event

EndProc SHELL_Event

BeginDoc
;******************************************************************************
;
;   SHELL_SYSMODAL_Message
;
;   DESCRIPTION:
;	This procedure is called to Put up SYSMODAL messages  - Windows Shell
;
;   ENTRY:
;	EBX = VM Handle of VM responsible for message
;	EAX = Message box flags (SEE MB_xxxx in SHELL.INC)
;	      NOTE THAT MB_SYSTEMMODAL MUST BE SET.
;	ECX -> NUL terminated Message Text
;	EDI -> NUL terminated Caption Text == 0 for standard caption
;		-> NUL for No caption
;
;   EXIT:
;	EAX = Response code from dialog box (SEE IDxx in SHELL.INC)
;
;   USES:
;	Flags,EAX
;
;==============================================================================
EndDoc
BeginProc SHELL_SYSMODAL_Message, Service

	enter	0,0
	pushad

SSMEntryEAX	 equ	 dword ptr [ebp-4]
SSMBoxFlags	 equ	 dword ptr [ebp-4]
SSMEntryECX	 equ	 dword ptr [ebp-8]
SSMTextPtr	 equ	 dword ptr [ebp-8]
SSMEntryEDX	 equ	 dword ptr [ebp-12]
SSMEntryEBX	 equ	 dword ptr [ebp-16]
SSMVMHand	 equ	 dword ptr [ebp-16]
SSMEntryTemp	 equ	 dword ptr [ebp-20]
SSMEntryEBP	 equ	 dword ptr [ebp-24]
SSMEntryESI	 equ	 dword ptr [ebp-28]
SSMEntryEDI	 equ	 dword ptr [ebp-32]
SSMCaptionPtr	 equ	 dword ptr [ebp-32]

    ;
    ; Check for special "always full screen" flag (hang sys implies this.)
    ;
	testmem SSMBoxFlags, (MB_NOWINDOW+MB_HANGSYS)
	jnz	short SSMDisplayMsg
    ;
    ; If the critical section is not owned we can do this via VMDOSAPP,
    ;	else must do special stuff
    ;

	push	ebx
	VMMCall Get_Crit_Section_Status
	pop	ebx

	jnc	SHORT SSMNoCrit
SSMDisplayMsg:
	mov	esi,SSMCaptionPtr
	or	esi,esi
	jnz	short SSMCaption
	mov	esi,offset32 WindowsVMName

	VMMCall Test_Sys_VM_Handle	; SYS VM Handle?

	jz	short SSMCaption	; Yes
	mov	esi,[SH_CB_Offset]
	lea	esi,[ebx.esi.SH_CB_VMDesc.VD_Title]
SSMCaption:
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	call	TerminateSwitcherScreen

	VMMCall Get_System_Time

	mov	[Message_Start_Time],eax

	cCall	_SHELL_DisplayMessage,<SSMVMHand,SSMBoxFlags,SSMTextPtr,esi>

	mov	SSMEntryEAX,eax

	VMMCall Get_System_Time

	sub	eax,[Message_Start_Time]

	VMMCall Get_Cur_VM_Handle

	VMMCall Adjust_Execution_Time

	VMMCall End_Critical_Section

	jmp	SSMDone

SSMNoCrit:

	VMMCall Test_Sys_VM_Handle	; SYS VM Handle?

	jz	short SSMDisplayMsg	; Yes.. VMDOSAPP cannot handle
	cmp	[MessageEventProcSeg],0 ; Can VMDOSAPP handle?
IFDEF DEBUG
	jnz	short SSM10
	trace_out "SHELL_SYSMODAL_Message with no VMDOSAPP to call"
SSM10:
ENDIF
	jz	SSMDisplayMsg		; No

	VMMCall Get_System_Time

	mov	[Message_Start_Time],eax
	push	SSMEntryEAX
	push	ebx

	VMMCall Get_Sys_VM_Handle
    ;
    ; Pre-set the focus over to the SYS VM so that devices (like the VDD)
    ;	don't get unhappy about moving the focus off a suspended VM.
    ;
	xor	eax,eax 		; Do not set execution focus, suspend
					;  will take care of that
	call	VMDA_Set_Focus_Internal

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	mov	eax,High_Pri_Device_Boost
	mov	ecx, (PEF_Wait_For_STI OR PEF_Wait_Not_Crit OR PEF_Dont_Unboost)
	mov	edx,ebp
	mov	esi,offset32 SHELL_SYSModal_Msg_PriCallBk
	VMMCall Call_Priority_VM_Event	; ESI = event handle

	pop	ebx			; Recover VM Handle Messaging

	VMMCall End_Crit_And_Suspend

	jnc	short Sus_Worked
    ;
    ; Attempt to suspend failed!
    ;
	or	esi,esi 		; Already called event?
	jz	short Sus_Worked_End	; Yes, OK
	mov	SSMEntryEAX,0FFFFFFFFh	; Set failure

	VMMCall Cancel_Priority_VM_Event ; Also cancels the BOOST

Sus_Worked_End:

	VMMCall End_Critical_Section

Sus_Worked:
	pop	eax			; EntryEAX
	cmp	SSMEntryEAX,0FFFFFFFFh	; Did the attempt fail?
	jne	short SSMDone		; No have response
	mov	SSMEntryEAX,eax 	; Restore EntryEAX
	jmp	SSMDisplayMsg		; Put on screen

SSMDone:
	popad
	leave
	ret

EndProc SHELL_SYSMODAL_Message

BeginProc SHELL_SYSModal_Msg_PriCallBk

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short SSMPriCBD10
	debug_out "SHELL_SYSModal_Msg_PriCallBk Not in sys VM"
SSMPriCBD10:
ENDIF
	push	ebp
	push	ebx
	mov	ebp,edx
	mov	esi,offset32 SHELL_SYSModal_Msg_CallBk
	mov	eax,SSMBoxFlags
	and	eax,NOT (MB_ASAP + MB_NOWINDOW + MB_HANGSYS) ; Turn these off
	mov	ecx,SSMTextPtr
	mov	edi,SSMCaptionPtr
	mov	ebx,SSMVMHand

	VxdCall SHELL_Message

	jnc	short SSMPriCBDone
	mov	eax,0FFFFFFFFh		; Set failure...
	call	SHELL_SYSModal_Msg_CallBk
SSMPriCBDone:
	pop	ebx
	pop	ebp
	ret

EndProc SHELL_SYSModal_Msg_PriCallBk

BeginProc SHELL_SYSModal_Msg_CallBk

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short SSMCBD10
	debug_out "SHELL_SYSModal_Msg_CallBk Not in sys VM"
SSMCBD10:
ENDIF
	push	ebp
	push	ebx
	mov	ebp,edx 	; Point to SHELL_SYSMODAL_Message Frame
	mov	SSMEntryEAX,eax
	mov	ebx,SSMVMHand	; Resume this VM

	VMMCall Validate_VM_Handle
IFDEF DEBUG
	jnc	short SSMCBD20
	debug_out "VM handle messaging (#ebx) is suddenly gone SHELL_SYSModal_Msg_CallBk"
SSMCBD20:
ENDIF
	jc	short SkipResume; VM handle disappeared!

	VMMCall Resume_VM

SkipResume:
	pop	ebx		; Recover SYS VM Handle (current VM)
    ;
    ; Undo Boost to SYS VM
    ;
	VMMCall Get_System_Time

	sub	eax,[Message_Start_Time]

	Assert_Cur_VM_Handle ebx

	VMMCall Adjust_Execution_Time

	mov	eax,High_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

	pop	ebp
	ret

EndProc SHELL_SYSModal_Msg_CallBk

BeginDoc
;******************************************************************************
;
;   SHELL_Message
;
;   DESCRIPTION:
;	This procedure is called to Put up messages - Windows Shell
;
;   ENTRY:
;	EBX = VM Handle of VM responsible for message
;	EAX = Message box flags (SEE MB_xxxx in SHELL.INC)
;	ECX -> NUL terminated Message Text
;	EDI -> NUL terminated Caption Text == 0 for standard caption
;		-> NUL for No caption
;	ESI -> Call back procedure to call with response when dialog is
;		finished == 0 if no call back desired
;	EDX = Reference data for call back
;
;   EXIT:
;	Carry Clear
;	    EAX is "Event Handle" of message
;	Carry Set
;	    Message cannot be displayed (insufficient memory)
;	    CALLER MAY WISH TO CALL SHELL_SYSMODAL_MESSAGE IN THIS CASE.
;	    SHELL_Sysmodal_Message will not fail.
;
;   CALL BACK:
;	Called when message box is complete
;	EAX = Response code from dialog box (SEE IDxx in SHELL.INC)
;	EDX = reference data
;	NOTE that the Current VM will not necessarily be entry EBX on call back
;
;   USES:
;	Flags,EAX
;
;==============================================================================
EndDoc
BeginProc SHELL_Message, Service

	enter	0,0
	pushad

SMEntryEAX	equ	dword ptr [ebp-4]
SMBoxFlags	equ	dword ptr [ebp-4]
SMEntryECX	equ	dword ptr [ebp-8]
SMTextPtr	equ	dword ptr [ebp-8]
SMEntryEDX	equ	dword ptr [ebp-12]
SMCallBkData	equ	dword ptr [ebp-12]
SMEntryEBX	equ	dword ptr [ebp-16]
SMVMHand	equ	dword ptr [ebp-16]
SMEntryTemp	equ	dword ptr [ebp-20]
SMEntryEBP	equ	dword ptr [ebp-24]
SMEntryESI	equ	dword ptr [ebp-28]
SMCallBkAddr	equ	dword ptr [ebp-28]
SMEntryEDI	equ	dword ptr [ebp-32]
SMCaptionPtr	equ	dword ptr [ebp-32]

	VMMCall Get_System_Time

	mov	[Message_Start_Time],eax

	mov	esi,[ListHndMsg]
	or	esi,esi
	jz	short SM01

	VMMCall List_Allocate

	jnc	short SM00
	xor	eax,eax
SM00:
	or	eax,eax
SM01:
IFDEF DEBUG
	jnz	short SM05
	trace_out "SHELL_Message could not allocate management data structure"
SM05:
ENDIF
	stc
	jz	DEBFAR SMDone

	VMMCall List_Attach

	mov	edi,eax
	mov	[edi.MessgVMHand],ebx
	xor	eax,eax
	mov	[edi.MessgPrivFlags],eax
	mov	eax,SMTextPtr
	mov	[edi.MessgTextPtr],eax
	mov	eax,SMBoxFlags
	mov	[edi.MessgBoxFlags],eax
	mov	eax,SMCaptionPtr
	mov	[edi.MessgCapPtr],eax
	mov	eax,SMCallBkAddr
	mov	[edi.MessgCallBk],eax
	mov	eax,SMCallBkData
	mov	[edi.MessgRefData],eax
	mov	eax,SMBoxFlags
	mov	[edi.MessgFlags],eax
	mov	edx,edi
	cmp	[MessageEventProcSeg],0 ; Can VMDOSAPP handle?
IFDEF DEBUG
	jnz	short SM10
	trace_out "SHELL_Message with no VMDOSAPP to call"
SM10:
ENDIF
	jnz	short SMNormMsg 	; Yes
SMScreenMsg:

	VMMCall Get_Cur_VM_Handle

	stc
	call	Shell_Message_Call_Back
	clc
	jmp	short SMDone

SMNormMsg:
	VMMCall Test_Sys_VM_Handle	; Messaging on SYS VM?
	je	short SMScreenMsg	; YES, go ON SCREEN

	push	ebx
	VMMCall Get_Crit_Section_Status
	pop	ebx

	jc	short SMDoPriCB
	testreg eax,(MB_ASAP+MB_SYSTEMMODAL)
	jnz	short SMDoPriCB
	mov	esi,offset32 SHELL_Message_Call_Back
	mov	ecx,VDA_Display_Message
	xor	eax,eax 		; wParam 0

	VxDCall SHELL_Event

	jc	short SMDone
SMDone1:
	mov	SMEntryEAX,edi
SMDone:
	popad
	leave
	ret

SMDoPriCB:

	VMMCall Get_Sys_VM_Handle

	SetFlag [edx.MessgPrivFlags],MSF_HasBoost
	mov	ecx, (PEF_Wait_For_STI OR PEF_Wait_Not_Crit OR PEF_Dont_Unboost)
	mov	eax,High_Pri_Device_Boost
	mov	esi,offset32 SHELL_Msg_PriCallBk

	VMMCall Call_Priority_VM_Event

	clc
	jmp	short SMDone1

EndProc SHELL_Message


BeginProc SHELL_Msg_PriCallBk

IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short SMPriCBD10
	debug_out "SHELL_Msg_PriCallBk Not in sys VM"
SMPriCBD10:
ENDIF
	push	ebx
	mov	ebx,[edx.MessgVMHand]

	VMMCall Validate_VM_Handle
IFDEF DEBUG
	jnc	short SMPriCBD20
	debug_out "VM handle messaging (#ebx) is suddenly gone SHELL_Msg_PriCallBk"
SMPriCBD20:
ENDIF
	jc	short VMGone3		; VM handle disappeared, carry set if jmp
	xor	eax,eax 		; Assume wParam is 0
	testmem [edx.MessgBoxFlags],(MB_ASAP+MB_SYSTEMMODAL)
	jz	short NormMsg2
	or	eax,SE_WP_SetFocusBoost + 00000001h	; Non-zero wParam
NormMsg2:
	Assert_VM_Handle ebx

	mov	esi,offset32 SHELL_Message_Call_Back
	mov	ecx,VDA_Display_Message

	VxDCall SHELL_Event

	jnc	short SMPriCBDone

	debug_out "Could not place message event SHELL_Msg_PriCallBk"
VMGone3:
	mov	edi,edx 		; Point to message structure
	mov	eax,IDOK
	call	Internal_SHELL_Msg_CB
SMPriCBDone:
	pop	ebx
	ret

EndProc SHELL_Msg_PriCallBk

BeginProc SHELL_Message_Call_Back

	pushad
	mov	edi,edx
	jnc	short SHMshCBOK

	trace_out "Postmessage failed, msg on SYS VM, or no VMDOSAPP SHELL_Message_Call_Back"

	push	ebx
	mov	esi,[edi.MessgCapPtr]
	or	esi,esi
	jnz	short SSMCaption2
	mov	esi,offset32 WindowsVMName
	mov	ebx,[edi.MessgVMHand]

	VMMCall Test_Sys_VM_Handle	; SYS VM Handle?

	jz	short SSMCaption2	; Yes
	mov	esi,[SH_CB_Offset]
	lea	esi,[ebx.esi.SH_CB_VMDesc.VD_Title]
SSMCaption2:

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	call	TerminateSwitcherScreen

	cCall	_SHELL_DisplayMessage,<ebx,[edi.MessgBoxFlags],[edi.MessgTextPtr],esi>

	push	eax

	VMMCall Get_System_Time

	mov	ecx,eax
	xchg	ecx,[Message_Start_Time]
	sub	eax,ecx

	VMMCall Get_Cur_VM_Handle

	VMMCall Adjust_Execution_Time

	VMMCall End_Critical_Section

	pop	eax
	pop	ebx
	jmp	short DoCB

SHMshCBOK:
IFDEF DEBUG
	VMMCall Test_Sys_VM_Handle
	jz	short SMCBD10
	debug_out "SHELL_Message_Call_Back Not in sys VM"
SMCBD10:
ENDIF
	mov	eax,[ebp.Client_ECX]	; Dialog response code in ECX from VMDA
DoCB:
	call	Internal_SHELL_Msg_CB
	popad
	ret

EndProc SHELL_Message_Call_Back

BeginProc Internal_SHELL_Msg_CB

	cmp	[edi.MessgCallBk],0
	jz	short SMCNoCallBack
	mov	edx,[edi.MessgRefData]
	push	edi
	push	ebx
	call	[edi.MessgCallBk]
	pop	ebx
	pop	edi
SMCNoCallBack:
    ;
    ; Undo Boost we gave SYS VM if needed
    ;
	btr	[edi.MessgPrivFlags],MSF_HasBoostBit
	jnc	short SMCBFree

	VMMCall Get_Cur_VM_Handle

	VMMCall Get_System_Time

	sub	eax,[Message_Start_Time]

	VMMCall Adjust_Execution_Time

	VMMCall Get_Sys_VM_Handle

	mov	eax,High_Pri_Device_Boost
	neg	eax

	VMMCall Adjust_Exec_Priority

SMCBFree:
	mov	eax,edi
	mov	esi,[ListHndMsg]

	VMMCall List_Remove

	VMMCall List_Deallocate

	ret

EndProc Internal_SHELL_Msg_CB

BeginDoc
;******************************************************************************
;
;   SHELL_GetVMInfo
;
;   SHELL VERSION MUST BE >= 30Ah
;
;   DESCRIPTION:
;	This service allows a VxD to find out various PIF information
;	settings for a VM
;
;   ENTRY:
;	EBX = VM Handle of VM
;
;	NOTE that you should NOT call this service at Create_VM time
;	as it will not return proper information. This call is not
;	valid till AFTER Create_VM calls to all devices are complete.
;
;   EXIT:
;	EAX = Flags for VM EBX
;	ECX = More Flags for VM EBX
;	PLEASE NOTE: The undefined bits in EAX and ECX are RESERVED, DO NOT
;		     depend on them being 0. In future revs, some of the
;		     undefined bits will be defined and may start having
;		     non-zero values.
;	EDX - Reserved for future expansion of service
;	ESI - Reserved for future expansion of service
;	EDI - Reserved for future expansion of service
;
;   USES:
;	Flags,EAX,ECX,EDX,ESI,EDI
;
;==============================================================================
EndDoc
BeginProc SHELL_GetVMInfo, SERVICE

.erre SGVMI_Windowed	EQ  VD_F_Window
.erre SGVMI_ALTTABdis	EQ  VD_F_ALTTABdis
.erre SGVMI_ALTESCdis	EQ  VD_F_ALTESCdis
.erre SGVMI_ALTSPACEdis EQ  VD_F_ALTSPACEdis
.erre SGVMI_ALTENTERdis EQ  VD_F_ALTENTERdis
.erre SGVMI_ALTPRTSCdis EQ  VD_F_ALTPRTSCdis
.erre SGVMI_PRTSCdis	EQ  VD_F_PRTSCdis
.erre SGVMI_CTRLESCdis	EQ  VD_F_CTRLESCdis
.erre SGVMI_HasHotKey	EQ  VD_F_HasHotKey
.erre SGVMI_Polling	EQ  VD_F_PollingDetect
.erre SGVMI_FastPaste	EQ  VD_F_INT16Paste
.erre SGVMI_NoHMA	EQ  VD_F_NoHMA
.erre SGVMI_XMS_Lock	EQ  VD_F_XMS_Is_Lock
.erre SGVMI_EMS_Lock	EQ  VD_F_EMS_Is_Lock
.erre SGVMI_V86_Lock	EQ  VD_F_VMLocked
.erre SGVMI_ClsExit	EQ  VD_F_ExitClose

	Assert_VM_Handle ebx

	push	ebx
	add	ebx,[SH_CB_Offset]
	mov	eax,[ebx.SH_CB_VMDesc.VD_Flags]
	mov	ecx,[ebx.SH_CB_VMDesc.VD_Flags2]
	and	eax,VD_Flags_Exported
	and	ecx,VD_Flags2_Exported
    ;
    ; Set the reserved registers to -1 to make sure we change them.
    ;
	xor	edx,edx
	dec	edx
	mov	esi,edx
	mov	edi,edx
	pop	ebx
	ret

EndProc SHELL_GetVMInfo

;******************************************************************************
;
;   SHELL_Sys_Control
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

Begin_Control_Dispatch SHELL_Sys

	Control_Dispatch Sys_Critical_Init, SHELL_Sys_Critical_Init
	Control_Dispatch Device_Init,	    SHELL_Device_Init
	Control_Dispatch Sys_VM_Init,	    SHELL_Sys_VM_Init
	Control_Dispatch Create_VM,	    SHELL_Create_VM
	Control_Dispatch VM_Not_Executeable,SHELL_VM_Not_Executeable
	Control_Dispatch VM_Critical_Init,  SHELL_VM_Crit_Init
	Control_Dispatch VM_Init,	    SHELL_VM_Init
	Control_Dispatch Set_Device_Focus,  SHELL_SetFocus
	Control_Dispatch Destroy_VM,	    SHELL_Control_Destroy
	Control_Dispatch Init_Complete,     _SHELL_Msg_Init
IFDEF DEBUG
	Control_Dispatch Debug_Query,	    SHELL_Dump_Debug_Info
ENDIF

End_Control_Dispatch SHELL_Sys


;******************************************************************************
;
;   SHELL_Sys_VM_Init
;
;   DESCRIPTION:
;	This procedure is called when all devices have been fully initialized
;	and the system VM is being initialized and created.  It is the
;	responsibility of SHELL to execute KRNL386.Exe.
;
;   ENTRY:
;	EBX = Sys_VM_Handle
;	ESI -> Command line parameters
;
;   EXIT:
;
;   USES:
;
;==============================================================================


BeginProc SHELL_Sys_VM_Init

	Assert_VM_Handle ebx

	mov	esi, [SYSMaxVM_Size]		; Maximum size for system VM
	mov	edi, [SYSMinVM_Size]		; Minimum size for system VM
	cmp	edi,640 			; Special magic number?
	jne	short Set_SYS_MinA		; No
	mov	edi,0000FFFFh			; 640 == -1
Set_SYS_MinA:
	cmp	esi,640 			; Special magic number?
	jne	short Set_SYS_Min		; No
	mov	esi,0000FFFFh			; 640 == -1
Set_SYS_Min:

	VMMcall _GetFirstV86Page

	shl	eax, 2				; Pages to K bytes
	cmp	esi,0000FFFFh			; Special value?
	jne	short NormalMaxSYS		; No

	VMMcall _GetLastV86Page

	inc	eax
	shl	eax,2				; Pages to K bytes
	mov	esi,eax
	jmp	short MaxisMaxPosSYS

NormalMaxSYS:
	add	esi, eax
MaxisMaxPosSYS:
	cmp	edi,0000FFFFh			; Special value?
	jne	short NormalMinSYS		; No

	VMMcall _GetLastV86Page

	inc	eax
	shl	eax,2				; Pages to K bytes
	mov	edi,eax
	jmp	short MinisMaxPosSYS

NormalMinSYS:
	add	edi, eax
MinisMaxPosSYS:
	cmp	edi,esi
	jbe	short MaxMinOK
	mov	edi,esi
MaxMinOK:
	xor	ecx, ecx
	mov	edx, [SH_CB_Offset]
	testmem [ebx.edx.SH_CB_VMDesc.VD_Flags],VD_F_VMLocked
	jz	short SYSVMIsNormal
	or	ecx, AV86PLocked
SYSVMIsNormal:
	VxDCall V86MMGR_Allocate_V86_Pages	; Q: Could we allocate the mem?
	jc	SH_Fatal_Exec_Mem_Error 	;    N: Not enough memory
						;    Y: Good!  We're OK
	mov	[SYSTrueVM_Size],eax
    ;
    ; Make sure SYS VM is Background, non-windowed
    ;
	VMMCall Get_Time_Slice_Priority

	mov	esi,[SH_CB_Offset]
	ClrFlag [ebx.esi.SH_CB_VMDesc.VD_Flags],(VD_F_Window+VD_F_Exclusive)
	SetFlag [ebx.esi.SH_CB_VMDesc.VD_Flags],VD_F_Background
	mov	[ebx.esi.SH_CB_VMDesc.VD_FPriority],cx
	mov	[ebx.esi.SH_CB_VMDesc.VD_BPriority],dx
	and	eax,NOT (VMStat_Exclusive)
	or	eax,VMStat_Background
	or	eax,[SYS_VM_Excl_Flg]
	or	eax,[All_VM_Excl_Flg]
	push	eax
	xor	eax,eax 			; Not windowed

	VxDCall VDD_Set_VMType

	pop	eax
IFDEF DEBUG
	pushad
	VMMCall Get_Cur_VM_Handle
	VMMCall Test_SYS_VM_Handle
	je	short OKYDOKEY
	debug_out "SHELL_SYS_VM_Init cur vm not sys vm"
OKYDOKEY:
	popad
ENDIF
	VMMCall Set_Time_Slice_Priority
IFDEF DEBUG
	jnc	short SSVMD10
	debug_out "Set_Time_Slice_Priority of sys VM failed??? SHELL_Sys_VM_Init"
SSVMD10:
ENDIF
	jc	SH_Fatal_Exec_Mem_Error2	; Not a reasonable message
						;  to print, but this should
						;  never happen
    ;
    ; Set up the standard Hot keys
    ;
	VxDCall VDD_Get_GrabRtn

	mov	[VDD_Grab_Addr],esi

IF1
%OUT NOTE MANUAL cCall, LINE IS TOO LONG OTHERWISE
ENDIF
	push	0
	push	offset32 Shell_CancelPaste
	push	0
	push	offset32 Shell_TaskMan
	push	0
	push	offset32 Shell_PRTSCN
	push	1
	push	offset32 Shell_ALTSPC_ENT
	push	0
	push	offset32 Shell_ALTSPC_ENT
	push	1
	push	offset32 Shell_ALTTAB_ESC
	push	0
	push	offset32 Shell_ALTTAB_ESC
	call	_RegisterStdHotKeys
	add	esp,14*4

	mov	esi,offset32 HotKeyHandleTable
	lodsd
	mov	ecx,eax
	jecxz	SSVMISkip
SSVMDisableSYSLp:
	mov	eax,[esi.KDKeyHandle]
	or	eax,eax
	jz	short SSVMSkipSYSDis

	VxDCall VKD_Local_Disable_Hot_Key

SSVMSkipSYSDis:
	add	esi,SIZE Key_Def_Struc
	loop	SSVMDisableSYSLp
    ;
    ; "Exec" the system VM
    ;
SSVMISkip:
	mov	edi,[SYSVMStartHand]
	lea	eax, [edi.VM_PName]
	lea	ecx, [edi.VM_DrvDir]
	lea	edx, [edi.VM_CommT]

	VxDCall _DOSMGR_Set_Exec_VM_Data,<ebx,edx,eax,ecx>

	VMMCall _HeapFree,<edi,0>

	VxDCall _DOSMGR_Exec_VM,<ebx,[SYSTrueVM_Size],<offset32 SHELL_VM_Exec_IRET>,0>

	clc					; No error
	ret

SH_Fatal_Exec_Mem_Error:
	Debug_Out "SHELL ERROR:  Not enough memory to run KRNL386.EXE"
SH_Fatal_Exec_Mem_Error2:
	Fatal_Error <OFFSET32 Win86_Exec_Mem_Error>

EndProc SHELL_Sys_VM_Init

;******************************************************************************
;
;   SHELL_Create_VM
;
;   DESCRIPTION:
;	This procedure is called when all devices have been fully initialized
;	and the system VM is being initialized and created.  It is the
;	responsibility of SHELL to execute KRNL386.EXE.
;
;   ENTRY:
;	ESI -> Create VM data structure from VMDOSAPP
;		(fword offsets relocated to FLAT)
;	EBX = VM Handle of VM being created
;
;   EXIT:
;	Carry Set
;	  Error
;	Carry Clear
;	  OK
;
;   USES:
;	All but SEGS,EBP
;
;==============================================================================

BeginProc SHELL_Create_VM

    ;
    ; Create the clipboard semaphore and save it in the control block
    ;
	mov	edi,[SH_CB_Offset]
	xor	ecx,ecx 			; Initial token count is 0

	VMMCall Create_Semaphore

IFDEF DEBUG
	jnc	short SHCVD10
	debug_out "Could not create clipboard semaphore for new VM #EBX"
SHCVD10:
ENDIF
	jc	SH_CV_Fail
	mov	[ebx.edi.SH_CB_ClipSemHand],eax
    ;
    ; Copy create VM structure into control block
    ;
	lea	edi,[ebx.edi.SH_CB_VMDesc]
	push	edi				; Save CB offset of VM descrip
	mov	ecx,SIZE VM_Descriptor
	cld
	rep	movsb
    ;
    ; Set the type and priorities
    ;
	VMMCall Get_Time_Slice_Priority
	pop	esi				; SH_CB_VmDesc Pointer
	mov	ecx, [esi.VD_Flags]
	and	eax, NOT (VMStat_Exclusive + VMStat_Background)
	mov	edi,[SH_CB_Offset]
	and	ecx, VD_F_Exclusive + VD_F_Background
	or	eax, ecx
	or	eax, [All_VM_Excl_Flg]
	mov	cx, [esi.VD_FPriority]		; Give VM forgrnd priority
	mov	dx, [esi.VD_BPriority]		; Give VM bkground priority
IFDEF DEBUG
	pushad
	VMMCall Get_Cur_VM_Handle
	VMMCall Test_SYS_VM_Handle
	je	short OKYDOKEY2
	debug_out "SHELL_Create_VM cur vm not sys vm"
OKYDOKEY2:
	popad
ENDIF
	VMMCall Set_Time_Slice_Priority

IFDEF DEBUG
	jnc	short SCVMD10
	debug_out "Initial Set_Time_Slice_Priority failed SHELL_Create_VM"
SCVMD10:
ENDIF
	jc	SH_CV_Fail			; Hmm.. Initial set failed????
	push	esi				; SH_CB_VmDesc Pointer
	movzx	edi, [esi.VD_MinMem]
	movzx	esi, [esi.VD_MaxMem]
	cmp	edi,640 			; Special magic number?
	jne	short Set_VM_MinA		; No
	mov	edi,0000FFFFh			; 640 == -1
Set_VM_MinA:
	cmp	esi,640 			; Special magic number?
	jne	short Set_VM_Min		; No
	mov	esi,0000FFFFh			; 640 == -1
Set_VM_Min:

	VMMcall _GetLastV86Page

	inc	eax
	shl	eax,2				; Pages to K bytes
	mov	ecx,eax

	VMMcall _GetFirstV86Page

	shl	eax, 2				; Pages to K bytes
	cmp	esi,0000FFFFh			; Special value?
	jne	short End_Set1
	mov	esi,ecx
	jmp	short ChkMin

End_Set1:
	add	esi, eax
ChkMin:
	cmp	edi,0000FFFFh
	jne	short End_Set2
	mov	edi,ecx
	jmp	short MinisMaxPos

End_Set2:
	add	edi, eax
MinisMaxPos:
	xor	ecx, ecx
	pop	eax
	push	eax
	testmem [eax.VD_Flags],VD_F_VMLocked
	jz	short VMIsNormal
	or	ecx, AV86PLocked
VMIsNormal:
	VxDCall V86MMGR_Allocate_V86_Pages	; Q: Could we allocate the mem?
	pop	esi				; SH_CB_VmDesc Pointer
	jc	SH_CV_Exit			;    N: Return with error
	mov	[esi.VD_VMSize],eax		;    Y: Set true size
    ;
    ; Set EMS and XMS Limits
    ;
	mov	ecx,EMS_XMS_Limit_DisableHMA	; Set HMA bit
	testmem [esi.VD_Flags],VD_F_NoHMA
	jnz	short NoHMA
	mov	ecx,EMS_XMS_Limit_EnableHMA
NoHMA:
	testmem [esi.VD_Flags],VD_F_EMS_Is_Lock ; Set EMS locked bit
	jz	short EMSUnlocked
	or	ecx,EMS_XMS_Limit_EMS_Is_Locked
EMSUnlocked:
	testmem [esi.VD_Flags],VD_F_XMS_Is_Lock ; Set XMS locked bit
	jz	short XMSUnlocked
	or	ecx,EMS_XMS_Limit_XMS_Is_Locked
XMSUnlocked:
	movzx	eax,[esi.VD_MinEMSMem]
	movzx	edx,[esi.VD_MaxEMSMem]
	cmp	dx,0FFFFh
	jnz	short NoMxAdj1
	mov	edx,0FFFFFFFFh
NoMxAdj1:
	movzx	edi,[esi.VD_MaxXMSMem]
	cmp	di,0FFFFh
	jnz	short NoMxAdj2
	mov	edi,0FFFFFFFFh
NoMxAdj2:
	push	esi
	movzx	esi,[esi.VD_MinXMSMem]
	VxDCall V86MMGR_Set_EMS_XMS_Limits	; Could we set limit?
	pop	esi
	jc	short SH_CV_Exit		;    N: Return with error
    ;
    ;	Set up the stuff for call to DOSMGR_Exec_VM
    ;
    ;	    EBX is VM Handle of new VM
    ;	    ESI -> create structure
    ;
	Assert_VM_Handle ebx

	VxDCall _DOSMGR_Set_Exec_VM_Data,<ebx,<DWORD PTR [esi.VD_CmdLine]>,<DWORD PTR [esi.VD_ProgName]>,<DWORD PTR [esi.VD_DrivePath]>>

	push	esi
	push	ebx
	VMMCall Get_Sys_VM_Handle
	mov	esi,ebx
	pop	ebx

	VxDCall DOSMGR_Copy_VM_Drive_State

	pop	esi
    ;
    ; Register directed hot key if specified
    ;
	testmem [esi.VD_Flags],VD_F_HasHotKey
	jz	short SVMINoHotKey
	lea	eax,[esi.VD_HotKeyBuf]

	cCall	_RegisterVMHotKey,<eax,<offset32 Shell_HotKey>,ebx,Local_Key>

	mov	ecx,[SH_CB_Offset]
	or	eax,eax
	jnz	short SVMISetHotKey
	SetFlag [ebx.ecx.SH_CB_Flags],SH_CB_F_HotKeyProb
	jmp	short SVMINoHotKey

SVMISetHotKey:
	mov	[ebx.ecx.SH_CB_HotKeyHandle],eax
    ;
    ; Disable EAX hot key in the SYS VM.
    ;
	VMMCall Get_SYS_VM_Handle

	VxDCall VKD_Local_Disable_Hot_Key

SVMINoHotKey:
	clc
SH_CV_Exit:
	ret

SH_CV_Fail:
	mov	eax,GSDVME_InsMemDev
	lea	edx,[SHELL_DDB.DDB_Name]
	xor	ebx,ebx
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	stc
	jmp	short SH_CV_Exit

EndProc SHELL_Create_VM

;******************************************************************************
;
;   SHELL_SetFocus
;
;   DESCRIPTION:
;	This procedure is called set focus occurs
;	If this is a critical setfocus (EDX == 0) and the VM is windowed
;	we must convert it to non-windowed
;
;   ENTRY:
;	EBX = VM Handle of VM being Set Focused to
;	EDX == 0 if critical focus
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc SHELL_SetFocus

	push	0
	or	edx,edx
	jnz	SSFDone
	push	edi			; Save Possible Associated VM handle
	push	esi			; Save extra flags

	Assert_VM_Handle ebx

	testmem [SwitcherFlags],SH_SS_F_SwitcherInProg
	jz	short NotInSwMode

	trace_out "Dev Crit SetFocus VM #EBX while in switcher screen"

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	or	byte ptr [esp+8],1
	call	TerminateSwitcherScreen
NotInSwMode:
	mov	ecx,[SH_CB_Offset]
	btr	[ebx.ecx.SH_CB_VMDesc.VD_Flags],VD_F_WindowBit
	jnc	short SSFSwtchCont

	xor	eax,eax 		; Change to non-windowed

	VxDCall VDD_Set_VMType

	mov	ecx,VDA_Type_Chng	; Tell VMDOSAPP type has changed
	xor	eax,eax 		; No wParam
	xor	esi,esi 		; No Call back
	xor	edx,edx

	VxDCall SHELL_Event

SSFSwtchCont:
	pop	esi			; Recover extra flags
	pop	edi			; And Possible associated VM handle
	mov	ecx, VDA_Switch_Context
	mov	eax, SE_WP_SetFocusBoost

	VMMCall Test_SYS_VM_Handle

	jne	short SSFNormVM
	or	eax,1			; Focus to SYS VM
	testreg esi,00000001H		; VM critical set focus to SYS VM?
	jz	short SSFNotPanic	; No
	mov	ecx, VDA_Switch_CntxtPanic
	trace_out "Panic device crit set focus to SYS VM, Assoc VM #EDI"
	or	edi,edi 		; Associated VM handle?
	jz	short SSFNotPanic	; No
	cmp	ebx,edi 		; Associated VM SYS VM?
	je	short SSFNotPanic	; Yes, can't use him
	xchg	ebx,edi

	VMMCall Validate_VM_Handle	; Valid?

	jnc	short SSFNormVM 	; Yes, use Assoc VM to send message
	xchg	ebx,edi 		; No, go back to SYS VM
SSFNotPanic:
    ;
    ; We must now find a VM to send this message on.
    ;	Note the following call will either get a VM handle of an old app VM
    ;	or it will return the SYS VM handle (no VMs besides SYS VM). For the
    ;	latter case this means there is no VMDOSAPP to send a message to
    ;	anyway so the VM handle doesn't really matter......
    ;
	VMMCall Get_Next_VM_Handle

    ;
    ; We need to avoid problems with "continuing INT 24s". User specifies
    ;	MANY RETRYs that never work and the VM doesn't leave the critical
    ;	section between INT 24s. We do not want to continue to send the exact
    ;	same event to VMDOSAPP over and over as it is pointless. Specifically
    ;	we can exhaust the WIN386 heap due to the heap allocate done for each
    ;	event.
    ;
SSFNormVM:
	bts	[User_Busy_Flgs],UBF_I24WaitBit ; Flag a wait for I24 processing
	jnc	short DoEvent			; Wasn't set, do it
	cmp	ax,[I24Wait_Last_wParm] 	; Same event?
	jne	short DoEvent			; No
	cmp	ebx,[I24Wait_Last_VM]		; Same event?
	jne	short DoEvent			; No
	cmp	ecx,[I24Wait_Last_Event]	; Same event?
	je	short SSFDone			; YES, do not send it again.
DoEvent:
	mov	[I24Wait_Last_VM],ebx
	mov	[I24Wait_Last_Event],ecx
	mov	[I24Wait_Last_wParm],ax
	mov	esi,offset32 SHELL_Dev_Crit_SF_Call_Back
	xor	edx,edx 			; No ref data

	VxDCall SHELL_Event

    ;
    ; NOTE THAT EBX MAY HAVE BEEN CHANGED HERE!!!!!!
    ;
SSFDone:
	pop	eax
	or	eax,eax
	jz	short NoEndCrit

	VMMCall End_Critical_Section

NoEndCrit:
	clc
	ret

EndProc SHELL_SetFocus

;******************************************************************************
;
;   SHELL_Dev_Crit_SF_Call_Back
;
;   DESCRIPTION:
;	This procedure is the call back for device crit setfocus VMDOSAPP
;	events. All it does is clear the UBF_I24WaitBit to reset the state
;
;   ENTRY:
;	Carry Set
;	    Event could not be placed in VMDOSAPP queue
;	    EDX = reference data
;	    NOTE THAT EBX != VM Handle of event!!!!!!!!!!!
;	Carry Clear
;	    Called when VMDOSAPP signals event processing complete
;	    EBP -> VMDOSAPP Client frame so registers can be accessed
;	    EDX = reference data
;	    NOTE THAT EBX != VM Handle of event!!!!!!!!!!!
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc SHELL_Dev_Crit_SF_Call_Back

	btr	[User_Busy_Flgs],UBF_I24WaitBit
	ret

EndProc SHELL_Dev_Crit_SF_Call_Back

;******************************************************************************
;
;   SHELL_VM_Not_Executeable
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX is VM handle going not executeable
;	EDX is flags (reason for termination)
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc SHELL_VM_Not_Executeable

	mov	esi,[SH_CB_Offset]
	xor	eax,eax
	xchg	eax,[ebx.esi.SH_CB_ClipSemHand]
	or	eax,eax
	jz	short NoDestSem

	VMMCall Destroy_Semaphore

NoDestSem:
	mov	ecx,VDA_Crash_Event
	testreg edx,VNE_Crashed
	jnz	short Is_Crash
	mov	ecx,VDA_Terminated
	jmp	short Isnt_Crash

Is_Crash:
	mov	[ebx.esi.SH_CB_Exit_Code],VMDA_EXIT_Crash
Isnt_Crash:
	testmem [ebx.esi.SH_CB_Flags],SH_CB_F_VMDADest
	jnz	No_Event
	xor	eax,eax 			; wParam = 0
	pushad
    ;
    ; If this is the Focus VM, set the focus to the SYSTEM VM, else
    ;	leave focus where it is (VM exiting in background)
    ;
	VxdCall VKD_Get_Kbd_Owner

	cmp	ebx,[esp.Pushad_EBX]
	jne	short NoSetFocus

	VMMCall Get_SYS_VM_Handle

	mov	eax,1				; Set execution focus too
	call	VMDA_Set_Focus_Internal
NoSetFocus:
	popad
	testreg edx,VNE_CreateFail
	jnz	No_Event
	testreg edx,(VNE_CrInitFail+VNE_InitFail)
	jz	short CheckExecErr
	push	ecx
	xor	ecx,ecx

	VMMCall GetSetDetailedVMError		; Get Error

	pop	ecx
	jnz	short No_Err2
Stock_Err:
	mov	eax,8				; Std Out of memory
	xor	edx,edx
	jmp	short No_Err

CheckExecErr:
	testmem [ebx.esi.SH_CB_Flags],SH_CB_F_ExecErr
	jnz	short Set_Exec_Err
	cmp	ecx,VDA_Crash_Event
	jne	short No_Err
	push	ecx
	xor	ecx,ecx

	VMMCall GetSetDetailedVMError		; Get Error

	pop	ecx
	jmp	short No_Err2

Set_Exec_Err:
	movzx	eax,[ebx.esi.SH_CB_Err_Code]
No_Err:
	xor	edx,edx
No_Err2:
    ; EAX = Error Code 0 if none
    ; EDX = Error Code Ref Data
    ; EBX = VM Handle Terminating
	pushad
	mov	esi,[ListHndTerm]
	or	esi,esi
	jz	short NE01

	VMMCall List_Allocate

	jnc	short NE00
	xor	eax,eax
NE00:
	or	eax,eax
NE01:
IFDEF DEBUG
	jnz	short NE05
	trace_out "SHELL_VM_Not_Executeable could not allocate management data structure"
NE05:
ENDIF
	jz	short No_EventP

	VMMCall List_Attach

	mov	[eax.TermVMHnd],ebx
	mov	[eax.TermErrCdRef],edx
	mov	edx,[esp.Pushad_EAX]
	mov	[eax.TermErrCd],edx
	mov	[esp.Pushad_EDX],eax		; Ref data is List Element
	mov	esi,[SH_CB_Offset]
	movzx	edx,[ebx.esi.SH_CB_Exit_Code]
	mov	[eax.TermExitCode],edx
	popad
	movzx	eax,ax				; Re-Zero High word of wParam
	mov	esi,offset32 SHELL_VM_TerminatedCallBk
	VxdCall SHELL_Event
	jnc	short No_Event
	debug_out "Got error trying to place Termination event SHELL_VM_TerminatedCallBk"
	mov	eax,edx
	mov	esi,[ListHndTerm]

	VMMCall List_Remove

	VMMCall List_Deallocate

	mov	esi,[SH_CB_Offset]
	mov	[ebx.esi.SH_CB_DoDestroy],2
	call	VMDA_Destroy_VM_Internal
	jmp	short SVMNEDone

No_EventP:
	popad
No_Event:
	mov	edx,ebx 			; Ref data is VM to destroy
	mov	esi,offset32 SHELL_Destroy
	VMMCall Schedule_Global_Event

SVMNEDone:
	clc
	ret

EndProc SHELL_VM_Not_Executeable

BeginProc SHELL_VM_TerminatedCallBk

	jnc	short TermOK

	debug_out "PostMessage failed SHELL_VM_Not_Executeable"

	mov	ebx,[edx.TermVMHnd]
	mov	esi,[SH_CB_Offset]
	mov	[ebx.esi.SH_CB_DoDestroy],2
	push	edx
	call	VMDA_Destroy_VM_Internal
	pop	edx
TermOK:
	mov	eax,edx
	mov	esi,[ListHndTerm]

	VMMCall List_Remove

	VMMCall List_Deallocate

	ret

EndProc SHELL_VM_TerminatedCallBk


;******************************************************************************
;
;   SHELL_Destroy
;
;   DESCRIPTION:
;	This is the internally dispatched destroy routine
;
;   ENTRY:
;	EDX = VM handle to destroy
;	NOTE THERE IS A RACE HERE. As a result EDX MAY no longer exist
;		by the time we get to this routine.
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc SHELL_Destroy

	mov	ebx,edx 		; VM to destroy
	mov	esi,[SH_CB_Offset]

	VMMCall Validate_VM_Handle

	jc	short SDNoDes		; Ignore destroy on invalid handles
	inc	[ebx.esi.SH_CB_DoDestroy]
	cmp	[ebx.esi.SH_CB_DoDestroy],1
	jbe	short SDNoDes

	mov	eax, Destroy_VM
	VMMcall System_Control

SDNoDes:
	ret

EndProc SHELL_Destroy

;******************************************************************************
;
;   SHELL_Control_Destroy
;
;   DESCRIPTION:
;	This is the actual destroy
;
;   ENTRY:
;	EBX = VM handle to destroy
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc SHELL_Control_Destroy

	mov	esi,[SH_CB_Offset]
	xor	eax,eax
	xchg	eax,[ebx.esi.SH_CB_ClipSemHand]
	or	eax,eax
	jz	short NoDestSem2

	VMMCall Destroy_Semaphore

NoDestSem2:
	testmem [ebx.esi.SH_CB_VMDesc.VD_Flags],VD_F_HasHotKey
	jz	short SDNoHotKey
	xor	eax,eax
	xchg	eax,[ebx.esi.SH_CB_HotKeyHandle]
	or	eax,eax
	jz	short SDNoHotKey

	VxDCall VKD_Remove_Hot_Key

SDNoHotKey:
	clc
	ret

EndProc SHELL_Control_Destroy

;******************************************************************************
;
;   SHELL_VM_Crit_Init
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

BeginProc SHELL_VM_Crit_Init

	Assert_VM_Handle ebx

	mov	esi,[SH_CB_Offset]
	lea	esi,[ebx.esi.SH_CB_VMDesc]
    ;
    ; Disable indicated standard hot keys
    ;
	mov	edi,offset32 HotKeyHandleTable
	mov	ecx,dword ptr [edi]
	lea	edi,[edi+4]
	jecxz	SSVMISkip2
SSVMDisableKeys:
	mov	edx,[edi.KDDisBit]
	mov	eax,[edi.KDKeyHandle]
	or	eax,eax
	jz	short SVMIOn
	cmp	edx,VD_F_Pasting	; Paste cancel keys
	jz	short SVMIOff		; Are always disabled
	test	[esi.VD_Flags],edx
	jz	short SVMIOn
SVMIOff:

	VxDCall VKD_Local_Disable_Hot_Key

SVMIOn:
	add	edi,SIZE Key_Def_Struc
	loop	SSVMDisableKeys
SSVMISkip2:
	clc
	ret

EndProc SHELL_VM_Crit_Init

;******************************************************************************
;
;   SHELL_VM_Init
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

BeginProc SHELL_VM_Init

	Assert_Cur_VM_Handle ebx

	mov	esi,[SH_CB_Offset]
	lea	esi,[ebx.esi.SH_CB_VMDesc]
	xor	eax,eax 		; Assume not windowed
	testmem [esi.VD_Flags],VD_F_Window
	jz	short NotWndVM
	testmem [All_VM_Excl_Flg],VMStat_Exclusive
	jnz	short NotWndVM		; Not Windowed if all exclusive
	inc	eax			; Set as Windowed
NotWndVM:

	VxDCall VDD_Set_VMType

	mov	eax,[esi.VD_Flags2]
	and	eax,VD_F2_VDDPrivMask
	shr	eax,VD_F2_VDDPrivMinBit

	VxDCall VDD_PIF_State
    ;
    ; If we had a problem with the hot key, put up message now
    ;
	mov	ecx,[SH_CB_Offset]
	btr	[ebx.ecx.SH_CB_Flags],SH_CB_F_HotKeyProbBit
	jnc	short NoHKProb
	push	esi
	mov	ecx,offset32 WSH_Hot_Key_Prob
	mov	eax,MB_OK + MB_ICONEXCLAMATION
	xor	edi,edi 		; Std caption
	xor	esi,esi 		; No call back
	xor	edx,edx

	VxdCall Shell_Message

	pop	esi
NoHKProb:

	VxDcall VMPoll_Get_Version
	test	eax, eax		; Q: Is VMPOLL installed?
	jz	SHORT NoPoll		;    N: Done!
    ;
    ; Disable polling if specified
    ;
	xor	al,al
	testmem [esi.VD_Flags],VD_F_PollingDetect
	jz	short PollOff
	inc	al
PollOff:

	VxDCall VMPoll_Enable_Disable

NoPoll:
    ;
    ; Set paste mode
    ;
	xor	al,al
	testmem [esi.VD_Flags],VD_F_INT16Paste
	jnz	short Ok16Paste
	inc	al
Ok16Paste:

	VxDCall VKD_Define_Paste_Mode

	testmem [esi.VD_Flags],VD_F_Background	; Will this VM run before we
						;    SETFOCUS to it?
	jz	short NoAdjustNow		; NO
    ;
    ; This VM is going to start running before we SETFOCUS to it.
    ;	If SYS VM is the FOCUS VM we need to do the SYS VM priority adjust
    ;	NOW, not wait for the SetFocus.
    ;
	push	ebx
	push	esi

	VMMCall Get_Execution_Focus
	VMMCall Test_SYS_VM_Handle

	jne	short SkipAdjust		; Hmm, rather odd?

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	call	Set_Focus_SYS_VM_Adjust

	VMMCall End_Critical_Section

SkipAdjust:
	pop	esi
	pop	ebx
NoAdjustNow:

	VxDCall _DOSMGR_Exec_VM,<ebx,[esi.VD_VMSize],<offset32 SHELL_VM_Exec_IRET>,0>

IFDEF MSGTEST
	call	TestMessages
ENDIF
	clc
SVMIDone:
	ret

EndProc SHELL_VM_Init


;******************************************************************************
;
;   SHELL_VM_Exec_IRET
;
;   DESCRIPTION:
;	This procedure will be called whenever a VM terminates (DOS IRETS from
;	the exec call).  This is the call back on the DOSMGR_Exec_VM. It looks
;	For TSR activity and sets the exit code.
;
;   ENTRY:
;	EBX is VM that finished up
;	EBP -> his client frame
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc SHELL_VM_Exec_IRET

	mov	esi,[SH_CB_Offset]
	testmem [ebp.Client_Flags], CF_Mask	; Q: Error in EXEC?
	jnz	SH_VMEI_Error			;    Y: Figure out what to do

	VMMcall Test_Sys_VM_Handle

	je	SHORT SHVMEI_SYS_VM

	Push_Client_State

	VMMCall Begin_Nest_Exec

	mov	edx,[ebx.CB_Client_Pointer]
	mov	[edx.Client_AX],4D00h
	mov	eax, 21h

	VMMCall Exec_Int

	movzx	eax,[edx.Client_AX]
	mov	[ebx.esi.SH_CB_Exit_Code],al

	VMMCall End_Nest_Exec

	Pop_Client_State

	call	TSR_Wait_Loop
SHVMEI_NoErr:
	ClrFlag [ebx.esi.SH_CB_Flags], SH_CB_F_ExecErr
SHVMEI_Done:
	ret

SHVMEI_SYS_VM:

	Push_Client_State

	VMMCall Begin_Nest_Exec

	mov	edx,[ebx.CB_Client_Pointer]
	mov	[edx.Client_AX],4D00h
	mov	eax, 21h

	VMMCall Exec_Int

	movzx	eax,[edx.Client_AX]
	or	ah,ah
	jz	short SVTNorm
	mov	al,-1
SVTNorm:
	mov	[ebx.esi.SH_CB_Exit_Code],al

	VMMCall Set_System_Exit_Code

	VMMCall End_Nest_Exec

	Pop_Client_State

	jmp	SHORT SHVMEI_NoErr

SH_VMEI_Error:
	mov	[ebx.esi.SH_CB_Exit_Code],VMDA_EXIT_ExecFail

	VMMcall Test_Sys_VM_Handle

	jne	SH_VMEI_Not_Sys_VM
	cmp	[ebp.Client_AX], 8		; Q: Not enough memory?
	je	SH_Fatal_Exec_Mem_Error 	;    Y: Die with not enough mem

	PUBLIC	SH_VMEI_ErrorProc
SH_VMEI_ErrorProc:

	VMMCall Begin_Nest_Exec

	VMMCall Get_Cur_VM_Handle
	mov	ebp,[ebx.CB_Client_Pointer]

	mov	[ebp.Client_AX],5900h
	mov	eax, 21h

	VMMCall Exec_Int

	movzx	eax, [ebp.Client_AX]

	VMMCall End_Nest_Exec
	mov	esi, OFFSET32 Win86_Load_Error_MsgFnF
	cmp	eax,2				; File Not found
	je	short SH_VMEI_ErrorDo
	mov	esi, OFFSET32 Win86_Load_Error_MsgPnF
	cmp	eax,3				; Path Not found
	je	short SH_VMEI_ErrorDo
	mov	esi, OFFSET32 Win86_Load_Error_MsgOF
	cmp	eax,4				; Too many open files
	je	short SH_VMEI_ErrorDo
	mov	esi, OFFSET32 Win86_Load_Error_MsgAcc
	cmp	eax,5				; Access denied
	je	short SH_VMEI_ErrorDo
	mov	esi, OFFSET32 Win86_Load_Error_MsgInv
	cmp	eax,11				; Invalid Format
	je	short SH_VMEI_ErrorDo
	mov	esi, OFFSET32 Win86_Load_Error_MsgShr
	cmp	eax,32				; Sharing violation
	je	short SH_VMEI_ErrorDo
	mov	esi, OFFSET32 Win86_Load_Error_MsgGen
SH_VMEI_ErrorDo:
	FATAL_ERROR <esi>

SH_VMEI_Not_Sys_VM:
	movzx	eax,[ebp.Client_AX]		; Error number
	mov	[ebx.esi.SH_CB_Err_Code],al
	SetFlag [ebx.esi.SH_CB_Flags],SH_CB_F_ExecErr
	jmp	SHVMEI_Done

EndProc SHELL_VM_Exec_IRET

IFDEF MSGTEST
%out *************************************************************************
%out *************************************************************************
%out ***********						**************
%out ***********	MESSAGE BOX TESTING ENABLED		**************
%out ***********						**************
%out *************************************************************************
%out *************************************************************************

TestCap 		DB	"This is the test caption message",0
TestNulCap		DB	0

TestOK			DB	"This is the test message for OK message box",0

TestOKCANCEL1		DB	"This is the test message for OK CANCEL message box."
			DB	" This message is also very long so that the multiline"
			DB	" code can be tested to see if reasonable line breaks"
			DB	" can be generated. We will go on and on for a little while"
			DB	" longer so that this message is quite long with lots of"
			DB	" random text. Default button is OK.", 0Dh, 0Ah, 0Ah
			DB	"This should be on a new line.", 0
TestOKCANCEL2		DB	"This is the test message for OK CANCEL message box. Default Cancel.",0

TestABORTRETRYIGNORE1	DB	"This is the test message for Abort Retry Ignore. Default Abort",0
TestABORTRETRYIGNORE2	DB	"This is the test message for Abort Retry Ignore. Default Retry",0
TestABORTRETRYIGNORE3	DB	"This is the test message for Abort Retry Ignore. Default Ignore",0

TestYESNOCANCEL1	DB	"This is the test message for Yes No Cancel. Default Yes",0
TestYESNOCANCEL2	DB	"This is the test message for Yes No Cancel. Default No",0
TestYESNOCANCEL3	DB	"This is the test message for Yes No Cancel. Default Cancel",0

TestYESNO1		DB	"This is the test message for Yes No. Default Yes",0
TestYESNO2		DB	"This is the test message for Yes No. Default No",0

TestRETRYCANCEL1	DB	"This is the test message for Retry Cancel. Default Retry",0
TestRETRYCANCEL2	DB	"This is the test message for Retry Cancel. Default Cancel",0

TestDevName		DB	"TEST DEV"

;******************************************************************************
;
;   TestMessages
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

BeginProc   TestMessages

	VMMcall Test_SYS_VM_Handle
	jz	SkipHooHah1

	mov	edi,offset32 TestCap
	mov	ecx,offset32 TestOK
	mov	eax,MB_OK
	xor	esi,esi
	VxdCall Shell_Message

	xor	edi,edi
	mov	ecx,offset32 TestOKCANCEL1
	mov	eax,MB_OKCANCEL
	xor	esi,esi
	VxdCall Shell_Message

	mov	edi,offset32 TestCap
	mov	ecx,offset32 TestOKCANCEL2
	mov	eax,MB_OKCANCEL + MB_DEFBUTTON2
	xor	esi,esi
	VxdCall Shell_Message

	xor	edi,edi
	mov	ecx,offset32 TestABORTRETRYIGNORE1
	mov	eax,MB_ABORTRETRYIGNORE
	xor	esi,esi
	VxdCall Shell_Message

	mov	edi,offset32 TestCap
	mov	ecx,offset32 TestABORTRETRYIGNORE2
	mov	eax,MB_ABORTRETRYIGNORE + MB_DEFBUTTON2
	xor	esi,esi
	VxdCall Shell_Message

	mov	edi,offset32 TestNulCap
	mov	ecx,offset32 TestABORTRETRYIGNORE3
	mov	eax,MB_ABORTRETRYIGNORE + MB_DEFBUTTON3
	xor	esi,esi
	VxdCall Shell_Message

	xor	edi,edi
	mov	ecx,offset32 TestYESNOCANCEL1
	mov	eax,MB_YESNOCANCEL
	xor	esi,esi
	VxdCall Shell_Message

	mov	edi,offset32 TestCap
	mov	ecx,offset32 TestYESNOCANCEL2
	mov	eax,MB_YESNOCANCEL + MB_DEFBUTTON2
	xor	esi,esi
	VxdCall Shell_Message

	mov	edi,offset32 TestNulCap
	mov	ecx,offset32 TestYESNOCANCEL3
	mov	eax,MB_YESNOCANCEL + MB_DEFBUTTON3
	xor	esi,esi
	VxdCall Shell_Message

	xor	edi,edi
	mov	ecx,offset32 TestYESNO1
	mov	eax,MB_YESNO
	xor	esi,esi
	VxdCall Shell_Message

	xor	edi,edi
	mov	ecx,offset32 TestYESNO2
	mov	eax,MB_YESNO + MB_DEFBUTTON2
	xor	esi,esi
	VxdCall Shell_Message

	xor	edi,edi
	mov	ecx,offset32 TestRETRYCANCEL1
	mov	eax,MB_RETRYCANCEL
	xor	esi,esi
	VxdCall Shell_Message

	xor	edi,edi
	mov	ecx,offset32 TestRETRYCANCEL2
	mov	eax,MB_RETRYCANCEL + MB_DEFBUTTON2
	xor	esi,esi
	VxdCall Shell_Message

SkipHooHah1:

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	mov	edi,offset32 TestCap
	mov	ecx,offset32 TestOK
	mov	eax,MB_OK + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	xor	edi,edi
	mov	ecx,offset32 TestOKCANCEL1
	mov	eax,MB_OKCANCEL + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	mov	edi,offset32 TestCap
	mov	ecx,offset32 TestOKCANCEL2
	mov	eax,MB_OKCANCEL + MB_DEFBUTTON2 + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	xor	edi,edi
	mov	ecx,offset32 TestABORTRETRYIGNORE1
	mov	eax,MB_ABORTRETRYIGNORE + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	mov	edi,offset32 TestCap
	mov	ecx,offset32 TestABORTRETRYIGNORE2
	mov	eax,MB_ABORTRETRYIGNORE + MB_DEFBUTTON2 + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	mov	edi,offset32 TestNulCap
	mov	ecx,offset32 TestABORTRETRYIGNORE3
	mov	eax,MB_ABORTRETRYIGNORE + MB_DEFBUTTON3 + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	xor	edi,edi
	mov	ecx,offset32 TestYESNOCANCEL1
	mov	eax,MB_YESNOCANCEL + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	mov	edi,offset32 TestCap
	mov	ecx,offset32 TestYESNOCANCEL2
	mov	eax,MB_YESNOCANCEL + MB_DEFBUTTON2 + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	mov	edi,offset32 TestNulCap
	mov	ecx,offset32 TestYESNOCANCEL3
	mov	eax,MB_YESNOCANCEL + MB_DEFBUTTON3 + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	xor	edi,edi
	mov	ecx,offset32 TestYESNO1
	mov	eax,MB_YESNO + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	xor	edi,edi
	mov	ecx,offset32 TestYESNO2
	mov	eax,MB_YESNO + MB_DEFBUTTON2 + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	xor	edi,edi
	mov	ecx,offset32 TestRETRYCANCEL1
	mov	eax,MB_RETRYCANCEL + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	xor	edi,edi
	mov	ecx,offset32 TestRETRYCANCEL2
	mov	eax,MB_RETRYCANCEL + MB_DEFBUTTON2 + MB_SYSTEMMODAL
	xor	esi,esi
	VxdCall Shell_SYSMODAL_Message

	push	ebx

	VMMcall Get_Next_VM_Handle

	cmp	ebx,dword ptr [esp]
	je	short SkipContend1
	pop	eax
	push	eax
	xchg	eax,ebx
	mov	esi,offset32 TestDevName

	VxdCall SHELL_Resolve_Contention

SkipContend1:
	pop	ebx

	VMMCall End_Critical_Section

	push	ebx

	VMMcall Get_Next_VM_Handle

	cmp	ebx,dword ptr [esp]
	je	short SkipContend2
	pop	eax
	push	eax
	xchg	eax,ebx
	mov	esi,offset32 TestDevName

	VxdCall SHELL_Resolve_Contention

SkipContend2:
	pop	ebx
	ret

EndProc TestMessages
ENDIF

IFDEF DEBUG

BeginProc SHELL_Dump_Debug_Info

	pushad
SHELL_Dump_Debug_Info_rep:
	trace_out "Select desired SHELL function:"
	trace_out "   [0]   - General dev info"
	trace_out "   [1]   - Per VM info"
	trace_out "   [2]   - Queue_Out setting"
	trace_out "   [ESC] - Exit SHELL debug querry"
	trace_out " ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short NoSHDebInf
	cmp	al,'0'
	jne	short Try1
	call	SHELL_Gen_Debug_Info
	jmp	SHELL_Dump_Debug_Info_rep

Try1:
	cmp	al,'1'
	jne	short Try2
	call	SHELL_VM_Debug_Info
	jmp	SHELL_Dump_Debug_Info_rep

Try2:
	cmp	al,'2'
	jne	SHELL_Dump_Debug_Info_rep
	call	SHELL_Queue_Debug_Info
	jmp	SHELL_Dump_Debug_Info_rep

NoSHDebInf:
	popad
	clc
	ret

EndProc SHELL_Dump_Debug_Info


BeginProc SHELL_Gen_Debug_Info

	trace_out "User Busy FLAGS - ",NO_EOL
	mov	dl,[User_Busy_Flgs]
	test	dl,UBF_UserBusy
	jz	short NotUBusy
	trace_out "USRBUSY ",NO_EOL
NotUBusy:
	test	dl,UBF_Flush
	jz	short NotFlshBsy
	trace_out "FLUSHInProg ",NO_EOL
NotFlshBsy:
	test	dl,UBF_I24Wait
	jz	short NotI24Wt
	trace_out "I24Wait ",NO_EOL
NotI24Wt:
	trace_out " "
	mov	edx,[User_Busy_Event_Queue]
	or	edx,edx
	jz	short NoQueue
	trace_out "User busy event queue"
NextQueue:
	trace_out "  Event Struc at #EDX"
	mov	eax,[edx.EventIDMsgNum]
	trace_out "      Event number #EAX"
	mov	eax,[edx.EventIDCallBack]
	mov	ebx,[edx.EventIDRefData]
	mov	ecx,[edx.EventIDVMHand]
	mov	esi,[edx.EventIDWindHand]
	mov	edi,[edx.EventIDwParam]
	trace_out "      Call Back ref data #EBX call to ?EAX"
	trace_out "      VM #ECX, window handle #ESI"
	mov	edx,[edx.EventIDLink]
	trace_out "      Queue link #EDX"
	or	edx,edx
	jnz	short NextQueue
	jmp	short QueueDn

NoQueue:
	trace_out "User busy event queue is empty"
QueueDn:
	mov	edx,[SYS_VM_TrueBPri]
	mov	ecx,[SYS_VM_TrueFPri]
	mov	al,[SYS_VM_BPriAdjusted]
	mov	ah,[SYS_VM_FPriAdjusted]
	trace_out "SYS_VM_BPriAdjusted = #AL      ,",NO_EOL
	xchg	al,ah
	trace_out " SYS_VM_FPriAdjusted = #AL"
	trace_out "SYS_VM_TrueBpri     = #EDX, SYS_VM_TrueFpri     = #ECX"
	mov	eax,[VDD_Grab_Addr]
	trace_out "VDD_Grab_Addr = ?EAX"
	mov	eax,[LastWndTaskCnt]
	trace_out "LastWndTaskCnt = #EAX"
	trace_out "SWITCHER FLAGS - ",NO_EOL
	mov	dl,[SwitcherFlags]
	test	dl,SH_SS_F_SwitcherInProg
	jz	short NotGoing
	trace_out "INPROG ",NO_EOL
NotGoing:
	test	dl,SH_SS_F_Busy
	jz	short NotBusy
	trace_out "BUSY ",NO_EOL
NotBusy:
	test	dl,SH_SS_F_PriEvent
	jz	short NotPri
	trace_out "PRIEVNT ",NO_EOL
NotPri:
	test	dl,SH_SS_F_FirstSwitcher
	jz	short NotFrst
	trace_out "FRSTSWTCH ",NO_EOL
NotFrst:
	test	dl,SH_SS_F_SWCancelPend
	jz	short NotCan
	trace_out "CANCLPEND ",NO_EOL
NotCan:
	test	dl,SH_SS_F_FocusWrng
	jz	short NotBF
	trace_out "FOCWRNG ",NO_EOL
NotBF:
	trace_out " "
	mov	edx,[GlobalBoostFlags]
	trace_out "GLOBAL BOOST FLAGS - ",NO_EOL
	test	edx,SE_WP_SetFocusBoost
	jz	short NotSFB
	trace_out "SETFOCUS ",NO_EOL
NotSFB:
	test	edx,SE_WP_SwitcherBoost
	jz	short NotSB
	trace_out "SWITCHER ",NO_EOL
NotSB:
	test	edx,SE_WP_FilSysChgBoost
	jz	short NotFSCB
	trace_out "FSC ",NO_EOL
NotFSCB:
	test	edx,SE_WP_ClipAPIBoost
	jz	short NotCB
	trace_out "CLIPBRD ",NO_EOL
NotCB:
	test	edx,SE_WP_PrtScBoost
	jz	short NotPB
	trace_out "PRTSC ",NO_EOL
NotPB:
	test	edx,SE_WP_DispUpdBoost
	jz	short NotDB
	trace_out "DISPUPD ",NO_EOL
NotDB:
	trace_out " "
	test	[SwitcherFlags], SH_SS_F_SwitcherInProg
	jz	NoSwitcher
	mov	eax,[SwitcherScreenVMHand]
	mov	cl,[InMessageMode]
	trace_out "  Switcher VM = #EAX, InMessageMode = #CL"
	mov	eax,[SwitcherList]
	mov	cl,[SwitcherType]
	trace_out "  SwitcherList = #EAX, SwitcherType = #CL"
	mov	cx,[SwitcherCycleRet]
	mov	dl,[SwitcherDirection]
	trace_out "  SwitcherCycleRet = #CX, SwitcherDirection = #DL"
	mov	eax,[SwitcherLastWhnd]
	mov	edx,[SwitcherLastVM]
	trace_out "  SwictherLastWhnd = #AX, SwitcherLastVM = #EDX"
	mov	eax,[SwitcherNextWhnd]
	mov	edx,[SwitcherNextVM]
	trace_out "  SwictherNextWhnd = #AX, SwitcherNextVM = #EDX"
NoSwitcher:
	clc
	ret

EndProc SHELL_Gen_Debug_Info

BeginProc SHELL_VM_Debug_Info

	mov	edi,[SH_CB_Offset]
	VMMcall Get_Cur_VM_Handle
Dump_Next_VM:
	call	SHELL_Dump_VM
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT SHELL_DVM_Exit
	Trace_Out "[ESC] to exit, any other key for next VM: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jnz	Dump_Next_VM
SHELL_DVM_Exit:
	clc
	ret

EndProc SHELL_VM_Debug_Info

BeginProc SHELL_Dump_VM

	movzx	ecx,[ebx.edi.SH_CB_VMDesc.VD_WindHand]
	trace_out "VM #EBX, Window handle #CX"
	mov	eax,[ebx.edi.SH_CB_HotKeyHandle]
	mov	dl,[ebx.edi.SH_CB_DoDestroy]
	trace_out "  VM Hot key handle #EAX, DoDestoy #DL, ",NO_EOL
	mov	al,[ebx.edi.SH_CB_Err_Code]
	trace_out "Error code #AL"
	trace_out "  FLAGS - ",NO_EOL
	test	[ebx.edi.SH_CB_Flags],SH_CB_F_HotKeyProb
	jz	short ChkEE
	trace_out "HOTKYPROB ",NO_EOL
ChkEE:
	test	[ebx.edi.SH_CB_Flags],SH_CB_F_ExecErr
	jz	short ChkVD
	trace_out "EXECERR ",NO_EOL
ChkVD:
	test	[ebx.edi.SH_CB_Flags],SH_CB_F_VMDADest
	jz	short ChkTSR
	trace_out "VMDADEST ",NO_EOL
ChkTSR:
	test	[ebx.edi.SH_CB_Flags],SH_CB_F_One_TSR
	jz	short ChkTSR1
	trace_out "ONETSR ",NO_EOL
ChkTSR1:
	test	[ebx.edi.SH_CB_Flags],SH_CB_F_And_One_Terminate
	jz	short ChkTSR2
	trace_out "TSR1TERM ",NO_EOL
ChkTSR2:
	test	[ebx.edi.SH_CB_Flags],SH_CB_F_Ever_TSR
	jz	short FlgsDn
	trace_out "TSR ",NO_EOL
FlgsDn:
	trace_out " "
	ret

EndProc SHELL_Dump_VM

BeginProc SHELL_Queue_Debug_Info

	mov	al,[SH_D_QFlag]
	test	al,SH_DQ_AltTab
	jz	short AT_Off
	trace_out "ALT-TAB HOT KEY   queue_outs are ON"
	jmp	short AT_On

AT_Off:
	trace_out "ALT-TAB HOT KEY   queue_outs are OFF"
AT_On:
	test	al,SH_DQ_SwAst
	jz	short SA_Off
	trace_out "ALT-TAB SWTCH AST queue_outs are ON"
	jmp	short SA_On

SA_Off:
	trace_out "ALT-TAB SWTCH AST queue_outs are OFF"
SA_On:
	test	al,SH_DQ_UserB
	jz	short UB_Off
	trace_out "USER BUSY         queue_outs are ON"
	jmp	short UB_On

UB_Off:
	trace_out "USER BUSY         queue_outs are OFF"
UB_On:
	test	al,SH_DQ_Evnt
	jz	short EV_Off
	trace_out "SHELL EVENT       queue_outs are ON"
	jmp	short EV_On

EV_Off:
	trace_out "SHELL EVENT       queue_outs are OFF"
EV_On:
	trace_out " "
	trace_out "   [0]   - Turn ALT-TAB HOT KEY   queue_outs OFF"
	trace_out "   [1]   - Turn ALT-TAB HOT KEY   queue_outs ON"
	trace_out "   [2]   - Turn ALT-TAB SWTCH AST queue_outs OFF"
	trace_out "   [3]   - Turn ALT-TAB SWTCH AST queue_outs ON"
	trace_out "   [4]   - Turn USER BUSY         queue_outs OFF"
	trace_out "   [5]   - Turn USER BUSY         queue_outs ON"
	trace_out "   [6]   - Turn SHELL EVENT       queue_outs OFF"
	trace_out "   [7]   - Turn SHELL EVENT       queue_outs ON"
	trace_out "   [ESC] - Done"
	trace_out " ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	QDDone
	cmp	al,'0'
	jne	short Try1a
	ClrFlag [SH_D_QFlag],SH_DQ_AltTab
	jmp	SHELL_Queue_Debug_Info

Try1a:
	cmp	al,'1'
	jne	short Try2a
	SetFlag [SH_D_QFlag],SH_DQ_AltTab
	jmp	SHELL_Queue_Debug_Info

Try2a:
	cmp	al,'2'
	jne	short Try3a
	ClrFlag [SH_D_QFlag],SH_DQ_SwAst
	jmp	SHELL_Queue_Debug_Info

Try3a:
	cmp	al,'3'
	jne	short Try4a
	SetFlag [SH_D_QFlag],SH_DQ_SwAst
	jmp	SHELL_Queue_Debug_Info

Try4a:
	cmp	al,'4'
	jne	short Try5a
	ClrFlag [SH_D_QFlag],SH_DQ_UserB
	jmp	SHELL_Queue_Debug_Info

Try5a:
	cmp	al,'5'
	jne	short Try6a
	SetFlag [SH_D_QFlag],SH_DQ_UserB
	jmp	SHELL_Queue_Debug_Info

Try6a:
	cmp	al,'6'
	jne	short Try7a
	ClrFlag [SH_D_QFlag],SH_DQ_Evnt
	jmp	SHELL_Queue_Debug_Info

Try7a:
	cmp	al,'7'
	jne	EV_On
	SetFlag [SH_D_QFlag],SH_DQ_Evnt
	jmp	SHELL_Queue_Debug_Info

QDDone:
	ret

EndProc SHELL_Queue_Debug_Info



ENDIF

VxD_CODE_ENDS


	END
