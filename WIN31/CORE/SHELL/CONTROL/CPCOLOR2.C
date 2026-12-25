/*

cpcolor2.c
contained in Control Panel

This file holds all the code for the items concerning mix of color.

*/

#include "control.h"

#define SETHUEUNDEFINED 1
#define VERTICALSPLIT   0
#define ACTIVATECHANGE  1

#define RGBBOX 0

#define RGBBOXES    9
#define RGBBOXRES   9
#define RGBOFFSETX 15
#define RGBOFFSETY  5

#define  HLSMAX   RANGE
#define  RGBMAX   255

extern BOOL bCursorChanged;
extern HDC hDCBits;

extern short cyCaption, cyBorder, cyVScroll, cyVThumb;
extern short cxVScroll, cxBorder, cxSize;
extern DWORD lPrevColors[COLORDEFS];         /* system colors, RGB, on entry */

extern HWND hwndColor;
extern HWND hRainbowDlg;

extern DWORD currentRGB;
DWORD rainbowRGB;

WORD currentHue;
WORD currentSat;
WORD currentLum;

BOOL bMouseCapture;

extern BYTE fChanged;

#if RGBBOX
short iRedBase, iGreenBase, iBlueBase;
short iRedRange, iGreenRange, iBlueRange;
HWND  hRedBase, hGreenBase, hBlueBase;
HWND  hRedRange, hGreenRange, hBlueRange;
short iLineInc, iPageInc, iTopLeft, iBottomRight, iUpperBound, iLowerBound;
#endif

HWND hLumScroll;
HWND hRed, hGreen, hBlue;
HWND hHueEdit, hSatEdit, hLumEdit;
HWND hHSLRGB[6];

/* Function prototypes */

BOOL NEAR InitRainbow (HWND);
void NEAR RainbowPaint (HWND,HDC,LPRECT);
void NEAR LumArrowPaint (HDC,short);
void NEAR EraseLumArrow (HDC);
void NEAR EraseCrossHair (HDC);
void NEAR HLStoHLSPos (short);
void NEAR HLSPostoHLS (short);
void NEAR CrossHairPaint (HDC,short,short);
short NEAR RGBEditChange (short);
void FAR SetRGBEdit (short);
void FAR SetHLSEdit (short);
void FAR RGBtoHLS (DWORD); 
DWORD NEAR HLStoRGB (WORD,WORD,WORD);
void FAR ChangeColorSettings (DWORD);
void NEAR NearestSolid (HWND);
void NEAR SetupRainbowCapture (HWND);
void NEAR PaintRainbow (HWND,LPRECT);
WORD NEAR HueToRGB (WORD,WORD,WORD);

/* External function prototypes */

extern BOOL OddArrowWindow(HWND);

short H,L,S;                         /* Hue, Lightness, Saturation */
#define  RANGE   240                 /* range of values for HLS scrollbars */
                                     /* HLS-RGB conversions work best when
                                        RANGE is divisible by 6 */
#define HUEINC 4
#define SATINC 8
#define LUMINC 8

RECT Orig;

HBITMAP hRainbowBitmap;

RECT rColorSamples;
RECT rNearestPure;
RECT rCurrentColor;
RECT rRainbow;
RECT rRainbowCapture;

WORD nHuePos, nSatPos, nLumPos;
WORD nHueWidth, nSatHeight, nLumHeight;

RECT rLumCapture;
RECT rLumPaint;
RECT rLumScroll;

/* Update Color Shown */

void FAR ChangeColorSettings(dwRGBcolor)
DWORD dwRGBcolor;
{
  HDC hDC;

  RGBtoHLS(dwRGBcolor);
  if ((WORD) L != currentLum)
    {
      hDC = GetDC(hRainbowDlg);
      EraseLumArrow(hDC);
      currentLum = L;
      HLStoHLSPos(COLOR_LUM);
      LumArrowPaint(hDC, nLumPos);
      ReleaseDC(hRainbowDlg, hDC);
    }
  if (((WORD) H != currentHue) || ((WORD) S != currentSat))
    {
      currentHue = H;
      currentSat = S;
      InvalidateRect(hRainbowDlg, (LPRECT) &rLumPaint, FALSE);
      hDC = GetDC(hRainbowDlg);
      EraseCrossHair(hDC);
      HLStoHLSPos(COLOR_HUE);
      HLStoHLSPos(COLOR_SAT);
      CrossHairPaint(hDC, nHuePos, nSatPos);
      ReleaseDC(hRainbowDlg, hDC);
    }

#if 1
/* Send a message to the parent noting color change? */
  InvalidateRect(hRainbowDlg, (LPRECT) &rColorSamples, FALSE);
  UpdateWindow(hRainbowDlg);
#endif
#if 0
/* Not necessary */
  SetHLSEdit(0);
  SetRGBEdit(0);
#endif
}

void NEAR LumArrowPaint(hDC, y)
HDC hDC;
short y;
{
  HPEN   hPen;
  HBRUSH hBrush;
  POINT  Triang[3];
  int d;

  d = ((rLumScroll.left+2)-(rLumScroll.right-1));

  Triang[0].x = rLumScroll.left + 2;
  Triang[0].y = nLumPos;
  Triang[1].x = Triang[2].x = rLumScroll.right - 1;
//  Triang[1].y = nLumPos - (cyCaption >> 2);
  Triang[1].y = nLumPos - d;
//  Triang[2].y = nLumPos + (cyCaption >> 2);
  Triang[2].y = nLumPos + d;

  hPen = SelectObject(hDC, GetStockObject(BLACK_PEN));
  hBrush = SelectObject(hDC, GetStockObject(WHITE_BRUSH));
  Polygon(hDC, (LPPOINT) Triang, 3);
  SelectObject(hDC, hPen);
  SelectObject(hDC, hBrush);
  return;
}

void NEAR EraseLumArrow(HDC hDC)
{
  HBRUSH hBrush;
  RECT Rect;
  int d;

  if (hBrush=CreateSolidBrush(GetNearestColor(hDC, lPrevColors[CLIENT])))
    {
      d = ((rLumScroll.left+2)-(rLumScroll.right-1));
      Rect.left = rLumScroll.left + 1;
      //  Rect.top = nLumPos - (cyCaption >> 2) - 1;
      Rect.top = nLumPos - d + 1;
      Rect.right = rLumScroll.right;
      //  Rect.bottom = nLumPos + (cyCaption >> 2) + 1;
      Rect.bottom = nLumPos + d - 1;
      FillRect(hDC, (LPRECT) &Rect, hBrush);
      DeleteObject(hBrush);
    }
}

