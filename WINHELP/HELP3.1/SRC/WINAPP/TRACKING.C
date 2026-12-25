#ifdef BETA
/*****************************************************************************
*
*  TRACKING.C
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*  This module contains the filter functions and dialog procedures required
*  for the "Tracking the User" feature for BETA sites.
*
******************************************************************************
*
*  Testing Notes
*
*
*
******************************************************************************
*
*  Current Owner: w-bethf
*
******************************************************************************
*
*  Released by Development:
*
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 07/23/90 by w-bethf
*   04-Oct-1990 LeoN      hwndTopic => hwndTopicCur; hwndHelp => hwndHelpCur
*   03-Dec-1990 LeoN      PDB changes
*
*****************************************************************************/

#define publicsw
#define H_ASSERT
#define H_API
#define H_GENMSG
#define H_MEM
#define H_NAV
#define NOMINMAX
#include "hvar.h"
#include "proto.h"
#include "tracking.h"
#include "hdlgmenu.h"
#include "trackdlg.h"
#include <time.h>
#include <stdlib.h>

#ifdef DEBUG
#include "wprintf.h"
#endif  /* DEBUG */

_subsystem( BETA );

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/
#define cbTotalBuffer 2000

#define wFoundYes DLGBUTTON1
#define wFoundNo  DLGBUTTON2
#define wFoundNA  DLGBUTTON3

/*****************************************************************************
*                                                                            *
*                                Macros                                      *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

typedef struct
  {
  DWORD cbLogFile;
  WORD  wCmdLine;
  RECT  rctHelp;
  WORD  cchFilename;
  CHAR  rgchFilename[0];
  }  HEADER;

typedef BYTE BTAG;

typedef struct
  {
  BTAG  tag;
  WORD cbData;
  BYTE rgbData[0];
  }  LOGTAG;

typedef struct
  {
  WORD  cbBuffer;
  BYTE  rgbBuffer[0];
  }  BUFFER;

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

static FARPROC  lpfnFilter;    /* Instance of filter function for hook.    */
static FARPROC  lpfnOldFilter; /* Function on filter chain before hook.    */
static BOOL     fPaused;       /* Is the recording temporarily paused?     */
static OFSTRUCT ofstruct;      /* Re-open buffer for output file.          */
static DWORD    lLastTime;     /* Time in last EVENTMSG - playback only.   */
static GH       ghBuffer;      /* Temporary storage for events.            */
static GH       ghHeader;      /* Header for log file.                     */
static WORD     cbHeader;      /* Size of header portion of log file.      */
static DWORD    cbRead;        /* Number of bytes read from playback file. */
static WORD     iBuffer;       /* Index into the event buffer.             */

BOOL     fBack;                /* Has the Back button been pressed?        */
WORD     wHookType;            /* Type of hook, if any, that is active.    */

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
VOID NEAR PASCAL WriteEvents( BOOL );
BOOL NEAR PASCAL ReadEvents( VOID );
VOID NEAR PASCAL TermRecord( VOID );
VOID NEAR PASCAL TermPlayback( VOID );
VOID NEAR PASCAL RecordEventTag( WORD );
VOID NEAR PASCAL RecordEndEvent( VOID );
VOID NEAR PASCAL RecordString( WORD, SZ );

/***************************************************************************
 *
 -  Name:         InitRecord
 -
 *  Purpose:      To open the log file and prepare for recording into it.
 *
 *  Arguments:    HANDLE - hinsThis
 *
 *  Returns:      BOOL - fFalse if the file could not be created.
 *
 *  Globals Used: ofstruct, ghBuffer, lpfnFilter, lpfnOldFilter
 *
 *  +++
 *
 *  Notes:        Called by FInitialize() in hinit.c if the -r flag is used
 *                on the command line.
 *
 ***************************************************************************/

BOOL FAR PASCAL InitRecord( hinsThis )
  HANDLE hinsThis;
{
#ifdef BETA
  BUFFER FAR *qBuffer;
  CHAR        rgchLogFile[144];
  WORD        cchSysDir;
  INT         nFile;

  /* Initialize some flags. */
  wHookType = wRecordHook;
  fPaused = fFalse;
  fBack = fFalse;

  /* Initialize event queue. 2000 bytes sounds about right. */
  ghBuffer = GhAlloc( 0, cbTotalBuffer );
  AssertF( ghBuffer != NULL );
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  qBuffer->cbBuffer = 0;
  UnlockGh( ghBuffer );

  /* Get the user's System directory. */
  cchSysDir = GetSystemDirectory( rgchLogFile, 144 );
  lstrcpy( &rgchLogFile[cchSysDir], "/Help.log" );

  /* Create the output file. */
  nFile = OpenFile( rgchLogFile, &ofstruct, (OF_CREATE|OF_EXIST) );

  /* Turn the record filter on. */
  if ( nFile != -1 )
    {
    lpfnFilter = MakeProcInstance( (FARPROC)&RecordFilter, hinsThis );
    lpfnOldFilter = SetWindowsHook( WH_JOURNALRECORD, lpfnFilter );
    }

  return( nFile != -1 );

#else
  return( fTrue );
#endif  /* BETA */
}

/***************************************************************************
 *
 -  Name: TermRecord
 -
 *  Purpose: To close the log file after all recording is finished.
 *
 *  Globals Used: hwndHelp, ghBuffer, ghHeader
 *
 *  +++
 *
 *  Notes: Called by TermHook() in this module if wHookType is wRecordHook.
 *
 ***************************************************************************/

VOID NEAR PASCAL TermRecord()
{
#ifdef BETA
  BOOL fOK;

#ifdef DEBUG
  WinPrintf( "%CIn TermRecord\n" );
#endif  /* DEBUG */

  /* Write out the rest of the events we've recorded. */
  WriteEvents( fTrue );

  /* Turn off the recording filter. */
  if ( !fPaused )
    {
    fOK = UnhookWindowsHook( WH_JOURNALRECORD, lpfnFilter );
    if ( ! fOK )
      {
      MessageBox( hwndHelp, "UnhookWindowsHook unsuccessful", NULL, IDOK );
      }
    }

  /* Free up the memory used by the event queue and header. */
  FreeGh( ghBuffer );
  FreeGh( ghHeader );

  wHookType = wNoHook;
  fPaused = fFalse;

#endif  /* BETA */
}

