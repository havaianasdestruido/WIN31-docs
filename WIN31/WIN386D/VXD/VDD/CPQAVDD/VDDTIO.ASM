       TITLE   VDD - Virtual Display Device for EGA   version 2.10  2/88
;******************************************************************************
;
; VDDTIO.ASM - Virtual EGA I/O Register emulation
;
;   Author: MDW
;
;   (C) Copyright MICROSOFT Corp. 1986 - 1989
;
;DESCRIPTION:
;   I/O trapping routines for video device.  Emulate I/O for non-attached
;   VMs and pass I/O through to the device for attached VMs.  Special handling
;   for VMs running in video memory but not attached to the physical display.
;   Also routines for enabling and disabling trapping as needed.
;
;   Made changes to make EGA registers readable for the CHIPS435 chip and
;	the ATI EGA Wonder 800 chip - this just made the VGA and EGA versions
;	equal as far as input processing of the standard EGA registers goes.
;
;******************************************************************************

	.386p

	INCLUDE VMM.inc
	INCLUDE ega.inc
	INCLUDE vdd.inc
	INCLUDE debug.inc

	INCLUDE vga.inc

;******************************************************************************
; EXTRN routines
;
VxD_CODE_SEG
	EXTRN	VDD_Mem_Disable:NEAR
	EXTRN	VDD_Mem_Valid:NEAR
VxD_CODE_ENDS


VxD_IDATA_SEG

Begin_VxD_IO_Table VDD_IO_Table
; Treat Mono access (3B?) just like color (3D?)
	VxD_IO	3BAh,VIOT_3DA		; Feature controller
	VxD_IO	3B4h,VIOT_3D4
	VxD_IO	3B5h,VIOT_3D5		; CRT controller registers
	VxD_IO	3C0h,VIOT_3C0
	VxD_IO	3C1h,VIOT_3C1		; Attribute controller registers
	VxD_IO	3C2h,VIOT_3C2		; Miscellaneous register
	VxD_IO	3C4h,VIOT_3C4
	VxD_IO	3C5h,VIOT_3C5		; Sequencer registers
	VxD_IO	3C6h,VIOT_3C6		; COMPAQ special, ignore if bckgrnd
	VxD_IO	3C7h,VIOT_3C7		; VGA DAC registers
	VxD_IO	3C8h,VIOT_3C8
	VxD_IO	3C9h,VIOT_3C9
	VxD_IO	3CAh,VIOT_3CA
	VxD_IO	3CCh,VIOT_3CC		; Grx ctrl pos reg,Misc O/P Read Reg
	VxD_IO	3CEh,VIOT_3CE
	VxD_IO	3CFh,VIOT_3CF		; Graphics controller registers
	VxD_IO	3D4h,VIOT_3D4
	VxD_IO	3D5h,VIOT_3D5		; CRT controller registers
	VxD_IO	3DAh,VIOT_3DA		; Feature controller
	VxD_IO	3DBh,VIOT_3DB		; Light pen reset
	VxD_IO	3DCh,VIOT_3DC		; Light pen set
	VxD_IO	13C8h,VIOT_13C8 	; DAC control 1 register
	VxD_IO	13C9h,VIOT_13C9 	; DAC control 2 register
	VxD_IO	23C0h,VIOT_23C0 	; Bitblt source
	VxD_IO	23C1h,VIOT_23C1 	;		address registers
	VxD_IO	23C2h,VIOT_23C2 	; Bitblt bitmap width register
	VxD_IO	23C4h,VIOT_23C4 	; Bitblt bitmap
	VxD_IO	23C5h,VIOT_23C5 	;		height registers
	VxD_IO	23CAh,VIOT_23CA 	; Bitblt bitmap
	VxD_IO	23CBh,VIOT_23CB 	;		pitch registers
	VxD_IO	23CCh,VIOT_23CC 	; Bitblt destination
	VxD_IO	23CDh,VIOT_23CD 	;		     address registers
	VxD_IO	33C0h,VIOT_33C0 	; Bitblt start mask register
	VxD_IO	33C1h,VIOT_33C1 	; Bitblt end mask register
	VxD_IO	33C2h,VIOT_33C2 	; Bitblt raster operation 3 register
	VxD_IO	33C3h,VIOT_33C3 	; Bitblt raster operation 2 register
	VxD_IO	33C4h,VIOT_33C4 	; Bitblt raster operation 1 register
	VxD_IO	33C5h,VIOT_33C5 	; Bitblt raster operation 0 register
	VxD_IO	33C7h,VIOT_33C7 	; Bitblt raster operation all register
	VxD_IO	33C8h,VIOT_33C8 	; Bitblt rotation register
	VxD_IO	33C9h,VIOT_33C9 	; Bitblt skew mask register
	VxD_IO	33CAh,VIOT_33CA 	; Bitblt plane 0 (pattern) register
	VxD_IO	33CBh,VIOT_33CB 	; Bitblt plane 1 (pattern) register
	VxD_IO	33CCh,VIOT_33CC 	; Bitblt plane 2 (pattern) register
	VxD_IO	33CDh,VIOT_33CD 	; Bitblt plane 3 (pattern) register
	VxD_IO	33CEh,VIOT_33CE 	; Bitblt command
	VxD_IO	33CFh,VIOT_33CF 	;		 control registers
	VxD_IO	63CAh,VIOT_63CA 	; Control 1 register
	VxD_IO	83C6h,VIOT_83C6 	; Palette control register
End_VxD_IO_Table VDD_IO_Table

VxD_IDATA_ENDS

;******************************************************************************
; EXTRN and PUBLIC data
;
VxD_DATA_SEG
	Extern_vgVDD
EXTRN	VDD_CB_Off:DWORD

;*******
; The following table handles dispatch for changes to the Graphics controller
;   and sequencer.  When some of the registers are changed, the state of the
;   VDD also changes.
public	VDD_SG0_JTab
VDD_SG0_JTab	LABEL	DWORD
	DD	OFFSET32 VOT_VG_Fin	    ; Graphics ctlr G_SetRst(ignore)
	DD	OFFSET32 VOT_VG_SREna	    ; Graphics ctlr G_SREna
	DD	OFFSET32 VOT_VG_Fin	    ; Graphics ctlr G_CComp(ignore)
	DD	OFFSET32 VOT_VG_Func	    ; Graphics ctlr G_Func
	DD	OFFSET32 VOT_VG_MSlct	    ; Graphics ctlr G_MSlct
	DD	OFFSET32 VOT_VG_Mode	    ; Graphics ctlr G_Mode
	DD	OFFSET32 VOT_VG_Misc	    ; Graphics ctlr G_Misc
	DD	OFFSET32 VOT_VG_Fin	    ; Graphics ctlr G_DCare(ignore)
	DD	OFFSET32 VOT_VG_Mask	    ; Graphics ctlr G_Mask

	DD	GL_Resvd DUP (OFFSET32 VOT_VG_Fin)  ; Graphics ctlr G_Resvd

	DD	OFFSET32 VOT_VS_Fin	    ; Sequencer S_Rst(ignore)
	DD	OFFSET32 VOT_VS_Fin	    ; Sequencer S_ClMode(ignore)
	DD	OFFSET32 VOT_VS_Mask	    ; Sequencer S_Mask
	DD	OFFSET32 VOT_VS_Fin	    ; Sequencer S_ChMap(ignore)
	DD	OFFSET32 VOT_VS_MMode	    ; Sequencer S_MMode
	DD	SL_Resvd DUP (OFFSET32 VOT_VS_Fin)  ; Sequencer S_Resvd

;*******
; The following table handles dispatch for changes to the Graphics controller
;   and sequencer.  When some of the registers are changed, the state of the
;   VDD also changes. This table is used when the VM is attached to the 2nd EGA
;
public	VDD_SG2_JTab
VDD_SG2_JTab	LABEL	DWORD
	DD	OFFSET32 VOT_2G_Doit	    ; Graphics ctlr G_SetRst
	DD	OFFSET32 VOT_2G_DoIt	    ; Graphics ctlr G_SREna
	DD	OFFSET32 VOT_2G_Doit	    ; Graphics ctlr G_CComp
	DD	OFFSET32 VOT_2G_DoIt	    ; Graphics ctlr G_Func
	DD	OFFSET32 VOT_2G_DoIt	    ; Graphics ctlr G_MSlct
	DD	OFFSET32 VOT_2G_Mode	    ; Graphics ctlr G_Mode
	DD	OFFSET32 VOT_2G_Misc	    ; Graphics ctlr G_Misc
	DD	OFFSET32 VOT_2G_Doit	    ; Graphics ctlr G_DCare
	DD	OFFSET32 VOT_2G_DoIt	    ; Graphics ctlr G_Mask

	DD	GL_Resvd DUP (OFFSET32 VOT_2G_DoIt) ; Grap ctlr G_Resvd

	DD	OFFSET32 VOT_VS_Fin	    ; Sequencer S_Rst(ignore)
	DD	OFFSET32 VOT_VS_Fin	    ; Sequencer S_ClMode(ignore)
	DD	OFFSET32 VOT_2S_Mask	    ; Sequencer S_Mask
	DD	OFFSET32 VOT_VS_Fin	    ; Sequencer S_ChMap(ignore)
	DD	OFFSET32 VOT_2S_MMode	    ; Sequencer S_MMode
	DD	SL_Resvd DUP (OFFSET32 VOT_VS_Fin)  ; Sequencer S_Resvd

