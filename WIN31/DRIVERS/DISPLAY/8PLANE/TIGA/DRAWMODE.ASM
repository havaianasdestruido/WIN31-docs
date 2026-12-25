;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: DRAWMODE.ASM                                                    ;
;                                                                        ;
;  This module contains code fragments for binary raster ops.            ;
;  A table of entry points to this fragments is defined here:            ;
;                                                                        ;
;  DrawModeTbl     - Table of pointers to code fragments                 ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  03/27/91 - Scrapped OUTPUT segment                                    ;
;------------------------------------------------------------------------;
page            ,132
title           Binary Raster Operations
.286c
;
;
.xlist
include         CMACROS.INC
.list

sBegin          Code
assumes         cs,Code


;
;This code is used by the memory scanline and polyline drawing code as well
;as the pixel drawing routine.
;
;
;       Entry:  AL = current pen
;               AH = destination



DDx:                                    ;D = 0
        xor     al,al
DDxEnd:
        ret
        db      5 dup(90h)


DPna:                                   ;D = D AND (NOT P)
        not     al
        and     al,ah
DPnaEnd:
        ret
        db      3 dup(90h)


Pn:                                     ;D = NOT P
        not     al
PnEnd:
        ret
        db      5 dup(90h)



PDna:                                   ;D = (NOT D) AND P
        not     ah
        and     al,ah
        not     ah
PDnaEnd:
        ret
        nop


D:                                      ;D = D   (I hope nobody ever uses this)
        mov     al,ah
DEnd:
        ret
        db      5 dup(90h)



Dn:                                     ;D = NOT D
        mov     al,ah
        not     al
DnEnd:
        ret
        db      3 dup(90h)



DPx:                                    ;D = D XOR P
        xor     al,ah
DPxEnd:
        ret
        db      5 dup(90h)



DPxn:                                   ;D = NOT (D XOR P)
        xor     al,ah
        not     al
DPxnEnd:
        ret
        db      3 dup(90h)



DPa:                                    ;D = D AND P
        and     al,ah
DPaEnd:
        ret
        db      5 dup(90h)



DPan:                                   ;D = NOT (D AND P)
        and     al,ah
        not     al
DPanEnd:
        ret
        db      3 dup(90h)



DPno:                                   ;D = (NOT P) OR D
        not     al
        or      al,ah
DPnoEnd:
        ret
        db      3 dup(90h)



PDno:                                   ;D = (NOT D) OR P
        not     ah
        or      al,ah
        not     ah
PDnoEnd:
        ret
        nop


DPo:                                    ;D = D OR P
        or      al,ah
DPoEnd:
        ret
        db      5 dup(90h)



DPon:                                   ;D = NOT (D OR P)
        or      al,ah
        not     al
DPonEnd:
        ret
        db      3 dup(90h)



DDxn:                                   ;D = 1
        mov     al,0FFH
DDxnEnd:
        ret
        db      5 dup(90h)



P:                                      ;D = P action routine
PEnd:
        ret
        db      7 dup(90h)



;       The drawing mode table contains the starting address of the code
;       template for each drawing mode.
public  DrawModeTbl
DrawModeTbl     label   word

        dw      DDx                     ;D = 0
        dw      DPon                    ;D = NOT (D OR P)
        dw      DPna                    ;D = D AND (NOT P)
        dw      Pn                      ;D = NOT P
        dw      PDna                    ;D = (NOT D) AND P
        dw      Dn                      ;D = NOT D
        dw      DPx                     ;D = D XOR P
        dw      DPan                    ;D = NOT (D AND P)
        dw      DPa                     ;D = D AND P
        dw      DPxn                    ;D = NOT (D XOR P)
        dw      D                       ;D = D
        dw      DPno                    ;D = (NOT P) OR D
        dw      P                       ;D = P
        dw      PDno                    ;D = (NOT D) OR P
        dw      DPo                     ;D = D OR P
        dw      DDxn                    ;D = 1

sEnd    Code
end
