/* embed.c - Contains the routines for pseudo-embedding objects.
 *
 * Copyright (c) Microsoft Corporation, 1991-
 *
 * Why is it called pseudo-embedding?  Because it is not embedding
 * the object in the OLE sense; rather, it just sucks the entire
 * file into memory.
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
#include <shellapi.h>
#include <ole.h>
#include <toolhelp.h>           /* Windows 3.1 only */
#include "dialog.h"
#include "embed.h"
#include "olerc.h"
#include "packager.h"
#include "pane.h"
#include "picture.h"
#include "progman.h"

#define OLEVERB_CONNECT 0xFFFF

char    szDefTempFile[] = "PKG";
OLECLIENTVTBL   embClivtbl;
LPFNNOTIFYCALLBACK lpfnTHCallBack = NULL;
BOOL    fEmbObjectOpen = FALSE;
BOOL    bOleReleaseError = OLE_OK;

DWORD GetFileLength(int fh);
void  ReplaceExtension(LPSTR lpstrTempFile, LPSTR lpstrOrigFile);
BOOL  EmbError (OLESTATUS retval);
    
extern BOOL FAR IsOleServerDoc (LPSTR);
extern LPOLECLIENT PicCreateClient (FARPROC fnCallBack, LPOLECLIENTVTBL lpclivtbl);

#ifdef TOOLHELPER
void InitToolHelp(HANDLE hInst);
void TermToolHelp(LPEMBED);
BOOL FAR PASCAL THCallBack(WORD wID, DWORD dwData);
#endif

HWND    hTaskWnd;
FARPROC lpGetTaskWndProc;
int     cEmbWait = NULL;

extern  LHCLIENTDOC lhcdoc;      /* Handle to client document */

/* EmbActivate() - Performs activation of a pseudo-embedded file.
 *
 * Notes:  Assumes that lpstrFile is in the OEM character set.
 */
BOOL FAR EmbActivate(LPEMBED lpembed, WORD wVerb) {
    LPSTR   lpFileData = NULL;
    char    szAnsi[CBPATHMAX];
    char    szFileName[CBPATHMAX];
    char    szTemp[CBPATHMAX];
    int     fh;
    HANDLE  hShellExec;
    BOOL    fError = TRUE;

    /* If no hContents, we launched the server at some point...
     * so use the same temporary file name.
     */
    if (!lpembed->hContents) {
        if (lpembed->bOleSvrFile)
            return EmbDoVerb (lpembed, wVerb);
        
        if (lpembed->hTask) {
            hTaskWnd = NULL;
            EnumTaskWindows (lpembed->hTask, lpGetTaskWndProc, NULL);
            if (hTaskWnd)
                BringWindowToTop (hTaskWnd);
            return TRUE;
        }
        if (!GetAtomName(lpembed->aTempName, szAnsi, CBPATHMAX))
            goto errRtn;
    } else {
        if (!GetAtomName(lpembed->aFileName, szFileName, CBPATHMAX)
                || !(lpFileData = GlobalLock(lpembed->hContents)))
            goto errRtn;

        GlobalUnlock(lpembed->hContents);

        /* Unfortunately, GetTempFileName() creates a file on the disk */
        GetTempFileName(0, szDefTempFile, 0, szTemp);
        OemToAnsi(szTemp, szAnsi);
        DosDelete(szAnsi);

        /* Get the >real< new temp file name */
        ReplaceExtension(szAnsi, szFileName);
        if ((fh = _lcreat(szAnsi, 0)) < 0)
            goto errRtn;

        if (lwrite(fh, lpFileData, lpembed->dwSize) < lpembed->dwSize) {
            _lclose(fh);
            DosDelete(szAnsi);
            goto errRtn;
        }
        _lclose(fh);
    }

    if (lpembed->bOleSvrFile) {
        if (!(fError = !EmbActivateThroughOle (lpembed, szAnsi, wVerb))) {
            GlobalFree(lpembed->hContents);
            lpembed->aTempName = AddAtom(szAnsi);
            lpembed->dwSize    = 0;
            lpembed->hContents = NULL;
        }
        goto errRtn;
    }
    
    /* Install the notification handler */
    InitToolHelp(hInst);

    /* Try to execute the file */
    lpembed->hTask = NULL;
    lpembed->hSvrInst = NULL;

    hShellExec = ShellExecute(NULL, NULL, szAnsi, NULL, NULL, SW_SHOWNORMAL);
    if (hShellExec > 32) {
        if (lpembed->hContents) {
            GlobalFree(lpembed->hContents);
            lpembed->aTempName = AddAtom(szAnsi);
            lpembed->dwSize    = 0;
            lpembed->hContents = NULL;
        }
        lpembed->hSvrInst = hShellExec;        
        fError = FALSE;
    } else {
        DosDelete(szAnsi);      
        /* Get rid of the notification handler */
        TermToolHelp(lpembed);
        ErrorMessage((hShellExec == 31) ? E_FAILED_TO_FIND_ASSOCIATION
                                        : E_FAILED_TO_EXECUTE_COMMAND);
    }
errRtn:

    if (fError) {
        if (fInvisible) 
            PostMessage(hwndFrame, WM_SYSCOMMAND, SC_CLOSE, 0L);
    }
    else {
        Dirty();
    }
    
    return !fError;
}