/***************************************************************************
 *
 -  Name: RecordFilter
 -               
 *  Purpose: To record each message, etc. that HELP receives.
 *
 *  Arguments: INT        nCode   nCode < 0 means call DefHookProc rather
 *                                than processing the message myself.
 *             WORD       wParam  Should be NULL.
 *             LPEVENTMSG lParam  Points to a message structure.
 *
 *  Globals Used: lpfnOldFilter, ghBuffer,
 *
 *  +++
 *
 *  Notes: Called for each Windows message before the message gets passed
 *         on to hwndHelp.
 *
 ***************************************************************************/
DWORD FAR PASCAL RecordFilter( nCode, wParam, lParam )
  INT        nCode;
  WORD       wParam;
  LPEVENTMSG lParam;
{
#ifdef BETA
  BUFFER FAR *qBuffer;
  WORD        cbNewBuffer;
  LOGTAG FAR *tagData;

  /* If this isn't ours, pass it to the next function in the filter chain. */
  if ( nCode < 0 )
    {
#ifdef DEBUG
    WinPrintf( "%CNot to be recorded.\n" );
#endif  /* DEBUG */
    DefHookProc( nCode, wParam, (DWORD)lParam, (LPFARPROC)&lpfnOldFilter );
    return (DWORD)0;
    }

#ifdef DEBUG
  WinPrintf( "%CRecording msg = %x\n", lParam->message );
#endif  /* DEBUG */

  /* Get the new size of the events in the event queue. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG) + sizeof(EVENTMSG);
  UnlockGh( ghBuffer );
  
  /*
   * Make sure the event queue is large enough to hold one more message.  If
   * it isn't, then write the events out to disk first.
   */
  if ( cbNewBuffer > cbTotalBuffer )
    {
    WriteEvents( fFalse );
    }

#ifdef DEBUG
  if ( ! FCheckGh( ghBuffer ) )
    WinPrintf( "%CEvent buffer is trashed - just re-sized it\n" );
#endif  /* DEBUG */

  /* Write this event into the event queue. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  tagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
  tagData->tag = tagEvent;
  tagData->cbData = sizeof(EVENTMSG);
  QvCopy( (LPSTR)&(tagData->rgbData[0]), lParam, sizeof(EVENTMSG) );
  qBuffer->cbBuffer += sizeof(LOGTAG) + sizeof(EVENTMSG);
  UnlockGh( ghBuffer );

#ifdef DEBUG
  if ( ! FCheckGh( ghBuffer ) )
    WinPrintf( "%CEvent buffer is trashed - just assigned to it\n" );
#endif  /* DEBUG */

  return (DWORD)0;

#else

  return (DWORD)0;

#endif /* BETA */
}

/***************************************************************************
 *
 -  Name: InitPlayback
 -
 *  Purpose: To open the specified log file and prepare for playback.
 *
 *  Arguments: HANDLE  hinsThis
 *             QCHZ    qchzCmdLine
 *             QCHZ    qchzFilename
 *             WORD   *qwCmdLine
 *             LPRECT  lpRect
 *
 *  Returns: BOOL - fTrue if an API-type file is being played back.
 *
 *  Globals Used: wHookType, ofstruct, cbHeader, ghHeader, ghBuffer
 *                cbRead, lLastTime, lpfnFilter, lpfnOldFilter
 *
 *  +++
 *
 *  Notes: Called by FInitialize() in hinit.c if the -p flag is used on the
 *         command line.
 *
 ***************************************************************************/

