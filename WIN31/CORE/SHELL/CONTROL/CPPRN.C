/*

cpprn.c
contained in Control Panel

This file holds all the code for the items concerning printers.:

Notice that szSetupInfPath is set to control.inf when the printer dialog
is initialized, and set back to setup.inf when it is destroyed.

*/


/*****************************************************/
/******************** include files ******************/
/*****************************************************/

#define USECOMM
#include "control.h"
#include "newexe.h"
#include "cpsetup.h"
#define USE_OEMINF_DEFS
#include "oeminf.h"
#include <winnet.h>
#include <spool.h>      /* to get default device timeouts */


/*****************************************************/
/******************** defines ************************/
/*****************************************************/

#ifdef DEBUG
#define STATIC
#else
#define STATIC static
#endif

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#endif

#define PRNINDEX 	0
#define PORTINDEX 	1
#define DRVINDEX 	2
#define DNSINDEX 	3
#define TRINDEX  	4

#define MAX_PORTS MAXPORT
#define COMPFACTOR 5


/*****************************************************/
/******************** external declarations **********/
/*****************************************************/

extern HWND hSetup;                        /* non-zero if under Setup */
extern char szSetupDir[PATHMAX];
extern char szSetupInfPath[PATHMAX];
extern char szSETUPINF[];
extern RECT Orig;
extern char szYes[];
extern char szNo[];

extern WORD wFontHeight;
extern PSTR pszClose;
extern PSTR pszContinue;

extern BOOL fSpoolerCalling;


/*****************************************************/
/******************** declarations *******************/
/*****************************************************/

char szDosPrint[] = "DosPrint";

RECT rAddRect;

char szCONTROLINF[] = "CONTROL.INF";
char szDotDrv[] = ".DRV";

char szDirOfSrc[PATHMAX];                /* Directory for File copy */
short nDefaultDNS;
short nDefaultTR;

short nSelPrn;
short nDefPrn;                         /* Current index to Default Printer */
int nConfID;

char cPortList[MAX_PORTS * 40];     /* Port list from GetProfileString */
PSTR pszPorts[MAX_PORTS];          /* Pointers into cPortList */
short nPorts;                       /* # of ports */

HWND hListPrinter;
HANDLE hLocalFont;

BOOL bSpooler;

short nDisk;
char szDrv[130];

HANDLE hAutoInstall = NULL;
LPSTR lpszAutoInstall = NULL;
BOOL fDoUpgrade = FALSE;

HANDLE hUnlistedObject;

char szButton[] = "button";

HWND hwndTimeout = NULL;


/*****************************************************/
/******************** function declarations **********/
/*****************************************************/

void FAR PASCAL SetDefaultPrn(HWND hDlg);
void FAR PASCAL SetNoSystemPrinter(HWND hDlg);

extern short FAR PASCAL SetupPrn(HWND hDlg);
extern BOOL  FAR PASCAL DevInstall(HWND hDlg, LPSTR szDriverName,
      LPSTR szPrinterName, LPSTR szOldPort, LPSTR szNewPort);
extern BOOL  FAR PASCAL InitConnect(HWND hDlg);
extern BOOL  FAR PASCAL WritePrinterSettings(HWND hDlg);
extern short FAR PASCAL FillPrinterLB(HANDLE hLB, BOOL bSrchForOEMs);
extern VOID  FAR PASCAL FreeInfStringTables(HWND hLB);
extern short FAR PASCAL InstallPrn(HWND hDlg);


/*****************************************************/
/******************** private functions **************/
/*****************************************************/

// change the text on the 'Cancel' button (IDOK) to 'Close'

void NEAR PASCAL CancelToClose(HWND hDlg)
{
    SetDlgItemText(hDlg, IDOK, hSetup && !fSpoolerCalling ?
	  pszContinue : pszClose);
}


STATIC VOID NEAR PASCAL MemoryErr(HWND hDlg)
{
  EnableWindow(hDlg = GetParent(hDlg), TRUE);
  ErrMemDlg(hDlg);
}


STATIC BOOL NEAR PASCAL FillPorts(HWND hDlg)
{
  HWND hwndPorts;
  HANDLE hPrnInfo;
  PRNINFO *pPrnInfo;

  if (!(hPrnInfo=GetPrnInfo(GetDlgItem(GetParent(hDlg), LBOX_PRINTER), -1)))
      return(FALSE);
  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);

  SetDlgItemText(hDlg, PRN_NAME, (LPSTR)pPrnInfo+pPrnInfo->wNameOffset);

  hwndPorts = GetDlgItem(hDlg, PRN_PORTS);
  SendMessage(hwndPorts, LB_RESETCONTENT, 0, 0L);
  SendMessage(hwndPorts, WM_SETREDRAW, FALSE, 0L);

  FillLBWithPorts(hwndPorts, COMPORTS | LPTPORTS | OTHERPORTS | FANCY);
  SendMessage(hwndPorts, LB_SELECTSTRING, -1,
	(LONG)(LPSTR)pPrnInfo+pPrnInfo->wPortOffset);

  SendMessage(hwndPorts, WM_SETREDRAW, TRUE, 0L);
  InvalidateRect(hwndPorts, NULL, TRUE);

  SendDlgItemMessage(hDlg, PRN_DNS, EM_LIMITTEXT, 3, 0L);
  SendDlgItemMessage(hDlg, PRN_TR, EM_LIMITTEXT, 3, 0L);

  SetDlgItemInt(hDlg, PRN_DNS, pPrnInfo->nDNS, TRUE);
  SetDlgItemInt(hDlg, PRN_TR, pPrnInfo->nTR, TRUE);

  if (!WNetGetCaps(WNNC_NET_TYPE))
      EnableWindow(GetDlgItem(hDlg, PRN_NETWORK), FALSE);

  LocalUnlock(hPrnInfo);
  LocalFree(hPrnInfo);

  return(TRUE);
}


