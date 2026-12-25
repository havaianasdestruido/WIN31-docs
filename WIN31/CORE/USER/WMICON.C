/****************************************************************************/
/*									    */
/*  WMICON.C -								    */
/*									    */
/*	Icon Drawing Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"

HBITMAP FAR StretchBitmap(int, int, int, int, HBITMAP, BYTE, BYTE);

/*--------------------------------------------------------------------------*/
/*									    */
/*  BltIcon() - 							    */
/*									    */
/*  NOTE: BltIcon can now fail due to the Bitmap creation involved.	    */
/*--------------------------------------------------------------------------*/

BOOL BltIcon(register HDC hdc, int x, int y,
                         CURSORSHAPE FAR *lpIcon, BOOL fMask, LONG rop)

{
  WORD		   wCount;
  DWORD 	   dwCount;	
  HBITMAP	   hbmSave;
  register HBITMAP hBitmap = NULL;
  LONG		   clrTextSave;
  LONG		   clrBkSave;
  HBITMAP	   hTempBitmap = NULL;
  BOOL		   fRetValue = FALSE;
  WORD		   wBitsPerPixel;
  WORD		   wPlanes;
  WORD		   wIconBitCount;

  if (lpIcon)
    {
      if (fMask)
        {
	  wBitsPerPixel = 1;
	  wPlanes = 1;
	}
      else
        {
	  wBitsPerPixel = lpIcon -> BitsPixel;
	  wPlanes = lpIcon -> Planes;
	}

      wIconBitCount = wBitsPerPixel * wPlanes;
      wCount  = (((lpIcon->cx * wBitsPerPixel + 0x0F) & 
     	                                              ~0x0F) >> 3); 
      dwCount = wCount * lpIcon->cy * wPlanes;	
	    
      /* Check if we can use pre-created bitmaps */
      if((lpIcon->cx == (int)rgwSysMet[SM_CXICON]) &&
         (lpIcon->cy == (int)rgwSysMet[SM_CYICON]))
        {
	  /* Use the monochrome bitmap, if appropriate. */
          if (wIconBitCount == 1)
	      hBitmap = hbmDrawIconMono;
          else
	    { /* Use pre-created color bitmap, if the bitcounts match */
	      if(oemInfo.ScreenBitCount == wIconBitCount)
	          hBitmap = hbmDrawIconColor;
	    }
	}

      /* If we couldn't use the pre-created bitmaps, let us create 
       * a new one that matches exactly the icon 
       */
      if(!hBitmap)
	{
	  if(!(hBitmap = hTempBitmap = CreateBitmap(lpIcon->cx, lpIcon->cy, wPlanes, wBitsPerPixel, NULL)))
	      return(FALSE);	// Failed.
	}

      SetBitmapBits(hBitmap,
                    dwCount,
                    (LPSTR)((LPSTR)(lpIcon+1) + 
       		            (fMask ? 0 : lpIcon->cbWidth * lpIcon->cy)));

      hbmSave = SelectObject(hdcBits, hBitmap);

      clrTextSave = SetTextColor(hdc, 0x00000000L);
      clrBkSave = SetBkColor(hdc, 0x00FFFFFFL);

      fRetValue = StretchBlt(hdc, x, y, rgwSysMet[SM_CXICON], rgwSysMet[SM_CYICON], hdcBits, 0, 0, lpIcon->cx, lpIcon->cy, rop);

      if (hbmSave)
          SelectObject(hdcBits, hbmSave);

      if(hTempBitmap)
          DeleteObject(hTempBitmap);

      SetTextColor(hdc, clrTextSave);
      SetBkColor(hdc, clrBkSave);
    }
  return(fRetValue);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawIcon() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IDrawIcon(HDC hdc, register int x, register int y, HICON hIcon)

{
  CURSORSHAPE FAR * lpIcon;

  if (lpIcon = (CURSORSHAPE FAR *)LockResource(hIcon))
    {
      if(!BltIcon(hdc, x, y, lpIcon, TRUE, SRCAND))
          goto  FailedDrawIcon;
      if(!BltIcon(hdc, x, y, lpIcon, FALSE, SRCINVERT))
          goto  FailedDrawIcon;
      UnlockResource(hIcon);
      return(TRUE);
    }

FailedDrawIcon:
  if(lpIcon)
      UnlockResource(hIcon);
  /* else we couldn't lock the icon so fail and draw black. 
   */
  PatBlt(hdc, x, y, oemInfo.cxIcon, oemInfo.cyIcon, BLACKNESS);
  return(FALSE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  IconSize() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#ifdef LATER
// Remove from .def file, or at least assembly-ize
#endif

LONG API IconSize(void)
{
    return(MAKELONG(oemInfo.cxIcon, oemInfo.cyIcon));
}

/*--------------------------------------------------------------------------*/
/* Code to convert color icons to black & white for dragging purposes       */
/*--------------------------------------------------------------------------*/

#define ALIGNULONG(i)	((i+3)/4*4)	   /* ULONG aligned ! */
#define WIDTHBYTES(i)	((i+31)/32*4)      /* ULONG aligned ! */
typedef HANDLE HDIB;

/*  How big is the palette? if bits per pel not 24
 *  no of bytes to read is 6 for 1 bit, 48 for 4 bits
 *  256*3 for 8 bits and 0 for 24 bits
 */
int PaletteSize(VOID FAR * pv)
{

  switch (((LPBITMAPINFOHEADER)pv)->biBitCount)
    {
      case 1: 
	  return 2 * sizeof(RGBQUAD);
	  break;

      case 4: 
	  return 16 * sizeof(RGBQUAD);
	  break;

      case 8: 
	  return 256 * sizeof(RGBQUAD);
	  break;

      default: 
	  return 0;
	  break;
    }
}

//----------------------------------------------------------------------
//   This function Extracts the XOR bitmap or AND bitmap in an icon
//   and stretches it to the required size and returns the new bitmap;
//   If it failed, the return value is NULL;
//   NOTE:  This will stretch only monochrome bitmaps
//----------------------------------------------------------------------
HBITMAP StretchMonoBitmapBits(LPCURSORSHAPE lpIcon,
					     BOOL	   fANDbitmap)
{
  HBITMAP	hSrcBitmap;
  HBITMAP	hDestBitmap;
  WORD		wCount;
  DWORD		dwCount;

  if(!(hSrcBitmap = CreateBitmap(lpIcon->cx, lpIcon->cy, 1, 1, NULL)))
      return(NULL);

  wCount  = (((lpIcon->cx + 0x0F) & ~0x0F) >> 3);
  dwCount = wCount * lpIcon->cy;
  SetBitmapBits(hSrcBitmap, 
                dwCount,
                (LPSTR)((LPSTR)(lpIcon+1) + (fANDbitmap ? 0 : lpIcon->cbWidth * lpIcon->cy)));

  hDestBitmap = StretchBitmap(lpIcon->cx, lpIcon->cy, rgwSysMet[SM_CXICON],
  			      rgwSysMet[SM_CYICON], hSrcBitmap, 1, 1);
  DeleteObject(hSrcBitmap);
  return(hDestBitmap);
}

HBITMAP IconColorToMonoBitmap(HBITMAP hbmColor,
					  WORD	  wNewWidth, 
					  WORD	  wNewHeight)
/* effects: Converts a color bitmap to a mono bitmap using dibs. Only for WORD
 * sized things no dword sizes here...
 */
{
  HBITMAP             hbmMono;
  BITMAP              bm;
  BITMAPINFOHEADER    bi;
  LPBITMAPINFOHEADER  lpbi;
  DWORD		      dwLen;
  DWORD		      dwBits;
  HDIB		      hdib;
  int                 paletteSize;
  HBITMAP	      hOldBitmap;
  HDC		      hdc;
  int		      iOldMode;
  DWORD		      clrTextSave;
  DWORD		      clrBkSave;

  if (!hbmColor)
      return NULL;

  GetObject(hbmColor,sizeof(bm),(LPSTR)&bm);

  bi.biSize	     = sizeof(bi);
  bi.biWidth	     = bm.bmWidth;
  bi.biHeight        = bm.bmHeight;
  bi.biPlanes        = 1;
  bi.biBitCount      = ((WORD)bm.bmPlanes * (WORD)bm.bmBitsPixel);
  bi.biCompression   = 0;
  bi.biSizeImage     = 0;    
  bi.biXPelsPerMeter = 0;
  bi.biYPelsPerMeter = 0;
  bi.biClrUsed       = 0;
  bi.biClrImportant  = 0;

  /* Since dibs are only supported for these values... */
  if (bi.biBitCount <= 4)
      bi.biBitCount = 4;
  else
  if (bi.biBitCount <= 8)
      bi.biBitCount = 8;
  else
      /* All other cases use a 24 bpp dib.
       */
      bi.biBitCount = 24;


  dwBits = (WORD)WIDTHBYTES((WORD)bi.biWidth * (WORD)bi.biBitCount) * 
   	       (WORD)bi.biHeight;
  paletteSize = PaletteSize(&bi);
  dwLen  = (DWORD)sizeof(BITMAPINFOHEADER) + paletteSize + dwBits;

  hdib = GlobalAlloc(GHND,dwLen);

  if (!hdib)
      return (FALSE);

  hdc = GetScreenDC();

#ifdef PMODE
  lpbi = (LPVOID)MAKELONG(0,hdib);
#else
  lpbi = (LPVOID)GlobalLock(hdib);
#endif

  *((LPBITMAPINFOHEADER)lpbi) = bi;

  GetDIBits(hdc, hbmColor, 0, (WORD)bi.biHeight,
      (LPSTR)lpbi + lpbi->biSize + paletteSize,
      (LPBITMAPINFO)lpbi, DIB_RGB_COLORS);

  /* do the device independent set to our own monochrome format */
  if (hbmMono = CreateBitmap((int)wNewWidth,
			     (int)wNewHeight,1,1,NULL))
    {
      iOldMode = SetStretchBltMode(hdcBits, COLORONCOLOR);
      clrTextSave = SetTextColor(hdcBits, (DWORD)0x00000000L);
      clrBkSave = SetBkColor(hdcBits, (DWORD)0x00FFFFFFL);
      hOldBitmap = SelectObject(hdcBits, hbmMono);
      StretchDIBits(hdcBits,
		0, 0,
		wNewWidth, wNewHeight,
		0, 0,
		(WORD)lpbi->biWidth, (WORD)lpbi->biHeight,
                (LPSTR)lpbi + lpbi->biSize + paletteSize,
	        (LPBITMAPINFO)lpbi,
                DIB_RGB_COLORS, SRCCOPY);
      SelectObject(hdcBits, hOldBitmap);
      SetBkColor(hdcBits, clrBkSave);
      SetTextColor(hdcBits, clrTextSave);
      SetStretchBltMode(hdcBits, iOldMode);
    }
	
  InternalReleaseDC(hdc);
#ifndef PMODE
  GlobalUnlock(hdib);
#endif
  GlobalFree(hdib);

  return (hbmMono);
}

void ExtractXORbitmap(HBITMAP	     hXORbitmap,
				     LPCURSORSHAPE  lpIcon)
{
  WORD	wCount;
  DWORD	dwCount;

  wCount  = (((lpIcon->cx*lpIcon->BitsPixel + 0x0F) & ~0x0F) >> 3); 
  dwCount = wCount * lpIcon->cy * lpIcon->Planes;	
 
  SetBitmapBits(hXORbitmap,
                dwCount,
                (LPSTR)((LPSTR)(lpIcon + 1) + lpIcon->cbWidth * lpIcon->cy));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ColorToMonoIcon() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HICON FAR ColorToMonoIcon(HICON hIcon)

/* effects: Given an icon, this proc returns the same icon if it is black &
 * white else if hIcon is color, a new black & white icon is returned.  NULL
 * is returned if no memory. NOTE: The global hbmDrawIconColor is used here
 * without saving the previously selected bitmap.  
 */
{
  CURSORSHAPE FAR  *lpIcon;
  DWORD 	   dwCount;
  BITMAP           bminfo;
  HBITMAP	   hbmMonoXOR = NULL;
  HBITMAP          hbmMonoAND = NULL;
  HBITMAP	   hTempBitmap = NULL;
  HBITMAP	   hOriginalXORbitmap = NULL;
  HICON            hIconMono=NULL;
  HANDLE           hBits;
  LPSTR            lpBits;
  LPSTR		   lpBitsAND = NULL;
  LPSTR		   lpBitsXOR = NULL;
  BOOL		   fMonochromeIcon = FALSE;

  if ((lpIcon = (CURSORSHAPE FAR *)LockResource(hIcon)) != NULL)
    {
      fMonochromeIcon = (lpIcon->Planes == 1 && lpIcon->BitsPixel == 1);

      // Check if this icon is already correct sized.
      if ((lpIcon->cx == (int)rgwSysMet[SM_CXICON]) &&
	  (lpIcon->cy == (int)rgwSysMet[SM_CYICON]))
	{
	  // This icon already has the correct size.
	  // Check if this is a monochrome icon.
	  if(fMonochromeIcon)
	    {
	      // just return the origional icon if it is monochrome & 
	      // correct sized.
	      UnlockResource(hIcon);
	      return(hIcon);
	    }
	  else
	    {
	      // This is a color icon of the reqd size; So, we can use the
	      // pre-created hbmDrawIconColor.
	      hOriginalXORbitmap = hbmDrawIconColor;

	      // Extract the bits of XOR bitmap from lpIcon and put them in 
	      // hOriginalXORbitmap
	      ExtractXORbitmap(hOriginalXORbitmap, lpIcon);

	      // Create a monochrome bitmap by converting the color bitmap 
	      // in hOriginalXORbitmap.
      	      if (!(hbmMonoXOR = IconColorToMonoBitmap( hOriginalXORbitmap, 
	      						rgwSysMet[SM_CXICON],
      						    	rgwSysMet[SM_CYICON])))
          	  goto Abort1;

	      // There is no need to create a monochrome bitmap hbmMonoAND,
	      // because we can use the existing bits of AND bitmap in lpIcon
	      // (it is monochrome and already in the reqd size).
	      lpBitsAND = (LPSTR)(lpIcon+1);
	      hbmMonoAND = NULL;
	    }
	}
      else
        {
	  // This icon's size is different from the icon size in system
	  // metrics; 
	  // In all Icons, the AND bitmap is a monochrome bitmap.
	  if(!(hbmMonoAND = StretchMonoBitmapBits(lpIcon, TRUE)))
	      goto Abort1;

	  if(fMonochromeIcon)
	    {
	      // In a monochrome icon, XOR bitmap is also monochrome.
	      if(!(hbmMonoXOR = StretchMonoBitmapBits(lpIcon, FALSE)))
	          goto Abort1;
	    }
	  else
	    {
	      // The XOR bitmap is a color bitmap; But the size is different
	      // from the size in System Metrics; Hence we have to create a
	      // bitmap here instead of using pre-created bitmaps;
	      if(!(hOriginalXORbitmap = hTempBitmap = CreateBitmap(lpIcon->cx, lpIcon->cy, lpIcon->Planes, lpIcon->BitsPixel, NULL)))
	          goto Abort1;

	      // Extract the bits of XOR bitmap and put them in hOriginalXORbitmap
	      ExtractXORbitmap(hOriginalXORbitmap, lpIcon);
      	      if (!(hbmMonoXOR = IconColorToMonoBitmap( hOriginalXORbitmap, 
	      						rgwSysMet[SM_CXICON],
      						    	rgwSysMet[SM_CYICON])))
          	  goto Abort1;
	    }
	}

      // Create a global object big enough to hold the bits of both AND and
      // XOR bitmaps. If lpBitsAND is already set, then the object needs to
      // hold only the XOR bitmap bits.
      GetObject(hbmMonoXOR, sizeof(BITMAP), (LPSTR)&bminfo);
      dwCount = (DWORD)(WORD)(bminfo.bmHeight * bminfo.bmWidthBytes);
      hBits = GlobalAlloc(GHND, dwCount + (lpBitsAND ? 0L : dwCount));

      if (!hBits)
          goto Abort1;

#ifdef PMODE
      lpBits = (LPSTR)MAKELONG(0,hBits);
#else
      lpBits = (LPSTR)GlobalLock(hBits);
#endif
      if(!lpBitsAND)
        {
      	  GetBitmapBits(hbmMonoAND, dwCount, (lpBitsAND = lpBits));
	  lpBits += dwCount;
	}
      GetBitmapBits(hbmMonoXOR, dwCount, (lpBitsXOR = lpBits));

      hIconMono = CreateIcon(hInstanceWin, rgwSysMet[SM_CXICON], 
	    	       		rgwSysMet[SM_CYICON], 1, 1,
		       		lpBitsAND, lpBitsXOR);

#ifndef PMODE
      GlobalUnlock(hBits);
#endif
      GlobalFree(hBits);

Abort1: 
      if(hbmMonoXOR)
         DeleteObject(hbmMonoXOR);
      if(hbmMonoAND)
          DeleteObject(hbmMonoAND);
      if(hTempBitmap)
          DeleteObject(hTempBitmap);
      UnlockResource(hIcon);
      return(hIconMono);
    }
  else
      return(NULL);
}
