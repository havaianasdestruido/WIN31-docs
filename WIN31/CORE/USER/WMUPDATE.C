/****************************************************************************/
/*									    */
/*  WMUPDATE.C -							    */
/*									    */
/*	Window Updating Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

void InternalInvalidate3(HWND hwnd, HRGN hrgn, WORD flags);

// BACKWARD COMPATIBILITY HACK
//
// In Windows 3.0 and less, ValidateRect/InvalidateRect() call with hwnd == NULL
// always INVALIDATED and ERASED the entire desktop, and synchronously sent
// WM_ERASEBKGND and WM_NCPAINT messages before returning.  The Rgn() calls
// did not have this behavior:
//
// This case is handled in InvalidateRect/ValidateRect, in paint.asm
//
BOOL API IRedrawWindow(HWND hwnd,
        CONST RECT FAR* lprcUpdate, HRGN hrgnUpdate, UINT flags)
{
    HRGN hrgn;

    // Always map NULL to the desktop.
    //
    if (hwnd == NULL)
	hwnd = hwndDesktop;

    // If we're invisible, then nothing to do.
    //
    // BACKWARD COMPATIBILITY HACK
    //
    // For 3.0 apps, we allowed the user to invalidate parts
    // of his icon (i.e., we only checked visibility of the frame here).
    //
    if (!IsVisible(hwnd, !(flags & RDW_FRAME) && TestWF(hwnd, WFWIN31COMPAT)))
        return TRUE;

    hrgn = hrgnUpdate;
    if (flags & (RDW_VALIDATE | RDW_INVALIDATE))
    {
        if (hrgn == NULL)
        {
            hrgn = (HRGN)1;

            if (SELECTOROF(lprcUpdate) != NULL)
            {
                hrgn = hrgnInv0;
                SetRectRgn(hrgn,
                        lprcUpdate->left   + hwnd->rcClient.left,
                        lprcUpdate->top    + hwnd->rcClient.top,
                        lprcUpdate->right  + hwnd->rcClient.left,
                        lprcUpdate->bottom + hwnd->rcClient.top);
            }
        }
        else
        {
            // Make a copy of the passed-in region, because
            // we'll be trashing it...
            //
            if (hrgn != (HRGN)1)
            {
                CopyRgn(hrgnInv0, hrgn);
                hrgn = hrgnInv0;
            }

            OffsetRgn(hrgn, hwnd->rcClient.left, hwnd->rcClient.top);
        }
    }

    InternalInvalidate(hwnd, hrgn, (flags | RDW_REDRAWWINDOW));

    return TRUE;
}

void FAR InternalInvalidate(register HWND hwnd, HRGN hrgnUpdate, WORD flags)
{
    RECT rcParents;
    HRGN hrgnSubtract;

    // Ensure that hrgnSubtract is a valid region: if it's (HRGN)1,
    // use the client region.  If we're framing the window, then
    // we must include the entire window region.
    //
    if (flags & RDW_FRAME)
        rcParents = hwnd->rcWindow;
    else
        rcParents = hwnd->rcClient;

    if (flags & (RDW_VALIDATE | RDW_INVALIDATE))
    {
        hrgnSubtract = hrgnUpdate;
        if (hrgnSubtract == (HRGN)1)
        {
            hrgnSubtract = hrgnInv1;
            CalcWindowRgn(hwnd, hrgnSubtract,
                (flags & RDW_FRAME) ? FALSE : TRUE);
        }

        // Calculate the bounding rectangle of our screen real estate,
        // by intersecting with our parent rectangles.  While we're at
        // it, check the visibility of ourself and our parents.
        //
        // If we're validating, we want to skip this, since there
        // are a number of cases where obscured windows may have
        // update regions to be validated -- in particular, after
        // a ScrollWindow() call where a child window was offset
        // by OffsetChildren() to a new, obscured position.  Some of
        // the 3.0 compatibility hacks also can lead to this situation.
        //
        if ((flags & RDW_INVALIDATE) && !IntersectWithParents(hwnd, &rcParents))
            return;
    }

    // If we're invalidating, and we're being called by the app,
    // we need to invalidate any SPBs that might be affected by
    // drawing in the client area of this window.
    // We have to do this because there is no guarantee that the
    // application will draw in an area that is invalidated
    // (e.g., if the window is completely obscured by another).
    //
    if ((flags & RDW_INVALIDATE) && (flags & RDW_REDRAWWINDOW) && AnySpbs())
    {
        RECT rcInvalid;

        // Intersect the parents rect with the region bounds...
        //
        GetRgnBox(hrgnSubtract, &rcInvalid);
        IntersectRect(&rcInvalid, &rcInvalid, &rcParents);
        SpbCheckRect(hwnd, &rcInvalid, 0);
    }

    // Now go do the recursive update region calculations...
    //
    InternalInvalidate2(hwnd, hrgnUpdate, hrgnSubtract, &rcParents, flags);

    // Finally handle any needed drawing.
    //
    // (NOTE: RDW_UPDATENOW implies RDW_ERASENOW)
    //
    if (flags & RDW_UPDATENOW)
    {
        InternalUpdateWindow(hwnd,
            ((flags & RDW_NOCHILDREN) ? 0 : UW_ENUMCHILDREN));
    }
    else if (flags & RDW_ERASENOW)
    {
        WORD flagsDSP = DSP_ENUMCLIPPEDCHILDREN;

        if (flags & RDW_ALLCHILDREN)
            flagsDSP = DSP_ALLCHILDREN;

        if (flags & RDW_NOCHILDREN)
            flagsDSP = 0;

        DoSyncPaint(hwnd, NULL, flagsDSP);
    }

}

// BACKWARD COMPATIBILITY HACK
//
// In 3.0, WM_NCPAINT messages would be sent to any child window that was
// inside the bounding rectangle of a window management operation involving
// any other child, even if the intersection of that region with the child
// is empty.
//
// Some apps such as Pixie 2.3 and CA Cricket Presents rely on this to ensure
// that their tool windows stay on top of other child windows.  When the tool
// window gets a WM_NCPAINT, it brings itself to the top of the pile.
//
// Borland ObjectVision depends on getting the WM_NCPAINT after an
// invalidation of its parent window in an area that include the non-client
// area of the child.  When it recieves the WM_NCPAINT, it must get a
// clip region of (HRGN)1, or nothing gets drawn.
//
void PixieHack(HWND hwnd, RECT FAR* prcBounds)
{
    // If a child intersects the update region, and it isn't already
    // getting an NCPAINT, then make sure it gets one later.
    //
    // Don't apply this hack to top level windows.
    //
    if (hwnd != hwndDesktop && TestWF(hwnd, WFCLIPCHILDREN)
            && !TestWF(hwnd, WFMINIMIZED))
    {
        for (hwnd = hwnd->hwndChild; hwnd; hwnd = hwnd->hwndNext)
        {
            RECT rc;

            // If the window isn't already getting an NCPAINT message,
            // and it has a caption, and it's inside the bounding rect,
            // make sure it gets a WM_NCPAINT with wParam == (HRGN)1.
            //
            if (!TestWF(hwnd, WFSENDNCPAINT) &&
                    (TestWF(hwnd, WFBORDERMASK) == LOBYTE(WFCAPTION)) &&
                    IntersectRect(&rc, prcBounds, &hwnd->rcWindow))
            {
                SetWF(hwnd, WFSENDNCPAINT);
                SetWF(hwnd, WFPIXIEHACK);       // Force (HRGN)1 clip rgn
            }
        }
    }
}

BOOL InternalInvalidate2(register HWND hwnd, HRGN hrgn,
	HRGN hrgnSubtract, LPRECT prcParents, WORD flags)
{
    // NOTE: Uses hrgnInv2
    //
    RECT rcOurShare;
    WORD flagsChildren;

    // If we're invalidating, we only want to deal with the part of
    // our window rectangle that intersects our parents.
    // This way, we don't end up validating or invalidating more than our
    // fair share. If we're completely obscured by our parents, then there is
    // nothing to do.
    //
    // We don't perform this intersection if we're validating, because there
    // are cases where a child and its update region may exist but be obscured
    // by parents, and we want to make sure validation will work in these
    // cases.  ScrollWindow() can cause this when children are offset, as can
    // various 3.0 compatibility hacks.
    //
    // If we recurse, make sure our children subtract themselves off.
    //
    flagsChildren = flags | RDW_SUBTRACTSELF;
    rcOurShare = hwnd->rcWindow;
    if (flags & RDW_INVALIDATE)
    {
        if (!IntersectRect(&rcOurShare, &rcOurShare, prcParents))
        {
            // BACKWARD COMPATIBILITY HACK: If hrgn is (HRGN)1, we need to
            // invalidate ALL child windows, even if they're not visible.  This
            // is a bummer, because it'll result in all sorts of repaints that
            // aren't necessary.
            //
            // Various apps, including WordStar for Windows and WaveEdit, depend
            // on this behavior.  Here's how WaveEdit relies on this: it has a
            // CS_HDREDRAW | CS_VREDRAW window, that moves its children around
            // with MoveWindow( ..., fRedraw = FALSE).  The windows not part of
            // the new client area didn't get invalidated.
            //
            if (!TestWF(hwnd, WFWIN31COMPAT) && hrgn == (HRGN)1)
            {
                // For purposes of hit-testing, our share is our window
                // rectangle.  However, we don't want to diddle the region
                // passed to us, because by rights we're really clipped out!
                //
                flags &= ~RDW_SUBTRACTSELF;
                flagsChildren &= ~RDW_SUBTRACTSELF;
            }
            else
                return TRUE;
        }

        // If our window rect doesn't intersect the valid/invalid region,
        // nothing further to do.
        //
        if (hrgn > (HRGN)1)
        {
            switch (SmartRectInRegion(hrgn, &rcOurShare))
            {
            case RIR_OUTSIDE:
                return TRUE;

            case RIR_INTERSECT:
                break;

            case RIR_INSIDE:
                // If the rectangle is completely within hrgn, then
                // we can use (HRGN)1, which is much faster and easier to deal with.
                //
                // COMPAT HACK:  There are some apps (PP, MSDRAW) that depend
                // on some weirdities of the 3.0 GetUpdateRect in order to
                // paint properly.  Since this stuff hinges on whether the
                // update region is 1 or a real region, we need to simulate
                // when 3.0 would generate a HRGN(1) update region. The
                // following optimization was not made in 3.0, so we yank it
                // in 3.1 for these apps. (bugs 8235,10380)
                //
                if (!(GetAppCompatFlags(LpqFromHq(hwnd->hq)->hTask) & GACF_NOHRGN1))
                    hrgn = (HRGN)1;
                break;
            }
        }
    }
    // Go diddle the update region (BEFORE our clipped children have
    // done their thing to hrgnSubtract)
    //
    if (!TestWF(hwnd, WFCLIPCHILDREN))
	InternalInvalidate3(hwnd, hrgn, flags);

    // If this is a GACF_ALWAYSSENDNCPAINT app, take care of it...
    //
    if (TestWF(hwnd, WFALWAYSSENDNCPAINT))
        PixieHack(hwnd, &rcOurShare);

    // Recurse on our children if necessary.
    //
    // By default, our children are enumerated if we are not CLIPCHILDREN.
    // Don't bother with children if we're minimized.
    //
    if (hwnd->hwndChild != NULL &&
	    !TestWF(hwnd, WFMINIMIZED) &&
	    !(flags & RDW_NOCHILDREN) &&
	    ((flags & RDW_ALLCHILDREN) || !TestWF(hwnd, WFCLIPCHILDREN)) )
    {
	RECT rcChildrenShare;
	register HWND hwndChild;

        // If we're invalidating, make sure our children frame and erase
        // themselves in addition to invalidating.
        //
        if (flags & RDW_INVALIDATE)
            flagsChildren |= (RDW_ERASE | RDW_FRAME);

	// Our children are clipped to our client rect, so reflect
	// that in the rectangle we give them.
        //
        // BACKWARD COMPATIBILITY HACK
        // Make sure to enumerate our children for 3.0 apps with hrgn == 1.
        // See above for more info...
	//
        if (IntersectRect(&rcChildrenShare, &rcOurShare, &hwnd->rcClient)
                || (!TestWF(hwnd, WFWIN31COMPAT) && hrgn == (HRGN)1)
           )
	{
	    for (hwndChild = hwnd->hwndChild; hwndChild != NULL; hwndChild = hwndChild->hwndNext)
	    {
                if (!TestWF(hwndChild, WFVISIBLE))
                    continue;

                if (!InternalInvalidate2(hwndChild, hrgn, hrgnSubtract,
                        &rcChildrenShare, flagsChildren))
                {
                    // The children swallowed the update region:
                    // If there are no internal paint related things
                    // to do then we can just return with FALSE
                    //
                    if (!(flags & (RDW_INTERNALPAINT | RDW_NOINTERNALPAINT)))
                        return FALSE;

                    // We have to enumerate the rest of the children because
                    // one of the RDW_NO/INTERNALPAINT bits is set.  Since there is
                    // no longer any update region to worry about,
                    // strip out the update region bits from the parent
                    // and child fiags.  Also, tell the children not to
                    // bother subtracting themselves from the region.
                    //
                    flags &= ~(RDW_INVALIDATE | RDW_ERASE | RDW_FRAME |
                            RDW_VALIDATE | RDW_NOERASE | RDW_NOFRAME);

                    flagsChildren &= ~(RDW_INVALIDATE | RDW_ERASE | RDW_FRAME |
                            RDW_VALIDATE | RDW_NOERASE | RDW_NOFRAME |
                            RDW_SUBTRACTSELF);
		}
	    }
	}
    }

    // Go diddle the update region  (AFTER our clipped children have
    // done their thing to hrgnSubtract)
    //
    if (TestWF(hwnd, WFCLIPCHILDREN))
	InternalInvalidate3(hwnd, hrgn, flags);

    // If we're invalidating and we're supposed to,
    // try to subtract off our window area from the region.
    //
    // This way our parent and our siblings below us will not
    // get any update region for areas that don't need one.
    //
    if (flags & RDW_SUBTRACTSELF)
    {
        // Subtract our visible region from the update rgn only if:
	// a) we're not a transparent window
	// b) we are clipsiblings
        // c) we're validating OR our parent is clipchildren.
	//
        // The check for validation is a backward-compatibility hack: this
        // is what 3.0 did, so this is what we do here.
        //
        // BACKWARD COMPATIBILITY HACK
        //
        // In 3.0, we subtracted this window from the update rgn if it
        // was clipsiblings, even if the parent was not clipchildren.
        // This causes a compatibility problem for Lotus Notes 3.1: it
        // has a combobox dropdown in a dialog that is a WS_CLIPSIBLING
        // sibling of the other dialog controls, which are not WS_CLIPSIBLINGs.
        // The dialog is not WS_CLIPCHILDREN.  What happens is that a listbox
        // underneath the dropdown also gets a paint msg (since we didn't
        // do this subtraction), and, since it's not CLIPSIBLINGS, it obliterates
        // the dropdown.
        //
        // This is a very obscure difference, and it's too late in the
        // project to make this change now, so we're leaving the code as is
        // and using a compatibility hack to enable the 3.0-compatible behavior.
        // It's quite likely that this code works the way it does for other
        // compatibility reasons.  Sigh (neilk).
        //
	if (	!TestWF(hwnd, WEFTRANSPARENT) &&
		TestWF(hwnd, WFCLIPSIBLINGS) &&
                ((flags & RDW_VALIDATE) ||
                  (hwnd->hwndParent != NULL &&
                    (TestWF(hwnd->hwndParent, WFCLIPCHILDREN) ||
                    (GetAppCompatFlags(LpqFromHq(hwnd->hq)->hTask) & GACF_SUBTRACTCLIPSIBS))
                  )
                )
           )

	{
	    // Intersect with our visible area.
	    //
	    // Don't worry about errors: an error will result in more, not less
	    // area being invalidated, which is okay.
	    //
	    SetRectRgn(hrgnInv2, rcOurShare.left, rcOurShare.top,
		    rcOurShare.right, rcOurShare.bottom);
#ifdef RGNWINDOWS
#ifdef LATER
// Move initialization of hrgnInv3 to USER initialization code
#endif
	    {
		static HRGN hrgnInv3 = NULL;

		if (hrgnInv3 == NULL)
                {
		    hrgnInv3 = CreateRectRgn(0, 0, 0, 0);
                    SetObjectOwner(hrgnInv3, hInstanceWin);
                    MakeObjectPrivate(hrgnInv3, TRUE);
                }

		CalcWindowRgn(hwnd, hrgnInv3, FALSE);
		IntersectRgn(hrgnInv2, hrgnInv3, hrgnInv3);
	    }
#endif
	    if (SubtractRgn(hrgnSubtract, hrgnSubtract, hrgnInv2) == NULLREGION)
		return FALSE;
	}
    }
    return TRUE;
}

#ifdef DEBUG
BOOL fAnimateInvalid = FALSE;
#endif

void InternalInvalidate3(HWND hwnd, HRGN hrgn, WORD flags)
{
    BOOL fNeededPaint;

    fNeededPaint = FALSE;
    if (NEEDSPAINT(hwnd))
	fNeededPaint = TRUE;

#ifdef DEBUG
    if (fAnimateInvalid)
    {
        HDC hdc = GetScreenDC();
        int i;

        for (i = 0; i < 2; i++)
        {
            if (hrgn == (HRGN)1)
            {
                InvertRect(hdc, TestWF(hwnd, WFSENDNCPAINT) ? &hwnd->rcWindow : &hwnd->rcClient);
            }
            else if (hrgn > (HRGN)1)
            {
                InvertRgn(hdc, hrgn);
            }
        }
        InternalReleaseDC(hdc);
    }
#endif

    if (flags & (RDW_INVALIDATE | RDW_INTERNALPAINT | RDW_ERASE | RDW_FRAME))
    {
	if (flags & RDW_INTERNALPAINT)
	    SetWF(hwnd, WFINTERNALPAINT);

	if (flags & RDW_INVALIDATE)
	{
	    // Make sure that the NONCPAINT bit is cleared
	    // to ensure that the caption will redraw when we update.
	    //
	    ClrWF(hwnd, WFNONCPAINT);

	    // If another app is invalidating this window, then set
	    // the UPDATEDIRTY flag.
	    //
	    // Solves critical section where thread A draws, then validates,
	    // but thread B goes and invalidates before A validates.
	    // See comments later in RDW_VALIDATE code.
	    //
	    if (hwnd->hq != HqCurrent())
		SetWF(hwnd, WFUPDATEDIRTY);

            // BACKWARD COMPATIBILITY HACK
            //
            // In 3.0, InvalidateRect(hwnd, NULL, FALSE) would always
            // clear the WFSENDERASEBKGND flag, even if it was previously
            // set from an InvalidateRect(hwnd, NULL, TRUE).  This is bogus,
            // because it can cause you to "lose" WM_ERASEBKGND messages, but
            // AttachMate Extra (and maybe other apps) depend on this behavior.
            //
            if ((hrgn == (HRGN)1) && !TestWF(hwnd, WFWIN31COMPAT))
            {
#ifdef DEBUG
                if (!(flags & RDW_ERASE) && TestWF(hwnd, WFSENDERASEBKGND))
                    DebugErr(DBF_WARNING, "Invalidation with fErase==FALSE prevents WM_ERASEBKGND");
#endif
                ClrWF(hwnd, WFSENDERASEBKGND);
            }

	    if (flags & RDW_ERASE)
		SetWF(hwnd, WFSENDERASEBKGND);

	    if (flags & RDW_FRAME)
		SetWF(hwnd, WFSENDNCPAINT);

	    // If window is already completely invalidated,
	    // no need to do any further invalidation.
	    //
	    if (hwnd->hrgnUpdate != (HRGN)1)
	    {
		if (hrgn == (HRGN)1)
		{
InvalidateAll:
		    if (hwnd->hrgnUpdate > (HRGN)1)
                      {
                        MakeObjectPrivate((HANDLE)hwnd->hrgnUpdate, FALSE);
			DeleteObject((HANDLE)hwnd->hrgnUpdate);
                      }

		    hwnd->hrgnUpdate = (HRGN)1;
		}
		else
		{
		    if (hwnd->hrgnUpdate == NULL)
		    {
			if (!(hwnd->hrgnUpdate = CreateRectRgn(0, 0, 0, 0)))
			    goto InvalidateAll;

			if (CopyRgn(hwnd->hrgnUpdate, hrgn) == ERROR)
			    goto InvalidateAll;
		    }
		    else    // hwnd->hrgnUpdate is a region
		    {
			if (UnionRgn(hwnd->hrgnUpdate,
				hwnd->hrgnUpdate, hrgn) == ERROR)
			{
			    goto InvalidateAll;
			}
		    }
                    SetObjectOwner(hwnd->hrgnUpdate, hInstanceWin);
                    MakeObjectPrivate(hwnd->hrgnUpdate, TRUE);
		}
	    }
	}
	if (!fNeededPaint && NEEDSPAINT(hwnd))
	    IncPaintCount(hwnd);
    }
    else if (flags & (RDW_VALIDATE | RDW_NOINTERNALPAINT | RDW_NOERASE | RDW_NOFRAME))
    {
	// Validation:
	//
	// If we're being called by the app (RDW_REDRAWWINDOW), then
	// we want to ignore this call if some other app has performed
	// an invalidation since the last time we looked at the update region.
	//
	// Sometimes applications draw stuff, then validate what they drew.
	// If another app invalidated some area during the drawing operation,
	// then it will need another paint message.
	//
	// This wouldn't be necessary if people validated BEFORE they drew.
	//
	if (!(flags & RDW_REDRAWWINDOW) || !TestWF(hwnd, WFUPDATEDIRTY))
	{
	    if (flags & RDW_NOINTERNALPAINT)
		ClrWF(hwnd, WFINTERNALPAINT);

	    if (flags & RDW_VALIDATE)
	    {
		if (flags & RDW_NOERASE)
		    ClrWF(hwnd, WFSENDERASEBKGND);

		if (flags & RDW_NOFRAME)
                {
		    ClrWF(hwnd, WFSENDNCPAINT);
                    ClrWF(hwnd, WFPIXIEHACK);
                }

		if (hwnd->hrgnUpdate != NULL)
		{
		    // If WFSENDNCPAINT is set, then all or part of the
		    // window border still needs to be drawn.  This means
		    // that we must subtract off the client rectangle only.
		    // Convert (HRGN)1 to the client region.
		    //
		    if (TestWF(hwnd, WFSENDNCPAINT) && hrgn == (HRGN)1)
		    {
			hrgn = hrgnInv2;
			CalcWindowRgn(hwnd, hrgn, TRUE);
		    }

		    if (hrgn == (HRGN)1)
		    {
ValidateAll:
			// We're invalidating the entire window.  Just
			// blow away the update region.
			//
			if (hwnd->hrgnUpdate > (HRGN)1)
                          {
                            MakeObjectPrivate((HANDLE)hwnd->hrgnUpdate, FALSE);
			    DeleteObject((HANDLE)hwnd->hrgnUpdate);
                          }

			hwnd->hrgnUpdate = (HRGN)NULL;

			// No need to erase the background or send NCPAINT msgs...
			//
			ClrWF(hwnd, WFSENDERASEBKGND);
		    }
		    else
		    {
			// Subtracting some region from hwnd->hrgnUpdate.
			// Be sure hwnd->hrgnUpdate is a real region.
			//
			if (hwnd->hrgnUpdate == (HRGN)1)
			{
			    // If the WFSENDNCPAINT bit is set,
			    // the update region must include the entire window
			    // area.  Otherwise it includes only the client.
			    //
			    hwnd->hrgnUpdate = CreateRectRgn(0, 0, 0, 0);

			    // If the creation failed, punt by
			    // invalidating the entire window.
			    //
			    if (hwnd->hrgnUpdate == NULL)
				goto InvalidateAll;

                            SetObjectOwner(hwnd->hrgnUpdate, hInstanceWin);
                            MakeObjectPrivate(hwnd->hrgnUpdate, TRUE);

			    if (CalcWindowRgn(hwnd, hwnd->hrgnUpdate,
				    !(TestWF(hwnd, WFSENDNCPAINT))) == ERROR)
				goto InvalidateAll;
			}

			// Subtract off the region.  If we get an error,
			// punt by invalidating everything.  If the
			// region becomes empty, then validate everything.
			//
			switch (SubtractRgn(hwnd->hrgnUpdate, hwnd->hrgnUpdate, hrgn))
			{
			case ERROR:
			    goto InvalidateAll;

			case NULLREGION:
			    goto ValidateAll;
			}

		    }
		}
	    }
	    if (fNeededPaint && !NEEDSPAINT(hwnd))
		DecPaintCount(hwnd);
	}
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  UpdateWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#pragma optimize("gle", off) // Suppress warnings associated with use of _asm...

void API IUpdateWindow(HWND hwnd)
{
    InternalUpdateWindow(hwnd, UW_ENUMCHILDREN);

    /* Spag screwed up and depended on a non-zero return value in their mouse
     * 8.0 control panel.  We'll fix this 'cause we're nice guys even though
     * they didn't send over any cookies...
     */
    _asm { mov ax,0cdefh }
}

