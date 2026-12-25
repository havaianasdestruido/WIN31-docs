	page	,132
;---------------------------Module-Header-------------------------------;
; Module Name: ACCEL.INC
;
; Contains Code the struct definition and constante for the code moved from
; C to assembly to speed up the True type rasterizer.
;
; Created:  Wed 29-Aug-1990
; Author: Jean-Francois Peyroux [jeanp]
;
;         Copyright (c) Microsoft Corporation 1987, 1989
;
;         All Rights Reserved
;-----------------------------------------------------------------------;

XMOVED          equ         1
YMOVED          equ         2


ON_CURVE        equ         1
XSHORT          equ         2
YSHORT          equ         4
REPEAT_FLAGS    equ         8           ;repeat flag n times
SHORT_X_IS_POS  equ         10h         ;the short vector is positive
NEXT_X_IS_ZERO  equ         10h         ;the relative x coordinate is zero
SHORT_Y_IS_POS  equ         20h         ;the short vector is positive
NEXT_Y_IS_ZERO  equ         20h         ;the relative y coordinate is zero

NON_OVERLAPPING equ         10h         ;set to same value for all components
OVERLAP         equ         2           ;can not be the same as ON_CURVE

MAX_ELEMENTS    equ         2
TWILIGHTZONE    equ         0           ;The point storage
GLYPHELEMENT    equ         1           ;The actual glyph

; Control Codes

IF_CODE         equ         58h
ELSE_CODE       equ         1Bh
EIF_CODE        equ         59h
ENDF_CODE       equ         2dh
MD_CODE         equ         49h
NPUSHB_CODE     equ         40h
NPUSHW_CODE     equ         41h

PUSHB_START     equ         0b0h
PUSHB_END       equ         0b7h
PUSHW_START     equ         0b8h
PUSHW_END       equ         0bfh

; Function list

PREPROGRAM		EQU		0t
FONTPROGRAM		EQU		1t
MAXPREPROGRAMS		EQU		2t

; Error code

SFNT_DATA_ERR               equ         1400h
POINTS_DATA_ERR             equ         1401h
INSTRUCTION_SIZE_ERR        equ         1402h
CONTOUR_DATA_ERR            equ         1403h
GLYPH_INDEX_ERR             equ         1404h
BAD_MAGIC_ERR               equ         1405h
OUT_OF_RANGE_SUBTABLE       equ         1406h
UNKNOWN_COMPOSITE_VERSION   equ         1407h
CLIENT_RETURNED_NULL        equ         1408h
MISSING_SFNT_TABLE          equ         1409h

; Table index

sfnt_fontHeader             equ         0
sfnt_horiHeader             equ         1
sfnt_indexToLoc             equ         2
sfnt_maxProfile             equ         3
sfnt_controlValue           equ         4
sfnt_preProgram             equ         5
sfnt_glyphData              equ         6
sfnt_horizontalMetrics      equ         7
sfnt_charToIndexMap         equ         8
sfnt_fontProgram            equ         9
sfnt_Postscript             equ         10
sfnt_HoriDeviceMetrics      equ         11
sfnt_LinearThreeShold       equ         12
sfnt_Names                  equ         13
sfnt_OS2                    equ         14
sfnt_Vdmx 		    equ		15
sfnt_NUMTABLEINDEX          equ         16

;
;   Structure definitions
;

fnt_ElementType STRUC
    x                       DW      ?   ;The Points the Interpreter modifies
    y                       DW      ?   ;The Points the Interpreter modifies
    ox                      DW      ?   ;Old Points
    oy                      DW      ?   ;Old Points
    oox                     DW      ?   ;Old Unscaled Points, really ints
    ooy                     DW      ?   ;Old Unscaled Points, really ints
    onCurve                 DW      ?   ;indicates if a point is on or off the curve
    sp_                     DW      ?   ;Start points
    ep_                     DW      ?   ;End points
    flags_                  DW      ?   ;Internal flags, one byte for every point
    nc                      DW      ?   ;Number of contours
fnt_ElementType ENDS


fnt_pgmList STRUC
  Instruction       DW      ?
  Length_           DW      ?
fnt_pgmList ENDS


