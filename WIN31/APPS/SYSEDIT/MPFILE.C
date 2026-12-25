/*
 *  MPFILE.C
 *
 *  Multi-Notepad demonstration of the new MDI API in Windows 3.00
 *  Code for doing File IO, etc.
 *
 */

#include "sysedit.h"

#define ERROR_ALREADY_WARNED 0x8000

VOID NEAR PASCAL GetFileName(PSTR);
int  FAR PASCAL DialogBoxParam(HANDLE,LPSTR,HWND,FARPROC,LONG);
int  FAR PASCAL _lrename(LPSTR,LPSTR);
WORD FAR PASCAL GetFileAttributes(LPSTR);

/*
 *  AddFile
 *
 *  Creates a new MDI window.  Optionally loads a file into the window
 *  if the lpName parameter is non-NULL
 */

HWND FAR PASCAL AddFile(char *pName)
{
    HWND hwnd;

    char sz[160];
    MDICREATESTRUCT mcs;

    if (!pName)
	{
	LoadString(hInst,IDS_UNTITLED,sz,sizeof(sz));
	mcs.szTitle=(LPSTR)sz;
	}
    else
	{
	/* title the window with the filename
	 */
	AnsiUpper(pName);
	mcs.szTitle=(LPSTR)pName;
	}

    mcs.szClass=szChild;
    mcs.hOwner=hInst;

    /* use default size... */
    mcs.x=mcs.cx=CW_USEDEFAULT;
    mcs.y=mcs.cy=CW_USEDEFAULT;

    /* set the style of the window */
    mcs.style=styleDefault;

    /* tell the MDI Client to create the child */
    hwnd=(WORD)SendMessage(hwndMDIClient,WM_MDICREATE,0,(LONG)(LPMDICREATESTRUCT)&mcs);

    /* did we get a file? read it into the window */
    LoadFile(hwnd,pName);

    /* return the window handle */
    return hwnd;

}

/*
 *  LoadFile
 *
 *  Given the handle of a window and filename, read the file into the
 *  window's edit control child
 */
int FAR PASCAL LoadFile(HWND hwnd, char *pName)
{
    WORD length;
    HANDLE hT;
    LPSTR lpb;
    HWND hwndEdit;
    int fh;
OFSTRUCT ofs[1];

    hwndEdit = GetWindowWord(hwnd,GWW_HWNDEDIT);

    /* the file has a title... */
    SetWindowWord(hwnd,GWW_UNTITLED,0);

    /* file may already be opened by File/Open dialog
     * If not, open it now
     */
/*    fh=_lopen(pName,0);  */
		fh=OpenFile(pName,&ofs[0],OF_READ);

    /* make sure it's a valid file handle (we could open it) */
    if (fh<0)
	{
    blech:
	/* report the error */
	MPError(hwnd,MB_OK|MB_ICONHAND,IDS_CANTOPEN,(LPSTR)pName);
	return FALSE;
	}

    /* find the length of the file */
    length=(WORD)_llseek(fh,0L,2);
    _llseek(fh,0L,0);

    /* make sure the edit control's buffer is large enough */
    hT = (HANDLE)SendMessage(hwndEdit,EM_GETHANDLE,0,0L);
    if (!LocalReAlloc(hT,length+1,LHND))
	{
	/* error, fail */
	_lclose(fh);
	goto blech;
	}

    /* read the file into the buffer */
    if (length != _lread(fh,(lpb=(LPSTR)LocalLock(hT)),length))
	MPError(hwnd,MB_OK|MB_ICONHAND,IDS_CANTREAD,(LPSTR) pName);

    /* zero terminate it */
    lpb[length]=0;
    LocalUnlock(hT);

    /* tell the edit control to reinitialize its internal stuff */
    SendMessage(hwndEdit,EM_SETHANDLE,hT,0L);
    _lclose(fh);

    return TRUE;

}

/*
 *  ReadFile
 *
 *  Response to File/Open menu
 *  Pops up a standard File/Open dialog, and then creates a new window
 *  with the contents of the selected file
 */
VOID FAR PASCAL ReadFile(HWND hwnd)
{
		char szFile[128];

		GetFileName(szFile);
		if (*szFile)
	AddFile(szFile);

}

/*
 *  SaveFile
 *
 *  Save the contents of the edit control to a file.
 */
