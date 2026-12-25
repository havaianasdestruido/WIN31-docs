PAGE	56,132
;******************************************************************************
TITLE	SHELLMSG -- Massage services for SHELL
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	Message onto display of VM services
;
;   Version:	2.00
;
;   Date:	2-17-88
;
;   Author:	ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   26-Jan-1989 ARR	Original
;
;==============================================================================
;******************************************************************************
;
;******************************************************************************
	.386p


;******************************************************************************
;				P U B L I C S
;******************************************************************************

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE opttest.Inc
	INCLUDE shell.Inc
	INCLUDE vdd.Inc
	INCLUDE vkd.Inc
	INCLUDE vsd.Inc

;******************************************************************************
;			     E X T E R N A L S
;******************************************************************************

;******************************************************************************
;		    I N I T I A L I Z A T I O N   D A T A
;******************************************************************************

;******************************************************************************
;			     L O C A L	 D A T A
;******************************************************************************

;******************************************************************************
;				 M A C R O S
;******************************************************************************

;******************************************************************************
;				E Q U A T E S
;******************************************************************************

StartCol    EQU     05			    ; Equate used to center msg text
MaxLineLen  EQU     70			    ; Max chars per line


;******************************************************************************
;	  E X T E R N A L   I N T E R F A C E	P R O C E D U R E S
;******************************************************************************

VxD_IDATA_SEG

Extrn  ShellMsgScanTransTable:byte
Extrn  FirstScanCode:byte
Extrn  LastScanCode:byte
Extrn  DefTranScan:byte
Extrn  TranScanVar:byte
Extrn  MsgBackColorIni:byte
Extrn  MsgFgndColorIni:byte

ShellMsgScanTransBuf	db	?

IFDEF DEBUG
KeysTransed		dd	0
KeysNeedingTrans	dd	0
ENDIF

VxD_IDATA_ENDS

VxD_DATA_SEG

Extrn	Conten_Title:byte
Extrn	Conten_StrB:byte
Extrn	Conten_StrB2:byte
Extrn	Conten_StrB3:byte
Extrn	Conten_StrB4:byte
Extrn	Conten_StrB5:byte
Extrn	DblCRLFMsg:byte
Extrn	CRLFMsg:byte
Extrn	PromptMsgTable:dword
Extrn	PromptTable:dword
Extrn	DefaultTable:dword
Extrn	RespTransTable:dword
Extrn	Default_Key:byte
Extrn	MessageInterlock:byte
Extrn	ShellExtScanTransTable:byte
Extrn	HangSYSPrompt:byte

NUM_BOX_TYPES	EQU	5

ALIGN 4

	public	MessgBackColor,MessgFgndColor

MessgBackColor	dd	1		    ; Blue
MessgFgndColor	dd	0FFFFFFFFh	    ; White

LineBuffer	db	85 dup (0)

	BLANKCNT	EQU 12

Blanks		db	BLANKCNT DUP (" ")
		db	0

ContentionBuffer	db	512 DUP(0)

IFDEF DEBUG
MsgInited	db	0
ENDIF

VxD_DATA_ENDS

VxD_CODE_SEG

;******************************************************************************
;
;   Flush_Chars
;
;   DESCRIPTION:
;	Clean out the keyboard queue
;
;   ENTRY:
;	EBX = VM Handle of current VM
;	EDX -> his client frame (client state has been saved)
;
;   EXIT:
;
;   USES:
;	None
;
;==============================================================================

BeginProc Flush_Chars

	pushfd

	VxdCall VKD_Flush_Msg_Key_Queue

	popfd
	ret

EndProc Flush_Chars

;******************************************************************************
;
;   Read_Char
;
;   DESCRIPTION:
;	Read a char from the keyboard
;
;   ENTRY:
;	EBX = VM Handle of current VM
;	EDX -> his client frame (client state has been saved)
;	EAX != 0 if ANY char is valid response
;	    ELSE
;		Keys with CTRL or ALT or Extended are ignored
;   EXIT:
;	AL = Scan Code read
;
;   USES:
;	Flags, EAX
;
;==============================================================================

BeginProc ReadChar

	push	eax
