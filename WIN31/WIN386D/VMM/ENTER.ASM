PAGE 58,132
;******************************************************************************
TITLE enter.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	enter.asm - initialize protected mode environment
;			    this module declares the entry point "StartWin386"
;			    which is jumped to from the loader
;
;   Version:	1.00
;
;   Date:	22-Jul-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   22-Jul-1988 RAP
;   21-Aug-1990 AC	 INT 30H gated directly to Transfer_Space_Fault
;
;==============================================================================

	.386p

;******************************************************************************
;		   P U B L I C	 D E C L A R A T I O N S
;******************************************************************************

	public	TSSstart
	public	IOPMstart
	public	Debug_Installed


;******************************************************************************
;			       I N C L U D E S
;******************************************************************************

	.XLIST
IFDEF	DBCS
	include	dbcs.inc
ENDIF	; DBCS
	include vmmsys.inc
	include debug.inc
	INCLUDE SYSINFO.INC
	INCLUDE OptTest.Inc
	.LIST

;******************************************************************************
;		   E X T E R N A L   R E F E R E N C E S
;******************************************************************************

VMM_CODE_SEG

Extrn	VMM_Init:near

VMM_CODE_ENDS


;******************************************************************************
;				  M A C R O S
;******************************************************************************

; IDT32_SETUP - for storing to necessary info for a 32-bit IDT entry
;		this entry must be "fixed up" by switching the high words
;		of the 1st and 2nd dwords.

IDT32_SETUP	MACRO	Proc_Name, Priv_Level
VMM_CODE_SEG
EXTRN	Proc_Name:NEAR
VMM_CODE_ENDS
		dd	OFFSET32 Proc_Name
		db	0
IFB <Priv_Level>
		db	D_386INT0
ELSE
		db	D_386INT0 OR (Priv_Level SHL 5)
ENDIF
		dw	VMM_CSEL
		ENDM



;******************************************************************************
;				   D A T A
;******************************************************************************

VMM_IDATA_SEG

PUBLIC initData

	ALIGN 4
initData    dd	    0		; initialization data ptr from loader

dt_linear   label   fword
	    dw	    ?
dt_base     dd	    ?

VMM_IDATA_ENDS


VMM_DATA_SEG

EXTRN Sys_Desc_PtrV86:DWORD
EXTRN SysDescCpyBuf:byte
EXTRN Sys_Equip_Flags:DWORD
EXTRN DOS_Version:WORD
EXTRN GMI_EBX:DWORD

PUBLIC V86_IDT

V86_IDT label	fword
	dw	idtlen - 1
	dd	OFFSET32 idt_start

PUBLIC loaderData

	ALIGN 4
loaderData  dd	    0		; init & exit data ptr from loader

PUBLIC IDT_Start
;
;   Interrupts 10h-3Fh are set to DPL 3 so they will be faster EXCEPT for
;   interrupts 20h and 22h which are used by the VMM.  20h is the dyna-link
;   and 22h is used by the debugger.
;

