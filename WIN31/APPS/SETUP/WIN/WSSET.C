/*----------------------------------------------------------------------------*\
|   wsset.c - Dialog for viewing/changing the settings                         |
|                                                                              |
|   History:                                                                   |
|	01/01/88 toddla     Created					       |
|                                                                              |
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
|                                                                              |
|   i n c l u d e   f i l e s                                                  |
|                                                                              |
\*----------------------------------------------------------------------------*/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "logpro.h"
#include "pro.h"
#include "oeminf.h"

// Local function prototypes.

PINF PRIVATE suGetKeyboardType(PSTR szDesc, WORD id, PSTR szSystemKey, PSTR szSection);
void PRIVATE CleanUpList(HWND hCB);
void PRIVATE CleanUpDriverLists(HANDLE hDlg);
BOOL PRIVATE DisplayFont(PINF pinf);
BOOL PRIVATE ChangeFont(PSTR szInfSect, PSTR szSysSect, PSTR szSysKey, LPLOG_ENTRY *lplog);
void PRIVATE AddOEMChoice(HWND hCB, int nOtherID);
BOOL PRIVATE TweakKeyboardSettings(PINF pinf, LPLOG_ENTRY *lplog);
BOOL PRIVATE TweakMouseSettings(PINF pinf, LPLOG_ENTRY *lplog);
BOOL PRIVATE TweakDisplaySettings(PINF pinf, LPLOG_ENTRY *plplog);
BOOL PUBLIC  TweakNetworkSettings(PINF pinf, PINF pinf2, LPLOG_ENTRY *plplog, BOOL*pfChanged);
int  PRIVATE wsAddAndSelect(HANDLE hDlg, int ID, PSTR szBuf);
BOOL wsDoesFileExist(PSTR szFile);
BOOL PRIVATE wsInstallDrivers(HWND hDlg, WORD wDrvID);
void PRIVATE wsBuildWinCom(LHANDLE glhMaintFileList);
BOOL PRIVATE SetDriverInfFile(HWND hCB);
void PRIVATE wsGetLogoFiles(PINF pinf);
void PRIVATE wsSplitLeftRight(PSTR szOld, PSTR *pszLHS, PSTR *pszRHS);
void PRIVATE wsDoOptionalStuff(PINF pinf, LPLOG_ENTRY *plplog);

char szCaption[MAX_CAPTION] = "Windows Setup";
char szDisplay[]            = "display.drv";
static char szFLDisplay[]   = "display.org";
static char szFLShell[]     = "shellscr.drv";
char szMouse[]              = "mouse.drv";
char szNetwork[]            = "network.drv";
char szKeytype[]            = "keyboard.typ";
char szSystemIni[]          = "system.ini";
char szK[]		             = "%dK";
char szMOUSE_SECT[]	       = MOUSE_SECT;
char szKEYTYPE_SECT[]	    = "keyboard.types";
char szNETWORK_SECT[]	    = NETWORK_SECT;

// Global gwFlag is and'ed with the GLF_CHECK_EXISTANCE flag if existing
// drivers and files are to be replaced in maintain mode. gwFlag is or'ed
// with GLF_CHECK_EXISTANCEFALSE if drivers are not to be replaced.
// It's set in the GetDriver function and checked in the InstallFileList()
// function.

WORD gwFlag = 0;

#define ISDIGIT(c)  ((c) >= '0' && (c) <= '9')

int PUBLIC atoi(PSTR sz)
{
    int n = 0;

    while (ISDIGIT(*sz))
    {
	n *= 10;
	n += *sz - '0';
	sz++;
    }
    return n;
}

BOOL PRIVATE IsUSA()
{
	char buf[MAXSTR];

	GetPrivateProfileString("data", "defkeydll", szNull, buf, sizeof(buf), "setup.inf");

	return lstrcmpi(buf, "usadll") == 0;
}


PSTR PUBLIC GetDriverName(PSTR szDriver, PSTR szBuf)
{
   char szBoot[MAXSTR];
   char szDescription[MAXSTR];

   wsLoadSz(IDS_BOOT, szBoot, sizeof(szBoot));
   wsLoadSz(IDS_PARSLEY, szDescription, sizeof(szDescription));

   if (! GetPrivateProfileString(szDescription, szDriver, szNull, szBuf, MAXSTR, szSystemIni))
      GetPrivateProfileString(szBoot, szDriver, szDriver, szBuf, MAXSTR, szSystemIni);

   return(szBuf);
}

WORD PUBLIC SearchCBForString(HWND hCB, LPSTR lpszLookForThis)
{
   WORD wIndex, wMatchLength;

   // Look for the first prefix match.  If the strings don't match exactly,
   // the target is not in the combo box.

   wIndex = (WORD)SendMessage(hCB, CB_FINDSTRING, -1, (LONG)lpszLookForThis);

   if (wIndex != CB_ERR)
   {
      // Do the strings match exactly?
      wMatchLength = (WORD)SendMessage(hCB, CB_GETLBTEXTLEN, wIndex, 0);

      // If the strings the same length, they must match exactly.
      if (lstrlen(lpszLookForThis) == (int)wMatchLength)
         return(wIndex);
   }

   return(CB_ERR);
}

void PUBLIC GetDriverNames(HWND hCB, PSTR szSection, int field, HANDLE hInfFileName)
{
   PINF pinf;
   char buf[MAX_DESC_LEN];
   LONG lIndex;

   for (pinf = infFindSection(NULL, szSection); pinf; pinf = infNextLine(pinf))
   {
      if (infParseField(pinf, field, buf,sizeof(buf)))
      {
         // Only add the new string if it has not already been added.
         if (SearchCBForString(hCB, (LPSTR)buf) == CB_ERR)
         {
            // Add the new string and keep track of its index.
            lIndex = SendMessage(hCB, CB_ADDSTRING, 0, (LONG)(LPSTR)buf);

            // Was the string added ok?
            if (lIndex != CB_ERR && lIndex != CB_ERRSPACE)
            {
               // Store the handle to the associated .inf file name.
               SendMessage(hCB, CB_SETITEMDATA, (WORD)lIndex, (DWORD)hInfFileName);
            
               // Lock the .inf file name handle once for each driver from that
               // .inf file.
               if (hInfFileName != NULL)
                  LocalLock(hInfFileName);
            }
         }
      }
   }
}

void PUBLIC AddNetDriverName(HWND hCB, HANDLE hInfFileName, LPSTR lpszDesc, PINF pinf)
{
  LONG lIndex;

  // Only add the new string if it has not already been added.
  if (SearchCBForString(hCB, lpszDesc) != CB_ERR)
      return;

  // Add the new string and keep track of its index.
  lIndex = SendMessage(hCB, CB_ADDSTRING, 0, (LONG)lpszDesc);

  // Was the string added ok?
  if (lIndex == CB_ERR || lIndex == CB_ERRSPACE)
      return;

  // Store the handle to the associated .inf file name.
  SendMessage(hCB, CB_SETITEMDATA, (WORD)lIndex,
	      MAKELONG(hInfFileName,LOWORD(pinf)));

  // Lock the .inf file name handle once for each driver from that
  // .inf file.
  if (hInfFileName != NULL)
     LocalLock(hInfFileName);
}

void PUBLIC GetNetDriverNames(HWND hCB, HANDLE hInfFileName)
{
    PINF pinf;
    PINF pinf2;
    char szNetwork[MAXSTR];
    char szVersion[MAXSTR];
    char szDesc[MAXSTR];
    char szNetSect[MAXSTR];

    for (pinf = infFindSection(NULL, "network");
	 pinf;
	 pinf = infNextLine(pinf))
      {
	if (!infParseField(pinf,2,szNetwork,sizeof(szNetwork)))
	    continue;

	infParseField(pinf,0,szNetSect,sizeof(szNetSect));
	lstrcat(szNetSect,".versions");
	pinf2 = infFindSection(NULL, szNetSect);
	if (!pinf2)
	  {
	    AddNetDriverName(hCB,hInfFileName,szNetwork,NULL);
	    continue;
	  }

	for (; pinf2;
	    pinf2 = infNextLine(pinf2))
	  {
	    if (!infParseField(pinf2,1,szVersion,sizeof(szVersion)))
		continue;
	    lstrcpy(szDesc,szNetwork);
	    lstrcat(szDesc," (");
	    lstrcat(szDesc,szVersion);
	    lstrcat(szDesc,")");
	    AddNetDriverName(hCB,hInfFileName,szDesc,pinf2);
	  }
      }
}

