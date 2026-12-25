PAGE 58,132
;******************************************************************************
TITLE XMS.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	XMSINIT.ASM -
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
;   10 Oct 1991 00  Original moved from XMS.ASM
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
	INCLUDE pageswap.inc
	INCLUDE emmimprt.inc
	INCLUDE int2fapi.inc
	INCLUDE v86mmgr.inc

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

Extrn	V86MMGR_Sim_V86_Far_Call:near
Extrn	V86MMGR_XMS_RemoveHooks:near

VxD_CODE_ENDS


VxD_DATA_SEG

Extrn	VMPagesArr:byte
Extrn	EMM_Global_Import_Ptr:dword
Extrn	GlobalV86MFlags:dword
Extrn	xMS_Imprt_Cnt:dword
Extrn	xMS_Imprt_Ptr:dword
Extrn	UMB_Imprt_Cnt:dword
Extrn	UMB_Imprt_Ptr:dword
Extrn	FreeUMB_Imprt_Cnt:dword
Extrn	FreeUMB_Imprt_Ptr:dword
Extrn	XMSCallCSIP:dword
Extrn	ResidentXMSCallCSIP:dword
Extrn	ResidentXMSLinAddr:dword
Extrn	Next_I2F_CS:dword
Extrn	Next_I2F_EIP:dword
Extrn	Global_A20_Enable_Cnt:dword
Extrn	NumResidentHandles:dword
Extrn	XMSBaseStrucListHnd:dword
Extrn	ResXMSHndInfBase:dword
Extrn	OurResXMSHndBase:dword
Extrn	ResXMSHndCnt:dword
Extrn	FreeUMBBase:byte
Extrn	FreeUMBBaseCnt:byte
Extrn	FreeUMBsAlloced:byte
Extrn	ResidentXMSRestoreData:byte
Extrn	Tmp_Hook_Installed:byte

VxD_DATA_ENDS

VxD_CODE_SEG

Extrn	XMS_Int_2F_PM:near
Extrn	V86MMGR_XMS_VM_Critical_Init:near

VxD_CODE_ENDS

VxD_IDATA_SEG

Extrn	XMS_Init_Err:byte
Extrn	V86_Inited:byte
Extrn	INIUMBInitCalls:byte
Extrn	INIA20EnableCnt:byte


;
; Pointer from paging import for physical HMA alias
;
	public	HMAAliasPTPtr
HMAAliasPTPtr		dd	0

;
; vars used to set up temp XMS break point hook during init
;
	public	ResidentXMSHookCSIP
ResidentXMSHookCSIP	dd	0
ResidentXMSHookIncr	dd	0
Broken_XMS_Hook 	db	0
ServNoUMBInitCalls	db	0

VxD_IDATA_ENDS


VxD_ICODE_SEG

Extrn	V86MMGR_Device_Init:near

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_Dev_Crit_Init
;
;   DESCRIPTION:
;	Global assigns the wrap region to the XMS device
;
;   ENTRY:
;	EBX = VM1 handle
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but SEGS EBX,EBP
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_XMS_Dev_Crit_Init, PUBLIC

;;;;	;
;;;;	; Get the XMS version that the loader saw and save it.
;;;;	;
;;;;	    VMMCall Get_Ld_Info
;;;;
;;;;	    mov     [ResXMSVer],ax
    ;
    ; Figure out if the HMA area is global or local and what the enable count
    ;	is.
    ;
	xor	ecx,ecx 		; Get Function

	VMMCall GetSet_HMA_Info

	;
	; EAX is who alloced HMA flag
	; EDX is Global A20 enable count
	; ECX is XMS call addr used by loader
	;
	or	eax,eax
	jnz	short NoGlobalHMA
	setflag [GlobalV86MFlags],Global_HMA
NoGlobalHMA:
	mov	[Global_A20_Enable_Cnt],edx
    ;
    ; Check for an override via SYSTEM.INI on the A20 enable count. In
    ;	WIN386 3.10 a change was made to the real mode loader in the
    ;	way the A20 enable count is computed. Some LIMulators don't
    ;	deal with this new way properly.
    ;
	push	eax
	push	edx
	push	ecx

	xor	eax,eax
	xor	esi,esi
	mov	edi,offset32 INIA20EnableCnt
	VMMCall Get_Profile_Decimal_Int

	jc	short NoCntOverRide
	jz	short NoCntOverRide
	mov	[Global_A20_Enable_Cnt],eax
IFDEF DEBUG
	or	eax,eax
	jz	short XMDCID05
	cmp	eax,1
	je	short XMDCID05
	debug_out "A20 enable count override #EAX is not 0 or 1 V86MMGR_XMS_Dev_Crit_Init"
