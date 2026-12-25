;******************************************************************************
;
; NAME: STRING.ASM
;
; DESCRIPTION: General DOS string manipulation routines for the world to
;              enjoy
;
; CHANGE HISTORY:
;
;    10/22/91 <KJE> - Creation
;
;******************************************************************************
Name  MEMORY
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

;******************************************************************************
; Data Segment Definition Section
;******************************************************************************
sBegin DATA

EnvVarBuffer    DB 100h DUP(0)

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
; FUNCTION: BinToHexString - Converts a binary word into an ASCIIZ string
;   showing the binary value's hexadecimal representation.
;
; PARAMETERS:
;
;  Number - Number to convert to hex string.
;  StrSeg - Segment of string bufer to recieve hex string.
;  StrOffset - Offset of string bufer to recieve hex string.
;
; RETURN: None
;
;******************************************************************************
HexTable  DB  '0123456789ABCDEF',0     ; String of hex numbers for table lookup

cProc BinToHexString,<FAR, PUBLIC>
   ParmW Number
   ParmW StrSeg
   ParmW StrOffset
cBegin

      push  ax
      push  es
      push  ds
      push  di

      mov   es, StrSeg                 ; Point ES:DI to string buffer.
      mov   di, StrOffset

      mov   ax, cs                     ; The translate table resides in the
      mov   ds, ax                     ;  code segment!!!
      mov   bx, OFFSET HexTable        ; Point DS:BX to hex translate table.

      mov   ax, Number                 ; Move number to convert in AX.

      mov   cx, 2                      ; Loop twice for two bytes.

BinToHexLoop:

      xchg  ah, al                     ; Switch bytes to do high first, low
                                       ;  second in order to generate the
                                       ;  hex string from left to right.

      push  ax                         ; Save number.
      shr   al, 4                      ; Shift high nibble to low.
      xlat                             ; Get equivalent ASCII number in AL.
      stosb                            ; Copy to string, increment DI.
      pop   ax                         ; Refresh number into AX again.
      push  ax                         ; Save it again.
      and   al, 00001111b              ; Mask out high nibble.
      xlat                             ; Get equivalent ASCII number in AL.
      stosb                            ; Copy to string, increment DI.
      pop   ax                         ; Refresh number into AX again.
      loop  BinToHexLoop

      mov   al, 0h                     ; Add NULL at end of string buffer.
      stosb                            ; Copy to last byte in string.

      pop   di
      pop   ds
      pop   es
      pop   ax
cEnd

;******************************************************************************
;
; FUNCTION: StrToken - Scan a string for a specific byte value.
;
; PARAMETERS:
;
;  StrSeg     - Segment of string to be scanned for token.
;  StrOffset  - Offset of string to be scanned for token.
;  Token      - Token to look for in string.
;  StrLength  - Number of bytes to scan for token.
;
; RETURN:
;
;  SI - Offset into string where token was found or RC_FAILURE
;       if error occurred.
;
;******************************************************************************
cProc StrToken,<FAR, PUBLIC>
   ParmW StrSeg
   ParmW StrOffset
   ParmB Token
   ParmW StrLength
cBegin

      pushf                            ; Save the flags.
      push  cx
      push  es
      push  di
      cld                              ; Scan in the forward direction.

      cmp   StrSeg, 0h                 ; Check for a bad segment
      je    StrTokenError              ;  and exit if zero.

      mov   es, StrSeg                 ; Prepare the parameters.
      mov   di, StrOffset

      mov   al, Token                  ; Set up token for scan.

      mov   cx, StrLength              ; Set up CX for count.

repne scasb                            ; Do the scan thing.
      je    TokenFound                 ; Zero flag will be set if token found.

StrTokenError:

      mov   si, RC_FAILURE             ; Otherwise, we did not find the token.
      jmp   StrTokenExit

TokenFound:

      dec   di                         ; Back up one to the actual token.
      mov   si, di                     ; Place the results into the return var.

StrTokenExit:
      pop   di
      pop   es
      pop   cx
      popf
cEnd

;******************************************************************************
;
; FUNCTION: StrLen - Calculate length of a string.
;
; PARAMETERS:
;
;  StrSeg     - Segment of string used.
;  StrOffset  - Offset of string used.
;
; RETURN:
;
;  SI - Length of the string. (NOTE: This string must be a NULL terminated
;       string, otherwise unknown behaviour may become prevelent).
;
;       NOTE: If error occurs, SI will be RC_FAILURE.
;
;******************************************************************************
cProc StrLen,<FAR, PUBLIC>
   ParmW StrSeg
   ParmW StrOffset
