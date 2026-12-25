#include "progman.h"

#define HK_SHIFT    0x0100
#define HK_CONTROL  0x0200
#define HK_ALT	    0x0400
#define HK_EXT	    0x0800

#define F_EXT	    0x01000000L

BOOL bNoScrollCalc = FALSE;
RECT rcArrangeRect;
HWND hWndScrolling = NULL;

void NEAR PASCAL ViewActiveItem(PGROUP pGroup);
LONG NEAR PASCAL DropObject(HWND hWnd, LPDROPSTRUCT lpds);

#ifdef DEBUG
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif

// Make the first item in a list the last and return a pointer to it.
PITEM NEAR PASCAL MakeFirstItemLast(PGROUP pGroup)
{
    PITEM pItemCur;
    
    // Just quit if there's no list.

    if ((pItemCur = pGroup->pItems) == NULL)
        return NULL;

    // Find the end of the list.
    for( ; pItemCur->pNext ; pItemCur = pItemCur->pNext)
    ;

    // End of the list.
    // This works even if there is only one item in the 
    // list, it's a waste of time though.
    pItemCur->pNext = pGroup->pItems;
    pGroup->pItems = pGroup->pItems->pNext;
    pItemCur->pNext->pNext = NULL;

    return pItemCur->pNext;
}

void FAR PASCAL GetItemText(PGROUP pGroup, PITEM pItem, LPSTR lpT, int index)
{
    LPITEMDEF lpid;

    lpid = LockItem(pGroup,pItem);
    if (!lpid)
      {
	*lpT = 0;
	return;
      }

    switch (index)
      {
    case 0:
	lstrcpy(lpT,PTR(lpid->pName));
	break;

    case 1:
	lstrcpy(lpT,PTR(lpid->pCommand));
	break;

    case 2:
	lstrcpy(lpT,PTR(lpid->pIconPath));
	break;

    default:
	*lpT = 0;
	break;
      }

    UnlockGroup(pGroup->hwnd);
}

void NEAR PASCAL lmemcpy(char FAR *dst, char FAR *src, int cb);

HANDLE FAR PASCAL GetItemIcon(HWND hwnd, PITEM pitem)
{
    LPGROUPDEF lpgd;
    LPITEMDEF lpid;
    LPSTR lpIcon;
    DWORD dwReqdIconSize;
    HANDLE hNewIcon;

    lpgd = LockGroup(hwnd);

    if (!lpgd)
	return NULL;

    lpid = ITEM(lpgd,pitem->iItem);

    /* Make sure the hIconGlobal is big enough to hold the new icon */
    if(dwIconGlobalSize < (dwReqdIconSize = ((DWORD)lpid->cbHeader + 
    			   		      lpid->cbANDPlane + lpid->cbXORPlane)))
      {
        /* If not, try to increase the size of hIconGlobal */
        if(!(hNewIcon = GlobalReAlloc(hIconGlobal, dwReqdIconSize, GMEM_ZEROINIT)))
	  {
    	    UnlockGroup(hwnd);
	    return NULL;
	  }
	hIconGlobal = hNewIcon;
	dwIconGlobalSize = GlobalSize(hIconGlobal);
      }

    lpIcon = LockResource(hIconGlobal);
    if (!lpIcon)
      {
    	UnlockGroup(hwnd);
	return NULL;
      }

    // The assumption here is that if the header is OK, then the rest
    // is OK too.  It's up to the create icon routines to NULL the
    // header if anything goes wrong - keeps the speed up.
    if (lpid->cbHeader)
      {
        lmemcpy(lpIcon, PTR(lpid->pHeader), lpid->cbHeader);
        lpIcon += lpid->cbHeader;

        lmemcpy(lpIcon, PTR(lpid->pANDPlane), lpid->cbANDPlane);
        lpIcon += lpid->cbANDPlane;

        lmemcpy(lpIcon, PTR(lpid->pXORPlane), lpid->cbXORPlane);
      }
    else
      {
        // Header has size 0  - indicates trouble.
        // Use a default icon.
#ifdef DEBUG
        OutputDebugString("PM.GII: empty icon.\n\r");
#endif
        UnlockResource(hIconGlobal);
        UnlockGroup(hwnd);
        return NULL;
      }

    UnlockResource(hIconGlobal);
    UnlockGroup(hwnd);
    return hIconGlobal;
}

COLORREF NEAR PASCAL GetTitleTextColor()
{
    COLORREF color;

    color = GetSysColor(COLOR_WINDOW);
    if (((WORD)LOBYTE(LOWORD(color)) +
    	 (WORD)HIBYTE(LOWORD(color)) +
	 (WORD)LOBYTE(HIWORD(color))) >= 3*127)
      {
	return RGB(0,0,0);
      }
    else
      {
	return RGB(255,255,255);
      }
}
/*-------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------*/


void NEAR PASCAL ReverseGroupList(PGROUP pGroup)
{
//    register PITEM pitem, p1, p2;
//    for (p1 = pGroup->pItems, p2 = p1->pNext, p1->pNext = NULL; p2; )
//	{
//	  pitem = p2->pNext;
//	  p2->pNext = p1;
//	  p1 = p2;
//	  p2 = pitem;
//	}
//    pGroup->pItems = p1;

    _asm
      {
	xor	di, di			; DI -> New list
	mov	bx, pGroup
	mov	bx, [bx.pItems] 	; BX -> Old list
	or	bx, bx			; Q: Any items in list?
	jz	Done			;    N: Exit
Loop_Til_Done:
	mov	si, bx			; SI -> Element to reverse
	mov	bx, di			; BX = Old head of new list
	xchg	bx, [si]ITEM.pNext	; Remove item & set next ptr
	mov	di, si			; DI -> Head of new list
	or	bx, bx			; Q: End of old list?
	jnz	Loop_Til_Done		;    N: Keep doing it
Done:
	mov	bx, pGroup
	mov	[bx.pItems], di 	; Set pItems to new list head
      }
}

