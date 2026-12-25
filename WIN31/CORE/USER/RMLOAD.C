/****************************************************************************/
/*									    */
/*  RMLOAD.C -								    */
/*									    */
/*	Resource Loading Routines.					    */
/*									    */
/****************************************************************************/

#define RESOURCESTRINGS
#include "user.h"
#include "multires.h"

#define  DIB_RGB_COLORS  0

HBITMAP FAR  ConvertBitmap(HBITMAP hBitmap);
HANDLE	     LoadDIBCursorIconHandler(HANDLE, HANDLE, HANDLE, BOOL);
WORD CALLBACK GetIconId(HANDLE, LPCSTR);
HBITMAP FAR  StretchBitmap(int, int, int, int, HBITMAP, BYTE, BYTE);
WORD	     StretchIcon(LPCURSORSHAPE, WORD, HBITMAP, BOOL);
WORD	     SizeReqd(BOOL, WORD, WORD, BOOL, int, int);
WORD	     CrunchAndResize(LPCURSORSHAPE, BOOL, BOOL, BOOL, BOOL);
HANDLE	LoadCursorIconHandler2(HANDLE, LPCURSORSHAPE, WORD);
HANDLE	FAR  LoadDIBCursorIconHandler2(HANDLE, LPCURSORSHAPE, WORD, BOOL);

/*--------------------------------------------------------------------------*/
/*									    */
/*  SplFindResource() -						    	    */
/*	This will check whether the hInstance passed is that of the present */
/*	display driver; if so, it will call the GetDriverResourceId() in    */
/*	display driver to allow the display driver to map the given         */
/*	id/name to a new id/name; Then it will call FindResource() in 	    */
/*	Kernel								    */
/*									    */
/*--------------------------------------------------------------------------*/
HANDLE	 SplFindResource(HANDLE hInstance,
				    LPCSTR  lpName,
				    LPCSTR  lpType)
{
  int	iNewResId;

  // Check if we must find the resource in the display driver
  if((hInstance == hInstanceDisplay) && lpfnGetDriverResourceId && (HIWORD(lpName) == 0))
    {
      // If so, call the display driver function to allow the display
      // driver to map the given resource id/name on to something else.
      if(!(iNewResId = (*lpfnGetDriverResourceId)((int)LOWORD(lpName), lpType)))
          return((HANDLE)NULL);
      lpName = MAKEINTRESOURCE(iNewResId);
    }
  return(FindResource(hInstance, lpName, lpType));
}
  
/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadIconHandler() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

HICON CALLBACK LoadIconHandler(hIcon, fNewFormat)

HICON   hIcon;
BOOL    fNewFormat;

{
  LPCURSORSHAPE lpIcon;
  WORD		wSize;

  wSize = (WORD)GlobalSize(hIcon);
  lpIcon = (LPCURSORSHAPE)(GlobalLock(hIcon));

  if (!lpIcon)
      return(NULL);

  if (fNewFormat)
      return(LoadDIBCursorIconHandler2(hIcon, lpIcon, wSize, TRUE));
  else
      return(LoadCursorIconHandler2(hIcon, lpIcon, wSize));
}
    

/*--------------------------------------------------------------------------*/
/*									    */
/*  FindIndividualResource()						    */
/*									    */
/*--------------------------------------------------------------------------*/

HANDLE  FindIndividualResource(register HANDLE hResFile,
                               LPCSTR          lpszName,
                               LPCSTR          lpszType)

