PAGE 58,132
;******************************************************************************
TITLE ebios.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	ebios.asm -
;
;   Version:	1.00
;
;   Date:	21-Dec-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   21-Dec-1988 RAP
;
;==============================================================================
	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

.XLIST
	INCLUDE VMM.INC
	INCLUDE Debug.INC

	Create_EBIOS_Service_Table EQU 1    ; EBIOS service table created
	INCLUDE EBIOS.INC
	INCLUDE SYSINFO.INC
.LIST

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device EBIOS, 1, 0, EBIOS_Control, EBIOS_Device_ID, EBIOS_Init_Order

EBIOS_page equ EBIOS_DDB.DDB_Reference_Data


EBIOS_CB_DATA	STRUC
EBIOS_PG_Handle dd  ?
EBIOS_CB_DATA	ENDS


VxD_DATA_SEG

EBIOS_CB_Offset dd  ?
EBIOS_Init_Copy dd  ?

I6F_Chain_Off	dd  ?
I6F_Chain_Seg	dw  ?


VxD_DATA_ENDS


VxD_ICODE_SEG




;******************************************************************************
;
;   EBIOS_Device_Init
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = SYS VM's handle
;
;   EXIT:	    Carry clear if no error
;
;   USES:	    Nothing
;
;   ASSUMES:
;
;==============================================================================

BeginProc EBIOS_Device_Init

	push	ebp
	mov	ebp, esp
	sub	esp, 9*4		    ; reverve 9 dwords for array
	mov	edi, esp
	VMMCall _Get_Device_V86_Pages_Array <ebx, edi, 0>

	mov	edx, [EBIOS_page]
	mov	ecx, 1

	VMMCall _GetFirstV86Page
	xchg	edx, eax
	cmp	eax, edx		    ;Q: below first V86 page?
	ja	short chk_page_assignment   ;	N:
	add	eax, ecx
	dec	eax
	cmp	eax, edx		    ;Q: all pages?
	jbe	short init_done 	    ;	Y: don't need to assign them!
	sub	eax, edx		    ;	N: eax = # of pages above
	mov	ecx, eax		    ;	   ecx = # of pages to assign
	mov	eax, edx
	inc	eax			    ;	   eax = first page to assign

chk_page_assignment:
	mov	esi, eax
	shr	esi, 5			    ; dword index into array
chk_pages:
	and	eax, 31 		    ; bit index into array word
	bt	[esi+edi], eax		    ; test page assigned
	jc	page_assigned		    ; jump if assigned, error!
	inc	eax
	mov	edx, eax
	shr	edx, 5
	add	esi, edx
	loop	chk_pages
					    ; all pages are free, so assign them

	VMMCall _Assign_Device_V86_Pages <[EBIOS_page], 1, 0, 0>   ;global

init_done:

; make copy of initial EBIOS page for local copies
;
	VMMCall _PageAllocate <1, PG_SYS, 0, 0, 0, 0, 0, 0>
	mov	[EBIOS_Init_Copy], edx

	mov	edi, edx
	mov	eax, [EBIOS_page]
	shl	eax, 12
	VMMCall _MapPhysToLinear <eax, 4096, 0>
	mov	esi, eax
	mov	ecx, 1024
	cld
	rep movsd

;
; allocate EBIOS CB data
;
	VMMCall _Allocate_Device_CB_Area, <<SIZE EBIOS_CB_DATA>, 0>
	mov	[EBIOS_CB_Offset], eax

	mov	esp, ebp
	pop	ebp

;
;   Hook the protected mode Int 6Fh vector
;
	mov	eax, 6Fh
	VMMcall Get_PM_Int_Vector
	mov	[I6F_Chain_Seg], cx
	mov	[I6F_Chain_Off], edx

	mov	esi, OFFSET32 EBIOS_Int_6Fh
	VMMcall Allocate_PM_Call_Back

	movzx	edx, ax
	mov	ecx, eax
	shr	ecx, 16
	mov	eax, 6Fh
	VMMcall Set_PM_Int_Vector

	clc
	ret

page_assigned:
IFDEF DEBUG
	shl	esi, 5
	add	eax, esi
	Debug_Out 'EBIOS: page already assigned (#eax)'
ENDIF
	Fatal_Error

EndProc EBIOS_Device_Init

VxD_ICODE_ENDS


VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   EBIOS_Control
;
;   DESCRIPTION:    dispatch control messages to the correct handlers
;
;   ENTRY:
;
;   EXIT:	    Carry clear if no error
;
;   USES:
;
;==============================================================================

BeginProc EBIOS_Control

	Control_Dispatch Device_Init, EBIOS_Device_Init
	Control_Dispatch Create_VM, <SHORT EBIOS_Create_VM>
	Control_Dispatch VM_Not_Executeable, <DEBFAR EBIOS_VM_Not_Exec>
	clc
	ret