BOOL FAR PASCAL InitPlayback( hinsThis, qchzCmdLine, qchzFilename, qwCmdLine, lpRect )
  HANDLE  hinsThis;
  QCHZ    qchzCmdLine;
  QCHZ    qchzFilename;
  WORD   *qwCmdLine;
  LPRECT  lpRect;
{
#ifdef BETA
  HEADER FAR *qHeader;
  LOGTAG FAR *qTagData;
  BUFFER FAR *qBuffer;
  CHAR        rgchLogFile[144];
  WORD        cchCmdLine;
  WORD        i;
  INT         nFile;
  GH          ghEvent;
  QHLP        qHlp;
  WORD        cb;
  BOOL        rc = fFalse;

#ifdef DEBUG
  WinPrintf( "%C\nIn InitPlayback\n" );
#endif  /* DEBUG */

  /*
   * We're preparing a Playback hook.  I'm still not sure whether I should
   * keep track of that fact here or in hinit.c.
   */
  wHookType = wPlaybackHook;
  fPaused = fFalse;

  /* Extract the name of the file to open from the command line. */
  QvCopy( rgchLogFile, qchzCmdLine, 144 );
  if ( ( ( cchCmdLine = lstrlen( qchzCmdLine ) ) >= 144 ) )
    cchCmdLine = 144;

  /* Get rid of all leading spaces. */
  while ( rgchLogFile[0] == ' ' )
    {
    QvCopy( rgchLogFile, &rgchLogFile[1], 144 );
    }

  /* Get rid of anything after the name of the file. */
  for ( i = 0; i < cchCmdLine; i++ )
    {
    if ( rgchLogFile[i] == ' ' )
      {
      rgchLogFile[i] = '\0';
      break;
      }
    }
  
  /* Open the specified log file. */
  nFile = OpenFile( rgchLogFile, &ofstruct, (OF_CANCEL|OF_PROMPT|OF_READ) );

  /* Allocate some memory for the log file header. */
  cbHeader = sizeof( HEADER ) + 144;
  ghHeader = GhAlloc( 0, cbHeader );
  AssertF( ghHeader != NULL );

  /* Read in the log file header. */
  qHeader = QLockGh( ghHeader );
  AssertF( qHeader != NULL );
  _lread( nFile, (LPSTR)qHeader, cbHeader );

  /* Copy the log file header into the state information. */
  QvCopy( (qchzCmdLine), qHeader->rgchFilename, qHeader->cchFilename );
  qchzCmdLine[qHeader->cchFilename]='\0';
  QvCopy( qwCmdLine, &(qHeader->wCmdLine), sizeof( WORD ) );
  QvCopy( lpRect, &(qHeader->rctHelp), sizeof( RECT ) );

  /* Record the actual size of the header. */
  cbHeader = sizeof( HEADER ) + qHeader->cchFilename;

#ifdef DEBUG
  WinPrintf( "%CcbLogFile = %d; cbHeader = %d\n", qHeader->cbLogFile,
      cbHeader );
#endif  /* DEBUG */

  /* Unlock the header. */
  UnlockGh( ghHeader );

  /* We have as yet read no events. */
  cbRead = 0;

  /* Close the file. */
  _lclose( nFile );

  /* Initialize the event queue. */
  ghBuffer = GhAlloc( 0, sizeof(BUFFER) );
  AssertF( ghBuffer != NULL );

  /* Read in as many events as we can. */
  if ( ! ReadEvents() )
    {
    FreeGh( ghBuffer );
    FreeGh( ghHeader );
    return( rc );
    }

  /*
   * Get to the first actual event in the event buffer.  This code is
   * duplicated from PlaybackFilter, but what can I do?
   */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[iBuffer]);
  while ( qTagData->tag != tagEvent )
    {
    if ( qTagData->tag == tagAPI )
      {
      ghEvent = GhAlloc( 0, qTagData->cbData );
      qHlp = QLockGh( ghEvent );
      QvCopy( qHlp, &qTagData->rgbData[0], qTagData->cbData );
      if (qHlp->usCommand != cmdMacro && qHlp->offszHelpFile > 0)
        {
        cb = CbLenSz(((SZ)qHlp) + qHlp->offszHelpFile);
        if ((cb > 0) && (cb < cbName))
          SzCopy(qchzCmdLine, ((SZ)qHlp) + qHlp->offszHelpFile);
        }
      UnlockGh( ghEvent );
      rc = fTrue;
      }
    iBuffer += sizeof(LOGTAG) + qTagData->cbData;
    qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[iBuffer]);
    }
  iBuffer += sizeof(LOGTAG);
  UnlockGh( ghBuffer );

  /* Initialize the time variable. */
  lLastTime = 0;

  /* Turn the playback filter on. */
  lpfnFilter = MakeProcInstance( (FARPROC)&PlaybackFilter, hinsThis );
  lpfnOldFilter = SetWindowsHook( WH_JOURNALPLAYBACK, lpfnFilter );

  return( rc );
#else
  return( fFalse );
#endif  /* BETA */
}

/***************************************************************************
 *
 -  Name:         TermPlayback
 -
 *  Purpose:      To close the log file after playing it all back.
 *
 *  Globals Used: lpfnFilter, hwndHelp, ghBuffer, ghHeader
 *
 *  +++
 *
 *  Notes:        Called from PlaybackFilter() when WM_CLOSE message is
 *                received.
 *
 ***************************************************************************/

VOID NEAR PASCAL TermPlayback()
{
#ifdef BETA
  BOOL          fOK;

#ifdef DEBUG
  WinPrintf( "%CIn TermPlayback\n" );
#endif  /* DEBUG */

  /* Turn off the playback filter. */
  fOK = UnhookWindowsHook( WH_JOURNALPLAYBACK, lpfnFilter );
  if ( ! fOK )
    {
    MessageBox( hwndHelp, "UnhookWindowsHook unsuccessful", NULL, IDOK );
    }

  /* Free up the memory used by the event queue and header. */
  FreeGh( ghBuffer );
  FreeGh( ghHeader );

  wHookType = wNoHook;

  QuitHelp();

#endif  /* BETA */
}

/***************************************************************************
 *
 -  Name:         PlaybackFilter
 -
 *  Purpose:      To play back a recorded help session.  This function is
 *                called each time HELP asks for the next message in its
 *                queue.
 *
 *  Arguments:    INT        nCode   nCode < 0 means call DefHookProc rather
 *                                   than processing the message myself.
 *                WORD       wParam  Should be NULL.
 *                LPEVENTMSG lParam  Points to a message structure.
 *
 *  Returns:      DWORD - The time HELP should wait before processing the
 *                        message in lParam.
 *
 *  Globals Used: ghBuffer, iBuffer
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

DWORD FAR PASCAL PlaybackFilter( nCode, wParam, lParam )
  INT        nCode;
  WORD       wParam;
  LPEVENTMSG lParam;
{
#ifdef BETA
  static WORD cbLastRead;
  BUFFER FAR *qBuffer;
  LOGTAG FAR *qTagData;
  DWORD       lThisTime;
  DWORD       lTimeWait;
  GH          ghEvent;
  QV          qvEvent;


  /* Lock the event buffer. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );

  switch ( nCode )
    {
    case HC_SKIP:
#ifdef DEBUG
      WinPrintf( "%CIn PlaybackFilter with HC_SKIP; iBuffer = %d\n", iBuffer );
#endif  /* DEBUG */

      /* Advance index into event buffer. */
      iBuffer += cbLastRead;
      cbLastRead = 0;
      if ( iBuffer >= qBuffer->cbBuffer )
        {
        UnlockGh( ghBuffer );
        if ( ! ReadEvents() )
          return( 0L );
        }

      /* Advance index until we get the next tagEvent. */
      qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[iBuffer]);
      for ( ; ; )
        {
        if ( ( iBuffer + sizeof(LOGTAG) + qTagData->cbData ) >
            qBuffer->cbBuffer )
          {
          cbRead -= qBuffer->cbBuffer - iBuffer;
          UnlockGh( ghBuffer );
          if ( ! ReadEvents() )
            return( 0L );
          }
        else
          {
          if ( qTagData->tag == tagEvent )
            break;
          if ( qTagData->tag == tagFocusBack )
            lLastTime = 0;
          if ( qTagData->tag == tagAPI )
            {
            ghEvent = GhAlloc( 0, qTagData->cbData );
            qvEvent = QLockGh( ghEvent );
            QvCopy( qvEvent, &qTagData->rgbData[0], qTagData->cbData );
            UnlockGh( ghEvent );
            GenerateMessage( MSG_EXECAPI, (LONG)ghEvent, 0L );
            }
          iBuffer += sizeof(LOGTAG) + qTagData->cbData;
          if ( iBuffer >= qBuffer->cbBuffer )
            {
            UnlockGh( ghBuffer );
            if ( ! ReadEvents() )
              return( 0L );
            }
          }
        qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[iBuffer]);
        }
      iBuffer += sizeof(LOGTAG);

      UnlockGh( ghBuffer );
      return( 0L );

      break;

    case HC_GETNEXT:
