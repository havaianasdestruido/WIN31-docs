/****************************************************************************/
/*									    */
/*  CTLMGR2.C -								    */
/*									    */
/*	Skip Dialog Handling Routines					    */
/*									    */
/****************************************************************************/
#if 0

#include "user.h"


extern  HBITMAP hbmWallpaper;           /* Bitmap that will be drawn on the desktop */
extern  HANDLE  hpalWallpaper;          /* Pallette of the desktop bitmap */
extern  WORD    wWallpaperStyle;        /* Flags, how to draw said bitmap. */
extern  POINT   ptDesktop;              /* Tiling, or center origin */

HBITMAP hbmWallpaperSave = 0;
POINT   ptDesktopSave;
int     wWallpaperStyleSave;
HANDLE  hpalWallpaperSave;
LPSTR   lpstrStr;
BOOL    fSpecialWallpaper = FALSE;

int SkipSM4(LPSTR lp)
{
    register int cnt = 0;

    if (*lpstrStr == '\n')
      {
        lpstrStr++;
        return(-1);
      }

    if (*lpstrStr == '\r')
        return(0);

    while (*lpstrStr != ' ')
      {
        *lp++ = *lpstrStr++;
        cnt++;
      }
    *lp++ = *lpstrStr++;
    cnt++;
    return(cnt);
}

void SkipSM5(LPSTR src, LPSTR dst, BYTE key, int len)
{
    register BYTE val;

    while (len--) {
        val = *src ^ key;
        key = *src;
        *dst = val;

        src++;
        dst++;
    }
}


void FAR PASCAL SkipSM2(void)
{
    HBITMAP hbmSave;
    int     cx = cxScreenCS;
    int     cy = cyScreenCS;
    RECT    rc;
    HANDLE  hResource, hRes;
    char    string[80];
    int     len;
    int     xBase = 5;
    int     curline = 5;
    int     width;

    if (hbmWallpaperSave)
        return;
    if ((hbmSave = CreateBitmap(cx, cy, 1, 1, NULL)) == NULL)
        return;
    if ((hResource = FindResource(hInstanceWin, MAKEINTRESOURCE(1), (LPSTR)"BITNAP")) == NULL)
        return;
    if ((hRes = LoadResource(hInstanceWin, hResource)) == NULL)
        return;
    if ((lpstrStr = LockResource(hRes)) == NULL)
        return;
    len = *(int FAR *)lpstrStr;
    lpstrStr++;
    lpstrStr++;
    SkipSM5(lpstrStr, lpstrStr, 'w', len);

    if (hbmWallpaper)
      {
        hbmWallpaperSave = hbmWallpaper;
        ptDesktopSave = ptDesktop;
        wWallpaperStyleSave = wWallpaperStyle;
        hpalWallpaperSave = hpalWallpaper;
      }

    fSpecialWallpaper = TRUE;
    hbmWallpaper = hbmSave;
    hbmSave = SelectObject(hdcMonoBits, hbmWallpaper);
    SetRect(&rc, 0, 0, cx, cy);
    FillRect(hdcMonoBits, &rc, hbrWhite);

    while (TRUE)
      {
        len = SkipSM4((LPSTR)string);
        if (len == 0)
            break;
        if (len == -1)
          {
            xBase = 5;
            curline += cySysFontChar;
            continue;
          }
        width = (int)GetTextExtent(hdcMonoBits, (LPSTR)string, len);
        if (xBase + width >= cx)
          {
            xBase = 5;
            curline += cySysFontChar;
          }
        TextOut(hdcMonoBits, xBase, curline, (LPSTR)string, len);
        xBase += width;
      }


    SelectObject(hdcMonoBits, hbmSave);

    UnlockResource(hRes);
    FreeResource(hRes);

    wWallpaperStyle = 0;
    ptDesktop.x = ptDesktop.y = 0;
    hpalWallpaper = 0;

    InvalidateRect(hwndDesktop, (LPRECT)NULL, TRUE);

}


void FAR PASCAL SkipSM3(void)

{
    DeleteObject(hbmWallpaper);
    hbmWallpaper = hbmWallpaperSave;
    hbmWallpaperSave = 0;
    hpalWallpaper = hpalWallpaperSave;
    ptDesktop = ptDesktopSave;
    wWallpaperStyle = wWallpaperStyleSave;
    fSpecialWallpaper = FALSE;
    InvalidateRect(hwndDesktop, (LPRECT)NULL, TRUE);
}
#endif