EndProc EBIOS_Control

BeginDoc
;******************************************************************************
;
;   EBIOS_Get_Unused_Mem  **<EBIOS  VERSION must be >= 2.00>**
;
;   DESCRIPTION:    Get information about part of the EBIOS region which
;		    is not used by EBIOS.
;
;		    On some machines the EBIOS region is not a multiple
;		    of pages in size on a page boundary. Because of the
;		    requirement for the EBIOS region to be rounded to page
;		    boundaries (system performance related issue), part of
;		    the EBIOS region may be unused. This service IDs this
;		    region.
;
;		    NOTE: That in cases where the EBIOS region is below
;			  FirstV86Page this service must return with
;			  carry set.
;
;		    The use of this service is intended for the DOSMGR
;		    device so that the unused portion of the EBIOS region
;		    can be assigned to one of the VMs (typically the SYS VM)
;		    and get used for something. This only occurs if the region
;		    is contiguous with the main V86 memory (start of unused
;		    region is (LastV86Page + 1) SHL 12). NOTE HOWEVER that
;		    it is UP TO THE CALLER to evaluate this. This service
;		    must not fail to ID the unused EBIOS region just because
;		    LastV86Page + 1 doesn't butt up against the unused EBIOS
;		    region.
;
;   ENTRY:	    None
;
;   EXIT:	    Carry Clear
;			EAX = SEGMENT address of start of unused EBIOS region
;			ECX = size of region in PARAGRAPHS (may be 0 indicating
;			      that there is no unused EBIOS region).
;			Zero Flag Set
;			    Unused EBIOS region is GLOBAL. The region is in
;				the SAME physical page in ALL VMs.
;			Zero Flag Clear
;			    Unused EBIOS region is LOCAL. The region is in
;				a different physical page in each VM.
;		    Carry Set
;			EBIOS device not installed, OR All EBIOS memory
;			is used by EBIOS (no unused EBIOS memory).
;
;   USES:
;	EAX,ECX,FLAGS
;
;==============================================================================
EndDoc

BeginProc EBIOS_Get_Unused_Mem, SERVICE

	%out What is correct here? EBIOS_Get_Unused_Mem

	stc
	ret

EndProc EBIOS_Get_Unused_Mem

BeginDoc
;******************************************************************************
;
;   EBIOS_Get_Version
;
;   DESCRIPTION:    Get EBIOS device version and location/size of EBIOS pages
;
;   ENTRY:
;
;   EXIT:	    IF Carry clear
;			EAX is version
;			EDX is page #
;			ECX is # of pages
;		    ELSE EBIOS device not installed, and EBIOS pages are
;			not allocated
;
;   USES:
;
;==============================================================================
EndDoc

BeginProc EBIOS_Get_Version, SERVICE

	mov	eax, 200h
	mov	edx, [EBIOS_page]
	mov	ecx, 1
	clc
	ret

EndProc EBIOS_Get_Version


;******************************************************************************
;
;   EBIOS_Create_VM
;
;   DESCRIPTION:    Map local EBIOS page into the VM
;
;   ENTRY:	    EBX = Handle of VM being initialized
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc EBIOS_Create_VM

	VMMCall _PageAllocate <1, PG_VM, EBX, 0, 0, 0, 0, 0>
	or	eax, eax
	jz	short alloc_failed
	mov	esi, [EBIOS_CB_Offset]
	mov	[esi+ebx.EBIOS_PG_Handle], eax
	mov	edi, edx

	VMMCall _MapIntoV86 <eax, ebx, [EBIOS_page], 1, 0, 0>
;
; copy initial EBIOS page contents into VM's local EBIOS page
;
	mov	esi, [EBIOS_Init_Copy]
	mov	ecx, 1024
	cld
	rep movsd

	clc
	ret

alloc_failed:
	stc
	ret

EndProc EBIOS_Create_VM


;******************************************************************************
;
;   EBIOS_VM_Not_Exec
;
;   DESCRIPTION:    Deallocate the VM's local EBIOS page
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc EBIOS_VM_Not_Exec

	VMMCall Test_Sys_VM_Handle
	jz	short skip_free
	mov	esi, [EBIOS_CB_Offset]
	VMMCall _PageFree <[esi+ebx.EBIOS_PG_Handle], 0>
skip_free:
	clc
	ret

EndProc EBIOS_VM_Not_Exec


;******************************************************************************
;
;   EBIOS_Int_6Fh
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