void PUBLIC GetDisplayDriverNames(HWND hCB, PSTR szSection, HANDLE hInfFileName)
{
   PINF pinf;
   char buf[MAX_DESC_LEN];
   LONG lIndex;

   for (pinf = infFindSection(NULL, szSection); pinf; pinf = infNextLine(pinf))
   {
      // If this is 386, don't allow displays that don't have a VDD.
      infParseField(pinf, 6, buf,sizeof(buf));

      if (bIs386 && *buf == NULL)
         continue;

      if (infParseField(pinf, 2, buf,sizeof(buf)))
      {
         // Only add the new string if it has not already been added.
         if (SearchCBForString(hCB, (LPSTR)buf) == CB_ERR)
         {
            // Add the new string and keep track of its index.
            lIndex = SendMessage(hCB, CB_ADDSTRING, 0, (LONG)(LPSTR)buf);

            // Was the string added ok?
            if (lIndex != CB_ERR && lIndex != CB_ERRSPACE)
            {
               // Store the handle to the associated .inf file name.
               SendMessage(hCB, CB_SETITEMDATA, (WORD)lIndex, (DWORD)hInfFileName);
            
               // Lock the .inf file name handle once for each driver from that
               // .inf file.
               if (hInfFileName != NULL)
                  LocalLock(hInfFileName);
            }
         }
      }
   }
}

void PRIVATE AddOEMChoice(HWND hCB, int nOtherID)
{
   char buf[MAXSTR];
   char szOutBuf[MAXSTR];
   LONG lIndex;

   // Add the OEM choice string to the listbox.

   wsLoadSz(IDS_OTHER_DISK, buf, sizeof(buf));
   wsprintf(szOutBuf, buf, (LPSTR)wsLoadSz(nOtherID, NULL, 0));

   // Add the new string and keep track of its index.
   lIndex = SendMessage(hCB, CB_INSERTSTRING, -1, (LONG)(LPSTR)szOutBuf);

   // Was the string added ok?
   if (lIndex != CB_ERR && lIndex != CB_ERRSPACE)
      // Store NULL as the associated .inf file name handle.
      SendMessage(hCB, CB_SETITEMDATA, (WORD)lIndex, NULL);
}

/* PINF PUBLIC GetDriver(PSTR szDrvDesc, WORD id, PSTR szSection, PSTR szSystemKey, BOOL *fChanged, LPLOG_ENTRY *plplog, WORD wSzID);
 * 
 * Function will copy the driver that is identified by description string
 * given as szDrvDesc. The driver will be copied to the system subdirectory.
 * We will also change system.ini to reflect the driver changes.
 *
 * ENTRY:
 *	     szSrvDesc   - dialog to where control with text lives
 *	     id          - ID of the control with the text to use to search
 *	     szSection   - section in the inf file to search for
 *	     szSystemKey - key name in parsely section for the description
 *      fChanged    - Pointer to BOOL that will be set to true if system.ini
 *                    will need to be changed (plplog contains info.)
 *      plplog      - Pointer to Log linked list data structure. This is
 *                    where needed changes to system.ini are stored.
 *      wSzID       - String ID for use in the conflict dialog box if
 *                    necessary.
 *
 * EXIT:
 *	Returns pointer to an the inf section of the new driver on success.
 *	Returns NULL if the driver didn't change.
 *
 */
PINF PUBLIC GetDriver(szDrvDesc, id, szSection, szSystemKey, fChanged, plplog, wSzID)
PSTR        szDrvDesc;
WORD        id;
PSTR        szSection;
PSTR        szSystemKey;
BOOL        *fChanged;
LPLOG_ENTRY *plplog;
WORD        wSzID;
{
   PINF    pinf;
   char    szCurrent[MAXSTR];
   char    szDescription[MAXSTR];
   char    szBuf[MAXSTR];

   DPRINTF(("GetDriver() %s %s\n", szSection, szSystemKey))
   GetPrivateProfileString(wsLoadSz(IDS_PARSLEY, NULL, 0), szSystemKey, szNull, szCurrent, sizeof(szCurrent), szSystemIni);

   if (!lstrcmpi(szDrvDesc, szCurrent)) // Choosen driver is same as current.
      return NULL;

   for (pinf = infFindSection(NULL, szSection); pinf; pinf = infNextLine(pinf)) {
      infParseField(pinf, 2, szDescription,sizeof(szDescription));

      /* match on the description, and not the current */

      DPRINTF(("%s %s %s\n", szDrvDesc, szDescription, szCurrent))
      if (!lstrcmpi(szDrvDesc, szDescription)) {   // is this the line
         infParseField(pinf, 1, szCurrent,sizeof(szCurrent));
         if ( wsDoesFileExist(szCurrent) ) {
            switch(fDialogWithlParam(DLG_CONFLICT,GetFocus(),wsConflictDlg,
                                 (LONG)(LPSTR)wsLoadSz(wSzID,szBuf,sizeof(szBuf)))) {
               case ID_YES:
                  gwFlag &= ~GLF_CHECK_EXISTANCE;  // Replace existing. (clear bit)
                  break;
               case ID_NO:
                  gwFlag |= GLF_CHECK_EXISTANCE;   // Retain existing. (set bit)
                  break;
               case ID_CANCEL:
                  pinf = NULL;
                  goto DONE;
            }
         }
         wsAddFileObject(szCurrent,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);

         /* update the parsley section for later use */

         *plplog = LogProfileWrite(*plplog, wsLoadSz(IDS_PARSLEY, NULL, 0), szSystemKey, szDescription, szSystemIni);

         /* change the [boot] section */

         *plplog = LogProfileWrite(*plplog, wsLoadSz(IDS_BOOT, NULL, 0), szSystemKey, FileName(szCurrent), szSystemIni);
         *fChanged = TRUE;
         break;	/* found and changed */
      }
   }
DONE:
   return pinf;
}

/* GetNetDriver
 */

PINF PUBLIC GetNetDriver(PINF pinf, PSTR pszDesc)
{
    char szFoo[MAXSTR];
    char szCurrent[MAXSTR];

    GetPrivateProfileString(wsLoadSz(IDS_PARSLEY, NULL, 0), szNetwork, szNull, szCurrent, sizeof(szCurrent), szSystemIni);

    if (!lstrcmpi(pszDesc,szCurrent))
	return NULL;

    if (pinf)
      {
	if (infParseField(pinf,1,szFoo,sizeof(szFoo)) &&
	    (lstrlen(szFoo) + 3 < lstrlen(pszDesc)) &&
	    (pszDesc[lstrlen(pszDesc) - 1] == ')') &&
	    (pszDesc[lstrlen(pszDesc) - lstrlen(szFoo) - 2] == '('))
	  {
	    pszDesc[lstrlen(pszDesc) - lstrlen(szFoo) - 3] = 0;
	  }
	/* else something is very wrong... */
      }

    for (pinf = infFindSection(NULL, "network");
	pinf;
	pinf = infNextLine(pinf))
      {
	infParseField(pinf,2,szFoo,sizeof(szFoo));
	if (!lstrcmpi(szFoo,pszDesc))
	  {
	    return pinf;
	  }
      }

    return NULL;
}

/* BOOL wsDoesFileExist(PSTR szFile);
 *
 * Function will determine if the filename pointer to by szFile exists
 * in the system subdirectory of the windows installation.
 *
 * ENTRY: szFile - Pointer to filename.
 *
 * EXIT: BOOL - TRUE == File exists, FALSE == FIle does not exist.
 *
 */
BOOL wsDoesFileExist(szFile)
PSTR szFile;
{
  char  buf[MAXSTR];

  ExpandFileName(szSystem, buf);
  catpath(buf, FileName(szFile));

  return FindAnyFile(buf);

}

/* BOOL EXPORT wsConflictDlg(HWND hDlg, unsigned uMsg, WORD wParam, LONG lParam);
 *
 * Dialog proc to handle UI for maintain mode driver installation conflict. A
 * conflict occurs when the driver files already exist in the windows system
 * directory. This dlg proc will query the user asking weather the existing
 * drivers are to be used or if new drivers should be copied.
 *
 * ENTRY: hDlg   - Handle to Dialog windows.
 *        uMsg   - Message for Dlg proc.
 *        wParam - Message dependent.
 *        lParam - Message dependent.
 *
 * EXIT: returns TRUE if message was processed, FALSE otherwise.
 *
 */
