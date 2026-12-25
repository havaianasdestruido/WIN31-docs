/* picture.c - This file contains OLE object handling routines.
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
#define  CLIENTDOC
#define  STREAM
#include <windows.h>
#include <ole.h>
#include <shellapi.h>
#include "dialog.h"
#include "dialogs.h"
#include "icon.h"
#include "olerc.h"
#include "packager.h"
#include "pane.h"
#include "picture.h"
#include "register.h"
#include "embed.h"

/* OLE definitions */
OLECLIENTVTBL   clientTbl;
WORD            vcfFileName = 0;        /* Clipboard format "FileName" */
OLECLIPFORMAT   vcfLink = 0;            /* Clipboard format "ObjectLink" */
OLECLIPFORMAT   vcfNative = 0;          /* Clipboard format "Native" */
OLECLIPFORMAT   vcfOwnerLink = 0;       /* Clipboard format "OwnerLink" */
OLESTREAMVTBL   streamTbl;
HANDLE          hobjClient = NULL;      /* Handle to client vtbl */
HANDLE          hobjStream = NULL;      /* Handle to stream vtbls */
HCURSOR         hcurSaved = NULL;       /* Cursor saved when hourglass is up */
LPAPPSTREAM     lpStream = NULL;
LPOLECLIENT     lpclient = NULL;
char            szProtocol[] = "StdFileEditing";
char            szSProtocol[] = "Static";
char            szTemp[] = "Fake Object";
unsigned int    cWait = 0;              /* Number of "Hourglass"es up */
LHCLIENTDOC     lhClipDoc = NULL;

extern  char    szAppClassName[];
extern  char    szContent[];
extern  char    szAppearance[];
extern  BOOL    fBlocked;
extern  HANDLE  hInst;

/* Private function prototypes */
LPPICT PicCreate(LPOLEOBJECT lpObject, LPRECT lprcObject);
LPPICT PicFromFile (BOOL fEmbedded, LPSTR szFileName);
LPOLECLIENT PicCreateClient (FARPROC fnCallBack, LPOLECLIENTVTBL lpclivtbl);
void PicGetBounds(LPOLEOBJECT lpObject, LPRECT lprc);
void WaitForObject(LPOLEOBJECT lpObject);

/* InitClient() - Initialize the OLE client structures.
 */
BOOL FAR InitClient(HANDLE hInstance) {
    vcfFileName  = RegisterClipboardFormat("FileName");
    vcfLink      = RegisterClipboardFormat("ObjectLink");
    vcfNative    = RegisterClipboardFormat("Native");
    vcfOwnerLink = RegisterClipboardFormat("OwnerLink");

    lpclient = PicCreateClient (CallBack, (LPOLECLIENTVTBL)&clientTbl);

    if (!(hobjStream = GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(APPSTREAM)))
     || !(lpStream = (LPAPPSTREAM)GlobalLock(hobjStream)))
        goto Error;

    lpStream->lpstbl            = (LPOLESTREAMVTBL)&streamTbl;
    streamTbl.Get    = (DWORD (FAR PASCAL *)(LPOLESTREAM, LPSTR, DWORD))
                        MakeProcInstance((FARPROC)ReadStream, hInst);
    streamTbl.Put    = (DWORD (FAR PASCAL *)(LPOLESTREAM, LPSTR, DWORD))
                        MakeProcInstance((FARPROC)WriteStream, hInst);
#if 0
    streamTbl.Seek   = (DWORD (FAR PASCAL *)(LPOLESTREAM, LONG,int))
                        MakeProcInstance((FARPROC)PosStream, hInst);
#endif
    InitMyDialogs(hInst);
    return TRUE;

Error:
    if (hobjStream)
        GlobalFree(hobjStream);

    if (lpclient) {
        GlobalUnlock(hobjClient);
        lpclient = NULL;
    }

    if (hobjClient)
        GlobalFree(hobjClient);

    return FALSE;
}

/* EndClient() - Clean up for termination.
 */
