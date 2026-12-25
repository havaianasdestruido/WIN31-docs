;/*
; *   Windows Calendar
; *   Copyright (c) 1985 by Microsoft Corporation, all rights reserved.
; *   Written by Mark L. Chamberlin, consultant to Microsoft.
; *
;*/

;
; CALLIB.ASM - Assembly language routines for Window's Calendar.
;

include cmacros.inc

createSeg   _CAL2,CAL2,byte,public,CODE

sBegin    CAL2
assumes   CS,CAL2
assumes   DS,DATA

;
; **** FDosDelete - delete the specified disk file.  Return TRUE (1)
;      if file is successfully deleted, FALSE (0) if not.
;
cProc     FDosDelete, <PUBLIC, FAR>, <si, di>
          parmW  <szFileName>

cBegin
          mov     dx,szFileName
          mov     ah,41h
          int     21h
          mov     ax,1             ;Assume success.
          jnc     delfin
          xor     ax,ax            ;Error - return FALSE.
delfin:
cEnd


;
; **** FDosRename - rename the specified disk file.  Return TRUE (1)
;      if file is successfully renamed, FALSE (0) if not.
;
cProc     FDosRename, <PUBLIC, FAR>, <si, di>
          parmW  <szOld, szNew>

cBegin
          mov     dx,szOld    ;DS:DX = old file descriptor.
          push    ds          ;ES:DI = new file descriptor.
          pop     es
          mov     di,szNew
          mov     ah,56h
          int     21h
          mov     ax,1        ;Assume success, return TRUE.
          jnc     renfin
          xor     ax,ax       ;Error - return FALSE.
renfin:
cEnd


;
; **** GetCurDrive - return the current drive.
;
cProc     GetCurDrive, <PUBLIC, FAR>, <si, di>
cBegin
          mov     ah,19h
          int     21h
          add     al,"A"
          mov     ah,0
cEnd

sEnd      CAL2
          END
