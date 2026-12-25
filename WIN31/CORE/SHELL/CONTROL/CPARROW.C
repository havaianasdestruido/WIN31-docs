#include "control.h"

#define SHIFT_TO_DOUBLE 1
#define DOUBLECLICK     0
#define PRESSINVERT     1
#define POINTSPERARROW  3
#define ARROWXAXIS      15
#define ARROWYAXIS      15

extern HANDLE hInst;

#if 0
POINT Arrow[11] = {16,1, 2,14, 12,14, 12,20, 2,20, 16,33,
                   29,20, 20,20, 20,14, 29,14/*, 16,1*/};
#endif

#if 0
POINT ArrowUp[7] = {5,2, 8,5, 6,5, 6,7, 4,7, 4,5, 2,5};
POINT ArrowDown[7] = {4,10, 6,10, 6,12, 8,12, 5,15, 2,12, 4,12};
#endif

POINT ArrowUp[POINTSPERARROW] = {7,1, 3,5, 11,5};
POINT ArrowDown[POINTSPERARROW] = {7,13, 3,9, 11,9};

BOOL bRight;
RECT rUp, rDown;
LPRECT lpUpDown;
BOOL bArrowTimed = FALSE;
HANDLE hParent;


BOOL FAR PASCAL OddArrowWindow(HWND hArrowWnd)
{
  HWND hParent;
  RECT rResize;
  BOOL bResize;

  GetWindowRect(hArrowWnd, (LPRECT)&rResize);
  if (!(bResize = (rResize.right - rResize.left) % 2))
    {
      rResize.right++;
      ScreenToClient(hParent = GetParent(hArrowWnd), (LPPOINT)&rResize.left);
      ScreenToClient(hParent, (LPPOINT)&rResize.right);
      MoveWindow(hArrowWnd, rResize.left, rResize.top,
            (rResize.right - rResize.left),
            (rResize.bottom - rResize.top), FALSE);
    }
  return(bResize);
}

WORD UpOrDown()
{
  LONG pt;
  WORD retval;

  pt = GetMessagePos();
  if (PtInRect((LPRECT)&rUp, MAKEPOINT(pt)))
      retval = SB_LINEUP;
  else if (PtInRect((LPRECT)&rDown, MAKEPOINT(pt)))
      retval = SB_LINEDOWN;
  else
      retval = -1;      /* -1, because SB_LINEUP == 0 */
  return(retval);
}

WORD CALLBACK ArrowTimerProc(HWND hWnd, WORD wMsg, int nID, DWORD dwTime)
{
  WORD wScroll;

  if ((wScroll = UpOrDown()) != -1)
    {
      if (bRight == WM_RBUTTONDOWN)
          wScroll += SB_PAGEUP - SB_LINEUP;
      SendMessage(hParent, WM_VSCROLL, wScroll,
                             MAKELONG(GetWindowWord(hWnd, GWW_ID), hWnd));
    }
/* Don't need to call KillTimer(), because SetTimer will reset the right one */
  SetTimer(hWnd, nID, 50, ArrowTimerProc);
  return(0);
}

#if PRESSINVERT
void InvertArrow(HANDLE hArrow, WORD wScroll)
{
  HDC hDC;

  lpUpDown = (wScroll == SB_LINEUP) ? &rUp : &rDown;
  hDC = GetDC(hArrow);
  ScreenToClient(hArrow, (LPPOINT)&(lpUpDown->left));
  ScreenToClient(hArrow, (LPPOINT)&(lpUpDown->right));
  InvertRect(hDC, lpUpDown);
  ClientToScreen(hArrow, (LPPOINT)&(lpUpDown->left));
  ClientToScreen(hArrow, (LPPOINT)&(lpUpDown->right));
  ReleaseDC(hArrow, hDC);
  ValidateRect(hArrow, lpUpDown);
  return;
}
#endif

