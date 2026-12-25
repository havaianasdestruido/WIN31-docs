	TITLE	Win386 Memory Manager Memory scan routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_SCAN.ASM - Memory Manager memory scan routines
;
;   Version:  0.00
;
;   Date:     4/21/88
;
;   Author:   ARR
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   04/21/88  0.00
;
.lfcond 				; list false conditionals
.386p

	INCLUDE VMM.Inc
	INCLUDE opttest.Inc
	INCLUDE Debug.Inc

	include ps2ex.inc
	include romex.inc
	include eisa.inc
	include ps2equ.inc
	include v86loc.inc
	include sysinfo.inc
	include emmimprt.inc
	include v86mmgr.inc

VxD_DATA_SEG

Extrn	V86_CB_Offset:dword
Extrn	End_VM_Page:dword
Extrn	EMM_Global_Import_Ptr:dword

ALIGN 4
;
; Array of page info for include exclude
;
	public	VMPagesArr
VMPagesArr	db	((SIZE VM_Page_Struc) * 110h) DUP (0)

IFDEF DEBUG
CurLine db	0
ENDIF

VxD_DATA_ENDS

VxD_IDATA_SEG

Extrn EMMExStrng:byte
Extrn EMMInStrng:byte
Extrn FourKExStrng:byte
Extrn FourKInStrng:byte
Extrn INIDoLastChanceScan:byte
Extrn Token_Ring_Search_Str:byte
Extrn Token_Chk_Net_Str:byte

ALIGN 4

PS2Bufseg	dd	0
PS2Handle	dd	0

Last_Chance_Mem_Handle	dd	0	; 0 indicates feature disabled
Last_Chance_Buff_Addr	dd	0	; 0 indicates feature disabled
ROM_Change_Count	dw	20	; # different bytes in a page used to
					; find ROMs on last chance scan

RRSSetNull	db	0
PS2ExFnameBuf	db	128 dup (0)

;
; Name of PS2 exclusion file
;
PS2ExName	db	"WIN386.PS2",0

VxD_IDATA_ENDS

VxD_CODE_SEG

IFDEF DEBUG

BeginProc V86MMGR_Mem_Scan_Debug_Info,PUBLIC

	trace_out "*******************************************************************************"
	trace_out "                M E M O R Y   S C A N   R E S U L T S   00 - 110"
	trace_out " "
	Trace_Out "    ESC to goto VM dump, anything else to Print Global array", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	short DumpVMs
	xor	edi,edi

	GlobalPageToVMPPtr edi,ecx

	mov	[CurLine],0
	call	V86MMGR_Dump_Page_Array
DumpVMs:
	VMMCall Get_Cur_VM_Handle
	jmp	short CheckVMDump

