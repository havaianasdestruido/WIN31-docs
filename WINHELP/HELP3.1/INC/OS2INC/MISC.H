/***************************************************************************\*
*  MISC.H
*
*  Copyright (C) Microsoft Corporation 1988.
*  All Rights reserved.
*
*****************************************************************************
*
*  Module Description:  Include file defining basic types and constants.
*                       DOS version.
*
*****************************************************************************
*
*  Revision History: Created 12/3/88 by Robert Bunney
*     2/15/89 johnsc  munged
*     3/24/89 johnsc  reorganized
*     3/28/89 johnsc  added GH
*     3/28/89 w-philip Moved PT, RCT & friends here from hungary.h
*     3/28/89 w-philip Moved HDE here from de.h...will probably move again.
*     3/28/89 w-philip Added HDS (Handle to 'Display Surface')
*     3/28/89 w-philip Changed PT from POINT (needs winspecific stuff) to
*                      bona fide structure
*     3/28/89 w-philip Added typedef for HWIN.
*     3/28/89 w-philip Did to RCT what was done to PT.
*     3/28/89 w-philip Also to QRCT, QPT.
*     4/6/89  johnsc   DOS version
*     7/27/90 t-alexc  Fixed string types
*     9/20/90 davidfe  added SHORT typedef
*
*****************************************************************************
*
*  Known Bugs: None
*
****************************************************************************/

/***************************************************************************\
*
*                                General Defines
*
****************************************************************************/


#if defined( H_WINSPECIFIC )
  You are out of luck, buddy.
#endif

#include  <stdio.h>

/* duplicate definitions of a subset of windows stuff */

#define FAR     far
#define NEAR    near
#define PASCAL  pascal
#define VOID    void
#define LONG    long

typedef unsigned short  WORD;
typedef int             BOOL;
typedef unsigned char   BYTE;
typedef unsigned long   DWORD;
typedef char FAR *      HANDLE;

typedef int (FAR PASCAL *FARPROC)();
typedef int (NEAR PASCAL *NEARPROC)();

typedef HANDLE          HWND;
/* Added for use by textout.h */
typedef HANDLE          HINS;

// For Windows calls only
typedef char *          PSTR;
typedef char FAR *      LPSTR;

typedef struct
  {
  int x;
  int y;
  } POINT;

typedef struct
  {
  int left;
  int top;
  int right;
  int bottom;
  } RECT;



/* extended keywords */

#define PRIVATE static
#define HUGE    huge
#define CDECL   cdecl
#define _CDECL  _cdecl
#define _NEAR   _near


/* constants */

#define pNil    ((PCH)0)
#define qNil    ((QCH)0)
#define hNil    ((HANDLE)0)
#define lhNil	((HANDLE)0)


/* basic types */

typedef short	      SHORT;
typedef unsigned int  UWORD;

typedef char          CHAR;
typedef unsigned char UCHAR;


#define INT int
#define UINT unsigned int


typedef unsigned long ULONG;
typedef unsigned long DWORD;


/* pointer types */

typedef char FAR *    QCH;	// Guaranteed far pointer
typedef VOID FAR *    QV;
typedef WORD FAR *    QW;
typedef INT  FAR *    QI;
typedef LONG FAR *    QL;
typedef BYTE FAR *    QB;
typedef UINT FAR *    QUI;
typedef ULONG FAR *   QUL;
typedef DWORD FAR *   QDW;

typedef char *        PCH;	// "Native" pointer (depends on model)
typedef VOID *        PV;
typedef INT  *        PI;
typedef WORD *        PW;
typedef LONG *        PL;


/* function pointer types */

typedef INT           (FAR *QFI)();
typedef VOID          (FAR *QFV)();
typedef WORD          (FAR *QFW)();

typedef INT           (*PFI)();
typedef VOID          (*PFV)();
typedef WORD          (*PFW)();

/* String types */

typedef unsigned char FAR * SZ;	// 0-terminated string
typedef unsigned char FAR * ST; // byte count prefixed string

typedef char NEAR * NSZ;	// to deal with data segment global strings

/* other types */

typedef HANDLE        GH;
typedef HANDLE        LH;

typedef HANDLE        HDE;
typedef HANDLE        HDS;    /* Handle to 'Display Surface' */

/* This will be grafport on Mac, HDC on win and HPS under PM */

typedef GH            HFS;    // handle to File System

#define cbName  260           // REVIEW - should be _MAX_PATH from stdlib.h
                              // REVIEW - also should be named cbMaxName

typedef struct _fd
  {
  CHAR rgchName[ cbName ];
  } FD, FAR *QFD;
#define FValidQFD(qfd) ((qfd)->rgchName[0] != '\0')


/* points and rectangles */

typedef POINT         PT;
typedef POINT FAR *   QPT;
typedef POINT *       PPT;
typedef POINT NEAR *  NPPT;

typedef RECT          RCT;
typedef RECT FAR *    QRCT;
typedef RECT *        PRCT;
typedef RECT NEAR *   NPRCT;


/***************************************************************************\
*
*                                    Misc
*
****************************************************************************/


/* Out of memory macro (OOM) */

#ifdef C6
int _FAR_ _cdecl write(int, const void _FAR_ *, unsigned int);
#else
int _CDECL write(int, char *, unsigned int);
#endif//not defined(C6)

void _CDECL exit(int);
#define OOM()   { write( 2, "error: Out of memory.\n", 22 ); exit( 1 ); }

#define wERRS_NO              0
#define wERRS_OOM             2         /* Values for specific error msgs   */
#define wERRS_DiskFull        5001
#define wERRS_FSReadWrite     5002
#define wERRS_FCEndOfTopic    6001

/*** misc ***/

#define   Unreferenced( var )	var	  /* Get rid of compiler warnings */
                                          /*   (will get optimized out)   */


/* EOF */
