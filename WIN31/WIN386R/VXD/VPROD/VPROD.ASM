PAGE 58,132
;******************************************************************************
TITLE VPROD.ASM - Virtual Profiler Device for Windows/386
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	VPROD.ASM - Virtual Profiler Device for Windows/386
;
;   Version:	1.00
;
;   Date:	11-Nov-1988
;
;   Author:	JEM
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   11-Nov-1988 JEM Initial version.
;   06-Oct-1989 FJ  Switch to WIN386's PSP for DOS calls with file handles.
;   19-Oct-1989 FJ  Fix up VM_Terminate and VM_Not_Executeable code.
;
;==============================================================================
;
;   DESCRIPTION:
;
;	This "device" provides a way to profile Virtual Machines under
;	Windows/386 by sampling the VM's CS:IP value at user defined
;	intervals.  The CS:IP data is written to a disk file for analysis
;	by another program.
;
;	In addition to recording CS:IP samples, the profiler will also
;	trap and record segment definition/destruction information from
;	Windows so the analysis program can correlate CS:IP values to
;	modules and segments.
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

.sall
.xlist
IFDEF	DBCS
	INCLUDE	dbcs.inc
ENDIF	; DBCS
	INCLUDE VMM.Inc
	INCLUDE VTD.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSYS.Inc
	INCLUDE Shell.Inc
.list


;******************************************************************************
;		V I R T U A L	D E V I C E   D E C L A R A T I O N
;******************************************************************************


Declare_Virtual_Device VPROD 1, 0, VPROD_Control, VPROD_Device_ID, VPROD_Init_Order


;******************************************************************************
;			       E Q U A T E S
;******************************************************************************


MIN_CSIP_SIZE	equ	1			; CS:IP buffer can be from 1 -
MAX_CSIP_SIZE	equ	1024			;  1 M (we round to 4k pages)
DEF_CSIP_SIZE	equ	64			; Default is 64K
DEF_CSIP_LIMIT	equ	DEF_CSIP_SIZE SHL 10	; Output Limit defaults to CSIP
						;   (but in bytes not K)

MIN_SEG_SIZE	equ	1			; SEG buffer can be from 1 -
MAX_SEG_SIZE	equ	1024			;  1 M (also rounded to 4K)
DEF_SEG_SIZE	equ	4			; Default is 4K

MIN_SAMPLE_RATE equ	1			; Sampling rate range is
MAX_SAMPLE_RATE equ	1000			;  1 - 1000 milliseconds
DEF_SAMPLE_RATE equ	2			; Default is 2 ms


; Segment Info record types

Seg_Load	equ	0			; Segment Load function
Seg_Move	equ	1			; Segment Move function
Seg_Free	equ	2			; Segment Free function


MpxInt		equ	2Fh			; Multiplex Int #
ProMpxID	equ	45h			; Profiler Multiplex ID
Pro386Installed equ	02h			; Win/386 Profiler Installed


DOS_Cur_Drive	equ	19h			; DOS Get Current Drive
DOS_Create_File equ	3Ch			;  "  Create File service
DOS_Open_File	equ	3Dh			;  "  Open File
DOS_Close_File	equ	3Eh			;  "  Close File
DOS_Write_File	equ	40h			;  "  Write File
DOS_Seek	equ	42h			;  "  Set File Pointer (seek)
DOS_Cur_Dir	equ	47h			;  "  Get Current Directory

WRITE_MODE	equ	01h			; DOS Open file for write
SEEK_END	equ	02h			; DOS seek from end of file


;******************************************************************************
;		       D A T A	 S T R U C T U R E S
;******************************************************************************

; Define Structure of VPROD's Control Block Extension

CB_Struc STRUC

CB_CSIP_Buf_Handle	dd	?		; Handle for CS:IP buffer
CB_CSIP_Buf_Addr	dd	?		; Address of CS:IP buffer
CB_CSIP_Buf_Ptr 	dd	?		; Current loc within buffer
CB_CSIP_Buf_Limit	dd	?		; End of buffer offset

CB_SEG_Buf_Handle	dd	?		; Handle for Seg info buffer
CB_SEG_Buf_Addr 	dd	?		; Address of Seg info buffer
CB_SEG_Buf_Ptr		dd	?		; Current loc within buffer
CB_SEG_Buf_Limit	dd	?		; End of buffer offset

CB_CSIP_Out_Limit	dd	?		; CS:IP output limit in bytes
CB_CSIP_Written 	dd	?		; # bytes CS:IP data written

CB_Sample_Count 	dd	?		; CS:IP Sample Count

CB_Timer_Handle 	dd	?		; Handle for VM's timeout ctr

CB_Flags		db	?		; Status Flags
CB_Terminated 		db	?		; set by VM_Terminate

CB_CSIP_Created 	db	?		; CS:IP file created flag
CB_SEG_Created		db	?		; Seg info file created flag

CB_Sample_Rate		dw	?		; Sampling rate in milliseconds

CB_CSIP_Buf_nPages	dw	?		; CS:IP buffer size in Pages
CB_SEG_Buf_nPages	dw	?		; SEG info buffer size in Pages

CB_CSIP_Buf_Size	dw	?		; CS:IP buffer size in K
CB_SEG_Buf_Size 	dw	?		; Seg info buffer size in K

CB_CSIP_FileName	db	81 DUP (?)	; Fully qualified CS:IP name
CB_SEG_FileName 	db	81 DUP (?)	; Fully qualified SEG filename

CB_Struc ENDS


; CB_Flags Values

SEG_BUF_ALLOCATED	equ	01h		; SEGment buffer exists for VM
CSIP_BUF_ALLOCATED	equ	02h		; CS:IP buffer exists for VM
CSIP_NEEDS_FLUSH	equ	04h		; Need to Flush CS:IP buffer
CSIP_LIMIT_REACHED	equ	08h		; CS:IP output limit reached
SAMPLING_CSIP		equ	10h		; Sampling of CS:IP is enabled
NESTED_DOS		equ	20h		; DOS is working for profiler

;---------------------------------------------------------------------------

; Define Structure of CS:IP Sample Record

CSIP_Rec STRUC
IP_Value	dw	?			; IP register value (16 bits)
CS_Value	dw	?			; CS register value
CSIP_Rec ENDS

CSIP_REC_SIZE	equ	SIZE CSIP_Rec		; CS:IP data record size

SEG_REC_SIZE	equ	200			; Segment buffer slack space


;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VxD_DATA_SEG

Next_Debug_Int_CS   dd	?
Next_Debug_Int_EIP  dd	?

Next_Mpx_Int_CS     dd	?
Next_Mpx_Int_EIP    dd	?

CB_Offset	dd	?		; Our offset into VM control blk

Global_Flags	db	?		; Global Flags (to all VMs)
		db	3 DUP (?)	; waste some space

INT_RATE_SET	equ	01h		; Global flag for system interrupt rate


