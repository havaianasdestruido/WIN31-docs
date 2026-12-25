/***************************************************************************\
*
*  FIDR.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description: THC Layer - File Access; DOS version
*
*  Dependencies:  misc.h, fm.h
*
*****************************************************************************
*
*  Revision History: Created 03/03/89 by JohnSc
    3/24/89 johnsc  turned most into macros
    7/11/90 leon    Added FidPathOpenQfd
    8/08/90 t-AlexC Rewrote from FILE.c to FID.c and FM.c
    11/1/90 LeoN    Correct handling of DosOpen errors.
    3/5/91  larrypo Removed Dos* calls to avoid api.lib
*
*****************************************************************************
*
*  Known Bugs: None
*
\***************************************************************************/

#define H_LLFILE
#define H_ASSERT
#define H_STR
#include <help.h>

#include <dos.h>    /* for FP_OFF macros and file attribute constants */
#include <io.h>     /* for tell() and eof() */
#include <errno.h>  /* this shit is for chsize() */

/***************************************************************************\
*
*                               Defines
*
\***************************************************************************/

#define ucbMaxRW    ( (WORD)0xFFFE )
#define lcbSizeSeg  ( (ULONG)0x10000)


/* from windows.h: */
/* OpenFile() Flags */
#define OF_READ             0x0000
#define OF_WRITE            0x0001
#define OF_READWRITE        0x0002
#define OF_SHARE_COMPAT     0x0000
#define OF_SHARE_EXCLUSIVE  0x0010
#define OF_SHARE_DENY_WRITE 0x0020
#define OF_SHARE_DENY_READ  0x0030
#define OF_SHARE_DENY_NONE  0x0040
#define OF_PARSE            0x0100
#define OF_DELETE           0x0200
#define OF_VERIFY           0x0400
#define OF_CANCEL           0x0800
#define OF_CREATE           0x1000
#define OF_PROMPT           0x2000
#define OF_EXIST            0x4000
#define OF_REOPEN           0x8000


/* DOS int 21 AX error codes */

#define wHunkyDory            0x00
#define wInvalidFunctionCode  0x01
#define wFileNotFound         0x02
#define wPathNotFound         0x03
#define wTooManyOpenFiles     0x04
#define wAccessDenied         0x05
#define wInvalidHandle        0x06
#define wInvalidAccessCode    0x0c


/***************************************************************************\
*
*                               Macros
*
\***************************************************************************/

#define _WOpenMode(w) ( _rgwOpenMode[ (w) & wRWMask ] | \
                        _rgwShare[ ( (w) & wShareMask ) >> wShareShift ] )

/***************************************************************************\
*
*                               Global Data
*
\***************************************************************************/

/* these arrays get indexed by wRead and wWrite |ed together */

WORD PASCAL _rgwOpenMode[] =
  {
  -1,
  OF_READ,
  OF_WRITE,
  OF_READWRITE,
  };

WORD PASCAL _rgwPerm[] =
  {
  -1,
  _A_RDONLY,
  _A_NORMAL,
  _A_NORMAL,
  };

WORD PASCAL _rgwShare[] =
  {
  OF_SHARE_EXCLUSIVE,
  OF_SHARE_DENY_WRITE,
  OF_SHARE_DENY_READ,
  OF_SHARE_DENY_NONE,
  };

RC PASCAL rcIOError = rcSuccess;


/***************************************************************************\
*
*                      External Functions
*
\***************************************************************************/

WORD  PASCAL _lread( FID, QV, WORD );
WORD  PASCAL _lwrite( FID, QV, WORD );
int       CDECL  chsize(int, long);
FID   FAR PASCAL _lopen( QCH, WORD );
FID   FAR PASCAL _lcreat( QCH, WORD );
long CDECL tell(int);



/***************************************************************************\
*
*                      Private Functions
*
\***************************************************************************/

RC PASCAL RcMapDOSErrorW( WORD );

/***************************************************************************\
*
*                      Public Functions
*
\***************************************************************************/

