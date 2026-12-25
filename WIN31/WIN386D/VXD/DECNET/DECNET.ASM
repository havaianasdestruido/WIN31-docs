VERSION EQU 4
VMINOR  EQU 1
VPATCH  EQU 8
VDNET_VER EQU 4108h

ALLASYNC EQU 1
ADJUSTPRI EQU 0

PAGE 58,132
TITLE DECNET.ASM - Virtual DECnet Device
;*****************************************************************************
;*                                                                           *
;*  (C) Copyright MICROSOFT Corp., 1989                                      *
;*  Copyright (c) 1990,1991                                                  *
;*  by DIGITAL Equipment Corporation, Maynard, Mass.  All Rights Reserved.   *
;*                                                                           *
;*  This software is furnished under a license and may be used and  copied   *
;*  only  in  accordance  with  the  terms  of  such  license and with the   *
;*  inclusion of the above copyright notice.  This software or  any  other   *
;*  copies  thereof may not be provided or otherwise made available to any   *
;*  other person.  No title to and ownership of  the  software  is  hereby   *
;*  transferred.                                                             *
;*                                                                           *
;*  The information in this software is subject to change  without  notice   *
;*  and  should  not  be  construed  as  a commitment by DIGITAL Equipment   *
;*  Corporation.                                                             *
;*                                                                           *
;*  DIGITAL assumes no responsibility for the use or  reliability  of  its   *
;*  software on equipment which is not supplied by DIGITAL.                  *
;*                                                                           *
;*  This software module is a derivative of a module from Microsoft          *
;*  Corporation's VNETBIOS sources.                                          *
;*****************************************************************************
	.386p
;*****************************************************************************
; *				Edit History				     *
; *				------------				     *
; * Name  Date		Description					     *
; * ----  ----		-----------					     *
; *  RLG  11/15/91      DNP install ck, no debug, re-map real IOCB lin adr   *
; *  AN                 ...at post-event async callback                      *
;*****************************************************************************

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************
        .XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE DOSMGR.Inc
	INCLUDE V86MMGR.Inc
	INCLUDE SYSINFO.Inc
	INCLUDE VDMAD.InC
	INCLUDE SHELL.Inc
        INCLUDE DN.INC
        INCLUDE DECNET.INC
        INCLUDE ERRNO.INC
	.LIST


MAXLEN_GETSOCKOPT EQU SIZE ACCESSDATA_STRUC
;------------------------------------------------------------------------------

	PUBLIC	VDNET_CB_Offset


        PUBLIC  VDNET_Resume
        PUBLIC  VDNET_Block_Mask


;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device DECNET, VERSION, VMINOR, VDNET_Control, VDNET_Device_ID, \
		       VDNET_Init_Order, VDNET_V86_Proc, VDNET_PM_Proc

;******************************************************************************
;				E Q U A T E S
;******************************************************************************

VxD_ICODE_SEG
	EXTRN	NetBuff_Init_Complete:NEAR
VxD_ICODE_ENDS


VxD_CODE_SEG
	EXTRN	NetBuff_Map_Buffer:NEAR
	EXTRN	NetBuff_Release_Buffer:NEAR
	EXTRN	NetBuff_Alloc_HCB:NEAR
	EXTRN	NetBuff_Free_HCB:NEAR
IFDEF DEBUG
	EXTRN	VDNET_Dump_Debug:NEAR
ENDIF
VxD_CODE_ENDS

VxD_IDATA_SEG
	EXTRN	DMA_Net_String:BYTE
	EXTRN	Min_Net_Buf_Str:BYTE
	EXTRN	Token_Ring_Search_Str:BYTE
	EXTRN	Time_Out_Str:BYTE
	EXTRN	Map_Non_Buff_Str:BYTE
	EXTRN	Make_Sync_Async_Str:BYTE
        EXTRN   VDNET_BadTestGlobal_Text:BYTE
VxD_IDATA_ENDS

VxD_DATA_SEG
	EXTRN	HCB_Segment:WORD
	EXTRN	VDNET_Cant_Nuke_VM:BYTE
	EXTRN	VDNET_Stupid_User:BYTE
	EXTRN	VDNET_Big_Huge_Error:BYTE
	EXTRN	VDNET_Min_Buff_Size:WORD
	EXTRN	VDNET_Insuff_Buff_Msg:BYTE
	EXTRN	VDNET_Hang_Err_Msg:BYTE
VxD_DATA_ENDS


;******************************************************************************


VxD_DATA_SEG

VDNET_CB_Offset		dd	?
VDNET_Free_Hook_List	dd	0
VDNET_Post_Hook_CSIP	dd	?
VDNET_Exit_Msg		dd	?
VDNET_Crit_Time_Out	dd	5000
VDNET_Time_Out_Handle	dd	?
VDNET_Crit_VM_Handle	dd	?
VDNET_Crit_Count	dd	0


VDN_Unknown		EQU	00h
VDN_No_Map		EQU	04h
VDN_SIOCTL     		EQU	08h
VDN_SETSOCKOPT 		EQU	0Ch
VDN_GETSOCKOPT 		EQU	10h
VDN_LOCALINFO  		EQU	14h
VDN_CANCEL		EQU	18h
VDN_Buffer_In		EQU	1Ch
VDN_Buffer_Out		EQU	20h
VDN_NMH             	EQU	24h

;
;   Table of pointers to mapping procedures.
;
VDNET_Map_Proc_Table LABEL DWORD
	dd	OFFSET32 VDNET_Unknown
	dd	OFFSET32 VDNET_No_Map
	dd	OFFSET32 VDNET_SIOCTL
	dd	OFFSET32 VDNET_SETSOCKOPT
	dd	OFFSET32 VDNET_GETSOCKOPT
	dd	OFFSET32 VDNET_LOCALINFO
	dd	OFFSET32 VDNET_CANCEL
	dd	OFFSET32 VDNET_Buffer_In
	dd	OFFSET32 VDNET_Buffer_Out
	dd	OFFSET32 VDNET_NMH

;
;   Table of pointers to IOCB update procedures.
;
VDNET_Update_Proc_Table LABEL DWORD
	dd	OFFSET32 VDNET_Update_Unknown
	dd	OFFSET32 VDNET_Update_No_Map
	dd	OFFSET32 VDNET_Update_SIOCTL
	dd	OFFSET32 VDNET_Update_SETSOCKOPT
	dd	OFFSET32 VDNET_Update_GETSOCKOPT
	dd	OFFSET32 VDNET_Update_LOCALINFO
	dd	OFFSET32 VDNET_Update_CANCEL
	dd	OFFSET32 VDNET_Update_Buffer_In
	dd	OFFSET32 VDNET_Update_Buffer_Out
	dd	OFFSET32 VDNET_Update_NMH




VDNET_API_Def_Table LABEL BYTE
	db	VDN_No_Map			; 00h -  PRU_ATTACH (ATTACH)
	db	VDN_No_Map			; 01h -  PRU_DETACH ()
	db	VDN_No_Map			; 02h -  PRU_BIND   (SOCK)
	db	VDN_No_Map			; 03h -  PRU_LISTEN (WORD)
	db	VDN_No_Map			; 04h -  PRU_CONNECT (SOCK)
	db	VDN_No_Map			; 05h -  PRU_ACCEPT (ATT/SOCK)
	db	VDN_No_Map			; 06h -  PRU_DISCONNECT ()
	db	VDN_No_Map			; 07h -  PRU_SHUTDOWN (WORD)
	db	VDN_Buffer_In			; 08h -  PRU_RCVD (BUFFER)
	db	VDN_Buffer_Out			; 09h -  PRU_SEND (BUFFER)
	db	VDN_No_Map			; 0Ah -  PRU_ABORT ()
	db	VDN_Unknown			; 0Bh -  PRU_CONTROL ?dumpllk
	db	VDN_Unknown			; 0Ch -  PRU_SENSE   not impl.
	db	VDN_Buffer_In			; 0Dh -  PRU_RCVOOB (BUFFER)
	db	VDN_Buffer_Out			; 0Eh -  PRU_SENDOOB (BUFFER)
	db	VDN_No_Map			; 0Fh -  PRU_SOCKADDR (SOCK)
	db	VDN_No_Map			; 10h -  PRU_PEERADDR (SOCK)
	db	VDN_Unknown			; 11h -  PRU_CONNECT2 not imp.
	db	VDN_Unknown			; 12h -  PRU_PROTORCV internal
        db	VDN_Unknown			; 13h -  PRU_PROTOSEND internal
	db 	VDN_CANCEL			; 14h -  PRU_CANCEL (IOCB)
	db	VDN_Unknown			; 15h -  not implemented.
	db	VDN_LOCALINFO   			; 16h -  PRU_LOCALINFO (LCLINFO)
	db	VDN_No_Map			; 17h -  PRU_SELECT (SELECT)
	db	VDN_SIOCTL			; 18h -  PRU_SIOCTL (SIOCTL)
	db	VDN_SETSOCKOPT			; 19h -  PRU_SETSOCKOPT (SOCKOP)
	db	VDN_GETSOCKOPT			; 1Ah -  PRU_GETSOCKOPT (SOCKOP)
	db	VDN_Unknown			; 1Bh -  PRU_KERNELKNOW not imp.
	db	VDN_Unknown			; 1Ch -  PRU_READLOG (debug)
	db	VDN_Unknown			; 1Dh -  PRU_WRITELOG (debug)
	db	VDN_NMH  			; 1Eh -  PRU_NMH (NMH)



;
;   This variable is only used if we can not satisfy a network request because
;   we are out of buffer space.  It is used to inform the user of a minimum
;   required network buffer configuration.  Once the dialogue box is displayed
;   once this variable will be set to 0 so that we will not constantly anoy
;   the user with the same message.
;
VDNET_Req_Buff   db	    ?			; # buffer pages requeste


;
;   If this is true then net requests that can't be buffered will be mapped
;
VDNET_Crit_If_No_Buff  db	    False

;
;   If this is true, make all asynchronous requests asynchronous so we
;   never block (unless the above flag makes us block for a time)
;

VDNET_Make_Sync_Async  db      1

VDNET_Block_Mask       dd   00000000100000000110001100011000B
;                           ?Nwr?GSSSL?C???PSSR?dASRSDACLBDA
;                           ?Mrd?EEIEO?A???EOEE?uBEEHICOIIET
;                           ?Htl?TTOLC?N???ECNC?mONCUSCNSNTT
;                           ? lo?SSCEA?C???RKDV?pRDVTCENTDAA
;                           ? og?OOTCL?E???AAOO?lT  DOPEE CC
;                           ? g ?CCLTI?L???DDOO?l   NNTCN HH

