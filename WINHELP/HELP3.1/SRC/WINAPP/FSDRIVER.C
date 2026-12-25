/*****************************************************************************
*
*  fsdriver.c
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*
******************************************************************************
*
*  Testing Notes
*
*
******************************************************************************
*
*  Current Owner:
*
******************************************************************************
*
*  Released by Development:
*
******************************************************************************
*
*  Revision History:
*   ??-??-19??  ???     Created
*   04-Oct-1990 LeoN    hwndHelp => hwndHelpCur; hwndTopic => hwndTopicCur
*
*****************************************************************************/
#define H_FS
#define H_LLFILE

#define publicsw extern

#include  "hvar.h"
#include  "wprintf.h"
#include  "fsdriver.h"

DLGRET  FSDriverDlg(HWND, unsigned, WORD, LONG );


DLGRET
FSDriverDlg(
HWND      hWnd,
unsigned  wMsg,
WORD      p1,
LONG      p2
) {
  CHAR    rgch[ 30 ];
  static  HFS hfs = hNil;
  static  HF  hf;
  static  BOOL  fHfsOpen = fFalse;
  static  BOOL  fHfOpen = fFalse;
  RC      rc;
  SZ      sz;
  LONG    l;
  FS_PARAMS fsp;
  WORD    wOrigin;
  FM	    fm;

  GetDlgItemText( hWnd, DLGEDIT, rgch, 30 );
  sz = ( rgch );

  // REVIEW: this is probably going to leave fms all over the heap with no
  //	     way to get rid of them.  not sure what to do.
  fm = FmNewSzDir(sz, dirCurrent);

  switch ( wMsg )
    {
    case WM_COMMAND:
      switch( p1 )
        {
        case DLGOK:
        case DLGEDIT:
          break;

        case  FS_CREATEFS:
          if ( fHfsOpen )
            {
            WinPrintf( "A FS is already open.\n" );
            break;
            }

          fsp.cbBlock = 64;

	  hfs = HfsCreateFileSysFm(fm, &fsp );

          fHfsOpen = ( hfs != hNil );

          WinPrintf( "Create of fs `%s' %sed.\n",
                   rgch,
                   fHfsOpen ? "succeed" : "fail" );
          break;

        case  FS_DESTROYFS:
	  rc = RcDestroyFileSysFm(fm);
          WinPrintf( "Destroy of fs `%s' %sed.\n", rgch,
                   rc == rcSuccess ? "succeed" : "fail" );
          break;
  
        case  FS_OPENFS:
          if ( fHfsOpen )
            {
            WinPrintf( "A FS is already open.\n" );
            break;
            }
	  hfs = HfsOpenFm(fm, fFSOpenReadWrite);

          fHfsOpen = ( hfs != hNil );

          WinPrintf(
                   "open of fs `%s' %sed.\n",
                   rgch,
                   fHfsOpen ? "succeed" : "fail" );
          break;
  
        case  FS_CLOSEFS:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
          fHfsOpen = fFalse;

          WinPrintf( "Close Fs returned %d.\n", RcCloseHfs( hfs ) );
          break;

        case  FS_CREATEFILE:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
          hf = HfCreateFileHfs( hfs, sz, 0 );
          fHfOpen = ( hf != hNil );
            
          WinPrintf( "create of file `%s' %sed.\n",
                   rgch,
                   fHfOpen ? "succeed" : "fail" );
          break;

        case  FS_UNLINKFILE:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
            WinPrintf( "unlink of file `%s' returned %d.\n",
                    rgch,
                    RcUnlinkFileHfs( hfs, sz ) );
          break;

        case  FS_OPENFILE:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
          if ( fHfOpen )
            {
            WinPrintf( "A file is already open.\n" );
            break;
            }
          hf = HfOpenHfs( hfs, sz, 0 );
          fHfOpen = ( hf != hNil );
          WinPrintf( "open of file `%s' %sed.\n",
                    rgch,
                    fHfOpen ? "succeed" : "fail" );
          break;

        case  FS_CLOSEFILE:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }

          if ( !fHfOpen )
            {
            WinPrintf( "No file is open.\n" );
            break;
            }
          rc = RcCloseHf( hf );
          fHfOpen = ( rc != rcSuccess );
          WinPrintf( "close file returned %d.\n", rc );
          break;

        case  FS_READFILE:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
          if ( !fHfOpen )
            {
            WinPrintf( "No file is open.\n" );
            break;
            }

          l = LcbReadHf( hf, sz, l ),

          WinPrintf( "read returned %ld and produced <%s>.\n",
                  l, rgch );

          /* display data read... */
          break;

        case  FS_WRITEFILE:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
          if ( !fHfOpen )
            {
            WinPrintf( "No file is open.\n" );
            break;
            }
          l = CbLenSz( sz );
          WinPrintf( "write returned %ld\n", LcbWriteHf( hf, sz, l ) );
          break;

        case  FS_TELLFILE:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
          if ( !fHfOpen )
            {
            WinPrintf( "No file is open.\n" );
            break;
            }
          WinPrintf( "tell returned %ld.\n", LTellHf( hf ) );
          break;

        case  FS_SEEKFILE:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
          if ( !fHfOpen )
            {
            WinPrintf( "No file is open.\n" );
            break;
            }

          switch ( rgch[0] )
            {
            case 'b':
              wOrigin = wSeekSet;
              break;
            case 'e':
              wOrigin = wSeekEnd;
              break;
            case 'c':
              wOrigin = wSeekCur;
              break;
            default:
              wOrigin = wSeekSet;
              WinPrintf( "First character should be b, e, or c.\n" );
              break;
            }
          WinPrintf( "seek returned %ld.\n",
                   LSeekHf( hf, LFromQch( rgch + 1 ), wOrigin ) );

          break;

        case FS_FLUSH:
          if ( !fHfsOpen )
            {
            WinPrintf( "No FS is open.\n" );
            break;
            }
          rc = RcFlushHfs( hfs, BLoByteW( WLoWordL( LFromQch( rgch ) ) ) );
          if ( rc == rcSuccess )
            WinPrintf( "File system flushed.\n" );
          else
            WinPrintf( "Error %d flushing file system\n", rc );
          break;

        case DLGCANCEL:
          EndDialog( hWnd, fTrue );
          break;
        } 
    break;

    case WM_SETFOCUS:
      BringWindowToTop( hwndHelpCur );
      break;

    case WM_INITDIALOG:
      break;
    default:
      return( FALSE );
    }

  return( fFalse );
}


/* EOF */
