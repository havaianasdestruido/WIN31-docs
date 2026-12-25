PAGE 58,132
;******************************************************************************
TITLE INSTANCE.ASM -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1986-1990
;
;   Title:	INSTSWAP.ASM -
;
;   Version:	2.00
;
;   Date:	18-Sep-1986
;
;   Author:	RRH, RAL, AAR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   18-SEP-1986 RRH Original
;   12-Jul-1988 RAL Changed from VMSWITCH.ASM to INSTSWAP.ASM & optimized
;   13-Jul-1988 RAL Updated to new data structures / Page must be owned
;   02-Aug-1988 AAR Added _MMGR_Toggle_HMA call for A20 wrap management
;   25-Aug-1988 RAL Fixed high memory instance faults
;   09-Mar-1989 RAL Non-dirty inst pages not copied out, New PFAULT.ASM
;
;==============================================================================
	.386p

;******************************************************************************
;		    P U B L I C   D E C L A R A T I O N S
;******************************************************************************

	PUBLIC	Swap_Instance_Page
	PUBLIC	Load_Instance_Pages


;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.inc
	include opttest.inc
	INCLUDE Debug.Inc
	INCLUDE instance.Inc
	INCLUDE pagemmgr.Inc
	INCLUDE VPICD.Inc
	.LIST


;******************************************************************************
;		  E X T E R N A L   D E C L A R A T I O N S
;******************************************************************************

VMM_DATA_SEG

Extrn	Instance_Map_Table_Ptr:dword
Extrn	Instance_Map_Table_Size:byte
Extrn	Instance_SnapLaddr:dword
Extrn	PhysToFTEMapPtr:dword
Extrn	SzPhysToFTE:dword		; Size of PhysToFTEMapPtr array

	public	Inst_Page_Owner,BrkPointInstPage

Inst_Page_Owner     dd	    MAX_INST_PAGES dup (0)

BrkPointInstPage    dd	    0

	public	PhysHMAArray

PhysHMAArray	label	dword
	dd	00100000h + P_AVAIL + PgT_SYS
	dd	00101000h + P_AVAIL + PgT_SYS
	dd	00102000h + P_AVAIL + PgT_SYS
	dd	00103000h + P_AVAIL + PgT_SYS
	dd	00104000h + P_AVAIL + PgT_SYS
	dd	00105000h + P_AVAIL + PgT_SYS
	dd	00106000h + P_AVAIL + PgT_SYS
	dd	00107000h + P_AVAIL + PgT_SYS
	dd	00108000h + P_AVAIL + PgT_SYS
	dd	00109000h + P_AVAIL + PgT_SYS
	dd	0010A000h + P_AVAIL + PgT_SYS
	dd	0010B000h + P_AVAIL + PgT_SYS
	dd	0010C000h + P_AVAIL + PgT_SYS
	dd	0010D000h + P_AVAIL + PgT_SYS
	dd	0010E000h + P_AVAIL + PgT_SYS
	dd	0010F000h + P_AVAIL + PgT_SYS

.erre	WRAP_MAX_V86_PAGE	EQ	100h
.erre	NOWRAP_MAX_V86_PAGE	EQ	110h

IFDEF DEBUG
Inst_Swap_Sem	db	-1
ENDIF

VMM_DATA_ENDS

VMM_CODE_SEG

IFDEF DEBUG
Extrn	SchedPageOut:near
ENDIF

;
; _MMGR_Toggle_HMA(VMHandle,flags)
;
;  Manage address wrap of a VM
;
;
BeginProc _MMGR_Toggle_HMA,SERVICE
	enter	0,0

MTHVMHnd  equ	dword ptr [ebp+8]
MTHflags  equ	dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF

IFDEF DEBUG
	mov	eax,MTHflags
	test	eax,(NOT(MMGRHMAPhysical+MMGRHMAEnable+MMGRHMADisable+MMGRHMAQuery))
	jnz	short MTH10
	testreg eax,MMGRHMAPhysical
	jz	short MTH05
	testreg eax,MMGRHMAEnable
	jnz	short MTH05
	debug_out "MMGRHMAPhysical on non-MMGRHMAEnable call _MMGR_Toggle_HMA"