IDT_Start LABEL DWORD
	IDT32_Setup Trap_00
	IDT32_Setup Trap_01
	IDT32_Setup Trap_02
	IDT32_Setup Trap_03
	IDT32_Setup Trap_04
	IDT32_Setup Trap_05
	IDT32_Setup Trap_06
	IDT32_Setup Trap_07
	IDT32_Setup Trap_08
	IDT32_Setup Trap_09
	IDT32_Setup Trap_0A
	IDT32_Setup Trap_0B
	IDT32_Setup Trap_0C
	IDT32_Setup Trap_0D
	IDT32_Setup Trap_0E
	IDT32_Setup Trap_0F
	IDT32_Setup Trap_10, 3
	IDT32_Setup Trap_11, 3
	IDT32_Setup Trap_12, 3
	IDT32_Setup Trap_13, 3
	IDT32_Setup Trap_14, 3
	IDT32_Setup Trap_15, 3
	IDT32_Setup Trap_16, 3
	IDT32_Setup Trap_17, 3
	IDT32_Setup Trap_18, 3
	IDT32_Setup Trap_19, 3
	IDT32_Setup Trap_1A, 3
	IDT32_Setup Trap_1B, 3
	IDT32_Setup Trap_1C, 3
	IDT32_Setup Trap_1D, 3
	IDT32_Setup Trap_1E, 3
	IDT32_Setup Trap_1F, 3
	IDT32_Setup Trap_20
	IDT32_Setup Trap_21, 3
	IDT32_Setup Trap_22
	IDT32_Setup Trap_23, 3
	IDT32_Setup Trap_24, 3
	IDT32_Setup Trap_25, 3
	IDT32_Setup Trap_26, 3
	IDT32_Setup Trap_27, 3
	IDT32_Setup Trap_28, 3
	IDT32_Setup Trap_29, 3
	IDT32_Setup Trap_2A, 3
	IDT32_Setup Trap_2B, 3
	IDT32_Setup Trap_2C, 3
	IDT32_Setup Trap_2D, 3
	IDT32_Setup Trap_2E, 3
	IDT32_Setup Trap_2F, 3
	IDT32_Setup Transfer_Space_Fault, 3
	IDT32_Setup Trap_31, 3
	IDT32_Setup Trap_32, 3
	IDT32_Setup Trap_33, 3
	IDT32_Setup Trap_34, 3
	IDT32_Setup Trap_35, 3
	IDT32_Setup Trap_36, 3
	IDT32_Setup Trap_37, 3
	IDT32_Setup Trap_38, 3
	IDT32_Setup Trap_39, 3
	IDT32_Setup Trap_3A, 3
	IDT32_Setup Trap_3B, 3
	IDT32_Setup Trap_3C, 3
	IDT32_Setup Trap_3D, 3
	IDT32_Setup Trap_3E, 3
	IDT32_Setup Trap_3F, 3
	IDT32_Setup Trap_40
	IDT32_Setup Trap_41
	IDT32_Setup Trap_42, 3
	IDT32_Setup Trap_43
	IDT32_Setup Trap_44
	IDT32_Setup Trap_45
	IDT32_Setup Trap_46
	IDT32_Setup Trap_47
	IDT32_Setup Trap_48
	IDT32_Setup Trap_49
	IDT32_Setup Trap_4A
	IDT32_Setup Trap_4B
	IDT32_Setup Trap_4C
	IDT32_Setup Trap_4D
	IDT32_Setup Trap_4E
	IDT32_Setup Trap_4F
	IDT32_Setup Trap_50
	IDT32_Setup Trap_51
	IDT32_Setup Trap_52
	IDT32_Setup Trap_53
	IDT32_Setup Trap_54
	IDT32_Setup Trap_55
	IDT32_Setup Trap_56
	IDT32_Setup Trap_57
	IDT32_Setup Trap_58
	IDT32_Setup Trap_59
	IDT32_Setup Trap_5A
	IDT32_Setup Trap_5B
	IDT32_Setup Trap_5C
	IDT32_Setup Trap_5D
	IDT32_Setup Trap_5E
	IDT32_Setup Trap_5F

idtlen		equ	this byte - idt_start

IF2
    IF idtlen/8 NE Num_IDT_Entries
	%out ERROR: IDTLEN/8 must equal Num_IDT_Entries
	.ERR
    ENDIF
ENDIF

;
;   This is the VMM TSS
;
	ALIGN 10h
TSSstart	TSS386STRUC	<>
;
;   I/O Permission Map for Virtual Mode I/O trapping.
;   Initially, all ports are NOT trapped.
;
IOPMstart	label	byte
	db	2000h dup (0)
	db	0FFh			; last byte is all 1's

TSSLen	EQU	$-TSSstart



;
;   System VM's protected mode stack
;
IFDEF DEBUG
PUBLIC prot_stk
ENDIF

	ALIGN 4

	    db	    4096 DUP (?)
prot_stk    dd	    0

IFDEF DEBUG
	    dd	    1BADh
	    dd	    2BADh
	    dd	    3BADh
	    dd	    4BADh
	    dd	    5BADh
	    dd	    6BADh
	    dd	    7BADh
	    dd	    8BADh
ENDIF

PUBLIC Debug_Installed
Debug_Installed     db	    1	; TRUE => debugger is installed

IFDEF	DBCS
EXTRN	DBCS_Table:BYTE
ENDIF	; DBCS

VMM_DATA_ENDS



;******************************************************************************

VMM_ICODE_SEG

