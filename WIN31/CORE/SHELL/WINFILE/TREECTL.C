/****************************************************************************/
/*									    */
/*  TREECTL.C - 							    */
/*									    */
/*	Windows Directory Tree Window Proc Routines			    */
/*									    */
/****************************************************************************/

#define PUBLIC		 // avoid collision with shell.h
#include "winfile.h"
#include "treectl.h"
#include "lfn.h"
#include "winnet.h"
#include "wfcopy.h"

#define WS_TREESTYLE (WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL | LBS_OWNERDRAWFIXED | LBS_NOINTEGRALHEIGHT | LBS_WANTKEYBOARDINPUT | LBS_DISABLENOSCROLL)

WORD	cNodes;
BOOL	bCancelTree;


void	NEAR PASCAL RectTreeItem(HWND hwndLB, register int iItem, BOOL bFocusOn);
void	NEAR PASCAL GetTreePathIndirect(PNODE pNode, register PSTR szDest);
void	NEAR PASCAL GetTreePath(PNODE pNode, register PSTR szDest);
void	NEAR PASCAL ScanDirLevel(PNODE pParentNode, PSTR szPath, WORD view);
DWORD	NEAR PASCAL InsertDirectory(HWND hwndTreeCtl, PNODE pParentNode, WORD iParentNode, PSTR szName);
BOOL	NEAR PASCAL ReadDirLevel(HWND hwndTreeCtl, PNODE pParentNode, PSTR szPath, 
			WORD nLevel, int iParentNode, WORD wAttribs, BOOL bFullyExpand, PSTR szAutoExpand);
void	NEAR PASCAL FillTreeListbox(HWND hwndTreeCtl, PSTR szDefaultDir, BOOL bFullyExpand, BOOL bDontSteal);
DWORD	NEAR PASCAL FindItemFromPath(HWND hwndLB, LPSTR lpszPath, BOOL bReturnParent);

void far pascal CheckEscapes(PSTR);


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetTreePathIndirect() -						    */
/*									    */
/*  build a complete path for a given node in the tree by recursivly	    */
/*  traversing the tree structure					    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL GetTreePathIndirect(PNODE pNode, register PSTR szDest)
{
  register PNODE    pParent;

  pParent = pNode->pParent;

  if (pParent)
      GetTreePathIndirect(pParent, szDest);

  lstrcat(szDest, pNode->szName);

  if (pParent)
      lstrcat(szDest, "\\");
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetTreePath() -							    */
/*									    */
/*  build a complete path for a given node in the tree			    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL GetTreePath(PNODE pNode, register PSTR	szDest)
{
  szDest[0] = NULL;
  GetTreePathIndirect(pNode, szDest);

  /* Remove the last backslash (unless it is the root directory). */
  if (pNode->pParent)
      szDest[lstrlen(szDest)-1] = NULL;
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  ScanDirLevel() -							    */
/*									    */
/*  look down to see if this node has any sub directories		    */
/*									    */
/*--------------------------------------------------------------------------*/
// szPath is ANSI

void NEAR PASCAL ScanDirLevel(PNODE pParentNode, PSTR szPath, WORD view)
{
  BOOL bFound;
  LFNDTA DTA;

  /* Add '*.*' to the current path. */
  lstrcpy(szMessage, szPath);
  AddBackslash(szMessage);
  lstrcat(szMessage, szStarDotStar);

  /* Search for the first subdirectory on this level. */
  FixAnsiPathForDos(szMessage);
  bFound = !WFFindFirst(&DTA, szMessage, ATTR_DIR | view);

  while (bFound)
    {
      /* Is this not a '.' or '..' directory? */
      if ((DTA.szName[0] != '.') && (DTA.Attrib & ATTR_DIR))
	{
	  pParentNode->wFlags |= TF_HASCHILDREN;
	  bFound = FALSE;
	}
      else
	  /* Search for the next subdirectory. */
	  bFound = !WFFindNext(&DTA);
    }

  WFFindClose(&DTA);
}


#if 0

//
// InsertDirectory()
//
// slow order N**2 insert code!
//
// creates and inserts a new node in the tree, this also sets
// the TF_LASTLEVELENTRY bits to mark a branch as being the last
// for a given level as well as marking parents with
// TF_HASCHILDREN | TF_EXPANDED to indicate they have been expanded
// and have children.
//


DWORD NEAR PASCAL InsertDirectory(HWND hwndTreeCtl, PNODE pParentNode, WORD iParentNode, PSTR szName)
{
  WORD	   len, x;
  WORD	   iNode;
  PNODE    pNode;
  PNODE    pTempNode;
  PNODE    pLastNode;
  DWORD    dwTemp;
  HWND	   hwndLB;

  len = lstrlen(szName);

  /* Create a new node for the directory. */
  pNode = (PNODE)LocalAlloc(LPTR, sizeof(NODE)+len);
  if (!pNode)
      return NULL;

  pNode->pParent = pParentNode;
  pNode->nLevels = pParentNode->nLevels + (BYTE)1;
  pNode->wFlags  = NULL;
  pNode->iNetType = -1;

  lstrcpy(pNode->szName, szName);

  /* The parent node has children and is expanded. */
  pParentNode->wFlags |= TF_HASCHILDREN | TF_EXPANDED;

  hwndLB = GetDlgItem(hwndTreeCtl, IDCW_TREELISTBOX);

  // computing the real text extent is too slow so we aproximate 
  // with the following (note, we don't keep this on a per tree
  // basis so it is kinda bogus anyway)

  x = len * dxText;	

  if (x > xTreeMax) {
      xTreeMax = x;
  }

  iNode = iParentNode;
  pTempNode = NULL;

  do {
      pLastNode = pTempNode;

      /* Search past all of the sub-directories. */
      do {
  	  iNode++;
	  if ((WORD)SendMessage(hwndLB, LB_GETTEXT, iNode, (DWORD)(LPSTR)&dwTemp) == LB_ERR)
	      goto InsertAtEnd;

	  pTempNode = (PNODE)dwTemp;
      } while (pTempNode->nLevels > pNode->nLevels);

      /* Are we still on our own level? */
      if (pTempNode->nLevels < pNode->nLevels) {
InsertAtEnd:
	  /* We've reached the end of this branch. Insert here. */
	  if (pLastNode)
	      pLastNode->wFlags &= ~TF_LASTLEVELENTRY;
	  pNode->wFlags |=  TF_LASTLEVELENTRY;
	  break;
      }
  } while (lstrcmpi(pTempNode->szName, pNode->szName) < 0);

  SendMessage(hwndLB, LB_INSERTSTRING, iNode, SHOVEIT(pNode));

  return MAKELONG(iNode, pNode);
}
#else


// wizzy cool recursive path compare routine
//
// p1 and p2 must be on the same level (p1->nLevels == p2->nLevels)

int NEAR PASCAL ComparePath(PNODE p1, PNODE p2)
{
	int ret;

	if (p1 == p2) {
		return 0;	// equal (base case)
	} else {
		
		ret = ComparePath(p1->pParent, p2->pParent);

		if (ret == 0) {
			// parents are equal

			ret = lstrcmp(p1->szName, p2->szName);
#if 0
			{
			char buf[200];
			wsprintf(buf, "Compare(%s, %s) -> %d\r\n", (LPSTR)p1->szName, (LPSTR)p2->szName, ret);
			OutputDebugString(buf);
			}
#endif
		} 

		// not equal parents, propagate up the call tree
		return ret;
	}
}


int NEAR PASCAL CompareNodes(PNODE p1, PNODE p2)
{
	PNODE p1save, p2save;
	int ret;

	p1save = p1;
	p2save = p2;

	// get p1 and p2 to the same level

	while (p1->nLevels > p2->nLevels)
		p1 = p1->pParent;

	while (p2->nLevels > p1->nLevels)
		p2 = p2->pParent;

	// compare those paths

	ret = ComparePath(p1, p2);

	if (ret == 0)
		ret = (int)p1save->nLevels - (int)p2save->nLevels;

	return ret;
}


//
// InsertDirectory()
//
// wizzy quick n log n binary insert code!
//
// creates and inserts a new node in the tree, this also sets
// the TF_LASTLEVELENTRY bits to mark a branch as being the last
// for a given level as well as marking parents with
// TF_HASCHILDREN | TF_EXPANDED to indicate they have been expanded
// and have children.
//