Pro_Service	equ	this dword	; Profiler Mplx Int Service Table

		dd	OFFSET32 Pro_Ins_Chk	  ; 0
		dd	OFFSET32 Pro_Setup	  ; 1
		dd	OFFSET32 Pro_Sample_Rate  ; 2
		dd	OFFSET32 Pro_Start	  ; 3
		dd	OFFSET32 Pro_Stop	  ; 4
		dd	OFFSET32 Pro_Clear	  ; 5
		dd	OFFSET32 Pro_Flush	  ; 6
		dd	OFFSET32 Pro_Finish	  ; 7
		dd	OFFSET32 Pro_Define	  ; 8

Max_Pro_Service equ   (($ - Pro_Service) / 4) - 1

CSIP_fn 	db	'csips.dat',0
SIZE_CSIP_fn	equ	$ - CSIP_fn

SEG_fn		db	'segentry.dat',0
SIZE_SEG_fn	equ	$ - SEG_fn

VPROD_Caption	db	'Profiler',0
No_Flush_Msg	db	'VM terminated abnormally. Profiler data may '
		db	'have been lost.',0

WIN386_PSP_Selector	dw	?
Saved_PSP_Selector	dw	?

VxD_DATA_ENDS


;******************************************************************************
;		   I N I T I A L I Z A T I O N	 C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   Device_Init
;
;   DESCRIPTION:
;	This procedure allocates a portion of the VM control block and
;	Hooks into the PM and V86 Int vectors to be watched.  It also
;	initializes the profiler control block and SEGment buffer for the
;	System (Windows) VM.
;
;   ENTRY:
;	EBX = Sys_VM_Handle
;
;   EXIT:
;	Carry clear (no error)
;
;   USES:
;	EAX, ESI, EDI, Flags
;
;==============================================================================

BeginProc VPROD_Device_Init

	xor	al,al				; clear flags
	mov	Global_Flags,al

;  Get the WIN386 PSP, and make a selector for it
;		The file handles during I/O will be in this PSP

	VMMcall	Get_PSP_Segment		; real-mode seg. now in EAX
	shl	eax,4
	VMMcall _BuildDescriptorDWORDs, <eax, 0FFh, RW_Data_Type, D_GRAN_BYTE,0>
	VMMcall _Allocate_GDT_Selector, <edx, eax, 0 >

	test	ax,ax			; Is selector 0 ?
	jz	VPROD_DevInit_Err	;	Y: error in allocation

	mov	[WIN386_PSP_Selector], ax ;	N: selector is valid, keep it
	

;  Allocate profiler area in VM's control block

	VMMcall _Allocate_Device_CB_Area, <<SIZE CB_Struc>, 0>

	mov	[CB_Offset], eax		; Save profiler CB offset


;  Hook PM Debug Service Int to get Windows Segment Calls

	mov	eax, Debug_Serv_Int
	VMMcall Get_PM_Int_Vector
	mov	[Next_Debug_Int_CS], ecx
	mov	[Next_Debug_Int_EIP], edx

	mov	esi, OFFSET32 PM_Debug_Int
	VMMcall Allocate_PM_Call_Back

	movzx	edx, ax
	mov	ecx, eax
	shr	ecx, 16
	mov	eax, Debug_Serv_Int
	VMMcall Set_PM_Int_Vector


;  Hook Multiplex Interrupt -- it's the profiler/application interface

	mov	eax,MpxInt			; V86 mode
	mov	esi,OFFSET32 Mpx_Int
	VMMcall Hook_V86_Int_Chain

	mov	eax, MpxInt
	VMMcall Get_PM_Int_Vector
	mov	[Next_Mpx_Int_CS], ecx
	mov	[Next_Mpx_Int_EIP], edx

	mov	esi, OFFSET32 PM_Mpx_Int
	VMMcall Allocate_PM_Call_Back

	movzx	edx, ax
	mov	ecx, eax
	shr	ecx, 16
	mov	eax, MpxInt
	VMMcall Set_PM_Int_Vector


;  Initialize System (Windows) VM control block & allocate SEG buffer for it

	mov	edi,ebx
	add	edi,[CB_Offset] 	; EDI -> Profiler's CB extension

	call	VPROD_VM_Init

	call	Setup_SEG_Buffer

	clc				; Successful initialization
	ret

VPROD_DevInit_Err:

	Trace_Out "VPROD: GDT allocation failed."

	stc				; initialization failed
	ret

EndProc VPROD_Device_Init


VxD_ICODE_ENDS


;******************************************************************************
;			      M A I N	C O D E
;******************************************************************************

VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   VPROD_Control
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Control ID
;
;   EXIT:
;	Either jumps to service routine or ignores the control call and
;	returns with carry clear (no error).
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VPROD_Control

	Control_Dispatch Device_Init,	     VPROD_Device_Init
	Control_Dispatch VM_Init,	     <SHORT VPROD_VM_Init>
	Control_Dispatch VM_Suspend,	     VPROD_VM_Suspend
	Control_Dispatch VM_Resume,	     VPROD_VM_Resume
	Control_Dispatch VM_Terminate,       VPROD_VM_Terminate
	Control_Dispatch SYS_VM_Terminate,   VPROD_VM_Terminate
	Control_Dispatch VM_Not_Executeable, VPROD_VM_Not_Executeable
	Control_Dispatch System_Exit,        VPROD_VM_Not_Executeable

	clc
	ret

EndProc VPROD_Control

VxD_LOCKED_CODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   VPROD_VM_Init
;
;   DESCRIPTION:
;	Initialize the profiler for a new VM.  Basically, just initialize
;	the profiler's area of the VM's control block with default values.
;
;   ENTRY:
;	EBX = Handle to new VM
;
;   EXIT:
;
;   USES:
;	EAX, Flags
;
;==============================================================================


BeginProc VPROD_VM_Init

	Assert_VM_Handle ebx

	push	edi

	mov	edi,ebx
	add	edi,[CB_Offset] 		; EDI -> Profiler's CB extension


; Initialize buffer sizes to default values

	mov	[edi.CB_CSIP_Buf_Size],DEF_CSIP_SIZE		; in k bytes
	mov	[edi.CB_CSIP_Buf_nPages],(DEF_CSIP_SIZE+3)/4	; in 4k pages

	mov	[edi.CB_SEG_Buf_Size],DEF_SEG_SIZE		; in k bytes
	mov	[edi.CB_SEG_Buf_nPages],(DEF_SEG_SIZE+3)/4	; in 4k pages

	mov	[edi.CB_CSIP_Out_Limit],DEF_CSIP_LIMIT		; in bytes
	mov	[edi.CB_CSIP_Written],0 			; in bytes

; Initialize other control block fields

	mov	[edi.CB_Sample_Rate],DEF_SAMPLE_RATE

	xor	eax,eax

	mov	[edi.CB_Sample_Count],eax	; No samples

	mov	[edi.CB_CSIP_Buf_Ptr],eax	; No buffers
	mov	[edi.CB_CSIP_Buf_Addr],eax

	mov	[edi.CB_SEG_Buf_Ptr],eax
	mov	[edi.CB_SEG_Buf_Addr],eax

	mov	[edi.CB_Flags],al		; State is clear
	mov	[edi.CB_CSIP_Created],al	; CSIP file not created
	mov	[edi.CB_SEG_Created],al 	; SEGment file not created

	mov	[edi.CB_CSIP_FileName],al	; Filenames not initialized
	mov	[edi.CB_SEG_FileName],al

	pop	edi

	clc
	ret

