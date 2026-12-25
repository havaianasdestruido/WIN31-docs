PAGE 58,132
;******************************************************************************
TITLE DOSNET.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990, All rights reserved
;
;   Title:	DOSNET.ASM - DOS NETWORK INT 21 Call manager device
;
;   Version:	2.01
;
;   Date:	09-Jun-1989
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   09-Jun-1989 ARR Move stuff from DOSMGR device
;   29-Nov-1989 ARR Re-do for LANMAN support and global NET USE
;
;==============================================================================

	.386p

;******************************************************************************
;
; THIS SOURCE CODE CONTAINS MICROSOFT CONFIDENTIAL INFORMATION AND MAY NOT
; BE DISTRIBUTED TO PARTIES WHICH HAVE NOT SIGNED A FULL SOURCE CODE
; NON-DISCLOSURE AGREEMENT.
;
; POSESSION OF THIS FILE BY OTHER PARTIES IS A VIOLATION OF THE COPYRIGHT AND
; WILL BE PUNISHED TO THE FULL EXTENT OF THE LAW. THE RIGHTS TO THIS SOURCE
; CODE ARE NON-TRANSFERABLE.
;
;******************************************************************************

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

IFDEF	DBCS
	INCLUDE	dbcs.inc
ENDIF	; DBCS
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE shell.inc
	INCLUDE dnlocal.inc
	INCLUDE finst.inc
	INCLUDE int2fapi.inc

	Create_DOSNET_Service_Table EQU TRUE

	INCLUDE DOSNET.Inc


	include curdir.asm
	include sysvar.asm

;******************************************************************************

Declare_Virtual_Device DOSNET, 1, 0, DOSNET_Sys_Control, DOSNET_Device_ID, \
		       DOSNET_Init_Order

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


;
VxD_CODE_SEG

VxD_CODE_ENDS

VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_DATA_SEG

ALIGN 4

SYS_VM_State_Buf dd	0

DN_CB_Offset	dd	0

CDS_AddrLin	dd	0		    ; Linear address inside DOS of the CDS structs
CDS_Size	dd	(size curdir_list)  ; Size, in bytes, of ONE CDS structure
Num_CDS 	dd	0		    ; Count of CDS structures

FSC_Flag	db	0

VxD_DATA_ENDS


VxD_IDATA_SEG

Extrn	DNINIIgnoreFSC:BYTE

VxD_IDATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   DOSNET_Device_Init
;
;   DESCRIPTION:
;	Now we can simulate interrupts into the system VM. We will set
;	up the GLOBAL uses information and set up the INT 21 hook.
;
;   ENTRY:
;	EBX = SYS_VM_Handle
;
;   EXIT:
;	Carry set if problem
;
;   USES:
;	EAX,ECX,EDX,ESI,EDI,Flags
;
;==============================================================================