void NEAR EraseCrossHair(hDC)
HDC hDC;
{
  HBITMAP hOldBitmap;
  short distancex, distancey;
  short topy, bottomy, leftx, rightx;

  distancex = 10 * cxBorder;
  distancey = 10 * cyBorder;
  topy = ((WORD) rRainbow.top > nSatPos - distancey) ? 
              rRainbow.top : nSatPos - distancey;
  bottomy = ((WORD) rRainbow.bottom < nSatPos + distancey) ? 
                 rRainbow.bottom : nSatPos + distancey;
  leftx = ((WORD) rRainbow.left > nHuePos - distancex) ? 
               rRainbow.left : nHuePos - distancex;
  rightx = ((WORD) rRainbow.right < nHuePos + distancex) ? 
                rRainbow.right : nHuePos + distancex;

  hOldBitmap = SelectObject(hDCBits, hRainbowBitmap);
  BitBlt(hDC, leftx, topy, rightx - leftx, bottomy - topy,
                  hDCBits, leftx - rRainbow.left, topy - rRainbow.top, SRCCOPY);
  SelectObject(hDCBits, hOldBitmap);
  return;
}


void NEAR CrossHairPaint(hDC, x, y)
HDC hDC;
short x;
short y;
{
  short distancex, distancey;
  short topy, bottomy, topy2, bottomy2;
  short leftx, rightx, leftx2, rightx2;

  distancex = 5 * cxBorder;
  distancey = 5 * cyBorder;
  topy = (rRainbow.top > y - 2 * distancey) ? rRainbow.top : y - 2 * distancey;
  bottomy = (rRainbow.bottom < y + 2 * distancey) ? rRainbow.bottom
                                                  : y + 2 * distancey;
  leftx = (rRainbow.left > x - 2 * distancex) ? rRainbow.left
                                              : x - 2 * distancex;
  rightx = (rRainbow.right < x + 2 * distancex) ? rRainbow.right
                                              : x + 2 * distancex;
  topy2 = (rRainbow.top > y - distancey) ? rRainbow.top : y - distancey;
  bottomy2 = (rRainbow.bottom < y + distancey) ? rRainbow.bottom
                                                  : y + distancey;
  leftx2 = (rRainbow.left > x - distancex) ? rRainbow.left : x - distancex;
  rightx2 = (rRainbow.right < x + distancex) ? rRainbow.right : x + distancex;
  if (rRainbow.top < topy2)
    {
      if ((x-1) >= rRainbow.left)
        {
          MoveTo(hDC, x-1, topy2);
          LineTo(hDC, x-1, topy);
        }
      if (x < rRainbow.right)
        {
          MoveTo(hDC, x, topy2);
          LineTo(hDC, x, topy);
        }
      if ((x+1) < rRainbow.right)
        {
          MoveTo(hDC, x+1, topy2);
          LineTo(hDC, x+1, topy);
        }
    }
  if (rRainbow.bottom > bottomy2)
    {
      if ((x-1) >= rRainbow.left)
        {
          MoveTo(hDC, x-1, bottomy2);
          LineTo(hDC, x-1, bottomy);
        }
      if (x < rRainbow.right)
        {
          MoveTo(hDC, x, bottomy2);
          LineTo(hDC, x, bottomy);
        }
      if ((x+1) < rRainbow.right)
        {
          MoveTo(hDC, x+1, bottomy2);
          LineTo(hDC, x+1, bottomy);
        }
    }
  if (rRainbow.left < leftx2)
    {
      if ((y-1) >= rRainbow.top)
        {
          MoveTo(hDC, leftx2, y-1);
          LineTo(hDC, leftx, y-1);
        }
      if (y < rRainbow.bottom)
        {
          MoveTo(hDC, leftx2, y);
          LineTo(hDC, leftx, y);
        }
      if ((y+1) < rRainbow.bottom)
        {
          MoveTo(hDC, leftx2, y+1);
          LineTo(hDC, leftx, y+1);
        }
    }
  if (rRainbow.right > rightx2)
    {
      if ((y-1) >= rRainbow.top)
        {
          MoveTo(hDC, rightx2, y-1);
          LineTo(hDC, rightx, y-1);
        }
      if (y < rRainbow.bottom)
        {
          MoveTo(hDC, rightx2, y);
          LineTo(hDC, rightx, y);
        }
      if ((y+1) < rRainbow.bottom)
        {
          MoveTo(hDC, rightx2, y+1);
          LineTo(hDC, rightx, y+1);
        }
    }
  return;
}

void NEAR NearestSolid(hDlg)
HWND hDlg;
{
  HDC hDC;
  DWORD TempRGB;

  hDC = GetDC(hDlg);
  TempRGB = GetNearestColor (hDC,rainbowRGB);

  /* Check if color is already solid.  If so, return immediately.  Added
     by C. Stevens, Nov. 90 */

  if (TempRGB == rainbowRGB) {
     ReleaseDC (hDlg,hDC);
     return;
  }

  rainbowRGB = TempRGB;
  EraseCrossHair(hDC);
  EraseLumArrow(hDC);
  RGBtoHLS(rainbowRGB = GetNearestColor(hDC, rainbowRGB));
  currentHue = H;
  currentLum = L;
  currentSat = S;
  HLStoHLSPos(0);
  CrossHairPaint(hDC, nHuePos, nSatPos);
  LumArrowPaint(hDC, nLumPos);
  ReleaseDC(hDlg, hDC);
  SetHLSEdit(0);
  SetRGBEdit(0);
  InvalidateRect(hDlg, (LPRECT) &rColorSamples, FALSE);
  InvalidateRect(hDlg, (LPRECT) &rLumPaint, FALSE);
  return;
}

