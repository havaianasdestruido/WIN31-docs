PAGE 58,132
;******************************************************************************
TITLE WSHHTKY.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	WSHHTKY.ASM -
;
;   Version:	2.01
;
;   Date:	21-Aug-1989
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   21-Aug-1989 ARR Split from WSHELL.ASM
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
	INCLUDE VKD.Inc
	INCLUDE dosmgr.Inc
	INCLUDE VDD.Inc
	INCLUDE VSD.Inc
	INCLUDE SHELL.Inc

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

Extrn	TSR_Wait_Loop:near
Extrn	VMDA_Set_Focus_Internal:near

VxD_CODE_ENDS

VxD_ICODE_SEG

VxD_ICODE_ENDS

;******************************************************************************
;   Global Data used to initialize and maintain trapping and version reporting
;******************************************************************************

VxD_DATA_SEG

Extrn	HotKeyHandleTable:dword
Extrn	GlobalBoostFlags:dword
Extrn	SH_CB_Offset:dword
Extrn	VDD_Grab_Addr:dword
Extrn	CantALT_SPACE_Msg:byte
Extrn	CantALT_ENTER_Msg:byte
Extrn	All_VM_Excl_Flg:dword

ALIGN 4

		public	SwitcherNextWhnd,SwitcherNextVM,SwitcherScreenVMHand
		public	SwitcherType,HightLstScr,WidLstScr,CurrTargLine
		public	SwitcherNextNamePtr,SwitcherCycleRet
		public	SwitcherDirection,SwitcherLastWhnd,SwitcherLastVM
		public	SwitchColors,SwitcherNextNameSize,SwitcherList
		public	SwitcherFlags,PaintingSize,PaintingCaption
		public	GlblTimeOut1Hnd,GlblTimeOut2Hnd

SwitcherLastWhnd	dd	0
SwitcherLastVM		dd	0

SwitcherNextWhnd	dd	0
SwitcherNextVM		dd	0
SwitcherNextNamePtr	dd	0
SwitcherNextNameSize	dd	0

SwitcherList		dd	0

SwitcherPriEventHnd	dd	0
GlblTimeOut1Hnd 	dd	0
GlblTimeOut2Hnd 	dd	0
GlblTimeOut3Hnd 	dd	0

HightLstScr		dd	0
WidLstScr		dd	0
CurrTargLine		dd	0

PaintingSize		dd	0

SwitchColors VMDA_SA_Colors <>

SwitcherScreenVMHand	dd	0

SwitcherType		db	0	; 0 = TAB, 1 = ESC
SwitcherCycleRet	dw	0	; 0 Complete, 1 continue
SwitcherDirection	db	0	; 0 forward, 1 backwards, High bit
					;    set if just changed direction
SwitcherFlags		db	0	; See WSHELLOC.INC

;
; The WSHELL uses Message Mode for the switcher screen. Therefore the
;   message interlock is non-zero if the switcher screen is in progress
;   and we have enabled message mode.
;
		public	MessageInterlock,InMessageMode
MessageInterlock	label byte
InMessageMode		db	0	; != 0 if message mode set

PaintingCaption 	db	128 DUP (0)

VxD_DATA_ENDS

VxD_IDATA_SEG

VxD_IDATA_ENDS

VxD_ICODE_SEG


VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   TerminateSwitcherScreen
;
;   DESCRIPTION:
;	If doing switcher screen cancel it
;
;   ENTRY:
;	None but must be in critical section (call may do priority adjusting)
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc TerminateSwitcherScreen, PUBLIC

	SH_AT_queue_out "SHELL_ALTTAB_ESC TerminateSwitcherScreen"

	push	esi
	push	eax
	push	ebx
    ;
    ; Cancel the time outs
    ;
	xor	esi,esi
	xchg	esi,[GlblTimeOut1Hnd]

	VMMCall Cancel_Time_Out

	xor	esi,esi
	xchg	esi,[GlblTimeOut2Hnd]

	VMMCall Cancel_Time_Out

	testmem [SwitcherFlags],SH_SS_F_SwitcherInProg
	jz	TSSNotInSwMode

	VxdCall VSD_Bell

    ;
    ; Undo the boost we gave SYS VM to finish if needed
    ;
	btr	[GlobalBoostFlags],SE_WP_SwitcherBoostBit
	jnc	short TSSSkipSYSBoostUndo

	VMMCall Get_SYS_VM_Handle

	mov	eax,Low_Pri_Device_Boost * 2
	neg	eax

	VMMCall Adjust_Exec_Priority

TSSSkipSYSBoostUndo:
    ;
    ; Turn off message mode
    ;
	cmp	[InMessageMode],0
	jz	short NoMsgRest3
	mov	ebx,[SwitcherScreenVMHand]
	mov	eax,End_Message_Mode

	VMMcall System_Control

	mov	[InMessageMode],0
NoMsgRest3:
    ;
    ; Set up cancel return
    ;
	xor	eax,eax
	mov	[SwitcherCycleRet],ax
	SetFlag [SwitcherFlags], SH_SS_F_SWCancelPend
	ClrFlag [SwitcherFlags],(SH_SS_F_SwitcherInProg+SH_SS_F_Busy)
	dec	eax
	mov	[SwitcherLastWhnd],eax
    ;
    ; Cancel the Priority event if it hasn't happened yet. NOTE that in this
    ;	case we can clear the SH_SS_F_SWCancelPend bit since the switcher hasn't
    ;	really gotten started yet.
    ;
	btr	[SwitcherFlags],SH_SS_F_PriEventBit
	jc	short TSSNotInSwMode
	ClrFlag [SwitcherFlags], SH_SS_F_SWCancelPend
	xor	esi,esi
	xchg	esi,[SwitcherPriEventHnd]
	or	esi,esi
	jz	short TSSNotInSwMode

	VMMCall Cancel_Priority_VM_Event

