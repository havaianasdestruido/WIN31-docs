#include <windows.h>

#define SN_ALL
#include "setupnet.h"

/* Globals within this module.  Used so that the dialog procedure has
 * access to the strings.
 */

LPSTR	gmlpszCompName;
LPSTR	gmlpszDomainName;
LPSTR	gmlpszComment;

/* Local Prototypes */
extern WORD FAR PASCAL	fnWbCfgProc(HWND, WORD, WORD, LONG);

WORD FAR PASCAL fnWinballParmDlg(LPSTR lpszCompName, LPSTR lpszDomainName, 
								 LPSTR lpszComment, HWND hWnd, HANDLE hInst)
{
	/* Note.  I am assuming that the parms passed in are of length
	 * COMPNAMELNE, DOMAINNAMELEN, COMMENTLEN as defined in SNDEFS.H
	 */

	WORD	wRetCode = 0;
	FARPROC	lpDlgProc;

	/* Copy the passed in parameters to the module globals */
	gmlpszCompName   = lpszCompName;
	gmlpszDomainName = lpszDomainName;
	gmlpszComment    = lpszComment;

	/* Make an instance of the Dialog Procedure */
	lpDlgProc = MakeProcInstance(fnWbCfgProc, hInst);

	if (!lpDlgProc)
		return(SNERR_WC_MAKEPROCERR);

	wRetCode = DialogBox(hInst, "WBCFG", hWnd, lpDlgProc);

	FreeProcInstance(lpDlgProc);

	return(wRetCode);
}

WORD FAR PASCAL	fnWbCfgProc(HWND hDlg, WORD wMessage, WORD wParam, LONG lParam)
{
	switch(wMessage)
	{
		case	WM_INITDIALOG:
			/* BUGBUG: Initialize the values of the the text fields */
			/* Set Focus on Computer Name */
			SetFocus(GetDlgItem(hDlg, IDWC_COMPNAME));

			return(TRUE);
			break;

		case	WM_COMMAND:
			switch (wParam)
			{
				case IDWC_OK:
					/* Validate Data.  Re-do if bad, leave if OK. */
					/* BUGBUG: Assuming for now that data is valid */

					/* copy the data to the appropriate places */
					/* BUGBUG assumes that buffer pointers passed in
					 * are of the appropriate size. */
					GetDlgItemText(hDlg, IDWC_COMPNAME, gmlpszCompName, 
									COMPNAMELEN);
					GetDlgItemText(hDlg, IDWC_COMMENT, gmlpszComment,
									SRVCOMMENTLEN);
					GetDlgItemText(hDlg, IDWC_WORKGROUP, gmlpszDomainName,
									DOMAINNAMELEN);


					EndDialog(hDlg, SNERR_SUCCESS);
					return(TRUE);

					break;

				case IDWC_EXIT:
					/* User wants to abort the install */

					EndDialog(hDlg, SNERR_USERQUIT);
					return(TRUE);

					break;

				default:
					return(FALSE);
					break;
			}
			break;

		default:
			return(FALSE);
			break;
	}
}

WORD FAR PASCAL fnWinballWriteParms(LPSTR lpszComp, LPSTR lpszDomain, 
									LPSTR lpszComment, LPSTR lpszSysRoot)
{
	WORD	wRetCode = 0;
	BYTE	szSysIni[MAXPATHLEN];

	/* Create the SYSTEM.INI Full File Name */
	wsprintf(szSysIni, ROOT_FILE_FMT, lpszSysRoot, (LPSTR)SYS_INI);

	/* Write the WinBall Configuration out to the appropriate spots. */

	/* Computer Name goes in SYSTEM.INI [vredir] */
	WritePrivateProfileString(VREDIR_SECT, COMPNAME_TAG, lpszComp, szSysIni);

	/* Computer Name goes in SYSTEM.INI [fileserver] */
	WritePrivateProfileString(VSERVER_SECT, NAME_TAG, lpszComp, szSysIni);

	/* Domain Name goes in SYSTEM.INI [vredir] */
	WritePrivateProfileString(VREDIR_SECT, DOMAINNAME_TAG, lpszDomain,szSysIni);

	/* Comment goes in SYSTEM.INI [vredir] */
	/* BUGBUG: Skip this for now, since it is currently unused. */

	return(wRetCode);
}