#ifdef DEBUG
      WinPrintf( "%CIn PlaybackFilter with HC_GETNEXT; iBuffer = %d\n", iBuffer );
#endif  /* DEBUG */

      /* If we've used up all messages, then quit.  This shouldn't be
         necessary if everything works correctly. */
      if ( iBuffer > qBuffer->cbBuffer )
        {
        UnlockGh( ghBuffer );
        TermPlayback();
        return( 0L );
        }

      /* Set the count of bytes to be read here. */
      cbLastRead = sizeof( EVENTMSG );

      /* Set lParam to point to next message in event queue. */
      QvCopy( lParam, &(qBuffer->rgbBuffer[iBuffer]), cbLastRead );

#ifdef DEBUG
      WinPrintf( "%CMessage is %x\n", lParam->message );
#endif  /* DEBUG */

      /* Get time to wait before processing. */
      lThisTime = lParam->time;
      if ( lLastTime == 0 )
        lTimeWait = 0;
      else
        lTimeWait = ( lThisTime - lLastTime );

      lLastTime = lThisTime;

      UnlockGh( ghBuffer );

      return( (DWORD)lTimeWait );

      break;

    default:
      return( DefHookProc( nCode, wParam, (DWORD)lParam, (LPFARPROC)&lpfnOldFilter ) );
      break;
    }

#else

  return( 0L );

#endif  /* BETA */

}


/***************************************************************************
 *
 -  Name: WriteEvents
 -
 *  Purpose: To write the events collected so far into the log file.
 *
 *  Arguments: BOOL fWriteAll -- Only on the last write do we completely
 *                               purge the event buffer.
 *
 *  Globals Used: ofstruct, hwndHelp, ghBuffer
 *
 *  +++
 *
 *  Notes: Called from RecordFilter() and TermRecord() in this module.
 *         Basically, this routine is called whenever the 2000 bytes
 *         allocated for the event buffer is filled.
 *
 ***************************************************************************/
VOID NEAR PASCAL WriteEvents( fWriteAll )
  BOOL fWriteAll;
{
  BUFFER FAR *qBuffer;
  HEADER FAR *qHeader;
  LOGTAG FAR *qTagData;
  INT         nFile;
  WORD        cbToWrite;
  WORD        iTemp;
  WORD        iLastEvent;

  /* Lock the event buffer. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );

  /* Decide how much to write out, depending on fWriteAll. */
  if ( ! fWriteAll )
    {
    /* Find the last event in the event buffer. */
    iTemp = 0;
    for ( ; ; )
      {
      qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[iTemp]);
      if ( qTagData->tag == tagEvent )
        {
        iLastEvent = iTemp;
        }
      iTemp += sizeof(LOGTAG) + qTagData->cbData;
      if ( iTemp >= qBuffer->cbBuffer )
        break;
      }
    qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[iLastEvent]);
    cbToWrite = iLastEvent;
    }
  else
    {
    cbToWrite = qBuffer->cbBuffer;
    }

  /* Open the output file. */
  nFile = OpenFile( ofstruct.szPathName, &ofstruct, (OF_REOPEN|OF_WRITE) );
  if ( nFile == -1 )
    {
    MessageBox( hwndHelpCur, "Unable to open output file.", NULL, IDOK );
    TermRecord();
    }

  /* Lock the log file header. */
  qHeader = QLockGh( ghHeader );
  AssertF( qHeader != NULL );

  /* Update the size of the events that will be in the file. */
  qHeader->cbLogFile += cbToWrite;
  _lwrite( nFile, (LPSTR)&(qHeader->cbLogFile), sizeof( DWORD ) );

  /* Seek to end of file. */
  _llseek( nFile, 0L, 2 );

  /* Write out the event buffer. */
  _lwrite( nFile, (LPSTR)&(qBuffer->rgbBuffer), cbToWrite );

  /* Unlock the log file header. */
  UnlockGh( ghHeader );

  /* Close the output file. */
  _lclose( nFile );

  /* Re-initialize the event queue. */
  QvCopy( &qBuffer->rgbBuffer[0], &qBuffer->rgbBuffer[iLastEvent],
      ( qBuffer->cbBuffer - cbToWrite ) );
  qBuffer->cbBuffer = qBuffer->cbBuffer - cbToWrite;
  UnlockGh( ghBuffer );

}


/***************************************************************************
 *
 -  Name: ReadEvents
 -
 *  Purpose: To read events from the log file into the event queue.
 *
 *  Returns: BOOL fTrue if there were more events to read.
 *
 *  Globals Used: ofstruct, hwndHelpCur, cbHeader, cbRead, ghHeader
 *                ghBuffer
 *
 *  +++
 *
 *  Notes: Called by InitPlayback() and PlaybackFilter(), both in this
 *         module.
 *
 ***************************************************************************/
