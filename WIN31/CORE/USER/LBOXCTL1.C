/****************************************************************************/
/*									    */
/*  LBOXCTL1.C -							    */
/*									    */
/*	List Box Handling Routines.					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "lb.h"


void FAR LBShowHideScrollBars(register PLBIV plb)
{
    BOOL fHorzBarState;
    BOOL fVertBarState;
    HWND hwnd = plb->hwndCtl;
    WORD cOverflow = max((plb->cMac - plb->cItemFullMax), 0);
    WORD xOverflow;
    int pos;

    // Don't do anything if there are no scrollbars or if parents
    // are invisible.
    //
    if (!plb->fDoScrollBarsExist || !plb->fRedraw)
        return;

    /*
    ** Determine which scroll bars are needed
    */
    if (plb->fMultiColumn)
    {
        fHorzBarState = (plb->iTop || cOverflow);
        fVertBarState = FALSE;
    }
    else
    {
        xOverflow = max((plb->maxWidth - (hwnd->rcClient.right - hwnd->rcClient.left)), 0);
        fHorzBarState = (plb->xOrigin || xOverflow);
        fVertBarState = (plb->iTop || cOverflow);
    }

    //  Now, Check if the scroll bars are to be enabled/disabled or Shown/Hidden;
    if(plb->fAutoEnableDisableScrollBars)
    {

        if (TestWF(hwnd, WFVSCROLL))
            EnableScrollBar(hwnd, SB_VERT, (fVertBarState ? ESB_ENABLE_BOTH : ESB_DISABLE_BOTH));

        if (TestWF(hwnd, WFHSCROLL))
            EnableScrollBar(hwnd, SB_HORZ, (fHorzBarState ? ESB_ENABLE_BOTH : ESB_DISABLE_BOTH));

        // No need to Redraw, because EnableScrollBar() has updated the
        // display;

    }
    else	// The scroll bars have to be Shown/Hidden;
    {
        WORD wRedraw = 0x0003;

        /*
        ** Now show or hide the scroll bars... Try to show/hide both at the same
        ** time if possible to minimize updates... 
        */
        if (fVertBarState && !TestWF(hwnd, WFVSCROLL))
            SetWF(hwnd,WFVSCROLL);
        else if (!fVertBarState && TestWF(hwnd, WFVSCROLL))
            ClrWF(hwnd,WFVSCROLL);
        else
            wRedraw &= ~0x0001;

        if (fHorzBarState && !TestWF(hwnd, WFHSCROLL))
            SetWF(hwnd,WFHSCROLL);
        else if (!fHorzBarState && TestWF(hwnd, WFHSCROLL))
            ClrWF(hwnd,WFHSCROLL);
        else
            wRedraw &= ~0x0002;

        if (wRedraw)
            RedrawFrame(hwnd);
    }

    if (fVertBarState)
    {
        pos = (plb->iTop) ? ((cOverflow) ? MultDiv(plb->iTop, 100, cOverflow) : 100) : 0;
        if (GetScrollPos(plb->hwndCtl, SB_VERT) != pos)
            SetScrollPos(plb->hwndCtl, SB_VERT, pos, plb->fRedraw);
    }

    if (fHorzBarState)
    {
        if (plb->fMultiColumn)
            pos = MultDiv(plb->iTop / plb->itemsPerColumn, 100,
                            ((plb->cMac - 1) / plb->itemsPerColumn) - (plb->numberOfColumns - 1));
        else
            pos = (plb->xOrigin) ? ((xOverflow) ? MultDiv(plb->xOrigin, 100, xOverflow) : 100) : 0;
        if (GetScrollPos(plb->hwndCtl, SB_HORZ) != pos)
            SetScrollPos(plb->hwndCtl, SB_HORZ, pos, plb->fRedraw);
    }
}




