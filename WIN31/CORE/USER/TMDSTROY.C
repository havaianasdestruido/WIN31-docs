/****************************************************************************/
/*									    */
/*  TMDSTROY.C -							    */
/*									    */
/*	Task Destruction Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "menu.h"
#include "dlgmgr.h"
#include "dtbitmap.h"

HMODULE GetProcModule(FARPROC lpfn);
FARPROC FAR PASCAL FileCDR(FARPROC);

VOID AppExit(HTASK hTask, HINSTANCE hInstance, HQ hq, BOOL fAbnormal);
VOID ModuleUnload(HMODULE hModule, BOOL fExe, BOOL fAbnormal);
VOID PurgeClass(HMODULE hModule);
VOID DeactivateQueue(HQ hqDying);
VOID PatchQueueModuleWindows(HWND hwnd, HQ hqDying, HMODULE hModuleDying);
VOID DestroyClassWindows(HWND hwndParent, PCLS wndClass);
VOID DestroyQueueWindows(HWND hwndParent, HQ hqDying);
VOID _loadds DestroyQueueMenus(HQ hqDying);


/*--------------------------------------------------------------------------*/
/*									    */
/*  SignalProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#define SG_EXIT     0x0020
#define SG_LOAD_DLL 0x0040
#define SG_EXIT_DLL 0x0080
#define SG_GP_FAULT 0x0666

// Called by kernel at interesting times pertaining to tasks and modules.
//
BOOL CALLBACK SignalProc(HTASK hTask, WORD message, WPARAM wParam, LPARAM lParam)
{
    HMODULE hModule;

    switch (message)
    {
    case SG_EXIT:
    case SG_GP_FAULT:
	//
	// LOWORD(lParam) == hq
	// HIWORD(lParam) == hInstance
	//

	// If no queue, either we never got started or we have already
	// been called.  Just get out.
	//
	if ((HQ)LOWORD(lParam) == NULL)
	    break;

        DebugErr(DBF_TRACE, "Beginning app termination cleanup...");
	AppExit(hTask, (HINSTANCE)HIWORD(lParam), (HQ)LOWORD(lParam),
		(message == SG_GP_FAULT));
        DebugErr(DBF_TRACE, "End of app termination cleanup");
	break;

    case SG_LOAD_DLL:
	//
	// hTask = hModule of DLL
	// wParam = unused
	// lParam = unused
	//
	// DLL is being loaded by the kernel.
	//
	// Set resource handlers.  Note that for version 3.0 and above
	// we use different ones...
	//
	hModule = (HMODULE)hTask;
	if (Is300Compat(hModule))
	{
	    SetResourceHandler(hModule, RT_CURSOR,
		       LoadDIBCursorHandler);
	    SetResourceHandler(hModule, RT_ICON,
		       LoadDIBIconHandler);
	}
	else
	{
	    SetResourceHandler(hModule, RT_CURSOR,
		       LoadCursorIconHandler);
	    SetResourceHandler(hModule, RT_ICON,
		       LoadCursorIconHandler);
	}
	break;

    case SG_EXIT_DLL:
	//
	// hTask = Module handle of the DLL
	// wParam = Unused
	// lParam = Unused;
	//
	// A DLL is being unloaded by the kernel. */
	//
	ModuleUnload((HMODULE)hTask, FALSE, FALSE);
	break;
    }
    return(FALSE);
}



BOOL _fastcall AlsoDeleteClassBrush(PCLS pclsCheck)
/* We are deleting window class so walk through all the other classes and only
 * delete the brush if not in use by any of those.
 */
{
  PCLS pcls;
  HBRUSH  hbrCheck;
  BOOL ret = TRUE;

  hbrCheck = pclsCheck->hbrBackground;

  for (pcls = pclsList; pcls != NULL; pcls = pcls->pclsNext)
    {
      if (pcls != pclsCheck && pcls->hbrBackground == hbrCheck)
        {
          ret = FALSE;
          break;
        }
    }
  return(ret);
}



