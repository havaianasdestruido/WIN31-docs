/***************************************************************************\*
*
*  MISC.H
*
*  Copyright (C) Microsoft Corporation 1988.
*  All Rights reserved.
*
*****************************************************************************
*
*  Module Description:  Include file defining basic types and constants.
*			Windows/PM version.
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
*     4/19/89 Maha     Defined BMK type for bookmark.
*     5/22/89 larrypo  Added Unreferenced() macro.
*     21-Jun-90 RussPJ Re-added support for windows-only builds.
*     25-Jul-90 t-AlexC Moved string typedefs here from SZ.h
*     6 Aug 90	t-AlexC Added SHORT, changed UWORD to WORD
*     02/04/91  maha    Added INT and UINT macros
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

// These macros are temporarry and will be removed when we typedef
// all our ints where they are supposed to be 16 bits - maha
#define INT int
#define UINT unsigned int

#if defined( H_WINSPECIFIC ) || defined( H_WINONLY )

  /* full windows environment */
  #include  <helpwin.h>

  /*-----------------------------------------------------------------*\
  * This file should be dead.  I guess I would propose moving most
  * of these types to helppm.h, helpwin.h, and winonly.
  \*-----------------------------------------------------------------*/
  #include  <hungary.h>

  /* Undocumented Windows call: */
  INT MulDiv( INT, INT, INT );    /* Returns a*b/c  */

#else /* !defined( H_WINSPECIFIC ) */

  /* duplicate definitions of a subset of windows stuff */

  #define FAR     far
  #define NEAR    near
  #define PASCAL  pascal
  #define VOID    void
  #define LONG    long
  #define NULL    0

  typedef unsigned short  WORD;
  typedef INT             BOOL;
  typedef unsigned char   BYTE;
  typedef unsigned long   DWORD;
  typedef WORD            HANDLE;

  typedef HANDLE          HWND;
  typedef HANDLE          HINS;

// The following string types should only be used when dealing directly with Windows calls  
  typedef char *          PSTR;
  typedef char NEAR *	  NPSTR;	// not yet used
  typedef char FAR *      LPSTR;
  
typedef struct
  {
  INT x;
  INT y;
  } POINT;

typedef struct
  {
  INT left;
  INT top;
  INT right;
  INT bottom;
  } RECT;

typedef INT (FAR PASCAL *FARPROC)();

typedef INT (NEAR PASCAL *NEARPROC)();


#endif /* defined( H_WINSPECIFIC ) */


typedef HANDLE        GH;
typedef HANDLE        LH;
typedef HANDLE        HDS;    /* Handle to 'Display Surface' */
typedef HANDLE        HLIBMOD;
typedef HANDLE FAR *  LPHLIBMOD;
typedef HANDLE	      HINSTANCE;


#ifdef RC_INVOKED

#include <helpwin.h>

#else /* (!DEFINED(RCINVOKED)) */

/* extended keywords */

#define PRIVATE static
#define HUGE    huge
#define CDECL   cdecl
#define _CDECL  _cdecl
#define _NEAR   _near

#define pNil    ((PCH)0)
#define qNil    ((QCH)0)
#define hNil    ((HANDLE)0)
#define lhNil   ((HANDLE)0)


/* basic types */

typedef short SHORT;
typedef unsigned short WORD;
typedef unsigned short UWORD;

#ifndef OS2_INCLUDED
typedef char          CHAR;
#endif
typedef unsigned char UCHAR;

#if 0 // not needed - maha
#ifndef OS2_INCLUDED
typedef int           INT;
#endif
typedef unsigned int  UINT;
#endif

typedef unsigned long ULONG;


/* pointer types */

typedef char FAR *    QCH;	// Guaranteed far pointer - not an SZ, an ST, or an LPSTR
typedef BYTE FAR *    QB;
typedef VOID FAR *    QV;
typedef INT  FAR *    QI;
typedef WORD FAR *    QW;
typedef LONG FAR *    QL;
typedef UINT FAR *    QUI;
typedef ULONG FAR *   QUL;
typedef DWORD FAR *   QDW;


#ifndef OS2_INCLUDED
typedef char *        PCH;	// "Native" pointer (depends on the model) - not an SZ, an ST, or an NPSTR
#endif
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

/* string types */

// These are the two main string types:
typedef unsigned char FAR * SZ; // 0-terminated string
typedef unsigned char FAR * ST; // byte count prefixed string

// To deal with strings defined in the data segment:
typedef char NEAR *   NSZ;

/* other types */

typedef HANDLE        HDE;
#define nilHDE        ((HANDLE)0)

/* This will be grafport on Mac, HDC on win and HPS under PM */

typedef GH HFS;                         /* Handle to a file system          */
typedef DWORD   HASH;             /* Hash value */

#define cbName  128                /* or 256 */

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


/* Out of memory macro (OOM).  This was all moved from misclyr.h for 
 *   consistency across platforms. */

void FAR PASCAL Error(INT, WORD);
void FAR PASCAL ErrorHwnd(HWND, INT, WORD);
#define wERRA_DIE         2     
#define wERRS_OOM         2    
#define OOM() Error(wERRS_OOM, wERRA_DIE)

#endif /* DEFINED(RCINVOKED) */

/*** misc ***/

#define   Unreferenced( var )	(var)	  /* Get rid of compiler warnings */
