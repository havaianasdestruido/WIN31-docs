/****************************************************************************/
/*									    */
/*  WMCURSOR.C -							    */
/*									    */
/*	Cursor Handling Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"

CURSORSHAPE FAR * FAR StretchCursor(CURSORSHAPE FAR *, CURSORSHAPE FAR *);

/*--------------------------------------------------------------------------*/
/*									    */
/*  StretchCursor() -							    */
/*    Given a cursor, this function checks if it is already of the reqd size*/
/*    if So, it returns "lpInCursor"; Else, it stretches the cursor bitmaps */
/*    into the required size and copy the bits onto "lpOutCursor" and 	    */
/*    returns "lpOutCursor".						    */
/*									    */
/*--------------------------------------------------------------------------*/

LPCURSORSHAPE FAR StretchCursor(LPCURSORSHAPE  lpInCursor,
				       LPCURSORSHAPE  lpOutCursor)
{
  HBITMAP	hInBitmap;
  HDC		hDestDC;
  HBITMAP	hbmSave;
  HBITMAP	hbmSave1;
  BITMAP	bmInfo;
  BOOL		fSuccess;

  // Check if this cursor already has the correct size as mentioned in the
  // System Metrics.
  if((lpInCursor->cx == (int)rgwSysMet[SM_CXCURSOR]) &&
     (lpInCursor->cy == (int)rgwSysMet[SM_CYCURSOR]))
      return(lpInCursor);	// Return the same cursor.

  // Now we have to create a bitmap that can hold both the XOR and AND bitmaps
  // of the input cursor.
  if(!(hInBitmap = CreateBitmap(lpInCursor->cx, (lpInCursor->cy << 1), 1, 1, 
  		              (LPSTR)(lpInCursor+1))))
      return(NULL);	// Out of memory; So, failed.
  
  // We already have a pre-created bitmap to hold the stretched cursor bitmap
  if(hDestDC = CreateCompatibleDC(hdcBits))
    {
      hbmSave = SelectObject(hdcBits, hInBitmap);
      hbmSave1 = SelectObject(hDestDC, hbmCursorBitmap);
      SetStretchBltMode(hDestDC, BLACKONWHITE);
      GetObject(hbmCursorBitmap, sizeof(BITMAP), (LPSTR)&bmInfo);

      fSuccess = StretchBlt(hDestDC, 0, 0, bmInfo.bmWidth, bmInfo.bmHeight,
      		     hdcBits, 0, 0, lpInCursor->cx, lpInCursor->cy << 1, SRCCOPY);

      SelectObject(hdcBits, hbmSave);
      DeleteObject(hInBitmap);
      SelectObject(hDestDC, hbmSave1);
      DeleteDC(hDestDC);

      if(!fSuccess)
          goto StretchCursorFailed;

      GetBitmapBits(hbmCursorBitmap, bmInfo.bmWidthBytes * bmInfo.bmHeight, 
      		    (LPSTR)(lpOutCursor+1));
      lpOutCursor->xHotSpot = lpInCursor->xHotSpot * rgwSysMet[SM_CXCURSOR] / lpInCursor->cx;
      lpOutCursor->yHotSpot = lpInCursor->yHotSpot * rgwSysMet[SM_CYCURSOR] / lpInCursor->cy;
      return(lpOutCursor);
    }

StretchCursorFailed:
  DeleteObject(hInBitmap);
  return(NULL);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CallOEMCursor() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void CallOEMCursor(void)

{
  register HCURSOR hcsr;
  CURSORSHAPE FAR  *lpcsr;
  CURSORSHAPE FAR  *lpOutCursor = NULL;

  if ((hcsr = hCurCursor) == NULL)
      OEMSetCursor((LPSTR)NULL);
  else
    {
      if (iLevelCursor >= 0)
	{
	  while((lpcsr = (CURSORSHAPE FAR *)LockResource(hcsr)) == NULL)
	    {
	      // hCursNormal is locked down, and won't fail.
	      hcsr = hCursNormal;
	    }

	  // It is assumed that the default cursor is always of the correct size.
	  // So, if it is a default cursor, there is no need to stretch it.
	  if(hPermanentCursor && (hcsr != hCursNormal))
	    {
	      lpOutCursor = (CURSORSHAPE FAR *)GlobalLock(hPermanentCursor);
	      // This stretch could fail due to out of memory.
	      if((!lpOutCursor) || !(lpcsr = StretchCursor(lpcsr, lpOutCursor)))
	        {
		  GlobalUnlock(hcsr);
		  hcsr = hCursNormal;	      // Use default cursor
		  lpcsr = (CURSORSHAPE FAR *)LockResource(hcsr);
		  // Default cursor is always resident, so this lock won't fail.
		}
	    }

	  OEMSetCursor((LPSTR)lpcsr);
	  GlobalUnlock(hcsr);
	  if(lpOutCursor)
	      GlobalUnlock(hPermanentCursor);
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetCursor() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
HCURSOR API GetCursor(void)
{
  return(hCurCursor);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetCursor() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HCURSOR API ISetCursor(HCURSOR h)
{
  register HCURSOR hCursorOld;

  /* Hack to solve Micrografx draw bug (look in winmgr2.c) */
  if (fdragIcon)
    {
      return(h);
    }

  if (hCurCursor == h)
      return(hCurCursor);

  hCursorOld = hCurCursor;
  hCurCursor = h;
  CallOEMCursor();

  return(hCursorOld);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ShowCursor() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API ShowCursor(BOOL fShow)

{
  if (fShow)
    {
      if (++iLevelCursor >= 0)
	  CallOEMCursor();
    }
  else
    {
      if (iLevelCursor-- == 0)
	  OEMSetCursor((LPSTR)NULL);
    }

  return(iLevelCursor);
}
