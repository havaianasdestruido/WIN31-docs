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

#include "cutout.h"
#define USECOMM
#define WIN31
#include "control.h"
#include "spool.h"
#include "cpsetup.h"
#define USE_OEMINF_DEFS
#include "oeminf.h"
#include "drivinit.h"


/*****************************************************/
/******************** defines ************************/
/*****************************************************/

#define STATIC static

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#endif

#define OBJECT_SIZE     1024
#define MAX_PORTS MAXPORT

#define PRNINDEX 	0
#define PORTINDEX 	1
#define DRVINDEX 	2
#define DNSINDEX 	3
#define TRINDEX  	4

typedef struct tagADDPRNS
  {
    DWORD dwMem;
    HWND hLB;
    LPSTR pszInfFile;
  } ADDPRNS ;


/*****************************************************/
/******************** declarations *******************/
/*****************************************************/

char szCRC[] = "CRC";
char szPrinterPorts[] = "PrinterPorts";
char szDevice[] = "device";
char szYes[] = "yes";
char szNo[] = "no";
char szSpooler[] = "spooler";
char szOEMSetup[] = "oemsetup.inf";

/*****************************************************/
/******************** external declarations **********/
/*****************************************************/

extern HWND hSetup;                        /* non-zero if under Setup */
extern HANDLE hAutoInstall;
extern BOOL fDoUpgrade;
extern char szSetupDir[PATHMAX];
extern char szSetupInfPath[PATHMAX];
extern char szSETUPINF[];
extern char szComma[];
extern RECT Orig;

extern RECT rAddRect;

extern char szDotDrv[];

extern char szDirOfSrc[PATHMAX];                /* Directory for File copy */
extern short nDefaultDNS;
extern short nDefaultTR;

extern short nDefPrn;                    /* Current index to Default Printer */

extern char cPortList[MAX_PORTS * 40];     /* Port list from GetProfileString */
extern PSTR pszPorts[MAX_PORTS];          /* Pointers into cPortList */
extern short nPorts;                       /* # of ports */

extern HWND hListPrinter;
extern HANDLE hLocalFont;

extern BOOL bSpooler;

extern HANDLE hUnlistedObject;
extern BOOL bFindOEM;

/*****************************************************/
/******************** function declarations **********/
/*****************************************************/

void FAR PASCAL SetDefaultPrn(HWND hDlg);
void FAR PASCAL SetNoSystemPrinter(HWND hDlg);
BOOL FAR PASCAL IsDriveReady(LPSTR lpszPath);

BOOL CALLBACK AddFileDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam);
BOOL FAR PASCAL GetDataString(HWND hCB, int nCurrent, LPSTR pszString);


/*****************************************************/
/******************** private functions **************/
/*****************************************************/


HANDLE NEAR PASCAL LoadCurrentDriver(HWND hDlg, LPSTR lpszExtName)
{
  char szExtName[PATHMAX];
  OFSTRUCT OF;
  HANDLE hDriver;
  WORD wErrMsg;

  HourGlass(TRUE);

  // add the extension if necessary

  lstrcpy(szExtName, lpszExtName);
  if (!(*strscan(szExtName, ".")))
      lstrcat(szExtName, szDotDrv);

  wErrMsg = PRN + 6;
  if (OpenFile(szExtName, &OF, OF_EXIST) < 0)
      goto PrintError;

  hDriver = LoadLibrary(OF.szPathName);

  HourGlass(FALSE);

  if (hDriver > 32)
  	return hDriver;

  if (hDriver == 0)                       /* Out of Memory */
      wErrMsg = PRN + 9;
  else
      wErrMsg = PRN + 8;
PrintError:
  MyMessageBox(hDlg, wErrMsg, INITS+1, MB_OK | MB_ICONINFORMATION,
	(LPSTR)szExtName);
  return NULL;
}


STATIC WORD NEAR PASCAL ChangeSpooler(HWND hDlg)
{
  if (!GetSpoolJob(CP_CHECKSPOOLER, 0L))
      return(PRN+11);

  // it is OK to change the spooler setting
  bSpooler = !bSpooler;
  WriteProfileString(szWindows, szSpooler, bSpooler ? szYes : szNo);
  GetSpoolJob(CP_REINIT, 0L);
  return -1;
}


/* FindPort - Given a string, return the index in the pszPorts array */

STATIC short NEAR PASCAL FindPort(LPSTR pszPort)
{
  short i;

  for (i = 0; i < nPorts; i++)
    {
      if (!lstrcmpi(pszPort, pszPorts[i]))
          return i;
    }

  return 0;	// first port (LPT1)
}


STATIC HANDLE NEAR PASCAL CPGetProfileString(LPSTR szSection, LPSTR szKey,
      LPSTR szDefault)
{
  WORD wSize, wTemp;
  HANDLE hLocal;

  for (wSize=512; ; wSize+=512)
    {
      if (!(hLocal=LocalAlloc(LMEM_MOVEABLE, wSize)))
	  break;
      wTemp = GetProfileString(szSection, szKey, szDefault,
	    LocalLock(hLocal), wSize);
      LocalUnlock(hLocal);

      if (wTemp < wSize-10)
	  break;
      LocalFree(hLocal);
    }

  return(hLocal);
}


