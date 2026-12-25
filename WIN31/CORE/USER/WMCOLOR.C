/****************************************************************************/
/*									    */
/*  WMCOLOR.C - 							    */
/*									    */
/*	Color Handling Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"



#ifdef NEVER
/* Internal function removed and migrated over to sysparams info */
/*--------------------------------------------------------------------------*/
/*									    */
/*  SetGridGranularity() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL SetGridGranularity(wGridGran)

WORD	wGridGran;

{
  cxyGranularity = max(wGridGran * 8, 1);
}
#endif


void NEAR PASCAL RecolorDeskPattern(HBITMAP hbmDesktopPattern)
/* effects: Remakes the desktop pattern (if it exists) so that it uses the new
 * system colors. 
 */
{
  HBITMAP hbmMem     = NULL;
  HDC	  hdcScreen;
  HDC	  hdcMemSrc;
  HDC	  hdcMemDest = NULL;
  HBITMAP hbmOldDesk;
  HBITMAP hbmOldMem;
  HBRUSH  hBrushTemp;

  if (hbmDesktopPattern)
    {
      /* Redo the desktop pattern in the new colors. */
      hdcScreen = GetScreenDC();

      if ((hdcMemSrc  = CreateCompatibleDC(hdcScreen)) &&
	  (hbmOldDesk = SelectObject(hdcMemSrc, hbmDesktopPattern)) &&
	  (hdcMemDest = CreateCompatibleDC(hdcScreen)) &&
	  (hbmMem = CreateCompatibleBitmap(hdcScreen, 
				     CXYDESKPATTERN, CXYDESKPATTERN)) &&
	  (hbmOldMem = SelectObject(hdcMemDest, hbmMem)))
	{
	  SetTextColor(hdcMemDest, sysColors.clrDesktop);
	  SetBkColor(hdcMemDest, sysColors.clrWindowText);
	  BitBlt(hdcMemDest, 0, 0, CXYDESKPATTERN, CXYDESKPATTERN, 
		 hdcMemSrc, 0, 0, SRCCOPY);

          hBrushTemp = CreatePatternBrush(hbmMem);
          if (hBrushTemp)
            {
              if (sysClrObjects.hbrDesktop)
                {
                  MakeObjectPrivate(sysClrObjects.hbrDesktop, FALSE);
                  DeleteObject(sysClrObjects.hbrDesktop);
                }
	      sysClrObjects.hbrDesktop = hBrushTemp;
              MakeObjectPrivate(sysClrObjects.hbrDesktop, TRUE);
              SetObjectOwner(sysClrObjects.hbrDesktop, hInstanceWin);
            }
	}

      InternalReleaseDC(hdcScreen);
      if (hdcMemSrc)
        {
          if (hbmOldDesk)
              SelectObject(hdcMemSrc, hbmOldDesk);
	  DeleteDC(hdcMemSrc);
          if (hdcMemDest)
            {
              if (hbmMem)
                {
                  if (hbmOldMem)
                      SelectObject(hdcMemDest, hbmOldMem);
	          DeleteObject(hbmMem);
                }

	      DeleteDC(hdcMemDest);
            }
        }
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SetDeskPattern() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#define MAXPATLEN	(CXYDESKPATTERN*5)

// The following is exported to be compatible with the 3.0 control panel
// which was making calls to this; But under, Win3.1, we introduced a 
// parameter;
BOOL API OldSetDeskPattern()
{
  DebugErr(DBF_ERROR, "Obsolete function SetDeskPattern called: use SystemParametersInfo");
  return(SetDeskPattern((LPSTR)(LONG)-1));
}

BOOL FAR SetDeskPattern(LPSTR lpszPattern)

{
  LPSTR 	p;
  int		i;
  WORD		val;
  char		szNone[20];
  char		szDesktop[20];
  char		szDeskPattern[20];
  char		szPatterns[20];
  char		rgchValue[MAXPATLEN];
  WORD		rgBits[CXYDESKPATTERN];
  HBRUSH        hBrushTemp;

  /* Get rid of the old bitmap (if any). */
  if (hbmDesktop)
    {
      DeleteObject(hbmDesktop);
      hbmDesktop = NULL;
    }

  if (lpszPattern != (LPSTR)(LONG)-1) //Check if a pattern is passed via lpszPattern
    {
      // Yes! Then use that pattern;
      p = lpszPattern;
      goto  GotThePattern;
    }
  // Else, pickup the pattern selected in WIN.INI.
  LoadString(hInstanceWin, STR_DESKTOP, szDesktop, sizeof(szDesktop));
  LoadString(hInstanceWin, STR_DESKPATTERN, szDeskPattern, sizeof(szDeskPattern));

  /* Get the "DeskPattern" string from WIN.INI's [Desktop] section. */
  if (!GetProfileString(szDesktop,
			szDeskPattern,
			szNullString,
			rgchValue, MAXPATLEN))
      return(FALSE);

  LoadString(hInstanceWin, STR_PATTERNS, szPatterns, sizeof(szPatterns));
  LoadString(hInstanceWin, STR_NONE, szNone, sizeof(szNone));

  p = (LPSTR)rgchValue;

GotThePattern:
  /* Was a Desk Pattern selected? */
  if (!p  || !(*p) || !lstrcmpi(p, szNone))
    {
      hBrushTemp = CreateSolidBrush(sysColors.clrDesktop);
      if (hBrushTemp)
        {
          if (sysClrObjects.hbrDesktop)
            {
              MakeObjectPrivate(sysClrObjects.hbrDesktop,FALSE);
              DeleteObject(sysClrObjects.hbrDesktop);
            }

          sysClrObjects.hbrDesktop = hBrushTemp;
          SetObjectOwner(sysClrObjects.hbrDesktop, hInstanceWin);
          MakeObjectPrivate(sysClrObjects.hbrDesktop, TRUE);
        }
      goto SDPExit;
    }


  /* Get eight goups of numbers seprated by non-numeric characters. */
  for (i=0; i < CXYDESKPATTERN; i++)
    {
      val = 0;

      /* Skip over any non-numeric characters, check for null EVERY time. */
      while (*p && !(*p >= '0' && *p <= '9'))
          p++;

      /* Get the next series of digits. */
      while (*p >= '0' && *p <= '9')
          val = val*10 + *p++ - '0';

      rgBits[i] = val;
    }

  hbmDesktop = CreateBitmap(CXYDESKPATTERN, CXYDESKPATTERN, 1, 1,
                            (LPSTR)rgBits);

  if (!hbmDesktop)
      return(FALSE);

  SetObjectOwner(hbmDesktop, hInstanceWin);
//  GDIMoveBitmap(hbmDesktop);

  RecolorDeskPattern(hbmDesktop);

SDPExit:
  /* Notify everyone that the colors have changed. */
  SendMessage(HWND_BROADCAST, WM_SYSCOLORCHANGE, 0, 0L);

  /* Update the entire screen. */
  RedrawScreen();

  return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetChangedColors() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

#ifdef FASTFRAME

WORD NEAR _fastcall GetChangedColors(int iIndex)
{
  switch(iIndex)
    {
      case COLOR_ACTIVEBORDER:
          return(FC_ACTIVEBORDER);
      case COLOR_INACTIVEBORDER:
          return(FC_INACTIVEBORDER);
      case COLOR_ACTIVECAPTION:
          return(FC_ACTIVECAPTION);
      case COLOR_INACTIVECAPTION:
          return(FC_INACTIVECAPTION);
      case COLOR_WINDOWFRAME:
      	  return(FC_WINDOWFRAME);
    }
}
#endif  /* FASTFRAME */

/*--------------------------------------------------------------------------*/
/*									    */
/*  SetSysColors() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API ISetSysColors(ccolor, picolor, pcolor)

int	 ccolor;
CONST int FAR  *picolor;
CONST DWORD FAR *pcolor;

{
  register int i;
  register int index;
  LONG	       color;
  HBRUSH       hBrushOld;
#ifdef FASTFRAME
  WORD	       wFrameColorsChanged = 0;
#endif  /* FASTFRAME */

#ifdef DEBUG
  BOOL         fRip = FALSE;
#endif

  for (i=ccolor; i-- != 0; )
    {
      color = *pcolor++;
      index = *picolor++;

      if (index >= CSYSCOLORS)
        {
#ifdef DEBUG
          if (!fRip)
            {
              fRip = TRUE;
              DebugErr(DBF_ERROR, "Invalid color index.");
            }
#endif
	  continue;
        }

      /* Force solid colors for certain window elements. */
      switch (index)
	{
	  case COLOR_WINDOWFRAME:
	  case COLOR_WINDOWTEXT:
	  case COLOR_MENU:
	  case COLOR_MENUTEXT:
	  case COLOR_CAPTIONTEXT:
	  case COLOR_INACTIVECAPTIONTEXT:
          case COLOR_BTNTEXT:
          case COLOR_WINDOW:
          case COLOR_HIGHLIGHT:
          case COLOR_HIGHLIGHTTEXT:
              color = GetNearestColor(hdcBits, color);
              break;
          case COLOR_SCROLLBAR:
              if (color == RGB(224,224,224))
                  color |= 0x10000000;      /* Slime hack - FIX 3.1 */
	}

      /* Preserve the old brush in case we can't create the new one. 
       */
      hBrushOld = ((HBRUSH *)&sysClrObjects)[index];

      /* Special case black & white since the stock objects are much faster to
       * deal with.  
       */
      if (color == 0L)
	  ((HBRUSH *)&sysClrObjects)[index] = hbrBlack;
      else
	{
	  if (color == 0x00FFFFFFL)
	      ((HBRUSH *)&sysClrObjects)[index] = hbrWhite;
	  else
            {
              ((HBRUSH *)&sysClrObjects)[index] = CreateSolidBrush(color);
              if (!((HBRUSH *)&sysClrObjects)[index])
                {
                  /* Since we couldn't create the new brush, preserve the old
		   * color and old brush. 
		   */
	          ((HBRUSH *)&sysClrObjects)[index] = hBrushOld;
                  hBrushOld = NULL;
                  color = ((LONG *)&sysColors)[index];
                }
              else
                {
                  SetObjectOwner(((HBRUSH *)&sysClrObjects)[index], hInstanceWin);
                  MakeObjectPrivate(((HBRUSH *)&sysClrObjects)[index], TRUE);
                }
            }
	}

      if (hBrushOld)
        {
          MakeObjectPrivate((HANDLE)hBrushOld, FALSE);
	  DeleteObject((HANDLE)hBrushOld);
#ifdef FASTFRAME
	  /* Check if we need to reset the colors of Frame bitmaps */
	  /* We will do it only if there is a change
	   * of color and if the bitmaps already exist */
	  if((((LONG *)&sysColors)[index] != color) && fFastFrame)
	      wFrameColorsChanged |= GetChangedColors(index);
#endif  /* FASTFRAME */
	}

      ((LONG *)&sysColors)[index] = color;
    }

#ifdef FASTFRAME
  /* If the bitmaps don't exist, then try to create them again */
  if (fFastFrame)
    {
      if(wFrameColorsChanged)
	{  
	  /* Based on the colors changed, create/delete the frame bitmaps */
	  if(!UpdateFrameBitmaps(wFrameColorsChanged))
	      goto Recreation_Failed;

	  /* Recolor the Frame Bitmaps based on the color changes */
	  if(!RecolorFrameBitmaps(wFrameColorsChanged))
	    {
Recreation_Failed:
	      /* So delete the frame bitmaps and free some memory */
	      DeleteFrameBitmaps(FB_HORZ, FB_CAPTION);
	      fFastFrame = FALSE;   /* Don't use frame bitmaps anymore */
	      Frame.clBorderWidth = 0;  /* This will allow creation of bitmaps
	      	        	    * later if memory allows */
	    }
	}
    }
  else	/* Attempt to create FastFrame bitmaps */
    {
      fFastFrame = RecreateFrameBitmaps();
    }
#endif  /* FASTFRAME */

  RecolorDeskPattern(hbmDesktop);

  /* Notify everyone that the colors have changed. */
  SendMessage(HWND_BROADCAST, WM_SYSCOLORCHANGE, 0, 0L);

  /* Just redraw the entire screen.  Trying to just draw the parts
   * that were changed isn't worth it, since Control Panel always
   * resets every color anyway.
   *
   * Anyway, it could get messy, sending apps NCPAINT messages without
   * accumulating update regions too.
   */
  RedrawScreen();
}
