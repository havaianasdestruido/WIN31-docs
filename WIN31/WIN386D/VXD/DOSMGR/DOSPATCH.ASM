page	58,132
;******************************************************************************
	title	DOSPATCH.ASM - DOS/BIOS patching and handling
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990, All Rights Reserved
;
;   Title:	DOSPATCH - DOS/BIOS patching
;
;		This module is responsible for Patching and Unpatching DOS
;		and handling the patches.  The DOS patches are used to insert
;		"yield" events in parts of DOS where ability to schedule
;		another task is normally not seen. This provides a better
;		switching and display update granularity. The other uses are
;		to trap some types of applications which are not compatible
;		with what WIN386 is doing with DOS, and to modify the
;		operation of DOS so that SHARE works between VMs like it
;		works between different workstations on a network.
;
;		DOS is patched by placing the ARPL byte in special areas of
;		DOS code. The ARPL instruction generates an illegal opcode
;		fault in Virtual Mode and the fault is routed to this code
;		via the protected mode illegal opcode fault handling.  When
;		an ARPL DOS patch fault is signalled, the patch handlers in
;		this module "emulate" the patched instruction and perform the
;		required operation for the patch.
;
;   Version:	3.00
;
;   Date:	8/25/88
;
;   Author:	ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REV		   DESCRIPTION
;   --------  ---  -------------------------------------------------------
;   03/03/87  ARR  Original
;   08/25/88  ARR  Mods for 3.00
;
;******************************************************************************
.lfcond 				; list false conditionals
.386p

	INCLUDE VMM.Inc
	INCLUDE opttest.inc
	INCLUDE Debug.Inc
	INCLUDE finst.Inc
	INCLUDE DMLocal.Inc
	INCLUDE int2fapi.inc

    ; DOS INCLUDE FILES

	INCLUDE Mult.Asm
	INCLUDE sf.asm


MAX_DPATCH_CNT		equ	23

.errnz	MAX_DPATCH_CNT GT 32

DOS_SRCH_LEN		equ	0D000h

;
; Definition of Bits in the enable patch flag DWORDs
;
Patch00 	equ	00000000000000000000000000000001b
Patch00Bit	equ	0
Patch01 	equ	00000000000000000000000000000010b
Patch01Bit	equ	1
Patch02 	equ	00000000000000000000000000000100b
Patch02Bit	equ	2
;;;;Patch03	    equ     00000000000000000000000000001000b
;;;;Patch03Bit	    equ     3
;;;;Patch04	    equ     00000000000000000000000000010000b
;;;;Patch04Bit	    equ     4
Patch05 	equ	00000000000000000000000000100000b
Patch05Bit	equ	5
;;;;Patch06	    equ     00000000000000000000000001000000b
;;;;Patch06Bit	    equ     6
Patch07 	equ	00000000000000000000000010000000b
Patch07Bit	equ	7
Patch08 	equ	00000000000000000000000100000000b
Patch08Bit	equ	8
Patch09 	equ	00000000000000000000001000000000b
Patch09Bit	equ	9
Patch10 	equ	00000000000000000000010000000000b
Patch10Bit	equ	10
Patch11 	equ	00000000000000000000100000000000b
Patch11Bit	equ	11
Patch12 	equ	00000000000000000001000000000000b
Patch12Bit	equ	12
Patch13 	equ	00000000000000000010000000000000b
Patch13Bit	equ	13
PatchCrit1	equ	00000000000000000100000000000000b
PatchCrit1Bit	equ	14
PatchCrit2	equ	00000000000000001000000000000000b
PatchCrit2Bit	equ	15
PatchCrit3	equ	00000000000000010000000000000000b
PatchCrit3Bit	equ	16
PatchCrit4	equ	00000000000000100000000000000000b
PatchCrit4Bit	equ	17
PatchCrit5	equ	00000000000001000000000000000000b
PatchCrit5Bit	equ	18
PatchCrit6	equ	00000000000010000000000000000000b
PatchCrit6Bit	equ	19
PatchCrit7	equ	00000000000100000000000000000000b
PatchCrit7Bit	equ	20
PatchCrit8	equ	00000000001000000000000000000000b
PatchCrit8Bit	equ	21
Patch7A 	equ	00000000010000000000000000000000b
Patch7ABit	equ	22


VxD_IDATA_SEG

Extrn	INT2fAPIUsed:word

ALIGN 4

DOS_Patch_EnableTab	label	dword
		dd	offset32 EnableNOPatch
		dd	offset32 EnableNOPatch	   ; 1 & 2 are gone
		dd	offset32 EnableNOPatch
		dd	offset32 EnableNOPatch	   ; 3 & 4 are gone
		dd	offset32 EnableNOPatch
		dd	offset32 EnableNOPatch	   ; 5 & 6 are gone
		dd	offset32 EnableNOPatch
		dd	offset32 EnableP7and8	   ; 7 & 8 are same patch
		dd	offset32 EnableNOPatch
		dd	offset32 EnableP9
		dd	offset32 EnableP101112	   ; 10 & 11 & 12 are one
		dd	offset32 EnableNOPatch
		dd	offset32 EnableNOPatch
		dd	offset32 EnableP13
		dd	offset32 EnableCritPtch    ; This has 8 patch locs
		dd	offset32 EnableNOPatch	   ; 2 Crit
		dd	offset32 EnableNOPatch	   ; 3 Crit
		dd	offset32 EnableNOPatch	   ; 4 Crit
		dd	offset32 EnableNOPatch	   ; 5 Crit
		dd	offset32 EnableNOPatch	   ; 6 Crit
		dd	offset32 EnableNOPatch	   ; 7 Crit
		dd	offset32 EnableNOPatch	   ; 8 Crit
		dd	offset32 EnableNOPatch	   ; 7A is part of 7 and 8

.erre (($ - DOS_Patch_EnableTab)/4) EQ MAX_DPATCH_CNT

;
; This is the offset inside DOS of the "crit patch table". This table
;   contains the offsets inside DOS of the locations which need to be
;   "patched" to enable the INT 2Ah critical section signals.
;
CritPatchTableOffset	dd	02C3h	; DOS 3.X offset of table

;
; This flag word determines which patches are enabled when WIN386 is started
;
	      public	DefPatchEnableFlags
DefPatchEnableFlags dd	PatchCrit1 + Patch07 + Patch09 + Patch10 + Patch13

;
; Instance structure for DOSP14 instance data
;
DOSP14_Inst InstDataStruc <,,,DOSP14INSTLEN,INDOS_Field>

;
; These patch offset tables are the "standard" ones we have. The NUL ones
;   are there so that field patches can be applied to DOSMGR.386.
;
	public	DOS_OFFSET_TAB
DOS_OFFSET_TAB	label	byte
	DOS_PATCH <4,0,05ECH,05EAH,0321H,033EH,0315H,0>
	DOS_PATCH <0,0,0,0,0,0,0,0>
	DOS_PATCH <0,0,0,0,0,0,0,0>
	dw	0		; Terminate tables

;
; This patch table is the one that gets filled in via AX=1607h INT 2Fh
;   (see FINDINST.ASM).
;
	public	INT2FSetPatch
INT2FSetPatch DOS_PATCH <0,0,0,0,0,0,0,0>

;
; This is the list of patches we want to ask DOS to install for us via
;   the INT 2F call out.
;
	public	DMDPAskList
DMDPAskList	dw	WPN_CRITSEC + WPN_USERID + WPN_RAWIO + WPN_TRPSTK + WPN_INSDSK

;
; The INT 2Ah critical section routines are "enabled" by replacing a RET
;     instruction with this byte.
;
Crit_Enable_Patch	db	050h	; PUSH AX instruction which replaces RET

;
; Seventh DOS patch - System call entry NOP out set of USER_ID
;
; Code in disp.asm, 1 location
;
;
;	mov [SaveDS],ds
;	mov [SaveBX],bx
;	mov bx,cs
;	mov ds,bx
;	inc [indos]
;	xor ax,ax
;	mov [USER_ID],AX	<- NOP out this instruction
;
; In order to get each VM running under WIN386 to have SHAREing behavior like
; different workstations running on the network, each VM needs to have a
; different value in USER_ID. We make this value the VMID since WIN386
; guarantees that VMIDs are unique. WIN386 2.X USED to put an ARRPL at
; this instruction and set USER_ID on each entry into DOS. It was
; discovered, however, that the fault overhead for faulting on each INT 21
; call was really slowing WIN386 down. To address this, what WIN386 3.X does
; is NOP this instruction, and set USER_ID to the correct value ONCE
; when VMs are first created. This change means we must also trap and
; prevent all other locations in DOS which SET USER_ID (see next patch).
;
DOSP7_ID	db	02Eh,08Ch,01Eh
DOSP7_SAVEDS	db	07Eh,05h		; mov [SaveDS],ds
		db	02Eh,089h,01Eh
