/* packager.c - OLE object wrapping application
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
#define  CLIENTDOC
#define  STREAM
#define  WIN31
#include <windows.h>
#include <ole.h>
#include <shellapi.h>
#include <penwin.h>
#include "cmdlink.h"
#include "dialog.h"             /* Common dialog headers */
#include "dialogs.h"
#include "embed.h"
#include "icon.h"
#include "olerc.h"
#include "packager.h"
#include "pane.h"               /* Splitter bar and other window misc */
#include "picture.h"            /* OLE client handling module */
#include "register.h"           /* Registration library module */
#include "server.h"             /* OLE server handling module */
#include "virtable.h"


#define CBVERBTEXTMAX 30
#define CBVERBNUMBMAX 8

/* Global Variables */
BOOL            fDirty = FALSE;     /* TRUE iff file needs to be written */
BOOL            fBlocked = FALSE;
BOOL            fEmbedded = FALSE;  /* Editing an embedded object? */
BOOL            fInvisible = FALSE; /* Editing invisibly? */
BOOL            fOleClosed = FALSE; /* Should we send Ole_Closed or not? */
BOOL            fServer = FALSE;    /* Editing with /Embedded flag? */
HANDLE          hAccTable;          /* Application specific accelerator table */
HANDLE          hbrBackground = NULL;/* Fill brush used to paint background */
HANDLE          hInst;              /* Unique instance identifier */
HCURSOR         hcurWait;           /* Hourglass cursor */
HWND            hwndError = NULL;   /* Parent window when Error popup happens */
HWND            hwndFrame;          /* Main window */
LHCLIENTDOC     lhcdoc = NULL;      /* Handle to client document "link" */
char            szEmbedding[] = "-Embedding";   /* Not NLS specific */
char            szEmbedding2[] = "/Embedding";  /* Not NLS specific */
char            szFrameClass[] = "AppClass";    /* Not NLS specific */
char            szNull[] = "";                  /* Not NLS specific */
char            szAppName[CBMESSAGEMAX];        /* Application name */
char            szUntitled[CBMESSAGEMAX];       /* "(Untitled)" string */

char            szObjectMenu[CBSHORTSTRING];    /* "&Object" menu string */
char            szUndo[CBSHORTSTRING];          /* "Undo %s" string */
char            szEdit[CBSHORTSTRING];          /* "Edit" string */
char        szHelpFile[] = SZHELPFILE;  /* packager.hlp */

int             iShow;              /* Show flags; saved if started invisibly */
unsigned int    cOleWait = 0;       /* OLE asynchronous transaction counter */
BOOL            fObjectMenu;        /* does the Object Menu exist? */
BOOL            fDocCleared = FALSE;
LPSAMPDOC       vlptempdoc = NULL;

int             giXppli = DEF_LOGPIXELSX; /* Number of pixels per logical */
int             giYppli = DEF_LOGPIXELSY; /* inch along width and height */

extern  char    szContent[];
extern  char    szAppearance[];
extern  char    szDummy[];

extern  BOOL    fEmbedded;          /* Editing an embedded object? */
extern  BOOL    fDocExists;
extern  FARPROC lpGetTaskWndProc = NULL;
extern  LPVOID  lpobj[], lpobjUndo[];
extern  BOOL    fEmbObjectOpen;

/* Private functions */
void        Clear(HWND hwndItem);
void        DeregisterDoc(void);
void        EndInstance(void);
BOOL        InitApplication(HANDLE hInst);
BOOL        InitInstance(HANDLE hInst);
OLESTATUS   ProcessCmdLine(LPSTR lpstrCmdLine, int nCmdShow);
void        Raise(int iPane);
BOOL        ReadFromFile(LPSTR lpstrFile);
void        SaveAsNeeded(void);
void        UpdateMenu(HMENU hMenu);
void        UpdateObjectMenuItem(HMENU hMenu);
void        WaitForAllObjects(void);
BOOL        WriteToFile(void);
int         atoi( char s[] );
void        SendOleClosed(void);
void        CreateUntitled(void);

void        MakePenAware(void);
void        MakePenUnaware(void);
void NEAR PASCAL MakeMenuString(char *szCtrl, char *szMenuStr, char *szVerb, char *szClass, char *szObject);

#ifdef TOOLHELPER
extern void TermToolHelp(LPEMBED);
#endif

void FAR    ExecuteVerb(int iVerb);
BOOL FAR PASCAL fnFailedUpdate (HWND hDlg, WORD message, WORD wParam, DWORD lParam);

#define MenuFlag(b)    ((b) ? MF_ENABLED : MF_GRAYED)

// Pointer to function RegisterPenApp()
VOID (FAR PASCAL *RegPen) (WORD, BOOL) = NULL;

/* Exported window procedures */
long FAR PASCAL FrameWndProc(HWND, unsigned, WORD, LONG);

/* WinMain() - Main Windows routine
 */
