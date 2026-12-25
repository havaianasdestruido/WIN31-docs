	PAGE	,132
        TITLE   DXUTIL.ASM -- Dos Extender Miscellaneous Routines

; Copyright (c) Microsoft Corporation 1988-1991. All Rights Reserved.

;****************************************************************
;*                                                              *
;*      DXUTIL.ASM      -   Dos Extender Miscellaneous          *
;*                                                              *
;****************************************************************
;*                                                              *
;*  Module Description:                                         *
;*                                                              *
;*  This module contains miscellaneous routines for the Dos     *
;*  Extender.                                                   *
;*                                                              *
;****************************************************************
;*  Revision History:                                           *
;*								*
;*  08/08/90 earleh DOSX and client privilege ring determined   *
;*	by equate in pmdefs.inc					*
;*  04/09/90 jimmat   If 286 with 287, put 287 into pMode too.	*
;*  08/20/89 jimmat   Removed local A20 code since HIMEM 2.07	*
;*		      works properly across processor resets	*
;*  07/28/89 jimmat   Added A20 check/set routines, added	*
;*		      SelOff2SegOff & Lma2SegOff routines.	*
;*  06/19/89 jimmat   Set direction flag before REP MOVS	*
;*  05/25/89 jimmat   Added GetSegmentAccess routine		*
;*  03/30/89 jimmat   Set IOPL = 3 when entering protect mode	*
;*  03/16/89 jimmat   Added more debug sanity checks		*
;*  03/15/89 jimmat   Minor changes to run child in ring 1	*
;*  03/13/89 jimmat   Added support for LDT & TSS		*
;*  02/10/89 (GeneA): changed Dos Extender from small model to  *
;*      medium model.  Also added MoveMemBlock function.        *
;*  01/25/89 (GeneA): changed initialization of real mode code  *
;*      segment address in EnterRealMode.  caused by adding     *
;*      new method of relocationg dos extender for PM operation *
;*  12/13/88 (GeneA): moved EnterProtectedMode and EnterReal-   *
;*      Mode here from dxinit.asm                               *
;*  09/16/88 (GeneA):   created by extracting code from the     *
;*      SST debugger modules DOSXTND.ASM, VIRTMD.ASM,           *
;*      VRTUTIL.ASM, and INTERRPT.ASM                           *
;*                                                              *
;****************************************************************

.286p
.287

; -------------------------------------------------------
;           INCLUDE FILE DEFINITIONS
; -------------------------------------------------------

.sall
.xlist
include segdefs.inc
include gendefs.inc
include pmdefs.inc
if VCPI
include dxvcpi.inc
endif
IFDEF	ROM
include dxrom.inc
ENDIF
.list

; -------------------------------------------------------
;           GENERAL SYMBOL DEFINITIONS
; -------------------------------------------------------

SHUT_DOWN   =   8Fh         ;address in CMOS ram of the shutdown code
CMOS_ADDR   =   70h         ;i/o address of the cmos ram address register
CMOS_DATA   =	71h	    ;i/o address of the cmos ram data register

DMAServiceSegment	equ	040h	;40:7B bit 5 indicates DMA services
DMAServiceByte		equ	07Bh	;  are currently required
DMAServiceBit		equ	020h

; -------------------------------------------------------
;           EXTERNAL SYMBOL DEFINITIONS
; -------------------------------------------------------


; -------------------------------------------------------
;           DATA SEGMENT DEFINITIONS
; -------------------------------------------------------

DXDATA  segment

	extrn	segGDT:WORD
	extrn	segIDT:WORD
	extrn	selGDT:WORD
	extrn	selIDT:WORD
	extrn	selGDTFree:WORD
	extrn	bpGDT:FWORD
	extrn	bpIDT:FWORD
	extrn	bpRmIVT:FWORD
	extrn	idCpuType:WORD
	extrn	rgbXfrBuf1:BYTE
	extrn	i31HWReset:BYTE
	extrn	fHPVectra:BYTE
	extrn	PMIntelVector:DWORD
	extrn	PMFaultVector:DWORD
        extrn   lpfnXMSFunc:DWORD
	extrn	lpfnXMSActualFunc:DWORD
	extrn	PMInt24Handler:DWORD

if VCPI
	extrn	fVCPI:BYTE
endif

extrn	bDMAServiceBit:BYTE

	extrn	segDXCode:WORD
IFDEF	ROM

	extrn	segDXData:WORD
ENDIF

bIntMask        db      0

bpBogusIDT      df      0       ;This is loaded into the IDT register to
                                ; force a bogus IDT to be defined.  When we
                                ; then do an interrupt a triple fault will
                                ; occur forcing the processor to reset.  This
				; is when doing a mode switch to real mode.

IDTSaveArea	dw	3 DUP (?)	;save area for IDT during mode switch

	public	A20EnableCount

A20EnableCount	dw	0

ShutDownSP	dw	0	;stack pointer during 286 reset

	public	f286_287

f286_287	db	0	;NZ if this is a 286 with 287 coprocessor


	EXTRN	FasterModeSwitch:WORD

if DEBUG   ;------------------------------------------------------------

	extrn	fTraceA20:WORD
	extrn	fTraceMode:WORD

	public	fA20

fA20	db	0

endif	;DEBUG	--------------------------------------------------------

selPmodeFS	dw	0
selPmodeGS	dw	0

segRmodeFS	dw	0
segRmodeGS	dw	0

fTextMode	db	0

	dGoHere	dd	0

if VCPI

	extrn	fnVCPI:FWORD
	EXTRN	laVTP:DWORD

endif

IF VCPI
extrn	fQualitas:BYTE
ENDIF

DXDATA  ends

; -------------------------------------------------------
;               CODE SEGMENT VARIABLES
; -------------------------------------------------------

DXCODE  segment

IFNDEF	ROM
        extrn   segDXData:WORD

ENDIF

DXCODE  ends


DXPMCODE    segment
	assume	cs:DXPMCODE
	public	TextMode
TextMode	proc	near
	assume	ds:dgroup
	cmp	fTextMode,0
	jne	@F
	inc	fTextMode
	mov	ax,3			; assume EGA or better
	int	10h
@@:
TextMode	endp

DXPMCODE    ends

; -------------------------------------------------------
        subttl  Real/Protected Mode Switch Routines
        page

; -------------------------------------------------------

DXCODE  segment
        assume  cs:DXCODE

; -------------------------------------------------------
;       REAL/PROTECTED MODE SWITCH ROUTINES
; -------------------------------------------------------
;
;  EnterProtectedMode   -- This routine will switch the processor
;       into protected mode.  It will return with the processor
;       in protected mode and all of the segment registers loaded
;       with the selectors for the protected mode segments.
;       (CS with the selector for DXCODE and DS,ES,SS with the
;       selector for DXDATA)
;       It will also switch mode dependent memory variables.
;       It assumes that InitGlobalDscrTable and InitIntrDscrTable
;       have been called to set up the descriptor tables appropriately.
;
;   Note:   Except for a very brief time in this routine and in
;	    EnterRealMode, the DOS Extender runs in the same ring along
;	    with it's child app.  This has the benefit of eliminating
;	    ring transitions on hardware and software interrupts.
;	    It also makes it possible for the child to hook their
;	    own interrupt routine into the IDT.
;
;   Input:  none
;   Output: none
;   Errors: none
;   Uses:   AX, DS, ES, SS, CS modified, all others preserved
;
;   NOTE:   This routine turns interrupts of and does not turn them
;           back on.

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  EnterProtectedMode

EnterProtectedMode  proc  near

	cli

	cmp	idCpuType,3			; 386?
	jc	enpm01
.386
	mov	segRmodeFS,fs
	mov	segRmodeGS,gs
.286p
enpm01:

; Set the DMA services required bit for pMode users.

	mov	ax,DMAServiceSegment
	mov	es,ax
	or	byte ptr es:[DMAServiceByte],DMAServiceBit