/*****************************************************/
/******************** public functions ***************/
/*****************************************************/


BOOL FAR PASCAL SetupPrn(HWND hDlg)
{
  HANDLE hDriver;
  int ret;
  void (FAR PASCAL *lpfnModes)(HWND, WORD, LPSTR, LPSTR);
  int (FAR PASCAL *lpfnExtDriver) (HWND,HANDLE,LPSTR,LPSTR,LPSTR,
                                   LPSTR,LPSTR,WORD);
  char szName[33];
  char szPort[PATHMAX];	/* This can be a file name */

  HANDLE hPrnInfo;
  PRNINFO *pPrnInfo;
  BOOL bRet = FALSE;

  if (!(hPrnInfo=GetPrnInfo(GetDlgItem(hDlg, LBOX_PRINTER), -1)))
    {
      MyMessageBox(hDlg, INITS, INITS+1, MB_OK|MB_ICONINFORMATION);
      goto Error1;
    }
  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);

  if (!(hDriver=LoadCurrentDriver(hDlg, pPrnInfo->szDriver)))
      goto Error2;

  /* We need to make sure the buffers passed to DeviceMode are at least
   * 32 bytes so we don't GP fault on drivers that blindly copy 32 bytes
   * into their local buffers regardless of the actual number of bytes needed
   */
  StrCpyN(szName, (LPSTR)pPrnInfo+pPrnInfo->wNameOffset, sizeof(szName));
  StrCpyN(szPort, (LPSTR)pPrnInfo+pPrnInfo->wPortOffset, sizeof(szPort));

  /* First try to locate ExtDeviceMode function in driver */

  if ((lpfnExtDriver = GetProcAddress (hDriver, "EXTDEVICEMODE"))) {

     HourGlass (TRUE);
     if (hSetup)
         PostMessage(hSetup, CP_SETUPHELP, CPHELP_SETUPIN, 0L);

     ret = (*lpfnExtDriver) (hDlg,hDriver,NULL,
                             (LPSTR) szName, (LPSTR) szPort,
                             NULL,NULL,DM_PROMPT | DM_UPDATE);

     if (hSetup)
        PostMessage(hSetup, CP_SETUPHELP, CPHELP_SETUPOUT, MAKELONG(ret, 0));
     HourGlass (FALSE);

     if (ret < 0) {
   
        /* Error setting up printer */

        MyMessageBox (hDlg,INITS,INITS + 1,MB_OK | MB_ICONINFORMATION);
        goto Error3;
     }
     bRet = TRUE;
  } else {
     if (!(lpfnModes=GetProcAddress(hDriver, "DEVICEMODE"))) {

        MyMessageBox (hDlg,PRN + 8,INITS + 1,MB_OK | MB_ICONINFORMATION,
                      (LPSTR) pPrnInfo->szDriver);
        goto Error3;
     }

     HourGlass (TRUE);
     if (hSetup)
         PostMessage(hSetup, CP_SETUPHELP, CPHELP_SETUPIN, 0L);

     (*lpfnModes)(hDlg, hDriver, (LPSTR)szName, (LPSTR)szPort);

     if (hSetup)
        PostMessage(hSetup, CP_SETUPHELP, CPHELP_SETUPOUT, MAKELONG(ret, 0));
     HourGlass (FALSE);

     bRet = TRUE;
  }

Error3:
  FreeLibrary(hDriver);
Error2:
  LocalUnlock(hPrnInfo);
  LocalFree(hPrnInfo);
Error1:
  return(bRet);
}


// this calls the drivers DevInstall function so it can install/deinstall
// or move it's port configuration

BOOL FAR PASCAL DevInstall(HWND hDlg, LPSTR szDriverName, LPSTR szPrinterName,
      LPSTR szOldPort, LPSTR szNewPort)
{
  HANDLE hDriver;
  short (FAR PASCAL *lpfnDevInstall)(HWND, LPSTR, LPSTR, LPSTR);
  BOOL bRet = FALSE;

  if (!(hDriver=LoadCurrentDriver(hDlg, szDriverName)))
      goto Error1;

  if (!(lpfnDevInstall=GetProcAddress(hDriver, "DevInstall")))
      goto Error2;

  (*lpfnDevInstall)(hDlg, szPrinterName, szOldPort, szNewPort);

  bRet = TRUE;

Error2:
  FreeLibrary(hDriver);
Error1:
  return(bRet);
}


char szPscriptDisk[3] = "";

int FAR PASCAL GetPscriptDisk(LPSTR pszScan, LPSTR pData)
{
  int nDisk;
  char szDrv[20];

  GetDiskAndFile(pszScan, &nDisk, szDrv, sizeof(szDrv));
  if (!lstrcmpi(szDrv, "pscript.drv"))
    {
      *(int FAR *)pData = nDisk;
      pData[1] = ':';
      pData[2] = '\0';
      return(1);
    }
  return(0);
}


/* InitConnect
   This fills the two dialog boxes, associates the printers and ports,
   and highlights the current default printer.
   Returns TRUE iff everything's OK.
*/

