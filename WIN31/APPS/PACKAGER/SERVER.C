/* server.c - This module contains the OLE server worker/public routines.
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
#define SERVERONLY
#define STREAM                  /* For MemRead() and MemWrite() */
#include <windows.h>
#include <stdio.h>
#include <ole.h>
#include "cmdlink.h"
#include "dialog.h"
#include "dialogs.h"
#include "embed.h"
#include "icon.h"
#include "olerc.h"
#include "packager.h"
#include "pane.h"
#include "picture.h"
#include "register.h"
#include "server.h"
#include "virtable.h"

/* This server only supports one document per instance.  The items are
 * just rectangles over the document, possibly overlapping.
 */
BOOL            vfServer = FALSE;       /* Is the server loaded? */
BOOL            fDocExists = FALSE;   
OLESERVERDOCVTBL vdocvtbl;              /* Document virtual table */
OLEOBJECTVTBL   vitemvtbl;              /* Item virtual table */
OLESERVERVTBL   vsrvrvtbl;              /* Server virtual table */
HANDLE          hServer = NULL;         /* Handle to server memory block */
LPSAMPSRVR      vlpsrvr = NULL;         /* Pointer to OLE server memory */
LPSAMPDOC       vlpdoc = NULL;          /* Pointer to current OLE document */
LPSAMPITEM      vlpitem[CITEMSMAX];     /* Pointers to active OLE items */
int             cItems = 0;             /* Number of active OLE items */

char            szClip[] = "Clipboard";
char            szContent[CBMESSAGEMAX];
char            szAppearance[CBMESSAGEMAX];
char            szDummy[CBSHORTSTRING];

extern LHCLIENTDOC lhClipDoc;           /* clipboard doc handle */
extern BOOL     fDocCleared;

/* Fix the menus for the embedded instance */
#define ChangeMenuItem(id, idnew, sz) \
    ModifyMenu(hMenu, id, MF_BYCOMMAND | MF_STRING, idnew, sz)

/* Function prototypes */
LPSAMPITEM AddItem(LPSAMPITEM lpitem);
BOOL    DeleteItem(LPSAMPITEM lpitem);
int     FindItem(LPSAMPITEM lpitem);
BOOL    SendItemChangeMsg(LPSAMPITEM lpitem, WORD options);

/************ Server initialization and termination routines **********/
/* InitServer() - Initializes the OLE server
 */
