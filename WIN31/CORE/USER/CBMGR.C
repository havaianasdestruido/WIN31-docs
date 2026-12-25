/****************************************************************************/
/*									    */
/*  CBMGR.C -								    */
/*									    */
/*	Clipboard Data Handling Routines				    */
/*									    */
/****************************************************************************/

/* If we have the task locked (for whatever reason) we need to unlock
 * it before we send messages.
 * This will prevent hangs if clipboard viewer up while cutting/copying
 * from a sysmodal window (like a dialog box).	All lines affected below
 * have been marked with a "<---------".
 */

/*----------------------------------------------------------------------*
 *  What is DUMMY_TEXT_HANDLE and how is it used?			*
 *  (The important changes done to the clipboard manager)		*
 *  									*
 *  There is a demand that if clipboard contains data in either CF_TEXT *
 *  or CF_OEMTEXT format and if an application asks for data in the     *
 *  other format, which is not available, clipboard must be able to     *
 *  do the conversion itself and satisfy the request; This is Bug #1583 *
 *  related bugs;							*
 *  Implementation:							*
 *	When CloseClipboard() gets called, we check if data is 		*
 *  available in only on of these two formats, then USER sets data to   *
 *  the clipboard in the other format with a DUMMY_TEXT_HANDLE as the   *
 *  handle to the data. When an application is demanding the data in    *
 *  this format, at that time, USER converts the data into the other    *
 *  format and replaces the DUMMY_TEXT_HANDLE with the actual handle    *
 *  created by the USER.						*
 *									*
 *	--- SANKAR --- 08-01-89 ---  Bugs #1583 and related ---         *
 *----------------------------------------------------------------------*/

#include "user.h"

#define PRIVATEFORMAT	0
#define GDIFORMAT	1
#define HANDLEFORMAT	2
#define METAFILEFORMAT	3


/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_GetFormatType() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int UT_GetFormatType(register CLIP *pClip)