if VCPI
	cmp	fVCPI,0 		;if vcpi, don't touch
	je	@F
	jmp	epmVCPIstart		; the a20 line, et al
@@:
endif

; 'local enable' the A20 line via HIMEM before switching to pMode.
; This is more complicated than you might think.  Some real mode code
; (like old versions of SMARTDRV.SYS) may diddle with A20 on their own.
; These programs may not want us to change A20 on them.  RMIntrReflector
; may do a XMS 'local enable' to turn A20 back on for one of these pgms.
; Also, on a 386 where we actually do the mode switch, we try to leave
; A20 enabled so as to not waste time diddling for nothing.  The
; A20EnabledCount variable tracks if we've 'local enabled' A20 or not.
; Since we can't really trust real mode to leave A20 alone, we double
; check that it's really really on when we think it should be.

	push	bx			;save bx around XMS calls

	cmp	A20EnableCount,0	;should A20 already be enabled?
	jz	enpm10			;  no, (normal 4 286) just go enable it

	xmssvc	7			;  yes, is it really enabled?
	or	ax,ax
	jnz	enpm15			;  yes, we be done!

if DEBUG   ;------------------------------------------------------------
	or	fA20,1			;  somebody done us wrong
endif	;---------------------------------------------------------------

	xmssvc	6			;keep enable/disable calls balanced
	dec	A20EnableCount
enpm10:
	xmssvc	5			;local enable A20
	inc	A20EnableCount

if DEBUG   ;------------------------------------------------------------

	or	ax,ax
	jnz	@f
	or	fA20,2			;enable failed!
@@:
	cmp	fTraceA20,0
	jz	@f
	xmssvc	7			;in debug mode, make double sure
	or	ax,ax			;  A20 was enabled.  Slows things
	jnz	@f			;  down, but it's better to know.
	or	fA20,2
@@:
endif	;DEBUG	--------------------------------------------------------

enpm15: pop	bx

; Make sure that the nested task flag is clear

        pushf
        pop     ax
	and	ax,NOT 4000h
        push    ax
	npopf

; Make sure that we have the appropriate descriptor tables in effect,
; and switch the machine into protected mode

enpr20: smsw    ax              ;get current machine state
	or	ax,1		;set the protected mode bit
	cmp	idCPUType,2	;286?
	je	enpm_GDT_286
.386p
;
; On a 386 or better, use the long-address form of the instruction
; just in case we try to load system tables beyond 16 Megs.
;
	db	66h
	lgdt	bpGDT
	db	66h
	lidt	bpIDT
.286p
	jmp	enpm_GDT_done
enpm_GDT_286:
	lgdt	bpGDT
	lidt	bpIDT
enpm_GDT_done:
        lmsw    ax              ;and away we go

; Flush the instruction queue and load the code segment selector
; by doing a far jump.

        db      0EAh            ;jump far opcode
        dw      offset enpm40   ;offset of far pointer
	dw	SEL_DXCODE0	;selector part of PM far pointer (ring 0)

if VCPI

; Switch when we are under VCPI

epmVCPIstart:

	.386

	push	esi		;save regs modified by VCPI server
	push	eax		;  (saving high word of EAX)

	push	bp		;save bp on stack & sp in bp
	mov	bp,sp

	mov	esi, laVTP	;linear address of structure

	RMvcpi	vcpiSWITCHTOPM	;go for it

; Entry point (PM) when running under vcpi

PUBLIC	epmVCPI
epmVCPI:
	mov	ax,SEL_DXDATA0	;stack has gotta be ring 0
	mov	ss,ax
	mov	sp,bp		;restore sp

	pop	bp		;restore old bp

	pop	eax		;restore regs that VCPI server may have zapped
	pop	esi

	.286p

	mov	ax,SEL_DXDATA or STD_RING
	mov	ds,ax				;ds to our DGROUP
	mov	es,ax				;es too

	jmp	short enpmSwitchRing	;rejoin common code
endif


; Load the other segment registers with valid selectors (not under VCPI)

enpm40: mov	ax,SEL_DXDATA0	;stack has gotta be ring 0 also
	mov	ss,ax

	mov	ax,SEL_DXDATA or STD_RING
	mov	ds,ax				;ds to our DGROUP

; Load the LDT register and the Task Register

	mov	ax,SEL_LDT
	lldt	ax			;load the LDT register

	mov	ax,SEL_GDT
	mov	es,ax				;es to GDT

	push	si				;make sure busy bit is off
	mov	si,SEL_TSS			;  in the TSS descriptor
	mov	es:[si].arbSegAccess,STD_TSS	;    before trying to load it
	ltr	si				;now load the task register
	pop	si

	push	ds			;point es to DGROUP
	pop	es

; If this is a 286 machine with a 287 math coprocessor, put the coprocessor
; into protected mode also.

	cmp	f286_287,0		;286 and 287?
	jz	@f

	xor	al,al			;  yup, clear co-processor busy line
	out	0F0h,al
	fsetpm				;     and put it in pMode
@@:

; We're currently running in ring 0.  Setup an interlevel iret frame
; to switch to our normal ring, and also force IOPL=3.	I spent 1+ day
; debugging on a 286 system (with no debugger!) because the 286 seemed
; switch into protected mode with IOPL=0, and once we got to an outer
; ring, we would fault on things like CLI instructions.

enpmSwitchRing:
	mov	ax,sp			;still points to return address
	push	SEL_DXDATA or STD_RING	;new ss
	push	ax			;new sp
	pushf
	pop	ax
	or	ah,30h
	push	ax			;new flags, with IOPL=3
	push	SEL_DXCODE or STD_RING	;new cs
	push	offset DXCODE:epm_ret	;new ip
	iret

; When we get here, we are now in an outer ring.

epm_ret:

	cmp     idCpuType, 3
	jc      SegRegsOK
.386
	mov     fs, selPmodeFS
	mov     gs, selPmodeGS
.286p

SegRegsOK:
if DEBUG   ;------------------------------------------------------------

	cmp	fTraceMode,0
	jz	@f
	Trace_Out "^",x
@@:
if      VCPI
	cmp	fVCPI,0
	jz	@f
	jmp	a20okay
@@:
endif   ; VCPI
	cmp	A20EnableCount,1
	jz	@f
	Debug_Out "EnterProtectedMode: A20EnableCount != 1"
@@:
	cmp	fTraceA20,0
	jz	a20okay
	test	fA20,0FFh
	jz	a20okay
	test	fA20,01h
	jz	@f
	Trace_Out "EPM: A20 was wrong!"
@@:
	test	fA20,02h
	jz	@f
	Trace_Out "EPM: A20 enable failed!"
@@:
	test	fA20,04h
	jz	@f
	Trace_Out "rM2pMInt: A20 was on"
@@:
	mov	fA20,0
a20okay:
endif	;DEBUG	--------------------------------------------------------

	ret			;near return to caller in pMode

EnterProtectedMode endp


; -------------------------------------------------------
; EnterRealMode     -- This routine will switch the processor
;       from protected mode back into real mode.  It will also
;       reset the various mode dependent variables to their
;       real mode values and load the segment registers with
;       the real mode segment addresses.
;
;   Input:  none
;   Output: none
;   Errors: none
;   Uses:   AX, DS, ES, SS, CS modified
;
;   NOTE:   This routine must be called with the stack segment set
;           to the Dos Extender data segment, as it resets the stack
;           segment register to the Dos Extender real mode data segment
;           but does not modify the stack pointer.
;   NOTE:   This routine turns interrupts off and and does not turn
;           them back on.

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  EnterRealMode

EnterRealMode	proc	near

if DEBUG	;--------------------------------------------------------

	cmp	fTraceMode,0
	jz	@f
	Trace_Out "v",x
@@:
endif	;DEBUG	---------------------------------------------------------

	cli

	mov	ax, ds
	mov	es, ax			; es = ds = dgroup
	assume	es:DGROUP

