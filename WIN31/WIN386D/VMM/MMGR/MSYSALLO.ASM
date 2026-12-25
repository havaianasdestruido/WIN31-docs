	TITLE	Win386 System structure and area initialization
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MSYSALLO.ASM - System structure allocation
;
;   Version:  0.00
;
;   Date:     7/7/88
;
;   Author:   ARR
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   07/20/88  0.00
;
.lfcond 				; list false conditionals
.386p

	public	TestSetBitArray

	include VMMSYS.inc
	include opttest.inc
	include debug.inc
	include pagemmgr.inc
	include sysallo.inc

NORM_VID_START_PG	EQU	0A0h
NORM_ROM_START_PG	EQU	0C0h

IFDEF DEBUG
	public	AGVDAllocInstanceStruc
ENDIF

VMM_DATA_SEG

Extrn VMCBSize:dword		; Number of pages for a VM Control block
Extrn First_VM_Page:dword	; page # for VM's first "free" linear page
Extrn Last_VM_Page:dword	; page # for VM's last "free" linear page
Extrn MMGR_InitComplete:byte	; Set to NZ when INIT pages released

Extrn PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn SzPhysToFTE:dword 	; Size of PhysToFTEMapPtr array
Extrn PageFTE_Base:dword	; Linear address of PageFTE array
Extrn EndFTEs:dword		; Linear address of end of PageFTE array
Extrn PageMgrMapBase:dword	; Linear address of Map region
Extrn PageMgrMapPTEOff:dword	; Linear address of start of PTE for map region
Extrn PageMgrMapPTESz:dword	; Size of map region in 4k pages
Extrn NulPageHandle:dword	; Nul page handle
Extrn MMgrInited:byte
Extrn LDT_Selector:dword	; LDT selector of LDT
Extrn SzPageFTE:dword		; Variable that contains SIZE PageFTE
Extrn MMGR_MinPgPage:dword	; Min pageable v86 page

public	DevVMPages

ALIGN 4

;
; First selctor in the LDT (after resrved for specific)
;
		public StartLDTSel
StartLDTSel	dd	RES_SPEC_LDT_SELS * (SIZE GLDT_ENT)

;
; Handle of GDT. This is initially 0 (using GDT set up by loader)
;
MMGR_GDT_Handle dd	0

IFDEF DEBUG
	public	V86PgOwns
V86PgOwns	dd	NOWRAP_MAX_V86_PAGE DUP (0)
ENDIF

;
; Array of page info for _Assign_Device_V86_Pages
;
DevVMPages	db	((SIZE Dev_VM_Page_Struc) * NOWRAP_MAX_V86_PAGE) DUP (0)

;
; Bit array of owned pages for GLOBAL pages. CB_DevVMBitArr in control
;   block is initialized with this
;
	public	Global_DevVMBitArr

Global_DevVMBitArr  db	(SIZE CB_DevVMBitArr) DUP (0)

VMM_DATA_ENDS

VMM_IDATA_SEG

Extrn	VMCBEndOff:dword	; Offset of current CB end
Extrn	VM1CBHand:dword 	; Handle of VM1 CB
Extrn	VM1BaseMapLPage:dword	; End of VM1 base mapping
Extrn	Ring0V86MapBase:dword	; This is used as a Device_Init flag

ALIGN 4

IFDEF DEBUG
	public	InstAGVDAHArray,InstAGVDAHpCurrLoc,InstAGVDAHpLimit
ENDIF
	public	TempAreaLockCnt

InstAGVDAHpCurrLoc	dd	0
InstAGVDAHpLimit	dd	0
InstAGVDAHArray 	dd	MaxAGVDAInstH dup (0)
FVMPCurLoc		dd	0	; Lin addr of current end
FVMPCurLim		dd	0	; Lin addr of current end of Allo
TempAreaLockCnt 	dd	0	; Temp area allocated count


	public GVDALowList
GVDALowList	db	((SIZE LowRegion_Struc) * MAXLOWREGIONS) dup (0)

AGVDARoundList	db	((SIZE Rounding_Struc) * MAXROUNDREGIONS) dup (0)

VMM_IDATA_ENDS

VMM_CODE_SEG

Extrn	PutOnFreeSort:near
Extrn	GetSelectorPointer:near

IFDEF DEBUG
Extrn	SchedPageOut:near
ENDIF

;**
;
; TestSetBitArray(flags) - Test, Set, and Clear the bits in a BIT array
;
;
; SPECIAL NOTE!!!! THIS ROUTINE CLEARS THE ARGUMENT OFF THE STACK!!!!!!!!!!!
;   NO ADD ESP AFTER CALLL (done so flags are not effected)
;
; ENTRY:
;	EBX -> Bit array base
;	eax is bit number in array of first bit (0 indexed)
;	ecx is count of bits to test,set,clear starting at eax bit
;
; NOTE: IT IS CALLERS RESPONSIBILITY NOT TO BE AN IDIOT. This routine has
;	no way to check if you have specified bits which are off the end
;	of the array. It will merrily overrun the array and stomp on stuff.
;
; EXIT:
;	If TSBATestSet
;	   Carry Set if some bits clear
;	   Carry clear if all bits set
;	If TSBATestClr
;	   Carry Set if some bits set
;	   Carry clear if all bits clear
;
; NOTE: A bit array is defined in memory as follows:
;
;      |	|	 |11111111|11111111|22222222|22222222|33333333|
; BIT# |76543210|FEDCBA98|76543210|FEDCBA98|76543210|FEDCBA98|76543210|
;      |	|	 |	  |	   |	    |	     |	      |
;      | BYTE 0 | BYTE 1 | BYTE 2 | BYTE 3 | BYTE 4 | BYTE 5 | BYTE 6 |...
;      |	|	 |	  |	   |	    |	     |	      |
;      |     WORD 0	 |	WORD 1	   |	  WORD 2     |	    WORD 3
;      |		 |		   |		     |
;      |	       DWORD 0		   |		   DWORD 1
;
;      ^
;      |
;     EBX
;
; USES:
;	Flags
;
BeginProc TestSetBitArray,PUBLIC

	enter	0,0

TSBAFlag    equ   dword ptr [ebp+8]

;
; SEE BIT DEFINITIONS IN VMMSYS.INC
;
	push	esi
	push	edi
	push	edx
	push	ecx
	push	eax

	mov	edx,eax
	and	eax,01Fh		; MOD 32 for Bit index in DWORD
	shr	edx,5			; / 32 for dword index in Array

IFDEF DEBUG
	mov	esi,TSBAFlag
	testreg esi,(TSBASet+TSBATestSet+TSBATestClr+TSBAClr)
	jz	short TSBA10
	cmp	esi,TSBASet
	jz	short TSBA20
	cmp	esi,TSBATestSet
	jz	short TSBA20
	cmp	esi,TSBATestClr
	jz	short TSBA20
	cmp	esi,TSBAClr
	jz	short TSBA20
TSBA10:
	debug_out "Invalid flags TestSetBitArray #esi"
TSBA20:
	cmp	eax,32
	jb	short TSBA30
	debug_out "Bad bit index >= 32 TestSetBitArray #eax"
TSBA30:
ENDIF
TSBATestNextDW:
	testmem TSBAFlag,TSBATestClr
	jz	short TSBABMask
	bsf	esi,dword ptr [ebx][edx*4]
	jz	short TSBANextDW
TSBABMask:
	xor	esi,esi
	dec	esi
	push	ecx
	sub	ecx,32
	jae	short TSBAWholeTop
	neg	ecx
	shr	esi,cl		; Mask of ecx bits in low bits of esi
TSBAWholeTop:
	pop	ecx
	xchg	al,cl
	shl	esi,cl		; Put 0 in low bits we don't care about
	xchg	al,cl
	testmem TSBAFlag,TSBATestClr
	jnz	short TSBATC1
	testmem TSBAFlag,TSBATestSet
	jnz	short TSBATS1
	testmem TSBAFlag,TSBASet
	jnz	short TSBAS1
TSBAC1:
	not	esi
	and	dword ptr [ebx][edx*4],esi
	jmp	short TSBANextDW

TSBAS1:
	or	dword ptr [ebx][edx*4],esi
	jmp	short TSBANextDW

TSBATS1:
	mov	edi,dword ptr [ebx][edx*4]
	and	edi,esi 	; Mask to bits of interest
	cmp	edi,esi 	; All bits set?
	jnz	short TSBAFail	; No, bad
	jmp	short TSBANextDW

TSBATC1:
	test	dword ptr [ebx][edx*4],esi
	jnz	short TSBAFail
TSBANextDW:
	sub	eax,32
	neg	eax		; Number of bits in dword which we care about
	sub	ecx,eax 	; Looked at enough bits?
	jbe	short TSBAOK	; Yes, done
	xor	eax,eax 	; Next DWORD
	inc	edx
	jmp	short TSBATestNextDW

TSBAOK:
	clc
TSBADone:
	pop	eax
	pop	ecx
	pop	edx
	pop	edi
	pop	esi
	leave
	ret	4

TSBAFail:
	stc
	jmp	short TSBADone

EndProc TestSetBitArray

;**
;
; _Get_Device_V86_Pages_Array(VMHandle,ArrayBufPTR,flags)
;
;   Get the device pages array of a VM
;
BeginProc _Get_Device_V86_Pages_Array,SERVICE

	enter	0,0

GDVPAVMHnd  equ   dword ptr [ebp+8]
GDVPABufPtr equ   dword ptr [ebp+12]
GDVPAflags  equ   dword ptr [ebp+16]

	push	edi
	push	esi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	GDVPAflags,0
	jz	short GDVPA10
	debug_out "Non-Zero flags _Get_Device_V86_Pages_Array"
GDVPA10:
ENDIF
    ;
    ; Check for Local vs. Global
    ;
	mov	ebx,GDVPAVMHnd
	or	ebx,ebx
	jz	short GDVPAGlobal
GDVPALocal:

	Assert_VM_Handle ebx

	lea	esi,[ebx.CB_DevVMBitArr]	; ESI addr of VM bit array
	jmp	short GDVPAOK

GDVPAGlobal:
	mov	esi,offset32 Global_DevVMBitArr ; ESI addr of Glbl bit array
GDVPAOK:
    ;
    ; Copy Bit array
    ;
	mov	edi,GDVPABufPtr
	mov	ecx,(SIZE CB_DevVMBitArr)/4
    ;
    ; The size of this array is DOCUMENTED as 9 DWORDs
    ;
.erre	((SIZE CB_DevVMBitArr)/4) EQ 9
	cld
	rep	movsd

	xor	eax,eax
	dec	eax
GDVPADone:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

GDVPAFail:
	xor	eax,eax
	jmp	short GDVPADone

EndProc _Get_Device_V86_Pages_Array


;**
;
; _Assign_Device_V86_Pages(VMLinrPage,nPages,VMHandle,flags)
;
;   Assign Device VM pages
;
BeginProc _Assign_Device_V86_Pages,SERVICE

	enter	0,0

ADVPLPg    equ	 dword ptr [ebp+8]
ADVPnPg    equ	 dword ptr [ebp+12]
ADVPVMHnd  equ	 dword ptr [ebp+16]
ADVPflags  equ	 dword ptr [ebp+20]

	push	edi
	push	esi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	ADVPflags,0
	jz	short ADVP10
	debug_out "Non-Zero flags _Assign_Device_V86_Pages"
ADVP10:
ENDIF

	mov	ebx,ADVPVMHnd
	mov	edi,ADVPLPg
	mov	ecx,ADVPnPg

	call	AssDeAssCommonEntry
	jc	ADVPFail
	jz	short ADVPGlobal
ADVPLocal:
    ;
    ; See if pre-init?
    ;
	cmp	[MMGR_InitComplete],0
IFDEF DEBUG
	jnz	short ADVP20
	debug_out "_Assign_Device_V86_Pages Local called before INIT complete"
ADVP20:
ENDIF
	jz	ADVPFail
    ;
    ; Must be ecx zero bits starting at bit speced by edx and eax
    ;	in ebx bit array
    ;
	push	dword ptr TSBATestClr
	call	TestSetBitArray
IFDEF DEBUG
	jnc	short ADVP30
	Trace_out "_Assign_Device_V86_Pages local bits are set page #AX length #CX"
ADVP30:
ENDIF
	jc	ADVPFail
	push	dword ptr TSBASet
	call	TestSetBitArray
	jmp	DEBFAR ADVPOK

