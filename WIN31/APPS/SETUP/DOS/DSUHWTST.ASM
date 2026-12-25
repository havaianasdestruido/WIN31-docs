;***************************************************************************
;*                                                                         *
;*	DSUHWTST.ASM  : All hardware detection code is in this module.     *
;*                      This includes Display, Keyboard, Mouse, System.    *
;*                      detection.                                         *
;*                                                                         *
;***************************************************************************

memM = 1        ;Medium Model
?WIN = 0        ;No windows prolog / epilog code (std epilog / prolog).
?PLM = 0        ;CPROC calling convention. NOT pascal

	include	cmacros.inc	;* must be version 2.09 or higher
        include hw_asm_c.inc    ;* Id values for machines, mice, ect.

SCREEN	SEGMENT AT 0B800H
SCREEN	ENDS

cPublic	MACRO	n,c,a
	cProc	n,<PUBLIC, c>,<a>
ENDM

; macros -- these are used in the keyboard detection code.

EnterCrit   MACRO
        pushf
        cli
ENDM

LeaveCrit   MACRO
        POPFF
ENDM

POPFF   MACRO
        local   a
        jmp     $+3
a       label   near
        iret
        push    cs
        call    a
ENDM

; Now define the needed equates.

TRUE	            equ 	-1
FALSE	            equ 	0
bIRET 	            equ	        0CFH    ; Hex value of IRET instruction

VDVolLen	    equ	        11
VDVolOffset	    equ	        0C2h

; equates for ports -- these are used in the keyboard detection module.

ack_port 	equ	20h	; 8259 acknowledge port
eoi	 	equ	20h	; 8259 end of interrupt

kb_data	    	equ	60h
kb_ctl	    	equ	61h
kb_status	equ	64h	; status port -- bit 1: ok to write

; Equates for 8514 register ports.

ERR_TERM        equ     92e8h   ; 8514 error term register.
SUBSYS_STAT     equ     42e8h   ; 8514 Subsystem status register.

; equates for possible banyan int vectors. -- needed to detect banyan VINES.

banyan_start_vect   equ         180h    ; Start location in vector table.
banyan_end_vect     equ         198h    ; End location in vector table.

; constants used by _get_ext

CMOS_PORT	equ	70H
CMOS_DATA	equ	71H
CMOS_REG_D2	equ	1AH
CMOS_EXT_STF	equ	1718H

HercVideoAdr    equ     0B000H
HercStatusPort	equ	03BAH		; Hercules status port
idmask_112	equ	00110000B	; ID mask for GB112
idcode_112	equ	00010000B	; ID code for GB112

idmask_222	equ	01110000B	; ID mask for GB222
idcode_222	equ	01010000B	; ID code for GB222

;=====================================

;****** VGA I/O port definitions

pMiscVGAIn      equ     3CCh        ; VGA read Misc. output
pStatColr       equ     3DAh        ; Status register
pStatMono       equ     3BAh
pAttrEGA        equ     3C0h        ; Attribute(palette) address/data
fVid_TLVGA      equ     0002h       ; Running on Tseng Labs VGA (more regs!)

pMiscEGA	equ	3C2h	    ; Miscellaneous output

pVGAEna 	equ	3C3h	    ; VGA enable register
fVGAEna 	equ	00000001b   ; Enable access to VGA

pDACWindx	equ	3C8h	    ; DAC Write index(R/W)
pDACRindx	equ	3C7h	    ; DAC Read index(RO)
pDACState	equ	pDACRindx   ; DAC state
pDACData	equ	3C9h	    ; DAC data(3 successive accesses)
pDACMask	equ	3CAh	    ; DAC mask

pMiscRead	equ	3CCh	    ; Port to read Misc output register
pFeatRead	equ	3CAh	    ; Port to read Feature output register

xC_CTMiscRead	equ	0Fh	    ; CHIPS Misc output read index
xC_CTFeatRead	equ	0Eh	    ; CHIPS Feat output read index
xC_CT400	equ	0F9h	    ; CHIPS 400 line reg index
xG_CTCtl	equ	0F7h	    ; CHIPS control reg index

;=================================

; constants used in mouse detection (CheckForMouseDriver and GetMouseID)
;
; None of the following values should be altered.  Their numeric values are
; used directly in the following routines.
;
bIRET                   equ   0cfh       ; hex value of IRET instruction

wMD_NOT_INSTALLED       equ   0          ; mouse driver not installed flag
                                         ; returned by CheckForMouseDriver
wMD_INSTALLED           equ   1          ; mouse driver installed flag
                                         ; returned by CheckForMouseDriver

wPS2_PD_MASK            equ   00000100b  ; pointing device mask for PS/2
                                         ; BIOS INT 11h return value in AL
;******* Test type equates *******

;                
; Machine detection:  Test ID equates (different tests must have different 
;                     ID's, all tests in CompTypeTable must be given one of 
;                     the following labels)
;

INT15_C0          equ   1
STR_CMP           equ   2
STR_CMP_386       equ   3
NEC_PS_TEST       equ   4
AST_TEST          equ   5

;
; Special equates
;
AST_STR_LEN    equ   12

EMM_GET_VER       EQU   2
EMM_DEV_NAME      EQU   "EMMXXXX0",0 ; Name for EMM driver IOCTL open.
EMM_DEV_NOEMS     EQU   '$'          ; M000: Replacement for first
                                     ;   char. of EMM_DEV_NAME when
                                     ;   "device=EMM386 NOEMS".

EMM386_SIG              EQU     "MICROSOFT"  ; M001: EMM386 Signature.
                                             ; M001: Offset from device base.
EMM386_SIG_OFFSET       EQU     (0ah + EMM_DEV_NAME_LEN - 1 + 2)


; Structure of the data returned on the IOCTL call to the EMM driver

EMM_STRUC   struc

    EMM_Version_Maj   db   ?   ; Internal revision number
    EMM_Version_Min   db   ?

EMM_STRUC   ends

Version    EQU (-((SIZE EMM_STRUC) - EMM_Version_Maj))
Function   EQU (-(SIZE EMM_STRUC))

externW <_psp>                           ;* Defined by the C compiler.
externB <_osmajor>                       ;* Defined by the C compiler.

externFP <IFSFUNC_Present>               ;* Function resides in net_pres.asm
externFP <GetMS_Net_ID> 		 ;* Function resides in net_pres.asm

sBegin DATA

CompaqSig       db   'OMPAQ'

AST_STRING      db   'AST RESEARCH'


;***************************************************************************
;
;                        TEST INSTRUCTION TABLE
;
; Table for Machine Detection. This table lists the tests to detect 
; problem (non-standard) machines. 
;
;***************************************************************************

; The tests need not be performed in the order of there ID's, the only
; restriction is that the DEFAULT_MACHINE ID be last in this list.

CompTypeTable     db  HP_PC
                  dw  dataOFFSET HP_Vectra_Test

                  db  ATT_PC
                  dw  dataOFFSET ATT_PC_Test

                  db  IBMPS2_70P
                  dw  dataOFFSET IBMPS2_70P_Test

                  db  IBMPS2_L40SX
                  dw  dataOFFSET IBMPS2_L40SX_Test

                  db  NEC_PROSPEED
                  dw  dataOFFSET NEC_Prospeed_Test
                  
                  db  ZENITH_386  
                  dw  dataOFFSET Zenith_386_Test  
                  
                  db  EVEREX_386_25
                  dw  dataOFFSET Everex_386_25_Test
                  
                  db  NCR_386SX   
                  dw  dataOFFSET NCR_386SX_Test
                  
                  db  NEC_PM_SX_PLUS
                  dw  dataOFFSET NEC_PM_SX_Plus_Test
                  
                  db  AST_386_486
                  dw  dataOFFSET AST_386_486_Test
                  
                  db  TOSHIBA_1200XE
                  dw  dataOFFSET Toshiba_1200XE_Test
                  
                  db  TOSHIBA_1600  
                  dw  dataOFFSET Toshiba_1600_Test
                  
                  db  TOSHIBA_5200  
                  dw  dataOFFSET Toshiba_5200_Test

                  db  ATT_NSX20
                  dw  dataOFFSET ATT_NSX20_Test

;
; Default Machine must be last since we do not test for it
;
                  db  DEFAULT_MACHINE



;****************************************************************************
;
;              Tests for Detecting Non-standard Machines
;
; Tests for detecting machines fall into 4 categories:
;
;     - INT15_C0: Get Model and sub-model bytes by doing an Int15 C0 call
;     - STR_CMP: Look for particular string in a given area of the BIOS
;     - STR_CMP_386: Look for particular string in a given area of the BIOS
;                    as well as detemining if machine is 386-based or higher
;     - Specific: A test specific to a given machine which doesn't fall
;                    into one of the above three categories.
;
;****************************************************************************

;****************************************************************************
;   Test for Hewlett Packard Vectra Computer.
;****************************************************************************

