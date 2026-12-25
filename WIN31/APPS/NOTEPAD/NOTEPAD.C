/* 
 *   Notepad application        
 *   Copyright (C) 1984-1991 Microsoft Inc.  
 */

#define WIN31
#include "notepad.h"
#include <shellapi.h>
#include <cderr.h>

extern int FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);

unsigned wMerge;
HWND     hwndNP = 0;                /* handle to notepad parent window   */
HWND     hwndEdit = 0;              /* handle to main text control item  */
HANDLE   hEdit;                     /* Handle to storage for edit item   */
HWND     hDlgFind = NULL;           /* handle to modeless FindText window */
HANDLE   hWaitCursor;               /* handle to hour glass cursor       */
HANDLE   hInstanceNP;               /* Module instance handle            */
HANDLE   hFont;                     /* handle to Notepad font            */
char     szFileName[CCHFILENAMEMAX];/* Current notepad filename          */
char     szSearch[CCHKEYMAX];       /* Search string                     */

BOOL     fUntitled = TRUE;           /* TRUE iff notepad has no title     */
int      cchLineMac = CCHLINEMAX;    /* Max number of characters per line */

HMENU hSysMenuSetup;                 /* Save Away for disabled Minimize   */

WORD     wEmSetHandle = 0;           /* Is EM_SETHANDLE in process?       */
WORD     wWinVer;                    /* Return from GetVersion()          */
HANDLE   hAccel;                     /* Handle to accelerator table       */
BOOL     fRunBySetup = FALSE;        /* Did SlipUp WinExec us??           */
BOOL     fWrap = 0;                  /* Flag for word wrap                */
char     szNotepad[] = "Notepad";    /* Name of notepad window class      */
char     szExtTemp[11]="\\*.TXT";

HWND fInSaveAsDlg=FALSE;

/* variables for the new File/Open, File/Saveas,Find Text and Print dialogs */
OPENFILENAME OFN;                   /* passed to the File Open/save APIs */
char szFilterSpec[CCHFILTERMAX];    /* default filter spec. for above      */
char szCustFilterSpec[CCHFILTERMAX];/* buffer for custom filters created */
char szCurDir[CCHFILENAMEMAX];      /* last. dir. for which listing made */
FINDREPLACE FR;                     /* Passed to FindText()          */
PRINTDLG    PD;                     /* passed to PrintDlg()          */
WORD wFRMsg;                        /* message used in communicating      */
                                    /* with Find/Replace dialog      */
DWORD dwCurrentSelection = 0L;      /* WM_ACTIVATEAPP selection pos */
int wHlpMsg;                        /* message used in invoking help      */

/* Strings loaded from resource file passed to LoadString at initialization time */
char *szDiskError =(char *)IDS_DISKERROR;  /* Can't open File, check disk  */              
char *szFNF       =(char *)IDS_FNF;        /* File not found               */
char *szFAE       =(char *)IDS_FAE;        /* File already exists          */
char *szSCBC      =(char *)IDS_SCBC;       /* Save changes before closing? */
char *szUntitled  =(char *)IDS_UNTITLED;   /* untitled                     */
char *szCFS       =(char *)IDS_CFS;        /* Can't find string            */
char *szErrSpace  =(char *)IDS_ERRSPACE;   /* Memory space exhausted       */
char *szNpTitle   =(char *)IDS_NOTEPAD;    /* Notepad -                    */
char *szFTL       =(char *)IDS_FTL;        /* File too large for notepad   */
char *szNN        =(char *)IDS_NN;         /* Notepad Note!                */
char *szPE        =(char *)IDS_PASTEERR;   /* Paste Error                  */
char *szWE        =(char *)IDS_WRITEERR;   /* Write Error                  */
char *szINF       =(char *)IDS_INF;        /* Not a valid notepad file     */
char *szEFD       =(char *)IDS_EFD;        /* Empty file will be deleted:  */
char *szCSEF      =(char *)IDS_CSEF;       /* Can not save empty file      */
char *szCP        =(char *)IDS_CANTPRINT;  /* Can't print                  */
char *szNVF       =(char *)IDS_NVF;        /* Not a valid filename.        */
char *szNVF2      =(char *)IDS_NVF2;
char *szNEDSTP    =(char *)IDS_NEDSTP;     /* Not enough disk space/print. */
char *szNEMTP     =(char *)IDS_NEMTP;      /* Not enough memory to print.  */
char *szCREATEERR =(char *)IDS_CREATEERR;  /* cannot create file           */
char *szNoWW      =(char *)IDS_NOWW;       /* Too much text to word wrap   */
char *szMerge     =(char *)IDS_MERGE1;     /* search string for merge      */
char *szMyExt     =(char *)IDS_EXT;        /* Default extension for files  */
char *szHelpFile  =(char *)IDS_HELPFILE;   /* Name of helpfile.            */
char *szBadMarg   =(char *)IDS_BADMARG;    /* Bad margins.                 */
char *szFileOpenFail =(char *)IDS_FILEOPENFAIL;  /* Can't open File */              
char *szFilterText=(char *)IDS_FILTERTEXT; /* File/Open Filter spec. string */
char *szAllFiles  =(char *)IDS_ALLFILES;   /* File/Open Filter spec. string */
char *szOpenCaption = (char *)IDS_OPENCAPTION; /* caption for File/Open dlg */
char *szSaveCaption = (char *)IDS_SAVECAPTION; /* caption for File/Save dlg */
char *szCannotQuit = (char *)IDS_CANNOTQUIT;  /* cannot quit during a WM_QUERYENDSESSION */
char *szLoadDrvFail = (char *)IDS_LOADDRVFAIL;  /* LOADDRVFAIL from PrintDlg */

