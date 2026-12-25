/* ** This file contains routines required to display a standard open
      dialog box.  Apps can directly link to object file or modify this
      source for slightly different dialog box.

      Note - in order to use these routines, the application must
      export DlgfnOpen().  Also, an app that uses these routines must
      be running ss=ds, since they use near pointers into stack.

      Modifications have been made to support the Win3.0
      two listbox File Open standard.  Note that the function DlgOpen
      had been modified to take the directory listbox id value.

      Also, the use of szExt here:  szExt will be set to the last
      wildcard extension typed in, and will copy that string to the
      szExtIn pointer given from the app.  Therefore, the app may
      save what get's returned.

*/

#include "windows.h"
#define LSTRING
#include "winexp.h"

#define ATTRDIRLIST	0xC010		/* dirs and drives only */
#define ATTRFILELIST	0x0000		/* normal files */
#define ATTRDIRFILE     0x4010          /* normal files */

#define ID_DIRBOX       9
#define ID_LISTBOX      10
#define ID_EDIT         11
#define CBEXTMAX        11

int  idEditSave;
int  idListboxSave;
int  idDirboxSave;
int  idPathSave;
char *szExtSave;
char *szFileNameSave;
int  *pfpSave;
char *rgbOpenSave;
int  cbRootNameMax;
char szExt[64];

#define CCHNG	    15
char	rgchNg[CCHNG] =  {'"', '\\', '/', '[', ']', ':', '|',
			  '<', '>', '+', '=', ';', ',', ' ', 0};

int  far PASCAL DlgfnOpen();
void far DlgCheckOkEnable();
BOOL far DlgCheckFileName();

/* ** Display dialog box for opening files.  Allow user to interact with
      dialogbox, change directories as necessary, and try to open file if user
      selects one.  Automatically append extension to filename if necessary.
      The open dialog box contains an edit field, listbox, static field,
      and OK and CANCEL buttons.

      This routine correctly parses filenames containing KANJI characters.

      Input -	hInstance if app module instance handle.
		hwndParent is window handle of parent window
		idDlgIn is dialog id
		idEditIn is id of edit field
                idListboxIn is id of file listbox
                idDirboxIn is id of directory listbox
		idPathIn is id of static field which gets path name
		szExtIn is pointer to zero terminated string containing
			default extension to be added to filenames.
		cbFileNameMaxIn is number of bytes in edit field buffer.

      Output - *pfp gets value of file handle if file is opened.
		    or -1 if file could not be opened.
	       *rgbOpenIn is initialized with file info by OpenFile()
	       *szFileNameIn gets name of selected file (fully qualified)
	       Any leading blanks are removed from sszFileName.
	       Trailing blanks are replaced with a 0 terminator.

      Returns -     -1 if dialogbox() fails (out of memory).
		     0 if user presses cancel
		     1 if user enters legal filename and presses ok
                     2 if user enters illegal file name and presses ok
*/

int far PASCAL DlgOpen(hInstance, hwndParent, idDlgIn, idEditIn, idListboxIn,
                       idDirboxIn,idPathIn,
                       szExtIn, cbFileNameMaxIn, szFileNameIn, rgbOpenIn, pfp)
    HANDLE  hInstance;
    HWND    hwndParent;
    int     idDlgIn, idEditIn, idListboxIn, idDirboxIn, idPathIn;
    register char   *szExtIn;
    int     cbFileNameMaxIn;
    char    *szFileNameIn;
    char    *rgbOpenIn;
    int     *pfp;
    {
    BOOL    fResult;
    FARPROC lpProc;

    idEditSave    = idEditIn;
    idListboxSave = idListboxIn;
    idDirboxSave  = idDirboxIn;
    idPathSave    = idPathIn;

    /* Save the original extension. */
    if (lstrlen((LPSTR)szExtIn) > (CBEXTMAX - 1))
        *(szExtIn + (CBEXTMAX - 1)) = 0;
    lstrcpy((LPSTR)szExt, (LPSTR)szExtIn+1);
    szExtSave = szExtIn;

    /* Limit for bytes in filename is max bytes in filename less
       space for extension and 0 terminator. */
    cbRootNameMax = cbFileNameMaxIn - (CBEXTMAX + 1);
    szFileNameSave = szFileNameIn;
    rgbOpenSave = rgbOpenIn;
    pfpSave = pfp;

    lpProc = MakeProcInstance(DlgfnOpen, hInstance);
    fResult=DialogBox(hInstance, MAKEINTRESOURCE(idDlgIn), hwndParent, lpProc);
    FreeProcInstance(lpProc);

    if (lstrlen((LPSTR)szExt) > CBEXTMAX - 2)
        *(szExt + (CBEXTMAX - 2)) = 0;
    lstrcpy((LPSTR)szExtIn+1, (LPSTR)szExt);
    return fResult;
    }