void NEAR PASCAL PaintGroup(register HWND hwnd)
{
    register HDC hdc;
    PGROUP pGroup;
    PITEM pitem;
    PAINTSTRUCT ps;
    LPGROUPDEF lpgd;
    LPITEMDEF lpid;
    int fontheight;
    HBRUSH hbrTitle;
    HFONT hFontT;
    RECT rcWin;
    TEXTMETRIC tm;
    HDC hdcMem;
    HBITMAP hbmTemp;
    HBRUSH hbr, hbrTemp;
    int nMax;

#if 0
    DWORD dwStartTime;

    dwStartTime = GetTickCount();
    ProfStart();
#endif

    pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);

    hdc = BeginPaint(hwnd,&ps);

    hdcMem = NULL;

    if (!pGroup->pItems)
	goto Exit;

    GetClientRect(hwnd, &rcWin);
    if (!RectVisible(hdc, &rcWin))
	goto Exit;

    if (!(lpgd = LockGroup(hwnd)))
	goto Exit;

    hFontT = SelectObject(hdc, hFontTitle);

    GetTextMetrics(hdc, &tm);
    fontheight = tm.tmHeight + tm.tmExternalLeading;

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, GetTitleTextColor());
    hbrTitle = NULL;

    hdcMem = CreateCompatibleDC(hdc);
    if (!hdcMem)
	goto BitmapSetupComplete;

    if (pGroup->hbm)
      {
	hbmTemp = SelectObject(hdcMem, pGroup->hbm);
	if (hbmTemp)
	    goto BitmapSetupComplete;
	else
	    DeleteObject(pGroup->hbm);
      }

    for (nMax=1, pitem=pGroup->pItems; pitem; pitem=pitem->pNext)
      {
	if (nMax <= pitem->iItem)
	    nMax = pitem->iItem + 1;
      }

    pGroup->hbm = CreateDiscardableBitmap(hdc, cxIcon*nMax, cyIcon);
    if (!pGroup->hbm)
	goto NukeMemDC;

    hbmTemp = SelectObject(hdcMem, pGroup->hbm);
    if (!hbmTemp)
	goto NukeBitmap;

    hbr = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
    if (!hbr)
	goto NukeBitmap;

    hbrTemp = SelectObject(hdcMem, hbr);
    if (!hbrTemp)
	goto NukeBrush;

    PatBlt(hdcMem, 0, 0, cxIcon*lpgd->cItems, cyIcon, PATCOPY);
    SelectObject(hdcMem, hbrTemp);
    DeleteObject(hbr);

    for (pitem = pGroup->pItems; pitem; pitem = pitem->pNext)
      {
	if (!GetItemIcon(hwnd,pitem))
	    goto DeselectAndNukeBitmap;
	else
	    DrawIcon(hdcMem, pitem->iItem*cxIcon, 0, hIconGlobal);
      }
    goto BitmapSetupComplete;

NukeBrush:
    DeleteObject(hbr);

DeselectAndNukeBitmap:
    SelectObject(hdcMem, hbmTemp);

NukeBitmap:
    DeleteObject(pGroup->hbm);
    pGroup->hbm = NULL;

NukeMemDC:
    DeleteDC(hdcMem);
    hdcMem = NULL;

BitmapSetupComplete:

    ReverseGroupList(pGroup); // reverse the icon list

    // Paint the icons
    for (pitem = pGroup->pItems; pitem; pitem = pitem->pNext)
      {
      	if (!pitem->pNext
	    && pGroup == pCurrentGroup
	    && hwndProgman == GetActiveWindow())
	  {
	    hbrTitle = 1;       // Use it as a flag
	  }
	else 
	    hbrTitle = 0;

	lpid = ITEM(lpgd,pitem->iItem);

	if (!bMove || !hbrTitle)
	  {
	    if (hdcMem)
	      {
		BitBlt(hdc, pitem->rcIcon.left + cxOffset,
		       pitem->rcIcon.top + cyOffset,
		       lpgd->cxIcon, lpgd->cyIcon, hdcMem,
		       lpgd->cxIcon*pitem->iItem, 0,
		       SRCCOPY);
	      }
	    else
	      {
		if (RectVisible(hdc,&pitem->rcIcon))
		  {
		    if (GetItemIcon(hwnd,pitem))
		      {
			DrawIcon(hdc, pitem->rcIcon.left + cxOffset,
				 pitem->rcIcon.top + cyOffset, hIconGlobal);
		      }
		    else
		      {
			PatBlt(hdc,pitem->rcIcon.left + cxOffset,
			       pitem->rcIcon.top + cyOffset,
			       cxIcon, cyIcon, BLACKNESS);
		      }
		  }
	      }
	  }
      }

    // Paint the titles.
    for (pitem = pGroup->pItems; pitem; pitem = pitem->pNext)
      {
        // test for the active icon

      	if (!pitem->pNext
	    && pGroup == pCurrentGroup
	    && hwndProgman == GetActiveWindow())
	  {
	    SetTextColor(hdc, GetSysColor(COLOR_CAPTIONTEXT));
	    hbrTitle = CreateSolidBrush(GetSysColor(COLOR_ACTIVECAPTION));
	  }
	else
	  {
	    hbrTitle = 0;
	  }

	lpid = ITEM(lpgd,pitem->iItem);

	if (!bMove || !hbrTitle)
	  {
	    if (hbrTitle)
		FillRect(hdc, &(pitem->rcTitle), hbrTitle);

	    // draw multi line titles like USER does

	    if (pitem->rcTitle.bottom - pitem->rcTitle.top < fontheight*2)
		TextOut(hdc, pitem->rcTitle.left+cxOffset, pitem->rcTitle.top,
			PTR(lpid->pName), lstrlen(PTR(lpid->pName)));
	    else
	      {
		if (RectVisible(hdc,&pitem->rcTitle))
		  {
		    DrawText(hdc,
			PTR(lpid->pName), -1,
			&(pitem->rcTitle),
			bIconTitleWrap ?
			DT_CENTER | DT_WORDBREAK | DT_NOPREFIX :
			DT_CENTER | DT_WORDBREAK | DT_NOPREFIX | DT_SINGLELINE);
		  }
	      }
	  }

	if (hbrTitle)
	  {
	    SetTextColor(hdc, GetTitleTextColor());
	    DeleteObject(hbrTitle);
	    hbrTitle = NULL;
	  }
      }

    ReverseGroupList(pGroup);	// re-reverse the icon list

    if (hFontT)
	SelectObject(hdc,hFontT);

    if (hdcMem)
      {
	SelectObject(hdcMem, hbmTemp);
	DeleteDC(hdcMem);
      }

    UnlockGroup(hwnd);

Exit:
    SetBkMode(hdc, OPAQUE);
    EndPaint(hwnd,&ps);

#if 0
    ProfStop();
    {
    char buf[80];
    wsprintf(buf, "msec to paint group = %ld\r\n", GetTickCount() - dwStartTime);
    OutputDebugString(buf);
    }
#endif
}


PITEM NEAR PASCAL ItemHitTest(PGROUP pGroup, POINT pt)
{
    PITEM pItem;

    for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
      {
	if (PtInRect(&pItem->rcIcon,pt) || PtInRect(&pItem->rcTitle,pt))
	    break;
      }
    return pItem;
}

#if 0
HRGN NEAR PASCAL IconVisibleRgn(PGROUP pGroup, PITEM pItem)
{
    PITEM pItemT;
    HRGN hrgn;
    HRGN hrgnT;

    hrgn = CreateRectRgn(pItem->rcIcon.left,pItem->rcIcon.top,
			 pItem->rcIcon.right,pItem->rcIcon.bottom);

    if (!hrgn)
	return NULL;

    hrgnT = CreateRectRgn(0,0,0,0);
    if (!hrgnT)
      {
	return hrgn;
      }

    for (pItemT = pGroup->pItem;
	 pItemT && pItemT != pItem;
	 pItemT = pItemT->pNext)
      {
	SetRectRgn(hrgnT,pItemT->rcIcon.left,pItemT->rcIcon.top,
			 pItemT->rcIcon.right,pItemT->rcIcon.bottom)
	CombineRgn(hrgn,hrgn,hrgnT,RGN_DIFF);

	SetRectRgn(hrgnT,pItemT->rcTitle.left,pItemT->rcTitle.top,
			 pItemT->rcTitle.right,pItemT->rcTitle.bottom)
	CombineRgn(hrgn,hrgn,hrgnT,RGN_DIFF);
      }

    DeleteObject(hrgnT);

    return hrgn;
}
#endif