ADVPGlobal:
    ;
    ; See if init, special restrictions if so
    ;
	cmp	[MMGR_InitComplete],0
	jz	DEBFAR ADVPSpecialRestric
    ;
    ; First check the global array
    ;
	push	dword ptr TSBATestClr
	call	TestSetBitArray
	jc	DEBFAR ADVPFail
    ; Preserve esi ecx till ADVPGOK
    ;
    ; Now check all of the VMs
    ;
	mov	ebx,[SYS_VM_Handle]
WalkVMLp1:
	push	ebx
	lea	ebx,[ebx.CB_DevVMBitArr]
	push	dword ptr TSBATestClr
	call	TestSetBitArray
	pop	ebx
IFDEF DEBUG
	jnc	short ADVP50
	debug_out "_Assign_Device_V86_Pages Global Failed, bits Local in VM #ebx"
ADVP50:
ENDIF
	jc	short ADVPFail		; Error, some VM unhappy
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
	jnz	short WalkVMLp1
    ;
    ; We have now confirmed that bits are clear in all VMs and global array
    ;	now set them
    ;
    ; First set in global array.
	mov	ebx,offset32 Global_DevVMBitArr
	push	dword ptr TSBASet
	call	TestSetBitArray
    ;
    ; Now scan the VM list and set the bits in each VM
    ;  Note that there is no return
    ;
	mov	ebx,[SYS_VM_Handle]
WalkVMLp2:
	push	ebx
	lea	ebx,[ebx.CB_DevVMBitArr]
	push	dword ptr TSBASet
	call	TestSetBitArray
	pop	ebx
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
	jnz	short WalkVMLp2
    ;
    ; Set the DEV Global bit in the DevVMPages array for these pages
    ;
ADVPGOK:
	setflag [esi.Dev_VM_Flags],Dev_VM_DevGlbl
	add	esi,SIZE Dev_VM_Page_Struc
	loop	ADVPGOK
ADVPOK:
	xor	eax,eax
	dec	eax
IFDEF DEBUG
	cmp	ADVPVMHnd,0
	jne	short ADVPDone
	mov	ecx,ADVPnPg
	mov	edi,offset32 V86PgOwns
	mov	eax,ADVPLPg
	shl	eax,2
	add	edi,eax
	mov	eax,dword ptr [ebp+4]	; Ret addr
	cld
	rep	stosd
ENDIF
ADVPDone:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

ADVPFail:
	xor	eax,eax
	jmp	short ADVPDone

ADVPSpecialRestric:
    ; Preserve esi ecx till jump to ADVPGOK
	cmp	edi,[First_VM_Page]
IFDEF DEBUG
	ja	short ADVP150
	debug_out "_Assign_Device_V86_Pages Global Failed, start #edi <= FirstV86Page"
ADVP150:
ENDIF
	jbe	short ADVPFail		; No way
	cmp	edi,[Last_VM_Page]
	ja	short ADVPTrySpcl
    ;
    ; Range is at least partly below Last_VM_Page, all pages from end of
    ;	region up to Last_VM_Page must be currently global.
    ;
	push	edi
	push	ecx
	push	edx
	push	eax
	add	edi,ecx 		; Page number after end of region
	cmp	edi,[Last_VM_Page]
	ja	short ADVPTrySpclOK	; Region goes up to Last_VM_Page, restriction
					;  is satisfied, carry clear if jump.
	mov	ecx,[Last_VM_Page]
	inc	ecx
	sub	ecx,edi 		; This many pages from end to Last_VM_Page
	mov	eax,edi
	push	dword ptr TSBATestSet	; These bits must be set
	call	TestSetBitArray
ADVPTrySpclOK:
	pop	eax
	pop	edx
	pop	ecx
	pop	edi
IFDEF DEBUG
	jnc	short ADVP190
	debug_out "_Assign_Device_V86_Pages Init restriction violation"
ADVP190:
ENDIF
	jc	ADVPFail
ADVPTrySpcl:
    ;
    ; First check the global array
    ;
	push	dword ptr TSBATestClr
	call	TestSetBitArray
	jc	ADVPFail
	push	dword ptr TSBASet	; Set in global Array
	call	TestSetBitArray
	mov	ebx,[SYS_VM_Handle]
	lea	ebx,[ebx.CB_DevVMBitArr]
	push	dword ptr TSBASet	; Set in SYS_VM_Handle CB
	call	TestSetBitArray
	jmp	ADVPGOK

EndProc _Assign_Device_V86_Pages

;**
;
; _DeAssign_Device_V86_Pages(VMLinrPage,nPages,VMHandle,flags)
;
;   De Assign Device VM pages
;
BeginProc _DeAssign_Device_V86_Pages,SERVICE

	enter	0,0

DADVPLPg    equ   dword ptr [ebp+8]
DADVPnPg    equ   dword ptr [ebp+12]
DADVPVMHnd  equ   dword ptr [ebp+16]
DADVPflags  equ   dword ptr [ebp+20]

	push	edi
	push	esi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	DADVPflags,0
	jz	short DADVP10
	debug_out "Non-Zero flags _DeAssign_Device_V86_Pages"
DADVP10:
ENDIF
    ;
    ; See if pre-init?
    ;
	cmp	[MMGR_InitComplete],0
IFDEF DEBUG
	jnz	short DADVP20
	debug_out "_DeAssign_Device_V86_Pages called before INIT complete"
DADVP20:
ENDIF
	jz	DADVPFail
    ;
    ; Validate page range
    ;
	mov	ebx,DADVPVMHnd
	mov	edi,DADVPLPg
	mov	ecx,DADVPnPg

	call	AssDeAssCommonEntry
	jc	DADVPFail
	jz	short DADVPGlobal
DADVPLocal:
    ;
    ; Must be ecx zero bits starting at bit speced by edx and eax
    ;	in ebx bit array
    ;
	push	dword ptr TSBATestSet
	call	TestSetBitArray
IFDEF DEBUG
	jnc	short DADVP30
	debug_out "_DeAssign_Device_V86_Pages Local Failed, bits are clear"
DADVP30:
ENDIF
	jc	DEBFAR DADVPFail
IFDEF DEBUG
	push	esi
	push	ecx
DADVP40:
	testmem [esi.Dev_VM_Flags],Dev_VM_AllocedToMMGR
	jz	short DADVP50
	debug_out "_DeAssign_Device_VM_Pages Local CLEARING PAGE OWNED BY MMGR!!"
DADVP50:
	add	esi,SIZE Dev_VM_Page_Struc
	loop	DADVP40
	pop	ecx
	pop	esi
ENDIF
	push	dword ptr TSBAClr
	call	TestSetBitArray
	jmp	DEBFAR DADVPOK

DADVPGlobal:
    ;
    ; First check the global array
    ;
	push	dword ptr TSBATestSet
	call	TestSetBitArray
IFDEF DEBUG
	jnc	short DADVP60
	debug_out "_DeAssign_Device_V86_Pages Global Failed, bits are clear"
DADVP60:
ENDIF
	jc	DEBFAR DADVPFail
    ; Preserve esi ecx
    ;
    ; Now check all of the VMs
    ;
	mov	ebx,[SYS_VM_Handle]
WalkVMLp3:
	push	ebx
	lea	ebx,[ebx.CB_DevVMBitArr]
	push	dword ptr TSBATestSet
	call	TestSetBitArray
	pop	ebx
IFDEF DEBUG
	jnc	short DADVP70
	debug_out "_DeAssign_Device_V86_Pages Global Failed, bits clear Local in VM(s)"
DADVP70:
ENDIF
	jc	short DADVPFail 	; Error, some VM unhappy
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
	jnz	short WalkVMLp3

IFDEF DEBUG
	push	esi
	push	ecx
DADVP80:
	testmem [esi.Dev_VM_Flags],Dev_VM_AllocedToMMGR
	jz	short DADVP90
	debug_out "_DeAssign_Device_VM_Pages Global CLEARING PAGE OWNED BY MMGR!!"
DADVP90:
	add	esi,SIZE Dev_VM_Page_Struc
	loop	DADVP80
	pop	ecx
	pop	esi
ENDIF
    ;
    ; We have now confirmed that bits are set in all VMs and global array
    ;	now clear them
    ;
    ; First clear in global array.
	mov	ebx,offset32 Global_DevVMBitArr
	push	dword ptr TSBAClr
	call	TestSetBitArray
    ;
    ; Now scan the VM list and clear the bits in each VM
    ;  Note that there is no return
    ;
WalkVMLp4:
	push	ebx
	lea	ebx,[ebx.CB_DevVMBitArr]
	push	dword ptr TSBAClr
	call	TestSetBitArray
	pop	ebx
	VMMCall Get_Next_VM_Handle
	cmp	ebx,[SYS_VM_Handle]
	jnz	short WalkVMLp4
DADVPOK:
	xor	eax,eax
	dec	eax
DADVPDone:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

DADVPFail:
	xor	eax,eax
	jmp	short DADVPDone

EndProc _DeAssign_Device_V86_Pages