ReadChrAgain:

	VxdCall VKD_Get_Msg_Key

	jnz	short ReadChrCheck

	VMMCall Resume_Exec

	VMMCall Release_Time_Slice

	jmp	short ReadChrAgain

ReadChrCheck:
	cmp	dword ptr [esp],0
	jnz	short ReadChrDone
	test	ah,MK_Extended
	jz	short NotExt
	test	ah,MK_Ctrl + MK_Alt
	jnz	short DoHoot
	push	esi
	push	ecx
	mov	esi,offset32 ShellExtScanTransTable
	mov	ecx,dword ptr [esi]
	lea	esi,[esi+4]
ChkExtChr:
	cmp	al,byte ptr [esi]
	jz	short ValidExtChr
	lea	esi,[esi+2]
	loop	ChkExtChr
	pop	ecx
	pop	esi
	jmp	short DoHoot

ValidExtChr:
	mov	al,byte ptr [esi+1]
	pop	ecx
	pop	esi
	jmp	short ReadChrDone

NotExt:
	test	ah,MK_Ctrl + MK_Alt
	jz	short ReadChrDone
DoHoot:

	VxdCall VSD_Bell

	jmp	short ReadChrAgain

ReadChrDone:
	add	esp,4
	ret

EndProc ReadChar

IFDEF ILIKEMYCOMPUTERTORUNSLOWLY

;******************************************************************************
;
;   Delay
;
;   DESCRIPTION:
;	Delay for long enough for user to view message response
;
;   ENTRY:
;	IN A NESTED EXECUTION!!!!!
;
;   EXIT:
;	None
;
;   USES:
;	None
;
;==============================================================================

BeginProc Delay

	pushfd
	pushad

	VMMCall Get_System_Time

	mov	esi,eax
WaitLoop:

	VMMCall Resume_Exec

	VMMCall Get_System_Time

	sub	eax,esi
	cmp	eax,1000
	jb	short WaitLoop

	popad
	popfd
	ret

EndProc Delay

ENDIF

;**
;
; _SHELL_DisplayMessage(VMHandle,BoxFlags,MsgTxtPtr,MsgCapPtr)
;
; EXIT:
;	EAX is message response
;
BeginProc _SHELL_DisplayMessage, PUBLIC

	enter	28,0

SDMVmHand	equ	dword ptr [ebp+8]
SDMBoxFlgs	equ	dword ptr [ebp+12]
SDMMsgPtr	equ	dword ptr [ebp+16]
SDMCapPtr	equ	dword ptr [ebp+20]

SDMAnswer	equ	dword ptr [ebp-4]
;;;;	 equ	  byte ptr [ebp-5]
SDMFlgs 	equ	 byte ptr [ebp-6]
SDMRespChar	equ	 byte ptr [ebp-7]
SDMDefaultChar	equ	 byte ptr [ebp-8]
SDMBoxIndx	equ	dword ptr [ebp-12]
HightMsgScr	equ	dword ptr [ebp-16]
WidMsgScr	equ	dword ptr [ebp-20]
CurrLine	equ	dword ptr [ebp-24]
CurrCol 	equ	dword ptr [ebp-28]

SDM_F_AnyChar	equ	00000001b
SDM_F_ReEnter	equ	00000010b
SDM_F_GoFigure	equ	00000100b
SDM_F_GoFigureBit equ	2

	push	esi
	push	edi
	push	ebx

	mov	SDMAnswer,IDOK
	mov	SDMFlgs,SDM_F_GoFigure
	mov	ebx,SDMVmHand

	Assert_VM_Handle ebx

IFDEF DEBUG
	cmp	[MsgInited],0
	jne	short SDMD20
	trace_out "_SHELL_DisplayMessage called before Init_Complete, keys not translated"
SDMD20:
ENDIF
	mov	edi, SDMBoxFlgs
	and	edi, 0000000Fh			; Box type nibble
	cmp	edi, NUM_BOX_TYPES
	jbe	short SDMTypOK
	debug_out "Unknown Box Type #edi _SHELL_DisplayMessage"
	xor	edi,edi
