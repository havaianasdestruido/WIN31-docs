        page    ,132
;---------------------------Module-Header-------------------------------;
; Module Name: FD_FNTA.INC
;
; Contains The IFIMETRICS structure
; rasterizer.
;
; Created:  Tue 30-May-1991
; Author: Jean-Francois Peyroux [jeanp]
;
;         Copyright (c) Microsoft Corporation 1991
;
;         All Rights Reserved
;-----------------------------------------------------------------------;


@tag_0                  STRUCT 2t
Offset_                 WORD            ?
Length_                 WORD            ?
@tag_0                  ENDS

IFINAME                 TYPEDEF         @tag_0

WIN_RECT                STRUCT 2t
left                    SWORD           ?
top                     SWORD           ?
right                   SWORD           ?
bottom                  SWORD           ?
WIN_RECT                ENDS

;equates for fsType in IFIMETRICS

IFIMETRICS_FIXED       equ              1   ;Fixed pitch
IFIMETRICS_LICENSED    equ              2   ;Font subject of licensing agreement
IFIMETRICS_SPARSE      equ              4   ;Incomplete font

IFIMETRICS_FIXED_SWAP  equ              100h ;Fixed pitch
IFIMETRICS_LICENSED_SW equ              200h   ;Font subject of licensing agreement
IFIMETRICS_SPARSE_SWAP equ              400h   ;Incomplete font

_IFIMETRICS                     STRUCT 2t
cb                      WORD            ?
sYMax                   SWORD           ?
sYMin                   SWORD           ?
usWeightClass           WORD            ?
sMaxCharInc             SWORD           ?
sAveCharWidth           SWORD           ?
giFirstChar             WORD            ?
giLastChar              WORD            ?
Panose                  SBYTE           10t DUP (?)
fsSelection             WORD            ?
fsType                  WORD            ?
sCharSlopeRise          SWORD           ?
sCharSlopeRun           SWORD           ?
sItalicAngle            WORD            ?
sEmSquare               SWORD           ?
sAscender               SWORD           ?
sDescender              SWORD           ?
sLineGap                SWORD           ?
sCapEmHeight            SWORD           ?
sXHeight                SWORD           ?
rcFontBox               WIN_RECT        <>
sMacAscender            SWORD           ?
sMacDescender           SWORD           ?
sMacLineGap             SWORD           ?
usMinimumPPEM           WORD            ?
ptSubscriptSize		SWORD		2t DUP (?)
ptSubscriptOffset       SWORD           2t DUP (?)
ptSuperscriptSize       SWORD           2t DUP (?)
ptSuperscriptOffset     SWORD           2t DUP (?)
sStrikeoutPosition      SWORD           ?
sStrikeoutSize		SWORD		?
sUnderscorePosition     SWORD           ?
sUnderscoreSize		SWORD		?
Familyname		IFINAME		<>
Facename		IFINAME		<>
StyleName		IFINAME		<>
Uniqname		IFINAME		<>
_IFIMETRICS     ENDS

IFIMETRICS		TYPEDEF		_IFIMETRICS

@tag_5                  STRUCT 2t
bc                      DWORD           ?
ad                      DWORD           ?
@tag_5                  ENDS

BigDate                 TYPEDEF         @tag_5

@tag_6                  STRUCT 2t
format                  WORD            ?
count                   WORD            ?
stringOffset		WORD		?
@tag_6          ENDS

sfnt_NamingTable        TYPEDEF         @tag_6

@tag_1                  STRUCT 2t
platformID              WORD    ?
specificID              WORD    ?
languageID              WORD    ?
nameID                  WORD            ?
length_                 WORD            ?
offset_                 WORD            ?
@tag_1                  ENDS

sfnt_NameRecord		TYPEDEF		@tag_1

@tag_2                  STRUCT 2t
version                 SDWORD          ?
fontRevision		SDWORD		?
checkSumAdjustment      DWORD           ?
magicNumber		DWORD		?
flags                   WORD            ?
unitsPerEm		WORD		?
created                 BigDate         <>
modified		BigDate		<>
xMin                    SWORD           ?
yMin                    SWORD           ?
xMax                    SWORD           ?
yMax                    SWORD           ?
macStyle		WORD		?
lowestRecPPEM		WORD		?
fontDirectionHint       SWORD           ?
indexToLocFormat        SWORD           ?
glyphDataFormat		SWORD		?
@tag_2		ENDS

sfnt_FontHeader		TYPEDEF		@tag_2

@tag_3                  STRUCT 2t
version                 SDWORD          ?
yAscender		SWORD		?
yDescender		SWORD		?
yLineGap		SWORD		?
advanceWidthMax		WORD		?
minLeftSideBearing      SWORD           ?
minRightSideBearing     SWORD           ?
xMaxExtent		SWORD		?
horizontalCaretSlopeNumerator		SWORD		?
horizontalCaretSlopeDenominator		SWORD		?
reserved0		WORD		?
reserved1		WORD		?
reserved2		WORD		?
reserved3		WORD		?
reserved4		WORD		?
metricDataFormat        SWORD           ?
numberOf_LongHorMetrics WORD            ?
@tag_3          ENDS

sfnt_HorizontalHeader   TYPEDEF         @tag_3

@tag_4                  STRUCT 2t
Version                 WORD            ?
xAvgCharWidth		SWORD		?
usWeightClass		WORD		?
usWidthClass		WORD		?
fsType                  SWORD           ?
ySubscriptXSize		SWORD		?
ySubscriptYSize		SWORD		?
ySubscriptXOffset       SWORD           ?
ySubscriptYOffset       SWORD           ?
ySuperScriptXSize       SWORD           ?
ySuperScriptYSize       SWORD           ?
ySuperScriptXOffset     SWORD           ?
ySuperScriptYOffset     SWORD           ?
yStrikeOutSize		SWORD		?
yStrikeOutPosition      SWORD           ?
sFamilyClass		SWORD		?
Panose                  BYTE            10t DUP (?)
ulCharRange		DWORD		4t DUP (?)
achVendID		SBYTE		4t DUP (?)
usSelection		WORD		?
usFirstChar		WORD		?
usLastChar		WORD		?
@tag_4          ENDS

sfnt_OS2		TYPEDEF		@tag_4

@tag_7                  STRUCT 2t
version                 SDWORD          ?
italicAngle		SDWORD		?
underlinePosition       SWORD           ?
underlineThickness      SWORD           ?
isFixedPitch            DWORD           ?
@tag_7          ENDS

sfnt_PostScriptInfo     TYPEDEF         @tag_7

_FONT           STRUCT 2t

ifndef  WINDOWS
uAccess                 WORD            ?
pfntNext                WORD            ?
pfcStart                WORD            ?
endif

paSel                   WORD            ?
cSizeTables             WORD            ?
cPages                  WORD            ?
ulFileSize		DWORD		?
ulAdvanceWidthPos       DWORD           ?
ulHdmxPos		DWORD		?
uHdmxSize		WORD		?
ulVdmxPos		DWORD		?
uVdmxSize		WORD		?
fCvMac                  SWORD           ?
PlatformID		WORD		?
SpecificID		WORD		?
uLangageID		WORD		?
sEmSquareSize		WORD		?
achFileName		SBYTE		0t DUP (?)
_FONT		ENDS

FONT		TYPEDEF		_FONT

