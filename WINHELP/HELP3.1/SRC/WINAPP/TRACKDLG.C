#ifdef BETA
/*****************************************************************************
*
*  TRACKDLG.C
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*  This module contains the dialog procedures required for the three dialog
*  boxes used for Tracking the User.  These dialog boxes allow us to find out
*  what the user was looking for and whether he found it.  They also allow
*  him to enter comments at any time.
*
******************************************************************************
*
*  Testing Notes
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
*  Revision History:  Created 08/23/90 by w-bethf
*
*  01/02/90  JohnD  Sample revision history comment.
*
*****************************************************************************/

#define publicsw
#include "hvar.h"
#include "tracking.h"
#include "trackdlg.h"
#include "hdlgmenu.h"

#ifdef DEBUG
#include "wprintf.h"
#endif  /* DEBUG */

_subsystem( BETA );

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define cbMaxText 256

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

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

/***************************************************************************
 *
 -  Name: StartDlgProc
 -
 *  Purpose: Dialog procedure for dialog box brought up at the beginning of
 *           every WinHelp session.
 *
 *  Arguments: standard dialog procedure
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
BOOL FAR PASCAL StartDlgProc( hDlg, iMsg, wParam, lParam )
  HWND     hDlg;
  unsigned iMsg;
  WORD     wParam;
  LONG     lParam;
{
  CHAR rgchText[cbMaxText];

  switch ( iMsg )
    {
    case WM_INITDIALOG:
      SetFocus( GetDlgItem( hDlg, DLGEDIT ) );
      return fFalse;

    case WM_COMMAND:
      switch ( wParam )
        {
        case DLGOK:
          GetDlgItemText( hDlg, DLGEDIT, rgchText, cbMaxText );
          RecordDlgText( wStart, rgchText ); 
          EndDialog( hDlg, fTrue );
          break;

        case DLGEDIT:
          return fTrue;

        default:
          return fFalse;
        }
      break;

    default:
      return fFalse;
    }

  return fTrue;

}

/***************************************************************************
 *
 -  Name: CommentsDlgProc
 -
 *  Purpose: Dialog procedure for dialog box brought up whenever the user
 *           presses the "Comments" button.
 *
 *  Arguments: standard dialog procedure
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
BOOL FAR PASCAL CommentsDlgProc( hDlg, iMsg, wParam, lParam )
  HWND     hDlg;
  unsigned iMsg;
  WORD     wParam;
  LONG     lParam;
{
  CHAR rgchText[cbMaxText];

  switch ( iMsg )
    {
    case WM_INITDIALOG:
      SetFocus( GetDlgItem( hDlg, DLGEDIT ) );
      return fFalse;

    case WM_COMMAND:
      switch ( wParam )
        {
        case DLGOK:
          if ( wHookType == wRecordHook )
            {
            GetDlgItemText( hDlg, DLGEDIT, rgchText, cbMaxText );
            RecordDlgText( wComments, rgchText );
            }
          EndDialog( hDlg, fTrue );
          break;

        case DLGCANCEL:
          EndDialog( hDlg, fTrue );
          break;

        case DLGEDIT:
          return fTrue;

        default:
          return fFalse;
        }
      break;

    default:
      return fFalse;
    }

  return fTrue;

}

/***************************************************************************
 *
 -  Name: FinishedDlgProc
 -
 *  Purpose: Dialog procedure for dialog box brought up at the end of
 *           every WinHelp session.
 *
 *  Arguments: standard dialog procedure
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
BOOL FAR PASCAL FinishedDlgProc( hDlg, iMsg, wParam, lParam )
  HWND     hDlg;
  unsigned iMsg;
  WORD     wParam;
  LONG     lParam;
{
  CHAR rgchText[cbMaxText];

  switch ( iMsg )
    {
    case WM_INITDIALOG:
      SetFocus( GetDlgItem( hDlg, DLGEDIT ) );
      return fFalse;

    case WM_COMMAND:
      switch ( wParam )
        {
        case DLGBUTTON1:
        case DLGBUTTON2:
        case DLGBUTTON3:
          RecordDlgFound( wParam );
          if ( GetDlgItemText( hDlg, DLGEDIT, rgchText, cbMaxText ) != 0 )
            {
            RecordDlgText( wFinished, rgchText );
            }
          EndDialog( hDlg, fTrue );
          break;

        case DLGEDIT:
          return fTrue;

        default:
          return fFalse;
        }
      break;

    default:
      return fFalse;
    }

  return fTrue;

}
#endif