fnt_ScaleRecord       STRUCT
fixedScale		SDWORD		?
denom                   SWORD           ?
numer                   SWORD           ?
shift                   SWORD           ?
fnt_ScaleRecord       ENDS

fnt_ParameterBlock STRUC
  wTCI              DW      ?           ; width table cut in
  sWCI              DW      ?           ; single width cut in
  scaledSW          DW      ?           ; scaled single width
  scanControl       DD      ?           ; controls kind and when of dropout control
  instructControl   DD      ?           ; controls gridfitting and default setting
  minimumDistance   DW      ?           ; moved from local gs  7/1/90
  RoundValue        DW      ?           ;
  periodMask        DW      ?           ; ~ (gs->period-1)
  period45          DW      ?           ;
  period            DW      ?           ; for power of 2 periods
  phase             DW      ?           ;
  threshold         DW      ?           ; moved from local gs  7/1/90
  deltaBase         DW      ?
  deltaShift        DW      ?
  angleWeight       DW      ?
  sW                DW      ?           ; single width, expressed in the same units as the character
  autoFlip          DB      ?           ; The auto flip Boolean
  pad               DB      ?
fnt_ParameterBlock ENDS


@proto_0           TYPEDEF  PROTO C :PTR fnt_ScaleRecord, :SWORD
GlobalGSScaleFunc  TYPEDEF  PTR @proto_0

fnt_GlobalGraphicStateType  STRUCT
  stackBase               DW     ? ; the stack area
  store                   DW     ? ; the storage area
  controlValueTable       DW     ? ; the control value table
  pixelsPerEm             WORD   ? ; number of pixels per em as an integer
  pointSize               WORD   ? ; the requested point size as an integer
  fpem                    SDWORD ? ; fractional pixels per em
  engine                  SWORD  4t DUP (?)
  defaultParBlock         fnt_ParameterBlock <>
  localParBlock           fnt_ParameterBlock <>
  funcDef                 DW              ?
  instrDef                dw              ?
  ScaleFuncXBase          GlobalGSScaleFunc  ?
  ScaleFuncYBase          GlobalGSScaleFunc  ?
  ScaleFuncX              GlobalGSScaleFunc  ?
  ScaleFuncY              GlobalGSScaleFunc  ?
  ScaleFuncCVT            GlobalGSScaleFunc  ?
  pgmList                 fnt_pgmList        2t DUP (<>)
  scaleXBase              fnt_ScaleRecord    <>
  scaleYBase              fnt_ScaleRecord    <>
  scaleX                  fnt_ScaleRecord    <>
  scaleY                  fnt_ScaleRecord    <>
  scaleCVT                fnt_ScaleRecord    <>
  cvtStretchX             SDWORD          ?
  cvtStretchY             SDWORD          ?
  identityTransformation  SBYTE           ?
  non90DegreeTrans        SBYTE           ?
  xStretch                SDWORD          ?
  yStretch                SDWORD          ?
  init                    SBYTE           ?
  pgmIndex                BYTE            ?
  instrDefCount           SWORD           ?
  squareScale             SWORD           ?

ifdef DEBUG
  maxp                    DW              ?
  cvtCount                DW              ?
endif
fnt_GlobalGraphicStateType  ENDS

fnt_LocalGraphicState STRUC
  CE0             DW      ?       ;  The character element pointers
  CE1             DW      ?       ;  The character element pointers
  CE2             DW      ?       ;  The character element pointers
  pvx             DW      ?       ;  Projection Vector
  pvy             DW      ?       ;  Projection Vector
  fvx             DW      ?       ;  Freedom Vector
  fvy             DW      ?       ;  Freedom Vector
  oldPvx          DW      ?       ;  Old Projection Vector
  oldPvy          DW      ?       ;  Old Projection Vector
  stackPointer    DW      ?
  insPtr          DW      ?       ;  Pointer to the instruction we are about to execute
  elements        DW      ?
  globalGS        DW      ?
  TraceFunc       DW      ?
  Pt0             DW      ?       ;  The internal reference points
  Pt1             DW      ?       ;  The internal reference points
  Pt2             DW      ?       ;  The internal reference points
  roundToGrid     DW      ?
  loop_           DW      ?       ;  The loop variable
  opCode          DB      ?       ;  The instruction we are executing
  pad_            DB      3 dup(?);  Padding number
  pfProj          DW      ?       ;  pvx * fvx + pvy * fvy
  MovePoint       DW      ?       ;  Pointer to the move function
  Project         DW      ?       ;  Pointer to the projection function
  OldProject      DW      ?       ;  Pointer to the projection function
  Interpreter     DW      ?       ;  Pointer to the interpreter
  GetCVTEntry     DW      ?       ;  Pointer to the CVT
