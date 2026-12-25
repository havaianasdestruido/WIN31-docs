;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	SHELL include file
;
;   Version:	2.00
;
;   Date:	2-06-89
;
;   Author:	ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   06-Feb-1989 ARR	Original
;
;==============================================================================


IFDEF DEBUG
;
;Bits of SH_D_QFlag
;
SH_DQ_AltTab	EQU	00000001b
SH_DQ_AltTabBit EQU	0
SH_DQ_SwAst	EQU	00000010b
SH_DQ_SwAstBit	EQU	1
SH_DQ_UserB	EQU	00000100b
SH_DQ_UserBBit	EQU	2
SH_DQ_Evnt	EQU	00001000b
SH_DQ_EvntBit	EQU	3
ENDIF

SH_AT_Queue_Out MACRO S, V1, V2
	LOCAL	NoQueue
IFDEF DEBUG
VxD_DATA_SEG
IFNDEF SH_D_QFlag
Extrn SH_D_QFlag:byte
ENDIF
VxD_DATA_ENDS
	pushfd
	testmem [SH_D_QFlag],SH_DQ_AltTab
	jz	short NoQueue
  IFNB <V2>
	queue_out	S, V1, V2
  ELSE
    IFNB <V1>
	queue_out	S, V1
    ELSE
	queue_out	S
    ENDIF
  ENDIF
ENDIF
NoQueue:
IFDEF DEBUG
	popfd
ENDIF
	ENDM

SH_SA_Queue_Out MACRO S, V1, V2
	LOCAL	NoQueue
IFDEF DEBUG
VxD_DATA_SEG
IFNDEF SH_D_QFlag
Extrn SH_D_QFlag:byte
ENDIF
VxD_DATA_ENDS
	pushfd
	testmem [SH_D_QFlag],SH_DQ_SwAst
	jz	short NoQueue
  IFNB <V2>
	queue_out	S, V1, V2
  ELSE
    IFNB <V1>
	queue_out	S, V1
    ELSE
	queue_out	S
    ENDIF
  ENDIF
ENDIF
NoQueue:
IFDEF DEBUG
	popfd
ENDIF
	ENDM

SH_UB_Queue_Out MACRO S, V1, V2
	LOCAL	NoQueue
IFDEF DEBUG
VxD_DATA_SEG
IFNDEF SH_D_QFlag
Extrn SH_D_QFlag:byte
ENDIF
VxD_DATA_ENDS
	pushfd
	testmem [SH_D_QFlag],SH_DQ_UserB
	jz	short NoQueue
  IFNB <V2>
	queue_out	S, V1, V2
  ELSE
    IFNB <V1>
	queue_out	S, V1
    ELSE
	queue_out	S
    ENDIF
  ENDIF
ENDIF
NoQueue:
IFDEF DEBUG
	popfd
ENDIF
	ENDM

SH_EV_queue_out MACRO S, V1, V2
	LOCAL	NoQueue
IFDEF DEBUG
VxD_DATA_SEG
IFNDEF SH_D_QFlag
Extrn SH_D_QFlag:byte
ENDIF
VxD_DATA_ENDS
	pushfd
	testmem [SH_D_QFlag],SH_DQ_Evnt
	jz	short NoQueue
  IFNB <V2>
	queue_out	S, V1, V2
  ELSE
    IFNB <V1>
	queue_out	S, V1
    ELSE
	queue_out	S
    ENDIF
  ENDIF
ENDIF
NoQueue:
IFDEF DEBUG
	popfd
ENDIF
	ENDM

SHELL_Cur_Version	EQU	030Ah

SWITCHERMAXWAITTIME	EQU	5000	; 5 seconds

SETFOCUSTIMEOUT 	EQU	7000	; 7 seconds

MAXHKYINFOSIZE		EQU	16

;
; VM descriptor structure used to create and modify VM attributes
;
;
VM_Descriptor STRUC
VD_Flags	dd	?		; Flags
VD_Flags2	dd	?		; More Flags
VD_ProgName	df	?		; Pointer to program name
VD_CmdLine	df	?		; Command line ptr
VD_DrivePath	df	?		; Current drive and dir ptr
VD_MaxMem	dw	?		; Maximum VM memory in Kb
VD_MinMem	dw	?		; Minimum VM memory in Kb
VD_FPriority	dw	?		; Priority of process when FOCUS
VD_BPriority	dw	?		; Priority of process when Not FOCUS
VD_MaxEMSMem	dw	?		; Maximum EMS memory in Kb
VD_MinEMSMem	dw	?		; Minimum EMS memory in Kb
VD_MaxXMSMem	dw	?		; Maximum XMS (extended) memory in Kb
VD_MinXMSMem	dw	?		; Minimum XMS (extended) memory in Kb
VD_WindHand	dw	?		; Window handle of VMDOSAPP instance
VD_InstHand	dw	?		; Instance handle of VMDOSAPP instance
VD_Title	db	32 dup (?)	; Title of app
VD_HotKeyBuf	db	MAXHKYINFOSIZE dup (?) ; Buffer for Hot key spec
VM_Descriptor ENDS

