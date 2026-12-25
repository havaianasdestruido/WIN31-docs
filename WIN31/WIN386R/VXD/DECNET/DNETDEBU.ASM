PAGE 58,132
;******************************************************************************
TITLE DNETDEBU.ASM -- Network debugging code for DECNET.386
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
include dn.inc

	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE DECNET.Inc
	.LIST


;******************************************************************************
;				E Q U A T E S
;******************************************************************************

IFDEF DEBUG

VxD_DATA_SEG
	EXTRN	HCB_Segment:WORD
	EXTRN	VDNET_CB_Offset:DWORD

Command_Name_Table LABEL BYTE
    db  PRU_ATTACH,	"PRU_ATTACH     "
    db  PRU_DETACH,	"PRU_DETACH     "
    db  PRU_BIND,	"PRU_BIND       "
    db  PRU_LISTEN,	"PRU_LISTEN     "
    db  PRU_CONNECT,	"PRU_CONNECT    "
    db  PRU_ACCEPT,	"PRU_ACCEPT     "
    db  PRU_DISCONNECT,	"PRU_DISCONNECT "
    db  PRU_SHUTDOWN,	"PRU_SHUTDOWN   "
    db  PRU_RCVD,	"PRU_RCVD       "
    db  PRU_SEND,	"PRU_SEND       "
    db  PRU_ABORT,	"PRU_ABORT      "
    db  PRU_CONTROL,	"PRU_CONTROL    "
    db  PRU_SENSE,	"PRU_SENSE      "
    db  PRU_RCVOOB,	"PRU_RCVOOB     "
    db  PRU_SENDOOB,	"PRU_SENDOOB    "
    db  PRU_SOCKADDR,	"PRU_SOCKADDR   "
    db  PRU_PEERADDR,	"PRU_PEERADDR   "
    db  PRU_CONNECT2,	"PRU_CONNECT2   "

    db  PRU_PROTORCV,	"PRU_PROTORCVD  "
    db  PRU_PROTOSEND,	"PRU_PROTOSEND  "

    db  PRU_CANCEL,	"PRU_CANCEL     "
    db  PRU_LOCALINFO,	"PRU_LOCALINFO  "
    db  PRU_SELECT,	"PRU_SELECT     "
    db  PRU_SIOCTL,	"PRU_SIOCTL     "
    db  PRU_SETSOCKOPT,	"PRU_SETSOCKOPT "
    db  PRU_GETSOCKOPT,	"PRU_GETSOCKOPT "
    db  PRU_KERNELKNOW,	"PRU_KERNELKNOW "
    db  PRU_READLOG,	"PRU_READLOG    "
    db  PRU_WRITELOG,	"PRU_WRITELOG   "
    db  PRU_NMH ,	"PRU_NMH        "
    db  0FFh,           "UNKNOWN        "


Name_Len = 15

VxD_DATA_ENDS

Dump_If_Set MACRO Flag
	LOCAL	Dont_Dump
	test	eax, HF_&Flag
	jz	SHORT Dont_Dump
	Trace_Out "&Flag ", No_EOL
Dont_Dump:
	ENDM

VxD_CODE_SEG

;******************************************************************************
;
;   VDNET_Dump_Debug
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

BeginProc VDNET_Dump_Debug

	mov	edi, [VDNET_CB_Offset]
	VMMcall Get_Cur_VM_Handle

VDNET_DD_VM_Loop:
	mov	ecx, [ebx.edi.VDNET_CB_Hook_List]
	test	ecx, ecx
	jnz	SHORT VDNET_DD_VM_Hook_Loop
	Trace_Out " "
	Trace_Out "VM #EBX has no hook control blocks allocated"
	jmp	VDNET_DD_Next_VM

