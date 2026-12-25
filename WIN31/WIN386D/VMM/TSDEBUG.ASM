PAGE 58,132
;******************************************************************************
TITLE tsdebug.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	tsdebug.asm -
;
;   Version:	1.00
;
;   Date:	11-Jun-1990
;
;   Author:	MHG
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   11-Jun-1990 MHG
;
;==============================================================================

	.386p

IFDEF DEADFILESWANTED	     ; THIS ENTIRE FILE IS DEBUGGING ONLY CODE

;******************************************************************************
;			     E Q U A T E S
;******************************************************************************

TAB_ID		EQU	0
TAB_VMLABEL	EQU	4 + TAB_ID
TAB_FGPRIOR	EQU	8 + TAB_VMLABEL
TAB_BGPRIOR	EQU	8 + TAB_FGPRIOR
TAB_FOCUS	EQU	10 + TAB_BGPRIOR
TAB_SCHEDULED	EQU	1 + TAB_FOCUS
TAB_UNSUSPEND	EQU	1 + TAB_SCHEDULED
TAB_UNSUSPEN2	EQu	1 + TAB_UNSUSPEND
TAB_EXCLUSIVE	EQU	1 + TAB_UNSUSPEN2
TAB_BACKGROUND	EQU	1 + TAB_EXCLUSIVE
TAB_HIGHPRI	EQU	1 + TAB_BACKGROUND
TAB_IDLE	EQU	2 + TAB_HIGHPRI
TAB_BLOCKED	EQU	1 + TAB_IDLE
TAB_CURVM	EQU	2 + TAB_BLOCKED
TAB_TSCURVM	EQU	1 + TAB_CURVM
TAB_GRAPH	EQU	2 + TAB_TSCURVM
GRAPH_LENGTH	EQU	25
TAB_ACT_PCT	EQU	TAB_GRAPH + GRAPH_LENGTH + 1
TAB_GOAL_PCT	EQU	TAB_ACT_PCT + 6

;******************************************************************************
;		       I N C L U D E   F I L E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE Timeslic.Inc

VMM_DATA_SEG

    EXTRN TS_Pri_Queue:DWORD  ;TS_Queue<>
    EXTRN TS_Sec_Queue:DWORD  ;TS_Queue<>
    EXTRN TS_Focus_VM:DWORD
    EXTRN TS_Total_Pri:DWORD
    EXTRN TS_Sched_Count:DWORD
    EXTRN TS_Idle_VM_Count:DWORD
    EXTRN TS_Min_Time_Slice:DWORD
    EXTRN TS_Cur_Timer_Speed:DWORD
    EXTRN TS_Cur_Sched_VM:DWORD

    TS_update_size	dd	1000	; % update time in Ms
    TS_last_sys_time	dd	0	; last system time
    TS_num_task_switch	dd	0	; task switch counter
    TS_curTS_id 	db	1	; last TS_cur_VM
    TS_cursys_id	db	1	; last sys_cur_VM
    TS_Debug_On 	db	False	; switch to turn on/off
    TS_Debug_TO_Handle	dd	0	; Timeout handle to cancel
    TS_Event_Scheduled	dd	False	; to avoid schedule multiple events

VMM_DATA_ENDS



VMM_IDATA_SEG

TS_Display_Ini_String	db  "TSMonoProfile", 0

VMM_IDATA_ENDS

VMM_ICODE_SEG

;******************************************************************************
;
;   TS_Display_Init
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

BeginProc TS_Display_Init

	pushad

	.ERRNZ	False
	xor	eax, eax
	mov	esi, eax
	mov	edi, OFFSET32 TS_Display_Ini_String

	VMMcall Get_Profile_Boolean

	mov	[TS_Debug_On], al
	test	eax, eax
	jz	SHORT TS_Init_Exit
	call	TS_Display_Redraw

TS_Init_Exit:
	popad
	ret

EndProc TS_Display_Init


VMM_ICODE_ENDS


VMM_CODE_SEG


