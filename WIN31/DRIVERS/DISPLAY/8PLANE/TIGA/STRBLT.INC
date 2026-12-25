;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STRBLT.INC                                                      ;
;                                                                        ;
;------------------------------------------------------------------------;
; 03/20/91 - Added variables for new architecture- Jeffrey Ort           ;
; 04/19/91 - New local var, lCount for use in LoadFont - JGL             ;
;------------------------------------------------------------------------;
        parmD   lpDstDev
        parmW   DstxOrg
        parmW   DstyOrg
        parmD   lpClipRect
        parmD   lpString
        parmW   Count
        parmD   lpFont
        parmD   lpDrawMode
        parmD   lpTextForm
        parmD   lpCharWidths
        parmD   lpOpaqueRect
        parmW   Options
;
        localD  lpPBrush
        localW  FontHeight
        localW  FontAverageWidth
        localW  FontMaxWidth
        localW  FixedFontWidth
        localW  xExt
        localW  LocDstxOrg
        localW  CMSDstxOrg
        localW  CMSDstyOrg
        localW  PropSpaceFlag
        localW  BreakExtra
        localW  BreakErr
        localW  BreakRem
        localW  BreakCount
        localW  CharExtra
        localW  yCoordinate
        localW  CharWidthTableSize
        localW  FontBitmapAddress
        localW  BackgroundColour
        localW  ForegroundColour
        localB  DstType
        localB  DefaultChar
        localB  FirstChar
        localB  BreakChar
        localB  LastChar
        localB  OpaqueFlag
        localV  MinimumClipRect,8
        localV  OurOpaqueRect,8
        localD  xlate_draw_mode
	localW	CurrentIndex
	localW	CurrentWidth
	localW	CharCode
	localW	WidthBytes
	localW	lCount    
    localW      lfNewSelector
    localW      StrColouryCoordinate
    localW      ClippedY
    localB      lfBigFont
    localW      lfMaxSize
