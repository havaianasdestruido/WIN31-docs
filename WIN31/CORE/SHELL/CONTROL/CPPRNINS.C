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
#include "control.h"
#include "cpsetup.h"

#define USE_OEMINF_DEFS
#include "oeminf.h"


/*****************************************************/
/******************** defines ************************/
/*****************************************************/

#define STATIC static

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#endif

#define ASPECTPERLINE  8

#define PRNINDEX 	0
#define PORTINDEX 	1
#define DRVINDEX 	2
#define DNSINDEX 	3
#define TRINDEX  	4

#define FONTSLOP 15

/*****************************************************/
/******************** declarations *******************/
/*****************************************************/

LPSTR pszPrnGlob;		// this is bad... CHECK
char szIODepend[] = DEPEND_SECTION;
BOOL bFontInstalled;

/*****************************************************/
/******************** external declarations **********/
/*****************************************************/

extern char szSetupDir[PATHMAX];
extern char szSetupInfPath[PATHMAX];
extern char szSETUPINF[];

extern char szDotDrv[];

extern char szDirOfSrc[PATHMAX];                /* Directory for File copy */
extern short nDefaultDNS;
extern short nDefaultTR;

extern int nConfID;

extern PSTR pszPorts[MAX_PRINTERS];           /* Pointers into cPrnList */

extern HWND hListPrinter;
extern HANDLE hLocalFont;

extern short nDisk;
extern short nPorts;
extern char szDrv[130];
extern LPSTR pszPrnGlob;

extern BOOL bFontInstalled;

extern LPSTR lpszAutoInstall;


/*****************************************************/
/******************** function declarations **********/
/*****************************************************/

/*****************************************************/
/******************** private functions **************/
/*****************************************************/

/* This gets the item data from a listbox item,
 * assuming the data is MAKELONG(offset, handle), it
 * locks the handle and copies the string from the offset
 * into the given pointer.
 */
BOOL FAR PASCAL GetDataString(HWND hCB, int nCurrent, LPSTR pszString)
{
   DWORD dwStringObject;
   LPSTR lpszStringObject;
   int nLen;

   if ((dwStringObject = SendMessage(hCB, LB_GETITEMDATA, nCurrent, 0L))
	 != LB_ERR)
   {
      if (HIWORD(dwStringObject) != NULL &&
          (lpszStringObject = GlobalLock(HIWORD(dwStringObject))) != NULL)
      {
         lpszStringObject += LOWORD(dwStringObject);

         // Copy [io.device] line.
         lstrcpy(pszString, lpszStringObject);

         // Copy inf file name

         nLen = lstrlen(pszString);
         pszString += nLen + 1;
         lpszStringObject += nLen + 1;
         lstrcpy(pszString, lpszStringObject);

         GlobalUnlock(HIWORD(dwStringObject));

	 return(TRUE);
      }
   }

   // By default, send two empty strings - one for [io.device] line and one for
   // inf file name
   *pszString = '\0';
   *(pszString + 1) = '\0';

   return(FALSE);
}


STATIC int NEAR _fastcall abs(int nArg)
{
   if (nArg < 0)
      return (-nArg);
   else
      return (nArg);
}


/* This takes a string and chops it into the elements of the array passed
 * Note that the array must have at least nLast+1 elements, and
 * the string must consist of numbers separated by commas.  If there are
 * fewer than nLast+1 numbers, the rest of the array will be filled with 0's.
 * The string will be restored on exit.
 */
STATIC void NEAR PASCAL StringToNums(LPSTR szPrnInfo, short FAR *nPrnArray, short nLast)
{
  short i;

  for (i = 0; i <= nLast; )
    {
      *nPrnArray++ = myatoi(szPrnInfo);
      ++i;
      if (!(szPrnInfo = StrChr(szPrnInfo, ',')))
	  break;
      ++szPrnInfo;
    }

  for ( ; i <= nLast; i++)
      *nPrnArray++ = 0;
}