void NEAR SetupRainbowCapture(hDlg)
HWND hDlg;
{
  HWND hCurrentColor;

  GetWindowRect(GetDlgItem(hDlg, COLOR_RAINBOW), (LPRECT)&rRainbow);
  rRainbow.left++, rRainbow.top++;
  rRainbow.right--, rRainbow.bottom--;
  CopyRect((LPRECT)&rRainbowCapture, (LPRECT)&rRainbow);
  ScreenToClient(hDlg, (LPPOINT)&rRainbow.left);
  ScreenToClient(hDlg, (LPPOINT)&rRainbow.right);

  GetWindowRect(hLumScroll, (LPRECT)&rLumPaint);
  CopyRect((LPRECT)&rLumCapture, (LPRECT)&rLumPaint);
  rLumCapture.right += (cxSize >> 1);

  ScreenToClient(hDlg, (LPPOINT)&rLumPaint.left);
  ScreenToClient(hDlg, (LPPOINT)&rLumPaint.right);
  CopyRect((LPRECT)&rLumScroll, (LPRECT)&rLumPaint);
  rLumScroll.left = rLumScroll.right;
  rLumScroll.right += (cxSize >> 1);
  nLumHeight = rLumPaint.bottom - rLumPaint.top;

  hCurrentColor = GetDlgItem(hDlg, COLOR_CURRENT);
  GetWindowRect(hCurrentColor, (LPRECT)&rCurrentColor);
#if VERTICALSPLIT
  ++rCurrentColor.top;
  rNearestPure.bottom = rCurrentColor.bottom - 1;
  rNearestPure.left = ++rCurrentColor.left;
  rNearestPure.right = --rCurrentColor.right;
  rCurrentColor.bottom += rCurrentColor.top;
  rCurrentColor.bottom /= 2;
  rNearestPure.top = rCurrentColor.bottom;
#else
  ++rCurrentColor.left;
  rNearestPure.right = rCurrentColor.right - 1;
  rNearestPure.top = ++rCurrentColor.top;
  rNearestPure.bottom = --rCurrentColor.bottom;
  rCurrentColor.right += rCurrentColor.left;
  rCurrentColor.right /= 2;
  rNearestPure.left = rCurrentColor.right;
#endif
  ScreenToClient(hDlg, (LPPOINT)&rCurrentColor.left);
  ScreenToClient(hDlg, (LPPOINT)&rCurrentColor.right);
  ScreenToClient(hDlg, (LPPOINT)&rNearestPure.left);
  ScreenToClient(hDlg, (LPPOINT)&rNearestPure.right);

  rColorSamples.left = rCurrentColor.left;
  rColorSamples.right = rNearestPure.right;
  rColorSamples.top = rCurrentColor.top;
  rColorSamples.bottom = rNearestPure.bottom;
  return;
}


/* Color Dialog */

