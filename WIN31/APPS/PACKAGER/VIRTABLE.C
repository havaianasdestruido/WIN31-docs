/* virtable.c - This module contains the OLE virtual table/private routines.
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
#include <windows.h>
#include <ole.h>
#include <shellapi.h>
#include "cmdlink.h"
#include "dialog.h"
#include "dialogs.h"
#include "embed.h"
#include "icon.h"
#include "olerc.h"          /* Needed for IDM_SAVE */
#include "packager.h"
#include "pane.h"
#include "picture.h"
#include "server.h"         /* Server worker functions, type declarations */
#include "virtable.h"       /* Virtual table declarations */

//#define  OLESVR_SUPPORT     /* enable support for OLE server files */

/* Variables */
char    szClientName[CCLIENTNAMEMAX];   /* Name of the client application */
char    szLink[]    = "/Link";          /* Appended to end of link packages */

extern  LPOLECLIENT     lpclient;
extern  char            szProtocol[];
extern  LHCLIENTDOC     lhcdoc;

extern void     DeregisterDoc(void);
extern LPPICT   PicCreate(LPOLEOBJECT lpObject, LPRECT lprcObject);

extern BOOL         fDocExists;
extern BOOL         fBlocked;
extern BOOL         fDocCleared;
extern HANDLE       hServer;
extern LPSAMPDOC    vlptempdoc;

BOOL FAR IsOleServerDoc (LPSTR);

/**************************** Server functions *****************************/
/* SrvrOpen() - Wraps a filename that is passed into a command line.
 */
OLESTATUS FAR PASCAL SrvrOpen(LPOLESERVER lpolesrvr, LHSERVERDOC lhdoc,
                              LPSTR lpdocname, LPOLESERVERDOC FAR *lplpoledoc) {
    LPSAMPDOC   lpdoc;
    LPSTR       lpstrLink = NULL;
    OLESTATUS   retval = OLE_OK;        
    LPOLEOBJECT lpObject = NULL;

    if (lpstrLink = Contains(lpdocname, szLink))
        *lpstrLink = '\0';

    if (!(lpdoc = (LPSAMPDOC)CreateDocFromFile((LPSAMPSRVR)lpolesrvr, lhdoc, lpdocname)))
        return OLE_ERROR_GENERIC;

    /* Generate a command line */
    BringWindowToTop(hwndPane[CONTENT]);

    if (pty[CONTENT])
        DeletePane(CONTENT, TRUE);
    
#ifdef OLESVR_SUPPORT
    if (IsOleServerDoc (lpdocname)) {
        pty[CONTENT] = PICTURE;
        if (lpstrLink) {
            if (Error(OleCreateLinkFromFile (szProtocol, lpclient, NULL,
                        lpdocname, NULL, lhcdoc, szCaption[CONTENT], 
                        &lpObject, olerender_draw, 0)))
                retval = OLE_ERROR_OPEN;
        } else {
            if (Error(OleCreateFromFile (szProtocol, lpclient, NULL, 
                        lpdocname, lhcdoc, szCaption[CONTENT], 
                        &lpObject, olerender_draw, 0)))
                retval = OLE_ERROR_OPEN;
        }

        if (retval == OLE_OK) {
            lpobj[CONTENT] = PicCreate (lpObject, NULL);
            ((LPPICT) lpobj[CONTENT])->fNotReady = TRUE;
            OleBlockServer (((LPSAMPSRVR)lpolesrvr)->lhsrvr);
            fBlocked = TRUE;
        }
        else {
            DeregisterDoc();
            return retval;
        }
    }
    else {
#endif      
        if (lpstrLink) {
            if (lpobj[CONTENT] = CmlCreate(lpdocname, TRUE))
                pty[CONTENT] = CMDLINK;
        } else {
            if (lpobj[CONTENT] = (LPVOID)EmbCreate(lpdocname))
                pty[CONTENT] = PEMBED;
        }

        if (lpobj[CONTENT] == NULL)
            retval = OLE_ERROR_OPEN;
            
#ifdef OLESVR_SUPPORT      
    }
#endif

    /* If no appearance pane (which should be always), try to make one */
    if (!pty[APPEARANCE]) {
        if (lpobj[APPEARANCE] = IconCreateFromFile(lpdocname)) {
            pty[APPEARANCE] = ICON;
            InvalidateRect(hwndPane[APPEARANCE], NULL, TRUE);
        }
    }

    /* Restore the character we so rudely mashed */
    if (lpstrLink)
        *lpstrLink = szLink[0];

    /* Save the document and change the menus */
    InitEmbedded(FALSE);
    *lplpoledoc = (LPOLESERVERDOC)lpdoc;
    return retval;
}

/* SrvrCreate() - Create a new (embedded) object.
 */