BOOL FAR PASCAL InitConnect(HWND hDlg)
{
  char szTemp[PATHMAX];
  PSTR pch, pPrinters, pszSection;
  BOOL bPrinters, bNoPrinterPorts;
  int i;
  HANDLE hPrinters, hPrnInfo;
  PRNINFO *pPrnInfo;

  *szPscriptDisk = '\0';
  ReadSetupInfCB(PRINTER_SECTION, GetPscriptDisk, szPscriptDisk);

  /* This loads A: into szSetupDir if not during setup.
   */
  if (!hSetup && !hAutoInstall && !fDoUpgrade)
      LoadString(hInst, PRN + 13, szSetupDir, PATHMAX);
  lstrcpy(szDirOfSrc, szSetupDir);

/* Construct Port Arrays */
/* get enumeration of ports */
  GetProfileString(szPorts, NULL, MYNUL, cPortList, sizeof(cPortList));

  if (!cPortList[0])                             /* no ports! */
  {
      // try to create the ports section for them...

      WriteProfileString(szPorts, "LPT1:", MYNUL);

      if (MyMessageBox(hDlg, PRN+17, INITS+1,
	    MB_OKCANCEL|MB_DEFBUTTON2|MB_ICONEXCLAMATION) != IDOK)
         return(FALSE);                            /* ERROR EXIT */
  }

  hLocalFont = 0;

  for (nPorts = 0, pch = cPortList; *pch; nPorts++)
    {
      pszPorts[nPorts] = pch;
      while (*pch++)
        ;                         /* Advance to next LHS */
    }

/* get listbox handle */
  hListPrinter = GetDlgItem(hDlg, LBOX_PRINTER);

  nDefaultDNS = GetProfileInt(szWindows, "DeviceNotSelectedTimeout", 15);
  nDefaultTR = GetProfileInt(szWindows, "TransmissionRetryTimeout", 45);
/* PRINTERS */

/* get enumeration of device names */
  if (!(hPrinters=CPGetProfileString(pszSection=szPrinterPorts, NULL, szCRC)))
      goto Error1;
  pPrinters = LocalLock(hPrinters);

  if (bNoPrinterPorts = !lstrcmp(pPrinters, szCRC))
    {
      LocalUnlock(hPrinters);
      LocalFree(hPrinters);
      if (!(hPrinters=CPGetProfileString(pszSection=szDevices, NULL, szNull)))
	  goto Error1;
      pPrinters = LocalLock(hPrinters);
    }

  if (!(hPrnInfo=LocalAlloc(LMEM_MOVEABLE,
	sizeof(PRNINFO) + MAX_INF_LINE_LEN + PATHMAX + 1)))
      goto Error2;
  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);

  bPrinters = FALSE;
  /* for each printer */
  for ( ; *pPrinters; pPrinters+=lstrlen(pPrinters)+1)  /* while not eolist */
    {
      HANDLE hPorts;
      PSTR pPorts, pTemp;

      /* get RHS from win.ini */
      if (!(hPorts=CPGetProfileString(pszSection, pPrinters, szNull)))
	  goto Error3;
      pPorts = LocalLock(hPorts);

      /* null RHS = prn not installed
       */
      if (pTemp=OFFSET(StrChr(pPorts, ',')))
	  *pTemp++ = '\0';
      StripBlanks(pPorts);
      if (!*pPorts)
	  continue;
      bPrinters = TRUE;                    /* at least 1 non-null RHS */

      lstrcpy(pPrnInfo->szDriver, pPorts);
      pPrnInfo->wNameOffset = sizeof(PRNINFO);
      lstrcpy((LPSTR)pPrnInfo+pPrnInfo->wNameOffset, pPrinters);
      pPrnInfo->wPortOffset = sizeof(PRNINFO) + lstrlen(pPrinters) + 1;

      /* for each port */
      do
	{
	  if (pTemp)
	    {
	      if (pTemp = OFFSET(StrChr(pPorts=pTemp, ',')))
		  *pTemp++ = '\0';
	      StripBlanks(pPorts);
	    }
	  else
	      pPorts = pszPorts[0];
	  lstrcpy((LPSTR)pPrnInfo+pPrnInfo->wPortOffset, pPorts);

	  pPrnInfo->nDNS = nDefaultDNS;
	  pPrnInfo->nTR  = nDefaultTR ;
	  if (!bNoPrinterPorts && pTemp)
	    {
	      if (pTemp = OFFSET(StrChr(pPorts=pTemp, ',')))
		  *pTemp++ = '\0';
	      StripBlanks(pPorts);
	      pPrnInfo->nDNS = myatoi(pPorts);

	      if (pTemp)
		{
		  if (pTemp = OFFSET(StrChr(pPorts=pTemp, ',')))
		      *pTemp++ = '\0';
		  StripBlanks(pPorts);
		  pPrnInfo->nTR = myatoi(pPorts);
		}
	    }
	      
	  if (FindPrn(hListPrinter, pPrnInfo) < 0)
	      AddPrn(hListPrinter, pPrnInfo);
	}
      while (pTemp) ;

      LocalUnlock(hPorts);
      LocalFree(hPorts);
    }

  LocalUnlock(hPrnInfo);
  LocalFree(hPrnInfo);
  LocalUnlock(hPrinters);
  LocalFree(hPrinters);

  if (!bPrinters) {		/* if no devices found */

      EnableWindow(GetDlgItem(hDlg, PRN_CONFIGURE), FALSE);
      EnableWindow(GetDlgItem(hDlg, PRN_SETUP), FALSE);
      EnableWindow(GetDlgItem(hDlg, PRN_REMOVE), FALSE);
      EnableWindow(GetDlgItem(hDlg, PRN_DEFAULT2), FALSE);

NoSystemPrinter:
      SetNoSystemPrinter(hDlg);
      SendMessage(hListPrinter, LB_SETCURSEL, 0, 0L);

  } else {
      char szTemp[MAX_INF_LINE_LEN + PATHMAX];
      LPSTR lpszDriver, lpszPort;
      int nNumPrinters;

      // find the default (system) printer
      GetProfileString(szWindows, szDevice, MYNUL, szTemp, sizeof(szTemp));

      if (!(lpszDriver=StrChr(szTemp, ',')) ||
	    !(lpszPort=StrChr(lpszDriver+1, ',')))
	  goto NoSystemPrinter;

      *lpszDriver++ = 0;
      *lpszPort++ = 0;
      StripBlanks(szTemp);
      StripBlanks(lpszDriver);
      StripBlanks(lpszPort);

      nNumPrinters = (int)SendMessage(hListPrinter, LB_GETCOUNT, 0, 0L);
      for (i=0; i<nNumPrinters; ++i)
	{
	  BOOL bSame;

	  if (!(hPrnInfo=GetPrnInfo(hListPrinter, i)))
	      goto NoSystemPrinter;
	  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);

	  bSame = !lstrcmpi(szTemp, (LPSTR)pPrnInfo+pPrnInfo->wNameOffset)
		&& !lstrcmpi(lpszDriver, pPrnInfo->szDriver)
		&& !lstrcmpi(lpszPort, (LPSTR)pPrnInfo+pPrnInfo->wPortOffset);
	  LocalUnlock(hPrnInfo);
	  LocalFree(hPrnInfo);

          if (bSame)
	    {
	      SendMessage(hListPrinter, LB_SETCURSEL, i, 0L);
	      SetDefaultPrn(hDlg);
              break;
	    }
	}
  }

  GetProfileString(szWindows, szSpooler, szNo, szTemp, sizeof(szTemp));
  bSpooler = !lstrcmpi(szTemp,  szYes);
  CheckDlgButton(hDlg, PRN_SPOOLER, bSpooler);

  GetWindowRect(GetDlgItem(hDlg, PRN_ADDPRNSTRING), &rAddRect);
  GetWindowRect(hDlg, &Orig);
  MoveWindow(hDlg, Orig.left, Orig.top, Orig.right - Orig.left,
                                              rAddRect.top - Orig.top, FALSE);

  // to keep the focus from going to these guys when hidden

  EnableWindow(GetDlgItem(hDlg, LBOX_ADDPRINTER), FALSE);
  EnableWindow(GetDlgItem(hDlg, PRN_INSTALL), FALSE);

  return TRUE;