/* ** Dialog function for Open File */
int far PASCAL DlgfnOpen(hwnd, msg, wParam, lParam)
    register HWND hwnd;
    unsigned msg;
    WORD wParam;
    LONG lParam;
    {
    int         item;
    char	rgch[128];
    int         cchFile, cchDir;
    register char   *pchFile;
    BOOL        fWild;
    short       nx;
    int         result = 2;    /* Assume illegal filename */

    switch (msg)
        {
        case WM_INITDIALOG:
            /* Set edit field with default search spec */
            SetDlgItemText(hwnd, idEditSave, (LPSTR)(szExtSave+1));

            /* Highlight the default extension */
/*            SendDlgItemMessage(hwnd, idEditSave, EM_SETSEL, 0, MAKELONG(6,0));*/

            /* Don't let user type more than cbRootNameMax bytes in edit ctl. */
            SendDlgItemMessage(hwnd, idEditSave, EM_LIMITTEXT, cbRootNameMax-1, 0L);

            /* fill list box with filenames that match spec, and fill static
               field with path name */
            if (DlgDirList(hwnd, (LPSTR)(szExtSave+1), 
                           idDirboxSave, idPathSave, ATTRDIRLIST))
	      {
                DlgDirList(hwnd, (LPSTR)(szExtSave+1), 
                           idListboxSave, idPathSave, ATTRFILELIST);
              }

            break;

        case WM_COMMAND:
            if (wParam == idListboxSave)
                wParam = ID_LISTBOX;

            if (wParam == idDirboxSave)
                wParam = ID_DIRBOX;

            else if (wParam == idEditSave)
                wParam = ID_EDIT;

            switch (wParam)
                {
                case IDOK:
LoadIt:
                    if (IsWindowEnabled(GetDlgItem(hwnd, IDOK)))
                        {
                        /* Get contents of edit field */
                        /* Add search spec if it does not contain one. */
                        GetDlgItemText(hwnd, idEditSave, 
                                       (LPSTR)szFileNameSave, 
                                       cbRootNameMax+1);
                        lstrcpy((LPSTR)rgch, (LPSTR)szFileNameSave);

                        /* Append appropriate extension to user's entry */
                        DlgAddCorrectExtension(rgch, TRUE);

                        /* Try to open directory.  If successful, fill listbox
                           with contents of new directory.  Otherwise, open 
                           datafile. */
                        if (FSearchSpec(rgch))
                          {
                            if (DlgDirList(hwnd, (LPSTR)rgch, 
                                           idDirboxSave, idPathSave, 
                                           ATTRDIRLIST))
                              {
                                DlgDirList(hwnd, (LPSTR)rgch, 
                                           idListboxSave, idPathSave, 
                                           ATTRFILELIST);
                                SetDlgItemText(hwnd, idEditSave, (LPSTR)rgch);

                                /* Copy the new extension to extension 
                                   holder. */
                                if (szFileNameSave[0]=='*')
                                    lstrcpy((LPSTR)szExt, 
                                            (LPSTR)szFileNameSave);

                                break;
                               }
                          }

                    DlgAddCorrectExtension(szFileNameSave, FALSE);

                    /* If no directory list and filename contained search spec,
                       honk and don't try to open. */
                    if (FSearchSpec(szFileNameSave))
                      {
                        MessageBeep(0);
                        break;
                      }

                    /* Make filename upper case and if it's a legal dos
                       name, try to open the file. */
                    AnsiUpper((LPSTR)szFileNameSave);
                    if (DlgCheckFileName(szFileNameSave))
                      {
                        result = 1;
                        *pfpSave = OpenFile((LPSTR)szFileNameSave, 
                                            (LPOFSTRUCT)rgbOpenSave, 
                                            OF_PROMPT+OF_CANCEL);

                        if ((*pfpSave == -1) && 
                            (((POFSTRUCT)rgbOpenSave)->nErrCode == 0))
                            result = 2;
                      }
                    EndDialog(hwnd, result);
                }
                break;

            case IDCANCEL:
                /* User pressed cancel.  Just take down dialog box. */
                EndDialog(hwnd, 0);
                break;


            /* User single clicked or doubled clicked in listbox -
               Single click means fill edit box with selection.
               Double click means go ahead and open the selection. */

            case ID_DIRBOX:
            case ID_LISTBOX:
                switch (HIWORD(lParam))
                    {
                    /* Single click case */
                    case LBN_SELCHANGE:
                        GetDlgItemText(hwnd, idEditSave, 
                                       (LPSTR)rgch, cbRootNameMax+1);

                        /* Get selection, which may be either a prefix to a 
                           new search path or a filename. DlgDirSelect parses
                           selection, and appends a backslash if selection is 
                           a prefix */

                        /* 21-Mar-1989, These ifs are used because
                           imbedding wParam in DlgDirSelect gave RIP 0x0007 */
                        if (wParam==ID_DIRBOX)
                          {
                            SendDlgItemMessage(hwnd, idListboxSave, 
                                               LB_SETCURSEL, -1, 0L);
                            nx=DlgDirSelect(hwnd, 
                                            szFileNameSave, 
                                            idDirboxSave);
                          }

                        if (wParam==ID_LISTBOX)
                          {
                            SendDlgItemMessage(hwnd, idDirboxSave, 
                                               LB_SETCURSEL, -1, 0L);
                            nx=DlgDirSelect(hwnd, 
                                            szFileNameSave, 
                                            idListboxSave);
                          }

                        if (nx)
                          {
                            cchDir = lstrlen((LPSTR)szFileNameSave);
                            cchFile = lstrlen((LPSTR)rgch);
                            pchFile = rgch+cchFile;

                            /* Now see if there are any wild characters (* or
                               ?) in edit field.  If so, append to prefix. If 
                               edit field contains no wild cards append 
                               default search spec which is  "*.TXT" for 
                               notepad. */
                            fWild = (*pchFile == '*' || *pchFile == ':');
                            while (pchFile > rgch)
                                {
                                   pchFile = (char *)AnsiPrev((LPSTR)(rgch), 
                                                              (LPSTR)pchFile);

                                   if (*pchFile == '*' || *pchFile == '?')
                                       fWild = TRUE;

                                   if (*pchFile == '\\' || *pchFile == ':')
                                     {
                                       pchFile=(char *)AnsiNext((LPSTR)pchFile);
                                       break;
                                     }
                                }

                            if (fWild)
                               lstrcpy(szFileNameSave + cchDir, pchFile);
                            else
                               lstrcat(szFileNameSave, (LPSTR)(szExt));
                          }

                        /* Set edit field to entire file/path name. */
                        SetDlgItemText(hwnd, idEditSave, 
                                       (LPSTR)szFileNameSave);
                        break;

                    /* Double click case - first click has already been 
                       processed as single click */
                    case LBN_DBLCLK:
                        /* Tue  21-Mar-1989 , added support for Dir box and
                           separate file box. */
			if (wParam == idDirboxSave)
                          {
                            if (DlgDirList(hwnd, szFileNameSave, 
                                       idDirboxSave, idPathSave, 
                                       ATTRDIRLIST))
	  		      {
                                if (DlgDirList(hwnd, szFileNameSave, 
                                           idListboxSave, idPathSave, 
                                           ATTRFILELIST))
                                    SetDlgItemText(hwnd, 
					           idEditSave, 
						   szFileNameSave);
                              }
		            else
		                break;
                          }
                       else
                            goto LoadIt;    /* go load it up */
			  
                    }
                    break;

                case ID_EDIT:
                    DlgCheckOkEnable(hwnd, idEditSave, HIWORD(lParam));
                    break;

                default:
                    return(FALSE);
                }
            default:
                return FALSE;
            }
        return(TRUE);
    }