OLESTATUS FAR PASCAL SrvrCreate(LPOLESERVER lpolesrvr, LHSERVERDOC lhdoc,
            LPSTR lpclassname, LPSTR lpdocname, LPOLESERVERDOC FAR *lplpoledoc) {

    /* Initialize the new image */
    InitFile(FALSE);

    if (!(*lplpoledoc =
           (LPOLESERVERDOC)CreateNewDoc((LPSAMPSRVR)lpolesrvr, lhdoc, lpdocname)))
        return OLE_ERROR_GENERIC;

    InitEmbedded(TRUE);
    return OLE_OK;
}

/* SrvrCreateFromTemplate() - Create a new (embedded) object from a file.
 */
OLESTATUS FAR PASCAL SrvrCreateFromTemplate(LPOLESERVER lpolesrvr,
        LHSERVERDOC lhdoc, LPSTR lpclassname, LPSTR lpdocname, 
                LPSTR lptemplatename, LPOLESERVERDOC FAR *lplpoledoc) {
    LPSAMPDOC   lpdoc;

    if (!(lpdoc = (LPSAMPDOC)CreateDocFromFile((LPSAMPSRVR)lpolesrvr, lhdoc, lptemplatename)))
        return OLE_ERROR_GENERIC;

    /* Save the document and change the menus */
    *lplpoledoc = (LPOLESERVERDOC)lpdoc;
    InitEmbedded(FALSE);
    lstrcpy(szUntitled, lpdocname);
    SetTitle(TRUE);

    return OLE_OK;
}

/* SrvrEdit() - Open an (embedded) object for editing.
 */
OLESTATUS FAR PASCAL SrvrEdit(LPOLESERVER lpolesrvr, LHSERVERDOC lhdoc,
        LPSTR lpclassname, LPSTR lpdocname, LPOLESERVERDOC FAR *lplpoledoc) {

    if (!(*lplpoledoc =
            (LPOLESERVERDOC)CreateNewDoc((LPSAMPSRVR)lpolesrvr, lhdoc, lpdocname)))
    return OLE_ERROR_MEMORY;

    InitEmbedded(FALSE);
    return OLE_OK;
}

/* SrvrExit() - Called to cause the OLE server to be revoked.
 */
OLESTATUS FAR PASCAL SrvrExit(LPOLESERVER lpolesrvr) {
    DeleteServer((LPSAMPSRVR)lpolesrvr);
    return OLE_OK;

}

/* SrvrRelease() - Called so that the server memory can be freed.
 *
 * Note:    This call may occur in isolation without a SrvrExit()
 *          call.  If this occurs, we still revoke the server.
 */
OLESTATUS FAR PASCAL SrvrRelease(LPOLESERVER lpolesrvr) {
    if (vlptempdoc)
        return OLE_OK;
    
    if (fInvisible || (fServer && !fDocExists))
        DeleteServer((LPSAMPSRVR)lpolesrvr);

    if (hServer) 
        DestroyServer();

    return OLE_OK;
}


/* SrvrExecute() - Called to execute DDE commands
 */
OLESTATUS FAR PASCAL SrvrExecute(LPOLESERVER lpolesrvr, HANDLE hCmds) {
    return OLE_ERROR_PROTOCOL;
}


/************************** Document functions *************************/
/* DocSave() - OLE callback to save the document.
 */
OLESTATUS FAR PASCAL DocSave(LPOLESERVERDOC lpoledoc) {
    return OLE_OK;
}

/* DocClose() - OLE callback when the document is to be closed.
 *
 * This command has no additional effects; since we are not an MDI application
 * we don't close the child window.  The window is destroyed when the server
 * function "Release" is called.
 */
OLESTATUS FAR PASCAL DocClose(LPOLESERVERDOC lpoledoc) {
#ifdef OLD  
    LHSERVERDOC lhdoc = vlpdoc->lhdoc;

    vlpdoc = NULL;
//    if (OleRevokeServerDoc(lhdoc) > OLE_WAIT_FOR_RELEASE)
//        ErrorMessage(W_FAILED_TO_REVOKE_DOCUMENT);
#endif

    DeregisterDoc();
    return OLE_OK;
}

/* DocRelease() - Deallocate document memory.
 */
OLESTATUS FAR PASCAL DocRelease(LPOLESERVERDOC lpoledoc) {
    LPSAMPDOC   lpdoc = (LPSAMPDOC)lpoledoc;
    HANDLE      hdoc;

    if (lpdoc) {
        if (!fDocCleared) {
            vlpdoc = NULL;
            DeregisterDoc();
        }
        
        GlobalDeleteAtom(lpdoc->aName);
        LocalUnlock(hdoc = lpdoc->hdoc);
        LocalFree(hdoc);
        fDocExists = FALSE;
    }
    return OLE_OK;
}