cBegin

      pushf                            ; Save the flags.
      push  di                         ; Save String index.
      cld                              ; Scan in the forward direction.

      ;========================================================================
      ; Push the parameters for next call.
      ;========================================================================
      cCall StrToken <StrSeg, StrOffset, 0h, 0FFFFh>
                                       ; Go lookin' for that NULL; SI will
                                       ;  contain offset.
      cmp   si, RC_FAILURE
      je    StrLenExit

      sub   si, StrOffset              ; Subtract start from finish.

StrLenExit:

      pop   di
      popf
cEnd

;******************************************************************************
;
; FUNCTION: StrCmp - Compare two strings.
;
; PARAMETERS:
;
;  S1Seg     - Segment of string 1 to compare.
;  S1Offset  - Offset of string 1 to compare (ASCIIZ).
;  S2Seg     - Segment of string 2 to compare.
;  S2Offset  - Offset of string 2 to compare (ASCIIZ).
;
; RETURN:
;
;  AX - RC_SUCCESS if sucess.
;       RC_FAILURE if error condition occurs.
;
;******************************************************************************
cProc StrCmp,<FAR, PUBLIC>
   ParmW S1Seg
   ParmW S1Offset
   ParmW S2Seg
   ParmW S2Offset
cBegin

      push  ds                         ; Save segment values.
      push  es

      cld                              ; Scan in the forward direction.

      ;========================================================================
      ; We need a string length to set the loop count. The loop count
      ; assumes the length of the first string; if the strings are
      ; different in length then the will not be equal, anyway.
      ; Get string length. Function call will automatically place length
      ; into CX.
      ;========================================================================
      cCall StrLen <S1Seg, S1Offset>

      cmp   si, RC_FAILURE
      je    StrCmpError

      mov   cx, si                     ; Set loop count to string length.

      mov   ds, S1Seg                  ; Setup registers for byte compare.
      mov   si, S1Offset
      mov   es, S2Seg
      mov   di, S2Offset

repe  cmpsb                            ; Do the byte compare and exit when
      jne   StrCmpNotEqual             ;  not equal.

      mov   si, TRUE
      jmp   StrCmpExit

StrCmpNotEqual:

      mov   si, FALSE
      jmp   StrCmpExit

StrCmpError:

      mov   si, FALSE

StrCmpExit:

      pop   es                         ; Restore segment values.
      pop   ds

cEnd

;******************************************************************************
;
; FUNCTION: StrCopy - Copies one string to another and NULL terminates
;                     the destination.
;
; PARAMETERS:
;
;  SrcSeg - Segment of source string.
;
;  SrcOffset - Offset to SOURCE string for copy operation.
;     (This must be a null terminated string! [ASCIIZ])
;
;  DestSeg - Segment of destination string.
;
;  DestOffset - Pointer to DESTINATION string for the copy operation.
;     (No consideration for sufficient memory for the copy is made!!)
;
; RETURN: AX - Indicates RC_SUCCESS or RC_FAILURE.
;
;******************************************************************************
cProc StrCopy,<FAR, PUBLIC>
   ParmW SrcSeg
   ParmW SrcOffset
   ParmW DestSeg
   ParmW DestOffset
cBegin

      pushf                            ; Save the flags.
      push  es                         ; Save the environment.
      push  di
      push  ds
      push  si
      push  cx
      cld                              ; Index in the forward direction.

      cmp   SrcSeg, 0h                 ; Check for a bad segment
      je    StrCopyError               ;  and exit if zero.

      cmp   DestSeg, 0h                ; Check for a bad segment
      je    StrCopyError               ;  and exit if zero.

      cCall StrLen <SrcSeg, SrcOffset> ; Get string length.

      cmp   si, RC_FAILURE
      je    StrCopyError

      mov   cx, si                     ; Set loop count to string length.

      mov   ds, SrcSeg                 ; Prepare the registers for string copy.
      mov   si, SrcOffset

      mov   es, DestSeg
      mov   di, DestOffset

rep   movsb

      mov   BYTE PTR es:[di], 0h       ; Place a NULL terminator at the
                                       ;  end of the destination string.
      mov   ax, RC_SUCCESS
      jmp   StrCopyExit

StrCopyError:

      mov   ax, RC_FAILURE

StrCopyExit:

      pop   cx
      pop   si                         ; Restore the environment.
      pop   ds
      pop   di
      pop   es
      popf                             ; Restore the flags.
cEnd


;******************************************************************************
;
; FUNCTION: StrCat - Concatenate the SOURCE string onto the DESTINATION
;     string.
;
; PARAMETERS:
;
;  SrcSeg - Segment of source string.
;
;  SrcOffset - Offset to SOURCE string for copy operation.
;     (This must be a null terminated string! [ASCIIZ])
;
;  DestSeg - Segment of destination string.
;
;  DestOffset - Pointer to DESTINATION string for the copy operation.
;     (No consideration for sufficient memory for the copy is made!!)
;
; RETURN: AX - Indicates RC_SUCCESS or RC_FAILURE.
;
;******************************************************************************
cProc StrCat,<FAR, PUBLIC>
   ParmW SrcSeg
   ParmW SrcOffset
   ParmW DestSeg
   ParmW DestOffset