BOOL NEAR PASCAL ReadEvents()
{
  BUFFER FAR *qBuffer;
  HEADER FAR *qHeader;
  DWORD       cbToRead;
  INT         nFile;

#ifdef DEBUG
  WinPrintf( "%CIn ReadEvents - cbRead = %d\n", cbRead );
#endif  /* DEBUG */

  /* Lock the log file header. */
  qHeader = QLockGh( ghHeader );
  AssertF( qHeader != NULL );

  /* If there are no more events to read, then quit. */
  if ( cbRead >= qHeader->cbLogFile )
    {
    UnlockGh( ghHeader );
    TermPlayback();
    return( fFalse );
    }

  /* Open the specified log file. */
  nFile = OpenFile( ofstruct.szPathName, &ofstruct, (OF_REOPEN|OF_READ) );
  if ( nFile == -1 )
    {
    UnlockGh( ghHeader );
    MessageBox( hwndHelpCur, "Unable to open input file.", NULL, IDOK );
    TermPlayback();
    return( fFalse );
    }

  /* Seek to current position in the file. */
  _llseek( nFile, (cbHeader+cbRead), 0 );

#ifdef NAH
  /* Decide how much memory we should allocate for holding events. */
  cbToRead = GlobalCompact( (qHeader->cbLogFile-cbRead) );
  if ( cbToRead > (qHeader->cbLogFile-cbRead+sizeof(WORD)) )
    cbToRead = qHeader->cbLogFile - cbRead;
  else
    cbToRead -= sizeof(WORD);
  UnlockGh( ghHeader );
  WinPrintf( "%CcbToRead = %d\n", cbToRead );

  /* If there is no memory available, then quit. */
  if ( cbToRead == 0 )
    {
    TermPlayback();
    return( fFalse );
    }
#endif

  /* Decide how much memory we should allocate for holding events. */
  cbToRead = qHeader->cbLogFile - cbRead;
  if ( cbToRead > 2000 )
    cbToRead = 2000;

  /* Allocate memory in the event buffer for the events we can hold. */
  ghBuffer = GhRealloc( ghBuffer, 0, (sizeof(WORD)+cbToRead) );
  AssertF( ghBuffer != NULL );

#ifdef DEBUG
  if ( ! FCheckGh( ghBuffer ) )
    WinPrintf( "%CEvent buffer is trashed - just re-allocated it\n" );
#endif  /* DEBUG */

  /* Read in as much as we can hold. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );

#ifdef DEBUG
  if ( ! FCheckGh( ghBuffer ) )
    WinPrintf( "%CEvent buffer is trashed - just locked it\n" );
#endif  /* DEBUG */

  if ( _lread( nFile, (LPSTR)&(qBuffer->rgbBuffer[0]), (WORD)cbToRead ) != (WORD)cbToRead )
    {
    _lclose( nFile );
    UnlockGh( ghBuffer );
    TermPlayback();
    return( fFalse );
    }

#ifdef DEBUG
  if ( ! FCheckGh( ghBuffer ) )
    WinPrintf( "%CEvent buffer is trashed - just read from disk\n" );
#endif  /* DEBUG */

  /* Update the number of events read and the event queue index. */
  cbRead += cbToRead;
  qBuffer->cbBuffer = (WORD)cbToRead;
  iBuffer = 0;

#ifdef DEBUG
  if ( ! FCheckGh( ghBuffer ) )
    WinPrintf( "%CEvent buffer is trashed - just set cbBuffer\n" );
#endif  /* DEBUG */

  /* Unlock the event queue. */
  UnlockGh( ghBuffer );

  /* Close the log file. */
  _lclose( nFile );

#ifdef DEBUG
  WinPrintf( "%CLeaving ReadEvents - cbRead = %d\n", cbRead );
#endif  /* DEBUG */

  return( fTrue );

}


/***************************************************************************
 *
 -  Name: TermHook
 -
 *  Purpose: Help is exiting, so if a hook is active shut it down first.
 *
 *  Globals Used: wHookType
 *
 *  +++
 *
 *  Notes: Called from DestroyHelp() in hinit.c.
 *
 ***************************************************************************/
VOID FAR PASCAL TermHook()
{
  if ( wHookType == wRecordHook )
    TermRecord();
  else if ( wHookType == wPlaybackHook )
    TermPlayback();
}


/***************************************************************************
 *
 -  Name: RecordState
 -
 *  Purpose: To record the current state information in the log file.
 *
 *  Arguments: QCHZ   qchzFile  - Name of current help file (poss. NULL).
 *             WORD  *qwCmdLine - Word describing command line arguments.
 *             LPRECT lpRect    - Current main Help window position.
 *
 *  Globals Used: ofstruct, ghHeader
 *
 *  +++
 *
 *  Notes: Called from FInitialize() in hinit.c after parsing the command
 *         line and opening the Help file if one was specified.
 *
 ***************************************************************************/
VOID FAR PASCAL RecordState( qchzFile, qwCmdLine, lpRect )
  QCHZ    qchzFile;
  WORD   *qwCmdLine;
  LPRECT  lpRect;
{
  HEADER FAR *qHeader;
  INT         nFile;
  WORD        cbFilename;
  WORD        cbHeader;

#ifdef DEBUG
  WinPrintf( "%C\nIn RecordState\n" );
#endif  /* DEBUG */

  /* Find the length of the file name. */
  cbFilename = lstrlen( qchzFile );

  /* Initialize the log file header. */
  cbHeader = sizeof( HEADER ) + cbFilename;
  ghHeader = GhAlloc( 0, cbHeader );
  AssertF( ghHeader != NULL );
  qHeader = QLockGh( ghHeader );
  AssertF( qHeader != NULL );

  /* Fill header fields. */
  qHeader->cbLogFile = 0;
  qHeader->wCmdLine = *qwCmdLine;
  QvCopy( &(qHeader->rctHelp), lpRect, sizeof( RECT ) );
  qHeader->cchFilename = cbFilename;
  QvCopy( qHeader->rgchFilename, qchzFile, cbFilename );

  /* Open the output file. */
  nFile = OpenFile( ofstruct.szPathName, &ofstruct, (OF_REOPEN|OF_WRITE) );
  if ( nFile == -1 )
    {
    MessageBox( hwndHelpCur, "Unable to open output file.", NULL, IDOK );
    UnlockGh( ghHeader );
    TermRecord();
    }

  /* Write out the state information. */
  _lwrite( nFile, (LPSTR)qHeader, cbHeader );

  /* Close the output file. */
  _lclose( nFile );

  /* Unlock the log file header. */
  UnlockGh( ghHeader );

}