STATIC int NEAR PASCAL GetSelectedPort(HWND hwndLB, int ind, LPSTR szPort)
{
  LPSTR p;

  szPort[0] = 0;

  if (ind < 0)
      ind = (short)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);

  if (ind >= 0)
      SendMessage(hwndLB, LB_GETTEXT, ind, (DWORD)(LPSTR)szPort);

  if (p = StrChr(szPort, '\t'))
      *p = 0;

  return ind;
}


STATIC WORD NEAR PASCAL SetPrnPort(HWND hDlg)
{
  BOOL bOK;
  char szNewPort[PATHMAX];
  char szOldPort[PATHMAX];
  WORD wRet = PRN + 7, wPortLen;
  int nThisItem, nNewItem;
  int tr, dns;
  HANDLE hPrnInfo;
  PRNINFO *pPrnInfo;
  PSTR pszPort;
  HWND hPrnList, hPortList;

  tr  = GetDlgItemInt(hDlg, PRN_TR , &bOK, FALSE);
  if (!bOK)
    {
      SendMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, PRN_TR), 1L);
      goto Error1;
    }
  dns = GetDlgItemInt(hDlg, PRN_DNS, &bOK, FALSE);
  if (!bOK)
    {
      SendMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, PRN_DNS), 1L);
      goto Error1;
    }

  wRet = INITS + 0;
  hPrnList = GetDlgItem(GetParent(hDlg), LBOX_PRINTER);
  nThisItem = (int)SendMessage(hPrnList, LB_GETCURSEL, 0, 0L);
  if (!(hPrnInfo=GetPrnInfo(hPrnList, nThisItem)))
      goto Error1;
  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);

  GetSelectedPort(hPortList=GetDlgItem(hDlg, PRN_PORTS), -1, szNewPort);
  pszPort = (PSTR)pPrnInfo + pPrnInfo->wPortOffset;
  if ((WORD)lstrlen(pszPort) < (wPortLen=lstrlen(szNewPort)))
    {
      HANDLE hTemp;

      LocalUnlock(hPrnInfo);
      if (!(hTemp=LocalReAlloc(hPrnInfo,
	    pPrnInfo->wPortOffset+wPortLen+1, LMEM_MOVEABLE)))
	  goto Error2;

      hPrnInfo = hTemp;
      pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);
      pszPort = (PSTR)pPrnInfo + pPrnInfo->wPortOffset;
    }

  lstrcpy(szOldPort, pszPort);
  lstrcpy(pszPort, szNewPort);

  if ((nNewItem=FindPrn(hPrnList, pPrnInfo))>=0 && nNewItem!=nThisItem)
    {
      SendMessage(hDlg, WM_NEXTDLGCTL, hPortList, 1L);
      wRet = ERRORS+2;
      goto Error3;
    }

  // if we changed these params reinit the GDI variables

  if (dns!=pPrnInfo->nDNS || tr!=pPrnInfo->nTR)
    {
      GetSpoolJob(CP_REINIT, 0L);
      pPrnInfo->nDNS = dns;
      pPrnInfo->nTR  = tr;
    }

  SendMessage(hPrnList, WM_SETREDRAW, FALSE, 0L);
  if ((nNewItem=AddPrn(hPrnList, pPrnInfo)) < 0)
      goto Error3;
  if (nNewItem <= nThisItem)
      ++nThisItem;
  else
      --nNewItem;
  if (nDefPrn == nThisItem)
      SetDefaultPrn(GetParent(hDlg));

  DeletePrn(hPrnList, nThisItem);
  SendMessage(hPrnList, LB_SETCURSEL, nNewItem, 0L);

  // notify the driver of the port change
  DevInstall(hDlg, pPrnInfo->szDriver, (LPSTR)pPrnInfo+pPrnInfo->wNameOffset,
	szOldPort, szNewPort);

  nSelPrn = nNewItem;

  PostMessage(hDlg, WM_NEXTDLGCTL, hPrnList, 1L);

  SendMessage(hPrnList, WM_SETREDRAW, TRUE, 0L);
  InvalidateRect(hPrnList, NULL, TRUE);

  wRet = 0xffff;

Error3:
  LocalUnlock(hPrnInfo);
Error2:
  LocalFree(hPrnInfo);
Error1:
  return(wRet);
}


STATIC BOOL NEAR PASCAL IsComm(LPSTR szPort)
{
	return (lstrlen(szPort) == 5) && !lstrncmp(szPort, "COM", 3);
}

STATIC BOOL NEAR PASCAL IsLpt(LPSTR szPort)
{
	return (lstrlen(szPort) == 5) && !lstrncmp(szPort, "LPT", 3);
}