; If we are running on an 80386+, we can do the switch more efficiently.

	cmp	idCpuType,3
	jc	enrm20
.386
	mov	selPmodeFS, fs
	mov	selPmodeGS, gs

; Real Mode needs limits of 0FFFFh on all segment registers.  If we
; do the mode switch ourselves, without using VCPI, and we leave a
; segment register with a funny limit, then weird stuff can happen
; to real mode processes.

	mov	fs,ax
	mov	gs,ax
.286p

; We're on an 386 (or better)--do a faster mode switch.  Call a ring 0 proc
; to actually do the switch.  The call gate has been setup to select either
; the roll-our-own 386 switch, or the VCPI switch.

	db	9Ah			    ;call  far SEL_RESET:0
	dw	0,SEL_RESET or STD_RING

; The Reset386 routine does a near return (cause the far CS on the stack
; is for protected mode, and it returns in real mode).	Discard the PM
; CS value.

	pop	ax		;discard old PM CS from stack

; The transition to the ring 0 procedure caused a stack switch.  The return
; back to here (in real mode) didn't restore the old stack, so do it now...

	pop	sp		;restore previous sp offset
.386
	mov	fs,segRmodeFS
	mov	gs,segRmodeGS
.286p
	jmp	enrm70	;jmp to common exit code


; On the 80286, it is a lot more complicated.  The PC BIOS start up code
; will check some special locations in the BIOS data segment to see if the
; machine was reset because it wants to do a mode switch.  If this is the
; case, it will restore the machine state from these variables and return
; to the original process.  We need to set up the state so that the BIOS
; will return control to us, and then generate a reset.  The reset is
; generated by causing the machine to triple fault.

enrm20:

; Set up the stack for the BIOS to use after the reset.

	cmp	[FasterModeSwitch],0
	jne	enrm21

        pushf                   ;Push an IRET type return address of where
                                ; we want to come back to after the reset
        push    segDXCode
	push	offset enrm50

enrm21:

	mov	ax,segDXData	;Our real mode data segment address

IFNDEF	ROM
	test	fHPVectra,HP_CLASSIC	;HP Vectra A & A+ systems have a bug
	jz	enrm25			;  in their rom that requires a
					;  different stack setup

	push	0		;HP Vectra A & A+ trashes this
	push	ax		;real mode data seg
	pusha
	push	ax		;es?
	jmp	short enrm30

enrm25:
ENDIF

        pusha                   ;The BIOS will do a POPA, so put all of the
                                ; registers on the stack for it.
        push    ax              ;It will also pop these into ES and DS
        push    ax
enrm30:

	push	SEL_BIOSDATA	;BIOS data segment selector
	pop	ds
	assume	ds:BIOS_DATA

	cmp	[FasterModeSwitch],0
	jne	enrm31

; Tell the BIOS where the stack is (slower mode switch).

	mov	IO_ROM_SEG,ax	;Set up the address of the stack for the
	mov	IO_ROM_INIT,sp	; BIOS to use after the reset
	jmp	short enrm32

; Tell the BIOS where to transfer control (FasterModeSwitch).

enrm31:
	mov	bx,segDXCode
	mov	IO_ROM_SEG,bx
	mov	IO_ROM_INIT,offset DXCODE:enrm45

	mov	ShutDownSP,sp	;save stack pointer in data seg

enrm32:

; IDT save/restore taken from OS/2 mode switching code...
;
; Now preserve three words of the vector table at 03FAh
; so we can restore it after the mode switch. The ROM 
; trashes the top three words of the real mode IDT by
; putting a stack at 30:100.

	push	SEL_RMIVT or STD_RING	;address real mode IDT
	pop	ds
	assume	ds:NOTHING

	MOV	SI,03FAH			;BIOS will pop regs, so
	MOV	DI,OFFSET DGROUP:IDTSaveArea	;  we don't need to save
	CLD					;  them here
	MOVSW
	MOVSW
	MOVSW

	push	es
	pop	ds
	assume	ds:DGROUP

; Write the shutdown type code into the CMOS ram.  Code 9 causes the BIOS
; to load SS:SP from IO_ROM_SEG:IO_ROM_INIT, restore the registers and then
; do an IRET.  Code 0Ah loads a CS:IP and jumps to it.

        mov     al,SHUT_DOWN
        out     CMOS_ADDR,al
	mov	al,9
	cmp	[FasterModeSwitch],0
	je	enrm33
	mov	al,0ah
enrm33:
        out     CMOS_DATA,al

; Shut out all interrupts while we are resetting the processor.

        in      al,INTA01
        mov     bIntMask,al
	mov	al,0FFh
	out	INTA01,al

; Now, force a reset by causing a triple fault.  We do this via a far call
; to a call gate.  The ring 0 procedure (Reset286) then loads the IDT
; register with a bogus IDT and does an INT 3.	This causes the infamous
; "triple fault" which resets the processor.

	db	9Ah			    ;call  far SEL_RESET:0
	dw	0,SEL_RESET or STD_RING

; FasterModeSwitch return here.  Restore registers from stack as the
; slower mode switch would.

enrm45:
	assume	ds:NOTHING, es:NOTHING, ss:NOTHING

	cli

IFDEF	ROM
	%OUT What stack is in use here?
	GetRMDataSeg
	mov	ss,ax
ELSE
	mov	ss,segDXData		;restore our stack
ENDIF
	mov	sp,ss:ShutDownSP

	pop	es			;restore registers from stack
	pop	ds
	popa

; After the BIOS has finished its reset processing, control will come back
; to here in real mode.  We will be using the same stack as before, all
; regular registers have been preserved, and DS and ES contain the real mode
; address of DXDATA.

; Reset processing is almost finished.	We are using the same stack as
; before, all regular registers have been preserved, and DS and ES
; contain the real mode seg of DXDATA.

	assume	ds:DGROUP,es:DGROUP,SS:DGROUP

enrm50:
	cli

if DEBUG
	%OUT	Do this in RETAIL too?
        lgdt    bpGDT           ;We need to do this so that DEB386 can still
                                ; dump things after we switch to real mode.
                                ;When we went through the reset for '286 we
                                ; have trashed the GDTR in the cpu.
endif

; Restore trashed interrupt vector area

	xor	ax,ax			;address real mode IDT
	mov	es,ax

	push	si			;restore the three IDT words
	push	di
	mov	si,offset DGROUP:IDTSaveArea
	mov	di,03FAh
	cld
	movsw
	movsw
	movsw

	pop	di
	pop	si

	push	ds			;resotre es -> DXDATA
	pop	es

; Restore the state of the interrupt mask register

        mov     al,bIntMask
        out     INTA01,al

	cmp	[FasterModeSwitch],0
	jne	enrm51

; Back in real mode, 'local disable' the A20 line via HIMEM.  We only do
; this on a 286 'cause the BIOS has already turned off A20.  The 'local
; disable' lets the XMS driver know A20 is off, and possibly causes it to
; actually enable A20 if someone loaded prior to DOSX (like a TSR) wanted
; A20 on.

	push	bx
	xmssvc	6
	dec	A20EnableCount
	pop	bx

	jmp	enrm70

enrm51:
; Enable NMIs

	mov	al,0Dh
	out	CMOS_ADDR,al

; This is common exit code that is performed for both '386 and '286
; processors.

enrm70:
	push	es				;clear DMA services required
	mov	ax,DMAServiceSegment		;  bit for real mode
	mov	es,ax
	and	byte ptr es:[DMAServiceByte],not DMAServiceBit
	mov	al,[bDMAServiceBit]
	or	byte ptr es:[DMAServiceByte],al
	pop	es

	ret

EnterRealMode	endp