BOOL CALLBACK RainbowDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  BOOL bHighLum, bTemp;
  PAINTSTRUCT ps;
  HDC hDC;
  short id;
  short nVal, nNewVal;
  short nDelta, limit;
  BOOL bOK;
  BOOL bUpdateExample = FALSE;
  short nOldBkMode;
  DWORD dwSave;
  char cEdit[3];

  switch (message)
    {
      case WM_INITDIALOG:
       /* change cursor to hourglass */
          HourGlass(TRUE);

          bTemp = InitRainbow(hDlg);

        /* change cursor back to arrow */
          HourGlass(FALSE);

          if (!bTemp)
            {
              EndDialog(hDlg, NULL);
              break;                     /* ERROR EXIT */
            }

        /* make visible */
          ShowWindow(hDlg, SHOW_OPENWINDOW);
          UpdateWindow(hDlg);
          break;

#if ACTIVATECHANGE
      case WM_ACTIVATE:
          if (wParam)
              ChangeColorSettings(rainbowRGB);
          return(FALSE);
          break;
#endif

      case WM_RBUTTONDOWN:
        break;

      case WM_LBUTTONDBLCLK:
        if (PtInRect((LPRECT) &rNearestPure, MAKEPOINT(lParam)))
          {
            NearestSolid(hDlg);
            bUpdateExample = TRUE;
          }
        break;

/* Dialog Boxes don't receive MOUSEMOVE unless mouse is captured */

      case WM_MOUSEMOVE:
        if (!bMouseCapture)    /* if mouse isn't captured, break */
            break;

      case WM_LBUTTONDOWN:
        if (PtInRect((LPRECT) &rRainbow, MAKEPOINT(lParam)))
          {
            SetupRainbowCapture(hDlg);
            bUpdateExample = TRUE;
            if (message == WM_LBUTTONDOWN)
              {
                hDC = GetDC(hDlg);
                EraseCrossHair(hDC);
                ReleaseDC(hDlg, hDC);
              }

            nHuePos = LOWORD(lParam);
            HLSPostoHLS(COLOR_HUE);
            SetHLSEdit(COLOR_HUE);

            nSatPos = HIWORD(lParam);
            HLSPostoHLS(COLOR_SAT);
            SetHLSEdit(COLOR_SAT);
            rainbowRGB = HLStoRGB(currentHue, currentLum, currentSat);

            hDC = GetDC(hDlg);
            RainbowPaint(hDlg, hDC, (LPRECT)&rLumPaint);
            RainbowPaint(hDlg, hDC, (LPRECT)&rColorSamples);
            ReleaseDC(hDlg, hDC);

            SetRGBEdit(0);
            SetCapture(hDlg);
            ClipCursor((LPRECT) &rRainbowCapture);
            bMouseCapture = TRUE;
          }
        else if (PtInRect((LPRECT) &rLumPaint, MAKEPOINT(lParam))
            || (PtInRect((LPRECT) &rLumScroll, MAKEPOINT(lParam))))
          {
            SetupRainbowCapture(hDlg);
            bUpdateExample = TRUE;

            hDC = GetDC(hDlg);
            EraseLumArrow(hDC);
            LumArrowPaint(hDC, nLumPos = HIWORD(lParam));
            HLSPostoHLS(COLOR_LUM);
            SetHLSEdit(COLOR_LUM);
            rainbowRGB = HLStoRGB(currentHue, currentLum, currentSat);

            RainbowPaint(hDlg, hDC, (LPRECT)&rColorSamples);
            ReleaseDC(hDlg, hDC);
            ValidateRect(hDlg, (LPRECT) &rLumScroll);
            ValidateRect(hDlg, (LPRECT) &rColorSamples);

            SetRGBEdit(0);
            SetCapture(hDlg);
            ClipCursor((LPRECT) &rLumCapture);
            bMouseCapture = TRUE;
          }
        break;

      case WM_LBUTTONUP:
        if (bMouseCapture)
          {
            bMouseCapture = FALSE;
            SetCapture(NULL);
            ClipCursor((LPRECT) NULL);
            if (PtInRect((LPRECT) &rRainbow, MAKEPOINT(lParam)))
              {
                bUpdateExample = TRUE;
                hDC = GetDC(hDlg);
                CrossHairPaint(hDC, nHuePos = LOWORD(lParam),
                                              nSatPos = HIWORD(lParam));
                RainbowPaint(hDlg, hDC, (LPRECT)&rLumPaint);
                ReleaseDC(hDlg, hDC);
                ValidateRect(hDlg, (LPRECT) &rRainbow);
              }
            else if (PtInRect((LPRECT) &rLumPaint, MAKEPOINT(lParam)))
              {
/* Update Sample Shown */
                bUpdateExample = TRUE;
                hDC = GetDC(hDlg);
                LumArrowPaint(hDC, nLumPos);
                ReleaseDC(hDlg, hDC);
                ValidateRect(hDlg, (LPRECT) &rLumPaint);
              }
          }
        break;

      case WM_KEYDOWN:
        bTemp = 0;
        switch (wParam)
          {
            case VK_UP:
              if (currentSat < RANGE - 1)
                {
                  bTemp++;
                  currentSat += 1;
                  bHighLum = (currentLum > RANGE/2);
                  if (currentSat > (WORD) 2 * (bHighLum ? RANGE-currentLum : 
                                   currentLum))
                      if (bHighLum)
                          currentLum--;
                      else
                          currentLum++;
                }
              break;
            case VK_DOWN:
              if (currentSat)
                {
                  bTemp++;
                  currentSat -= 1;
                }
              break;
            case VK_LEFT:
              if (currentLum)
                {
                  bTemp++;
                  currentLum -= 1;
                  bHighLum = (currentLum > RANGE/2);
                  if (currentSat > (WORD) 2 * (bHighLum ? RANGE-currentLum : 
                                   currentLum))
                      if (bHighLum)
                          currentSat--;
                      else
                          currentSat++;
                }
              break;
            case VK_RIGHT:
              if (currentLum < RANGE - 1)
                {
                  bTemp++;
                  currentLum += 1;
                  bHighLum = (currentLum > RANGE/2);
                  if (currentSat > (WORD) 2 * (bHighLum ? RANGE-currentLum : 
                                   currentLum))
                      currentSat--;
                }
              break;
          }
        break;

      case WM_VSCROLL:
        for (id = 0; id < 6; id++)
          {
            if (hHSLRGB[id] == HIWORD(lParam))
                break;
          }
        if (id >= 6)
            return(FALSE);
        id += COLOR_HUE;
        if (id == COLOR_HUE)
            limit = RANGE - 1;
        else if (id < COLOR_RED)
            limit = RANGE;
        else
            limit = RGBMAX;

        nNewVal = nVal = GetDlgItemInt(hDlg, id, (BOOL FAR *) &bOK, FALSE);
        switch (wParam)
          {
            case SB_LINEUP:
              nDelta = 1;
              break;
            case SB_LINEDOWN:
              nDelta = -1;
              break;
            case SB_PAGEUP:
              nDelta = (id < COLOR_RED) ? (RANGE/6) : (RGBMAX + 1)/8;
              break;
            case SB_PAGEDOWN:
              nDelta = (id < COLOR_RED) ? -(RANGE/6) : -(RGBMAX + 1)/8;
              break;
            case SB_TOP:
              nDelta = RGBMAX;
              break;
            case SB_BOTTOM:
              nDelta = -RGBMAX;
              break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION:
              nVal = -1;
              nDelta = 0;
              break;
            case SB_ENDSCROLL:
              nDelta = 0;
              break;
            default:
              return(FALSE);
              break;
          }
        if (wParam == SB_ENDSCROLL)
          {
            SendDlgItemMessage(hDlg, id, EM_SETSEL, 0, MAKELONG(0, 32767));
            break;
          }
        if (nVal == -1)           /* Right Mouse Double Click?? */
            nVal = (limit + 1) / 2;
        else if (nVal + nDelta > limit)
          {
            nVal = (id != COLOR_HUE) ? limit : 0; /* Rollover for HUE */
            nDelta = 0;
          }
        else if (nVal + nDelta < 0)
          {
            nVal = (id == COLOR_HUE) ? limit : 0; /* Rollover for HUE */
            nDelta = 0;
          }
        if (nNewVal != nVal + nDelta)
          {
            SetDlgItemInt(hDlg, id, nVal + nDelta, FALSE);
            SendMessage(hDlg, WM_COMMAND, id, MAKELONG(0, EN_CHANGE));
          }
        SetFocus(GetDlgItem(hDlg, id));
        break;

      case WM_COMMAND:
        switch (wParam)
          {
            case IDD_HELP:       
              goto DoHelp;

            case PUSH_OK:
            case PUSH_CANCEL:
              if (bMouseCapture)
                {
                  bMouseCapture = FALSE;
                  SetCapture(NULL);
                  ClipCursor((LPRECT) NULL);
                }

/* Condition shouldn't be necessary, shouldn't get here if !hRainbowBitmap */
              if (hRainbowBitmap)
                  DeleteObject(hRainbowBitmap);
              DestroyWindow(hDlg);
              hRainbowDlg = 0;
              if (hwndColor)
                  EnableWindow(GetDlgItem(hwndColor, COLOR_MIX), TRUE);
              break;

            case COLOR_RESET:
              NearestSolid(hDlg);
              bUpdateExample = TRUE;
              break;

            case COLOR_ADD:
              fChanged |= 0x01;
              SendMessage(hwndColor, WM_USER + 0x400, 0, rainbowRGB);
              break;

            case COLOR_RED:
            case COLOR_GREEN:
            case COLOR_BLUE:
              if (HIWORD(lParam) == EN_CHANGE)
                {
                  RGBEditChange(wParam);
                  bUpdateExample = TRUE;
                }
              else if (HIWORD(lParam) == EN_KILLFOCUS)
                {
                  GetDlgItemInt(hDlg, wParam, (BOOL FAR *)&bOK, FALSE);
                  if (!bOK)
                    {
                      SetRGBEdit(wParam);
                    }
                }
              break;

            case COLOR_HUE:
              if (HIWORD(lParam) == EN_CHANGE)
                {
                  bUpdateExample = TRUE;
                  nVal = GetDlgItemInt(hDlg, COLOR_HUE,
                                           (BOOL FAR *) &bOK, FALSE);
                  if (bOK)
                    {
                      if (nVal >  RANGE - 1)
                        {
                          nVal = RANGE - 1;
                          SetDlgItemInt(hRainbowDlg, COLOR_HUE, nVal, FALSE);
                        }
                      if ((WORD) nVal != currentHue)
                        {
                          hDC = GetDC(hDlg);
                          EraseCrossHair(hDC);
                          currentHue = nVal;
                          rainbowRGB = HLStoRGB(nVal, currentLum, currentSat);
                          SetRGBEdit(0);
                          HLStoHLSPos(COLOR_HUE);
                          CrossHairPaint(hDC, nHuePos, nSatPos);
                          ReleaseDC(hDlg, hDC);
                          InvalidateRect(hDlg, (LPRECT)&rLumPaint, FALSE);
                          InvalidateRect(hRainbowDlg,
                                            (LPRECT)&rColorSamples, FALSE);
                          UpdateWindow(hDlg);
                        }
                    }
                  else if (GetDlgItemText(hDlg, wParam, (LPSTR) cEdit, 2))
                    {
                      SetHLSEdit(COLOR_HUE);
                      SendDlgItemMessage(hDlg, wParam,
                                           EM_SETSEL, 0, MAKELONG(0, 32767));
                    }
                }
#if DAVIDDOSIT
              else if (HIWORD(lParam) == EN_SETFOCUS)
                {
                  SendDlgItemMessage(hDlg, wParam,
                                           EM_SETSEL, 0, MAKELONG(0, 32767));
                }
              else if (HIWORD(lParam) == EN_KILLFOCUS)
                {
                  SendDlgItemMessage(hDlg, wParam, EM_SETSEL, 0, 0L);
                }
#endif
              break;

            case COLOR_SAT:
              if (HIWORD(lParam) == EN_CHANGE)
                {
                  bUpdateExample = TRUE;
                  nVal = GetDlgItemInt(hDlg, COLOR_SAT,
                                           (BOOL FAR *) &bOK, FALSE);
                  if (bOK)
                    {
                      if (nVal >  RANGE)
                        {
                          nVal = RANGE;
                          SetDlgItemInt(hRainbowDlg, COLOR_SAT, nVal, FALSE);
                        }
                      if ((WORD) nVal != currentSat)
                        {
                          hDC = GetDC(hDlg);
                          EraseCrossHair(hDC);
                          currentSat = nVal;
                          rainbowRGB = HLStoRGB(currentHue, currentLum, nVal);
                          SetRGBEdit(0);
                          HLStoHLSPos(COLOR_SAT);
                          CrossHairPaint(hDC, nHuePos, nSatPos);
                          ReleaseDC(hDlg, hDC);
                          InvalidateRect(hDlg, (LPRECT)&rLumPaint, FALSE);
                          InvalidateRect(hRainbowDlg,
                                            (LPRECT)&rColorSamples, FALSE);
                          UpdateWindow(hDlg);
                        }
                    }
                  else if (GetDlgItemText(hDlg, wParam, (LPSTR) cEdit, 2))
                    {
                      SetHLSEdit(COLOR_SAT);
                      SendDlgItemMessage(hDlg, wParam,
                                           EM_SETSEL, 0, MAKELONG(0, 32767));
                    }
                }
#if DAVIDDOSIT
              else if (HIWORD(lParam) == EN_SETFOCUS)
                {
                  SendDlgItemMessage(hDlg, wParam,
                                           EM_SETSEL, 0, MAKELONG(0, 32767));
                }
              else if (HIWORD(lParam) == EN_KILLFOCUS)
                {
                  SendDlgItemMessage(hDlg, wParam, EM_SETSEL, 0, 0L);
                }
#endif
              break;

            case COLOR_LUM:
              if (HIWORD(lParam) == EN_CHANGE)
                {
                  bUpdateExample = TRUE;
                  nVal = GetDlgItemInt(hDlg, COLOR_LUM,
                                           (BOOL FAR *) &bOK, FALSE);
                  if (bOK)
                    {
                      if (nVal >  RANGE)
                        {
                          nVal = RANGE;
                          SetDlgItemInt(hRainbowDlg, COLOR_LUM, nVal, FALSE);
                        }
                      if ((WORD) nVal != currentLum)
                        {
                          hDC = GetDC(hDlg);
                          EraseLumArrow(hDC);
                          currentLum = nVal;
                          HLStoHLSPos(COLOR_LUM);
                          rainbowRGB = HLStoRGB(currentHue, nVal, currentSat);
                          SetRGBEdit(0);
                          LumArrowPaint(hDC, nLumPos);
                          ReleaseDC(hDlg, hDC);
                          InvalidateRect(hRainbowDlg,
                                            (LPRECT)&rColorSamples, FALSE);
                          UpdateWindow(hDlg);
                        }
                    }
                  else if (GetDlgItemText(hDlg, wParam, (LPSTR) cEdit, 2))
                    {
                      SetHLSEdit(COLOR_LUM);
                      SendDlgItemMessage(hDlg, wParam,
                                           EM_SETSEL, 0, MAKELONG(0, 32767));
                    }
                }
#if DAVIDDOSIT
              else if (HIWORD(lParam) == EN_SETFOCUS)
                {
                  SendDlgItemMessage(hDlg, wParam,
                                           EM_SETSEL, 0, MAKELONG(0, 32767));
                }
              else if (HIWORD(lParam) == EN_KILLFOCUS)
                {
                  SendDlgItemMessage(hDlg, wParam, EM_SETSEL, 0, 0L);
                }
#endif
              break;
          }
        break;

      case WM_PAINT:
        BeginPaint(hDlg, (LPPAINTSTRUCT)&ps);
        nOldBkMode = SetBkMode(ps.hdc, TRANSPARENT);
        RainbowPaint(hDlg,  ps.hdc, (LPRECT) &ps.rcPaint);
        SetBkMode(ps.hdc, nOldBkMode);
        EndPaint(hDlg, (LPPAINTSTRUCT)&ps);
        break;

      case WM_MOVE:
          SetupRainbowCapture(hDlg);
          return(FALSE);
          break;

      default:
          if (message == wHelpMessage) {
DoHelp:
              dwSave = dwContext;
              dwContext = IDH_DLG_COLORDEFINE;
              CPHelp (hDlg);
              dwContext = dwSave;
              return (TRUE);
          } else
              return(FALSE);
    }
  if (bUpdateExample)
    {
#if 0
/* Change this to alter nearest solid and send message to parent */
      lCurColors[nElementIndex] = rainbowRGB;
      hDC = GetDC(hDlg);
      RainbowPaint(hDlg, hDC, (LPRECT)&rColorSamples);
      ReleaseDC(hDlg, hDC);
#endif
    }
  return TRUE;
}