VDNET_SYSVM            dd      ?
VDNET_FirstV86Addr     dd      0

IF ADJUSTPRI
; Amount to lower priority while waiting for completion
VDNET_Completion_Boost  dd  Cur_Run_VM_Boost*2
ENDIF

VxD_DATA_ENDS


;******************************************************************************
;		    I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   VDNET_Sys_Critical_Init
;
;   DESCRIPTION:
;	The real mode portion of this device has already determined that
;	DECnet is present on this machine.
;	This code hooks the protected mode Int 6eh vector.
;
;   ENTRY:
;	EBX = System VM Handle
;
;   EXIT:
;	Carry clear (can not fail)
;
;   USES:
;	EAX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc VDNET_Sys_Critical_Init

;
;   Hook Ints 6eh in the protected mode interrupt VECTOR.
;

	mov	esi, OFFSET32 VDNET_PM_Int_6eh
	VMMcall Allocate_PM_Call_Back
	mov	ecx, eax
	movzx	edx, cx
	shr	ecx, 16
	mov	eax, 6eh
	VMMcall Set_PM_Int_Vector

;
;   Done!  Return with carry clear to indicate success.
;
	clc
	ret

EndProc VDNET_Sys_Critical_Init


;******************************************************************************
;
;   VDNET_Device_Init
;
;   DESCRIPTION:
;	This procedure allocates a control block region for storing per-VM
;	data and queries the real NetBIOS handler for a table of extended
;	NetBIOS commands (see header for details).  It also reserves mapping
;	buffer space from the
;
;   ENTRY:
;	EBX = Current VM Handle
;
;   EXIT:
;	Carry clear to indicate success
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Device_Init


	Assert_Cur_VM_Handle ebx

;
;   Allocate a structure in each VM control block.
;
	VMMCall _Allocate_Device_CB_Area, <<SIZE VDNET_CB_Struc>, 0>
	mov	[VDNET_CB_Offset], eax

	mov	eax, 3*4			; Assume minimum of 3 buffers
	xor	esi, esi			; Windows/386 section
	mov	edi, OFFSET32 Min_Net_Buf_Str	; Look for this string
	VMMcall Get_Profile_Decimal_Int 	; EAX = Minimum network buffs
	add	eax, 3				; Round up to next 4K
	shr	eax, 2				; And convert to pages

	mov	[VDNET_Req_Buff], al     	; Save this so in case we
						; can't satisfy a request we
						; can tell the user a reasonable
						; number to set

	mov	bx, 1				; 1 private buffer (for HCBs)
	mov	bh, al				; BH = Min shared buffers
	mov	cl, 10h 			; but prefer 10h pages
	xor	eax, eax			; No copy buffer needed
	VxDcall V86MMGR_Set_Mapping_Info	; Request the mapping area

;
;   Get handle for system VM
;
        VMMcall Get_Sys_VM_Handle               ; returned in ebx
        mov     [VDNET_SYSVM], ebx                 ; save it away    

;
;   Get critical section hang time-out value
;
	mov	eax, 5000			; Default to 5 seconds
	mov	ecx, 3				; 3 decimals
	xor	esi, esi			; From [386ENH] section
	mov	edi, OFFSET32 Time_Out_Str	; Find this string
	VMMcall Get_Profile_Fixed_Point 	; Get fixed point integer
	mov	[VDNET_Crit_Time_Out], eax

;
;   Get flag that allows user to force Net request that can't be buffered
;   to be forced into a critical section instead of failed.
;
	xor	eax, eax			; Default to false
	xor	esi, esi
	mov	edi, OFFSET32 Map_Non_Buff_Str
	VMMcall Get_Profile_Boolean
	mov	[VDNET_Crit_If_No_Buff], al
;
;   Get flag to make all synchronous requests asynchronous
;

	mov	eax, 1			; Default to true
	xor	esi, esi
	mov	edi, OFFSET32 Make_Sync_Async_Str
	VMMcall Get_Profile_Boolean
	mov	[VDNET_Make_Sync_Async], al


;
;   Return with carry clear to indicate success
;
	clc
	ret

EndProc VDNET_Device_Init



;******************************************************************************
;
;   VDNET_Init_Complete
;
;   DESCRIPTION:
;	We have to delay until this point before calling the V86MMGR to
;	allocate mapping regions.  This procedure first calls NetBuff to
;	intialize the free pool of Hook Control Blocks.  If that is successful
;	then we hook the V86 mode 6eh interrupt chain and allocate
;	a V86 call-back address to use for hooking POST call-backs.
;
;   ENTRY:
;	EBX = System VM Handle
;
;   EXIT:
;	If carry flag clear then
;	    Successful initialization
;	else
;	    VDNET device could not initialize and we will not receive
;	    any more system control messages.
;
;   USES:
;	All registers and flags
;
;==============================================================================

BeginProc VDNET_Init_Complete

;
;   Allocate the Hook Control Blocks first.
;   NOTE:  This call trashes all regs.
;
	call	NetBuff_Init_Complete		; Q: Everything OK?
	jc	SHORT VDNET_IC_Exit		;    N: Abort load!

;
;   Hook software interrupt 6E to watch network activity
;
	mov	eax, 6eh
        mov	esi, OFFSET32 VDNET_Hook_IOCB
	VMMcall Hook_V86_Int_Chain


;
;   Hook software interrupt 69 to watch the datalink
;
	mov	eax, 69h
        mov	esi, OFFSET32 VDNET_Datalink_Hook
	VMMcall Hook_V86_Int_Chain


;
;   Hook software interrupt 6A to watch LAT
;
	mov	eax, 6Ah
        mov	esi, OFFSET32 VDNET_LAT_Hook
	VMMcall Hook_V86_Int_Chain


;
;   Allocate a call-back CS:IP to hook IOCB POST routines
;
	mov	esi, OFFSET32 VDNET_Post_Hook
	VMMcall Allocate_V86_Call_Back
	mov	[VDNET_Post_Hook_CSIP], eax

;
;   Sanity-check
;
        VMMCall _GetFirstV86Page
        Trace_Out "FirstV86Page = #EAX"
        shl     eax, 12
        VMMcall _TestGlobalV86Mem, <eax, 0FFFh, 0>
        or      eax, eax
        jnz     SHORT VDNET_IC_BadBadBad

	clc					; Carry clear = Success!

VDNET_IC_Exit:
	ret

VDNET_IC_BadBadBad:
        Debug_Out "TestGlobalV86Mem is returning the wrong answer (#EAX)!!!"
      	mov	eax, MB_OK OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL OR MB_ASAP
	mov	ecx, OFFSET32 VDNET_BadTestGlobal_Text
	xor	edi, edi
	xor	esi, esi
	VxDcall Shell_Sysmodal_Message

        clc
        ret

EndProc VDNET_Init_Complete


VxD_ICODE_ENDS

;==============================================================================

VxD_LOCKED_CODE_SEG


;******************************************************************************
;   VDNET_PM_Proc
;
;   DESCRIPTION:
;
;   ENTRY:
;
;       VDNET API entry point.  At present, only used to determine if VDNET
;       is installed, and to return a version number
;           ax = 0: installation check and version number
;   EXIT:
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc VDNET_PM_Proc

	mov	[ebp.Client_AX], VDNET_VER
	mov	[ebp.Client_BX], 1
	clc
	ret

EndProc VDNET_PM_Proc

;******************************************************************************
;   VDNET_V86_Proc
;
;   DESCRIPTION:
;
;   ENTRY:
;
;       VDNET API entry point.  At present, only used to determine if VDNET
;       is installed, and to return a version number
;           ax = 0: installation check and version number
;
;   EXIT:
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc VDNET_V86_Proc

	mov	[ebp.Client_AX], VDNET_VER
	mov	[ebp.Client_BX], 1
	clc
	ret

EndProc VDNET_V86_Proc

;******************************************************************************
;   VDNET_Get_Version
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	AH = Major version number
;	AL = Minor version number
;	EBX = Flags
;	      Bit 0 = 1 if protected mode decnet calls allowed
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc VDNET_Get_Version, Service

	mov	eax, VDNET_VER
	mov	ebx, 1
	clc
	ret

EndProc VDNET_Get_Version



;******************************************************************************
;
;
;   VDNET_Control
;
;   DESCRIPTION:
;	This is the main control procedure for the VDNET device.
;
;   ENTRY:
;	EAX = System control message
;	Other registers may contain parameters.  See DDK for details of each
;	system control call.
;
;   EXIT:
;	Standard system control exit (usually, carry set indicates error)
;
;   USES:
;	See individual procedures for details.
;
;==============================================================================

BeginProc VDNET_Control

	Control_Dispatch Sys_Critical_Init, VDNET_Sys_Critical_Init
	Control_Dispatch Device_Init, VDNET_Device_Init
	Control_Dispatch Init_Complete, VDNET_Init_Complete
	Control_Dispatch VM_Terminate, <SHORT VDNET_VM_Terminate>
	Control_Dispatch Sys_VM_Terminate, <SHORT VDNET_Sys_VM_Terminate>
	Control_Dispatch VM_Not_Executeable, <SHORT VDNET_VM_Not_Exec>
	Control_Dispatch Query_Destroy, VDNET_Query_Destroy
IFDEF DEBUG
	Control_Dispatch Debug_Query, VDNET_Dump_Debug
ENDIF
	clc
	ret

EndProc VDNET_Control

VxD_LOCKED_CODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   VDNET_VM_Terminate
;   VDNET_Sys_VM_Terminate
;   VDNET_VM_Not_Exec
;
;   DESCRIPTION:
;	This procedure attempts to cancel any network requests that are pending
;	for the dead VM.  It will be called from the VM_Terminate, Sys_VM_-
;	Terminate, and VM_Not_Executeable control calls.  Note that when a
;	VM crashes or is terminated by the user we will be forced to cancel
;	pending network requests in a VM other than the one in which they
;	were submitted since we will never get a "VM Terminate" control call.
;
;   ENTRY:
;	EBX = Handle of VM being terminated/destroyed
;
;   EXIT:
;	Carry clear
;
;   USES:
;	All registers and flags
;
;==============================================================================

BeginProc VDNET_VM_Terminate

VDNET_VM_Not_Exec LABEL NEAR
VDNET_Sys_VM_Terminate LABEL NEAR