fnt_LocalGraphicState ENDS

transMatrix     STRUC
    transform     DD      9 DUP (?);
transMatrix     ENDS

point	STRUC
    xp      DW      ?
    yp      DW      ?
point	ENDS


sc_BitMapData	STRUC
    bitMap  DW      ?
    xLines  DW      ?
    yLines  DW      ?
    xBase   DW      ?
    yBase   DW      ?
    xMin    DW      ?
    yMin    DW      ?
    xMax    DW      ?
    yMax    DW      ?
    xMin_2  DW      ?
    yMin_2  DW      ?
    xMax_2  DW      ?
    yMax_2  DW      ?
    nXchanges       DW      ?
    nYchanges       DW      ?
    high_   DW      ?
    wide_   DW      ?
sc_BitMapData   ENDS


fsg_OffsetInfo STRUC
    newXOffset              DW      ?
    newYOffset              DW      ?
    scaledXOffset           DW      ?
    scaledYOffset           DW      ?
    oldXOffset              DW      ?
    oldYOffset              DW      ?
    onCurveOffset           DW      ?
    startPointOffset        DW      ?
    endPointOffset          DW      ?
    interpreterFlagsOffset  DW      ?
fsg_OffsetInfo ENDS

fsg_ElementInfo	STRUC
    missingCharInstructionOffset DD ?
    stackBaseOffset         DD      ?
    offsets                 DB      SIZE fsg_OffsetInfo * MAX_ELEMENTS DUP (?)
    interpreterElements     DB      SIZE fnt_ElementType * MAX_ELEMENTS DUP (?)
fsg_ElementInfo	ENDS


fsg_OffsetLength        STRUC
  Offset__                  DD      ?
  Length__                  DW      ?
fsg_OffsetLength ENDS

sfnt_maxProfileTable	STRUC
    version_mpt             DD      ?   ;for this table, set to 1.0
    numGlyphs               DW      ?
    maxPoints               DW      ?   ;in an individual glyph
    maxContours             DW      ?   ;in an individual glyph
    maxCompositePoints      DW      ?   ;in an composite glyph
    maxCompositeContours    DW      ?   ;in an composite glyph
    maxElements             DW      ?   ;set to 2, or 1 if no twilightzone points
    maxTwilightPoints       DW      ?   ;max points in element zero
    maxStorage              DW      ?   ;max number of storage locations
    maxFunctionDefs         DW      ?   ;max number of FDEFs in any preprogram
    maxInstructionDefs      DW      ?   ;max number of IDEFs in any preprogram
    maxStackElements        DW      ?   ;max number of stack elements for any individual glyph
    maxSizeOfInstructions   DW      ?   ;max size in bytes for any individual glyph
    maxComponentElements    DW      ?   ;number of glyphs referenced at top level
    maxComponentDepth       DW      ?   ;levels of recursion, 1 for simple components
sfnt_maxProfileTable	ENDS