/* This is the callback function for installing fonts
 * It adds the font to win.ini
 */
int FAR PASCAL AddWinIniFont(HWND hDlg, WORD wMsg, int i, LPSTR FAR *pszFiles,
      LPSTR lpszDir)
{
  char szDesc[DESCMAX];
  char szTemp[20];
  LPSTR pDirEnd, pDscEnd;
  int j;
  BOOL bTrueType;

  /* It is assumed that the dir ends with a "\\"
   */
  pDirEnd = BackslashTerm(lpszDir);
  GetDiskAndFile(pszFiles[i], &j, szTemp, sizeof(szTemp));
  lstrcpy(pDirEnd, szTemp);

  switch (wMsg)
    {
      case IF_ALREADY_INSTALLED:
      case IF_JUST_INSTALLED:
	break;

      default:
	goto GetOut;
    }

  /* If a font with this name is already running, then do nothing
   */
  if (GetModuleHandle(pszFiles[i]))
      goto GetOut;

  // this should really ignore TT fonts.  but no printers install TT fonts
  if (!ValidFontFile(lpszDir, szDesc, &bTrueType) || !AddFontResource(lpszDir))
      goto GetOut;

  bFontInstalled = TRUE;

  // Get a unique description line for the font and update
  // win.ini.
  for (j=1, pDscEnd=szDesc+lstrlen(szDesc);
	GetProfileString(szFonts, szDesc, szNull, szTemp, sizeof(szTemp));
	++j)
      wsprintf(pDscEnd, " :%d", j);

  WriteProfileString(szFonts, szDesc, pDirEnd);

GetOut:
  *pDirEnd = '\0';
  return(1);
}


/* This installs all font files that have an aspect ratio that is
 * close to any of the aspect ratios listed for the given
 * printer.  Note that on entry, pszSetup points to the first char
 * of the first aspect ratio (right after the quote).
 */
STATIC VOID NEAR PASCAL GetAssociatedFonts(HWND hDlg, LPSTR pszSetup)
{
  LPSTR pMatch[MAX_PRINTERFILES];
  WORD wAspects[ASPECTPERLINE + 1];         /* 1 added for terminator */
  WORD wFontAspect;
  LPSTR pszFonts;
  short i;
  short nMatch;

  /* Return if no fonts requested or no local fonts memory object
   */
  if (!*pszSetup || !hLocalFont)
      return;

  /* Get the aspects; make sure they are all at least 100
   */
  for (i=0; i<=ASPECTPERLINE; )
    {
      StringToNums(pszSetup, wAspects+i, 0);

      if (!(pszSetup = StrChr(pszSetup, '"')))
	  break;
      if (wAspects[i] > 0)
	{
	  if (wAspects[i] < 100)
	      wAspects[i] = 10000 / wAspects[i];
	  ++i;
	}
      if(!(pszSetup = StrChr(pszSetup+1, '"')))
	  break;

      ++pszSetup;
    }
  if (!i)
      return;
  wAspects[i] = 0;

  /* We need to look for the fonts with an aspect ratio that is
   * close to ANY of the aspect ratios listed with the printer
   */
  for (pszFonts=LocalLock(hLocalFont), nMatch=0;
	*pszFonts && nMatch<MAX_PRINTERFILES; pszFonts+=lstrlen(pszFonts)+1)
    {
      /* Save the font string; this will get permanently saved if
       * we get a match (so that nMatch is incremented)
       */
      pMatch[nMatch] = pszFonts;

      /* Skip three '"'s, and parse the following string into wFontAspect
       */
      for (i=0; i<3; ++i, ++pszFonts)
	  if (!(pszFonts = StrChr(pszFonts, '"')))
	      goto NoAspect;
      StringToNums(pszFonts, &wFontAspect, 0);
      if (wFontAspect <= 0)
	  continue;

      /* Check the aspect ratio (and inverse) against all requested
       * printer fonts; incrementing nMatch means we keep the pointer to
       * this font string
       */
      for (i=0; wAspects[i]; ++i)
	{
	  if (abs(wAspects[i]-wFontAspect)<FONTSLOP ||
		abs(wAspects[i]-(10000/wFontAspect))<FONTSLOP)
	    {
	      ++nMatch;
	      break;
	    }
	}
NoAspect:
      ;
    }

  /* Install font files
   */
  bFontInstalled = FALSE;
  InstallFiles(hDlg, pMatch, nMatch, AddWinIniFont, IFF_CHECKINI);

  if (bFontInstalled)
      SendWinIniChange(WININIFONTS);
  LocalUnlock(hLocalFont);
}


