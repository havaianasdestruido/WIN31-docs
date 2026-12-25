;******************************************************************************
;
; IBM Confidential
;
; Copyright (C) 1983,1984,1985 by Microsoft Inc.
;
; Copyright IBM Corporation 1989
;
; Module Name: GdiDefs
;
; Purpose: This contains all the GDI structures and definitions used by
;          display device drivers for Windows 3.0
;          It is based on the Microsoft file of the same name supplied with
;          the Windows 3.0 DDK. However, that file was only partially valid
;          for Windows 3.0, with many changes being included in the .ASM files
;          by means of separate 'generated as required' include files.
;          Its organisation follows that of the Windows DDK, as far as that
;          document has a recognisable structure.
;
; Programmer: P.R.Hardman
;
; Date: 19/12/89
;
; Version: 0.03
;
; Change Activity: 16/1/90 FONTINFO reverted to Windows 2.x format for test
;                  19/2/90 NewBrush struc fore & background colours reversed
;                  30/3/90 FONTINFOEXTRA added to FONTINFO for >64 fonts.
;         <wet01>  13-6-91 Added warnings for changing physical brush/pen
;                          structures.  Also added a pad byte to NEWBRUSH
;                          because some thought that uneven size cause a
;                          problem
;******************************************************************************

;******************************************************************************
;                       Function Parameter Definitions
;
;
;==============================================================================
;       Enable()
;       Style parameter definitions
;

InquireInfo     =       00000001b       ;Inquire Device GDI Info
EnableDevice    =       00000000b       ;Enable Device
InfoContext     =           8000h       ;Inquire/Enable for information context


;==============================================================================
;       Control()
;       Function parameter definitions - Device Driver Escapes (Chapter 5.x)
;       Only those functions supported by the Expressway driver are included
;       here to save trees.


OEM_FAILED      equ     8000000         ;don't know where this is documented


SETCOLORTABLE           equ     4
GETCOLORTABLE           equ     5
QUERYESCSUPPORT         equ     8

;==============================================================================
;       EnumDFonts()
;       CallbackFunction FontType parameter definitions
;

RASTER_FONTTYPE         equ     1
DEVICE_FONTTYPE         equ     2


;==============================================================================
;       RealiseObject()
;       Style parameter definitions

OBJ_PEN         equ     1
OBJ_BRUSH       equ     2
OBJ_FONT        equ     3


;==============================================================================
;       Output()
;       Style parameter definitions
;


OS_ARC          equ     3
OS_SCANLINES    equ     4
OS_RECTANGLE    equ     6
OS_ELLIPSE      equ     7
;OS_MARKER       equ     8               ;not in Windows 3.0
OS_POLYLINE     equ     18
OS_TRAPEZOID    equ     20
;OS_POLYGON      equ     22              ;not in Windows 3.0
OS_ALTERNATE_FILL_POLYGON   equ    22   ;added 19/12/89
OS_PIE          equ     23
;OS_POLYMARKER   equ     24              ;not in Windows 3.0
OS_CHORD        equ     39
OS_CIRCLE       equ     55

;==============================================================================
;       RealiseObject()
;       Style parameter definitions

OBJ_PEN         equ     1
OBJ_BRUSH       equ     2
OBJ_FONT        equ     3

;******************************************************************************
;
;       Data Structures and File Formats (DDK Chapter 6)
;       These are in the order of description in the DDK


;==============================================================================
;
;      GDIINFO -- GDI information data structure
;