TSSNotInSwMode:
	testmem [SwitcherFlags], SH_SS_F_SWCancelPend
	jz	short TSSNoTimeOut
	mov	eax, 1500		    ; 1.5 seconds
	mov	esi,offset32 SH_ATE_TimeOut3
;;;;	    xor     edx,edx		    ; No ref data

	VMMCall Set_Global_Time_Out

	mov	[GlblTimeOut3Hnd],esi
TSSNoTimeOut:
    ;
    ; Flush out the key queue
    ;
	mov	esi,[SwitcherList]
	or	esi,esi
	jz	short TSSDoneNoQueue

	SH_AT_queue_out "TerminateSwitcherScreen flushing SwitcherList queue"

TSSFlushQueue:

	VMMCall List_Remove_First

	jz	short TSSDoneNoQueue

	VMMCall List_Deallocate

	jmp	short TSSFlushQueue

TSSDoneNoQueue:
	ClrFlag [SwitcherFlags],SH_SS_F_Busy
	pop	ebx
	pop	eax
	pop	esi
	ret

EndProc TerminateSwitcherScreen

;******************************************************************************
;
;   Shell_CancelPaste
;
;   DESCRIPTION:
;	Call back proceedure for paste cancel hot keys
;
;   ENTRY:
;	EBX is hot key handle
;	EDX = Ref data not used
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;	None
;
;   USES:
;	All but Segs,EBP
;
;==============================================================================

BeginProc Shell_CancelPaste, PUBLIC

	VxdCall VKD_Get_Kbd_Owner

	Assert_VM_Handle ebx

	trace_out "SHELL_CancelPaste to VM #EBX, Delay #EDI mSec. flg/scan #AX"

	VMMCall Test_SYS_VM_Handle

IFDEF DEBUG
	jne	short SCPD10
	debug_out "Got SHELL_CancelPaste on SYS VM"
SCPD10:
ENDIF
	je	DEBFAR SCPDone

	mov	edi,[SH_CB_Offset]
	bt	[ebx.edi.SH_CB_VMDesc.VD_Flags],VD_F_PastingBit
IFDEF DEBUG
	jc	short SCPD20
	debug_out "Got SHELL_CancelPaste on VM that is not VD_F_Pasting 1"
SCPD20:
ENDIF
	jnc	short SkipCan
    ;
    ; This will trigger a call to PasteComplete in VMDAUTIL.ASM which
    ;	will call PasteFinished with the correct param.
    ;
	VxdCall VKD_Cancel_Paste

	ret


SkipCan:
	mov	eax,1			; Canceled wParam
    ;
    ; Turn off the cancel paste hot keys
    ;
	public	PasteFinished

PasteFinished label near
	mov	edi,[SH_CB_Offset]
	btr	[ebx.edi.SH_CB_VMDesc.VD_Flags],VD_F_PastingBit
IFDEF DEBUG
	jc	short SCPD30
	debug_out "Got SHELL_CancelPaste on VM that is not VD_F_Pasting 2"
SCPD30:
ENDIF
	push	eax
	mov	esi,offset32 HotKeyHandleTable
	lodsd
	mov	ecx,eax
	jecxz	SCPSkip
SCPDisableLp:
	mov	eax,[esi.KDKeyHandle]
	or	eax,eax
	jz	short SCPSkipDis
	cmp	[esi.KDDisBit],VD_F_Pasting
	jnz	short SCPSkipDis

	VxDCall VKD_Local_Disable_Hot_Key

SCPSkipDis:
	add	esi,SIZE Key_Def_Struc
	loop	SCPDisableLp
SCPSkip:
    ;
    ; Send message to VMDOSAPP
    ;
	mov	ecx,VDA_Paste_Complete
	pop	eax			; Wparam
	xor	esi,esi
	cmp	eax,1
	jnz	short NoCallB
	mov	esi,offset32 Std_HotKeyFailCB
NoCallB:
	xor	edx,edx

	VxdCall Shell_Event

SCPDone:
	ret

EndProc Shell_CancelPaste


;******************************************************************************
;
;   Shell_TaskMan
;
;   DESCRIPTION:
;	Call back proceedure for CTRL_ESC Hot keys
;
;   ENTRY:
;	EBX is hot key handle
;	EDX = Ref data not used
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;	None
;
;   USES:
;	All but Segs,EBP
;
;==============================================================================

BeginProc Shell_TaskMan, PUBLIC

	push	ebx			; Save hot key handle
	push	ecx			; And shift state

	VxdCall VKD_Get_Kbd_Owner

	Assert_VM_Handle ebx

	trace_out "SHELL_TaskMan to VM #EBX, Delay #EDI mSec. flg/scan #AX"

	VMMCall Test_SYS_VM_Handle

IFDEF DEBUG
	jne	short STMD10
	debug_out "Got SHELL_TaskMan on SYS VM"
STMD10:
ENDIF
	je	short STMDoneP

	mov	ecx, Block_Svc_Ints
	VMMCall Begin_Critical_Section		; Stop reschedule till
						;   we're finished
	xor	esi,esi 			; No Call back
	xor	edx,edx
	mov	eax,SE_WP_SetFocusBoost 	; setfocus boost
	mov	ecx,VDA_Nul_Boost_Event 	; NO EVENT, just boost

	VxDCall SHELL_Event

	VMMCall Get_SYS_VM_Handle

	pop	ecx
	pop	eax

	VxdCall VKD_Reflect_Hot_Key

	VMMCall End_Critical_Section		; All set, reshed now.

	jmp	short STMDone


STMDoneP:
	add	esp,4*2
STMDone:
	ret