XMDCID05:
ENDIF
NoCntOverRide:
	pop	ecx
	pop	edx
	pop	eax
	mov	eax,[HMAAliasPTPtr]
	or	eax,eax
	jz	DEBFAR NoHMAAlias
    ;
    ; Set up HMA alias. If HMA is free, put mem on free list, else set
    ;	up phys HMA alias in MMGR.
    ;
	VMMCall _MapPhysToLinear,<eax,16*4,0>	; 16 PTEs

	inc	eax
IFDEF DEBUG
	jnz	short XMDCID10
	debug_out "Counld not MapPhysToLinear the HMA alias pointer V86MMGR_XMS_Dev_Crit_Init"
XMDCID10:
ENDIF
	jz	NoXMS
	dec	eax
	mov	esi,eax
   ;
   ; The shipping version of QEMM 5.10 sets up an HMA alias when the HMA is
   ;	NOT aliased. To avoid a gag if EMM_I_F_AlsHMAIsFree is set we
   ;	need to ignore the attempt to put the HMA mem on the free list
   ;	in this case as it is probably already there.
   ;
	xor	edx,edx 		; Flag -OK- alias
	push	esi
	mov	ecx,16
ChkHMAALp:
	lodsd
	testreg eax,P_PRES
	jnz	short ALSOK1
	inc	edx			; Flag invalid HMA alias
	debug_out "Page in HMA alias PTE is not present, value #EAX"
ALSOK1:
	shr	eax,12
	cmp	eax,110h
	jae	short ALSOK2
	cmp	eax,100h
	jae	short HMAOVERB
	inc	edx			; Flag invalid HMA alias
	debug_out "Page in HMA alias is < 100h, possibly bad value"
	jmp	short ALSOK2

HMAOVERB:
	inc	edx			; Flag invalid HMA alias
	trace_out "Page in HMA alias overlaps true HMA 100h <= value < 110h, value #EAX"
ALSOK2:
	loop	ChkHMAALp
	pop	esi
	mov	eax,[EMM_Global_Import_Ptr]
	testmem [eax.EMM_Import_Flags],EMM_I_F_AlsHMAIsFree
	jnz	short AliasHMAIsFree
	setflag [GlobalV86MFlags],Global_HMA	; Global HMA and Aliased

	VMMCall Set_Physical_HMA_Alias

	jmp	short NoHMAAlias

AliasHMAIsFree:
	or	edx,edx 		; Invalid alias?
IFDEF DEBUG
	jz	short ALSOK3
	trace_out "Skipping placement of HMA alias on free list because alias was messed up"
ALSOK3:
ENDIF
	jnz	short NoHMAAlias	; Yes, skip free list placement
	mov	ecx,16
GiveHMA:
	cld
	lodsd
	shr	eax,12
	push	ecx

	VMMCall _AddFreePhysPage,<eax,1,0>

	pop	ecx
	loop	GiveHMA
NoHMAAlias:
    ;
    ; Assign the HMA area to US and mark the pages as owned by XMS
    ;
	VMMCall _Assign_Device_V86_Pages,<100h,16,0,0>

	or	eax,eax
	jnz	short CIOK
	setflag [GlobalV86MFlags],NO_HMA_Flg
	debug_out "Global assign of HMA pages failed V86MMGR_XMS_Dev_Crit_Init"
CIOK:
	mov	edi,100h

	GlobalPageToVMPPtr edi,eax
    ;
    ; Set pages from 100 -> 110 as owned Wrap/RAM pages
    ;
	mov	ecx,0110h - 0100h
	mov	eax,V86_RAMPage + V86_WrapPage + V86_XMSInUse + V86_V86Owned
	testmem [GlobalV86MFlags],NO_HMA_Flg
	jz	short Setpg4Lp
	mov	eax,V86_RAMPage + V86_WrapPage
Setpg4Lp:
	or	[edi.V86_Flags],ax
	add	edi,SIZE VM_Page_Struc
	loop	Setpg4Lp
    ;
    ; Allocate the list handle for the XMSBaseStrucs
    ;
	mov	eax,LF_Async+LF_Alloc_Error
	mov	ecx,SIZE XMS_BaseStruct

	VMMCall List_Create

IFDEF DEBUG
	jnc	short XMDCID20
	debug_out "Could not allocate XMS base structure list V86MMGR_XMS_Dev_Crit_Init"
XMDCID20:
ENDIF
	jc	NoXMS
	mov	[XMSBaseStrucListHnd],esi
    ;
    ; Set the initial wrap/UMB state in the SYS VM
    ;
	call	V86MMGR_XMS_VM_Critical_Init
	jc	NoXMS
    ;
    ; Figure out the XMS driver chain and where to link our XMS driver in
    ;
	xor	ecx,ecx 		; Get Function

	VMMCall GetSet_HMA_Info

    ; ECX is XMS call addr used by loader

	xor	esi,esi 		; No prev far call header
