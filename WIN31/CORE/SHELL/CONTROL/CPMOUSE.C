/*

cpmouse.c
contained in Control Panel

This file holds all the code for the items concerning mouse:

*/

#define WIN31
#include "cutout.h"
#include "control.h"

char szDblClkSpeed[] = "DoubleClickSpeed";

#define THRESH1 0       /* 1st MouseThreshold */
#define THRESH2 1       /* 2nd MouseThreshold */
#define SPEED   2       /* MouseSpeed      */
#define ACCELMIN   0
#define ACCELMAX   (ACCELMIN + 6)   /* Range of 7 settings */


int  rgwMouse[3];
int  rgwOrigMse[3];
HWND hMouseDlg;
BOOL bSwap;
BOOL bOriginalSwap;
short nSpeed;
short nOrigSpeed;
short ClickSpeed;
short nOriginalDblClkSpeed;
WORD fInvert;
HWND hWndMLeftText;			// global variables are bad things!
HWND hWndMRightText;			// get rid of these if possible!
HWND hWndDblClkScroll;
RECT OrigRect;
RECT LeftMouseRect;
RECT RightMouseRect;
RECT DblClkRect;

void NEAR InvertMButton (HWND,WORD);
BOOL NEAR InitMouseDlg (HWND);
void NEAR MousePaint (HDC);


BOOL NEAR InitMouseDlg(HWND hDlg)
{
  POINT Origin;
  HDC hDC;
  int nTrails;
  int nTemp;

  hMouseDlg = hDlg;
  Origin.x = Origin.y = 0;
  ClientToScreen(hDlg, (LPPOINT) &Origin);

  hWndMLeftText = GetDlgItem(hDlg, MOUSE_LEFT);
  hWndMRightText= GetDlgItem(hDlg, MOUSE_RIGHT);
  GetWindowRect(hDlg, &OrigRect);

  OrigRect.left -= Origin.x;
  OrigRect.right -= Origin.x;

  GetWindowRect(GetDlgItem(hDlg, MOUSE_DBLCLKFRAME), &DblClkRect);
  DblClkRect.top -= Origin.y;
  DblClkRect.bottom -= Origin.y;
  DblClkRect.left -= Origin.x;
  DblClkRect.right -= Origin.x;
  GetWindowRect(GetDlgItem(hDlg, MOUSE_LBUTTON), &LeftMouseRect);
  LeftMouseRect.top -= Origin.y - 1;
  LeftMouseRect.bottom -= Origin.y + 1;
  LeftMouseRect.left -= Origin.x - 1;
  LeftMouseRect.right -= Origin.x + 1;
  GetWindowRect(GetDlgItem(hDlg, MOUSE_RBUTTON), &RightMouseRect);
  RightMouseRect.top -= Origin.y - 1;
  RightMouseRect.bottom -= Origin.y + 1;
  RightMouseRect.left -= Origin.x - 1;
  RightMouseRect.right -= Origin.x + 1;

  SwapMouseButton(bOriginalSwap = bSwap = SwapMouseButton(TRUE));
  if (bSwap)
    {
      char szLeft[4], szRight[4];

      GetDlgItemText(hDlg, MOUSE_LEFT, (LPSTR) szRight, 3);
      GetDlgItemText(hDlg, MOUSE_RIGHT, (LPSTR) szLeft, 3);
      SetDlgItemText(hDlg, MOUSE_LEFT, (LPSTR) szLeft);
      SetDlgItemText(hDlg, MOUSE_RIGHT, (LPSTR) szRight);
    }
  CheckDlgButton(hDlg, MOUSE_SWAP, bSwap);

  /* Enable or disable the Mouse Trails Checkbutton */

  if (!(hDC = GetDC (NULL))) {
     CheckDlgButton (hDlg,MOUSE_TRAILS,FALSE);
     EnableWindow (GetDlgItem (hDlg,MOUSE_TRAILS),FALSE);
  } else {
     nTemp = MOUSETRAILS;
     nTrails = Escape (hDC,QUERYESCSUPPORT,sizeof (int),
                       (LPSTR) (LPINT) &nTemp,NULL);
     EnableWindow (GetDlgItem (hDlg,MOUSE_TRAILS),nTrails);
     CheckDlgButton (hDlg,MOUSE_TRAILS,(nTrails > 1));
     ReleaseDC (NULL,hDC);
  }

  fInvert = (GetAsyncKeyState(VK_LBUTTON) & 0x80) ? MK_LBUTTON : 0;
  fInvert |= (GetAsyncKeyState(VK_RBUTTON) & 0x80) ? MK_RBUTTON : 0;

  hWndDblClkScroll = GetDlgItem(hDlg, MOUSE_CLICKSCROLL);
  nOriginalDblClkSpeed = ClickSpeed = GetProfileInt((LPSTR)szWindows,
                                     (LPSTR)szDblClkSpeed,
                                     CLICKMIN + CLICKRANGE/2);
  SetScrollRange(hWndDblClkScroll, SB_CTL, CLICKMIN, CLICKMAX, FALSE);
  SetScrollPos(hWndDblClkScroll, SB_CTL, CLICKMIN + CLICKMAX - ClickSpeed,TRUE);
  SetDoubleClickTime(ClickSpeed);

  SystemParametersInfo(SPI_GETMOUSE, 0, rgwMouse, FALSE);

  rgwOrigMse[THRESH1] = rgwMouse[THRESH1];
  rgwOrigMse[THRESH2] = rgwMouse[THRESH2];
  rgwOrigMse[SPEED] = rgwMouse[SPEED];
  
/*  0 Acc               = 4
    1 Acc, 5 xThreshold = 5
    1 Acc, 4 xThreshold = 6
    1 Acc, 3 xThreshold = 7
    1 Acc, 2 xThreshold = 8
    1 Acc, 1 xThreshold = 9
    2 Acc, 5 xThreshold = 10
    2 Acc, 4 xThreshold = 11
    2 Acc, 3 xThreshold = 12
    2 Acc, 2 xThreshold = 13
*/
  nOrigSpeed = nSpeed = ACCELMIN;
  if (rgwMouse[SPEED] == 2)
      nSpeed +=  (24 - rgwMouse[THRESH2]) / 3;
  else if (rgwMouse[SPEED] == 1)
      nSpeed +=  (13 - rgwMouse[THRESH1]) / 3;
  nOrigSpeed = nSpeed;

  SetScrollRange(GetDlgItem(hDlg, MOUSE_SPEEDSCROLL), SB_CTL, ACCELMIN, ACCELMAX, FALSE);
  SetScrollPos(GetDlgItem(hDlg, MOUSE_SPEEDSCROLL), SB_CTL, nSpeed, TRUE);

  return TRUE;
}

