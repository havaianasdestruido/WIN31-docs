;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: OUTPUT.INC                                                      ;
;                                                                        ;
;------------------------------------------------------------------------;
; 03/07/91 - Local var Rop2 changed to lRop2 - JGL                       ;
; 03/27/91 - Removed ref to PatternBuf       - MAD                       ;
; 04/10/91 - Added field for MemScanline     - MAD                       ;
;------------------------------------------------------------------------;
        parmD   lpDstDev                ;ptr to dst device (screen or bm)
        parmW   Style                   ;Output operation
        parmW   Count                   ;# of points
        parmD   lpPoints                ;ptr to point list
        parmD   lpPPen                  ;ptr to physical pen
        parmD   lpPBrush                ;ptr to physical brush
        parmD   lpDrawMode              ;ptr to drawmode struct
        parmD   lpClipRect              ;ptr to cliprect (or NULL)
;
        localD  lpLocPBrush
        localW  OutputFillStyle
        localW  OutputFillParamSize
        localW  lRop2
        localW  DstxOrg
        localW  DstyOrg
        localW  xExt
        localW  yExt
     


   localW  LineError
        localW  LineIncrement
        localW  yCoordinate
        localW  X1
        localW  Y1
        localW  X2
        localW  Y2
        localW  deltaX
        localW  deltaY
        localW  HugeBitmapFlag
        localW  ScanlinesPerSegment
        localW  StartingBitmapSeg
        localW  BytesPerLine
        localW  RoutineAddress
        localW  BackgroundColour
        localW  ForegroundColour
        localB  BrushStyle
        localB  DstColourFormat
        localB  LocalBoardColourFormat
        localB  RunningBitMask
        localB  BrushPenFlags
        localV  RectPoints,8
        localV  LocalPBrush,10
if      new_scanlines
        localD  HostScanAddr
        localD  GspDestAddr
        localW  dssave                      ;Also PenStyle in POLYLINE.ASM
        localW  FPRop2
endif
if      new_output
        localW  RetAddr
endif

        localB  visible
        localB  sum1
        localB  sum2
        localB  iflag