EndProc Shell_TaskMan

;******************************************************************************
;
;   Shell_ALTTAB_ESC
;
;   DESCRIPTION:
;	Call back proceedure for ALT-TAB and ALT-ESC Hot keys
;
;   ENTRY:
;	EBX is hot key handle
;	EDX = Ref data 0 for ALT-TAB, 1 for ALT-ESC
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;	None
;
;   USES:
;	All but Segs,EBP
;
;
;   NOTE:
;	What goes on here is rather complex. Basically this routine has to
;	call Windows to traverse the Z-Order, but protected mode can't call
;	Windows directly. Calls VMDOSAPP, AND note that the current VM is NEVER
;	the SYS VM, so we have to arrange for the SYS VM to get scheduled.
;	Basically we use Priority boost to force the scheduler to schedule
;	between the current VM and the SYS VM. This routine runs the NON SYS VM
;	side of this exchange. The other side (SYS VM side) is the routine
;	VMDA_Switcher_Asst in VMDAUTIL.ASM
;
;	o MUST MAKE SURE ALL LOOPS HAVE A TIME OUT so we don't get stuck.
;
;	o MUST be very careful about adjusting priority while in a critical
;	    section so that we don't get re-scheduled when we don't want to.
;
;	Hot keys can NEST, we can get the next TAB while the first ALT-TAB
;	is still in progress. We manage this by putting nested call data onto
;	a list structure and then taking the events off the list at our
;	leisure (effectively, serialize the hot key events)
;
;==============================================================================

BeginProc Shell_ALTTAB_ESC, PUBLIC


	enter	0,0

	push	ebx			; Save hot key handle
	push	ecx			; And shift state
	push	eax			; And interesting flags
	push	edi			; And time out

SATEHkeyhand	equ	dword ptr [ebp-4]
SATEHkeyShState equ	dword ptr [ebp-8]
SATEHkeyScan	equ	 byte ptr [ebp-12]
SATEHkeyFlag	equ	 byte ptr [ebp-11]
SATEHkeyTimOut	equ	dword ptr [ebp-16]

	push	ecx
	mov	ecx, Block_Svc_Ints
	VMMCall Begin_Critical_Section
	pop	ecx

	VxdCall VKD_Get_Kbd_Owner

	Assert_VM_Handle ebx

	SH_AT_queue_out "SHELL_ALTTAB_ESC to VM #EBX, flg/scan #EAX",eax,ebx
	trace_out "SHELL_ALTTAB_ESC to VM #EBX, Delay #EDI mSec flg/scan #AX"

	bts	[SwitcherFlags],SH_SS_F_BusyBit ; Nested call (and set semaphore)?
	jnc	short STENNest			; No
	testmem [SwitcherFlags], SH_SS_F_SWCancelPend
	jnz	short STEBeep1
	call	STEQueue
	jmp	STEDoneClrCritNoSem

STEBeep1:
	call	STESchedCan
	jmp	STEDoneClrCritNoSem

STEBeep2:
	call	STESchedCan
	jmp	STEDoneClrSem

    ;
    ; Process this event
    ;
STENNest:
	cmp	SATEHkeyTimOut,KEYTIMEOUT	; Took too long?
	jbe	short STENoTmOut		; No
	cmp	SATEHkeyFlag,3			; Completion event?
	jne	STEDoneClrSem			; No, just ignore, timed out
						; Yes, never ignore completion
STENoTmOut:

	VMMCall Test_SYS_VM_Handle

IFDEF DEBUG
	jne	short STED10
	mov	al,SATEHkeyFlag
	SH_AT_queue_out "Got Shell_ALTTAB_ESC on SYS VM Flag #EAX",eax,ebx
STED10:
ENDIF
	je	STEDoneClrSem			; Ignore events on SYS VM
	testmem [SwitcherFlags], SH_SS_F_SWCancelPend
	jnz	short STEBeep2
	testmem [SwitcherFlags],SH_SS_F_SwitcherInProg	; In progress?
	jnz	DoSwitcherScreenNext		; Yes, do next or end
	cmp	SATEHkeyFlag,3			; Completion event?
	je	STEDoneClrSem			; Wierd, Complete when not in
						;  switcher mode???
	mov	esi,[SH_CB_Offset]
	testmem [ebx.esi.SH_CB_VMDesc.VD_Flags],VD_F_Window
	jz	DEBFAR DoSwitcherScreen
SysVM_Reflect:
    ;
    ; If windowed, just reflect the key into the SYS VM
    ;
	xor	esi,esi 			; No Call back
	xor	edx,edx
	mov	eax,1 + SE_WP_SetFocusBoost	; Context to SYS_VM with setfocus boost
	mov	ecx,VDA_Switch_Context

	VxDCall SHELL_Event

	VMMCall Get_SYS_VM_Handle

	mov	ecx,SATEHkeyShState
	mov	eax,SATEHkeyhand

	SH_AT_queue_out "SHELL_ALTTAB_ESC Reflect hot key into SYS VM"

	VxdCall VKD_Reflect_Hot_Key

	mov	eax, Set_Device_Focus
	mov	edx, VKD_Device_ID
	VMMcall System_Control
    ;
    ; If we just reflected into the SYS VM, we are done. Take any queued events
    ;	and simply throw them away.
    ;
	SH_AT_queue_out "Shell_ALTTAB_ESC flushing SwitcherList queue, just reflected"

	mov	esi,[SwitcherList]
	or	esi,esi
	jz	STEDoneClrSem
STEFlushQueue:

	VMMCall List_Remove_First

	jz	STEDoneClrSem

	VMMCall List_Deallocate

	jmp	short STEFlushQueue

    ;
    ; Start the switcher processing
    ;
	PUBLIC	DoSwitcherScreen