cBegin

      cCall   StrLen <DestSeg, DestOffset>

      cmp     si, RC_FAILURE
      je      StrCatExit

      add     si, DestOffset

      cCall   StrCopy <SrcSeg, SrcOffset, DestSeg, si>

      cmp     ax, RC_FAILURE
      je      StrCatExit

      mov     ax, RC_SUCCESS

StrCatExit:

cEnd

;******************************************************************************
;
; FUNCTION: GetDOSEnvVar
;
; PARAMETERS:
;
;  VarNameSeg - Segment of the Environment Variable name to look for.
;
;  VarNameOffset - Offset of the Environment Variable name to look for.
;
;  DestSeg - Segment of the string buffer to recieve the DMQS path string.
;
;  DestOffset - Offset of the string buffer to recieve the DMQS path string.
;
; RETURN:
;
;  AX - RC_SUCCESS (If DOS Environment Variable was found).
;       RC_FAILURE (If DOS Environment Variable was NOT found).
;
;******************************************************************************
cProc GetDOSEnvVar,<FAR, PUBLIC>
   ParmW VarNameSeg
   ParmW VarNameOffset
   ParmW DestSeg
   ParmW DestOffset

   LocalW PSPSegment
   LocalW DOSEnvSeg
   LocalW NextString
   LocalW EnvVarValue
cBegin

      push  ds
      push  es

      mov   ax, SEG EnvVarBuffer       ; Line up to use our data area.
      mov   ds, ax
      mov   es, ax

      mov   ah, 62h                    ; Make DOS interrupt call to obtain
      int   21h                        ;  the PSP segment in BX.
      mov   PSPSegment, bx

      mov   es, PSPSegment
      mov   ax, WORD PTR es:[DOS_ENV_SEG_OFFSET]
      mov   DOSEnvSeg, ax
      mov   NextString, 0h             ; Start scanning at the beginning of
                                       ;  the environment string.
TestNextEnvVar:

      ;========================================================================
      ; Get the next environment variable string.
      ;========================================================================
      cCall StrToken <DOSEnvSeg, NextString, 0h, 0FFFFh>
                                       ; Go lookin' for that NULL; BX will
                                       ;  contain offset.

      sub   si, NextString             ; SI contains offset in buffer of
                                       ;  next NULL.

      cmp   si, 0h                     ; If 0 then NULL is first byte
                                       ;  encountered.

      je    NoMoreEnvVars              ; See if we encountered a NULL
                                       ;  immediately after the last NULL.
                                       ;  If so, then we are at the end of
                                       ;  the DOS Env Variable string.

      ;========================================================================
      ; Copy the next DOS environment variable into a local buffer for
      ; processing.
      ;========================================================================
      mov   si, OFFSET EnvVarBuffer
      cCall StrCopy <DOSEnvSeg, NextString, ds, si>

      ;========================================================================
      ; Position ourselves at the next string after the NULL terminator.
      ;========================================================================
      cCall StrLen <DOSEnvSeg, NextString>

      add   NextString, si             ; Calculate the offset of the next
                                       ;  environment string.
      inc   NextString                 ; Skip over the NULL terminator.

      ;========================================================================
      ; Look for the EQUAL character to analyze the environment variable name.
      ;========================================================================
      mov   si, OFFSET EnvVarBuffer
      cCall StrToken <ds, si, '=', 0FFFFh>

      cmp   si, RC_FAILURE             ; If no EQUAL sign found then this is
      je    TestNextEnvVar             ;  not an environment variable! This
                                       ;  condition should never occurr, but
                                       ;  let's make sure for good coding's
                                       ;  sake.

      mov   BYTE PTR ds:[si], 0h       ; Place a NULL terminator in place of
                                       ;  the EQUAL sign.

      mov   EnvVarValue, si            ; Save offset of environment variable
      inc   EnvVarValue                ;  string for later use.

      ;========================================================================
      ; Compare the environment variable name with the one we are looking
      ; for and see if there is a match.
      ;========================================================================
      mov   si, OFFSET EnvVarBuffer
      cCall StrCmp <VarNameSeg, VarNameOffset, ds, si>

      cmp   si, TRUE
      jne   TestNextEnvVar

DOSEnvVarFound:

      ;========================================================================
      ; Copy the found DMQS path into the callers string buffer.
      ;========================================================================
      cCall StrCopy <ds, EnvVarValue, DestSeg, DestOffset>

      mov   ax, RC_SUCCESS
      jmp   GetDOSEnvVarExit

NoMoreEnvVars:

      mov   ax, RC_FAILURE

GetDOSEnvVarExit:

      pop   es
      pop   ds

cEnd

sEnd CODE
end