DOSP7_SAVEBX	db	07Ch,05h		; mov [SaveBX],bx
		db	08Ch,0CBh		; mov bx,cs
		db	08Eh,0DBh		; mov ds,bx
		db	0FEh,006h
DOSP7_INDOS	db	0CFh,002h		; inc [indos]
		db	033h,0C0h		; xor ax,ax
DOSP7_ID_LEN	equ	$-DOSP7_ID
DOSP7PATCHLOC	db	0A3h,0EAh,002h		; mov [USER_ID],AX
DOSP7PATCHLEN	equ	$-DOSP7PATCHLOC

;
; Seventh DOS patch PART II DOS 3 - Code in server DOS call which sets USER_ID
;
; Code in srvcall.asm, 1 location
;
;
;	cmp	al,7
;	jb	SET_STUFF
;	cmp	al,9
;	JBE	NO_SET_ID
;   SET_STUFF:
;	mov	si,dx
;	mov	bx,[si.DPL_UID]
;	mov	[USER_ID],bx	   <- Crash VM if hit this and BX != 0
;				       if BX == 0, just skip instruction
;	mov	bx,[si.DPL_PID]
;
; See documentation on DOSP7. This is a location in server DOS call where
; USER_ID value is set. We must prevent this so that the staticly set USER_ID
; value (set to VMID when VMs are created) is not changed.
;
DOSP7A_ID	db	03Ch,007h		; cmp al,7
		db	072h,004h		; jb  xxx
		db	03Ch,009h		; cmp al,9
		db	076h,012h		; jbe yyy
		db	08Bh,0F2h		; mov si,dx
		db	08Bh,05Ch,012h		; mov bx,[si+12]
DOSP7APLOC	EQU	$-DOSP7A_ID
DOSP7APINSRT	db	036h,089h,01Eh
DOSP7A_USER_ID	db	0EAh,002h		; mov ss:[user_id],bx
DOSP7ASKIPLEN	EQU	$-DOSP7APINSRT
		db	08Bh,05Ch,014h		; mov bx,[si+14]
DOSP7A_ID_LEN	equ	$-DOSP7A_ID

;
; Seventh DOS patch PART II DOS 4 - Code in server DOS call which sets USER_ID
;
; Code in srvcall.asm, 1 location
;
;
;	cmp	al,7
;	jb	SET_STUFF
;	cmp	al,9
;	JBE	NO_SET_ID
;	cmp	al,11
;	jnz	SET_STUFF
;	mov	di, ????
;	push	ss
;	pop	es
;	call	????
;	mov	[si+0e],es
;	mov	[si+08],di
;	jmp	????
;
;   SET_STUFF:
;	mov	si,dx
;	mov	bx,[si.DPL_UID]
;	mov	[USER_ID],bx	   <- Crash VM if hit this and BX != 0
;				       if BX == 0, just skip instruction
;	mov	bx,[si.DPL_PID]
;
; Same patch as DOSP7A, but for DOS 4, the code changed a little on DOS 4.
;
DOSP7A4_ID	db	03Ch,007h		; cmp  al,7
		db	072h,019h		; jb   xxx
		db	03Ch,009h		; cmp  al,9
		db	076h,027h		; jbe  yyy
		db	03Ch,00Bh		; cmp  al,11
		db	075h,011h		; jnz  xxx
DOSP7A4_ID_LEN	equ	$-DOSP7A4_ID
		db	0BFh,0FEh,010h		; mov  di,????
		db	016h			; push ss
		db	007h			; pop  es
		db	0E8h,084h,0A1h		; call ????
		db	08Ch,044h,00Eh		; mov  [si+0E],es
		db	089h,07Ch,008h		; mov  [si+08],di
		db	0E9h,09Dh,0A2h		; jmp  ????
		db	08Bh,0F2h		; mov  si,dx
		db	08Bh,05Ch,012h		; mov  bx,[si+12]
DOSP7A4PLOC	EQU	$-DOSP7A4_ID
DOSP7A4PINSRT	db	036h,089h,01Eh
DOSP7A4_USER_ID db	0EAh,002h		; mov  ss:[user_id],bx
DOSP7A4SKIPLEN	EQU	$-DOSP7A4PINSRT
		db	08Bh,05Ch,014h		; mov  bx,[si+14]
.erre DOSP7A4SKIPLEN EQ DOSP7ASKIPLEN

;
; Eighth DOS patch - OWNER check in handle calls. For share, need to NOP test
;
; Code in handle.asm, 1 location in routine CheckOwner
;
;
;
;	push	ax
;	mov	ax,ss:[USER_ID]     <- patch to XOR AX,AX to set zero
;	cmp	ax,es:[di.sf_UID]   <- NOP
;	pop	ax
;	jz	????
;
; The DOS normally does not allow a USER_ID which is different from the
; USER_ID that opened a file, to access the file using that same SFT.
; The problem for WIN386 with this is that the SFTs for STDIN, STDOUT,
; STDERR, STDAUX, and STDPRN are shared by ALL VMs through the inheritence
; across EXEC. Since each VM has a different USER_ID (see above patches)
; WIN386 needs to NOP out this test so that these SFTs can be shared across
; all VMs. The only alternative would be to re-open CON AUX and PRN and
; reset STDIN, STDOUT, STDERR, STDAUX, and STDPRN when VMs are created
; (YUCKKKK).
;
DOSP8_ID	db	050h			; push ax
		db	036h,0A1h
DOSP8_USER_ID	db	0EAh,002h		; mov  ax,ss:[USER_ID]
		db	026h,03Bh,045h		; cmp  ax,es:[di+2F]
DOSP8_ID_LEN	equ	$-DOSP8_ID
;;		db	02Fh,058h		; pop  ax


;
; 10th, 11th, 12th DOS patch - System call 3Fh (Read) in raw mode
;
;   Take RAW read to STDIN SFT and turn it into a polling loop doing
;   a yeild when a character is not ready to be read.
;
; Code in disk.asm, 3 locations
;
;   DVRDRAW:
;	    PUSH    ES
;	    POP     DS
;   ReadRawRetry:				<- Patch 10
;	    MOV     BX,DI
;	    XOR     AX,AX			<- Reenter #2
;	    MOV     DX,AX
;	    call    SETREAD
;	    PUSH    DS				<- Reenter #1
;	    LDS     SI,[THISSFT]
;	    call    DEVIOCALL
;	    MOV     DX,DI
;	    MOV     AH,86H
;	    MOV     DI,[DEVCALL.REQSTAT]
;	    TEST    DI,STERR
;	    JZ	    CRDROK
;	    call    CHARHARD
;	    MOV     DI,DX
;	    OR	    AL,AL
;	    JZ	    CRDROK
;	    CMP     AL,3
;	    JZ	    CRDFERR
;	    POP     DS
;	    JMP     ReadRawRetry
;
;   CRDFERR:
;	    POP     DI				<- Patch 11
;   DEVIOFERR:
;	    LES     DI,[THISSFT]
;	    jmp     SET_ACC_ERR_DS
;
;   CRDROK:
;	    POP     DI				<- Patch 12
;	    MOV     DI,DX
;	    ADD     DI,[CALLSCNT]
;	    JMP     SHORT ENDRDDEVJ3
;
; RAW mode read is normally a BLOCKING operation in DOS. This is nasty for
; WIN386 scheduling. There are several editors (VI) that read everything
; using raw mode reads to CON. It is bad that such an operation shuts down
; sceduling because we go down into CritDev inside the BIOS and stay there
; till the read is satisfied. In order to modify this behavior we change
; RAW mode read on CON SFTs to a polling loop, this allows WIN386 to "yield"
; when chars are not available to satisfy the read. NOTE that this change
; is specific to CON SFTs. Some printer drivers use RAW mode read to read
; big buckets of stuff quickly, if we slow this down you can get "data lost"
; errors.
;
DOSP10_ID		db	006H,01FH
DOSP10_LOC_OFFSET	equ	$-DOSP10_ID
DOSP10_LOC		db	08BH,0DFH
DOSP10_REENT2_OFFSET	equ	$-DOSP10_LOC
			db	033H,0C0H,08BH,0D0H,0E8H
