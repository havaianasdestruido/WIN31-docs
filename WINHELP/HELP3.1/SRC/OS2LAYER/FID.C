/***************************************************************************\
*
*  FID.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description: THC Layer - File Access; Windows Version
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

// REVIEW - these constants are stolen from the os/2 files
//          because it's easier than including them correctly.


// from bseerr.h:

#define ERROR_DISK_FULL                 112
#define ERROR_TOO_MANY_OPEN_FILES       4
#define ERROR_ACCESS_DENIED             5
#define ERROR_SHARING_VIOLATION         32
#define ERROR_SHARING_BUFFER_EXCEEDED   36
#define ERROR_FILE_NOT_FOUND            2
#define ERROR_PATH_NOT_FOUND            3
#define ERROR_INVALID_PARAMETER         87

// from bsedos.h:

/* Dosopen/DosQFHandState/DosQueryFileInfo et al file attributes; also        */
/* known as Dso File Mode bits...                                             */
#define FILE_NORMAL             0x0000
#define FILE_READONLY           0x0001
#define FILE_HIDDEN             0x0002
#define FILE_SYSTEM             0x0004
#define FILE_DIRECTORY          0x0010
#define FILE_ARCHIVED           0x0020

/* DosOpen() open flags */
#define FILE_OPEN               0x0001
#define FILE_TRUNCATE           0x0002
#define FILE_CREATE             0x0010

/* DosOpen/DosSetFHandState flags */

#define OPEN_ACCESS_READONLY            0x0000  /* ---- ---- ---- -000  */
#define OPEN_ACCESS_WRITEONLY           0x0001  /* ---- ---- ---- -001  */
#define OPEN_ACCESS_READWRITE           0x0002  /* ---- ---- ---- -010  */
#define OPEN_SHARE_DENYREADWRITE        0x0010  /* ---- ---- -001 ----  */
#define OPEN_SHARE_DENYWRITE            0x0020  /* ---- ---- -010 ----  */
#define OPEN_SHARE_DENYREAD             0x0030  /* ---- ---- -011 ----  */
#define OPEN_SHARE_DENYNONE             0x0040  /* ---- ---- -100 ----  */
#define OPEN_FLAGS_NOINHERIT            0x0080  /* ---- ---- 1--- ----  */
#define OPEN_FLAGS_NO_LOCALITY          0x0000  /* ---- -000 ---- ----  */
#define OPEN_FLAGS_SEQUENTIAL           0x0100  /* ---- -001 ---- ----  */
#define OPEN_FLAGS_RANDOM               0x0200  /* ---- -010 ---- ----  */
#define OPEN_FLAGS_RANDOMSEQUENTIAL     0x0300  /* ---- -011 ---- ----  */
#define OPEN_FLAGS_NO_CACHE             0x1000  /* ---1 ---- ---- ----  */
#define OPEN_FLAGS_FAIL_ON_ERROR        0x2000  /* --1- ---- ---- ----  */
#define OPEN_FLAGS_WRITE_THROUGH        0x4000  /* -1-- ---- ---- ----  */
#define OPEN_FLAGS_DASD                 0x8000  /* 1--- ---- ---- ----  */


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
  OPEN_ACCESS_READONLY,   //0,    // OF_READ,
  OPEN_ACCESS_WRITEONLY,  //1,    //OF_WRITE,
  OPEN_ACCESS_READWRITE,  //2     //OF_READWRITE,
  };

WORD PASCAL _rgwPerm[] =
  {
  -1,
  FILE_READONLY,   //1,   // Read Only
  FILE_NORMAL,     //0,  // Normal
  FILE_NORMAL,     // no such thing as write only  0
  };

WORD PASCAL _rgwShare[] =
  {
  OPEN_SHARE_DENYREADWRITE, //0x10,     //OF_SHARE_EXCLUSIVE,
  OPEN_SHARE_DENYWRITE,     //0x20,     //OF_SHARE_DENY_WRITE,
  OPEN_SHARE_DENYREAD,      //0x30,     //OF_SHARE_DENY_READ,
  OPEN_SHARE_DENYNONE,      //0x40      //OF_SHARE_DENY_NONE,
  };

RC PASCAL rcIOError;


/***************************************************************************\
*
*                      External Functions
*
\***************************************************************************/

// REVIEW - these functions are declared here because it's easier
//          than including the correct header files