/* This reads the io.dependent section of control.inf to see
 * what optional files there are
 */
STATIC int NEAR PASCAL GetIoDependent(LPSTR pszDrv, LPSTR pszRHS, LPSTR FAR *pszFiles, int nNum)
{
  short fhSetupInf;
  DWORD dwFilePos;
  LPSTR psz = pszRHS;
  short n, nRHSLen;

  // Add [io.depend] line to list of files to be copied.

  /* Try to get this driver's line from the io.dependent section
   * of control.inf (or oemsetup.inf)
   * BUG!!! This should be done directly; we should just look for
   * the line, and not call getprivateprofilestring; perhaps we don't
   * need this check any more, since ALL files in the dependent section
   * are considered optional, and all necessary files will be on the
   * individual driver information lines
   */
  if (!(nRHSLen=GetPrivateProfileString(szIODepend, pszDrv, MYNUL,
	pszRHS, PATHMAX, szSetupInfPath)))
    {
      /* Don't continue if there is no setup.inf or no
       * io.dependent section (not an error)
       */
      if ((fhSetupInf = OpenSetupInf()) == -1)
	  return(0);
      dwFilePos = FindSection(fhSetupInf, szIODepend);
      LZClose(fhSetupInf);
      if (!dwFilePos)
	  return(0);

      /* If kernel is unable to get this section of the file,
       * it must have run out of memory, since we know it exists
       */
      if (!GetPrivateProfileString(szIODepend, NULL, MYNUL,
	    pszRHS, PATHMAX, szSetupInfPath))
	  return(COPY_NOMEMORY);

      /* If we got here, the line just doesn't exist
       */
      return(0);
    }

  /* Get pointers to all of the "n:drvname" strings (separated by commas)
   */
  for (n=0; n<nNum; )
    {
      *pszFiles++ = psz;
      ++n;
      if (!(psz=StrChr(psz, ',')))
	  break;
      ++psz;
    }
  return(n);
}


/* This puts the disk in nDisk, the driver in szDrv, and
 * the printer name in pszPrnName, plus fills the array with
 * pointers to necessary files
 */

STATIC LPSTR NEAR PASCAL ParsePrinter(LPSTR pszPrn, LPSTR pszPrnName, LPSTR FAR *pszFiles)
{
  short temp;
  char szTemp[DESCMAX];
  LPSTR pszMark, pszEnd;

  GetDiskAndFile(pszPrn, &nDisk, szDrv, sizeof(szTemp));

  if(!(pszEnd=StrChr(pszPrn, '"')))
      return(NULL);
  *pszEnd = '\0';

  for (temp=0; temp<MAX_PRINTERFILES-1; ++pszFiles, ++temp)
    {
      *pszFiles = pszPrn;
      if (!(pszPrn=StrChr(pszPrn, ',')))
	  break;
      ++pszPrn;
    }
  /* We don't save the last one; it is the printer description
   */
  *pszFiles = NULL;

  /* Put the quoted string into szTemp; pszPrn points at the
   * trailing quote
   */
  *(pszPrn = pszEnd) = '"';
  if (!*(pszPrn=CpyToChr(szTemp, pszPrn+1, '"', sizeof(szTemp))))
      return(NULL);

  /* If there is a substring in brackets, copy that into pszPrnName,
   * otherwise use szTemp
   */
  if (pszMark=StrChr(szTemp, '['))
      CpyToChr(pszPrnName, pszMark+1, ']', DESCMAX);
  else
      lstrcpy(pszPrnName, szTemp);
  return(pszPrn);
}