BOOL FAR InitServer(HANDLE hInst) {
    /* Allocate the server block */
    if (!(hServer = LocalAlloc(LMEM_MOVEABLE | LMEM_ZEROINIT, sizeof(PBSRVR)))
     || !(vlpsrvr = (LPSAMPSRVR)LocalLock(hServer)))
        goto errRtn;

    /* Initialize the server, document, and item virtual tables */
    vsrvrvtbl.Open              = MakeProcInstance(SrvrOpen, hInst);
    vsrvrvtbl.Create            = MakeProcInstance(SrvrCreate, hInst);
    vsrvrvtbl.CreateFromTemplate = MakeProcInstance(SrvrCreateFromTemplate, hInst);
    vsrvrvtbl.Edit              = MakeProcInstance(SrvrEdit, hInst);
    vsrvrvtbl.Exit              = MakeProcInstance(SrvrExit, hInst);
    vsrvrvtbl.Release           = MakeProcInstance(SrvrRelease, hInst);
    vsrvrvtbl.Execute           = MakeProcInstance(SrvrExecute, hInst); 

    vdocvtbl.Save               = MakeProcInstance(DocSave, hInst);
    vdocvtbl.Close              = MakeProcInstance(DocClose, hInst);
    vdocvtbl.SetHostNames       = MakeProcInstance(DocSetHostNames, hInst);
    vdocvtbl.SetDocDimensions   = MakeProcInstance(DocSetDocDimensions,hInst);
    vdocvtbl.GetObject          = MakeProcInstance(DocGetObject, hInst);
    vdocvtbl.Release            = MakeProcInstance(DocRelease, hInst);
    vdocvtbl.SetColorScheme     = MakeProcInstance(DocSetColorScheme, hInst);
    vdocvtbl.Execute            = MakeProcInstance(DocExecute, hInst);



    vitemvtbl.QueryProtocol     = (LPVOID (FAR PASCAL *)(LPOLEOBJECT, LPSTR))
                          MakeProcInstance((FARPROC)ItemQueryProtocol, hInst);
    vitemvtbl.Release           = MakeProcInstance(ItemDelete, hInst);
    vitemvtbl.Show              = MakeProcInstance(ItemShow, hInst);
    vitemvtbl.DoVerb            = MakeProcInstance(ItemDoVerb, hInst);
    vitemvtbl.GetData           = MakeProcInstance(ItemGetData, hInst);
    vitemvtbl.SetData           = MakeProcInstance(ItemSetData, hInst);
    vitemvtbl.SetTargetDevice   = MakeProcInstance(ItemSetTargetDevice,hInst);
    vitemvtbl.SetBounds         = MakeProcInstance(ItemSetBounds, hInst);
    vitemvtbl.EnumFormats       = MakeProcInstance(ItemEnumFormats, hInst);
    vitemvtbl.SetColorScheme    = MakeProcInstance(ItemSetColorScheme, hInst);


    /* Try to register the server */
    vlpsrvr->olesrvr.lpvtbl = &vsrvrvtbl;
    if (Error(OleRegisterServer((LPSTR)szAppClassName, (LPOLESERVER)vlpsrvr,
                      (LONG FAR *)&vlpsrvr->lhsrvr, hInst, OLE_SERVER_MULTI)))
        goto errRtn;

    /* Initialize the client name */
    lstrcpy(szClientName, "");
    return TRUE;

errRtn:
    ErrorMessage(E_FAILED_TO_REGISTER_SERVER);

    /* If we failed, clean up */
    if (vlpsrvr) {
        LocalUnlock(hServer);
        vlpsrvr = NULL;
    }

    if (hServer)
        LocalFree(hServer);

    hServer = NULL;
    return FALSE;
}

/* EndServer() - Terminate the OLE server (free the virtual tables).
 */
void FAR EndServer(void) {

    /* Server virtual table */
    if (vsrvrvtbl.Open)
        FreeProcInstance(vsrvrvtbl.Open);
    if (vsrvrvtbl.Create)
        FreeProcInstance(vsrvrvtbl.Create);
    if (vsrvrvtbl.CreateFromTemplate)
        FreeProcInstance(vsrvrvtbl.CreateFromTemplate);
    if (vsrvrvtbl.Edit)
        FreeProcInstance(vsrvrvtbl.Edit);
    if (vsrvrvtbl.Exit)
        FreeProcInstance(vsrvrvtbl.Exit);
    if (vsrvrvtbl.Release)
        FreeProcInstance(vsrvrvtbl.Release);
    if (vsrvrvtbl.Execute)
        FreeProcInstance(vsrvrvtbl.Execute);
    
    /* Document virtual table */
    if (vdocvtbl.Save)
        FreeProcInstance(vdocvtbl.Save);
    if (vdocvtbl.Close)
        FreeProcInstance(vdocvtbl.Close);
    if (vdocvtbl.SetHostNames)
        FreeProcInstance(vdocvtbl.SetHostNames);
    if (vdocvtbl.SetDocDimensions)
        FreeProcInstance(vdocvtbl.SetDocDimensions);
    if (vdocvtbl.GetObject)
        FreeProcInstance(vdocvtbl.GetObject);
    if (vdocvtbl.Release)
        FreeProcInstance(vdocvtbl.Release);
    if (vdocvtbl.SetColorScheme)
        FreeProcInstance(vdocvtbl.SetColorScheme);
    if (vdocvtbl.Execute)
        FreeProcInstance(vdocvtbl.Execute);

    /* Item virtual table */
    if (vitemvtbl.QueryProtocol)
        FreeProcInstance(vitemvtbl.QueryProtocol);
    if (vitemvtbl.Release)
        FreeProcInstance(vitemvtbl.Release);
    if (vitemvtbl.Show)
        FreeProcInstance(vitemvtbl.Show);
    if (vitemvtbl.DoVerb)
        FreeProcInstance(vitemvtbl.DoVerb);
    if (vitemvtbl.GetData)
        FreeProcInstance(vitemvtbl.GetData);
    if (vitemvtbl.SetData)
        FreeProcInstance(vitemvtbl.SetData);
    if (vitemvtbl.SetTargetDevice)
        FreeProcInstance(vitemvtbl.SetTargetDevice);
    if (vitemvtbl.SetBounds)
        FreeProcInstance(vitemvtbl.SetBounds);
    if (vitemvtbl.EnumFormats)
        FreeProcInstance(vitemvtbl.EnumFormats);
    if (vitemvtbl.SetColorScheme)
        FreeProcInstance(vitemvtbl.SetColorScheme);
}


