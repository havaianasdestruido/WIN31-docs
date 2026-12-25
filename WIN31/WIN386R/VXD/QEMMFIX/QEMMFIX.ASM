PAGE 58,132

TITLE QEMM Device Instance Fixer - For Windows 3.10

;******************************************************************************
;
;   Author:	Larry Mayer @ QuerterDeck and ARR @ Microsoft
;------------------------------------------------------------------------------
;
;   (C) Copyright MICROSOFT Corp., 1991,1992
;   (C) Copyright Quarterdeck Office Systems, 1991,1992
;
;   Title:	QEMMFIX - Fix device for QEMM on 3.10
;
;		QEMM uses a "low stub device" architecture to "load high"
;		DOS device drivers. If we leave DOSMGR_InstanceDevice as
;		is, it will instance the low stub device instead of the
;		true device at the "load high" location. For QEMM
;		versions 5.10-5.13 on WIN386 3.00, this device instance
;		operation is performed by the 1.00 LoadHi VxD, but on
;		WIN386 3.10, the LoadHi VxD isn't loaded, or its device
;		instance hook is disabled. This device puts this needed
;		functionality in place for these old versions of QEMM.
;
;		TAKE NOTE that this device is NOT loaded via a device
;		line in SYSTEM.INI. This device, "*QemmFix", is loaded
;		by code inside the WIN386 loader when a 5.10-5.13 version
;		of QEMM is detected at load time. This device is not
;		needed for QEMM version >= 6.00 as these newer versions
;		of QEMM use the new version 2.00 LoadHi VxD.
;
;   Version:	1.00
;
;   Date:	20-Jul-1990
;
;   Author:	Larry Mayer @ Quarterdeck and ARR @ Microsoft
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;    02-20-1991 ARR Original with help from Quarterdeck
;    09-10-1991 ARR Update/CleanUp for autoloading via WIN386 loader
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE DOSMGR.Inc
	INCLUDE Debug.Inc
	INCLUDE opttest.Inc
	include sysvar.asm
	.LIST

	Create_QEMMFIX_Service_Table EQU TRUE


;******************************************************************************
;		   E Q U A T E S
;******************************************************************************

		;----------------------------------------------;
		; structure of a device header		       ;
		;----------------------------------------------;

SYSDEV	STRUC
SDEVNEXT	DD	?	;Pointer to next device header
SDEVATT 	DW	?	;Attributes of the device
SDEVSTRAT	DW	?	;Strategy entry point
SDEVINT 	DW	?	;Interrupt entry point
SDEVNAME	DB	8 DUP (?) ;Name of device (only first byte used for block)
SDEVHIGHDEV	DD	?	; Only present if loaded by LOADHI.SYS
SYSDEV	ENDS

CHAR_DEV	equ	8000h		;character device

		;----------------------------------------------;
		; structure of an arena header.		       ;
		;----------------------------------------------;

ArenaHeader STRUC
ArenaType	DB	?	;type of arena
ArenaOwner	DW	?	;owner of the arena
ArenaSize	DW	?	;size of arena in para
ArenaUnused	DB	3 DUP (?) ;unused
ArenaName	DB	8 DUP (?) ;name of owner
ArenaHeader ENDS

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************


Declare_Virtual_Device QEMMFix, 1, 0, QEMMFix_Control, Undefined_Device_ID, VMM_Init_Order

;******************************************************************************
;		   I N I T I A L I Z A T I O N	 D A T A
;******************************************************************************

VxD_IDATA_SEG

; define a copyright string

;;;;
;;;; Since this device is now bound up inside WIN386.EXE, we do not need
;;;;   or want these copyright strings anymore.
;;;;
;;;;MS_CopyRight	    db	    '(C) Copyright MICROSOFT Corp., 1991,1992',0
;;;;QD_CopyRight	    db	    '(C) Copyright Quarterdeck Office Systems, 1991,1992',0

; define strings for 'LOCAL=' and 'GLOBAL=' section names in [386Enhanced]
; section of SYSTEM.INI. 