/* EmbCreate() - Performs the pseudo-embedding of a file.
 *
 * Notes:  Assumes that lpstrFile is in the OEM character set.
 *
 *         This function is used by File Import..., is called
 *         when the Embed modifier is used on Drag&Drop, and
 *         is also used when Paste-ing a File manager file.
 */
LPEMBED FAR EmbCreate(LPSTR lpstrFile) {
    ATOM        aFileName = 0;
    BOOL        fError = TRUE;
    DWORD       dwSize = 0;
    HANDLE      hdata = NULL;
    HANDLE      hFileData = NULL;
    LPEMBED     lpembed = NULL;
    LPSTR       lpFileData = NULL;
    int         fh = 0;

    if (lpstrFile) {
        if (!(fh = _lopen(lpstrFile, OF_READ | OF_SHARE_DENY_WRITE)))
        {
            ErrorMessage(IDS_ACCESSDENIED);
            goto errRtn;
        }

        /* Seek to EOF, then to the top of the file. */
        dwSize = GetFileLength(fh);

        if (!(aFileName = AddAtom(lpstrFile))
         || !(hFileData = GlobalAlloc(GMEM_MOVEABLE, dwSize))
         || !(lpFileData = GlobalLock(hFileData)))
        {
            ErrorMessage(IDS_LOWMEM);
            goto errRtn;
        }

        if (lread(fh, lpFileData, dwSize) != dwSize)
        {
            ErrorMessage(E_FAILED_TO_READ_FILE);
            goto errRtn;
        }
    }

    if (!(hdata = GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT, sizeof(EMBED)))
     || !(lpembed = (LPEMBED)GlobalLock(hdata)))
    {
        ErrorMessage(IDS_LOWMEM);
        goto errRtn;
    }

    lpembed->aFileName      = aFileName;
    lpembed->dwSize         = dwSize;
    lpembed->hContents      = hFileData;
    lpembed->hdata          = hdata;
    lpembed->bOleSvrFile    = IsOleServerDoc (lpstrFile);
    fError = FALSE;

errRtn:
    if (fh)
    _lclose(fh);

    if (lpFileData)
    GlobalUnlock(hFileData);

    if (fError) {
        if (hdata)
            GlobalFree(hdata);

        if (aFileName)
            DeleteAtom(aFileName);

    if (hFileData)
        GlobalFree(hFileData);
    }

    return lpembed;
}

/* EmbDelete() - Deallocate the pseudo-embedded file.
 */