STATIC VOID NEAR PASCAL ListNewPrns(HWND hDlg)
{
   HWND hLbox;
   int temp;

   HourGlass(TRUE);

   hLbox = GetDlgItem(hDlg, LBOX_ADDPRINTER);

   temp = FillPrinterLB(hLbox, TRUE);
   if (temp < LB_OKAY)
   {
      HourGlass(FALSE);
      if (temp == -INITS)
	  temp = -(PRN+3);
      MyMessageBox(hDlg, -temp, INITS+1, MB_OK|MB_ICONINFORMATION);
      return;
   }

   // Add the "Install unlisted..." choice to the top of the list
   // box.

   if ((hUnlistedObject = GlobalAlloc(GHND, 101)) != NULL)
   {
      LPSTR lpszUpdated;
      char szBuildNew[MAX_INF_LINE_LEN];

      if ((lpszUpdated = GlobalLock(hUnlistedObject)) != NULL)
      {
	 LoadString(hInst, PRN + 5, lpszUpdated, 100);
	 NameFromInf(szBuildNew, lpszUpdated);
	 // Indicate NULL [io.depend] string.
	 *(lpszUpdated + lstrlen(lpszUpdated) + 1) = '\0';
	 GlobalUnlock(hUnlistedObject);

	 if (SendMessage(hLbox, LB_INSERTSTRING, 0,
	       (LONG)(LPSTR)szBuildNew) != LB_ERR)
	    // Store a NULL string table object with the "Install
	    // unlisted..." string.
	    SendMessage(hLbox, LB_SETITEMDATA, 0, MAKELONG(0, hUnlistedObject));
	 else
	    goto FreeObj;

      }
      else
      {
FreeObj:
	 GlobalFree(hUnlistedObject);
	 hUnlistedObject = NULL;
      }
   }

   EnableWindow(hLbox, TRUE);
   SendMessage(hLbox, LB_SETCURSEL, 0, 0L);
   ChangeFilePart(szSetupInfPath, szSETUPINF);
   hLocalFont = ReadSetupInf(szFonts);
   ChangeFilePart(szSetupInfPath, szCONTROLINF);

   /* Change the display rect to include the instructions 
    * if called during setup
    */
   if (hSetup && !fSpoolerCalling) {
      RECT rTemp;

      GetWindowRect(hLbox, &rTemp);
      Orig.bottom -= rTemp.bottom;
      GetWindowRect(GetDlgItem(hDlg, PRN_INSTRUCT), &rTemp);
      Orig.bottom += rTemp.bottom;
   }

/*
** Update the dialogbox before a call to MoveWindow.  If someone does
** a rapid set of keystrokes which reach MoveWindow before everything
** is initially painted, the initial portion of the dialogbox is seen
** as valid and never drawn
*/
   UpdateWindow(hDlg);
   SetWindowPos(hDlg, NULL, 0, 0,
		    Orig.right - Orig.left,
		    Orig.bottom - Orig.top,
		    SWP_NOMOVE|SWP_NOZORDER);
   rAddRect.left = Orig.left;
   rAddRect.right = Orig.right;
   rAddRect.bottom = Orig.bottom;
   ScreenToClient(hDlg, (LPPOINT)&rAddRect.left);
   ScreenToClient(hDlg, (LPPOINT)&rAddRect.right);
   InvalidateRect(hDlg, &rAddRect, FALSE);

   EnableWindow(GetDlgItem(hDlg, PRN_ADD), FALSE);
   EnableWindow(GetDlgItem(hDlg, PRN_INSTALL), TRUE);
   PostMessage(hDlg, WM_NEXTDLGCTL, hLbox, 1L);
   UpdateWindow(hDlg);
   HourGlass(FALSE);
}


STATIC VOID NEAR PASCAL RemovePrn(HWND hDlg)
{
   HANDLE hPrnInfo;
   PRNINFO *pPrnInfo;
   BOOL bRemove;
   char szSelectedPrn[PATHMAX];

   nSelPrn = (short)SendMessage(hListPrinter, LB_GETCURSEL, 0, 0L);
   SendMessage(hListPrinter, LB_GETTEXT, nSelPrn,
	 (LONG)(LPSTR)szSelectedPrn);
   if (!(hPrnInfo=GetPrnInfo(hListPrinter, nSelPrn)))
   {
      MyMessageBox(hDlg, INITS, INITS+1, MB_OK|MB_ICONINFORMATION);
      return;
   }
   pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);

   bRemove = RemoveMsgBox(hDlg,
	 (LPSTR)pPrnInfo+pPrnInfo->wNameOffset, REMOVEMSG_PRN);
   if (!bRemove)
      goto Error1_1;

   DeletePrn(hListPrinter, nSelPrn);

   // if this is the last occurance of this printer on this port
   // tell the printer driver to remove itself

   if ((int)SendMessage(hListPrinter, LB_FINDSTRING, -1,
	 (LONG)(LPSTR)szSelectedPrn) < 0) {
       // notify the driver that it is being removed
       DevInstall(hDlg, pPrnInfo->szDriver,
	     (LPSTR)pPrnInfo+pPrnInfo->wNameOffset,
	     (LPSTR)pPrnInfo+pPrnInfo->wPortOffset, NULL);
   }

   if ((short)SendMessage(hListPrinter, LB_GETCOUNT, 0, 0L))
   {
      if (nSelPrn > 0)
	 nSelPrn--;
      SendMessage(hListPrinter, LB_SETCURSEL, nSelPrn, 0L);
   }
   else
   {  /* No Printers */
      PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg,IDOK),1L);
      EnableWindow(GetDlgItem(hDlg, PRN_CONFIGURE), FALSE);
      EnableWindow(GetDlgItem(hDlg, PRN_SETUP), FALSE);
      EnableWindow(GetDlgItem(hDlg, PRN_REMOVE), FALSE);
      EnableWindow(GetDlgItem(hDlg, PRN_DEFAULT2), FALSE);
      SetNoSystemPrinter(hDlg);
   }

   CancelToClose(hDlg);

