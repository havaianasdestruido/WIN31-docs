/*****************************************************************************
*
*  HDRV.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Description: Sample application that drive the help library.
*
******************************************************************************
*
*  Current Owner:  LeoN
*
******************************************************************************
*
*  Revision History:   Created December 1, 1988
* 20-Jun-1990 russpj    Sleazed HINSTANCE (see SLM log)
* 26-Jun-1990 RussPJ    Unsleased HINSTANCE, back to H_WINONLY build
* 02-Aug-1990 davidd    changed buttons to radio buttons, added start
*                       and end tutorial modes.
* 15-Jan-1991 LeoN      Added command line switches. Not the solution for
*                       my problem, but left 'em in.
* 01-May-1991 LeoN      Removed use of cmdTerminate. Added absolute flag to
*                       cmdQuit.
*
******************************************************************************
*
*  Known Bugs: None
*
*
*
*****************************************************************************/
#define H_WINONLY
#define NOCOMM
#define NOMINMAX
#define H_API

#include  <help.h>
#include <stdlib.h>
#include <stdio.h>
#include "hdrv.h"


                                        /* Structure for cmdPositionWin     */
typedef struct
  {
  int wStructSize;
  int x;
  int y;
  int dx;
  int dy;
  int wMax;
  char rgchMember[2];
  } WININFO, NEAR *PWININFO, FAR * QWININFO;


/*****************************************************************************
*
*                               variables
*
*****************************************************************************/

static  char    szAppName[] = "Help Driver";
static  char    szMemberName[] = "MAIN";

static  char *rgszCmd[] =
 {
  "Show Specified Context",             /* cmdContext                       */
  "Terminate Help",                     /* cmdQuit                          */
  "Show Context Based on Key String",   /* cmdKey                           */
  "Show the index",                     /* cmdIndex                         */
  "Set the index",                      /* cmdSetIndex                      */
  "Show help on help",                  /* cmdHelpOnHelp                    */
  "Make help active",                   /* cmdActive                        */
  "Unconditional termination",          /* cmdQuit w/ -1                    */
  "Execute a macro",                    /* cmdMacro                         */
  "Partial key match",                  /* cmdPartialKey                    */
  "Force file",                         /* cmdForceFile                     */
  "Move the window",                    /* cmdPositionWindow                */
 };


/*****************************************************************************
*
*                               Prototypes
*
*****************************************************************************/

LONG FAR  PASCAL  AppWndProc(HWND, unsigned, WORD, LONG);
BOOL FAR  PASCAL  AppUseHelp(HWND, unsigned, WORD, LONG);
BOOL NEAR PASCAL  AppInit(HANDLE, HANDLE);
int PASCAL WinMain(HANDLE, HANDLE, LPSTR, int);


/***************
**
** Name:      AppInit
**
** Purpose:   This is called when the application is first loaded into memory.
**            It performs all initialization that doesn't need to be done once
**            per instance.
**
** Arguments: hInst - instance handle of current instance
**            hPrev - instance handle of previous instance
**
** Returns:   TRUE iff successful
**
****************/

BOOL NEAR PASCAL AppInit(hInst, hPrev)
HANDLE hInst;
HANDLE hPrev;
  {
  WNDCLASS wndclass;

  if (!hPrev)
    {                                   /* Register a class for the main    */
                                        /*   application window             */
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.hIcon         = LoadIcon(hInst, "AppIcon");
    wndclass.lpszMenuName  = "AppMenu";
    wndclass.lpszClassName = szAppName;
    wndclass.hbrBackground = GetStockObject(BLACK_BRUSH);
    wndclass.hInstance     = hInst;
    wndclass.style         = CS_BYTEALIGNCLIENT | CS_VREDRAW | CS_HREDRAW;
    wndclass.lpfnWndProc   = AppWndProc;
    wndclass.cbWndExtra    = 0;
    wndclass.cbClsExtra    = 0;

    if (!RegisterClass(&wndclass))
      return FALSE;
    }
  return TRUE;
}


/**************
**
** Name:        AppWndProc
**
** Purpose:     The window proc for the app's main window.  This processes all
**              of the parent window's messages.
**
** Arguments:   hwnd        - window's handle
**              uiMessage   - message number
**              wParam      - message-dependent parameter
**              lParam      - message-dependent parameter
**
** Returns:     returns 0L iff message is processed
**
***************/