MTH05:
	and	eax,MMGRHMAEnable+MMGRHMADisable+MMGRHMAQuery
	jz	short MTH10
	cmp	eax,MMGRHMAEnable
	jz	short MTH20
	cmp	eax,MMGRHMADisable
	jz	short MTH20
	cmp	eax,MMGRHMAQuery
	jz	short MTH20
MTH10:
	debug_out "Invalid flags _MMGR_Toggle_HMA"
MTH20:
ENDIF

	mov	ebx,MTHVMHnd

	Assert_VM_Handle ebx

	testmem MTHflags,MMGRHMAQuery
	jz	short MTHNQ
MTHQuery:
	mov	eax,[ebx.CB_MMGR_Flags]
	and	eax,CB_MMGR_NoWrap		; Mask to bit of interest
    ;
    ; eax == 0 if Wrap Enabled, HMA Disabled
    ; eax != 0 if Wrap Disabled, HMA Enabled
    ;
	jmp	MTHDone

MTHNQ:
	testmem MTHflags,MMGRHMADisable
	jz	short MTHEnable
MTHDisable:
	btr	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
;;;;IFDEF DEBUG
;;;;	    jc	    short MTH30
;;;;	    debug_out "Enabling Wrap when it's already enabled _MMGR_Toggle_HMA"
;;;;MTH30:
;;;;ENDIF
    ;
    ; NOTE THAT WE IGNORE THE TEST HERE!!!! This is to MAKE SURE we reset
    ;	the wrap area
    ;
;;;;	    jnc     short MTHDoneOK
	mov	edi,WRAP_MAX_V86_PAGE*4 	; Page 100h times 4 bytes per PTE
	mov	ecx,NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE ; Pages 100h through 10Fh
	mov	esi,[ebx.CB_PgTable_ptr]	; Point to Page 0 of PT
	add	edi,esi 			; Point to page 100h of PTE
	cld
	rep	movsd				; Copy 0-F to 100-10F
	jmp	DEBFAR MTHDoneFlshOK

MTHEnable:
	bts	[ebx.CB_MMGR_Flags],CB_MMGR_NoWrapBit
;;;;IFDEF DEBUG
;;;;	    jnc     short MTH40
;;;;	    debug_out "Disabling Wrap when it's already disabled _MMGR_Toggle_HMA"
;;;;MTH40:
;;;;ENDIF
    ;
    ; NOTE THAT WE IGNORE THE TEST HERE!!!! This is to MAKE SURE we reset
    ;	the wrap area
    ;
;;;;	    jc	    short MTHDoneOK

	mov	edi,WRAP_MAX_V86_PAGE*4 	; Page 100h times 4 bytes per PTE
	mov	ecx,NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE ; Pages 100h through 10Fh
	add	edi,[ebx.CB_PgTable_ptr]	; Point to Page 100h of PT
	mov	eax,P_WRITE+P_USER+PgT_SYS	; Assume not global, not present SYS
.erre MAX_INST_PAGES GE NOWRAP_MAX_V86_PAGE	; Array must include HMA
	testmem MTHflags,MMGRHMAPhysical	; Physical?
	jnz	short MTHEnablePhys		; Yes, assumption wrong
MTHEnableNonPhys:
IFDEF DEBUG
    ;
    ; Better not be any Instance pages in HMA if not doing Phys enable
    ;
	push	ecx
	push	esi
	lea	esi,Inst_Page_Owner[WRAP_MAX_V86_PAGE*4]
	mov	ecx,NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE ; Pages 100h through 10Fh
ChkInst:
	cld
	lodsd
	or	eax,eax
	jz	short InstDOk
	debug_out "Doing LOCAL enable HMA and there are instance pages _MMGR_Toggle_HMA"
InstDOk:
	loop	ChkInst
	pop	esi
	pop	ecx
ENDIF
	cld
	rep	stosd				; pages 100h-10Fh not present
	jmp	short MTHDoneFlshOK