/***************************************************************************\
*
* Function:     FidCreateFm( FM, wOpenMode, wPerm )
*
* Purpose:      Create a file.
*
* Method:	Create the file with sharing mode.
*
* ASSUMES
*
*   args IN:    fm - the file moniker
*               wOpenMode - read/write/share mode
*               wPerm     - file permissions
*
* PROMISES
*
*   returns:    fidNil on failure, valid fid otherwise
*
*   globals OUT: rcIOError
*
\***************************************************************************/
_public FID PASCAL
FidCreateFm( FM fm, WORD wMode, WORD wPerm )
{
  FID  fid;
  QAFM qafm;

  if (fm == fmNil)
    {
    rcIOError = rcBadArg;
    return fidNil;
    }

  qafm = QLockGh(fm);

  fid = _lcreat( qafm->rgch, _rgwPerm[ (wPerm) & wRWMask ] );

  UnlockGh((GH)fm);

  return( fid );

}

/***************************************************************************\
*
* Function:     FidOpenFm()
*
* Purpose:      Open a file in binary mode.
*
* ASSUMES
*
*   args IN:    fm
*               wOpenMode - read/write/share modes
*                           Undefined if wRead and wWrite both unset.
*
* PROMISES
*
*   returns:    fidNil on failure, else a valid FID.
*
\***************************************************************************/
_public FID PASCAL
FidOpenFm( FM fm, WORD wMode )
{
  FID fid;
  QAFM qafm;

  if (fm == fmNil)
    {
    rcIOError = rcBadArg;
    return fidNil;
    }

  qafm = QLockGh((GH)fm);

  fid = _lopen( qafm->rgch, _WOpenMode( wMode ) );

  UnlockGh((GH)fm);

  return( fid );

}


/***************************************************************************\
*
* Function:     LTellFid()
*
* Purpose:      Return current file position in an open file.
*
* ASSUMES
*
*   args IN:    fid - valid fid of an open file
*
* PROMISES
*
*   returns:    offset from beginning of file in bytes; -1L on error.
*
\***************************************************************************/
_public LONG PASCAL
LTellFid( fid )
FID fid;

  {
  LONG l = tell( fid );
  rcIOError = ( l == -1 ? rcBadArg : rcSuccess );
  return l;
  }
                            
/***************************************************************************\
*
* Function:     FEofFid()
*
* Purpose:      Tells ye if ye're at the end of the file.
*
* ASSUMES
*
*   args IN:    fid
*
* PROMISES
*
*   returns:    fTrue if at EOF, fFalse if not or error has occurred (?)
*
\***************************************************************************/
_public BOOL PASCAL
FEofFid( fid )
FID fid;
{
  WORD wT;


  if ( ( wT = eof( fid ) ) == (WORD)-1 )
    rcIOError = rcFailure;
  else
    rcIOError = rcSuccess;

  return (BOOL)( wT == 1 );
}


/***************************************************************************\
*
* Function:     LcbReadFid()
*
* Purpose:      Read data from a file.
*
* ASSUMES
*
*   args IN:    fid - valid FID of an open file
*               lcb - count of bytes to read (must be less than 2147483648)
*
* PROMISES
*
*   returns:    count of bytes actually read or -1 on error
*
*   args OUT:   qv  - pointer to user's buffer assumed huge enough for data
*
*   globals OUT: rcIOError
*
\***************************************************************************/
_public LONG PASCAL
LcbReadFid( fid, qv, lcb )
#ifdef SCROLL_TUNE
#pragma alloc_text(SCROLLER_TEXT,LcbReadFid)
#endif
FID   fid;
QV    qv;
LONG  lcb;
{
  BYTE HUGE *hpb = (BYTE HUGE *)qv;
  UWORD     ucb, ucbRead;
  LONG      lcbTotalRead = (LONG)0;


  do
    {
    ucb = (UWORD)MIN( lcb, ucbMaxRW );
    ucb = (UWORD)MIN( (ULONG) ucb, lcbSizeSeg - (ULONG) FP_OFF(hpb) );
    ucbRead = _lread( fid, hpb, ucb );

    if ( ucbRead == (UWORD)-1 )
      {
      if ( !lcbTotalRead )
        {
        lcbTotalRead = (LONG)-1;
        }
      break;
      }
    else
      {
      lcbTotalRead += ucbRead;
      lcb -= ucbRead;
      hpb += ucbRead;
      }
    }
  while (lcb > 0 && ucb == ucbRead);

  return lcbTotalRead;
}



