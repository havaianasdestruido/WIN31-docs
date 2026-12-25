;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STUBS.ASM                                                       ;
;                                                                        ;
;  This module contains stubs for unimplemented GDI features:            ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  DeviceBitmap() -                                                      ;
;  SetAttribute() -                                                      ;
;  DeviceMode()   -                                                      ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;------------------------------------------------------------------------;
page            ,132
title           Unimplemented GDI Feature Stubs
;
.xlist
include         CMACROS.INC
.list
;
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
;       In MS-WINDOWS 2.0, there are a number of unimplemented GDI calls to
;the device driver.  The GDI expects the device driver to return these calls
;to it with an appropriate return code.  This file simply exists to do that
;task in a convenient and non-intrusive manner.
;
subttl          DeviceBitmap Function
page +
cProc           DeviceBitmap,<FAR,PUBLIC,WIN,PASCAL>
        parmD   lpDstDev
        parmW   Command
        parmD   lpBitmap
        parmD   lpBits
cBegin
        xor     ax,ax                   ;return failure return code
cEnd                                    ;and return to caller
;
;
subttl          SetAttribute Function
page +
cProc           SetAttribute,<FAR,PUBLIC,WIN,PASCAL>
        parmD   lpDstDev
        parmW   StateNum
        parmW   Index
        parmW   Attribute
cBegin
        xor     ax,ax                   ;return failure return code
cEnd                                    ;and return to caller
;
;
cProc   DeviceMode,<FAR,PUBLIC,WIN,PASCAL>
;
        parmW   hWnd
        parmW   hInst
        parmD   lpDeviceType
        parmD   lpOutputFile
;
cBegin  DeviceMode
        mov     ax,-1                   ;Show success
cEnd    DeviceMode
;
;
sEnd            Code
end