LH_DevNameBuf		db	8 dup (?);for storing device name
;;;;LH_Local_String	    db	    'LOCAL',0
LH_Global_String	db	'GLOBAL',0

    ALIGN 4

DevHeadCSIP		dd	0
Prev_GPS_Pointer	dd	0

VxD_IDATA_ENDS

;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VxD_DATA_SEG

GlobalDeviceList	dd	0	;list handle for GLOBAL= List
InstanceDataList	dd	0	;list handle for inst data for devices

			public ActualDOSMGRInstanceDev	

ActualDOSMGRInstanceDev	dd	?	;original DOSMGR_InstanceDevice

VxD_DATA_ENDS



;******************************************************************************
;	      R E A L	M O D E   I N I T I A L I Z A T I O N
;******************************************************************************

VxD_REAL_INIT_SEG

;******************************************************************************
;
;   QEMMFix_Real_Mode_Init
;
;   DESCRIPTION:
;
;	The VxD will not load if VMM version is < 3.10
;	This VXD is loaded by the loader ONLY if QEMM version 5.10-5.13 is
;	    installed
;
;   ENTRY:
;	CS, DS = Real mode segment
;	AX = VMM version (AH=Major, AL=Minor)
;	BX = Flags
;
;   EXIT:
;	BX = Null pointer (no pages to exclude)
;	SI = Null pointer (no instance data)
;	EDX = Reference data to pass to protected mode portion of VxD
;
;   USES:
;	AX, BX, DX, SI, Flags
;
;==============================================================================

BeginProc QEMMFix_Real_Mode_Init

	cmp	ax,030Ah
	jb	short QFAboLd
	mov	ax, Device_Load_OK
LH_RMI_Exit:
	xor	bx,bx				;no pages to exclude
	xor	si,si				;no instance data
	xor	edx,edx 			;Ref data 0
	ret

QFAboLd:
	mov	ax, Abort_Device_Load + No_Fail_Message
	jmp	SHORT LH_RMI_Exit

EndProc QEMMFix_Real_Mode_Init

VxD_REAL_INIT_ENDS

;******************************************************************************
;	       D E V I C E   C O N T R O L   P R O C E D U R E
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   QEMMFix_Control
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Control call ID
;
;   EXIT:
;	If carry clear then
;	    Successful
;	else
;	    Control call failed
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc QEMMFix_Control,PUBLIC

	Control_Dispatch Sys_Critical_Init, QEMMFix_Sys_Critical_Init
	Control_Dispatch Device_Init, QEMMFix_Device_Init
	Control_Dispatch SYS_VM_Init, <SHORT QEMMFix_Sys_VM_Init>
	clc					; Ignore other control calls
	ret

EndProc QEMMFix_Control

VxD_CODE_ENDS


;******************************************************************************
;		    I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_ICODE_SEG

;----------------------------------------------------------------------------
; QEMMFix_Sys_Critical_Init:
;
; Entry:
;	 EDX  - Device reference data (NOT USED)
;	 EBX  - SYS VM handle
;	 EBP  - Client register frame for SYS VM
;
; Action:
;	 . Hooks relevant DOSMGR service that this device must
;	   monitor.
;
; Exit:
;
; Uses:  ALL but SEGS,EBP,EBX
;
;----------------------------------------------------------------------------

BeginProc QEMMFix_Sys_Critical_Init,PUBLIC

	mov	eax,LF_Use_Heap
	mov	ecx,8			;for device names
	VMMcall	List_Create		
IFDEF	DEBUG
	jnc	SHORT @f		;successful
	debug_out "QEMMFix:List_Create failed 1"
@@:
ENDIF
	jc	short LHSCI_Fail
	mov	GlobalDeviceList,esi	;for global= device list

	mov	eax,LF_Use_Heap
	mov	ecx,SIZE InstDataStruc	;size of 'AddInstanceItem' datastruct
	VMMcall	List_Create		
IFDEF	DEBUG
	jnc	SHORT @f		;successful
	debug_out "QEMMFix:List_Create failed 2"