EndProc VPROD_VM_Init


;******************************************************************************
;
;   VPROD_VM_Terminate
;
;   DESCRIPTION:
;	This procedure is invoked whenever a VM (including the SYS VM) is 
;       terminating.  The profiler uses this information to stop profiling
;	(if it is still on) and to flush the buffers (again: only if this
;	has not yet been done).
;	A flag is set to indicate that VM_Terminate was called (used in
;	VM_Not_Executeable)
;
;   ENTRY:
;	EBX = Handle to terminating VM (current VM)
;
;   EXIT:
;
;   USES:
;	EAX, ECX, EDX, EDI, Flags
;
;==============================================================================


BeginProc VPROD_VM_Terminate

	Assert_Cur_VM_Handle ebx

	mov	edi,ebx
	add	edi,[CB_Offset] 		; EDI -> profiler's CB extension

	test	[edi.CB_Flags], SEG_BUF_ALLOCATED ; Q: Are we profiling?
	jz	SHORT VPROD_VM_Term_End		  ;    N: Nothing to do!

	call	Pro_Stop			; stop sampling if on

	call	Pro_Flush			; flush buffers

	mov	[edi.CB_Terminated], 1		; set flag to TRUE

VPROD_VM_Term_End:
	ret

EndProc VPROD_VM_Terminate



;******************************************************************************
;
;   VPROD_VM_Not_Executeable
;
;   DESCRIPTION:
;	This procedure is invoked whenever a VM (including the SYS VM) is 
;       terminating. (this call is usually preceded by a VM_Terminate call).
;	The procedure "cleans up": releases the CSIP and SEGENTRY buffers.
;	The buffers should have been flushed during VM_Terminate. If this
;	has not been called (ie: VM was crashed), we must stop profiling
;	and alert the user that data was lost (we can not flush at this 
;	point since the VM can no longer execute).
;
;   ENTRY:
;	EBX = Handle to terminating VM
;
;   EXIT:
;
;   USES:
;	EAX, ECX, EDX, EDI, Flags
;
;==============================================================================


BeginProc VPROD_VM_Not_Executeable

	Assert_VM_Handle ebx

	mov	edi,ebx
	add	edi,[CB_Offset] 		; EDI -> profiler's CB extension

	test	[edi.CB_Flags], SEG_BUF_ALLOCATED ; Q: Are we profiling?
	jz	SHORT VPROD_VM_Not_Exec_End 	  ;    N: Nothing to do!

; Profiling has probably already been stopped, unless VM_Terminate did not
; occur. Just to make sure, call again.
	call	Pro_Stop			; stop sampling if on

	call	Release_CSIP_Buffer		; free the CS:IP buf (if one)

	call	Release_SEG_Buffer		; free the SEGment buf (if one)

	test	[edi.CB_Terminated], 1		; was VM_Terminate called?
	jnz	SHORT VPROD_VM_Not_Exec_End	;    Y. Good, we are finished.

; No, VM_Terminate was not called (VM crashed perhaps?). Alert user that
; data may be lost (no flush was done).

	push	ebx				; save VM handle
	VMMCall	Get_Sys_VM_Handle		; SYS VM puts up message
	
	mov	eax, (MB_OK + MB_ICONHAND)	; flags
	mov	ecx, OFFSET32 No_Flush_Msg
	mov	edi, OFFSET32 VPROD_Caption

	VxDcall	SHELL_SYSMODAL_Message		; put up dialog box

	pop	ebx				; restore VM handle

VPROD_VM_Not_Exec_End:
	ret

EndProc VPROD_VM_Not_Executeable




;******************************************************************************
;
;   VPROD_VM_Suspend
;
;   DESCRIPTION:
;	This procedure releases the memory lock on the VM's profiling buffers
;	when the VM is suspended.
;
;   ENTRY:
;	EBX = Handle to suspended VM
;
;   EXIT:
;
;   USES:
;	EAX, ECX, EDX, EDI, Flags
;
;==============================================================================


BeginProc VPROD_VM_Suspend

	Assert_VM_Handle ebx

	mov	edi,ebx
	add	edi,[CB_Offset] 		; EDI -> profiler's CB extension


; Unlock the CS:IP buffer (if any)

	test	[edi.CB_Flags],CSIP_BUF_ALLOCATED
	jz	SHORT VS_no_csip

	movzx	eax,[edi.CB_CSIP_Buf_nPages]

	VMMCall _PageUnlock,<[edi.CB_CSIP_Buf_Handle],eax,0,0>	; Unlock CSIP

IFDEF	DEBUG
	or	eax,eax
	jz	SHORT VS_csip_ok

	Debug_Out "VPROD - CSIP buffer did not PageUnlock!"
VS_csip_ok:
ENDIF


; Unlock the SEGment buffer (if any)

VS_no_csip:
	test	[edi.CB_Flags],SEG_BUF_ALLOCATED
	jz	SHORT VS_no_seg

	movzx	eax,[edi.CB_SEG_Buf_nPages]

	VMMCall _PageUnlock,<[edi.CB_SEG_Buf_Handle],eax,0,0>	; Unlock SEG

IFDEF	DEBUG
	or	eax,eax
	jz	SHORT VS_seg_ok

	Debug_Out "VPROD - SEG buffer did not PageUnlock!"
VS_seg_ok:
ENDIF

VS_no_seg:
	ret

EndProc VPROD_VM_Suspend


;******************************************************************************
;
;   VPROD_VM_Resume
;
;   DESCRIPTION:
;	This procedure locks VM's profiling buffers when the VM is resumed.
;
;   ENTRY:
;	EBX = Handle to suspended VM
;
;   EXIT:
;
;   USES:
;	EAX, ECX, EDX, EDI, Flags
;
;==============================================================================


BeginProc VPROD_VM_Resume

	Assert_VM_Handle ebx

	mov	edi,ebx
	add	edi,[CB_Offset] 		; EDI -> profiler's CB extension


; Lock the CS:IP buffer (if any)

	test	[edi.CB_Flags],CSIP_BUF_ALLOCATED
	jz	SHORT VR_no_csip

	movzx	eax,[edi.CB_CSIP_Buf_nPages]

	VMMCall _PageLock,<[edi.CB_CSIP_Buf_Handle],eax,0,0>	; Lock CSIP

IFDEF	DEBUG
	or	eax,eax
	jz	SHORT VR_csip_ok

	Debug_Out "VPROD - CSIP buffer did not PageLock!"
VR_csip_ok:
ENDIF


; Lock the SEGment buffer (if any)

VR_no_csip:
	test	[edi.CB_Flags],SEG_BUF_ALLOCATED
	jz	SHORT VR_no_seg

	movzx	eax,[edi.CB_SEG_Buf_nPages]

	VMMCall _PageLock,<[edi.CB_SEG_Buf_Handle],eax,0,0>	; Lock SEG