HP_Vectra_Test        db  STR_CMP
                      dw  000F8h
                      dw  0F000h         ; String is at F000:00F8
                      db  2              ; String is 2 characters long
                      db  'HP'

;****************************************************************************
;   Test for AT&T Personal Computer
;****************************************************************************

ATT_PC_Test           db  STR_CMP
                      dw  00050h         ; Offset 0050h
                      dw  0FC00h         ; String is at FC00:0050h
                      db  3              ; String is 3 characters long
                      db  'OLI'

;****************************************************************************
;   Test for IBM PS/2 Model P70 (portable)
;****************************************************************************

IBMPS2_70P_Test       db  INT15_C0
                      db  IBM_PS2_70      ; model byte.
                      db  IBM_PS2_70_SUBP ; sub-model byte.

;****************************************************************************
;   Test for IBM PS/2 Model P70 (portable)
;****************************************************************************

IBMPS2_L40SX_Test     db  INT15_C0
                      db  IBM_PS2_L40SX_M   ; model byte.
                      db  IBM_PS2_L40SX_SM  ; sub-model byte.

;****************************************************************************

;   Test for NEC Prospeed

;****************************************************************************

NEC_Prospeed_Test     db  STR_CMP
                      dw  0FFC0h
                      dw  0F000h
                      db  4
                      db  6,6,6,6
                  
;****************************************************************************
;   Test for all Zenith 386 Computers
;****************************************************************************

Zenith_386_Test       db  STR_CMP_386
                      dw  0800Ch         ; Offset 800Ch
                      dw  0F000h         ; String is at F000:800Ch
                      db  8              ; String is 8 characters long
                      db  'ZDS CORP'     ; String to check for

;****************************************************************************

;   Test for Everex Step 386/25          

;****************************************************************************

Everex_386_25_Test    db  STR_CMP_386
                      dw  0FF59h
                      dw  0F000h
                      db  10
                      db  '(C)1987AMI'
                  

;****************************************************************************

;   Test for NCR PC386SX (all versions?) 

;****************************************************************************

NCR_386SX_Test        db  STR_CMP_386
                      dw  0FFEAh
                      dw  0F000h
                      db  3
                      db  'NCR'

;****************************************************************************

;   Test for NEC Powermate SX Plus       

;****************************************************************************

NEC_PM_SX_Plus_Test   db  STR_CMP
                      dw  00000h
                      dw  0FFF4h
                      db  2     
                      db  4,2                   ; 04 and 02


;****************************************************************************

;   Test for ALL AST 386 and 486 machines

;****************************************************************************

AST_386_486_Test      db  AST_TEST              ; Specific
                  

;****************************************************************************

;   Test for Toshiba 1200XE

;****************************************************************************

TOSHIBA_1200XE_Test   db  STR_CMP
                      dw  00000h
                      dw  0FE00h
                      db  7     
                      db  'T1200XE'

                  
;****************************************************************************

;   Test for Toshiba 1600

;****************************************************************************

TOSHIBA_1600_Test     db  STR_CMP
                      dw  00000h
                      dw  0FE00h
                      db  5     
                      db  'T1600'

                  
;****************************************************************************

;   Test for Toshiba 5200

;****************************************************************************

TOSHIBA_5200_Test     db  STR_CMP
                      dw  00000h
                      dw  0FE00h
                      db  5     
                      db  'T5200'


;*********************************d;   Test for AT&T NSX/20 ( Safari ) Notebook Computer
;******************************************************************************

ATT_NSX20_Test        db  StringCompare
                      dw  0FF40h         ; Offset 0FF40h
                      dw  0F000h         ; String is at F000:FF40h
                      db  7              ; String is 7 characters long
                      db  'AT&TNSX'
                      dw  0FFD5h         ; Offset 0FFD5h
                      dw  0F000h         ; String is at F000:FF40h
                      db  2              ; String is 2 characters long
                      db  36h
                      db  74h
                      db  EndTest

                  
;****************************************************************************
;
; End of machine test tables.
;
;****************************************************************************

StaticW  pInt67Vector,       67h*4
StaticD  HMMEntryPt,       0
StaticB  vint,            'BANV'            ; used by banyan net detect code.

DeviceName   db   EMM_DEV_NAME   ; Name for EMM IOCTL opens.
EMM_DEV_NAME_LEN EQU    ($-DeviceName)  ; M001: Length of DeviceName string.

EMM386Sig       db      EMM386_SIG   ; M001: Signature for EMM386 device.
EMM386_SIG_LEN  EQU     ($-EMM386Sig)    ; M001: Signature length.

sEnd    DATA

;****************************************************************************
;
;   Macro to cause a delay in between I/O accesses to the same device.
;
;----------------------------------------------------------------------------

IO_Delay    macro
       jmp       $+2
       jmp       $+2
       endm

sBegin  CODE
        assumes CS,CODE
        assumes DS,DATA
        assumes SS,DATA

;****************************************************************************
;   fnGetProcessor - return type of processor (386 vs. 8088/86/286).
;       This routine relies on Intel-approved code that takes advantage
;       of the documented behavior of the high nibble of the flag word
;       in the REAL MODE of the various processors.  The MSB (bit 15)
;       is always a one on the 8086 and 8088 and a zero on the 286 and
;       386.  Bit 14 (NT flag) and bits 13/12 (IOPL bit field) are
;       always zero on the 286, but can be set on the 386.
;
;       For future compatibility of this test, it is strongly recommended
;       that this specific instruction sequence be used.  The exit codes
;       can of course be changed to fit a particular need.
;
;       CALLABLE FROM REAL MODE ONLY - near ROUTINE
;
;       this routine was stolen from EMM/386 source code
;
;   ENTRY:  (none)
;   EXIT:   ax = 386H if 386
;           ax = 0 otherwise
;   USED:   none
;   STACK:  6 bytes
;----------------------------------------------------------------------------
cPublic fnGetProcessor <FAR,PUBLIC>,<ES,DS>
cBegin  fnGetProcessor

       pushf                           ; save entry flags

       xor       ax,ax                 ; 0000 into AX
       push      ax
       popf                            ; try to put that in the flags
       pushf
       pop       ax                    ; look at what really went into flags
       test      ax,08000h             ; Q: was high bit set ?
       jnz       short x_86            ;   Y: 8086/8088
       mov       ax,07000h             ;   N: try to set the NT/IOPL bits
       push      ax
       popf                            ;      ... in the flags
       sti                             ; (for VDMM/IOPL0)
       pushf
       pop       ax                    ; look at actual flags
       test      ax,07000h             ; Q: any high bits set ?
       jz        short x_286           ;   N: 80286
       mov       ax,0386H
       jmp       short GPLeave

x_286:
       mov       ax,0286h              ; Return 286 processor type.
       jmp       short GPLeave

x_86:
       mov       ax,086h               ; Return 86h for 8088/8086 CPU type.

GPLeave:
       popf                            ; restore flags

cEnd fnGetProcessor

;****************************************************************************
; This function determines whether we are running from within an OS/2
; DOS box.  
; 
; Returns TRUE if running from a DOS box, FALSE otherwise
;
; OS/2 Dos Box return AL = 0Ah from int 21/3000
;
;****************************************************************************
cPublic IsOSWhoDosBox <FAR,PUBLIC>
cBegin  IsOSWhoDosBox

      mov       ax,3000h
      int       21h
      cmp       al,0ah
      je        YES_OS2
      mov       ax,0h

YES_OS2:

cEnd IsOSWhoDosBox


;****************************************************************************
; Determine the display adapter type
; Returns in AX:
;
;        MCGA
;        EGAHIRES_MONO
;        EGA_COLOR
;        VGA_MONO
;        VGA
;        COMPAQ_AGB
;        HPMULTIMODE
;        COMPAQ_PLASMA
;        HERC_HIRES_MONO
;        CGA
;        ATT_VDC400_MONO
;
;        0 - FALSE, Unknown display type.
;
; See ID.INC for the equate statements for the returned video type.
;
;---------------------------------------------------------------------------
cPublic VideoAdapter <FAR>, <ES, DS>
        localW  locvar1
cBegin  VideoAdapter

         MOV       locvar1, FALSE      ; initialize local

         MOV       AX, 1A00h           ; read display combination code
         INT       10h
         CMP       AL, 1Ah             ; function supported ?
         JE        continue
         JMP       Step2               ; No, Try other tests.

; BL contains active display code. I have however, seen that on some vga
; cards this call will return the active display in BH. For this reason I
; am checking BL for zero, if I find that BL is zero
; I will place BH into BL and assume that the only display attached to the
; system is the active display.

continue:
         or        bl,bl               ; Do we have an active display ?
         jnz       Normal_combo_code   ; Yes, then continue on normaly.
         mov       bl,bh               ; No,  then move bh to bl.
         or        bl,bl
         jz        no_type_returned