SDMTypOK:
	mov	SDMBoxIndx,edi

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	VMMCall Get_Cur_VM_Handle

	cmp	[MessageInterlock],0
	jz	short Not_Reent

	trace_out "MessageInterlock shows busy _SHELL_DisplayMessage"

	SetFlag SDMFlgs,SDM_F_ReEnter
	jmp	short Msg_Reent

Not_Reent:
	inc	[MessageInterlock]
	mov	eax,Begin_Message_Mode
	VMMcall System_Control

Msg_Reent:
	mov	eax,[MessgBackColor]

	VxDCall VDD_Msg_ClrScrn

	mov	HightMsgScr,edx
	mov	WidMsgScr,eax
	mov	CurrLine, 0
	mov	CurrCol,StartCol
	jmp	short Skip_2nd_Pass_Init_Code

Restart_Print_Loop:
	mov	edx, HightMsgScr
	shr	edx, 1
	mov	eax, CurrLine
	inc	eax				; Account for prompt line
	shr	eax, 1
	sub	edx, eax
	jae	SHORT Set_Start_Line
	xor	edx, edx
Set_Start_Line:
	mov	CurrLine, edx
	mov	CurrCol,StartCol

	mov	eax,[MessgBackColor]

	VxDCall VDD_Msg_BakColor

	mov	eax,[MessgFgndColor]

	VxDCall VDD_Msg_ForColor

	Trace_Out "SHELL_DisplayMessage warning:  About to change focus to #EBX"

	mov	eax, Set_Device_Focus		; Set the focus of all critical
	xor	edx, edx			; devices to this VM

	VMMCall System_Control

	Push_Client_State

	VMMcall Begin_Nest_Exec

Skip_2nd_Pass_Init_Code:
	mov	esi,offset32 DblCRLFMsg
	call	Print_string
	mov	ecx,SDMCapPtr
	or	ecx, ecx
	jz	DEBFAR SDMNoCap
	cmp	byte ptr [ecx],0
	jz	DEBFAR SDMNoCap

	pushad
	mov	edi, ecx
	mov	ecx, 80
	xor	al, al
	repne scasb
IFDEF DEBUG
	je	SHORT SDMLengthOK
	Debug_Out "ERROR:  Shell message caption > 80 characters"
SDMLengthOK:
ENDIF
	sub	ecx, 80
	neg	ecx
	shr	ecx, 1
	sub	ecx, (MaxLineLen/2)-1
	sub	[CurrCol], ecx
	popad

	mov	eax,[MessgFgndColor]
	VxDCall VDD_Msg_BakColor

	mov	eax,[MessgBackColor]
	VxDCall VDD_Msg_ForColor

	mov	al, 20h
	call	Print_Char

	mov	esi,ecx
	call	Print_string

	call	Print_Char

	mov	eax,[MessgBackColor]
	VxDCall VDD_Msg_BakColor

	mov	eax,[MessgFgndColor]
	VxDCall VDD_Msg_ForColor

	mov	esi,offset32 DblCRLFMsg
	call	Print_string
SDMNoCap:
	xor	ecx,ecx
	mov	esi,SDMMsgPtr
	cld
SDMGetSize:
	lodsb
	or	al,al
	jz	short SDMGotSz
	inc	ecx
	jmp	short SDMGetSize

SDMGotSz:
	mov	esi,SDMMsgPtr
	cmp	ecx,MaxLineLen
	jbe	short SDMNoBreakup
	xor	edx,edx
SDMNextLine:
	mov	edi,offset32 LineBuffer
	mov	ecx,edi
	push	esi
	cld
SDMEatit:
	lodsb
	or	al,al
	jz	short SDMPrintLastP
	cmp	al,0Dh
	jz	short SDMFlushLine
	cmp	al,0Ah
	jz	short SDMFlushLine
	cmp	al,09
	jz	short SDMPutBreak
	cmp	al,20h
	jz	short SDMPutBreak
	stosb
SDMNextChr:
	inc	edx
	cmp	edx,MaxLineLen
	jb	short SDMEatit
	mov	edi,ecx
	pop	esi
	jmp	short SDMPutLine

SDMPutBreak:
	mov	ecx,edi
	stosb
	pop	eax
	push	esi
	dec	dword ptr [esp]
	jmp	short SDMNextChr