IFDEF	DEBUG
	or	eax,eax
	jz	SHORT VR_seg_ok

	Debug_Out "VPROD - SEG buffer did not PageLock!"
VR_seg_ok:
ENDIF

VR_no_seg:
	ret

EndProc VPROD_VM_Resume


;******************************************************************************
;
;   PM_Debug_Int
;
;   DESCRIPTION:
;	This procedure is the hook for the PM Debug Service Interrupt.	It's
;	used to collect Windows segment information headed for the debugger.
;	If the current VM is being profiled, the segment information is put
;	into the segment info buffer.  If the buffer fills, it can be flushed
;	now since Windows only makes these calls when DOS is not in a critical
;	section.
;
;	This routine will also flush the CS:IP buffer if necessary, as that
;	cannot be done while sampling since DOS may be in a critical state.
;
;	The routine will also look for the DS_DebLoaded call. This call is
;	made by the kernel to determine if segment info should be sent out.
;	VPROD always replies "yes" to this (even if debugger is not present),
;	so that it is sure to get the segment info. For this function, the
;	interrupt must not be passed down the chain.
;
;   ENTRY:
;	EAX = Interrupt #
;	EBX = Current VM Handle
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc PM_Debug_Int, High_Freq

	movzx	eax,[ebp.Client_AX]

	cmp	eax, DS_DebLoaded	; Q: is the kernel testing for Deb386?
	je	SHORT PM_Dbg_DebLoad 	;    Y: go answer "Yes I'm here!"
					;    N: this may be info for us...

; Is this VM being profiled?

	mov	edi,[CB_Offset]
	add	edi,ebx 			; EDI -> CB extension

	test	[edi.CB_Flags],SEG_BUF_ALLOCATED	; ignore the Int if
	jz	SHORT PM_Dbg_skip			;   not profiling VM


; Process the Int if this is a Windows Segment Info call

	mov	edx,edi 			; edi may get used

	cmp	ax,DS_LoadSeg			; Windows Load Segment call?
	jnz	SHORT PM_not_load


	; Put a Segment Load record in the buffer

	call	Load_Segment			; common code to do this one

	jmp	SHORT PM_Dbg_done


PM_not_load:
	cmp	ax,DS_MoveSeg
	jnz	SHORT PM_not_move


	; Put a Segment Move record in the buffer

	mov	ax,Seg_Move
	call	Setup_Next_SEG_Rec

	mov	ax,[ebp.Client_BX]		; old segment value
	stosw
	mov	ax,[ebp.Client_CX]		; new segment value
	stosw

	jmp	SHORT PM_Dbg_done


PM_not_move:
	cmp	ax,DS_FreeSeg
	jnz	SHORT PM_Dbg_skip


	; Put a Segment Free record in the buffer

	mov	ax,Seg_Free
	call	Setup_Next_SEG_Rec

	mov	ax,[ebp.Client_BX]		; segment value
	stosw


PM_Dbg_done:
	mov	[edx.CB_SEG_Buf_Ptr],edi	; update buffer pointer &
	mov	edi,edx 			; restore semi-standard CB ptr


; Take this opportunity to flush the CS:IP buffer if it needs it

	test	[edi.CB_Flags],CSIP_NEEDS_FLUSH
	jz	SHORT PM_Dbg_skip

	call	Flush_CSIP_Buffer


PM_Dbg_skip:
	mov	ecx, [Next_Debug_Int_CS]
	mov	edx, [Next_Debug_Int_EIP]	; always pass this int down
	VMMjmp	Simulate_Far_Jmp		;   the chain

PM_Dbg_DebLoad:
	mov	[ebp.Client_AX], DS_DebPresent	; Yes, send info to Deb386!
	VMMjmp	Simulate_Iret			; do not go down int. chain

EndProc PM_Debug_Int


;******************************************************************************
;
;   Load_Segment
;
;   DESCRIPTION:
;	This procedure stores a Load/Define Segment record into the
;	current SEGment info buffer.
;
;   ENTRY:
;	EBP -> Client Register Frame
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;	EDI -> next byte in SEG buffer after Load/Define record
;
;   USES:
;	EAX, ESI, Flags
;
;==============================================================================


BeginProc Load_Segment, High_Freq

	mov	ax,Seg_Load			; record type
	call	Setup_Next_SEG_Rec		; find record's spot in buffer

	mov	ax,[ebp.Client_BX]		; Segment #
	stosw
	mov	ax,[ebp.Client_CX]		; Segment val/selector
	stosw
	mov	ax,[ebp.Client_DX]		; Instance #
	stosw
	mov	ax,[ebp.Client_SI]		; Code or data boolean
	and	ax,1				; only 1 bit
	stosw

	Client_Ptr_Flat esi, ES, DI		; ESI = Ring 0 offset of name

LS_mov_mod:					; Copy up to and including
	lodsb					; the ending 0
	stosb
	or	al,al
	jnz	SHORT LS_mov_mod

	ret

EndProc Load_Segment


;******************************************************************************
;
;   Setup_Next_SEG_Rec
;
;   DESCRIPTION:
;	This procedure gets ready to store the next Windows SEGment info
;	record into the SEG buffer.  If necessary, the buffer will be
;	flushed.
;
;   ENTRY:
;	AX  =  Record type
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;	EDI -> location in buffer for rest of the SEG record.
;	       Record type & # CS:IP samples already stored.
;
;   USES:
;	Flags
;
;==============================================================================


BeginProc Setup_Next_SEG_Rec, High_Freq

	push	eax

	call	Setup_FileNames 		; make sure buffer has a name

	mov	eax,[edi.CB_SEG_Buf_Ptr]	; SEG buffer need flushing?
	cmp	eax,[edi.CB_SEG_Buf_Limit]
	jbe	SHORT SNS_in_lim

	call	Flush_SEG_Buffer

SNS_in_lim:


; All records get # CS:IP samples, so do it now

	cld
	mov	eax,[edi.CB_Sample_Count]	; # CS:IP samples
	mov	edi,[edi.CB_SEG_Buf_Ptr]	; where to stick it
	stosd

	pop	eax				; get back & store record type
	stosw

	ret

EndProc Setup_Next_SEG_Rec


;******************************************************************************
;
;   PM_Mpx_Int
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

BeginProc PM_Mpx_Int

	call	Mpx_Int
	jnc	SHORT PMI_Eat_Int
	mov	ecx, [Next_Mpx_Int_CS]
	mov	edx, [Next_Mpx_Int_EIP]
	VMMjmp	Simulate_Far_Jmp

PMI_Eat_Int:
	VMMjmp	Simulate_Iret

EndProc PM_Mpx_Int


;******************************************************************************
;
;   Mpx_Int
;
;   DESCRIPTION:
;	This procedure is the hook for V86 and PM Int Mpx interrupts.  This
;	the multiplex interrupt which is used for the profiler/applications
;	interface.
;
;   ENTRY:
;	EAX = Interrupt #
;	EBX = Current VM Handle
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	EAX, EDI, Flags
;
;==============================================================================