LONG CALLBACK ArrowControlProc(HWND hArrow, unsigned message, WORD wParam,
      LONG lParam)
{
  PAINTSTRUCT ps;
  RECT rArrow;
  HBRUSH hbr, hbrOld;
  HPEN hpn, hpnOld;
  BOOL bNoBr;
  short fUpDownOut;
  WORD wScroll;

  switch (message)
    {
/*
      case WM_CREATE:
        break;

      case WM_DESTROY:
        break;
*/

      case WM_MOUSEMOVE:
        if (!bRight)  /* If not captured, don't worry about it */
            break;

        if (lpUpDown == &rUp)
            fUpDownOut = SB_LINEUP;
        else if (lpUpDown == &rDown)
            fUpDownOut = SB_LINEDOWN;
        else
            fUpDownOut = -1;

        switch (wScroll = UpOrDown())
          {
            case SB_LINEUP:
              if (fUpDownOut == SB_LINEDOWN)
                  InvertArrow(hArrow, SB_LINEDOWN);
              if (fUpDownOut != SB_LINEUP)
                  InvertArrow(hArrow, wScroll);
              break;

            case SB_LINEDOWN:
              if (fUpDownOut == SB_LINEUP)
                  InvertArrow(hArrow, SB_LINEUP);
              if (fUpDownOut != SB_LINEDOWN)
                  InvertArrow(hArrow, wScroll);
              break;

            default:
              if (lpUpDown)
                {
                  InvertArrow(hArrow, fUpDownOut);
                  lpUpDown = 0;
                }
          }
        break;

      case WM_RBUTTONDOWN:
      case WM_LBUTTONDOWN:
        if (bRight)
            break;
        bRight = message;
        SetCapture(hArrow);
        hParent = GetParent(hArrow);
        GetWindowRect(hArrow, (LPRECT) &rUp);
        CopyRect((LPRECT)&rDown, (LPRECT) &rUp);
        rUp.bottom = (rUp.top + rUp.bottom) / 2;
        rDown.top = rUp.bottom + 1;
        wScroll = UpOrDown();
#if PRESSINVERT
        InvertArrow(hArrow, wScroll);
#endif
#if SHIFT_TO_DOUBLE
        if (wParam & MK_SHIFT)
          {
            if (message != WM_RBUTTONDOWN)
                goto ShiftLClick;
            else
                goto ShiftRClick;
          }
#endif
        if (message == WM_RBUTTONDOWN)
            wScroll += SB_PAGEUP - SB_LINEUP;
        SendMessage(hParent, WM_VSCROLL, wScroll,
                             MAKELONG(GetWindowWord(hArrow, GWW_ID), hArrow));
        bArrowTimed = SetTimer(hArrow, GetWindowWord(hArrow, GWW_ID),
	      200, ArrowTimerProc);
        break;

      case WM_LBUTTONUP:
      case WM_RBUTTONUP:
        if ((unsigned)(bRight - WM_LBUTTONDOWN + WM_LBUTTONUP) == message)
          {
            bRight = 0;
            ReleaseCapture();
#if PRESSINVERT
            if (lpUpDown)
               InvertArrow(hArrow,(WORD)(lpUpDown==&rUp)?SB_LINEUP:SB_LINEDOWN);
#endif
            if (bArrowTimed)
              {
                SendMessage(hParent, WM_VSCROLL, SB_ENDSCROLL,
                              MAKELONG(GetWindowWord(hArrow, GWW_ID), hArrow));
                KillTimer(hArrow, GetWindowWord(hArrow, GWW_ID));
                ReleaseCapture();
                bArrowTimed = FALSE;
              }
          }
        break;

      case WM_LBUTTONDBLCLK:
ShiftLClick:
        wScroll = UpOrDown() + SB_TOP - SB_LINEUP;
        SendMessage(hParent, WM_VSCROLL, wScroll, 
                              MAKELONG(GetWindowWord(hArrow, GWW_ID), hArrow));
        SendMessage(hParent, WM_VSCROLL, SB_ENDSCROLL, 
                              MAKELONG(GetWindowWord(hArrow, GWW_ID), hArrow));
        break;

      case WM_RBUTTONDBLCLK:
ShiftRClick:
        wScroll = UpOrDown() + SB_THUMBPOSITION - SB_LINEUP;
        SendMessage(hParent, WM_VSCROLL, wScroll, 
                              MAKELONG(GetWindowWord(hArrow, GWW_ID), hArrow));
        SendMessage(hParent, WM_VSCROLL, SB_ENDSCROLL, 
                              MAKELONG(GetWindowWord(hArrow, GWW_ID), hArrow));
/*
        hDC = GetDC(hArrow);
        InvertRect(hDC, (LPRECT) &rArrow);
        ReleaseDC(hArrow, hDC);
        ValidateRect(hArrow, (LPRECT) &rArrow);
*/
        break;

      case WM_PAINT:
        BeginPaint(hArrow, &ps);

        GetClientRect(hArrow, (LPRECT) &rArrow);
        if (hbr = CreateSolidBrush(GetSysColor(COLOR_BTNFACE)))
          {
            FillRect(ps.hdc, (LPRECT)&rArrow, hbr);
            DeleteObject(hbr); 
          }

        SetTextColor(ps.hdc, GetSysColor(COLOR_WINDOWFRAME));
        SetMapMode(ps.hdc, MM_ANISOTROPIC);

        SetViewportOrg(ps.hdc, rArrow.left, rArrow.top);
        SetViewportExt(ps.hdc, rArrow.right - rArrow.left,
                               rArrow.bottom - rArrow.top);
        SetWindowOrg(ps.hdc, 0, 0);
        SetWindowExt(ps.hdc, ARROWXAXIS, ARROWYAXIS);

	/* Draw the line between the two halves in the window frame color
	 */
	if (hpn=CreatePen(PS_SOLID, 1, GetSysColor(COLOR_WINDOWFRAME)))
	    hpnOld = SelectObject(ps.hdc, hpn);

        MoveTo(ps.hdc, 0, (ARROWYAXIS / 2));
        LineTo(ps.hdc, ARROWXAXIS, (ARROWYAXIS / 2));

	if (hpn)
	  {
	    if (hpnOld)
		SelectObject(ps.hdc, hpnOld);
	    DeleteObject(hpn);
	  }

	/* Draw the arrows in the button text color
	 */
	if (hpn=CreatePen(PS_SOLID, 1, GetSysColor(COLOR_BTNTEXT)))
	    hpnOld = SelectObject(ps.hdc, hpn);

	if (bNoBr = !(hbr=CreateSolidBrush(GetNearestColor(ps.hdc,
	      GetSysColor(COLOR_BTNTEXT)))))
	  {
	    hbr = GetStockObject(BLACK_BRUSH);
	  }
        hbrOld = SelectObject(ps.hdc, hbr);

/*
        Polygon(ps.hdc, (LPPOINT) Arrow, 10);
*/
        Polygon(ps.hdc, (LPPOINT) ArrowUp, POINTSPERARROW);
        Polygon(ps.hdc, (LPPOINT) ArrowDown, POINTSPERARROW);

	if (hpn)
	  {
	    if (hpnOld)
		SelectObject(ps.hdc, hpnOld);
	    DeleteObject(hpn);
	  }

	if (hbrOld)
	    SelectObject(ps.hdc, hbrOld);
	if (!bNoBr)
	    DeleteObject(hbr);

        EndPaint(hArrow, &ps);
        break;

      default:
        return(DefWindowProc(hArrow, message, wParam, lParam));
        break;
    }
  return(0L);
}