HRGN NEAR PASCAL IconExcludedRgn(PGROUP pGroup, PITEM pItem)
{
    RECT rc;
    PITEM pItemT;
    HRGN hrgn, hrgnT;

    hrgn = CreateRectRgn(0,0,0,0);

    if (!hrgn)
	return NULL;

    hrgnT = CreateRectRgn(0,0,0,0);
    if (!hrgnT)
      {
	return hrgn;
      }

    for (pItemT = pGroup->pItems;
	 pItemT && pItemT != pItem;
	 pItemT = pItemT->pNext)
      {
	if (IntersectRect(&rc,&pItem->rcIcon,&pItemT->rcIcon))
	  {
	    SetRectRgn(hrgnT,rc.left,rc.top,rc.right,rc.bottom);
	    CombineRgn(hrgn,hrgn,hrgnT,RGN_OR);
	  }
	if (IntersectRect(&rc,&pItem->rcIcon,&pItemT->rcTitle))
	  {
	    SetRectRgn(hrgnT,rc.left,rc.top,rc.right,rc.bottom);
	    CombineRgn(hrgn,hrgn,hrgnT,RGN_OR);
	  }
      }

    DeleteObject(hrgnT);

    return hrgn;
}

void FAR PASCAL InvalidateIcon(PGROUP pGroup, PITEM pItem)
{
    RECT rc;

    if (!pGroup || !pItem)
	return;
    UnionRect(&rc, &pItem->rcIcon, &pItem->rcTitle);
    if (bAutoArranging)
	UnionRect(&rcArrangeRect, &rcArrangeRect, &rc);
    else
	InvalidateRect(pGroup->hwnd,&rc,TRUE);
}

void FAR PASCAL BringItemToTop(PGROUP pGroup, PITEM pItem, BOOL fUpdate)
{
    PITEM pItemT;
    HRGN hrgn;

    if (pItem == pGroup->pItems)
	return;

    if (hrgn = IconExcludedRgn(pGroup,pItem))
      {
	InvalidateRgn(pGroup->hwnd,hrgn,TRUE);
	DeleteObject(hrgn);
      }

    /* at this point we know there is at least two items, and we're not the
     * first one...
     */

    for (pItemT = pGroup->pItems;
	pItemT->pNext != pItem;
	// pItemT != pItem;
	pItemT = pItemT->pNext)
	;

    pItemT->pNext = pItem->pNext;
    pItem->pNext = pGroup->pItems;
    pGroup->pItems = pItem;

    /* invalidate the whole titles in order to change the color
     */
    if (fUpdate)
      {
        InvalidateRect(pGroup->hwnd,&pItem->rcTitle,TRUE);
        InvalidateRect(pGroup->hwnd,&pItem->pNext->rcTitle,TRUE);
        //InvalidateRect(pGroup->hwnd,&pItemT2->rcTitle,TRUE);
      }
}

void NEAR PASCAL ClickOn(HWND hwnd, POINT pt)
{
    PGROUP pGroup;
    PITEM pItem;

    pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);

    pItem = ItemHitTest(pGroup,pt);
    if (!pItem)
	return;

    BringItemToTop(pGroup,pItem, TRUE);
    ViewActiveItem(pGroup);

    *(LPPOINT)&rcDrag.left = pt;
    *(LPPOINT)&rcDrag.right = pt;
    hwndDrag = hwnd;
        
    InflateRect(&rcDrag, GetSystemMetrics(SM_CXDOUBLECLK) / 2, GetSystemMetrics(SM_CYDOUBLECLK) / 2);
}

void NEAR PASCAL 
DragItem(HWND hwnd)
{
    PGROUP pGroup;
    PITEM pItem;

    pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);
    pItem = pGroup->pItems;

    if (!pItem || hwndDrag != hwnd)
        goto ProcExit;

    /* If the control key isn't down, do a Move operation. */
    bMove = !(GetKeyState(VK_CONTROL) & 0x8000);

    // Don't allow "moves" from RO groups.
    if (pGroup->fRO && bMove == TRUE)
        goto ProcExit;

    // Redraw the window minus the item we're moving.
    // REVIEW - if you just painted the background colour into the
    // pItem->rcIcon area then you could remove the bMove code from 
    // PaintGroup().
    if (bMove)
      {
	InvalidateIcon(pGroup,pItem);
	UpdateWindow(hwnd);
      }

    GetItemIcon(hwnd,pItem);

    if (DragObject(hwndMDIClient, hwnd, OBJ_ITEM,
		   MAKELONG(pGroup,pItem), hIconGlobal) == DRAG_COPY)
      {
	if (bMove)
	    DeleteItem(pGroup,pItem);
      }
    else
      {
	/* Drag was SWP or drag failed... just show the item. */
	if (bMove)
	  {
	    bMove = FALSE;
	    InvalidateIcon(pGroup,pItem);
	  }
      }
ProcExit:
    bMove = FALSE;
}


void NEAR PASCAL GetRealClientRect(
    HWND   hwnd,
    DWORD  dwStyle,
    LPRECT lprcClient)
{
    DWORD Style;

    Style = GetWindowLong(hwnd, GWL_STYLE);

    SetWindowLong(hwnd,GWL_STYLE,dwStyle);
    GetWindowRect(hwnd,lprcClient);
    ScreenToClient(hwnd,(LPPOINT)&lprcClient->left);
    ScreenToClient(hwnd,(LPPOINT)&lprcClient->right);
    SendMessage(hwnd,WM_NCCALCSIZE,0,(LONG)lprcClient);
}


void FAR PASCAL CalcGroupScrolls(HWND hwnd)
{
    register PGROUP pGroup;
    register PITEM pItem;
    RECT rcClient;
    RECT rcRange;
    RECT rcT;
    DWORD dwStyle, dwStyleNew, dwStyleT;
    int iMinPos, iMaxPos;

    if (bNoScrollCalc || IsIconic(hwnd))
	return;

    // Stop re-entrance of this routine.
    bNoScrollCalc = TRUE;

    pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);

    if (!pGroup->pItems)
      {
        // No items...
        SetRectEmpty(&rcRange);
	goto ChangeStyle;
      }

    hWndScrolling = hwnd;
         
    // If the user has selected auto arranging then make
    // the next item in the z-order visable.
    if (bAutoArrange) 
        ViewActiveItem(pGroup);

    SetRectEmpty(&rcRange);

    for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
      {
	UnionRect(&rcRange,&rcRange,&pItem->rcIcon);
	rcT.top = pItem->rcTitle.top;		// don't include the
	rcT.bottom = pItem->rcTitle.bottom;	// title overhang part
	rcT.left = pItem->rcIcon.left;
	rcT.right = pItem->rcIcon.right;
	UnionRect(&rcRange,&rcRange,&rcT);
      }

    if (rcRange.left != rcRange.right)
      {
        // Add on a bit for the left border here.
        rcRange.left -= ((cxArrange-cxIconSpace)/2)+cxOffset;
        // Don't add on a right border so we can cram as many icons in as poss.
        // rcRange.right += ((cxArrange-cxIconSpace)/2);

        // ADJUST THE RECT SO THAT WE DON'T GET SCROLL BARS IF ONLY THE BORDERS
        // OF TEXT ARE NOT VISIBLE ~~~
      }

