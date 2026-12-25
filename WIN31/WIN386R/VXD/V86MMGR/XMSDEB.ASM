PAGE 58,132
;******************************************************************************
TITLE XMSDEB.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	XMSDEB.ASM -
;
;   Version:	3.10
;
;   Date:	10 Oct 1991
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   10 Oct 1991 00  Original stuff removed from XMS.ASM
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE opttest.Inc
	INCLUDE Debug.Inc
	INCLUDE v86loc.inc
	INCLUDE xmsdef.inc
	INCLUDE emmimprt.inc

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_IDATA_SEG

VxD_IDATA_ENDS

VxD_ICODE_SEG

VxD_ICODE_ENDS

VxD_DATA_SEG

IFDEF DEBUG

Extrn	V86_CB_Offset:dword
Extrn	VMPagesArr:byte
Extrn	GlobalV86MFlags:dword
Extrn	Global_A20_Enable_Cnt:dword

Extrn	XMSBaseStrucListHnd:dword
Extrn	ResXMSHndInfBase:dword
Extrn	OurResXMSHndBase:dword
Extrn	ResXMSHndCnt:dword
Extrn	FreeUMBBase:byte
Extrn	FreeUMBBaseCnt:byte
Extrn	FreeUMBsAlloced:byte

CallNmTable	label dword
	dd	offset32 NmFunc00
	dd	offset32 NmFunc01
	dd	offset32 NmFunc02
	dd	offset32 NmFunc03
	dd	offset32 NmFunc04
	dd	offset32 NmFunc05
	dd	offset32 NmFunc06
	dd	offset32 NmFunc07
	dd	offset32 NmFunc08
	dd	offset32 NmFunc09
	dd	offset32 NmFunc0A
	dd	offset32 NmFunc0B
	dd	offset32 NmFunc0C
	dd	offset32 NmFunc0D
	dd	offset32 NmFunc0E
	dd	offset32 NmFunc0F
	dd	offset32 NmFunc10
	dd	offset32 NmFunc11

MAX_XMS_FUNCTION	EQU	($ - CallNmTable)/4

XMSERRBASE	equ	80h

ErrNmTable	label	dword
	dd	offset32  Err_NotImp  ; 80h
	dd	offset32  Err_VDISKp  ; 81h
	dd	offset32  Err_A20     ; 82h
	dd	offset32  Err_Unused  ; 83h
	dd	offset32  Err_Unused  ; 84h
	dd	offset32  Err_Unused  ; 85h
	dd	offset32  Err_Unused  ; 86h
	dd	offset32  Err_Unused  ; 87h
	dd	offset32  Err_Unused  ; 88h
	dd	offset32  Err_Unused  ; 89h
	dd	offset32  Err_Unused  ; 8Ah
	dd	offset32  Err_Unused  ; 8Bh
	dd	offset32  Err_Unused  ; 8Ch
	dd	offset32  Err_Unused  ; 8Dh
	dd	offset32  Err_GenDrv  ; 8Eh
	dd	offset32  Err_UnreDrv ; 8Fh
	dd	offset32  Err_NoHMA   ; 90h
	dd	offset32  Err_HMAInUse; 91h
	dd	offset32  Err_HMAmin  ; 92h
	dd	offset32  Err_HMAFree ; 93h
	dd	offset32  Err_Unused  ; 94h
	dd	offset32  Err_Unused  ; 95h
	dd	offset32  Err_Unused  ; 96h
	dd	offset32  Err_Unused  ; 97h
	dd	offset32  Err_Unused  ; 98h
	dd	offset32  Err_Unused  ; 99h
	dd	offset32  Err_Unused  ; 9Ah
	dd	offset32  Err_Unused  ; 9Bh
	dd	offset32  Err_Unused  ; 9Ch
	dd	offset32  Err_Unused  ; 9Dh
	dd	offset32  Err_Unused  ; 9Eh
	dd	offset32  Err_Unused  ; 9Fh
	dd	offset32  Err_NoEMB   ; A0h
	dd	offset32  Err_NoHnd   ; A1h
	dd	offset32  Err_InvHnd  ; A2h
	dd	offset32  Err_SrcInv  ; A3h
	dd	offset32  Err_SrcOff  ; A4h
	dd	offset32  Err_DstHnd  ; A5h
	dd	offset32  Err_DstOff  ; A6h
	dd	offset32  Err_Len     ; A7h
	dd	offset32  Err_OverLp  ; A8h
	dd	offset32  Err_Parity  ; A9h
	dd	offset32  Err_NotLck  ; AAh
	dd	offset32  Err_Lock    ; ABh
	dd	offset32  Err_LckCnt  ; ACh
	dd	offset32  Err_NoLck   ; ADh
	dd	offset32  Err_Unused  ; AEh
	dd	offset32  Err_Unused  ; AFh
	dd	offset32  Err_SmlUMB  ; B0h
	dd	offset32  Err_NoUMB   ; B1h
	dd	offset32  Err_InvUMB  ; B2h

