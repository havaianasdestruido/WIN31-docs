;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: CHECKCUR.ASM                                                    ;
;                                                                        ;
;  This module contains functions associated with cursor. The following  ;
;  routines are defined here:                                            ;
;                                                                        ;
;  CheckCursor() - Dummy stub function since cursor is updated by engine ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;------------------------------------------------------------------------;
page            ,132
title           Check Cursor Routine
;
.xlist
include         CMACROS.INC
.list
;
page +
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
cProc           CheckCursor,<FAR,PUBLIC>
cBegin
cEnd
;
sEnd            Code
end