;******************************************************************************
;
;   TS_Display_Ask_Mono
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

	EXTRN	Debug_Confirm:NEAR

BeginProc TS_Display_Ask_Mono

	Trace_Out " "
	cmp	[TS_Debug_On], True
	je	SHORT TS_DAM_Is_On
	Trace_Out "TS_Debug is off.  Turn it on? ",No_EOL
	jmp	SHORT TS_DAM_Ask_Question

TS_DAM_Is_On:
	Trace_Out "TS_Debug is on.  Turn it off? ",No_EOL
TS_DAM_Ask_Question:
	call	Debug_Confirm
					    ; Q: Toggle it?
	jc	SHORT TSDAM_Exit	    ;	 N: exit
	not	[TS_Debug_On]		    ;	 Y: toggle it
	VMMcall Clear_Mono_Screen
	call	TS_Display_Redraw

TSDAM_Exit:
	ret

EndProc TS_Display_Ask_Mono




;******************************************************************************
;
;   TS_Display_Redraw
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

BeginProc TS_Display_Redraw

	pushad
	cmp	[TS_Debug_On], True	; Q: Debug flag set
	jne	TSDR_Exit		;    N: exit
					;    Y: continue
;;; Set up Header and Key
	VMMcall Clear_Mono_Screen
	call	TS_Display_Header
	call	TS_Display_Key

;;; Print All VM's info
	mov	ebx, [Sys_VM_Handle]
TSDR_Display_VM:
	call	TS_Display_This_VM
	VMMcall Get_Next_VM_Handle
	cmp	ebx, [Sys_VM_Handle]
	jne	TSDR_Display_Vm

;;; Re-Display Current TS VM
	mov	DL,TAB_TSCURVM			; DL = column
	mov	DH, [TS_curTS_id]		; DH = output row
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "T"

;;; Re-Display Current sys VM
	mov	DL,TAB_CURVM			; DL = column
	mov	DH, [TS_cursys_id]		; DH = output row
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "C"

;;; Reset percentage graph
	call	TS_Display_Percent_Reset
	cmp	[TS_Event_Scheduled], True		; Q: Event already sch?
	je	SHORT TSDR_Exit 			;    Y: Go ahead
	not	[TS_Event_Scheduled]			;    N: Schedule one
	mov	esi, OFFSET32 TS_Display_Start_Timeout	; ESI --> Proc to call
	VMMcall Schedule_Global_Event			; schedule start event

TSDR_Exit:
	popad
	ret

EndProc TS_Display_Redraw



;******************************************************************************
;
;   TS_Display_Start_Timeout
;
;   DESCRIPTION:
;	This routine is used to set the first timeout for the debug displayer.
;
;   ENTRY:
;	none
;
;   EXIT:
;	none
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc TS_Display_Start_Timeout

	pushad

	mov	[TS_Event_Scheduled], False	; Reset flag
	cmp	[TS_Debug_TO_Handle], 0 	; Q: any timeout ?
	je	SHORT TSDST_No_Timeout		;    N: Go on
	mov	esi, [TS_Debug_TO_Handle]	;    Y: Cancel it
	VMMcall Cancel_Time_Out
TSDST_No_Timeout:
	mov	eax, [TS_Update_Size]		; EAX --> Ms length til timeout
	mov	esi, OFFSET32 TS_Debug_Timeout	; ESI --> Proc to call
	VMMcall Set_Global_Time_Out		; Schedule the timeout
	mov	[TS_Debug_TO_Handle], esi	; Save handle so can cancel it

	popad
	ret

EndProc TS_Display_Start_Timeout



;******************************************************************************
;
;   TS_Display_Idle_VM
;
;   DESCRIPTION:
;
;   ENTRY: ebx --> VM_Handle going Idle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc TS_Display_Idle_VM

	pushad
	cmp	[TS_Debug_On], True	; Q: Debug flag set
	jne	SHORT TSDIVM_Exit	;    N: exit
					;    Y: continue

	mov	DH, BYTE PTR [ebx.CB_VMID]	; DH = output row
	mov	DL,TAB_IDLE			; DL = column
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "I"