NextXMSHeader:
	mov	[ResidentXMSCallCSIP],ecx
	mov	[ResidentXMSHookCSIP],ecx
	movzx	eax,cx
	shr	ecx,16
	shl	ecx,4
	add	eax,ecx
	mov	[ResidentXMSLinAddr],eax
	Begin_Touch_1st_Meg
	mov	ecx,dword ptr [eax]
	mov	dword ptr [ResidentXMSRestoreData],ecx
	mov	dl,byte ptr [eax+4]
	End_Touch_1st_Meg
	mov	[ResidentXMSRestoreData+4],dl
	cmp	cl,0EBh 			; Near JUMP
	je	DEBFAR ComputeNearJmp
	cmp	cl,0EAh 			; Far JUMP
	je	DEBFAR ComputeFarJmp
    ;
    ; This stupidity is specifically in place for PC-Stupid-Kwik which
    ;	does not patch the XMS header properly in old versions.
    ;
IFDEF DEBUG
	trace_out "XMS driver header malformed 1 at [#eax] V86MMGR_XMS_Dev_Crit_Init"
	trace_out " "
	trace_out "WARNING: You have software on your machine which does not patch the XMS"
	trace_out "         driver properly. The most likely candidate is PC-Kwik TM cache"
	trace_out "         software. Please call the vendor of this software and obtain an"
	trace_out "         updated version which is fixed to do this properly."
ENDIF
	or	esi,esi
IFDEF DEBUG
	jne	short XMSID40
	debug_out "XMS driver header malformed 1a at [#eax] no prev far jump header V86MMGR_XMS_Dev_Crit_Init"
XMSID40:
ENDIF
	jz	DEBFAR NoXMS
BogusBrokenFarJmp:
	inc	[Broken_XMS_Hook]		; Flag this
	Begin_Touch_1st_Meg
	mov	ecx,dword ptr [esi+1]		; Recover far jump addr
	mov	[ResidentXMSCallCSIP],ecx	; Target of jump
	mov	[ResidentXMSHookCSIP],edi	; Hook header which contains
						; This jump
	mov	[ResidentXMSLinAddr],esi	; We will patch in at the Far
						;    jump
	mov	ecx,dword ptr [esi]
	mov	dword ptr [ResidentXMSRestoreData],ecx
	mov	dl,byte ptr [esi+4]
	End_Touch_1st_Meg
	mov	[ResidentXMSRestoreData+4],dl
	jmp	DEBFAR BrokenBustedHook

ComputeFarJmp:
	Begin_Touch_1st_Meg
	mov	ecx,dword ptr [eax+1]
	End_Touch_1st_Meg
	mov	esi,eax 			; Save lin add of this far
						;   call header
	mov	edi,[ResidentXMSHookCSIP]	; Save CS:IP form of header
						;   which contains this jump
	jmp	NextXMSHeader

ComputeNearJmp:
	cmp	dl,090h
IFDEF DEBUG
	je	short XMSID50
	debug_out "XMS driver header malformed 2 at [#eax] V86MMGR_XMS_Dev_Crit_Init"
XMSID50:
ENDIF
	jne	short NoXMS
	mov	eax,ecx
	shr	eax,16
	cmp	eax,09090h
IFDEF DEBUG
	je	short XMSID60
	debug_out "XMS driver header malformed 3 at [#eax] V86MMGR_XMS_Dev_Crit_Init"
XMSID60:
ENDIF
	jne	short NoXMS
	movzx	eax,ch				; Offset to add to IP
	add	eax,2				; NEAR JMP is 2 byte instruction
	mov	ecx,[ResidentXMSCallCSIP]
	add	cx,ax				; Target of jump
	mov	[ResidentXMSHookIncr],eax
	mov	[ResidentXMSCallCSIP],ecx
BrokenBustedHook:
    ;
    ; Install the temp XMS break point. This allows us to detect an XMS call
    ;	made between System_Critical_Init and Device_Init and forces us, if
    ;	tripped, to finish the XMS device init so that things work.
    ;
	mov	eax,[ResidentXMSHookCSIP]
;;;;	    xor     edx,edx			; No ref data
	mov	esi,offset32 V86MMGR_XMS_Temp_Hook

	VMMCall Install_V86_Break_Point

IFDEF DEBUG
	jnc	short XMSID20
	debug_out "could not install break point V86MMGR_XMS_Dev_Crit_Init"
XMSID20:
ENDIF
	jc	short NoXMS
;;;;	    clc
	inc	[Tmp_Hook_Installed]		; Does not effect carry
	ret

NoXMS:
	call	V86MMGR_XMS_RemoveHooks

	FATAL_ERROR <offset32 XMS_Init_Err>