BOOL EXPORT wsConflictDlg(hDlg, uMsg, wParam, lParam)
HWND     hDlg;
unsigned uMsg;
WORD     wParam;
LONG     lParam;
{
   char szString[MAXSTR * 2];
   char szStr2[MAXSTR * 2];

   switch (uMsg)
   {
      case WM_INITDIALOG:
         wsDlgInit(hDlg);
         wsLoadSz(IDS_CONFLICT, szString, sizeof(szString));
         wsprintf(szStr2, szString, (LPSTR)lParam);
         SetDlgItemText(hDlg, ID_STATUS1, (LPSTR)szStr2);
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_YES:
            case ID_NO:
            case ID_CANCEL:
               EndDialog(hDlg, wParam);
               break;

            default:
               return(FALSE);
         }
         break;

      default:
         return(FALSE);
   }

   return(TRUE);
}


PINF PRIVATE suGetKeyboardType(PSTR szDesc, WORD id, PSTR szSystemKey, PSTR szSection)
{
    PINF    pinf;
    char    szDescription[MAXSTR];
    char    szCurrent[MAXSTR];

    GetPrivateProfileString(wsLoadSz(IDS_PARSLEY, NULL, 0), szSystemKey, szNull, szCurrent, sizeof(szCurrent), szSystemIni);

    for (pinf = infFindSection(NULL, szSection); pinf; pinf = infNextLine(pinf)) {

	infParseField(pinf, 1, szDescription,sizeof(szDescription));

	DPRINTF(("%s %s %s\n", szDesc, szDescription, szCurrent))

	if (!lstrcmpi(szDesc, szDescription)) {
	
		if (!lstrcmpi(szDesc, szCurrent))
			return NULL;
		else
			return pinf;	/* found and changed */
	}
    }

    return NULL;	/* not found! */
}

void PRIVATE CleanUpList(HWND hCB)
{
   WORD i, wNumEntries;
   HANDLE hInfFileName;

   // Get number of drivers in the combo box.
   wNumEntries = (WORD)SendMessage(hCB, CB_GETCOUNT, 0, 0);

   // Free the memory allocated for all .inf file names.
   for (i = 0; i < wNumEntries; i++)
   {
      // Get the .inf file name handle for each driver.
      hInfFileName = (HANDLE)SendMessage(hCB, CB_GETITEMDATA, i, 0);

      if (hInfFileName != NULL)
      {
         // Is it ok to free this .inf file name yet?
         if (! LocalUnlock(hInfFileName))
            LocalFree(hInfFileName);
      }
   }
}

void PRIVATE CleanUpDriverLists(HANDLE hDlg)
{
   // Clean up each of the four driver lists.

   CleanUpList(GetDlgItem(hDlg, ID_DISPLAY ));
   CleanUpList(GetDlgItem(hDlg, ID_MOUSE   ));
   CleanUpList(GetDlgItem(hDlg, ID_KEYBOARD));
   CleanUpList(GetDlgItem(hDlg, ID_NETWORK ));
}

/*----------------------------------------------------------------------------*\
|   wsChangeSettingsDlg( hDlg, uiMessage, wParam, lParam )                     |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if message has been processed, else FALSE                         |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL EXPORT wsChangeSettingsDlg( hDlg, uiMessage, wParam, lParam )
HWND     hDlg;
unsigned uiMessage;
WORD     wParam;
long     lParam;
{
   static WORD wDrvField = 0;
   static int  iCurSel[9];
   LONG   lOem;
   char   buf[MAXSTR];
   char   szOemDesc[MAXSTR];
   HWND   hCB;
   PINF   pinfOriginal, pinfNew;
   char   pszSourceSpec[MAX_NET_PATH + FILEMAX];
   PSTR   pszTemp;
   FCB    fcbInfSearch;
   BOOL   bFoundInf, bDropped;
   HANDLE hInfFileName;
   HWND   hCBDisplay, hCBMouse, hCBKeyboard, hCBNetwork;

   switch (uiMessage)
   {
      case WM_COMMAND:
	      switch (wParam)
         {
            case ID_OK:
               wsStartWait();

               // Now install new drivers.

               if ( wsInstallDrivers(hDlg, wDrvField) )
		            fDialog(DLG_EXITMAINT, hDlg, wsExitDlg);
               else
               {
                  CleanUpDriverLists(hDlg);
		            EndDialog(hDlg, TRUE);
               }
		         break;

            case IDCANCEL:
               CleanUpDriverLists(hDlg);
		         EndDialog(hDlg,FALSE);
		         break;

            case ID_DISPLAY:
            case ID_KEYBOARD:
            case ID_MOUSE:
            case ID_NETWORK:
               switch(HIWORD(lParam))
               {
                  case CBN_SELCHANGE:
                  case CBN_CLOSEUP:
                     hCB = LOWORD(lParam);

                     bDropped = (BOOL)SendMessage(hCB,CB_GETDROPPEDSTATE,0,0L);
                     lOem = SendMessage(hCB,CB_GETCURSEL,0,0);

                     if ( (SendMessage(hCB,CB_GETCOUNT,0,0) == (lOem + 1)) && !bDropped ) {
                     
                        /*  User has chosen an OEM Driver. We need to remember
                         *  the "Other" choice so that after the OEM driver has
                         *  been selected we'll be able to put the "other"
                         *  choice back down at the end of the combo-box.
                         */
                        SendMessage(hCB,CB_GETLBTEXT,LOWORD(lOem),(LONG)((LPSTR)buf));

                        if ( wsChooseOEMDriver(hDlg, wParam, szOemDesc) ) {
                           lOem = SendMessage(hCB,CB_FINDSTRING,-1,(LONG)((LPSTR)buf));
                           SendMessage(hCB,CB_DELETESTRING,LOWORD(lOem),0L);
                           SendMessage(hCB,CB_INSERTSTRING,-1,(LONG)((LPSTR)buf));
                           wDrvField |= wParam;
                        }
                        else
                           SendMessage(hCB, CB_SETCURSEL,iCurSel[wParam-ID_BASE],0);
                     }
                     else if (SendMessage(hCB, CB_GETCURSEL, 0, 0) != iCurSel[wParam-ID_BASE])
                        // The ID_xxx values are different bit flags.  OR
                        // them together to indicate which devices need
                        // updated.
                        wDrvField |= wParam;

                     break;

                  default:
                     break;
               }

		      default:
	    	      return(FALSE);
	      }
	      break;

      case WM_INITDIALOG:
         wsDlgInit(hDlg);

         //
         // Find out whether we should be looking in the Windows (network) or
         // System directory (non-network) for .inf files.
         //
         // Use infGetDefault() to find the original .inf file.
         //
         // Loop through all .inf files here:
         //    Find and infOpen() a new .inf file.
         //    Use infSetDefault() to set that .inf file as the default.
         //    LocalAlloc() storage for the .inf file name.
         //    Extract all the drivers from that file, using CB_SETITEMDATA
         //       to point at the driver's associated .inf file name.
         //       LocalLock() the .inf file's name once for each driver.
         //    infClose() the .inf file.
         //
         // Use infSetDefault() to reset the default .inf file to its
         // original value.
         //
         // When we want to LocalFree() the .inf file name strings, run
         // through all the .inf file name pointers in the list.
         // LocalUnlock() the handle to each .inf file name.  If
         // LocalUnlock() returns 0, LocalFree() the handle because this is
         // the last reference to that .inf file name.  This allows us to
         // LocalFree() each .inf file name string only once.
         //
         // Pass Get...DriverNames() the handle to the .inf file name to
         // store with each driver name in the list.
         //

         // First process setup.inf, which is presumed to be the default .inf
         // file here.  Use NULL as the .inf file name handle, which
         // represents setup.inf.

         hCBDisplay  = GetDlgItem(hDlg, ID_DISPLAY );
         hCBMouse    = GetDlgItem(hDlg, ID_MOUSE   );
         hCBKeyboard = GetDlgItem(hDlg, ID_KEYBOARD);
         hCBNetwork  = GetDlgItem(hDlg, ID_NETWORK );

         GetDisplayDriverNames(hCBDisplay, wsLoadSz(IDS_DISPLAY, NULL, 0), NULL);

         GetDriverNames(hCBMouse,    szMOUSE_SECT,   2, NULL);
	      GetDriverNames(hCBKeyboard, szKEYTYPE_SECT, 1, NULL);
	      GetNetDriverNames(hCBNetwork,NULL);

         // Keep track of original .inf file.
	      pinfOriginal = infGetDefault();

         // Where should we look for other oem*.inf files?
         if (RunningFromNet())
         {
            // Look for .inf files in Windows directory.
            if (GetWindowsDirectory((LPSTR)pszSourceSpec, MAX_NET_PATH) == 0)
               return(FALSE);
         }
         else
         {
            // Look for .inf files in System directory.
            if (GetSystemDirectory((LPSTR)pszSourceSpec, MAX_NET_PATH) == 0)
               return(FALSE);
         }

         // Keep track of end of source directory specification.
         pszTemp = pszSourceSpec + lstrlen((LPSTR)pszSourceSpec);

         // Append "\\oem*.inf" to source file search specification.
         // N.b., we depend on pszSourceSpec not ending in a slash here.
         lstrcpy((LPSTR)pszTemp, (LPSTR)OEM_STAR_DOT_INF);

         // Are there any oem*.inf files to process?
         bFoundInf = DosFindFirst(& fcbInfSearch, pszSourceSpec, ATTR_ALL_FILES);

         // Process all the oem*.inf files.
         while (bFoundInf)
         {
            if ( ! lstrstri(EXCLUDE_INF_FILES,fcbInfSearch.szName) )
            {
              // Replace the wildcard file specification with the file name of
              // the new .inf file.
              lstrcpy((LPSTR)(pszTemp + 1), (LPSTR)(fcbInfSearch.szName));
            
              // Open the new .inf file and read it into a buffer.
              if ( ((pinfNew = infOpen(pszSourceSpec)) == NULL) || (pinfNew == (PINF)-1) )
                 // Go on to the next .inf file if an error occurs.
                 continue;
            
              // Set the new .inf file as the default.
              infSetDefault(pinfNew);
            
              // Convert name to local handle so we can remember it.
              hInfFileName = wsStringToLHandle(fcbInfSearch.szName);
            
              // Get the drivers from the new .inf file.
            
              GetDisplayDriverNames(hCBDisplay, wsLoadSz(IDS_DISPLAY, NULL, 0), hInfFileName);
              GetDriverNames(hCBMouse,    szMOUSE_SECT,   2, hInfFileName);
              GetDriverNames(hCBKeyboard, szKEYTYPE_SECT, 1, hInfFileName);
	           GetNetDriverNames(hCBNetwork, hInfFileName);
	         
              // Did we use any drivers from this .inf file?
              if (! LocalUnlock(hInfFileName))
                 // Nope.  No need to keep it around.
                 LocalFree(hInfFileName);
            
              // Close the .inf file and free its buffer.
              infClose(pinfNew);
            }

            // Look for the next .inf file.
            bFoundInf = DosFindNext(& fcbInfSearch);
         }

         // Reset the original .inf file as the default.
         infSetDefault(pinfOriginal);

         // Add OEM Choice to each driver list.

         AddOEMChoice(hCBDisplay,  IDS_386DISPLAY);
         AddOEMChoice(hCBMouse,    IDS_386MOUSE);
         AddOEMChoice(hCBKeyboard, IDS_386KEYBOARD);
         AddOEMChoice(hCBNetwork,  IDS_NETWORK);

         // Select current drivers.  Assume they come from setup.inf.

         if ((iCurSel[ID_DISPLAY-ID_BASE] = (int)SendMessage(hCBDisplay, CB_SELECTSTRING, -1, (LONG)(LPSTR)GetDriverName(szDisplay,buf))) == CB_ERR)
            iCurSel[ID_DISPLAY-ID_BASE] = wsAddAndSelect(hDlg, ID_DISPLAY,  buf);

         if ((iCurSel[ID_MOUSE-ID_BASE] = (int)SendMessage(hCBMouse, CB_SELECTSTRING, -1, (LONG)(LPSTR)GetDriverName(szMouse,buf))) == CB_ERR)
            iCurSel[ID_DISPLAY-ID_BASE] = wsAddAndSelect(hDlg, ID_MOUSE,    buf);

         if ((iCurSel[ID_KEYBOARD-ID_BASE] = (int)SendMessage(hCBKeyboard, CB_SELECTSTRING, -1, (LONG)(LPSTR)GetDriverName(szKeytype,buf))) == CB_ERR)
            iCurSel[ID_DISPLAY-ID_BASE] = wsAddAndSelect(hDlg, ID_KEYBOARD, buf);

         if ((iCurSel[ID_NETWORK-ID_BASE] = (int)SendMessage(hCBNetwork, CB_SELECTSTRING, -1, (LONG)(LPSTR)GetDriverName(szNetwork,buf))) == CB_ERR)
            iCurSel[ID_DISPLAY-ID_BASE] = wsAddAndSelect(hDlg, ID_NETWORK,  buf);

         /* We also want to reset source path to original default
          * This is necessary for WinSetup because we can come back
          * to this dialog after unsuccessful installation of driver.
          * In this case wrong path will be used for the first time.
          * Nb : CARE NEEDED because szDiskPath is global
          */

         wsLoadSz(IDS_DEFDRIVE, szDiskPath, MAXPATHLEN);   /* this is "A:\" */
         GLUpdateObject(glhPathList,gohSrc,szDiskPath);

      default:
    	   return(FALSE);
   }
   return(TRUE);
}

