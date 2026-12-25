	PAGE    ,132
	TITLE   DXSTRT.ASM -- Dos Extender Startup Code

; Copyright (c) Microsoft Corporation 1988-1991. All Rights Reserved.

;****************************************************************
;*                                                              *
;*      DXSTRT.ASM      -   Dos Extender Startup Code           *
;*                                                              *
;****************************************************************
;*                                                              *
;*  Module Description:                                         *
;*                                                              *
;*  This module contains the executive initialization code for  *
;*  the Dos Extender.  The module DXBOOT.ASM contains the code  *
;*  specific to starting up the Dos Extender.  The module       *
;*  DXINIT.ASM contains the code specific to starting up the    *
;*  child program of the Dos Extender.  The code in these       *
;*  two modules is discarded at the end of the initialization.  *
;*  The code in this module calls the initialization routines   *
;*  in the other to init modules, and then performs the final   *
;*  juggling of things to throw away the low memory init code,  *
;*  and transfer control to start up the child program.         *
;*                                                              *
;****************************************************************
;*  Revision History:                                           *
;*                                                              *
;*  01/09/91 amitc  At exit time Co-Processor being reset	*
;*  08/08/90 earleh DOSX and client privilege ring determined   *
;*      by equate in pmdefs.inc                                 *
;*  12/08/89 jimmat  Added call to reenable EMM driver.         *
;*  08/29/89 jimmat  Restores Int 2Fh vector at exit            *
;*  08/20/89 jimmat  Removed A20 code, since HIMEM version 2.07 *
;*                   A20 code now works properly.               *
;*  06/28/89 jimmat  Now calls OEM layer instead of NetMapper   *
;*  06/16/89 jimmat  Implemented Windows/386 startup/exit Int   *
;*                   2Fh calls and ifdef'd combined EXE code    *
;*  05/17/89 jimmat  ChildTerminationHandler sets its SS:SP     *
;*  04/18/89 jimmat  Added calls to init/term NetBIOS mapper    *
;*  03/28/89 jimmat  Incorporated bug fix from GeneA related    *
;*                   to nested GP faults in ChildTermHandler    *
;*  03/11/89 jimmat  Added support for TSS & LDT                *
;*  03/07/89 jimmat   converted to use WDEB386                  *
;*  02/27/89 (GeneA): shrink initial memory block size on entry *
;*  02/25/89 (GeneA): added support for combined exe file where *
;*      the Dos Extender and the child reside in the same exe   *
;*      file.                                                   *
;*  02/17/89 (GeneA): fixed error termination code for startup  *
;*      errors that occur while in protected mode               *
;*  02/14/89 (GeneA): added code to reduce size of real mode    *
;*      code segment to throw away initialization code.         *
;*  01/31/89 (GeneA):   created by copying code from the old    *
;*      DXINIT.ASM                                              *
;*                                                              *
;****************************************************************

.286p

; -------------------------------------------------------
;               INCLUDE FILE DEFINITIONS
; -------------------------------------------------------

.sall
.xlist
include segdefs.inc
include gendefs.inc
include pmdefs.inc
if VCPI
include dxvcpi.inc
endif
include smartdrv.inc
IFDEF	ROM
include dxrom.inc
ENDIF
.list

; -------------------------------------------------------
;           GENERAL SYMBOL DEFINITIONS
; -------------------------------------------------------


WIN386_INIT     equ     1605h           ;Win/386 startup Int 2Fh
WIN386_EXIT     equ     1606h           ;Win/386 shutdown Int 2Fh

WIN386_DOSX     equ     0001h           ;Win/386 init/exit really DOSX flag


; -------------------------------------------------------
;           EXTERNAL SYMBOL DEFINITIONS
; -------------------------------------------------------

	extrn   InitDosExtender:NEAR
	extrn   ReleaseXmemHeap:NEAR
	extrn   RestoreRMIntrVectors:NEAR
	extrn	InitXmemHeap:NEAR
	extrn   AllocateLDTSelector:NEAR
	extrn	SaveRMIntrVectors:NEAR
	extrn   EnterRealMode:NEAR
	extrn   EnterProtectedMode:NEAR
	extrn   InitializeOEM:NEAR
	extrn   TerminateOEM:NEAR
if NOT VCPI
	extrn   EMMEnable:NEAR
endif

if VCPI
externNP   FreeEMSHandle
	extrn	PatchQEMM386:NEAR
	extrn	PATCHMAX:NEAR