; -------------------------------------------------------
;  Reset286  -- This procedure is called via a gate as
;		part of the switch to real mode.  Most of
;		the DOS Extender runs in the child application's
;		ring.  The lidt instruction has to execute in ring 0.

	assume	ds:DGROUP,es:NOTHING,ss:NOTHING
	public	Reset286

Reset286 proc	 far

	lidt	bpBogusIDT	;Load up IDTR with 0 length IDT

	int	3		;Interrupt thru interrupt table with 0 length
				;Causes "triple fault" which resets the 286
Reset286 endp

; -------------------------------------------------------
;  Reset386  -- This procedure is called via a gate as
;		part of the switch to real mode.  Most of
;		the DOS Extender runs in ring 1.  This
;		routine has a few ring 0 instructions.

	assume	ds:DGROUP,es:NOTHING,ss:NOTHING
	public	Reset386

Reset386 proc	 far

	.386p

	push	dx
	push	eax		    ;save high word of eax

	mov	dx,segDXData	    ;get the real mode data segment

	mov	eax,cr0 	    ;turn off protected mode bit
	and	al,0FEh
	lidt    fword ptr bpRmIVT   ;Load real-mode IDT

	mov	cr0,eax

IFDEF	ROM	;--------------------------------------------------------

	extrn	segRomDXCODE:ABS

	db	0EAh		    ;jmp far to purge prefetch queue
	dw	r386_10
        public  lCodeSegLoc
lCodeSegLoc	label	word
	dw	segRomDXCODE

ELSE	;ROM	---------------------------------------------------------

	db	0EAh
	dw	r386_10
        public  lCodeSegLoc
lCodeSegLoc	label	word
	dw	0
ENDIF	;ROM	---------------------------------------------------------

r386_10:
	mov	ss,dx		;real mode data segment address
        mov     ds,dx
        mov     es,dx

	pop	eax
	pop	dx

	.286p

; We entered this routine via a far call, even though it was from code in
; the same segment.  However, the CS value on the stack is a protected
; mode selector, not a real mode segment.  Do a near return, the caller
; will pop off the PM CS value.

	retn			;NOTE: near return even though far call!

Reset386	endp

if VCPI ;----------------------------------------------------------------

; -------------------------------------------------------
;  ResetVCPI -- This procedure is called via a gate as
;		part of the switch to real (V86) mode when
;		running under a VCPI server.  Most of
;		the DOS Extender runs in the user code ring.  This
;		routine runs in ring 0.

	assume	ds:DGROUP,es:NOTHING,ss:NOTHING
	public	ResetVCPI

ResetVCPI proc	far

	.386p

	push	eax			;save eax & edx for after switch
	push	edx

IFDEF	ROM
	GetPMDataSeg
	movzx	edx, ax
ELSE
	movzx	edx,segDXData		;real mode DGROUP segment
ENDIF
	mov	eax, esp		;save esp for stack frame of dosext

	push	0			;gs  begin frame for VCPI
	push	0			;gs
	push	0			;fs
	push	0			;fs
	push	edx			;ds
	push	edx			;es
	push	edx			;ss
	push	eax			;esp
	push	eax			;eflags reserved
	push	0			;cs
	push	segDXCode		;cs
	push	0			;eip (high)
	push	offset DXCODE:retVCPI	;eip (low)

	mov	ax,ds
	mov	es,ax
	assume	es:DGROUP
	mov	ax, SEL_VCPIALLMEM	;setup ds to be
	mov	ds, ax			; selector for all memory
	assume	DS:NOTHING

	mov	ax, vcpiSWITCHTOV86
	call	[fnVCPI]		;call the VCPI server

; Return point for pMode to V86 switch.  The VCPI server sets up
; segment registers & stack pointer.

retVCPI:
	assume	ds:DGROUP
	pop	edx			;restore eax & edx
	pop	eax

	.286p

; We entered this routine via a far call, even though it was from code in
; the same segment.  However, the CS value on the stack is a protected
; mode selector, not a real mode segment.  Do a near return, the caller
; will pop off the PM CS value.

	retn			;NOTE: near return even though far call!

ResetVCPI  endp


; -------------------------------------------------------
;  CallVCPI --	This procedure is invoked via a call gate in
;		order to call the VCPI protected mode entry
;		point in ring 0.  Most of the DOS Extender
;		runs in the user code ring, this routine runs in ring 0.
;
;	Note: This routine requires DS to point to the DOSX
;	      DGROUP, not a parameter to VCPI!

	assume	ds:DGROUP,es:NOTHING,ss:NOTHING
	public	CallVCPI

CallVCPI proc  far

	.386p

	call	[fnVCPI]		;call the VCPI server

	.286p

	ret

CallVCPI endp

	public	XMSStub
;
; The following function provides a stub XMS function to call in the
; case where there is no real XMS available or the installed driver
; is too old.  It is intended to be used when DOS Extender is a VCPI
; client, and we want to either disallow XMS services or emulate
; them if not available.  (Use xmssvc macro, even if no himem driver.)
;
XMSStub proc far
	mov     ax,0
	mov     dx,0
	mov     bl,80h                  ; BX = 80h-not implemented.
	retf
XMSStub endp

endif	;VCPI	---------------------------------------------------------

;
; AT&T Safari ROM BIOS A20 switching routine trashes EAX!!!  This
; routine exists as a fix for that.
;
.386
        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
cProc	XMS386Stub,<PUBLIC,FAR>
	localD	saveEAX
cBegin
	mov	saveEAX,eax
	call	[lpfnXMSActualFunc]
	mov	off_saveEAX,ax
	mov	eax,saveEAX
cEnd

if	VCPI

; DMA Descriptor Structure

DDS     STRUC                           ;normal DDS
DDS_RegionSize  dd      ?
DDS_Offset      dd      ?
DDS_Selector    dw      ?
DDS_BufferID    dw      ?
DDS_PhyAddress  dd      ?
DDS     ENDS

;
; Routine to implement real mode XMS functions under a VCPI server that
; supports XMS.
;
        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
cProc	XMSVCPIStub,<PUBLIC,FAR>,<cx,si,di,es>
	localW	handle
	localV	region,<SIZE DDS>
	localB	function
cBegin
	mov	function,ah
	mov	word ptr handle,dx

	call	[lpfnXMSActualFunc]

	cmp	function,0Ch		; XMS lock region call?
	jne	short XMSVCPIStub_ret
	or	ax,ax			; did the call succeed?
	jz	short XMSVCPIStub_ret		; no, forget it

;
; If we are running under a Qualitas memory manager, they might
; have given us a linear address for the lock address, and not
; a physical one.  Use a VDS call to discover the physical address.
;
; Fill in the DDS with the linear address and size of the handle.
;
	push	eax
	push	ss
	pop	es
	lea	di,region
	xor	eax,eax
	mov	es:[di].DDS_PhyAddress,eax
	mov	dword ptr es:[di].DDS_Selector,eax
	mov	word ptr es:[di].DDS_Offset,bx
	mov	word ptr es:[di].DDS_Offset+2,dx
	
	mov	dx,word ptr handle	; get handle size
	mov	ah,0Eh
	call	[lpfnXMSActualFunc]
	or	ax,ax
	pop	eax
	jz	short XMSVCPIStub_ret

	push	eax
	movzx	eax,dx			; convert to bytes
	shl	eax,10
	mov	es:[di].DDS_RegionSize,eax
	pop	eax
;
; Call VDS to lock the region.
;
	xor	dx,dx
	mov	ax,8103h
	int	4Bh
	jnc	short @F		; success?
	mov	ah,0Dh			; no, unlock the block
	mov	dx,word ptr handle
	call	[lpfnXMSActualFunc]
	xor	ax,ax			; then fail the XMS lock call
	mov	bl,0ADh			; XMS code for "lock failed"
	jmp	short XMSVCPIStub_ret
@@:
	mov	bx, word ptr es:[di].DDS_PhyAddress
	mov	dx, word ptr es:[di].DDS_PhyAddress+2
	mov	ax, 1
	

