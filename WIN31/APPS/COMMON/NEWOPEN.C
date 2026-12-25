/* ** This file contains routines required to display a standard open
      dialog box.  Apps can directly link to object file or modify this
      source for slightly different dialog box.

      Note - in order to use these routines, the application must
      export DlgfnOpen().  Also, an app that uses these routines must
      be running ss=ds, since they use near pointers into stack.
*/

#include "windows.h"
#define LSTRING
#include "winexp.h"

#define ATTRDIRLIST     0x4010  /* include directories and drives in listbox */
#define ID_LISTBOX      10
#define ID_EDIT         11
#define CBEXTMAX        6  /* Number of bytes in "\*.txt" */

/* PHILHE: Exclusive drive and directory attributes.  Used
 * when separating drives/directorys from files.
 */
#define XATTRDIRLIST     0xC010  

int idEditSave;
int idListboxSave;
int idPathSave;
char *   szExtSave;
char *   szFileNameSave;
int     *pfpSave;
char *  rgbOpenSave;
int     cbRootNameMax;

#define CCHNG       15
char    rgchNg[CCHNG] =  {'"', '\\', '/', '[', ']', ':', '|',
                          '<', '>', '+', '=', ';', ',', ' ', 0};

 /* PHILHE: Added fDirListbox.  Flag set when using dual
  * listboxes.  Initialize to FALSE, should be set ONLY by
  * DlgOpen2.
  */
BOOL fDirListbox = FALSE;

/* PHILHE: Added idPathboxSave.  Saves ID of path listbox,
 * initialized to 0, should be set ONLY by DlgOpen2.  Value
 * can be guarenteed when flag fDirListbox above is TRUE.
 */
int idPathboxSave = 0;

int far DlgfnOpen();
void far DlgCheckOkEnable();
BOOL far DlgCheckFileName();
/* PHILHE: definition of DlgRemoveBracket. */
BOOL far DlgRemoveBracket();
/* PHILHE: definition of DlgOpenInit. */
far DlgOpenInit();


/* ** Display dialog box for opening files.  Allow user to interact with
      dialogbox, change directories as necessary, and try to open file if user
      selects one.  Automatically append extension to filename if necessary.
      The open dialog box contains an edit field, listbox, static field,
      and OK and CANCEL buttons.

      This routine correctly parses filenames containing KANJI characters.

      Input -   hInstance if app module instance handle.
                hwndParent is window handle of parent window
                idDlgIn is dialog id
                idEditIn is id of edit field
                idListboxIn is id of listbox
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

      Returns -     -1 if user enters illegal file name and presses ok
                     0 if user presses cancel
                     1 if user enters legal filename and presses ok
*/
/* PHILHE: Added function DlgOpen2 which has arguments of 
 * DlgOpen and idPathBoxIn.  The idPathBoxIn arg. is the ID
 * value of the directory listbox.
 */

int far DlgOpen2(hInstance, hwndParent, idDlgIn, idEditIn, idListboxIn, idPathIn,
                szExtIn, cbFileNameMaxIn, szFileNameIn, rgbOpenIn, pfp, 
                idPathboxIn)
HANDLE  hInstance;
HWND    hwndParent;
int     idDlgIn, idEditIn, idListboxIn, idPathIn;
char    *szExtIn;
int     cbFileNameMaxIn;
char    *szFileNameIn;
char *  rgbOpenIn;
int     *pfp;
int     idPathboxIn;
{
 /* PHILHE: Save ID of drive listbox.
  */
    idPathboxSave = idPathboxIn;
 /* PHILHE: Turn on dual listbox flag 
  */
    fDirListbox = TRUE;
return(DlgOpenInit(hInstance, 
            hwndParent, 
            idDlgIn, 
            idEditIn, 
            idListboxIn, 
            idPathIn,
            szExtIn, 
            cbFileNameMaxIn, 
            szFileNameIn, 
            rgbOpenIn, 
            pfp));
}



int far DlgOpen(hInstance, hwndParent, idDlgIn, idEditIn, idListboxIn, idPathIn,
                szExtIn, cbFileNameMaxIn, szFileNameIn, rgbOpenIn, pfp)
