;/*	GDIFENG.INC

LF_FACESIZE_FENG    equ 40
UNIQSIZE	    equ 60
FILENAME_SIZE	    equ 14

;definitions for fsSelection:

IFIMETRICS_ITALIC	equ 0001h
IFIMETRICS_UNDERSCORE	equ 0002h
IFIMETRICS_OVERSTRUCK	equ 0010h
IFIMETRICS_BOLD 	equ 0020h
IFIMETRICS_NEGATIVE	equ 0004h
IFIMETRICS_HOLLOW	equ 0008h
IFIMETRICS_REGULAR	equ 0040h

;definitions for fsType:

IFIMETRICS_FIXED	equ 0001h
IFIMETRICS_LICENSED	equ 0002h
IFIMETRICS_SPARSE	equ 0004h

;query face attribute sub-functions.  Type of queries are:

FD_QUERY_ABC_WIDTHS	equ 0002h
FD_QUERY_KERNINGPAIRS	equ 0003h
FD_QUERY_WIDTHTABLE	equ 0004h
FD_QUERY_LINEAR_THRESHOLD   equ 0008h

if 0
*/

#define FD_QUERY_ABC_WIDTHS	  2
#define FD_QUERY_KERNINGPAIRS	  3
#define FD_QUERY_WIDTHTABLE	  4
#define FD_QUERY_LINEAR_THRESHOLD 8