;******************************************************************************
;
;   Setup_IDT
;
;   DESCRIPTION:    Convert the static IDT into a real IDT, load the IDT
;		    register and call Deb386 to initialize, if this is a
;		    debugging version.
;
;		    The static table builds an entry as:
;		      IDTE_off_lo dw ?	  ; offset low
;		      IDTE_off_hi dw ?	  ; offset high
;		      IDTE_cnt	  db ?	  ; unused for trap/int gates
;		      IDTE_AR	  db ?	  ; access rights byte
;		      IDTE_sel	  dw ?	  ; selector
;		    but the processor requires:
;		      IDTE_off_lo dw ?	  ; offset low
;		      IDTE_sel	  dw ?	  ; selector
;		      IDTE_cnt	  db ?	  ; unused for trap/int gates
;		      IDTE_AR	  db ?	  ; access rights byte
;		      IDTE_off_hi dw ?	  ; offset high
;		    so this procedure just exchanges the IDTE_sel field with
;		    the IDTE_off_hi field, for each entry
;
;   ENTRY:
;
;   EXIT:
;
;   USES:	    eax, ecx, esi
;
;==============================================================================

BeginProc Setup_IDT
	push	esi
	mov	esi, OFFSET32 idt_start
	mov	ecx, Num_IDT_Entries
lp:
	mov	ax, [esi.IDTE_off_hi]	; xchg [esi.IDTE_off_hi], [esi.IDTE_sel]
	xchg	ax, [esi.IDTE_sel]
	mov	[esi.IDTE_off_hi], ax
	add	esi, 8			; next entry
	loop	lp
	mov	esi, [initData]
	push	edi
	mov	edi, OFFSET32 idt_start
	lidt	[V86_IDT]
	mov	eax, dword ptr [esi.initIDT]
	or	eax, eax		;Q: Deb386 installed
	jz	short No_Deb386
	xor	al, al
	call	fword ptr [esi.initIDT] ; call Deb386 to init its IDT entries
	mov	al, 1			; flag Debug_Installed as true
No_Deb386:
	mov	[Debug_Installed], al	; false = 0, true = 1
	lidt	[V86_IDT]
	pop	edi
	pop	esi
	ret
EndProc Setup_IDT


;******************************************************************************
;
;   StartWin386
;
;   DESCRIPTION:    handle initial setup if protected mode environment
;		    i.e. IDT, TSS, initialization calls, etc.
;
;   ENTRY:	    esi points to Init_Data  (this comes from the loader)
;		    edi points to Loader_Data (also from the loader)
;
;   EXIT:	    jumps to "EndInit" once all initialization has occurred
;
;   USES:
;
;==============================================================================

BeginProc StartWin386
	mov	ax, VMM_DSEL
	mov	ss, ax
	mov	esp, OFFSET32 prot_stk-Alt_Cli_Reg_Size
	mov	ds, ax
	mov	es, ax
	mov	fs, ax
	mov	gs, ax
	push	2 OR IOPL_Mask
	popfd				; initial flags

	mov	[initData], esi 	; save pointer from loader
	mov	[loaderData], edi	; save pointer from loader

IFDEF	DBCS
	push	esi
	push	edi

	lea	esi,[esi.IDBCS_Table]
	lea	edi,DBCS_Table
	cld
CpLp1:
	lodsw
	stosw
	or	ax,ax
	jnz	CpLp1

	pop	edi
	pop	esi
ENDIF	; DBCS
	call	Setup_IDT

;
;   Setup data copies of machine information for Get_Machine_Info service
;
	mov	eax, [esi.SysDescPtrVal]; get seg:off ptr
	or	eax, eax		;Q: nil ptr?
	jz	short null_desc 	;   Y:
	push	esi
	lea	esi,[esi.SysDescCpy]
	mov	edi,offset32 SysDescCpyBuf
	cld
	lodsw
	stosw
	movzx	ecx,ax
	cmp	ecx,MAX_PS2_SYS_DESC_LEN
	jbe	short CntOK
	debug_out "MAX_PS2_SYS_DESC_LEN too small, have #ECX bytes"
	mov	ecx,MAX_PS2_SYS_DESC_LEN
CntOK:
	cld
	rep	movsb
	pop	esi
	mov	eax, [esi.SysDescPtrVal]; get seg:off ptr
