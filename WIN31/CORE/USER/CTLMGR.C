/****************************************************************************/
/*									    */
/*  CTLMGR.C -								    */
/*									    */
/*	Control Management Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "dlgmgr.h"

#define CR	    13
#define LF	    10
#define DT_HFMTMASK 0x03
#define DT_VFMTMASK 0x0C

int cxTab;
int xLeft;
int cxMax;
int xsign;
int ysign;
int cxMaxDraw;
int cxChar;

#ifdef JAPAN
/*--------------------------------------------------------------------------*/
/*									    */
/*  KKIsJWordBreak() - Detects Japanese word breaking characters.	    */
/*									    */
/*  See DrawText() for more info.					    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL KKIsJWordBreak(lpch)
LPSTR lpch;
{
    PSTR   pch = szJWordBreak;
    WORD   ws, wd;

    ws = (WORD)*lpch;
    if (IsDBCSLeadByte(*lpch++))
	ws = (ws << 8) | (WORD)*lpch;
    while (*pch) {
	wd = (WORD)*pch;
 	if (IsDBCSLeadByte(*pch++))
	    wd = (wd << 8) | (WORD)*pch++;
	if (ws == wd)
	    return TRUE;
    }
    return FALSE;
}
#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetControlColor() : Sends WM_CTLCOLOR, validates result.                */
/*									    */
/*--------------------------------------------------------------------------*/