/* ** Enable ok button in a dialog box if and only if edit item
      contains text.  Edit item must have id of idEditSave */
void far DlgCheckOkEnable(hwnd, idEdit, message)
    HWND    hwnd;
    int     idEdit;
    unsigned message;
    {
    if (message == EN_CHANGE)
        EnableWindow(GetDlgItem(hwnd, IDOK),
                    (SendMessage(GetDlgItem(hwnd, idEdit), WM_GETTEXTLENGTH, 0, 0L)));

    }

/* ** Given filename or partial filename or search spec or partial
      search spec, add appropriate extension. */
DlgAddCorrectExtension(szEdit, fSearching)
    char    *szEdit;
    BOOL    fSearching;
    {
    register char    *pchLast;
    register char    *pchT;
    int              ichExt;
    BOOL             fDone = FALSE;
    int              cchEdit;

    pchT = pchLast = (char *)AnsiPrev((LPSTR)szEdit, (LPSTR)(szEdit + (cchEdit = lstrlen((LPSTR)szEdit))));

    if ((*pchLast == '.' && *(AnsiPrev((LPSTR)szEdit, (LPSTR)pchLast)) == '.') && cchEdit == 2)
        ichExt = 0;
    else
        if (*pchLast == '\\' || *pchLast == ':')
            ichExt = 1;
        else
            {
            ichExt = fSearching ? 0 : 2;
            for (; pchT > szEdit; pchT = (char *)AnsiPrev((LPSTR)szEdit, (LPSTR)pchT))
                {
                /* If we're not searching and we encounter a period, don't add
                   any extension.  If we are searching, period is assumed to be
                   part of directory name, so go ahead and add extension. However,
                   if we are searching and find a search spec, do not add any
                   extension. */
                if (fSearching)
                    {
                    if (*pchT == '*' || *pchT == '?')
                        return;
                    }
                else
                    if (*pchT == '.')
                        return;

                /* Quit when we get to beginning of last node. */
                if (*pchT == '\\')
                    break;
                }
            /* Special case hack fix since AnsiPrev can not return value less than
               szEdit. If first char is wild card, return without appending. */
            if (fSearching && (*pchT == '*' || *pchT == '?'))
                return;
            }

#ifdef DBCS
    lstrcpy((LPSTR)AnsiNext(pchLast), (LPSTR)(szExtSave+ichExt));
#else
    lstrcpy((LPSTR)(pchLast+1), (LPSTR)(szExtSave+ichExt));
#endif
    }


