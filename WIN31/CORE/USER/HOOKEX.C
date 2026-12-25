/****************************************************************************/
/*									    */
/*  HOOKEX.C								    */
/*									    */
/*  Slightly out-of-date C version of WinSetHookEx() and related	    */
/*									    */
/****************************************************************************/

// NOTE: THIS CODE IS OUT OF DATE! SEE WINHOOK.ASM FOR THE REAL THING

#ifdef DISABLE

#include "user.h"

//***** EXCERPTS FROM USER.H

// SetWindowsHook() related definitions

typedef struct tagHOOKNODE
{
    struct tagHOOKNODE* phkNext;// Next in chain
    HOOKPROC	lpfn;		// function ptr to call (NULL if deleted during call)
    int 	idHook; 	// hook ID for this node
    HQ		hq;		// hq for which this hook applies
    HANDLE	hmodOwner;	// Module handle that contains this hook
    BOOL	fCalled;	// Whether inside call or not
} HOOKNODE;

#define WH_MINHOOK	    (-1)
#define WH_MAXHOOK	    9
#define WH_CHOOKS	    (WH_MAXHOOK - WH_MINHOOK + 1)

#define HHOOK_MAGIC  ('H' | ('K' << 8))

#define MAKEHHOOK(phk)	    ((HHOOK)MAKELONG((WORD)phk, HHOOK_MAGIC))
#define MAKEPHK(hhook)	    ((HOOKNODE*)LOWORD(hhook))
#define MAKEIHOOK(idHook)   (idHook - WH_MINHOOK)

extern HOOKNODE* rgphkSysHooks[];
extern HOOKNODE* phkDeleted;
extern BYTE rgbHookFlags[];

#define IsHooked(idHook)    (rgphkSysHooks[MAKEIHOOK(idHook)] != NULL)

HQ	  HqFromTask(HANDLE htask);
DWORD	  CallHook2(HOOKNODE* phk, int code, WORD wParam, DWORD lParam);
HOOKNODE* PhkFirst(int idHook);
HOOKNODE* PhkNext(HOOKNODE* phk);
BOOL	  FreePhk(HOOKNODE* phk);

// Additions to Q structure
//
typedef struct tagQ

    ...

    HOOKNODE*	rgphkHooks[WH_CHOOKS];	// Head of task hook chains
    HOOKNODE*	phkCurrent;		// Current phk for use by DefHookProc

    ...

} Q;

// Head of system hook chains
//
extern HOOKNODE* rgphkSysHooks[WH_CHOOKS];

// Additions to interrupt DS (INTDS segment accessed by input code)
//
extern BOOL FAR fJournalPlayback;

//**** END OF USER.H EXCERPT

HOOKNODE* phkDeleted = NULL;

// This table is used to determine whether a particular hook
// can be set for the system or a task, and other hook-ID specific things.
//
#define HKF_SYSTEM  0x01
#define HKF_TASK    0x02
#define HKF_JIGGLE  0x04	// Jiggle the mouse on set
#define HKF_NZRET   0x08	// Always return NZ hook for <3.0 compatibility

BYTE rgbHookFlags[WH_CHOOKS] = {
	HKF_TASK,	       // WH_MSGFILTER	      (-1)
	HKF_SYSTEM | HKF_JIGGLE, // WH_JOURNALRECORD	0
	HKF_SYSTEM | HKF_JIGGLE, // WH_JOURNALPLAYBACK	1
	HKF_SYSTEM | HKF_TASK | HKF_NZRET, // WH_KEYBOARD   2
	HKF_SYSTEM | HKF_TASK | HKF_NZRET, // WH_GETMESSAGE 3
	HKF_SYSTEM | HKF_TASK, // WH_CALLWNDPROC      4
	HKF_SYSTEM | HKF_TASK, // WH_CBT	      5
	HKF_SYSTEM,	       // WH_SYSMSGFILTER     6
	HKF_SYSTEM | HKF_TASK, // WH_MOUSE	      7
	HKF_SYSTEM | HKF_TASK, // WH_HARDWARE	      8
	HKF_SYSTEM	       // WH_DEBUG	      9
	};

HQ HqFromTask(HANDLE htask)
{
    HQ hq;

    // Quick check against hqCurrent...
    //
    hq = HqCurrent();
    if (LpqFromHq(hq)->hTask == htask)
	return hq;

    for (hq = hqList; hq != NULL; hq = LpqFromHq(hq)->hqNext)
    {
	if (LpqFromHq(hq)->hTask == htask)
	    return hq;
    }
    return NULL;
}

