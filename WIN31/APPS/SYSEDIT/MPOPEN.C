/*
 *  mpopen.c
 *
 *  File Open dialog box
 *
 */

#include "sysedit.h"

char szPropertyName[]="FILENAME";

int FAR PASCAL DialogBoxParam(HANDLE,LPSTR,HWND,FARPROC,LONG);

/*
 *  IsWild()
 *
 *  returns TRUE iff the string (NEAR pointer, by the way) contains
 *  a DOS wildcard character
 */

BOOL NEAR PASCAL IsWild(register PSTR psz)
{
#ifdef DBCS
    for( ; *psz ; psz = AnsiNext(psz) )
        if( *psz == '*' || *psz == '?' )
            return TRUE;
    return 0;
#else
    for(;;)
	switch(*psz++)
	    {
	case '*':
	case '?':
	    return TRUE;

	case 0:
	    return FALSE;

	default:
	    continue;
	    }
#endif
}

/*
 *  SelectFile
 *
 *  Reads the string in the edit control of the file open dialog and
 *  either fills in the list boxes or ends the dialog if the edit control
 *  does not contain a wild card
 */

VOID NEAR PASCAL SelectFile(register HWND hwnd)
{
    register PSTR pch;
    PSTR pch2;
    int cch;

    pch=(PSTR)GetProp(hwnd,PROP_FILENAME);

    /* get the filename */
    GetDlgItemText(hwnd,IDD_FILENAME,pch,64);

    if (IsWild(pch))
	{
	/* select the directory and get the list of dirs
	 */
	DlgDirList(hwnd,(LPSTR)pch,IDD_DIRS,IDD_PATH,ATTR_DIRS);

	/* find the filename only part of the path in the edit control
	 */
#ifdef DBCS
	for(pch2=pch; *pch; pch=AnsiNext(pch))
	    if (*pch=='\\' || *pch==':')
		pch2=pch+1;
#else
	for(pch2=pch; *pch; pch++)
	    if (*pch=='\\' || *pch==':')
		pch2=pch+1;
#endif

	/* find the files in this directory
	 */
	DlgDirList(hwnd,(LPSTR)pch2,IDD_FILES,IDD_PATH,ATTR_FILES);

	/* set the edit control to the name part
	 */
	SetDlgItemText(hwnd,IDD_FILENAME,pch2);
	}
    else
	{
	/* the filename in the property is not wild.  Load it.
	 */
	RemoveProp(hwnd,PROP_FILENAME);
	EndDialog(hwnd,0);
	}

}

/*
 *  FileOpenDlgProc
 *
 */

BOOL FAR PASCAL FileOpenDlgProc(
    register HWND hwnd,
    WORD message,
    register WORD wParam,
    LONG lParam)
{
    PSTR pch;

    switch (message)
	{
    case WM_INITDIALOG:
	SetDlgItemText(hwnd,IDD_FILENAME,(LPSTR)"*.TXT");
	SetProp(hwnd,PROP_FILENAME,LOWORD(lParam));
	SendDlgItemMessage(hwnd,IDD_FILENAME,EM_LIMITTEXT,64,0L);
	SelectFile(hwnd);
	break;

    case WM_COMMAND:
	switch (wParam)
	    {
	case IDOK:
	    SelectFile(hwnd);
	    break;

	case IDCANCEL:
	    pch = (PSTR)GetProp(hwnd,PROP_FILENAME);
	    *pch = 0;
	    EndDialog(hwnd,0);
	    break;

	case IDD_FILENAME:
	    EnableWindow(GetDlgItem(hwnd,IDOK),
		GetWindowTextLength((HWND)LOWORD(lParam)));
	    break;

	case IDD_FILES:
	    if (HIWORD(lParam)==LBN_SELCHANGE)
		{
		pch = (PSTR)GetProp(hwnd,PROP_FILENAME);
		DlgDirSelect(hwnd,(LPSTR)pch,IDD_FILES);
		SetDlgItemText(hwnd, IDD_FILENAME, (LPSTR)pch);
		}
	    else if (HIWORD(lParam)==LBN_DBLCLK)
		SelectFile(hwnd);
	    break;

	case IDD_DIRS:
	    if (HIWORD(lParam)==LBN_SELCHANGE)
		{
		PSTR pch2,pchT,pchS;

		pchS = pch = (PSTR)GetProp(hwnd,PROP_FILENAME);

		/* get the new drive/dir */
		DlgDirSelect(hwnd, pch, IDD_DIRS);
		pch2=pch + lstrlen(pch);

		/* append the contents of the edit control */
		GetDlgItemText(hwnd,IDD_FILENAME,(LPSTR)pch2,64);

		/* remove any old path information in the string
		 */
#ifdef DBCS
		for (pchT=pch=pch2; *pch; pch=AnsiNext(pch))
                    if (IsDBCSLeadByte(*pch)){
                        *pchT++ = *pch;
                        *pchT++ = *(pch+1);
                    } else
		        if (*pch=='\\' || *pch==':')
			    pchT=pch2;
		        else
			    *pchT++=*pch;
		*pchT=0;
#else
		for (pchT=pch=pch2; *pch; pch++)
		    if (*pch=='\\' || *pch==':')
			pchT=pch2;
		    else
			*pchT++=*pch;
		*pchT=0;
#endif

		/* set the edit control */
		SetDlgItemText(hwnd,IDD_FILENAME,(LPSTR)pchS);
		}
	    else if (HIWORD(lParam)==LBN_DBLCLK)
		SelectFile(hwnd);
	    break;

	default:
	    return FALSE;
	    }
	break;

    default:
	return FALSE;
	}
    return TRUE;

}

/*
 *  GetFileName
 *
 *  Gets a filename from the user
 */

VOID NEAR PASCAL GetFileName(PSTR pstr)
{
    FARPROC lpfn;

    lpfn = MakeProcInstance(FileOpenDlgProc,hInst);
    DialogBoxParam(hInst,IDD_FILEOPEN,hwndFrame,lpfn,MAKELONG(pstr,0));
    FreeProcInstance(lpfn);
}