/* DeleteServer() - Revokes the OLE server.
 */
void DeleteServer(LPSAMPSRVR lpsrvr) {
    if (vfServer) {
        vfServer = FALSE;
        OleRevokeServer(lpsrvr->lhsrvr);
    }
}

/* DestroyServer() - Deallocates the OLE server.
 */
void DestroyServer(void) {
    if (hServer) {
        /* Release the server virtual table and info */
        LocalUnlock(hServer);
        LocalFree(hServer);
        hServer = NULL;

        /* Destroy the window only when we're all through */
        DestroyWindow(hwndFrame);
        vfServer = FALSE;
    }
}

/********************* Document support functions ********************/
/* InitDoc() - Initialize and register the document with the OLE library.
 */
LPSAMPDOC InitDoc(LPSAMPSRVR lpsrvr, LHSERVERDOC lhdoc, LPSTR lptitle) {
    HANDLE      hdoc = NULL;
    LPSAMPDOC   lpdoc = NULL;

    if (!(hdoc = LocalAlloc(LMEM_MOVEABLE | LMEM_ZEROINIT, sizeof(PBDOC)))
     || !(lpdoc = (LPSAMPDOC)LocalLock(hdoc)))
        goto errRtn;

    if (!lhdoc) {
        if (Error(OleRegisterServerDoc(lpsrvr->lhsrvr, lptitle,
            (LPOLESERVERDOC)lpdoc, (LHSERVERDOC FAR *)&lpdoc->lhdoc)))
            goto errRtn;
    } else
        lpdoc->lhdoc = lhdoc;

    lpdoc->hdoc = hdoc;
    lpdoc->aName = GlobalAddAtom(lptitle);
    lpdoc->oledoc.lpvtbl = &vdocvtbl;

    fDocExists  = TRUE;
    fDocCleared = FALSE;
    return lpdoc;

errRtn:
    ErrorMessage(E_FAILED_TO_REGISTER_DOCUMENT);

    /* Clean up */
    if (lpdoc)
        LocalUnlock(hdoc);

    if (hdoc)
        LocalFree(hdoc);

    return NULL;
}

/* DeleteDoc() - Notify the OLE library that the document is to be deleted.
 */
void FAR DeleteDoc(LPSAMPDOC lpdoc) {
    if (fOleClosed)
        SendDocChangeMsg(lpdoc, OLE_CLOSED);

    OleRevokeServerDoc(lpdoc->lhdoc);
}

/* ChangeDocName() - Notify the OLE library that the document name is changing.
 */
void FAR ChangeDocName(LPSAMPDOC FAR *lplpdoc, LPSTR lpname) {
    /* If the document exists, delete and re-register.
     */
    if (*lplpdoc) {
        GlobalDeleteAtom((*lplpdoc)->aName);
        (*lplpdoc)->aName = GlobalAddAtom(lpname);

        /* If the document contains items, just notify the children.
         * If we aren't embedded, always delete and re-register.
         */
        OleRenameServerDoc((*lplpdoc)->lhdoc, lpname);
        if (fEmbedded && cItems)
            return;

        DeleteDoc(*lplpdoc);
    }
    *lplpdoc = InitDoc(vlpsrvr, NULL, lpname);
}

/* SendDocChangeMsg() - Notify the client that the document has changed.
 */