DWORD NEAR PASCAL InsertDirectory(HWND hwndTreeCtl, PNODE pParentNode, WORD iParentNode, PSTR szName)
{
  WORD	len, x;
  PNODE pNode, pMid;
  DWORD dwTemp;
  HWND	hwndLB;
  int	iMin;
  int	iMax;
  int	iMid;

  len = lstrlen(szName);

  pNode = (PNODE)LocalAlloc(LPTR, sizeof(NODE)+len);
  if (!pNode)
      return NULL;

  pNode->pParent = pParentNode;
  pNode->nLevels = pParentNode ? (pParentNode->nLevels + (BYTE)1) : (BYTE)0;
  pNode->wFlags  = (BYTE)NULL;
  pNode->iNetType = -1;
#ifdef LFN
  if (IsLFN(szName)) {
	pNode->wFlags |= TF_LFN;
  }
#endif
  lstrcpy(pNode->szName, szName);

  if (pParentNode)
      pParentNode->wFlags |= TF_HASCHILDREN | TF_EXPANDED;	// mark the parent

  hwndLB = GetDlgItem(hwndTreeCtl, IDCW_TREELISTBOX);

  // computing the real text extent is too slow so we aproximate 
  // with the following (note, we don't keep this on a per tree
  // basis so it is kinda bogus anyway)

  x = (len + 2 * pNode->nLevels) * dxText;	

  if (x > xTreeMax) {
      xTreeMax = x;
  }

  iMax = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

  if (iMax > 0) {

	// do a binary insert

	iMin = iParentNode + 1;
  	iMax--;		// last index

  	do {
  		iMid = (iMax + iMin) / 2;

		SendMessage(hwndLB, LB_GETTEXT, iMid, (DWORD)(LPSTR)&dwTemp);
		pMid = (PNODE)dwTemp;

		if (CompareNodes(pNode, pMid) > 0)
			iMin = iMid + 1;
		else
			iMax = iMid - 1;

  	} while (iMax > iMin);

	SendMessage(hwndLB, LB_GETTEXT, iMax, (DWORD)(LPSTR)&dwTemp);
	if (CompareNodes(pNode, (PNODE)dwTemp) > 0)
		iMax++;		// insert after this one
  }

  // now reset the TF_LASTLEVEL flags as appropriate

  // look for the first guy on our level above us and turn off 
  // his TF_LASTLEVELENTRY flag so he draws a line down to us

  iMid = iMax - 1;

  while (iMid >= 0) {
  	SendMessage(hwndLB, LB_GETTEXT, iMid--, (DWORD)(LPSTR)&dwTemp);
	pMid = (PNODE)dwTemp;
	if (pMid->nLevels == pNode->nLevels) {
		pMid->wFlags &= ~TF_LASTLEVELENTRY;
		break;
	} else if (pMid->nLevels < pNode->nLevels)
		break;
  }

  // if no one below me or the level of the guy below is less, then
  // this is the last entry for this level

  if (((int)SendMessage(hwndLB, LB_GETTEXT, iMax, (DWORD)(LPSTR)&dwTemp)
	== LB_ERR) || (((PNODE)dwTemp)->nLevels < pNode->nLevels))
      pNode->wFlags |=  TF_LASTLEVELENTRY;

  SendMessage(hwndLB, LB_INSERTSTRING, iMax, SHOVEIT(pNode));

  return MAKELONG(iMax, pNode);
}
#endif

// this yeilds control to other apps and allows us to process
// messages and user input.  to avoid overrunning the stack
// from multiple tree reads being initiated at the same	time 
// we check how much space we have on the stack before we yield

extern WORD end;	// C compiler end of static data symbol
extern WORD PASCAL pStackTop;


WORD FAR PASCAL StackAvail(VOID)
{
_asm	mov	ax,sp
_asm	sub	ax,pStackTop
  if (0) return 0;	// get rid of warning, optimized out
}


void FAR PASCAL wfYield(void)
{
	MSG msg;
	WORD free_stack;

	free_stack = StackAvail();

#if 0
	{
	char buf[30];

	wsprintf(buf, "free stack: %d\r\n", free_stack);
	OutputDebugString(buf);
	}
#endif

	if (free_stack < 1024*4) {
#if 0
		char buf[40];
		wsprintf(buf, "not enough stack %d\r\n", free_stack);
		OutputDebugString(buf);
#endif
		return;
	}

	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
		if (!TranslateMDISysAccel(hwndMDIClient, &msg) &&
    		    (!hwndFrame || !TranslateAccelerator(hwndFrame, hAccel, &msg))) {
    			TranslateMessage(&msg);
    			DispatchMessage(&msg);
		}
	}
}


int iReadLevel = 0;	// global.  if !0 someone is reading a tree


//--------------------------------------------------------------------------
//									    
// ReadDirLevel() -							    
//									    
// this does a depth first search of the dir tree.  note, a bredth	    
// first implementation did not perform any better.			    
//									    
// szPath		a directory path that MUST EXIST long enough
//			to hold the full path to the largest directory
//			that will be found (MAXPATHLEN).  this is an
//			ANSI string.  (ie C:\ and C:\FOO are valid)
// nLevel		level in the tree
// iParentNode		index of parent node
// wAttribs		attributes to filter with
// bFullyExpand		TRUE means expand this node fully
// szAutoExpand		list of directories to autoexpand ANSI
//			(eg. for "C:\foo\bar\stuff" 
//			"foo" NULL "bar" NULL "stuff" NULL NULL)
//
// returns:
//	TRUE		tree read sucessful
//	FALSE		user abort or bogus tree read
//--------------------------------------------------------------------------

BOOL NEAR PASCAL ReadDirLevel(
	HWND hwndTreeCtl, PNODE pParentNode, PSTR szPath, 
	WORD nLevel, int iParentNode, WORD wAttribs, 
	BOOL bFullyExpand, PSTR szAutoExpand)
{
  PSTR	    szEndPath;
  LFNDTA    DTA;
  LONG	    dwTemp;
  int	    iNode;
  BOOL	    bFound;
  PNODE	    pNode;
  BOOL	    bAutoExpand;
  BOOL	    bResult = TRUE;
  WORD	    view;
  HWND	    hwndParent;
  HWND	    hwndDir;
  HANDLE    hDTA;
  LPDTASTUFF lpDTA;
  int count;
  RECT rc;

  if (StackAvail() < 1024*2)
      return(TRUE);

  hwndParent = GetParent(hwndTreeCtl);

  view = GetWindowWord(hwndParent, GWW_VIEW);

  // we optimize the tree read if we are not adding pluses and
  // we find a directory window that already has read all the
  // directories for the path we are about to search.  in this
  // case we look through the DTA structure in the dir window
  // to get all the directories (instead of calling FindFirst/FindNext).
  // in this case we have to disable yielding since the user could
  // potentialy close the dir window that we are reading, or change
  // directory.

  hDTA = NULL;

  if (!(view & VIEW_PLUSES)) {

  	if ((hwndDir = HasDirWindow(hwndParent)) &&
      	    (GetWindowWord(hwndParent, GWW_ATTRIBS) & ATTR_DIR)) {

		SendMessage(hwndDir, FS_GETDIRECTORY, sizeof(szMessage), (DWORD)(LPSTR)szMessage);
		StripBackslash(szMessage);

        	if (!lstrcmpi(szMessage, szPath)) {
			SendMessage(hwndDir, FS_GETFILESPEC, sizeof(szMessage), (DWORD)(LPSTR)szMessage);

			if (!lstrcmp(szMessage, szStarDotStar)) {
				if (hDTA = GetWindowWord(hwndDir, GWW_HDTA)) {
					lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
					count = (int)lpDTA->Length;
				}
			}
		}
  	}
  }

  SetWindowWord(hwndTreeCtl, GWW_READLEVEL, GetWindowWord(hwndTreeCtl, GWW_READLEVEL) + 1);
  iReadLevel++;		// global for menu code

  szEndPath = (PSTR)(szPath + lstrlen(szPath));

  /* Add '\*.*' to the current path. */
  AddBackslash(szPath);
  lstrcat(szPath, szStarDotStar);

  if (hDTA) {
  	// steal the entry from the dir window
	lpDTA = GETDTAPTR(lpDTA, lpDTA->wSize);

	// search for any "real" directories

  	while (count > 0 && (!(lpDTA->Attrib & ATTR_DIR) || (lpDTA->Attrib & ATTR_PARENT))) {
		lpDTA = GETDTAPTR(lpDTA, lpDTA->wSize);
		count--;
	}

	if (count > 0) {
		bFound = TRUE;
		lmemcpy(&(DTA.Attrib), &(lpDTA->Attrib), IMPORTANT_DTA_SIZE + lstrlen(lpDTA->szName));
	} else
		bFound = FALSE;
  } else {
  	// get first file from DOS
	lstrcpy(szMessage, szPath);
  	FixAnsiPathForDos(szMessage);
  	bFound = !WFFindFirst(&DTA, szMessage, wAttribs);
  }

  // for net drive case where we can't actually see what is in these
  // direcotries we will build the tree automatically

  if (!bFound && *szAutoExpand) {
      PSTR p;

      p = szAutoExpand;
      szAutoExpand += lstrlen(szAutoExpand) + 1;
     
      dwTemp = InsertDirectory(hwndTreeCtl, pParentNode, iParentNode, p);
      iNode = LOWORD(dwTemp);
      pNode = (PNODE)HIWORD(dwTemp);
      pParentNode->wFlags |= TF_DISABLED;
     
      /* Construct the path to this new subdirectory. */
      *szEndPath = 0;		// remove old stuff
      AddBackslash(szPath);
      lstrcat(szPath, p);
     
      ReadDirLevel(hwndTreeCtl, pNode, szPath, nLevel+1, iNode, wAttribs, bFullyExpand, szAutoExpand);
  }

  while (bFound) {

      wfYield();

      if (bCancelTree) {
          bResult = FALSE;
	  if (bCancelTree == 2)
	  	PostMessage(hwndFrame, WM_COMMAND, IDM_EXIT, 0L);
  	  goto DONE;
      }

      /* Is this not a '.' or '..' directory? */
      if ((DTA.szName[0] != '.') && (DTA.Attrib & ATTR_DIR)) {

      	  if (!hDTA)
		  OemToAnsi(DTA.szName, DTA.szName);

	  // we will try to auto expand this node if it matches

	  if (*szAutoExpand && !lstrcmpi(szAutoExpand, DTA.szName)) {
	  	bAutoExpand = TRUE;
		szAutoExpand += lstrlen(szAutoExpand) + 1;
	  } else {
	  	bAutoExpand = FALSE;
	  }

	  dwTemp = InsertDirectory(hwndTreeCtl, pParentNode, iParentNode, DTA.szName);
	  iNode = LOWORD(dwTemp);
	  pNode = (PNODE)HIWORD(dwTemp);

	  if (bStatusBar && ((cNodes % 7) == 0)) {

	      // make sure we are the active window before we
	      // update the status bar
	    
	      if (hwndParent == (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L)) {
	          wsprintf(szStatusTree, szDirsRead, cNodes);
		  // stomp over the status bar!
		  GetClientRect(hwndFrame, &rc);
	  	  rc.top = rc.bottom - dyStatus;
		  InvalidateRect(hwndFrame, &rc, FALSE);
		  // force the paint because we don't yield
		  UpdateWindow(hwndFrame);	
	      }
	  }
	  cNodes++;

	  /* Construct the path to this new subdirectory. */
	  *szEndPath = NULL;
	  AddBackslash(szPath);
	  lstrcat(szPath, DTA.szName);		// szName is ANSI now


	  // either recurse or add pluses

	  if (bFullyExpand || bAutoExpand) {
	      if (!ReadDirLevel(hwndTreeCtl, pNode, szPath, nLevel+1, iNode, wAttribs, bFullyExpand, szAutoExpand)) {
	          bResult = FALSE;
		  goto DONE;
	      }
	  } else if (view & VIEW_PLUSES) {
	      ScanDirLevel(pNode, szPath, wAttribs & ATTR_HS);
	  }
      }

      if (hDTA) {	// short cut, steal data from dir window
      	  count--;
	  lpDTA = GETDTAPTR(lpDTA, lpDTA->wSize);
  	  while (count > 0 && (!(lpDTA->Attrib & ATTR_DIR) || (lpDTA->Attrib & ATTR_PARENT))) {
		lpDTA = GETDTAPTR(lpDTA, lpDTA->wSize);
		count--;
	  }

	  if (count > 0) {
		bFound = TRUE;
		lmemcpy(&(DTA.Attrib), &(lpDTA->Attrib), IMPORTANT_DTA_SIZE + lstrlen(lpDTA->szName));
	  } else
		bFound = FALSE;
      } else {
      	  bFound = !WFFindNext(&DTA);	// get it from dos
      }
  }

  *szEndPath = NULL;	// clean off any stuff we left on the end of the path

DONE:

  if (!hDTA) {
      WFFindClose(&DTA);
  }

  if (hDTA)
  	GlobalUnlock(hDTA);

  SetWindowWord(hwndTreeCtl, GWW_READLEVEL, GetWindowWord(hwndTreeCtl, GWW_READLEVEL) - 1);
  iReadLevel--;

  return bResult;
}