BOOL RegisterArrowClass(hInst)
HANDLE hInst;
{
  WNDCLASS wcArrow;

  wcArrow.lpszClassName = "cpArrow";
  wcArrow.hInstance     = hInst;
  wcArrow.lpfnWndProc   = ArrowControlProc;
  wcArrow.hCursor       = LoadCursor(NULL, IDC_ARROW);
  wcArrow.hIcon         = NULL;
  wcArrow.lpszMenuName  = NULL;
  wcArrow.hbrBackground = COLOR_WINDOW + 1;
  wcArrow.style         = CS_HREDRAW | CS_VREDRAW;
#if DOUBLECLICK
  wcArrow.style         |= CS_DBLCLKS;
#endif
  wcArrow.cbClsExtra    = 0;
  wcArrow.cbWndExtra    = 0;

  return(RegisterClass((LPWNDCLASS) &wcArrow));
}

/*
short ArrowVScrollProc(wScroll, nCurrent, lpAVS)

wScroll is an SB_* message
nCurrent is the base value to change
lpAVS is a far pointer to the structure containing change amounts
      and limits to be used, along with a flags location for errors

returns a short value of the final amount
        the flags element in the lpAVS struct is
                0 if no problems found
         OVERFLOW set if the change exceeded upper limit (limit is returned)
        UNDERFLOW set if the change exceeded lower limit (limit is returned)
   UNKNOWNCOMMAND set if wScroll is not a known SB_* message

NOTE: Only one of OVERFLOW or UNDERFLOW may be set.  If you send in values
      that would allow both to be set, that's your problem.  Either can
      be set in combination with UNKNOWNCOMMAND (when the command is not
      known and the input value is out of bounds).
*/

short FAR PASCAL ArrowVScrollProc(short wScroll, short nCurrent, LPARROWVSCROLL lpAVS)
{
  short nDelta;

/* Find the message and put the relative change in nDelta.  If the
   message is an absolute change, put 0 in nDelta and set nCurrent
   to the value specified.  If the command is unknown, set error
   flag, set nDelta to 0, and proceed through checks.
*/

  switch (wScroll)
    {
      case SB_LINEUP:
        nDelta = lpAVS->lineup;
        break;
      case SB_LINEDOWN:
        nDelta = lpAVS->linedown;
        break;
      case SB_PAGEUP:
        nDelta = lpAVS->pageup;
        break;
      case SB_PAGEDOWN:
        nDelta = lpAVS->pagedown;
        break;
      case SB_TOP:
        nCurrent = lpAVS->top;
        nDelta = 0;
        break;
      case SB_BOTTOM:
        nCurrent = lpAVS->bottom;
        nDelta = 0;
        break;
      case SB_THUMBTRACK:
        nCurrent = lpAVS->thumbtrack;
        nDelta = 0;
        break;
      case SB_THUMBPOSITION:
        nCurrent = lpAVS->thumbpos;
        nDelta = 0;
        break;
      case SB_ENDSCROLL:
        nDelta = 0;
        break;
      default:
        lpAVS->flags = UNKNOWNCOMMAND;
        nDelta = 0;           
        break;
    }
  if (nCurrent + nDelta > lpAVS->top)
    {
      nCurrent = lpAVS->top;
      nDelta = 0;           
      lpAVS->flags = OVERFLOW;
    }
  else if (nCurrent + nDelta < lpAVS->bottom)
    {
      nCurrent = lpAVS->bottom;
      nDelta = 0;           
      lpAVS->flags = UNDERFLOW;
    }
  else
      lpAVS->flags = 0;
  return(nCurrent + nDelta);
}