/* HANDLE PUBLIC wsStringToLHandle(LPSTR szString);
 *
 * Function takes a string and allocates an appropiate amount of local heap
 * space, locks down the memory, then copies the string into the memory.
 * The function returns without unlocking the memory.
 *
 * ENTRY: szString - Pointer to string to be moved to the local heap.
 *
 * EXIT: returns a valid handle to the local memory that the string
 *       lives in.
 *
 */
HANDLE PUBLIC wsStringToLHandle(LPSTR szString)
{
   HANDLE hMem;
   PSTR   pszString;

   // Allocate storage for the .inf file name (+ 1 for null terminator).

   hMem = LocalAlloc(LHND, lstrlen(szString) + 1);

   if (! hMem )                // Are we out of memory?
      return NULL;             // Oh, oh.  Bail out.

   // Save the .inf file name.

   pszString = (PSTR)LocalLock(hMem);

   if (! pszString ) {            // Weirdness occurring.  Skip this file.
      LocalUnlock(hMem);
      LocalFree(hMem);
      return NULL;
   }
   lstrcpy((LPSTR)pszString,szString);
   return hMem;
}

/* BOOL PRIVATE SetDriverInfFile(HWND hCB);
 *
 * This function assures that the .inf file from which a driver was chosen
 * will be set to the current default .inf
 *
 * ENTRY: hCB - Handle to a combo-box from which this function can retrieve
 *              the "current selection" The item data from the current
 *              selection identifies the .inf file associated with the
 *              selected item. If the item data is NULL, the item was
 *              selected from setup.inf.
 *
 * EXIT: BOOL - TRUE  == Indicates item was selected from an OEM .inf file.
 *              FALSE == Indicates item was selected from our beloved setup.inf
 *
 */
BOOL PRIVATE SetDriverInfFile(HWND hCB)
{
   WORD    wNewDriver;
   OHANDLE ohInfPath,ohInf;
   PSTR    pszInfFileName;
   HANDLE  hInfFileName;

   // Where should we look for the .inf files?
   if (RunningFromNet())
      ohInfPath = gohDstRoot;
   else
      ohInfPath = gohDstSystem;

   // Which driver has the user chosen?
   if ((wNewDriver = (WORD)SendMessage(hCB, CB_GETCURSEL, 0, 0)) == CB_ERR)
      return FALSE;

   // Get the source .inf file name.
   hInfFileName = (HANDLE)SendMessage(hCB, CB_GETITEMDATA, wNewDriver, 0);

   if (hInfFileName != NULL)
   {
      pszInfFileName = LocalLock(hInfFileName);
      
      // Check file name.
      if (pszInfFileName == NULL)
         return FALSE; // Weirdness in progress. must have come from setup.inf.

      // Ok, now add a new .inf object for this guy to the .inf list.

      ohInf = AddOEMToList(pszInfFileName,ohInfPath,NULL);
      SetDefaultInfObject(ohInf);
      return TRUE;                // Selected from an OEM .inf file !
   }
   return FALSE; // Selected form setup.inf.
}