XMSVCPIStub_ret:
cEnd

cProc	UnlockVDSRegion,<PUBLIC,NEAR>,<eax,es,di>
	parmD	RegionSize
	parmD	RegionAddress
	localV	region,<SIZE DDS>
cBegin
	push	ss
	pop	es
	lea	di,region
	xor	eax,eax
	mov	es:[di].DDS_Offset,eax
	mov	dword ptr es:[di].DDS_Selector,eax
	mov	eax,dword ptr RegionSize
	mov	es:[di].DDS_RegionSize,eax
	mov	eax,RegionAddress
	mov	es:[di].DDS_PhyAddress,eax
	mov	ax,8104h
	xor	dx,dx
	int	4Bh
cEnd

endif	; VCPI

	assume	ds:NOTHING
.286p

; -------------------------------------------------------

DXCODE  ends

; -------------------------------------------------------

DXPMCODE  segment
        assume  cs:DXPMCODE

; -------------------------------------------------------
;   GetIntrVector   -- This routine will return the interrupt
;       vector from the Interrupt Descriptor Table for the
;       specified interrupt.
;
;   Input:  AX      - interrupt number of interrupt to return
;   Output: CX      - selector of the interrupt service routine
;           DX      - offset of the interrupt service routine
;   Errors: none
;   Uses:   CX, DX modified, all else preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  GetIntrVector

GetIntrVector	proc	near

        push    si

	mov	si,ax			;if the Int # is below CRESERVED
	cmp	ax,CRESERVED		;  then the handler address is
	jnb	@f			;  in PMIntelVector

	shl	si,2
	mov	dx,word ptr PMIntelVector[si]
	mov	cx,word ptr PMIntelVector[si+2]
	jmp	short giv90
@@:
        push    es
	shl	si,3			;otherwise it's in the IDT
        mov     es,selIDT
        mov     dx,es:[si].offDest
        mov     cx,es:[si].selDest
        pop     es
giv90:
        pop     si
	return

GetIntrVector	endp


; -------------------------------------------------------
;   PutIntrVector   -- This routine will place the specified
;       interrupt vector address into the Interrupt Descriptor
;       Table entry for the specified interrupt.
;
;   Input:  AX      - interrupt number
;           CX      - selector of interrupt routine
;           DX      - offset of interrupt routine
;   Output: none
;   Errors: none
;   Uses:   all registers preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  PutIntrVector

PutIntrVector	proc	near

        push    di
	cli

	mov	di,ax			;if the Int # is below CRESERVED
	cmp	ax,CRESERVED		;  then the handler address gets
	jnb	@f			;  put into PMIntelVector

	shl	di,2
	mov	word ptr PMIntelVector[di],dx
	mov	word ptr PMIntelVector[di+2],cx
	jmp	short piv90
@@:
        push    es
	shl	di,3			;otherwise it goes directly in the IDT
        mov     es,selIDT
        mov     es:[di].offDest,dx
        mov     es:[di].selDest,cx
        pop     es

; If setting the Critical Error Handler, store the routine's address for
; easy access later.

	cmp	al,24h
	jnz	@f

	mov	word ptr PMInt24Handler+2,cx
	mov	word ptr PMInt24Handler,dx
@@:

piv90:
	pop	di
	sti
	ret

PutIntrVector	endp

; -------------------------------------------------------
;   GetFaultVector   -- This routine will return the fault
;	handler address from the fault handler vector.
;
;   Input:  AX      - fault number of fault handler to return
;   Output: CX      - selector of the fault handler routine
;           DX      - offset of the fault handler routine
;   Errors: none
;   Uses:   CX, DX modified, all else preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  GetFaultVector

GetFaultVector	proc	near

        push    si

	mov	si,ax			;if the Int # is below CRESERVED
	cmp	ax,CRESERVED		;  then we do it
	jnb	@f

	shl	si,2
	mov	dx,word ptr PMFaultVector[si]
	mov	cx,word ptr PMFaultVector[si+2]
@@:
        pop     si
	return

GetFaultVector	endp


; -------------------------------------------------------
;   PutFaultVector   -- This routine will place the specified
;       fault handler address into the fault handler vector.
;
;   Input:  AX      - fault number
;           CX      - selector of fault handler routine
;           DX      - offset of fault handler routine
;   Output: none
;   Errors: none
;   Uses:   all registers preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  PutFaultVector

PutFaultVector	proc	near

        push    di

	mov	di,ax			;if the fault # is below CRESERVED
	cmp	ax,CRESERVED		;  then we do it
	jnb	@f

	shl	di,2
	cli
	mov	word ptr PMFaultVector[di],dx
	mov	word ptr PMFaultVector[di+2],cx
	sti
@@:
	pop	di
	ret

PutFaultVector	endp

; -------------------------------------------------------
;   GTPARA      -- This routine will return the real mode paragraph
;       address of the specified protected mode memory segment.
;
;   Input:  SI      - selector of the segment
;   Output: returns ZR true if segment is in lower 1MB range
;           AX      - real mode paragraph address
;           returns ZR false if segment is in extended memory
;   Errors: returns CY true if selector isn't valid
;   Uses:   AX modified, all else preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  gtpara

gtpara:
        push    cx
	push	es
	push	si

	lar	cx,si
	jz	gtpr10
	Debug_Out "gtpara: Selector #si is not Accessible"
	stc
	jmp	gtpr90
gtpr10:

        push    bx
        mov     bx,selGDT           ;selector for the GDT segment
	mov	es,bx
	lsl	bx,bx
	and	bx,SELECTOR_INDEX
	and	si,SELECTOR_INDEX
	cmp	si,bx	;check the given selector against
                                    ; the GDT segment limit
        pop     bx
        jc      gtpr20

; The given selector is beyond the end of the GDT, so return error.

        or      sp,sp
	stc

	Debug_Out "gtpara: invalid selector (#si)"

        jmp     short gtpr90

; The selector specified is inside the range of defined descriptors in
; the GDT.  Get the address from the descriptor.

gtpr20: mov     cl,es:[si].adrBaseHigh
	test	cl,0F0h
	jnz	gtpr90

        shl     cl,4
	mov	ax,es:[si].adrBaseLow

if DEBUG   ;------------------------------------------------------------
	test	al,0Fh
	jz	@f
	Debug_Out "gtpara: segment not on para boundry, sel #si at #cl#ax"
@@:
endif	;DEBUG	--------------------------------------------------------

        shr     ax,4
        or      ah,cl
        cmp     ax,ax
;
gtpr90:
	pop	si
	pop	es
        pop     cx
	ret


; -------------------------------------------------------
;   SelOff2SegOff  -- This routine will return will translate a
;	protected mode selector:offset address to the corresponding
;	real mode segment:offset address.
;
;   Input:  AX	    - PM selector
;	    DX	    - PM offset
;   Output: if Z set:
;	    AX	    - RM segment
;	    DX	    - RM offset
;	    if NZ set, address is not in conventional memory, and
;	      cannot be translated
;
;   Errors: none
;   Uses:   AX, DX; all else preserved
;
;   Note:  This routine is very similar to gtpara, and could replace it!

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
	public	SelOff2SegOff

SelOff2SegOff	proc	near

	push	bx
	push	cx
	push	dx

	call	GetSegmentAddress	;bx:dx = lma of segment

	pop	cx			;cx = offset

	test	bx,0fff0h		;above 1 Meg line?
	jnz	@f			;  yes, cut out now

	add	dx,cx
	adc	bx,0			;bx:dx = lma of segment:offset

	call	Lma2SegOff		;bx:dx = seg:off
	mov	ax,bx			;dx:ax = seg:off

	cmp	ax,ax			;under 1 Meg, set Z flag
@@:
	pop	cx
	pop	bx

	ret

SelOff2SegOff	endp