TSDIVM_Exit:
	popad
	ret

EndProc TS_Display_Idle_VM


;******************************************************************************
;
;   TS_Display_All_VMs_Idle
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

BeginProc TS_Display_All_VMs_Idle

	pushad
	cmp	[TS_Debug_On], True	; Q: Debug flag set
	jne	SHORT TSDAVI_Exit	;    N: exit
					;    Y: continue

	Mono_Out_At 19, 50, "*** All VMs are idle ***", No_EOL

TSDAVI_Exit:
	popad
	ret

EndProc TS_Display_All_VMs_Idle


;******************************************************************************
;
;   TS_Display_Wake_VM
;
;   DESCRIPTION:
;
;   ENTRY: ebx --> VM_Handle waking up
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc TS_Display_Wake_VM

	pushad
	cmp	[TS_Debug_On], True	; Q: Debug flag set
	jne	SHORT TSDWVM_Exit	;    N: exit
					;    Y: continue
	Mono_Out_At 19,50, "                        ", No_EOL

	mov	DH, BYTE PTR [ebx.CB_VMID]	; DH = output row
	mov	DL,TAB_IDLE			; DL = column
	VMMcall Set_Mono_Cur_Pos
	Mono_Out " "

TSDWVM_Exit:
	popad
	ret

EndProc TS_Display_Wake_VM


;******************************************************************************
;
;   TS_Display_Block_VM
;
;   DESCRIPTION:
;
;   ENTRY: ebx --> VM_Handle getting Blocked
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc TS_Display_Block_VM

	pushad
	cmp	[TS_Debug_On], True	; Q: Debug flag set
	jne	SHORT TSDBVM_Exit	;    N: exit
					;    Y: continue

	mov	DH, BYTE PTR [ebx.CB_VMID]	; DH = output row
	mov	DL,TAB_BLOCKED			; DL = column
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "B"

TSDBVM_Exit:
	popad
	ret

EndProc TS_Display_Block_VM


;******************************************************************************
;
;   TS_Display_Unblock_VM
;
;   DESCRIPTION:
;
;   ENTRY: ebx --> VM_Handle being unblocked
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc TS_Display_Unblock_VM

	pushad
	cmp	[TS_Debug_On], True	; Q: Debug flag set
	jne	SHORT TSDUVM_Exit	;    N: exit
					;    Y: continue

	mov	DH, BYTE PTR [ebx.CB_VMID]	; DH = output row
	mov	DL,TAB_BLOCKED			; DL = column
	VMMcall Set_Mono_Cur_Pos
	Mono_Out " "

TSDUVM_Exit:
	popad
	ret

EndProc TS_Display_Unblock_VM


;******************************************************************************
;
;   TS_Display_Set_TS_Cur
;
;   DESCRIPTION:
;
;   ENTRY:  ebx --> new VM to run
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc TS_Display_Set_TS_Cur

	pushad
	cmp	[TS_Debug_On], True	; Q: Debug flag set
	jne	SHORT TSDSTC_Exit	;    N: exit
					;    Y: continue
	mov	DL,TAB_TSCURVM			; DL = column
	mov	DH, [TS_curTS_id]		; DH = output row
	VMMcall Set_Mono_Cur_Pos
	Mono_Out " "
	mov	DH, BYTE PTR [ebx.CB_VMID]	; DH = output row
	mov	[TS_curTS_id],DH		; reset cursys variable
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "T"

TSDSTC_Exit:
	popad
	ret

EndProc TS_Display_Set_TS_Cur


;******************************************************************************
;
;   TS_Display_Task_Switch
;
;   DESCRIPTION:
;
;   ENTRY:  ebx --> new VM to run
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc TS_Display_Task_Switch

	pushad
	cmp	[TS_Debug_On], True	; Q: Debug flag set
	jne	SHORT TSDTS_Exit	;    N: exit
					;    Y: continue
	mov	DL,TAB_CURVM			; DL = column
	mov	DH, [TS_cursys_id]		; DH = output row
	VMMcall Set_Mono_Cur_Pos
	Mono_Out " "
	mov	DH, BYTE PTR [ebx.CB_VMID]
	mov	[TS_cursys_id],DH		; reset curTS variable
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "C"

	inc	[TS_num_task_switch]