char **rgsz[CSTRINGS-6] = {&szDiskError, &szFNF, &szFAE, 
    &szSCBC, &szUntitled, &szErrSpace, &szCFS, &szNpTitle, &szFTL, &szNN, 
    &szPE, &szWE, &szINF, &szEFD, &szCSEF, &szCP, &szNVF, &szNVF2,
    &szNEDSTP, &szNEMTP, &szCREATEERR, &szNoWW, &szMerge, &szMyExt,
    &szHelpFile, &szBadMarg, &szFileOpenFail, &szFilterText, &szAllFiles,
    &szOpenCaption, &szSaveCaption, &szCannotQuit, &szLoadDrvFail};


OFSTRUCT rgbOpen;       /* buffer used by OpenFile() */

int fp;         /* file pointer */

static char  szPath[128];

void FileDragOpen(void);


static void NpResetMenu(void);


/* FreeGlobal, frees  all global memory allocated. */
void NEAR PASCAL FreeGlobal()
{
	if(PD.hDevMode){
		GlobalFree(PD.hDevMode);
	}
	if(PD.hDevNames){
		GlobalFree(PD.hDevNames);
	}
}

/* Standard window size proc */
static void NPSize(
    int cxNew, 
    int cyNew)
{
    /* Invalidate the edit control window so that it is redrawn with the new
     * margins. Needed when comming up from iconic and when doing word wrap so
     * the new margins are accounted for. 
     */
    InvalidateRect(hwndEdit, (LPRECT)NULL, TRUE);
    MoveWindow(hwndEdit, CXMARGIN, CYMARGIN, cxNew-CXMARGIN-CXMARGIN+1,
                         cyNew-CYMARGIN-CYMARGIN, TRUE);
}

/* Notepad command proc - called whenever notepad gets WM_COMMAND
   message.    wParam passed as cmd */