DoSwitcherScreen:

	SH_AT_queue_out "SHELL_ALTTAB_ESC Start switcher"

    ;
    ; Set the direction based on SHIFT state
    ;
	xor	al,al
	testmem SATEHkeyShState,SS_Shift
	jz	short SetDirect1
	inc	al
SetDirect1:
	mov	[SwitcherDirection],al
    ;
    ; Init other switcher variables
    ;
	SetFlag [SwitcherFlags],SH_SS_F_SwitcherInProg	; In progress
	mov	[SwitcherType],dl		; TAB or ESC
	mov	[SwitcherCycleRet],1		; In progress
	mov	[SwitcherScreenVMHand],ebx
	xor	eax,eax
	mov	[SwitcherNextNameSize],eax
	dec	eax
	mov	[SwitcherLastWhnd],eax
	mov	[SwitcherLastVM],eax
	mov	[SwitcherNextWhnd],eax
	mov	[SwitcherNextVM],eax
	mov	[SwitcherNextNamePtr],eax
    ;
    ; Schedule event in the SYS VM to start the switcher screen
    ;	and a GLOBAL time out to cancel it if it doesn't happen fast enough
    ;
	ClrFlag [SwitcherFlags],(SH_SS_F_PriEvent+SH_SS_F_FirstSwitcher)
	mov	eax, SWITCHERMAXWAITTIME
	mov	esi,offset32 SH_ATE_TimeOut1
;;;;	    xor     edx,edx		    ; No ref data

	VMMCall Set_Global_Time_Out

	mov	[GlblTimeOut1Hnd],esi

	VMMCall Get_SYS_VM_Handle

	mov	eax,Low_Pri_Device_Boost * 2
	mov	ecx,PEF_Wait_For_STI + PEF_Wait_Not_Crit + PEF_Dont_Unboost
;;;;	    xor     edx,edx		    ; No ref data
	mov	esi,offset32 SH_ATE_Pri_Evnt

	SH_AT_queue_out "SHELL_ALTTAB_ESC Schedule priority VM Event"

	VMMCall Call_Priority_VM_Event

	mov	[SwitcherPriEventHnd],esi

	VMMCall End_Critical_Section		; Re-sched here
    ;
    ; NOTE THAT WE LEAVE SH_SS_F_Busy SET. So that subsequent calls
    ;	will be queued until the SYS VM side wakes up and gets going
    ;
	jmp	short STEDoneNoCrit

    ;
    ; Come here when switcher in progress
    ;
	PUBLIC DoSwitcherScreenNext
DoSwitcherScreenNext:

	SH_AT_queue_out "SHELL_ALTTAB_ESC DoSwitcherScreenNext"

	cmp	[SwitcherType],1		; ALT-ESC?
IFDEF DEBUG
	jne	short STED40
	debug_out "DoSwitcherScreenNext Type is ALT+ESC discarding"
STED40:
ENDIF
	je	short STEDoneClrSem		; Yes, discard
	call	STEQueue			; NO, queue this event

STEDoneClrSem:
	btr	[SwitcherFlags],SH_SS_F_BusyBit ; Clear semaphore
IFDEF DEBUG
	jc	short SWBTOK45
	debug_out "Cleared SH_SS_F_BusyBit which wasn't set"
SWBTOK45:
ENDIF
STEDoneClrCritNoSem:

	VMMCall End_Critical_Section

STEDoneNoCrit:

	add	esp,4*4
	leave
	ret

EndProc Shell_ALTTAB_ESC

;**
;
; STESchedCan - Boost the SYS VM so that the pending cancel gets done
;		Also hoot at the user
;
; ENTRY:
;	SS:EBP -> Shell_ALTTAB_ESC stack frame
;
; EXIT:
;	None
;
; USES:
;	Flags
;
BeginProc STESchedCan

	pushad

	SH_AT_queue_out "SHELL_ALTTAB_ESC STESchedCan"

	mov	dl,SATEHkeyFlag
	cmp	dl, 3				; END hot key event?
	je	short SkipHoot			; Yes, don't beep

	VxdCall VSD_Bell

SkipHoot:
	bts	[GlobalBoostFlags],SE_WP_SwitcherBoostBit
	jc	short SCDone

	VMMCall Get_SYS_VM_Handle

	mov	eax,Low_Pri_Device_Boost * 2

	VMMCall Adjust_Exec_Priority

SCDone:
	popad
	ret

EndProc STESchedCan

;**
;
; STEQueue - Queue the hot key event
;
; ENTRY:
;	SS:EBP -> Shell_ALTTAB_ESC stack frame
;	IN CRITICAL SECTION
; EXIT:
;	None
; USES:
;	ALL But SEGS, EBP, EBX
;
BeginProc STEQueue

    ;
    ; Put this event on the list queue
    ;
	mov	esi,[SwitcherList]
	or	esi,esi
	jz	DEBFAR STECantQueue
	xor	edi,edi
    ;
    ; Count the current size of the list, if it is getting to big, CANCEL out
    ;	(something has gone wrong).
    ;
	VMMCall List_Get_First

	jz	short STEChkCnt
STECntList:
	inc	edi

	VMMCall List_Get_Next

	jnz	short STECntList
STEChkCnt:
	cmp	edi,12
	jbe	short STEOkQueue

	SH_AT_queue_out "back queued to many elements, cancel switcher Shell_ALTTAB_ESC"
	trace_out "Have back queued to many list elements, canceling switcher Shell_ALTTAB_ESC"

	call	TerminateSwitcherScreen
	jmp	short STECantQueue

