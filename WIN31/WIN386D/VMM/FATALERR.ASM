PAGE 58,132
;******************************************************************************
TITLE FATALERR.ASM - Fatal Error Handler
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1987-1990
;
;   Title:	FATALERR.ASM - Fatal Error Handler
;
;   Version:	2.00
;
;   Date:	01-Jun-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   01-Jun-1988 RAL From STUBS.ASM (Old ErrHndlr by SP)
;   18-Jul-1988 RAL 2.00 Complete rewrite
;   19-Jul-1988 RAL Moved crash code from Init to this file
;   19-Jul-1988 RAL Added stack dump in deubgging version
;   11-Oct-1988 RAL Installs Sys_VM before blowing up
;   09-Nov-1988 RAP added "exit flag" handling
;   09-Mar-1989 RAL Removed stack dump & set VMM_Reenter_Count to 0
;   08-Aug-1989 RAL Fixed fatal error during initialization
;   09-Oct-1989 RAL Switch to system VM correctly and nuke other VMs before
;		    crashing to DOS
;
;==============================================================================

	.386p

;******************************************************************************
;			I N C L U D E	F I L E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc


;******************************************************************************
;			E X T E R N A L   R E F E R E N C E S
;******************************************************************************

VMM_CODE_SEG

	EXTRN	VMM_Crash_Exit:NEAR
	EXTRN	Return_To_RM:NEAR
	EXTRN	Remove_VM_From_Queue:NEAR
	EXTRN	Directed_Yield:NEAR

IFDEF DEBUG
	EXTRN	Show_VM_Debug_Info:NEAR
ENDIF

VMM_CODE_ENDS


VMM_DATA_SEG

	EXTRN	loaderData:DWORD
	EXTRN	VMM_PD_Base:DWORD
	EXTRN	Debug_Installed:BYTE
	EXTRN	TSSstart:DWORD
	EXTRN	VMM_Reenter_Count:WORD
	EXTRN	MMgrInited:byte 	; = 4 if MMGR has finished INIT
	EXTRN	GC_Owner:DWORD
	EXTRN	GC_Claim_Count:DWORD
	EXTRN	Default_Error_Msg:BYTE
	EXTRN	Crit_Init_Flg:BYTE

VMM_DATA_ENDS



;******************************************************************************

VMM_DATA_SEG

FE_Msg_Ptr	dd	0
FE_Entry_Count	db	0


VMM_DATA_ENDS



VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   Fatal_Memory_Error
;
;   DESCRIPTION:
;	This routine calls the Fatal_Error_Handler with exit flags equal to
;	zero and the message "Not Enough Memory to Run Windows/386".  It
;	should be called during intialization if there is not enough memory
;	to initialize.
;
;   WARNING WARNING DANGER DANGER! This can be called by _InitializeMemoryManger
;	This means ANYTHING and EVERYTHING is invalid BE CAREFUL ABOUT
;	ASSUMPTIONS IN HERE.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Does not return
;
;   USES:
;	All registers
;
;==============================================================================
EndDoc

BeginProc Fatal_Memory_Error, Async_Service

	mov	esi, OFFSET32 Insuff_Mem_Error_Msg
	xor	eax, eax			; no exit flags
	VMMjmp	Fatal_Error_Handler

EndProc Fatal_Memory_Error


BeginDoc
;******************************************************************************
;
;   Fatal_Error_Handler
;
;   DESCRIPTION:
;	This service is called (or jumped to) when a fatal error is
;	detected.  It returns to real mode and, optionally, prints out
;	an error message.  You can hang the computer by selecting the
;	"EF_Hang_On_Exit" flag (defined in VMM.INC)
;
;	All of the devices that have been initialized are informed about the
;	exit before returning to real mode.
;
;	The "Fatal_Error" macro supplied in VMM.INC is a convienient way
;	of calling this service.  Examples:
;
;	    Fatal_Error 		    ; This exits with no error message
;	    Fatal_Error OFFSET32 My_Err_Msg ; Exits and prints error message
;
;   WARNING WARNING DANGER DANGER! This can be called by _InitializeMemoryManger
;	This means ANYTHING and EVERYTHING is invalid BE CAREFUL ABOUT
;	ASSUMPTIONS IN HERE.
;
;   ENTRY:
;	ESI = Ptr ASCIIZ string to display (0 if none)
;	EAX = Exit flags to send to the loader (real mode exit code)
;	      Bit 0 = 1 - Hang system on exit to real mode
;	      Others undefined and must be 0
;
;   EXIT:
;	Does not return
;
;   USES:
;	All registers
;
;==============================================================================
EndDoc

BeginProc Fatal_Error_Handler, Async_Service

	cmp	[FE_Msg_Ptr], 0
	jne	SHORT FEH_Have_Error_Text
    ;
    ; NOTE be VERY CAREFUL when you make changes to the following 3 lines.
    ;	Some bits in Exit_Flags belong to the loader and this code better
    ;	not stomp on them, see loader.inc.
    ;
	mov	edi, [loaderData]		; EDI -> Loader data struc
	and	al, EF_Hang			; Mask to bit we diddle
	Begin_Touch_1st_Meg
	or	byte ptr [edi.Exit_Flags], al	; Save exit flag
	End_Touch_1st_Meg

	test	esi, esi
	jz	SHORT FEH_Default_Msg
	mov	[FE_Msg_Ptr], esi
	jmp	SHORT FEH_Have_Error_Text