XMSERRMAX   EQU (($-ErrNmTable)/4)

NUMXMSLOGS	equ	800h

XMSLogStruc	struc

    XMSLog_InIP 	dw	?
    XMSLog_InCS 	dw	?
    XMSLog_InSI 	dw	?
    XMSLog_InDS 	dw	?
    XMSLog_InDI 	dw	?
    XMSLog_InES 	dw	?
    XMSLog_InAX 	dw	?
    XMSLog_InBX 	dw	?
    XMSLog_InCX 	dw	?
    XMSLog_InDX 	dw	?
    XMSLog_OutAX	dw	?
    XMSLog_OutBX	dw	?
    XMSLog_OutCX	dw	?
    XMSLog_OutDX	dw	?
			dw	?	; Unused to DWORD align
    XMSLogMvStruc	db	(SIZE ExtMemMoveStruct) DUP (?)

XMSLogStruc	Ends

XMSLogBuff	db	(NUMXMSLOGS * (SIZE XMSLogStruc)) dup (0)
XMSLogBuffEnd	label	byte

XMSLogTail	dd	offset32 XMSLogBuff

	public	XMSCurLogStruc
XMSCurLogStruc	dd	0

XMSLogOn	db	0

linecount	db	0

DetailDump	db	0

NmFunc00	db  "GetVersion     ",0
NmFunc01	db  "AllocateHMA    ",0
NmFunc02	db  "ReleaseHMA     ",0
NmFunc03	db  "GlobalA20Ena   ",0
NmFunc04	db  "GlobalA20Dis   ",0
NmFunc05	db  "LocalA20Ena    ",0
NmFunc06	db  "LocalA20Dis    ",0
NmFunc07	db  "QueryA20       ",0
NmFunc08	db  "GetFreeExt     ",0
NmFunc09	db  "AllocateExtBlk ",0
NmFunc0A	db  "FreeExtBlk     ",0
NmFunc0B	db  "MoveExtBlk     ",0
NmFunc0C	db  "LockExtBlk     ",0
NmFunc0D	db  "UnlockExtBlk   ",0
NmFunc0E	db  "GetExtInfo     ",0
NmFunc0F	db  "ReallocExtBlk  ",0
NmFunc10	db  "AllocUMB       ",0
NmFunc11	db  "ReleaseUMB     ",0

NmInvFunc	db  "Invalid        ",0  ; others

Err_NotImp	db  "FunNotImplmnt ",0	 ; 80h
Err_VDISKp	db  "VDISK detect  ",0	 ; 81h
Err_A20 	db  "A20 error     ",0	 ; 82h
Err_GenDrv	db  "General Dev   ",0	 ; 8Eh
Err_UnreDrv	db  "Unrecov Dev   ",0	 ; 8Fh
Err_NoHMA	db  "No HMA        ",0	 ; 90h
Err_HMAInUse	db  "HMA in use    ",0	 ; 91h
Err_HMAmin	db  "Sz < HMAMIN   ",0	 ; 92h
Err_HMAFree	db  "HMA is free   ",0	 ; 93h
Err_NoEMB	db  "No EMB Mem    ",0	 ; A0h
Err_NoHnd	db  "No EMB handls ",0	 ; A1h
Err_InvHnd	db  "EMB hnd inv   ",0	 ; A2h
Err_SrcInv	db  "Src hnd inv   ",0	 ; A3h
Err_SrcOff	db  "Src off inv   ",0	 ; A4h
Err_DstHnd	db  "Dst hnd inv   ",0	 ; A5h
Err_DstOff	db  "Dst off inv   ",0	 ; A6h
Err_Len 	db  "Inv length    ",0	 ; A7h
Err_OverLp	db  "Inv overlap   ",0	 ; A8h
Err_Parity	db  "Parity err    ",0	 ; A9h
Err_NotLck	db  "EMB isnt lock ",0	 ; AAh
Err_Lock	db  "EMB is lock   ",0	 ; ABh
Err_LckCnt	db  "EMB lk cnt ov ",0	 ; ACh
Err_NoLck	db  "EMB cant lock ",0	 ; ADh
Err_SmlUMB	db  "Smlr UMB avl  ",0	 ; B0h
Err_NoUMB	db  "No UMB avail  ",0	 ; B1h
Err_InvUMB	db  "Inv UMB       ",0	 ; B2h
Err_Unused	db  "Unknown       ",0	 ; others