ChangeStyle:
#if CALLTRACK
    // Call Track.
    DBG(("PM.CGS: Group %x Range %d,%d to %d,%d\n\r", pGroup, rcRange.left, rcRange.top, rcRange.right, rcRange.bottom));
#endif

    dwStyleNew = dwStyle = GetWindowLong(hwnd,GWL_STYLE);

    dwStyleNew &= ~(WS_HSCROLL | WS_VSCROLL);

    for (;;)
      {
	dwStyleT = dwStyleNew;
	GetRealClientRect(hwnd,dwStyleNew,&rcClient);
        
	if (rcRange.left < rcClient.left || rcRange.right > rcClient.right)
	    dwStyleNew |= WS_HSCROLL;
	if (rcRange.top < rcClient.top || rcRange.bottom > rcClient.bottom)
	    dwStyleNew |= WS_VSCROLL;

	if (dwStyleNew == dwStyleT)
	    break;
      }

    if (dwStyleNew == dwStyle && !(dwStyle & (WS_VSCROLL|WS_HSCROLL)))
      {
	/* none there and don't need to add 'em!
	 */
	goto ProcExit;
      }

    UnionRect(&rcRange,&rcClient,&rcRange);

    /* union garantees that left==right or top==bottom in case of no
     * scrollbar.
     */
    rcRange.right -= rcClient.right-rcClient.left;
    rcRange.bottom -= rcClient.bottom-rcClient.top;

    /* if the style changed, don't redraw in sb code, just redraw the
     * frame at the end cause the whole ncarea has to be repainted
     * if it hasn't changed, just move the thumb
     */

    if (dwStyleNew==dwStyle)
      {
	if (dwStyleNew & WS_HSCROLL)
	  {
	    if (GetScrollPos(hwnd,SB_HORZ)!=0)
		goto SetScrollInfo;
	    GetScrollRange(hwnd,SB_HORZ,&iMinPos,&iMaxPos);
	    if ((iMinPos != rcRange.left) || (iMaxPos != rcRange.right))
		goto SetScrollInfo;
	  }
	if (dwStyleNew & WS_VSCROLL)
	  {
	    if (GetScrollPos(hwnd,SB_VERT)!=0)
		goto SetScrollInfo;
	    GetScrollRange(hwnd,SB_VERT,&iMinPos,&iMaxPos);
	    if ((iMinPos != rcRange.top) || (iMaxPos != rcRange.bottom))
		goto SetScrollInfo;
	  }
	goto ProcExit;
      }

SetScrollInfo:
    SetScrollPos(hwnd,SB_HORZ,0,FALSE);
    SetScrollPos(hwnd,SB_VERT,0,FALSE);
    SetScrollRange(hwnd,SB_HORZ,rcRange.left,rcRange.right,FALSE);
    SetScrollRange(hwnd,SB_VERT,rcRange.top,rcRange.bottom,FALSE);


    SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOSIZE
					 | SWP_NOMOVE | SWP_NOACTIVATE
     					 | SWP_DRAWFRAME);
ProcExit:
    // Allow other scroll calculations.
    bNoScrollCalc = FALSE;
}

void NEAR PASCAL ScrollGroup(PGROUP pGroup, int xMove, int yMove, BOOL fCalc)
{
    register PITEM pItem;

    for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
      {
	OffsetRect(&pItem->rcIcon,xMove,yMove);
	OffsetRect(&pItem->rcTitle,xMove,yMove);
      }
    ScrollWindow(pGroup->hwnd,xMove,yMove,NULL,NULL);

    UpdateWindow(pGroup->hwnd);

    if (fCalc)
	CalcGroupScrolls(pGroup->hwnd);
}               

void NEAR PASCAL ViewActiveItem(PGROUP pGroup)
{
    RECT rcClient;
    RECT rc;

    int xMove = 0, yMove = 0;

    GetClientRect(pGroup->hwnd,&rcClient);

    UnionRect(&rc, &pGroup->pItems->rcIcon, &pGroup->pItems->rcTitle);
    // Clip width to that of icon i.e. ignore width of text.
    rc.left = pGroup->pItems->rcIcon.left;
    rc.right = pGroup->pItems->rcIcon.right;

    if (rc.left < rcClient.left)
	xMove = rcClient.left - rc.left;
    else if (rc.right > rcClient.right)
	xMove = rcClient.right - rc.right;

    if (rc.top < rcClient.top)
	yMove = rcClient.top - rc.top;
    else if (rc.bottom > rcClient.bottom)
	yMove = rcClient.bottom - rc.bottom;

    if (xMove || yMove)
	ScrollGroup(pGroup, xMove, yMove,TRUE);
}

BOOL FAR PASCAL CheckHotKey(WORD wParam, LONG lParam)
{
    HWND hwndT;
    PGROUP pGroup;
    PITEM pItem;

    switch (wParam)
      {
    case VK_SHIFT:
    case VK_CONTROL:
    case VK_MENU:
    case VK_RETURN:   
	return FALSE;
      }

    // DBG(("Code %4.4X",wParam));
    if (GetKeyState(VK_SHIFT) < 0)
      {
	// DBG((" + SHIFT"));
	wParam |= HK_SHIFT;
      }
    if (GetKeyState(VK_CONTROL) < 0)
      {
	// DBG((" + CONTROL"));
	wParam |= HK_CONTROL;
      }
    if (GetKeyState(VK_MENU) < 0)
      {
	// DBG((" + ALT"));
	wParam |= HK_ALT;
      }
    if (lParam & F_EXT)
      {
	// DBG((" EXTENDED"));
	wParam |= HK_EXT;
      }

    // DBG(("... Full code %4.4X...\r\n",wParam));

    for (hwndT = GetWindow(hwndMDIClient,GW_CHILD);
	hwndT;
	hwndT = GetWindow(hwndT,GW_HWNDNEXT))
      {
	if (GetWindow(hwndT,GW_OWNER))
	    continue;

	pGroup = (PGROUP)GetWindowWord(hwndT,GWW_PGROUP);

	for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
	  {
	    // DBG(("Checking (%4.4X,%4.4X)...\r\n",pGroup,pItem));

	    if (GroupFlag(pGroup,pItem,ID_HOTKEY) == wParam)
	      {
		// DBG(("F*O*U*N*D\r\n"));
		ExecItem(pGroup,pItem,FALSE, FALSE);
		return TRUE;
	      }
	  }
      }

    return FALSE;
}