HANDLE  hInstance;
HWND    hwndParent;
int     idDlgIn, idEditIn, idListboxIn, idPathIn;
char    *szExtIn;
int     cbFileNameMaxIn;
char    *szFileNameIn;
char *  rgbOpenIn;
int     *pfp;
{
return (DlgOpenInit(hInstance, 
            hwndParent, 
            idDlgIn, 
            idEditIn, 
            idListboxIn, 
            idPathIn,
            szExtIn, 
            cbFileNameMaxIn, 
            szFileNameIn, 
            rgbOpenIn, 
            pfp));
}

/* PHILHE: Added function DlgOpenInit to process
 * duplicate initializations and DialogBox calls
 * in for DlgOpen and DlgOpen2 functions.
 */

int far DlgOpenInit(hInstance, hwndParent, idDlgIn, idEditIn, idListboxIn, idPathIn,
                szExtIn, cbFileNameMaxIn, szFileNameIn, rgbOpenIn, pfp)
HANDLE  hInstance;
HWND    hwndParent;
int     idDlgIn, idEditIn, idListboxIn, idPathIn;
char    *szExtIn;
int     cbFileNameMaxIn;
char    *szFileNameIn;
char *  rgbOpenIn;
int     *pfp;
{
    BOOL    fResult;
    FARPROC lpProc;

    idEditSave = idEditIn;
    idListboxSave = idListboxIn;
    idPathSave = idPathIn;
    szExtSave = szExtIn;
    /* Limit for bytes in filename is max bytes in filename less
       space for extension and 0 terminator. */
    cbRootNameMax = cbFileNameMaxIn - CBEXTMAX - 1;
    szFileNameSave = szFileNameIn;
    rgbOpenSave = rgbOpenIn;
    pfpSave = pfp;
    fResult = DialogBox(hInstance, MAKEINTRESOURCE(idDlgIn), hwndParent, lpProc = MakeProcInstance(DlgfnOpen, hInstance));
    FreeProcInstance(lpProc);
    return fResult;
}