Normal_combo_code:
         CMP       BL, 02h             ; CGA ?
         JE        YesCGA

         CMP       BL, 04h             ; EGA color ?
         JE        YesEGAcolor

         CMP       BL, 05h             ; EGA monochrome ?
         JE        YesEGAmono

         CMP       BL, 07h             ; VGA mono ?
         JE        YesVGA_MONO

         CMP       BL, 08h             ; VGA color ?
         JE        YesVGA

         CMP       BL, 0Bh             ; MCGA BW ?
         JE        YesMCGA

         CMP       BL, 0Ch             ; MCGA color ?
         JE        YesMCGA

; If we come here, we have some unknown value in BL.
         MOV       locvar1,FALSE
         JMP       VideoDone
         ;
         ; We end up here if the int10h/1Ah call succeded but returned
         ; BX == 0. The Compaq AGB will act this was so now let's check
         ; to see if one of these exist in VGA pass through configuration
         ;
no_type_returned:                
         cCall     fnCompaq_AGB   ; Check for Compaq Advanced Graphics Board.
         jnc       YesCompaqAGB
         mov       locvar1,FALSE
         jmp       VideoDone

;==========================================================================

YesMCGA:
         MOV       locvar1, MCGA
         JMP       VideoDone

YesEGAmono:
         MOV       locvar1, EGAHIRES_MONO
         JMP       VideoDone

YesEGAcolor:
         MOV       locvar1, EGA_COLOR
         JMP       VideoDone

YesVGA_Mono:
         MOV       locvar1, VGA_MONO
         JMP       VideoDone

YesVGA:
         MOV       locvar1, VGA
         JMP       VideoDone

YesCompaqAGB:
         mov       locvar1, COMPAQ_AGB
         jmp       VideoDone

YesMultiMode:
         mov       locvar1, HPMULTIMODE
         jmp       VideoDone

YesIDC:
         mov       locvar1, COMPAQ_PLASMA
         jmp       VideoDone

YesHerc:
         mov       locvar1, HERC_HIRES_MONO
         jmp       VideoDone

YesCGA:
         MOV       locvar1, IBMCGA
         JMP       VideoDone

YesATT_CGA:
         mov       locvar1, ATT_VDC400_MONO
         JMP       VideoDone

;==========================================================================

Step2:
         MOV       AH, 12h
         MOV       BL, 10h             ; Get EGA info
         INT       10h
         CMP       BL, 10h
         JE        EGAabsent           ; No EGA

         CMP       BH, 00h             ; EGA color ?
         JE        YesEGAcolor

         CMP       BH, 01h             ; EGA mono ?
         JE        YesEGAmono

; Error : invalid value in BH

         MOV       locvar1, FALSE      ; indicate error in IBM algo
         JMP       short VideoDone

EGAabsent:

; Determine if user has a CGA
; MCGA might pass this test too
; CGA memory starts at B8000h and it has 4K memory.
; Hence, memory locations 07FFEh and 03FFEh are the same if it is a CGA.
; Write 1234H at 07FFEh. Write 5678h at 03FFEh.
; Now if 07FFEh is overwritten
; with 5678 it is a CGA.

; Check for HP Multimode

         mov       dx, 03DFH           ; Read ID port
         pushf                         ; must set the BUS to other than
         cli                           ; 41H since the prefetch queue may
         even                          ; cause the BUS to be in this state.
         nop                           ; If i/o port 3DFH does not exist as
         in        al, DX              ; the case on some video cards, this
         nop                           ; read will return what ever is on the
         nop                           ; bus at the time.  The nops cause a
         nop                           ; 90H to be on the bus.  There are 8
         nop                           ; since that is the size of the 80286
         nop                           ; prefetch queue.
         nop
         nop
         nop
         popf
         cmp       AL, 041H
         je        YesMultiMode

; Now, check IDC

         mov       dx, 017C6h          ; IDC Environment Register Port
         xor       al, al
         in        al, dx              ; Read Register
         cmp       al, 11100110b       ; Q: IDC signature?
         jz        YesIDC              ;   Y: It is an IDC

; Now, test for a Herc card.

         cCall     Herc                ; Let's see if we have a HERC ?
         or        ax,ax
         jnz       YesHerc
         
; Test specificaly for ATT_VDC400_MONO type cga display.

         MOV       AX, SCREEN
         MOV       ES, AX
         ASSUME    ES:SCREEN
         mov       ax, ES:0000h
         push      ax
         mov       ax, ES:4000h
         push      ax
         not       ax
         mov       ES:4000h, ax
         cmp       ax, ES:4000h        ; Q: Memory exist at BC000?
         jne       CGA_Only            ;   N: It must be normal CGA
         cmp       ax, ES:0000h        ; Q: Wrap to B8000?
         jne       ATTCGA              ;   N: Must be ATT card
         not       ax
         mov       ES:4000h, ax
         cmp       ax, ES:4000h        ; Q: Wrap to B8000?
         jz        CGA_Only            ;   Y: must be CGA card

ATTCGA:
         pop       ax                  ; Clean up stack.
         pop       ax
         jmp       YesATT_CGA
;
; Next, lets check for the HP_MULTIMODE display.
;

CGA_Only:
         pop       ax                  ; First, clean up the stack.
         mov       ES:0000h, ax
         pop       ax
         mov       ES:4000h, ax
         jmp       YesCGA

VideoDone:
         MOV       AX, locvar1

cEnd VideoAdapter

;****************************************************************************
;
; BOOL Compaq_AGB(void);
;
; Function determines if the video system is a Compaq Advanced Graphics Board
; operating if pass through configuration in conjunction with a VGA card.
;
; ENTRY: None.
;
; EXIT: Returns Carry set if Compaq AGB is NOT found.
;       Returns Carry clear if Compaq AGB in present and operating in
;       pass-through mode.
;
;****************************************************************************

cPublic fnCompaq_AGB <NEAR>, <dx>
        LocalB RegSave
cBegin  fnCompaq_AGB

        mov  dx,298h            ; Port address for host CPU status reg.
        in   al,dx              ; Read register.
        mov  RegSave,al         ; Save value from reg.
        and  al,00000011b       ; Strip all but bit 0 and 1.
        or   al,al              ; Bits 0 and 1 should be 0.
        jnz  no_CompaqAGB
        mov  dx,299h            ; Ok, next look at host CPU status 2 reg.
        in   al,dx
        and  al,00000001b       ; Strip all but bit 0.
        or   al,al
        jnz  no_CompaqAGB       ; bit zero should be 0.
        mov  dx,298h
        in   al,dx
        cmp  al,RegSave         ; One final check.
        jne  no_CompaqAGB
        clc
        jmp  short AGB_done

no_CompaqAGB:
        stc

AGB_done:


cEnd    fnCompaq_AGB

;****************************************************************************
; Determine the amount of EGA memory.
; Call this only if you have an EGA
; Returns -1 on failure.
; on success, returns 0,1,2 or 3 for 64K, 128K, 192K and 256K memory
;----------------------------------------------------------------------------

cPublic EGAmemory <FAR>,<ES,DS>
        localW locvar1
cBegin  EGAmemory

       MOV       locvar1, FAILED       ; initialise local

       MOV       AH, 12h               ; Get EGA info
       MOV       BL, 10h
       INT       10h
       CMP       BL, 10h
       JE        EGAmem_Done

       MOV       AL, BL
       CBW
       MOV       locvar1, AX

EGAmem_Done:

       MOV       AX, locvar1


cEnd EGAmemory

;***************************************************************************
; Returns true if we have a Chips and Technologies 441 VGA.
; Before calling this routine confirm we have a VGA from VideoAdapter()
; This routine should be used only to distinguish IBM VGA from C&T VGA.
;
; returns in AX 
;      - TRUE if C & T VGA is present.
;      - FALSE otherwise
;----------------------------------------------------------------------------

cPublic ChipTechVGA <FAR>,<DS,ES>
        localW locvar1
cBegin  ChipTechVGA
       
       MOV       locvar1, FALSE              ; initiliase local var

    mov     dx,pMiscRead
    in           al,dx
    push    ax
    mov     dl,0D4h
    mov     al,017h
    out     dx,al
    inc     dx
    in           al,dx
    or           al,10h
    out     dx,al
    dec     dx
    mov     al,0f9h
    out     dx,al
    inc     dx
    in           al,dx
    and     al,07fh
    out     dx,al
    dec     dx
    mov     al,xC_CTMiscRead
    out     dx,al
    inc     dx
    in           al,dx
    push    ax
    mov     dx,pMiscEGA
    mov     al,0A5h
    out     dx,al
    mov     dl,0D4h
    mov     al,xC_CTMiscRead
    out     dx,al
    inc     dx
    in           al,dx
    cmp     al, 0A5h
    mov     dx,pMiscEGA
    jne     VDD_ibm_vga
    mov     al,055h
    out     dx,al
    mov     dl,0D4h
    mov     al,xC_CTMiscRead
    out     dx,al
    inc     dx
    in           al,dx
    mov     dx,pMiscEGA
    cmp     al,055h
    jne     VDD_ibm_vga
    pop     ax
    out     dx, al
    add     sp,2
    cmp     ax,ax
    mov     locvar1, TRUE
    jmp     short CTVGAdone