EndProc V86MMGR_XMS_Dev_Crit_Init

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_Dev_Init2
;
;   DESCRIPTION:
;	Perform the device broadcast to see about local A20 for global HMA
;
;	This must be separate from V86MMGR_XMS_Dev_Init because this
;	must not be performed if we have tripped V86MMGR_XMS_Dev_Init
;	due to popping V86MMGR_XMS_Temp_Hook. The reason being that
;	there may be folks on the INT 2Fh chain who will make XMS calls
;	and if we do this INT 2Fh because of the XMS_Temp_Hook trip we
;	will re-enter the INT 2Fh chain, and probably the XMS driver!
;
;   ENTRY:
;	EBX = VM1 handle
;	EBP -> Client Frame of nested execution
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but SEGS EBX,EBP
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_XMS_Dev_Init2, PUBLIC

    ;
    ; If Global HMA, do device broadcast to see if HMA owner wants LOCAL A20
    ;	state even though HMA is GLOBAL.
    ;
	testmem [GlobalV86MFlags],Global_HMA
	jz	short NoGlobHMA
	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.client_BX],V86MMGR_Device_ID
	mov	[ebp.client_CX],V86CallOut_LclA20forGlblHMA
	xor	eax,eax
	mov	[ebp.client_DX],ax
	mov	[ebp.client_SI],ax
	mov	[ebp.client_DI],ax
	mov	eax,W386_API_Int

	VMMCall Exec_Int

	cmp	[ebp.client_AX],0
	jne	short NoGlobHMA

	bts	[GlobalV86MFlags],Local_HMAA20Bit
IFDEF DEBUG
	jnc	short SLA2020
	trace_out "Setting Local_HMAA20 Flag which is already set, Device Broadcast"
SLA2020:
ENDIF
NoGlobHMA:
	clc
	ret

EndProc V86MMGR_XMS_Dev_Init2

;******************************************************************************
;
;   NAME:
;	V86MMGR_XMS_Dev_Init
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	EBX = VM1 handle
;	EBP -> Client Frame of nested execution
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	All but SEGS EBX,EBP
;
;------------------------------------------------------------------------------

BeginProc V86MMGR_XMS_Dev_Init, PUBLIC

    ;
    ; Remove the temp XMS hook and finish initing the driver
    ;
	xor	al,al
	xchg	al,[Tmp_Hook_Installed]
	or	al,al
	jz	short XMSINoTHook
	mov	eax,[ResidentXMSHookCSIP]

	VMMCall Remove_V86_Break_Point

IFDEF DEBUG
	jnc	short XMSID30
XMSINoTHook:
	debug_out "could not remove break point V86MMGR_XMS_Dev_Init"
XMSID30:
ELSE
XMSINoTHook:
ENDIF
    ;
    ; Check if we have imported all of the XMS info we need. If not, we
    ;	have to figure everything out by calling the resident XMS driver
    ;	to set up XMS handle state and Free UMBs.
    ;
	mov	eax,[EMM_Global_Import_Ptr]
	or	eax,eax
	jz	ManualInit
	cmp	[eax.EMM_Import_Version],010Ah
	jb	ManualInit
	cmp	[xMS_Imprt_Cnt],0
	jne	short GotXMSHndInfo
IFDEF DEBUG
	testmem [eax.EMM_Import_Flags],EMM_I_F_NoXMSHndInfo
	jnz	ManualInit
	debug_out "EMM_I_F_XMSInfoSet but xMS_Imprt_Cnt == 0 V86MMGR_XMS_Dev_Init"
XMSID35:
ENDIF
	jmp	ManualInit

GotXMSHndInfo:
	mov	ecx,[xMS_Imprt_Cnt]
	mov	edx,[ResXMSHndCnt]
	mov	edi,[OurResXMSHndBase]
	or	edx,edx
	jnz	DEBFAR ResStrucSet
	pushad
	shl	ecx,1			; Two bytes per OurResXMSHndBase entry

	VMMCall _HeapAllocate,<ecx,0>

	or	eax,eax
	jnz	short Alloc1Ok
Alloc2Fail:
	debug_out "Could not allocate either OurResXMSHndBase or ResXMSHndInfBase V86MMGR_XMS_Dev_Init"
Alloc3Fail:
	call	V86MMGR_XMS_RemoveHooks

	VMMCall Fatal_Memory_Error

Alloc1Ok:
	mov	edi,eax 		; EDI -> OurResXMSHndBase
	push	edi
	mov	ecx,[esp.Pushad_ECX]
	xor	eax,eax
	dec	eax
	cld
	rep	stosw			; Init OurResXMSHndBase to 0FFFFh
	pop	edi			; EDI -> OurResXMSHndBase
	mov	ecx,[esp.Pushad_ECX]
	mov	eax,SIZE XMS_GlobalInfo
	mul	ecx			; Size of ResXMSHndInfBase

	VMMCall _HeapAllocate,<eax,HeapZeroInit>

	or	eax,eax
	jz	short Alloc2Fail
	mov	[ResXMSHndInfBase],eax
	mov	ecx,[esp.Pushad_ECX]
	mov	[ResXMSHndCnt],ecx
	mov	[esp.Pushad_EDX],ecx
	mov	[OurResXMSHndBase],edi
	mov	[esp.Pushad_EDI],edi
	popad