BOOL FAR SendDocChangeMsg(LPSAMPDOC lpdoc, WORD options) {
    BOOL fSuccess = FALSE;
    int i;
#ifdef LATER
    RECT rc;
#endif

    for (i = 0; i < cItems; i++) {
#ifdef LATER
    /* If item has been updated, ... */
        if (IntersectRect(&rc, &vrcModified, &vlpitem[i].rc))
#endif
            fSuccess = SendItemChangeMsg(vlpitem[i], options) || fSuccess;
    }
    return fSuccess;
}

/* CreateNewDoc() - Called when a document is newly created.
 *
 * Returns: hDocument if document successfully created, NULL otherwise.
 * Note:    This function is only called when the document is being
 *          created through OLE actions.
 */
LPSAMPDOC CreateNewDoc(LPSAMPSRVR lpsrvr, LHSERVERDOC lhdoc, LPSTR lpstr) {
    vlpdoc = InitDoc(lpsrvr, lhdoc, lpstr);
    lstrcpy(szUntitled, lpstr);
    SetTitle(TRUE);
    return vlpdoc;
}

/* CreateDocFromFile() - Called when a document is to be created from a file.
 *
 * Returns: hDocument if document successfully created, NULL otherwise.
 * Note:    This function is only called when the document is being
 *          created through OLE actions.  The file name is temporarily
 *          set to load the file, then it is reset to "".  This is so
 *          that we won't save back to the template if we exit.
 */
LPSAMPDOC CreateDocFromFile(LPSAMPSRVR lpsrvr, LHSERVERDOC lhdoc, LPSTR lpstr) {
    /* Initialize document */
    if (!(vlpdoc = InitDoc(lpsrvr, lhdoc, lpstr)) || !(*lpstr))
        return NULL;

    lstrcpy(szUntitled, lpstr);
    SetTitle(TRUE);
    return vlpdoc;
}

/********************** Item support functions ************************/
/* CopyObjects() - Copies selection to the clipboard.
 */
BOOL FAR CopyObjects(void) {
    HANDLE  hdata;

    /* If we can't open the clipboard, fail */
    if (!OpenClipboard(hwndFrame))
        return FALSE;

    Hourglass(TRUE);

    /* Empty the clipboard */
    EmptyClipboard();

    /* Copy the clipboard contents.
     *
     * Start with Native Data - which will just contain all the objects
     * which intersect with the selection rectangle.
     */
    if (hdata = GetNative(TRUE)) {
        SetClipboardData(vcfNative, hdata);
        OleSavedClientDoc (lhClipDoc);
    }
    
    if (lhClipDoc) {
        OleRevokeClientDoc (lhClipDoc);
        lhClipDoc = NULL;
    }
            
    /* Copy the clipboard contents.
     *
     * Start with Native Data - which will just contain all the objects
     * which intersect with the selection rectangle.
     */
    if (hdata = GetLink())
        SetClipboardData(vcfOwnerLink, hdata);

    /* Metafile data:  Re-invert the image before putting
     *                 it onto the clipboard.
     */
    if (hdata = GetMF())
        SetClipboardData(CF_METAFILEPICT, hdata);

    CloseClipboard();
    Hourglass(FALSE);
    return TRUE;
}

/* CreateNewItem() - Allocate a new item.
 *
 * Note:    lpitem->rc will be filled out by the caller.
 */
LPSAMPITEM CreateNewItem(LPSAMPDOC lpdoc) {
    HANDLE      hitem = NULL;
    LPSAMPITEM  lpitem = NULL;

    /* Now create the item */
    if (!(hitem = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(ITEM)))
     || !(lpitem = (LPSAMPITEM) GlobalLock(hitem)))
        goto errRtn;

    lpitem->hitem = hitem;
    lpitem->oleobject.lpvtbl = &vitemvtbl;
    return lpitem;

 errRtn:
    if (lpitem)
        GlobalUnlock(hitem);

    if (hitem)
        GlobalFree(hitem);

    return NULL;
}

/* SendItemChangeMsg() - Notify the client that the item has changed.
 */
BOOL SendItemChangeMsg(LPSAMPITEM lpitem, WORD options) {
    if (lpitem->lpoleclient) {
        (*lpitem->lpoleclient->lpvtbl->CallBack)
            (lpitem->lpoleclient, options, (LPOLEOBJECT)lpitem);
    return TRUE;
    }
    return FALSE;
}

