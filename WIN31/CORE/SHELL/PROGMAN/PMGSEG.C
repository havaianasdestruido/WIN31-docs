/****************************************************************************/
/*									    */
/*  PMGSEG.C -								    */
/*									    */
/*	Program Manager Group Handling Routines 			    */
/*									    */
/****************************************************************************/

#include "progman.h"
#include "dde.h"

#define WORD_MIN -32767
#define WORD_MAX  32767

#ifdef DEBUG
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif

BOOL fFirstLoad = FALSE;

void near pascal UpdateGroup(PGROUP);

void NEAR PASCAL RemoveItemFromList
    (
    PGROUP pGroup,
    PITEM pItem
    )
    // Removes a PITEM from the list.
    {
    PITEM *ppItem;

    // Cause it to be repainted later.
    InvalidateIcon(pGroup, pItem);

    if (pItem == pGroup->pItems)
        {
        // first one in list, must invalidate next one so it paints an active
        // title bar.
        InvalidateIcon(pGroup,pItem->pNext);
        }

    // Remove it from the list.
    for (ppItem = &pGroup->pItems;*ppItem != pItem;
        ppItem = &((*ppItem)->pNext));

    *ppItem = pItem->pNext;

    // Lastly free up the memory.
    LocalFree((HANDLE)pItem);
    }

#ifdef DEBUG
void NEAR PASCAL CheckNonDiscard(HANDLE h)
{
	if (GlobalFlags(h) & GMEM_DISCARDABLE) {
		OutputDebugString("Realloc on discardable memory\r\n");
		_asm { int 3 };
	}
}
#else
#define CheckNonDiscard(h)
#endif

#if 0
// Warn about lock counts and non-discardable groups - generates lots of
// code.
void NEAR PASCAL CheckBeforeLock(HANDLE h)
{
        WORD wFlag;
        static BOOL fDisc = TRUE;
        static BYTE bLocks = 0;
        static HANDLE hObj = 0;

        wFlag = GlobalFlags(h);


        // Output debug messages if an object changes state or we're 
        // examining a new object.  
        if ((BYTE) wFlag != bLocks || hObj!=h)
            {
            DBG(("LockCount (%x) before lock %d\r\n", h, (BYTE)wFlag));
            bLocks = (BYTE) wFlag;
            hObj = h;
            }

        if ((!(wFlag & GMEM_DISCARDABLE)) && (fDisc||hObj!=h))
            {
            DBG(("DANGER! Will Robinson, Group (%x) not discardable\n\r", h));
            fDisc = FALSE;
            hObj = h;
            }
        if ((wFlag & GMEM_DISCARDABLE) && (!fDisc||hObj!=h))
            {
            DBG(("Group (%x) discardable\n\r", h));
            fDisc = TRUE;
            hObj = h;
            }
}
#else
#define CheckBeforeLock(h)
#endif