void NEAR PASCAL KeyWindow(HWND hwnd, WORD wDirection)
{
    int 	wT;
    int 	wNext;
    RECT	rc;
    RECT	rcT;
    POINT	ptA;
    POINT	ptT;
    PGROUP	pGroup;
    PITEM	pItem, pItemNext;

    pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);

    if (!pGroup->pItems)
	return;

    wNext = 0x7FFF;
    pItemNext = NULL;

    CopyRect(&rc,&pGroup->pItems->rcIcon);

    for (pItem = pGroup->pItems->pNext; pItem; pItem = pItem->pNext)
      {
	CopyRect(&rcT,&pItem->rcIcon);

	ptT.x = rcT.left - rc.left;
	ptT.y = rcT.top - rc.top;
	ptA.x = (ptT.x < 0) ? -ptT.x : ptT.x;
	ptA.y = (ptT.y < 0) ? -ptT.y : ptT.y;

	switch (wDirection)
	  {
	    case VK_LEFT:
		if ((ptT.x >= 0) || (ptA.x < ptA.y))
		    continue;
		break;

	    case VK_RIGHT:
		if ((ptT.x <= 0) || (ptA.x < ptA.y))
		    continue;
		break;

	    case VK_DOWN:
		if ((ptT.y <= 0) || (ptA.y < ptA.x))
		    continue;
		break;

	    case VK_UP:
		if ((ptT.y >= 0) || (ptA.y < ptA.x))
		    continue;
		break;

	    default:
		/* illegal key
		 */
		return;
	  }

	wT = ptA.y + ptA.x;

	if (wT <= wNext)
	  {
	    wNext = wT;
	    pItemNext = pItem;
	  }
      }

    if (pItemNext)
      {
	BringItemToTop(pGroup,pItemNext, TRUE);
	ViewActiveItem(pGroup);
      }
}

void NEAR PASCAL CharWindow(register HWND hwnd, register WORD wChar)
{
    LPGROUPDEF lpgd;
    LPITEMDEF lpid;
    PGROUP pGroup;
    PITEM pItem, pItemLast;

    pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);

    if (!pGroup->pItems)
	return;

    lpgd = LockGroup(hwnd);
    if (!lpgd)
	return;

    // Search for item, skip the currently selected one.
    for ( pItem = pGroup->pItems->pNext; pItem; pItem=pItem->pNext)
      {
        lpid = ITEM(lpgd,pItem->iItem);
        // REVIEW wchar is a single key and can't be DBCS
        if (AnsiUpper((LPSTR) (DWORD) wChar) 
          == AnsiUpper((LPSTR) (DWORD) (BYTE) *PTR(lpid->pName))) 
          {
            pItemLast = MakeFirstItemLast(pGroup);
            BringItemToTop(pGroup,pItem, FALSE);
            // Handle updates.
            InvalidateRect(pGroup->hwnd,&pItem->rcTitle,TRUE);
            InvalidateRect(pGroup->hwnd,&pItemLast->rcTitle,TRUE);
            ViewActiveItem(pGroup);
            break;
          }
      }
    UnlockGroup(hwnd);
}

void NEAR PASCAL ScrollMessage(HWND hwnd, WORD wMsg, WORD wParam, LONG lParam)
{
    int 	wMin;
    int 	wMax;
    int 	wPos;
    int 	wInc;
    int 	wPage;
    int		wNewPos;
    RECT	rcClient;
    int 	yMove;
    int 	xMove;
    BOOL        fTemp;

    GetClientRect(hwnd, &rcClient);

    if (wMsg == WM_HSCROLL)
      {
	GetScrollRange(hwnd, SB_HORZ, &wMin, &wMax);
	wPos = GetScrollPos(hwnd, SB_HORZ);
	wInc = cxIconSpace;
	wPage = (rcClient.right-rcClient.left) / 2;
      }
    else
      {
	GetScrollRange(hwnd, SB_VERT, &wMin, &wMax);
	wPos = GetScrollPos(hwnd, SB_VERT);
	wInc = cyIconSpace;
	wPage = (rcClient.bottom-rcClient.top) / 2;
      }

    switch (wParam)
      {
	case SB_BOTTOM:
	    wNewPos = wMax;
	    break;

	case SB_TOP:
	    wNewPos = wMin;
	    break;

	case SB_LINEDOWN:
	    wNewPos = wPos + wInc;
	    break;

	case SB_LINEUP:
	    wNewPos = wPos - wInc;
	    break;

	case SB_PAGEDOWN:
	    wNewPos = wPos + wPage;
	    break;

	case SB_PAGEUP:
	    wNewPos = wPos - wPage;
	    break;

	case SB_THUMBTRACK:
	case SB_THUMBPOSITION:
	    wNewPos = LOWORD(lParam);
	    break;

	case SB_ENDSCROLL:
            // We might suddenly not need the scroll bars anymore so
            // check now.
            // Stop CGS from moving the view.
            fTemp = bAutoArrange;
            bAutoArrange = FALSE;
	    CalcGroupScrolls(hwnd);
            bAutoArrange = fTemp;
	    /*** FALL THRU ***/

	default:
	    return;
	}

    if (wNewPos < wMin)
	wNewPos = wMin;
    else if (wNewPos > wMax)
	wNewPos = wMax;

    if (wMsg == WM_VSCROLL)
      {
	SetScrollPos(hwnd, SB_VERT, wNewPos, TRUE);
	yMove = wPos - wNewPos;
	xMove = 0;
      }
    else
      {
	SetScrollPos(hwnd, SB_HORZ, wNewPos, TRUE);
	yMove = 0;
	xMove = wPos - wNewPos;
      }

    ScrollGroup((PGROUP)GetWindowWord(hwnd,GWW_PGROUP),xMove,yMove,FALSE);
}

void NEAR PASCAL OfficialRect(HWND hwnd, LPRECT lprc, int x, int y, 
    int xOffset, int yOffset)
{
    // Work out were the icon should go in the icon grid, taking
    // note of where the scroll bars are.

    lprc->right = 
        (lprc->left = x-xOffset+(cxIconSpace-cxArrange)/2) 
        + cxArrange - 1;

    lprc->bottom = 
        (lprc->top = y-yOffset) 
        + cyArrange - 1;
}

BOOL NEAR PASCAL IconOverlaps(PGROUP pGroup, LPRECT lprc, int xOffset, 
    int yOffset)
{
    register PITEM pItem;
    RECT rcT;

    for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
      {
        // Ignore icons at -1. This is where icon's get put when
        // we don't know where to put them and they will get moved 
        // later.  
	if (pItem->rcIcon.left == -1)
	    continue;

	OfficialRect(pGroup->hwnd, &rcT,pItem->rcIcon.left,
            pItem->rcIcon.top, xOffset, yOffset);
	if (IntersectRect(&rcT,&rcT,lprc))
	    return TRUE;
      }
    return FALSE;
}

// NB This is called for every icon at init time so put anything to do with
// finding icon positions inside the `if' because that's skipped on init.
// If you don't it'll get tres slow.