@@:
ENDIF
	jc	short LHSCI_Fail
	mov	InstanceDataList,esi	;for instancing devices
    ;
    ; Hook the DOSMGR_Instance_Device service
    ;
	mov	eax,DOSMGR_Instance_Device
	mov	esi,OFFSET32 QEMMFix_Instance_Device
	VMMcall	Hook_Device_Service

IFDEF	DEBUG
	jnc	SHORT @f		;successful
	debug_out "QEMMFix: Hook_Device_Service fails to hook DOSMGR_Instance_Device"
@@:
ENDIF
	jc	short LHSCI_Fail	;fatal error
	mov	[ActualDOSMGRInstanceDev],esi
	clc
	ret

LHSCI_Fail:
    ;
    ; Low memory is the only reason any of this should fail.
    ;
	VMMCall Fatal_Memory_Error

EndProc QEMMFix_Sys_Critical_Init

;----------------------------------------------------------------------------
; QEMMFix_Device_Init:
;
;   DESCRIPTION:
;
;	The routine then builds up a list of all 'GLOBAL=' devices that are
;	specified in the [386Enhanced] section of system.ini.
;
;	It then scans [386Enhanced] section of SYSTEM.INI for 'LOCAL='
;	devices and finds out whether they are LoadHi devices or not. If they
;	are, then DOSMGR_Instance_Device is called. Of course this call will
;	be intercepted by the hook in this device and will not be chained on.
;	This routine will do nothing for devices that are not loaded high.
;
;   ENTRY:
;	EBX = SYS VM Handle								      ;
;	EDX = Device reference data								      ;
;
;   EXIT:
;	Carry set if error, else carry clear								      ;
;
;   USES:
;	ALL but SEGS
;----------------------------------------------------------------------------

BeginProc QEMMFix_Device_Init,PUBLIC

    ;
    ; Process the "GLOBAL=" SYSTEM.INI strings to build a list of the
    ;	GLOBAL devices.
    ;
	mov	edi,offset32 LH_Global_String
	xor	esi, esi		;read [386ENH] section
	xor	edx,edx			;no default
	VMMCall Get_Profile_String	;Get first occurance
	mov	[Prev_GPS_Pointer],edx	;save return value
	jc	short LHDI_GlobalDone	;Not found
	jmp	short LHDI_DoGlobal

LHDI_NextGlobal:
    ;
    ; get the next occurrence of 'GLOBAL='
    ;
	xor	esi, esi		;read [386ENH] section
	mov	edx,[Prev_GPS_Pointer]	;get last pointer
	mov	edi,offset32 LH_Global_String
	VMMCall Get_Next_Profile_String ;Get next occurance
	mov	[Prev_GPS_Pointer],edx	;save return value
	jc	short LHDI_GlobalDone

LHDI_DoGlobal:
    ;
    ; allocate a new node for this. This list is not LF_Alloc_Error
    ;	so if the alloc fails, the list service will blow the system.
    ;
	mov	esi,GlobalDeviceList	;get the handle
	VMMcall	List_Allocate		;allocate a new node
	VMMcall	List_Attach		;attach node to the list
	mov	edi,eax			;get a pointer to the new node.

	mov	esi,edx			;get a pointer to the name
	mov	ecx,8			;Max length of device names
	cld

LHDI_CopyName:
    ;
    ; copy the device name over to the new node. Pad it with spaces if name is
    ; less than 8 characters.
    ;
	lodsb
	or	al,al
	jz	short LHDI_PadSpace
	stosb
	loop	SHORT LHDI_CopyName
	jmp	short LHDI_NextGlobal

LHDI_PadSpace:

	mov	al,20h			;space pad next of the name
	rep	stosb
	jmp	short LHDI_NextGlobal