HBRUSH CALLBACK GetControlColor(HWND hwndParent, HWND hwndCtl, HDC hdc, WORD type)
{
    HBRUSH hbrush;

    hbrush = (HBRUSH)(DWORD)SendMessage(hwndParent, WM_CTLCOLOR, (WPARAM)(WORD)hdc,
                                        MAKELPARAM(hwndCtl, type));

    if (!IsGDIObject(hbrush))
    {
        DebugErr(DBF_ERROR, "Invalid HBRUSH returned by WM_CTLCOLOR message");
        hbrush = (HBRUSH)(DWORD)DefWindowProc(hwndParent, WM_CTLCOLOR,
                                              (WPARAM)(WORD)hdc,
                                              MAKELPARAM(hwndCtl, type));
    }

    return (hbrush);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetControlBrush() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HBRUSH CALLBACK GetControlBrush(HWND hwnd, HDC hdc, WORD type)

{
  register HWND hwndSend;

  if ((hwndSend = (TestwndPopup(hwnd) ? hwnd->hwndOwner : hwnd->hwndParent)) == NULL)
      hwndSend = hwnd;
  return(GetControlColor(hwndSend, hwnd, hdc, type));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SkipWord() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LPCSTR NEAR PASCAL SkipWord(LPCSTR lpch,
			   LPCSTR lpchEnd,
                           BOOL  fBreakSpace)

{
  register int ichNonWhite;

  /* ichNonWhite is used to make sure we always make progress. */
  ichNonWhite = 1;

  /* We must terminate this loop before lpch == lpchEnd, otherwise, we
   * gp fault during *lpch.
   * Fix for Bug #8975 -- 12/10/91 -- SANKAR -- 
   */
  while (lpch < lpchEnd)
    {
      switch (*lpch)
	{
	  case '\t':
	      return(lpch + ichNonWhite);

	  case CR:
	  case LF:
	      return(lpch);

	  case ' ':
	      if (fBreakSpace)
		  return(lpch + ichNonWhite);
	      /*** FALL THRU ***/

	  default:
#ifdef DBCS
#ifdef JAPAN
	      /* Since most Jpanese writing don't use space character
	       * to separate each word, we define each Kanji character
	       * as a word.
	       */
	      if (fBreakSpace && IsDBCSLeadByte(*lpch)) {
		  if (!ichNonWhite)
		      return lpch;
		  if (KKIsJWordBreak(lpch + 2))
		      return lpch + 2 + (IsDBCSLeadByte(lpch[2]) ? 2 : 1);
		  else
		      return lpch + 2;
	      }
#endif
	      lpch = AnsiNext(lpch);
#else
              /* Really old dbcs stuff which never got purged. davidds.
               * if (IsTwoByteCharPrefix(*lpch++))
	       * lpch++;
               */
              lpch++;

#endif
	      ichNonWhite = 0;
	}
    }

  return(lpch);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TabText() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL TabText(HDC          hdc,
                        register int cx,
                        int	     y,
			LPCSTR	     lpchStart,
			LPCSTR	     lpchEnd,
                        int	     format,
                        int          overHang,
                        BOOL	     fSkipPrefix)

{
  register int x;
  LPCSTR       lpch;
  char	       PrefixChar = CH_PREFIX;
  int	       cxPrefix = 0;
  BOOL	       fPrefix = FALSE;
  LONG	       result;
  LPCSTR       lpchStartTemp;

  if (!fSkipPrefix)
    {
      result = GetPrefixCount(lpchStart, (lpchEnd-lpchStart), NULL, 0);
      if (HIWORD(result))
	{
#if defined(JAPAN) || defined(KOREA)
	  /* Kanji Win has three shortcut prefixes...
	   */
	  int FAR PASCAL KKGetPrefixWidth();
	  cxPrefix = KKGetPrefixWidth(hdc,(LPSTR)lpchStart,(int)(lpchEnd-lpchStart)) - HIWORD(result) * overHang;
#else
	  cxPrefix = (int)GetTextExtent(hdc, &PrefixChar, 1)-overHang;
	  cxPrefix *= HIWORD(result);
#endif
	  fPrefix = TRUE;
	}
    }

  x = xLeft;
  if (format != -1)
    {
      if ((format & DT_HFMTMASK) != DT_LEFT)
	{
	  x = cxMax - 
              (TabText(hdc, 0, 0, lpchStart, lpchEnd, -1, overHang, 
		       fSkipPrefix));
	  if ((format & DT_HFMTMASK) == DT_CENTER)
	      x >>= 1;
	  x += xLeft;
	}
    }

  if (format == -1 || (format & DT_EXPANDTABS))
    {
      while (TRUE)
	{
	  lpchStartTemp = lpchStart;

	  /* Skip over any tabs. */
	  while (lpchStartTemp < lpchEnd)
	    {
	      if (*lpchStartTemp == '\t')
		  break;
#ifdef	DBCS
	      lpchStartTemp = AnsiNext(lpchStartTemp);
#else
	      lpchStartTemp++;
#endif
	    }
	  lpch = lpchStartTemp;

	  if (format != -1 && !(format & DT_CALCRECT))
	    {
	      if (fSkipPrefix)
		  PSTextOut(hdc, x + (cx * xsign), y, 
			    lpchStart, lpch - lpchStart);
	      else
		  PSMTextOut(hdc, x + (cx * xsign), y, 
			     lpchStart, lpch - lpchStart);
	    }

	  cx += (int)GetTextExtent(hdc, lpchStart, 
		                   lpch - lpchStart) - cxPrefix - overHang;

	  if (lpch >= lpchEnd)
	      break;

	  if (*lpch == '\t')
	    {
	      lpch++;

	      /* Add in .5 char width to round up to nearest char */
	      /* cxTab can be zero; So, check for it to avoid Divide-By-Zero.
	       * Fix for Bug #12272 -- SANKAR -- 08/22/91 --
	       */
	      if(cxTab)
	          cx = (((cx + (cxChar / 2)) / cxTab) + 1) * cxTab;
	    }
	  lpchStart = lpch;
	}
      /* We must add the 1 overhang for the whole string because there is
       * a overhang at the end of the string;
       * Fix for Bug #7922 --01-12-90-- SANKAR -- 
       */
      cx += overHang;
    }
  else
    {
      if (!(format & DT_CALCRECT))
	{
	  if (fSkipPrefix)
	      PSTextOut(hdc, x + (cx * xsign), y, lpchStart, 
		        lpchEnd - lpchStart);
	  else
	      PSMTextOut(hdc, x + (cx * xsign), y, lpchStart, 
		         lpchEnd - lpchStart);
	}
      /* 
       * When (Format != -1) AND (format != DT_EXPANDTABS)) cx was not 
       * calculated which resulted in Bug #4816; The following line fixes it.
       * Fix for Bug #4816 --SANKAR-- 09-29-89 --
       */
      cx += (int)GetTextExtent(hdc, lpchStart, 
		                   lpchEnd - lpchStart) - cxPrefix /* - overHang */ ;
      /* overHang should not be subtracted because there is one overhang at
       * the end of a line --SANKAR-- 01-12-90.
       */
    }

  /* Raid bug fix. Check that format != 1 before updating cxMaxDraw */
  if (cx > cxMaxDraw && format != -1)
      cxMaxDraw = cx;

  return(cx);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawText() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IDrawText(hdc, lpchText, cchText, lprc, format)

HDC    hdc;
LPCSTR	lpchText;
int    cchText;
RECT FAR* lprc;
WORD   format;

{
  register int cx;
  register int y;
  RECT	       rc;
  int	       cyLine;
  int	       ch;
  LPCSTR       lpchEnd;
  LPCSTR       lpch;
  LPCSTR       lpchLine;
  LPCSTR       lpchLineEnd;
  int	       yLine;
  BOOL	       fDrawLine;
  TEXTMETRIC   tm;
  DWORD        extView;
  DWORD        extPort;
  int	       cTabs = 8;
  DWORD	       dwCurrentPos;
  LPCSTR       lpchTextBegin;
  WORD	       wSaveFormat;

  lpchTextBegin = lpchText;	/* Save lpchText */
  wSaveFormat   = format;	/* Save format   */

  extView = GetViewportExt(hdc);
  extPort = GetWindowExt(hdc);

  /* Here is a really bad hack.... If DT_TABSTOP is set, we need to
   * interpret the high byte as the # of spaces between tabs.  This
   * means that we need to rip this value out now and set the high byte
   * to zeros.	It also means that specifying this option prevents any
   * other option whose bit resides in the upper byte.
   */
  if (format & DT_TABSTOP)
    {
      cTabs = HIBYTE(format);
      format &= 0xFF;
    }
  
  xsign = 1;
  if ((LOWORD(extView) ^ LOWORD(extPort)) & 0x8000)
      xsign = -1;

  ysign = 1;
  if ((HIWORD(extView) ^ HIWORD(extPort)) & 0x8000)
      ysign = -1;

  if (!(format & DT_NOCLIP))
    {
      rc = *lprc;
      SaveDC(hdc);
      IntersectClipRect(hdc, rc.left, rc.top, rc.right, rc.bottom);
    }

  /* Make these 0 in case we exit early. */
  yLine = cyLine = 0;

  /* cxMax is a count, so we want it positive always. */
  if ((cxMax = (lprc->right - lprc->left) * xsign) == 0)
      goto Exit;

  if (cchText == 0)
      goto Exit;

  if (cchText == -1)
      cchText = lstrlen(lpchText);

  /* Count variables are generally positive always, except where noted. */
  /* Check if it is SysFont AND the mapping mode is MM_TEXT;
   * Fix for Bug #8717 --02-01-90  --SANKAR--
   */
  if ((format & DT_INTERNAL) || IsSysFontAndDefaultMode(hdc))
    {
      /* Avoid GetTextMetrics for internal calls since they use sys font. 
       */
      tm.tmHeight = cySysFontChar;
      tm.tmExternalLeading = cySysFontExternLeading;
      tm.tmAveCharWidth = cxSysFontChar;
      tm.tmOverhang = cxSysFontOverhang;
    }
  else
      GetTextMetrics(hdc, &tm);

  /* cyLine will be signed, space hack. */
  cyLine = (tm.tmHeight + 
	    ((format & DT_EXTERNALLEADING) ? tm.tmExternalLeading : 0)) * 
	   ysign;

  /* cxTab will not be signed */
  cxTab = (cxChar = tm.tmAveCharWidth) * cTabs;
  xLeft = lprc->left;
  y = lprc->top;
  cxMaxDraw = cx = 0;

  lpchEnd = lpchText + cchText;
  if (format & DT_SINGLELINE)
    {
      switch (format & DT_VFMTMASK)
	{
	  case DT_BOTTOM:
	      y = lprc->bottom - tm.tmHeight * ysign;
	      break;

	  case DT_VCENTER:
	      y = lprc->top + ((lprc->bottom - y - tm.tmHeight*ysign) / 2);
	      break;
	}

      yLine = y;
      TabText(hdc, 0, y, lpchText, lpchEnd, format, tm.tmOverhang, 
	      format & DT_NOPREFIX);
      goto Exit;
    }

  yLine = y;
  lpchLine = lpchLineEnd = lpchText;
  fDrawLine = FALSE;

    /* To avoid getting into infinite loops, changed != to <= */
    /* Fix for Bug #13443  -- SANKAR -- 01/29/92 */
    while (lpchText < lpchEnd)
    {
        lpchLineEnd = lpch = SkipWord(lpchText, lpchEnd, (format & DT_WORDBREAK));
#ifdef DBCS
        /* Don't allow the string to end on a DBCS leadbyte,
        ** which would cause an infinite loop here.  English
        ** apps may have a graphics characters at the end of
        ** a string.
        */
        if (lpch > lpchEnd)
            break;
#endif
        /* Subtract the overhang immediately; Otherwise we will end up adding
        ** one overhang for every word in the string.
        ** Fixed by SANKAR --05-09-91--
        */
        cx = TabText(hdc, cx, 0, lpchText, lpch, -1, 
                     tm.tmOverhang, format & DT_NOPREFIX) - tm.tmOverhang;

        if ((format & DT_WORDBREAK) && ((cx + tm.tmOverhang) > cxMax) && (lpchText != lpchLine))
        {
            /* Skip space at end of word if there is one.   */
            /* We must not skip this blank for centered or right justtified;
            ** A part of the fix for Bug #11617 -- SANKAR -- 08/22/91 --
            */
            if (((format & DT_HFMTMASK) == DT_LEFT) && (*lpchText == ' '))
                lpchText++;
            lpchLineEnd = lpch = lpchText;
            fDrawLine = TRUE;
        }
        else
        {
            /* Don't do this if already at the end of the string. */
            if (lpch < lpchEnd)
            {
                if ((ch = *lpch) == CR || ch == LF)
                {
                    if ((++lpch < lpchEnd) && (*lpch == (char)(ch ^ (LF ^ CR))))
                        lpch++;
                    fDrawLine = TRUE;
		    /* Skip space at the begining of a new line */
		    if(((format & DT_HFMTMASK) == DT_LEFT) && 
		        (lpch <lpchEnd) &&  (*lpch == ' '))
		        lpch++;
                }
            }
        }

        /* Point at the beginning of the next word. */
        lpchText = lpch;
        if (fDrawLine)
        {
            /* Output current run if new line. */
            cx = 0;

            TabText(hdc, 0, yLine, lpchLine, lpchLineEnd, format,
                    tm.tmOverhang, format & DT_NOPREFIX);
            yLine = (y += cyLine);
            lpchLine = lpchLineEnd = lpchText;
            fDrawLine = FALSE;
            /* Let us check if the display goes out of the clip rect and if so
            ** let us stop here, as an optimisation;
            ** Fix for Bug #5552 --SANKAR-- 10-24-89;
            */
            if ((!(format & DT_CALCRECT)) &&    /* We don't need to calc rect? */
                (!(format & DT_NOCLIP)) &&      /* Must we clip the display ? */
                ((yLine*ysign) > (lprc->bottom*ysign))) /* Are we outside the rect? */
                break;    /* Let us quit this loop */
        }
    }

    TabText(hdc, 0, yLine, lpchLine, lpchLineEnd, format,
	        tm.tmOverhang, format & DT_NOPREFIX);

Exit:
  if (!(format & DT_NOCLIP))
    {
      /* RestoreDC will getback the old current position; But we want the
       * new Current position; So, save it and restore it.
       * Fix for Bug #6765 --SANKAR-- 11-30-89.
       */
      dwCurrentPos = GetCurrentPosition(hdc);	/* Save Current pos */
      RestoreDC(hdc, -1);
      MoveTo(hdc, LOWORD(dwCurrentPos), HIWORD(dwCurrentPos)); /* Restore the current pos */
    }

  /* If DT_CALCRECT, modify width and height of rectangle to include
   * all of the text drawn.
   */
  if (format & DT_CALCRECT)
    {
      lprc->right = lprc->left + cxMaxDraw * xsign;
      /* If the Width is more than what was provided, we have to redo all
       * the calculations, because now, the number of lines can be less now.
       * Fix for Bug #8947 --SANKAR-- 09/03/91 --
       */
      if(cxMaxDraw > cxMax)
          return(DrawText(hdc, lpchTextBegin, cchText, lprc, wSaveFormat));

      /* lprc->bottom = lprc->top + (yLine + cyLine) * ysign;*/
      /* Raid bug fix */

      /* yLine already contains the bottom co-ordinate with proper sign
       * So, no need to do ysign adjustment here!
       * A fix by SANKAR: Following line is replaced
       *  lprc->bottom = lprc->top + (yLine + cyLine - lprc->top) * ysign;
       */
       lprc->bottom = yLine + cyLine;
    }

  return(yLine + cyLine - lprc->top);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TabbedTextOutFindNextTab() -				            */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR _fastcall TabbedTextOutFindNextTab(LPCSTR lpstring, WORD cch)
/* effects: Scans forward in the string up to cch characters and returns the
 * number of characters up to but not including the next tab.
 */
{
  WORD count;

  if (!lpstring || !cch)
      return(0);

  count = cch;
  while (cch && *lpstring != '\t')
       {
#ifdef DBCS
         if(IsDBCSLeadByte(*lpstring))
             lpstring++,cch--;
#endif
         lpstring++;
         cch--;
       }

  return(count-cch);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TabTheTextOutForWimps() - 					            */
/*									    */
/*--------------------------------------------------------------------------*/
LONG CALLBACK TabTheTextOutForWimps(
	HDC            hdc,
	register int   x,
	int            y,
	LPCSTR	       lpstring,
	register int   nCount,                /* Count of chars in string */
	int            nTabPositions,         /* Count of tabstops in tabstop array */
	LPINT          lpintTabStopPositions, /* Tab stop positions in pixels */
	int	       iTabOrigin,	      /* Tab stops are with respect to this */
	BOOL           fDrawTheText)
/* effects: Outputs the tabbed text if fDrawTheText is TRUE and returns the
 * textextent of the tabbed text.
 */
{
  int        initialx = x;  /* Save the initial x value so that we can get 
	                       total width of the string */
  int        cch;
  long       textextent;
  int        pixeltabstop = 0;
  int        i;
  int	     cxCharWidth;
  int        cyCharHeight = 0;
  RECT       rc;
  BOOL       fOpaque = GetBkMode(hdc) == OPAQUE;
  
  if (!lpstring || !nCount)
      return(MAKELONG(0,0));

  /* Check if it is SysFont AND the mapping mode is MM_TEXT;
   * Fix made in connection with Bug #8717 --02-01-90  --SANKAR--
   */
  if (IsSysFontAndDefaultMode(hdc))
    {
      cxCharWidth  = cxSysFontChar;
      cyCharHeight = cySysFontChar;
    }
  else
    {
      cxCharWidth  = GetAveCharWidth(hdc);
      cyCharHeight = HIWORD(GetTextExtent(hdc, szOneChar, 1));
    }

  /* If no tabstop positions are specified, then use a default of 8 system
   * font ave char widths or use the single fixed tab stop.
   */
  if (!lpintTabStopPositions)
      pixeltabstop = 8*cxCharWidth;
  else
    {
      if (nTabPositions == 1)
        {
          pixeltabstop = lpintTabStopPositions[0];

          if (!pixeltabstop)
              pixeltabstop=1;
        }
    }

  rc.left = initialx;
  rc.top  = y;
  rc.bottom = rc.top+cyCharHeight;

  while(nCount)
    {
      cch = TabbedTextOutFindNextTab(lpstring, nCount);
      nCount = nCount - cch;

      if (!cch)
          textextent = MAKELONG(0, cyCharHeight);
      else
          textextent = GetTextExtent(hdc, lpstring, cch);

      if (fDrawTheText)
	{
          /*
	   * Output all text up to the tab (or end of string) and get its
	   * extent.
	   */
          /*TextOut(hdc, x, y, lpstring, cch);*/
          rc.right  = x+LOWORD(textextent);
          ExtTextOut(hdc,x, y, (fOpaque ? ETO_OPAQUE : 0), 
                     (LPRECT)&rc, lpstring, cch, 0L);
          rc.left   = rc.right;
        }
 
      if (!nCount)
          /*
	   * If we're at the end of the string, just return without bothering
	   * to calc next tab stop.
	   */
          return(MAKELONG(LOWORD(textextent)+(x-initialx),
                 HIWORD(textextent)));

      /*
       * Find the next tab position and update the x value.
       */
      if (pixeltabstop)
          x = (((x-iTabOrigin+LOWORD(textextent))/pixeltabstop)*pixeltabstop)+
		  pixeltabstop + iTabOrigin;
      else
        {
          x += LOWORD(textextent);
          for (i=0; i < nTabPositions; i++)
             {
               if (x < (lpintTabStopPositions[i] + iTabOrigin))
                 {
                   x = (lpintTabStopPositions[i] + iTabOrigin);
                   break;
                 }
             }
	  /* Check if all the tabstops set are exhausted; Then start using
	  ** default tab stop positions;
 	  */
	  if(i == nTabPositions)
	     {
		pixeltabstop = 8 * cxCharWidth;
		x = ((x - iTabOrigin)/pixeltabstop)*pixeltabstop + 
			pixeltabstop + iTabOrigin;
	     }
        }

       /*
        * Skip over the tab and the characters we just drew.
        */
       lpstring += (cch+1);
       nCount--; /* Skip over tab */
       if (!nCount && fDrawTheText)
	 {
           /* This string ends with a tab. We need to opaque the rect
              produced by this tab... */
           rc.right  = x;
           ExtTextOut(hdc, rc.left, rc.top, ETO_OPAQUE, 
                      (LPRECT)&rc, "", 0, 0L);
         }
    }

  return(MAKELONG((x-initialx), HIWORD(textextent)));
}


LONG API ITabbedTextOut(hdc, x, y, lpstring, nCount, nTabPositions,
                              lpintTabStopPositions, iTabOrigin)
HDC            hdc;
int            x;
int            y;
LPCSTR	       lpstring;
int            nCount;        /* Count of chars in string */
int            nTabPositions; /* Count of tabstops */
LPINT          lpintTabStopPositions;
int	       iTabOrigin;    /* Tab stops are with respect to this */
{
  return	
   (TabTheTextOutForWimps(hdc, x, y, lpstring, nCount,
                        nTabPositions,
                        lpintTabStopPositions,
			iTabOrigin,
                        TRUE));
}


DWORD API IGetTabbedTextExtent(hdc, lpstring, nCount, nTabPositions,
                                    lpintTabStopPositions)
HDC            hdc;
LPCSTR	       lpstring;
int            nCount;        /* Count of chars in string */
int            nTabPositions; /* Count of tabstops */
LPINT          lpintTabStopPositions;
{
  return(TabTheTextOutForWimps(hdc, 0, 0, lpstring, nCount,
                               nTabPositions,
                               lpintTabStopPositions,
			       0,
                               FALSE));
}