LONG FAR PASCAL AppWndProc(hwnd, uiMessage, wParam, lParam)
HWND      hwnd;
unsigned  uiMessage;
WORD      wParam;
LONG      lParam;
  {

  switch (uiMessage)
    {

    case WM_DESTROY:
      PostQuitMessage(0);
      break;
    default:
      return DefWindowProc(hwnd, uiMessage, wParam, lParam);
    }
  return 0L;
}



/**************
**
** Name:        WinMain
**
** Purpose:     The main procedure for the App.  After initializing, it just
**              goes into a message-processing loop until it gets a WM_QUIT
**
** Arguments:   hInst       - instance handle of current instance
**              hPrev       - instance handle of previous instance
**              lpszCmdLine - null-terminated command line
**              iCmdShow    - how window should be initially displayed
**
** Returns:     returns exit code specified in WM_QUIT
**
***************/

int PASCAL WinMain(hInst, hPrev, lpszCmdLine, iCmdShow)
HANDLE hInst;
HANDLE hPrev;
LPSTR  lpszCmdLine;
int    iCmdShow;
  {
  MSG      msz;                         /* message from queue               */
  HWND     hwnd;                        /* handle to app's window           */
  FARPROC  fpfn;

  if (!AppInit(hInst, hPrev))           /* call initialization procedure    */
    return FALSE;

  hwnd = CreateWindow
  (
    szAppName,                         /* window class                      */
    szAppName,                         /* window caption                    */
    WS_OVERLAPPEDWINDOW,               /* window style                      */
    CW_USEDEFAULT, 0,                  /* initial position                  */
    CW_USEDEFAULT, 0,                  /* initial size                      */
    NULL,                              /* parent window handle              */
    NULL,                              /* window menu handle                */
    hInst,                             /* program instance handle           */
    NULL                               /* create parameters                 */
  );

  while (*lpszCmdLine == ' ')
    lpszCmdLine++;

  /* Command line switches. May be repeated as many times as is appropriate. */
  /* May be of the form -abcd or -a -b -c -d. */

  /* Current switches: */

  /*  -c:   Send request for calc.hlp index */
  /*  -q:   Send Terminate request */

  while (*lpszCmdLine == '-')
    {
    lpszCmdLine++;
    while (*lpszCmdLine && (*lpszCmdLine != ' '))
      {
      switch (*lpszCmdLine)
        {
        case 'c':
          WinHelp (hwnd, (LPSTR)"calc.hlp", HELP_INDEX, NULL);
          break;

        case 'q':
          WinHelp (hwnd, NULL, HELP_QUIT, NULL);
          break;

        default:
          MessageBox (hwnd, "Invalid Switch Ignored", "hdrv", MB_APPLMODAL|MB_ICONEXCLAMATION|MB_OK);
          break;
        }
      lpszCmdLine++;
      }
    while (*lpszCmdLine == ' ')
      lpszCmdLine++;
    }

  ShowWindow(hwnd, SW_HIDE);
                                        /* Put up dialog                    */
  fpfn = MakeProcInstance(AppUseHelp,hInst);
  DialogBox(hInst,MAKEINTRESOURCE(HELPDRIVER),hwnd,fpfn);
  FreeProcInstance (fpfn);
                                       /* Get messages from event queue and */
                                       /*   dispatch them                   */
  while (GetMessage(&msz, NULL, 0, 0))
    {
    TranslateMessage(&msz);
    DispatchMessage(&msz);
    }
  return msz.wParam;
  }


/*******************
**
**  Name:       AppUseHelp
**
**  Purpose:    This function handles messages belonging to the
**              "UseHelp" dialog box.
**
**  Arguments:  hDlg            window handle of the dialog box
**              uiMessage       message number
**              wParam          message-dependent
**              lParam          message-dependent
**
**
**  Returns:    TRUE if message has been processed, else FALSE
**
*******************/