endif
	extrn	AllocateXmemBlock:NEAR

IFDEF ROM
	extrn	ROMEntry:NEAR
	extrn	ROMCleanUp:NEAR
	extrn	ROMInitLDT:NEAR
	extrn	InvokeROMChild:NEAR
ENDIF

; -------------------------------------------------------
;           DATA SEGMENT DEFINITIONS
; -------------------------------------------------------

DXDATA  segment

	extrn   fHPVectra:BYTE
	extrn   A20EnableCount:WORD
	extrn   lpfnUserMouseHandler:DWORD
	extrn   lpfnUserPointingHandler:DWORD
	extrn	f286_287:BYTE

if VCPI
	extrn   fVCPI:BYTE
	extrn   segBootPmode:WORD
endif

	extrn   fDebug:BYTE

	org	0

	public	rgwStack
;
; Pmode fault handler stack used during initialization only.
;
	    dw	    80h dup (?)
rgwStack    label   word

	public	pbReflStack,pbInitReflStack
CB_REFLSTACK    =   CB_STKFRAME_MAX * C_STKFRAME_MAX

IFDEF ROM
; ROM does not resrv spc for refl stk. Its allocted at strtup in ROMEntry
; so we can't rely on the InitialStack label
pbReflStack     dw  offset dgroup:bReflStack + CB_REFLSTACK
pbInitReflStack dw  offset dgroup:bReflStack + CB_REFLSTACK
ELSE
pbReflStack     dw  offset dgroup:InitialStack
pbInitReflStack     dw  offset dgroup:InitialStack
ENDIF

	public	npEHStackLimit,selEHStack

npEHStackLimit	dw	offset DGROUP:rgwStack
selEHStack	dw	SEL_STACK_ALIAS or STD_RING

	public  cdscGDTMax, selGDTFree, segGDT, selGDT

cdscGDTMax      dw      CDSCGDTDEFAULT

selGDTFree      dw      ?       ;head of list of free descriptors in GDT

segGDT          dw      0       ;real mode paragraph address of the GDT
				; This variable always stores the real mode
				; paragraph address

selGDT          dw      0       ;current mode segment/selector for the GDT
				; segment.  This variable holds the real
				; mode paragraph address during initialization
				; and then holds the protected mode selector
				; when running in protected mode.

	public  bpGDT, bpGDTcb, bpGDTbase

bpGDT           label   fword
bpGDTcb         dw      ?
bpGDTbase       dd      ?


	public  cdscIDTMax, segIDT, selIDT

cdscIDTMax      dw      CDSCIDTDEFAULT
segIDT          dw      0
selIDT          dw      0

	public  bpIDT, bpIDTcb, bpIDTbase

bpIDT           label   fword
bpIDTcb         dw      ?
bpIDTbase       dd      ?

	public  bpRmIVT

bpRmIVT         dq      0FFFFh  ;This is the segment descriptor for the real
				; mode interrupt vector table.

	public  selDOSScr

selDOSScr       dw      0       ;Scratch selector used for DOS mapping

	public  lpfnXMSFunc

lpfnXMSFunc     dd      0       ;far pointer to XMS memory driver entry point

	public	lpfnXMSActualFunc

lpfnXMSActualFunc	 dd	 0	 ;far pointer to XMS memory driver entry point

	public	idCpuType

idCpuType       dw      0

	public  segPSP, selPSP

segPSP          dw      ?       ;segment address of Dos Extender PSP
selPSP          dw      ?       ;selector for Dos Extender PSP
				; code during processing of GP faults

	public  selPSPChild, segPSPChild

segPSPChild     dw      ?       ;real mode segment address of child's PSP
selPSPChild     dw      ?       ;selector of child program's PSP

	public  regChildSP,  regChildSS,  regChildIP,  regChildCS

regChildSP      dw      ?       ;initial user stack pointer from exe file
regChildSS      dw      ?       ;initial user stack segment from exe file
regChildIP      dw      ?       ;initial user program counter from exe file
regChildCS      dw      ?       ;initial user code segment from exe file

	public  hmemDOSX

hmemDOSX        dw      0

	public 	segDXCode
segDXCode	dw	?		;holds real mode paragraph address
					; of the code segment
IFDEF	ROM
		public	segDXData

segDXData	dw	?		;holds real mode paragraph address
					; of the data segment
ENDIF
	public  fMicroChannel