DOSP10_ID_LEN		equ	$-DOSP10_ID
			db	0DFH,00EH
DOSP10_REENT1_OFFSET	equ	$-DOSP10_LOC
			db	01EH,036H,0C5H,036H,036H,005H,0E8H,0AFH,00EH
			db	08BH,0D7H,0B4H,086H,036H,08BH,03EH
DOSP10_PACKVAL_OFFSET	equ	$-DOSP10_ID
			db	009H,003H
			db	0F7H,0C7H,000H,080H,074H,019H,0E8H,047H,017H
			db	08BH,0FAH,00AH,0C0H,074H,010H,03CH,003H,074H,003H
			db	01FH,0EBH,0CFH
DOSP11_LOC_OFFSET	equ	$-DOSP10_ID
			db	05FH
DOSP11_REENT_OFFSET	equ	$-DOSP10_LOC
			db	036H,0C4H,03EH,036H,005H,0E9H,0A1H,004H

DOSP12_LOC_OFFSET	equ	$-DOSP10_ID
;;			db	05FH,08BH,0FAH


;
; 13th DOS patch - Actually a SYSINIT patch. Patches the stack fault code
;		which prints the fatal stack fault error on DOS >= 3.20.
;
;	    Since this error crashes the system. We will emulate the
;	    error message and bring the system down.
;
;
;	l0: lodsb		<- Exit system here
;	    cmp al, '$'
;	    je l1
;	    mov bl, 7
;	    mov ah, 0Eh
;	    int 10h
;	    jmp l0
;	l1: jmp $
;
;
;
DOSP13_ID	db	0ACh			; l0: lodsb
		db	03Ch,024h		;     cmp al, '$'
		db	074h,008h		;     je l1
		db	0B3h,007h		;     mov bl, 7
		db	0B4h,00Eh		;     mov ah, 0Eh
		db	0CDh,010h		;     int 10h
		db	0EBh,0F3h		;     jmp l0
		db	0EBh,0FEh		; l1: jmp $
DOSP13_ID_LEN	equ	$-DOSP13_ID

;
; 14th DOS patch - THIS IS NOT A PATCH.
;
;	THIS IS USED TO FIND A CHUNK OF INSTANCE DATA. This data is in
;	the DOS table segment and is associated with the EXEC system call.
;	WIN386 2.X did not need to instance this data because it was
;	protected by SET INDOS, but 3.0 uses critical sections and this data
;	is not protected by a critical section. This data is not in the
;	DOS "swap area" because only the foreground task is allowed to do
;	EXEC calls on PCLAN servers. The data is exec_init_SP through
;	exec_rle_table (34 bytes).
;
;	MODULE EXEC.ASM
;
;	les	di,[exec_init_SP]  <- Want this OFFSET
;	mov	ax,es
;	cli
;	mov	[indos],0
;	mov	ss,ax
;	mov	sp,di
;	sti
;	push	ds
;	push	si
;	mov	es,ax
;	mov	ds,ax
;	mov	ax,bx
;  procedure exec_long_ret,FAR
;	ret
;  EndProc   exec_long_ret
;
;
DOSP14INSTLEN	EQU	34			; Instance data is 34 bytes long

;;	      db      036h,0C4h,03Eh		    ; LES   DI,SS:[....]
DOSP14DOFF  LABEL   WORD
	    db	    0CAh,013h			  ; DATA OFFSET WE WANT
	    db	    08Ch,0C0h			  ; mov   ax,es
	    db	    0FAh			  ; cli
	    db	    036h,0C6h,0D6h,0CFh,002h,000h ; mov   [indos],0
	    db	    08Eh,0D0h			  ; mov   ss,ax
	    db	    08Bh,0E7h			  ; mov   sp,di
DOSP14DLEN  EQU $-DOSP14DOFF
DOSP14_ID   db	    0FBh			  ; sti
	    db	    01Eh			  ; push  ds
	    db	    056h			  ; push  si
	    db	    08Eh,0C2h			  ; mov   es,dx
	    db	    08Eh,0DAh			  ; mov   ds,dx
DOSP14_ID_LEN	equ	$-DOSP14_ID
;;	    db	    08Bh,0C3h			  ; mov   ax,bx
;;	    db	    0CBh			  ; retf

;
; 9th BIOS patch - Patches code which prints
;		"insert disk for drive x:, strike any key when ready"
;
;	    Sets focus to current VM so user can see the message.
;	    Without this the message could occur in a background VM whose
;	    screen is not visible and is not hooked up to the keyboard.
;	    The system would "hang" and the USER would have no idea why
;	    and couldn't respond to the message by typing a key anyway.
;	    NOTE this message occurs while DOS is in CritDev, so we
;	    would not be able to ever switch to this VM either.
;
;	DOS 3.1 		DOS 3.2
;
;	call	????		call	????
;	call	????		call	????
;	xor	ax,ax		xor	ah,ah	<- Set focus
;	int	16		int	16
;				pop	bx
;
;
;
BIOSP9_SKIP_LEN equ	2			; Jmp over XOR


BIOS31P9_ID	db	033h,0C0h		; xor ax,ax
		db	0CDh,016h		; int 16
BIOS31P9_ID_LEN equ	$-BIOS31P9_ID		;

BIOS32P9_ID	db	032h,0E4h		; xor ah,ah
		db	0CDh,016h		; int 16
		db	05Bh			; pop bx
BIOS32P9_ID_LEN equ	$-BIOS32P9_ID


VxD_IDATA_ENDS


VxD_DATA_SEG

IFDEF DEBUG
Extrn	DM_D_QFlag:byte
ENDIF
Extrn	DOS_Start_Lin:dword
Extrn	DOS_Start_Segment:dword
Extrn	StkTblAdrs:dword
Extrn	StkTblSeg:dword
Extrn	Major_DOS_Version:byte
Extrn	Minor_DOS_Version:byte
Extrn	DOS_OEM_Number:byte
Extrn	DOS_BIOS_OEM:byte
Extrn	DM_CB_Offset:dword
Extrn	Unsupported_DOS_Err:byte
Extrn	DP13_Msg:byte
Extrn	DOSMGR_ROMDOSStartPage:dword
Extrn	INT2fDOSPatchList:dword
Extrn	INT2fDidDOSPatch:byte
Extrn	HiDOSUMB_Head_Lin:dword
Extrn	DOSMGR_DDB:byte

ALIGN 4

PatchEnableFlags	dd	0

	public USER_ID_Laddr
USER_ID_Laddr		dd	0

;
;  Info on patches
;
DOS_Patch_Addr		dd	MAX_DPATCH_CNT DUP (-1) ; linear addr of patch
							;  or CS:IP of patch
DOS_Patch_SaveBytes	dd	MAX_DPATCH_CNT DUP (0)	; original byte(s) patched
DOS_Patch_SaveCnt	dd	MAX_DPATCH_CNT DUP (0)	; count of bytes patched
							; at location

DOS_Patch_HandlerTab	label	dword
		dd	-1			  ; 0 is ignored
		dd	-1			  ; 1 & 2 are ignored
		dd	-1
		dd	-1			  ; 3 & 4 are ignored
		dd	-1
		dd	-1			  ; 5 is ignored
		dd	-1			  ; 6 is ignored
		dd	0			  ; 7 is a value patch
		dd	0			  ; 8 is a value patch
		dd	offset32 DP9_Handler
		dd	offset32 DP10_Handler
		dd	offset32 DP11_Handler
		dd	offset32 DP12_Handler
		dd	offset32 DP13_Handler
		dd	0			  ; Crit patch has 8 value locs
		dd	0
		dd	0
		dd	0
		dd	0
		dd	0
		dd	0
		dd	0
		dd	offset32 DP7A_Handler

.erre (($ - DOS_Patch_HandlerTab)/4) EQ MAX_DPATCH_CNT