GDIINFO         struc

  dpVersion     dw      0       ;Version -- see definition below
  dpTechnology  dw      0       ;Device classification -- see definition below
  dpHorzSize    dw      0       ;Horizontal size in millimeters
  dpVertSize    dw      0       ;Vertical   size in millimeters
  dpHorzRes     dw      0       ;Horizontal width in pixels
  dpVertRes     dw      0       ;Vertical   width in pixels
  dpBitsPixel   dw      0       ;Number of bits per pixel
  dpPlanes      dw      0       ;Number of planes
  dpNumBrushes  dw      0       ;Number of brushes the device has
  dpNumPens     dw      0       ;Number of pens the device has
                dw      0       ;'futureuse'(Number of markers the device has?)
  dpNumFonts    dw      0       ;Number of fonts the device has
  dpNumColors   dw      0       ;Number of colours in colour table
  dpDEVICEsize  dw      0       ;Size required for the device descriptor
  dpCurves      dw      0       ;Curves capabilities -- see definition below
  dpLines       dw      0       ;Line capabilities -- see definition below
  dpPolygonals  dw      0       ;Polygonal capabilities -- see definition below
  dpText        dw      0       ;Text capabilities -- see definition below
  dpClip        dw      0       ;Clipping capabilities -- see definition below
  dpRaster      dw      0       ;Bitblt capabilities -- see definition below
  dpAspectX     dw      0       ;Length of X leg
  dpAspectY     dw      0       ;Length of Y leg
  dpAspectXY    dw      0       ;Length of hypotenuse
  dpStyleLen    dw      0       ;Length of segment for line styles
  dpMLoWin      dw      0       ;Metric  Lo res WinX,WinY  (PTTYPE)
                dw      0
  dpMLoVpt      dw      0       ;Metric  Lo res VptX,VptY  (PTTYPE)
                dw      0
  dpMHiWin      dw      0       ;Metric  Hi res WinX,WinY  (PTTYPE)
                dw      0
  dpMHiVpt      dw      0       ;Metric  Hi res VptX,VptY  (PTTYPE)
                dw      0
  dpELoWin      dw      0       ;English Lo res WinX,WinY  (PTTYPE)
                dw      0
  dpELoVpt      dw      0       ;English Lo res VptX,VptY  (PTTYPE)
                dw      0
  dpEHiWin      dw      0       ;English Hi res WinX,WinY  (PTTYPE)
                dw      0
  dpEHiVpt      dw      0       ;English Hi res VptX,VptY  (PTTYPE)
                dw      0
  dpTwpWin      dw      0       ;Twips          WinX,WinY  (PTTYPE)
                dw      0
  dpTwpVpt      dw      0       ;Twips          VptX,VptY  (PTTYPE)
                dw      0
  dpLogPixelsX  dw      0       ;Logical pixels/inch in X
  dpLogPixelsY  dw      0       ;Logical pixels/inch in Y
  dpDCManage    dw      0       ;DC Management flags
                dw      0       ;Reserved for future use
                dw      0
                dw      0
                dw      0
                dw      0

;Windows 3.0 stuff for the palette manager (Chapter 4, not Chapter 15!!)
  dpPalColors   dw      0       ;number of colours (for palette stuff)
  dpPalReserved dw      0       ;number of reserved system colours
  dpPalResolut  dw      0       ;number of palette colour

GDIINFO         ends

;------------------------------------------------------------------------------
;       dpVersion -- Version number definitions
;

; Non-palette capable devices: dpVersion = 0100h
; Palette capable devices:     dpVersion = 0300h

;------------------------------------------------------------------------------
;       dpTechnology -- Device Type definitions
;

DT_PLOTTER      equ     0               ;Vector plotter
DT_RASDISPLAY   equ     1               ;Raster display
DT_RASPRINTER   equ     2               ;Raster printer
DT_RASCAMERA    equ     3               ;Raster camera
DT_CHARSTREAM   equ     4               ;Character-stream, PLP
DT_METAFILE     equ     5               ;Metafile, VDM
DT_DISPFILE     equ     6               ;Display-file

;------------------------------------------------------------------------------
;       dpCurves -- Curve Drawing Capabilities
;

CC_NONE         equ     00000000B       ;Curves not supported
CC_CIRCLES      equ     00000001B       ;Can do circles
CC_PIE          equ     00000010B       ;Can do pie wedges
CC_CHORD        equ     00000100B       ;Can do chord arcs
CC_ELLIPSES     equ     00001000B       ;Can do ellipses
CC_WIDE         equ     00010000B       ;Can do wide lines
CC_STYLED       equ     00100000B       ;Can do styled lines
CC_WIDESTYLED   equ     01000000B       ;Can do wide styled lines
CC_INTERIORS    equ     10000000B       ;Can do interiors