/* BOOL PRIVATE wsInstallDrivers(HWND hDlg, WORD wDrvID);
 *
 * Function will update one or more drivers selected by the user. This
 * function is called for updating to both OEM Drivers and our shipped
 * drivers.  (See below.)
 *
 * ENTRY: hDlg - Handle to parent dialog (wsChangesettingsDlg) usually. This
 *               is needed so that we can do CB_GETCURSEL's for the list
 *               boxes and find out the driver description string the
 *               user has chosen.
 *
 *        wDrvID - This is a WORD bit field that identifies which drivers
 *                 have been changed by the user and will need to be updated.
 *
 * EXIT: BOOL
 *
 */
BOOL PRIVATE wsInstallDrivers(hDlg, wDrvID)
HWND hDlg;
WORD wDrvID;
{
   BOOL fChanged;
   BOOL bRet;
   PINF pinf;
   LPLOG_ENTRY lplog;
   char buf[MAXSTR];
   char szDescBuf[MAXSTR];
   PINF pinfOriginal;
   WORD wNewDriver;
   HWND hCB;

   fChanged = bRet = FALSE;
   lplog = NULL;
   wDrvID &= ID_LOWBYTE;
   wsStartWait();

   // Keep track of original .inf file.
   pinfOriginal = infGetDefault();

   /*  Init the file object list. 25 files will suffice for a diaplay change.
    *  REMEMBER, the object manager will grow the list if it has to. I'm
    *  initing for 25 files becaus it's not expensive and it makes sense
    *  performance wise.
    *
    *  glhMaitFileList will be global to this module because I don't have
    *  time to do it right and add new parameters to all the functions that
    *  dick with the object list (sorry).
    */

   glhFileList = GLCreateList(25,sizeof(FILE_NODE_TAG),GL_FILES);

   /*
    *****  Change the display driver?  *****
    */
   if (wDrvID & ID_DISPLAY)
   {
      hCB = GetDlgItem(hDlg, ID_DISPLAY);

      // Which driver has the user chosen?
      if ((wNewDriver = (WORD)SendMessage(hCB, CB_GETCURSEL, 0, 0)) == CB_ERR)
         return(FALSE);

      // Get the driver's description string.
      if (SendMessage(hCB, CB_GETLBTEXT, wNewDriver, (DWORD)(LPSTR)szDescBuf) == CB_ERR)
         return(FALSE);

      SetDriverInfFile(hCB);

      if (pinf = GetDriver(szDescBuf, ID_DISPLAY, wsLoadSz(IDS_DISPLAY, buf, sizeof(buf)), szDisplay, &fChanged, &lplog, IDS_386DISPLAY))
      {
         if (! TweakDisplaySettings(pinf, &lplog))
            goto DONT_WRITE;
      }
      DPRINTF(("display %d\n", fChanged))
   }
   /*
    *****  Change the mouse driver? *****
    */
   if (wDrvID & ID_MOUSE)
   {
      hCB = GetDlgItem(hDlg, ID_MOUSE);

      // Which driver has the user chosen?
      if ((wNewDriver = (WORD)SendMessage(hCB, CB_GETCURSEL, 0, 0)) == CB_ERR)
         return(FALSE);

      // Get the driver's description string.
      if (SendMessage(hCB, CB_GETLBTEXT, wNewDriver, (DWORD)(LPSTR)szDescBuf) == CB_ERR)
         return(FALSE);

      SetDriverInfFile(hCB);

      if (pinf = GetDriver(szDescBuf, ID_MOUSE, szMOUSE_SECT, szMouse, &fChanged, &lplog, IDS_386MOUSE))
      {
         if (! TweakMouseSettings(pinf, &lplog))
   	      goto DONT_WRITE;
      }
      DPRINTF(("mouse %d\n", fChanged))
   }
   /*
    *****  Change the network driver? *****
    */
   if (wDrvID & ID_NETWORK)
   {
      PINF pinf2;
      DWORD dwData;

      hCB = GetDlgItem(hDlg, ID_NETWORK);

      // Which driver has the user chosen?
      if ((wNewDriver = (WORD)SendMessage(hCB, CB_GETCURSEL, 0, 0)) == CB_ERR)
         return(FALSE);

      // Get the driver's description string.
      if (SendMessage(hCB, CB_GETLBTEXT, wNewDriver, (DWORD)(LPSTR)szDescBuf) == CB_ERR)
         return(FALSE);

      SetDriverInfFile(hCB);

      dwData = SendMessage(hCB,CB_GETITEMDATA,wNewDriver,0L);
      pinf = infFindSection(NULL,"network");
      if (HIWORD(dwData))
	{
	  // ***HACK***  ***HACK***  ***HACK***  ***HACK***  ***HACK***
	  // ***HACK***  ***HACK***  ***HACK***  ***HACK***  ***HACK***
	  // ***HACK***  ***HACK***  ***HACK***  ***HACK***  ***HACK***
	  // hi word of dwData contains offset into inf file for version
	  // RELIES ON INF FILES BEING IN ONE SEGMENT AND VER SPECIFIC
	  // IN SAME FILE!!!
	  pinf2 = (PINF)MAKELONG(HIWORD(dwData),HIWORD(pinf));
	  // ***HACK***  ***HACK***  ***HACK***  ***HACK***  ***HACK***
	  // ***HACK***  ***HACK***  ***HACK***  ***HACK***  ***HACK***
	  // ***HACK***  ***HACK***  ***HACK***  ***HACK***  ***HACK***
	}
      else
	  pinf2 = NULL;
      
      if (pinf = GetNetDriver(pinf2, szDescBuf))
      {
	 if (!TweakNetworkSettings(pinf, pinf2, &lplog, &fChanged))
            goto DONT_WRITE;
      }
      DPRINTF(("network %d\n", fChanged))
   }
   /*
    *****  Change the keyboard driver? *****
    */
   if (wDrvID & ID_KEYBOARD)
   {
      hCB = GetDlgItem(hDlg, ID_KEYBOARD);

      // Which driver has the user chosen?
      if ((wNewDriver = (WORD)SendMessage(hCB, CB_GETCURSEL, 0, 0)) == CB_ERR)
         return(FALSE);

      // Get the driver's description string.
      if (SendMessage(hCB, CB_GETLBTEXT, wNewDriver, (DWORD)(LPSTR)szDescBuf) == CB_ERR)
         return(FALSE);

      SetDriverInfFile(hCB);

      if (pinf = suGetKeyboardType(szDescBuf, ID_KEYBOARD, szKeytype, szKEYTYPE_SECT))
      {
         fChanged = TRUE;
         if (! TweakKeyboardSettings(pinf, &lplog))
            goto DONT_WRITE;
      }
      DPRINTF(("keyboard %d\n", fChanged))
   }
   if (fChanged) {
      /*
       *  Now we need to install the files in the list and do any necessary
       *  .ini file editing as specified in the log.
       */
      wsEndWait();

      if ( wsPhysicalFileInstall(DLG_PROGRESS_GENERIC,wsLoadSz(IDS_MAINT_BUTTON,NULL,0)) ) {
      
         WriteProfileLog(lplog);  // Do .ini editing !!

         /*  We have one more chore left if were changing a display driver. We
          *  need to rebuild win.com now that the files have been copied.
          */
         if (wDrvID & ID_DISPLAY)
            wsBuildWinCom(glhFileList);

         bRet = TRUE;
      }
      else {
         char  szErr[MAX_RES * 2];
         /*
          *  Message box time, we were unable to install one or multiple files
          *  so lets whine about it.
          */
         wsLoadSz(IDS_MAINT_COPY_ERR1,szErr,MAX_RES);
         lstrcat(szErr, wsLoadSz(IDS_MAINT_COPY_ERR2,NULL,0));
         MessageBox(NULL,szErr,wsLoadSz(IDS_DEFAULT_CAPTION,NULL,0),
                    MB_TASKMODAL|MB_ICONEXCLAMATION|MB_OK);
      }
      // Reset the original .inf file as the default.
      infSetDefault(pinfOriginal);
   }
DONT_WRITE:
      wsEndWait();
      GLDestroyList(glhFileList);
      FreeProfileLog(lplog);
      return bRet;
}

/* int PRIVATE wsAddAndSelect(HANDLE hDlg, int ID, PSTR szBuf);
 *
 * Function will add and select the string pointer to by szBuf into the
 * combo-box identified by ID which resides in the dialog identified by hDlg.
 *
 * ENTRY: hDlg - Handle to dialog box that contains the combo-box.
 *
 *        ID   - Resource ID of the combo-box to which we will add and select
 *               the new string.
 *
 *        szBuf - Near pointer to new string to be placed into the combo-box.
 *
 * EXIT: returns index of newly added string.
 *
 */
