PAGE 58,132
;******************************************************************************
TITLE DOSMGR.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990, All Rights Reserved
;
;   Title:	DOSMGR.ASM - DOS manager device
;
;		This file contains the main VxD code for the DOSMGR device.
;
;		DOSUMB.ASM contains the UMB management code (mostly init).
;
;		DOSMAPPE.ASM, INT21MAP.ASM, and I21DISK.ASM contain the
;		components of DOSMGR which are responsible for the mapping
;		of DOS software INT calls from Protected Mode (windows).
;
;		FINDINST.ASM contains the DOS instance data location
;		code together with the services for instancing DOS device
;		drivers and adding devices to the device chain.
;
;		DOSPATCH.ASM contains the code which performs needed patches
;		to the DOS code to prevent certain blocking operations which
;		would shut down scheduling, and several other patches to detect
;		incompatible operations, or modify DOS behavior for the WIN386
;		environment.
;
;		DOSTRANS.ASM contains the text strings for the DOSMGR device.
;		These are always put in this file so that the device can be
;		easily translated for use in foreign countries.
;
;   Version:	3.00
;
;   Date:	20-Jun-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   10-Jan-1988 RAL Rewrite to use installable hooked software interrupts
;   20-Jun-1988 RAL Moved software int stuff from VMM\VMSOFT.ASM
;   09-Sep-1988 RAL Changes default drive/directory on exec
;   12-Sep-1988 RAL Added VMCtl_Not_Executeable
;   29-Nov-1988 ARR Split from VMCTRL
;   09-Mar-1989 RAL Added new 2Ah interface to release time/Removed 2F hooks
;   28-Jul-1989 RAL Added debug routine to count # of files that can be opened
;		    at Init_Complete.  Code is under IFDEF DEBUG_SFTS conditionals
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
IFDEF	DBCS
	INCLUDE dbcs.inc
ENDIF	; DBCS
	INCLUDE Arena.Asm
	include curdir.asm
	INCLUDE VMM.Inc
	INCLUDE opttest.inc
	INCLUDE int2fapi.inc
	INCLUDE Mult.Asm
	INCLUDE Debug.Inc
	INCLUDE DMLocal.Inc
	INCLUDE shell.inc
	INCLUDE ebios.inc
	INCLUDE dosnet.inc
	INCLUDE vpicd.inc
	INCLUDE v86mmgr.inc
	INCLUDE loader.inc
	INCLUDE PDB.Inc
	INCLUDE DPL.asm
	INCLUDE DSTACK.asm
	.LIST

	Create_DOSMGR_Service_Table EQU TRUE

	INCLUDE DOSMGR.Inc

;
; Offset in 40:0 of BIOS mem size variable
;
BIOSMEMSIZE EQU 0400h+0013h

;******************************************************************************
;			D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device DOSMGR, 1, 0, DOSMGR_Sys_Control, DOSMGR_Device_ID, \
		       DOSMGR_Init_Order,DOSMGR_V86_Svc_Call

DOSMGR_RefData equ DOSMGR_DDB.DDB_Reference_Data

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

	Extrn	Exit_Patch:near
	Extrn	SysInitDone:near
	Extrn	Reset_Device_Tail:near
	Extrn	DOSMGR_Begin_PM_App:near
	Extrn   DOSMGR_End_PM_App:near
	Extrn	SYS_VM_Term_Exit_Patch:near
	Extrn	DOSMGR_PM_Int_23_Hook:near
	Extrn	DOSMGR_PM_Int_24_Hook:near
	Extrn	SFT_VM_Crit_Init:near
	Extrn	DOSMGR_Create_VM:near
	Extrn	DOSMGR_VM_Init:near
	Extrn	DOSMGR_Resume_VM:near
	Extrn	DOSMGR_Suspend_VM:near

VxD_CODE_ENDS

VxD_ICODE_SEG

	EXTRN	Find_DOS_Instance_Data_Map:NEAR
	Extrn	Init_Patch:near
	Extrn	Get_Device_Instance:near
	EXTRN	DOSMGR_Int21_API_Map_Crit_Init:NEAR
	EXTRN	DOSMGR_Int21_API_Map_Dev_Init:NEAR
	Extrn	DOSUMB_Sys_Critical_Init:near
	Extrn	DOSUMB_Device_Init_First:near
	Extrn	DOSUMB_Device_Init_Second:near

VxD_ICODE_ENDS


;******************************************************************************
;			  Global Data
;******************************************************************************

VxD_LOCKED_DATA_SEG

ALIGN 4

Dos_High_Crit_Owned	dd	0   ; GLOBAL DOS critical section count
HighCritCntLin		dd	0
LowCritSigLin		dd	0

VxD_LOCKED_DATA_ENDS

;
; This is code that gets copied down into a Global V86 data area and run
; in V86 mode.
;
; DO NOT BE AN IDIOT!!!!!! This looks like 32 bit code, IT ISN'T.
;
VxD_IDATA_SEG

Low2ACritCode	label byte

OFFCRITCALLIN	EQU	$ - Low2ACritCode
LowCdCallIn	dd	0

OFFCRITCNT	EQU	$ - Low2ACritCode
LowCdCritCnt	db	0

OFFVMIDBYT	EQU	$ - Low2ACritCode
LowVMIDByte	db	0

.erre	OFFVMIDBYT EQ (OFFCRITCNT + 1)		; These bytes must be together
						;   for instancing

		db	0			; Pad byte

LOWCRITOWNBOFF	EQU   $ - Low2ACritCode
LowCdCritOwn	db	0

LOWCRITCLMBOFF	EQU	$ - Low2ACritCode
LowCdCritClm	db	0

OFFCRITTAKBOFF	EQU	$ - Low2ACritCode
LowCdCritTak	db	0

OFFLOW82	EQU	$ - Low2ACritCode
Low82Proc	PROC	FAR

	pushfd
	cli
	push	eax
	xor	al,al
;;;;	    mov     ah,byte ptr cs:[OFFVMIDBYT]
	db	02Eh,08Ah,026h
	dw	OFFVMIDBYT
;;;;	    xchg    al,byte ptr cs:[OFFCRITCNT]
	db	02Eh,086h,006h
	dw	OFFCRITCNT
;;;;	    or	    al,byte ptr cs:[LOWCRITOWNBOFF]
	db	02Eh,00Ah,006h
	dw	LOWCRITOWNBOFF
	jz	short NoLvAllSig
;;;;	    cmp     ah,byte ptr cs:[LOWCRITOWNBOFF]
	db	02Eh,03Ah,026h
	dw	LOWCRITOWNBOFF
	jne	short NoLvAllSig
    ;
    ; Since LOWCRITOWNBOFF == This VM, LOWCRITCLMBOFF better be either 0
    ;	or this VM id.
    ;
	xor	al,al
;;;;	    mov     byte ptr cs:[LOWCRITCLMBOFF],al
	db	02Eh,0A2h
	dw	LOWCRITCLMBOFF
	mov	ah,82h
	int	2Ah
	jmp	short LvAllDn

NoLvAllSig:
;;;;	    cmp     ah,byte ptr cs:[LOWCRITCLMBOFF]
	db	02Eh,03Ah,026h
	dw	LOWCRITCLMBOFF
	jne	short LvAllDn
	xor	al,al
;;;;	    mov     byte ptr cs:[LOWCRITCLMBOFF],al
	db	02Eh,0A2h
	dw	LOWCRITCLMBOFF
LvAllDn:
	pop	eax
	popfd
	ret

Low82Proc	ENDP

OFFLOW8001	EQU	$ - Low2ACritCode
Low8001Proc	PROC	FAR

	pushfd
	cli
	push	eax
	xor	ah,ah
;;;;	    mov     al,byte ptr cs:[OFFVMIDBYT]
	db	02Eh,0A0h
	dw	OFFVMIDBYT
;;;;	    cmp     al,byte ptr cs:[LOWCRITCLMBOFF]
	db	02Eh,03Ah,006h
	dw	LOWCRITCLMBOFF
	je	short Low8001Done
;;;;	    cmp     al,byte ptr cs:[LOWCRITOWNBOFF]
	db	02Eh,03Ah,006h
	dw	LOWCRITOWNBOFF
	je	short Low8001Done
;;;;	    cmp     byte ptr cs:[LOWCRITOWNBOFF],ah
	db	02Eh,038h,026h
	dw	LOWCRITOWNBOFF
	je	short Low8001Done
;;;;	    mov     eax,0003h
	db	0B8h
	dw	0003h
;;;;	    call    dword ptr cs:[OFFCRITCALLIN]
	db	02Eh,0FFh,01Eh
	dw	OFFCRITCALLIN
;;;;	    mov     al,byte ptr cs:[OFFVMIDBYT]
	db	02Eh,0A0h
	dw	OFFVMIDBYT
Low8001Done:
;;;;	    mov     byte ptr cs:[LOWCRITCLMBOFF],al
	db	02Eh,0A2h
	dw	LOWCRITCLMBOFF
;;;;	    inc     byte ptr cs:[OFFCRITCNT]
	db	02Eh,0FEh,006h
	dw	OFFCRITCNT
	pop	eax
	popfd
	ret

Low8001Proc	ENDP

OFFLOW8101	EQU	$ - Low2ACritCode
Low8101Proc	PROC	FAR

	pushfd
	cli
	push	eax
	xor	eax,eax
;;;;	    cmp     byte ptr cs:[OFFCRITCNT],ah
	db	02Eh,038h,026h
	dw	OFFCRITCNT
	je	short Low8101Done
;;;;	    dec     byte ptr cs:[OFFCRITCNT]
	db	02Eh,0FEh,00Eh
	dw	OFFCRITCNT
	jnz	short Low8101Done
;;;;	    mov     byte ptr cs:[LOWCRITCLMBOFF],ah
	db	02Eh,088h,026h
	dw	LOWCRITCLMBOFF
Low8101Done:
	pop	eax
	popfd
	ret

Low8101Proc	ENDP

OFFLOW8002	EQU	$ - Low2ACritCode
Low8002Proc	PROC	FAR

	pushfd
	cli
	push	eax
	xor	ah,ah
;;;;	    mov     al,byte ptr cs:[OFFVMIDBYT]
	db	02Eh,0A0h
	dw	OFFVMIDBYT
;;;;	    cmp     al,byte ptr cs:[LOWCRITCLMBOFF]
	db	02Eh,03Ah,006h
	dw	LOWCRITCLMBOFF
	je	short Low8002Done
;;;;	    cmp     al,byte ptr cs:[LOWCRITOWNBOFF]
	db	02Eh,03Ah,006h
	dw	LOWCRITOWNBOFF
	je	short Low8002Done
;;;;	    cmp     byte ptr cs:[LOWCRITOWNBOFF],ah
	db	02Eh,038h,026h
	dw	LOWCRITOWNBOFF
	je	short Low8002Done
;;;;	    mov     eax,0003h
	db	0B8h
	dw	0003h
;;;;	    call    dword ptr cs:[OFFCRITCALLIN]
	db	02Eh,0FFh,01Eh
	dw	OFFCRITCALLIN
;;;;	    mov     al,byte ptr cs:[OFFVMIDBYT]
	db	02Eh,0A0h
	dw	OFFVMIDBYT
Low8002Done:
;;;;	    mov     byte ptr cs:[LOWCRITCLMBOFF],al
	db	02Eh,0A2h
	dw	LOWCRITCLMBOFF
;;;;	    inc     byte ptr cs:[OFFCRITCNT]
	db	02Eh,0FEh,006h
	dw	OFFCRITCNT
	pop	eax
	popfd
	ret

Low8002Proc	ENDP

OFFLOW8102	EQU	$ - Low2ACritCode
Low8102Proc	PROC	FAR

	pushfd
	cli
	push	eax
	xor	eax,eax
;;;;	    cmp     byte ptr cs:[OFFCRITCNT],ah
	db	02Eh,038h,026h
	dw	OFFCRITCNT
	je	short Low8102Done
;;;;	    dec     byte ptr cs:[OFFCRITCNT]
	db	02Eh,0FEh,00Eh
	dw	OFFCRITCNT
	jnz	short Low8102Done
;;;;	    mov     byte ptr cs:[LOWCRITCLMBOFF],ah
	db	02Eh,088h,026h
	dw	LOWCRITCLMBOFF
Low8102Done:
	pop	eax
	popfd
	ret

Low8102Proc	ENDP

SZLOWCRITCODE	EQU	$ - Low2ACritCode

VxD_IDATA_ENDS


VxD_DATA_SEG

Extrn	ErrmodeIndosLAddr:dword
Extrn	CDS_AddrLin:dword
Extrn	CDS_Size:dword
Extrn	OneCDS_Size:dword
Extrn	Num_CDS:dword
Extrn	USER_ID_Laddr:dword
Extrn	SysInitVarsAddr:dword
Extrn	SFTsize:dword
Extrn	Major_DOS_Version:byte
Extrn	CommandBanMsg:byte
Extrn	CommandBanLen:word
Extrn	HiDosFlags:dword
Extrn	HiDOSUMB_ProtPg:dword
Extrn	HiDOSTable:byte
Extrn	HiDOSTableCnt:dword
Extrn	HiDOSTotalPgs:dword
Extrn	PerVmWraithData:byte
Extrn	PerVmWraith:byte
Extrn	WantLocalHiDOS:byte
Extrn	SHAREisIN:byte

ALIGN 4
	public DM_CB_Offset
	public DM_PM_App_CB_Offset
	public DOSMGR_ROMDOSStartPage
	public DOSMGR_ROMDOSnPages

	public Int_23_Call_Back
	public Int_24_Call_Back
	public Next_Base_DOS_Arena_Seg
	public Arena_HeadLin
	public HiDOSUMB_Head_Lin
	public Next_Base_DOS_Arena_Seg

DOSMGR_ROMDOSStartPage	dd	0
DOSMGR_ROMDOSnPages	dd	0
Next_Base_DOS_Arena_Seg dd	0
;
; The following two variables are or contain pointers to the start of the
; DOS memory arena chains. These are linear addresses set during
; DOSMGR_Device_Init.
;
; Arena_HeadLin points to the first arena in the main DOS low memory arena
; chain. PLEASE NOTE that the high DOS arena chain MAY BE INCLUDED IN THIS
; CHAIN! This depends on the high DOS link state. NOTE THAT THIS IS THE
; ADDRESS OF AN ARENA! This var is set in the Find_DOS_Instance_Data_Map
; routine.
;
; HiDOSUMB_Head_Lin points to a word inside DOS which contains the paragraph
; address of the first arena in the high DOS arena chain. This chain exists
; only if the GNA_IsHighDOS bit of HiDosFlags is set. NOTE THAT THIS DOES
; NOT POINT TO AN ARENA! This points to the var inside DOS which
; contains the para address of the arena. This var is set in the Init_Patch
; routine.
;
Arena_HeadLin		dd	0
HiDOSUMB_Head_Lin	dd	0

DM_GP_Fault_Chn 		dd	offset32 Bogus_Near_Ret
DM_InvInst_Fault_Chn		dd	offset32 Bogus_Near_Ret
DM_HWInt_Chn			dd	0FFFFFFFFh

INT23BreakPointAddr	dd	0
LoaderINT23		dd	0

Int28BreakPoint 	dd	0
Int28CritVMHandle	dd	0

PassedEnvSizeBytes	dd	?	; Size in bytes of WIN386 environment
					;  up to and including the second NUL
					;  of the double NUL terminator.

Global_I28_Vector	LABEL DWORD
Global_I28_Off		dw	?
Global_I28_Seg		dw	?

TrueINT23Vector 	dd	0
TrueINT24Vector 	dd	0

Int_23_Call_Back	dd	?
Int_24_Call_Back	dd	?

DCDSHeapBuffer		dd	?

DM_Exec_Mem_Stack_Ptr	dd	?	; THIS IS A V86 SEG:OFFSET

	PUBLIC DM_Exec_Mem_Ptr
DM_Exec_Mem_Ptr 	dd	?	; This struc is also used in
					; dosmappe.asm to handle EXEC
					; calls

DM_CB_Offset		dd	?
DM_PM_App_CB_Offset	dd	?
DEVHeapHandle		dd	0   ; Heap handle of stuff for WINSTART.BAT

V86_Call_Table LABEL DWORD
	dd	offset32 V86_Get_Version       ; AX = 0
	dd	offset32 V86_Crit_SetFocus     ; AX = 1
	dd	offset32 V86_Crash_VM	       ; AX = 2
	dd	offset32 V86_Blk_Ent	       ; AX = 3
	dd	offset32 V86_Get_VMID_Ptr      ; AX = 4
	dd	offset32 V86_Media_Chng        ; AX = 5

Max_V86_Service        EQU ($-V86_Call_Table)/4

INIPspSz		dd	1		; Adjust value for PSP sizing

PatchCrit82Lin		dd	0
PatchCrit8001Lin	dd	0
PatchCrit8101Lin	dd	0
PatchCrit8001BambiLin	dd	0
PatchCrit8101BambiLin	dd	0
PatchCrit8001ShareLin	dd	0FFFFFFFFh	; Assume share not loaded
PatchCrit8101ShareLin	dd	0FFFFFFFFh	;  looks "in use" to patch cd
PatchCrit8002Lin	dd	0
PatchCrit8102Lin	dd	0
LowVMIDByteLin		dd	0

WaitingNotCritVM	dd	0

Exec_PSP_Seg		dw	?

	public Reflect_Crit_Signals
Reflect_Crit_Signals	db	0		; == 0 if don't reflect
						; != 0 if reflect

Patch_Crit_Signals	db	0FFh		; == 0 if don't patch
						; == 0FFh if patch, but not yet
						; == 01   if patch

Indos_Polling_Enabled	db	0		; != 0 if enabled

INIPspAdj		db	2		; = 0 if system.ini entry = FALSE
						; = 1 if system.ini entry = TRUE
						; = 2 if no spec

FSC_Flag		db	0FFh		; == 0 if no FSC stuff

WaitingNotCrit		db	0		; != 0 if DMCF_End_Crit sceduled

CmdBanFlag		db	1		; != 0 if command banner displayed

CDSUpdFlag		db	0FFh		; != 0 if CDS update track enabled

;*************************************************************************

PatchCrit82Chk		label byte
PatchCrit82Strt 	db	050h		    ; push ax
			db	0B4h,82h	    ; mov  ah,82
			db	0CDh,2Ah	    ; int  2ah
PTCHCRT82IPSTRTSUB	EQU	$-PatchCrit82Strt
PTCHCRT82IPCHKSUB	EQU	$-PatchCrit82Chk
			db	058h		    ; pop ax
PTCHCRT82SZ		EQU	$-PatchCrit82Strt
PTCHCRT82CHKSZ		EQU	$-PatchCrit82Chk

PatchCrit82Patch	db	09Ah		    ; call far immed32
			dw	OFFLOW82
Low82HandAddrSeg	dw	0FFFFh
			db	090h		    ; nop
.erre ($-PatchCrit82Patch) EQ PTCHCRT82SZ

;*************************************************************************

PatchCrit8001Chk	db	050h
PatchCrit8001Strt	db	0B8h,01h,80h
			db	0CDh,2Ah
PTCHCRT8001IPSTRTSUB	EQU	$-PatchCrit8001Strt
PTCHCRT8001IPCHKSUB	EQU	$-PatchCrit8001Chk
PTCHCRT8001SZ		EQU	$-PatchCrit8001Strt
			db	058h
PTCHCRT8001BMBCHKSZ	EQU	$-PatchCrit8001Chk
			db	0C3h
PTCHCRT8001CHKSZ	EQU	$-PatchCrit8001Chk

PatchCrit8001Patch	db	09Ah		    ; call far immed32
			dw	OFFLOW8001
Low8001HandAddrSeg	dw	0FFFFh
.erre ($-PatchCrit8001Patch) EQ PTCHCRT8001SZ

;*************************************************************************

PatchCrit8101Chk	db	050h
PatchCrit8101Strt	db	0B8h,01h,81h
			db	0CDh,2Ah
PTCHCRT8101IPSTRTSUB	EQU	$-PatchCrit8101Strt
PTCHCRT8101IPCHKSUB	EQU	$-PatchCrit8101Chk
PTCHCRT8101SZ		EQU	$-PatchCrit8101Strt
			db	058h
PTCHCRT8101BMBCHKSZ	EQU	$-PatchCrit8101Chk
			db	0C3h
PTCHCRT8101CHKSZ	EQU	$-PatchCrit8101Chk

PatchCrit8101Patch	db	09Ah		    ; call far immed32
			dw	OFFLOW8101
Low8101HandAddrSeg	dw	0FFFFh
.erre ($-PatchCrit8101Patch) EQ PTCHCRT8101SZ

;*************************************************************************

PatchCrit8002Chk	db	050h
PatchCrit8002Strt	db	0B8h,02h,80h
			db	0CDh,2Ah
PTCHCRT8002IPSTRTSUB	EQU	$-PatchCrit8002Strt
PTCHCRT8002IPCHKSUB	EQU	$-PatchCrit8002Chk
PTCHCRT8002SZ		EQU	$-PatchCrit8002Strt
			db	058h
			db	0C3h
PTCHCRT8002CHKSZ	EQU	$-PatchCrit8002Chk

PatchCrit8002Patch	db	09Ah		    ; call far immed32
			dw	OFFLOW8002
Low8002HandAddrSeg	dw	0FFFFh
.erre ($-PatchCrit8002Patch) EQ PTCHCRT8002SZ

;*************************************************************************

PatchCrit8102Chk	db	050h
PatchCrit8102Strt	db	0B8h,02h,81h
			db	0CDh,2Ah
PTCHCRT8102IPSTRTSUB	EQU	$-PatchCrit8102Strt
PTCHCRT8102IPCHKSUB	EQU	$-PatchCrit8102Chk
PTCHCRT8102SZ		EQU	$-PatchCrit8102Strt
			db	058h
			db	0C3h
PTCHCRT8102CHKSZ	EQU	$-PatchCrit8102Chk

PatchCrit8102Patch	db	09Ah		    ; call far immed32
			dw	OFFLOW8102
Low8102HandAddrSeg	dw	0FFFFh
.erre ($-PatchCrit8102Patch) EQ PTCHCRT8102SZ

;*************************************************************************

IFDEF DEBUG
	public	DM_D_QFlag
DM_D_QFlag	  db	  0
ENDIF

VxD_DATA_ENDS

VxD_IDATA_SEG

Extrn	INIReflectINT2A:byte
Extrn	INICDSUpdate:byte
Extrn	INIPatchINT2A:byte
Extrn	INIHookInt28:byte
Extrn	INIIndosPoll:byte
Extrn	INIDoPSPAdjSt:byte
Extrn	INIPSPAdjSz:byte
Extrn	INIIgnoreFSC:byte
Extrn	PromptStr:byte
Extrn	WinPromptStr:byte
Extrn	PromptStrLen:byte
Extrn	INICommandBan:byte
Extrn	HiDOSMemList:dword

;
; Instance structure for DOS arena at the start of each VM
;
DM_Arena_Inst InstDataStruc <,,,10h,ALWAYS_Field>
;
; Instance structure for the BIOS INT 11h mem size value
;
BIOSMSz_Inst  InstDataStruc <,,BIOSMEMSIZE,2,ALWAYS_Field>
;
; Instance structure for the low memory V86 Crit section patch stuff
;
CritCnt_Inst  InstDataStruc <,,,2,ALWAYS_Field>

Comspec_Str	db 'COMSPEC', 0

PlayBuffer	db	128 dup (0)

BeginDoc
;
; This is the name of the optional SYS VM startup batch file that is run
;   before starting the SYS VM.
;
; This batch file SHOULD ONLY RUN T&SR PROGRAMS, THAT IS THE INTENT OF THIS
;   FEATURE. Using it for other things is not advised.
;
; THIS BATCH FILE MUST NOT CHANGE THE CURRENT DIRECTORY OR DRIVE!!!!!!! Doing
;   so will prevent windows from starting correctly.
;
; Applications run in this batch file should be run using fully qualified
;   paths:
;
;	c:\tools\bin\foobar
;
;   It is not advised to use relative paths like
;
;	foobar
;
;   because it is dangerous to make assumptions about what the current
;   drive/directory are.
;
WinstrtName	db	"WINSTART.BAT",0
WinstrtNameSz	EQU	$-WinstrtName
EndDoc

VxD_IDATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   NAME:
;	DOSMGR_Sys_Critical_Init
;
;   DESCRIPTION:
;	This is the first initialization device call done before interrupts
;	are enabled in protected mode.
;
;   ENTRY:
;	EBX = SYS VM handle
;	EBP = Client PTR for EBX
;
;   EXIT:
;       CF set if error
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc DOSMGR_Sys_Critical_Init

    ;
    ; The Reference DATA of this device is used to determine if we are running
    ;	under ROMDOS, and the location of the DOS SYSI vars in low memory.
    ;	See DOSMGR_Init for the code which sets this data up.
    ;
    ;	bits 16-31 is SYSI vars linear address. NOTE ONLY 16 BITS!
    ;		This address must lie in the first 64K someplace.
    ;	Bits 8-15 is ROMDOS nPages, 0 if not ROMDOS
    ;	Bits 0-7  is ROMDOS Start page, 0 if not ROMDOS
    ;
    ; Set the variables indicated in the reference data
    ;
	mov	eax, [DOSMGR_RefData]
	mov	edx,eax
	shr	edx,16
	mov	[SysInitVarsAddr],edx
	movzx	edx,ah
	movzx	eax,al
	mov	[DOSMGR_ROMDOSStartPage],eax
	mov	[DOSMGR_ROMDOSnPages],edx
    ;
    ; Allocate the control block data area for the DOSMGR device
    ;
	VMMCall _Allocate_Device_CB_Area, <<SIZE DM_Control_Blk_Struc>, 0>

	test	eax, eax
	jnz	SHORT DM_CB_OK
	Debug_Out "DOSMGR ERROR:  Could not alloc control block data area space"
	VMMcall Fatal_Memory_Error

DM_CB_OK:
	mov	[DM_CB_Offset], eax
    ;
    ; Allocate an area in the PM_App_CB_Area for memory block management
    ; We need to store a pointer to the first block (head of a linked list).
    ;
	mov	ecx, SIZE DM_PM_App_CB_Struc

	VMMcall Allocate_PM_App_CB_Area

	test	eax, eax
	jnz	SHORT DM_PM_App_CB_OK
	Debug_Out "DOSMGR ERROR: Could not alloc PM app control block area"
DSIFatal:
	VMMcall	Fatal_Memory_Error

DM_PM_App_CB_OK:
	mov	[DM_PM_App_CB_Offset], eax

	Assert_VM_Handle ebx

	mov	edi, [ebx.CB_High_Linear]
	mov	eax,dword ptr [edi+(23h*4)]
	mov	[LoaderINT23],eax
    ;
    ; Get the TRUE INT 23 and INT 24 vectors that were in effect when
    ;	WIN386.EXE was started
    ;
	VMMCall GetDOSVectors

	mov	[TrueINT23Vector],eax
	mov	[TrueINT24Vector],edx
    ;
    ; Point the INT 23 and INT 24 vectors back at the correct places.
    ;	The LOADER region (where the vectors currently point) is an available
    ;	GLOBAL V86 data area so we can't leave the vectors pointing there.
    ;
;;;;	    mov     dword ptr [edi+(23h*4)],eax      ; gonna set this to the BP
	mov	dword ptr [edi+(24h*4)],edx
    ;
    ; Allocate a break point for use on INT 23 for VMs other than the SYS VM
    ;
;;;;	    xor     edx,edx			    ; no ref data
	mov	esi,offset32 DOSMGR_Int_23_Break_Point

	VMMCall Allocate_V86_Call_Back
IFDEF DEBUG
	jnc	short DSI15
	debug_out "Could not allocate V86 break point DOSMGR_SYS_Critical_Init"
DSI15:
ENDIF
	jc	short DSIFatal
	mov	[INT23BreakPointAddr],eax	; SEG:OFF of BP
    ;
    ; Set break point in the SYS VM. NOTE that this causes the Break Point
    ;	to be put in the instance data snapshot.
    ;
	mov	dword ptr [edi+(23h*4)],eax
    ;
    ; Claim the ROMDOS region if this is ROMDOS
    ;
	cmp	[DOSMGR_ROMDOSStartPage],0
	je	short NotRD1

	VMMCall _Assign_Device_V86_Pages,<[DOSMGR_ROMDOSStartPage],[DOSMGR_ROMDOSnPages],0,0>

	or	eax,eax
	jnz	short NotRD1
	debug_out "Global assign of ROMDOS pages failed DOSMGR_Sys_Critical_Init"
DMAbFatal:
	VMMcall Fatal_Memory_Error