void NEAR HLSPostoHLS(nHLSEdit)
short nHLSEdit;
{
  switch (nHLSEdit)
    {
      case COLOR_HUE:
        currentHue = (nHuePos - rRainbow.left) * (RANGE - 1) /(nHueWidth-1);
        break;
      case COLOR_SAT:
        currentSat = RANGE - (nSatPos - rRainbow.top) * RANGE /(nSatHeight-1);
        break;
      case COLOR_LUM:
        currentLum = RANGE - (nLumPos - rLumPaint.top) * RANGE /(nLumHeight-1);
        break;
      default:
        currentHue = (nHuePos - rRainbow.left) * (RANGE - 1) / nHueWidth;
        currentSat = RANGE - (nSatPos - rRainbow.top) * RANGE / nSatHeight;
        currentLum = RANGE - (nLumPos - rLumPaint.top) * RANGE / nLumHeight;
        break;
    }
  return;
}

void NEAR HLStoHLSPos(nHLSEdit)
short nHLSEdit;
{
  switch (nHLSEdit)
    {
      case COLOR_HUE:
        nHuePos = rRainbow.left + currentHue * nHueWidth / (RANGE - 1);
        break;
      case COLOR_SAT:
        nSatPos = rRainbow.top + (RANGE - currentSat) * (nSatHeight-1) / RANGE;
        break;
      case COLOR_LUM:
        nLumPos = rLumPaint.top + (RANGE - currentLum) * (nLumHeight-1)/RANGE;
        break;
      default:
        nHuePos = rRainbow.left + currentHue * nHueWidth / (RANGE - 1);
        nSatPos = rRainbow.top + (RANGE - currentSat) * nSatHeight / RANGE;
        nSatPos = rRainbow.top + (RANGE - currentSat) * (nSatHeight-1) / RANGE;
        nLumPos = rLumPaint.top + (RANGE - currentLum) * (nLumHeight-1)/RANGE;
        break;
    }
/*
  if (nSatPos >= rRainbow.bottom)
      nSatPos = rRainbow.bottom - 1;
*/
  return;
}