void FAR PASCAL ComputeIconPosition(
    PGROUP pGroup,
    POINT pt,
    LPRECT lprcIcon,
    LPRECT lprcTitle,
    LPSTR lpText)
{
    HDC hdc;
    int cch;
    RECT rcClient, rcT;
    HFONT hFontT;
    int xsp, ysp;       // Current position of scrollbar.
    int vMax, vMin;     // Range.
    int hMax, hMin;     // Range.
    int xOffset, yOffset;
    DWORD dwStyle;
    WINDOWPLACEMENT wp;

    if (pt.x == -1)
      {
	/* icon is in "find me a default position" mode...
	 * so search the icon space for it...
	 */

        // Get the current window style.
        dwStyle = GetWindowLong(pGroup->hwnd,GWL_STYLE);

        if (dwStyle & WS_MINIMIZE)
          {
//            DBG(("PM.CIP: Window Minimised\n\r"));
            // We want to use the restored state of the window.
            // GetInternalWindowPos(pGroup->hwnd, &rcClient, NULL);
	    wp.length = sizeof(wp);
	    GetWindowPlacement(pGroup->hwnd, &wp);
	    rcClient = wp.rcNormalPosition;
            // Convert from screen coords to client coords.
            OffsetRect(&rcClient, -rcClient.left, -rcClient.top);
          }
        else
          {
//            DBG(("PM.CIP: Window normal or maxed.\n\r"));
            // Take into account scroll bars.
            GetClientRect(pGroup->hwnd, &rcClient);

// REVIEW  Ignore scroll bars or not ?
#if 0
            // Ignore scroll bars.
            GetRealClientRect(pGroup->hwnd, dwStyle&~(WS_VSCROLL|WS_HSCROLL),
                &rcClient);
            SetWindowLong(pGroup->hwnd,GWL_STYLE,dwStyle);
#endif
          }

        if (dwStyle & WS_HSCROLL)
          {
             xsp = GetScrollPos(pGroup->hwnd, SB_HORZ);
             GetScrollRange(pGroup->hwnd, SB_HORZ, &hMin, &hMax);
             xOffset = xsp-hMin;     // Offset icon grid to match scroll bar pos.
          }
        else
             xOffset = 0;

        if (dwStyle & WS_VSCROLL)
          {
             ysp = GetScrollPos(pGroup->hwnd, SB_VERT);
             GetScrollRange(pGroup->hwnd, SB_VERT, &vMin, &vMax);
             yOffset = ysp-vMin;     // Offset icon grid.
          }
        else
             yOffset = 0;

	pt.x = (cxArrange-cxIconSpace)/2 + cxOffset - xOffset;
	pt.y = 0 - yOffset;
        // Set this icon's left to -1 so that it'll be excluded
        // by the IconOverlaps check.
        lprcIcon->left = -1;

	for (;;)
	  {
	    OfficialRect(pGroup->hwnd,&rcT,pt.x,pt.y, xOffset, yOffset);

	    if (!IconOverlaps(pGroup,&rcT,xOffset, yOffset))
                {
		break;
                }

	    if (rcT.right + cxArrange > rcClient.right)
	      {
		pt.x = (cxArrange-cxIconSpace)/2 + cxOffset - xOffset;
		pt.y += cyArrange;
	      }
	    else
	      {
		pt.x += cxArrange;
	      }
	  }
      }

    SetRect(lprcIcon, pt.x, pt.y, pt.x+cxIconSpace, pt.y+cyIconSpace);

    if (IsRectEmpty(lprcTitle))
      {
	cch = lstrlen(lpText);

	hdc = GetDC(pGroup->hwnd);
	hFontT = SelectObject(hdc,hFontTitle);
	// compute the icon rect using DrawText
	lprcTitle->right = cxArrange - (2 * cxOffset);
	DrawText(hdc, lpText, -1,
	    lprcTitle, bIconTitleWrap ?
	    DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX :
	    DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_SINGLELINE);

	if (hFontT)
	    SelectObject(hdc,hFontT);
	ReleaseDC(pGroup->hwnd,hdc);
	lprcTitle->right += cxOffset*2;
	lprcTitle->bottom+= dyBorder*2;
      }
    else
      {
	SetRect(lprcTitle, 0, 0, lprcTitle->right-lprcTitle->left,
		lprcTitle->bottom-lprcTitle->top);
      }
//    OffsetRect(lprcTitle, (pt.x - (lprcTitle->right - cxIconSpace) / 2)-cxOffset,
//	       pt.y + cyIconSpace - dyBorder);

      OffsetRect(lprcTitle, pt.x+(cxIconSpace/2)-((lprcTitle->right-lprcTitle->left)/2),
          pt.y + cyIconSpace - dyBorder);

// REVIEW Very expensive to do this here.
//    if ((bAutoArrange) && (!bAutoArranging))
//	ArrangeItems(pGroup->hwnd);
}

/*-------------------------------------------------------------------------*/
void NEAR PASCAL MoveItem(PGROUP pGroup, PITEM pItem, POINT pt)
{
    LPITEMDEF lpid;

    /* if the position is the same, ignore
     */
    if (pt.x == pItem->rcIcon.left && pt.y == pItem->rcIcon.top)
	return;

    /* repaint the original position
     */
    InvalidateIcon(pGroup,pItem);

    lpid = LockItem(pGroup,pItem);
    if (!lpid)
	return;

    ComputeIconPosition(pGroup,pt,&pItem->rcIcon,&pItem->rcTitle,
			PTR(lpid->pName));

    UnlockGroup(pGroup->hwnd);

    /* repaint the new position
     */
    InvalidateIcon(pGroup,pItem);

//    CalcGroupScrolls(pGroup->hwnd);

}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DropObject() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG NEAR PASCAL DropObject(HWND hWnd, LPDROPSTRUCT lpds)
{
  BOOL		fNC;
  BOOL		fOk;
  POINT 	pt;
  LPPOINT	lppt;
  LPOFSTRUCT	lpof;
  PGROUP	pGroup;
  PITEM 	pItem;
  RECT          rcClient;

#ifdef CALLTRACK
  DBG(("PM.DO: \n\r"));
#endif

  pGroup = pCurrentGroup;
  pItem = pGroup->pItems;

  pt = lpds->ptDrop;

  // A drop anywhere in the window is valid.
  GetWindowRect(hWnd, &rcClient);
  // Convert to client coords.
  ScreenToClient(hWnd,(LPPOINT)&(rcClient.left));
  ScreenToClient(hWnd,(LPPOINT)&(rcClient.right));

  if (pt.x >= rcClient.left && pt.y >= rcClient.top && pt.x <= rcClient.right
    && pt.y <= rcClient.bottom)
    {
      /* Dropped in given point of client area. */
      fNC = FALSE;
      pt.x -= (GetSystemMetrics(SM_CXICON) / 2) + 2;
      pt.y -= (GetSystemMetrics(SM_CYICON) / 2) + 2;
      lppt = &pt;
    }
  else
    {
      /* Dropped in nonclient area. */
      fNC = TRUE;
      lppt = NULL;
    }

  // Are we iconic ?
  if (IsIconic(hWnd))
    {
      // Yep, we'll need to use default positioning.
      fNC = TRUE;
      lppt = NULL;
    }

  if (lpds->wFmt == DOF_EXECUTABLE || lpds->wFmt == DOF_DOCUMENT)
    {
      lpof = (LPOFSTRUCT)MAKELONG(0, HIWORD(lpds->dwData));
      if (!lpof)
	  return(NULL);

      BuildDescription(szNameField, lpof->szPathName);

      return(CreateNewItem(hWnd,
		szNameField, lpof->szPathName, lpof->szPathName, "",
		0, FALSE, 0, NULL, lppt, FALSE) != NULL);
    }

  if ((hWnd == pGroup->hwnd) && (bMove))
    {
      /* Don't drop on our own non-client area. */
      if (fNC)
	  return(NULL);


      // REVIEW If group is ro then warn them now ???.
      if (!GroupCheck(pGroup))
        {
        // Do nothing for now.
        }

      /* We are just moving the item within its own group.
       * Hide it first so the icon title is treated correctly.
       */
      MoveItem(pGroup,pItem, pt);

      if ((bAutoArrange) && (!bAutoArranging))
          ArrangeItems(pGroup->hwnd);
      else if (!bAutoArranging)
          CalcGroupScrolls(pGroup->hwnd);

      return(DRAG_SWP);
    }
  else
    {
      /* Copy the item to the new group...  Set the hourglass
       * cursor (it will get unset after the message returns),
       * select the new group, and add the item at the specified
       * point.
       */
      fOk = DuplicateItem(pGroup,pItem,
		  (PGROUP)GetWindowWord(hWnd,GWW_PGROUP),lppt) != NULL;
      
      
      // Re-Arrange items within the destination group.
      // NB The source will been taken care of by the DeleteItem routine
      // called from DragItem.
      if ((bAutoArrange) && (!bAutoArranging))
        {
          // Destination
          ArrangeItems(hWnd);
        }
      else if (!bAutoArranging)
        {
          // Destination
          CalcGroupScrolls(hWnd);
        }

      // View the current item.
      BringItemToTop(pGroup,pItem, TRUE);
      ViewActiveItem(pGroup);

      // If the dest isn't minimised then move the focus to it.
      if (!IsIconic(hWnd))
           SetFocus(hWnd);
      return(fOk ? DRAG_COPY : NULL);
    }

}