NotRD1:
    ;
    ; See if the Removeable media multiple VM current directory change tracking
    ;	is enabled.
    ;
	mov	edi,offset32 INICDSUpdate
	xor	esi, esi
	movsx	eax,[CDSUpdFlag]
	VMMCall Get_Profile_Boolean

	mov	[CDSUpdFlag],al
    ;
    ; Initialize the hook for detecting the DOS critical section signals
    ;
	mov	edi,offset32 INIReflectINT2A
	xor	esi, esi
	xor	eax,eax 			; Default value is FALSE

	VMMCall Get_Profile_Boolean

	mov	[Reflect_Crit_Signals],al
IFDEF DEBUG
	or	al,al
	jz	short NoSetReflect
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short NoSetReflect
	trace_out "Reflecting DOS INT 2As"
NoSetReflect:
ENDIF
	xor	eax,eax
	cmp	[Reflect_Crit_Signals],al
	jne	short SetNoPatch		; Can't patch if reflecting
	cmp	[DOSMGR_ROMDOSStartPage],eax
	jne	short SetNoPatch		; Can't patch ROM DOS
	mov	edi,offset32 INIPatchINT2A
	xor	esi, esi
	dec	eax				; Default value is TRUE

	VMMCall Get_Profile_Boolean

SetNoPatch:
	mov	[Patch_Crit_Signals],al
	mov	eax, 2Ah
	mov	esi, offset32 DOSMGR_Int_2A

	VMMcall Hook_V86_Int_Chain
    ;
    ; Hook Int 21 for INT 23 and INT 24 management, and FileSysChange handling
    ;
	mov	edi,offset32 INIIgnoreFSC
	xor	esi, esi
	xor	eax,eax
	dec	eax				; Default value is TRUE

	VMMCall Get_Profile_Boolean

IFDEF DEBUG
	or	al,al
	jz	short XXD10
	trace_out "*************************************************"
	trace_out "*** WM_FILESYSCHANGE FROM OLD APPS IS ENABLED ***"
	trace_out "*************************************************"
XXD10:
ENDIF
	mov	[FSC_Flag],al
	mov	eax, 21h
	mov	esi, offset32 DOSMGR_Int_21

	VMMcall Hook_V86_Int_Chain
    ;
    ; Hook Int 24 for critical error handler interrupt (must change focus)
    ; and for INIT time management.
    ;
	mov	eax, 24h
	mov	esi, offset32 DOSMGR_Int_24

	VMMcall Hook_V86_Int_Chain
    ;
    ; Hook ints 23 and 1B so we can eat unwanted CTRL+Cs
    ;
	mov	eax, 23h
	mov	esi, offset32 DOSMGR_Int_23

	VMMcall Hook_V86_Int_Chain

	mov	esi, offset32 DOSMGR_Int_1B
	mov	eax, 1Bh

	VMMcall Hook_V86_Int_Chain
    ;
    ; Do UMB init
    ;
	call	DOSUMB_Sys_Critical_Init
IFDEF DEBUG
	jnc	short DMDID10
	debug_out "DOSUMB_Sys_Critical_Init failed DOSMGR_Sys_Critical_Init"
DMDID10:
ENDIF
	jc	DMAbFatal
    ;
    ; Allocate memory that is in the VMs linear address space for a virtual
    ; mode stack and the parameters for the DOS exec call.
    ;
    ; This area provides the initial location of the stack in newly created
    ; VMs as well as storage for the parameters associated with the initial
    ; EXEC into the VM to start the VM application. This area is also used
    ; to handle PM EXECs in DOSMAPPE.ASM.
    ;
    ; NOTE NOTE NOTE!!!!!!! We CANNOT initialize this Global V86 block now.
    ;	It may be in a High memory UMB which isn't mapped yet. We have
    ;	to wait till device_init to initialize this block. This is OK cause
    ;	we don't need this till EXEC time, and the STACK part (which is
    ;	why we have to alloc this at SYS_Critical_Init) doesn't need to be
    ;	initialized.
    ;
	VMMCall _Allocate_Global_V86_Data_Area, <<SIZE DM_Exec_VM_Struc>, <GVDAInstance OR GVDAHighSysCritOK OR GVDADWordAlign>>

	test	eax, eax
	jnz	SHORT DM_SI_OK
	Debug_Out "DOSMGR ERROR:  Could not allocate global VM data area space"
	VMMcall Fatal_Memory_Error

DM_SI_OK:
	mov	[DM_Exec_Mem_Ptr], eax
    ;
    ; Build the V86 stack pointer for this
    ;
    ; Note that we want to normalize this pointer relative to the BASE of
    ;	the DM_Exec_VM_Struc not the stack itself. This is to allow
    ;	the stack to grow down over the data during init.
    ;
	mov	ebx, eax
	shl	ebx, 12 			; Normalize to SEG:OFF
	shr	bx, 12
	add	bx, DME_Stack + DME_Stack_Size	; Point to top of stack
	mov	[DM_Exec_Mem_Stack_Ptr], ebx
    ;
    ; Set up a valid V86 stack so software interrupts can be simulated during
    ; device initializaion.  The rest of the exec block will be initialized
    ; during the DOSMGR_Exec_VM call.
    ;
	mov	[ebp.Client_SP], bx		; Set client stack SS:SP
	shr	ebx, 16
	mov	[ebp.Client_SS], bx

	CallRet DOSMGR_Int21_API_Map_Crit_Init	; Will clear or set carry
						; appropriately

EndProc DOSMGR_Sys_Critical_Init


BeginDoc
;******************************************************************************
;
;   DOSMGR_Enable_Indos_Polling (Initialization only)
;
;   DESCRIPTION:
;	The DOSMGR device normally uses signals from DOS to control scheduling.
;	There are some T&SR "drivers" that hook INT 21 and "claim the critical
;	section" by setting the internal DOS INDOS flag. The normal operation
;	of the DOSMGR device may not support such a piece of software because
;	the setting of INDOS is a NOP as far as WIN386 is concerned, WIN386 is
;	using other signals from the DOS itself.
;
;	Calling this service tells the DOSMGR device to set itself to the
;	old "INDOS polling" architecture that WIN386 version 2.X used to
;	schedule with DOS so that software like this can be supported.
;	Once this service is called the "Indos Polling" is enabled for the
;	duration of the WIN386 session, it cannot be turned off. Calling
;	this service takes presendence over the DOSMGR SYSTEM.INI variable
;	provided for this same purpose.
;
;	WARNING: Enabling this has a severe impact on overall system
;		 performance. It should be enabled with EXTREAM care.
;
;	The DOSMGR evaluates its SYSTEM.INI variable at Init_Complete time,
;	so a device which wishes to make this call must do so at Device_Init.
;
;	WARNING YOU MUST NOT CALL THIS AT Sys_Critical_Init!!!!!!!! The INDOS
;	polling WILL NOT WORK PROPERLY if this service is called at
;	Sys_Critical_Init time.
;
;	This service is intended for use by the DOSNET device so that it can
;	enable this behavior based on the properties of the installed network.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry Set
;	    Indos Polling was already enabled (call did nothing)
;	Carry Clear
;	    Indos Polling was enabled by this call
;
;   USES:
;	FLAGS
;
;==============================================================================
EndDoc

BeginProc DOSMGR_Enable_Indos_Polling, SERVICE

	cmp	[Indos_Polling_Enabled],0
	jne	DEBFAR DEIFail
	pushad
    ;
    ; Hook GP fault from V86 mode
    ;
	mov	eax, 13 			; GP Fault
	mov	esi, OFFSET32 DM_GP_Fault

	VMMCall Hook_V86_Fault

	jc	DEBFAR DEIFatal
	or	esi,esi
	jz	short SkipSet
	mov	[DM_GP_Fault_Chn],esi
SkipSet:
    ;
    ; Hook Invalid instruction fault from V86 mode
    ;
	mov	eax, 6				; Invalid Instuction Fault
	mov	esi, OFFSET32 DM_InvInst_Fault

	VMMCall Hook_V86_Fault

	jc	DEBFAR DEIFatal
	or	esi,esi
	jz	short SkipSet2
	mov	[DM_InvInst_Fault_Chn],esi
SkipSet2:
    ;
    ; Hook all hardware interrupts
    ;
	pushfd
	cli
	mov	esi, OFFSET32 DM_HWInt

	VxdCall VPICD_Call_When_Hw_Int

	mov	[DM_HWInt_Chn],esi
	popfd
    ;
    ; Hook task switch
    ;
	mov	esi, OFFSET32 Poll_Indos_Task_Sw

	VMMCall Call_When_Task_Switched

	trace_out "******************************************"
	trace_out "******************************************"
	trace_out "****                                  ****"
	trace_out "**** INDOS Polling is enabled!!!!!!!! ****"
	trace_out "****                                  ****"
	trace_out "**** THIS WILL SLOW THINGS DOWN A LOT ****"
	trace_out "****                                  ****"
	trace_out "******************************************"
	trace_out "******************************************"
	inc	[Indos_Polling_Enabled]
	popad
	clc
DEIDone:
	ret

DEIFail:
	stc
	jmp	short DEIDone

DEIFatal:
	debug_out "Could not HOOK one of the required services for INDOS polling"

	FATAL_ERROR

EndProc DOSMGR_Enable_Indos_Polling

;******************************************************************************
;
;   DOSMGR_Init_Complete
;
;   DESCRIPTION:
;	This is where we look at the SYSTEM.INI var to set INDOS polling
;	see DOSMGR_Enable_Indos_Polling service documentation
;
;   ENTRY:
;	EBX = SYS VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	FLAGS,EDI,ESI,EAX
;
;==============================================================================

BeginProc DOSMGR_Init_Complete

IFDEF DEBUG_SFTS
	pushad
	call	Count_SFTs
	popad
ENDIF
	cmp	[Indos_Polling_Enabled],0
	jne	short DICSet2APtch
	mov	edi,offset32 INIIndosPoll
	xor	esi, esi
	xor	eax,eax 			; Default value is FALSE

	VMMCall Get_Profile_Boolean

	or	al,al
	jz	short DICSet2APtch

	VxDCall DOSMGR_Enable_Indos_Polling

IFDEF DEBUG
	jnc	short DICD10
	debug_out "Odd case, DOSMGR_Init_Complete, DOSMGR_Enable_Indos_Polling failed??"
DICD10:
ENDIF
DICSet2APtch:
	xor	eax,eax
	cmp	[Indos_Polling_Enabled],al	; INDOSPOLLING on?
	jne	short DICSetIt			; Yes, patch crit is OFF
	cmp	[Patch_Crit_Signals],0FFh	; set to TRUE?
	jne	short DICSetIt			; No, set it to 0 (again)
	inc	al				; Change 0FFh to 1 to enable patching
DICSetIt:
	cmp	al,01
	je	short DICDoSetup
	mov	[Patch_Crit_Signals],al
	jmp	DICDone

    ;
    ; Set up the low memory critical section code handlers
    ;
    ; NOTE that this stuff MUST NOT CROSS A PAGE BOUNDARY. There is instance
    ;	data in this stuff and we want to make sure it all gets faulted in
    ;	by the attempt to execute the code.
    ;
DICDoSetup:

	VMMCall _Allocate_Global_V86_Data_Area, <SZLOWCRITCODE, <GVDAHighSysCritOK OR GVDAParaAlign>>

	test	eax, eax
	jnz	SHORT DIC_SI_OK
IFDEF DEBUG
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short DIC_Fmem
	Debug_Out "Could not allocate global VM data area space for INT 2Ah DOSMGR_Init_Complete"
ENDIF
DIC_Fmem:
	VMMcall Fatal_Memory_Error

DIC_SI_OK:
	mov	ecx,eax
	mov	edx,eax
	add	ecx,SZLOWCRITCODE
	dec	ecx			; Last byte of code
	shr	edx,12			; First page of code
	shr	ecx,12			; Last page of code
	cmp	edx,ecx 		; Same page?
IFDEF DEBUG
	je	short DICD40
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short DICD40a
	trace_out "Low Crit code crossed page boundary trying again DOSMGR_Init_Complete"
DICD40a:
	popfd
DICD40:
ENDIF
	jne	short DICDoSetup	; No, do it again.
    ;
    ; Set the seg addrs in the low code
    ;
	shr	eax,4
	mov	[Low82HandAddrSeg],ax
	mov	[Low8001HandAddrSeg],ax
	mov	[Low8002HandAddrSeg],ax
	mov	[Low8101HandAddrSeg],ax
	mov	[Low8102HandAddrSeg],ax
	shl	eax,4
	mov	[HighCritCntLin],eax
	add	[HighCritCntLin],OFFCRITCNT
	mov	[LowVMIDByteLin],eax
	add	[LowVMIDByteLin],OFFVMIDBYT
    ;
    ; Obtain our V86 API address and set the var in the low code
    ;
	Push_Client_State
	VMMCall Begin_Nest_V86_Exec

	push	eax
	mov	edx, [ebx.CB_Client_Pointer]	; EDX -> Client frame
	mov	[edx.Client_AX],(W386_Int_Multiplex SHL 8) OR W386_Get_Device_API
	mov	[edx.Client_BX],DOSMGR_Device_ID
	mov	[edx.Client_ES],0
	mov	[edx.Client_DI],0
	mov	eax, W386_API_Int

	VMMCall Exec_Int

	movzx	eax,[edx.Client_ES]
	shl	eax,16
	mov	ax,[edx.Client_DI]
	or	eax,eax
IFDEF DEBUG
	jnz	short DICD20
	debug_out "Get of DOSMGR V86 API failed, DOSMGR_Init_Complete"
DICD20:
ENDIF
	jz	DIC_Fmem
	mov	[LowCdCallIn],eax
	pop	eax
    ;
    ; Copy the crit code into low V86 memory
    ;
	mov	edi,eax
	mov	esi,offset32 Low2ACritCode
	mov	ecx,SZLOWCRITCODE
	add	edi, [ebx.CB_High_Linear]
	cld
	rep	movsb
	mov	esi,offset32 CritCnt_Inst
	mov	eax,[HighCritCntLin]
	mov	[esi.InstLinAddr],eax

	VMMCall _AddInstanceItem,<esi,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short DICD30
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short DICD30a
	debug_out "Could not instance crit count byte"
DICD30a:
	popfd
DICD30:
ENDIF
	jz	DIC_Fmem
    ;
    ; Set SYS VM low VM ID byte
    ;
	mov	eax, [ebx.CB_VMID]
	mov	ecx, [LowVMIDByteLin]
	add	ecx, [ebx.CB_High_Linear]
	mov	byte ptr [ecx],al
    ;
    ; Register the low, page 0 crit signal byte addresses, and the state
    ;	change call back address with the VMM.
    ;
	movzx	edi,[Low8001HandAddrSeg]
	shl	edi,4
	add	edi,LOWCRITOWNBOFF
	mov	ecx,1				; Function 1

	VMMCall Get_Next_Arena

	inc	edi				; Skip up to LOWCRITCLMBOFF
	mov	[LowCritSigLin],edi
	mov	[Patch_Crit_Signals],01 	; Enable the patches
    ;
    ; Make a DOS call, one which we KNOW pops all of the DOS
    ; critical sections we are interested in.
    ;
	mov	edi, offset32 PlayBuffer
	mov	edx, offset32 WinstrtName

	VMMcall OpenFile

	jc	short DICNoClose
	mov	edx, [ebx.CB_Client_Pointer]	; EDX -> Client frame
	mov	[edx.Client_AX],3E00h		; Close
	mov	[edx.Client_BX],ax
	mov	eax,21h

	VMMCall Exec_Int

DICNoClose:
IFDEF DEBUG
	xor	eax,eax
	cmp	[PatchCrit82Lin],eax
	je	short DICAgain
	cmp	[PatchCrit8001Lin],eax
	je	short DICAgain
	cmp	[PatchCrit8101Lin],eax
	je	short DICAgain
	cmp	[PatchCrit8002Lin],eax
	je	short DICAgain
	cmp	[PatchCrit8102Lin],eax
	jne	short DICDoneChkB
DICAgain:
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	DICDoneEnd
	debug_out "OpenFile did not trip all the DOS crit sections DOSMGR_Init_Complete"
DICDoneChkB:
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short DICDoneEnd
	cmp	[PatchCrit8001BambiLin],eax
	je	short DICBamb
	cmp	[PatchCrit8101BambiLin],eax
	jne	short DICChkShr
DICBamb:
	debug_out "OpenFile did not trip BIMBO crit sections DOSMGR_Init_Complete"
DICChkShr:
	dec	eax
	cmp	[PatchCrit8001ShareLin],eax
	je	short DICDoneEnd
	inc	eax
	cmp	[PatchCrit8001ShareLin],eax
	je	short DICShr
	cmp	[PatchCrit8101ShareLin],eax
	jne	short DICDoneEnd
DICShr:
	debug_out "OpenFile did not trip SHARE crit sections DOSMGR_Init_Complete"
DICDoneEnd:
ENDIF
    ;
    ; At this point, none of the DOS crit sections should be owned.
    ;	We need to check this because the patch application may
    ;	cause a "critical section phase error" depending on which
    ;	order the patches get put in.
    ;
    ; Effectively, we are doing a "leave all critical sections" call.
    ;
	mov	esi, [DM_CB_Offset]
	mov	ecx, Max_DOS_Crit_Sections / 4
	xor	eax, eax
	lea	edi, [ebx.esi.DM_CB_Crit_Count]
	cld
	rep	stosd
	mov	[Dos_High_Crit_Owned], eax
	xor	ecx, ecx
	xchg	ecx, [ebx.esi.DM_CB_DOS_Crit_Count]
	jecxz	SHORT DIC_No_End

	VMMCall End_Critical_Section

DIC_No_End:
	mov	esi,[HighCritCntLin]
	add	esi, [ebx.CB_High_Linear]
	mov	byte ptr [esi], al
	mov	esi,[LowCritSigLin]
	mov	byte ptr [esi], al

	VMMCall End_Nest_Exec
	Pop_Client_State

DICDone:
	clc
	ret

EndProc DOSMGR_Init_Complete


IFDEF DEBUG_SFTS
VxD_IDATA_SEG
name_string	    db	    'CON',0
VxD_IDATA_ENDS

;******************************************************************************
;
;   Count_SFTs
;
;   DESCRIPTION:    Debug routine to try to open file handles until open
;		    fails to get a count of the # of available SFT's.
;		    Called at Init_Complete
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	FLAGS,EAX,EBX,ECX,EDX
;
;==============================================================================

BeginProc Count_SFTs

	xor	ecx, ecx
csft_open_lp:
	mov	ax, 3D00h
	mov	edx, OFFSET32 name_string
	VxDint	21h
	jc	short csft_failed
	push	eax
	inc	ecx
	jmp	csft_open_lp

csft_failed:
	mov	eax, ecx
	VMMCall Debug_Convert_Hex_Decimal
	Trace_Out "#ax (decimal) files opened"
	jecxz	short csft_exit

csft_close_lp:
	mov	ax, 3E00h
	pop	ebx
	VxDint	21h
	loop	csft_close_lp

csft_exit:
	ret

EndProc Count_SFTs
ENDIF

;******************************************************************************
;
;   DOSMGR_Device_Init
;
;   DESCRIPTION:
;	Now we can simulate interrupts into the system VM.  Set up the
;	instance tables and perform other initialization.
;
;   ENTRY:
;	EBX = SYS VM Handle
;
;   EXIT:
;	None
;
;   USES:
;	ALL but SEGS
;
;==============================================================================

BeginProc DOSMGR_Device_Init

    ;
    ; Set the COMMAND.COM banner flag
    ;
	mov	edi, OFFSET32 INICommandBan
	xor	esi, esi
	xor	eax,eax
	dec	eax				; Default is TRUE

	VMMcall Get_Profile_Boolean

	mov	[CmdBanFlag],al
    ;
    ; Set up the WINPMT= stuff
    ;
	push	ebx
	xor	ebx,ebx 			; NO WINPMT=
	xor	edx,edx 			; NO PROMPT=

	VMMcall Get_PSP_Segment

	Begin_Touch_1st_Meg

	shl	eax, 4
	movzx	edi, WORD PTR [eax+2Ch]
	shl	edi, 4
	or	edi, edi
	jz	short DMIChkPrmt

DMI_Env_Str_Loop:
	cmp	BYTE PTR [edi], 0		; Q: At end of environment?
	je	SHORT DMIChkPrmt		;    Y:
	push	edi
	mov	esi,offset32 PromptStr
	movzx	ecx,[PromptStrLen]
	cld
	repe	cmpsb
	pop	edi
	jne	SHORT DMI_Try_WPmt
	mov	edx,edi
	jmp	short DMI_Try_Next

DMI_Try_WPmt:
	push	edi
	mov	esi,offset32 WinPromptStr
	movzx	ecx,[PromptStrLen]
	cld
	repe	cmpsb
	pop	edi
	jne	SHORT DMI_Try_Next		;	   N: Try next
	mov	ebx,edi
DMI_Try_Next:					; Scan until NULL encountered
	xor	eax, eax
	cld
DMI_Find_End:
	scasb
	jne	short DMI_Find_End
	jmp	short DMI_Env_Str_Loop		; Loop until found or fails

DMIChkPrmt:
	or	edx,edx
	jz	short DMINoPrmt
	or	ebx,ebx
	jz	short DMINoPrmt
	mov	esi,offset32 WinPromptStr
	movzx	ecx,[PromptStrLen]
	mov	edi,edx
	cld
	rep	movsb
	mov	esi,offset32 PromptStr
	movzx	ecx,[PromptStrLen]
	mov	edi,ebx
	cld
	rep	movsb
DMINoPrmt:
	pop	ebx

	End_Touch_1st_Meg

	call	DOSUMB_Device_Init_First
IFDEF DEBUG
	jnc	short DMDID20
	debug_out "DOSUMB_Device_Init_First failed DOSMGR_Device_Init"
DMDID20:
ENDIF
	jc	DDIFatal
    ;
    ;	Call DOS mapper to initialize
    ;
	call	DOSMGR_Int21_API_Map_Dev_Init
    ;
    ; Set DOS PSP adjustment via SYSTEM.INI var
    ;

	mov	edi, offset32 INIPSPAdjSz
	xor	esi, esi
	mov	eax, 2				; Default value is 2

	VMMCall Get_Profile_Decimal_Int

	cmp	eax,2
	jae	short ValOK1
	trace_out "PSPINCREMENT value is < 2, setting 2"
	mov	eax,2
ValOK1:
	cmp	eax,64
	jbe	short ValOK2
	trace_out "PSPINCREMENT value is > 64, setting 64"
	mov	eax,64
ValOK2:
	mov	[INIPspSz],eax

	mov	edi,offset32 INIDoPSPAdjSt
	xor	esi, esi			; Default value doesn't matter

	VMMCall Get_Profile_Boolean

	jc	short NoPSPSetting		; Not speced
	jz	short NoPSPSetting		; NUL value string
	and	al,00000001B			; FALSE = 0, TRUE = 1
	mov	[INIPspAdj],al
NoPSPSetting:
    ;
    ; Compute the size of all of the environments we will be passing to EXEC
    ;	for all of the VMs we will be creating. This is the size in bytes of
    ;	the WIN386.EXE environment up to the second NUL of the double NUL
    ;	terminator at the end.
    ;
	VMMcall Get_PSP_Segment

	Assert_VM_Handle ebx

	shl	eax, 4
	add	eax, [ebx.CB_High_Linear]
	movzx	esi, WORD PTR [eax+2Ch]
	shl	esi, 4
	add	esi, [ebx.CB_High_Linear]
	xor	ecx, ecx
	or	esi, esi
	jz	short NoEnv
	mov	edi, esi
	cld
EnvSzLp:
	lodsw
	or	ax,ax
	jz	short EndEnv
NextEnvChr:
	cmp	byte ptr [esi],0
	je	short EnvSzLp
	lodsb
	jmp	short NextEnvChr

EndEnv:
	sub	esi, edi
	mov	ecx, esi
NoEnv:
	mov	[PassedEnvSizeBytes],ecx
    ;
    ; Instance The BIOS memory size variable
    ;
	VMMCall _AddInstanceItem,<<offset32 BIOSMSz_Inst>,0>
	or	eax,eax
	jz	DDIFatal
    ;
    ; Get DOS instance data
    ;
	call	Find_DOS_Instance_Data_Map
    ;
    ; If share is in, enable the two share crit section patches by changing
    ;	the values of the lin patch addrs from -1 to 0.
    ;
	cmp	[SHAREisIN],0
	je	short NoCritSh
	xor	eax,eax
	mov	[PatchCrit8001ShareLin],eax
	mov	[PatchCrit8101ShareLin],eax
NoCritSh:
    ;
    ; Set up WINSTART.BAT buffer on heap for SYS VM start
    ;
	VMMCall _HeapAllocate,<<(SIZE DM_Exec_VM_Struc)+128+128>,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short DDID10
	debug_out "Could not alloc memory to do WINSTART.BAT processing"
DDID10:
ENDIF
	jz	short DDISkipPreBat
	mov	[DEVHeapHandle], eax
	mov	edi,eax
    ;
    ; See if WINSTART.BAT exists
    ;
	lea	edi,[edi+(SIZE DM_Exec_VM_Struc)]
	mov	edx, offset32 WinstrtName

	VMMcall OpenFile

	jc	short DDICancel 	; File doesn't exist, no WINSTART.BAT
	mov	ebx,eax
	mov	eax,3E00h		; Close

	VxDInt	21h
	jmp	short DDIContinue

DDICancel:
	xor	eax,eax
	xchg	eax, [DEVHeapHandle]

	VMMCall _HeapFree,<eax,0>

	jmp	short DDISkipPreBat

DDIContinue:
    ;
    ; Get name of COMMAND.COM for exec of WINSTART.BAT
    ;
	mov	esi, OFFSET32 Comspec_Str

	VMMCall Get_Environment_String

	mov	esi, edx
	mov	edi,[DEVHeapHandle]
	lea	edi,[edi+(SIZE DM_Exec_VM_Struc)+128]
	cld
DDIcopy_comspec:
	lodsb
	stosb
	or	al, al
	jnz	short DDIcopy_comspec
DDISkipPreBat:
    ;
    ; Set up DOSMGR_Copy_VM_Drive_State buffer on heap
    ;
	VMMCall _HeapAllocate,<[CDS_Size],0>

	or	eax,eax
IFDEF DEBUG
	jnz	short DDI10
	debug_out "Could not allocate DOSMGR_Copy_VM_Drive_State buffer"
DDI10:
ENDIF
	jz	DDIFatal
	mov	[DCDSHeapBuffer],eax
    ;
    ; Hook DOS related INT 2Fs
    ;
	mov	eax, 2Fh
	mov	esi, offset32 DOSMGR_Int_2F_VM

	VMMCall Hook_V86_Int_Chain

    ;
    ; Allocate 2 virtual mode call-backs for hooking Int 23h and 24h
    ; for protected mode programs.
    ;
	mov	esi, OFFSET32 DOSMGR_PM_Int_23_Hook
	VMMcall Allocate_V86_Call_Back
IFDEF DEBUG
	jnc	short DDI16
	debug_out "Could not allocate V86 break point 1 DOSMGR_Device_Init"
DDI16:
ENDIF
	jc	DDIFatal
	mov	[Int_23_Call_Back], eax

	mov	esi, OFFSET32 DOSMGR_PM_Int_24_Hook
	VMMcall Allocate_V86_Call_Back
IFDEF DEBUG
	jnc	short DDI17
	debug_out "Could not allocate V86 break point 2 DOSMGR_Device_Init"
DDI17:
ENDIF
	jc	DDIFatal
	mov	[Int_24_Call_Back], eax

    ;
    ; If we need to go into critical sections during Int 28h's then
    ; allocate a break point to hook the Int 28h vector.
    ;
	VMMCall Get_Cur_VM_Handle

	mov	edi, [ebx.CB_High_Linear]
	mov	eax, dword ptr [edi+(28h*4)]
	movzx	edx, ax
	shr	eax, 16
	shl	eax, 4
	add	eax, edx
	cmp	byte ptr [eax.edi], 0CFh	; Q: Does it point to an IRET?
	je	SHORT DOSMGR_Init_Patch 	; Yes, no need to hook
    ;
    ; Check for SYSTEM.INI override
    ;
	or	eax, -1 			; Assume we want it on
	xor	esi, esi			; Get string from [386ENH]
	mov	edi, OFFSET32 INIHookInt28	; Get this string

	VMMcall Get_Profile_Boolean

	test	eax, eax
	jz	SHORT DOSMGR_Init_Patch
	mov	esi, OFFSET32 DOSMGR_Int_28h_Crit_Hook

	VMMcall Allocate_V86_Call_Back
IFDEF DEBUG
	jnc	short DDI15
	debug_out "Could not allocate V86 break point 3 DOSMGR_Device_Init"
DDI15:
ENDIF
	jc	short DDIFatal
	mov	[Int28BreakPoint], eax
DOSMGR_Init_Patch:
    ;
    ; Init Patch stuff
    ;
	call	Init_Patch
    ;
    ; Instance the DOS arena for Win386.Exe. We do this because each VM
    ;	can have a different size which means that the arena size value
    ;	needs to be adjusted so that the DOS heap is consistent with the
    ;	VM size.
    ;
	VMMcall Get_PSP_Segment

	mov	[Exec_PSP_Seg], ax
	dec	eax
	shl	eax, 4
	mov	[DM_Arena_Inst.InstLinAddr], eax

	VMMCall _AddInstanceItem, <<offset32 DM_Arena_Inst>, 0>

	or	eax,eax