;
;   Set the "VM Dead" flag so that any future network activity such as POST
;   call-backs received for this VM will be ignored.
;
	mov	edi, [VDNET_CB_Offset]
	or	[ebx+edi.VDNET_CB_Flags], VNF_VM_Dead

;
;   Test for any pending network requests.
;
	cmp	[ebx+edi.VDNET_CB_Hook_List], 0	; Q: Anything happening?
	je	VDNET_VT_Quick_Exit		;    N: Good!

IFDEF DEBUG
    	Debug_Out "Terminating VM #EBX with outstanding DECNET requests"
ENDIF

;
;   Set up initial warning message.  This message assumes that we will be
;   able to cancel any IOCBs that are pending.  If we can not then we will
;   display a more forceful message.
;
	mov	[VDNET_Exit_Msg], OFFSET32 VDNET_Stupid_User

;
;   Get a HCB to use to cancel this VM's pending requests.
;
	call	NetBuff_Alloc_HCB		; Q: Any free HCBs?
	jc	VDNET_VT_Cant_Cancel 	        ;    N: Error!
						;    Y: EAX -> HCB we can use
;
;   Prepare to cancel the network requests by entering nested V86 execution.
;
	Push_Client_State
	VMMcall Begin_Nest_V86_Exec

;
;   Loop to cancel every pending request.
;
VDNET_VT_Cancel_More:
	mov	ecx, [ebx+edi.VDNET_CB_Hook_List]	; ECX -> HCB to cancel
	test	ecx, ecx
	jz	VDNET_VT_Exit

	bts	[ecx.HCB_Flags], HF_Canceled_Bit    ; Q: Already canceled?
IFDEF DEBUG
	jc	VDNET_VT_Free_It              ;   Y: Just free the HCB
ELSE
	jc	short VDNET_VT_Free_It              ;   Y: Just free the HCB
ENDIF

	or	[ecx.HCB_Flags], HF_Canceling	; HCB is busy and won't be freed

;
;   Set the client DS:DX to point to our HCB (in EAX) and point the buffer
;   pointer in our HCB to point to the HCB to cancel.
;
	push	edi
	movzx	edi, [HCB_Segment]
	mov	[eax.io_plist.io_buffer.fp_seg], di
	mov	[ebp.Client_DS], di     ; segment
	shl	edi, 4
	push	ecx
	sub	ecx, edi
	mov	[eax.io_plist.io_buffer.fp_off], cx  ; offset for iocb to cancel
	mov	ecx, eax
	sub	ecx, edi
	mov	[ebp.Client_DX], cx     ; offset for canceling IOCB
	pop	ecx
	push	ecx

;	mov	edx, [eax.HCB_Real_IOCB]
;	mov	[ebp.Client_DX], dx
;	shr	edx, 16
;	mov	[ebp.Client_DS], dx
        mov     cx,[0DE01h]         ; DECnet function code
        mov     [ebp.Client_AX],cx  ; into registers

	pop	ecx
        mov     di, [ecx.io_socket] ; socket number into IOCB
        mov     [eax.io_socket], di ; for cancel
	pop	edi
	mov	[eax.io_fcode], PRU_CANCEL
        mov     [eax.io_flags], MSG_NIOCB
        mov     [eax.io_psize], 4

;
;   Reflect an Int 6eh to cancel the request.
;
	push	eax
	mov	eax, 6eh
	VMMcall Exec_Int
	pop	eax

;
;   if we were unable to cancel the net request and we'll put up a VERY nasty
;   message for the user.
;
        cmp     [ecx.io_status], DN_PENDING ; Is canceled IOCB still pending
        jne     SHORT VDNET_VT_Free_It      ; no.  Must be done with it
	cmp	[eax.io_status], DN_SUCCESS
	je	SHORT VDNET_VT_Free_It

	mov	[VDNET_Exit_Msg], OFFSET32 VDNET_Big_Huge_Error
	Debug_Out "ERROR:  Could not cancel HCB for dead VM #EBX"

;
;   The HCB in ECX is now dead.  Free the HCB and unmap any buffers.
;
VDNET_VT_Free_It:
	xchg	eax, ecx			; EAX = HCB to free
	call	VDNET_Free_HCB		; Free HCB and buffer space
	mov	eax, ecx			; EAX = HCB used to cancel

	jmp	VDNET_VT_Cancel_More 	; Cancel the rest

;
;   Done!  All HCBs have been freed.  Exit nested execution, restore the
;   client register state, and free the HCB we used to cancel.
;
VDNET_VT_Exit:
	VMMcall End_Nest_Exec
	Pop_Client_State
	call	NetBuff_Free_HCB		; Free HCB in EAX

;
;   Tell the user that he/she has done something very stupid.
;
VDNET_VT_Warn_User:
	mov	eax, MB_OK OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL OR MB_ASAP
	mov	ecx, [VDNET_Exit_Msg]
	xor	edi, edi
	xor	esi, esi
	VxDcall Shell_Sysmodal_Message

VDNET_VT_Quick_Exit:
	clc
	ret

;
;   Wow!  Danger!  Absolutely NO free HCBs.  Just punt and warn the user.
;   This code frees HCBs without canceling them.
;
VDNET_VT_Cant_Cancel:
	Debug_Out "ERROR:  Unable to cancel outstanding HCBs for VM #EBX"
	mov	[VDNET_Exit_Msg], OFFSET32 VDNET_Big_Huge_Error
VDNET_VT_Free_Loop:
	mov	eax, [ebx+edi.VDNET_CB_Hook_List]
	test	eax, eax
	jz	SHORT VDNET_VT_Warn_User
	call	VDNET_Free_HCB
	jmp	VDNET_VT_Free_Loop

EndProc VDNET_VM_Terminate


;******************************************************************************
;
;   VDNET_Query_Destroy
;
;   DESCRIPTION:
;	This procedure is called when the user chooses to close a VM using
;	the Windows Close option (not exiting normally).  If there are any
;	HCB's in use by this VM then the destroy will be failed and a dialogue
;	box will be displayed informing the user that they should exit the
;	VM normally.
;
;   ENTRY:
;	EBX = Handle of VM that is about to be nuked
;
;   EXIT:
;	If carry clear then
;	    OK to nuke the VM
;	else
;	    Can't close VM now -- Dialogue box will be displayed
;
;   USES:
;	EAX, ECX, EDI, ESI, Flags
;
;==============================================================================

BeginProc VDNET_Query_Destroy

	mov	ecx, [VDNET_CB_Offset]
	cmp	[ebx+ecx.VDNET_CB_Hook_List], 0	; Q: Any requests?
	je	SHORT VDNET_QD_OK_To_Nuke		;    N: OK to quit this VM
						;    Y: Tell user "NO!"
	mov	eax, MB_OK OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL
	mov	ecx, OFFSET32 VDNET_Cant_Nuke_VM
	xor	edi, edi			; Standard caption
	xor	esi, esi			; No call back

	VxDcall SHELL_Message

	stc
	ret


VDNET_QD_OK_To_Nuke:
	clc
	ret

EndProc VDNET_Query_Destroy


;******************************************************************************
;		       I N T E R R U P T   H O O K S
;******************************************************************************

;******************************************************************************
;
;   VDNET_PM_Int_6eh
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

BeginProc VDNET_PM_Int_6eh

	mov	eax, 6eh			; Interrrupt to reflect
	VMMcall Simulate_Iret
	jmp	HIOCB_Hook_Now

EndProc VDNET_PM_Int_6eh

;==============================================================================



;******************************************************************************
;
;   VDNET_Hook_IOCB
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	Client_ES:BX -> IOCB
;
;   EXIT:
;	CARRY FLAG IS ALWAYS CLEAR EVEN IF CALL FAILS
;	This procedure is used to hook the V86 Int 6eh chain and it must return
;	with carry clear to indicate that the interrupt has been eaten.
;
;   USES:
;	All registers and flags.
;
;==============================================================================

BeginProc VDNET_Hook_IOCB, High_Freq

	Assert_Cur_VM_Handle ebx

	mov	si, [HCB_Segment]
	cmp	[ebp.Client_DS], si
	jne	SHORT HIOCB_Not_Hooked
	cmp	[ebp.Client_DX], 1000h
	jae	SHORT HIOCB_Not_Hooked

;
;   This interrupt has already been hooked by VDNET.  Just reflect the int.
;
	stc
	ret


HIOCB_Not_Hooked:

;   Point ESI at the IOCB
;
	movzx	esi, [ebp.Client_DS]
	shl	esi, 4
	movzx	ecx, [ebp.Client_DX]
	add	esi, ecx
	push	eax

;
;   Compare with FirstV86Addr in case QEMM has screwed up TestGlobalV86Mem
;

        mov     eax, [VDNET_FirstV86Addr]       ; note that we can't init this
        test    eax, eax                        ; at init time, because it moves
        jnz     SHORT HIOCB_Got_FirstV86Addr    ; during init.

        VMMcall _GetFirstV86Page
        shl     eax, 12
        mov     [VDNET_FirstV86Addr], eax

HIOCB_Got_FirstV86Addr:
        cmp     esi, eax                        ; above the line?
        jl      SHORT HIOCB_TestGlobal
        pop     eax
        jmp     HIOCB_Hook_Now

HIOCB_TestGlobal:
        ; we have to trust TestGlobalV86Mem.  QEMM511 makes it fail.

	VMMcall _TestGlobalV86Mem, <esi, <SIZE NIOCB_STRUC>, 0>
	test	eax, eax
	pop	eax
	jz	HIOCB_Hook_Now

;
;   The IOCB resides in global V86 memory.  If we are in DOS then we will
;   make the potentially dangerous assumption that this call is from the
;   redirector.  This is important since the redir does HUGE receives
;   that we do not want to hook.
;
	VxDcall DOSMGR_Get_DOS_Crit_Status	; Q: Is this from DOS?
	jnz	SHORT HIOCB_Dont_Hook		;    Y: No need to hook it