Dump_Next_VM:
	mov	ecx,[V86_CB_Offset]
	bt	[ebx.ecx.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSetBit
	jc	short YesDVM
	trace_out "*** VM Local Page Array not set yet ***"
	jmp	short NextVM

YesDVM:
	xor	edi,edi

	LocalPageToVMPPtr edi,ecx

	mov	[CurLine],0
	call	V86MMGR_Dump_Page_Array
NextVM:
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT NoDebInfo
CheckVMDump:
	trace_out "*** Local Page Array VM #EBX ***"
	mov	[CurLine],1
	Trace_Out "[ESC] to exit, any other key for next VM: ", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jnz	Dump_Next_VM
NoDebInfo:
	ret

EndProc V86MMGR_Mem_Scan_Debug_Info

BeginProc V86MMGR_Dump_Page_Array

	xor	edx,edx
	mov	esi,0110h
Pllop:
	cmp	[CurLine],22
	jb	short NoPrmpt
	Trace_Out "ESC to quit, Space to Skip next page of dump", NO_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	PDDone
	cmp	al,20h
	jnz	short NoSkipPD
	add	edi,SIZE VM_Page_Struc * 3 * 22
	add	edx,3 * 22
	sub	esi,3 * 22
	jae	short Pllop
	jmp	PDDone

NoSkipPD:
	mov	[CurLine],0
NoPrmpt:
	trace_out "#dx ",0
	mov	ecx,21
	testmem [edi.V86_Flags],V86_GlobalPg
	jz	short NotGlob
	trace_out "GB ",0
	sub	ecx,3
	jnc	short NotGlob
	xor	ecx,ecx
NotGlob:
	testmem [edi.V86_Flags],V86_V86Owned
	jz	short NotOwned
	trace_out "Ow ",0
	sub	ecx,3
	jnc	short NotOwned
	xor	ecx,ecx
NotOwned:
	testmem [edi.V86_Flags],V86_BaseMem
	jz	short NotBase
	trace_out "BM ",0
	sub	ecx,3
	jnc	short NotBase
	xor	ecx,ecx
NotBase:
	testmem [edi.V86_Flags],V86_EMMInUse
	jz	short NotEMM
	trace_out "EMM ",0
	sub	ecx,4
	jnc	short NotEMM
	xor	ecx,ecx
NotEMM:
	testmem [edi.V86_Flags],V86_XMSInUse
	jz	short NotXMS
	trace_out "XMS ",0
	sub	ecx,4
	jnc	short NotXMS
	xor	ecx,ecx
NotXMS:
	testmem [edi.V86_Flags],V86_MapperInUse
	jz	short NotOther
	testmem [edi.V86_Flags],V86_MapperBusy
	jz	short MapperFree
	trace_out "Mb ",0
	jmp	short MappDn

MapperFree:
	trace_out "Mf ",0
MappDn:
	sub	ecx,3
	jnc	short NotOther
	xor	ecx,ecx
NotOther:
	testmem [edi.V86_Flags],V86_BufNoMap
	jz	short NotNoMp
	trace_out "MNMp ",0
	sub	ecx,5
	jnc	short NotNoMp
	xor	ecx,ecx
NotNoMp:
	testmem [edi.V86_Flags],V86_UMBPg
	jz	short NotUMB
	trace_out "UMB ",0
	sub	ecx,4
	jnc	short NotUMB
	xor	ecx,ecx
NotUMB:
	testmem [edi.V86_Flags],V86_LocUMBPg
	jz	short NotLUMB
	trace_out "LocUMB ",0
	sub	ecx,7
	jnc	short NotLUMB
	xor	ecx,ecx
NotLUMB:
	testmem [edi.V86_Flags],V86_ROMPage
	jz	short NotROMd
	trace_out "RM ",0
	sub	ecx,3
	jnc	short NotROMd
	xor	ecx,ecx
NotROMd:
	testmem [edi.V86_Flags],V86_RAMPage
	jz	short NotRAMd
	trace_out "RA ",0
	sub	ecx,3
	jnc	short NotRAMd
	xor	ecx,ecx
NotRAMd:
	testmem [edi.V86_Flags],V86_LastChance
	jz	short NotNod
	trace_out "LC ",0
	sub	ecx,3
	jnc	short NotNod
	xor	ecx,ecx
NotNod:
	testmem [edi.V86_Flags],V86_WrapPage
	jz	short NotWrpd
	trace_out "WP ",0
	sub	ecx,3
	jnc	short NotWrpd
	xor	ecx,ecx
NotWrpd:
	testmem [edi.V86_Flags],V86_Include
	jz	short NotIncd
	trace_out "IN ",0
	sub	ecx,3
	jnc	short NotIncd
	xor	ecx,ecx
NotIncd:
	testmem [edi.V86_Flags],V86_Exclude
	jz	short NotExd
	trace_out "EX ",0
	sub	ecx,3
	jnc	short NotExd
	xor	ecx,ecx
NotExd:
	jecxz	short EndLn
PutSpc:
	trace_out " ",0
	loop	PutSpc
EndLn:
	inc	edx
	push	edx
	mov	eax,edx
	xor	edx,edx
	mov	ecx,3
	div	ecx
	or	edx,edx
	pop	edx
	jnz	short NoLine
	trace_out " "
	inc	[CurLine]
NoLine:
	add	edi,SIZE VM_Page_Struc
	dec	esi
	jnz	Pllop
	trace_out " "
PDDone:
	ret

EndProc V86MMGR_Dump_Page_Array


ENDIF

VxD_CODE_ENDS

VxD_ICODE_SEG

;
; V86MMGR_Memory_Scan
;
;  Initialize the high rom device VM pages
;
;  ENTRY:
;	EBX = VM1 Handle
;
;  EXIT:
;	Carry set if error
;
;  USES:
;	Flags
;
BeginProc V86MMGR_Memory_Scan,PUBLIC

	enter	(4+(9*4)),0

VMSFlags	equ	dword ptr [ebp-4]

VMS_F_IsPS2	equ	00000000000000000000000000000001B
VMS_F_IsEISA	equ	00000000000000000000000000000010B

;
; Magic number 9 is size of array for _Get_Device_V86_Pages_Array call
;
VMSPgOwBuf	equ	dword ptr [ebp-(4+(9*4))]

	pushad
    ;
    ; Check to see if last-chance ROM scan is disabled.  If it is not then
    ; allocate a page for the code to use.
    ;
	movzx	eax, [ROM_Change_Count] ; Get default value
	xor	esi, esi
	mov	edi, OFFSET32 INIDoLastChanceScan
	VMMCall Get_Profile_Decimal_Int
	or	eax, eax
	jz	SHORT Dont_Do_Last_Chance
	cmp	eax, 1000h/4
	jae	SHORT Use_Def_ROM_Count

	mov	[ROM_Change_Count], ax

Use_Def_ROM_Count:
	VMMcall _PageAllocate,<1,PG_SYS,0,0,0,0,0,PageLocked>
	test	eax, eax
	jz	SHORT Dont_Do_Last_Chance
	mov	[Last_Chance_Mem_Handle], eax
	mov	[Last_Chance_Buff_Addr], edx

Dont_Do_Last_Chance:

    ;
    ; Set End_VM_Page to LastV86Page + 1
    ;
	VMMCall _GetLastV86Page

	inc	eax
	mov	[End_VM_Page],eax
	xor	eax,eax
	mov	VMSFlags,eax		; Flags: NOT a PS/2 machine
	mov	[PS2Bufseg],eax 	; Init vars
	dec	eax
	mov	[PS2Handle],eax

    ;
    ; If on a PS/2 do exclusion from WIN386.PS2 file
    ;
	push	ebx

	VMMCall Get_Machine_Info

	mov	edx,ebx
	pop	ebx
	testreg edx, GMIF_MCA		; Micro channel?
	jz	NotPS2			; No

	setflag VMSFlags,VMS_F_IsPS2	; FLAG A PS/2 Machine

	trace_out "****** This machine is an MCA PS/2 ************"

    ;
    ; Open WIN386.PS2 file
    ;
	mov	edi,offset32 PS2ExFnameBuf
	mov	edx,offset32 PS2ExName

	VMMCall OpenFile

IFDEF DEBUG
	jnc	short MMSD20
	debug_out "Open WIN386.PS2 failed PS/2 _MMGR_Memory_Scan"
MMSD20:
ENDIF
	jc	NoExclude		; No file
	mov	[PS2Handle],eax
    ;
    ; Allocate low mem buf for INT 21 calls
    ;
	VMMCall _Allocate_Temp_V86_Data_Area,<MAXPS2EXFILESZ,0>
	or	eax,eax
IFDEF DEBUG
	jnz	short MMSD10
	debug_out "_Allocate_Temp_V86_Data_Area failed PS/2 _MMGR_Memory_Scan"
MMSD10:
ENDIF
	jz	DEBFAR NoExcludeClose
	mov	edi,eax 		; lAddr to EDI for copy
	shr	eax,4			; Convert lAddr to SEG
	mov	[PS2Bufseg],eax
    ;
    ; Read in file
    ;
	Assert_VM_Handle ebx

	mov	edx,[ebx.CB_Client_Pointer]
	mov	[edx.client_AX],3F00h
	mov	eax,[PS2Bufseg]
	mov	[edx.client_DS],ax
	mov	[edx.client_DX],0
	mov	eax,[PS2Handle]
	mov	[edx.client_BX],ax
	mov	[edx.client_CX],MAXPS2EXFILESZ
	mov	eax,21h
	VMMCall Exec_Int

	movzx	eax,[edx.client_AX]
	bt	[edx.client_FLAGS],CF_BIT
IFDEF DEBUG
	jnc	short MMSD30
	debug_out "Read WIN386.PS2 failed PS/2 _MMGR_Memory_Scan"
MMSD30:
ENDIF
	jc	short NoExcludeClose	; Couldn't read file

	cmp	eax,MAXPS2EXFILESZ
IFDEF DEBUG
	jb	short MMSD40
	debug_out "MAXPS2EXFILESZ to small PS/2 _MMGR_Memory_Scan"
MMSD40:
ENDIF
	jae	short NoExcludeClose	; File to big!!!!

	or	eax,eax
IFDEF DEBUG
	jnz	short MMSD50
	debug_out "Read 0 bytes! PS/2 _MMGR_Memory_Scan"
MMSD50:
ENDIF
	jz	short NoExcludeClose	; didn'r read anything!!!
    ;
    ; Do exclusion
    ;
	mov	eax,[PS2Bufseg]
	shl	eax,4			; Seg to Laddr
	add	eax,[ebx.CB_High_Linear]
	push	eax
	push	offset32 VMPagesArr
	call	ExcludePS2Options
	add	esp,4*2

NoExcludeClose:

	Assert_VM_Handle ebx

	mov	edx,[ebx.CB_Client_Pointer]
	mov	eax,[PS2Handle]
	mov	[edx.client_AX],3E00h
	mov	[edx.client_BX],ax
	mov	eax,21h
	VMMCall Exec_Int
NoExclude:
	mov	eax,[PS2Bufseg]
	or	eax,eax
	jz	short SzNoBFree
	VMMCall _Free_Temp_V86_Data_Area
SzNoBFree:
	jmp	short SpecialExDone

NotPS2:
	testreg edx, GMIF_EISA		; EISA?
	jz	short SpecialExDone	; No

	setflag VMSFlags,VMS_F_IsEISA	; FLAG An EISA Machine

	trace_out "****** This machine is an EISA machine ************"

    ;
    ; Allocate low mem buf for INT 15 calls
    ;
    ;	The "+ 2048" below is for a stack. Some EISA ROMs are very stack
    ;	intensive for the EISA config ROM BIOS INT 15h calls. COMPAQ EISA
    ;	is around 5C0h bytes (1472). The V86 stack is not this big so
    ;	ExcludeEISAOptions needs to set the V86 Client stack to a larger
    ;	buffer area.
    ;

EISATMPSZ	EQU ((SIZE GSI_Data) + 2048)

.erre	EISATMPSZ LT (64 * 1024)	; Can't be bigger than 64K

	VMMCall _Allocate_Temp_V86_Data_Area,<<EISATMPSZ>,0>
	or	eax,eax
IFDEF DEBUG
	jnz	short MMSD160
	debug_out "_Allocate_Temp_V86_Data_Area failed EISA _MMGR_Memory_Scan"
MMSD160:
ENDIF
	jz	short SpecialExDone
	shr	eax,4			; Convert lAddr to SEG
	mov	[PS2Bufseg],eax

	Assert_VM_Handle ebx

	mov	edx,[ebx.CB_Client_Pointer]
	push	ebx
	push	edx
	push	eax
	shl	eax,4			; Seg to Laddr (NOT at high linear)
	push	eax
	push	offset32 VMPagesArr
	call	ExcludeEISAOptions
	add	esp,4*5

	VMMCall _Free_Temp_V86_Data_Area

SpecialExDone:
    ;
    ; Initialize the global owner buffer
    ;
	lea	edx,VMSPgOwBuf

	VMMCall _Get_Device_V86_Pages_Array,<0,edx,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short VMSP10
	debug_out "Get_DEvice_V86_Pages_Array Failed _MMGR_Memory_Scan"
VMSP10:
ENDIF
	jz	VMSDoneErr
    ;
    ; The TOKEN RING net adapter is a popular net adapter, but our
    ;	ROM/RAM scan code does not detect it because it is very wierd.
    ;	Part of it, the MMIO region, is defined as ROM but actually isn't.
    ;	It is a Memory Mapped I/O region and does not have a ROM
    ;	signature. The shared RAM it has, usually "isn't mapped" even
    ;	when the net is running, so the shared RAM region will just
    ;	act like a "hole" where you'll read bus noise.
    ;
    ;	We have special code to detect CHOKEN RING. This used to be in
    ;	VNETBIOS.386, but that is a bad place for it because many networks,
    ;	like NOVELL, do not install INT 5Ch support which means VNETBIOS
    ;	doesn't get loaded.
    ;
    ;	Note that we will do this on EISA even though ExcludeEISAOptions
    ;	should have caught it above. We do this because most all token
    ;	ring adapters are ISA cards and it is dangerous to rely on the
    ;	EISA CMOS config for ISA cards because it is often set incorrectly.
    ;	If ExcludeEISAOptions excluded the token ring card already, fine,
    ;	we'll just do it again and probably give up after we find that
    ;	the pages are already marked excluded.
    ;
	TestMem VMSFlags,VMS_F_IsPS2	; PS/2 machine?
	jnz	short NoTokenExclude	; Yes, no token ring card detect
	xor	eax,eax 		; Set default for Token_Ring_Search_Str
					;   to FALSE
	xor	esi,esi
	mov	edi,offset32 Token_Chk_Net_Str
	xor	edx,edx 		; Default to not present

	VMMcall Get_Profile_String

	or	edx,edx 		; String present?
	jz	short GotTokScnDef	; No, default is FALSE
	cmp	byte ptr [edx],0	; String present but nul?
	je	short GotTokScnDef	; Yes, default is FALSE
	dec	eax			; Change default to TRUE
GotTokScnDef:
	xor	esi,esi
	mov	edi,offset32 Token_Ring_Search_Str

	VMMcall Get_Profile_Boolean

	or	eax, eax		; Q: Do we want search?
	jz	SHORT NoTokenExclude	;    N: Done!
	push	ebx
	call	MSCAN_Exclude_Token_Ring
	pop	ebx
NoTokenExclude:
    ;
    ; Process SYSTEM.INI for EMMINCLUDE EMMEXCLUDE info
    ;  NOTE: INCLUDE has precedence over EXCLUDE that is why they are done
    ;	     in this order. DO NOT CHANGE THIS FOR SOME RANDOM REASON!!!!
    ;	     Make sure it is a reasonable reason.
    ;
	push	ebx
	mov	edi,offset32 EMMExStrng
	mov	edx,NOT (V86_Include)
	mov	ebx,V86_Exclude
	mov	eax,RANGEGRANEMM
	call	ScanInExclude

	mov	edi,offset32 FourKExStrng
	mov	edx,NOT (V86_Include)
	mov	ebx,V86_Exclude
	mov	eax,RANGEGRAN4K
	call	ScanInExclude

	mov	edi,offset32 EMMInStrng
	mov	edx,NOT (V86_Exclude)
	mov	ebx,V86_Include
	mov	eax,RANGEGRANEMM
	call	ScanInExclude

	mov	edi,offset32 FourKInStrng
	mov	edx,NOT (V86_Exclude)
	mov	ebx,V86_Include
	mov	eax,RANGEGRAN4K
	call	ScanInExclude
    ;
    ; Check for the special command line "exclude everything" switch.
    ;
	mov	al,'x'				; command line debug option

	VMMcall	Get_Debug_Options		; Q: Is feature enabled

	jnz	SHORT noExAll			; NO

	mov	ecx,100h
	mov	eax,[End_VM_Page]
	sub	ecx,eax
	jbe	short noExAll

	GlobalPageToVMPPtr eax,edx

	mov	edx,NOT (V86_Include)
	mov	ebx,V86_Exclude
SetLp2:
	and	[eax.V86_Flags],dx
	or	[eax.V86_Flags],bx
	add	eax,SIZE VM_Page_Struc
	loop	SetLp2
noExAll:
    ;
    ; Now check the globall EMM Import for Include/Exclude information
    ;	passed up on the import for pages from LastV86Page + 1 to page 0FFh
    ;
	mov	eax,[EMM_Global_Import_Ptr]
	or	eax,eax
	jz	DEBFAR NoImport
	cmp	[eax.EMM_Import_Version],010Ah
	jb	DEBFAR NoImport
	mov	edx,[End_VM_Page]
	mov	ebx,edx
	and	edx,0FFFFFFFCh		; Round down to mult of 4 (16k)
	lea	ecx,[eax.EMM_Import_Cntxt]

	P4kPageNumToImpCntxtPtr edx,ecx

IFDEF DEBUG
	jnc	short EMMDID30
	debug_out "Page not 16K aligned _MMGR_Memory_Scan"
EMMDID30:
ENDIF
	mov	ecx,100h
	sub	ecx,ebx
	jbe	short NoImport
	mov	esi,ebx

	GlobalPageToVMPPtr esi,eax

ImpEXINLp:
	push	ecx
	movzx	ecx,bl
	and	cl,00000011b		; Page index in 16k context
	mov	al,[edx.Import_Cntxt_EFlgs]
	shl	ecx,1			; Mult page index by 2 for bit shift cnt
.erre	I_Ctxt_EF_Pg0Shf EQ 0
.erre	I_Ctxt_EF_Pg1Shf EQ 2
.erre	I_Ctxt_EF_Pg2Shf EQ 4
.erre	I_Ctxt_EF_Pg3Shf EQ 6
	shr	al,cl
	and	al,00000011B
	cmp	al,I_Ctxt_EF_Unknown
	je	short NextPg
	cmp	al,I_Ctxt_EF_Invalid
IFDEF DEBUG
	jne	short EMMDID40
	debug_out "Page #EBX is I_Ctxt_EF_Invalid in Import_Cntxt_EFlgs"
EMMDID40:
ENDIF
	je	short NextPg
	cmp	al,I_Ctxt_EF_Useable
	je	short MrkIncPage
	setflag [esi.V86_Flags],V86_Exclude
	jmp	short NextPg

MrkIncPage:
	setflag [esi.V86_Flags],V86_Include
NextPg:
	pop	ecx
	add	esi,SIZE VM_Page_Struc
	inc	ebx
	test	bl,00000011b		; Page is mult of 4 (16k)?
	jnz	short NotNxtCntxt	; No
	add	edx,SIZE EMM_Import_Context	; Next EMM context
NotNxtCntxt:
	loop	ImpEXINLp
NoImport:
	pop	ebx
    ;
    ; Set the pages from 0 up to First_V86_Page as Global Pages
    ;
	VMMCall _GetFirstV86Page

	mov	ecx,eax
	xor	edx,edx

	GlobalPageToVMPPtr edx,eax

Setpg2Lp:
	setflag [edx.V86_Flags],(V86_RAMPage+V86_GlobalPg)
	add	edx,SIZE VM_Page_Struc
	loop	Setpg2Lp
    ;
    ; ON A PS/2 machine the E000 region contains System ROM that does not
    ;	have a signature
    ;
    ;	PS/2	 - Flag E000-FFFF as ROM
    ;	Non PS/2 - Flag F000-FFFF as ROM
    ;
	mov	ebx,0F0h
	mov	ecx,0100h - 0F0h
	testmem VMSFlags,VMS_F_IsPS2
	jz	short NotAPS2
	mov	ebx,0E0h
	mov	ecx,0100h - 0E0h
NotAPS2:
	mov	eax,[End_VM_Page]
	cmp	ebx,eax
	jae	short NormRomReg
	sub	eax,ebx 		; Count adjust
	sub	ecx,eax 		; Adjust the count
	jbe	short SkipRomReg
	mov	ebx,[End_VM_Page]	; Move start up
NormRomReg:
	mov	edi,ebx

	GlobalPageToVMPPtr edi,eax

    ;
    ; Set System ROM pages if not already claimed by others or EMMINCLUDED
    ;
    ; Must also check the UMB bits because "Page is UMB but is not XMSInUse"
    ; often occurs on pages that have had V86MMGR_SetAvailMapPgs calls made
    ; on them.
    ;
Setpg3Lp:
	testmem [edi.V86_Flags],(V86_XMSInUse+V86_EMMInUse+V86_MapperInUse+V86_Include+V86_UMBPg+V86_LocUMBPg)
	jnz	short SkpSYSROMPg
	setflag [edi.V86_Flags],(V86_ROMPage)
SkpSYSROMPg:
	add	edi,SIZE VM_Page_Struc
	loop	Setpg3Lp
SkipRomReg:
    ;
    ; Do memory scan for pages from LastV86Page to FF
    ;	skipping over ones that have already been Excluded or Included
    ;	or are already in use by one of the V86MMGR components or have
    ;	been globally claimed by someone else
    ;
	mov	ecx,100h
	sub	ecx,[End_VM_Page]
	jbe	short NoMemScn
	mov	ebx,[End_VM_Page]
	mov	edx,ebx

	GlobalPageToVMPPtr ebx,eax

SetpgLLp:
IFDEF NOISY
	testmem [ebx.V86_Flags],(V86_Include+V86_Exclude)
	jz	short MMSD52
	testmem [ebx.V86_Flags],V86_Include
	jz	short MMSD53
	trace_out "Page #edx is EMMINCLUDED"
	jmp	short MMSD52

MMSD53:
	trace_out "Page #edx is EMMEXCLUDED"
MMSD52:
ENDIF
    ;
    ; If page in INCLUDED or EXCLUDED we do not want to scan
    ; If page in XMS EMS or MAPPER in use we do not want to scan
    ; If page is a UMB page we do not want to scan
    ;
    ; NOTE the last case is needed because "Page is UMB but is not XMSInUse"
    ; often occurs on pages that have had V86MMGR_SetAvailMapPgs calls made
    ; on them.
    ;
	testmem [ebx.V86_Flags],(V86_Include+V86_Exclude+V86_EMMInUse+V86_XMSInUse+V86_MapperInUse+V86_UMBPg+V86_LocUMBPg)
	jnz	short SetpgLSkp
	testmem [ebx.V86_Flags],V86_V86Owned
	jnz	short DoLScan
	bt	dword ptr [VMSPgOwBuf],edx	; Global owned by someone else?
	jnc	short DoLScan			; No, scan it
	setflag [ebx.V86_Flags],V86_GlobalPg
	jmp	short SetpgLSkp

DoLScan:
    ;
    ; Already marked as ROM or RAM?
    ;
	testmem [ebx.V86_Flags],(V86_ROMPage+V86_RAMPage)
	jnz	short SetpgLSkp 		; Yes, don't scan, already know
    ;
    ; EDX is page #
    ; EBX is VM_Page_Struc ptr
    ; ECX is page loop counter
    ;
	call	ROM_RAM_Scan
SetpgLSkp:
	inc	edx
	add	ebx,SIZE VM_Page_Struc
	loop	SetpgLLp

;
;   Loop for last-chance ROM detection code.  We need to re-scan all pages
;   that were just scaned by the ROM_RAM_Scan to check for ROMs.  Note
;   that we only do this if the
;
	mov	ecx, [Last_Chance_Buff_Addr]
	jecxz	NoMemScn

	mov	ecx, 100h
	mov	ebx, [End_VM_Page]
	sub	ecx, ebx
	mov	edx, ebx

	GlobalPageToVMPPtr ebx,eax

Last_Chance_Page_Loop:
    ;
    ; EDX is page #
    ; EBX is VM_Page_Struc ptr
    ; ECX is page loop counter
    ;
	call	Last_Chance_Scan
	inc	edx
	add	ebx,SIZE VM_Page_Struc
	loop	Last_Chance_Page_Loop


NoMemScn:
    ;
    ; Do Assign V86 Page calls for pages from (LastV86Page+1)-110
    ;
	mov	ebx,[End_VM_Page]
	mov	esi,0110h
	sub	esi,ebx
	jbe	short VMSDone
	mov	edi,ebx
	GlobalPageToVMPPtr ebx,eax
Setpg6Lp:
	testmem [ebx.V86_Flags],(V86_Include+V86_WrapPage+V86_V86Owned+V86_UMBPg+V86_EMMInUse+V86_XMSInUse+V86_MapperInUse+V86_GlobalPg)
	jnz	short Setpg6Skp
	testmem [ebx.V86_Flags],(V86_Exclude+V86_ROMPage+V86_RAMPage)
	jz	short Setpg6Skp

	VMMCall _Assign_Device_V86_Pages,<edi,1,0,0>

;;;
;;; NOTE THAT WE DO NOT MARK THESE AS V86_V86Owned even though we just
;;;	Grabbed them. This is because these are actually EXCLUDED pages
;;;	from V86 MMGR consideration
;;;
	setflag [ebx.V86_Flags],V86_GlobalPg
Setpg6Skp:
	inc	edi
	add	ebx,SIZE VM_Page_Struc
	dec	esi
	jnz	Setpg6Lp	; Carry clear if fall through

;
;   Carry flag set/clear at this point.  Now see if we have allocated a
;   page buffer for the last-chance ROM detection.  If so, free the page.
;
VMSDone:
	pushfd

	xor	ecx, ecx
	xchg	ecx, [Last_Chance_Mem_Handle]
	jecxz	VMS_Buff_Is_Free
	VMMcall _PageFree, <ecx, 0>

VMS_Buff_Is_Free:
	popfd

	popad
	leave
	ret

VMSDoneErr:
	stc
	jmp	short VMSDone

EndProc V86MMGR_Memory_Scan

;**
;
; ScanInExclude - Scan and set EMM in exclude ranges
;
; ENTRY:
;	eax is range granularity SEE COMMENTS IN ROMEX.INC
;	edx is V86_Flags AND mask to AND with before below OR
;	ebx is V86_Flags OR mask to or into pages of range
;	edi -> String to scan for in WIN386 section of WIN.INI
; EXIT:
;	none
; USES:
;	All but SEGS,EBP
;
BeginProc ScanInExclude

	push	eax			; TOS = range granularity
	push	edx
	xor	esi,esi 		; in WIN386 section
	VMMcall Get_Profile_String	; Get first occurance
	mov	esi,edx
	pop	edx
	jc	short InExcludeDone	; Not found
	jmp	short DoInExclude

NextInExclude:
	xchg	edx,esi
	VMMcall Get_Next_Profile_String ; Get next occurance
	xchg	edx,esi
	jnc	short DoInExclude
InExcludeDone:
	add	esp,4			; Discard range granularity
	ret


DoInExclude:
	xchg	edx,esi
	VMMcall Convert_Hex_String	; Get start of range
	xchg	edx,esi
	or	eax,eax 		; Did we read a number?
	jz	short NextInExclude	; No, Invalid number

	mov	ecx,eax 		; Start in ecx
	cld
	lodsb
	cmp	al,'-'			; Check for separator
	jnz	short NextInExclude	; Invalid range

	xchg	edx,esi
	VMMcall Convert_Hex_String	; Get end of range
	xchg	edx,esi

	or	eax,eax 		; Did we read a number?
	jz	short NextInExclude	; No, Invalid number
    ;
    ; eax is end of range
    ; ecx is start of range
    ;
	shl	eax,4			; Seg to lin addr
	shl	ecx,4			; Seg to lin addr
    ;
    ; Round the region boundary according to granularity
    ;
	push	ebx			; Save OR mask
	push	eax			; Save original end
	mov	ebx,dword ptr [esp+8]	; Get RANGEGRAN
	dec	ebx			; ebx = RANGEGRAN - 1
	not	ebx			; ebx = NOT (RANGEGRAN - 1)
	and	ecx,ebx 		; Round start down to RANGEGRAN bound
	not	ebx
	add	eax,ebx 		; Round End up to RANGEGRAN bound - 1
	not	ebx
	and	eax,ebx
	dec	eax
    ;
    ; If the end is an EXACT multiple of RANGEGRAN, the above end round
    ;	will round it DOWN instead of up. Check for that and adjust.
    ;
	cmp	eax,dword ptr [esp]
	jae	short EX05
	add	eax,dword ptr [esp+8]	; Round End up to next RANGEGRAN bound - 1
EX05:
	add	esp,4			; Chuck saved value on stack (orig end)
	pop	ebx
    ;
    ; Adjust to min and max allowed for ranges
    ;
    ;	NOTE that the MIN is LastV86Page+1 ROUNDED DOWN based on RangeGran
    ;
	push	edx
	mov	edx,[End_VM_Page]
	cmp	dword ptr [esp+4],RANGEGRAN4K
	je	short EXGotMin
	shr	edx,2			; Round down to 16K bound
	shl	edx,2
EXGotMin:
	cmp	ecx,MAXRANGEVAL
	jbe	short EX10
	mov	ecx,MAXRANGEVAL
EX10:
	cmp	ecx,edx
	jae	short EX20
	mov	ecx,edx
EX20:
	cmp	eax,MAXRANGEVAL
	jbe	short EX30
	mov	eax,MAXRANGEVAL
EX30:
	cmp	eax,edx
	jae	short EX40
	mov	eax,edx
EX40:
	pop	edx
	cmp	ecx,eax
	jae	NextInExclude		; Invalid range, start >= end
	xchg	eax,ecx 		; Switch around
	shr	ecx,12			; end page (inclusive range)
	shr	eax,12			; Start page
	inc	ecx			; Range is inclusive
	sub	ecx,eax 		; do ecx pages starting at page eax
	push	ecx			; Save count
	GlobalPageToVMPPtr eax,ecx
	pop	ecx			; Recover count
SetLp:
	and	[eax.V86_Flags],dx
	or	[eax.V86_Flags],bx
	add	eax,SIZE VM_Page_Struc
	loop	SetLp
	jmp	NextInExclude		; Keep looking

EndProc ScanInExclude

;**
;
; ROM_RAM_Scan - Scan a page to see what's there
;
; ENTRY:
;	EDX is page #
;	EBX is global VM_Page_Struc ptr for EDX page
;	ECX is page loop counter
;
; EXIT:
;	EDX EBX ECX are adjusted by the <number of pages marked> - 1
;	NOTE that in the case where one page is marked EDX,EBX,ECX are
;	unchanged
;
; USES:
;	ALL but EBP
;
BeginProc ROM_RAM_Scan

	Begin_Touch_1st_Meg
    ;
    ; First check for ROM which may be Multi Page
    ;
	mov	esi,edx
	shl	esi,12			; Linear addr of Page
rs_1:
	cmp	[esi.ROM_RECOGNITION],0AA55H ;Q: Looks like a ROM?
IFDEF NOISY
	jne	rs_3
ELSE
	jne	DEBFAR rs_3		;  No, Skip down
ENDIF
    ;
    ; Compute checksum over ROM.
    ;
    ; PLEASE NOTE CAREFULLY!!!!!!
    ;
    ;	It has been suggested several times that this checksum evaluation
    ;	should be removed, as many ROMs do not set the checksum up properly.
    ;	DO NOT DO THIS, YOU WILL BREAK EVERYTHING!!!!! It is the checksum
    ;	evaluation that prevents us from mis-detecting a HOLE (unoccupied
    ;	region) as ROM due to "bus noise". If you remove this checksum
    ;	code you will HAVE to change the above:
    ;
    ;	     cmp     [esi.ROM_RECOGNITION],0AA55H
    ;
    ;	instruction to something else so that it doesn't get fooled by BUS
    ;	noise.
    ;
	push	ecx
	push	edx
	push	ebx
	push	esi

	cld
	movzx	ecx,[esi.ROM_LEN]
	xchg	ch,cl			; CH=byte count/512 (CX=byte count/2)
	shl	ecx,1			; CX=adjusted byte count.
	mov	edx,ecx 		; Extract size.
	xor	ebx,ebx 		; Checksum starts at 0
rs_2:
	lodsb				; Pickup next byte.
	add	bl,al			; Checksum += byte
	loop	rs_2			; Loop doesn't affect flags.
    ; DO NOT MESS WITH FLAGS ZF indicates checksum eval
	mov	eax,edx 		; Size of ROM
	pop	esi			; Start of ROM
	pop	ebx			; Recover other regs
	pop	edx			; Page of start of ROM
	pop	ecx
IFDEF DEBUG
	jz	short RCD10
	debug_out "Valid ROM signature at #ESI but checksum is not zero, invalid ROM"
RCD10:
ENDIF
	jnz	short rs_3		; Checksum should be 0, bad if not
    ;
    ; Have ROM in this page at Lin addr ESI of length EAX bytes
    ;
	add	eax,esi
	dec	eax			; EAX is Lin addr of last byte of ROM
	shr	eax,12			; Find out what page last byte is in
	cmp	edx,eax 		; Same Page?
	jz	short OnePgROM		; Yes
IFDEF DEBUG
	jb	short rsd10
	debug_out "ROM Seacrh, start > end"
rsd10:
ENDIF
	push	ecx
	sub	eax,edx
	inc	eax			; Count of pages to mark
	cmp	eax,dword ptr [esp]	; Need to limit?
	jbe	short rscok		; No
	mov	eax,dword ptr [esp]	; limit to count
rscok:
	mov	ecx,eax
rsmrkLp:
	setflag [ebx.V86_Flags],V86_ROMPage
	add	ebx,SIZE VM_Page_Struc
	loop	rsmrkLp
	sub	ebx,SIZE VM_Page_Struc	; Undo last add
	pop	ecx
IFDEF NOISY
	trace_out "Multi page of ROM at page #edx len #eax pages"
ENDIF
	dec	eax			; Adjust is one less
	sub	ecx,eax 		; Adjust count
	add	edx,eax 		; Adjust page
	jmp	RRSDone

OnePgROM:
IFDEF NOISY
	trace_out "One page of ROM at page #edx"
ENDIF
	setflag [ebx.V86_Flags],V86_ROMPage
	jmp	RRSDone

rs_3:
	add	esi,NOT_FOUND_ROM_INCR
	mov	eax,edx 		; Compute lin addr of start of next page
	inc	eax
	shl	eax,12
	cmp	esi,eax 		; More looking for ROM?
	jb	rs_1			; Yes
    ;
    ; No ROM check for RAM in this ONE page
    ;

	mov	esi,edx
	shl	esi,12			; Linear addr of Page
RAM_1:
	cmp	esi,LAST_RAM		; Past RAM limit?
IFDEF NOISY
	ja	EmptyPage		; Yes, no RAM here
ELSE
	ja	short EmptyPage 	; Yes, no RAM here
ENDIF
	cli				;;; clear ints during this test
;
;  search for RAM
;
	movzx	eax,word ptr [esi.0A0h] ; get current word
	push	eax			; save it
	movzx	eax,word ptr [esi.0A2h] ; get following word
	push	eax			; save it
	mov	word ptr [esi.0A0h],0	;  try to clear word
	mov	word ptr [esi.0A2h],0FFFFh ; charge up data bus
	lea	edi,[esi.0A0h]
;
;  the instructions following and preceeding the movzx eax,... below
;  are carefully chosen to not contain 00 as part of the instruction.
;
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	movzx	eax,word ptr [edi]
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh
	cld			;;; preset the bus to 0FCh

	cmp	eax,0		;Q: RAM here ?
	pop	eax			; restore following word
	mov	word ptr [esi.0A2h],ax	; to it's original value
	pop	eax			; restore test word
	mov	word ptr [esi.0A0h],ax	; to it's original value
    ;
    ; DO NOT CHANGE THIS TO A POPFD!!!!! We need the ZF setting from the
    ;	above "cmp     eax,0" instruction.
    ;
    ; We know interrupts are on here.
    ;
	sti
	jne	short no_more_ram ;  N: keep looking
				  ;  Y: RAM
IFDEF NOISY
	trace_out "Found RAM in page #edx at addr #esi"
ENDIF
	setflag [ebx.V86_Flags],V86_RAMPage
	jmp	short RRSDone

no_more_ram:
	add	esi,NOT_FOUND_RAM_INCR
	mov	eax,edx 		; Compute lin addr of start of next page
	inc	eax
	shl	eax,12
	cmp	esi,eax 		; More looking for RAM?
	jb	RAM_1			; Yes
					; No, aint no RAM here!


EmptyPage:
    ;
    ; This page is empty (contains nothing), indicate this
    ;	AND RESET THE NULL PAGE PHYSICAL ADDRESS IF IT NEEDS IT
    ;
    ;  NOTE that this Empty Page may actually be a ROM page that will
    ;	be detected in Last_Chance_Scan. This is OK, setting a ROM
    ;	page as the NUL page shouldn't cause any problems.
    ;
IFDEF NOISY
	trace_out "No ROM or RAM in page #edx"
ENDIF
	cmp	[RRSSetNull],0
	jnz	short RRSDone
	mov	eax,edx
	shl	eax,12			; Phys addr of page
IFDEF NOISY
	trace_out "Setting NUL page to page #edx"
ENDIF
	VMMCall MMGR_SetNULPageAddr

	inc	[RRSSetNull]
RRSDone:
	End_Touch_1st_Meg
	ret

EndProc ROM_RAM_Scan




;******************************************************************************
;
;   Last_Chance_Scan
;
;   DESCRIPTION:
;	This scan is a last chance effort to detect ROMs that don't have a
;	signature.  The entire idea of this code is based on the idea that
;	data in a ROM is not constant while bus noise is fairly constant.
;
;	THIS CODE MAY SCREW UP!  It makes some assumptions that may not be
;	correct on some machines.  If it does screw up it will just exclude
;	areas of memory that could actually be used for mapping UMBs, or
;	other memory.
;
;	NOTE:  *ALWAYS* use DWORD compares for pattern matches since bus noise
;	       can look like FFFFFEFE -- If you use word or byte compares, you
;	       get lots of transitions.  32-bit bus = 32-bit repeating noise.
;
;   ENTRY:
;	EDX is page #
;	EBX is global VM_Page_Struc ptr for EDX page
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Last_Chance_Scan

	push	ebp
	sub	esp, 256/8
	mov	ebp, esp

	Begin_Touch_1st_Meg

	cmp	[ebx.V86_Flags],0		; Anybody know about this page?
	jne	LCS_Exit			; Yes, skip

	pushad
	cld

	or	eax, NOT 0
	mov	ecx, 256/32
	mov	edi, ebp
	rep	stosd				; Zero all bit values

	mov	edi, [Last_Chance_Buff_Addr]	; Caller knows this is valid

	mov	esi, edx
	shl	esi, 12 			; ESI -> Lin mem of page
	mov	ecx, 1000h/4
	rep movsd				; Copy from suspect to buffer

	sub	esi, 2				; Back up source 1 word
	sub	edi, 4				; Back up dest 1 DWORD
	std					; BACKWARDS!
	mov	ecx, 1000h/4			; Number of dwords to compare
	xor	edx, edx			; 0 different bytes detected
	mov	eax, DWORD PTR [esi-2]		; Initialize the xor value

LCS_Scan_Backwards:
;
;   Prime the bus with the inverse of the previous value to try to detect
;   bus noise.
;
	xor	eax, -1 			; Try to make bus noise
	push	eax				; Put this value on the bus
	pop	eax				; Read it back for fun

	lodsw					; Get next word in table
	shl	eax, 16
	lodsw					; Get 2 words in 2 fetches
	cmp	eax, DWORD PTR [edi]		; Q: Did it match buffer val?
	jne	LCS_Is_A_Hole			;    N: BUS NOISE!  It's a hole
						;    Y: It's consistant
	movzx	ebx, al
	btr	[ebp], ebx
	adc	edx, 0
	movzx	ebx, ah
	btr	[ebp], ebx
	adc	edx, 0
	ror	eax, 16
	movzx	ebx, al
	btr	[ebp], ebx
	adc	edx, 0
	movzx	ebx, ah
	btr	[ebp], ebx
	adc	edx, 0
	ror	eax, 16

LCS_Try_Next_Dword:
	sub	edi, 4				; Subtract word from buf ptr
	loopd	LCS_Scan_Backwards		; Scan the entire page

	cld					; Get things fwd again!

	cmp	dx, [ROM_Change_Count]
	jb	SHORT LCS_Think_Its_A_Hole

;------------------------------------------------------------------------------
;
;   We think this is a ROM -- UGLY SPECIAL CASE CODE TIME!
;
;------------------------------------------------------------------------------

	popad					; Get all registers back
	pushad					; And save them again

;
;   On Northgate machines, pages E0h-EFh are a duplication of the ROM at
;   F000h.  If the page at Exxx exactly matches the page at Fxxx then we WON'T
;   mark this as a ROM page.
;
	cmp	edx, 0E0h
	jb	SHORT LCS_Not_Special_1
	cmp	edx, 0EFh
	ja	SHORT LCS_Not_Special_1

	TestMem <[ebx+(10h*SIZE VM_Page_Struc).V86_Flags]>, V86_ROMPage
	jz	SHORT LCS_Not_Special_1

	mov	edi, [Last_Chance_Buff_Addr]	; Caller knows this is valid
	lea	esi, [edx+10h]			; Page # + 10h for F000 range
	shl	esi, 12 			; Convert to lin address
	mov	ecx, 1000h/4
	cld
	repe cmpsd				; See if they are the same
IFDEF DEBUG
	jne	SHORT LCS_Not_Special_1
	Trace_Out "LCS Special case # 1 on page #DL -- NOT excluded"
	jmp	SHORT LCS_Is_A_Hole
ELSE
	je	SHORT LCS_Is_A_Hole
ENDIF

LCS_Not_Special_1:

LCS_Not_A_Hole:
	popad
	Trace_Out "Last-chance detection found ROM at page #DL"
	SetFlag [ebx.V86_Flags], (V86_ROMPage+V86_LastChance)
LCS_Exit:
	End_Touch_1st_Meg
	add	esp, 256/8
	pop	ebp
	cld
	ret

;------------------------------------------------------------------------------
;
;   At this point, we got no bus noise and think it probably is a hole
;   because the change count was so low.  If the count is actually 0 then
;   we are POSITIVE that it is a hole or at least a *VERY* odd ROM so
;   we'll skip all special cases
;
;   DX at this point is the change count.  If it isn't 0 then we'll nuke
;   it since we don't really care -- The rest of this code handles special
;   cases.
;
;------------------------------------------------------------------------------

LCS_Think_Its_A_Hole:
	test	dx, dx
	jz	SHORT LCS_Is_A_Hole

	popad
	pushad

;
;   Special case for ROMs without signatures in the E000-EFFF range that have
;   only a TINY amount of useful stuff in the last few pages.  Starting with
;   ED00-EF00h we will exclude this page if page EC00h was excluded too.
;
;   This is a special case for the IBM LX 40 portable
;
	cmp	edx, 0EDh
	jb	SHORT LCS_Is_A_Hole
	cmp	edx, 0EFh
	ja	SHORT LCS_Is_A_Hole

	TestMem <VMPagesArr[0ECh*SIZE VM_Page_Struc].V86_Flags>, V86_ROMPage
IFDEF DEBUG
	jz	SHORT LCS_Is_A_Hole
	Trace_Out "LCS special case include # 1 for page #DL"
	jmp	LCS_Not_A_Hole
ELSE
	jnz	SHORT LCS_Not_A_Hole
ENDIF

;
;   At this point we are as sure as we are ever going to be that this page is
;   really a hole.
;
LCS_Is_A_Hole:
	popad
	jmp	LCS_Exit


EndProc Last_Chance_Scan

;**
;
; ExcludePS2Options - Find PS/2 Option addresses
;
;   ExcludePS2Options(EXPS2PDevTab,EXPS2PIFile)
;
; ENTRY:
;	Know we are on a PS/2 system
;	EXPS2PDevTab - Pointer to base of VM_Page_Struc array to mark for
;			exclude
;	EXPS2PIFile  - Linear address of WIN386.PS2 file data (presumed
;			to be a touchable VM high linear address)
;
; EXIT:
;	AX == 0
;	    ERROR (usually INVALID POSCardTable (bad TabelRev))
;
;	AX != 0
;
; USES:
;	C standard
;
BeginProc ExcludePS2Options

	enter	8,0

EXPS2PDevTab equ   dword ptr [ebp+8]	; Pointer to Device table array
EXPS2PIFile  equ   dword ptr [ebp+12]	; Pointer to Adaptor description info

EXPS2TotOptions equ  dword ptr [ebp-4]
EXPS2Flags	equ  dword ptr [ebp-8]

EXPS2F_FndOpt		equ  00000000000000000000000000000001b
EXPS2F_FndOptBit	equ  0

	push	esi
	push	edi
	push	ebx

	mov	esi,EXPS2PIFile
	xor	eax,eax
	mov	EXPS2Flags,eax
	cld
	lodsw					; Get TotalOptions
.erre	TotalOptions EQ 0
	mov	EXPS2TotOptions, eax
	lodsw					; Get table revision
.erre	TabelRev EQ 2
	cmp	ax,CUR_PS2_TABLE_REV
	jne	Bad_Rev

	xor	eax, eax			; Card number
Card_Loop:
	push	eax

	or	al, ADAPTER_ENB
	cli
	out	ADAPTER_POS, al			; Enable Card
	IO_DELAY
	mov	edx, ID_ADDR_LO 		; Get Card ID
	in	al, dx
	IO_DELAY
	mov	ah, al
	inc	edx
	in	al, dx
	xchg	ah, al				; ID now in ax

	btr	EXPS2Flags,EXPS2F_FndOptBit
	mov	ecx, EXPS2TotOptions
	push	esi				; Save ptr to Option Tables

Option_Loop:
	cmp	ax, [esi.OptID] 		; This card?
	je	short Found_Option
Continue_Scan:
	movzx	ebx, [esi.LookupCnt]		; # Entries in table to skip
	lea	esi, [esi.LookupTab]		; Point to table
	shl	ebx, 1				; Two bytes per entry
.erre (SIZE MemAddr) EQ 2
	add	esi, ebx			; Skip the table
	loop	Option_Loop
IFDEF DEBUG
	cmp	ax,0FFFFh
	je	short No_Adap
	or	ax,ax
	jz	short No_Adap
	bt	EXPS2Flags,EXPS2F_FndOptBit
	jc	short No_Adap
	trace_out "No entry in WIN386.PS2 for adapter #AX found in slot # ",NO_EOL
	pop	esi
	pop	eax
	push	eax
	push	esi
	inc	eax
	trace_out "#AX"
No_Adap:
ENDIF
End_Option_Loop:
	pop	esi
	mov	al, ADAPTER_DSB
	out	ADAPTER_POS, al			; Disable setup
	sti
	pop	eax				; Card number
	inc	eax
	cmp	eax, MAX_CARDS			; Done all cards?
	jb	short Card_Loop 		; On to the next one
	jmp	OK_exit

Found_Option:
	bts	EXPS2Flags,EXPS2F_FndOptBit
	push	eax
	push	ecx
	push	esi
	add	esi, 2				; Toss ID word
.erre OptID    EQ 0
.erre POS2Mask EQ (OptID + 2)
	mov	edi, 4				; Number of POS bytes
	mov	edx, ID_ADDR+2			; First POS byte
	xor	ebx, ebx			; Table index
POS_Loop:
	xor	eax,eax
	cld
	lodsw					; Get mask and count
.erre POS2Shft EQ (POS2Mask + 1)
.erre POS3Shft EQ (POS3Mask + 1)
.erre POS4Shft EQ (POS4Mask + 1)
.erre POS5Shft EQ (POS5Mask + 1)
	mov	ecx, eax
	xchg	ch, cl				; cl gets shift count
	or	ah, al
	jz	short Ignore_Byte		; Stuff this one
	in	al, dx				; Get POS byte
	and	al, ch				; Mask it
	ror	al, cl				; Shift it
	or	bl, al				; Or into index
Ignore_Byte:
	inc	edx				; Next POS byte
	dec	edi
	jnz	short POS_Loop

	cld
	xor	eax,eax
	lodsw					; # entries in table
.erre LookUpCnt EQ (POS5Shft + 1)
.erre LookUpTab EQ (LookUpCnt + 2)
	cmp	ebx, eax			; Index in range?
	jae	short ContinueJ 		; No, ignore

	shl	ebx, 1				; Offset in table
.erre (SIZE MemAddr) EQ 2
	movzx	eax, word ptr [esi+ebx] 	; Get entry
.erre PGLen EQ (StartPg + 1)
	xor	ecx, ecx
	mov	cl, ah				; Number of 4k pages here
	xor	ah, ah
    ;
    ; EAX is starting 4k page number
    ; ECX is a count of 4K pages to be marked as excluded starting at EAX
    ;
    ; Note that we know start page # is <= 0FFh since its value is stored
    ; in a byte
    ;
	jecxz	ContinueJ			; Nothing to do.......
	mov	edx,eax
	add	edx,ecx
	dec	edx				; Last page of range
	cmp	eax,[End_VM_Page]
	jae	short EPS2O10
	debug_out "Exclude start page out of range #eax ExcludePS2Options"
	mov	eax,[End_VM_Page]		; Move start up
EPS2O10:
	cmp	edx,100h
	jb	short EPS2O20
	debug_out "Exclude count out of range #ecx ExcludePS2Options"
	mov	edx,0FFh			; Move end down
EPS2O20:
	sub	edx,eax
	jc	short ContinueJ
	inc	edx				; Corrected count
	mov	ecx,edx

	GlobalPageToVMPPtr eax,edx

SetExLoop:
	setflag [eax.V86_Flags],V86_Exclude
	add	eax,SIZE VM_Page_Struc
	loop	SetExLoop

ContinueJ:
	pop	esi
	pop	ecx
	pop	eax
	jmp	Continue_Scan

Bad_Rev:
	debug_out "Bad PS/2 table rev #AX"
	xor	eax, eax
	jmp	short Bye

OK_Exit:
	mov	eax, 1
Bye:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc ExcludePS2Options

;**
;
; ExcludeEISAOptions - Find EISA Option addresses
;
;    ExcludeEISAOptions(EXEISADevTab,EXEISABufLa,EXEISABufSg,EXEISAClntP,EXEISAVMh)
;
; ENTRY:
;	Know we are on an EISA system
;	EXEISADevTab - Pointer to base of VM_Page_Struc array to mark for
;			exclude
;	EXEISABufLa  - Pointer to low memory buffer big enough for INT 15s (Lin)
;			Presumed NOT at high linear address
;	EXEISABufSg  - Pointer to low memory buffer (SEG)
;	EXEISAClntP  - VM client pointer
;	EXEISAVMh    - VM handle
;
;	NOTE that it is assumed that a nested execution has been set up by
;	the caller
;
; EXIT:
;	AX == 0
;	    ERROR
;
;	AX != 0
;
; USES:
;	C standard
;
BeginProc ExcludeEISAOptions

	enter	8,0

EXEISADevTab	equ   dword ptr [ebp+8]     ; Pointer to Device table array
EXEISABufLa	equ   dword ptr [ebp+12]    ; Pointer to low memory buffer (Lin)
EXEISABufSg	equ   dword ptr [ebp+16]    ; Pointer to low memory buffer (SEG)
EXEISAClntP	equ   dword ptr [ebp+20]    ; VM client pointer
EXEISAVMh	equ   dword ptr [ebp+24]    ; VM handle

EXEFunc 	equ   dword ptr [ebp-4]
EXEFuncCnt	equ   byte ptr	[ebp-4]     ; slot functions
EXEFuncCntDo	equ   byte ptr	[ebp-3]     ; count up value
EXESvSSSP	equ   dword ptr [ebp-8]     ; Save client SS:SP


	push	esi
	push	edi
	push	ebx
    ;
    ; Set the Client stack to point at the end of the EXEISABuf buffer
    ;
	mov	edx, EXEISAClntP
	movzx	ecx, [edx.client_SS]
	shl	ecx, 16
	mov	cx, [edx.client_SP]
	mov	EXESvSSSP,ecx
	mov	eax, EXEISABufSg
	mov	[edx.client_SS], ax
	mov	[edx.client_SP], EISATMPSZ - 4

	Begin_Touch_1st_Meg

	mov	ecx,1
EISASlotLp:
	mov	[edx.client_AX],0D800h
	mov	[edx.client_CL],cl
	mov	eax,15h
	VMMCall Exec_Int

	bt	[edx.client_FLAGS],CF_BIT
	jc	ChkErr
	testmem [edx.client_DL],GSI_HasMemory
	jz	SkipSlot
	movzx	eax,[edx.Client_DH]	    ; Get slot function count
	mov	EXEFunc,eax		    ; Set count and init Do counter to 0
SlotFuncLoop:
	mov	[edx.client_AX],0D801h
	mov	[edx.client_CL],cl
	mov	al,EXEFuncCntDo
	mov	[edx.client_CH],al
	mov	[edx.client_SI],0
	mov	eax, EXEISABufSg
	mov	[edx.client_DS],ax
	mov	eax,15h
	VMMCall Exec_Int

	bt	[edx.client_FLAGS],CF_BIT
IFDEF DEBUG
	jnc	short EISAD20
	push	edx
	mov	al,[edx.client_AH]
	mov	dl,EXEFuncCntDo
	debug_out "Unxpct LNG slot info err #AL on slot #CL func #DL, skip ExcludeEISAOptions"
	pop	edx
EISAD20:
ENDIF
	jc	NextFunc
	mov	esi, EXEISABufLa
	testmem [esi.GSI_FuncInfo],GSI_FI_IsMem
IFDEF DEBUG
	jnz	short EISAD30
	mov	al,EXEFuncCntDo
	trace_out "LNG slot info no mem field slot #CL func #AL, skip ExcludeEISAOptions"
EISAD30:
ENDIF
	jz	NextFunc
	testmem [esi.GSI_FuncInfo],GSI_FI_IsCFGFreeFrm
IFDEF DEBUG
	jz	short EISAD40
	mov	al,EXEFuncCntDo
	trace_out "LONG slot info is free form slot #CL func #AL, skip ExcludeEISAOptions"
EISAD40:
ENDIF
	jnz	NextFunc
	lea	esi,[esi.GSI_Mem_Info]
	push	ecx
	mov	ecx, MAX_MEM_ENTS
EISAMemLp:
	mov	eax,dword ptr [esi.GSI_Mem_Addr256]
	and	eax,00FFFFFFh
	movzx	ebx,[esi.GSI_Mem_SizeK]
	shl	eax,8				; Byte addr of start
	shl	ebx,10				; Size in bytes
	add	ebx,eax
	dec	ebx				; Last byte of range
	shr	eax,12				; Page # of start
	shr	ebx,12				; Page # of last page of range
	cmp	eax,00000100h			; Start >= page 100?
	jae	short NextMem			; Yes, not interesting
	cmp	ebx,[End_VM_Page]		; End Below lowest page?
	jb	short NextMem			; Yes, not interesting
    ;
    ; Range is at least partly in the page [End_VM_Page]-FF  region
    ;
	cmp	eax,[End_VM_Page]
	jae	short NoStartMov
	mov	eax,[End_VM_Page]		; Move start up to C0
NoStartMov:
	cmp	ebx,000000FFh
	jbe	short NoEndMov
	mov	ebx,000000FFh			; Move end down
NoEndMov:
	sub	ebx,eax
IFDEF DEBUG
	jnc	short EISAD50
	debug_out "Range underflow ExcludeEISAOptions"
EISAD50:
ENDIF
	jc	short NextMem
	inc	ebx
    ;
    ; Exclude EBX 4K pages starting at page EAX
    ;
	push	ecx

	GlobalPageToVMPPtr eax,ecx

	mov	ecx,ebx
SetExLoopEISA:
	setflag [eax.V86_Flags],V86_Exclude
	add	eax,SIZE VM_Page_Struc
	loop	SetExLoopEISA
	pop	ecx
NextMem:
	testmem [esi.GSI_Mem_Conf], GSI_Mem_Cnf_More
	jz	short NextFuncP
	add	esi,SIZE GSI_Mem_Ent
	dec	ecx
	jnz	EISAMemLp
	pop	ecx
	debug_out "Hit MAX_MEM_ENTS without seeing Last mem ent slot #CL ExcludeEISAOptions"
	jmp	short NextFunc

ChkErr:
	mov	al,[edx.client_AH]
	cmp	al,EISA_Err_EmptySlot
	je	short SkipSlot
	cmp	al,EISA_Err_InvalSlot
	je	short EISAEX_Exit
	debug_out "Unexpected get SHORT slot info error #AL on slot #CL ExcludeEISAOptions"
	jmp	short EISAEX_Fail

NextFuncP:
	pop	ecx
NextFunc:
	inc	EXEFuncCntDo		; Next slot function
	mov	eax,EXEFunc
	cmp	ah,al			; Last function?
	jb	SlotFuncLoop		; Nope, do next
SkipSlot:
	inc	ecx
	jmp	EISASlotLp

EISAEX_Exit:
	mov	eax, 1
EISAEX_Done:
	End_Touch_1st_Meg
    ;
    ; Restore the normal client stack
    ;
	mov	ecx,EXESvSSSP
	mov	[edx.client_SP],cx
	shr	ecx, 16
	mov	[edx.client_SS],cx
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EISAEX_Fail:
	xor	eax,eax
	jmp	short EISAEX_Done

EndProc ExcludeEISAOptions

BeginDoc
;******************************************************************************
;
;   V86MMGR_SetAvailMapPgs  (Initialization only)
;
;   V86MMGR VERSION must be >= 3.10
;
;   DESCRIPTION:
;	Devices other than the V86MMGR (DOSMGR) may find regions above
;	LastV86Page which they would like to hand over to the V86MMGR's
;	mapper services for use as a mapper region.
;
;	These regions USUALLY overlap with V86MMGR XMS UMB import pages,
;	but this is not required. A device CAN hand over a page that it
;	has already marked as owned by the device in the Device_V86_Pages
;	array, in fact this is what the caller SHOULD be doing in this case.
;	The V86MMGR will simply mark the page as one it owns (even though
;	it did not actually do the Assign_Device_V86_Pages for it).
;
;	Once a region is handed over, it MUST be true that nobody, other than
;	the mapper will use it. These regions MUST therefore not be marked
;	as INUSE by anyone other than the V86MMGR XMS driver (this happens
;	when the region overlaps XMS UMB import pages).
;
;	This routine has a GLOBAL effect, it does not take a VM handle
;	argument.
;
;   ENTRY:
;	EAX = Starting page number of region
;	ECX = Size of region in pages
;
;   EXIT:
;	Carry Clear
;	    Region added
;	Carry Set
;	    Invalid region, not added
;
;   USES:
;	FLAGS
;
;==============================================================================
EndDoc

BeginProc V86MMGR_SetAvailMapPgs, SERVICE

	pushad
	or	ecx,ecx
IFDEF DEBUG
	jnz	short VSAMD10
	debug_out "Zero Count V86MMGR_SetAvailMapPgs"
VSAMD10:
ENDIF
	jz	VSAMFail

	VMMCall _GetLastV86Page

	cmp	eax,[esp.Pushad_EAX]
IFDEF DEBUG
	jb	short VSAMD20
	debug_out "Region starts <= LastV86Page V86MMGR_SetAvailMapPgs"
VSAMD20:
ENDIF
	jae	VSAMFail
	mov	eax,[esp.Pushad_EAX]
	mov	edx,eax
	add	edx,ecx
	cmp	edx,100h
IFDEF DEBUG
	jbe	short VSAMD30
	debug_out "Region ends > page 100h V86MMGR_SetAvailMapPgs"
VSAMD30:
ENDIF
	ja	DEBFAR VSAMFail
	mov	edx,eax

	GlobalPageToVMPPtr eax,esi

	push	eax			; Save start pointer
VSAMChkReg:
	testmem [eax.V86_Flags],(V86_EMMInUse+V86_MapperInUse+V86_LocUMBPg)
IFDEF DEBUG
	jz	short VSAMD50
	debug_out "Page #EDX is EMS or Mapper inuse, or is LOCAL UMB V86MMGR_SetAvailMapPgs"
VSAMD50:
ENDIF
	jnz	DEBFAR VSAMFailP
	testmem [eax.V86_Flags],V86_XMSInUse
	jz	short VSAMChkNonXMS
	testmem [eax.V86_Flags],V86_UMBPg
	jnz	short VSAMChkNxt
	debug_out "Page #EDX is XMS inuse, but not UMB V86MMGR_SetAvailMapPgs"
	jmp	DEBFAR VSAMFailP

VSAMChkNonXMS:
    ;
    ; We will NOT check the V86_GlobalPg bit here. This is so a device can give
    ;	us a page it has already grabbed.
    ;
	testmem [eax.V86_Flags],(V86_BaseMem+V86_WrapPage+V86_Exclude)
IFDEF DEBUG
	jz	short VSAMD60
	debug_out "Page #EDX is Base, Wrap, Exclude, or Global V86MMGR_SetAvailMapPgs"
VSAMD60:
ENDIF
	jnz	short VSAMFailP
VSAMChkNxt:
	add	eax,SIZE VM_Page_Struc
	inc	edx
	loop	VSAMChkReg
	pop	eax
	mov	ecx,[esp.Pushad_ECX]
	mov	edx,[esp.Pushad_EAX]
VSAMSetReg:
	testmem [eax.V86_Flags],(V86_XMSInUse)
	jz	short VSAMChkOwn
VSAMReset:
	clrflag [eax.V86_Flags],(V86_XMSInUse)
VSAMChkOwn:
	testmem [eax.V86_Flags],(V86_V86Owned)
	jnz	short VSAMNxt
	testmem [eax.V86_Flags],(V86_GlobalPg)	; Change owner to us?
	jnz	short VSAMSetV86Own		; Yes
	push	edx
	push	ecx
	push	eax

	VMMcall _Assign_Device_V86_Pages, <edx, 1, 0, 0>

	or	eax,eax
	pop	eax
	pop	ecx
	pop	edx
IFDEF DEBUG
	jnz	short VSAMD40
	debug_out "_Assign_Device_V86_Pages falied page #EDX V86MMGR_SetAvailMapPgs"
VSAMD40:
ENDIF
	jz	short VSAMNxt
VSAMSetV86Own:
	setflag [eax.V86_Flags],V86_V86Owned
VSAMNxt:
	add	eax,SIZE VM_Page_Struc
	inc	edx
	loop	VSAMSetReg
	clc
VSAMDone:
	popad
	ret

VSAMFailP:
	pop	eax
VSAMFail:
	stc
	jmp	short VSAMDone

EndProc V86MMGR_SetAvailMapPgs

;******************************************************************************
;
;   MSCAN_Exclude_Token_Ring
;
;   DESCRIPTION:
;	Look for Token Ring adapter and exclude its memory if found.
;
;	NOTE that most token ring detection either goes:
;		Found primary, don't bother with secondary
;	or:
;		Didn't find primary, don't bother with secondary
;
;	Confusing isn't it!!!! Seems that folks can't quite make up
;	their minds whether a secondary is a substitute for the primary
;	or whether it is an "in addition to" the primary. Well we don't
;	care, we will just look for both always.
;
;   ENTRY:
;	EBP -> V86MMGR_Memory_Scan stack frame where VMSPgOwBuf is
;		filled in with global page owner array.
;
;	CALLABLE ONLY FROM V86MMGR_Memory_Scan
;
;   EXIT:
;	None
;
;   USES:
;	All but SEGS, EBP
;
;==============================================================================

BeginProc MSCAN_Exclude_Token_Ring

	lea	edi,VMSPgOwBuf
	mov	edx, 0A20h		; PRIMARY token ring adapter port
	call	MSCAN_Test_Token_Addr
	mov	edx, 0A24h		; SECONDARY token ring adapter port
	call	MSCAN_Test_Token_Addr
	ret

EndProc MSCAN_Exclude_Token_Ring


;******************************************************************************
;
;   MSCAN_Test_Token_Addr
;
;   DESCRIPTION:
;	Check for and exclude token ring adapter at specified I/O address
;
;   ENTRY:
;	EDX = Adapter I/O Address (PIO port) for setup read
;	EDI -> Device V86 pages array
;
;   EXIT:
;	Carry Clear if token ring adapter found here
;
;   USES:
;	All but SEGS, EBP, EDI
;
;==============================================================================

BeginProc MSCAN_Test_Token_Addr

	in	al, dx
	mov	esi, eax
	and	esi, 011111100b
	or	esi, 100000000b
	shl	esi, 11
	cmp	esi, 0A0000h		; Reasonable?
	jb	VN_TTA_Not_Token_Ring	; No, too low
	cmp	esi, 0EFFFFh		; Reasonable?
	ja	VN_TTA_Not_Token_Ring	; No, too high
    ;
    ; Make sure that the I/O we got wasn't just bus noise.  Read 5 more
    ;	times and make sure we read the same value consistantly.
    ;
	mov	ah, al
	mov	ecx, 5
VN_TTA_IO_Noise_Loop:
	IO_Delay
	in	al, dx
	cmp	al, ah
	jne	VN_TTA_Not_Token_Ring
	loopd	VN_TTA_IO_Noise_Loop
    ;
    ; OK.  We'll believe it's a token ring so far.  Make sure that the MMIO has
    ; not already been excluded.  If it has then we'll just punt.
    ;
	mov	eax, esi
	shr	eax, 12
	mov	ecx, 2
	call	MSCAN_Test_Page_Region
	jc	VN_TTA_Not_Token_Ring
    ;
    ; The 8K of what we think is the MMIO has not been claimed.  Now make sure
    ; that it really is a MMIO region.	This test will perform a checksum on
    ; the first 31h NIBBLES (silly, but true!) of the Adapter Identification
    ; Area.  This is from offset 1F00h - 1F60h in the MMIO.
    ;
	mov	edx, 1F00h
	xor	eax, eax
VN_TTA_Checksum_Loop:
	mov	ah, BYTE PTR [esi+edx]
	and	ah, 1111b
	add	al, ah
	add	edx, 2
	cmp	edx, 1F60h
	jbe	SHORT VN_TTA_Checksum_Loop
	and	al, 1111b
	jnz	VN_TTA_Not_Token_Ring
    ;
    ; The checksum worked!  Now we'll get the RAM Relocation Register (RRR)
    ; values.  The byte at offset 1E00h defines the page and the byte at
    ; 1E01h defines the size.
    ;
	mov	al, BYTE PTR [esi+1E00h]
	and	eax, 11111110b
	cmp	al, 0A0h			; Reasonable?
	jb	DEBFAR VN_TTA_Not_Token_Ring	; No, too low
	cmp	al, 0EFh			; Reasonable?
	ja	DEBFAR VN_TTA_Not_Token_Ring	; No, too high
	mov	cl, BYTE PTR [esi+1E01h]
	shr	ecx, 2			; Mask to size bits
	and	ecx, 11b		; Mask to size bits
    ;
    ; The size is encoded in two bits thusly:
    ;
    ;	00:  8k
    ;	01: 16k
    ;	10: 32k
    ;	11: 64k
    ;
    ; We convert this to a 4k page count by multiplying 2 * 2 to this power:
    ;
    ;	2 * 2^0 = 2 * 1 =  2 4k pages =  8k
    ;	2 * 2^1 = 2 * 2 =  4 4k pages = 16k
    ;	2 * 2^2 = 2 * 4 =  8 4k pages = 32k
    ;	2 * 2^3 = 2 * 8 = 16 4k pages = 64k
    ;
	mov	edx, 2
	shl	edx, cl
	mov	ecx, edx
    ;
    ; If the region is already claimed, punt.
    ;
	push	eax
	push	ecx
	call	MSCAN_Test_Page_Region
	pop	ecx
	pop	eax
IFDEF DEBUG
	jnc	short VNTTAD05
	debug_out "Very odd, MMIO reg not claimed, but shared RAM area is MSCAN_Test_Token_Addr"
VNTTAD05:
ENDIF
	jc	DEBFAR VN_TTA_Not_Token_Ring
    ;
    ; The memory is OK,  Not claimed, in a reasonable area.  We'll assume
    ; that this is a token ring adapter and exclude the two memory regions.
    ;
	Trace_Out "IBM Token Ring Adapter detected.  Excluding memory regions"
	Trace_Out "MMIO located at lin #ESI 8k. #CL pages of shared RAM located at page #AL"
	push	eax
	push	ecx

	VMMcall _Assign_Device_V86_Pages, <eax, ecx, 0, 0>
IFDEF DEBUG
	or	eax,eax
ENDIF
	pop	ecx
	pop	eax
IFDEF DEBUG
	jnz	short VNTTAD10
	debug_out "_Assign_Device_V86_Pages falied page #EAX len #ECX MSCAN_Test_Token_Addr"
VNTTAD10:
ENDIF

	GlobalPageToVMPPtr eax,edx

VN_TTA_Mark_Loop1:
IFDEF DEBUG
	testmem [eax.V86_Flags],(V86_EMMInUse+V86_XMSInUse+V86_MapperInUse)
	jz	short VNTTAD20
	debug_out "Token ring page is EMM/XMS/MAPPER in use MSCAN_Test_Token_Addr"
VNTTAD20:
ENDIF
;;;
;;; NOTE THAT WE DO NOT MARK THESE AS V86_V86Owned even though we just
;;;	Grabbed them. This is because these are actually EXCLUDED pages
;;;	from V86 MMGR consideration
;;;
	setflag [eax.V86_Flags],(V86_GlobalPg+V86_RAMPage)
	add	eax,SIZE VM_Page_Struc
	loop	VN_TTA_Mark_Loop1
	shr	esi, 12

	VMMcall _Assign_Device_V86_Pages, <esi, 2, 0, 0>
IFDEF DEBUG
	or	eax,eax
	jnz	short VNTTAD30
	debug_out "_Assign_Device_V86_Pages falied page #ESI len 02 for MMIO MSCAN_Test_Token_Addr"
VNTTAD30:
ENDIF

	GlobalPageToVMPPtr esi,edx

IFDEF DEBUG
	testmem [esi.V86_Flags],(V86_EMMInUse+V86_XMSInUse+V86_MapperInUse)
	jz	short VNTTAD40
	debug_out "First MMIO page is EMM/XMS/MAPPER in use MSCAN_Test_Token_Addr"
VNTTAD40:
ENDIF
	setflag [esi.V86_Flags],(V86_GlobalPg+V86_RAMPage)
	add	esi,SIZE VM_Page_Struc
IFDEF DEBUG
	testmem [esi.V86_Flags],(V86_EMMInUse+V86_XMSInUse+V86_MapperInUse)
	jz	short VNTTAD50
	debug_out "Second MMIO page is EMM/XMS/MAPPER in use MSCAN_Test_Token_Addr"
VNTTAD50:
ENDIF
	setflag [esi.V86_Flags],(V86_GlobalPg+V86_RAMPage)
	clc
VN_TTA_Done:
	ret

VN_TTA_Not_Token_Ring:
	stc
	jmp	short VN_TTA_Done

EndProc MSCAN_Test_Token_Addr


;******************************************************************************
;
;   MSCAN_Test_Page_Region
;
;   DESCRIPTION:
;	Test if these pages are already claimed in the global page owner
;	array.
;
;   ENTRY:
;	EDI -> Device V86 pages array
;	ECX is count of pages
;	EAX is start page number
;
;   EXIT:
;	Carry set at least some pages were claimed
;	Carry clear pages were not claimed
;
;   USES:
;	FLAGS, EAX, ECX
;
;==============================================================================

BeginProc MSCAN_Test_Page_Region

MSCAN_TPR_Loop:
	bt	DWORD PTR [edi], eax
	jc	SHORT MSCAN_TPR_Exit
	inc	eax
	loop	MSCAN_TPR_Loop
	clc
MSCAN_TPR_Exit:
	ret

EndProc MSCAN_Test_Page_Region

VxD_ICODE_ENDS

END
