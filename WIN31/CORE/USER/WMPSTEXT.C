/****************************************************************************/
/*									    */
/*  WMPSTEXT.C -							    */
/*									    */
/*	(Pointer safe) Text Management Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetPrefixCount() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This routine returns the count of accelerator mnemonics and the
 * character location (starting at 0) of the character to underline.
 * A single CH_PREFIX character will be striped and the following character
 * underlined, all double CH_PREFIX character sequences will be replaced by
 * a single CH_PREFIX (this is done by PSMTextOut).  This routine is used
 * to determine the actual character length of the string that will be
 * printed, and the location the underline should be placed.  Only
 * cch characters from the input string will be processed.  If the lpstrCopy
 * parameter is non-NULL, this routine will make a printable copy of the
 * string with all single prefix characters removed and all double prefix
 * characters collapsed to a single character.	If copying, a maximum
 * character count must be specified which will limit the number of
 * characters copied.
 *
 * The location of the single CH_PREFIX is returned in the low order
 * word, and the count of CH_PREFIX characters that will be striped
 * from the string during printing is in the hi order word.  If the
 * high order word is 0, the low order word is meaningless.  If there
 * were no single prefix characters (i.e. nothing to underline), the
 * low order word will be -1 (to distinguish from location 0).
 *
 * In Kanji versions, the high byte of the low word contains the value
 * 0x0F if the low byte of the low word specifies the position of a
 * double underscore.  Also, if copying, tests for KANJI1, KANJI2 and
 * KANJI3 characters and copies/ignores depending upon the value of
 * KanjiMenuMode.
 *
 * These routines assume that there is only one single CH_PREFIX character
 * in the string.
 */

LONG FAR PASCAL GetPrefixCount(lpstr, cch, lpstrCopy, copycount)

LPCSTR	      lpstr;
register int cch;
LPSTR	     lpstrCopy;
int	     copycount;