FARPROC FAR PASCAL SetWindowsHook(int idHook, FARPROC lpfn)
{
    SetSystemHook2(idHook, (HOOKPROC)lpfn,
	    (idHook == WH_MSGFILTER ? GetCurrentTask() : NULL), TRUE);
}

HHOOK FAR PASCAL SetSystemHook(int idHook, HOOKPROC lpfn, HANDLE htask)
{
    SetSystemHook2(idHook, lpfn, htask, FALSE);
}

HHOOK FAR PASCAL SetSystemHook2(int idHook, HOOKPROC lpfn, HANDLE htask, BOOL fWindowsHook)
{
    HOOKNODE* phk;
    HQ hq;
    LPQ lpq;
    HANDLE GetProcModuleHandle(HOOKPROC lpfn);

    if (idHook < WH_MINHOOK || idHook > WH_MAXHOOK)
    {
#ifdef DEBUG
	FatalExit(RIP_BADHOOKID);
#endif
	return (fWindowsHook ? (HHOOK)(0xffffffffL) : NULL);
    }

    hq = NULL;
    if (htask != NULL)
    {
	// Return an error if this kind of hook is not allowed
	//
	if (!(rgbHookFlags[MAKEIHOOK(idHook)] & HKF_TASK))
	{
#ifdef DEBUG
	    FatalExit(RIP_HOOKNOTALLOWED);
#endif
	    return (fWindowsHook ? (HHOOK)(0xffffffffL) : NULL);
	}

	if ((hq = HqFromTask(htask)) == NULL)
	    return (fWindowsHook ? (HHOOK)(0xffffffffL) : NULL);

	lpq = LpqFromHq(hq);
    }
    else
    {
	if (!(rgbHookFlags[MAKEIHOOK(idHook)] & HKF_SYSTEM))
	{
#ifdef DEBUG
	    FatalExit(RIP_HOOKNOTALLOWED);
#endif
	    return (fWindowsHook ? (HHOOK)(0xffffffffL) : NULL);
	}
    }

    // Allocate a HOOKNODE. If there is one lying around we can reuse,
    // then use it.  Otherwise, allocate a new one.
    //
    if ((phk = phkDeleted) != NULL)
    {
	phkDeleted = NULL;
    }
    else
    {
	phk = (HOOKNODE*)AllocP(ST_HOOKLIST, sizeof(HOOKNODE));
	if (phk == NULL)
	{
#ifdef DEBUG
	    FatalExit(RIP_MEMALLOC);
#endif
	    return (fWindowsHook ? (HHOOK)(0xffffffffL) : NULL);
	}
    }

    // Set up the newly allocated structure
    //
    phk->hq	      = hq;
    phk->idHook       = idHook;
    phk->lpfn	      = lpfn;
    phk->fCalled      = FALSE;

    // Set up module handle of owner
    //
    phk->hmodOwner = GetProcModuleHandle(lpfn);

    // Link this node in at the head of the appropriate list
    //
    if (hq)
    {
	phk->phkNext = lpq->rgphkHooks[MAKEIHOOK(idHook)];
	lpq->rgphkHooks[MAKEIHOOK(idHook)] = phk;
    }
    else
    {
	phk->phkNext = rgphkSysHooks[MAKEIHOOK(idHook)];
	rgphkSysHooks[MAKEIHOOK(idHook)] = phk;
    }

    // Increment installed journal playback hook count for
    // access at interrupt time
    //
    if (idHook == WH_JOURNALPLAYBACK)
	fJournalPlayback++;

    // If we're changing the journal hooks, jiggle the mouse.
    // This way the first event will always be a mouse move, which
    // will ensure that the cursor is set properly.
    //
    if (rgbHookFlags[idHook] & HKF_JIGGLE)
	SetFMouseMoved();

    if (!fWindowsHook)
    {
	// If SetSystemHook(), return NULL if error, and a hook handle if not.
	//
	return MAKEHHOOK(phk);
    }
    else
    {
	// Handle the backward compatibility return value cases for
	// SetWindowsHook.  If this was the first hook in the chain,
	// then return NULL, else return something non-zero.
	//
	if (phk->phkNext != NULL || (rgbHookFlags[idHook] & HKF_NZRET))
	    return MAKEHHOOK(phk);

	return NULL;
    }
}

