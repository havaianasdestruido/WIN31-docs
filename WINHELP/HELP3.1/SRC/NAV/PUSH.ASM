        TITLE PUSH.ASM - interfaces to the Extended Memory Manager
        NAME  PUSH

;/****************************************************************************
;*                                                                           *
;*  PUSH.ASM                                                                 *
;*                                                                           *
;*  Copyright (C) Microsoft Corporation 1990.                                *
;*  All Rights reserved.                                                     *
;*                                                                           *
;*****************************************************************************
;*                                                                           *
;*  Module Intent: Push parameters on the stack                              *
;*                                                                           *
;*****************************************************************************
;*                                                                           *
;*  Testing Notes:                                                           *
;*                                                                           *
;*****************************************************************************
;*                                                                           *
;*  Current Owner: Robert Bunney                                             *
;*                                                                           *
;*****************************************************************************
;*                                                                           *
;*  Released by Development:     (date)                                      *
;*                                                                           *
;****************************************************************************/
;/*****************************************************************************
;*
;*  Revision History:
;*
;*  07/16/90  RobertBu  Added PopArgs()
;*
;*****************************************************************************/

?PLM=0
?WIN=0
include cmacros.inc

; -------------------------------------------------------
;               DATA SEGMENT DECLARATIONS
; -------------------------------------------------------

sBegin Data
sEnd Data

sBegin Code
assumes cs,CODE
assumes ds,DATA

;/***************************************************************************
; *
; -  Name:      PopArgs
; -
; *  Purpose:   This function is used to move the stack pointer the amount
; *             specified in wStack.
; *
; *  Arguments: wStack - amount to add (stack growns down)
; *
; *  Returns:   Nothing.
; *
; ***************************************************************************/


cProc	PopArgs, <FAR, PUBLIC, PASCAL>,<>
cBegin
  pop dx        ;Save return address in cx:dx
  pop cx
  pop ax        ;Retrieve wStack.
  add sp, ax    ;Add wStack to the current stack.
  push  cx      ;Put return address back before returning.
  push  dx
cEnd

;/***************************************************************************
; *
; -  Name:  PushArg
; -
; *  Purpose: Pushes parameters on the stack and leaves them there
; *
; *  Arguments: Whatever is passed on the stack
; *
; *  Returns: Nothing.
; *
; ***************************************************************************/

cProc	PushArg, <FAR, PUBLIC, PASCAL, NODATA>,<>
cBegin
cEnd

sEnd  Code
end