SDMFlushLine:
	movzx	eax, al
	add	esp, 4				; Discard char since we just
	jmp	SHORT SDMSetTail		; tacked it on end of string

SDMPutLine:
	mov	eax,00000A0Dh
SDMSetTail:
	stosd
	push	esi
	mov	esi,offset32 LineBuffer
	call	Print_string
	pop	esi
	xor	edx,edx
	cld
SDMSkipWhite:
	lodsb
	or	al,al
	jz	short SDMPrintLast
	cmp	al,09
	jz	short SDMSkipWhite
	cmp	al,20h
	jz	short SDMSkipWhite
	dec	esi
	jmp	short SDMNextLine

SDMPrintLastP:
	add	esp,4
SDMPrintLast:
	stosb
	or	edx,edx
	mov	esi,offset32 CRLFMsg
	jz	short SDMPDone
	mov	esi,offset32 LineBuffer
SDMNoBreakup:
	call	Print_string
	mov	esi,offset32 DblCRLFMsg
SDMPDone:
	call	Print_string
	btr	SDMFlgs, SDM_F_GoFigureBit
	jc	Restart_Print_Loop
	testmem SDMBoxFlgs,MB_HANGSYS
	jz	short SDMNotHang
	mov	esi,offset32 HangSYSPrompt
	call	Print_string
	cli
SDMHang:
	jmp	short SDMHang

SDMNotHang:
	mov	edi,SDMBoxIndx
	mov	esi,PromptMsgTable[edi*4]
	call	Print_string
	mov	esi,DefaultTable[edi*4]
	cld
	lodsb
	or	al,al
	jnz	short SDMNormBox
	or	SDMFlgs,SDM_F_AnyChar
	xor	ecx,ecx
	jmp	short EndBack

SDMNormBox:
	mov	ecx,SDMBoxFlgs
	and	ecx,00000F00h		; Default button selector
	shr	ecx,8
	cmp	cl,al
	jb	short SDMButtonOk
	debug_out "Def Button out of range _SHELL_DisplayMessage"
	xor	ecx,ecx
SDMButtonOk:
	jecxz	SDMSetDef
SDMSkipEntry:
	cld
	lodsb
SDMSkipLp:
	lodsb
	or	al,al
	jnz	short SDMSkipLp
	loop	SDMSkipEntry
SDMSetDef:
	cld
	lodsb
	mov	SDMDefaultChar,al
	call	Print_string
	xor	ecx,ecx
BackUp:
	lodsb
	or	al,al
	jz	short EndBack
	inc	ecx
	jmp	short BackUp

EndBack:
	sub	CurrCol,ecx
	mov	eax,CurrLine
	mov	edx,CurrCol

	VxdCall VDD_Msg_SetCursPos

	mov	esi,PromptTable[edi*4]
	mov	edx, [ebx.CB_Client_Pointer]	; EDX -> Client frame
	call	Flush_Chars
SDMReadChar:
	push	esi
	movzx	eax,SDMFlgs
	and	eax,SDM_F_AnyChar
	call	ReadChar
	mov	cl,al
SDMNextResp:
	testmem SDMFlgs,SDM_F_AnyChar
	jnz	short SDMSetRespP
	cld
	lodsb
	or	al,al
	jnz	short SDMTestResp
	pop	esi
	cmp	cl,[Default_Key]	; Default response?
	jnz	short SDMBadChar
	mov	cl,SDMDefaultChar
	jmp	short SDMSetResp

SDMBadChar:

	VxdCall VSD_Bell		; Hoot at user.

	jmp	short SDMReadChar	; Try again

SDMTestResp:
	cmp	al,cl
	jnz	short SDMNextResp
SDMSetRespP:
	add	esp,4
SDMSetResp:
	mov	SDMRespChar,cl
SDMDoTrans:
	mov	esi,RespTransTable[edi*4]
SDMTranResp:
	lodsw
IFDEF DEBUG
	or	al,al
	jnz	short SDMOKD20
	debug_out "Response translation failed _SHELL_DisplayMessage"
SDMOKD20:
ENDIF
	testmem SDMFlgs,SDM_F_AnyChar
	jnz	short SDMGotTran
	cmp	al,cl
	jz	short SDMGotTran
	lodsd
	jmp	short SDMTranResp