;------------------------------------------------------------------------------
;       dpLines -- Line Drawing Capabilities
;

LC_NONE         equ     00000000B       ;Lines not supported (all drivers)
;               equ     00000001B       ;Can do lines (but never set this bit)
LC_POLYLINE     equ     00000010B       ;Can do polylines (must have this bit)
LC_MARKER       equ     00000100B       ;Reserved (Can do markers)
LC_POLYMARKER   equ     00001000B       ;Reserved (Can do polymarkers)
LC_WIDE         equ     00010000B       ;Can do wide lines
LC_STYLED       equ     00100000B       ;Can do styled lines
LC_WIDESTYLED   equ     01000000B       ;Can do wide styled lines
LC_INTERIORS    equ     10000000B       ;Can do interiors


;------------------------------------------------------------------------------
;       dpPolygonals -- Polygon Drawing Capabilities
;

PC_NONE         equ     00000000B       ;Polygons not supported
PC_POLYGON      equ     00000001B       ;Can do alternate fill polygon
PC_RECTANGLE    equ     00000010B       ;Can do rectangles
PC_TRAPEZOID    equ     00000100B       ;Can do winding number fill polygon
PC_SCANLINE     equ     00001000B       ;Can do scanlines (must have this bit)
PC_WIDE         equ     00010000B       ;Can do wide borders
PC_STYLED       equ     00100000B       ;Can do styled borders
PC_WIDESTYLED   equ     01000000B       ;Can do wide styled borders
PC_INTERIORS    equ     10000000B       ;Can do interiors

;------------------------------------------------------------------------------
;       dpText -- Text Drawing Capablities
;

TC_NONE         equ 0000000000000000B   ;Text not supported
TC_OP_CHARACTER equ 0000000000000001B   ;Can do OutputPrecision   CHARACTER
TC_OP_STROKE    equ 0000000000000010B   ;Can do OutputPrecision   STROKE
TC_CP_STROKE    equ 0000000000000100B   ;Can do ClipPrecision     STROKE
TC_CR_90        equ 0000000000001000B   ;Can do CharRotAbility    90
TC_CR_ANY       equ 0000000000010000B   ;Can do CharRotAbility    ANY
TC_SF_X_YINDEP  equ 0000000000100000B   ;Can do ScaleFreedom      X_YINDEPENDENT
TC_SA_DOUBLE    equ 0000000001000000B   ;Can do ScaleAbility      DOUBLE
TC_SA_INTEGER   equ 0000000010000000B   ;Can do ScaleAbility      INTEGER
TC_SA_CONTIN    equ 0000000100000000B   ;Can do ScaleAbility      CONTINUOUS
TC_EA_DOUBLE    equ 0000001000000000B   ;Can do EmboldenAbility   DOUBLE
TC_IA_ABLE      equ 0000010000000000B   ;Can do ItalicizeAbility  ABLE
TC_UA_ABLE      equ 0000100000000000B   ;Can do UnderlineAbility  ABLE
TC_SO_ABLE      equ 0001000000000000B   ;Can do StrikeOutAbility  ABLE
TC_RA_ABLE      equ 0010000000000000B   ;Can do RasterFontAble    ABLE
TC_VA_ABLE      equ 0100000000000000B   ;Can do VectorFontAble    ABLE
TC_RESERVED     equ 1000000000000000B   ;Reserved. Must be returned zero.


;------------------------------------------------------------------------------
;       dpClip -- Clipping Capablities
;

CP_NONE         equ     00000000B       ;No clipping at device level
CP_RECTANGLE    equ     00000001B       ;Device Output clips to rectangles


;------------------------------------------------------------------------------
;       dpRaster -- Raster Drawing Capablities
;