// this is used by StealTreeData() to avoid alias problems where
// the nodes in one tree point to parents in the other tree.
// basically, as we are duplicating the tree data structure we
// have to find the parent node that coorisponds with the parent
// of the tree we are copying from in the tree that we are building.
// since the tree is build in order we run up the listbox, looking
// for the parent (matched by it's level being one smaller than
// the level of the node being inserted).  when we find that we
// return the pointer to that node.

PNODE NEAR PASCAL FindParent(int iLevelParent, int iStartInd, HWND hwndLB)
{
	DWORD dwTemp;
	PNODE pNode;

	while (TRUE) {
		if (SendMessage(hwndLB, LB_GETTEXT, iStartInd, (DWORD)(LPSTR)&dwTemp) == LB_ERR)
			return NULL;

		pNode = (PNODE)dwTemp;

		if (pNode->nLevels == (BYTE)iLevelParent) {
			SendMessage(hwndLB, LB_GETTEXT, iStartInd, (DWORD)(LPSTR)&dwTemp);
			return (PNODE)dwTemp;
		}

		iStartInd--;
	} 
}



BOOL NEAR PASCAL StealTreeData(HWND hwndTC, HWND hwndLB, PSTR szDir)
{
	HWND hwndSrc, hwndT;
	char szSrc[MAXPATHLEN];
	WORD wView, wAttribs;

	// we need to match on these attributes as well as the name

	wView    = GetWindowWord(GetParent(hwndTC), GWW_VIEW) & VIEW_PLUSES;
	wAttribs = GetWindowWord(GetParent(hwndTC), GWW_ATTRIBS) & ATTR_HS;

	// get the dir of this new window for compare below

	for (hwndSrc = GetWindow(hwndMDIClient, GW_CHILD); hwndSrc;
	     hwndSrc = GetWindow(hwndSrc, GW_HWNDNEXT)) {

	     	// avoid finding ourselves, make sure has a tree
		// and make sure the tree attributes match

		if ((hwndT = HasTreeWindow(hwndSrc)) &&
		    (hwndT != hwndTC) &&
		    !GetWindowWord(hwndT, GWW_READLEVEL) &&
		    (wView  == (GetWindowWord(hwndSrc, GWW_VIEW) & VIEW_PLUSES)) &&
		    (wAttribs == (GetWindowWord(hwndSrc, GWW_ATTRIBS) & ATTR_HS))) {

			SendMessage(hwndSrc, FS_GETDIRECTORY, sizeof(szSrc), (DWORD)(LPSTR)szSrc);
			StripBackslash(szSrc);

			if (!lstrcmpi(szDir, szSrc))	 // are they the same?
				break;			// yes, do stuff below
		}
	}

	if (hwndSrc) {

		HWND hwndLBSrc;
		DWORD dwTemp;
		PNODE pNode, pNewNode, pLastParent;
		int i;

		hwndLBSrc = GetDlgItem(hwndT, IDCW_TREELISTBOX);

		// don't seal from a tree that hasn't been read yet!

		if ((int)SendMessage(hwndLBSrc, LB_GETCOUNT, 0, 0L) == 0)
			return FALSE;

		pLastParent = NULL;

		for (i = 0; SendMessage(hwndLBSrc, LB_GETTEXT, i, (DWORD)(LPSTR)&dwTemp) != LB_ERR; i++) {

			pNode = (PNODE)dwTemp;

			if (pNewNode = (PNODE)LocalAlloc(LPTR, sizeof(NODE)+lstrlen(pNode->szName))) {

				*pNewNode = *pNode;				// dup the node
				lstrcpy(pNewNode->szName, pNode->szName);	// and the name

				// accelerate the case where we are on the same level to avoid
				// slow linear search!

				if (pLastParent && pLastParent->nLevels == (pNode->nLevels - (BYTE)1)) {
					pNewNode->pParent = pLastParent;
				} else {
					pNewNode->pParent = pLastParent = FindParent(pNode->nLevels-1, i-1, hwndLB);
				}

				SendMessage(hwndLB, LB_INSERTSTRING, i, SHOVEIT(pNewNode));
			}
		}

		return TRUE;	// successful steal
	} 

	return FALSE;	
}



void NEAR PASCAL FreeAllTreeData(HWND hwndLB)
{
  int nIndex;
  DWORD dwTemp;

  // Free up the old tree (if any)

  nIndex = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);
  while (--nIndex >= 0) {
      SendMessage(hwndLB, LB_GETTEXT, nIndex, (DWORD)(LPSTR)&dwTemp);
      LocalFree((HANDLE)(PNODE)dwTemp);
  }
  SendMessage(hwndLB, LB_RESETCONTENT, 0, 0L);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  FillTreeListbox() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/
// szDefaultDir is ANSI