; ------------------------------------------------------
;   Lma2SegOff -- This routine converts a linear memory address
;	in BX:DX to a normalized SEG:OFF in BX:DX.
;
;   Input:  BX:DX = lma
;   Output: BX:DX = normalized SEG:OFF
;   Uses:   none


	public	Lma2SegOff

Lma2SegOff	proc	near

	push	dx
	shl	bx,12
	shr	dx,4
	or	bx,dx
	pop	dx
	and	dx,0fh

	ret

Lma2SegOff	endp


; -------------------------------------------------------
;   GetSegmentAddress   -- This routine will return with
;       the linear address of the specified segment.
;
;   Input:  AX      - segment selector
;   Output: DX      - low word of segment address
;           BX      - high word of segment address
;   Errors: none
;   Uses:   BX, DX, all else preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  GetSegmentAddress

GetSegmentAddress:
	push	es
	push	di

        mov     es,selGDT
	mov	di,ax
	and	di,SELECTOR_INDEX
	mov	dx,es:[di].adrBaseLow
	mov	bl,es:[di].adrBaseHigh
	mov	bh,es:[di].adrbBaseHi386

	pop	di
        pop     es
        ret

; -------------------------------------------------------
;   SetSegmentAddress   -- This routine will modify the
;       segment base address of the specified segment.
;
;   Input:  AX	    - segment selector
;   Output: DX      - low word of segment address
;           BX      - high word of segment address
;   Errors: None
;   Uses:   All registers preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  SetSegmentAddress

SetSegmentAddress:
        push    si
        push    es

        mov     es,selGDT
	mov	si,ax
	and	si,SELECTOR_INDEX
        mov     es:[si].adrBaseLow,dx
        mov     es:[si].adrBaseHigh,bl
	mov	es:[si].adrbBaseHi386,bh

        pop     es
        pop     si
        ret

; -------------------------------------------------------
;   NSetSegmentAccess	-- This routine will modify the
;	access rights byte of a specified segment.
;
;   Input:  Selector	- segment selector
;	    Access	- Access rights byte value
;   Output: none
;   Errors: Carry set, AX = error code
;   Uses:   All registers preserved

	assume	ds:DGROUP,es:NOTHING,ss:NOTHING
cProc	NSetSegmentAccess,<PUBLIC,NEAR>,<es,si>
	parmW	Selector
	parmW	Access
cBegin
	mov	es,selGDT
	mov	si,Selector
	and	si,SELECTOR_INDEX
	mov	ax,Access
	mov	es:[si].arbSegAccess,al      ; Set access byte.
	and	ah,0F0h			     ; Mask off reserved bits.
	and	es:[si].cbLimitHi386,0fh     ; Clear old extended bits.
	or	es:[si].cbLimitHi386,ah      ; Set new extended bits.
cEnd

; -------------------------------------------------------
;   ParaToLDTSelector	 -- This routine will convert a segment
;       address relative to the start of the exe file into the
;       corresponding selector for the segment.  It searches the
;	LDT to see if a segment is already defined at that address.
;       If so, its selector is returned.  If not, a new segment
;       descriptor will be defined.
;
;   Note:   The LDT and GDT are currently one and the same.
;
;   Input:  AX      - paragraph aaddress of real mode segment
;	    BX	    - access rights byte for the segment
;   Output: AX      - selector for the segment
;   Errors: returns CY set if unable to define a new segment
;   Uses:   AX, all other registers preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
	public	ParaToLDTSelector

ParaToLDTSelector  proc near

        push    bx
        push    cx
        push    dx

; Convert the paragraph address to a linear address and see if there
; is a segment defined at that address.

        mov     dx,ax
        call    FindLowSelector
	jnc	@f			;if so, we don't need to make one

; This segment isn't defined, so we need to create a descriptor for it.

	mov	ax,dx
	call	MakeLowSegment

if DEBUG   ;------------------------------------------------------------
	jnc	ptos80
	Debug_Out "ParaToLDTSelector: can't make selector!"
ptos80:
endif	;DEBUG	--------------------------------------------------------

	jc	ptos90

@@:	or	al,SELECTOR_TI or STD_RING	;look like LDT selector

; All done

ptos90: pop     dx
        pop     cx
        pop     bx
	ret

ParaToLDTSelector	endp


; -------------------------------------------------------
        page
; -------------------------------------------------------
;       DESCRIPTOR TABLE MANIPULATION ROUTINES
; -------------------------------------------------------
;
;   AllocateLDTSelector -- This function will obtain the
;	next free descriptor in the local descriptor table.
;
;   Note:   Currently the LDT and GDT are in the same table!
;
;   Note:   The function InitGlobalDscrTable must have been
;	    called before calling this function.
;
;   Input:  none
;   Output: AX      - selector if one is available
;   Errors: CY clear if successful, AX=0 and CY set if not free selectors
;   Uses:   AX, all else preserved

	assume	ds:DGROUP,es:NOTHING,ss:NOTHING
	public	AllocateLDTSelector

AllocateLDTSelector	proc	near

	call	AllocateSelector		;get a GDT selector
	jc	@f

	or	al,SELECTOR_TI or STD_RING	;say it's in the LDT

@@:	ret

AllocateLDTSelector	endp


; -------------------------------------------------------
;   AllocateDOSXSelector    -- This function will allocate
;	a selector from the special reserved LDT selector
;	pool.
;
;	Arguments - AX = selector to allocate, 0 for any
;	Returns	  - Clear carry on success, set carry on failure
;		    AX = allocated selector, or null
;

	public	AllocateDOSXSelector
AllocateDOSXSelector proc near
	push	es
	push	bx
	mov	es,selGDT
	mov	bx,SEL_DOSX_LAST
	or	ax,ax			; are they particular?
	jz	ads_any

	test	ax,SELECTOR_TI		; do they want an LDT selector?
	jz	ads_fail		; No, too bad.
	and	al,SELECTOR_INDEX
	cmp	ax,SEL_DPMI_LAST	; Is it in the reserved selector pool?
	ja	ads_fail		; No, too bad.
	mov	bx,ax
	cmp	word ptr es:[bx].arbSegAccess,0	; This selector free?
	jnz	ads_fail		; Already in use!
ads_got_one:
        mov     es:[bx].arbSegAccess,0Fh; mark it as allocated
	mov	ax,bx
	or	al,SELECTOR_TI
	clc
	jmp	ads_ret
ads_any:				; allocate any old selector
	cmp	word ptr es:[bx].arbSegAccess,0	; This selector free?
	je	ads_got_one
	sub	bx,8
	jnc	ads_any
ads_fail:
	xor	ax,ax
	stc
ads_ret:
	pop	bx
	pop	es
	ret
AllocateDOSXSelector endp

; -------------------------------------------------------
;   AllocateSelector    -- This function will obtain the
;       next free descriptor in the global descriptor table.
;       The descriptors in the GDT are stored on a linked list
;       of free descriptors.  The cbLimit field of the descriptor
;       is used as the link to the next element of the list. In
;       addition, free descriptors have the access rights byte
;       set to 0.
;
;   Note:   The function InitGlobalDscrTable must have been
;	    called before calling this function.
;
;   Input:  none
;   Output: AX      - selector if one is available
;   Errors: CY clear if successful, AX=0 and CY set if not free selectors
;   Uses:   AX, all else preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  AllocateSelector

AllocateSelector  proc	near

; Get the next free descriptor on the list.

        mov     ax,selGDTFree       ;get head of free list
        or      ax,ax               ;is the list empty
	jnz	alsl20		    ;if so, report error.
	stc			    ;set error flag

	Debug_Out "AllocateSelector: out of selectors!"

        jmp     short alsl90        ;and get out

; We now need to update the new head of list to point to the
; following one on the list.
; Whenever we allocate a descriptor, the access rights byte is set
; to 0Fh.  This marks it as a '386 task gate, which is not legal to
; have in the LDT.  We need to stick something in this byte, because
; having the access rights byte be 0 means that it is free, which is
; no longer the case.