/* ** Check for legal filename. Strip leading blanks and
      0 terminate */
BOOL	far DlgCheckFilename(pch)
    register char   *pch;
    {
#ifndef CRISPY

    OFSTRUCT	ofT;
    return (OpenFile((LPSTR)pch, (LPOFSTRUCT)&ofT, OF_PARSE) == 0);
    }

#else

    int             cchFN;
    register int    cchT;
    char            *pchIn;
    char            *pchFirst;
    char            *pchSave;
    int             s;
    BOOL            fBackSlash;

    s = 0;
    fBackSlash = FALSE;
    pchIn = pch;
    for (;; pch = (char *)AnsiNext((LPSTR)pch))
        {
        switch (s)
            {
            /* Trim leading blanks */

            case 0:
                if (*pch == ' ')
                    break;

            if (*pch == '\\')
                {
		pchFirst = pch;
		cchT = 0;
		s = 2;
                }
            else
                if (*pch == 0 || !IsChLegal(*pch))
                    return FALSE;

            else
                {
		pchFirst = pch;
                cchT = 1;

		if (*pch == '.')
		    s = 5;
		else
		    s = 1;
                }
            break;


            /* Volume, drive, subdirectory  node or filename */
            case 1:
                if (*pch == ':' && cchT == 1)
                    {
                    if (*(pch-1) < 'A' || *(pch-1) > 'Z')
                        return FALSE;
                    s = 2;
                    cchT--;
                    }
                else
                    if (*pch == '\\')
                        {
                        if (*(pch+1) == '\\')
                            return FALSE;
                        cchT = 0;
                        }
                    else
                        if (*pch == '.')
                            {
                            cchT = 0;
                            s = 3;
                            }
                        else
                            if (!IsChLegal(*pch))
                                return FALSE;

                            else
                                if (*pch == 0)
                                    goto RetGood;
                                else
                                    if (cchT++)
                                        s++;
                break;

            /* sub directory node or filename */
            case 2:
                if (*pch == '\\')
                    {
                    if (*(pch+1) == '\\')
                        return FALSE;

                    fBackSlash = TRUE;
                    cchT = 0;
                    }
                else
                    if (*pch == '.')
                        {
                        if (*pch+1 == '.')
                            {
                            if (fBackSlash || cchT)
                                return FALSE;

                            s = 5;
                            cchT = 1;
                            }
                        else
                            {
                            s++;
                            cchT = 0;
                            }
                        }
                    else
                        if (*pch == 0)
                            goto RetGood;
                        else
                            if (cchT++ > 7 || *pch == ' ' || !IsChLegal(*pch))
                                return FALSE;
                break;


            /* up to three characters in extension */
            case 3:
                if (*pch == 0)
                    goto   RetGood;

                if (cchT++ > 2 || *pch == '.' || !IsChLegal(*pch))
                    return FALSE;

                if (*pch == ' ')
                    {
                    pchSave = pch;
                    s++;
                    }
                break;


            /* Trim trailing blanks */
            case 4:
                if (*pch == 0)
                    {
                    *pchSave = 0;
                    goto RetGood;
                    }
                else
                    if (*pch != ' ')
                        return FALSE;
                break;


            /* check for ..\ */
            case 5:
                if (*pch++ != '.' || *pch != '\\')
                    return FALSE;

                cchT = 0;
                fBackSlash = TRUE;
                s = 2;
                break;
            }
        }
RetGood:
        if (pchFirst != pchIn)
            lstrcpy((LPSTR)pchIn, (LPSTR)pchFirst);

        return TRUE;
    }



/* ** Check for legal MS-DOS filename characters.
      return TRUE if legal, FALSE otherwise. */
BOOL IsChLegal(ch)
    int     ch;
    {
    register char    *pch = rgchNg;
    register int     ich = 0;

    if (ch < ' ')
        return FALSE;

    rgchNg[CCHNG-1] = ch;

    while (ch != *pch++)
        ich++;

    return (ich == CCHNG-1);
    }
#endif



/* ** return TRUE iff 0 terminated string contains a '*' or '\' */
BOOL   FSearchSpec(sz)
    register char    *sz;
    {
#ifdef DBCS
    for( ; *sz; sz = AnsiNext(sz))
    {
	if (*sz == '*' || *sz == '?')
            return TRUE;
    }
#else
    for (; *sz;sz++)
	if (*sz == '*' || *sz == '?')
            return TRUE;
#endif
    return FALSE;
    }