VDD_ibm_vga:
    add     sp,2
    pop     ax
    out     dx, al
    cmp     ax,ax
    clc
CTVGAdone:

       MOV       AX, locvar1
       
cEnd ChipTechVGA


;****************************************************************************
;
; BOOL IsTsengLabsVGA(void);
;
; function will detect Tseng Labs VGA card. This is necessary because if
; the Chips & Technologies detection code is executed on the Tseng Labs VGA
; card it's game over man !! Hang city !
;
; ENTRY: None.
;
; EXIT:  BOOL - as to presence of the Tseng Labs card. TRUE  = Present
;                                                      FALSE = Not Present
;
; Detection works on the principal that the Attribute Controller Reg 16h is
; known to exist only on Tseng Labs VGA
;
; MW, MC
;
;****************************************************************************

cPublic  IsTsengLabsVGA <FAR>, <SI,DX>
         localW locvar1                     ; Used for return value.
cBegin   IsTsengLabsVGA

        mov     locvar1,FALSE               ; Initialize return value.
	mov	dx,pMiscVGAIn
	in	al,dx
	test	al,1
	mov	dl,(pStatColr AND 0FFh)
	jnz	short VSI_Colr
	mov	dl,(pStatMono AND 0FFh)
VSI_Colr:
	push	dx
	in	al,dx
	IO_Delay
	mov	dl,(pAttrEGA AND 0FFh)
	in	al,dx
	push	ax
	IO_Delay
	mov	al,16h+20h		    ; Select 16h (leave video on)
	out	dx,al
	IO_Delay
	inc	dx
	in	al,dx
	IO_Delay
	dec	dx
	mov	ah,al			    ; Save current reg 16h in AH
	xor	al,10h			    ; Complement bit 4
	out	dx,al			    ; Write it out
	IO_Delay
        mov     si,sp
        mov	dx,[si]
	in	al,dx
	mov	dx,pAttrEGA
	mov	al,16h+20h		    ; Select 16h (leave video on)
	out	dx,al
	IO_Delay
	inc	dx
	in	al,dx
	IO_Delay
	dec	dx
	xor	al,10h
	cmp	al,ah			    ; Q: Is value same as written?
	jnz	SHORT Not_TLVGA
        mov     locvar1,TRUE                ; Indicate TsengLabs card found.
Not_TLVGA:
	mov	al,ah
	out	dx,al
	IO_Delay
	pop	dx
	in	al,dx
	IO_Delay
	mov	dl,(pAttrEGA AND 0FFh)
	pop	ax
	out	dx,al
        mov     ax,locvar1                  ; Return value.

cEnd    IsTsengLabsVGA


;***************************************************************************
;
; This function detects the presence of an 8514 display card.
;
;The way we do this is to first write to the Error Term Register and then
;make sure we can read back the value we wrote. Next I read in the value of
;the subsystem status register and check bit 7 to determine if the 8 plane
;memory configuration is present. Only if both these conditions are
;satisfied will we install the 8524 display driver.
;
;Entry:
;       None.
;Exit:
;
; Function will return TRUE or FALSE as to whether or not the 8514
; display card is present and contains the proper memory configuration.
;
;---------------------------------------------------------------------------

cPublic  detect8514 <FAR>, <ES, DS>
cBegin   detect8514

         mov  dx, ERR_TERM        ; load DX with port address (error term port).
         mov  ax, 5555h           ; load AX with value to write to port.
         out  dx, ax              ; Write the data.
         IO_Delay
         IO_Delay
         in   ax, dx              ; Now read the data back in.
         cmp  ax, 5555h           ; Q: is 8524 present ?
         jne  Not_8514            ;   N: indicate 8514 not present.
                                  ;   Y: 8514 is present, now check monitor.
         ;
         ; Now we need to determine what type of monitor is attached to the
         ; 8514 card. To do this we check ID bits 6,5,4 of the subsystem
         ; status register. Depending on the Monitor attached we return:
         ;
         ; There are 4 valid monitor types:
         ; 
         ; bits 6-4       Type
         ;
         ;   001          Ascot (mono)
         ;   010          Henley (color)
         ;   011          Invalid (color) This is supposedly valid in spite
         ;                of what the spec says.
         ;   101          Surrey (mono)
         ;   110          Conestoga/Crown (color)
         ;
         mov  dx,SUBSYS_STAT      ; Now, we have the adapter. Check monitor.
         in   ax,dx               ; Get word from SUBSYS_STAT
         and  ax,0070h            ; Mask out bits 6-4
         cmp  ax,0020h            ; Is it Henley type? 
         je   Disp_8514           ; Yes, then it is an 8514 type
         cmp  ax,0060h            ; Is it Conestoga/Crowwn type?
         je   Disp_8514           ; Yes, then it is an 8514 type
         cmp  ax,0030h            ; Is it Korys' machine
         je   Disp_8514           ; Yes, then it is an 8514 type
         cmp  ax,0010h            ; Is it Ascot type?
         je   Disp_8503           ; Yes, then it is a VGA Mono type
         cmp  ax,0050h            ; Is it Surrey type?
         je   Disp_8503           ; Yes, then it is a VGA Mono type
         ;
         mov  ax,VGA              ; If none of the above, then it
         jmp  short fn8514Done    ;  is just a standard VGA

Disp_8503:
         mov  ax,VGA_MONO
         jmp  short fn8514Done
         
Disp_8514:
         mov  ax,GAD_8514
         jmp  short fn8514Done

Not_8514:
         mov  ax,FALSE
         
fn8514Done:

cEnd     detect8514


;***************************************************************************
;
; This function detects the presence of the Video 7 VGA card.
;
; ENTRY: None
;
; EXIT: Returns booleen value as to the presence of a Video 7 VGA display
;       card.
;
;***************************************************************************

cPublic V7VGA <FAR>,<ES,DS,DI>
        localW locvar1
cBegin  V7VGA

        mov locvar1,FALSE       ; Initialize local variable.
        mov ax,6f00h            ; Prepare for V7 extended BIOS call.
        xor bx,bx               ; Zero out BX.
        int 10h                 ; Call Bios.
        cmp bx,'V7'             ; Compare return value.
        jne No_Vid7             ; If BX != 'V7' then video 7 card not pres.

;
; Now, make sure we have enough memory on the card.
;
        mov  ah,6fh             ; int 10/6fh = Get video memory config.
        mov  al,7               ; subfunction 7. return memory amount.
        xor  cx,cx              ; Clear out CX.
        int  10h                ; call video services.
        and  ah,7fh             ; Strip bit 7.
        cmp  ah,2               ; does card have enough memory ?
        jb   No_Vid7
        or   cx,cx              ; Is CX == 0 ?
        jnz  No_Vid7
        mov  locvar1,TRUE       ; Set return value to true.

No_Vid7:
        mov ax,locvar1          ; move return value to AX for return to C.

cEnd    V7VGA

;****************************************************************************
; Check for a Hercules. We are checking for a Herc102, 112, 222.
; This is the best possible test since the Hercules does not have any 
; standard detection mechanism built into it.
; Taken from WORD code.
; Returns in AX
;       0 - if it is not a Hercules.
;       1 - Herc 112
;       2 - Herc 222
;       3 - Herc 102
;----------------------------------------------------------------------------

cPublic Herc <NEAR>,<ES,DS>
        localW locvar1
cBegin  Herc

       MOV       locvar1, FALSE              ; initiliase local var

; First check availability of video memory
; We read one byte from Hercules video segment (b000:0000)
; Increment it by one and write back
; Than compare contents of video memory with saved previous value
; If it is the same - video memory is not available ==> not Hercules

       mov       ax,HercVideoAdr
       mov       es,ax                    ; Load address of video memory
       mov       di,0
       mov       ah,es:[di]               ; Load one byte from video memory
       mov       al,ah                    ; Save it
       inc       ah                       ; Create a different value
       mov       es:[di],ah               ; Save it back in video memory
       mov       ah,es:[di]               ; Read it again
       mov       es:[di],al               ; Now restore video memory with it original value
       cmp       ah,al                    ; Compare if content was not changed
       je        HercDone                 ; Did not change - not Hercules


       MOV       DX, HercStatusPort        ; Herc status port is 03BAh
       XOR       BX, BX                     ; Start with no 112 or 222 successes.
       MOV       CX, 100                     ; Get a majority of 100 tries
       
Check:

       IN       AL, DX
       AND       AL, idmask_222              ; strip to just the 222 bits
       CMP       AL, idcode_222              ; check for GB222 code
       JNE       Check_112              ; No, Skip to test for 112
       INC        BH                     ; Count another 222 success

Check_112:
       
       AND       AL, idmask_112              ; strip further to just the 112 bits
       CMP       AL, idcode_112              ; check for the GB112 id code
       JNE       CheckAgain              ; No skip
       INC        BL                     ; Count another 112 success

CheckAgain:
       
       LOOP       Check                     ; Loop back and check again