SDMGotTran:
	mov	al,ah
	movzx	eax,al
	mov	SDMAnswer,eax
	cmp	dword ptr [esi],0
	jz	short NoResp
	push	esi
	mov	esi,offset32 Blanks
	call	Print_string
	sub	CurrCol,BLANKCNT
	pop	esi
	mov	esi,dword ptr [esi]
	call	Print_String
NoResp:
	mov	esi,offset32 DblCRLFMsg
	call	Print_string
	mov	eax,CurrLine
	mov	edx,CurrCol

	VxdCall VDD_Msg_SetCursPos

     ;;;   call    Delay    ; NOT!
SDMDone:

	VMMcall End_Nest_Exec

	Pop_Client_State

	testmem SDMFlgs,SDM_F_ReEnter
	jnz	short SDMReClear

	mov	eax,End_Message_Mode
	VMMcall System_Control

	mov	[MessageInterlock],0
SDMDone2:

	VMMcall End_Critical_Section

SDMDone3:
	mov	eax,SDMAnswer
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

SDMReClear:
	mov	eax,[MessgBackColor]

	VxDCall VDD_Msg_ClrScrn

	jmp	short SDMDone2

EndProc _SHELL_DisplayMessage

;******************************************************************************
;
;   Print_String
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBP -> _SHELL_DisplayMessage frame
;	EBX = VM Handle of current VM
;	ESI -> NUL terminated string to print on display
;
;   EXIT:
;
;   USES:
;	None
;
;==============================================================================

BeginProc Print_String

	pushfd
	push	esi
	push	eax
	cld
PS_Loop:
	lodsb
	test	al, al
	jz	SHORT PS_Exit
	call	Print_Char
	jmp	short PS_Loop

PS_Exit:
	pop	eax
	pop	esi
	popfd
	ret

EndProc Print_String


;******************************************************************************
;
;   Print_Char
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBP -> _SHELL_DisplayMessage frame
;	EBX = VM Handle of current VM
;	AL = Character to print on his display AT posit speced by
;		CurrLine CurrCol on EBP frame
;
;   EXIT:
;
;   USES:
;	FLAGS
;
;==============================================================================

BeginProc Print_Char

	cmp	al,0Ah
	jnz	short PCNotLF
	inc	CurrLine
	jmp	short PCDone

PCNotLF:
	cmp	al,0Dh
	jnz	short PCNotCR
	mov	CurrCol,StartCol
	jmp	short PCDone

PCNotCR:
	cmp	al,08h
	jnz	short PCNotBS
	cmp	CurrCol,StartCol
	jz	short PCDone
	dec	CurrCol
	jmp	short PCDone

PCNotBS:
	push	esi
	push	ecx
	push	edx
	push	eax
	mov	esi,esp
	mov	ecx,1
	mov	eax,CurrLine
	mov	edx,CurrCol
	TestMem SDMFlgs,SDM_F_GoFigure
	jnz	SHORT PC_Skip_Call

	VxdCall VDD_Msg_TextOut

PC_Skip_Call:
	inc	CurrCol
	pop	eax
	pop	edx
	pop	ecx
	pop	esi
PCDone:
	ret

EndProc Print_Char

;**
;
; _SHELL_DisplayContention(ContVMHandle,OwnerVMHnd,DevTxtPtr,ContTitlePtr,OwnTitlePtr)
;
; ENTRY:
;	ContVMHandle must be current VM
;
; EXIT:
;	EAX is contention winner
;
BeginProc _SHELL_DisplayContention, PUBLIC

	enter	4,0

SDCContVMHnd	equ	dword ptr [ebp+8]
SDCOwnerVMHnd	equ	dword ptr [ebp+12]
SDCDevTxtPtr	equ	dword ptr [ebp+16]
SDCContTitPtr	equ	dword ptr [ebp+20]
SDCOwnTitPtr	equ	dword ptr [ebp+24]

	push	esi
	push	edi
	push	ebx

	mov	ebx,SDCContVMHnd
	mov	eax,SDCOwnerVMHnd

	Assert_VM_Handle eax
	Assert_Cur_VM_Handle ebx

	Trace_Out "SHELL_DisplayContention warning:  About to change focus to #EBX"

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section

	mov	edi,offset32 ContentionBuffer
	mov	esi, OFFSET32 Conten_StrB