void NEAR PASCAL FillTreeListbox(HWND hwndTC, PSTR szDefaultDir, BOOL bFullyExpand, BOOL bDontSteal)
{
  DWORD 	    dwTemp;
  register PNODE    pNode;
  WORD		    wAttribs;
  char		    szTemp[MAXPATHLEN];
  char		    szExpand[MAXPATHLEN];
  PSTR		    p;
  HWND hwndLB;
#if 0
  DWORD dwStartTime;
#endif

  hwndLB = GetDlgItem(hwndTC, IDCW_TREELISTBOX);

  FreeAllTreeData(hwndLB);

  SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);

  if (bDontSteal || bFullyExpand || !StealTreeData(hwndTC, hwndLB, szDefaultDir)) {

  	wsprintf(szTemp, "%c:\\", DRIVEID(szDefaultDir) + 'A');
  	pNode = (PNODE)HIWORD(InsertDirectory(hwndTC, NULL, 0, szTemp));

	if (pNode) {

  		wAttribs = ATTR_DIR | (GetWindowWord(GetParent(hwndTC), GWW_ATTRIBS) & ATTR_HS);
#if 0
  		dwStartTime = GetTickCount();
#endif
  		cNodes = 0;
  		bCancelTree = FALSE;

  		if (szDefaultDir) {
  			lstrcpy(szExpand, szDefaultDir+3);	// skip "X:\"

			p = szExpand;

			while (*p) {				// null out all slashes

				while (*p && *p != '\\')
#ifdef DBCS
					p = AnsiNext(p);
#else
					++p;
#endif

				if (*p)
					*p++ = NULL;
			}
			p++;
			*p = NULL;	// double null terminated
  		} else
			*szExpand = 0;

  		if (!ReadDirLevel(hwndTC, pNode, szTemp, 1, 0, wAttribs, bFullyExpand, szExpand)) {
			lFreeSpace = -2L;
		}

#if 0
  		{
  		char buf[80];
  		wsprintf(buf, "msec to read tree = %ld\r\n", GetTickCount() - dwStartTime);
  		OutputDebugString(buf);
  		}
#endif
	}
  }

  SendMessage(hwndLB, LB_SETHORIZONTALEXTENT, xTreeMax, 0L);

  if (szDefaultDir) {

  	dwTemp = FindItemFromPath(hwndLB, szDefaultDir, FALSE);

	if (LOWORD(dwTemp) != 0xFFFF) {
		pNode = (PNODE)HIWORD(dwTemp);
	}
  }

  SendMessage(hwndLB, LB_SELECTSTRING, -1, SHOVEIT(pNode));

  UpdateStatus(GetParent(hwndTC));  // Redraw the Status Bar

  SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);
  InvalidateRect(hwndLB, NULL, TRUE);
  UpdateWindow(hwndLB);			// make this look a bit better
}


//
// DWORD NEAR PASCAL FindItemFromPath(HWND hwndLB, LPSTR lpszPath, BOOL bReturnParent)
//
// find the PNODE and LBIndex for a given path
//
// in:
//	hwndLB		listbox of tree
//	lpszPath 	path to search for (ANSI)
//	bReturnParent	TRUE if you want the parent, not the node
//
//
// returns:
//	LOWORD	listbox index (0xFFFF if not found)
//	HIWORD	pNode of node, or pNode of parent if bReturnParent is TRUE
//

DWORD NEAR PASCAL FindItemFromPath(HWND hwndLB, LPSTR lpszPath, BOOL bReturnParent)
{
  register WORD     i;
  register PSTR     p;
  DWORD 	    dwTemp;
  PNODE 	    pNode;
  PNODE 	    pPreviousNode;
  char		    szElement[1+MAXFILENAMELEN+1];

#ifdef DBCS
  /* If this module is called as the result of WM_DROPOBJECT
   * (DirWndProc), lParam can be Long Null.  [yutakan:05/16/91]
   */
  if(lpszPath == (LPSTR)NULL)
      return -1L;
#endif

  if (lstrlen(lpszPath) < 3)
      return -1L;

#ifdef DBCS
  if (IsDBCSLeadByte( lpszPath[0] ) || lpszPath[1] != ':')
      return -1L;
#else
  if (lpszPath[1] != ':')
      return -1L;
#endif

  i = 0;
  pPreviousNode = NULL;

  while (*lpszPath)
    {
      /* NULL out szElement[1] so the backslash hack isn't repeated with
       * a first level directory of length 1.
       */
      szElement[1] = NULL;

      /* Copy the next section of the path into 'szElement' */
      p = szElement;
#ifdef	DBCS
      while (*lpszPath && *lpszPath != '\\') {
	  *p++ = *lpszPath;
	  if (IsDBCSLeadByte( *lpszPath ))
		*p++ = lpszPath[1];	// copy 2nd byte of DBCS char.
	  lpszPath = AnsiNext( lpszPath );
      }
#else
      while (*lpszPath && *lpszPath != '\\')
	  *p++ = *lpszPath++;
#endif

      /* Add a backslash for the Root directory. */
#ifdef	DBCS
      if ( !IsDBCSLeadByte( szElement[0] ) && szElement[1] == ':' )
	  *p++ = '\\';
#else
      if (szElement[1] == ':')
	  *p++ = '\\';
#endif

      /* NULL terminate 'szElement' */
      *p = NULL;

      /* Skip over the path's next Backslash. */
#ifdef	DBCS
      if (*lpszPath)
	  lpszPath = AnsiNext(lpszPath);
#else
      if (*lpszPath)
	  lpszPath++;
#endif
      else if (bReturnParent)
	{
	  /* We're at the end of a path which includes a filename.  Return
	   * the previously found parent.
	   */
	  return MAKELONG(i, pPreviousNode);
	}

      while (TRUE)
	{
	  /* Out of LB items?  Not found. */
	  if (SendMessage(hwndLB, LB_GETTEXT, i, (LONG)(LPSTR)&dwTemp) == LB_ERR)
	      return 0xFFFF;

	  pNode = (PNODE)dwTemp;

	  if (pNode->pParent == pPreviousNode)
	    {
	      if (!lstrcmpi(szElement, pNode->szName))
		{
		  /* We've found the element... */
		  pPreviousNode = pNode;
		  break;
		}
	    }
	  i++;
	}
    }
  return MAKELONG(i, pPreviousNode);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RectTreeItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL RectTreeItem(HWND hwndLB, int iItem, BOOL bFocusOn)
{
  int		dx;
  int		len;
  HDC		hdc;
  RECT		rc;
  RECT		rcClip;
  BOOL		bSel;
  WORD		wColor;
  DWORD 	dwTemp;
  PNODE 	pNode;
  HBRUSH	hBrush;
  HFONT hOld;
  char szPath[MAXPATHLEN];

  if (iItem == -1)
      return;

  /* Are we over ourselves? (i.e. a selected item in the source listbox) */
  bSel = (BOOL)SendMessage(hwndLB, LB_GETSEL, iItem, 0L);
  if (bSel && (hwndDragging == hwndLB))
      return;

  SendMessage(hwndLB, LB_GETTEXT, iItem, (DWORD)(LPSTR)&dwTemp);
  pNode = (PNODE)dwTemp;

  SendMessage(hwndLB, LB_GETITEMRECT, iItem, (DWORD)(LPRECT)&rc);

  hdc = GetDC(hwndLB);

  len = lstrlen(pNode->szName);
  lstrcpy(szPath, pNode->szName);

  if ((wTextAttribs & TA_LOWERCASE) && !(pNode->wFlags & TF_LFN))
  	AnsiLower(szPath);

  hOld = SelectObject(hdc, hFont);
  dx = LOWORD(GetTextExtent(hdc, szPath, len)) + dyBorder;
  if (hOld)
    SelectObject(hdc, hOld);
  rc.left = pNode->nLevels * dxText * 2;
  rc.right = rc.left + dxFolder + dx + 4 * dyBorderx2;

  GetClientRect(hwndLB, &rcClip);
  IntersectRect(&rc, &rc, &rcClip);

  if (bFocusOn) {
      if (bSel) {
	  wColor = COLOR_WINDOW;
	  InflateRect(&rc, -dyBorder, -dyBorder);
      } else
	  wColor = COLOR_WINDOWFRAME;
      if (hBrush = CreateSolidBrush(GetSysColor(wColor))) {
	FrameRect(hdc, &rc, hBrush);
        DeleteObject(hBrush);
      }
  } else {
      InvalidateRect(hwndLB, &rc, TRUE);
      UpdateWindow(hwndLB);
  }
  ReleaseDC(hwndLB, hdc);
}


// return the drive letter of the first window to respond to the FS_GETDRIVE
// message (eg. 'A','C' or 0 if nonone responded).  
// this usually starts from the source or dest of a drop
// and travels up until we find a drive or hit the MDI client

int FAR PASCAL GetDrive(HWND hwnd, POINT pt)
{
    char chDrive;

    // make sure we are not sending the FS_GETDRIVE message to other apps

    if (GetWindowWord(hwnd, GWW_HINSTANCE) != hAppInstance)
        return 0;

    while (hwnd && (hwnd != hwndMDIClient)) {
    	chDrive = (char)SendMessage(hwnd, FS_GETDRIVE, 0, MAKELONG(pt.x, pt.y));

        if (chDrive)
    	    return chDrive;

        hwnd = GetParent(hwnd);	// try the next higher up
    }

    return 0;
}

BOOL NEAR PASCAL IsNetPath(PNODE pNode)
{
  char szPath[MAXPATHLEN];
  int i;

  if (pNode->iNetType == -1) {

      GetTreePath(pNode, szPath);

      if (WNetGetDirectoryType(szPath, &i) == WN_SUCCESS)
  	  pNode->iNetType = i;
      else
  	  pNode->iNetType = 0;
  } 
  return pNode->iNetType > 1;	// don't listen to Novell
}


/* A helper for both ExpandLevel and TreeCtlWndProc.TC_COLLAPSELEVEL.
 * Code moved from TreeCtlWndProc to be shared.  EDH 13 Oct 91
 */
VOID NEAR PASCAL CollapseLevel(HWND hwndLB, PNODE pNode, int nIndex)
{
  DWORD dwTemp;
  PNODE pParentNode = pNode;
  int nIndexT = nIndex;

  /* Disable redrawing early. */
  SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);

  nIndexT++;

  /* Remove all subdirectories. */

  while (TRUE)
  {
    /* Make sure we don't run off the end of the listbox. */
    if (SendMessage(hwndLB, LB_GETTEXT, nIndexT, (DWORD)(LPSTR)&dwTemp) == LB_ERR)
      break;

    pNode = (PNODE)dwTemp;

    if (pNode->nLevels <= pParentNode->nLevels)
      break;

    LocalFree((HANDLE)pNode);

    SendMessage(hwndLB, LB_DELETESTRING, nIndexT, 0L);
  }

  pParentNode->wFlags &= ~TF_EXPANDED;
  SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);

  InvalidateRect(hwndLB, NULL, TRUE);
}