/* ** Dialog function for Open File */
int far DlgfnOpen(hwnd, msg, wParam, lParam)
HWND hwnd;
unsigned msg;
WORD wParam;
LONG lParam;
{
    int item;
    char rgch[256];
    int cchFile, cchDir;
    char *pchFile;
    BOOL    fWild;
    int     result = -1;    /* Assume illegal filename */
/* PHILHE: Drive flag.  Set only if both DlgOpen2 was called
 * to create dialog AND the wParam value is the ID of the
 * drive listbox.  
 * Used in two tests: 
 *   1. A check for listbox activity.
 *   2. Test which listbox to read after directory/drive
 *      has been selected.
 */
    BOOL  fDirBox = FALSE;

    switch (msg) {
    case WM_INITDIALOG:
        /* Set edit field with default search spec */
        SetDlgItemText(hwnd, idEditSave, (LPSTR)(szExtSave+1));
        /* Don't let user type more than cbRootNameMax bytes in edit ctl. */
        SendDlgItemMessage(hwnd, idEditSave, EM_LIMITTEXT, cbRootNameMax, 0L);

        /* fill list box with filenames that match spec, and fill static
           field with path name */

/* PHILHE: DlgRemoveBracket will ensure correct listbox is
 * filled with directory and drive lists and will fill 
 * single listboxs with both files and drives/directories.
 */
        if(!DlgRemoveBracket(hwnd,(LPSTR)(szExtSave+1)))
            EndDialog(hwnd, 0);
        break;

    case WM_COMMAND:
/* PHILHE: Set fDirbox flag below if dual boxes are being
 * used and the wParam value is the ID of the drive listbox.
 */
        if (fDirListbox && (wParam == idPathboxSave))
             fDirBox = TRUE;

        if (fDirBox || (wParam == idListboxSave))
             wParam = ID_LISTBOX;
        else if (wParam == idEditSave)
            wParam = ID_EDIT;
        switch (wParam) {
        case IDOK:
            if (IsWindowEnabled(GetDlgItem(hwnd, IDOK))) {
                /* Get contents of edit field */
                /* Add search spec if it does not contain one. */
                GetDlgItemText(hwnd, idEditSave, (LPSTR)szFileNameSave, cbRootNameMax);
                lstrcpy((LPSTR)rgch, (LPSTR)szFileNameSave);

                /* Append appropriate extension to user's entry */
                DlgAddCorrectExtension(rgch, TRUE);
                /* Try to open directory.  If successful, fill listbox with
                   contents of new directory.  Otherwise, open datafile. */
                if (FSearchSpec(rgch)) {
/* PHILHE: DlgRemoveBracket will ensure correct listbox is
 * filled with directory and drive lists and will fill 
 * single listboxs with both files and drives/directories.
 */
                   if (DlgRemoveBracket(hwnd,(LPSTR)rgch))
                    {

                        lstrcpy((LPSTR)szFileNameSave, (LPSTR)rgch);
                        SetDlgItemText(hwnd, idEditSave, (LPSTR)szFileNameSave);
                        break;
                    }
                }

                DlgAddCorrectExtension(szFileNameSave, FALSE);
                /* If no directory list and filename contained search spec,
                   honk and don't try to open. */
                if (FSearchSpec(szFileNameSave)) {
                    MessageBeep(0);
                    break;
                }
LoadIt:
                /* Make filename upper case and if it's a legal dos
                   name, try to open the file. */
                AnsiUpper((LPSTR)szFileNameSave);
                if (DlgCheckFileName(rgch)) {
                    result = 1;
                    *pfpSave = OpenFile((LPSTR)szFileNameSave, (LPOFSTRUCT)rgbOpenSave, OF_PROMPT+OF_CANCEL);
                    if ((*pfpSave == -1) &&
                        (((POFSTRUCT)rgbOpenSave)->nErrCode == 0))
                            result = -1;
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
        case ID_LISTBOX:
            switch (HIWORD(lParam)) {

            /* Single click case */
            case 1:
                GetDlgItemText(hwnd, idEditSave, (LPSTR)rgch, cbRootNameMax);

                /* Get selection, which may be either a prefix to a new search
                   path or a filename. DlgDirSelect parses selection, and
                   appends a backslash if selection is a prefix */

/* PHILHE: Added following if statment to handle case of 
 * retrieving drive/directory from the idPathboxSave 
 * listbox.
 */
                if(fDirBox)
                   {
                    SendDlgItemMessage(hwnd,idPathboxSave,
                       LB_GETTEXT,SendDlgItemMessage(hwnd,
                           idPathboxSave,LB_GETCURSEL,0,0L),
                     (long)(LPSTR)szFileNameSave);
                    goto check_wild;
                   }

                if (DlgDirSelect(hwnd,
                       (LPSTR)szFileNameSave,idListboxSave))
                   {
/* PHILHE: Added label check_wild to merge current file
 * name with selected drive/directory.  Control 'drops in'
 * from if(fDirBox) statment above.
 */
                    check_wild:

                    cchDir = lstrlen((LPSTR)szFileNameSave);
                    cchFile = lstrlen((LPSTR)rgch);
                    pchFile = rgch+cchFile;

                    /* Now see if there are any wild characters (* or ?) in
                       edit field.  If so, append to prefix. If edit field
                       contains no wild cards append default search spec
                       which is  "*.TXT" for notepad. */
                    fWild = (*pchFile == '*' || *pchFile == ':');
                    while (pchFile > rgch) {
                        pchFile = (char *)AnsiPrev((LPSTR)(rgch), (LPSTR)pchFile);
                        if (*pchFile == '*' || *pchFile == '?')
                            fWild = TRUE;
                        if (*pchFile == '\\' || *pchFile == ':') {
                            pchFile = (char *)AnsiNext((LPSTR)pchFile);
                            break;
                        }
                    }
                    if (fWild)
                        lstrcpy((LPSTR)szFileNameSave + cchDir, (LPSTR)pchFile);
                    else
                        lstrcpy((LPSTR)szFileNameSave + cchDir, (LPSTR)(szExtSave+1));
                }

                /* Set edit field to entire file/path name. */
                SetDlgItemText(hwnd, idEditSave, (LPSTR)szFileNameSave);

                break;

            /* Double click case - first click has already been processed
               as single click */
            case 2:
                /* Basically the same as ok.  If new selection is directory,
                   open it and list it.  Otherwise, open file. */

/* PHILHE: DlgRemoveBracket will ensure correct listbox is
 * filled with directory and drive lists and will fill 
 * single listboxs with both files and drives/directories.
 */
               if (DlgRemoveBracket(hwnd,(LPSTR)szFileNameSave))
               {
                    SetDlgItemText(hwnd, idEditSave, (LPSTR)szFileNameSave);
                    break;
                }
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


/* PHILHE: New function which fills dual listbox or single 
 * listbox with drives and directories.  The arguments are
 * a handle to the dialog box and a long pointer to the
 * path specifier.  Return value is non-zero if successful,
 * zero if an error occured.
 */
BOOL far DlgRemoveBracket(hDlg,lpPathSpec)
HWND hDlg;
LPSTR lpPathSpec;
{
int count, DirLen;
BOOL fReturn = TRUE; 
char szDirDrive[11];
LPSTR szPtr;

/* Fill file listbox with files or files and dir. */
fReturn = DlgDirList(hDlg,lpPathSpec,idListboxSave,
              idPathSave,(fDirListbox ? 0 : ATTRDIRLIST));

 /* handles case of single dialog box or if there was an
  * error during the filling of the file listbox
  */
if(!fDirListbox || !fReturn)
   return(fReturn);


/* remove listbox entries */
SendDlgItemMessage(hDlg,idPathboxSave,LB_RESETCONTENT, 0,0L);

/* turn off redraw flag in path listbox */
SendDlgItemMessage(hDlg,idPathboxSave,WM_SETREDRAW,0,0L);

/* Fill path listbox,  return FALSE if an error */
if(SendDlgItemMessage(hDlg,idPathboxSave,LB_DIR,
            XATTRDIRLIST,(long)(LPSTR)"*.*") == LB_ERR)
     return(FALSE);

/* Get count of listbox items, return FALSE if an error */
if((count = SendDlgItemMessage(hDlg,idPathboxSave,
                  LB_GETCOUNT,0,0L)) == LB_ERR)
    return(FALSE);

/* Get a copy of every listbox item and replace it with 
 * an unbracketed drive or directory specifier.
 */
while(count--)
  {
   /* Get the next item and its length, return FALSE if
    * an error occurs
    */
   if((DirLen =SendDlgItemMessage(hDlg,idPathboxSave,
               LB_GETTEXT,count,(long)(LPSTR)szDirDrive))
               == LB_ERR)
      return(FALSE);
  /* Replace brackets with ':' or '\\' */
  if(szDirDrive[1] == '-') /* drive */
    {
     szPtr = (LPSTR)&szDirDrive[2];
     szDirDrive[3] = ':';
     szDirDrive[4] = '\0';
    }
  else
    {
     szPtr = (LPSTR)&szDirDrive[1];
     szDirDrive[DirLen-1] = '\\';
     szDirDrive[DirLen] = '\0';
    }
  /* Delete bracketed item */
  if(SendDlgItemMessage(hDlg,idPathboxSave,LB_DELETESTRING, 
            count,0L) == LB_ERR)
     return(FALSE);
  /* Insert unbracketed item in its place */
  if(SendDlgItemMessage(hDlg,idPathboxSave,LB_INSERTSTRING, 
            count,(long)szPtr) == LB_ERR)
     return(FALSE);
  }
/* Turn on redraw flag */
SendDlgItemMessage(hDlg,idPathboxSave,WM_SETREDRAW, 1,0L);
InvalidateRect(GetDlgItem(hDlg,idPathboxSave),(LPRECT)NULL,TRUE);
}



/* ** Enable ok button in a dialog box if and only if edit item
      contains text.  Edit item must have id of idEditSave */
void far DlgCheckOkEnable(hwnd, idEdit, message)
HWND    hwnd;
int     idEdit;
unsigned message;
{
    if (message == EN_CHANGE) {
        EnableWindow(GetDlgItem(hwnd, IDOK), (SendMessage(GetDlgItem(hwnd, idEdit), WM_GETTEXTLENGTH, 0, 0L)));
    }
}

/* ** Given filename or partial filename or search spec or partial
      search spec, add appropriate extension. */
DlgAddCorrectExtension(szEdit, fSearching)
char    *szEdit;
BOOL    fSearching;
{
    register char    *pchLast;
    register char    *pchT;
    int ichExt;
    BOOL    fDone = FALSE;
    int     cchEdit;

    pchT = pchLast = (char *)AnsiPrev((LPSTR)szEdit, (LPSTR)(szEdit + (cchEdit = lstrlen((LPSTR)szEdit))));

    if ((*pchLast == '.' && *(AnsiPrev((LPSTR)szEdit, (LPSTR)pchLast)) == '.') && cchEdit == 2)
        ichExt = 0;
    else if (*pchLast == '\\' || *pchLast == ':')
        ichExt = 1;
    else {
        ichExt = fSearching ? 0 : 2;
        for (; pchT > szEdit; pchT = (char *)AnsiPrev((LPSTR)szEdit, (LPSTR)pchT)) {
            /* If we're not searching and we encounter a period, don't add
               any extension.  If we are searching, period is assumed to be
               part of directory name, so go ahead and add extension. However,
               if we are searching and find a search spec, do not add any
               extension. */
            if (fSearching) {
                if (*pchT == '*' || *pchT == '?')
                    return;
            } else if (*pchT == '.'){
                return;
            }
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
BOOL    far DlgCheckFilename(pch)
register char   *pch;
{
#ifndef CRISPY

    OFSTRUCT    ofT;
    return (OpenFile((LPSTR)pch, (LPOFSTRUCT)&ofT, OF_PARSE) == 0);
}
#else


    int     cchFN;
    register int     cchT;
    char        *pchIn;
    char        *pchFirst;
    char        *pchSave;
    int     s;
    BOOL        fBackSlash;

    s = 0;
    fBackSlash = FALSE;
    pchIn = pch;
    for (;; pch = (char *)AnsiNext((LPSTR)pch)) {

        switch (s) {

        /* Trim leading blanks */
        case 0:
            if (*pch == ' ')
                break;

            if (*pch == '\\') {
                pchFirst = pch;
                cchT = 0;
                s = 2;
            } else if (*pch == 0 || !IsChLegal(*pch)) {
                return FALSE;

            } else {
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
            if (*pch == ':' && cchT == 1) {
                if (*(pch-1) < 'A' || *(pch-1) > 'Z')
                    return FALSE;
                s = 2;
                cchT--;
            } else if (*pch == '\\') {
                if (*(pch+1) == '\\')
                    return FALSE;
                cchT = 0;
             } else if (*pch == '.') {
                cchT = 0;
                s = 3;
            } else if (!IsChLegal(*pch))
                return FALSE;
            else if (*pch == 0)
                goto RetGood;
            else if (cchT++) {
                s++;
            }
            break;

        /* sub directory node or filename */
        case 2:
            if (*pch == '\\') {
                if (*(pch+1) == '\\')
                    return FALSE;
                fBackSlash = TRUE;
                cchT = 0;
            } else if (*pch == '.') {
                if (*pch+1 == '.') {
                    if (fBackSlash || cchT)
                        return FALSE;
                    s = 5;
                    cchT = 1;
                } else {
                    s++;
                    cchT = 0;
                }
            } else if (*pch == 0)
                goto RetGood;
            else if (cchT++ > 7 || *pch == ' ' || !IsChLegal(*pch))
                return FALSE;
            break;

        /* up to three characters in extension */
        case 3:
            if (*pch == 0) {
                goto   RetGood;
            }

            if (cchT++ > 2 || *pch == '.' || !IsChLegal(*pch))
                return FALSE;

            if (*pch == ' ') {
                pchSave = pch;
                s++;
            }
            break;

        /* Trim trailing blanks */
        case 4:
            if (*pch == 0) {
                *pchSave = 0;
                goto RetGood;
            } else if (*pch != ' ')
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
        register int ich = 0;

        if (ch < ' ')
            return FALSE;

        rgchNg[CCHNG-1] = ch;
#ifdef DBCS
        while (ch != *pch){
	    if( IsDBCSLeadByte( *pch ) )
		ich++;
            ich++;
            pch = AnsiNext( pch );
        }
#else
        while (ch != *pch++)
            ich++;
#endif

        return (ich == CCHNG-1);
}
#endif

/* ** return TRUE iff 0 terminated string contains a '*' or '\' */
BOOL    FSearchSpec(sz)
register char    *sz;
{
#ifdef DBCS
    for(; *sz; sz = AnsiNext( sz ) )
	if (*sz == '*' || *sz == '?')
            return TRUE;
#else
    for (; *sz;sz++) {
        if (*sz == '*' || *sz == '?')
            return TRUE;
    }
#endif
    return FALSE;
}