/******************** Data reading/writing functions *********************/
/* GetNative(fClip) - Write the item native format to a memory block.
 *
 * This function will just write the objects which intersect
 * with the selection rectangle into a memory block.  If we
 * are running as an embedded instance, return ALL items, even
 * those which are not in the selection area.  Then we will
 * never lose objects that we move out of the selection area
 * when editing an embedded object.
 *   
 * Args: fClip - TRUE means native data is for copying to clipboard  
 *
 * Returns: A handle containing the native format, or NULL.
 */
HANDLE GetNative(BOOL fClip) {
    BOOL            fSuccess = FALSE;
    DWORD           cBytes = 0L;
    HANDLE          hdata = NULL;
    LPSTR           lpdata = NULL;
    DWORD           cEmbWrite;
    LPOLEOBJECT     lpobjapp = NULL, lpobjcon = NULL;
    LPPICT          lpcPict, lpaPict;
    
    /* Compute the size of the appearance */
    lpaPict = lpobj[APPEARANCE];
    lpcPict = lpobj[CONTENT];
    
    switch (pty[APPEARANCE]) {
        case ICON:    cBytes += IconWriteToNative(lpobj[APPEARANCE], NULL);
            break;
            
        case PICTURE: 
            if (fClip) {
                if (Error(OleRegisterClientDoc(szAppClassName, szClip, 0L,
                                        &lhClipDoc)))
                    goto Error;
                
                if (Error(OleClone(lpaPict->lpObject, lpclient, lhClipDoc, 
                            szAppearance, &lpobjapp)))              
                    goto Error;
                
                cBytes += PicWriteToNative(lpaPict, lpobjapp, NULL);
            }
            else 
                cBytes += PicWriteToNative(lpaPict, lpaPict->lpObject, NULL);
            break;
            
        default: 
            break;
    }

    /* Compute the content size */
    switch (pty[CONTENT]) {
        case CMDLINK: cBytes += CmlWriteToNative(lpobj[CONTENT], NULL); 
            break;
        case PEMBED:    /* EmbWrite returns -1L if the user cancels */
            cEmbWrite = EmbWriteToNative(lpobj[CONTENT], NULL);
            if (cEmbWrite == (DWORD) -1L)
                return FALSE;
            cBytes += cEmbWrite; 
            break;
        case PICTURE:
            if (fClip) {
                if (!lhClipDoc && (Error(OleRegisterClientDoc(szAppClassName,
                                            szClip, 0L, &lhClipDoc))))
                        goto Error;
                
                if (Error(OleClone(lpcPict->lpObject, lpclient, lhClipDoc, 
                            szContent, &lpobjcon)))                 
                    goto Error;
                
                cBytes += PicWriteToNative(lpcPict, lpobjcon, NULL);
            }
            else 
                cBytes += PicWriteToNative(lpcPict, lpcPict->lpObject, NULL);
            break;
            
        default: 
            break;
    }

    if (cBytes == 0L) // then no data
         goto Error;

    cBytes += (DWORD)(2 * sizeof(int));

    /* Allocate a memory block for the data */
    if (!(hdata = GlobalAlloc(GMEM_DDESHARE | GMEM_ZEROINIT, cBytes))
     || !(lpdata = (LPSTR)GlobalLock(hdata)))
         goto Error;

    /* Write out the appearance */
    MemWrite(&lpdata, (LPSTR)&pty[APPEARANCE], sizeof(int));
    switch (pty[APPEARANCE]) {
        case ICON:    IconWriteToNative(lpobj[APPEARANCE], &lpdata);
            break;
        case PICTURE: 
            if (fClip) 
                PicWriteToNative(lpaPict, lpobjapp, &lpdata);
            else
                PicWriteToNative(lpaPict, lpaPict->lpObject, &lpdata);
            break;
        default: 
            break;
    }

    /* Write out the content */
    MemWrite(&lpdata, (LPSTR)&pty[CONTENT], sizeof(int));
    switch (pty[CONTENT]) {
        case CMDLINK: CmlWriteToNative(lpobj[CONTENT], &lpdata);
            break;
        case PEMBED:  EmbWriteToNative(lpobj[CONTENT], &lpdata); 
            break;
        case PICTURE: 
            if (fClip) 
                PicWriteToNative(lpcPict, lpobjcon, &lpdata);
            else
                PicWriteToNative(lpcPict, lpcPict->lpObject, &lpdata);
            break;
        default: break;
    }

    fSuccess = TRUE;

Error:
    if (lpobjcon)
        OleRelease (lpobjcon);

    if (lpobjapp)
        OleRelease (lpobjapp);
    
    if (lpdata)
        GlobalUnlock(hdata);

    if (!fSuccess && hdata) {
        GlobalFree(hdata);
        hdata = NULL;
    }

    return hdata;
}