;*******
; The following table handles dispatch for changes to the Graphics controller
;   and sequencer when attached to the 2nd EGA, but registers have not been
;   restored yet.  All output is just saved.
;
public	VDD_SGx_JTab
VDD_SGx_JTab	LABEL DWORD
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_SetRst
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_SREna
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_CComp
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_Func
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_MSlct
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_Mode
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_Misc
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_DCare
	DD	OFFSET32 VOT_VG_Fin	  ; Graphics ctlr G_Mask

	DD	GL_Resvd DUP (OFFSET32 VOT_VG_Fin)  ; Grap ctlr G_Resvd

PUBLIC Seq_Rtn_Off
Seq_Rtn_Off EQU     $-VDD_SGx_JTab
	DD	OFFSET32 VOT_VS_Fin	  ; Sequencer S_Rst(ignore)
	DD	OFFSET32 VOT_VS_Fin	  ; Sequencer S_ClMode(ignore)
	DD	OFFSET32 VOT_VS_Fin	  ; Sequencer S_Mask
	DD	OFFSET32 VOT_VS_Fin	  ; Sequencer S_ChMap(ignore)
	DD	OFFSET32 VOT_VS_Fin	  ; Sequencer S_MMode
	DD	SL_Resvd DUP (OFFSET32 VOT_VS_Fin)  ; Sequencer S_Resvd

;*******
; The following table specifies which I/O ports are enabled/disabled for
;   local I/O trapping.
;
public	VDD_Local_Tab
VDD_Local_Tab	LABEL WORD
	Dw	 3BAh			; Feature controller/Mono. status reg.
	Dw	 3B4h			; Monochrome CRTC
	Dw	 3B5h			;		  registers
	Dw	 3C0h			; Attribute
	Dw	 3C1h			;	    controller registers
	Dw	 3C2h			; Miscellaneous output register
	Dw	 3C4h			; Sequencer
	Dw	 3C5h			;	    controller registers
	Dw	 3C6h			; VGA
	Dw	 3C7h			;     DAC
	Dw	 3C8h			;	  control
	Dw	 3C9h			;		  register
	Dw	 3CAh			;			   ports
	Dw	 3CCh			; Graphics position/misc. out read reg.
	Dw	 3CEh			; Graphics
	Dw	 3CFh			;	   controller registers
	Dw	 3D4h			; CRT controller
	Dw	 3D5h			;		 registers
	Dw	 3DAh			; Feature controller/Color status reg.
	Dw	 3DBh			; Light pen
	Dw	 3DCh			;	    registers
	Dw	13C8h			; DAC control
	Dw	13C9h			;	      registers
	Dw	23C0h			; Bitblt source
	Dw	23C1h			;		address registers
	Dw	23C2h			; Bitblt bitmap width register
	Dw	23C4h			; Bitblt bitmap
	Dw	23C5h			;		height registers
	Dw	23CAh			; Bitblt bitmap
	Dw	23CBh			;		pitch registers
	Dw	23CCh			; Bitblt destination
	Dw	23CDh			;		     address registers
	Dw	33C0h			; Bitblt start mask register
	Dw	33C1h			; Bitblt end mask register
	Dw	33C2h			; Bitblt raster operation 3 register
	Dw	33C3h			; Bitblt raster operation 2 register
	Dw	33C4h			; Bitblt raster operation 1 register
	Dw	33C5h			; Bitblt raster operation 0 register
	Dw	33C7h			; Bitblt raster operation all register
	Dw	33C8h			; Bitblt rotation register
	Dw	33C9h			; Bitblt skew mask register
	Dw	33CEh			; Bitblt command
	Dw	33CFh			;		 control registers
	Dw	83C6h			; Palette control register
	Dw	   0h			; End of local trapping table

;*******
; The following table specifies which I/O ports are enabled/disabled for
;   global I/O trapping.
;
public	VDD_Global_Tab
VDD_Global_Tab	LABEL WORD
	Dw	33CAh			; Bitblt plane 0 (pattern) register
	Dw	33CBh			; Bitblt plane 1 (pattern) register
	Dw	33CCh			; Bitblt plane 2 (pattern) register
	Dw	33CDh			; Bitblt plane 3 (pattern) register
	Dw	63CAh			; Control 1 register
	Dw	   0h			; End of global trapping table

VxD_DATA_ENDS

VxD_ICODE_SEG

;******************************************************************************
; VDD_IO_Init
;
;DESCRIPTION:
;	Sets up trapping for VDD I/O ports (SYS VM)
;
;ENTRY: EBX = SYS VM handle
;	EDI = VDD CB ptr for SYS VM
;
;EXIT:	CF = 1 if error
;
;USES:	Flags
;
BeginProc VDD_IO_Init,PUBLIC

	pushad
	mov	edi, OFFSET32 VDD_IO_Table	; Table of ports
	VMMCall Install_Mult_IO_Handlers	; Install the port traps
	jc	SHORT VIOI_Exit

	lea	esi,[VDD_Global_Tab]		; Get pointer to global IO table
VIOI_Loop:					; Disable global traps
	lodsw					; Get the next I/O port address
	or	ax,ax				; Check for end of table
	jz	Short VIOI_Done 		; Jump if end of I/O table
	movzx	edx,ax				; Setup the I/O port address
	VMMCall Disable_Local_Trapping
	jmp	Short VIOI_Loop 		; Loop till all ports done

VIOI_Done:
	clc					; return with no error
VIOI_Exit:
	popad
	ret
EndProc VDD_IO_Init

VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
; VDD_IO_SetTrap
;
;DESCRIPTION:
;	Sets up trapping for VDD I/O ports when VM type or focus changes
;
;ENTRY: EBX = VM handle
;	EDI = VM's VDD CB ptr
;
;EXIT:	none
;
;USES:	Flags, EAX, ECX, EDX
;
BeginProc VDD_IO_SetTrap,PUBLIC

Assert_VDD_ptrs ebx,edi
	push	esi				; Save the required registers

	cld
	lea	esi,[VDD_Local_Tab]		; Get pointer to local I/O table
	test	[edi.VDD_Flags],fVDD_NoTrap	; Q: Special VM type?
	jnz	SHORT VIOST_Disable_Local	;   Y: No trapping

	test	[edi.VDD_Flags],fVDD_ModeSet	; Q: Doing mode set?
	jnz	SHORT VIOST_Enable_Local	;   Y: trap all ports

	cmp	ebx,[Vid_VM_Handle]		; Q: VM not attached?
	jnz	SHORT VIOST_Enable_Local	;   Y: Do trapping

; check the PIF NoTrap bits for Attached VM

mVidNoTrapPIF EQU fVidNoTrpTxt+fVidNoTrpLRGrfx+fVidNoTrpHRGrfx
	test	[edi.VDD_PIF],mVidNoTrapPIF	; Q: No trapping enabled?
	jz	SHORT VIOST_Enable_Local	;   N: trap all ports

	cmp	[edi.VDD_ModeEGA],7		; Q: Text mode?
	je	SHORT VIOST_00			;   Y: check relevant PIF bit
	cmp	[edi.VDD_ModeEGA],3		; Q: Text mode?
	ja	SHORT VIOST_01			;   N: continue
VIOST_00:
	test	[edi.VDD_PIF],fVidNoTrpTxt	; Q: No trapping enabled?
	jnz	SHORT VIOST_Disable_Local	;   Y: No trapping
	jmp	SHORT VIOST_Enable_Local	;   N: Do trapping
VIOST_01:
	cmp	[edi.VDD_ModeEGA],6		; Q: Lo Res mode?
	ja	SHORT VIOST_02			;   N: continue
	test	[edi.VDD_PIF],fVidNoTrpLRGrfx	; Q: No trapping enabled?
	jnz	SHORT VIOST_Disable_Local	;   Y: No trapping
	jmp	SHORT VIOST_Enable_Local	;   N: Do trapping