void NEAR InvertMButton(hDC, wButton)
HDC hDC;
WORD wButton;
{
  InvertRect(hDC, 
      (LPRECT) ((wButton & MK_LBUTTON) ? &LeftMouseRect : &RightMouseRect));
  fInvert ^= wButton;
}

void NEAR MousePaint(HDC hDC)
{
  WORD wParam;

  UpdateWindow(hWndMLeftText);
  UpdateWindow(hWndMRightText);
  wParam = ((GetKeyState(VK_LBUTTON) & 0x80) ? MK_LBUTTON : 0);
  if ((fInvert ^ wParam) & MK_LBUTTON)
    {
      InvertMButton(hDC, MK_LBUTTON);
    }
  wParam = ((GetKeyState(VK_RBUTTON) & 0x80) ? MK_RBUTTON : 0);
  if ((fInvert ^ wParam) & MK_RBUTTON)
    {
      InvertMButton(hDC, MK_RBUTTON);
    }
  return;
}


BOOL CALLBACK MouseDlg(HWND hDlg, unsigned  message, WORD wParam, LONG lParam)
{
  HDC hDC;
  char szTemp[10];
  PAINTSTRUCT ps;
  int nTrailSize;
  RECT Rect, rI;         /* Used in WM_PAINT, testing with IntersectRect */
  static BOOL bTrails;

  switch (message)
    {
      case WM_INITDIALOG:
        InitMouseDlg(hDlg);
        bTrails = IsDlgButtonChecked (hDlg,MOUSE_TRAILS);
        break;

      case WM_HSCROLL:
        if (HIWORD(lParam) == hWndDblClkScroll)
          {
            switch(wParam)
              {
                case SB_LINEUP:
                  ClickSpeed += CLICKRANGE/50;
                  break;
         
                case SB_LINEDOWN:
                  ClickSpeed -= CLICKRANGE/50;
                  break;
    
                case SB_PAGEUP:
                  ClickSpeed += CLICKRANGE/5;
                  break;

                case SB_PAGEDOWN:
                  ClickSpeed -= CLICKRANGE/5;
                  break;

                case SB_THUMBPOSITION:
                  ClickSpeed = CLICKMAX + CLICKMIN - LOWORD(lParam);
                  break;

                case SB_TOP:
                  ClickSpeed = CLICKMIN;
                  break;

                case SB_BOTTOM:
                  ClickSpeed = CLICKMAX;
                  break;

                case SB_THUMBTRACK:
                case SB_ENDSCROLL:
                  return TRUE;
                  break;
              }
            if (ClickSpeed > CLICKMAX)
                ClickSpeed = CLICKMAX;
            else if (ClickSpeed < CLICKMIN)
                ClickSpeed = CLICKMIN;

            SetScrollPos((HWND) HIWORD(lParam),SB_CTL, CLICKMAX + CLICKMIN - ClickSpeed, TRUE);
            SetDoubleClickTime(ClickSpeed);
          }
        else
          {
            switch(wParam)
              {
                case SB_LINEUP:
                  nSpeed--;
                  break;
         
                case SB_LINEDOWN:
                  nSpeed++;
                  break;
    
                case SB_PAGEUP:
                  nSpeed -= 3;
                  break;

                case SB_PAGEDOWN:
                  nSpeed += 3;
                  break;

                case SB_THUMBPOSITION:
                  nSpeed = LOWORD(lParam);
                  break;

                case SB_TOP:
                  nSpeed = ACCELMAX;
                  break;

                case SB_BOTTOM:
                  nSpeed = ACCELMIN;
                  break;

                case SB_THUMBTRACK:
                case SB_ENDSCROLL:
                  return TRUE;
                  break;
              }
            if (nSpeed > ACCELMAX)
                nSpeed = ACCELMAX;
            else if (nSpeed < ACCELMIN)
                nSpeed = ACCELMIN;

            SetScrollPos((HWND) HIWORD(lParam),SB_CTL, nSpeed, TRUE);
            if (nSpeed == 0)
              {
                rgwMouse[THRESH1] = rgwMouse[THRESH2] = rgwMouse[SPEED] = 0;
              }
            else if (nSpeed < 4)
              {
                rgwMouse[SPEED] = 1;
                rgwMouse[THRESH1] = 13 - 3 * nSpeed;
                rgwMouse[THRESH2] = 0;
              }
            else
              {
                rgwMouse[SPEED] = 2;
                rgwMouse[THRESH1] = 4;
                rgwMouse[THRESH2] = 24 - 3 * nSpeed;
              }
            SystemParametersInfo(SPI_SETMOUSE, 0, rgwMouse, FALSE);
          }
        break;

      case WM_RBUTTONDBLCLK:
      case WM_LBUTTONDBLCLK:
        if ( PtInRect(&DblClkRect, MAKEPOINT(lParam)) )
          {
            hDC = GetDC(hDlg);
            InvertRect(hDC,  &DblClkRect);
            ReleaseDC(hDlg, hDC);
            ValidateRect(hDlg,  &DblClkRect);
          }
/* fall through */

      case WM_RBUTTONDOWN:
      case WM_RBUTTONUP:
      case WM_LBUTTONDOWN:
      case WM_LBUTTONUP:
      case WM_MOUSEMOVE:
        hDC = GetDC(hDlg);
        MousePaint(hDC);
        ReleaseDC(hDlg, hDC);
        ValidateRect(hDlg, &LeftMouseRect);
        ValidateRect(hDlg, &RightMouseRect);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	      goto DoHelp;

            case MOUSE_TRAILS:

                 if (hDC = GetDC (NULL)) {
                    if (IsDlgButtonChecked (hDlg,MOUSE_TRAILS)) {
                       nTrailSize = -1;
                       Escape (hDC,MOUSETRAILS,sizeof (int),
                               (LPSTR) ((LPINT) &nTrailSize),NULL);
                    } else {
                       nTrailSize = 0;
                       Escape (hDC,MOUSETRAILS,sizeof (int),
                               (LPSTR) ((LPINT) &nTrailSize),NULL);
                    }
                    ReleaseDC (NULL,hDC);
                 }
                 break;

            case MOUSE_SWAP:
              CheckDlgButton(hDlg, MOUSE_SWAP, (bSwap = !IsDlgButtonChecked(hDlg,MOUSE_SWAP)));
              SwapMouseButton(bSwap);

              {
                char szLeft[4], szRight[4];

                GetDlgItemText(hDlg, MOUSE_LEFT, szRight, 3);
                GetDlgItemText(hDlg, MOUSE_RIGHT, szLeft, 3);
                SetDlgItemText(hDlg, MOUSE_LEFT, szLeft);
                SetDlgItemText(hDlg, MOUSE_RIGHT, szRight);
              }
              InvalidateRect(hDlg, &LeftMouseRect, TRUE);
              InvalidateRect(hDlg, &RightMouseRect, TRUE);
              UpdateWindow(hDlg);
              fInvert = (GetAsyncKeyState(VK_LBUTTON) & 0x80) ? MK_LBUTTON : 0;
              fInvert |= (GetAsyncKeyState(VK_RBUTTON) & 0x80) ? MK_RBUTTON : 0;
              break;

            case IDOK:
/* change cursor to hourglass */
              HourGlass(TRUE);

              if (bSwap != bOriginalSwap)
                  WriteProfileString(szWindows, "SwapMouseButtons",
                                       (bSwap ? (LPSTR)szYes : (LPSTR)szNo));

              /* Support mouse trails */

              if (IsWindowEnabled (GetDlgItem (hDlg,MOUSE_TRAILS))) {
                 if (hDC = GetDC (NULL)) {
                    if (IsDlgButtonChecked (hDlg,MOUSE_TRAILS)) {
                       nTrailSize = -1;
                       Escape (hDC,MOUSETRAILS,sizeof (int),
                               (LPSTR) ((LPINT) &nTrailSize),NULL);
                    } else {
                       nTrailSize = 0;
                       Escape (hDC,MOUSETRAILS,sizeof (int),
                               (LPSTR) ((LPINT) &nTrailSize),NULL);
                    }
                    ReleaseDC (NULL,hDC);
                 }
              }

              if (ClickSpeed != nOriginalDblClkSpeed)
                {
                  itoa(ClickSpeed, szTemp);
                  WriteProfileString(szWindows, szDblClkSpeed, szTemp);
                }

	      // this sends the win.ini change message

              SystemParametersInfo(SPI_SETMOUSE, 0, rgwMouse,
		    SPIF_UPDATEINIFILE | SPIF_SENDWININICHANGE);

              HourGlass(FALSE);

              EndDialog(hDlg,NULL);
              break;

            case IDCANCEL:

              /* Support mouse trails */

              if (IsWindowEnabled (GetDlgItem (hDlg,MOUSE_TRAILS))) {
                 if (hDC = GetDC (NULL)) {
                    if (bTrails) {
                       nTrailSize = -1;
                       Escape (hDC,MOUSETRAILS,sizeof (int),
                               (LPSTR) ((LPINT) &nTrailSize),NULL);
                    } else {
                       nTrailSize = 0;
                       Escape (hDC,MOUSETRAILS,sizeof (int),
                               (LPSTR) ((LPINT) &nTrailSize),NULL);
                    }
                    ReleaseDC (NULL,hDC);
                 }
              }
              SetDoubleClickTime(nOriginalDblClkSpeed);
              SwapMouseButton(bOriginalSwap);
              SystemParametersInfo(SPI_SETMOUSE, 0, rgwOrigMse, FALSE);
              EndDialog(hDlg,NULL);
              break;
          }
        break;

      case WM_ACTIVATE:
      case WM_MOUSEACTIVATE:
      case WM_ACTIVATEAPP:
              InvalidateRect(hDlg, &LeftMouseRect, TRUE);
              InvalidateRect(hDlg, &RightMouseRect, TRUE);
              UpdateWindow(hDlg);
              fInvert = (GetKeyState(VK_LBUTTON) & 0x80) ? MK_LBUTTON : 0;
              fInvert |= (GetKeyState(VK_RBUTTON) & 0x80) ? MK_RBUTTON : 0;
        break;

      case WM_PAINT:
        GetUpdateRect(hDlg, &Rect, FALSE);
        if (IntersectRect(&rI, &Rect, &LeftMouseRect))
          {
            InvalidateRect(hDlg,  &LeftMouseRect, TRUE);
            fInvert &= !MK_LBUTTON;
          }
        if (IntersectRect(&rI, &Rect,&RightMouseRect))
          {
            InvalidateRect(hDlg,  &RightMouseRect, TRUE);
            fInvert &= !MK_RBUTTON;
          }
        if (IntersectRect(&rI, &Rect,&DblClkRect))
          {
            InvalidateRect(hDlg,  &DblClkRect, TRUE);
          }
        hDC = BeginPaint(hDlg, &ps);
        MousePaint(hDC);
        EndPaint(hDlg, &ps);
        break;

      default:
       	  if (message == wHelpMessage) {
DoHelp:
	     CPHelp(hDlg);

	     return TRUE;
	  } else
	     return FALSE;
        break;
    }

  return(TRUE);
}