fMicroChannel   db      0       ;NZ if running on a Micro Channel system

	public  fFaultAbort, ExitCode

fFaultAbort     db      0       ;NZ if terminating due to unrecoverable fault
ExitCode        db      0FFh    ;exit code to use when terminating
fQuitting       db      0

fEMbit		db	0FFh	;MSW EM bit at startup (FF = not checked yet)

	public fUsingHMA
fUsingHMA	db	0FFh	; 0FFh = haven't tried, 0 = no, 1 = yes


; The one and only Task State Segment is here (it's too small to allocate
; a block for it in extended memory)

	public  sysTSS

sysTSS  TSS286  <>


; After initialization is complete, the following buffers (rgbXfrBuf0 and
; rgbXfrBuf1) are used to transfer data between real mode address space
; and protected mode address space during the processing of various interrupt
; function calls.  During the initialization process, these buffers are also
; used as temporary work space as described below:
;   CheckCPUType uses the first 6 bytes of rgbXfrBuf0 as scratch space.
;   The functions for moving the Dos Extender protected mode code segment
;   and the GDT and IDT use rgbXfrBuf0 as buffer space for building a
;   parameter block.  The child loading code in DXINIT.ASM uses the buffer
;   RELOC_BUFFER for holding the base part of the file name (name.exe portion)
;   of the child exe file while determining the complete path to the child
;   in the case where the child name is specified on the command line.  Note,
;   this buffer is also used for holding sectors from the relocation table
;   while loading the program, but that occurs after the child exe file name
;   has been determined.
;   The child loading code in DXINIT.ASM also uses rgbXfrBuf1 to hold several
;   buffers as well.  The locations and purposes of these buffers are
;   described in GENDEFS.INC.  All of the buffers are defined with equates
;   named EXEC_?????
;
;   The file search logic in DXFIND.ASM assumes some parameters are setup in
;   the rgbXfrBuf1 file name buffers.  Some of the code was moved from
;   DXINIT.ASM to DXFIND.ASM.

	public      rgbXfrBuf0, rgbXfrBuf1
	public      npXfrBuf0,  npXfrBuf1

	align       2

rgbXfrBuf0  db      CB_XFRBUF0 dup (?)
rgbXfrBuf1  db      CB_XFRBUF1 dup (?)

npXfrBuf0   dw      offset DGROUP:rgbXfrBuf0
npXfrBuf1   dw      offset DGROUP:rgbXfrBuf1

IFNDEF ROM	;--------------------------------------------------------

; Parameter block for passing to DOS EXEC call to run the child
; program.
;
public  exec_par_blk

exec_par_blk    dw  0
cmd_off         dw  OFFSET EXEC_CMNDLINE
cmd_seg 	dw  DXDATA
		dw  OFFSET EXEC_FCB0
fcb1_seg        dw  DXDATA
		dw  OFFSET EXEC_FCB1
fcb2_seg	dw  DXDATA

ENDIF	;ROM	---------------------------------------------------------


; The following variables are used during reading the relocation table
; from the exe file and relocating the child program.

	public  fhExeFile
	public  clpRelocItem
	public  plpRelocItem

fhExeFile       dw      ?       ;DOS file handle for the exe file
clpRelocItem    dw      ?       ;number of relocation items in the exe file
plpRelocItem    dw      ?       ;pointer to next relocation item in the table

	public	SMRTDRVDelta, SMRTDRVName

SMRTDRVDelta    SD_IOCTL_WR_GrwShrk <,0>        ; Struc to IOCTL write SMARTDRV
SMRTDRVName	db	SD_DEV_NAME		; Name for smart drive opens

szDebugHello	label	byte
if	DEBUG
	db	'DOSX: Beginning protected mode initialization.',13,10,0
endif
	db	0

IFDEF	ROM
	public	PrevInt2FHandler

PrevInt2FHandler dd	?	;previous real mode Int 2F handler
ENDIF

szWinKernel	db	'krnl'
szWinKernelVer  db      '286.exe',0

DXDATA  ends

DXIDATA segment
;
; This is the stack area used while running in the interrupt reflector.
; This is divided up into a number of stack frames to allow reentrant
; execution of the interrupt reflector.  The stack pointer pbReflStack
; indicates the current stack frame to use.  Each entry into the interrupt
; reflector decrements this variable by the size of the stack frame, and
; each exit from the interrupt reflector increments it.


	align word

	public	StackGuard