VIOST_02:
	test	[edi.VDD_PIF],fVidNoTrpHRGrfx	; Q: No trapping enabled?
	jnz	SHORT VIOST_Disable_Local	;   Y: No trapping
; fall through to enable trapping, put a jump for safety
	jmp	SHORT VIOST_Enable_Local	;   N: Do trapping

; Enable local trapping for VM
public	VIOST_Enable_Local
VIOST_Enable_Local:
	bts	[edi.VDD_Flags],fVDD_IOTBit	; Q: Already trapped?
	jc	SHORT VIOST_Exit		;   Y: All done
VIOST_EL0:					;   N: enable local traps
	lodsw					; Get the next I/O port address
	or	ax,ax				; Check for end of table
	jz	Short VIOST_Exit		; Jump if end of I/O table
	movzx	edx,ax				; Setup the I/O port address
	VMMCall Enable_Local_Trapping
	jmp	Short VIOST_EL0 		; Loop till all enabled

; Disable local trapping for VM
public	VIOST_Disable_Local
VIOST_Disable_Local:
	btr	[edi.VDD_Flags],fVDD_IOTBit	; Q: Already trapped?
	jnc	SHORT VIOST_Exit		;   N: All done
VIOST_DL0:					;   N: disable local traps
	lodsw					; Get the next I/O port address
	or	ax,ax				; Check for end of table
	jz	Short VIOST_Exit		; Jump if end of I/O table
	movzx	edx,ax				; Setup the I/O port address
	VMMCall Disable_Local_Trapping
VIOST_DL1:
	jmp	Short VIOST_DL0

VIOST_Exit:
	pop	esi				; Restore the required registers
	ret

EndProc VDD_IO_SetTrap

;******************************************************************************
; VIOT_3xx		 Trap I/O for ports 3C0 .. 3DF
;
;DESCRIPTION:
;	Handles EGA I/O port emulation.
;
;ENTRY: EBX = VM handle
;	EAX/AX/AL = DWORD/WORD/BYTE to output to port.
;	EDX = port address for I/O.
;	ECX = I/O length/direction descriptor
;	SS:EBP = Client stack
;
;EXIT:	EAX/AX/AL = emulated input value from port.
;
;USES:	Flags, ECX, EDX, ESI, EDI
;

;***************
;   Labeling conventions:
;	VIOT_nnn	    Video I/O trap entry point for port nnn
;	VIOT_tt_nnn	    Video Input/Output Trap routine where:
;	    tt =    In - input
;	       =    VI - virtual input
;	       =    PI - physical input
;	       =    Out - output
;	       =    PO - physical output
;	       =    VO - virtual output

;***************
;   This Macro separates out input and virtual output
;	Physical BYTE output falls through.
;	INVOCATION:
;	    IOPort = I/O port number
;	    InpPort = Input port name (prefixed by "VIOT_In_")
;	    VOPort = Output port name (prefixed by "VIOT_VO_")
;	ASSUMES: If input port rtn not given, do byte input
;	    If output port name not given, fall through
.LALL
VIOT_Entry MACRO IOPort, InpPort, FarJmpI, VOPort, FarJmpVO
LOCAL xxxyzx,xxxyzz

IF1
IFNDEF	VIOT_In_Undef
BeginProc VIOT_In_Undef,High_Freq		;; Input undefined
VIOT_In_Undef&IOPort EQU VIOT_In_Undef
	in	al,dx
	ret
EndProc VIOT_In_Undef
ENDIF
ENDIF

IF2
IFDEF	VIOT_In_Undef&IOPort
BeginProc VIOT_In_Undef,High_Freq		;; Input undefined
	in	al,dx
	ret
EndProc VIOT_In_Undef
ENDIF
ENDIF

BeginProc VIOT_&IOPort,High_Freq		;; Entry point for I/O trap
	mov	edi,ebx
	add	edi,[VDD_CB_Off]		;; ESI = VDD control blk ptr
	Emulate_Non_Byte_IO			;; Return ZF=0 if byte input
IFB	<InpPort>				;; Q: Input routine defined?
	jnz	VIOT_In_Undef			;;   N: Do real input
ELSE
IFNB	<FarJmpI>
	jnz	VIOT_In_&InpPort		;;   Y: Branch to handle input
ELSE
	jnz	SHORT VIOT_In_&InpPort
ENDIF
ENDIF
IFNB	<VOPort>				;; Q: Virtual out rtn defined?
	cmp	ebx,[Vid_VM_Handle]
IFNB	<FarJmpVO>
	jnz	VIOT_VO_&VOPort 		;;   Y: if virtual out, do it
ELSE
	jnz	SHORT VIOT_VO_&VOPort
ENDIF						;;   N: just drop thru to phys
ENDIF
	ENDM

;***************
;   This Macro terminates an I/O trap procedure
;	INVOCATION:
;	    IOPort = I/O port number
VIOT_End   MACRO IOPort
EndProc VIOT_&IOPort
	ENDM

;***************
;   This Macro separates out virtual input(physical input falls through)
;	INVOCATION:
;	    IOName = I/O port name
;	    FarJmpV = if present, do far jump to VIOT_VI_xxx label
VIOT_Input MACRO IOName, FarJmpV, NullPort
VIOT_In_&IOName:
IFB	<NullPort>
	cmp	ebx,[Vid_VM_Handle]
IFNB	<FarJmpV>
	jnz	VIOT_VI_&IOName
ELSE
	jnz	SHORT VIOT_VI_&IOName
ENDIF
ENDIF
	ENDM

;***************
;   This Macro exits from a virtual or physical port trap, optionally doing out
;	INVOCATION:
;	    IOName = I/O port number
;	    DoOut = if present, do byte output
;	    NoPSttClr = if present, do not reset Paradise status counter
VIOT_Out_Exit MACRO IOName, DoOut, NoPSttClr
IFNB	<DoOut>
	out	dx,al
ENDIF
IFB	<NoPSttClr>
ENDIF
	ret
	ENDM

;***************
;   This Macro exits from a physical or virtual port input trap
;	INVOCATION:
;	    IOName = I/O port name
;	    InFlag = if present, do input from port
VIOT_In_Exit MACRO IOName, DoInput, NoPSttClr
IFNB	<DoInput>
	in	al,dx
ENDIF
IFB	<NoPSttClr>
ENDIF
	ret
	ENDM

;*********************************************************************
;
;   The I/O port trap routines

;***************    Attribute controller(port 3C0 and port 3C1)
;
VIOT_Entry	3C0,3C0,,Attr
	jmp	short VIOT_PHYSO_3C0
VIOT_In_3C0:
; Note that if trapping is disabled and the index register is written to
;   and then trapping is enabled and the index is read, the value will
;   be bogus.  We don't know of any software that depends on this.
	mov	al, [edi.VDD_Stt.A_Indx]
	and	al, NOT fVAI_Indx
	VIOT_In_Exit 3C0

VIOT_Entry	3C1,3C1,,Attr
VIOT_PHYSO_3C0:
	out	dx,al
VIOT_VO_Attr:
	test	[edi.VDD_Stt.A_Indx],fVAI_Indx	    ; Q: Setting index?
	jnz	SHORT VIOT_AIndx		    ;	Y: go set it
	movzx	ecx,[edi.VDD_Stt.A_Indx]	    ;	N: it's data reg output
	test	cl, 00010000b			    ; Q: Setting palette?
	jnz	short VIOT_VOA0 		    ;	N: Access OK
	test	cl, fVAI_ScOn			    ;	Y: Q: Display on?
	jnz	SHORT VIOT_ASv1 		    ;	    Y: ignore
VIOT_VOA0:
	and	ecx, NOT fVAI_ScOn
	cmp	ecx,A_IMax			    ; Q: index valid?
	ja	SHORT VIOT_ASv1 		    ;	N: ignore
	mov	[edi.VDD_Stt.A_Pal][ecx],al	    ; Save the Attr reg. value
VIOT_ASv1:
	or	[edi.VDD_Stt.A_Indx],fVAI_Indx	    ; Attr ready for index
	jmp	SHORT VIOT_ASv2

VIOT_AIndx:
	mov	[edi.VDD_Stt.A_Indx],al
VIOT_ASv2:
	VIOT_Out_Exit	Attr