DWORD FAR PASCAL DefHookProc(int code, WORD wParam, DWORD lParam, FARPROC FAR *lphhook)
{
#ifdef DEBUG
    if (HIWORD((HHOOK)*lphhook) != HHOOK_MAGIC)
    {
	FatalExit(RIP_BADHOOKHANDLE);
	return 0L;
    }

    // Make sure no one is depending on the obsolete hook codes...
    //
    switch (code)
    {
    case HC_GETLPLPFN:
    case HC_LPFNNEXT:
    case HC_LPLPFNNEXT:
	FatalExit(RIP_BADHOOKCODE);
	return 0L;
    }
#endif

    // Using "current" phk stored in current queue, calculate the next
    // phk in the chain and call it.
    //
    return CallHook2(PhkNext(LpqCurrent()->phkCurrent), code, wParam, lParam);
}

BOOL FAR CallHook(int code, WORD wParam, DWORD lParam, int idHook)
{
    return (BOOL)CallHook2(PhkFirst(idHook), code, wParam, lParam);
}

#define AVOID_ALIAS_OPT

#ifdef AVOID_ALIAS_OPT

// The C6 compiler optimizes out this statement for some reason if
// it is specified in-line.  See the comments below...
//
void ClearFCalled(HOOKNODE* phk)
{
    phk->fCalled = FALSE;

}
#endif

DWORD CallHook2(HOOKNODE* phk, int code, WORD wParam, DWORD lParam)
{
    HOOKNODE* phkNext;
    DWORD result;
    HOOKNODE* phkCurrentSave;
    LPQ lpqCurrent;

    if (phk == NULL)
	return 0L;

    // Skip over any deleted nodes...
    //
    while (SELECTOROF(phk->lpfn) == NULL)
	phk = PhkNext(phk);


    // If the debug hook is installed, call it with
    // idHook in wParam, and a far pointer to the structure below in lParam.
    //
    if (IsHooked(WH_DEBUG))
    {
	struct {
	    HANDLE htask;
	    DWORD unused;
	    DWORD lParam;
	    DWORD wParam;
	    WORD  code;
	} debug;

	debug.htask  = LpqFromHq(phk->hq)->hTask;
	debug.unused = 0L;
	debug.lParam = lParam;
	debug.wParam = wParam;
	debug.code   = code;

	if (!(BOOL)CallHook(HC_ACTION, phk->idHook, (DWORD)(void FAR *)&debug, WH_DEBUG))
	    return 0L;
    }

    // Set a flag indicating that this node is being called,
    // which will prevent this node from being freed if Unhook() is
    // called while inside the function.
    //
    phk->fCalled = TRUE;

    lpqCurrent = LpqCurrent();

    // Save current phk and set to one we're about to call.
    // This is used by DefHookProc to chain to the next guy.
    //
    phkCurrentSave = lpqCurrent->hqSave;
    lpqCurrent->phkCurrent = phk;

    result = (*phk->lpfn)(code, wParam, lParam);

    // Restore current phk in queue
    //
    lpqCurrent->phkCurrent = phkCurrentSave;

#ifdef AVOID_ALIAS_OPT
    //
    // NOTE: The ClearFCalled function is used here because
    // otherwise the C compiler optimizes out the phk->fCalled = TRUE
    // call earlier.  The C compiler assumes that no function cares
    // about the state of a struct unless the function is explicitly
    // passed a pointer to the struct, so it optimizes out the earlier
    // phk->fCalled = TRUE to be just a single phk->fCalled = FALSE.
    // There may be a less rude way to circumvent this problem than
    // a function call, and/or there may be a compiler switch to set
    // to make it go away.
    //
    ClearFCalled(phk);
#else
    phk->fCalled = FALSE;
#endif

    // If the node was unhooked inside the call, free it now.
    //
    if (SELECTOROF(phk->lpfn) == NULL)
	FreePhk(phk);

    return result;
}

// Call the queue hooks first, then the system hooks.
//
HOOKNODE* PhkFirst(int idHook)
{
    HOOKNODE* phk;

    phk = LpqCurrent()->rgphkHooks[MAKEIHOOK(idHook)];
    if (phk == NULL)
	phk = rgphkSysHooks[MAKEIHOOK(idHook)];

    return phk;
}

HOOKNODE* PhkNext(HOOKNODE* phk)
{
    if (phk->phkNext)
	return phk->phkNext;

    if (phk->hq != NULL)
	phk = rgphkSysHooks[MAKEIHOOK(idHook)];

    return NULL;
}