BeginProc Mpx_Int, High_Freq

	Assert_Cur_VM_Handle ebx

	mov	edi,[CB_Offset] 		; EDI -> CB extension
	add	edi,ebx


; Is this a Profiler call?

	movzx	eax,[ebp.Client_AX]
	cmp	ah,ProMpxID
	jnz	SHORT MPX_not_pro


; Do whatever function the user desires

	and	ax,0FFh 			; AL = function

	cmp	ax,Max_Pro_Service		; Is the request within range?
	ja	SHORT MPX_not_pro

	call	Pro_Service[eax*4]		; go service the request

	clc					; We processed it, don't
	ret					;   pass it on

MPX_not_pro:					; pass it on down the chain
	stc
	ret

EndProc Mpx_Int


;******************************************************************************
;
;   Pro_Ins_Chk
;
;   DESCRIPTION:
;	This procedure handles installation checks from the target application.
;	If we get here, return Pro386Installed to the app.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	EAX
;
;==============================================================================

BeginProc Pro_Ins_Chk

	Assert_VM_Handle ebx

	mov	al,Pro386Installed	; If we get here, we are installed!
	mov	[ebp.Client_AL],al
	ret

EndProc Pro_Ins_Chk


;******************************************************************************
;
;   Pro_Setup
;
;   DESCRIPTION:
;	The procedure is invoked by a target application in order to
;	specify non-default profiling parameters.  The following profiling
;	parameters are set with this call:
;
;		client BX = Size of CS:IP buffer in K
;		client CX = CS:IP output limit	 in K
;
;	If any of the values are out of range, that value will not be changed.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc Pro_Setup

	Assert_VM_Handle ebx


; Set the CS:IP buffer size

	test	[edi.CB_Flags],CSIP_BUF_ALLOCATED	; Can't size if
	jnz	SHORT PS_done				; already allocated

	movzx	eax,[ebp.Client_BX]		; BX = size of CS:IP buf in K

	cmp	eax,MIN_CSIP_SIZE		; is it in range?
	jb	SHORT PS_lim
	cmp	eax,MAX_CSIP_SIZE
	ja	SHORT PS_lim

	add	eax,3				; convert K to # Pages
	shr	eax,2
	mov	[edi.CB_CSIP_Buf_nPages],ax

	shl	eax,2				; Pages back to K
	mov	[edi.CB_CSIP_Buf_Size],ax


; Set the CS:IP Output Limit size

PS_lim:
	movzx	eax,[ebp.Client_CX]		; CX = CS:IP output limit in K
	shl	eax,10				; convert to bytes
	mov	[edi.CB_CSIP_Out_Limit],eax

PS_done:
	ret

EndProc Pro_Setup


;******************************************************************************
;
;   Pro_Sample_Rate
;
;   DESCRIPTION:
;	This procedure sets the sampling rate to the value in the clients
;	CX register.  If the client sampling rate is out of range, the
;	current rate will be left unchanged.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	EAX, EDX, ESI, Flags
;
;==============================================================================

BeginProc Pro_Sample_Rate

	Assert_VM_Handle ebx


; Save sampling rate in VM's control block

	movzx	eax,[ebp.Client_CX]		; range check
	cmp	ax,MIN_SAMPLE_RATE
	jb	SHORT PSR_same_rate

	cmp	ax,MAX_SAMPLE_RATE
	ja	SHORT PSR_same_rate

	movzx	ecx,[edi.CB_Sample_Rate]	; old value
	mov	[edi.CB_Sample_Rate],ax 	; new value


; If the rate changed, and currently sampling, reset the time out

	cmp	eax,ecx 			; same rate as before?
	jz	SHORT PSR_same_rate

	test	[edi.CB_Flags],SAMPLING_CSIP	; actually sampling?
	jz	SHORT PSR_same_rate

	call	Pro_Stop			; easy way to reset
	call	Pro_Start			;   sampling time out

PSR_same_rate:
	ret

EndProc Pro_Sample_Rate


;******************************************************************************
;
;   Pro_Start
;
;   DESCRIPTION:
;	This procedure starts the sampling/recording of CS:IP values
;	for the VM.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	EAX, EDX, ESI, Flags
;
;==============================================================================

BeginProc Pro_Start

	Assert_VM_Handle ebx


; Initialize buffers if we haven't done so already

	call	Setup_CSIP_Buffer
	jc	SHORT PST_no_go

	call	Setup_SEG_Buffer
	jc	SHORT PST_no_go


;  Speed up the system interrupt rate if this is the first time -- it's only
;  done the first time some VM wants to profile so the user doesn't have to
;  pay the performance penalty if not profiling.

PST_chk_rate:
	test	Global_Flags,INT_RATE_SET
	jnz	SHORT PST_go_ahead

	mov	eax,1				; system interrupt rate to 1 ms
	VxDCall VTD_Begin_Min_Int_Period	; so we get acurate timings
	%OUT JIM, You will want to call "VTD_End_Min_Int_Period" with EAX = 1 also
	%OUT when don't need a 1ms interrupt any more.

	or	Global_Flags,INT_RATE_SET


; Profiling is being turned on, setup a VM timeout counter to sample CS:IP

PST_go_ahead:
	test	[edi.CB_Flags],SAMPLING_CSIP	; already sampling?
	jnz	SHORT PST_no_go 		; yes, don't need to start now

	or	[edi.CB_Flags],SAMPLING_CSIP	; sampling now...

	%OUT This may change some day

	movzx	eax,[edi.CB_Sample_Rate]
	mov	edx,ebx 			; reference data = VM handle
	mov	esi,OFFSET32 Sample_CSIP	  ; call back routine
	VMMcall Set_VM_Time_Out


; Save VM's timeout counter handle in Control Block

	mov	[edi.CB_Timer_Handle],esi

PST_no_go:
	ret

EndProc Pro_Start


;******************************************************************************
;
;   Pro_Stop
;
;   DESCRIPTION:
;	This procedure stops the sampling/recording of CS:IP values
;	for the VM.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	EAX, EDX, ESI, Flags
;
;==============================================================================

BeginProc Pro_Stop

	Assert_VM_Handle ebx


; Disable CS:IP sampling

	test	[edi.CB_Flags],SAMPLING_CSIP	; actually sampling?
	jz	SHORT PSP_cant_stop		; no, then don't stop

	and	[edi.CB_Flags], NOT SAMPLING_CSIP	; not sampling now

	xor	esi,esi 			; cancel any pending time out
	xchg	esi,[edi.CB_Timer_Handle]	;   (also clears timeout handle)
	VMMCall Cancel_Time_Out

PSP_cant_stop:
	ret

EndProc Pro_Stop


;******************************************************************************
;
;   Pro_Clear
;
;   DESCRIPTION:
;	This procedure clears the VM's CS:IP buffer.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc Pro_Clear

	Assert_VM_Handle ebx