Error3:
  LocalUnlock(hPrnInfo);
  LocalFree(hPrnInfo);
Error2:
  LocalUnlock(hPrinters);
  LocalFree(hPrinters);
Error1:
  MyMessageBox(hDlg, INITS, INITS+1, MB_OK|MB_ICONINFORMATION);
  return(FALSE);
}

/*
   This routine looks at what the user has set in the two listboxes and goes
   off to properly munge WIN.INI.
*/

BOOL FAR PASCAL WritePrinterSettings(HWND hDlg)
{
  int Index;                      /* into printer listboxes */
  short nNumPrinters;
  char szDefPrn[200];
  PSTR pPrtsBeg, pPrtsCur;
  PSTR pDevsBeg, pDevsCur;
  int nPrtsLen=2*PATHMAX, nDevsLen=2*PATHMAX;
  HANDLE hPrnInfo;
  PRNINFO *pPrnInfo;
  WORD wErrMsg = INITS;

  if (!(pPrtsBeg=(PSTR)LocalAlloc(LMEM_FIXED, nPrtsLen)))
    {
      ErrMemDlg(hDlg);
      goto Error1;
    }
  if (!(pDevsBeg=(PSTR)LocalAlloc(LMEM_FIXED, nDevsLen)))
    {
      ErrMemDlg(hDlg);
      goto Error2;
    }

  if (bSpooler != (BOOL)IsDlgButtonChecked(hDlg, PRN_SPOOLER))
    {
      if ((wErrMsg=ChangeSpooler(hDlg)) != -1)
	{
	  PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, PRN_SPOOLER), 1L);
	  goto Error3;
	}
    }
  wErrMsg = INITS;

  // we send the CP_REINIT message to GDI below

  /* clear out the PrinterPorts, and Devices sections,
   * plus the default printer
   */
  WriteProfileString(szPrinterPorts, NULL, NULL);
  WriteProfileString(szDevices, NULL, NULL);
  WriteProfileString(szWindows, szDevice, NULL);

  nNumPrinters = (int)SendDlgItemMessage(hDlg, LBOX_PRINTER, LB_GETCOUNT, 0,0L);
  if (nNumPrinters > 0)
    {
      if (!(hPrnInfo=GetPrnInfo(hListPrinter, 0)))
	  goto Error3;
      pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);
    }

  for (Index=0; Index<nNumPrinters; )
    {
      char szName[MAX_INF_LINE_LEN];
      LPSTR pDrvExt;

      if ((pDrvExt=StrChr(pPrnInfo->szDriver, '.')))
	  *pDrvExt = '\0';

      lstrcpy(szName, (LPSTR)pPrnInfo+pPrnInfo->wNameOffset);
      lstrcpy(pPrtsBeg, pPrnInfo->szDriver);
      lstrcpy(pDevsBeg, pPrtsBeg);
      pPrtsCur = pPrtsBeg + lstrlen(pPrtsBeg);
      pDevsCur = pDevsBeg + (pPrtsCur - pPrtsBeg);

      /* for each associated port (check if next entry uses same prn)    */
      /* This will only work if the box is sorted!  This eliminates      */
      /* keeping the default printer as the first entry in the list box. */
      do
	{
	  if (pPrtsCur-pPrtsBeg > nPrtsLen-PATHMAX)
	    {
	      if (!(pPrtsCur=(PSTR)LocalReAlloc((HANDLE)pPrtsBeg,
		    nPrtsLen+=PATHMAX, LMEM_MOVEABLE)))
		{
		  ErrMemDlg(hDlg);
		  goto Error3;
		}
	      pPrtsBeg = pPrtsCur;
	      pPrtsCur += lstrlen(pPrtsBeg);
	    }

	  if (pDevsCur-pDevsBeg > nDevsLen-PATHMAX)
	    {
	      if (!(pDevsCur=(PSTR)LocalReAlloc((HANDLE)pDevsBeg,
		    nDevsLen+=PATHMAX, LMEM_MOVEABLE)))
		{
		  ErrMemDlg(hDlg);
		  goto Error3;
		}
	      pDevsBeg = pDevsCur;
	      pDevsCur += lstrlen(pDevsBeg);
	    }

	  /* add to RHS for [devices] and [PrinterPorts] section */
          wsprintf(pPrtsCur, ",%s,%d,%d", (LPSTR)pPrnInfo+pPrnInfo->wPortOffset,
		pPrnInfo->nDNS, pPrnInfo->nTR);
	  pPrtsCur += lstrlen(pPrtsCur);
          wsprintf(pDevsCur, ",%s", (LPSTR)pPrnInfo+pPrnInfo->wPortOffset);
	  pDevsCur += lstrlen(pDevsCur);

          if (Index == nDefPrn)
	    {	/* write default printer */
	      if ((pDrvExt=StrChr(pPrnInfo->szDriver, '.')))
		  *pDrvExt = '\0';

              wsprintf(szDefPrn, "%s,%s,%s", (LPSTR)szName,
		    (LPSTR)pPrnInfo->szDriver,
		    (LPSTR)pPrnInfo+pPrnInfo->wPortOffset);
              WriteProfileString(szWindows, szDevice, szDefPrn);
	    }

	  LocalUnlock(hPrnInfo);
	  LocalFree(hPrnInfo);

          if (++Index >= nNumPrinters)
	      break;

          if (!(hPrnInfo=GetPrnInfo(hListPrinter, Index)))
              goto Error3;
	  pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);
	} while (!lstrcmp(szName, (LPSTR)pPrnInfo+pPrnInfo->wNameOffset));

      /* write to RHS with "driver {,ports,DNS,TR}" */
      WriteProfileString(szPrinterPorts, szName, pPrtsBeg);

      /* write to RHS with "driver {,ports}" */
      WriteProfileString(szDevices, szName, pDevsBeg);
    }

  SendWinIniChange(WININIDEVICES);
  SendWinIniChange(WININIWINDOWS);
  GetSpoolJob(CP_REINIT, 0L);		// force GDI to reread the ports section

  wErrMsg = -1;

