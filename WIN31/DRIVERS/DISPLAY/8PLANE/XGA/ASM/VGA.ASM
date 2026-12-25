;******************************************************************************
;
; NAME: VGA.ASM
;
; DESCRIPTION: General DOS VGA routines for the world to enjoy.
;
; CHANGE HISTORY:
;
;    11/08/91 <KJE> - Creation
;
;******************************************************************************
Name  VGA
page  60,132

;******************************************************************************
; Set up assembler environment.
;******************************************************************************
.286
.MODEL LARGE

;******************************************************************************
; Includes
;******************************************************************************
include   cmacros.inc

;******************************************************************************
; Code Segment Section
;******************************************************************************
createSeg  _INIT, INITSEG, WORD PUBLIC, CODE
sBegin  INITSEG

assumes CS, INITSEG
assumes DS, DATA
assumes ES, DATA

;******************************************************************************
;
; FUNCTION: SetVGAMode
;
; PARAMETERS: None.
;
; RETURN:
;
;  AL - Video Mode.
;
;******************************************************************************
cProc SetVGAMode,<FAR, PUBLIC>
  ParmW VideoMode
cBegin

      mov     ax, VideoMode

      mov     ah, 00h
      int     10h

cEnd


;******************************************************************************
;
; FUNCTION: GetVGAMode
;
; PARAMETERS: None.
;
; RETURN:
;
;  AH - Number of character columns per line.
;  AL - Video Mode.
;  BH - Active display page.
;
;******************************************************************************
cProc GetVGAMode,<FAR, PUBLIC>
cBegin

      mov     ah, 0Fh
      int     10h

cEnd

sEnd CODE
end
