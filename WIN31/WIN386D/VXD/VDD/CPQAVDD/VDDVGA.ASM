       TITLE   VDD - Virtual Display Device for VGA   version 2.10  2/88
;******************************************************************************
;
; VDDVGA - VGA routines for VDD
;
;   Author: MDW
;
;   (C) Copyright MICROSOFT Corp. 1986, 1987, 1988
;
;   February, 1988
;
;DESCRIPTION:
;	This module has the VGA specific routines for VDD
;
;COMPILE:
;..\..\tools\masm5 -t -Mx -DEGA -DDEBUG -I..\..\INCLUDE -p vddvga.asm;
;
;******************************************************************************


	.386p

	INCLUDE VMM.inc
	INCLUDE ega.inc
	INCLUDE debug.inc

	INCLUDE vga.inc

;******************************************************************************
; EXTRN routines
;
VxD_CODE_SEG
	EXTRN	VDD_Get_Mode:NEAR
	EXTRN	VDD_Mem_Chg:NEAR
VxD_CODE_ENDS

;******************************************************************************
; EXTRN data
;
VxD_DATA_SEG
	Extern_vgVDD
	EXTRN	VDD_CB_Off:DWORD

	EXTRN	Cpq_Flags:BYTE

VxD_DATA_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   VDD_Init_DAC
;
;   DESCRIPTION:    initialize the DAC table with <index, 0, 0, 0> for each
;		    of the 256 entries
;
;   ENTRY:	    EDI = VDD CB ptr
;
;   EXIT:	    table is initialized
;
;   USES:	    flags
;
;==============================================================================

BeginProc VDD_Init_DAC, PUBLIC

	push	ecx
	push	esi
	mov	ecx, 256

	xor	esi, esi
init_dac_lp:
	mov	[esi*4][edi.VDD_DAC], esi
	inc	esi
	loop	init_dac_lp

	lea	esi, [edi.VDD_DAC]
	mov	[edi.VDD_PEL_Addr], esi
	mov	[edi.VDD_PEL_Idx], 1
	mov	[edi.VDD_PEL_Mode], DAC_Read_Mode

	pop	esi
	pop	ecx
	ret

EndProc VDD_Init_DAC


;******************************************************************************
;VDD_SaveCtlr	    Save any controller state not trapped
;
;DESCRIPTION: Saves the state of the VGA by reading the registers.  Registers
;	    that are trapped are not saved here. Note that background VMs and
;	    windowed VM are trapped and VM1 has a constant state. Note that the
;	    VDD_VGA_Savexxxx routines must be called in specific order.
;	    Specifically, CRTC, Graphics, Sequencer, Misc and Attribute.
;
;ENTRY: [VM_HandleRun] = VM currently running in VGA
;	Carry set for complete save
;	NOT Carry for
;
;EXIT:	VGA index registers restored, VDD_Stt structure modified
;
;USES:	none
;
;CALLS: VDD_VGA_Savexxxx routines
;
;ASSUMES:
;
BeginProc VDD_SaveCtlr, PUBLIC

	pushad
	pushfd
	mov	ebx,[Vid_VM_HandleRun]
	Queue_Out "VDD_SaveCtlr #ebx"
	Assert_VM_Handle ebx
	cmp	ebx,[Vid_VM_Handle]		; Q: Attached VM?
	jnz	VSV_Exit			;   N: Backgrnd VMs are trapped
	mov	edi,ebx
	add	edi,[VDD_CB_Off]
	cld

; Make sure video enabled
	mov	edx,pVGAEna
	push	edx
	in	al,dx
	IO_Delay
	mov	[edi.VDD_STT.V_VGAEna],al
	or	al,fVGAEna			; Make sure enable is true
	out	dx,al
	IO_Delay

	call	VDD_VGA_SaveMisc		; Save Feat, Misc etc.

	Set3DxPorts

	call	VDD_VGA_SaveCRTC		; Save CRTC
	call	VDD_VGA_SaveGrp 		; Save Graphics controller
	call	VDD_VGA_SaveSeq 		; Save Sequencer
	call	VDD_VGA_SaveBlt 		; Save Bitblt engine
	call	VDD_VGA_SaveAries		; Save Aries registers
	mov	[edi.VDD_ModeEGA],-1

	test	[Vid_Flags], fVid_DOff		;Q: display off?
	jz	SHORT VSV_Partial		;   N: Partial save