/*
endif


;query character attributes sub-functions.  Note: some of these functions can
;be ORed together, eg., to get the bmp image as well as the bmp metrics in
;a single call to the FE.

FD_QUERY_CHARIMAGE	equ 0001h
FD_QUERY_OUTLINE	equ 0002h
FD_QUERY_BITMAPMETRICS	equ 0004h
FD_QUERY_NATIVE_OUTLINE equ 0020h

;general contstants:

FILENAME_LENGTH     equ 80
SQRT2		    equ 016A0Ah
SQRT2DIV2	    equ 0b505h
INCHPERMETER	    equ 39
PATH_LENGTH	    equ 128		;length of full DOS path name
DOS_FILENAME	    equ 13		;length of DOS file name plus NULL
UNITY		    equ 0100h		;one in 8.8 notation
SIM_ITALIC	    equ 57h		;sin(20deg) in 8.8 notation
HALF16DOT16	    equ 8000h
WIN_VERSION	    equ 310h
GDI_VERSION	    equ 101h

OF_READ 	    equ 0
OF_READWRITE	    equ 2
SEEK_BEG	    equ 0

EXT_LEADING_POS     =	1		;force external leading to be >= 0

;meaning of various bits in wRasterizerEnabled

RASTERIZER_ENABLED  equ 01h
PRE_BUILD_ENABLED   equ 02h
ADD_ALL_WIDTHS	    equ 04h
USE_TT_ONLY	    equ 08h
NO_DC		    equ 100h
NO_FONTCONTEXT	    equ 200h
REGULAR_SETUP	    equ 1000h
TTF_COLLISION_TO_TT equ 2000h
TTF_NO_NAME_TO_TT   equ 4000h

WIDTH_HAVE_STD_SIZE equ 01h

FIXED		struc
    fract	dw  0
    value	dw  0
FIXED		ends

POINTFX 	struc
    pt_x	db  size FIXED dup (0)
    pt_y	db  size FIXED dup (0)
POINTFX 	ends

MAT2		struc
    eM11	db  size FIXED dup (0)	;16.16 fixed point notation
    eM12	db  size FIXED dup (0)	;16.16 fixed point notation
    eM21	db  size FIXED dup (0)	;16.16 fixed point notation
    eM22	db  size FIXED dup (0)	;16.16 fixed point notation
MAT2		ends

BITMAPMETRICS	struc
    sizlExtent	dd  0			;X-extent of glyph bitmap
		dd  0			;Y-extent of glyph bitmap
    pfxOrigin	db  size POINTFX dup (0);where char origin is returned
    pfxCharInc	db  size POINTFX dup (0);by how much the device has to adv. by
BITMAPMETRICS	ends

CHARATTR	struc
    caSize	dd  0	    ;size of this structure
    iQuery	dd  0	    ;type of query
    gi		dw  0	    ;glyph index in font
    lpBuffer	dd  0	    ;far ptr to bmp buffer
    dwBufferLen dd  0	    ;size of bmp buffer in bytes
CHARATTR	ends

CONTEXTINFO	struc
    cb		dd  0	    ;size of structure
    pfxSpot	db  size POINTFX dup (0);spot size in pels (16.16) for X and Y
    matXform	db  (size MAT2) dup(0)
CONTEXTINFO	ends

PANOSE		struc		;*/    typedef struct { 		/*
    bFamilyKind 	db  0	;*/	   BYTE    bFamilyKind; 	/*
    bSerifStyle 	db  0	;*/	   BYTE    bSerifStyle; 	/*
    bWeight		db  0	;*/	   BYTE    bWeight;		/*
    bProportion 	db  0	;*/	   BYTE    bProportion; 	/*
    bContrast		db  0	;*/	   BYTE    bContrast;		/*
    bStrokeVariation	db  0	;*/	   BYTE    bStrokeVariation;	/*
    bArmStyle		db  0	;*/	   BYTE    bArmStyle;		/*
    bLetterform 	db  0	;*/	   BYTE    bLetterform; 	/*
    bMidline		db  0	;*/	   BYTE    bMidline;		/*
    bXHeight		db  0	;*/	   BYTE    bXHeight;		/*
PANOSE		ends		;*/    } PANOSE;			/*

;definitions for bProportion:

PANOSE_FIXED_PITCH	equ  9

;definitions for bFamilyKind:

PANOSE_FK_ANY		equ  0
PANOSE_FK_NOFIT 	equ  1
PANOSE_FK_TEXT		equ  2
PANOSE_FK_SCRIPT	equ  3
PANOSE_FK_DECORATIVE	equ  4
PANOSE_FK_PICTORIAL	equ  5

;definitions for bContrast:

PANOSE_C_ANY	       equ  0
PANOSE_C_NOFIT	       equ  1
PANOSE_C_NONE	       equ  2

POLYGONHEADER	struc
    ulCb	dd  0
    ulType	dd  0
    ptfxStart	db  (size POINTFX) dup(0)
POLYGONHEADER	ends

;outline format related constants:  these words indentify the kind of curve
;that is to be generated from the points given.

FD_POLYGON_TYPE     equ 24
FD_PRIM_LINE	    equ 1
FD_PRIM_QSPLINE     equ 2
FD_SPLINE	    equ 3


ifdef	RECT
ifdef	PTTYPE

IFIMETRICS	struc
    ifmcb		    dw	0   ;Size of this stucture
    ifmsYMax		    dw	0   ;Maximum height above baseline of any char N
    ifmsYMin		    dw	0   ;Maximum depth below baseline of any char  N
    ifmusWeightClass	    dw	0   ;Character weight, 1-9 (1=ultra-light)     I
    ifmsMaxCharInc	    dw	0   ;Maximum character increment	       N
    ifmsAveCharWidth	    dw	0   ;Weighted average character width	       N
    ifmgiFirstChar	    dw	0   ;Number of first glyph in font	       I
    ifmgiLastChar	    dw	0   ;Number of last glyph in font	       I
    ifmPanose		    db	(size PANOSE) dup(0)	;Panose number
    ifmfsSelection	    dw	0   ;Font selection flags (see #defines)       B
    ifmfsType		    dw	0   ;Type indicators  (see #defines)	       B
    ifmsCharSlopeRise	    dw	0   ;Slope angle Rise / Run   1 vertical
    ifmsCharSlopeRun	    dw	0   ;			      0 vertical
    ifmsItalicAngle         dw  0   ;Italic angle 1/10 of degree
    ifmsEmSquare	    dw	0   ;Em Square size			       N
    ifmsAscender	    dw	0   ;Maximum height above baseline of any char N
    ifmsDescender	    dw	0   ;Maximum depth below baseline of any char  N
    ifmsLineGap 	    dw	0   ;Maximum depth below baseline of any char  N
    ifmsCapEmHeight	    dw	0   ;Height of uppercase M		       N
    ifmsXHeight 	    dw	0   ;Nominal height of lowercase	       N
    ifmrcFontBox	    db	(size RECT) DUP(0)  ;Font bounding box	       N
    ifmsMacAscender	    dw	0   ;Maximum height above baseline of any char N
    ifmsMacDescender	    dw	0   ;Maximum depth below baseline of any char  N
    ifmsMacLineGap	    dw	0   ;Maximum depth below baseline of any char  N
    ifmusMinimumPPEM	    dw	0   ;Minimum point ppem 		       N
    ifmptSubscriptSize	    db	(size PTTYPE) dup (0)	;Size of subscript     N
    ifmptSubscriptOffset    db	(size PTTYPE) dup (0)	;Offset of subscript   N
    ifmptSuperscriptSize    db	(size PTTYPE) dup (0)	;Size of superscript   N
    ifmptSuperscriptOffset  db	(size PTTYPE) dup (0)	;Offset of superscript N
    ifmsStrikeoutSize	    dw	0   ;Strikeout size			       N
    ifmsStrikeoutPosition   dw	0   ;Strikeout position 		       N
    ifmsUnderscorePosition  dw	0   ;Underscore position		       N
    ifmsUnderscoreSize	    dw	0   ;Underscore size			       N

    ifmpFamilyname	    dw	0   ;ptr to Font Family Name, e.g. Roman
    ifmsFamilynameLength    dw	0
    ifmpFacename	    dw	0   ;ptr to Face name, e.g. Tms Rmn Bold Italic
    ifmsFacenameLength	    dw	0
    ifmpStyleName	    dw	0   ;ptr to Style string
    ifmsStyleNameLength     dw	0
    ifmpUniqueName	    dw	0   ;ptr to Unique indentifier for this font
    ifmsUniqueNameLength    dw	0
IFIMETRICS	ends
endif
endif

EFontFEHeader	struc
    efhNumEntries	dw  0
    efhFlags		dw  0
    efhMaxEntries	dw  0
EFontFEHeader	ends

FE_HEAP_INCREMENT   equ     8	;# of entries to add in (Re)Alloc
FE_INIT_HEAP_SIZE   equ     FE_HEAP_INCREMENT * (size EFontBasicData)+size EFontFEHeader
FE_PACKED_DENSLY    equ     01h ;if set, use easy way to compute offset
ENUM_FACE_ONLY      equ     1   ;if set enumerate by face name only
ENUM_THIS_ONE       equ     2   ;enumerate this font anyway

EFontBasicData	struc
    efbType		dw  0	; Type field for the font.
    efbSizeEM		dw  0	;N
    efbHff		dd  0	;handle to IFI font
    efbAscent		dw  0	; Baseline offset from char cell top.
    efbInternalLeading	dw  0	; Internal leading included in font
    efbExternalLeading	dw  0	; Prefered extra space between lines
    efbItalic		db  0	; Flag specifying if italic.
    efbUnderline	db  0	; Flag specifying if underlined.
    efbStrikeOut	db  0	; Flag specifying if struck out.
    efbWeight		dw  0	; Weight of font.
    efbCharSet		db  0	; Character set of font.
    efbPixWidth 	dw  0	; Width field for the font.
    efbPixHeight	dw  0	; Height field for the font.
    efbPitchAndFamily	db  0	; Flag specifying pitch and family.
    efbAvgWidth 	dw  0	; Average character width.
    efbMaxWidth 	dw  0	; Maximum character width.
    efbFirstChar	db  0	; First character in the font.
    efbLastChar 	db  0	; Last character in the font.
    efbDefaultChar	db  0	; Default character for out of range.
    efbBreakChar	db  0	; Character to define wordbreaks.

    efbFlags		db  0	;needed for word alignment
    efbMinSize		dw  0	;Minimum height [pels] font can be rendered at.
    efbCharBias 	dw  0	;
    efbFamilyAtom	dw  0	;Atom of family name of font
    efbFaceAtom 	dw  0	;Atom of face name of font
    efbSubFaceAtom	dw  0	;Atom of sub family name of font
    efbFileNameAtom	dw  0	;Atom of outline font file name
EFontBasicData	ends

ERealizedFont       struc                                                    ;*/ typedef    struct {            /*
  erType            dw      0   ; Type field for the font.                   ;*/   short      erType;           /*
  erPoints          dw      0   ; Point size of font.                        ;*/   short      erPoints;         /*
  erVertRes         dw      0   ; Vertical digitization.                     ;*/   short      erVertRes;        /*
  erHorizRes        dw      0   ; Horizontal digitization.                   ;*/   short      erHorizRes;       /*
  erAscent          dw      0   ; Baseline offset from char cell top.        ;*/   short      erAscent;         /*
  erInternalLeading dw      0   ; Internal leading included in font          ;*/   short      erInternalLeading;/*
  erExternalLeading dw      0   ; Prefered extra space between lines         ;*/   short      erExternalLeading;/*
  erItalic          db      0   ; Flag specifying if italic.                 ;*/   char       erItalic;         /*
  erUnderline       db      0   ; Flag specifying if underlined.             ;*/   char       erUnderline;      /*
  erStrikeOut       db      0   ; Flag specifying if struck out.             ;*/   char       erStrikeOut;      /*
  erWeight          dw      0   ; Weight of font.                            ;*/   short      erWeight;         /*
  erCharSet         db      0   ; Character set of font.                     ;*/   char       erCharSet;        /*
  erPixWidth        dw      0   ; Width field for the font.                  ;*/   short      erPixWidth;       /*
  erPixHeight       dw      0   ; Height field for the font.                 ;*/   short      erPixHeight;      /*
  erPitchAndFamily  db      0   ; Flag specifying pitch and family.          ;*/   char       erPitchAndFamily; /*
  erAvgWidth        dw      0   ; Average character width.                   ;*/   short      erAvgWidth;       /*
  erMaxWidth        dw      0   ; Maximum character width.                   ;*/   short      erMaxWidth;       /*
  erFirstChar       db      0   ; First character in the font.               ;*/   char       erFirstChar;      /*
  erLastChar        db      0   ; Last character in the font.                ;*/   char       erLastChar;       /*
  erDefaultChar     db      0   ; Default character for out of range.        ;*/   char       erDefaultChar;    /*
  erBreakChar       db      0   ; Character to define wordbreaks.            ;*/   char       erBreakChar;      /*
  erWidthBytes      dw      0   ; Number of bytes in each row.               ;*/   short      erWidthBytes;     /*
  erDevice          dd      0   ; Offset to device name.                     ;*/   long       erDevice;         /*
  erFace            dd      0   ; Offset to face name.                       ;*/   long       erFace;           /*
  erBitsPointer     dd      0   ; Bits pointer.                              ;*/   long       erBitsPointer;    /*
  erBitsOffset      dd      0   ; Offset to the begining of the bitmap.      ;*/   long       erBitsOffset;     /*
  erFlags           db      0   ; flags, and word align the stuff to come    ;*/   char       erFlags;          /*
  erUnderlinePos    dw      0   ; underline position relative to cell origin ;*/   short      erUnderlinePos;   /*
  erUnderlineThick  dw      0   ; underline thickness                        ;*/   short      erUnderlineThick; /*
  erStrikeoutPos    dw      0   ; Strikeout position relative to cell origin ;*/   short      erStrikeoutPos;   /*
  erStrikeoutThick  dw      0   ; strikeout thickness                        ;*/   short      erStrikeoutThick; /*
  erEFontIndex      dw      0   ; Index into FE data base to entry for thefnt;*/   short      erEFontIndex;     /*
  erEM              dw      0   ; Notional size of EM.                       ;*/   short      erEM;             /*
  erSpotSizeX       dd      0   ; 16.16 number defining spot size of device  ;*/   long       erSpotSizeX;      /*
  erSpotSizeY       dd      0   ;  WRT unity pel                             ;*/   long       erSpotSizeY;      /*
  erEscapement	    dw	    0	; Escapement of font.			     ;*/   short      erEscapement;	/*
  erScaleX	    dw	    0	; Scale factor along escapement vector	     ;*/   short      erScaleX; 	/*
  erHeightEM        dw      0   ; Height of the EM in device units.          ;*/   short      erHeightEM;       /*
  erCharBias        dw      0   ; Amount to add to any char when rasterizing.;*/   short      erCharBias;       /*
  erhFontFile       dd      0   ; Handle to engine font file.                ;*/   long       erhFontFile;      /*
  erhPFont          dw      0   ; Handle to actual physical font.            ;*/   short      erhPFont;         /*
  erTempOffset      dw      0   ; Offset to scratch area where bmp is loaded.;*/   short      erTempOffset;     /*
  erTempBufferSize  dw      0   ; Size of that buffer.                       ;*/   short      erTempBufferSize; /*
  erWidthTable      dw      0   ; Table of character increments (widths).    ;*/   short      erWidthTable;     /*
  erACTable         dw      0   ; Offset to table of A and C spaces of glyphs;*/   short      erACTable;        /*
  erSizePFont       dd      0   ; Size of physical font object.              ;*/   long       erSizePFont;      /*
  erBlockSizeInc    dd      0   ; Amount by which to increment glyph cache me;*/   long       erBlockSizeInc;   /*
  erCurrOffset      dd      0   ; Offset to next character's bitmap.         ;*/   long       erCurrOffset;     /*
  erFreeSize        dd      0   ; Size of available space for glyphs in cache;*/   long       erFreeSize;       /*
  erFacename	    db	    LF_FACESIZE_FENG dup(0) ; The actual facename    ;*/   char       erFacename [0];	/*
ERealizedFont       ends                                                     ;*/ } EREALIZEDFONT;               /*

EFTHeader           struc
    eftCount        dw      0   ; # of entries in this table.
    eftMaxCount     dw	    0	; max. # of entries currently possible.
    eftTotalMem     dd	    0	; Total amount of mem. used for e fonts.
    eftEntries	    db	    0	; 1st entry in EFT
EFTHeader	    ends

;meaning of bits in eftFlags WORD:

LINKED		    equ     10h
IS_SCREEN_FONT	    equ     20h

EFTEntry	    struc
    eftHandle	    dw	    0	; handle to EFont
    eftFlags	    dw	    0	; various flags
    eftUseCount     dw	    0	; # of DCs this font is selected into
    eftIndex	    dw	    0	; index in FE data base
    eftLogHeight    dw	    0	; Logical height of font
    eftScaleX	    dw	    0	; Scaling factor of font along escapement
    eftDigitY	    dw	    0	; Rasterization in Y
    eftDigitX	    dw	    0	; Rasterization in X
    eftSpotSizeX    dd	    0
    eftSpotSizeY    dd	    0
    eftEscapement   dw	    0	; Escapement of realized font
EFTEntry	    ends

NEW_ENTRIES	    equ     8	;this must be a power of two!

ifdef	fsCharOffset
EXTRA_HEADER_STUFF  equ     fsCharOffset-fsFlags
endif
INIT_CHARS	    equ     70	;initially allocate room for 70 glyphs

;meaning of bits in erFlags:

BIGFONT 	    equ 80h
TT_GEN_ERROR	    equ 40h
USE_OUTLINE_FORMAT  equ 20h
ROTATED 	    equ 10h
CHAR_WIDTHS_LOADED  equ 01h
ABC_WIDTHS_LOADED   equ 02h
SYNTH_ITALIC	    equ 04h		;also used in eftFlags

GLYPHMETRICS	struc			;to be moved into GDIDEFS.INC
    gmBlackBoxX     dw	0
    gmBlackBoxY     dw	0
    gmGlyphOriginX  dw	0
    gmGlyphOriginY  dw	0
    gmCellIncX	    dw	0
    gmCellIncY	    dw	0
GLYPHMETRICS	ends

ifdef	PTTYPE				;account for dependencies

POLYRECT    struc
    prCount	    dw	0
    prPoints	    db	(size PTTYPE) dup (0)
POLYRECT    ends

endif

NormalCharOffset    struc
  ncoWidth	dw  ?
  ncoOffset	dw  ?
NormalCharOffset    ends

BigCharOffset	    struc
  bcoWidth	dw  ?
  bcoOffset	dd  ?
BigCharOffset	    ends

ifdef	TEXTMETRIC
ifdef	RECT
ifdef	PTTYPE

;I: some integer constant.  N: some value in notional units of font.
;D: some value in device units, pt: points (1pt=1/72")

OutlineTextMetrics  struc	    ;						 */ typedef struct {		   /*
  otmSize		    dw	0   ;Size of this structure			 */ UINT    otmSize;		   /*
  otmTextMetrics	    db	(size TEXTMETRIC) dup (0)   ;text metrics      D */ TEXTMETRIC otmTextMetrics;	   /*
  otmFiller		    db	0   ;to WORD align this structure		 */ BYTE    otmFiller;		   /*
  otmPanose		    db	(size PANOSE) dup(0)	;Panose number		 */ PANOSE  otmPanoseNumber;	   /*
  otmfsSelection	    dw	0   ;Font selection flags (see #defines)       B */ UINT    otmfsSelection;	   /*
  otmfsType		    dw	0   ;Type indicators  (see #defines)	       B */ UINT    otmfsType;		   /*
  otmsCharSlopeRise	    dw	0   ;Slope angle Rise / Run   1 vertical	 */ UINT    otmsCharSlopeRise;	   /*
  otmsCharSlopeRun          dw  0   ;                         0 vertical         */ UINT    otmsCharSlopeRun;      /*
  otmItalicAngle	    dw	0   ;Italic angle 1/10 of degree		 */ UINT    otmItalicAngle;	   /*
  otmEMSquare		    dw	0   ;Em Square size			       N */ UINT    otmEMSquare;	   /*
  otmAscent		    dw	0   ;Maximum height above baseline of any char N */ int     otmAscent;		   /*
  otmDescent		    dw	0   ;Maximum depth below baseline of any char  N */ int     otmDescent; 	   /*
  otmLineGap		    dw	0   ;Maximum depth below baseline of any char  N */ UINT    otmLineGap; 	   /*
  otmsCapEmHeight	    dw	0   ;Height of uppercase M		       N */ UINT    otmsCapEmHeight;	   /*
  otmsXHeight		    dw	0   ;Nominal height of lowercase	       N */ UINT    otmsXHeight;	   /*
  otmrcFontBox		    db	(size RECT) DUP(0)  ;Font bounding box	       N */ RECT    otmrcFontBox;	   /*
  otmMacAscender	    dw	0   ;Maximum height above baseline of any char N */ int     otmMacAscent;	   /*
  otmMacDescender	    dw	0   ;Maximum depth below baseline of any char  N */ int     otmMacDescent;	   /*
  otmMacLineGap 	    dw	0   ;Maximum depth below baseline of any char  N */ UINT    otmMacLineGap;	   /*
  otmusMinimumPPEM	    dw	0   ;Minimum point ppem 		       N */ UINT    otmusMinimumPPEM;	   /*
  otmptSubscriptSize	    db	(size PTTYPE) dup (0)	;Size of subscript     N */ POINT   otmptSubscriptSize;    /*
  otmptSubscriptOffset	    db	(size PTTYPE) dup (0)	;Offset of subscript   N */ POINT   otmptSubscriptOffset;  /*
  otmptSuperscriptSize	    db	(size PTTYPE) dup (0)	;Size of superscript   N */ POINT   otmptSuperscriptSize;  /*
  otmptSuperscriptOffset    db	(size PTTYPE) dup (0)	;Offset of superscript N */ POINT   otmptSuperscriptOffset;/*
  otmsStrikeoutSize	    dw	0   ;Strikeout size			       N */ UINT    otmsStrikeoutSize;	   /*
  otmsStrikeoutPosition     dw	0   ;Strikeout position 		       N */ int     otmsStrikeoutPosition; /*
  otmsUnderscorePosition    dw	0   ;Underscore position		       N */ int     otmsUnderscorePosition;/*
  otmsUnderscoreSize	    dw	0   ;Underscore size			       N */ UINT    otmsUnderscoreSize;    /*
  otmpFamilyname	    dw	0   ;ptr to Font Family Name, e.g. Roman	 */ PSTR    otmpFamilyName;	   /*
  otmpFacename		    dw	0   ;ptr to Face name, e.g. Tms Rmn Bold Italic  */ PSTR    otmpFaceName;	   /*
  otmpStyleName 	    dw	0   ;ptr to Style string			 */ PSTR    otmpStyleName;	   /*
  otmpUniqueName	    dw	0   ;ptr to Unique indentifier for this font	 */ PSTR    otmpFullName;	   /*
OutlineTextMetrics  ends	    ;						 */ } OUTLINETEXTMETRIC, FAR * LPOUTLINETEXTMETRIC; /*
endif
endif
endif

;*/