IFDEF DEBUG
	jnz	short DDI20
	debug_out "Could not instance DOS arena DOSMGR_Device_Init"
DDI20:
ENDIF
	jz	short DDIFatal
    ;
    ; Initialize the Fast-Text CON driver
    ;
      ;;;;  call    Fast_Text_Init

    ;
    ; Instance the devices specified in SYSTEM.INI and initialize the
    ;	device instancing services (if not done already)
    ;
	call	Get_Device_Instance
    ;
    ; Initialize the Hi DOS stuff if approp.
    ;
	call	DOSUMB_Device_Init_Second
IFDEF DEBUG
	jnc	short DMDID30
	debug_out "DOSUMB_Device_Init_Second failed DOSMGR_Device_Init"
DMDID30:
ENDIF
	jc	short DDIFatal
	ret

DDIFatal:
	VMMcall Fatal_Memory_Error

EndProc DOSMGR_Device_Init

BeginDoc
;******************************************************************************
;
;   DOSMGR_BackFill_Allowed  INITIALIZATION ONLY, DOSMGR VERSION >= 3.10
;
;   DESCRIPTION:
;	This service is used by the V86MMGR to tell if the DOS configuration
;	is proper for doing a low memory back fill.
;
;	The function of this service is dependant on the "high DOS" state.
;	Certain "high DOS" configs prevent low memory 640k backfill from
;	being possible.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry Set
;	    DO NOT backfill
;	Carry Clear
;	    Backfill is OK as far as DOS config is concerned.
;
;   USES:
;	FLAGS
;
;==============================================================================
EndDoc
BeginProc DOSMGR_BackFill_Allowed, SERVICE

	pushad
	xor	ecx,ecx 		; Function 0

	VMMCall Get_Next_Arena

	mov	[HiDosFlags],ecx
	mov	[Next_Base_DOS_Arena_Seg],eax
	mov	[HiDOSMemList],edx
	or	eax,eax 		; Clears carry
	jz	short DBFADone
    ;
    ; Must not have a per vm wraith arena
    ;
	cmp	[PerVmWraith],0
	jne	short DBFANo
    ;
    ; If the page # next arena is in is <= LastV86Page, cannot backfill
    ;
	mov	edx,eax
	shr	edx,8			; Page # Next DOS arena is in

	VMMCall _GetLastV86Page

	cmp	edx,eax
	ja	short DBFADone		; Carry clear if jump
DBFANo:
	stc
DBFADone:
	popad
	ret

EndProc DOSMGR_BackFill_Allowed

VxD_ICODE_ENDS


VxD_CODE_SEG

BeginDoc
;******************************************************************************
;
;   DOSMGR_Get_Version
;
;   DESCRIPTION:
;	Return DOSMGR version #
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = version, Major in AH, minor in AL
;
;   USES:
;	FLAGS,EAX
;
;==============================================================================
EndDoc

BeginProc DOSMGR_Get_Version, Service

	mov	eax,030Ah
	clc
	ret

EndProc DOSMGR_Get_Version

BeginDoc
;******************************************************************************
;
;   DOSMGR_Get_IndosPtr
;
;   DESCRIPTION:
;	Get linear address of INDOS ERRORMODE DOS variable
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX is linear address (V86 mode address) of DOS INDOS ERRORMODE WORD
;	    Points to a WORD, Low byte is ErrorMode, High byte is Indos.
;
;	    NOTE that this is a LOW linear address. To look at the value
;		in a VM which is not the current VM you must add the VM high
;		linear address to this value.
;
;   USES:
;	EAX, FLAGS
;
;==============================================================================
EndDoc
BeginProc  DOSMGR_Get_IndosPtr, SERVICE

	mov	eax,[ErrmodeIndosLAddr]
IFDEF DEBUG
	or	eax,eax
	jnz	short GIEP10
	debug_out "DOSMGR_Get_IndosPtr called before var initialized"
GIEP10:
ENDIF
	ret

EndProc  DOSMGR_Get_IndosPtr

VxD_CODE_ENDS


VxD_LOCKED_CODE_SEG

BeginDoc
;******************************************************************************
;
;   DOSMGR_Get_DOS_Crit_Status
;
;   DESCRIPTION:
;	This is an async service that will tell you if it is possible to call
;	DOS at the current time (whether DOS is in a critical section).
;
;   ENTRY:
;	None
;
;   EXIT:
;	Zero flag set if OK to call DOS now (DOS is "free", not in critical sectin)
;	Zero flag reset if NOT OK to call DOS now (DOS is "busy", in critical section)
;
;   USES:
;	Flags
;
;   NOTE: BEWARE OF INVALID ASSUMPTIONS.....
;	The return says NOTHING about whether WIN386 is in a critical section
;		at the moment.
;	DO NOT make incorrect assumptions about which VM is the one that "owns"
;		DOS right now. The NZ return simply means that "some VM" "owns"
;		DOS at the moment.
;	This call is intended for use by the PageSwap device in "paging through
;		DOS" configs so that PageSwap can tell if it is valid to page
;		now.
;
;==============================================================================
EndDoc

BeginProc DOSMGR_Get_DOS_Crit_Status, Async_Service

	push	eax
	mov	eax,[LowCritSigLin]
	or	eax,eax
	jz	short NoLowSig1
	movzx	eax,byte ptr [eax]
NoLowSig1:
	or	eax,[Dos_High_Crit_Owned]
	pop	eax
	ret

EndProc DOSMGR_Get_DOS_Crit_Status

VxD_LOCKED_CODE_ENDS


VxD_CODE_SEG



BeginDoc
;******************************************************************************
;
;   DOSMGR_LocalGlobalReg  DOSMGR VERSION >= 3.10
;
;   DESCRIPTION:
;	This service is an assist for the MMGR TestGlobalV86Mem service.
;	This is a 3.10 service that isn't in 3.00. Basically it returns
;	whether the indicated V86 memory region is LOCAL or GLOBAL memory
;
;	This routine says "Don't know" unless the region is in a LOCAL Hi
;	DOS region in which case it will say LOCAL. DO NOT MAKE INVALID
;	ASSUMPTIONS!!! The operation of this service supports only High DOS
;	configs of DOS versions >= 5.00. Other load high configs done by
;	LIM/UMBulators are supported only if the LIM/UMBulator hooks this
;	service and or the TestGlobalV86Mem service to make it work properly.
;
;	NOTE that this service is PAGE (4k) granular and not byte granular.
;
;   ENTRY:
;	EDX = Page number of start of region
;	EDI = Page number of end of region
;
;   EXIT:
;	EAX = 0 if page range is local
;	    = 1 if page range is global
;	    = 2 if page range is partially global and partially local
;	    = 3 if page range is unknown
;
;   USES:
;	EAX,Flags
;
;==============================================================================
EndDoc

BeginProc DOSMGR_LocalGlobalReg, SERVICE

	pushad

	cmp	[HiDOSTableCnt],0
	je	short LGRDontKnow
	cmp	[WantLocalHiDOS],0
	je	short LGRDontKnow
	cmp	[HiDOSTotalPgs],0
	je	short LGRDontKnow
	cmp	edx,edi
	ja	short LGRDontKnow
	cmp	edx,100h
	jae	short LGRDontKnow
	mov	esi,offset32 HiDOSTable
	mov	ecx,[HiDOSTableCnt]
	jecxz	LGRDontKnow
LGRChk:
	testmem [esi.HiDOSBFlags],HD_F_IsBad
	jnz	short LGRNxtBlk
	movzx	eax,[esi.HiDOSSeg]
	dec	eax				; Lead arena
	shr	eax,8				; Seg to Page#
	movzx	ebx,[esi.HiDOSSize]
	inc	ebx				; Lead arena
	testmem [esi.HiDOSBFlags],HD_F_HasTrail
	jz	short LGRNoTrl
	inc	ebx				; Trail arena
LGRNoTrl:
	shr	ebx,8				; Para cnt to page cnt
	add	ebx,eax
	dec	ebx				; Last page of block
	cmp	edi,eax 			; Region to test ends below
						;   start of Hi DOS block?
	jb	short LGRNxtBlk 		; Yes, not LOCAL Hi DOS region
	cmp	edx,ebx 			; Region to test starts above
						;   end of Hi DOS block?
	ja	short LGRNxtBlk 		; Yes, not LOCAL Hi DOS region
    ;
    ; Region to test ends above or at start of Hi DOS block and Starts
    ;	below or at end of Hi DOS block.
    ;
    ; If region to test ends above end of Hi DOS block or if it starts
    ;	below start of Hi DOS block, region overlaps. Else region is
    ;	LOCAL (ends below or at end of Hi DOS block and starts above
    ;	or at start of Hi DOS block).
    ;
	cmp	edi,ebx 			; Region to test ends above
						;   end of Hi DOS block?
	ja	short LGROver			; Yes, overlap
	cmp	edx,eax 			; Region to test starts below
						;   start of Hi DOS block?
	jb	short LGROver			; Yes, overlap
	jmp	short LGRLocal

LGRNxtBlk:
	add	esi,SIZE HiDOSBlock
	loop	LGRChk
LGRDontKnow:
	mov	[esp.Pushad_EAX],3
LGRDone:
	popad
	ret

LGRLocal:
	mov	[esp.Pushad_EAX],0
	jmp	short LGRDone

LGROver:
	mov	[esp.Pushad_EAX],2
	jmp	short LGRDone

EndProc DOSMGR_LocalGlobalReg

;******************************************************************************
;
;   DOSMGR_V86_Svc_Call
;
;   DESCRIPTION:
;	This set of V86 services of the DOSMGR device is provided for DOS to
;	use. These services are used primarily by ROMDOS at the current time.
;
;   ENTRY:
;	EBP -> Client Frame
;	EBX = VM Handle making call
;	Client_AX = Service number
;
;   EXIT:
;	Call specific
;
;   USES:
;	Call specific
;
;
;==============================================================================

BeginProc  DOSMGR_V86_Svc_Call

	movzx	eax, [ebp.Client_AX]		; Get function number

	cmp	eax, Max_V86_Service
	jae	SHORT V86Call_Bad
VMDACall_OK:
	Call	V86_Call_Table[eax*4]		; Call appropriate code
	ret

V86Call_Bad:
IFDEF DEBUG
	movzx	eax, [ebp.Client_AX]
	Debug_Out "Invalid function #EAX passed on DOSMGR_V86_Svc_Call VM #EBX"
ENDIF
	mov	[ebp.Client_AX], 0FFFFh
	setflag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	ret

EndProc DOSMGR_V86_Svc_Call

;******************************************************************************
;
;   V86_Get_Version
;
;   DESCRIPTION:
;	Get the V86 DOSMGR API version
;
;   ENTRY:
;	EBP -> Client Frame
;	EBX = VM Handle
;	Client_AX = 0
;
;   EXIT:
;	Client Carry clear
;	Client_AX = Version number
;
;   USES:
;	EAX, FLAGS
;
;==============================================================================

BeginProc  V86_Get_Version

	VxdCall DOSMGR_Get_Version

	mov	[ebp.Client_AX], ax
	clrflag [ebp.Client_EFLAGS], CF_Mask	; clear carry
	ret

EndProc  V86_Get_Version

;******************************************************************************
;
;   V86_Crit_SetFocus
;
;   DESCRIPTION:
;	Do a device critical setfocus to the current VM to handle a DOS
;	critical error event. This is used in the BIOS for the "please
;	insert disk for drive x:" message, and for the "Stack overflow"
;	errors in the DOS hardware interrupt stack switching code.
;
;   ENTRY:
;	EBP -> Client Frame
;	EBX = VM Handle
;	Client_AX = 1
;
;   EXIT:
;	Client Carry clear
;
;   USES:
;	EAX, EDX, ESI, Flags
;
;==============================================================================

BeginProc  V86_Crit_SetFocus

	call	DOSMGR_Crit_Set_Focus
	clrflag [ebp.Client_EFLAGS], CF_Mask	; clear carry
	ret

EndProc  V86_Crit_SetFocus

;******************************************************************************
;
;   V86_Crash_VM
;
;   DESCRIPTION:
;	Crash the current VM. This allows DOS to blow up the VM if it gets
;	to naughty code inside DOS. Currently the naughty code is in SDC.
;
;   ENTRY:
;	Client_AX = 2
;	EBX = VM Handle
;	EBP -> Client Frame
;
;   EXIT:
;	DOES NOT RETURN
;
;   USES:
;
;==============================================================================