NoError 	db  "OK, no error  ",0

ENDIF

VxD_DATA_ENDS

VxD_CODE_SEG

IFDEF DEBUG

BeginProc DisplayXMSLog

	cmp	[XMSLogTail],offset32 XMSLogBuff
	je	LogEmpty
DisplyAgain:
	mov	[DetailDump],0
	trace_out "    Select desired XMS Log dump activity:"
	trace_out "      [0]   - Brief log"
	trace_out "      [1]   - Detailed log"
	trace_out "      [2]   - Detailed log, 1 specific entry"
	trace_out "      [ESC] - Exit Display Log Mode"
	trace_out "    ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	DLDone
	cmp	al,'0'
	je	Sdump
	cmp	al,'1'
	jne	short TrySpec
	inc	[DetailDump]
	jmp	Sdump

TrySpec:
	cmp	al,'2'
	jne	DLDone
	xor	edx,edx
EntAgn:
	trace_out "    Enter log entry number <ENTER> ? ",NO_EOL
NextDig:
	VMMcall In_Debug_Chr
	jz	DLDone
	cmp	al,0Dh
	je	short GotEnt
	VMMcall Out_Debug_Chr
	cmp	al,'0'
	jb	short InvEntNL
	cmp	al,'9'
	ja	short HexDigD
	sub	al,'0'
	jmp	short GotDig

HexDigD:
	or	al,20h
	cmp	al,'a'
	jb	short InvEntNL
	cmp	al,'f'
	ja	short InvEntNL
	sub	al,'a'
	add	al,0Ah
GotDig:
	shl	edx,4
	or	dl,al
	jmp	short NextDig

EntAgnJ:
	trace_out " "
	jmp	short EntAgn

GotEnt:
	trace_out " "
	mov	eax,edx
	cmp	eax,NUMXMSLOGS
	jae	short InvEnt
	push	edx
	mov	ecx,SIZE XMSLogStruc
	mul	ecx
	or	edx,edx
	pop	edx
	jnz	short InvEnt
	add	eax,offset32 XMSLogBuff
	cmp	eax,[XMSLogTail]
	jae	short InvEnt
	mov	[DetailDump],1
	mov	[linecount],0
	mov	edi,eax
	call	DumpXMSLogEnt
	jmp	DisplyAgain

InvEntNL:
	trace_out " "
InvEnt:
	trace_out "    Entry number out of range"
	jmp	DisplyAgain

Sdump:
	mov	[linecount],0
	mov	edi,offset32 XMSLogBuff
	xor	edx,edx
NextXMSLog:
	cmp	edi,[XMSLogTail]
	jae	short DLDoneP
	call	DumpXMSLogEnt
	jz	DisplyAgain
	add	edi,SIZE XMSLogStruc
	inc	edx
	jmp	short NextXMSLog

DLDoneP:
	Trace_Out "    Pause, type a key ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jmp	DisplyAgain

DLDone:
	ret

LogEmpty:
	trace_out "    XMS LOG Buffer is empty"
	jmp	short DLDone

EndProc DisplayXMSLog


BeginProc DumpXMSLogEnt

	mov	ax,[edi.XMSLog_InAX]
	movzx	eax,ah
	trace_out "  #EDX: XMS Call #AL ",NO_EOL
	mov	esi,offset32 NmInvFunc
	cmp	eax,MAX_XMS_FUNCTION
	jae	short IsInvF
	mov	esi,CallNmTable[eax*4]