; 100 tries are over.
       CMP       BL, 50                     ; Did we get a majority of 112 hits ?
       JBE       CheckGB102              ; If not check for a Herc GB102
       
; every time we get a 222 hit we get a 112 hit too.
; Hence it can be either a 112 or a 222 at this stage.
       MOV       locvar1, 1              ; indicate it is a 112, this may be 
                                   ; over written later
       CMP       BH, 50                     ; Did we get a majority for the 222 ?
       JBE       HercDone              ; it is a Herc 112 only.
       MOV       locvar1, 2              ; It is a Herc 222, overwrite locvar1.
       JMP       short HercDone
       
CheckGB102:

; Bit 7 at port HercStatusPort changes pretty often on a Hercules. Check to see
; if it flips.

       MOV       DX, HercStatusPort              
       MOV       CX, 0FFFh              ; # of times we read from port 03BA
       IN       AL, DX
       MOV       BL, AL

ReadAgain:

       IN       AL, DX                     ; Get current value of port 03BA
       XOR       AL, BL                     ; XOR to see if it changes
       OR       AL, AL                     ; Did it ?
       JS       Yes102                     ; Yes it is a Hercules
       LOOP       ReadAgain              ; No, try again

       JMP       short HercDone
Yes102:
       MOV       locvar1, 3              ; indicate it is a Herc GB102

HercDone:

       MOV       AX, locvar1
       
cEnd    Herc

;***************************************************************************
; very similar to IBM AT Technical Reference BIOS listing
; determine total extended memory by looking at the CMOS RAM.
;---------------------------------------------------------------------------

CMOS_POPF       PROC NEAR
       IRET
CMOS_POPF       ENDP

CMOS_READ       PROC NEAR
       PUSHF
       ROL      AL, 1
       STC
       RCR      AL, 1
       CLI
       OUT      CMOS_PORT, AL
       NOP

       IN       AL, CMOS_DATA
       PUSH     AX
       MOV      AL, CMOS_REG_D2
       RCR      AL, 1
       OUT      CMOS_PORT, AL
       POP      AX
       PUSH     CS
       CALL     CMOS_POPF
       RET

CMOS_READ       ENDP

;***************************************************************************
; Get extended memory amount.
;---------------------------------------------------------------------------

cPublic get_ext <NEAR>,<ES,DS>
cBegin  get_ext

       MOV       AX, CMOS_EXT_STF
       CALL       CMOS_READ
       XCHG       AL, AH
       CALL       CMOS_READ
  
cEnd    get_ext


;***************************************************************************
; returns 1 in AX if HIMEM.SYS is already installed, 0 otherwise.
;---------------------------------------------------------------------------

;cPublic IsHimemDrvPresent <NEAR>,<ES,DS>
;cBegin  IsHimemDrvPresent

;       mov       ax, 4300h
;       int       2fh
;       or        al, al               ; Is INT 2f hooked ?
;       jz        NoHimem       

;       xor       bx, bx
;       mov       ax, 4310h
;       int       2fh
;       or        bx, bx              ; bx guaranteed non-zero if HIMEM is already
                                ; installed.
;       jz        NoHimem

;       mov       ax, 1
;       jmp       short NoHimemDone

;NoHimem:
;       xor       ax, ax

;NoHimemDone:

;_IsHimemDrvPresent ENDP

;****************************************************************************
; Call this routine only if HIMEM.SYS is known to be installed. 
; returns TRUE in AX if HMM Area is present, FALSE otherwise.
;----------------------------------------------------------------------------

;cPublic  HMAreaPresent <NEAR>,<ES,DS,SI,DI,SS>
;cBegin   HMAreaPresent

;       assumes ds,DATA
       
;       mov       ax, ds
;       mov       ds, ax

;       mov       ax, 4310h
;       int       2fh
;       mov       word ptr [HMMEntryPt], bx
;       mov       word ptr [HMMEntryPt+2], es


;       mov       ax, 0
;       call      [HMMEntryPt]
       
;       mov       ax, dx
       
;cEnd HMAreaPresent

;***************************************************************************
; HMM Area Allocated to somebody ?
; returns TRUE in AX if it is, FALSE otherwise.
;---------------------------------------------------------------------------

;cPublic HMAAllocated <NEAR>,<ES,DS,SI,DI,SS>
;cBegin  HMAAllocated

;       assumes ds,DATA
       
;       mov       ax, ds
;       mov       ds, ax

;       mov       ax, 4310h
;       int       2fh
;       mov       word ptr [HMMEntryPt], bx
;       mov       word ptr [HMMEntryPt+2], es


       ; Request HMM area.

;       mov       ah, 1
;       mov       al, 63

;       call      [HMMEntryPt]

;       or        ax, ax
;       jnz       HMAARelExit       ; Yes: Not Allocated to anyone.
                            ;      Release it and exit.
;       mov       ax, 1
;       jmp       short HMAAExit

;HMAARelExit:
;       mov       ah, 2
;       call      [HMMEntryPt]

;       mov       ax, 0

;HMAAExit:       

;cEnd    HMAAllocated

;******************************************************************************
;
;   PROCEDURE NAME:
;     GetMachineID
;
;   DESCRIPTION:
;     This procedure is used to identify machines prior to the 
;     installation of the Windows Software.
;
;   ENTRY:
;       None.
;
;   EXIT:
;       AX = Category ID
;
;   USES:
;       CX, DX, Flags, BH, AH
;
;******************************************************************************

cPublic GetMachineID <FAR>,<ES,DS,SI,DI>
cBegin
      ;
      ; First, load offset of test table.
      ;
      mov       si,dataOFFSET CompTypeTable 

ID_Loop:
      mov       al,[si]             ; AL = Current ID we're testing for
      
      push      ax                  ; save the ID in case of match.
      inc       si                  ; [SI] = Offset of test table
      push      si                  ; Save SI for next ID

      cmp       al,DEFAULT_MACHINE  ; If this compares, then we have tested
      jne       Cont                ;   for all problem machines: use default
      jmp       EndDetect

Cont:
      mov       si,[si]             ; [SI] = Test instruction table
      mov       ah,[si]             ; AH = Test type
      inc       si                  ; SI points to 1st param of test

Test1:                              ; Machine ID instruction test
      cmp       ah,INT15_C0
      jne       short Test2

      mov       ah,0c0h             ; Here we need to test model bytes.
      int       15h                 ; Use int 15h to retrieve pointer.
      inc       bx                  ; increment ponter to model bytes.
      inc       bx
      mov       ah,[si]             ; model byte from table.
      cmp       ah,es:[bx]          ; Q:   Does model byte match ?
      jz        short Cont2         ;   N: No, Not this type of machine.
      jmp       short NotThisID
Cont2:
      inc       si                  ;   Y: Compare sub-model byte.
      inc       bx                  ; increment table and model byte ponters
      mov       ah,[si]
      cmp       ah,es:[bx]          ; Q:   Does sub-model byte match ?
      jnz       short NotThisID     ;   N: No, not this type of machine.

      jmp       short EndDetect           ; Sucess

Test2:                              ; Compare strings instruction test
      cmp       ah,STR_CMP
      jne       short Test3

      mov       di,[si]             ; DI = Offset of string
      inc       si
      inc       si
      mov       dx,[si]
      mov       es,dx               ; ES = Segment of string
      inc       si
      inc       si
      xor       ch,ch
      mov       cl,[si]             ; CX = # characters to compare
      inc       si                  ; [SI] = 1st char of string

      cld                           ; Be sure to auto-increment
      repe cmpsb                    ; Q: Do strings match
      jne       short NotThisID
      jmp       short EndDetect           ;   Sucess

Test3:
      cmp       ah,STR_CMP_386
      jne       short Test4

      mov       di,[si]             ; DI = Offset of string
      inc       si
      inc       si
      mov       dx,[si]
      mov       es,dx               ; ES = Segment of string
      inc       si
      inc       si
      xor       ch,ch
      mov       cl,[si]             ; CX = # characters to compare
      inc       si                  ; [SI] = 1st char of string

      cld                           ; Be sure to auto-increment
      repe cmpsb                    ; Q: Do strings match
      jne       short NotThisID
      ;
      ; BIOS string is a match, is it 386 or higher
      ;
      cCall     fnGetProcessor
      cmp       ax,386h
      jb        NotThisID
      jmp       short EndDetect          ;   Sucess

Test4:
      cmp       ah,AST_TEST
      jne       short InvalidID     ; This can't happen
      ;
      mov       ah,0c0h             ; Use int 15h to retrieve pointer
      int       15h                 ; to System Environment Table
      ;
      ; Pointer is in ES:BX
      ;
      mov       ax,bx               ; Point to where 'AST RESEARCH'
      add       ax,15h              ;   would be on an AST machine
      mov       di,ax               ;   ES:DI = ES:BX+15h
      ;
      ; DS:SI is string to compare with
      ;
      mov       si,dataOFFSET AST_STRING

      mov       cx,AST_STR_LEN      ; CX = # characters to compare

      cld                           ; Be sure to auto-increment
      repe cmpsb                    ; Q: Do strings match
      jne       short NotThisID
      ;
      ; Machine is AST, is it 386 or higher
      ;
      cCall     fnGetProcessor
      cmp       ax,386h
      jb        short NotThisID
      jmp       short EndDetect     ;   Sucess