/***************************************************************************\
*
* Function:     LcbWriteFid()
*
* Purpose:      Write data to a file.
*
* Method:       Let _lwrite() set all error codes except rcDiskFull
*
* ASSUMES
*
*   args IN:    fid - valid fid of an open file
*               qv  - pointer to user's buffer
*               lcb - count of bytes to write (must be less than 2147483648)
*
* PROMISES
*
*   returns:    count of bytes actually written or -1 on error
*
*   globals OUT: rcIOError
*
\***************************************************************************/
LONG PASCAL
LcbWriteFid( fid, qv, lcb )
FID   fid;
QV    qv;
LONG  lcb;
{
  BYTE HUGE *hpb = (BYTE HUGE *)qv;
  UWORD     ucb, ucbWrote;
  LONG      lcbTotalWrote = (LONG)0;


  if ( lcb == 0L )
    {
    rcIOError = rcSuccess;
    return 0L;
    }

  do
    {
    ucb = (UWORD)MIN( lcb, (ULONG) ucbMaxRW );
    ucb = (UWORD)MIN( (ULONG) ucb, lcbSizeSeg - (UWORD) FP_OFF(hpb) );
    ucbWrote = _lwrite( fid, hpb, ucb );

    if ( ucbWrote == (UWORD)-1 )
      {
      if ( !lcbTotalWrote )
        lcbTotalWrote = -1L;
      break;
      }
    else
      {
      lcbTotalWrote += ucbWrote;
      lcb -= ucbWrote;
      hpb += ucbWrote;
      }
    }
  while (lcb > 0 && ucb == ucbWrote);

  if ( ucb != ucbWrote && ucbWrote != (UWORD)-1 )
    {
    rcIOError = rcDiskFull;
    }

  return lcbTotalWrote;
}


/***************************************************************************\
*
* Function:     RcChSizeFid( fid, lcb )
*
* Purpose:      change the size of a file
*
* ASSUMES
*
*   args IN:    fid -
*               lcb - new size of the file
*
* PROMISES
*
*   returns:    rc
*
\***************************************************************************/
RC PASCAL
RcChSizeFid( fid, lcb )
FID fid;
LONG lcb;
{
  if ( chsize( fid, lcb ) == -1 )
    {
    switch ( errno )
      {
      case EACCES:
        rcIOError = rcNoPermission;
        break;

      case EBADF:
        rcIOError = rcBadArg; /* this could be either bad fid or r/o file */
        break;

      case ENOSPC:
        rcIOError = rcDiskFull;
        break;

      default:
        rcIOError = rcInvalid;
        break;
      }
    }
  else
    {
    rcIOError = rcSuccess;
    }

  return rcIOError;
}

/***************************************************************************\
*
* Function:     RcMapDOSErrorW( wError )
*
* Purpose:      Turn an int 21 DOS error word into an RC
*
* ASSUMES
*
*   args IN:    wError
*
* PROMISES
*
*   returns:    rc
*
\***************************************************************************/
RC PASCAL
RcMapDOSErrorW( wError )
WORD wError;
{
  RC rc;

  switch ( wError )
    {
    case wHunkyDory:
      rc = rcSuccess;
      break;

    case wInvalidFunctionCode:
    case wInvalidHandle:
    case wInvalidAccessCode:
      rc = rcBadArg;
      break;

    case wFileNotFound:
    case wPathNotFound:
      rc = rcNoExists;
      break;

    case wTooManyOpenFiles:
      rc = rcNoFileHandles;
      break;

    case wAccessDenied:
      rc = rcNoPermission;
      break;

    default:
      rc = rcFailure;
      break;
    }

  return rc;
}


/* EOF */