IsInvF:
	pushad
	VMMcall Out_Debug_String
	popad
	mov	bl,al
	mov	ax,[edi.XMSLog_OutAX]
	inc	ax
	jz	short PassThrough
	dec	ax
	trace_out "| Result AX=#AX ",NO_EOL
	or	bl,bl			; Get version?
	jz	short Noerr		; Yes, no error
	cmp	bl,04h			; Global Disable A20?
	jz	short Noerr		; Yes, no error
	cmp	bl,07h			; Query A20?
	jz	short Noerr		; Yes, no error
	cmp	bl,08h			; Query Free Ext?
	jz	short Noerr		; Yes, no error
	cmp	ax,0001
	je	short Noerr
	movzx	eax,[edi.XMSLog_OutBX]
	xor	ah,ah
	sub	eax,XMSERRBASE
	jc	short Inverr
	cmp	eax,XMSERRMAX
	jae	short Inverr
	mov	esi,ErrNmTable[eax*4]
	jmp	short PrntErr

Inverr:
	mov	esi,offset32 Err_Unused
	jmp	short PrntErr

PassThrough:
	trace_out "| Passed through to res driver"
	jmp	short AfterLog

Noerr:
	mov	esi,offset32 NoError
PrntErr:
	pushad
	VMMcall Out_Debug_String
	popad
	trace_out " "
AfterLog:
	call	Dpause2
	jz	DLogDone
	cmp	[DetailDump],0
	je	DLogDoneRst
	trace_out "     IN CS:IP=",NO_EOL
	mov	ax,[edi.XMSLog_InCS]
	mov	cx,[edi.XMSLog_InIP]
	trace_out "#AX:#CX DS:SI=",NO_EOL
	mov	ax,[edi.XMSLog_InDS]
	mov	cx,[edi.XMSLog_InSI]
	trace_out "#AX:#CX ES:DI=",NO_EOL
	mov	ax,[edi.XMSLog_InES]
	mov	cx,[edi.XMSLog_InDI]
	trace_out "#AX:#CX BX=",NO_EOL
	mov	ax,[edi.XMSLog_InBX]
	mov	cx,[edi.XMSLog_InCX]
	trace_out "#AX CX=#CX DX=",NO_EOL
	mov	ax,[edi.XMSLog_InDX]
	trace_out "#AX"
	call	Dpause2
	jz	DLogDone
	mov	ax,[edi.XMSLog_InAX]
	cmp	ah,0Bh
	jne	NotMoveB
	lea	esi,[edi.XMSLogMvStruc]
	mov	ecx,[esi.Mv_Length]
	trace_out "        Move Len #ECX"
	call	Dpause2
	jz	DLogDone
	movzx	eax,[esi.Mv_SourceHandle]
	mov	ecx,[esi.Mv_SourceOffset]
	or	eax,eax
	jnz	short ExtSrc
	mov	eax,ecx
	shr	eax,16
	trace_out "        Move Src V86 #AX:#CX"
	jmp	short V86Src

ExtSrc:
	trace_out "        Move Src EMB #AX:#ECX"
V86Src:
	call	Dpause2
	jz	DLogDone
	movzx	eax,[esi.Mv_DestHandle]
	mov	ecx,[esi.Mv_DestOffset]
	or	eax,eax
	jnz	short ExtDst
	mov	eax,ecx
	shr	eax,16
	trace_out "        Move Dst V86 #AX:#CX"
	jmp	short V86Dst

ExtDst:
	trace_out "        Move Dst EMB #AX:#ECX"
V86Dst:
	call	Dpause2
	jz	short DLogDone
NotMoveB:
	trace_out "     OUT                                          ",NO_EOL
	trace_out "      BX=",NO_EOL
	mov	ax,[edi.XMSLog_OutBX]
	mov	cx,[edi.XMSLog_OutCX]
	trace_out "#AX CX=#CX DX=",NO_EOL
	mov	ax,[edi.XMSLog_OutDX]
	trace_out "#AX"
	call	Dpause2
DLogDone:
	ret

DLogDoneRst:
	xor	eax,eax
	inc	eax
	jmp	short DLogDone

EndProc DumpXMSLogEnt

BeginProc Dpause2

	inc	[linecount]
	cmp	[linecount],23
	jb	short dpdoneNoCan
	Trace_Out "      [ESC] to quit, any other key to continue dump ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short dpdone
	mov	[linecount],0
dpdoneNoCan:
	push	eax
	xor	eax,eax
	inc	eax
	pop	eax
dpdone:
	ret

EndProc Dpause2