void  CDECL  free( PV );
PCH   CDECL  tempnam( PCH, PCH );
WORD  PASCAL DosRead( FID, QV, WORD, QW );
WORD  PASCAL DosWrite( FID, QV, WORD, QW );
WORD  PASCAL DosNewSize( FID, ULONG );
WORD  PASCAL DosDelete( QCH, ULONG );
WORD  PASCAL DosClose( FID );
WORD  PASCAL DosChgFilePtr( FID, LONG, WORD, QL );
WORD  PASCAL DosOpen( QCH, FID FAR *, QW, ULONG, WORD, WORD, WORD, ULONG);



/***************************************************************************\
*
*                      Private Functions
*
\***************************************************************************/

RC  RcMapOS2ErrW( WORD );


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
  WORD wRet;
  WORD usResult;
  FID  fid;
  QAFM qafm;

  if (fm == fmNil)
    {
    rcIOError = rcBadArg;
    return fidNil;
    }

  qafm = QLockGh(fm);

  wRet = DosOpen( qafm -> rgch, 		// filename
                  &fid,                         // ptr to file handle
                  &usResult,                    // error action (we ignore)
                  0L,                           // file create size
                  _rgwPerm[ wPerm & wRWMask ],  // file attr
                  FILE_TRUNCATE | FILE_CREATE,  // open flags
                  _WOpenMode( wMode ),          // open mode
                  0L );                         // reserved

  UnlockGh((GH)fm);

  rcIOError = RcMapOS2ErrW( wRet );

  if ( wRet )   // error
    return( fidNil );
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
  WORD wRet;
  WORD usResult;
  QAFM qafm;

  if (fm == fmNil)
    {
    rcIOError = rcBadArg;
    return fidNil;
    }

  qafm = QLockGh((GH)fm);

  wRet = DosOpen( qafm -> rgch,       // filename
                  &fid,               // ptr to file handle
                  &usResult,          // error action (we ignore)
                  0L,                 // file create size (ignored)
                  0,                  // file attr (ignored)
                  FILE_OPEN,          // open flags
                  _WOpenMode( wMode ),// open mode
                  0L );               // reserved

  UnlockGh((GH)fm);

  rcIOError = RcMapOS2ErrW( wRet );

  if ( wRet )   // error
    return( fidNil );
  return( fid );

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
  WORD	    ucb, ucbRead; // was UWORD, but that's redunant, and means the same thing
  LONG      lcbTotalRead = (LONG)0;
  WORD      wError;


  do
    {
    ucb = (WORD)MIN( lcb, ucbMaxRW );
    ucb = (WORD)MIN( (ULONG) ucb, lcbSizeSeg - (ULONG) FP_OFF(hpb) );
    if (wError = DosRead(fid, (QV)hpb, ucb, &ucbRead))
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

  if ( ucbRead == (WORD)-1 )
    rcIOError = RcMapOS2ErrW(wError);
  else
    rcIOError = rcSuccess;

  return lcbTotalRead;
}



/***************************************************************************\
*
* Function:     LcbWriteFid()
*
* Purpose:      Write data to a file.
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
_public LONG PASCAL
LcbWriteFid( fid, qv, lcb )
FID   fid;
QV    qv;
LONG  lcb;
{
  BYTE HUGE *hpb = (BYTE HUGE *)qv;
  WORD     ucb, ucbWrote;
  LONG      lcbTotalWrote = (LONG)0;
  WORD      wError;


  if ( lcb == 0L )
    {
    rcIOError = rcSuccess;
    return 0L;
    }

  do
    {
    ucb = (WORD)MIN( lcb, (ULONG) ucbMaxRW );
    ucb = (WORD)MIN( (ULONG) ucb, lcbSizeSeg - (WORD) FP_OFF(hpb) );
    if (wError = DosWrite(fid, (QV)hpb, ucb, &ucbWrote))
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

  if ( ucb == ucbWrote )
    {
    rcIOError = rcSuccess;
    }
  else if ( ucbWrote == (WORD)-1L )
    {
    rcIOError = RcMapOS2ErrW(wError);
    }
  else
    {
    rcIOError = rcDiskFull;
    }

  return lcbTotalWrote;
}

/***************************************************************************\
*
* Function:     RcCloseFid()
*
* Purpose:      Close a file.
*
* Method:       
*
* ASSUMES
*
*   args IN:    fid - a valid fid of an open file
*
* PROMISES
*
*   returns:    rcSuccess or something else
*
\***************************************************************************/
_public RC PASCAL
RcCloseFid( fid )
FID fid;

  {
  return(RcMapOS2ErrW(DosClose( fid )));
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
  LONG l;
  WORD wErr;

  if (wErr = DosChgFilePtr(fid, 0, wSeekCur, &l))
    {
    rcIOError = RcMapOS2ErrW(wErr);
    l = -1L;
    }
  else
    rcIOError = rcSuccess;

  return l;
  }


