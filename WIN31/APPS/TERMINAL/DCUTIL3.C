/*===========================================================================*/
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*===========================================================================*/

#define NOLSTRING    TRUE  /* jtf win3 mod */
#include <windows.h>
#include "dcrc.h"
#include "dynacomm.h"
#include "video.h"

LOGFONT lfRequested;
VOID listFontSizes(BYTE *faceName, BYTE *sizeList, int maxSize);

/*---------------------------------------------------------------------------*/
/* offCursor() - Turn off terminal emulation cursor.                  [scf]  */
/*---------------------------------------------------------------------------*/

VOID offCursor ()
{
   if (activTerm)
   {
      cursorOn = cursorOn - 1;
      if (cursorOn == 0)
      {
         if (cursBlinkOn)
            toggleCursor(&cursorRect);
      }
      else
         if(cursorOn < 0)
            cursorOn = 0;
   }
}


/*---------------------------------------------------------------------------*/
/* onCursor() - Turn on the terminal emulation cursor.                [scf]  */
/*---------------------------------------------------------------------------*/

VOID onCursor ()
{
   if (activTerm)
   {
      cursorOn++;
      if (cursorOn == 1)
      {
         cursorTick = 1;
         rectCursor (&cursorRect);
         cursBlinkOn = FALSE;
         toggleCursor (&cursorRect);
      }
      else
         if (cursorOn > 1)
            cursorOn = 1;
   }
}


/*---------------------------------------------------------------------------*/
/* rectCursor() - Set the terminal cursor rectangle.                  [scf]  */
/*---------------------------------------------------------------------------*/

VOID rectCursor(theRect)                     /* mbbx 1.03 ... */
RECT  *theRect;
{
   if(activCursor > 0)
   {
      if(statusLine)
         theRect->top = statusRect.top + (STATUSRECTBORDER / 2);
      else
         theRect->top = (savTopLine - curTopLine + curLin) * chrHeight;

      theRect->bottom = theRect->top + chrHeight;
      if(trmParams.termCursor != ITMBLKCURSOR)
         theRect->top += ((3 * chrHeight) / 4);
      else
         theRect->top++; /* jtf terminal changed to make cursor smaller */

      if(statusLine || (attrib[curLin][LATTRIB] == LNORMAL))
      {
         theRect->left  = (curCol - curLeftCol) * chrWidth;
         theRect->right = theRect->left + chrWidth;
      }
      else
      {
         theRect->left  = curCol * chrWidth * 2 - curLeftCol * chrWidth;
         theRect->right = theRect->left + chrWidth * 2;
      }
   }
}


/*---------------------------------------------------------------------------*/
/* toggleCursor() - Toggle the terminal emulation cursor visible or not      */
/*---------------------------------------------------------------------------*/

VOID toggleCursor(theRect)
RECT *theRect;
{
   RECT  clientRect;

   if (activCursor > 0)
   {
      getPort();

      cursBlinkOn = !cursBlinkOn;
                                             /* mbbx 1.04: for lack of a better method... */
      if(xferFlag == XFRNONE)
      {
        if(theRect->top == statusRect.top + (STATUSRECTBORDER / 2))
            clipRect(&statusRect);
        else
            clipRect(&hTE.viewRect);
        InvertRect(thePort, (LPRECT) theRect);
      }

      releasePort();
   }
}


/*---------------------------------------------------------------------------*/
/* hideTermCursor                                                            */
/*---------------------------------------------------------------------------*/

VOID hideTermCursor ()
{
   if (activCursor == 1)
      offCursor ();
   activCursor--;
}

/*---------------------------------------------------------------------------*/
/* showTermCursor                                                            */
/*---------------------------------------------------------------------------*/

VOID showTermCursor ()
{
   activCursor++;
   if (activCursor == 1)
      onCursor ();
}


/*---------------------------------------------------------------------------*/
/* stripBlanks() - Purge unecessary CHFILL's for text file.            [scf] */
/*---------------------------------------------------------------------------*/

VOID stripBlanks (ptr, len)
LPBYTE ptr;
DWORD  *len;
{
   register int src;
   register int dst;
   unsigned int deltaLen;

   ptr[*len]     = NULL;                     /* Terminate for 'C'            */
   for (src = (int) *len; src > 0; src = dst - 1)
   {
      while ( (src > 0) && (ptr[src] != CR) ) /* jtf 3.11 fixed segmentation error */
         src--;
      dst = src - 1;
      while ((dst > 0) && (ptr[dst] == CHFILL) ) /* jtf 3.11 fixed segmentation error */
         dst--;
      dst++;
      deltaLen = src - dst;
      lmovmem (&ptr[src], &ptr[dst], (unsigned) (*len - src));
      *len -= (DWORD) deltaLen;
   }
   ptr[*len] = NULL;
}


