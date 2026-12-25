
; Copyright (c) Microsoft Coropration 1988-1991. All Rights Reserved.

;****************************************************************
;*                                                              *
;*      SEGDEFS.INC  -- Segment Declarations for Dos Extender   *
;*                                                              *
;****************************************************************
;*  Revision History:                                           *
;*                                                              *
;*  12/13/88 (GeneA): reordered segments so that the code       *
;*      segment is last.                                        *
;*                                                              *
;****************************************************************
;
; -------------------------------------------------------
;               DOS EXTENDER SEGMENTS
; -------------------------------------------------------

;; Global equates go here.

ifndef DEBUG			;define DEBUG switch if it isn't already
DEBUG	=	0
endif
ifndef MINBUG
MINBUG	=	0
endif
ifndef VCPI
VCPI	=	0
endif
ifndef NO386
NO386	=	0
endif

?DF=1
?PLM=1
?WIN=0
?MEDIUM=1
DOS5=1
WINDOWS=1
?386regs=1
PMODE=1

include cmacros.inc

DXDATA	segment para public 'DATA'

DXDATA  ends


DXSTACK segment para public 'DATA'

DXSTACK ends


DXIDATA segment para stack 'DATA'

DXIDATA ends

ifndef ROM

INITDATA segment para common 'IDATA'

INITDATA ends

endif



;
; This segment contains both real mode and protected mode code and
; resides in low memory.
DXCODE  segment para public 'CODE'

DXCODE	ends

ifndef ROM
ICODE  segment para public 'CODE'

ICODE  ends
endif

;
; This segment contains protected mode code only, and is moved up
; into extended memory during the initialization process.

DXPMCODE    segment para public 'PMCODE'

DXPMCODE    ends
ifndef ROM
_386CODE    segment para public 'PMCODE'

_386CODE    ends

VCPICODE    segment para public 'PMCODE'

VCPICODE    ends
endif
; -------------------------------------------------------
;               GROUP DECLARATIONS
; -------------------------------------------------------

DGROUP  group   DXDATA, DXSTACK, DXIDATA

ifndef ROM
IGROUP	group	INITDATA
endif

ifdef ROM
RGROUP  group   DXCODE
PGROUP  group   DXPMCODE
else
RGROUP  group   DXCODE, ICODE
PGROUP  group   DXPMCODE, _386CODE, VCPICODE
endif

; -------------------------------------------------------
;       MS-DOS PROGRAM SEGMENT PREFIX DEFINITION
; -------------------------------------------------------

PSPSEG  segment at  0

fnExit          dw      ?       ;INT 20h instruction for termination linkage
segMemEnd       dw      ?       ;segment address of end of program's memory
rsvd1           db      ?       ;undefined
fnDosFunc       db      5 dup (?)   ;far call to DOS function dispatcher
lpfnParent      dd      ?       ;far pointer to parent program
lpfnInt23       dd      ?       ;previous contents of INT 23h vector (^C)
lpfnInt24       dd      ?       ;previous contents of INT 24h vector
segParentPSP    dw      ?       ;segment address of parent PSP
bFileTable      db      20 dup (?)  ;process file table
segEnviron      dw      ?       ;segment address of environment
lpStack         dd      ?       ;application's SS:SP (updated on each dos call)
cbFileTable     dw      ?       ;size of process file table
lpFileTable     dd      ?       ;far pointer to process file table

        org     5Ch

fcbDefault1     db      10h dup (?) ;default FCB 1
fcbDefault2     db      10h dup (?) ;default FCB 2

        org     80h

cbCommand       db      ?       ;lenght of command string
chCommand       db      7Fh dup (?) ;command string

PSPSEG      ends

; -------------------------------------------------------
;           BIOS DATA SEGMENT DEFINITIONS
; -------------------------------------------------------

BIOS_DATA   segment at  40h     ;BIOS Data segment

        org     67h
IO_ROM_INIT     dw      ?       ;Shutdown code 0Ah will cause the
IO_ROM_SEG      dw      ?       ; bios to return control to the far
                                ; address stored here.
                                ;Shutdown code 09h will cause the
                                ; bios to load SS:SP from here and
                                ; do an IRET.
INTR_FLAG	db	?

        org     72h
RESET_FLAG	dw	?	;For Ctrl-Alt-Del

BIOS_DATA   ends

; -------------------------------------------------------

;****************************************************************