void FAR EndClient(void) {
    if (lpStream) {
        GlobalUnlock(hobjStream);
        GlobalFree(hobjStream);
        lpStream = NULL;
    }

    if (lpclient) {
        GlobalUnlock(hobjClient);
        GlobalFree(hobjClient);
        lpclient = NULL;
    }
    EndMyDialogs();
}

/* PicCreate() -
 */
LPPICT PicCreate(LPOLEOBJECT lpObject, LPRECT lprcObject) {
    HANDLE      hpict = NULL;
    LPPICT      lppict = NULL;
    RECT        rc;

    if (lpObject) {
        if (!(hpict = GlobalAlloc(GMEM_MOVEABLE, sizeof(PICT)))
         || !(lppict = (LPPICT)GlobalLock(hpict)))
            goto errRtn;

        /* If size of window is specified, use it; otherwise, retrieve
         * the size of the item synchronously.
         */
        if (lprcObject)
            rc = *lprcObject;
        else
            PicGetBounds(lpObject, &rc);

        /* Store the data in the window itself */
        lppict->hdata           = hpict;
        lppict->lpObject        = lpObject;
        lppict->rc              = rc;
        lppict->fNotReady       = FALSE;
    }
    return lppict;

errRtn:
    ErrorMessage(E_FAILED_TO_CREATE_CHILD_WINDOW);
    if (lppict)
        GlobalUnlock(hpict);
    if (hpict)
        GlobalFree(hpict);

    return NULL;
}

/* PicDelete() - Deletes an object (called when the item window is destroyed).
 */
void FAR PicDelete(LPPICT lppict) {
    HANDLE      hdata;
    LPOLEOBJECT lpObject;

    if (!lppict)
        return;
    
    if (lppict && lppict->lpObject) {
        lpObject = lppict->lpObject;
        lppict->lpObject = NULL;
        /* Wait until the object isn't busy */
        WaitForObject(lpObject);
        if (Error(OleDelete(lpObject)))
            ErrorMessage(E_FAILED_TO_DELETE_OBJECT);
        /* Wait until the object deletion is complete */
        WaitForObject(lpObject);        
    }

    GlobalUnlock(hdata = lppict->hdata);
    GlobalFree(hdata);
}

/* PicDraw() - Draws the item associated with hwnd in the DC hDC.
 */
