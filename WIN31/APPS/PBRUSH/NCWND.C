/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
//
//  Routines for creating windows with custom NON-CLIENT areas
//

#include <windows.h>
#include "ncwnd.h"

#ifndef PUBLIC
    #define PUBLIC  FAR  PASCAL
    #define PRIVATE NEAR PASCAL
    #define EXPORT  FAR  PASCAL
#endif

#define cyCaption   7
#define cxFrame     1
#define cyFrame     1
#define cxSize      cyCaption           // size of sizing corner
#define cySize      cyCaption

#define WF_ACTIVE    0x0001
#define WF_SIZEBOX   0x0002
#define WF_SIZEFRAME WS_THICKFRAME
#define WF_SYSMENU   WS_SYSMENU
#define WF_MINIMIZED WS_MINIMIZE

#define SetWF(hwnd,wf)  SetWindowLong(hwnd, GWL_STYLE, GetWindowLong(hwnd,GWL_STYLE) | (wf))
#define ClrWF(hwnd,wf)  SetWindowLong(hwnd, GWL_STYLE, GetWindowLong(hwnd,GWL_STYLE) &~(wf))
#define TestWF(hwnd,wf) (GetWindowLong(hwnd,GWL_STYLE) & (wf))

static  HBRUSH hbrActiveCaption;
static  HBRUSH hbrInActiveCaption;
static  HBRUSH hbrWindowFrame;
static  HBRUSH hbrSysBox;

void PRIVATE ncCalcRect  (HWND hwnd, LPRECT lprc);
LONG PRIVATE ncHitTest   (HWND hwnd, POINT pt);
void PRIVATE ncDrawFrame (HWND hwnd);

//
//  ncMsgFilter
//
//  This function is a message filter, it should be called insted of
//  DefWindowProc() by the WndProc's of windows that want a custom
//  non-client area.  If ncMsgFilter does not handle a message it will
//  pass it on to DefWindowProc.
//
//  ncMsgFilter *must* see the following messages:
//
//      WM_NC*
//      WM_SYSCOMMAND
//      WM_COMMAND
//      WM_INITMENU
//
LONG PUBLIC ncMsgFilter (HWND hwnd, short msg, WORD wParam, LONG lParam)
{
    switch (msg)
    {
        case WM_NCACTIVATE:     // wParam == active state
            if (wParam)
                SetWF(hwnd, WF_ACTIVE);
            else
                ClrWF(hwnd, WF_ACTIVE);

            ncDrawFrame(hwnd);
            return TRUE;

        case WM_NCCALCSIZE:     // lParam == LPRECT of window rect
            ncCalcRect(hwnd,(LPRECT)lParam);
            return 0L;

        case WM_NCCREATE:       // Sent before WM_CREATE
            if (hbrActiveCaption == NULL)
            {
                hbrActiveCaption   = CreateSolidBrush(GetSysColor(COLOR_ACTIVECAPTION));
                hbrInActiveCaption = CreateSolidBrush(GetSysColor(COLOR_INACTIVECAPTION));
                hbrWindowFrame     = CreateSolidBrush(GetSysColor(COLOR_WINDOWFRAME));
                hbrSysBox          = GetStockObject(BLACK_BRUSH);
            }
            break;

        case WM_NCDESTROY:      // Sent before WM_DESTROY
            break;

        case WM_NCHITTEST:      // lParam is POINT in screen cords
            return ncHitTest(hwnd,MAKEPOINT(lParam));

        case WM_NCPAINT:
            ncDrawFrame(hwnd);
            return 0L;

        //
        //  Dont activate the window when it is clicked on in the CLIENT
        //  area, this is useful for "tool" windows.
        //
        //  Should this behaviour be controled by a style bit?
        //
        case WM_MOUSEACTIVATE:
            if (LOWORD(lParam) == HTCLIENT)
                return MA_NOACTIVATE;

            break;

	case WM_INITMENU:
            EnableMenuItem((HMENU)wParam,SC_SIZE,
                TestWF(hwnd,WF_SIZEFRAME) ? MF_ENABLED : MF_GRAYED);
	    EnableMenuItem((HMENU)wParam,SC_MOVE,     MF_ENABLED);
	    EnableMenuItem((HMENU)wParam,SC_MINIMIZE, MF_GRAYED);
	    EnableMenuItem((HMENU)wParam,SC_MAXIMIZE, MF_GRAYED);
	    EnableMenuItem((HMENU)wParam,SC_RESTORE,  MF_GRAYED);
	    EnableMenuItem((HMENU)wParam,SC_TASKLIST, MF_ENABLED);
	    EnableMenuItem((HMENU)wParam,SC_CLOSE,    MF_ENABLED);
	    return 0L;

        case WM_COMMAND:
            if (LOWORD(lParam) == 0 && wParam >= SC_SIZE)
		PostMessage(hwnd,WM_SYSCOMMAND,wParam,lParam);

            break;

        case WM_SYSCOMMAND:
            switch (wParam & 0xFFF0)
            {
                //
                //  Drop the system menu
                //
                case SC_KEYMENU:
                    if (LOWORD(lParam) != ' ')
                        break;
                    else
                        wParam = HTSYSMENU;

                    // Fall through!

                case SC_MOUSEMENU:
                    if ((wParam & 0x000F) == HTSYSMENU)
                    {
                        RECT rc;

                        GetWindowRect(hwnd,&rc);
                        TrackPopupMenu(GetSystemMenu(hwnd,FALSE), 0,
                             rc.left+cxFrame, rc.top+cyFrame+cyCaption,
                             0, hwnd,NULL);

                        return 0L;
                    }
                    break;
                //
                //  Turn off the WS_THICKFRAME style bit during a
                //  move operation so we get a "thin" move frame
                //
                case SC_MOVE:
                    if (TestWF(hwnd,WS_THICKFRAME))
                    {
                        ClrWF(hwnd,WS_THICKFRAME);
                        lParam = DefWindowProc(hwnd,msg,wParam,lParam);
                        SetWF(hwnd,WS_THICKFRAME);
                        return lParam;
                    }
                    break;
            }
            break;

        case WM_NCLBUTTONDOWN:
        case WM_NCMOUSEMOVE:
        case WM_NCLBUTTONUP:
        case WM_NCLBUTTONDBLCLK:
        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONUP:
        case WM_NCRBUTTONDBLCLK:
        case WM_NCMBUTTONDOWN:
        case WM_NCMBUTTONUP:
        case WM_NCMBUTTONDBLCLK:
            break;
    }

    return DefWindowProc(hwnd,msg,wParam,lParam);
}