BOOL FAR PASCAL UnhookSystemHook(HHOOK hhook)
{
    if (HIWORD(hhook) != HHOOK_MAGIC)
    {
#ifdef DEBUG
	FatalExit(RIP_BADHOOKHANDLE);
#endif
	return FALSE;
    }

    return FreePhk(MAKEPHK(hhook));
}

BOOL FAR PASCAL UnhookWindowsHook(int idHook, FARPROC lpfn)
{
    HOOKNODE* phk;

    // Scan the chain looking for the node containing lpfn and free it.
    //
    for (phk = PhkFirst(idHook); phk; phk = PhkNext(phk))
    {
	if (phk->lpfn == (HOOKPROC)lpfn)
	    return FreePhk(phk);
    }
#ifdef DEBUG
    FatalExit(RIP_BADHOOKID);
#endif
    return FALSE;
}

void FAR PurgeModuleHooks(HANDLE hmod)
{
    int idHook;
    HOOKNODE* phk;
    HOOKNODE* phkNext;

    for (idHook = WH_MINHOOK; idHook <= WH_MAXHOOK; idHook++)
    {
	for (phk = PhkFirst(idHook); phk != NULL; phk = phkNext)
	{
	    // If the owner task matches the one going away,
	    // or if the node was deleted while in use, free the node.
	    //
	    // Also be sure to get the next pointer before we delete!)
	    //
	    phkNext = PhkNext(phk);
	    if (phk->hmodOwner == hmod || SELECTOROF(phk->lpfn))
	    {
		phk->fCalled = FALSE;	// ensure that it gets deleted!
		FreePhk(phk);
	    }
	}
    }
}

BOOL FreePhk(HOOKNODE* phk)
{
    int i;
    HOOKNODE* phkSearch;
    LPQ lpq;
    BOOL fFound;

    // If we're unhooking the journal hook for the first time,
    // set the QS_INPUT wakebits to ensure that the app
    // checks the queue again.
    //
    if (phk->idHook == WH_JOURNALPLAYBACK && SELECTOROF(phk->lpfn))
    {
	// Dec the number of playback hooks installed.
	//
	fJournalPlayback--;
	SetWakeBit(HqCurrent(), QS_INPUT);
    }

    // If the hook is being called,
    // just mark this node as being deleted, and we'll take care of it
    // later.  This way we don't blow away a node before the subroutine
    // has a chance to call DefHookProc().
    //
    if (phk->fCalled)
    {
	// Mark node as deleted so we can free it later.
	//
	phk->lpfn = NULL;
	return TRUE;
    }

    i = MAKEIHOOK(phk->idHook);

    fFound = FALSE;
    if (phk->hq == NULL)
    {
	phkSearch = rgphkSysHooks[i];
	if (phk == phkSearch)
	{
	    rgphkSysHooks[i] = phk->phkNext;
	    fFound = TRUE;
	}
    }
    else
    {
	phkSearch = LpqFromHq(phk->hq)->rgphkHooks[i];
	if (phk == phkSearch)
	{
	    LpqFromHq(phk->hq)->rgphkHooks[i] = phk->phkNext;
	    fFound = TRUE;
	}
    }

    // Scan the rest of the list to find the node that points at phk
    //
    if (!fFound)
    {
	for ( ; phkSearch != NULL; phkSearch = phkSearch->phkNext)
	{
	    if (phkSearch->phkNext == phk)
	    {
		phkSearch->phkNext = phk->phkNext;
		fFound = TRUE;
		break;
	    }
	}
    }

#ifdef DEBUG
    Assert(fFound);
#endif
    // Now free the node.  If phkDeleted is NULL, save the node
    // there so it can be reused, thus avoiding memory allocation
    // in cases where people are hooking and unhooking a lot.
    //
    if (fFound)
    {
	if (phkDeleted == NULL)
	    phkDeleted = phk;
	else
	    FreeP((HANDLE)phk);


    }
    return fFound;
}

BOOL CallKbdHook(int code, WORD wParam, DWORD lParam)
{
    if (hwndSysModal)
	return FALSE;
    return (BOOL)CallHook(code, wParam, lParam, WH_KEYBOARD);
}

BOOL FAR CallMsgFilter(LPMSG lpmsg, int code)
{
    if (hwndSysModal)
	return FALSE;

    if ((BOOL)CallHook(code, NULL, (DWORD)lpmsg, WH_SYSMSGFILTER))
	return (BOOL)CallHook(code, NULL, (DWORD)lpmsg, WH_MSGFILTER);

    return FALSE;
}

#endif	// DISABLE