BOOL FAR PASCAL AppUseHelp(hDlg, uiMessage, wParam, lParam)
HWND     hDlg;
unsigned uiMessage;
WORD     wParam;
long     lParam;
  {
  char szPath[128];
  static char rgchData[128];
  static unsigned short usCommand = cmdContext;
  static unsigned long  ulContext = 0L;
  int base;
  QWININFO qwininfo;
  HANDLE   h;
  int i;


#define ctxHelp   0xFFFC
#define ctxCopy   0xFFF5
#define ctxFind   0xFFFE

#define SETVAL(x) { \
          SetDlgItemInt(hDlg, USE_VALUE, x, FALSE); \
          SendDlgItemMessage(hDlg, USE_HEX, BM_SETCHECK, 0, 0L); \
        }

  switch (uiMessage)
    {
    case WM_COMMAND:
      switch (wParam)
        {
        case IDCANCEL:                  /* User hit cancel                  */
          GetDlgItemText(hDlg, USE_PATH, (LPSTR)szPath, 127);
          WinHelp(hDlg, (LPSTR)szPath, cmdQuit,   (LONG)0L);
          EndDialog(hDlg,FALSE);
          break;

        case IDOK:                      /* User hit send                    */
          GetDlgItemText(hDlg, USE_PATH, (LPSTR)szPath, 127);
          if (SendDlgItemMessage(hDlg, USE_HEX, BM_GETCHECK, 0, 0L))
            base = 16;
           else
             base = 10;

          GetDlgItemText(hDlg, USE_DATA, (LPSTR)rgchData, 127);
          if(     usCommand != cmdKey
               && usCommand != cmdMacro
               && usCommand != cmdPartialKey
               && usCommand != cmdPositionWin
               && usCommand != cmdQuit
            )
            {
            ulContext = strtoul(rgchData, NULL, base);
            WinHelp(hDlg, (LPSTR)szPath, usCommand, ulContext);
            }
          else if (usCommand == cmdQuit)
            WinHelp(hDlg, (LPSTR)szPath, usCommand, ulContext);
          else if (usCommand == cmdPositionWin)
            {
            GetDlgItemText(hDlg, USE_DATA, (LPSTR)rgchData, 127);
            i = sizeof(WININFO) + lstrlen(szMemberName);
            if ((h = GlobalAlloc(GMEM_MOVEABLE, i)) == NULL)
              break;

            qwininfo = (QWININFO)GlobalLock(h);
            qwininfo->wStructSize = i;
            /*
            sscanf(rgchData, "%d %d %d %d %d", qwininfo->x, qwininfo->y,
                      qwininfo->dx, qwininfo->dy, qwininfo->wMax);
            */

            qwininfo->x  = 10;
            qwininfo->y  = 10;
            qwininfo->dx = 500;
            qwininfo->dy = 500;
            i = atoi(rgchData);
            if ((i <= 0) || (i > 10))
              i = 1;
            qwininfo->wMax = i;

            lstrcpy(qwininfo->rgchMember, szMemberName);
            WinHelp(hDlg, (LPSTR)szPath, usCommand, (LONG)((LPSTR)qwininfo));
            GlobalUnlock(h);
            GlobalFree(h);
            }
          else
            WinHelp(hDlg, (LPSTR)szPath, usCommand, (LONG)((LPSTR)rgchData));
          break;
                                        /* Predefined contexts              */
        case USE_QUIT:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_QUIT);
          usCommand = cmdQuit;
          ulContext = 0L;
          break;
        case USE_CONTEXT:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_CONTEXT);
          usCommand = cmdContext;
          break;
        case USE_KEY:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_KEY);
          usCommand = cmdKey;
          break;
        case USE_INDEX:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_INDEX);
          usCommand = cmdIndex;
          break;
        case USE_SETINDEX:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_SETINDEX);
          usCommand = cmdSetIndex;
          break;
        case USE_HOH:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_HOH);
          usCommand = cmdHelpOnHelp;
          break;
        case USE_TERM:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_TERM);
          usCommand = cmdQuit;
          ulContext = -1L;
          break;
        case USE_FOCUS:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_FOCUS);
          usCommand = cmdFocus;
          break;
        case USE_MACRO:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_MACRO);
          usCommand = cmdMacro;
          break;
        case USE_PARTIALKEY:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_PARTIALKEY);
          usCommand = cmdPartialKey;
          break;
        case USE_FORCEFILE:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_FORCEFILE);
          usCommand = cmdForceFile;
          break;
        case USE_MOVEWINDOW:
          CheckRadioButton(hDlg, USE_BASE, USE_END, USE_MOVEWINDOW);
          usCommand = cmdPositionWin;
          break;

       }
       if ((wParam >= USE_BASE) && (wParam <= USE_END))
         {
         SetDlgItemText(hDlg, USE_CMDTXT, (LPSTR)(rgszCmd[wParam-USE_BASE]));
         }
       return TRUE;
    case WM_INITDIALOG:
      SetDlgItemText(hDlg, USE_PATH, (LPSTR)"TEST.HLP");
      SetDlgItemText(hDlg, USE_DATA, (LPSTR)"1");
      return TRUE;
    }
  return FALSE;
  }