/* PutNative() - Read the item native data from a selector.
 *
 * Reads as many objects as it can, in upwards order (better error recovery).
 * Note:  It may be worthwhile to scale the object(s) to the window here.
 *
 * Returns: TRUE iff successful.
 */
BOOL FAR PutNative(HANDLE hdata) {
    BOOL            fSuccess = FALSE;
    LPSTR           lpdata;

    if (!(lpdata = (LPSTR)GlobalLock(hdata)))
        goto Error;

    /* Delete any previous panes */
    DeletePane(APPEARANCE, TRUE);
    DeletePane(CONTENT, TRUE);

    /* Read in the appearance */
    MemRead(&lpdata, (LPSTR)&pty[APPEARANCE], sizeof(int));
    switch (pty[APPEARANCE]) {
        case ICON:    if (!(lpobj[APPEARANCE] = IconReadFromNative(&lpdata)))
              pty[APPEARANCE] = NOTHING;
                      break;
        case PICTURE: if (lpobj[APPEARANCE] = PicReadFromNative(&lpdata,
                                                  szCaption[APPEARANCE])) {
                          SendMessage(hwndPane[APPEARANCE], WM_FIXSCROLL, 0, 0L);
                          break;
                      }
        default:      pty[APPEARANCE] = NOTHING; break;
    }

    /* Read the content */
    MemRead(&lpdata, (LPSTR)&pty[CONTENT], sizeof(int));
    switch (pty[CONTENT]) {
        case CMDLINK: if (!(lpobj[CONTENT] = CmlReadFromNative(&lpdata)))
                          pty[CONTENT] = NOTHING;
                      break;
        case PEMBED:  if (!(lpobj[CONTENT] = (LPVOID)EmbReadFromNative(&lpdata)))
                          pty[CONTENT] = NOTHING;
                      break;
        case PICTURE: if (lpobj[CONTENT] = (LPVOID)PicReadFromNative(&lpdata,
                                                       szCaption[CONTENT])) {
                          SendMessage(hwndPane[CONTENT], WM_FIXSCROLL, 0, 0L);
                          EnableWindow(hwndPict, TRUE);
                          break;
                      }
        default:      pty[CONTENT] = NOTHING; break;
    }

    fSuccess = TRUE;
    InvalidateRect(hwndFrame, NULL, TRUE);

Error:
    if (lpdata)
        GlobalUnlock(hdata);

    return fSuccess;
}

/* GetLink() - Retrieves ObjectLink/OwnerLink information.
 *
 * This function returns a string describing the selected area.
 */
HANDLE GetLink(void) {
    char    pchlink[CBLINKMAX];
    int     cblink;
    HANDLE  hlink;
    LPSTR   lplink;

    /* Link data - <App name>\0<Doc name>\0<Item name>\0\0 */
    lstrcpy((LPSTR)pchlink, (LPSTR)szAppClassName);
    cblink = lstrlen((LPSTR)pchlink) + 1;

    /* Copy the file name */
    lstrcpy((LPSTR)(pchlink + cblink), szDummy);
    cblink += lstrlen((LPSTR)(pchlink + cblink)) + 1;

    /* Copy the item name */
    lstrcpy((LPSTR)(pchlink + cblink), szDummy);
    cblink += lstrlen((LPSTR)(pchlink + cblink)) + 1;
    pchlink[cblink++] = 0;       /* throw in another NULL at the end */

    /* Allocate a memory block for the data */
    if (!(hlink = GlobalAlloc(GMEM_DDESHARE | GMEM_ZEROINIT, cblink))
     || !(lplink = (LPSTR)GlobalLock(hlink)))
         goto Error;

    /* Copy the data, then return the memory block */
    MemWrite(&lplink, (LPSTR)pchlink, cblink);
    GlobalUnlock(hlink);
    return hlink;

Error:
    if (hlink)
        GlobalFree(hlink);
    return NULL;
}