BeginProc XMS_Log_In, PUBLIC

	pushfd
	cmp	[XMSLogOn],0
	je	LogInSkp
	push	eax
	push	edx
	mov	edx,[XMSLogTail]
	mov	eax,edx
	add	eax,SIZE XMSLogStruc
	cmp	eax,offset32 XMSLogBuffEnd
	jae	LogFull
	mov	[XMSLogTail],eax
	mov	[XMSCurLogStruc],edx
	mov	ax,[ebp.Client_CS]
	mov	[edx.XMSLog_InCS],ax
	mov	ax,[ebp.Client_IP]
	mov	[edx.XMSLog_InIP],ax
	mov	ax,[ebp.Client_DS]
	mov	[edx.XMSLog_InDS],ax
	mov	ax,[ebp.Client_SI]
	mov	[edx.XMSLog_InSI],ax
	mov	ax,[ebp.Client_ES]
	mov	[edx.XMSLog_InES],ax
	mov	ax,[ebp.Client_DI]
	mov	[edx.XMSLog_InDI],ax
	mov	ax,[ebp.Client_BX]
	mov	[edx.XMSLog_InBX],ax
	mov	ax,[ebp.Client_CX]
	mov	[edx.XMSLog_InCX],ax
	mov	ax,[ebp.Client_DX]
	mov	[edx.XMSLog_InDX],ax
	mov	ax,[ebp.Client_AX]
	mov	[edx.XMSLog_InAX],ax
	cmp	ah,0Bh
	jne	short LogInSkpP
	push	ecx
	push	edi
	push	esi
	lea	edi,[edx.XMSLogMvStruc]
	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]
	mov	ecx,SIZE ExtMemMoveStruct
	cld
	rep	movsb
	pop	esi
	pop	edi
	pop	ecx
LogInSkpP:
	pop	edx
	pop	eax
LogInSkp:
	popfd
	ret

LogFull:
	debug_out "XMS Logging buffer is full, log turned off till buffer cleared."
	mov	[XMSLogOn],0
	jmp	short LogInSkpP

EndProc XMS_Log_In

BeginProc XMS_Log_Out, PUBLIC

	pushfd
	cmp	[XMSLogOn],0
	je	short LogOutSkp
	push	eax
	push	edx
	mov	edx,[XMSCurLogStruc]
	or	edx,edx
	jnz	short XYZPD10
	debug_out "XMS logging on but no CurLogStruc in XMS_log_out"
XYZPD10:
	je	short LogOutSkpP
	mov	eax,dword ptr [esp+8]
	testreg eax,CF_Mask
	mov	ax,[ebp.Client_AX]
	jz	short NormOut
	mov	ax,0FFFFh
NormOut:
	mov	[edx.XMSLog_OutAX],ax
	mov	ax,[ebp.Client_BX]
	mov	[edx.XMSLog_OutBX],ax
	mov	ax,[ebp.Client_CX]
	mov	[edx.XMSLog_OutCX],ax
	mov	ax,[ebp.Client_DX]
	mov	[edx.XMSLog_OutDX],ax
LogOutSkpP:
	pop	edx
	pop	eax
LogOutSkp:
	popfd
	ret

EndProc XMS_Log_Out

BeginProc V86MMGR_XMS_Debug_Info, PUBLIC

	trace_out "*******************************************************************************"
	trace_out "                        X M S   D R I V E R   S T A T U S"
	trace_out " "
	Trace_Out "    ESC to skip XMS logging, anything else to look at XMS logging", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	NoDebXMSLog
DoLogAgain:
	trace_out "    XMS Logging is currently ",NO_EOL
	cmp	[XMSLogOn],0
	je	short LogIsOff
	trace_out "ON"
	jmp	short DoLogSel

LogIsOff:
	trace_out "OFF"
DoLogSel:
	trace_out "    Select desired logging activity:"
	trace_out "      [0]   - Turn Log OFF"
	trace_out "      [1]   - Turn Log ON"
	trace_out "      [2]   - Clear Logging buffer"
	trace_out "      [3]   - Display Logging buffer"
	trace_out "      [ESC] - Exit Logging Mode"
	trace_out "    ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short NoDebXMSLogAsk
	cmp	al,'0'
	jne	short TryOn
	mov	[XMSLogOn],0
	mov	[XMSCurLogStruc],0
	jmp	DoLogAgain

TryOn:
	cmp	al,'1'
	jne	short TryClr
	mov	[XMSLogOn],1
	jmp	DoLogAgain