int PRIVATE wsAddAndSelect(hDlg, ID, szBuf)
HANDLE  hDlg;
int ID;
PSTR szBuf;
{
   HWND hCB;
   LONG lIndex;

   // Get the handle to the child control.
   hCB = GetDlgItem(hDlg, ID);

   // Add the new string and keep track of its index.
   lIndex = SendMessage(hCB, CB_ADDSTRING, 0, (LONG)(LPSTR)szBuf);

   // Was the string added ok?
   if (lIndex != CB_ERR && lIndex != CB_ERRSPACE)
      // Store NULL as the associated .inf file name handle.
      SendMessage(hCB, CB_SETITEMDATA, (WORD)lIndex, NULL);

   // Select the string.
   SendMessage(hCB, CB_SETCURSEL,(WORD)lIndex,0L);

   return (int)lIndex;
}

/* void PRIVATE wsGetLogoFiles(PINF pinf);
 *
 * This function will retrieve the necessary files for building the windows
 * launcher. The windows launcher consists of win.com plus the splash screen
 * display code and diaplay RLE bitmap.
 *
 * ENTRY: pinf - Pointer to display information line from the .inf file.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsGetLogoFiles(PINF pinf)
{
	char szBuf[MAX_FILE_SPEC];

	DPRINTF(("building logo\n"))

	// Get the 3 necessary files: win.cnf logocode, logodata

   wsLoadSz(IDS_WINCNF,szBuf,sizeof(szBuf));
   wsAddFileObject(szBuf,FT_LOGO_CNF,gwFlag,gohDstSystem,NULL,pinf);

	// Get the logo code.

	infParseField(pinf,5,szBuf,sizeof(szBuf));
   wsAddFileObject(szBuf,FT_LOGO_LGO,gwFlag,gohDstSystem,NULL,pinf);
   
	// Get the logo data file.

	infParseField(pinf,9,szBuf,sizeof(szBuf));
   wsAddFileObject(szBuf,FT_LOGO_RLE,gwFlag,gohDstSystem,NULL,pinf);

}

/* void PRIVATE wsBuildWinCom(LHANDLE glhFileList);
 *
 * This function will extract the .lgo and .rle files from the file object
 * list and take care of building the new win.com file with the proper
 * logo code and logo data.
 *
 * ENTRY: glMaintFileList - Pointer to file object list from whice logo code
 *                          and logo data files will be taken.
 *
 * EXIT: None. Errors handled localy.
 *
 */
void PRIVATE wsBuildWinCom(LHANDLE glhFileList)
{
   char           szLgo[MAX_FILE_SPEC] = {"\0"};
   char           szRle[MAX_FILE_SPEC] = {"\0"};
   char           szSrcPath[MAXPATHLEN];
   char           szErr1[255];
   char           szErr2[255];
   char           szErr3[255];
   OHANDLE        ohCurFile;
   FILE_NODE_TAG  File;
   WORD           wRet;

   // Get handle to first file object.

   ohCurFile = GLGetNextObject(glhFileList,0);
   WinAssert(ohCurFile);

   while( ohCurFile ) {
      if ( GLGetObject(glhFileList,ohCurFile,(LPSTR) &File) ) {
         if ( File.wFileGroup == FT_LOGO_LGO )
            lstrcpy(szLgo,File.szDestFileName);
         else if ( File.wFileGroup == FT_LOGO_RLE )
            lstrcpy(szRle,File.szDestFileName);
       }
       if ( szLgo[0] && szRle[0] )
         break;                    // Weve located out files !
       ohCurFile = GLGetNextObject(glhFileList,ohCurFile);
   }
   if ( szLgo[0] && szRle[0] ) {
      GetSystemDirectory((LPSTR)szSrcPath,sizeof(szSrcPath));
      if ( wRet = fnBuildWinCom(szLgo,szRle,szSrcPath,wsLoadSz(IDS_WINCOM,NULL,0)) ) {
         switch(wRet) {
            case WRITE_FAIL:
               wsLoadSz(IDS_ERROR+ERROR_WRITE,szErr1,sizeof(szErr1));
               break;

            case ERROR_ALLOC:
               wsLoadSz(IDS_ERROR+ERROR_NOMEMORY,szErr1,sizeof(szErr1));
               break;

            case ERROR_OPEN:
               wsLoadSz(IDS_ERROR+ERROR_NOFILEHANDLES,szErr1,sizeof(szErr1));
               break;

            case CREATE_FAIL:
               wsLoadSz(IDS_SHARE_DENIED,szErr1,sizeof(szErr1));
               break;
         }
         wsLoadSz(IDS_WINCOM_BUILD_ERR,szErr2,sizeof(szErr2));
         wsprintf(szErr3,szErr2,(LPSTR)szErr1);
         MessageBox(NULL,szErr3,szCaption,MB_OK | MB_ICONEXCLAMATION);
      }
   }
}

