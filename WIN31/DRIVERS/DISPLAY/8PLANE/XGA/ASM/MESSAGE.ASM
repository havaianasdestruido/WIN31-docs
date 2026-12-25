;******************************************************************************
;
; NAME: MESSAGE.ASM
;
; DESCRIPTION: General DOS Message Display routines to display text messages
;              on the standard display (console). Another module for the
;              world to enjoy.
;
; CHANGE HISTORY:
;
;    10/22/91 <KJE> - Creation
;
;******************************************************************************
Name  MESSAGE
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
include   dmqsequ.inc
include   errcode.inc
include   string.inc

;******************************************************************************
; Data Segment Definition Section
;******************************************************************************
sBegin DATA

;******************************************************************************
; Define message text and map each message to corresponding error message
; number to the appropriate offset in the Message Text table.
;
; NOTE: Each error message will be a negative value.
;
;******************************************************************************
Msg_1  DB 'ERROR: General function failure.',0
Msg_2  DB 'MESSAGE: Successful function execution.',0
Msg_3  DB 'ERROR: Only partial READ of file could be done.',0
Msg_4  DB 'ERROR: Only partial WRITE of file could be done.',0
Msg_5  DB 'ERROR: File could not be CREATED.',0
Msg_6  DB 'ERROR: File could not be READ.',0
Msg_7  DB 'ERROR: File could not be OPENED =>',0
Msg_8  DB 'ERROR: File could not be WRITTEN to.',0
Msg_9  DB 'ERROR: Memory could not be dynamically allocated.',0
Msg_10 DB 'ERROR: File not found =>',0
Msg_11 DB 'ERROR: Path not found =>',0
Msg_12 DB 'DMQS ERROR: Monitor file not found for XGA Adapter in slot number =>',0
Msg_13 DB 'DMQS ERROR: Skipping to next available XGA Adapter.',0

ErrorMsgTable DW Msg_1
 DW Msg_2
 DW Msg_3
 DW Msg_4
 DW Msg_5
 DW Msg_6
 DW Msg_7
 DW Msg_8
 DW Msg_9
 DW Msg_10
 DW Msg_11
 DW Msg_12
 DW Msg_13

ErrorOutOfRange DB 'MESSAGE SERVICE ERROR: Error number out of range.',0

PressKeyMsg     DB 'Press any key to continue...',0

MsgNumber       DW ?

MsgEnd          DB CR,LF,0

MsgBuffer       DB 100h DUP(0)

sEnd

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
; FUNCTION: PrintString - Print a specified string.
;
; PREREQUISITES:
;
;  StringSeg - Segment of the NULL-terminated (ASCIIZ) string to be printed.
;  StringOff - Offset of the NULL-terminated (ASCIIZ) string to be printed.
;
;******************************************************************************
cProc PrintString,<FAR, PUBLIC>
  ParmW  StringSeg
  ParmW  StringOff
cBegin

      push    es

      cCall   StrLen <StringSeg, StringOff>
      mov     cx, si

      mov     ax, StringSeg
      mov     es, ax
      mov     di, StringOff

PrintNextChar:

      mov     dl, BYTE PTR es:[di]
      mov     ah, 2                    ; Make DOS Print Character service
      int     21h                      ;  call.

      inc     di

      loop    PrintNextChar

      pop     es
cEnd

;******************************************************************************
;
; FUNCTION: GetChar - Read a character typed in from the keyboard.
;
; PREREQUISITES: None.
;
; RETURN:
;
;  AL - Contains the character read in from the keyboard. If AL=0 then
;       a special key sequence was depressed (i.e. A function key). To
;       determine the type of key sequence that was depressed when AL=0
;       issue another call to this routine to get the keyboard scan code
;       value in AL.
;
;******************************************************************************
cProc GetChar,<FAR, PUBLIC>
cBegin

      mov     ax, 0100h
      int     21h

cEnd