VIOT_In_3C1:
	movzx	eax, [edi.VDD_Stt.A_Indx]
	and	al, (NOT fVAI_ScOn) AND A_IMsk	    ; make sure index valid
	mov	al, [edi.VDD_Stt.A_Pal][eax]	    ; Get the Attr reg. value
	VIOT_In_Exit 3C1

VIOT_End 3C1
VIOT_End 3C0

;***************    Miscellaneous register
;
VIOT_Entry	3C2,Stat0,,Misc
	out	dx,al
VIOT_VO_Misc:
	mov	[edi.vdd_Stt.V_Misc],al 	    ; Save Misc output value

VIOT_MSv_Ret:
	VIOT_Out_Exit	Misc

;***************    Status 0 register
;
	VIOT_Input	Stat0
	VIOT_In_Exit	Stat0, DoInput
VIOT_VI_Stat0:
	mov	al,[edi.vdd_Stt.V_Stat0]
	xor	al,fstatDots+fstatEna		    ; Toggle dot stream bit
	mov	[edi.VDD_Stt.V_Stat0],al	    ; Save value of pseudo status
	VIOT_In_Exit
VIOT_End 3C2

;***************    Sequencer index
;
VIOT_Entry	3C4,SeqI,,SeqI
	out	dx,al
VIOT_VO_SeqI:
	mov	[edi.VDD_Stt.S_Indx],al
VIOT_Out_SeqIRet:
	VIOT_Out_Exit	SeqI

	VIOT_Input SeqI
	VIOT_In_Exit SeqI, DoInput
VIOT_VI_SeqI:
	mov	al, [edi.VDD_Stt.S_Indx]	    ; get virtual value
	VIOT_In_Exit

VIOT_End 3C4

;***************    Sequencer data
;

VIOT_Entry	3C5,Seq,,Seq
	movzx	ecx,[edi.VDD_Stt.S_Indx]
	cmp	cl,S_IMax			    ; Q: Valid index?
	ja	SHORT VIOT_Out_SeqRet		    ;	N: ignore the value
	or	ecx,ecx 			    ; Q: Reinitializing?
	jz	SHORT VIOT_OSeq_ModChgAL	    ;	Y: Indicate mode change
VIOT_OSeq_SaveAL:
	mov	[edi.VDD_Stt.S_Rst][ecx],al	    ; N: Save value and exit
VIOT_Out_SeqRet:
	VIOT_Out_Exit	Seq, DoOutput
VIOT_OSeq_ModChgAL:
	mov	[edi.VDD_ModeEGA],-1		    ; Invalidate mode
	jmp	VIOT_OSeq_SaveAL		    ; Save new value and exit

; Virtual output of Sequencer data register
VIOT_VO_Seq:
	movzx	ecx,[edi.VDD_Stt.S_Indx]
	cmp	cl,S_IMax			    ; Q: Valid index?
	ja	SHORT VIOT_VSEx 		    ;	N: Exit
	cmp	[edi.VDD_Stt.S_Rst][ecx],al	    ; Q: Value change?
	jz	SHORT VIOT_VSEx 		    ;	N: all done
;*******
; Process change in Sequencer register
;   AL	= value
;   EBX = VM handle
;   ECX = index(register number)
;   EDX = port address
;   EDI = VDD control block structure ptr
	mov	esi,[edi.VDD_Routine]		    ; EDX = addr of dispatch table
	call	DWORD PTR DS:[esi.Seq_Rtn_Off][ecx*4] ; call port chg handler
VIOT_VSEx:
	VIOT_Out_Exit  VSeq

	VIOT_Input Seq
	VIOT_In_Exit Seq, DoInput
VIOT_VI_Seq:
	movzx	ecx, [edi.VDD_Stt.S_Indx]
	mov	al, [edi.VDD_Stt.S_Rst][ecx]	    ; get virtual value
	VIOT_In_Exit

VIOT_End 3C5

;***************    Miscellaneous register
;
VIOT_Entry	3C6,Undef,Far,CPQ
	out	dx,al
VIOT_VO_CPQ:
	VIOT_Out_Exit	CPQ
VIOT_End 3C6

;
; IN:	DAC State Register
; OUT:	Read mode PEL address
;
VIOT_Entry	3C7,3C7,,3C7
	out	dx,al
VIOT_VO_3C7:
	movzx	eax, al
	shl	eax, 2
	lea	edx, [edi.VDD_DAC]
	add	eax, edx		; eax points to start of PEL entry
	mov	[edi.VDD_PEL_Addr], eax
	mov	[edi.VDD_PEL_Idx], 1
	mov	[edi.VDD_PEL_Mode], DAC_Read_Mode
	VIOT_Out_Exit	3C7

	VIOT_Input	3C7
	VIOT_In_Exit	3C7, DoInput
VIOT_VI_3C7:
	mov	al, [edi.VDD_PEL_Mode]
	VIOT_In_Exit	3C7

VIOT_End 3C7

;
; IN:	Write mode PEL address
; OUT:	Write mode PEL address
;
VIOT_Entry	3C8,3C8,,3C8
	out	dx,al
VIOT_VO_3C8:
	movzx	eax, al
	shl	eax, 2
	lea	edx, [edi.VDD_DAC]
	add	eax, edx		; eax points to start of PEL entry
	mov	[edi.VDD_PEL_Addr], eax
	mov	[edi.VDD_PEL_Idx], 1
	mov	[edi.VDD_PEL_Mode], DAC_Write_Mode
	VIOT_Out_Exit	3C8

	VIOT_Input	3C8
	VIOT_In_Exit	3C8, DoInput
VIOT_VI_3C8:
	mov	eax, [edi.VDD_PEL_Addr]
	lea	edx, [edi.VDD_DAC]
	sub	eax, edx
	shr	eax, 2			; al = PEL index
	VIOT_In_Exit	3C8

VIOT_End 3C8


;
; IN:	Read current PEL data byte
; OUT:	Write current PEL data byte
;
VIOT_Entry	3C9,3C9,,3C9
	out	dx, al
VIOT_VO_3C9:
	mov	esi, [edi.VDD_PEL_Addr]
	movzx	edx, [edi.VDD_PEL_Idx]
	cmp	[edi.VDD_PEL_Mode], DAC_Read_Mode ;Q: read mode?
IFDEF DEBUG
	jne	short VIOT_3C9_write_ok
	Debug_Out 'VDD: write DAC data in read mode (port 3C9)'
	jmp	short VIOT_update_DAC_ptr
VIOT_3C9_write_ok:
ELSE
	je	short VIOT_update_DAC_ptr	;  Y: skip write update
ENDIF
	mov	[esi+edx], al
	jmp	short VIOT_update_DAC_ptr

	VIOT_Input	3C9
	VIOT_In_Exit	3C9, DoInput
VIOT_VI_3C9:
	mov	esi, [edi.VDD_PEL_Addr]
	movzx	edx, [edi.VDD_PEL_Idx]
	mov	al, [esi+edx]
VIOT_update_DAC_ptr:
	cmp	edx, 3			;Q: last byte in PEL entry?
	jb	short VIOT_3C9_not_last ;   N:
	xor	edx, edx		;   Y: INC to next entry
	add	esi, 4
	push	eax			; don't stomp on the return value in AL
	lea	eax, [edi.VDD_PEL_Addr]
	cmp	esi, eax		;Q: end of DAC table?
	pop	eax
	jb	short VIOT_3C9_no_wrap	;   N:
	lea	esi, [edi.VDD_DAC]	;   Y: wrap to start of table
VIOT_3C9_no_wrap:
	mov	[edi.VDD_PEL_Addr], esi
VIOT_3C9_not_last:
	inc	edx
	mov	[edi.VDD_PEL_Idx], dl
	VIOT_In_Exit	3C9

VIOT_End 3C9

;***************    Graphics controller 2 position
;			    Constant - never saved/restored
VIOT_Entry	3CA,,,GPos2
	out	dx,al
VIOT_VO_GPos2:
	VIOT_Out_Exit	GPos2
VIOT_End 3CA

;***************    Graphics controller 1 position
;			    Constant - never saved/restored
VIOT_Entry	3CC,MiscOP_Read,,GPos1
	out	dx,al
	ret

	VIOT_Input MiscOP_Read,,
	in	al,dx
	ret
VIOT_VI_MiscOP_Read:
	mov	al,[edi.VDD_Stt.V_Misc]
	ret

VIOT_VO_GPos1:
	VIOT_Out_Exit	GPos1
VIOT_End 3CC

;***************    Graphics controller index register
;
VIOT_Entry	3CE,GrpI,,GrpI
	out	dx,al
VIOT_VO_GrpI:
	mov	[edi.VDD_Stt.G_Indx],al
	VIOT_Out_Exit	GrpI