ResStrucSet:
	mov	esi,[xMS_Imprt_Ptr]
HandLpx:
	testmem [esi.Import_xMS_Flags],xHF_Imp_Unused
	jnz	short OurHand
    ;
    ; Pre-Load the Phys Linear space for the resident handles
    ;
	push	ecx
	push	edx
	mov	eax,[esi.Import_xMS_PhysAddr]
	mov	ecx,[esi.Import_xMS_Size]
	jecxz	short ZrLenHnd
	shl	ecx,10			; K-bytes to Bytes

	VMMCall _MapPhysToLinear,<eax,ecx,0>

ZrLenHnd:
	pop	edx
	pop	ecx
	jmp	short NotOurHand

OurHand:
	mov	ax,[esi.Import_xMS_Hand]
	cld
	stosw
NotOurHand:
	sub	edx,1
IFDEF DEBUG
	jae	short XMID100
	debug_out "Exhausted OurResXMSHndBase array 1"
XMID100:
ENDIF
	jc	short SetResCnt
	add	esi,SIZE EMM_Import_xMSHnd
	loop	HandLpx
SetResCnt:
	mov	eax,[OurResXMSHndBase]
	sub	edi,eax
	shr	edi,1			; Two bytes per entry
	mov	[NumResidentHandles],edi
SetFreeUMBs:
	cmp	[FreeUMB_Imprt_Cnt],0
	jne	short HaveUMBInfo
	mov	eax,[EMM_Global_Import_Ptr]
	testmem [eax.EMM_Import_Flags],EMM_I_F_NoXMSUMBInfo
	jnz	ManualUmbInit
HaveUMBInfo:
	mov	ecx,[FreeUMB_Imprt_Cnt]
IFDEF DEBUG
	cmp	ecx,MAXBASEFREEUMBS
	jbe	short XMID110
	debug_out "FreeUMB_Imprt_Cnt > MAXBASEFREEUMBS V86MMGR_XMS_Dev_Init"
XMID110:
ENDIF
	jecxz	NoFreeUMBs
	mov	esi,[FreeUMB_Imprt_Ptr]
	mov	edi,offset32 FreeUMBBase
ProcFreeUMBs:
	movzx	eax,[esi.Import_Free_UMB_Seg]
	movzx	edx,[esi.Import_Free_UMB_Size]
	call	SetBaseFreeUMBInfo		; If valid, EDI is advanced
IFDEF DEBUG
	jnc	short XMID120
	debug_out "Unexpected failure of SetBaseFreeUMBInfo 1 V86MMGR_XMS_Dev_Init"
XMID120:
ENDIF
	add	esi,SIZE EMM_Import_FreeUMB
	loop	ProcFreeUMBs
NoFreeUMBs:
	jmp	SkipErrChk

ManualInit:
    ;
    ; Allocate all available Resident XMS driver handles of size 0
    ;	this establishes our "handle set" for each VM
    ;
	mov	ecx,[ResXMSHndCnt]
	mov	edi,[OurResXMSHndBase]
	or	ecx,ecx
	jnz	short ResStrucSet2
	mov	ecx,MAX_RES_HANDLES
	pushad
	shl	ecx,1			; Two bytes per OurResXMSHndBase entry

	VMMCall _HeapAllocate,<ecx,0>

	or	eax,eax
	jz	Alloc2Fail
	mov	edi,eax 		; EDI -> OurResXMSHndBase
	mov	ecx,[esp.Pushad_ECX]
	push	edi
	xor	eax,eax
	dec	eax
	cld
	rep	stosw			; Init OurResXMSHndBase to 0FFFFh
	pop	edi			; EDI -> OurResXMSHndBase
	mov	ecx,[esp.Pushad_ECX]
	mov	eax,SIZE XMS_GlobalInfo
	mul	ecx			; Size of ResXMSHndInfBase

	VMMCall _HeapAllocate,<eax,HeapZeroInit>

	or	eax,eax
	jz	Alloc2Fail
	mov	[ResXMSHndInfBase],eax
	mov	ecx,[esp.Pushad_ECX]
	mov	[ResXMSHndCnt],ecx
	mov	[esp.Pushad_EDX],ecx
	mov	[OurResXMSHndBase],edi
	mov	[esp.Pushad_EDI],edi
	popad
ResStrucSet2:
AllocHandles:
	mov	[ebp.Client_DX],0	; 0 length handle
	mov	[ebp.Client_AH],09h
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	cmp	[ebp.Client_AX],1
	jne	short GotAllHands

	movzx	eax,[ebp.Client_DX]
	cld
	stosw
	loop	AllocHandles