int PASCAL WinMain(HANDLE hInstance, HANDLE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {

    MSG     msg;
    
    /* Store the application instance number */
    hInst = hInstance;

    /* Initialize application global information (window classes) */
    if (!hPrevInstance)
        if (!InitApplication(hInst))
            return FALSE;

    /* Initialize instance-specific information */
    if (!InitInstance(hInst) || !InitClient(hInst))
        goto errRtn;

    if (!(vfServer = InitServer(hInst)))
        goto errRtn;
    
    MakePenAware();
    if (ProcessCmdLine(lpCmdLine, nCmdShow) != OLE_OK) {
        DeleteServer(vlpsrvr);
        goto errRtn;
    }
 
    // if blocking happened in SrvrOpen(), then wait for object to be created
    if (fBlocked)
        WaitForObject(((LPPICT)(lpobj[CONTENT]))->lpObject);    
     
    /* Main message loop */
    while (TRUE) {
        if (fBlocked && vlpsrvr) {
            BOOL        bMore = TRUE;
            LHSERVER    lhsrvr = vlpsrvr->lhsrvr;
                
            fBlocked = FALSE;
            while (bMore) {
                if (OleUnblockServer (lhsrvr, &bMore) != OLE_OK)
                    break;
                
                if (fBlocked)
                    break;
            }
        }
        
        if (!GetMessage(&msg, NULL, NULL, NULL))
            break;
        
        if (!TranslateAccelerator(hwndFrame, hAccTable, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg); 
        }
        
        // to support actiavtion of file based object though Ole mechanism
        // we create a linked object out of file and then activate it. But 
        // we don't get any notification when server closes the document.
        // Using the following meachanism we find it out and then grab the 
        // contents from file
        if (fEmbObjectOpen) {
            LPEMBED lpembed = (LPEMBED) (lpobj[CONTENT]);
            if (OleQueryOpen (lpembed->lpLinkObj) != OLE_OK) {
                fEmbObjectOpen = FALSE;
                EmbRead (lpembed);
                EmbDeleteLinkObject (lpembed);
                if (fInvisible)
                    PostMessage(hwndFrame, WM_SYSCOMMAND, SC_CLOSE, 0L);
            }
        }
    }
    goto cleanup;

errRtn:
    if (hwndFrame)
        DestroyWindow(hwndFrame);
    
cleanup:
    EndServer();
    EndClient();
    MakePenUnaware();
    EndInstance();
    return FALSE;
}

/* InitApplication() - Do application "global" initialization.
 *
 * This function registers the window classes used by the application.
 * Returns:  TRUE iff successful.
 */
BOOL InitApplication(HANDLE hInst) {
    WNDCLASS  wc;

    wc.style            = NULL;
    wc.lpfnWndProc      = FrameWndProc;
    wc.cbClsExtra       = 0;
    wc.cbWndExtra       = 0;
    wc.hInstance        = hInst;
    wc.hIcon            = LoadIcon(hInst, MAKEINTRESOURCE(ID_APPLICATION));
    wc.hCursor          = LoadCursor(hInst, MAKEINTRESOURCE(SPLIT));
    wc.hbrBackground    = COLOR_APPWORKSPACE + 1;
    wc.lpszMenuName     = MAKEINTRESOURCE(ID_APPLICATION);
    wc.lpszClassName    = szFrameClass;

    if (!RegisterClass(&wc))
        return FALSE;

    return InitPaneClasses(hInst);
}

/* InitInstance() - Handles the instance-specific initialization.
 *
 * This function creates the main application window.
 * Returns:  TRUE iff successful.
 */
BOOL InitInstance(HANDLE hInst) {
    HDC hDC;
    
    hAccTable       = LoadAccelerators(hInst, MAKEINTRESOURCE(ID_APPLICATION));
    hbrBackground   = CreateSolidBrush(GetSysColor(COLOR_APPWORKSPACE));
    hcurWait        = LoadCursor(NULL, IDC_WAIT);

    /* Load the string resources */
    LoadString(hInst, IDS_APPNAME, szAppName, CBMESSAGEMAX);
    LoadString(hInst, IDS_UNTITLED, szUntitled, CBMESSAGEMAX);

    /* Create the Main Window */
    if (!(hwndError = hwndFrame = CreateWindow(szFrameClass, szAppName,
                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME
               | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
                CW_USEDEFAULT, CW_USEDEFAULT,   /* Default position... */
                CW_USEDEFAULT, CW_USEDEFAULT,   /* ... and size */
                NULL, NULL, hInst, NULL)))
        return FALSE;
    

    /* Initialize the registration database */
    RegInit(hInst);

    /* Set the correct caption string */
    OfnInit(hInst);
    lpGetTaskWndProc = MakeProcInstance (GetTaskWndProc, hInst);
    lpobj[CONTENT] = lpobj[APPEARANCE] = NULL;
    lpobjUndo[CONTENT] = lpobjUndo[APPEARANCE] = NULL;

    LoadString(hInst, IDS_EDIT, szEdit, CBSHORTSTRING);     
    LoadString(hInst, IDS_OBJECT_MENU, szObjectMenu, CBSHORTSTRING); 
    LoadString(hInst, IDS_UNDO_MENU, szUndo, CBSHORTSTRING); 
    LoadString(hInst, IDS_GENERIC, szDummy, CBSHORTSTRING); 
    LoadString(hInst, IDS_CONTENT_OBJECT, szContent, CBMESSAGEMAX); 
    LoadString(hInst, IDS_APPEARANCE_OBJECT, szAppearance, CBMESSAGEMAX); 

    // Initialize global variables with LOGPIXELSX and LOGPIXELSY
        
    if (hDC = GetDC (NULL)) {      // Get the hDC of the desktop window
        giXppli = GetDeviceCaps (hDC, LOGPIXELSX);
        giYppli = GetDeviceCaps (hDC, LOGPIXELSY);
        ReleaseDC (NULL, hDC);
    }
    
    return InitPanes(hInst);
}

/* EndInstance() - Instance-specific termination code.
 */
void EndInstance(void) {
    if (hbrBackground)
        DeleteObject(hbrBackground);

    /* Close the registration database */
    RegTerm();
    if (lpGetTaskWndProc)
        FreeProcInstance (lpGetTaskWndProc);
    EndPanes();
}

/* FrameWndProc() - Frame window procedure.
 *
 * This function is the message handler for the application frame window.
 */
long FAR PASCAL FrameWndProc(HWND hwnd, unsigned msg, WORD wParam, LONG lParam) {
    int     cScratch = 0;
    BOOL    fSuccess = FALSE;
    
    if (SplitterFrame(hwnd, msg, wParam, lParam))
        return DefWindowProc(hwnd, msg, wParam, lParam);

    switch (msg) {
#ifdef TOOLHELPER
        case WM_READEMBEDDED:
            if (pty[CONTENT] == PEMBED) {
                /* The task is all done */              
                TermToolHelp(lpobj[CONTENT]); 
                EmbRead (lpobj[CONTENT]);
                if (fInvisible)
                    PostMessage(hwndFrame, WM_SYSCOMMAND, SC_CLOSE, 0L);
            }
            break;
#endif
        case WM_INITMENU:
            UpdateMenu((HMENU)wParam);
            break;

        case WM_COMMAND:
            switch (wParam) {
                case IDM_NEXTWINDOW:
                    /* Special trickery works because APP = 0 & CONTENT = 1 */
                    Raise(GetTopWindow(hwnd) != hwndPane[CONTENT]);
                    break;

                case IDM_NEW:
                    /* Save the current file (if needed) */
                    SaveAsNeeded();

                    /* delete the current doc, and create untitled document */
                    CreateUntitled();                   
                    break;

                case IDM_IMPORT:
                    if (!OfnGetName(hwnd, IDM_IMPORT))
                        break;

                    Hourglass(TRUE);
                    DeletePane(CONTENT, TRUE);
                    if (!ReadFromFile(szFileName))
                        ErrorMessage(E_FAILED_TO_READ_FILE);
                    InvalidateRect(hwndPane[CONTENT], NULL, TRUE);
                    Dirty();
                    if (!pty[APPEARANCE]) {
                        if (lpobj[APPEARANCE] = IconCreateFromFile(szFileName)) {
                            pty[APPEARANCE] = ICON;
                            InvalidateRect(hwndPane[APPEARANCE], NULL, TRUE);
                        }
                    }
                    Hourglass(FALSE);
                    break;

                case IDM_EXPORT:
                    if (!OfnGetName(hwnd, IDM_EXPORT))
                        return 0L;          /* Operation cancelled */

                    Hourglass(TRUE);
                    if (!WriteToFile())
                        ErrorMessage(E_FAILED_TO_SAVE_FILE);
                    Hourglass(FALSE);
                    break;

                case IDM_UPDATE: {
                    OLESTATUS   retval;
                    
                    if (Error(OleSavedClientDoc(lhcdoc)))
                        ErrorMessage(W_FAILED_TO_NOTIFY);

                    if ((retval= OleSavedServerDoc (vlpdoc->lhdoc)) == OLE_OK)
                        fDirty = FALSE;
                    else if (retval == OLE_ERROR_CANT_UPDATE_CLIENT) {
                        /* The client doesn't take updates on Save. Let the
                           user explicitly update and exit, or continue with
                           the editing. */
                        
                        if (!MyDialogBox(DTFAILEDUPDATE, hwndFrame, fnFailedUpdate)) {
                            // update the object and exit 
                            fOleClosed = TRUE;
                            DeregisterDoc();
                            DeleteServer(vlpsrvr);
                        }
                    }
                    else {
                        Error(retval);
                    }
                    
                    break;
                }
                
                case IDM_EXIT:
                    SendMessage(hwnd, WM_SYSCOMMAND, SC_CLOSE, 0L);
                    return 0L;
                    break;

                case IDM_COMMAND:
                    Raise(CONTENT);
                    DeletePane(CONTENT, FALSE);
                    if (ptyUndo[CONTENT] != CMDLINK)
                        lpobj[CONTENT] = CmlCreate(szNull, FALSE);
                    else
                        lpobj[CONTENT] = CmlClone(lpobjUndo[CONTENT]);

                    if (lpobj[CONTENT])
                        pty[CONTENT] = CMDLINK;

                    if (lpobj[CONTENT] && ChangeCmdLine(lpobj[CONTENT])) {
                        InvalidateRect(hwndPane[CONTENT], NULL, TRUE);
                        Dirty();
                    } else {
                        CmlDelete(lpobj[CONTENT]);
                        pty[CONTENT] = NOTHING;
                        lpobj[CONTENT] = NULL;
                        SendMessage(hwndPane[CONTENT], WM_COMMAND, IDM_UNDO, 0L);
                    }
                    break;

                case IDM_INSERTICON:
                    PostMessage (hwndBar[APPEARANCE], WM_COMMAND, 
                        IDM_INSERTICON, 0L);
                    break;
                    
                case IDM_DESC:
                case IDM_PICT:
                    PostMessage(hwndBar[CONTENT], WM_COMMAND, wParam, 0L);
                    break;
                    
                case IDM_LABEL:
                    Raise(APPEARANCE);
                    if (pty[APPEARANCE] != ICON)
                        break;

                    ChangeLabel(lpobj[APPEARANCE]);
                    InvalidateRect(hwndPane[APPEARANCE], NULL, TRUE);
                    Dirty();
                    break;

                case IDM_COPYPACKAGE:
                    if (!CopyObjects())
                        ErrorMessage(E_CLIPBOARD_COPY_FAILED);
                    break;

                case IDM_PASTE:
                    /* Check to see if we are pasting a packaged object */
                    if (IsClipboardFormatAvailable(vcfNative)
                     && IsClipboardFormatAvailable(vcfOwnerLink)) {
                        HANDLE  hData;
                        HANDLE  hData2;
                        LPSTR   lpData;

                        OpenClipboard(hwndFrame);
                        hData = GetClipboardData(vcfOwnerLink);
                        if (lpData = GlobalLock(hData)) {
                            /* If it's the packager, get the native data */
                            if (!lstrcmpi(lpData, szAppClassName)
                             && (hData2 = GetClipboardData(vcfNative)))
                                fSuccess = PutNative(hData2);

                            /* Unlock the clipboard Owner Link data */
                            GlobalUnlock(hData);
                        }
                        CloseClipboard();
                    }

                    /* Did we successfully read the native data? */
                    if (fSuccess)
                        break;

                    /* ... guess not (maybe not Package!) */
                    PostMessage(GetTopWindow(hwnd), msg, wParam, lParam);
                    break;

                case IDM_OBJECT:
                    ExecuteVerb(0);     // Execute the ONLY verb
                    break;

                /* Help Stuff */
                case IDM_INDEX:
                    WinHelp(hwndFrame, szHelpFile, HELP_INDEX, 0L);
                    break;

                case IDM_SEARCH:
                    WinHelp(hwndFrame, szHelpFile, HELP_PARTIALKEY, 
                        (DWORD)((LPSTR)""));
                    break;
                    
                case IDM_USINGHELP:
                    WinHelp(hwndFrame, szHelpFile, HELP_HELPONHELP,0L);
                    break;

                case IDM_ABOUT:
                    ShellAbout(hwnd, szAppName, "",
                        LoadIcon(hInst, MAKEINTRESOURCE(ID_APPLICATION)));
                    break;
                    
                default:
                    if( (wParam >= IDM_VERBMIN) && (wParam <= IDM_VERBMAX) ) {
                        // An object verb has been selected
                        // (Hmm.  Did you know that an 'object verb' was a noun?)
                        ExecuteVerb(wParam - IDM_VERBMIN);
                    } else
                        PostMessage(GetTopWindow(hwnd), msg, wParam, lParam);
                    break;
            }
            break;

        case WM_CLOSE:
            
            /* Update if necessary by notifying the server that we are closing
               down, and revoke the server.
             */
            
            SaveAsNeeded();
            SendOleClosed();
            DeleteServer(vlpsrvr);

            return 0L;
            break;

        case WM_DESTROY:
        /* Clean up */
            WinHelp(hwndFrame, szHelpFile, HELP_QUIT, 0L);
            PostQuitMessage(0);
            return 0L;
            break;
#ifdef OLD
        case WM_UNBLOCK: {
            BOOL bMore = TRUE;
            
            fBlocked = FALSE;
            while (bMore)
                OleUnblockServer (vlpsrvr->lhsrvr, &bMore);
            break;    
        }
#endif        
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0L;

}

/* SetTitle() - Sets the window caption to the current filename.
 *
 * If szFileName is NULL, the caption will be set to "(Untitled)".
 * If DocSetHostNames() is called with a client app name, that name
 * will be prepended.
 *
 * For the Embedded case, the "Embedded #n" string is stored in
 * "Untitled", and is always displayed regardless of the file name.
 */
void FAR SetTitle(BOOL fRegistering) {
    char szTitle[CBMESSAGEMAX + CBPATHMAX];

    if (!fEmbedded) {
        wsprintf(szTitle, "%s%s%s - %s", (LPSTR)szClientName,
             (*szClientName) ? (LPSTR)" " : (LPSTR)"",
             (LPSTR)szAppName, (LPSTR)szUntitled);
    }
    else {
        char szEmbnameContent[CBSHORTSTRING];
        
        LoadString(hInst, IDS_EMBNAME_CONTENT, szEmbnameContent,
            CBSHORTSTRING);

        wsprintf(szTitle, "%s - %s %s", (LPSTR)szAppName, 
            (LPSTR) szEmbnameContent, (LPSTR)szUntitled);
    }
    
    /* Perform the client document registration */
    if (lhcdoc) {
        if (Error(OleRenameClientDoc(lhcdoc, szUntitled)))
            ErrorMessage(W_FAILED_TO_NOTIFY);

        if (!fRegistering)
            ChangeDocName(&vlpdoc, szUntitled);
    } else {
        if (Error(OleRegisterClientDoc(szAppClassName, szUntitled, 0L, &lhcdoc))) {
            ErrorMessage(W_FAILED_TO_NOTIFY);
            lhcdoc = NULL;
        }

        /* New file, so re-register it */
        if (!fRegistering)
            vlpdoc = InitDoc(vlpsrvr, NULL, szUntitled);
    }

    if (IsWindow(hwndFrame))
        SetWindowText(hwndFrame, szTitle);
}

/* InitFile() - Reinitializes the title bar, etc... when editing a New file.
 */
void FAR InitFile(BOOL fOpen) {
    fDirty = FALSE;

    /* Deregister the edited document, and wipe out the objects. */
    DeregisterDoc();

    /* Reset the title bar, and register the OLE client document */
    SetTitle(FALSE);
}

/* SaveAsNeeded() - Saves the file iff it has been modified. It's assumed that
 *                  after this routine is called this document is going to be
 *                  closed. If that's not true, then this routine may have to
 *                  be rewritten.
 */
void SaveAsNeeded(void) {
    fOleClosed = FALSE;

    if (fDirty && fEmbedded && (lpobj[APPEARANCE] || lpobj[CONTENT])) {
        char    sz[CBMESSAGEMAX];
        char    sz2[CBMESSAGEMAX + CBPATHMAX];

        if (fInvisible) {
            SendDocChangeMsg(vlpdoc, OLE_CLOSED);
            return;
        }

        LoadString(hInst, fEmbedded ? IDS_MAYBEUPDATE : IDS_MAYBESAVE,
                   sz, CBMESSAGEMAX);
        wsprintf(sz2, sz, (LPSTR)szUntitled);

        /* Ask "Do you wish to save your changes?" */
        if (MessageBoxAfterBlock (hwndFrame, sz2, szAppName,
                       MB_YESNO | MB_ICONQUESTION) == IDYES) {
            fOleClosed = TRUE;
            return;
        }

        /* If not saving changes, revert the document */
        else if (OleRevertClientDoc(lhcdoc))
            ErrorMessage(W_FAILED_TO_NOTIFY);
    }
}

/* WriteToFile() - Writes the current document to a file.
 *
 * Returns:  TRUE iff successful.
 */
BOOL WriteToFile(void) {
    BOOL        fSuccess = FALSE;
    OFSTRUCT    reopenbuf;
    int         fh;
    char        szDesc[CBMESSAGEMAX];
    char        szMessage[CBMESSAGEMAX + CBPATHMAX];

    if (OpenFile((LPSTR)szFileName, (LPOFSTRUCT) &reopenbuf, OF_EXIST) != -1){
        // File exists, query for overwrite!    
        LoadString(hInst, IDS_OVERWRITE, szDesc, CBMESSAGEMAX);
        wsprintf(szMessage, szDesc, (LPSTR)szFileName);     
        if (MessageBoxAfterBlock (hwndFrame, szMessage, szAppName, 
                MB_YESNO | MB_ICONEXCLAMATION) == IDNO)
            return TRUE;
    }       
        
    /* Take care of this earlier? */
    if ((fh =_lcreat((LPSTR)szFileName, 0)) <= 0) {
        LoadString(hInst, IDS_INVALID_FILENAME, szDesc, CBMESSAGEMAX);       
        wsprintf(szMessage, szDesc, (LPSTR)szFileName);     
        MessageBoxAfterBlock (hwndFrame, szMessage, szAppName, MB_OK);
        return FALSE;
    }

    Hourglass(TRUE);

    /* Go to the top of the file */
    _llseek(fh, 0L, 0);

    EmbWriteToFile(lpobj[CONTENT], fh);
    fSuccess = TRUE;

    /* Close the file, and return */
    _lclose(fh);
    fDirty = FALSE;
    Hourglass(FALSE);
    return fSuccess;
}

/* ReadFromFile() - Reads OLE objects from a file.
 *
 * Reads as many objects as it can, in upwards order (better error recovery).
 * Returns: TRUE iff successful.
 */
BOOL ReadFromFile(LPSTR lpstrFile) {
    BOOL            fSuccess = FALSE;

    Hourglass(TRUE);

    /* Read in each object and get them in the right order */
    if (!(lpobj[CONTENT] = EmbCreate(lpstrFile))) {
        ErrorMessage(E_FAILED_TO_READ_OBJECT);
        goto Error;
    }
    pty[CONTENT] = PEMBED;

    fSuccess = TRUE;

Error:
    fDirty = FALSE;
    Hourglass(FALSE);
    return fSuccess;
}

/* ErrorMessage() - Pops up a message box containing a string table message.
 *
 * Pre:  Assigns "hwndError" to be its parent, so focus will return properly.
 */
void ErrorMessage(WORD id) {
    char sz[300];

    if (IsWindow(hwndError)) {
        LoadString(hInst, id, sz, sizeof(sz));
        MessageBoxAfterBlock (hwndError, sz, szAppName, 
                MB_OK | MB_ICONEXCLAMATION);
    }
}

/* ProcessMessage() - Spin in a message dispatch loop.
 */
BOOL FAR ProcessMessage(HWND hwndFrame, HANDLE hAccTable) {
    BOOL    fReturn;
    MSG     msg;

    if (fReturn = GetMessage(&msg, NULL, NULL, NULL)) {
        if (!TranslateAccelerator(hwndFrame, hAccTable, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg); 
        }
    }
    return fReturn;
}

/* Contains() - Determines whether a string matches a pattern.
 * This could be more intelligent, but it is scarcely executed.
 *
 * Returns: Non-NULL iff lpPattern is a substring of lpString.
 */
LPSTR FAR Contains(LPSTR lpString, LPSTR lpPattern) {
    LPSTR lpSubstr;
    LPSTR lpPat;

    while (TRUE) {
        /* Match the first character */
        while (*lpString && *lpString != *lpPattern)
            lpString++;

        /* We are at the end of the string, fail... */
        if (!(*lpString))
            return NULL;

        /* If we have a match, try to match the entire pattern string */
        lpPat = lpPattern;
        lpSubstr = lpString;
        while (*lpPat && *lpSubstr && *lpPat == *lpSubstr)
            lpPat++, lpSubstr++;

        /* We are at the end of the pattern, success!  Wipe out the pattern */
        if (!(*lpPat))
            return lpString;

        /* We are at the end of the string, failure... */
        if (!(*lpSubstr))
            return NULL;

        lpString++;
    }
}

/* ProcessCmdLine() - Processes the command line options.
 */
OLESTATUS ProcessCmdLine(LPSTR lpCmdLine, int nCmdShow) {

    OLESTATUS retval = OLE_OK;

    /* Does the command line contain "/Embedding"? */
    if (fServer = fInvisible = (Contains(lpCmdLine, (LPSTR)szEmbedding)
                             || Contains(lpCmdLine, (LPSTR)szEmbedding2))) {

        /* If we have a file name, register it NOW! */

        lpCmdLine += lstrlen(szEmbedding);
        
        while (*lpCmdLine && *lpCmdLine == ' ')
            lpCmdLine++;
        
        if (*lpCmdLine) {
            retval = (vlpsrvr->olesrvr.lpvtbl->Open)((LPOLESERVER)vlpsrvr, 
                                            NULL, lpCmdLine, 
                                            (LPOLESERVERDOC FAR *)&vlpdoc);
            if (retval != OLE_OK)
                return retval;
        }

        fDirty = FALSE;
        iShow = nCmdShow;
        
    } else {
        ShowWindow(hwndFrame, nCmdShow);
        SendMessage(hwndFrame, WM_COMMAND, IDM_NEW, 0L);
    }
    return retval;
}

/* Dirty() - This function is called each time the document is soiled.
 */
void FAR Dirty(void) {
    fDirty = TRUE;
    SendDocChangeMsg(vlpdoc, OLE_CHANGED);
}

/* WaitForAllObjects() - Wait for asynchronous operations to complete.
 *
 * We don't use ProcessMessage() because we want to terminate as quickly
 * as possible, and we don't want to allow any structured user input.
 */
void WaitForAllObjects(void) {
    if (cOleWait) {
        MSG msgWait;

        while (cOleWait) {
            if (GetMessage(&msgWait, NULL, NULL, NULL))
                DispatchMessage(&msgWait);
        }
    }
}

/* DeregisterDoc() - Deregisters the currently edited document.
 */
void DeregisterDoc(void) {

    fDocCleared = TRUE;
    
    SendOleClosed();

    /* Destroy all the objects */
    DeletePane(APPEARANCE, TRUE);
    DeletePane(CONTENT, TRUE);

    /* Wait for the objects to be deleted */
    WaitForAllObjects();

    if (vlpdoc) {
        LHSERVERDOC lhdoc = vlpdoc->lhdoc;
        
        vlpdoc = NULL;
        OleRevokeServerDoc(lhdoc);
    }
    
    /* Release the document */
    if (lhcdoc) {
        if (Error(OleRevokeClientDoc(lhcdoc)))
            ErrorMessage(W_FAILED_TO_NOTIFY);

        lhcdoc = NULL;
    }
}

void UpdateMenu(HMENU hmenu) {
    int iPane;
    int mf;

    iPane = (GetTopWindow(hwndFrame) == hwndPane[CONTENT]);
    EnableMenuItem(hmenu, IDM_EXPORT, MenuFlag(pty[CONTENT] == PEMBED));
    EnableMenuItem(hmenu, IDM_CLEAR, MenuFlag(pty[iPane]));
    EnableMenuItem(hmenu, IDM_UNDO, MenuFlag(ptyUndo[iPane]));
    
    EnableMenuItem(hmenu, IDM_UPDATE, (fEmbedded ? MF_ENABLED: MF_GRAYED));

    if (((iPane == APPEARANCE) && pty[iPane]) || (pty[iPane] == PICTURE)) {
        EnableMenuItem(hmenu, IDM_CUT, MF_ENABLED);
        EnableMenuItem(hmenu, IDM_COPY, MF_ENABLED);
    }
    else {
        EnableMenuItem(hmenu, IDM_CUT, MF_GRAYED);
        EnableMenuItem(hmenu, IDM_COPY, MF_GRAYED);
    }
    
    if (pty[iPane] == PICTURE) {
        LPPICT  lppict = lpobj[iPane];
        DWORD   ot;

        mf = MF_GRAYED;
        if (lppict->lpObject) {
            OleQueryType(lppict->lpObject, &ot);

            /* Enable Links... only if we have a linked object */
            mf = MenuFlag(ot == OT_LINK);
        }
        EnableMenuItem(hmenu, IDM_LINKS, mf);
        EnableMenuItem(hmenu, IDM_LABEL, MF_GRAYED);
    } else {
        EnableMenuItem(hmenu, IDM_LINKS, MF_GRAYED);
        EnableMenuItem(hmenu, IDM_LABEL, MenuFlag(pty[APPEARANCE] == ICON));
    }

    UpdateObjectMenuItem( GetSubMenu(hmenu,POS_EDITMENU) );
    mf = MenuFlag(OleQueryCreateFromClip(szProtocol, olerender_draw, 0) == OLE_OK
             || OleQueryCreateFromClip(szSProtocol, olerender_draw, 0) == OLE_OK);
    EnableMenuItem(hmenu, IDM_PASTE, mf);

    if (iPane == CONTENT) {
        if (IsClipboardFormatAvailable(vcfFileName)) 
            EnableMenuItem(hmenu, IDM_PASTELINK, MF_ENABLED);           
        else {
            mf = MenuFlag(OleQueryLinkFromClip(szProtocol, 
                                olerender_draw, 0) == OLE_OK);
            EnableMenuItem(hmenu, IDM_PASTELINK, mf);
        }
    }
    else {
        EnableMenuItem(hmenu, IDM_PASTELINK, MF_GRAYED);
    }
    
    mf = MenuFlag(pty[CONTENT] && pty[APPEARANCE]);
    EnableMenuItem(hmenu, IDM_COPYPACKAGE, mf);
}

/* UpdateObjectMenuItem - If there are items in the selection, add the
 *                        menu, with a possible popup depending on the
 *                        number of verbs.
 */
void UpdateObjectMenuItem(HMENU hMenu)
{
    int             cVerbs = 0;             /* how many verbs in list */
    HWND            hwndItem=NULL;
    int             iPane;
    LONG            objtype;
    LPPICT          lpPict;
    char            szWordOrder2[10], szWordOrder3[10];

    if (!hMenu)
        return;
    
    DeleteMenu(hMenu, POS_OBJECT, MF_BYPOSITION );

    LoadString(hInst, IDS_POPUPVERBS, szWordOrder2, sizeof(szWordOrder2));
    LoadString(hInst, IDS_SINGLEVERB, szWordOrder3, sizeof(szWordOrder3));

    /** CASES:
        object supports 0 verbs          "<Object Class> Object"
        object supports 1 verb == edit   "<Object Class> Object"
        object supports 1 verb != edit   "<verb> <Object Class> Object"
        object supports more than 1 verb "<Object Class> Object" => verbs
    **/

    iPane = ((hwndItem = GetTopWindow(hwndFrame)) == hwndPane[CONTENT]);
    lpPict = lpobj[iPane];

    if (lpPict)
    if (OleQueryType(lpPict->lpObject, &objtype) == OLE_OK)
    if (hwndItem && ( pty[iPane] == PICTURE ))
    if (objtype != OT_STATIC)
    {
        HANDLE hData=NULL;
        LPSTR lpstrData;

        if (OleGetData(lpPict->lpObject, 
                objtype == OT_LINK ? vcfLink: vcfOwnerLink, 
                &hData) == OLE_OK) 
        {

            /* Both link formats are:  "szClass0szDocument0szItem00" */
            if (lpstrData = GlobalLock(hData)) 
            {
                DWORD dwSize = KEYNAMESIZE;
                char szClass[KEYNAMESIZE], szBuffer[200];
                char szVerb[KEYNAMESIZE];
                HANDLE hPopupNew=NULL;

                /* get real language class of object in szClass for menu */              
                if (RegQueryValue(HKEY_CLASSES_ROOT, lpstrData, szClass, &dwSize))
                    lstrcpy(szClass, lpstrData);    /* if above call failed */
                GlobalUnlock(hData);

                /* append class key */
                for (cVerbs=0; ;++cVerbs)
                {
                    dwSize = KEYNAMESIZE;
                    wsprintf(szBuffer, "%s\\protocol\\StdFileEditing\\verb\\%d", (LPSTR)lpstrData,cVerbs);
                    if (RegQueryValue(HKEY_CLASSES_ROOT, szBuffer, szVerb, &dwSize))
                        break;

                    if (hPopupNew == NULL)
                        hPopupNew = CreatePopupMenu();

                    InsertMenu(hPopupNew, -1, MF_BYPOSITION, IDM_VERBMIN+cVerbs, szVerb);
                }

                if (cVerbs == 0)
                {
                    MakeMenuString(szWordOrder3, szBuffer, szEdit, szClass, szObjectMenu);
                    InsertMenu(hMenu, POS_OBJECT, MF_BYPOSITION, 
                        IDM_VERBMIN, szBuffer);
                }
                else if (cVerbs == 1)
                {
                    MakeMenuString(szWordOrder3, szBuffer, szVerb, szClass, szObjectMenu);
                    InsertMenu(hMenu, POS_OBJECT, MF_BYPOSITION, 
                        IDM_VERBMIN, szBuffer);
                    DestroyMenu(hPopupNew);
                }
                else // > 1 verbs
                {
                    MakeMenuString(szWordOrder2, szBuffer, NULL, szClass, szObjectMenu);
                    InsertMenu(hMenu, POS_OBJECT, MF_BYPOSITION | MF_POPUP,
                        hPopupNew, szBuffer);
                }
                
                EnableMenuItem(hMenu, POS_OBJECT, MF_ENABLED|MF_BYPOSITION);
                return;
            }
        }
    }

    /* error if got to here */
    InsertMenu(hMenu, POS_OBJECT, MF_BYPOSITION, NULL, szObjectMenu);
    EnableMenuItem(hMenu, POS_OBJECT, MF_GRAYED|MF_BYPOSITION);
}

int atoi( char s[] ) {
   int i, n = 0;

   for( i=0; s[i] >= '0' && s[i] <= '9'; ++i )
       n = 10 * n + (s[i]-'0');

   return(n);
}

/* ExecuteVerb() - Find the proper verb to execute for each selected item
 */
void FAR ExecuteVerb(int iVerb) {
    HWND        hwndItem;
    int         iPane;
    RECT        rc;

    iPane = ((hwndItem = GetTopWindow(hwndFrame)) == hwndPane[CONTENT]);

    GetClientRect(hwndItem, (LPRECT)&rc);
    /* Execute the correct verb for this object */
    if (Error(OleActivate(((LPPICT)(lpobj[iPane]))->lpObject, iVerb, TRUE, TRUE, hwndItem, &rc))) {
        if(OleQueryReleaseError(((LPPICT)(lpobj[iPane]))->lpObject) == OLE_ERROR_LAUNCH )
           ErrorMessage(E_FAILED_TO_LAUNCH_SERVER);
    }
    else {
        LONG    ot;
        
        WaitForObject(((LPPICT)(lpobj[iPane]))->lpObject);
        if (!lpobj[iPane])
            return;
        
        OleQueryType (((LPPICT)(lpobj[iPane]))->lpObject,&ot);
        if (ot == OT_EMBEDDED) 
            Error(OleSetHostNames(((LPPICT)(lpobj[iPane]))->lpObject,
                            szAppClassName, 
                            (iPane == CONTENT) ? szContent : szAppearance));
    }
}

void Raise(int iPane) {
   if (GetTopWindow(hwndFrame) != hwndPane[iPane])
        SendMessage(hwndPane[iPane], WM_LBUTTONDOWN, 0, 0L);
}




BOOL FAR PASCAL fnFailedUpdate (HWND hDlg, WORD message, WORD wParam, DWORD lParam)
{

   switch (message) {
       case WM_COMMAND:
           switch (wParam) {
               case IDCANCEL:
               case IDD_CONTINUEEDIT:
                   EndDialog(hDlg, TRUE);
                   break;

               case IDD_UPDATEEXIT:
                   EndDialog(hDlg, FALSE);
                   break;

               default:
                   break;
           }
           break;

       case WM_INITDIALOG:
       {
           char szMsg[200];
           char szStr[100];

           LoadString(hInst, IDS_FAILEDUPDATE, szStr, sizeof(szStr));
           wsprintf((LPSTR)szMsg, (LPSTR)szStr, (LPSTR)szClientName, (LPSTR)szAppName);
           SetDlgItemText(hDlg, IDD_TEXT, szMsg);
           return TRUE; /* default Push button gets the focus */
       }
           break;
       default:
           break;
   }

   return FALSE;
}

void SendOleClosed() {
    /* Do this first, so the data can be updated as needed */
    if (vlpdoc) {
        if (fOleClosed) {
            SendDocChangeMsg(vlpdoc, OLE_CLOSED);
            fOleClosed = FALSE;
        }
    }
}


void CreateUntitled() {
    if (fEmbedded)      /* Unembed if embedded */
        EndEmbedding();

    if (vlptempdoc = InitDoc(vlpsrvr, NULL, szUntitled)) {
        InitFile(FALSE);    /* Reset the file */
        vlpdoc = vlptempdoc;
        SetTitle(TRUE);
        vlptempdoc = NULL;
        fDocExists  = TRUE;
        fDocCleared = FALSE;
    }
    else 
        ErrorMessage(E_FAILED_TO_REGISTER_DOCUMENT);
}



void MakePenAware() {

    HANDLE hPenWin=NULL;  
 
    if ((hPenWin = GetSystemMetrics(SM_PENWINDOWS)) != NULL) {
        // We do this fancy GetProcAddress simply because we don't
        //  know if we're running Pen Windows.

        if ((RegPen = GetProcAddress(hPenWin, "RegisterPenApp"))!= NULL)
            (*RegPen)(RPA_DEFAULT, TRUE);
    }

}



void MakePenUnaware() {

    if (RegPen != NULL)
        (*RegPen)(RPA_DEFAULT, FALSE);
}


int FAR MessageBoxAfterBlock (HWND hwndParent, LPSTR lpText, LPSTR lpCaption, WORD wType)
{
    if (vlpsrvr && !fBlocked && (OleBlockServer (vlpsrvr->lhsrvr) == OLE_OK))
        fBlocked = TRUE;
    
    return MessageBox((fInvisible ? NULL : hwndParent), 
                lpText, lpCaption, wType);
}


int FAR DialogBoxAfterBlock (HANDLE hInst, LPCSTR lpTemplate, HWND hwndParent, FARPROC lpDialogFunc)
{
    if (vlpsrvr && !fBlocked && (OleBlockServer (vlpsrvr->lhsrvr) == OLE_OK))
        fBlocked = TRUE;
    
    return DialogBox (hInst, lpTemplate, 
                (fInvisible ? NULL : hwndParent),
                lpDialogFunc);
}


void NEAR PASCAL MakeMenuString(char *szCtrl, char *szMenuStr, char *szVerb, char *szClass, char *szObject)
{
    char *pStr;
    register char c;

    while (c = *szCtrl++)
    {
        switch(c)
        {
            case 'c': // class
            case 'C': // class
                pStr = szClass;
            break;
            case 'v': // class
            case 'V': // class
                pStr = szVerb;
            break;
            case 'o': // object
            case 'O': // object
                pStr = szObject;
            break;
            default:
                *szMenuStr++ = c;
                *szMenuStr = '\0'; // just in case
            continue;
        }

        if (pStr) // should always be true
        {
            lstrcpy(szMenuStr,pStr);
            szMenuStr += lstrlen(pStr); // point to '\0'
        }
    }
}

