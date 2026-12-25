;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: ROBJECT.INC                                                     ;
;                                                                        ;
;------------------------------------------------------------------------;
; Updated: 08/27/91 - JGL                                                ;
;------------------------------------------------------------------------;
        parmD   lpDevice
        parmW   Style
        parmD   lpInObj
        parmD   lpOutObj
        parmD   lpPatternOrigin
;
        localB  LocalColourFormat
        localB  DstBitmapType
        localW  OurWriteEnable
        localV  lMPBrush,78
        localV  lMPBrush,13