TryClr:
	cmp	al,'2'
	jne	short TryDisp
	mov	[XMSLogTail],offset32 XMSLogBuff
	mov	edi,offset32 XMSLogBuff
	mov	ecx,(NUMXMSLOGS * (SIZE XMSLogStruc))/4
	xor	eax,eax
	cld
	rep	stosd
	mov	[XMSCurLogStruc],0
	jmp	DoLogAgain

TryDisp:
	cmp	al,'3'
	jne	short NoDebXMSLogAsk
	call	DisplayXMSLog
	jmp	DoLogAgain

NoDebXMSLogAsk:
	Trace_Out "    ESC to quit, anything else to Print XMS driver info", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	NoDebInfo
NoDebXMSLog:
	mov	eax,[XMSBaseStrucListHnd]
	trace_out "    XMS base structure LIST handle = #EAX"
	testmem [GlobalV86MFlags],Global_HMA
	jz	short NoGlobHMAD
	Trace_Out "          ******************* GLOBAL HMA USER ***********************"
	testmem [GlobalV86MFlags],Local_HMAA20
	jz	short NoGlobHMAD
	Trace_Out "                        A20 management is LOCAL"
NoGlobHMAD:
	mov	eax,[Global_A20_Enable_Cnt]
	trace_out "   Global_A20_Enable_Cnt = #EAX"
	movzx	ecx,[FreeUMBBaseCnt]
	jecxz	short NoUMBsG
	mov	esi,offset32 FreeUMBBase
GUMBLp:
	push	ecx
	movzx	eax,[esi.UMBBase_TrueStrtSeg]
	movzx	edx,[esi.UMBBase_StrtSeg]
	movzx	ecx,[esi.UMBBase_Size]
	trace_out "   Base Local UMB at seg #DX, size #CX paras, true start seg #AX"
	pop	ecx
	add	esi, SIZE UMBBase_Hand
	loop	GUMBLp
	jmp	short GUMBsDone

NoUMBsG:
	trace_out "   No Local UMBs available, FreeUMBBaseCnt == 0"
GUMBsDone:

	VMMCall Get_Cur_VM_Handle
Dump_Next_VM:
	call	V86MMGR_XMS_Dump_VM
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT NoDebInfo2
	Trace_Out "[ESC] to exit, any other key for next VM: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jnz	Dump_Next_VM
NoDebInfo2:
	Trace_Out "    ESC to quit, anything else to Print global XMS info data", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	NoDebInfo
	mov	esi, [ResXMSHndInfBase]
	mov	ecx, [ResXMSHndCnt]
	or	ecx,ecx
	jz	NoDebInfo
	xor	edx,edx
RDLp:
	trace_out "Res data info entry #DL - ",NO_EOL
	testmem [esi.XMS_Glbl_Flags],XMS_Glbl_F_Inuse
	jz	short RDNOTIU
	trace_out "IN USE ", NO_EOL
	testmem [esi.XMS_Glbl_Flags],XMS_Glbl_F_Imprt
	jz	short NotImprt
	trace_out "IMPRT ", NO_EOL
NotImprt:
	testmem [esi.XMS_Glbl_Flags],XMS_Glbl_F_Discd
	jz	short NotDiscd
	trace_out "DSCRD ", NO_EOL
NotDiscd:
	trace_out " "
	push	edx
	movzx	edx,[esi.XMS_Glbl_Handle]
	mov	eax,[esi.XMS_Glbl_Size]
	trace_out "    Handle #DX SIZE #EAX ",NO_EOL
	mov	eax,[esi.XMS_Glbl_Addr]
	movzx	edx,[esi.XMS_Glbl_Lock_Cnt]
	trace_out "LOCK CNT #DX ADDR #EAX"
	pop	edx
	jmp	short RDIU

RDNOTIU:
	trace_out "NOT IN USE"
RDIU:
	inc	edx
	add	esi,SIZE XMS_GlobalInfo
	dec	ecx
	jnz	RDLp
NoDebInfo:
	ret

EndProc V86MMGR_XMS_Debug_Info