Error3:
  LocalFree((HANDLE)pDevsBeg);
Error2:
  LocalFree((HANDLE)pPrtsBeg);
Error1:
  if (wErrMsg == -1)
      return(TRUE);
  else
    {
      MyMessageBox(hDlg, wErrMsg, INITS+1, MB_OK|MB_ICONINFORMATION);
      return(FALSE);
    }
}

int FAR PASCAL FillMemAndLB(LPSTR pszScan, ADDPRNS FAR *pData)
{
  char szNameLine[MAX_INF_LINE_LEN];
  char szName[MAX_INF_LINE_LEN];
  char szName1[MAX_INF_LINE_LEN];
  DWORD dwTemp;
  WORD wIndex, wOffset;
  LPSTR pszEnd, pszName;

  // Get string name for list box.
  lstrcpy(szNameLine, pszScan);
  if (!(pszName=StrChr(szNameLine, '"')))
      return(NULL);
  if (!*(pszEnd=CpyToChr(szName, ++pszName, '"', sizeof(szName))))
      return(NULL);
  lstrcpy(pszName, pszEnd);

  if ((wIndex=(WORD)SendMessage(pData->hLB, LB_ADDSTRING, 0,
	(LONG)(LPSTR)szName)) == LB_ERR)
      return(PRN+3);

  // Only retain the new string if it has not already been added.
  if (*pData->pszInfFile &&
	(SendMessage(pData->hLB, LB_GETTEXT, wIndex-1, (LONG)(LPSTR)szName1)
	!=LB_ERR && !lstrcmpi(szName, szName1)) ||
	(SendMessage(pData->hLB, LB_GETTEXT, wIndex+1, (LONG)(LPSTR)szName1)
	!=LB_ERR && !lstrcmpi(szName, szName1)))
    {
      SendMessage(pData->hLB, LB_DELETESTRING, wIndex, 0L);
      return(NULL);
    }

  wOffset = LOWORD(pData->dwMem);
  if (!(dwTemp=AddStringToObject(pData->dwMem, szNameLine, ASO_GLOBAL)) ||
	!(dwTemp=AddStringToObject(dwTemp, pData->pszInfFile, ASO_GLOBAL)))
    {
      SendMessage(pData->hLB, LB_DELETESTRING, wIndex, 0L);
      return(PRN+3);
    }
  SendMessage(pData->hLB, LB_SETITEMDATA, wIndex, MAKELONG(wOffset, HIWORD(dwTemp)));
  pData->dwMem = dwTemp;
  return(NULL);
}