VOID NEAR PASCAL ExpandLevel(HWND hWnd, WORD wParam, int nIndex, PSTR szPath)
{
  HWND hwndLB;
  DWORD dwTemp;
  PNODE pNode;
  int iNumExpanded;
  int iBottomIndex;
  int iTopIndex;
  int iNewTopIndex;
  int iExpandInView;
  int iCurrentIndex;
  RECT rc;

  if (GetWindowWord(hWnd, GWW_READLEVEL))
	return;

  hwndLB = GetDlgItem(hWnd, IDCW_TREELISTBOX);

  if (nIndex == -1)
      if ((nIndex = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L)) == LB_ERR)
	  return;

  SendMessage(hwndLB, LB_GETTEXT, nIndex, (DWORD)(LPSTR)&dwTemp);
  pNode = (PNODE)dwTemp;

  // collapse the current contents so we avoid doubling existing "plus" dirs

  if (pNode->wFlags & TF_EXPANDED)
    {
      if (wParam)
	  CollapseLevel(hwndLB, pNode, nIndex);
      else
	  return;
    }

  GetTreePath(pNode, szPath);

  StripBackslash(szPath);	// remove the slash
  if (!szPath[3])		// and any slashes on root dirs
      szPath[2] = NULL;

  cNodes = 0;
  bCancelTree = FALSE;

  SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);	  // Disable redrawing.

  iCurrentIndex = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
  iNumExpanded = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);
  iTopIndex = (int)SendMessage(hwndLB, LB_GETTOPINDEX, 0, 0L);
  GetClientRect(hwndLB, &rc);
  iBottomIndex = iTopIndex + (rc.bottom+1) / dyFileName;

  if (IsTheDiskReallyThere(hWnd, szPath, FUNC_EXPAND))
	ReadDirLevel(hWnd, pNode, szPath, pNode->nLevels + 1, nIndex, 
	      ATTR_DIR | (GetWindowWord(GetParent(hWnd), GWW_ATTRIBS) & ATTR_HS), 
	      (BOOL)wParam, szNULL);

  // this is how many will be in view

  iExpandInView = (iBottomIndex - (int)iCurrentIndex);

  iNumExpanded = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L) - iNumExpanded;

  if (iNumExpanded >= iExpandInView) {

	iNewTopIndex = min((int)iCurrentIndex, iTopIndex + iNumExpanded - iExpandInView + 1);

	SendMessage(hwndLB, LB_SETTOPINDEX, (WORD)iNewTopIndex, 0L);
  }

  SendMessage(hwndLB, LB_SETHORIZONTALEXTENT, xTreeMax, 0L);

  SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);

  if (iNumExpanded)
    InvalidateRect(hwndLB, NULL, TRUE);

  // Redraw the Status Bar

  UpdateStatus(GetParent(hWnd));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TreeControlWndProc() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* WndProc for the directory tree control. */

