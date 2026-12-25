ifdef  INC_LIST
	.XLIST
    subttl  VGA device equates
endif

;******************************************************************************
;
;VGA.INC    Definitions for VGA
;
;
;	Copyright (c) Microsoft 1986
;	October, 1986
;
;DESCRIPTION:
;
;USE:
;	INCLUDE VGA.INC after VDD.INC
;
;******************************************************************************

;****** VGA I/O port definitions

pVGAEna 	equ	3C3h		; VGA enable register
fVGAEna 	equ	00000001b	;   Enable access to VGA

pDACWindx	equ	3C8h		; DAC Write index(R/W)
pDACRindx	equ	3C7h		; DAC Read index(RO)
pDACState	equ	pDACRindx	; DAC state
pDACData	equ	3C9h		; DAC data(3 successive accesses)
pDACMask	equ	3CAh		; DAC mask

pMiscRead	equ	3CCh		; Port to read Misc output register
pFeatRead	equ	3CAh		; Port to read Feature output register

;
; values returned from reads of port pDACState:
;
DAC_Read_Mode	equ	0
DAC_Write_Mode	equ	3

;***************
;VM1's VRAM save address for mode 12(VGA) display.drv
VM1_VGA_VRAM_Addr   equ     0ABFF0h
VM1_VGA_VRAMX_Addr  equ     0A8FF0h

;****** VGA detection macro
;  ENTRY: nothing, no parameters
;
;   EXIT: ZF = 1 indicates VGA exists
;
;   USES: Flags
;
;ASSUMES: INT 10 function 1A does nothing if not defined. If defined(beware
;	clones!) it behaves as code indicates ONLY IF VGA!
;
VDD_Test_VGA	macro
    local   VTV_VGA
    local   VTV_Done
    pusha
    mov     ax,1A00h
    xor     bx,bx
    int     10h
    cmp     al,1Ah
    jnz     short VTV_Done
    cmp     bl,7
    jz	    short VTV_VGA
    cmp     bl,8
VTV_VGA:
VTV_Done:
    popa
    endm
