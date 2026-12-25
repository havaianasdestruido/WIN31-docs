#define WIN31
#include    <windows.h>

#include    "cparrow.h"
#include    "scrnsave.h"
#include    "comstrin.h"
#include    "password.h"

/* Global variables... */
HANDLE      hMainInstance;
HWND        hMainWindow;

/* Local Function definitions... */
BOOL        AppInit             ( HANDLE, HANDLE, WORD, LPSTR );
int         DoConfigureDialog   ( HANDLE, BOOL );

/* Local variable initialization... */
extern char        szIsPassword[];
FARPROC _fnNextMsgFilterHookFunc;

HCURSOR     hcurOld;

#define     THRESHOLD       3


//***************************************************************************

BOOL AppInit(HANDLE hInst,HANDLE hPrev,WORD sw,LPSTR szCmdLine)
{
  WNDCLASS cls;
  int      dx,dy;

  if (hPrev != NULL) 
    return FALSE;

  /*
   *  Register a class for the main application window
   */
  cls.hCursor        = NULL;
  cls.hIcon          = LoadIcon(hInst,MAKEINTATOM(ID_APP));
  cls.lpszMenuName   = NULL;
  cls.lpszClassName  = "WindowsScreenSaverClass";
  cls.hbrBackground  = GetStockObject(BLACK_BRUSH);
  cls.hInstance      = hInst;
  cls.style          = CS_VREDRAW | CS_HREDRAW | CS_SAVEBITS | CS_DBLCLKS;
  cls.lpfnWndProc    = ScreenSaverProc;
  cls.cbWndExtra     = 0;
  cls.cbClsExtra     = 0;

  if (!RegisterClass(&cls))
    return FALSE;

  dx = GetSystemMetrics (SM_CXSCREEN);
  dy = GetSystemMetrics (SM_CYSCREEN);
  hMainWindow = CreateWindowEx (WS_EX_TOPMOST, "WindowsScreenSaverClass",
      "\0", WS_POPUP|WS_VISIBLE, 0, 0, dx, dy, (HWND)NULL, (HMENU)NULL,
      (HANDLE)hInst, (LPSTR)NULL);

  if (hMainWindow)
    return TRUE;

  return FALSE;        
}


//***************************************************************************


int PASCAL WinMain(HANDLE hInst, HANDLE hPrev, LPSTR szCmdLine, WORD sw)
{
MSG         msg;
int         nRetVal;
VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;

extern char szAppName[];

  /* Save instance handle for DialogBoxs */
  hMainInstance = hInst;

  /* Register as a nice windows app */
  if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
      "RegisterPenApp"))
    (*lpfnRegisterPenApp)(1, TRUE);
  
  LoadString(hInst, idsAppName, szAppName, 40);
  MyHelpMessage=RegisterWindowMessage(szAppName);

  if (MyHelpMessage)
  {
    fpMessageFilter=MakeProcInstance((FARPROC)HelpMessageFilterHookFunction,
                     hMainInstance);
    _fnNextMsgFilterHookFunc=SetWindowsHook(WH_MSGFILTER, 
                        fpMessageFilter);
  }

  /* Parse through the command line.  If the parameter is -s, /s, or s, then
  bring up a configure dialog box.  Otherwise, bring up the normal 
  window...*/
  if(!((!lstrcmpi(szCmdLine,"/s") || !lstrcmpi(szCmdLine,"-s")) ||
      !lstrcmpi(szCmdLine,"s")))
  {
    if(!((!lstrcmpi(szCmdLine,"/c") || !lstrcmpi(szCmdLine,"-c")) ||
      !lstrcmpi(szCmdLine,"c")))
      nRetVal = DoConfigureDialog(hInst,FALSE);
    else
      nRetVal = DoConfigureDialog(hInst,TRUE);
    goto GetOut;
  }

  /* Call initialization procedure */
  if (!AppInit(hInst,hPrev,sw,szCmdLine))
  {
    nRetVal = FALSE;
    goto GetOut;
  }

  /* Message Loop for the program... */
  while (GetMessage(&msg,NULL,0,0))
  {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }
  nRetVal = msg.wParam;

GetOut:
  /* Deregister with pen windows */
  if (lpfnRegisterPenApp)
    (*lpfnRegisterPenApp)(1, FALSE);
  if (MyHelpMessage)
  {
    UnhookWindowsHook(WH_MSGFILTER, fpMessageFilter);
    FreeProcInstance(fpMessageFilter);
  }

  return(nRetVal);
}


//***************************************************************************