#ifdef DEBUG
#ifdef PARANOID
/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckRange() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL CheckRange(LPSTR lp1,WORD FAR * lpw1, WORD cb1,
			    LPSTR lp2,WORD w2, WORD cb2,
			    LPSTR lpThing)
{
  WORD w1 = *lpw1;
  WORD e1,e2;

  if (!w1 || w1==w2)
      return;

  if (!cb1)
      cb1 = lstrlen(PTR(*lpw1));

  e1 = w1+cb1;
  e2 = w2+cb2;

  if (w1 < e2 && w2 < e1)
      DebugF("ERROR: %s overlaps %s in %s!!!!\r\n",lp2,lp1,lpThing);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckPointer() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL CheckPointer(LPSTR lp,WORD FAR * lpw,WORD cb, WORD limit)

{
  LPGROUPDEF lpgd;
  LPITEMDEF lpid;

  int i;
  if (!*lpw)
    {
      DebugF("Warning: %s is NULL\r\n", lp);
      return;
    }

  if (!cb)
      cb = lstrlen(PTR(*lpw));

  if (*lpw+cb > limit)
    {
      DebugF("ERROR: %s runs off end of group\r\n", lp);
      return;
    }

  lpgd = (LPGROUPDEF)MAKELONG(0, HIWORD(lpw));
  CheckRange("group name", &lpgd->pName, 0, lp, *lpw, cb, PTR(lpgd->pName));

  for (i=0; i<lpgd->cItems; i++)
    {
      if (!lpgd->rgiItems[i])
	  continue;

      lpid = ITEM(lpgd, i);
      CheckRange("Itemdef",lpgd->rgiItems + i,sizeof(ITEMDEF),lp,*lpw,cb,PTR(lpid->pName));
      CheckRange("Item name",&lpid->pName,0,lp,*lpw,cb,PTR(lpid->pName));
      CheckRange("item command",&lpid->pCommand,0,lp,*lpw,cb,PTR(lpid->pName));
      CheckRange("item icon path",&lpid->pIconPath,0,lp,*lpw,cb,PTR(lpid->pName));
      CheckRange("icon header",&lpid->pHeader,lpid->cbHeader,lp,*lpw,cb,PTR(lpid->pName));
      CheckRange("AND plane",&lpid->pANDPlane,lpid->cbANDPlane,lp,*lpw,cb,PTR(lpid->pName));
      CheckRange("XOR plane",&lpid->pXORPlane,lpid->cbXORPlane,lp,*lpw,cb,PTR(lpid->pName));
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  VerifyGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL VerifyGroup(LPGROUPDEF lpgd)

{
  int	    i;
  LPITEMDEF lpid;
  WORD	    limit = lpgd->cbGroup;

  DebugF("\r\nChecking Group %s\r\n",PTR(lpgd->pName));
  CheckPointer("Group Name",&lpgd->pName,0,limit);

  for (i=0; i<lpgd->cItems; i++)
    {
      if (!lpgd->rgiItems[i])
	  continue;

      lpid = ITEM(lpgd,i);
      DebugF("Checking item %d at %4.4X (%s):\r\n",i,lpgd->rgiItems[i],PTR(lpid->pName));
      CheckPointer("Itemdef",lpgd->rgiItems + i,sizeof(ITEMDEF),limit);
      CheckPointer("Item name",&lpid->pName,0,limit);
      CheckPointer("item command",&lpid->pCommand,0,limit);
      CheckPointer("item icon path",&lpid->pIconPath,0,limit);
      CheckPointer("icon header",&lpid->pHeader,lpid->cbHeader,limit);
      CheckPointer("AND plane",&lpid->pANDPlane,lpid->cbANDPlane,limit);
      CheckPointer("XOR plane",&lpid->pXORPlane,lpid->cbXORPlane,limit);
    }
}
#endif
#endif

// realloc a discardable thing


HANDLE NEAR PASCAL ReAllocDiscardable(HANDLE h, LONG cb)
{
	// make it moveable

	GlobalReAlloc(h, 0L, GMEM_MODIFY | GMEM_MOVEABLE);
	h = GlobalReAlloc(h, cb, GMEM_MOVEABLE);
        if (h)
	    GlobalReAlloc(h, 0L, GMEM_MODIFY | GMEM_DISCARDABLE);

	return h;
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  GroupCheck() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL GroupCheck(PGROUP pGroup)
{
    if (IsReadOnly(pGroup->szPath) && !fExiting)
      {
        pGroup->fRO = TRUE;
        DBG(("PM.GC: Group is Read Only.\n\r"));
	return FALSE;
      }
    
    pGroup->fRO = FALSE;
    return TRUE;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SizeofGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD NEAR PASCAL SizeofGroup(LPGROUPDEF lpgd)
{
    LPTAG lptag;
    WORD cbSeg;
    WORD cb;

    cbSeg = LOWORD(GlobalSize(HIWORD(lpgd)));

    lptag = (LPTAG)((LPSTR)lpgd+lpgd->cbGroup);

    if (LOWORD(lptag)+sizeof(TAG)-sizeof(lptag->rgb)+4 <= cbSeg
	&& lptag->wID == ID_MAGIC
	&& lptag->wItem == 0xFFFF
	&& lptag->cb == sizeof(TAG) + 4 - sizeof(lptag->rgb)
	&& *(LONG FAR *)lptag->rgb == TAG_MAGIC)
      {
	while ((cb = LOWORD(lptag) + sizeof(TAG) - sizeof(lptag->rgb)) <= cbSeg)
	  {
	    if (lptag->wID == ID_LASTTAG)
		return cb;
	    (LPSTR)lptag += lptag->cb;
	  }
      }
    return lpgd->cbGroup;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  AddUpGroupFile() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Calculates the group file's checksum. */

WORD NEAR PASCAL AddUpGroupFile(LPGROUPDEF lpgd)

{
  LPINT 	lpW;
  register WORD wSum = 0;
  register WORD cbFile;

  cbFile = SizeofGroup(lpgd);
  for (lpW=(LPINT)lpgd, cbFile >>= 1; cbFile; cbFile--, lpW++)
      wSum += *lpW;

  return(wSum);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LockGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Given the handle to the group's window, lock the group segment and return
 * a pointer thereto.  Reloads the group segment if it is not in memory.
 */

LPGROUPDEF FAR PASCAL LockGroup(HWND hwndGroup)
{
  LPGROUPDEF	lpgd;
  PGROUP   	pGroup;
  WORD		cbGroup;
  WORD		status;
  PSTR		psz;
  int		fh;

  wLockError = 0;   // No errors.

  /* Find the handle and try to lock it. */
  pGroup = (PGROUP)GetWindowWord(hwndGroup, GWW_PGROUP);
  CheckBeforeLock(pGroup->hGroup);
  lpgd = (LPGROUPDEF)GlobalLock(pGroup->hGroup);

  if (HIWORD(lpgd))
      return lpgd;	// group still in memory

  NukeIconBitmap(pGroup);	// invalidate the bitmap

  /* The group has been discarded, must reread the file... */
  psz = pGroup->szPath;

  /* Find and open the group file. */
  fh = _lopen(pGroup->szPath, OF_READ | OF_SHARE_DENY_NONE);
  if (fh == -1) {
      status = IDS_NOGRPFILE;
      goto LGError1;
  }


  if (!pGroup->dwTime)
      pGroup->dwTime = FileTime(fh);
  else if (pGroup->dwTime != (LONG)FileTime(fh)) {
      wLockError = LOCK_FILECHANGED;
      status = IDS_GRPHASCHANGED;
      if (!fExiting)     // Don't reload changed groups on exit.
        PostMessage(hwndProgman,WM_RELOADGROUP,(WORD)pGroup,0L);
      goto LGError2;
  }

  /* Find the size of the file by seeking to the end. */
  cbGroup = (WORD)_llseek(fh, 0L, 2);

  if (cbGroup < sizeof(GROUPDEF)) {
      status = IDS_BADFILE;
      goto LGError2;
  }

  _llseek(fh, 0L, 0);


  if (!ReAllocDiscardable(pGroup->hGroup, (DWORD)cbGroup)) {
      wLockError = LOCK_LOWMEM;
      status = IDS_LOWMEM;
      psz = NULL;
      goto LGError2;
  }

  lpgd = (LPGROUPDEF)GlobalLock(pGroup->hGroup);

  /* Read the whole group file into memory. */
  status = IDS_BADFILE;
  if (_lread(fh, (LPSTR)lpgd, cbGroup) != cbGroup)
      goto LGError3;

  /* Validate the group file by checking the magic bytes and the checksum. */
  if (lpgd->cbGroup > cbGroup)
      goto LGError3;

  if (AddUpGroupFile(lpgd))
      goto LGError3;

  if (lpgd->dwMagic != GROUP_MAGIC)
      goto LGError3;

  /* Now return the pointer. */
  _lclose(fh);
#ifdef PARANOID
  VerifyGroup(lpgd);
#endif

  return lpgd;		// locked group pointer

LGError3:
  GlobalUnlock(pGroup->hGroup);
  GlobalDiscard(pGroup->hGroup);

LGError2:
  _lclose(fh);

LGError1:
  if (status != IDS_LOWMEM && status != IDS_GRPHASCHANGED && status != IDS_NOGRPFILE)
      MyMessageBox(hwndProgman, IDS_GROUPFILEERR, status, psz, MB_OK 
      | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
  // Special case the group not being found so we can delete it's entry...
  if (status == IDS_NOGRPFILE)
    {
      // If no restrictions then we can fixup progman.ini...
      if (!fNoSave && wEditLevel<1)
        {
          char szGroup[10];
        
          if (MyMessageBox(hwndProgman,IDS_GROUPFILEERR,IDS_NOGRPFILE2,psz, MB_YESNO | MB_ICONHAND | MB_DEFBUTTON1 | MB_SYSTEMMODAL) == IDNO)
            {
              wsprintf(szGroup,"Group%d",pGroup->wIndex); 
              WritePrivateProfileString(szGroups,szGroup,NULL,szINIFile);
              if (!fFirstLoad)
                  PostMessage(hwndProgman,WM_UNLOADGROUP,(WORD)hwndGroup,0L);
            }
        }
      else
        {
          // Restrictions mean that the user can only OK this error...
          MyMessageBox(hwndProgman,IDS_GROUPFILEERR,IDS_NOGRPFILE,psz,MB_OK
              |MB_ICONHAND|MB_SYSTEMMODAL);
        }
    }
  
  ShowWindow(hwndGroup, SW_SHOWMINNOACTIVE);

  return NULL;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  UnlockGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL UnlockGroup(register HWND hwndGroup)
{
  GlobalUnlock(((PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP))->hGroup);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LockItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LPITEMDEF FAR PASCAL LockItem(PGROUP pGroup, PITEM pItem)
{
  LPGROUPDEF	lpgd;

  lpgd = LockGroup(pGroup->hwnd);

  if (!HIWORD(lpgd))
      return((LPITEMDEF)NULL);

  return ITEM(lpgd,pItem->iItem);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  KeepGroupAround() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Sets or unsets the discardable flag for the given group file.  If setting
 * to non-discard, forces the group to be in memory.
 */

HANDLE NEAR PASCAL KeepGroupAround(HWND hwndGroup, BOOL fKeep)

{
  register PGROUP pGroup;
  register WORD flag;
  HANDLE hRet;


  pGroup = (PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP);
  if (fKeep)
    {
#ifdef DEBUGLOCKS
      DBG(("Group being made non-discardable.\n\r"));
#endif

      if (HIWORD(LockGroup(hwndGroup)))
	  UnlockGroup(hwndGroup);	// it is still in memory
      else
	  return NULL;			// failure

      flag = GMEM_MODIFY | GMEM_MOVEABLE;	// make non discardable
    }
  else
    {
#ifdef DEBUGLOCKS
      DBG(("Group being made discardable.\n\r"));
#endif
      flag = GMEM_MODIFY | GMEM_MOVEABLE | GMEM_DISCARDABLE;	// discardable
    }

  hRet = GlobalReAlloc(pGroup->hGroup, 0L, flag);

#ifdef DEBUG
  if (!hRet)
      DebugF("PM.KGA: Realloc failed.\n\r");
#endif

  return hRet;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SaveGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Writes out a group file.  It must already be in memory or the operation
 * is meaningless.  Recalc's the checksum.
 */

BOOL FAR PASCAL SaveGroup(HWND hwndGroup)
{
  LPGROUPDEF	lpgd;
  int      	fh;
  PGROUP   	pGroup;
  WORD		wDosErr;
  WORD		cb;
  WORD		status = 0;
  DWORD		dwOldSize;

  pGroup = (PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP);

  if (IsReadOnly(pGroup->szPath))
    {
      // Don't produce an error message for RO groups.
      return FALSE;
    }

  lpgd = (LPGROUPDEF)GlobalLock(pGroup->hGroup);
  if (!HIWORD(lpgd))
      return FALSE;

#ifdef PARANOID
  VerifyGroup(lpgd);
#endif

  /* Recalculate the file checksum: setting the checksum field should
   * cause the segment's contents to add up to zero.
   */
  lpgd->wCheckSum = 0;
  lpgd->wCheckSum = -(AddUpGroupFile(lpgd));

  // it may already exist

  fh = _lopen(pGroup->szPath, WRITE);

  if (fh == -1)
  	fh = _lcreat(pGroup->szPath, 0);	// try creating it

  if (fh == -1)
    {
      /* We can't open output file. */
      wDosErr = LOWORD(GetDOSErrorCode());
      if (wDosErr == 5 || wDosErr == 13)
	  status = IDS_GRPISRO;
      else
	  status = IDS_NOGRPFILE;
      goto Exit1;
    }

  cb = SizeofGroup(lpgd);

  /* Make sure we can extend the group if necessary, in case the
   * disk is full
   */
  if ((dwOldSize=_llseek(fh, 0L, 2))<(DWORD)cb &&
        (LOWORD(_llseek(fh, (DWORD)(cb-1), 0))!=(cb-1) ||
	_lwrite(fh, &fh, 1)!=1))
    {
      status = IDS_CANTWRITEGRPDISK;
      /* Seek to old size to truncate at that size again
       */
      _llseek(fh, dwOldSize, 0);
    }
  else
    {
      /* Seek back to the beginning and write out the group file
       */
      _llseek(fh, 0L, 0);
      if (_lwrite(fh, (LPSTR)lpgd, cb) != cb)
	  status = IDS_CANTWRITEGRP;
    }

  _lwrite(fh, szNULL, 0);	// truncate if getting smaller

  _lclose(fh);

  pGroup->dwTime = 0L;	// update file time stamp if we need to reload

Exit1:
  GlobalUnlock(pGroup->hGroup);

  if (status && !fExiting)
    {
      MyMessageBox(hwndProgman, IDS_GROUPFILEERR, status, pGroup->szPath, MB_OK | MB_ICONEXCLAMATION|MB_SYSTEMMODAL);

      // REVIEW This won't work if a KeepGroupAround has been called.
      // Clean up after a Save failure will have to be done by the parent.
      /* Force the group to be reset. */
      GlobalDiscard(pGroup->hGroup);
      InvalidateRect(pGroup->hwnd,NULL,TRUE);
    }

  return(status==0);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  AdjustPointers() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Adjusts pointers in the segment after a section is moved up or down. */

void NEAR PASCAL AdjustPointers(LPGROUPDEF lpgd, register WORD iFirst, register int di)

{
  int i;
  LPITEMDEF lpid;

  if (lpgd->pName >= iFirst)
      lpgd->pName += di;

  // NB there's some safety here, if the item is trashed some of these
  // fields will be null and so not >= iFirst and won't be updated.  This
  // makes sure null pointers which are obviously invalid don't get made
  // into seemingly valid ones.

  for (i=0; (WORD)i<lpgd->cItems; i++)
    {
      if (!lpgd->rgiItems[i])
	  continue;

      if (lpgd->rgiItems[i] >= iFirst)
	  lpgd->rgiItems[i] += di;

      lpid = ITEM(lpgd,i);

      if (lpid->pHeader >= iFirst)
	  lpid->pHeader += di;
      if (lpid->pANDPlane >= iFirst)
	  lpid->pANDPlane += di;
      if (lpid->pXORPlane >= iFirst)
	  lpid->pXORPlane += di;
      if (lpid->pName >= iFirst)
	  lpid->pName += di;
      if (lpid->pCommand >= iFirst)
	  lpid->pCommand += di;
      if (lpid->pIconPath >= iFirst)
	  lpid->pIconPath += di;
    }
}



/* Returns the index of a free slot in the item offset array.  If necessary,
 * moves stuff around.
 *
 * in:
 *	pGroup	non discardable group to mess with
 *
 */

WORD NEAR PASCAL FindFreeItemIndex(HANDLE hGroup)
{
  LPGROUPDEF	lpgd;
  LPSTR 	lp1, lp2;
  WORD 		i, cb;

  CheckNonDiscard(hGroup);

  lpgd = MAKELP(hGroup, 0);

  // look for open slots

  for (i=0; i < lpgd->cItems; i++) {
      if (!lpgd->rgiItems[i])
	  return i;	// heres one!
  }

  // Didn't find an empty slot... make some new ones

  cb = SizeofGroup(lpgd);	// Current group+tags size.

  // 64k limit
  if (((LONG)cb + NSLOTS*sizeof(WORD)) > (64 * 1024L))
  	return 0xFFFF;

  cb += NSLOTS*sizeof(WORD);	// Increase size of whole group.

  if (!GlobalReAlloc(hGroup, (DWORD)cb, GMEM_MOVEABLE))
      return 0xFFFF;

  lpgd->cbGroup += NSLOTS*sizeof(WORD);  // Increase space reserved item info.

  // Copy tags junk (which starts at the end of the rgiItems array)
  // up a bit to make room for the bigger array..
  lp1 = (LPSTR)&(lpgd->rgiItems[lpgd->cItems]);
  lp2 = (LPSTR)&(lpgd->rgiItems[lpgd->cItems+NSLOTS]);

  /* Copy everything down in the segment. */
  lmemmove(lp2, lp1, cb-LOWORD(lp2));

  // - Init the new bigger array.
  /* Zero out the new offsets. */ 
  for (i=lpgd->cItems; i < lpgd->cItems+NSLOTS; i++)
      lpgd->rgiItems[i] = 0;

  i = lpgd->cItems;
  
  // Record that we now have more slots.
  lpgd->cItems += NSLOTS;

  /* Fix up all the offsets in the segment.  Since the rgiItems array is
   * part of the group header, all the pointers will change. */

  AdjustPointers(lpgd, 1, NSLOTS*sizeof(WORD));

  return i;
}


/*--------------------------------------------------------------------------
 *									    
 *  DeleteThing() -							    
 *									    
 *
 * Removes a part of the group segment.  Updates everything in the segment
 * but does not realloc.
 *
 *--------------------------------------------------------------------------*/

void NEAR PASCAL DeleteThing(LPVOID lpThing, WORD cbThing)
{
  int	     iThing;
  LPSTR      lp1;
  LPSTR      lp2;
  LPGROUPDEF lpgd;
  WORD	     cb;

  lpgd = MAKELP(HIWORD(lpThing), 0);

  iThing = *(LPINT)lpThing;

  if (!iThing)
       return;

  *(LPINT)lpThing = 0;

  lp1 = MAKELP(HIWORD(lpgd), iThing);

  /* If its a string we're removing, the caller can pass 0 as the length
   * and have it calculated!!!
   */
  if (!cbThing)
      cbThing = 1 + lstrlen(lp1);

  lp2 = lp1 + cbThing;

  cb = SizeofGroup(lpgd);

  lmemmove(lp1, lp2, cb-LOWORD(lp2));

  lpgd->cbGroup -= cbThing;

  AdjustPointers(lpgd, LOWORD(lp1), -cbThing);

#ifdef PARANOID
  VerifyGroup(lpgd);
#endif
}


/*--------------------------------------------------------------------------
 *									    
 *  AddThing() -							    
 *
 * in:
 *	hGroup	group handle, must not be discardable
 *	lpStuff	pointer to data or NULL to init data to zero
 *	cbStuff	count of item (may be 0) if lpStuff is a string
 *
 * Adds an object to the group segment and returns its offset.	Will
 * reallocate the segment if necessary.
 *
 * Handle passed in must not be discardable
 *
 * returns:
 *	0	failure
 *	> 0	offset to thing in the segment
 *
 *--------------------------------------------------------------------------*/

WORD NEAR PASCAL AddThing(HANDLE hGroup, LPSTR lpStuff, WORD cbStuff)

{
  WORD		cb;
  LPGROUPDEF	lpgd;
  WORD		offset;
  LPSTR 	lpT;

  CheckNonDiscard(hGroup);

  if (!cbStuff)
      cbStuff = 1+lstrlen(lpStuff);

  lpgd = MAKELP(hGroup, 0);
  cb = SizeofGroup(lpgd);

  // 64k limit!

  if (((LONG)cbStuff + cb) > (64 * 1024L)) {
#if DEBUG
      OutputDebugString("PM.AT: 64k group size reached\n\r");
#endif
      return 0;
  }

  offset = lpgd->cbGroup;

  // since this is less than 64k lpgd will still be valid

  if (!GlobalReAlloc(hGroup,(DWORD)cb+cbStuff,GMEM_MOVEABLE)) {
#if DEBUG
      OutputDebugString("PM.AT: Realloc Failed - Out of memory\n\r");
#endif
      return 0;
   }

  /* slide the tags up
   */
  lmemmove((LPSTR)lpgd+lpgd->cbGroup+cbStuff,
	   (LPSTR)lpgd+lpgd->cbGroup, cb - lpgd->cbGroup);

  lpgd->cbGroup += cbStuff;

  lpT = (LPSTR)MAKELONG(offset,HIWORD(lpgd));
  if (lpStuff)
      lmemmove(lpT,lpStuff,cbStuff);
  else {
      // zero it
      while (cbStuff--)
	  *lpT++ = 0;
  }

#ifdef PARANOID
  VerifyGroup(lpgd);
#endif

  return offset;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FindTag() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

LPTAG NEAR PASCAL FindTag(LPGROUPDEF lpgd, int item, WORD id)
{
    LPTAG lptag;
    WORD cbSeg;
    WORD cb;

    cbSeg = LOWORD(GlobalSize(HIWORD(lpgd)));

    lptag = (LPTAG)((LPSTR)lpgd + lpgd->cbGroup);

    if (LOWORD(lptag)+sizeof(TAG)-sizeof(lptag->rgb)+4 <= cbSeg
	&& lptag->wID == ID_MAGIC
	&& lptag->wItem == 0xFFFF
	&& lptag->cb == sizeof(TAG) + 4 - sizeof(lptag->rgb)
	&& *(LONG FAR *)lptag->rgb == TAG_MAGIC)
      {
	while ((cb = LOWORD(lptag) + sizeof(TAG) - sizeof(lptag->rgb)) <= cbSeg)
	  {
	    if (((WORD)item == lptag->wItem)
		&& (id == 0 || id == lptag->wID))
	      {
		return lptag;
	      }

	    if (lptag->wID == ID_LASTTAG)
		return NULL;

	    (LPSTR)lptag += lptag->cb;
	  }
      }
    return NULL;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CopyTag() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL CopyTag(LPGROUPDEF lpgd, int item, WORD id, LPSTR lpbuf, int cb)
{
    LPSTR lpt;
    LPTAG lptag;
    WORD cbT;

    lptag = FindTag(lpgd,item,id);

    if (!lptag)
	return 0;

    if ((WORD)cb > lptag->cb)
	cb = lptag->cb;

    cbT = cb;

    for (lpt = lptag->rgb; cbT--; *lpbuf++=*lpt++)
	;

    return cb;
}

// in:
//	hGroup	group handle, can be discardable (alwayws shrink object)
//

void NEAR PASCAL DeleteTag(HANDLE hGroup, int item, WORD id)
{
    LPTAG lptag;
    LPSTR lp1, lp2;
    LPSTR lpend;
    LPGROUPDEF lpgd;

    lpgd = MAKELP(hGroup, 0);

    lptag = FindTag(lpgd,item,id);

    if (!lptag)
	return;

    lp1 = (LPSTR)lptag;

    lp2 = (LPSTR)lptag + lptag->cb;

    lpend = (LPSTR)lpgd + SizeofGroup(lpgd);

    while (lp2 < lpend)
      {
	*lp1++ = *lp2++;
      }

    // always reallocing smaller

    GlobalReAlloc(hGroup,(DWORD)LOWORD(lp1),0);
}


// in:
//	h	group handle, must not be discardable!
//
// returns:
//	0	failure
//	1	success

int NEAR PASCAL AddTag(HANDLE h, int item, WORD id, LPSTR lpbuf, int cb)
{
    LPGROUPDEF lpgd;
    LPTAG lptag;
    WORD fAddFirst;
    WORD cbNew;

    CheckNonDiscard(h);

    if (!cb && lpbuf)
	cb = lstrlen(lpbuf) + 1;

    if (!lpbuf)
	cb = 0;

    DeleteTag(h,item,id);    // remove the old version of the tag, if any

    lpgd = MAKELP(h, 0);

    lptag = FindTag(lpgd,0xFFFF,ID_LASTTAG);

    if (!lptag)
      {
	/* in this case, there are no tags at all, and we have to add
	 * the first tag, the interesting tag, and the last tag
	 */
	cbNew = 3*(sizeof(TAG) - sizeof(lptag->rgb)) + 4 + cb;
	fAddFirst = TRUE;
	lptag = (LPTAG)((LPSTR)lpgd+lpgd->cbGroup);
      }
    else
      {
	/* in this case, only the interesting tag needs to be added
	 * but we count in the last because the delta is from lptag
	 */
	cbNew = 2*(sizeof(TAG) - sizeof(lptag->rgb)) + cb;
	fAddFirst = FALSE;
      }

    // check for 64K limit

    if (LOWORD(lptag) + cbNew < LOWORD(lptag))
	return 0;

    cbNew += LOWORD(lptag);

    if (!GlobalReAlloc(h,(DWORD)cbNew,GMEM_MOVEABLE))
	return 0;

    lpgd = MAKELP(h, 0);
    lptag = MAKELP(h, LOWORD(lptag));

    if (fAddFirst) {
	// add the first tag
	lptag->wID = ID_MAGIC;
	lptag->wItem = 0xFFFF;
	*(LONG FAR *)lptag->rgb = TAG_MAGIC;
	lptag->cb = sizeof(TAG)-sizeof(lptag->rgb)+4;
	(LPSTR)lptag+=lptag->cb;
    }

    // add the tag
    lptag->wID = id;
    lptag->wItem = item;
    lptag->cb = sizeof(TAG) - sizeof(lptag->rgb) + cb;
    if (lpbuf)
	lmemmove(lptag->rgb,lpbuf,cb);
    (LPSTR)lptag += lptag->cb;

    // add the end tag

    lptag->wID = ID_LASTTAG;
    lptag->wItem = 0xFFFF;
    lptag->cb = 0;

    return 1;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  NukeIconBitmap -- Deletes the icon bitmap is one exists for the group   */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL NukeIconBitmap(PGROUP pGroup)
{
  if (pGroup->hbm)
    {
      DeleteObject(pGroup->hbm);
      pGroup->hbm = NULL;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GroupFlag() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD FAR PASCAL GroupFlag(PGROUP pGroup, PITEM pItem, WORD wFlag)
{
    LPGROUPDEF lpgd;
    LPTAG lptag;
    WORD wT = 0;
    WORD wItem;

    if (pItem)
	wItem = pItem->iItem;
    else
	wItem = 0xFFFF;

    lpgd = LockGroup(pGroup->hwnd);
    if (!lpgd)
	return 0;
    lptag = FindTag(lpgd,wItem,wFlag);
    if (!lptag)
	wT = 0;
    else if (lptag->cb == sizeof(TAG)-sizeof(lptag->rgb))
	wT = 1;
    else if (lptag->cb == sizeof(TAG)-sizeof(lptag->rgb)+1)
	wT = lptag->rgb[0];
    else if (lptag->cb == sizeof(TAG)-sizeof(lptag->rgb)+2)
	wT = *(LPINT)lptag->rgb;
    UnlockGroup(pGroup->hwnd);

    return wT;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetGroupTag() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD FAR PASCAL GetGroupTag(PGROUP pGroup, PITEM pItem, WORD id, LPSTR lpT, WORD cb)
{
    WORD wT;
    LPGROUPDEF lpgd;
    WORD wItem;

    if (pItem)
	wItem = pItem->iItem;
    else
	wItem = 0xFFFF;

    lpgd = LockGroup(pGroup->hwnd);
    if (!lpgd)
	return 0;

    wT = CopyTag(lpgd,wItem,id,lpT,cb);
    UnlockGroup(pGroup->hwnd);
    return wT;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ChangeTagID() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ChangeTagID(
    LPGROUPDEF lpgd,
    WORD iOld,
    WORD iNew)
{
  LPTAG lptag;

  while (lptag = FindTag(lpgd,iOld,0))
    {
      lptag->wItem = iNew;
    }

}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ForceUniqueFilename() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* NOTE: There must be an extra byte in the buffer pName points to. */

void FAR PASCAL ForceUniqueFilename(PSTR pName)

{
  register int	i = 0;
  int		i2;
  register PSTR p;
  PSTR		pDot;
  OFSTRUCT	of;

  // Group files are opened using share flags.
  while ((OpenFile(pName, &of, OF_EXIST|OF_SHARE_DENY_NONE)) != -1)
    {
      if (i) 
	{
	  pName[i]++;
	  if (pName[i] == '9'+1)
	      pName[i] = 'A';
	}
      else
	{
	  i2 = 0;
	  pDot = NULL;
	  for (p=pName; *p; p=AnsiNext(p))
	    {
	      switch (*p)
		{
		  case ':':
		  case '\\':
		      pDot = NULL;
		      i2 = 0;
		      break;

		  case '.':
		      if (!pDot)
			  pDot = p;
		      break;

		  default:
		      if (pDot)
			  break;

                      if (IsDBCSLeadByte(*p)) {
                         if (i2 < 6)
                             i2+=2;
                         else
                             pDot = p;
                         break;
                      }
		      if (i2 < 7)
			  i2++;
		      else
			  pDot = p;
		      break;
		}
	    }

	  if (!pDot)
	      pDot = p;

	  i = pDot - pName;

	  *pDot++ = '0';
	  *pDot = NULL;

	  /* Now concatenate the extension from the path in 'of'. */
	  pDot = NULL;
	  for (p=of.szPathName; *p; p = AnsiNext(p))
	    {
	      switch (*p)
		{
		  case ':':
		  case '\\':
		      pDot = NULL;
		      break;

		  case '.':
		      pDot = p;
		      break;
		}
	    }

	  if (pDot)
	      lstrcat(pName,pDot);
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MakeDefaultGroupPath() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL MakeDefaultGroupPath(PSTR pName, PSTR pPath)

{
  register WORD  cb = 0;
  register PSTR  pP = pPath;
  PSTR 	 pT;

  for (pT=pName; *pT && (cb < 8); pT++)
    {
      if (IsDBCSLeadByte(*pT))
        {
          if (cb == 7)
             break; // not enough space to store DBCS
          *pP++ = *pT++;
          *pP++ = *pT;
          cb+= 2;
          continue;
        }
#ifdef JAPAN
      /* Katakana-characters are also valid filename elements */
      if (IsCharAlphaNumeric(*pT) || ((BYTE)*pT >= 0xA0 && (BYTE)*pT <= 0xDF))
#endif
#ifdef KOREA
      if (IsCharAlphaNumeric(*pT) || ((BYTE)*pT >= 0xA1 && (BYTE)*pT <= 0xFE))
#else
      if (IsCharAlphaNumeric(*pT))
#endif
	{
	  *pP++ = *pT;
	  cb++;
	}
    }

  *pP = NULL;

  if (!cb)
      return(FALSE);

  lstrcat(pP, ".GRP");

  ForceUniqueFilename(pPath);

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  Creates an item window (iconic) within a group window.  Assumes that the
 *  group segment is up to date.
 */

PITEM NEAR PASCAL LoadItem(HWND hwndGroup, WORD iItem, BOOL bActivate)

{
  LPGROUPDEF	lpgd;
  LPITEMDEF	lpid;
  PGROUP	pGroup;
  PITEM		pItem;
  PITEM 	*ppItem;

  lpgd = LockGroup(hwndGroup);
  if (!HIWORD(lpgd))
      return NULL;

  pItem = (PITEM)LocalAlloc(LPTR,sizeof(ITEM));
  if (!pItem)
      return NULL;

  pGroup = (PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP);

  NukeIconBitmap(pGroup);

  if (bActivate)
    {
      InvalidateIcon(pGroup, pGroup->pItems);
      pItem->pNext = pGroup->pItems;
      pGroup->pItems = pItem;
        
    }
  else
    {
      ppItem = &pGroup->pItems;
      while (*ppItem)
	{
	  ppItem = &((*ppItem)->pNext);
	}
      pItem->pNext = NULL;
      *ppItem = pItem;
    }

  lpid = ITEM(lpgd, iItem);

  pItem->iItem = iItem;
  pItem->hLastRun = 0;
  SetRectEmpty(&pItem->rcTitle);
  SetRectEmpty(&pItem->rcIcon);

  ComputeIconPosition(pGroup,lpid->pt,&pItem->rcIcon,&pItem->rcTitle,
		      PTR(lpid->pName));

  UnlockGroup(hwndGroup);

  InvalidateIcon(pGroup,pItem);

  return pItem;
}


PITEM FindItemName(LPGROUPDEF lpgd, register PITEM pItem, LPSTR lpTitle)
{
  LPITEMDEF  lpid;

  while (pItem) 
    {
      lpid = ITEM(lpgd, pItem->iItem);

      if (!lstrcmp(lpTitle, PTR(lpid->pName)))
        return pItem;

      pItem = pItem->pNext;
    }

  return NULL;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateNewItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  Creates a new item in the file, and adds a window for it. */

PITEM FAR PASCAL CreateNewItem(
    HWND	    hwndGroup,
    LPSTR	    lpTitle,
    LPSTR	    lpCommand,
    LPSTR	    lpIconPath,
    LPSTR	    lpDefDir,
    WORD	    wHotKey,
    BOOL	    fMinimize,
    WORD	    iIcon,
    HICON	    hIcon,
    LPPOINT	    lppt,
    BOOL	    bActivate)
{
    LPGROUPDEF	    lpgd;
    LPITEMDEF	    lpid;
    WORD	    id;
    WORD	    offset;
    PGROUP 	    pGroup;
    LPSTR	    lpHdr;
    LPSTR	    lpAND;
    LPSTR	    lpXOR;
    WORD	    cbHdr;
    WORD	    cbXOR;
    WORD	    cbAND;
    DWORD	    dwT;
    BOOL	    fFreeIcon;
    WORD	    idError = IDS_LOWMEM;
    PITEM  	    pItem;
    WORD	    cb;
    char	    szCommand[256];
    char	    szExeDir[128];
    char	    szIconExe[MAXITEMPATHLEN+1];
    LPSTR	    lp1, lp2, lp3;

    /* before we do anything, whack the command line and exedir
     */
    for (lp1 = lpCommand, lp2=lp3=szExeDir;
	 *lp1 && *lp1 != ' ';
	 lp1 = AnsiNext(lp1))
      {
	*lp2++ = *lp1;

	/* if its a lead byte copy the trailbyte cause we'll skip it.
	 */
	if (IsDBCSLeadByte(*lp1))
	    *lp2++ = lp1[1];

	/* we know we're looking at the first byte
	 */
	if (*lp1 == ':' || *lp1 == '\\')
	  {
	    lp3 = lp2;
	  }
      }

    *lp2 = 0;

    // If the default dir pointer is NULL then we use the directory
    // component of the command line.  Otherwise we do the normal 
    // path whacking stuff to get everything into 3.0 format.
    if (lpDefDir)
      {
        // We have a valid pointer.
	lstrcpy(szCommand,lpDefDir);
        RemoveLeadingSpaces(szCommand);

        // If a default dir was supplied then go ahead and whack it
        // into 3.0 format otherwise leave it blank.
        if (*lpDefDir)
          {
	    // If there is no '\' seperator, add one.
	    while (IsDBCSLeadByte(*lpDefDir) ? lpDefDir[2] : lpDefDir[1])
	       lpDefDir = AnsiNext(lpDefDir);

	    if (lpDefDir[0] != '\\')
              {
	        lstrcat(szCommand,"\\");
              }
          }  

	// Now add the filename itself.  this puts the command in the
	// 3.0 format: defdir\exename.
	lstrcat(szCommand,lp3);

	// Append the arguments
	lstrcat(szCommand,lp1);

      }
    else
      {  
	/* use the same command line (note def dir is assigned exe dir
	 */
	lstrcpy(szCommand,lpCommand);
      }


    /* now truncate exedir so that it does not include the command filename
     */
    *lp3 = 0;

    pGroup = (PGROUP)GetWindowWord(hwndGroup, GWW_PGROUP);

    if (!GroupCheck(pGroup))
      {
	MyMessageBox(hwndProgman, IDS_GROUPFILEERR, IDS_GROUPRO, pGroup->szPath, MB_OK | MB_ICONEXCLAMATION|MB_SYSTEMMODAL);
	return NULL;
      }

    if (!hIcon)
      {
        lstrcpy(szIconExe, lpIconPath);
        DoEnvironmentSubst(szIconExe, sizeof(szIconExe));
        TagExtension(szIconExe, sizeof(szIconExe));
        StripArgs(szIconExe);
	hIcon = ExtractAssociatedIcon(hAppInstance, szIconExe, &iIcon);
	fFreeIcon = TRUE;
      }
    else
	fFreeIcon = FALSE;

    lpHdr = LockResource(hIcon);
    dwT = DumpIcon(lpHdr, &cbHdr, &lpAND, &lpXOR);
    cbAND = LOWORD(dwT);
    cbXOR = HIWORD(dwT);

    if (!KeepGroupAround(hwndGroup, TRUE))
	goto FreeIcon;

    id = FindFreeItemIndex(pGroup->hGroup);
    if (id == 0xFFFF)
    	goto UnKeepGroup;

    if (id >= CITEMSMAX) {		// check group size limit
	idError = IDS_TOOMANYITEMS;
	goto FreeIcon;
    }

#ifdef JAPAN
  // Fujitsu and Matsushita (Known as Panasoinc) want to use 64x64 big
  // icons for Program manager icons. This will increase the size of
  // group file since the group file contains the actual bitmap of
  // icons. In fact, they lost group capacity. They have only
  // 25 items in each group since the maximum .grp file size
  // is 64K. - yukini
  {
      long lSize;

      lSize = GlobalSize(pGroup->hGroup);
      lSize += (long)sizeof(ITEMDEF);
      lSize += (long)lstrlen(lpTitle) + 1;
      lSize += (long)lstrlen(lpCommand) + 1;
      lSize += (long)lstrlen(lpIconPath) + 1;
      lSize += (long)cbHdr;
      lSize += (long)cbAND;
      lSize += (long)cbXOR;
      if (lSize >= 65536L) {
          idError = IDS_TOOMANYITEMS;
	  goto PuntCreation;
      }
  }
#endif

    lpgd = MAKELP(pGroup->hGroup, 0);

    offset = AddThing(pGroup->hGroup, NULL, sizeof(ITEMDEF));
    if (!offset)
	goto QuitThis;

    lpgd->rgiItems[id] = offset;
    lpid = ITEM(lpgd,id);

    offset = AddThing(pGroup->hGroup, lpTitle, 0);
    if (!offset)
	goto PuntCreation;
    lpid->pName = offset;

    offset = AddThing(pGroup->hGroup, szCommand, 0);
    if (!offset)
	goto PuntCreation;
    lpid->pCommand = offset;

    offset = AddThing(pGroup->hGroup, lpIconPath, 0);
    if (!offset)
	goto PuntCreation;
    lpid->pIconPath = offset;

    offset = AddThing(pGroup->hGroup, lpHdr, cbHdr);
    if (!offset)
	goto PuntCreation;
    lpid->pHeader = offset;

    offset = AddThing(pGroup->hGroup, lpAND, cbAND);
    if (!offset)
	goto PuntCreation;
    lpid->pANDPlane = offset;

    offset = AddThing(pGroup->hGroup, lpXOR, cbXOR);
    if (!offset)
	goto PuntCreation;
    lpid->pXORPlane = offset;

    if (lppt)
	lpid->pt = *lppt;
    else
	lpid->pt.x = lpid->pt.y = -1;

    lpid->iIcon = iIcon;
    lpid->cbHeader = cbHdr;
    lpid->cbANDPlane = cbAND;
    lpid->cbXORPlane = cbXOR;

    UnlockResource(hIcon);
    if (fFreeIcon) {
	DestroyIcon(hIcon);
        fFreeIcon = FALSE;
    }

    if (wHotKey)
	AddTag(pGroup->hGroup,id,ID_HOTKEY,(LPSTR)&wHotKey,sizeof(wHotKey));
    if (fMinimize)
	AddTag(pGroup->hGroup,id,ID_MINIMIZE,NULL,0);
    if (*szExeDir)
	AddTag(pGroup->hGroup,id,ID_APPLICATIONDIR,szExeDir,0);

    pItem = LoadItem(hwndGroup,id,bActivate);

    if (!pItem)
	goto PuntCreation;

    lpid->pt.x = pItem->rcIcon.left;
    lpid->pt.y = pItem->rcIcon.top;

    /* Everything is now set up in the segment. */
    if (!SaveGroup(hwndGroup)) {
        idError = 0;    // Surpress error message because SaveGroup will
                        // have produced one already.
        goto Quiche;
    }

    KeepGroupAround(hwndGroup, FALSE);

    return pItem;

Quiche:
    // Remove all reference to this item.
    RemoveItemFromList(pGroup, pItem);  // "Undo" LoadItem.

PuntCreation:
    DeleteThing(&lpid->pName, 0);
    DeleteThing(&lpid->pCommand, 0);
    DeleteThing(&lpid->pIconPath, 0);
    DeleteThing(&lpid->pANDPlane, lpid->cbANDPlane);
    DeleteThing(&lpid->pXORPlane, lpid->cbXORPlane);
    DeleteThing(&lpid->pHeader, lpid->cbHeader);
    DeleteThing(&lpgd->rgiItems[id], sizeof(ITEMDEF));

QuitThis:
    cb = SizeofGroup(lpgd);

    CheckNonDiscard(pGroup->hGroup);
    GlobalReAlloc(pGroup->hGroup, (DWORD)cb, GMEM_MOVEABLE);

UnKeepGroup:

    KeepGroupAround(hwndGroup, FALSE);

FreeIcon:
    if (fFreeIcon) {
        UnlockResource(hIcon);
	DestroyIcon(hIcon);
    }

    if (idError != 0)
        MyMessageBox(hwndProgman, IDS_GROUPFILEERR, idError, NULL, MB_OK | MB_ICONEXCLAMATION|MB_SYSTEMMODAL);

    // Force re-read of group.
    GlobalDiscard(pGroup->hGroup);

    return NULL;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DeleteItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DeleteItem(PGROUP pGroup, PITEM pItem)
{
  LPGROUPDEF	lpgd;
  LPITEMDEF	lpid;
  WORD		cb;
  LPTAG 	lptag;

  if (!GroupCheck(pGroup)) {
      MyMessageBox(hwndProgman, IDS_GROUPFILEERR, IDS_GROUPRO, pGroup->szPath, MB_OK | MB_ICONEXCLAMATION|MB_SYSTEMMODAL);
      InvalidateIcon(pGroup, pItem);
      return;
  }

  lpgd = LockGroup(pGroup->hwnd);
  if (!HIWORD(lpgd))
      return;

  NukeIconBitmap(pGroup);

  lpid = ITEM(lpgd,pItem->iItem);

  DeleteThing(&lpid->pName, 0);
  DeleteThing(&lpid->pCommand, 0);
  DeleteThing(&lpid->pIconPath, 0);
  DeleteThing(&lpid->pANDPlane, lpid->cbANDPlane);
  DeleteThing(&lpid->pXORPlane, lpid->cbXORPlane);
  DeleteThing(&lpid->pHeader, lpid->cbHeader);
  DeleteThing(&lpgd->rgiItems[pItem->iItem], sizeof(ITEMDEF));

  UnlockGroup(pGroup->hwnd);

  // delete all tags associated with this item
  while (lptag = FindTag(lpgd,pItem->iItem,0))
      DeleteTag(pGroup->hGroup, lptag->wItem, lptag->wID);

  // Don't need Item anymore so delete it.
  RemoveItemFromList(pGroup, pItem);
      
  cb = SizeofGroup(lpgd);

  // always shrinking
  GlobalReAlloc(pGroup->hGroup, (DWORD)cb, GMEM_MOVEABLE);
  
  if (bAutoArrange && !bAutoArranging)
      ArrangeItems(pGroup->hwnd);
  else if (!bAutoArranging)
      CalcGroupScrolls(pGroup->hwnd);

  SaveGroup(pGroup->hwnd);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateItemIcons() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Creates all the item windows... */

void FAR PASCAL CreateItemIcons(register HWND hwndGroup)

{
  LPGROUPDEF	lpgd;
  register int	i;

#ifdef CALLTRACK
  DBG(("PM.CII: \n\r"));
#endif

  lpgd = LockGroup(hwndGroup);
  if (!HIWORD(lpgd))
      return;

  /* Create the items in reverse Z-Order. */
  for (i=lpgd->cItems-1; i >= 0; i--)
    {
      if (lpgd->rgiItems[i])
	  LoadItem(hwndGroup, i, TRUE);
    }

  UnlockGroup(hwndGroup);

  // REVIEW This may be not be needed because LoadGroupWindow does a
  // SetInternalWindowPos which MIGHT already be generating the messages
  // to do this.
  if ((bAutoArrange) && (!bAutoArranging))
      ArrangeItems(hwndGroup);
  else if (!bAutoArranging)
      CalcGroupScrolls(hwndGroup);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*                                                                          */
/* CheckIconResolution() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Makes sure we have the right icons loaded... reextracts and saves
 * the file if not.
 */

void NEAR PASCAL CheckIconResolution(HWND hwndGroup)

{
  LPGROUPDEF	lpgd;
  LPITEMDEF	lpid;
  PGROUP   	pGroup;
  HANDLE	hGroup;
  BOOL		fGottaDoIt = FALSE;
  HDC	    	hdc;
  int		i;
  HICON 	hIcon;
  WORD		cbHdr,cbAND,cbXOR,pHdr,pAND,pXOR;
  LPSTR 	lpHdr,lpAND,lpXOR;
  DWORD 	dwT;
  WORD		wFormat;
  char          szTemp[MAXITEMPATHLEN+1];
  char          szTemp2[40];    // Big enough to hold display driver name.

  // make the group moveable instead of discardable so that
  // our reallocs have a better chance of succeeding.

  if (!KeepGroupAround(hwndGroup, TRUE))
      return;	// failure!

  pGroup = (PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP);
  hGroup = pGroup->hGroup;

  lpgd = MAKELP(hGroup, 0);

#ifdef PARANOID
  VerifyGroup(lpgd);
#endif

  // See if the device driver has changed.
  szTemp[0]='\0';
  GetPrivateProfileString(szSystemBoot, szSystemDisplay, szTemp, szTemp, sizeof(szTemp), szSystemIni);
  GetPrivateProfileString(szSettings, szSystemDisplay, szTemp2, szTemp2, sizeof(szTemp2), szINIFile);
  if (lstrcmp(szTemp, szTemp2) != 0)
    {
//      DBG(("pm.cir: disp driver name change.\n\r"));
      fGottaDoIt = TRUE;
    }

  // Get the new display dimensions.
  hdc = GetDC(NULL);
  wFormat = GetDeviceCaps(hdc, BITSPIXEL) | GetDeviceCaps(hdc, PLANES) * 256;
  ReleaseDC(NULL,hdc);

  fGottaDoIt |= lpgd->wIconFormat != wFormat ||
	       lpgd->cxIcon != (WORD)GetSystemMetrics(SM_CXICON) ||
	       lpgd->cyIcon != (WORD)GetSystemMetrics(SM_CYICON);

  if (!fGottaDoIt)
      goto CleanUpAndLeave;

  DBG(("Extracting icons...\n\r"));

  NukeIconBitmap(pGroup);

  /* Save the new resolution parameters in the group file. */

  lpgd->wIconFormat = wFormat;
  lpgd->cxIcon = GetSystemMetrics(SM_CXICON);
  lpgd->cyIcon = GetSystemMetrics(SM_CYICON);

  // for every item in the group, re-extract

  for (i=0; (WORD)i<lpgd->cItems; ++i) {

      if (!lpgd->rgiItems[i])
	  continue;

      lpid = ITEM(lpgd, i);

      DeleteThing(&lpid->pHeader, lpid->cbHeader);
      DeleteThing(&lpid->pANDPlane, lpid->cbANDPlane);
      DeleteThing(&lpid->pXORPlane, lpid->cbXORPlane);

      lstrcpy(szTemp, PTR(lpid->pIconPath));
      DoEnvironmentSubst(szTemp, sizeof(szTemp));
      TagExtension(szTemp, sizeof(szTemp));
      StripArgs(szTemp);
      hIcon = ExtractAssociatedIcon(hAppInstance, szTemp, &(lpid->iIcon));

      lpHdr = LockResource(hIcon);
      dwT = DumpIcon(lpHdr, &cbHdr, &lpAND, &lpXOR);
      cbAND = LOWORD(dwT);
      cbXOR = HIWORD(dwT);

      pHdr = AddThing(pGroup->hGroup, lpHdr, cbHdr);
      pAND = AddThing(pGroup->hGroup, lpAND, cbAND);
      pXOR = AddThing(pGroup->hGroup, lpXOR, cbXOR);

      UnlockResource(hIcon);
      DestroyIcon(hIcon);

      lpid->pHeader = pHdr;
      lpid->pANDPlane = pAND;
      lpid->pXORPlane = pXOR;
      lpid->cbHeader = cbHdr;
      lpid->cbANDPlane = cbAND;
      lpid->cbXORPlane = cbXOR;

      if (!pHdr || !pAND || !pXOR) {     // Check everythings OK

#ifdef DEBUG
          DebugF("PM.CIR: Corrupted icon/extract failed %s\n\r", PTR(lpid->pName));
#endif
          // delete any partial stuff

          DeleteThing(&lpid->pHeader, lpid->cbHeader);
          DeleteThing(&lpid->pANDPlane, lpid->cbANDPlane);
          DeleteThing(&lpid->pXORPlane, lpid->cbXORPlane);

          // Mark item as being effed - the header is checked by GetItemIcon.
	  lpid->cbHeader = 0;		// This is the important one.
	  lpid->cbANDPlane = 0;
	  lpid->cbXORPlane = 0;

          // Warn user when we're through, not right in the middle.
          fErrorOnExtract = TRUE;
      }
  }

  if (GroupCheck(pGroup))
      SaveGroup(hwndGroup);
  else
      MyMessageBox(hwndProgman, IDS_GROUPFILEERR, IDS_EEGROUPRO, pGroup->szPath, MB_OK | MB_ICONEXCLAMATION|MB_SYSTEMMODAL);
      

CleanUpAndLeave:

  KeepGroupAround(hwndGroup, FALSE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateGroupHandle() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Creates a discarded handle for use as a group handle... on the first
 * LockGroup() the file will be loaded.
 */

HANDLE NEAR PASCAL CreateGroupHandle(void)

{
  register HANDLE   hGroup;

  if (hGroup = GlobalAlloc(GMEM_MOVEABLE | GMEM_DISCARDABLE, 1L))
      GlobalDiscard(hGroup);

  return(hGroup);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  StartupGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void far pascal StartupGroup(HWND hwnd)
{
  PITEM pItemCur, pItemExec;
  LPGROUPDEF lpgd;
  int xLast, yLast;    // Coord of icon to exec.
  int xBest, yBest;    // Coord of next topmost-leftmost icon.
  MSG msg;             // Peek a message.
  PGROUP pGroup;       // The group.

  pGroup = (PGROUP)GetWindowWord(hwnd, GWW_PGROUP);

  // Handle Startup group in icon position order - not Z-order.
  lpgd = LockGroup(hwnd);
  if (!lpgd)
      return;

  // Starts with the top left and works from left to right then
  // top to bottom.
  // This is really naff in terms of speed, but groups are usually 
  // small and the time cost is still small compared to that of execing.
  yLast = WORD_MIN;
  xLast = WORD_MIN;
  for(;;)
    {
      // Init
      xBest = WORD_MAX;
      yBest = WORD_MAX;
      pItemExec = NULL;
      // Find next icon to the right of this one.
      for (pItemCur = pGroup->pItems; pItemCur; pItemCur = pItemCur->pNext)
        {
          // Look for Icon to the right of this one.
          // REVIEW This will ignore icons stacked on top of each other.
          if (pItemCur->rcIcon.top >= yLast
            && pItemCur->rcIcon.top <= yLast + (cyArrange/2) 
            && pItemCur->rcIcon.left < xBest
            && pItemCur->rcIcon.left > xLast)
            {
              pItemExec = pItemCur;
              xBest = pItemCur->rcIcon.left;
            }
          // Check if it'll be suitable for the next row.
          else if (pItemCur->rcIcon.top > yLast + (cyArrange/2) 
            && pItemCur->rcIcon.top < yBest)
            {
              yBest = pItemCur->rcIcon.top;
            }
         
        }

      if (pItemExec)
        {
          // Found one on the current row.
#if DEBUG
          LPITEMDEF lpid;
        
          lpid = LockItem(pGroup,pItemExec);
          OutputDebugString("Starting: ");
          OutputDebugString(PTR(lpid->pCommand));
          OutputDebugString("\n\r");
	  UnlockGroup(pGroup->hwnd);
#endif

          xLast = xBest;
          // Move this item to the top of the z-order so that any searches
          // done during DDE will find the last execed item first.
          // REVIEW This messes with the z-odrder of the startup group.
          BringItemToTop(pGroup, pItemExec, FALSE);
          // Start it up.
          ExecItem(pGroup,pItemExec,FALSE, TRUE);
          // Handle any DDE before doing anything else to stop
          // the message queue from over-flowing.       
          while(PeekMessage(&msg, hwndProgman, 0, 0, PM_REMOVE|PM_NOYIELD))
              {
//              DBG(("PM.SG: Peeking ahead.\n\r"));
              TranslateMessage(&msg);
              DispatchMessage(&msg);
              }
//          DBG(("PM.SG: Nothing to peek.\n\r"));
          
          
        }
      else if (yBest != WORD_MAX)
        {
          // Nothing left on the current row but there is another row.
          yLast = yBest;
          xLast = WORD_MIN;
            
        }
      else
        {
          // Nothing left.
          goto Quit;
        }
    }

Quit:
  UnlockGroup(pGroup->hwnd);
}



//---------------------------------------------------------------------------
BOOL NEAR PASCAL ValidItems(LPGROUPDEF lpgd)
    // Check for null item pointers and item pointers that go out of the group.
    // REVIEW UNDONE this doesn't check that the pointers point to things
    // after the end of the items array.
    {
    int i;
    LPITEMDEF lpid;
    WORD cbGroup;

    if (!lpgd) 
        return FALSE;


    for (i=0; (WORD)i<lpgd->cItems; i++)
        {
        if (!lpgd->rgiItems[i])
	    continue;

        cbGroup = lpgd->cbGroup;

        lpid = ITEM(lpgd,i);
        if (!lpid) 
            return FALSE;
        
        if (lpid->pName > cbGroup)
            return FALSE;
        if (lpid->pCommand > cbGroup)
            return FALSE;
        if (lpid->pIconPath > cbGroup)
            return FALSE;
        if (lpid->pHeader > cbGroup)
            return FALSE;
        if (lpid->pANDPlane > cbGroup)
            return FALSE;
        if (lpid->pXORPlane > cbGroup)
            return FALSE;

        
        }

    }

/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadGroupWindow() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL near pascal IndexUsed(WORD wIndex)
{
    PGROUP pGroup;

    for (pGroup = pFirstGroup; pGroup; pGroup = pGroup->pNext)
	if (pGroup->wIndex == wIndex)
	    return TRUE;

    return FALSE;
}

/*  Creates a group window by sending an MDI create message to the MDI client.
 *  The MDICREATESTRUCT contains a parameter pointer to the name of the group
 *  file to load the remainder of the file from.
 *
 * in:
 *	pGroupFile ANSI file name
 */

HWND FAR PASCAL LoadGroupWindow(PSTR pGroupFile, WORD wIndex)

{
  MDICREATESTRUCT   mdics;
  register PGROUP   pGroup;
  char		    szGroupClass[64];
  LPGROUPDEF	    lpgd;
  WINDOWPLACEMENT   wp;

#ifdef CALLTRACK
  DBG(("PM.LGW:\n\r"));
#endif

  if (!wIndex)
    {
      while (IndexUsed(++wIndex))
	  ;
    }

  if (!LoadString(hAppInstance, IDS_GROUPCLASS, szGroupClass, sizeof(szGroupClass)))
      return(NULL);

  pGroup = (PGROUP)LocalAlloc(LPTR,sizeof(GROUP));
  if (!pGroup)
      return(NULL);

  pGroup->hGroup = CreateGroupHandle();
  pGroup->pItems = NULL;
  pGroup->hbm	 = NULL;
  pGroup->wIndex = wIndex;
  pGroup->dwTime = 0L;

  
  pGroup->szPath = (PSTR)LocalAlloc(LPTR, 1+lstrlen(pGroupFile));
  
  if (!pGroup->szPath)
    {
GoAway:
      GlobalFree(pGroup->hGroup);
      LocalFree((HANDLE)pGroup);
      if (!fLowMemErrYet)
        {
          MyMessageBox(hwndProgman, IDS_OOMEXITTITLE, IDS_LOWMEMONINIT,
            pGroupFile, MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);
          fLowMemErrYet = TRUE; 
        }
          return(NULL);
    }

  lstrcpy(pGroup->szPath, pGroupFile);

  mdics.szTitle = "";		  /* set during wm-create */
  mdics.hOwner = hAppInstance;
  mdics.szClass = szGroupClass;
  mdics.style = WM_VSCROLL|WM_HSCROLL;
  mdics.x = mdics.y = mdics.cx = mdics.cy = CW_USEDEFAULT;
  mdics.lParam = MAKELONG(pGroup,0);

  // REVIEW HACK - Set the auto arranging flag to stop the group being
  // loaded by ArrangingIcons doing a LockGroup  and then producing
  // an error if something goes wrong. We're going to do a lock
  // later on anyway and we don't want two error messages.
  bAutoArranging = TRUE;
  pGroup->hwnd = (HWND)SendMessage(hwndMDIClient, WM_MDICREATE, 0, (DWORD)(LPSTR)&mdics);
  bAutoArranging = FALSE;

  if (!pGroup->hwnd)
    {
      LocalFree((HANDLE)pGroup->szPath);
      goto GoAway;
    }

  // Note that we're about to load a group for the first time.
  // NB Stting this tells LockGroup that the caller can handle the errors.
  fFirstLoad = TRUE;
  lpgd = LockGroup(pGroup->hwnd);
  // The group has been loaded or at least we tried.
  fFirstLoad = FALSE;
  if (!lpgd)
    {
LoadFail:
     /* Loading the group failed somehow... */
// LockGroup now does the tidying up...
#if 0
     // If no restrictions then fixup progman.ini...
     if (!fNoSave && wEditLevel<1)
       {
         wsprintf(szGroupClass,"Group%d",pGroup->wIndex);   // Re-use szGroupClass.
         WritePrivateProfileString(szGroups,szGroupClass,NULL,szINIFile);
       }
#endif
     // Tidy up.
     SendMessage(hwndMDIClient, WM_MDIDESTROY, pGroup->hwnd, 0L);
     LocalFree((HANDLE)pGroup->szPath);
     GlobalFree(pGroup->hGroup);
     LocalFree((HANDLE)pGroup);
     return(NULL);
    }
  if (!ValidItems(lpgd))
    {
    MyMessageBox(hwndProgman, IDS_GROUPFILEERR, IDS_BADFILE, pGroup->szPath, MB_OK 
        | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
    UnlockGroup(pGroup->hwnd);
    goto LoadFail;
    }

  SetWindowText(pGroup->hwnd, PTR(lpgd->pName));

  if (lpgd->nCmdShow) {
      wp.length = sizeof(wp);
      wp.showCmd = lpgd->nCmdShow;
      wp.rcNormalPosition = lpgd->rcNormal;
      wp.ptMinPosition = lpgd->ptMin;
      wp.ptMaxPosition.x = wp.ptMaxPosition.y = 0;
      wp.flags = WPF_SETMINPOSITION;
      SetWindowPlacement(pGroup->hwnd, &wp);
      // SetInternalWindowPos(pGroup->hwnd, lpgd->nCmdShow, &lpgd->rcNormal, &lpgd->ptMin);
  }
  UnlockGroup(pGroup->hwnd);

  CheckIconResolution(pGroup->hwnd);

  CreateItemIcons(pGroup->hwnd);

  /* Link the group. */
  pGroup->pNext = NULL;
  *pLastGroup = pGroup;
  pLastGroup = &pGroup->pNext;
  pCurrentGroup = pGroup;
  CalcChildScroll(pGroup->hwnd, SB_BOTH);

//  pGroup->fRO = IsReadOnly(pGroup->szPath);
  GroupCheck(pGroup);

// Don't do the startup group stuff until after everything has been 
// loaded.
//  StartupGroup(pGroup);

// REVIEW REDUNDANT - CreateItemIcons does a CGS anwway.
//  CalcGroupScrolls(pGroup->hwnd);

  return(pGroup->hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  UnloadGroupWindow() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL UnloadGroupWindow(HWND hwnd)
{
    PGROUP pGroup, *ppGroup;
    PITEM pItem, pItemNext;

    pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);
    // DBG(("PM.UGW: Unloading group %s\n\r", (LPSTR) pGroup->szPath));
    // Destroy the window.
    SendMessage(hwndMDIClient,WM_MDIDESTROY,hwnd,0L);
    // Free the group segment.
    GlobalFree(pGroup->hGroup);
    // Free the local stuff.
    LocalFree((HANDLE)pGroup->szPath);
    // The cached bitmap if there is one.
    if (pGroup->hbm)
      {
        DeleteObject(pGroup->hbm);
        pGroup->hbm = NULL;
      }
    // The item data.
    for (pItem = pGroup->pItems; pItem; pItem = pItemNext)
      {
        pItemNext = pItem->pNext;
        LocalFree((HANDLE) pItem);
      }
    // Remove the group from the linked list.
    for (ppGroup = &pFirstGroup; *ppGroup; ppGroup = &((*ppGroup)->pNext))
      {
	if (*ppGroup == pGroup)
	  {
	    *ppGroup = pGroup->pNext;
	    break;
	  }
      }
    // Lastly, free the group structure itself.
    LocalFree((HANDLE)pGroup);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckGroupFileName() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

PSTR NEAR PASCAL CheckGroupFileName(PSTR p1, PSTR p2)

{
  LPSTR lp4;
  BOOL	bExtensionIsThere;

  bExtensionIsThere = FALSE;

  for (lp4=p1; *lp4; lp4=AnsiNext(lp4))
    {
      if (*lp4 == '.')
	  bExtensionIsThere = TRUE;
      else if (*lp4 == ':' || *lp4 == '\\')
	  bExtensionIsThere = FALSE;
      else if (*lp4 == ' ')
	  *lp4 = '_';
    }
#if 0
  for (lp4=p1; *lp4; lp4++)
    {
      if (*lp4 == '.')
	  bExtensionIsThere = TRUE;
      else if (*lp4 == ':' || *lp4 == '\\')
	  bExtensionIsThere = FALSE;
      else if (*lp4 == ' ')
	  *lp4 = '_';
    }
#endif

  if (bExtensionIsThere)
      return(p1);

  lstrcpy(p2, p1);
  lstrcat(p2, ".GRP");
  return(p2);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  IsGroupAlreadyLoaded() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Determines if the user is trying to load a currently loaded group file. */

BOOL NEAR PASCAL IsGroupAlreadyLoaded(PSTR pPath)

{
  register HWND     hwndT;
  register PGROUP   pGroup;

  for (hwndT=GetWindow(hwndMDIClient, GW_CHILD); hwndT; hwndT=GetWindow(hwndT, GW_HWNDNEXT))
    {
      if (GetWindow(hwndT, GW_OWNER))
	  continue;

      pGroup = (PGROUP)GetWindowWord(hwndT, GWW_PGROUP);
      if (!lstrcmpi(pPath, pGroup->szPath))
        {
	  return(TRUE);
        }
    }
  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateNewGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  This function creates a new, empty group. */

// GroupFile must be ANSI.
HWND FAR PASCAL CreateNewGroup(PSTR pGroupFile, PSTR pGroupName)
{
  HANDLE	hT;
  LPGROUPDEF	lpgd;
  register HDC	hdc;
  int		i;
  int		fh;
  WORD		cb;
  char		szGroupFile[120];
  HWND		hwnd;
  WORD		status = 0;
  OFSTRUCT	of;
  WORD cGroups;

  // Check we're not trying to create too many groups.
  // Count the current number of groups.
  cGroups = 0;

  for (hwnd = GetWindow(hwndMDIClient, GW_CHILD); hwnd; hwnd = GetWindow(hwnd, GW_HWNDNEXT)) {
     if (GetWindow(hwnd, GW_OWNER))
         continue;
     cGroups++;
  }
  if (cGroups >= CGROUPSMAX) {
      status = IDS_TOOMANYGROUPS;
      goto Exit;
  }


  /*** FIX30: Should check for invalid pGroupFile ***/
  if (!pGroupFile || !*pGroupFile) {
      pGroupFile = szGroupFile;
      MakeDefaultGroupPath(pGroupName, szGroupFile);
  } else {
      pGroupFile = CheckGroupFileName(pGroupFile, szGroupFile);

      if (OpenFile(pGroupFile, &of, OF_EXIST|OF_SHARE_DENY_NONE ) != -1) {
          OemToAnsi(of.szPathName, of.szPathName);
          if (IsGroupAlreadyLoaded(of.szPathName)) {
              status = IDS_ALREADYLOADED;
              goto Exit;
          }
          goto LoadGroupFile;
      }
  }

  // Create a new group file.
 
  // REVIEW UNDONE - If no name then make one up from the file name.
  // Use the last part of the path sans extension.
 
  cb = sizeof(GROUPDEF)+(NSLOTS-1)*sizeof(WORD)+lstrlen(pGroupName)+1;

  hT = GlobalAlloc(GHND,(DWORD)cb);

  if (!hT) {
      status = IDS_LOWMEM;
      goto Exit;
  }

  lpgd = MAKELP(hT, 0);

  lpgd->dwMagic = GROUP_MAGIC;
  lpgd->wCheckSum = 0;		  /* adjusted later... */
  lpgd->cbGroup = cb;
  lpgd->nCmdShow = 0;		  /* use MDI defaults	   */
  lpgd->pName = sizeof(GROUPDEF)+(NSLOTS-1)*sizeof(WORD);

  hdc = GetDC(NULL);
  lpgd->wIconFormat = GetDeviceCaps(hdc, BITSPIXEL) + 256*GetDeviceCaps(hdc, PLANES);
  ReleaseDC(NULL, hdc);
  lpgd->cxIcon = GetSystemMetrics(SM_CXICON);
  lpgd->cyIcon = GetSystemMetrics(SM_CYICON);

  lpgd->cItems = NSLOTS;

  for (i=0; i < NSLOTS; i++)
      lpgd->rgiItems[i] = NULL;

  lstrcpy((LPSTR)lpgd+sizeof(GROUPDEF)+(NSLOTS-1)*sizeof(WORD), pGroupName);

  lpgd->wCheckSum = -(AddUpGroupFile(lpgd));

  cb = SizeofGroup(lpgd);

  /* Do it this way in case we lose information during A2O/O2A. */
  status = OpenFile(pGroupFile, &of, OF_PARSE);
  if (status == -1)
    {
      // Illegal path...
      status = IDS_NOGRPFILE;
      goto Exit1;
    }

  OemToAnsi(of.szPathName, of.szPathName);
  fh = _lcreat(of.szPathName, 0);
  if (fh == -1) {
      status = IDS_NOGRPFILE;
      goto Exit1;
  }

  if (_lwrite(fh, (LPSTR)lpgd, cb) != cb)
      status = IDS_CANTWRITEGRP;

  _lclose(fh);

Exit1:
  GlobalFree(hT);

Exit:
  if (status) {
      MyMessageBox(hwndProgman, IDS_GROUPFILEERR, status, pGroupFile, MB_OK | MB_ICONEXCLAMATION|MB_TASKMODAL);
      return NULL;
  }

LoadGroupFile:
  /* The group file now exists on the disk... load it in! */
  fLowMemErrYet = FALSE;
  fErrorOnExtract = FALSE;
  hwnd = LoadGroupWindow(of.szPathName, 0);
  // Change the name of the group if required.
  if (hwnd && pGroupName && *pGroupName)
    {
      // User specifed a new name for the group.
      ChangeGroupTitle(hwnd, pGroupName);
    }

  if (fErrorOnExtract)
    {
      // On observed problem with icon extraction has been to do 
      // with a low memory.
      MyMessageBox(hwndProgman, IDS_OOMEXITTITLE, IDS_LOWMEMONEXTRACT,
          NULL, MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);
    }

  // Save the group section even if SaveSettings is off to stop
  // stupid users from hosing themselves.
  WriteGroupsSection();

  return(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DeleteGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DeleteGroup(HWND hwndGroup)

{
  register PGROUP   pGroup = (PGROUP)GetWindowWord(hwndGroup, GWW_PGROUP);
  PGROUP	    *ppGroup;
  PITEM 	    pItem;
  char		    szT[10];

  /* Destroy the window, the global memory block, and the file. */
  SendMessage(hwndMDIClient, WM_MDIDESTROY, (WORD)hwndGroup, 0L);
  NukeIconBitmap(pGroup);
  GlobalFree(pGroup->hGroup);
  DosDelete(pGroup->szPath);
  wsprintf(szT,"Group%d",pGroup->wIndex);
  WritePrivateProfileString(szGroups,szT,NULL,szINIFile);

  /* Unlink the group structure. */
  for (ppGroup=&pFirstGroup; *ppGroup && *ppGroup != pGroup; ppGroup = &(*ppGroup)->pNext)
      ;

  if (*ppGroup)
      *ppGroup = pGroup->pNext;
#ifdef DEBUG
  else
      DebugF("Group not found in list\r\n");
#endif

  if (pLastGroup == &pGroup->pNext)
      pLastGroup = ppGroup;

  /* Destroying the window should activate another one, but if it is the
   * last one, nothing will get activated, so to make sure punt the
   * current group pointer...
   */
  if (pCurrentGroup == pGroup)
      pCurrentGroup = NULL;

  /* Lastly, toss out the group and item structures. */
  while (pGroup->pItems)
    {
      pItem = pGroup->pItems;
      pGroup->pItems = pItem->pNext;
      LocalFree((HANDLE)pItem);
    }
  LocalFree((HANDLE)pGroup->szPath);
  LocalFree((HANDLE)pGroup);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ChangeGroupTitle() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  Modifies the name of a program group, on the screen and in the file. */

void FAR PASCAL ChangeGroupTitle(HWND hwndGroup, LPSTR lpName)
{
  LPGROUPDEF lpgd;
  PGROUP pGroup;
  HANDLE hGroup;

  // Use the KeepGroup + MAKELP stuff to stop the group from being
  // discardable while we party on it - makes it more likely that any
  // reallocs will succeed.
  // (This replaced a simple LockGroup.)
  if (!KeepGroupAround(hwndGroup, TRUE))
      {
      DBG(("pm.cgt: KGA Failure.\n\r"));
      return;
      }

  SetWindowText(hwndGroup,lpName);

  pGroup = (PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP);
  hGroup = pGroup->hGroup;
  lpgd = MAKELP(hGroup, 0);

  if (!HIWORD(lpgd))
      return;

  DeleteThing(&lpgd->pName,0);  /* Remove the old name. */

  /* Insert the new one. */
  pGroup = (PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP);
  lpgd->pName = AddThing(pGroup->hGroup,lpName,0);

  KeepGroupAround(hwndGroup, FALSE);

  SaveGroup(hwndGroup);  /* Save to disk. */
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetGroupDimensions() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  Saves the size and position of the group file in the group segment, as
 *  as well as the positions of all the item icons
 */

void NEAR PASCAL SetGroupDimensions(HWND hwndGroup)
{
  LPGROUPDEF	lpgd;
  LPITEMDEF	lpid;
  PGROUP pGroup;
  PITEM pItem;
  WORD i;
  WINDOWPLACEMENT wp;

  lpgd = LockGroup(hwndGroup);
  if (!HIWORD(lpgd))
      return;

  // lpgd->nCmdShow = GetInternalWindowPos(hwndGroup, (LPRECT)&lpgd->rcNormal, (LPPOINT)&lpgd->ptMin);
  wp.length = sizeof(wp);
  GetWindowPlacement(hwndGroup, &wp);

  lpgd->nCmdShow = wp.showCmd;
  lpgd->rcNormal = wp.rcNormalPosition;
  lpgd->ptMin    = wp.ptMinPosition;

  pGroup = (PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP);
  NukeIconBitmap(pGroup);	// invalidate the bitmap

  for (pItem=pGroup->pItems; pItem; pItem=pItem->pNext)
    {
      lpid = ITEM(lpgd,pItem->iItem);
      lpid->pt.x = pItem->rcIcon.left;
      lpid->pt.y = pItem->rcIcon.top;

      /* save offset of ITEMDEF for each item
       */
      ChangeTagID(lpgd,pItem->iItem,lpgd->rgiItems[pItem->iItem]);
      pItem->iItem = lpgd->rgiItems[pItem->iItem];
    }

  for (i=0, pItem=pGroup->pItems; pItem; pItem=pItem->pNext, i++)
    {
      /* write offsets back out in Z order and update the index
       */
      ChangeTagID(lpgd,pItem->iItem,i);
      lpgd->rgiItems[i] = pItem->iItem;
      pItem->iItem = i;
    }

  /* Clear out remaining pointers to prevent duped item wierdness. */
  while (i < lpgd->cItems)
      lpgd->rgiItems[i++] = 0;

  UnlockGroup(hwndGroup);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  WriteGroupsSection() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL WriteGroupsSection()

{
  PGROUP   	pGroup;
  HANDLE	hCursor;
  HWND     	hwndGroup;
  OFSTRUCT	of;
  LPGROUPDEF	lpgd;
  char		szT[66];
  char		szOrd[CGROUPSMAX*3+7];
  static char	szFmt[] = "Group%d";
  WORD          cGroups;

  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
  ShowCursor(TRUE);

  if (!(hwndGroup = GetWindow(hwndMDIClient, GW_CHILD)))
      goto WPIExit;

  hwndGroup = GetWindow(hwndGroup, GW_HWNDLAST);

  szOrd[0] = 0;
  cGroups = 0;

  for (; hwndGroup; hwndGroup=GetWindow(hwndGroup, GW_HWNDPREV))
    {
      // Check to make sure we're not out of room for the order
      // string.
      if (cGroups > CGROUPSMAX)
        {
          MessageBeep(0);
          DBG(("pm.wgs: Internal Error. Too many groups have been created.\n\r"));
          break;
        }

      if (GetWindow(hwndGroup, GW_OWNER))
	  continue;

      pGroup = (PGROUP)GetWindowWord(hwndGroup, GWW_PGROUP);

      if (!pGroup->szPath || !*pGroup->szPath)
	{
	  if (pGroup->szPath)
	      LocalFree((HANDLE)pGroup->szPath);

	  pGroup->szPath = (PSTR)LocalAlloc(LPTR, 14);
	  if (!pGroup->szPath)
	      continue;

	  lpgd = LockGroup(hwndGroup);
	  if (!HIWORD(lpgd))
	      continue;

	  lstrcpy(szT, PTR(lpgd->pName));
	  if (!MakeDefaultGroupPath(szT, pGroup->szPath))
	    {
	      /*** FIX30: What do we do here? ***/
	      MessageBeep(0);
	      continue;
	    }
	  UnlockGroup(hwndGroup);
	}

      if (OpenFile(pGroup->szPath, &of, OF_PARSE) < 0)
	{
	  /*** FIX30: What do we do here? ***/
	  MessageBeep(0);
	  continue;
	}

      wsprintf(szT, szFmt, pGroup->wIndex);
      lstrcat(szOrd, " ");
      lstrcat(szOrd, szT+CCHGROUP);

      // Strings in progman ini file are ANSI.
      OemToAnsi(of.szPathName, of.szPathName);
      WritePrivateProfileString(szGroups, szT, of.szPathName, szINIFile);
      cGroups++;
    }

  WritePrivateProfileString(szSettings,szOrder,szOrd,szINIFile);

WPIExit:
  ShowCursor(FALSE);
  SetCursor(hCursor);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  WriteINIFile() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL WriteINIFile()
{
  char szT[40];
  HANDLE hCursor;
  HWND hwndGroup;
  BOOL fStatus;
  WINDOWPLACEMENT wp;

  // NB The display driver line is written out by CheckIconResolution so
  // that it's updated regardless of the save settings state.

  // Don't save if restricted.
  if (fNoSave)
      return;

  fLowMemErrYet = FALSE;

  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
  ShowCursor(TRUE);

  // i = GetInternalWindowPos(hwndProgman, &rc, NULL);

  wp.length = sizeof(wp);
  GetWindowPlacement(hwndProgman, &wp);

  if (wp.showCmd == SW_SHOWMINNOACTIVE)
      wp.showCmd = SW_SHOWNORMAL;

  wsprintf(szT, "%d %d %d %d %d", wp.rcNormalPosition.left, wp.rcNormalPosition.top, wp.rcNormalPosition.right, wp.rcNormalPosition.bottom, wp.showCmd);

  fStatus = WritePrivateProfileString(szSettings, "Window", szT, szINIFile);

  if (!bLoadEvil)
      WriteGroupsSection();

  hwndGroup = GetWindow(hwndMDIClient, GW_CHILD);
  if (!hwndGroup)
      goto WCFExit;

  for (hwndGroup=GetWindow(hwndGroup, GW_HWNDLAST); hwndGroup; hwndGroup=GetWindow(hwndGroup, GW_HWNDPREV))
    {
      if (GetWindow(hwndGroup, GW_OWNER))
	  continue;

      /* Save the latest sizes and positions. */
      SetGroupDimensions(hwndGroup);
      if (wLockError == LOCK_LOWMEM && !fLowMemErrYet)
        {
          // No more error messages.
          fLowMemErrYet = TRUE;
          wLockError = 0;
          // Warn user that some settings couldn't be saved.
          MyMessageBox(hwndProgman, IDS_OOMEXITTITLE, IDS_LOWMEMONEXIT, NULL,
            MB_OK | MB_ICONHAND | MB_SYSTEMMODAL);    
        }
      SaveGroup(hwndGroup);
    }

WCFExit:
  ShowCursor(FALSE);
  SetCursor(hCursor);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  GetItemCommand() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL GetItemCommand(
    PGROUP pGroup,
    PITEM pItem,
    LPSTR lpCommand,
    LPSTR lpDir)
{
    BYTE b=0;
    LPSTR lp1, lp2, lp3;
    LPGROUPDEF lpgd;
    LPITEMDEF lpid;

    if (!GetGroupTag(pGroup,pItem,ID_APPLICATIONDIR,lpCommand,MAXITEMPATHLEN))
      {
	// the application directory is not defined
	*lpCommand = 0;
      }

    lpgd = LockGroup(pGroup->hwnd);
    if (!lpgd)
      {
	*lpCommand = 0;
	*lpDir = 0;
	return;
      }
    lpid = ITEM(lpgd,pItem->iItem);

    for (lp1 = PTR(lpid->pCommand), lp2 = lp3 = lpDir;
	*lp1 && *lp1 != ' ';
	lp1 = AnsiNext(lp1))
      {
	*lp3++ = *lp1;
	if (*lp1 == ':' || *lp1 == '\\')
	    lp2 = lp3;
      }

    // work around stupid c6a bug
    *lp3 = b;

    /* we are assuming the exe dir contains the necessary separator
     * add the filename to the command line
     */
    lstrcat(lpCommand,lp2);

    /* add the arguments to the command line
     */
    lstrcat(lpCommand,lp1);

    /* truncate the command name from the exe path.  note this implies
     * that if there is no path, lpDir will be empty
     */
    *lp2 = 0;
    lp2 = AnsiPrev(lpDir,lp2);
    if (*lp2 == '\\' && *AnsiPrev(lpDir,lp2) != ':')
	*lp2 = 0;

    UnlockGroup(pGroup->hwnd);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CopyItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

PITEM FAR PASCAL DuplicateItem(
    PGROUP pGroup,
    PITEM pItem,
    PGROUP pGNew,
    LPPOINT lppt)
{
    WORD	  iIcon;
    LPITEMDEF	  lpid;
    char	  szCommand[256];
    char	  szDefDir[128];
    char	  szIconPath[128];
    char	  szName[64];

    lpid = LockItem(pGroup,pItem);
    if (lpid == 0L)
	return(NULL);

    lstrcpy(szName,PTR(lpid->pName));
    lstrcpy(szIconPath,PTR(lpid->pIconPath));
    iIcon = lpid->iIcon;
    UnlockGroup(pGroup->hwnd);

    GetItemCommand(pGroup,pItem,szCommand,szDefDir);

    return CreateNewItem(pGNew->hwnd,szName,szCommand,szIconPath,szDefDir,
			 GroupFlag(pGroup,pItem,ID_HOTKEY),
			 GroupFlag(pGroup,pItem,ID_MINIMIZE),
			 iIcon,NULL,lppt, TRUE);
}