/***************************************************************************
 *
 -  Name: HookPause
 -
 *  Purpose: To stop recording when WinHelp loses focus.
 *
 *  Arguments: BOOL fAct  -- Do I clear the last event?
 *
 *  Globals Used: wHookType, lpfnFilter, hwndHelpCur, ghBuffer
 *
 *  +++
 *
 *  Notes: Called from HelpWndProc() in hwproc.c when hwndHelpCur recieves a
 *         WM_ACTIVATE message indicating loss of focus.
 *
 ***************************************************************************/
VOID FAR PASCAL HookPause( fAct )
  BOOL fAct;
{
  BUFFER FAR *qBuffer;
  LOGTAG FAR *qTagData;
  WORD        iTemp;
  WORD        iLastEvent;
  BOOL        fOK;
  DWORD       lTime;
  WORD        cbNewBuffer;

  if ( ( ! fPaused ) && ( wHookType == wRecordHook ) )
    {

    if ( fAct )
      {
      /* Change the tag for the last event in the event buffer. */
      qBuffer = QLockGh( ghBuffer );
      AssertF( qBuffer != NULL );
      iTemp = 0;
      for ( ; ; )
        {
        qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[iTemp]);
        if ( qTagData->tag == tagEvent )
          {
          iLastEvent = iTemp;
          }
        iTemp += sizeof(LOGTAG) + qTagData->cbData;
        if ( iTemp >= qBuffer->cbBuffer )
          break;
        }
      qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[iLastEvent]);
      qTagData->tag = tagDelEvent;

      /* Make sure we have enough space to write this event. */
      cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG) + sizeof(DWORD);
      UnlockGh( ghBuffer );
      if ( cbNewBuffer > cbTotalBuffer )
        {
        WriteEvents( fFalse );
        }

      /* Record the fact that we are losing focus. */
      qBuffer = QLockGh( ghBuffer );
      qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
      qTagData->tag = tagFocusLost;
      qTagData->cbData = sizeof(DWORD);
      lTime = clock();
      QvCopy( &(qTagData->rgbData[0]), &lTime, sizeof(DWORD) );
      qBuffer->cbBuffer += sizeof(LOGTAG) + sizeof(DWORD);
      UnlockGh( ghBuffer );
      }

#ifdef DEBUG
      WinPrintf( "%CPausing Recorder\n" );
#endif
   
    /* Turn off the recording filter. */
    fOK = UnhookWindowsHook( WH_JOURNALRECORD, lpfnFilter );
    if ( ! fOK )
      {
      MessageBox( hwndHelpCur, "UnhookWindowsHook unsuccessful", NULL, IDOK );
      }

    /* There is now no hook active. */
    fPaused = fTrue;
    }
}

/***************************************************************************
 *
 -  Name: HookResume
 -
 *  Purpose: To resume recording when we get focus again.
 *
 *  Arguments: HANDLE hInsNow -- Instance handle for this instance of Help
 *
 *  Globals Used: wHookType, lpfnFilter, lpfnOldFilter, ghBuffer
 *
 *  +++
 *
 *  Notes: Called from HelpWndProc() in hwproc.c when hwndHelpCur recieves a
 *         WM_ACTIVATE message indicating that focus is back.
 *
 ***************************************************************************/
VOID FAR PASCAL HookResume( hInsNow )
  HANDLE hInsNow;
{
 BUFFER FAR *qBuffer;
 LOGTAG FAR *qTagData;
 DWORD       lTime;
 WORD        cbNewBuffer;

  if ( ( wHookType == wRecordHook ) && ( fPaused ) )
    {

    /* Make sure we have enough space to write this event. */
    qBuffer = QLockGh( ghBuffer );
    AssertF( qBuffer != NULL );
    cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG) + sizeof(DWORD);
    UnlockGh( ghBuffer );
    if ( cbNewBuffer > cbTotalBuffer )
      {
      WriteEvents( fFalse );
      }

#ifdef DEBUG
    WinPrintf( "%CRecording focus back\n" );
#endif

    /* Record the fact that we are getting focus back. */
    qBuffer = QLockGh( ghBuffer );
    AssertF( qBuffer != NULL );
    qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
    qTagData->tag = tagFocusBack;
    qTagData->cbData = sizeof(DWORD);
    lTime = clock();
    QvCopy( &(qTagData->rgbData[0]), &lTime, sizeof(DWORD) );
    qBuffer->cbBuffer += sizeof(LOGTAG) + sizeof(DWORD);
    UnlockGh( ghBuffer );

    /* Turn the record filter on. */
    lpfnFilter = MakeProcInstance( (FARPROC)&RecordFilter, hInsNow );
    lpfnOldFilter = SetWindowsHook( WH_JOURNALRECORD, lpfnFilter );
    fPaused = fFalse;
    }
}

/***************************************************************************
 *
 -  Name: RecordEvent
 -
 *  Purpose: To record important events into the log file for analysis, not
 *           for playback.
 *
 *  Arguments: WORD wEventType  Type of event, from list in tracking.h
 *             WORD wData       Value depends on type of event
 *             LONG lData       Value depends on type of event
 *
 *  Globals Used: wHookType
 *
 *  +++
 *
 *  Notes: Called from anywhere good events are sold, like hwproc.c,
 *         hmessage.c, etc.
 *
 ***************************************************************************/