alsl20:

if DEBUG   ;------------------------------------------------------------
	test	al,not SELECTOR_INDEX
	jz	@f
	Debug_Out "AllocateSelector: selGDTFree invalid! #AX"
	and	al,SELECTOR_INDEX
@@:
endif	;DEBUG	--------------------------------------------------------

	push	bx
        push    es
        mov     bx,ax           ;BX points to the descriptor
        mov     es,selGDT       ;ES points to the GDT segment
        push    es:[bx].cbLimit ;push the link field of the descriptor
	pop	selGDTFree	;make it be the new head of the list

        mov     es:[bx].arbSegAccess,0Fh
        pop     es
	pop	bx

	or	al,SELECTOR_TI

;
; All done
alsl90: ret

AllocateSelector  endp


; -------------------------------------------------------
;   AllocateSelectorBlock   -- This function will allocate
;       a set of contiguous descriptors from the global
;       descriptor table.  It will search the GDT from the
;       beginning looking for a sufficiently large contiguous
;       set of descriptors.  When if finds a set, it will
;       then remove each one from the free descriptor list.
;
;   Input:  AX      - Number of selectors needed
;   Output: AX      - starting selector of the block
;   Errors: return CY set if error occurs
;   Uses:   AX modified, all other registers preserved
;           modifies global descriptor table free list

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  AllocateSelectorBlock

AllocateSelectorBlock  proc  near

        push    cx
        push    dx
        push    si
        push    di
        push    es

        mov     es,selGDT
	mov	dx,ax		    ;remember descriptor count in DX
	lsl     di,selGDT           ;stop search at table limit

; Start at the first user selector and search until we find a
; sufficiently large block of contiguous selectors.

        mov     si,SEL_USER
alsb20: mov     ax,si       ;remember the starting one
	mov	cx,dx	    ;number of descriptors to check
alsb30: cmp	word ptr es:[si].arbSegAccess,0	;is this one free
        jnz     alsb40      ;if not, we have to continue looking
        add     si,8        ;bump to next descriptor
        cmp     si,di       ;check if at end of table
        jae     alsb80      ;if so, get out with error
        loop    alsb30      ;repeat for the number of selectors requested
	jmp	short alsb50;we found the block

; This one wasn't free, try the next one

alsb40: add     si,8        ;bump to next descriptor
        cmp     si,di       ;are we at the end of the table.
        jc      alsb20      ;and repeat if not
	jmp	short alsb80;we didn't find it, so report error

; AX has the starting selector of the block of descriptors.  We need
; to remove each of them from the free list.

alsb50: push    ax          ;remember the starting point
        mov     cx,dx       ;get descriptor count
        mov     dx,ax       ;remember current selector number
alsb52: mov     ax,dx
        call    RemoveFreeDescriptor
        add     dx,8
        loop    alsb52
	pop	ax	    ;restore starting selector

	or	al,SELECTOR_TI

        clc
        jmp     short alsb90

; Couldn't find them, so return error.

alsb80: stc

	Debug_Out "AllocSelectorBlock: Failed!"

alsb90: pop     es
        pop     di
        pop     si
        pop     dx
        pop     cx
	ret

AllocateSelectorBlock  endp


; -------------------------------------------------------
;   RemoveFreeDescriptor    -- This routine will remove the
;       specified descriptor from the free descriptor list
;       of the GDT.
;
;   Input:  AX      - selector of the descriptor to remove
;           ES      - segment address of GDT
;   Output: none
;   Errors: none
;   Uses:   AX used, all other registers preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  RemoveFreeDescriptor

RemoveFreeDescriptor  proc  near

        push    si
	push	di

	and	ax,SELECTOR_INDEX	;clear table/pl bits

; Check that the segment is really free.

	mov	si,ax		;Segment index
	cmp	word ptr es:[si].arbSegAccess,0 ; Should be 0 if free
	jnz	rmfd80		;Error if segment is not free!
;
        xor     di,di
        mov     si,selGDTFree   ;start at the head of the list.

; Look for a selector matching the one to free

rmfd20: or      si,si           ;check for end of list.
        jz      rmfd90          ;and get out if so

        cmp     ax,si           ;is this the one we are looking for
        jz      rmfd40
        mov     di,si
        mov     si,es:[si].cbLimit  ;point SI at next one in the list
        jmp     rmfd20          ;and repeat

; We found the one we want, so now remove it from the list.

rmfd40: mov     es:[si].arbSegAccess,0Fh
        mov     ax,es:[si].cbLimit
        or      di,di           ;is it the head of the list
        jz      rmfd50

; The one we have isn't the head of the list, so make the previous
; list element point at the one beyond the one being removed.

        mov     es:[di].cbLimit,ax
        jmp     short rmfd90

; The one we have is the head of the list. Make the head of the list
; point to the one following the one being removed.

rmfd50:
	mov	selGDTFree,ax
	jmp	short rmfd90

rmfd80: stc			;Flag allocation error

	Debug_Out "RemoveFreeDescriptor: Failed!"

rmfd90: pop     di
        pop     si
	ret

RemoveFreeDescriptor  endp


; -------------------------------------------------------
;   FreeSelector        --  This routine will mark the segment
;       descriptor for the specified selector as free.  This
;       is used to release a temporary selector when no longer
;       needed.  The descriptor is marked as free by setting the
;       access rights byte to 0 and placing it on the free list.
;
;   Note:   This routine can only be called in protected mode.
;
;   Input:  AX      - selector to free
;   Output: none
;   Errors: CY clear if no error, set if selector is invalid
;   Uses:   AX used, all other registers preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  FreeSelector

FreeSelector	proc	near

        push    bx
        push    es

; Check for this being a valid selector.

	mov	es,selGDT
	mov	bx,es
	lsl	bx,bx
	cmp	ax,bx	;make sure it is in the range of the table
	jnbe	frsl80

	mov	bx,ax
	and	bx,SELECTOR_INDEX	;clear unwanted bits

; We have a legitimate selector, so set the access rights byte to 0, and
; place it at the head of the free list.

	cmp	word ptr es:[bx].arbSegAccess,0	;already marked as free?
	jz	frsl80			;  yes, don't free it again!

	mov	word ptr es:[bx].arbSegAccess,0
;
; If it is one of the "special" selectors, then we are done.
;	
	cmp	bx,SEL_USER
	jb	frsl90

        mov     ax,selGDTFree           ;pointer to current head of list
        mov     es:[bx].cbLimit,ax      ;store in link field of this dscr.
        mov     selGDTFree,bx           ;make this one be the head of list.

        clc
        jmp     short frsl90

; Bogus selector given.  Return error.

frsl80: stc

	Debug_Out "FreeSelector failed, #AX invalid or not used!?"

frsl90: pop     es
        pop     bx
frsl99: ret

FreeSelector	endp

; -------------------------------------------------------
;   FreeSelectorBlock   -- This routine will free the specified
;       range of segment descriptors in the global descriptor
;       table.
;
;   Input:  AX      - starting selector in the range
;           CX      - number of selectors to free
;   Output: none
;   Errors: returns CY set if error occurs
;   Uses:   AX, all else preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  FreeSelectorBlock

FreeSelectorBlock  proc  near

        jcxz    frsb99
        push    cx
frsb20: push    ax
        call    FreeSelector
        pop     ax
        jc      frsb90
        add     ax,8
        loop    frsb20
frsb90: pop     cx
frsb99: ret

FreeSelectorBlock  endp


; -------------------------------------------------------
;   FindLowSelector  -- This function will search the global
;       descriptor table for a descriptor matching the given
;       address.
;
;   Input:  AX	    - real mode paragraph to search for
;	    BX	    - access rights byte for the segment
;   Output: AX      - selector corresponding to input paragraph address
;   Errors: returns CY set if specified descriptor not found
;   Uses:   AX, all else preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  FindLowSelector