void FAR SetHLSEdit(nHLSEdit)
short nHLSEdit;
{
  switch (nHLSEdit)
    {
      case COLOR_HUE:
        SetDlgItemInt(hRainbowDlg, COLOR_HUE, currentHue, FALSE);
        break;
      case COLOR_SAT:
        SetDlgItemInt(hRainbowDlg, COLOR_SAT, currentSat, FALSE);
        break;
      case COLOR_LUM:
        SetDlgItemInt(hRainbowDlg, COLOR_LUM, currentLum, FALSE);
        break;
      default:
        SetDlgItemInt(hRainbowDlg, COLOR_HUE, currentHue, FALSE);
        SetDlgItemInt(hRainbowDlg, COLOR_SAT, currentSat, FALSE);
        SetDlgItemInt(hRainbowDlg, COLOR_LUM, currentLum, FALSE);
        break;
    }
  return;
}

void FAR SetRGBEdit(nRGBEdit)
short nRGBEdit;
{
  switch (nRGBEdit)
    {
      case COLOR_RED:
        SetDlgItemInt(hRainbowDlg, COLOR_RED, GetRValue(rainbowRGB), FALSE);
        break;
      case COLOR_GREEN:
        SetDlgItemInt(hRainbowDlg, COLOR_GREEN, GetGValue(rainbowRGB), FALSE);
        break;
      case COLOR_BLUE:
        SetDlgItemInt(hRainbowDlg, COLOR_BLUE, GetBValue(rainbowRGB), FALSE);
        break;
      default:
        SetDlgItemInt(hRainbowDlg, COLOR_RED, GetRValue(rainbowRGB), FALSE);
        SetDlgItemInt(hRainbowDlg, COLOR_GREEN, GetGValue(rainbowRGB), FALSE);
        SetDlgItemInt(hRainbowDlg, COLOR_BLUE, GetBValue(rainbowRGB), FALSE);
        break;
    }
  return;
}


/* InitRainbow
   Returns TRUE iff we make it
*/

BOOL NEAR InitRainbow(hDlg)
HWND hDlg;
{
  HDC hDC;
  WORD Sat, Hue;
  HBITMAP hOldBitmap;
  RECT Rect;
  HBRUSH hbrSwipe;

/* Make certain arrows are symmetric */
  OddArrowWindow(GetDlgItem(hDlg, HUESCROLL));
  OddArrowWindow(GetDlgItem(hDlg, SATSCROLL));
  OddArrowWindow(GetDlgItem(hDlg, LUMSCROLL));
  OddArrowWindow(GetDlgItem(hDlg, REDSCROLL));
  OddArrowWindow(GetDlgItem(hDlg, GREENSCROLL));
  OddArrowWindow(GetDlgItem(hDlg, BLUESCROLL));

  RGBtoHLS(rainbowRGB = currentRGB);

  hRainbowDlg = hDlg;
  hLumScroll = GetDlgItem(hDlg, COLOR_LUMSCROLL);
  hHueEdit = GetDlgItem(hDlg, COLOR_HUE);
  hSatEdit = GetDlgItem(hDlg, COLOR_SAT);
  hLumEdit = GetDlgItem(hDlg, COLOR_LUM);
  hRed = GetDlgItem(hDlg, COLOR_RED);
  hGreen = GetDlgItem(hDlg, COLOR_GREEN);
  hBlue = GetDlgItem(hDlg, COLOR_BLUE);
  hHSLRGB[0] = GetDlgItem(hDlg, HUESCROLL);
  hHSLRGB[1] = GetDlgItem(hDlg, SATSCROLL);
  hHSLRGB[2] = GetDlgItem(hDlg, LUMSCROLL);
  hHSLRGB[3] = GetDlgItem(hDlg, REDSCROLL);
  hHSLRGB[4] = GetDlgItem(hDlg, GREENSCROLL);
  hHSLRGB[5] = GetDlgItem(hDlg, BLUESCROLL);

  SetupRainbowCapture(hDlg);

  nHueWidth = rRainbow.right - rRainbow.left;
  nSatHeight = rRainbow.bottom - rRainbow.top;

  currentHue = H;
  currentSat = S;
  currentLum = L;

  HLStoHLSPos(0);
  SetRGBEdit(0);
  SetHLSEdit(0);

  hDC = GetDC(hDlg);
  hRainbowBitmap = CreateCompatibleBitmap(hDC, nHueWidth, nSatHeight);
  if (!hRainbowBitmap)
      return(FALSE);
  hOldBitmap = SelectObject(hDCBits, hRainbowBitmap);

/*
   NOTE: The final pass through this loop paints past the end of the
   selected bitmap.  Windows is a good product, and doesn't let such
   foolishness happen.  The reason it's allowed in this code is that
   there's no reason to have such checking in several places.
*/

  Rect.bottom = 0;
  for (Sat = RANGE; Sat > 0; Sat -= SATINC)
    {
      Rect.top = Rect.bottom;
      Rect.bottom = (nSatHeight * RANGE - (Sat - SATINC) * nSatHeight) / RANGE;
      Rect.right = 0;
      for (Hue = 0; Hue < (RANGE - 1); Hue += HUEINC)
        {
          Rect.left = Rect.right;
          Rect.right = ((Hue + HUEINC) * nHueWidth) / RANGE;
          if (hbrSwipe=CreateSolidBrush( HLStoRGB(Hue, RANGE / 2, Sat) ))
	    {
	      FillRect(hDCBits, (LPRECT) &Rect, hbrSwipe);
	      DeleteObject(hbrSwipe);
	    }
        }
    }
  SelectObject(hDCBits, hOldBitmap);
  ReleaseDC(hDlg, hDC);

  UpdateWindow(hDlg);

  return(TRUE);
}

