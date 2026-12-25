;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1992 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: MOVE.ASM                                                        ;
;                                                                        ;
;  This module contains functions associated with cursor. The following  ;
;  routines are defined here:                                            ;
;                                                                        ;
;  MoveCursor() - Move hardware cursor to requested location             ;
;------------------------------------------------------------------------;
;  09/15/89 - Original Version written                               JGL ;
;  08/19/91 - added break_cursor conditional code                    JGL ;
;------------------------------------------------------------------------;
break_cursor    equ     0
;
.xlist
include         debug.inc
include         cmacros.inc
include         tiga.inc
.list
;
externFP        _set_curs_xy            
;
sBegin  Code
assumes cs,Code
assumes ds,Data

cProc   MoveCursor,<PUBLIC,FAR>,<si,di>
        parmW   absX
        parmW   absY
cBegin
if      cursor_trace
        push    ax
        mov     ax,0e00h+techar_movecur
        int     10h
        pop     ax
endif
if break_cursor
        mov     ax,absX
        mov     bx,absY
        or      ax,ax
        jnz     nobreak
        or      bx,bx
        jnz     nobreak
        int     1
nobreak:
        push    bx
        push    ax
        cCall   _set_curs_xy                    ;
        add     sp,4                            ;fix the stack
else
        push    absY                            ;
        push    absX                            ;
        cCall   _set_curs_xy                    ;
        add     sp,4                            ;fix the stack
endif
MCExit:
cEnd
sEnd    Code
end