DOS_Patch_DisableTab	 label	 dword
		dd	offset32 DisableNOPatch
		dd	offset32 DisableNOPatch    ; 1 & 2 are gone
		dd	offset32 DisableNOPatch
		dd	offset32 DisableNOPatch    ; 3 & 4 are gone
		dd	offset32 DisableNOPatch
		dd	offset32 DisableNOPatch    ; 5 & 6 are gone
		dd	offset32 DisableNOPatch
		dd	offset32 DisableP7and8	   ; 7 & 7A & 8 are same patch
		dd	offset32 DisableNOPatch
		dd	offset32 DisableP9
		dd	offset32 DisableP101112    ; 10 & 11 & 12 are one
		dd	offset32 DisableNOPatch
		dd	offset32 DisableNOPatch
		dd	offset32 DisableP13
		dd	offset32 DisableCritPtch   ; This has 8 patch locs
		dd	offset32 DisableNOPatch    ; 2 Crit
		dd	offset32 DisableNOPatch    ; 3 Crit
		dd	offset32 DisableNOPatch    ; 4 Crit
		dd	offset32 DisableNOPatch    ; 5 Crit
		dd	offset32 DisableNOPatch    ; 6 Crit
		dd	offset32 DisableNOPatch    ; 7 Crit
		dd	offset32 DisableNOPatch    ; 8 Crit
		dd	offset32 DisableNOPatch    ; 7A is part of 7 and 8

.erre (($ - DOS_Patch_DisableTab)/4) EQ MAX_DPATCH_CNT


DOS_IO_Packet_Addr	dd	0			; DOS address of value
							; We are interested in
							; for 10,11,12 patches
DOSP10PatchAddrCSIP	dd	?

VxD_DATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;    Init_Patch
;
;    DESCRIPTION:
;	patch DOS and set up initial state info for handling DOS patches.
;
;
;    ENTRY:
;	None
;
;    EXIT:
;	None
;
;    USES:
;	All but SEGS,EBP
;
;******************************************************************************
BeginProc Init_Patch,PUBLIC

    ;
    ; modify patch strings based on DOS version if appropriate
    ;
	mov	esi,offset32 INT2FSetPatch	; Got table from AX=1607h
	cmp	[esi.DOSVER_Maj],0		;     INT 2Fh?
	jnz	short SetPatch			;   YES, use that table
	mov	esi,offset32 DOS_OFFSET_TAB	;   NO, Check STD tables
	mov	ah,[Minor_DOS_Version]
	mov	al,[Major_DOS_Version]
Look_Patch:
	cmp	ax,word ptr [esi.DOSVER_Maj]
	jnz	short Next_Patch
SetPatch:
	mov	ax,[esi.DOS_SAVEDS]
	mov	word ptr DOSP7_SAVEDS,ax
	mov	ax,[esi.DOS_SAVEBX]
	mov	word ptr DOSP7_SAVEBX,ax
	mov	ax,[esi.DOS_INDOS]
	mov	word ptr DOSP7_INDOS,ax
	mov	ax,[esi.DOS_USER_ID]
	mov	word ptr DOSP8_USER_ID,ax
	mov	word ptr DOSP7A_USER_ID,ax
	mov	word ptr DOSP7A4_USER_ID,ax
	movzx	eax,[esi.DOS_CRITPATCH]
	mov	[CritPatchTableOffset],eax
	cmp	[Major_DOS_Version],5
	jb	short IPSetPatch
	movzx	eax,[esi.DOS_UMB_HEAD]
	mov	[HiDOSUMB_Head_Lin],eax
	jmp	short IPSetPatch

Next_Patch:
	cmp	word ptr [esi.DOSVER_Maj],0	; End of table?
	jz	short IPSetPatch		; Yes, no modification
	add	esi,SIZE DOS_PATCH
	jmp	short Look_Patch

IPSetPatch:
    ;
    ; Set UMB_Head linear address for Hi DOS management
    ;
	mov	eax,[HiDOSUMB_Head_Lin]
	or	eax,eax
	jz	short NoHiDOS
	add	eax, [DOS_Start_Lin]		; convert to laddr
	mov	[HiDOSUMB_Head_Lin],eax
NoHiDOS:
    ;
    ; Set USER_ID linear address for VM creation
    ;
	movzx	eax,word ptr DOSP8_USER_ID
	add	eax, [DOS_Start_Lin]		; convert to laddr
	mov	[USER_ID_Laddr],eax
    ;
    ; If DOS has already done patches, turn them off
    ;
	cmp	[INT2fDidDOSPatch],0
	je	short NoDOSPatches
	testmem [INT2fDOSPatchList],WPN_CRITSEC
	jz	short NoTrunoffCrit
	clrflag [DefPatchEnableFlags],PatchCrit1
NoTrunoffCrit:
	testmem [INT2fDOSPatchList],WPN_TRPSTK
	jz	short NoTrunoff13
	clrflag [DefPatchEnableFlags],Patch13
NoTrunoff13:
	testmem [INT2fDOSPatchList],WPN_INSDSK
	jz	short NoTrunoff9
	clrflag [DefPatchEnableFlags],Patch09
NoTrunoff9:
	testmem [INT2fDOSPatchList],WPN_USERID
	jz	short NoTrunoff7
	clrflag [DefPatchEnableFlags],Patch07
NoTrunoff7:
	testmem [INT2fDOSPatchList],WPN_RAWIO
	jz	short NoTrunoff10
	clrflag [DefPatchEnableFlags],Patch10
NoTrunoff10:
NoDOSPatches:
    ;
    ; If this is ROMDOS turn off most patches
    ;
	cmp	[DOSMGR_ROMDOSStartPage],0
	je	short NormPatches
	clrflag [DefPatchEnableFlags],(Patch07+Patch09+Patch10+Patch13)
NormPatches:
    ;
    ; DO NOT do the EXEC instance data search if this is ROMDOS, or instance
    ;	data was IDed on INT 2F
    ;
	cmp	[DOSMGR_ROMDOSStartPage],0  ; If ROMDOS
	jne	DEBFAR DP14ROMDOS	    ;	then skip this.
	cmp	[INT2fAPIUsed],0	    ; If IDed via new 1605 INT 2F,
	jnz	DEBFAR DP14ROMDOS	    ;	then skip this.
DP14NotROMDOS:
    ;
    ; Set Instance data speced via 14th dos patch
    ;
	mov	esi,offset32 DOSP14_ID
	mov	edx, DOSP14_ID_LEN
	call	Srch_DOSID		;Q: ID found ?
IFDEF DEBUG
	jnc	short DOSP14OK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short DOSP14OKa
	Debug_Out "DOS Patch 14, EXEC instance data search failure"
DOSP14OKa:
	popfd
DOSP14OK:
ENDIF
	jc	short IP_error

	sub	esi, DOSP14DLEN 	; Back up to offset of data loc
	Begin_Touch_1st_Meg
	movzx	eax, word ptr [esi]	; Get start offset
	End_Touch_1st_Meg
	add	eax, [DOS_Start_Lin]	; convert to laddr

	mov	[DOSP14_Inst.InstLinAddr], eax
	VMMCall _AddInstanceItem, <<offset32 DOSP14_Inst>, 0>
	or	eax,eax
IFDEF DEBUG
	jnz	short DDI20
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short DDI20a
	debug_out "Could not instance EXEC data Init_Patch"
DDI20a:
	popfd
DDI20:
ENDIF
	jz	short IP_error
	jmp	short DoDefPatches

DP14ROMDOS:
    ;
    ; ROMDOS identifies its own data so the EXEC data on ROMDOS is DOS's problem.
    ;
DoDefPatches:
    ;
    ; Turn on the default specified patches
    ;
	xor	eax,eax
	mov	ecx,MAX_DPATCH_CNT
InitPatchs:
	push	eax
	push	ecx
	bt	[DefPatchEnableFlags],eax
	jnc	short SkipPatch
	call	[DOS_Patch_EnableTab][eax*4]
SkipPatch:
	pop	ecx
	pop	eax
	inc	eax
	loop	InitPatchs
	ret

IP_error:
IFDEF DEBUG
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short XYZSkp
	debug_out "Error unsupported DOS INIT PATCH"
XYZSkp:
ENDIF
	FATAL_ERROR <offset32 Unsupported_DOS_Err>

EndProc Init_Patch


;**
;
; EnableNOPatch - EnableP7and8 - EnableP9 - EnableP101112 - EnableP13
;	EnableCritPtch
;
; DESCRIPTION:
;	Patch enable routines for the various patches that need code
;
; ENTRY:
;	EAX is patch #
;
; EXIT:
;	Patch Enabled or Fatal_Error jump to IP_Error
;
; USES:
;	All but segs and EBP
;

BeginProc EnableNOPatch

	trace_out "EnableNOPatch patch #eax"

	ret

EndProc EnableNOPatch