{
  register int chprintpos = 0;	 /* Num of chars that will be printed	    */
  int	       chcount = 0;	 /* Num of prefix chars that will be removed*/
  int	       chprefixloc = -1; /* Pos (in printed chars) of the prefix    */
  char	       ch;

  /* If not copying, use a large bogus count... */
  if (!lpstrCopy)
      copycount = 32767;

  while (*lpstr != NULL && (cch-- > 0) && copycount--)
    {
      /* Is this guy a prefix character ? */
      if ((ch = *lpstr++) == CH_PREFIX)
	{
	  /* Yup - increment the count of characters removed during print. */
	  chcount++;

	  /* Is the next also a prefix char? */
	  if (*lpstr != CH_PREFIX)
	      /* Nope - this is a real one, mark its location. */
	      chprefixloc = chprintpos;
	  else
	    {
	      /* yup - simply copy it if copying. */
	      if (lpstrCopy)
		  *(lpstrCopy++) = CH_PREFIX;
	      cch--;
	      lpstr++;
	      chprintpos++;
	    }
	}
      else
#if defined(JAPAN) || defined(KOREA)
      if (ch == CH_ENGLISHPREFIX)
	{
	  chcount++;
	  if (KanjiMenuMode == KMM_ENGLISH)
	      chprefixloc = chprintpos;
	  else
	    {
	      /* bypass next character (English mnemonic) */
	      lpstr++;
	      chcount++;
	      cch--;
	    }
	  continue;
	}
      else if (ch == CH_KANJIPREFIX)
	{
	  chcount++;
	  if (KanjiMenuMode == KMM_KANJI)
	      chprefixloc = chprintpos;
	  else
	    {
	      /* bypass next character (Kanji mnemonic) */
	      lpstr++;
	      chcount++;
	      cch--;
#ifdef KOREA
	      /* Hangeul mnemonics are double-byte */
	      lpstr++;
	      chcount++;
	      cch--;
#endif
	    }
	  continue;
	}
      else
#endif
	{
	  /* Nope - just inc count of char. that will be printed */
#ifdef DBCS				/* masas : 90-4-26 */
          if (IsDBCSLeadByte(ch)){
              chprintpos++;
              if(lpstrCopy)
                  *(lpstrCopy++)=ch;
              ch=*lpstr++;
          }
#endif
	  chprintpos++;
	  if (lpstrCopy)
	      *(lpstrCopy++) = ch;
	}
    }

  if (lpstrCopy)
      *(lpstrCopy) = NULL;

  return(MAKELONG(chprefixloc, chcount));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PSMTextOut() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL PSMTextOut(hdc, xLeft, yTop, lpsz, cch)

register HDC hdc;
register int xLeft;
int	     yTop;
LPCSTR	      lpsz;
int	     cch;
/* effects: Outputs the text and puts an _ below the character with an &
before it. Note that this routine isn't used for menus since menus have their
own special one so that it is specialized and faster... */
{
  int	     cx;
  LONG       textsize;
  LONG	     result;
  LONG       color;
  char	     menuStr[256];
  TEXTMETRIC textMetric;
  RECT       rc;

  result = GetPrefixCount(lpsz, cch, menuStr, sizeof(menuStr));

  if (cch > sizeof(menuStr))
      /* Don't print stack trash. 
       */
      cch = sizeof(menuStr);

  TextOut(hdc, xLeft, yTop, menuStr, cch - HIWORD(result));

  /* Any true prefix characters to underline?  
   */
  if (LOWORD(result) == 0xFFFF)
      return;

  /* Check if it is the SysFont and mapping mode is MM_TEXT       */
  /* Change made in connection with Bug #8717 --02-01-90-- SANKAR */
  if (IsSysFontAndDefaultMode(hdc))
    {
      textMetric.tmAscent = cySysFontAscent;
      textMetric.tmOverhang = cxSysFontOverhang;
    }
  else
      GetTextMetrics(hdc, (LPTEXTMETRIC)&textMetric);

  /* For proportional fonts, find starting point of underline.
   */
  if (LOWORD(result))
    {
      /* How far in does underline start (if not at 0th character.). 
       */
      xLeft += LOWORD(GetTextExtent(hdc, (LPSTR)menuStr, LOWORD(result)));

      /* Adjust starting point of underline if not at first char and there is
       * an overhang. (Italics or bold fonts.)  
       */
      xLeft = xLeft - textMetric.tmOverhang;
    }

  /* Adjust for proportional font when setting the length of the underline and
   * height of text.  
   */
  textsize = GetTextExtent(hdc, (LPSTR)&(menuStr[LOWORD(result)]), 1);
  /* Find the width of the underline character. Just subtract out the overhang
   * divided by two so that we look better with italic fonts.  This is not
   * going to effect embolded fonts since their overhang is 1.  
   */
  cx = LOWORD(textsize)-textMetric.tmOverhang/2;
  
  /* Get height of text so that underline is at bottom. */
  yTop += textMetric.tmAscent+1;

  /* Draw the underline using the foreground color.*/
  SetRect(&rc, xLeft, yTop, xLeft+cx, yTop+1);
  color = SetBkColor(hdc, GetTextColor(hdc));
  ExtTextOut(hdc, xLeft, yTop, ETO_OPAQUE, &rc, "", 0, 0L);
  SetBkColor(hdc, color);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PSMGetTextExtent() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* NOTE: This routine should only be called with the system font since having
   to realize a new font would cause memory to move...*/

DWORD FAR PASCAL PSMGetTextExtent(hdc, lpstr, cch)

HDC	     hdc;
LPCSTR	      lpstr;
register int cch;

{
  int	     result;
  char szTemp[256];  /* Strings w/prefix chars must be under 256 chars long.*/

  result = HIWORD(GetPrefixCount(lpstr, cch, szTemp, sizeof(szTemp)));

  if (!result)
      return(GetTextExtent(hdc, (LPSTR)lpstr, cch));
  else
      return(GetTextExtent(hdc, (LPSTR)szTemp, cch - result));
}


#if defined(JAPAN) || defined(KOREA)
/*--------------------------------------------------------------------------*/
/*									    */
/*  KKGetPrefixWidth() -						    */
/*									    */
/*  Returns total width of prefix character. Japanese and Korean Windows    */
/*  have three shortcut prefixes, '&',\036 and \037.  They may have	    */
/*  different width.							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL KKGetPrefixWidth(hDc,lpStr,cch)
HDC hDc;
LPSTR lpStr;
int cch;
{
    WORD wPrefix1 = -1;
    WORD wPrefix2 = -1;
    WORD wPrefix3 = -1;
    int  iTotal = 0;

    while (*lpStr != NULL && (cch-- > 0)) {
	switch(*lpStr) {
	case CH_PREFIX:
	    if (lpStr[1] != CH_PREFIX) {
		if (wPrefix1 == -1)
		    wPrefix1 = (int)GetTextExtent(hDc, lpStr, 1);
		iTotal += wPrefix1;
	    } else {
		lpStr++;
		cch--;
	    }
	    break;
	case CH_ENGLISHPREFIX:
	    if (wPrefix2 == -1)
		wPrefix2 = (int)GetTextExtent(hDc, lpStr, 1);
	    iTotal += wPrefix2;
	    if (KanjiMenuMode != KMM_ENGLISH)
		iTotal += (int)GetTextExtent(hDc, &lpStr[1], 1);
	    break;
	case CH_KANJIPREFIX:
	    if (wPrefix3 == -1)
		wPrefix3 = (int)GetTextExtent(hDc, lpStr, 1);
	    iTotal += wPrefix3;
	    if (KanjiMenuMode != KMM_KANJI)
		iTotal += (int)GetTextExtent(hDc, &lpStr[1], 1);
	    break;
	default:
	    // No need to taking care of Double byte since 2nd byte of
	    // DBC is grater than 0x2f but all shortcut keys are less
	    // than 0x30.
	    break;
	}
	lpStr++;
    }
    return iTotal;
}
#endif