BeginProc  V86_Crash_VM

	debug_out "V86_Crash_VM VM #EBX"
	mov	eax,GSDVME_DevNuke
	lea	edx,[DOSMGR_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	VMMjmp	Crash_Cur_VM

EndProc  V86_Crash_VM

;******************************************************************************
;
;   V86_Blk_Ent
;
;   DESCRIPTION:
;	This is used as part of the critical section signaling.
;	Its purpose is to do a blocking enter crit to wait for the
;	critical section.
;
;   ENTRY:
;	Client_AX = 3
;	EBX = VM Handle
;	EBP -> Client Frame
;
;   EXIT:
;	none
;
;   USES:
;
;==============================================================================

BeginProc  V86_Blk_Ent, High_Freq

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	mov	edx, [ebx.CB_VMID]
	mov	dh, dl
	mov	eax,[LowCritSigLin]
IFDEF DEBUG
	or	eax,eax
	jnz	short Foobo
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short Foobo
	debug_out "LowCritSigLin not set V86_Blk_Ent"
Foobo:
ENDIF
	mov	word ptr [eax],dx
	DM_CS_Queue_Out "Setting low crit owner to #AX", edx
	ret

EndProc  V86_Blk_Ent

;******************************************************************************
;
;   V86_Get_VMID_Ptr
;
;   DESCRIPTION:
;	Get V86 address of VMID byte. Can be used to get current VMID
;	without ring transitioning.
;
;   ENTRY:
;	Client_AX = 4
;	EBX = VM Handle
;	EBP -> Client frame
;
;   EXIT:
;	Client Carry Clear
;	    Client_ES:DI -> VMID byte
;	Client Carry Set
;	    Byte not available
;
;   USES:
;
;==============================================================================

BeginProc  V86_Get_VMID_Ptr

	setflag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	mov	ecx, [LowVMIDByteLin]
	jecxz	NoLowVMID2
	mov	eax,ecx
	shr	ecx,4
	and	ax,000Fh
	mov	[ebp.Client_ES],cx
	mov	[ebp.Client_DI],ax
	clrflag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
NoLowVMID2:
	ret

EndProc  V86_Get_VMID_Ptr

;******************************************************************************
;
;   V86_Media_Chng
;
;   DESCRIPTION:
;	Media change detected on indicated drive. Invalidate current
;	directory "currency" pointer inside MS-DOS for this drive
;	in all other VMs so that MS-DOS will "re-validate" the
;	current directory.
;
;   ENTRY:
;	Client_AX = 5
;	Client_BL = 0 based drive number (A: = 0, B: = 1, etc.)
;	EBX = VM Handle
;	EBP -> Client frame
;
;   EXIT:
;	Client Carry Clear
;	    Media change processed.
;	Client Carry Set
;	    Invalid drive spec (drive out of range, drive is not proper
;				local media type)
;
;   USES:
;	Client_FLAGS
;
;==============================================================================

BeginProc  V86_Media_Chng

	cmp	[CDSUpdFlag],0			; Enabled?
	je	short V86MchgOK 		; No.
	setflag [ebp.Client_EFLAGS], CF_Mask	; Set carry
	movzx	eax,[ebp.Client_BL]
	call	DOSMGR_CDSMediaChange
	jc	short V86MchgDone		; Bad drive spec
V86MchgOK:
	clrflag [ebp.Client_EFLAGS], CF_Mask	; Clear carry
V86MchgDone:
	ret

EndProc  V86_Media_Chng

;******************************************************************************
;
;   DOSMGR_CDSMediaChange
;
;   DESCRIPTION:
;	Flag a media change on the indicated drive.
;
;   ENTRY:
;	EAX = 0 based drive number
;	EBX = Current VM Handle
;
;   EXIT:
;	Carry Clear
;	    Media change processed.
;	Carry Set
;	    Invalid drive spec (drive out of range, drive is not proper
;				local media type)
;
;   USES:
;	EFLAGS
;
;==============================================================================

BeginProc  DOSMGR_CDSMediaChange

	pushad

	Assert_Cur_VM_Handle ebx

	mov	edi,[DM_CB_Offset]
	add	edi,ebx
	xor	esi,esi
	xchg	esi,[edi.DM_Inv_CDSEventHnd]

	VMMCall Cancel_VM_Event 	; Cancel event on current VM

	xor	ecx,ecx
	cmp	[Num_CDS],ecx
	je	DMCDSMDoneOK		; CDS vars not set yet
	cmp	[CDS_AddrLin],ecx
	je	DMCDSMDoneOK		; CDS vars not set yet
	cmp	[OneCDS_Size],ecx
	je	DMCDSMDoneOK		; CDS vars not set yet
	cmp	eax,26
	jae	short SkipBitReset
	btr	[edi.DM_Inv_CDSBitFld],eax ; Just got notification on this
					   ;  Drive in current VM so we
					   ;  should not touch the CDS
					   ;  for this drive.
SkipBitReset:
	call	DM_VM_Update_CDS	; perform outstanding updates on
					;   current VM
	cmp	eax,[Num_CDS]		; Drive in range?
	jae	DMCDSMError		; No
	mov	esi,[CDS_AddrLin]
	push	eax
	mul	[OneCDS_Size]		; Index into CDS array
	lea	esi,[esi+eax]		; Point at CDS in current VM
	pop	eax
	testmem [esi.curdir_flags],curdir_inuse
	jz	short DMCDSMError	; Drive is not hooked up
	testmem [esi.curdir_flags],(curdir_isnet+curdir_splice)
	jnz	short DMCDSMError	; Drive is net or spliced drive, no good
	mov	ecx,ebx
    ;
    ; Do a quick out for single VM case
    ;
	VMMcall Get_Next_VM_Handle

	cmp	ebx,ecx
	je	short DMCDSMDoneOK	; Only one VM, DONE....
    ;
    ; Update the CDS in all the other VMs
    ;
DM_CDSLoop:
	test	[ebx.CB_VM_Status],VMStat_Not_Executeable
	jnz	short DM_CDSSkip
	mov	edi,[DM_CB_Offset]
	add	edi,ebx
	bts	[edi.DM_Inv_CDSBitFld],eax
	test	[ebx.CB_VM_Status],VMStat_Suspended
	jnz	short DM_CDSSchedEvnt
	xor	esi,esi
	xchg	esi,[edi.DM_Inv_CDSEventHnd]

	VMMCall Cancel_VM_Event 	; Cancel event on non-suspended VM

	call	DM_VM_Update_CDS	; perform outstanding updates on
					;   this VM
DM_CDSSkip:

	VMMcall Get_Next_VM_Handle

	cmp	ebx,ecx
	jne	DM_CDSLoop
DMCDSMDoneOK:
	clc
DMCDSMDone:
	popad
	ret

DM_CDSSchedEvnt:
	cmp	[edi.DM_Inv_CDSEventHnd],0
	jne	short DM_CDSSkip	; Event already scheduled
	mov	esi,offset32 DM_VM_Update_CDS

	VMMCall Schedule_VM_Event

	mov	[edi.DM_Inv_CDSEventHnd],esi
	jmp	short DM_CDSSkip

DMCDSMError:
	stc
	jmp	short DMCDSMDone

EndProc  DOSMGR_CDSMediaChange


;******************************************************************************
;
;   DM_VM_Update_CDS
;
;   DESCRIPTION:
;	Perform outstanding CDS updates on a VM
;
;   ENTRY:
;	EBX = VM Handle, VM is known to be runable.
;
;   EXIT:
;	None
;
;   USES:
;	EFLAGS
;
;==============================================================================

BeginProc  DM_VM_Update_CDS

	Assert_VM_Handle ebx

	pushad
	mov	edi,[DM_CB_Offset]
	add	edi,ebx
	mov	[edi.DM_Inv_CDSEventHnd],0
	mov	ecx,[Num_CDS]
	xor	eax,eax
	mov	esi,[CDS_AddrLin]
	add	esi,[ebx.CB_High_Linear]
UpdateCDSs:
	btr	[edi.DM_Inv_CDSBitFld],eax
	jnc	short SkipThisCDS
	testmem [esi.curdir_flags],curdir_inuse
	jz	short SkipThisCDS	; Drive is not hooked up
	testmem [esi.curdir_flags],(curdir_isnet+curdir_splice)
	jnz	short SkipThisCDS	; Drive is net or spliced drive, no good
	mov	[esi.curdir_ID],0FFFFh	; Invalidate current dir
SkipThisCDS:
	add	esi,[OneCDS_Size]
	inc	eax
	loop	UpdateCDSs
	popad
	ret

EndProc  DM_VM_Update_CDS

;******************************************************************************
;
;   DOSMGR_Sys_Control
;
;   DESCRIPTION:
;	Device call dispatcher
;
;   ENTRY:
;	Per call
;
;   EXIT:
;	Per call
;
;   USES:
;	Per call
;
;==============================================================================

Begin_Control_Dispatch DOSMGR_Sys

	Control_Dispatch Sys_Critical_Init, DOSMGR_Sys_Critical_Init
	Control_Dispatch Device_Init,	    DOSMGR_Device_Init
	Control_Dispatch VM_Critical_Init,  DOSMGR_VM_Critical_Init
	Control_Dispatch VM_Init,	    DOSMGR_VM_Init
	Control_Dispatch Create_VM,	    DOSMGR_Create_VM
	Control_Dispatch Resume_VM,	    DOSMGR_Resume_VM
	Control_Dispatch Suspend_VM,	    DOSMGR_Suspend_VM
	Control_Dispatch Sys_Critical_Exit, DOSMGR_Sys_Critical_Exit
	Control_Dispatch Sys_VM_Init,	    DOSMGR_Sys_VM_Init
	Control_Dispatch Sys_VM_Terminate,  SYS_VM_Term_Exit_Patch
	Control_Dispatch Init_complete,     DOSMGR_Init_Complete
	Control_Dispatch VM_Not_Executeable,DOSMGR_Not_Executeable
	Control_Dispatch Destroy_VM,	    DOSMGR_Destory_VM
	Control_Dispatch Begin_PM_App,	    DOSMGR_Begin_PM_App
	Control_Dispatch End_PM_App,	    DOSMGR_End_PM_App
	Control_Dispatch Close_VM_Notify,   DOSMGR_Close_VM
	Control_Dispatch Device_Reboot_Notify,	DOSMGR_Prepare_For_Reboot
	Control_Dispatch System_Exit,	    DOSMGR_System_Exit
IFDEF DEBUG
	Control_Dispatch Debug_Query,	    DOSMGR_Dump_Debug_Info
ENDIF

End_Control_Dispatch DOSMGR_Sys

;******************************************************************************
;
;   DOSMGR_Destroy_VM
;
;   DESCRIPTION:
;	Destroy this VM, clean up after it as needed
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	ALL but SEGS EBP EBX ESI EDI
;
;==============================================================================

BeginProc DOSMGR_Destory_VM

    ;
    ; Note that we do not have to worry about outstanding
    ;	Begin_Critical_sections, just the global event associated
    ;	with INDOS polling.
    ;
	mov	edx,[DM_CB_Offset]
	btr	[ebx.edx.DM_CB_Flags], DM_CB_F_IndosEvntBit
	jnc	short DM_DVM_Done
	mov	esi, [ebx.edx.DM_CB_Glbl_Evnt_Hand]

	VMMcall Cancel_Global_Event

DM_DVM_Done:
	jmp	short DOSMGR_Chk_Wrth

EndProc DOSMGR_Destory_VM


;******************************************************************************
;
;   DOSMGR_Not_Executeable
;
;   DESCRIPTION:
;	VM has exited and is now not executable, do clean up.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	ALL but SEGS EBP EBX ESI EDI
;
;==============================================================================

BeginProc DOSMGR_Not_Executeable

	cmp	ebx, [Int28CritVMHandle]
	jne	SHORT DOSMGR_Chk_Wrth
	Debug_Out "WARNING:  Dead VM #EBX owned Int 28h critical section"
	mov	[Int28CritVMHandle], 0

	public DOSMGR_Chk_Wrth
DOSMGR_Chk_Wrth label near

	Assert_VM_Handle ebx

	add	ebx,[DM_CB_Offset]
	xor	eax,eax
	xchg	eax,[ebx.DM_Wraith_Page_Hand]
	or	eax,eax
	jz	short DOSMGR_NE_Exit

	VMMCall _PageFree,<eax,0>

DOSMGR_NE_Exit:
	xor	eax,eax
	xchg	eax,[ebx.DM_VM_LocHiDOSHnd]
	or	eax,eax
	jz	short SkipHnd

	VMMCall _PageFree,<eax,0>

SkipHnd:
	clc					; No error
	ret

EndProc DOSMGR_Not_Executeable

;******************************************************************************
;
;   DOSMGR_Sys_VM_Init
;
;   DESCRIPTION:
;	Same as VM_Init but also do extra things, call SysInitDone to
;	free heap objects associated with instance data.
;
;   ENTRY:
;	EBX = SYS VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	FLAGS,EAX,EDX
;
;==============================================================================

BeginProc DOSMGR_Sys_VM_Init

	call	SysInitDone
    ;
    ; Set the initial UMB link state in the SYS VM properly
    ;
	call	DOSMGR_VM_Init

	jmp	short Finish_SYS_VM_Init

EndProc DOSMGR_Sys_VM_Init

;******************************************************************************
;
;   DOSMGR_VM_Critical_Init
;
;   DESCRIPTION:
;	In order to simulate interrupts (like DOS int 21h calls) into a VM
;	before the VM really exists (before initial virtual mode EXEC) we
;	need to have a virtual mode stack to run on. This routine sets that
;	stack up.
;
;	Also, certain code in DOS requires each VM to have a different USER_ID
;	value. Set the USER_ID value to the VMID. This allows each VM to be
;	treated like a different workstation by SHARE.
;
;   ENTRY:
;	EBP -> initial VM client frame
;	EBX = VM Handle
;
;   EXIT:
;	Carry Set
;	    Error
;	Carry clear
;	    OK
;
;   USES:
;	FLAGS,EAX,EDX
;
;==============================================================================

BeginProc DOSMGR_VM_Critical_Init

    ;
    ; Set the stack
    ;
	mov	edx, [DM_Exec_Mem_Stack_Ptr]
	mov	[ebp.Client_SP], dx		; Set client stack SS:SP
	shr	edx, 16
	mov	[ebp.Client_SS], dx
    ;
    ; Set the Low VM ID byte
    ;
	mov	ecx, [LowVMIDByteLin]
	jecxz	NoLowVMID
	add	ecx, [ebx.CB_High_Linear]
	mov	eax, [ebx.CB_VMID]
	mov	byte ptr [ecx],al
NoLowVMID:
    ;
    ; Set the INT 23 vector to point to our break point
    ;
	mov	eax,[INT23BreakPointAddr]
	mov	edx,[ebx.CB_High_Linear]
	mov	dword ptr [edx+(23h*4)],eax
    ;
    ; Link in the PER VM Files= table if approp
    ;
	call	SFT_VM_Crit_Init

	jc	short VMCIErr

Finish_SYS_VM_Init label near

	Assert_VM_Handle ebx
    ;
    ; Hook the Int 28h chain to force global Int 28h code to be executed
    ; in a critical section.  Note that we do this only if the break point
    ; has been allocated.
    ;
	mov	ecx, [Int28BreakPoint]
	jecxz	SHORT DOSMGR_Crit_Init_28_Hooked
	mov	edx, [ebx.CB_High_Linear]
	xchg	dword ptr [edx+(28h*4)], ecx
	mov	[Global_I28_Vector], ecx
DOSMGR_Crit_Init_28_Hooked:
    ;
    ; Set the DOS USER_ID variable to the VMID so SHAREing works correctly
    ;	between VMs
    ;
	mov	eax,[ebx.CB_VMID]
	mov	edx,[USER_ID_Laddr]
	add	edx, [ebx.CB_High_Linear]
	mov	word ptr [edx],ax
    ;
    ; If this is ROMDOS, make sure that the ROMDOS region is properly mapped.
    ;
	cmp	[DOSMGR_ROMDOSStartPage],0
	je	short NotRD2

	VMMCall _PhysIntoV86,<[DOSMGR_ROMDOSStartPage],ebx,[DOSMGR_ROMDOSStartPage],[DOSMGR_ROMDOSnPages],0>

NotRD2:
	clc
VMCIRet:
	ret

VMCIErr:
	mov	eax,GSDVME_InsMemDev
	lea	edx,[DOSMGR_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	stc
	jmp	short VMCIRet

EndProc DOSMGR_VM_Critical_Init

;******************************************************************************
;
;   DOSMGR_System_Exit
;
;   DESCRIPTION:
;	The instance data snapshot is now restored. Reset the CDS state
;	for all LOCAL drives so that DOS will "re-Validate" the current
;	directories that were restored from the instance data snapshot.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear
;
;   USES:
;	FLAGS,EAX,EDX
;
;==============================================================================

BeginProc DOSMGR_System_Exit

	cmp	[CDSUpdFlag],0		; Enabled?
	je	short DMSEDone		; No.
	mov	ecx,[Num_CDS]		; Vars set?
	jecxz	short DMSEDone
	mov	esi,[CDS_AddrLin]
	or	esi,esi
	jz	short DMSEDone
	cmp	[OneCDS_Size],0
	je	short DMSEDone
UpdExitCDSs:
	testmem [esi.curdir_flags],curdir_inuse
	jz	short SkipTCDSEx	; Drive is not hooked up
	testmem [esi.curdir_flags],(curdir_isnet+curdir_splice)
	jnz	short SkipTCDSEx	; Drive is net drive or spliced, no good
	mov	[esi.curdir_ID],0FFFFh	; Invalidate current dir
SkipTCDSEx:
	add	esi,[OneCDS_Size]
	loop	UpdExitCDSs
DMSEDone:
	clc
	ret

EndProc DOSMGR_System_Exit

;******************************************************************************
;
;   DOSMGR_Sys_Critical_Exit
;
;   DESCRIPTION:
;	Do clean up stuff
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear
;
;   USES:
;	FLAGS,EAX,EDX
;
;==============================================================================

BeginProc DOSMGR_Sys_Critical_Exit

	call	Exit_Patch
	call	Reset_Device_Tail
    ;
    ; Restore the INT 23 vector to point to the LOADER's handler
    ;	(recall that it got set back to the INT 23 break point from
    ;	the Instance data snapshot).
    ;
	Begin_Touch_1st_Meg
	mov	eax,[LoaderINT23]
	mov	dword ptr ds:[(23h*4)],eax
    ;
    ; Undo the crit section patches we did, if any.
    ;
	cld
	xor	edi,edi
	xchg	edi,[PatchCrit82Lin]
	or	edi,edi
	jz	short Skip82
	mov	esi,offset32 PatchCrit82Strt
	mov	ecx,PTCHCRT82SZ
	rep	movsb
Skip82:
	xor	edi,edi
	xchg	edi,[PatchCrit8001Lin]
	or	edi,edi
	jz	short Skip8001
	mov	esi,offset32 PatchCrit8001Strt
	mov	ecx,PTCHCRT8001SZ
	rep	movsb
Skip8001:
	xor	edi,edi
	xchg	edi,[PatchCrit8001BambiLin]
	or	edi,edi
	jz	short Skip8001Bmb
	mov	esi,offset32 PatchCrit8001Strt
	mov	ecx,PTCHCRT8001SZ
	rep	movsb
Skip8001Bmb:
	xor	edi,edi
	xchg	edi,[PatchCrit8101Lin]
	or	edi,edi
	jz	short Skip8101
	mov	esi,offset32 PatchCrit8101Strt
	mov	ecx,PTCHCRT8101SZ
	rep	movsb
Skip8101:
	xor	edi,edi
	xchg	edi,[PatchCrit8101BambiLin]
	or	edi,edi
	jz	short Skip8101Bmb
	mov	esi,offset32 PatchCrit8101Strt
	mov	ecx,PTCHCRT8101SZ
	rep	movsb
Skip8101Bmb:
	xor	edi,edi
	xchg	edi,[PatchCrit8002Lin]
	or	edi,edi
	jz	short Skip8002
	mov	esi,offset32 PatchCrit8002Strt
	mov	ecx,PTCHCRT8002SZ
	rep	movsb
Skip8002:
	xor	edi,edi
	xchg	edi,[PatchCrit8102Lin]
	or	edi,edi
	jz	short Skip8102
	mov	esi,offset32 PatchCrit8102Strt
	mov	ecx,PTCHCRT8102SZ
	rep	movsb
Skip8102:
	xor	edi,edi
	xchg	edi,[PatchCrit8001ShareLin]
	or	edi,edi
	jz	short Skip8001Share
	inc	edi
	jz	short Skip8001Share
	dec	edi
	mov	esi,offset32 PatchCrit8001Strt
	mov	ecx,PTCHCRT8001SZ
	rep	movsb
Skip8001Share:
	xor	edi,edi
	xchg	edi,[PatchCrit8101ShareLin]
	or	edi,edi
	jz	short Skip8101Share
	inc	edi
	jz	short Skip8101Share
	dec	edi
	mov	esi,offset32 PatchCrit8101Strt
	mov	ecx,PTCHCRT8101SZ
	rep	movsb
Skip8101Share:
	End_Touch_1st_Meg
	clc
	ret

EndProc DOSMGR_Sys_Critical_Exit


BeginDoc
;******************************************************************************
;
;   _DOSMGR_Set_Exec_VM_Data
;
;   DESCRIPTION:
;	_DOSMGR_Set_Exec_VM_Data(VMHandle,CommTail,PRGName,InitDrvDir)
;
;	Can be called at Create_VM time as it does NOT simulate anything
;	into the VM, just sets instance data up.
;
;	This service SETS the data for the initial EXEC into a VM. It
;	is reserved for use by the SHELL VxD.
;
;   ENTRY:
;	VMHandle = VM_Handle to set EXEC data of
;	CommTail -> Command tail for exec
;		    THIS IS IN PROPER EXEC SYSTEM CALL FORM!!!!!
;		    Cnt,"tail string",0Dh
;		    NOTE THAT 128 bytes are ALWAYS copied from here
;			(at least 128 bytes of present stuff better be here!!!!!)
;	PRGName -> EXEC name of program to EXEC
;		   NUL terminated. This is fed directly to the EXEC without
;		   modification.
;	InitDrvDir -> Initial Directory and drive for VM.
;		DRIVE LETTER MUST BE A CAPITAL LETTER IN RANGE!!!
;		String must be <= 64 chars including NUL terminator
;		FORM: "X:\rufhrufhru",0
;
;		If this pointer is NULL (== 0) the default directory won't
;		be set up. This form of the call is made by DOSMGR_Exec
;		(which handles DOS Exec calls from PM). OTHERS SHOULD NOT
;		USE THIS FORM!!!!
;
;   EXIT:
;	None.
;	NOTE THAT THIS ROUTINE MUST BE CALLED BEFORE CALLING _DOSMGR_Exec_VM
;
;   USES:
;	C Standard
;
;==============================================================================
EndDoc

BeginProc _DOSMGR_Set_Exec_VM_Data, SERVICE

	enter	0,0

	push	ebx
	push	esi
	push	edi

DSEVVMHnd equ	dword ptr [ebp+8]
DSEVCommT equ	dword ptr [ebp+12]
DSEVName  equ	dword ptr [ebp+16]
DSEVInitd equ	dword ptr [ebp+20]

	mov	ebx,DSEVVMHnd

	Assert_VM_Handle ebx

	mov	edx, [DM_Exec_Mem_Ptr]
	add	edx, [ebx.CB_High_Linear]
    ;
    ; Set envir ptr
    ;
	mov	[edx.DME_Exec_Param],0		; Inherit environment
    ;
    ; Set current drive and DIR
    ;
	lea	edi, [edx.DME_Default_Dir]
	mov	esi, DSEVInitd
	test	esi, esi     			; Q: Null pointer ?
	jnz	short DMCP1			;    N: copy
	xor	eax,eax
	cld
	stosd					; Store 0
	jmp	SHORT DMCP1Dn			;    Y: don't copy

DMCP1:
	mov	ecx, SIZE DME_Default_Dir
	cld
DMCP1Lp:
	lodsb
	stosb
	or	al,al
	jz	short DMCP1Dn
	loop	DMCP1Lp
DMCP1Dn:

	mov	esi, DSEVCommT
	lea	edi, [edx.DME_Exec_Tail]
	mov	eax, edi
	sub	eax, [ebx.CB_High_Linear]
	mov	ecx, (SIZE DME_Exec_Tail)/4
	cld
	rep	movsd
	shl	eax, 12
	shr	ax, 12
	mov	[edx.DME_Tail_Ptr], eax

	lea	edi, [edx.DME_Exec_FCB1]
	sub	edi, [ebx.CB_High_Linear]
	shl	edi, 12
	shr	di, 12
	mov	[edx.DME_FCB1_Ptr], edi
	mov	byte ptr [edx.DME_Exec_FCB1 + 0], 0
	mov	dword ptr [edx.DME_Exec_FCB1 + 1], "    "
	mov	dword ptr [edx.DME_Exec_FCB1 + 5], "    "
	mov	word ptr [edx.DME_Exec_FCB1 + 9],  "  "
	mov	byte ptr [edx.DME_Exec_FCB1 + 11], " "

	lea	edi, [edx.DME_Exec_FCB2]
	sub	edi, [ebx.CB_High_Linear]
	shl	edi, 12
	shr	di, 12
	mov	[edx.DME_FCB2_Ptr], edi
	mov	byte ptr [edx.DME_Exec_FCB2 + 0], 0
	mov	dword ptr [edx.DME_Exec_FCB2 + 1], "    "
	mov	dword ptr [edx.DME_Exec_FCB2 + 5], "    "
	mov	word ptr [edx.DME_Exec_FCB2 + 9],  "  "
	mov	byte ptr [edx.DME_Exec_FCB2 + 11], " "

	mov	esi, DSEVName
	lea	edi, [edx.DME_Program_Str]
	mov	ecx, SIZE DME_Program_Str
	cld
DMCP2Lp:
	lodsb
	stosb
	or	al,al
	jz	short DMCP2Dn
	loop	DMCP2Lp
	debug_out "ERROR, Program string overflow _DOSMGR_Exec_VM"
DMCP2Dn:
	mov	edx,[DM_CB_Offset]
	setflag [ebx.edx.DM_CB_Flags],DM_CB_F_Exec_Set
	pop	edi
	pop	esi
	pop	ebx
	leave
	ret

EndProc _DOSMGR_Set_Exec_VM_Data

BeginDoc
;******************************************************************************
;
;   DOSMGR_Copy_VM_Drive_State
;
;   DESCRIPTION:
;	Copy the drive/current directory state of all drives
;	from one VM into another VM.
;
;	NOTE THAT THIS CALL DOES NOT CHANGE THE CURRENT DRIVE OF THE
;	DESTINATION VM.
;
;	This call does not disturb the InitDrvDir set with
;	_DOSMGR_Set_Exec_VM_Data if it is called before _DOSMGR_Exec_VM.
;	The processing of the InitDrvDir occurs in _DOSMGR_Exec_VM.
;
;	Can be called at Create_VM time as it does NOT simulate anything
;	into either VM, just copies instance data from one to the other.
;
;   ENTRY:
;	EBX = DESTINATION VM handle for drive state copy
;	ESI = SOURCE VM handle for drive state copy
;
;   EXIT:
;	None.
;
;   USES:
;	FLAGS
;
;==============================================================================
EndDoc

BeginProc DOSMGR_Copy_VM_Drive_State, SERVICE

	pushad
    ;
    ; We do this copy through a ring 0 buffer to prevent an instance data fault
    ;	thrash
    ;
	Assert_VM_Handle ebx
	Assert_VM_Handle esi

	mov	esi,[esi.CB_High_Linear]
	add	esi,[CDS_AddrLin]
	mov	edi,[DCDSHeapBuffer]
	mov	ecx,[CDS_Size]
	cld
	rep	movsb
	mov	esi,[DCDSHeapBuffer]
	mov	edi,[ebx.CB_High_Linear]
	add	edi,[CDS_AddrLin]
	mov	ecx,[CDS_Size]
	cld
	rep	movsb

	popad
	ret

EndProc DOSMGR_Copy_VM_Drive_State


BeginDoc
;******************************************************************************
;
;   _DOSMGR_Exec_VM
;
;   DESCRIPTION:
;	_DOSMGR_Exec_VM(VMHandle,V86Size,CallBk,RefData)
;	"Schedule the EXEC specified by previous call to
;	 _DOSMGR_Set_Exec_VM_Data and set other parameters of the EXEC.
;
;   ENTRY:
;	MUST BE PROCEEDED BY CALL TO _DOSMGR_Set_Exec_VM_Data
;	VMHandle = Cur_VM_Handle
;	V86Size = the size in PAGES of the VM (number of pages MapIntoVMed
;		  starting at First_VM_Page)
;		 NOTE THAT THIS SERVICE DOES NOTHING TO SET UP THIS MAP.
;		 This value is simply used to set the "DOS size" of the VM.
;	CallBk = Call back address for VM termination, == 0 if none.
;	RefData = Reference data for VM termination call back
;
;   CALL BACK:
;	ENTRY:
;	    EBP points to result client frame of EXEC
;	    EBX is VM Handle of VM
;	    EDX is Call back reference data
;
;	    Call back does what it wants to and returns. It must preserve
;		EBX, EBP and SEGS. When it returns the
;		normal VM termination sequence takes place. At this time
;		the VM is still in a "running" state. If the call back wishes
;		to delay the termination, it simple waits to return. Note
;		that you must do interrupt simulations into the VM to keep
;		the scheduler moving if you are holding the termination.
;
;   EXIT:
;	None. Caller will be called at CallBk address when VM terminates
;	NOTE THAT THE EXEC HAS NOT TAKEN PLACE WHEN THIS ROUTINE RETURNS!!!!!
;	    The VM Exec has been "scheduled" and will take place when the
;	    initial return to virtual mode occurs in the VM.
;
;   USES:
;	C Standard
;
;==============================================================================
EndDoc
BeginProc _DOSMGR_Exec_VM,SERVICE

	enter	0,0
	push	ebx
	push	esi
	push	edi

DEVVMHnd equ   dword ptr [ebp+8]
DEVSize  equ   dword ptr [ebp+12]
DEVCallB equ   dword ptr [ebp+16]
DEVRefD  equ   dword ptr [ebp+20]

	mov	ebx,DEVVMHnd

	Assert_Cur_VM_Handle ebx

	mov	edx,[DM_CB_Offset]
    ;
    ; Set Call back data for VM
    ;
IFDEF DEBUG
	cmp	[ebx.edx.DM_VM_Terminate_Call],0
	jz	short DMD10
	debug_out "_DOSMGR_Exec_VM called when term call back != 0"
DMD10:
	testmem [ebx.edx.DM_CB_Flags],DM_CB_F_Exec_Set
	jnz	short DMD20
	debug_out "_DOSMGR_Exec_VM called Without EXECdata set"
DMD20:
ENDIF
	mov	eax,DEVCallB
	mov	[ebx.edx.DM_VM_Terminate_Call],eax
	mov	eax,DEVRefD
	mov	[ebx.edx.DM_VM_Terminate_RefData],eax
    ;
    ;	Adjust the VM's DOS arena and BIOS size to reflect VM size.
    ;
    ;	Also adjust the Hi DOS UMB link value inside DOS so that the
    ;	high arenas can be linked in correctly.
    ;
	VMMcall _GetFirstV86Page		; EAX = Page start of VM memory

	add	eax, DEVSize			; EAX = Pages allocated to VM
	shl	eax, 2				; Cvt pages to K bytes (*4)
	mov	esi, [ebx.CB_High_Linear]
	mov	WORD PTR [esi.BIOSMEMSIZE], ax	;Plug the BIOS memory size
    ;
    ; Check for all of the weird boundary arena cases
    ;
	movzx	ecx, [Exec_PSP_Seg]
	lea	edi, [ecx-1]			; EDI = Arena segment
	shl	edi, 4				; EDI -> DOS arena to adjust
	testmem [HiDosFlags],GNA_IsHighDOS
	jnz	short DMEVMHiDOS1
	cmp	[esi.edi.arena_signature], arena_signature_end
IFDEF DEBUG
	jne	short DMEVMD20
	cmp	[PerVmWraith],0
	je	short DMEVMD20
	debug_out "WIN386 PSP arena is last, but PerVmWraith != 0 DOSMGR_Exec_VM"
	cmp	[esi.edi.arena_signature], arena_signature_end
DMEVMD20:
ENDIF
	je	NormLastArena
DMEVMHiDOS1:
	cmp	[PerVmWraith],0
	je	DoStdArenaLink
    ;
    ; Set up the wraith. If the VM goes up to LastV86Page, happy, just
    ;	build the arena. Else have to allocate a "wraith page" and map
    ;	it at LastV86Page. SYS VM is a special case if we have a
    ;	HiDOSUMB_ProtPg.
    ;
	push	eax
	shr	eax, 2				; K bytes back to pages
	dec	eax				; Last page of VM
	push	eax

	VMMCall _GetLastV86Page

	cmp	eax,dword ptr [esp]		; Simple case?
	je	SimpleWraith			; Yes, VM goes up to wraith
IFDEF DEBUG
	ja	short DMEVMD21
	debug_out "Odd case, not simple wraith LastV86 < End of VM DOSMGR_Exec_VM"
DMEVMD21:
ENDIF
	jb	StdArenaLinkP
    ;
    ; Have to allocate a page to map at LastV86Page to build wraith.
    ;	If this alloc fails, we sort of punt as best we can and modify
    ;	the wraith by moving it down (not the most compatible thing
    ;	to do).
    ;
    ;	Last para of LastV86Page   Wraith arena from PerVMWraithData
    ;	First para of LastV86Page  Free arena up to last para of LastV86Page
    ;
    ;	Last Para Of VM 	   Wraith that describes up to LastV86Page.
    ;				   If GNA_IsHighDOS, WORD stored at
    ;				   HiDOSUMB_Head_Lin changed to this SEG
    ;				   address as we have basically moved the
    ;				   start of the HiDOS arena chain down to
    ;				   here.
    ;
    ;	Allocate Locked to make sure we can map it.
    ;
    ;	If SYS VM and have HiDOSUMB_ProtPg, use it.
    ;
	cmp	[HiDOSUMB_ProtPg],0
	je	short DMEVNoProt

	VMMCall Test_SYS_VM_Handle

	jne	short DMEVNoProt

	VMMCall _GetLastV86Page

	cmp	eax,[HiDOSUMB_ProtPg]	; Mapping in same loction?
IFDEF DEBUG
	je	short DMEVD200
	trace_out "No HiDOSUMB_ProtPg in SYS VM 1, location change DOSMGR_Exec_VM"
DMEVD200:
ENDIF
	jne	short DMEVNoProt	; No, just ignore the prot page
	push	eax

	VMMCall _PhysIntoV86,<[HiDOSUMB_ProtPg],ebx,eax,1,0>

	jmp	short DMEVCheckRet

DMEVNoProt:

	VMMCall _PageAllocate,<1,PG_VM,ebx,0,0,0,0,PageLocked>

	or	eax,eax
	jz	PanicWraithMod

	mov	edx,[DM_CB_Offset]
	mov	[ebx.edx.DM_Wraith_Page_Hand],eax
	mov	edx,eax

	VMMCall _GetLastV86Page

	push	eax

	VMMCall _MapIntoV86,<edx,ebx,eax,1,0,0>

DMEVCheckRet:
	or	eax,eax
	pop	eax				; LastV86Page
	jz	PanicWraithModFree
    ;
    ; Unlock the wraith mem unless V86 locked
    ;
	mov	edx,[DM_CB_Offset]
	testmem [ebx.edx.DM_CB_Flags],DM_CB_F_V86Locked
	jnz	short DMEVMLocked
	cmp	[ebx.edx.DM_Wraith_Page_Hand],0 ; If SYS VM and HiDOSUMB_ProtPg
	je	short DMEVMLocked
	push	eax

	VMMCall _PageUnlock,<[ebx.edx.DM_Wraith_Page_Hand],1,0,0>

	pop	eax
DMEVMLocked:
    ;
    ; Create Free arena at start of LastV86Page
    ;
	shl	eax,12				; Lin addr of LastV86Page
	mov	[esi.eax.Arena_signature],arena_signature_normal
	mov	[esi.eax.Arena_Owner], arena_owner_system
	mov	[esi.eax.Arena_Size],(4096 SHR 4) - 2 ; One Arena at each end
    ;
    ; Create Wraith arena at end of LastV86Page
    ;
	add	eax,00000FF0h			; Last paragraph of page which
						;  is where wraith goes
	add	eax,esi 			; Point at it at high linear
	xchg	eax,edi
	push	esi
	mov	esi,offset32 PerVMWraithData
	mov	ecx,16/4
	cld
	rep	movsd				; Copy in end LastV86Page wraith
	pop	esi
	xchg	eax,edi
    ;
    ; Create Wraith arena at end of VM address space and if Hi DOS, set
    ;	the Hi_DOS UMB_Head address to this wraith.
    ;
	VMMCall _GetLastV86Page

	shl	eax,8				; Page to segment
	mov	ecx,eax
	pop	eax				; Last page of VM
	add	esp,4*1 			; Discard saved size in K
	shl	eax,8				; SEG addr of Last page of VM
;;	  add	  eax,000000FFh 		  ; Last paragraph of page which
;;						  ;  is where wraith goes
	or	al,0FFh
	testmem [HiDosFlags],GNA_IsHighDOS	; Hi DOS?
	jz	short DMEVMNoHiDOS1		; No
	mov	edx,[HiDOSUMB_Head_Lin]
	mov	word ptr [esi.edx],ax		; Set UMB_Head inside DOS
DMEVMNoHiDOS1:
	sub	ecx,eax 			; Size of wraith INCLUDING
						;  arena at EAX
IFDEF DEBUG
	ja	short DMEVMD100
	debug_out "Arena size underflow 4 DOSMGR_Exec_VM"
DMEVMD100:
ENDIF
	dec	ecx				; Drop arena itself from size
IFDEF DEBUG
	jnz	short DMEVMD110
	debug_out "Arena size == 0 4 DOSMGR_Exec_VM"
DMEVMD110:
ENDIF
	shl	eax,4				; Seg to Lin addr
	mov	[esi.eax.Arena_signature],arena_signature_normal
	mov	[esi.eax.Arena_Owner], 8	; Alloced to system
	mov	[esi.eax.Arena_Size],cx
	movzx	ecx, [Exec_PSP_Seg]
	shr	eax,4				; Seg addr of wraith at end
	jmp	SetPSPArenaSize

PanicWraithModFree:
	debug_out "Couldn't Map Wraith Page DOSMGR_Exec_VM"
	xor	eax,eax
	mov	edx,[DM_CB_Offset]
	xchg	eax,[ebx.edx.DM_Wraith_Page_Hand]
	or	eax,eax 			; If SYS VM and HiDOSUMB_ProtPg
	jz	short PSkipFree

	VMMCall _PageFree,<eax,0>

PSkipFree:
    ;
    ; Replace existing PerVMWraith with one at end of VM address space
    ;	which "skips over" the actual per vm wraith. If Hi DOS, set
    ;	the Hi_DOS UMB_Head address to this wraith.
    ;
PanicWraithMod:
	debug_out "Prob Alloc or Map Wraith, move wraith down DOSMGR_Exec_VM"

	VMMCall _GetLastV86Page

	shl	eax,8				; Page to segment
;;	  add	  eax,000000FFh 		  ; Last paragraph of page which
;;						  ;  is where per vm wraith
;;						  ;  was supposed to go.
;;	  inc	  eax				  ; The wraith arena itself
	add	eax,00000100h
	movzx	ecx,[PerVMWraithData.arena_size]; Size of correct wraith
	add	ecx,eax 			; SEG addr of next arena
	pop	eax				; Last page of VM
	add	esp,4*1 			; Discard saved size in K
	shl	eax,8				; SEG addr of Last page of VM
;;	  add	  eax,000000FFh 		  ; Last paragraph of page which
;;						  ;  is where wraith goes
	or	al,0FFh
	testmem [HiDosFlags],GNA_IsHighDOS	; Hi DOS?
	jz	short DMEVMNoHiDOS3		; No
	mov	edx,[HiDOSUMB_Head_Lin]
	mov	word ptr [esi.edx],ax		; Set UMB_Head inside DOS
DMEVMNoHiDOS3:
	sub	ecx,eax 			; Size of wraith INCLUDING
						;  arena at EAX
IFDEF DEBUG
	ja	short DMEVMD80
	debug_out "Arena size underflow 3 DOSMGR_Exec_VM"
DMEVMD80:
ENDIF
	dec	ecx				; Drop arena itself from size
IFDEF DEBUG
	jnz	short DMEVMD90
	debug_out "Arena size == 0 3 DOSMGR_Exec_VM"
DMEVMD90:
ENDIF
	shl	eax,4				; SEG to Laddr
	mov	dl,[PerVMWraithData.arena_signature]
	mov	[esi.eax.Arena_signature],dl
	mov	dx,[PerVMWraithData.arena_Owner]
	mov	[esi.eax.Arena_Owner], dx
	mov	[esi.eax.Arena_Size],cx
	movzx	ecx, [Exec_PSP_Seg]
	shr	eax,4				; Seg addr of wraith at end
	jmp	SetPSPArenaSize

    ;
    ; In this case we do not have to change the value stored at
    ;	HiDOSUMB_Head_Lin because the VM memory goes all the way up to
    ;	the location of the PerVMWraith.
    ;
SimpleWraith:
	cmp	[HiDOSUMB_ProtPg],0
	je	short DMEVNoProt2

	VMMCall Test_SYS_VM_Handle

	jne	short DMEVNoProt2
	mov	eax,dword ptr [esp]
	cmp	eax,[HiDOSUMB_ProtPg]	; Mapping in same loction?
IFDEF DEBUG
	je	short DMEVD210
	trace_out "No HiDOSUMB_ProtPg in SYS VM 2, location change DOSMGR_Exec_VM"
DMEVD210:
ENDIF
	jne	short DMEVNoProt2	; No, just ignore the prot page
	push	ecx
	push	eax
	xor	eax,eax

	VxDCall V86MMGR_Get_Version

	cmp	eax,030Ah
IFDEF DEBUG
	jae	short DMEVD115
	debug_out "V86MMGR version #EAX does not have V86MMGR_ResetBasePages service DOSMGR_Exec_VM"
DMEVD115:
ENDIF
	pop	eax
	pop	ecx
	jb	short DMEVNoProt2
	push	ecx
	mov	ecx,1

	VxDCall V86MMGR_ResetBasePages

IFDEF DEBUG
	jnc	short DMEVD120
	trace_out "HiDOSUMB_ProtPg #EAX going to waste V86MMGR couldn't use it DOSMGR_Exec_VM"
DMEVD120:
ENDIF
	pop	ecx
DMEVNoProt2:
	pop	eax				; LastV86Page
	add	esp,4*1 			; Discard the saved size
	shl	eax,12				; Page number to linear address
	add	eax,00000FF0h			; Last paragraph of page which
						;  is where wraith goes
	add	eax,esi 			; Point at it at high linear
	push	eax
	xchg	eax,edi
	push	esi
	push	ecx
	mov	esi,offset32 PerVMWraithData
	mov	ecx,16/4
	cld
	rep	movsd				; Copy in end LastV86Page wraith
	pop	ecx
	pop	esi
	xchg	eax,edi
	pop	eax
	shr	eax,4				; Segment of the wraith arena
	jmp	SetPSPArenaSize

StdArenaLinkP:
	pop	eax			; Last page of VM, discard
	pop	eax			; Size of VM in K
DoStdArenaLink:
    ;
    ; Check if Next_Base_DOS_Arena_Seg is at the very start of the next page
    ;	after the end of the VM
    ;
IFDEF DEBUG
	cmp	[Next_Base_DOS_Arena_Seg],0
	jne	short DMEVMD25
	debug_out "Supposed to do arena link but Next_Base_DOS_Arena_Seg == 0 DOSMGR_Exec_VM"
DMEVMD25:
ENDIF
	shl	eax, 6				; Cvt K to paragraphs (*64)
						;  This is SEG addr of para
						;  right after VM
	cmp	eax,[Next_Base_DOS_Arena_Seg]
IFDEF DEBUG
	jne	short DMEVMD60
	testmem [HiDosFlags],GNA_IsHighDOS
	jz	short DMEVMD60
	debug_out "No PerVmWraith, but is HiDOS??? DOSMGR_Exec_VM"
	cmp	eax,[Next_Base_DOS_Arena_Seg]
DMEVMD60:
ENDIF
	je	SetPSPArenaSize
    ;
    ; Have to build a new wraith in the last para of the VM which describes
    ;	the area from the end of the VM up to Next_Base_DOS_Arena_Seg.
    ;	If GNA_IsHighDOS, WORD stored at HiDOSUMB_Head_Lin changed to
    ;	this SEG address as we have basically moved the start of the HiDOS
    ;	arena chain down to here.
    ;
	shr	eax, 8				; Paras back to pages
	dec	eax				; Last page of VM
	shl	eax,12				; Page number to linear address
	add	eax,00000FF0h			; Last paragraph of page which
						;  is where wraith goes
	mov	[esi.eax.Arena_signature],arena_signature_normal
	mov	[esi.eax.Arena_Owner], 8	; Alloced to system
	mov	edx,[Next_Base_DOS_Arena_Seg]
	shr	eax,4				; Lin addr to seg
	testmem [HiDosFlags],GNA_IsHighDOS	; Hi DOS?
	jz	short DMEVMNoHiDOS2		; No
	push	edx
	mov	edx,[HiDOSUMB_Head_Lin]
	mov	word ptr [esi.edx],ax		; Set UMB_Head inside DOS
	pop	edx
DMEVMNoHiDOS2:
	sub	edx,eax 			; Size in paras of wraith
						;  INCLUDING ARENA
IFDEF DEBUG
	ja	short DMEVMD30
	debug_out "Arena size underflow 1 DOSMGR_Exec_VM"
DMEVMD30:
ENDIF
	dec	edx				; Drop arena itself from size
IFDEF DEBUG
	jnz	short DMEVMD40
	debug_out "Arena size == 0 1 DOSMGR_Exec_VM"
DMEVMD40:
ENDIF
	shl	eax,4				; seg to lin addr
	mov	[esi.eax.Arena_Size],dx
	shr	eax,4				; Segment of the wraith arena
	jmp	short SetPSPArenaSize

NormLastArena:
	shl	eax, 6				; Cvt K to paragraphs (*64)
    ;
    ; Check for tacking on unused EBIOS memory
    ;
	push	ecx
	push	eax

	VxDCall EBIOS_Get_Version

	jc	short NoEBIOSTack
	cmp	eax, 200h
	jb	short NoEBIOSTack

	VxDCall EBIOS_Get_Unused_Mem

	jc	short NoEBIOSTack
	jecxz	NoEBIOSTack
	pushfd					; Save zero flag return
	cmp	eax,dword ptr [esp+4]		; Unused EBIOS butts end of VM?
	jne	short NoEBIOSTackP		; No, can't use it
	popfd					; Recover zero return
	jz	short EBTackSYS 		; jmp if EBIOS is global
    ;
    ; Unused EBIOS mem is local, can use it in all VMs
    ;
EBTackThisVM:
	add	dword ptr [esp],ecx		; Tack on unused EBIOS to VM
	jmp	short NoEBIOSTack

    ;
    ; Unused EBIOS mem is global, only use it in the SYS VM
    ;
EBTackSYS:

	VMMCall Test_SYS_VM_Handle

	je	short EBTackThisVM
	sub	esp,4				; counteract following pop
NoEBIOSTackP:
	pop	eax				; Discard flags
NoEBIOSTack:
	pop	eax
	pop	ecx
SetPSPArenaSize:
	sub	eax, ecx			; EAX = Arena size in paras
IFDEF DEBUG
	ja	short DMEVMD50
	debug_out "Arena size underflow 2 DOSMGR_Exec_VM"
DMEVMD50:
ENDIF
	mov	[esi.edi.Arena_Size], ax	; Set it
ArenaDone:

	VMMCall Begin_Nest_Exec

	Assert_Cur_VM_Handle ebx

	mov	esi, [ebx.CB_Client_Pointer]
    ;
    ; Set the current drive and directory specified
    ;
	mov	eax, [DM_Exec_Mem_Ptr]
	lea	edi, [eax.DME_Default_Dir]
	mov	ecx, [ebx.CB_High_Linear]
	mov	[esi.Client_AH], 0Eh
	mov	dl, BYTE PTR [ecx.edi]
    ;
    ; Note that if we have not set this, the contents at this location
    ;	are 0. The below SetDrive call will pass 0BFh as the drive number
    ;	which DOS will just ignore since it is bigger than 19h. The
    ;	set current directory call will point at a NUL string which
    ;	DOS will also ignore.
    ;
	sub	dl, "A"
	mov	[esi.Client_DL], dl
	mov	eax, 21h

	VMMCall Exec_Int

	mov	[esi.Client_AH], 3Bh
	shl	edi, 12
	shr	di, 12
	mov	[esi.Client_DX], di
	shr	edi, 16
	mov	[esi.Client_DS], di
	mov	eax, 21h

	VMMCall Exec_Int

SkipDrvDir:
    ;
    ; Display the COMMAND.COM banner if this is command.com and it's enabled
    ;
	cmp	[CmdBanFlag],0		; Enabled?
	je	NoCmdBanner		; No

	VMMCall Test_SYS_VM_Handle

	je	NoCmdBanner		; Not on SYS VM
    ;
    ; Is this COMMAND.COM?
    ;
	mov	edi, [DM_Exec_Mem_Ptr]
	add	edi, [ebx.CB_High_Linear]
	lea	edi, [edi.DME_Program_Str]
	mov	edx, edi
	xor	al,al
	mov	ecx,128
	cld
	repne	scasb			; EDI -> Byte after NUL
	dec	edi			; Back up to NUL
	mov	ecx,edi
	sub	ecx,edx
	jbe	NoCmdBanner		; Name too short
	cmp	ecx,11			; Min Length of "COMMAND.COM"
	jb	NoCmdBanner		; Name too short
	cmp	dword ptr [edi-4],"MOC."
	jne	short NoCmdBanner	; Not .COM
	cmp	dword ptr [edi-8],"DNAM"
	jne	short NoCmdBanner	; Not COMMAND .COM
	mov	eax,dword ptr [edi-12]
	shr	eax,8
	cmp	eax,"MOC"
	jne	short NoCmdBanner	; Not COMMAND .COM
	lea	edi,[edi-12]
	cmp	edi,edx 		; String is exactly "COMMAND.COM"?
	jbe	short CmdChkC		; Yes
	mov	al,byte ptr [edi]
	cmp	al,'\'
	je	short CmdChkC
	cmp	al,'/'
	je	short CmdChkC
	cmp	al,':'
	jne	short NoCmdBanner
CmdChkC:
    ;
    ; If this a "/c" command run (batch file), we DO NOT want to banner
    ;
	push	esi
	mov	esi, [DM_Exec_Mem_Ptr]
	add	esi, [ebx.CB_High_Linear]
	lea	esi, [esi.DME_Exec_Tail]
	cld
	lodsb
	movzx	ecx,al
	jecxz	YesCmdBanner
ChkForC:
	lodsb
	cmp	al,'/'			; Switch?
	jne	short NotC
	cmp	byte ptr [esi],'c'
	je	short NoCmdBannerP
	cmp	byte ptr [esi],'C'
	je	short NoCmdBannerP
NotC:
	loop	ChkForC
YesCmdBanner:

	mov	edx,offset32 CommandBanMsg
	push	ebx
	mov	ebx,1				; Write to standard output
	movzx	ecx,[CommandBanLen]
	mov	eax,00004000h

	VxDint	21h

	pop	ebx
NoCmdBannerP:
	pop	esi
NoCmdBanner:
    ;
    ; There is a problem with the way MS-DOS DOS REDIR redir stations work.
    ;	These REDIRs build an ID passed to the server which has to uniquely
    ;	ID each process on the machine. This ID is two words, one of the
    ;	words is provided by the SERVER and is the "MACHINE ID". The other
    ;	word is provided by the REDIR and it is simply set to the PSP address
    ;	of the DOS process making the DOS call. The problem is that under
    ;	WIN386 we can end up with two different processes (each running in
    ;	a different VM) which have the same PSP address because they were
    ;	both created with the same First_VM_Page.
    ;
    ;	To FIX this problem we shuffle the PSP starting address by a paragraph
    ;	based on the VMID. We do this by changing the WIN386 PSP setblock
    ;	(done before doing the EXEC) size by an appropriate amount set by
    ;	The PSP increment value which is at least 2. We subtract 1 from the
    ;	VMID so the adjust starts at 0:
    ;
    ;		VM 1	Adjust = 0 paras
    ;		VM 2	Adjust = 2 paras
    ;		VM 3	Adjust = 4 paras
    ;		VM 4	Adjust = 6 paras
    ;		...
    ;
    ;	NOTE also that this function is tied to the DOSNET device. The DOSNET
    ;	device is associated with the REDIR. There is also a SYSTEM.INI
    ;	override which can force a behavior change.
    ;
    ;	ADDITIONALLY we do the following. We make sure that the SYS VM (windows)
    ;	initial PSP falls on an EVEN PSP address, and all of the other VMs
    ;	initial PSP falls on an ODD PSP address. We do this by incrementing
    ;	the base PSP adjust value by one where appropriate
    ;
	xor	ecx,ecx 			; Set adjustment size to 0

	VxdCall DOSNET_Get_Version

	test	eax, eax			; Is DOSNET installed?
	jz	SHORT PSPAdjUseINIDefSet	; No, EAX = 0 (no adj) if jump

	VxdCall DOSNET_Do_PSP_Adjust

	jc	short DOSNETNoPSPAdj
DOSNETPSPAdj:
	or	eax,eax 			; Override allowed?
	jnz	short DoPSPAdj			; No
	inc	eax				; EAX = 1, do adjust
	jmp	short PSPAdjUseINIDefSet

DOSNETNoPSPAdj:
	or	eax,eax 			; Override allowed?
	jnz	NoPSPAdj			; No, EAX = 0 if no jump
PSPAdjUseINIDefSet:
	cmp	[INIPspAdj],2
	jae	short PSPAdjUseSetting
	movzx	eax,[INIPspAdj]
PSPAdjUseSetting:
	or	eax,eax 			; Adjust PSP address?
	jz	DEBFAR NoPSPAdj 		; No
DoPSPAdj:
	mov	ecx,[ebx.CB_VMID]
	dec	ecx
IFDEF DEBUG
	testreg ecx,0FFFFFF00H
	jz	short PSPADJD10
	debug_out "_DOSMGR_Exec_VM VMID overflow on PSP adjust"
PSPADJD10:
ENDIF
	mov	eax,ecx
	mul	[INIPspSz]
	mov	ecx,eax
    ;
    ; ecx is now the BASE PSP increment value
    ;
    ; Compute the address which is the PARA after the SETBLOCK size
    ;
	VMMcall _GetFirstV86Page		; EAX = Page start of VM memory

	shl	eax, 8				; Pages -> Paragraphs
	mov	dx, [Exec_PSP_Seg]		; DX = PSP segment
	sub	ax, dx				; Subtract PSP segment
	add	ax, cx				; Add on PSP adjust value
	add	ax, [Exec_PSP_Seg]		; ax = SEG ADDR
	movzx	eax,ax
	inc	eax				; One arena for environment
    ;
    ; Compute the size of ARGV[0]
    ;
	mov	edi, [DM_Exec_Mem_Ptr]
	add	edi, [ebx.CB_High_Linear]
	lea	edi, [edi.DME_Program_Str]
	mov	edx, edi
SzLpx:
	cmp	byte ptr [edi],0
	je	short GotStrSz
	inc	edi
	jmp	short SzLpx

GotStrSz:
	inc	edi				; Include NUL in size
	xchg	edi,edx
	sub	edx,edi 			; Length of argv[0]
	add	edx,2				; Two bytes for argc
	add	edx,[PassedEnvSizeBytes]	; Add size of ENV
	add	edx,15				; Para round up
	shr	edx,4				; Number of PARAs for ENV
	add	eax,edx 			; Addr of para after ENV
	inc	eax				; One arena for PROG
    ;
    ; EAX is now the SEG value where the PSP should end up in this VM
    ;
	VMMCall Test_SYS_VM_Handle

	jne	short NotSYSVMAdj
	testreg eax,0001b			; Even?
	jz	short NoPSPAdj			; Yes.
	inc	ecx				; Increase by one to make it
						;     even
	jmp	short NoPSPAdj

NotSYSVMAdj:
	testreg eax,0001b			; Odd?
	jnz	short NoPSPAdj			; Yes.
	inc	ecx				; Increase by one to make it
						;     odd
NoPSPAdj:
    ;
    ; Now tell DOS to deallocate memory that Win386.Exe owns
    ; PSP adjust value in ecx (cx)
    ;
	VMMcall _GetFirstV86Page		; EAX = Page start of VM memory

	shl	eax, 8				; Pages -> Paragraphs
	mov	dx, [Exec_PSP_Seg]		; DX = PSP segment
	sub	ax, dx				; Subtract PSP segment
	add	ax, cx				; Add on PSP adjust value
	mov	[esi.Client_ES], dx		; Client ES -> PSP segment
	mov	[esi.Client_BX], ax		; Client BX = Paras to keep
	mov	[esi.Client_AX], 4A00h		; Resize call
	mov	eax, 21h

	VMMCall Exec_Int

	mov	edx,[DM_CB_Offset]
    ;
    ; Set that we are waiting to SEE our EXEC call in the VM
    ;
	setflag [ebx.edx.DM_CB_Flags],DM_CB_F_Wait_Exec
    ;
    ; If this is the SYS VM check for WINSTART.BAT run
    ;
	setflag [ebx.edx.DM_CB_Flags],DM_CB_F_SYSPreBat ; Assume no batch file
IFDEF DEBUG
	mov	[ebx.edx.DM_CB_PspAdj],ecx
ENDIF
	VMMCall Test_SYS_VM_Handle
	jne	DEVNoPreBat
    ;
    ; Save real exec data in heap handle
    ;
	mov	edi, [DEVHeapHandle]
	or	edi,edi
	jz	DEVNoPreBat
	mov	esi, [DM_Exec_Mem_Ptr]
	add	esi, [ebx.CB_High_Linear]
	mov	ecx, SIZE DM_Exec_VM_Struc
	cld
	rep	movsb
	mov	edx,[DM_CB_Offset]
	clrflag [ebx.edx.DM_CB_Flags], DM_CB_F_SYSPreBat
    ;
    ; Change EXEC name to COMMAND.COM from COMSPEC
    ;
	mov	edi, [DM_Exec_Mem_Ptr]
	lea	edi, [edi.DME_Program_Str]
	add	edi, [ebx.CB_High_Linear]
	mov	esi, [DEVHeapHandle]
	lea	esi, [esi+(SIZE DM_Exec_VM_Struc)+128]
	mov	ecx, SIZE DME_Program_Str
	cld
	rep	movsb
    ;
    ; Change parameters to "/c ...WINSTART"
    ;
	mov	edi, [DM_Exec_Mem_Ptr]
	lea	edi, [edi.DME_Exec_Tail]
	add	edi, [ebx.CB_High_Linear]
	mov	esi, [DEVHeapHandle]
	lea	esi, [esi+(SIZE DM_Exec_VM_Struc)]
	mov	edx, edi		; edx -> length byte
	inc	edi			; Skip over length byte
	mov	eax," c/ "
	cld
	stosd
	mov	ecx,((SIZE DME_Exec_Tail) - 6)
					; Length byte " /c " + CR = 6
DEVWinstCopyLp:
	lodsb
	or	al,al
	jz	short DEVWinstCopyDone
	stosb
	loop	DEVWinstCopyLp
	jmp	short DEVWinstCopyDone2

DEVWinstCopyDone:
	sub	edi,4			; Back up over ".BAT"
DEVWinstCopyDone2:
	mov	al,0Dh
	stosb
	sub	edi,edx
	dec	edi			; Don't include length byte
	dec	edi			; Don't include CR terminator
	mov	eax,edi
	mov	byte ptr [edx],al	; Set length
	jmp	short DEVNoFreeHp

DEVNoPreBat:
	xor	eax,eax
	xchg	eax, [DEVHeapHandle]
	or	eax,eax
	jz	short DEVNoFreeHp

	VMMCall _HeapFree,<eax,0>

DEVNoFreeHp:
    ;
    ; Parse the FCBs for the exec
    ;

	Assert_Cur_VM_Handle ebx

	mov	esi,[ebx.CB_Client_Pointer]	; Point to the VM client frame
	mov	eax, [DM_Exec_Mem_Ptr]
	mov	ecx, [eax.DME_FCB1_Ptr]
	mov	[esi.Client_DI], cx
	shr	ecx, 16
	mov	[esi.Client_ES], cx
	lea	ecx, [eax.DME_Exec_Tail + 1]
	ror	ecx, 4				; Low nibble to high nibble
	mov	[esi.Client_DS], cx
	shr	ecx, 28 			; 16 + 12 to get low nibble
	mov	[esi.Client_SI], cx
	mov	[esi.Client_AX], 2901h
	push	eax
	mov	eax, 21h

	VMMCall Exec_Int

	pop	eax
	mov	ecx, [eax.DME_FCB2_Ptr]
	mov	[esi.Client_DI], cx
	shr	ecx, 16
	mov	[esi.Client_ES], cx
	mov	[esi.Client_AX], 2901h
	mov	eax, 21h

	VMMCall Exec_Int

	VMMCall End_Nest_Exec
    ;
    ; Set up the EXEC system call
    ;
    ; Set Client_ES:BX to the EXEC parameter block
    ;
	Assert_Cur_VM_Handle ebx

	mov	esi,[ebx.CB_Client_Pointer]	; Point to the VM client frame

	mov	eax, [DM_Exec_Mem_Ptr]
	lea	ecx, [eax.DME_Exec_Param]
	shl	ecx, 12
	shr	cx, 12
	mov	[esi.Client_BX], cx
	shr	ecx, 16
	mov	[esi.Client_ES], cx		; Client ES:BX -> Param block
    ;
    ; Set Client_DS:DS to the program name string
    ;
	lea	ecx, [eax.DME_Program_Str]
	shl	ecx, 12
	shr	cx, 12
	mov	[esi.Client_DX], cx
	shr	ecx, 16
	mov	[esi.Client_DS], cx		; Client ES:BX -> Param block
    ;
    ; Catch the back end of the EXEC
    ;
	mov	dx, [esi.Client_SS]
	shl	edx, 16
	mov	dx, [esi.Client_SP]		; Reference data for restore 'o
						; stack for hosebag 10NET

	push	esi				; Save client PTR
	xor	eax, eax			; No time-out
	mov	esi, offset32 DOSMGR_VM_Exec_IRET

	VMMCall Call_When_VM_Returns
    ;
    ; Simulate the exec int 21
    ;
	pop	esi				; Client PTR
	mov	[esi.Client_AX], 4B00h		; Exec DOS call
	mov	eax, 21h

	VMMCall Simulate_Int

	mov	ecx, [DM_CB_Offset]
	pop	edi
	pop	esi
	pop	ebx
	leave
	ret

EndProc _DOSMGR_Exec_VM


;******************************************************************************
;
;   DOSMGR_VM_Exec_IRET
;
;   DESCRIPTION:
;	This procedure will be called whenever a VM terminates (DOS IRETS from
;	the exec call).  If it is the system VM then this procedure exits
;	Win386, otherwise it destroys the VM after calling the call back
;	specified on _DOSMGR_Exec_VM
;
;   ENTRY:
;	EBX = VM handle of terminating VM
;	EDX = Client SS:SP to restore
;
;   EXIT:
;	None
;
;   USES:
;	All but EBX,EBP and SEGS
;
;==============================================================================

BeginProc DOSMGR_VM_Exec_IRET

IFDEF DEBUG
	Assert_Cur_VM_Handle ebx
	push	edx
	cmp	[ebp.Client_SP], dx
	jne	SHORT DOSMGR_Hoser_Stack_Hosed
	shr	edx, 16
	cmp	[ebp.Client_SS], dx
	je	SHORT DOSMGR_Stack_OK
DOSMGR_Hoser_Stack_Hosed:
	TRACE_OUT "BROKEN TSR/NETWORK!  Changed SS:SP across DOS Exec call!  Must have written"
	DEBUG_OUT "too much CPM code!"
DOSMGR_Stack_OK:
	pop	edx
ENDIF
	mov	[ebp.Client_SP], dx		    ; Restore stack for 10NET
	shr	edx, 16
	mov	[ebp.Client_SS], dx

	mov	ecx, [DM_CB_Offset]
    ;
    ; Check for finish of WINSTART.BAT
    ;
	bts	[ebx.ecx.DM_CB_Flags],DM_CB_F_SYSPreBatBit
	jnc	short FinishSYSStartup
    ;
    ; Reset ^C reflection status
    ;
	btr	[ebx.ecx.DM_CB_Flags],DM_CB_F_ReflectCtrlCBit
    ;
    ; Call the call back
    ;
	cmp	[ebx+ecx.DM_VM_Terminate_Call], 0
	jz	short DM_VM_Exit
	mov	edx,[ebx+ecx.DM_VM_Terminate_RefData]
	call	[ebx+ecx.DM_VM_Terminate_Call]
DM_VM_Exit:
	ret

FinishSYSStartup:
	mov	edi, [DM_Exec_Mem_Ptr]
	add	edi, [ebx.CB_High_Linear]
	mov	esi, [DEVHeapHandle]
IFDEF DEBUG
	VMMCall Test_SYS_VM_Handle
	je	short DVMEID05
	debug_out "DM_CB_F_SYSPreBatBit clear not in SYS VM DOSMGR_VM_Exec_IRET"
DVMEID05:
	or	esi,esi
	jnz	short DVMEID10
	debug_out "DEVHeapHandle is NUL DOSMGR_VM_Exec_IRET"
DVMEID10:
ENDIF
    ;
    ; Reset the client state to the true EXEC for the SYS VM
    ;
	mov	ecx, SIZE DM_Exec_VM_Struc
	cld
	rep	movsb
	xor	eax,eax
	xchg	eax, [DEVHeapHandle]

	VMMCall _HeapFree,<eax,0>

	mov	esi,[ebx.CB_Client_Pointer]	; Point to the VM client frame
	mov	eax, [DM_Exec_Mem_Ptr]
	lea	ecx, [eax.DME_Exec_Param]
	shl	ecx, 12
	shr	cx, 12
	mov	[esi.Client_BX], cx
	shr	ecx, 16
	mov	[esi.Client_ES], cx		; Client ES:BX -> Param block
    ;
    ; Set Client_DS:DS to the program name string
    ;
	lea	ecx, [eax.DME_Program_Str]
	shl	ecx, 12
	shr	cx, 12
	mov	[esi.Client_DX], cx
	shr	ecx, 16
	mov	[esi.Client_DS], cx		; Client ES:BX -> Param block
    ;
    ; Simulate the exec int 21
    ;
	push	esi
	xor	eax, eax			; No time-out
	mov	esi, offset32 DOSMGR_VM_Exec_IRET
	VMMCall Call_When_VM_Returns

	pop	esi
	mov	[esi.Client_AX], 4B00h		; Exec DOS call
	mov	eax, 21h
	VMMCall Simulate_Int

	jmp	DM_VM_Exit

EndProc DOSMGR_VM_Exec_IRET


;******************************************************************************
;
;   DOSMGR_Close_VM
;
;   DESCRIPTION:
;	It will attempt to force DOS call 4Ch into the VM until we are
;	back on the Win386 PSP.  This allows us to clean up the file system
;	(and hopefully network file systems) properly.
;
;   ENTRY:
;	None (current VM will be terminated)
;
;   EXIT:
;	If carry flag clear then
;	    Success -- VM terminated properly
;	else
;	    ERROR -- Could not shut down VM properly
;
;   USES:
;	Flags
;
;==============================================================================

%OUT Take into account DPMI apps

BeginProc DOSMGR_Close_VM

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	mov	eax, [DM_Exec_Mem_Ptr]
	lea	edx, [eax.DME_Stack]		; EDX -> Base of VM stack
	shl	edx, 12 			; Normalize to SEG:OFF
	shr	dx, 12
	add	dx, DME_Stack_Size		; Add size of stack to offset
	mov	[ebp.Client_SP], dx		; Set client stack SS:SP
	shr	edx, 16
	mov	[ebp.Client_SS], dx

	VMMcall Begin_Nest_V86_Exec

DOSMGR_CV_Loop:
	mov	[ebp.Client_AH], 51h
	mov	eax, 21h
	VMMcall Exec_Int

	movzx	eax, [ebp.Client_BX]
	cmp	ax, [Exec_PSP_Seg]
	je	DOSMGR_CV_Success

	shl	eax, 4
	mov	edi, eax
	VMMcall _TestGlobalV86Mem, <eax, 100h, 0>
	test	eax, eax
	jnz	SHORT DOSMGR_CV_Failed
	mov	ecx, [ebx.CB_High_Linear]

;------------------------------------------------------------------------------
;
;   Force an Int 21h 4Ch into this VM.	Make DOS return to us by sucking the
;   breakpoint for the Begin_Nest_Exec and shoving it into the right place
;   in the PDB so that DOS will return to us.
;
;------------------------------------------------------------------------------

	mov	ax, [ebp.Client_CS]
	shl	eax, 16
	mov	ax, [ebp.Client_IP]

	mov	[edi.ecx.PDB_Exit], eax 	; Shove breakpoint in PDB

	movzx	esi, [edi.ecx.PDB_Parent_PID]	; ESI -> Parent PDB
	shl	esi, 4
	cmp	esi, edi			; Q: Is this command.com?
	jne	SHORT DOSMGR_CV_Parent_Correct	;    N: Parent PID looks right
						;    Y: Force parent to Win386

	VMMcall _GetFirstV86Page
	shr	esi, 8				; Convert PSP to page
	cmp	eax, esi
	je	SHORT DOSMGR_CV_Shut_Down_OK

	call	DOSMGR_Set_Ugly_Error

DOSMGR_CV_Shut_Down_OK:
	movzx	esi, [Exec_PSP_Seg]
	mov	[edi.ecx.PDB_Parent_PID], si
	shl	esi, 4

DOSMGR_CV_Parent_Correct:
	mov	ax, [ebp.Client_SS]
	shl	eax, 16
	mov	ax, [ebp.Client_SP]
	sub	ax, SIZE user_environ	; "PUSH" DOS system call stack frame
	xchg	[esi.ecx.PDB_User_stack], eax

	mov	[ebp.Client_AX], 4CFFh

	push	eax

	mov	eax, 21h
	VMMcall Exec_Int			; Terminate PSP with -1 error

	pop	[esi.ecx.PDB_User_stack]

	jmp	DOSMGR_CV_Loop


DOSMGR_CV_Failed:
	call	DOSMGR_Set_Ugly_Error

DOSMGR_CV_Success:
DOSMGR_CV_Exit:
	VMMcall End_Nest_Exec
	clc
	ret

EndProc DOSMGR_Close_VM



;------------------------------------------------------------------------------
;
;   Procedure clears the "Nuke worked properly" bit for detailed error
;
;   USES:
;	Flags
;
;------------------------------------------------------------------------------

BeginProc DOSMGR_Set_Ugly_Error

	Assert_Cur_VM_Handle ebx

	pushad
	xor	ecx,ecx

	VMMCall GetSetDetailedVMError		; Get error
	and	eax, NOT GSDVME_OkNukeMask

	inc	ecx
	VMMcall GetSetDetailedVMError		; Set error

	popad
	ret

EndProc DOSMGR_Set_Ugly_Error


;******************************************************************************
;
;   DOSMGR_Prepare_For_Reboot
;
;   DESCRIPTION:
;	This control procedure will shove a disk reset into the current
;	VM for drives A: -> Last DOS drive.  This will hopefully flush any
;	write-behind caches before the system resets.
;
;	NOTE:  This code does not use the VxDint service because if the
;	       user hits Ctrl+Alt+Del at device init time, the DOS call
;	       mapping services will not be available.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear to indicate success
;
;   USES:
;	Can use EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc DOSMGR_Prepare_For_Reboot

	Push_Client_State
	VMMcall Begin_Nest_V86_Exec

	mov	[ebp.Client_AH], 19h
	mov	eax, 21h			; EAX STAYS 21h THROUGH PROC
	VMMcall Exec_Int
	mov	ch, [ebp.Client_AL]		; CH = Current drive

	mov	[ebp.Client_DL], 0		; Start with drive A:
WD_RMI_Flush_Loop:
	mov	[ebp.Client_AH], 0Eh		; Select the drive
	VMMcall Exec_Int
	mov	cl, [ebp.Client_AL]		; CL = Max # drives

	mov	[ebp.Client_AH], 0Dh		; Flush the drive
	VMMcall Exec_Int

	inc	[ebp.Client_DL] 		; Cli_DL = Next drive to flush
	cmp	[ebp.Client_DL], cl		; Q: Any more drives to flush?
	jb	SHORT WD_RMI_Flush_Loop 	;    Y: Keep looking

	mov	[ebp.Client_DL], ch
	mov	[ebp.Client_AH], 0Eh		; Select drive
	VMMcall Exec_Int

	VMMcall End_Nest_Exec
	Pop_Client_State

	clc
	ret

EndProc DOSMGR_Prepare_For_Reboot


;******************************************************************************
;
;   DOSMGR_Int_2A
;
;   DESCRIPTION:
;	This procedure handles the IBM multi-tasking hooks.  It looks for
;	the following AH values:
;	    80h (AL=Crit Section) -- Claim DOS critical section
;	    81h (AL=Crit Section) -- Release DOS critical section
;	    82h -- Release ALL dos critical sections
;	    84h -- Release time slice (int 28h like alternate that is used
;				       by less T&SR hosebags, and therefore
;				       more reliable)
;
;   ENTRY:
;	EBX = VM Handle
;	EBP -> Client frame of call
;
;   EXIT:
;	None
;
;   USES:
;	All but SEGS,EBP,EBX
;
;==============================================================================

VxD_DATA_SEG
DM_I2A_Call_Table LABEL DWORD
	dd	offset32 DM_I2A_Begin_DOS_Critical	    ; 80H
	dd	offset32 DM_I2A_End_DOS_Critical	    ; 81H
	dd	offset32 DM_I2A_Release_All_DOS_Critical    ; 82H
	dd	offset32 DM_I2A_Reflect 		    ; 83H
	dd	offset32 DM_I2A_DOS_Idle		    ; 84H
VxD_DATA_ENDS

BeginProc DOSMGR_Int_2A, High_Freq

	mov	eax, [ebp.Client_EAX]
	movzx	ecx, ah
	sub	ecx, 80h
	jb	SHORT DM_I2A_Reflect
	cmp	ecx, 4h
	ja	SHORT DM_I2A_Reflect
	mov	esi, [DM_CB_Offset]
	call	DM_I2A_Call_Table[ecx*4]
	jc	short DM_I2A_Exit
    ;
    ; Check for reflection of this signal to V86 mode
    ;
	cmp	[Reflect_Crit_Signals],0
	je	short DM_I2A_Exit	; Carry clear if jump
DM_I2A_Reflect:
	stc
DM_I2A_Exit:
	ret

DM_I2A_Begin_DOS_Critical:
	cmp	al, Max_DOS_Crit_Sections
IFDEF DEBUG
	jb	SHORT OkieDokie
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short OkieDokiea
	Debug_Out "Out of range critical section # #AL Begin Crit"
OkieDokiea:
	popfd
OkieDokie:
ENDIF
	jae	SHORT IgnoreCritBeg
	cmp	[Patch_Crit_Signals],01
	jne	short NoFixCrit80
	cmp	al,01
	je	short FixCrit8001
	cmp	al,02
	je	FixCrit8002
NoFixCrit80:
	cmp	[ebx.esi.DM_CB_DOS_Crit_Count],0 ; This VM already in high
						 ;   DOS crit?
	jne	short SkipCrt3			 ; Yes, just inc count(s)

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

SkipCrt3:
	inc	[Dos_High_Crit_Owned]
;;;;	    cmp     [LowCritSigLin], 0
;;;;	    je	    short NoLowCrit3
;;;;	    mov     edx,[HighCritCntLin]
;;;;	    Begin_Touch_1st_Meg
;;;;	    inc     byte ptr [edx]
;;;;	    End_Touch_1st_Meg
;;;;	    mov     ah,byte ptr [edx]
;;;;	Below is incorrect, this val is VMID not count
;;;;	    mov     edx,[LowCritSigLin]
;;;;	    mov     byte ptr [edx],ah
;;;;	    xor     ah,ah
;;;;NoLowCrit3:
IFDEF TestCritSections
	VMMcall Test_Sys_VM_Handle
	jne	SHORT Test_Other
	cmp	DWORD PTR [ebx+esi.DM_CB_DOS_Crit_Count], 0
	je	SHORT Righto
	Debug_Out "OOPS!!  In sys VM while other VM in DOS"

Test_Other:
	cmp	DWORD PTR [ebx+esi.DM_CB_DOS_Crit_Count], 0
	je	SHORT Righto
	Debug_Out "OOPS!!  other VM in DOS while sys vm owns it!"
Righto:
ENDIF
	add	ebx, esi
	inc	[ebx.DM_CB_DOS_Crit_Count]	; Increment DOS critical count
	movzx	eax, al
	inc	[ebx.DM_CB_Crit_Count][eax]
IgnoreCritBeg:
	clc
	ret

FixCrit8001:
	push	esi
	movzx	edx,[ebp.Client_CS]
	movzx	ecx,[ebp.Client_IP]
	shl	edx,4
	add	edx,ecx
	cmp	[PatchCrit8001Lin],edx
	je	StuffP8001
	cmp	[PatchCrit8001Lin],0
	jne	short BambiChk2
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT8001IPCHKSUB
	mov	ecx,PTCHCRT8001CHKSZ
	mov	esi,offset32 PatchCrit8001Chk
	cld
	repe	cmpsb
	je	DEBFAR StuffP8001
BambiChk2:
	cmp	[PatchCrit8001BambiLin],edx
	je	short StuffP8001Bambi
	cmp	[PatchCrit8001BambiLin],0
	jne	short ShareChk2
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT8001IPCHKSUB
	mov	ecx,PTCHCRT8001BMBCHKSZ
	mov	esi,offset32 PatchCrit8001Chk
	cld
	repe	cmpsb
	jne	short ShareChk2
StuffP8001Bambi:
	mov	edi,edx
	sub	edi,PTCHCRT8001IPSTRTSUB
	mov	[PatchCrit8001BambiLin],edi
	jmp	DEBFAR BambiSet2

ShareChk2:
	cmp	[PatchCrit8001ShareLin],edx
	je	short StuffP8001Share
	cmp	[PatchCrit8001ShareLin],0
IFDEF DEBUG
	je	short CP8001OK
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP8001OKa
	debug_out "Extra AX = 8001h sig fnd, DOSMGR_INT_2A"
CP8001OKa:
	popfd
CP8001OK:
ENDIF
	jne	short NoFixCrit80P2
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT8001IPCHKSUB
	mov	ecx,PTCHCRT8001BMBCHKSZ
	mov	esi,offset32 PatchCrit8001Chk
	cld
	repe	cmpsb
IFDEF DEBUG
	je	short CP8001OK2
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP8001OK2a
	debug_out "AX = 8001h crit code doesn't match expected, DOSMGR_INT_2A"
CP8001OK2a:
	popfd
CP8001OK2:
ENDIF
	jne	short NoFixCrit80P2
StuffP8001Share:
	mov	edi,edx
	sub	edi,PTCHCRT8001IPSTRTSUB
	mov	[PatchCrit8001ShareLin],edi
	jmp	short BambiSet2

StuffP8001:
	mov	edi,edx
	sub	edi,PTCHCRT8001IPSTRTSUB
	mov	[PatchCrit8001Lin],edi
BambiSet2:
	add	edi,[ebx.CB_High_Linear]
	mov	ecx,PTCHCRT8001SZ
	mov	esi,offset32 PatchCrit8001Patch
	cld
	rep	movsb
NoFixCrit80P2:
	pop	esi
	jmp	NoFixCrit80

FixCrit8002:
	push	esi
	movzx	edx,[ebp.Client_CS]
	movzx	ecx,[ebp.Client_IP]
	shl	edx,4
	add	edx,ecx
	cmp	[PatchCrit8002Lin],edx
	je	short StuffP8002
	cmp	[PatchCrit8002Lin],0
IFDEF DEBUG
	je	short CP8002OK
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP8002OKa
	debug_out "Extra AX = 8002h sig fnd, DOSMGR_INT_2A"
CP8002OKa:
	popfd
CP8002OK:
ENDIF
	jne	short NoFixCrit80P
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT8002IPCHKSUB
	mov	ecx,PTCHCRT8002CHKSZ
	mov	esi,offset32 PatchCrit8002Chk
	cld
	repe	cmpsb
IFDEF DEBUG
	je	short CP8002OK2
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP8002OK2a
	debug_out "AX = 8002h code doesn't match, DOSMGR_INT_2A"
CP8002OK2a:
	popfd
CP8002OK2:
ENDIF
	jne	short NoFixCrit80P
StuffP8002:
	mov	edi,edx
	sub	edi,PTCHCRT8002IPSTRTSUB
	mov	[PatchCrit8002Lin],edi
	add	edi,[ebx.CB_High_Linear]
	mov	ecx,PTCHCRT8002SZ
	mov	esi,offset32 PatchCrit8002Patch
	cld
	rep	movsb
NoFixCrit80P:
	pop	esi
	jmp	NoFixCrit80

DM_I2A_End_DOS_Critical:
	movzx	eax, al
	cmp	eax, Max_DOS_Crit_Sections
IFDEF DEBUG
	jb	SHORT OkieDokie2
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short OkieDokie2a
	Debug_Out "Out of range critical section # #AL End Crit"
OkieDokie2a:
	popfd
OkieDokie2:
ENDIF
	jae	SHORT DEC_Eat_Int
	cmp	[Patch_Crit_Signals],01
	jne	short NoFixCrit81
	cmp	al,01
	je	short FixCrit8101
	cmp	al,02
	je	FixCrit8102
NoFixCrit81:
	add	ebx, esi
	cmp	[ebx.DM_CB_Crit_Count][eax], 0
	je	SHORT DEC_Eat_Int
IFDEF DEBUG
	cmp	[Dos_High_Crit_Owned],0
	jnz	short DCS10
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short DCS10
	debug_out "Dos_High_Crit_Owned dec through 0"
DCS10:
ENDIF
	dec	[ebx.DM_CB_Crit_Count][eax]
	dec	[ebx.DM_CB_DOS_Crit_Count]	; Decrement DOS critical count
	dec	[Dos_High_Crit_Owned]
	jnz	short SkipCrt2

	VMMCall End_Critical_Section

SkipCrt2:
;;;;	    cmp     [LowCritSigLin], 0
;;;;	    je	    short NoLowCrit2
;;;;	    mov     esi,[HighCritCntLin]
;;;;	    Begin_Touch_1st_Meg
;;;;	    dec     byte ptr [esi]
;;;;	    End_Touch_1st_Meg
;;;;	    mov     ah,byte ptr [esi]
;;;;	below is incorrect if low crit != 0 and is VMID not count
;;;;	    mov     esi,[LowCritSigLin]
;;;;	    mov     byte ptr [esi],ah
;;;;	    xor     ah,ah
;;;;NoLowCrit2:
DEC_Eat_Int:
	cmp	[Indos_Polling_Enabled],0
	jne	short DEC_ClrCrt
DEC_Done:
	clc
	ret

DEC_ClrCrt:
	cmp	[ebx.DM_CB_DOS_Crit_Count],0	; Did we go to 0?
	jne	short DEC_Done			; No
	testmem [ebx.DM_CB_Flags], DM_CB_F_IndosStt
	jz	short DEC_Done

	VMMCall End_Critical_Section

	clrflag [ebx.DM_CB_Flags], DM_CB_F_IndosStt
	jmp	short DEC_Done

FixCrit8101:
	push	esi
	movzx	edx,[ebp.Client_CS]
	movzx	ecx,[ebp.Client_IP]
	shl	edx,4
	add	edx,ecx
	cmp	[PatchCrit8101Lin],edx
	je	StuffP8101
	cmp	[PatchCrit8101Lin],0
	jne	short BambiChk1
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT8101IPCHKSUB
	mov	ecx,PTCHCRT8101CHKSZ
	mov	esi,offset32 PatchCrit8101Chk
	cld
	repe	cmpsb
	je	DEBFAR StuffP8101
BambiChk1:
	cmp	[PatchCrit8101BambiLin],edx
	je	short StuffP8101Bambi
	cmp	[PatchCrit8101BambiLin],0
	jne	short ShareChk1
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT8101IPCHKSUB
	mov	ecx,PTCHCRT8101BMBCHKSZ
	mov	esi,offset32 PatchCrit8101Chk
	cld
	repe	cmpsb
	jne	short ShareChk1
StuffP8101Bambi:
	mov	edi,edx
	sub	edi,PTCHCRT8101IPSTRTSUB
	mov	[PatchCrit8101BambiLin],edi
	jmp	DEBFAR BambiSet1

ShareChk1:
	cmp	[PatchCrit8101ShareLin],edx
	je	short StuffP8101Share
	cmp	[PatchCrit8101ShareLin],0
IFDEF DEBUG
	je	short CP8101OK
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP8101OKa
	debug_out "Extra AX = 8101h sig fnd, DOSMGR_INT_2A"
CP8101OKa:
	popfd
CP8101OK:
ENDIF
	jne	short NoFixCrit81P
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT8101IPCHKSUB
	mov	ecx,PTCHCRT8101BMBCHKSZ
	mov	esi,offset32 PatchCrit8101Chk
	cld
	repe	cmpsb
IFDEF DEBUG
	je	short CP8101OK2
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP8101OK2a
	debug_out "AX = 8101h code doesn't match, DOSMGR_INT_2A"
CP8101OK2a:
	popfd
CP8101OK2:
ENDIF
	jne	short NoFixCrit81P
StuffP8101Share:
	mov	edi,edx
	sub	edi,PTCHCRT8101IPSTRTSUB
	mov	[PatchCrit8101ShareLin],edi
	jmp	short BambiSet1

StuffP8101:
	mov	edi,edx
	sub	edi,PTCHCRT8101IPSTRTSUB
	mov	[PatchCrit8101Lin],edi
BambiSet1:
	add	edi,[ebx.CB_High_Linear]
	mov	ecx,PTCHCRT8101SZ
	mov	esi,offset32 PatchCrit8101Patch
	cld
	rep	movsb
NoFixCrit81P:
	pop	esi
	jmp	NoFixCrit81

FixCrit8102:
	push	esi
	movzx	edx,[ebp.Client_CS]
	movzx	ecx,[ebp.Client_IP]
	shl	edx,4
	add	edx,ecx
	cmp	[PatchCrit8102Lin],edx
	je	short StuffP8102
	cmp	[PatchCrit8102Lin],0
IFDEF DEBUG
	je	short CP8102OK
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP8102OKa
	debug_out "Extra AX = 8102h sig fnd, DOSMGR_INT_2A"
CP8102OKa:
	popfd
CP8102OK:
ENDIF
	jne	short NoFixCrit81P2
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT8102IPCHKSUB
	mov	ecx,PTCHCRT8102CHKSZ
	mov	esi,offset32 PatchCrit8102Chk
	cld
	repe	cmpsb
IFDEF DEBUG
	je	short CP8102OK2
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP8102OK2a
	debug_out "AX = 8102h code doesn't match, DOSMGR_INT_2A"
CP8102OK2a:
	popfd
CP8102OK2:
ENDIF
	jne	short NoFixCrit81P2
StuffP8102:
	mov	edi,edx
	sub	edi,PTCHCRT8102IPSTRTSUB
	mov	[PatchCrit8102Lin],edi
	add	edi,[ebx.CB_High_Linear]
	mov	ecx,PTCHCRT8102SZ
	mov	esi,offset32 PatchCrit8102Patch
	cld
	rep	movsb
NoFixCrit81P2:
	pop	esi
	jmp	NoFixCrit81

DM_I2A_Release_All_DOS_Critical:
	.ERRNZ Max_DOS_Crit_Sections MOD 4
	cmp	[Patch_Crit_Signals],01
	je	short FixCrit082
NoFixCrit082:
	mov	ecx, Max_DOS_Crit_Sections / 4
	xor	eax, eax
	lea	edi, [ebx.esi.DM_CB_Crit_Count]
	cld
	rep	stosd
	xor	ecx, ecx
	xchg	ecx, [ebx.esi.DM_CB_DOS_Crit_Count]
	jecxz	SHORT DM_I2A_RADC_Exit
	mov	[Dos_High_Crit_Owned], eax

	VMMCall End_Critical_Section

DM_I2A_RADC_Exit:
	cmp	[LowCritSigLin], eax
	je	short NoLowCrit1
	mov	esi,[HighCritCntLin]
	Begin_Touch_1st_Meg
	mov	byte ptr [esi], al
	End_Touch_1st_Meg
	mov	esi,[LowCritSigLin]
	mov	ah,byte ptr [ebx.CB_VMID]
	cmp	ah,byte ptr [esi]	; Low crit claimed by this VM?
	jne	short NoLowCrit1	; No
	mov	byte ptr [esi],al	; Yes, unclaim the low crit
NoLowCrit1:
	cmp	[Indos_Polling_Enabled],0
	jne	short DEAC_ClrCrt
DEAC_Done:
	clc
	ret

FixCrit082:
    ;
    ; The DOS has two AH = 82h INT 2As. The second one is rarely used,
    ;	only at exit time, so we will just ignore it
    ;
	cmp	[PatchCrit82Lin],0
	jne	short NoFixCrit082
	push	esi
	movzx	edx,[ebp.Client_CS]
	movzx	ecx,[ebp.Client_IP]
	shl	edx,4
	add	edx,ecx
	mov	edi,edx
	add	edi,[ebx.CB_High_Linear]
	sub	edi,PTCHCRT82IPCHKSUB
	mov	ecx,PTCHCRT82CHKSZ
	mov	esi,offset32 PatchCrit82Chk
	cld
	repe	cmpsb
IFDEF DEBUG
	je	short CP82OK2
	pushfd
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CP82OK2a
	debug_out "AH = 82h code doesn't match, DOSMGR_INT_2A"
CP82OK2a:
	popfd
CP82OK2:
ENDIF
	jne	short NoFixCrit082P
StuffP82:
	mov	edi,edx
	sub	edi,PTCHCRT82IPSTRTSUB
	mov	[PatchCrit82Lin],edi
	add	edi,[ebx.CB_High_Linear]
	mov	ecx,PTCHCRT82SZ
	mov	esi,offset32 PatchCrit82Patch
	cld
	rep	movsb
NoFixCrit082P:
	pop	esi
	jmp	NoFixCrit082


DEAC_ClrCrt:
	testmem [ebx.esi.DM_CB_Flags], DM_CB_F_IndosStt
	jz	DEAC_Done

	VMMCall End_Critical_Section

	clrflag [ebx.esi.DM_CB_Flags], DM_CB_F_IndosStt
	jmp	DEAC_Done

DM_I2A_DOS_Idle:
	VMMcall Release_Time_Slice
	stc					; Reflect this one
	ret

EndProc DOSMGR_Int_2A

VxD_DATA_SEG

int2fDispTab label dword
.ERRNZ 10h-MultShare
	dd	offset32 I2F_Exclude_Share_Hook    ; 10h - SHARE multiplex
.ERRNZ 11h-MultNet
	dd	offset32 I2F_Exclude_Ext_Hook	   ; 11h - NET multiplex
.ERRNZ 12h-MultDOS
	dd	offset32 I2F_FASTOPEN_Hook	   ; 12h - DOS multiplex
	dd	offset32 I2F_Reflect_Int	   ; 13h
.ERRNZ 14h-NLSFUNC
	dd	offset32 I2F_Exclude_Ext_Hook	   ; 14h - NSLFUNC

VxD_DATA_ENDS

;******************************************************************************
;
;   DOSMGR_Int_2F_VM - Int 2F handler
;
;   DESCRIPTION:
;	Handle various DOS INT 2F signals
;
;	What most of these do is say that a DOS T&SR is loaded (such as SHARE)
;	even though it may not really be loaded to prevent the user from being
;	able to start one of these DOS extensions in a VM.
;
;   ENTRY:
;	EBX = VM Handle doing INT
;	EBP -> Client frame
;
;   EXIT:
;	Carry set or clear
;
;   USES:
;	ALL but SEGS,EBX,EBP
;
;==============================================================================

BeginProc DOSMGR_Int_2F_VM, High_Freq

	Assert_VM_Handle ebx

	mov	eax, [ebp.Client_EAX]
	movzx	esi, ah
	sub	esi, MultShare
	jc	short I2F_Reflect_Int
	cmp	esi, NLSFUNC - MultShare
	ja	short I2F_Reflect_Int
	jmp	int2fDispTab[esi*4]

;-----------------------------------------------------------------------------
;
; REFLECT this INT 2F Multiplex into the VM
;
I2F_Reflect_Int:
	stc					; Reflect int to next handler
	ret					; Return without doing anything

;-----------------------------------------------------------------------------
;
; This sits on the DOS kernel extension multiplexes and says that the
;   extension is INSTALLED. This may, or may not, be true, but what it
;   does is make absolutely sure that the extensions (REDIR, SHARE, NLSFUNC
;   cannot be installed in a "private to VM" context when WIN386 is running.
;
I2F_Exclude_Ext_Hook:
	test	al, al
	jnz	short I2F_Reflect_Int
I2F_Do_Exclude:
	mov	[ebp.Client_AL], -1
	jmp	short I2F_Consume_Int

;
; The SHARE hook is a little ODD on versions of DOS >= 4.0. This has to do
;   with the ridiculous "auto loading" of SHARE for large media. There
;   is an "additional" SHARE install function, 80h, which we must also trap.
;
I2F_Exclude_Share_Hook:
	test	al, al
	jz	short I2F_Do_Exclude
	cmp	[Major_DOS_Version],4
	jb	short I2F_Reflect_Int
	cmp	al, 80h
	jne	short I2F_Reflect_Int
	jmp	short I2F_Do_Exclude

;-----------------------------------------------------------------------------
;
; This sits on the DOS callback multiplex and says that FASTOPEN is INSTALLED.
;   This may, or may not, be true, but what it does is make absolutely sure
;   that FASTOPEN cannot be installed in a "private to VM" context.
;
I2F_FASTOPEN_Hook:
	cmp	al, 2Ah 			; Q: Is this FASTOPEN Install?
	jne	short I2F_Reflect_Int		;    N: Reflect it
	setflag [ebp.Client_Flags], CF_Mask	;    Y: Set client's Carry flag
I2F_Consume_Int:
	clc					; Don't reflect/Chain int
	ret

EndProc DOSMGR_Int_2F_VM


;******************************************************************************
;
;   DOSMGR_Int_23
;   DOSMGR_Int_23_Break_Point
;
;   DESCRIPTION:
;	Handle INT 23 related init problems. Basically cause ^Cs to be
;	IGNORED during WIN386 startup and while VMs are starting and
;	after they have stoped running. This is important because VMs
;	run "in the guise" of WIN386.EXE for a while, and we don't ever
;	want WIN386.EXE to get aborted out from under us.
;
;   ENTRY:
;	EBX =  Cur_VM_Handle
;	EBP -> Client Frame
;
;   EXIT:
;	Carry clear or set
;
;   USES:
;	All but SEGS,EBP,EBX
;
;==============================================================================

BeginProc DOSMGR_Int_23_Break_Point

	VMMCall Simulate_Far_Ret		; Leave Int flags on the stack

	setflag [ebp.Client_EFLAGS], CF_Mask	; Flag ABORT
	ret

EndProc DOSMGR_Int_23_Break_Point

BeginProc DOSMGR_Int_23

	add	ebx, [DM_CB_Offset]
	testmem [ebx.DM_CB_Flags],DM_CB_F_ReflectCtrlC	; Q: Reflect to VM?
	jz	short DM_I23_Eat			;    N: Eat it. This
							;	causes the VM
							;	to IRET to the
							;	INT 23 which
							;	causes DOS to
							;	IGNORE the ^C
							;	event.
    ;
    ; We now have to deal with some sleaze. The TrueINT23Vector ^C handler
    ;	cannot be "trusted". The particular problem is stated this way:
    ;
    ;	  Start WIN386 from a BATCH file
    ;	  Start a Windowed VM under WIN386 and type a multitude of ^Cs
    ;	  The VM starts and says "Terminate Batch job (Y/N)?"
    ;
    ;	If you answer YES the res command will FREE a hunk of DOS memory
    ;	which is GLOBAL (very bad), and terminate the batch file (which may
    ;	be "wrong" if WIN386 isn't the last thing in it).
    ;
    ;	Thus we never want to CHAIN to the INT 23 vector that was in when WIN386
    ;	started. We deal with this all via the int 23 break point.
    ;
	mov	eax, [INT23BreakPointAddr]
	mov	edi, [ebx.CB_High_Linear]
	cmp	dword ptr [edi+(23h*4)],eax		; INT 23 still points to
							;  break point?
	jne	short DM_I23_Reflect			; No, app has hooked it

	mov	eax, [ebp.Client_EFLAGS]

	VMMCall Simulate_Push				; Put flags BACK onto
							;	 Client stack
	setflag [ebp.Client_EFLAGS], CF_Mask		; Flag ABORT
DM_I23_Eat:
	clc						; Don't reflect int
	ret

DM_I23_Reflect:
	stc						; Reflect the int
	ret

EndProc DOSMGR_Int_23


;******************************************************************************
;
;   DOSMGR_Int_28h_Crit_Hook
;
;   DESCRIPTION:
;	Set up state so that INT 28 occurs in a critical section to prevent
;	some DOS T&SR programs which are running GLOBALLY from getting
;	upset because they aren't re-entrant (without this they may get
;	re-entered from an INT 28 in a different VM).
;
;   ENTRY:
;	EBX = Current VM handle
;	Client_CS:IP -> Int 28h call-back break-point
;
;   EXIT:
;	None
;
;   USES:
;	ALL but SEGS, EBP, EBX
;
;==============================================================================

BeginProc DOSMGR_Int_28h_Crit_Hook

	cmp	ebx, [Int28CritVMHandle]
	je	SHORT DOSMGR_I28_Reflect

	cmp	[Int28CritVMHandle], 0
	jne	SHORT DOSMGR_I28_Eat_Int

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	mov	[Int28CritVMHandle], ebx

	VMMcall Simulate_Iret

	mov	esi, OFFSET32 DOSMGR_Int_28h_Iret
	mov	eax, 1000
	VMMcall Call_When_VM_Returns

	mov	cx, [Global_I28_Seg]
	mov	dx, [Global_I28_Off]
	VMMjmp	Build_Int_Stack_Frame

DOSMGR_I28_Reflect:
	mov	eax, [Global_I28_Vector]
	mov	[ebp.Client_IP], ax
	shr	eax, 16
	mov	[ebp.Client_CS], ax
	ret

DOSMGR_I28_Eat_Int:
	DM_28_Queue_Out "Consuming re-entrant global Int 28h"
	VMMjmp	Simulate_Iret


EndProc DOSMGR_Int_28h_Crit_Hook


;******************************************************************************
;
;   DOSMGR_Int_28h_Iret
;
;   DESCRIPTION:
;	Back end of INT 28 critical section management
;
;   ENTRY:
;	EBX = Current VM handle
;	Client_CS:IP -> Int 28h call-back break-point
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc DOSMGR_Int_28h_Iret

IFDEF DEBUG
	jnc	SHORT DOSMGR_I28_Iret_Not_Time_Out
	Trace_Out "WARNING:  Global Int 28h chain timed-out for VM #EBX"
DOSMGR_I28_Iret_Not_Time_Out:
ENDIF

	mov	[Int28CritVMHandle], 0
	VMMjmp	End_Critical_Section

EndProc DOSMGR_Int_28h_Iret


;******************************************************************************
;
;   DOSMGR_Int_1B
;
;   DESCRIPTION:
;	Same basic stuff as DOSMGR_INT_23. INT 1B is the ROM BIOS int for
;	Ctrl-Break detected.
;
;   ENTRY:
;	EBX =  Cur_VM_Handle
;	EBP -> Client Frame
;
;   EXIT:
;	Carry set or clear
;
;   USES:
;	Flags, EBX
;
;==============================================================================

BeginProc DOSMGR_Int_1B

	add	ebx, [DM_CB_Offset]
	testmem [ebx.DM_CB_Flags],DM_CB_F_ReflectCtrlC	; Q: Reflect to VM?
	jz	short DM_I1B_Eat			;    N: Eat it
	stc						;    Y: Reflect it
	ret

DM_I1B_Eat:
	clc					; Don't reflect interrupt
	ret

EndProc DOSMGR_Int_1B

;******************************************************************************
;
;   DOSMGR_Int_24
;
;   DESCRIPTION:
;	An INT 24h is issued by DOS whenever an I/O error is detected.	DOS
;	usually displays the "Abort, Retry, Ignore" message so the user can
;	select the type of action DOS should take although an application
;	program can replace the default handler with one of it's own.  During
;	an Int 24h the critical section will usually be owned.	This means
;	that the focus MUST be changed to the VM that executed the Int 24h so
;	that the user will have a chance to respond to the prompt.  Also, since
;	the VM will eat lots of time it is important to reset the time-slice
;	counts when the critical section is released or else the VM will
;	"hang" for a long time since the time-slicer will attempt to distribute
;	time evenly to the other processes that have been deprived of time.
;	Note also that an Int 24h may never return.  Therefore we can not
;	use Call_When_V86_Returns to reset the time-slice counts.
;
;	INT 24s that occur before the VM is ready for them (int 24s during VM
;	start) are treated speciallly. We will usually just FAIL them.
;
;	NOTE that for SOME DOS INT 24s (ones on char devices) the critical
;	section MAY NOT be owned. If it isn't, then we DO NOT need to do the
;	device critical set focus since the INT 24 is NOT a critical error.
;
;	If the critical section is owned then we will wait for 1/4 second
;	before forcing the VM full-screen by using the Call_When_VM_Returns
;	service.  If the call-back times out then we will force the VM full
;	screen.  If the VM returns before the time-out then we'll won't change
;	the focus.
;
;   ENTRY:
;	EBX =  Cur_VM_Handle
;	EBP -> Client frame
;
;   EXIT:
;	Carry set (reflect int to next handler)
;	Carry clear CONSUME event
;
;   USES:
;	EAX, EDX, ESI, Flags
;
;==============================================================================

BeginProc DOSMGR_Int_24

	mov	edx, [DM_CB_Offset]
	testmem [ebx.edx.DM_CB_Flags], DM_CB_F_Exec_Done ; VM ready?
	jnz	short DOSMGR_Crit_Set_Focus_Check	 ; Yes, normal handling
    ;
    ; INT 24 before VM is ready. We will FAIL this INT 24
    ;
	trace_out "INT 24 to VM #EBX during VM INIT will be failed"

	mov	ah,[ebp.Client_AH]
	mov	al,3			; Fail
	test	ah,00001000B		; Fail allowed?
	jnz	short I24Dn		; Yes, use fail
	mov	al,0			; Ignore
	test	ah,00100000B		; Ignore allowed?
	jz	short I24Fatal		; NO WE ARE SCREWED
I24Dn:
	mov	[ebp.Client_AL],al
	clc					; Do not reflect
	ret

I24Fatal:
	debug_out "INT 24 in VM #EBX during INIT cannot be failed or Ignored"

	mov	eax,GSDVME_DevNuke
	lea	edx,[DOSMGR_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	VMMjmp	Crash_Cur_VM

DOSMGR_Crit_Set_Focus_Check:
	push	ebx

	VMMCall Get_Crit_Section_Status

	pop	ebx
	or	ecx,ecx 		; Critical section owned?
	jnz	short DOSMGR_I24_Hook_Iret ; Yes, do crit set focus
DOSMGR_I24_Exit:
	stc				; No, non crit INT 24, just reflect
	ret

;
;   VM is in the critical section so we may need to force it full-screen.
;   Set a 1/4 second time-out call-back and wait for either the time-out or
;   the iret from the Int 24h
;
DOSMGR_I24_Hook_Iret:
	mov	eax, 250
	mov	esi, OFFSET32 DOSMGR_Int_24h_Iret
	VMMcall Call_When_VM_Returns
	jmp	SHORT DOSMGR_I24_Exit

EndProc DOSMGR_Int_24


;******************************************************************************
;
;   DOSMGR_Int_24h_Iret
;
;   DESCRIPTION:
;	This call-back procedure will be called either when a VM has returned
;	from an Int 24h or a 1/4 second time-out has expired.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	If carry flag is clear
;	    VM has returned from the Int 24h -- No need to change focus
;	else
;	    VM has not returned from Int 24h -- May need to change focus
;
;   EXIT:
;	None
;
;   USES:
;	Same as DOSMGR_Crit_Set_Focus
;
;==============================================================================

BeginProc DOSMGR_Int_24h_Iret

	jnc	SHORT DM_I24_Iret_OK		; No carry means VM returned
						; else timed-out
	push	ebx
	VMMCall Get_Crit_Section_Status
	pop	ebx
	jecxz	DM_I24_Iret_OK			; If no longer in crit then OK
	jmp	SHORT DOSMGR_Crit_Set_Focus	; else set focus to this VM

DM_I24_Iret_OK:
	ret

EndProc DOSMGR_Int_24h_Iret


;******************************************************************************
;
;   DOSMGR_Crit_Set_Focus
;
;   DESCRIPTION:
;	An INT 24h is issued by DOS whenever an I/O error is detected.	DOS
;	usually displays the "Abort, Retry, Ignore" message so the user can
;	select the type of action DOS should take although an application
;	program can replace the default handler with one of it's own.  During
;	an Int 24h the critical section will be owned.	This means that the
;	focus MUST be changed to the VM that executed the Int 24h so that
;	the user will have a chance to respond to the prompt.  Also, since
;	the VM will eat lots of time it is important to reset the time-slice
;	counts when the critical section is released or else the VM will
;	"hang" for a long time since the time-slicer will attempt to distribute
;	time evenly to the other processes that have been deprived of time.
;	Note also that an Int 24h may never return.  Therefore we can not
;	use Call_When_V86_Returns to reset the time-slice counts.
;
;	This is also used for one of the DOSMGR V86 device API routines.
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;
;   EXIT:
;	Carry set (reflect int to next handler)
;
;   USES:
;	EAX, EDX, ESI, Flags
;
;==============================================================================

BeginProc DOSMGR_Crit_Set_Focus, PUBLIC

	Assert_Cur_VM_Handle ebx
	Trace_Out "Crit focus change warning:  About to change focus to #EBX"
	mov	eax, Set_Device_Focus		; Set the focus of all critical
	xor	edx, edx			; devices to this VM
	xor	esi, esi			; No special flags
	VMMcall System_Control
    ;
    ; We need to avoid problems with "continuing INT 24s". User specifies
    ;	MANY RETRYs that never work and the VM doesn't leave the critical
    ;	section between INT 24s. We do not want to continue to schedule
    ;	the Call_When_Not_Critical because it calls AllocateBytes and
    ;	we can exhaust the WIN386 heap due to the AllocateBytes done for
    ;	each event.
    ;
	cmp	[WaitingNotCrit],0
	je	short SetWait
	cmp	ebx,[WaitingNotCritVM]
	jne	short SetWait2
	jmp	short NoWait

SetWait:
	inc	[WaitingNotCrit]
SetWait2:
	mov	[WaitingNotCritVM],ebx
	VMMcall Get_System_Time
	mov	edx, eax
	mov	esi, offset32 DMCF_End_Crit	; Call this proc when the
	VMMcall Call_When_Not_Critical		; critical section free
NoWait:
	stc					; Reflect to next handler
	ret

EndProc DOSMGR_Crit_Set_Focus

;==============================================================================
;
;   End of Int 24h critical section -- Reset the time-slicer
;
;------------------------------------------------------------------------------

BeginProc DMCF_End_Crit

	Assert_Cur_VM_Handle ebx

	mov	[WaitingNotCrit],0
	VMMcall Get_System_Time 		; EAX = Time now
	sub	eax, edx			; Subtract time at start
	VMMcall Adjust_Execution_Time		; Give this VM extra time
	ret

EndProc DMCF_End_Crit



;******************************************************************************
;
;   DOSMGR_Int_21
;
;   DESCRIPTION:
;	This procedure handles the FileSysChange stuff for Windows
;
;	This procedure also deals with getting the INT 23 and INT 24 handling
;	set properly in a VM after it is created. VMs are created in the
;	INT 23/24 IGNORE state, which is consistent
;	with the fact that until the initial VM EXEC DOS call happens, the
;	current PSP in DOS is WIN386.EXEs PSP. After the EXEC (we detect this
;	by watching for the FIRST int 21 DOS call which happens after the EXEC)
;	we will reset the INT 23/24 state to "no longer at init" so that
;	INT 23/24 will revert to its normal behavior.
;
;
;   ENTRY:
;	EBX = VM Handle
;	EBP -> Client frame of call
;
;   EXIT:
;	Carry Set
;
;   USES:
;	All but SEGS,EBP,EBX
;
;==============================================================================

VxD_DATA_SEG
DM_I21_Jump_Table LABEL DWORD
	dd	offset32 DM_I21_FCBDEL		; 13h
	dd	offset32 DM_I21_Reflect 	; 14h
	dd	offset32 DM_I21_Reflect 	; 15h
	dd	offset32 DM_I21_FCBCRT		; 16h
	dd	offset32 DM_I21_FCBREN		; 17h
	dd	offset32 DM_I21_Reflect 	; 18h
	dd	offset32 DM_I21_Reflect 	; 19h
	dd	offset32 DM_I21_Reflect 	; 1Ah
	dd	offset32 DM_I21_Reflect 	; 1Bh
	dd	offset32 DM_I21_Reflect 	; 1Ch
	dd	offset32 DM_I21_Reflect 	; 1Dh
	dd	offset32 DM_I21_Reflect 	; 1Eh
	dd	offset32 DM_I21_Reflect 	; 1Fh
	dd	offset32 DM_I21_Reflect 	; 20h
	dd	offset32 DM_I21_Reflect 	; 21h
	dd	offset32 DM_I21_Reflect 	; 22h
	dd	offset32 DM_I21_Reflect 	; 23h
	dd	offset32 DM_I21_Reflect 	; 24h
	dd	offset32 DM_I21_Reflect 	; 25h
	dd	offset32 DM_I21_Reflect 	; 26h
	dd	offset32 DM_I21_Reflect 	; 27h
	dd	offset32 DM_I21_Reflect 	; 28h
	dd	offset32 DM_I21_Reflect 	; 29h
	dd	offset32 DM_I21_Reflect 	; 2Ah
	dd	offset32 DM_I21_Reflect 	; 2Bh
	dd	offset32 DM_I21_Reflect 	; 2Ch
	dd	offset32 DM_I21_Reflect 	; 2Dh
	dd	offset32 DM_I21_Reflect 	; 2Eh
	dd	offset32 DM_I21_Reflect 	; 2Fh
	dd	offset32 DM_I21_Reflect 	; 30h
	dd	offset32 DM_I21_Reflect 	; 31h
	dd	offset32 DM_I21_Reflect 	; 32h
	dd	offset32 DM_I21_Reflect 	; 33h
	dd	offset32 DM_I21_Reflect 	; 34h
	dd	offset32 DM_I21_Reflect 	; 35h
	dd	offset32 DM_I21_Reflect 	; 36h
	dd	offset32 DM_I21_Reflect 	; 37h
	dd	offset32 DM_I21_Reflect 	; 38h
	dd	offset32 DM_I21_MKDIR		; 39h
	dd	offset32 DM_I21_RMDIR		; 3Ah
	dd	offset32 DM_I21_Reflect 	; 3Bh
	dd	offset32 DM_I21_CREATE		; 3Ch
	dd	offset32 DM_I21_Reflect 	; 3Dh
	dd	offset32 DM_I21_Reflect 	; 3Eh
	dd	offset32 DM_I21_Reflect 	; 3Fh
	dd	offset32 DM_I21_Reflect 	; 40h
	dd	offset32 DM_I21_DELETE		; 41h
	dd	offset32 DM_I21_Reflect 	; 42h
	dd	offset32 DM_I21_CHMODE		; 43h
	dd	offset32 DM_I21_Reflect 	; 44h
	dd	offset32 DM_I21_Reflect 	; 45h
	dd	offset32 DM_I21_Reflect 	; 46h
	dd	offset32 DM_I21_Reflect 	; 47h
	dd	offset32 DM_I21_Reflect 	; 48H
	dd	offset32 DM_I21_Reflect 	; 49h
	dd	offset32 DM_I21_Reflect 	; 4Ah
	dd	offset32 DM_I21_Reflect 	; 4Bh
	dd	offset32 DM_I21_Reflect 	; 4Ch
	dd	offset32 DM_I21_Reflect 	; 4Dh
	dd	offset32 DM_I21_Reflect 	; 4Eh
	dd	offset32 DM_I21_Reflect 	; 4Fh
	dd	offset32 DM_I21_Reflect 	; 50h
	dd	offset32 DM_I21_Reflect 	; 51h
	dd	offset32 DM_I21_Reflect 	; 52h
	dd	offset32 DM_I21_Reflect 	; 53h
	dd	offset32 DM_I21_Reflect 	; 54h
	dd	offset32 DM_I21_Reflect 	; 55h
	dd	offset32 DM_I21_RENAME		; 56h
	dd	offset32 DM_I21_Reflect 	; 57h
	dd	offset32 DM_I21_Reflect 	; 58h
	dd	offset32 DM_I21_Reflect 	; 59h
	dd	offset32 DM_I21_CREATEUNIQ	; 5Ah
	dd	offset32 DM_I21_CREATE		; 5Bh

DM_I21_FIRST_FUNC	EQU 13h
DM_I21_SIZE		EQU ($-DM_I21_Jump_Table)/4

VxD_DATA_ENDS

DM_I21_TailStruc STRUC
RETFlag 	db	0	; 0 means carry ret, 1 means FCB ret
				;  2 is special CREATEUNIQ ret
DM_I21_TailStruc ENDS


BeginProc DOSMGR_Int_21, High_Freq

;------------------------------------------------------------------------------
;
;   When FastDisk is installed, we need to block at the HEAD of the Int 21h
;   chain since some networks are not re-entrant on their Int 21h handlers.
;   We do this by entering and immediately leaving the critical section in
;   this VM.
;
;------------------------------------------------------------------------------

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	VMMcall End_Critical_Section


	mov	edx, [DM_CB_Offset]
	testmem [ebx.edx.DM_CB_Flags],(DM_CB_F_Wait_Exec+DM_CB_F_Seen_Exec)
	jz	short DM_I21_ChkFSC
DM_I21_Chk:
	testmem [ebx.edx.DM_CB_Flags], DM_CB_F_Seen_Exec
	jnz	short DM_I21_Reset
    ;
    ; Are looking for the DOSMGR EXEC call
    ;
	cmp	[ebp.Client_AH],4Bh		; Exec Call?
	jne	short DM_I21_ChkFSC		; Nope
	mov	eax, [DM_Exec_Mem_Ptr]		; DOSMGR EXEC call?
	lea	ecx, [eax.DME_Exec_Param]
	shl	ecx, 12
	shr	cx, 12
	cmp	[ebp.Client_BX], cx
	jne	short DM_I21_ChkFSC		; Nope
	shr	ecx, 16
	cmp	[ebp.Client_ES], cx
	jne	short DM_I21_ChkFSC		; Nope
	setflag [ebx.edx.DM_CB_Flags], DM_CB_F_Seen_Exec; Exec has been seen
	jmp	short DM_I21_ChkFSC

    ;
    ; VM is now UP and happy, change INT 24 and ^C states
    ;
DM_I21_Reset:
	clrflag [ebx.edx.DM_CB_Flags], (DM_CB_F_Wait_Exec+DM_CB_F_Seen_Exec)
	setflag [ebx.edx.DM_CB_Flags], (DM_CB_F_Exec_Done+DM_CB_F_ReflectCtrlC)

DM_I21_ChkFSC:
	cmp	[ebp.Client_AX],5803h		; Link/Unlink HiDOS?
	je	short DM_I21_LnkHiDOS		; Yes
	cmp	[FSC_Flag],0			; FSC enabled?
	je	short DM_I21_Reflect		; No
	movzx	eax, [ebp.Client_AH]
	VMMCall Test_SYS_VM_Handle
	jz	short DM_I21_Reflect
	sub	eax, DM_I21_FIRST_FUNC
	jc	short DM_I21_Reflect
	cmp	eax, DM_I21_SIZE
	jae	short DM_I21_Reflect
	jmp	DM_I21_Jump_Table[eax*4]

DM_I21_SetCB:
    ;
    ; See if the DOSNET device wants us to send this.
    ;
	VxdCall DOSNET_Get_Version

	test	eax, eax			; Is DOSNET installed?
	jz	SHORT DM_I21_SetCBNoSkip	; No

	movzx	eax,byte ptr [edx.VMDA_FSC_Buffer]
	or	al,20h
	sub	al,'a'
	jc	short DM_I21_SetCBNoSkip
	cmp	al,26
	jae	short DM_I21_SetCBNoSkip

	VxdCall DOSNET_Send_FILESYSCHANGE

	jc	short DM_I21_FreeReflect
DM_I21_SetCBNoSkip:
	mov	eax,10000		; 10 second time out
	mov	esi,offset32 DM_I21_CallBack

	VMMCall Call_When_VM_Returns

DM_I21_Reflect:
	stc
	ret

DM_I21_FreeReflect:

	VMMCall _HeapFree,<edx,0>

	jmp	short DM_I21_Reflect

DM_I21_LnkHiDOS:
    ;
    ; Note that since we know that VM EBX is making a DOS call, it isn't
    ;	suspended.
    ;
	cmp	[HiDOSTableCnt],0
	je	short DM_I21_Reflect
	cmp	[WantLocalHiDOS],0
	je	short DM_I21_Reflect
	cmp	[HiDOSTotalPgs],0
	je	short DM_I21_Reflect
	cmp	[ebx.edx.DM_VM_LocHiDOSHnd],0
	je	short DM_I21_Reflect
	cmp	[ebp.Client_BX],0
	je	short DM_I21_UnLnk
	public	DM_I21_Lnk
DM_I21_Lnk:
	bts	[ebx.edx.DM_CB_Flags],DM_CB_F_HiDosMapBit
	jc	short DM_I21_Reflect
	testmem [ebx.edx.DM_CB_Flags],DM_CB_F_V86Locked
	jnz	short DM_I21_Reflect

	VMMCall _PageLock,<[ebx.edx.DM_VM_LocHiDOSHnd],[HiDOSTotalPgs],0,PageLockedIfDP>

IFDEF DEBUG
	or	eax,eax
	jnz	short DM_I21_Reflect
	debug_out "Lock for Link In failed DM_I21_Lnk"
ENDIF
	jmp	DM_I21_Reflect

	public	DM_I21_UnLnk
DM_I21_UnLnk:
	btr	[ebx.edx.DM_CB_Flags],DM_CB_F_HiDosMapBit
	jnc	DM_I21_Reflect
	testmem [ebx.edx.DM_CB_Flags],DM_CB_F_V86Locked
	jnz	DM_I21_Reflect
    ;
    ; Any of the Hi DOS blocks which have become allocated will now have
    ;	their pageability reset. NOTE that a change in size of the base
    ;	arena indicates an allocation in the block.
    ;
    ; NOTE that once some part of a block becomes allocated the blocks
    ;	pageability is completely reset and that the freeing of parts or
    ;	all of the block does not reset its pageability,
%out Partialy pageable Hi DOS blocks?
%out Reset pageability when freed?
    ;
	mov	esi,offset32 HiDOSTable
	mov	ecx,[HiDOSTableCnt]
	xor	edi,edi
ChkHiDOSBlk:
	test	[esi.HiDOSBFlags],HD_F_IsBad
	jnz	DEBFAR NoPgReset
	movzx	eax,[esi.HiDOSSeg]
	dec	eax				; Lead arena
	shl	eax,4				; Seg to Laddr
	add	eax,[ebx.CB_High_Linear]
    ;
    ; EBX is the current VM, so OK to touch this at its low address.
    ;
IFDEF DEBUG
	cmp	[eax.arena_signature],arena_signature_normal
	je	short XD10
	cmp	[eax.arena_signature],arena_signature_end
	je	short XD10
	debug_out "Loc Hi DOS lead arena at #EAX in VM #EBX is corrupt DM_I21_UnLnk"
XD10:
ENDIF
	push	ecx
	movzx	ecx,[eax.arena_size]
	cmp	cx,[esi.HiDOSSize]		; Change in size?
	pop	ecx
	jne	short HiDOSIsAllo		; Yes, this one is in use
	cmp	[eax.arena_owner],arena_owner_system ; Still free?
	je	short NoPgReset 		; Yes.
HiDOSIsAllo:
	bts	[ebx.edx.DM_CB_HiDOSAlloFlags],di
	jc	short NoPgReset
	push	ecx
	push	edx
	movzx	ecx,[esi.HiDOSSize]
	inc	ecx				; Lead arena
	testmem [esi.HiDOSBFlags],HD_F_HasTrail
	jz	short VMINoTrl2
	inc	ecx				; Trail arena
VMINoTrl2:
	shr	ecx,8				; Para cnt to page cnt
	sub	eax,[ebx.CB_High_Linear]	; Back to low address
	shr	eax,12				; Laddr to Page #

	VMMCall _SetResetV86Pageable,<ebx,eax,ecx,PageClearV86Pageable>

IFDEF DEBUG
	or	eax,eax
	jnz	short XD23
	debug_out "Unexpected failure of SetResetV86Pageable DM_I21_UnLnk"
XD23:
ENDIF
	pop	edx
	pop	ecx
NoPgReset:
	add	esi,SIZE HiDOSBlock
	inc	edi
	dec	ecx
	jnz	ChkHiDOSBlk

	VMMCall _PageUnlock,<[ebx.edx.DM_VM_LocHiDOSHnd],[HiDOSTotalPgs],0,PageLockedIfDP>

IFDEF DEBUG
	or	eax,eax
	jnz	DM_I21_Reflect
	debug_out "UnLock for UnLink In failed DM_I21_UnLnk"
ENDIF
	jmp	DM_I21_Reflect

DM_I21_MKDIR:
	call	SetUpDSDX
	jc	DM_I21_Reflect
	mov	[edx.VMDA_FSC_Func],VMDA_FSC_MKDIR
	jmp	DM_I21_SetCB

DM_I21_RMDIR:
	call	SetUpDSDX
	jc	DM_I21_Reflect
	mov	[edx.VMDA_FSC_Func],VMDA_FSC_RMDIR
	jmp	DM_I21_SetCB


DM_I21_FCBDEL:
	call	SetUpFCB
	jc	DM_I21_Reflect
	mov	[edx.(SIZE VMDA_FileSysChng).RETFlag],1
	jmp	short SetDelete

DM_I21_DELETE:
	call	SetUpDSDX
	jc	DM_I21_Reflect
SetDelete:
	mov	[edx.VMDA_FSC_Func],VMDA_FSC_DELETE
	jmp	DM_I21_SetCB


DM_I21_FCBREN:
	call	SetUpFCB
	jc	DM_I21_Reflect
	movzx	esi,[ebp.Client_DS]
	movzx	eax,[ebp.Client_DX]
	shl	esi,4
	add	esi,eax
	add	esi,[ebx.CB_High_Linear]
	cmp	byte ptr [esi],0FFh
	jne	short NotExtFCBRen
	add	esi,7
NotExtFCBRen:
	add	esi,11h
	lea	edi,[edx.VMDA_FSC_Buffer]
SkipEndLp1:
	cmp	byte ptr [edi],0
	je	short SkipEndDone1
	inc	edi
	jmp	short SkipEndLp1

SkipEndDone1:
	inc	edi
	mov	byte ptr [edi],0
	mov	ecx,edi
	lea	eax,[edx.VMDA_FSC_Buffer]
	sub	ecx,eax
	cmp	ecx,MAXFSCINFOSIZE-16
	ja	short SkipSetFCB
	call	NoFcbDrive
SkipSetFCB:
	mov	[edx.(SIZE VMDA_FileSysChng).RETFlag],1
	jmp	short SetRename

DM_I21_RENAME:
	call	SetUpDSDX
	jc	DM_I21_Reflect
	lea	edi,[edx.VMDA_FSC_Buffer]
SkipEndLp2:
	cmp	byte ptr [edi],0
	je	short SkipEndDone2
	inc	edi
	jmp	short SkipEndLp2

SkipEndDone2:
	inc	edi
	mov	eax,edi
	lea	ecx,[edx.VMDA_FSC_Buffer]
	sub	eax,ecx
	mov	ecx,MAXFSCINFOSIZE
	sub	ecx,eax
	jbe	short SetRename
	movzx	esi,[ebp.Client_ES]
	movzx	eax,[ebp.Client_DI]
	shl	esi,4
	add	esi,eax
	add	esi,[ebx.CB_High_Linear]
	call	SetUpDSDXNoAlloc3
SetRename:
	mov	[edx.VMDA_FSC_Func],VMDA_FSC_RENAME
	jmp	DM_I21_SetCB


DM_I21_CHMODE:
	call	SetUpDSDX
	jc	DM_I21_Reflect
	mov	[edx.VMDA_FSC_Func],VMDA_FSC_ATTRIBUTES
	jmp	DM_I21_SetCB


DM_I21_FCBCRT:
	call	SetUpFCB
	jc	DM_I21_Reflect
	mov	[edx.(SIZE VMDA_FileSysChng).RETFlag],1
	jmp	short SetCreate

DM_I21_CREATE:
	call	SetUpDSDX
	jc	DM_I21_Reflect
	jmp	short SetCreate

DM_I21_CREATEUNIQ:
	call	DOSMGR_AllocInfoStruc
	jc	DM_I21_Reflect
	mov	[edx.(SIZE VMDA_FileSysChng).RETFlag],2
SetCreate:
	mov	[edx.VMDA_FSC_Func],VMDA_FSC_CREATE
	jmp	DM_I21_SetCB


EndProc DOSMGR_Int_21


;******************************************************************************
;
;   DOSMGR_AllocInfoStruc
;
;   DESCRIPTION:
;	Allocate an information structure associated with a FSC int 21.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry Clear
;	    EDX -> structure
;	Carry Set
;	    Couldn't alloc structure
;
;   USES:
;	EAX,ECX,EDX,FLAGS
;
;==============================================================================

BeginProc DOSMGR_AllocInfoStruc

	VMMCall _HeapAllocate,<<(SIZE VMDA_FileSysChng + SIZE DM_I21_TailStruc)>,HeapZeroInit>

	or	eax,eax
IFDEF DEBUG
	jnz	short DM_I21D30
	trace_out "HeapAllocate Failed DOSMGR_Int_21"
DM_I21D30:
ENDIF
	stc
	jz	short DM_AIFDone
	mov	edx,eax
	clc
DM_AIFDone:
	ret

EndProc DOSMGR_AllocInfoStruc

;******************************************************************************
;
;   DM_I21_CallBack
;
;   DESCRIPTION:
;	Handle the back end of a FSC INT 21
;
;   ENTRY:
;	EDX = Ref Data
;	EBX = VM Handle
;	EBP = Client Ptr of EBX
;
;   EXIT:
;	None
;
;   USES:
;	ALL BUT SEGS,EBP,EBX
;
;==============================================================================

BeginProc DM_I21_CallBack
IFDEF DEBUG
	jnc	short DM_I21D10
	trace_out "Int 21 timed out DM_I21_CallBack"
DM_I21D10:
ENDIF
	jc	short DM_I21_CallBackFree
	cmp	[edx.(SIZE VMDA_FileSysChng).RETFlag],1
	jz	short CheckFCB_Ret
	testmem [ebp.Client_EFLAGS], CF_Mask
	jnz	short DM_I21_CallBackFree
	cmp	[edx.(SIZE VMDA_FileSysChng).RETFlag],2
	je	short SetCrUniqRet
DM_I21_CallWorked:
	mov	esi,offset32 DM_I21_Event_CallBack
	xor	eax,eax
	mov	ecx,VDA_FileSysChange

	VxdCall SHELL_Event

IFDEF DEBUG
	jnc	short DM_I21D20
	debug_out "SHELL_Event Failed DM_I21_Event_CallBack"
DM_I21D20:
ENDIF
	jc	short DM_I21_CallBackFree
	ret

DM_I21_Event_CallBack:
IFDEF DEBUG
	jnc	short DM_I21_CallBackFree
	debug_out "PostMessage Failed DM_I21_Event_CallBack"
ENDIF
DM_I21_CallBackFree:

	VMMCall _HeapFree,<edx,0>

	ret

CheckFCB_Ret:
	cmp	[ebp.Client_AL], 0
	jnz	short DM_I21_CallBackFree
	jmp	short DM_I21_CallWorked

SetCrUniqRet:
	call	SetUpDSDXNoAlloc
	jmp	short DM_I21_CallWorked

EndProc DM_I21_CallBack


;******************************************************************************
;
;   SetUpFCB
;
;   DESCRIPTION:
;	Handle the FSC setup for an FCB call
;
;   ENTRY:
;	EBX = VM Handle
;	EBP = Client Ptr of EBX
;
;   EXIT:
;	Carry Set
;	   Failed
;	Carry Clear
;	   EDX -> FSC structure
;
;   USES:
;	ALL BUT SEGS,EBP,EBX
;
;==============================================================================

BeginProc SetUpFCB

	call	DOSMGR_AllocInfoStruc
	jc	short SUFCBDone
	sub	esp,16
	mov	edi,esp
	movzx	esi,[ebp.Client_DS]
	movzx	eax,[ebp.Client_DX]
	shl	esi,4
	add	esi,eax
	add	esi,[ebx.CB_High_Linear]
	call	CopyFCB
	mov	esi,esp
	call	SetUpDSDXNoAlloc2
	add	esp,16
	clc
SUFCBDone:
	ret

EndProc SetUpFCB

;******************************************************************************
;
;   CopyFCB
;
;   DESCRIPTION:
;	Copy an FCB to a ASCIZZ format
;
;   ENTRY:
;	ESI -> FCB
;	EDI -> Buffer
;
;   EXIT:
;	None
;
;   USES:
;	EAX,FLAGS,ESI,EDI
;
;==============================================================================

BeginProc CopyFCB

	cmp	byte ptr [esi],0FFh
	jne	short NotExtFCB
	add	esi,7
NotExtFCB:
	cld
	lodsb
	or	al,al
	jz	short NoFcbDrive
	add	al,40h
	mov	ah,3Ah
	cld
	stosw
NoFcbDrive label near
	mov	ecx,8
	cld
	repe	movsb
MainBU:
	cmp	byte ptr [edi-1],20h
	jne	short GotMainEnd
	dec	edi
	inc	ecx
	cmp	ecx,8
	jb	short MainBU
GotMainEnd:
	mov	al,'.'
	cld
	stosb
	mov	ecx,3
	cld
	repe	movsb
ExtBU:
	cmp	byte ptr [edi-1],20h
	jne	short GotExtEnd
	dec	edi
	inc	ecx
	cmp	ecx,3
	jb	short ExtBU
GotExtEnd:
	xor	al,al
	cld
	stosb
	ret

EndProc CopyFCB

;******************************************************************************
;
;   SetUpDSDX - SetUpDSDXNoAlloc - SetUpDSDXNoAlloc2 - SetUpDSDXNoAlloc3
;
;   DESCRIPTION:
;	Handle the FSC setup for ASCIZZ calls
;	SetUpDSDX	   - Base routine, allocs info struc and copies
;				from client DS:DX
;	SetUpDSDXNoAlloc   - Same as SetUpDSDX except no info struc
;				alloc, EDX -> info struc buffer
;	SetUpDSDXNoAlloc2  - Same as SetUpDSDXNoAlloc except ESI points
;				to source ASCIZZ string to copy
;	SetUpDSDXNoAlloc3  - Same as SetUpDSDXNoAlloc2 except EDI points
;				to destination in info struc and ECX is
;				limit count for copy
;   ENTRY:
;	EBX = VM Handle
;	EBP = Client Ptr of EBX
;
;   EXIT:
;	Carry Set
;	   Failed
;	Carry Clear
;	   EDX -> FSC structure
;
;   USES:
;	ALL BUT SEGS,EBP,EBX
;
;==============================================================================

BeginProc SetUpDSDX

	call	DOSMGR_AllocInfoStruc
	jc	SUDXDone

SetUpDSDXNoAlloc Label near

	movzx	esi,[ebp.Client_DS]
	movzx	eax,[ebp.Client_DX]
	shl	esi,4
	add	esi,eax
	add	esi,[ebx.CB_High_Linear]

SetUpDSDXNoAlloc2 Label near

	mov	ecx,MAXFSCINFOSIZE
	lea	edi,[edx.VMDA_FSC_Buffer]

SetUpDSDXNoAlloc3 Label near

IFDEF	DBCS
	mov	al,[esi]
	JmpNotDbc   NotDbc0
	Push_Client_State
	VMMCall Begin_Nest_V86_Exec
	jmp	short IsDbc0
NotDbc0:
ENDIF	; DBCS
	cmp	word ptr [esi+1],5C3Ah
	je	GoodPath
	cmp	word ptr [esi+1],2F3Ah
	je	GoodPath

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec

	cmp	byte ptr [esi+1],3Ah
	je	short GotDrv
IFDEF	DBCS
IsDbc0:
ENDIF	; DBCS
	mov	[ebp.Client_AH], 19h		; Get Current Drive
	mov	eax, 21h

	VMMCall Exec_Int

	mov	al,[ebp.Client_AL]
	add	al,'A'
	mov	ah,':'
	cld
	stosw
	jmp	short AddedDrive

GotDrv:
	cld
	movsw
AddedDrive:
	dec	ecx
	dec	ecx
	cmp	byte ptr [esi],5Ch
IFDEF  DBCS
	je	GoodPathClear
	cmp	byte ptr [esi],2Fh
	je	GoodPathClear
ELSE   ; DBCS
	je	short GoodPathClear
	cmp	byte ptr [esi],2Fh
	je	short GoodPathClear
ENDIF	; DBCS
	push	esi
	mov	al,byte ptr [edi-2]
	or	al,20h
	sub	al,'a'-1			; 0 = def, 1=A
	mov	[ebp.Client_DL], al
	mov	[ebp.Client_AH], 47h		; Get_Current_Dir
	mov	eax, [DM_Exec_Mem_Ptr]
	lea	eax, [eax.DME_Default_Dir]
	mov	esi, eax
	shl	eax, 12 			; Normalize to SEG:OFF
	shr	ax, 12
	mov	[ebp.Client_SI], ax
	shr	eax, 16
	mov	[ebp.Client_DS], ax		; Client DS:SI -> Dir Buffer
	mov	eax, 21h

	VMMCall Exec_Int

	testmem [ebp.Client_EFLAGS], CF_MASK
	jnz	short NoDir
	mov	al,'\'
	cld
	stosb
	dec	ecx
	cld
CopyDirLp:
	lodsb
	stosb
	dec	ecx
IFDEF  DBCS
	JmpNotDbc   CopyNotDbc
	or	ecx,ecx
	jnz	short @F
	dec	edi
	jmp	short Cp2DoneSetNul

@@:
	cld
	lodsb
	stosb
	dec	ecx
	cmp	byte ptr [esi], 0
	jnz	CopyNotDbc
	mov	byte ptr [edi+1], 0
	jmp	short CopyDirSl
CopyNotDbc:
ENDIF	; DBCS
	or	al,al
	jz	short CopyDirDone
	or	ecx,ecx
	jnz	short CopyDirLp
	jmp	short Cp2DoneSetNul

CopyDirDone:
	dec	edi				; Back up EDI -> NUL
	inc	ecx
	cmp	byte ptr [edi-1],'\'
	jz	short NoDir
	cmp	byte ptr [edi-1],'/'
	jz	short NoDir
IFDEF  DBCS
CopyDirSl:
ENDIF	; DBCS
	mov	al,'\'
	cld
	stosb
	dec	ecx
NoDir:
	pop	esi
GoodPathClear:

	VMMCall End_Nest_Exec

	Pop_Client_State

GoodPath:
	jecxz	short Cp2Done
	cld
CPLp2:
	lodsb
	stosb
	or	al,al
	jz	short Cp2Done
	loopd	CPLp2
Cp2DoneSetNul:
	mov	byte ptr [edi-1],0
Cp2Done:
	clc
SUDXDone:
	ret

EndProc SetUpDSDX

;******************************************************************************
;		       I N D O S   P O L L I N G   C O D E
;******************************************************************************

;
; This code tries to do its best to cause WIN386 3.X to simulate the behavior
; of WIN386 2.X in terms of scheduling based on INDOS. The code that this is
; trying to protect with a critical section is "INT 21 Hook code". The
; best example of such a guy is the Novell network shell. We don't need this
; support for the Novell shell because they have a version which supports 3.0,
; but the Novell shell is the best example of the type of thing that the
; INDOS Polling is intended to help. We must protect both sides of the INT 21,
; comming in, and going out. Most of the setup is done in DOSMGR_INT_21.
; The following code implements the POLLING part of IndosPolling.
;
; We hook things that occur at important boudaries, or at important events,
; and POLL the indos flag to see if INDOS is set. Once we get into the
; actual DOS, the critical section signals start. At this point we KNOW
; we are IN THE DOS ITSELF and can therefore turn the INDOS polling OFF.
;

BeginProc DM_InvInst_Fault, High_Freq

	push	eax
	push	ecx

	call	Poll_Indos_Direct

	pop	ecx
	pop	eax
	callret [DM_InvInst_Fault_Chn]

EndProc DM_InvInst_Fault

BeginProc DM_GP_Fault, High_Freq

	push	eax
	push	ecx

	call	Poll_Indos_Direct

	pop	ecx
	pop	eax
	callret [DM_GP_Fault_Chn]

EndProc DM_GP_Fault

BeginProc DM_HWInt, High_Freq

	push	ecx

	VMMCall Get_VMM_Reenter_Count

	jecxz	TestNow
	pop	ecx
	callret [DM_HWInt_Chn]

TestNow:
	push	eax

	call	Poll_Indos_Direct

	pop	eax
	pop	ecx
	callret [DM_HWInt_Chn]

EndProc DM_HWInt

;**
;
; Poll_Indos_Direct - Check INDOS NOW, and do stuff
;
; ENTRY:
;	EBX = Cur VM Handle
;
; USES:
;	EAX,ECX,FLAGS
;
BeginProc Poll_Indos_Direct, High_Freq

	Assert_Cur_VM_Handle ebx

	mov	eax,[LowCritSigLin]	  ; In the DOS critical section via
	or	eax,eax 		  ;   HIGH or LOW EnterCrit signals?
	jz	short NoLowSig2
	movzx	eax,byte ptr [eax]
NoLowSig2:
	or	eax,[Dos_High_Crit_Owned]
	jne	short PIDDn		  ; Yes, no polling
	mov	ecx, [DM_CB_Offset]
	add	ecx,ebx
	mov	eax,[ErrmodeIndosLAddr]
	or	eax,eax
	jz	short PIDDn		; Not set yet
	add	eax,[ebx.CB_High_Linear]
	cmp	word ptr [eax],0	; INDOS set?
	je	short ChkDone		; Nope
	bts	[ecx.DM_CB_Flags], DM_CB_F_IndosSttBit
	jc	short PIDDn		; Already in crit section
	mov	ecx, Block_Svc_Ints

	VMMCall Begin_Critical_Section

	jmp	short PIDDn

ChkDone:
	btr	[ecx.DM_CB_Flags], DM_CB_F_IndosSttBit
	jnc	short PIDDn		; Wasn't in crit section

	VMMCall End_Critical_Section

PIDDn:

Bogus_Near_Ret label near
	ret

EndProc Poll_Indos_Direct

;**
;
; Poll_Indos_Task_Sw - Schedule event to eneter or leave crit section
;
; ENTRY:
;	EBX = Cur VM Handle
;
; USES:
;	FLAGS,EBX,EAX
;
BeginProc Poll_Indos_Task_Sw, High_Freq

	mov	eax,[LowCritSigLin]	  ; In the DOS critical section via
	or	eax,eax 		  ;   HIGH or LOW EnterCrit signals?
	jz	short NoLowSig3
	movzx	eax,byte ptr [eax]
NoLowSig3:
	or	eax,[Dos_High_Crit_Owned]
	jne	short PITSDn		  ; Yes, no polling
	add	ebx, [DM_CB_Offset]
	mov	eax,[ErrmodeIndosLAddr]
	or	eax,eax
	jz	short PITSDn		; Not set yet
	add	eax,[ebx.CB_High_Linear]
	cmp	word ptr [eax],0
	je	short PITSEvntOff
	testmem [ebx.DM_CB_Flags], DM_CB_F_IndosStt
	jnz	short PITSDn
	jmp	short PITSEvnt

PITSEvntOff:
	testmem [ebx.DM_CB_Flags], DM_CB_F_IndosStt
	jz	short PITSDn
PITSEvnt:
	bts	[ebx.DM_CB_Flags], DM_CB_F_IndosEvntBit
	jc	short PITSDn		; Already have event scheduled
;;;;	    xor     edx,edx		    ; No ref data
	mov	esi,offset32 Poll_Indos_GlblEvnt

	VMMCall Schedule_Global_Event

	mov	[ebx.DM_CB_Glbl_Evnt_Hand],esi
PITSDn:
	ret

EndProc Poll_Indos_Task_Sw


;**
;
; Poll_Indos_Direct - Check INDOS NOW, and do stuff off event
;
; ENTRY:
;	EBX = Cur VM Handle
;
; USES:
;	EAX,ECX,EDX,FLAGS
;
BeginProc Poll_Indos_GlblEvnt, High_Freq

	mov	edx,[DM_CB_Offset]
	mov	eax,[LowCritSigLin]	  ; In the DOS critical section via
	or	eax,eax 		  ;   HIGH or LOW EnterCrit signals?
	jz	short NoLowSig4
	movzx	eax,byte ptr [eax]
NoLowSig4:
	or	eax,[Dos_High_Crit_Owned] ; In the DOS critical section via
	jnz	short PIGEDn		  ; Yes, no polling
	mov	eax,[ErrmodeIndosLAddr]
	or	eax,eax
	jz	short PIGEDn		; Not set yet
	add	eax,[ebx.CB_High_Linear]
	cmp	word ptr [eax],0
	je	short ChkGEDone
	bts	[ebx.edx.DM_CB_Flags], DM_CB_F_IndosSttBit
	jc	short PIGEDn
	mov	ecx, Block_Svc_Ints

	VMMCall Begin_Critical_Section

	jmp	short PIGEDn

ChkGEDone:
	btr	[ebx.edx.DM_CB_Flags], DM_CB_F_IndosSttBit
	jnc	short PIGEDn

	VMMCall End_Critical_Section

PIGEDn:
	clrflag [ebx.edx.DM_CB_Flags], DM_CB_F_IndosEvnt
	ret

EndProc Poll_Indos_GlblEvnt

;******************************************************************************
;		   D E B U G   Q U E R R Y   S U P P O R T
;******************************************************************************

IFDEF DEBUG

	include 	sf.asm

VxD_DATA_SEG
	extrn	SFT_AddrLin:dword

SFTName_Strng	db	"    Name "
SFTThisName	db	"           ",13,10,0

VxD_DATA_ENDS


BeginProc DOSMGR_Dump_Debug_Info

	pushad

PrmptAgn:
	trace_out "Select desired DOSMGR function:"
	Trace_Out "   [0]  Display DOS trace info"
	Trace_Out "   [1]  Set DOSMGR queue_outs"
	testmem   [DM_D_QFlag],DM_DQ_Aa
	jz	short SkipAa
	Trace_Out "   [2]  DOSMGR Gen info"
	Trace_Out "   [3]  DOSMGR VM info"
	Trace_Out "   [4]  SFT info"
SkipAa:
	trace_out "   [ESC] - Exit DOSMGR debug querry"
	trace_out " ? ",NO_EOL
	VMMcall In_Debug_Chr
	jz	short DOSMGR_DDI_ExitT
	cmp	al,"0"
	jne	short Try1
	Trace_Out " "
	EXTRN	DOSMGR_DOS_Mapper_Info:NEAR
	call	DOSMGR_DOS_Mapper_Info
	jc	DOSMGR_DDI_Exit
	jmp	PrmptAgn

DOSMGR_DDI_ExitT:
	Trace_Out " "
	jmp	DOSMGR_DDI_Exit

Try1:
	cmp	al,"1"
	jne	short Try2
	Trace_Out " "
	call	DOSMGR_Queue
	jmp	PrmptAgn

Try2:
	cmp	al,"2"
	jne	short Try3
	Trace_Out " "
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	PrmptAgn
	call	DOSMGR_GenInfo
	jmp	PrmptAgn

Try3:
	cmp	al,"3"
	jne	short Try4
	Trace_Out " "
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	PrmptAgn
	call	DOSMGR_VMDInfo
	jmp	PrmptAgn

Try4:
	cmp	al,"4"
	jne	short Fooaa
	Trace_Out " "
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	PrmptAgn
	call	DOSMGR_SFTInfo
	jmp	PrmptAgn

Fooaa:
	cmp	al,"A"
	jne	PrmptAgn
	VMMcall In_Debug_Chr
	Trace_Out " "
	cmp	al,"a"
	jne	PrmptAgn
	SetFlag [DM_D_QFlag],DM_DQ_Aa
	jmp	PrmptAgn

DOSMGR_DDI_Exit:
	popad
	clc
	ret

EndProc DOSMGR_Dump_Debug_Info

BeginProc DOSMGR_Queue

	mov	al,[DM_D_QFlag]
	test	al,DM_DQ_DOSCl
	jz	short DC_Off
	trace_out "DOS Call  queue_outs are ON"
	jmp	short DC_On

DC_Off:
	trace_out "DOS Call  queue_outs are OFF"
DC_On:
	test	al,DM_DQ_i28
	jz	short i28_Off
	trace_out "INT 28    queue_outs are ON"
	jmp	short i28_On

i28_Off:
	trace_out "INT 28    queue_outs are OFF"
i28_On:
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short CS_On
	test	al,DM_DQ_CritS
	jz	short CS_Off
	trace_out "Crit Sec  queue_outs are ON"
	jmp	short CS_On

CS_Off:
	trace_out "Crit Sec  queue_outs are OFF"
CS_On:
	trace_out " "
	trace_out "   [0]   - Turn DOS Call  queue_outs OFF"
	trace_out "   [1]   - Turn DOS Call  queue_outs ON"
	trace_out "   [2]   - Turn int 28    queue_outs OFF"
	trace_out "   [3]   - Turn int 28    queue_outs ON"
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	short Skipaa2
	trace_out "   [4]   - Turn Crit Sec  queue_outs OFF"
	trace_out "   [5]   - Turn Crit Sec  queue_outs ON"
Skipaa2:
	trace_out "   [ESC] - Done"
	trace_out " ? ",NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short QDDone
	cmp	al,'4'
	jne	short Try1a
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	CS_On
	ClrFlag [DM_D_QFlag],DM_DQ_CritS
	jmp	DOSMGR_Queue

Try1a:
	cmp	al,'5'
	jne	short Try2a
	testmem [DM_D_QFlag],DM_DQ_Aa
	jz	CS_On
	SetFlag [DM_D_QFlag],DM_DQ_CritS
	jmp	DOSMGR_Queue

Try2a:
	cmp	al,'0'
	jne	short Try3a
	ClrFlag [DM_D_QFlag],DM_DQ_DOSCl
	jmp	DOSMGR_Queue

Try3a:
	cmp	al,'1'
	jne	short Try4a
	SetFlag [DM_D_QFlag],DM_DQ_DOSCl
	jmp	DOSMGR_Queue

Try4a:
	cmp	al,'2'
	jne	short Try5a
	ClrFlag [DM_D_QFlag],DM_DQ_i28
	jmp	DOSMGR_Queue

Try5a:
	cmp	al,'3'
	jne	CS_On
	SetFlag [DM_D_QFlag],DM_DQ_i28
	jmp	DOSMGR_Queue


QDDone:
	ret

EndProc DOSMGR_Queue

BeginProc DOSMGR_GenInfo

	mov	eax,[HiDOSUMB_ProtPg]
	trace_out "Hi DOS protected page #EAX"
	mov	esi,offset32 HiDOSTable
	mov	ecx,[HiDOSTableCnt]
	trace_out "#ECX Hi DOS arenas"
	or	ecx,ecx
	jz	NoUMBD
DumpBlks:
	mov	eax,[esi.HiDOSTrailArena]
	movzx	ebx,[esi.HiDOSSeg]
	movzx	edx,[esi.HiDOSSize]
	trace_out "    #BX, size #DX, trail arena #EAX, FLAGS - ",NO_EOL
	movzx	eax,[esi.HiDOSBFlags]
	testreg eax,HD_F_IsLast
	jz	short NotLst
	trace_out "LAST ",NO_EOL
NotLst:
	testreg eax,HD_F_HasTrail
	jz	short NotTrl
	trace_out "TRAIL ",NO_EOL
NotTrl:
	testreg eax,HD_F_IsBad
	jz	short NotBad
	trace_out "BAD ",NO_EOL
NotBad:
	testreg eax,HD_F_IsUMB
	jz	short NotUMB
	trace_out "UMB ",NO_EOL
NotUMB:
	testreg eax,HD_F_FragFrnt
	jz	short NotFF
	trace_out "FRGFNT ",NO_EOL
NotFF:
	testreg eax,HD_F_FragFrntSml
	jz	short NotFFs
	trace_out "FFSMALL ",NO_EOL
NotFFs:
	testreg eax,HD_F_FragFrntUped
	jz	short NotFFup
	trace_out "FFUPED ",NO_EOL
NotFFup:
	testreg eax,HD_F_FragBack
	jz	short NotFB
	trace_out "FRGBCK ",NO_EOL
NotFB:
	testreg eax,HD_F_FragBackSml
	jz	short NotFBs
	trace_out "FBSMALL ",NO_EOL
NotFBs:
	testreg eax,HD_F_FragBackDowned
	jz	short NotFBd
	trace_out "FBDWN ",NO_EOL
NotFBd:
	trace_out " "
	add	esi,SIZE HiDOSBlock
	dec	ecx
	jnz	DumpBlks
NoUMBD:
	mov	al,[FSC_Flag]
	trace_out "Doing FSC flag = #AL, ",NO_EOL
	or	al,al
	jz	short NoFSC
	trace_out "Doing File SYS Change from Old apps"
	jmp	short FSCDone

NoFSC:
	trace_out "NOT Doing File SYS Change from Old apps"
FSCDone:
	mov	al,[Reflect_Crit_Signals]
	trace_out "Reflecting DOS INT 2A value = #AL, ",NO_EOL
	or	al,al
	jz	short NoRef2a
	trace_out "Reflecting"
	jmp	short Ref2ADone

NoRef2a:
	trace_out "NOT Reflecting"
Ref2ADone:
	mov	al,[Patch_Crit_Signals]
	trace_out "Mod DOS INT 2A value = #AL, ",NO_EOL
	or	al,al
	jnz	short NotOff
	trace_out "NO"
	jmp	short Mod2ADone

NotOff:
	inc	al
	jnz	short IsOn
	trace_out "YES - waiting"
	jmp	short Mod2ADone

IsOn:
	trace_out "YES"
Mod2ADone:
	mov	al,[Indos_Polling_Enabled]
	trace_out "Indos Polling flag = #AL, ",NO_EOL
	or	al,al
	jz	short NoIDP
	trace_out "Doing Indos Polling"
	jmp	short IDPDone

NoIDP:
	trace_out "NOT Doing Indos Polling"
IDPDone:
	mov	ecx,[INIPspSz]
	mov	al,[INIPspAdj]
	trace_out "PSP Adjust flag = #AL, Increment #ECX, ",NO_EOL
	or	al,al
	jnz	short TNxt
	trace_out "FALSE in SYSTEM.INI"
	jmp	short TDone

TNxt:
	dec	al
	jnz	short Tis2
	trace_out "TRUE in SYSTEM.INI"
	jmp	short TDone

Tis2:
	trace_out "Not speced in SYSTEM.INI"
TDone:
	mov	eax,[Dos_High_Crit_Owned]
	trace_out "Dos_High_Crit_Owned = #eax, ", NO_EOL
	mov	ecx,[LowCritSigLin]
	or	ecx,ecx
	jnz	short GetCritVal
	trace_out "Low_Crit_Claim is not set ", NO_EOL
	jmp	short LowSigDone

GetCritVal:
	movzx	ecx,byte ptr [ecx]
NoLowSig6:
	trace_out "Low_Crit_Claim = #ecx, ", NO_EOL
LowSigDone:
	or	eax,ecx
	jnz	short DMDD10
	trace_out "DOS is free"
	jmp	short DMDD20

DMDD10:
	trace_out "DOS is busy"
DMDD20:
	trace_out " "
	ret

EndProc DOSMGR_GenInfo

BeginProc DOSMGR_VMDInfo

	mov	edi,[DM_CB_Offset]
	VMMcall Get_Cur_VM_Handle
	Trace_Out "[ESC] to exit, any other key to dump VM info: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short DOSMGR_DDI_VMDone
Dump_Next_VM:
	call	DOSMGR_Dump_VM
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT DOSMGR_DDI_VMDone
	Trace_Out "[ESC] to exit, any other key for next VM: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jnz	Dump_Next_VM
DOSMGR_DDI_VMDone:
	trace_out " "
	ret

EndProc DOSMGR_VMDInfo

BeginProc DOSMGR_SFTInfo

	VMMcall Get_Cur_VM_Handle
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle	; Only one VM?
	je	SHORT SFT_Ok		; Yes, OK
	trace_out "************** WARNING DANGER **************"
	trace_out "* With multiple VMs this is very prone to  *"
	trace_out "* page faulting and crashing the system.   *"
	trace_out "* Are you sure you want to continue?       *"
	trace_out "********************************************"
	Trace_Out "[ESC] to exit, any other key to continue: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	DOSMGR_SFT_Exit
SFT_Ok:
	mov	edx,[SFT_AddrLin]
	or	edx,edx
	jnz	short SFTTabLoop
	trace_out "SFT base address isn't set yet",NO_EOL
	jmp	DOSMGR_SFT_Exit

SFTTabLoop:
	movzx	ecx,[edx.SFCount]
	lea	eax,[edx.SFTable]
SFTLoop:
	trace_out "SFT at #EAX"
	cmp	[eax.sf_ref_count],0
	jz	SFTFree
	movzx	esi,[eax.sf_ref_count]
	trace_out "    RefCnt = #SI"
	trace_out "    FLGS - ",NO_EOL
	testmem [eax.sf_flags],1000000000000000B
	jz	short SFTNotRem
	trace_out "NET ",NO_EOL
	jmp	short SFTFlgsDone

SFTNotRem:
	testmem [eax.sf_flags],0000000010000000B
	jz	short SFTNotDEV
	trace_out "DEV ",NO_EOL
	testmem [eax.sf_flags],0000000000000001B
	jz	short SFTNotCIN
	trace_out "CIN ",NO_EOL
SFTNotCIN:
	testmem [eax.sf_flags],0000000000000010B
	jz	short SFTNotCOUT
	trace_out "COUT ",NO_EOL
SFTNotCOUT:
SFTNotDEV:
SFTFlgsDone:
	Trace_Out " "
	lea	esi,[eax.sf_name]
	mov	edi,offset32 SFTThisName
	pushfd
	pushad
	mov	ecx,11
	cld
	rep movsb
	mov	esi, OFFSET32 SFTName_Strng
	VMMcall Out_Debug_String
	popad
	popfd
	jmp	short NextSFT

SFTFree:
	trace_out "    SFT is free"
NextSFT:
	add	eax,[SftSize]
	dec	ecx
	jnz	SFTLoop
	mov	edx,[edx.SFLink]
	inc	edx
	jz	short DOSMGR_SFT_Exit
	dec	edx
	mov	eax,edx
	shr	edx,16
	cmp	edx,0000FFFFh
	je	short DOSMGR_SFT_Exit
	shl	edx,4
	and	eax,0000FFFFh
	cmp	eax,0000FFFFh
	je	short DOSMGR_SFT_Exit
	add	edx,eax
	jmp	SFTTabLoop

DOSMGR_SFT_Exit:
	trace_out " "
	ret

EndProc DOSMGR_SFTInfo

BeginProc DOSMGR_Dump_VM

	mov	eax,[ebx.edi.DM_CB_DOS_Crit_Count]
	mov	edx,[ebx.edi.DM_VM_Terminate_Call]
	trace_out "VM #EBX DOS_Crit_Count = #EAX, Term addr ?EDX"
	mov	eax,[ebx.edi.DM_CB_PspAdj]
	trace_out "  PSP adjust = #AX"
	mov	cl,[ebx.edi.DM_CB_P10State]
	mov	dx,[ebx.edi.DM_CB_P10RemCnt]
	trace_out "  P10State #CL Rem count #DX"
	mov	ecx,[ebx.edi.DM_Inv_CDSBitFld]
	mov	edx,[ebx.edi.DM_Inv_CDSEventHnd]
	cmp	[CDSUpdFlag],0
	je	short UPDDis
	trace_out "  Drive CD update bits #ECX, drive update event handle #EDX"
	jmp	short UPDDn

UPDDis:
	trace_out "  Drive CD update is disabled"
UPDDn:
	movzx	eax,[ebx.edi.DM_CB_Flags]
	trace_out "  FLAGS - ",NO_EOL
	testreg eax,DM_CB_F_Exec_Set
	jz	short DM_ENS
	trace_out "EXECSET ",NO_EOL
DM_ENS:
	testreg eax,DM_CB_F_SYSPreBat
	jz	short DM_NPB
	trace_out "PREBAT ",NO_EOL
DM_NPB:
	testreg eax,DM_CB_F_Wait_Exec
	jz	short DM_NWE
	trace_out "WAITEXEC ",NO_EOL
DM_NWE:
	testreg eax,DM_CB_F_Seen_Exec
	jz	short DM_NSE
	trace_out "SEENEXEC ",NO_EOL
DM_NSE:
	testreg eax,DM_CB_F_Exec_Done
	jz	short DM_NED
	trace_out "EXECDONE ",NO_EOL
DM_NED:
	testreg eax,DM_CB_F_ReflectCtrlC
	jz	short DM_NRCC
	trace_out "REFLECTCtrlC ",NO_EOL
DM_NRCC:
	testreg eax,DM_CB_F_IndosStt
	jz	short DM_NIDSTT
	trace_out "INDOS ",NO_EOL
DM_NIDSTT:
	testreg eax,DM_CB_F_IndosEvnt
	jz	short DM_NIDE
	trace_out "INDSEVNT ",NO_EOL
DM_NIDE:
	testreg eax,DM_CB_F_V86Locked
	jz	short DM_NLckd
	trace_out "V86LOCK ",NO_EOL
DM_NLckd:
	testreg eax,DM_CB_F_IResume
	jz	short DM_NRes
	trace_out "IRES ",NO_EOL
DM_NRes:
	testreg eax,DM_CB_F_HiDosMap
	jz	short DM_NLink
	trace_out "HIDOSLNK ",NO_EOL
DM_NLink:
	trace_out " "
	movzx	eax,[ebx.edi.DM_CB_HiDOSAlloFlags]
	trace_out "  HI DOS ALLO FLAGS - #AX"
	Trace_Out "[ESC] to exit, any other key to dump crit counts ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short DOSMGR_VM_Done
	mov	ecx,Max_DOS_Crit_Sections
	xor	edx,edx
	lea	esi,[ebx.edi.DM_CB_Crit_Count]
DDIPcritLp:
	lodsb
	trace_out "    Crit Sec #DL count = #AL"
	inc	edx
	loop	DDIPcritLp
DOSMGR_VM_Done:
	ret

EndProc DOSMGR_Dump_VM

ENDIF

VxD_CODE_ENDS


	END