;*!A - insertion begins
	push	edx			;must not tamper where we know not what
	push	eax			;   we do.

	mov	dx,pPalCtrl		;get the additional palette controls
	in	al,dx			;
	mov	[edi.VDD_Stt.VDD_CPQPAL],al ;

	pop	eax			;and resurrect dead regs.
	pop	edx			;
;*!A - insertion ends

	call	VDD_VGA_SaveDAC 		;   Y: Save DAC &
	call	VDD_VGA_SaveAttr		;      Attribute controller

VSV_Partial:
	call	VDD_Get_Mode

	Rest3?xPorts [edi.VDD_Stt.V_Misc]	; Restore 3Dx/3Bx addressing

; Restore VM's video subsystem enable register
	pop	edx
	mov	al, [edi.VDD_STT.V_VGAEna]
	out	dx,al
	IO_Delay

VSV_Exit:
	popfd
	popad
	ret
EndProc VDD_SaveCtlr

;*******
; Attribute controller
;   NOTE: ASSUME 3Dx addressing!!

BeginProc VDD_VGA_SaveAttr
	mov	esi,pAttrEGA
	mov	edx,pStatColr
	in	al,dx				; Set toggle to index register
	IO_Delay
	xchg	edx,esi
	test	[Vid_Flags],fVid_DOff		; Q: Globally turned off?
	jnz	SHORT VSV_A0			;   Y: don't read the index
	test	[edi.VDD_Flags],fVDD_AxRd	; Q: Index saved and mod'd?
	jnz	SHORT VSV_A0			;   Y: Don't read it again
	in	al,dx				; Read Attribute index register
	IO_Delay
	and	[edi.VDD_Stt.A_Indx],fVAI_Indx
	and	al,not fVAI_Indx
	or	[edi.VDD_Stt.A_Indx],al 	;	and save it
VSV_A0:
	push	edi
	mov	ecx,A_Color-A_Pal+1
	lea	edi,[edi.VDD_Stt.A_Pal]
	xor	ah,ah

; AH  = Attribute index
; ECX = number of registers
; EDX = Sequencer port
; ESI = Status port
; EDI = Sequencer state structure address
	cld
VSV_A_Loop:
	xchg	edx,esi
	in	al,dx				; Set toggle to index register
	IO_Delay
	xchg	edx,esi
	test	al,8
	jz	SHORT VSV_A_Loop		; Only read during VRTC
	mov	al,ah
	out	dx,al				; Select a register
	IO_Delay
	inc	edx
	in	al,dx				; Read it
	IO_Delay
	dec	edx
	stosb					; Save it
	inc	ah
	loop	VSV_A_Loop
	xchg	edx,esi
	in	al,dx
	IO_Delay
	xchg	edx,esi
	pop	edi
	mov	al,[edi.VDD_Stt.A_Indx]
	and	al,0FFh-fVAI_Indx
	test	[Vid_Flags],fVid_DOff		; Q: Is video off?
	jz	SHORT VSV_A1			;   N: Continue
	and	al,not fVAI_ScOn		;   Y: Keep it off
VSV_A1:
	out	dx,al				; Restore index register
	IO_Delay
	test	[edi.VDD_Stt.A_Indx],fVAI_Indx	; Q: 3C0 = access data?
	jz	SHORT VSV_A2			;   Y: all done
	xchg	edx,esi 			;   N: reset toggle to index
	in	al,dx
	IO_Delay
VSV_A2:
	ret
EndProc VDD_VGA_SaveAttr

BeginProc VDD_VGA_SaveMisc
;*******
; Miscellaneous register
	mov	edx,pMiscRead
	in	al,dx				; Read the Misc. register
	IO_Delay
	mov	[edi.VDD_Stt.V_Misc],al 	;	and save it

;*******
; Feature control register
	mov	edx,pFeatRead
	in	al,dx				; Read the Feature register
	IO_Delay
	mov	[edi.VDD_Stt.V_Feat],al 	;	and save it
	ret
EndProc VDD_VGA_SaveMisc

;*******					; Read CRTC data registers
; CRT controller
;   NOTE: ASSUME 3Dx addressing!!
BeginProc VDD_VGA_SaveCRTC
	mov	edx,pIndx6845Colr
	in	al,dx				; Read CRTC index register
	IO_Delay
	mov	[edi.VDD_Stt.C_Indx],al 	;	and save it
	and	[edi.VDD_Stt.C_Indx],C_IMsk	; Mask to index bits
	push	edi
	mov	ecx,C_LnCmp-C_HTotal+1
	lea	edi,[edi.VDD_Stt.C_HTotal]
	xor	ah,ah