/*---------------------------------------------------------------------------*/
/* loadTermFont() -                                                    [mbb] */
/*---------------------------------------------------------------------------*/

VOID loadTermFont(logFont)                   
LOGFONT  *logFont;
{
   HFONT       hOldFont;
   TEXTMETRIC  fontMetrics;
   int         ndx;

   hOldFont = hTE.hFont;

   if((hTE.hFont = CreateFontIndirect((LPLOGFONT) logFont)) != hOldFont)
   {
      getPort();
      SelectObject(thePort, hTE.hFont);
      GetTextMetrics(thePort, (TEXTMETRIC FAR *) &fontMetrics);
      releasePort();

      stdChrHeight = chrHeight = fontMetrics.tmHeight;
      stdChrWidth  = chrWidth  = fontMetrics.tmMaxCharWidth; 

      for(ndx = 0; ndx < 256; ndx += 1)
         vidCharWidths[ndx] = chrWidth;

      if(hOldFont != NULL)
      {
         DeleteObject(hOldFont);
         clearFontCache();
         resetEmul();
         if(!IsIconic(hItWnd))   
            sizeTerm(0L);
      }
   }
}



/*---------------------------------------------------------------------------*/
/* nextFontSize() -                                                    [mbb] */
/*---------------------------------------------------------------------------*/

short FAR PASCAL DCnextFontSize(lpLogFont, lpTextMetrics, FontType, lpData)
LPLOGFONT      lpLogFont;
LPTEXTMETRIC   lpTextMetrics;
short          FontType;
LPBYTE         lpData;
{
    /* 
        lpData[0] is number of sizes requested.  

        Since size value is BYTE, only accept sizes < 255.  
        Also observe old limitation >= 7.  
        Finally, size cannot exceed lpData[0]-1.

        Each size is placed at the index into lpData+1 equal to its 
        value (for easy sorting). Size buffer (lpData+1) is 
        assumed zeroed out on start.
    */

    if (lpLogFont->lfPitchAndFamily & FIXED_PITCH)
    {
        if (FontType & TRUETYPE_FONTTYPE)
        {
            if (lpData)
            {
                static BYTE cTTsizes[] = {7,8,9,10,11,12,14,15,16,17,20,22,24,28,36,48};
                int nSizeMax=min(sizeof(cTTsizes),lpData[0]), nSize;

                ++lpData;

                for (nSize=0; nSize < nSizeMax; ++nSize)
                    lpData[cTTsizes[nSize]] = cTTsizes[nSize];
            }

            lfRequested = *lpLogFont;
            lfRequested.lfHeight = trmParams.fontSize;
            lfRequested.lfWidth = 0;
            return FALSE;
        }
        else
        {
            if ((lpLogFont->lfHeight < 7) 
                || (lpLogFont->lfHeight > 255))
                /* out of range */
                return TRUE;

            if (lpData)
                if (lpLogFont->lfHeight > (lpData[0]-1))
                    /* also out of range */
                    return TRUE;

            if (lpLogFont->lfHeight == trmParams.fontSize)
            {
                lfRequested = *lpLogFont;

                if (lpData == NULL) // then logfont was all we wanted
                    return FALSE;
            }

            if (lpData)
                (lpData+1)[lpLogFont->lfHeight] = lpLogFont->lfHeight;

            return TRUE;
        }
    }

    return(TRUE);                             /* continue... */
}

/*---------------------------------------------------------------------------*/
/* listFontSizes() -                                                   [mbb] */
/*---------------------------------------------------------------------------*/

VOID listFontSizes(BYTE *faceName, BYTE *sizeList, int maxSize)
{
   FARPROC  lpFontProc;

   /* maxSize is number of bytes after sizeList+1 */
   if (sizeList)
      memset(sizeList+1, 0, *sizeList = maxSize);

   getPort();
   lpFontProc = MakeProcInstance((FARPROC) DCnextFontSize, hInst);
   EnumFonts(thePort, (LPSTR) faceName, lpFontProc, (sizeList == NULL) ? 0L : (LPSTR)sizeList);
   FreeProcInstance(lpFontProc);
   releasePort();
}