/***************************************************************************\
*
* Function:     LSeekFid()
*
* Purpose:      Move file pointer to a specified location.  It is an error
*               to seek before beginning of file, but not to seek past end
*               of file.
*
* ASSUMES
*
*   args IN:    fid   - valid fid of an open file
*               lPos  - offset from origin
*               wOrg  - one of: wSeekSet: beginning of file
*                               wSeekCur: current file pos
*                               wSeekEnd: end of file
*
* PROMISES
*
*   returns:    offset in bytes from beginning of file or -1L on error
*
\***************************************************************************/
_public LONG PASCAL
LSeekFid( fid, lPos, wOrg )
#ifdef SCROLL_TUNE
#pragma alloc_text(SCROLLER_TEXT,LSeekFid)
#endif
FID fid;
LONG lPos;
WORD wOrg;

  {
  WORD wErr;
  LONG l;

  if (wErr = DosChgFilePtr(fid, lPos, wOrg, &l))
    {
    rcIOError = RcMapOS2ErrW(wErr);
    l = -1L;
    }
  else
    rcIOError = rcSuccess;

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


/***************************************************************************
 *
 -  Name: RcChSizeFid
 -
 *  Purpose:
 *    Change the size of the file.
 *
 *  Arguments:
 *    fid - the file handle to mess with
 *
 *  Returns:
 *    an RC error code if there's a problem, rcSuccess otherwise
 *
 *  Globals Used:
 *    errno
 *    rcIOError
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public RC PASCAL
RcChSizeFid(fid, lcb)
FID fid;
LONG lcb;
  {
  if (DosNewSize(fid, lcb) == -1)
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


/***************************************************************************
 *
 -  Name: RcUnlinkFm
 -
 *  Purpose:
 *    Delete a file pointed to by an fm
 *
 *  Arguments:
 *    fm - the file moniker of the file to delete
 *
 *  Returns:
 *    an RC status
 *
 *  Globals Used:
 *    rcIOError
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public RC PASCAL
RcUnlinkFm( FM fm )
  {
  WORD wErr;
  QAFM qafm = QLockGh((GH)fm);

  wErr = DosDelete( qafm->rgch, 0L );

  if ( wErr )
     rcIOError = RcMapOS2ErrW(wErr);
  else
     rcIOError = rcSuccess;

  UnlockGh((GH)fm);

  return rcIOError;
  }



/***************************************************************************\
*
* Function:	RcMapOS2ErrW( wError )
*
* Purpose:      Turned on because i/o.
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
_public RC PASCAL
RcMapOS2ErrW( wErr )
WORD wErr;
  {
  RC rc;
  
  switch( wErr )
    {
    case 0:
      rc = rcSuccess;
      break;
    case ERROR_DISK_FULL: //112
      rc = rcDiskFull;
      break;
    case ERROR_TOO_MANY_OPEN_FILES: //4
      rc = rcNoFileHandles;
      break;
    case ERROR_ACCESS_DENIED: //5
    case ERROR_SHARING_VIOLATION: //32
    case ERROR_SHARING_BUFFER_EXCEEDED: //36
      rc = rcNoPermission; 
      break;
    case ERROR_FILE_NOT_FOUND:  //2
    case ERROR_PATH_NOT_FOUND:  //3
      rc = rcNoExists;
      break;
    case ERROR_INVALID_PARAMETER: //87
      rc = rcBadArg;
      break;
    default:
      rc = rcInvalid;
    }
  return( rc );
  }



// This function was previously present in dlgopen.c. It has been brought
// here as it is making INT21 call.
/***************************************************************************\
*
* Function:     FDriveOk()
*
* Purpose:	Cheks if the drive specified with the file name is OK.
*
* INPUT
*               File name.
*
* PROMISES
*
*   returns:    TRUE/ FALSE
*
\***************************************************************************/
// If you really want to look at code go to the winlayer