Error1_1:
   LocalUnlock(hPrnInfo);
   LocalFree(hPrnInfo);
}


/*****************************************************/
/******************** public functions ***************/
/*****************************************************/

VOID FAR PASCAL MySetDefID(HWND hDlg, WORD wID)
{
  HWND hFocus;
  char szClassName[10];
  WORD wButtonStyle;

  /* Check if this is a button class control
   */
  szClassName[sizeof(szClassName)-1] = '\0';
  GetClassName(hFocus=GetFocus(), szClassName, sizeof(szClassName)-1);
  if (!lstrcmpi(szClassName, szButton))
    {
      /* Now check if it is a PUSHBUTTON or DEFPUSHBUTTON style
       * BUG: This is the same check USER makes in Windows 3.1
       */
      wButtonStyle = (WORD)(LOBYTE(LOWORD(GetWindowLong(hFocus, GWL_STYLE)))
	    & LOBYTE(~BS_LEFTTEXT));
      if (wButtonStyle==BS_PUSHBUTTON || wButtonStyle==BS_DEFPUSHBUTTON)
	  return;
    }

  SendMessage(hDlg, DM_SETDEFID, wID, 0L);
}


void FAR PASCAL SetNoSystemPrinter(HWND hDlg)
{
  char szTemp[PATHMAX];

  nDefPrn = -1;
  LoadString(hInst, PRN + 12, szTemp, sizeof(szTemp));
  SetDlgItemText(hDlg, PRN_DEFAULT, szTemp);
}


void FAR PASCAL DeletePrn(HWND hPrnList, int index)
{
  if (index < 0)
      index = (int)SendMessage(hPrnList, LB_GETCURSEL, 0, 0L);

  DeleteAtom(HIWORD(SendMessage(hPrnList, LB_GETITEMDATA, index, 0L)));
  SendMessage(hPrnList, LB_DELETESTRING, index, 0L);

  if (index == nDefPrn)
      SetNoSystemPrinter(GetParent(hPrnList));
  else if (index < nDefPrn)
      --nDefPrn;
}


int FAR PASCAL FindPrn(HWND hPrnList, PRNINFO *pPrnInfo)
{
  char szTemp[MAX_INF_LINE_LEN + PATHMAX];
  WORD wLen;
  int nItem, nTemp;

  wsprintf(szTemp, "%s%s%s", (LPSTR)pPrnInfo+pPrnInfo->wNameOffset,
	(LPSTR)szOnString, (LPSTR)pPrnInfo+pPrnInfo->wPortOffset);
  wLen = lstrlen(szTemp);

  nItem = -1;
  do
    {
      if ((nTemp=(int)SendMessage(hPrnList, LB_FINDSTRING, nItem,
	    (LONG)(LPSTR)szTemp)) <= nItem)
	  return(LB_ERR);
      nItem = nTemp;
    } while (*(PSTR)pPrnInfo+pPrnInfo->wNameOffset &&
	  (WORD)SendMessage(hPrnList, LB_GETTEXTLEN, nItem, 0L) != wLen) ;

  return(nItem);
}


int FAR PASCAL AddPrn(HWND hPrnList, PRNINFO *pPrnInfo)
{
  char szTemp[MAX_INF_LINE_LEN + PATHMAX];
  ATOM aDriver;
  unsigned char dns, tr;
  int nItem;

  if (!(aDriver=AddAtom(pPrnInfo->szDriver)))
      return(-1);

  wsprintf(szTemp, "%s%s%s", (LPSTR)pPrnInfo+pPrnInfo->wNameOffset,
	(LPSTR)szOnString, (LPSTR)pPrnInfo+pPrnInfo->wPortOffset);
  if ((nItem=(int)SendMessage(hPrnList, LB_ADDSTRING, 0, (LONG)(LPSTR)szTemp))
	== LB_ERR)
    {
      DeleteAtom(aDriver);
      return(-1);
    }

  dns = (unsigned char)((pPrnInfo->nDNS + COMPFACTOR - 1) / COMPFACTOR);
  tr  = (unsigned char)((pPrnInfo->nTR  + COMPFACTOR - 1) / COMPFACTOR);
  SendMessage(hPrnList, LB_SETITEMDATA, nItem, MAKELONG(dns<<8|tr, aDriver));
  SendMessage(hPrnList, LB_SETCURSEL, nItem, 0L);
  if (nItem <= nDefPrn)
      ++nDefPrn;
  return(nItem);
}


/* GetPrnInfo() creates a local PRNINFO object
 * by getting information out of the printer list
 */