; AH  = CRTC index
; ECX = number of registers
; EDX = CRTC port
; EDI = CRTC state structure address
	cld
VSV_C_Loop:
	mov	al,ah
	out	dx,al				; Select a register
	IO_Delay
	inc	edx
	in	al,dx				; Read it
	IO_Delay
	dec	edx
	stosb					; Save it
	inc	ah
	loop	VSV_C_Loop
	pop	edi
	mov	al,[edi.VDD_Stt.C_Indx]
	out	dx,al				; Restore index register
	IO_Delay
	ret
EndProc VDD_VGA_SaveCRTC

;*******					; Read CRTC data registers
; Graphics controller
BeginProc VDD_VGA_SaveGrp
	mov	edx,pGrpIndx
	in	al,dx				; Read Graphics controller index
	IO_Delay
	mov	[edi.VDD_Stt.G_Indx],al 	;	and save it
	and	[edi.VDD_Stt.G_Indx],G_IMsk	; Mask to index bits
	mov	ecx,G_Mask-G_SetRst+1
	push	edi
	lea	edi,[edi.VDD_Stt.G_SetRst]
	xor	ah,ah

; AH  = Graphics controller index
; ECX = number of registers
; EDX = Graphics controller port
; EDI = Graphics controller state structure address
	cld
VSV_G_Loop:
	mov	al,ah
	out	dx,al				; Select a register
	IO_Delay
	inc	edx
	in	al,dx				; Read it
	IO_Delay
	dec	edx
	stosb					; Save it
	inc	ah
	loop	VSV_G_Loop

;*!B - insertion begins
	pop	edi			;
	mov	al,0Fh			;
	out	dx,al			;
	IO_Delay			;
	inc	dx			;
	in	al,dx			;
	IO_Delay			;
	mov	[edi.VDD_Stt.G_SetRst+0Fh],al
	mov	al,05h			;
	out	dx,al			;
	IO_Delay			;
	dec	dx			;

	mov	al,10h			;
	out	dx,al			;
	IO_Delay			;
	inc	dx			;
	in	al,dx			;
	IO_Delay			;
	mov	[edi.VDD_Stt.G_SetRst+10h],al
	or	al,08h			;
	out	dx,al			;
	IO_Delay			;
	dec	dx			;

	push	edi			;

	lea	edi,[edi.VDD_Stt.VDD_CPQGrp]
	mov	ah,40h			;
	mov	ecx,20			;
VSV_G_Loop2:
	mov	al,ah			;
	out	dx,al			;
	IO_Delay			;
	inc	edx			;
	in	al,dx			;
	IO_Delay			;
	dec	edx			;
	stosb				;
	inc	ah			;
	loop	VSV_G_Loop2		;
;*!B - insertion ends

	pop	edi

	mov	al,51h
	out	dx,al
	IO_Delay
	inc	dx
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQGrp][11h],al
	dec	dx

; Restore the index

	mov	al,0Fh
	mov	ah,[edi.VDD_Stt.G_SetRst+0Fh]
	out	dx,ax

	mov	al,[edi.VDD_Stt.G_Indx]
	out	dx,al				; Restore index register
	IO_Delay
	ret
EndProc VDD_VGA_SaveGrp

;*******					; Read CRTC data registers
; Sequencer
BeginProc VDD_VGA_SaveSeq
	mov	edx,pSeqIndx
	in	al,dx				; Read CRTC index register
	IO_Delay
	and	al,S_IMsk
	mov	[edi.VDD_Stt.S_Indx],al 	;	and save it
	push	edi
	mov	ecx,S_MMode-S_Rst+1
	lea	edi,[edi.VDD_Stt.S_Rst]
	xor	ah,ah

; AH  = Sequencer index
; ECX = number of registers
; EDX = Sequencer port
; EDI = Sequencer state structure address
	cld
VSV_S_Loop:
	mov	al,ah
	out	dx,al				; Select a register
	IO_Delay
	inc	edx
	in	al,dx				; Read it
	IO_Delay
	dec	edx
	stosb					; Save it
	inc	ah
	loop	VSV_S_Loop
	pop	edi
	mov	al,[edi.VDD_Stt.S_Indx]
	out	dx,al				; Restore index register
	IO_Delay
	ret
EndProc VDD_VGA_SaveSeq

