/*********************************************************************\
* Module Name: PMIFI.H
*
* OS/2 Intelligent Font Interface
*
* Copyright (c) 1989  IBM Corporation
* Copyright (c) 1989  Microsoft Corporation
*
\*********************************************************************/

#define INCL_IFD

typedef PVOID HFF;      /* Font file handle */
typedef PVOID HFC;      /* Font context handle */

/* Error codes defined to be returned by IFI */
/* NOTE:  The actual values are subject to change */

/*#define PMERR_BUFFER_TOO_SMALL          23003L*/
#define PMERR_FACENAME_NOT_FOUND        23004L
#define PMERR_FD_ALREADY_INSTALLED      23005L
#define PMERR_INVALID_CONTEXTINFO       23006L
#define PMERR_NOT_A_FONT_FILE           23007L
#define PMERR_INVALID_FONT_SELECTION    23008L
#define PMERR_INVALID_FORMAT            23009L
#define PMERR_BUSY_HFC                  230010L
#define PMERR_INVALID_HFC               230011L
#define PMERR_INVALID_INDEX             230012L
#define PMERR_INVALID_QUERY_TYPE        230013L
#define PMERR_CONTEXT_NOT_SET           230014L

/* Query faces subfunction */
#define FD_QUERY_ABC_WIDTHS     2L
#define FD_QUERY_WIDTHTABLE     4L
#define FD_QUERY_GLYPHS         0x80000000L
#define FD_QUERY_KERNPAIRS      3L

/* Query char subfunction */
#define FD_QUERY_CHARIMAGE      1L
#define FD_QUERY_OUTLINE        2L
#define FD_QUERY_BITMAPMETRICS  4L
#define FD_QUERY_LINEAR_THRESHOLD 8L
#define FD_QUERY_GLYPH_INDICES  0x10L

typedef USHORT GLYPH; /* gi */
typedef GLYPH FAR *PGLYPH; /* pgi */

#ifndef INCL_DDI

typedef struct _POINTFX { /* ptfx */
    FIXED x;
    FIXED y;
} POINTFX;
typedef POINTFX FAR *PPOINTFX;

#endif

typedef struct _PANOSE { /* panose */
    BYTE    bFamilyType;
    BYTE    bSerifStyle;
    BYTE    bWeight;
    BYTE    bProportion;
    BYTE    bContrast;
    BYTE    bStrokeVariation;
    BYTE    bArmStyle;
    BYTE    bLetterform;
    BYTE    bMidline;
    BYTE    bXHeight;
} PANOSE;

typedef struct _ABC_TRIPLETS /*abc*/
{
   SHORT  sA;
   USHORT usB;
   SHORT  sC;
}ABC_TRIPLETS;

typedef ABC_TRIPLETS FAR *PABC_TRIPLETS;

typedef struct _BITMAPMETRICS /* bmm */
{
     SIZEL     sizlExtent;
     POINTFX   pfxOrigin;    /* Return character origin. */
     POINTFX   pfxCharInc;   /* Return the device advance width */
} BITMAPMETRICS;
typedef BITMAPMETRICS FAR *PBITMAPMETRICS;

typedef struct _MAT2 /* mat */
{
     FIXED eM11;
     FIXED eM12;
     FIXED eM21;
     FIXED eM22;
} MAT2;

typedef struct _FD_KERNINGPAIRS  /* krnpr */
{
     GLYPH     giFirst;
     GLYPH     giSecond;
     SHORT     sKerningAmount;
} FD_KERNINGPAIRS;


typedef struct _CONTEXTINFO /* ci */
{
     ULONG     cb;        /* Length in bytes of this structure. */
     POINTFX   pfxSpot;   /* Spot size in pels. */
     MAT2      matXform;  /* Notional to Device transform. */
} CONTEXTINFO;

typedef CONTEXTINFO FAR *PCONTEXTINFO;

typedef struct _CHARATTR  /* */
{
    ULONG     cb;
    ULONG     iQuery;   /* Query type. */
    GLYPH     gi;       /* Glyph index in font. */
    PBYTE     pBuffer;  /* Bitmap buffer. */
    ULONG     cbLen;    /* Size of buffer in bytes. */
} CHARATTR;

typedef CHARATTR FAR *PCHARATTR;