;
;   We're not in DOS so we need to make sure the buffer is in global memory.
;
	movzx	edi, [esi.io_fcode]		; EDI = Command
	cmp	VDNET_API_Def_Table[edi],VDN_No_Map ; Q: Does this cmd have a buff?
	je	SHORT HIOCB_Dont_Hook		;    N: Don't hook it
	cmp	VDNET_API_Def_Table[edi],VDN_Unknown; Q: Do we know about this one?
	jne	SHORT HIOCB_Test_Buff_Addr	;    Y: Test buffer address
						;    N: Make our best guess!
	cmp	[esi.io_plist], 0       	; Q: Is the buffer addr 0?
	je	SHORT HIOCB_Dont_Hook		;    Y: ASSUME it has no buffer
	cmp	[esi.io_psize], 0		; Q: Is the length field 0?
	je	SHORT HIOCB_Dont_Hook		;    Y: PROBABLY no buffer
						;    N: Assume it has a buffer
HIOCB_Test_Buff_Addr:
	push	eax
	movzx	eax, [esi.io_plist.io_buffer.fp_seg]
	shl	eax, 4
	movzx	ecx, [esi.io_plist.io_buffer.fp_off]
	add	eax, ecx			; EAX = Linear addr of buffer
	movzx	ecx, [esi.io_plist.io_buflen]   ; ECX = Size of buffer
	VMMcall _TestGlobalV86Mem, <eax, ecx, 0>; Q: Is this global memory?
	test	eax, eax
	pop	eax
	jz	SHORT HIOCB_Hook_Now		;    N: Must hook it
        
	movzx	esi, [ebp.Client_AX]
        cmp     esi, 0DE02h                     ; Special LANSESS CALL?
	jnz	SHORT HIOCB_Hook_Now		;    N: Must hook it



;
;   Don't need to hook this interrupt BUT if the VDNET has not entered
;   the critical section for this VM then we need to go into a crit section
;   now.
;
HIOCB_Dont_Hook:
	Assert_Cur_VM_Handle ebx
	mov	edi, [VDNET_CB_Offset]		; Set EDI to control blk offset
	bts	[ebx+edi.VDNET_CB_Flags], VNF_In_Crit_Bit
	jc	SHORT HIOCB_In_Crit_Section
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	xor	eax, eax
	mov	esi, OFFSET32 VDNET_End_Critical
	VMMcall Call_When_VM_Returns
HIOCB_In_Crit_Section:
	stc
	ret


;
;   2ND ENTRY POINT!  Jumped to from PM interrupt hooks!
;   We must hook this network control block.
;
HIOCB_Hook_Now:
	mov	edi, [VDNET_CB_Offset]		; Set EDI to control blk offset

	mov	cx, [ebp.Client_DS]
	shl	ecx, 16
	mov	cx, [ebp.Client_DX]		; ECX = IOCB's CS:IP

;
;   Debug sanity check.  Scan all the Hook Control Blocks to make sure that
;   we don't have an ACTIVE HCB that points to the same IOCB.
;
IFDEF DEBUG
	pushad
	mov	eax, [ebx+edi.VDNET_CB_Hook_List]
HIOCB_Search_Loop:
	test	eax, eax
	jz	SHORT HIOCB_Alloc_New
	cmp	[eax.HCB_Real_IOCB], ecx
	je	SHORT HIOCB_Test_Active
HIOCB_Test_Next:
	mov	eax, [eax.HCB_Next]
	jmp	SHORT HIOCB_Search_Loop

HIOCB_Test_Active:
	test	[eax.HCB_Flags], HF_IOCB_Active
	jz	SHORT HIOCB_Test_Next
        Client_Ptr_Flat esi, DS, DX
        cmp     [esi.io_fcode], PRU_CANCEL  ; using same IOCB OK for cancel
        jz      SHORT HIOCB_Test_Next
	Debug_Out "ERROR:  Hook control block #EAX active for IOCB #ECX which is being re-used"
	jmp	SHORT HIOCB_Test_Next

HIOCB_Alloc_New:
	popad
ENDIF

;
;   ESI -> IOCB
;
	Client_Ptr_Flat esi, DS, DX

;
;   Make sure it's OK to do HOOKED network activity on this VM.  If the
;   VM is exiting then fail all requests.
;
	test	[ebx+edi.VDNET_CB_Flags], VNF_VM_Dead
	jnz	HIOCB_Failed

;
;   It's OK to do this network request.  Try to allocate a Hook Control Block.
;
	call	NetBuff_Alloc_HCB		; Q: Did we get a HCB?
	jc	HIOCB_Failed    		;    N: Error

;
;   Initialize lots 'o fields in the Hook Control Block
;
	mov	[eax.HCB_Real_IOCB], ecx 	; Save SEG:OFF of real IOCB
	xor	ecx, ecx
	mov	[eax.HCB_Buf1_Handle], ecx	; No buffers
	mov	[eax.HCB_Buf2_Handle], ecx
	mov	[eax.HCB_VM_Handle], ebx	; This VM owns HCB
	mov	[eax.HCB_Flags], HF_Wait_For_IRET OR HF_IOCB_Active
	mov	[eax.HCB_IOCB_Lin_Addr], esi	; Save lin addr
HIOCB_Test_Exec_Mode:
	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT HIOCB_Add_To_List
	or	[eax.HCB_Flags], HF_From_PM

;
;   Add the HCB to the VM's list.
;
HIOCB_Add_To_List:
	mov	ecx, eax			; ECX -> Hook Ctrl Block
	xchg	ecx, [ebx+edi.VDNET_CB_Hook_List]	; Set new head/Get old head
	mov	[eax.HCB_Next], ecx		; Link HCB into list

;
;   Copy the IOCB into the HCB
;   For new IOCBs, copy only what we need, to avoid GP faults
;
	mov	edi, eax
	cld
        movzx   ecx, [esi.io_psize]             ; length of plist
	add	ecx, IOCB_MIN_SIZE              ; size of fixed portion of IOCB
        test    [esi.io_flags], MSG_NIOCB       ; unless it is an old iocb
        jnz     SHORT HIOCB_Copy_IOCB           ; in which case it must be max

	mov	ecx, SIZE OLD_IOCB_STRUC
HIOCB_Copy_IOCB:

	rep movsb

;
;   If command writes asynchronously then hook the POST procedure
;

IF ALLASYNC
	test	[eax.io_flags], (MSG_USRWAIT OR MSG_ASYNC)
	jnz	SHORT HIOCB_Setup_Post
        
        xor     cx,cx
        mov     cl, [VDNET_Make_Sync_Async]
        jcxz    SHORT HIOCB_Map_Call

;   See if this is a request we want to make asynchronous
;   no point doing this if it won't block anyway (i.e. LOCALINFO)
;   or if DNP doesn't like it for some other reason

        xor     cx,cx
        mov     cl, [eax.io_fcode]
        mov     edx, 1
        shl     edx, cl
        test    edx, [VDNET_Block_Mask]
        jz      SHORT HIOCB_Map_Call
        cmp     ebx, [VDNET_SYSVM]                 ; is this the system VM?
        jz      SHORT HIOCB_Map_Call            ; yes, don't even try it

;
;   Make this request asynchronous, and make VM wait until completion
;
	or      [eax.HCB_Flags], HF_Suspend_Until_Post
	or	[eax.io_flags], MSG_ASYNC
ELSE
	test	[eax.io_flags], (MSG_USRWAIT OR MSG_ASYNC)
	jz	SHORT HIOCB_Map_Call
ENDIF

HIOCB_Setup_Post:
	or	[eax.HCB_Flags], HF_Wait_For_POST OR HF_Wait_For_Sim_POST
	mov	ecx, [VDNET_Post_Hook_CSIP]
        test    [eax.io_flags], MSG_NIOCB
        jnz     SHORT HIOCB_Callback_NIOCB
        mov     [eax.old_ciocb], ecx
        jmp     SHORT HIOCB_Callback_set
HIOCB_Callback_NIOCB:
	mov	[eax.io_ciocb], ecx
HIOCB_Callback_set:

        or      [eax.io_flags], MSG_CALLBACK

;
;   Okie Dokie, do the call now.  At this point EDX = # of int to reflect
;   EBX = Cur_VM_Handle, and  EAX -> HCB.
;
HIOCB_Map_Call:
	movzx	edi, [eax.io_fcode]
	movzx	edi, VDNET_API_Def_Table[edi]
	call	VDNET_Map_Proc_Table[edi]

HIOCB_Abort:
	clc
	ret


;
;   Fail this call.  Either we could not allocate a HCB or the VM is about
;   to exit and we can't allow any more net requests.  It is assumed at this
;   point the ESI -> real IOCB.
;
HIOCB_Failed:
	mov	ax, ENOMEM		; "no memory" error
	mov	[esi.io_errno], ax
        mov     ax, DN_ERROR
	mov	[esi.io_status], ax
	mov	[ebp.Client_AX], ax
	jmp	HIOCB_Abort

EndProc VDNET_Hook_IOCB


;******************************************************************************
;
;   VDNET_End_Critical
;
;   DESCRIPTION:
;	This procedure is called when a VM returns from a NetBIOS call that
;	was not hooked.  It exits the critical section and resets the
;	flag in the control block that indicates that we are in a network
;	critical section.
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	EBX
;
;==============================================================================

BeginProc VDNET_End_Critical

	add	ebx, [VDNET_CB_Offset]		; EBX -> VDNET crtl blk
	and	[ebx.VDNET_CB_Flags], NOT VNF_In_Crit
	VMMjmp	End_Critical_Section		; Reset flag and end crit

EndProc VDNET_End_Critical


;******************************************************************************
;
;   VDNET_No_Map
;
;   DESCRIPTION:  This routine maps calls that require only the IOCB to be
;                 mapped into low memory.  The IOCB contains NO pointers,
;                 or the pointers have already been mapped.
;
;   ENTRY:
;	EAX -> HCB
;	EBX = Cur_VM_Handle
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;	ESI, EDI, Flags
;
;==============================================================================

BeginProc VDNET_No_Map

IFDEF DEBUG
	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp
ENDIF

	mov	edi, eax

	VMMcall Begin_Nest_V86_Exec

	push	ecx
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	pop	ecx

	push	DWORD PTR [ebp.Client_DS]
	push	[ebp.Client_EDX]

	movzx	esi, [HCB_Segment]
	mov	[ebp.Client_DS], si
	shl	esi, 4
	sub	eax, esi
	mov	[ebp.Client_DX], ax

	mov	ax, [0DE01h]
        mov     [ebp.Client_AX], ax
        mov     eax, 6Eh
	VMMcall Exec_Int

	mov	eax, edi

	pop	[ebp.Client_EDX]
	pop	DWORD PTR [ebp.Client_DS]

	VMMcall End_Critical_Section

	VMMcall End_Nest_Exec

	and	[eax.HCB_Flags], NOT HF_Wait_For_IRET