TSDTS_Exit:
	popad
	ret

EndProc TS_Display_Task_Switch


;******************************************************************************
;
;   TS_Debug_Timeout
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

BeginProc TS_Debug_Timeout

	pushad
	mov	[TS_Debug_TO_Handle], 0 	; No timeout anymore
	cmp	[TS_Debug_On], True		; Q: Debug flag set
	jne	SHORT TSDTO_Exit		;    N: Exit
						;    Y: continue
	call	TS_Display_Percent_Graph
	call	TS_Display_Percent_Reset

	mov	eax, [TS_Update_Size]		; EAX --> Ms length til timeout
	mov	esi, OFFSET32 TS_Debug_Timeout	; ESI --> Proc to call
	VMMcall Set_Global_Time_Out		; Schedule the timeout
	mov	[TS_Debug_TO_Handle], esi	; Save handle so can cancel it

TSDTO_Exit:
	popad
	ret

EndProc TS_Debug_Timeout


;******************************************************************************
;*	L O C A L   P R O C E D U R E S
;******************************************************************************


;******************************************************************************
;
;   TS_Display_Percent_Reset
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

BeginProc TS_Display_Percent_Reset

	pushad
	VMMcall Get_System_Time 		; eax <-- sys time
	mov	[TS_last_sys_time],eax

	mov	ebx, [Sys_VM_Handle]
TDPR_Reset:
	mov	ecx, [ebx.CB_VM_Exec_Time]
	mov	[ebx.CB_TS_Deb_Last_Time], ecx
	VMMcall Get_Next_VM_Handle
	cmp	ebx, [Sys_VM_Handle]
	jne	TDPR_Reset

	mov	[TS_num_task_switch],0		; reset task switch count

	popad
	ret

EndProc TS_Display_Percent_Reset



;******************************************************************************
;
;   TS_Display_Percent_Graph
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

BeginProc TS_Display_Percent_Graph

	pushad

	VMMcall Get_System_Time
	sub	eax, [TS_last_sys_time]
	mov	ecx, eax		    ; ecx = total sys time

	mov	ebx, [Sys_VM_Handle]
TDPG_Graph:
	mov	eax, [ebx.CB_VM_Exec_Time]
	sub	eax, [ebx.CB_TS_Deb_Last_Time]
	push	eax			    ; save exact eax

	imul	eax, 100
	xor	edx,edx 		    ; zero high dword for div
	idiv	ecx			    ; eax = 100*(VMtime/systime)
	imul	edx,2			    ; double remainder
	cmp	edx,ecx 		    ; Q: remainder half of divisor?
	jl	SHORT TDPG_No_Round1	    ;	 N: don't round
	inc	eax			    ;	 Y: round eax up 1
TDPG_No_Round1:
	VMMcall Debug_Convert_Hex_Decimal
	mov	DL, TAB_ACT_PCT
	mov	DH, BYTE PTR [ebx.CB_VMID]
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "#AX"			    ; output percentage

	pop	eax			    ; restore exact eax
	imul	eax, GRAPH_LENGTH
	xor	edx,edx 		    ; zero high dw for divide
	idiv	ecx			    ; eax = LENGTH*(VMtime/systime)
	imul	edx,2			    ; double remainder
	cmp	edx,ecx 		    ; Q: remainder half of divisor?
	jl	SHORT TDPG_No_Round2	    ;	 N: don't round
	inc	eax			    ;	 Y: round eax up 1
TDPG_No_Round2:
	mov	DL, TAB_GRAPH
	mov	DH, BYTE PTR [ebx.CB_VMID]
	VMMcall Set_Mono_Cur_Pos

	push	ecx			    ; ** store ecx

	mov	ecx, eax		    ; counter = number of "X"'s
	cmp	ecx,0
	je	SHORT TDPG_Endloop1	    ; if counter=0 skip loop
