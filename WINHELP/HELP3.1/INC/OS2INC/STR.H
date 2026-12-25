/***************************************************************************\
*
*  STR.H
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Module Description: String abstraction for layer: DOS version
*
*****************************************************************************
*
*  Revision History:  Created 12/2/88 by Robert Bunney
*   4/14/89 johnsc - added Sz and St interfaces
*   7/11/90 leon    added SzEnd macro
*   7/27/90 t-alexc killed SGs
*  8 Jan 91 DavidFe added SzNzCat and took out QFD macros
*
*****************************************************************************
*
*  Known Bugs: None
*
*
*
****************************************************************************/

/***************************************************************************\
*
*                               Typedefs
*
****************************************************************************/

/*   These are now in misc.h
typedef unsigned char far * SZ;
typedef unsigned char far * ST;
*/

/***************************************************************************\
*
*                               Prototypes
*
****************************************************************************/
int      CDECL atoi(const char *);
long     CDECL atol(const char *);

int  FAR PASCAL WCmpiSz( SZ, SZ );
int  FAR PASCAL WCmpiScandSz( SZ, SZ );

SZ   FAR PASCAL SzNzCat( SZ, SZ, WORD);

#include <string.h>


/***************************************************************************\
*
*                               Defines
*
****************************************************************************/

/* Number of bytes overhead in an SZ. Usage: CHAR rgch[ MAXLEN + cbPadSz ];*/

#define cbPadSz   1

#define szNil ((SZ)0)
#define stNil ((ST)0)

/* macros */

SZ    FAR PASCAL  SzFromSt( ST );
ST    FAR PASCAL  StFromSz( SZ );


#define SzCopy			_fstrcpy
#define SzCat			_fstrcat
#define SzNCat			_fstrncat
#define WCmpSz			_fstrcmp
#define CbLenSz 		_fstrlen
#define SzNCopy 		_fstrncpy

#define SzEnd(x)		(x+_fstrlen(x))

#define IFromSz(x) atoi(x)
#define LFromSz(x) atol(x)

ULONG FAR PASCAL ULFromQch(QCH);        /* Far string to unsigned long      */
LONG  FAR PASCAL LFromQch(QCH);         /* Far string to long               */
int   FAR PASCAL IFromQch(QCH);         /* Far string to integer            */
UINT  FAR PASCAL UIFromQch(QCH);        /* Far string to unsigned integer   */

#define StCopy(st1, st2)        (ST)QvCopy( (st1), (st2), (LONG)*(st2) )
#define CbLenSt(st)             ((WORD)*(st))
#define StNCopy(st1, st2, cb)   Not implemented
#define WCmpiSt( st1, st2 )     Not Implemented

ST    FAR PASCAL  StCat( ST, ST );
INT   FAR PASCAL  WCmpSt( ST, ST );


/* Upper and lower case mappings are the same for all languages at present */
extern unsigned char cdecl LowCase[];
extern unsigned char cdecl UppCase[];
#define ChToLowerCh( _ch ) LowCase[ (unsigned char)(_ch) ]
#define ChToUpperCh( _ch ) UppCase[ (unsigned char)(_ch) ]
SZ    FAR PASCAL  SzToUpperSz( SZ );
SZ    FAR PASCAL  SzToLowerSz( SZ );


/* EOF */