LHDI_GlobalDone:
;;;;
;;;; This is not needed because the DOSMGR does it, which makes doing it
;;;; again redundant, and DOSMGR will just call us via the
;;;; QEMMFix_Instance_Device hook
;;;;
;;;;	;
;;;;	; Process the 'LOCAL=' devices. For each such device find out if the device
;;;;	; is loaded high, if it is then instance it.
;;;;	;
;;;;	    mov     edi,offset32 LH_Local_String
;;;;	    xor     esi, esi		    ;search [386ENH] section
;;;;	    xor     edx,edx		    ;no default
;;;;	    VMMCall Get_Profile_String	    ;Get first occurance
;;;;	    mov     [Prev_GPS_Pointer],edx  ;save return value
;;;;	    jc	    short LHDI_LocalDone    ;Not found
;;;;	    jmp     short LHDI_DoLocal
;;;;
;;;;LHDI_NextLocal:
;;;;
;;;;	    xor     esi, esi		    ;read [386ENH] section
;;;;	    mov     edx,[Prev_GPS_Pointer]  ;get last pointer
;;;;	    mov     edi,offset32 LH_Local_String
;;;;	    VMMCall Get_Next_Profile_String ; Get next occurance
;;;;	    mov     [Prev_GPS_Pointer],edx  ;save return value
;;;;	    jc	    short LHDI_LocalDone
;;;;
;;;;LHDI_DoLocal:
;;;;	;
;;;;	; prepare a space padded copy of the name in a temporary buffer.
;;;;	;
;;;;	    mov     edi,offset32 LH_DevNameBuf
;;;;	    mov     eax,20202020h
;;;;	    mov     dword ptr [edi],eax
;;;;	    mov     dword ptr [edi+4],eax
;;;;	    mov     esi,edx
;;;;	    mov     ecx,8		    ; Max length of device names
;;;;
;;;;LHDI_CopyLocalName:
;;;;
;;;;	    cld
;;;;	    lodsb
;;;;	    or	    al,al
;;;;	    jz	    short LHDI_TestDev
;;;;	    stosb
;;;;	    loop    LHDI_CopyLocalName
;;;;
;;;;LHDI_TestDev:
;;;;
;;;;	    mov     esi,offset32 LH_DevNameBuf
;;;;	;
;;;;	; find out if this is in the Global Device List or not.
;;;;	;
;;;;	    call    QEMMFix_IsDeviceGlobal
;;;;	    jc	    SHORT LHDI_NextLocal    ;yes, search for the next one.
;;;;	;
;;;;	; find out if the device is a LoadHi device.
;;;;	;
;;;;	    call    GetDevHead
;;;;	    call    Check_QEMM_Loadhi_Device
;;;;	    jc	    SHORT LHDI_NextLocal    ;no, search for the next one.
;;;;	;
;;;;	; instance the device
;;;;	;
;;;;	    call    QEMMFix_Instance_From_EDX_Size_EAX
;;;;	    jmp     SHORT LHDI_NextLocal    ;carry on search
;;;;
;;;;LHDI_LocalDone:
LHDI_Ret:
	 clc
	 ret

EndProc QEMMFix_Device_Init

;----------------------------------------------------------------------------
; GetDevHead:
;
;   DESCRIPTION:
;	Get the CS:IP of the DOS device list head
;
;   ENTRY:
;	None
;
;   EXIT:
;	EDI - CS:IP of DOS device list.
;
;   USES:
;	FLAGS,EDI
;
;----------------------------------------------------------------------------

BeginProc GetDevHead

	push	ebx
	mov	edi,[DevHeadCSIP]
	or	edi,edi
	jnz	short GetDHeadDn

	Push_Client_State

	VMMCall Begin_Nest_Exec

	VMMCall Get_Cur_VM_Handle

	mov	edi,[ebx.CB_Client_Pointer]
	mov	[edi.client_AX],5200h
	mov	eax,21h
	VMMCall Exec_Int		    ; ES:BX = ptr to SysInitVars struc

	movzx	ebx,[edi.client_ES]
	shl	ebx,4
	movzx	edi,[edi.client_BX]
	add	edi,ebx
	mov	edi, [edi.SYSI_DEV]
	mov	[DevHeadCSIP],edi

	VMMCall End_Nest_Exec

	Pop_Client_State

GetDHeadDn:
	pop	ebx
	ret

EndProc GetDevHead