/*****************************************************/
/******************** public functions ***************/
/*****************************************************/

BOOL CALLBACK ConflictDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  char szString[200];
  char szStr2[200];

  switch (message)
    {
      case WM_INITDIALOG:
        LoadString(hInst, nConfID, szString, sizeof(szString));
        LoadString(hInst, nConfID+1, szStr2, sizeof(szStr2));
        lstrcat(szString, szStr2);
        SetDlgItemText(hDlg, IDOK,  szString);
        LoadString (hInst,nConfID+2, szString, sizeof(szString));
        SetWindowText (hDlg,szString);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	    	goto DoHelp;

            case IDYES:
            case IDNO:
            case IDCANCEL:
              EndDialog(hDlg, wParam);
              break;
            }
          break;

      default:
	if (message == wHelpMessage) {
DoHelp:
		CPHelp(hDlg);
		return TRUE;
	} else
	        return FALSE;
        break;
    }
  return TRUE;
}


/* The following function processes requests by the user to install unlisted
   or updated printer drivers.

   PARAMETERS:  The normal Dialog box parameters
   RETURN VALUE:  The usual Dialog box return value */

BOOL CALLBACK AddUnlistedDlg(HWND hDlg, unsigned nMsg, WORD wParam, LONG lParam)
{
  switch (nMsg)
    {
      case WM_INITDIALOG:
        {
          HWND hListPrinter;
          BOOL bFoundDrivers;

          HourGlass(TRUE);
          hListPrinter = GetDlgItem(hDlg, UNLIST_LB);

          /* Search for printer drivers */
          bFoundDrivers = FindPrnDrivers(hDlg, hListPrinter);
          if (!bFoundDrivers)
              EndDialog(hDlg, IDCANCEL);

          SendMessage(hListPrinter, LB_SETCURSEL, 0, 0L);

          HourGlass(FALSE);
          break;
        }

      case WM_DESTROY:
        if((lParam=SendDlgItemMessage(hDlg, UNLIST_LB, LB_GETITEMDATA,
              0, 0L)) != CB_ERR)
            GlobalFree(HIWORD(lParam));
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	      goto DoHelp;

            case UNLIST_LB:
              if (HIWORD(lParam) != LBN_DBLCLK)
                  break;
	      wParam = IDOK;
/* Fall through here */
            case IDOK:
              {
                HWND hListPrinter;
                int temp;
		LPSTR pszPrn;
		char szTemp[MAX_INF_LINE_LEN];

                hListPrinter = GetDlgItem(hDlg, UNLIST_LB);
                temp = (int)SendMessage(hListPrinter, LB_GETCURSEL, 0, 0L);
                if (temp != LB_ERR)
		  {
                    GetDataString(hListPrinter, temp, pszPrnGlob);
		    if ((pszPrn=StrChr(pszPrnGlob, '"'))
			  && *(++pszPrn)=='"')
		      {
			lstrcpy(szTemp, pszPrn);
			SendMessage(hListPrinter, LB_GETTEXT, temp,
			      (LONG)(LPSTR)pszPrn);
			lstrcat(pszPrnGlob, szTemp);
		      }
		  }
		else
		    wParam = IDCANCEL;
              }
/* Fall through here */
            case IDCANCEL:
              EndDialog(hDlg, wParam);
              break;

            default:
              return FALSE;
          }

      default:
       	if (nMsg == wHelpMessage)
          {
DoHelp:
	    CPHelp(hDlg);
	    break;
	  }
        else
	    return FALSE;
   }

   return TRUE;
}