null_desc:
	mov	[Sys_Desc_PtrV86], eax
	mov	ecx, eax
	mov	eax, [esi.SysEquipFlags]
	mov	[Sys_Equip_Flags], eax
	movzx	eax, [esi.DOSversion]
	mov	[DOS_Version], ax
;
;  Note that the following is a ROM reference. A LIM/UMBulator may have
;   mapped over this region, but that is OK, we are now looking at the
;   real ROM, as opposed to the mapped over ROM, but both images had
;   BETTER contain the exact same thing at this particular address.
;
	movzx	eax, BYTE PTR ds:[0F000h*16+0FFFEh]
	mov	ah, [esi.OEMid]
	TestMem [esi.ExtraFlgs],Ldr_EF_80486
	jz	short GMINot_486
	or	eax,GMIF_80486
GMINot_486:
	cmp	al,0FEh
	je	short GMIIsXT
	cmp	al,0FFh
	je	short GMIIsXT
	cmp	al,0FBh
	jne	short GMINotXT
GMIIsXT:
	or	eax,GMIF_PCXT
GMINotXT:
	jecxz	short GMINotMCA
	TestMem [SysDescCpyBuf.SD_feature1], SF1_MicroChnPresent
	jz	short GMINotMCA
	or	eax,GMIF_MCA
GMINotMCA:
;
;  Note that the following is a ROM reference. A LIM/UMBulator may have
;   mapped over this region, but that is OK, we are now looking at the
;   real ROM, as opposed to the mapped over ROM, but both images had
;   BETTER contain the exact same thing at this particular address.
;
	cmp	DWORD PTR ds:[0F000h*16+0FFD9h],"ASIE"
	jne	short GMINotEISA
	or	eax,GMIF_EISA
GMINotEISA:
	mov	[GMI_EBX],eax
;
;   Set up a valid task descriptor and init the TSS register
;
	lea	eax, [esp-SIZE Client_Reg_Struc+Client_Alt_EIP]
	mov	[TSSstart.TSS386_ESP0], eax
	mov	[TSSstart.TSS386_SS0], ss

;
;   Set up the offset of the I/O Permission Map
;
	mov	[TSSstart.TSS386_IOPMBase], IOPMstart-TSSstart

	sgdt	[dt_linear]		; get linear address of GDT
	mov	esi, [dt_base]
	add	esi, TSS_DESC		; point to entry to change
	mov	eax, OFFSET32 TSSstart
	mov	bx, TSSLEN
	mov	[esi.LIMIT], bx 	; low word of limit
	mov	[esi.BASE_LOW], ax	; low word of base
	shr	eax, 16 		; isolate high word of base
	mov	[esi+BASE_HIGH], al	; low byte of high word
	mov	[esi+BASE_XHI], ah	; high byte of high word
	mov	ax, D_386TSS0		; ah = 0 = high limit (0) + Byte Granularity
					; al = control & type byte
	mov	[esi+RIGHTS], al
	mov	[esi+GD_LIM16], ah

	mov	ax, TSS_DESC
	ltr	ax			; load task register

;
;   Set up a valid Client stack
;
	xor	eax, eax
	lldt	ax			; mark LDT as invalid

	push	eax			; Alternate GS
	push	eax			; Alternate FS
	push	eax			; Alternate DS
	push	eax			; Alternate ES
	push	eax			; Alternate SS
	push	eax			; Alternate ESP
	push	eax			; Alternate EFlags
	push	eax			; Alternate CS
	push	eax			; Alternate EIP

	push	eax			; GS
	push	eax			; FS
	push	eax			; DS
	push	eax			; ES
	push	eax			; virtual mode SS
	push	eax			; virtual mode ESP

	push	VM_Mask OR IOPL_Mask	; EFlags high, VM bit
					; EFlags low, NT = 0, IOPL=3, CLI
	push	eax			; CS
	push	eax			; IP

	push	eax			; Fake error code
	push	eax			; Fake pushad frame
	push	eax
	push	eax
	push	eax
	push	eax
	push	eax
	push	eax
	push	eax
	mov	ebp, esp		; EBP -> Client trap frame

	sub	esp, Ring0_Stack_Reserve

	jmp	VMM_Init

EndProc StartWin386

VMM_ICODE_ENDS

END StartWin386
