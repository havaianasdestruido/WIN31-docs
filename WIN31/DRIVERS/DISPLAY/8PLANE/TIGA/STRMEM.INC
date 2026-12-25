;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STRMEM.INC                                                      ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/89                                                               ;
;------------------------------------------------------------------------;
        parmD   lpDstDev
        parmW   DstxOrg
        parmW   DstyOrg
        parmD   lpClipRect
        parmD   lpString
        parmW   Count
        parmD   lpFontInfo
        parmD   lpDrawMode
        parmD   lpTextForm
        parmD   lpCharWidths
        parmD   lpOpaqueRect
        parmW   Options
;
        localD  DstBitmapAddr
        localW  npCharWidth
        localW  DstScanlinesLeftInSeg
        localW  DstScanlinesPerSeg
        localW  DstBytesPerLine
        localW  FirstChar
        localW  LastChar
        localW  BreakChar
        localW  DefaultChar
        localW  StackLocationSave
        localW  CompiledStringAddr
        localW  SrcFontHeight
        localW  DstFontHeight
        localW  yClipOffset
        localW  CharCount
        localW  CharLoopCounter
        localW  BreakExtra
        localW  BreakErr
        localW  BreakRem
        localW  BreakCount
        localW  CharExtra
        localW  InnerLoopCount
        localW  DstFirstByteMask
        localW  DstLastByteMask
        localW  DstxEndByteOffset
        localW  DstxOrgByteOffset
        localB  DstxOrgBitOffset
        localB  BackgroundColour
        localB  ForegroundColour
        localB  DstColourFormat
        localB  BreakHandlingFlag
        localB  OpaqueTextFlag
        localB  CharIsBreakCharFlag
        localB  NibbleMask
        localV  OurClipRect,8
        localV  OurOpaqueRect,8
        localV  OurBoundingBox,8

        localW  DstSegmentAdjust
        localW  SrcFontWidth
        localB  smBigFont