BOOL FAR PicDraw(LPPICT lppict, HDC hDC, LPRECT lprc,
                 int xHSB, int yVSB, BOOL fPicture, BOOL fFocus) {
    BOOL    fSuccess = FALSE;
    DWORD   ot;
    HANDLE  hdata;
    HFONT   hfont;
    LPOLEOBJECT lpObjectUndo;
    LPSTR   lpdata;
    RECT    rc;
    RECT    rcFocus;
    char    szDesc[CBMESSAGEMAX];
    char    szFileName[CBPATHMAX];
    char    szMessage[CBMESSAGEMAX + CBPATHMAX];
    int     iDelta;
    int     iPane;

    iPane = (lppict == lpobj[CONTENT]);
    lpObjectUndo = (ptyUndo[iPane] == PICTURE)
                 ? ((LPPICT)lpobjUndo[iPane])->lpObject : NULL;

    /* If drawing the Picture, offset by scroll bars and draw */
    if (fPicture) {
        if (IsRectEmpty(&(lppict->rc)))
            PicGetBounds(lppict->lpObject, &(lppict->rc));

        rc = lppict->rc;

        /* If image is smaller than pane, center horizontally */
        if ((iDelta = lprc->right - lppict->rc.right) > 0)
            OffsetRect(&rc, iDelta >> 1, 0);
        else            /* else, use the scroll bar value */
            OffsetRect(&rc, -xHSB, 0);

        /* If image is smaller than pane, center vertically */
        if ((iDelta = lprc->bottom - lppict->rc.bottom) > 0)
            OffsetRect(&rc, 0, iDelta >> 1);
        else            /* else, use the scroll bar value */
            OffsetRect(&rc, 0, -yVSB);


        /* If we have an object, call OleDraw() */
        fSuccess = !Error(OleDraw(lppict->lpObject, hDC, &rc, NULL, NULL));
        if (fFocus)
            DrawFocusRect(hDC, &rc);

        return fSuccess;
    }

    /* Otherwise, draw the description string */
    OleQueryType(lppict->lpObject, &ot);
    if ((ot == OT_LINK
      && Error(OleGetData(lppict->lpObject, vcfLink, &hdata)))
     || (ot == OT_EMBEDDED
      && Error(OleGetData(lppict->lpObject, vcfOwnerLink, &hdata)))
     || (ot == OT_STATIC
      && (!lpObjectUndo
       || Error(OleGetData(lpObjectUndo, vcfOwnerLink, &hdata))))) {
        LoadString(hInst, IDS_OBJECT, szFileName, CBMESSAGEMAX);
        LoadString(hInst, IDS_FROZEN, szDesc, CBMESSAGEMAX);
        goto DrawString;
    }

    if (hdata && (lpdata = GlobalLock(hdata))) {
        switch (ot) {
            case OT_LINK:
                while (*lpdata++) ;
                lstrcpy(szFileName, lpdata);
                Normalize(szFileName);
                LoadString(hInst, IDS_LINKTOFILE, szDesc, CBMESSAGEMAX);
                break;

            case OT_EMBEDDED:
                RegGetClassId(szFileName, lpdata);
                LoadString(hInst, IDS_EMBEDFILE, szDesc, CBMESSAGEMAX);
                break;

            case OT_STATIC:
                RegGetClassId(szFileName, lpdata);
                LoadString(hInst, IDS_FROZEN, szDesc, CBMESSAGEMAX);
                break;
        }
        GlobalUnlock(hdata);

DrawString:
        wsprintf(szMessage, szDesc, (LPSTR)szFileName);

        hfont = SelectObject(hDC, hfontChild);
        DrawText(hDC, szMessage, -1, lprc,
                 DT_NOPREFIX | DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        if (fFocus) {
            rcFocus = *lprc;
            DrawText(hDC, szMessage, -1, &rcFocus, DT_CALCRECT
                   | DT_NOPREFIX | DT_LEFT | DT_TOP | DT_SINGLELINE);
            OffsetRect(&rcFocus, (lprc->left + lprc->right - rcFocus.right) / 2,
                                 (lprc->top + lprc->bottom - rcFocus.bottom) / 2);
            DrawFocusRect(hDC, &rcFocus);
        }

        if (hfont)
            SelectObject(hDC, hfont);
    }
}

/* PicPaste() - Retrieves an object from the clipboard.
 */
LPPICT FAR PicPaste(BOOL fPaste, LPSTR lpstrName) {
    LPOLEOBJECT     lpObject;

    if (!OpenClipboard(hwndFrame))
        return NULL;                    /* Couldn't open the clipboard */

    Hourglass(TRUE);

    /* Don't replace the current object unless we're successful */
    if (fPaste) {
        if (Error(OleCreateFromClip(szProtocol, lpclient, lhcdoc, lpstrName,
                    &lpObject, olerender_draw, 0))) {
            if (Error(OleCreateFromClip(szSProtocol, lpclient, lhcdoc, lpstrName,
                    &lpObject, olerender_draw, 0)))
                lpObject = NULL;

        }
    } else if (Error(OleCreateLinkFromClip(szProtocol, lpclient, lhcdoc, lpstrName,
                                           &lpObject, olerender_draw, 0)))
        lpObject = NULL;

    CloseClipboard();
    Hourglass(FALSE);

    if (!lpObject)
        return NULL;

    return PicCreate(lpObject, NULL);
}

/* Error() - check for OLE function error conditions
 *
 * This function increments cOleWait as appopriate.
 *
 * Pre:      Initialize hwndError to where the focus should return.
 *
 * Returns:  TRUE  iff an immediate error occurred.
 */
BOOL FAR Error(OLESTATUS olestat) {
    DWORD ot;
    int   iPane;

    switch (olestat) {
        case OLE_WAIT_FOR_RELEASE:
            cOleWait++;

        case OLE_OK:
            return FALSE;

        case OLE_ERROR_STATIC:              /* Only happens w/ dbl click */
            ErrorMessage(W_STATIC_OBJECT);
            break;

        case OLE_ERROR_ADVISE_PICT:
        case OLE_ERROR_OPEN:                /* Invalid link? */
        case OLE_ERROR_NAME:
            iPane = (GetTopWindow(hwndFrame) == hwndPane[CONTENT]);
            if ((LPPICT)lpobj[iPane] == NULL)
            {
                ErrorMessage(E_FAILED_TO_CREATE_OBJECT);
                return FALSE;
            }
            else
            {
                OleQueryType(((LPPICT)lpobj[iPane])->lpObject, &ot);
                if (ot == OT_LINK) {
                    if (hwndError == hwndFrame) {
                        if (DialogBoxAfterBlock (hInst, 
                                    MAKEINTRESOURCE(DTINVALIDLINK),
                                    hwndError, lpfnInvalidLink) == IDD_CHANGE)
                            PostMessage(hwndFrame, WM_COMMAND, IDM_LINKS, 0L);
                    } else
                        /* Failed, but already in Link Properties!! */
                        ErrorMessage(E_FAILED_TO_UPDATE_LINK);

                    return FALSE;
                }
            }
            break;

#ifdef DEBUG
    case OLE_BUSY:
        ErrorMessage(E_SERVER_BUSY);
#endif

    default:
        break;
    }
    return TRUE;
}

/* CallBack() - Routine that OLE client DLL calls when events occur.
 *
 * This routine is called when the object has been updated and may
 * need to be redisplayed; if asynchronous operations have completed;
 * and if the application allows the user to cancel long operations
 * (like Painting, or other asynchronous operations).
 */
int FAR PASCAL CallBack(LPOLECLIENT lpclient, OLE_NOTIFICATION flags,
            LPOLEOBJECT lpObject) {
    int iPane;

    switch (flags) {

        case OLE_CLOSED:
            if (fInvisible)
                PostMessage(hwndFrame, WM_SYSCOMMAND, SC_CLOSE, 0L);
            else
                SetFocus(hwndError);
            break;

        case OLE_SAVED:
        case OLE_CHANGED: {
            /* The OLE libraries make sure that we only receive
             * update messages according to the Auto/Manual flags.
             */
            iPane = (pty[CONTENT] == PICTURE
                && ((LPPICT)lpobj[CONTENT])->lpObject == lpObject);

            if (pty[iPane] == PICTURE) {
                ((LPPICT) lpobj[iPane])->fNotReady = FALSE;
                InvalidateRect(hwndPane[iPane], NULL, TRUE);
                SetRect(&(((LPPICT)lpobj[iPane])->rc), 0, 0, 0, 0);
                Dirty();
            }
            break;
    }

        case OLE_RELEASE: {
            if (cOleWait) {
                --cOleWait;
#ifdef OLD              
                if (fBlocked)
                    PostMessage (hwndFrame, WM_UNBLOCK, 0, 0);
#endif              
            } else
                ErrorMessage(E_UNEXPECTED_RELEASE);

            switch (Error(OleQueryReleaseError(lpObject))) {
                case FALSE:
                    switch (OleQueryReleaseMethod(lpObject)) {
                        case OLE_SETUPDATEOPTIONS:
                            iPane = (pty[CONTENT] == PICTURE
                                && ((LPPICT)lpobj[CONTENT])->lpObject == lpObject);

                            PostMessage(hwndPane[iPane], WM_COMMAND,
                                        IDD_LINKDONE, 0L);

                        default:
                            break;
                    }
                    break;

                case TRUE:
                    switch (OleQueryReleaseMethod(lpObject)) {
                        case OLE_DELETE:
                            ErrorMessage(E_FAILED_TO_DELETE_OBJECT); break;
                        case OLE_LOADFROMSTREAM:
                            ErrorMessage(E_FAILED_TO_READ_OBJECT); break;
                        case OLE_LNKPASTE:
                            ErrorMessage(E_GET_FROM_CLIPBOARD_FAILED); break;
                        case OLE_ACTIVATE:
                            ErrorMessage(E_FAILED_TO_LAUNCH_SERVER); break;
                        case OLE_UPDATE:
                            ErrorMessage(E_FAILED_TO_UPDATE); break;
#ifdef OLD                          
                        case OLE_SETUPDATEOPTIONS:
                            ErrorMessage(W_IMPROPER_LINK_OPTIONS); break;
#endif

                        case OLE_RECONNECT:
                            ErrorMessage(E_FAILED_TO_RECONNECT_OBJECT); break;
                        default:
                            break;
                    }
                    break;
            }
            break;
        }

        case OLE_QUERY_RETRY: 
            // if lpObject doesn't match any one of these 4 objects, it means
            // that PicDelete() has been called on lpObject, so there is no
            // point in continueing the RETRIES. 
            // See PicDelete() code for more info.
                
            if ((lpobj[CONTENT] && lpObject == ((LPPICT)lpobj[CONTENT])->lpObject) 
                    || (lpobj[APPEARANCE] && lpObject == ((LPPICT) lpobj[APPEARANCE])->lpObject)
                    || (lpobjUndo[CONTENT] && lpObject == ((LPPICT) lpobjUndo[CONTENT])->lpObject)
                    || (lpobjUndo[APPEARANCE] && lpObject == ((LPPICT) lpobjUndo[APPEARANCE])->lpObject))   
                return TRUE;
            else
                return FALSE;
            
        case OLE_QUERY_PAINT:
            return TRUE;
            break;

        default:
            break;
    }
    return 0;
}

/* WaitForObject() - Waits, dispatching messages, until the object is free.
 *
 * If the object is busy, spin in a dispatch loop.
 */
void WaitForObject(LPOLEOBJECT lpObject) {
    while (OleQueryReleaseStatus(lpObject) == OLE_BUSY)
        ProcessMessage(hwndFrame, hAccTable);
}

/* PicSetUpdateOptions() - Sets the update options of the object.
 *
 * Returns:  TRUE iff the command completed synchronously.
 */
BOOL FAR PicSetUpdateOptions(LPPICT lppict, WORD wParam) {
    OLESTATUS   olestat = OLE_ERROR_GENERIC;

    olestat = OleSetLinkUpdateOptions(lppict->lpObject,
                (wParam == IDD_AUTO) ? oleupdate_always : oleupdate_oncall);

    if (Error(olestat))
        ErrorMessage(E_FAILED_TO_UPDATE_LINK);

    return (olestat == OLE_OK);
}

/* PicReadFromNative() - Reads an object from the pointer lpstr.
 *
 * SIDE EFFECT:  Advances the pointer past the object.
 */
LPPICT FAR PicReadFromNative(LPSTR FAR *lplpstr, LPSTR lpstrName) {
    LPOLEOBJECT         lpObject;
    LPSTR               lpstrStart;
    RECT                rcObject;

    /* Save current position of file pointer */
    lpstrStart = *lplpstr;
    SetFile(SOP_MEMORY, 0, lplpstr);

    /* Load the new object */
    if (Error(OleLoadFromStream((LPOLESTREAM)lpStream, szProtocol,
                                lpclient, lhcdoc, lpstrName, &lpObject))) {

        /* Reset file pointer, and try again */
        *lplpstr = lpstrStart;
        SetFile(SOP_MEMORY, 0, lplpstr);

        /* Read it with the "Static" protocol */
        if (Error(OleLoadFromStream((LPOLESTREAM)lpStream, szSProtocol,
                                    lpclient, lhcdoc, lpstrName, &lpObject)))
            return NULL;
    }
    MemRead(lplpstr, (LPSTR)&rcObject, sizeof(RECT));

    /* Create a window at the right place, and display the object */
    return PicCreate(lpObject, &rcObject);
}


/* PicWriteToNative() - Writes an object to memory.
 *
 * SIDE EFFECT:  Moves pointer to end of written object
 */
DWORD FAR PicWriteToNative(LPPICT lppict, LPOLEOBJECT lpObject, LPSTR FAR *lplpstr) {
    BOOL        fSuccess = FALSE;
    DWORD       cb = 0L;
    
    /* Save the object */
    SetFile(SOP_MEMORY, 0, lplpstr);
    
    if (Error(OleSaveToStream(lpObject, (LPOLESTREAM)lpStream)))
        goto Done;
    
    cb += vcbObject;

    if (lplpstr)
        MemWrite(lplpstr, (LPSTR)&(lppict->rc), sizeof(RECT));

    cb += (DWORD)(sizeof(RECT));

Done:
    return cb;
}


/* Hourglass() - Puts up the hourglass as needed.
 */
void FAR Hourglass(BOOL fOn) {
    if (fOn) {
        if (!(cWait++))
            hcurSaved = SetCursor(hcurWait);
    } else {
        if (!(--cWait) && hcurSaved) {
            SetCursor(hcurSaved);
            hcurSaved = NULL;
        }
    }
}

void FAR PicActivate(LPPICT lppict, WORD wParam) {
    DWORD ot;
    RECT  rc;
    int   iPane;
    BOOL  bAlreadyOpen = FALSE;

    iPane = (lppict == lpobj[CONTENT]);
    OleQueryType(lppict->lpObject, &ot);
    if (ot != OT_STATIC) {
        /* Compute the window dimensions */
        GetClientRect(hwndPane[iPane], (LPRECT)&rc);
        bAlreadyOpen = (OleQueryOpen (lppict->lpObject) == OLE_OK);
                
        /* Open the object */
        if (Error(OleActivate(lppict->lpObject,
                (wParam == IDD_PLAY ? OLE_PLAY : OLE_EDIT), TRUE, TRUE,
                hwndPane[iPane], &rc))) {
            ErrorMessage(E_FAILED_TO_LAUNCH_SERVER);
            goto errRtn;
        }
        else {
            LONG    ot;

            WaitForObject(lppict->lpObject);
            if (!lpobj[iPane])
                goto errRtn;
            
            OleQueryType (lppict->lpObject, &ot);
            if (ot == OT_EMBEDDED)         
                Error(OleSetHostNames(lppict->lpObject, szAppClassName, 
                   (iPane == CONTENT) ? szContent : szAppearance));
        }
        return;
    }
    else
        ErrorMessage(W_STATIC_OBJECT);
    
errRtn:
    if (fInvisible && !bAlreadyOpen)
        PostMessage(hwndFrame, WM_SYSCOMMAND, SC_CLOSE, 0L);
}

void FAR PicUpdate(LPPICT lppict) {
    DWORD ot;

    OleQueryType(lppict->lpObject, &ot);
    if (ot == OT_LINK) {
        if (Error(OleUpdate(lppict->lpObject)))
            ErrorMessage(E_FAILED_TO_UPDATE);
    }
}

void FAR PicFreeze(LPPICT lppict) {
    DWORD   ot;
    LPOLEOBJECT lpObject;
    int         iPane;

    iPane = (lppict == lpobj[CONTENT]);
    OleQueryType(lppict->lpObject, &ot);
    if (ot != OT_STATIC) {
        if (Error(OleObjectConvert(lppict->lpObject, szSProtocol,
                      lpclient, lhcdoc, szCaption[iPane], &lpObject))) {

            ErrorMessage(E_FAILED_TO_FREEZE);
            return;
        }

        if (Error(OleDelete(lppict->lpObject)))
            ErrorMessage(E_FAILED_TO_DELETE_OBJECT);

        lppict->lpObject = lpObject;

        /* Redraw the list box contents */
        PostMessage(hwndError, WM_REDRAW, 0, 0L);
    }
}

void FAR PicChangeLink(LPPICT lppict) {
    HANDLE  hData;
    OLESTATUS   olestat;

    /* Change the link information */
    olestat = OleGetData(lppict->lpObject, vcfLink, &hData);
    if (!Error(olestat) && hData) {
       hData = OfnGetNewLinkName(hwndError, hData);
       if (hData
    && !Error(OleSetData(lppict->lpObject, vcfLink, hData)))
           PostMessage(hwndError, WM_REDRAW, 0, 0L);
    }
}

/* PicCopy() - Puts an object onto the clipboard.
 *
 * Returns:  TRUE iff successful.
 */
BOOL FAR PicCopy(LPPICT lppict) {
    BOOL        fSuccess = FALSE;

    /* If we can't open the clipboard, fail */
    if (!lppict->lpObject || !OpenClipboard(hwndFrame))
        return FALSE;

    /* Empty the clipboard */
    EmptyClipboard();

    /* Successful if we managed to copy to the clipboard */
    fSuccess = !Error(OleCopyToClipboard(lppict->lpObject));

    CloseClipboard();
    return fSuccess;
}

/* PicGetBounds() -
 */
void PicGetBounds(LPOLEOBJECT lpObject, LPRECT lprc) {

    if (IsRectEmpty(lprc)) {
        switch (OleQueryBounds(lpObject, lprc)) {
            case OLE_WAIT_FOR_RELEASE:
                Hourglass(TRUE);
                cOleWait++;
                WaitForObject(lpObject);
                Hourglass(FALSE);

            case OLE_OK:
                /* Map from HIMETRIC into screen coordinates */
                lprc->right  = MulDiv (giXppli, (lprc->right - lprc->left),
                                    HIMETRIC_PER_INCH);
                      
                lprc->bottom = MulDiv (giYppli, (lprc->top - lprc->bottom),
                                    HIMETRIC_PER_INCH);

                lprc->left   = 0;
                lprc->top    = 0;      

            default:
                break;
        }
    }
}

/* PicSaveUndo() - Saves a copy of the object for Undo.
 */
void FAR PicSaveUndo(LPPICT lppict) {
    int iPane = (lppict == lpobj[CONTENT]);
    LPOLEOBJECT lpObject;

    /* Clone the object */
    if (Error(OleClone(lppict->lpObject, lpclient, lhcdoc, szTemp, &lpObject))
     || !lpObject)
        ErrorMessage(W_FAILED_TO_CLONE_UNDO);
    else {
        /* Save the undo, delete the prior Undo */
        DeletePane(iPane, FALSE);
        OleRename(lpObject, szCaption[iPane]);
        lpobj[iPane] = PicCreate(lpObject, &(lppict->rc));
        pty[iPane] = PICTURE;
        if (iPane == CONTENT)
            EnableWindow(hwndPict, TRUE);
    }
}


/* PicPaste() - Creates object from a file
 */
LPPICT PicFromFile (BOOL fEmbedded, LPSTR szFile) {
    LPOLEOBJECT     lpObject;

    Hourglass(TRUE);

    /* Don't replace the current object unless we're successful */
    if (fEmbedded) {
        if (Error(OleCreateFromFile (szProtocol, lpclient, NULL, szFile, 
                            lhcdoc, szCaption[CONTENT], 
                            &lpObject, olerender_draw,0)))
            lpObject = NULL;
    }
    else {
        if (Error(OleCreateLinkFromFile(szProtocol, lpclient, NULL, szFile, 
                            NULL, lhcdoc, szCaption[CONTENT], 
                            &lpObject, olerender_draw, 0)))
            lpObject = NULL;
    }
    
    Hourglass(FALSE);
    
    if (!lpObject)
        return NULL;

    WaitForObject(lpObject);
    return PicCreate(lpObject, NULL);
}


LPOLECLIENT PicCreateClient (FARPROC fnCallBack, LPOLECLIENTVTBL lpclivtbl) {
    
    if (!(hobjClient = GlobalAlloc (GMEM_FIXED | GMEM_ZEROINIT, 
                            sizeof(OLECLIENT))))
        return NULL;
    
    if (!(lpclient = (LPOLECLIENT) GlobalLock (hobjClient))) {
        GlobalFree (hobjClient);
        return NULL;
    }
    
    lpclient->lpvtbl = lpclivtbl;
    lpclient->lpvtbl->CallBack  = MakeProcInstance(fnCallBack, hInst);
    return lpclient;
}