/*---------------------------------------------------------------------------*/
/* buildTermFont() -                                                   [mbb] */
/*---------------------------------------------------------------------------*/

VOID buildTermFont()                         /* mbbx 2.00: font selection... */
{
   LOGFONT  logFont;
   FARPROC  lpFontProc;

   logFont.lfHeight = lfRequested.lfHeight = 0;

   if((hTE.hFont != NULL) && (trmParams.fontSize > 0))
   {
      if(!strcmpi(trmParams.fontFace, "SYSTEM"))
         LoadString(hInst, STR_INI_FONTFACE, (LPSTR) trmParams.fontFace, sizeof(trmParams.fontFace));

      /* get lfRequested */
      listFontSizes(trmParams.fontFace, NULL, 0);
      logFont = lfRequested;
   }

   if(logFont.lfHeight == 0)
   /* then couldn't find requested font, let mapper find one close */
   {
      // logFont.lfHeight          = -trmParams.fontSize;
      logFont.lfHeight          = trmParams.fontSize;
      logFont.lfWidth           = 0;
      logFont.lfEscapement     = 0;
      logFont.lfOrientation    = 0;
      logFont.lfWeight         = 0; /* rjs bugs 017 -> 0 to 200 */
      logFont.lfItalic         = FALSE;
      logFont.lfUnderline      = FALSE;
      logFont.lfStrikeOut      = FALSE;
      logFont.lfCharSet        = DEFAULT_CHARSET;
      logFont.lfOutPrecision   = OUT_DEFAULT_PRECIS;
      logFont.lfClipPrecision  = CLIP_DEFAULT_PRECIS;
      logFont.lfQuality        = DEFAULT_QUALITY;
      logFont.lfPitchAndFamily = FF_DONTCARE | FIXED_PITCH;
      strcpy(logFont.lfFaceName, trmParams.fontFace);
   }

   loadTermFont(&logFont);
}


/*---------------------------------------------------------------------------*/
/* clearFontCache() -                                                  [mbb] */
/*---------------------------------------------------------------------------*/

VOID clearFontCache()                        /* mbbx 1.10 ... */
{
   int   ndx;

   for(ndx = 0; ndx < VID_MAXFONTCACHE; ndx += 1)
   {
      if(vidFontCache[ndx].hFont != NULL)
      {
         DeleteObject(vidFontCache[ndx].hFont);
         vidFontCache[ndx].hFont = NULL;
         vidFontCache[ndx].flags = 0;
      }
   }
}


/*---------------------------------------------------------------------------*/
/* calcDefaultAttrib() -                                               [jtf] */
/*---------------------------------------------------------------------------*/