InvalidID:
      ; This can't happen if CompTypeTable is terminated with DEFAULT_MACHINE
;
; This section goes through the Machine IDs one at a time, if no ID is
; found, the last ID (DEFAULT_MACHINE) will be chosen as correct without
; testing.
;
NotThisID:
      pop       si                  ; Restore pointer to ID table
      pop       ax                  ; remove previous ID from stack
      inc       si                  ; Increment to next ID
      inc       si
      jmp       ID_Loop             ; And test for that ID


EndDetect:
      pop       si                  ; Finished tests for current category so
      pop       ax                  ; return current category ID in AL
      xor     ah,ah                 ; Clear out high word of AX since
                                    ; I'm calling from C.

cEnd    GetMachineID

;*************************************************************************
; returns model byte in ah and sub model byte in al.
;-------------------------------------------------------------------------

cProc GetModelBytes,<FAR,PUBLIC>,<ES,DS,SI,DI>
cBegin

       mov       ah,0c0h
       int       15h
       inc       bx
       inc       bx
       mov       ah,es:[bx]
       inc       bx
       mov       al,es:[bx]

cEnd GetModelBytes


;**************************************************************************
;
; IsHP_EX_Bios()
;
; This procedure will determine if HP Extended BIOS support is present.
;
;**************************************************************************
cProc IsHP_EX_Bios,<FAR,PUBLIC>
cBegin
      mov       ax,6F00h            ; Inquire
      mov       bx,0FFFFh           ; Set BX to something other than 'HP'
      int       16h
      cmp       bx,4850h            ; if returns 'HP', EX-BIOS is present
      jne       EXB_No
      mov       ax,1
      jmp short EXB_LEave

EXB_No:
      mov       ax,0

EXB_Leave:

cEnd IsHP_EX_Bios


;***************************************************************************
; Does an INT 15, function 88
; returns in AX,
;              -1 if call was invalid
;              extended memory in K if call was valid
;---------------------------------------------------------------------------

;cPublic CallINT15 <NEAR>,<ES,DS,SI,DI,SS>
;cBegin
;       clc 
;       mov       ah, 88h
;       int       15h
;       jnc       CICarryNotSet
       
; INT 15 set carry flag.
;       mov       ax, FAILED

;CICarryNotSet:

;cEnd    CallINT15

;***************************************************************************
;
;
;
;---------------------------------------------------------------------------

if 0    ; Not used any more since the demise of real mode.

cPublic get_mem <FAR>
cBegin  get_mem

        mov  ah,48h
        mov  bx,7d00h      ; Attempt to allocate 512kb of memory.
        int  21h
        jc   alloc_failed
        mov  es,ax         ; Free allocated memory.
        mov  ah,49h
        int  21h
        mov  bx,7d00h

alloc_failed:
        mov  ax,ds         ; PSP-(DS + 64k) = Memory occupied by this program
        add  ax,1000h
        sub  ax,__psp
        add  ax,bx

cEnd    get_mem

endif

;***************************************************************************
;
; BOOL fnIsEnhancedKeyb(void);
;
; Function looks at bios data area 40:96 to see if an enhanced keyboard
; is present.
;
; EXIT: Boolean TRUE  = Enhanced keyb present.
;               FALSE = Enhanced keyb not present.
;
;***************************************************************************

cPublic  fnIsEnhancedKeyb <FAR>, <ES>
cBegin   fnIsEnhancedKeyb

        mov  ax,40h
        mov  es,ax
        xor  ax,ax
        mov  al,byte ptr es:[96h]
        and  al,00010000b

cEnd     fnIsEnhancedKeyb