STEOkQueue:
    ;
    ; Place nested event onto the list queue
    ;
	VMMCall List_Allocate

	jc	short STECantQueue

	VxdCall VKD_Get_Kbd_Owner

	mov	[eax.SSVMHand],ebx
	mov	ecx,SATEHkeyhand
	mov	[eax.SSHKHand],ecx
	mov	ecx,SATEHkeyShState
	mov	[eax.SSHKSHState],ecx
	mov	cl,SATEHkeyScan
	mov	ch,SATEHkeyFlag
	mov	[eax.SSHKScan],cl
	mov	[eax.SSHKFlag],ch
	mov	edi,SATEHkeyTimOut
	mov	[eax.SSHKTimOut],edi

	SH_AT_queue_out "Queue SHELL_ALTTAB_ESC to VM #EBX, flg/scan #EAX",ecx,ebx

	VMMCall List_Attach_Tail

STECantQueue:
	ret

EndProc STEQueue

;**
;
; SH_ATE_Pri_Evnt - Start the switcher
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	ALL But SEGS, EBP
;
BeginProc SH_ATE_Pri_Evnt

	SH_AT_queue_out "SHELL_ALTTAB_ESC SH_ATE_Pri_Evnt"

	SetFlag [SwitcherFlags],SH_SS_F_PriEvent
	xor	esi,esi
	xchg	esi,[GlblTimeOut1Hnd]

	VMMCall Cancel_Time_Out

	mov	ecx, Block_Svc_Ints

	VMMCall Begin_Critical_Section
    ;
    ; Undo the BOOST associated with the event
    ;
	VMMCall Get_SYS_VM_Handle
	mov	eax,Low_Pri_Device_Boost * 2
	neg	eax

	VMMCall Adjust_Exec_Priority
    ;
    ; Go into message mode if ALT-TAB
    ;
	cmp	[SwitcherType],1		; ALT-ESC?
	je	short NoMsgMd			; Yes, no switcher screen
	mov	ebx,[SwitcherScreenVMHand]
	mov	eax,Begin_Message_Mode

	VMMcall System_Control

	inc	[InMessageMode] 		; Flag in message mode
NoMsgMd:
    ;
    ; Set execution focus to the SYS VM
    ;
IFDEF DEBUG
	pushad
	VMMCall Get_Cur_VM_Handle
	VMMCall Test_SYS_VM_Handle
	je	short OKYDOKEY
	debug_out "SH_ATE_Pri_Evnt cur vm not sys vm"
OKYDOKEY:
	popad
ENDIF
	VMMCall Get_SYS_VM_Handle

	VMMCall Set_Execution_Focus
    ;
    ; Send message to VMDOSAPP for help
    ;
	SetFlag [SwitcherFlags],SH_SS_F_FirstSwitcher
	mov	ebx,[SwitcherScreenVMHand]
	mov	ecx,VDA_Start_SwitchScn
	mov	esi,offset32 FinishSwitcher
	xor	edx,edx
	movzx	eax,[SwitcherDirection]

	SH_AT_queue_out "SHELL_ALTTAB_ESC Shell_Event to start switcher"

	VxdCall Shell_Event			; Get help from VMDOSAPP

	mov	eax, SWITCHERMAXWAITTIME
	mov	esi,offset32 SH_ATE_TimeOut2
;;;;	    xor     edx,edx			    ; No ref data

	VMMCall Set_Global_Time_Out

	mov	[GlblTimeOut2Hnd],esi

	VMMCall End_Critical_Section		; Ready to fly

	ret

EndProc SH_ATE_Pri_Evnt


;**
;
; SH_ATE_TimeOut1 - Time out the switcher screen on the priority event
; SH_ATE_TimeOut2 - Time out the switcher screen on the first VMDOSAPP wait
; SH_ATE_TimeOut3 - Time out the switcher screen finish event
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	ESI, FLAGS
;
BeginProc SH_ATE_TimeOut1

	SH_AT_queue_out "SHELL_ALTTAB_ESC Pri Event timed out"

	mov	[GlblTimeOut1Hnd],0
	testmem [SwitcherFlags],SH_SS_F_SwitcherInProg
	jz	short TO1Skip
	testmem [SwitcherFlags],SH_SS_F_PriEvent
	jnz	short TO1Skip
	xor	esi,esi
	xchg	esi,[SwitcherPriEventHnd]
	or	esi,esi
	jz	short TO1Can

	VMMCall Cancel_Priority_VM_Event

TO1Can:
	mov	ecx, Block_Svc_Ints
	VMMCall Begin_Critical_Section

	call	TerminateSwitcherScreen

	VMMCall End_Critical_Section

	VxdCall VSD_Bell

TO1Skip:
	ret

EndProc SH_ATE_TimeOut1

BeginProc SH_ATE_TimeOut2

	SH_AT_queue_out "SHELL_ALTTAB_ESC first VMDOSAPP wait timed out"

	mov	[GlblTimeOut2Hnd],0
	testmem [SwitcherFlags],SH_SS_F_SwitcherInProg
	jz	short TO2Skip
	testmem [SwitcherFlags],SH_SS_F_FirstSwitcher
	jz	short TO2Skip
TO2Can:
	mov	ecx, Block_Svc_Ints
	VMMCall Begin_Critical_Section

	call	TerminateSwitcherScreen

	VMMCall End_Critical_Section

	VxdCall VSD_Bell

TO2Skip:
	ret

EndProc SH_ATE_TimeOut2

BeginProc SH_ATE_TimeOut3

	SH_AT_queue_out "SHELL_ALTTAB_ESC finish event timed out"

	mov	[GlblTimeOut3Hnd],0
	testmem [SwitcherFlags], SH_SS_F_SWCancelPend
	jz	short TO3Skip
	stc				; Flag a GAG
	call	FinishSwitcher

	VxdCall VSD_Bell

TO3Skip:
	ret

EndProc SH_ATE_TimeOut3