IFDEF DEBUG
	debug_out "Exhausted OurResXMSHndBase array 2"
	jmp	short DD20
ENDIF
GotAllHands:
IFDEF DEBUG
	cmp	[ebp.Client_BL],NO_FREE_HANDLES
	jz	short DD20
	mov	al,[ebp.Client_BL]
	debug_out "Alloc error #AL on OurResXMSHndBase array"
DD20:
ENDIF
	mov	eax,[OurResXMSHndBase]
	sub	edi,eax
	shr	edi,1			; Two bytes per entry
	mov	[NumResidentHandles],edi

%out HeapRealloc Shrink the handle tables DOWN to needed size????

    ;
    ; Allocate any free UMBs
    ;
AllocUpUMBs:
	mov	eax,[EMM_Global_Import_Ptr]
	or	eax,eax
	jz	short ManualUmbInit
	cmp	[eax.EMM_Import_Version],010Ah
	jb	short ManualUmbInit
	cmp	[FreeUMB_Imprt_Cnt],0
	jne	HaveUMBInfo
	testmem [eax.EMM_Import_Flags],EMM_I_F_NoXMSUMBInfo
	jz	HaveUMBInfo
ManualUmbInit:
	inc	[FreeUMBsAlloced]		; Flag that we are calling res
						;   to alloc UMBs
    ;
    ; Check Ini var to see if we should do this UMB stuff. QEMM 5.11 BLOWS UP
    ;	if you make these calls to them during init (these calls were not
    ;	made by 3.00).
    ;
	xor	eax,eax
	dec	eax			; Default = TRUE
	xor	esi,esi
	mov	edi,offset32 INIUMBInitCalls
	VMMCall Get_Profile_Boolean

	or	al,al
	jz	DEBFAR SkipErrChk
	cmp	[ServNoUMBInitCalls],0
	jne	DEBFAR SkipErrChk
	mov	edi,offset32 FreeUMBBase
AllocUpUMBsLp:
	cmp	[FreeUMBBaseCnt],MAXBASEFREEUMBS
IFDEF DEBUG
	jb	short XMID135
	debug_out "MAXBASEFREEUMBS exceeded V86MMGR_XMS_Dev_Init"
XMID135:
ENDIF
	jae	DEBFAR SkipErrChk
	mov	[ebp.Client_DX],0FFFFh
	mov	[ebp.Client_AH],10h
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	cmp	[ebp.Client_BL],0B0h
	jne	short SkipErrChk
    ;
    ; [ebp.Client_DX] is set to size of largest UMB available
    ;
	mov	[ebp.Client_AH],10h
	mov	eax,[ResidentXMSCallCSIP]

	call	V86MMGR_Sim_V86_Far_Call
	VMMCall Resume_Exec

	cmp	[ebp.Client_AX],0001
	jne	short SkipErrChk

	movzx	eax,[ebp.Client_BX]
	movzx	edx,[ebp.Client_DX]
	call	SetBaseFreeUMBInfo		; If valid, EDI is advanced
IFDEF DEBUG
	jnc	short XMID140
	debug_out "Unexpected failure of SetBaseFreeUMBInfo 2 V86MMGR_XMS_Dev_Init"
XMID140:
ENDIF
	jnc	AllocUpUMBsLp
    ;
    ; We need to remember this UMB so we can free it on EXIT. We have to
    ;	burn the entry to remember UMBBase_TrueStrtSeg, set UMBBase_Size to 0
    ;	so entry will not be used for other purposes.
    ;
	movzx	eax,[ebp.Client_BX]
	mov	[edi.UMBBase_TrueStrtSeg],ax
	xor	eax,eax
	mov	[edi.UMBBase_StrtSeg],ax
	mov	[edi.UMBBase_Size],ax
	inc	[FreeUMBBaseCnt]
	add	edi,SIZE UMBBase_Hand
	jmp	AllocUpUMBsLp

SkipErrChk:
    ;
    ; Install our XMS driver....
    ;
	mov	eax,[ResidentXMSLinAddr]

	Assert_VM_Handle ebx

	add	eax,[ebx.CB_High_Linear]
	pushfd
	cli
	mov	byte ptr [eax],0EAh	; Far Immed. JUMP instruction
	mov	ecx,[XMSCallCSIP]
IFDEF DEBUG
	or	ecx,ecx
	jnz	short XMSDID10
	debug_out "Setting XMS hook but XMSCallCSIP == 0 V86MMGR_XMS_Dev_Init"