int FAR PASCAL UnlistedInstallProc(HWND hDlg, WORD wMsg, int i,
      LPSTR FAR *pszFiles, LPSTR lpszDir)
{
  if (wMsg == IF_ALREADY_RUNNING)
    {
      MyMessageBox(hDlg, PRN+15, INITS+1, MB_OK|MB_ICONINFORMATION);
      return(-1);
    }

  return(1);
}


/* Returns: 0 if too many printers; 1 if OK to add; 2 if it already exists
 */
int NEAR PASCAL OKToAdd(HWND hDlg, LPSTR pNewName)
{
  HANDLE hListPrinter, hLastInfo, hThisInfo;
  PRNINFO *pLastInfo, *pThisInfo;
  int nErrMsg = INITS;
  int i, nNum;

  hListPrinter = GetDlgItem(hDlg, LBOX_PRINTER);

  if (!(nNum = (int)SendMessage(hListPrinter, LB_GETCOUNT, 0, 0L)))
      return(1);

  /* Cruise from the end down
   */
  i = nNum - 1;

  /* Now increment nNum to account for the printer we want to add
   */
  ++nNum;

  if (!(hLastInfo=GetPrnInfo(hListPrinter, i)))
      goto Error1;
  pLastInfo = (PRNINFO *)LocalLock(hLastInfo);
  /* Go directly to checking if it is the name passed in
   */
  goto CheckLast;

  for ( ; i>=0; --i)
    {
      if (!(hThisInfo=GetPrnInfo(hListPrinter, i)))
	  goto Error2;
      pThisInfo = (PRNINFO *)LocalLock(hThisInfo);

      /* Decrement nNum if this is a duplicate printer;
       * reset hLastInfo otherwise
       */
      if (lstrcmp((LPSTR)pThisInfo+pThisInfo->wNameOffset,
	    (LPSTR)pLastInfo+pThisInfo->wNameOffset))
	{
	  LocalUnlock(hLastInfo);
	  LocalFree(hLastInfo);
	  hLastInfo = hThisInfo;
	  pLastInfo = pThisInfo;

CheckLast:
	  /* Return 2 if the new printer is already in the list
	   */
	  if (!lstrcmp(pNewName, (LPSTR)pLastInfo+pLastInfo->wNameOffset))
	    {
	      nErrMsg = -2;
	      goto Error2;
	    }
	}
      else
	{
	  LocalUnlock(hThisInfo);
	  LocalFree(hThisInfo);

	  --nNum;
	}
    }

  nErrMsg = nNum<=MAX_PRINTERS ? -1 : PRN + 10;
Error2:
  LocalUnlock(hLastInfo);
  LocalFree(hLastInfo);
Error1:
  if (nErrMsg >= 0)
    {
      MyMessageBox(hDlg, nErrMsg, INITS+1, MB_OK|MB_ICONINFORMATION);
      return(0);
    }

  return(0 - nErrMsg);
}


/*
 * This function installs a printer driver and its associated files.
 */