HANDLE FAR PASCAL GetPrnInfo(HWND hPrnList, int index)
{
  WORD wSize;
  HANDLE hPrnInfo;
  PRNINFO *pPrnInfo;
  PSTR pEnd;
  DWORD dwItemData;

  if (index < 0)
      index = (int)SendMessage(hPrnList, LB_GETCURSEL, 0, 0L);

  if ((wSize=sizeof(PRNINFO)+(WORD)SendMessage(hPrnList, LB_GETTEXTLEN,
	index, 0L)+1) <= sizeof(PRNINFO) ||
	!(hPrnInfo=LocalAlloc(LMEM_MOVEABLE, wSize)))
      goto Error1;
  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);

  if (SendMessage(hPrnList, LB_GETTEXT, index,
	(LONG)(LPSTR)pPrnInfo+sizeof(PRNINFO)) < 0 ||
	!(pEnd = OFFSET(StrRStr((LPSTR)pPrnInfo+sizeof(PRNINFO),
	NULL, szOnString))))
      goto Error2;
  *pEnd = '\0';
  pPrnInfo->wNameOffset = sizeof(PRNINFO);
  pPrnInfo->wPortOffset = pEnd - (PSTR)pPrnInfo + lstrlen(szOnString);

  dwItemData = SendMessage(hPrnList, LB_GETITEMDATA, index, 0L);
  GetAtomName(HIWORD(dwItemData), pPrnInfo->szDriver,
	sizeof(pPrnInfo->szDriver));
  pPrnInfo->nDNS = COMPFACTOR * HIBYTE(LOWORD(dwItemData));
  pPrnInfo->nTR  = COMPFACTOR * LOBYTE(LOWORD(dwItemData));

  LocalUnlock(hPrnInfo);
  return(hPrnInfo);

Error2:
  LocalUnlock(hPrnInfo);
  LocalFree(hPrnInfo);
Error1:
  return(NULL);
}


void FAR PASCAL SetDefaultPrn(HWND hDlg)
{
  char szDef[140];
  HWND hPrnList;
  HANDLE hPrnInfo;
  PRNINFO *pPrnInfo;
  int nItem;

  hPrnList = GetDlgItem(hDlg, LBOX_PRINTER);
  nItem = (int)SendMessage(hPrnList, LB_GETCURSEL, 0, 0L);
  if (!(hPrnInfo=GetPrnInfo(hPrnList, nItem)))
      return;
  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);

  wsprintf(szDef, "%s%s%s", (LPSTR)pPrnInfo+pPrnInfo->wNameOffset,
           (LPSTR)szOnString, (LPSTR)pPrnInfo+pPrnInfo->wPortOffset);

  SetDlgItemText(hDlg, PRN_DEFAULT, szDef);
  nDefPrn = nItem;

  LocalUnlock(hPrnInfo);
  LocalFree(hPrnInfo);

}


void FAR PASCAL ChangeFilePart(LPSTR pFullPath, LPSTR pNewFile)
{
   LPSTR pOldFile;

   for(pOldFile=pFullPath; ; pFullPath=AnsiNext(pFullPath)) {
      switch(*pFullPath) {
      case ':':
      case '\\':
         pOldFile = pFullPath + 1;
         break;

      case '\0':
         goto FoundEnd;
      }
   }

FoundEnd:
   lstrcpy(pOldFile, pNewFile);
}


BOOL CALLBACK TimeoutDlg(HWND hDlg, unsigned message, WORD wParam, LONG lParam)
{
  BOOL bComm, bLpt, bNet;
  char szPort[PATHMAX];
  int num, port_sel;

  switch (message)
    {
      case WM_INITDIALOG:
	hwndTimeout = hDlg;

	GetProfileString(szWindows, szDosPrint, szNo, szPort, sizeof(szPort));
	CheckDlgButton(hDlg, PRN_DOSPRINT, lstrcmpi(szPort,  szYes));

	if (hSetup)
	    PostMessage(hSetup, CP_SETUPHELP, CPHELP_CONFIGIN, 0L);

	if (!FillPorts(hDlg))
	  {
	    EndDialog(hDlg, -1);
	    break;
	  }
	PostMessage(hDlg, WM_COMMAND, PRN_PORTS,
	      MAKELONG(GetDlgItem(hDlg, PRN_PORTS), LBN_SELCHANGE));
	break;

      case WM_DESTROY:
	hwndTimeout = NULL;

	if (hSetup)
	    PostMessage(hSetup, CP_SETUPHELP, CPHELP_CONFIGOUT, 0L);
	break;

      case WM_COMMAND:
	switch(wParam)
	  {
	    case IDD_HELP:
	      goto DoHelp;

	    case PRN_NETWORK:
	      GetSelectedPort(GetDlgItem(hDlg, PRN_PORTS), -1, szPort);
	      szPort[5] = '\0';
	      DoNetworkConnects(hDlg, szPort);
	      break;

	    case PRN_RESET:
reselect_port:
	      port_sel = (short)SendDlgItemMessage(hDlg, PRN_PORTS,
		    LB_GETCURSEL, 0, 0L);
	      FillPorts(hDlg);
	      SendDlgItemMessage(hDlg, PRN_PORTS, LB_SETCURSEL,port_sel,0L);
	      PostMessage(hDlg, WM_COMMAND, PRN_PORTS,
		    MAKELONG(GetDlgItem(hDlg, PRN_PORTS), LBN_SELCHANGE));
	      break;

	    case IDOK:
	      {
		WORD wErrMsg;
PushOK:
		if ((wErrMsg=SetPrnPort(hDlg)) != 0xffff)
		  {
		    MyMessageBox(hDlg, wErrMsg, INITS+1,
			  MB_OK|MB_ICONINFORMATION);
		    break;
		  }

		WriteProfileString(szWindows, szDosPrint,
		      IsDlgButtonChecked(hDlg, PRN_DOSPRINT) ? szNo : szYes);

		/* force GDI to reread the ports section
		 */
		GetSpoolJob(CP_REINIT, 0L);
	      }
	    /* Fall through */
	    case IDCANCEL:
	      EndDialog(hDlg, wParam);
	      break;

	    case PRN_SETUP:
	      port_sel = GetSelectedPort(GetDlgItem(hDlg, PRN_PORTS),-1,szPort);

	      num = szPort[3] - '0';
	      if (num >= 1 && num <= 4)
		{
		  if (SetupCommPort(hDlg, num) == IDOK)
		      goto reselect_port;
		}
	      break;

	    case PRN_PORTS:
	      if (HIWORD(lParam) == LBN_DBLCLK)
		{
		  goto PushOK;
		}
	      else if (HIWORD(lParam) == LBN_SELCHANGE)
		{
		  GetSelectedPort(LOWORD(lParam), -1, szPort);
		  bComm = IsComm(szPort);
		  bLpt  = IsLpt(szPort);
                  bNet = (WNetGetCaps(WNNC_CONNECTION) & WNNC_CON_All)
			== WNNC_CON_All;
		  EnableWindow(GetDlgItem(hDlg, PRN_SETUP), bComm);
		  EnableWindow(GetDlgItem(hDlg, PRN_DNS), bLpt);
		  EnableWindow(GetDlgItem(hDlg, PRN_DNSTXT), bLpt);
		  EnableWindow(GetDlgItem(hDlg, PRN_TR), bComm || bLpt);
		  EnableWindow(GetDlgItem(hDlg, PRN_TRTXT), bComm || bLpt);
		  EnableWindow(GetDlgItem(hDlg, PRN_NETWORK), bLpt && bNet);
		}
	      break;

	    default:
	      return FALSE;
	  }
	return TRUE;

      default:
	if (message == wHelpMessage)
	  {
  DoHelp:
	    CPHelp(hDlg);
	    return TRUE;
	  }
	else
	    return FALSE;
    }

  return FALSE;
}