;**
;
; CapDelay - Delay a while so user can see title bar changes
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	ESI,EAX,FLAGS
;
BeginProc CapDelay, PUBLIC

	VMMCall Get_System_Time

	mov	esi,eax

	Push_Client_State

	VMMCall Begin_Nest_Exec

WaitLoop:

	VMMCall Resume_Exec

	VMMCall Get_System_Time

	sub	eax,esi
	cmp	eax,75
	jb	short WaitLoop

	VMMCall End_Nest_Exec

	Pop_Client_State

	ret

EndProc CapDelay

;**
;
; PaintCaption - Paint an old app switcher screen caption
;
; ENTRY:
;	EAX = 0 if INACTIVE caption color
;	    else ACTIVE caption color
; EXIT:
;	Caption Painted
; USES:
;	ALL but segs EBP
;
BeginProc PaintCaption, PUBLIC

LINEBUFSIZE	EQU	100

.errnz	(LINEBUFSIZE AND 0011B)

	enter	LINEBUFSIZE,0

LineBuf equ	byte ptr [ebp-LINEBUFSIZE]

	push	eax
	lea	edi,LineBuf
	mov	al," "
	mov	ecx,LINEBUFSIZE
	cld
	rep	stosb
    ;
    ; Select the correct color
    ;
	mov	eax,[SwitchColors.VMDA_SA_ActvCap]
	cmp	dword ptr [esp],0
	jne	short GotVal
	mov	eax,[SwitchColors.VMDA_SA_InacCap]
GotVal:

	VxDCall VDD_Msg_BakColor

    ;
    ; Compute the size and location of the caption bar areas on either side
    ;	of the caption itself.
    ;
	mov	ecx,[WidLstScr]
	dec	ecx			; one char at right not used
	sub	ecx,[CurrTargLine]
	mov	edx,[PaintingSize]
	mov	eax,[CurrTargLine]	  ; Prepare for TooLong jump
	cmp	edx,ecx
	jae	short TooLong
	sub	ecx,edx 		; CX is width of "caption" area
	shr	ecx,1			; In two areas, if ODD, carry is set
	mov	edx,ecx 		; DX is width of Second area
	jnc	short NotOdd
	inc	ecx
NotOdd:
	add	eax,ecx 		; AX is col of caption text
	push	eax			; Save that
	add	eax,[PaintingSize]	; AX is col of second area
	push	eax			; Save that
	push	edx			; Save width of second area
    ;
    ; Put out two caption areas
    ;
	jecxz	short SkipCap1		; No chars
	mov	eax,[CurrTargLine]	; Line of caption
	mov	edx,eax 		; Is also COL of first area
	lea	esi,LineBuf		; ES:DI -> buffer of spaces

	VxdCall VDD_Msg_TextOut

SkipCap1:
	pop	ecx			; Width of second part
	pop	edx			; COL of second part
	jecxz	short SkipCap2		; No chars
	mov	eax,[CurrTargLine]	; Line of caption
	lea	esi,LineBuf		; ES:DI -> buffer of spaces

	VxdCall VDD_Msg_TextOut

SkipCap2:
	pop	eax			; Col of caption text
	mov	ecx,[PaintingSize]
    ;
    ; Put out the caption
    ;
TooLong:
	jecxz	short SkipCap3		; No chars
	push	eax
	push	ecx


	mov	esi,[SwitchColors.VMDA_SA_ActvCap]
	mov	eax,[SwitchColors.VMDA_SA_CaptText]
	cmp	dword ptr [esp+8],0
	jne	short GotVal2
	mov	esi,[SwitchColors.VMDA_SA_InacCap]
	mov	eax,[SwitchColors.VMDA_SA_Black]
GotVal2:

;;;; This is already set from above
;;;;	    push    eax
;;;;	    mov     eax,esi
;;;;	    VxDCall VDD_Msg_BakColor
;;;;	    pop     eax

	cmp	eax,esi 		; Colors OK?
	jne	short SetFgndOK 	; Yes
	mov	eax,[SwitchColors.VMDA_SA_White]
	cmp	eax,esi 		; Colors OK?
	jne	short SetFgndOK 	; Yes
	mov	eax,[SwitchColors.VMDA_SA_Black]
SetFgndOK:

	VxDCall VDD_Msg_ForColor

	pop	ecx
	pop	edx
	mov	eax,[CurrTargLine]
	mov	esi,offset32 PaintingCaption

	VxdCall VDD_Msg_TextOut

SkipCap3:
	pop	eax
	leave
	ret

EndProc PaintCaption


;
; This is the call back from the original SHELL_Event call we did
;   to start the switcher event processing
;
BeginProc FinishSwitcher

	pushfd				; Save carry flag

	SH_AT_queue_out "SHELL_ALTTAB_ESC FinishSwitcher"

	mov	ecx, Block_Svc_Ints
	VMMCall Begin_Critical_Section
    ;
    ; Undo the boost we gave SYS VM to finish if needed
    ;
	btr	[GlobalBoostFlags],SE_WP_SwitcherBoostBit
	jnc	short SkipSYSBoostUndo

	VMMCall Get_SYS_VM_Handle

	mov	eax,Low_Pri_Device_Boost * 2
	neg	eax

	VMMCall Adjust_Exec_Priority

SkipSYSBoostUndo:
    ;
    ; Cancel the priority VM event if it is out (odd)
    ;
	testmem [SwitcherFlags],SH_SS_F_SwitcherInProg
	jz	short Skipx1
	testmem [SwitcherFlags],SH_SS_F_PriEvent
	jnz	short Skipx1

	debug_out "priority VM event is out FinishSwitcher???"

	xor	esi,esi
	xchg	esi,[SwitcherPriEventHnd]
	or	esi,esi
	jz	short Skipx1

	VMMCall Cancel_Priority_VM_Event

