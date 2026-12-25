/* cmdlink.c - Handles command line/pseudo-link objects.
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

#include <windows.h>
#include <ole.h>
#include <shellapi.h>
#include "cmdlink.h"
#include "dialog.h"
#include "olerc.h"
#include "packager.h"
#include "pane.h"
#include "stream.h"

/* CmlActivate() - Activate the command line/pseudo-linked file.
 */
void FAR CmlActivate(LPCML lpcml) {
    LPSTR   lpstrTemp = (LPSTR)lpcml->szCommand;
    char    chSave = 0;
    HANDLE  err;

    while (*lpstrTemp && *lpstrTemp != ' ')
        lpstrTemp = AnsiNext(lpstrTemp);

    if (*lpstrTemp) {
        chSave = *lpstrTemp;
        *lpstrTemp++ = 0;
    }
    if ((err = ShellExecute(NULL, NULL, lpcml->szCommand, lpstrTemp, NULL, SW_SHOWNORMAL)) <= 32)
        ErrorMessage((err == 31) ? E_FAILED_TO_FIND_ASSOCIATION
                                 : E_FAILED_TO_EXECUTE_COMMAND);
    if (chSave)
        *(--lpstrTemp) = chSave;
    
#ifdef OLD
    if (fInvisible)
        PostMessage(hwndFrame, WM_SYSCOMMAND, SC_CLOSE, 0L);
#endif  
}

/* CmlClone() -
 */
LPCML FAR CmlClone(LPCML lpcml) {
    return CmlCreate(lpcml->szCommand, lpcml->fCmdIsLink);
}

/* CmlCreate() -
 */
LPCML FAR CmlCreate(LPSTR lpstrCmd, BOOL fCmdIsLink) {
    HANDLE      hdata = NULL;
    LPCML       lpcml = NULL;

    if (!(hdata = GlobalAlloc(GMEM_MOVEABLE, sizeof(CML)))
     || !(lpcml = (LPCML)GlobalLock(hdata)))
        goto errRtn;

    /* Store the data in the window itself */
    lpcml->hdata           = hdata;
    lpcml->fCmdIsLink      = fCmdIsLink;
    lstrcpy(lpcml->szCommand, lpstrCmd);
    CmlFixBounds(lpcml);

    return lpcml;

errRtn:
    ErrorMessage(E_FAILED_TO_CREATE_CHILD_WINDOW);
    if (lpcml)
        GlobalUnlock(hdata);
    if (hdata)
        GlobalFree(hdata);

    return NULL;
}

/* CmlDelete() - Wipe out the command line.
 */
void FAR CmlDelete(LPCML lpcml) {
    HANDLE  hdata;

    if (lpcml) {
        GlobalUnlock(hdata = lpcml->hdata);
        GlobalFree(hdata);
    }
}

/* CmlDraw() - Draw the command line, centered nicely.
 */
void FAR CmlDraw(LPCML lpcml, HDC hdc, LPRECT lprc, int xHSB, BOOL fFocus) {
    HFONT   hfont;
    RECT    rcFocus;
    char    szDesc[CBMESSAGEMAX];
    char    szFile[CBPATHMAX];
    char    szMessage[CBMESSAGEMAX + CBPATHMAX];

    hfont = SelectObject(hdc, hfontChild);
    if (lpcml->fCmdIsLink) {
        LoadString(hInst, IDS_LINKTOFILE, szDesc, CBMESSAGEMAX);
        lstrcpy(szFile, lpcml->szCommand);
        Normalize(szFile);
        wsprintf(szMessage, szDesc, (LPSTR)szFile);

        DrawText(hdc, szMessage, -1, lprc,
                 DT_SINGLELINE | DT_NOPREFIX | DT_CENTER | DT_VCENTER);

        if (fFocus) {
            rcFocus = *lprc;
            DrawText(hdc, szMessage, -1, &rcFocus, DT_CALCRECT
                   | DT_SINGLELINE | DT_NOPREFIX | DT_LEFT | DT_TOP);
            OffsetRect(&rcFocus, (lprc->left + lprc->right - rcFocus.right) / 2,
                                 (lprc->top + lprc->bottom - rcFocus.bottom) / 2);
            DrawFocusRect(hdc, &rcFocus);
        }
    } else {
        RECT    rc;

        rc = *lprc;

        /* We should have scroll bars, the text is wider than the window */
        if (rc.right < lpcml->rc.right) {
            rc.right = lpcml->rc.right;
            OffsetRect(&rc, -xHSB, 0);
        }

        DrawText(hdc, lpcml->szCommand, -1, &rc,
                 DT_SINGLELINE | DT_NOPREFIX | DT_CENTER | DT_VCENTER);

        if (fFocus)
            DrawFocusRect(hdc, &rc);
    }

    if (hfont)
        SelectObject(hdc, hfont);
}

/* CmlFixBounds() -
 */
void FAR CmlFixBounds(LPCML lpcml) {
    /* Figure out how large the text region will be */
    if (*(lpcml->szCommand)) {
        HDC     hdc;

        if (hdc = GetWindowDC(hwndFrame)) {
            HFONT   hfont;

            hfont = SelectObject(hdc, hfontChild);

            SetRect(&(lpcml->rc), 0, 0, 20000, 100);
            DrawText(hdc, lpcml->szCommand, -1, &(lpcml->rc),
                     DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_SINGLELINE);

            if (hfont)
                SelectObject(hdc, hfont);

            ReleaseDC(hwndFrame, hdc);
        }
    } else
        SetRect(&(lpcml->rc), 0, 0, 0, 0);

    PostMessage(hwndPane[CONTENT], WM_FIXSCROLL, 0, 0L);
}

/* CmlReadFromNative() - Read a command line object from the native data.
 */
LPCML FAR CmlReadFromNative(LPSTR FAR *lplpstr) {
    BOOL    fCmdIsLink;
    char    szCommand[CBCMDLINKMAX];

    MemRead(lplpstr, (LPSTR)&fCmdIsLink, sizeof(BOOL));
    lstrcpy(szCommand, *lplpstr);
    *lplpstr += lstrlen(szCommand) + 1;

    return CmlCreate(szCommand, fCmdIsLink);
}

/* CmlWriteToNative() - Write a command line object to the native data.
 */
DWORD FAR CmlWriteToNative(LPCML lpcml, LPSTR FAR *lplpstr) {
    if (lplpstr) {
        MemWrite(lplpstr, (LPSTR)&(lpcml->fCmdIsLink), sizeof(BOOL));
        MemWrite(lplpstr, (LPSTR)lpcml->szCommand, lstrlen(lpcml->szCommand) + 1);
    }
    return sizeof(BOOL) + lstrlen(lpcml->szCommand) + 1;
}
