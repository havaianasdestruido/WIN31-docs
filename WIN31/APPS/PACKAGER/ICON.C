/* icon.c - Handles Icon + Caption objects.
 */
 /* 
     WARNING!!
     The Mail Group is currently writing code that depends on the
     structures and constants used by the Packager. Please refrain
     from making unecessary changes to the structure of Package Objects,
     and coordinate any changes with the Mail Group. A future release
     of the Packager will incorporate the OLE "object handler" code being
     written by the Mail Group.
  */

#define STREAM
#include <windows.h>
#include <ole.h>
#include <shellapi.h>
#include "olerc.h"
#include "dialog.h"
#include "dialogs.h"
#include "icon.h"
#include "packager.h"
#include "pane.h"
#include "picture.h"
#include "register.h"

/* Global variables */
BOOL    fWrapIconTitle = FALSE;
HFONT   hfontTitle = FALSE;
int     cxIcon;
int     cyIcon;

LPIC IconCreate(void);

/* IconClone() -
 *
 * Clones an appearance pane icon.
 */
LPIC FAR IconClone(LPIC lpic) {
    LPIC    lpicNew;

    if (lpicNew = IconCreate()) {
        /* Get the icon */
        lstrcpy(lpicNew->szIconPath, lpic->szIconPath);
        lpicNew->iDlgIcon = lpic->iDlgIcon;
        GetCurrentIcon(lpicNew);

        /* Get the icon text */
        lstrcpy(lpicNew->szIconText, lpic->szIconText);
    }
    return lpicNew;
}

/* IconCreate() -
 */
LPIC IconCreate(void) {
    HANDLE      hdata = NULL;
    LPIC        lpic = NULL;

    if (!(hdata = GlobalAlloc(GMEM_MOVEABLE, sizeof(IC)))
     || !(lpic = (LPIC)GlobalLock(hdata)))
        goto errRtn;

    /* Store the data in the window itself */
    lpic->hdata           = hdata;
    lpic->hDlgIcon        = NULL;
    lpic->iDlgIcon        = 0;
    *lpic->szIconPath     =
    *lpic->szIconText     = '\0';
    return lpic;

errRtn:
    ErrorMessage(E_FAILED_TO_CREATE_CHILD_WINDOW);
    if (lpic)
        GlobalUnlock(hdata);
    if (hdata)
        GlobalFree(hdata);

    return NULL;
}

/* IconCreateFromFile() -
 *
 * Allows an appearance pane icon to be created automatically if
 * a file is dropped, imported, or pasted into the packager.
 */
LPIC FAR IconCreateFromFile(LPSTR lpstrFile) {
    LPIC    lpic;

    if (lpic = IconCreate()) {
        /* Get the icon */
        lstrcpy(lpic->szIconPath, lpstrFile);
        lpic->iDlgIcon = 0;
        if (*(lpic->szIconPath))
            GetCurrentIcon(lpic);

        /* Get the icon text */
        lstrcpy(lpic->szIconText, lpstrFile);
        Normalize(lpic->szIconText);
    }
    return lpic;
}

/* IconCreateFromObject() -
 *
 * Allows an appearance pane icon to be created automatically if an
 * OLE object is dropped into the appearance pane.
 */
LPIC FAR IconCreateFromObject(LPOLEOBJECT lpObject) {
    DWORD   otObject;
    HANDLE  hdata;
    LPIC    lpic = NULL;
    LPSTR   lpdata;

    OleQueryType(lpObject, &otObject);

    if ((otObject == OT_LINK && Error(OleGetData(lpObject, vcfLink, &hdata)))
     || (otObject == OT_EMBEDDED && Error(OleGetData(lpObject, vcfOwnerLink, &hdata))))
        hdata = NULL;

    if (hdata && (lpdata = GlobalLock(hdata))) {
        if (lpic = IconCreate()) {

            /* Get the icon */
            RegGetExeName(lpic->szIconPath, lpdata, CBPATHMAX);
            lpic->iDlgIcon = 0;
            GetCurrentIcon(lpic);

            /* Get the icon text */
            switch (otObject) {
                case OT_LINK:
                    while (*lpdata++) ;
                    lstrcpy(lpic->szIconText, lpdata);
                    Normalize(lpic->szIconText);
                    break;

                case OT_EMBEDDED:
                    RegGetClassId(lpic->szIconText, lpdata);
                    break;
            }

            GlobalUnlock(hdata);
    }
    }
    return lpic;
}

/* IconDelete() - Used to clear the appearance pane of icon stuff.
 */