XMSDID10:
ENDIF
	mov	dword ptr [eax+1],ecx	;   to our handler
	popfd
    ;
    ; Stub out any XMS calls from protected mode by intercepting the XMS
    ;	present, get call address INT 2Fs.
    ;
	mov	eax, 2Fh
	VMMcall Get_PM_Int_Vector
	mov	[Next_I2F_CS], ecx
	mov	[Next_I2F_EIP], edx

	mov	esi, OFFSET32 XMS_Int_2F_PM
	VMMcall Allocate_PM_Call_Back

IFDEF DEBUG
	jnc	short XMSDID20
	debug_out "Could not alloc PM call back V86MMGR_XMS_Dev_Init"
XMSDID20:
ENDIF
	jc	Alloc3Fail
	movzx	edx, ax
	mov	ecx, eax
	shr	ecx, 16
	mov	eax, 2Fh
	VMMcall Set_PM_Int_Vector


XMS_Dev_Init_Done:
	clc
	ret

EndProc V86MMGR_XMS_Dev_Init

;**
;
; SetBaseFreeUMBInfo - Fill in entry of FreeUMBBase array with info about
;		       a Free UMB if it is appropriate.
;
; ENTRY:
;	EAX = Starting Segment of UMB
;	EDX = Size of UMB in paragraphs
;	EDI -> Entry of FreeUMBBase array to fill in if UMB is valid
;
; EXIT:
;	Carry Set
;	    UMB is invalid, EDI entry NOT TOUCHED
;	Carry Clear
;	    EDI filled in with data for UMB
;	    FreeUMBBaseCnt incremented
;	    EDI advancved to next UMB entry
;	    VMPagesArr pages marked V86_LocUMBPg for the UMB
; USES:
;	FLAGS, EAX, EDX
;
BeginProc SetBaseFreeUMBInfo

IFDEF DEBUG
	cmp	[FreeUMBBaseCnt],MAXBASEFREEUMBS
	jb	short SBUMBD10
	debug_out "MAXBASEFREEUMBS exceeded SetBaseFreeUMBInfo"
SBUMBD10:
	cmp	eax,0000FFFFh
	ja	short SBUMBD20
	cmp	eax,0000A000h
	jae	short SBUMBD30
SBUMBD20:
	debug_out "Starting para #EAX is odd value SetBaseFreeUMBInfo"
SBUMBD30:
	push	edx
	add	edx,eax
	dec	edx
	cmp	edx,0000FFFFh
	ja	short SBUMBD40
	cmp	edx,0000A000h
	ja	short SBUMBD50
SBUMBD40:
	debug_out "Ending para #EDX is odd value SetBaseFreeUMBInfo"
SBUMBD50:
	pop	edx
ENDIF
	cmp	[FreeUMBBaseCnt],MAXBASEFREEUMBS
	jae	short SBUMBIInvUMB
    ;
    ; Round EAX up to page boundary. Adjust Size by round.
    ;
	push	eax			; Save true start of UMB
	push	ecx
	mov	ecx,eax
	add	eax,(4096 / 16) - 1
	shr	eax,8
	shl	eax,8
	and	ecx,000000FFh
	sub	ecx,100h
	neg	ecx
	sub	edx,ecx
	pop	ecx
	jbe	short SBUMBIInvUMBP
	cmp	edx,100h		; 100h paras in 4K
	jb	short SBUMBIInvUMBP
    ;
    ; Round EDX down to a multiple of 100h (4k)
    ;
	and	edx,0FFFFFF00h
    ;
    ; EAX   = useable (page aligned) start of UMB
    ; EDX   = useable (page granular) size of UMB
    ; (TOS) = true start of UMB
    ;
	mov	[edi.UMBBase_StrtSeg],ax
	mov	[edi.UMBBase_Size],dx
	pop	eax
	mov	[edi.UMBBase_TrueStrtSeg],ax
	inc	[FreeUMBBaseCnt]
    ;
    ; Mark the approp pages in VMPagesArr as V86_LocUMBPg
    ;
	shr	edx,8				; Number of pages to mark
	movzx	eax,[edi.UMBBase_StrtSeg]
	shr	eax,8				; Start page
	push	edx

	GlobalPageToVMPPtr eax,edx

	pop	edx
SBUMBIMarkLp:
	setflag [eax.V86_Flags],V86_LocUMBPg
	add	eax,SIZE VM_Page_Struc
	dec	edx
	jnz	short SBUMBIMarkLp
	add	edi,SIZE UMBBase_Hand
	clc
SBUMBIDone:
	ret

SBUMBIInvUMBP:
	pop	eax
SBUMBIInvUMB:
	stc
	jmp	short SBUMBIDone

EndProc SetBaseFreeUMBInfo