TDPG_Loop1:
	Mono_Out "X",No_EOL		    ; output "X" graph bars
	loop	SHORT TDPG_Loop1
TDPG_Endloop1:

	mov	ecx, GRAPH_LENGTH
	sub	ecx, eax		    ; counter = number of "."'s
	jz	SHORT TDPG_Endloop2	    ; if counter=0 skip loop
TDPG_Loop2:
	Mono_Out ".",No_EOL		    ; output "." graph bars
	loop	SHORT TDPG_Loop2
TDPG_Endloop2:

	pop	ecx			    ; ** restore ecx

	VMMcall Get_Next_VM_Handle
	cmp	ebx, [Sys_VM_Handle]
	jne	TDPG_Graph


	mov	eax, [TS_num_task_switch]
	VMMcall Debug_Convert_Hex_Decimal
	Mono_Out_At 19,15 "#AX" 	    ; output number of task switches

	mov	eax, ecx		    ; EAX = total time
	VMMcall Debug_Convert_Hex_Decimal
	Mono_Out_At 19,42 "#AX" 	    ; output total time

	popad
	ret

EndProc TS_Display_Percent_Graph



;******************************************************************************
;
;   TS_Display_This_VM
;
;   DESCRIPTION:
;
;   ENTRY: ebx-->VM_Handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================
BeginProc TS_Display_This_VM

	pushad
	mov	DH, BYTE PTR [ebx.CB_VMID]	; DH = output row
	mov	DL,TAB_ID			; DL = column
	VMMcall Set_Mono_Cur_Pos
	mov	DL,DH		    ; copy row to DL to output
	Mono_Out "#DL  ",No_EOL

	mov	DL,TAB_VMLABEL
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "#EBX"

	mov	DL,TAB_FGPRIOR
	VMMcall Set_Mono_Cur_Pos
	movzx	eax, [ebx.CB_TS_Fgd_Priority]
	VMMcall Debug_Convert_Hex_Decimal
	Mono_Out "#EAX"
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "   "

	mov	DL,TAB_BGPRIOR
	VMMcall Set_Mono_Cur_Pos
	movzx	eax, [ebx.CB_TS_Bkgd_Priority]
	VMMcall Debug_Convert_Hex_Decimal
	Mono_Out "#EAX"
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "   "

	mov	DL,TAB_FOCUS
	VMMcall Set_Mono_Cur_Pos
	cmp	ebx,[TS_Focus_VM]
	jnz	SHORT TDMD_No_Focus
	Mono_Out "F"
	mov	DL,TAB_FGPRIOR
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "  *"
	jmp	SHORT TDMD_OK_Focus
TDMD_No_Focus:
	Mono_Out " "
	extrn	TS_Get_Adjusted_Priority:NEAR
	call	TS_Get_Adjusted_Priority
	cmp	cx,[ebx.CB_TS_Bkgd_Priority]
	jnz	SHORT TDMD_OK_Focus

	mov	DL,TAB_BGPRIOR
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "  *"
TDMD_OK_Focus:

	mov	DL,TAB_SCHEDULED
	VMMcall Set_Mono_Cur_Pos
	test	[ebx.CB_VM_Status], VMStat_TS_Sched
	jz	SHORT TDMD_No_Sched
	Mono_Out "S"
	jmp	SHORT TDMD_OK_Sched
TDMD_No_Sched:
	Mono_Out " "
TDMD_OK_Sched:

	mov	DL,TAB_UNSUSPEND
	VMMcall Set_Mono_Cur_Pos
	test	[ebx.CB_VM_Status], VMStat_Suspended
	jnz	 SHORT TDMD_No_Unsuspend
	Mono_Out "U"
	jmp	SHORT TDMD_OK_Unsuspend
TDMD_No_Unsuspend:
	Mono_Out " "
