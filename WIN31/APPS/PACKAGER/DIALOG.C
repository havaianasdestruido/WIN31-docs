/* dialog.c - Handles the Windows 3.1 common dialogs.
 *
 * Created by Microsoft Corporation.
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

/* Include Files */
#include <windows.h>
#include <commdlg.h>
#include "olerc.h"      /* String table constants */
#include "register.h"       /* Class registration library */
#include "dialog.h"

/* Standard file dialog variables */
char            szCustFilterSpec[CBFILTERMAX];
char            szDefExtension[CBMESSAGEMAX];
char            szFileName[CBPATHMAX];
char            szFilterSpec[CBFILTERMAX];
char            szLastDir[CBPATHMAX];
char            szLinkCaption[CBMESSAGEMAX];
char            szTemplateName[CBPATHMAX];
char            szImportFile[CBMESSAGEMAX];
char            szExportFile[CBMESSAGEMAX];
OPENFILENAME    OFN;

void AddExtension(LPOPENFILENAME lpOFN);

/* OfnInit() - Initializes the standard file dialog OFN structure.
 */
void OfnInit(HANDLE hInst) {
    LPSTR lpstr;

    OFN.lStructSize         = sizeof(OPENFILENAME);
    OFN.hInstance           = hInst;
    OFN.nMaxCustFilter      = CBFILTERMAX;
    OFN.nMaxFile            = CBPATHMAX;
    OFN.lCustData           = NULL;
    OFN.lpfnHook            = NULL;
    OFN.lpTemplateName      = NULL;
    OFN.lpstrFileTitle      = NULL;

    LoadString(hInst, IDS_IMPORTFILE, szImportFile, CBMESSAGEMAX);
    LoadString(hInst, IDS_EXPORTFILE, szExportFile, CBMESSAGEMAX);
    LoadString(hInst, IDS_CHANGELINK, szLinkCaption, CBMESSAGEMAX);
    LoadString(hInst, IDS_ALLFILTER,  szFilterSpec, CBMESSAGEMAX);

    /* Construct the all filter string */
    lpstr = (LPSTR)szFilterSpec;
    lpstr += lstrlen(lpstr) + 1;

    lstrcpy(lpstr, "*.*");
    lpstr += lstrlen(lpstr) + 1;
    *lpstr = 0;
}

/* OfnGetName() - Calls the standard file dialogs to get a file name
 */
BOOL OfnGetName(HWND hwnd, WORD msg) {
    OFN.hwndOwner               = hwnd;
    OFN.nFilterIndex        = 1;
    OFN.lpstrCustomFilter       = (LPSTR)szCustFilterSpec;
    OFN.lpstrDefExt             = NULL;
    OFN.lpstrFile               = (LPSTR)szFileName;
    OFN.lpstrFilter             = (LPSTR)szFilterSpec;
    OFN.lpstrInitialDir         = (LPSTR)szLastDir;
    OFN.Flags                   = OFN_HIDEREADONLY;
    Normalize(szFileName);

    switch (msg) {
        case IDM_IMPORT:
            OFN.lpstrTitle      = (LPSTR)szImportFile;
            OFN.Flags          |= OFN_FILEMUSTEXIST;
            return GetOpenFileName((LPOPENFILENAME)&OFN);
            break;

        case IDM_EXPORT:
            OFN.lpstrTitle      = (LPSTR)szExportFile;
            OFN.Flags          |= OFN_PATHMUSTEXIST;
            return GetSaveFileName((LPOPENFILENAME)&OFN);
            break;

        default:
            break;
    }
    return FALSE;
}

/* OfnGetNewLinkName() - Sets up the "Change Link..." dialog box
 */