#pragma optimize("", on)

void InternalUpdateWindow(HWND hwnd, WORD flags)
{
    // If the passed-in window is transparent and a sibling below
    // needs repainting, don't do anything.
    //
    if (TestWF(hwnd, WEFTRANSPARENT))
    {
	HWND hwndT = hwnd;

	while ((hwndT = hwndT->hwndNext) != NULL)
	{
	    if (NEEDSPAINT(hwndT))
		return;
	}
    }

    // Enumerate hwnd and all its children, sending WM_PAINTs as needed.
    //
    UpdateWindow2(hwnd, flags);
}

void UpdateWindow2(register HWND hwnd, WORD flags)
{
    if (NEEDSPAINT(hwnd))
    {
	// Punch a hole in our parent's update region, if we have one.
	//
	if (hwnd->hrgnUpdate)
	    ValidateParents(hwnd);

	// Now that we're sending the message, clear the
	// internal paint bit if it was previously set.
	//
	if (TestWF(hwnd, WFINTERNALPAINT))
	{
	    ClrWF(hwnd, WFINTERNALPAINT);

	    // If there is no update region, then no further paint messages
	    // are pending, so we must dec the paint count.
	    //
	    if (hwnd->hrgnUpdate == NULL)
		DecPaintCount(hwnd);
	}

	// Set a flag indicating that a paint message was not processed
	// (but should be).
	//
	SetWF(hwnd, WFPAINTNOTPROCESSED);

        // Clear this bit, for apps (like MicroLink) that don't call
        // BeginPaint or GetUpdateRect/Rgn (but DO call ValidateRect)
        // when handling their WM_PAINT message.
        //
        ClrWF(hwnd, WFUPDATEDIRTY);

        // BACKWARD COMPATIBILITY HACK
        //
        // Win 3.0 always sent WM_PAINTICON with wParam == TRUE for no good
        // reason, and Lotus Notes has come to depend on this.
        //
	if (TestWF(hwnd, WFMINIMIZED) && ((int)((PCLS)(hwnd->pcls)->hIcon)))
            SendMessage(hwnd, WM_PAINTICON, (WPARAM)TRUE, 0L);
	else
	    SendMessage(hwnd, WM_PAINT, 0, 0L);

        // If this window vanished, we'd better stop!
        //
        if (!IsWindow(hwnd))
            return;

	// If the guy didn't call BeginPaint/EndPaint(), or GetUpdateRect/Rgn
	// with fErase == TRUE, then we have to clean up for him here.
	//
        if (TestWF(hwnd, WFPAINTNOTPROCESSED))
	{
            DebugErr(DBF_WARNING,
                "Missing BeginPaint() or GetUpdateRect/Rgn(fErase == TRUE) in WM_PAINT");
	    DoSyncPaint(hwnd, NULL, 0);
	}
    }

    /* For desktop window, do not force the top level window repaint at this
     * this point.  We are calling UpdateWindow() for the desktop before
     * size/move is sent for the top level windows.
     */
    // BUG: The comment above seems a bit random.  Is there really a problem?
    //	    If nothing else this has to remain this way because it is
    //	    how Win 3.0 worked (neilk)
    //
    if ((flags & UW_ENUMCHILDREN) && hwnd != hwndDesktop)
    {
	// Update any children...
	//
	for (hwnd = hwnd->hwndChild; hwnd != NULL; hwnd = hwnd->hwndNext)
	{
	    // If there is a transparent window that needs painting,
	    // ensure that no window below it needs to paint.
	    //
	    if (TestWF(hwnd, WEFTRANSPARENT) && NEEDSPAINT(hwnd))
	    {
		HWND hwndT = hwnd;
		while ((hwndT = hwndT->hwndNext) != NULL)
		{
		    if (NEEDSPAINT(hwndT))
			break;
		}
		if (hwndT)
		    continue;
	    }
	    UpdateWindow2(hwnd, flags);
	}
    }
}