void NEAR PaintRainbow(hDC, lpRect)
HDC hDC;
LPRECT lpRect;
{
  HBITMAP hOldBitmap;

  if (!hRainbowBitmap)
      return;
  hOldBitmap = SelectObject(hDCBits, hRainbowBitmap);
  BitBlt(hDC, lpRect->left, lpRect->top, lpRect->right - lpRect->left,
             lpRect->bottom - lpRect->top, hDCBits,
             lpRect->left - rRainbow.left, lpRect->top - rRainbow.top, SRCCOPY);
  SelectObject(hDCBits, hOldBitmap);
  CrossHairPaint(hDC, nHuePos, nSatPos);
  UpdateWindow(hRainbowDlg);
  return;
}

/* RainbowPaint()
*/

void NEAR RainbowPaint(hDlg, hDC, lpPaintRect)
HWND hDlg;
HDC hDC;
LPRECT lpPaintRect;
{
  WORD Lum;
  RECT Rect;
  HBRUSH hbrSwipe;

/* Paint the Current Color Sample */
  if (IntersectRect((LPRECT) &Rect, lpPaintRect, (LPRECT) &rCurrentColor))
    {
      if (hbrSwipe=CreateSolidBrush(rainbowRGB))
	{
	  FillRect(hDC,(LPRECT)&Rect,hbrSwipe);
	  DeleteObject(hbrSwipe);
	}
    }

/* Paint the Nearest Pure Color Sample */
  if (IntersectRect((LPRECT) &Rect, lpPaintRect, (LPRECT) &rNearestPure))
    {
      if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC, rainbowRGB)))
	{
	  FillRect(hDC,(LPRECT)&Rect,hbrSwipe);
	  DeleteObject(hbrSwipe);
	}
    }

/* Paint the Luminosity Range */
  if (IntersectRect((LPRECT) &Rect, lpPaintRect, (LPRECT) &rLumPaint))
    {
      Rect.left = rLumPaint.left;
      Rect.right = rLumPaint.right;
      Rect.top = rLumPaint.bottom - LUMINC / 2;
      Rect.bottom = rLumPaint.bottom;
      if (hbrSwipe=CreateSolidBrush( HLStoRGB(currentHue, 0, currentSat) ))
	{
	  FillRect(hDC,(LPRECT)&Rect,hbrSwipe);
	  DeleteObject(hbrSwipe);
	}
      for (Lum = LUMINC; Lum < RANGE; Lum += LUMINC)
        {
          Rect.bottom = Rect.top;
          Rect.top = (short) (((rLumPaint.bottom + LUMINC / 2) * (DWORD)RANGE
                              - (Lum + LUMINC) * nLumHeight) / RANGE);
          if (hbrSwipe=CreateSolidBrush(HLStoRGB(currentHue, Lum, currentSat)))
	    {
	      FillRect(hDC,(LPRECT)&Rect,hbrSwipe);
	      DeleteObject(hbrSwipe);
	    }
        }
      Rect.bottom = Rect.top;
      Rect.top = rLumPaint.top;
      if (hbrSwipe=CreateSolidBrush( HLStoRGB(currentHue, RANGE, currentSat) ))
	{
	  FillRect(hDC,(LPRECT)&Rect,hbrSwipe);
	  DeleteObject(hbrSwipe);
	}

/* Paint the bounding rectangle only when it might be necessary */
      if (!EqualRect(lpPaintRect,  (LPRECT) &rLumPaint))
        {
          hbrSwipe = SelectObject(hDC, GetStockObject(NULL_BRUSH));
          Rectangle(hDC, rLumPaint.left - 1, rLumPaint.top - 1,
                                  rLumPaint.right + 1, rLumPaint.bottom + 1);
          SelectObject(hDC, hbrSwipe);
        }
    }

/* Paint the Luminosity Arrow */
  if (IntersectRect((LPRECT) &Rect, lpPaintRect, (LPRECT) &rLumScroll))
    {
      LumArrowPaint(hDC, nLumPos);
    }

  if (IntersectRect((LPRECT) &Rect, lpPaintRect, (LPRECT) &rRainbow))
    {
      PaintRainbow(hDC, (LPRECT) &Rect);
    }
  return;
}

/* Color conversion routines --

   RGBtoHLS() takes a DWORD RGB value, translates it to HLS, and stores the
   results in the global vars H, L, and S.  HLStoRGB takes the current values
   of H, L, and S and returns the equivalent value in an RGB DWORD.  The vars
   H, L and S are written to only by 1) RGBtoHLS (initialization) or 2) the
   scrollbar handlers.

   A point of reference for the algorithms is Foley and Van Dam, pp. 618-19.
   Their algorithm is in floating point.  CHART implements a less general
   (hardwired ranges) integral algorithm.

*/

/* There are potential roundoff errors lurking throughout here.
   (0.5 + x/y) without floating point,
      (x/y) phrased ((x + (y/2))/y)
   yields very small roundoff error.
   This makes many of the following divisions look funny.
*/

                        /* H,L, and S vary over 0-HLSMAX */
                        /* R,G, and B vary over 0-RGBMAX */
                        /* HLSMAX BEST IF DIVISIBLE BY 6 */
                        /* RGBMAX, HLSMAX must each fit in a byte. */

#define UNDEFINED (HLSMAX*2/3)/* Hue is undefined if Saturation is 0 (grey-scale) */
                           /* This value determines where the Hue scrollbar is */
                           /* initially set for achromatic colors */