short FAR PASCAL InstallPrn(HWND hDlg)
{
   short nFiles, nDepFiles, nIndex, nRet = -1;
   char szInfTemp[MAX_INF_LINE_LEN];
   char szInfLine[MAX_INF_LINE_LEN + 20];
   BOOL bAddEntry = TRUE;
   BOOL bUnlisted, bControlInf = FALSE;
   LPSTR pszFiles[MAX_PRINTERFILES];
   LPSTR pszPrn, pszInfFile, pszPort;
   HWND hLB;
   char szStoreSetup[PATHMAX];   // copy of szSetupInfPath string
   char szPrnName[40];
   WORD wNameLen;
   HANDLE hPrnInfo = NULL;
   PRNINFO *pPrnInfo;

   /* retrieve setup.inf string from listbox */
   hLB = GetDlgItem(hDlg, LBOX_ADDPRINTER);
   nIndex = (short)SendMessage(hLB, LB_GETCURSEL, 0, 0L);
   GetDataString(hLB, nIndex, szInfLine);

   if ((pszPrn = StrChr(szInfLine, '"')) && *(++pszPrn)=='"')
     {
       lstrcpy(szInfTemp, pszPrn);
       lstrcpy(szStoreSetup, szInfLine+lstrlen(szInfLine)+1);
       SendMessage(hLB, LB_GETTEXT, nIndex, (LONG)(LPSTR)pszPrn);
       lstrcat(szInfLine, szInfTemp);
       lstrcpy(szInfLine+lstrlen(szInfLine)+1, szStoreSetup);
     }
   pszPrn = szInfLine;

   // Check if this is the unlisted printer item.

   LoadString(hInst, PRN + 5, szStoreSetup, sizeof(szStoreSetup));
   bUnlisted = !lstrcmpi(szStoreSetup, pszPrn) || *pszPrn=='z' || *pszPrn=='Z';

   // Save szSetupInfPath in case it changes.
   lstrcpy(szStoreSetup, szSetupInfPath);

   if (bUnlisted)
   {
#ifdef READOEMINF
      int nItem;
#endif

      // If we get IDOK. then a new printer information string will be copied
      // into pszPrn via pszPrnGlob.
      pszPrnGlob = pszPrn;

      if (DoDialogBoxParam(DLG_UNLIST, hDlg, AddUnlistedDlg,
	    IDH_DLG_UNLIST, 0L) != IDOK)
	  goto escape;

#ifdef READOEMINF
      NameFromInf(szInfTemp, pszPrn);
      if ((nItem=(int)SendMessage(hLB, LB_FINDSTRING, -1,
	    (LONG)(LPSTR)szInfTemp))!=LB_ERR)
	  PostMessage(hLB, LB_SETCURSEL, nItem, 0L);
#endif
   }
   else
   {
      /* Now pszInfFile points at the source .inf file name
       * ('\0' for the current default .inf file).
       */
      if (*(pszInfFile=szInfLine+lstrlen(szInfLine)+1) != '\0')
	{
	  bUnlisted = TRUE;

	  lstrcpy(szSetupInfPath, szSharedDir);
	  lstrcpy(BackslashTerm(szSetupInfPath), pszInfFile);
	}
      else
	  bControlInf = TRUE;
   }


   // If this line was not a valid printer information line, tell the user
   // and bail out.

   if (!(pszPrn = ParsePrinter(pszPrn, szPrnName, pszFiles)))
   {
      MyMessageBox(hDlg, PRN + 14, INITS + 1, MB_OK | MB_ICONINFORMATION,
	    (LPSTR)szSetupInfPath);
      goto escape;
   }

   if (lpszAutoInstall && *lpszAutoInstall)
       pszPort = lpszAutoInstall;
   else
     {
       nIndex = 0;
       goto NextPort;
     }

   do
     {
       if (!(hPrnInfo=LocalAlloc(LMEM_MOVEABLE, sizeof(PRNINFO) +
	     (wNameLen=lstrlen(szPrnName)+1) + lstrlen(pszPort)+1)))
       {
	  MyMessageBox(hDlg, PRN + 3, INITS + 1, MB_OK | MB_ICONINFORMATION);
	  goto escape;
       }
       pPrnInfo = (PRNINFO *)LocalLock(hPrnInfo);
       
       pPrnInfo->wNameOffset = sizeof(PRNINFO);
       lstrcpy((PSTR)pPrnInfo+pPrnInfo->wNameOffset, szPrnName);
       pPrnInfo->wPortOffset = sizeof(PRNINFO) + wNameLen;
       lstrcpy((PSTR)pPrnInfo+pPrnInfo->wPortOffset, pszPort);

       /* Continue installing if this printer does not exist on this port
	*/
       if (FindPrn(GetDlgItem(hDlg, LBOX_PRINTER), pPrnInfo) < 0)
	   break;

       LocalUnlock(hPrnInfo);
       LocalFree(hPrnInfo);
       hPrnInfo = NULL;

       /* If this was an autoinstall or we ran out of ports, then go away
	*/
       if (pszPort == lpszAutoInstall)
	   goto escape;

NextPort:
       if (nIndex >= nPorts)
	 {
	   MyMessageBox(hDlg, ERRORS+1, INITS+1, MB_OK|MB_ICONINFORMATION);
	   goto escape;
	 }

       pszPort = pszPorts[nIndex++];
     } while (1) ;

   if (!lstrcmpi(szDrv, "PSCRIPT.DRV"))
      pPrnInfo->nTR = nDefaultTR * 2;
   else
      pPrnInfo->nTR = nDefaultTR;
   pPrnInfo->nDNS = nDefaultDNS;
   lstrcpy(pPrnInfo->szDriver, szDrv);

   // Add the ".DRV" extension, then check for the driver already running, or
   // in our list of already installed drivers.

   if (! StrChr(pPrnInfo->szDriver, '.'))
      lstrcat(pPrnInfo->szDriver, szDotDrv);

   /* Check if it is OK to add another printer
    */
   switch (OKToAdd(hDlg, szPrnName))
   {
      case 0:
	 goto escape;

      case 2:
	 if (bUnlisted)
	 {
	    // Report conflict in printer connection.

	    nConfID = PRN + 18;

	    switch (DoDialogBoxParam(DLG_CONFLICT, hDlg, ConflictDlg,
		  IDH_DLG_CONFLICT, 0L))
	    {
	       case IDNO:
		  bAddEntry = FALSE;
	       case IDYES:
		  break;

	       default:
		  /* CANCEL or NOMEM (user already warned */
		  goto escape;
	    }
	 }
	 else
	    goto AlreadyInstalled;
   }

   // Determine the number of necessary files to copy, and then get the list
   // of optional dependent files.

   for (nFiles = 0; pszFiles[nFiles]; ++nFiles)
      ; // Do nothing.

   // Add [io.depend] line to list of files to be copied.
   nDepFiles = GetIoDependent(pPrnInfo->szDriver, szInfTemp, pszFiles+nFiles,
	 MAX_PRINTERFILES - nFiles);

   if (bControlInf)
      ChangeFilePart(szSetupInfPath, szSETUPINF);

   // Install the files and fonts, and fail (miserably) if any of the
   // necessary files is not copied or if the user said to cancel.
   if (InstallFiles(hDlg, pszFiles, nFiles + nDepFiles,
	 bUnlisted ? UnlistedInstallProc : NULL, bUnlisted ? 0 : IFF_CHECKINI)
	 & ((1L << ((long)nFiles+1)) - 1L))
      goto escape;

   /* We need to restore the setup.inf path for the fonts to use
    */
   lstrcpy(szSetupInfPath, szStoreSetup);
   ChangeFilePart(szSetupInfPath, szSETUPINF);
   if ((pszPrn = StrChr(pszPrn + 1, '"')))
      GetAssociatedFonts(hDlg, pszPrn + 1);

AlreadyInstalled:

   nRet = 1;

escape:

   if (bUnlisted)
   {
      // Restore the default "A:\" directory prompt.
      lstrcpy(szDirOfSrc, szSetupDir);
   }

   if (hPrnInfo)
   {
      LocalUnlock(hPrnInfo);
      if (!bAddEntry || nRet<0)
      {
	 LocalFree(hPrnInfo);
	 hPrnInfo = NULL;
      }
   }

   // Restore the original source .inf file name.
   lstrcpy(szSetupInfPath, szStoreSetup);

   return(hPrnInfo);
}