// ValidateParents(hwnd, hrgn)
// HWND hwnd;
// HRGN hrgn;
//
// This routine validates hrgn from the update regions of the parent windows
// between hwnd and its first clip children parent.
//
// This routine is called when a window is being drawn in
// UpdateWindow() so that non-clip children parents
// of windows being redrawn won't draw on their valid children.
//
void ValidateParents(HWND hwnd)
{
    HWND hwndParent;
    RECT rcParents;
    RECT rc;
    BOOL fInit = FALSE;

    hwndParent = hwnd;
    while ((hwndParent = hwndParent->hwndParent) != NULL)
    {
        // Stop when we find a clipchildren parent
	//
	if (TestWF(hwndParent, WFCLIPCHILDREN))
            break;

	// Subtract the region from this parent's update region,
	// if it has one.
	//
	if (hwndParent->hrgnUpdate != NULL)
	{
	    if (!fInit)
	    {
		// Compute the region we intend to subtract
		// from our parent's update regions.  We delay this
		// initialization in case we don't need to do it at all.
		//
		fInit = TRUE;

		// We don't want to validate any part
		// of hwnd unless it is actually visible in the parent,
		// so we must do an IntersectWithParents() to find out.
		//
		rc = hwnd->rcWindow;
		if (!IntersectWithParents(hwnd, &rc))
		    break;

                SetRectRgn(hrgnInv1, rc.left, rc.top, rc.right, rc.bottom);
	    }

	    // Calculate the rcParents parameter to
	    // pass up to InternalInvalidate2.
	    //
	    rcParents = hwndParent->rcWindow;
	    if (!IntersectWithParents(hwndParent, &rcParents))
		break;

	    InternalInvalidate2(hwndParent, hrgnInv1, hrgnInv1, &rcParents,
		    RDW_VALIDATE | RDW_NOCHILDREN);
	}
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ExcludeUpdateRgn() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* ENTRY:      hdc - DC to exclude from
 *	       hwnd - window handle
 *
 * EXIT:       GDI region type
 *
 * WARNINGS:
 *	       The DC is assumed to correspond to the client area of the window.
 *
 *	       The map mode of hdc MUST be text mode (0, 0 is top left corner,
 *	       one pixel per unit, ascending down and to right) or things won't
 *	       work.
 */

int API IExcludeUpdateRgn(HDC hdc, HWND hwnd)
{
    HRGN hrgn;

    if (hwnd->hrgnUpdate == NULL)
    {
	RECT rc;

	return GetClipBox(hdc, &rc);
    }
    else if (hwnd->hrgnUpdate == (HRGN)1)
    {
	return IntersectClipRect(hdc, 0, 0, 0, 0);
    }
    else
    {
	DWORD org;

	// If no clip rgn exists, then subtract
	// from a device-sized clip rgn.
	// (GetClipRgn returns clip rgn in screen coordinates)
	//
	if ((hrgn = GetClipRgn(hdc)) == NULL)
	    SetRectRgn(hrgn = hrgnInv1, 0, 0, cxScreen, cyScreen);

	SubtractRgn(hrgnInv1, hrgn, hwnd->hrgnUpdate);

	// Map to device coords before select
	//
	org = GetDCOrg(hdc);
        OffsetRgn(hrgnInv1, -(int)LOWORD(org), -(int)HIWORD(org));

	return SelectClipRgn(hdc, hrgnInv1);
    }
}

// Returns the bounding rectangle of the update region, or an empty rectangle
// if there is no update region.  Rectangle is in client-relative coordinates.
//
// Returns TRUE if the update region is non-empty, FALSE if there is no
// update region.
//
// lprc may be NULL to query whether or not an update region exists at all
// or not.
//
BOOL API IGetUpdateRect(register HWND hwnd, LPRECT lprc, BOOL fErase)
{
    RECT rc;

    if (fErase)
	DoSyncPaint(hwnd, NULL, 0);

    // The app is looking at the update region: okay to allow window validation
    //
    ClrWF(hwnd, WFUPDATEDIRTY);

    if (hwnd->hrgnUpdate == NULL)
    {
	if (SELECTOROF(lprc))
	    SetRectEmpty(lprc);
	return FALSE;
    }
    else
    {
	// We must handle the case where a window has an update region,
	// but it is completely obscured by its parents.  In this case, we must
	// validate the window and all its children, and return FALSE.
	//
	// An OffsetChildren() call resulting from SetWindowPos() or
	// ScrollWindowEx() will cause this to happen.	Update regions are
	// just offset without checking their new positions to see if they
	// are obscured by the parent(s).  This is too painful to check in
	// those cases, so we instead handle it here.
	//
	// BeginPaint() handles this case correctly by returning an empty
	// rectangle, so nothing special need be done there.
	//
	if (hwnd->hrgnUpdate == (HRGN)1)
	{
	    rc = hwnd->rcClient;
	}
	else
	{
	    switch (GetRgnBox(hwnd->hrgnUpdate, &rc))
	    {
	    case ERROR:
	    case NULLREGION:
		SetRectEmpty(&rc);
		break;

	    case SIMPLEREGION:
	    case COMPLEXREGION:
		break;
	    }
	    IntersectRect(&rc, &rc, &hwnd->rcClient);
	}

	if (IntersectWithParents(hwnd, &rc))
        {
	    OffsetRect(&rc, -hwnd->rcClient.left, -hwnd->rcClient.top);

            // If the window is CS_OWNDC, then we must map the returned
            // rectangle with DPtoLP, to ensure that the rectangle is
            // in the same coordinate system as the rectangle returned
            // by BeginPaint().
            //
            // BUT ONLY IF hwnd->hrgnUpdate != 1!!!! For true compatibility
            // with 3.0.

            if (TestCF(hwnd, CFOWNDC) &&
                (TestWF(hwnd, WFWIN31COMPAT) || hwnd->hrgnUpdate != (HRGN)1))
            {
                DCE* pdce;

                // Look up this window's DC in the cache, and use it to
                // map the returned rectangle.
                //
                for (pdce = pdceFirst; pdce; pdce = pdce->pdceNext)
                {
                    if (pdce->hwndOrg == hwnd && !(pdce->flags & DCX_CACHE))
                    {
                        DPtoLP(pdce->hdc, (POINT FAR*)&rc, 2);
                        break;
                    }
                }
            }
        }
        else
        {
            SetRectEmpty(&rc);
        }
    }

    if (SELECTOROF(lprc))
	*lprc = rc;

    return (TRUE);
}

int API IGetUpdateRgn(register HWND hwnd, HRGN hrgn, BOOL fErase)
{
    RECT rc;
    int code;

    if (fErase)
	DoSyncPaint(hwnd, NULL, 0);

    // The application is looking at the update region: okay to allow validation
    //
    ClrWF(hwnd, WFUPDATEDIRTY);

    if (hwnd->hrgnUpdate == NULL)
    {
ReturnEmpty:
	code = NULLREGION;
	SetRectRgn(hrgn, 0, 0, 0, 0);
    }
    else
    {
	BOOL fNotEmpty;

	rc = hwnd->rcClient;
	fNotEmpty = IntersectWithParents(hwnd, &rc);

	if (hwnd->hrgnUpdate == (HRGN)1)
	{
	    if (!fNotEmpty)
		goto ReturnEmpty;

	    code = SIMPLEREGION;

            OffsetRect(&rc, -hwnd->rcClient.left, -hwnd->rcClient.top);

            SetRectRgn(hrgn, rc.left, rc.top, rc.right, rc.bottom);
	}
	else
	{
            // Since the update region may be larger than the currently
            // visible part of the window rectangle, intersect the update
            // region with it.
            //
	    SetRectRgn(hrgnInv2, rc.left, rc.top, rc.right, rc.bottom);
	    code = IntersectRgn(hrgn, hrgnInv2, hwnd->hrgnUpdate);

	    switch (code)
	    {
	    case NULLREGION:
	    case ERROR:
		goto ReturnEmpty;
	    default:
		OffsetRgn(hrgn, -hwnd->rcClient.left, -hwnd->rcClient.top);
		break;
	    }
	}
    }

    return(code);
}

// This routine is similar to RectInRegion, except that it also determines
// whether or not *lprc is completely within hrgn or not.
//
// RIR_OUTSIDE	    - no intersection
// RIR_INTERSECT    - *lprc intersects hrgn, but not completely inside
// RIR_INSIDE	    - *lprc is completely within hrgn.
//
#ifdef LATER
// It would be MUCH faster to put this functionality into GDI's RectInRegion
// call (a la PM's RectInRegion)
//
#endif

WORD FAR SmartRectInRegion(HRGN hrgn, LPRECT lprc)
{
    RECT rc;

    if (!RectInRegion(hrgn, lprc))
	return RIR_OUTSIDE;

    // Algorithm: if the intersection of hrgn and *lprc is the
    // same as *lprc, then *lprc is completely within hrgn.
    //
    // If the region is a rectangular one, then do it the easy way.
    //
    if (GetRgnBox(hrgn, &rc) == SIMPLEREGION)
    {
	if (!IntersectRect(&rc, &rc, lprc))
	    return RIR_OUTSIDE;

	if (EqualRect(lprc, &rc))
	    return RIR_INSIDE;
    }
    else
    {
	SetRectRgn(hrgnInv2, lprc->left, lprc->top, lprc->right, lprc->bottom);
	switch (IntersectRgn(hrgnInv2, hrgnInv2, hrgn))
	{
	case SIMPLEREGION:
	    GetRgnBox(hrgnInv2, &rc);
	    if (EqualRect(lprc, &rc))
		return RIR_INSIDE;
	    break;

#define RECTINREGION_BUG
#ifdef RECTINREGION_BUG
	// NOTE: RectInRegion has a BUG, where it sometimes returns TRUE
	// even if the rectangles of a region touch only on the edges
	// with no overlap.  This will result in an empty region after
	// the combination above.
	//
	case NULLREGION:
	    return RIR_OUTSIDE;
	    break;
#endif

	default:
	    break;
	}
    }
    return RIR_INTERSECT;
}