LONG FAR PASCAL DefScreenSaverProc(hWnd, msg, wParam, lParam)
HWND        hWnd;
unsigned    msg;
WORD        wParam;
long        lParam;
{
static BOOL     fHere=FALSE;
static POINT    ptLast;
static BOOL     bDialogUp=FALSE;
POINT           ptCursor,ptCheck;

  switch (msg) 
  {
    case WM_SYSCOMMAND:
      if ((wParam==SC_SCREENSAVE) || (wParam==SC_CLOSE))
        return FALSE;
      break;

    case WM_DESTROY:
      PostQuitMessage(0);
      break;

    case WM_SETCURSOR:
      SetCursor(NULL);
      break;

    case WM_NCACTIVATE:
      if (wParam==FALSE && !bDialogUp)
        return FALSE;
      break;

    case WM_ACTIVATE:
    case WM_ACTIVATEAPP:
      if(wParam != FALSE)               // only fall through if we are
        break;                          // losing the focus...

    case WM_MOUSEMOVE:
      if(!fHere)
      {
        GetCursorPos(&ptLast);
        fHere = TRUE;
      }
      else
      {
        GetCursorPos(&ptCheck);
        if(ptCursor.x = ptCheck.x - ptLast.x)
        {
          if(ptCursor.x < 0)
            ptCursor.x *= -1;
        }
        if(ptCursor.y = ptCheck.y - ptLast.y)
        {
          if(ptCursor.y < 0)
            ptCursor.y *= -1;
        }
        if((ptCursor.x + ptCursor.y) > THRESHOLD)
          goto SHOWDIALOG;
      }
      break;

    case WM_LBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_RBUTTONDOWN:
      GetCursorPos(&ptCursor);
      ptCursor.x ++;
      ptCursor.y ++;
      SetCursorPos(ptCursor.x,ptCursor.y);
      GetCursorPos(&ptCheck);
      if(ptCheck.x != ptCursor.x && ptCheck.y != ptCursor.y)
      ptCursor.x -= 2;
      ptCursor.y -= 2;
      SetCursorPos(ptCursor.x,ptCursor.y);
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
SHOWDIALOG:
      if (!bDialogUp)
      {
        bDialogUp=TRUE;
        if (fnGetPassword(hMainWindow))
        {
          PostMessage(hWnd,WM_CLOSE,0,0l);
          break;
        }
        else
        {
          bDialogUp=FALSE;
          SetFocus(hWnd);
          if (msg==WM_MOUSEMOVE) fHere=FALSE;
          break;
        }
      }
      return FALSE;
  }
  return DefWindowProc(hWnd,msg,wParam,lParam);
}


//***************************************************************************


int         DoConfigureDialog       ( hInst, fParent )
HANDLE      hInst;
BOOL        fParent;
{
FARPROC     fpDialog;
HWND        hWndParent;

  if((fpDialog = MakeProcInstance(ScreenSaverConfigureDialog,hInst)) == NULL)
    return FALSE;
  else
  {
    if(fParent)
      hWndParent = GetActiveWindow();
    else
      hWndParent = NULL;
    if(RegisterDialogClasses(hInst))
    {
      hMainWindow = NULL;
      DialogBox(hInst,MAKEINTRESOURCE(DLG_SCRNSAVECONFIGURE),
            hWndParent,fpDialog);
    }

    FreeProcInstance(fpDialog);
  }
  return TRUE;
}


//***************************************************************************


BOOL fnGetPassword(hWnd)
HWND    hWnd;
{
  FARPROC fpDialog;
  int     nRetVal;
  HANDLE  hInst;
  extern  char szAppName[];


  hInst=GetWindowWord(hWnd, GWW_HINSTANCE);
  if (GetPrivateProfileInt(szAppName, szIsPassword, 0, szIniFile))
  {
    if((fpDialog = MakeProcInstance(DlgGetPassword,hInst)) == NULL)
      return FALSE;
    nRetVal=DialogBox(hInst, MAKEINTRESOURCE(DLG_ENTERPASSWORD), 
              hWnd, fpDialog);
    FreeProcInstance(fpDialog);
    return nRetVal;
  }
  return TRUE;
}

//***************************************************************************

DWORD FAR PASCAL HelpMessageFilterHookFunction(nCode, wParam, lpMsg)
int nCode;
WORD wParam;
LPMSG lpMsg;
{

  if (nCode < 0)
    goto DefHook;

  if (nCode==MSGF_DIALOGBOX)
    if (lpMsg->message==WM_KEYDOWN && lpMsg->wParam==VK_F1)
    {
      HWND hTemp;
      HWND hParent=lpMsg->hwnd;

      while (hParent != NULL)
      {
        hTemp=hParent;
        if (!(GetWindowLong(hTemp, GWL_STYLE) & WS_CHILD))
          break;
        hParent=GetWindowWord(hParent, GWW_HWNDPARENT);
      }

      PostMessage(hTemp, MyHelpMessage, 0, 0L);
      return TRUE;
    }
    else

DefHook:
      return DefHookProc(nCode, wParam, (LONG)lpMsg, &_fnNextMsgFilterHookFunc);
  return 0;

}
