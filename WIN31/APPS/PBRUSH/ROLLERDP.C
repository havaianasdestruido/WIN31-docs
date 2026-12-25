/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   RollerDP.c                                  *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  flood fill draw proc                        *
*   date:   01/28/87 @ 15:35                            *
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NOKERNEL
#undef NOMB

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"

extern BOOL inMagnify;
extern POINT viewOrg;
extern int zoomWid, zoomHgt, zoomAmount;
extern RECT imageView, zoomView;
extern DWORD *rgbColor;
extern int theForeg, theBackg;
extern HPALETTE hPalette;

void RollerDP(HWND hWnd, WORD code, WORD mouseKeys, POINT newPt)
{
   HCURSOR oldcsr;
   int nSaveDC;
   HDC dc;
   HBRUSH oldbrush, brush;
   RECT rcWind;
   HRGN hRgn;
   DWORD rgb;
   WORD errMsg = 0;

   switch(code) {
/* flood fill an area */
#ifdef SPECIAL
   case WM_RBUTTONDOWN:
#endif
   case WM_LBUTTONDOWN:
      oldcsr = SetCursor(LoadCursor(NULL, IDC_WAIT));

      if(!(dc = GetDisplayDC(hWnd))) {
         errMsg = IDSNoDC;
         goto Error1;
      }
      nSaveDC = SaveDC(dc);

      GetWindowRect(hWnd, &rcWind);
      if(inMagnify) {
         newPt.x = viewOrg.x + newPt.x/zoomAmount;
         newPt.y = viewOrg.y + newPt.y/zoomAmount;

         if(!(hRgn = CreateRectRgn(viewOrg.x, viewOrg.y,
               viewOrg.x+zoomWid, viewOrg.y+zoomHgt))) {
            errMsg = IDSNoDC;
            goto Error2;
         }
         SelectClipRgn(dc, hRgn);
         DeleteObject(hRgn);

         SetBrushOrg(dc, rcWind.left+viewOrg.x-imageView.left-zoomView.left,
               rcWind.top+viewOrg.y-imageView.top-zoomView.top);
      } else
         SetBrushOrg(dc, rcWind.left-imageView.left,
               rcWind.top-imageView.top);

      if(!(brush = CreateSolidBrush(rgbColor[theForeg]))) {
         errMsg = IDSNoBrush;
         goto Error2;
      }
      oldbrush = SelectObject(dc, brush);

      rgb = (code == WM_LBUTTONDOWN) ? GetPixel(dc, newPt.x, newPt.y)
                                     : rgbColor[theBackg];
      #ifdef DEBUG
      if(hPalette) {
         int palindex;
         DWORD rgb2;
         char s[80];

         palindex = GetNearestPaletteIndex(hPalette, rgb);
         rgb2 = PALETTEINDEX(palindex);

         wsprintf(s, "rgb=(%d,%d,%d) palindex=%d rgb2=%08lx\r\n",
                   GetRValue(rgb), GetGValue(rgb), GetBValue(rgb),
                   palindex, rgb2);
         OutputDebugString(s);
//         rgb = rgb2;
      }
       #endif
      PBExtFloodFill(dc, newPt.x, newPt.y, rgb, 
                     (code == WM_LBUTTONDOWN) ? FLOODFILLSURFACE
                                              : FLOODFILLBORDER);

      if(oldbrush)
         SelectObject(dc, oldbrush);
      DeleteObject(brush);
Error2:
      RestoreDC(dc, nSaveDC);
      ReleaseDC(hWnd, dc);
Error1:
      if(errMsg)
         SimpleMessage(errMsg, NULL, MB_OK | MB_ICONEXCLAMATION);

      SetCursor(oldcsr);
      break;

   default:
      break;
   }
}