BOOL PRIVATE TweakDisplaySettings(PINF pinf, LPLOG_ENTRY *plplog)
{
   char buf[MAXSTR];
   char szSect[MAXSTR];
   char szCurDisp[MAXSTR];
   int  xDisp,xFont = 0;
   int  yDisp,yFont = 0;

   // Install new fonts if needed.

	infParseField(pinf, 3, buf,sizeof(buf));        // Get new display aspect ratio.

   // Add aspect information to system.ini [boot.description] section

   wsLoadSz(IDS_PARSLEY,szSect,sizeof(szSect));

   *plplog = LogProfileWrite(*plplog,szSect,LOADSZRES(IDS_ASPECT),buf,szSystemIni);

   /*
    *  if the new display is different than the current, get all new fonts.
    *  and log the needed .ini changes.
    */
   if (! DisplayEquFont(buf,&xDisp,&yDisp,&xFont,&yFont) ) {
      /*
       *   First, remove the old fonts.
       */
      wsAddFonts(xFont,yFont,IDS_FONTS,FT_BMFONTS,gwFlag,plplog,FALSE);
      /*
       *   Now, get the new fonts.
       */
      wsAddFonts(xDisp,yDisp,IDS_FONTS,FT_BMFONTS,gwFlag,plplog,TRUE);
      wsAddFonts(xDisp,yDisp,IDS_SYSFONTS,FT_SYSFONTS,gwFlag,plplog,TRUE);
      wsAddFonts(xDisp,yDisp,IDS_OEMFONTS,FT_OEMFONTS,gwFlag,plplog,TRUE);
      wsAddFonts(xDisp,yDisp,IDS_FIXEDFONTS,FT_FIXEDFONTS,gwFlag,plplog,TRUE);
   }

   wsLoadSz(IDS_BOOT, szSect, sizeof(szSect));

   /* HACK for Facelift: We check to see if the current DISPLAY.DRV is
      SHELLSCR.DRV or SHELL.DRV.  If it is, we need to change
      DISPLAY.DRV back to the correct value and put the display driver
      in DISPLAY.ORG
   */

   if ((GetPrivateProfileString(szSect,szDisplay,"",szCurDisp,MAXSTR,szSystemIni))
      && (!lstrcmpi(szCurDisp,szFLShell)))
   {
      infParseField(pinf, 1, buf,sizeof(buf));
      *plplog = LogProfileWrite(*plplog, szSect, szDisplay, szFLShell, szSystemIni);
      *plplog = LogProfileWrite(*plplog, szSect, szFLDisplay, FileName(buf), szSystemIni);
   }

   // Get the logo related files. We'll build the new win.com later.

   wsGetLogoFiles(pinf);

   // Copy 286 grabber.

   infParseField(pinf, 4, buf,sizeof(buf));
   wsAddFileObject(buf,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
   *plplog = LogProfileWrite(*plplog, szSect, wsLoadSz(IDS_GRABBER286, NULL, 0), FileName(buf), szSystemIni);

   wsDoOptionalStuff(pinf,plplog);

   if (bIs386)
   {
      // Copy 386 grabber.

      infParseField(pinf, 7, buf,sizeof(buf));
      wsAddFileObject(buf,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
      *plplog = LogProfileWrite(*plplog, szSect, wsLoadSz(IDS_GRABBER386, NULL, 0), FileName(buf), szSystemIni);

      // Copy old app fonts.

      AddOldAppFonts(FileName(buf),plplog,gwFlag);

      // Copy the win386 vdd.

      infParseField(pinf, 6, buf,sizeof(buf));
      wsAddFileObject(buf,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
      wsLoadSz(IDS_386SECTION, szSect, sizeof(szSect));
      *plplog = LogProfileWrite(*plplog, szSect, wsLoadSz(IDS_386DISPLAY, NULL, 0), FileName(buf), szSystemIni);
   }
   return(TRUE);
}

/* void PRIVATE wsDoOptionalStuff(PINF pinf, LPLOG_ENTRY plplog);
 *
 * Function will process the "optional" field and section given on the
 * display line from the .inf file.
 *
 * ENTRY: pinfDisp - Pointer to display line were installing.
 *
 *        plplog - Pointer to .ini editing log data structure.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsDoOptionalStuff(PINF pinfDisp, LPLOG_ENTRY *plplog)
{
   PINF    pinf;
   char    szFileBuf[MAX_SYS_INF_LEN];
   char    szDstBuf[MAX_SYS_INF_LEN];
   char    szOptModSect[MAX_SECT_NAME_LEN];
   char    szSect[MAX_SECT_NAME_LEN];
   char    szOld[MAX_DESC_LEN];
   char    szNew[MAX_DESC_LEN];
   char    *pszLHS;
   char    *pszRHS;
   OHANDLE ohDest;

   infParseField(pinfDisp,10,szOptModSect,sizeof(szOptModSect));

   if (! szOptModSect[0] )
      return;

   pinf = infFindSection(NULL,szOptModSect);

   while( pinf) {
      if ( infParseField(pinf,1,szFileBuf,sizeof(szFileBuf)) && szFileBuf[0] ) {
         ohDest = gohDstSystem;                                // System subdir by default.
         if ( infParseField(pinf,2,szDstBuf,sizeof(szDstBuf)) ) {
            if ( lstrlen(szDstBuf) == 2 )
               ohDest = gohDstRoot;
         }
         wsAddFileObject(szFileBuf,FT_CORE,gwFlag,ohDest,NULL,pinf);
      }
      /*
       *   Now, log all of the editing that needs to be done.
       */
      if ( infParseField(pinf,3,szFileBuf,sizeof(szFileBuf)) ) {     // Is there a .ini file to be edited ?
         infParseField(pinf,4,szSect,sizeof(szSect));
         infParseField(pinf,5,szOld,sizeof(szOld));
         infParseField(pinf,6,szNew,sizeof(szNew));
         if ( szOld[0] ) {
            wsSplitLeftRight(szOld,&pszLHS,&pszRHS);
            *plplog = LogProfileWrite(*plplog,szSect,pszLHS,pszRHS,szFileBuf);
         }
         if ( szNew[0] ) {
            wsSplitLeftRight(szNew,&pszLHS,&pszRHS);
            *plplog = LogProfileWrite(*plplog,szSect,pszLHS,pszRHS,szFileBuf);
         }
      }
      pinf = infNextLine(pinf);
   }
}

/* void PRIVATE wsSplitLeftRight(PSTR szOld, PSTR *pszLHS, PSTR *pszRHS);
 *
 * Function takes a complete .ini entry string like "foo=bar" and returns
 * pointers to the Left hand side (LHS) and right hand side (RHS).
 * WARNING !! This finction will destroy the szOld argument since it
 * sticks a NULL char into the location previously occupied by the '=' sign.
 *
 * ENTRY: szOld - Buffer containing the .ini entry "foo=bar"
 *
 *        pszLHS - returned pointer to LHS.
 *
 *        pszRHS - returned pointer to RHS.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsSplitLeftRight(PSTR szOld, PSTR *pszLHS, PSTR *pszRHS)
{
   int   i = 0;

   *pszLHS = szOld;

   while( szOld[i] && szOld[i] != '=' )
      ++i;

   if ( szOld[i] == '=' ) {
      szOld[i] = '\0';
      *pszRHS = szOld+i+1;
   }
   else
      *pszRHS = NULL;

}

BOOL PRIVATE TweakMouseSettings(PINF pinf, LPLOG_ENTRY *plplog)
{
	char buf[MAXSTR];
	char szSect[MAXSTR];

	/* WIN386 virtual mouse device */

	if (bIs386 && infParseField(pinf, 3, buf,sizeof(buf))) {
      wsAddFileObject(buf,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
		wsLoadSz(IDS_386SECTION, szSect, sizeof(szSect));
		*plplog = LogProfileWrite(*plplog, szSect, wsLoadSz(IDS_386MOUSE, NULL, 0), FileName(buf), szSystemIni);
	}
	return(TRUE);
}


BOOL PRIVATE TweakKeyboardSettings(PINF pinf, LPLOG_ENTRY *plplog)
{
	char buf[MAXSTR];
	char szSect[MAXSTR];

	infParseField(pinf, 0, buf,sizeof(buf));

	buf[2] = 0;

	// Support 2-digit subtypes.

	buf[ISDIGIT(buf[4]) ? 5 : 4] = 0;

	lstrcpy(szSect, "keyboard");
	*plplog = LogProfileWrite(*plplog, szSect, "type", &buf[1], szSystemIni);
	*plplog = LogProfileWrite(*plplog, szSect, "subtype", &buf[3], szSystemIni);

	if (IsUSA())
   {
		infParseField(pinf, 2, buf,sizeof(buf));
		infGetProfileString(NULL, "keyboard.tables", buf, buf,sizeof(buf));
            
		if ( infParseField(buf, 1, buf,sizeof(buf)) ) {
         if (*buf)
            wsAddFileObject(buf,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
      }
		*plplog = LogProfileWrite(*plplog, szSect, "keyboard.dll", *buf ? (LPSTR)buf : (LPSTR)szNull, szSystemIni);
	}
	/* Update the parsley section for later use. */
	wsLoadSz(IDS_PARSLEY, szSect, sizeof(szSect));
	infParseField(pinf, 1, buf,sizeof(buf));
	*plplog = LogProfileWrite(*plplog, szSect, szKeytype, buf, szSystemIni);

	return(TRUE);
}

#define HELP_IND	   3
#define OPT_IND		4
#define WIN_SECT_IND	5
#define SYS_SECT_IND	6
#define NET_VxD_IND	7

char szNetKey[] = "network";
char *szProf[] = { "win.ini", "system.ini" };

void PUBLIC AddAVXD(PSTR pVXD, PSTR pNew)
{
    if (*pVXD)
      {
	lstrcat(pVXD, ", ");
      }
    lstrcat(pVXD, pNew);
}

void PUBLIC NetProf(LPLOG_ENTRY * plplog, int prof, PSTR szSect, PSTR szKey, PSTR szValue)
{
   PSTR pstr = szValue;

   if (plplog)
      *plplog = LogProfileWrite(*plplog,szSect,szKey,pstr,szProf[prof]);
   else if (prof)
	   WritePrivateProfileString(szSect,szKey,pstr,szProf[prof]);
   else
	   WriteProfileString(szSect,szKey,pstr);
}

void PUBLIC CopyNetFile(PSTR pName, int where, PINF pinf)
{
    OHANDLE ohDst;
    OHANDLE ohSrc;
    PSTR pPath, p;
    OFSTRUCT ofT;

    switch (where)
      {
	case 0: ohDst = gohDstRoot; break;

	case 1: ohDst = gohDstSystem; break;

	case 2:
	  {
	    /* locate the damned file
	     */
	    if (OpenFile(pName,&ofT,OF_EXIST) != -1)
	      {
		for (pPath = p = ofT.szPathName; *p; p++)
		    if (*p == '\\')
			pPath = p;
		*pPath = 0;
		ohDst = GLAddObject(glhPathList,ofT.szPathName);
	      }
	    else
		ohDst = gohDstRoot;
	    break;
	  }

	default: return;
      }

    /* now deal with the source
     */
    for (pPath = p = pName; *p; p++)
	if (*p == '\\')
	    pName = p;

    /* ***HACK*** can't pass ohSrc to wsAddFileObject -- it just takes it
     * from a global and i ain't gonna add it to every call... so i save
     * and restore the global.	UGLY.
     */
    if (*pName == '\\')
      {
	*pName++ = 0;
	/* AAAARGH! */
	ohSrc = gohSrc;
      }
    else
	ohSrc = NULL;

    if (pName[0])
	wsAddFileObject(pName,FT_CORE,gwFlag,ohDst,NULL,pinf);

    if (ohSrc)
	gohSrc = ohSrc;
}

BOOL PUBLIC NetworkWhiners(int idlg)
{
    char szText[MAX_RES * 2];
    char szTemp[MAX_RES];

    if (idlg < 1 || idlg > 3)
       return FALSE;

    if (!LoadString(hInstWS,IDS_NETWARNHEAD+idlg,szText,MAX_RES))
       return FALSE;
    if (!LoadString(hInstWS,IDS_NETWARNTAIL+idlg,szTemp,MAX_RES))
       return FALSE;
    else
       lstrcat(szText,szTemp);

    idlg = MessageBox(hwndWS,szText,szCaption,MB_OKCANCEL|MB_ICONEXCLAMATION);
    return (idlg == IDOK);
}

BOOL PUBLIC SubTweakNetwork(PSTR pSection, int where, LPLOG_ENTRY * plplog, BOOL * pfChanged, char * pVXD)
{
    char szSect[MAXSTR];
    char szKey[MAXSTR];
    char szValue[MAXSTR];
    PINF pinf;
    int mywhere;

    if (!pSection || !*pSection)
	return TRUE;

    for (pinf = infFindSection(NULL, pSection); pinf; pinf = infNextLine(pinf))
      {
	if (!infParseField(pinf, 0, szSect,sizeof(szSect)) || !szSect[0])
	  {
	    mywhere = where;
DoIniFile:
	    infParseField(pinf, 1, szSect,sizeof(szSect));
	    infParseField(pinf, 2, szKey,sizeof(szKey));
	    infParseField(pinf, 3, szValue,sizeof(szValue));
	    NetProf(plplog,mywhere,szSect,szKey,szValue);
	  }
	else if (!lstrcmpi(szSect,"system.ini"))
	  {
	    mywhere = 1;
	    goto DoIniFile;
	  }
	else if (!lstrcmpi(szSect,"win.ini"))
	  {
	    mywhere = 0;
	    goto DoIniFile;
	  }
	else if (!lstrcmpi(szSect,"vxd"))
	  {
	    for (mywhere = 1; infParseField(pinf, mywhere, szSect,sizeof(szSect)); mywhere++)
		AddAVXD(pVXD,szSect);
	  }
	else if (!lstrcmpi(szSect,"sysdir"))
	  {
	    for (mywhere = 1; infParseField(pinf, mywhere, szSect,sizeof(szSect)); mywhere++)
		CopyNetFile(szSect,1,pinf);
	  }
	else if (!lstrcmpi(szSect,"windir"))
	  {
	    for (mywhere = 1; infParseField(pinf, mywhere, szSect,sizeof(szSect)); mywhere++)
		CopyNetFile(szSect,0,pinf);
	  }
	else if (!lstrcmpi(szSect,"update"))
	  {
	    for (mywhere = 1; infParseField(pinf, mywhere, szSect,sizeof(szSect)); mywhere++)
		CopyNetFile(szSect,2,pinf);
	  }
	else if (!lstrcmpi(szSect,"warning"))
	  {
	    infParseField(pinf,1,szSect,sizeof(szSect));
	    if (!NetworkWhiners(szSect[0] - '0'))
		return FALSE;
	  }
      }
    return TRUE;
}

void PUBLIC SearchForNetworkDriver(char * szDriver, char * szSection)
{
    PINF pinf;
    char szFunction[MAXSTR];

    for (pinf = infFindSection(0,szSection);
	 pinf;
	 pinf = infNextLine(pinf))
      {
	infParseField(pinf, 0, szFunction,sizeof(szFunction));
	if (!lstrcmpi("driver",szFunction))
	  {
	    infParseField(pinf, 1, szDriver, MAXSTR);
	  }
      }
}

BOOL PUBLIC TweakNetworkSettings(PINF pinf, PINF pinf2, LPLOG_ENTRY *plplog, BOOL *pfChanged)
{
  char	  szDriver[MAXSTR];
  char	  szSource[MAXSTR];
  char	  szActSec[MAXSTR];
  char	  szVXD[MAXSTR];
  int	  ind;

  if (pinf2)
    {
      infParseField(pinf2,3,szActSec,sizeof(szActSec));
      if (infParseField(pinf2,2,szSource,sizeof(szSource)))
	{
	  OFSTRUCT ofFoo;

	  if (OpenFile(szSource,&ofFoo,OF_EXIST) != -1)
	    {
	      if (infParseField(pinf2,4,szSource,sizeof(szSource)))
		  lstrcpy(szActSec,szSource);
	    }
	}
    }

  infParseField(pinf, 1, szDriver,sizeof(szDriver));
  if (infParseField(pinf, WIN_SECT_IND, szSource,sizeof(szSource)))
      SearchForNetworkDriver(szDriver,szSource);
  if (infParseField(pinf, SYS_SECT_IND, szSource,sizeof(szSource)))
      SearchForNetworkDriver(szDriver,szSource);
  if (szActSec)
      SearchForNetworkDriver(szDriver,szActSec);

  // now deal with driver
  if (wsDoesFileExist(szDriver))
    {
      switch(fDialogWithlParam(DLG_CONFLICT,hwndWS,wsConflictDlg,
			   (LONG)(LPSTR)wsLoadSz(IDS_NETWORK,szSource,sizeof(szSource))))
	{
    case ID_YES:
       gwFlag &= ~GLF_CHECK_EXISTANCE;  // Replace existing. (clear bit)
       break;
    case ID_NO:
       gwFlag |= GLF_CHECK_EXISTANCE;   // Retain existing. (set bit)
	    break;
	 case ID_CANCEL:
	    return NULL;
	}
    }

  if ( szDriver[0] )
    {
      wsAddFileObject(szDriver,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
      if (szDriver[1] == ':' && szDriver[2] != '\\')
	   lstrcpy(szDriver,szDriver+2);
    }
    else
	   lstrcpy(szDriver,pszSPACE);

  NetProf(plplog,1,wsLoadSz(IDS_BOOT,NULL,0),szNetwork,szDriver);

  ind = NET_VxD_IND;
  szVXD[0] = 0;
  while (infParseField(pinf, ind, szSource,sizeof(szSource)) && *szSource)
    {
      AddAVXD(szVXD,szSource);
      ind++;
    }

  // Copy the help file and optional file if they exist.

  if (infParseField(pinf, HELP_IND, szSource,sizeof(szSource)) && szSource[0])
    {
      wsAddFileObject(szSource,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
    }

  // Copy the optional file.

  if (infParseField(pinf, OPT_IND, szSource,sizeof(szSource)) && szSource[0])
    {
      wsAddFileObject(szSource,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
    }

  // Patch all WIN.INI switches.

  if (infParseField(pinf, WIN_SECT_IND, szSource,sizeof(szSource)))
      if (!SubTweakNetwork(szSource, 0, plplog, pfChanged, szVXD))
	  return FALSE;

  // Patch all SYSTEM.INI switches.

  if (infParseField(pinf, SYS_SECT_IND, szSource,sizeof(szSource)))
      if (!SubTweakNetwork(szSource, 1, plplog, pfChanged, szVXD))
	  return FALSE;

  if (szActSec[0])
     if (!SubTweakNetwork(szActSec, 1, plplog, pfChanged, szVXD))
	 return FALSE;

  // now deal with VXD's
  if (bIs386)
    {
      PSTR psz, psz2;

      // split the line up and add all the files
      for (psz = szVXD; *psz; )
	{
	  while (*psz == ',' || *psz == ' ')
	      psz++;
	  if (!*psz)
	      break;

	  for (psz2 = szSource; *psz && *psz != ',' && *psz != ' '; )
	      *psz2++ = *psz++;

	  *psz2 = 0;

	  wsAddFileObject(szSource,FT_CORE,gwFlag,gohDstSystem,NULL,pinf);
	}

      // rip out the disk specifications
      for (psz = psz2 = szVXD; *psz; )
	{
	  if (psz[1] == ':' && psz[2] != '\\')
	      psz += 2;
	  else
	      *psz2++ = *psz++;
	}
      *psz2 = 0;

      NetProf(plplog,1,"386Enh","network",szVXD);
    }

  // now write out boot description
  infParseField(pinf,2,szSource,sizeof(szSource));
  if (pinf2 && infParseField(pinf2,1,szActSec,sizeof(szActSec)))
    {
      lstrcat(szSource," (");
      lstrcat(szSource,szActSec);
      lstrcat(szSource,")");
    }
  NetProf(plplog,1,wsLoadSz(IDS_PARSLEY,NULL,0),szNetwork,szSource);

  *pfChanged = TRUE;
  return TRUE;
}