;*******
; Graphics controller index input
	VIOT_Input GrpI
	VIOT_In_Exit GrpI, DoInput
VIOT_VI_GrpI:
	mov	al, [edi.VDD_Stt.G_Indx]	    ; get virtual value
	VIOT_In_Exit

VIOT_End 3CE

;***************    Graphics controller data register
;
VIOT_Entry	3CF,Grp,,Grp
	out	dx,al
	movzx	ecx,[edi.VDD_Stt.G_Indx]

	cmp	cl,G_IMax		;Q: Valid index?
	jbe	Short VIOT_GrpGo	;   N: ignore the value

	cmp	cl,040h 		;Q: Check for special COMPAQ range
	jb	Short VIOT_GrpEx	;   N: skip out

	cmp	cl,060h 		;Q: Check for range 40-5Fh
	jae	Short VIOT_GrpEx	;   N: skip out

	mov	[edi.VDD_Stt.VDD_CPQGrp][ecx-40h],al ;
	jmp	Short VIOT_GrpEx	;

VIOT_GrpGo:

IFDEF DEBUG
	cmp	cl, 8
	jbe	short VIOT_rp_1
	Trace_Out "Grp ctlr weird index: OUT #dx,#al  IDX=#cl"
ENDIF
VIOT_rp_1:

	mov	[edi.VDD_Stt.G_SetRst][ecx],al	    ; Save new value
VIOT_GrpEx:
	VIOT_Out_Exit	Grp

; Virtual output of Graphics controller data register
VIOT_VO_Grp:

	movzx	ecx,[edi.VDD_Stt.G_Indx]

	cmp	cl,G_IMax		; Q: Valid index?
	jbe	SHORT VIOT_rp_2 	;	N: Exit

	cmp	cl,040h 		;Q: Check for special COMPAQ range
	jb	VIOT_GrpEx		;   N: skip out

	cmp	cl,060h 		;Q: Check for range 40-5Fh
	jae	VIOT_GrpEx		;   N: skip out

	mov	[edi.VDD_Stt.VDD_CPQGrp][ecx-40h],al ;
	jmp	VIOT_GrpEx		;

VIOT_rp_2:
	cmp	[edi.VDD_Stt.G_SetRst][ecx],al	    ; Q: Did register chg?
	jz	SHORT VIOT_GrpEx		    ;	N: All done
;*******
; Process change in Graphics ctrlr register
;   AL	= value
;   EBX = VM handle
;   ECX = index(register number)
;   EDX = port address
;   ESI = VDD control block structure ptr
	mov	esi,[edi.VDD_Routine]		    ; EBP = addr of dsptch table
	call	DWORD PTR DS:[esi][ecx*4]	    ; Execute routine
	jmp	VIOT_GrpEx

;*******
; Graphics controller data input
	VIOT_Input Grp
	VIOT_In_Exit Grp, DoInput
VIOT_VI_Grp:
	movzx	ecx, [edi.VDD_Stt.G_Indx]

	cmp	cl,G_IMax		;Q: Valid index?
	jbe	SHORT VIOT_rp_3 	;   Y: Go get value

	mov	al,0FFh 		; Default to bad port value

	cmp	cl,040h 		;Q: Check for special COMPAQ range
	jb	VIOT_GrpEx		;   N: skip out

	cmp	cl,060h 		;Q: Check for range 40-5Fh
	jae	VIOT_GrpEx		;   N: skip out

	mov	al,[edi.VDD_Stt.VDD_CPQGrp][ecx-40h] ;
	jmp	SHORT VIOT_GrpEx	;

VIOT_rp_3:
	mov	al, [edi.VDD_Stt.G_SetRst][ecx]     ; get virtual value
	VIOT_In_Exit

VIOT_End 3CF

;***************     CRT controller index register
;
VIOT_Entry	3D4,CRTI,,CRTI
	out	dx,al
VIOT_VO_CRTI:
	mov	[edi.VDD_Stt.C_Indx],al 	    ; Save curr index reg value
	VIOT_Out_Exit	CRTI

;*******
; CRTC index input
	VIOT_Input CRTI
	VIOT_In_Exit CRTI, DoInput
VIOT_VI_CRTI:
	mov	al, [edi.VDD_Stt.C_Indx]	    ; get virtual value
	VIOT_In_Exit

VIOT_End 3D4

;***************     CRT controller data register
;
VIOT_Entry	3D5,CRT,,CRT
	out	dx,al
VIOT_VO_CRT:
	movzx	ecx,[edi.VDD_Stt.C_Indx]	    ; ECX = index
VIOT_VO_CRT0:
	cmp	cl,C_IMax			    ; Q: Valid index?
	ja	SHORT VIOT_CSvEx		    ;	N: ignore the value
VIOT_CSv0:
	cmp	cl,7				    ; Check for index 0 - 7
	ja	Short VIOT_Not0_7		    ; Jump if not index 0 - 7

	test	[edi.VDD_Stt.CRTC][11h],80h	    ; Check for write protected
	jnz	Short VIOT_CSvEx		    ; Jump if write protected

VIOT_Not0_7:
	mov	[edi.VDD_Stt.CRTC][ecx],al
VIOT_CSvSaved:
	mov	al,BYTE PTR CModeTab[ecx]	    ; If change in mode, flag it
	or	[edi.VDD_ModeEGA],al

VIOT_CSvEx:
	VIOT_Out_Exit	CRT

CModeTab    LABEL BYTE				    ; -1 for each reg that
	DB  -1,-1,-1,-1,-1,-1,-1,-1		    ;	    affects the mode
	DB  -1,-1, 0, 0,-1,-1, 0, 0		    ; 0 for reg that doesn't
	DB  -1,-1,-1,-1,-1,-1,-1,-1,-1
	DB  CL_Resvd DUP (0)
.errnz	($-CModeTab)-(C_IMax+1)

;*******
; CRTC data input
	VIOT_Input CRT
	VIOT_In_Exit CRT, DoInput
VIOT_VI_CRT:
	movzx	ecx, [edi.VDD_Stt.C_Indx]
;;; IFNDEF VGA	    ALLOW READ OF ALL EGA REGISTERS!
; Allow reading some of the EGA registers, 0Ch to 11h only
;;;	cmp	cx,0Ch
;;;	jb	SHORT VIOT_VI_CRT_WriteOnly
;;;	cmp	cx,011h
;;;	ja	SHORT VIOT_VI_CRT_WriteOnly
;;;	jmp	SHORT VIOT_VI_CRT_OK
;;;VIOT_VI_CRT_WriteOnly:
;;;	in	al,dx
;;;	ret
;;;VIOT_VI_CRT_OK:
;;; ENDIF
	mov	al, [edi.VDD_Stt.CRTC][ecx]	    ; get virtual value
	VIOT_In_Exit

VIOT_End 3D5

;***************    Feature controller output/Status 1 input
;
VIOT_Entry	3DA,Stat1,,Feat
	out	dx,al
VIOT_VO_Feat:
	VIOT_Out_Exit	Feat

;***************    Status 1 input
;
	VIOT_Input	Stat1
	or	[edi.VDD_Stt.A_Indx],fVAI_Indx	    ; Attr ready for index
; Even for VM's with focus, we need to fake the status because some software
;   will end up looping on this forever since interrupts and scheduling of
;   VMs may make the software not ever detect the start of VRTC.  Note that
;   this algorithm has been tuned to work with all known popular software.
;;;;	VIOT_In_Exit	Stat1, DoInput
VIOT_VI_Stat1:
; N Times On, M Times Toggle Algorithm:
	mov	al,[edi.VDD_Stt.V_Stat1]	    ; Get value of pseudo status
	cmp	[edi.VDD_VertCnt],0		    ; Q: In Simulated VRTC?
	je	short VIVS_NotVert		    ;	N: continue
	dec	[edi.VDD_VertCnt]		    ;	Y: count down retrace
	jmp	SHORT VIVS_Merge
VIVS_NotVert:
	dec	[edi.VDD_HorizCnt]		    ; count down horiz
	jz	short VIVS_EndHoriz		    ; End of period
; Note Most General Algorithm would have duration counter for horizontal here
	xor	al,fstatDots+fstatEna		    ; Toggle dot stream bit
	jmp	SHORT VIVS_SaveMerge
VIVS_EndHoriz:
	mov	[edi.VDD_VertCnt],VDD_VERT_PERIOD
	mov	[edi.VDD_HorizCnt],VDD_HORIZ_PERIOD
	or	al,fstatDots+fstatEna		    ; Retrace Active Bits ON
