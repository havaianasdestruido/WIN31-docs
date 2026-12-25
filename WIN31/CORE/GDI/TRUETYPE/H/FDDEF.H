/*********************************************************************\
* Module Name: FDDEF.H
*
* OS/2 Intelligent Font Interface
*
* Copyright (c) 1989  IBM Corporation
* Copyright (c) 1989  Microsoft Corporation
*
\*********************************************************************/

/* */
/* All fields of the IFIMETRICS structure are constant attributes of the */
/* font, ie they are unaffected by transformations such as shear, etc. */
/* */

/* Typedef the Font Driver entry points  */
/*-------------------------------------- */

/* FdLoadFontFile */
typedef HFF  (FAR PASCAL * PFDLFF )(PSZ pszFileName); 

/* FdQueryFaces */
typedef LONG (FAR PASCAL * PFDQF )(HFF hff, PIFIMETRICS pifim,
                                   ULONG cMetricLen, ULONG cFontCount,
                                   ULONG cStart);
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
typedef LONG (FAR PASCAL * PFDQFA )(HFC hfc, ULONG iQuery, PBYTE pBuffer,
                                    ULONG cb, PGLYPH pagi, GLYPH gistart);

/* FdQueryCharAttr */
typedef LONG (FAR PASCAL * PFDQCA )(HFC hfc, PCHARATTR pCharAttr, PBITMAPMETRICS pbmm);