void FAR EmbDelete(LPEMBED lpembed) {
    HANDLE  hdata;

    if (!lpembed)
        return ;

    if (lpembed->lpLinkObj) {
        EmbRead (lpobj[CONTENT]);
        EmbDeleteLinkObject (lpembed);
    }
    else {
        /* If the task is active, there's nothing we can do */
#ifdef TOOLHELPER
        if (lpembed->hSvrInst) 
            TermToolHelp(lpembed);
#endif
    }

    if (lpembed->aFileName) {
        DeleteAtom(lpembed->aFileName);
        lpembed->aFileName = NULL;
    }

    if (lpembed->aTempName) {
        DeleteAtom(lpembed->aTempName);
        lpembed->aTempName = NULL;
    }

    if (lpembed->hContents) {
        GlobalFree(lpembed->hContents);
        lpembed->dwSize    = 0;
        lpembed->hContents = NULL;
    }

    GlobalUnlock(hdata = lpembed->hdata);
    GlobalFree(hdata);
}

/* EmbDraw() - Draw the pseudo-embedded object.
 *
 * Note:  This drawing is DESCRIPTION-ONLY.
 */
void FAR EmbDraw(LPEMBED lpembed, HDC hdc, LPRECT lprc, BOOL fFocus) {
    RECT    rcFocus;
    char    szEmbedFile[CBMESSAGEMAX];
    char    szFileName[CBPATHMAX];
    char    szMessage[CBMESSAGEMAX + CBPATHMAX];

    if (GetAtomName(lpembed->aFileName, szFileName, CBPATHMAX)
     && LoadString(hInst, IDS_EMBEDFILE, szEmbedFile, CBMESSAGEMAX)) {

        Normalize(szFileName);
        wsprintf(szMessage, szEmbedFile, (LPSTR)szFileName);

        DrawText(hdc, szMessage, -1, lprc,
                 DT_NOPREFIX | DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        if (fFocus) {
            rcFocus = *lprc;
            DrawText(hdc, szMessage, -1, &rcFocus, DT_CALCRECT
                   | DT_NOPREFIX | DT_LEFT | DT_TOP | DT_SINGLELINE);
            OffsetRect(&rcFocus, (lprc->left + lprc->right - rcFocus.right) / 2,
                                 (lprc->top + lprc->bottom - rcFocus.bottom) / 2);
            DrawFocusRect(hdc, &rcFocus);
        }
    }
}

/* EmbPaste() - Paste an embedded object if from the file manager.
 */
LPEMBED FAR EmbPaste(void) {
    HANDLE  hdata;
    LPEMBED lpemb = NULL;
    LPSTR   lpdata;
    char    szFileName[CBPATHMAX];

    if (IsClipboardFormatAvailable(vcfFileName)) {
        OpenClipboard(hwndFrame);
        if ((hdata = GetClipboardData(vcfFileName))
         && (lpdata = GlobalLock(hdata))) {
            lstrcpy(szFileName, lpdata);
            GlobalUnlock(hdata);
        }
        CloseClipboard();

        if (*szFileName)
            lpemb = EmbCreate(szFileName);
    }
    return lpemb;
}

/* EmbReadFromNative() - Reads a pseudo-embedded object from memory.
 *
 * Notes:  This function is called by GetNative().
 */
LPEMBED FAR EmbReadFromNative(LPSTR FAR *lplpstr) {
    BOOL    fError = TRUE;
    DWORD   dwSize;
    HANDLE  hData = NULL;
    LPEMBED lpembed = NULL;
    LPSTR   lpData = NULL;
    char    szFileName[CBPATHMAX];

    MemRead(lplpstr, (LPSTR)&dwSize, sizeof(dwSize));
    MemRead(lplpstr, (LPSTR)szFileName, dwSize);
    MemRead(lplpstr, (LPSTR)&dwSize, sizeof(dwSize));

    if (!(lpembed = EmbCreate(NULL))
     || !(hData = GlobalAlloc(GMEM_MOVEABLE, dwSize))
     || !(lpData = GlobalLock(hData)))
        goto errRtn;

    MemRead(lplpstr, (LPSTR)lpData, dwSize);

    lpembed->aFileName   = AddAtom(szFileName);
    lpembed->dwSize      = dwSize;
    lpembed->hContents   = hData;
    lpembed->bOleSvrFile = IsOleServerDoc (szFileName);
    fError = FALSE;

errRtn:
    if (lpData)
        GlobalUnlock(hData);

    if (fError) {
        if (hData)
            GlobalFree(hData);

        if (lpembed) {
            EmbDelete(lpembed);
            lpembed = NULL;
        }
    }

    return lpembed;
}

/* EmbWriteToNative() - Used to save pseudo-embed to memory.
 *
 * Note:  This function is called by GetNative().
 */
DWORD FAR EmbWriteToNative(LPEMBED lpembed, LPSTR FAR *lplpstr) {
    BOOL    fError = TRUE;
    DWORD   cBytes = 0;
    DWORD   dwSize;
    HANDLE  hData = NULL;
    LPSTR   lpData = NULL;
    LPSTR   lpFileData = NULL;
    char    szFileName[CBPATHMAX];
    int     fhTemp = -1;

    if (!GetAtomName(lpembed->aFileName, szFileName, CBPATHMAX))
        goto errRtn;

    if (!lplpstr)
        cBytes = lstrlen(szFileName) + 1 + sizeof(dwSize);
    else {
        dwSize = lstrlen(szFileName) + 1;
        MemWrite(lplpstr, (LPSTR)&dwSize, sizeof(dwSize));
        MemWrite(lplpstr, (LPSTR)szFileName, dwSize);
    }

    /* Read from memory if it's there; otherwise, it's executing */
    if (lpembed->hContents) {
        cBytes += sizeof(lpembed->dwSize) + lpembed->dwSize;

        if (lplpstr) {
            if (!(lpFileData = GlobalLock(lpembed->hContents)))
                goto errRtn;

            MemWrite(lplpstr, (LPSTR)&(lpembed->dwSize), sizeof(lpembed->dwSize));
            MemWrite(lplpstr, (LPSTR)lpFileData, lpembed->dwSize);
        }
    } else {
        
#ifdef OLD      
        if (!lplpstr) {
            if ((lpembed->hSvrInst || lpembed->lpLinkObj)  && !fInvisible ) {
                char    szMessage[CBMESSAGEMAX];
                
                /* Object being edited, snapshot current contents? */
                LoadString(hInst, IDS_ASKCLOSETASK, szMessage, CBMESSAGEMAX);
                BringWindowToTop (hwndFrame);
                switch (MessageBoxAfterBlock (hwndError, szMessage, 
                                    szAppName, MB_OKCANCEL)) {
                    case IDOK:
                        break;
                    case IDCANCEL:
                        return -1L;
                }
            }
        }
#endif

        if (!GetAtomName(lpembed->aTempName, szFileName, CBPATHMAX))
            goto errRtn;
        
        if ((fhTemp = _lopen(szFileName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
            goto errRtn;

        dwSize = GetFileLength(fhTemp);

        if (!lplpstr)
            cBytes += sizeof(dwSize) + dwSize;
        else {
            char huge *hplpstr;

            MemWrite(lplpstr, (LPSTR)&dwSize, sizeof(dwSize));

            /* Read possibly > 64K */
            lread(fhTemp, *lplpstr, dwSize);

            /* Increment the pointer being read into */
            hplpstr = *lplpstr;
            hplpstr += dwSize;
            *lplpstr = hplpstr;
        }
    }

    fError = FALSE;

errRtn:
    if (fhTemp >= 0) {
        _lclose(fhTemp);
        if (!fError && lplpstr && !(lpembed->hTask || lpembed->lpLinkObj))
            DosDelete(szFileName);
    }
    
    if (lpData)
        GlobalUnlock(hData);
    if (hData)
        GlobalFree(hData);
    if (lpFileData)
        GlobalUnlock(lpembed->hContents);

    return cBytes;
}

/* EmbWriteToFile() - Used to save pseudo-embed to a file.
 *
 * Note:  This function is called by File Export...
 */
void FAR EmbWriteToFile(LPEMBED lpembed, int fh) {
    BOOL    fError = TRUE;
    DWORD   dwSize;
    HANDLE  hData = NULL;
    LPSTR   lpData = NULL;
    LPSTR   lpFileData = NULL;
    char    szTempName[CBPATHMAX];
    int     fhTemp = -1;

    /* Read from memory if it's there */
    if (lpembed->hContents) {

        if (!(lpFileData = GlobalLock(lpembed->hContents)))
            goto errRtn;

        if (lwrite(fh, lpFileData, lpembed->dwSize) != lpembed->dwSize)
            goto errRtn;

    /* otherwise, it is/was executing */
    } else {
        if (lpembed->hTask && !fInvisible) {
            /* Object being edited, snapshot current contents? */
            LoadString(hInst, IDS_ASKCLOSETASK, szMessage, CBMESSAGEMAX);
            BringWindowToTop (hwndFrame);
            switch (MessageBoxAfterBlock (hwndError, szMessage, 
                            szAppName, MB_OKCANCEL)) {
                case IDOK:
                    break;
                case IDCANCEL:
                    return;
            }
        }

        if (!GetAtomName(lpembed->aTempName, szTempName, CBPATHMAX)
         || (fhTemp = _lopen(szTempName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
            goto errRtn;

        dwSize = GetFileLength(fhTemp);
        while (dwSize && !(hData = GlobalAlloc(GMEM_MOVEABLE, dwSize)))
            dwSize = dwSize >> 1;

        if (!dwSize || !(lpData = GlobalLock(hData)))
            goto errRtn;

        while (dwSize) {
            dwSize = lread(fhTemp, lpData, dwSize);
            if (dwSize)
                lwrite(fh, lpData, dwSize);
        }
    }
    fError = FALSE;

errRtn:
    if (fhTemp >= 0) {
        _lclose(fhTemp);
        if (!fError && !lpembed->hTask)
            DosDelete(szFileName);
    }
    if (lpData)
        GlobalUnlock(hData);
    if (hData)
        GlobalFree(hData);
    if (lpFileData)
        GlobalUnlock(lpembed->hContents);
}

/* ReplaceExtension() - Replaces the extension of the temp file.
 *
 * This routine ensures that the temp file has the same extension as the
 * original file, so that the ShellExecute() will load the same file.
 */
void ReplaceExtension(LPSTR lpstrTempFile, LPSTR lpstrOrigFile) {
    LPSTR   lpstrBack = NULL;

    /* Get temp file extension */
    while (*lpstrTempFile) {
        if (*lpstrTempFile == '\\')
            lpstrBack = lpstrTempFile;
        lpstrTempFile = AnsiNext(lpstrTempFile);
    }
    while (lpstrBack && *lpstrBack && *lpstrBack != '.')
        lpstrBack = AnsiNext(lpstrBack);

    if (lpstrBack && *lpstrBack)
        lpstrTempFile = AnsiNext(lpstrBack);

    /* Get original file extension */
    while (*lpstrOrigFile) {
        if (*lpstrOrigFile == '\\')
            lpstrBack = lpstrOrigFile;
        lpstrOrigFile = AnsiNext(lpstrOrigFile);
    }
    while (lpstrBack && *lpstrBack && *lpstrBack != '.')
        lpstrBack = AnsiNext(lpstrBack);

    if (lpstrBack && *lpstrBack) {
        lpstrOrigFile = AnsiNext(lpstrBack);

        /* Move the extension on over */
        lstrcpy(lpstrTempFile, lpstrOrigFile);
    } else  /* Wipe out the extension altogether */
        *lpstrTempFile = 0;
}

/* GetFileLength() - Obtain the size of the temporary file used.
 *
 * Returns:         The length of the file in bytes.
 * Side effects:    Resets fh to the beginning of the file.
 */
DWORD GetFileLength(int fh) {
    DWORD   dwSize;

    dwSize = _llseek(fh, 0L, 2);
    _llseek(fh, 0L, 0);
    return dwSize;
}

#ifdef TOOLHELPER
/* THCallBack() - Call back for ToolHelper.
 */
BOOL FAR PASCAL THCallBack(WORD wID, DWORD dwData) {
    switch (wID) {
        case NFY_STARTTASK:
            if (lpobj && (!((LPEMBED)lpobj[CONTENT])->hTask))
                ((LPEMBED)lpobj[CONTENT])->hTask = GetCurrentTask();
            break;

        case NFY_EXITTASK:
            if ((LPEMBED)lpobj[CONTENT]) {
                if (GetCurrentTask() == ((LPEMBED)lpobj[CONTENT])->hTask) {
                    if (((LPEMBED)lpobj[CONTENT])->hSvrInst) {
                        PostMessage(hwndFrame, WM_READEMBEDDED, 0, 0L);
                        ((LPEMBED)lpobj[CONTENT])->hSvrInst = NULL;
                    }
                }
            }
            
        default:
            break;
    }
    return FALSE;
}

/* EmbRead() - Reads the contents back when the task has terminated.
 */
void FAR EmbRead(LPEMBED lpembed) {
    BOOL    fError = TRUE;
    DWORD   dwSize;
    HANDLE  hFileData = NULL;
    LPSTR   lpFileData = NULL;
    char    szTempFileName[CBPATHMAX];
    int     fhTemp = -1;

    if (!lpembed || !lpembed->aTempName)
        return;
    
    if (!GetAtomName(lpembed->aTempName, szTempFileName, CBPATHMAX))
        return;

    if ((fhTemp = _lopen(szTempFileName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
        goto errRtn;

    dwSize = GetFileLength(fhTemp);

    if (!(hFileData = GlobalAlloc(GMEM_MOVEABLE, dwSize))
     || !(lpFileData = GlobalLock(hFileData))
     || (lread(fhTemp, lpFileData, dwSize) != dwSize))
        goto errRtn;

    DeleteAtom(lpembed->aTempName);
    lpembed->aTempName  = 0;
    lpembed->dwSize     = dwSize;
    lpembed->hContents  = hFileData;
    lpembed->hTask      = NULL;
    lpembed->hSvrInst   = NULL;

    fError = FALSE;

errRtn:
    if (fhTemp >= 0) {
        _lclose(fhTemp);
        if (!fError)
            DosDelete(szTempFileName);
    }
    if (lpFileData)
        GlobalUnlock(hFileData);
    if (fError & hFileData)
        GlobalFree(hFileData);
}

void InitToolHelp(HANDLE hInst) {
    lpfnTHCallBack = (LPFNNOTIFYCALLBACK)MakeProcInstance(THCallBack, hInst);
    NotifyRegister(NULL, lpfnTHCallBack, NF_NORMAL);
}

void TermToolHelp(LPEMBED lpembed) {
    if (lpembed->hSvrInst) {
        //!!! Some how we have to cleanly unload the app. FreeModule is no no
        
        // If THCallback() got NFY_EXITTASK, then it would have set hSvrInst 
        // to NULL, and also would have done EmbRead()

        if (lpembed->hSvrInst) {
            if (pty[CONTENT] == PEMBED)         
                EmbRead (lpobj[CONTENT]);
        }

        lpembed->hSvrInst = NULL;
    }
    
    NotifyUnRegister(NULL);
    FreeProcInstance(lpfnTHCallBack);
    lpfnTHCallBack = NULL;
    lpembed->hTask = NULL;
}
#endif


BOOL FAR PASCAL GetTaskWndProc (HWND hwnd, DWORD lParam) {
    if (IsWindowVisible (hwnd)) {
        hTaskWnd = hwnd;
        return FALSE;
    }
    
    return TRUE;
}


BOOL EmbDoVerb (LPEMBED lpembed, WORD wVerb) {

    if (wVerb == IDD_PLAY)  {
        if (EmbError(OleActivate (lpembed->lpLinkObj, OLEVERB_PRIMARY, TRUE,
                        TRUE, NULL, NULL)))
            return FALSE;
    }
    else {
        // it must be verb IDD_EDIT
        if (EmbError(OleActivate (lpembed->lpLinkObj, OLEVERB_CONNECT, TRUE,
                        TRUE, NULL, NULL)))
            return FALSE;
    }
    
    WaitForObject (lpembed->lpLinkObj);

    if (bOleReleaseError != OLE_OK) {
        bOleReleaseError = OLE_OK;
        return FALSE;
    }
    
    // if the verb is IDD_PLAY then we need not do any more
    if (wVerb == IDD_PLAY)
        return TRUE;
    
    // If the verb is IDD_EDIT, then we must show the server, and we will do
    // that by calling server's show method

    if (EmbError ((*(lpembed->lpLinkObj)->lpvtbl->Show)
                        (lpembed->lpLinkObj, TRUE)))
        return FALSE;
    
    WaitForObject (lpembed->lpLinkObj);
    
    if (bOleReleaseError != OLE_OK) {
        bOleReleaseError = OLE_OK;
        return FALSE;
    }
    
    return TRUE;
}


BOOL EmbActivateThroughOle (LPEMBED lpembed, LPSTR lpdocname, WORD wVerb) {
    
    bOleReleaseError = OLE_OK;
    
    if (!(lpembed->lpclient = PicCreateClient (EmbCallBack, &embClivtbl)))
        return FALSE;
    
    if (EmbError (OleCreateLinkFromFile (szProtocol, lpembed->lpclient, NULL, 
                    lpdocname, NULL, lhcdoc, szCaption[CONTENT], 
                    &lpembed->lpLinkObj, olerender_none, 0)))
        return  FALSE;
    
    WaitForObject (lpembed->lpLinkObj);
    
    if (bOleReleaseError == OLE_OK) {
        if (fEmbObjectOpen = EmbDoVerb (lpembed, wVerb))
            return TRUE;
    }
    
    EmbDeleteLinkObject (lpembed);
    return FALSE;       
}


/* EmbCallBack() - Routine that OLE client DLL calls when events occur.
 */

int FAR PASCAL EmbCallBack(LPOLECLIENT lpclient, OLE_NOTIFICATION flags,
            LPOLEOBJECT lpObject) {
    switch (flags) {
        case OLE_CLOSED:
        case OLE_SAVED:
        case OLE_CHANGED: 
            break;

        case OLE_RELEASE: 
            if (cEmbWait) 
                --cEmbWait;

            bOleReleaseError = OleQueryReleaseError(lpObject);
            break;
            
        default:
            break;
    }
    
    return 0;       
}



void FAR EmbDeleteLinkObject (LPEMBED lpembed) {
    
    bOleReleaseError = OLE_OK;
    
    if (!lpembed->lpLinkObj)
        return;
    
    WaitForObject (lpembed->lpLinkObj);
    if (!EmbError(OleDelete (lpembed->lpLinkObj)))
        WaitForObject (lpembed->lpLinkObj);
    
    lpembed->lpLinkObj = NULL;
        
    if (lpembed->lpclient) {
        DWORD dwRet;
        
        if (dwRet = GlobalHandle (SELECTOROF(lpembed->lpclient))) {
            GlobalUnlock(LOWORD(dwRet));
            GlobalFree(LOWORD(dwRet));
        }
        
        lpembed->lpclient = NULL;
    }
    
    fEmbObjectOpen = FALSE;
    bOleReleaseError = OLE_OK;
}


BOOL EmbError (OLESTATUS retval) {
    
    switch (retval) {
        case OLE_WAIT_FOR_RELEASE:
            cEmbWait++;
            
        case OLE_OK:
            return FALSE;
            
        default:
            return TRUE;
    }
}
