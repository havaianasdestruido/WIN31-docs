/***************************************************************************/
/*                                                                         */
/*  DTBITMAP.C                                                             */
/*									   */
/*     Support for wallpaper on the desktop.				   */
/*                                                                         */
/***************************************************************************/

/* Originally designed by ToddLa. */

#include "user.h"
#include "dtbitmap.h"

HBITMAP hbmWallpaper;		/* Bitmap that will be drawn on the desktop */
HANDLE  hpalWallpaper;          /* Pallette of the desktop bitmap */
WORD	wWallpaperStyle;	/* Flags, how to draw said bitmap. */
POINT	ptDesktop;		/* Tileing, or center origin */

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateDIBPalette                                                        */
/*									    */
/*--------------------------------------------------------------------------*/

HPALETTE NEAR PASCAL CreateDIBPalette(LPBITMAPINFOHEADER lpbi)
{
    HPALETTE hpal = NULL;
    WORD i;
    BYTE red;
    BYTE green;
    BYTE blue;
    RGBTRIPLE FAR *pColorTable;
    NPLOGPALETTE pPal;
    BOOL fOldDIB = FALSE;
    WORD BitCount;

    if (!lpbi)
	return NULL;

    /* make room for temp logical palette */
    pPal = (NPLOGPALETTE) UserLocalAlloc(ST_PALETTE, LMEM_FIXED,
    			(sizeof(LOGPALETTE) + 
                        (sizeof(PALETTEENTRY)*(MAXPAL))));

    if (!pPal)
        return(NULL);

    pColorTable = (RGBTRIPLE FAR *)((LPSTR)lpbi + (WORD)lpbi->biSize);
    if (lpbi->biSize == sizeof(BITMAPCOREHEADER))
      {
        fOldDIB = TRUE;
        BitCount = ((LPBITMAPCOREHEADER)lpbi)->bcBitCount;
      }
    else
        BitCount = lpbi->biBitCount;

    pPal->palVersion = 0x300;

    if (BitCount < 24)
      {
        if (fOldDIB || lpbi->biClrUsed == 0)
            pPal->palNumEntries = 1 << BitCount;
        else
            pPal->palNumEntries = (WORD)lpbi->biClrUsed;

        for (i = 0; i < pPal->palNumEntries; i++)
	{
            pPal->palPalEntry[i].peRed   = pColorTable->rgbtRed;
            pPal->palPalEntry[i].peGreen = pColorTable->rgbtGreen;
            pPal->palPalEntry[i].peBlue  = pColorTable->rgbtBlue;
            pPal->palPalEntry[i].peFlags = (BYTE)0;
            if (fOldDIB)
                pColorTable++;
            else
                pColorTable = (RGBTRIPLE FAR *)((LPSTR)pColorTable + 
                                                       sizeof(RGBQUAD));
	}
    }
    else
    {
        pPal->palNumEntries = MAXPAL;

	red = green = blue = 0;

        for (i = 0; i < pPal->palNumEntries; i++)
	{
            pPal->palPalEntry[i].peRed   = red;
            pPal->palPalEntry[i].peGreen = green;
            pPal->palPalEntry[i].peBlue  = blue;
            pPal->palPalEntry[i].peFlags = (BYTE)0;

	    if (!(red += 32))
		if (!(green += 32))
		    blue += 64;
	}
    }

    hpal = CreatePalette((LPLOGPALETTE)pPal);

    LocalFree((HANDLE)pPal);
    return (hpal);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CI_LoadBitmap() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HBITMAP NEAR PASCAL CI_LoadBitmap(LPSTR szFile)
/* effects: Reads a bitmap out of the specified file. 
 */
{
  OFSTRUCT	rOF;
  HFILE 	fh;
  DWORD 	dw;

  BITMAPFILEHEADER bf;
  HANDLE	hbi;
  HANDLE	hBits;
  HBITMAP	hbm = NULL;
  HBITMAP	hnewbm = NULL;
  HBITMAP	hbmT;
  HBITMAP	hnewbmT;
  HDC		hdc;
  HDC		hdcTemp;
  HPALETTE      hpalT=NULL;

  WORD		cb;
  LPSTR 	lpBits;
  int		nScans;
  WORD          Height;
  WORD		Width;
  WORD		nNewWidth;
  WORD		nNewHeight;
  WORD		BitCount;
  int		nScrWidth;
  int		nScrHeight;
  int		nXRept;
  int		nYRept;
  int		i;

  LPBITMAPINFOHEADER lpbi;
  LPBITMAPCOREHEADER lpci = 0;

  fh = OpenFile(szFile, (LPOFSTRUCT)&rOF, OF_READ);

  if (fh == HFILE_ERROR)
      goto LBError;

  /* we need a screen DC */
  hdc = GetScreenDC();

  /* Read the DIB header */
  if (sizeof(bf) != _lread(fh, (LPSTR)&bf, sizeof(bf)))
      goto LBErrorfh;

  /* Is this a DIB ? */
  if (bf.bfType != BFT_BITMAP)
      goto LBErrorfh;

  /* Read the BITMAP info. */
  cb = sizeof(BITMAPINFOHEADER) + sizeof(RGBQUAD) * MAXPAL;
  hbi = GlobalAlloc(GHND, (LONG)cb);
  if (!hbi)
      goto LBErrorfh;

#ifdef PMODE
  lpbi = (void FAR *)MAKELONG(0,hbi);
#else
  lpbi = (void FAR *)GlobalLock(hbi);
#endif

  _lread(fh, (LPSTR)lpbi, cb);


  if (lpbi->biSize == sizeof(BITMAPCOREHEADER))
    {
      /* Old style bitmap */
      lpci = (LPBITMAPCOREHEADER)lpbi;
      Height = lpci->bcHeight;
      Width  = lpci->bcWidth;
      BitCount = lpci->bcBitCount;
      dw = (DWORD)WIDTHBYTES(Width * BitCount) * (DWORD)Height;
    }
  else
    {
      Height = (WORD)lpbi->biHeight;
      Width  = (WORD)lpbi->biWidth;
      BitCount = lpbi->biBitCount;
      if ((dw = lpbi->biSizeImage) == 0)
           dw = (DWORD)(WIDTHBYTES(Width * BitCount)) * (DWORD)Height;
    }

  /* see if we need to create a palette */
  if (!(wWallpaperStyle & DTF_NOPALETTE) && fPaletteDisplay)
    {
      hpalWallpaper = CreateDIBPalette(lpbi);
      if (hpalWallpaper)
          SetObjectOwner(hpalWallpaper, hInstanceWin);
    }
  else
      hpalWallpaper = NULL;

  /* Create the bitmap. NOTE this MONO test is WRONG! */
  if (BitCount == 1)
      hbm = CreateBitmap(Width, Height, 1, 1, NULL);
  else
      hbm = CreateCompatibleBitmap(hdc, Width, Height);

  /* Any problems? */
  if (!hbm)
      goto LBErrorh;

  SetObjectOwner(hbm, hInstanceWin);

  /* Alloc space to hold the bits. Add four so that we don't fault on display
   * drivers that screwed up dibit stuff. 
   */
  hBits = GlobalAlloc(GHND, dw+4);

  /* Any problems? */
  if (!hBits)
    {
      DeleteObject(hbm);
      hbm = NULL;
      goto LBErrorh;
    }

  _llseek(fh, bf.bfOffBits,0 /* SEEK_SET */);

  if (hpalWallpaper)
    {
      hpalT = SelectPalette(hdcBits,hpalWallpaper,FALSE);
      RealizePalette(hdcBits);
    }

  /* Set the bits */
  lpBits = (LPSTR)MAKELONG(0, hBits);
  _hread(fh, lpBits, dw);

  /* do the device independent set to our own format */
  SetDIBits(hdcBits, hbm, 0, Height, lpBits, (LPBITMAPINFO)lpbi, DIB_RGB_COLORS);

  if (hpalWallpaper && hpalT)
    {
      SelectPalette(hdcBits,hpalT,FALSE);
      RealizePalette(hdcBits);
    }

  GlobalFree(hBits);

  /* mod, t-fabj, may 14 1991 */
  /* for performance, ensure "original" bitmap is a min. size */
  /* (except in real mode) */
  if ((wWallpaperStyle & DTF_TILE)) {
      nScrWidth = rgwSysMet[SM_CXSCREEN];
      nScrHeight = rgwSysMet[SM_CYSCREEN];
      nXRept = (int)( (rgwSysMet[SM_CXSCREEN] / MINXSIZE) / Width );
      if( !nXRept )
	nXRept = 1;
      nYRept = (int)( (nScrHeight / MINYSIZE) / Height );
      if( !nYRept )
	nYRept = 1;

      if( nXRept + nYRept > 2 ) {
	 /* must expand the bitmap */
	 nNewWidth = Width * nXRept;
	 nNewHeight = Height * nYRept;

	 /* How big is the new bitmap */
	 cb	= WIDTHBYTES(nNewWidth * BitCount);
	 nScans = nNewHeight;

	 /* Create the new (bigger) bitmap. NOTE this MONO test is WRONG! */
	 if (BitCount == 1)
	     hnewbm = CreateBitmap(nNewWidth, nNewHeight, 1, 1, NULL);
	 else
	     hnewbm = CreateCompatibleBitmap(hdc, nNewWidth, nNewHeight);

	 /* Any problems? */
	 if (!hnewbm)
	    goto LBErrorh;

	 /* create a DC for this bitmap */
	 hdcTemp = CreateCompatibleDC( hdcBits );
	 /* Any problems? */
	 if (!hdcTemp) {
	    DeleteObject(hnewbm);
	    hnewbm = NULL;
	    goto LBErrorh;
	 }

	 hnewbmT = SelectObject(hdcTemp, hnewbm);
	 hbmT = SelectObject(hdcBits, hbm);

	 BitBlt( hdcTemp, 0, 0, Width, Height, hdcBits, 0, 0, SRCCOPY );
	 /* don't need the first bitmap anymore */
	 SelectObject(hdcBits, hbmT);
	 DeleteObject(hbm);
	 hbm = NULL;

	 /* expand bitmap - horiz. and vert. */
	 for( i = 1; i < nXRept; i++ ) {
	    BitBlt( hdcTemp, i*Width, 0, Width, Height, hdcTemp, 0, 0, SRCCOPY );
	 }
	 for( i = 1; i < nYRept; i++ ) {
	    BitBlt( hdcTemp, 0, i*Height, nNewWidth, Height, hdcTemp, 0, 0, SRCCOPY );
	 }
	 /* get rid of temporary DC */
	 SelectObject(hdcTemp, hnewbmT);
	 DeleteDC(hdcTemp);
      } /* if */
  } /* if */


LBErrorh:
#ifndef PMODE
  GlobalUnlock(hbi);
#endif
  GlobalFree(hbi);
LBErrorfh:
   InternalReleaseDC(hdc);
  _lclose(fh);
LBError:
  /* if second (bigger) bitmap around, use it */
  if( hnewbm != NULL )
      return( hnewbm );
  else
      return(hbm);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetDeskWallpaper() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL SetDeskWallpaper(LPSTR lpfilename)
/* effects: Loads the bitmap from lpfilename and displays it on the screen. If
 * lpfilename is -1, we read the bitmap name from win.ini and display it to
 * the screen. 
 */
{
  BITMAP    bm;
  char	    szDesktop[20];
  char	    szKeyName[40];
  char      szBitmap[128];

HANDLE FAR PASCAL GDISelectPalette(HDC, HPALETTE,BOOL);

  /* Free the existing wallpaper (if any). */
  if (hbmWallpaper)
    {
      DeleteObject(hbmWallpaper);
      hbmWallpaper = NULL;
    }

  /* Free the existing wallpaper palette (if any) */
  if (hpalWallpaper)
    {
      DeleteObject(hpalWallpaper);
      hpalWallpaper = NULL;
    }

  LoadString(hInstanceWin, STR_DESKTOP, szDesktop, sizeof(szDesktop));
  if (!lpfilename || (DWORD)lpfilename == -1L)
    {
      LoadString(hInstanceWin, STR_DTBITMAP,szKeyName, sizeof(szKeyName));

      /* Get the "Wallpaper" string from WIN.INI's [Desktop] section. */
      if (!GetProfileString(szDesktop,
	    		    szKeyName,
			    szNull,
			    szBitmap, sizeof(szBitmap)))
          return(FALSE);
    }
  else
      lstrcpy(szBitmap, lpfilename);

  LoadString(hInstanceWin, STR_NONE, szKeyName, sizeof(szKeyName));
  if (lstrcmpi(szBitmap, szKeyName) == 0)
      /* No bitmap if NULL passed in or if (NONE) in win.ini entry. 
       */
      return(TRUE);

  LoadString(hInstanceWin, STR_TILEWALL, szKeyName, sizeof(szKeyName));
  wWallpaperStyle = GetProfileInt(szDesktop, szKeyName, DTF_TILE);

  LoadString(hInstanceWin, STR_DTSTYLE, szKeyName, sizeof(szKeyName));
  wWallpaperStyle |= (WORD)GetProfileInt(szDesktop, szKeyName, 0);

  /* Load the sucker. */
  if (!(hbmWallpaper = CI_LoadBitmap((LPSTR)szBitmap)))
    {
      wWallpaperStyle = 0;
      return(FALSE);
    }

  /* Get the bitmap origins from WIN.INI. */
  LoadString(hInstanceWin, STR_DTORIGINX, szKeyName, sizeof(szKeyName));
  ptDesktop.x = GetProfileInt(szDesktop, szKeyName, 0);

  LoadString(hInstanceWin, STR_DTORIGINY, szKeyName, sizeof(szKeyName));
  ptDesktop.y = GetProfileInt(szDesktop, szKeyName, 0);

  /* Are we centering the bitmap? */
  if (!(wWallpaperStyle & DTF_TILE))
    {
      GetObject(hbmWallpaper, sizeof(bm), (LPSTR)&bm);

      if (!ptDesktop.x)
	  ptDesktop.x = (rcScreen.right  - bm.bmWidth)	/ 2;
      if (!ptDesktop.y)
	  ptDesktop.y = (rcScreen.bottom - bm.bmHeight) / 2;
    }

  if (hpalWallpaper)
    {
      /* If we are using a palette, set the background wallpaper and select as
       * the foreground palette and then select as background palette so we
       * get a good match for initial colors. Use GDISelectPalette to force the
       * foreground palette.
       */
      HDC hdc;
      hdc = GetDC(hwndDesktop);
      GDISelectPalette(hdc, hpalWallpaper, FALSE);
      RealizePalette(hdc);
      ReleaseDC(hwndDesktop, hdc);

      /* Clean out the palettes from the hdc so get a new one. Now simply use
       * SelectPalette since we just want a background palette.
       */
      hdc = GetDC(hwndDesktop);
      SelectPalette(hdc, hpalWallpaper, TRUE);
      RealizePalette(hdc);
      ReleaseDC(hwndDesktop, hdc);
    }

  return(TRUE);
}


/*** FIX30: Move this stuff into another segment!!! ***/

/*--------------------------------------------------------------------------*/
/*									    */
/*  TileWallpaper() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL TileWallpaper(HDC	hdc,
                               HBITMAP  hbm,
                               int	xO,
                               int	yO)
{
  RECT	    rc;
  BITMAP    bm;
  HBITMAP   hbmT;
  int	    x, y;

  GetClipBox(hdc, &rc);
  GetObject(hbm, sizeof(BITMAP), (LPSTR)&bm);

  while (xO + bm.bmWidth < rc.left)
      xO += bm.bmWidth;

  while (yO + bm.bmHeight < rc.top)
      yO += bm.bmHeight;

  while (xO > rc.left)
      xO -= bm.bmWidth;

  while (yO > rc.top)
      yO -= bm.bmHeight;

  if (hbmT = SelectObject(hdcBits, hbm))
    {
      for (y = yO; y < rc.bottom; y += bm.bmHeight)
        {
          for (x = xO; x < rc.right; x += bm.bmWidth)
            {
              BitBlt(hdc,
                     x, y,
                     bm.bmWidth, bm.bmHeight,
                     hdcBits,
                     0, 0,
                     SRCCOPY );
            }
        }

      SelectObject(hdcBits, hbmT);
    }
  return hbmT != NULL;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CenterWallpaper() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL CenterWallpaper(HDC	 hdc,
                                 HBITMAP hbm,
                                 int	 x0, 
                                 int     y0)

{
  RECT	      rc;
  BITMAP      bm;
  BOOL	      f = TRUE;

  GetObject(hbm, sizeof(BITMAP), (LPSTR)&bm);
  rc.left   = x0;
  rc.right  = x0 + bm.bmWidth;
  rc.top    = y0;
  rc.bottom = y0 + bm.bmHeight;

  /* Save the DC. */
  SaveDC(hdc);

  /* Fake up a clipping rect to only use the centered bitmap. */
  IntersectClipRect(hdc, rc.left, rc.top, rc.right, rc.bottom);

  /* Use TileBitmap() to do the blt. */
  f = TileWallpaper(hdc, hbm, x0, y0);

  /* Restore the original DC. */
  RestoreDC(hdc, -1);
  
  /* Save the DC so that the clip rect is restored later */
  SaveDC(hdc);

  ExcludeClipRect(hdc, rc.left, rc.top, rc.right, rc.bottom);

  UnrealizeObject(sysClrObjects.hbrDesktop);
  GetClipBox(hdc, &rc);
  FillRect(hdc, &rc, sysClrObjects.hbrDesktop);

  RestoreDC(hdc, -1);

  return(f);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  PaintDesktop() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PaintDesktop(register HDC hdc)
{
  RECT	    rc;
  DWORD     dw;
  BOOL      f;
  HPALETTE  hpalT = NULL;

  HANDLE FAR PASCAL GDISelectPalette(HDC,HPALETTE,BOOL);
  BOOL   FAR PASCAL GDIRealizePalette(HDC);

  if (NULLREGION == GetClipBox(hdc, &rc))
      return(TRUE);

  dw = GetDCOrg(hdc);
  SetViewportOrg(hdc, -LOWORD(dw), -HIWORD(dw));
  SetBrushOrg(hdc, 0, 0);

  if (hpalWallpaper)
    {
      hpalT = SelectPalette(hdc,hpalWallpaper,FALSE);
      RealizePalette(hdc);
    }

  if (wWallpaperStyle & DTF_TILE)
      f = TileWallpaper(hdc, hbmWallpaper, ptDesktop.x, ptDesktop.y);
  else
      f = CenterWallpaper(hdc, hbmWallpaper, ptDesktop.x, ptDesktop.y);

  if (hpalWallpaper && hpalT)
    {
      SelectPalette(hdc, hpalT, FALSE);
      RealizePalette(hdc);
    }

  /* reset the viewport org */
  SetViewportOrg(hdc, 0, 0);

  return f;
}