FEH_Default_Msg:
	mov	[FE_Msg_Ptr], OFFSET32 Default_Error_Msg

FEH_Have_Error_Text:
	mov	[VMM_Reenter_Count], 0		; Make it look like not reenter

	mov	ecx, eax			; save exit flags
	cmp	[MMgrInited],4			; From MMGR init?
	jb	SHORT FEH_In_Sys_VM		; Yes, is "SYS VM"
	mov	ebx, [Sys_VM_Handle]
	cmp	ebx, [Cur_VM_Handle]
	je	SHORT FEH_In_Sys_VM

;
;   Force the System_VM to be "installed"
;
;   THIS CODE IS REALLY DISGUSTING!  IT MAKES ASSUMPTIONS ABOUT THE STACK
;   FRAME PUSHED BY DIRECTED_YIELD IN THE SCHEDULER.
;
	mov	eax, [ebx.CB_Stack_Pointer]	; Remember the stack for this VM
	mov	DWORD PTR [eax+8], OFFSET32 @Fatal_Error_Handler

	mov	eax, Reserved_High_Boost+Time_Critical_Boost
	VMMcall Adjust_Exec_Priority		; May switch now!
						; Well, must be blocked!
	mov	eax, [ebx.CB_Semaphore]
	test	eax, eax			; Q: Is VM blocked on semaphore?
	jz	SHORT FEH_Install_VM		;    N: WIERD!	Hit with hammer!
	VMMcall Signal_Semaphore		;    Y: Should do it!
						;	Or else this will...
FEH_Install_VM:
	jmp	Directed_Yield

FEH_In_Sys_VM:
	cli


	mov	[GC_Owner], ebx 		; Force the system VM to look
	mov	[GC_Claim_Count], 100000	; like it owns the crit section

	cmp	[MMgrInited],4			; From MMGR init?
	jb	SHORT SkipBPSet 		; Yes SYS_VM Handle INVALID

	mov	ebp, [ebx.CB_Client_Pointer]

SkipBPSet:
	inc	[FE_Entry_Count]		; Inc re-entrancy semaphore
	cmp	[FE_Entry_Count], 1		; Q: First fatal error
	jne	VMM_Crash_Exit			;    N: Try to blow up NOW!
						;    Y: Put error message in
	call	Copy_Error_Message		;	loader buffer


IFDEF DEBUG
	pushad
	mov	esi, [FE_Msg_Ptr]		; ESI -> Message text
	test	esi, esi			; Q: Any error message?
	jz	SHORT FEH_Dont_Out_Error
	VMMcall Out_Debug_String		; Display the error string
FEH_Dont_Out_Error:
	mov	al, 7
	VMMcall Out_Debug_Chr			; BEEP!
	mov	al, 13
	VMMcall Out_Debug_Chr			; CR
	mov	al, 10
	VMMcall Out_Debug_Chr			; LF
	popad
	call	Show_VM_Debug_Info		; Try to display this info
ENDIF
	cmp	[Crit_Init_Flg],0		; Got through SYS_Critical_Init?
	je	short FEH_Break 		; No, skip this stuff
						;   DO NOT ENABLE INTS!!!!
	sti					; Try for a "normal" crash

	mov	ebx, [Sys_VM_Handle]
FEH_Nuke_Loop:
	VMMcall Get_Next_VM_Handle
	cmp	ebx, [Sys_VM_Handle]
	je	SHORT FEH_Break
	VMMcall Nuke_VM
	jmp	FEH_Nuke_Loop

FEH_Break:
	cmp	[Debug_Installed], FALSE	; Q: Is the debugger installed?
	je	VMM_Crash_Exit			;    N: Don't do Int 1!
	int	1				;    Y: Break even in retail
	jmp	VMM_Crash_Exit

EndProc Fatal_Error_Handler


;******************************************************************************
;
;   Copy_Error_Message
;
;   DESCRIPTION:
;
;   ENTRY:
;	[FE_Msg_Ptr] -> Error message text
;
;   EXIT:
;	Message has been copied to loader data structure so on exit to real
;	mode it will be displayed.
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Copy_Error_Message

	Begin_Touch_1st_Meg

	mov	esi, [FE_Msg_Ptr]		; ESI -> Message text
	test	esi, esi			; Q: Any message to copy
	jz	SHORT CEM_No_Msg		;    N: Do nothing
						;    Y: Copy it to loader data
	pushad

	mov	ecx, Exit_Err_Msg_Len		; Max message length
	mov	edi, [loaderData]		; EDI -> Loader data struc
	lea	edi, [edi.Error_Msg]		; EDI -> Error msg buffer
	cld					; Forward copy
CEM_Loop:
	lodsb					; Read the byte
	stosb					; Copy the byte
	test	al, al				; Q: End of string?
	jz	SHORT CEM_Exit			;    Y: Done
	loopd	CEM_Loop			;    N: Copy up to max len
CEM_Exit:
	popad					; Message copied

CEM_No_Msg:
	End_Touch_1st_Meg

	ret

EndProc Copy_Error_Message


VMM_CODE_ENDS


	END