SDC1Lp:
	lodsb
	or	al,al
	jz	short SDDoContender
	stosb
	jmp	short SDC1Lp

SDDoContender:
	mov	esi,SDCContTitPtr
SDC1aLp:
	lodsb
	or	al,al
	jz	short SDDoIx1
	stosb
	jmp	short SDC1aLp

SDDoIx1:
	mov	esi, OFFSET32 Conten_StrB2
SDC1xLp:
	lodsb
	or	al,al
	jz	short SDDoDev
	stosb
	jmp	short SDC1xLp

SDDoDev:
	mov	ecx, 8
	mov	esi, SDCDevTxtPtr
SDCOut_Device_Loop:
	cld
	lodsb
	stosb
	loop	SDCOut_Device_Loop
	mov	ecx, 8
TrmDevTlLp:
	cmp	byte ptr [edi-1],20h
	jne	short TlTrmDone
	dec	edi
	loop	TrmDevTlLp
TlTrmDone:
	mov	esi, OFFSET32 Conten_StrB3
SDC2Lp:
	lodsb
	or	al,al
	jz	short SDDoOwn
	stosb
	jmp	short SDC2Lp

SDDoOwn:
	mov	esi,SDCOwnTitPtr
SDC3Lp:
	lodsb
	or	al,al
	jz	short SDDoTail
	stosb
	jmp	short SDC3Lp

SDDoTail:
	mov	esi, OFFSET32 Conten_StrB4
SDC4Lp:
	lodsb
	or	al,al
	jz	short SDDoContender2
	stosb
	jmp	short SDC4Lp

SDDoContender2:
	mov	esi,SDCContTitPtr
SDC3aLp:
	lodsb
	or	al,al
	jz	short SDDoTail2
	stosb
	jmp	short SDC3aLp

SDDoTail2:
	mov	esi, OFFSET32 Conten_StrB5
SDC5Lp:
	lodsb
	stosb
	or	al,al
	jnz	short SDC5Lp

	cCall	_SHELL_DisplayMessage,<ebx,<MB_YESNO + MB_DEFBUTTON1 + MB_ICONEXCLAMATION>,<offset32 ContentionBuffer>,<offset32 Conten_Title>>

	cmp	eax,IDYES
	mov	eax,ebx
	je	SHORT SDCNew_Owner
	mov	eax,SDCOwnerVMHnd
SDCNew_Owner:

	VMMcall End_Critical_Section

	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc _SHELL_DisplayContention

VxD_CODE_ENDS

VxD_ICODE_SEG

;
; _SHELL_Msg_Init
;
; DESCRIPTION:
;	Initializes the shell message services for country/keyboard dependancy
;
; ENTRY:
;	None
; EXIT:
;	Carry Clear
; USES:
;	All but Segs
;
BeginProc _SHELL_Msg_Init, PUBLIC

;
;   Check for user override of message mode colors.
;
	mov	eax, [MessgBackColor]
	mov	edi,offset32 MsgBackColorIni
	xor	esi, esi
	VMMcall Get_Profile_Hex_Int
	mov	[MessgBackColor], eax

	mov	eax, [MessgFgndColor]
	mov	edi,offset32 MsgFgndColorIni
	xor	esi, esi
	VMMcall Get_Profile_Hex_Int
	mov	[MessgFgndColor], eax

	movzx	eax,[DefTranScan]
	cmp	eax,2
	je	SMISkipTrans	    ; Translate is disabled, override disabled
	cmp	eax,3
	je	short SMIYesTrans   ; Translate is enabled, override disabled
    ;
    ; eax is default, 0 (false) or non-zero (true)
    ;
	mov	edi,offset32 TranScanVar
	xor	esi, esi

	VMMCall Get_Profile_Boolean

	or	al,al
	jz	SMISkipTrans		; Translate is disabled