//#ifndef INCL_IFI
typedef struct _POLYGONHEADER { /* */
  ULONG cb;
  ULONG iType;	/*  Must be FD_POLYGON_TYPE */
  POINTFX pteStart;
} POLYGONHEADER;

typedef POLYGONHEADER FAR *PPOLYGONHEADER;

typedef struct _FDPOLYCURVE { /* fdpc */
  USHORT iType;  /* Must be either FD_PRIM_LINE, FD_PRIM_SPLINE, */
		/* or FD_PRIM_FLT				*/
  USHORT cptfx; /* Number of points */
  POINTFX pte[0];
} FDPOLYCURVE;

typedef FDPOLYCURVE FAR *PFDPOLYCURVE;

/*
 * The names of these were changed to avoid conflict with PRIM_LINE which is
 * defined ion some other header file.
 */
#define FD_POLYGON_TYPE 24
#define FD_PRIM_LINE 1
#define FD_PRIM_QSPLINE 2

//#endif

/* #defines for fsType in IFIMETRICS  */

#define IFIMETRICS_FIXED       0x0001   /*Fixed pitch */
#define IFIMETRICS_LICENSED    0x0002   /*Font subject of licensing agreement */
#define IFIMETRICS_SPARSE      0x0004   /*Incomplete font */

/* #defines for fsSelection in IFIMETRICS valid for bitmap or outline fonts  */

#define IFIMETRICS_ITALIC      0x0001  /*Italic */
#define IFIMETRICS_UNDERSCORE  0x0002  /*Underscored */
#define IFIMETRICS_OVERSTRUCK  0x0010  /*Overstruck */
#define IFIMETRICS_BOLD        0x0020  /*Overstruck */

/* #defines for fsSelection in IFIMETRICS valid for bitmap fonts */

#define IFIMETRICS_NEGATIVE    0x0004   /*Negative image */
#define IFIMETRICS_HOLLOW      0x0008   /*Outline (hollow) */

typedef struct
{
  USHORT  Offset;              /* offset from the begining of the IFI struc  */
  USHORT  Length;              /* zero terminated string length in bytes     */
} IFINAME;

typedef struct _IFIMETRICS     /* ifim */
{                                                                   /* UNITS */
  UINT    cb;                  /*Size of this stucture                       */
  SHORT   sYMax;               /*Maximum height above baseline of any char N */
  SHORT   sYMin;               /*Maximum depth below baseline of any char  N */
  USHORT  usWeightClass;       /*Character weight, 1-9 (1=ultra-light)     I */
  SHORT   sMaxCharInc;         /*Maximum character increment               N */
  SHORT   sAveCharWidth;       /*Weighted average character width          N */
  GLYPH   giFirstChar;         /*Number of first glyph in font             I */
  GLYPH   giLastChar;          /*Number of last glyph in font              I */
  PANOSE  Panose;              /*Panose number                               */
  USHORT  fsSelection;         /*Font selection flags (see #defines)       B */
  USHORT  fsType;              /*Type indicators  (see #defines)           B */
  SHORT   sCharSlopeRise;      /*Slope angle Rise / Run   1 vertical         */
  SHORT   sCharSlopeRun;       /*                         0 vertical         */
  SHORT   sItalicAngle;        /*Italic angle in 1/10 of degree            B */
  SHORT   sEmSquare;           /*Em Square size                            N */
  SHORT   sAscender;           /*Maximum height above baseline of any char N */
  SHORT   sDescender;          /*Maximum depth below baseline of any char  N */
  SHORT   sLineGap;            /*Maximum depth below baseline of any char  N */
  SHORT   sCapEmHeight;        /*Height of uppercase M                     N */
  SHORT   sXHeight;            /*Nominal height of lowercase               N */
  SHORT   rcFontBox [4];       /*Font bounding box                         N */
  SHORT   sMacAscender;        /*Maximum height above baseline of any char N */
  SHORT   sMacDescender;       /*Maximum depth below baseline of any char  N */
  SHORT   sMacLineGap;         /*Maximum depth below baseline of any char  N */
  USHORT  usMinimumPPEM;       /*Minimum point ppem                        N */
  SHORT   ptSubscriptSize[2];  /*Size in x-direction of subscript          N */
  SHORT   ptSubscriptOffset[2];/*Offset in x-direction of subscript        N */
  SHORT   ptSuperscriptSize[2];/*Size in x-direction of superscript        N */
  SHORT   ptSuperscriptOffset[2];/*Offset in x-direction of superscript      N */
  SHORT   sStrikeoutSize;      /*Strikeout size                            N */
  SHORT   sStrikeoutPosition;  /*Strikeout position                        N */
  SHORT   sUnderscorePosition; /*Underscore position                       N */
  SHORT   sUnderscoreSize;     /*Underscore size                           N */

  IFINAME Familyname;          /*Font Family Name, e.g. Roman                */
  IFINAME Facename;            /*Face name, e.g. Tms Rmn Bold Italic         */
  IFINAME StyleName;           /* Style string                               */
  IFINAME Uniqname;            /* Uniq indentifier for this font             */
} IFIMETRICS;