void  FAR RGBtoHLS(lRGBColor)
DWORD lRGBColor;
{
   short R,G,B;                /* input RGB values */
   WORD cMax,cMin;        /* max and min RGB values */
   WORD cSum,cDif;
   short  Rdelta,Gdelta,Bdelta;  /* intermediate value: % of spread from max */

   /* get R, G, and B out of DWORD */
   R = GetRValue(lRGBColor);
   G = GetGValue(lRGBColor);
   B = GetBValue(lRGBColor);

   /* calculate lightness */
   cMax = max( max(R,G), B);
   cMin = min( min(R,G), B);
   cSum = cMax + cMin;
   L = (WORD)(((cSum * (DWORD)HLSMAX) + RGBMAX )/(2*RGBMAX));

   cDif = cMax - cMin;
   if (!cDif)                   /* r=g=b --> achromatic case */
     {
       S = 0;                         /* saturation */
#ifdef SETHUEUNDEFINED
       H = UNDEFINED;                 /* hue */
#endif
     }
   else                           /* chromatic case */
     {
       /* saturation */
       if (L <= (HLSMAX/2))
           S = (WORD) (((cDif * (DWORD) HLSMAX) + (cSum / 2) ) / cSum);
       else
           S = (WORD) ((DWORD) ((cDif * (DWORD) HLSMAX) + (DWORD)((2*RGBMAX-cSum)/2) )
                                                 / (2*RGBMAX-cSum));
      /* hue */
      Rdelta = (short) (( ((cMax-R)*(DWORD)(HLSMAX/6)) + (cDif / 2) ) / cDif);
      Gdelta = (short) (( ((cMax-G)*(DWORD)(HLSMAX/6)) + (cDif / 2) ) / cDif);
      Bdelta = (short) (( ((cMax-B)*(DWORD)(HLSMAX/6)) + (cDif / 2) ) / cDif);

      if ((WORD) R == cMax)
         H = Bdelta - Gdelta;
      else if ((WORD) G == cMax)
         H = (HLSMAX/3) + Rdelta - Bdelta;
      else /* B == cMax */
         H = ((2*HLSMAX)/3) + Gdelta - Rdelta;

      if (H < 0)
         H += HLSMAX;
      if (H > HLSMAX)
         H -= HLSMAX;
   }
}

/* utility routine for HLStoRGB */
WORD NEAR HueToRGB(n1,n2,hue)
WORD n1;
WORD n2;
WORD hue;
{

   /* range check: note values passed add/subtract thirds of range */

   /* The following is redundant for WORD (unsigned int) */

#if 0
   if (hue < 0)
      hue += HLSMAX;
#endif

   if (hue > HLSMAX)
      hue -= HLSMAX;

   /* return r,g, or b value from this tridrant */
   if (hue < (HLSMAX/6))
      return ( n1 + (((n2-n1)*hue+(HLSMAX/12))/(HLSMAX/6)) );
   if (hue < (HLSMAX/2))
      return ( n2 );
   if (hue < ((HLSMAX*2)/3))
      return ( n1 + (((n2-n1)*(((HLSMAX*2)/3)-hue)+(HLSMAX/12)) / (HLSMAX/6)) );
   else
      return ( n1 );
}


DWORD NEAR HLStoRGB(hue,lum,sat)
WORD hue;
WORD lum;
WORD sat;
{
  WORD R,G,B;                      /* RGB component values */
  WORD  Magic1,Magic2;       /* calculated magic numbers (really!) */

  if (sat == 0)                /* achromatic case */
    {
      R = G = B = (lum * RGBMAX) / HLSMAX;
#ifdef SETHUEUNDEFINED
      if (hue != UNDEFINED)
        {
         /* ERROR */
        }
#endif
    }
  else                         /* chromatic case */
    {
      /* set up magic numbers */
      if (lum <= (HLSMAX/2))
          Magic2 = (WORD)((lum * ((DWORD)HLSMAX + sat) + (HLSMAX/2))/HLSMAX);
      else
          Magic2 = lum + sat - (WORD)(((lum*sat) + (DWORD)(HLSMAX/2))/HLSMAX);
      Magic1 = 2*lum-Magic2;

      /* get RGB, change units from HLSMAX to RGBMAX */
      R = (WORD)((HueToRGB(Magic1,Magic2,hue+(HLSMAX/3))*(DWORD)RGBMAX + (HLSMAX/2))) / HLSMAX;
      G = (WORD)((HueToRGB(Magic1,Magic2,hue)*(DWORD)RGBMAX + (HLSMAX/2))) / HLSMAX;
      B = (WORD)((HueToRGB(Magic1,Magic2,hue-(HLSMAX/3))*(DWORD)RGBMAX + (HLSMAX/2))) / HLSMAX;
    }
  return(RGB(R,G,B));
}

/*  RGBEditChange
Checks the edit box for a valid entry and updates the Hue, Sat, and Lum
edit controls if appropriate.  Also updates Lum picture and current
color sample.

Input:
       nDlgID   Dialog ID of Red, Green or Blue edit control.
*/

short NEAR RGBEditChange(nDlgID)
short nDlgID;
{
  BOOL bOK;               /* Check that value in edit control is unsigned int */
  BYTE *currentValue;     /* Pointer to byte in RGB to change (or reset) */
  short nVal;
  char cEdit[3];

  currentValue = (BYTE *) &rainbowRGB;
  switch (nDlgID)
    {
      case COLOR_RED:
        break;
      case COLOR_GREEN:
        currentValue++;
        break;
      case COLOR_BLUE:
        currentValue += 2;
        break;
      default:
        return(INVALID_ID);
    }
  nVal = GetDlgItemInt(hRainbowDlg, nDlgID, (BOOL FAR *) &bOK, FALSE);
  if (bOK)
    {
      if (nVal >  RGBMAX)
        {
          nVal = RGBMAX;
          SetDlgItemInt(hRainbowDlg, nDlgID, nVal, FALSE);
        }
      if (nVal != (short) *currentValue)
        {
          *currentValue = LOBYTE(nVal);
          ChangeColorSettings(rainbowRGB);
          SetHLSEdit(nDlgID);
        }
    }
  else if (GetDlgItemText(hRainbowDlg, nDlgID, (LPSTR) cEdit, 2))
    {
      SetRGBEdit(nDlgID);
      SendDlgItemMessage(hRainbowDlg, nDlgID, EM_SETSEL, 0, MAKELONG(0, 32767));
    }
  return(bOK ? VALID_ENTRY : INVALID_ENTRY);
}