{
  switch (pClip->fmt)
    {
      case CF_BITMAP:
      case CF_DSPBITMAP:
      case CF_PALETTE:
	  return(GDIFORMAT);

      case CF_METAFILEPICT:
      case CF_DSPMETAFILEPICT:
	  return(METAFILEFORMAT);

      case CF_OWNERDISPLAY:
	  return(PRIVATEFORMAT);

      default:
	  return(HANDLEFORMAT);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_FreeCBFormat() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

void UT_FreeCBFormat(register CLIP *pClip)

{
  LPMETAFILEPICT lpmfp;

  if (pClip->hData)
    {
      switch (UT_GetFormatType(pClip))
	{
	  case METAFILEFORMAT:
	      lpmfp = (LPMETAFILEPICT)GlobalLock(pClip->hData);
	      if (lpmfp->hMF)
		  DeleteMetaFile(lpmfp->hMF);
	      GlobalUnlock(pClip->hData);
	      /*** FALL THRU ***/

	  case HANDLEFORMAT:
	      /* Check if this is a DUMMY_TEXT_HANDLE before freeing */
	      if(!IsDummyTextHandle(pClip))
	      	  GlobalFree(pClip->hData);
	      break;

	  case GDIFORMAT:
	      DeleteObject(pClip->hData);
	      break;

	  /* NOTE: Do nothing in the PRIVATEFORMAT case. */
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SendClipboardMessage() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR SendClipboardMessage(message)

register int message;

{
  /* See comment at top of file... */
  if (fCBLocked = fTaskIsLocked)	    /*	<-------  */
      LockMyTask(FALSE);		    /*	<-------  */

  SendMessage(hwndClipOwner, message, 0, 0L);

  if (fCBLocked)			    /*	<-------  */
      LockMyTask(TRUE);			    /*	<-------  */

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  EmptyClipboard() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API EmptyClipboard(void)
{
  register CLIP	 *pClip;
  register int	 cFmts;

  if (hqClipLock == HqCurrent())
    {
      if (hwndClipOwner)
	  SendClipboardMessage(WM_DESTROYCLIPBOARD);

      if ((pClip = pClipboard) != NULL)
	{
	  for (cFmts=cNumClipFormats; cFmts-- != 0; )
	    {
	      DeleteAtom((ATOM)pClip->fmt);
	      UT_FreeCBFormat(pClip++);
	    }

	  LocalFree((HANDLE)pClipboard);
	  pClipboard = NULL;
	  cNumClipFormats = 0;
	}
      fClipboardChanged = TRUE;
      hwndClipOwner = hwndClipOpen;

      return(TRUE);
    }

  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DestroyClipBoardData() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DestroyClipBoardData()

{
  if (!hwndClipOwner)
    {
      OpenClipboard(hwndDesktop);
      EmptyClipboard();
      CloseClipboard();
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SetClipboardData() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HANDLE API SetClipboardData(fmt, hData)

register WORD fmt;
HANDLE	      hData;

{
  /* Check if the Data handle is DUMMY_TEXT_HANDLE; If so, return an error;
   * DUMMY_TEXT_HANDLE will be used as a valid clipboard handle only by USER.
   * If any app tries to pass it as a handle, it should get an error!
   */
  if(hData == DUMMY_TEXT_HANDLE)
      return((HANDLE)0);
  return(InternalSetClipboardData(fmt, hData));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  InternalSetClipboardData() -					    */
/*	This is called from CloseClipboard() and DUMMY_TEXT_HANDLE is a     */
/*	valid value of hData for this function;				    */
/*									    */
/*--------------------------------------------------------------------------*/

HANDLE InternalSetClipboardData(register WORD fmt, HANDLE hData)
{
  register CLIP  *pClip;
  PATOM 	 patom;
  LPMETAFILEPICT lpMf;

  /* Just check for hqClipLock being NULL instead of checking against
   * HqCurrent because an app needs to call SetClipboardData if he's
   * rendering data while another app has the clipboard open.
   */
  if (hqClipLock == NULL || fmt == 0)
      return(NULL);

  if ((pClip = FindClipFormat(fmt)) == NULL)
    {
      if (pClipboard == NULL)
	  pClip = (CLIP*)UserLocalAlloc(ST_CLIP, LMEM_FIXED, sizeof(CLIP));
      else
	  pClip = (CLIP*)LocalReAlloc((HLOCAL)pClipboard, sizeof(CLIP) * (cNumClipFormats + 1), LMEM_MOVEABLE);

      if (pClip == NULL)
	  return NULL;

      pClipboard = pClip;

      /* Increment the reference count of this atom. */
      if ((patom = (PATOM)GetAtomHandle(fmt)) != NULL)
	  patom->usage++;

      pClip = pClipboard;
      pClip += cNumClipFormats++;
      pClip->fmt = fmt;
    }
  else
      /* If data already exists, free it before we replace it. */
      UT_FreeCBFormat(pClip);

  pClip->hData = hData;

  /* Make handle shareable. */
  if (pClip->hData)
    {
      switch (UT_GetFormatType(pClip))
	{
	  case GDIFORMAT:
#ifdef DEBUG
	      SetObjectOwner(pClip->hData, hInstanceWin);
#endif
	      break;

	  case METAFILEFORMAT:
	      /* For mf's, must mark the actual mf handle as shareable. */
	      lpMf = (LPMETAFILEPICT)GlobalLock(pClip->hData);
              if (!lpMf)
                {
                  /* Ack. Some hosebag app, probably Legacy, passed us a
		   * discarded meta file. Fail this so we don't dick
                   * ourselves.
		   */
                  pClip->hData = NULL;
                  hData = NULL;
                }
              else if (IsValidMetaFile(lpMf->hMF))
		{
		  /* Micro-hosebag-grafx doesn't check for failure when rendering
		   * the data so we must for them.  Return NULL if bad handle.
		   */
		  if (!GlobalReAlloc(lpMf->hMF, 0L, GMEM_MODIFY | GMEM_SHARE))
		      lpMf->hMF = NULL;
		}
	      else
                {
		  lpMf->hMF = NULL;
                }

              if (pClip->hData)
     	          GlobalUnlock(pClip->hData);
	      /*** FALL THRU ***/

	  case HANDLEFORMAT:
	      /* SHIT! What do we do about "private" formats? */
	      /* This code implies that private formats better be global handles! */

	  case PRIVATEFORMAT:
	      /* Check if the handle is a DUMMY_TEXT_HANDLE and if so,
	       * don't do GlobalReAlloc().
	       */
	      if (!IsDummyTextHandle(pClip))
		  GlobalReAlloc(pClip->hData, 0L, GMEM_MODIFY | GMEM_SHARE);
	      break;

       }
    }

  fClipboardChanged = TRUE;

  /* Return the "new" handle. */
  return(hData);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetClipboardData() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HANDLE API GetClipboardData(WORD fmt)
{
  register CLIP	  *pClip;
  register HANDLE h;
  HANDLE	  hSrceData;
  HANDLE	  hDestData;
  LPSTR		  lpSrceData;
  LPSTR		  lpDestData;
  BOOL		  fActualClipChanges;
  LPMETAFILEPICT  lpMf;

  WORD CALLBACK   FixUpBogusPublisherMetaFile(LPSTR, BOOL);

  h = NULL;
  if (hqClipLock == HqCurrent() && (pClip = FindClipFormat(fmt)) != NULL)
    {
      switch((WORD)(h = pClip->hData))
        {
          case NULL:
	    {
	      if (hwndClipOwner)
	        {
	          /* See comment at top of file... */
	          if (fCBLocked = fTaskIsLocked)		/*  <-------*/
		      LockMyTask(FALSE);			/*  <-------*/

		  /* Preserve the fClipboardChanged flag before SendMessage
		   * and restore the flag later; Thus we ignore the changes
		   * done to the fClipboardChanged flag by apps while
		   * rendering data in the delayed rendering scheme; This
		   * avoids clipboard viewers from painting twice; -- BUG
		   * #1280 -- SANKAR -- 08-17-89 -- This also solves-- BUG
		   * #1200 -- SANKAR -- 08-17-89 -- 
		   */
		  fActualClipChanges = fClipboardChanged;
		  SendMessage(hwndClipOwner, WM_RENDERFORMAT, (WPARAM)fmt, 0L);
		  fClipboardChanged = fActualClipChanges;

	          if (fCBLocked)				/*  <-------*/
		      LockMyTask(TRUE);			/*  <-------  */
	        }
	      h = pClip->hData;
            }
	    break;

	  case (WORD)DUMMY_TEXT_HANDLE:
            {
	      /* Get the handle of the "other" format available */
	      if ((hSrceData = GetClipboardData(((pClip->fmt == CF_TEXT) ? 
                                              CF_OEMTEXT : CF_TEXT))) == NULL)
                {
AbortDummyHandle:
                  h=NULL;
                  break;
                }
	      /* Allocate space for the converted TEXT data and check if the
	       * new space to be allocated below or above the bank line 
	       */
	      /* Check if the current task is the clipboard owner */
	      if ((hDestData = GlobalAlloc(
				GMEM_SHARE | GMEM_MOVEABLE | GMEM_ZEROINIT,
	       			GlobalSize(hSrceData))) == NULL)
                {
                  goto AbortDummyHandle;
                }
	      if (!(lpSrceData = GlobalLock(hSrceData)))
                {
                  goto AbortDummyHandle;
                }

	      if (!(lpDestData = GlobalLock(hDestData)))
                {
                  GlobalUnlock(hSrceData);
                  goto AbortDummyHandle;
                }
	      /* Convert the text data from AnsiToOem() or vice-versa */
	      if(pClip->fmt == CF_TEXT)
	         OemToAnsi(lpSrceData, lpDestData);
	      else
	         AnsiToOem(lpSrceData, lpDestData);

	      GlobalUnlock(hDestData);
	      GlobalUnlock(hSrceData);

	      /* Replace the dummy text handle with the actual handle */
	      h = pClip->hData = hDestData;

	      break;
	    }
            break;

          default:
	    break;
        }	/* Switch */


      if (pClip->hData && pClip->fmt == METAFILEFORMAT)
	{
          /* If this is a metafile, we need to fix things up because MS
	   * Publisher fucked things up by putting bogus meta files into the
	   * clipboard. Note that MSPublisher uses delayed rendering so we
	   * need to check the metafile at GetClipboardData time instead of at
	   * SetClipboardData time.
	   */
	  lpMf = (LPMETAFILEPICT)GlobalLock(pClip->hData);
	  if (lpMf)
	    {
              WORD wMetaFileValid;
	      h = lpMf->hMF;
	      wMetaFileValid = FixUpBogusPublisherMetaFile((LPSTR)GlobalLock(h), TRUE);
              /* Returns: 1   if size was valid.                                         
                          0   if size was not valid at entry. Size is patched up to
                              be valid on exit.
                         -1   if we get a protection violation while walking the chain of 
                              records. Nothing is done to the metafile in this case.
                         -2   if the input is not a memory metafile. Nothing is fixed up.
                         -3   if AllocSelectorFails. Nothing is fixed up.
               */
               GlobalUnlock(h);
	       GlobalUnlock(pClip->hData);
 	       h = pClip->hData;

#ifdef DEBUG
              if (wMetaFileValid == 0 || wMetaFileValid == -1)
                  DebugErr(DBF_ERROR, "Invalid clipboard metafile");
#endif       
               if (wMetaFileValid == -1)
                 {
		  h=NULL;
                  pClip->hData = NULL;
                 }
	    }
       }

    } /* (hqClipLock == HqCurrent() && (pClip = FindClipFormat(fmt)) != NULL) */

  return(h);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawClipboard() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DrawClipboard()

{
  fClipboardChanged = FALSE;

  if (!fDrawingClipboard && hwndClipViewer != NULL)
    {
      fDrawingClipboard = TRUE;

      /* See comment at top of file... */
      if (fCBLocked = fTaskIsLocked)		/*  <-------  */
	  LockMyTask(FALSE);			/*  <-------  */

      SendMessage(hwndClipViewer, WM_DRAWCLIPBOARD, (WPARAM)hwndClipOwner, 0L);

      if (fCBLocked)				/*  <-------  */
	  LockMyTask(TRUE);			/*  <-------  */
    }
  fDrawingClipboard = FALSE;
}