STATIC int NEAR PASCAL GetPrnIndex(HWND hListNewPrns, LPSTR lpszPrinter)
{
  WORD wPrinterLen;
  int nItem;

  wPrinterLen = lstrlen(lpszPrinter);
  nItem = -1;
  do
    {
      int nTemp;

      if ((nTemp=(int)SendMessage(hListNewPrns, LB_FINDSTRING, nItem,
	    (LONG)lpszPrinter)) <= nItem)
	  return(LB_ERR);

      nItem = nTemp;
    } while ((WORD)SendMessage(hListNewPrns, LB_GETTEXTLEN, nItem, 0L)
	  != wPrinterLen) ;

  return(nItem);
}


#ifdef DEBUG
#define DOSHOWWINDOW
#endif

STATIC VOID NEAR PASCAL DoAutoInstall(HWND hDlg)
{
   HANDLE hListNewPrns;

   if (!hAutoInstall && !fDoUpgrade) {
      if ((hSetup && !fSpoolerCalling) ||
	    !SendMessage(hListPrinter, LB_GETCOUNT, 0, 0L))
	 PostMessage(hDlg, WM_COMMAND, PRN_ADD, 0L);
      /* center and make visible */
      ShowWindow(hDlg, SHOW_OPENWINDOW);
      return;
   }

#ifdef DEBUG
   OutputDebugString("DoAutoInstall: szSetupDir=");
   OutputDebugString(szSetupDir);
   OutputDebugString("\r\n");
#endif

   SendMessage(hDlg, WM_COMMAND, PRN_ADD, 0L);

#ifdef DOSHOWWINDOW
   ShowWindow(hDlg, SHOW_OPENWINDOW);
   UpdateWindow(hDlg);
#endif

   hListNewPrns = GetDlgItem(hDlg, LBOX_ADDPRINTER);

   if (fDoUpgrade) {
      HANDLE hThisInfo;
      PRNINFO *pThisInfo;
      HWND hListPrinter, hTemp;
      int i, nNum, nItem;

      nNum = (int)SendMessage(hListPrinter=GetDlgItem(hDlg, LBOX_PRINTER),
	    LB_GETCOUNT, 0, 0L);
      /* BUG: HACK: Creating this window because InstallPrn won't install
       * files if it is a duplicate printer
       */
      if (!(hTemp=CreateWindow("listbox", szYes, LBS_SORT | WS_CHILD,
	    -100, -100, 10, 10, hDlg, LBOX_PRINTER, hInst, 0L)))
	 goto Error1;
      SetWindowPos(hTemp, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

      for (i=0; i<nNum; ++i)
      {
	 if (!(hThisInfo=GetPrnInfo(hListPrinter, i)))
	 {
Error1:
	    MyMessageBox(hDlg, INITS, INITS+1, MB_OK|MB_ICONINFORMATION);
	    break;
	 }
	 pThisInfo = (PRNINFO *)LocalLock(hThisInfo);

#ifdef DEBUG
	 OutputDebugString("DoAutoInstall: Upgrading: ");
	 OutputDebugString((LPSTR)pThisInfo+pThisInfo->wNameOffset);
	 OutputDebugString("\r\n");
#endif

	 if ((nItem=GetPrnIndex(hListNewPrns,
	       (LPSTR)pThisInfo+pThisInfo->wNameOffset)) < 0)
	    goto NextInstPrn;

	 SendMessage(hListNewPrns, LB_SETCURSEL, nItem, 0L);
	 SendMessage(hDlg, WM_COMMAND, PRN_INSTALL, 0L);

	 /* This indicates a printer has been added; it is assumed the
	  * new printer is selected
	  */
         if ((int)SendMessage(hListPrinter, LB_GETCOUNT, 0, 0L) > nNum)
	    DeletePrn(hListPrinter, -1);

NextInstPrn:
         LocalUnlock(hThisInfo);
         LocalFree(hThisInfo);
      }

      DestroyWindow(hTemp);
   }

   if (!hAutoInstall)
      goto Error2;

   if (!(lpszAutoInstall = GlobalLock(hAutoInstall)))
   {
      MyMessageBox(hDlg, INITS, INITS+1, MB_OK|MB_ICONINFORMATION);
      goto Error2;
   }

   for ( ; *lpszAutoInstall; lpszAutoInstall+=lstrlen(lpszAutoInstall)+1)
   {
      int nItem;

#ifdef DEBUG
      OutputDebugString("DoAutoInstall: AutoInstalling: ");
      OutputDebugString(lpszAutoInstall);
      OutputDebugString("\r\n");
#endif

      if ((nItem=GetPrnIndex(hListNewPrns, lpszAutoInstall)) < 0)
	 goto NextPrinter;
      lpszAutoInstall += lstrlen(lpszAutoInstall) + 1;

      SendMessage(hListNewPrns, LB_SETCURSEL, nItem, 0L);
      SendMessage(hDlg, WM_COMMAND, PRN_INSTALL, 0L);

      if (!*lpszAutoInstall)
	  break;

NextPrinter:
#ifdef DOSHOWWINDOW
      UpdateWindow(hDlg);
#endif
      ;
   }

   GlobalUnlock(hAutoInstall);

Error2:
   SendMessage(hDlg, WM_COMMAND, IDOK, 0L);
   lpszAutoInstall = NULL;
}


BOOL CALLBACK PrinterDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
   short fTemp;
   int temp, i;

   switch (message)
   {
      case WM_INITDIALOG:
         /* change cursor to hourglass */
         HourGlass(TRUE);

	 /* Set the Cancel button to Continue if during setup
	  */
	 if (hSetup && !fSpoolerCalling)
	     CancelToClose(hDlg);

	 /* Hide the Use Print Spooler button if called from Print Manager
	  * or from Setup
	  */
	 ShowWindow(GetDlgItem(hDlg, PRN_SPOOLER), hSetup ? SW_HIDE : SW_SHOW);
	 EnableWindow(GetDlgItem(hDlg, PRN_SPOOLER), !hSetup);

         ChangeFilePart(szSetupInfPath, szCONTROLINF);
         fTemp = InitConnect(hDlg);

         /* change cursor back to arrow */
         HourGlass(FALSE);

         if (! fTemp)
         {
            EndDialog(hDlg, NULL);
            break;                     /* ERROR EXIT */
         }

         // Record that this dialog is up and running.
         hwndMainPrnDlg = hDlg;

         DoAutoInstall(hDlg);

         break;

      case WM_DESTROY:
         FreeInfStringTables(GetDlgItem(hDlg, LBOX_ADDPRINTER));

         ChangeFilePart(szSetupInfPath, szSETUPINF);

	 for (i=(int)SendMessage(hListPrinter, LB_GETCOUNT, 0, 0L)-1; i>=0; --i)
	     DeleteAtom(HIWORD(SendMessage(hListPrinter, LB_GETITEMDATA,i,0L)));
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case IDD_HELP:
               goto DoHelp;

            case LBOX_PRINTER:
	       if (HIWORD(lParam) == LBN_DBLCLK) {
		  SetDefaultPrn(hDlg);
		  CancelToClose(hDlg);
	       }
               break;

            case PRN_ADD:
	       ListNewPrns(hDlg);
               break;

            case LBOX_ADDPRINTER:
               switch (HIWORD(lParam))
               {
                  case LBN_SETFOCUS:
                     SendMessage(hDlg, DM_SETDEFID, PRN_INSTALL, 0L);
                     break;

                  case LBN_KILLFOCUS:
		     MySetDefID(hDlg, IDOK);
		     break;

                  case LBN_DBLCLK:        /* If double click, install */
                     goto DblClkInstallIt;
                     break;

                  default:
                     return(FALSE);       /* didn't handle message */
                     break;
               }
               break;

            case PRN_INSTALL:
DblClkInstallIt:
	    {
	       HANDLE hPrnInfo;
	       PRNINFO *pPrnInfo;

               HourGlass(TRUE);
               if (hPrnInfo = InstallPrn(hDlg))
               {
		  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);
		  if (AddPrn(hListPrinter, pPrnInfo) >= 0)
		  {
		     if (hSetup)
		     {
			PostMessage(hSetup, CP_SETUPHELP, CPHELP_INSTALLED, 0L);
			PostMessage(hDlg, WM_NEXTDLGCTL,
			      GetDlgItem(hDlg, PRN_CONFIGURE), 1L);
		     }

		     // notify driver we have installed it
		     DevInstall(hDlg, pPrnInfo->szDriver,
			   (LPSTR)pPrnInfo+pPrnInfo->wNameOffset,
			   NULL, (LPSTR)pPrnInfo+pPrnInfo->wPortOffset);

		     EnableWindow(GetDlgItem(hDlg, PRN_CONFIGURE), TRUE);
		     EnableWindow(GetDlgItem(hDlg, PRN_SETUP),     TRUE);
		     EnableWindow(GetDlgItem(hDlg, PRN_REMOVE),    TRUE);
		     EnableWindow(GetDlgItem(hDlg, PRN_DEFAULT2),  TRUE);

		     // If it's the only printer, make it the default.
		     if ((int)SendMessage(hListPrinter, LB_GETCOUNT, 0, 0L)==1)
			SetDefaultPrn(hDlg);
		  }

		  LocalUnlock(hPrnInfo);
		  LocalFree(hPrnInfo);
               }
               HourGlass(FALSE);
	       CancelToClose(hDlg);
               break;
	    }

            case PRN_DEFAULT2:
	       SetDefaultPrn(hDlg);
	       CancelToClose(hDlg);
               break;

            case PRN_CONFIGURE:
	       DoDialogBoxParam(DLG_CONFIGURE, hDlg, TimeoutDlg,
		     IDH_DLG_CONFIGURE, 0L);
	       if (hSetup)
		   PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDOK), 1L);
	       CancelToClose(hDlg);
               break;

            case PRN_REMOVE:
	       RemovePrn(hDlg);
	       break;

            case IDOK:
            case IDCANCEL:
               HourGlass(TRUE);
               temp = WritePrinterSettings(hDlg);
               HourGlass(FALSE);

               if (!temp && !lpszAutoInstall)
                  break;

               if (hLocalFont)
                  LocalFree(hLocalFont);

               wFontHeight = 0;            /* Clear out global variable */
               EndDialog(hDlg, TRUE);
               hwndMainPrnDlg = 0;         // Dialog is finished with.
               break;

            case PRN_SETUP:
               SetupPrn(hDlg);
	       CancelToClose(hDlg);
               break;

	    case PRN_SPOOLER:
	       CancelToClose(hDlg);
	       break;
         }
         break;

      default:
         if (message == wHelpMessage)
         {
DoHelp:
            CPHelp(hDlg);
            return(TRUE);
         }
         else
            return(FALSE);

         break;
   }

   return(TRUE);
}