IF ALLASYNC
        test    [eax.HCB_FLAGS], HF_Suspend_Until_Post
        jz      SHORT VDNET_NM_do_update

IF ADJUSTPRI
        push    eax
        mov     eax, VDNET_Completion_Boost
        neg     eax
        VMMcall Adjust_Exec_Priority
        pop     eax
ENDIF
VDNET_NM_poll_loop:
        cmp     [eax.io_status], DN_PENDING
        jnz     SHORT VDNET_NM_done_polling
	VMMcall Begin_Nest_V86_Exec
        VMMcall Resume_Exec
	VMMcall End_Nest_Exec
        VMMCall Release_Time_Slice
        jmp     SHORT VDNET_NM_poll_loop
VDNET_NM_done_polling:
        ret                                     ; should be all done
ENDIF

VDNET_NM_do_update:
        test    [eax.io_flags], MSG_CALLBACK    ; did we set up a callback?
        jnz     SHORT VDNET_NM_Update           ; yes, IOCB is still busy
                                                
	and	[eax.HCB_Flags], NOT (HF_Wait_For_Sim_POST OR HF_Wait_For_POST)
	call	VDNET_Clear_Post_Crit

VDNET_NM_Update:
	CallRet Update_IOCB

EndProc VDNET_No_Map


;******************************************************************************
;
;   VDNET_Unknown
;
;   DESCRIPTION:
;	This is a bad place to end up.	If we see a NetBIOS call that we
;	don't know how to translate, we come here.
;
;   ENTRY:
;	EAX -> HCB
;	EBX = Cur_VM_Handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================


BeginProc VDNET_Unknown

IFDEF DEBUG
	pushad
	mov	cl, [eax.io_fcode]
	Debug_Out "Warning:  Unknown network command #CL.  Hook Ctrl Blk = #EAX"
	popad
ENDIF
	cmp	[eax.io_plist.io_buffer], 0 	; Q: Is the buffer addr 0?
	je	VDNET_No_Map 		;    Y: ASSUME it has no buffer
	cmp	[esi.io_psize], 0		; Q: Is the length field 0?
	je	VDNET_No_Map 		;    Y: PROBABLY no buffer
	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jz	VDNET_Buffer_In_Out
	lar	cx, [eax.io_plist.io_buffer.fp_seg] ; Q: Valid selector
IFDEF DEBUG
	jz	VDNET_Buffer_In_Out  ;    Y: ASSUME it has a buffer
ELSE
	jz	short VDNET_Buffer_In_Out  ;    Y: ASSUME it has a buffer
ENDIF
	Debug_Out "WARNING:  Buffer pointer in unknown command is non-zero with INVALID SELECTOR in buffer pointer"
	jmp	VDNET_No_Map

EndProc VDNET_Unknown


;******************************************************************************
;
;   VDNET_Map_In_Out
;
;   DESCRIPTION:
;	This procedure is used for IOCB APIs that have buffers but that
;	will return quickly enough that they do not need to be mapped into
;	global memory.	However, if the Int 6eh came from a protected mode
;	application then we must map the buffers.
;
;   ENTRY:
;	EAX -> HCB
;	EBX = Cur_VM_Handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Map_In_Out

VDNET_Map_In 	LABEL NEAR
VDNET_Map_Out	LABEL NEAR

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	VDNET_Must_Buffer
	test	[eax.io_flags], (MSG_USRWAIT OR MSG_ASYNC)
	jz	VDNET_No_Map
	or	[eax.HCB_Flags], HF_POST_Crit
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	inc	[VDNET_Crit_Count] 		; In crit section again
	cmp	[VDNET_Crit_Count], 1		; Q: First crit call?
	ja	VDNET_No_Map 		;    N: Ignore this one
						;    Y: Schedule time-out
	mov	[VDNET_Crit_VM_Handle], ebx
	mov	esi, [VDNET_CB_Offset]
	test	[ebx+esi.VDNET_CB_Flags], VNF_Timed_Out
	jnz	VDNET_No_Map
	push	eax
	mov	eax, [VDNET_Crit_Time_Out]
	test	eax, eax
	jz	SHORT VDNET_MIO_Timeout_Set
	mov	esi, OFFSET32 VDNET_Hang_Error
	VMMcall Set_Global_Time_Out
	mov	[VDNET_Time_Out_Handle], esi
VDNET_MIO_Timeout_Set:
	pop	eax
	jmp	VDNET_No_Map

EndProc VDNET_Map_In_Out


;******************************************************************************
;
;   VDNET_Buffer_In_Out
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX -> HCB
;	EBX = Cur_VM_Handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Buffer_In_Out

VDNET_Buffer_In	LABEL NEAR
VDNET_Buffer_Out	LABEL NEAR

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT VDNET_Must_Buffer
	test	[eax.io_flags], (MSG_USRWAIT OR MSG_ASYNC)
	jz	VDNET_No_Map

VDNET_Must_Buffer:
        test    [eax.io_flags], MSG_NIOCB
        jz      SHORT VDNET_Buffer_Old_IOCB

	movzx	ecx, [eax.io_plist.io_buflen]
	mov	esi, [eax.io_plist.io_buffer]
	call	NetBuff_Map_Buffer
	jc	SHORT VDNET_Buff_Error
	mov	[eax.io_plist.io_buffer], edi
        jmp     SHORT VDNET_Save_Handle
        
VDNET_Buffer_Old_IOCB:
        movzx   ecx, [eax.old_plist.io_buflen]
        mov     esi, [eax.old_plist.io_buffer]
	call	NetBuff_Map_Buffer
	jc	SHORT VDNET_Buff_Error
	mov	[eax.old_plist.io_buffer], edi

VDNET_Save_Handle:
	mov	[eax.HCB_Buf1_Handle], esi

	CallRet VDNET_No_Map

;   Can't allocate a buffer.  If the user has specified that large requests
;   should be MAPPED then do so.  Otherwise, fail the command.
;
VDNET_Buff_Error:
	cmp	[VDNET_Crit_If_No_Buff], False	; Q: User want this mapped?
	je	SHORT VDNET_Fail_Command	;    N: Fail the command
	test	[ebx.CB_VM_Status], VMStat_PM_Exec ; Y: Q: In PMode?
	jnz	SHORT VDNET_Fail_Command	;	   Y: FAIL IT ANYWAY!
						;	   N: Map this one
	jmp	VDNET_Map_In_Out		; Map the command

;
;
;   Could not map the buffer in extended memory.  Return "too many commands"
;   and free the HCB.  We do this buy placing the error return condition in
;   the HCB, resetting all the busy flags and then calling Update_IOCB.	Note
;   that any map handles that are valid will be freed by Update_IOCB
;
;   At this point, ECX = Size of buffer request that failed.
;
VDNET_Fail_Command:
	mov	[eax.io_status], DN_ERROR
	mov	[eax.io_errno], ENOMEM
	mov	[ebp.Client_AX], DN_ERROR

	and	[eax.HCB_Flags], NOT (HF_Wait_For_IRET OR HF_Wait_For_Sim_POST OR HF_Wait_For_POST)
	call	VDNET_Clear_Post_Crit

VDNET_Buff_Err_Free_HCB:
	push	ecx
	call	Update_IOCB
	pop	ecx

;
;   Tell the user that something bad has happened
;
	movzx	eax, [VDNET_Req_Buff]
	test	eax, eax
	jz	SHORT VDNET_Buff_Err_Exit

	lea	edi, [VDNET_Min_Buff_Size]	; Set buffer size field of msg
	cld					; Clear dir flag for stosbs

	mov	[VDNET_Req_Buff], 0
	add	ecx, 0FFFh			; Round up to next page
	shr	ecx, 12 			; and convert to pages
	add	eax, ecx
	shl	eax, 2				; Convert to K
	mov	esi, eax			; Save for later
	xor	edx, edx
	mov	ecx, 100
	idiv	ecx
	test	al, al				; Q: Is high digit 0?
	jz	SHORT VDNET_Try_2nd_Char
	add	al, "0"
	stosb

VDNET_Try_2nd_Char:
	mov	eax, edx
	aam					; AX = BCD buffer size
	add	eax, ("0" * 100h) + "0" 	; Convert to ASCII
	cmp	esi, 10 			; Q: Is # at least 10
	jb	SHORT VDNET_Put_Digit	;    N: Set single digit
	xchg	ah, al
	stosb
	mov	al, ah

VDNET_Put_Digit:
	stosb					; Slap the low digit into buff

	Assert_VM_Handle ebx

	mov	eax, MB_OK OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL
	mov	ecx, OFFSET32 VDNET_Insuff_Buff_Msg
	xor	edi, edi			; Standard caption
	xor	esi, esi			; No call back

	VxDcall SHELL_Message

VDNET_Buff_Err_Exit:
	ret

EndProc VDNET_Buffer_In_Out



;******************************************************************************
;
;   VDNET_SIOCTL
;
;   DESCRIPTION:  Handle SIOCTL.  This call returns immediately, so we don't
;                 have to worry about async.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_SIOCTL
    
	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jz	VDNET_No_Map

	movzx   ecx, [eax.io_plist.sio_request]
        test    [eax.io_flags], MSG_NIOCB
        jnz     SHORT VDNET_SI_Fun
        movzx   ecx, [eax.old_plist.sio_request]
VDNET_SI_Fun:
	cmp     ecx, FIONBIO
	jz      SHORT VDNET_SI_Byte
	mov     ecx, 2      ; 1 word
	jmp     SHORT VDNET_SI_Map

VDNET_SI_Byte:

        mov     ecx, 1      ; 1 byte

VDNET_SI_Map:

        test    [eax.io_flags], MSG_NIOCB
        jz      SHORT VDNET_SI_Mapold
	mov	esi, [eax.io_plist.sio_argp] ; get address of value
	call	NetBuff_Map_Buffer
	jc	VDNET_Buff_Error
	mov	[eax.io_plist.sio_argp], edi
	CallRet VDNET_Save_Handle

VDNET_SI_Mapold:
	mov	esi, [eax.old_plist.sio_argp] ; get address of value
	call	NetBuff_Map_Buffer
	jc	VDNET_Buff_Error
	mov	[eax.old_plist.sio_argp], edi
	CallRet VDNET_Save_Handle
    
EndProc VDNET_SIOCTL

