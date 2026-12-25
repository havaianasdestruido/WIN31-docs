;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: BITBLT.INC                                                      ;
;                                                                        ;
;------------------------------------------------------------------------;
; 03/27/91      Removed ref to PatternBuf       - MAD                    ;
; 06/07/91      MAD                                                      ;
;------------------------------------------------------------------------;
        parmD   lpDstDev                ;pointer to destination's PDEVICE
        parmW   DstxOrg                 ;X-origin on destination bitmap
        parmW   DstyOrg                 ;Y-origin on destination bitmap
        parmD   lpSrcDev                ;pointer to source's PDEVICE
        parmW   SrcxOrg                 ;X-origin on source bitmap
        parmW   SrcyOrg                 ;Y-origin on source bitmap
        parmW   xExt                    ;length in X
        parmW   yExt                    ;length in Y
        parmD   Rop                     ;tertiary raster operation code
        parmD   lpPBrush                ;pointer to physical brush
        parmD   lpDrawMode              ;pointer to DRAWMODE data structure

        localV  BBltSrcVars,%(SIZE BBltStkVars)
        localV  BBltDstVars,%(SIZE BBltStkVars)
        localW  AllowedScans
        localW  firsttime
        localW  BBflags
        localW  GSPflags
        localW  num_scans_this_pass
        localW  transfer_type
        localW  transfer_size
        localD  GSPTempAddr
        localW  OurColorFormat
        localW  DestIsBigger
        localW  OurPalMod
;
        localD  BLTProcAddr             ;
        localD  DstBitmapAddr           ;
        localD  SrcBitmapAddr           ;
        localD  ResultBitmapAddr        ;
        localD  HostBitmapAddr          ;
        localD  GSPBitmapAddr           ;
        localW  StackLocationSave       ;
        localW  ParseStringOffset       ;
        localW  ParseStringLength       ;
        localW  BackgroundColour        ;
        localW  ForegroundColour        ;
        localW  BrushBackgroundColour   ;
        localW  BrushForegroundColour   ;
        localW  AllowedScanlines        ;
        localW  SrcBytesPerLine         ;
        localW  DstBytesPerLine         ;
        localW  SrcPitch                ;
        localW  DstPitch                ;
        localW  xOrgSave                ;
        localW  GSPyCoordinate          ;
        localW  DstxExt                 ;
        localW  DstyExt                 ;
        localW  SrcxOrgByteOffset       ;
        localW  DstxOrgByteOffset       ;
        localW  SrcxEndByteOffset       ;
        localW  DstxEndByteOffset       ;
        localW  SrcxOrgBitOffset        ;
        localW  DstxOrgBitOffset        ;
        localW  SrcLineIncrement        ;
        localW  DstLineIncrement        ;
        localW  SrcScanlinesPerSeg      ;
        localW  DstScanlinesPerSeg      ;
        localW  SrcScanlinesLeftInSeg   ;
        localW  DstScanlinesLeftInSeg   ;
        localW  DstFirstByteMask        ;
        localW  DstLastByteMask         ;
        localW  InnerLoopCount          ;
        localW  NibbleMask              ;
        localW  LineLoopStartAddr       ;
        localW  MemManSrcyExt           ;
        localW  MemManDstyExt           ;
        localW  StretchMode             ;
        localW  BrushCounter            ;
        localB  BoardBltFlags           ;
        localB  DstBitmapType           ;
        localB  SrcBitmapType           ;
        localB  SrcColourFormat         ;
        localB  DstColourFormat         ;
        localB  BrushRotateFactor       ;
        localB  DstxEndBitOffset        ;
        localB  SrcxEndBitOffset        ;
        localB  BrushStyle              ;
        localW  SrcSegmentAdjust
        localW  DstSegmentAdjust
        localW  NibbleMask2
        localW  CP_PatStart
        localW  CP_yStart
        localW  CP_xStart
        localW  CP_XCount
        localW  CP_Offset
        localV  TempPBrush,78
        