/* GetMF() - Retrieve a metafile of the selected area.
 *
 * Note:    Originally, tried to Blt directly from the Window DC.  This
 *          doesn't work very well because when the window is obscured,
 *          the obscured portion shows up when the link is updated.
 */
HANDLE GetMF(void) {
    BOOL            fError      = TRUE;
    HANDLE          hdata       = NULL;
    HDC             hdcMF       = NULL;
    HDC             hdcWnd  = NULL;
    HFONT           hfont;
    HANDLE          hmfpict;
    LPMETAFILEPICT  lpmfpict;
    LPIC            lpic;
    LPPICT          lppict;
    RECT            rcTemp;
    RECT            rcText;
    int             cxImage;
    int             cyImage;

    hmfpict = GlobalAlloc(GMEM_DDESHARE | GMEM_ZEROINIT, sizeof(METAFILEPICT));
    if (!hmfpict)
        goto Error;

    lpmfpict = (LPMETAFILEPICT)GlobalLock(hmfpict);

    /* If the picture has a metafile, use it! */
    if (pty[APPEARANCE] == PICTURE) {

        LPMETAFILEPICT  lpmfpictOrg = NULL;

        if (Error(OleGetData(((LPPICT)lpobj[APPEARANCE])->lpObject,
                              CF_METAFILEPICT, &hdata))
         || !hdata
         || !(lpmfpictOrg = (LPMETAFILEPICT)GlobalLock(hdata)))
            goto NoPicture;

        /* Copy the metafile */
        lpmfpict->hMF = CopyMetaFile(lpmfpictOrg->hMF, NULL);
        GlobalUnlock(hdata);

        /* If we failed, just draw it */
        if (!lpmfpict->hMF)
            goto NoPicture;

        /* Finish filling in the metafile header */
        lpmfpict->mm   = lpmfpictOrg->mm;
        lpmfpict->xExt = lpmfpictOrg->xExt;
        lpmfpict->yExt = lpmfpictOrg->yExt;

        GlobalUnlock(hmfpict);
        return hmfpict;
    }

NoPicture:
    /* Get the window DC, and make a DC compatible to it. */
    if (!(hdcWnd = GetDC(NULL)))
        goto Error;

    switch (pty[APPEARANCE]) {
        case ICON:
            lpic = (LPIC)lpobj[APPEARANCE];

            /* Set the icon text rectangle, and the icon font */
            SetRect(&rcText, 0, 0, cxArrange, cyArrange);
            hfont = SelectObject(hdcWnd, hfontTitle);

            /* Figure out how large the text region will be */
        // since this is going in a metafile we will not wrap
        // the icon text

            DrawText(hdcWnd, lpic->szIconText, -1, &rcText,
                     DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_SINGLELINE);

        if (hfont)
            SelectObject(hdcWnd, hfont);

            /* Compute the image size */
        rcText.right++;
            cxImage = (rcText.right > cxIcon) ? rcText.right : cxIcon;
            cyImage = cyIcon + rcText.bottom + 1;
            break;

        case PICTURE:
            lppict  = (LPPICT)lpobj[APPEARANCE];
            cxImage = lppict->rc.right - lppict->rc.left + 1;
            cyImage = lppict->rc.bottom - lppict->rc.top + 1;
            break;
    }

    cxImage += cxImage / 4; // grow the image a bit
    cyImage += cyImage / 8;

    /* Create the metafile */
    if (!(hdcMF = CreateMetaFile(NULL)))
        goto Error;

    /* Initialize the metafile */
    SetWindowOrg(hdcMF, 0, 0);
    SetWindowExt(hdcMF, cxImage - 1, cyImage - 1);

    /* Fill in the background
     *
     * We displace back to (0, 0) because that's where the BITMAP resides.
     */
    SetRect(&rcTemp, 0, 0, cxImage, cyImage);
    switch (pty[APPEARANCE]) {
        case ICON:      
        IconDraw(lpobj[APPEARANCE], hdcMF, &rcTemp, FALSE, cxImage, cyImage);
        break;
        case PICTURE:   
        PicDraw(lpobj[APPEARANCE], hdcMF, &rcTemp, 0, 0, TRUE, FALSE);
        break;
    }

    /* Map to device independent coordinates */
    rcTemp.right   = MulDiv ((rcTemp.right - rcTemp.left),
                         HIMETRIC_PER_INCH, giXppli);
    rcTemp.bottom  = MulDiv((rcTemp.bottom - rcTemp.top),
                         HIMETRIC_PER_INCH, giYppli);    

    /* Finish filling in the metafile header */
    lpmfpict->mm   = MM_ANISOTROPIC;
    lpmfpict->xExt = rcTemp.right;
    lpmfpict->yExt = rcTemp.bottom;
    lpmfpict->hMF  = CloseMetaFile(hdcMF);

    fError = FALSE;

Error:
    if (hdcWnd)
        ReleaseDC(NULL, hdcWnd);

    /* If we had an error, return NULL */
    if (fError && hmfpict) {
        GlobalUnlock(hmfpict);
        GlobalFree(hmfpict);
        hmfpict = NULL;
    }

    return hmfpict;
}