VD_VMSize	equ	DWORD PTR VD_MaxMem

;
; Masks and bit numbers for VD_Flags
;
IF2
    IFNDEF  V86INC
    .erre VD_F_ExclusiveBit    EQ VMStat_Exclusive_Bit
    .erre VD_F_BackgroundBit   EQ VMStat_Background_Bit
    ENDIF
ENDIF

VD_F_Exclusive	     equ 00000000000000000000000000000001B
VD_F_ExclusiveBit    equ 0		; This bit indicates that when the VM
					;  has the focus it has Exclusive use
					;  of the CPU.
VD_F_Background      equ 00000000000000000000000000000010B
VD_F_BackgroundBit   equ 1		; This bit indicates that when the VM
					;  does not have the focus it continues
					;  to get CPU time. If this bit is clear
					;  the VM is effectively suspended
					;  unless it has the input focus.
VD_F_Window	     equ 00000000000000000000000000000100B
VD_F_WindowBit	     equ 2		; This bit indicates that the VM
					;  runs in a window.
					;  If the bit is clear the VM is a
					;  full screen VM.

VD_F_Suspended	     equ 00000000000000000000000000010000B
VD_F_SuspendedBit    equ 4		; != 0 if app suspended by VMDOSAPP
VD_F_ALTTABdis	     equ 00000000000000000000000000100000b
VD_F_ALTTABdisBit    equ 5		; This bit indicates that the Standard
					;  ALT-TAB Hot key is disabled for
					;  this VM.
VD_F_ALTESCdis	     equ 00000000000000000000000001000000b
VD_F_ALTESCdisBit    equ 6		; This bit indicates that the Standard
					;  ALT-ESC Hot key is disabled for
					;  this VM.
VD_F_ALTSPACEdis     equ 00000000000000000000000010000000b
VD_F_ALTSPACEdisBit  equ 7		; This bit indicates that the Standard
					;  ALT-SPACE Hot key is disabled for
					;  this VM.
VD_F_ALTENTERdis     equ 00000000000000000000000100000000b
VD_F_ALTENTERdisBit  equ 8		; This bit indicates that the Standard
					;  ALT-ENTER Hot key is disabled for
					;  this VM.
VD_F_ALTPRTSCdis     equ 00000000000000000000001000000000b
VD_F_ALTPRTSCdisBit  equ 9		; This bit indicates that the Standard
					;  ALT-PRTSC Hot key is disabled for
					;  this VM.
VD_F_PRTSCdis	     equ 00000000000000000000010000000000b
VD_F_PRTSCdisBit     equ 10		; This bit indicates that the Standard
					;  PRTSC Hot key is disabled for
					;  this VM.
VD_F_CTRLESCdis      equ 00000000000000000000100000000000b
VD_F_CTRLESCdisBit   equ 11		; This bit indicates that the Standard
					;  CTRL-ESC Hot key is disabled for
					;  this VM.
VD_F_PollingDetect   equ 00000000000000000001000000000000b
VD_F_PollingDetectBit equ 12		; This bit indicates that the polling
					;  detection is allowed for this VM
VD_F_NoHMA	     equ 00000000000000000010000000000000b
VD_F_NoHMABit	     equ 13		; This bit indicates that access to
					;  the XMS HMA is disallowed in
					;  this VM.
VD_F_HasHotKey	     equ 00000000000000000100000000000000b
VD_F_HasHotKeyBit    equ 14		; This bit indicates that this app
					;  has specified a hot key in
					;  this VM.
VD_F_EMS_Is_Lock     equ 00000000000000001000000000000000b
VD_F_EMS_Is_LockBit  equ 15		; This bit indicates that XMS memory
					;  should be locked in this VM.
VD_F_XMS_Is_Lock     equ 00000000000000010000000000000000b
VD_F_XMS_Is_LockBit  equ 16		; This bit indicates that EMS memory
					;  should be locked in this VM.