RC_NONE         equ 0000000000000000b   ;No Raster Capabilities
RC_BITBLT       equ 0000000000000001b   ;Can do bitblt
RC_BANDING      equ 0000000000000010b   ;Requires banding support
RC_SCALING      equ 0000000000000100b   ;Requires scaling support
RC_BITMAP64     equ 0000000000001000b   ;supports >64k bitmaps (multi-segment
                                        ; bitmaps
RC_GDI20_OUTPUT equ 0000000000010000b   ;supports Window 2.0 output functions
RC_GDI20_STATE  equ 0000000000100000b   ;DC has state block
RC_SAVEBITMAP   equ 0000000001000000b   ;can save bitmaps locally
RC_DI_BITMAP    equ 0000000010000000b   ;Can do Get and Set DIBs and RLE to
                                        ; memory
RC_PALETTE      equ 0000000100000000b   ;Can do Palette management
RC_DIBTODEV     equ 0000001000000000b   ;Can do Set DIB to device
RC_BIGFONT      equ 0000010000000000b   ;Can do >64K fonts (set only in
                                        ; protected mode)

RC_STRETCBLT    equ 0000100000000000b   ;Can do StretchBlt
RC_FLOODFILL    equ 0001000000000000b   ;Can do flood fill


;------------------------------------------------------------------------------
;       dpDCManage -- DC Management Flags
;       Always set to 0004h for displays (Chapter 4)

DC_SPDevice   equ 00000001b     ;Seperate PDevice required per device/filename
DC_1PDevice   equ 00000010b     ;Only 1 PDevice allowed per device/filename
DC_IgnoreDFNP equ 00000100b     ;Ignore device/filename pairs when matching


;==============================================================================
;      CURSORINFO -- Cursor Information Data Structure
;         This structure is defined in WinDefs.Inc

;==============================================================================
;      POINT -- Point data structure
;

POINT           struc

  xcoord        dw      0               ;x coordinate of point
  ycoord        dw      0               ;y coordinate of point

POINT           ends

;==============================================================================
;      RECT --  Rectangle data structure
;

RECT            struc

  left          dw      0
  top           dw      0
  right         dw      0       ;These coordinates are one greater than the
  bottom        dw      0       ; size of the rectangle requires

RECT            ends


;==============================================================================
;      DRAWMODE -- Drawing Mode data structure
;

DRAWMODE        struc

  Rop2          dw      0       ;The 16-bit encoded Logical op
  bkMode        dw      0       ;Background Mode (for text only)
  bkColor       dd      0       ;Physical background colour
  TextColor     dd      0       ;Physical text (forground) colour
  TBreakExtra   dw      0       ; total pixles to stuff into a line
  BreakExtra    dw      0       ; div(TBreakExtra, BreakCount)
  BreakErr      dw      0       ; running error term
  BreakRem      dw      0       ; mod(TBreakExtra, BreakCount)
  BreakCount    dw      0       ; count of breaks in the line
  CharExtra     dw      0       ; extra pixles to stuff after each char
                                ;   (used to space out a font)
  LbkColor      dd      0       ;Logical background colour
  LTextColor    dd      0       ;Logical Text (forground) colour

DRAWMODE        ends

;------------------------------------------------------------------------------
;       Rop2 - Binary Raster Operation - definitions
;

R2_BLACK        equ     1       ;0
R2_NOTMERGEPEN  equ     2       ;DPon
R2_MASKNOTPEN   equ     3       ;DPna
R2_NOTCOPYPEN   equ     4       ;Pn
R2_MASKPENNOT   equ     5       ;PDna
R2_NOT          equ     6       ;Dn
R2_XORPEN       equ     7       ;DPx
R2_NOTMASKPEN   equ     8       ;DPan
R2_MASKPEN      equ     9       ;DPa
R2_NOTXORPEN    equ     10      ;DPxn
R2_NOP          equ     11      ;D
R2_MERGENOTPEN  equ     12      ;DPno
R2_COPYPEN      equ     13      ;P
R2_MERGEPENNOT  equ     14      ;PDno
R2_MERGEPEN     equ     15      ;DPo
R2_WHITE        equ     16      ;1

;------------------------------------------------------------------------------
;       BackgroundMode -- Transparent/Opaque definitions
;

TRANSPARENT     equ     1
OPAQUE          equ     2


;==============================================================================
;       RASTEROP -- Commonly used Raster Operations
;

SRCCOPY         equ     00CC0020h       ;dest = source
SRCPAINT        equ     00EE0086h       ;dest = source OR dest
SRCAND          equ     008800C6h       ;dest = source AND dest
SRCINVERT       equ     00660046h       ;dest = source XOR dest
SRCERASE        equ     00440328h       ;dest = source  AND (not dest)
NOTSRCCOPY      equ     00330008h       ;dest = (not source)
NOTSRCERASE     equ     001100A6h       ;dest = (not source) AND (not dest)
MERGECOPY       equ     00C000CAh       ;dest = (source AND pattern)
MERGEPAINT      equ     00BB0226h       ;dest = (source AND pattern) OR dest
PATCOPY         equ     00F00021h       ;dest = pattern
PATPAINT        equ     00FB0A09h       ;DPSnoo
PATINVERT       equ     005A0049h       ;dest = pattern XOR dest
DSTINVERT       equ     00550009h       ;dest = (not dest)
BLACKNESS       equ     00000042h       ;dest = BLACK
WHITENESS       equ     00FF0062h       ;dest = WHITE


;==============================================================================
;       CURSORSHAPE -- Cursor data structure
;

CURSORSHAPE     struc           ; Cursor Data structure

   CsHotX       dw      ?       ; A point within the cursor shape to be aligned
                                ; with the cursor position when displaying the
                                ; cursor. Negative coords are allowed so the
   CsHotY       dw      ?       ; 'Hot Spot' may lie outside the cursor shape.
   CsWidth      dw      ?       ; Width of cursor shape in pixels
   CsHeight     dw      ?       ; Height of cursor shape in raster lines
   CsWidthBytes dw      ?       ; Width of cursor shape in bytes. Currently four
   CsColour     dw      ?       ; Format of colour information in pixel array.(0
   CsBits       db  256 dup(?)  ; Array of two masks defining cursor shape. The
                                ; first being the AND mask the second the XOR
                                ; mask.
CURSORSHAPE     ends

;==============================================================================
;       LOGPEN -- Logical Pen data structure and definitions
;

LOGPEN          struc

  lopnStyle     dw      0               ;see below for definitions
  lopnWidth     dw      0               ;width and height of dots -- POINT
                dw      0
  lopnColor     dd      0               ;the logical RGB colour

LOGPEN          ends

;------------------------------------------------------------------------------
;       Line Style Definitions
;

LS_SOLID        equ     0
LS_DASHED       equ     1
LS_DOTTED       equ     2
LS_DOTDASHED    equ     3
LS_DASHDOTDOT   equ     4
LS_NOLINE       equ     5

;==============================================================================
;       LOGBRUSH -- Logical Brush data structure and definitions
;

LOGBRUSH        struc

  lbStyle       dw      0               ;Style of logical BRUSH
  lbColor       dd      0               ;RGB colour or pattern for patterned
                                        ; brush
  lbHatch       dw      0               ;Hatching style
  lbBkColor     dd      0               ;Background physical colour for hatched
                                        ;  brush
LOGBRUSH        ends

lbPattern      =       lbColor          ;synonym for use if brush is patterned,
                                        ; pointer to physical pattern

;------------------------------------------------------------------------------
;       Brush Style definitions
;

BS_SOLID        equ     0
BS_HOLLOW       equ     1
BS_HATCHED      equ     2
BS_PATTERN      equ     3

;------------------------------------------------------------------------------
;       Hatched Brush hatching style definitions
;

HS_HORIZONTAL   equ     0               ; Horizontal             -----
HS_VERTICAL     equ     1               ; Vertical               |||||
HS_FDIAGONAL    equ     2               ; Foreward Diagonal      /////
HS_BDIAGONAL    equ     3               ; Backward Diagonal      \\\\\
HS_CROSS        equ     4               ; Cross                  +++++
HS_DIAGCROSS    equ     5               ; Diagonal Cross         XXXXX


;==============================================================================
;       NEWBRUSH -- New Brush data structure for Expressway
;                   This is an IBM defined structure
;
;   <wet01> If you change this structure, then you change the SIZEXBRUSH
;           equate in COLOR.INC.


NEWBRUSH        struc

  bnStyle       db      ?
  bnFgColour    db      ?               ; 19/2/90
  bnBgColour    db      ?               ; 19/2/90
  bnPatX        dw      ?               ;pattern destination x-origin
  bnPatY        dw      ?               ;pattern destination y-origin
  bnBrushData   db      64 dup(?)       ;pattern data
NEWBRUSH        ends

;==============================================================================
;       PDEVICE -- Private Device data structure
;                  Although the name is defined by Windows, the actual
;                  structure is defined by the driver.
;

;==============================================================================
;       BITMAP -- Physical Bitmap data structure
;                 Everything after the first element of this structure applies
;                 only to PC memory bitmaps. The first element is used to
;                 distinguish between this structure and a PDEVICE structure
;                 when a Windows device driver function may be passed either of
;                 these structures.
;

BITMAP          struc

  bmType            dw  0       ;0 means main memory bitmap.  Non-zero
                                ;is number of physical display and format
                                ;of the rest of the structure known only
                                ;to device driver
  bmWidth           dw  0       ;width of bitmap in pixels
  bmHeight          dw  0       ;height of bitmap in pixels
  bmWidthBytes      dw  0       ;#bytes per scan line
  bmPlanes          db  0       ;# of planes in bitmap
  bmBitsPixel       db  0       ;# of bits per pixel
  bmBits            dd  0       ;far pointer to bits of main memory bitmap
  bmWidthPlanes     dd  0       ;product of bmWidthBytes and bmHeight
  bmlpPDevice       dd  0       ;pointer to associated PDevice
  bmSegmentIndex    dw  0       ;index to next segment if non-zero
  bmScanSegment     dw  0       ;number of scan lines per segment
  bmFillBytes       dw  0       ;number of unused bytes per segment
                    dw  0       ;reserved
                    dw  0       ;reserved
BITMAP              ends

  bmMagic       =       bmType  ;just in case anyone wants the DDK name


;==============================================================================
;       FONTINFO -- The Physical Font Descriptor data structure
;

FONTINFO        struc

  dfType            dw      0   ;type field for the font.
  dfPoints          dw      0   ;point size of font.
  dfVertRes         dw      0   ;vertical digitization.
  dfHorizRes        dw      0   ;horizontal digitization.
  dfAscent          dw      0   ;baseline offset from char cell top.
  dfInternalLeading dw      0   ;internal leading included in font
  dfExternalLeading dw      0   ;prefered extra space between lines
  dfItalic          db      0   ;flag specifying if italic.
  dfUnderline       db      0   ;flag specifying if underlined.
  dfStrikeOut       db      0   ;flag specifying if struck out.
  dfWeight          dw      0   ;weight of font.
  dfCharSet         db      0   ;character set of font.
  dfPixWidth        dw      0   ;width field for the font.
  dfPixHeight       dw      0   ;height field for the font.
  dfPitchAndFamily  db      0   ;flag specifying variable pitch, family
  dfAvgWidth        dw      0   ;average character width.
  dfMaxWidth        dw      0   ;maximum character width.
  dfFirstChar       db      0   ;first character in the font.
  dfLastChar        db      0   ;last character in the font.
  dfDefaultChar     db      0   ;default character for out of range.
  dfBreakChar       db      0   ;character to define wordbreaks.
  dfWidthBytes      dw      0   ;number of bytes in each row.
  dfDevice          dd      0   ;offset to device name.
  dfFace            dd      0   ;offset to face name.
  dfBitsPointer     dd      0   ;bits pointer.
  dfBitsOffset      dd      0   ;offset to the begining of the bitmap.
                                ;on the disk, this is relative to the
                                ;begining of the file. In memory this is
                                ;relative to the begining of this structure.
                    db      0   ;reserved -- added 20/12/89 -gets next fields on
                                ;word boundaries
;  dfFlags           dd      0   ;Windows 3 field added 20/12/89
;  dfAspace          dw      0   ;Windows 3 field added 20/12/89
;  dfBspace          dw      0   ;Windows 3 field added 20/12/89
;  dfCspace          dw      0   ;Windows 3 field added 20/12/89
;  dfColorPointer    dd      0   ;Windows 3 field added 3/1/90
;  dfReserved        dd      4 dup (0);Windows 3 field -- added 3/4/90


  dfCharTable       dw      0   ;area for storing the character table,
                                ;facename, device name (opt), and bitmap.

FONTINFO        ends

FONTINFOEXTRA       equ     30     ;number of extra bytes added to FontInfo
                                   ;before dfCharTable for >64K fonts.

;------------------------------------------------------------------------------
;       dfType -- Font Type definitions
;


PF_BITS_IS_ADDRESS  equ     4           ;indicates thet the dfBitsOffset field
                                        ;is an absolute memory address and
                                        ;should not be altered.
PF_DEVICE_REALIZED  equ     10000000B   ;indicates that the font is device
                                        ;realised.
PF_RASTER_TYPE      equ     0           ;These bits give the font type
PF_VECTOR_TYPE      equ     1
PF_OTHER1_TYPE      equ     2
PF_OTHER2_TYPE      equ     3


;------------------------------------------------------------------------------
;       dfWeight parameter definitions
;       Font weights lightest to darkest.
;

FW_DONTCARE             equ     0d
FW_THIN                 equ     100d
FW_EXTRALIGHT           equ     200d
FW_LIGHT                equ     300d
FW_NORMAL               equ     400d
FW_MEDIUM               equ     500d
FW_SEMIBOLD             equ     600d
FW_BOLD                 equ     700d
FW_EXTRABOLD            equ     800d
FW_HEAVY                equ     900d

FW_ULTRALIGHT           equ     FW_EXTRALIGHT
FW_REGULAR              equ     FW_NORMAL
FW_DEMIBOLD             equ     FW_SEMIBOLD
FW_ULTRABOLD            equ     FW_EXTRABOLD
FW_BLACK                equ     FW_HEAVY


;------------------------------------------------------------------------------
;       dfFlags -- Flags Definitions
;

DFF_FIXED               equ     0001h   ;font is fixed pitch
DFF_PROPORTIONAL        equ     0002h   ;font is proportional pitch
DFF_ABCFIXED            equ     0004h   ;font is an ABC fixed font
DFF_ABCPROPORTIONAL     equ     0008h   ;font is an ABC propotional pitch
DFF_1COLOR              equ     0010h   ;font is one colour
DFF_16COLOR             equ     0020h   ;font is 16 colours
DFF_256COLOR            equ     0040h   ;font is 256 colours
DFF_RGBCOLOR            equ     0080h   ;font is RGB colours

;==============================================================================
;       GLYPHENTRY -- Glyph Entry data structure
;

GLYPHENTRY      struc

  geWidth       dw      ?       ;width of character bitmap in pixels
  geOffset      dw      ?       ;pointer to the bits

GLYPHENTRY      ends


;==============================================================================
;       LOGFONT -- The Logical Font Descriptor data structure
;

LOGFONT         struc

  lfHeight            dw      0
  lfWidth             dw      0
  lfEscapement        dw      0
  lfOrientation       dw      0
  lfWeight            dw      0
  lfItalic            db      0
  lfUnderline         db      0
  lfStrikeOut         db      0
  lfCharSet           db      0
  lfOutPrecision      db      0
  lfClipPrecision     db      0
  lfQuality           db      0
  lfPitchAndFamily    db      0
  lfFaceName          db      0 ;A null terminated variable length field for
                                ;the face name. Not more than 32 bytes in total.

LOGFONT         ends


;------------------------------------------------------------------------------
;       lfWeight parameter definitions
;       These are the same as the FONTINFO.dfWeight definitions
;

;------------------------------------------------------------------------------
;       Character Set (lfCharSet) definitions
;

ANSI_CHARSET            equ     0
OEM_CHARSET             equ     255

;------------------------------------------------------------------------------
;       Output Precision (lfOutPrecision) definitions
;

OUT_DEFAULT_PRECIS      equ     0
OUT_STRING_PRECIS       equ     1
OUT_CHARACTER_PRECIS    equ     2
OUT_STROKE_PRECIS       equ     3


;------------------------------------------------------------------------------
;       Clipping Precision (lfClipPrecision) definitions
;

CLIP_DEFAULT_PRECIS     equ     0
CLIP_CHARACTER_PRECIS   equ     1
CLIP_STROKE_PRECIS      equ     2

;------------------------------------------------------------------------------
;       Output Quality (lfQuality) definitions
;

DEFAULT_QUALITY         equ     0
DRAFT_QUALITY           equ     1
PROOF_QUALITY           equ     2

;------------------------------------------------------------------------------
;       Font Pitch and Family (lfPitchAndFamily) definitions
;

DEFAULT_PITCH           equ 00000000b
FIXED_PITCH             equ 00000001b
VARIABLE_PITCH          equ 00000010b

FF_DONTCARE             equ 00000000b   ;Don't care or don't know.
FF_ROMAN                equ 00010000b   ;Variable stroke width, serifed -
                                        ;Times Roman, Century Schoolbook, etc.
FF_SWISS                equ 00100000b   ;Variable stroke width, sans-serifed -
                                        ;Helvetica, Swiss, etc.
FF_MODERN               equ 00110000b   ;Constant stroke width, serifed or
                                        ;sans-serifed - Pica, Elite, Courier,
                                        ;etc.
FF_SCRIPT               equ 01000000b   ;Cursive, etc.
FF_DECORATIVE           equ 01010000b   ;Old English, etc.


;==============================================================================
;       TEXTMETRIC -- Basic Font Metrics data structure
;

TEXTMETRIC      struc

  tmHeight              dw  0     ; Ascent+Descent
  tmAscent              dw  0     ; Pixels above the baseline
  tmDescent             dw  0     ; Pixels below the baseline
  tmInternalLeading     dw  0     ; Internal leading included in font
  tmExternalLeading     dw  0     ; Prefered extra space between lines
  tmAveCharWidth        dw  0     ; Of the letter 'X'
  tmMaxCharWidth        dw  0
  tmWeight              dw  0
  tmItalic              db  0
  tmUnderlined          db  0
  tmStruckOut           db  0
  tmFirstChar           db  0
  tmLastChar            db  0
  tmDefaultChar         db  0     ; dfDefaultChar+dfFirstChar
  tmBreakChar           db  0     ; dfBreakChar+dfFirstChar
  tmPitchAndFamily      db  0     ; Low bit zero if fixed pitch, one if
                                  ; variable. Family in high nibble.
  tmCharSet             db  0
  tmOverhang            dw  0
  tmDigitizedAspectX    dw  0     ; Digitization aspect ratio
  tmDigitizedAspectY    dw  0     ; in X and Y.

TEXTMETRIC     ends

;==============================================================================
;       TEXTXFORM -- The Actual Text Appearance Information data structure
;

TEXTXFORM       struc

  ftHeight            dw  0
  ftWidth             dw  0
  ftEscapement        dw  0
  ftOrientation       dw  0
  ftWeight            dw  0
  ftItalic            db  0
  ftUnderline         db  0
  ftStrikeOut         db  0
  ftOutPrecision      db  0
  ftClipPrecision     db  0
  ftAccelerator       dw  0
  ftOverhang          dw  0

TEXTXFORM       ends


;------------------------------------------------------------------------------
;       ftWeight parameter definitions
;       These are the same as the FONTINFO.dfWeight definitions
;


;------------------------------------------------------------------------------
;       ftOutPrecision parameter definitions
;       These are the same as the LOGFONT.lfOutPrecision definitions
;

;------------------------------------------------------------------------------
;       ftClipPrecision parameter definitions
;       These are the same as the LOGFONT.lfClipPrecision definitions
;
