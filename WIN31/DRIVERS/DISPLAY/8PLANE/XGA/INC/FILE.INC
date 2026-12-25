;******************************************************************************
;
; NAME: FILE.INC
;
; DESCRIPTION: Include file to declare externals for generic file
;              manipulation routines.
;
; CHANGE HISTORY:
;
;    10/23/91 <KJE> - Creation
;
;******************************************************************************
EXTRN CloseFile:      FAR
EXTRN CreateFile:     FAR
EXTRN OpenFile:       FAR
EXTRN ReadFile:       FAR
EXTRN WriteFile:      FAR

;******************************************************************************
; Define the return codes for the DOS File Services interrupt calls.
;******************************************************************************
OPEN_FILE_NOT_FOUND    EQU  2
OPEN_PATH_NOT_FOUND    EQU  3
OPEN_NO_HANDLE_AVAIL   EQU  4
OPEN_ACCESS_DENIED     EQU  5
OPEN_MODE_INVALID      EQU  12