void FAR IconDelete(LPIC lpic) {
    HANDLE  hdata;

    if (!lpic)
        return;
    
    if (lpic->hDlgIcon)
        DestroyIcon(lpic->hDlgIcon);

    GlobalUnlock(hdata = lpic->hdata);
    GlobalFree(hdata);
}

/* IconDraw() - Used to draw the icon and its caption.
 */
void FAR IconDraw(LPIC lpic, HDC hdc, LPRECT lprc, BOOL fFocus, int cxImage, int cyImage) {
    BOOL  fMF;
    HFONT hfont = NULL;
    RECT  rcText;

    hfont = SelectObject(hdc, hfontTitle);
    if (!(fMF = (cxImage && cyImage))) {
        /* Figure out how large the text region will be */
        if (*(lpic->szIconText)) {
            SetRect(&rcText, 0, 0, cxArrange - 1, cyArrange - 1);
            DrawText(hdc, lpic->szIconText, -1, &rcText,
                     DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX |
                     (fWrapIconTitle ? 0 : DT_SINGLELINE));
        } else
            SetRect(&rcText, 0, 0, 0, 0);

        /* Figure out the image dimensions */
        cxImage = (cxIcon > rcText.right) ? cxIcon : rcText.right;
        cyImage = cyIcon + rcText.bottom;
    }

    /* Draw the icon */
    if (lpic->hDlgIcon) {
        DrawIcon(hdc, (lprc->left + lprc->right - cxIcon) / 2,
                      (lprc->top + lprc->bottom - cyImage) / 2,
                      lpic->hDlgIcon);
    }

    /* Draw the icon text */
    if (*(lpic->szIconText)) {

        if (fMF) {
            SetBkMode(hdc, TRANSPARENT);
            SetTextAlign(hdc, TA_CENTER);
            TextOut(hdc, cxImage / 2, cyIcon + 1, lpic->szIconText, lstrlen(lpic->szIconText));
        } else {
            OffsetRect(&rcText, (lprc->left + lprc->right - cxImage) / 2,
                       (lprc->top + lprc->bottom - cyImage) / 2 + cyIcon);
            DrawText(hdc, lpic->szIconText, -1, &rcText,
                     DT_CENTER | DT_WORDBREAK | DT_NOPREFIX |
                     (fWrapIconTitle ? 0 : DT_SINGLELINE));
        }
    }

    if (hfont)
        SelectObject(hdc, hfont);

    if (fFocus && cxImage && cyImage) {
        RECT  rcFocus;

        SetRect(&rcFocus, (lprc->left + lprc->right - cxImage) / 2,
                          (lprc->top + lprc->bottom - cyImage) / 2,
                          (lprc->left + lprc->right + cxImage) / 2,
                          (lprc->top + lprc->bottom + cyImage) / 2);
        DrawFocusRect(hdc, &rcFocus);
    }
}

/* IconReadFromNative() - Used to retrieve the icon object from memory.
 */
LPIC FAR IconReadFromNative(LPSTR FAR *lplpstr) {
    LPIC    lpic;

    if (lpic = IconCreate()) {
        lstrcpy(lpic->szIconText, *lplpstr);
        *lplpstr += lstrlen(lpic->szIconText) + 1;
        lstrcpy(lpic->szIconPath, *lplpstr);
        *lplpstr += lstrlen(lpic->szIconPath) + 1;
        MemRead(lplpstr, (LPSTR)&(lpic->iDlgIcon), sizeof(int));
        GetCurrentIcon(lpic);
    }
    return lpic;
}

/* IconWriteToNative() - Used to write the icon object to memory.
 */
DWORD FAR IconWriteToNative(LPIC lpic, LPSTR FAR *lplpstr) {
    DWORD   cBytes;

    if (lplpstr) {
        /* Now, write out the icon text and the icon */
        cBytes = lstrlen(lpic->szIconText) + 1;
        MemWrite(lplpstr, (LPSTR)lpic->szIconText, cBytes);

        cBytes = lstrlen(lpic->szIconPath) + 1;
        MemWrite(lplpstr, (LPSTR)lpic->szIconPath, cBytes);
        MemWrite(lplpstr, (LPSTR)&(lpic->iDlgIcon), sizeof(int));
    }
    return (lstrlen(lpic->szIconText) + lstrlen(lpic->szIconPath) + sizeof(int) + 2);
}

void FAR GetCurrentIcon(LPIC lpic) {
    if (lpic->hDlgIcon)
        DestroyIcon(lpic->hDlgIcon);

    if (!(lpic->hDlgIcon = ExtractAssociatedIcon(hInst, lpic->szIconPath,
                                                 &(lpic->iDlgIcon))))
        lpic->hDlgIcon = LoadIcon(hInst, MAKEINTRESOURCE(ID_APPLICATION));
}
