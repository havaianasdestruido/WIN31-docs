#include <windows.h>
#include <string.h>
#include "..\win\wbnsinf.h"

#define SN_ALL
#include "setupnet.h"

/* Module-wide globals */
HANDLE	gmhInst;

/* Standard DLL Startup Code */
int FAR PASCAL LibMain(	HANDLE	hInstance,
						WORD	wDataSeg,
						WORD	cbHeapSize,
						LPSTR	lpszCmdLine)
{
	gmhInst = hInstance;

	if (cbHeapSize)
		UnlockData(0);

	return(1);
}

WORD FAR PASCAL ENTRY(FPNETSETUPINFO lpNSI)
{
		WORD	wRetCode = 0;
		BYTE	szCompName[COMPNAMELEN];
		BYTE	szDomainName[DOMAINNAMELEN];
		BYTE	szComment[SRVCOMMENTLEN];
		//Other Variables Needed, but not yet decided on..
		//		oldNOStype
		//		oldNOSver
		//		NICtype
		//		NICconfig
		/* The following variables are for flexability */
		WORD	wInstall = (SN_ADD_REDIR | SN_NO_ADD_TRANSPORT | SN_ADD_SERVER);
		WORD	wTxType = SN_TXTYPE_NONE;
		/* For Speed, keep backslash terminated ASCIIZ strings for the
		 * SourceRoot, WinRoot and SysRoot. */
		BYTE	szSourceRoot[MAXPATHLEN];
		BYTE	szWinRoot[MAXPATHLEN];
		BYTE	szSysRoot[MAXPATHLEN];

		/* Copy/Modify variables passed in from WINSETUP as necessary. */

		/* BUGBUG: Handle Source Root */
		_fstrcpy(szSourceRoot, lpNSI->lpszSource);
		_fstrcat(szSourceRoot, "\\");

		/* BUGBUG: Setup Win Root */
		_fstrcpy(szWinRoot, lpNSI->lpszDest);
		_fstrcat(szWinRoot, "\\");

		/* BUGBUG: Setup Sys Source Root */
		_fstrcpy(szSysRoot, szWinRoot);
		_fstrcat(szSysRoot, "SYSTEM\\");


		/* Based on the current NOS type, and NOS version number,
		 * throw up warnings if appropriate.
		 */

		/* BUGBUG: Do it! */

		/* If we are going to install (ie user did not say "Keep my
		 * old incompatible or replaceable net") then call out to the
		 * NETDTECT.DLL to find out about the NOS/NIC Config.
		 */

		/* BUGBUG: Do it! */

		/* OK, got the info,  Put up the NIC/Other-Net Dialog to
		 * confirm the info.
		 */

		/* BUGBUG: Do it! */

		/* User confirmed the info, and gave us the go-ahead to
		 * install WinBall (ie NIC != NULL).  Put up the NOS
		 * (WinBall) Dialog.
		 */

		if (!wRetCode)
		{
			wRetCode = fnWinballParmDlg(szCompName, szDomainName, szComment,
										lpNSI->hWnd, gmhInst);
		}

		/* Got the user's Machine Name, Comment, and Domain.
		 * Write them out to the appropriate spots.
		 */

		if (!wRetCode)
		{
			wRetCode = fnWinballWriteParms( szCompName, szDomainName, szComment,
											szSysRoot);
		}

		/* OK Do the file Mods as necessary (AUTOEXEC.BAT,
		 * CONFIG.SYS, SYSTEM.INI, WINFILE.INI, PROTOCOL.INI, etc)
		 *
		 * This includes removing the old net is appropriate.
		 */

		if (!wRetCode)
		{
			wRetCode = fnWinballFileMods(wInstall, szWinRoot, szSysRoot);
		}

		/* Fix up WINSETUP buffer data (ptrs, dirty bits) as
		 * appropriate.
		 */
		/* BUGBUG: Do it. */

		/* Copy the appropriate files */
		if (!wRetCode)
		{
			wRetCode = fnWinballFileCopy(	wInstall, wTxType, szSourceRoot, 
											szSysRoot);
		}

		/* If there was an error generated somewhere.....display it. */
		if (wRetCode)
		{
			fnErrorMsg(lpNSI->hWnd, wRetCode);
		}

		return(wRetCode);
}