/* InitEmbedded() - Perform operations specific to editing embedded objects.
 *
 * This routine changes the menu items as appropriate.
 */
void InitEmbedded(BOOL fCreate) {
    HMENU hmenu;
    
    if (hmenu = GetMenu(hwndFrame))
        EnableMenuItem(hmenu, IDM_UPDATE, fCreate ? MF_GRAYED : MF_ENABLED);
    
    fEmbedded = TRUE;
}

/***************** Item circular queue/utility functions *****************/
/* AddItem() - Add an item to the global item list.
 */
LPSAMPITEM AddItem(LPSAMPITEM lpitem) {
    int  i;
    HANDLE hitem;

    i = FindItem((LPSAMPITEM)lpitem);
    if (i < cItems) {
        vlpitem[i]->ref++;

        /* Free the duplicate item */
        GlobalUnlock(hitem = lpitem->hitem);
        GlobalFree(hitem);
    } else {
        if (i < CITEMSMAX) {
            vlpitem[cItems] = (LPSAMPITEM)lpitem;
            vlpitem[cItems++]->ref = 1;
        } else
            return NULL;
    }
    return vlpitem[i];
}

/* DeleteItem() - Delete an item from the global item list.
 *
 * Returns: TRUE iff successful.
 */
BOOL DeleteItem(LPSAMPITEM lpitem) {
    BOOL    fFound;
    HANDLE  hitem;
    int     i;

    i = FindItem(lpitem);
    if (fFound = (i < cItems && vlpitem[i]->ref))
        if (!(--vlpitem[i]->ref)) {
            /* Free the item */
            GlobalUnlock(hitem = vlpitem[i]->hitem);
            GlobalFree(hitem);

            /* Shift everything else down */
            --cItems;
            for ( ; i < cItems; i++)
                vlpitem[i] = vlpitem[i + 1];
        }

    return fFound;
}

/* FindItem() - Locate an item in the global item list.
 */
int FindItem(LPSAMPITEM lpitem) {
    BOOL        fFound = FALSE;
    int     i;

    for (i = 0; i < cItems && !fFound;) {
        if (lpitem->aName == vlpitem[i]->aName) {
            fFound = TRUE;
        } else i++;
    }
    return i;
}

/* EndEmbedding() - Return to normal editing.
 *
 * This routine changes the menu items as appropriate.
 */
void FAR EndEmbedding(void) {
    HMENU hmenu;
    /* Fix the "Untitled" string */
    LoadString(hInst, IDS_UNTITLED, szUntitled, CBMESSAGEMAX);
    if (hmenu = GetMenu(hwndFrame))
        EnableMenuItem(hmenu, IDM_UPDATE, MF_GRAYED);
    fEmbedded = FALSE;
}