Skipx1:
    ;
    ; End message mode if it is due to us
    ;
	testmem [SwitcherFlags],SH_SS_F_SwitcherInProg
	jz	short NoMsgRest2
	cmp	[InMessageMode],0
	jz	short NoMsgRest2
	mov	ebx,[SwitcherScreenVMHand]

	mov	eax,End_Message_Mode
	VMMcall System_Control

	mov	[InMessageMode],0
NoMsgRest2:
	popfd
	jnc	short SwDoneOK		; jmp if OK

	VxdCall VSD_Bell

	debug_out "PostMessage failed or cancel times out FinishSwitcher"

ToSwitcher:
    ;
    ; There is a little "hole" here associated with cancel. Some VM
    ;	may have gone into DOS critical section associated with an
    ;	INT 24. In this case the device critical setfocus associated
    ;	with the INT 24 has ALREADY OCCURED. We DO NOT want to undo
    ;	that focus setting by taking the focus away from the VM
    ;	which is in INT 24 state.
    ;
	mov	ebx,[SwitcherScreenVMHand]

	VxdCall DOSMGR_Get_DOS_Crit_Status

	jz	short ToWindows2		; Our set focus is OK to do
	jmp	short NoExecFoc 		; Skip our setfocus

SwDoneOK:
	testmem [SwitcherFlags], SH_SS_F_SWCancelPend
	jnz	short ToSwitcher

	VMMCall Get_SYS_VM_Handle

	cmp	[SwitcherLastWhnd],0FFFFFFFFh	; Cancel?
	jz	short ToWindows2		; Yes
	cmp	[SwitcherLastVM],0FFFFFFFFh	; To Windows App?
	jz	short ToWindows2		; Yes
	mov	ebx,[SwitcherLastVM]
    ;
    ; If the VM is Windowed we DO NOT want to setfocus here.
    ;
    ;	o Winoldap has already done the appropriate thing
    ;	     In particular, if the VM is selecting, it isn't SUPPOSED
    ;	     to have the focus.
    ;
	mov	eax,[SH_CB_Offset]
	testmem [ebx.eax.SH_CB_VMDesc.VD_Flags],VD_F_Window
	jnz	short NoExecFoc
ToWindows2:
	mov	eax,1				; Set execution focus too

	SH_AT_queue_out "Finish Switcher set focus (execution) #EBX",eax,ebx

	call	VMDA_Set_Focus_Internal

NoExecFoc:
    ;
    ; Flush out the key queue
    ;
	SH_AT_queue_out "Finish Switcher flushing SwitcherList queue"

	mov	esi,[SwitcherList]
	or	esi,esi
	jz	short FlshDn
FlushQueue:

	VMMCall List_Remove_First

	jz	short FlshDn

	VMMCall List_Deallocate

	jmp	short FlushQueue

FlshDn:
	ClrFlag [SwitcherFlags],(SH_SS_F_PriEvent+SH_SS_F_SwitcherInProg+SH_SS_F_Busy+SH_SS_F_SWCancelPend+SH_SS_F_FocusWrng)

	VMMCall End_Critical_Section

	ret

EndProc FinishSwitcher

;******************************************************************************
;
;   Shell_ALTSPC_ENT
;
;   DESCRIPTION:
;	Call back proceedure for ALT-SPACE and ALT-ENTER Hot keys
;
;   ENTRY:
;	EBX is hot key handle
;	EDX = Ref data 0 for ALT-SPACE, 1 for ALT-ENTER
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;	None
;
;   USES:
;	All but Segs,EBP
;
;==============================================================================

BeginProc Shell_ALTSPC_ENT, PUBLIC

	push	ebx			; Save hot key handle
	push	ecx			; And shift state

	VxdCall VKD_Get_Kbd_Owner

	Assert_VM_Handle ebx

	trace_out "SHELL_ALTSPC_ENT to VM #EBX, Delay #EDI mSec flg/scan #AX"

	VMMCall Test_SYS_VM_Handle

IFDEF DEBUG
	jne	short SENTD10
	debug_out "Got SHELL_ALTSPC_ENT on SYS VM"
SENTD10:
ENDIF
	je	short SENTDoneP
	testmem [All_VM_Excl_Flg],VMStat_Exclusive
	jnz	short EXVM_Err
	mov	esi,[SH_CB_Offset]
	testmem [ebx.esi.SH_CB_VMDesc.VD_Flags],VD_F_Window
	jz	short ASPCFullScn

	VMMCall Get_SYS_VM_Handle

	pop	ecx
	pop	eax

	VxdCall VKD_Reflect_Hot_Key

	jmp	short SENTDone

ASPCFullScn:
	mov	eax,VDA_HK_ALTSPACE + SE_WP_SetFocusBoost
	or	edx,edx
	jz	short SENTGot
	mov	eax,VDA_HK_ALTENTER + SE_WP_SetFocusBoost
SENTGot:
	mov	ecx,VDA_Hot_Key
	mov	esi,offset32 Std_HotKeyFailCB
	xor	edx,edx

	VxdCall SHELL_Event

	jnc	short SENTDoneP

	VxdCall VSD_Bell

	debug_out "Got error trying to place SHELL_ALTSPC_ENT event"

SENTDoneP:
	add	esp,4*2
SENTDone:
	ret

EXVM_Err:
	xor	edi,edi
	mov	ecx,offset32 CantALT_SPACE_Msg
	or	edx,edx
	jz	short DoMsg
	mov	ecx,offset32 CantALT_ENTER_Msg
DoMsg:
	mov	eax,MB_OK + MB_ASAP + MB_ICONEXCLAMATION
	xor	esi,esi

	VxdCall Shell_Message

	jmp	short SENTDoneP