VOID calcDefaultAttrib()                     /* mbbx 1.03 ... */
{
   int   ndx;

   for(ndx = 3; ndx < 32; ndx += 1)          /* skip NORMAL, BOLD, REVERSE */
   {
      if((ndx == ABLINK) || (ndx == AUNDERLINE) || (ndx == APROTECT))
         continue;

      if(vidAttr[ndx].flags & VID_CALCTEXT)
      {
         vidAttr[ndx].text[VID_RED]   = 0;
         vidAttr[ndx].text[VID_GREEN] = 0;
         vidAttr[ndx].text[VID_BLUE]  = 0;
      }

      if(vidAttr[ndx].flags & VID_CALCBKGD)
      {
         vidAttr[ndx].bkgd[VID_RED]   = 0;
         vidAttr[ndx].bkgd[VID_GREEN] = 0;
         vidAttr[ndx].bkgd[VID_BLUE]  = 0;
      }

      if(vidAttr[ndx].flags & VID_CALCATTR)
         vidAttr[ndx].flags &= (VID_CALCTEXT | VID_CALCBKGD | VID_CALCATTR);

      if(ndx & ABOLD)
      {
         if(vidAttr[ndx].flags & VID_CALCTEXT)
         {
            vidAttr[ndx].text[VID_RED]   = min(vidAttr[ndx].text[VID_RED]   + vidAttr[ABOLD].text[VID_RED], 255);
            vidAttr[ndx].text[VID_GREEN] = min(vidAttr[ndx].text[VID_GREEN] + vidAttr[ABOLD].text[VID_GREEN], 255);
            vidAttr[ndx].text[VID_BLUE]  = min(vidAttr[ndx].text[VID_BLUE]  + vidAttr[ABOLD].text[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCBKGD)
         {
            vidAttr[ndx].bkgd[VID_RED]   = min(vidAttr[ndx].bkgd[VID_RED]   + vidAttr[ABOLD].bkgd[VID_RED], 255);
            vidAttr[ndx].bkgd[VID_GREEN] = min(vidAttr[ndx].bkgd[VID_GREEN] + vidAttr[ABOLD].bkgd[VID_GREEN], 255);
            vidAttr[ndx].bkgd[VID_BLUE]  = min(vidAttr[ndx].bkgd[VID_BLUE]  + vidAttr[ABOLD].bkgd[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCATTR)
            vidAttr[ndx].flags |= (vidAttr[ABOLD].flags & VID_MASK);
      }

      if(ndx & AREVERSE)
      {
         if(vidAttr[ndx].flags & VID_CALCTEXT)
         {
            vidAttr[ndx].text[VID_RED]   = min(vidAttr[ndx].text[VID_RED]   + vidAttr[AREVERSE].text[VID_RED], 255);
            vidAttr[ndx].text[VID_GREEN] = min(vidAttr[ndx].text[VID_GREEN] + vidAttr[AREVERSE].text[VID_GREEN], 255);
            vidAttr[ndx].text[VID_BLUE]  = min(vidAttr[ndx].text[VID_BLUE]  + vidAttr[AREVERSE].text[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCBKGD)
         {
            vidAttr[ndx].bkgd[VID_RED]   = min(vidAttr[ndx].bkgd[VID_RED]   + vidAttr[AREVERSE].bkgd[VID_RED], 255);
            vidAttr[ndx].bkgd[VID_GREEN] = min(vidAttr[ndx].bkgd[VID_GREEN] + vidAttr[AREVERSE].bkgd[VID_GREEN], 255);
            vidAttr[ndx].bkgd[VID_BLUE]  = min(vidAttr[ndx].bkgd[VID_BLUE]  + vidAttr[AREVERSE].bkgd[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCATTR)
            vidAttr[ndx].flags |= (vidAttr[AREVERSE].flags & VID_MASK);
      }

      if(ndx & ABLINK)
      {
         if(vidAttr[ndx].flags & VID_CALCTEXT)
         {
            vidAttr[ndx].text[VID_RED]   = min(vidAttr[ndx].text[VID_RED]   + vidAttr[ABLINK].text[VID_RED], 255);
            vidAttr[ndx].text[VID_GREEN] = min(vidAttr[ndx].text[VID_GREEN] + vidAttr[ABLINK].text[VID_GREEN], 255);
            vidAttr[ndx].text[VID_BLUE]  = min(vidAttr[ndx].text[VID_BLUE]  + vidAttr[ABLINK].text[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCBKGD)
         {
            vidAttr[ndx].bkgd[VID_RED]   = min(vidAttr[ndx].bkgd[VID_RED]   + vidAttr[ABLINK].bkgd[VID_RED], 255);
            vidAttr[ndx].bkgd[VID_GREEN] = min(vidAttr[ndx].bkgd[VID_GREEN] + vidAttr[ABLINK].bkgd[VID_GREEN], 255);
            vidAttr[ndx].bkgd[VID_BLUE]  = min(vidAttr[ndx].bkgd[VID_BLUE]  + vidAttr[ABLINK].bkgd[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCATTR)
            vidAttr[ndx].flags |= (vidAttr[ABLINK].flags & VID_MASK);
      }

      if(ndx & AUNDERLINE)
      {
         if(vidAttr[ndx].flags & VID_CALCTEXT)
         {
            vidAttr[ndx].text[VID_RED]   = min(vidAttr[ndx].text[VID_RED]   + vidAttr[AUNDERLINE].text[VID_RED], 255);
            vidAttr[ndx].text[VID_GREEN] = min(vidAttr[ndx].text[VID_GREEN] + vidAttr[AUNDERLINE].text[VID_GREEN], 255);
            vidAttr[ndx].text[VID_BLUE]  = min(vidAttr[ndx].text[VID_BLUE]  + vidAttr[AUNDERLINE].text[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCBKGD)
         {
            vidAttr[ndx].bkgd[VID_RED]   = min(vidAttr[ndx].bkgd[VID_RED]   + vidAttr[AUNDERLINE].bkgd[VID_RED], 255);
            vidAttr[ndx].bkgd[VID_GREEN] = min(vidAttr[ndx].bkgd[VID_GREEN] + vidAttr[AUNDERLINE].bkgd[VID_GREEN], 255);
            vidAttr[ndx].bkgd[VID_BLUE]  = min(vidAttr[ndx].bkgd[VID_BLUE]  + vidAttr[AUNDERLINE].bkgd[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCATTR)
            vidAttr[ndx].flags |= (vidAttr[AUNDERLINE].flags & VID_MASK);
      }

      if(ndx & APROTECT)
      {
         if(vidAttr[ndx].flags & VID_CALCTEXT)
         {
            vidAttr[ndx].text[VID_RED]   = min(vidAttr[ndx].text[VID_RED]   + vidAttr[APROTECT].text[VID_RED], 255);
            vidAttr[ndx].text[VID_GREEN] = min(vidAttr[ndx].text[VID_GREEN] + vidAttr[APROTECT].text[VID_GREEN], 255);
            vidAttr[ndx].text[VID_BLUE]  = min(vidAttr[ndx].text[VID_BLUE]  + vidAttr[APROTECT].text[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCBKGD)
         {
            vidAttr[ndx].bkgd[VID_RED]   = min(vidAttr[ndx].bkgd[VID_RED]   + vidAttr[APROTECT].bkgd[VID_RED], 255);
            vidAttr[ndx].bkgd[VID_GREEN] = min(vidAttr[ndx].bkgd[VID_GREEN] + vidAttr[APROTECT].bkgd[VID_GREEN], 255);
            vidAttr[ndx].bkgd[VID_BLUE]  = min(vidAttr[ndx].bkgd[VID_BLUE]  + vidAttr[APROTECT].bkgd[VID_BLUE], 255);
         }

         if(vidAttr[ndx].flags & VID_CALCATTR)
            vidAttr[ndx].flags |= (vidAttr[APROTECT].flags & VID_MASK);
      }
   }
}


/*---------------------------------------------------------------------------*/
/* setDefaultAttrib() -                                                [jtf] */
/*---------------------------------------------------------------------------*/

VOID setDefaultAttrib(bLoad)                 /* mbbx 1.03 ... */
BOOL  bLoad;                                 /* mbbx 1.04 */
{
   BYTE  szSection[MINRESSTR], szKeyWord[MINRESSTR], szDefault[MINRESSTR];
   BYTE  work[16];
   int   text[3], bkgd[3];
   int   ndx;

   clearFontCache();                         /* mbbx 1.10: per jtfx */


   LoadString(hInst, STR_INI_COLORS, (LPSTR) szSection, MINRESSTR);
   LoadString(hInst, STR_INI_WINDOWTEXT, (LPSTR) szKeyWord, MINRESSTR);
   LoadString(hInst, STR_INI_TEXTCOLOR, (LPSTR) szDefault, MINRESSTR);
   GetProfileString((LPSTR) szSection, (LPSTR) szKeyWord, (LPSTR) szDefault, (LPSTR) work, 16-1);
   sscanf(work, "%d %d %d", text+0, text+1, text+2);

   LoadString(hInst, STR_INI_WINDOW, (LPSTR) szKeyWord, MINRESSTR);
   LoadString(hInst, STR_INI_BKGDCOLOR, (LPSTR) szDefault, MINRESSTR);
   GetProfileString((LPSTR) szSection, (LPSTR) szKeyWord, (LPSTR) szDefault, (LPSTR) work, 16-1);
   sscanf(work, "%d %d %d", bkgd+0, bkgd+1, bkgd+2);

   for(ndx = 0; ndx < 32; ndx += 1)
   {
      vidAttr[ndx].text[VID_RED]   = text[VID_RED];
      vidAttr[ndx].text[VID_GREEN] = text[VID_GREEN];
      vidAttr[ndx].text[VID_BLUE]  = text[VID_BLUE];
      vidAttr[ndx].bkgd[VID_RED]   = bkgd[VID_RED];
      vidAttr[ndx].bkgd[VID_GREEN] = bkgd[VID_GREEN];
      vidAttr[ndx].bkgd[VID_BLUE]  = bkgd[VID_BLUE];
      vidAttr[ndx].flags = VID_CALCATTR | VID_CALCBKGD | VID_CALCTEXT;
   }

   vidAttr[ANORMAL].flags    = 0;
   vidAttr[ABOLD].flags      = VID_BOLD;
   vidAttr[AREVERSE].flags   = VID_REVERSE;
   vidAttr[ABLINK].flags     = VID_BOLD;
   vidAttr[AUNDERLINE].flags = VID_UNDERLINE;
   vidAttr[APROTECT].flags   = VID_REVERSE;

   calcDefaultAttrib();
}