VDNET_DD_VM_Hook_Loop:
	Trace_Out " "
	Trace_Out "HCB #ECX for virtual machine #EBX"
	Trace_Out " "
	mov	eax, [ecx.HCB_Next]
	Trace_Out "        Next = #EAX"

	mov	eax, [ecx.HCB_Flags]
        shr     eax, 8
	VMMcall Debug_Convert_Hex_Binary
	Trace_Out "       Flags = #EAX", No_EOL
	mov	eax, [ecx.HCB_Flags]
	VMMcall Debug_Convert_Hex_Binary
	Trace_Out "#EAX ", No_EOL

	mov	eax, [ecx.HCB_Flags]
	Dump_If_Set Wait_For_IRET
	Dump_If_Set Wait_For_POST
	Dump_If_Set Wait_For_Sim_POST
	Dump_If_Set POST_Crit
	Dump_If_Set From_PM
	Dump_If_Set IOCB_Active
	Dump_If_Set Suspend_Until_POST
	Trace_Out " "

	mov	eax, [ecx.HCB_Real_IOCB]
	Trace_Out "    Real IOCB = ", No_EOL
	call	Dump_Seg_Off

	mov	eax, [ecx.HCB_IOCB_Lin_Addr]
	Trace_Out "IOCB Lin Addr = #EAX"

	mov	eax, [ecx.HCB_Buf1_Handle]
	Trace_Out " Buf1_Handle = #EAX"
	mov	eax, [ecx.HCB_Buf2_Handle]
	Trace_Out " Buf2_Handle = #EAX"

	movzx	eax, [ecx.io_fcode]
	Trace_Out "     Command = #AL -- ", No_EOL
	mov	esi, OFFSET32 Command_Name_Table
Find_Name_Loop:
	cmp	BYTE PTR [esi], 0FFh
	je	SHORT Print_Cmd_Name
	cmp	al, BYTE PTR [esi]
	je	SHORT Print_Cmd_Name
	add	esi, Name_Len+1
	jmp	Find_Name_Loop
Print_Cmd_Name:
	inc	esi
	mov	eax, Name_Len
	call	Print_String

	mov	ax, [ecx.io_socket]
	Trace_Out "     Socket = #AX"

	mov	ax, [ecx.io_flags]
	Trace_Out "     Flags  = #AX"

	mov	ax, [ecx.io_status]
	Trace_Out "     Status = #AX"

        mov	ax, [ecx.io_errno]
	Trace_Out "     Errno  = #AX"

	mov	eax, [ecx.io_ciocb]
	Trace_Out "  Callback = ", No_EOL
	call	Dump_Seg_Off

        mov     al, [ecx.io_fcode]
        cmp     al, PRU_SEND
        jz      SHORT do_buffer
        cmp     al, PRU_RCVD
        jz      SHORT do_buffer
        cmp     al, PRU_SENDOOB
        jz      SHORT do_buffer
        cmp     al, PRU_RCVOOB
        jnz     SHORT Generic_Plist

do_buffer:        
       	mov	eax, [ecx.io_plist.io_buffer]
	Trace_Out "  Buffer_Ptr = ", No_EOL
	call	Dump_Seg_Off
        movzx   eax, [ecx.io_plist.io_buflen]
        Trace_Out "  Buffer_Len = #AX"
        jmp     SHORT done_this_HCB

Generic_Plist:

	lea	esi, [ecx.io_plist]
        push    ecx
	movzx	ecx, [ecx.io_psize]

	Trace_Out "    Plist (length = #CX): ", No_EOL
	pushad
        jcxz    done_this_HCB_clean_stack

Plist_Dump_Loop:
	cld
	lodsb
	Trace_Out "#AL ", No_EOL
	loopd	Plist_Dump_Loop

done_this_HCB_clean_stack:
	popad
        pop     ecx
done_this_HCB:

	Trace_Out " "


	VMMcall In_Debug_Chr
	jz	SHORT VDNET_DD_Exit

	mov	ecx, [ecx.HCB_Next]
	test	ecx, ecx
	jnz	VDNET_DD_VM_Hook_Loop

VDNET_DD_Next_VM:
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	jne	VDNET_DD_VM_Loop

VDNET_DD_Exit:
	ret

EndProc VDNET_Dump_Debug


;******************************************************************************
;
;   Dump_Seg_Off
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Segment:Offset to print
;
;   EXIT:
;	EAX trashed
;
;   USES:
;
;==============================================================================

BeginProc Dump_Seg_Off

	push	ecx
	mov	ecx, eax
	shr	eax, 16
	Trace_Out "#AX:#CX"
	pop	ecx
	ret

EndProc Dump_Seg_Off


;******************************************************************************
;
;   Print_String
;
;   DESCRIPTION:
;
;   ENTRY:
;	ESI -> String to print
;	EAX = Number of characters to print
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Print_String

	pushad

	mov	ecx, eax
PS_Loop:
	cld
	lodsb
	VMMcall Out_Debug_Chr
	loopd	PS_Loop

	popad

	Trace_Out " "
	ret

EndProc Print_String



VxD_CODE_ENDS

ENDIF

	END