VOID FAR PASCAL SaveFile(HWND hwnd)
{
    HANDLE hT;
    LPSTR lpT;
    BOOL bError = FALSE;
    char szFile[64];
    char szTmpFile[64], szBakFile[64];
    WORD cch;
    int fh;
    OFSTRUCT of;
    HWND hwndEdit=GetWindowWord(hwnd,GWW_HWNDEDIT);

    GetWindowText(hwnd,szFile,sizeof(szFile));

    if (GetFileAttributes((LPSTR) szFile) & 0x0001)  /* Check for Read Only */
	{
	MPError(hwnd,MB_OK|MB_ICONHAND,IDS_READONLY,(LPSTR)szFile);
	return;
	}

    /* make backup filename */
    lstrcpy(szBakFile, szFile);
#ifdef DBCS
    for (lpT=szBakFile+lstrlen(szBakFile);
         lpT > szBakFile && *lpT != '.' && *lpT != '\\';
         lpT=AnsiPrev(szBakFile,lpT))
         ;
#else
    for (lpT=szBakFile+lstrlen(szBakFile); 
         lpT > szBakFile && *lpT != '.' && *lpT != '\\';
         --lpT)
         ;
#endif
    if (lpT == szBakFile || *lpT != '.') 
       lpT = szBakFile+lstrlen(szBakFile);
    *lpT++ = '.';
    LoadString(hInst,IDS_ADDBACK,lpT,(LPSTR)szBakFile+sizeof(szBakFile)-lpT);

    /* if there is no extension ('untitled') add .TXT */
#ifdef DBCS
    for(cch=FALSE, lpT=szFile; *lpT; lpT=AnsiNext(lpT))
	switch (*lpT)
	    {
	case '.': cch=TRUE; break;
   // !!! unnecessary - loop terminates before it gets here
	case '\0': cch=FALSE; break;
	case '\\': case ':': cch=FALSE; break;
	    }
#else
    for(cch=FALSE, lpT=szFile; *lpT; lpT++)
	switch (*lpT)
	    {
	case '.': cch=TRUE; break;
   // !!! unnecessary - loop terminates before it gets here
	case '\0': cch=FALSE; break;    
	case '\\': case ':': cch=FALSE; break;
	    }
#endif

    if (!cch)
	LoadString(hInst,IDS_ADDEXT,lpT,(LPSTR) szFile + sizeof(szFile) - lpT);

   /* make temporary filename */
   GetTempFileName(TF_FORCEDRIVE | *szFile, "syd", 0, szTmpFile);

		fh=OpenFile(szTmpFile,&of,OF_WRITE|OF_CREATE);

    /* couldn't open, complain */
    if (fh<0)
	{
	MPError(hwnd,MB_OK|MB_ICONHAND,IDS_CANTCREATE,(LPSTR)szFile);
	return;
	}

    /* find out how long the text to save is */
    cch=GetWindowTextLength(hwndEdit);

    /* get the text buffer */
    hT=(HANDLE)SendMessage(hwndEdit,EM_GETHANDLE,0,0L);
    lpT=(LPSTR)LocalLock(hT);

    /* write out the buffer */
    if (cch!=_lwrite(fh,lpT,cch)) {
	MPError(hwnd,MB_OK|MB_ICONHAND,IDS_CANTWRITE,(LPSTR)szFile);
        bError = ERROR_ALREADY_WARNED;  /* Dos will not return this error */
   }

    /* clean up after the save */
    LocalUnlock(hT);
    SendMessage(hwndEdit,EM_SETHANDLE,hT,0L);

    _lclose(fh);

    if (!bError && OpenFile(szFile, &of, OF_EXIST) != -1) {
       OpenFile(szBakFile, &of, OF_DELETE);

/* HACK!!!  OpenFile's return value for OF_DELETE is bogus if the file
 * is read-only.  Check to see if the file still exists to determine if
 * the delete failed.                   25 June 1991       ClarkC
 */

       if (OpenFile(szBakFile, &of, OF_EXIST) != -1)
	 {
	   MPError(hwnd,MB_OK|MB_ICONHAND,IDS_CANTBACKUP,(LPSTR)szBakFile);
           bError = ERROR_ALREADY_WARNED;
	 }
       else
           bError = _lrename(szFile, szBakFile);
    }

    if (!bError) {
       bError = _lrename(szTmpFile, szFile);
       if (bError) {
           if (!_lrename(szBakFile, szFile)) {
	            MPError(hwnd,MB_OK|MB_ICONHAND,IDS_CANTWRITE,(LPSTR)szFile);
               bError = ERROR_ALREADY_WARNED;
           }
       }
    }

    if (bError && (bError != ERROR_ALREADY_WARNED))
	    MPError(hwnd,MB_OK|MB_ICONHAND,IDS_CANTWRITE,(LPSTR)szFile);
    OpenFile(szTmpFile, &of, OF_DELETE);
    return;
}

/*
 *  SetSaveFrom
 *
 *  Format the "Save 'file' to" string... placed in a separate function
 *  to save stack space in SaveAsDlgProc()
 */