TDMD_OK_Unsuspend:

	mov	DL,TAB_UNSUSPEN2
	VMMcall Set_Mono_Cur_Pos
	test	[ebx.CB_VMM_Flags], TSF_Suspended
	jnz	 SHORT TDMD_No_Unsuspen2
	Mono_Out "u"
	jmp	SHORT TDMD_OK_Unsuspen2
TDMD_No_Unsuspen2:
	Mono_Out " "
TDMD_OK_Unsuspen2:

	mov	DL,TAB_EXCLUSIVE
	VMMcall Set_Mono_Cur_Pos
	test	[ebx.CB_VM_Status], VMStat_Exclusive
	jz	SHORT TDMD_No_Excl
	Mono_Out "E"
	jmp	SHORT TDMD_OK_Excl
TDMD_No_Excl:
	Mono_Out " "
TDMD_OK_Excl:

	mov	DL,TAB_BACKGROUND
	VMMcall Set_Mono_Cur_Pos
	test	[ebx.CB_VM_Status], VMStat_Background
	jz	SHORT TDMD_No_Back
	Mono_Out "b"
	jmp	SHORT TDMD_OK_Back
TDMD_No_Back:
	Mono_Out " "
TDMD_OK_Back:

	mov	DL,TAB_HIGHPRI
	VMMcall Set_Mono_Cur_Pos
	test	[ebx.CB_VM_Status], VMStat_High_Pri_Back
	jz	SHORT TDMD_No_Hipri
	Mono_Out "H"
	jmp	SHORT TDMD_OK_Hipri
TDMD_No_Hipri:
	Mono_Out " "
TDMD_OK_Hipri:

	mov	DL,TAB_IDLE
	VMMcall Set_Mono_Cur_Pos
	test	[ebx.CB_VM_Status], VMStat_Idle
	jz	SHORT TDMD_No_Idle
	Mono_Out "I"
	jmp	SHORT TDMD_OK_Idle
TDMD_No_Idle:
	Mono_Out " "
TDMD_OK_Idle:

	mov	DL,TAB_BLOCKED
	VMMcall Set_Mono_Cur_Pos
	test	[ebx.CB_VM_Status], VMStat_Blocked
	jz	SHORT TDMD_No_Block
	Mono_Out "B"
	jmp	SHORT TDMD_OK_Block
TDMD_No_Block:
	Mono_Out " "
TDMD_OK_Block:

	extrn	TS_Get_Adjusted_Priority:NEAR
	call	TS_Get_Adjusted_Priority
	mov	eax,ecx
	mov	ecx,[TS_Total_Pri]
	cmp	ecx,0			    ; Q: Divisor = 0
	je	SHORT TDMD_No_Round3	    ;	 Y: init pass -- skip
	imul	eax,100
	xor	edx,edx 		    ; zero high dword for div
	idiv	ecx			    ; eax = 100*(VMpri/TotalPri)
	imul	edx,2			    ; double remainder
	cmp	edx,ecx 		    ; Q: remainder half of divisor?
	jl	SHORT TDMD_No_Round3	    ;	 N: don't round
	inc	eax			    ;	 Y: round eax up 1
TDMD_No_Round3:
	VMMcall Debug_Convert_Hex_Decimal
	mov	DL, TAB_GOAL_PCT
	mov	DH, BYTE PTR [ebx.CB_VMID]
	VMMcall Set_Mono_Cur_Pos
	Mono_Out "#AX"			    ; output percentage

	popad
	ret

EndProc TS_Display_This_VM


;******************************************************************************
;
;   TS_Display_Header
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