; Clear the CS:IP buffer--SEGment info stays

	mov	eax,[edi.CB_CSIP_Buf_Addr]		; reset to begining
	mov	[edi.CB_CSIP_Buf_Ptr],eax

	and	[edi.CB_Flags], NOT CSIP_NEEDS_FLUSH	; can't need it now

	ret

EndProc Pro_Clear


;******************************************************************************
;
;   Pro_Flush
;
;   DESCRIPTION:
;	This procedure flushes the CS:IP and SEG buffers to disk.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Pro_Flush

	Assert_VM_Handle ebx

	call	Flush_CSIP_Buffer		; Flush CS:IP buffer

	call	Flush_SEG_Buffer		; Flush SEG buffer

cant_flush:
	ret

EndProc Pro_Flush


;******************************************************************************
;
;   Pro_Finish
;
;   DESCRIPTION:
;	This procedure is the final clean-up to be invoked after profiling
;	a VM.  It stops sampling, flushes the buffers to disk, releases
;	the buffer space to the system, and reinitializes the profiler's
;	area of the VM control block.  Note that the stop sampling and
;	flush buffer steps may already have been performed by other MPX
;	int calls in the user's program.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Pro_Finish

	Assert_VM_Handle ebx

	call	Pro_Stop		; stop sampling (in case user didn't)

	call	Pro_Flush		; flush buffers (in case user didn't)

	call	Release_CSIP_Buffer	; release buffer space to system

	call	Release_SEG_Buffer

	call	VPROD_VM_Init		; reinitialize control block fields

	ret

EndProc Pro_Finish


;******************************************************************************
;
;   Pro_Define
;
;   DESCRIPTION:
;	This procedure allows an application to "define" a segment much like
;	Windows does when it makes a Load Segment call.  This routine is
;	intended to be used by the DOS app loader so it can fake up the
;	initial DOS, ROM, and application segments.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;	EBP -> Client register frame
;
;   EXIT:
;
;   USES:
;	EAX, EDX, ESI, Flags
;
;==============================================================================

BeginProc Pro_Define

	Assert_VM_Handle ebx


; Initialize SEG buffer if we haven't done so already (we need to store the
; segment info somewhere)

	call	Setup_SEG_Buffer		; establish buffer space
	jc	SHORT PD_no_buf 		; can't do it without buffers


; Put a Segment Load record into the buffer

	mov	edx,edi 			; save CB ptr

	call	Load_Segment			; common code for this

	mov	[edx.CB_SEG_Buf_Ptr],edi	; update buffer ptr

	mov	edi,edx 			; restore CB ptr

PD_no_buf:
	ret

EndProc Pro_Define


;******************************************************************************
;
;   Setup_CSIP_Buffer
;
;   DESCRIPTION:
;	This procedure initializes the profiler's CS:IP buffer for the
;	current VM.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;	Carry set if buffer could not be initialized, clear if okay
;
;   USES:
;	EAX, ECX, EDX
;
;==============================================================================

BeginProc Setup_CSIP_Buffer

	Assert_VM_Handle ebx

	test	[edi.CB_Flags],CSIP_BUF_ALLOCATED	; don't allocate if
	jnz	SHORT SCB_have_buf			; it already exists


; Allocate space for CS:IP buffer

	movzx	eax,[edi.CB_CSIP_Buf_nPages]	; CS:IP Buffer size in pages

	VMMCall _PageAllocate,<eax,PG_VM,ebx,0,0,0,0,PageLocked>

	mov	ecx,eax 			; eax & edx = 0 if alloc failed
	or	ecx,edx
	jnz	SHORT SCB_csip_ok

	Trace_Out "VPROD - CS:IP buffer allocation failed"

	stc
	ret					; error exit


; Save buffer handle and address in control block

SCB_csip_ok:
	mov	[edi.CB_CSIP_Buf_Handle],eax
	mov	[edi.CB_CSIP_Buf_Addr],edx
	mov	[edi.CB_CSIP_Buf_Ptr],edx


; CS:IP buffer limit is address + buffer size - record size

	movzx	eax,[edi.CB_CSIP_Buf_nPages]	; buffer size in pages
	shl	eax,12				;   in bytes
	add	eax,edx
	sub	eax,CSIP_REC_SIZE
	mov	[edi.CB_CSIP_Buf_Limit],eax

	or	[edi.CB_Flags],CSIP_BUF_ALLOCATED	; we worked!

SCB_have_buf:
	clc
	ret

EndProc Setup_CSIP_Buffer


;******************************************************************************
;
;   Release_CSIP_Buffer
;
;   DESCRIPTION:
;	This procedure destroys the profiler's CS:IP buffer for the
;	given VM.
;
;   ENTRY:
;	EBX =  VM handle
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;	Carry set if buffer could not be initialized, clear if okay
;
;   USES:
;	EAX, ECX, EDX
;
;==============================================================================

BeginProc Release_CSIP_Buffer

	Assert_VM_Handle ebx


; Free CS:IP buffer space (if any)

	test	[edi.CB_Flags],CSIP_BUF_ALLOCATED
	jz	SHORT RCB_no_csip

	VMMCall _PageFree,<[edi.CB_CSIP_Buf_Handle],0>

IFDEF	DEBUG
	or	eax,eax
	jnz	SHORT RCB_csip_ok

	Debug_Out "VPROD - CS:IP buffer did not PageFree"
RCB_csip_ok:
ENDIF

	xor	eax,eax 				; no more buffer
	mov	[edi.CB_CSIP_Buf_Ptr],eax
	mov	[edi.CB_CSIP_Buf_Addr],eax

	and	[edi.CB_Flags],NOT CSIP_BUF_ALLOCATED

RCB_no_csip:
	ret

EndProc Release_CSIP_Buffer


;******************************************************************************
;
;   Setup_SEG_Buffer
;
;   DESCRIPTION:
;	This procedure initializes the profiler's SEGment buffer for the
;	current VM.
;
;   ENTRY:
;	EBX =  Current VM's handle
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;	Carry set if buffer could not be initialized, clear if okay
;
;   USES:
;	EAX, ECX, EDX
;
;==============================================================================

BeginProc Setup_SEG_Buffer

	Assert_VM_Handle ebx

	test	[edi.CB_Flags],SEG_BUF_ALLOCATED	; don't allocate if
	jnz	SHORT SSB_have_buf			; it already exists


; Allocate space for SEGment buffer

	movzx	eax,[edi.CB_SEG_Buf_nPages]	; SEG buffer size in pages

	VMMCall _PageAllocate,<eax,PG_VM,ebx,0,0,0,0,PageLocked>

	mov	ecx,eax 			; eax & edx = 0 if alloc failed
	or	ecx,edx
	jnz	SHORT SSB_seg_ok

	Trace_Out "VPROD - SEG buffer allocation failed"

	stc
	ret					; error exit


; Save SEG buffer address and handle

SSB_seg_ok:
	mov	[edi.CB_SEG_Buf_Handle],eax
	mov	[edi.CB_SEG_Buf_Addr],edx
	mov	[edi.CB_SEG_Buf_Ptr],edx


; Seg info buffer limit is address + buffer size - record size

	movzx	eax,[edi.CB_SEG_Buf_nPages]	; buffer size in pages
	shl	eax,12				;   in bytes
	add	eax,edx
	sub	eax,SEG_REC_SIZE
	mov	[edi.CB_SEG_Buf_Limit],eax

	or	[edi.CB_Flags],SEG_BUF_ALLOCATED	; we worked!

SSB_have_buf:
	clc
	ret

EndProc Setup_SEG_Buffer


;******************************************************************************
;
;   Release_SEG_Buffer
;
;   DESCRIPTION:
;	This procedure destroys the profiler's SEGment buffer for the
;	given VM.
;
;   ENTRY:
;	EBX =  VM handle
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;	Carry set if buffer could not be initialized, clear if okay
;
;   USES:
;	EAX, ECX, EDX
;
;==============================================================================

BeginProc Release_SEG_Buffer

	Assert_VM_Handle ebx


; Free SEGment buffer space (if any)

	test	[edi.CB_Flags],SEG_BUF_ALLOCATED
	jz	SHORT RSB_no_seg

	VMMCall _PageFree,<[edi.CB_SEG_Buf_Handle],0>

IFDEF	DEBUG
	or	eax,eax
	jnz	SHORT RSB_seg_ok

	Debug_Out "VPROD - SEG buffer did not PageFree"
RSB_seg_ok:
ENDIF

	xor	eax,eax 				; no more buffer
	mov	[edi.CB_SEG_Buf_Ptr],eax
	mov	[edi.CB_SEG_Buf_Addr],eax

	and	[edi.CB_Flags],NOT SEG_BUF_ALLOCATED

RSB_no_seg:
	ret

EndProc Release_SEG_Buffer


;******************************************************************************
;
;   Sample_CSIP
;
;   DESCRIPTION:
;	This procedure is invoked whenever the timeout counter for the
;	VM expires.  It's now time to sample the VM's CS:IP value.
;
;   ENTRY:
;	EBX = Current VM handle
;	EDX = Timeout reference data, which is the VM's handle
;
;   EXIT:
;
;   USES:
;	EAX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc Sample_CSIP, High_Freq

	Assert_Cur_VM_Handle ebx

	mov	edi,ebx
	add	edi,[CB_Offset] 		; EDI -> VPROD Control Blk data


; Sample the VM's CS:IP values (unless the buffer is full, already wrote all
; we're allowed to, or DOS is working for us).

	test	[edi.CB_Flags],CSIP_NEEDS_FLUSH+ CSIP_LIMIT_REACHED+ NESTED_DOS
	jnz	SHORT Dont_Sample

	mov	esi,[edi.CB_CSIP_Buf_Ptr]	; Buffer Full?
	cmp	esi,[edi.CB_CSIP_Buf_Limit]
	jbe	SHORT Store_Sample

	or	[edi.CB_Flags],CSIP_NEEDS_FLUSH ; Buffer is full!

	jmp	SHORT Dont_Sample

Store_Sample:
	mov	ax,[ebp.Client_CS]		; Store VM's CS
	mov	[esi.CS_Value],ax

	mov	ax,[ebp.Client_IP]		; Store VM's 16 bit IP
	mov	[esi.IP_Value],ax

	add	esi,CSIP_REC_SIZE		; Update ptr for next time
	mov	[edi.CB_CSIP_Buf_Ptr],esi

	inc	[edi.CB_Sample_Count]		; Count # samples

Dont_Sample:


; Profiling is still on, schedule another timeout to sample again

	%OUT This may change some day

	movzx	eax,[edi.CB_Sample_Rate]	; VM's sampling interval
	mov	edx,ebx 			; reference data
	mov	esi,OFFSET32 Sample_CSIP	  ; call back routine
	VMMcall Set_VM_Time_Out

	mov	[edi.CB_Timer_Handle],esi	; save timer handle

	ret

EndProc Sample_CSIP


;******************************************************************************
;
;   Flush_CSIP_Buffer
;
;   DESCRIPTION:
;	This procedure will flush the CS:IP buffer to disk.
;
;   ENTRY:
;	EBX = Current VM Handle
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Flush_CSIP_Buffer

	Assert_Cur_VM_Handle ebx


; Flush the CS:IP buffer only if it needs it

	pushad					; most things used, so save'm

	test	[edi.CB_Flags],CSIP_LIMIT_REACHED  ; can't flush if already
	jnz	SHORT FC_no_csip		   ; wrote all we're allowed to

	mov	ecx,[edi.CB_CSIP_Buf_Ptr]
	mov	esi,[edi.CB_CSIP_Buf_Addr]	; buf addr to esi
	sub	ecx,esi 			; length to ecx
	jz	SHORT FC_no_csip

	; Don't write more CS:IP data than the CS:IP output limit allows.
	; Implemented so the user doesn't fill up his/her disk with
	; mass quantities of CS:IP data if profiling for a long time.

	add	[edi.CB_CSIP_Written],ecx	; add to # written

	mov	eax,[edi.CB_CSIP_Out_Limit]
	or	eax,eax 			; 0 == no limit
	jz	SHORT FC_do_it

	sub	eax,[edi.CB_CSIP_Written]	; trying to write too much?

	jg	SHORT FC_do_it
	je	SHORT FC_the_last

	add	ecx,eax 			; only this much can go
	add	[edi.CB_CSIP_Written],eax	; for consistency

FC_the_last:
	or	[edi.CB_Flags],CSIP_LIMIT_REACHED    ; flush no more

	call	Pro_Stop			; no reason to sample either

FC_do_it:
	mov	al,1
	xchg	al,[edi.CB_CSIP_Created]	; create/(re)open flag

	lea	edx,[edi.CB_CSIP_FileName]	; file name -> to edx
	call	Flush_Buffer

	and	[edi.CB_Flags], NOT CSIP_NEEDS_FLUSH	; may have been full

	mov	eax,[edi.CB_CSIP_Buf_Addr]	; buffer is empty now
	mov	[edi.CB_CSIP_Buf_Ptr],eax

FC_no_csip:
	popad
	ret

EndProc Flush_CSIP_Buffer


;******************************************************************************
;
;   Flush_SEG_Buffer
;
;   DESCRIPTION:
;	This procedure will flush the SEGment buffer to disk.
;
;   ENTRY:
;	EBX = Current VM Handle
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Flush_SEG_Buffer

	Assert_Cur_VM_Handle ebx


; Flush the SEGment buffer only if it needs it

	pushad					; most things used, so save'm

	mov	ecx,[edi.CB_SEG_Buf_Ptr]
	mov	esi,[edi.CB_SEG_Buf_Addr]	; buf addr to esi
	sub	ecx,esi 			; length to ecx
	jz	SHORT FS_no_seg

	mov	al,1
	xchg	al,[edi.CB_SEG_Created] 	; create/(re)open flag

	lea	edx,[edi.CB_SEG_FileName]	; file name -> to edx
	call	Flush_Buffer

	mov	eax,[edi.CB_SEG_Buf_Addr]	; buffer is empty now
	mov	[edi.CB_SEG_Buf_Ptr],eax

FS_no_seg:
	popad
	ret

EndProc Flush_SEG_Buffer


;******************************************************************************
;
;   Flush_Buffer
;
;   DESCRIPTION:
;	This procedure is invoked to flush the CS:IP or SEGment buffer to
;	disk.  It is assumed that this procedure will only be called when
;	DOS is not in a critical section.
;
;   ENTRY:
;	AL  = Create/Open flag (Z = create, NZ = open/append)
;	EBX = Current VM Handle
;	ECX = Length of data to write/append
;	EDX -> File name to write/append to
;	ESI -> Start of buffer
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;
;   USES:
;	EAX, EDX, Flags
;
;==============================================================================

BeginProc Flush_Buffer

	Assert_Cur_VM_Handle ebx

	push	ebx
	push	ebp

	call	Setup_FileNames 		; make sure buf has a file

	or	[edi.CB_Flags],NESTED_DOS	; don't sample our DOS calls

	push	ecx

	mov	ecx, (Block_SVC_Ints OR Block_Enable_Ints)
	VMMcall	Begin_Critical_Section


; Store the current PSP, then switch to WIN386's PSP. This ensures that
; our PSP has room for the file handles we need (the caller's PSP may
; not have any free file handles).

	push	eax
	mov	ah, 51h				; Get PSP segment
	VxDint	21h
	mov	[Saved_PSP_Selector], bx	; save current PSP

	mov	ah, 50h				; Set PSP segment...
	mov	bx, [WIN386_PSP_Selector]	;  ...to WIN386 PSP
	VxDint	21h
	pop	eax

; AL = 0 if file should be created, != 0 if need to append

	or	al,al				; Create or Open/Append?
	jnz	SHORT FB_opn_apnd


; Create the output file (must be the first time for this run)

FB_create:
	mov	ah,DOS_Create_File		; create the DOS file
	xor	ecx,ecx 			; "normal" file
	VxDint	21h
	jc	SHORT FB_cant_openP		; shouldn't happen, but...

	mov	ebx,eax 			; file handle to ebx
	jmp	SHORT FB_write_buf

FB_cant_seekP:
	Debug_Out "Seek on profile file failed Flush_Buffer"
	pop	ecx
	jmp	SHORT FB_cant_seek

FB_cant_openP:
	Debug_Out "Create profile file failed Flush_Buffer"
	pop	ecx
	jmp	SHORT FB_cant_open

; File already has data, open then seek to end (not the 1st time for this run)

FB_opn_apnd:
	mov	ax,(DOS_Open_File SHL 8) OR WRITE_MODE
	VxDint	21h
	jc	SHORT FB_create 		; shouldn't happen, but...

	mov	ebx,eax 			; file handle to ebx
	xor	ecx,ecx 			; offset 0 (from END)
	mov	edx,ecx
	mov	ax,(DOS_Seek SHL 8) OR SEEK_END
	VxDint	21h
	jc	SHORT FB_cant_seekP		; shouldn't happen, but...


; Write the data to disk

FB_write_buf:
	mov	edx,esi 			; address of data to write
	pop	ecx				; length of data

	mov	ah,DOS_Write_File
	VxDint	21h		    ; it works or it doesn't


; Data (hopefully) written, close file and exit

FB_cant_seek:
	mov	ah,DOS_Close_File
	VxDint	21h

FB_cant_open:

; Restore the PSP to caller's PSP (stored before the switch to Win386 PSP)
	push	eax
	mov	ah, 50h				; Set PSP segment...
	mov	bx, [Saved_PSP_Selector]	;  ...to previous PSP
	VxDint	21h
	pop	eax

	VMMcall	End_Critical_Section

	and	[edi.CB_Flags],NOT NESTED_DOS

	pop	ebp
	pop	ebx

	ret

EndProc Flush_Buffer


;******************************************************************************
;
;   Setup_FileNames
;
;   DESCRIPTION:
;	This procedure initializes the filenames for the CS:IP and SEGment
;	buffers just once for each VM being profiled.  It fully qualifies the
;	names so that the buffered data is always written to the same file
;	even if the target VM changes its current directory while being
;	profiled.
;
;   ENTRY:
;	EDI -> Profiler's extension in VM's Control Block
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Setup_FileNames

; Only set the filenames once per VM

	cmp	[edi.CB_SEG_FileName],0 	; filename already set?
	jz	SHORT SFN_do_it

	ret					; only do it once

; Use the current DOS directory to fully qualify the buffer filenames

SFN_do_it:
	pushad					; save work regs

	or	[edi.CB_Flags],NESTED_DOS	; don't sample our DOS calls

	Push_Client_State			; save client VM's regs

	; Bulid the current dir string in the SEG filename

	mov	ah,DOS_Cur_Drive		; get current drive code
	VxDint	21h		    ; (0 == A, 1 == B,...)

	xchg	edi,esi
	lea	edi,[esi.CB_SEG_FileName]	; ESI -> CB, EDI -> SEG name

	cld
	add	al,'A'				; store DRIVE:\
	stosb
	mov	al,':'
	stosb
	mov	al,'\'
	stosb

	xchg	edi,esi 			; ESI -> SEG name, EDI -> CB

	mov	ah,DOS_Cur_Dir			; get current directory
	xor	edx,edx
	VxDint	21h
	jc	SHORT SFN_no_dir		; shouldn't happen, but...

SFN_scan:
	lodsb					; point SI to ending 0
IFDEF	DBCS
	JmpNotDbc	NoDbc0
	lodsb
	cmp	byte ptr [esi],0
	jnz	SHORT SFN_scan
	mov	al,'\'
	jmp	SHORT IsDbc0
NoDbc0:
ENDIF	; DBCS
	or	al,al
	jnz	SHORT SFN_scan
	dec	esi

SFN_no_dir:
	mov	al,'\'                          ; put on a trailing \
	cmp	al,[esi-1]			; root already has one
	jz	SHORT SFN_root
IFDEF	DBCS
IsDbc0:
ENDIF	; DBCS
	mov	[esi],al
	inc	esi
SFN_root:


	; Copy the current dir string to the CSIP filename buffer

	lea	ecx,[edi.CB_SEG_FileName]
	xchg	ecx,esi
	sub	ecx,esi 			; ECX = string len, ESI -> str

	lea	edi,[edi.CB_CSIP_FileName]	; move cur dir string
	rep	movsb


	; Append dir name with individual file names

	push	esi				; ESI -> end SEG dir,
						; EDI -> end CSIP dir
	mov	esi,OFFSET32 CSIP_fn
	mov	ecx,SIZE_CSIP_fn
	rep	movsb				; CSIP name

	pop	edi
	mov	esi,OFFSET32 SEG_fn
	mov	ecx,SIZE_SEG_fn
	rep	movsb				; SEG name

	Pop_Client_State			; restore VM's regs

	popad					; restore our regs

	and	[edi.CB_Flags],NOT NESTED_DOS

	ret

EndProc Setup_FileNames

VxD_CODE_ENDS

	END