BeginProc V86MMGR_XMS_Dump_VM

	trace_out "XMS State VM #EBX ", NO_EOL
	mov	esi,[V86_CB_Offset]
	mov	eax,[ebx.esi.V86_CB_MinXMSPages]
	mov	ecx,[ebx.esi.V86_CB_MaxXMSPages]
	trace_out "    Local Min #eax, Max #ecx"
	mov	eax,[ebx.esi.V86_CB_MinXMSPoolHand]
	mov	ecx,[ebx.esi.V86_CB_MinXMSPoolCrSz4k]
	trace_out "    Min Pool Handle #eax, Size left #ecx, Orig Size ",NO_EOL
	mov	ecx,[ebx.esi.V86_CB_MinXMSPoolOrSz4k]
	trace_out "#ECX"
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoXMS
	jz	short CheckHMA
	trace_out "    XMS is disabled in V86_CB_XMSEMSFlags"
CheckHMA:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoHMA
	jz	short CheckLoc
	trace_out "    HMA is disabled in V86_CB_XMSEMSFlags"
CheckLoc:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_XMSLocked
	jz	short CheckLimit
	trace_out "    XMS handles are LOCKED"
CheckLimit:
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_SetXMSLimit
	jz	short CheckDone
	trace_out "    XMS Limit is set"
CheckDone:
	mov	eax,[ebx.esi.V86_CB_XMSLocUMBHnd]
	or	eax,eax
	jz	short NolcUMBSet
	trace_out "    Local UMB map set up, handle #EAX"
	jmp	short NolcUMBDn

NolcUMBSet:
	trace_out "    No local UMB map set up"
NolcUMBDn:
	mov	edi,[ebx.esi.V86_CB_XMSBaseStrucHnd]
	or	edi,edi
	jz	NoXMSThisVMD
	trace_out "    **************** VM using XMS ****************"
	mov	eax,[edi.XMSTotal4kPgs]
	movzx	ecx,[edi.A20EnableCount]
	trace_out "    Total alloced 4k pages #eax, A20 En Count #cx, FLGS -- ", NO_EOL
	testmem [edi.XMSFlags],A20_GlobalEnabled
	jz	short NoGlob
	trace_out "A20GLBL ", NO_EOL
NoGlob:
	testmem [edi.XMSFlags],HasLocalHMA
	jz	short NoLocHMAD
	trace_out "LOCHMA ", NO_EOL
NoLocHMAD:
	trace_out " "
	lea	esi,[edi.XMSHandleTable]
	mov	ecx,MAX_XMS_HANDLES_PER_VM
HandLP:
	cld
	lodsd
	or	eax,eax
	jz	short NoXMSHand
	push	esi
	mov	esi,eax
	movzx	edx,[esi.Res_XMS_Handle]
	trace_out "    Handle #dx = #esi"
	Trace_Out "      [ESC] to skip, any other key to dump handle", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short NoXMSHandP

	call	V86MMGR_XMS_Dump_Handle

NoXMSHandP:
	pop	esi
NoXMSHand:
	loop	HandLP
	mov	esi,[edi.AllocedUMBsList]
	or	esi,esi
	jz	short NoUMBs
UMBLp:
	trace_out "      UMB #ESI, ",NO_EOL
	movzx	eax,[esi.UMB_StrtSeg]
	movzx	edx,[esi.UMB_Size]
	trace_out "at seg #AX, size #DX paras"
	mov	esi,[esi.UMB_Next]
	or	esi,esi
	jnz	short UMBLp
	jmp	short UMBsDone

NoUMBs:
	trace_out "    No UMBs allocated"
UMBsDone:
	ret

NoXMSThisVMD:
	trace_out "    **************** VM Not using XMS ****************"
	ret

EndProc V86MMGR_XMS_Dump_VM

BeginProc V86MMGR_XMS_Dump_Handle

	pushad
	mov	eax,[esi.W386MemHand]
	mov	edx,[esi.W386MemHandLaddr]
	mov	ecx,[esi.HandSize4k]
	trace_out "      MHnd #eax, Ladd #edx, 4k Sz #ecx, ", NO_EOL
	mov	eax,[esi.HandSizeAlloced]
	trace_out "Aloc 1k Sz #eax"
	trace_out "      FLAGS -- ", NO_EOL
	movzx	eax,[esi.HandFlgs]
	testreg eax,HF_IsZeroLength
	jz	short NotZero
	trace_out "ISZEROLENGTH ", NO_EOL
NotZero:
	trace_out " "
	popad
	ret

EndProc V86MMGR_XMS_Dump_Handle

ENDIF

VxD_CODE_ENDS

	END
