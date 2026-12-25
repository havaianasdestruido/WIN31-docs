/***************************************************************************\
*
*  FID.H
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description: THC Layer - Low Level File Access; Windows Version
*
*  Dependencies:  prior inclusion of misc.h and fm.h
*
*****************************************************************************
*
*  Revision History: Created 03/03/89 by JohnSc
      3/24/89 johnsc    changed most functions to macros; removed includes
      3/28/89 johnsc    commented
      7/11/90 leon      Added FidPathOpenQfd
      8/09/90 t-AlexC	Changed from FILE.h
*
*
*****************************************************************************
*
*  Known Bugs:
*
\***************************************************************************/

/***************************************************************************\
*
*                               Defines
*
\***************************************************************************/


/***************************************************************************\
*
* wRead and wWrite are used both as file permissions and as file open
* flags.  They can be |ed together.
*
* Implementation note: they are used as array indices
*
\***************************************************************************/

#define wRead       0x0001
#define wWrite      0x0002
#define wReadOnly   wRead
#define wReadWrite  ( wRead | wWrite )
#define wRWMask     ( wRead | wWrite )

#define wShareRead  0x0004
#define wShareWrite 0x0008
#define wShareAll   ( wShareRead | wShareWrite )
#define wShareNone  0x000
#define wShareMask  ( wShareRead | wShareWrite )
#define wShareShift 2

#define fidNil  ((FID)-1)


/***************************************************************************\
*
* wSeekSet, wSeekCur, and wSeekEnd are used as file seek origins, just
* as in the standard C library.
*
\***************************************************************************/


#define wSeekSet  0   /* SEEK_SET from stdio.h */
#define wSeekCur  1   /* SEEK_CUR from stdio.h */
#define wSeekEnd  2   /* SEEK_END from stdio.h */


/***************************************************************************\
*
*                               Types
*
\***************************************************************************/


/***************************************************************************\
*
* FIDs are what you get when you open a file.  Use them when you read,
* write, close, etc. the file.
*
\***************************************************************************/

typedef WORD    FID;

/***************************************************************************\
*
*                               Global Data
*
\***************************************************************************/

extern RC PASCAL rcIOError;

/***************************************************************************\
*
*                      External Functions
*
\***************************************************************************/
int       CDECL  chsize(int, long);
int   FAR PASCAL _lclose( int );        /* from windows.h */
WORD  FAR CDECL  _lunlink ( QCH );      /* from unlink.asm */
WORD  FAR CDECL  _laccess( QCH, WORD ); /* from access.asm */


/***************************************************************************\
*
*                        Functions and Macros
*
\***************************************************************************/

FID PASCAL  FidCreateFm( FM fm, WORD wOpenMode, WORD wPerm );
FID PASCAL  FidOpenFm( FM fm, WORD wOpenMode );

#define FUnlinkFm( fm )   ((BOOL)(RcUnlinkFm(fm)==rcSuccess))
RC PASCAL   RcUnlinkFm( FM );

FID PASCAL  FidOpenFm( FM fm, WORD wOpenMode );
LONG PASCAL LcbReadFid( FID, QV, LONG );

#define FCloseFid( fid )    ((BOOL)(_lclose( (int)fid ) == 0))
RC PASCAL RcCloseFid( FID );

LONG PASCAL LcbWriteFid( FID, QV, LONG );
LONG PASCAL LTellFid( FID );
LONG PASCAL LSeekFid( FID, LONG, WORD );
BOOL PASCAL FEofFid( FID );
LONG PASCAL LcbReadFid	( FID, QV, LONG );
LONG PASCAL LcbWriteFid ( FID, QV, LONG );

#define FChSizeFid( fid, lcb )  ( (BOOL)( chsize( (fid), (lcb) ) == 0 ) )
RC PASCAL   RcChSizeFid( FID, LONG );


/***************************************************************************\
*
* Macro:        RcGetIOError()
*
* Purpose:      Return the error code for the most recent file operation.
*
* ASSUMES
*
*   globals IN: rcIOError - this is NOT set by the following calls:
*                 FChSizeFid() [use RcChSizeFid()]
*                 FCloseFid()  [use RcCloseFid()]
*                 FUnlinkQfd() [use RcUnlinkQfd()]
*
*               For each of these calls F*(), there exists an Rc*() version
*               that returns the RC and sets the global.
*
* PROMISES
*
*   returns:    some rc
*
\***************************************************************************/
#define RcGetIOError() ( rcIOError )

#define FDriveOk(x) (fTrue)

/* EOF */