;----------------------------------------------------------------------------
; Is_Target_Device:
;
;   DESCRIPTION:
;	Sees if the given device matches the given device name.
;
;   ENTRY:
;	ESI -> 8 character device name string
;	    THIS STRING MUST EXACTLY MATCH THE NAME AS IT WILL BE FOUND
;	    IN THE DEVICE HEADER IN LOW MEMORY!!!!!!!
;	    No case conversion is performed (name in dev hdr is upper case)
;	    Length is 8 (name must be space padded as DOS device names are)
;	    NO ':'s!! There is no ':' in the name in the device header.
;	EDI - CS:IP real mode address to a device header IN LOW OR HIGH MEMORY.
;
;   EXIT:
;	Carry clear if the names match; else carry set.
;	EDI - 32-bit offset of incoming EDI.
;
;   USES:
;	FLAGS,EDI
;
;----------------------------------------------------------------------------

BeginProc Is_Target_Device

	push	ecx
	movzx	ecx,di
	shr	edi,16
	shl	edi,4
	add	edi,ecx 		; edi is lin addr of device
	testmem [edi.SDEVATT], CHAR_DEV ;deal with character devices only
	jz	short ITD_Not_Target	;Skip non character devices
	push	esi
	push	edi			;save pointers
	lea	edi,[edi.SDEVNAME]	;start of this device's name
	mov	ecx,8
	cld
	repe	cmpsb			;check to see if it matches
	pop	edi
	pop	esi			;restore pointers
	je	short ITD_End		;jump with CY clear if match
ITD_Not_Target:
	stc
ITD_End:
	pop	ecx
	ret

EndProc Is_Target_Device

;----------------------------------------------------------------------------
; Check_QEMM_Loadhi_Device:
;
;   DESCRIPTION:
;	Tries to get the starting address and size of a device which has
;	a separate stub due to being loaded by QEMM's LOADHI.SYS.
;
;   ENTRY:
;	ESI -> 8 character device name string
;	    THIS STRING MUST EXACTLY MATCH THE NAME AS IT WILL BE FOUND
;	    IN THE DEVICE HEADER IN LOW MEMORY!!!!!!!
;	    No case conversion is performed (name in dev hdr is upper case)
;	    Length is 8 (name must be space padded as DOS device names are)
;	    NO ':'s!! There is no ':' in the name in the device header.
;	EDI - CS:IP real mode address to first device header.
;
;   EXIT:
;	Carry clear if the device is loaded high and was loaded from
;	config.sys.  In this case:
;
;	       EDX - Start of the device part that has to be instanced.
;	       EAX - Length of the portion in bytes.
;
;	Carry set if:
;	       o Device cannot be found in the device header chain
;	       o Device not loaded high
;	       o Device is not a character device.
;
;   USES:
;	FLAGS,EDI
;
;----------------------------------------------------------------------------

BeginProc Check_QEMM_Loadhi_Device

; Search the device header list for a match for this device name 

	push	edi
ChkDev:
	cmp	di,0FFFFh		;End of Device list?
	je	short DevExit		;Y: Done with device list
	call	Is_Target_Device
	jnc	short FoundDev		;correct device
NextDev:
	mov	edi,[edi.SDEVNEXT]	;pointer to next device
	jmp	short ChkDev		;continue searching

FoundDev:
; EDI has a pointer to the device, check to see if this is LOADHI.SYS
	mov	eax,[edi.SDEVHIGHDEV]
	cmp	eax,edi
	je	short DevExit
	mov	edi,eax			;Save pointer to high driver
	call	Is_Target_Device
	jc	short DevExit
; check to see if the device has a valid arena header
	shr	eax,16			; Get beginning segment of driver
	mov	edx,eax
	dec	eax
	shl	eax,4
	cmp	[eax.ArenaType],'M'
	je	short DevValidBlock
	cmp	[eax.ArenaType],'Z'
	jne	short DevExit
DevValidBlock:
	cmp	dx,[eax.ArenaOwner]	;correct owner ?
	jnz	short DevExit	   	;cannot deal with this
; return with a pointer to the start of the device in EDX and a size in 
; EAX and carry clear.
	movzx	eax,[eax.ArenaSize]	;get size in paragraphs
	shl	eax,4			;convert to size in bytes
	shl	edx,4			;start of the device

	clc				;indicate success
	jmp	short DevDone