StackGuard	dw  STACK_SIGNATURE	;unlikely value to check for stk overrun

	public	bReflStack
bReflStack	label byte

; ROM does not resrv spc for refl stk. Its allocted at strtup in ROMEntry
ifndef ROM
stack_goes_here      db  CB_REFLSTACK dup (0)

InitialStack	label byte
endif

DXIDATA ends

; -------------------------------------------------------
	page
; -------------------------------------------------------
;               CODE SEGMENT VARIABLES
; -------------------------------------------------------

DXCODE  segment

ErrMsg  MACRO   name
	extrn   ER_&name:BYTE
ERC_&name       equ offset ER_&name
	ENDM
if	VCPI
	ErrMsg	VCPI
endif	;VCPI
	ErrMsg	CPUTYPE
	ErrMsg	DXINIT
	ErrMsg	PROTMODE
	ErrMsg	NOHIMEM
	ErrMsg	EXTMEM
	ErrMsg	NOEXE

	extrn	CodeEnd:NEAR
	extrn	ER_DXINIT:BYTE
	extrn	ER_REALMEM:BYTE
	extrn	RMDefaultInt24Handler:FAR
IFNDEF ROM
	extrn	ParseCommandLine:NEAR
ELSE
    if1
	%out what about ParseCommandLine in ROM????
    endif
ENDIF
	extrn	strcpy:NEAR
	extrn   FindFIle:NEAR

IFNDEF	ROM
	public	segDXData

segDXData       dw      ?       ;holds the real mode paragraph address
				; of the data segment

	public  PrevInt2FHandler, PrevInt69Handler

PrevInt2FHandler dd     ?       ;previous real mode Int 2F handler
PrevInt69Handler dd     ?       ;previous HP Vectra A & A+ keyboard interrupt

ENDIF

IFDEF	ROM
externFP	NSetSegmentDscr
; ROM does not resrv spc for refl stk. Its allocted at strtup in ROMEntry
; using this code-seg var
	public cReflStackspace
cReflStackspace    dw   CB_REFLSTACK
ENDIF

DXCODE	ends


DXPMCODE    segment

	extrn	PmIntrDos:NEAR
	extrn	CodeEndPM:NEAR
	extrn	PMAbort:NEAR
	extrn	AllocateXmemBlock:NEAR
externNP FreeSpace
	extrn	szRanOutOfMem:BYTE

	org     0

IFDEF	ROM	;--------------------------------------------------------

	extrn	segRomDXCODE:ABS

	public	selDgroupPM;, segDXCodePM

selDgroupPM	dw	SEL_DXDATA OR STD_RING	;This variable contains the
						; data segment selector
;segDXCodePM	dw	segRomDXCODE	;This variable contains the paragraph
					; address of the real mode code segment

ELSE	;ROM	---------------------------------------------------------

	public	selDgroupPM, segDXDataPM

selDgroupPM     dw      ?       ;This variable always contains the
				; data segment selector
segDXDataPM     dw      ?       ;This variable contains the paragraph
				; address of the data segment
ENDIF	;ROM	---------------------------------------------------------


IFNDEF	ROM
externFP	NSetSegmentDscr
ENDIF

DXPMCODE    ends

; -------------------------------------------------------

DXCODE	segment
	assume	cs:DXCODE

; -------------------------------------------------------
;               DOS EXTENDER ENTRY FUNCTION
; -------------------------------------------------------
;
; This is the program entry point for the Dos Extender.  This
; function decides if the Dos Extender is being run as a single
; time operation to extend a single program, or if it is being
; run as a TSR to wait for programs to request its services
; later on.
;

	assume	ds:PSPSEG,es:PSPSEG,ss:NOTHING
	public  start

start:

IFDEF	ROM	;--------------------------------------------------------

	call	ROMEntry		;setup special ROM environment
	jnc	@F
	mov	ax, 4C01h
	int	21h
@@:
	assume	ds:DGROUP

	mov	ax,ds			;code below expects DGROUP in ax

ELSE	;ROM	---------------------------------------------------------

; Set up the initial segment registers.

	mov     ax,DGROUP
	mov     ds,ax
	assume  ds:DGROUP

ENDIF	;ROM	---------------------------------------------------------

	mov	segPSP,es	;save the PSP segment address

	mov     ss,ax
	mov	sp,offset DGROUP:rgwStack
	assume	ss:DGROUP

if VCPI
	call	PatchQEMM386
	or	ax,ax
	jnz	@F
	call	PATCHMAX