;*******					; Save bitblt engine registers
; Bitblt engine
BeginProc VDD_VGA_SaveBlt
	test	[Cpq_Flags],fCPQ_LIGHT + fCPQ_DUST + fCPQ_ARIES
	jz	Blt_Exit			; Jump if no bitblt engine

	mov	edx,pGrpIndx
	mov	ax,050Fh
	out	dx,ax
	IO_Delay

	mov	al,10h
	out	dx,al
	IO_Delay
	inc	dx
	in	al,dx
	IO_Delay
	or	al,08h
	out	dx,al
	IO_Delay

	mov	edx,pCmd0			; Get command 0 port address
Blt_Loop:
	in	al,dx				; Get bitblt engine status
	IO_Delay				;

	inc	al				; Check for register readable
	jz	Short Save_Bitblt		; Jump if register non-readable
	dec	al				; Restore the register value

	test	al,01h				; Check for bitblt engine busy
	jnz	Blt_Loop			; Wait till engine is non-busy

Save_Bitblt:
	mov	edx,pSrc
	in	ax,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_SRC],ax

	mov	edx,pWidth
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_WIDTH],al

	mov	edx,pHeight
	in	ax,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_HEIGHT],ax

	mov	edx,pPitch
	in	ax,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_PITCH],ax

	mov	edx,pDest
	in	ax,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_DEST],ax

	mov	edx,pStart
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_START],al

	mov	edx,pEnd
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_END],al

	mov	edx,pRop0
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP0],al

	mov	edx,pRop1
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP1],al

	mov	edx,pRop2
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP2],al

	mov	edx,pRop3
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROP3],al

	mov	edx,pRot
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_ROT],al

	mov	edx,pSkew
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_SKEW],al

	mov	edx,pCmd0
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_CMD0],al

	mov	edx,pCmd1
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQBLT.BLT_CMD1],al

	mov	edx,pGrpIndx

	mov	al,0Fh
	mov	ah,[edi.VDD_Stt.G_SetRst+0Fh]
	out	dx,ax

	mov	al,[edi.VDD_Stt.G_Indx]
	out	dx,al				; Restore index register

Blt_Exit:
EndProc VDD_VGA_SaveBlt

;*******					; Save Aries registers
; Aries registers
BeginProc VDD_VGA_SaveAries
	bt	[Cpq_Flags],fCPQ_ARIESBit	; Check for Aries ASIC
	jnc	Short Aries_Exit		; Jump if no Aries ASIC

	mov	edx,pDAC1
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQDAC1],al

	mov	edx,pDAC2
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQDAC2],al

	mov	edx,pControl1
	in	al,dx
	IO_Delay
	mov	[edi.VDD_Stt.VDD_CPQCTRL1],al

Aries_Exit:
EndProc VDD_VGA_SaveAries

;******
; DAC registers
;
BeginProc VDD_VGA_SaveDAC

	cld
	push	edi
	lea	edi, [edi.VDD_DAC]
	xor	ecx,ecx

	mov	edx,pDACRindx
VVSDAC_1:
	mov	al,cl
	stosb
	out	dx,al				; Set index then read data
	IO_Delay
	add	edx, 2				; mov	  edx,pDACData
.errnz pDACData - pDACRindx - 2
	in	al,dx				; Get red
	IO_Delay
	stosb
	in	al,dx				; Get green
	IO_Delay
	stosb
	in	al,dx				; Get blue
	IO_Delay
	stosb
	sub	edx, 2				; mov	  edx,pDACRindx
	inc	cl
	jnz	VVSDAC_1
VVS_exit:
	pop	edi
	ret
EndProc VDD_VGA_SaveDAC

;******************************************************************************
;
;   VDD_Rest_DAC
;
;   DESCRIPTION:    Restore DAC palette
;
;   ENTRY:	    EBX = VM handle
;		    EDI = VDD CB ptr
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VDD_Rest_DAC, PUBLIC

Assert_VDD_ptrs ebx,edi, Pseudo_OK
	push	esi
	lea	esi, [edi.VDD_DAC]
	mov	ecx,256 			; 256 DAC registers
	mov	edx,pDACWindx
	cld
VVRDAC_1:
	lodsd
	out	dx,al				; Set index then data
	IO_Delay
	inc	edx				; mov	  edx,pDACData
.errnz pDACData - pDACWindx - 1
	shr	eax,8
	out	dx,al				; Output red
	IO_Delay
	shr	eax,8
	out	dx,al				; Output green
	IO_Delay
	shr	eax,8
	out	dx,al				; Output blue
	IO_Delay
	dec	edx				; mov	  edx,pDACWindx
	loopd	VVRDAC_1
VVRDAC_nochng:
	pop	esi
	ret

EndProc VDD_Rest_DAC

VxD_CODE_ENDS

	END
