/*
 * Initialization code for the Pbrush server 
 */
#include <windows.h>
#include <shellapi.h>

#include "pbrush.h"
#include "pbserver.h"

extern OLESERVERVTBL vsrvrvtbl;
extern OLESERVERDOCVTBL vdocvtbl;
extern OLEOBJECTVTBL vitemvtbl;

void InitVTbls(HANDLE hInst) {

    /* Server virtual table */
    vsrvrvtbl.Open	= MakeProcInstance(SrvrOpen, hInst);
    vsrvrvtbl.Create	= MakeProcInstance(SrvrCreate, hInst);
    vsrvrvtbl.CreateFromTemplate = MakeProcInstance(SrvrCreateFromTemplate, hInst);
    vsrvrvtbl.Edit	= MakeProcInstance(SrvrEdit, hInst);
    vsrvrvtbl.Exit	= MakeProcInstance(SrvrExit, hInst);
    vsrvrvtbl.Release	= MakeProcInstance(SrvrRelease, hInst);

    /* Document virtual table */
    vdocvtbl.Save       = MakeProcInstance(DocSave, hInst);
    vdocvtbl.Close      = MakeProcInstance(DocClose, hInst);
    vdocvtbl.GetObject  = MakeProcInstance(DocGetObject, hInst);
    vdocvtbl.Release    = MakeProcInstance(DocRelease, hInst);
    vdocvtbl.SetDocDimensions = MakeProcInstance(DocSetDocDimensions, hInst);
    vdocvtbl.SetHostNames = MakeProcInstance(DocSetHostNames, hInst);
    vdocvtbl.SetColorScheme = MakeProcInstance(DocSetColorScheme, hInst);

    /* Item virtual table */
    vitemvtbl.QueryProtocol = MakeProcInstance((FARPROC)ItemQueryProtocol, hInst);
    vitemvtbl.GetData   = MakeProcInstance(ItemGetData, hInst);
    vitemvtbl.SetData   = MakeProcInstance(ItemSetData, hInst);
    vitemvtbl.Release   = MakeProcInstance(ItemDelete, hInst);
    vitemvtbl.Show      = MakeProcInstance(ItemShow, hInst);
    vitemvtbl.SetBounds = MakeProcInstance(ItemSetBounds, hInst);
    vitemvtbl.SetTargetDevice = MakeProcInstance(ItemSetTargetDevice, hInst);
    vitemvtbl.EnumFormats = MakeProcInstance(ItemEnumFormats, hInst);
    vitemvtbl.SetColorScheme = MakeProcInstance(ItemSetColorScheme, hInst);
    vitemvtbl.DoVerb    = MakeProcInstance(ItemDoVerb, hInst);
}

extern WORD vcfLink;
extern WORD vcfOwnerLink;
extern WORD vcfNative;

extern HANDLE	hServer;
extern PPBSRVR	vpsrvr;

/************************ App Server Functions ************************/
BOOL InitServer(HANDLE hInst) {
    char szPBrushPicture[OBJSTRINGSMAX];
    OLESTATUS   olestat;
    int nRetries=0;
    char szEdit[20];

    /* Register the clipboard format atoms */
    /* Not in the stringtable because they're atom descriptors */
    if (!vcfLink) {
        vcfLink         = RegisterClipboardFormat((LPSTR)"ObjectLink");
        vcfNative       = RegisterClipboardFormat((LPSTR)"Native");
        vcfOwnerLink    = RegisterClipboardFormat((LPSTR)"OwnerLink");
    }
   
    /* Allocate the server... */
    hServer = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(PBSRVR));

    if (!hServer || !(vpsrvr = (PPBSRVR)GlobalLock(hServer)))
        goto errRtn;

    vpsrvr->hsrvr = hServer;
    vpsrvr->olesrvr.lpvtbl = &vsrvrvtbl;

    /* Register it... */
    LoadString(hInst, IDSpicture, szPBrushPicture, KEYNAMESIZE);
    LoadString(hInst, IDSEdit, szEdit, sizeof(szEdit));
Retry:
    olestat = OleRegisterServer((LPSTR)pgmName, (LPOLESERVER)vpsrvr,
                  (LONG FAR *)&vpsrvr->lhsrvr, hInst, OLE_SERVER_MULTI);

    if (olestat != OLE_OK && olestat != OLE_WAIT_FOR_RELEASE)
      {
	HKEY hKeyPBrush, hKeyEdit;

	/* if we have already retried, error out. */
        if (nRetries)
            goto errRtn;
        nRetries++;    

	if (RegCreateKey(HKEY_CLASSES_ROOT, "PBrush", &hKeyPBrush)
	      == ERROR_SUCCESS)
	  {
	    RegSetValue(hKeyPBrush, NULL, REG_SZ, szPBrushPicture, 0);

	    if (RegCreateKey(hKeyPBrush, "protocol\\StdFileEditing", &hKeyEdit)
		  == ERROR_SUCCESS)
	      {
		RegSetValue(hKeyEdit, "server", REG_SZ, "pbrush.exe", 0);
		RegSetValue(hKeyEdit, "verb\\0", REG_SZ, szEdit, 0);
		RegCloseKey(hKeyEdit);
	      }
	    RegCloseKey(hKeyPBrush);
	  }

        goto Retry;
      }

    return TRUE;

errRtn:
    PbrushOkError(E_FAILED_TO_REGISTER_SERVER, MB_ICONHAND);

    /* If we failed, clean up */
    if (vpsrvr) {
        GlobalUnlock(hServer);
        vpsrvr = NULL;
    }

    if (hServer) {
        GlobalFree(hServer);
	hServer = NULL;
    }

    return FALSE;
}

/********************* DOCUMENT FUNCTIONS ********************/
PPBDOC InitDoc(PPBSRVR psrvr, LHSERVERDOC lhdoc, LPSTR lptitle) {
    HANDLE      hdoc = NULL;
    PPBDOC      pdoc = NULL;

    hdoc = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(PBDOC));

    if (!hdoc || !(pdoc = (PPBDOC)GlobalLock(hdoc)))
        goto errRtn;

    pdoc->hdoc = hdoc;

    if (!lhdoc) {
        if (OleRegisterServerDoc(psrvr->lhsrvr, lptitle, (LPOLESERVERDOC)pdoc,
            (LHSERVERDOC FAR *)&pdoc->lhdoc) != OLE_OK)
            goto errRtn;
    } else
        pdoc->lhdoc = lhdoc;

    pdoc->aName = GlobalAddAtom(lptitle);
    pdoc->oledoc.lpvtbl = &vdocvtbl;

    return pdoc;

errRtn:
    PbrushOkError(E_FAILED_TO_REGISTER_DOCUMENT, MB_ICONHAND);

    /* Clean up */
    if (pdoc)
        GlobalUnlock(hdoc);

    if (hdoc)
        GlobalFree(hdoc);

    return NULL;
}