VIVS_SaveMerge:
	mov	[edi.VDD_Stt.V_Stat1],al	    ; Save val of pseudo status
VIVS_Merge:
	mov	cl,al
	in	al,dx
	and	al,not CGA_Stat_IVal
	or	al,cl
	or	[edi.VDD_Stt.A_Indx],fVAI_Indx	    ; Attr ready for index
	VIOT_In_Exit
VIOT_End 3DA

;***************    Light pen reset
;
VIOT_Entry	3DB,,,LPenR
	out	dx,al
VIOT_VO_LPenR:
	VIOT_Out_Exit	LPenR
VIOT_End 3DB

;***************    Light pen set
;
VIOT_Entry	3DC,,,LPenS
	out	dx,al
VIOT_VO_LPenS:
	VIOT_Out_Exit	LPenS
VIOT_End 3DC

;***************    DAC control registers
;
VIOT_Entry	13C8,13C8,,13C8

	mov	[edi.VDD_Stt.VDD_CPQDAC1],al
	VIOT_Out_Exit	13C8,DoOut

VIOT_VO_13C8:
	mov	[edi.VDD_Stt.VDD_CPQDAC1],al
VIOT_DACOutEx:
	VIOT_Out_Exit	13C8

	VIOT_Input	13C8
	VIOT_In_Exit	13C8,DoInput

VIOT_VI_13C8:
	mov	al,[edi.VDD_Stt.VDD_CPQDAC1]
Viot_DACInEx:
	VIOT_In_Exit	13C8
VIOT_End 13C8

VIOT_Entry	13C9,13C9,,13C9

	mov	[edi.VDD_Stt.VDD_CPQDAC2],al
	VIOT_Out_Exit	13C9,DoOut

VIOT_VO_13C9:
	mov	[edi.VDD_Stt.VDD_CPQDAC2],al
	VIOT_Out_Exit	13C9

	VIOT_Input	13C9
	VIOT_In_Exit	13C9,DoInput

VIOT_VI_13C9:
	mov	al,[edi.VDD_Stt.VDD_CPQDAC2]
	VIOT_In_Exit	13C9
VIOT_End 13C9

;***************    Bitblt source address registers
;
VIOT_Entry	23C0,23C0,,23C0

	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_SRC][0],al
	VIOT_Out_Exit	23C0,DoOut

VIOT_VO_23C0:
	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_SRC][0],al
VIOT_SrcOutEx:
	VIOT_Out_Exit	23C0

	VIOT_Input	23C0
	VIOT_In_Exit	23C0,DoInput

VIOT_VI_23C0:
	mov	al,Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_SRC][0]
Viot_SrcInEx:
	VIOT_In_Exit	23C0
VIOT_End 23C0

VIOT_Entry	23C1,23C1,,23C1

	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_SRC][1],al
	VIOT_Out_Exit	23C1,DoOut

VIOT_VO_23C1:
	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_SRC][1],al
	VIOT_Out_Exit	23C1

	VIOT_Input	23C1
	VIOT_In_Exit	23C1,DoInput

VIOT_VI_23C1:

	mov	al,Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_SRC][1]
	VIOT_In_Exit	23C1
VIOT_End 23C1

;***************    Bitblt bitmap width register
;
VIOT_Entry	23C2,23C2,,23C2

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_WIDTH],al
	VIOT_Out_Exit	23C2,DoOut

VIOT_VO_23C2:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_WIDTH],al
VIOT_WidOutEx:
	VIOT_Out_Exit	23C2

	VIOT_Input	23C2
	VIOT_In_Exit	23C2,DoInput

VIOT_VI_23C2:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_WIDTH]
Viot_WidInEx:
	VIOT_In_Exit	23C2
VIOT_End 23C2

;***************    Bitblt bitmap height registers
;
VIOT_Entry	23C4,23C4,,23C4

	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_HEIGHT][0],al
	VIOT_Out_Exit	23C4,DoOut

VIOT_VO_23C4:
	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_HEIGHT][0],al
VIOT_HgtOutEx:
	VIOT_Out_Exit	23C4

	VIOT_Input	23C4
	VIOT_In_Exit	23C4,DoInput

VIOT_VI_23C4:
	mov	al,Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_HEIGHT][0]
Viot_HgtInEx:
	VIOT_In_Exit	23C4
VIOT_End 23C4

VIOT_Entry	23C5,23C5,,23C5

	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_HEIGHT][1],al
	VIOT_Out_Exit	23C5,DoOut

VIOT_VO_23C5:
	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_HEIGHT][1],al
	VIOT_Out_Exit	23C5

	VIOT_Input	23C5
	VIOT_In_Exit	23C5,DoInput

VIOT_VI_23C5:
	mov	al,Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_HEIGHT][1]
	VIOT_In_Exit	23C5
VIOT_End 23C5

;***************    Bitblt bitmap pitch registers
;
VIOT_Entry	23CA,23CA,,23CA

	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_PITCH][0],al
	VIOT_Out_Exit	23CA,DoOut

VIOT_VO_23CA:
	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_PITCH][0],al
VIOT_PthOutEx:
	VIOT_Out_Exit	23CA

	VIOT_Input	23CA
	VIOT_In_Exit	23CA,DoInput

VIOT_VI_23CA:
	mov	al,Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_PITCH][0]
Viot_PthInEx:
	VIOT_In_Exit	23CA
VIOT_End 23CA

VIOT_Entry	23CB,23CB,,23CB

	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_PITCH][1],al
	VIOT_Out_Exit	23CB,DoOut

VIOT_VO_23CB:
	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_PITCH][1],al
	VIOT_Out_Exit	23CB

	VIOT_Input	23CB
	VIOT_In_Exit	23CB,DoInput

VIOT_VI_23CB:
	mov	al,Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_PITCH][1]
	VIOT_In_Exit	23CB
VIOT_End 23CB

;***************    Bitblt destination address registers
;
VIOT_Entry	23CC,23CC,,23CC

	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_DEST][0],al
	VIOT_Out_Exit	23CC,DoOut

VIOT_VO_23CC:
	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_DEST][0],al
VIOT_DestOutEx:
	VIOT_Out_Exit	23CC

	VIOT_Input	23CC
	VIOT_In_Exit	23CC,DoInput

VIOT_VI_23CC:
	mov	al,Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_DEST][0]
Viot_DestInEx:
	VIOT_In_Exit	23CC
VIOT_End 23CC

VIOT_Entry	23CD,23CD,,23CD

	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_DEST][1],al
	VIOT_Out_Exit	23CD,DoOut

VIOT_VO_23CD:
	mov	Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_DEST][1],al
	VIOT_Out_Exit	23CD

	VIOT_Input	23CD
	VIOT_In_Exit	23CD,DoInput

VIOT_VI_23CD:
	mov	al,Byte Ptr [edi.VDD_Stt.VDD_CPQBLT.BLT_DEST][1]
	VIOT_In_Exit	23CD
VIOT_End 23CD

;***************    Bitblt start mask register
;
VIOT_Entry	33C0,33C0,,33C0

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_START],al
	VIOT_Out_Exit	33C0,DoOut

VIOT_VO_33C0:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_START],al
VIOT_StrtOutEx:
	VIOT_Out_Exit	33C0

	VIOT_Input	33C0
	VIOT_In_Exit	33C0,DoInput

VIOT_VI_33C0:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_START]
Viot_StrtInEx:
	VIOT_In_Exit	33C0
VIOT_End 33C0

;***************    Bitblt end mask register
;
VIOT_Entry	33C1,33C1,,33C1

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_END],al
	VIOT_Out_Exit	33C1,DoOut

VIOT_VO_33C1:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_END],al
VIOT_EndOutEx:
	VIOT_Out_Exit	33C1

	VIOT_Input	33C1
	VIOT_In_Exit	33C1,DoInput

VIOT_VI_33C1:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_END]
Viot_EndInEx:
	VIOT_In_Exit	33C1
VIOT_End 33C1

;***************    Bitblt raster operation 3 register
;
VIOT_Entry	33C2,33C2,,33C2

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP3],al
	VIOT_Out_Exit	33C2,DoOut

VIOT_VO_33C2:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP3],al
VIOT_Rop3OutEx:
	VIOT_Out_Exit	33C2

	VIOT_Input	33C2
	VIOT_In_Exit	33C2,DoInput

VIOT_VI_33C2:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP3]
Viot_Rop3InEx:
	VIOT_In_Exit	33C2
VIOT_End 33C2

;***************    Bitblt raster operation 2 register
;
VIOT_Entry	33C3,33C3,,33C3

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP2],al
	VIOT_Out_Exit	33C3,DoOut