VOID FAR  PASCAL  DeleteClassBrush(PCLS  pcls)
/* This function is also called when SetClassWord is called by an app to
 * change the HBRBACKGROUND brush in a class. This will ensure that the
 * already existing brush is not a stock object, is indeed a brush and 
 * not used by any other class already and then delete it.
 * NOTE: It is called from another segment and hence FAR.
 */
{
  /* Don't attempt to delete if it is one of the  COLOR_* values */
  if (pcls->hbrBackground >= (HBRUSH)(COLOR_ENDCOLORS + 1))
    {
      /* Make sure what we attempt to delete is indeed a brush; Otherwise,
       * AlsoDeleteClassBrush will mislead us
       */
      if (IsGDIObject(pcls->hbrBackground) == GDIOBJ_BRUSH)
        {
	  /* Walk down all the classes and make sure no one else uses it */
          if (AlsoDeleteClassBrush(pcls))
            {
              MakeObjectPrivate(pcls->hbrBackground, FALSE);
              DeleteObject(pcls->hbrBackground);
            }
        }
      else
        {
          DebugErr(DBF_WARNING, "Windows will delete class brushes");
        }
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DelWinClass()							    */
/*									    */
/*   This routine is called in WMCLASS.C also. So, it is made a FAR routine */
/*									    */
/*--------------------------------------------------------------------------*/

VOID FAR DelWinClass(CLS** ppcls)
{
    CLS* pcls;

    pcls = *ppcls;
    if (pcls->pdce != NULL)
	DestroyCacheDC(((DCE*)pcls->pdce)->hdc);

    DeleteAtom((WORD)pcls->atomClassName);

    /* delete the hbrBackground brush is not used by anybody else */
    DeleteClassBrush(pcls);

    // If lpszMenuName is not an integer resource name, free the name
    //
    if (SELECTOROF(pcls->lpszMenuName))
	LocalFree((HANDLE)OFFSETOF(pcls->lpszMenuName));

    // Unlink this class structure.
    //
    *ppcls = pcls->pclsNext;

    LocalFree((HANDLE)pcls);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  PurgeClass()    -							    */
/*									    */
/*--------------------------------------------------------------------------*/

VOID PurgeClass(HMODULE hModule)
{
    CLS* pcls;
    CLS** ppcls;

    ppcls = &pclsList;
    while ((pcls = *ppcls) != NULL)
    {
	if (pcls->hModule == hModule)
	{
	    /* Check if the Window Reference Count in CLS is zero */
	    if (pcls -> cWndReferenceCount != 0)
	    {
#ifdef DEBUG
		if (pcls->style & CS_GLOBALCLASS)
		{
                    DebugErr(DBF_ERROR,
                            "Global class freed with existent class windows!");
		}
		else
		{
                    DebugErr(DBF_ERROR,
                            "Window class freed with existent class windows!");
		}
#endif
                // Zap all the windows around that belong to this class.
                DestroyClassWindows(hwndDesktop, pcls);
	    }
	    DelWinClass(ppcls);
	}
	else
	{
	    ppcls = &pcls->pclsNext;
	}
    }
}

// Close down any comm ports we have open.
//
VOID CloseCommPorts(HTASK hTask)
{
    cinfo* pcinfo;
    extern cinfo rgcinfo[];
    int API CloseComm(int);

    for (pcinfo = rgcinfo; pcinfo != &rgcinfo[DEVMAX]; pcinfo++)
    {
	if (pcinfo->fOpen && pcinfo->hTask == hTask)
	    CloseComm(pcinfo - rgcinfo);
    }
}

// Application exit/cleanup code.
//
VOID AppExit(HTASK hTask, HINSTANCE hInstance, HQ hq, BOOL fAbnormal)
{
    DCE*    pdce;
    HMODULE hModule = GetInstanceModule(hInstance);
    FARPROC lpfn;

    // The kernel now theoretically allows reentrant app termination
    // (all on the same 4k stack) so it's no longer

    if (hqAppExit != NULL)
        DebugErr(DBF_WARNING, "Reentrant application termination");

    // Remember hq of app inside this exit code
    //
    hqAppExit = hq;

    // Be sure other tasks are allowed to run from now on.
    //
    if (fTaskIsLocked)
	LockMyTask(FALSE);

    // Close any open comm ports
    //
    CloseCommPorts(hTask);

    // Blow away any timers..
    //
    DestroyTimers(hq, NULL);

    // Release any DCs we have checked out
    //
    // NOTE: This must be done BEFORE we call PatchQueueModuleWindows,
    // because we want to be sure to release DCs for permanent
    // windows like hwndDesktop.  PatchQueueModuleWindows will change
    // the hq of those windows rather than destroy them, so we
    // wouldn't otherwise release any DCs for them.
    //
    for (pdce = pdceFirst; pdce != NULL; pdce = pdce->pdceNext)
    {
	// Skip invalid or entries that are already released.
	//
	if ((pdce->flags & DCX_INVALID) || !(pdce->flags & DCX_INUSE))
	    continue;

	if (pdce->hwndOrg->hInstance == hInstance)
	    InternalReleaseDC(pdce->hdc);
    }

    // Reply to all pending and incoming SendMessage() calls.
    //
    FlushSentMessages();

    // Free up any hooks installed by this queue
    //
    UnhookHooks(hq, TRUE);

    // Deactivate this app if it has the focus or is active.
    //
    // BACKWARD COMPATIBILITY HACK
    //
    // For 3.0 apps we only deactivate the app if it's terminating abnormally.
    // It turns out a number of install programs terminate without destroying
    // its windows, and activating the shell screws them up.
    //
    // For 3.1 apps, we always deactivate the app if it leaves active windows
    // around -- this way we avoid doing SendMessages() inside DestroyWindow()
    // and causing potentially unsafe rescheduling and reentrancy into this
    // exit code.  Reentering this exit code theoretically works now, but
    // it hasn't been extensively tested.
    //
    if (fAbnormal || Is310Compat(hInstance))
        DeactivateQueue(hq);

    // Destroy all this queue's windows.
    //
    PatchQueueModuleWindows(hwndDesktop, hq, NULL);
    DestroyQueueWindows(hwndDesktop, hq);

    DestroyQueueMenus(hq);

    // Disown or close the clipboard if needed
    //
    if (hqClipLock == hq)
    {
	/* Well then, empty it and close it.
	 */
	hwndClipOpen = NULL;

	/* Set the clipboard to be owned by the current task so that
	 * EmptyClipboard will be fooled into emptying it.
	 */
#ifdef LATER
	// this won't work for a GP fault.
	hqClipLock = HqCurrent();
#endif
	/* Set the global clipboard owner to be NULL so that no messages get
	 * sent to the clipboard owner since we are at a rather unstable time in
	 * the system...
	 */
	hwndClipOwner = NULL;
	EmptyClipboard();
	hqClipLock = NULL;
    }

    // If this .exe is going away, then "exit" the module.
    //
    ModuleUnload(hModule, TRUE, fAbnormal);

    // Clean up various globals
    fdragIcon = FALSE;

    // Check if file create/destroy notify proc is still valid and clean
    // if not in case WinFile faults or abnormally terminates...
    lpfn = (FARPROC)FileCDR((FARPROC)-1);
    if (lpfn && (GetProcModule(lpfn) == hModule))
	FileCDR(NULL);

    // Cancel menu mode
    //
    if (fMenu || pGlobalPopupMenu)
    {
        BOOL fExitMenus = FALSE;

	/* So that we don't send any messages to the app which gp faulted when
	 * bringing down its menus, set hwndNotify to be NULL. But if this is
	 * a normal app exit, only clean up the menus if it belongs to the
	 * task we are exiting.
	 */
	if (pGlobalPopupMenu &&
            (fAbnormal || !IsWindow(pGlobalPopupMenu->hwndNotify) || 
             pGlobalPopupMenu->hwndNotify->hq == hq))
          {
	    pGlobalPopupMenu->hwndNotify = NULL;
            fExitMenus = TRUE;
          }

        if (fAbnormal || fExitMenus)
          {
  	    EndMenu();

     	    if (pGlobalPopupMenu)
  	      {
	        FreePopupMenu(pGlobalPopupMenu);
	        pGlobalPopupMenu = NULL;
	      }
          }
    }


    if (fAbnormal)
    {
        // Reset the cursor clip rectangle
        //
	ClipCursor(NULL);
 
        // Blow away fMessageBox and fInt24 globals set in SysErrorBox.
        // If we faulted with these set, they can no longer apply. If they
        // did, the unlocktasks we did above would hose us, so this won't
        // hurt things much more...  This allows us to recover from
        // C-A-D on a syserrorbox much better.
        fMessageBox = fInt24 = FALSE;

        // Reenable hardware input if it was disabled when the app gp faulted
        EnableHardwareInput(TRUE);

        // Make sure the cursor is visible (or not visible, if no mouse)
        //
        iLevelCursor = 0;
        if (!(BOOL)rgwSysMet[SM_MOUSEPRESENT])
            iLevelCursor = -1;

        // Now set the cursor to the arrow.
        // We set hCurCursor to NULL to force drawing of the cursor.
        //
        hCurCursor = NULL;
        SetCursor(hCursNormal);

	if (hTaskGrayString == hTask)
	{
	    SelectObject(hdcGray, hbmGray);
	    SelectObject(hdcGray, hFontSys);
#if 0
	    SelectObject(hdcBits, resInfo.hbmBits);
	    SelectObject(hdcBits, hFontSys);
	    SelectObject(hdcMonoBits, resInfoMono.hbmBits);
#endif
	    hTaskGrayString = NULL;
	}
    }
    else
    {
	/* Only shrink the heap if there is more than 4K free.
	 */
	WORD cFree;

	if ((cFree = LocalCountFree()) > 4096)
	{
	    /* We are going to shrink the heap.  Leave at least 1K
	     * free so we don't start intermixing fixed and moveable.
	     */
	    WORD cHeap = LocalHeapSize() - (cFree - 1024);
	    LocalShrink(NULL, cHeap);
  	    LocalShrink(hMenuHeap, 0);
  	    LocalShrink(hMenuStringHeap, 0);
	}

	/* Set the flag to indicate that we need to shrink GDI's
	 * heap next time there are no WM_PAINT's outstanding.  We don't
	 * shrink it here because there are usually a bunch of locked
	 * regions plugging up the heap at this point that get freed by
	 * the impending WM_PAINTs.
	 */
	fShrinkGDI = TRUE;
    }	// !fAbnormal


    if (fPaletteDisplay)
    {
	HWND hwndPalette;

	/* If on a palette display, clean up app's palette. Only do the
	 * cleanup if the new active window has no palette and this app used
	 * the palette.  If the active window has a palette, then he has
	 * already realized his palette and we don't want to undo this.
	 */
	if ((!hwndActive || !TestWF(hwndActive, WFHASPALETTE)) &&
	    (LpqFromHq(hq))->flags & QF_PALETTEAPP)
	  {
	    /* Tell gdi to blow away any foreground palette */
	    RealizeDefaultPalette(hdcBits);

	    /* See if any window in the system has a palette and let it get
	     * first dibs at the foreground palette.
	     */
	    for (hwndPalette = hwndDesktop->hwndChild; 
		 hwndPalette && !TestWF(hwndPalette, WFHASPALETTE); 
		 hwndPalette = hwndPalette->hwndNext) 
		 ;

	    if (hwndPalette)
		PostMessage(hwndPalette, WM_QUERYNEWPALETTE, 0, 0L);

	    if (hpalWallpaper && (!hwndPalette || hwndPalette != hwndActive))
	      {
		RedrawWindow(hwndDesktop, NULL, NULL, RDW_INVALIDATE | RDW_NOCHILDREN | RDW_ERASE);
		for (hwndPalette = hwndDesktop->hwndChild; 
		     hwndPalette;
		     hwndPalette = hwndPalette->hwndNext) 
		 {
		    if (hwndPalette != hwndActive && TestWF(hwndPalette, WFMINIMIZED))
			RedrawWindow(hwndPalette, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_NOCHILDREN);
		 }
	      }         
	  }
    }

    // if the app has gp faulted/local reboot we need to reset hqCapture
    if (hqAppExit == hqCapture || hqAppExit == hqSysModal) {
	Capture(NULL, SCREEN_CAPTURE);
        hwndSysModal = NULL;
	hqSysModal = NULL;
    }

    // Finally, we can delete the queue. (Need to do this after calling shell
    // hook proc.)
    DeleteQueue();

    // Do GDI termination cleanup
    //
    GDITaskTermination(hTask);

    // Notify installable drivers this app is going away.
    InternalBroadcastDriverMessage(NULL, DRV_EXITAPPLICATION,
                                   (fAbnormal ? DRVEA_ABNORMALEXIT : DRVEA_NORMALEXIT), 
                                   0L, 
                                   IBDM_FIRSTINSTANCEONLY);

    hqAppExit = NULL;
}

VOID DeactivateQueue(HQ hqDying)
{
    // If we are about to destroy the active window, tell
    // the shell to activate itself.
    //
    if ((hwndActive && hwndActive->hq == hqDying)
            || (hwndFocus && hwndFocus->hq == hqDying))
    {
        hwndActive = NULL;
        hqActive   = NULL;
        hwndFocus  = NULL;

        // Call the Shell to ask it to activate its main window.
        // This will be accomplished with a PostMessage() to itself,
        // so the actual activation will take place later.
        //
        CallHook(HSHELL_ACTIVATESHELLWINDOW, 0, 0L, WH_SHELL);
    }
}

// Go through all the windows owned by the dying queue and do the following:
//
// 1. Restore Standard window classes have their window procs restored
//    to their original value, in case they were subclassed.
//
// 2. App window classes have their window procs set to DefWindowProc
//    so that we don't execute any app code.
//
// Array of original window proc addresses,
// indexed by ICLS_* value.
//
static WNDPROC CODESEG rgpfnwp[] =
{
    ButtonWndProc,	    // ICLS_BUTTON
    DefWindowProc,	    // ICLS_EDIT:    SPECIAL CASE!
    StaticWndProc,	    // ICLS_STATIC
    LBoxCtlWndProc,	    // ICLS_LISTBOX
    (WNDPROC)SBWndProc,     // ICLS_SCROLLBAR
    ComboBoxCtlWndProc,     // ICLS_COMBOBOX
    DesktopWndProc,	    // ICLS_DESKTOP
    DefDlgProc, 	    // ICLS_DIALOG
    MenuWindowProc,	    // ICLS_MENU
    SwitchWndProc,	    // ICLS_SWITCH
    TitleWndProc,	    // ICLS_ICONTITLE
    MDIClientWndProc,	    // ICLS_MDICLIENT
    LBoxCtlWndProc	    // ICLS_COMBOLISTBOX
};

VOID PatchQueueModuleWindows(HWND hwnd, HQ hqDying, HMODULE hModuleDying)
{
    BOOL fPatch = FALSE;

    // If we're patching by queue, and the window's queue matches the
    // one going away, OR, if we're patching by module, and the window proc's
    // module matches the module going away, then we need to do some patching.
    //
    fPatch = (hqDying && hwnd->hq == hqDying);
    if (!fPatch)
      {
        // If we're patching by module, and we have a 2.x app, don't try to
        // get the module handle of the app's window proc. This is so we 
        // avoid loading the potentially discarded code segment which causes 
        // WinWord I to crash if their segment loader has to load when in 
        // the context of another task.

        if (LOWORD(GetExpWinVer(hwnd->hInstance)) >= 0x300 &&
            GetProcModule((FARPROC)hwnd->lpfnWndProc) == hModuleDying)
            fPatch = TRUE;
      }

    if (fPatch)
    {
        // If the window is a permanent window, just change it's hq
        // rather than deleting it.  We only do this if we're patching by queue.
        //
        if (hqDying && (hwnd == hwndDesktop || hwnd == hwndSwitch || hwnd == hwndRealPopup))
        {
            if (NEEDSPAINT(hwnd))
                DecPaintCount(hwnd);

            if (hwnd->hq != hqList)
                hwnd->hq = hqList;
            else
                hwnd->hq = LpqFromHq(hqList)->hqNext;

            if (NEEDSPAINT(hwnd))
                IncPaintCount(hwnd);
        }
        else
        {
            int i;
            ATOM atom;

            if (hModuleDying)
                DebugErr(DBF_ERROR, "Module unloaded with windows still subclassed");

            // See if the window's class atom matches any of the system ones.
            // If so, jam in the original window proc.      Otherwise, use DefWindowProc
            //
            atom = hwnd->pcls->atomClassName;
            for (i = ICLS_MAX; i >= 0; i--)
            {
                if (atom == atomSysClass[i])
                {
                    hwnd->lpfnWndProc = rgpfnwp[i];

                    if (i == ICLS_DIALOG)
                    {
                        // If this is a dialog box window, we gotta zero out
                        // the callback procedure so that nothing is sent to
                        // the app during cleanup.
                        //
                        ((PDLG)hwnd)->lpfnDlg = NULL;
                    }
                    break;
                }
            }
            if (i == -1)
                    hwnd->lpfnWndProc = DefWindowProc;
        }
    }

    // NOTE: We use recursive descent to enumerate the windows,
    // rather than EnumWindows() because we want to avoid any
    // out-of-memory failures that might occur in EnumWindows().
    // This is safe because we don't yield during the enumeration.
    //
    for (hwnd = hwnd->hwndChild; hwnd; hwnd = hwnd->hwndNext)
        PatchQueueModuleWindows(hwnd, hqDying, hModuleDying);
}

// Walk the window tree from hwndParent looking for windows
// of class wndClass.  If one is found, destroy it.
//
VOID DestroyClassWindows(HWND hwndParent, PCLS wndClass)
{
    HWND hwnd;


    // We don't want to call BuildWindowList, so we use
    // a fancy form of recursive descent.  Any time we
    // actually free a window, we restart the window enumeration
    // from the first of the parent's children, just in case.
    //
    while (TRUE)
    {
	for (hwnd = hwndParent->hwndChild; hwnd; hwnd = hwnd->hwndNext)
	{
            // If this window belongs to this class then destroy it
            // if it was created by this message queue.  Break out
	    // of the loop so we restart enumeration from the beginning.
	    //
	    if (hwnd->pcls == wndClass && HqCurrent() == hwnd->hq)
		break;

	    // Otherwise, recurse downward to look for any
	    // children that might be of this class.
	    //
	    DestroyClassWindows(hwnd, wndClass);
	}

	if (hwnd == NULL)
	    break;

#ifdef DEBUG
        DebugOutput(DBF_WARNING, "USER: Window not destroyed: %04x", hwnd);
#endif
	DestroyWindow(hwnd);
    }
}

// Walk the window tree from hwndParent looking for windows
// owned by hqDying.  If one is found, destroy the window.
//
VOID DestroyQueueWindows(HWND hwndParent, HQ hqDying)
{
    HWND hwnd;


    // We don't want to call BuildWindowList, so we use
    // a fancy form of recursive descent.  Any time we
    // actually free a window, we restart the window enumeration
    // from the first of the parent's children, just in case.
    //
    while (TRUE)
    {
	for (hwnd = hwndParent->hwndChild; hwnd; hwnd = hwnd->hwndNext)
	{
	    // If this window is owned by hqDying then destroy it,
	    // and break out of the loop so we restart enumeration from
	    // the beginning.
	    //
	    if (hwnd->hq == hqDying)
		break;

	    // Otherwise, recurse downward to look for any
	    // children owned by this hq.
	    //
	    DestroyQueueWindows(hwnd, hqDying);
	}

	if (hwnd == NULL)
	    break;

#ifdef DEBUG
        DebugOutput(DBF_WARNING, "USER: Window not destroyed: %04x", hwnd);
#endif
	DestroyWindow(hwnd);
    }
}

VOID _loadds DestroyQueueMenus(HQ hqDying)  // Must be loadds to preserve DS
{
    MENU*  pMenu;
    MENU** ppMenu;

    SetMenuDS();

    do
    {
	for (ppMenu = (MENU**)&PMENULIST; (pMenu = *ppMenu); ppMenu = &pMenu->pMenuNext)
	{
	    if (pMenu->hqOwner == hqDying)
	    {
#ifdef DEBUG
                static char CODESEG rgch[] = "USER: Menu not destroyed: %04x";
                DebugOutput(DBF_WARNING, rgch, pMenu);
#endif
#ifdef DISABLE
		DestroyMenu((HMENU)pMenu);
		break;
#endif
	    }
	}
    }
    while (pMenu);
}

VOID ModuleUnload(HMODULE hModule, BOOL fExe, BOOL fAbnormal)
{
    int usage = GetModuleUsage(hModule);

    // Unhook any hooks owned by the module going away.
    // If we are terminating abnormally, we always want to
    // unhook hooks, since chances are good faults will occur
    // if we don't.
    //
    if (usage == 1 || fAbnormal)
	UnhookHooks(hModule, FALSE);

    // Don't do anything if this isn't the last instance of the module...
    //
    if (usage == 1)
    {
	// Patch the window procs of any windows still around that
	// may have been subclassed with a function in this module.
	PatchQueueModuleWindows(hwndDesktop, NULL, hModule);

	// Purge all classes registered for it too.
	//
	PurgeClass(hModule);
    }
}