SMIYesTrans:

	VMMCall Get_Cur_VM_Handle

	Push_Client_State

	VMMCall Begin_Nest_Exec

	mov	ebp,[ebx.CB_Client_Pointer]

	mov	edi,offset32 ShellMsgScanTransTable
	mov	esi,offset32 ShellMsgScanTransBuf
	mov	cl,[FirstScanCode]
	mov	byte ptr [esi],cl
	movzx	ecx,[LastScanCode]
	sub	cl,byte ptr [esi]
	inc	ecx				; Inclusive range
SMITranLoop:
	push	ecx
	push	edi
	push	esi
    ;
    ; We send two Down Ups because of the shift lock keys that have
    ;	lights and sticky shift state associated with them
    ;
	call	SMIFlushChars			; Clear out waiting keys

	mov	ecx,1
	VxDCall VKD_Force_Keys			; Down
	jc	short SMIFinishForce

	or	byte ptr [esi],10000000B
	mov	ecx,1
	VxDCall VKD_Force_Keys			; Up
	jc	short SMIFinishForce

	and	byte ptr [esi],01111111B
	mov	ecx,1
	VxDCall VKD_Force_Keys			; Down
	jc	short SMIFinishForce

	or	byte ptr [esi],10000000B
	mov	ecx,1
	VxDCall VKD_Force_Keys			; Up

SMIFinishForce:
IFDEF DEBUG
	jnc	short SMID20
	debug_out "VKD_Force_Keys failed _SHELL_Msg_Init"
SMID20:
ENDIF
	and	byte ptr [esi],01111111B	; Back to down
	mov	ecx,3				; Try 3 times to read a char
SMIGetChar:
	mov	[ebp.client_AX],0100h
	mov	eax,16h

	VMMCall Exec_Int

	testmem [ebp.Client_EFLAGS],ZF_MASK
	jz	short SMIGotChar
	loop	SMIGetChar
	jmp	short SMINoChar

SMIGotChar:
	mov	dl,[ebp.Client_AL]
	mov	dh,byte ptr [esi]
	mov	esi,edi
	cld
	lodsd					; Number of lookup tables
IFDEF DEBUG
	mov	[KeysNeedingTrans],eax
ENDIF
	mov	ecx,eax
SMILookup:
	lodsb					; Number of ASCII codes in
	mov	ah,al				;   this table to AH
SMIGetLupChar:
	lodsb					; Next ASCII code
	cmp	al,dl				; One we're looking for?
	je	short SMIDoTrans		; Yes
	dec	ah
	jnz	short SMIGetLupChar
    ;
    ; Skip to next table
    ;
SMISkipNul1:
	lodsb
	or	al,al
	jz	short SMISkipNul1
	movzx	eax,al
	shl	eax,2
	add	esi,eax
	loopd	SMILookup
SMINoChar:
	pop	esi
	pop	edi
	pop	ecx
	inc	byte ptr [esi]			; Next scan code
	dec	ecx
	jnz	SMITranLoop
	call	SMIFlushChars			; Clear out left over keys

	VMMCall End_Nest_Exec

	Pop_Client_State

IFDEF DEBUG
	mov	eax,[KeysNeedingTrans]
	mov	ecx,[KeysTransed]
	cmp	eax,ecx
	je	short SMID50
	debug_out "#eax entries in trans table, translated #ecx keys _SHELL_Msg_Init"
SMID50:
ENDIF
SMISkipTrans:
	clc
SMIDone:
IFDEF DEBUG
	inc	[MsgInited]
ENDIF
	ret

SMIDoTrans:
	dec	ah
	movzx	eax,ah
	add	esi,eax
SMISkipNul2:
	lodsb
	or	al,al
	jz	short SMISkipNul2
	movzx	ecx,al
SMIDoTran:
	lodsd
	mov	byte ptr [eax],dh
	loopd	SMIDoTran
IFDEF DEBUG
	inc	[KeysTransed]
ENDIF
	jmp	SMINoChar


SMIFlushChars:
	mov	[ebp.client_AX],0100h
	mov	eax,16h

	VMMCall Exec_Int

	testmem [ebp.Client_EFLAGS],ZF_MASK
	jnz	short SMIDone

	mov	[ebp.client_AX],0000h
	mov	eax,16h

	VMMCall Exec_Int

	jmp	short SMIFlushChars

EndProc _SHELL_Msg_Init

VxD_ICODE_ENDS

	END
