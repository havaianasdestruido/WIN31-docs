        PAGE    ,132
        TITLE   DXMSG.ASM  -- Dos Extender Text Messages

; Copyright (c) Microsoft Corporation 1989-1991. All Rights Reserved.

;***********************************************************************
;
;       DXMSG.ASM      -- Dos Extender Text Messages
;
;-----------------------------------------------------------------------
;
; This module contains the text messages displayed by the 80286 DOS
; Extender.  The messages are contained in this file to ease their
; conversion to other languages.
;
;-----------------------------------------------------------------------
;
;  12/06/89 jimmat  Update message text as per User Ed
;  08/03/89 jimmat  Original version
;
;***********************************************************************

        .286p

; -------------------------------------------------------
;           INCLUDE FILE DEFINITIONS
; -------------------------------------------------------

        .xlist
        .sall
include     segdefs.inc
include     gendefs.inc
        .list

; -------------------------------------------------------
;           CODE SEGMENT VARIABLES
; -------------------------------------------------------

DXCODE  segment

; Note: these DXCODE segment messages are all linked after the CodeEnd
; variable, so they will be discarded after initialization.

        public  ER_CPUTYPE, ER_PROTMODE, ER_NOHIMEM, ER_DXINIT, ER_REALMEM
	public	ER_EXTMEM, ER_NOEXE

if      VCPI
	public ER_VCPI, ER_MEMM
endif   ;VCPI
;
; Wrong CPU type.
;
ER_CPUTYPE      db      13,10
                db      '  Cannot start Windows in Standard Mode.',13,10,13,10
                db      '  Make sure your computer has an Intel 80286, 80386, or 80486 processor.'
                db      13,10,'$'
;
; Can't figure out how to get into protected mode.
;
ER_PROTMODE     db      13,10
                db      '  Cannot start Windows in Standard Mode.',13,10,13,10
                db      '  Make sure you are not running other protected-mode software,',13,10
                db      '  or try starting Windows in 386 enhanced mode by typing win /3.'

                db      13,10,'$'

if VCPI

ER_MEMM		db      13,10
                db      '  Cannot start Windows in Standard Mode.',13,10,13,10
                db      '  You are using an expanded memory manager which is not compatible',13,10
                db      '  with Microsoft Windows 3.1, or which is configured incorrectly.',13,10
		db	'  Try removing or reconfiguring your memory manager, or using ',13,10
		db	'  the copy of EMM386.EXE supplied with Microsoft Windows 3.1.'

                db      13,10,'$'
endif	; VCPI

;
; Couldn't initialize XMS driver.
;
ER_NOHIMEM      db      13,10
                db      '  Cannot start Windows in standard mode.',13,10,13,10
                db      '  Make sure you have installed HIMEM.SYS and that you have enough',13,10
                db      '  extended memory for it.'
                db      13,10,'$'
;
; Non-specific unable to initialize DOSX error.
;
ER_DXINIT       db      13,10
                db      '  Cannot start Windows in standard mode.',13,10,13,10
                db      '  Try starting Windows in 386 enhanced mode by typing win /3.'
                db      13,10,'$'
;
; A DOS memory allocation failed.
;
ER_REALMEM      db      13,10
                db      '  Insufficient conventional memory to run Windows in standard mode.',13,10,13,10
                db      '  Free some conventional memory before starting Windows.'
                db      13,10,'$'
;
; Couldn't get enough extended memory to run.
;
ER_EXTMEM       db      13,10
                db      '  Insufficient extended memory to run Windows in standard mode.',13,10,13,10
                db      '  Increase the amount of available extended memory.'
                db      13,10,'$'
;
; Where is KRNL[23]86.EXE!!!
;
ER_NOEXE        db      13,10
                db      '  Cannot find files needed to run Windows in standard mode.',13,10,13,10
                db      '  Run Windows Setup again, or try starting Windows in 386 enhanced',13,10
                db      'mode by typing win /3.'
                db      13,10,'$'

if      VCPI
;
; VCPI initialization failed.
;
ER_VCPI         db      13,10
                db      '  Unable to run Windows in standard mode because of a memory-',13,10
                db      '  manager problem. Try starting Windows in 386 enhanced mode,',13,10
                db      '  or try removing or reconfiguring your memory manager.'
                db      13,10,'$'
endif   ;VCPI

DXCODE  ends

DXPMCODE segment
;
; The following messages probably all mean a serious crash in Windows.
;

        public  szFaultInDOSExtender
szFaultInDOSExtender    db      13,10
        db      '  Standard Mode: Fault in MS-DOS Extender.',13,10,'$'

        public  szSomeBodyElse
szSomeBodyElse  db      13,10
        db      '  Standard Mode: Fault outside of MS-DOS Extender.',13,10,'$'

	public	szBlameItOnHimem
szBlameItOnHimem	db	13,10
	db	'  Standard Mode cannot run because of a problem with your extended memory',13,10
	db	'  manager.  Try reconfiguring your memory manager, or replacing it with',13,10
	db	'  HIMEM.SYS.',13,10
	db	'  If you are using HIMEM.SYS, you need to reconfigure it or obtain',13,10
	db	'  a newer version.',13,10,'$'

        public  szRing0FaultMessage
;
; Fault in the DOSX internal fault handler.  Not recoverable.
;
; Note:  This is for a real bad one.
;
szRing0FaultMessage     db      13,10
                db      '  Standard Mode: Bad Fault in MS-DOS Extender.',13,10,'$'

;
; This one is if DOSX gets a fault, and SS is not DOSX's ring zero SS.
; It looks like somebody else caused this one!!!
;
        public  szNaughtyDebugger
szNaughtyDebugger       db      13,10
                db      '  Standard Mode: Unknown stack in fault dispatcher.',13,10,'$'

;
; Couldn't get enough extended memory to run.
;
        public  szRanOutOfMem
szRanOutOfMem   db      13,10
                db      '  Insufficient extended memory to run Windows in standard mode.',13,10,13,10
                db      '  Increase the amount of available extended memory.'
                db      13,10,'$'

;
; Standard mode interrupt reflector stack overflow.
;
        public  szStackOverflow
szStackOverflow db      '  Standard Mode: Stack Overflow.',13,10,'$'

DXPMCODE ends

DXDATA  segment

        public  szRegDump

szRegDump db 'EC=#### CS=#### IP=#### AX=#### BX=#### CX=#### DX=####',0dh,0ah
          db 'SI=#### DI=#### BP=#### DS=#### ES=#### SS=#### SP=####',0dh,0ah
          db '$'

        public  szFaultNumber,szAX,szStackDump,szBXCXDX,szDollarSign
        public  szFaultFrame,szFaultFrameContents
        public  szDPMIProblem,szDPMICSIP

szFaultNumber   db 'Fault: '
szAX            db '####'
szStackDump db ' Stack Dump: '
szBXCXDX  db '#### #### ####',13,10
szDollarSign    db      '$'
szFaultFrame    db 'Raw fault frame: EC='
szFaultFrameContents    db '#### IP=#### CS=#### FL=#### SP=#### SS=####',13,10,'$'

szDPMIProblem   db      'Standard Mode: Invalid DPMI return from '
szDPMICSIP      db      '####:####',13,10,'$'

DXDATA  ends

        end