short FAR PASCAL FillLBWithPorts(HWND hLB, WORD wFlags)
{
  PSTR pLocalBuf;
  PSTR pszItem;                          /* pointer into buffer */
  short num_ports = 0;                       /* Number of strings added */
  BOOL bSendIt;
  WORD wAddMsg;
  char szBuf[100];
  char szDesc[64];
  int i;
  WORD w;

  pLocalBuf = (PSTR)LocalAlloc(LMEM_FIXED, 32*MAX_PRINTERS+1);
  if (!pLocalBuf)
      return(FALSE);                            /* ERROR EXIT */

/* get enumeration of ports */
  GetProfileString(szPorts, NULL, MYNUL, pLocalBuf, 32*MAX_PRINTERS);

  if (!(*pLocalBuf))
    {                          /* if no ports found */
      LocalFree((HANDLE)pLocalBuf);
      return(FALSE);                               /* ERROR EXIT */
    }

  wAddMsg = (wFlags & CBPORT) ? CB_ADDSTRING : LB_ADDSTRING;

  pszItem = pLocalBuf;
  while(*pszItem)                              /* while not eolist */
    {
      if (IsComm(pszItem) && (wFlags & COMPORTS))
          bSendIt = TRUE;
      else if (IsLpt(pszItem) && (wFlags & LPTPORTS))
          bSendIt = TRUE;
      else if (wFlags & OTHERPORTS)
          bSendIt = TRUE;
      else
          bSendIt = FALSE;

      if (bSendIt)
        {
          if (wFlags & FANCY) {
		if (IsLpt(pszItem) || IsComm(pszItem)) {

		  	i = sizeof(szDesc);

		  	w = WNetGetConnection(pszItem, szDesc, &i);

			// support ports in error state or disconnected
			
			if ((w != WN_SUCCESS) && 
			    (w != WN_CONNECTION_CLOSED) && 
			    (w != WN_DEVICE_ERROR)) {

				if (IsComm(pszItem)) {

					w = HIWORD(EscapeCommFunction(pszItem[3] - '1', GETBASEIRQ));

					if (w != -1)
						i = IE_OPEN;
					else
						i = 0;

	    			} else {

					i = OpenComm(pszItem, 1, 1);
					if (i >= 0) {
						CloseComm(i);
						i = IE_OPEN;
					}
				}

				if (i == IE_OPEN)
					LoadString (hInst, PRN + 1, szDesc, sizeof(szDesc));
				else
					LoadString (hInst, PRN + 2, szDesc, sizeof(szDesc));
			}
		} else
			szDesc[0] = 0;

		wsprintf(szBuf, "%s\t%s", (LPSTR)pszItem, (LPSTR)szDesc);
	  } else
	  	lstrcpy(szBuf, pszItem);

          SendMessage(hLB, wAddMsg, NULL, (LONG)(LPSTR)szBuf);
          num_ports++;
        }
      while(*pszItem++)                         /* advance to next port */
          ;
    }
  LocalFree((HANDLE)pLocalBuf);
  return(num_ports);
}