VOID FAR PASCAL RecordEvent( wEventType, wData, lData )
  WORD wEventType;
  WORD wData;
  LONG lData;
{
  HDE         hde;
  QDE	      qde;
  LH	      lhFName;
  NSZ	      nszFName;
  SHORT       cb;
  CHAR        rgchTopic[100];

  /* We don't want to make the check in every message handler. */
  if ( wHookType != wRecordHook )
    return;

  /* What else gets recorded depends on what type of event it was. */
  switch ( wEventType )
    {
    case wBtnIndex:
    case wBtnHistory:
    case wMnuFilePrint:
    case wMnuFilePrintSetup:
    case wMnuFileExit:
    case wMnuEditCopy:
    case wMnuEditCopySpecial:
    case wMnuEditAnnotate:
    case wMnuHelpAbout:
      /* Record the type of event. */
      RecordEventTag( wEventType );
      /* Record the "end of event" tag. */
      RecordEndEvent();

      break;

    case wBtnBrowsePrev:
    case wBtnSearch:
    case wBtnBrowseNext:
    case wBtnAuthor:
    case wMnuBookmarkDefine:
    case wMnuBookmarkGoto:
    case wMnuBookmarkMore:
    case wMnuAuthor:
    case wJump:
    case wGlossary:
      /* Record the type of event. */
      RecordEventTag( wEventType );
      /* Get and record the new topic title. */
      hde = HdeGetEnv();
      if ( hde == nilHDE )
        return;
      GetCurrentTitleHde( hde, rgchTopic, 100 );
      RecordString( tagTopic, rgchTopic );
      /* Record the "end of event" tag. */
      RecordEndEvent();
      break;

    case wBtnBack:
      /* If this is the first wBtnBack, wait for the new topic. */
      if ( ! fBack )
        {
        fBack = fTrue;
        return;
        }

      /* Record the type of event. */
      RecordEventTag( wEventType );

      /* Get and record the new topic title. */
      hde = HdeGetEnv();
      if ( hde == nilHDE )
        return;
      GetCurrentTitleHde( hde, rgchTopic, 100 );
      RecordString( tagTopic, rgchTopic );

      /* Record the "end of event" tag. */
      RecordEndEvent();

      /* Reset the fBack flag. */
      fBack = fFalse;

      break;

#ifdef LATER
    case wBtnSearch:
      /* Write out the keyword(s) tried, topic(s) found. */
      break;

    case wBtnAuthor:
      /* Write out the button name and the topic. */
      break;
#endif

    case wMnuFileOpen:
    case wMnuHelpOnHelp:
      /* Record the type of event. */
      RecordEventTag( wEventType );
      /* Get and record the new filename and topic title. */
      hde = HdeGetEnv();
      if ( hde == nilHDE )
        return;
      GetCurrentTitleHde( hde, rgchTopic, 100 );
      qde = QdeLockHde( hde );
      lhFName = LhAlloc(0, cb = CbPartsFm(QDE_FM(qde), partAll));
      AssertF( lhFName != lhNil);
      nszFName = (NSZ) PLockLh(lhFName);
      (void) SzPartsFm(QDE_FM(qde), nszFName, cb, partAll);
      RecordString( tagFilename, nszFName );
      UnlockLh(lhFName);
      FreeLh(lhFName);
      RecordString( tagTopic, rgchTopic );
      UnlockHde( hde );
      /* Record the "end of event" tag. */
      RecordEndEvent();
      break;

#ifdef LATER
    case wMnuBookmarkDefine:
    case wMnuBookmarkGoto:
    case wMnuBookmarkMore:
      /* Write out the bookmark name and the topic it relates to. */
      break;

    case wMnuAuthor:
      /* Write out the menu item id number and the topic. */
      break;
#endif

    default:
      break;
    }

}

/***************************************************************************
 *
 -  Name: RecordEventTag
 -
 *  Purpose: To record a "start event" tag.
 *
 *  Arguments: WORD wEventType -- The type of event being recorded.
 *
 *  Globals Used: ghBuffer
 *
 *  +++
 *
 *  Notes: Called from RecordEvent() in this module.
 *
 ***************************************************************************/