EndProc Shell_ALTSPC_ENT

BeginProc Std_HotKeyFailCB

	jnc	short NoBeep

	debug_out "Postmessage for Hot Key failed SHELL"

	VxdCall VSD_Bell

NoBeep:
	ret

EndProc Std_HotKeyFailCB

;******************************************************************************
;
;   Shell_PRTSCN
;
;   DESCRIPTION:
;	Call back proceedure for ALT-PRTSCN and PRTSCN Hot keys
;
;   ENTRY:
;	EBX is hot key handle
;	EDX = Ref data not used
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;	None
;
;   USES:
;	All but Segs,EBP
;
;==============================================================================

BeginProc Shell_PRTSCN, PUBLIC

	push	ebx			; Save hot key handle
	push	ecx			; And shift state

	VxdCall VKD_Get_Kbd_Owner

	Assert_VM_Handle ebx

	trace_out "SHELL_PRTSCN to VM #EBX, Delay #EDI mSec flg/scan #AX"

	VMMCall Test_SYS_VM_Handle

IFDEF DEBUG
	jne	short SPRTD10
	debug_out "Got SHELL_PRTSCN on SYS VM"
SPRTD10:
ENDIF
	je	short SPRTDoneP
	mov	esi,[SH_CB_Offset]
	testmem [ebx.esi.SH_CB_VMDesc.VD_Flags],VD_F_Window
	jz	short SPRTDoFS
    ;
    ; PrtSc hot keys to a Windowed VM, Reflect into Windows. NOTE that
    ;	problems with BOOST do not exist since VM is Windowed.
    ;
	VMMCall Get_SYS_VM_Handle

	pop	ecx			; Shift state
	pop	eax			; Hot key handle

	VxdCall VKD_Reflect_Hot_Key

	jmp	short SPRTDone

SPRTDoFS:
	call	[VDD_Grab_Addr]
SPRTDoneP:
	add	esp,2*4 		; Discard saved Hot key handle and shift
SPRTDone:
	ret

EndProc Shell_PRTSCN

;******************************************************************************
;
;   Shell_HotKey
;
;   DESCRIPTION:
;	Call back proceedure for directed VM hot keys
;
;   ENTRY:
;	EBX is hot key handle
;	EDX = Ref data = VM Handle of VM to hot key to
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;	None
;
;   USES:
;	All but Segs,EBP
;
;==============================================================================

BeginProc Shell_HotKey, PUBLIC

	VxdCall VKD_Get_Kbd_Owner

	trace_out "SHELL_HotKey to VM #EDX, Delay #EDI mSec flg/scan #AX"

	cmp	ebx,edx
	je	short SHKDone

	VMMCall Test_SYS_VM_Handle

IFDEF DEBUG
	jne	short SHKD10
	debug_out "Got Shell_HotKey on SYS VM"
SHKD10:
ENDIF
	je	short SHKDoneBeep

	Assert_VM_Handle edx

	mov	ebx,edx 		; Message goes to target VM
	mov	eax,VDA_HK_DIRVM + SE_WP_SetFocusBoost
	mov	ecx,VDA_Hot_Key
	mov	esi,offset32 Std_HotKeyFailCB
	xor	edx,edx

	VxdCall SHELL_Event

	jnc	short SHKDone

	VxdCall VSD_Bell

	debug_out "Got error trying to place SHELL_HotKey event"

SHKDone:
	ret

SHKDoneBeep:

	VxdCall VSD_Bell

	jmp	short SHKDone

EndProc Shell_HotKey

;******************************************************************************
;
;   Shell_SYSVMHotKey
;
;   DESCRIPTION:
;	Call back proceedure for directed hot keys of Windows apps
;
;   ENTRY:
;	EBX is hot key handle
;	EDX = Ref data = VM Handle of VM to hot key to
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;	None
;
;   USES:
;	All but Segs,EBP
;
;==============================================================================

BeginProc Shell_SYSVMHotKey, PUBLIC

	push	ebx			; Save hot key handle
	push	ecx			; And shift state

	VxdCall VKD_Get_Kbd_Owner

	Assert_VM_Handle ebx

	trace_out "SHELL_SYSVMHotKey from VM #EBX, Delay #EDI mSec flg/scan #AX"

	VMMCall Test_SYS_VM_Handle

IFDEF DEBUG
	jne	short SSVHKD10
	debug_out "Got Shell_SYSVMHotKey on SYS VM"
SSVHKD10:
ENDIF
	je	short SSVHKDonePBeep
    ;
    ; We know this won't block because these hot keys are PriorityNotify.
    ;
	mov	ecx, Block_Svc_Ints
	VMMCall Begin_Critical_Section

	xor	esi,esi 			; No Call back
	xor	edx,edx
	mov	eax,1 + SE_WP_SetFocusBoost	; Context to SYS_VM with setfocus boost
	mov	ecx,VDA_Switch_Context

	VxDCall SHELL_Event

	VMMCall Get_SYS_VM_Handle

	pop	ecx			; Shift state
	pop	eax			; Hot key handle

	SH_AT_queue_out "SHELL_SYSVMHotKey Reflect hot key into SYS VM"

	VxdCall VKD_Reflect_Hot_Key

	mov	eax, Set_Device_Focus
	mov	edx, VKD_Device_ID
	VMMcall System_Control

	VMMCall End_Critical_Section

	jmp	short SSVHKDone

SSVHKDoneP:
	add	esp,2*4 		; Discard saved Hot key handle and shift
SSVHKDone:
	ret

SSVHKDonePBeep:

	VxdCall VSD_Bell

	jmp	short SSVHKDoneP

EndProc Shell_SYSVMHotKey

VxD_CODE_ENDS


	END
