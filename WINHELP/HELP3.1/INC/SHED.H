/*****************************************************************************
*                                                                            *
*  SHED.H                                                                    *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This header file exports concepts from SHED that are needed elsewhere,    *
*  most notably in the bitmap library.                                       *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:  (date)                                          *
*                                                                            *
*****************************************************************************/

_subsystem( shed );

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

/* Lengths of strings in HS structure: */
#define cbMaxHotspotName  256
#define cbMaxBinding      256

#define bHotspotVersion1  1

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

/* Hotspot Header */
typedef struct tagHSH
{
  BYTE  bHotspotVersion;        /* Hotspot Structure version */
  WORD  wcHotspots;             /* # of hotspots in hypergraphic */
  LONG  lcbData;                /* length of variable data */
} HSH, FAR *LPHSH;

/* Hotspot info.
 *   REVIEW:  szHotspotName and szBinding should be rgch's, not sz's.
 */
typedef struct tagHS
{
  char      szHotspotName [cbMaxHotspotName];  /* hotspot name */
  char      szBinding [cbMaxBinding];          /* binding data */
  BYTE      bBindType;      /* binding type */
  BYTE      bAttributes;    /* hotspot attributes */
  RECT      rect;           /* bounding rectangle */
} HS, FAR *LPHS;

/* This is the callback function type for the hotspot processing
 * function FEnumHotspotsLphsh().
 */
typedef void (FAR PASCAL * PFNLPHS )( LPHS, HANDLE );  // callback for hotspot processing

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

/* REVIEW:  This function exists in bitmap\bmio.c.  It is used by the
 *   help compiler, and should be used by shed.  Is this the right
 *   place for it?
 */
BOOL PASCAL FEnumHotspotsLphsh( LPHSH, LONG, PFNLPHS, HANDLE );
