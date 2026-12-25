PAGE 58,132
;******************************************************************************
TITLE debugtr.asm - Exception Tracing module for debugging Win386
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	debugtr.asm - Exception Tracing module for debugging Win386
;
;   Version:	1.00
;
;   Date:	15-Jun-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   15-Jun-1988 RAP original
;   07-Aug-1988 RAL Added dump control block
;   16-Aug-1988 RAP moved communication start up processing to deblink.asm
;
;==============================================================================

	.386p

;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSys.Inc

IFDEF DEBUG	; THIS ENTIRE FILE IS DEBUGGING ONLY CODE


;==============================================================================
;++++++++++++		    REQUIRED DEFINITIONS	       ++++++++++++++++
;==============================================================================

Log_V86_Ints	  = 1		    ; define to log V86 interrupts during trace
Log_PM_Ints	  = 1		    ; define to log PM interrupts during trace
Log_VMM_Ints	  = 1		    ; define to log VMM interrupts during trace
Interrupts_To_Log = 500 	    ; total # of interrupts to log when tracing
				    ; is turned on

;==============================================================================


Bld_Out MACRO	text1, val, text2
	IF2
	%OUT	&text1 &val &text2
	ENDIF
	ENDm


Bld_Out <Trace buffer built to log>, %Interrupts_To_Log, <interrupts>
IFDEF Log_V86_Ints
Bld_Out <Trace will log Virtual Mode interrupts>
ENDIF
IFDEF Log_PM_Ints
Bld_Out <Trace will log Protected Mode interrupts>
ENDIF
IFDEF Log_VMM_Ints
Bld_Out <Trace will log VMM Reentrant interrupts>
ENDIF

VMM_IDATA_SEG
Debug_Trace_Ini_Flag db "Debug-Trace", 0
VMM_IDATA_ENDS

VMM_CODE_SEG


Extrn V86_Log_Quick_In_Call:near
Extrn V86_Log_Quick_Out_Call:near
Extrn V86_Log_QIn_Hooked_Call:near
Extrn V86_Log_In_Call:near
Extrn V86_Log_Out_Call:near
Extrn PM_Log_In_Call:near
Extrn PM_Log_Out_Call:near
Extrn VMM_Log_In_Call:near
Extrn VMM_Log_Out_Call:near

Extrn Show_VM_Debug_Info:near
Extrn Dump_VM_Stack:near
Extrn Dump_VM_List:near
Extrn Dump_VM_Regs:near
Extrn Dump_VM_Control_Block:near
Extrn Format_Time:near
Extrn Dump_PMode_Stack:near
Extrn MMGR_Debug_Info:near
Extrn Display_Queued_Strings:near
Extrn Dump_Queue_List:near

VMM_CODE_ENDS

VMM_DATA_SEG

EXTRN	TSSstart:DWORD
EXTRN	System_Time:DWORD
EXTRN	Device_List_Head:DWORD
EXTRN	GC_Claim_Count:DWORD
EXTRN	Debug_Installed:BYTE
EXTRN	SA_DEB_Str:BYTE


PUBLIC	ExcepCnt


	ALIGN	4
ExcepCnt	dd  0
LineCnt 	dd  0

LogPatches	label dword
		dd  OFFSET32 V86_Log_Quick_In_Call
		dd  OFFSET32 V86_Log_Quick_Out_Call
		dd  OFFSET32 V86_Log_QIn_Hooked_Call
		dd  OFFSET32 V86_Log_In_Call
		dd  OFFSET32 V86_Log_Out_Call
		dd  OFFSET32 PM_Log_In_Call
		dd  OFFSET32 PM_Log_Out_Call
		dd  OFFSET32 VMM_Log_In_Call
		dd  OFFSET32 VMM_Log_Out_Call
Patches equ ($ - OFFSET LogPatches) / 4


TraceFlag	db  0		    ; 0 = first time through buffer
				    ; 1 = nth time through buffer, so current
				    ;	  state is being written over an older
				    ;	  one

    PUBLIC SA_Debug_On
SA_Debug_On	db	0	    ; Stand alone debug flag

Max_Ins_Size	equ 16