;**
;
; V86MMGR_XMS_Temp_Hook - Temp "hook" into resident XMS driver
;
;    This hook allows us to avoid init order dependancies. If we hit
;	this break point it means we must initialize the V86MMGR
;	NOW. Some other device which is inited before V86MMGR has
;	caused some XMS activity which means we need to INIT the
;	EMS and XMS drivers NOW instead of in the normal init order.
;
; ENTRY:
;	EBX = SYS VM Handle
;	EBP = Client ptr for EBX
;
; EXIT:
;	None
;
; USES:
;	FLAGS,EAX
;
BeginProc V86MMGR_XMS_Temp_Hook

    ;
    ; MoveBlock we will ignore unless under Paging Import, it is the primary
    ;	func used by XMS drivers such as RAMDRIVE and SMARTDRV. We do not
    ;	want to trip the device init on this call. This hook is only in
    ;	between Crit_Init and Device_Init, during this time the INT 15
    ;	move block calls done by the resident XMS driver are fine. A
    ;	little bit slower, but big deal.
    ;
    ;	If under Paging Import 1.10, and got XMS handle info
    ;	(xMS_Imprt_Cnt != 0), must hook MoveBlock out because we aren't
    ;	supposed to let any calls through to resident XMS in this case.
    ;
	cmp	[ebp.client_AH],0Bh
	je	short AdjCallThrough
THookTrip:
IFDEF DEBUG
	cmp	[V86_Inited],0
	je	short THD10
	debug_out "V86_Inited state error V86MMGR_XMS_Temp_Hook"
THD10:
ENDIF
	inc	[V86_Inited]		; Set to 1
	pushad

	call	V86MMGR_Device_Init

	popad
	jc	NoXMS
THookDone:
	ret

AdjCallThrough:
	cmp	[xMS_Imprt_Cnt],0
	jne	short THookTrip
	cmp	[Broken_XMS_Hook],0
	jne	short FarJmpAdj
	mov	eax,[ResidentXMSHookIncr]
	add	[ebp.client_IP],ax	; Adjust IP to target of jump
					; WE HAVE VALIDATED THE FORM OF THE
					; CODE HERE ABOVE.
	jmp	short THookDone

FarJmpAdj:
	mov	eax,[ResidentXMSCallCSIP]
	mov	[ebp.client_IP],ax	; Adjust IP to target of far jump
	shr	eax,16
	mov	[ebp.client_CS],ax	; Adjust CS to target of far jump
	jmp	short THookDone

EndProc V86MMGR_XMS_Temp_Hook

BeginDoc
;******************************************************************************
;
;   V86MMGR_SetLocalA20  (Initialization only)
;
;   V86MMGR VERSION must be >= 3.10
;
;   DESCRIPTION:
;	Normally, when there is a GLOBAL HMA user, the A20 state associated
;	with the HMA is also GLOBAL. Changing A20 in a VM changes it in all
;	VMs simultaniously. Some GLOBAL A20 users (such as DOS 5.0) desire
;	that the A20 state be LOCAL even though the HMA is GLOBAL. This
;	service changes the default GLOBAL behavior of A20 to LOCAL if the
;	HMA is GLOBAL. Note that this service has NO EFFECT if the HMA is
;	not GLOBAL.
;
;	The V86MMGR device does a V86 INT 2F device broadcast which also
;	can set this state. This service is effectively a DUP of that
;	broadcast service which can be called by a VxD to set the same
;	thing. It is not an error if the state is set redundantly via
;	both methods.
;
;   ENTRY:
;	NONE
;
;   EXIT:
;	NONE
;
;   USES:
;	FLAGS
;
;==============================================================================
EndDoc

BeginProc V86MMGR_SetLocalA20, SERVICE

	bts	[GlobalV86MFlags],Local_HMAA20Bit
IFDEF DEBUG
	jnc	short SLA2010
	trace_out "Setting Local_HMAA20 Flag which is already set, V86MMGR_SetLocalA20"
SLA2010:
ENDIF
	ret

EndProc V86MMGR_SetLocalA20

BeginDoc
;******************************************************************************
;
;   V86MMGR_NoUMBInitCalls (Initialization only)
;
;   V86MMGR VERSION must be >= 3.10
;
;   DESCRIPTION:
;	This service is needed for support of old 5.X versions of QEMM.
;	These 5.x QEMM guys get very confused if we make XMS UMB calls
;	to them, 3.00 did not make these calls during init. To auto
;	support these old QEMM versions, we need a service which allows
;	the XMSUMBINITCALLS=FALSE SYSTEM.INI setting to be made.
;
;	NOTE: BE VERY CAREFUL, this service is called by the VMM before
;	      SYS_Critical_Init is done.
;
;   ENTRY:
;	NONE
;
;   EXIT:
;	NONE
;
;   USES:
;	None
;
;==============================================================================
EndDoc

BeginProc V86MMGR_NoUMBInitCalls, SERVICE

	mov	[ServNoUMBInitCalls],1
	ret

EndProc V86MMGR_NoUMBInitCalls

VxD_ICODE_ENDS

	END