BeginProc EBIOS_Int_6Fh


	cmp	[ebp.Client_AX], 600h
	jne	SHORT EI6F_Reflect

	cmp	[ebp.Client_BP], 12h
	jne	SHORT EI6F_Reflect

	VMMcall Simulate_Iret
	mov	dx, [ebp.Client_ES]
	shl	edx, 16
	mov	dx, [ebp.Client_DI]

	mov	esi, OFFSET32 EBIOS_Mouse_Call_Back
	VMMcall Allocate_V86_Call_Back

	VMMcall Begin_Nest_V86_Exec

	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_ES], ax

	mov	eax, 6Fh
	VMMcall Exec_Int
	mov	ax, [ebp.Client_ES]

	VMMcall End_Nest_Exec
	mov	[ebp.Client_BP], ax
	ret


EI6F_Reflect:
	movzx	ecx, [I6F_Chain_Seg]
	jecxz	SHORT EI6F_Sim_To_V86
	mov	edx, [I6F_Chain_Off]
	VMMjmp	Simulate_Far_Jmp

EI6F_Sim_To_V86:
	VMMcall Simulate_Iret
	VMMcall Begin_Nest_V86_Exec
	mov	eax, 6Fh
	VMMcall Exec_Int
	VMMjmp	End_Nest_Exec

EndProc EBIOS_Int_6Fh


;******************************************************************************
;
;   EBIOS_Mouse_Call_Back
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	EDX = CS:IP of procedure to call
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc EBIOS_Mouse_Call_Back

	VMMcall Begin_Nest_Exec
	movzx	eax, [ebp.Client_Alt_ES]
	shl	eax, 4
	mov	ecx, 0FFFFh
	push	edx
	VMMcall Map_Lin_To_VM_Addr
	pop	edx
	mov	edi, ecx
	xchg	di, [ebp.Client_ES]
	mov	ecx, edx
	movzx	edx, dx
	shr	ecx, 16
	VMMcall Build_Int_Stack_Frame
	VMMcall Resume_Exec
	mov	[ebp.Client_ES], di
	VMMcall End_Nest_Exec
	VMMjmp	Simulate_Iret

EndProc EBIOS_Mouse_Call_Back

VxD_LOCKED_CODE_ENDS


;******************************************************************************
;******************************************************************************
;
; Real mode initialization code
;
;******************************************************************************

VxD_REAL_INIT_SEG

;******************************************************************************
;
;   Determine if this is a Vectra family of computers with EX-BIOS resident.
;
;   Exit:
;     ax = Device_Load_Ok, if EX-BIOS is detected
;	   Abort_Device_Load, if EX-BIOS is not detected, so the device driver
;		will not be loaded, but Win386 can still run
;	   Abort_Win386_Load, if an invalid EX-BIOS is detected, so Win386
;		load is aborted
;
;------------------------------------------------------------------------------
BeginProc ebios_init

F16_INQUIRE	    EQU     06F00h
F16_GET_INT_NUMBER  EQU     06F0Dh
INT_KBD 	    EQU     016h
RS_UNSUPPORTED	    EQU     0

F_INS_BASEHPVT	    EQU     004h
V_SYSTEM	    EQU     012h

  ;
  ; Check to see if the HP EX-BIOS is present by doing an INT16 call
  ;
	mov	ax, F16_INQUIRE 	    ; (6F00H)
	mov	bx, ax			    ; set BX with out HP
	int	INT_KBD 		    ; (16H)
	cmp	bx, 'HP'		    ; EX-BIOS present?
	jne	short no_ebios_fnd	    ; No, finish
  ;
  ; Get the HP ENTRY vector number which is used to call the
  ; HP System. This vector is normally set to 6Fh, but can be moved
  ; around by undocumented function calls in latter version of
  ; Vectra.
  ;
	mov	ax, F16_GET_INT_NUMBER	    ; (6F0D)
	int	INT_KBD 		    ;
	cmp	ah, RS_UNSUPPORTED	    ; 0
	jne	short ChkPage		    ; Was this call supported? Yes, OK
	mov	ah, 6FH 		    ;  No, old Vectra: use 6f
ChkPage:
	push	bp
	push	ds
	push	es
	movzx	bx, ah
	shl	bx, 2			    ; Convert AH vector to IT offset
	xor	ax, ax
	mov	es, ax
	mov	bp, V_SYSTEM		    ; (12h)
	mov	ah, F_INS_BASEHPVT	    ; (04h)
	pushf
	cli
	call	dword ptr es:[bx]
	mov	ax, es
	pop	es
	pop	ds
	pop	bp

	movzx	edx, ah 		    ; reference data is page #
	mov	bx, OFFSET exc_ebios_page
	mov	[bx], ah
	xor	si, si
	mov	ax, Device_Load_Ok
	jmp	short init_exit

no_ebios_fnd:
	xor	bx, bx
	xor	si, si
	xor	edx, edx
	mov	ax, Abort_Device_Load OR No_Fail_Message
init_exit:
	ret

EndProc ebios_init


exc_ebios_page	dw  0, 0


VxD_REAL_INIT_ENDS


	END ebios_init