MTHEnablePhys:
	mov	edx, WRAP_MAX_V86_PAGE
MTHSChkLp:
	push	edx
	shl	edx,2
	add	edx,[PhysToFTEMapPtr]
	cmp	dword ptr [edx], MAX_PSBL_PHYS_PG_CNT
	pop	edx
IFDEF DEBUG
	jb	short MTHD10
	debug_out "MMGRHMAPhysical when Phys HMA is managed by MMGR _MMGR_Toggle_HMA"
MTHD10:
ENDIF
	jae	short MTHFail
	inc	edx
	loop	MTHSChkLp
	mov	ecx,NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE ; Pages 100h through 10Fh
	mov	edx, WRAP_MAX_V86_PAGE			     ; First Phys page
	mov	ebx,MTHVMHnd			; Doing this VM
	mov	esi,offset32 PhysHMAArray
	cld
MTHSLp:
	lodsd
	cmp	Inst_Page_Owner[edx*4],0	; Instance page?
	je	short NotInstHMAPg		; No
    ;
    ; Change page type from SYS to Instance
    ;
	and	eax,NOT PG_TYPE
	or	eax,PgT_INSTANCE
	cmp	ebx,Inst_Page_Owner[edx*4]	; This VM owns instance page?
	je	short NotInstHMAPg		; Yes, leave present
	and	eax, NOT P_PRES 		; Make not present instance page
NotInstHMAPg:
	stosd
	inc	edx
	loop	MTHSLp
MTHDoneFlshOK:
	mov	ebx, cr3			; Flush the TLB and make the pages
	mov	cr3, ebx			;  appear disappear
MTHDoneOK:
	xor	eax,eax
	dec	eax				; Return sucess
MTHDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

MTHFail:
	xor	eax,eax
	jmp	short MTHDone

EndProc _MMGR_Toggle_HMA