@@:
endif

; Issue the Win/386 startup Int 2Fh (almost) first thing

	push	ds

	mov     ax,WIN386_INIT  ;gives other PM software a chance
	xor     bx,bx           ;  to disable itself, release XMS, etc.
	mov     cx,bx
	mov     si,bx
	mov     ds,bx
	mov     es,bx
	assume	ds:NOTHING, es:NOTHING
	mov     dx,WIN386_DOSX
	mov     di,DXVERSION
	int     2Fh

	pop	ax		;restore ds/es DGROUP addressability
	mov     ds,ax
	mov     es,ax
	assume	ds:DGROUP, es:DGROUP


	jcxz    Allow_Startup   ;if cx still == 0, keep going (we ignore
				;  all the other possible return values)
	mov     ExitCode,2      ;  otherwise we should abort now
	jmp     RealModeCleanUp

Allow_Startup:

; Initialize the Dos Extender

	call    InitDosExtender         ;NOTE: passes data to InitChildProgram
	jnc     @F                      ;  in rgbXfrBuf1 -- don't overwrite it!
	jmp	strt88
@@:

;
; Set up the INT 24h handler.  The default INT 24h handler fails the
; system call in progress, for DPMI compatibility.
;

	push	ds
	mov	ax,cs
	mov	ds,ax
	mov	dx,offset DXCODE:RMDefaultInt24Handler
	mov	ax,2524h
	int	21h
	pop	ds

; Save the state of the MSW EM bit (Emulate Math coprocessor), and turn
; it off (win87em wants it off).

	smsw    ax

	out1    <What to do about this?>

	test    al,01h                  ;in V86 mode?
	jnz     @f                      ;  can't do the lmsw if so

	push    ax
	and     al,04h
	mov     fEMbit,al
	pop     ax
	and     al,not 04h
	lmsw    ax
@@:

; Switch the machine into protected mode.

	cli
	call	SaveRMIntrVectors

	SwitchToProtectedMode

	public	DXPMInit
DXPMInit	LABEL	BYTE

if	DEBUG
	Trace_Out "*******************************************************************************"
	Trace_Out "*******************************************************************************"
	Trace_Out "****                                                                       ****"
	Trace_Out "****            THIS IS A DEBUG RELEASE THIS IS A DEBUG RELEASE            ****"
	Trace_Out "****                                                                       ****"
	Trace_Out "*******************************************************************************"
	Trace_Out "*******************************************************************************"
endif
;
; The following code MUST appear in both the retail and debug versions.
; It uses a side effect of the WDEB386 conditional breakpoint command
; to cause WDEB386 to initialize its copy of the protected mode IDT
; register. [ERH] 06-Dec-1990
;
	cmp	fDebug,0
	je	@F
	lea	si,szDebugHello
	mov	ax,0F001h	; WDEB386 conditional breakpoint
	int	41h
@@:

	assume	ds:DGROUP,es:NOTHING

	mov     ax,SEL_IDT
	mov     selIDT,ax
	mov     ax,SEL_LDT_ALIAS
	mov     selGDT,ax

; Initialize the LDT now that we are in protected mode.  First, set the
; contents to zero.

	mov	es,selGDT		; actually LDT
	assume  es:NOTHING
	mov     cx,cdscGDTMax
	shl     cx,2                    ; CX = words in LDT segment
	xor     ax,ax                   ; AX = 0
	mov     di,ax
	cld
	rep     stosw                   ; CX = 0

	dec	cx			; CX = 0FFFFh

;
; Set the two scratch selectors to 64k data starting at zero.  Actual
; addresses set as used.
;
	cCall   NSetSegmentDscr,<SEL_SCR0,ax,ax,ax,cx,STD_DATA>
	cCall   NSetSegmentDscr,<SEL_SCR1,ax,ax,ax,cx,STD_DATA>

; Place all descriptors beginning at SEL_USER on a linked list of
; free descriptors.  A descriptor is identified as being free by
; being on this list, and also by having the access rights byte set
; to 0.  The cbLimit field of the descriptor is used as the link to
; the next descriptor on the list.  Note: the GDT was initialized
; to 0 above, so the access rights byte is already 0 on these.

	mov     di,SEL_USER and SELECTOR_INDEX
	mov     selGDTFree,di           ;init head of free list pointer
	mov	dx,es
	lsl	dx,dx
	mov     ax,di                   ;pointer to current descriptor