;******************************************************************************
;
;   VDNET_SETSOCKOPT
;
;   DESCRIPTION: Handle SETSOCKOPT.  This call returns immediately, so
;                we don't have to worry about async.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_SETSOCKOPT
    
	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jz	VDNET_No_Map

        test    [eax.io_flags], MSG_NIOCB
        jz      SHORT VDNET_SETSOCKOPT_old

	movzx   ecx, [eax.io_plist.sop_level]
	cmp     ecx, SOL_SOCKET       ; is it socket-level?
	jz      VDNET_No_Map          ; yes, no value to worry about

	movzx	ecx, [eax.io_plist.sop_optlen] ; get length of value
	mov	esi, [eax.io_plist.sop_optval] ; and address
	call	NetBuff_Map_Buffer
	jc	VDNET_Buff_Error
	mov	[eax.io_plist.sop_optval], edi
	CallRet VDNET_Save_Handle

VDNET_SETSOCKOPT_old:
	movzx   ecx, [eax.old_plist.sop_level]
	cmp     ecx, SOL_SOCKET       ; is it socket-level?
	jz      VDNET_No_Map          ; yes, no value to worry about

	movzx	ecx, [eax.old_plist.sop_optlen] ; get length of value
	mov	esi, [eax.old_plist.sop_optval] ; and address
	call	NetBuff_Map_Buffer
	jc	VDNET_Buff_Error
	mov	[eax.old_plist.sop_optval], edi
	CallRet VDNET_Save_Handle
    
EndProc VDNET_SETSOCKOPT

;******************************************************************************
;
;   VDNET_GETSOCKOPT
;
;   DESCRIPTION:  Handle GETSOCKOPT.  All these calls return immediately,
;                 so async-ness can be ignored.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_GETSOCKOPT

	movzx	ecx, 	[eax.io_plist.sop_optlen] ; get length of value
        cmp     ecx, MAXLEN_GETSOCKOPT
        jle     short getok
        mov     [eax.io_plist.sop_optlen], MAXLEN_GETSOCKOPT
getok:
	CallRet    VDNET_SETSOCKOPT
    
EndProc VDNET_GETSOCKOPT

;******************************************************************************
;
;   VDNET_LOCALINFO
;
;   DESCRIPTION:  Handle LOCALINFO.  All these calls return immediately,
;                 so async-ness can be ignored.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_LOCALINFO

        mov     esi, [eax.io_plist.lcl_decnet_path]    ; get address of buffer
        test    [eax.io_flags], MSG_NIOCB
        jnz     SHORT VDNET_LOCALINFO_tp
        mov     esi, [eax.old_plist.lcl_decnet_path]   ; get address of buffer
VDNET_LOCALINFO_tp:
        test    esi,esi
        jz      VDNET_No_Map
        mov     ecx, 78                                ; magic maximum length
        call    NetBuff_Map_Buffer
        jc      VDNET_Buff_Error
        test    [eax.io_flags], MSG_NIOCB
        jz      SHORT VDNET_LOCALINFO_savaddr_old
        mov     [eax.io_plist.lcl_decnet_path], edi
	CallRet VDNET_Save_Handle

VDNET_LOCALINFO_savaddr_old:
        mov     [eax.old_plist.lcl_decnet_path], edi
	CallRet VDNET_Save_Handle

    
EndProc VDNET_LOCALINFO

;******************************************************************************
;
;   VDNET_NMH
;
;   DESCRIPTION:  Handle (undocumented) NMH call
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_NMH

	test	[ebx.CB_VM_Status], VMStat_PM_Exec   ; if not protected-mode, 
	jz	SHORT VDNET_NMH_dont_map             ;  don't map

	movzx   ecx, [eax.io_plist.nmh_val.fp_seg]   ; if "seg" is zero,
        jcxz    VDNET_NMH_dont_map                   ;  not pointer, don't map

        movzx   ecx, [eax.io_plist.nmh_cnt]          ; get size of argument
        jcxz    VDNET_NMH_dont_map                   ; if zero, don't map
        
	mov	esi, [eax.io_plist.nmh_val]          ; get address of value
	call	NetBuff_Map_Buffer
	jc	VDNET_Buff_Error
	mov	[eax.io_plist.nmh_val], edi          ; store mapped address
	mov	[eax.HCB_Buf1_Handle], esi           ; keep handle so we can

VDNET_NMH_dont_map:	                                             ;  free it later

	CallRet VDNET_No_Map
    
EndProc VDNET_NMH


;******************************************************************************
;
;   VDNET_Cancel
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

BeginProc VDNET_Cancel

	mov	edi, [eax.io_plist.io_buffer]
        test    [eax.io_flags], MSG_NIOCB
        jnz     SHORT VDNET_C_gethooks
        mov     edi, [eax.old_plist.io_buffer]
VDNET_C_gethooks:
	mov	ecx, [VDNET_CB_Offset]
	mov	ecx, [ecx+ebx.VDNET_CB_Hook_List]
VDNET_C_Search_Loop:
	jecxz	SHORT VDNET_C_Not_Found
        cmp     ecx, eax            ; Not the one we're canceling with please!
        jz      SHORT VDNET_C_Next     ; test needed because IOCB reuse is ok here
	cmp	[ecx.HCB_Real_IOCB], edi
	je	SHORT VDNET_C_Found_Hook
VDNET_C_Next:
	mov	ecx, [ecx.HCB_Next]
	jmp	VDNET_C_Search_Loop

VDNET_C_Found_Hook:
	test	[ecx.HCB_Flags], HF_Wait_For_Sim_Post
	jz	SHORT VDNET_C_Really_Cancel
	test	[ecx.HCB_Flags], HF_Wait_For_Post
	jnz	SHORT VDNET_C_Really_Cancel
	or	[ecx.HCB_Flags], HF_Canceled
	and	[ecx.HCB_Flags], NOT HF_IOCB_Active
;
;   Now update the current IOCB (the one doing the cancel)
;
	mov	[eax.io_status], DN_SUCCESS
	mov	[eax.io_errno],  0
	mov	[ebp.Client_AX], DN_SUCCESS
	and	[eax.HCB_Flags], NOT (HF_Wait_For_POST OR HF_Wait_For_Sim_POST OR HF_Suspend_Until_Post)
	call	VDNET_Clear_Post_Crit

VH_C_Quick_Exit:
	ret


VDNET_C_Not_Found:
	Trace_Out "Can't find HCB for canceled IOCB (Usually NOT an error)"
	jmp	VDNET_No_Map


VDNET_C_Really_Cancel:
	movzx	esi, [HCB_Segment]
	mov	[eax.io_plist.io_buffer.fp_seg], si
	shl	esi, 4
	push	ecx
	sub	ecx, esi
	mov	[eax.io_plist.io_buffer.fp_off], cx
	pop	ecx

        test    [eax.io_flags], MSG_NIOCB
        jnz     SHORT VDNET_C_Really_Really
	movzx	esi, [HCB_Segment]
	mov	[eax.old_plist.io_buffer.fp_seg], si
	shl	esi, 4
	push	ecx
	sub	ecx, esi
	mov	[eax.old_plist.io_buffer.fp_off], cx
	pop	ecx

VDNET_C_Really_Really:
IF 0
        ; This prevents the IOCB from being freed 
	or	[ecx.HCB_Flags], HF_Canceling
ENDIF
	call	VDNET_No_Map
	cmp	[ebp.Client_AL], 0
	jne	SHORT VDNET_C_Exit
	and	[ecx.HCB_Flags], NOT HF_Canceling OR HF_Wait_For_Post OR HF_Wait_For_Sim_Post OR HF_Suspend_Until_Post
	xchg	eax, ecx
	call	VDNET_Clear_Post_Crit
	xchg	eax, ecx

VDNET_C_Free_Canceled_HCB:
	test	[ecx.HCB_Flags], HF_Busy_Mask
	jnz	SHORT VDNET_C_Exit

	xchg	eax, ecx
	call	VDNET_Free_HCB
	xchg	eax, ecx

VDNET_C_Exit:
	ret

EndProc VDNET_Cancel


;******************************************************************************
;
;   VDNET_Update_LOCALINFO
;
;   DESCRIPTION: Update IOCB from calls that have no pointers
;                This simply copies the entire plist from the HCB
;                back to the real IOCB
;
;   ENTRY:  esi -> HCB.io_plist,
;           edi -> real IOCB.io_plist
;           ecx = HCB.io_psize
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Update_LOCALINFO

    sub ecx,4   ; dnet_path pointer is last item, don't copy it.
    rep movsb
    ret
    
EndProc VDNET_Update_LOCALINFO


;******************************************************************************
;
;   VDNET_Update_No_Map
;
;   DESCRIPTION: Update IOCB from calls that have no pointers
;                This simply copies the entire plist from the HCB
;                back to the real IOCB
;
;   ENTRY:  esi -> HCB.io_plist,
;           edi -> real IOCB.io_plist
;           ecx = HCB.io_psize
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Update_No_Map

VDNET_Update_Unknown	LABEL NEAR

    rep movsb
    ret
    
EndProc VDNET_Update_No_Map


;******************************************************************************
;
;   VDNET_Update_Buffer_In
;
;   DESCRIPTION: Update IOCB plist from RCV/RCVOOB call
;                all that is needed is to update the received byte count
;
;   ENTRY:  esi -> HCB.io_plist,
;           edi -> real IOCB.io_plist
;           ecx = HCB.io_psize
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Update_Buffer_In

    mov cx, [esi.io_buflen]
    mov [edi.io_buflen], cx
    ret
    
EndProc VDNET_Update_Buffer_In

;******************************************************************************
;
;   VDNET_Update_NMH
;
;   DESCRIPTION: Update the plist from an NMH call.  Currently the only
;                call that returns data *in the block* is NMH_GETVER
;                Most calls that return data use nmh_val as a pointer
;                through which they store the returned data.  The region
;                nmh_val points to was mapped before the call (if nmh_val
;                looks like a far pointer), so the data is already there.
;                if the original value of nmh_val is zero in the high-order
;                word, then nmh_val cannot be a pointer, so we can assume
;                that the plist can be copied back.
;
;   ENTRY:  esi -> HCB.io_plist,
;           edi -> real IOCB.io_plist
;           ecx = HCB.io_psize
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Update_NMH

    mov dx,[edi.io_plist.nmh_val.fp_seg] ; get seg half of original value
    or  dx,dx                            ; if zero
    jz VDNET_Update_No_Map               ; copy the entire block back
    ret                                  ; otherwise do nothing
    
EndProc VDNET_Update_NMH

