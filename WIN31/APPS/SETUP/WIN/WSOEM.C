/*----------------------------------------------------------------------------*\
|   wsoem.c - Code for selecting an OEM driver.                                |
|                                                                              |
|   History:                                                                   |
|	11/20/90 mikecole   Created  (New for winsetup 3.1)                    |
|                                                                              |
\*----------------------------------------------------------------------------*/

#include "winenv.h"
#include "..\common\sulib.h"
#include "ws.h"
#include "logpro.h"
#include "pro.h"
#include "wsoem.h"
#include "oeminf.h"
#include <lzexpand.h>


// Local function prototypes (defined here and used only here.)

void PRIVATE wsGetDriverList(LPSTR szSect, int iField, HWND hLB);
WORD PRIVATE CopyNewOEMInfFile(LPSTR pszOEMInfPath, LPSTR szNewFileName);

/* BOOL PUBLIC wsChooseOEMDriver(HWND hDlg, WORD wDriverID, PSTR szOemDesc);
 *
 * Function serves as main entry point for OEM driver installation. Function
 * determines where oemsetup.inf lives and dispatches to OEM driver install
 * worker functions.
 *
 * ENTRY: hDlg      - Handle to parent dialog. (wsChangeSettingsDlg)
 *        wDriverID - Driver type Identifing word.
 *        szOemDesc - Pointer to buffer in which OEM description string
 *                    will be returned.
 *
 * EXIT: None.
 *
 */
BOOL PUBLIC wsChooseOEMDriver(hDlg,wDriverID,szOemDesc)
HWND  hDlg;
WORD  wDriverID;
PSTR  szOemDesc;
{
   OEMDATATYPE   OemData;          // Defined in wsoem.h
   char          szBuf[MAXSTR];
   char          szTbuf[MAXSTR];
   char          szNewFileName[FILEMAX];
   char          szErr[256];
   PINF          OldInf;
   PINF          OEMinf;
   int           iRet;
   BOOL          bRetVal = FALSE;
   HANDLE        hInf;            // Handle to .inf filename.
   HWND          hCB;             // Handle to parent combobox.

   OemData.iDrvDescField = 2;
   switch(wDriverID)
   {
      case ID_DISPLAY:
         wsLoadSz(IDS_386DISPLAY, szTbuf, sizeof(szTbuf));
         wsLoadSz(IDS_DISPLAY, OemData.szDriverSect,
                                       sizeof(OemData.szDriverSect));
         break;

      case ID_KEYBOARD:
         wsLoadSz(IDS_386KEYBOARD, szTbuf, sizeof(szTbuf));
         wsLoadSz(IDS_KEYTYPE, OemData.szDriverSect,
                                       sizeof(OemData.szDriverSect));
         OemData.iDrvDescField = 1;
         break;

      case ID_MOUSE:
         wsLoadSz(IDS_386MOUSE, szTbuf, sizeof(szTbuf));
         wsLoadSz(IDS_MOUSE, OemData.szDriverSect,
                                       sizeof(OemData.szDriverSect));
         break;

      case ID_NETWORK:
         wsLoadSz(IDS_NETWORK, szTbuf, sizeof(szTbuf));
         wsLoadSz(IDS_NETWORK, OemData.szDriverSect,
                                       sizeof(OemData.szDriverSect));
         break;
   }
   // Prepare text for path request dialog.
   wsLoadSz(IDS_INSERT_OEM, szBuf, sizeof(szBuf));// Prep text for path request dlg.
   wsprintf(OemData.szStaticText,szBuf,(LPSTR)szTbuf);
   lstrcpy(OemData.szOemPath,wsLoadSz(IDS_DEFDRIVE,NULL,0));

   do {
      iRet = fDialogWithlParam(DLG_GETOEMPATH, hDlg, wsGetOemPathDlg, (LONG)(LPSTR)&OemData);

      if (iRet == DLG_CANCEL)
         return bRetVal;

      /* Now, let's see if they have provided us with an oemsetup.inf file. */

      wsStartWait();

      // Keep track of the length of the directory name the user enters.
      iRet = lstrlen(OemData.szOemPath);

      // Stick "oemsetup.inf" on to the end of the path.
      catpath(OemData.szOemPath,OEMINFFILE);

      // Try to open the .inf file.
      OEMinf = infOpen(OemData.szOemPath);

      OemData.szOemPath[iRet] = '\0';  // Remove "oemsetup.inf" from the path.

      if (! OEMinf ) {
         wsLoadSz(IDS_INF_LOAD_FAILURE,szErr,sizeof(szErr));
         MessageBox(hDlg,szErr,szCaption,MB_OK|MB_ICONEXCLAMATION);
         return bRetVal;
      }
      else if ( OEMinf == (PINF)-1 ) {
         wsLoadSz(IDS_INF_OPEN_FAILURE,szErr,sizeof(szErr));
         MessageBox(hDlg,szErr,szCaption,MB_OK|MB_ICONEXCLAMATION);
      }
      else
         break;

   } while(TRUE);

   // Make the new .inf the default, and keep track of the old one.
   OldInf = infSetDefault(OEMinf);

   // Set up the text for the OEM driver selection dialog box.
   wsLoadSz(IDS_CHOOSE_OEM, szBuf, sizeof(szBuf));
   wsprintf(OemData.szStaticText, szBuf, (LPSTR)szTbuf);

   // Keep track of the pathname of the oemsetup.inf file so we can copy
   // it into the user's Windows or System directory later.
   lstrcpy((LPSTR)szTbuf, (LPSTR)(OemData.szOemPath));
   // Stick "oemsetup.inf" on to the end of the path.
   catpath(szTbuf,OEMINFFILE);

   // Set cursor to arrow.
   wsEndWait();

   // Ask which driver the user wants to add.
   iRet = fDialogWithlParam(DLG_GETOEMDRV, hDlg, wsChooseOEMDrvDlg,
                            (LONG)((LPSTR)&OemData));

   if ( iRet == DLG_CANCEL )
   {
      // Cancel selected.  Reset default .inf file.
      infSetDefault(OldInf);
      return(FALSE);
   }
   lstrcpy(szOemDesc, OemData.szDesc);

   switch( CopyNewOEMInfFile(szTbuf,szNewFileName) ) {
      case FAILURE:
         WinAssert(FALSE);
         bRetVal = FALSE;
         break;

      case NEW_INF:
         WinAssertE( hInf = wsStringToLHandle(szNewFileName) );
         hCB = GetDlgItem(hDlg,wDriverID);
         if ( wDriverID == ID_DISPLAY )
            GetDisplayDriverNames(hCB,OemData.szDriverSect,hInf);
         else
            GetDriverNames(hCB,OemData.szDriverSect,OemData.iDrvDescField,hInf);

         // !!! Fall through here is intended !!!

      case DUP_INF:

         hCB = GetDlgItem(hDlg,wDriverID);
         SendMessage(hCB,CB_SELECTSTRING,-1,(DWORD)((LPSTR)szOemDesc));
         bRetVal = TRUE;
         // Make the oemsetup.inf directory the default.
         lstrcpy(szDiskPath, OemData.szOemPath);
         GLUpdateObject(glhPathList,gohSrc,szDiskPath);
         break;
   }
   infSetDefault(OldInf);       // Reset default .inf file.
   return(bRetVal);
}