BeginProc EnableP7and8

;
; init seventh patch (For Share and SFT busy reclaiming prevention)
;
    ;
    ; search for ID string
    ;
	mov	esi,offset32 DOSP7_ID
	mov	edx,DOSP7_ID_LEN
	call	Srch_DOSID		;Q: ID found ?
IFDEF DEBUG					; DEBUGGING CODE
	jnc	short DOSP7OK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short DOSP7OKa
	Debug_Out "DOS Patch 7,SHARE DOS dispatch, failure"
DOSP7OKa:
	popfd
DOSP7OK:
ENDIF
	jc	IP_error		;  N: report error
					;  Y: ESI -> begin of ID string
    ;
    ;  do patch and set up table entry
    ;
	add	esi,DOSP7_ID_LEN	; ESI -> first byte of mov [user_id],ax
	mov	ebx, 090909090h 	; NOPs
	mov	ecx, DOSP7PATCHLEN	; Patch this many bytes
	mov	eax,Patch07Bit
	call	Install_DOS_Patch

	cmp	[Major_DOS_Version],4
	jnz	short DOS3_P7A
DOS4_P7A:
	mov	esi,offset32 DOSP7A4_ID
	mov	edx,DOSP7A4_ID_LEN
	call	Srch_DOSID		;Q: ID found ?
IFDEF DEBUG					; DEBUGGING CODE
	jnc	short DOSP7A4OK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short DOSP7A4OKa
	Debug_Out "DOS Patch 7A, SDC USER_ID Patch, failure"
DOSP7A4OKa:
	popfd
DOSP7A4OK:
ENDIF
	jc	IP_error		;  N: report error

	add	esi,DOSP7A4PLOC 	; ESI -> instruction to patch
	mov	ebx,[DOS_Start_Segment]
	shl	ebx,4
	sub	esi,ebx 		; esi is DOS offset in low 16 bits
	shl	ebx,12			; ebx now seg in high 16 bits
	or	esi,ebx
	mov	eax,Patch7ABit
	call	Install_DOS_Patch
	jmp	short DODOSP8

DOS3_P7A:
	mov	esi,offset32 DOSP7A_ID
	mov	edx,DOSP7A_ID_LEN
	call	Srch_DOSID		;Q: ID found ?
IFDEF DEBUG					; DEBUGGING CODE
	jnc	short DOSP7AOK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short DOSP7AOKa
	Debug_Out "DOS Patch 7A, SDC USER_ID Patch, failure"
DOSP7AOKa:
	popfd
DOSP7AOK:
ENDIF
	jc	IP_error		;  N: report error

	add	esi,DOSP7APLOC		; ESI -> instruction to patch
	mov	ebx,[DOS_Start_Segment]
	shl	ebx,4
	sub	esi,ebx 		; esi is DOS offset in low 16 bits
	shl	ebx,12			; ebx now seg in high 16 bits
	or	esi,ebx
	mov	eax,Patch7ABit
	call	Install_DOS_Patch

;
; init eighth patch (For Share)
;
; (Note: this patch disallows WIN386 from running as a server station)
;
    ;
    ; search for ID string
    ;
DODOSP8:
	mov	esi,offset32 DOSP8_ID
	mov	edx, DOSP8_ID_LEN
	call	Srch_DOSID		;Q: ID found ?
IFDEF DEBUG					; DEBUGGING CODE
	jnc	short DOSP8OK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short DOSP8OKa
	Debug_Out "DOS Patch 8,SHARE SFT owner, failure"
DOSP8OKa:
	popfd
DOSP8OK:
ENDIF
	jc	IP_error		;  N: report error
					;  Y: ESI -> begin of ID string
    ;
    ;  do patch and save old values
    ;

	add	esi,(DOSP8_ID_LEN-3)	; ESI -> first byte of dword
	mov	ebx, 09090c031h 	; opcodes for XOR ax,ax/NOP/NOP
	mov	ecx,4			; Patch 4 bytes
	mov	eax,Patch08Bit
	call	Install_DOS_Patch

P7and8Done:
	ret

EndProc EnableP7and8


BeginProc EnableP9
;
; init ninth patch (For Disk Swap)
;
;   Search for ID string
;
; NOTE: That failure to find this patch is NOT fatal!
;
	mov	esi,offset32 BIOS32P9_ID
	mov	edx, BIOS32P9_ID_LEN
	cmp	[Major_DOS_Version], 3	; Q: Running 3.1?
	jne	short SrchID9		;  N:Use general search string
	cmp	[Minor_DOS_Version], 10 ; Q: Running 3.1?
	jne	short SrchID9		;  N:Use general search string
	cmp	[DOS_BIOS_OEM],DBO_CompaqDosBios ;  Y:Q: Compaq 3.1?
	jne	short SrchID9		;     N: Use general search string
	mov	esi,offset32 BIOS31P9_ID   ;	 Y: Use special search string
	mov	edx, BIOS31P9_ID_LEN
SrchID9:
	mov	ecx,[DOS_Start_Lin]	; begining of DOS
	mov	edi,700h		; begining of BIOS (Equate??!!)
	sub	ecx,edi 		; search this many bytes
	call	Srch_ID 		; Q: ID found ?
IFDEF DEBUG
	jnc	short BIO32POK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short BIO32POKa
	Debug_Out "WARNING! BIOS Patch, Disk swap, failure" ; N: Send out msg
BIO32POKa:
	popfd
BIO32POK:
ENDIF
	jc	short P9Done		;  N: Ignore this patch
					;  Y: ESI -> begin of ID string
;   Do patch and set up table entry
	mov	ebx,70h 		; SEG of BIOS (Equate??!!)
	shl	ebx,4
	sub	esi,ebx 		; esi is DOS offset in low 16 bits
	shl	ebx,12			; ebx now seg in high 16 bits
	or	esi,ebx
	mov	eax,Patch09Bit
	call	Install_DOS_Patch
P9Done:
	ret

EndProc EnableP9


BeginProc EnableP101112
;
; init 10th 11th 12th DOS patch for RAW mode read
;
;
    ;
    ; search for ID string
    ;
	mov	esi,offset32 DOSP10_ID
	mov	edx, DOSP10_ID_LEN
	call	Srch_DOSID		;Q: ID found ?
IFDEF DEBUG					; DEBUGGING CODE
	jnc	short DOSP10OK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short DOSP10OKa
	Debug_Out "DOS Patch 10,CON raw rd, failure"
DOSP10OKa:
	popfd
DOSP10OK:
ENDIF
	jc	IP_error		;  N: report error

    ;
    ; Set patches
    ;
	push	esi
	add	esi,DOSP10_LOC_OFFSET
	mov	ebx,[DOS_Start_Segment]
	shl	ebx,4
	sub	esi,ebx 		; esi is DOS offset in low 16 bits
	shl	ebx,12			; ebx now seg in high 16 bits
	or	esi,ebx
	mov	[DOSP10PatchAddrCSIP],esi
	mov	eax,Patch10Bit
	call	Install_DOS_Patch
	pop	esi
	push	esi
	add	esi,DOSP11_LOC_OFFSET
	mov	ebx,[DOS_Start_Segment]
	shl	ebx,4
	sub	esi,ebx 		; esi is DOS offset in low 16 bits
	shl	ebx,12			; ebx now seg in high 16 bits
	or	esi,ebx
	mov	eax,Patch11Bit
	call	Install_DOS_Patch
	pop	esi
	push	esi
	add	esi,DOSP12_LOC_OFFSET
	mov	ebx,[DOS_Start_Segment]
	shl	ebx,4
	sub	esi,ebx 		; esi is DOS offset in low 16 bits
	shl	ebx,12			; ebx now seg in high 16 bits
	or	esi,ebx
	mov	eax,Patch12Bit
	call	Install_DOS_Patch
	pop	esi
    ;
    ; Suck out value we want
    ;
	Begin_Touch_1st_Meg
	movzx	eax,word ptr [esi+DOSP10_PACKVAL_OFFSET]
	End_Touch_1st_Meg
	mov	[DOS_IO_Packet_Addr],eax
	ret

EndProc EnableP101112


BeginProc EnableP13
;
; init thirteenth patch (For Stack fault)
;
; NOTE: That failure to find this patch is NOT fatal!
;
SrchID13:
	mov	esi,offset32 DOSP13_ID	; search for ID string
	mov	edx,DOSP13_ID_LEN
	mov	edi, [StkTblAdrs]	; begining of DOS Stack area
	or	edi, edi
	jz	short DOSP13done
	mov	ecx, 6*1024		; search for 8k
	call	Srch_ID 		; Q: ID found?