{
  WORD		  idIcon;
  register HANDLE h;

  /* Check if the resource is to be taken from the display driver.
   * If so, check the driver version; If the resource is to be taken from
   * the application, check the app version.
   */

  if ((lpszType != RT_BITMAP) &&
      (((hResFile == hInstanceDisplay) &&
	(oemInfo.DispDrvExpWinVer >= VER))||
       ((hResFile != hInstanceDisplay) &&
	(LOWORD(GetExpWinVer(hResFile)) >= VER))))
    {
      /* Locate the directory resource */
      h = SplFindResource(hResFile, lpszName, (LPSTR)(lpszType + DIFFERENCE));
      if (h == NULL)
	  return((HANDLE)0);

      /* Load the directory resource */
      h = LoadResource(hResFile, h);
      if (!h)
          return((HANDLE)0);

        // Get the name of the matching resource -- return on failure
        if (!(idIcon = GetIconId(h, lpszType)))
            return((HANDLE) 0);

      /* NOTE: Don't free the (discardable) directory resource!!! - ChipA */
      /* 
       * We should not call SplFindResource here, because idIcon is 
       * internal to us and GetDriverResourceId won't know how tomap it.
       */
      return(FindResource(hResFile, MAKEINTRESOURCE(idIcon), lpszType));
    }
  else
      /* It is an Old app; The resource is in old format */
      return(SplFindResource(hResFile, lpszName, lpszType));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetBestFormIcon()							    */
/*									    */
/*	Among the different forms of Icons present, choose the one that     */
/*  matches the PixelsPerInch values and the number of colors of the 	    */
/*  current display.		    					    */
/*  									    */
/*--------------------------------------------------------------------------*/

WORD  GetBestFormIcon(LPRESDIR	ResDirPtr,
				 WORD	   ResCount)

{
  register WORD wIndex;
  register WORD ColorCount;
  WORD		MaxColorCount;
  WORD		MaxColorIndex;
  WORD		MoreColorCount;
  WORD		MoreColorIndex;
  WORD		LessColorCount;
  WORD		LessColorIndex;
  WORD		DevColorCount;
  int		wIconWidth;
  int		wIconHeight;

  /* Initialse all the values to zero */
  MaxColorCount = MaxColorIndex = MoreColorCount =
  MoreColorIndex = LessColorIndex = LessColorCount = 0;

  /* get number of colors on device.  if device is very colorful, 
  ** set to a high number without doing meaningless 1<<X operation.
  */
  if (oemInfo.ScreenBitCount >= 16)
      DevColorCount = 32000;
  else
      DevColorCount = 1 << oemInfo.ScreenBitCount;

  for (wIndex=0; wIndex < ResCount; wIndex++, ResDirPtr++)
    {
      /* Check for the number of colors */
      if ((ColorCount = (ResDirPtr->ResInfo.Icon.ColorCount)) <= DevColorCount)
	{
	  if (ColorCount > MaxColorCount)
	    {
              MaxColorCount = ColorCount;
	      MaxColorIndex = wIndex;
	    }
	}

      /* Since Width and Height fields of ICONDIR structure are only 1 byte
       * wide, we can't store a value of 0x100 (256); So, we map the value
       * of zero to 0x100 (256) here.
       */
      wIconWidth = (ResDirPtr->ResInfo.Icon.Width ? (WORD)(ResDirPtr->ResInfo.Icon.Width) : 0x100);
      wIconHeight = (ResDirPtr->ResInfo.Icon.Height ? (WORD)(ResDirPtr->ResInfo.Icon.Height) : 0x100);

      /* Check for the size */
      /* Match the pixels per inch information */
      if ((wIconWidth == oemInfo.cxIcon) &&
          (wIconHeight == oemInfo.cyIcon))
	{
	  /* Matching size found */
	  /* Check if the color also matches */
          if (ColorCount == DevColorCount)
	      return(wIndex);  /* Exact match found */

          if (ColorCount < DevColorCount)
	    {
	      /* Choose the one with max colors, but less than reqd */
              if (ColorCount > LessColorCount)
		{
                  LessColorCount = ColorCount;
		  LessColorIndex = wIndex;
		}
	    }
	  else
	    {
              if ((LessColorCount == 0) && (ColorCount < MoreColorCount))
		{
                  MoreColorCount = ColorCount;
		  MoreColorIndex = wIndex;
		}
	    }
	}
    }

  /* Check if we have a correct sized but with less colors than reqd */
  if (LessColorCount)
      return(LessColorIndex);

  /* Check if we have a correct sized but with more colors than reqd */
  if (MoreColorCount)
      return(MoreColorIndex);

  /* Check if we have one that has maximum colors but less than reqd */
  if (MaxColorCount)
      return(MaxColorIndex);

  return(0);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetBestFormCursor()							    */
/*									    */
/*   Among the different forms of cursors present, choose the one that      */
/*   matches the width and height defined by the current display driver.    */
/*  									    */
/*--------------------------------------------------------------------------*/

WORD  GetBestFormCursor(LPRESDIR ResDirPtr, WORD ResCount)
{
  register WORD  wIndex;

  for (wIndex=0; wIndex < ResCount; wIndex++, ResDirPtr++)
    {
      /* Match the Width and Height of the cursor */
      if ((ResDirPtr->ResInfo.Cursor.Width  == (WORD)oemInfo.cxCursor) &&
	  ((ResDirPtr->ResInfo.Cursor.Height >> 1) == (WORD)oemInfo.cyCursor))
	  return(wIndex);
    }

  return(0);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetIconId() 							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD CALLBACK GetIconId(hRes, lpszType)
	
HANDLE	 hRes;
LPCSTR	  lpszType;

{
  LPRESDIR	  ResDirPtr;
  LPNEWHEADER	  DataPtr;
  register WORD   RetIndex;
  register WORD   ResCount;

  if ((DataPtr = (LPNEWHEADER)LockResource(hRes)) == NULL)
      return(0);

  /* Let us do a sanity test on this data structure */
  /* Otherwise, extracting an icon from a corrupted exe will GP Fault */
  /* Fix for Bug #9290 -- SANKAR - 08/13/91         */
  if((DataPtr -> Reserved != 0) || 
     ((DataPtr -> ResType != ICONTYPE) && (DataPtr -> ResType != CURSORTYPE)))
      return(0);   /* This structure is bogus; Let us fail this call */

  ResCount = DataPtr->ResCount;
  ResDirPtr = (LPRESDIR)(DataPtr + 1);

  switch ((WORD)(DWORD)lpszType)
    {
      case RT_ICON:
	   RetIndex = GetBestFormIcon(ResDirPtr, ResCount);
	   break;

      case RT_CURSOR:
	   RetIndex = GetBestFormCursor(ResDirPtr, ResCount);
	   break;
    }

  if (RetIndex == ResCount)
      RetIndex = 0;

  ResCount = ((LPRESDIR)(ResDirPtr+RetIndex))->idIcon;

  UnlockResource(hRes);

  return(ResCount);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_LoadCursorIconBitmap() -					            */
/*									    */
/*--------------------------------------------------------------------------*/

HANDLE	UT_LoadCursorIconBitmap(register HANDLE hrf,
					   LPCSTR	    lpszName,
					   int		   type)

{
  register HANDLE h;

  if (hrf == NULL)
      h = FindIndividualResource((hrf = hInstanceDisplay), 
                                 lpszName, MAKEINTRESOURCE(type));
  else
    {
      /* Under Win2.X when a resource is not available in the module given
       * by the caller, we searched the display driver for that resource;
       * We will not do it anymore! However, to maintain compatibility with
       * 2.X apps, we will allow this madness only in old apps!
       * Fix for Bug #5456 --SANKAR & AMITC-- 11-1-89;  
       */
      /* Took out this hack from here and moved it up.  Problems occurred
       * because UT_LoadCursorIconBitmap could return either a 2.x resource or
       * a 3.0 resource and the calling procedure had no way to tell which one
       * (ie. we may get back a 3.0 resource from the display driver which we
       * then handled like a 2.x resource since this was done for a 2.x app).
       * This hack has been moved up to each of the procedures which called
       * this function so that they can know what format to expect.  DavidDS
       * 1-13-90.  
       */
      h = FindIndividualResource(hrf, lpszName, MAKEINTRESOURCE(type));
#if 0
      if (!(h = FindIndividualResource(hrf, lpszName, MAKEINTRESOURCE(type))))
	  if (LOWORD(GetExpWinVer(hrf)) < VER)
              h = FindIndividualResource((hrf = hInstanceDisplay), lpszName, MAKEINTRESOURCE(type));
#endif
    }

  if (h != NULL)
      h = LoadResource(hrf, h);

  return(h);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  fCheckMono() -                                                          */
/*      Checks a DIB for being truely monochrome.  Only called if           */
/*      BitCount == 1.  This function checks the color table (address       */
/*      passed) for true black and white RGB's                              */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL  fCheckMono(LPVOID  lpColorTable,
			    BOOL    fNewDIB)

{
  LPLONG   lpRGB;
  LPWORD   lpRGBw;

  lpRGB = lpColorTable;
  if (fNewDIB)
    {
      if ((*lpRGB == 0 && *(lpRGB + 1) == 0x00FFFFFF) ||
	  (*lpRGB == 0x00FFFFFF && *(lpRGB + 1) == 0))
	  return(TRUE);
    }
  else
    {
      lpRGBw = lpColorTable;
      if (*(LPSTR)lpRGBw == 0)
        {
	  if (*lpRGBw == 0 && *(lpRGBw+1) == 0xFF00 && *(lpRGBw+2) == 0xFFFF)
              return(TRUE);
        }
      else if (*lpRGBw == 0xFFFF && *(lpRGBw+1) == 0x00FF && *(lpRGBw+2) == 0)
	  return(TRUE);
    }
  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadNewBitmap() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Loads a 3.x format bitmap into the DIB structure. */

HBITMAP  LoadNewBitmap(HANDLE  hRes,
				  LPCSTR   lpName)

{
  register HBITMAP hbmS;
  register HBITMAP hBitmap;

  if ((hbmS = hBitmap = UT_LoadCursorIconBitmap(hRes,lpName,(WORD)RT_BITMAP)))
    {
      /* Convert the DIB bitmap into a bitmap in the internal format */
      hbmS = ConvertBitmap(hBitmap);

      /* Converted bitmap is in hbmS; So, release the DIB */
      FreeResource(hBitmap);
    }
  return(hbmS);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ConvertBitmap()							    */
/*									    */
/*	  This takes in a handle to data in PM 1.1 or 1.2 DIB format or     */
/*	  Windows 3.0 DIB format and creates a bitmap in the internal	    */
/*	  bitmap format and returns the handle to it.			    */
/*									    */
/*    NOTE:								    */
/*	 This function is exported because it is called from CLIPBRD.EXE    */
/*									    */
/*--------------------------------------------------------------------------*/

HBITMAP FAR ConvertBitmap(HBITMAP hBitmap)

{
  int			Width;
  register int		Height;
  HDC			hDC;
  BOOL			fMono = FALSE;
  LPSTR 		lpBits;
  register HBITMAP	hbmS;
  LPBITMAPINFOHEADER	lpBitmap1;
  LPBITMAPCOREHEADER	lpBitmap2;

  lpBitmap1 = (LPBITMAPINFOHEADER)LockResource(hBitmap);

  if (!lpBitmap1)
      return(NULL);

  if ((WORD)lpBitmap1->biSize == sizeof(BITMAPCOREHEADER))
    {
      /* This is an "old form" DIB.  This matches the PM 1.1 format. */
      lpBitmap2 = (LPBITMAPCOREHEADER)lpBitmap1;
      Width = lpBitmap2->bcWidth;
      Height = lpBitmap2->bcHeight;

      /* Calcluate the pointer to the Bits information */
      /* First skip over the header structure */
      lpBits = (LPSTR)(lpBitmap2 + 1);

      /* Skip the color table entries, if any */
      if (lpBitmap2->bcBitCount != 24)
	{
	  if (lpBitmap2->bcBitCount == 1)
	      fMono = fCheckMono(lpBits, FALSE);
	  lpBits += (1 << (lpBitmap2->bcBitCount)) * sizeof(RGBTRIPLE);
	}
    }
  else
    {
      Width = (WORD)lpBitmap1->biWidth;
      Height = (WORD)lpBitmap1->biHeight;

      /* Calcluate the pointer to the Bits information */
      /* First skip over the header structure */
      lpBits = (LPSTR)(lpBitmap1 + 1);

      /* Skip the color table entries, if any */
      if (lpBitmap1->biClrUsed != 0)
	{
	  if (lpBitmap1->biClrUsed == 2)
	      fMono = fCheckMono(lpBits, TRUE);
	  lpBits += lpBitmap1->biClrUsed * sizeof(RGBQUAD);
	}
      else
	{
	  if (lpBitmap1->biBitCount != 24)
	    {
	      if (lpBitmap1->biBitCount == 1)
		  fMono = fCheckMono(lpBits, TRUE);
	      lpBits += (1 << (lpBitmap1->biBitCount)) * sizeof(RGBQUAD);
	    }
	}
    }

  /* Create a bitmap */
  if (fMono)
      hbmS = CreateBitmap(Width, Height, 1, 1, (LPSTR)NULL);
  else
    {
      /* Create a color bitmap compatible with the display device */
      hDC = GetScreenDC();
      hbmS = CreateCompatibleBitmap(hDC, Width, Height);
      InternalReleaseDC(hDC);
    }

  /* Initialize the new bitmap by converting from PM format */
  if (hbmS != NULL)
      SetDIBits(hdcBits, hbmS, 0, Height, lpBits, 
                (LPBITMAPINFO)lpBitmap1, DIB_RGB_COLORS);

  GlobalUnlock(hBitmap);

  return(hbmS);
}


HANDLE	Helper_LoadCursorOrIcon(HANDLE	hRes,
					   LPCSTR   lpName,
					   WORD    type)
{
  HANDLE h;

  /* If we can't find the cursor/icon in the app, and this is a 2.x app, we
   * need to search into the display driver to find it. 
   */
  h = UT_LoadCursorIconBitmap(hRes, lpName, type);
  if (!h && hRes != hInstanceDisplay && (hRes && LOWORD(GetExpWinVer(hRes)) < VER))
    {
      h = UT_LoadCursorIconBitmap(hInstanceDisplay, lpName, type);
    }
  return(h);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadCursor() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HCURSOR API ILoadCursor(HINSTANCE hRes, LPCSTR lpName)
{
  return((HCURSOR)Helper_LoadCursorOrIcon(hRes, lpName, (WORD)RT_CURSOR));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadIcon() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HICON API ILoadIcon(HINSTANCE hRes, LPCSTR lpName)
{
  return((HICON)Helper_LoadCursorOrIcon(hRes, lpName, (WORD)RT_ICON));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StretchBitmap() -							    */
/*									    */
/*	This routine stretches a bitmap into another bitmap, 		    */
/*   and returns the stretched bitmap.			    		    */
/*--------------------------------------------------------------------------*/

HBITMAP FAR  StretchBitmap(iOWidth, iOHeight, iNWidth, iNHeight, hbmS,
		       byPlanes, byBitsPixel)

int    	iOWidth;
int	iOHeight;
int	iNWidth;
int	iNHeight;
HBITMAP	hbmS;
BYTE	byPlanes;
BYTE	byBitsPixel;

{
    register HBITMAP  hbmD;
    HBITMAP  hbmDSave;
    register HDC	     hdcSrc;




      if ((hdcSrc = CreateCompatibleDC(hdcBits)) != NULL)
	{
	  if ((hbmD = (HBITMAP)CreateBitmap(iNWidth, iNHeight, byPlanes, byBitsPixel, (LPINT)NULL)) == NULL)
	      goto GiveUp;

	  if ((hbmDSave = SelectObject(hdcBits, hbmD)) == NULL)
	      goto GiveUp;

	  if (SelectObject(hdcSrc, hbmS) != NULL)
	    {
	      /* NOTE: We don't have to save the bitmap returned from
	       * SelectObject(hdcSrc) and select it back in to hdcSrc,
	       * because we delete hdcSrc.
	       */
	      SetStretchBltMode(hdcBits, COLORONCOLOR);

	      StretchBlt(hdcBits, 0, 0, iNWidth, iNHeight, hdcSrc, 0, 0, iOWidth, iOHeight, SRCCOPY);

	      SelectObject(hdcBits, hbmDSave);

	      DeleteDC(hdcSrc);

	      return(hbmD);
	    }
	  else
	    {
GiveUp:
	      if (hbmD != NULL)
		  DeleteObject(hbmD);
	      DeleteDC(hdcSrc);
	      goto Step1;
	    }

	}
      else
	{
Step1:
	  return(NULL);
	}
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadOldBitmap() -							    */
/*									    */
/*   This loads bitmaps in old formats( Version 2.10 and below)		    */
/*--------------------------------------------------------------------------*/

HANDLE	LoadOldBitmap(HANDLE  hRes,
				LPCSTR	 lpName)

{
  int		   oWidth;
  int		   oHeight;
  BYTE		   planes;
  BYTE		   bitsPixel;
  WORD		   wCount;
  DWORD 	   dwCount;
  LPBITMAP	   lpBitmap;
  register HBITMAP hbmS;
  HBITMAP  	   hbmD;
  register  HBITMAP   hBitmap;
  BOOL		   fCrunch;

  if (hbmS = hBitmap = UT_LoadCursorIconBitmap(hRes, lpName, BMR_BITMAP))
    {
      lpBitmap = (LPBITMAP)LockResource(hBitmap);

      fCrunch = ((*(((BYTE FAR *)lpBitmap) + 1) & 0x0F) != BMR_DEVDEP);
      lpBitmap = (LPBITMAP)((BYTE FAR *)lpBitmap + 2);

      oWidth = lpBitmap->bmWidth;
      oHeight = lpBitmap->bmHeight;
      planes = lpBitmap->bmPlanes;
      bitsPixel = lpBitmap->bmBitsPixel;

      if (!(*(((BYTE FAR *)lpBitmap) + 1) & 0x80))
	{
	  hbmS = CreateBitmap(oWidth, oHeight, planes, bitsPixel,
		  (LPSTR)(lpBitmap + 1));
	}
      else
	{
	  hbmS = (HBITMAP)CreateDiscardableBitmap(hdcBits, oWidth, oHeight);
          if (hbmS)
            {
	      wCount = (((oWidth * bitsPixel + 0x0F) & ~0x0F) >> 3);
	      dwCount = wCount * oHeight * planes;
	      SetBitmapBits(hbmS, dwCount, (LPSTR)(lpBitmap + 1));
            }
	}

      GlobalUnlock(hBitmap);
      FreeResource(hBitmap);
      
      if (hbmS != NULL)
	{
	  if (fCrunch && ((64/oemInfo.cxIcon + 64/oemInfo.cyIcon) > 2))
	    {
	      /* Stretch the Bitmap to suit the device */
              hbmD = StretchBitmap(oWidth, oHeight, 
			   (oWidth * oemInfo.cxIcon/64), 
			   (oHeight * oemInfo.cyIcon/64), 
			   hbmS, planes, bitsPixel);

	      /* Delete the old bitmap */
	      DeleteObject(hbmS);

	      if (hbmD == NULL)
		return(NULL);    /* Some problem in stretching */
	      else
	        return(hbmD);	 /* Return the stretched bitmap */
	    }
	}
    }
  else
    {
       if (hRes && hRes != hInstanceDisplay && LOWORD(GetExpWinVer(hRes))<VER)
         {
           /* If we couldn't load the bitmap from the app, we need to try
	    * loading it from the display driver. Since the display driver may
	    * be 2.x or 3.0, we need to call loadbitmap again so it we handle
	    * the bitmap in the correct format.
	    */
           return(LoadBitmap(NULL, lpName));
         }
    }
  return(hbmS);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadBitmap() -							    */
/*									    */
/*  This routine decides whether the bitmap to be loaded is in old or       */
/*  new (DIB) format and calls appropriate handlers.			    */
/*									    */
/*--------------------------------------------------------------------------*/

HBITMAP API ILoadBitmap(HINSTANCE hRes, LPCSTR lpName)
{
    /* Check if the resource is to be taken from the display driver.  If so,
     * check the driver version; If the resource is to be taken from the
     * application, check the app version 
     */
    if (((hRes == NULL) && (oemInfo.DispDrvExpWinVer >= VER)) || 
	((hRes != NULL) && (LOWORD(GetExpWinVer(hRes)) >= VER)))
	return(LoadNewBitmap(hRes, lpName));
    else
	return(LoadOldBitmap(hRes, lpName));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_LoadStringOrError() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* NOTE: Passing a NULL value for lpch returns the string length. */

int  UT_LoadStringOrError(HANDLE       hInstance,
				     WORD	  wID, 
				     LPSTR	  lpBuffer, 
				     register int nBufferMax, 
				     LPCSTR	   ResType)

{
  HANDLE       hResInfo;
  HANDLE       hStringSeg;
  LPSTR	       lpsz;
  register int cch;

  /* Make sure the parms are valid. */
  if (!lpBuffer || (nBufferMax-- == 0))
      return(0);

  cch = 0;

  /* String Tables are broken up into 16 string segments.  Find the segment
   * containing the string we are interested in.
   */
  if (hResInfo = FindResource(hInstance, (LPSTR)((LONG)((wID >> 4) + 1)), ResType))
    {
        // Load that segment -- return on failure
        if (!(hStringSeg = LoadResource(hInstance, hResInfo)))
            goto LS_Failed;

      /* Lock the resource. */
      if (lpsz = (LPSTR)LockResource(hStringSeg))
	{
	  /* Move past the other strings in this segment. */
	  wID &= 0x0F;
	  while (TRUE)
	    {
	      cch = *((BYTE FAR *)lpsz++);
	      if (wID-- == 0)
		  break;
	      lpsz += cch;
	    }

	  /* Don't copy more than the max allowed. */
	  if (cch > nBufferMax)
	      cch = nBufferMax;

	  /* Copy the string into the buffer. */
	  LCopyStruct(lpsz, lpBuffer, cch);

	  GlobalUnlock(hStringSeg);

	  /* BUG: If we free the resource here, we will have to reload it
	   *	  immediately for many apps with sequential strings.
	   *	  Force it to be discardable however because non-discardable
	   *	  string resources make no sense.   Chip
	   */
	  GlobalReAlloc(hStringSeg, 0L,
			GMEM_MODIFY | GMEM_MOVEABLE | GMEM_DISCARDABLE);
	}
      else
        goto LS_Failed;
    }
  else
LS_Failed:
    UserLogError(DBF_WARNING, ERR_LOADSTR, "LoadString() failed");

  /* Append a NULL. */
  lpBuffer[cch] = 0;

  return(cch);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadString() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API ILoadString(hInstance, wID, lpBuffer, nBufferMax)

HINSTANCE    hInstance;
WORD	     wID;
LPSTR	     lpBuffer;
int	     nBufferMax;

{
#ifdef DEBUG
  DebugFillStruct(lpBuffer, nBufferMax);
#endif

  return(UT_LoadStringOrError(hInstance, wID, lpBuffer, nBufferMax, RT_STRING));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CrunchAndResize()  -						    */
/*	This Crunches the monochrome icons and cursors if required and 	    */
/*      returns the newsize of the resource after crunching.		    */
/*      This routine is also called to resize the monochrome AND mask of a  */
/*	color icon.							    */
/*  Parameters:								    */
/*	lpIcon: Ptr to the resource					    */
/*	fIcon : TRUE, if the resource is an icon. FALSE, if it is a cursor. */
/*	fCrunch : TRUE if resource is to be resized.	 	            */
/*	fSinglePlane: TRUE if only AND mask of a color icon is passed 	    */
/*                    through lpIcon         				    */
/*	fUseSysMetrics: Whether to use the icon/cursor values found in 	    */
/*		        oemInfo or not.			    		    */
/*  Returns:								    */
/*	The new size of the resource is returned.			    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD  CrunchAndResize(lpIcon, fIcon, fCrunch, fSinglePlane, fUseSysMetrics)

LPCURSORSHAPE	lpIcon;
BOOL		fIcon;
BOOL		fCrunch;
BOOL		fSinglePlane;
BOOL		fUseSysMetrics;


{
  WORD		size;
  register int	cx;
  register int	cy;
  int		oHeight;
  int		nHeight;
  int		iNewcbWidth;
  BOOL		bStretch;
  HBITMAP	hbmS;
  HBITMAP	hbmD;

  if(fUseSysMetrics)
    {
      if(fIcon)
        {
	  cx = oemInfo.cxIcon;
	  cy = oemInfo.cyIcon;
	}
      else
        {
	  cx = oemInfo.cxCursor;
	  cy = oemInfo.cyCursor;
	}
    }
  else
    {
      cx = lpIcon->cx;
      cy = lpIcon->cy;
    }

  if (fIcon)
    {
      lpIcon->xHotSpot = cx >> 1;
      lpIcon->yHotSpot = cy >> 1;
      if (fSinglePlane)
	{
	  /* Only the AND mask exists */
	  oHeight = lpIcon->cy;
	  nHeight = cy;
	}
      else
	{
	  /* Both AND ans XOR masks exist; So, height must be twice */
	  oHeight = lpIcon->cy << 1;
	  nHeight = cy << 1;
	}
    }
  else
    {
      oHeight = lpIcon->cy << 1;
      nHeight = cy << 1;
    }

  iNewcbWidth = ((cx + 0x0F) & ~0x0F) >> 3;
  size = iNewcbWidth * nHeight;

  if (fCrunch && ((lpIcon->cx != cx) || (lpIcon->cy != cy)))
    {
      if (!fIcon)
	{
	  lpIcon->xHotSpot = (lpIcon->xHotSpot * cx)/(lpIcon->cx);
	  lpIcon->yHotSpot = (lpIcon->yHotSpot * cy)/(lpIcon->cy);
	}

      /* To begin with, assume that no stretching is required */
      bStretch = FALSE;

      /* Check if the width is to be reduced */
      if (lpIcon->cx != cx)
	{
	    /* Check if a whole number ratio exists between lpIcon->cx and cx;
	     * If so, it is better to use CrunchX(). Else use StretchBlt().
	     * NOTE: CrunchX2() can handle just one crunching only.
	     */
	    if ((lpIcon->cx % cx == 0) && ((lpIcon->cx / cx) == 2))
	      {
		/* NOTE: (lpIcon->cx > cx) is implied by the above conditions */

		CrunchX2(lpIcon+1, lpIcon+1, lpIcon->cbWidth, oHeight);
		lpIcon->cx = cx;
		lpIcon->cbWidth = iNewcbWidth;
	      }
	    else
		/* Stretching the Width is necessary */
		bStretch = TRUE;
	}

      /* Check if the Height is to be reduced */
      if (lpIcon->cy != cy)
	{
	  /* Check if a whole number ratio exists between lpIcon->cy and cy;
	   * If so, it is better to use CrunchY().Else use StretchBlt().
	   */
	  if (lpIcon->cy % cy == 0)
	    {
	      /* NOTE: (lpIcon->cy > cy) is implied by the above conditions. */

	      /* Does not work if no crunch in vertical direction. */
	      CrunchY(lpIcon+1, lpIcon+1, lpIcon->cbWidth, oHeight, (lpIcon->cy / cy));
	      lpIcon->cy = cy;
	      oHeight = nHeight;
	    }
	  else
	      /* Stretching in Y direction is necessary */
	      bStretch = TRUE;
	}
	
      /* Check if stretching is necessary */
      if (bStretch)
	{
	  /* Create a monochrome bitmap with the icon/cursor bits */
	  if ((hbmS = CreateBitmap(lpIcon->cx, oHeight, 1, 1, (LPSTR)(lpIcon + 1))) == NULL)
	      return(NULL);

	  if ((hbmD = StretchBitmap(lpIcon->cx, oHeight, cx, nHeight, hbmS, 1, 1)) == NULL)
	    {
	      DeleteObject(hbmS);
	      return(NULL);
	    }

	  DeleteObject(hbmS);

	  lpIcon->cx = cx;
	  lpIcon->cy = cy;
	  lpIcon->cbWidth = iNewcbWidth;

	  GetBitmapBits(hbmD, (DWORD)size, (LPSTR)(lpIcon + 1));
	  DeleteObject(hbmD);
	}
    }

  return(size + sizeof(CURSORSHAPE));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadCursorIconHandler() -						    */
/*									    */
/*  This handles 2.x (and less) Cursors and Icons			    */
/*									    */
/*--------------------------------------------------------------------------*/

HGLOBAL CALLBACK LoadCursorIconHandler(hRes, hResFile, hResIndex)
HGLOBAL hRes;
HINSTANCE hResFile;
HRSRC	hResIndex;
{
  DWORD 	  wMemSize;
  HANDLE	  hTempRes;
  LPCURSORSHAPE   lpIcon;

  wMemSize = SizeofResource(hResFile, hResIndex);
  if (HIWORD(wMemSize))
      return NULL;

  /* Call kernel's resource handler instead of doing the stuff ourselves
   * because we use cached file handles that way. davidds
   */
  // For resources which are not preloaded, hRes will be NULL at this point.
  // For such cases, the default resource handler does the memory allocation
  // and returns a valid handle.
  // Fix for Bug #4257 -- 01/21/91 -- SANKAR
  //
  if (!(hTempRes = (*lpDefaultResourceHandler)(hRes, hResFile, hResIndex)))
      goto LoadCIFail;
  // We must use the handle returned by lpDefaultResourceHandler.
  hRes = hTempRes;

  /* We need to GlobalLock this resource to keep it from being discarded and
   * to keep lock counts correct in other function calls.
   */
  lpIcon = (LPCURSORSHAPE)GlobalLock(hRes);
  /* Unlock occurs in LCIH2 */
  if (LoadCursorIconHandler2(hRes,
      	                     (LPCURSORSHAPE)lpIcon, (WORD)wMemSize))
      return(hRes);


LoadCIFail:
  /* If the loading of the resource fails, we MUST discard the memory we
   * reallocated above, or kernel will simply globallock the thing on the
   * next call to LockResource(), leaving invalid data in the object.
   */
  GlobalDiscard(hRes);
  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadCursorIconHandler2() -						    */
/*									    */
/*  This handles all 2.x Cursors and Icons				    */
/*									    */
/*--------------------------------------------------------------------------*/

HANDLE LoadCursorIconHandler2(hRes, lpIcon, wMemSize)

register HANDLE hRes;
LPCURSORSHAPE	lpIcon;
register WORD	wMemSize;

{
  BOOL	    fCrunch;
  BOOL	    fIcon;
  WORD	    wNewSize;
  BOOL	    fStretchInXdirection;
  BOOL	    fStretchInYdirection;

  fIcon = (*(LPSTR)lpIcon == BMR_ICON);

  /* Is this a device dependant icon/cursor?. */
  fCrunch = (*((LPSTR)lpIcon+1) != BMR_DEVDEP);

  LCopyStruct((LPSTR)lpIcon+2, (LPSTR)lpIcon, wMemSize-2);

  fCrunch = fCrunch || (lpIcon->cx != (int)rgwSysMet[SM_CXICON]) ||
		       (lpIcon->cy != (int)rgwSysMet[SM_CYICON]);

  /* Only support monochrome cursors. */
  lpIcon->Planes = lpIcon->BitsPixel = 1;

  fStretchInXdirection = fStretchInYdirection = TRUE;  // Assume we need stretching.

  if(fIcon)
    {
      if((oemInfo.cxIcon > STD_ICONWIDTH) && (lpIcon->cx <= oemInfo.cxIcon))
	  fStretchInXdirection = FALSE; // No Need to stretch in X direction; 
      if((oemInfo.cyIcon > STD_ICONHEIGHT) && (lpIcon->cy <= oemInfo.cyIcon))
          fStretchInYdirection = FALSE; // No need to stretch in Y direction;
    }
  else
    {
      if((oemInfo.cxCursor > STD_CURSORWIDTH) && (lpIcon->cx <= oemInfo.cxCursor))
	  fStretchInXdirection = FALSE; // No need to stretch in X direction.
      if((oemInfo.cyCursor > STD_CURSORHEIGHT) && (lpIcon->cy <= oemInfo.cyCursor))
	  fStretchInYdirection = FALSE; // No need to stretch in Y direction.
    }    

  // Check if the Icon/Cursor needs to be stretched now or not
  if(!(fStretchInXdirection || fStretchInYdirection))
    {
      GlobalUnlock(hRes);
      return(hRes);
    }
  wNewSize = SizeReqd(fIcon, 1, 1, TRUE, 0, 0);

  /* Before we crunch, let us make sure we have a big enough resource. */
  if (fCrunch)
    {
      if (wNewSize > wMemSize)
    	{
          BOOL fIsDiscardable;

	  GlobalUnlock(hRes);
          fIsDiscardable = (BOOL)(GlobalFlags(hRes) & GMEM_DISCARDABLE);

          if (fIsDiscardable)
              /* Make this non discardable so that kernel will try to move
	       * this block when reallocing.  DavidDS 
	       */
              GlobalReAlloc(hRes, 0L, GMEM_MODIFY | GMEM_NODISCARD);

	  if (!GlobalReAlloc(hRes, (DWORD)wNewSize, 0))
            {
              /* So it gets discarded. Note that since the above realloc is
	       * less than 64K, the handle won't change. 
	       */
              if (fIsDiscardable)
                  GlobalReAlloc(hRes, 0L, GMEM_MODIFY | GMEM_DISCARDABLE);
	      return(NULL);
            }

          if (fIsDiscardable)
              /* So it gets discarded, only if it was originally discardable 
	       */
              GlobalReAlloc(hRes, 0L, GMEM_MODIFY | GMEM_DISCARDABLE);

	  if (!(lpIcon = (LPCURSORSHAPE)GlobalLock(hRes)))
	      return(NULL);
	  wMemSize = wNewSize;
    	}
    }

  wNewSize = CrunchAndResize(lpIcon, fIcon, fCrunch, FALSE, TRUE);

  GlobalUnlock(hRes);

  /* Has it already been resized? */
  if (wNewSize < wMemSize)
    {
      /* Make it an exact fit. */
      if (!GlobalReAlloc(hRes, (DWORD)wNewSize, 0))
          return(NULL);
    }

  return(hRes);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadDIBCursorHandler() -						    */
/*									    */
/*	This is called when a Cursor in DIB format is loaded		    */
/*      This converts the cursor into Old format and returns the handle     */
/*									    */
/*--------------------------------------------------------------------------*/

HGLOBAL CALLBACK LoadDIBCursorHandler(HGLOBAL hRes, HINSTANCE hResFile, HRSRC hResIndex)
{
  return(LoadDIBCursorIconHandler(hRes, hResFile, hResIndex, FALSE));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadDIBIconHandler() -						    */
/*									    */
/*	This is called when an Icon in DIB format is loaded		    */
/*      This converts the cursor into Old format and returns the handle     */
/*									    */
/*--------------------------------------------------------------------------*/

HGLOBAL CALLBACK LoadDIBIconHandler(HGLOBAL hRes, HINSTANCE hResFile, HRSRC hResIndex)
{
  return(LoadDIBCursorIconHandler(hRes, hResFile, hResIndex, TRUE));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StretchIcon() -					    		    */
/*	When this routine is called, lpIcon already has the monochrome	    */
/*  AND bitmap properly sized. This routine adds the color XOR bitmap at    */
/*  end of lpIcon and updates the header with the values of the color 	    */
/*  info(bitcount and Planes);						    */
/*	wOldSize : Contains the size of AND mask + CURSORSHAPE		    */
/*									    */
/*   Returns:  The new size ( Size of AND mask + XOR bitmap + CURSORSHAPE)  */
/*									    */
/*--------------------------------------------------------------------------*/

WORD  StretchIcon(lpIcon, wOldSize, hXORbitmap, fStretchToSysMetrics)

LPCURSORSHAPE	    lpIcon;
WORD		    wOldSize;
register HBITMAP    hXORbitmap;
BOOL		    fStretchToSysMetrics;

{
  WORD		    wCount;
  BITMAP	    bitmap;
  register HBITMAP  hNewBitmap;

  GetObject(hXORbitmap, sizeof(BITMAP), (LPSTR)&bitmap);

  if(fStretchToSysMetrics)
    {
      /* Do we need to resize things? */
      if ((oemInfo.cxIcon != bitmap.bmWidth) || (oemInfo.cyIcon != bitmap.bmHeight))
	{
      	  hNewBitmap = StretchBitmap(bitmap.bmWidth, bitmap.bmHeight,
				 oemInfo.cxIcon, oemInfo.cyIcon, hXORbitmap,
				 bitmap.bmPlanes, bitmap.bmBitsPixel);
      	  DeleteObject(hXORbitmap);

      	  if (hNewBitmap == NULL)
	      return(0);

      	  GetObject(hNewBitmap, sizeof(BITMAP), (LPSTR)&bitmap);
      	  hXORbitmap = hNewBitmap;
    	}
    }

  /* Update the Planes and BitsPixels field with the color values */
  lpIcon->Planes = bitmap.bmPlanes;
  lpIcon->BitsPixel = bitmap.bmBitsPixel;

  wCount = bitmap.bmWidthBytes * bitmap.bmHeight * bitmap.bmPlanes;
  GetBitmapBits(hXORbitmap, (DWORD)wCount, (LPSTR)((LPSTR)lpIcon + wOldSize));
  DeleteObject(hXORbitmap);

  return(wCount + wOldSize);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadDIBCursorIconHandler() -					    */
/*									    */
/*	This is called when a Cursor/Icon in DIB format is loaded	    */
/*      This converts the cursor/icon internal format and returns the 	    */
/*      handle     							    */
/*									    */
/*--------------------------------------------------------------------------*/

HGLOBAL  LoadDIBCursorIconHandler(HGLOBAL hRes, HINSTANCE hResFile, HRSRC hResIndex, BOOL fIcon)
{
  register HFILE fh = NULL;
  BOOL		bNew	= FALSE;
  WORD		wMemBlkSize;
  LPCURSORSHAPE lpCurSh;
  HANDLE	hTempRes;

  wMemBlkSize = (WORD)SizeofResource(hResFile, hResIndex);

#if 0
  if (!hRes)
    {
      if (!(hRes = AllocResource(hResFile, hResIndex, 0L)))
	  goto LoadDIBFail;
      fh = -1;
      bNew = TRUE;
    }

  while (!(lpCurSh = (LPCURSORSHAPE)GlobalLock(hRes)))
    {
      if (!GlobalReAlloc(hRes, (DWORD)wMemBlkSize, 0))
	  goto LoadDIBFail;
      else
	  fh = HFILE_ERROR;
    }

  if (fh)
    {
      fh = AccessResource(hResFile, hResIndex);
      if (fh != -1 && _lread(fh, (LPSTR)lpCurSh, wMemBlkSize) != 0xFFFF)
	  _lclose(fh);
      else
	{
	  if (fh != -1)
	      _lclose(fh);
	  GlobalUnlock(hRes);
	  goto LoadDIBFail;
	}
    }
#else
  /* Call kernel's resource handler instead of doing the stuff ourselves
   * because we use cached file handles that way. davidds
   */
  // For resources which are not preloaded, hRes will be NULL at this point.
  // For such cases, the default resource handler does the memory allocation
  // and returns a valid handle.
  // Fix for Bug #4257 -- 01/21/91 -- SANKAR
  if (!(hTempRes = lpDefaultResourceHandler(hRes, hResFile, hResIndex)))
      goto LoadDIBFail;
  // We must use the handle returned by lpDefaultResourceHandler.
  hRes = hTempRes;

  lpCurSh = (LPCURSORSHAPE)GlobalLock(hRes);
  if (!lpCurSh)
      goto LoadDIBFail;
#endif

  if (LoadDIBCursorIconHandler2(hRes, lpCurSh, wMemBlkSize, fIcon))
      return(hRes);

LoadDIBFail:
  /* if the loading of the resource fails, we MUST discard the memory we
   * reallocated above, or kernel will simply globallock the thing on the
   * next call to LockResource(), leaving invalid data in the object.
   */
  if (bNew)
      FreeResource(hRes);
  else
      GlobalDiscard(hRes);

  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadDIBCursorIconHandler2() -					    */
/*									    */
/*	This is called when a Cursor/Icon in DIB format is loaded	    */
/*      This converts the cursor/icon into Old format and returns the 	    */
/*      handle     							    */
/*									    */
/*  NOTE:  All cursors(always monochrome) and Monochrome Icons are treated  */
/*	   alike by this routine. Color Icons are treated as special case   */
/*	   determined by the local flag "fMono".			    */
/*									    */
/*--------------------------------------------------------------------------*/

HGLOBAL FAR LoadDIBCursorIconHandler2(HGLOBAL hRes, LPCURSORSHAPE lpCurSh, WORD wMemBlkSize, BOOL fIcon)
{
  HDC			hDC;
  BOOL			fMono	    = FALSE;
  WORD			Width;
  WORD			Height;
  WORD			wCount;
  WORD			BitCount;
  WORD			Planes;
  LPSTR 		lpBits;
  BITMAP		bitmap;
  HBITMAP		hBitmap;
  WORD			wNewSize;
  HBITMAP		hANDbitmap;
  HBITMAP		hXORbitmap;
  LPWORD		lpColorTable;
  LPBITMAPINFOHEADER	lpHeader;
  LPBITMAPCOREHEADER	lpHeader1   = 0;
  BOOL			fStretchToSysMetrics; 
  BOOL			fStretchInXdirection;
  BOOL			fStretchInYdirection;


  lpHeader = (LPBITMAPINFOHEADER)lpCurSh;

  if (!fIcon)
    {
      /* Skip over the cursor hotspot data in the first 2 words. */
      lpHeader = (LPBITMAPINFOHEADER)((LPSTR)lpHeader + 4);
    }

  if ((WORD)lpHeader->biSize == sizeof(BITMAPCOREHEADER))
    {
      /* This is an "old form" DIB.  This matches the PM 1.1 format. */
      lpHeader1 = (LPBITMAPCOREHEADER)lpHeader;

      Width = lpHeader1->bcWidth;
      Height = lpHeader1->bcHeight;
      BitCount = lpHeader1->bcBitCount;
      Planes = lpHeader1->bcPlanes;

      /* Calcluate the pointer to the Bits information */
      /* First skip over the header structure */
      lpColorTable = (LPWORD)(lpBits = (LPSTR)(lpHeader1 + 1));

      /* Skip the color table entries, if any */
      if (lpHeader1->bcBitCount != 24)
	{
	  if (lpHeader1->bcBitCount == 1)
	      fMono = fCheckMono(lpBits, FALSE);
	  lpBits += (1 << (lpHeader1->bcBitCount)) * sizeof(RGBTRIPLE);
	}
    }
  else
    {
      Width = (WORD)lpHeader->biWidth;
      Height = (WORD)lpHeader->biHeight;
      BitCount = lpHeader->biBitCount;
      Planes = lpHeader->biPlanes;

      /* Calcluate the pointer to the Bits information */
      /* First skip over the header structure */
      lpColorTable = (LPWORD)(lpBits = (LPSTR)(lpHeader + 1));

      /* Skip the color table entries, if any */
      if (lpHeader->biClrUsed != 0)
	{
	  if (lpHeader->biClrUsed == 2)
	      fMono = fCheckMono(lpBits, TRUE);
	  lpBits += lpHeader->biClrUsed * sizeof(RGBQUAD);
	}
      else
	{
	  if (lpHeader->biBitCount != 24)
	    {
	      if (lpHeader->biBitCount == 1)
		  fMono = fCheckMono(lpBits, TRUE);
	      lpBits += (1 << (lpHeader->biBitCount)) * sizeof(RGBQUAD);
	    }
	}
    }

  // By default Stretch the icon/cursor to the dimensions in oemInfo;
  // If this is FALSE, then the stretching will take place during DrawIcon();
  fStretchInXdirection = TRUE;
  fStretchInYdirection = TRUE;

  // Check if the Icon/Cursor needs to be stretched to the dimensions in 
  // oemInfo now or not. 
  if(fIcon)
    {
      if((oemInfo.cxIcon > STD_ICONWIDTH) && (Width <= (WORD)oemInfo.cxIcon))
	  fStretchInXdirection = FALSE; // No Need to stretch in X direction; 
      if((oemInfo.cyIcon > STD_ICONHEIGHT) && (Height <= (WORD)oemInfo.cyIcon))
          fStretchInYdirection = FALSE; // No need to stretch in Y direction;
    }
  else
    {
      if((oemInfo.cxCursor > STD_CURSORWIDTH) && (Width <= (WORD)oemInfo.cxCursor))
	  fStretchInXdirection = FALSE; // No need to stretch in X direction.
      if((oemInfo.cyCursor > STD_CURSORHEIGHT) && (Height <= (WORD)oemInfo.cyCursor))
	  fStretchInYdirection = FALSE; // No need to stretch in Y direction.
    }    

  fStretchToSysMetrics = fStretchInXdirection || fStretchInYdirection;

  if (fMono)
    {
      /* Create a bitmap */
      if (!(hBitmap = CreateBitmap(Width, Height, 1, 1, (LPSTR)NULL)))
	{
	  GlobalUnlock(hRes);
	  return(NULL);
	}

      /* Convert the DIBitmap format into internal format */
      SetDIBits(hdcBits, hBitmap, 0, Height, lpBits, (LPBITMAPINFO)lpHeader, DIB_RGB_COLORS);
      // Cursors/Icons in DIB format have a height twice the actual height.
      wNewSize = SizeReqd(fIcon, BitCount, Planes, fStretchToSysMetrics, Width, Height>>1);
    }
  else
    {
      /* The height is twice that of icons */
      Height >>= 1;
      if (lpHeader1)
	  lpHeader1->bcHeight = Height;
      else
	  lpHeader->biHeight = Height;

      /* Create the XOR bitmap Compatible with the current device */
      hDC = GetScreenDC();
      if (!(hXORbitmap = CreateCompatibleBitmap(hDC, Width, Height)))
	{
          InternalReleaseDC(hDC);
	  GlobalUnlock(hRes);
	  return(NULL);
	}
      InternalReleaseDC(hDC);

      /* Convert the DIBitmap into internal format */
      SetDIBits(hdcBits, hXORbitmap, 0, Height, lpBits, 
                (LPBITMAPINFO)lpHeader, DIB_RGB_COLORS);

      GetObject(hXORbitmap, sizeof(BITMAP), (LPSTR)(&bitmap));
      wNewSize = SizeReqd(fIcon, bitmap.bmBitsPixel, bitmap.bmPlanes,
      			  fStretchToSysMetrics, Width, Height);

      /* Create the monochrome AND bitmap */
      if (!(hANDbitmap = CreateBitmap(Width, Height, 1, 1, (LPSTR)NULL)))
	{
	  GlobalUnlock(hRes);
	  return(NULL);
	}

      /* Get the offset to the AND bitmap */
      lpBits += (((Width * BitCount + 0x1F) & ~0x1F) >> 3) * Height;

      /* Set the header with data for a monochrome bitmap */
      Planes = BitCount = 1;

      /* Set the color table for a monochrome bitmap */
      *lpColorTable++ = 0;
      *lpColorTable++ = 0xFF00;
      *lpColorTable   = 0xFFFF;

      if (lpHeader1)
	{
	  lpHeader1->bcWidth = Width;
	  lpHeader1->bcHeight = Height;
	  lpHeader1->bcPlanes = Planes;
	  lpHeader1->bcBitCount = BitCount;
	}
      else
	{
	  lpHeader->biWidth = Width;
	  lpHeader->biHeight = Height;
	  lpHeader->biPlanes = Planes;
	  lpHeader->biBitCount = BitCount;
	}

      SetDIBits(hdcBits, hANDbitmap, 0, Height, lpBits, 
                (LPBITMAPINFO)lpHeader, DIB_RGB_COLORS);
      hBitmap = hANDbitmap;
    }

  GetObject(hBitmap, sizeof(BITMAP), (LPSTR)&bitmap);

  if (fIcon)
    {
      lpCurSh->xHotSpot = 0;
      lpCurSh->yHotSpot = 0;
    }

  /* The following lines are replaced by a single functon call
   *
   * lpCurSh->cx = bitmap.bmwidth;
   * lpCurSh->cy = bitmap.bmHeight;
   * lpCurSh->cbWidth = bitmap.bmWidthBytes;
   * lpCurSh->Planes = bitmap.bmPlanes;
   * lpCurSh->BitsPixel = bitmap.bmBitsPixel;
   */

  LCopyStruct((LPSTR)&(bitmap.bmWidth), 
              (LPSTR)&(lpCurSh->cx), (sizeof(WORD)) << 2);

  /* Cursors in PM format have twice the actual height. */
  if (fMono)
      lpCurSh->cy = lpCurSh->cy >> 1;

  wCount = bitmap.bmWidthBytes * bitmap.bmHeight * bitmap.bmPlanes;

  lpBits = (LPSTR)(lpCurSh + 1);

  /* Copy the bits in Bitmap into the resource */
  GetBitmapBits(hBitmap, (DWORD)wCount, lpBits);

  /* Delete the bitmap */
  DeleteObject(hBitmap);


  /* Before crunching, let us make sure we have a big enough resource */
  if (wNewSize > wMemBlkSize)
    {
      BOOL fIsDiscardable;

      GlobalUnlock(hRes);

      fIsDiscardable = (BOOL)(GlobalFlags(hRes) & GMEM_DISCARDABLE);

       if (fIsDiscardable)
           /* Make this non discardable so that kernel will try to move this
	    * block when reallocing.  DavidDS 
	    */
           GlobalReAlloc(hRes, 0L, GMEM_MODIFY | GMEM_NODISCARD);

      if (!GlobalReAlloc(hRes, (DWORD)wNewSize, 0))
        {
          /* So it gets discarded. Note that since the above realloc is less
	   * than 64K, the handle won't change. 
	   */ 
          if (fIsDiscardable)
              GlobalReAlloc(hRes, 0L, GMEM_MODIFY | GMEM_DISCARDABLE);
	  return(NULL);
        }

      if (fIsDiscardable)
          /* So it gets discarded, only if it was originally discardable 
	   */
          GlobalReAlloc(hRes, 0L, GMEM_MODIFY | GMEM_DISCARDABLE);
      if (!(lpCurSh = (LPCURSORSHAPE)GlobalLock(hRes)))
	  return(NULL);

      wMemBlkSize = wNewSize;
    }

  wNewSize = CrunchAndResize(lpCurSh, fIcon, TRUE, !fMono, fStretchToSysMetrics);

  if (!fMono)
    {
      if (!(wNewSize = StretchIcon(lpCurSh, wNewSize, hXORbitmap, fStretchToSysMetrics)))
	{
	  GlobalUnlock(hRes);
	  return(NULL);
	}
    }

  GlobalUnlock(hRes);

  /* Does it need to be resized? */
  if (wNewSize < wMemBlkSize)
    {
      if (!GlobalReAlloc(hRes, (DWORD)wNewSize, 0))
	  return(NULL);
    }

  return(hRes);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadAccelerators() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HACCEL API ILoadAccelerators(HINSTANCE hInstance, LPCSTR lpszAccName)
{
    HRSRC hrl;

    hrl = FindResource(hInstance, lpszAccName, RT_ACCELERATOR);
    if (!hrl)
	return NULL;

    return (HACCEL)LoadResource(hInstance, hrl);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SizeReqd() -							    */
/*	This returns the size of an Icon or Cursor after it is stretched    */
/*  or crunched								    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD  SizeReqd(fIcon, BitCount, Planes, fUseSysMetrics, iWidth, iHeight)

BOOL	fIcon;
WORD	BitCount;
WORD	Planes;
BOOL	fUseSysMetrics;
int	iWidth;
int	iHeight;

{
  WORD	size;

  if(fUseSysMetrics)  //Use the dimensions in oemInfo; Else, use given dimensions
    {
      if(fIcon)
        {
          iWidth = oemInfo.cxIcon;
          iHeight = oemInfo.cyIcon;
	}
      else
        {
          iWidth = oemInfo.cxCursor;
          iHeight = oemInfo.cyCursor;
	}
    }

  size = (((iWidth*BitCount+0x0F) & ~0x0F) >> 3) * 
             iHeight * Planes;

  if ((BitCount == 1) && (Planes == 1))
      size <<= 1;
  else
      size += (((iWidth+0x0F) & ~0x0F) >> 3)*iHeight;

  return(size + sizeof(CURSORSHAPE));
}