VOID NEAR PASCAL SetSaveFrom(HWND hwnd, PSTR psz)
{
    char szFmt[32];
    char szText[160];

    /* the text string in the .RC file contains the format string... */
    GetDlgItemText(hwnd,IDD_SAVEFROM,szFmt,sizeof(szFmt));

    /* NOTE: this (LPSTR) cast MUST be here... wsprintf() is a cdecl
     * (C calling conventions) function with varying args... there is
     * no way for the compiler to know that all strings must be LPSTR's
     * and do the conversion, so we have to be careful about wsprintf()'s.
     */
    wsprintf(szText,szFmt,(LPSTR)psz);

    /* set the text in the static control */
    SetDlgItemText(hwnd,IDD_SAVEFROM,szText);
}

/*
 *  SaveAsDlgProc
 *
 *  Dialog procedure for File/Save As.	Waits for a filename, and then
 *  calls SaveFile.  (or Cancel's)
 */
BOOL FAR PASCAL SaveAsDlgProc(HWND hwnd, WORD msg, WORD wParam, LONG lParam)
{
    char sz[64];
    char *pch;
    BOOL fExt;
    HWND hwndSave;

    switch (msg)
	{

    case WM_INITDIALOG:
	/* identify the window we're saving */

	hwndSave = LOWORD(lParam);

	SetProp(hwnd,PROP_FILENAME,hwndSave);

	GetWindowText(hwndSave,sz,sizeof(sz));

	/* set the save from string... */
	SetSaveFrom(hwnd,sz);

	/* generate a default filename (same as File/Save would use */
	AnsiUpper(sz);
#ifdef DBCS
	for (fExt=FALSE, pch=sz; *pch; pch=AnsiNext(pch))
	    if (*pch=='.')
		fExt=TRUE;
	    else if (*pch=='\\')
		fExt=FALSE;
#else
	for (fExt=FALSE, pch=sz; *pch; pch++)
	    if (*pch=='.')
		fExt=TRUE;
	    else if (*pch=='\\')
		fExt=FALSE;
#endif
	if (!fExt)
	    LoadString(hInst,IDS_ADDEXT,(LPSTR)pch,sz + sizeof(sz) - pch);

	/* set the default filename in the edit control */
	SetDlgItemText(hwnd,IDD_SAVETO,sz);

	/* select the whole thing... the user can just start typing */
	SendDlgItemMessage(hwnd,IDD_SAVETO,EM_SETSEL,0,MAKELONG(0,100));

	DlgDirList(hwnd,"*.*",IDD_DIRS,IDD_PATH,ATTR_DIRS);

	/* allow OK iff edit control nonempty */
	if (!*sz)
	    EnableWindow(GetDlgItem(hwnd,IDOK),FALSE);
	break;

    case WM_COMMAND:
	switch (wParam)
	    {
	case IDCANCEL:		/* cancel aborts operation */
	    EndDialog(hwnd,1);
	    break;

	/*
	 *  when OK is pressed, just change the title of the MDI child.
	 *  The code that created this dialog will then do a file save,
	 *  which uses the title text for the filename
	 */
	case IDOK:
	    hwndSave = GetProp(hwnd,PROP_FILENAME);
	    GetDlgItemText(hwnd,IDD_SAVETO,sz,sizeof(sz));
	    AnsiUpper((LPSTR)sz);
	    SetWindowText(hwndSave,sz);
	    EndDialog(hwnd,0);
	    break;

	/* if the edit control changes, check to see if its empty.
	 * enable OK if it contains something
	 */
	case IDD_SAVETO:
	    if (HIWORD(lParam)!=EN_CHANGE)
		return FALSE;
	    EnableWindow(GetDlgItem(hwnd,IDOK),
		(WORD)SendDlgItemMessage(hwnd,IDD_SAVETO,WM_GETTEXTLENGTH,0,0L));
	    break;

	case IDD_DIRS:
	    if (HIWORD(lParam)==LBN_DBLCLK)
		{
		char szT[64];

		DlgDirSelect(hwnd,szT,IDD_DIRS);
		lstrcat(szT,"*.*");
		DlgDirList(hwnd,szT,IDD_DIRS,IDD_PATH,ATTR_DIRS);
		break;
		}
	    return FALSE;

	default:
	    return FALSE;
	    }

    default:
	return FALSE;
	}

    return TRUE;
}

/*
 *  ChangeFile
 *
 *  Creates the Save As dialog.  Return TRUE if the user pressed OK or FALSE
 *  if he pressed Cancel or something went wrong.  The caller will do a
 *  SaveFile() if this function returns TRUE.
 */
BOOL FAR PASCAL ChangeFile(HWND hwnd)
{
    FARPROC lpfn;
    int i;

    lpfn=MakeProcInstance(SaveAsDlgProc,hInst);
    i=DialogBoxParam(hInst,IDD_SAVEAS,hwnd,lpfn,MAKELONG(hwnd,0));
    FreeProcInstance(lpfn);
    if (!i)
	SetWindowWord(hwnd,GWW_UNTITLED,0);
    return !i;
}