igdt50: add     ax,8                    ;point to following one
	mov	es:[di].cbLimit,ax	;store as link in this descriptor
	mov	es:[di].adrBaseHigh,80h ;so DPMI users don't think sel is free
	jc      igdt58                  ;in case of segment wrap around
	cmp     ax,dx                   ;are we at the end of the table
	jnc     igdt58                  ;if so, then get out of loop
	mov     di,ax                   ;point at the next one
	jmp     igdt50                  ;and repeat

; We just set the link field of the last one in the list to point to
; a bogus location.  So we need to go back and set it to 0 to indicate
; end of list.

igdt58: mov     es:[di].cbLimit,0


IFDEF	ROM

; Initialize the predefined LDT descriptors/selectors for the ROM version.
; This has to be done now since the ROM Image Builder starts allocating
; at SEL_USER.

	call	ROMInitLDT

ENDIF


; Allocate a scratch selector for DOS mapping

	call    AllocateLDTSelector
	mov     selDOSScr,ax

	sti                             ;don't need ints disabled

; Initialize the extended memory heap

	call    InitXmemHeap

;
; Get the extended memory block for client exception handlers to use for a
; stack.  If this fails, we die.
;
	xor	bx,bx
	mov	dx,bx
	mov	cx,CB_EHSTACK

	call	AllocateXmemBlock
	jnc	couldgetehstack

	push	ds
	push	cs
	pop	ds
	assume	ds:nothing
	mov	dx,offset DXPMCODE:szRanOutOfMem

	pmdossvc 9h

	pop	ds
	assume	ds:dgroup

	mov	al,0FFh 		;error code of FF
	pmdossvc  4Ch			;and quit

	int	3			;should never get here!

couldgetehstack:
	assume	ds:dgroup
	mov	selEHStack,ax
	mov	npEHStackLimit,CB_EHSTACK - 4

IFNDEF	ROM	;--------------------------------------------------------

	cCall   FreeSpace               ; AX:DX = total free space in heap
					; BX:CX = largest free block
					; Both above are in bytes.
	shr	ax,4			; AX = megabytes free in heap
	mov	si,ax

	SwitchToRealMode

; Parse the command line, and locate the child exe file

	call    ParseCommandLine

if WINDOWS	;--------------------------------------------------------

; If this is a Windows specific version of DOSX, we only run one child EXE
; (krnl?86.exe).

	mov	ax,ds
	mov	es,ax
	assume	es:DGROUP

	xor	ax,ax			; AX = 0

	cmp	si,CMBKRNL386		; Enough memory for KRNL386?
	jc	@F
	cmp     idCpuType,2		; Right processor?
	je      @F
	inc     szWinKernelVer		; Yes, let's try it!
@@:
strt60:
	mov     si,offset DXDATA:szWinKernel
	mov     di,offset RELOC_BUFFER

	call    strcpy

endif   ;WINDOWS        -------------------------------------------------

	call    FindFile                ;setup done by ParseCommandLine
	jnc     strt78
	cmp	idCpuType,2
	je	strt70
	or	ax,ax
	jne	strt70
	inc	ax			; AX = 1, means we tried once
;
; Machine is a 386, and we did not find whatever kernel we were
; looking for.  So, we look for the other one.  The next line toggles
; a '2' to a '3 and a '3' to a '2'.
;
	xor	szWinKernelVer,al
	jmp	strt60
strt70:
	mov     ax,ERC_NOEXE
	jmp     short strt88
strt78:

; Shrink the size of our real mode code segment to throw away init code.

	mov	bx,offset RGROUP:CodeEnd + 10h
	shr	bx,4
	add	bx,segDXCode
	sub	bx,segPSP
	push	es
	mov     es,segPSP
	dossvc  4Ah
	pop	es

	SwitchToProtectedMode

ENDIF	;ROM	---------------------------------------------------------

; Initialize the OEM layer.  This can allocate DOS memory, so it goes
; after the final program shrink.

	call    InitializeOEM           ;currently initializes NetBIOS mapper

if1
%OUT	InitializeOEM can fail!!!!!
endif

; Exec the child application

	SwitchToRealMode
	sti


IFDEF	ROM	;--------------------------------------------------------

	call	InvokeROMChild			;setup ROM child environment
						;  and invoke the child app

	;DOS will transfer directly to ChildTerminationHandler if child
	;does a DOS Exit call, comes back here if child app returns (usually
	;an init error).  The registers may be in a strange state here so be
	;careful....

