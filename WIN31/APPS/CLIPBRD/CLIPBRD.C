/****************************************************************************/
/*									    */
/*  CLIPBRD.C - 							    */
/*									    */
/*	Window Clipboard Viewer 					    */
/*									    */
/****************************************************************************/

#define WIN31
#include "clipbrd.h"
#include <shellapi.h>

extern int FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);

void NEAR PASCAL ShowString(HDC, WORD);

#define MAXBITSPERPIXEL     24
#define ifmtMax 	    (sizeof(rgfmt)/sizeof(WORD))

BOOL	fAnythingToRender = FALSE;
BOOL	fOwnerDisplay = FALSE;
BOOL	fDisplayFormatChanged = TRUE;

char	szAppName[] = "Clipboard";
char    szCaptionName[40];
char	szHelpFileName[20];

char  	szMemErr[100];

HWND	hwndNextViewer = NULL;
HWND	hwndMain;

HANDLE	hInst;
HANDLE	hAccel;
HANDLE	hfontSys;
HANDLE	hfontOem;

HBRUSH	hbrWhite;
HBRUSH	hbrBackground;

HMENU	hMainMenu;
HMENU	hDispMenu = NULL;

/* The scroll information for OWNER display is to be preserved, whenever
 * the display changes between OWNER and NON-OWNER; The following globals
 * are used to save and restore the scroll info.
 */
int	OwnVerMin, OwnVerMax, OwnHorMin, OwnHorMax;
int	OwnVerPos, OwnHorPos;

long	cyScrollLast = -1;		/* Y-offset of display start when maximally */
					/*   scrolled down; -1==invalid 	    */
long	cyScrollNow  = 0;		/* Y-offset of current display start	    */
					/*   (0=scrolled up all the way)	    */
int	cxScrollLast = -1;		/* Like cyScrollLast, but for horiz scroll  */
int	cxScrollNow  = 0;		/* Like cyScrollNow, but for horiz scroll   */

RECT	rcWindow;			/* Window in which to paint clipboard info  */

WORD	cyLine, cxChar, cxMaxCharWidth; /* Size of a standard text char 	    */
WORD	cxMargin, cyMargin;		/* White border size around clip data area  */
WORD	CurSelFormat = CBM_AUTO;

/* Defines priority order for show format */
WORD	rgfmt[] = {
		    CF_OWNERDISPLAY,
		    CF_DSPTEXT,
		    CF_DSPBITMAP,
		    CF_DSPMETAFILEPICT,
		    CF_TEXT,
		    CF_OEMTEXT,
		    CF_METAFILEPICT,
		    CF_BITMAP,
		    CF_DIB,
		    CF_PALETTE,
                    CF_RIFF,
                    CF_WAVE,
                    CF_PENDATA,
		    CF_SYLK,
		    CF_DIF,
		    CF_TIFF
		  };

/* variables for the new File Open,File SaveAs and Find Text dialogs */

OPENFILENAME OFN;
char szFileName [PATHMAX];
char szLastDir	[PATHMAX];
char szDefExt[] = "CLP";	      /* default filter spec. for above    */
char szFilterSpec [FILTERMAX];	      /* default filter spec. for above    */
char szAllFiles   [FILTERMAX];	      /* to include all files in a listing */
char szCustFilterSpec[FILTERMAX];     /* buffer for custom filters created */
int wHlpMsg;			      /* message used to invoke Help	   */
char szOpenCaption [CAPTIONMAX];      /* File open dialog caption text	   */
char szSaveCaption [CAPTIONMAX];      /* File Save as dialog caption text  */

/* MemErrorMessage is called when a failure occurs on either WinHelp or
 * ShellAbout.
 */