DevExit:
	stc				;device not found or not in UMB area
DevDone:
	pop	edi
	ret

EndProc Check_QEMM_Loadhi_Device


;----------------------------------------------------------------------------
; QEMMFix_Instance_Device
;
;   DESCRIPTION:
;	Instance the indicated INSTALLED DOS device driver only if it is
;	a QEMM loaded high driver, else pass it on to the original handler
;	DOSMGR_Instance_Device.
;
;	This service is only valid at Init_Complete device call time.
;
;   ENTRY:
;	ESI -> 8 character device name string
;	    THIS STRING MUST EXACTLY MATCH THE NAME AS IT WILL BE FOUND
;	    IN THE DEVICE HEADER IN LOW MEMORY!!!!!!!
;	    No case conversion is performed (name in dev hdr is upper case)
;	    Length is 8 (name must be space padded as DOS device names are)
;	    NO ':'s!! There is no ':' in the name in the device header.
;
;   EXIT:
;	Carry set if device could not be instanced
;	    o No device with this name in device list
;	    o User has overidden call with "GLOBAL=" in system.ini
;	    o The device does not have an arena associated with it.
;	Carry clear
;	    device instanced
;
;   USES:
;	FLAGS
;
;   NOTES:
;	This call applies only to INSTALLED character devices (device
;	    segment != 70h). It cannot instance devices that are in the DOS
;	    RAM BIOS because there is no way to deliniate their start and
;	    end addresses. It is the job of the DOS instancing to correctly
;	    instance things related to character devices in the DOS RAM BIOS.
;
;	This call instances the ENTIRE device. It cannot differentiate code
;	    and data.
;
;	This service is available at Init_Complete time only.
;	    o Service cannot work until DOSMGR_Device_Init is complete.
;	    o Service is in ICODE segment so it becomes invalid after
;		Init_Complete.
;	    o Calls to _AddInstanceItem are invalid after Init_Complete.
;
;	WARNING!! DO NOT USE THIS SERVICE TO INSTANCE DEVICES ADDED WITH THE
;	    DOSMGR_Add_Device SERVICE!!!!! This will not work properly. If
;	    you need to instance one of these devices you must call
;	    _AddInstanceItem yourself on it, or use the GVDAInstance flag
;	    on your _Allocate_Global_V86_Data_Area call.
;
;----------------------------------------------------------------------------

BeginProc QEMMFix_Instance_Device,PUBLIC

	pushad
    ;
    ; find out if the device is in the global device list. If it is then we
    ; will not try to instance this device. We could actually end this call
    ; in this routine, but for the time being we will chain it on to DOSMGR.
    ;
	call	QEMMFix_IsDeviceGlobal	;is it declared to be a global device?
	jc	SHORT LHID_Chain_On	;yes, chain call on.
    ;
    ; find out if the device is loaded high and if so, get its address and
    ; length.
    ;
	call	GetDevHead
	call	Check_QEMM_Loadhi_Device
	jc	SHORT LHID_Chain_On	;don't know about this, chain call on.
    ;
    ; instance the device
    ;
	call	QEMMFix_Instance_From_EDX_Size_EAX
	popad
	clc				;device has been instanced
	ret

LHID_Chain_On:
    ;
    ; chain this call to DOSMGR_Instance_Device and let it deal with it in what
    ; ever way it want's to.
    ;
	popad
	jmp	[ActualDOSMGRInstanceDev]

EndProc QEMMFix_Instance_Device

;----------------------------------------------------------------------------;
; QEMMFix_Instance_From_EDX_Size_EAX:					     ;
;									     ;
;   DESCRIPTION:						             ;
;	Instances a particular device whose starting address and location    ;
;	are passed in.							     ;
;  									     ;
;   ENTRY:								     ;
;	EDX -  Start of the device.				             ;
;	EAX -  Length of the device.					     ;
;									     ;
;   EXIT:								     ;
;	NONE.								     ;
;									     ;
;   USES:								     ;
;	Flags.							             ;
;----------------------------------------------------------------------------;