VIOT_VO_33C3:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP2],al
VIOT_Rop2OutEx:
	VIOT_Out_Exit	33C3

	VIOT_Input	33C3
	VIOT_In_Exit	33C3,DoInput

VIOT_VI_33C3:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP2]
Viot_Rop2InEx:
	VIOT_In_Exit	33C3
VIOT_End 33C3

;***************    Bitblt raster operation 1 register
;
VIOT_Entry	33C4,33C4,,33C4

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP1],al
	VIOT_Out_Exit	33C4,DoOut

VIOT_VO_33C4:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP1],al
VIOT_Rop1OutEx:
	VIOT_Out_Exit	33C4

	VIOT_Input	33C4
	VIOT_In_Exit	33C4,DoInput

VIOT_VI_33C4:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP1]
Viot_Rop1InEx:
	VIOT_In_Exit	33C4
VIOT_End 33C4

;***************    Bitblt raster operation 0 register
;
VIOT_Entry	33C5,33C5,,33C5

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP0],al
	VIOT_Out_Exit	33C5,DoOut

VIOT_VO_33C5:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP0],al
VIOT_Rop0OutEx:
	VIOT_Out_Exit	33C5

	VIOT_Input	33C5
	VIOT_In_Exit	33C5,DoInput

VIOT_VI_33C5:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP0]
Viot_Rop0InEx:
	VIOT_In_Exit	33C5
VIOT_End 33C5

;***************    Raster Operation register (All)
;
VIOT_Entry	33C7,,,33C7
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP0],al
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP1],al
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP2],al
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP3],al
	VIOT_Out_Exit	33C7,DoOut

VIOT_VO_33C7:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP0],al
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP1],al
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP2],al
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP3],al
	VIOT_Out_Exit	33C7

VIOT_VI_33C7:
	VIOT_In_Exit	33C7
VIOT_End 33C7

;***************    Bitblt rotation register
;
VIOT_Entry	33C8,33C8,,33C8

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROT],al
	VIOT_Out_Exit	33C8,DoOut

VIOT_VO_33C8:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROT],al
VIOT_RotOutEx:
	VIOT_Out_Exit	33C8

	VIOT_Input	33C8
	VIOT_In_Exit	33C8,DoInput

VIOT_VI_33C8:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_ROT]
Viot_RotInEx:
	VIOT_In_Exit	33C8
VIOT_End 33C8

;***************    Bitblt skew mask register

VIOT_Entry	33C9,33C9,,33C9

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_SKEW],al
	VIOT_Out_Exit	33C9,DoOut

VIOT_VO_33C9:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_SKEW],al
VIOT_SkewOutEx:
	VIOT_Out_Exit	33C9

	VIOT_Input	33C9
	VIOT_In_Exit	33C9,DoInput

VIOT_VI_33C9:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_SKEW]
Viot_SkewInEx:
	VIOT_In_Exit	33C9
VIOT_End 33C9

;***************    Bitblt plane 0 register (Pattern)

VIOT_Entry	33CA,33CA,,33CA

	mov	ah,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE0]
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE0_SEC],ah
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE0],al
	VIOT_Out_Exit	33CA,DoOut

VIOT_VO_33CA:

	mov	ah,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE0]
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE0_SEC],ah
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE0],al
VIOT_Pln0OutEx:
	VIOT_Out_Exit	33CA

	VIOT_Input	33CA
	VIOT_In_Exit	33CA,DoInput

VIOT_VI_33CA:

	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE0]
Viot_Pln0InEx:
	VIOT_In_Exit	33CA
VIOT_End 33CA

;***************    Bitblt plane 1 register (Pattern)

VIOT_Entry	33CB,33CB,,33CB

	mov	ah,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE1]
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE1_SEC],ah
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE1],al
	VIOT_Out_Exit	33CB,DoOut

VIOT_VO_33CB:

	mov	ah,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE1]
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE1_SEC],ah
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE1],al
VIOT_Pln1OutEx:
	VIOT_Out_Exit	33CB

	VIOT_Input	33CB
	VIOT_In_Exit	33CB,DoInput

VIOT_VI_33CB:

	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE1]
Viot_Pln1InEx:
	VIOT_In_Exit	33CB
VIOT_End 33CB

;***************    Bitblt plane 2 register (Pattern)

VIOT_Entry	33CC,33CC,,33CC

	mov	ah,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE2]
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE2_SEC],ah
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE2],al
	VIOT_Out_Exit	33CC,DoOut

VIOT_VO_33CC:

	mov	ah,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE2]
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE2_SEC],ah
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE2],al
VIOT_Pln2OutEx:
	VIOT_Out_Exit	33CC

	VIOT_Input	33CC
	VIOT_In_Exit	33CC,DoInput

VIOT_VI_33CC:

	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE2]
Viot_Pln2InEx:
	VIOT_In_Exit	33CC
VIOT_End 33CC

;***************    Bitblt plane 3 register (Pattern)

VIOT_Entry	33CD,33CD,,33CD

	mov	ah,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE3]
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE3_SEC],ah
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE3],al
	VIOT_Out_Exit	33CD,DoOut

VIOT_VO_33CD:

	mov	ah,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE3]
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE3_SEC],ah
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE3],al
VIOT_Pln3OutEx:
	VIOT_Out_Exit	33CD

	VIOT_Input	33CD
	VIOT_In_Exit	33CD,DoInput

VIOT_VI_33CD:

	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_PLANE3]
Viot_Pln3InEx:
	VIOT_In_Exit	33CD
VIOT_End 33CD

;***************    Bitblt command control registers

VIOT_Entry	33CE,33CE,,33CE

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_CMD0],al
	VIOT_Out_Exit	33CE,DoOut

VIOT_VO_33CE:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_CMD0],al
VIOT_Cmd0OutEx:
	VIOT_Out_Exit	33CE

	VIOT_Input	33CE
	VIOT_In_Exit	33CE,DoInput

VIOT_VI_33CE:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_CMD0]
Viot_Cmd0InEx:
	VIOT_In_Exit	33CE
VIOT_End 33CE

VIOT_Entry	33CF,33CF,,33CF

	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_CMD1],al
	VIOT_Out_Exit	33CF,DoOut

VIOT_VO_33CF:
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_CMD1],al
VIOT_Cmd1OutEx:
	VIOT_Out_Exit	33CF

	VIOT_Input	33CF
	VIOT_In_Exit	33CF,DoInput

VIOT_VI_33CF:
	mov	al,[edi.VDD_Stt.VDD_CPQBLT.BLT_CMD1]
Viot_Cmd1InEx:
	VIOT_In_Exit	33CF
VIOT_End 33CF

;***************    Control 1 register
;
VIOT_Entry	63CA,63CA,,63CA

	mov	[edi.VDD_Stt.VDD_CPQCTRL1],al
	VIOT_Out_Exit	63CA,DoOut

VIOT_VO_63CA:
	mov	[edi.VDD_Stt.VDD_CPQCTRL1],al
VIOT_CtrlOutEx:
	VIOT_Out_Exit	63CA

	VIOT_Input	63CA
	VIOT_In_Exit	63CA,DoInput

VIOT_VI_63CA:
	mov	al,[edi.VDD_Stt.VDD_CPQCTRL1]
Viot_CtrlInEx:
	VIOT_In_Exit	63CA
VIOT_End 63CA

;***************    Palette control register
;
VIOT_Entry	83C6,83C6,,83C6
	mov	[edi.VDD_Stt.VDD_CPQPAL],al
	VIOT_Out_Exit	83C6,DoOut

VIOT_VO_83C6:
	mov	[edi.VDD_Stt.VDD_CPQPAL],al
	VIOT_Out_Exit	83C6

;VIOT_In_83C6: defined in the following macro reference
	VIOT_Input 83C6
	VIOT_In_Exit	83C6,DoInput

VIOT_VI_83C6:
	mov	al,[edi.VDD_Stt.VDD_CPQPAL] ; get virtual value
	VIOT_In_Exit	83C6
VIOT_End 83C6

;*****************************************************************************
; VOT_Vx_xxxx	   Output trap on Sequencer and Graphics controller ports
;
;DESCRIPTION:
;	These routines are invoked when a VM with a virtual display attempts
;	to modify certain sequencer or graphics controller registers.  The
;	modifications may force the VDD into a different state.
;	If a state transition is detected, all of the video pages are marked
;	not present.  When a page fault occurs, the actual state is determined
;	and the memory and trap dispatch table is set up at that point.
;
;ENTRY: EBX = handle of VM that attempted to do output
;	AL = byte to output to port.
;	ECX = Sequencer or Graphics controller index
;	EDX = I/O port address
;
;EXIT:	none
;
;USES:	flags, ESI
;
;*******
; Sequencer registers we don't care about
BeginProc VOT_VS_Fin,High_Freq

	mov	[edi.VDD_Stt.S_Rst][ecx],al	    ; Save new value
	ret