LONG FAR PASCAL DropFiles(HWND hwnd, HANDLE hDrop)
{
    POINT pt;
    LPPOINT lppt;
    WORD i;
    HCURSOR hCursor;

    hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
    ShowCursor(TRUE);

    if (!DragQueryPoint(hDrop,&pt) || DragQueryFile(hDrop,-1,NULL,0) != 1)
      {
	lppt = NULL;
      }
    else
      {
	pt.x -= (GetSystemMetrics(SM_CXICON) / 2) + 2;
	pt.y -= (GetSystemMetrics(SM_CYICON) / 2) + 2;
	lppt = &pt;
      }

    for (i=0; DragQueryFile(hDrop,i,szPathField,MAXITEMPATHLEN); i++)
      {
        /* Verify the file's existance... */
        FindExecutable(szPathField,NULL,szDirField);
        if (!ValidatePath(hwndProgman, szPathField, szDirField, NULL))
            continue;
	BuildDescription(szNameField,szPathField);

        HandleDosApps(szDirField);

	if (!CreateNewItem(hwnd,
		      szNameField,		// name
		      szPathField,		// command
		      szDirField,		// icon path
		      NULL,			// no default dir
		      0,0,			// no hotkey, no min on run
		      0,0,			// default icon
		      lppt,			// at this point
		      TRUE))			// activate it
		break;
      }

    DragFinish(hDrop);

    ShowCursor(FALSE);
    SetCursor(hCursor);

    if ((bAutoArrange) && (!bAutoArranging))
        ArrangeItems(hwnd);
    else if (!bAutoArranging)
        CalcGroupScrolls(hwnd);

    return 1L;
}

LONG FAR PASCAL GroupWndProc(
    HWND hwnd,
    WORD wMsg,
    WORD wParam,
    LONG lParam)
{
    switch (wMsg)
      {
    case WM_CREATE:
      {
	LPMDICREATESTRUCT lpmdics;

	lpmdics = (LPMDICREATESTRUCT)(((LPCREATESTRUCT)lParam)->lpCreateParams);
	SetWindowWord(hwnd, GWW_PGROUP, LOWORD(lpmdics->lParam));
	DragAcceptFiles(hwnd,TRUE);
        SetFocus(hwnd);
	break;
      }

    case WM_PAINT:
	PaintGroup(hwnd);
	break;

    case WM_LBUTTONDOWN:
	ClickOn(hwnd,MAKEPOINT(lParam));
	break;

    case WM_MOUSEMOVE:
	if (!IsRectEmpty(&rcDrag) && !PtInRect(&rcDrag,MAKEPOINT(lParam)) 
            && !fNoFileMenu && wEditLevel<2)
	  {
	    SetRect(&rcDrag,0,0,0,0);
	    DragItem(hwnd);
	  }
	break;

    case WM_LBUTTONUP:
	SetRect(&rcDrag,0,0,0,0);
	break;

    case WM_NCLBUTTONDBLCLK:
    	if (IsIconic(hwnd) && (GetKeyState(VK_MENU) < 0))
		PostMessage(hwndProgman, WM_COMMAND, IDM_PROPS, 0L);
	else
		goto DefProc;
	break;

    case WM_LBUTTONDBLCLK:
	if (ItemHitTest((PGROUP)GetWindowWord(hwnd,GWW_PGROUP),
			MAKEPOINT(lParam)))
	  {
	    if (GetKeyState(VK_MENU) < 0)
              {
                if (!fNoFileMenu)
		    PostMessage(hwndProgman,WM_COMMAND,IDM_PROPS,0L);
              }
	    else
              {
		PostMessage(hwndProgman,WM_COMMAND,IDM_OPEN,0L);
              }
	  }
        else
          {
            // Check for Alt-dblclk on nothing to get new item
	    if (GetKeyState(VK_MENU) < 0 && !fNoFileMenu)
            	MyDialogBox(ITEMDLG, hwndProgman, (FARPROC)NewItemDlgProc);
          }
        
	break;

    case WM_VSCROLL:
    case WM_HSCROLL:
	ScrollMessage(hwnd,wMsg,wParam,lParam);
	break;

    case WM_CLOSE:
	SendMessage(hwnd, WM_SYSCOMMAND, SC_MINIMIZE, 0L);
	break;

    case WM_SYSCOMMAND:
    	if (wParam == SC_RESTORE) 
            {
            if (!LockGroup(hwnd)) 
                {
                if (wLockError == LOCK_LOWMEM) 
                    {            
                    MyMessageBox(hwndProgman, IDS_GROUPFILEERR, IDS_LOWMEM, NULL, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
                    break;
                    } 
                else 
                    {
                    // Lock failed for some other reason - hopefully just 
                    // a group change.  Stop the icon group from being 
                    // restored.
                    break;
                    }
                }
            else 
                {
		UnlockGroup(hwnd);
		}
	    }
	if ((wParam == SC_MAXIMIZE) || (wParam == SC_RESTORE))
	    InvalidateRect(hwnd, NULL, 0);
	if (wParam == SC_MAXIMIZE)
	    SetWindowLong(hwnd, GWL_STYLE,
	      (GetWindowLong(hwnd,GWL_STYLE) & ~(WS_HSCROLL | WS_VSCROLL)));
	goto DefProc;
			

    case WM_SYSKEYDOWN:
        // DBG(("PM.GWP: Sys Keydown \n\r"));
	if (!CheckHotKey(wParam,lParam))
	    goto DefProc;
	break;

    case WM_KEYDOWN:
        // DBG(("PM.GWP: Keydown\n\r"));
	if (!CheckHotKey(wParam,lParam))
	    KeyWindow(hwnd,wParam);
	break;

    case WM_CHAR:
	CharWindow(hwnd,wParam);
	break;

// REVIEW We might want to dissallow dropping on the non-client area of
// window - to do this we have to change the icon on in the drag loop to
// the ghost-buster if we don't want to accept the drag.
#if 0
    case WM_DRAGLOOP:
        {
        RECT rcClient;
        LPDROPSTRUCT lpds;

        // Get the client area.
        GetClientRect(hwnd,&rcClient);
  
        lpds = (LPDROPSTRUCT) lParam;

        if 
            (
               lpds->ptDrop.x >= rcClient.left 
            && lpds->ptDrop.y >= rcClient.top 
            && lpds->ptDrop.x <= rcClient.right
            && lpds->ptDrop.y <= rcClient.bottom
            )
            {
            /* Dragging in client area */
            // DBG(("Client area.\n\r"));
            return TRUE;
            }
        else
            {
            // DBG(("Non-client area.\n\r"));
            return FALSE;
            }

        }
#endif

    case WM_QUERYDROPOBJECT:
      {
        PGROUP pGroup;

        pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);

        if (pGroup->fRO)
            {
            return FALSE;
            }

	if (((LPDROPSTRUCT)lParam)->wFmt == OBJ_ITEM)  
            {
	    return TRUE;
            }
	goto DefProc;
      }

    case WM_DROPOBJECT:
	if (((LPDROPSTRUCT)lParam)->wFmt == OBJ_ITEM)
	    return DropObject(hwnd,(LPDROPSTRUCT)lParam);
	goto DefProc;

    case WM_DROPFILES:
	return DropFiles(hwnd,wParam);

    case WM_NCACTIVATE:
      {
	PGROUP pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);
	InvalidateRect(hwnd,&pGroup->pItems->rcTitle,TRUE);
	goto DefProc;
      }

    case WM_SIZE:
	lParam = DefMDIChildProc(hwnd, wMsg, wParam, lParam);
	if (wParam != SIZEICONIC)
	  {
	    if ((bAutoArrange) && (!bAutoArranging))
		ArrangeItems(hwnd);
	    else if (!bAutoArranging)
		CalcGroupScrolls(hwnd);
	  }
	return(lParam);

    case WM_MDIACTIVATE:
        // DBG(("PM.GWP: MDIActivate\n\r"));

	if (!pCurrentGroup)
	    goto DefProc;

	/* If we are de-activating this window... */
	if (!LOWORD(lParam))
	  {
	    /* We're the last window... punt. */
	    pCurrentGroup = NULL;
	  }
	else if (!wParam)
	    /* Update pCurrentGroup to the node being activated. */
	    pCurrentGroup = (PGROUP)GetWindowWord((HWND)LOWORD(lParam), GWW_PGROUP);
	else
	    SetFocus(hwnd);

	goto DefProc;


    default:
DefProc:
        return DefMDIChildProc(hwnd,wMsg,wParam,lParam);
      }
    return 0L;
}