SaveState	STRUC		    ; 88 bytes
    ; copy of Client_Reg_Struc
    Save_EDI	    dd	    ?	    ; Client's EDI
    Save_ESI	    dd	    ?	    ; Client's ESI
    Save_EBP	    dd	    ?	    ; Client's EBP
    currentVM	    dd	    ?	    ; ESP at pushall overwritten with VM handle
    Save_EBX	    dd	    ?	    ; Client's EBX
    Save_EDX	    dd	    ?	    ; Client's EDX
    Save_ECX	    dd	    ?	    ; Client's ECX
    Save_EAX	    dd	    ?	    ; Client's EAX
    count	    dd	    ?	    ; (originally Dword error code, but
				    ;  overwritten with exception #)
    Save_EIP	    dd	    ?	    ; EIP
    Save_CS	    dw	    ?	    ; CS
    VMM_ESP_lo	    dw	    ?	    ;	(padding overwritten)
    Save_EFlags     dd	    ?	    ; EFLAGS
    Save_ESP	    dd	    ?	    ; ESP
    Save_SS	    dw	    ?	    ; SS
    VMM_ESP_hi	    dw	    ?	    ;	(padding overwritten)
    Save_ES	    dw	    ?	    ; ES
    time_lo	    dw	    ?	    ;	(padding overwritten)
    Save_DS	    dw	    ?	    ; DS
    time_hi	    dw	    ?	    ;	(padding overwritten)
    Save_FS	    dw	    ?	    ; FS
    faultNum	    dw	    ?	    ;	(originally padding, but overwritten
				    ;	 with fault # that caused the exception)
    Save_GS	    dw	    ?	    ; GS
    crit_Cnt	    db	    ?	    ;	(originally padding, but overwritten
    rectype	    db	    ?	    ;	 bit flags
				    ;	  76543210
				    ;		||
				    ;		|`- 0 = enter, 1 = exit
				    ;		`-- 0 = VM, 1 = PM
    ; extra state information
    trapIns	    db	Max_Ins_Size DUP (?); a copy of instruction bytes at
				    ;	cs:eip (only kept in exit records)
SaveState	ENDS

RT_Enter      equ   00000000b
RT_Exit       equ   10000000b

RT_Mode_Mask  equ   00000011b
V86_mode      equ   00000000b
P_mode	      equ   00000001b
VMM_mode      equ   00000010b

	ALIGN	4
Trace_Buffer	SaveState Interrupts_To_Log * 2 DUP(<>)
Excep_State	dd  OFFSET32 Trace_Buffer
Buffer_Start	dd  OFFSET32 Trace_Buffer
Buffer_End	dd  OFFSET32 Excep_State


Query_Help	label byte
	db	".VM [#] ------ Displays complete VM status", 13, 10
	db	".VC [#] ------ Displays the current VMs control block", 13, 10
	db	".VH ---------- Displays the current VM handle", 13, 10
	db	".VR [#] ------ Displays the registers of the current VM (Prot mode only)", 13, 10
	db	".VS [#] ------ Displays the current VM's virtual mode stack (Prot mode only)", 13, 10
	db	".VL ---------- Displays a list of all valid VM handles", 13, 10
	db	".T  ---------- Toggles the trace switch", 13, 10
	db	".S  [#] ------ Displays short logged exceptions starting at #, if specified",13,10
	db	".SL [#] ------ Displays long logged exceptions just #, if specified", 13, 10
	db	".LQ ---------- Display queue outs from most recent", 13, 10
	db	".DS ---------- Dumps the protected mode stack with labels", 13, 10
	db	".MH [handle] - Displays Heap information",13,10
	db	".MM [handle] - Displays Memory information", 13, 10
	db	".MV ---------- Displays VM Memory information", 13, 10
	db	".MS PFTaddr -- Display PFT info",13,10
	db	".MF ---------- Display Free List",13,10
	db	".MI ---------- Display Instance data info",13,10
	db	".ML LinAddr -- Display Page table info for given linear address",13,10
	db	".MP PhysAddr - Display ALL Linear addrs that map the given PhysAddr",13,10
	db	".MD ---------- Change debug MONO paging display",13,10
	db	".MO ---------- Set a page out of all present pages",13,10
	db	".VMM --------- Menu VMM state information",13,10
	db	".<dev_name> -- Display device specific info", 13, 10
	db	0

PUBLIC Call_Log_On
Call_Log_On	db  FALSE

VMM_DATA_ENDS

VMM_ICODE_SEG

;******************************************************************************
;
;   Trace_Init
;
;   DESCRIPTION:
;	Initialize trace data, and patch hooking instructions in VMtrap
;
;   ENTRY:
;	Nothing
;
;   EXIT:
;	Nothing
;
;   USES:
;	Nothing
;
;==============================================================================

BeginProc Trace_Init, PUBLIC

	pushad

	call	Stop_Tracing

	; replace bypass "ret" instructions in logging routines with NOP's
	mov	edi, OFFSET32 Log_Client_State
	mov	byte ptr [edi], 90h
	mov	edi, OFFSET32 Log_VMM_State
	mov	byte ptr [edi], 90h

IF 0
	; check WIN.INI for "Debug-Trace=on/off"
	xor	esi, esi
	mov	edi, OFFSET32 Debug_Trace_Ini_Flag
	xor	eax, eax
	VMMcall Get_Profile_Boolean
	test	eax, eax
	jz	SHORT TI_Exit

	call	Start_Tracing

TI_Exit:
ENDIF

	popad
	ret

EndProc Trace_Init

;******************************************************************************
;
;   StandAloneDebugInit
;
;   DESCRIPTION:
;	This proceedure enables stand alone debug if set and turns on
;	tracing at startup if it is enabled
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

BeginProc    StandAloneDebugInit, PUBLIC

	cmp	[Debug_Installed], 1		;Q: debugger installed?
	je	short SkipStandAlone2		;   Y: skip this
	pushad
	xor	eax, eax			; default is OFF
	xor	esi, esi			; Look in Win386 section
	mov	edi, OFFSET32 SA_DEB_Str	; Look for this string
	VMMcall Get_Profile_Boolean		; Search for the entry
	test	eax, eax			; Q: Is feature enabled
	jz	SHORT SkipStandAlone2p		;    N:
	inc	[SA_Debug_On]			; Flag that stand alone debug
						;    is enabled
	trace_out "****************** STAND ALONE DEBUG IS ENABLED ******************"
	call	Start_Tracing			; and start tracing
SkipStandAlone2p:
	popad
SkipStandAlone2:
	ret

EndProc       StandAloneDebugInit


VMM_ICODE_ENDS


VMM_CODE_SEG

;******************************************************************************
;
;   StandAloneDebugDump
;
;   DESCRIPTION:
;	This proceedure provides a way to look at most of the WIN386
;	debug information without the debugger loaded. CALL this
;	in an appropriate place such as invalid fault handlers.
;
;   ENTRY:
;	EBP -> client frame
;	EBX = VM Handle
;
;   EXIT:
;	None
;
;   USES:
;	None
;
;==============================================================================

BeginProc	StandAloneDebugDumpPause, PUBLIC
	pushfd
	cmp	[Debug_Installed], 1	;Q: debugger installed?
	je	SkipStandAlone1 	;   Y: skip this
	cmp	[SA_Debug_On],0 	;Q: feature enabled?
	je	SkipStandAlone1 	;   N: skip this

	pushad
	call	Stop_Tracing

	trace_out "StandAloneDebugDumpPause before start"
	VMMcall In_Debug_Chr

	popad
	jmp	short PauseEnter

EndProc       StandAloneDebugDumpPause

BeginProc	StandAloneDebugDump, PUBLIC

	pushfd
	cmp	[Debug_Installed], 1	;Q: debugger installed?
	je	SkipStandAlone1 	;   Y: skip this
	cmp	[SA_Debug_On],0 	;Q: feature enabled?
	je	SkipStandAlone1 	;   N: skip this

	pushad
	call	Stop_Tracing
	popad
PauseEnter:
	pushad

	trace_out "***************************************************************"
	trace_out "***************************************************************"
	trace_out "****                                                       ****"
	trace_out "****                StandAloneDebugDump                    ****"
	trace_out "****                                                       ****"
	trace_out "****   Slow and steady wins this race! YOU GET ONE PASS    ****"
	trace_out "****   THROUGH THIS INFORMATION ONLY! So you had better    ****"
	trace_out "****   look at the right stuff and not forget things.      ****"
	trace_out "****   Have your pencil and paper ready so you can write   ****"
	trace_out "****   stuff down. LOOK CAREFULLY at each and every        ****"
	trace_out "****   screen so that you do not miss things!              ****"
	trace_out "****                                                       ****"
	trace_out "****   DO NOT INJURE YOUR BRAIN BY BEING A BOZO!!!!!!!!    ****"
	trace_out "****                                                       ****"
	trace_out "***************************************************************"
	trace_out "***************************************************************"
	VMMcall In_Debug_Chr

	mov	ecx,[SYS_VM_Handle]
	trace_out "StandAloneDebugDump VM = #EBX, SYS VM = #ECX"

	movzx	eax,[ebp.Client_CS]
	mov	edx,[ebp.Client_EIP]
	trace_out "Client CS:EIP = #AX:#EDX -> ",NO_EOL
	shl	eax, 4
	add	edx, eax
	mov	ecx, 12
CodBytes:
	mov	al,byte ptr [edx]
	trace_out "#AL ",NO_EOL
	inc	edx
	loop	CodBytes
	trace_out " "

	trace_out "StandAloneDebugDump Paused after code bytes .vm next"
	VMMcall In_Debug_Chr

	call	Show_VM_Debug_Info

	trace_out "StandAloneDebugDump Paused after .vm, .vl next"
	VMMcall In_Debug_Chr

	call	Dump_VM_List

	trace_out "StandAloneDebugDump Paused after .vl, V86 ints next"
	VMMcall In_Debug_Chr

	xor	edx,edx
	trace_out "V86 INT Vectors"

	mov	ecx,256/4
IntVects2:
	push	ecx
	mov	eax,edx
	shr	eax,2
	trace_out "  #AX: ",NO_EOL
	mov	ecx, 4
IntVects1:
	mov	eax,dword ptr [edx]
	ror	eax,16
	trace_out "#AX",NO_EOL
	ror	eax,16
	trace_out ":#AX ",NO_EOL
	inc	edx
	inc	edx
	inc	edx
	inc	edx
	loop	IntVects1
	trace_out " "
	pop	ecx
	test	ecx,0000Fh
	jnz	short NoPause
	trace_out "ESC to cancel V86 INT dump, else continue"
	VMMcall In_Debug_Chr
	jz	SHORT IntsDone
NoPause:
	loop	IntVects2
IntsDone:
	trace_out "StandAloneDebugDump Paused after look at ints, debug querry next"
	VMMcall In_Debug_Chr

	lea	ecx, [Device_List_Head]
    ;
    ; Special case the VMM since it has multiple handlers
    ;
	mov	ecx, [ecx.DDB_Next]		; ECX -> Next device in chain
	or	ecx,ecx
	jz	VxD_DC_Success			; If end of chain done
VxD_DC_Call_VMM_Loop:
	pushad
	mov	eax,Debug_Query
	call	[ecx.DDB_Control_Proc]		; Call VMM device's control proc

	trace_out "Paused after debug_querry call to VMM, ESC to continue else VMM Again"
	VMMcall In_Debug_Chr

	popad
	jnz	short VxD_DC_Call_VMM_Loop
VxD_DC_Call_Loop:
	mov	ecx, [ecx.DDB_Next]		; ECX -> Next device in chain
	jecxz	SHORT VxD_DC_Success		; If end of chain done
	pushad

	trace_out "******************************  ", NO_EOL

	lea	esi,[ecx.DDB_Name]
	mov	ecx,8
	cld
DevName:
	lodsb
	VMMCall Out_Debug_Chr
	mov	al," "
	VMMCall Out_Debug_Chr

	loop	DevName

	trace_out " ******************************"

	popad
	pushad
	mov	eax,Debug_Query
	call	[ecx.DDB_Control_Proc]		; Call device's control proc

	popad
	trace_out "**** **** **** Paused after debug_querry call to device #ECX, ESC to cancel"
	VMMcall In_Debug_Chr

	jz	SHORT VxD_DC_Success
	jmp	short VxD_DC_Call_Loop

VxD_DC_Success:
	trace_out "StandAloneDebugDump Paused after debug_querry calls, .s next"
	VMMcall In_Debug_Chr

	xor	eax,eax
	call	DQ_Show_Start

	trace_out "StandAloneDebugDump Paused after .s, .sl next"
	VMMcall In_Debug_Chr

	xor	eax,eax
	dec	eax
	call	DQ_Show_Start

	trace_out "StandAloneDebugDump Paused after .sl, will now restart tracing and continue"
	VMMcall In_Debug_Chr

	call	Start_Tracing

	popad
SkipStandAlone1:
	popfd
	ret

EndProc       StandAloneDebugDump


;******************************************************************************
;
;   Start_Tracing
;
;   DESCRIPTION:    replace "cmp eax" instructions in VMTrap.Fault_Dispatch with
;		    "call" instructions while logging is turned on
;		    i.e.
;			  replace "cmp eax, Relative_Offset Log_VM_Excep_In"
;			  with	  "call Log_VM_Excep_in"
;
;   ENTRY:	    ds must point to the protected mode code
;
;   EXIT:
;
;   USES:	    BL
;
;==============================================================================

BeginProc Start_Tracing
	push	eax
	Trace_Out "start tracing"
	mov	bl, 0E8h		; change CMP's to CALL's
	jmp	short Patch_Log_Calls
EndProc Start_Tracing


;******************************************************************************
;
;   Stop_Tracing
;
;   DESCRIPTION:    replace "call" instructions in VMTrap.Fault_Dispatch with
;		    "cmp" instructions while logging is turned off
;		    i.e.
;			  replace "call Log_VM_Excep_in"
;			  with	  "cmp eax, Relative_Offset Log_VM_Excep_In"
;
;   ENTRY:	    ds must point to the protected mode code
;
;   EXIT:
;
;   USES:	    BL
;
;==============================================================================

BeginProc Stop_Tracing
	push	eax
	Trace_Out "stop tracing"
	mov	bl, 3Dh 		; change CALL's to CMP's

BeginProc Patch_Log_Calls

	pushfd
	cld
	push	ecx
	push	esi
	mov	esi, OFFSET32 LogPatches
	mov	ecx, Patches
Patch_Loop:
	lodsd
	mov	byte ptr [eax], bl
	loop	Patch_Loop
	pop	esi
	pop	ecx
	popfd
	pop	eax
	ret
EndProc Patch_Log_Calls

EndProc Stop_Tracing


;******************************************************************************
;
;   Skip_Spaces
;
;   DESCRIPTION:    advance command line ptr to first non-space char
;
;   ENTRY:	    fs:esi points to starting char in the command line
;
;   EXIT:	    esi points to first non-space, or EOL; al is the ending char
;		    Zero flag set, if EOL
;
;   USES:	    esi, eax
;
;==============================================================================

BeginProc Debug_Skip_Spaces,PUBLIC
eat_spaces:
	mov	al, fs:[esi]
	inc	esi
	cmp	al, ' ' 		; skip over spaces
	je	short eat_spaces
	or	al, al
	jz	short at_eol		; Zero set if jump
	dec	esi			; Resets zero
at_eol:
	ret
EndProc Debug_Skip_Spaces


;******************************************************************************
;
;   Debug_Get_Value
;
;   DESCRIPTION:    parse a hex value out of the command line stopping at
;		    first ' ', ',', or control char
;
;   ENTRY:	    fs:esi points to starting char in the command line
;
;   EXIT:	    eax = value, esi remains unchanged, if Carry set, else
;		    points to next available char, or ending NUL char
;		    Carry set, if no valid value could be read
;
;   USES:	    esi, eax
;
;==============================================================================

BeginProc Debug_Get_Value,PUBLIC
	push	ebx
	push	ecx
	push	edx
	mov	ebx, esi		; save original esi

	xor	ecx, ecx
	xor	edx, edx		; Havn't got any digits yet

skip_leading_blanks:
	cmp	byte ptr fs:[esi], ' '
	jne	short GV_chk_chr
	inc	esi
	jmp	skip_leading_blanks

GV_chk_chr:
	mov	al, fs:[esi]
	cmp	al, ' '
	jle	short GV_good_get
	cmp	al, ','
	je	short GV_good_get
	cmp	al, ';'
	je	short GV_good_get

	cmp	al, '0'
	jl	short GV_bad_get
	cmp	al, '9'
	jle	short GV_cvt_digit
	cmp	al, 'A'
	jl	short GV_bad_get
	cmp	al, 'F'
	jg	short GV_bad_get
GV_cvt_letter:
	sub	al, 'A'-10
	jmp	short GV_add
GV_cvt_digit:
	sub	al, '0'
GV_add:
	inc	edx			; We read something valid....
	shl	ecx, 4
	and	eax, 0Fh
	add	ecx, eax
	inc	esi
	jmp	short GV_chk_chr

GV_good_get:
	or	edx,edx 		; Did we read any digits?
	jz	short GV_bad_get	; No, bad
	mov	eax, ecx
	pop	edx
	pop	ecx
	pop	ebx
	clc
	ret

GV_bad_get:
	mov	esi, ebx		; restore original esi
	pop	edx
	pop	ecx
	pop	ebx
	stc
	ret
EndProc Debug_Get_Value


Dump_Str MACRO str, noeol, fail_label
	Trace_Out str, noeol
IFB <noeol>
	Call	chk_more
IFNB <fail_label>
	jz	fail_label
ENDIF
ENDIF
ENDM

;******************************************************************************
;
;   chk_more
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:	    Z flag set if user aborted on the pause
;
;   USES:
;
;==============================================================================

BeginProc chk_more, PUBLIC

	push	eax
	push	ebx
	mov	ebx, [LineCnt]
	inc	ebx
	cmp	ebx, 22 		;Q: end of the screen?
	jb	short chk_exit		;   N:
	xor	ebx, ebx
	VMMcall In_Debug_Chr		;      & pause
	cmp	al, 3			;Q: user typed Ctrl-C?
	je	short chk_exit		;   Y:
	cmp	al, 27			;Q: user typed ESC?
					; Z set if al = 3 or al = 27
chk_exit:
	mov	[LineCnt], ebx
	pop	ebx
	pop	eax
	ret

EndProc chk_more

;******************************************************************************
;
;   Show_Excep
;
;   DESCRIPTION:    display a long version of the save rec (all registers)
;
;   ENTRY:	    esi points to "SaveState" of exception
;
;   EXIT:	    al = 27 (ESC) if user wants to quit
;
;   USES:
;
;==============================================================================

BeginProc Show_Excep
	mov	al, [esi.rectype]
	and	al, RT_Mode_Mask
	cmp	al, VMM_mode		;Q: VMM mode?
	je	short SE_2		;   Y:
	cmp	al, P_mode		;Q: PMode?
	je	short SE_1		;   Y:
	Dump_Str "V86" /noeol		;   N:
	jmp	short SE_3
SE_1:
	Dump_Str "PM " /noeol
	jmp	short SE_3
SE_2:
	Dump_Str "VMM" /noeol
SE_3:
	mov	ax, [esi.faultNum]
	mov	edx, [esi.currentVM]
	mov	ecx, [esi.count]
	test	[esi.rectype], RT_Exit	;Q: exit?
	jz	short enter_rec 	;   N:
	Dump_Str " OUT          VM_Handle = #edx     #ecx",,SE_abort
	jmp	short show_state
enter_rec:
	Dump_Str " Fault #ax   VM_Handle = #edx     #ecx",,SE_abort
show_state:

;Deb386 output
;  AX=xxxxxxxx	CS=xxxx  IP=xxxxxxxx  FS=xxxx
;  BX=xxxxxxxx	SS=xxxx  SP=xxxxxxxx  GS=xxxx	  TIME=
;  CX=xxxxxxxx	DS=xxxx  SI=xxxxxxxx  BP=xxxxxxxx
;  DX=xxxxxxxx	ES=xxxx  DI=xxxxxxxx  FL=xxxxxxxx
;<instruction>

	mov	eax, [esi.Save_EAX]
	mov	bx, [esi.Save_CS]
	mov	ecx, [esi.Save_EIP]
	mov	dx, [esi.Save_FS]
	Dump_Str "AX=#eax  CS=#bx  IP=#ecx  FS=#dx",,SE_abort
	mov	eax, [esi.Save_EBX]
	mov	bx, [esi.Save_SS]
	mov	ecx, [esi.Save_ESP]
	mov	dx, [esi.Save_GS]
	Dump_Str "BX=#eax  SS=#bx  SP=#ecx  GS=#dx",/noeol
	movzx	eax, [esi.time_hi]
	shl	eax, 16
	mov	ax, [esi.time_lo]
	call	Format_Time
	Dump_Str "     TIME=#edx:#ax",,SE_abort
	mov	eax, [esi.Save_ECX]
	mov	bx, [esi.Save_DS]
	mov	ecx, [esi.Save_ESI]
	mov	edx, [esi.Save_EBP]
	Dump_Str "CX=#eax  DS=#bx  SI=#ecx  BP=#edx",,<SHORT SE_abort>
	mov	eax, [esi.Save_EDX]
	mov	bx, [esi.Save_ES]
	mov	ecx, [esi.Save_EDI]
	mov	edx, [esi.Save_EFlags]
	Dump_Str "DX=#eax  ES=#bx  DI=#ecx  FL=#edx",,<SHORT SE_abort>

	test	[esi.rectype], RT_Exit	;Q: exit rec?
	jnz	short SE_7c		;   Y:
	mov	ax, [esi.faultNum]
	cmp	ax, 13			;Q: GP fault?
	je	short SE_7a		;  Y: show instruction
	cmp	ax, 14			;Q: Page fault?
	jne	short SE_7c		;  N: exit
SE_7a:	push	esi
	lea	esi, [esi.trapIns]
	xor	ecx, ecx		; assume 16 bit code segment
	mov	al, [esi.rectype]
	and	al, RT_Mode_Mask
	cmp	al, VMM_mode		;Q: VMM mode?
	jne	short SE_7b		;   N:
	inc	cx			;   Y: make it a 32 bit code segment
SE_7b:
	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short SkipDebInt	;   N:
	mov	eax, DS_Disasm_ins
	int	Debug_Serv_Int
SkipDebInt:
		pop	esi
	Dump_Str " ",,<SHORT SE_abort>
SE_7c:	xor	al, al
	ret

SE_abort:
	mov	al, 27
	ret

EndProc Show_Excep


;******************************************************************************
;
;   Show_Excep_Summary
;
;   DESCRIPTION:    Show a 1 line of summary of a logged exception
;
;   ENTRY:	    esi points to "SaveState" of exception
;
;   EXIT:	    al = 27 (ESC) if user wants to quit
;
;   USES:	    anything  (EDI must be preserved)
;
;==============================================================================

BeginProc Show_Excep_Summary
	mov	ecx, [esi.count]
	mov	ax, [esi.faultNum]
	mov	edx, [esi.currentVM]
	mov	bl, [esi.rectype]
	test	bl, RT_Exit		;Q: OUT record?
	jnz	short SS_S1		;   Y:
	Dump_Str "#ecx: #ax #edx ",/noeol
	jmp	short SS_S2
SS_S1:
	Dump_Str "#ecx: OUT  #edx ",/noeol
SS_S2:

	mov	cl, [esi.crit_Cnt]
	Dump_Str "#cl ",/noeol

	test	[esi.Save_EFlags], IF_Mask
	jz	short ints_off
	Dump_Str "EI ",/noeol
	jmp	short SS_S3
ints_off:
	Dump_Str "DI ",/noeol
SS_S3:
	mov	cx, [esi.Save_CS]
	mov	edx, [esi.Save_EIP]
	and	bl, RT_Mode_Mask
	cmp	bl, VMM_mode		;Q: VMM exception?
	je	short SS_S5		;   Y:
	cmp	bl, P_mode		;Q: PMode exception?
	je	short SS_S4		;   Y:
	Dump_Str "V86 #cx:#dx ",/noeol	;   N: show V86 CS:IP
	jmp	short SS_S6
SS_S4:	Dump_Str "PM  #cx:#dx ",/noeol	; show PM CS:IP
	jmp	short SS_S6
SS_S5:	Dump_Str "VMM  #edx ",/noeol	; show VMM EIP
SS_S6:
	test	[esi.rectype], RT_Exit	;Q: OUT record?
	jnz	SS_exit 		;   Y: exit
	cmp	ax, 10h 		;Q: possible quick int for V86?
	jb	short SS_not_quick_int	;   N:
	cmp	bl, V86_mode		;Q: V86?
	jne	SS_exit 		;   N: exit
	jmp	SS_show_quick_int
SS_not_quick_int:
	cmp	ax, 13			;Q: GP fault?
	jne	SS_exit 		;   N: exit
	xor	ecx, ecx		; assume 16 bit code segment
	cmp	bl, VMM_mode		;Q: VMM exception?
	jne	short SS_S7		;   N:
	inc	cx			; make it a 32 bit code segment
SS_S7:	push	esi
	lea	esi, [esi.trapIns]
	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short SkipDebInt2	;   N:
	mov	eax, DS_Disasm_ins
	int	Debug_Serv_Int
SkipDebInt2:
	mov	al, [esi]
	pop	esi
	Dump_Str "  ",/noeol
	cmp	al, 0CDh		;Q: INT instruction?
	je	SS_show_EAX		;   Y:
	cmp	al, 0ECh		;Q: IN AL,DX instruction?
	je	short SS_show_DX	;   Y:
	cmp	al, 0EDh		;Q: IN (E)AX, DX instruction?
	je	short SS_show_DX	;   Y:
	cmp	al, 0E6h		;Q: OUT imm8, AL instruction?
	je	short SS_show_out_AL	;   Y:
	cmp	al, 0E7h		;Q: OUT imm8, (E)AX instruction?
	je	short SS_show_out_EAX	;   Y:
	cmp	al, 0EEh		;Q: OUT DX, AL instruction?
	je	short SS_show_DX_AL	;   Y:
	cmp	al, 0EFh		;Q: OUT DX, (E)AX instruction?
	jne	SS_spec_ins_done	;   N:
	mov	eax, [esi.Save_EDX]
	Dump_Str "#ax,",/noeol
SS_show_out_EAX:
	mov	eax, [esi.Save_EAX]
	Dump_Str "#eax",/noeol
	jmp	short SS_spec_ins_done

SS_show_quick_int:
	Dump_Str "INT     #al     ",/noeol
	jmp	SS_show_out_EAX

SS_show_DX_AL:
	mov	eax, [esi.Save_EDX]
	Dump_Str "#ax,",/noeol
SS_show_out_AL:
	mov	eax, [esi.Save_EAX]
	Dump_Str "#al",/noeol
	jmp	short SS_spec_ins_done

SS_show_DX:
	mov	eax, [esi.Save_EDX]
	Dump_Str "#ax",/noeol
	jmp	short SS_spec_ins_done

SS_show_EAX:
	mov	eax, [esi.Save_EAX]
	Dump_Str "   #eax",/noeol
	jmp	short SS_spec_ins_done

SS_spec_ins_done:
SS_exit:
	Dump_Str " ",,<SHORT SS_abort>
	xor	al, al			; make sure al can't be 27
	ret

SS_abort:
	mov	al, 27
	ret

EndProc Show_Excep_Summary


;******************************************************************************
;
;   Find_Exception
;
;   DESCRIPTION:
;
;   ENTRY:	    EAX is exception # to locate
;
;   EXIT:	    IF Carry set THEN
;		      exception not found
;		      Z flag set, if list is empty
;		    ELSE
;		      ESI points to exception record
;
;   USES:
;
;==============================================================================

BeginProc Find_Exception

	mov	esi, [Excep_State]	; point esi to entry beyond most current
	or	esi, esi
	jz	short fe_list_empty

	cmp	esi, [Buffer_Start]	;Q: at first entry in buffer?
	jne	short fe_0
	cmp	[TraceFlag], 1		;Q: buffer filled at least once?
	jl	short fe_list_empty	;  N: quit
	mov	esi, [Buffer_End]	;  Y: set esi to last rec of buffer
fe_0:	sub	esi, SIZE SaveState	; point esi to most current

fe_1:	cmp	eax, [esi.count]	;Q: requested record?
	je	short fe_fnd_rec	;  Y: done searching
	cmp	esi, [Buffer_Start]	;Q: at first entry in buffer?
	jne	short fe_2		;  N: dec to previous entry
	cmp	[TraceFlag], 1		;Q: buffer filled at least once?
	jl	short fe_not_fnd	;  N: quit
	mov	esi, [Buffer_End]	;  Y: set esi to last rec of buffer
fe_2:	sub	esi, SIZE SaveState	;dec to previous entry
	cmp	esi, [Excep_State]	;Q: back around to most current entry?
	jne	short fe_1		;  N: try this previous entry
	or	esi, esi		; make sure Z flag is clear
	jmp	short fe_not_fnd

fe_list_empty:
	xor	esi, esi
fe_not_fnd:
	stc
fe_fnd_rec:
	ret

EndProc Find_Exception


;******************************************************************************
;
;   Debug_Get_VM_Handle
;
;   DESCRIPTION:
;
;   ENTRY:	    ESI points at next char in command line
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Debug_Get_VM_Handle

	call	Debug_Get_Value
	jc	SHORT DGVM_use_current

	mov	ebx, eax
EXTRN Validate_VM_Handle_Debug:NEAR
	call	Validate_VM_Handle_Debug
	jnc	short DGVM_Exit

	VMMcall Get_Sys_VM_Handle
DGVM_Loop:
	cmp	eax, [ebx.CB_VMID]
	je	SHORT DGVM_Exit
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Sys_VM_Handle
	jne	SHORT DGVM_Loop

	mov	ebx, [Cur_VM_Handle]
	Trace_Out "Invalid VM handle #eax, using current VM #ebx"

DGVM_use_current:
	mov	ebx, [Cur_VM_Handle]
DGVM_Exit:
	ret

EndProc Debug_Get_VM_Handle


;******************************************************************************
;
;   Deb_Query
;
;   DESCRIPTION:    Service handler for debug queries
;
;   ENTRY:	    Client_DS  = segment of command string
;		    Client_ESI = offset of command string
;		    Client_EDI = pointer to SaveRegs_Struc
;
;   EXIT:
;
;   USES:	    everything trashed
;
;==============================================================================

BeginProc Deb_Query, PUBLIC

;****** start command processing ******
	mov	fs, [ebp + PClient_DS]	    ; point fs to caller's data
	mov	esi, [ebp.Client_ESI]	    ; fs:esi points to command string

	mov	al, fs:[esi]

	call	Deb_Query_Devices
	jnc	DQ_Exit

	cmp	al, '?'
	je	short DQ_Show_Help
	cmp	al, 'T'
	je	short DQ_Toggle_Trace
	cmp	al, 'S'
	je	DQ_Show_Trace
	cmp	al, 'V'
	je	DQ_Show_VM
	cmp	al, 'D'
	je	SHORT DQ_Dump_Strucs
	cmp	al, 'M'
	je	DQ_Show_MMGR
	cmp	al, 'L'
	je	DQ_List_Queue
;	 cmp	 al, 'G'
;	 je	 DQ_Go

DQ_Print_Command:
DQP_1:	mov	al, fs:[esi]
	inc	esi
	or	al, al
	jz	short DQP_2
	cmp	al, ';'
	je	short DQP_2
	VMMcall Out_Debug_Chr
	jmp	short DQP_1
DQP_2:	Trace_Out ":  unrecognized command  ('?' for help)"
	jmp	DQ_Exit

DQ_Show_Help:
	mov	esi, OFFSET32 Query_Help
	VMMCall Out_Debug_String
	jmp	DQ_Exit

;
;   Command was .D(something)
;
DQ_Dump_Strucs:
	cmp	BYTE PTR fs:[esi+1], 'S'
	jne	DQ_Print_Command
	call	Dump_PMode_Stack
	jmp	DQ_Exit

DQ_Toggle_Trace:
	mov	esi, OFFSET32 V86_Log_In_Call
	cmp	byte ptr [esi], 3Dh	;Q: logging calls patched out?
	je	short DQT_off		;   Y: start tracing
	call	Stop_Tracing		;   N: stop tracing
	jmp	DQ_Exit

DQT_off:xor	eax, eax
	mov	[ExcepCnt], eax
	mov	[Excep_State], OFFSET32 Trace_Buffer
	mov	[TraceFlag], al

	call	Start_Tracing
	jmp	DQ_Exit

DQ_Show_MMGR:
	call	MMGR_Debug_Info
	jc	short DQ_Show_Help
	jmp	DQ_Exit

DQ_Go:
	mov	al, fs:[esi+1]
	cmp	al, 'V' 		;Q: return to virtual mode?
	jne	short DQG_1		;   N:
	jmp	short DQG_4
DQG_1:	cmp	al, 'P' 		;Q: return to ring 1 client?
	jne	short DQG_2		;   N:
	mov	cx, cs
	mov	ebx, OFFSET32 DQ_Exit
	jmp	short DQG_3

DQG_2:
	mov	cx, cs
	mov	ebx, 050000000h
DQG_3:
	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short DQG_Fl		;   N:
	mov	ax, DS_ForcedGO
	int	Debug_Serv_Int
	or	al, al
	jnz	short DQG_4
DQG_Fl:
	Trace_Out "bp failed"
DQG_4:
	jmp	DQ_Exit

DQ_Show_VM:
	mov	al, fs:[esi+1]		; get 2nd char of command
	cmp	al, 'M' 		; Q: Is this VM?
	jne	SHORT DQ_SV_Test_H	;    N: Test for VS -- stack dump
	add	esi, 2			; skip 'M'
	call	Debug_Get_VM_Handle
	call	Show_VM_Debug_Info
	jmp	DQ_Exit
DQ_SV_Test_H:
	cmp	al, 'H'
	jne	SHORT DQ_SV_Test_R
	mov	eax, [Cur_VM_Handle]
	Trace_Out "Cur_VM_Handle = #EAX"
	jmp	DQ_Exit
DQ_SV_Test_R:
	cmp	al, 'R'
	jne	SHORT DQ_SV_Test_S
	add	esi, 2			; skip 'R'
	call	Debug_Get_VM_Handle
	call	Dump_VM_Regs
	jmp	DQ_Exit
DQ_SV_Test_S:
	cmp	al, 'S' 		; Q: Stack dump requested?
	jne	SHORT DQ_SV_Test_C	;    N: Test for VC -- Dump contrl blk
	add	esi, 2			; skip 'S'
	call	Debug_Get_VM_Handle
	call	Dump_VM_Stack		;    Y: Display the stack
	jmp	DQ_Exit
DQ_SV_Test_C:
	cmp	al, 'C' 		; Q: Control block dump?
	jne	SHORT DQ_SV_Test_L	;    N: Test for VL -- List VMs
	add	esi, 2			; skip 'C'
	call	Debug_Get_VM_Handle
	call	Dump_VM_Control_Block	;    Y: Display the control block
	jmp	DQ_Exit
DQ_SV_Test_L:
	cmp	al, 'L' 		; Q: List requested
	jne	DQ_Print_Command	;    N: Bad request
	call	Dump_VM_List		;    Y: Display the stack
	jmp	DQ_Exit

DQ_List_Queue:
	mov	al, fs:[esi+1]		; get 2nd char of command
	cmp	al, 'Q' 		; Q: Is this LQ?
	jne	DQ_Print_Command	;    N: Bad request
	mov	[LineCnt], 0		; clear line counter
	call	Dump_Queue_List
	jmp	DQ_Exit

DQ_Show_Trace:
	inc	esi			; skip 'S'
	call	Debug_Skip_Spaces	; return with AL as next letter in cmd
	jz	DQ_Show_Start		; no char found
	cmp	al, 'L' 		;Q: .SL?
	je	short DQ_Show_Long_Chk	;   Y:
	call	Debug_Get_Value
	jnc	short DQ_Show_From
DQ_Bad_Show:
	mov	esi, [ebp.Client_ESI]	; reset fs:esi to print complete command
	jmp	DQ_Print_Command	; invalid command

DQ_Show_Long_Chk:
	inc	esi			; skip 'L'
	call	Debug_Skip_Spaces	; return with AL as next letter in cmd
	jz	short DQ_Show_Start_Long; no char found
	call	Debug_Get_Value
	jc	DQ_Bad_Show
	call	Stop_Tracing		; show just the specified exception
	Trace_Out "Show exception #eax"
	call	Find_Exception
	jnc	short DE_fnd_rec
	jz	T_empty
	Trace_Out "Exception #eax does not exist in log"
	jmp	DQ_Exit

DQ_Show_Start_Long:
	mov	al, 'L' 		; flag long dump
	jmp	short DQ_Show_Start

DE_fnd_rec:
	call	Show_Excep_Summary
	Trace_Out " "
	call	Show_Excep
	jmp	DQ_Exit

DQ_Show_From:
	mov	[LineCnt], 0		; clear line counter
	jc	short DQ_Show_Start	; jump if no value found
	call	Find_Exception
	jnc	short DQ_Show_Short
	jz	T_empty
	Trace_Out "Exception #eax does not exist in log, starting at end of list"

;
; This is an entry point called by the StandAloneDebug code
;
DQ_Show_Start	label near

	movzx	cx, al
	mov	esi, [Excep_State]	; point esi to entry beyond most current
	or	esi, esi
	jz	T_empty
	call	Stop_Tracing
	mov	eax, [ExcepCnt]
	Trace_Out "exceptions logged = #eax"

	cmp	esi, [Buffer_Start]	;Q: at first entry in buffer?
	jne	short DQ_0
	cmp	[TraceFlag], 1		;Q: buffer filled at least once?
	jl	SHORT T_empty		;  N: quit
	mov	esi, [Buffer_End]	;  Y: set esi to last rec of buffer
DQ_0:	sub	esi, SIZE SaveState	; point esi to most current
	mov	[LineCnt], 1		; clear line counter

	jcxz	short DQ_Show_Short
	jmp	short DQ_Show_Long

DQ_Show_Short:
;	display logged information in short form

	xor	edi, edi
IFDEF dont_show_out
	test	[esi.rectype], RT_Exit	;Q: exit rec?
	jz	short DQ_S10		;   N:

	call	PreviousEntry
	jc	short DQ_S10

	mov	edi, eax
	mov	eax, [edi.currentVM]
	cmp	eax, [esi.currentVM]	;Q: returning to same VM?
	jne	short DQ_S10		;   N: show OUT rec
	mov	al, [edi.rectype]
	mov	ah, [esi.rectype]
	and	ax, (RT_Mode_Mask SHL 8) + RT_Mode_Mask   ; mask both rec types
	cmp	al, ah			;Q: returning with the same mode?
	jne	short DQ_S10		;   N: show OUT rec
	movzx	eax, [edi.VMM_ESP_hi]
	shl	eax, 16
	mov	ax, [edi.VMM_ESP_lo]
	movzx	ebx, [esi.VMM_ESP_hi]
	shl	ebx, 16
	mov	bx, [esi.VMM_ESP_lo]
	cmp	eax, ebx		;Q: stack nesting changed?
	jne	short DQ_S10		;   Y: show OUT rec
	mov	esi, edi		;   N: skip OUT rec
	xor	edi, edi
DQ_S10:
	test	[esi.rectype], RT_Exit	;Q: exit rec?
	jnz	short DQ_S10a		;   Y:
	mov	eax, [esi.count]	; exception counter
	call	Display_Queued_Strings
	jz	short DQ_Exit
DQ_S10a:
	call	Show_Excep_Summary	; show summary of exception [esi]
	cmp	al, 27			;Q: user want's to quit?
	je	short DQ_Exit		;  Y: yes
	test	[esi.rectype], RT_Exit	;Q: exit rec?
	jz	short DQ_S10b		;   N:
	mov	eax, [esi.count]	; exception counter
	call	Display_Queued_Strings
	jz	short DQ_Exit
DQ_S10b:

ELSE
DQ_S10:
	mov	eax, [esi.count]	; exception counter
	call	Display_Queued_Strings
	jz	short DQ_Exit
	call	Show_Excep_Summary	; show summary of exception [esi]
	cmp	al, 27			;Q: user want's to quit?
	je	short DQ_Exit		;  Y: yes
ENDIF
	or	edi, edi		;Q: previous entry already available
	jz	short DQ_S11		;   N:
	mov	esi, edi		; esi = previous entry ptr
	jmp	DQ_Show_Short
DQ_S11:
	call	PreviousEntry
	jc	short DQ_Exit		; jump if no more entries to show
	mov	esi, eax
	jmp	DQ_Show_Short

DQ_Show_Long:
;	display logged information

	call	Show_Excep		; show exception [esi]
	cmp	al, 27			;Q: user want's to quit?
	je	short DQ_Exit		;  Y: yes

	call	PreviousEntry
	jc	short DQ_Exit
	mov	esi, eax
	jmp	DQ_Show_Long

T_empty:
	Trace_Out "No logging performed thus far"

DQ_Exit:
	ret
EndProc Deb_Query


;******************************************************************************
;
;   PreviousEntry
;
;   DESCRIPTION:    Find pointer to previous entry in log buffer
;
;   ENTRY:	    ESI points to current entry
;
;   EXIT:	    IF Carry clear, THEN
;			EAX = previous entry
;		    ELSE none
;
;   USES:
;
;==============================================================================
BeginProc PreviousEntry

	mov	eax, esi
	cmp	eax, [Buffer_Start]	;Q: at first entry in buffer?
	jne	short pe_1
	cmp	[TraceFlag], 1		;Q: buffer filled at least once?
	jl	short pe_none		;  N: no previous entry
	mov	eax, [Buffer_End]	;  Y: set esi to last rec of buffer
pe_1:	sub	eax, SIZE SaveState
	cmp	eax, [Excep_State]	;Q: back around to most current entry?
	je	short pe_none		;  Y: no previous entry
	clc
	ret

pe_none:
	stc
	ret

EndProc PreviousEntry


;******************************************************************************
;
;   Deb_Query_Devices
;
;   DESCRIPTION:
;	This procedure will compare the query string to the name of every
;	virtual device.  If the string matches then the device will be called
;	with control call EAX = Debug_Query (defined in VMM.INC)
;
;   ENTRY:
;	FS:[ESI] -> String passed in from debugger
;	EBP -> Client frame
;
;   EXIT:
;	If device found then carry clear, else carry set
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Deb_Query_Devices

	pushad
	.ERRNZ	DDB_Next
	lea	ebx, [Device_List_Head]
DQD_VxD_Loop:
	mov	ebx, [ebx.DDB_Next]		; ebx -> Next device in chain
	test	ebx, ebx			; Q: End of list?
	jz	SHORT DQD_Not_Found		;    Y: Not found

	xor	ecx, ecx			; Start at first byte
DQD_Compare_Loop:
	mov	al, BYTE PTR fs:[esi+ecx]	; Get next byte of string
	test	al, al				; Q: End of string?
	jz	SHORT DQD_Test_Match		;    Y: Might match
	cmp	al, ';'
	je	SHORT DQD_Test_Match		;    Y: Might match
	cmp	al, ' '
	je	SHORT DQD_Test_Match		;    Y: Might match

	mov	dl, BYTE PTR [ebx.DDB_Name][ecx];    N: Comp chars.
	and	al, (NOT "a"-"A")		;	Source to up case
	and	dl, (NOT "a"-"A")		;	Test to up case
	cmp	al, dl				;	Q: Chars match?
	jne	DQD_VxD_Loop			;	   N: Try next device
	inc	ecx				;	   Y: Try next character
	jmp	DQD_Compare_Loop

DQD_Test_Match: 				; Strings MAY match
	cmp	ecx, 8				; Q: All 8 chars matched?
	je	SHORT DQD_Match 		;    Y: Positive match
	cmp	BYTE PTR [ebx.DDB_Name][ecx], " " ;  N: Q: Next char in name " "
	jne	DQD_VxD_Loop			;	   N: Try next device
DQD_Match:					; Device found!
	add	esi, ecx
	mov	edi, [ebp.Client_EDI]		; fs:edi points to SaveRegs_Struc
	mov	eax, Debug_Query
	push	fs				; Paraniod code...
	call	[ebx.DDB_Control_Proc]		; Call device's control proc
	pop	fs

	clc					; Device found
	popad
	ret

DQD_Not_Found:
	stc					; Device not found
	popad
	ret

EndProc Deb_Query_Devices


;******************************************************************************
;
;   Log_Proc_Call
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

BeginProc Log_Proc_Call, High_Freq, Async_Service, NO_LOG

	pushfd
	cmp	[Call_Log_On], TRUE
	je	SHORT LPC_Log_Call
	popfd
	ret

LPC_Log_Call:
	push	eax
	push	ebx
	mov	eax, DWORD PTR [esp+0Ch]
	mov	ebx, DWORD PTR [esp+10h]
	sub	eax, 6
	Queue_Out "  ?EAX called from ?EBX"
	pop	ebx
	pop	eax
	popfd
	ret

EndProc Log_Proc_Call


;******************************************************************************
;
;   Log_V86_QuickInt_In
;
;   DESCRIPTION:    Logs machine status at start of the exception handler
;		    Int_Dispatch
;
;   ENTRY:	    EAX = fault #
;		    EBP -> Client frame
;		    EBX = Current VM Handle
;		    DS -> Ring 0 Data
;
;   EXIT:
;
;   USES:
;
;==============================================================================
BeginProc Log_V86_QuickInt_In, High_Freq

IFDEF Log_V86_Ints
	push	esi
	lea	esi, [eax*4]
	call	Log_V86_Excep_In
	pop	esi
ENDIF
	ret

EndProc Log_V86_QuickInt_In

;******************************************************************************
;
;   Log_V86_Excep_In
;
;   DESCRIPTION:    Logs machine status at start of the exception handler
;		    Fault_Dispatch
;
;   ENTRY:	    ESI = fault # * 4
;		    EBP -> Client frame
;		    EBX = Current VM Handle
;		    DS -> Ring 0 Data
;
;   EXIT:
;
;   USES:	    nothing
;
;==============================================================================
BeginProc Log_V86_Excep_In, PUBLIC, High_Freq

IFDEF Log_V86_Ints
	push	eax
	mov	ax, ds
	mov	es, ax			; make sure ES = DS
	mov	al, V86_mode + RT_Enter
	call	Log_Client_State
	pop	eax
ENDIF
	ret

EndProc Log_V86_Excep_In


;******************************************************************************
;
;   Log_V86_Excep_Out
;
;   DESCRIPTION:    Logs machine status at end of the exception handler
;		    Fault_Dispatch
;
;   ENTRY:	    EBP -> Client frame
;		    EBX = Current VM Handle
;		    DS -> Ring 0 Data
;
;   EXIT:
;
;   USES:	    nothing
;
;==============================================================================
BeginProc Log_V86_Excep_Out, PUBLIC, High_Freq

IFDEF Log_V86_Ints
	push	eax
	mov	ax, ds
	mov	es, ax			; make sure ES = DS
	mov	al, V86_mode + RT_Exit
	call	Log_Client_State
	pop	eax
ENDIF
	ret

EndProc Log_V86_Excep_Out


;******************************************************************************
;
;   Log_PM_Excep_In
;
;   DESCRIPTION:    Logs machine status at start of the exception handler
;		    Fault_Dispatch
;
;   ENTRY:	    ESI = fault # * 4
;
;   EXIT:
;
;   USES:	    nothing
;
;==============================================================================
BeginProc Log_PM_Excep_In, PUBLIC, High_Freq

IFDEF Log_PM_Ints
	push	eax
	mov	al, P_mode + RT_Enter
	call	Log_Client_State
	pop	eax
ENDIF
	ret

EndProc Log_PM_Excep_In

;******************************************************************************
;
;   Log_PM_Excep_Out
;
;   DESCRIPTION:    Logs machine status at end of the exception handler
;		    Fault_Dispatch
;
;   ENTRY:
;
;   EXIT:
;
;   USES:	    nothing
;
;==============================================================================
BeginProc Log_PM_Excep_Out, PUBLIC, High_Freq

IFDEF Log_PM_Ints
	push	eax
	mov	al, P_mode + RT_Exit
	call	Log_Client_State
	pop	eax
ENDIF
	ret

EndProc Log_PM_Excep_Out


;******************************************************************************
;
;   Log_Client_State
;
;   DESCRIPTION:
;
;   ENTRY:	    AL = rectype
;		    ESI = fault # * 4
;		    EBP -> Client Frame
;
;   EXIT:
;
;   USES:
;
;==============================================================================
BeginProc Log_Client_State, High_Freq

	ret				; just return in case interrupts occur
					; before Trace_Init is executed, then
;;	nop				; it changes the "ret" instruction to
					; a "nop" after modifying the instructions
					; in VMTrap.ASM
	pushad
	pushfd
	cli
	mov	edi, [Excep_State]
	cmp	edi, [Buffer_End]
	jb	short LVI_1
	mov	[TraceFlag], 1		; flag as starting a new pass on the buffer
	mov	edi, [Buffer_Start]	; start over
LVI_1:	mov	ebx, edi
	add	ebx, SIZE SaveState	; point to next available entry
	mov	[Excep_State], ebx

	mov	ebx, [ExcepCnt]
	inc	ebx
	mov	[ExcepCnt], ebx

	push	esi
	push	edi
	mov	esi, ebp
	mov	ecx, (Save_GS+4)/4
	cld
	rep	movsd			; copy client trap frame
	pop	edi
	pop	esi

	mov	ecx, ebx
	mov	[edi.count], ecx
	mov	[edi.rectype], al

; save VM's state
	mov	ecx, [GC_Claim_Count]
	mov	[edi.crit_Cnt], cl
	mov	ebx, [Cur_VM_Handle]
	mov	[edi.currentVM], ebx	; save current VM handle
	shr	esi, 2
	mov	[edi.faultNum], si	; save fault #
	mov	ecx, [System_Time]
	mov	[edi.time_lo], cx	; record time
	shr	ecx, 16
	mov	[edi.time_hi], cx
	mov	ecx, esp
	mov	[edi.VMM_ESP_lo], cx
	shr	ecx, 16
	mov	[edi.VMM_ESP_hi], cx

;
; if IN record & GP fault, then copy instruction
;
	test	[edi.rectype], RT_Exit	;Q: exit rec?
	jnz	short log_client_exit	;   Y:
	cmp	si, 13			;Q: GP fault?
	jne	short log_client_exit	;   N: don't save instruction
					;   Y: copy 16 bytes from Client's
					;      cs:eip
	Client_Ptr_Flat esi, CS, IP
	lea	edi, [edi.trapIns]
	mov	ecx, Max_Ins_Size	; copy bytes from client's ins. space
	rep	movsb

log_client_exit:
	popfd
	popad
	ret

EndProc Log_Client_State



;******************************************************************************
;
;   Log_PM_Excep_In
;
;   DESCRIPTION:    Logs machine status at start of the exception handler
;		    Fault_Dispatch
;
;   ENTRY:	    ESI = fault # * 4
;
;   EXIT:
;
;   USES:	    nothing
;
;==============================================================================
BeginProc Log_VMM_Excep_In, PUBLIC, High_Freq

IFDEF Log_VMM_Ints
	push	eax
	mov	al, VMM_mode + RT_Enter
	call	Log_VMM_State
	pop	eax
ENDIF
	ret

EndProc Log_VMM_Excep_In

;******************************************************************************
;
;   Log_VMM_Excep_Out
;
;   DESCRIPTION:    Logs machine status at end of the exception handler
;		    Fault_Dispatch
;
;   ENTRY:
;
;   EXIT:
;
;   USES:	    nothing
;
;==============================================================================
BeginProc Log_VMM_Excep_Out, PUBLIC, High_Freq

IFDEF Log_VMM_Ints
	mov	al, VMM_mode + RT_Exit
	call	Log_VMM_State
ENDIF
	ret

EndProc Log_VMM_Excep_Out


PClient_Reg_Struc   struc
PClient_EDI	dd	?		; PClient's EDI
PClient_ESI	dd	?		; PClient's ESI
PClient_EBP	dd	?		; PClient's EBP
PClient_ESP	dd	?		; ESP at pushall
PClient_EBX	dd	?		; PClient's EBX
PClient_EDX	dd	?		; PClient's EDX
PClient_ECX	dd	?		; PClient's ECX
PClient_EAX	dd	?		; PClient's EAX
PClient_Error	dd	?		; Dword error code
PClient_EIP	dd	?		; EIP
PClient_CS	dw	?		; CS
		dw	?		;   (padding)
PClient_EFlags	dd	?		; EFLAGS
PClient_Reg_Struc   ends


;******************************************************************************
;
;   Log_VMM_State
;
;   DESCRIPTION:    Logs machine state of reentrant exceptions that occur
;		    in the VMM
;
;   ENTRY:	    AL = rectype
;		    ESI = fault # * 4
;
;   EXIT:
;
;   USES:	    nothing
;
;==============================================================================

BeginProc Log_VMM_State, High_Freq

IFDEF Log_VMM_Ints

	ret				; just return in case interrupts occur
					; before Trace_Init is executed, then
;;	nop				; it changes the "ret" instruction to
					; a "nop" after modifying the instructions
					; in VMTrap.ASM
	pushfd

	cmp	esi, Debug_Serv_Int * 4 ;Q: debugger out int?
	je	VMM_nolog		;  Y: don't log debugger ints
	cmp	esi, Win386_Query_Int * 4 ;Q: query int?
	je	VMM_nolog		;  Y: don't need to log our own query ints
	cmp	esi, Dyna_Link_Int * 4	;Q: dynalink?
	je	VMM_nolog		;  Y: don't need to log

	pushad

	cli
	mov	edi, [Excep_State]
	cmp	edi, [Buffer_End]
	jb	short LPI_1
	mov	[TraceFlag], 1		; flag as starting a new pass on the buffer
	mov	edi, [Buffer_Start]	; start over
LPI_1:	mov	ebx, edi
	add	ebx, SIZE SaveState	; point to next available entry
	mov	[Excep_State], ebx

	mov	ebx, [ExcepCnt]
	inc	ebx
	mov	[ExcepCnt], ebx

	push	esi
	push	edi
	mov	esi, ebp
	mov	ecx, SIZE PClient_Reg_Struc
	shr	ecx, 2			; convert byte count to dword count
	cld
	rep	movsd			; copy client trap frame
	pop	edi
	pop	esi

	mov	[edi.count], ebx

	; save VM's state
	mov	[edi.rectype], al
	mov	ecx, [GC_Claim_Count]
	mov	[edi.crit_Cnt], cl
	mov	ebx, [Cur_VM_Handle]
	mov	[edi.currentVM], ebx	; save current VM handle
	shr	esi, 2
	mov	[edi.faultNum], si	; save fault #
	mov	ecx, [System_Time]
	mov	[edi.time_lo], cx	; record time
	shr	ecx, 16
	mov	[edi.time_hi], cx

	; save PM client stack and segment registers
	mov	ecx, [ebp.PClient_ESP]
	mov	[edi.Save_ESP], ecx
	mov	[edi.Save_SS], ss	; save client's SS (same as current)
	mov	cx, [ebp+PClient_DS]
	mov	[edi.Save_DS], cx
	mov	cx, [ebp+PClient_ES]
	mov	[edi.Save_ES], cx
	mov	cx, [ebp+PClient_FS]
	mov	[edi.Save_FS], cx
	mov	cx, [ebp+PClient_GS]
	mov	[edi.Save_GS], cx

;
; if IN record & GP fault, then copy instruction
;
	test	[edi.rectype], RT_Exit	;Q: exit rec?
	jnz	short log_VMM_exit	;   Y:
	cmp	si, 13			;Q: GP fault?
	jne	short log_VMM_exit	;   N: don't save instruction
					;   Y: copy 16 bytes from Client's
					;      cs:eip
	mov	esi, [ebp.Client_EIP]
	lea	edi, [edi.trapIns]
	mov	ecx, Max_Ins_Size	; copy bytes from client's ins. space
	rep	movsb

log_VMM_exit:
	popad
VMM_nolog:
	popfd
ENDIF
	ret

EndProc Log_VMM_State

VMM_CODE_ENDS

ELSE
;******************************************************************************
;     I N   N O N - D E B U G	M U S T   H A V E   D U M M Y	P R O C S
;******************************************************************************

VMM_CODE_SEG

BeginProc   Out_Debug_String, Async_Service
BeginProc   Out_Debug_Chr, Async_Service
BeginProc   In_Debug_Chr, Async_Service
BeginProc   Is_Debug_Chr, Async_Service
BeginProc   Debug_Convert_Hex_Binary, Async_Service
BeginProc   Debug_Convert_Hex_Decimal, Async_Service
BeginProc   Validate_Client_Ptr, Async_Service
BeginProc   Test_Reenter, Async_Service
BeginProc   Log_Proc_Call, Async_Service
BeginProc   Debug_Test_Valid_Handle, Async_Service
BeginProc   Debug_Test_Cur_VM, Async_Service
BeginProc   Clear_Mono_Screen, Async_Service
BeginProc   Out_Mono_Chr, Async_Service
BeginProc   Get_Mono_Chr, Async_Service
BeginProc   Out_Mono_String, Async_Service
BeginProc   Set_Mono_Cur_Pos, Async_Service
BeginProc   Get_Mono_Cur_Pos, Async_Service

	ret

EndProc     Get_Mono_Cur_Pos
EndProc     Set_Mono_Cur_Pos
EndProc     Out_Mono_String
EndProc     Get_Mono_Chr
EndProc     Out_Mono_Chr
EndProc     Clear_Mono_Screen
EndProc     Debug_Test_Cur_VM
EndProc     Debug_Test_Valid_Handle
EndProc     Log_Proc_Call
EndProc     Test_Reenter
EndProc     Validate_Client_Ptr
EndProc     Debug_Convert_Hex_Decimal
EndProc     Debug_Convert_Hex_Binary
EndProc     Is_Debug_Chr
EndProc     In_Debug_Chr
EndProc     Out_Debug_Chr
EndProc     Out_Debug_String


;******************************************************************************
;
;   Retail version of Queue_Debug_String
;
;   DESCRIPTION:
;
;   ENTRY:	    ESI points to string,
;		    2 value parameters are on the stack
;
;		    stack frame:    [esp+0]   return address
;				    [esp+4]   value 2
;				    [esp+8]   value 1
;
;   EXIT:
;
;   USES:	    flags
;
;==============================================================================
BeginProc   Queue_Debug_String, Async_Service
	ret	8		    ; return and pop 8 param bytes
EndProc     Queue_Debug_String


VMM_CODE_ENDS

ENDIF

	END