;******************************************************************************
;
; FUNCTION: GetCharNoEcho - Read a character typed in from the keyboard, but
;                           do not echo it on the console.
;
; PREREQUISITES: None.
;
; RETURN:
;
;  AL - Contains the character read in from the keyboard. If AL=0 then
;       a special key sequence was depressed (i.e. A function key). To
;       determine the type of key sequence that was depressed when AL=0
;       issue another call to this routine to get the keyboard scan code
;       value in AL.
;
;******************************************************************************
cProc GetCharNoEcho,<FAR, PUBLIC>
cBegin

      mov     ax, 0700h
      int     21h

cEnd

;******************************************************************************
;
; FUNCTION: KeyBoardPause - Display a pause message on console and pause for a
;           key on the keyboard to be pressed.
;
; PREREQUISITES: None.
;
;******************************************************************************
cProc KeyBoardPause,<FAR, PUBLIC>
cBegin

      push    ds
      push    si

      mov     ax, SEG PressKeyMsg
      mov     ds, ax
      mov     si, OFFSET PressKeyMsg

      cCall   PrintString <ds, si>

      cCall   GetCharNoEcho

      mov     si, OFFSET MsgEnd

      cCall   PrintString <ds, si>

      pop     si
      pop     ds

cEnd

;******************************************************************************
; FUNCTION: DisplayMessage
;
; PREREQUISITES:
;
;  MessageNumber - Error Message Number (found in DMQSERR.INC) corresponding
;                  to the message number to be displayed.
;
;  AppendStringSeg - Segment of ASCIIZ string to append. If NULL (0), then do
;                    not append anything, just print the message associated
;                    with the message number.
;
;  AppendStringOff - Offset of ASCIIZ string to be appended to associated
;                    message.
;
;******************************************************************************
cProc DisplayMessage,<FAR, PUBLIC>
  ParmW MessageNumber
  ParmW AppendStringSeg
  ParmW AppendStringOff
cBegin

      push    ds
      push    es

      mov     ax, MessageNumber
      mov     bx, SEG ErrorMsgTable    ; Set up data segments.
      mov     ds, bx
      mov     es, bx

      mov     MsgNumber, ax            ; Move the message number into Global.

      mov     bx, MsgNumber            ; Derive table offset from message
                                       ;  number provided.

      cmp     bx, 0h                   ; See if message number if non-
      jge     MessageOutOfRange        ;  negative.

      neg     bx                       ; Negate message number for offset
                                       ;  calculations.

      cmp     bx, RC_MAX               ; Check if message number is out of
      jg      MessageOutOfRange        ;  valid range (NOTE: This is done
                                       ;  with the POSITIVE value of the
                                       ;  message number).

      sub     bx, 1                    ; Zero based array.
      shl     bx, 1                    ; Account for DW offsets in message
                                       ;  table by multiplying by 2.

      add     bx, OFFSET ErrorMsgTable ; Calculate look-up table offset.
      mov     si, bx
      mov     bx, [si]

      mov     cx, OFFSET MsgBuffer

      cCall   StrCopy <ds, bx, ds, cx> ; Copy the general message into the
                                       ;  output buffer.

      cmp     AppendStringSeg, 0       ; Check to see if there is a string
      je      DispMsgSkipAppend        ;  to append to this message.

      mov     ax, AppendStringSeg      ; If there is a string to append, then
      mov     es, ax                   ;  append it to the reulting message
      mov     di, AppendStringOff      ;  output buffer.
      mov     si, OFFSET MsgBuffer

      cCall   StrCat <es, di, ds, cx>

DispMsgSkipAppend:

      mov     si, OFFSET MsgEnd        ; Add the Carriage return and line
      cCall   StrCat <ds, si, ds, cx>  ;  feed bytes to the end of the
                                       ;  message text

      mov     si, OFFSET MsgBuffer
      cCall   PrintString <ds, si>     ; Call the general DOS print string
                                       ;  service.

      jmp     DisplayMessageExit

MessageOutOfRange:

      mov     si, OFFSET ErrorOutOfRange
      cCall   PrintString <ds, si>

DisplayMessageExit:

      pop   es                         ; Restore register environment.
      pop   ds
cEnd

sEnd CODE
end