/*--------------------------------------------------------------------------*/
/*									    */
/*  LBGetItemData() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
LONG FAR LBGetItemData(plb, index)
register PLBIV plb;
int            index;
/* returns the long value associated with listbox items. -1 if error */
{
  LONG  buffer;
  LPSTR lpItemText;

  if ((WORD)index >= (WORD)plb->cMac)
      return(LB_ERR);

#ifdef PMODE
  lpItemText = (LPSTR)MAKELONG(0, plb->rgpch);
#else
  lpItemText = (LPSTR)GlobalLock(plb->rgpch);
#endif

  lpItemText = (LPSTR)(lpItemText + (index *
                       (plb->fHasStrings ? sizeof(lbitemrgpchData) :
                                           sizeof(lbODitemrgpchData))));

  buffer = (plb->fHasStrings ? ((lplbitemrgpchData)lpItemText)->itemData :
                               ((lplbODitemrgpchData)lpItemText)->itemData);
#ifndef PMODE
  GlobalUnlock(plb->rgpch);
#endif
  return(buffer);
}




/*--------------------------------------------------------------------------*/
/*									    */
/*  LBGetText() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR LBGetText(plb, fLengthOnly, index, lpbuffer)
register PLBIV plb;
BOOL           fLengthOnly;
int            index;
LPSTR          lpbuffer;
/*
 * effects: Copies the text associated with index to lpbuffer and returns its
 * length.  If fLengthOnly, just return the length of the text without doing a
 * copy.
 */
{
  LPSTR lpItemText;
  int   textLength;

  if ((WORD)index >= (WORD)plb->cMac)
      return(LB_ERR);

  if (!plb->fHasStrings && plb->OwnerDraw)
    {
      /*
       * Owner draw without strings so we must copy the 4 byte app supplied
       * value.
       */
      textLength = 4;

      if (!fLengthOnly)
          *(long FAR *)lpbuffer = LBGetItemData(plb, index);
    }
    else
    {
      lpItemText = GetLpszItem(plb, index);
      if ((int)(LONG)lpItemText == LB_ERR)
          return(LB_ERR);
      /*
       * These are strings, so we are copying the text and we must include the
       * terminating 0 when doing the LCopyStruct.
       */
      textLength = lstrlen(lpItemText);

      if (!fLengthOnly)
          LCopyStruct(lpItemText, lpbuffer, textLength+1);

      /* Since GetLpSzItem locks hStrings if successful we must unlock it now.
       */
#ifndef PMODE
      GlobalUnlock(plb->hStrings);
#endif
    }

  return(textLength);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  GrowMem() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL GrowMem(register PLBIV plb)

{
  register WORD cb;

  /*
   * Allocate memory for pointers to the strings.
   */
  cb = (plb->cMax + CITEMSALLOC) * 
       (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                           sizeof(lbODitemrgpchData));

  if (plb->wMultiple != SINGLESEL)    /* Either MULTIPLESEL or EXTENDEDSEL */
      /* Allocate an extra byte for each item so that we can keep track of an
       * item's selection state if multiple selection list box.  
       */
      cb += (plb->cMax + CITEMSALLOC);

  if (plb->OwnerDraw == OWNERDRAWVAR)
      /*
       * Extra bytes for each item so that we can store its height.
       */
      cb += (plb->cMax + CITEMSALLOC);

  if (cb > 0x7FFF)
      /* Don't allocate more than 32K of memory */
      return(FALSE);

    if (!plb->rgpch)
    {
        if (!(plb->rgpch = GlobalAlloc(GHND | GMEM_SHARE, (LONG) cb)))
            return(FALSE);
    }
    else if (!GlobalReAlloc(plb->rgpch, (LONG) cb, GMEM_MOVEABLE | GMEM_ZEROINIT))
        return(FALSE);

  plb->cMax += CITEMSALLOC;

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InsertString() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR InsertString(plb, lpsz, itemNumber)

register PLBIV plb;
/* For owner draw listboxes without LBS_HASSTRINGS style, this is not a string
 * but rather a 4 byte value we will store for the app.  
 */
LPSTR	       lpsz;
register int   itemNumber;

{
  MEASUREITEMSTRUCT measureItemStruct;
  int	            cch;
  WORD	            cb;
  LPSTR             lp;
  LPSTR             lpT;
  LPSTR             lpHeightStart;

  if (!plb->rgpch)
    {
      if (itemNumber != 0 && itemNumber != -1)
	  return(LB_ERR);

      plb->rgpch    = GlobalAlloc(GHND | GMEM_SHARE, 0L);
      plb->iSel     = -1;
      plb->iSelBase = 0;
      plb->cMax     = 0;
      plb->cMac     = 0;
      plb->iTop     = 0;
    }

  if (itemNumber == -1)
      itemNumber = plb->cMac;

  if ((WORD)itemNumber >  (WORD)plb->cMac || plb->cMac == 0x7FFF)
      /* Error if user tries to leave unfilled items in the middle or if we
       * alread have a maximum 32K number of items in the listbox. Do unsigned
       * compares in case someone passes negative numbers to us.
       */
      return(LB_ERR);

  if (plb->fHasStrings)
    {
      /* we must store the string in the hStrings memory block. */

      cch = lstrlen(lpsz) + 1; /* include 0 terminator */
      if ((signed)cch <= 0)
          /* Don't add string items > 32K because we run into signed problems
	   * elsewhere.
	   */
          goto ErrSpace;

      /* We have to check if insertion of this string results in the 64K
       * boundary exceeded; If so, we must abort with an LBN_ERRSPACE.
       * This is tested by checking for an overflow:
       * Part #1 of the fix for Bug #2709 -- 01/25/91 -- SANKAR.
       */
      cb = plb->ichAlloc + cch;	 /* Calculate the new size required */
      if(cb <= plb->ichAlloc)    /* Has overflow occured? */
        {
	  /* Yes! Overflow has occured and we will cross the 64K
	   * if we attempt to add this string; So, return Error.
	   */
ErrSpace:
          NotifyOwner(plb, LBN_ERRSPACE);
          return(LB_ERRSPACE);
	}
	  
      if (cb > plb->cchStrings)
        {
          /* Round up to the nearest 256 byte chunk. */
          cb = (cb & ~0xff) + 0x100;
	  /* This can overflow and make cb as zero; So, check for that case also */
          /* Part #2 of the fix for Bug #2709 -- 01/25/91 -- SANKAR.*/
          if ((cb == 0) || !GlobalReAlloc(plb->hStrings, (LONG)cb, GMEM_MOVEABLE))
            {
              NotifyOwner(plb, LBN_ERRSPACE);
              return(LB_ERRSPACE);
            }

          plb->cchStrings = cb;
        }

      lp = GlobalLock(plb->hStrings);
      LCopyStruct(lpsz, lp + plb->ichAlloc, cch);
      GlobalUnlock(plb->hStrings);
    }

  /* Now expand the pointer array. */
  if (plb->cMac >= plb->cMax)
      if (!GrowMem(plb))
        {
          NotifyOwner(plb, LBN_ERRSPACE);
          return(LB_ERRSPACE);
        }


  lpHeightStart = lpT = lp = GlobalLock(plb->rgpch);

  /* Now calculate how many bytes we must move up to make room for the 2 byte
   * pointer to the start of the string.  If we are ownerdraw without
   * LBS_HASSTRINGS, then 4 bytes app supplied data are stored for each item
   * (so we left shift 2) but if we are have strings with each item then 6
   * bytes (2 for string ptr, 4 for itemdata) are stored for each item.  
   */
  cb = (plb->cMac - itemNumber) * 
       (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                           sizeof(lbODitemrgpchData));

  if (plb->wMultiple != SINGLESEL)
      /* Extra bytes were allocated for selection flag for each item */
      cb += plb->cMac;

  if (plb->OwnerDraw == OWNERDRAWVAR)
      /* Extra bytes were allocated for each item's height */
      cb += plb->cMac;

  /* First, make room for the 2 byte pointer to the string or the 4 byte app
   * supplied value.  
   */
  lpT += (itemNumber * (plb->fHasStrings ? sizeof(lbitemrgpchData) :
                                           sizeof(lbODitemrgpchData)));
  LCopyStruct(lpT, lpT + (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                                             sizeof(lbODitemrgpchData)), cb);
  if (!plb->fHasStrings && plb->OwnerDraw)
    {
      /* Ownerdraw so just save the 4 byte data */
      *(long FAR *)lpT = (long)lpsz;
    }
  else
    {
      /* Save the start of the string. Let the item data field be 0 */
      *(int FAR *)lpT = plb->ichAlloc;
      plb->ichAlloc += cch;
    }

  /* Now if Multiple Selection lbox, we have to insert a selection status
   * byte. If var height ownerdraw, then we also have to move up the height
   * bytes.  
   */
  if (plb->wMultiple != SINGLESEL)
    {
      lpT = lp + ((plb->cMac+1) * 
                  (plb->fHasStrings ? sizeof(lbitemrgpchData) :
                                      sizeof(lbODitemrgpchData))) + 
                 itemNumber;
      LCopyStruct(lpT, lpT + 1, plb->cMac-itemNumber+
                      (plb->OwnerDraw==OWNERDRAWVAR ? plb->cMac : 0));
      *lpT = 0;       /* fSelected = FALSE */
    }

  /* Increment count of items in the listbox now before we send a message to
   * the app.  
   */
  plb->cMac++;

  /* If varheight ownerdraw, we much insert an extra byte for the item's
   * height.  
   */
  if (plb->OwnerDraw == OWNERDRAWVAR)
    {
      /* Variable height owner draw so we need to get the height of each item.
       */
      lpHeightStart +=(plb->cMac * 
                       (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                                           sizeof(lbODitemrgpchData))) + 
                       itemNumber + (plb->wMultiple?plb->cMac:0);

      LCopyStruct(lpHeightStart,
                  lpHeightStart+1, 
                  plb->cMac-1-itemNumber);

      /* Query for item height only if we are var height owner draw.  
       */
      measureItemStruct.CtlType   = ODT_LISTBOX;
      measureItemStruct.CtlID	  = (WORD)plb->hwndCtl->hMenu;
      measureItemStruct.itemID    = itemNumber;
      measureItemStruct.itemHeight= cySysFontChar; /* System font height is 
	                                              default height */
      measureItemStruct.itemData  = (long)lpsz;

      SendMessage(plb->hwndParent, WM_MEASUREITEM,
		(WPARAM)measureItemStruct.CtlID,
		(LPARAM)((LPMEASUREITEMSTRUCT)&measureItemStruct));

      *(BYTE FAR *)lpHeightStart = (BYTE)measureItemStruct.itemHeight;

    }

  GlobalUnlock(plb->rgpch);

    if (plb->OwnerDraw == OWNERDRAWVAR)
        LBSetCItemFullMax(plb);

  /* Check if scroll bars need to be shown/hidden */
  LBShowHideScrollBars(plb);

  CheckRedraw(plb, TRUE, itemNumber);
  return(itemNumber);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LBlstrcmpi() -						    	    */
/*	This is a version of lstrcmpi() specifically used for listboxes     */
/*	This gives more weightage to '[' characters than alpha-numerics;    */
/*    The US version of lstrcmpi() and lstrcmp() are similar as far as      */
/*    non-alphanumerals are concerned; All non-alphanumerals get sorted     */
/*    before alphanumerals; This means that subdirectory strings that start */
/*    with '[' will get sorted before; But we don't want that; So, this     */
/*    function takes care of it;					    */
/*	Fix for Bug #6035 -- SANKAR -- 11-30-89				    */
/*--------------------------------------------------------------------------*/

int LBlstrcmpi(LPSTR lpStr1, LPSTR lpStr2)

{
  /* '[' must sort after ALL the Alpha Numeric characters; All alpha numerics
   * will sort after non-alpha numerics. Therefore, '[' must sort after all
   * characters whether they are alphanumeric or not!
   * The original code, was checking whether it is alphanumeric. This was the
   * bug.
   * Fix for Bug #6696 --SANKAR-- 04-30-91 
   */
  if(*lpStr1 == '[') 
    {
      if(*lpStr2 == '[')
          goto LBL_End;
      return(1);
    }

  if(*lpStr2 == '[')
      return(-1);
LBL_End:
  return(lstrcmpi(lpStr1, lpStr2));
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  LBBinarySearchString() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
int  LBBinarySearchString(register PLBIV plb, LPSTR lpstr)
/* effects: Does a binary search of the items in the SORTED listbox to find
 * out where this item should be inserted.  Handles both hasstrings and item
 * long WM_COMPAREITEM cases. 
 */
{
  BYTE *FAR         *lprgpch;
  WORD		    wSegHStr;
  int               sortResult;
  COMPAREITEMSTRUCT cis;
  LPSTR             listboxString;
  int               itemhigh;
  int               itemnew=0;
  int               itemlow=0;

  if (!plb->cMac)
      return(0);

#ifdef PMODE
  lprgpch = (BYTE * FAR *)MAKELP(plb->rgpch, 0);
#else
  lprgpch = (BYTE * FAR *)GlobalLock(plb->rgpch);
#endif

  if (plb->fHasStrings)
    {
#ifdef PMODE
      wSegHStr = (WORD)plb->hStrings;
#else
      wSegHStr = HIWORD(GlobalLock(plb->hStrings));
#endif
    }

  itemhigh = plb->cMac-1;
  while (itemlow <= itemhigh)
  {
     itemnew = (itemhigh+itemlow)/2;

     if (plb->fHasStrings)
       {
         /* Searching for string matches. */
         listboxString = (LPSTR)MAKELONG(
                    ((lplbitemrgpchData)lprgpch)[itemnew].stringoffset,
                    wSegHStr);
         sortResult    = LBlstrcmpi(listboxString,lpstr);
       }
     else
       {
	 /* Send compare item messages to the parent for sorting */
	 cis.CtlType   = ODT_LISTBOX;
	 cis.CtlID     = (WORD)plb->hwndCtl->hMenu;
	 cis.hwndItem  = plb->hwndCtl;
	 cis.itemID1   = itemnew;
	 cis.itemData1 = ((long FAR *)lprgpch)[itemnew];
	 cis.itemID2   = -1;
	 cis.itemData2 = (DWORD)lpstr;
	 sortResult = (int)(DWORD)SendMessage(plb->hwndParent,
				  WM_COMPAREITEM,
				  (WPARAM)cis.CtlID,
				  (LPARAM)(LPCOMPAREITEMSTRUCT)&cis);
       }

     if (sortResult < 0)
         itemlow  = itemnew+1;
     else
     if (sortResult > 0)
         itemhigh = itemnew-1;
     else
       {
         itemlow  = itemnew;
	 goto FoundIt;
       }
  }

FoundIt:
#ifndef PMODE
  GlobalUnlock(plb->rgpch);
  if (plb->fHasStrings)
      GlobalUnlock(plb->hStrings);
#endif


  return(max(0,itemlow));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  AddString() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR AddString(plb, lpsz)

register PLBIV plb;
/* For owner draw listboxes without the LBS_HASSTRINGS style, this is not a
 * string but rather a 4 byte pointer we will store for the app.  
 */
LPSTR	       lpsz;

{
  register int ilp;

  if (plb->fSort)
      ilp = LBBinarySearchString(plb, (LPSTR)lpsz);
  else
      ilp = -1;

  return(InsertString(plb, lpsz, ilp));
}


/*
** ---------------------------------------------------------------------
**
**  LBResetContent(PLBIV plb)
**
** ---------------------------------------------------------------------
*/

BOOL FAR LBResetContent(register PLBIV plb)
{
    if (!plb->cMac)
        return(TRUE);

    LBoxDoDeleteItems(plb);

    if (plb->rgpch)
    {
        GlobalFree(plb->rgpch);
        plb->rgpch = NULL;
    }

    if (plb->hStrings)
    {
        GlobalFree(plb->hStrings);
        plb->hStrings = NULL;
    }

    InitHStrings(plb);

    if (TestWF(plb->hwndCtl, WFWIN31COMPAT))
        CheckRedraw(plb, FALSE, 0);
    else if (IsVisible(plb->hwndCtl, TRUE))
        InvalidateRect(plb->hwndCtl, NULL, TRUE);

    plb->iSelBase       =  0;
    plb->iTop           =  0;
    plb->cMac           =  0;
    plb->cMax           =  0;
    plb->xOrigin        =  0;
    plb->iLastSelection =  0;
    plb->iSel           = -1;

    LBShowHideScrollBars(plb);
    return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCtlDelete() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR LBoxCtlDelete(plb, wParam)
register PLBIV plb;
register WORD  wParam; /* Item number to delete */

{
  int	    cb;
  LPSTR     lp;
  LPSTR     lpT;
  RECT      rc;

  /*
   * The following variables are used only when compacting the string heap.
   */
  LPSTR     lpString;
  LPSTR     lphStrings;
  int       stringLength;
  LPSTR     itemNumbers;
  int       i;

  if ((WORD)wParam >= (WORD)plb->cMac)
      return(LB_ERR);

  if (plb->cMac==1)
    {
      /* When the item count is 0, we send a resetcontent message so that we
       * can reclaim our string space this way.  
       */
      SendMessage(plb->hwndCtl,LB_RESETCONTENT,0,0L);
      goto FinishUpDelete;
    }

  /* Get the rectangle associated with the last item in the listbox. If it is
   * visible, we need to invalidate it. When we delete an item, everything
   * scrolls up to replace the item deleted so we must make sure we erase the
   * old image of the last item in the listbox. 
   */
    if (LBGetItemRect(plb, plb->cMac-1, (LPRECT)&rc))
    {
        if (IsLBoxVisible(plb))
            InvalidateRect(plb->hwndCtl, (LPRECT)&rc, TRUE);
        else if (!plb->fRedraw)
            plb->fDeferUpdate = TRUE;
    }

  /* Send a WM_DELETEITEM message if this is an owner draw listbox.  
   */
  if (plb->OwnerDraw)
      LBoxDeleteItem(plb,wParam);

  plb->cMac--;

  cb = ((plb->cMac - wParam) * (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                                                 sizeof(lbODitemrgpchData)));
  if (plb->wMultiple != SINGLESEL)
      /*
       * Byte for the selection status of the item.
       */
      cb += (plb->cMac + 1);

  if (plb->OwnerDraw == OWNERDRAWVAR)
      /*
       * One byte for the height of the item.
       */
      cb += (plb->cMac + 1);

#ifdef PMODE
  lp = (LPSTR)MAKELONG(0,plb->rgpch);
#else
  lp = GlobalLock(plb->rgpch);
#endif

  lpT = (lp + (wParam * (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                                            sizeof(lbODitemrgpchData))));

  if (plb->fHasStrings)
    {
      /* If we has strings with each item, then we want to compact the string
       * heap so that we can recover the space occupied by the string of the
       * deleted item.
       */
      /* Get the string which we will be deleting */
      lpString  = ((lplbitemrgpchData)lpT)->stringoffset + 
                  (lphStrings = GlobalLock(plb->hStrings));
      stringLength = lstrlen(lpString)+1; /* include null terminator */

      /* Now compact the string array */
      plb->ichAlloc = plb->ichAlloc - stringLength;
      LCopyStruct(lpString+stringLength, lpString, 
		  plb->ichAlloc+(WORD)(DWORD)lphStrings-(WORD)(DWORD)lpString);
      /* We have to update the string pointers in plb->rgpch since all the
       * string after the deleted string have been moved down stringLength
       * bytes.  Note that we have to explicitly check all items in the list
       * box if the string was allocated after the deleted item since the
       * LB_SORT style allows a lower item number to have a string allocated
       * at the end of the string heap for example.  
       */
      itemNumbers = lp;
      for (i=0; i<=plb->cMac; i++)
         {
           if ((((lplbitemrgpchData)itemNumbers)->stringoffset+lphStrings) > 
               lpString)
               ((lplbitemrgpchData)itemNumbers)->stringoffset -= stringLength;
           ((lplbitemrgpchData)itemNumbers)++;
         }
      GlobalUnlock(plb->hStrings);
    }

  /*
   * Now compact the pointers to the strings (or the long app supplied values
   * if ownerdraw without strings).
   */
  LCopyStruct(lpT + (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                                        sizeof(lbODitemrgpchData)), 
              lpT, cb);

  if (plb->wMultiple != SINGLESEL)
    {
      /* Compress the multiselection bytes */
      lpT = (lp + (plb->cMac * (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                                                   sizeof(lbODitemrgpchData)))
              + wParam);
      LCopyStruct(lpT + 1, lpT, plb->cMac - wParam + 
                  (plb->OwnerDraw==OWNERDRAWVAR ? plb->cMac+1 : 0));
    }

  if (plb->OwnerDraw == OWNERDRAWVAR)
    {
      /* Compress the height bytes */
      lpT = (lp + (plb->cMac * (plb->fHasStrings ? sizeof(lbitemrgpchData) : 
                                     sizeof(lbODitemrgpchData))) + 
                  (plb->wMultiple ? plb->cMac : 0) + wParam);
      LCopyStruct(lpT+1, lpT, plb->cMac - wParam);
    }

#ifndef PMODE
  GlobalUnlock(plb->rgpch);
#endif

   if (((int) wParam == plb->iSel) || (plb->iSel >= plb->cMac))
   {
      plb->iSel = -1;
      if (plb->pcbox)
         CBUpdateEditWindow(plb->pcbox);
   }

   if ((plb->iMouseDown != -1) && ((int) wParam <= plb->iMouseDown))
      plb->iMouseDown = -1;

   if ((int)wParam == plb->iSelBase)
      plb->iSelBase--;

   if (plb->cMac)
      plb->iSelBase = min(plb->iSelBase, plb->cMac-1);
   else
      plb->iSelBase = 0;

   if ((plb->wMultiple == EXTENDEDSEL) && (plb->iSel == -1))
      plb->iSel = plb->iSelBase;

    if (plb->OwnerDraw == OWNERDRAWVAR)
        LBSetCItemFullMax(plb);

   /* We always set a new iTop.  The iTop won't change if it doesn't need to
    * but it will change if:  1. The iTop was deleted or 2. We need to change
    * the iTop so that we fill the listbox.  
    */
   InsureVisible(plb, plb->iTop, FALSE);


FinishUpDelete:
    /* Check if scroll bars need to be shown/hidden */
    LBShowHideScrollBars(plb);
  
    CheckRedraw(plb, TRUE, wParam);
    InsureVisible(plb, plb->iSelBase, FALSE);

  return(plb->cMac);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxDeleteItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR LBoxDeleteItem(plb, item)
register PLBIV	 plb;
int		 item;
/* effects: Sends a WM_DELETEITEM message to the owner of an ownerdraw
 * listbox.  
 */
{
  DELETEITEMSTRUCT dis;
  
  /* Fill the DELETEITEMSTRUCT */
  dis.CtlType	 = ODT_LISTBOX;
  dis.CtlID	 = (WORD)plb->hwndCtl->hMenu;
  dis.itemID	 = item;
  dis.hwndItem	 = plb->hwndCtl;
  /* Set the app supplied data */
  if (plb->fHasStrings)
      dis.itemData = 0L;
  else
      LBGetText(plb, FALSE, item, (LPSTR)&dis.itemData);

  SendMessage(plb->hwndParent,
	      WM_DELETEITEM,
	      (WPARAM)dis.CtlID,
	      (LPARAM)((LPDELETEITEMSTRUCT)&dis));
}