IFDEF DEBUG					; DEBUGGING CODE
	jnc	short DOSP13OK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short DOSP13OKa
	Debug_Out "BIOS Patch,Stack fault, failure"
DOSP13OKa:
	popfd
DOSP13OK:
ENDIF
	jc	short DOSP13done	;  N: not fatal
	add	esi,(DOSP13_ID_LEN-2)	; ESI -> first byte of JMP 0
	mov	ebx,[StkTblSeg] 	; SEG of Stacks
	shl	ebx,4
	sub	esi,ebx 		; esi is DOS offset in low 16 bits
	shl	ebx,12			; ebx now seg in high 16 bits
	or	esi,ebx
	mov	eax,Patch13Bit
	call	Install_DOS_Patch
DOSP13done:
	ret

EndProc EnableP13


BeginProc EnableCritPtch
;
; Enable DOS critical section patches
;
; WARNING DANGER!!!! The patch order must be the INVERSE of DisableCritPtch
;		     because on ROMDOS all of the CRIT patch locations point
;		     to the same byte. In order for this to work Enable must
;		     go:
;
;			PatchCrit1Bit	<- Start
;			PatchCrit2Bit
;			PatchCrit3Bit
;			PatchCrit4Bit
;			PatchCrit5Bit
;			PatchCrit6Bit
;			PatchCrit7Bit
;			PatchCrit8Bit	<- End
;
;		     and disable must go:
;
;			PatchCrit8Bit	<- Start
;			PatchCrit7Bit
;			PatchCrit6Bit
;			PatchCrit5Bit
;			PatchCrit4Bit
;			PatchCrit3Bit
;			PatchCrit2Bit
;			PatchCrit1Bit	<- End
;
	mov	edi,[DOS_Start_Lin]
	add	edi,[CritPatchTableOffset]
	mov	eax,PatchCrit1Bit	; First Crit patch
Scan:
	Begin_Touch_1st_Meg
	movzx	esi,word ptr [edi]
	End_Touch_1st_Meg
	add	edi,2
	or	esi,esi
	jz	short ScanDone
	cmp	eax,PatchCrit8Bit
IFDEF DEBUG
	jbe	short CPOK
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short CPOKa
	debug_out "Crit Patch DOS has more than 8 patch locs!!!"
CPOKa:
	popfd
CPOK:
ENDIF
	ja	IP_Error
	add	esi,[DOS_Start_Lin]
	movzx	ebx,[Crit_Enable_Patch]
	mov	ecx,1
	push	edi
	push	eax
	call	Install_DOS_Patch
	pop	eax
	pop	edi
	inc	eax			; Next patch
	JMP	short Scan

ScanDone:
	ret

EndProc EnableCritPtch

;**
;
; Install_DOS_Patch
;
; DESCRIPTION:
;     Install a patch
;
; ENTRY:
;     ESI = Seg:Offset PTR to patch location
;	       if break point patch
;     ESI = Linear address of patch location if value patch
;	EBX = Patch bytes (bytes placed at patch loc)
;	ECX = count of patch bytes (<=4)
;     EAX = Patch Number
;
; EXIT:
;     None
;
; USES:
;     ALL but EBP and SEGS
;
BeginProc Install_DOS_Patch

	cmp	eax,32
	ja	DEBFAR BadPatchNum
	bts	[PatchEnableFlags],eax
	jc	DEBFAR PatchAlreadyIn
	mov	edx,[DOS_Patch_HandlerTab][eax*4]
	inc	edx
	jz	short BadPatchNum
	dec	edx
	jz	short ValuePatch
ProcPatch:
	mov	[DOS_Patch_SaveCnt][eax*4],0
	mov	[DOS_Patch_Addr][eax*4],esi
	mov	eax,esi
	mov	esi,edx
	VMMcall Install_V86_Break_Point
IDPDone:
	ret

ValuePatch:
	cmp	ecx,4
	ja	short BadVPatch
	jecxz	short BadVPatch
	mov	[DOS_Patch_SaveCnt][eax*4],ecx
	mov	[DOS_Patch_Addr][eax*4],esi
	Begin_Touch_1st_Meg
	mov	edx,dword ptr [esi]
	mov	[DOS_Patch_SaveBytes][eax*4],edx
	mov	eax,ebx
	mov	edi,esi
	cld
	pushfd
	cli
PatchLp:
	stosb
	ror	eax,8
	loop	PatchLp
	popfd
	End_Touch_1st_Meg
	jmp	short IDPDone

BadVPatch:
	debug_out "Install_DOS_Patch bad #ecx bytes at #esi???"
	jmp	short IDPDone

BadPatchNum:
	debug_out "Install_DOS_Patch bad patch number #eax"
	jmp	short IDPDone

PatchAlreadyIn:
	Trace_out "Install_DOS_Patch patch already installed #eax"
	jmp	DEBFAR IDPDone

EndProc Install_DOS_Patch


;******************************************************************************
;
; Srch_DOSID / Srch_ID
;
; DESCRIPTION:
;	Search DOS for the input ID string and return a pointer to the
;	beginning of the string in DOS. Srch_DOSID searches in DOS, Srch_ID
;	searches an arbitrary location. This routine only works for ID
;	strings of length greater than or equal to 1 dword.
;
; ENTRY:     For Srch_DOSID
;	ESI -> ID string
;	EDX = length of ID string
;
; ENTRY:     For Srch_ID
;	ESI -> ID string
;	EDX = length of ID string
;	EDI = beginning of Search
;	ECX = length of Search
;
; EXIT:
;	NC => string found
;	    ESI -> LINEAR ADRESS first byte of ID string in search area
;	    EDI = search continuation point
;	    ECX = search continuation count
;	CY => string NOT found
;
; USES:
;	ECX, EDI, FLAGS
;
;******************************************************************************

BeginProc Srch_DOSID

	mov	edi,[DOS_Start_Lin]	; begin of DOS
	mov	ecx,DOS_SRCH_LEN	; search this many bytes

Srch_ID label near

	push	eax
	push	ebx

    ;
    ; search for occurrence of first byte of string
    ;
	mov	al,[esi]		; AL = first byte of string
	mov	ebx,[esi]		; EBX = first dword of string to srch for
	cld

    ;
    ;  EDI -> begin of DOS search area
    ;  ECX = # of bytes to search
	Begin_Touch_1st_Meg
SDID_loop:
	jecxz	short SDID_not_found	;    if no search area left, leave
	repne scasb			;Q: found one ?
	jne	short SDID_not_found	;  N: didn't find string
	cmp	ebx,[edi-1]		;  Y: Q: match on first dword ?
	jne	short SDID_loop		;       N: keep looking
					;       Y: check entire string
	push	ecx
	push	esi
	push	edi
	dec	edi			; EDI -> first byte of dword matched
	mov	ecx,edx			; ECX = len of string in bytes
	repe cmpsb			;Q: does string match ?
	pop	edi
	pop	esi
	pop	ecx
	jne	short SDID_loop		;  N: keep scanning
					;  Y: OK
    ;
    ;  EDI -> second byte of string in DOS
    ;
	mov	esi,edi		; set ESI for return
	dec	esi		; ESI -> begin of string in DOS
	clc			; found it

SDID_exit:
	End_Touch_1st_Meg
	pop	ebx
	pop	eax
	ret

SDID_not_found:
	stc			; didn't find it
	jmp	short	SDID_exit

EndProc Srch_DOSID



VxD_ICODE_ENDS

VxD_CODE_SEG

Extrn DOSMGR_Crit_Set_Focus:near

;**
;
; Remove_DOS_Patch
;
; DESCRIPTION:
;     Remove one of the patrches
;
; ENTRY:
;     EAX = Patch Number
;
; EXIT:
;     None
;
; USES:
;     ALL but EBP and SEGS
;
BeginProc Remove_DOS_Patch

	cmp	eax,32
	ja	DEBFAR BadPatchNumR
	btr	[PatchEnableFlags],eax
	jnc	DEBFAR PatchAlreadyOut
	mov	edx,[DOS_Patch_HandlerTab][eax*4]
	inc	edx
	jz	short BadPatchNumR
	dec	edx
	jz	short ValuePatchR