EndProc VOT_VS_Fin

;*******
; Sequencer write plane mask
BeginProc VOT_VS_Mask,High_Freq

	push	eax
	mov	ah,0Fh
	jmp	SHORT VOT_VS_ChkBits
EndProc VOT_VS_Mask

;*******
; Sequencer memory mode
BeginProc VOT_VS_MMode,High_Freq

	push	eax
	mov	ah,6
;	jmp	VOT_VS_ChkBits
IF2
.errnz	$-VOT_VS_ChkBits
ENDIF

VOT_VS_ChkBits:
	and	al,ah
	and	ah,[edi.VDD_Stt.S_Rst][ecx]
	cmp	ah,al				    ; Q: signficant bits change?
	pop	eax
	jz	SHORT VOT_VS_Done		    ;	N: no state change

	mov	[edi.VDD_ModeEGA],-1		    ;	Y: Invalidate mode
	mov	[edi.VDD_Stt.S_Rst][ecx],al	    ; Save new value
	jmp	VDD_Mem_Valid			    ; Disable mem if not valid
VOT_VS_Done:
	mov	[edi.VDD_Stt.S_Rst][ecx],al	    ; Save new value
	ret
EndProc VOT_VS_MMode

;*******
; Graphics controller don't care values - save and return
BeginProc VOT_VG_Fin,High_Freq

	mov	[edi.VDD_Stt.G_SetRst][ecx],al
	ret
EndProc VOT_VG_Fin

;*******
; Graphics controller Set/Reset enable
BeginProc VOT_VG_SREna,High_Freq

	mov	[edi.VDD_Stt.G_SetRst][ecx],al	    ; Save new value
	test	al,0Fh				    ; Q: Set/Reset enabled?
	jnz	VDD_Mem_Disable 		    ;	Y: Force VM to 2nd EGA
	ret
EndProc VOT_VG_SREna

;*******
; Graphics controller data rotate and logical operations
BeginProc VOT_VG_Func,High_Freq

	mov	[edi.VDD_Stt.G_SetRst][ecx],al	    ; Save new value
	test	al,1Fh				    ; Q: Any raster OPs?
	jnz	VDD_Mem_Disable 		    ;	Y: Force VM to 2nd EGA
	ret
EndProc VOT_VG_Func

;*******
; Graphics controller data write mask(CPU data vs. latch)
BeginProc VOT_VG_Mask,High_Freq

	mov	[edi.VDD_Stt.G_SetRst][ecx],al	    ; Save new value
	cmp	al,0FFh 			    ; Q: Any bits masked?
	jnz	VDD_Mem_Disable 		    ;	Y: Force VM to 2nd EGA
	ret
EndProc VOT_VG_Mask

;*******
; Graphics controller data rotate and logical operations
BeginProc VOT_VG_Mode,High_Freq

	mov	[edi.VDD_Stt.G_SetRst][ecx],al	    ; Save new value
	test	al,1Bh				    ; Q: Read & write mode 0?
	jnz	VDD_Mem_Disable 		    ;	N: Force VM to 2nd EGA
	ret
EndPRoc VOT_VG_Mode

;*******
; Graphics controller read plane select
BeginProc VOT_VG_MSlct,High_Freq

	push	eax
	mov	ah,01fh 			    ; Check sig bits
	jmp	SHORT VOT_VG_ChkBits
EndProc VOT_VG_MSlct

;*******
; Graphics controller VRAM start and odd/even chaining
BeginProc VOT_VG_Misc,High_Freq

	push	eax
	mov	ah,0Eh				    ; Check sig bits
;	jmp	SHORT VOT_VG_ChkBits
IF2
.errnz	$-VOT_VG_ChkBits
ENDIF

VOT_VG_ChkBits:
	and	al,ah
	and	ah,[edi.VDD_Stt.G_SetRst][ecx]
	cmp	ah,al				    ; Q: signficant bits change?
	pop	eax
	mov	[edi.VDD_Stt.G_SetRst][ecx],al
	jnz	VDD_Mem_Valid			    ;	Y: disbl mem if invalid
	ret
EndProc VOT_VG_Misc


;*****************************************************************************
; VOT_2x_xxxx	   Output trap on Sequencer and Graphics controller ports
;
;DESCRIPTION:
;	These routines are invoked when a VM with the "2nd EGA" attempts
;	to modify certain sequencer or graphics controller registers.
;	They allow certain otuputs to occur to the physical device, preserving
;	certain bits and do not allow other outputs to occur. In any case,
;	all values are saved.  Note that the memory at A0000 is mapped to
;	physical A8000 memory when the VM is installed in the "2nd EGA"
;
;ENTRY: EBX = handle of VM that attempted to do output
;	AL = byte to output to port.
;	ECX = Sequencer or Graphics controller index
;	EDX = I/O port address
;
;EXIT:
;
;USES:	flags
;
;CALLS: none
;
;ASSUMES:
;

;*******
; Sequencer write plane mask, allow all bits through
BeginProc VOT_2S_Mask,High_Freq

	xchg	ecx,eax
	dec	edx
	out	dx,al				    ; Output index
	inc	edx
	xchg	eax,ecx
	out	dx,al
	mov	[edi.VDD_Stt.S_Rst][ecx],al	    ; Save new value
	ret
EndProc VOT_2S_Mask

;*******
; Sequencer memory mode
BeginProc VOT_2S_MMode,High_Freq

	xchg	ecx,eax 			    ; AL = index, CL = value
	dec	edx
	out	dx,al				    ; Output index register
	inc	edx
	xchg	ecx,eax 			    ; ECX = index, AL = value
	mov	[edi.VDD_Stt.S_Rst][ecx],al	    ; Save new value
	mov	esi,[Vid_VM_Handle]
	add	esi,[VDD_CB_Off]
	and	al,0FEh 			    ; strip CRT font select bit
	mov	cl,[esi.VDD_Stt.S_MMode]
	and	cl,1
	or	al,cl				    ; Add bit from focus VM
	out	dx,al				    ; Output data register
	ret
EndProc VOT_2S_MMode

;*******
; Graphics controller Set/Reset, Set/Reset enable, Color Compare, Func,
;	Read plane select, Color Don't care, Bit mask
BeginProc VOT_2G_DoIt,High_Freq

	xchg	ecx,eax 			    ; AL = index, CL = value
	dec	edx
	out	dx,al				    ; Output index register
	inc	edx
	xchg	ecx,eax
	mov	[edi.VDD_Stt.G_SetRst][ecx],al	    ; Save new value
	out	dx,al				    ; Output data register
	ret
EndProc VOT_2G_DoIt

;*******
; Graphics controller VRAM start and chaining - preserve text/graphic bit
BeginProc VOT_2G_Misc,High_Freq

	xchg	ecx,eax 			    ; AL = index, CL = value
	dec	edx
	out	dx,al				    ; Output index register
	inc	edx
	xchg	ecx,eax
	mov	[edi.VDD_Stt.G_SetRst][ecx],cl	    ; Save new value
	mov	esi,[Vid_VM_Handle]
	add	esi,[VDD_CB_Off]
	and	cl,0FEh 			    ; strip CRT txt/graphics bit
	mov	al,[esi.VDD_Stt.G_Misc]
	and	al,1				    ; Add in bit from focus VM
	or	al,cl
	out	dx,al
	jmp	VDD_Mem_Valid			    ; Disable mem if not valid
EndProc VOT_2G_Misc

;*******
; Graphics controller mode - preserve CRTC odd/even bits bit
BeginProc VOT_2G_Mode,High_Freq

	xchg	ecx,eax 			    ; AL = index, CL = value
	dec	edx
	out	dx,al				    ; Output index register
	inc	edx
	xchg	ecx,eax
	mov	[edi.VDD_Stt.G_SetRst][ecx],al	    ; Save new value
	mov	esi,[Vid_VM_Handle]
	add	esi,[VDD_CB_Off]
	and	al,0DFh 			    ; strip odd/even bits bit
	mov	cl,[esi.VDD_Stt.G_Mode]
	and	cl,20h				    ; Add in bit from focus VM
	or	al,cl
	out	dx,al
	ret
EndProc VOT_2G_Mode

VxD_CODE_ENDS

	END
