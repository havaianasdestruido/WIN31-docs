/*
 *	fileport.c
 *
 *	This stuff is called by GDI when the user prints to the so-called
 *	"FILE:" port.  It puts up a dialog box prompting the user to enter
 *	a file name.
 */

#include "user.h"
#include "spool.h"
#include "strtable.h"

#define CCHFILENAME 64

#define FILEPORT 10		/* identifier of dialog in resources */
#define IDFILENAME 10		/* edit control file name */

static OFSTRUCT FAR *pofstruct;

/* use same disabling stuff as messagebox
 */
extern void FAR PASCAL StartTaskModalDialog(HWND);
extern void FAR PASCAL EndTaskModalDialog(HWND);

BOOL CALLBACK FilePortDlgProc(HWND, WORD, WPARAM, LPARAM);

/*
 *	GetFilePortName
 *
 *	The function exported to the user
 *	GDI passes an OFSTRUCT it can reopen when printing.
 *	The function returns a negative number for an error (SP_?) or
 *	1 if successful.
 */

short CALLBACK GetFilePortName( OFSTRUCT FAR *pof )
{
    register int i;

    /* only allow one instance of the file port dialog box */
    if (pofstruct)
	return SP_ERROR;
    else
      {
	pofstruct=pof;
	i = DialogBox(hInstanceWin,MAKEINTRESOURCE(FILEPORT),hwndActive,
		FilePortDlgProc);
	pofstruct=NULL;
	return i;
      }
}

/*
 *	FilePortMessage
 *
 *	Used to messagebox
 */
short FilePortMessage(HWND hwnd, short iMsg, short fOptions)
{
    char sz[160];
    char szTitle[30];

    LoadString(hInstanceWin,iMsg,sz,sizeof(sz));
    LoadString(hInstanceWin,STR_FILEPORT,szTitle,sizeof(szTitle));
    return MessageBox(hwnd,sz,szTitle,fOptions);
}


/*
 *	FilePortDlgProc
 *
 *	This is the dialog function for the file port dialog box.
 *	The dlgbox contains an edit control for the filename and the
 *	OK and CANCEL buttons.  The file entered is checked for validity,
 *	existance (to make sure the user wants to overwrite the file) and
 *	if so, whether the file is writable.
 */
BOOL CALLBACK FilePortDlgProc(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
    char sz[CCHFILENAME];
    HFILE fh;
    HWND hwndT;
    switch (message)
      {
    case WM_INITDIALOG:
	StartTaskModalDialog(hwnd);
        /* Save space for terminating 0. 
	 */
	SendDlgItemMessage(hwnd, IDFILENAME, EM_LIMITTEXT, (WPARAM)(CCHFILENAME-1), 0L);
	EnableWindow(GetDlgItem(hwnd,IDOK),FALSE);
	break;

    case WM_COMMAND:
	switch ((WORD)wParam)
	  {
	case IDCANCEL:
	    EndTaskModalDialog(hwnd);
	    EndDialog(hwnd,SP_USERABORT);
	    break;

	case IDOK:
	    GetDlgItemText(hwnd,IDFILENAME,(LPSTR)sz,CCHFILENAME);
	    fh=OpenFile(sz,pofstruct,OF_WRITE | OF_SHARE_EXCLUSIVE);
	    if ((int)fh>=0)
	      {
                _lclose(fh);
		if (FilePortMessage(hwnd,STR_OVERWRITE,
			MB_YESNO|MB_ICONASTERISK) != IDYES)
		    break;
	      }
	    fh=OpenFile(sz,pofstruct,OF_WRITE|OF_CREATE);
	    if ((int)fh<0)
	      {
		FilePortMessage(hwnd,STR_CANTOPEN,MB_OK|MB_ICONEXCLAMATION);
		break;
	      }
	    else
		_lclose(fh);
	    EndTaskModalDialog(hwnd);
	    EndDialog(hwnd,1);
	    break;

	case IDFILENAME:
	    if (HIWORD(lParam) == EN_CHANGE && (hwndT = GetDlgItem(hwnd,IDOK)))
		EnableWindow(hwndT, (BOOL)(DWORD)SendDlgItemMessage(
			hwnd, IDFILENAME, WM_GETTEXTLENGTH, 0, 0L));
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
