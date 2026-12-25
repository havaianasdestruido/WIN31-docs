/****************************************************************************/
/*									    */
/*  CLIPBRD.C -								    */
/*									    */
/*	Clipboard Routines      					    */
/*									    */
/****************************************************************************/

#include "user.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetOpenClipboardWindow() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API GetOpenClipboardWindow(void)
/* effects: Returns the hwnd which currently has the clipboard opened.
 */
{
  return(hwndClipOpen);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  OpenClipboard() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IOpenClipboard(hwnd)

register HWND hwnd;

{
  register HQ hq;

  if (!CheckHwndNull(hwnd))
      return(FALSE);

  hq = HqCurrent();

  if (hwnd != hwndClipOpen && hqClipLock != NULL)
    {
#ifdef DEBUG
      // Holler if this app already has the clipboard open.
      if (hq == hqClipLock)
          DebugErr(DBF_ERROR, "Clipboard already open");
#endif

      return(FALSE);
    }

  hwndClipOpen = hwnd;
  hqClipLock = hq;

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CloseClipboard() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API CloseClipboard(void)

{
  BOOL	   fOEM_Available;

  if (hqClipLock != HqCurrent())
      return(FALSE);

  /* ALERT: We are doing a SetClipboardData() here! So, hOopenwnd and
   * hqClipClock can be made NULL only after we finish doing SetClipboardData.
   */
  /* The idea of the following lines is to add data in CF_TEXT/CF_OEMTEXT
   * formats to the clipboard, if data is available in only one of those
   * formats and not in both!;
   */
  /* Check if CF_TEXT format is already available */
  fOEM_Available = IsClipboardFormatAvailable(CF_OEMTEXT);
  if(IsClipboardFormatAvailable(CF_TEXT))
    {
      if(!fOEM_Available)
          InternalSetClipboardData(CF_OEMTEXT, DUMMY_TEXT_HANDLE);
    }
  else
    {
      if(fOEM_Available)
          InternalSetClipboardData(CF_TEXT, DUMMY_TEXT_HANDLE);
    }

  hwndClipOpen	 = NULL;
  hqClipLock = NULL;

  if (fClipboardChanged)
      DrawClipboard();

  return(TRUE);
}

/**************************************************************************/
/*    IsDummyTextHandle(pClip)						  */
/*	This checks whether the given entry contains  a dummy text handle */
/**************************************************************************/

BOOL  NEAR  IsDummyTextHandle(pClip)

register PCLIP	pClip;
{
  /* Is it either CF_TEXT or CF_OEMTEXT format and the handle is Dummy ? */
  if(((pClip->fmt == CF_TEXT) || (pClip->fmt == CF_OEMTEXT)) && 
     (pClip->hData == DUMMY_TEXT_HANDLE))
      return(TRUE);	/* Yup! This is a dummy text handle */

  return(FALSE);	/* No! This can't be a dummy handle used by us */
}
  


/*--------------------------------------------------------------------------*/
/*									    */
/*  EnumClipboardFormats() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD API EnumClipboardFormats(fmt)

WORD fmt;

{
  CLIP *pClip;

  if (hqClipLock != HqCurrent() || pClipboard == NULL)
      return 0;

  pClip = pClipboard;
  if (pClip == 0)
      return 0;

  if (fmt != 0)
  {
      if ((pClip = FindClipFormat(fmt)) == NULL)
      if (pClip == NULL)
	  return 0;

      if (++pClip == &pClipboard[cNumClipFormats])
	  return 0;
  }
  return(pClip->fmt);
}
