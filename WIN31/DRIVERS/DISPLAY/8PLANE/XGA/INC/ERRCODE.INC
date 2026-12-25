;******************************************************************************
;
; NAME: ERRCODE.INC
;
; DESCRIPTION: General include file that defines the Error Handling constants
;              for error handling services.
;
;
; CHANGE HISTORY:
;
;    10/22/91 <KJE> - Creation
;
;******************************************************************************

;******************************************************************************
; Definitions for error message numbers.
;******************************************************************************
RC_FAILURE              EQU   -1
RC_SUCCESS              EQU   -2
RC_FILE_PARTIAL_READ    EQU   -3
RC_FILE_PARTIAL_WRITE   EQU   -4
RC_FILE_CREATE_FAILURE  EQU   -5
RC_FILE_READ_FAILURE    EQU   -6
RC_FILE_OPEN_FAILURE    EQU   -7
RC_FILE_WRITE_FAILURE   EQU   -8
RC_MEM_ALLOC_FAILURE    EQU   -9
RC_FILE_NOT_FOUND       EQU   -10
RC_PATH_NOT_FOUND       EQU   -11
RC_MCF_FILE_MISSING     EQU   -12
RC_SKIP_TO_NEXT_XGA     EQU   -13
RC_MAX                  EQU    13