BeginProc TS_Display_Header

	pushad

	Mono_Out_At 0,TAB_ID "ID"
	Mono_Out_At 0,TAB_VMLABEL "VM_Handl"
	Mono_Out_At 0,TAB_FGPRIOR "  FG_Pri"
	Mono_Out_At 0,TAB_BGPRIOR "  BG_Pri"
	Mono_Out_At 0,TAB_FOCUS "F"
	Mono_Out_At 0,TAB_SCHEDULED "S"
	Mono_Out_At 0,TAB_UNSUSPEND "U"
	Mono_Out_At 0,TAB_UNSUSPEN2 "u"
	Mono_Out_At 0,TAB_EXCLUSIVE "E"
	Mono_Out_At 0,TAB_BACKGROUND "b"
	Mono_Out_At 0,TAB_HIGHPRI "H"
	Mono_Out_At 0,TAB_IDLE "I"
	Mono_Out_At 0,TAB_BLOCKED "B"
	Mono_Out_At 0,TAB_CURVM "C"
	Mono_Out_At 0,TAB_TSCURVM "T"
	Mono_Out_At 0,TAB_ACT_PCT "ACT%"
	Mono_Out_At 0,TAB_GOAL_PCT "GOAL"

	popad
	ret

EndProc TS_Display_Header


;****************************************************************************** 	     TS_Display_Key
;
;   TS_Display_Key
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

BeginProc TS_Display_Key

	pushad

	Mono_Out_At  18,00 "----------------------------------------",No_EOL
	Mono_Out_At  18,40 "----------------------------------------",No_EOL
	Mono_Out_At  19,0  "Task switches:",No_EOL
	Mono_Out_At  19,24 "Update time(Ms): ",No_EOL
	Mono_Out_At  20,00 "----------------------------------------",No_EOL
	Mono_Out_At  20,40 "----------------------------------------",No_EOL
	Mono_Out_At  21,00 "F -- Focus VM",No_EOL
	Mono_Out_At  22,00 "S -- Scheduled",No_EOL
	Mono_Out_At  23,00 "U -- Unsuspended",No_EOL
	Mono_Out_At  24,00 "u -- Unsusp by TS",No_EOL
	Mono_Out_At  22,20 "E -- Exclusive",No_EOL
	Mono_Out_At  23,20 "b -- Background",No_EOL
	Mono_Out_At  24,20 "H -- Hi Pri Bkgd",No_EOL
	Mono_Out_At  23,40 "I -- Idle",No_EOL
	Mono_Out_At  24,40 "B -- Blocked",No_EOL
	Mono_Out_At  23,60 "C -- Cur VM (Sys)",No_EOL
	Mono_Out_At  24,60 "T -- Cur VM (TS)",No_EOL

	popad
	ret

EndProc TS_Display_Key


;******************************************************************************



;******************************************************************************
;
;   Time_Slice_Debug_Queue_Info
;
;   DESCRIPTION:
;	This procedure dumps the current weight for every
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Time_Slice_Debug_Queue_Info

	pushad

	Trace_Out "Primary Queue:"
	mov	eax, OFFSET32 TS_Pri_Queue
	mov	eax, [eax.TSQ_VM]
	mov	ebx, eax
TSDQI_Pri_Loop:
	call	TSDQI_Print_VM
	mov	ebx, [ebx.CB_TS_Next_VM]
	cmp	ebx, eax
	jne	SHORT TSDQI_Pri_Loop

	Trace_Out "Secondary Queue:"
	mov	eax, OFFSET32 TS_Sec_Queue
	mov	eax, [eax.TSQ_VM]
	test	eax,eax
	jz	SHORT TSDQI_Exit
	mov	ebx, eax
TSDQI_Sec_Loop:
	call	TSDQI_Print_VM
	mov	ebx, [ebx.CB_TS_Next_VM]
	cmp	ebx, eax
	jne	SHORT TSDQI_Sec_Loop

TSDQI_Exit:
	Trace_Out " "
	popad
	ret

EndProc Time_Slice_Debug_Queue_Info


;******************************************************************************

BeginProc TSDQI_Print_VM

	Trace_Out "#EBX",No_EOL 			; Print Handle
	mov	ecx, [ebx.CB_TS_Skip_Reset]
	Trace_Out "  Skip: #CX",No_EOL
	mov	ecx, [ebx.CB_TS_Time_Per_Turn]
	Trace_Out "  Time: #CX"
	ret

EndProc TSDQI_Print_VM