short FAR PASCAL FillPrinterLB(HANDLE hLB, BOOL bSrchForOEMs)
{
   ADDPRNS apData;
   WORD wErrMsg;

#ifdef READOEMINF
   LPSTR pszTemp;
   char szStoreSetup[PATHMAX];      // Copy of szSetupInfPath string.
   FCB fcbInfSearch;
   BOOL bFoundInf, bFirstTime = TRUE;
#endif

   // Process current .inf file.  Then loop through all oem*.inf files in the
   // same fashion.  Restore the original .inf file when finished.

   // Clear the list box.
   SendMessage(hLB, LB_RESETCONTENT, 0, 0L);

   apData.pszInfFile = szNull;

#ifdef READOEMINF
   // Save szSetupInfPath.
   lstrcpy(szStoreSetup, szSetupInfPath);

   // Process all the oem*.inf files.
   while (1)
   {
#endif
      apData.dwMem = 0L;
      apData.hLB = hLB;

      if ((wErrMsg = ReadSetupInfCB(PRINTER_SECTION, FillMemAndLB, &apData))
#ifdef READOEMINF
	    && bFirstTime)
#else
	    )
#endif
	  return(-wErrMsg);

      // ReAlloc to just the required size
      if (HIWORD(apData.dwMem))
	  AddStringToObject(apData.dwMem, NULL, ASO_GLOBAL | ASO_COMPACT);

#ifdef READOEMINF
      // Get ready to process next .inf file.
      if (bFirstTime)
      {
         // If OEMInfDosFindFirst() found an .inf file, process it.
         bFirstTime = FALSE;

	 // Return if we shouldn't look for OEM files
	 if (!bSrchForOEMs)
	     break;

	 // Where should we look for other oem*.inf files?
	 lstrcpy(szSetupInfPath, szSharedDir);
	 pszTemp = BackslashTerm(szSetupInfPath) - 1;

	 // Append "\\oem*.inf" to source file search specification.
	 // N.b., we depend on pszTemp[0] being '\\'
	 lstrcpy((LPSTR)pszTemp, (LPSTR)OEM_STAR_DOT_INF);

	 // Are there any oem*.inf files to process?
	 bFoundInf = OEMInfDosFindFirst(& fcbInfSearch, szSetupInfPath,
	       ATTR_ALL_FILES);
      }
      else
         // Look for the next .inf file.
         bFoundInf = OEMInfDosFindNext(& fcbInfSearch);

      if (!bFoundInf)
	 break;

      // Replace the wildcard file specification with the file name of
      // the new .inf file.
      lstrcpy((pszTemp + 1), fcbInfSearch.szName);

      apData.pszInfFile = pszTemp+1;
   }

   // Restore the original source .inf file name.
   lstrcpy(szSetupInfPath, szStoreSetup);
#endif

   // Explicitly send the free local heap space used by ReadSetupInf() back
   // into the global memory pool.
   LocalShrink(0, 0);

   return((short)SendMessage(hLB, LB_GETCOUNT, 0, 0L));
}


VOID FAR FreeInfStringTables(HWND hLB)
{
   WORD i, wNumEntries;
   DWORD dwStringObject;
   HANDLE hStringObject;
   WORD wOffset;

   // Get number of drivers in the list box.
   wNumEntries = (WORD)SendMessage(hLB, LB_GETCOUNT, 0, 0);

   // Get each item's string table object.  If the string's offset is 0 and
   // its global handle is not NULL, free the global handle.

   for (i = 0; i < wNumEntries; i++)
   {
      // Get the string table object's handle and offset.
      dwStringObject = (DWORD)SendMessage(hLB, LB_GETITEMDATA, i, 0);
      hStringObject = HIWORD(dwStringObject);

      // Check the handle.
      if (hStringObject != NULL)
      {
         wOffset = LOWORD(dwStringObject);

         // Is the the first string in its table?
         if (wOffset == 0)
            GlobalFree(hStringObject);
      }
   }
}


