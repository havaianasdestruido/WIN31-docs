;****************************************************************************
;
; dosdir.asm - IsDir() and support functions, stolen from dos.asm
;
;              Copyright (c) Microsoft Corporation 1989-1991
;              Microsoft Confidential
;              All Rights Reserved.
;
;****************************************************************************

; CMacros.inc options:
?PLM = 0                   ; C calling convention, not Pascal
?WIN = 0                   ; no Windows prolog\epilog code
; CMacros.inc memory model assumed to be set on command line.

include cmacros.inc

COLON         equ ':'
PATH_SEP      equ '\'
NOT_SUPPORTED equ 2h       ; Return code from IsDeviceRemote function.
REMOTE        equ 3h       ; Return code for remote drive found.
TRUE          equ 1h       ; TRUE Definition
FALSE         equ 0h       ; False Definition.

FARPOINTER struc
         off   dw ?
         sel   dw ?
FARPOINTER ends

;=============================================================================

sBegin CODE
assumes CS, CODE
assumes DS, DATA

;----------------------------------------------------------------------------
;
; GetCurDrive() - returns current drive in AX
;                 (0 --> A, 25 --> Z)
;
;----------------------------------------------------------------------------

cProc GetCurDrive, <PUBLIC>

cBegin
         mov   ah, 19h              ; Get Current Drive
         int   21h
         xor   ah, ah               ; Zero out AH
cEnd


;----------------------------------------------------------------------------
;
; GetCurDir() - puts current directory in space pointed to by lpszDest
;
;----------------------------------------------------------------------------

cProc GetCurDir, <PUBLIC>, <DS, SI, DI>

ParmD lpszBuf

cBegin
         cCall GetCurDrive
         mov   si, ax               ; SI = Current drive

         les   di, lpszBuf          ; ES:DI = lpDest
         push  es
         pop   ds                   ; DS:DI = lpDest
         cld
         mov   ax, si               ; AX = Current drive
         inc   al                   ; Convert to logical drive number
         mov   dl, al               ; DL = Logical Drive Number
         add   al, '@'              ; Convert to ASCII drive letter
         stosb
         mov   al, ':'
         stosb
         mov   al, '\'              ; Start string with a backslash
         stosb
         mov   byte ptr es:[di], 0  ; Null terminate in case of error
         mov   si, di               ; DS:SI = lpDest[1]
         mov   ah, 47h              ; Get Current Directory
         int   21h
         jc    GetCurDirExit        ; Skip if error
         xor   ax, ax               ; Return FALSE if no error

GetCurDirExit:
cEnd


;----------------------------------------------------------------------------
;
; SetDrive() - returns the number of drives in AX
;
;----------------------------------------------------------------------------

cProc SetDrive, <PUBLIC>

ParmW wDrive   ; A --> 0, Z --> 25

cBegin
         mov   dx, wDrive
         mov   ah, 0Eh            ; Set Current Drive
         int   21h
         sub   ah, ah             ; Zero out AH
cEnd


;----------------------------------------------------------------------------
;
; SetDir() - changes the current directory to that specified by lpszDirName,
;            returns 0 in AX if successful, non-0 if not successful
;
;----------------------------------------------------------------------------

cProc SetDir, <PUBLIC>, <DS, DI>

ParmD lpszDirName

LocalV pszCwd, 128

cBegin
         lds   dx, lpszDirName    ; DS:DX = lpDirName

         mov   bx, dx
         mov   ax, ds:[bx]
         cmp   ah, ':'
         jnz   NoDrive

         ; Convert drive letter to drive index.
         or    al, 20h
         sub   al, 'a'
         xor   ah, ah

         push  dx
         cCall SetDrive, <ax>
         pop   dx

         ; Check for drive-only specification.
         mov   di, dx
         cmp   BYTE PTR [di + 2], 0
         jne   ChDir

         ; Only drive specified.  Get current directory on that drive.
         lea   di, pszCwd         ; ds:di = pszCwd
         cCall GetCurDir, <di, ds>
         lea   dx, pszCwd

NoDrive:
ChDir:
         mov   ah, 3Bh            ; Change Current Directory
         int   21h
         jc    SetDirExit         ; Skip on error
         xor   ax, ax             ; Return 0 if successful

SetDirExit:
cEnd


;----------------------------------------------------------------------------
;
; IsDir() - returns 1 if the directory specified by pszDir is valid,
;           0 if not
;
;----------------------------------------------------------------------------

cProc IsDir, <PUBLIC>, <SI>

ParmD lpszDir FARPOINTER

LocalV pszCwd, 128

cBegin
         lea   si, pszCwd
         regptr lpszCurDir, ds, si
         cCall GetCurDir, <lpszCurDir>
         cCall SetDir, <lpszDir>
         or    ax, ax
         pushf
         cCall SetDir, <lpszCurDir>

         ; return TRUE (1) if SetDir returns 0, FALSE (0) otherwise

         xor   ax, ax
         popf
         jnz   IsDirExit
         inc   ax

IsDirExit:

cEnd

sEnd CODE

End