BeginProc DOSNET_Device_Init

    ;
    ; Allocate CB area
    ;
	VMMCall _Allocate_Device_CB_Area, <<SIZE DN_Control_Blk_Struc>, 0>

	or	eax, eax
	jz	DDIFatal
	mov	[DN_CB_Offset], eax
    ;
    ; Set FILESYSCHNG flag
    ;
	mov	edi,offset32 DNINIIgnoreFSC
	xor	esi, esi
	xor	eax,eax
	dec	eax				; Default value is TRUE
	VMMCall Get_Profile_Boolean

	mov	[FSC_Flag],al
    ;
    ; Install the DOS system call hook.
    ;
    ; NOTE: We only need to hook the V86 call. This indirectly hooks the
    ;	    Protected Mode call as well because after the API mapping of
    ;	    the INT 21 is performed, the INT 21 is reflected into V86
    ;	    mode which will trip this hook. One might tend to think:
    ;	    "Wouldn't it be more efficient to hook the PM INT 21 as well?"
    ;	    But there are some subtle interactions that would be harder to
    ;	    handle if it was done this way:
    ;
    ;	      The PM hook would get tripped, then the V86 hook would get
    ;		tripped. The V86 hook would have to "interact and exclude"
    ;		with the PM hook to prevent them from interfereing with each
    ;		other (hooking the same call twice, once in PM and once in
    ;		V86).
    ;
	mov	eax, 21h
	mov	esi, offset32 DOSNET_Int_21
	VMMcall Hook_V86_Int_Chain
    ;
    ; Set up the CDS related information data
    ;
	Push_Client_State

	VMMCall Begin_Nest_Exec

	mov	esi,[ebx.CB_Client_Pointer]

	mov	[esi.client_AX],5200h
	mov	eax,21h
	VMMCall Exec_Int		    ; ES:BX = ptr to SysInitVars struc

	movzx	edi,[esi.client_ES]
	shl	edi,4
	movzx	ecx,[esi.client_BX]
	add	edi,ecx
	mov	eax, [edi.SYSI_CDS]	; Seg in high 16, offset in low 16
	movzx	ecx,ax			; Offset in ebx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	mov	[CDS_AddrLin],eax
	movzx	eax, [edi.SYSI_NCDS]
	mov	[Num_CDS],eax
	mov	[esi.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[esi.client_BX],DOSMGR_Device_ID
	mov	[esi.client_CX],DOSMGR_CallOut_GetStructSize
	mov	[esi.client_DX],GetSize_CDS
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	cmp	[esi.client_AX],DMCO_Signature_AX
	jne	short BindCDS
	cmp	[esi.client_DX],DMCO_Signature_DX
	jne	short BindCDS
	movzx	eax,[esi.Client_CX]
	mov	[CDS_Size],eax
	jmp	short GotCDSz

BindCDS:

	VMMCall Get_Machine_Info

	cmp	ah,4
	jb	short GotCDSz
	add	[CDS_Size],7		; CDS 7 bytes bigger on DOS 4
GotCDSz:

	VMMCall End_Nest_Exec

	Pop_Client_State

DDIDone:
	clc
	ret

DDIFatal:
	debug_out "Could not allocate CB space DOSNET_Device_Init"
	VMMcall Fatal_Memory_Error

EndProc DOSNET_Device_Init

VxD_ICODE_ENDS


VxD_CODE_SEG

BeginDoc
;******************************************************************************
;
;   DOSNET_Get_Version
;
;   DESCRIPTION:
;	Return DOSNET device version
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Version, Major in AH, Minor in AL
;	Carry clear
;
;   USES:
;	Flags,EAX
;
;==============================================================================
EndDoc

BeginProc DOSNET_Get_Version, SERVICE

	mov	eax,0300h
	clc
	ret

EndProc DOSNET_Get_Version

BeginDoc
;******************************************************************************
;
;   DOSNET_Do_PSP_Adjust
;
;   DESCRIPTION:
;	This service allows the DOSMGR device to ask whether it should perform
;	adjustments to try and initially give each VM in the system a different
;	starting DOS PSP address. This needs to be done on networks (such as
;	MSNET) that use the PSP address as part of an ID to uniquely identify
;	different processes talking to the SERVER (this effects the behavior
;	of DOS SHARE on the SERVER end). On a network which uses DOS PSP
;	addresses as part of an ID, WIN386 can cause the ID to be non-unique
;	since thare are now multiple VMs which all can have an app in them
;	which has the same PSP address. If the PSP adjust is enabled by this
;	service, the DOSMGR device causes each VM to start at a different
;	paragraph address (VMID is the basis of the adjustment value) and
;	thus have a different PSP address. This has the cost of wasting some
;	memory with the benifit of making the PSP addresses different in all
;	the VMs.
;
;	For a network which does not use DOS PSP addresses for anything, or
;	one which is WIN386 aware and uses the Get VMID INT 2F service of
;	WIN386 to deal with this problem, a return of Carry SET, EAX !=0
;	is appropriate.
;
;	NOTE: That the uniqueness of PSPs is NOT GUARANTEED by this. It will
;	      deal with the case on most configurations, but on some it will
;	      not. The only absolutely correct solution is to make the network
;	      software WIN386 aware and work the VMID into the network ID,
;	      in addition to the PSP address, by using the Get VMID INT 2F
;	      service of WIN386.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry Set
;	    DO NOT do PSP adjustment
;	    EAX == 0 if SYSTEM.INI override of this is allowed
;	    EAX != 0 if SYSTEM.INI override of this is NOT allowed
;	Carry Clear
;	    DO PSP adjustment
;	    EAX == 0 if SYSTEM.INI override of this is allowed
;	    EAX != 0 if SYSTEM.INI override of this is NOT allowed
;
;   NOTE: The behavior of DOSMGR if the DOSNET device is not loaded is a
;	  return of carry SET, EAX = 0.
;
;   USES:
;	Flags,EAX
;
;==============================================================================
EndDoc

BeginProc DOSNET_Do_PSP_Adjust, SERVICE

	xor	eax,eax 	; SYSTEM.INI override allowed (also clears carry)
;;;	   clc			    ; DO PSP adjust
	ret

EndProc DOSNET_Do_PSP_Adjust

BeginDoc
;******************************************************************************
;
;   DOSNET_Send_FILESYSCHANGE
;
;   DESCRIPTION:
;	It is incorrect to send the WM_FILESYSCHANGE message to the Windows
;	shell on drives which Windows knows nothing about. This routine
;	tells the caller whether this is a "local to this VM" drive or
;	not. The WM_FILESYSCHANGE message allows Windows applications
;	to be told when a change is made to the file volume name space so
;	that they can update portions of their display which may be showing
;	that part of the file volume.
;
;	Sending a WM_FILESYSCHANGE on a drive incorrectly can result in
;	all sorts of misbehavior. If the indicated drive letter is invalid
;	in the SYS VM, the Windows app may get an error it is not expecting.
;	If the indicated drive letter actually mapps a different file system
;	volume in the SYS VM, all sorts of other unexpected errors may occur.
;
;   NOTE: This is a DOSNET device service and cannot be implemented directly
;	  in another device. Another device that also wishes to effect the
;	  WM_FILESYSCHANGE behavior must hook this service. Note also that
;	  the DOSNET device does not install if there is no REDIR, so a device
;	  which wants to hook this service must ship with a modified DOSNET
;	  device which ALWAYS loads (real mode init code removed).
;
;   ENTRY:
;	EAX (AL) = Drive number (0 = A)
;	EBX is VM Handle of VM involved
;
;   EXIT:
;	Carry Set
;	    WM_FILESYSCHANGE should NOT be sent on this drive
;	Carry Clear
;	    WM_FILESYSCHANGE SHOULD be sent on this drive
;
;   USES:
;	FLAGS
;
;==============================================================================
EndDoc

BeginProc DOSNET_Send_FILESYSCHANGE, SERVICE

    ;
    ; ALWAYS RETURNS CARRY CLEAR SINCE ALL NET DRIVES ARE GLOBAL (SHARED)
    ;
	clc
DNSFSCDone:
	ret

EndProc DOSNET_Send_FILESYSCHANGE


;******************************************************************************
;
;   DOSNET_Sys_Control
;
;   DESCRIPTION:
;	Dispatch routine for the sys control calls
;
;   ENTRY:
;	Call specific
;
;   EXIT:
;	Call specific
;
;   USES:
;	Call specific
;
;==============================================================================

Begin_Control_Dispatch DOSNET_Sys

	Control_Dispatch Device_Init,	    DOSNET_Device_Init
	Control_Dispatch Sys_VM_Terminate,  DOSNET_SYS_VM_Terminate
	Control_Dispatch System_Exit,	    DOSNET_System_Exit

End_Control_Dispatch DOSNET_Sys


;******************************************************************************
;
;   DOSNET_System_Exit
;
;   DESCRIPTION:
;	The instance data snapshot is now restored. Reset the CDS state
;	to what it was in the SYS VM before we exited
;
;   ENTRY:
;
;
;   EXIT:
;	Carry clear
;
;   USES:
;	FLAGS,EAX,EDX
;
;==============================================================================

BeginProc DOSNET_System_Exit

	mov	eax,[Num_CDS]
	mul	[CDS_Size]
	mov	ecx,eax
	mov	esi,[SYS_VM_State_Buf]
	or	esi,esi
	jz	short DSEDone
	mov	edi,[CDS_AddrLin]
	cld
	rep	movsb
DSEDone:
	clc
	ret

EndProc DOSNET_System_Exit

;******************************************************************************
;
;   DOSNET_SYS_VM_Terminate
;
;   DESCRIPTION:
;	Save the current CDS state of the SYS VM
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	FLAGS,EAX,EDX
;
;==============================================================================

BeginProc DOSNET_SYS_VM_Terminate

	mov	eax,[Num_CDS]
	mul	[CDS_Size]
	mov	esi,eax

	VMMCall _HeapAllocate,<eax,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short DSVMTD10
	debug_out "Could not allocate SYS VM state save buffer DOSNET_SYS_VM_Terminate"
DSVMTD10:
ENDIF
	jz	short DSVMTDone
	mov	[SYS_VM_State_Buf],eax
	mov	edi,eax
	mov	ecx,esi
	mov	esi,[CDS_AddrLin]
	cld
	rep	movsb
    ;
    ; NOTE: In THEORY we should actually check the DN_CB_RefDataList array here
    ;	    for any outstanding CDS updates on the SYS VM. There SHOULD NEVER
    ;	    be any though because the SYS VM cannot be suspended. So let's
    ;	    not waste the space to put all of that code in here.
    ;
DSVMTDone:
	clc
	ret

EndProc DOSNET_SYS_VM_Terminate


;******************************************************************************
;
;   DOSNET_Int_21
;
;   DESCRIPTION:
;	This procedure handles the processing of NET USE and NET USE /d
;
;   ENTRY:
;	EBX = VM Handle making INT 21h call
;
;   EXIT:
;	None
;
;   USES:
;	All but segs, EBP
;
;==============================================================================

BeginProc DOSNET_Int_21, High_Freq

	cmp	[ebp.Client_AH],5Fh	; NET USE call?
	jne	DN_I21_Reflect		; No, ignore
	mov	al,[ebp.Client_AL]
	cmp	al,47h			; Possible LANMAN API?
	jae	NetChkLANMAN
DN_I21_NETUSE:
	cmp	[ebp.Client_AL],04h	; Cancel Redirection?
	je	NetUseBreak		; Yes
	cmp	[ebp.Client_AL],03h	; Make Redirection?
	jne	DN_I21_Reflect		; No, ignore
NetUseMake:
	cmp	[ebp.Client_BL],84h	; Screwed up IBM form of File
	je	short YesItsMake	;   device make? Yes...
	cmp	[ebp.Client_BL],04h	; File device make?
	jne	DN_I21_Reflect		; No, ignore
YesItsMake:
	movzx	esi,[ebp.Client_DS]	; Get pointer to drive
	shl	esi,4
	movzx	eax,[ebp.Client_SI]
	add	esi,eax
	movzx	edi,[ebp.Client_ES]	; Get pointer to Net name
	shl	edi,4
	movzx	eax,[ebp.Client_DI]
	add	edi,eax
ConvertMake:
	add	esi,[ebx.CB_High_Linear]
	add	edi,[ebx.CB_High_Linear]
	cmp	byte ptr [esi],0	; UNC use?
	je	DN_I21_Reflect		; Yes, Ignore UNC
IFDEF	DBCS
	mov	al,[esi]
	JmpNotDbc	NotDbc0
	jmp	DN_I21_Reflect
NotDbc0:
ENDIF	; DBCS
	cmp	word ptr [esi+1],":"	; Valid Drive use?
	jne	DN_I21_Reflect		; No, Ignore random drivel
	movzx	eax,byte ptr [esi]	; Get drive letter
	or	al,20h			; Make lower case
	sub	al,'a'			; Convert to number
	jc	DN_I21_Reflect		; Ignore, invalid drive
	cmp	al,26
	jae	DN_I21_Reflect		; Ignore, invalid drive
	push	eax			; Save drive #
	mov	ecx,1			; Need ONE CDS
	call	DOSNET_AllocInfoStruc	; Allocate DN_I21_TailStruc for call
	pop	eax			; drive #
IFDEF DEBUG
	jnc	short NUD10
	debug_out "DOSNET_AllocInfoStruc failed on 5F03h call, can't track drive #AL"
NUD10:
ENDIF
	jc	DN_I21_Reflect
	mov	[edx.NDrive],eax
	mov	[edx.Net_FSC.VMDA_FSC_Func],VMDA_FSC_NETCONNECT
	mov	ah,':'
	add	al,'A'
	mov	word ptr [edx.Net_FSC.VMDA_FSC_Buffer],ax
	mov	esi,edi
	lea	edi,[edx.Net_FSC.VMDA_FSC_Buffer+2]
	cld
	mov	ecx,MAXFSCINFOSIZE-2
	cld
cpLp:
	lodsb
	stosb
	or	al,al
	jz	short CPDN
	loop	cpLp
	mov	byte ptr [edi-1],0
CPDN:
	mov	[edx.RETFlag],0 	; NET USE make type
	jmp	DEBFAR DN_I21_SetCB

NetUseBreak:
	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	eax,[ebp.Client_SI]
	add	esi,eax
ConvertBreak:
	add	esi,[ebx.CB_High_Linear]
	cmp	word ptr [esi],"//"	; UNC?
	je	DEBFAR DN_I21_Reflect	; Yes, Ignore UNC
	cmp	word ptr [esi],"\\"	; UNC?
	je	short DN_I21_Reflect	; Yes, Ignore UNC
	cmp	word ptr [esi],"\/"	; UNC?
	je	short DN_I21_Reflect	; Yes, Ignore UNC
	cmp	word ptr [esi],"/\"     ; UNC?
	je	short DN_I21_Reflect	; Yes, Ignore UNC
	cmp	word ptr [esi+1],":"	; Drive type?
	jne	short DN_I21_Reflect	; No, Ignore char dev type
	movzx	eax,byte ptr [esi]	; Get drive letter
	or	al,20h			; To lower case
	sub	al,'a'			; To number
	jc	short DN_I21_Reflect	; Ignore, invalid drive
	cmp	al,26
	jae	short DN_I21_Reflect	; Ignore, invalid drive
	push	eax			; Save drive
	mov	ecx,1			; Need ONE CDS
	call	DOSNET_AllocInfoStruc	; Allocate DN_I21_TailStruc for call
	pop	eax
IFDEF DEBUG
	jnc	short NUD20
	debug_out "DOSNET_AllocInfoStruc failed on 5F04h call, can't track drive #AL"
NUD20:
ENDIF
	jc	short DN_I21_Reflect
	mov	[edx.NDrive],eax
	mov	[edx.Net_FSC.VMDA_FSC_Func],VMDA_FSC_NETDISCONNECT
	mov	ah,':'
	add	al,'A'
	mov	dword ptr [edx.Net_FSC.VMDA_FSC_Buffer],eax
	mov	[edx.RETFlag],1 	; Net Unuse type
;
; Set the call back to catch when the INT 21H is complete
;
DN_I21_SetCB:
	mov	eax,20000		; 20 second time out
	mov	esi,offset32 DN_I21_CallBack

	VMMCall Call_When_VM_Returns

DN_I21_Reflect:
	stc
	ret

NetChkLANMAN:
	je	DEBFAR LANMANAdd	; Add is 47
	cmp	al,48h			; Delete?
	je	LANMANDel		; Yes
	cmp	al,55h			; Delete All
	jne	short DN_I21_Reflect	; No, ignore
LANMANDelAll:
	mov	ecx,[Num_CDS]		; Need full set of CDSs
	call	DOSNET_AllocInfoStruc	; Allocate DN_I21_TailStruc for call
IFDEF DEBUG
	jnc	short NUD30
	debug_out "DOSNET_AllocInfoStruc failed on 5F55h call, can't track drives"
NUD30:
ENDIF
	jc	short DN_I21_Reflect
	mov	[edx.NDrive],0FFFFFFFFh ; Special break ALL
	mov	[edx.RETFlag],1 	; Net Unuse type
	mov	[edx.nDrives],0
    ;
    ; Build the Bit field of CDSs to update
    ;
	mov	ecx,[Num_CDS]
	mov	esi,[CDS_AddrLin]
	add	esi,[ebx.CB_High_Linear]
	xor	eax,eax
BildBitLp:
	test	[esi.curdir_flags],curdir_isnet
	jz	short NotNetDrv
	bts	[edx.nDrives],eax
NotNetDrv:
	inc	eax
	add	esi,[CDS_Size]
	loop	BildBitLp
	jmp	DN_I21_SetCB

LANMANAdd:
	movzx	esi,[ebp.Client_ES]
	shl	esi,4
	movzx	eax,[ebp.Client_DI]
	add	esi,eax
	mov	edi,[esi.ui1_remote]
	mov	eax,edi
	movzx	eax,ax
	shr	edi,16
	shl	edi,4
	add	edi,eax 		; Pointer to net name
	lea	esi,[esi.ui1_local]	; Pointer to DRIVE
	jmp	ConvertMake

LANMANDel:
	movzx	esi,[ebp.Client_ES]
	shl	esi,4
	movzx	eax,[ebp.Client_DI]
	add	esi,eax
	jmp	ConvertBreak

EndProc DOSNET_Int_21

;**
;
; DOSNET_AllocInfoStruc - Allocate DN_I21_TailStruc
;
; ENTRY:
;	ECX = Count of CDSs to alloc into CDS_Buffer
;
; EXIT:
;	Carry Set
;	    Failed
;	Carry Clear
;	    EDX -> DN_I21_TailStruc
;
; USES:
;	EAX,ECX,EDX,FLAGS
;
BeginProc DOSNET_AllocInfoStruc

	push	ecx

	VMMCall _HeapAllocate,<<(SIZE DN_I21_TailStruc)>,HeapZeroInit>

	pop	ecx
	or	eax,eax
IFDEF DEBUG
	jnz	short DN_I21D30
	trace_out "HeapAllocate of TailStruc Failed DOSNET_Int_21"
DN_I21D30:
ENDIF
	stc
	jz	short DN_AIFDone
	mov	edx,eax
	jecxz	DN_AIFDoneOK
	push	edx
	mov	eax,ecx
	mul	[CDS_Size]

	VMMCall _HeapAllocate,<eax,0>

	pop	edx
	or	eax,eax
IFDEF DEBUG
	jnz	short DN_I21D40
	trace_out "HeapAllocate of CDS buffer Failed DOSNET_Int_21"
DN_I21D40:
ENDIF
	jz	short DN_AIFErrFree
	mov	[edx.CDS_Buffer],eax
DN_AIFDoneOK:
	clc
DN_AIFDone:
	ret

DN_AIFErrFree:

	VMMCall _HeapFree,<edx,0>

	stc
	jmp	short DN_AIFDone

EndProc DOSNET_AllocInfoStruc


;**
;
; DN_I21_CallBack - Perform back end processing of INT 21 call
;
; ENTRY:
;	EBX = VM Handle
;	EDX -> DN_I21_TailStruc for call
;
; EXIT:
;	None
;
; USES:
;	EAX,ECX,EDX,FLAGS
;
BeginProc DN_I21_CallBack

IFDEF DEBUG
	jnc	short DN_I21D10
	trace_out "Int 21 timed out DN_I21_CallBack"
DN_I21D10:
ENDIF
	jc	DN_I21_CallBackFree
	test	[ebp.Client_EFLAGS], CF_Mask	; Call worked?
	jnz	DN_I21_CallBackFree		; No, done
	mov	eax,[edx.NDrive]
	inc	eax				; Special Unuse ALL?
	jz	CopyAll 			; Yes
	dec	eax
	cmp	eax,[Num_CDS]
IFDEF DEBUG
	jb	short CBD10
	debug_out "Success drive letter > Lastdrive??? DN_I21_CallBack"
CBD10:
ENDIF
	jae	DN_I21_CallBackFree
	mov	eax,ebx
    ;
    ; Do a quick out for single VM case
    ;
	VMMcall Get_Next_VM_Handle

	push	eax
	cmp	ebx,eax
	je	DN_I21_CallBackSendFSC
    ;
    ; Copy the new CDS into the buffer
    ;
	push	edx
	mov	esi,[eax.CB_High_Linear]
	mov	eax,[edx.NDrive]
	mul	[CDS_Size]
	add	eax,[CDS_AddrLin]
	add	esi,eax
	pop	edx
	mov	edi,[edx.CDS_Buffer]
IFDEF DEBUG
	or	edi,edi
	jnz	short DND10
	debug_out "CDS_Buffer not set 1 DN_I21_CallBack"
DND10:
ENDIF
	mov	ecx,[CDS_Size]
	cld
	rep	movsb
    ;
    ; Update the CDS in all the other VMs
    ;
DN_I21_CDSLoop:
	test	[ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	DEBFAR DN_I21_CDSSkip
	test	[ebx.CB_VM_Status],VMStat_Suspended
	jnz	DN_I21_CDSSchedEvnt
	mov	edi,[DN_CB_Offset]
	add	edi,ebx
	mov	ecx,[edx.NDrive]
	xor	esi,esi
	xchg	esi,[edi.DN_CB_RefDataList][ecx*4]
	or	esi,esi
	jz	short NoOutStandUpd
	cmp	[esi.RefDataCnt],0
IFDEF DEBUG
	jne	short DND20
	debug_out "Update ref count error 1 DOSNET"
DND20:
ENDIF
	je	short FreeUpd1
	dec	[esi.RefDataCnt]
	jnz	short NoOutStandUpd
FreeUpd1:
	push	eax
	push	edx
	xor	eax,eax
	xchg	eax,[esi.CDS_Buffer]
	or	eax,eax
	jz	short NoCDSBuf

	VMMCall _HeapFree,<eax,0>

NoCDSBuf:

	VMMCall _HeapFree,<esi,0>

	pop	edx
	pop	eax
NoOutStandUpd:
	mov	edi,[ebx.CB_High_Linear]
	add	edi,eax
	mov	esi,[edx.CDS_Buffer]
	mov	ecx,[CDS_Size]
	cld
	rep	movsb

DN_I21_CDSSkip:

	VMMcall Get_Next_VM_Handle

	cmp	ebx,dword ptr [esp]
	jne	DN_I21_CDSLoop

DN_I21_CallBackSendFSC:
	pop	ebx
	cmp	[FSC_Flag],0			; FSC enabled?
	je	short DN_I21_CallBackFree	; No

	VMMCall Test_SYS_VM_Handle

	je	short DN_I21_CallBackFree

%out NO FILESYSCHANGE on DELETE ALL LANMAN API
	cmp	[edx.NDrive],0FFFFFFFFH
	je	short DN_I21_CallBackFree
    ;
    ; We need TWO INCs here to prevent a RACE between the code at
    ;	DN_I21_CallBackFree and DN_I21_FSC_Complete
    ;
    ;	ONE inc is for the DN_I21_FSC_Complete DEC
    ;	the other is for DN_I21_CallBackFree
    ;
	inc	[edx.RefDataCnt]
	inc	[edx.RefDataCnt]
	mov	esi,offset32 DN_I21_FSC_Complete
	xor	eax,eax
	mov	ecx,VDA_FileSysChange

	VxdCall SHELL_Event

	jnc	short DN_I21_CallBackFreeDec
	debug_out "Could not send FSC, SHELL_Event failed DOSNET"
	dec	[edx.RefDataCnt]
DN_I21_CallBackFreeDec:
	dec	[edx.RefDataCnt]
DN_I21_CallBackFree:
	cmp	[edx.RefDataCnt],0
	jne	short NoCbFree
	mov	eax,[edx.CDS_Buffer]
	or	eax,eax
	jz	short NoCDSBuf1
	push	edx

	VMMCall _HeapFree,<eax,0>

	pop	edx
NoCDSBuf1:

	VMMCall _HeapFree,<edx,0>

NoCbFree:
	ret

DN_I21_CDSSchedEvnt:
	mov	edi,[DN_CB_Offset]
	add	edi,ebx
	mov	ecx,[edx.NDrive]
	mov	esi,edx
	xchg	esi,[edi.DN_CB_RefDataList][ecx*4]
	inc	[edx.RefDataCnt]
	or	esi,esi
	jz	short NoOutStandUpd2
	cmp	[esi.RefDataCnt],0
IFDEF DEBUG
	jne	short DND30
	debug_out "Update ref count error 2 DOSNET"
DND30:
ENDIF
	je	short FreeUpd2
	dec	[esi.RefDataCnt]
	jnz	short NoOutStandUpd2
FreeUpd2:
	push	eax
	push	edx
	xor	eax,eax
	xchg	eax,[esi.CDS_Buffer]
	or	eax,eax
	jz	short NoCDSBuf2

	VMMCall _HeapFree,<eax,0>

NoCDSBuf2:

	VMMCall _HeapFree,<esi,0>

	pop	edx
	pop	eax
NoOutStandUpd2:
	cmp	[edi.DN_CB_EventHandle],0
	jne	DN_I21_CDSSkip
	mov	esi,offset32 DN_I21_VM_Update_CDS

	VMMCall Schedule_VM_Event

	mov	[edi.DN_CB_EventHandle],esi
	jmp	DN_I21_CDSSkip

CopyAll:
	mov	ecx,ebx
    ;
    ; Do a quick out for single VM case
    ;
	VMMcall Get_Next_VM_Handle

	cmp	ebx,ecx
	push	ecx
	je	DN_I21_CallBackSendFSC
	pop	ecx
    ;
    ; Do a quick out for no net drives
    ;
	cmp	[edx.nDrives],0
	je	DN_I21_CallBackFree
    ;
    ; Copy the new CDS into the buffer
    ;
	mov	esi,[ecx.CB_High_Linear]
	add	esi,[CDS_AddrLin]
	mov	edi,[edx.CDS_Buffer]
IFDEF DEBUG
	or	edi,edi
	jnz	short DND60
	debug_out "CDS_Buffer not set 2 DN_I21_CallBack"
DND60:
ENDIF
	mov	eax,[Num_CDS]
	push	edx		; Save structure pointer
	mul	[CDS_Size]
	pop	edx
	push	ecx
	mov	ecx,eax
	cld
	rep	movsb
    ;
    ; Update all of the other VMs
    ;
DN_I21_CDSLoop2:
	mov	edi,[DN_CB_Offset]
	add	edi,ebx
	test	[ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	DN_I21_CDSSkip2
	test	[ebx.CB_VM_Status],VMStat_Suspended
	jnz	DN_I21_CDSSchedMultiEvnt
	xor	eax,eax
	mov	ecx,[Num_CDS]
ClrUpdLp:
	bt	[edx.nDrives],eax
	jnc	short NoOutStandUpdAll
	xor	esi,esi
	xchg	esi,[edi.DN_CB_RefDataList][eax*4]
	or	esi,esi
	jz	short NoOutStandUpdAll
	cmp	[esi.RefDataCnt],0
IFDEF DEBUG
	jne	short DND90
	debug_out "Update ref count error 3 DOSNET"
DND90:
ENDIF
	je	short FreeUpdAll
	dec	[esi.RefDataCnt]
	jnz	short NoOutStandUpdAll
FreeUpdAll:
	push	eax
	push	edx
	push	ecx
	xor	eax,eax
	xchg	eax,[esi.CDS_Buffer]
	or	eax,eax
	jz	short NoCDSBufAll

	VMMCall _HeapFree,<eax,0>

NoCDSBufAll:

	VMMCall _HeapFree,<esi,0>

	pop	ecx
	pop	edx
	pop	eax
NoOutStandUpdAll:
	inc	eax
	loop	ClrUpdLp
	mov	edi,[ebx.CB_High_Linear]
	add	edi,[CDS_AddrLin]
	mov	esi,[edx.CDS_Buffer]
	xor	eax,eax
	mov	ecx,[Num_CDS]
DN_I21_CDSCpLoop:
	bt	[edx.nDrives],eax
	jnc	short SkipCDS
	push	ecx
	push	esi
	push	edi
	mov	ecx,[CDS_Size]
	cld
	rep	movsb
	pop	edi
	pop	esi
	pop	ecx
SkipCDS:
	inc	eax
	add	esi,[CDS_Size]
	add	edi,[CDS_Size]
	loop	DN_I21_CDSCpLoop

DN_I21_CDSSkip2:

	VMMcall Get_Next_VM_Handle

	cmp	ebx,dword ptr [esp]
	jne	DN_I21_CDSLoop2
	jmp	DN_I21_CallBackSendFSC

DN_I21_CDSSchedMultiEvnt:
	mov	ecx,[Num_CDS]
	xor	eax,eax
SchedMultLp:
	bt	[edx.nDrives],eax
	jnc	short NoOutStandUpd4
	mov	esi,edx
	xchg	esi,[edi.DN_CB_RefDataList][eax*4]
	inc	[edx.RefDataCnt]
	or	esi,esi
	jz	short NoOutStandUpd4
	cmp	[esi.RefDataCnt],0
IFDEF DEBUG
	jne	short DND95
	debug_out "Update ref count error 4 DOSNET"
DND95:
ENDIF
	je	short FreeUpd4
	dec	[esi.RefDataCnt]
	jnz	short NoOutStandUpd4
FreeUpd4:
	push	eax
	push	ecx
	push	edx
	xor	eax,eax
	xchg	eax,[esi.CDS_Buffer]
	or	eax,eax
	jz	short NoCDSBuf4

	VMMCall _HeapFree,<eax,0>

NoCDSBuf4:

	VMMCall _HeapFree,<esi,0>

	pop	edx
	pop	ecx
	pop	eax
NoOutStandUpd4:
	inc	eax
	loop	SchedMultLp
	cmp	[edi.DN_CB_EventHandle],0
	jne	DN_I21_CDSSkip2
	mov	esi,offset32 DN_I21_VM_Update_CDS

	VMMCall Schedule_VM_Event

	mov	[edi.DN_CB_EventHandle],esi
	jmp	DN_I21_CDSSkip2

EndProc DN_I21_CallBack

BeginProc DN_I21_VM_Update_CDS

	mov	edi,[DN_CB_Offset]
	add	edi,ebx
	lea	esi,[edi.DN_CB_RefDataList]
	mov	ecx,26
	xor	eax,eax
CDSUpd:
	xor	edx,edx
	xchg	edx,dword ptr [esi]
	or	edx,edx
	jz	DEBFAR SkipCDSUpd
IFDEF DEBUG
	cmp	[edx.NDrive],0FFFFFFFFh
	je	short DND44
	cmp	eax,[edx.NDrive]
	je	short DND45
	debug_out "Drive number error 1 DOSNET"
	jmp	short DND45

DND44:
	bt	[edx.nDrives],eax
	jc	short DND45
	debug_out "Drive number error 2 DOSNET"
DND45:
	cmp	eax,[Num_CDS]
	jb	short DND47
	debug_out "Drive number error 3 DOSNET"
DND47:
ENDIF
	push	esi
	push	edi
	push	ecx
	push	eax
	push	edx
	mul	[CDS_Size]
	mov	edi,[ebx.CB_High_Linear]
	add	edi,[CDS_AddrLin]
	add	edi,eax
	pop	edx
	mov	esi,[edx.CDS_Buffer]
	cmp	[edx.NDrive],0FFFFFFFFh
	jne	short NotMultiDrvUpd
	add	esi,eax
NotMultiDrvUpd:
	mov	ecx,[CDS_Size]
	cld
	rep	movsb
	pop	eax
	pop	ecx
	pop	edi
	pop	esi
	cmp	[edx.RefDataCnt],0
IFDEF DEBUG
	jne	short DND50
	debug_out "Update ref count error 5 DOSNET"
DND50:
ENDIF
	je	short FreeUpd3
	dec	[edx.RefDataCnt]
	jnz	short SkipCDSUpd
FreeUpd3:
	push	eax
	push	ecx
	push	edx
	xor	eax,eax
	xchg	eax,[edx.CDS_Buffer]
	or	eax,eax
	jz	short NoCDSBuf3

	VMMCall _HeapFree,<eax,0>

NoCDSBuf3:
	pop	edx

	VMMCall _HeapFree,<edx,0>

	pop	ecx
	pop	eax
SkipCDSUpd:
	inc	eax
	add	esi,4
	dec	ecx
	jnz	CDSUpd
	mov	[edi.DN_CB_EventHandle],0
	ret

EndProc DN_I21_VM_Update_CDS


BeginProc DN_I21_FSC_Complete
IFDEF DEBUG
	jnc	short DNI2D10
	debug_out "PostMessage Failed DN_I21_FSC_Complete"
DNI2D10:
ENDIF
	cmp	[edx.RefDataCnt],0
IFDEF DEBUG
	jne	short DNI2D20
	debug_out "Update ref count error 6 DOSNET"
DNI2D20:
ENDIF
	je	short FreeUpd6
	dec	[edx.RefDataCnt]
	jnz	short SkipCDSUpd6
FreeUpd6:
	push	edx
	xor	eax,eax
	xchg	eax,[edx.CDS_Buffer]
	or	eax,eax
	jz	short NoCDSBuf6

	VMMCall _HeapFree,<eax,0>

NoCDSBuf6:
	pop	edx

	VMMCall _HeapFree,<edx,0>

SkipCDSUpd6:
	ret

EndProc DN_I21_FSC_Complete

VxD_CODE_ENDS

;******************************************************************************
;******************************************************************************
;
; Real mode initialization code
;
; DOSNET does not install if not in REDIR configuration.
;
;******************************************************************************

VxD_REAL_INIT_SEG

;
; Don't load if DOS is not in the REDIRector configuration
;
BeginProc DOSNET_init

	mov	ax,3000h		; Get version
	int	21h
	xchg	ah,al
	cmp	ax,030Ah		; At least 3.10?
	jb	short DOSNET_DontLoad	; No, no network stuff
    ;
    ; If the Get Redirection list entry DOS call returns an invalid
    ;	function error, the DOS REDIR is not loaded.
    ;
	mov	ax,5F02H		; Get Redirection list entry
	xor	bx,bx			; Index 0, Also Clears carry
	push	cs
	pop	ds
	push	cs
	pop	es
	mov	si,offset RMbuffer	; Point at a buffer (don't really care
	mov	di,offset RMbuffer	;   about its contents)
	int	21h
	jnc	short DOSNET_Load	; Call worked, REDIR is loaded
    ;
    ; We got an error. Invalid function is the interesting one. Any other error
    ;	(probably "no more files" (no redirections)) indicates the REDIR is
    ;	around.
    ;
	cmp	ax,1			; Invalid function?
	je	short DOSNET_DontLoad	; Yes, network not started
DOSNET_Load:
	mov	ax, Device_Load_Ok
DOSNET_LdDone:
	xor	bx, bx
	xor	edx, edx
	xor	si, si
	ret

DOSNET_DontLoad:
	mov	ax, Abort_Device_Load + No_Fail_Message
	jmp	short DOSNET_LdDone

RMbuffer db	128 dup (0)

EndProc DOSNET_init

VxD_REAL_INIT_ENDS

	END	DOSNET_Init