/* BOOL EXPORT wsChooseOEMDrvDlg(HWND hDlg, unsigned uiMessage, WORD wParam, LONG lParam );
 *
 * Dialog proc takes care of UI for allowing user to choose an OEM driver.
 *
 * ENTRY: hDlg      - Handle to dialog window.
 *        uiMessage - Message infor to Dlg proc.
 *        wParam    - Message dependent.
 *        lParam    - Message dependent.
 *
 * EXIT: TRUE if message has been processed, else FALSE
 *
 */
BOOL EXPORT wsChooseOEMDrvDlg( hDlg, uiMessage, wParam, lParam )
HWND     hDlg;
unsigned uiMessage;
WORD     wParam;
long     lParam;
{
   LONG   lRet;
   HWND   hLB;
   static POEMDATATYPE lpOemData;   // Pointer to an OEMDATA structure.

   switch (uiMessage)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
               hLB = GetDlgItem(hDlg, ID_LB_OEM);
               if ((lRet = SendMessage(hLB, LB_GETCURSEL, 0, 0)) == LB_ERR)
                  EndDialog(hDlg, DLG_CANCEL);
               else
                  SendMessage(hLB, LB_GETTEXT, LOWORD(lRet), (LONG)lpOemData->szDesc);
               EndDialog(hDlg, DLG_OK);
   	         break;

      	   case ID_CANCEL:
	            EndDialog(hDlg, DLG_CANCEL);
	            break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
         lpOemData = (POEMDATATYPE)lParam;
         SetDlgItemText(hDlg, ID_STATUS1, lpOemData->szStaticText);
         wsGetDriverList(lpOemData->szDriverSect, lpOemData->iDrvDescField, GetDlgItem(hDlg, ID_LB_OEM));
         wsDlgInit(hDlg);
         hLB = GetDlgItem(hDlg, ID_LB_OEM);
         SetFocus(hLB);
         SendMessage(hLB,LB_SETCURSEL,0,0L);
         return FALSE;

      default:
         return(FALSE);
   }

   return(TRUE);
}

/* BOOL EXPORT wsGetOemPathDlg(HWND hDlg, unsigned uiMessage, WORD wParam, LONG lParam );
 *
 * Dialog proc takes care of getting a path to the OEM install disk's (called
 * to get path to oemsetup.inf.
 *
 * ENTRY: hDlg      - Handle to dialog window.
 *        uiMessage - Message infor to Dlg proc.
 *        wParam    - Message dependent.
 *        lParam    - Message dependent.
 *
 * EXIT: TRUE if message has been processed, else FALSE
 *
 */