;******************************************************************************
;
;   VDNET_Update_Nothing
;
;   DESCRIPTION: do nothing.  the plist does not want to be updated
;
;   ENTRY:  esi -> HCB.io_plist,
;           edi -> real IOCB.io_plist
;           ecx = HCB.io_psize
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Update_Nothing
VDNET_Update_GETSOCKOPT	LABEL NEAR
VDNET_Update_SETSOCKOPT	LABEL NEAR
VDNET_Update_SIOCTL	LABEL NEAR
VDNET_Update_Cancel	LABEL NEAR
VDNET_Update_Buffer_Out	LABEL NEAR

    ret
    
EndProc VDNET_Update_Nothing

;******************************************************************************
;
;   VDNET_Post_Hook
;
;   DESCRIPTION:
;	This procedure is called for every POST to a HCB.  Note that it
;	DOES NOT update the IOCB at this point even if the IOCB does not have
;	a POST call-back.  This is so that we can leave the IOCB unlocked.
;	If the IOCB memory is not present then we must not touch it until the
;	priority VM event is processed.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	Client_ES:BX -> Hook Control Block
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Post_Hook

	VMMcall Simulate_Far_Ret

	movzx	edx, [HCB_Segment]
IFDEF DEBUG
	cmp	dx, [ebp.Client_ES]
	je	SHORT VDNET_PH_Segment_OK
	Debug_Out "ERROR:  Invalid segment on POST!"
VDNET_PH_Segment_OK:
ENDIF
	shl	edx, 4
	movzx	esi, [ebp.Client_BX]
	add	edx, esi			; EDX -> Hook control block

	and	[edx.HCB_Flags], NOT HF_Wait_For_POST

	mov	ebx, [edx.HCB_VM_Handle]	; We'll call this guy
	mov	edi, [VDNET_CB_Offset]		; as long has he's not dead
	test	[ebx+edi.VDNET_CB_Flags], VNF_VM_Dead
	jnz	SHORT VDNET_PH_Exit

IF ALLASYNC
        btr     [edx.HCB_Flags], HF_Suspend_Until_POST_Bit
        jnc     SHORT VDNET_PH_wake_up

IF ADJUSTPRI
; restore priority that we took away while blocked

        mov     eax, [VDNET_Completion_Boost]
        VMMCall Adjust_Exec_Priority
ENDIF
        
;	bt	[ebx.CB_VM_Status], VMStat_Suspended_Bit
;	jnc     SHORT VDNET_PH_test_cur

VDNET_Resume: ;debugging label

;        VMMcall Resume_VM
;        jnc     SHORT VDNET_PH_test_cur
;        Debug_Out "ERROR: Can't resume VM #EBX"
;       ;jmp     SHORT VDNET_PH_test_cur
VDNET_PH_wake_up:
VDNET_PH_test_cur:
ENDIF
;
;   Tell the time-slicer to run this VM again
;
	VMMcall Wake_Up_VM


	VMMcall Test_Cur_VM_Handle
	je	SHORT VDNET_Post_Event

	mov	esi, OFFSET32 VDNET_POST_Event
	mov	ecx, PEF_Wait_For_STI
	mov	eax, High_Pri_Device_Boost
	VMMjmp	Call_Priority_VM_Event

VDNET_PH_Exit:
	ret

EndProc VDNET_Post_Hook


;******************************************************************************
;
;   VDNET_POST_Event
;
;   DESCRIPTION:
;	Note that this procedure resets the HF_IOCB_Active flag AFTER updating
;	the IOCB.  Although Update_IOCB may free the hook control block, it
;	is OK to reset the flag since the HCB would not have yet been removed
;	from the free list.
;
;   ENTRY:
;	EBX = Current VM Handle
;	EDX -> Hook Control Block
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc VDNET_POST_Event

	mov	edi, [VDNET_CB_Offset]
	test	[ebx+edi.VDNET_CB_Flags], VNF_VM_Dead
	jnz	VDNET_PE_Exit

	mov	eax, edx

	and	[eax.HCB_Flags], NOT HF_Wait_For_Sim_Post
	call	VDNET_Clear_Post_Crit

VDNET_PE_Test_Canceled:
	test	[eax.HCB_Flags], HF_Canceled
	jnz	VDNET_PE_Canceled

	mov	ecx, [eax.HCB_IOCB_Lin_Addr]    ; get the real IOCB
	test	[eax.HCB_Flags], HF_From_PM	;protected mode app?
        jz      short VDNET_PE_VirtMode		;no, skip addr fix
        push	eax				;save HCB addr
        mov     esi, [eax.HCB_Real_IOCB]	;get addr to recalculate
        mov	eax, esi			;
        shr     eax, 16         		; get the selector
        VMMcall _SelectorMapFlat, <ebx, eax, 0>	;re-convert addr
        movzx   esi, si				;offset still valid
        add     esi, eax			;put in selector
        pop	eax				;restore HCB addr
        mov	[eax.HCB_IOCB_Lin_Addr],esi	;reset address
        mov	ecx,esi				;update ecx
VDNET_PE_VirtMode:
        test    [ecx.io_flags], MSG_CALLBACK    ; see if user wanted a callback
        jz      VDNET_PE_Dont_Sim_Post             ; nope, don't do it.
	mov	ecx, [ecx.io_ciocb]             ; he did, so get routine addr
	test	ecx, ecx                        ; sanity check
	jz	VDNET_PE_Dont_Sim_Post             ; don't jump off a cliff
                                                ; just because user said to
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	Push_Client_State

	test	[eax.HCB_Flags], HF_From_PM
	jnz	SHORT VDNET_PE_Set_To_PMode
	VMMcall Begin_Nest_V86_Exec
	jmp	SHORT VDNET_PE_Exec_Nested
VDNET_PE_Set_To_PMode:
	VMMcall Begin_Nest_Exec

VDNET_PE_Exec_Nested:
	mov	esi, [eax.HCB_IOCB_Lin_Addr]
        test    [eax.io_flags], MSG_NIOCB
        jnz     SHORT VDNET_PE_NIOCB
	mov	esi, [esi.old_ciocb]
        jmp     SHORT VDNET_PE_Gotcba
VDNET_PE_NIOCB:
        mov     esi, [esi.io_ciocb]
VDNET_PE_Gotcba:

	mov	edx, [eax.HCB_Real_IOCB]
IFDEF DEBUG2
	Trace_Out "NIOCB callback, IOCB: #edx  HCB: #eax"
ENDIF
	mov	[ebp.Client_DX], dx
	shr	edx, 16
	mov	[ebp.Client_DS], dx
	mov	dx, [eax.io_status]
	mov	[ebp.Client_AX], dx
IFDEF DEBUG
	test	[eax.HCB_Flags], HF_IOCB_Active
	jnz	short VDNET_PE_Update
	mov	edi,[eax.HCB_Flags]
	Trace_Out "NIOCB callback with NO Active Flag!, Flags: #edi"
VDNET_PE_Update:
ENDIF
	call	Update_IOCB			; May FREE HCB but it is OK
	and	[eax.HCB_Flags], NOT HF_IOCB_Active  ; to reset flag since HCB free

	mov	ecx, esi
	movzx	edx, cx 			; EDX = Offset to call
	shr	ecx, 10h			; CX = Segment to call

        VMMcall Simulate_Far_Call
	VMMcall Resume_Exec

	VMMcall End_Nest_Exec
	Pop_Client_State

IFDEF DEBUG2
	Trace_Out "			NIOCB callback completed"
ENDIF
	VMMjmp	End_Critical_Section

;
;   No need to simulate a POST for the IOCB.
;
VDNET_PE_Dont_Sim_Post:
	call	Update_IOCB
	and	[eax.HCB_Flags], NOT HF_IOCB_Active
VDNET_PE_Exit:
	ret