void FAR PASCAL MemErrorMessage()
{
	MessageBeep(0);
	MessageBox(hwndMain,szMemErr,NULL,MB_ICONHAND|MB_OK);
}

          
/*--------------------------------------------------------------------------*/
/*									    */
/*  MyOpenClipboard() -						    	    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL  FAR  PASCAL  MyOpenClipboard(HWND	hWnd)
{
  HDC	hDC;
  RECT  Rect;

  if(OpenClipboard(hWnd))
      return(TRUE);
  /* Some stupid app forgot to close the clipboard */
  hDC = GetDC(hWnd);
  GetClientRect(hWnd, (LPRECT)&Rect);
  FillRect(hDC, (LPRECT)&Rect, hbrBackground);
  ShowString(hDC, IDS_ALREADYOPEN);
  ReleaseDC(hWnd, hDC);
  return(FALSE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SetCharDimensions() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL SetCharDimensions(HWND	hWnd,HFONT	hFont)

{
  register HDC	hdc;
  TEXTMETRIC	tm;

  hdc = GetDC(hWnd);
  SelectObject(hdc, hFont);
  GetTextMetrics(hdc, (LPTEXTMETRIC)&tm);
  ReleaseDC(hWnd, hdc);

  cxChar = tm.tmAveCharWidth;
  cxMaxCharWidth = tm.tmMaxCharWidth;
  cyLine = tm.tmHeight + tm.tmExternalLeading;
  cxMargin = cxChar / 2;
  cyMargin = cyLine / 4;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ChangeCharDimensions() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ChangeCharDimensions(HWND	hwnd,WORD	wOldFormat,WORD	wNewFormat)

{
  /* Check if the font has changed. */
  if (wOldFormat == CF_OEMTEXT)
    {
      if (wNewFormat != CF_OEMTEXT)	  /* Select default system font sizes */
  	    SetCharDimensions(hwnd, hfontSys);
    }
  else if (wNewFormat == CF_OEMTEXT)    /* Select OEM font sizes */
	SetCharDimensions(hwnd, hfontOem);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RenderFormat() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Read the data from fh and SetClipboardData() with it. */

BOOL NEAR PASCAL RenderFormat(FORMATHEADER	*FormatHeader,register int	fh)

{
  HANDLE	    hBitmap;
  register HANDLE   hData;
  LPSTR 	    lpData;
  DWORD 	    MetaOffset;     /* special case hack for metafiles */
  BITMAP	    bitmap;
  HPALETTE	    hPalette;
  LPLOGPALETTE	    lpLogPalette;

  if (PRIVATE_FORMAT(FormatHeader->FormatID))
      FormatHeader->FormatID = RegisterClipboardFormat(FormatHeader->Name);

  /* Special case hack for metafiles to get hData referencing
   * the metafile bits, not the METAFILEPICT structure.
   */

  switch (FormatHeader->FormatID)
    {
      case CF_METAFILEPICT:
	  MetaOffset = sizeof(METAFILEPICT);
	  break;
      case CF_BITMAP:
	  MetaOffset = sizeof(BITMAP);
	  break;
      default:
	  MetaOffset = 0;
	  break;
    }


  if (!(hData = GlobalAlloc(GHND, FormatHeader->DataLen - MetaOffset)))
      return(FALSE);

  if (!(lpData = GlobalLock(hData)))
    {
      GlobalFree(hData);
      return(FALSE);
    }

  _llseek(fh, FormatHeader->DataOffset + MetaOffset, 0);
  if(!lread(fh, lpData, FormatHeader->DataLen - MetaOffset))
    {
      /* Error in reading the file */
      GlobalUnlock(hData);
      GlobalFree(hData);
      return(FALSE);
    }

  GlobalUnlock(hData);

  /* As when we write these we have to special case a few of
   * these guys.  This code and the write code should match in terms
   * of the sizes and positions of data blocks being written out.
   */

  switch (FormatHeader->FormatID)
    {
      case CF_METAFILEPICT:
	{
	  HANDLE	    hMF;
	  HANDLE	    hMFP;
	  LPMETAFILEPICT    lpMFP;

	  /* Create the METAFILE with the bits we read in. */

	  if (!(hMF = SetMetaFileBits(hData)))
	      return(FALSE);

	  /* Alloc a METAFILEPICT header. */

	  if (!(hMFP = GlobalAlloc(GHND, (DWORD)sizeof(METAFILEPICT))))
	      return(FALSE);

	  if (!(lpMFP = (LPMETAFILEPICT)GlobalLock(hMFP)))
	    {
	      GlobalFree(hMFP);
	      return(FALSE);
	    }

	  /* Reposition to the start of the METAFILEPICT header. */
	  _llseek(fh, FormatHeader->DataOffset, 0);

	  /* Read it in. */
	  _lread(fh, (LPSTR)lpMFP, sizeof(METAFILEPICT));

	  lpMFP->hMF = hMF;	    /* Update the METAFILE handle  */
	  GlobalUnlock(hMFP);	    /* Unlock the header	   */
	  hData = hMFP; 	    /* Stuff this in the clipboard */
	  break;
	}

      case CF_BITMAP:
	  /* Reposition to the start of the METAFILEPICT header. */
	  _llseek(fh, FormatHeader->DataOffset, 0);

	  /* Read it in. */
	  _lread(fh, (LPSTR)&bitmap, sizeof(BITMAP));

	  if (!(lpData = GlobalLock(hData)))
	    {
	      GlobalFree(hData);
	      return(FALSE);
	    }

	  bitmap.bmBits = lpData;

	  /* If this fails we should avoid doing the SetClipboardData()
	   * below with the hData check.
	   */

	  hBitmap = CreateBitmapIndirect(&bitmap);

	  GlobalUnlock(hData);
	  GlobalFree(hData);
	  hData = hBitmap;	    /* Stuff this in the clipboard */
	  break;

      case CF_PALETTE:
	  if (!(lpLogPalette = (LPLOGPALETTE)GlobalLock(hData)))
	    {
	      GlobalFree(hData);
	      return(FALSE);
	    }

	  /* Create a logical palette. */
	  if (!(hPalette = CreatePalette(lpLogPalette)))
	    {
	      GlobalUnlock(hData);
	      GlobalFree(hData);
	      return(FALSE);
	    }
	  GlobalUnlock(hData);
	  GlobalFree(hData);

	  hData = hPalette;	    /* Stuff this into clipboard */
	  break;
    }

  if (!hData)
      return(FALSE);

  SetClipboardData(FormatHeader->FormatID, hData);
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ClipbrdVScroll() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Scroll contents of window vertically, according to action code in wParam. */

void NEAR PASCAL ClipbrdVScroll(HWND	hwnd,WORD	wParam,WORD	wThumb)

{
  int		cyWindow;
  long  	dyScroll;
  long      cyScrollT;
  long		dyScrollAbs;
  long		cyPartialChar;

  /* Ensure that all the bits are valid first, before scrolling them */
  UpdateWindow(hwnd);

  cyScrollT = cyScrollNow;
  cyWindow = rcWindow.bottom - rcWindow.top;

  /* Compute scroll results as an effect on cyScrollNow */
  switch (wParam)
    {
      case SB_LINEUP:
	  cyScrollT -= cyLine;
	  break;

      case SB_LINEDOWN:
	  cyScrollT += cyLine;
	  break;

      case SB_THUMBPOSITION:
	  cyScrollT = (LONG)(((LONG)wThumb * (LONG)cyScrollLast) / VPOSLAST);
	  break;

      case SB_PAGEUP:
      case SB_PAGEDOWN:
	{
	  int	cyPageScroll;

	  cyPageScroll = cyWindow - cyLine;

	  if (cyPageScroll < cyLine)
	      cyPageScroll = cyLine;

	  cyScrollT += (wParam == SB_PAGEUP) ? -cyPageScroll : cyPageScroll;
	  break;
	}

      default:
	  return;
    }

  if ((cyScrollT < 0) || (cyScrollLast <= 0))
      cyScrollT = 0;
  else if (cyScrollT > cyScrollLast)
      cyScrollT = cyScrollLast;
  else if (cyPartialChar = cyScrollT % cyLine)
    {
      /* Round to the nearest character increment. */
      if (cyPartialChar > (cyLine >> 1))
	  cyScrollT += cyLine;
      cyScrollT -= cyPartialChar;
    }

  dyScroll = cyScrollNow - cyScrollT;
  if (dyScroll > 0)
      dyScrollAbs = dyScroll;
  else if (dyScroll < 0)
      dyScrollAbs = -dyScroll;
  else
      return;			    /* Scrolling has no effect here. */

  cyScrollNow = cyScrollT;

  if (dyScrollAbs >= rcWindow.bottom - rcWindow.top)
      /* ScrollWindow does not handle this case */
      InvalidateRect(hwnd, (LPRECT)&rcWindow, TRUE);
  else
      ScrollWindow(hwnd, 0, (int)dyScroll, &rcWindow, &rcWindow);

  UpdateWindow(hwnd);

  SetScrollPos(hwnd,
	       SB_VERT,
	       (cyScrollLast <= 0) ? 0 : (int)((cyScrollT * (DWORD)VPOSLAST) / cyScrollLast),
	       TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ClipbrdHScroll() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Scroll contents of window horizontally, according to op code in wParam. */

void NEAR PASCAL ClipbrdHScroll(HWND	hwnd,WORD	wParam,WORD	wThumb)

{
  int		cxWindow;
  register int	dxScroll;
  register int	cxScrollT;
  int		dxScrollAbs;
  int		cxPartialChar;

  cxScrollT = cxScrollNow;
  cxWindow = rcWindow.right - rcWindow.left;

  /* Compute scroll results as an effect on cxScrollNow */
  switch (wParam)
    {
      case SB_LINEUP:
	  cxScrollT -= cxChar;
	  break;

      case SB_LINEDOWN:
	  cxScrollT += cxChar;
	  break;

      case SB_THUMBPOSITION:
	  cxScrollT = (int)(((LONG)wThumb * (LONG)cxScrollLast) / HPOSLAST);
	  break;

      case SB_PAGEUP:
      case SB_PAGEDOWN:
	{
	  int	cxPageScroll;

	  cxPageScroll = cxWindow - cxChar;
	  if (cxPageScroll < cxChar)
	      cxPageScroll = cxChar;

	  cxScrollT += (wParam == SB_PAGEUP) ? -cxPageScroll : cxPageScroll;
	  break;
	}

      default:
	  return;
    }

  if ((cxScrollT < 0) || (cxScrollLast <= 0))
      cxScrollT = 0;
  else if (cxScrollT > cxScrollLast)
      cxScrollT = cxScrollLast;
  else if (cxPartialChar = cxScrollT % cxChar)
    { /* Round to the nearest character increment */
      if (cxPartialChar > (cxChar >> 1))
	  cxScrollT += cxChar;
      cxScrollT -= cxPartialChar;
    }

  /* Now we have a good cxScrollT value */

  dxScroll = cxScrollNow - cxScrollT;
  if (dxScroll > 0)
      dxScrollAbs = dxScroll;
  else if (dxScroll < 0)
      dxScrollAbs = -dxScroll;
  else
      return;			    /* Scrolling has no effect here. */

  cxScrollNow = cxScrollT;

  if (dxScrollAbs >= rcWindow.right - rcWindow.left)
      /* ScrollWindow does not handle this case */
      InvalidateRect( hwnd, (LPRECT) & rcWindow, TRUE );
  else
      ScrollWindow(hwnd, dxScroll, 0, (LPRECT)&rcWindow, (LPRECT)&rcWindow);

  UpdateWindow(hwnd);

  SetScrollPos(hwnd,
	       SB_HORZ,
	       (cxScrollLast <= 0) ? 0 : (int)(((DWORD)cxScrollT * (DWORD)HPOSLAST) / (DWORD)cxScrollLast),
	       TRUE );
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DibPaletteSize() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL DibPaletteSize(LPBITMAPINFOHEADER  lpbi)

{
  register int	bits;

  /* With the new format headers, the size of the palette is in biClrUsed
   * else is dependent on bits per pixel.
   */
  if (lpbi->biSize != sizeof(BITMAPCOREHEADER))
    {
      if (lpbi->biClrUsed != 0)
	  return((WORD)lpbi->biClrUsed * sizeof(RGBQUAD));

      bits = lpbi->biBitCount;
      return((bits == 24) ? 0 : (1 << bits) * sizeof(RGBQUAD));
    }
  else
    {
      bits = ((LPBITMAPCOREHEADER)lpbi)->bcBitCount;
      return((bits == 24) ? 0 : (1 << bits) * sizeof(RGBTRIPLE));
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DibGetInfo() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL DibGetInfo(HANDLE	    hdib,LPBITMAP    pbm)

{
  LPBITMAPINFOHEADER lpbi;

  lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);

  if (lpbi->biSize != sizeof(BITMAPCOREHEADER))
    {
      pbm->bmWidth  = (int)lpbi->biWidth;
      pbm->bmHeight = (int)lpbi->biHeight;
    }
  else
    {
      pbm->bmWidth  = (int)((LPBITMAPCOREHEADER)lpbi)->bcWidth;
      pbm->bmHeight = (int)((LPBITMAPCOREHEADER)lpbi)->bcHeight;
    }

  GlobalUnlock(hdib);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawDib() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL DrawDib(HDC	hdc,int	x0,int	y0,HANDLE	hdib)

{
  BITMAP		bm;
  LPSTR 		lpBits;
  LPBITMAPINFOHEADER	lpbi;

  if (!hdib)
      return(FALSE);

  lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);

  if (!lpbi)
      return(FALSE);

  DibGetInfo(hdib, (LPBITMAP)&bm);

  lpBits = (LPSTR)lpbi + (WORD)lpbi->biSize + DibPaletteSize(lpbi);

  SetDIBitsToDevice(hdc,
		    x0, y0, bm.bmWidth, bm.bmHeight,
		    0, 0,
		    0, bm.bmHeight,
		    lpBits, (LPBITMAPINFO)lpbi,
		    DIB_RGB_COLORS);

  GlobalUnlock(hdib);
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FShowDIBitmap() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL FShowDIBitmap(register HDC	hdc,PRECT prc,
            HANDLE hdib /* Bitmap in DIB format */,int cxScroll,int	cyScroll)

{
  BITMAP    bm;

  DibGetInfo(hdib, (LPBITMAP)&bm);

  if (cyScrollLast == -1)
    {
      /* Compute last scroll offset into bitmap */
      cyScrollLast = bm.bmHeight - (rcWindow.bottom - rcWindow.top);
      if (cyScrollLast < 0)
	  cyScrollLast = 0;
    }

  if (cxScrollLast == -1)
    {
      /* Compute last scroll offset into bitmap */
      cxScrollLast = bm.bmWidth - (rcWindow.right - rcWindow.left);
      if (cxScrollLast < 0)
	  cxScrollLast = 0;
    }

  SaveDC(hdc);
  IntersectClipRect(hdc, prc->left, prc->top, prc->right, prc->bottom);
  SetViewportOrg(hdc,prc->left - cxScroll, prc->top - cyScroll);
  DrawDib(hdc, 0, 0, hdib);
  RestoreDC(hdc, -1);
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FShowBitmap() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL FShowBitmap(HDC hdc,register PRECT prc,
                    HBITMAP hbm,int cxScroll,int cyScroll)
{
  register HDC	hMemDC;
  BITMAP	bitmap;
  int		cxBlt, cyBlt;
  int		cxRect, cyRect;

  if ((hMemDC = CreateCompatibleDC(hdc)) == NULL)
      return(FALSE);

  SelectObject(hMemDC, (HBITMAP)hbm);
  GetObject((HBITMAP)hbm, sizeof(BITMAP), (LPSTR)&bitmap);

  if (cyScrollLast == -1)
    {
      /* Compute last scroll offset into bitmap */
      cyScrollLast = bitmap.bmHeight - (rcWindow.bottom - rcWindow.top);
      if (cyScrollLast < 0)
	  cyScrollLast = 0;
    }

  if (cxScrollLast == -1)
    {
      /* Compute last scroll offset into bitmap */
      cxScrollLast = bitmap.bmWidth - (rcWindow.right - rcWindow.left);
      if (cxScrollLast < 0)
	  cxScrollLast = 0;
    }

  cxRect = prc->right - prc->left;
  cyRect = prc->bottom - prc->top;

/* Bug #10656:  Subtract 1 so we won't fall off the end of the bitmap
 *              (the bitmap is zero based).
 *   11 January 1992            Clark R. Cyr
 */
  cxBlt = min(cxRect, bitmap.bmWidth - cxScroll);
  cyBlt = min(cyRect, bitmap.bmHeight - cyScroll);

/* Bug #14131:  Instead of subtracting 1 from the amount to blt, subtract 1
 *              from the offset to blt from, thus allowing for a full picture
 *              when no scrolling is needed.
 *   06 February 1992           Clark R. Cyr
 */
  if ((cxBlt != cxRect) && (cxScroll > 0))
      cxScroll--;
  if ((cyBlt != cyRect) && (cyScroll > 0))
      cyScroll--;

  BitBlt(hdc, prc->left, prc->top,
	 cxBlt, cyBlt,
	 hMemDC,
	 cxScroll, cyScroll,	 /* X,Y offset into source DC */
	 SRCCOPY);

  DeleteDC(hMemDC);
  return(TRUE);
}

#define DXPAL  (cyLine)
#define DYPAL  (cyLine)

/*--------------------------------------------------------------------------*/
/*									    */
/*  FShowPalette() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL FShowPalette(register HDC	hdc,register PRECT	prc,
                    HPALETTE hpal,int cxScroll,int cyScroll)

{
  int	  n;
  int	  x, y;
  int	  nx, ny;
  int	  nNumEntries;
  RECT	  rc;
  HBRUSH  hbr;

  if (!hpal)
      return(FALSE);

  GetObject(hpal, sizeof(int), (LPSTR)&nNumEntries);

  nx = (rcWindow.right - rcWindow.left) / DXPAL;

  if (nx == 0)
      nx = 1;

  ny = (nNumEntries + nx - 1) / nx;

  if (cyScrollLast == -1)
    {
      /* Compute last scroll offset into bitmap */
      cyScrollLast = ny * DYPAL - (rcWindow.bottom - rcWindow.top);
      if (cyScrollLast < 0)
	  cyScrollLast = 0;
    }

  if (cxScrollLast == -1)
    {
      /* Compute last scroll offset into bitmap */
      cxScrollLast = 0;
      if (cxScrollLast < 0)
	  cxScrollLast = 0;
    }

  SaveDC(hdc);
  IntersectClipRect(hdc, prc->left, prc->top, prc->right, prc->bottom);
  SetViewportOrg(hdc, prc->left - cxScroll, prc->top - cyScroll);

  SelectPalette(hdc, hpal, FALSE);
  RealizePalette(hdc);

  x = 0;
  y = -DYPAL;

  for (n=0; n < nNumEntries; n++, x += DXPAL)
    {
      if (n % nx == 0)
	{
	  x = 0;
	  y += DYPAL;
	}

      rc.left	= x;
      rc.top	= y;
      rc.right	= x + DXPAL;
      rc.bottom = y + DYPAL;

      if (RectVisible(hdc,&rc))
	{
	  InflateRect(&rc, -1, -1);
	  FrameRect(hdc, &rc, GetStockObject(BLACK_BRUSH));
	  InflateRect(&rc, -1, -1);
	  hbr = CreateSolidBrush(PALETTEINDEX(n));
	  FillRect(hdc, &rc, hbr);
	  DeleteObject(hbr);
	}
    }
  RestoreDC(hdc, -1);
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PxlConvert() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Return the # of pixels spanned by 'val', a measurement in coordinates
 * appropriate to mapping mode mm.  'pxlDeviceRes' gives the resolution
 * of the device in pixels, along the axis of 'val'. 'milDeviceRes' gives
 * the same resolution measurement, but in millimeters.
 */

int NEAR PASCAL PxlConvert(int mm, int val,int pxlDeviceRes,int milDeviceRes)
{
  register WORD wMult = 1;
  register WORD wDiv = 1;
  DWORD 	ulPxl;
  DWORD 	ulDenom;
  /* Should be a constant!  This works around a compiler bug as of 07/14/85. */
  DWORD 	ulMaxInt = 0x7FFF;

  if (milDeviceRes == 0)
    {
      /* to make sure we don't get divide-by-0 */
      return(0);
    }

  switch (mm)
    {
      case MM_LOMETRIC:
	  wDiv = 10;
	  break;

      case MM_HIMETRIC:
	  wDiv = 100;
	  break;

      case MM_TWIPS:
	  wMult = 254;
	  wDiv = 14400;
	  break;

      case MM_LOENGLISH:
	  wMult = 2540;
	  wDiv = 10000;
	  break;

      case MM_HIENGLISH:
	  wMult = 254;
	  wDiv = 10000;
	  break;

      case MM_TEXT:
	  return(val);

      case MM_ISOTROPIC:
      case MM_ANISOTROPIC:
	      /* These picture types have no original size */
      default:
	      return(0);
    }

  /* Add denominator - 1 to numerator, to avoid roundoff */

  ulDenom = (DWORD)wDiv * (DWORD)milDeviceRes;
  ulPxl = (((DWORD)((DWORD)wMult * (DWORD)val * (DWORD)pxlDeviceRes)) + ulDenom - 1) / ulDenom;

  return((ulPxl > ulMaxInt) ? 0 : (int)ulPxl);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FShowMetaFilePict() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Display a metafile in the specified rectangle. */

BOOL NEAR PASCAL FShowMetaFilePict(register HDC	hdc,register PRECT	prc,
                    HANDLE hmfp,int	cxScroll,int cyScroll)
{
  int		    level;
  int		    cxRect;
  int		    cyRect;
  int		    cxBitmap;
  int		    cyBitmap;
  int		    f = FALSE;
  LPMETAFILEPICT    lpmfp;

  cxRect = prc->right - prc->left;
  cyRect = prc->bottom - prc->top;

  if ((lpmfp = (LPMETAFILEPICT)GlobalLock( hmfp )) != NULL)
    {
      METAFILEPICT mfp;

      mfp = *lpmfp;
      GlobalUnlock( hmfp );

      if ((level = SaveDC( hdc )) != 0)
	{
	  /* Compute size of picture to be displayed */
	  switch (mfp.mm)
	    {
	      case MM_ISOTROPIC:
	      case MM_ANISOTROPIC:
		  /* Not scrollable.  Resize these into the given rect. */
		  cyScrollLast = 0;
		  cxScrollLast = 0;
		  cxBitmap = rcWindow.right - rcWindow.left;
		  cyBitmap = rcWindow.bottom - rcWindow.top;
		  break;

	      default:
		  cxBitmap = PxlConvert(mfp.mm, mfp.xExt, GetDeviceCaps(hdc, HORZRES), GetDeviceCaps(hdc, HORZSIZE));
		  cyBitmap = PxlConvert(mfp.mm, mfp.yExt, GetDeviceCaps(hdc, VERTRES), GetDeviceCaps(hdc, VERTSIZE));
		  if (!cxBitmap || !cyBitmap)
		      goto NoDisplay;

		  if (cxScrollLast == -1)
		    {
		      cxScrollLast = cxBitmap - (rcWindow.right - rcWindow.left);
		      if (cxScrollLast < 0)
			  cxScrollLast = 0;
		    }

		  if (cyScrollLast == -1)
		    {
		      cyScrollLast = cyBitmap - (rcWindow.bottom - rcWindow.top);
		      if (cyScrollLast < 0)
			  cyScrollLast = 0;
		    }
		  break;
	    }

	  /* We make the "viewport" to be an area the same size as the
	   * clipboard object, and set the origin and clip region so as
	   * to show the area we want. Note that the viewport may well be
	   * bigger than the window.
	   */
	  IntersectClipRect(hdc, prc->left, prc->top, prc->right, prc->bottom);
	  SetMapMode(hdc, mfp.mm);

	  SetViewportOrg(hdc, prc->left - cxScroll, prc->top - cyScroll);
	  switch (mfp.mm)
	    {
	      case MM_ISOTROPIC:
		  if (mfp.xExt && mfp.yExt)
		    {
		      /* So we get the correct shape rectangle when
		       * SetViewportExt gets called.
		       */
		      SetWindowExt(hdc, mfp.xExt, mfp.yExt);
		    }
		  /* FALL THRU */

	      case MM_ANISOTROPIC:
		  SetViewportExt(hdc, cxBitmap, cyBitmap);
		  break;
	    }

	  /* Since we may have scrolled, force brushes to align */
	  SetBrushOrg(hdc, cxScroll - prc->left, cyScroll - prc->top);
	  f = PlayMetaFile(hdc, mfp.hMF);
NoDisplay:
	  RestoreDC(hdc, level);
	}
    }
  return(f);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ShowString() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Blank rcWindow and show the string on the top line of the client area. */

void NEAR PASCAL ShowString(HDC	hdc,WORD id)

{
  char	szBuffer[BUFFERLEN];

  /* Cancel any scrolling effects. */
  cyScrollNow = 0;
  cxScrollNow = 0;

  LoadString(hInst, id, szBuffer, BUFFERLEN);
  FillRect(hdc, &rcWindow, hbrBackground);
  DrawText(hdc, szBuffer, -1, &rcWindow, DT_CENTER | DT_SINGLELINE | DT_TOP);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CchLine() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Determine the # of characters in one display line's worth of lpch.
 *
 * Return the following:
 *	 HI WORD:    # of chars to display (excludes CR, LF; will not
 *		     exceed cchLine)
 *	 LO WORD:    offset of start of next line in lpch; If the current line
 *		     is NULL terminated, this contains offset to the NULL char;
 *	 In RgchBuf: characters to display
 *
 *   Expands Tabs
 *
 *   Accepts any of the following as valid end-of-line terminators:
 *	 CR, LF, CR-LF, LF-CR, NULL
 *   Callers may test for having reached NULL by (lpch[LOWORD] == '\0')
 */

LONG NEAR PASCAL CchLine(HDC hDC, char rgchBuf[],
                    char huge *lpch,int cchLine,WORD wWidth)

{
  char		ch;
  char		*pch = rgchBuf;
  register int	cchIn = 0;
  register int	cchOut = 0;
  int		iMinNoOfChars;
  WORD		wTextWidth = 0;

  iMinNoOfChars = wWidth / cxMaxCharWidth;

  while (cchOut < cchLine)
    {
      switch (ch = *(lpch + (DWORD)cchIn++))
	{
	  case '\0':
	      /* cchIn is already incremented; So, it is pointing to
	       * a character beyond the NULL; So, decrement it.
	       */
	      cchIn--;
	      goto DoubleBreak;

	  case '\015':	/* CR */
	  case '\012':	/* LF */
	      if ((lpch[cchIn] == '\015') || (lpch[cchIn] == '\012'))
		  cchIn++;
	      goto DoubleBreak;

	  case '\011':	/* TAB */
	    {
	      int   cchT = 8 - (cchOut % 8);

	      /* Check if the width has exceeded or the total
	       * number of characters has exceeded
	       */
	      if (((wTextWidth + cchT * cxChar) > wWidth) || ((cchOut+cchT) >= cchLine))
		  /* Tab causes wrap to next line */
		  goto DoubleBreak;

	      while (cchT--)
		  rgchBuf[cchOut++] = ' ';
	      break;
	    }

	  default:
	      rgchBuf[cchOut++] = ch;
#ifdef DBCS
              if( IsDBCSLeadByte(ch) )
	          rgchBuf[cchOut++] = *(lpch + (DWORD)cchIn++);
#endif
	      break;
	}

      /* Check if the width has been exceeded. */
      if (cchOut >= iMinNoOfChars)
	{
	  wTextWidth = LOWORD(GetTextExtent(hDC, rgchBuf, cchOut));
	  if (wTextWidth == wWidth)
	      break;
	  else if(wTextWidth > wWidth)
	      {
#ifdef DBCS
                if( IsDBCSLeadByte(ch) ){
                    cchOut--;
                    cchIn--;
                }
#endif
		cchOut--;
		cchIn--;
		break;
	      }

	  iMinNoOfChars += (wWidth - wTextWidth) / cxMaxCharWidth;
	}
    }
DoubleBreak:
  return(MAKELONG(cchIn, cchOut));
}

#define cchLineMax  200

/*--------------------------------------------------------------------------*/
/*									    */
/*  ShowText() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ShowText(register HDC	hdc,PRECT prc,HANDLE h,int cyScroll)

{
  char huge *lpch;
  int	    yT;
  int	    cLine;
  int	    cLineAllText = 0;
  RECT	    rc;
  WORD	    yLine;
  WORD	    iLineFirstShow;
  WORD	    wLen;
  WORD	    wWidth;
  char	    rgch[cchLineMax];

  rc = *prc;

  /* Expand repaint rectangle as necessary to hold an exact number of
   * lines and start on an even line boundary. This is because we may
   * get arbitrarily weird repaint rectangles when popups are moved.
   * Scrolling repaint areas should require no adjustment.,
   */
  rc.top -= (rc.top - rcWindow.top) % cyLine;

  if ((yT = (rc.bottom - rc.top) % cyLine) != 0)
      if ((rc.bottom += cyLine - yT) > rcWindow.bottom)
	  rc.bottom -= cyLine;

  if (rc.bottom <= rc.top)
      return;

  if (((wWidth = (rcWindow.right - rcWindow.left)) <= 0) ||
      ((cLine = (rc.bottom - rc.top) / cyLine) <= 0)	 ||
      ((lpch = (LPSTR)GlobalLock(h)) == NULL))
      {
	/* Bad Rectangle or Bad Text Handle */
	ShowString(hdc, IDS_ERROR);
	return;
      }

  /* Advance lpch to point at the text for the first line to show. */
  iLineFirstShow = cyScroll / cyLine;

  /* Advance lpch to point at text for that line. */
  while ((*lpch) && (iLineFirstShow--))
    {
      lpch += LOWORD(CchLine(hdc, rgch, lpch, cchLineMax, wWidth));
      cLineAllText++;
    }

  /* Display string, line by line */
  yLine = rc.top;
  while (cLine--)
    {
      LONG lT;

      lT = CchLine(hdc, rgch, lpch, cchLineMax, wWidth);
      wLen = LOWORD(lT);
      TextOut(hdc, rc.left, yLine, (LPSTR) rgch, HIWORD(lT));
      lpch += wLen;
      yLine += cyLine;
      cLineAllText++;
      if (*lpch == 0)
	  break;
    }

  if (cxScrollLast == -1)
      /* We don't use horiz scroll for text */
      cxScrollLast = 0;

  if (cyScrollLast == -1)
    {
      int   cLineInRcWindow;

      /* Validate y-size of text in clipboard. */
      /* Adjust rcWindow dimensions for text display */
      cLineInRcWindow = (rcWindow.bottom - rcWindow.top) / cyLine;

      while (TRUE)
	{
	  lpch += LOWORD(CchLine(hdc, rgch, lpch, cchLineMax, wWidth));
	  cLineAllText++;
	  if (*lpch == 0)
	      break;
	}

      cyScrollLast = (cLineAllText - cLineInRcWindow) * cyLine;
      if (cyScrollLast < 0)
	  cyScrollLast = 0;

      /* Restrict rcWindow so that it holds an exact # of text lines */
      rcWindow.bottom = rcWindow.top + (cLineInRcWindow * cyLine);
    }
  GlobalUnlock(h);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SendOwnerMessage() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL SendOwnerMessage(int	message,WORD	wParam,LONG	lParam)

{
  register HWND hwndOwner;

  /* Send a message to the clipboard owner, if there is one */
  hwndOwner = GetClipboardOwner();

  if (hwndOwner != NULL)
      SendMessage(hwndOwner, message, wParam, lParam);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SendOwnerSizeMessage() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Send WM_SIZECLIPBOARD message to clipboard owner.
 *    wParam is a handle to the clipboard window
 *    LOWORD(lParam) is a handle to the passed rect
 */

void NEAR PASCAL SendOwnerSizeMessage(HWND hwnd,int   left, int top,
					    int right, int bottom)
{
  register HANDLE   hrc;
  LPRECT	    lprc;

  if ((hrc = GlobalAlloc(GMEM_MOVEABLE | GMEM_LOWER, (LONG)sizeof(RECT))) != NULL )
    {
      if ((lprc = (LPRECT)GlobalLock(hrc)) != NULL )
	{
	  lprc->top = top;
	  lprc->bottom = bottom;
	  lprc->left = left;
	  lprc->right = right;
	  GlobalUnlock(hrc);
	  SendOwnerMessage(WM_SIZECLIPBOARD, (WORD)hwnd, (LONG)hrc);
	}
      GlobalFree(hrc);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetBestFormat() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This routine decides which one of the existing formats is to be
 *   displayed in the viewer.
 */

WORD NEAR PASCAL GetBestFormat(WORD  wFormat)

{
  register WORD cFmt;
  register WORD *pfmt;

  if (wFormat == CBM_AUTO)
    {
      for (cFmt=ifmtMax, pfmt=&rgfmt[0]; cFmt--; pfmt++)
	{
	  if (IsClipboardFormatAvailable(*pfmt))
	      return(*pfmt);
	}
      return(0);			    /* Just in case... */
    }
  return(wFormat);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ClearClipboard() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This is called to clear the clipboard.  If the clipboard is not
 *	empty the user is asked if it should be cleared.
 */

BOOL NEAR PASCAL ClearClipboard(register HWND	hwnd)

{
  register int	RetVal;
  char		szBuffer[SMALLBUFFERLEN];
  char		szLocBuffer[BUFFERLEN];

  if (CountClipboardFormats() <= 0)
      return(TRUE);

  /* Get the confirmation from the user. */
  LoadString(hInst, IDS_CLEARTITLE, szBuffer, SMALLBUFFERLEN);
  LoadString(hInst, IDS_CONFIRMCLEAR, szLocBuffer, BUFFERLEN);
  if (MessageBox(hwnd, szLocBuffer, szBuffer, MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
    {
      if (RetVal = OpenClipboard(hwnd))
	{
	  RetVal &= EmptyClipboard();
	  RetVal &= CloseClipboard();
	}

      if (!RetVal)
	{
	  LoadString(hInst, IDS_ERROR, szBuffer, SMALLBUFFERLEN);
	  LoadString(hInst, IDS_CLEAR, szLocBuffer, BUFFERLEN);
	  MessageBox(hwnd, szLocBuffer, szBuffer, MB_OK | MB_SYSTEMMODAL | MB_ICONHAND);
	}

      InvalidateRect(hwnd, NULL, TRUE);

      return(TRUE);
    }
  return(FALSE);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  GetClipboardName() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL GetClipboardName(register int fmt,LPSTR szName,
                                        register int iSize)

{
  LPSTR   lprgch;
  HANDLE  hrgch;

  *szName = NULL;

  /* Get global memory that everyone can get to */
  if ((hrgch = GlobalAlloc(GMEM_MOVEABLE | GMEM_LOWER, (LONG)(iSize + 1))) == NULL)
      return;

  if (!(lprgch = (LPSTR)GlobalLock(hrgch)))
      goto ExitPoint;

  switch (fmt)
    {
      case CF_RIFF:
      case CF_WAVE:
      case CF_PENDATA:
      case CF_SYLK:
      case CF_DIF:
      case CF_TIFF:
      case CF_TEXT:
      case CF_BITMAP:
      case CF_METAFILEPICT:
      case CF_OEMTEXT:
      case CF_DIB:
      case CF_PALETTE:
      case CF_DSPTEXT:
      case CF_DSPBITMAP:
      case CF_DSPMETAFILEPICT:
	  LoadString(hInst, fmt, lprgch, iSize);
	  break;

      case CF_OWNERDISPLAY:	      /* Clipbrd owner app supplies name */
	  *lprgch = NULL;
	  SendOwnerMessage(WM_ASKCBFORMATNAME, iSize, (LONG)(LPSTR)lprgch);

	  if (!*lprgch)
	      LoadString(hInst, fmt, lprgch, iSize);
	  break;

      default:
	  GetClipboardFormatName(fmt, lprgch, iSize);
	  break;
    }

  lstrcpy(szName, lprgch);

  GlobalUnlock(hrgch);
ExitPoint:
  GlobalFree(hrgch);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawFormat() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL DrawFormat(register HDC hdc, PRECT prc, 
                            int cxScroll,int cyScroll,WORD BestFormat)
{
  register HANDLE   h;
  HFONT 	    hFont;
  int		    fOK = TRUE;
  WORD              wFormat = NULL;

  /* If "Auto" is chosen and only data in unrecognised formats is
   * available, then display "Can't display data in this format".
   */
  if ((BestFormat == NULL) && CountClipboardFormats())
    {
      if ((wFormat = RegisterClipboardFormat("FileName")) &&
	                IsClipboardFormatAvailable(wFormat))
        {
          BestFormat = CF_OEMTEXT;
        }
      else
        {
          ShowString(hdc, IDS_CANTDISPLAY);
          return;
        }
    }

  if ((h = GetClipboardData(wFormat ? wFormat : BestFormat)) != NULL)
    {
      switch (BestFormat)
	{
	  case CF_DSPTEXT:
	  case CF_TEXT:
		  ShowText(hdc, prc, h, cyScroll);
		  break;

	  case CF_OEMTEXT:
		  hFont = SelectObject(hdc, hfontOem);
		  ShowText(hdc, prc, h, cyScroll);
		  SelectObject(hdc, hFont);
		  break;

	  case CF_DSPBITMAP:
	  case CF_BITMAP:
		  fOK = FShowBitmap(hdc, prc, h, cxScroll, cyScroll);
		  break;

	  case CF_DIB:
		  fOK = FShowDIBitmap(hdc, prc, h, cxScroll, cyScroll);
		  break;

	  case CF_PALETTE:
		  fOK = FShowPalette(hdc, prc, h, cxScroll, cyScroll);
		  break;

          case CF_WAVE:
          case CF_RIFF:
          case CF_PENDATA:
	  case CF_DIF:
	  case CF_SYLK:
	  case CF_TIFF:
		  ShowString(hdc, IDS_BINARY);
		  break;

	  case CF_DSPMETAFILEPICT:
	  case CF_METAFILEPICT:
		  fOK = FShowMetaFilePict(hdc, prc, h, cxScroll, cyScroll);
		  break;
	}
    }

  /* Check if the Data was not rendered by the application */
  if ((h == NULL) && CountClipboardFormats())
      ShowString(hdc, IDS_NOTRENDERED);
  else
    {
      /* If we are unable to display the data, display "<Error>" */
      if (!fOK)
	  ShowString(hdc, IDS_ERROR);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawStuff() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Paint portion of current clipboard contents given by PAINT struct
 *
 * NOTE: If the paintstruct rectangle includes any part of the header, the
 *	 whole header is redrawn.
 */

void NEAR PASCAL DrawStuff(HWND	hwnd,register PAINTSTRUCT *pps)

{
  register HDC	hdc;
  RECT		rcPaint;
  RECT		rcClient;
  WORD		BestFormat;

  hdc = pps->hdc;

  if (pps->fErase)
      FillRect(hdc, (LPRECT)&pps->rcPaint, hbrBackground);

  GetClientRect(hwnd, (LPRECT)&rcClient);

  BestFormat = GetBestFormat(CurSelFormat);

  fOwnerDisplay = (BestFormat == CF_OWNERDISPLAY);

  /* If the display format has changed, Set rcWindow,
   * the display area for clip info.
   */

  if (fDisplayFormatChanged)
    {
      CopyRect((LPRECT)&rcWindow, (LPRECT)&rcClient);

      /* We have changed the size of the clipboard. Tell the owner,
       * if fOwnerDisplay is active.
       */

      if (fOwnerDisplay)
	  SendOwnerSizeMessage(hwnd, rcWindow.left, rcWindow.top, rcWindow.right, rcWindow.bottom);
      else
	  /* Give the window a small margin, for looks */
	  InflateRect(&rcWindow, -cxMargin, -cyMargin);

      fDisplayFormatChanged = FALSE;
    }

  if (fOwnerDisplay)
    {
      /* Clipboard Owner handles display */
      HANDLE hps;

      hps = GlobalAlloc(GMEM_MOVEABLE | GMEM_LOWER, (LONG)sizeof(PAINTSTRUCT));

      if (hps != NULL)
	{
	  LPPAINTSTRUCT lppsT;

	  if ((lppsT = (LPPAINTSTRUCT)GlobalLock(hps)) != NULL)
	    {
	      *lppsT = *pps;
	      IntersectRect(&lppsT->rcPaint, &pps->rcPaint, &rcWindow);
	      GlobalUnlock(hps);
	      SendOwnerMessage(WM_PAINTCLIPBOARD, (WORD)hwnd, (LONG)hps);
	      GlobalFree(hps);
	    }
	}

    }
  else
    {
      /* We handle display */
      /* Redraw the portion of the paint rectangle that is in the clipbrd rect */
      IntersectRect(&rcPaint, &pps->rcPaint, &rcWindow);

      rcPaint.left = rcWindow.left;   /* Always draw from left edge of window */

      if ((rcPaint.bottom > rcPaint.top) && (rcPaint.right > rcPaint.left))
	  DrawFormat(hdc,
		     &rcPaint,
		     (int)(cxScrollNow + rcPaint.left - rcWindow.left),
		     (int)(cyScrollNow + rcPaint.top - rcWindow.top),
		     BestFormat);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  UpdateCBMenu() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This routine is called once during initialisation and everytime
 * the contents of the clipboard change. This updates the entries
 * in the "Display" popup menu and the "grey" and "checked" status
 * based on the data formats available in the clipboard.
 */

void NEAR PASCAL UpdateCBMenu(HWND	hwnd)

{
  register WORD fmt;
  WORD		cFmt;
  WORD		cCBCount;   /* Number of data items in CB */
  register WORD wFlags;     /* Used to store the status flags for menu items */
  int		iIndex;
  int		nPopupCount;
  BOOL		bAutoSelect;
  char		szName[40];

  /* Find out the number of data items present in clipboard. */
  if (!(cCBCount = CountClipboardFormats()))
    {
      /* The Clipboard is empty;  So, disable both menu items */
      EnableMenuItem(hMainMenu, 2, MF_BYPOSITION | MF_GRAYED);
      EnableMenuItem(hMainMenu, CBM_CLEAR, MF_BYCOMMAND | MF_GRAYED);
      EnableMenuItem(hMainMenu, CBM_SAVEAS, MF_BYCOMMAND | MF_GRAYED);
      goto ExitPoint;
    }

  /* Now clipboard contains at least one item...
   * Find out the number entries in the popup menu at present.
   */
  if (!hDispMenu)
      /* Get the handle to the Display popup menu */
      hDispMenu = GetSubMenu(GetMenu(hwnd), 2);


  nPopupCount = GetMenuItemCount(hDispMenu);
  
  if (nPopupCount > 2)
    {
      /* Delete all the entries in the popup menu below menu break. */
      for (iIndex = 2; iIndex < nPopupCount; iIndex++)
	{
	  /* NOTE: The second parameter must always be 2! (because we use
	   * MF_BYPOSITION, when 2 is deleted, 3 becomes 2!).
	   */
	  ChangeMenu(hDispMenu, 2, (LPSTR)NULL, NULL, MF_BYPOSITION | MF_DELETE);
	}
    }

  bAutoSelect = TRUE;

  /* EnumClipboard() requires an OpenClipboard(). */
  if (!OpenClipboard(hwnd))
      goto ExitPoint;

  for (fmt=0, cFmt=1; cFmt <= cCBCount; cFmt++)
    {
      wFlags = NULL;
      fmt = EnumClipboardFormats(fmt);

      GetClipboardName(fmt, (LPSTR)szName, sizeof(szName));

      switch (fmt)
	{
	  case CF_TEXT: 	  /* can display all of these */
	  case CF_BITMAP:
	  case CF_METAFILEPICT:
	  case CF_OEMTEXT:
	  case CF_DIB:
	  case CF_DSPTEXT:
	  case CF_DSPBITMAP:
	  case CF_DSPMETAFILEPICT:
	  case CF_OWNERDISPLAY:
	  case CF_PALETTE:
	      break;

	  default:		  /* all the rest... no */
	      wFlags |= MF_GRAYED;
	      break;
	}

      /* We have the name of the format in szName. */
      wFlags |= MF_APPEND;

      /* Check if the current format is the one selected by the user */
      if (CurSelFormat == fmt)
	{
	  bAutoSelect = FALSE;
	  wFlags |= MF_CHECKED;
	}

      ChangeMenu(hDispMenu, NULL, (LPSTR)szName, fmt, wFlags);
    }

  CloseClipboard();

  if (bAutoSelect)
    {
      CurSelFormat = CBM_AUTO;
      CheckMenuItem(hDispMenu, CBM_AUTO, MF_BYCOMMAND | MF_CHECKED);
    }

  /* Enable the menu items in the top level menu. */
  EnableMenuItem(hMainMenu, 2, MF_BYPOSITION | MF_ENABLED);
  EnableMenuItem(hMainMenu, CBM_CLEAR, MF_BYCOMMAND | MF_ENABLED);
  EnableMenuItem(hMainMenu, CBM_SAVEAS, MF_BYCOMMAND | MF_ENABLED);

ExitPoint:
  DrawMenuBar(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SaveOwnerScrollInfo() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* When the user switched the clipboard display from owner disp to
 *  a non-owner display, all the information about the scroll bar
 *  positions are to be saved. This routine does that.
 *  This is required because, when the user returns back to owner
 *  display, the scroll bar positions are to be restored.
 */

void NEAR PASCAL SaveOwnerScrollInfo(register HWND	hwnd)

{
  GetScrollRange(hwnd, SB_VERT, (LPINT) & OwnVerMin, (LPINT) & OwnVerMax);
  GetScrollRange(hwnd, SB_HORZ, (LPINT) & OwnHorMin, (LPINT) & OwnHorMax);
  OwnVerPos = GetScrollPos(hwnd, SB_VERT);
  OwnHorPos = GetScrollPos(hwnd, SB_HORZ);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RestoreOwnerScrollInfo() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  When the user sitches back to owner-display, the scroll bar
 *  positions are restored by this routine.
 */

void NEAR PASCAL RestoreOwnerScrollInfo(register HWND	hwnd)

{
  SetScrollRange(hwnd, SB_VERT, OwnVerMin, OwnVerMax, FALSE);
  SetScrollRange(hwnd, SB_HORZ, OwnHorMin, OwnHorMax, FALSE);

  SetScrollPos(hwnd, SB_VERT, OwnVerPos, TRUE);
  SetScrollPos(hwnd, SB_HORZ, OwnHorPos, TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InitOwnerScrollInfo() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL InitOwnerScrollInfo()

{
  OwnVerPos = OwnHorPos = OwnVerMin = OwnHorMin = 0;
  OwnVerMax = VPOSLAST;
  OwnHorMax = HPOSLAST;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ClipbrdWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL ClipbrdWndProc(register HWND hwnd,
                                WORD message,register WORD wParam,LONG lParam)

{
  int		i;
  HDC		hdc;
  WORD		wNewFormat;
  WORD		wOldFormat;
  HPALETTE	hpal;
  HPALETTE	hpalT;

  static int UpdateCount = 0;

  switch (message)
    {
      case WM_RENDERALLFORMATS:
	  /* When clipboard is cleared by user using EDIT-CLEAR command
	   * we (clipboard viewer) become the owner and this results in
	   * WM_RENDERALLFORMATS message when Clipbrd viewer is closed.
	   * So, we should check if we have anything to render before
	   * processing this message.  Sankar
	   */
	  if (!CountClipboardFormats())
	      break;

	  /* Check if the clipbrd viewer has done any File I/O before.
	   * If it has not, then it has nothing to render!  Sankar
	   */
	  if (!fAnythingToRender)
	      break;

	  /* Empty the clipboard */
	  if (!MyOpenClipboard(hwnd))
		  break;
	  EmptyClipboard();
	  /*** FALL THRU ***/

      case WM_RENDERFORMAT:
	{
	  int		fh;
	  DWORD 	HeaderPos;
	  FILEHEADER	FileHeader;
	  FORMATHEADER	FormatHeader;

	  fh = OpenFile(NULL, &ofStruct, OF_REOPEN | OF_READ);

	  FileHeader.FormatCount = 0; /* If _lread fails, we can detect */
	  _lread(fh, (LPSTR)&FileHeader, sizeof(FILEHEADER));

	  HeaderPos = sizeof(FILEHEADER);

	  for (i=0; i < FileHeader.FormatCount; i++)
	    {
	      _llseek(fh, HeaderPos, 0);
	      if(_lread(fh, (LPSTR)&FormatHeader, sizeof(FormatHeader)) < sizeof(FormatHeader))
	          break;
	      HeaderPos += sizeof(FormatHeader);

            if (PRIVATE_FORMAT(FormatHeader.FormatID))
                FormatHeader.FormatID = RegisterClipboardFormat(FormatHeader.Name);

	      if ((message == WM_RENDERALLFORMATS) || (FormatHeader.FormatID == wParam))
		  RenderFormat(&FormatHeader, fh);
	    }

	  if (message == WM_RENDERALLFORMATS)
	      CloseClipboard();

	  _lclose(fh);
	  break;
	}

      case WM_DESTROYCLIPBOARD:
	  /* Prevent unnecessary file I/O when getting a WM_RENDERALLFORMATS */
	  fAnythingToRender = FALSE;
	  break;

      case WM_CREATE:
	  hMainMenu = GetMenu(hwnd);
	  UpdateCBMenu(hwnd);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case CBM_CLEAR:
		  ClearClipboard(hwnd);
		  break;

	      case CBM_EXIT:
		  SendMessage(hwnd, WM_SYSCOMMAND, SC_CLOSE, 0L);
		  break;

	      case CBM_ABOUT:
                  if(ShellAbout(hwnd, szCaptionName, (LPSTR)"", 
                             LoadIcon(hInst, szAppName)) == -1)
			MemErrorMessage();

		  break;

	      case CBM_OPEN:
		  OpenClipboardFile(hwnd);
		  break;

	      case CBM_SAVEAS:
		  SaveClipboardToFile(hwnd);
		  break;

	      case CBM_AUTO:
	      case CF_PALETTE:
	      case CF_TEXT:
	      case CF_BITMAP:
	      case CF_METAFILEPICT:
	      case CF_SYLK:
	      case CF_DIF:
	      case CF_TIFF:
	      case CF_OEMTEXT:
	      case CF_DIB:
	      case CF_OWNERDISPLAY:
	      case CF_DSPTEXT:
	      case CF_DSPBITMAP:
	      case CF_DSPMETAFILEPICT:
              case CF_PENDATA:
              case CF_RIFF:
              case CF_WAVE:
		  if (CurSelFormat == wParam)
		      break;

		  CheckMenuItem(hDispMenu, CurSelFormat, MF_BYCOMMAND | MF_UNCHECKED);
		  CheckMenuItem(hDispMenu, wParam, MF_BYCOMMAND | MF_CHECKED);
		  DrawMenuBar(hwnd);

		  wOldFormat = GetBestFormat(CurSelFormat);
		  wNewFormat = GetBestFormat(wParam);
		  if (wOldFormat == wNewFormat)
		    {
		       /* An equivalent format is selected; No change */
		       CurSelFormat = wParam;
		       break;
		    }

		  /* A different format is selected; So, refresh... */

		  /* Change the character sizes based on new format. */
		  ChangeCharDimensions(hwnd, wOldFormat, wNewFormat);

		  fDisplayFormatChanged = TRUE;

		  CurSelFormat = wParam;
		  if (wOldFormat == CF_OWNERDISPLAY)
		    {
		      /* Save the owner Display Scroll info */
		      SaveOwnerScrollInfo(hwnd);
		      goto InvalidateScroll1;
		    }

		  if (wNewFormat == CF_OWNERDISPLAY)
		    {
		      /* Restore the owner display scroll info */
		      RestoreOwnerScrollInfo(hwnd);
		      InvalidateRect(hwnd,NULL,TRUE);
		    }
		  else
		      goto InvalidateScroll1;
		  break;

	      case CBM_USEHELP:
		  if(!WinHelp(hwnd, (LPSTR)NULL, HELP_HELPONHELP, 0L))
		  	MemErrorMessage();

		  break;

	      case CBM_HELP:
		  if(!WinHelp(hwnd, (LPSTR)szHelpFileName, HELP_INDEX, 0L))
		      	MemErrorMessage();

		  break;

	      case CBM_SEARCH:
		  if(!WinHelp(hwnd, (LPSTR)szHelpFileName, HELP_PARTIALKEY, (DWORD)(LPSTR)""))
		       	MemErrorMessage();

		  break;

	      default:
		  return(DefWindowProc(hwnd, message, wParam, lParam));
	    }
	  break;

      case WM_CHANGECBCHAIN:
	  /* Some window is being removed from the clipboard viewer chain. */

	  if (hwndNextViewer == NULL)
	      return(FALSE);

	  if (wParam == hwndNextViewer)
	    {
	      /* Chain link being removed is our descendant */
	      hwndNextViewer = LOWORD(lParam);
	      return(TRUE);
	    }
	  return(SendMessage(hwndNextViewer, WM_CHANGECBCHAIN, wParam, lParam));

      case WM_KEYDOWN:
	{
	  WORD		sb;

	  switch (wParam)
	    {
	      case VK_UP:
		  sb = SB_LINEUP;
		  goto VertScroll;

	      case VK_DOWN:
		  sb = SB_LINEDOWN;
		  goto VertScroll;

	      case VK_PRIOR:
		  sb = SB_PAGEUP;
		  goto VertScroll;

	      case VK_NEXT:
		  sb = SB_PAGEDOWN;
VertScroll:
		  SendMessage(hwnd, WM_VSCROLL, sb, 0L);
		  break;

	      case VK_LEFT:
		  sb = SB_LINEUP;
		  goto HorzScroll;

	      case VK_RIGHT:
		  sb = SB_LINEDOWN;
		  goto HorzScroll;

	      case VK_TAB:
		  sb = (GetKeyState( VK_SHIFT ) < 0) ? SB_PAGEUP : SB_PAGEDOWN;
HorzScroll:
		  SendMessage( hwnd, WM_HSCROLL, sb, 0L);
		  break;

	      default:
		  goto DefaultProc;
	    }
	  break;
	}
      case WM_SIZE:
	  fDisplayFormatChanged = TRUE;
	  if (wParam == SIZEICONIC)
	    {
	      if (fOwnerDisplay)
		  SendOwnerSizeMessage(hwnd, 0, 0, 0, 0);
	    }
	  else
	    {
	      /* Invalidate scroll offsets since they are dependent on
	       * window size UNLESS it is a Owner display item.  Also the
	       * "object size" of CF_TEXT changes when the window width
	       * changes.
	       */
	      if (fOwnerDisplay)
		  SendOwnerSizeMessage(hwnd, 0, 0, LOWORD(lParam), HIWORD(lParam));
	      else
		  goto InvalidateScroll;
	    }
	  break;

      case WM_DESTROY:
	  /* Take us out of the viewer chain */
	  ChangeClipboardChain(hwnd, hwndNextViewer);

	  if (fOwnerDisplay)
	      SendOwnerSizeMessage(hwnd, 0, 0, 0, 0);

	  DeleteObject(hbrBackground);

	  WinHelp(hwnd, (LPSTR)szHelpFileName, HELP_QUIT, 0L);

	  PostQuitMessage(0);
	  break;

      case WM_DRAWCLIPBOARD:
	  fDisplayFormatChanged = TRUE;

	  /* Pass the message on to the next clipboard viewer in the chain. */
	  if (hwndNextViewer != NULL)
	      SendMessage(hwndNextViewer, WM_DRAWCLIPBOARD, wParam, lParam);

	  wOldFormat = GetBestFormat(CurSelFormat);

	  /* Update the popup menu entries. */
	  UpdateCBMenu(hwnd);
	  wNewFormat = GetBestFormat(CurSelFormat);

	  /* Change the character dimensions based on the format. */
	  ChangeCharDimensions(hwnd, wOldFormat, wNewFormat);

	  /* Initialize the owner display scroll info, because the
	   * contents have changed.
	   */
	  InitOwnerScrollInfo();

InvalidateScroll1:
	  /* Force a total repaint. fOwnerDisplay gets updated during
	   * a total repaint.
	   */
	  InvalidateRect(hwnd,NULL,TRUE);

InvalidateScroll:
	  /* Invalidate object info; reset scroll position to 0. */
	  cyScrollLast = cxScrollLast = -1;

	  /* Range is set in case CF_OWNERDISPLAY owner changed it. */
	  SetScrollRange(hwnd, SB_VERT, 0, VPOSLAST, FALSE);
	  SetScrollPos(hwnd, SB_VERT, (int)(cyScrollNow = 0), TRUE);
	  SetScrollRange(hwnd, SB_HORZ, 0, HPOSLAST, FALSE);
	  SetScrollPos(hwnd, SB_HORZ, cxScrollNow = 0, TRUE);
	  break;

      case WM_QUERYNEWPALETTE:
	  /* If palette realization caused a palette change, do a full redraw. */
	  if (!MyOpenClipboard(hwnd))
	      return(FALSE);

	  hpal = GetClipboardData(CF_PALETTE);

	  CloseClipboard();

	  if (hpal)
	    {
	      hdc = GetDC(hwnd);
	      hpalT = SelectPalette(hdc, hpal, FALSE);

	      i = RealizePalette(hdc);

	      SelectPalette (hdc, hpalT, FALSE);
	      ReleaseDC(hwnd, hdc);

	      if (i)
		{
		  InvalidateRect(hwnd, NULL, TRUE);
		  UpdateCount = 0;
		  return TRUE;
		}
	    }
	  return(FALSE);

      case WM_PALETTECHANGED:
	  if (wParam != hwnd && IsClipboardFormatAvailable(CF_PALETTE))
	    {
	      if (!MyOpenClipboard(hwnd))
		  return(FALSE);

	      hpal = GetClipboardData(CF_PALETTE);

	      CloseClipboard();

	      if (hpal)
		{
		  hdc = GetDC(hwnd);
		  hpalT = SelectPalette (hdc, hpal, FALSE);

		  if (RealizePalette(hdc))
		    {
		      UpdateColors(hdc);
		      UpdateCount++;
		    }

		  SelectPalette (hdc, hpalT, 0);
		  ReleaseDC(hwnd, hdc);
		}
	    }
	  break;

      case WM_PAINT:
	{
	  PAINTSTRUCT	ps;

	  /* If we have updated more than once, the rest of our
	   * window is not in some level of degradation worse than
	   * our redraw...  We need to redraw the whole area.
	   */
	  if (UpdateCount > 1)
	    {
	      UpdateCount = 0;
	      InvalidateRect(hwnd, NULL, TRUE);
	    }

	  BeginPaint(hwnd, &ps);
	  hdc = ps.hdc;
	  if (MyOpenClipboard(hwnd))
	    {
	      SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
	      SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));

	      /* Check if a palette is also available in the clipboard.
	       * If so, select it before drawing data.
	       */
	      if (hpal = GetClipboardData(CF_PALETTE))
		{
		  hpalT = SelectPalette(hdc, hpal, FALSE);
		  RealizePalette(hdc);
		}

	      DrawStuff(hwnd, &ps);

	      if (hpal)
		  SelectPalette(hdc, hpalT, FALSE);

	      CloseClipboard();
	    }
	  EndPaint(hwnd, &ps);
	  break;
	}

      case WM_VSCROLL:
	  if (wParam != SB_THUMBTRACK)
	    {
	      if (fOwnerDisplay)
		  SendOwnerMessage(WM_VSCROLLCLIPBOARD, (WORD)hwnd, MAKELONG(wParam, LOWORD(lParam)));
	      else
		  ClipbrdVScroll(hwnd, wParam, LOWORD(lParam));
	    }
	  break;

      case WM_HSCROLL:
	  if (wParam != SB_THUMBTRACK)
	    {
	      if (fOwnerDisplay)
		  SendOwnerMessage(WM_HSCROLLCLIPBOARD, (WORD)hwnd, MAKELONG(wParam, LOWORD(lParam)));
	      else
		  ClipbrdHScroll(hwnd, wParam, LOWORD(lParam));
	    }
	  break;

      case WM_SYSCOLORCHANGE:
	  /* Update pen and brush to reflect new color */
	  DeleteObject(hbrBackground);
	  hbrBackground = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
	  break;

      default:
DefaultProc:
	  return(DefWindowProc(hwnd, message, wParam, lParam));
    }
  return(0L);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ClipbrdInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL ClipbrdInit()

{
  WNDCLASS  class;

  if (!(hAccel = LoadAccelerators(hInst, (LPSTR)szAppName)))
      return(FALSE);

  hbrBackground = CreateSolidBrush(GetSysColor(COLOR_WINDOW));

  class.hCursor       = LoadCursor(NULL, IDC_ARROW);
  class.hIcon	      = LoadIcon(hInst, szAppName);
  class.lpszClassName = szAppName;
  class.hbrBackground = (HBRUSH)NULL;
  class.style	      = CS_HREDRAW | CS_VREDRAW | CS_BYTEALIGNCLIENT;
  class.lpszMenuName  = (LPSTR)MAKEINTRESOURCE(CBMENU);
  class.hInstance     = hInst;
  class.lpfnWndProc   = ClipbrdWndProc;
  class.cbClsExtra    = 0;
  class.cbWndExtra    = 0;

  return(RegisterClass((LPWNDCLASS)&class));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  WinMain() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL WinMain(HANDLE hInstance,HANDLE	hPrevInstance,
                            LPSTR	lpszCmdLine,int	cmdShow)
{
  MSG	  msg;
  char * pszFilterSpec = szFilterSpec;
  VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;

  hInst = hInstance;

  LoadString(hInst, IDS_NAME, szCaptionName, sizeof(szCaptionName));
  LoadString(hInst, IDS_HELPFILE, (LPSTR)szHelpFileName, sizeof(szHelpFileName));

  /* load caption strings for new File/Open and File/saveAs dialogs */
  LoadString(hInst, IDS_OPENCAPTION, (LPSTR)szOpenCaption, CAPTIONMAX);
  LoadString(hInst, IDS_SAVECAPTION, (LPSTR)szSaveCaption, CAPTIONMAX);
  LoadString(hInst, IDS_FILTERTEXT, (LPSTR)szFilterSpec, FILTERMAX);
  LoadString(hInst, IDS_ALLFILES, (LPSTR)szAllFiles, FILTERMAX);
 
  /*  To prevent LoadString failure on low memory situations. */
  LoadString(hInst, IDS_MEMERROR,(LPSTR)szMemErr,100);

  /* Only one instance is supported */
  if (hPrevInstance)
    {
      GetInstanceData(hPrevInstance, (PSTR) &hwndMain, 2);
      if (IsIconic(hwndMain))
        ShowWindow(hwndMain, SW_RESTORE);
      else
        SetActiveWindow(hwndMain);

      return(FALSE);
    }

  if (!ClipbrdInit())
      return(0);

  hwndMain = CreateWindow(szAppName,
			  szCaptionName,
			  WS_TILEDWINDOW | WS_VSCROLL | WS_HSCROLL,
			  CW_USEDEFAULT, 0,
			  GetSystemMetrics(SM_CXSCREEN) / 2, GetSystemMetrics(SM_CYSCREEN) / 2,
			  (HWND)NULL,
			  (HMENU)NULL,
			  hInstance, (LPSTR)NULL);

  /* Get the handle to the Display popup menu */
  hDispMenu = GetSubMenu(GetMenu(hwndMain), 2);

  /* Obtain size of standard chars; compute white border size from this */
  hfontSys = GetStockObject(SYSTEM_FONT);
  hfontOem = GetStockObject(OEM_FIXED_FONT);

  /* Get the character dimensions for the default font */
  SetCharDimensions(hwndMain, hfontSys);

  /* Attach us to the clipboard viewer chain */
  hwndNextViewer = SetClipboardViewer(hwndMain);

  /* construct default filter string in the required format for
   * the new FileOpen and FileSaveAs dialogs
   */
  pszFilterSpec += lstrlen ((LPSTR)szFilterSpec) + 1;
  lstrcpy((LPSTR)pszFilterSpec, (LPSTR)szFileSpecifier);
  pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
  lstrcpy((LPSTR)pszFilterSpec, (LPSTR)szAllFiles);
  pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
  lstrcpy((LPSTR)pszFilterSpec, (LPSTR)"*.*");
  pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
  *pszFilterSpec = '\0';
  *szCustFilterSpec = '\0';

  /* init. some fields of the OPENFILENAME struct used by fileopen and
   * filesaveas
   */
  OFN.lStructSize	= sizeof(OPENFILENAME);
  OFN.hwndOwner 	= hwndMain;
  OFN.lpstrFileTitle	= 0;
  OFN.nMaxCustFilter	= FILTERMAX;
  OFN.nFilterIndex	= 1;
  OFN.nMaxFile		= PATHMAX;
  OFN.lpfnHook		= NULL;
  OFN.Flags		= 0L;/* for now, since there's no readonly support */

  /* determine the message number to be used for communication with
   * help application
   */
  if (!(wHlpMsg = RegisterWindowMessage ((LPSTR)HELPMSGSTRING)))
       return FALSE;

  ShowWindow(hwndMain, cmdShow);

  if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
	"RegisterPenApp"))
      (*lpfnRegisterPenApp)(1, TRUE);

  while (GetMessage(&msg, NULL, 0, 0))
    {
      if (TranslateAccelerator(hwndMain, hAccel, (LPMSG)&msg) == 0)
	{
	  TranslateMessage(&msg);
	  DispatchMessage(&msg);
	}
    }

  if (lpfnRegisterPenApp)
      (*lpfnRegisterPenApp)(1, FALSE);

  return(msg.wParam);
}