VOID NEAR PASCAL RecordEventTag( wEventType )
  WORD wEventType;
{
  BUFFER FAR *qBuffer;
  WORD        cbNewBuffer;
  LOGTAG FAR *qTagData;

  /* Make sure we have enough space to write this event tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG) + sizeof(WORD);
  UnlockGh( ghBuffer );
  if ( cbNewBuffer > cbTotalBuffer )
    {
    WriteEvents( fFalse );
    }

#ifdef DEBUG
    WinPrintf( "%CRecording event %d\n", wEventType );
#endif

  /* Record the tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
  qTagData->tag = tagCompEvent;
  qTagData->cbData = sizeof(WORD);
  QvCopy( &(qTagData->rgbData[0]), &wEventType, sizeof(WORD) );
  qBuffer->cbBuffer += sizeof(LOGTAG) + sizeof(WORD);
  UnlockGh( ghBuffer );
}

/***************************************************************************
 *
 -  Name: RecordString
 -
 *  Purpose: To record a string into the log file.
 *
 *  Arguments: WORD wInfoType -- The type of information being recorded.
 *             SZ   szData    -- The string to be recorded. 
 *
 *  Globals Used: ghBuffer
 *
 *  +++
 *
 *  Notes: Called from RecordEvent() in this module.
 *
 ***************************************************************************/
VOID NEAR PASCAL RecordString( wInfoType, szData )
  WORD wInfoType;
  SZ   szData;
{
  WORD        cbData;
  BUFFER FAR *qBuffer;
  WORD        cbNewBuffer;
  LOGTAG FAR *qTagData;

  /* Get length of data string to be recorded. */
  cbData = lstrlen( szData );

  /* Make sure we have enough space to write this event tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG) + cbData;
  UnlockGh( ghBuffer );
  if ( cbNewBuffer > cbTotalBuffer )
    {
    WriteEvents( fFalse );
    }

  /* Record the tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
  qTagData->tag = (BYTE)wInfoType;
  qTagData->cbData = cbData;
  QvCopy( &(qTagData->rgbData[0]), szData, cbData );
  qBuffer->cbBuffer += sizeof(LOGTAG) + cbData;
  UnlockGh( ghBuffer );
}

/***************************************************************************
 *
 -  Name: RecordEndEvent
 -
 *  Purpose: To record an "end event" tag.
 *
 *  Globals Used: ghBuffer
 *
 *  +++
 *
 *  Notes: Called from RecordEvent() in this module.
 *
 ***************************************************************************/
VOID NEAR PASCAL RecordEndEvent()
{
  BUFFER FAR *qBuffer;
  WORD        cbNewBuffer;
  LOGTAG FAR *qTagData;

  /* Make sure we have enough space to write this event tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG);
  UnlockGh( ghBuffer );
  if ( cbNewBuffer > cbTotalBuffer )
    {
    WriteEvents( fFalse );
    }

  /* Record the tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
  qTagData->tag = tagEndEvent;
  qTagData->cbData = 0;
  qBuffer->cbBuffer += sizeof(LOGTAG);
  UnlockGh( ghBuffer );
}

/***************************************************************************
 *
 -  Name: RecordDlgText
 -
 *  Purpose: To record text typed in by the user at one of the dialog boxes
 *           provided for that purpose.
 *
 *  Arguments: WORD wWhichDlg -- Identifies the dialog box this comes from.
 *             SZ   szText    -- Text to be recorded.
 *
 *  Globals Used: ghBuffer
 *
 *  +++
 *
 *  Notes: Called from the dialog procedures in trackdlg.c.
 *
 ***************************************************************************/
VOID FAR PASCAL RecordDlgText( wWhichDlg, szText )
  WORD wWhichDlg;
  SZ   szText;
{
  BUFFER FAR *qBuffer;
  WORD        cbText;
  WORD        cbNewBuffer;
  LOGTAG FAR *qTagData;

#ifdef DEBUG
  WinPrintf( "In RecordDlgText\n" );
#endif

  /* Make sure we have enough space to write the tagged text. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  cbText = lstrlen( szText );
  cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG) + cbText;
  UnlockGh( ghBuffer );
  if ( cbNewBuffer > cbTotalBuffer )
    {
    WriteEvents( fFalse );
    }

  /* Record the tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
  qTagData->tag = (BYTE)wWhichDlg;
  qTagData->cbData = cbText;
  QvCopy( &qTagData->rgbData[0], szText, cbText );
  qBuffer->cbBuffer += sizeof(LOGTAG) + cbText;
  UnlockGh( ghBuffer );

#ifdef DEBUG
  WinPrintf( "Leaving RecordDlgText\n" );
#endif

}

/***************************************************************************
 *
 -  Name: RecordDlgFound
 -
 *  Purpose: To record whether the user found what they were looking for.
 *
 *  Arguments: WORD wFound -- One of wFoundYes, wFoundNo, wFoundNA.
 *
 *  Globals Used: ghBuffer
 *
 *  +++
 *
 *  Notes: Called by FinishedDlgProc() in trackdlg.c.
 *
 ***************************************************************************/
VOID FAR PASCAL RecordDlgFound( wFound )
  WORD wFound;
{
  BUFFER FAR *qBuffer;
  WORD        cbNewBuffer;
  LOGTAG FAR *qTagData;

#ifdef DEBUG
  WinPrintf( "In RecordDlgFound -- wFound = %d\n", wFound );
#endif

  /* Make sure we have enough space to write the tagged text. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG) + sizeof(WORD);
  UnlockGh( ghBuffer );
  if ( cbNewBuffer > cbTotalBuffer )
    {
    WriteEvents( fFalse );
    }

  /* Record the tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
  qTagData->tag = tagFound;
  qTagData->cbData = sizeof(WORD);
  QvCopy( &qTagData->rgbData[0], &wFound, sizeof(WORD) );
  qBuffer->cbBuffer += sizeof(LOGTAG) + sizeof(WORD);
  UnlockGh( ghBuffer );

#ifdef DEBUG
  WinPrintf( "Leaving RecordDlgFound\n" );
#endif

}

/***************************************************************************
 *
 -  Name: RecordAPI
 -
 *  Purpose: Record that an API event was received.
 *
 *  Arguments: GH ghEvent -- Stuff to pass to ExecAPI later.
 *
 *  Globals Used: ghBuffer,
 *
 *  +++
 *
 *  Notes: Called from DispatchProc() in helper.c when an API event is
 *         received.  PlaybackFilter() treats tagAPI events specially.
 *
 ***************************************************************************/
VOID FAR PASCAL RecordAPI( ghEvent )
  GH ghEvent;
{
  BUFFER FAR *qBuffer;
  WORD        cbNewBuffer;
  LOGTAG FAR *qTagData;
  QHLP        qHlp;
  WORD        cbEvent;

#ifdef DEBUG
  WinPrintf( "In RecordAPI\n" );
#endif

  /* Get the size of the API event. */
  AssertF( FCheckGh( ghEvent ) );
  qHlp = (QHLP)QLockGh( ghEvent );
  AssertF( qHlp != NULL );
  cbEvent = qHlp->cbData;

  /* Make sure we have enough space to write the tagged text. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  cbNewBuffer = sizeof(BUFFER) + qBuffer->cbBuffer + sizeof(LOGTAG) + cbEvent;
  UnlockGh( ghBuffer );
  if ( cbNewBuffer > cbTotalBuffer )
    {
    WriteEvents( fFalse );
    }

  /* Record the tag. */
  qBuffer = QLockGh( ghBuffer );
  AssertF( qBuffer != NULL );
  qTagData = (LOGTAG FAR *)&(qBuffer->rgbBuffer[qBuffer->cbBuffer]);
  qTagData->tag = tagAPI;
  qTagData->cbData = cbEvent;
  QvCopy( &qTagData->rgbData[0], qHlp, cbEvent );
  qBuffer->cbBuffer += sizeof(LOGTAG) + cbEvent;
  UnlockGh( ghBuffer );

  /* Unlock the event handle. */
  UnlockGh( ghEvent );

#ifdef DEBUG
  WinPrintf( "Leaving RecordAPI\n" );
#endif

}
#endif