ProcPatchR:
	xor	ebx,ebx
	dec	ebx
	xchg	ebx,[DOS_Patch_Addr][eax*4]
	mov	eax,ebx
	VMMcall Remove_V86_Break_Point
RDPDone:
	ret

ValuePatchR:
	xor	ecx,ecx
	mov	edi,ecx
	dec	edi
	Begin_Touch_1st_Meg
	xchg	ecx,[DOS_Patch_SaveCnt][eax*4]
	xchg	edi,[DOS_Patch_Addr][eax*4]
	mov	eax,[DOS_Patch_SaveBytes][eax*4]
	cmp	ecx,4
	ja	short BadVPatchR
	jecxz	short BadVPatchR
	cld
	pushfd
	cli
PatchLpR:
	stosb
	ror	eax,8
	loop	PatchLpR
	End_Touch_1st_Meg
	popfd
	jmp	short RDPDone

BadVPatchR:
	End_Touch_1st_Meg
	debug_out "Remove_DOS_Patch bad #ecx bytes at #edi???"
	jmp	short RDPDone

BadPatchNumR:
	debug_out "Remove_DOS_Patch bad patch number #eax"
	jmp	short RDPDone

PatchAlreadyOut:
	Trace_out "Remove_DOS_Patch patch not installed #eax"
	jmp	DEBFAR RDPDone

EndProc Remove_DOS_Patch


;**
;
; DisableNOPatch - DisableP7and8 - DisableP9 - DisableP101112 - DisableP13
;	DisableCritPtch
;
; DESCRIPTION:
;	Patch disable routines for the various patches that need code
;
; ENTRY:
;	EAX is patch #
;
; EXIT:
;	Patch Disabled
;
; USES:
;	All but segs and EBP
;

BeginProc DisableNOPatch

	trace_out "DisableNOPatch patch #eax"

	ret

EndProc DisableNOPatch


BeginProc DisableP7and8

	mov	eax,Patch07Bit
	call	Remove_DOS_Patch
	mov	eax,Patch7ABit
	call	Remove_DOS_Patch
	mov	eax,Patch08Bit
	call	Remove_DOS_Patch
	ret

EndProc DisableP7and8


BeginProc DisableP9

	mov	eax,Patch09Bit
	call	Remove_DOS_Patch
	ret

EndProc DisableP9


BeginProc DisableP101112

	mov	eax,Patch10Bit
	call	Remove_DOS_Patch
	mov	eax,Patch11Bit
	call	Remove_DOS_Patch
	mov	eax,Patch12Bit
	call	Remove_DOS_Patch
	ret

EndProc DisableP101112


BeginProc DisableP13

	mov	eax,Patch13Bit
	call	Remove_DOS_Patch
	ret

EndProc DisableP13

;
; WARNING DANGER!!!! The patch order must be the INVERSE of EnableCritPtch
;		     because on ROMDOS all of the CRIT patch locations point
;		     to the same byte. In order for this to work Enable must
;		     go:
;
;			PatchCrit1Bit	<- Start
;			PatchCrit2Bit
;			PatchCrit3Bit
;			PatchCrit4Bit
;			PatchCrit5Bit
;			PatchCrit6Bit
;			PatchCrit7Bit
;			PatchCrit8Bit	<- End
;
;		     and disable must go:
;
;			PatchCrit8Bit	<- Start
;			PatchCrit7Bit
;			PatchCrit6Bit
;			PatchCrit5Bit
;			PatchCrit4Bit
;			PatchCrit3Bit
;			PatchCrit2Bit
;			PatchCrit1Bit	<- End
;
BeginProc DisableCritPtch

	mov	eax,PatchCrit8bit	; First Crit patch
	mov	ecx,8
DCLP:
	bt	[PatchEnableFlags],eax
	jnc	short SkipRMC
	push	ecx
	push	eax
	call	Remove_DOS_Patch
	pop	eax
	pop	ecx
SkipRMC:
	dec	eax			; Next patch
	loop	DCLP
	ret

EndProc DisableCritPtch

;******************************************************************************
;
; SYS_VM_Term_Exit_Patch
;
; DESCRIPTION:
;	unpatch ALL DOS Patched stuff.
;
; ENTRY:
;	None
;
; EXIT:
;	Carry clear
;
; USES:
;	Flags
;
;******************************************************************************

BeginProc SYS_VM_Term_Exit_Patch,PUBLIC

	cmp	[INT2fDidDOSPatch],0
	je	short NoDOSUPatch
	pushad

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec
	VMMCall Get_Cur_VM_Handle

	mov	ebp, [ebx.CB_Client_Pointer]
	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.client_BX],DOSMGR_Device_ID
	mov	[ebp.client_CX],DOSMGR_CallOut_RemoveDOSPatches
	mov	eax,[INT2fDOSPatchList]
	mov	[ebp.client_EDX],eax
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	VMMCall End_Nest_Exec

	Pop_Client_State

	mov	[INT2fDidDOSPatch],0
	popad
NoDOSUPatch:
	clc
	ret

EndProc SYS_VM_Term_Exit_Patch

;******************************************************************************
;
; Exit_Patch
;
; DESCRIPTION:
;	unpatch ALL Patched stuff.
;
; ENTRY:
;	None
;
; EXIT:
;	None
;
; USES:
;	Flags
;
;******************************************************************************

BeginProc Exit_Patch,PUBLIC

IFDEF DEBUG
	cmp	[INT2fDidDOSPatch],0
	je	short OKD300
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short OKD300
	trace_out "WARNING: Exiting without undoing DOS patches via call out API"
OKD300:
ENDIF
	pushad
	xor	eax,eax
	mov	ecx,MAX_DPATCH_CNT
ExitPatchs:
	push	eax
	push	ecx
	bt	[PatchEnableFlags],eax
	jnc	short SkipEPatch
	call	[DOS_Patch_DisableTab][eax*4]
SkipEPatch:
	pop	ecx
	pop	eax
	inc	eax
	loop	ExitPatchs
EPDone:
	popad
	clc
	ret

EndProc Exit_Patch

;******************************************************************************
;
;   DP7A_Handler - DP9_Handler - DP10_Handler - DP11_Handler - DP12_Handler
;	DP13_Handler
;
;   DESCRIPTION:
;	DOS Patch Handlers - these are the handler for the DOS patches
;			     that need code handlers
;
;   ENTRY:
;	EBX is VM Handle of faulting VM
;	EBP -> Client frame
;
;   EXIT:   
;	Per handler
;
;   USES:
;	Per handler
;
;******************************************************************************


;******************************************************************************
;
;  DP7A_Handler - Handler for the seventh DOS patch PART II
;	When this patch generates a fault, we must check BX, if it is 0
;	then skip ahead to the next instruction (skipping the patched
;	instruction). If bx != 0 CRASH the VM, it is doing something WIN386
;	does not support (SERVER DOS CALL)
;
;  NOTE: AL calls 06h and 0Ah (Get DOS data Area, SetExtendedError) are "DPL"
;	 calls which will hit the BP. If the UID is != 0 we will IGNORE it
;	 though. The app is probably just a hoser who didn't set the
;	 UID and PID values correctly.
;
;	 NOTE THAT AL CALL 0A (SetExtendedError) is effectively a documented
;		call. It is covered in the DOS Encyclopedia T&SR program
;		documentation.
;
;******************************************************************************

BeginProc DP7A_Handler, High_Freq

	movzx	eax,[ebp.Client_AX]
IFDEF DEBUG
	cmp	al,0Ah
	je	short DP7AD10
	trace_out "SOMEONE USING SERVER DOS CALL DP7A_Handler AX = #AX Report this!!!!!!"
DP7AD10:
ENDIF
	add	[ebp.Client_IP],DOSP7ASKIPLEN	; bump IP past mov ss:[user_id],bx
	cmp	[ebp.Client_BX],0	; UID OK?
	je	short DP7ADone		; Yes
	cmp	al,06h			; Ignore bogus UID (Get DOS data area)?
	je	short DP7ADone		; Yes
	cmp	al,0Ah			; Ignore bogus UID (SetExtendedError)?
	jne	short DP7ABad		; NO, bad call
DP7ADone:
	ret