BeginProc QEMMFix_Instance_From_EDX_Size_EAX,PUBLIC

	pushad				;save all registers
    ;
    ; EDX has the start of the instance data and EAX has it's size in bytes.
    ; Allocate an item for the add_instance_item call and fill in the
    ; information.
    ; This list is not LF_Alloc_Error so if the alloc fails, the list
    ; service will blow the system.
    ;
	mov	edi,eax			;size of device
	mov	esi,InstanceDataList	;get the handle for the list
	VMMcall	List_Allocate		;get a new list
	VMMcall	List_Attach		;attach the list on
    ;
    ; fill in the information for this node
    ;
	mov	[eax.InstLinkF],0	;initialize
	mov	[eax.InstLinkB],0	;initialize
	mov	[eax.InstLinAddr],edx	;save linear address of device
	mov	[eax.InstSize],edi	;size in bytes of the device
	mov	[eax.InstType],ALWAYS_Field
    ;
    ; call service to instance the data. If VMM version is < 3.10 this will
    ;	go to our hook, else it will go to the real service in the VMM.
    ;
	VMMcall	_AddInstanceItem,<eax,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short IDAD10
	debug_out "_AddInstanceItem failed, LoadHi_Instance_From_EDX_Size_EAX"
IDAD10:
ENDIF
	popad				;restore all registers
	ret

EndProc QEMMFix_Instance_From_EDX_Size_EAX

;----------------------------------------------------------------------------
; QEMMFix_IsDeviceGlobal:
;
;   DESCRIPTION:
;	Finds out if a passed in device name is in the Global device list
;	or not.
;
;   ENTRY:
;	ESI -  pointer to device name.
;
;   EXIT:
;	CARRY SET: if match obtained in global list.
;	CARRY CLEAR: otherwise.
;
;   USES:
;	EAX, Flags.
;----------------------------------------------------------------------------

BeginProc QEMMFix_IsDeviceGlobal,PUBLIC

	push	esi
	push	edi
	push	ecx
	mov	edi,esi			;get the name pointer
    ;
    ; get a pointer to the first node in the Global device list.
    ;
	mov	esi,GlobalDeviceList	;get the list handle
	VMMcall	List_Get_First		;get a pointer to the first node.
	jz	SHORT LHIDG_No_Match 	;empty list, no match found

LHIDG_Match_Name:

	mov	esi,eax			;get a pointer to the node
	cld
	mov	ecx,8			;8 characters to match for
	repe	cmpsb			;do the names match ?
	jz	SHORT LHIDG_Match_Found	;match obtained
    ;
    ; get to the next node.
    ;
	mov	esi,GlobalDeviceList	;get the list handle
	VMMcall	List_Get_Next		;get a pointer to the first node.
	jnz	SHORT LHIDG_Match_Name	;continue to match

LHIDG_No_Match:

	clc				;not in global list
	jmp	SHORT LHIDG_Ret

LHIDG_Match_Found:
	stc				;device is in global list

LHIDG_Ret:
	pop	ecx
	pop	edi
	pop	esi			;restore thrashed registers
	ret

EndProc QEMMFix_IsDeviceGlobal

VxD_ICODE_ENDS


VxD_CODE_SEG

;----------------------------------------------------------------------------
;
; LoadHi_Sys_VM_Init:
;
;   DESCRIPTION:
;	Rreleases all the list memory that was used in the initialization
;	phase.
;
;   ENTRY:
;	EBX = SYS VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	None
;
;----------------------------------------------------------------------------

BeginProc QEMMFix_Sys_VM_Init,PUBLIC

    ;
    ; release all initialization list memories.
    ;
	mov	esi,[GlobalDeviceList]	;list used to store 'GLOBAL=' devices
	or	esi,esi
	jz	short SkipList1
	VMMcall	List_Destroy
SkipList1:
	mov	esi,[InstanceDataList]	;list used to allocate instance data
	or	esi,esi
	jz	short SkipList2
	VMMcall	List_Destroy
SkipList2:
	clc				;call successful
	ret

EndProc QEMMFix_Sys_VM_Init

VxD_CODE_ENDS

	END QEMMFix_Real_Mode_Init