BOOL EXPORT wsGetOemPathDlg(hDlg, uiMessage, wParam, lParam)
HWND     hDlg;
unsigned uiMessage;
WORD     wParam;
long     lParam;
{
   static POEMDATATYPE lpOemData;   // Pointer to an OEMDATA structure.

   switch (uiMessage)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:    // szEdit points to the path that will be retreved.
	            GetDlgItemText(hDlg, ID_EDIT1, lpOemData->szOemPath, MAXPATHLEN);
               EndDialog(hDlg, DLG_OK);
	            break;

            case ID_CANCEL:
	            EndDialog(hDlg, DLG_CANCEL);
	            break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
         lpOemData = (POEMDATATYPE)lParam;
         SetDlgItemText(hDlg, ID_STATUS1, lpOemData->szStaticText);
         SetDlgItemText(hDlg, ID_EDIT1, lpOemData->szOemPath);
         wsDlgInit(hDlg);
         break;

      default:
         return(FALSE);
   }

   return(TRUE);
}

/* void PRIVATE wsGetDriverList(LPSTR szSect,int iField,HWND hLB);
 *
 * Function Will add all description strings identified by szSect and iField
 * into the list box whose handle is given as hLB.
 *
 * ENTRY: szSect - pointer to section string from which description strings
 *                 will be read.
 *
 *        iField - field in which description strings reside.
 *
 *        hLB    - ListBox handle to which description strings are to be
 *                 added.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsGetDriverList(szSect, iField, hLB)
LPSTR   szSect;
int     iField;
HWND    hLB;
{
   PINF    pinf;
   char    buf[MAXSTR];
   char    szSectBuf[MAXSTR];

   lstrcpy(szSectBuf,szSect);  // need string in near buffer for inf call.

   for (pinf = infFindSection(NULL,szSectBuf); pinf; pinf = infNextLine(pinf)) {
      if (infParseField(pinf,iField,buf,sizeof(buf)))
         SendMessage(hLB,LB_ADDSTRING,0,(LONG)(LPSTR)buf);
   }
}

/* WORD PRIVATE CopyNewOEMInfFile(LPSTR pszOEMInfPath, LPSTR szNewFileName);
 *
 * Copies a new OEMSetup.inf file into the user's Windows (network) or System
 * (non-network) directory.  Gives the new .inf file a unique name of the
 * form 'OEMxxxxx.INF'.  Only copies it in if it is really a new .inf file.
 *
 * ENTRY: pszOEMInfPath - path name of the new .inf file to be copied
 *
 *        szNewFileName - Pointer to buffer into which the new filename
 *                        for the copied oemsetup.inf will be placed.
 *
 * EXIT: WORD - NEW_INF = New .inf file copied and renamed.
 *              DUP_INF = .Inf was a duplicate, no need to copy.
 *              FAILURE = function failed.
 *
 */
WORD PRIVATE CopyNewOEMInfFile(LPSTR lpszOEMInfPath, LPSTR szNewFileName)
{
   BOOL bRunningFromNet;
   char pszDest[MAX_NET_PATH + FILEMAX];
   LPSTR pszTemp;
   int doshSource, doshDest, iRet;

   // Where should we put the new .inf file?
   if (bRunningFromNet = RunningFromNet())
   {
      // Put new .inf file in Windows directory.
      if (GetWindowsDirectory(pszDest, MAX_NET_PATH) == 0)
         return(FAILURE);
   }
   else
   {
      // Put new .inf file in System directory.
      if (GetSystemDirectory(pszDest, MAX_NET_PATH) == 0)
         return(FAILURE);
   }
   // Make file specification for IsNewFile().
   pszTemp = pszDest + lstrlen(pszDest);

   // N.b., we depend on pszDest not ending in a slash here.
   lstrcpy(pszTemp, OEM_STAR_DOT_INF);

   // Has this .inf file already been copied to the user's Windows or System
   // directory?
   if ( (iRet = IsNewFile(lpszOEMInfPath, pszDest)) == TRUE )
   {
      // Trim "\*.inf" off end of pszDest.
      *pszTemp = '\0';

      // Create a unique name for the new .inf file.
      if (MakeUniqueFilename(pszDest, INF_PREFIX, INF_EXTENSION) == NULL)
         return(FAILURE);

      // Copy .inf file.

      if ((doshSource = FOPEN(lpszOEMInfPath)) == -1)
         return(FAILURE);
      if ((doshDest = FCREATE(pszDest)) == -1)
      {
         FCLOSE(doshSource);
         return(FAILURE);
      }

      // All LZERROR_ return codes are < 0.
      if (LZCopy(doshSource, doshDest) < 0L)
         return(FAILURE);

      // Close the files.
      FCLOSE(doshSource);
      FCLOSE(doshDest);

      lstrcpy(szNewFileName,FileName(pszDest)); // Return new filename.

      // New .inf file already existed or copied successfully.
      return NEW_INF;
   }
   else if ( iRet == FALSE )
      // New .inf file already existed so user specified a DUP.
      return DUP_INF;

   return FAILURE;
}

