;/*
; *   Windows Calendar
; *   Copyright (c) 1985 by Microsoft Corporation, all rights reserved.
; *   Written by Mark L. Chamberlin, consultant to Microsoft.
; *
;*/

;
; CALDT.ASM - Assembly language routines for Window's Calendar.
;

include cmacros.inc

d3        struc
          wMonth          dw  ?
          wDay            dw  ?
          wYear           dw  ?
d3        ends


assumes   CS,CODE
assumes   DS,DATA

sBegin    CODE

;
; **** ReadClock
; Note - preserve SI and DI since we cannot be sure that they will not
; be changed by the DOS calls, and the C Compiler uses them for register
; variables (so callers of ReadClock may be using these registers and therefore
; need them preserved).
;
cProc     ReadClock, <PUBLIC, FAR>, <si, di>
          parmW  <pd3, ptm>

cBegin
          call      getdat              ;Read date from system.
          mov       ah,2ch              ;Read time from system.
          int       21h
          mov       al,60               ;tm = 60 * hour + minute.
          mul       ch
          add       al,cl
          adc       ah,0
          mov       bx,ptm
          mov       [bx],ax
          or        ch,cl               ;Less than one minute after
                                        ;midnight?
          jne       timdatex            ;No.
          call      getdat              ;Yes, refetch the date to be sure
                                        ;the time and date are for the same
                                        ;same day.

timdatex:
cEnd

getdat:
          mov       ah,2ah
          int       21h
          mov       bx,pd3
          xor       ah,ah
          mov       al,dh
          dec       al
          mov       [bx].wMonth,ax
          mov       al,dl
          dec       al
          mov       [bx].wDay,ax
          sub       cx,1980
          mov       [bx].wYear,cx
          ret


; little routine to allow to unsigned ints to be multiplied
; into a long. 26-Oct-1987. davidhab.
cProc mylmul,<PUBLIC,FAR>
    parmW   int1
    parmW   int2
cBegin
    mov     ax,int1
    mov     dx,int2
    mul     dx
cEnd

sEnd      CODE
          END
