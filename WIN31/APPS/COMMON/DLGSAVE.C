#include "windows.h"
#define LSTRING
#include "winexp.h"
#include "common.h"
#define ATTRDIRLIST     0xC010          /* dirs and drives only */

/* ** Initialize a save as dialog box
	  Put the current directory string in idPath field
	  Initialize the edit box with the proposed filename to save.
	  The proposed filename is null if pof == 0
	  Otherwise, if current directory == path in *pof, proposed file
	  name is filename part of *pof.  Otherwise, proposed filename
	  is fully qualified. On input, *pof must have been initialized
	  by open file for the file to be saved.
	  ALSO, IT IS ASSUMED that saveas dialog box has an "Ok" button
	  with id = IDOK. */

VOID    PASCAL far DlgInitSaveAs(hDlg, idEdit, idDir, idPath, pof)
    HWND    hDlg;   /* Handle to save as dialog box. */
    int     idEdit; /* id of edit field in box. */
    int     idDir;  /* ID of listbox.           */
    int     idPath; /* id of path field in box. */
    OFSTRUCT *pof;  /* pointer to reopen buffer used by open file.  */
    {
    char    rgch[80];
    char    rgchAnsi[80];
    register char    *pchFileName;
    register char    *pchCmp;
    char    *pchTest;
    int      cchCurDir;

    /* Initialize Path field with current directory */
    DlgDirList(hDlg, (LPSTR)"", idDir, idPath, ATTRDIRLIST);

    /* Initialize EditField */
    if (pof)
        {
	/* rgch gets current directory string, terminated with "\\\0" */
	cchCurDir = GetDlgItemText(hDlg, idPath, (LPSTR)rgch, 128);
        if (rgch[cchCurDir-1] != '\\')
	    rgch[cchCurDir] = '\\';

	rgch[++cchCurDir] = 0;

        /* must have current file in ansi char set. 28-Oct-1987. */
        OemToAnsi((LPSTR)pof->szPathName, (LPSTR)rgchAnsi);

	/* Now see if path in reopen buffer matches current directory. */
        for (pchFileName = rgchAnsi,
             pchTest = PFileInPath(rgchAnsi),
	     pchCmp = rgch;
	     pchFileName < pchTest;
             pchFileName = AnsiNext(pchFileName), pchCmp = AnsiNext(pchCmp))
            {
	    if (*pchFileName != *pchCmp)
		break;
            }

	/* If paths don't match, reset pchFileName to point to fully qualified
	   path. (Otherwise, pchFileName already points to filename. */
	if (pchFileName != pchTest || *pchCmp)
            pchFileName = rgchAnsi;

        /* Show only the filename and highlight it. */
        SetDlgItemText(hDlg, idEdit, (LPSTR)pchTest);
/*        SendDlgItemMessage(hDlg, idEdit, EM_SETSEL, 0, MAKELONG(20,0));*/

    /* pof == 0 => edit field empty, so disable ok button. */
        }
    else
	EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);

    }



/* ** Given filename which may or maynot include path, return pointer to
      filename (not including path part.) */
char * PASCAL far PFileInPath(sz)
    register char *sz;
    {
    register char *pch;

    /* Strip path/drive specification from name if there is one */
    pch = (char *)AnsiPrev((LPSTR)sz, (LPSTR)(sz + lstrlen((LPSTR)sz)));
    while (pch > sz)
        {
	pch = (char *)AnsiPrev((LPSTR)sz, (LPSTR)pch);
        if (*pch == '\\' || *pch == ':')
            {
	    pch = (char *)AnsiNext((LPSTR)pch);
	    break;
            }
        }
    return(pch);
    }