;***************************************************************************
; GetKeybID_Bytes   --> return keyboard identification bytes.
;
; Note that this function accepts one argument. The arg is a pointer to a
; character buffer allocated to hold five (five) bytes. Upon return from
; this function the buffer will contain between 1 and 5 bytes of keyboard
; ID information. The number of valid ID bytes in the buffer is returned
; in AX as a C proc return value. ( See SUDETECT.C for an example call and
; to learn how the ID bytes are interepreted.
;
;---------------------------------------------------------------------------

cPublic  GetKeybID_Bytes <FAR>, <ES, DS, SI, DI>

         parmDP   KeybID
         parmB    ReqByte
         localW   nKeyID
         localB   AckByte

cBegin  GetKeybID_Bytes

; First I initialize needed local vars.  Next I find out if machine is AT
; type or non AT type for the purpose of selecting proper acknowledgement
; byte so I can talk to the interrupt controler.

         mov  bx, KeybID            ; Initialize base pointer to buffer.
         mov  nKeyID, 0             ; Initialize count to zero.
         mov  AckByte, 20h          ; for all but AT-like. acknowledge for
                                    ; interrupt controller. 61h for AT's.
         mov  ax, 0fff0h            ; look into 0FFF0:0FE location.
         mov  es, ax                ; this is where the model byte is.
         mov  al, byte ptr es:[0feh]
         cmp  al, 0fch              ; is it AT-like?
         jne  UnlikeAT
         mov  AckByte, 61h
UnlikeAT:

; Now, let's see if we can get some ID bytes from the keyboard controler.

         mov  ah, ReqByte           ; AT: send second command.
         call kout                  ; Output command byte to keyboard, bytes in AH
         call kbin                  ; Get byte from keyboard, byte in AL if No CF
         jc   gotNoByte
         mov  [bx], al              ; save a byte. remember bx is pointer.
         inc  nKeyID
         call kbin                  ; Get byte from keyboard, byte in AL if No CF
         jc   gotNoByte
         mov  [bx]+1, al            ; save a byte. remember bx is pointer.
         inc  nKeyID
         call kbin                  ; check for extra bytes.
         jc   gotNoByte
         mov  [bx]+2, al            ; save a byte. remember bx is pointer.
         inc  nKeyID

gotNoByte:
         mov  al, AckByte
         out  ack_port, al
         mov  ax, nKeyID            ; Return number of valid ID bytes obtained.

cEnd     GetKeybID_Bytes



;******************************************************************
; KBIN:
; Get character from keyboard.
; It is assumed that a command (05H or 0F2H) has been set to request
; that the keyboard send an identification byte.
; It is also assumed that interrupts are disabled.
;
; If a character is returned, the carry bit is reset.
; If no character is returned,  the carry bit is set.
;******************************************************************

kbin     proc     near

         push     cx
         push     bx
         mov      bx, 2             ; set outer timeout for double nested.
         cli

inner_timeout:
         xor      cx, cx            ; set inner timeout for double nested.

kbiwait:
         in       al, kb_status     ; wait for port ready
         test     al, 1             ; ready?
         jnz      kbiAvailable
         loop     kbiwait

         dec      bx                ; decrement outer timeout loop.
         jnz      inner_timeout     ; zero out inner loop again.
         stc
         jmp      short no_byte

kbiAvailable:                       ; we received a byte.
         mov      cx,100
         ;
         ; We need to let some time elapse before we try to read the data
         ; because of a problem running this code in the DOS box under
         ; OS/2.
         ;
wait_for_data:
         loop     wait_for_data

         in       al, kb_data       ; get data byte.
         clc

no_byte:
         sti
         pop     bx
         pop     cx
         ret

kbin     endp


;******************************************************************
; KOUT:
; Output command byte to keyboard.
; Output byte is in AH.
;******************************************************************

kout     proc     near

         push     cx
         push     bx
         mov      bx, 4             ; set outer timeout for double nested.
         cli

reset_inner:
         xor      cx, cx            ; set inner timeout for double dested.

koutwait:
         in       al, kb_status     ; get 8041 status
         test     al, 10b           ; can we output a byte?
         jz       ok_to_send
         loop     koutwait

         dec      bx                ; decrement outer timeout loop.
         jnz      reset_inner       ; zero out inner loop again.
         jmp      short nosiree     ; timeout expired, don't try to send.

ok_to_send:
         mov      al, ah            ; ok, send the byte
         out      kb_data, al

nosiree:
         sti
         pop      bx
         pop      cx
         ret

kout     endp


;****************************************************************************
;
; fnHP_DIN();
;
; This functions only sole purpose is to check for the presence of the
; HP DIN keyboard. (type 3).
;
;****************************************************************************

cPublic fnHP_DIN <FAR>, <ES,BX>
        localW locvar1
cBegin  fnHP_DIN

        ; Ok, First see if were on an HP machine.
        ;
        mov  locvar1,FALSE      ; Initialize local var.
        mov  ax,0f000h
        mov  es,ax
        mov  ax,es:[0f8h]       ; Look at f000:f8 for ID word 'HP'
        cmp  ax,'PH'            ; remember byte swapping.
        jne  din_check_failed
        ;
        ; Alright, now look we should be safe making int 16h calls.
        ;
        xor  ax,ax
        mov  es,ax              ; need to grab byte at 0:496h
        mov  ah,es:[496h]
        and  ah,00010000b       ; Need to test bit 4.
        jnz  din_check_failed   ; bit 4 != 0 means no DIN.
        xor  bx,bx              ; prep BX for int 16h call.
        mov  ax,6f00h           ; func determines if extended HP funcs avail.
        int  16h
        cmp  bx,'HP'
        jne  din_check_failed   ; Did we get an 'HP' back ?
        mov  ax,6f08h
        int  16h
        or   ah,ah
        jnz  din_check_failed
        mov  locvar1,TRUE       ; finaly, we have a DIN.

din_check_failed:
        mov  ax,locvar1

cEnd    fnHP_DIN

;***************************************************************************
;
; unsigned fnMouseDriverVer(void);
;
; Function returns the version number of the DOS mouse driver installed.
;
;---------------------------------------------------------------------------

cPublic  fnMouseDriverVer <FAR>, <ES, BP, BX>
cBegin   fnMouseDriverVer

     cCall CheckForMouseDriver     ; Is the mouse driver installed?
     or    ax,ax
     jz    noMoose

     mov   ax,24h
     int   33h

     mov   ax,bx                ; Version number returned in BX.

noMoose:

cEnd    fnMouseDriverVer


;***************************************************************************
; CheckForMouseDriver - see if the mouse driver is installed
;
;        returns AX:    1 if mouse driver is installed
;                       0 if mouse driver is not installed
;
;---------------------------------------------------------------------------

cPublic  CheckForMouseDriver <NEAR>, <ES, BP, BX>
cBegin   CheckForMouseDriver

         mov   ax, 03533h        ; Call function 35h of int 21h
         int   21h               ; to get int vector of int 33h.
                                 ; (int 33h is mouse driver int.)
                                 ; function 35h returns int vector in ES:BX.

         mov   ax, es            ; Check segment and offset
         or    ax, bx            ; of int 33 vector.
         jz    noDriver          ; If the vector is 0
         mov   bl, es:[bx]       ; or points to an IRET (= 0cfh),
         cmp   bl, bIRET         ; the mouse driver is not installed.
         je    noDriver

driver:
         mov   ax, wMD_INSTALLED
         jmp   short exitCheckForMouseDriver

noDriver:
         mov   ax, wMD_NOT_INSTALLED

exitCheckForMouseDriver:

cEnd	 CheckForMouseDriver


;****************************************************************************
;
; GetPS2AdapterID(int iSlotNum);
;
; Check slots for presence of an adapter, return ID
;
; ENTRY: SlotID - WORD, 0-7
;
; Reurns ID found in slot
;
;****************************************************************************
cPublic GetPS2AdapterID <FAR>, <DX,BX>
        parmW    iSlotNum
cBegin  

      cli

      mov       ax,0C400h
      int       15h         ; DX now contains Base POS adapter register Addr.

      mov       bx,iSlotNum
      mov       ax,0C401h
      int       15h

      in        al,dx
      mov       bl,al

      inc       dx

      in        al,dx
      mov       bh,al

      mov       ax,0C402h
      int       15h

      mov       ax,bx

      sti

cEnd   GetPS2AdapterID


;****************************************************************************
;
; MotherBoardVideoSubsytem
;
; Get Mother Board Video Subsytem ID
;
; ENTRY:
;
; Returns Video Subsytem ID found on mother board.
;
;****************************************************************************

cPublic MotherBoardVideoSubsytem <FAR>, <DX,BX>
cBegin
  
      mov       ax,0C400h
      int       15h                 ; DX contains Base POS card register Addr.

      cli                           ; Disable Interrupts while enabling 
                                    ;   adapter for setup

      mov       al,0DFh             ; Enable adapter for setup and
      out       94h,al              ;   Access Video Subsystem POS data

      in        al,dx               ; read ID (low byte) from POS reg. Addr.
      mov       bl,al

      inc       dx

      in        al,dx               ; read ID (high byte) from POS reg. Addr.
      mov       bh,al

      mov       al,0FFh             ; restore adapter to enabled state
      out       94h,al

      mov       ax,bx               ; Video subsytem ID is in BX, return in AX

      sti                           ; re-enable interrupts

cEnd MotherBoardVideoSubsytem


;****************************************************************************
;
; BOOL fnLocate_PS2adapter(WORD AdapterID);
;
; Check all slots for presence of an adapter with the given adapter ID.
;
; ENTRY: AdapterID - WORD, adapter ID to look for.
;
; EXIT: Returns BOOL as to presence of adapter, TRUE  = Adapter found.
;                                               FALSE = Adapter NOT found.
; Trashes only AX, return value.
;
;****************************************************************************
;
; ---------------------------------------------------------------------------
;  POS Register ports and bits
; ---------------------------------------------------------------------------
SBSETUP         =       94h             ; system board enable/setup port
ADSETUP         =       96h             ; adapter enable/setup port
POS0            =       100h            ; adapter id byte (LSB) port
POS1            =       101h            ; adapter id byte (MSB) port
CHANNELSU       =       08h             ; channel setup bit for ADSETUP bit 3

cPublic fnLocate_PS2adapter <FAR>, <DX,CX,BX>
        parmW    wAdapterID
cBegin  fnLocate_PS2adapter

       mov     cx,8                    ; Load loop count = # card slots.

next_slot:
       dec  cx
       mov  dx,SBSETUP              ; address system board setup
       mov  al,0ffh                 ; turn off sys board enable/setup reg.
       out  dx,al

       mov  dx,ADSETUP              ; address adapter setup
       mov  al,CHANNELSU            ; setup bit
       add  al,cl                   ; channel selection
       out  dx,al                   ; setup to selected channel

       mov  dx,POS0                 ; address id LSB
       in   al,dx                   ;  and
       mov  bl,al                   ;   read
       inc  dx                      ;    ID
       in   al,dx                   ;     into
       mov  bh,al                   ;      bx

       mov  dx,ADSETUP              ; address adapter setup
       xor  al,al                   ; channel selection off
       out  dx,al                   ; clear setup selected channel

       mov  ax,TRUE                 ; Setup positive return.
       cmp  bx,wAdapterID           ; is it our adapter?
       je   found_adapter

       or   cx,cx                   ; Continue until CX == 0
       jnz  next_slot

       mov  ax,FALSE                ; adapter not found.

found_adapter:

cEnd   fnLocate_PS2adapter


;***************************************************************************
;
; BOOL fnIsMicroChannel(void);
;
; Function returns boolean value as to whether or not machine in mc buss
; or not.
;
; ENTRY: None.
;
; EXIT: Boolean TRUE = MC buss. FALSE = AT style buss.
;
;***************************************************************************

cPublic fnIsMicroChannel <FAR>, <ES,BX>
        localW   iRetValue
cBegin  fnIsMicroChannel

       mov  iRetValue,FALSE        ; Initialize return value to false.
       mov  ah,0c0h                ; Int15h/0Ch Get system descriptor vector.
       int  15h                    ; Call bios
       jc   Non_MC                 ; return carry set means pre MC machine.
       add  bx,5                   ; BX ===> Feature information byte.
       mov  al,byte ptr es:[bx]    ; Grab 3rd word of descriptor table.
       and  al,2                   ; Look at bit 2 of the low byte.
       jz   Non_MC
       mov  ax,TRUE                ; MC yes !

Non_MC:

cEnd    fnIsMicroChannel


;************************************************************************
; 
; unsigned far fnIsWindowsRunning(void);
;
; Function returns a code indicating which if any mode of windows is running.
;
; ENTRY: None
;
; EXIT: Returns ENHANCEDMODE	equ	3
;               STANDARDMODE	equ	2
;               REALMODE	equ	1
;
;
;************************************************************************

ENHANCEDMODE	equ	3
STANDARDMODE	equ	2
REALMODE	equ	1

cPublic fnIsWindowsRunning <FAR>, <SI, DI>
cBegin  fnIsWindowsRunning

	mov	ax,1600h                ; int 2fh/1600h == Is ver x.x enhanced mode running ?
	int	2fh
	test	al,7fh
        mov     ax,ENHANCEDMODE         ; Return enhanced more running (any version, x.x).
	jnz	iswin_done
		
	mov	ax,160ah                ; int 2fh/160ah == Is windows 3.1 running ?
	int	2fh
	or	ax,ax			; if != 0 no windows found.
	jz	win31found

        mov     ax,4680h                ; Is Windows 3.0 running in real or Std mode ?
        int     2fh
        or      ax,ax                   ; if !=0 no windows found.
        mov     ax,0                      
        jnz     iswin_done
        mov     ax,2                    ; indicate real or standard.
        jmp     short iswin_done

win31found:
	cmp	cx,ENHANCEDMODE
        mov     ax,ENHANCEDMODE
	jz	iswin_done

	cmp	cx,STANDARDMODE
        mov     ax,STANDARDMODE
	jz	iswin_done

	cmp	cx,REALMODE
        mov     ax,REALMODE
	jz	iswin_done

        xor     ax,ax

iswin_done:

cEnd fnIsWindowsRunning


;************************************************************************
; 
; BOOL IsCompaqAVGA(void)
;
; Function returns whether a COMPAQ AVGA display adapter is found.
;
; This is determined by: 1. Looking for COMPAQ Video ROM
;                        2. Doing COMPAQ int 10h call
;
; The presence of COMPAQ video ROM can be determined by searching through
; the Video ROM (C000:0000 to C000:FFFF) for the string 'COMPAQ'.
;
;************************************************************************
cPublic IsCompaqAVGA <FAR>
cBegin  IsCompaqAVGA

      mov       si, dataOFFSET CompaqSig
      mov       ax, 0C000h          ; Video ROM is C000:0000 to FFFF
      mov       es, ax
      mov       di, 0000h
      mov       ax, 0043h           ; Look for 'C'
      mov       cx, 7FFFh           ; search through 32K
      push      di
      push      ax
      push      cx
      cld

loop_again:
      pop       cx                  ; restore search locations
      pop       ax
      pop       di

      repne     scasb               ; search for 'C'
      jne       avga_not_found      ; if searched entire video ROM, exit

      push      di                  ; save current search locations
      push      ax
      push      cx

      push      si                  ; save 'OMPAQ' string location
      mov       cx, 5               ; search for 5 bytes
      repe      cmpsb               ; search for 'OMPAQ'
      pop       si                  ; restore 'OMPAQ' string location

      jne       loop_again          ; 'C' was found, but not 'OMPAQ'

      pop       cx                  ; restore stack (we have found 'COMPAQ')
      pop       ax
      pop       di
;
; If we get to here we have found COMPAQ in the video ROM.  Now we can
; execute the int 10h call to determine if an Advanced VGA display adapter
; is present.
;
      mov       ax, 0BF03h
      xor       cx,cx
      int       10h
      and       cl, 050h            ; Are bits 4 (BitBlt Engine
      cmp       cl, 050h            ;      and 6 (256 colors) both set
      jne       avga_not_found
      mov       ax, 01h             ; YES, return TRUE (non-zero AX)
      jmp short avga_exit

avga_not_found:
      xor       ax, ax              ; NO, return FALSE (AX = 0)

avga_exit:

cEnd  IsCompaqAVGA


cProc DiskInsertBeep, <FAR, PUBLIC>
cBegin
      mov       ax,0E07h
      int       10h
      ret

cEnd DiskInsertBeep



;***************************************************************************
;
; BOOL IsCDROMDriverInstalled(void);
;
; Check to see if a driver supporting the MS CD ROM Extensions is installed.
;
; ENTRY: None.
;
; EXIT: Boolean - AX holds 1 if a CD ROM driver is installed, 0 if not.
;
;***************************************************************************

cPublic IsCDROMDriverInstalled <FAR>, <BX>

cBegin  IsCDROMDriverInstalled

       mov  ax, 1500h                   ; Set up for INT 2fh call to check
       xor  bx, bx                      ; for CD ROM driver.
       int  2fh

       xor  ax, ax                      ; Default return value is 0.

       or   bx, bx                      ; Q: Is a CD ROM driver installed?
       jz   NoCDROMDriverInstalled      ;       N: Return 0 in ax.

       mov  ax, 1                       ;       Y: Return 1 in ax.

NoCDROMDriverInstalled:

cEnd    IsCDROMDriverInstalled

;***************************************************************************
;
;   various random XMS functions for hacking dos 5 himem bug.
;
;***************************************************************************

extrn XmsCall:near

cPublic XmsLargestBlock <FAR>

cBegin

    mov     ah, 8
    call    XmsCall

cEnd

cPublic XmsAllocate <FAR>

    parmW   siz

cBegin

    mov     ah, 9
    mov     dx, siz
    call    XmsCall
    or	    ax, ax
    jz	    @F
    mov     ax, dx
@@:
cEnd

cPublic XmsFree <FAR>

    parmW   handle

cBegin

    mov     ah, 10
    mov     dx, handle
    call    XmsCall

cEnd

XMSMvBlk    struc
    xms_length	dd  ?
    xms_hsrc	dw  ?
    xms_isrc	dd  ?
    xms_hdst	dw  ?
    xms_idst	dd  ?
XMSMvBlk    ends

two_parter  struc
    lo	dw  ?
    hi	dw  ?
two_parter  ends

cPublic XmsMove <FAR>, <SI>

    parmW   dstHandle
    parmD   dstOffset
    parmW   srcHandle
    parmD   srcOffset
    parmD   len

    localV  mvblk, <size XMSMvBlk>

cBegin

    lea     si, mvblk
    mov     ax, len.lo
    mov     dx, len.hi

if 0
    ; No, no.  This isn't safe.  The DX:AX dword may become larger than len
    ; if we round up to the nearest dword.
    add     ax, 3
    adc     dx, 0
    and     al, not 3
endif

    mov     [si].xms_length.lo, ax
    mov     [si].xms_length.hi, dx

    mov     ax, dstHandle
    mov     [si].xms_hdst, ax
    mov     ax, srcHandle
    mov     [si].xms_hsrc, ax
    mov     ax, dstOffset.lo
    mov     dx, dstOffset.hi
    mov     [si].xms_idst.lo, ax
    mov     [si].xms_idst.hi, dx
    mov     ax, srcOffset.lo
    mov     dx, srcOffset.hi
    mov     [si].xms_isrc.lo, ax
    mov     [si].xms_isrc.hi, dx

    mov     ah, 0Bh

    call    XmsCall

cEnd

cPublic IsVirtualMode, <FAR>

cBegin

    smsw    ax
    and     ax, 1

cEnd

cPublic GetEmmVersion <FAR>,<ES,DI,SI>  ; M000
cBegin GetEmmVersion 

      pushf                         ; Save flags due to CLD below.
      push   BP
      mov    BP,SP
      sub    SP,SIZE EMM_STRUC

;M000
      mov    DX,dataOFFSET DeviceName   ; DS:DX pointer to emm386 name
      mov    AX,3d02h               ; Try to open the device
      int    21h
      jnc    GEV40                  ; Jump if device opens.

      mov    DeviceName,EMM_DEV_NOEMS ; DS:DX -> NOEMS emm386 name
      mov    AX,3d02h               ; Try to open the device
      int    21h
      jc     GEV60                  ; Jump if device not found.

; M001: Validate "MICROSOFT" signature.

GEV40:  
      push   AX                     ; Save EMM device handle.
      mov    AX, 3567h
      int    21h                    ; ES:BX -> EMM device handler.
                                    ; ES:0000 -> EMM device base.
      mov    DI,EMM386_SIG_OFFSET   ; ES:DI -> EMM Signature.
      mov    SI,dataOFFSET EMM386Sig    ; DS:SI -> EMM386 Signature.
      mov    CX,EMM386_SIG_LEN      ; CX = Signature length.
      cld
      repz   cmpsb                  ; Signature match?
      jz     GEV80                  ;   Yes, jump.
                                    ;   No, fall thru and exit.

GEV60:   
      xor    AX,AX                  ; return code = 0.
      jmp    SHORT FunctExit        ; Go fix stack and exit.

GEV80:   
      pop    BX                     ; BX = device handle.
;M000

      mov    AX,4400h               ; IOCTL get device information.
      int    21h                      
      jc     SHORT ErrorClose       ; Carry indicates call unsuccesful

      test   DX,0080h               ; Test if clock device.
      jz     SHORT ErrorClose       ; if not, we can't steal memory.

      test   DX,4000h               ; Are IOCTL's 02h and 03h supported
      jz     SHORT ErrorClose       ; if not we cannot steal memory.

      push   DS
      mov    AX,SS
      mov    DS,AX
      mov    DX,BP                  ; DS:DX == SS:BP
      mov    CX,SIZE EMM_STRUC      ; CX == size of the ctrl string
      sub    DX,CX                  ; DS:DX --> Start of data struct

      mov    BYTE PTR [BP].Function,EMM_GET_VER

      mov    AX,4402h               ; Read control device string function
      int    21h
      pop    DS
      jc     SHORT ErrorClose       ; Carry indicates call unsuccesful

      cmp    AX,CX                  ; If ax != cx we did not get the
      jne    SHORT ErrorClose       ; number of bytes we requested !
      mov    AX,WORD PTR [BP].Version ; Have good version #
      xchg   AH,AL                  ; Put major ver. in AH & minor in AL
      jmp    SHORT CloseHandle

ErrorClose:
      xor    AX,AX                  ; Invalid EMM386v version #

CloseHandle:
      push   AX
      mov    AX,3E00h               ; Close device, handle in BX.
      int    21h                    ; Call DOS
      pop    AX

FunctExit:
      mov    SP,BP
      pop    BP
      popf                          

cEnd GetEmmVersion

sEnd    CODE

END
