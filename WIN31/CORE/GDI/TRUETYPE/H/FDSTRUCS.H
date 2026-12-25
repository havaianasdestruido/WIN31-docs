/*********************************************************************\
* Module Name: FDSTRUCS.H
*
* OS/2 Intelligent Font Interface
*
* Copyright (c) 1989  IBM Corporation
* Copyright (c) 1989  Microsoft Corporation
*
\*********************************************************************/

#define FACESIZE 32
#define GLYPHNAMESIZE 16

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
#define FD_QUERY_KERNINGPAIRS   3L

/* Query char subfunction */
#define FD_QUERY_CHARIMAGE      1L
#define FD_QUERY_OUTLINE        2L
#define FD_QUERY_BITMAPMETRICS  4L

typedef USHORT GLYPH; /* gi */
typedef GLYPH FAR *PGLYPH; /* pgi */

typedef struct _ABC_TRIPLETS /*abc*/
{
   LONG  lA;
   ULONG ulB;
   LONG  lC;
}ABC_TRIPLETS;

typedef ABC_TRIPLETS FAR *PABC_TRIPLETS;

#ifndef INCL_IFI
typedef struct _POINTFX { /* ptfx */
    FIXED x;
    FIXED y;
} POINTFX;
typedef POINTFX FAR *PPOINTFX;
#endif

typedef struct _BITMAPMETRICS /* bmm */
{
     SIZEL     sizlExtent;
     ULONG     cyAscent;
     POINTFX	pfxOrigin;    /* Return character origin. */
     POINTFX	pfxCharInc;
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
     LONG      eKerningAmount;
} FD_KERNINGPAIRS;


typedef struct _CONTEXTINFO /* ci */
{
     ULONG     cb;        /* Length in bytes of this structure. */
     ULONG     fl;        /* Flags. */
     SIZEL     sizlPPM;    /* Device resolution in pels/meter. */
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
} POLYGONHEADER;

typedef POLYGONHEADER FAR *PPOLYGONHEADER;

typedef struct _PRIMLINE { /* */
  ULONG iType;	/* Must be FD_PRIM_LINE */
  POINTFX pte;
} PRIMLINE;

typedef PRIMLINE FAR *PPRIMLINE;

typedef struct _PRIMSPLINE { /* */
  ULONG iType;	/* Must be FD_PRIM_SPLINE */
  POINTFX pte[3];
} PRIMSPLINE;

typedef PRIMSPLINE FAR *PPRIMSPLINE;

/*
 * The names of these were changed to avoid conflict with PRIM_LINE which is
 * defined ion some other header file.
 */
#define FD_POLYGON_TYPE 24
#define FD_PRIM_LINE 1
#define FD_PRIM_SPLINE 3

//#endif