FindLowSelector:
        push    bx
        push    dx
;
	mov	dx,ax
	push	bx
	call	ParaToLinear
	pop	ax
	mov	bh,al
        call    FindSelector
;
        pop     dx
        pop     bx
        ret

; -------------------------------------------------------
;   FindSelector    -- This function will search the global
;       descriptor table for a segment descriptor matching
;	the specified linear byte address.
;
;	Note that this routine cannot be used to find
;	selectors pointing to addresses above 16 Megabytes.
;	This is not really a problem, since the routine
;	is used to find selectors in real mode DOS land
;	most of the time.
;
;	This routine will only return selectors that belong
;	to DOSX.  A selector belongs to DOSX if it is in
;	the range SEL_DOSX_FIRST to SEL_DOSX_LAST.
;
;   Input:  DX      - low word of linear byte address
;	    BL	    - high byte of linear address
;	    BH	    - access rights byte for the segment
;   Output: AX      - selector of corresponding segment
;   Errors: returns CY set if specified descriptor not found
;   Uses:   AX used, all other registers preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  FindSelector

FindSelector	proc	near

        push    si
	push	es
	push	cx

; Limit search to selectors we own.

	mov	si,SEL_DOSX_LAST
        mov     es,selGDT

; Look for a descriptor matching the address in BL:AX

fnds20: cmp	word ptr es:[si].arbSegAccess,0
        jz      fnds28          ;skip if unused descriptor
        cmp     bl,es:[si].adrBaseHigh
        jnz     fnds28
        cmp     dx,es:[si].adrBaseLow
	jnz	fnds28
	cmp	es:[si].cbLimit,0ffffh
	jnz	fnds28		;skip unless dscr has 64k limit
	mov	cl,bh
	xor	cl,es:[si].arbSegAccess
	and	cl,NOT AB_ACCESSED
	jz	fnds90
fnds28: sub	si,8			;bump to next descriptor
	jnc	fnds20          	;if still less, continue on.

; Hit the end of the GDT and didn't find one.  So return error.

fnds80: stc
        jmp     short fnds99

; We found it, so return the selector

fnds90: mov	ax,si
fnds99: pop	cx
	pop	es
        pop     si
	ret

FindSelector	endp



; -------------------------------------------------------
; DupSegmentDscr        -- This function will duplicate the specified
;   segment descriptor into the specified destination descriptor.  The
;   end result is a second segment descriptor pointing to the same place
;   in memory as the first.
;
;   Input:  AX      - selector of segment descriptor to duplicate
;           BX      - selector of the segment descriptor to receive duplicate
;   Output: none
;   Errors: none
;   Uses:   All registers preserved.	Modifies the segment
;           descriptor for the specified segment.  If this selector happens
;           to be in a segment register when this routine is called, that
;           segment register may end up pointing to the new location.

        assume  ds:DGROUP,es:NOTHING
        public  DupSegmentDscr

DupSegmentDscr	proc	near

        push    cx
        push    si
        push    di
        push    ds
        push    es

        mov     si,ax
	mov	di,bx
	and	si,SELECTOR_INDEX
	and	di,SELECTOR_INDEX
        mov     es,selGDT
        mov     ds,selGDT
        assume  ds:NOTHING
	mov	cx,4
	cld
	rep	movs word ptr [di],word ptr [si]

        pop     es
        pop     ds
        pop     di
        pop     si
        pop     cx
        ret

DupSegmentDscr	endp

IFDEF	ROM
; -------------------------------------------------------

DXPMCODE ends

; -------------------------------------------------------

DXCODE  segment
	assume	cs:DXCODE
ENDIF

; -------------------------------------------------------
; NSetSegmentDscr    -- This function will initialize the
;       specified descriptor table entry with the specified data.
;
;   This function can be called in real mode or protected mode.
;
;   Input:
;		Param1	- WORD segment selector
;		Param2	- DWORD 32-bit segment base address
;		Param3	- DWORD 32-bit segment limit
;		param4	- WORD segment access/type
;   Output: returns selector for the segment
;   Errors: none
;   Uses:   Flags

	assume	ds:DGROUP,es:NOTHING,ss:NOTHING
cProc	NSetSegmentDscr,<PUBLIC,FAR>,<es,di,ax,bx>
	parmW	Selector
	parmD	Base
	parmD	Limit
	parmW	Access
cBegin
	mov	es,selGDT
	mov	di,Selector
	and	di,SELECTOR_INDEX

	mov	ax,off_Base			; Set segment base
	mov	es:[di].adrBaseLow,ax
	mov	ax,seg_Base
	mov	es:[di].adrBaseHigh,al
	mov	es:[di].adrbBaseHi386,ah

	mov	ax,word ptr Access
	and	ax,070ffh			; clear 'G' bit and
						; extended limit bits
	mov	word ptr es:[di].arbSegAccess,ax
						; set access
	mov	ax,seg_Limit
	mov	bx,off_Limit			; AX:BX = segment limit
	test	ax,0fff0h			; big?
	jz	ssd_0				; No
	shr	bx,12d				; Yes, make it page granular.
	shl	ax,4d
	or	bx,ax
	mov	ax,seg_Limit
	shr	ax,12d
	or	al,080h				; set 'G' bit
ssd_0:
	or	es:[di].cbLimitHi386,al 	; set high limit
	mov	es:[di].cbLimit,bx		; set low limit
cEnd

IFDEF	ROM
; -------------------------------------------------------

DXCODE  ends

; -------------------------------------------------------

DXPMCODE  segment
	assume	cs:DXPMCODE
ENDIF

; -------------------------------------------------------
;   MakeLowSegment      -- This function will create a segment
;       descriptor for the specified low memory paragraph address.
;       The segment length will be set to 64k.  The difference
;       between this and MakeScratchSelector is that this function
;       allocates a new segment descriptor in the user area of
;       the global descriptor table, thus creating a more or less
;       permanent selector.  MakeScratchSelector always uses the
;       same descriptor location in the descriptor table, thus
;       creating a very temporary selector.
;
;   Input:  AX      - paragraph address in low memory
;	    BX	   - access rights word for the segment
;   Output: AX      - selector to use to access the memory
;   Errors: returns CY clear if no error, CY set if unable to
;           allocate a segment descriptor
;   Uses:   AX used, all else preserved

        assume  ds:DGROUP,es:NOTHING,ss:NOTHING
        public  MakeLowSegment

MakeLowSegment	proc	near

; We need to allocate a segment descriptor, convert the paragraph address
; to a linear byte address, and then initialize the allocated segment
; descriptor.

        push    dx
	push	cx

	mov	cx,bx
        mov     dx,ax               	;paragraph address to DX
	xor	ax,ax
        call    AllocateDOSXSelector    ;get a segment descriptor to use
	jnc	mksl80	
	Debug_Out "DOSX: Cannot find a reserved selector, using one from common pool."
	call	AllocateSelector
        jc      mksl90              	;get out if error
mksl80:
	call	ParaToLinear
	cCall	NSetSegmentDscr,<ax,bx,dx,0,0FFFFh,cx>

	pop	cx
mksl90: pop     dx
	ret

MakeLowSegment	endp

; -------------------------------------------------------
;   ParaToLinear
;
;   This function will convert a paragraph address in the lower
;   megabyte of memory space into a linear address for use in
;   a descriptor table.
;
;   Input:  DX      - paragraph address
;   Output: DX      - lower word of linear address
;	    BX	   - high word of linear address
;   Errors: none
;   Uses:   DX, BL used, all else preserved

        assume  ds:NOTHING,es:NOTHING,ss:NOTHING
        public  ParaToLinear

ParaToLinear	proc	near

        mov     bl,dh
        shr     bl,4
	shl	dx,4
	xor	bh,bh
	ret

ParaToLinear	endp

DXPMCODE    ends

;
;****************************************************************

        end