ELSE	;ROM	---------------------------------------------------------

	lea     bx, exec_par_blk
	lea     dx, EXEC_PROGNAME
	xor     al, al
	dossvc	4bh

ENDIF	;ROM	---------------------------------------------------------

	jnc	ChildTerminationHandler

; If we get here, the EXEC failed for some reason!

	mov	bx,offset DXCODE:ER_REALMEM	;assume insufficient memory
	xchg	ax,bx
	cmp	bx,8				;is it really?
	jz	strt88
	mov	ax,offset DXCODE:ER_DXINIT	;no, use generic msg

strt88:
	mov     ExitCode,1              ;return NZ exit code

	mov     dx,cs                   ;pass msg ptr in DX:AX (ax already set)

	push	cs				;fake a far call so no fixup
	push	offset DXCODE:RealModeCleanUp	;  needed -- return to clean up
	jmp	near ptr DisplayErrorMsg


; -------------------------------------------------------
;   ChildTerminationHandler --  This routine receives control
;       when the child program running under the Dos Extender
;       terminates.  It will free all resources being used by
;       the child.  If we were not running TSR, then the Dos
;       Extender will complete cleaning up and terminate itself.
;
;   Input:  none
;   Output: none
;   Errors: none
;   Uses:

	assume  ds:NOTHING,es:NOTHING,ss:NOTHING
	public	ChildTerminationHandler

ChildTerminationHandler:

IFDEF	ROM
	GetRMDataSeg
	mov	ds,ax
	mov	es,ax
	mov	ss,ax
ELSE
	mov     ds,segDXData
	mov     es,segDXData
	mov	ss,segDXData			;make sure we know where the
ENDIF
	mov     sp,offset DGROUP:rgwStack       ;  stack is when we get here

	assume	ds:DGROUP,es:DGROUP

; Check if we are already in the middle of a termination sequence and
; bail out if so.  This will prevent us from hanging up in an infinite
; loop if we get a GP fault while we are quitting.

	cmp     fQuitting,0
	jz      @f
	jmp     chtm90
@@:
	mov     fQuitting,1

; Terminate the OEM layer

	call    TerminateOEM    ;current term's NetBIOS mapper & low net heap

; Make sure that no interrupt vectors still point to us.

	call    RestoreRMIntrVectors

; if this is a 80286 & 80287 configuration, we should reset the Co-Processor.

	cmp	[f286_287],0		;286 and 287 config ?
	jz	CTH_Not286And287	;no.

; reset the 80287 Co-Processor to make sure that it gets out of protected
; mode.

	xor	al,al			;need to out 0
	out	0F1H,al			;reset the coprocessor

CTH_Not286And287:

; If we're aborting due to a processor fault, do some extra clean-up on
; the mouse (just to be nice).  If this is a normal termination, we leave
; it up to the child to save/restore the mouse state.

	test    fFaultAbort,0FFh
	jz      normal_exit

; Check if the mouse driver callback function has been set, and
; reset the mouse driver if so.

	mov     ax,word ptr lpfnUserMouseHandler
	or      ax,word ptr lpfnUserMouseHandler+2
	jz      @F
	xor     ax,ax
	int     33h
@@:

; Check if the PS/2 Pointing Device Handler Address has been set and
; disable it if so.

	mov     ax,word ptr lpfnUserPointingHandler
	or      ax,word ptr lpfnUserPointingHandler+2
	jz      @f
	mov     ax,0C200h
	xor     bh,bh
	int     15h
@@:

; Hmmm, we have HP mouse code in dxhpbios.asm, but no clean up here...

normal_exit:

; Release the extended memory heap.

	call    ReleaseXmemHeap

; Release the space being used for the descriptor tables and
; the protected mode code segment.

if VCPI
	cmp     fVCPI,0         ;space not in himem area if under VCPI
	jz      @f
	call    FreeEmsHandle   ;under VCPI, we free EMS memory this way
	jmp     short chtm90
@@:
endif
;
; If we have allocated an extended memory block, then free it.
; If we have allocated the HMA, then free it.
;
	mov	dx,hmemDOSX
	or      dx,dx
	jz      @F
	xmssvc	0Dh
	xmssvc  0Ah
@@:
	cmp	fUsingHMA,1
	jne	@F
	xmssvc	2
@@:

; Clean up after real mode code (and possible real mode incomplete
; initialization) -- restore real mode interrupt vectors.