BOOL NEAR PASCAL MakeDrvLine(LPSTR szFilePath, LPSTR szFileName,
      ADDPRNS FAR *papData)
{
  char szDesc[256];         /* Listbox entry */
  char szFileDesc[120];     /* Description from .EXE header */
  BUFTYPE BufType;          /* Buffer to receive .EXE header info */
  LPSTR pColon;
  int i;

  for (i=0; GetDataString(papData->hLB, i, szDesc); ++i)
    {
      GetDiskAndFile(szDesc, &nDisk, szFileDesc, sizeof(szFileDesc));
      if (!lstrcmpi(szFileName, szFileDesc))
	  return(TRUE);
    }

  lstrcpy(BufType.name, szFilePath);

  /* Get .EXE header information and
   * Check for DDRV indicating printer driver in description
   */
  if (!IsNewExe(&BufType) || StrCmpN(BufType.desc,"DDRV ", 5))
      return(FALSE);

  /* Construct listbox entry */

  lstrcpy(szFileDesc, &(BufType.desc[5]));
  if (pColon=StrChr(szFileDesc, ':'))
      *pColon++ = '\0';
  else
      pColon = szNull;
  wsprintf(szDesc, "%s,\"%s\",\"%s\"", (LPSTR)szFileName,
	(LPSTR)szFileDesc, (LPSTR)pColon);

  return(!FillMemAndLB(szDesc, papData));
}


BOOL NEAR PASCAL MakeWpdLine(LPSTR szFilePath, LPSTR szFileName,
      ADDPRNS FAR *papData)
{
  OFSTRUCT of;
  char szDesc[128];
  struct
    {
      long	cap_loc;
      int	cap_len;
      long	dir_loc;
      int	dir_len;
      long	pss_loc;
      int	pss_len;
    } header ;
  struct
    {
      int	nVer;
      char	szDesc[34];
    } VerAndDesc;
  int fh;
  BOOL bRet = FALSE;

  if( (fh = LZOpenFile(szFilePath, &of, OF_READ|OF_SHARE_DENY_NONE)) == -1 )
      goto Error1;

  if (LZRead(fh, (LPSTR)&header, sizeof(header)) != sizeof(header))
      goto Error2;

  LZSeek(fh, header.cap_loc, 0);	  // position the file pointer

  if (LZRead(fh, (LPSTR)&VerAndDesc, sizeof(VerAndDesc)) != sizeof(VerAndDesc))
      goto Error2;
  VerAndDesc.szDesc[33] = '\0';

  if ( lstrlen(VerAndDesc.szDesc) > 32 )       // Check length for safety.
      goto Error2;

  /* Construct listbox entry */

  wsprintf(szDesc, "%sPSCRIPT.DRV,%s,\"%s\",\"DEVICESPECIFIC\"",
	(LPSTR)szPscriptDisk, (LPSTR)szFileName, (LPSTR)VerAndDesc.szDesc);

  bRet = !FillMemAndLB(szDesc, papData);

Error2:
  LZClose(fh);
Error1:
  return(bRet);
}


#define SFD_DRV 0x0001	/* This must be 1 << (index of DRV files in DrvInf) */
#define SFD_WPD 0x0002	/* This must be 1 << (index of WPD files in DrvInf) */

/* The following function searches the directory specified by szDirOfSrc for
   files matching *.DRV.  If a matching file is determined to be a printer
   driver, an entry into the printers listbox is constructed.

   PARAMETERS:

   hListPrinter - Handle to the printers listbox
   hDlg         - Handle to parent Dialog box

   RETURN VALUE:  A return value of TRUE indicates that a listbox entry was
                  generated */

BOOL FAR PASCAL SearchForDrv(HANDLE hListPrinter, HANDLE hDlg, UINT uInclude)
{
  static struct
    {
      PSTR pExt;
      BOOL (NEAR PASCAL *pMakeInfLine)(LPSTR, LPSTR, ADDPRNS FAR *);
    } DrvInf[] =
    {
      "*.DR?", MakeDrvLine,
      "*.WP?", MakeWpdLine
    } ;
#define NUMTYPES (sizeof(DrvInf)/sizeof(DrvInf[0]))

  LPDOSDTA lpDTASave;       /* Pointer to original DOS DTA buffer */
  DOSDTA DTALocal;          /* Local DOS DTA buffer */
  BOOL bFound;              /* Flag indicating file match found */
  BOOL bRet = FALSE;        /* Return value */
  char szFilePath[PATHMAX]; /* Full path to matching file */
  LPSTR pFile;              /* Pointer to raw file name in szFilePath */
  ADDPRNS apData;
  int i;

  apData.dwMem = 0L;
  apData.hLB = hListPrinter;
  apData.pszInfFile = szNull;

  /* Setup local DOS DTA buffer */

  lpDTASave = DosGetDTAAddress ();
  DosSetDTAAddress ((LPDOSDTA) &DTALocal);

  lstrcpy (szFilePath, szDirOfSrc);
  pFile = szFilePath + lstrlen(szFilePath);

  for (i=0; i<NUMTYPES; ++i, uInclude>>=1)
    {
      /* Check if we are including this type of file
       */
      if (!(uInclude&01))
	  continue;

      /* Set up file path match string */
      lstrcpy(pFile, DrvInf[i].pExt);

      bFound = DosFindFirst(szFilePath, ATTR_ALL);

      while (bFound)
	{
	  OemToAnsi((DTALocal.szName), pFile);

	  if ((*DrvInf[i].pMakeInfLine)(szFilePath, pFile, &apData))
	      bRet = TRUE;

	  bFound = DosFindNext ();
	}
    }

  /* Reset DOS DTA buffer */

  DosSetDTAAddress (lpDTASave);

  // ReAlloc to just the required size
  if (HIWORD(apData.dwMem))
      AddStringToObject(apData.dwMem, NULL, ASO_GLOBAL | ASO_COMPACT);

  return bRet;
}