;
;   This HCB was canceled.  If it's not busy (waiting for IRET) then free it.
;   DO NOT UPDATE THE IOCB since the cancel came AFTER the real POST but BEFORE
;   we posted to it (so we won't post to it).
;
VDNET_PE_Canceled:
	test	[eax.HCB_Flags], HF_Busy_Mask
	jnz	SHORT VDNET_PE_Exit
	CallRet VDNET_Free_HCB

EndProc VDNET_POST_Event

;******************************************************************************
;
;   VDNET_Clear_Post_Crit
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

BeginProc VDNET_Clear_Post_Crit

	btr	[eax.HCB_Flags], HF_Post_Crit_Bit
	jnc	SHORT VDNET_CPC_Exit

	dec	[VDNET_Crit_Count]
	jnz	SHORT VDNET_CPC_End_Crit
	push	esi
	xor	esi, esi
	xchg	esi, [VDNET_Time_Out_Handle]
	VMMcall Cancel_Time_Out
	pop	esi

VDNET_CPC_End_Crit:
	VMMcall End_Critical_Section

VDNET_CPC_Exit:
	ret

EndProc VDNET_Clear_Post_Crit


;******************************************************************************
;
;   VDNET_Hang_Error
;
;   DESCRIPTION:
;	This procedure is called when a time-out occurs in a VM that is in
;	a critical section.  We will only display this error once per VM.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDNET_Hang_Error

	Trace_Out "VDNET WARNING:  Time-out for critical section ownership"

	mov	[VDNET_Time_Out_Handle], 0

;
;   If the VM causing the hang is exclusive and the focus VM and the only
;   VM scheduled then we won't print the message.
;
	VMMcall Get_Time_Slice_Info
	cmp	eax, 1
	ja	SHORT VDNET_HE_Print_Msg
	cmp	ebx, [VDNET_Crit_VM_Handle]
	jne	SHORT VDNET_HE_Print_Msg
	test	[ebx.CB_VM_Status], VMStat_Exclusive
	jnz	SHORT VDNET_HE_Exit

VDNET_HE_Print_Msg:
	mov	ebx, [VDNET_Crit_VM_Handle]
	mov	eax, MB_YESNO OR MB_ICONEXCLAMATION OR MB_SYSTEMMODAL
	mov	ecx, OFFSET32 VDNET_Hang_Err_Msg
	xor	edi, edi			; Standard caption
	xor	esi, esi			; No call back

	VxDcall SHELL_Sysmodal_Message

	cmp	eax, IDYES
	jne	SHORT VDNET_HE_Force_Focus
	xor	ecx, ecx
	mov	[VDNET_Crit_VM_Handle], ecx
	mov	[VDNET_Crit_Count], ecx
	VMMcall Nuke_VM
	jmp	SHORT VDNET_HE_Exit

VDNET_HE_Force_Focus:
	mov	esi, 00000001H			; Special "Must stay there" flag
	xor	edi, edi			; No "VM causing trouble" parm
	xor	edx, edx
	mov	eax, Set_Device_Focus
	VMMcall System_Control
	add	ebx, [VDNET_CB_Offset]
	or	[ebx.VDNET_CB_Flags], VNF_Timed_Out

VDNET_HE_Exit:
	ret

EndProc VDNET_Hang_Error




;******************************************************************************
;
;   Update_IOCB
;
;   DESCRIPTION:
;	If the HCB is still active (HF_IOCB_Active bit is set) then this procedure
;	will copy the contents of the HCB to it's IOCB.  If the HCB is no longer
;	busy (even if the HF_IOCB_Active bit is set), the HCB will be freed.
;
;   ENTRY:
;	EAX -> HCB
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Update_IOCB

	pushad

	test	[eax.HCB_Flags], HF_IOCB_Active
	jz	short UIOCB_Copied

        mov	edi, [eax.HCB_IOCB_Lin_Addr]
	test	[eax.HCB_Flags], HF_From_PM
        jz      short Update_VirtMode

        push    eax
        mov     edi, [eax.HCB_Real_IOCB]
        mov     eax, edi
        shr     eax, 16         ; get the selector
        VMMcall _SelectorMapFlat, <ebx, eax, 0>
        movzx   edi, di
        add     edi, eax
        pop     eax
        
Update_Virtmode:        
        mov	esi, eax
        cld
        movsb                           ; function code
        movsw                           ; socket number
        add     esi, 2                  ; skip flags
        add     edi, 2                  ; skip flags
        movsd                           ; status and errno
        mov     ecx, 7                  ; skip psize, pad, and callback
        test    [eax.io_flags], MSG_NIOCB
        jnz     SHORT UIOCB_Do_plist
        mov     ecx, 2                  ; skip psize only

UIOCB_Do_plist:

	add	esi, ecx		; skip to plist
	add	edi, ecx                ; 
        movzx   ecx, [eax.io_psize]
        jecxz   UIOCB_Copied
	movzx	edx, [eax.io_fcode]
	movzx	edx, VDNET_API_Def_Table[edx]
	call	VDNET_Update_Proc_Table[edx]
        

UIOCB_Copied:
	test	[eax.HCB_Flags], HF_Busy_Mask
	jnz	SHORT UIOCB_Exit

;
;   This network control block is done!  Free our HCB and release any
;   buffer space we have allocated.
;
	call	VDNET_Free_HCB

UIOCB_Exit:
	popad
	ret


EndProc Update_IOCB


;******************************************************************************
;
;   VDNET_Free_HCB
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX -> Hook Control Block
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VDNET_Free_HCB

	push	ebx
	push	esi

	mov	esi, [eax.HCB_Buf1_Handle]
	call	NetBuff_Release_Buffer
	mov	esi, [eax.HCB_Buf2_Handle]
	call	NetBuff_Release_Buffer

	mov	ebx, [eax.HCB_VM_Handle]
	add	ebx, [VDNET_CB_Offset]
	lea	ebx, [ebx+VDNET_CB_Hook_List-HCB_Next]
FHCB_Loop:
	cmp	[ebx.HCB_Next], eax
	je	SHORT FHCB_Found_HCB
	mov	ebx, [ebx.HCB_Next]
	test	ebx, ebx
	jnz	FHCB_Loop
	Debug_Out "VDNET INTERNAL STATE ERROR"
	jmp	SHORT FHCB_Exit

FHCB_Found_HCB:
	mov	esi, [eax.HCB_Next]
	mov	[ebx.HCB_Next], esi

	call	NetBuff_Free_HCB

FHCB_Exit:
	pop	esi
	pop	ebx
	ret

EndProc VDNET_Free_HCB


;******************************************************************************
;
;   VDNET_Datalink_Hook
;
;   DESCRIPTION:
;
;       Datalink call hook
;           Fail Open-Portal calls unless in critical section or Exclusive VM
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	Client_ES:BX -> IOCB
;
;   EXIT:
;	CARRY FLAG clear if we ate the interrupt, set if we want to reflect it.
;
;   USES:
;	All registers and flags.
;
;==============================================================================

BeginProc VDNET_Datalink_Hook, High_Freq

	Assert_Cur_VM_Handle ebx


;
;   Determine what component it is for
;
        mov     ax, [ebp.Client_AX]
        cmp     ah, 0Ah                         ; Datalink call?
        jnz     SHORT DLH_Do_It                 ; no - get out of the way

        cmp     al, 1                           ; Open portal?
        jnz     SHORT DLH_Do_It                 ; no - let it go


        test    [ebx.CB_VM_Status], VMStat_Exclusive ; Exclusive VM?
        jnz     SHORT DLH_Do_It                 ; yes. Let it go
        push    ebx
        VMMCall Get_Crit_Section_Status
        pop     eax
        xchg    ebx, eax                        ; eax -> VM owning crit sect
        jecxz   DLH_Fail
        cmp     eax, ebx
        jz      SHORT DLH_Do_It                 ; it's us - let her rip
        Trace_Out "VM #EAX in crit sect during DL Open Portal by VM #EBX"

DLH_Fail:
        Trace_Out "Failing Datalink Open Portal call for VM #EBX"
        mov     [ebp.Client_AX], 08h            ; "No resources" error
        clc
        ret
        
IF 0        

;   Point ESI at the DCB
;
	movzx	esi, [ebp.Client_ES]
	shl	esi, 4
	movzx	ecx, [ebp.Client_BX]
	add	esi, ecx
	push	eax
	VMMcall _TestGlobalV86Mem, <esi, <SIZE DCB_STRUC>, 0>
	test	eax, eax
	pop	eax
	jz	DLH_Fail
ENDIF


IF 0
DLH_Make_Critical:
	mov	edi, [VDNET_CB_Offset]		; Set EDI to control blk offset
	bts	[ebx+edi.VDNET_CB_Flags], VNF_In_Crit_Bit
	jc	SHORT DLH_In_Crit_Section
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	xor	eax, eax
	mov	esi, OFFSET32 VDNET_End_Critical
	VMMcall Call_When_VM_Returns
ENDIF

DLH_Do_it:
	stc
	ret

EndProc VDNET_Datalink_Hook

;******************************************************************************
;
;   VDNET_LAT_Hook
;
;   DESCRIPTION:
;
;       LAT interrupt hook.
;
;           Fail ALL LAT calls unless in critical section or Exclusive VM
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	Client_ES:BX -> IOCB
;
;   EXIT:
;	CARRY FLAG clear if we ate the interrupt, set if we want to reflect it.
;
;   USES:
;	All registers and flags.
;
;==============================================================================

BeginProc VDNET_LAT_Hook, High_Freq

	Assert_Cur_VM_Handle ebx

;       test    [ebx.CB_VM_Status], VMStat_Exclusive ; Exclusive VM?
;       jnz     SHORT LATH_Do_It                     ; yes. Let it go

        push    ebx
        VMMCall Get_Crit_Section_Status
        pop     eax
        xchg    ebx, eax                        ; eax -> VM owning crit sect
        jecxz   LATH_Make_Critical
        cmp     eax, ebx
        jz      SHORT LATH_Do_It                ; it's us - let her rip
        Trace_Out "VM #EAX in crit sect during LAT call by VM #EBX"

IF 0
LATH_Fail:
        Trace_Out "Failing LAT call for VM #EBX"
        mov     [ebp.Client_AX], 8000h          ; Error
        clc
        ret
ENDIF
        
LATH_Make_Critical:
	mov	edi, [VDNET_CB_Offset]		; Set EDI to control blk offset
	bts	[ebx+edi.VDNET_CB_Flags], VNF_In_Crit_Bit
	jc	SHORT LATH_Do_It
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	xor	eax, eax
	mov	esi, OFFSET32 VDNET_End_Critical
	VMMcall Call_When_VM_Returns

LATH_Do_it:
	stc
	ret

EndProc VDNET_LAT_Hook

VxD_CODE_ENDS


;******************************************************************************
;	  R E A L   M O D E   I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_REAL_INIT_SEG

;
;   Network Control Block for testing if NetBIOS is installed
;
Test_IOCB    NIOCB_STRUC <22,0,MSG_NIOCB,0,0,SIZE LOCALINFO_STRUC>

;******************************************************************************
;
;   VDNET_Real_Init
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

vxdver	DB	'DECNET.386  V'
	DB	'0'+ VERSION,'.'
	DB	'0'+ VMINOR,'.'
	DB	'0'+ VPATCH / 10
	DB	'0'+ VPATCH MOD 10,' '
	DB	" ",0Dh, 0Ah, '$'

copyr	DB	"Copyright (c) Digital Equipment Corporation. "
	DB	"1990, 1991. All Rights Reserved."
	DB	" ",0Dh, 0Ah, '$'

BeginProc VDNET_Real_Init

;
;   If another netbios is loaded then don't load -- Just abort our load
;
;	test	bx, Duplicate_From_INT2F OR Duplicate_Device_ID
;	jnz	SHORT VDNET_RI_Abort_Load
;
;
;   Make sure the network is here by this logic:
;	If Int 6e vector = 0 then
;	    Abort load
;	else
;           Load us
;
	mov	ax, 356eh
	int	21h
	mov	ax, es
	or	ax, bx
	jz	SHORT VDNET_RI_Abort_Load
	cmp     byte ptr es:[bx-3], 'D'
	jne	SHORT VDNET_RI_Abort_Load
	cmp     word ptr es:[bx-2], 'PN'
	jne	SHORT VDNET_RI_Abort_Load

IFDEF DEBUG
	mov	ah,0Fh
	int	10h
	cmp	al,3
	je	short mode_ok
	mov	ax,3
	int	10h
mode_ok:
	mov	ax,0900h
	mov	dx,OFFSET vxdver
	int	21h
	mov	ax,0900h
	mov	dx,OFFSET copyr
	int	21h
ENDIF

	xor	bx, bx
	xor	si, si
	mov	ax, Device_Load_Ok
	ret

VDNET_RI_Abort_Load:
	xor	bx, bx
	xor	si, si
	mov	ax, Abort_Device_Load + No_Fail_Message
	ret

EndProc VDNET_Real_Init


VxD_REAL_INIT_ENDS

;------------------------------------------------------------------------------

	END	VDNET_Real_Init
