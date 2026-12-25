/****************************************************************************/
/*									    */
/*  MNGRAY.C -								    */
/*									    */
/*	Menu Graying Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"

#define DPO 0x00FA0089		  /* destination, pattern, or */

#pragma optimize("e", off) // Suppress warnings associated with use of _asm...

BOOL _fastcall CallPrintProc(GRAYSTRINGPROC lpfn, HDC hdc, LPARAM lParam, int cch)
{
    BOOL fResult;

    // Zap segment registers so callee can't diddle USER's DS
    //
    _asm
    {
	push	ds
	mov	ax,ss
	mov	ds,ax
	mov	es,ax
    }

    fResult = (lpfn)(hdc, lParam, cch);

    _asm
    {
	pop	ds
    }

    return fResult;
}

#pragma optimize("", on)

/*--------------------------------------------------------------------------*/
/*									    */
/*  GrayString() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* If no graying is desired, pass -1 in cch. */

BOOL API IGrayString(hDC, hbr, lpfnPrint, lParam, cch, x, y, cx, cy)

HDC	     hDC;
HBRUSH	     hbr;
GRAYSTRINGPROC lpfnPrint;
LPARAM	     lParam;
int	     cch;
int	     x;
int	     y;
register int cx;
register int cy;

{
  HBITMAP hbm;
  HBITMAP hbmOld;
  BOOL	  fResult;
  LONG	  size;
  HFONT   hFont;
  HFONT   hFontSave=NULL;


  fResult = FALSE;

  if (cch == 0)
      cch = lstrlen((LPSTR)lParam);

  if (cx == 0 || cy == 0)
    {
      /* We use the caller supplied hdc (instead of hdcBits) since we may be
       * graying a font which is different than the system font and we want to
       * get the proper text extents.  
       */
      size = GetTextExtent(hDC, (LPSTR)lParam, cch);
      cx = LOWORD(size);
      cy = HIWORD(size);
    }

  if (cxGray < cx || cyGray < cy)
    {
      if ((hbm = CreateUserBitmap(cx, cy, 1, 1, 0L)))
	{
	  hbmOld = SelectObject(hdcGray, hbm);
	  DeleteObject(hbmOld);

          /* Update the global hbmGray bitmap. */
          hbmGray = hbm;

          /* Mark this as a user bitmap.
	   */
          SetObjectOwner(hbmGray, hInstanceWin);

	  cxGray = cx;
	  cyGray = cy;
	}
      else
	{
	  cx = cxGray;
	  cy = cyGray;
	}
    }

  if (GetCurLogFont(hDC) != hFontSys)
    {
      hFont = SelectObject(hDC, hFontSys);
      SelectObject(hDC, hFont);
      hFontSave = SelectObject(hdcGray, hFont);
    }

  hTaskGrayString = GetCurrentTask();

  if (SELECTOROF(lpfnPrint))
  {
      PatBlt(hdcGray, 0, 0, cx, cy, WHITENESS);
      fResult = CallPrintProc(lpfnPrint, hdcGray, lParam, cch);
  }
  else
  {
      fResult = PSTextOut(hdcGray, 0, 0, (LPSTR)lParam, cch);
  }

  hTaskGrayString = NULL;

  if (hFontSave)
      SelectObject(hdcGray, hFontSave);

  if (fResult)
      PatBlt(hdcGray, 0, 0, cx, cy, DPO);

  if (fResult || (!fResult && cch == -1))
      BltColor(hDC, hbr, (HDC)NULL, x, y, cx, cy, 0, 0, TRUE);

  return(fResult);
}