// The #if 0 stuff is debug code for the rather bogus sort algorithm, patched
// for now.  Leave the code in for a least a 5 builds beyond 41 to make sure
// that the AR code with scroll bars is ok.
/*--------------------------------------------------------------------------*/
/*									    */
/*  ArrangeItems() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Arranges iconic windows within a group. */

void FAR PASCAL ArrangeItems(HWND hwnd)
{
    PGROUP pGroup;
    register PITEM pItem;
    PITEM pItemT;
    int xSlots;
    register int i;
    int j,k;
    RECT rc;
    LPGROUPDEF lpgd;
    PITEM rgpitem[CITEMSMAX];
    POINT pt;
    int t1, t2;
    LONG style;

    if (bAutoArranging || IsIconic(hwnd))
	return;

#ifdef CALLTRACK
    DBG(("PM.AI: Arranging %x\n\r", hwnd));
#endif

    pGroup = (PGROUP)GetWindowWord(hwnd,GWW_PGROUP);

    if (!pGroup)
	return;

    // If the group is RO then don't rearrange the items, just update the
    // scroll bars/
    if (!GroupCheck(pGroup))
        {
        CalcGroupScrolls(hwnd);
        return;
        }

#if 0
    DBG(("\n\r"));
#endif

    bAutoArranging = TRUE;
    SetRectEmpty(&rcArrangeRect);

    style = GetWindowLong(hwnd,GWL_STYLE);
    GetRealClientRect(hwnd,style&~(WS_VSCROLL|WS_HSCROLL),&rc);
    SetWindowLong(hwnd,GWL_STYLE,style);

    xSlots = (rc.right - rc.left)/cxArrange;
    if (xSlots < 1)
	xSlots = 1;

    /* sort the items by x location within a row, or by row if the
     * rows are different
     */
    k = 0;
    for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
      {
#if 0
        char szTemp[128];
        int t3;

        GetItemText(pGroup, pItem, szTemp, 0);
        DBG(("PM.AI: Item %s @ %d, %d\n\r", (LPSTR) szTemp, pItem->rcIcon.left, pItem->rcIcon.top));
#endif

	/* find nearest row 
	 */
	t1 = pItem->rcIcon.top + cyArrange/2;
        if (t1 >= 0)
	    t1 -= t1 % cyArrange;
        else
	    t1 += t1 % cyArrange;
#if 0
        DBG(("pm.ai: Nearest row %d \n\r", t1));
#endif
	for (i = 0; i < k; i++)
	  {
	    pItemT = rgpitem[i];

	    t2 = pItemT->rcIcon.top + cyArrange/2;
            if (t2 >= 0)
	        t2 -= t2 % cyArrange;
            else
	        t2 += t2 % cyArrange;

	    if (t2 > t1)
		break;
	    else if (t2 == t1 && pItemT->rcIcon.left > pItem->rcIcon.left)
		break;
	  }

	for (j = k; j > i; j--)
	  {
	    rgpitem[j] = rgpitem[j-1];
	  }

	rgpitem[i] = pItem;
#if 0        
        // Debug output.
        for(t3=0;t3<=k;t3++)
          {
            GetItemText(pGroup, rgpitem[t3], szTemp, 0);
            DBG(("PM.AI:     %s\n\r", (LPSTR) szTemp));
          }      
#endif        

	k++;
      }

    lpgd = LockGroup(hwnd);
    if (!lpgd) {
        bAutoArranging = FALSE;
	return;
    }

    bNoScrollCalc = TRUE;
    for (i = 0; i < k; i++)
      {
#if 0
        char szTemp[128];

        GetItemText(pGroup, pItem, szTemp, 0);
#endif

	pItem = rgpitem[i];

	/* cxOffset necessary to match (buggy???) win 3 USER
	 */
	pt.x = (i%xSlots)*cxArrange + (cxArrange-cxIconSpace)/2 + cxOffset;
	pt.y = (i/xSlots)*cyArrange;

#if 0
        GetItemText(pGroup, pItem, szTemp, 0);
        DBG(("PM.AI (Sorted) Item %s @ (%d,%d) to (%d,%d) \n\r", (LPSTR) szTemp, pItem->rcIcon.left, pItem->rcIcon.top, pt.x, pt.y));
#endif
	MoveItem(pGroup,pItem,pt);
      }

    if (!IsRectEmpty(&rcArrangeRect))
        {
	InvalidateRect(pGroup->hwnd,&rcArrangeRect,TRUE);
        }

    UnlockGroup(hwnd);
    bNoScrollCalc = FALSE;
    CalcGroupScrolls(hwnd);

    bAutoArranging = FALSE;
}