;******************************************************************************
;
;   MMGR_Reset_Wrap
;
;   DESCRIPTION:
;	Reset the WRAP page mapping. This is used by the xxxIntoV86 services
;	when they change a mapping of pages 0-Fh in a VM. This copies the
;	change made in the low part of the page table into the wrap area
;	(pages 100-10Fh).
;
;   ENTRY:
;	EBX = VM handle to reset map state of
;
;   EXIT:
;	Zero Clear
;	    Routine did nothing (VM probably isn't in WRAP state)
;	Zero Set
;	    Routine reset pages, TLB needs flushing
;
;   USES:
;	FLAGS
;
;   NOTE:
;	This routine DOES NOT flush the TLB!!!!! Callers responsibility
;	to do this.
;
;==============================================================================

BeginProc MMGR_Reset_Wrap,PUBLIC

	Assert_VM_Handle ebx

	testmem [ebx.CB_MMGR_Flags],CB_MMGR_NoWrap
	jnz	short MRWNop			; Zero clear if jump
	pushad
	mov	edi,WRAP_MAX_V86_PAGE*4 	; Page 100h times 4 bytes per PTE
	mov	ecx,NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE ; Pages 100h through 10Fh
	mov	esi,[ebx.CB_PgTable_ptr]	; Point to Page 0 of PT
	add	edi,esi 			; Point to page 100h of PTE
	cld
	rep	movsd				; Copy 0-F to 100-10F
	xor	esi,esi 			; Set the zero flag
	popad
MRWNop:
	ret

EndProc MMGR_Reset_Wrap

;******************************************************************************
;
;   Map_VM_Page_Fault
;
;   DESCRIPTION:
;	Given a linear adress fault, convert address into VM page #
;
;   ENTRY:
;	ECX = Page index of fault
;	EDI -> to IPF_Data structure
;
;   EXIT:
;	Interrupts enabled
;	Carry Set
;	    Fault is not in VM address space
;	    ECX is NOT CHANGED
;	Carry clear
;	    ebx = VM Handle of VM fault occured in
;	    ecx = 0 based page index of VM page that faulted (>=0, <=10Fh)
;   USES:
;	EBX, ECX, EDX, ESI, Flags
;	Preserves EDI,EAX <-- Important
;
;==============================================================================

BeginProc Map_VM_Page_Fault, High_Freq, PUBLIC

	push	edi
	cld
	cmp	ecx,400h			; Above 4 Meg????
	jae	short MVPFHigh_Fault		; Yes, have to look for the VM
	setflag [edi.IPF_Flags],IPF_V86Pg
	mov	ebx, [Cur_VM_Handle]		; No, must be current VM
MVPFGotVM:
	cmp	ecx, WRAP_MAX_V86_PAGE		; Is this a wrap page?
	jb	short MVPF_Have_Page_Number	; NO
	cmp	ecx, 10Fh			; Is this really a wrap page?
	ja	short MVPFBadPage		; No, is BAD
MVPFWrapPage:
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_NoWrap
	jnz	short MVPF_Have_Page_Number
	and	ecx, 0FFh			;    N: Mod 1 meg
MVPF_Have_Page_Number:
	clc
MVPFDone:
	pop	edi
	mov	[edi.IPF_MapPageNum],ecx
	ret

MVPFBadPage:
	debug_out "Bad VM page #ecx > 10FH Map_VM_Page_Fault"
	stc
	jmp	short MVPFDone

MVPFHigh_Fault:
	mov	ebx,[SYS_VM_Handle]
MVPFThis_VMLp:
	mov	edi,[ebx.CB_RHigh_Linear]
	shr	edi,12
	mov	edx,ecx
	sub	edx,edi
	jb	short MVPFNotThisOne
	cmp	edx,400h		; 4 Meg worth of pages
	jae	short MVPFNotThisOne
	mov	ecx,edx
	mov	edi,dword ptr [esp]
	setflag [edi.IPF_Flags],IPF_V86PgH
	mov	[edi.IPF_FaultingVM],ebx
	jmp	short MVPFGotVM

MVPFNotThisOne:
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
	jnz	short MVPFThis_VMLp
	stc
	jmp	short MVPFDone		; Carry is set

EndProc Map_VM_Page_Fault


;******************************************************************************
;
;   Swap_Instance_PageFS
;
;   DESCRIPTION:
;	Like Swap_Instance_Page, this is used internally
;
;   ENTRY:
;	ECX = Page index of page to swap
;	EBX = VM handle to make instance page present in.
;
;   EXIT:
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc Swap_Instance_PageFS

	sub	esp,SIZE IPF_Data
	mov	edi,esp
	cld
	cmp	ecx, WRAP_MAX_V86_PAGE		; Is this a wrap page?
	jb	short SIPFS_Docall		; NO
IFDEF DEBUG
	cmp	ecx, 10Fh			; Is this really a wrap page?
	jbe	short SIPFS_WrapPage
	debug_out "Swap_Instance_PageFS ERROR INSTANCE PAGE > 10Fh"
ENDIF
SIPFS_WrapPage:
;
; For this routine we want to IGNORE wrap. This routine is used to set
;   an instance state and we want to set the state for the HMA pages
;   even if they are not mapped in the EBX VM so that we correctly
;   reset ownership of the HMA instance pages when VMs are destroyed
;   and suspended.
;
;;;;	    testmem [ebx.CB_MMGR_Flags],CB_MMGR_NoWrap
;;;;	    jnz     short Perf_Instance_Swap
;;;;	    and     ecx, 0FFh			    ;	 N: Mod 1 meg
SIPFS_Docall:
	call	Perf_Instance_Swap
IFDEF DEBUG
	jnc	short PISD10
	debug_out "Swap_Instance_PageFS failure will be ignored"
PISD10:
ENDIF
	add	esp,SIZE IPF_Data
	ret

EndProc Swap_Instance_PageFS

;******************************************************************************
;
;   Swap_Instance_Page
;
;   DESCRIPTION:
;
;
;   WARNING:
;	THIS PROCEDURE IS CALLED BY Swap_Instance_PageFS
;	The normal page fault EAX and EDX parameters
;	will not be valid when called from Swap_Instance_PageFS
;
;   ENTRY:
;	EBX = Current VM handle
;	ECX = Page index of fault
;	EDI -> to IPF_Data structure
;
;   EXIT:
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, Flags
;
;==============================================================================

BeginProc Swap_Instance_Page, High_Freq, PUBLIC

	call	Map_VM_Page_Fault
	jc	SIP_Not_Inst_Page

Perf_Instance_Swap label near

	VxDcall VPICD_Begin_Inst_Page_Swap	; ENABLES INTERRUPTS

IFDEF DEBUG
	inc	[Inst_Swap_Sem]
	jz	SHORT SIP_Not_Reenter
	Debug_Out "ERROR:  Re-entered instance copy procedure"
SIP_Not_Reenter:
ENDIF

	push	edi
	cmp	ecx,MAX_INST_PAGES
	jae	SIP_Fatal
IFDEF DEBUG
	cmp	Inst_Page_Owner[ecx*4],0
	jne	short SIPD10
	debug_out "Swap_Instance_Page, 0 in Inst_Page_Owner for page #ecx"
SIPD10:
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jnz	short SIP_Not_Suspended
	testmem [ebx.CB_VM_Status], VMStat_Creating
	jnz	SHORT SIP_Not_Suspended
	Debug_Out "ERROR:  Instance fault on suspended VM #EBX"
SIP_Not_Suspended:
ENDIF
	mov	eax, ebx
	xchg	eax, Inst_Page_Owner[ecx*4]	; Get old owner / Set new owner
	cmp	eax, ebx			; This CAN happen via
	je	SIP_DoneOk			;   Task_Switch_Fast_Instance
    ;
    ; eax is OLD owners Control Block
    ; ebx is NEW owners Control Block
    ; ecx is page number
    ;
	mov	esi, [eax.CB_PgTable_Ptr]				; ESI -> Old owner's page table
	mov	edi, [ebx.CB_PgTable_Ptr]				; EDI -> New owner's page table
	cmp	ecx, WRAP_MAX_V86_PAGE					; Wrap area page?
	jae	SIP_Wrap1						; Yes, special stuff
	mov	dl, BYTE PTR [esi][ecx*4]				; Get page info for dirty test
	clrflag [esi][ecx*4], P_AVAIL					;Old owner can't access
	setflag [edi][ecx*4], P_AVAIL					; New owner can
	cmp	ecx,NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE		; Q: Page possibly mirrored above 1 meg?
	jae	SHORT SIP_Owners_Swapped				;    N: Ownership set
	testmem [eax.CB_MMGR_Flags],CB_MMGR_NoWrap			; Old guy has wrap?
	jnz	short SIPOLDNoWrp					; N:
	or	dl, BYTE PTR [esi+(WRAP_MAX_V86_PAGE*4)][ecx*4] 	; + Dirty info for high page
	clrflag [esi+(WRAP_MAX_V86_PAGE*4)][ecx*4], P_AVAIL		; Old owner can't access
SIPOLDNoWrp:
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_NoWrap			; New guy has wrap?
	jnz	short SIP_Owners_Swapped				; N:
	setflag [edi+(WRAP_MAX_V86_PAGE*4)][ecx*4], P_AVAIL		; New owner can
	clrflag [edi+(WRAP_MAX_V86_PAGE*4)][ecx*4], P_DIRTY		; New owner NOT dirty
SIP_Owners_Swapped:
	mov	edi, cr3			; Reload CR3 to reset the TLB
	mov	cr3, edi
	mov	edi, edx			; Move dirty info to EDI
    ;
    ; eax is OLD owners Control Block
    ; ebx is NEW owners Control Block
    ; ecx is page number
    ;
	push	ecx

	mov	edx, Instance_Map_Table_Ptr[ecx*4]
	movzx	ecx, Instance_Map_Table_Size[ecx]
	or	ecx,ecx
IFDEF DEBUG
	jnz	short CIOD10
	debug_out "Instance fault on page with 0 IMT_Inst_Map_Size"
CIOD10:
ENDIF
	jz	short CIODone
;
;   If the page was not dirty then no need to save old owner's inst buffer.
;
	testreg edi, P_DIRTY
	jz	SHORT CILoop

;
;   Copy old Instance Owner's data out
;
	push	ecx
	push	edx
COLoop:
	push	ecx

	mov	edi, [eax.CB_Inst_Buf_ptr]	; Point into instance buffer
	add	edi, [edx.IMap_Inst_Buf_Offset]
	mov	esi, [edx.IMap_VM_Address]
	testmem [edx.IMap_Flags],IMap_F_Wrap_Pg
	jnz	short SkipHiLin1
	add	esi, [ebx.CB_RHigh_Linear]
SkipHiLin1:
	movzx	ecx, [edx.IMap_Lead_Byte_Count]
	rep	movsb
    ; NOTE here that we know ECX == 0
	or	cx, [edx.IMap_Field_Length]
	jz	short CONext
	shr	ecx,2
	rep	movsd
    ; NOTE here that we know ECX == 0
	or	cx, [edx.IMap_Field_Length]
	and	ecx,011b		; Mask to byte part
	rep	movsb

CONext:
	pop	ecx
	add	edx, size Instance_Map_struc
	loop	COLoop

	pop	edx
	pop	ecx


;
;   Copy new Instance Owner's data in
;
CILoop:
	push	ecx

	mov	esi, [ebx.CB_Inst_Buf_ptr]	; Point into instance buffer
	add	esi, [edx.IMap_Inst_Buf_Offset]
	mov	edi, [edx.IMap_VM_Address]
	testmem [edx.IMap_Flags],IMap_F_Wrap_Pg
	jnz	short SkipHiLin2
	add	edi, [ebx.CB_RHigh_Linear]
SkipHiLin2:
	movzx	ecx, [edx.IMap_Lead_Byte_Count]
	rep	movsb
    ; NOTE here that we know ECX == 0
	or	cx, [edx.IMap_Field_Length]
	jz	short CINext
	shr	ecx,2
	rep	movsd
    ; NOTE here that we know ECX == 0
	or	cx, [edx.IMap_Field_Length]
	and	ecx,011b		; Mask to byte part
	rep	movsb
CINext:
	pop	ecx
	add	edx, size Instance_Map_struc
	loop	CILoop

CIODone:
	pop	ecx
	mov	edi, [ebx.CB_PgTable_Ptr]	; EDI -> New owner's page table
    ;
    ; Wrap pages MAY NOT BE MAPPED in the new instance owner, but even
    ;	if they ARE we do not have to worry about the CILoop code making
    ;	the page dirty because we touch WRAP pages in the phys linear
    ;	region instead of in the VM region
    ;
	cmp	ecx, WRAP_MAX_V86_PAGE
	jae	short SIP_DoneFlsh
	clrflag [edi][ecx*4], P_DIRTY	;New owner not dirty
SIP_DoneFlsh:
	mov	edi, cr3
	mov	cr3, edi
SIP_DoneOk:
	clc
SIP_Done:
	pop	edi

IFDEF DEBUG
	mov	[Inst_Swap_Sem], -1
ENDIF
	VxDcall VPICD_End_Inst_Page_Swap    ; ENABLES INTS (should be on anyway)
	ret

SIP_Not_Inst_Page:
	push	edi
	Debug_Out "ERROR:  Instance fault on non-instance page"
IFDEF DEBUG
	jmp	short Set_Flt_Err
ENDIF

SIP_Fatal:
	debug_out "Got an instance page fault on #ecx >= MAX_INST_PAGES in a VM"
Set_Flt_Err:
	setflag [edi.IPF_Flags],IPF_InvTyp
	stc
	jmp	short SIP_Done


SIP_Wrap1:
IFDEF DEBUG
	cmp	ecx,10Fh
	jbe	short SIPD50
	debug_out "Swap_Instance_Page #ECX > 10Fh ???"
SIPD50:
ENDIF
    ;
    ; If wrap page is not mapped in current owner, make it dirty. This means
    ;	we MAY copy out the instance page when we really don't need to but
    ;	prevents the problem of unmapping the HMA in the current owner while
    ;	his HMA instance pages are DIRTY. We could do more elaborate checking
    ;	in the disable HMA code to copy out the dirty HMA instance pages
    ;	at that time, possibly later, this solution is simpler.
%OUT Handle dirty HMA instance pages at Turn Wrap On time??????????
    ;
	mov	dl,P_DIRTY + P_PRES + P_ACC
	testmem [eax.CB_MMGR_Flags],CB_MMGR_NoWrap
	jz	short SkipOldOwnFix
	mov	dl, BYTE PTR [esi][ecx*4]	; Get page info for dirty test
	clrflag [esi][ecx*4], P_AVAIL		; Old owner can't access
SkipOldOwnFix:
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_NoWrap
	jz	SIP_Owners_Swapped
	setflag [edi][ecx*4], P_AVAIL		; New owner can
	jmp	SIP_Owners_Swapped

EndProc Swap_Instance_Page

;******************************************************************************
;
;   Instance_VMDestroy/Instance_VMSuspend - Make any instance pages owned by
;					       EBX owned by SYS_VM_Handle
;
;   ENTRY:
;	EBX is VM Handle of VM being destroyed
;
;   EXIT:
;	None
;
;   USES:
;	EAX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc Instance_VMDestroy, PUBLIC
	push	1
	jmp	short VMSuspDestCommon

EndProc Instance_VMDestroy

BeginProc Instance_VMSuspend, PUBLIC

	push	0

VMSuspDestCommon:
IFDEF DEBUG
	cmp	dword ptr [esp],0	; Only invalid to DESTROY current VM
	jz	short IVD_Handle_OK
;
;   NOTE: You can not use Assert_VM_Handle ebx here since the VM handle
;	  has already been removed from the list of valid handles.
;
	;;;;;;;;Assert_VM_Handle ebx
	cmp	ebx, [Cur_VM_Handle]
	jne	SHORT IVD_Handle_OK
	Debug_Out "FATAL ERROR:  Instance_VMDestroy called with EBX = Cur_VM_Handle"
	Fatal_Error
IVD_Handle_OK:
ENDIF

	mov	ecx, MAX_INST_PAGES		; # of pages to test
IVD_Loop:
	jecxz	SHORT IVD_Exit			; Exit if already zapped 0
	dec	ecx				; otherwise dec page counter
;
; NOTE On non-instance pages where there is a 0 in Inst_Page_Owner array
;	we will ALWAYS take the JNE.
;
	cmp	Inst_Page_Owner[ecx*4], ebx	; Q: Owned by this VM?
	jne	SHORT IVD_Loop			;    N: GOOD!  Ignore this page
	push	ebx				;    Y: Force it to be loaded
	push	ecx				;	for the system VM
	mov	ebx, [Sys_VM_Handle]
	call	Swap_Instance_PageFS
	pop	ecx
	pop	ebx
	jmp	SHORT IVD_Loop
IVD_Exit:
	pop	eax				; Discard susp/destroy flag
	ret

EndProc Instance_VMSuspend


;******************************************************************************
;
;   Load_Instance_Pages - Make sure all instance pages are present and owned
;			  by Cur_VM_Handle.
;
;   ENTRY:
;	None
;
;   EXIT:
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc Load_Instance_Pages, PUBLIC

	mov	ebx, [Cur_VM_Handle]
	mov	ecx, MAX_INST_PAGES
LIP_Loop:
	dec	ecx
	jz	SHORT LIP_Exit
	cmp	Inst_Page_Owner[ecx*4], ebx	; Owned by Cur VM already?
	je	SHORT LIP_Loop			; Yes, skip it
	cmp	Inst_Page_Owner[ecx*4], 0	; Instance page?
	je	SHORT LIP_Loop			; No, skip it
	push	ebx
	push	ecx
	call	Swap_Instance_PageFS
	pop	ecx
	pop	ebx
	jmp	SHORT LIP_Loop
LIP_Exit:
	ret

EndProc Load_Instance_Pages


;******************************************************************************
;
;   Instance_WIN386_Exit - Set up instance data for WIN386 exit. Swap in
;			   contents of instance snap shot buffer.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	ALL but EBP
;
;==============================================================================

BeginProc Instance_WIN386_Exit, PUBLIC

	mov	ecx, MAX_INST_PAGES	; Do this many pages
CIPLp:
	cld
	push	ecx

	dec	ecx			; Count is 1-MAX_INST_PAGES,
					;  pages are 0-(MAX_INST_PAGES - 1)
	mov	edx, Instance_Map_Table_Ptr[ecx*4]
	movzx	ecx, Instance_Map_Table_Size[ecx]
	jecxz	CICont
CILp:
	push	ecx

	mov	esi, [Instance_SnapLaddr]
	add	esi, [edx.IMap_Inst_Buf_Offset]
    ;
    ; For HMA instance pages IMap_VM_Address is in the Phys Linear region so
    ;	it doesn't matter if the HMA is currently ON or OFF in the current
    ;	VM.
    ;
	mov	edi, [edx.IMap_VM_Address]
	movzx	ecx, [edx.IMap_Lead_Byte_Count]
	rep	movsb
    ; NOTE here that we know ECX == 0
	or	cx, [edx.IMap_Field_Length]
	jz	short COutNext
	shr	ecx,2
	rep	movsd
    ; NOTE here that we know ECX == 0
	or	cx, [edx.IMap_Field_Length]
	and	ecx,011b		; Mask to byte part
	rep	movsb
COutNext:
	pop	ecx
	add	edx, size Instance_Map_struc
	loop	CILp

CICont:
	pop	ecx
	loop	CIPLp
	ret

EndProc Instance_WIN386_Exit

;******************************************************************************
;
;   Task_Switch_Fast_Instance
;
;   DESCRIPTION:
;	Called at VM switch time. Switch important instance pages over
;	to new VM
;
;   ENTRY:
;	EBX = new VM handle to set (Cur_VM_Handle is NOT SET yet!!!!)
;
;   EXIT:
;	None
;
;   USES:
;	FLAGS,EAX,ECX
;
;==============================================================================

BeginProc Task_Switch_Fast_Instance, PUBLIC

	push	ebx
	xor	ecx,ecx 		; Always do page 0
	call	Swap_Instance_PageFS
	mov	ecx,[BrkPointInstPage]
	jecxz	TSFI_Done
	mov	ebx,dword ptr [esp]
	call	Swap_Instance_PageFS
TSFI_Done:
	pop	ebx
	ret

EndProc Task_Switch_Fast_Instance

VMM_CODE_ENDS

VMM_ICODE_SEG

BeginDoc
;******************************************************************************
;
;   Set_Physical_HMA_Alias (Initialization only)
;
;   DESCRIPTION:
;	This service assists the V86MMGR device with the setup of the HMA
;	"no wrap" area. It allows the definition of an HMA "alias" for the
;	pages 100h-10Fh.
;
;	This service is intended to assist the XMS driver which is part of
;	the V86MMGR device. Other devices must not use this service as doing
;	so will confuse the XMS driver and may result in a crash.
;
;   ENTRY:
;	ESI -> Array of 16 PTEs which define the Physical HMA alias
;
;   EXIT:
;	None
;
;   NOTES:
;	This service DOES NOT redo the HMA mapping. It is up to the caller
;	to do a MMGR_Toggle_HMA call with the MMGRHMAPhysical flag after
;	the call to this service to set the mapping up.
;
;	This service effects ONLY the behavior of the MMGRHMAPhysical
;	flag in terms of what pages get mapped when it is used.
;
;   USES:
;	EDI, ESI, EAX, ECX, FLAGS
;
;==============================================================================
EndDoc

BeginProc Set_Physical_HMA_Alias, Service

	mov	edi,offset32 PhysHMAArray
	mov	ecx,NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE ; Pages 100h through 10Fh
	cld
SetPhysHMALp:
	lodsd
	and	eax,0FFFFF000h		; Turn off all low 12 bits
	or	eax,P_AVAIL + PgT_SYS	; Set them properly for us.
	stosd
	loop	SetPhysHMALp
	ret

EndProc Set_Physical_HMA_Alias

VMM_ICODE_ENDS

	END
