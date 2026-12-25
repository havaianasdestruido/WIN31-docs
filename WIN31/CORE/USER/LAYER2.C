//
// Quick-and-dirty structure and handle validation routines
//
#define NO_REDEF_SENDMESSAGE
#include "user.h"

#define CS_VALID31	    0x7fef  // Bits valid for 3.1 and earlier apps -only-, don't change this constant!
#define CS_VALID	    0x7fef  // Bits valid for currrent apps.

#define IsIcon(hIcon)	    hIcon
#define IsCursor(hCursor)   hCursor

#define IsBrush(hbr)	    (IsGDIObject((HANDLE)hbr) == GDIOBJ_BRUSH)

#define IsBadStringAtomPtr(lp)	\
    (HIWORD(lp) ? IsBadStringPtr(lp, 256) : (LOWORD(lp) == NULL))

BOOL FAR ValidateWNDCLASS(WNDCLASS FAR* pwcls)
{
    WORD w;
    BOOL fIs310Compat;

    if (IsBadReadPtr(pwcls, sizeof(WNDCLASS)))
        return FALSE;

    if (!pwcls->hInstance)
      {
        DebugErr(DBF_ERROR, "RegisterClass: Invalid HINSTANCE");

        /* Use handle of SS for the hInstance for backwards compatability with
	 * broken apps.
	 */
        pwcls->hInstance = (HANDLE)LOWORD(GlobalHandle(HIWORD((DWORD)(LPSTR)&w)));
        if (Is310Compat(pwcls->hInstance))
            return FALSE;
      }

    fIs310Compat = Is310Compat(pwcls->hInstance);

    /* If lpfnWndProc is NULL, we must allow it to pass thro; Otherwise,
     * it breaks DesignVu.
     * Fix for Bug #10671 --SANKAR-- 08/23/91--
     */
    if (pwcls->lpfnWndProc)
      {
        if (IsBadCodePtr((FARPROC)pwcls->lpfnWndProc))
	    return FALSE;

#ifdef DEBUG
    	// Improperly exported if mov pushds/pop ax or mov ax,ds
    	//
    	w = *((WORD FAR *)pwcls->lpfnWndProc);
    	if (w == 0x581e || w == 0xd88c)
            DebugErr(DBF_ERROR, "RegisterClass: Window proc not exported");
#endif
      }
    else
      {
        DebugErr(DBF_ERROR, "RegisterClass: NULL window proc");
        if (fIs310Compat)
  	    return FALSE;
      }

    if (pwcls->lpszMenuName && IsBadStringAtomPtr(pwcls->lpszMenuName))
	return FALSE;

    if (IsBadStringAtomPtr(pwcls->lpszClassName))
	return FALSE;

    if (pwcls->hbrBackground >= (HBRUSH)(COLOR_ENDCOLORS+1) &&
        !IsBrush(pwcls->hbrBackground))
      {
        DebugErr(DBF_ERROR, "RegisterClass: Invalid class brush");
        if (fIs310Compat)
  	    return FALSE;
        else
            pwcls->hbrBackground = NULL;
      }

    if (pwcls->hIcon && !IsIcon(pwcls->hIcon))
	return FALSE;

    if (pwcls->hCursor && !IsCursor(pwcls->hCursor))
	return FALSE;

    if (pwcls->style & ~CS_VALID31) {
        if (fIs310Compat) {
            if (pwcls->style & ~CS_VALID) {
            // Current application with bogus style bits - fail.

                DebugErr(DBF_ERROR, "RegisterClass: Invalid class style");
                return FALSE;
            } // else everything's O.K.
        } else {
            // Old application - strip bogus bits and pass through.
            DebugErr(DBF_ERROR, "RegisterClass: Invalid class style");
            pwcls->style &= CS_VALID31;
        }
    }

    if (pwcls->cbClsExtra < 0) {
        DebugErr(DBF_ERROR, "RegisterClass: Negative cbClsExtra");
        if (!fIs310Compat)
            pwcls->cbClsExtra = 0;
        else
            return FALSE;
    }

    if (pwcls->cbWndExtra < 0) {
        DebugErr(DBF_ERROR, "RegisterClass: Negative cbWndExtra");
        if (!fIs310Compat)
            pwcls->cbWndExtra = 0;
        else
            return FALSE;
    }

#ifdef DEBUG
    if ((WORD)pwcls->cbWndExtra > 40) {
        DebugErr((fIs310Compat ? DBF_ERROR : DBF_WARNING), "RegisterClass: Unusually large cbWndExtra (> 40)");
    }
    if ((WORD)pwcls->cbClsExtra > 40) {
        DebugErr((fIs310Compat ? DBF_ERROR : DBF_WARNING), "RegisterClass: Unusually large cbClsExtra (> 40)");
    }
#endif

    if (!fIs310Compat && GetAppCompatFlags(NULL) & GACF_MOREEXTRAWNDWORDS)
      {
        /* App compatability hack. If allow slimy apps to set this flag for 4
	 * more extra window/class bytes (DWORD's worth).  Fixes comptons
	 * multimedia encylopedia.
	 */
        DebugErr(DBF_ERROR, "RegisterClass: HACK! Fixing up bogus cbWndExtra and cbClsExtra");
        pwcls->cbWndExtra = pwcls->cbWndExtra+4;
        pwcls->cbClsExtra = pwcls->cbClsExtra+4;
      }

    return TRUE;
}

/*
 * This code is called in debug USER.  It replaces the call for all internal
 * SendMessages.  The purpose of this code is to help determine places in
 * our code where windows are destroyed during callbacks so that we can
 * verify that our code handles this situation properly.  If you rip
 * here, then trace back through the code to determine the following:
 * a)  Was it reasonable for the window handle to be destroyed during this
 *     callback?
 * b)  Does our code handle this situation properly - i.e. do we mess around
 *     with hwnd after it has been destroyed?
 *
 * Note:  In cases where we know it is ok for hwnd to be destroyed (WM_CLOSE,
 *        WM_COMMAND(BN_CLICKED), etc.), use the DONTREVALIDATE() macro
 *        before the call to SendMessage in our code to prevent bogus ripping.
 */

#ifdef DEBUG
LRESULT API RevalSendMessage(HWND hwnd, WORD msg, WPARAM wParam, LPARAM lParam)
{
    LRESULT ret;
    BOOL fRevalLocal = fRevalidate;

    ret = SendMessage(hwnd, msg, wParam, lParam);

    if (fRevalLocal) {
        if ((hwnd != (HWND)-1) && !IsWindow(hwnd))
            DebugErr(DBF_WARNING, "Window destroyed unexpectedly by callback");
    } else {
        fRevalidate = TRUE;
    }

    return (ret);
}
#endif