chtm90:
RealModeCleanUp:

; Disable A20 if it was left enabled (normally 1 on 386 systems, 0 on 286)

if VCPI
	cmp     fVCPI,0         ;don't diddle A20 if under VCPI
	jnz     A20Okay
endif
	mov     cx,A20EnableCount
	jcxz    A20Okay
@@:     xmssvc  6
	loop    @b
A20Okay:

; Restore the MSW EM bit (Emulate Math coprocessor) to its initial state

	inc     fEMbit          ;if fEMbit = FF, we never got far 'nuff to
	jz      @f              ;  change it
	dec     fEMbit

	smsw    ax
if      VCPI
	out1    <What to do about this? FreeEMSHandle may put us in real mode.>
endif   ; VCPI
	test    al,01h                  ;in V86 mode?
	jnz     @f                      ;  can't do the lmsw if so
	or      al,fEMbit
	lmsw    ax
@@:

; Make sure DOS knows that the DOS extender is the current process

	mov     bx,segPSP
	dossvc  50h

; Restore SmartDrv cache size if it was shrunk

	cmp     [SMRTDRVDelta.SD_I_W_GS_Size],0
	je      short NoSmartReset

	mov     dx,offset DGROUP:SMRTDRVName
	mov     ax,3D02h
	int     21h
	jc      short NoSmartReset

	mov     bx,ax
	mov     [SMRTDRVDelta.SD_I_W_FuncGS],SD_IOCTL_WR_Grow_Cache
	mov     dx,offset DGROUP:SMRTDRVDelta
	mov     cx,SIZE SD_IOCTL_WR_GrwShrk
	mov     ax,4403h
	int     21h

	mov     ax,3E00H
	int     21h

NoSmartReset:

; Reenable a friendly EMM driver if we disabled it at startup

if NOT VCPI
	call    EMMEnable
endif

; Restore real mode interrupt vectors

	push    ds

	lds     dx,PrevInt2FHandler     ;Int 2Fh handler
	assume  ds:NOTHING

	mov     ax,ds                   ;may not have gotten far enough to
	or      ax,dx                   ;  set interrupt vectors, so make
	jz      @f                      ;  sure before resotring.

	mov     ax,252Fh
	int     21h

IFNDEF	ROM
	test    fHPVectra,HP_CLASSIC
	jz      @f

	mov     ax,2569h
	lds     dx,PrevInt69Handler     ;HP Vectra A & A+ keyboard slime
	int	21h
ENDIF
@@:
	pop     ds
	assume	ds:DGROUP

IFDEF	ROM				;Do any ROM specific clean up
	call	ROMCleanUp
ENDIF

; We have cleaned up after ourselves, so now we can quit.

	mov     ax,WIN386_EXIT  ;use Win/386 exit Int 2Fh to tell any
	mov     dx,WIN386_DOSX  ;  interested parties that we are
	int     2Fh             ;  terminating

	mov     al,ExitCode     ;exit the extender with either the exit
	cmp     al,0FFH         ;  status from the child, or a status
	jnz     @f              ;  that we have forced
	dossvc  4Dh             ;get child exit status if we haven't forced it
@@:
	dossvc	4Ch		;say goodnight Gracy...


; -------------------------------------------------------
;  DisplayErrorMsg -- Display an error message on the screen.  We set the
;       video adapter to a text mode so the msg is visable (and gets rid
;       of any bizarre mode that others may have set (like WIN.COM)).
;
;  Note: This routine can be executed in real OR protected mode, so
;        don't do anything mode specific--keep is short and sweet.
;
;  Input:   AX - offset of msg to display
;           DX - segment of msg to display
;  Output:  None.
;  Uses:    AX, DX modified, all else preserved

	assume  ds:NOTHING, es:NOTHING
	public  DisplayErrorMsg

DisplayErrorMsg proc    far

	push    ds              ;save current DS
	push    ax              ;save msg offset

; Set a text mode (normally 3, but possibly 7)

	mov     ax,0003h        ;set video mode 3
	int     10h
	mov     ah,0Fh          ;get video mode
	int     10h
	cmp     al,03h          ;did we change to 3?
	jz      @f
	mov     ax,0007h        ;no, must be mode 7
	int     10h
@@:

; Display the msg

	mov     ds,dx
	pop     dx
	dossvc  9

	pop     ds

	ret

DisplayErrorMsg endp


DXCODE	ends

;****************************************************************

	end     start