static int NPCommand(
    HWND     hwnd,
    int      cmd,
    long     lParam)
{
#if 0
    int      hlpcmd;
#endif
    HWND     hwndFocus;
    int      iErrPrint;
    long     lSel;
    char     *pchT;
    unsigned cch;
    static char     szNewName[CCHFILENAMEMAX] = "";     /* New file name */
    FARPROC lpfn;

    switch (cmd)
    {
        case M_EXIT:
            PostMessage(hwnd, WM_CLOSE, 0, 0L);
            break;

        case M_NEW:
            New(TRUE);
            break;

        case M_OPEN:
            if (CheckSave(FALSE))
            {
                /* set up the variable fields of the OPENFILENAME struct.
                 * (the constant fields have been set in NPInit()
                 */
                OFN.lpstrFile          = szNewName;
                lstrcpy (szNewName, szCustFilterSpec + 1); /* set default selection */
                OFN.lpstrInitialDir   = szCurDir;
                OFN.lpstrTitle          = szOpenCaption;

                /* ALL non-zero long pointers must be defined immediately
                 * before the call, as the DS might move otherwise.
                 * 12 February 1991    clarkc
                 */
                OFN.lpstrFilter          = (LPSTR)szFilterSpec;
                OFN.lpstrCustomFilter = (LPSTR)szCustFilterSpec;
                OFN.lpstrDefExt       = (LPSTR)szMyExt + 3;  /* points to TXT */
                /* Added OFN_FILEMUSTEXIST to eliminate problems in LoadFile.
                 * 12 February 1991    clarkc
                 */
                OFN.Flags          = OFN_HIDEREADONLY | OFN_FILEMUSTEXIST;

                LockData(0);
                if (GetOpenFileName(&OFN))
                {
                    fp = OpenFile(szNewName, &rgbOpen, 0);

                    /* Try to load the file and reset fp if failed */
                    if (!LoadFile(szNewName))
                        fp = OpenFile(szFileName, &rgbOpen, 0);
                }
		else if(CommDlgExtendedError())/* Lo-mem dialog box failed. */
			AlertBox(hwndNP, szNN, szErrSpace, 0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);
                UnlockData(0);

            }
            break;

        case M_SAVE:
        /* set up the variable fields of the OPENFILENAME struct.
         * (the constant fields have been sel in NPInit()
         */

            if (!fUntitled && (IsNotepadEmpty(hwndNP, szFileName, FALSE) ||
                                   SaveFile(hwndNP, szFileName, FALSE)))
              {
                break;
              }

            /* Null out filename */
            rgbOpen.szPathName[0]=0;

            /* fall through */

        case M_SAVEAS:
            if (IsNotepadEmpty(hwndNP, szFileName, TRUE))
                break;

            OFN.lpstrFile      = szNewName;
            OFN.lpstrInitialDir   = szCurDir;
            OFN.lpstrTitle      = szSaveCaption;
            /* Added OFN_PATHMUSTEXIST to eliminate problems in SaveFile.
             * 12 February 1991    clarkc
             */
            OFN.Flags = OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
                        OFN_NOREADONLYRETURN | OFN_PATHMUSTEXIST;

            /* ALL non-zero long pointers must be defined immediately
             * before the call, as the DS might move otherwise.
             * 12 February 1991    clarkc
             */
            OFN.lpstrFilter      = (LPSTR)szFilterSpec;
            OFN.lpstrCustomFilter = (LPSTR)szCustFilterSpec;
            OFN.lpstrDefExt       = (LPSTR)szMyExt + 3;  /* points to TXT */

            if (!fUntitled)
                lstrcpy (szNewName, szFileName); /* set default selection */
            else
                lstrcpy (szNewName, szCustFilterSpec + 1);

            fInSaveAsDlg = TRUE;
            LockData(0);
            if (GetSaveFileName(&OFN) && SaveFile(hwnd, szNewName, TRUE))
                lstrcpy (szFileName, szNewName);

	    else if(CommDlgExtendedError())/*Lo-mem dialog box failed. */
	    	AlertBox(hwndNP, szNN, szErrSpace, 0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);
            UnlockData(0);

            fInSaveAsDlg = FALSE;
            break;

        case M_SELECTALL:
            cch=(unsigned short)SendMessage(hwndEdit, WM_GETTEXTLENGTH,0,0L);
            SendMessage(hwndEdit, EM_SETSEL, TRUE, MAKELONG(0, cch));
            break;

        case M_FINDNEXT:
            if (szSearch[0])
              {
                Search(szSearch);
                break;
              }
            /* else fall thro' a,d bring up "find" dialog */

        case M_FIND:
            if (hDlgFind)
                SetFocus(hDlgFind);
            else
              {
                FR.lpstrFindWhat      = (LPSTR)szSearch;
                FR.wFindWhatLen       = CCHKEYMAX;
                hDlgFind = FindText ((LPFINDREPLACE)&FR);
              }
            break;

        case M_ABOUT:
            ShellAbout(hwndNP, szNN, "", 
                       LoadIcon(hInstanceNP, MAKEINTRESOURCE(ID_ICON)));
            break;

        case M_USEHELP:
            if(!WinHelp(hwndNP, (LPSTR)NULL, HELP_HELPONHELP, 0))
		    AlertBox(hwndNP, szNN, szErrSpace, 0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);

            break;

        case M_HELP:
            if(!WinHelp(hwndNP, (LPSTR)szHelpFile, HELP_INDEX, 0))
		    AlertBox(hwndNP, szNN, szErrSpace, 0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);

            break;

        case M_SEARCHHELP:
/*            MessageBox(hwndNP, "Insert call to search engine here...",
                       "NOTEPAD.HELP.Search for Help on...", MB_OK); */
              if (!WinHelp(hwndNP, (LPSTR)szHelpFile, HELP_PARTIALKEY, (DWORD)(LPSTR)""))
                    AlertBox(hwndNP, szNN, szErrSpace, 0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);
            break;

#if 0
        case M_KEYB:
            hlpcmd = 0x1e;
            goto HelpCommon;

        case M_COMMANDS:
            hlpcmd = 0x20;
            goto HelpCommon;

        case M_PROCEDURES:
            hlpcmd = 0x21;
HelpCommon:
            if(!WinHelp(hwndNP, (LPSTR)szHelpFile, HELP_CONTEXT, hlpcmd))
		    AlertBox(hwndNP, szNN, szErrSpace, 0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);

            break;
#endif
        case M_CUT:
        case M_COPY:
        case M_CLEAR:
              lSel = SendMessage(hwndEdit, EM_GETSEL, 0, 0L);
              if (LOWORD(lSel) == HIWORD(lSel))
                  break;

        case M_PASTE:
            /* If notepad parent or edit window has the focus,
               pass command to edit window.
               make sure line resulting from paste will not be too long. */
            hwndFocus = GetFocus();
            if (hwndFocus == hwndEdit || hwndFocus == hwndNP)
                PostMessage(hwndEdit, cmd, 0, 0L);
            break;

        case M_DATETIME:
            InsertDateTime(FALSE);
            break;

        case M_UNDO:
            SendMessage(hwndEdit, EM_UNDO, 0, 0L);
            break;

        case M_WW:
        /* ES_NOHIDESEL added so selection can be seen when bringing up
         * the Find and Find/Replace dialogs.    13 June 1991     clarkc
         */
            if (NpReCreate((!fWrap) ? WS_CHILD | ES_AUTOVSCROLL | WS_VISIBLE | ES_MULTILINE | ES_NOHIDESEL
                                    : WS_CHILD | ES_AUTOHSCROLL | ES_AUTOVSCROLL | WS_VISIBLE | ES_MULTILINE | ES_NOHIDESEL))
                fWrap = !fWrap;
            else
                AlertBox(hwndNP, szNN, szNoWW, 0, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
            break;

        case ID_EDIT:
            if (LOWORD(lParam) != hwndEdit)
                break;
            if (HIWORD(lParam) == EN_CHANGE)
            {
                if (!(SendMessage(hwndEdit, WM_GETTEXTLENGTH, 0, (LONG)0)))
                {
                    SetScrollPos(hwndNP, SB_VERT, 0, TRUE);
                    SetScrollPos(hwndNP, SB_HORZ, 0, TRUE);
                }
            }
            else if (HIWORD(lParam) == EN_HSCROLL)
            {
                SetScrollPos(hwndNP, SB_HORZ,
                         (int)SendMessage(hwndEdit, WM_HSCROLL, EM_GETTHUMB, 0L), TRUE);
            }
            else if (HIWORD(lParam) == EN_VSCROLL)
            {
                SetScrollPos(hwndNP, SB_VERT,
                         (int)SendMessage(hwndEdit, WM_VSCROLL, EM_GETTHUMB, 0L), TRUE);
            }
            break;

        case M_PRINT:
            if (((iErrPrint = NpPrint()) < 0) && (iErrPrint != SP_USERABORT))
            {
	        switch(iErrPrint){
		case SP_OUTOFDISK:
                    pchT = szNEDSTP;
		    break;
		case SP_OUTOFMEMORY:
                    pchT = szNEMTP;
		    break;
                default:
                    pchT = szCP;
		}
                AlertBox(hwndNP, szNN, pchT, fUntitled ? szUntitled : szFileName,  MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
            }
            break;

        case M_PAGESETUP:
            lpfn = MakeProcInstance(PageSetupDlgProc, hInstanceNP);
            if (lpfn)
            {
                DialogBox(hInstanceNP, MAKEINTRESOURCE(IDD_PAGESETUP), hwndNP, lpfn);
                FreeProcInstance(lpfn);
            }
            break;

        case M_PRINTSETUP:
	{
	DWORD rc;

	    /* invoke only the Setup dialog */

            PD.Flags = PD_PRINTSETUP;
TryPrintDlgAgain:
            LockData(0);
	    PrintDlg(&PD); /* Use new library module */

	    rc = CommDlgExtendedError();
            UnlockData(0);

/* Bug 12565:  Someone has changed the printer settings on us,
 * use the default printer.    31 August 1991   Clark Cyr
 */
	    if (rc == PDERR_PRINTERNOTFOUND || rc == PDERR_DNDMMISMATCH)
	      {
	        FreeGlobal();
                PD.hDevMode = PD.hDevNames = 0;
	        goto TryPrintDlgAgain;
	      }

	    if(rc == CDERR_DIALOGFAILURE || rc == CDERR_INITIALIZATION ||
	   	rc == CDERR_LOADSTRFAILURE || rc == CDERR_LOADRESFAILURE ||
		   rc == PDERR_LOADDRVFAILURE  || rc == PDERR_GETDEVMODEFAIL )/* Check for Dialog Failure. */
	    	AlertBox(hwndNP, szNN, (rc == PDERR_LOADDRVFAILURE) 
                                          ? szLoadDrvFail : szErrSpace,
                                          0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);

	    break;
	}
        default:
            return FALSE;
    }
    return TRUE;
}

void FileDragOpen()
{
	if (CheckSave(FALSE)){

#if 0
/* Bug #10904:  Don't restore when a file is dragged open.
 * 21 August 1991      Clark R. Cyr
 */


		SendMessage(hwndNP,WM_SYSCOMMAND,SC_RESTORE,0);
#endif

		/* Possible OEM to ANSI conversion of ptNewName required. */
	
		fp = OpenFile(szPath, &rgbOpen, 0);

		/* Try to load the file and reset fp if failed */
		if (!LoadFile(szPath))
			fp = OpenFile(szFileName, &rgbOpen, 0);
	}
}


/* Proccess file drop/drag options. */
void doDrop(WORD wParam, HWND hwnd)
{

	if(DragQueryFile(wParam,0xFFFF,NULL,0)){ /* # of files dropped */
		/* If user draged/dropped a file regardless of keys pressed
		 * at the time, open the first selected file from file
		 * manager.
		 */
		DragQueryFile(wParam,0,szPath,sizeof(szPath));
		SetActiveWindow(hwnd);
		FileDragOpen(); 
			
	}
	DragFinish((HANDLE)wParam);	/* Delete structure alocated for WM_DROPFILES*/
}

/* if notepad is dirty, check to see if user wants to save contents */
BOOL FAR CheckSave(
    BOOL    fSysModal)
{
    int mdResult = IDOK;
    static char szNewName[CCHFILENAMEMAX] = "";     /* New file name */
    char *pszFileName;

/* If it's untitled and there's no text, don't worry about it */
    if (fUntitled && !(SendMessage(hwndEdit, WM_GETTEXTLENGTH, 0, (LONG)0)))
        return(TRUE);

    if (SendMessage(hwndEdit, EM_GETMODIFY, 0, 0L))
    {
        if (fUntitled)
            pszFileName = szUntitled;
        else if (*(WORD *)(szFileName + 2) == 0x5C5C)
          {
            pszFileName = szFileName + 2;
          }
        else
          {
            pszFileName = szFileName;
          }
        mdResult = AlertBox(hwndNP, szNN, szSCBC, pszFileName, (fSysModal ? MB_SYSTEMMODAL : MB_APPLMODAL) | MB_YESNOCANCEL | MB_ICONEXCLAMATION);
        if (mdResult == IDYES)
        {
            if (fUntitled)
            {
                lstrcpy(szNewName, szCustFilterSpec + 1);
SaveFilePrompt:
                OFN.lpstrFile          = szNewName;
                OFN.lpstrInitialDir   = szCurDir;
                OFN.lpstrTitle          = szSaveCaption;
                /* Added OFN_PATHMUSTEXIST to eliminate problems in SaveFile.
                 * 12 February 1991    clarkc
                 */
                OFN.Flags = OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
                            OFN_NOREADONLYRETURN | OFN_PATHMUSTEXIST;

                /* ALL non-zero long pointers must be defined immediately
                * before the call, as the DS might move otherwise.
                * 12 February 1991    clarkc
                */
                OFN.lpstrFilter          = (LPSTR)szFilterSpec;
                OFN.lpstrCustomFilter = (LPSTR)szCustFilterSpec;
                OFN.lpstrDefExt       = (LPSTR)szMyExt + 3;  /* points to TXT */

                fInSaveAsDlg = TRUE;
                LockData(0);
                if (GetSaveFileName (&OFN))
                {
                    lstrcpy (szNewName, OFN.lpstrFile); /* since SaveFile() uses near ptr. to name */
                    if (SaveFile(hwndNP, szNewName, TRUE))
                        lstrcpy (szFileName, szNewName);
                }

		else
                {
                   mdResult = IDCANCEL;       /* Don't exit Program */
		   if(CommDlgExtendedError()) /* SaveAs Dialog box failed, Lo-mem*/
		       AlertBox(hwndNP, szNN, szErrSpace, 0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);
                }
                UnlockData(0);

                fInSaveAsDlg = FALSE;
            }
            else
            {
              if ((mdResult = IsNotepadEmpty(hwndNP, szFileName, FALSE))
                                                                   == FALSE)
                {
                  if (SaveFile(hwndNP, szFileName, FALSE))
                      return(TRUE);
                  lstrcpy (szNewName, szFileName);
                  goto SaveFilePrompt;
                }
            }
        }
    }
    return (mdResult != IDCANCEL);
}

/* Notepad window class procedure */
long FAR NPWndProc(
    HWND    hwnd,
    unsigned message,
    WORD    wParam,
    LONG    lParam)
{
    RECT rc;
    LPFINDREPLACE lpfr;
    DWORD dwFlags;

    switch (message)
    {
/* If we're being run by Setup and it's the system menu, be certain that
 * the minimize menu item is disabled.  Note that hSysMenuSetup is only
 * initialized if Notepad is being run by Setup.  Don't use it outside
 * the fRunBySetup conditional!    28 June 1991    Clark Cyr
 */
        case WM_INITMENUPOPUP:
            if (fRunBySetup && HIWORD(lParam))
            {
              EnableMenuItem(hSysMenuSetup, SC_MINIMIZE, MF_GRAYED|MF_DISABLED);
            }
            break;

        case WM_SYSCOMMAND:
            if (fRunBySetup)
            {
                /* If we have been spawned by SlipUp we need to make sure the
                 * user doesn't minimize us or alt tab/esc away.
                 */
                if (wParam == SC_MINIMIZE || wParam == SC_NEXTWINDOW ||
                    wParam == SC_PREVWINDOW)
                    break;
            }
            DefWindowProc(hwnd, message, wParam, lParam);
            break;

        case WM_SETFOCUS:
            if (!IsIconic(hwndNP))
                SetFocus(hwndEdit);
            break;

        case WM_KILLFOCUS:
            SendMessage(hwndEdit, message, wParam, lParam);
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        case WM_CLOSE:
            if (CheckSave(FALSE))
            {
                /* Exit help */
                if(!WinHelp(hwndNP, (LPSTR)szHelpFile, HELP_QUIT, 0))
		    AlertBox(hwndNP, szNN, szErrSpace, 0, MB_SYSTEMMODAL|MB_OK|MB_ICONHAND);

                DestroyWindow(hwndNP);
                DeleteObject(hFont);
#ifdef JAPAN
		{
		    extern FARPROC lpEditSubClassProc;

		    /* Clear proc instance for sub class function */
		    FreeProcInstance(lpEditSubClassProc);
		}
#endif
                }
            break;

        case WM_QUERYENDSESSION:
            if (fInSaveAsDlg)
            {
                MessageBeep(0);
                MessageBeep(0);
                MessageBox(hwndNP, szCannotQuit, szNN, MB_OK|MB_SYSTEMMODAL);
                return FALSE;
            }
            else 
                return (CheckSave(TRUE));
            break;

        /* Added in conjunction with adding ES_NOHIDESEL to the window style
         * of the edit control.  Hides selection when the application loses
         * the focus, but not when Notepad brings up dialog boxes.  Designed
         * to facilitate using the Find and Find/Replace dialogs.
         *                                      13 June 1991     clarkc
         */
        case WM_ACTIVATEAPP:
            if (wParam)
              {
            /* This causes the caret position to be at the end of the selection
             * but there's no way to ask where it was or set it if known.  This
             * will cause a caret change when the selection is made from bottom
             * to top.
             */
                if (dwCurrentSelection)
                    SendMessage(hwndEdit, EM_SETSEL, TRUE, dwCurrentSelection);
              }
            else
              {
                dwCurrentSelection = SendMessage(hwndEdit, EM_GETSEL, 0, 0L);
                if (LOWORD(dwCurrentSelection) == HIWORD(dwCurrentSelection))
                    dwCurrentSelection = 0L;
                else
                    SendMessage(hwndEdit, EM_SETSEL, TRUE,
                                      MAKELONG(HIWORD(dwCurrentSelection),
                                               HIWORD(dwCurrentSelection)));
              }
            break;

        case WM_ACTIVATE:
            if ((wParam == 1 || wParam == 2) && !IsIconic(hwndNP))
                SetFocus(hwndEdit);
            break;

        case WM_SIZE:
            switch (wParam)
            {
                case SIZENORMAL:
                case SIZEFULLSCREEN:
                    NPSize(MAKEPOINT(lParam).x, MAKEPOINT(lParam).y);
                    break;

                case SIZEICONIC:
                    return(DefWindowProc(hwnd, message, wParam, lParam));
                    break;
            }
            break;

        case WM_HSCROLL:
        case WM_VSCROLL:
            SendMessage(hwndEdit, message, wParam, lParam);
            break;

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
            GetClientRect(hwndEdit, (LPRECT)&rc);

            if (MAKEPOINT(lParam).x <= CXMARGIN)
                MAKEPOINT(lParam).x = 0;
            else
            {
                MAKEPOINT(lParam).x -= CXMARGIN;

                if (MAKEPOINT(lParam).x >= rc.right)
                    MAKEPOINT(lParam).x = rc.right-1;
            }

            if (MAKEPOINT(lParam).y <= CYMARGIN)
                MAKEPOINT(lParam).y = 0;
            else
            {
                MAKEPOINT(lParam).y -= CYMARGIN;

                if (MAKEPOINT(lParam).y >= rc.bottom)
                    MAKEPOINT(lParam).y = rc.bottom-1;
            }

            PostMessage(hwndEdit, message, wParam, lParam);
            break;

        case WM_INITMENU:
            NpResetMenu();
            break;

        case WM_COMMAND:
            if (LOWORD(lParam) == hwndEdit &&
                (HIWORD(lParam)==EN_ERRSPACE || HIWORD(lParam)==EN_MAXTEXT))
            {
                if (wEmSetHandle == SETHANDLEINPROGRESS)
                    wEmSetHandle = SETHANDLEFAILED;
                else
                    AlertBox(hwndNP, szNN, szErrSpace, 0,
                         MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
                return 0L;
            }

            if (NPCommand(hwnd, wParam, lParam))
                return (0L);
            /* Fall Thru */

        case WM_WININICHANGE:
            NpWinIniChange();
            break;

        case WM_DROPFILES: /*case added 03/26/91 for file drag/drop support*/
		      doDrop(wParam,hwnd);
			   break;


        default:
            /* this can be a message from the modeless Find Text window */
            if (message == wFRMsg)
            {
                lpfr = (LPFINDREPLACE)lParam;
                dwFlags = lpfr -> Flags;

                fReverse = (dwFlags & FR_DOWN       ? FALSE : TRUE);
                fCase     = (dwFlags & FR_MATCHCASE ? TRUE  : FALSE);

                if (dwFlags & FR_FINDNEXT)
                {
                    Search(szSearch);
                }
                else if (dwFlags & FR_DIALOGTERM)
                {
                    hDlgFind = NULL;   /* invalidate modeless window handle */
                }
                break;
            }
            return(DefWindowProc(hwnd, message, wParam, lParam));
            break;
    }
    return(0L);
}


/* ** Main loop */
int WinMain(
    HANDLE hInstance, 
    HANDLE hPrevInstance,
    LPSTR  lpszCmdLine,
    int cmdShow)
{
    MSG msg;
    VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;

/* PenWindow registration must be before creating an edit class window.
 * Moved here, along with goto statement below for appropriate cleanup.
 *                 10 July 1991    ClarkC
 */
    if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
        "RegisterPenApp"))
        (*lpfnRegisterPenApp)(1, TRUE);

    if (!NPInit(hInstance, hPrevInstance, lpszCmdLine, cmdShow))
    {
        msg.wParam = FALSE;
        goto UnRegisterPenWindows;
    }

    while (GetMessage((LPMSG)&msg, (HWND)NULL, 0, 0))
    {
        if (!hDlgFind || !IsDialogMessage(hDlgFind, &msg))
        {
            if (TranslateAccelerator(hwndNP, hAccel, (LPMSG)&msg) == 0)
            {
                TranslateMessage((LPMSG)&msg);
                DispatchMessage((LPMSG)&msg);
            }
        }
    }

    FreeGlobal();

UnRegisterPenWindows:

    if (lpfnRegisterPenApp)
        (*lpfnRegisterPenApp)(1, FALSE);

    return(msg.wParam);
}

/* ** Set Window caption text */
void FAR SetTitle(
    char    *sz)
{
    char szWindowText[256];
    LPSTR pch;

    if (!fUntitled)
    AnsiUpper(sz);

    /* Strip path/drive specification from name if there is one */
    pch = PFileInPath(sz);
    lstrcat(lstrcpy(szWindowText, szNpTitle), pch);
    SetWindowText(hwndNP, szWindowText);
}

/* ** Given filename which may or maynot include path, return pointer to
      filename (not including path part.) */
LPSTR PASCAL far PFileInPath(
    LPSTR sz)
{
    LPSTR pch = sz;
    LPSTR psz;

    /* Strip path/drive specification from name if there is one */
    /* Ripped out AnsiPrev calls.     21 March 1991  clarkc     */
    for (psz = sz; *psz; psz = AnsiNext(psz))
      {
        if ((*psz == ':') || (*psz == '\\'))
            pch = psz;
      }

    if (pch != sz)   /* If found slash or colon, return the next character */
        pch++;       /* increment OK, pch not pointing to DB character     */

    return(pch);
}

/* ** Enable or disable menu items according to selection state
      This routine is called when user tries to pull down a menu. */
static void NpResetMenu(
    void)
{
    long    lsel;
    int     mfcc;   /* menuflag for cut, copy */
    BOOL    fCanUndo;
    unsigned wFmt;
    HANDLE hMenu;
    char msgbuf[20];

    hMenu = GetMenu(hwndNP);
#if 0
/* If this is disabled, then F3 no longer is able to bring up the Find
 * dialog when pressed before any search has been made.  To maintain
 * things as they were in 3.00 Notepad, don't disable.
 */
    EnableMenuItem(GetSubMenu(hMenu, 2), M_FINDNEXT,
                                         szSearch[0] ? MF_ENABLED : MF_GRAYED);
#endif
    lsel = SendMessage(hwndEdit, EM_GETSEL, 0, 0L);
    mfcc = LOWORD(lsel) == HIWORD(lsel) ? MF_GRAYED : MF_ENABLED;
    EnableMenuItem(GetSubMenu(hMenu, 1), M_CUT, mfcc);
    EnableMenuItem(GetSubMenu(hMenu, 1), M_COPY, mfcc);
    EnableMenuItem(GetSubMenu(hMenu, 1), M_CLEAR, mfcc);
    fCanUndo = (BOOL) SendMessage(hwndEdit, EM_CANUNDO, 0, 0L);
    EnableMenuItem(GetSubMenu(hMenu, 1), M_UNDO, fCanUndo ? MF_ENABLED : MF_GRAYED);
    CheckMenuItem(GetSubMenu(hMenu, 1), M_WW, fWrap ? MF_CHECKED : MF_UNCHECKED);


    EnableMenuItem(hMenu, M_PRINT, (PD.hDevNames ||
                          GetProfileString("windows","device","", msgbuf, 20))
                          ? MF_ENABLED : MF_GRAYED);

    mfcc = MF_GRAYED;
    if (OpenClipboard(hwndNP))
    {
        wFmt = 0;

        /* If clipboard has any text data, enable paste item.  otherwise
        leave it grayed. */
        while (wFmt = EnumClipboardFormats(wFmt))
        {
            if (wFmt == CF_TEXT)
            {
                mfcc = MF_ENABLED;
                break;
            }
        }
        CloseClipboard();
    }
    EnableMenuItem(GetSubMenu(hMenu, 1), M_PASTE, mfcc);
}


void FAR NpWinIniChange(void)
{
    InitCountry();
}

/* ** Scan sz1 for merge spec.    If found, insert string sz2 at that point.
      Then append rest of sz1 NOTE! Merge spec guaranteed to be two chars.
      returns TRUE if it does a merge, false otherwise. */
static BOOL MergeStrings(
    char    *szSrc,
    char    *szMerge,
    char    *szDst)
{
    char *pchSrc;
    char *pchDst;

    pchSrc = szSrc;
    pchDst = szDst;

    /* Find merge spec if there is one. */
    while (*(unsigned *)pchSrc != wMerge) 
    {
        if((wWinVer >= 0x030A) && IsDBCSLeadByte(*pchSrc) )
            *pchDst++ = *pchSrc++;
        *pchDst++ = *pchSrc;

    /* If we reach end of string before merge spec, just return. */
        if(!*pchSrc++)
            return FALSE;
    }

    /* If merge spec found, insert sz2 there. (check for null merge string */
    if (szMerge)
    {
        while (*szMerge)
            *pchDst++ = *szMerge++;
    }

    /* Jump over merge spec */
    pchSrc++,pchSrc++;

    /* Now append rest of Src String */
    while (*pchDst++ = *pchSrc++);
        return TRUE;
}

/* ** Post a message box */
int FAR AlertBox(
    HWND    hwndParent,
    char    *szCaption,
    char    *szText1,
    char    *szText2,
    unsigned style)
{
#ifdef JAPAN
    char    szMessage[256+32];
#else
    char    szMessage[256];
#endif

    MergeStrings(szText1, szText2, szMessage);
    return (MessageBox(hwndParent, szMessage, szCaption, style));
}