void PRIVATE ncCalcRect(HWND hwnd, LPRECT lprc)
{
    InflateRect(lprc,-cxFrame,-cyFrame);
    lprc->top += cyCaption + cyFrame;
}

LONG PRIVATE ncHitTest(HWND hwnd, POINT pt)
{
  register int	x;
  register int	y;
  RECT		rcWindow;
  RECT		rcClient;

  x = pt.x;
  y = pt.y;

  /* If the window is minimized and iconic, return HTCAPTION. */
  if (TestWF(hwnd, WF_MINIMIZED))
      return HTCAPTION;

  /* Get Client and Window rects in screen coordinates. */

  GetWindowRect(hwnd, &rcWindow);
  rcClient = rcWindow;
  ncCalcRect(hwnd,&rcClient);

  if (PtInRect(&rcClient, pt))
      return(HTCLIENT);

    /* Does the window have a frame? */
    if (TestWF(hwnd, WF_SIZEFRAME))
    {
        /* Are we touching the frame? */
        InflateRect(&rcWindow, -cxFrame, -cyFrame);

        if (!PtInRect(&rcWindow, pt))
        {
            /* We're somewhere on the window frame. */
            if (y >= rcWindow.bottom)
            {
                if (x <= rcWindow.left + cxSize)
                    return HTBOTTOMLEFT;
                if (x >= rcWindow.right - cxSize)
                    return HTBOTTOMRIGHT;
                return HTBOTTOM;
            }
            else if (y <= rcWindow.top)
            {
                if (x <= rcWindow.left + cxSize)
                    return(HTTOPLEFT);
                if (x >= rcWindow.right - cxSize)
                    return(HTTOPRIGHT);
                return HTTOP;
            }
            else if (x <= rcWindow.left)
            {
                if (y <= rcWindow.top + cySize)
                    return HTTOPLEFT;
                if (y >= rcWindow.bottom - cySize)
                    return HTBOTTOMLEFT;
                return HTLEFT;
            }
            else
            {
                if (y <= rcWindow.top + cySize)
                    return HTTOPRIGHT;
                if (y >= rcWindow.bottom - cySize)
                    return HTBOTTOMRIGHT;
                return HTRIGHT;
            }
        }
    }

    /* Are we above the client area? */
    if (y < rcClient.top)
    {
        if (y < (rcWindow.top + cyCaption) && y >= rcWindow.top)
        {
            /* In caption area.  Now see if we're in the system menu box */
            if ((TestWF(hwnd, WF_SYSMENU)) &&
                x < rcWindow.left + (cxSize+cxFrame) && x >= rcWindow.left)
                return HTSYSMENU;

            /* In caption area.  Now see if we're in the grow box */
            if ((TestWF(hwnd, WF_SIZEBOX)) &&
                x > rcWindow.right - (cxSize+cxFrame) && x <= rcWindow.right)
                return HTGROWBOX;

            return HTCAPTION;
        }

        /* We're hitting on the very top of a window without a sizing frame. */
        return HTNOWHERE;
    }

    return HTNOWHERE;
}

void PRIVATE ncDrawFrame(HWND hwnd)
{
    HDC  hdc;
    RECT rc;

    hdc = GetWindowDC(hwnd);

    GetWindowRect(hwnd,&rc);
    OffsetRect(&rc,-rc.left,-rc.top);

    SelectObject(hdc,hbrWindowFrame);
    FastWindowFrame(hdc, &rc, cxFrame, cyFrame, PATCOPY);

    InflateRect(&rc,-cxFrame,-cyFrame);

    rc.top += cyCaption;
    rc.bottom = rc.top+cyFrame;
    FillRect(hdc,&rc,hbrWindowFrame);

    rc.top -= cyCaption;
    rc.bottom -= cyFrame;

    if (TestWF(hwnd,WF_ACTIVE))
    {
        FillRect(hdc,&rc,hbrActiveCaption);

        if (TestWF(hwnd,WF_SYSMENU))
        {
            SelectObject(hdc,hbrSysBox);
            PatBlt(hdc,rc.left+cxFrame,rc.top+cyFrame,cyCaption-2*cyFrame,cyCaption-2*cyFrame,PATCOPY);
        }

        if (TestWF(hwnd,WF_SIZEBOX))
        {
            SelectObject(hdc,hbrSysBox);
            PatBlt(hdc,rc.right+cxFrame-cxSize,rc.top+cyFrame,cyCaption-2*cyFrame,cyCaption-2*cyFrame,PATCOPY);
        }
    }
    else
    {
        FillRect(hdc,&rc,hbrInActiveCaption);
    }

    ReleaseDC(hwnd,hdc);
}