;******************************************************************************
;
;   AssDeAssCommonEntry - Common entry code for Assign DeAssign Device_V86_Pages
;
;   ENTRY:
;	EBX is arg VM handle
;	ECX is arg nPages
;	EDI is arg VMLinrPage number
;
;   EXIT:
;	Carry Clear
;	    edi = entry edi = starting linear page #
;	    ecx = entry ecx = nPages arg
;	    eax = entry edi = bit number in xxxx_DevVMBitArr for
;			      This is the eax argument to TestSetBitArray
;	    esi -> DevVMPages entry for edi
;	    Zero Set
;		Entry EBX is Zero (Global Assign DeAssign)
;		EBX -> Global_DevVMBitArr
;	    Zero ReSet
;		Entry EBX is VM handle (Local Assign DeAssign)
;		EBX is changed to point to CB_DevVMBitArr in the CB
;	Carry Set
;	    Error (range or VM Handle
;
;   USED:   EAX, EDX, ESI, FLAGS
;
;------------------------------------------------------------------------------
BeginProc AssDeAssCommonEntry

    ;
    ; Check for zero count
    ;
IFDEF DEBUG
	or	ecx,ecx
	jnz	short ADCE05
	debug_out "Zero nPages count _De/Assign_Device_V86_Pages"
ADCE05:
ENDIF
	jecxz	ADCFail
    ;
    ; Validate page range
    ;
	cmp	edi,10Fh
IFDEF DEBUG
	jbe	short ADCE10
	debug_out "Start Lin page #edi > 10F _De/Assign_Device_V86_Pages"
ADCE10:
ENDIF
	ja	short ADCFail
	mov	eax,ecx
	add	eax,edi 		; End page + 1
	dec	eax			; End page
	cmp	eax,10Fh
IFDEF DEBUG
	jbe	short ADC20
	debug_out "End Lin page #eax > 10F _De/Assign_Device_V86_Pages"
ADC20:
ENDIF
	ja	short ADCFail
	mov	esi,edi

	PageToDVMPPtr esi,eax

	mov	eax,edi
	mov	edx,edi

    ;
    ; edi is start page #
    ; edx = eax is bitmap bit index for bit of page edi
    ; ecx is count of pages to do
    ; esi -> DevVMPages entry for edi

    ;
    ; Check for Local vs. Global
    ;
	or	ebx,ebx 		; Clears Carry
	jz	short ADCGlobal
ADCLocal:
	pushfd				; Preserve carry and zero state
	Assert_VM_Handle ebx
	popfd
	lea	ebx,[ebx.CB_DevVMBitArr]
ADCDone:
	ret

ADCGlobal:
	mov	ebx,offset32 Global_DevVMBitArr
	jmp	short ADCDone

ADCFail:
	stc
	jmp	short ADCDone

EndProc AssDeAssCommonEntry


;
; This table defines what types of system descriptors can be allocated with
;   _Allocate_GDT_Selector and/or _Allocate_LDT_Selector.
;
;	0 -- Can be allocated by any caller
;	1 -- Can only be allocated by VMM (undoced PageFrmInst flag bit must
;					   be set)
;     0FFh - Is an invalid system type
;
SysTypeTable	label byte
	db	0FFh		; 0 is invalid
	db	0FFh		; 1 is Avail 286 TSS, invalid should be 386
	db	1		; 2 is LDT, valid VMM ONLY
	db	0FFh		; 3 is Busy 286 TSS, invalid should be 386
	db	0FFh		; 4 is 286 Call Gate, invalid should be 386
	db	1		; 5 is a task gate, valid VMM ONLY
	db	0FFh		; 6 is 286 trap gate, invalid should be 386
	db	0FFh		; 7 is 286 int gate, invalid should be 386
	db	0FFh		; 8 is invalid
	db	1		; 9 is Avail 386 TSS, valid VMM ONLY
	db	0FFh		; A is invalid
	db	1		; B is Busy 386 TSS, valid VMM ONLY
	db	1		; C is 386 call gate, valid VMM ONLY
	db	0FFh		; D is invalid
	db	1		; E is 386 trap gate, valid VMM ONLY
	db	1		; F is 386 int gate, valid VMM ONLY

;**
;
; _Allocate_GDT_Selector(DescDWORD1,DescDWORD2,flags)
;
;   Allocate a GDT selctor
;
BeginProc _Allocate_GDT_Selector,SERVICE

	enter	8,0

AGDTDW1    equ		dword ptr [ebp+8]
AGDTDW2    equ		dword ptr [ebp+12]
AGDTflags  equ		dword ptr [ebp+16]

AGDTDesc      equ	fword ptr [ebp-8]
AGDTDescLimit equ	 word ptr [ebp-8]
AGDTDescBase  equ	dword ptr [ebp-6]

	push	edi
	push	esi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short AGDTSkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

AGDTSkipCrit:
IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	AGDTflags,(NOT(PageFrmInst))
	jz	short AGDT10
	debug_out "Bad flags _Allocate_GDT_Selector"
AGDT10:
ENDIF

	mov	eax,AGDTDW1		; Type bits are in here
	shr	eax,8			; Type info in low 5 bits
	and	eax,0000001Fh		; Mask to type
	btr	eax,4			; Test and clear System bit
	jc	short AGDT15		; Descriptor is a code or data segment
	cmp	SysTypeTable[eax],1	; Special check on SYSTEM types?
	jnz	short AGDT12		; No
	testmem AGDTflags,PageFrmInst	; Allowed?
	jnz	short AGDT15		; Yes, OK
AGDT12:
	cmp	SysTypeTable[eax],0	; Valid system type?
IFDEF DEBUG
	jz	short AGDT15
	debug_out "Invalid system descriptor type #eax _Allocate_GDT_Selector"
ENDIF
	jnz	short AGDTFail		; No
AGDT15:

	sgdt	AGDTDesc
AGDTSearch:
	mov	edx,AGDTDescBase
	mov	eax,VMM_DSEL + (SIZE GLDT_ENT) ; Start looking here
AGDTLp:
	cmp	eax,0FFFFh
	ja	short AGDTGrowGDT
	cmp	ax,AGDTDescLimit
	ja	short AGDTGrowGDT
	mov	ecx,dword ptr [eax][edx]
	or	ecx,dword ptr [eax][edx+4]
	jz	short AGDTGotSel
	add	eax,SIZE GLDT_ENT
	jmp	short AGDTLp

AGDTGotSel:
	mov	ecx,AGDTDW2
	mov	dword ptr [eax][edx],ecx
	mov	ecx,AGDTDW1
	mov	dword ptr [eax][edx+4],ecx
	shr	ch, 5
	and	ch, 11b
	or	al, ch			; Set RPL = DPL
	movzx	edx,AGDTDescLimit
	inc	edx			; Limit is 0 based
	shr	edx,3			; / 8 bytes per selector
	shl	edx,16			; Return "limit" of GDT
	mov	dx,GDT_SEL		; Return selector of GDT itself
AGDTDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short AGDTSkipCritL	; No

	VMMCall End_Critical_Section

AGDTSkipCritL:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

AGDTFail:
	xor	eax,eax
	xor	edx,edx
	jmp	short AGDTDone

AGDTGrowGDT:
	cmp	[MMgrInited],4
IFDEF DEBUG
	jae	short AGDT32
	debug_out "Grow GDT _Allocate_GDT_Selector before MMGR inited"
AGDT32:
ENDIF
	jb	short AGDTFail
	cmp	AGDTDescLimit,0FFFFh
IFDEF DEBUG
	jb	short AGDT30
	debug_out "No free selectors in 64K GDT _Allocate_GDT_Selector"
AGDT30:
ENDIF
	jae	short AGDTFail
	movzx	esi,AGDTDescLimit
	inc	esi			; Limit is 0 based
	add	esi,1000h + 0FFFh
	shr	esi,12			; New size this many pages
	cmp	esi,16
	jbe	short AGDTSzOK
	mov	esi,16
AGDTSzOK:
	xor	ecx,ecx

	VMMCall _PageAllocate,<esi,PG_SYS,ecx,ecx,ecx,ecx,ecx,PageFixed+PageZeroInit>

	or	eax,eax
IFDEF DEBUG
	jnz	short AGDTD40
	debug_out "Attempt to alloc for grow failed _Allocate_GDT_Selector"
AGDTD40:
ENDIF
	jz	AGDTFail		; Couldn't grow GDT
	push	fs			; These MIGHT contain the GDT selector
	push	gs
	pushfd
    ;
    ; WARNING EAX CONTAINS THE MEMORY HANDLE DON'T STOMP IT!!!!!
    ;
	xor	ebx,ebx
	mov	fs,bx
	mov	gs,bx
	mov	ebx,esi
	shl	ebx,12
	dec	ebx			; EBX is New GDT limit
	mov	edi,edx 		; EDX is New GDT base
	mov	esi,AGDTDescBase
	movzx	ecx,AGDTDescLimit
	inc	ecx
	shr	ecx,2
	mov	AGDTDescBase,edx
	mov	AGDTDescLimit,bx
	cld
	cli
	rep	movsd
    ;
    ; Relocate the GDT descriptor that describes the GDT in the new GDT
    ;
	mov	ecx,edx 		; ECX is GDT base addr
	add	edx,GDT_SEL		; Point to GDT descriptor that describes
					; the GDT
	mov	[edx.GLDTLim015],bx
	mov	[edx.GLDTBas015],cx
	shr	ecx,16
	mov	[edx.GLDTBas1623],cl
	mov	[edx.GDTBas2431],ch
    ;
    ; We KNOW this selctor is Byte granular with a limit <=0FFFFh
    ;	so we do not need to fiddle with GLDTGSLim1619
    ;
	lgdt	AGDTDesc
	xchg	eax,[MMGR_GDT_Handle]
	popfd
	pop	gs
	pop	fs
	or	eax,eax
	jz	AGDTSearch

	VMMCall _PageFree,<eax,0>

	jmp	AGDTSearch

EndProc _Allocate_GDT_Selector

;**
;
; _Free_GDT_Selector(Selector,flags)
;
;   Free a GDT selctor
;
BeginProc _Free_GDT_Selector,SERVICE

	enter	8,0

FGDTSel    equ	 dword ptr [ebp+8]
FGDTflags  equ	 dword ptr [ebp+12]

FGDTDesc      equ     fword ptr [ebp-8]
FGDTDescLimit equ      word ptr [ebp-8]
FGDTDescBase  equ     dword ptr [ebp-6]

	push	edi
	push	esi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	FGDTflags,(NOT(PageFrmInst))
	jz	short FGDT10
	debug_out "Bad flags _Free_GDT_Selector"
FGDT10:
ENDIF

	mov	eax,FGDTSel
	and	eax, NOT 11b		; Ignore RPL bits of selector
	testreg eax,0FFFF0007h		; These bits all need to be 0
IFDEF DEBUG
	jz	short FGDT20
	debug_out "Invalid selector1 #eax _Free_GDT_Selector"
FGDT20:
ENDIF
	jnz	DEBFAR FGDTFail
	cmp	eax,VMM_DSEL
IFDEF DEBUG
	ja	short FGDT30
	debug_out "Invalid selector2 #eax _Free_GDT_Selector"
FGDT30:
ENDIF
	jbe	short FGDTFail

	sgdt	FGDTDesc
	mov	edx,FGDTDescBase
	cmp	ax,FGDTDescLimit
IFDEF DEBUG
	jbe	short FGDT40
	debug_out "Selector > limit #eax _Free_GDT_Selector"
FGDT40:
ENDIF
	ja	short FGDTFail
	mov	ebx,dword ptr [eax][edx+4]
	shr	ebx,8			; Type info in low 5 bits
	and	ebx,0000001Fh		; Mask to type
	btr	ebx,4			; Test and clear System bit
	jc	short FGDTOk		; Descriptor is a code or data segment
	cmp	ebx,2			; Special LDT type?
	jnz	short FGDTOk		; No, OK
	testmem FGDTflags,PageFrmInst	; Allowed?
	jz	short FGDTFail		; No....
FGDTOk:
IFDEF DEBUG
	mov	ebx,dword ptr [eax][edx+4]
	or	ebx,dword ptr [eax][edx]
	jnz	short FGDT50
	debug_out "Selector already free #eax _Free_GDT_Selector"
FGDT50:
ENDIF
	xor	ebx,ebx
	mov	dword ptr [eax][edx+4],ebx
	mov	dword ptr [eax][edx],ebx
	mov	eax,ebx
	dec	eax
FGDTDone:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

FGDTFail:
	xor	eax,eax
	jmp	short FGDTDone

EndProc _Free_GDT_Selector


;**
;
; _Allocate_LDT_Selector(VMHandle,DescDWORD1,DescDWORD2,count,flags)
;
;   Allocate LDT selctor(s)
;
BeginProc _Allocate_LDT_Selector,SERVICE

	enter	28,0

ALDTVMHnd  equ	 dword ptr [ebp+8]
ALDTDW1    equ	 dword ptr [ebp+12]
ALDTDW2    equ	 dword ptr [ebp+16]
ALDTCount  equ	 dword ptr [ebp+20]
ALDTflags  equ	 dword ptr [ebp+24]

ALDTDesc	equ	fword ptr [ebp-8]
ALDTDescLimit	equ	 word ptr [ebp-8]
ALDTDescBase	equ	dword ptr [ebp-6]
ALDTNumSels	equ	dword ptr [ebp-12]
ALDTOldLDTHand	equ	dword ptr [ebp-16]
ALDTOldLDTAddr	equ	dword ptr [ebp-20]
ALDTOldLDTnPgs	equ	dword ptr [ebp-24]
ALDSpecSelVal	equ	dword ptr [ebp-28]

	push	edi
	push	esi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short ALDTSkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

ALDTSkipCrit:
	mov	ALDTNumSels,0

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	ALDTflags,(NOT(ALDTSpecSel))
	jz	short ALDT10
	debug_out "Bad flags _Allocate_LDT_Selector"
ALDT10:
ENDIF
	mov	ecx,ALDTCount
	testmem ALDTflags,ALDTSpecSel
	jnz	ALDTSpecial1
	or	ecx,ecx
IFDEF DEBUG
	jnz	short ALDT15
	debug_out "Zero Count _Allocate_LDT_Selector"
ALDT15:
ENDIF
	jz	ALDTFail
	cmp	ecx,8192		; LDT not bigger than this (64K/8)
IFDEF DEBUG
	jb	short ALDT18
	debug_out "Out of range Count #ecx _Allocate_LDT_Selector"
ALDT18:
ENDIF
	jae	ALDTFail
ALDTGotCnt:
	mov	ebx,ALDTVMHnd

	Assert_VM_Handle ebx

	mov	eax,ALDTDW1		; Type bits are in here
	shr	eax,8			; Type info in low 5 bits
	and	eax,0000001Fh		; Mask to type
	btr	eax,4			; Test and clear System bit
	jnc	ALDTFail		; System types not allowed in the LDT

	cmp	[ebx.CB_LDTSel],0	; Does VM have an LDT?
	jz	ALDTCrLDT		; No, try and make one....
	mov	esi,[ebx.CB_LDTHandle]
ALDTSearch:

	VMMCall _PageGetSizeAddr,<esi,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short ALDT20
	debug_out "_PageGetSizeAddr failed _Allocate_LDT_Selector"
ALDT20:
ENDIF
	jz	ALDTFail
	mov	ALDTOldLDTAddr,edx
	mov	ALDTOldLDTnPgs,eax
	shl	eax,9			; X 512 selectors per page (4096/8)
	mov	ALDTNumSels,eax 	; is number of selectors in LDT
	shl	eax,3			; Size in bytes, Limit of LDT
	mov	edi,edx 		; Address of LDT in EDI
	mov	edx,eax 		; Size In EDX
	testmem ALDTflags,ALDTSpecSel
	jnz	DEBFAR ALDTSpecial2
	mov	eax,[StartLDTSel]	; Start looking here
	xor	esi,esi
	mov	ecx,ALDTCount		; Need to find this many selectors
ALDTLp:
	cmp	eax,edx
	jae	DEBFAR ALDTGrowLDT	       ; Try to grow
	push	ecx
	mov	ecx,dword ptr [eax][edi]
	or	ecx,dword ptr [eax][edi+4]
	pop	ecx
	jnz	DEBFAR ALDTNextReset
	or	esi,esi
	jnz	short ALDTContScn
	mov	esi,eax 		; Save start of free region
ALDTContScn:
	add	eax,SIZE GLDT_ENT
	loop	ALDTLp
	mov	eax,esi 		; Recover start of free block of selectors
	jmp	ALDTGotSel

ALDTSpecial1:
	testreg ecx,00000004h		; Is LDT selector value?
IFDEF DEBUG
	jnz	short ALDT23
	debug_out "Specified Sel is not LDT selector _Allocate_LDT_Selector"
ALDT23:
ENDIF
	jz	ALDTFail		; NO, bad
	and	ecx,0FFFFFFF8h		; Discard table select and RPL bits
	cmp	ecx,[StartLDTSel]
IFDEF DEBUG
	jb	short ALDT25
	debug_out "Specified Sel > LDT Res _Allocate_LDT_Selector"
ALDT25:
ENDIF
	jae	ALDTFail
	mov	ALDSpecSelVal,ecx
	mov	ecx,1			; Get ONE selector
	mov	ALDTCount,ecx
	jmp	ALDTGotCnt

    ;
    ; Address of LDT in EDI
    ; Size In EDX
    ;
ALDTSpecial2:
	mov	eax,ALDSpecSelVal
	cmp	eax,edx
IFDEF DEBUG
	jb	short ALDT26
	debug_out "Specified Sel is past end of LDT _Allocate_LDT_Selector"
ALDT26:
ENDIF
	jae	ALDTFail
	mov	ecx,dword ptr [eax][edi]
	or	ecx,dword ptr [eax][edi+4]
IFDEF DEBUG
	jz	short ALDT27
	debug_out "Specified Sel is already allocated _Allocate_LDT_Selector"
ALDT27:
ENDIF
	jnz	ALDTFail
	mov	esi,eax 		; Save start of free region
	jmp	ALDTGotSel

ALDTNextReset:
	mov	ecx,ALDTCount		; Start over....
	xor	esi,esi
	add	eax,SIZE GLDT_ENT
	jmp	ALDTLp

ALDTGrowLDT:
	shr	edx,12			; Convert back to size of LDT in pages
	cmp	edx,16			; 64K of pages
IFDEF DEBUG
	jb	short ALDT30
	debug_out "No free selectors in 64K LDT _Allocate_LDT_Selector"
ALDT30:
ENDIF
	jae	ALDTFail		; LDT has 64K Max limit, cannot grow more
	shl	ecx,3			; need room for ECX selectors = ECX*8
					;   Bytes
	add	ecx,4096-1
	shr	ecx,12			; Need to grow by this many pages
	add	edx,ecx
	cmp	edx,16			; 64K of pages
IFDEF DEBUG
	jbe	short ALDT35
	debug_out "Not enough room for Count selectors _Allocate_LDT_Selector"
ALDT35:
ENDIF
	ja	ALDTFail		; LDT has 64K Max limit, cannot grow more
	mov	esi,[ebx.CB_LDTHandle]
	mov	ALDTOldLDTHand,esi
	mov	edi,edx 		; Save new size to reset limit
	mov	eax,PageZeroInit+PageLocked ; Assume VM is running
	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	short ALDTDoNR
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jnz	short ALDTDoreall
ALDTDoNR:
	mov	eax,PageZeroInit	; VM not running, no lock
ALDTDoreall:
	xor	ecx,ecx

	VMMCall _PageAllocate,<edi,PG_VM,ebx,ecx,ecx,ecx,ecx,eax>

	or	eax,eax
	jz	ALDTFail		; Couldn't grow LDT
	mov	[ebx.CB_LDTHandle],eax
    ;
    ; Copy current LDT into new LDT memory
    ;
	push	edi			; New size in pages
	mov	edi,edx
	mov	esi,ALDTOldLDTAddr
	mov	ecx,ALDTOldLDTnPgs
;;;;	    shl     ecx,12		    ; X 4096 bytes per page
;;;;	    shr     ecx,2		    ; / 4 bytes per DWORD
;;;; Combine above instructions
	shl	ecx,10
	cld
	rep	movsd
    ;
    ; Relocate the LDT descriptor that describes the LDT in the new LDT
    ;
	pop	ecx			; New LDT size in pages
					; EDX is new LDT base address
	mov	esi,eax
	push	edx			; Save new LDT base address
	push	ecx			; Save new LDT size in pages
	mov	eax,edx 		; EAX is LDT base addr
	add	edx,[LDT_Selector]	; Point to LDT descriptor that describes
					; the LDT
	shl	ecx,12			; ECX is limit
	dec	ecx			; Limits are 0 based
	mov	[edx.GLDTLim015],cx
	mov	[edx.GLDTBas015],ax
	shr	ecx,16
	shr	eax,16
IFDEF DEBUG
	testreg ecx,11111111111111111111111111110000B
	jz	short ALDT37
	debug_out "LDT Selector limit high 16 #ecx more than 20 bits"
ALDT37:
ENDIF
	mov	[edx.GLDTBas1623],al
	mov	[edx.GDTBas2431],ah
	mov	[edx.GLDTAcc],App_RW_Data ; Present PM app data R/W selector
	and	cl,0Fh			  ; THIS yields BYTE gran type
	mov	[edx.GLDTGSLim1619],cl
    ;
    ; Relocate the LDT descriptor in the GDT for this VM
    ;	and reload the ldt with LLDT if EBX is the current VM
    ;
	sgdt	ALDTDesc
	mov	edx,ALDTDescBase
	movzx	eax,[ebx.CB_LDTSel]
IFDEF DEBUG
	cmp	ax,ALDTDescLimit
	jbe	short ALDT40
	debug_out "Selector > limit #eax _Allocate_LDT_Selector"
ALDT40:
	mov	ecx,dword ptr [eax][edx]
	or	ecx,dword ptr [eax][edx+4]
	jnz	short ALDT50
	debug_out "LDT Selector NULL _Allocate_LDT_Selector"
ALDT50:
ENDIF
	pop	edi			; new LDT size in pages
	pop	ecx			; new LDT base address
	shl	edi,12			; EDI is limit
	dec	edi			; Limits are 0 based
	add	edx,eax 		; EDX -> GDT entry for descriptor
	mov	eax,edi 		; eax is limit
	pushfd
	cli
	mov	[edx.GLDTLim015],ax
	mov	[edx.GLDTBas015],cx
	shr	eax,16
	shr	ecx,16
	mov	[edx.GLDTBas1623],cl
	mov	[edx.GDTBas2431],ch
	mov	[edx.GLDTAcc],D_LDT0	; Present LDT type DPL 0
	and	al,0Fh			; THIS yields BYTE gran type
	mov	[edx.GLDTGSLim1619],al
	cmp	ebx,[Cur_VM_Handle]
	jnz	short ALDTSearchJ
	mov	ax,[ebx.CB_LDTSel]
	lldt	ax			; Reload the LDT to flush the descriptor
ALDTSearchJ:
	popfd

	VMMCall _PageFree,<ALDTOldLDTHand,0>

	jmp	ALDTSearch

ALDTGotSel:
	mov	ecx,ALDTCount
	push	eax			; Save first selector
	mov	esi,ALDTDW2
	mov	edx,ALDTDW1
ALDTSetLp:
	mov	dword ptr [eax][edi],esi
	mov	dword ptr [eax][edi+4],edx
	add	eax,SIZE GLDT_ENT	; Next descriptor
	loop	ALDTSetLp
	pop	eax			; Recover first selector
	or	eax,TABLE_MASK		; Set the LDT bit (TI)
	shr	dh, 5
	and	dh, 11b 		; Get DPL bits
	or	al, dh			; Set RPL = DPL
	mov	edx,ALDTNumSels
	shl	edx,16					 ; Return "limit" of LDT
	mov	dx,word ptr [LDT_Selector]
	or	dx,TABLE_MASK + App_Priv_Level ; Return selector of LDT itself
ALDTDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short ALDTSkipCritL	; No

	VMMCall End_Critical_Section

ALDTSkipCritL:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

ALDTFail:
	xor	eax,eax
	xor	edx,edx
	jmp	short ALDTDone

ALDTCrLDT:
	cmp	[MMgrInited],4
IFDEF DEBUG
	jae	short ALDT32
	debug_out "Create LDT _Allocate_LDT_Selector before MMGR inited"
ALDT32:
ENDIF
	jb	short ALDTFail
	xor	eax,eax
	mov	ecx,PageZeroInit+PageLocked ; Assume VM is running
	testmem [ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	short ALDTDoNR2
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_Resumed
	jnz	short ALDTDoall
ALDTDoNR2:
	mov	ecx,PageZeroInit	; VM not running, no lock
ALDTDoall:
	mov	edi,ALDTCount
	inc	edi			; for LDT_Selector
	shl	edi,3			; need room for EDI selectors = EDI*8
					;   Bytes
	add	edi,4096-1
	shr	edi,12			; Need to have this many pages in LDT

	VMMCall _PageAllocate,<edi,PG_VM,ebx,eax,eax,eax,eax,ecx>

	or	eax,eax
	jz	short ALDTFail		; Couldn't create LDT
	mov	[ebx.CB_LDTHandle],eax
	mov	esi,eax

	shl	edi,12
	dec	edi			; Limit

	VMMCall _BuildDescriptorDWORDs,<edx,edi,D_LDT0,0,BDDExplicitDPL>

	push	edx		; DescDWORD1
	push	eax		; DescDWORD2

	VMMCall _Allocate_GDT_Selector,<edx,eax,PageFrmInst>

	pop	edx
	pop	ecx
	or	eax,eax
	jz	short ALDTFreeLDT
	mov	[ebx.CB_LDTSel],ax
	cmp	ebx,[Cur_VM_Handle]
	jnz	short ALDTNoSetLDT
	lldt	ax
ALDTNoSetLDT:
	mov	ch,App_RW_Data		; Change type to PM app R/W data
	mov	eax,[esi.HandFTEPtr]

	PageFTEtoLmap eax		; eax = Base of LDT

	add	eax,[LDT_Selector]
	mov	dword ptr [eax],edx
	mov	dword ptr [eax+4],ecx
	jmp	ALDTSearch

ALDTFreeLDT:
	xor	eax,eax
	xchg	eax,[ebx.CB_LDTHandle]

	VMMCall _PageFree,<eax,0>

	jmp	ALDTFail

EndProc _Allocate_LDT_Selector

;**
;
; _Free_LDT_Selector(VMHandle,Selector,flags)
;
;   Free an LDT selctor
;
BeginProc _Free_LDT_Selector,SERVICE

	enter	8,0

FLDTSVMHnd  equ   dword ptr [ebp+8]
FLDTSSel    equ   dword ptr [ebp+12]
FLDTSflags  equ   dword ptr [ebp+16]

	push	edi
	push	esi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	FLDTSflags,0
	jz	short FLDTS10
	debug_out "Bad flags _Free_LDT_Selector"
FLDTS10:
ENDIF

	mov	ebx,FLDTSVMHnd

	Assert_VM_Handle ebx

	cmp	[ebx.CB_LDTSel],0	; Does VM have an LDT?
IFDEF DEBUG
	jnz	short FLDTS15
	debug_out "Invalid VMHandle, no LDT _Free_LDT_Selector"
FLDTS15:
ENDIF
	jz	DEBFAR FLDTSFail	; No LDT, Invalid

	mov	edi,FLDTSSel
	testreg edi,TABLE_MASK		; Is it an LDT selector?
IFDEF DEBUG
	jnz	short FLDTS20
	debug_out "Invalid selector1 #edi _Free_LDT_Selector"
FLDTS20:
ENDIF
	jz	DEBFAR FLDTSFail	; No, bad
	testreg edi,0FFFF0000h		; These bits all need to be 0
IFDEF DEBUG
	jz	short FLDTS30
	debug_out "Invalid selector2 #edi _Free_LDT_Selector"
FLDTS30:
ENDIF
	jnz	DEBFAR FLDTSFail

	and	edi,SELECTOR_MASK	; Discard RPL and TI bits
	mov	esi,[ebx.CB_LDTHandle]

	VMMCall _PageGetSizeAddr,<esi,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short FLDTS40
	debug_out "_PageGetSizeAddr failed _Free_LDT_Selector"
FLDTS40:
ENDIF
	jz	short FLDTSFail
	shl	eax,12			; Size in bytes, Limit of LDT
	cmp	edi,eax 		; Selector in range?
IFDEF DEBUG
	jb	short FLDTS50
	debug_out "Invalid selector3 #edi _Free_LDT_Selector"
FLDTS50:
ENDIF
	jae	short FLDTSFail 	; No, selector out of range
	mov	esi,[esi.HandFTEPtr]

	PageFTEtoLmap esi

IFDEF DEBUG
	mov	eax,dword ptr [esi][edi+4]
	or	eax,dword ptr [esi][edi]
	jnz	short FLDTS60
	debug_out "Selector already free #edi _Free_LDT_Selector"
FLDTS60:
ENDIF
	xor	eax,eax
	mov	dword ptr [esi][edi+4],eax
	mov	dword ptr [esi][edi],eax
	dec	eax
FLDTSDone:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

FLDTSFail:
	xor	eax,eax
	jmp	short FLDTSDone

EndProc _Free_LDT_Selector

;**
;
; NukeLDT
;	Free the LDT associated with a VM. This is for use by
;	the INT 31 services only.
;
; ENTRY:
;	EBX = VM Handle
;
; EXIT:
;	None
;
; USES:
;	All but ESI,EDI,EBX,EBP,SEGS
;
BeginProc Nuke_LDT, PUBLIC

;;;;	    enter   0,0

;;;;	    push    edi
;;;;	    push    esi
;;;;	    push    ebx

	Assert_VM_Handle ebx

	cmp	[ebx.CB_LDTSel],0	; Does VM have an LDT?
	je	short NLDTDone		; No LDT
	xor	eax,eax
	cmp	ebx,[Cur_VM_Handle]
	jne	short NLDTNoSetLDT
	lldt	ax			; Reset LDT to none (0)
NLDTNoSetLDT:
	xchg	ax,[ebx.CB_LDTSel]

	VMMCall _Free_GDT_Selector,<eax,PageFrmInst>

	xor	eax,eax
	xchg	eax,[ebx.CB_LDTHandle]

	VMMCall _PageFree,<eax,PageFrmInst>

NLDTDone:
;;;;	    pop     ebx
;;;;	    pop     esi
;;;;	    pop     edi
;;;;	    leave
	ret

EndProc Nuke_LDT

;**
;
; _BuildDescriptorDWORDs - Build the DWORD args for Allocate_GDT/LDT_Selector
;
;   Build descriptor DWORDS
;
BeginProc _BuildDescriptorDWORDs,SERVICE

	enter	0,0

BDDBase   equ	dword ptr [ebp+8]
BDDLimit  equ	dword ptr [ebp+12]
BDDType   equ	dword ptr [ebp+16]
BDDSize   equ	dword ptr [ebp+20]
BDDflags  equ	dword ptr [ebp+24]

;;;;	    push    edi
;;;;	    push    esi
;;;;	    push    ebx
IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	BDDflags,(NOT(BDDExplicitDPL))
	jz	short BDD05
	debug_out "Bad flags _BuildDescriptorDWORDs"
BDD05:
	testmem BDDLimit,0FFF00000h
	jz	short BDD10
	debug_out "DESCLimit > 20 bits _BuildDescriptorDWORDs"
BDD10:
	testmem BDDType,0FFFFFF00h
	jz	short BDD20
	debug_out "Bad bits set DESCType _BuildDescriptorDWORDs"
BDD20:
	cmp	BDDType,0
	jnz	short BDD30
	debug_out "DESCType == 0, INVALID _BuildDescriptorDWORDs"
BDD30:
	testmem BDDSize,0FFFFFF0Fh
	jz	short BDD40
	debug_out "Bad bits set DESCSize _BuildDescriptorDWORDs"
BDD40:
ENDIF
	testmem BDDflags, BDDExplicitDPL
	jnz	short BDDLeaveDPL
	clrflag BDDType, 00000000000000000000000001100000b
	setflag BDDType, <(App_Priv_Level SHL 5)>
BDDLeaveDPL:
	mov	edx,BDDLimit
	shr	edx,16
	or	edx,BDDSize		; DL is byte 2 of high DWORD
	mov	ecx,BDDBase
	shr	ecx,16			; CL is byte 0 of HIGH DWORD, CH byte 3
	mov	dh,ch			; DH is byte 3 of high DWORD,
	shl	edx,16			; Bytes 3,2 to high 16, Low 16 bits 0
	mov	eax,BDDType
	mov	dh,al
	mov	dl,cl			; EDX is now DescDWORD1

	mov	eax,BDDBase
	mov	ecx,BDDLimit
	shl	eax,16
	mov	ax,cx			; DescDWORD2 in eax

;;;;	    pop     ebx
;;;;	    pop     esi
;;;;	    pop     edi
	leave
	ret

EndProc _BuildDescriptorDWORDs

;**
;
; _GetDescriptor(Selector,VMHandle,Flags)
;
;   Return Descriptor DWORDs
;
BeginProc _GetDescriptor, SERVICE

	enter	0,0

GDSel	 equ   word ptr  [ebp+8]
GDVMHand equ   dword ptr [ebp+12]
GDflags  equ   dword ptr [ebp+16]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	cmp	GDflags,0
	jz	short GD10
	debug_out "Non-zero flags _GetDescriptor"
GD10:
ENDIF
	movzx	esi,GDSel	       ; Ignore high word of selector
	mov	ebx,GDVMHand
	call	GetSelectorPointer
	jc	short GDFail
	mov	eax,dword ptr [esi]
	mov	edx,dword ptr [esi+4]
GDDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

GDFail:
	xor	eax,eax
	xor	edx,edx
	jmp	GDDone

EndProc _GetDescriptor

;**
;
; _SetDescriptor(Selector,VMHandle,DescDWORD1,DescDWORD2,Flags)
;
;   Set Descriptor DWORDs
;
BeginProc _SetDescriptor, SERVICE

	enter	0,0

SDSel	 equ   word ptr  [ebp+8]
SDVMHand equ   dword ptr [ebp+12]
SDDW1	 equ   dword ptr [ebp+16]
SDDW2	 equ   dword ptr [ebp+20]
SDflags  equ   dword ptr [ebp+24]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	SDflags,(NOT(PageFrmInst))
	jz	short SD10
	debug_out "Bad flags _SetDescriptor"
SD10:
ENDIF
	movzx	esi,SDSel		; Ignore high word of selector
	mov	ebx,SDVMHand
	call	GetSelectorPointer
	jc	DEBFAR SDFail
	testmem SDSel,0004h		; GDT OR LDT?
	jnz	short SDLDT		; LDT
SDGDT:
	mov	eax,SDDW1		; Type bits are in here
	shr	eax,8			; Type info in low 5 bits
	and	eax,0000001Fh		; Mask to type
	btr	eax,4			; Test and clear System bit
	jc	short SDSetDesc 	; Descriptor is a code or data segment
	cmp	SysTypeTable[eax],1	; Special check on SYSTEM types?
	jnz	short SD12		; No
	testmem SDflags,PageFrmInst	; Allowed?
	jnz	short SDSetDesc 	; Yes, OK
SD12:
	cmp	SysTypeTable[eax],0	; Valid system type?
IFDEF DEBUG
	jz	short SDSetDesc
	debug_out "Invalid system descriptor type #eax _SetDescriptor"
ENDIF
	jnz	short SDFail		; No
SD15:
	jmp	short SDSetDesc

SDLDT:
	mov	eax,SDDW1		; Type bits are in here
	shr	eax,8			; Type info in low 5 bits
	and	eax,0000001Fh		; Mask to type
	btr	eax,4			; Test and clear System bit
	jnc	short SDFailL		; System types not allowed in the LDT
SDSetDesc:
	mov	edx,SDDW1
	mov	eax,SDDW2
	pushfd
	cli
	mov	dword ptr [esi],eax
	mov	dword ptr [esi+4],edx
	popfd
	xor	eax,eax
	dec	eax
SDDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

SDFailL:
	debug_out "Bad LDT descriptor type _SetDescriptor"
SDFail:
	xor	eax,eax
	jmp	SDDone

EndProc _SetDescriptor


;**
;
; Get_LDT_Base_Sel
;
;   Internal VMM call used by Int2FAPI to obtain the LDT selector.
;
BeginProc Get_LDT_Base_Sel, Public

	mov	ax,word ptr [LDT_Selector]
	or	ax,TABLE_MASK + App_Priv_Level ; Return selector of LDT itself
	ret

EndProc Get_LDT_Base_Sel


VMM_CODE_ENDS

VMM_ICODE_SEG

;**
;
; SetGlobal_DevVMBitArr - Set Global_DevVMBitArr from DevVMPages
;
; ENTRY:
;	None
;
; EXIT:
;	None
;
; USES:
;	C standard
;
BeginProc SetGlobal_DevVMBitArr,PUBLIC

	enter	0,0

	push	edi
	push	esi
	push	ebx
    ;
    ; set all of the bits in the global bit array
    ;
	mov	edi,offset32 Global_DevVMBitArr
	mov	ecx,(SIZE CB_DevVMBitArr)/4
	xor	eax,eax
	dec	eax
	cld
	rep	stosd

	mov	esi,offset32 DevVMPages
	mov	ecx,NOWRAP_MAX_V86_PAGE ; This many pages
	xor	edx,edx 		; Starting in dword 0
	xor	ebx,ebx 		; Starting at bit 0
SDVBALoop:
	testmem [esi.Dev_VM_Flags],Dev_VM_AllocedGlobal
	jnz	short SDVBAIsGlbl
	btr	dword ptr Global_DevVMBitArr[edx*4],ebx
SDVBAIsGlbl:
	add	esi,SIZE Dev_VM_Page_Struc
	inc	ebx
	cmp	ebx,32
	jb	short SDVBANxtBit
	xor	ebx,ebx 		; Back to bit 0
	inc	edx			; In next dword
SDVBANxtBit:
	loop	SDVBALoop
    ;
    ; Now reset things in the Control block
    ;
	mov	esi,offset32 Global_DevVMBitArr
	mov	edi,[SYS_VM_Handle]
	lea	edi,[edi.CB_DevVMBitArr]
	mov	ecx,(SIZE CB_DevVMBitArr)/4
	cld
	rep	movsd
SDVBADone:
	pop	ebx
	pop	esi
	pop	edi
	leave
	ret

EndProc SetGlobal_DevVMBitArr

;
; _Allocate_Device_CB_Area
;
;  Allocate a piece of the control block
;
;
BeginProc _Allocate_Device_CB_Area,SERVICE

	enter	0,0

ADCBAnBytes   equ  dword ptr [ebp+8]	   ; Number of bytes
ADCBAflags    equ  dword ptr [ebp+12]	   ; Flags

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	cmp	ADCBAflags,0
	jz	short ADCBA10
	debug_out "Non-zero flags _Allocate_Device_CB_Area"
ADCBA10:
ENDIF

	mov	ecx,ADCBAnBytes
	add	ecx,3
	and	ecx,11111111111111111111111111111100b

	mov	esi,[VMCBEndOff]	; Current end of CB
	add	esi,ecx 		; Alloc this much
	add	esi,0FFFh		; Round up to page
	shr	esi,12			; Convert to # pages
	cmp	esi,[VMCBSize]		; Alloc fits in current CB?
	jbe	DEBFAR ADCBASallo	; Yes, simple case
	inc	esi			; VMCBSize does not include page table
					;	which is part of the CB handle
	cmp	esi,CBReservedPages	; Room at Lin map?
IFDEF DEBUG
	jbe	short ADCBA20
	debug_out "CBReservedPages too small _Allocate_Device_CB_Area"
ADCBA20:
ENDIF
	ja	DEBFAR ADCBAFail	; No,fail
	push	ecx			; Save rounded size of new CB object
	VMMCall _PageReAllocate,<[VM1CBHand],esi,PageFrmHeap>
	pop	ecx			; Recover rounded size of new CB object
	or	eax,eax 		; Grow Worked?
IFDEF DEBUG
	jnz	short ADCBA30
	debug_out "ReAlloc failed _Allocate_Device_CB_Area"
ADCBA30:
ENDIF
	jz	short ADCBAFail 	; No,fail
IFDEF DEBUG
	cmp	eax,[VM1CBHand]
	jz	short HAGD1
	debug_out "Growing CB returned different handle"
HAGD1:
ENDIF
	dec	esi			; VMCBSize does not include page table
					;	which is part of the CB handle
	mov	[VMCBSize],esi		; New size

ADCBASallo:
	mov	edi,[VMCBEndOff]	; Return value
	add	[VMCBEndOff],ecx	; Do the allocation
    ;
    ; Zero INIT the memory in the CB
    ;
	mov	esi,edi 		; Save return
	add	edi,[SYS_VM_Handle]	; Point at area in CB
	shr	ecx,2			; Know this is a mult of 4
	xor	eax,eax
	cld
	rep	stosd
	mov	eax,esi 		; Return value
ADCBADone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

ADCBAFail:
	xor	eax,eax
	jmp	short ADCBADone

EndProc _Allocate_Device_CB_Area

;
; _Allocate_Global_V86_Data_Area
;
;  Allocate a piece of the VMCOMMON area
;
;
BeginProc _Allocate_Global_V86_Data_Area,SERVICE

	enter	0,0

AGVDAnBytes   equ  dword ptr [ebp+8]	   ; Number of bytes
AGVDAflags    equ  dword ptr [ebp+12]	   ; Flags

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	mov	eax,AGVDAflags
	test	eax,(NOT(GVDAWordAlign+GVDADWordAlign+GVDAParaAlign+GVDAPageAlign+GVDAInstance+GVDAZeroInit+GVDAReclaim+GVDAInquire+GVDAHighSysCritOK))
	jz	short AGVDA10
	debug_out "Bad flag bits set _Allocate_Global_V86_Data_Area"
AGVDA10:
	and	eax,GVDAWordAlign+GVDADWordAlign+GVDAParaAlign+GVDAPageAlign
	or	eax,eax
	jz	short AGVDA20
	cmp	eax,GVDAWordAlign
	jz	short AGVDA20
	cmp	eax,GVDADWordAlign
	jz	short AGVDA20
	cmp	eax,GVDAParaAlign
	jz	short AGVDA20
	cmp	eax,GVDAPageAlign
	jz	short AGVDA20
	debug_out "More than one align bit set _Allocate_Global_V86_Data_Area"
AGVDA20:
	cmp	eax,GVDAPageAlign
	jnz	short AGVDA22
	testmem AGVDAnBytes,00000FFFh
	jz	short AGVDA23
	debug_out "GVDAPageAlign speced but nBytes not mult of 4k _Allocate_Global_V86_Data_Area"
	jmp	short AGVDA23

AGVDA22:
	testmem AGVDAflags,GVDAReclaim
	jz	short AGVDA23
	debug_out "GVDAReclaim speced but not GVDAPageAlign _Allocate_Global_V86_Data_Area"
AGVDA23:
ENDIF
    ;
    ; Make sure the Temp_V86_Data_Area is not outstanding
    ;
	cmp	[TempAreaLockCnt],0
IFDEF DEBUG
	jz	short AGVDA25
	debug_out "Temp_V86_Data_area outstanding _Allocate_Global_V86_Data_Area"
AGVDA25:
ENDIF
	jnz	AGVDAFail
    ;
    ; We CANNOT allow both the GVDAInstance and GVDAReclaim bits to be set
    ;
	mov	eax,AGVDAflags
	testreg eax,GVDAPageAlign
	jz	short AGVDANotPaAlgn1
	and	eax,GVDAInstance+GVDAReclaim
	cmp	eax,GVDAInstance+GVDAReclaim
IFDEF DEBUG
	jne	short AGVDA26
	debug_out "BOTH GVDAInstance and GVDAReclaim set, not allowed _Allocate_Global_V86_Data_Area"
AGVDA26:
ENDIF
	je	AGVDAFail
AGVDANotPaAlgn1:
    ;
    ; First see if there is room in one of the Low regions.
    ;
	mov	ecx,MAXLOWREGIONS
	xor	edx,edx
	testmem AGVDAflags,GVDAInquire
	jnz	short AGVDAChkLwStrt
	mov	edx,AGVDAnBytes
	or	edx,edx
IFDEF DEBUG
	jnz	short AGVDA30
	debug_out "Zero count _Allocate_Global_V86_Data_Area"
AGVDA30:
ENDIF
	jz	AGVDAFail
AGVDAChkLwStrt:
	mov	ebx,offset32 GVDALowList

	call	CheckExtraRegion

	jnc	AGVDALwGot
AGVDANoLw:
    ;
    ; Nothing in low regions. Check out round regions
    ;
	mov	ecx,MAXROUNDREGIONS
	mov	ebx,offset32 AGVDARoundList

	call	CheckExtraRegion

	jnc	AGVDARndGot
    ;
    ; Nothing in low regions, or round regions. Check out at First_VM_Page
    ;
	mov	esi,edx 		; Set Inquire return
	testmem AGVDAflags,GVDAInquire
	jnz	AGVDASetRet
	mov	esi,[FVMPCurLoc]
	or	esi,esi
	jz	AGVDAIFVM
AGVDAdoFVM:
	testmem AGVDAflags,(GVDAWordAlign+GVDADWordAlign+GVDAParaAlign+GVDAPageAlign)
	jz	DEBFAR AGVDABalg	; Byte aligment, OK
	testmem AGVDAflags,GVDAWordAlign
	jz	short AGVDACDWAlg
AGVDAWAlg:
	inc	esi
	and	esi,11111111111111111111111111111110b
	jmp	DEBFAR AGVDABalg

AGVDACDWAlg:
	testmem AGVDAflags,GVDADWordAlign
	jz	short AGVDAPAlg
AGVDADWAlg:
	add	esi,3
	and	esi,11111111111111111111111111111100b
	jmp	short AGVDABalg

AGVDAPAlg:
	testmem AGVDAflags,GVDAParaAlign
	jz	short AGVDAPgAlg
	add	esi,15
	and	esi,11111111111111111111111111110000b
	jmp	short AGVDABalg

AGVDAPgAlg:
	mov	edi,[MMGR_MinPgPage]
	shl	edi,12			; Page to Lin addr
	cmp	esi,edi 		; Too low?
	jae	short AGVD100		; No, OK
	trace_out "FirstV86Page < MMGR_MinPgPage _Allocate_Global_V86_Data_Area"
	testmem AGVDAflags,GVDAReclaim	; Recliam?
	jz	short AGVD100		; No, OK
	trace_out "    Moving FirstV86Page up to MMGR_MinPgPage for Reclaim Page align allo"
    ;
    ; Page aligned RECLAIM regions must be above MMGR_MinPgPage so that they
    ;	can be MapIntoV86ed. Create a round region to move us up to
    ;	MMGR_MinPgPage
    ;
	push	esi
	sub	edi,esi 		; How far off we are.
	add	esi,edi
	push	edi
	call	SetRoundRegion
AGVD100:
	testreg esi,00000FFFh		; Page aligned?
	jz	short AGVDABalg 	; Yes OK
	push	esi
	mov	edi,esi
	add	esi,00FFFh		; Round up
	and	esi,0FFFFF000h
	and	edi,00000FFFh
	sub	edi,4096
	neg	edi			; This is how far off we were
	push	edi
	call	SetRoundRegion
AGVDABalg:
	mov	eax,esi
	add	eax,AGVDAnBytes 	; End linear (new start)
	cmp	eax,[FVMPCurLim]
	jbe	DEBFAR AGVDADoFVMAllo
	mov	edx,eax
	sub	edx,[FVMPCurLim]
	add	edx,0FFFh
	shr	edx,12
	mov	ecx,edx
	add	edx,[First_VM_Page]
	cmp	edx,[VM1BaseMapLPage]
IFDEF DEBUG
	jb	short AGVDA40
	debug_out "Tried to move First_VM_Page to VM1BaseMapLPage 2 _Allocate_Global_V86_Data_Area"
AGVDA40:
ENDIF
	jae	AGVDAFail
    ;
    ; Check if we've run up to device reserved pages.
    ;
	push	eax
	push	edx
	mov	eax,edx
	and	eax,01Fh		; MOD 32 for Bit index
	shr	edx,5			; / 32 for dword index
	bt	dword ptr Global_DevVMBitArr[edx*4],eax
IFDEF DEBUG
	jnc	short AGVDA50
	debug_out "Ran into Global Dev_VM Pages 2 _Allocate_Global_V86_Data_Area"
AGVDA50:
ENDIF
	pop	edx
	pop	eax
	jc	AGVDAFail

	mov	[First_VM_Page],edx
	shl	ecx,12
	add	[FVMPCurLim],ecx
AGVDADoFVMAllo:
	mov	[FVMPCurLoc],eax
	jmp	short AGVDAIni

AGVDARndGot:
	mov	eax,esi
	add	eax,AGVDAnBytes 	; End linear (new start)
	mov	ecx,eax
	xchg	eax,[ebx.RSStrtLin]	; Set new start, get old
	sub	ecx,eax 		; Amount we allocated
	sub	[ebx.RSCnt],ecx
	jnc	short AGVDAIni
	debug_out "Round region count went through 0 _Allocate_Global_V86_Data_Area"
	mov	[ebx.RSCnt],0
	jmp	short AGVDAIni


AGVDALwGot:
	mov	eax,esi
	add	eax,AGVDAnBytes 	; End linear (new start)
	mov	ecx,eax
	xchg	eax,[ebx.LRStrtLin]	; Set new start, get old
	sub	ecx,eax 		; Amount we allocated
	sub	[ebx.LRCnt],ecx
	jnc	short AGVDAIni
	debug_out "Low region count went through 0 _Allocate_Global_V86_Data_Area"
	mov	[ebx.LRCnt],0
AGVDAIni:
    ;
    ; ESI points to start of region
    ; Check for Zero init
    ;
	testmem AGVDAflags,GVDAZeroInit
	jz	short AGVDAChkReclaim
	mov	edi,esi
	xor	eax,eax
	mov	ecx,AGVDAnBytes
	cld
	rep	stosb
    ;
    ; ESI points to start of region
    ; Check for Page align reclaim
    ;
AGVDAChkReclaim:
	testmem AGVDAflags,GVDAPageAlign
	jz	DEBFAR AGVDAChkInst
	testmem AGVDAflags,GVDAReclaim
	jz	DEBFAR AGVDAChkInst
	mov	ecx,AGVDAnBytes
	shr	ecx,12			; Size in bytes to size in pages
	or	ecx,ecx
	jz	DEBFAR AGVDAChkInst
	mov	edx,esi
;;;;	    shr     edx,12		    ; To page number
;;;;	    shl     edx,2		    ; 4 bytes per PTE
;;;; combine above
	shr	edx,10
	mov	ebx,[SYS_VM_Handle]
	add	edx,[ebx.CB_PgTable_ptr]; EDX = linear addr of first PTE
	mov	edi,[NulPageHandle]
IFDEF DEBUG
	Assert_Mem_Handle edi
	jnc	short SHL25
	debug_out "Bad NUL handle #edi _Allocate_Global_V86_Data_Area"
SHL25:
ENDIF
	mov	edi,[edi.HandFTEPtr]
	mov	edi,[edi.FTEPhysEntry]	; Phys entry for NUL page
AGVDASetNulLp:
	mov	eax,dword ptr [edx]
	testreg eax,P_PRES
	jz	short AGVDASkip
	mov	dword ptr [edx],edi	; Map NUL page
	push	edi
	push	edx
	mov	edi,eax 		; edi is address
	xor	edx,edx 		; Page was "locked"
	call	PutOnFreeSort
	pop	edx
	pop	edi
AGVDASkip:
	add	edx,4
	loop	AGVDASetNulLp
	mov	eax,cr3
	mov	cr3,eax
    ;
    ; ESI points to start of region
    ; Check for Instance item
    ;
AGVDAChkInst:
	testmem AGVDAflags,GVDAInstance
	jz	short AGVDASetRet
    ;
    ; Allocate instance structure on heap
    ;
	call	AGVDAllocInstanceStruc
	jc	DEBFAR AGVDAFail
    ;
    ; Set instance structure
    ;
	mov	[edi.InstLinAddr],esi
	mov	eax,AGVDAnBytes
	mov	[edi.InstSize],eax
	mov	[edi.InstType],ALWAYS_Field
    ;
    ; Tell Instance data manager about it
    ;
	VMMCall _AddInstanceItem,<edi,0>
	or	eax,eax
	jz	DEBFAR AGVDAFail
AGVDASetRet:
	mov	eax,esi 	; Set return
AGVDADone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

AGVDAIFVM:
	mov	esi,AGVDAnBytes
	add	esi,0FFFh
	shr	esi,12
	mov	ecx,esi
	add	esi,[First_VM_Page]
	cmp	esi,[VM1BaseMapLPage]
IFDEF DEBUG
	jb	short AGVDA200
	debug_out "Tried to move FirstV86Page to VM1BaseMapLPage 1 _Allocate_Global_V86_Data_Area"
AGVDA200:
ENDIF
	jae	short AGVDAFail
    ;
    ; Check if we've run up to device reserved pages.
    ;
	mov	eax,esi
	mov	edx,esi
	and	eax,01Fh		; MOD 32 for Bit index
	shr	edx,5			; / 32 for dword index
	bt	dword ptr Global_DevVMBitArr[edx*4],eax
IFDEF DEBUG
	jnc	short AGVDA210
	debug_out "Ran into Global Dev_VM Pages 1 _Allocate_Global_V86_Data_Area"
AGVDA210:
ENDIF
	jc	short AGVDAFail

	xchg	esi,[First_VM_Page]
	shl	esi,12
	mov	[FVMPCurLoc],esi
	shl	ecx,12
	add	ecx,esi
	mov	[FVMPCurLim],ecx
	jmp	AGVDAdoFVM

AGVDAFail:
	xor	eax,eax
	jmp	AGVDADone

EndProc _Allocate_Global_V86_Data_Area

;**
;
; CheckExtraRegion
;
; ENTRY:
;	EBX -> to start of an array of LowRegion_Struc
;	ECX = Size of the array in entries
;	EDX = Desired size for region (or biggest one so far if GVDAInquire)
;	EBP -> _Allocate_Global_V86_Data_Area stack frame
;	    CALLABLE ONLY FROM _Allocate_Global_V86_Data_Area
; EXIT:
;	Carry Set
;	    If GVDAInquire
;		EDX = Size of largest available region
;	    Else
;		No regions satisfy request.
;	Carry Clear
;	    ESI -> Linear address of region which satisfies request.
;	    NOTE THAT NO ADJUSTMENT TO LowRegion_Struc HAS BEEN MADE!
;	      NOTE HOWEVER THAT IN THE CASE OF A PAGE ALIGNED ALLOCATION
;	      A NEW ROUND REGION MAY BE SET UP
;	    EBX -> LowRegion_Struc in array that satisfies request.
; USES:
;	FLAGS,EAX,EBX,ECX,ESI,EDI, EDX(if GVDAInquire)
;
BeginProc CheckExtraRegion

.erre (SIZE LowRegion_Struc) EQ (SIZE Rounding_Struc)

.erre LRStrtLin EQ RSStrtLin
.erre LRCnt	EQ RSCnt

CERChkReg:
	testmem AGVDAflags,GVDAInquire
	jz	short CERNotInq1
	cmp	edx,[ebx.LRCnt] 	; Bigger than one we already have?
	jae	CERRegSkp		; No, skip
	jmp	short CERAlChk1

CERNotInq1:
	cmp	edx,[ebx.LRCnt] 	; Possible?
	ja	CERRegSkp		; No
CERAlChk1:
    ;
    ; Check if we should ignore this region because it's HIGH and we're still
    ;	at SYS_Critical_Init (memory for a high global v86 data area may not
    ;	be mapped yet during SYS_Critical_Init).
    ;
	mov	esi,[ebx.LRStrtLin]
	testmem AGVDAflags,GVDAHighSysCritOK	; Caller says OK?
	jnz	short CERRegOK		; Yes.
	cmp	[Ring0V86MapBase],0	; At SYS_Critical_Init?
	jne	short CERRegOK		; No, OK
	push	esi
	shr	esi,12
	cmp	esi,[Last_VM_Page]	; High memory region?
	pop	esi
	ja	CERRegSkp		; Yes, don't consider it
    ;
    ; Check alignment rounds
    ;
CERRegOK:
	testmem AGVDAflags,(GVDAWordAlign+GVDADWordAlign+GVDAParaAlign+GVDAPageAlign)
	jz	CERRegGotChkInq 	; Byte aligment, OK
	testmem AGVDAflags,GVDAWordAlign
	jz	short CERCDWAl
CERWAlign:
	testreg esi,01b 		; Word aligned?
	jz	CERRegGotChkInq 	; Yes, OK
	inc	esi			; Round up to word align
	mov	eax,[ebx.LRCnt]
	dec	eax			; Size less because of round
	testmem AGVDAflags,GVDAInquire
	jz	short CERNotInq2
	cmp	edx,eax 		; New cand bigger?
	jae	CERRegSkp		; No
	mov	edx,eax 		; Set new max size
	jmp	CERRegSkp		; Next

CERNotInq2:
	cmp	edx,eax 		; Still OK?
	jbe	CERRegGot		; Yes
	jmp	CERRegSkp		; No

CERCDWAl:
	testmem AGVDAflags,GVDADWordAlign
	jz	short CERPAlign
CERDWAlign:
	testreg esi,011b		; DWord aligned?
	jz	CERRegGotChkInq 	; Yes, OK
	mov	edi,esi
	add	esi,3			; Round up
	and	esi,11111111111111111111111111111100b
	and	edi,011b
	sub	edi,4
	neg	edi			; This is how far off we were
	mov	eax,[ebx.LRCnt]
	sub	eax,edi 		; Size less because of round
	jb	CERRegSkp		; Ooops, went negative, no good
	testmem AGVDAflags,GVDAInquire
	jz	short CERNotInq3
	cmp	edx,eax 		; New cand bigger?
	jae	CERRegSkp		; No
	mov	edx,eax 		; Set new max size
	jmp	CERRegSkp		; Next

CERNotInq3:
	cmp	edx,eax 		; Still OK?
	jbe	CERRegGot		; Yes
	jmp	CERRegSkp		; No

CERPAlign:
	testmem AGVDAflags,GVDAParaAlign
	jz	short CERPgAlign
	testreg esi,01111b		; Para aligned?
	jz	CERRegGotChkInq 	; Yes, OK
	mov	edi,esi
	add	esi,15			; Round up
	and	esi,11111111111111111111111111110000b
	and	edi,01111b
	sub	edi,16
	neg	edi			; This is how far off we were
	mov	eax,[ebx.LRCnt]
	sub	eax,edi 		; Size less because of round
	jb	short CERRegSkp 	; Ooops, went negative, no good
	testmem AGVDAflags,GVDAInquire
	jz	short CERNotInq4
	cmp	edx,eax 		; New cand bigger?
	jae	short CERRegSkp 	; No
	mov	edx,eax 		; Set new max size
	jmp	short CERRegSkp 	; Next

CERNotInq4:
	cmp	edx,eax 		; Still OK?
	jbe	short CERRegGot 	; Yes
	jmp	short CERRegSkp 	; No

CERPgAlign:
	mov	edi,[MMGR_MinPgPage]
	shl	edi,12			; Page to Lin addr
	cmp	esi,edi 		; Too low?
	jae	short CERPOk		; No, ok
	testmem AGVDAflags,GVDAReclaim	; Reclaim?
	jnz	short CERRegSkp 	; Yes, ignore block
CERPOk:
	testreg esi,00000FFFh		; Page aligned?
	jz	short CERRegGotChkInq	; Yes, OK
	push	esi
	mov	edi,esi
	add	esi,00FFFh		; Round up
	and	esi,0FFFFF000h
	and	edi,00000FFFh
	sub	edi,4096
	neg	edi			; This is how far off we were
	mov	eax,[ebx.LRCnt]
	sub	eax,edi 		; Size less because of round
	jb	short CERRegSkpP	; Ooops, went negative, no good
	testmem AGVDAflags,GVDAInquire
	jz	short CERNotInq5
	cmp	edx,eax 		; New cand bigger?
	jae	short CERRegSkpP	; No
	mov	edx,eax 		; Set new max size
	jmp	short CERRegSkpP	; Next

CERNotInq5:
	cmp	edx,eax 		; Still OK?
	ja	short CERRegSkpP	; No
	push	edi
	call	SetRoundRegion
	jmp	short CERRegGot

CERRegSkpP:
	add	esp,4			; Chuck saved value
CERRegSkp:
	add	ebx,SIZE LowRegion_Struc
	dec	ecx
	jnz	CERChkReg		; Too far for LOOP
CERNoReg:
	stc
CERRegDone:
	ret

CERRegGot:
	clc
	jmp	short CERRegDone

CERRegGotChkInq:
	testmem AGVDAflags,GVDAInquire
	jz	short CERRegGot
	cmp	edx,[ebx.LRCnt] 	; New cand bigger?
	jae	CERRegSkp		; No
	mov	edx,[ebx.LRCnt] 	; Set new max size
	jmp	CERRegSkp		; Next

EndProc CheckExtraRegion

;
; _Add_Global_V86_Data_Area
;
;  Add a piece of the VMCOMMON area
;
;
BeginProc _Add_Global_V86_Data_Area,SERVICE

	enter	0,0

AdGVDALadd     equ  dword ptr [ebp+8]	    ; Lin addr
AdGVDAnBytes   equ  dword ptr [ebp+12]	    ; Number of bytes
AdGVDAflags    equ  dword ptr [ebp+16]	    ; Flags

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	cmp	AdGVDAflags,0
	je	short AdGVDA10
	debug_out "Non zero flags _Add_global_V86_Data_Area"
AdGVDA10:
ENDIF
    ;
    ; Validate the range
    ;
	mov	eax,AdGVDALadd		; First byte of region
	mov	ecx,AdGVDAnBytes
	or	ecx,ecx
IFDEF DEBUG
	jnz	short AdGVDA20
	debug_out "Zero nBytes _Add_global_V86_Data_Area"
AdGVDA20:
ENDIF
	jz	DEBFAR AdGVDAFail
	add	ecx,eax
	dec	ecx			; Last byte of region
	shr	eax,12			; First Page of region
	shr	ecx,12			; Last Page of region
	cmp	eax,[Last_VM_Page]
	ja	short AdGVDAChkEndHi
	cmp	ecx,[First_VM_page]
	jbe	short AdGVDARngOK
	debug_out "#EAX - #ECX is at least partly between First/LastV86Page _Add_global_V86_Data_Area"
	jmp	short AdGVDAFail

AdGVDAChkEndHi:
	cmp	ecx,100h
IFDEF DEBUG
	jb	short AdGVDA40
	debug_out "#EAX - #ECX ends >= Page 100h _Add_global_V86_Data_Area"
AdGVDA40:
ENDIF
	jae	short AdGVDAFail
AdGVDARngOK:
	mov	eax,AdGVDALadd
	mov	edx,AdGVDAnBytes
	mov	ecx,MAXLOWREGIONS
	mov	ebx,offset32 GVDALowList
AdGVDAChkReg:
	cmp	[ebx.LRCnt],0		; Unused (empty) region?
	jne	short AdGVDASkip	; No
	mov	[ebx.LRStrtLin],eax
	mov	[ebx.LRCnt],edx
	jmp	short  AdGVDAOk

AdGVDASkip:
	add	ebx,SIZE LowRegion_Struc
	loop	AdGVDAChkReg
	debug_out "No available space in GVDALowList _Add_global_V86_Data_Area"
	jmp	short AdGVDAFail

AdGVDAOk:
	xor	eax,eax
	inc	eax
AdGVDADone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

AdGVDAFail:
	xor	eax,eax
	jmp	short AdGVDADone

EndProc _Add_Global_V86_Data_Area


;
; _Allocate_Temp_V86_Data_Area
;
;  Allocate a piece of the VMCOMMON area for TEMP INIT use
;
;
BeginProc _Allocate_Temp_V86_Data_Area,SERVICE

	enter	0,0

ATVDAnBytes   equ  dword ptr [ebp+8]	   ; Number of bytes
ATVDAflags    equ  dword ptr [ebp+12]	   ; Flags

	push	esi
	push	edi
	push	ebx

IFDEF DEBUG
	cmp	ATVDAflags,0
	jz	short ATVDA10
	debug_out "Non-zero flags _Allocate_Temp_V86_Data_Area"
ATVDA10:
	cmp	ATVDAnBytes,0
	jnz	short ATVDA15
	debug_out "Zero count _Allocate_Temp_V86_Data_Area"
ATVDA15:
ENDIF

	cmp	[TempAreaLockCnt],0
IFDEF DEBUG
	jz	short ATVDA20
	debug_out "Temp_V86_Data_area outstanding _Allocate_Temp_V86_Data_Area"
ATVDA20:
ENDIF
	jnz	short ATVDAFail

	mov	esi,ATVDAnBytes
	add	esi,0FFFh
	shr	esi,12
	mov	ecx,esi
	add	esi,[First_VM_Page]
	cmp	esi,[VM1BaseMapLPage]
IFDEF DEBUG
	jbe	short ATVDA30
	debug_out "ATVDAnBytes FirstV86Page > VM1BaseMapLPage _Allocate_Temp_V86_Data_Area"
ATVDA30:
ENDIF
	ja	short ATVDAFail
	mov	esi,[First_VM_Page]
	shl	esi,12			; This is Paragraph aligned
	inc	[TempAreaLockCnt]
ATVDAIni:
    ;
    ; ESI points to start of region
    ;	Zero init
    ;
	mov	edi,esi
	xor	eax,eax
	mov	ecx,ATVDAnBytes
	cld
	Begin_Touch_1st_Meg
	rep	stosb
	End_Touch_1st_Meg

	mov	eax,esi 	; Set return
ATVDADone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

ATVDAFail:
	xor	eax,eax
	jmp	short ATVDADone

EndProc _Allocate_Temp_V86_Data_Area

;
; _Free_Temp_V86_Data_Area
;
;  free the Allocate_Temp_V86_Data_Area memory
;
;
BeginProc _Free_Temp_V86_Data_Area,SERVICE

	enter	0,0

	push	esi
	push	edi
	push	ebx

	cmp	[TempAreaLockCnt],1
IFDEF DEBUG
	jae	short FTVDA10
	debug_out "Temp_V86_Data_area not allocated _Free_Temp_V86_Data_Area"
FTVDA10:
	je	short FTVDA20
	debug_out "Temp_V86_Data_area Count > 1 _Free_Temp_V86_Data_Area"
FTVDA20:
ENDIF
	jb	short FTVDAFail

	dec	[TempAreaLockCnt]
	xor	eax,eax
	dec	eax			; Success
FTVDADone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

FTVDAFail:
	xor	eax,eax
	jmp	short FTVDADone

EndProc _Free_Temp_V86_Data_Area


;******************************************************************************
;
;   AGVDAllocInstanceStruc - Allocate an instance structure for
;		_Allocate_Global_V86_Data_Area on the heap.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry Clear
;	    EDI -> Instance structure
;	      InstLink fields zeroed
;	Carry Set
;	    Instance structure could not be allocated
;
;   USED:   EAX, EDX, EDI, FLAGS
;
;------------------------------------------------------------------------------
BeginProc AGVDAllocInstanceStruc

	push	ecx
	push	ebx
	push	esi
AGVDAISAllo:
	mov	edi,[InstAGVDAHpCurrLoc]
	or	edi,edi
	jz	short AGVDAISAllocHp
	mov	eax,edi
	add	eax,SIZE InstDataStruc
	cmp	eax,[InstAGVDAHpLimit]
	ja	short AGVDAISAllocHp
	mov	[InstAGVDAHpCurrLoc],eax
;; Don't need this because block is HeapZeroInited
;;	  mov	  [edi.InstLinkF],0
;;	  mov	  [edi.InstLinkB],0
AGVDAISOk:
	clc
AGVDAISExit:
	pop	esi
	pop	ebx
	pop	ecx
	ret

AGVDAISAllocHp:
	xor	eax,eax
	mov	[InstAGVDAHpCurrLoc],eax
	mov	[InstAGVDAHpLimit],eax
	mov	edi,offset32 InstAGVDAHArray
	mov	ecx,MaxAGVDAInstH
AGVDAISFndLP:
	cmp	dword ptr [edi],0
	jz	short AGVDAISHHnd
	add	edi,4
	loop	AGVDAISFndLP
	debug_out "AGVDAllocInstanceStruc ran out of InstAGVDAHArray"
AGVDAISErr:
	stc
	jmp	short AGVDAISExit

AGVDAISHHnd:
; edi is spot in InstAGVDAHArray to put heap handle
	mov	ebx,SIZE InstDataStruc
	mov	eax,NumInstBlock
	mul	ebx
	cmp	eax,4096-4		; Heap allows this many?
	ja	short AGVDAISComputeMax
AGVDAISBCnt:
	mov	esi,eax
	VMMCall _HeapAllocate,<esi,HeapZeroInit>
	or	eax,eax
IFDEF DEBUG
	jnz	short AGVDAIS10
	debug_out "AGVDAllocInstanceStruc HeapAllocate failed"
AGVDAIS10:
ENDIF
	jz	short AGVDAISErr
	mov	[InstAGVDAHpCurrLoc],eax
	mov	[edi],eax
	add	eax,esi 		; Pointer to end of block
	mov	[InstAGVDAHpLimit],eax
	jmp	AGVDAISAllo

AGVDAISComputeMax:
	xor	edx,edx
	mov	eax,4096-4
	div	ebx			; EAX is # of structs in MAX heap alloc
	mul	ebx			; EAX is # of bytes in this many structs
	jmp	short AGVDAISBCnt

EndProc AGVDAllocInstanceStruc


;******************************************************************************
;
;   AGVDAHFree - Free AGVDA heap objects allocated for instance structures
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry Clear
;
;   USED: 'C' Standard, EAX,ECX,EDX,FLAGS
;
;------------------------------------------------------------------------------
BeginProc AGVDAHFree,PUBLIC

	push	esi
	push	edi
	push	ebx

	mov	esi,offset32 InstAGVDAHArray
	mov	ebx,MaxAGVDAInstH ; Use register preserved across C calls
AGVDAHLp:
	cld
	lodsd
	or	eax,eax
	jz	short AGVDAHNoHand
	VMMCall _HeapFree,<eax,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short AGVDAH10
	debug_out "AGVDAHFree heap free failed dword at #esi"
AGVDAH10:
ENDIF
AGVDAHNoHand:
	dec	ebx
	jnz	short AGVDAHLp
	clc			; NOTE: DEC does not effect carry!!!!!
	pop	ebx
	pop	edi
	pop	esi
	ret

EndProc AGVDAHFree


;******************************************************************************
;
;   SetRoundRegion(Size,Laddr)
;
;   ENTRY:
;	Size = Size in bytes
;	Laddr = linear address of round region
;
;   NOTE:
;	Non-Standard 'C' proc. Pops arguments, only modifies flags
;
;   EXIT:
;	None
;
;   USED: FLAGS
;
;------------------------------------------------------------------------------
BeginProc SetRoundRegion

	enter	0,0

SRRSize     equ     dword ptr [ebp+8]
SRRLaddr    equ     dword ptr [ebp+12]

	pushad
	cmp	SRRSize,16
	jb	short SRRDone
	mov	esi,offset32 AGVDARoundList
	mov	ecx,MAXROUNDREGIONS
	xor	eax,eax
SRRFndFreeLp:
	cmp	[esi.RSCnt],eax
	jnz	short SRRSkip
	mov	eax,SRRSize
	mov	[esi.RSCnt],eax
	mov	eax,SRRLaddr
	mov	[esi.RSStrtLin],eax
	jmp	short SRRDone

SRRSkip:
	add	esi,SIZE Rounding_Struc
	loop	SRRFndFreeLp
	debug_out "Need to increase MAXROUNDREGIONS _Allocate_Global_V86_Data_Area"
SRRDone:
	popad
	leave
	ret	8

EndProc SetRoundRegion


;**
;
; Mem_DEVV86_Set_Low_SYS - Set pages from 0 to First_VM_Page in DevVMPages array
;			  as system owned pages
;
; ENTRY:
;	None
;
; EXIT:
;	None
;
; USES:
;	C standard
;
BeginProc Mem_DEVV86_Set_Low_SYS,PUBLIC

	enter	0,0

	push	esi
	push	edi
	push	ebx

	mov	ecx,[First_VM_Page]		; This many pages
	mov	edi,offset32 DevVMPages    ; Starting at page 0
MSSLLoop:
	testmem [edi.Dev_VM_Flags],Dev_VM_AllocedToDev
IFDEF DEBUG
	jz	short MSSL10
	debug_out "Dev_VM_Page_Struc at #edi < FirstV86Page is dev alloced"
MSSL10:
ENDIF
	jnz	short MSSLFatal
    ; Set owned by MMGR
	setflag [edi.Dev_VM_Flags],(Dev_VM_SYSPage+Dev_VM_RAMPage)
MSSLSkip:
	add	edi,SIZE Dev_VM_Page_Struc
	loop	MSSLLoop
MSSLDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

MSSLFatal:
	debug_out "Some device has Device_V86_Page_Alloced below final FirstV86Page Mem_Scan_Set_Low_SYS"

	FATAL_ERROR

EndProc Mem_DEVV86_Set_Low_SYS


;**
;
; Mem_Init_Dev_V86 - Initialize DEV V86 page ownership
;
;
; ENTRY:
;	None
;
; EXIT:
;	None
;
; USES:
;	C standard
;
BeginProc Mem_Init_Dev_V86,PUBLIC

    ;
    ; Set pages from 0 -> (current) First_VM_Page as owned by MMGR
    ;
	call	Mem_DEVV86_Set_Low_SYS
    ;
    ; Set pages from First_VM_Page -> Last_VM_Page as unowned RAM pages
    ;
	mov	ecx,[Last_VM_Page]
	inc	ecx
	mov	edi,[First_VM_Page]
	sub	ecx,edi 		; This many pages

	PageToDVMPPtr edi,eax

Setpg1Lp:
	mov	[edi.Dev_VM_Flags],Dev_VM_RAMPage
	add	edi,SIZE Dev_VM_Page_Struc
	loop	Setpg1Lp
    ;
    ; Set pages from Greater of Last_VM_Page or A0 -> C0 as unowned Video pages
    ;
	mov	ecx,NORM_ROM_START_PG
	mov	eax,NORM_VID_START_PG
	cmp	eax,[Last_VM_Page]
	ja	short SetCnt
	mov	eax,[Last_VM_Page]
	inc	eax
SetCnt:
	sub	ecx,eax
	jbe	short SkipVidSet

	mov	edi,eax

	PageToDVMPPtr edi,eax

Setpg2Lp:
	mov	[edi.Dev_VM_Flags],Dev_VM_VideoPage
	add	edi,SIZE Dev_VM_Page_Struc
	loop	Setpg2Lp
SkipVidSet:
    ;
    ; Set pages from Greater of Last_VM_Page or C0 -> 100 as unowned ROM pages
    ;
	mov	ecx,WRAP_MAX_V86_PAGE
	mov	eax,NORM_ROM_START_PG
	cmp	eax,[Last_VM_Page]
	ja	short SetCnt2
	mov	eax,[Last_VM_Page]
	inc	eax
SetCnt2:
	sub	ecx,eax
	jbe	short SkipROMSet
	mov	edi,eax

	PageToDVMPPtr edi,eax

Setpg3Lp:
	mov	[edi.Dev_VM_Flags],Dev_VM_ROMPage
	add	edi,SIZE Dev_VM_Page_Struc
	loop	Setpg3Lp
SkipROMSet:
    ;
    ; Set pages from 100 -> 110 as unowned Wrap/RAM pages
    ;
	mov	ecx,NOWRAP_MAX_V86_PAGE - WRAP_MAX_V86_PAGE
Setpg4Lp:
	mov	[edi.Dev_VM_Flags],Dev_VM_RAMPage + Dev_VM_WrapPage
	add	edi,SIZE Dev_VM_Page_Struc
	loop	Setpg4Lp

	ret

EndProc Mem_Init_Dev_V86


VMM_ICODE_ENDS

END