/* DocGetObject() - Create a new object within the current document
 */
OLESTATUS FAR PASCAL DocGetObject(LPOLESERVERDOC lpoledoc, LPSTR lpitemname,
        LPOLEOBJECT FAR *lplpoleobject, LPOLECLIENT lpoleclient) {

    LPSAMPITEM   lpitem;

    /* Always create a new item in this case, it's much easier than
     * worrying about the sub-rectangle bitmap.
     */
    lpitem = CreateNewItem((LPSAMPDOC)lpoledoc);
    lpitem->lpoleclient = lpoleclient;
    if (*lpitemname) {
        lpitem->aName = AddAtom(lpitemname);
    } else {
        lpitem->aName = 0;
    }
    if (!(*lplpoleobject = (LPOLEOBJECT)AddItem(lpitem)))
    return OLE_ERROR_GENERIC;

    return OLE_OK;
}

/* DocSetHostNames() - Sets the title bar to the correct document name.
 *
 * Note:    The format is "<lpclientName> <app name> - <lpdocName>".
 */
OLESTATUS FAR PASCAL DocSetHostNames(LPOLESERVERDOC lpoledoc,
                                     LPSTR lpclientName, LPSTR lpdocName) {
    lstrcpy(szUntitled, lpdocName);
    lstrcpy(szClientName, lpclientName);
    SetTitle(TRUE);
    return OLE_OK;
}

/* DocSetDocDimensions() - OLE callback to change the document dimensions.
 *
 * Note:    This command is unsupported.  It is the client application's
 *          responsibility to report errors (as needed).
 */
OLESTATUS FAR PASCAL DocSetDocDimensions(LPOLESERVERDOC lpoledoc, LPRECT lprc) {
    return OLE_ERROR_GENERIC;
}

/* DocSetColorScheme() - OLE callback to change the document colors.
 *
 * Note:    This command is unsupported.  It is the client application's
 *          responsibility to report errors (as needed).
 */
OLESTATUS FAR PASCAL DocSetColorScheme(LPOLESERVERDOC lpoledoc, LPLOGPALETTE lppal) {
    return OLE_ERROR_GENERIC;
}


/* DocExecute() - Called to execute DDE commands
 */
OLESTATUS FAR PASCAL DocExecute(LPOLESERVERDOC lpoledoc, HANDLE hCmds) {
    return OLE_ERROR_PROTOCOL;
}


/**************************** Item functions ***************************/
/* ItemDelete() - Free memory associated with the current item.
 */
OLESTATUS FAR PASCAL ItemDelete(LPOLEOBJECT lpoleobject) {
    DeleteItem((LPSAMPITEM)lpoleobject);
    return OLE_OK;              /* Add error checking later */
}

/* ItemGetData() - Used by the client to obtain the item data.
 */
OLESTATUS FAR PASCAL ItemGetData(LPOLEOBJECT lpoleobject,
                                 OLECLIPFORMAT cfFormat, LPHANDLE lphandle) {

    if ((pty[CONTENT] == PICTURE) && ((LPPICT) lpobj[CONTENT])->fNotReady)
        return OLE_BUSY;
    
    if (cfFormat == vcfNative) {
        if (*lphandle = GetNative(FALSE))
            return OLE_OK;

    } else if (cfFormat == CF_METAFILEPICT) {
        if (*lphandle = GetMF())
            return OLE_OK;

    } else if (cfFormat == vcfOwnerLink) {
        if (*lphandle = GetLink())
        return OLE_OK;
    }

    /* Clipboard format not supported */
    return OLE_ERROR_GENERIC;
}

/* ItemSetData() - Used by the client to paste data into a server.
 *
 * Read in the embedded object data in Native format.  This will
 * not be called unless we are editing the correct document.
 */
OLESTATUS FAR PASCAL ItemSetData(LPOLEOBJECT lpoleobject,
                                 OLECLIPFORMAT cfFormat, HANDLE hdata) {
    LPSAMPITEM lpitem = (LPSAMPITEM)lpoleobject;

    if (cfFormat == vcfNative && !PutNative(hdata)) {
        SendMessage(hwndFrame, WM_COMMAND, IDM_NEW, 0L);
        GlobalFree(hdata);
        return OLE_ERROR_GENERIC;
    }

    GlobalFree(hdata);
    return OLE_OK;
}

/* ItemDoVerb() - Play/Edit the object.
 *
 * This routine is called when the user tries to run an object that
 * is wrapped by the packager.
 */