LONG FAR PASCAL TreeControlWndProc(register HWND hWnd, WORD wMsg, WORD wParam, LONG lParam)
{
  WORD		    iSel;
  int		    i, j;
  int		    nIndex;
  DWORD 	    dwTemp;
  register PNODE    pNode;
  HWND		    hwndLB;
  char szPath[MAXPATHLEN];

  STKCHK();

  hwndLB = GetDlgItem(hWnd, IDCW_TREELISTBOX);

  switch (wMsg)
    {
      case FS_GETDRIVE:
          return (GetWindowWord(GetParent(hWnd), GWW_TYPE) + 'A');

      case TC_COLLAPSELEVEL:
	{
	  PNODE     pParentNode;

	  if (wParam)
	      nIndex = wParam;
	  else
	    {
	      nIndex = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
	      if (nIndex == LB_ERR)
		  break;
	    }

	  SendMessage(hwndLB, LB_GETTEXT, nIndex, (DWORD)(LPSTR)&dwTemp);
	  pParentNode = (PNODE)dwTemp;

	  // short circuit if we are already in this state

	  if (!(pParentNode->wFlags & TF_EXPANDED))
	      break;

	  CollapseLevel(hwndLB, pParentNode, nIndex);

	  break;
	}

      case TC_EXPANDLEVEL:
	ExpandLevel(hWnd, wParam, -1, szPath);
	break;

      case TC_TOGGLELEVEL:

	  // don't do anything while the tree is being built

      	  if (GetWindowWord(hWnd, GWW_READLEVEL))
	  	return 1;

	  SendMessage(hwndLB, LB_GETTEXT, (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L), (DWORD)(LPSTR)&dwTemp);
	  pNode = (PNODE)dwTemp;

	  if (pNode->wFlags & TF_EXPANDED)
		wMsg = TC_COLLAPSELEVEL;
	  else
		wMsg = TC_EXPANDLEVEL;

	  SendMessage(hWnd, wMsg, FALSE, 0L);
      	  break;

      case TC_GETDIR:
          // get a full path for a particular dir
	  // wParam is the listbox index of path to get
	  // lParam LOWORD is PSTR to buffer to fill in

	  SendMessage(hwndLB, LB_GETTEXT, wParam, (DWORD)(LPSTR)&dwTemp);
	  pNode = (PNODE)dwTemp;
	  GetTreePath(pNode, (PSTR)lParam);
	  break;

      case TC_SETDIRECTORY:
      	  // set the selection in the tree to that for a given path

	  {
	  int i;

	  i = (int)LOWORD(FindItemFromPath(hwndLB, (LPSTR)lParam, wParam));

	  if (i != -1)
	  	SendMessage(hwndLB, LB_SETCURSEL, i, 0L);

      	  break;
	  }

      case TC_SETDRIVE:

      	  // the LOWORD of the lParam is the name of the dirctory to
	  // select (ANSI). if NULL then use the window text as the default
	  // (this is the norm when the window is created)

          {
	  RECT rc;

      	  if (GetWindowWord(hWnd, GWW_READLEVEL))
	  	break;

	  // is the drive/dir specified?

	  if ((PSTR)lParam) {
	  	lstrcpy(szPath, (PSTR)lParam);			// yes, use it
	  } else {
		SendMessage(GetParent(hWnd), FS_GETDIRECTORY, sizeof(szPath), (LONG)(LPSTR)szPath);	// no, use current
		StripBackslash(szPath);
	  }

	  AnsiUpperBuff(szPath, 1);	// make sure

	  SetWindowWord(GetParent(hWnd), GWW_TYPE, szPath[0] - 'A');

	  // resize for new vol label

          GetClientRect(GetParent(hWnd), &rc);
          SendMessage(GetParent(hWnd), WM_SIZE, SIZENOMDICRAP, MAKELONG(rc.right, rc.bottom));

	  // ensure the disk is available if the whole dir structure is
	  // to be expanded

	  if (!wParam || IsTheDiskReallyThere(hWnd, szPath, FUNC_EXPAND))
	      FillTreeListbox(hWnd, szPath, wParam, HIWORD(lParam));

	  // and force the dir half to update with a fake SELCHANGE message

	  SendMessage(hWnd, WM_COMMAND, IDCW_TREELISTBOX, MAKELONG(hWnd, LBN_SELCHANGE));
	  break;
	  }

      case WM_CHARTOITEM:
	{
	  WORD	    w;
#ifdef DBCS
	  char	    szB[3], szW[3];
#else
	  char	    szB[2];
#endif
	  int	    cItems;

	  if (wParam == '\\')	// backslash means the root
	      return 0L;

	  cItems = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);
	  i = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);

	  if (i < 0 || wParam <= ' ')	// filter all other control chars
	      return -2L;

#ifdef DBCS
	  // CAVEAT! - DBC First byte comes high byte.
	  if (wParam > 255)
	      wParam = (wParam << 8) | ((wParam >> 8) & 0xFF);
	  szW[0] = (unsigned char)wParam;
	  szW[1] = (unsigned char)(wParam >> 8);
	  szW[2] = NULL;
	  szB[2] = NULL;
#else
	  szB[1] = NULL;
	  wParam &= 255;
#endif
	  for (j=1; j < cItems; j++)
	    {
	      SendMessage(hwndLB, LB_GETTEXT, (i+j) % cItems, (DWORD)(LPSTR)&dwTemp);
	      szB[0] = ((PNODE)dwTemp)->szName[0];
#ifdef DBCS
	      if (IsDBCSLeadByte(szB[0]))
		szB[1] = ((PNODE)dwTemp)->szName[1];
	      else
		szB[1] = NULL;

	      if (!lstrcmpi((LPSTR)szW, (LPSTR)szB))
		  break;
#else
	      /* Do it this way to be case insensitive. */
	      w = wParam;
	      if (!lstrcmpi((LPSTR)&w, szB))
		  break;
#endif
	    }

	  if (j == cItems)
	      return -2L;

	  SendMessage(hwndLB, LB_SETTOPINDEX, (i+j) % cItems, 0L);
	  return(SHOVEIT((i+j) % cItems));
	}

      case WM_DESTROY:
      	  if (hwndLB == GetFocus()) {
	  	HWND hwnd;

		if (hwnd = HasDirWindow(GetParent(hWnd)))
		  	SetFocus(hwnd);
		else
			SetFocus(HasDrivesWindow(GetParent(hWnd)));
	  }
	  FreeAllTreeData(hwndLB);
	  break;

      case WM_CREATE:
	  // create the owner draw list box for the tree
	  {
	  HWND hwnd;

	  hwnd = CreateWindowEx(NULL, szListbox, NULL, WS_TREESTYLE | WS_BORDER, 
		0, 0, 0, 0, hWnd, IDCW_TREELISTBOX, hAppInstance, NULL);

	  if (!hwnd)
		return -1L;

	  SendMessage(hwnd, WM_SETFONT, hFont, 0L);

	  SetWindowWord(hWnd, GWW_READLEVEL, 0);
	  break;
	  }

      case WM_DRAWITEM:
	{
	  int		    x, y, dx, dy;
	  int		    nLevel;
	  HDC		    hdc;
	  WORD		    len;
          RECT              rc;
	  BOOL		    bHasFocus, bDrawSelected;
	  PNODE 	    pNTemp;
	  DWORD 	    rgbText;
	  DWORD 	    rgbBackground;
	  HBRUSH	    hBrush, hOld;
	  int iBitmap;
	  WORD view;

	  #define lpLBItem ((LPDRAWITEMSTRUCT)lParam)

	  hdc = lpLBItem->hDC;
	  pNode = (PNODE)lpLBItem->itemData;

          lstrcpy(szPath, pNode->szName);
	  if ((wTextAttribs & TA_LOWERCASE) && !(pNode->wFlags & TF_LFN))
	          AnsiLower(szPath);

	  len = lstrlen(szPath);
	  dx = LOWORD(GetTextExtent(hdc, szPath, len)) + dyBorder;

          rc = lpLBItem->rcItem;
	  rc.left = pNode->nLevels * dxText * 2;
	  rc.right = rc.left + dxFolder + dx + 4 * dyBorderx2;

	  if (lpLBItem->itemAction & (ODA_DRAWENTIRE | ODA_SELECT)) {

	      // draw the branches of the tree first

	      nLevel = pNode->nLevels;

	      x = (nLevel * dxText * 2) - dxText + dyBorderx2;
	      dy = lpLBItem->rcItem.bottom - lpLBItem->rcItem.top;
	      y = lpLBItem->rcItem.top + (dy/2);

	      if (hBrush = CreateSolidBrush(GetSysColor(COLOR_WINDOWTEXT))) {

		hOld = SelectObject(hdc, hBrush);

	        if (pNode->pParent) {
		  /* Draw the horizontal line over to the (possible) folder. */
		  PatBlt(hdc, x, y, dyText, dyBorder, PATCOPY);

		  /* Draw the top part of the vertical line. */
		  PatBlt(hdc, x, lpLBItem->rcItem.top, dyBorder, dy/2, PATCOPY);

		  /* If not the end of a node, draw the bottom part... */
		  if (!(pNode->wFlags & TF_LASTLEVELENTRY))
		      PatBlt(hdc, x, y+dyBorder, dyBorder, dy/2, PATCOPY);

		  /* Draw the verticals on the left connecting other nodes. */
		  pNTemp = pNode->pParent;
		  while (pNTemp) {
		      nLevel--;
		      if (!(pNTemp->wFlags & TF_LASTLEVELENTRY))
			  PatBlt(hdc, (nLevel * dxText * 2) - dxText + dyBorderx2,
				 lpLBItem->rcItem.top, dyBorder,dy, PATCOPY);

		      pNTemp = pNTemp->pParent;
		  }
	        }

	        if (hOld)
	      	  SelectObject(hdc, hOld);

		DeleteObject(hBrush);
	      }

	      bDrawSelected = (lpLBItem->itemState & ODS_SELECTED);
	      bHasFocus = GetFocus() == lpLBItem->hwndItem;

	      // draw text with the proper background or rect

	      if (bHasFocus && bDrawSelected) {
	          rgbText = SetTextColor(hdc, GetSysColor(COLOR_HIGHLIGHTTEXT));
	          rgbBackground = SetBkColor(hdc, GetSysColor(COLOR_HIGHLIGHT));
	      }

	      ExtTextOut(hdc, x + dxText + dxFolder + 2 * dyBorderx2,
	      		      y-(dyText/2), ETO_OPAQUE, &rc, 
			      szPath, len, NULL);

	      // draw the bitmaps as needed

	      // HACK: Don't draw the bitmap when moving

	      if (fShowSourceBitmaps || (hwndDragging != hwndLB) || !bDrawSelected) {

		    // Blt the proper folder bitmap

		    view = GetWindowWord(GetParent(hWnd), GWW_VIEW);

		    if (bNetAdmin && IsNetPath(pNode)) {
			// we need this bitmap from lisa
		    	if (bDrawSelected)
				iBitmap = BM_IND_OPENDFS;
			else
				iBitmap = BM_IND_CLOSEDFS;

	            } else if (!(view & VIEW_PLUSES) || !(pNode->wFlags & TF_HASCHILDREN)) {
		    	if (bDrawSelected)
				iBitmap = BM_IND_OPEN;
			else
				iBitmap = BM_IND_CLOSE;
		    } else {
		    	if (pNode->wFlags & TF_EXPANDED) {
				if (bDrawSelected)
					iBitmap = BM_IND_OPENMINUS;
				else
					iBitmap = BM_IND_CLOSEMINUS;
			} else {
				if (bDrawSelected)
					iBitmap = BM_IND_OPENPLUS;
				else
					iBitmap = BM_IND_CLOSEPLUS;
			}
		    }
		    BitBlt(hdc, x + dxText + dyBorder, y-(dyFolder/2), dxFolder, dyFolder, 
		    	hdcMem, iBitmap * dxFolder, (bHasFocus && bDrawSelected) ? dyFolder : 0, SRCCOPY);
	      }

	      // restore text stuff and draw rect as required

	      if (bDrawSelected) {
	      	  if (bHasFocus) {
	              SetTextColor(hdc, rgbText);
	              SetBkColor(hdc, rgbBackground);
		  } else {
	      	      HBRUSH hbr;
	      	      if (hbr = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT))) {
		          FrameRect(hdc, &rc, hbr);
		      	  DeleteObject(hbr);
	      	      }
		  }
              }


	  }
	    
          if (lpLBItem->itemAction == ODA_FOCUS)
	      DrawFocusRect(hdc, &rc);

	  break;
	}

      case WM_FILESYSCHANGE:
	  {
	  HWND hwndParent;
	  PNODE pNodePrev;

	  if (!lParam || wParam == FSC_REFRESH)
	  	break;

	  dwTemp = FindItemFromPath(hwndLB, (LPSTR)lParam, wParam == FSC_MKDIR);
	  pNode = (PNODE)HIWORD(dwTemp);
	  nIndex = LOWORD(dwTemp);

	  if (nIndex == 0xFFFF)	  /* Did we find it? */
	      break;

	  lstrcpy(szPath, (LPSTR)lParam);
	  StripPath(szPath);

	  switch (wParam) {
	      case FSC_MKDIR:

	      	  // auto expand the branch so they can see the new
		  // directory just created

		  if (!(pNode->wFlags & TF_EXPANDED) &&
		      (nIndex == (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L)))
		     	SendMessage(hWnd, TC_EXPANDLEVEL, FALSE, 0L);

		  // make sure this node isn't already here

		  dwTemp = FindItemFromPath(hwndLB, (LPSTR)lParam, FALSE);
		  if (LOWORD(dwTemp) != 0xFFFF)
		  	break;

		  // Insert it into the tree listbox

		  dwTemp = InsertDirectory(hWnd, pNode, nIndex, szPath);

		  // Add a plus if necessary

		  hwndParent = GetParent(hWnd);
		  if (GetWindowWord(hwndParent, GWW_VIEW) & VIEW_PLUSES)
		    {
		      lstrcpy(szPath, (LPSTR)lParam);
		      ScanDirLevel((PNODE)HIWORD(dwTemp), szPath, ATTR_DIR |
			    (GetWindowWord(hwndParent, GWW_ATTRIBS) & ATTR_HS));

		      // Invalidate the window so the plus gets drawn if needed

		      if (((PNODE)HIWORD(dwTemp))->wFlags & TF_HASCHILDREN)
			  InvalidateRect(hWnd, NULL, FALSE);
		    }

		  // if we are inserting before or at the current selection
		  // push the current selection down

		  nIndex = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
		  if ((int)LOWORD(dwTemp) <= nIndex) {
		      SendMessage(hwndLB, LB_SETCURSEL, nIndex + 1, 0L);
		  }

		  break;

	      case FSC_RMDIR:
		  if (nIndex == 0)	/* NEVER delete the Root Dir! */
		      break;

		  if (pNode->wFlags & TF_LASTLEVELENTRY) {
		      // We are deleting the last subdirectory.
		      // If there are previous sibling directories, mark one
		      // as the last, else mark the parent as empty and unexpanded.
		      // It is necessary to do these checks if this bit
		      // is set, since if it isn't, there is another sibling
		      // with TF_LASTLEVELENTRY set, and so the parent is nonempty.
		      //
		      // Find the previous entry which has a level not deeper than
		      // the level of that being deleted.
		      i = nIndex;
		      do {
			  SendMessage(hwndLB, LB_GETTEXT, --i, (DWORD)(LPSTR)&dwTemp);
			  pNodePrev = (PNODE)LOWORD(dwTemp);
		      } while (pNodePrev->nLevels > pNode->nLevels);

		      if (pNodePrev->nLevels == pNode->nLevels) {
			  // The previous directory is a sibling... it becomes
			  // the new last level entry.
			  pNodePrev->wFlags |= TF_LASTLEVELENTRY;
		      } else {
			  // In order to find this entry, the parent must have
			  // been expanded, so if the parent of the deleted dir
			  // has no listbox entries under it, it may be assumed that
			  // the directory has no children.
			  pNodePrev->wFlags &= ~(TF_HASCHILDREN | TF_EXPANDED);
		      }
		  }

		  // Are we deleting the current selection?
		  // if so we move the selection to the item above the current.
		  // this should work in all cases because you can't delete
		  // the root.

		  j = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);
		  i = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);

		  SendMessage(hWnd, TC_COLLAPSELEVEL, nIndex, 0L);
		  SendMessage(hwndLB, LB_DELETESTRING, nIndex, 0L);

		  if (i >= nIndex) {
		      /* Set j to the number of dirs removed from the list
		       */
		      j -= (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

		      if (i < nIndex+j) {
			  SendMessage(hwndLB, LB_SETCURSEL, nIndex - 1, 0L);
			  SendMessage(hWnd, WM_COMMAND, 0,
				MAKELONG(0, LBN_SELCHANGE));
		      } else {
			  SendMessage(hwndLB, LB_SETCURSEL, i-j, 0L);
		      }
		  }

		  LocalFree((HANDLE)pNode);
		  break;
	  }
	  break;
	  }

      case WM_COMMAND:
      	  switch (HIWORD(lParam)) {
	  case LBN_SELCHANGE:
	        {
		HWND hwndParent;
		HWND hwndDir;
		int CurSel;

		hwndParent = GetParent(hWnd);

	  	CurSel = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
		SendMessage(hWnd, TC_GETDIR, CurSel, MAKELONG(szPath, 0));
		AddBackslash(szPath);
		SendMessage(hwndParent, FS_GETFILESPEC,  sizeof(szPath) - lstrlen(szPath), (LONG)(LPSTR)szPath+lstrlen(szPath));

		if (hwndDir = HasDirWindow(hwndParent)) {

			// update the dir window

			wParam = CD_PATH;

			// don't allow abort on first or last directories

			if (CurSel > 0 &&
	  			CurSel != ((int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L) - 1)) {
	  			wParam = CD_PATH | CD_ALLOWABORT;
			}
			SendMessage(hwndDir, FS_CHANGEDISPLAY, wParam, (DWORD)(LPSTR)szPath);

		} else {
			SetMDIWindowText(hwndParent, szPath);
		}

		UpdateStatus(hwndParent);
		break;
		}

	  case LBN_DBLCLK:
		SendMessage(hwndFrame, WM_COMMAND, IDM_OPEN, 0L);
		break;

	  case LBN_SETFOCUS:
		SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, LOWORD(lParam));
	  	UpdateSelection(LOWORD(lParam));
		UpdateStatus(GetParent(hWnd));	// update the status bar
		break;
	  	
	  case LBN_KILLFOCUS:
		SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, 0);
	  	UpdateSelection(LOWORD(lParam));
		SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, LOWORD(lParam));
		break;
	  }
	  break;


      case WM_LBTRACKPOINT:
      	  // wParam is the listbox index that we are over
	  // lParam is the mouse point

	  /* Return 0 to do nothing, 1 to abort everything, or 2 to abort just dblclicks. */

	  {
	  HDC	    hdc;
	  int	    dx;
	  int	    xNode;
	  MSG	    msg;
	  RECT	    rc;
	  HFONT	    hOld;

	  /* Someone clicked somewhere in the listbox. */

	  // don't do anything while the tree is being built

      	  if (GetWindowWord(hWnd, GWW_READLEVEL))
	  	return 1;

	  /* Get the node they clicked on. */
	  SendMessage(hwndLB, LB_GETTEXT, wParam, (DWORD)(LPSTR)&dwTemp);
	  pNode = (PNODE)dwTemp;
          lstrcpy(szPath, pNode->szName);
	  if ((wTextAttribs & TA_LOWERCASE) && !(pNode->wFlags & TF_LFN))
	          AnsiLower(szPath);

//	  if (pNode->wFlags | TF_DISABLED)
//	  	return 2L;

	  // too far to the left?

	  i = LOWORD(lParam);

	  xNode = pNode->nLevels * dxText * 2;
	  if (i < xNode)
	      return 2;	// yes, get out now

	  // too far to the right?

	  hdc = GetDC(hwndLB);
	  hOld = SelectObject(hdc, hFont);
	  dx = LOWORD(GetTextExtent(hdc, szPath, lstrlen(szPath))) + (dyBorderx2*2);
	  if (hOld)
	    SelectObject(hdc, hOld);
	  ReleaseDC(hwndLB, hdc);

	  if (i > xNode + dxFolder + dx + 4 * dyBorderx2)
	      return 2;	// yes

	  // Emulate a SELCHANGE notification and notify our parent
	  SendMessage(hwndLB, LB_SETCURSEL, wParam, 0L);
	  SendMessage(hWnd, WM_COMMAND, 0, MAKELONG(hwndLB, LBN_SELCHANGE));

	  // make sure mouse still down

	  if (!(GetKeyState(VK_LBUTTON) & 0x8000))
	      return 1;

	  ClientToScreen(hwndLB, (LPPOINT)&lParam);
	  ScreenToClient(hWnd, (LPPOINT)&lParam);

	  // See if the user moves a certain number of pixels in any direction

	  SetRect(&rc, LOWORD(lParam) - dxClickRect, HIWORD(lParam) - dyClickRect,
		       LOWORD(lParam) + dxClickRect, HIWORD(lParam) + dyClickRect);

	  SetCapture(hWnd);
	  while (GetMessage(&msg, NULL, 0, 0)) {
	      DispatchMessage(&msg);
	      if (msg.message == WM_LBUTTONUP)
		  break;

	      if (GetCapture() != hWnd) {
	          msg.message = WM_LBUTTONUP;
		  break;
	      }

	      if ((msg.message == WM_MOUSEMOVE) && !(PtInRect(&rc, MAKEPOINT(msg.lParam))))
		  break;
	  }
	  ReleaseCapture();

	  /* Did the guy NOT drag anything? */
	  if (msg.message == WM_LBUTTONUP)
	      return 1;

	  /* Enter Danger Mouse's BatCave. */
	  SendMessage(GetParent(hWnd), FS_GETDIRECTORY, sizeof(szPath), (DWORD)(LPSTR)szPath);
	  StripBackslash(szPath);
	  hwndDragging = hwndLB;
	  iCurDrag = SINGLECOPYCURSOR;
	  DragObject(hwndMDIClient, hWnd, DOF_DIRECTORY, MAKELONG((PSTR)szPath, wParam), LoadCursor(hAppInstance, MAKEINTRESOURCE(iCurDrag)));
          hwndDragging = NULL;
          fShowSourceBitmaps = TRUE;
	  InvalidateRect(hwndLB, NULL, FALSE);

	  return 2;
	  }

      case WM_DRAGSELECT:
	  /* WM_DRAGSELECT is sent whenever a new window returns TRUE to a
	   * QUERYDROPOBJECT.
	   */
	  iSelHilite = LOWORD(((LPDROPSTRUCT)lParam)->dwControlData);
	  RectTreeItem(hwndLB, iSelHilite, (BOOL)wParam);
	  break;

      case WM_DRAGMOVE:

	  /* WM_DRAGMOVE is sent when two consequetive TRUE QUERYDROPOBJECT
	   * messages come from the same window.
	   */

	  /* Get the subitem we are over. */
	  iSel = LOWORD(((LPDROPSTRUCT)lParam)->dwControlData);

	  /* Is it a new one? */
	  if (iSel == (WORD)iSelHilite)
	      break;

	  /* Yup, un-select the old item. */
	  RectTreeItem(hwndLB, iSelHilite, FALSE);

	  /* Select the new one. */
	  iSelHilite = iSel;
	  RectTreeItem(hwndLB, iSel, TRUE);
	  break;

      case WM_DRAGLOOP:

      	  // wParam	TRUE on dropable target
	  //		FALSE not dropable target
	  // lParam	lpds
          {
          BOOL bCopy;

	  #define lpds ((LPDROPSTRUCT)lParam)

	  /* Are we over a drop-able sink? */
          if (wParam) {
		  if (GetKeyState(VK_CONTROL) < 0)	// CTRL
		      bCopy = TRUE;
		  else if (GetKeyState(VK_MENU)<0 || GetKeyState(VK_SHIFT)<0)	// ALT || SHIFT
		      bCopy = FALSE;
		  else
		      bCopy = (GetDrive(lpds->hwndSink, lpds->ptDrop) != GetDrive(lpds->hwndSource, MAKEPOINT(lpds->ptDrop)));
          } else {
              bCopy = TRUE;
	  }

          if (bCopy != fShowSourceBitmaps)
            {
              RECT  rc;

              fShowSourceBitmaps = bCopy;

	      iSel = (WORD)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);

	      if (!(BOOL)SendMessage(hwndLB, LB_GETITEMRECT, iSel, (DWORD)(LPRECT)&rc))
                  break;

	      InvalidateRect(hwndLB, &rc, FALSE);
	      UpdateWindow(hwndLB);

	      // hack, set the cursor to match the move/copy state
	      if (wParam)
	      	SetCursor(GetMoveCopyCursor());
            }
          break;
          }

      case WM_QUERYDROPOBJECT:
      	  // wParam	TRUE on NC area 
	  //		FALSE on client area
	  // lParam	lpds

          #define lpds ((LPDROPSTRUCT)lParam)

          /* Check for valid format. */
          switch (lpds->wFmt) {
          case DOF_EXECUTABLE:
          case DOF_DOCUMENT:
          case DOF_DIRECTORY:
          case DOF_MULTIPLE:
	  	if (fShowSourceBitmaps)
	  		i = iCurDrag | 1;	// copy
	  	else
			i = iCurDrag & 0xFFFE;
		break;

          default:
	  	return FALSE;
          }

          /* Must be dropping on the listbox client area. */
	  if (lpds->hwndSink != hwndLB)
              return FALSE;

          if (LOWORD(lpds->dwControlData) == 0xFFFF)
              return FALSE;

	  return GetMoveCopyCursor();

      case WM_DROPOBJECT:	// tree being dropped on do your thing

      	  // dir (search) drop on tree:
	  //	HIWORD(dwData)	0
	  //	LOWORD(dwData)	PSTR to files being dragged
	  //
	  // tree drop on tree:
	  //	HIWORD(dwData)	index of source drag
	  //	LOWORD(dwData)	PSTR to path

	  {
	  PSTR	    pFrom;

	  #define lpds ((LPDROPSTRUCT)lParam)

	  nIndex = LOWORD(lpds->dwControlData);
	  pFrom = (PSTR)LOWORD(lpds->dwData);

          // Get the destination

	  SendMessage(hWnd, TC_GETDIR, nIndex, (DWORD)(LPSTR)szPath);
	  CheckEscapes(szPath);

	  // if source and dest are the same make this a NOP

	  if (!lstrcmpi(szPath, pFrom))
	  	return TRUE;

	  AddBackslash(szPath);
	  lstrcat(szPath, szStarDotStar);

	  DMMoveCopyHelper(pFrom, szPath, fShowSourceBitmaps);

	  RectTreeItem(hwndLB, nIndex, FALSE);
	  return TRUE;
	  }

      case WM_MEASUREITEM:
	  #define pLBMItem ((LPMEASUREITEMSTRUCT)lParam)

	  pLBMItem->itemHeight = dyFileName;
	  break;

      case WM_VKEYTOITEM:
	  if (wParam == VK_ESCAPE)
	    {
	      bCancelTree = TRUE;
	      return -2L;
	    }

	  i = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
	  if (i < 0)
	  	return -2L;

	  j = 1;
	  SendMessage(hwndLB, LB_GETTEXT, i, (DWORD)(LPSTR)&dwTemp);
	  pNode = (PNODE)dwTemp;

	  switch (wParam)
	    {
	      case VK_LEFT:
		  while (SendMessage(hwndLB, LB_GETTEXT, --i, (DWORD)(LPSTR)&dwTemp) != LB_ERR)
		    {
		      if (((PNODE)dwTemp) == pNode->pParent)
			  return(SHOVEIT(i));
		    }
		  goto SameSelection;

	      case VK_RIGHT:
		  if ((SendMessage(hwndLB, LB_GETTEXT, i+1, (DWORD)(LPSTR)&dwTemp) == LB_ERR)
		      || (((PNODE)dwTemp)->pParent != pNode))
		    {
		      goto SameSelection;
		    }
		  return(SHOVEIT(i+1));

	      case VK_UP:
		  j = -1;
		  /** FALL THRU ***/

	      case VK_DOWN:
		  /* If the control key is not down, use default behavior. */
		  if (GetKeyState(VK_CONTROL) >= 0)
		      return(-1L);

		  while (SendMessage(hwndLB, LB_GETTEXT, i += j, (DWORD)(LPSTR)&dwTemp) != LB_ERR)
		    {
		      if (((PNODE)dwTemp)->pParent == pNode->pParent)
			  return(SHOVEIT(i));
		    }

SameSelection:
		  MessageBeep(0);
		  return(-2L);

	      case VK_F6:	// like excel
	      case VK_TAB:
	          {
		  HWND hwndDir, hwndDrives;
                  BOOL bDir;

	      	  GetTreeWindows(GetParent(hWnd), NULL, &hwndDir, &hwndDrives);

                  // Check to see if we can change to the directory window

                  bDir = (BOOL) hwndDir;
                  if (bDir) {
                     HWND hwndLB; /* Local scope ONLY */

                     hwndLB = GetDlgItem (hwndDir,IDCW_LISTBOX);
                     if (hwndLB) {
                        SendMessage (hwndLB,LB_GETTEXT,0,
                                     (LONG)(LPSTR) &dwTemp);
                        bDir = (BOOL) dwTemp;
                     }
                  }

		  if (GetKeyState(VK_SHIFT) < 0)
		  	SetFocus(hwndDrives);
                  else 
                     if (bDir)
                        SetFocus (hwndDir);
                     else
                        SetFocus (hwndDrives);
                  return -2L;	// I dealt with this!
		  }

              case VK_BACK:
	          {
		  BYTE nStartLevel;

		  if (i <= 0)
		  	return -2L;	// root case

		  nStartLevel = pNode->nLevels;

		  do {
			SendMessage(hwndLB, LB_GETTEXT, --i, (DWORD)(LPSTR)&dwTemp);
		  } while (i > 0 && ((PNODE)dwTemp)->nLevels >= nStartLevel);

		  return SHOVEIT(i);
	          }

	      default:
		  if (GetKeyState(VK_CONTROL) < 0)
		      return SendMessage(GetDlgItem(GetParent(hWnd), IDCW_DRIVES), wMsg, wParam, lParam);
		  return -1L;
	    }
	  break;

      case WM_SETFOCUS:
      case WM_LBUTTONDOWN:
	  SetFocus(hwndLB);
	  break;

      case WM_SIZE:
	  if (!IsIconic(GetParent(hWnd))) {
	        int iMax;

	  	MoveWindow(hwndLB, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);

		iMax = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
		if (iMax >= 0) {
			RECT rc;
			int top, bottom;

			GetClientRect(hwndLB, &rc);
			top = (int)SendMessage(hwndLB, LB_GETTOPINDEX, 0, 0L);
			bottom = top + rc.bottom / dyFileName;
			if (iMax < top || iMax > bottom)
				SendMessage(hwndLB, LB_SETTOPINDEX, iMax - ((bottom - top) / 2), 0L);
		}
	  }
	  break;

      default:
	  return DefWindowProc(hWnd, wMsg, wParam, lParam);
    }
  return 0L;
}