fsg_SplineKey	STRUC
    clientID                DD      ?
    mappingF                DW      ?   ;mapping function
    mappOffset              DW      ?   ;Offset to platform mapping data
    glyphIndex              DW      ?   ;
    elementNumber           DW      ?   ;Character Element
    memoryBases             DW      ?   ;array of memory Areas
    elementInfoRec          DB      SIZE fsg_ElementInfo DUP (?)     ;  element info structure
    bitMapInfo              DB      SIZE sc_BitMapData DUP (?)         ;  bitmap info structure
    emResolution            DW      ?   ;used to be long <4>
    fixedPointSize          DD      ?   ;user point size
    interpScalarX           DD      ?   ;scalar for instructable things
    interpScalarY           DD      ?   ;scalar for instructable things
    interpLocalScalarX      DD      ?   ;Local scalar for instructable things
    interpLocalScalarY      DD      ?   ;Local scalar for instructable things
    metricScalarX           DD      ?   ;scalar for metric things
    metricScalarY           DD      ?   ;scalar for metric things
    currentTMatrix          DB      SIZE transMatrix DUP (?) ;  Current Transform Matrix
    localTMatrix            DB      SIZE transMatrix DUP (?) ;  Local Transform Matrix
    localTIsIdentity        DB      ?
    phaseShift              DB      ?    ;45 degrees flag <4>
    identityTrans           DW      ?
    indexToLocFormat        DW      ?
    FontFlags               DW      ?   ;copy of header.flags
    pixelDiameter           DD      ?
    nonScaledAW             DW      ?
    nonScaledLSB            DW      ?
    state                   DW      ?   ;for error checking purposes
    scanControl_            DD      ?   ;flags for dropout control etc.
        ;  for key->memoryBases[PRIVATE_FONT_SPACE_BASE]
    offset_storage          DW      ?
    offset_functions        DW      ?
    offset_instrDefs        DW      ?    ;  <4>
    offset_controlValues    DW      ?
    offset_globalGS         DW      ?
    offset_FontProgram      DW      ?
    offset_PreProgram       DW      ?

        ;  for outline caching
    glyphLength             DW      ?

        ;  copy of profile
    maxProfile              DB      SIZE sfnt_maxProfileTable DUP (?)

ifdef DEBUG
    cvtCount                DD      ?
endif
    offsetTableMap          DB      (sfnt_NUMTABLEINDEX * SIZE fsg_OffsetLength) DUP (?)
    numberOf_LongHorMetrics DW      ?
    totalContours           DW      ?       ;  for components
    totalComponents         DW      ?       ;  for components
    weGotComponents         DW      ?       ;  for components
    compFlags               DW      ?
    arg1_                   DW      ?
    arg2_                   DW      ?
    instructCont            DD      ?       ;  set to inhibit execution of instructions
    imageState              DD      ?       ;  is glyph rotated, stretched, etc.
    numberOfRealPointsInComponent   DW      ?
    lastGlyph               DW      ?
fsg_SplineKey   ENDS

sfnt_DirectoryEntry STRUC
    tag                     DD      ?       ;
    checkSum_dir            DD      ?       ;
    offset_dir              DD      ?       ;
    length_dir              DD      ?       ;
sfnt_DirectoryEntry ENDS

sfnt_OffsetTable    STRUC
    version_ofst            DD      ?       ;0x10000 (1.0)
    numOffsets              DW      ?       ;number of tables
    searchRange             DW      ?       ;max2 <= numOffsets)*16
    entrySelector           DW      ?       ;log2 (max2 <= numOffsets)
    rangeShift              DW      ?       ;numOffsets*16-searchRange
    table                   DD      ?       ;table[numOffsets]
sfnt_OffsetTable    ENDS

sfnt_mappingTable   STRUC
  format_mtb                DW      ?       ;
  length_mtb                DW      ?       ;
  version_mtb               DW      ?       ;
sfnt_mappingTable   ENDS

sfnt_mappingTable4  STRUC
  segCountX2                DW      ?       ;first char in the table
  searchRange_f4            DW      ?       ;Array size
  entrySelector_f4          DW      ?       ;Array itself
  rangeShift_f4             DW      ?
  endCount                  DW      ?
sfnt_mappingTable4  ENDS

sfnt_mappingTable6  STRUC
  firstCode                 DW      ?       ;first char in the table
  entryCount                DW      ?       ;Array size
  glyphIdArray              DW      ?       ;Array itself
sfnt_mappingTable6  ENDS

sfnt_platformEntry  STRUC
    platformID              DW      ?
    specificID              DW      ?
    offset_pfe              DD      ?
sfnt_platformEntry  ENDS


sfnt_char2IndexDirectory STRUC
    version_c2i             DW      ?
    numTables               DW      ?
    platform                DB      size sfnt_platformEntry  dup (?) ;platform[numTables]
sfnt_char2IndexDirectory ENDS

sfnt_HorizontalMetric    STRUC
    advanceWidth_srm        DW      ?
    leftSideBearing_srm     DW      ?
sfnt_HorizontalMetric    ENDS