VD_F_INT16Paste      equ 00000000000000100000000000000000b
VD_F_INT16PasteBit   equ 17		; Paste via INT 16 is OK

VD_F_VMLocked	     equ 00000000000001000000000000000000b
VD_F_VMLockedBit     equ 18		; VM is to be Always LOCKED.

VD_F_IsBatch	     equ 00000000000010000000000000000000b
VD_F_IsBatchBit      equ 19		; VM is a .BAT file run

VD_F_ExitClose	     equ 01000000000000000000000000000000b
VD_F_ExitCloseBit    equ 30		; VM is to be closed on exit

VD_F_Pasting	     equ 10000000000000000000000000000000b
VD_F_PastingBit      equ 31		; VM is pasting also used for hot key
					;  flag
;
; Following bits are bits for the VDD to interpret in VD_Flags2
;
VD_F2_VDDPrivMask     equ 00000000000000001111111111111111b
VD_F2_VDDPrivMinBit   equ 0
VD_F2_VDDPrivMaxBit   equ 15

;
; These are the bits of VD_Flags which are "exported" to the outside world
;   via the SHELL_GetVMInfo service
;
VD_Flags_Exported     equ (VD_F_Window+VD_F_ALTTABdis+VD_F_ALTESCdis+\
			  VD_F_ALTSPACEdis+VD_F_ALTENTERdis+VD_F_ALTPRTSCdis+\
			  VD_F_PRTSCdis+VD_F_CTRLESCdis+VD_F_PollingDetect+\
			  VD_F_NoHMA+VD_F_HasHotKey+VD_F_EMS_Is_Lock+\
			  VD_F_XMS_Is_Lock+VD_F_INT16Paste+VD_F_VMLocked+\
			  VD_F_ExitClose)

VD_Flags2_Exported    equ 0

;
; Windows shell Control block structure
;
SH_Control_Blk_Struc STRUC

SH_CB_HotKeyHandle	dd	?	    ; Handle of directed VM hot key
SH_CB_DoDestroy 	db	0	    ; Destroy "flag" (counter)
SH_CB_Flags		db	0	    ; flags
SH_CB_Err_Code		db	0	    ; Error code for Exec failure
SH_CB_Exit_Code 	db	?	    ; Exit code
SH_CB_ClipSemHand	dd	0	    ; Clipboard semaphore handle

SH_CB_VMDesc		db	(SIZE VM_Descriptor) DUP (0)

SH_Control_Blk_Struc ENDS

;
; Bits of SH_CB_Flags
;
SH_CB_F_HotKeyProb		equ	00000001B
SH_CB_F_HotKeyProbBit		equ	0
SH_CB_F_ExecErr 		equ	00000010B
SH_CB_F_ExecErrBit		equ	1
SH_CB_F_VMDADest		equ	00000100B
SH_CB_F_VMDADestBit		equ	2
SH_CB_F_One_TSR 		equ	00001000B
SH_CB_F_One_TSRBit		equ	3	; Have seen 1 T&SR and no term
SH_CB_F_And_One_Terminate	equ	00010000B
SH_CB_F_And_One_TerminateBit	equ	4	; T&SR call + ONE terminate
SH_CB_F_Ever_TSR		equ	00100000B
SH_CB_F_Ever_TSRBit		equ	5	; Have seen T&SR call

;
; Bits of User_Busy_Flgs
;
UBF_UserBusy		equ	00000001b
UBF_UserBusyBit 	equ	0
UBF_Flush		equ	00000010b
UBF_FlushBit		equ	1
UBF_I24Wait		equ	00000100b
UBF_I24WaitBit		equ	2

;
; Bits of SwitcherFlags
;
SH_SS_F_Busy			equ	00000001B
SH_SS_F_BusyBit 		equ	0	; Switcher routine is BUSY
SH_SS_F_PriEvent		equ	00000010B
SH_SS_F_PriEventBit		equ	1	; Priority Event has occured
SH_SS_F_SwitcherInProg		equ	00000100B
SH_SS_F_SwitcherInProgBit	equ	2	; Switcher is in progress
SH_SS_F_FirstSwitcher		equ	00001000B
SH_SS_F_FirstSwitcherBit	equ	3	; Waiting for paint of first
						;  ALT-TAB screen
SH_SS_F_SWCancelPend		equ	00010000B
SH_SS_F_SWCancelPendBit 	equ	4	; Waiting for completion of
						;  switcher cancel