OLESTATUS FAR PASCAL ItemDoVerb(LPOLEOBJECT lpoleobject,
          WORD wVerb, BOOL fShow, BOOL fActivate) {

    switch (wVerb) {
        case OLE_PLAY:
            if (fShow)
                return (*(lpoleobject->lpvtbl->Show))(lpoleobject, fActivate);
            break;

        case OLE_EDIT:
            if (fShow && fActivate) {
                if (fInvisible) {
                    ShowWindow(hwndFrame, iShow);
                    fInvisible = FALSE;
                }

                /* If iconic, restore the window; then give it the focus.
                 */
                if (IsIconic(hwndFrame))
                    SendMessage(hwndFrame, WM_SYSCOMMAND, SC_RESTORE, 0L);

                BringWindowToTop(hwndFrame);
            }

        default:
            break;
    }
    return OLE_OK;
}

/* ItemShow() - Show the item.
 *
 * This routine is called when the user tries to edit an object in a
 * client application, and the server is already active.
 */
OLESTATUS FAR PASCAL ItemShow(LPOLEOBJECT lpoleobject, BOOL fActivate) {
    HWND hwndItem;
    
    if (fActivate && (hwndItem = GetTopWindow(hwndFrame)))
        if (pty[(hwndItem == hwndPane[CONTENT])] == NOTHING) 
        {
            /** 
                Lets assume that in this case the client has
                attempted an InsertObject operation with
                the Package class. (5.30.91) v-dougk
            **/

            if (fInvisible) 
            {
                ShowWindow(hwndFrame, SW_SHOW);
                fInvisible = FALSE;
            }
            BringWindowToTop(hwndFrame);
        }
        else 
            PostMessage(hwndItem, WM_COMMAND, IDD_PLAY, 0L);
    
    return OLE_OK;
}

/* ItemSetHostNames() - Set the item name.
 *
 * Note:    This command is not supported.
 */
OLESTATUS FAR PASCAL ItemSetHostNames(LPOLEOBJECT lpoleobject, LPSTR lpstr1,
                                      LPSTR lpstr2) {
    return OLE_ERROR_GENERIC;
}

/* ItemSetBounds() - Set the item's size.
 *
 * Note:    This command is not supported.
 */
OLESTATUS FAR PASCAL ItemSetBounds(LPOLEOBJECT lpoleobject, LPRECT lprc) {
    return OLE_ERROR_GENERIC;
}

/* ItemSetTargetDevice() - Changes the target device for item display.
 *
 * Note:    This command is not supported.
 */
OLESTATUS FAR PASCAL ItemSetTargetDevice(LPOLEOBJECT lpoleobject, HANDLE h) {
    if (h)
        GlobalFree(h);

    return OLE_ERROR_GENERIC;
}

/* ItemEnumFormats() - Enumerate formats which are renderable.
 *
 * This is called by the OLE libraries to get a format for screen display.
 * Currently, only Metafile and Native are supported.
 */
OLECLIPFORMAT FAR PASCAL ItemEnumFormats(LPOLEOBJECT lpobject,
                                         OLECLIPFORMAT cfFormat) {
    if (!cfFormat)
    return CF_METAFILEPICT;

    if (cfFormat == CF_METAFILEPICT)
    return vcfNative;

    return NULL;
}

/* ItemQueryProtocol() - Tells whether the given protocol is supported.
 *
 * Returns:  lpoleobject iff the protocol is "StdFileEditing".
 */
LPVOID FAR PASCAL ItemQueryProtocol(LPOLEOBJECT lpoleobject, LPSTR lpprotocol) {
    return (!lstrcmpi(lpprotocol, "StdFileEditing") ? lpoleobject : NULL);
}


/* ItemSetColorScheme() - Denotes the palette to be used for item display.
 *
 * Note:    This command is not supported.
 */
OLESTATUS FAR PASCAL ItemSetColorScheme(LPOLEOBJECT lpoleobject, LPLOGPALETTE lppal) {
    return OLE_ERROR_GENERIC;
}


BOOL FAR IsOleServerDoc (LPSTR lpdocname) {
    char    key[256];
    LONG    cb = 256;
    
    if (!lpdocname)
        return FALSE;
    
    while (*lpdocname && *lpdocname != '.')
        lpdocname++;

    if (*(lpdocname+1) == NULL)
        return FALSE;

    if (RegQueryValue (HKEY_CLASSES_ROOT, lpdocname, key, &cb)) 
        return FALSE;

    // Now we got the class, check whether it is a ole server class
    // which wants objects to packaged rather than file
    lstrcat (key, "\\protocol");
    lstrcat (key, "\\StdFileEditing");

#ifdef OLD  
    lstrcat (key, "\\PackageObjects");  
#else
    lstrcat (key, "\\server");      
#endif

    cb = 256;
    if (RegQueryValue (HKEY_CLASSES_ROOT, key, key, &cb))  
        return FALSE;        
    
    return TRUE;
}
