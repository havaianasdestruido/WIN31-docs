/****************************************************************************/
/*									    */
/*  WMPAINT.C - 							    */
/*									    */
/*	Screen Painting Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

int FAR UT_GetParentDCClipBox(HWND hwnd, HDC hdc, LPRECT lprc);
HRGN GetNCUpdateRgn(HWND hwnd, BOOL fValidateFrame);
void DeleteNCUpdateRgn(HRGN hrgn);
void _fastcall SendChildNCPaint(HWND hwnd);

/*--------------------------------------------------------------------------*/
/*									    */
/*  InternalBeginPaint() (called by BeginPaint() in paint.asm)		    */
/*									    */
/*--------------------------------------------------------------------------*/

HDC CALLBACK InternalBeginPaint(HWND hwnd, PAINTSTRUCT FAR *lpps, BOOL fWindowDC)
{
    HRGN hrgnUpdate;
    HDC hdc;
    BOOL fSendEraseBkgnd;

#ifdef DEBUG
    /* Zap paint struct buffer before filling it.
     */
    DebugFillStruct(lpps, sizeof(PAINTSTRUCT));
#endif

    // We're processing a WM_PAINT message: clear this flag.
    //
    ClrWF(hwnd, WFPAINTNOTPROCESSED);

    // BACKWARD COMPATIBILITY HACK ALERT
    //
    // In Win 3.0 and below, calling BeginPaint() on an iconic window with
    // an icon returned a non-empty window DC for use by WM_PAINTICON when
    // drawing the icon.  This was a complete hack, but Forest&Trees depends
    // on this hack in order to draw its icons: they hook out WM_PAINTICON
    // themselves.
    //
    // So, if we detect this case here, we set fWindowDC = TRUE so we
    // return the proper kind of DC.
    //
    if (hwnd != hwndDesktop && !TestWF(hwnd, WFWIN31COMPAT))
    {
	if (TestWF(hwnd, WFMINIMIZED) && hwnd->pcls->hIcon)
	    fWindowDC = TRUE;
    }

    // If necessary, send our WM_NCPAINT message now.
    // We have to send this message BEFORE we diddle hwnd->hrgnUpdate,
    // because an app may call ValidateRect or InvalidateRect in its
    // handler, and it expects what it does to affect what gets drawn
    // in the later WM_PAINT.
    //
    if (TestWF(hwnd, WFSENDNCPAINT))
    {
        hrgnUpdate = GetNCUpdateRgn(hwnd, FALSE);
        SendNCPaint(hwnd, hrgnUpdate);
        DeleteNCUpdateRgn(hrgnUpdate);
    }


    // Hide the caret if needed.  Do this before we get the DC so
    // that if HideCaret() gets and releases a DC we will be able
    // to reuse it later here.
    //
    if (hwnd == caret.hwnd)
	InternalHideCaret();

    if (fSendEraseBkgnd = TestWF(hwnd, WFSENDERASEBKGND))
    {
	ClrWF(hwnd, WFERASEBKGND);
	ClrWF(hwnd, WFSENDERASEBKGND);
    }

    // Validate the entire window.
    //
    if (NEEDSPAINT(hwnd))
	DecPaintCount(hwnd);

    hrgnUpdate = hwnd->hrgnUpdate;

    ClrWF(hwnd, WFINTERNALPAINT);
    hwnd->hrgnUpdate = NULL;

    ClrWF(hwnd, WFUPDATEDIRTY);

    // Clear these flags for backward compatibility
    //
    lpps->fIncUpdate = lpps->fRestore = FALSE;

    // Get a DC clipped to the update region for the window.
    //
    lpps->hdc = hdc  = IGetDCEx(hwnd, hrgnUpdate, (fWindowDC
	    ? (DCX_USESTYLE | DCX_INTERSECTRGN | DCX_NEEDFONT | DCX_WINDOW)
	    : (DCX_USESTYLE | DCX_INTERSECTRGN | DCX_NEEDFONT)));

    if (UT_GetParentDCClipBox(hwnd, hdc, (LPRECT)&lpps->rcPaint))
    {
        // If necessary, erase our background.
	//
	if (fSendEraseBkgnd)
	    SendEraseBkgnd(hwnd, hdc, hrgnUpdate);

	/* Intermission app destroys itself during the above call. So, we must
	 * check for hwnd to be valid; Otherwise, it gp faults in  SendChildNCPaint
	 * Fix for Bug #14105 -- SANKAR -- 11/02/91 --
	 */
	if(!IsWindow(hwnd))
	    return((HDC)NULL);
    }

    // Now that we're completely erased, see if there are any children
    // that couldn't draw their own frames because their update region
    // got deleted.
    //
    SendChildNCPaint(hwnd);

    // Set the fErase flag if the WM_ERASEBKGND message didn't do anything,
    // which means that the app needs to do the erasing.
    //
    lpps->fErase = TestWF(hwnd, WFERASEBKGND);

    return(hdc);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  EndPaint() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IEndPaint(HWND hwnd, CONST PAINTSTRUCT FAR *lpps)
{
#ifdef DEBUG
    if (!CheckHwnd(hwnd))
	return;
#endif

    ReleaseCacheDC(lpps->hdc, TRUE);

    // Reshow the caret if needed, but AFTER
    // we've released the DC.  This way ShowCaret()
    // can reuse the DC we just released.
    //
    if (hwnd == caret.hwnd)
	InternalShowCaret();

#ifdef DEBUG
    /* Zap paint struct buffer now that we are done with it.
     */
    DebugFillStruct((VOID FAR*)lpps, sizeof(PAINTSTRUCT));
#endif
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  PaintRect() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void CALLBACK PaintRect(hwndBrush, hwndPaint, hdc, hbr, lprc)

HWND   hwndBrush;
HWND   hwndPaint;
HDC    hdc;
HBRUSH hbr;
LPRECT lprc;

{
    DWORD org;

    if (hwndBrush == NULL)
	hwndBrush = hwndDesktop;

    if (hbr < (HBRUSH)CTLCOLOR_MAX)
        hbr = GetControlColor(hwndBrush, hwndPaint, hdc, (WORD)hbr);

    org = GetBrushOrg(hdc);
    SetBrushOrg(hdc, hwndBrush->rcClient.left, hwndBrush->rcClient.top);
    UnrealizeObject(hbr);

    FillRect(hdc, lprc, hbr);

    SetBrushOrg(hdc, LOWORD(org), HIWORD(org));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  FillWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void CALLBACK FillWindow(hwndBrush, hwndPaint, hdc, hbr)

HWND    hwndBrush;
HWND    hwndPaint;
HDC     hdc;
HBRUSH  hbr;

{
  RECT rc;

  /* If there is no hwndBrush (sometimes the parent), use hwndPaint. */
  if (hwndBrush == NULL)
      hwndBrush = hwndPaint;

  if (UT_GetParentDCClipBox(hwndPaint, hdc, (LPRECT)&rc))
      PaintRect(hwndBrush, hwndPaint, hdc, hbr, (LPRECT)&rc);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  RepaintScreen() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This routine is exported for display driver use.  There are times when
 * the driver wants the entire screen to repaint (but not right now).  This
 * was added explicitly for the OS/2 compatibility box and network support.
 * This is currently NOT a documented routine and should not be called by
 * applications.
 *
 * The routine simply calles InvalidateRect() on all windows in the system.
 */

void API RepaintScreen()
{
    InternalInvalidate(hwndDesktop, (HRGN)1,
	    RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  InternalDoPaint() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* NOTE: This MUST be called with all windows locked. */

HWND InternalDoPaint(HWND hwnd, HQ hqCurrent)
{
    HWND hwndT;

    // Enumerate all windows, top-down, looking for one that
    // needs repainting.  Skip windows of other tasks.
    //
    for ( ; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
	if (hwnd->hq == hqCurrent)
	{
	    if (NEEDSPAINT(hwnd))
	    {
		// If this window is transparent, we don't want to
		// send it a WM_PAINT until all its siblings below it
		// have been repainted.  If we find an unpainted sibling
		// below, return it instead.
		//
		if (TestWF(hwnd, WEFTRANSPARENT))
		{
		    hwndT = hwnd;
		    while ((hwndT = hwndT->hwndNext) != NULL)
		    {
			if (NEEDSPAINT(hwndT))
			{
			    if (TestWF(hwndT, WEFTRANSPARENT))
				continue;

			    return hwndT;
			}
		    }
		}
		return(hwnd);
	    }
	}

	if (hwnd->hwndChild != NULL)
	{
	    if ((hwndT = InternalDoPaint(hwnd->hwndChild, hqCurrent)) != NULL)
		return(hwndT);
	}
    }
    return(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DoPaint() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR DoPaint(HWND hwndFilter, LPMSG lpMsg)
{
    HWND hwnd;
    HQ hqCurrent = HqCurrent();

    // If there is a system modal up and it is attached to another task,
    // DON'T do paints.  We don't want to return a message for a window in
    // another task!
    //
    if (hwndSysModal && (hwndSysModal->hq != hqCurrent))
	return(NULL);

    hwnd = InternalDoPaint((hwndSysModal ? hwndSysModal : hwndDesktop), hqCurrent);

    if (hwnd != NULL)
    {
	if (!CheckHwndFilter(hwnd, hwndFilter))
	    return FALSE;

	// We're returning a WM_PAINT message, so clear WFINTERNALPAINT so
	// it won't get sent again later.
	//
	if (TestWF(hwnd, WFINTERNALPAINT))
	{
            ClrWF(hwnd, WFINTERNALPAINT);

	    // If there is no update region, then no more paint for this
	    // window.
	    //
	    if (hwnd->hrgnUpdate == NULL)
		DecPaintCount(hwnd);
	}

        /* Clear this here since some apps (DBFast) don't call GetUpdateRect
	 * Begin/End Paint 
	 */
        ClrWF(hwnd, WFUPDATEDIRTY);


	// If the top level "tiled" owner/parent of this window is iconed,
	// send a WM_PAINTICON rather than a WM_PAINT.
	//
        // BACKWARD COMPATIBILITY HACK
        //
        // 3.0 sent WM_PAINTICON with wParam == TRUE for no apparent
        // reason.  Lotus Notes 2.1 depends on this for some reason
        // to properly change its icon when new mail arrives.
        //
	if (TestWF(hwnd, WFMINIMIZED) && hwnd->pcls->hIcon)
            StoreMessage(lpMsg, hwnd, WM_PAINTICON, (WPARAM)TRUE, 0L, 0L);
	else
	    StoreMessage(lpMsg, hwnd, WM_PAINT, 0, 0L, 0L);

	return TRUE;
    }

    return FALSE;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_GetParentDCClipBox() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* NOTE - This function is FAR because it is used in GetUpdateRect()  */

int FAR UT_GetParentDCClipBox(HWND hwnd, HDC hdc, LPRECT lprc)

{
  RECT rc;

  if (GetClipBox(hdc, (LPRECT)lprc) == NULLREGION)
      return(FALSE);

  if (!hwnd || !TestCF(hwnd, CFPARENTDC))
      return(TRUE);

  /* If parent DC window, then be sure to intersect with client rect. */
  GetClientRect(hwnd, (LPRECT)&rc);
  return(IntersectRect(lprc, lprc, (LPRECT)&rc));
}

// This function is called to erase the background of a window, and
// possibly frame and erase the children too.
//
// WM_SYNCPAINT(wParam)/DoSyncPaint(flags) values:
//
// DSP_ERASE		 - Erase background
// DSP_FRAME		 - Draw child frames
// DSP_ENUMCLIPPEDCHILDREN: - Recurse if children are clipped
// DSP_WM_SYNCPAINT:	 - Called from DefWindowProc() to continue recursion
//			   from thread that owns hwnd, which reduces
//			   inter-app SendMessage traffic in the case where
//			   the "wrong" app is recursing.
// DSP_NOCHECKPARENTS:	 - Don't check
//
//
// Normally, only the DSP_ENUMCLIPPEDCHILDREN bit of flags is
// significant on entry.  If DSP_WM_SYNCPAINT is set, then hrgnUpdate
// and the rest of the flags bits are valid.
//
void FAR DoSyncPaint(HWND hwnd, HRGN hrgnUpdate, WORD flags)
{
    HQ hqCurrent = HqCurrent();

    // If we've done a task switch to the thread that owns hwnd,
    // then hrgnUpdate and flags are already set up.  Go directly
    // to the point where we left off.
    //
    if (flags & DSP_WM_SYNCPAINT)
    {
	flags &= ~DSP_WM_SYNCPAINT;
	goto ContinueSyncPaint;
    }

    // If any of our non-clipchildren parents have an update region, don't do anything.
    // This way we won't redraw our background or frame out of order,
    // only to have it get obliterated when our parent erases his background.
    //
    if (!(flags & DSP_NOCHECKPARENTS))
    {
	if (ParentNeedsPaint(hwnd))
	    return;
	// No need to make this check if we recurse...
	//
	flags |= DSP_NOCHECKPARENTS;
    }

    // Since we're taking care of the frame drawing, we can consider
    // this WM_PAINT message processed.
    //
    ClrWF(hwnd, WFPAINTNOTPROCESSED);

    // Make copies of these flags, because their state might
    // change after we send a message, and we don't want
    // to "lose" them.
    //
    if (TestWF(hwnd, WFSENDNCPAINT))
	flags |= DSP_FRAME;
    if (TestWF(hwnd, WFSENDERASEBKGND))
	flags |= DSP_ERASE;

    if (flags & (DSP_ERASE | DSP_FRAME))
    {
        if (!TestWF(hwnd, WFVISIBLE))
	{
            // If there is nothing to draw, just clear all the bits.
	    //
	    ClrWF(hwnd, WFSENDERASEBKGND);
	    ClrWF(hwnd, WFERASEBKGND);
	    ClrWF(hwnd, WFSENDNCPAINT);
            ClrWF(hwnd, WFPIXIEHACK);
	}
	else
	{
            // If there is no update region, we don't have to do
            // any erasing, but we may need to send an NCPAINT.
            //
            if (hwnd->hrgnUpdate == NULL)
            {
                ClrWF(hwnd, WFSENDERASEBKGND);
                ClrWF(hwnd, WFERASEBKGND);
                flags &= ~DSP_ERASE;
            }

	    // If the destination window is of another thread, send it
	    // a WM_SYNCPAINT message to handle it, rather than doing
	    // the work here.  This reduces the inter-app SendMessage()
	    // traffic involved, by switching to the destination thread
	    // and continuing any recursion there.
	    //
	    if (hwnd->hq != hqCurrent)
	    {
		// If SendMessages aren't allowed, then just return.
		// and let BeginPaint() handle this stuff.
		//
		if (fMessageBox || fTaskIsLocked)
		    return;

                SendMessage(hwnd, WM_SYNCPAINT, (WPARAM)flags, 0L);
		return;
	    }

ContinueSyncPaint:
            hrgnUpdate = GetNCUpdateRgn(hwnd, TRUE);

	    if (flags & DSP_FRAME)
	    {
		// If the message got sent before we got here
		// then do nothing.
		//
		if (TestWF(hwnd, WFSENDNCPAINT))
		{
		    SendNCPaint(hwnd, hrgnUpdate);
		}
	    }

	    if (flags & DSP_ERASE)
	    {
		// If the message got sent before we got here
		// (e.g.: an UpdateWindow() inside WM_NCPAINT handler,
		// for example), don't do anything.
		//
		// WINPROJ.EXE (version 1.0) calls UpdateWindow() in
		// the WM_NCPAINT handlers for its subclassed listboxes
		// in the open dialog.
		//
		if (TestWF(hwnd, WFSENDERASEBKGND))
		{
		    ClrWF(hwnd, WFSENDERASEBKGND);
		    ClrWF(hwnd, WFERASEBKGND);
		    SendEraseBkgnd(hwnd, NULL, hrgnUpdate);
		}
	    }

            DeleteNCUpdateRgn(hrgnUpdate);
	}


    }

    // If we were called by SetWindowPos(), we are being called
    // to make the screen look nice by erasing everything that
    // was invalidated as a result of window rearrangement.
    //
    // In this case, we don't need to worry about our children
    // if we're not CLIPCHILDREN, since they were erased by
    // the current window's erasure.
    //
    // We do this under HwndList() control in case someone destroys
    // one of the windows while we're sending messages.
    //
    if ( (flags & DSP_ALLCHILDREN) ||
	    ((flags & DSP_ENUMCLIPPEDCHILDREN) &&
            TestWF(hwnd, WFCLIPCHILDREN)) )
    {
	PBWL pbwl;
        HWND *phwnd;
        BOOL fDesktop = (hwnd == hwndDesktop);

	if ((pbwl = BuildHwndList(hwnd->hwndChild, BWL_ENUMLIST)) == NULL)
	    return;

	for (phwnd = pbwl->rghwnd; (hwnd = *phwnd) != (HWND)1; phwnd++)
	{
	    if (hwnd == NULL)
		continue;

            if (!fDesktop && TestWF(hwnd, WFCHILD) && hwnd->hq != hqCurrent)
                /* Don't cause any more intertask sendmessages cause it does
		 * bad things to cbt's windowproc hooks. (Due to SetParent
		 * allowing child windows in the topwindow hierarchy.
		 */
                continue;

	    // Note that we pass only certain bits down as we recurse:
	    // the other bits pertain to the current window only.
	    //
	    DoSyncPaint(hwnd, NULL, (flags &
		(DSP_ENUMCLIPPEDCHILDREN | DSP_ALLCHILDREN | DSP_NOCHECKPARENTS)));
	}
	FreeHwndList(pbwl);
    }
}

// Return a non-zero HWND if a non-CLIPCHILDREN parent requires a WM_PAINT message.
//
HWND _fastcall ParentNeedsPaint(HWND hwnd)
{
    while ((hwnd = hwnd->hwndParent) != NULL)
    {
        if (TestWF(hwnd, WFCLIPCHILDREN))
            break;

	if (NEEDSPAINT(hwnd))
	    return hwnd;
    }
    return NULL;
}

BOOL FAR SendEraseBkgnd(HWND hwnd, HDC hdcBeginPaint, HRGN hrgnUpdate)
{
    BOOL fErased = FALSE;

    if (hrgnUpdate != NULL)
    {
        HDC hdc;
	BOOL fIconic = TestWF(hwnd, WFMINIMIZED) && hwnd->pcls->hIcon;

	// If a DC to use was not passed in, get one.
	// We want one clipped to this window's update region.
	//
	if ((hdc = hdcBeginPaint) == NULL)
	{
	    // If the window is iconic and it has a class icon
	    // we want to get a window DC rather than a client DC,
	    // since the client DC will have an empty visrgn.  This
	    // also handles the case where the client window is OWNDC or
	    // CLASSDC -- in that case, the map modes could be all wrong.
	    //
	    hdc = IGetDCEx(hwnd, hrgnUpdate,
		    fIconic
		    ? (DCX_USESTYLE | DCX_INTERSECTRGN | DCX_NODELETERGN | DCX_WINDOW)
		    : (DCX_USESTYLE | DCX_INTERSECTRGN | DCX_NODELETERGN) );
	}

	// If we're minimized and there is a class icon, send
	// the WM_ICONERASEBKGND instead of WM_ERASEBKGND.
	//
	fErased = (BOOL)(DWORD)SendMessage(hwnd,
		(fIconic ? WM_ICONERASEBKGND : WM_ERASEBKGND), (WPARAM)(WORD)hdc, 0L);

	/* Intermission app destroys itself during the above call. So, we must
	 * check for hwnd to be valid;
	 * A part of the fix for Bug #14105 -- SANKAR -- 11/02/91 --
	 */
	if(!IsWindow(hwnd))
	    return(FALSE);

	// If the WM_ERASEBKGND message did not erase the
	// background, then set this flag to let BeginPaint()
	// know to ask the caller to do it via the fErase
	// flag in the PAINTSTRUCT.
	//
	if (!fErased) {
	    SetWF(hwnd, WFERASEBKGND);
	    if (!TestWF(hwnd, WFWIN31COMPAT))
                SetWF(hwnd, WFSENDERASEBKGND);
        }

	// If we got a cache DC in this routine, release it.
	// If one was passed in, its brush origin may have been
	// altered by the WM_ERASEBKGND message handling, so restore it.
	//
	if (hdcBeginPaint == NULL)
	    ReleaseCacheDC(hdc, TRUE);
	else
	    SetBrushOrg(hdc, hwnd->rcClient.left, hwnd->rcClient.top);
    }
    return fErased;
}

// This routine handles a very rare case where a window's update region
// has gotten deleted before it has had a chance to process its
// WFSENDNCPAINT flag.  This is called from BeginPaint().
//
// DoSyncPaint() will also check for and deal with this case in any
// windows it enumerates.
//
void _fastcall SendChildNCPaint(HWND hwnd)
{
    for (hwnd = hwnd->hwndChild; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
        if (hwnd->hrgnUpdate == NULL && TestWF(hwnd, WFSENDNCPAINT))
            SendNCPaint(hwnd, (HRGN)1);
    }
}

void SendNCPaint(HWND hwnd, HRGN hrgnUpdate)
{
    // If the window's active, but its FRAMEON bit hasn't
    // been set yet, set it and make sure that the entire frame
    // gets redrawn when we send the NCPAINT.
    //
    ClrWF(hwnd, WFSENDNCPAINT);
    if (hwnd == hwndActive && !TestWF(hwnd, WFFRAMEON))
    {
	SetWF(hwnd, WFFRAMEON);
	hrgnUpdate = (HRGN)1;
        ClrWF(hwnd, WFNONCPAINT);
    }

    // If PixieHack() has set the WM_NCPAINT bit, we must be sure
    // to send with hrgnClip == (HRGN)1.
    // (see PixieHack() in wmupdate.c)
    //
    if (TestWF(hwnd, WFPIXIEHACK))
    {
        ClrWF(hwnd, WFPIXIEHACK);
        hrgnUpdate = (HRGN)1;
    }

    if (hrgnUpdate != NULL)
    {
	SendMessage(hwnd, WM_NCPAINT, (WPARAM)(WORD)hrgnUpdate, 0L);
    }
}

// Make a copy of hwnd's update region, for use in handling WM_NCPAINT
// messages.  If fValidateFrame is TRUE, then the non-client area is
// "validated" by subtracting it from the update region.
//
static HRGN hrgnNCUpdate = NULL;    // Used to avoid lots of Create/Deletes

HRGN GetNCUpdateRgn(HWND hwnd, BOOL fValidateFrame)
{
    HRGN hrgnUpdate;

    // We must make a copy of our update region, because
    // it could change if we send a message, and we want to
    // make sure the whole thing is used for drawing our
    // frame and background.  We can't use a global
    // temporary region, because more than one app may
    // be calling this routine.
    //
    if ((hrgnUpdate = hwnd->hrgnUpdate) > (HRGN)1)
    {
        if ((hrgnUpdate = hrgnNCUpdate) == NULL)
        {
            hrgnUpdate = CreateRectRgn(0, 0, 0, 0);
            if (hrgnUpdate)
            {
                SetObjectOwner(hrgnUpdate, hInstanceWin);
                MakeObjectPrivate(hrgnUpdate, TRUE);
            }
        }
        hrgnNCUpdate = NULL;

        if (hrgnUpdate == NULL)     // couldn't create a new region.
        {
            hrgnUpdate = (HRGN)1;
        }
        else if (CopyRgn(hrgnUpdate, hwnd->hrgnUpdate) == ERROR)
        {
            DeleteNCUpdateRgn(hrgnUpdate);
            hrgnUpdate = (HRGN)1;
        }

        // Now that we've taken care of any frame drawing,
        // intersect the update region with the window's
        // client area.  Otherwise, apps that do ValidateRects()
        // to draw themselves (e.g., WinWord) won't ever
        // subtract off the part of the update region that
        // overlaps the frame but not the client.
        //
        if (fValidateFrame)
        {
            CalcWindowRgn(hwnd, hrgnInv2, TRUE);
            switch (IntersectRgn(hwnd->hrgnUpdate, hwnd->hrgnUpdate, hrgnInv2))
            {
            case ERROR:
                // If an error occured, we can't leave things as
                // they are: invalidate the whole window and let
                // BeginPaint() take care of it.
                //
                MakeObjectPrivate(hwnd->hrgnUpdate, FALSE);
                DeleteObject(hwnd->hrgnUpdate);
                hwnd->hrgnUpdate = (HRGN)1;
                break;

            case NULLREGION:
                // There is nothing in the client area to repaint.
                // Blow the region away, and decrement the paint count
                // if possible.
                //
                if (hwnd->hrgnUpdate != (HRGN)1)
                  {
                    MakeObjectPrivate(hwnd->hrgnUpdate, FALSE);
                    DeleteObject(hwnd->hrgnUpdate);
                  }
                hwnd->hrgnUpdate = NULL;

                // Dec paint count, but only if INTERNALPAINT is not set...
                //
                if (!TestWF(hwnd, WFINTERNALPAINT))
                    DecPaintCount(hwnd);
                break;
            }
        }
    }

    return hrgnUpdate;
}

void DeleteNCUpdateRgn(HRGN hrgn)
{
    if (hrgn > (HRGN)1)
    {
        if (hrgnNCUpdate == NULL)
            hrgnNCUpdate = hrgn;
        else
          {
            MakeObjectPrivate(hrgn, FALSE);
            DeleteObject(hrgn);
          }
    }
}