/* The following function searches the directory specified by szDirOfSrc for
   an OEMSETUP.INF file.  If this file is not present, it calls the function
   SearchForDrv () to search the directory for files matching *.DRV

   PARAMETERS:

   hDlg         - Handle to parent Dialog box.
   hListPrinter - Listbox listing printer drivers available on disk.

   RETURN VALUE:  A return value of TRUE indicates that printer entries were
                  made into the listbox. */

BOOL FAR PASCAL FindPrnDrivers (HANDLE hDlg,HWND hListPrinter)

{
   short temp;           /* Return value from Dialog box */
   char szTemp[PATHMAX]; /* Path to OEMSETUP.INF file */
   int nRetVal;

   ChangeFilePart(szSetupInfPath, szSETUPINF);

   while (1)
   {
      /* Determine source location
       * Prompt with "A:\"
       */
      LoadString(hInst, PRN+13, szDirOfSrc, 200);
      LoadString(hInst, PRN+4, szTemp, sizeof(szTemp));
      lstrcpy(szDrv, szOEMSetup);
      bFindOEM = TRUE;
      temp = DoDialogBoxParam(DLG_INSTALL, hDlg, AddFileDlg,
	    IDH_DLG_INSERT_DISK, (DWORD)(LPSTR)szTemp);
      bFindOEM = FALSE;

      if (!temp || (temp == -1))
      {
         return(FALSE);
      }

      if (!IsDriveReady(szDirOfSrc))
	  continue;

      /* Reset szSetupInfPath string to point to OEMSETUP.INF file on disk */

      lstrcpy(szTemp, szSetupInfPath);
      lstrcpy(szSetupInfPath, szDirOfSrc);
      BackslashTerm(szSetupInfPath);
      lstrcat (szSetupInfPath, szOEMSetup);

      /* Search OEMSETUP.INF file for drivers */

      HourGlass (TRUE);
      if ((nRetVal=FillPrinterLB(hListPrinter, FALSE)) < 1)
      {
	 /* Restore szSetupInfPath so WPD's can use it */
	 lstrcpy(szSetupInfPath, szTemp);

	 if (nRetVal == -(PRN+3))
	    MyMessageBox(hDlg, PRN+3, INITS+1, MB_OK|MB_ICONINFORMATION);
      }
      else
      {
#ifdef READOEMINF
	 ADDPRNS apData;
	 LPSTR lpszUpdated;

	 // Copy the oemsetup.inf file from the file specifcation in
	 // szSetupInfPath to the Windows (network) or System (non-network)
	 // subdirectory, giving it a unique name.  Only copy the .inf file if
	 // it does not exist there already.
	 if (CopyNewOEMInfFile(szSetupInfPath) &&
	       (apData.pszInfFile=StrRChr(szSetupInfPath, NULL, '\\')))
	 {
	    ++apData.pszInfFile;
	    apData.dwMem = 0L;
	    apData.hLB = GetDlgItem(GetParent(hDlg), LBOX_ADDPRINTER);

	    SendMessage(apData.hLB, LB_DELETESTRING, 0, 0L);
	    ReadSetupInfCB(PRINTER_SECTION, FillMemAndLB, &apData);

	    if ((lpszUpdated = GlobalLock(hUnlistedObject)) != NULL)
	    {
	       NameFromInf(szTemp, lpszUpdated);
	       GlobalUnlock(hUnlistedObject);

	       if (SendMessage(apData.hLB, LB_INSERTSTRING, 0,
		     (LONG)(LPSTR)szTemp) != LB_ERR)
		  SendMessage(apData.hLB, LB_SETITEMDATA, 0,
			MAKELONG(0, hUnlistedObject));
	       else
		  goto FreeObj;
	    }
	    else
	    {
FreeObj:
	       GlobalFree(hUnlistedObject);
	       hUnlistedObject = NULL;
	    }
	    SendMessage(apData.hLB, LB_SETCURSEL, 0, 0L);
	 }
#endif
      }
      /* Search directory for *.DRV && *.WPD files */

      if (SearchForDrv(hListPrinter, hDlg,
	    nRetVal<1 ? SFD_DRV|SFD_WPD : SFD_DRV) || nRetVal>=1)
	 break;
   }

   HourGlass (FALSE);
   return(TRUE);
}

