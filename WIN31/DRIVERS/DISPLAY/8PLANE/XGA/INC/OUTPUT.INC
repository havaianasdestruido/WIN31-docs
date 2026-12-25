; Revisions:
;   wet01   91-06-02    Added local variables for use of OUTPUT1.ASM
;
        parmD   lpDstDev                ;--> to the destination
        parmW   Style                   ;Output operation
        parmW   Count                   ;# of points
        parmD   lpPoints                ;--> to a set of points
        parmD   lpPPen                  ;--> to physical pen
        parmD   lpPBrush                ;--> to physical brush
        parmD   lpDrawMode              ;--> to a Drawing mode
        parmD   lpClipRect              ;--> to a clipping rectangle if <> 0
;
        localW  sRop2
        localW  xExt
        localW  yExt
        localW  yCoordinate
        localW  X1
        localW  Y1
        localW  X2
        localW  Y2
        localW  HugeBitmapFlag
        localW  ScanlinesPerSegment
        localW  StartingBitmapSeg
        localW  BytesPerLine
        localB  RunningBitMask
        localB  PenColour
        localB  BrushStyle
        localB  BandFlags
        localB  OutlinePlane
        localB  ColourFormat
        localB  NibbleMask
        localW  sTempXCoord             ;Temp storage area for X coord
        localW  sTempYCoord             ;Temp storage area for Y coord
        localD  sInterpPoint            ;Interpolation point
        localB  sFgColour               ;Foreground colour
        localB  sClipIsScreen           ;Identify if clip rect = screen
        localB  X_major                 ;Indicates whether line is X major
        localW  Incr1                   ;Line algorithm increment term 1
        localW  Incr2                   ;Line algorithm increment term 2
        localW  ErrorTerm               ;Running error term
        localW  DrawLastPel             ;First/Last pel nul flag
        localW  X_Step                  ;Direction to step in X
        localB  sBgColour               ;Background colour
        localB  sOpaqueFlag             ;Opaque flag
        localV  sRectPoints,20          ;Local point store for rectngle+polygon
IF WIN3
ELSE
        localB  sClosed                 ;Polygon closed/open flag
        localD  sLocalScissorEnable     ;Polygon's local copy of ScissorEnable
        localD  sPixelOp                ;Polygon's local pixel op store
        localD  sLocalPointer           ;Local pointer to brush or pen
        localW  sLocalPen               ;Local pen structure ( solid only )
        localD  sLocalDrawMode          ;Local pointer to sRop2
        localW  sLocalRop               ;Local rop code ( XOR )
ENDIF
        localB  sDestCardBitsPixel      ;Bpp in card format
        localW  sPixelBufferWidth       ;Width of aligned buffer in pixel
        localW  sDestByteWidth          ;Width of aligned buffer in bytes
        localD  sLocalBasePtr           ;Base ptr for map B ( mem scanlines )
        localB  sBandingRequired        ;Flag to say if we need banding
        localW  sWidthToGo              ;Number of pixels left to process ( MSc)
        localW  sLocalPatX              ;Local copies of the pattern offsets
        localW  sLocalPatY              ; held in the brush structure
        localW  SegmentToUse            ;Segment to use in memory polylines code
        localB  sBgMono                 ;<wet01> - Added for OUTPUT1.ASM
        localB  sFgMono                 ;<wet01> - Added for OUTPUT1.ASM
