/*****************************************************************************
*                                                                            *
*  CBT.C                                                                     *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989-1991.                            *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Interface to the CBT system and code to launch a CBT.                     *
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
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 11/16/89 by RobertBu
*
*  12/19/90  TomSn    Polish cbt launch -- report errors...
*  02/06/91  RobertBu Added CBT_LaunchByName, changed wParam to pass a
*                     global handle to string data.
*  02/28/91  RobertBu Added code to correctly copy the string for CBT_
*                     LaunchByName (bug #952).
*  04/02/91  RobertBu Removed most of the CBT support.
*
*****************************************************************************/


#define H_WINSPECIFIC
#define NOCOMM
#define H_CBT
#define H_MISCLYR  // for wERRS #define.
#include <help.h>

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define WM_CBTEXECUTE 0x3f9

/*******************
**
** Name:       CBT_Launch
**
** Purpose:    launches a specific CBT
**
** Arguments:  qchClass   - the window class to send the messages
**             qchProgram - the name of the program to run (if not
**                          CBT.
**                          loaded.
**             lContext   - special context value to denote which
**                          CBT to run.
**
** Returns:    nothing
**
*******************/

VOID FAR PASCAL CBT_Launch(qchClass, qchProgram, lContext)
QCH  qchClass;
QCH  qchProgram;
LONG lContext;
  {
  CBT_LaunchByName(qchClass, qchProgram, NULL, lContext);
  }

/*******************
**
** Name:       CBT_LaunchByName
**
** Purpose:    launches a specific CBT
**
** Arguments:  qchClass   - the window class to send the messages
**             qchProgram - the name of the program to run (if not
**             qchCBT     - string to be passed to the APP for the
**                          CBT.
**                          loaded.
**             lContext   - special context value to denote which
**                          CBT to run.
**
** Returns:    nothing
**
*******************/

VOID FAR PASCAL CBT_LaunchByName(qchClass, qchProgram, qchCBT, lContext)
QCH  qchClass;
QCH  qchProgram;
QCH  qchCBT;
LONG lContext;
{
  HWND hwnd;
  HANDLE h;
  SZ     sz;


  if ((hwnd = FindWindow(qchClass, NULL)) == NULL) {
    if ( 32 >= WinExec((LPSTR)qchProgram, SW_SHOW)
        || ((hwnd = FindWindow(qchClass, NULL)) == NULL)) {
       /* Can't find help, or not enough   */
       /*   memory to load help            */
      goto error;
    }
  }
  if (qchCBT) {
    h = GlobalAlloc(GMEM_MOVEABLE | GMEM_SHARE | GMEM_NOT_BANKED,
                    (DWORD)CbLenSz(qchCBT)+1);
    if (!h) goto error;
    sz = GlobalLock(h);
    SzCopy(sz, qchCBT);
    GlobalUnlock(h);
    }
  else
    h = NULL;


  if (!SendMessage(hwnd, WM_CBTEXECUTE, h, lContext)) {
    if( h ) GlobalFree( h );
 error:
    Error( wERRS_CANTRUNTUTORIAL, wERRA_RETURN );
  }
}