SH_SS_F_FocusWrng		equ	00100000B
SH_SS_F_FocusWrngBit		equ	5	; Focus shifted unexpectadly

SwitcherStruc	STRUC
SSVMHand	dd	?
SSHKHand	dd	?
SSHKSHState	dd	?
SSHKTimOut	dd	?
SSHKScan	db	?
SSHKFlag	db	?
		db	?
		db	?
SwitcherStruc	ENDS

;
; Structure used on Event call backs
;
EventIDStructure STRUC
EventIDCallBack 	dd	?
EventIDRefData		dd	?
EventIDVMHand		dd	?
EventIDWindHand 	dd	?
EventIDwParam		dd	?
EventIDMsgNum		dd	?
EventIDLink		dd	?	; Link if event is put on wait queue
					;   because USER is busy now.
EventIDStructure ENDS



;
; Structure used for VMDOSAPP communication on Message events
;
MessgStructure STRUC
MessgTextPtr		dd	?
MessgCapPtr		dd	?
MessgBoxFlags		dd	?
MessgFlags		dd	?
MessgCallBk		dd	?
MessgRefData		dd	?
MessgVMHand		dd	?
MessgPrivFlags		dd	?
MessgStructure ENDS

;
; Bits of MessgPrivFlags
;
MSF_HasBoost		EQU	00000000000000000000000000000001B
MSF_HasBoostBit 	EQU	0


;
; Structure used for VMDOSAPP communication on Contention events
;
ContentionStruc STRUC
ContenDevName	db	8 DUP (?)
ContenOwnVMHnd	dd	?
ContenVMHnd	dd	?
CallFramePtr	dd	?
ContentionStruc ENDS

;
; Structure used for VMDOSAPP communication on Clipboard events
;
ClipEventStruc STRUC
ClipEVMHand		dd	?
ClipClient_AX		dw	?
ClipClient_BX		dw	?
ClipClient_CX		dw	?
ClipClient_DX		dw	?
ClipClient_SI		dw	?
ClipClient_DI		dw	?
ClipClient_BP		dw	?
ClipClient_ES		dw	?
ClipClient_DS		dw	?
ClipEventStruc ENDS

ClipClient_AL		equ	(byte ptr ClipClient_AX)
ClipClient_AH		equ	(byte ptr ClipClient_AX + 1)

;
; Structure used for VMDOSAPP communication on Terminate/Crash events
;
TermStruc STRUC
    TermVMHnd	    dd	    ?
    TermErrCd	    dd	    ?
    TermErrCdRef    dd	    ?
    TermExitCode    dd	    ?	; See VMDA.INC
TermStruc ENDS

;
; If the high word of TermErrCd is non-zero, this is an extended error
;
;  For VDAE_InsMemDev and VDAE_DevNuke the error ref data points to
;	the 8 character device name.
;
VDAE_PrivInst		equ	00010001h	; Privledged instruction
VDAE_InvalInst		equ	00010002h	; Invalid instruction
VDAE_InvalPgFlt 	equ	00010003h	; Invalid page fault
VDAE_InvalGpFlt 	equ	00010004h	; Invalid GP fault
VDAE_InvalFlt		equ	00010005h	; Invalid fault, not any of abv
VDAE_UserNuke		equ	00010006h	; User requested NUKE of running
						;    VM
VDAE_DevNuke		equ	00010007h	; Device specific problem
VDAE_DevNukeHdwr	equ	00010008h	; Device specific prob, HW prgm
VDAE_NukeNoMsg		equ	00010009h	; Supress WINOA message
VDAE_OkNukeMask 	equ	80000000h	; "Good" nuke bit


VDAE_InsMemV86		equ	00020001h	; base V86 mem	   - V86MMGR
VDAE_InsV86Space	equ	00020002h	; Kb Req too large - V86MMGR
VDAE_InsMemXMS		equ	00020003h	; XMS Kb Req	   - V86MMGR
VDAE_InsMemEMS		equ	00020004h	; EMS Kb Req	   - V86MMGR
VDAE_InsMemV86Hi	equ	00020005h	; Hi DOS V86 mem   - DOSMGR
						;		     V86MMGR
VDAE_InsMemVid		equ	00020006h	; Base Video mem   - VDD
VDAE_InsMemVM		equ	00020007h	; Base VM mem	   - VMM
						;    CB, Inst Buffer
VDAE_InsMemDev		equ	00020008h	; Couldn't alloc base VM
VDAE_CrtNoMsg		equ	00020009h	; Supress WINOA message