;******************************************************************************
;
;   Time_Slice_Debug_Info
;
;   DESCRIPTION:
;	This procedure dumps the current weight for every
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Time_Slice_Debug_Info, PUBLIC

	pushad

	mov	eax, [TS_Sched_Count]
	Trace_Out "# VMs scheduled = #AL"
	mov	eax, [TS_Idle_VM_Count]
	Trace_Out "# idle VMs = #AL"
	mov	ebx, [TS_Focus_VM]
	Trace_Out "Time-Slice focus VM = #EBX"
	mov	eax, [TS_Cur_Sched_VM]
	Trace_Out "Scheduled VM    = #EAX"

	Trace_Out " "

	mov	eax, [TS_Min_Time_Slice]
	Trace_Out "Time slice size = #EAX"
	mov	eax, [TS_Cur_Timer_Speed]
	Trace_Out "Timer period    = #AL"

	Trace_Out " "

	cmp	[TS_Sched_Count], 1
	ja	SHORT TS_DI_Dump_List_Start

	Trace_Out "Only the focus VM is scheduled"
	jmp	TS_DI_Exit

TS_DI_Dump_List_Start:
	mov	edx, OFFSET32 TS_Pri_Queue
	mov	edx, [edx.TSQ_VM]
	mov	ebx, edx
TS_DI_Dump_List:
	push	edx
	call	TSDI_Print_VM
	extrn	Get_Pri_Debug:NEAR
	call	Get_Pri_Debug
	movzx	eax, si
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "    Fgd=#CX, Bkgd=#DX, %CPU=#AL(dec)"
	mov	ebx, [ebx.CB_TS_Next_VM]
	pop	edx
	cmp	edx, ebx
	jne	TS_DI_Dump_List

; Repetitive code -- Might be nice to have a routine that takes
; a queue as a parameter.  But too lazy right now...
	mov	edx, OFFSET32 TS_Sec_Queue
	mov	edx, [edx.TSQ_VM]
	test	edx, edx
	jz	SHORT TS_DI_Exit
	Trace_Out " "
	mov	ebx,edx
TS_DI_Dump_Sec_List:
	push	edx
	call	TSDI_Print_VM
	extrn	Get_Pri_Debug:NEAR
	call	Get_Pri_Debug
	movzx	eax, si
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "    Fgd=#CX, Bkgd=#DX, %CPU=#AL(dec)"
	mov	ebx, [ebx.CB_TS_Next_VM]
	pop	edx
	cmp	edx, ebx
	jne	TS_DI_Dump_Sec_List

TS_DI_Exit:
	call	TS_Display_Ask_Mono

	popad
	ret

EndProc Time_Slice_Debug_Info


;******************************************************************************

BeginProc TSDI_Print_VM

	Trace_Out "#EBX", NO_EOL

	test	[ebx.CB_VM_Status], VMStat_Background
	jz	SHORT TSDI_PV_Test_Hi_Pri
	Trace_Out " background", NO_EOL

TSDI_PV_Test_Hi_Pri:
	test	[ebx.CB_VM_Status], VMStat_High_Pri_Back
	jz	SHORT TSDI_PV_Test_Excl
	Trace_Out " high-pri-bkgd", NO_EOL

TSDI_PV_Test_Excl:
	test	[ebx.CB_VM_Status], VMStat_Exclusive
	jz	SHORT TSDI_PV_Test_Susp
	Trace_Out " exclusive", NO_EOL

TSDI_PV_Test_Susp:
	test	[ebx.CB_VMM_Flags], TSF_Suspended
	jz	SHORT TSDI_PV_Test_Idle
	Trace_Out " suspended", NO_EOL

TSDI_PV_Test_Idle:
	test	[ebx.CB_VM_Status], VMStat_Idle
	jz	SHORT TSDI_PV_Exit
	Trace_Out " idle", NO_EOL

TSDI_PV_Exit:
	Trace_Out " "
	ret

EndProc TSDI_Print_VM



VMM_CODE_ENDS

ENDIF

	END