DP7ABad:
	debug_out "BAD SERVER DOS CALL DP7A_Handler"
	mov	eax,GSDVME_DevNuke
	lea	edx,[DOSMGR_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	VMMjmp	Crash_Cur_VM

EndProc DP7A_Handler


;******************************************************************************
;
;   DP9_Handler - Handler for the ninth DOS patch (Single Floppy, Swap Disk)
;	When this patch generates a fault, we do a device critical set focus
;	to the VM.  We then emulate the instruction we modified and continue.
;
;******************************************************************************

BeginProc DP9_Handler, High_Freq

	Assert_Cur_VM_Handle ebx

	add	[ebp.Client_IP], BIOSP9_SKIP_LEN ; fixup EIP after Int 16
	mov	[ebp.Client_AX], 0		; Simulate xor ax, ax

	CallRet DOSMGR_Crit_Set_Focus		; Set focus to cur VM

EndProc DP9_Handler


;******************************************************************************
;
;  DP10_Handler DP11_Handler DP12Handler -
;
;	Handlers for raw mode read call. These implement a state machine to
;	convert the blocking raw read into a polling loop.
;
;******************************************************************************

BeginProc DP10_Handler, High_Freq

	mov	esi,ebx
	add	esi,[DM_CB_Offset]
	mov	bl,[esi.DM_CB_P10State]
	inc	bl			; Special state -1?
	jz	short DP100		; Yes
	dec	bl			; recover state
	cmp	bl,2
	ja	short DP103
	je	short DP101
	or	bl,bl
	jnz	short DP102
	mov	ecx,[ebp.Client_ECX]
	mov	[esi.DM_CB_P10RemCnt],cx
	mov	ebx,[ebp.Client_EBX]	; BL contains SFT bits we want to look at
	test	bl,devid_device_con_in	; Is this CIN device?
	jnz	short DP102		; Yes
	mov	[esi.DM_CB_P10State],-1 ; Set special state
DP100:
	mov	ebx,[ebp.Client_EDI]	; Emulate MOV BX,DI
	mov	[ebp.Client_EBX],ebx
	add	[ebp.Client_IP],2	; Adjust IP past the mov
	jmp	short Path10_RetToVM

DP102:
	mov	edx,[ebp.Client_EDI]
	movzx	edi,[ebp.Client_DS]
	jmp	StartRawCall

DP101:
	mov	edx,[ebp.Client_EDI]
	movzx	edi,[ebp.Client_DS]
	jmp	short ContSt2

DP103:
	add	[ebp.Client_IP],DOSP11_REENT_OFFSET
	jmp	short Reset_Path10_State


EndProc DP10_Handler

BeginProc DP11_Handler, High_Freq

    ;
    ; Raw mode IO call has failed
    ;
	mov	esi,ebx
	add	esi,[DM_CB_Offset]
    ;
    ; Emulate the POP DI instruction
    ; NOTE IN THIS CASE THE DESTINATION DOESN'T MATTER BECAUSE THE
    ; NEXT INSTRUCTION IS LES DI,[]
    ;
	add	[ebp.Client_SP],2		; Do pop
	inc	[ebp.Client_IP] 		; bump IP past patch

    ;
    ; Termination of call puts us back in state 0
    ;
Reset_Path10_State:
	mov	[esi.DM_CB_P10State],0			; Reset
    ;
    ; return to VM with instruction emulated
    ;
Path10_RetToVM:
	ret

EndProc DP11_Handler

BeginProc DP12_Handler, High_Freq

    ;
    ; Emulate the POP DI instruction
    ; This pops the segment part of the Xaddr
    ;
	mov	esi,ebx
	add	esi,[DM_CB_Offset]

	movzx	ebx,[ebp.Client_SS]			; USER's SS
	shl	ebx,4					; para -> byte
	add	ebx,[ebp.Client_ESP]			; EBX -> USER's SS:SP
	movzx	edi,word ptr [ebx]			; Pop di
	add	[ebp.Client_SP],2			; do pop
	inc	[ebp.Client_IP] 			; bump IP past patch

	mov	bl,[esi.DM_CB_P10State] 		; Get state
	cmp	bl,1					; State 1?
	jnz	DP121					; No
    ;
    ; State 1, test if char available
    ;
	movzx	ebx,[ebp.Client_SS]			; USER's SS
	shl	ebx,4					; para -> byte
	add	ebx,[DOS_IO_Packet_Addr]		; Point to packet
	Begin_Touch_1st_Meg
	movzx	ebx,word ptr [ebx]			; Get status
	End_Touch_1st_Meg
	test	bx,0200H				; Char available?
	jnz	short DP122				; No
	inc	[esi.DM_CB_P10State]			; Goto state 2
	mov	edx,[ebp.Client_EDX]
ContSt2:
	mov	ebx,[DOSP10PatchAddrCSIP]
	add	bx,DOSP10_REENT2_OFFSET
	mov	[ebp.Client_IP],bx			; Continue execution here
	mov	[ebp.Client_DS],di			; DS is segment
	mov	[ebp.Client_EDI],edx			; DS:DI is xaddr
	mov	[ebp.Client_EBX],edx			; DS:BX is xaddr
	mov	[ebp.Client_ECX],1			; Do one character
	ret


DP122:
	mov	[ebp.Client_DS],di			; DS is segment
	mov	edx,[ebp.Client_EDX]
	mov	[ebp.Client_EDI],edx			; DS:DI is Xaddr
	mov	[esi.DM_CB_P10State],1			; Goto state 1
	movzx	ebx,[ebp.Client_SS]			; USER's SS
	mov	[ebp.Client_ES],bx			; put in users ES
	shl	ebx,4					; para -> byte
	add	ebx,[DOS_IO_Packet_Addr]		; Point to packet
	Begin_Touch_1st_Meg
	mov	dword ptr [ebx-3],0005000EH
	mov	byte ptr [ebx+1],0
	End_Touch_1st_Meg
	mov	ebx,[DOSP10PatchAddrCSIP]
	add	bx,DOSP10_REENT1_OFFSET
	mov	[ebp.Client_IP],bx			; Continue execution here
	mov	ebx,[DOS_IO_Packet_Addr]		; ES:BX -> packet
	sub	ebx,3
	mov	[ebp.Client_EBX],ebx
    ;
    ; Note: the fact that we have changed the RAW read loop in the DOS to a
    ;	POLLING loop means that re-scheduling will occur
    ;
	VMMcall Release_Time_Slice
	ret

DP121:
    ;
    ; Next two instructions handle special -1 state case when we hit
    ;	patch 12. This means we're done and just need to hop off to
    ;	Reset_Path10_State.
    ;
	cmp	bl,2					; State 2?
	jnz	Reset_Path10_State			; No
	movzx	ebx,[ebp.Client_SS]			; USER's SS
	shl	ebx,4					; para -> byte
	add	ebx,[DOS_IO_Packet_Addr]		; Point to packet
	Begin_Touch_1st_Meg
	mov	bx,word ptr [ebx+0FH]			; Get count
	End_Touch_1st_Meg
	cmp	bx,1					; Correct count?
	jnz	short DP123				; No
	dec	[esi.DM_CB_P10RemCnt]			; One char done
	jz	Reset_Path10_State			; All done
	mov	edx,[ebp.Client_EDX]
	inc	dx					; Next char
StartRawCall:
	mov	[ebp.Client_DS],di			; DS is segment
	mov	[ebp.Client_EDI],edx			; DS:DI is Xaddr
	mov	[esi.DM_CB_P10State],1			; Goto state 1
	movzx	ebx,[ebp.Client_SS]			; USER's SS
	mov	[ebp.Client_ES],bx			; put in users ES
	shl	ebx,4					; para -> byte
	add	ebx,[DOS_IO_Packet_Addr]		; Point to packet
	Begin_Touch_1st_Meg
	mov	dword ptr [ebx-3],0005000EH
	mov	byte ptr [ebx+1],0
	End_Touch_1st_Meg
	mov	ebx,[DOSP10PatchAddrCSIP]
	add	bx,DOSP10_REENT1_OFFSET
	mov	[ebp.Client_IP],bx			; Continue execution here
DP123:
	mov	ebx,[DOS_IO_Packet_Addr]
	sub	ebx,3					; ES:BX Point to packet
	mov	[ebp.Client_EBX],ebx
	ret

EndProc DP12_Handler

;******************************************************************************
;
;  DP13_Handler - Handler for the thirteenth DOS patch
;	When this patch generates a fault, we are dead at a DOS stack fault.
;	All we want to try to do is display the error message.
;
;******************************************************************************

BeginProc DP13_Handler, High_Freq

	Fatal_Error <offset32 DP13_Msg>, EF_Hang_On_Exit

EndProc DP13_Handler

VxD_CODE_ENDS

	end