typedef IFIMETRICS FAR *PIFIMETRICS;

/* FdLoadFontFile */
typedef HFF  (FAR PASCAL * PFDLFF )(PSZ pszFileName, ULONG ulLangageID);

/* FdQueryFaces */
typedef LONG (FAR PASCAL * PFDQF )(HFF hff, ULONG ulOffset, PBYTE pb, ULONG cMetricLen, ULONG cFontCount, ULONG cStart);

/* FdConvertFontFile */
typedef LONG (FAR PASCAL * PFDCFF )(PSZ pszSrc, PSZ pszDestDir, PSZ pszName);

/* FdClaimFontFile */
typedef LONG (FAR PASCAL * PFDCLF )(PSZ pszFileName);

/* FdUnloadFontFile  */
typedef LONG (FAR PASCAL * PFDUFF )(HFF hff);   

/* FdOpenFontContext */
typedef HFC  (FAR PASCAL * PFDOFC )(HFF hff, ULONG ulFont);

/* FdSetFontContext  */
typedef LONG (FAR PASCAL * PFDSFC )(HFC hfc, PCONTEXTINFO pci);

/* FdCloseFontContext */
typedef LONG (FAR PASCAL * PFDCFC )(HFC hfc);    

/* FdQueryFaceAttr */
typedef LONG (FAR PASCAL * PFDQFA )(HFC hfc, ULONG iQuery, PBYTE pBuffer,ULONG cb, PGLYPH pagi, GLYPH gistart);

/* FdQueryCharAttr */
typedef LONG (FAR PASCAL * PFDQCA )(HFC hfc, PCHARATTR pCharAttr, PBITMAPMETRICS pbmm);

/* FdQueryMetrics */
typedef LONG (FAR PASCAL * PFDQM) (HFF hff, ULONG ulTable, ULONG ulOffset, PBYTE pb, ULONG cb);

typedef struct _FDDISPATCH { /* fdisp */
        PFDLFF  FdLoadFontFile;
        PFDQF   FdQueryFaces;
        PFDQM   FdQueryMetrics;
        PFDUFF  FdUnloadFontFile;
        PFDOFC  FdOpenFontContext;
        PFDSFC  FdSetFontContext;
        PFDCFC  FdCloseFontContext;
        PFDQFA  FdQueryFaceAttr;
	PFDQCA	FdQueryCharAttr;
	PFDCLF	FdClaimFontFile;
        PFDCFF  FdConvertFontFile;
} FDDISPATCH;
typedef FDDISPATCH FAR *PFDDISPATCH;

typedef struct _FDHEADER { /* fdhdr */
        ULONG   cbLength;               /* Length of FDHEADER */
        UCHAR   strId[16];              /* String 'OS/2 FONT DRIVER' */
        UCHAR   szTechnology[40];       /* Identifier of Font Driver technology */
        ULONG   ulVersion;              /* IFI version number (0x0100) */
        ULONG   ufDeviceCaps;           /* Capabilities of device */
        PFDDISPATCH pfddisp;
} FDHEADER;

typedef FDHEADER FAR *PFDHEADER;

#define OK     0
#define ERROR  -1

#define IFI_VERSION 10
#define FD_DISPATCH_COUNT  11
#define DISPATCHTABLE "FONT_DRIVER_DISPATCH_TABLE"