HANDLE FAR OfnGetNewLinkName(HWND hwnd, HANDLE hData) {
    BOOL    fSuccess    = FALSE;
    HANDLE  hData2      = NULL;
    HANDLE  hData3      = NULL;
    LPSTR   lpData2     = NULL;
    LPSTR   lpstrData   = NULL;
    LPSTR   lpstrFile   = NULL;
    LPSTR   lpstrLink   = NULL;
    LPSTR   lpstrPath   = NULL;
    LPSTR   lpstrTemp   = NULL;
    char    szDocFile[CBPATHMAX];
    char    szDocPath[CBPATHMAX];
    char    szServerFilter[4*CBPATHMAX]; 
                // this may have to GlobalAlloc(), if a class supports 
                // multiple extensions, like Pbrush then we could be in 
                // trouble. I covered PBRUSH case by making array size 256

    /* Get the link information */
    if (!(lpstrData = GlobalLock(hData)))
        goto Error;

    /* Figure out the link's path name and file name */
    lpstrTemp = lpstrData;
    while (*lpstrTemp++);
    lpstrPath = lpstrFile = lpstrTemp;
    while (*(lpstrTemp = AnsiNext(lpstrTemp)))
        if (*lpstrTemp == '\\')
            lpstrFile = lpstrTemp + 1;

    /* Copy the document name */
    lstrcpy(szDocFile, lpstrFile);
    *(lpstrFile - 1) = 0;

    /* Copy the path name */
    lstrcpy(szDocPath, ((lpstrPath != lpstrFile) ? lpstrPath : ""));

    /* If no directory, be sure the path points to the root */
    if (lstrlen(szDocPath) == 2)
        lstrcat(szDocPath, "\\");

    if (lpstrPath != lpstrFile)                 /* Restore the backslash */
        *(lpstrFile - 1) = '\\';
    while (*lpstrFile != '.' && *lpstrFile)     /* Get the extension */
    lpstrFile++;

    /* Make a filter that respects the link's class name */
    OFN.hwndOwner           = hwnd;
    OFN.nFilterIndex        = RegMakeFilterSpec(lpstrData, lpstrFile, szServerFilter);
    OFN.lpstrDefExt         = NULL;
    OFN.lpstrFile           = (LPSTR)szDocFile;
    OFN.lpstrFilter         = (LPSTR)szServerFilter;
    OFN.lpstrInitialDir     = (LPSTR)szDocPath;
    OFN.lpstrTitle          = (LPSTR)szLinkCaption;
    OFN.lpstrCustomFilter   = (LPSTR)szCustFilterSpec;
    OFN.Flags               = OFN_HIDEREADONLY | OFN_FILEMUSTEXIST;

    /* If we get a file... */
    if (GetOpenFileName((LPOPENFILENAME)&OFN)) {
        if (!(hData2 = GlobalAlloc(GMEM_DDESHARE | GMEM_ZEROINIT, CBPATHMAX * 2))
         || !(lpstrLink = lpstrTemp = GlobalLock(hData2)))
            goto Error;

        /* ...add on the correct extension */
        AddExtension(&OFN);

        /* ... copy the server name */
        while (*lpstrTemp++ = *lpstrData++);

        /* ... copy the document name */
        lstrcpy(lpstrTemp, szDocFile);
        lpstrTemp += lstrlen(lpstrTemp) + 1;
        lpstrData += lstrlen(lpstrData) + 1;

        /* ... copy the item name */
        while (*lpstrTemp++ = *lpstrData++);
        *lpstrTemp = 0;

        /* ... and compress the memory block to minimal size */
    GlobalUnlock(hData2);
        hData3 = GlobalReAlloc(hData2, (DWORD)(lpstrTemp - lpstrLink + 1), 0);

    if (!hData3)
        hData3 = hData2;

    fSuccess = TRUE;
    }

Error:
    if (!fSuccess) {
        if (lpstrLink)
            GlobalUnlock(hData2);
        if (hData2)
            GlobalFree(hData2);
        hData3 = NULL;
    }

    if (lpstrData)
        GlobalUnlock(hData);

    return hData3;
}

/* Normalize() - Removes the path specification from the file name.
 *
 * Note:  It isn't possible to get "<drive>:<filename>" as input because
 *        the path received will always be fully qualified.
 */
void FAR Normalize(LPSTR lpstrFile) {
    LPSTR   lpstrBackslash  = NULL;
    LPSTR   lpstrTemp       = lpstrFile;

    while (*lpstrTemp) {
        if (*lpstrTemp == '\\')
            lpstrBackslash = lpstrTemp;

        lpstrTemp = AnsiNext(lpstrTemp);
    }
    if (lpstrBackslash)
        lstrcpy(lpstrFile, lpstrBackslash + 1);
}

/* AddExtension() - Adds the extension corresponding to the filter dropdown.
 */
void AddExtension(LPOPENFILENAME lpOFN) {
    /* If the user didn't specify an extension, use the default */
    if (lpOFN->nFileExtension == lstrlen(lpOFN->lpstrFile)
     && lpOFN->nFilterIndex) {
        LPSTR   lpstrFilter = (LPSTR)lpOFN->lpstrFilter;

        /* Skip to the appropriate filter */
        while (*lpstrFilter && --lpOFN->nFilterIndex) {
            while (*lpstrFilter++) ;
            while (*lpstrFilter++) ;
        }

        /* If we got to the filter, retrieve the extension */
        if (*lpstrFilter) {
            while (*lpstrFilter++) ;
            lpstrFilter++;

            /* Copy the extension */
            if (lpstrFilter[1] != '*')
                lstrcat(lpOFN->lpstrFile, lpstrFilter);
        }
    }
}
