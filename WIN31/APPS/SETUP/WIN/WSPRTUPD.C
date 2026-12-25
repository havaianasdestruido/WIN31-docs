/*
 *   wsprtupd.c  - Upgrade 3.0 printer driver to their 3.1 counterparts.
 *                                 
 *   History:                                                                  
 *    7/10/91 - mikecole  Created new module.
 *    9/05/91 - mikecole  Added WPD extraction feature for upgrading external
 *                        postscript drivers.
 *    9/17/91 - mikecole  New code to properly update default printer.
 *                                                                             
 *   Basic Stratagy:
 *
 *    The code in this module is responsible for updating 3.0 printer drivers
 *    to their 3.1 counterparts. Setup will be responsible for updating the
 *    the <generic printer name>=<driver>,<port> in the [devices] and
 *    [PrinterPorts] sections with the <specific model name>=<newdriver>,<port>
 *    in win.ini. In addition to this setup is also responsible for talking to
 *    control panel to get the new driver copied and installed.
 *
 */
#include "winenv.h"
#include "sulib.h"
#include "ws.h"

/* Local function prototypes. */

BOOL PRIVATE wsUpdatePrinter(PSTR szIniSectName, LPSTR szIniProfile, PSTR szDefault);
BOOL PRIVATE wsAddPrinterToList(PSTR szPrinterModel, PSTR szPort);
BOOL PRIVATE wsGetWPDDescription(PSTR szWPDName, PSTR szPrinterModel);
BOOL PRIVATE wsGetWPDInfo(int iIndex, PSTR szWinIniSect ,PSTR szPrinterModel);
BOOL PRIVATE wsDefaultHandler(PSTR szPrtProf,PSTR szDefault,PSTR szPort, PSTR szPrinterModel);
BOOL PRIVATE PatchName(PSTR pszPrtName);

/* Globals declared here and only used here. */

char szWindows[] = "windows";
char szDevice[]  = "device";
static BOOL bDefSet     = FALSE;     // Used to determine if default printer has been set.

/* BOOL FAR PASCAL wsUpdatePrtDrivers(void);
 *
 * Main entry point for printer driver upgrade procedure. This function will
 * open the printer upgrade data file and retrieve all printer profile strings
 * from the [printerports] section of win.ini. Finaly, for each entry in the
 * [printerports] section this function will call wsUpdatePrinter() to actually
 * update the printer driver.
 *
 * ENTRY: None.
 *
 * EXIT: BOOL - TRUE  == Printer driver(s) were upgraded.
 *              FALSE == No Printer drivers were upgraded.
 *
 */
BOOL FAR PASCAL wsUpdatePrtDrivers(void)
{
   PINF        pPrtUpdInf;
   PINF        pInfOld;
   OFSTRUCT    os;
   HANDLE      hBuf;
   LPSTR       lpBuf;
   BOOL        bRetVal = FALSE;
   char        szPorts[MAXSTR];
   char        szTmp[MAXPATHLEN];
   char        szDefault[256];

   wsStartWait();

   lstrcpy(szTmp,szDiskPath);
   catpath(szTmp,"prtupd.inf");

   if (OpenFile(szTmp, &os, OF_EXIST|OF_SHARE_DENY_NONE) == -1) {
      wsEndWait();
      MessageBox(NULL,wsLoadSz(IDS_NOPRTINF,NULL,0),szCaption,MB_OK|MB_ICONEXCLAMATION);
      return FALSE;
   }
   if (! (pPrtUpdInf = infOpen(os.szPathName)) || (pPrtUpdInf == (PINF)-1) ) {
      MessageBox(NULL,wsLoadSz(IDS_NOPRTINFMEM,NULL,0),szCaption,MB_OK|MB_ICONEXCLAMATION);
      goto failure1;
   }
   pInfOld = infSetDefault(pPrtUpdInf); // Set new default inf, Remember old .inf file pointer.

   /*
    *  At this point we have opened the printer upgrade information file.
    *  Lets proceed by enumerating the entries in the [PrinterPorts] section
    *  of win.ini so we can update the entries.
    */

   wsLoadSz(IDS_PRTPORTS,szPorts,sizeof(szPorts));
   hBuf = wsGetSectionProfiles(szPorts);

   if ( hBuf )
      lpBuf = GlobalLock(hBuf);
   else
      goto failure1;

   GetProfileString(szWindows,szDevice,(LPSTR)"",szDefault,sizeof(szDefault));

   /*
    *  Now we have a far pointer to the list of profile strings from the
    *  [PrinterPorts] section of win.ini.
    */

   while ( *lpBuf && *(lpBuf+1) ) {  // While we have printers; Double NULL terminated list.

      bRetVal |= wsUpdatePrinter(szPorts,lpBuf,szDefault);

      // Now, seek to next profile in lpBuf.

      while( *lpBuf )
         ++lpBuf;           // Seek to end of current profile.
      ++lpBuf;              // Increment pointer to beginning of next profile.
   }
   GlobalUnlock(hBuf);
   GlobalFree(hBuf);

failure1:
   infSetDefault(pInfOld);  // Reset .inf file pointer as default.
   wsEndWait();
   return bRetVal;
}

/* BOOL PRIVATE wsUpdatePrinter(PSTR szIniSectName, LPSTR szIniProfile, PSTR szDefault);
 *
 * Function will update the printer identified by szIniProfile. The update
 * process consists of 1.) deleting the old printer entry in the [printerports]
 * and devices section. 2.) Adding the new <printer model description><port> to
 * the global list of printers to be installed. (ghPrintersToInstall).
 *
 * ENTRY: szIniSectName - Pointer to string describing the printer section
 *                        in win.ini ([printerports]).
 *
 *        szIniProfile - Profile string for printer to be updated.
 *
 *        szDefault - Pointer to RHS of default= line from the [windows]
 *                    section of win.ini. We need this info so we can set
 *                    the default printer properly.
 *                                                    
 * EXIT: BOOL - TRUE  == Printer driver(s) have been upgraded.
 *              FALSE == No printer driver(s) were upgraded.
 *
 */
BOOL PRIVATE wsUpdatePrinter(szIniSectName, szIniProfile, szDefault)
PSTR   szIniSectName;
LPSTR  szIniProfile;
PSTR   szDefault;
{
   char        szIniPortsRHS[150];
   char        szDrvRootName[MAX_PROF_LINE_LEN];
   char        szNearIniProfile[MAX_PROF_LINE_LEN];
   char        szPrtUpdData1[MAX_INF_LINE_LEN];
   char        szPrtUpdData2[MAX_INF_LINE_LEN];
   char        szIniPrtSect[MAX_PRNT_DESC];
   char        szIniIndexKey[MAX_PRNT_DESC];
   char        szPort[MAX_PORT_DESC];
   char        szPrinterModel[MAX_PRNT_DESC];
   char        szIndex[15];                  // 15 digit numerical string will suffice.
   char        szFlags[3];
   BOOL        bRetVal = FALSE;
   BOOL        bRet = TRUE;
   BOOL        bEndFlag = FALSE;
   int         iField = 2;
   int         i,iLen,iIndex;
   PINF        pinf;

   // Get me the right-hand side of the profile.

   GetProfileString(szIniSectName,szIniProfile,(LPSTR)"",szIniPortsRHS,sizeof(szIniPortsRHS));

   // Now get the key to lookup the upgrade info from prtupd.inf

   infParseField(szIniPortsRHS,1,szDrvRootName,sizeof(szDrvRootName));

   lstrcpy(szNearIniProfile,szIniProfile);  // I need a near pointer to this !

   // Now, lets see if we even have upgrade information for this driver.

   pinf = infFindSection(NULL,"printer.data");

   while( pinf ) {
      infParseField(pinf,0,szPrtUpdData1,sizeof(szPrtUpdData1));
      if ( lstrcmpi(szPrtUpdData1,szIniProfile) == 0 )
         break;
      pinf = infNextLine(pinf);
   }
   if (! pinf )
      return bRetVal;

   /*
    *   Ok, now we can upgrade the driver entries in win.ini. We do have to remember
    *   that under win 3.0 a single entry under the [printerports] section can denote
    *   multiple printer drivers.
    */
   infParseField(pinf,1,szIniIndexKey,sizeof(szIniIndexKey));  // Get "device" or "prtindex"  (from upd)
   infParseField(pinf,2,szIniPrtSect,sizeof(szIniPrtSect));   // Get "HPPCL," or equivelent. (from upd)
   iLen = lstrlen(szIniPrtSect);

   while ( !bEndFlag && infParseField(szIniPortsRHS,iField,szPort,sizeof(szPort)) ) {  // Get "COM1:" or equiv.

      /*  We need to figure out if this drivers win.ini configuration section name relies
       *  on port configuration information. Most printers do but the Epson driver under
       *  Win 3.0 only had a single config section regaurdless of how many epson printers
       *  you had installed and configured for.
       */
      infParseField(pinf,4,szFlags,sizeof(szFlags)); // Is this a "single configuration" driver?
      if (! szFlags[0] ) {
         lstrcat(szIniPrtSect,szPort);        // Create "HPPCL,COM1:" or equiv.
         i = lstrlen(szIniPrtSect);
         if ( szIniPrtSect[i-1] == ':' )     // Truncate colen if neccessary.
            szIniPrtSect[i-1] = '\0';        // "HPPCL,COM1"
      }
      /*  Now, we also need to find out if more than a single win.ini config section will
       *  exist for this printer, if only one section can exist regaurdless of port config
       *  we'll set the bEndFlag = TRUE;
       */
      infParseField(pinf,5,szFlags,sizeof(szFlags));  // Pay attention to multiple ports ?
      if ( szFlags[0] )
         bEndFlag = TRUE;
     
      /*  Now get the index from win.ini. looks like "device=n". For the cases where we
       *  do not find a printer index we will default to a specific printer by parsing
       *  the 3rd field from the [printer.data] section line in prtupd.inf.
       */

      if (! GetProfileString(szIniPrtSect,szIniIndexKey,(LPSTR)"",szIndex,sizeof(szIndex)) ) {
         infParseField(pinf,3,szIndex,sizeof(szIndex));
         DPRINTF(("Unconfigured printer, Using default index = %s\n",szIndex))
      }
      else
         DPRINTF(("Index parsed from win.ini = %s\n",szIndex))

      // Ok, now we can finaly get the update info from prtupd.inf !
      DPRINTF(("Lookup Upgrade info for: [%s] %s=%s\n",szIniPrtSect,szIniIndexKey,szIndex))

      /*  There is still one condition we have not covered here. If we are upgrading
       *  a postscript printer driver we may have to get the printer description string
       *  from the WPD file. To check for this situation we'll need to check to see if
       *  were updating a pscript driver and the printer index is > 32.
       */

      iIndex = atoi(szIndex);
      if ( (lstrcmpi(szDrvRootName,"pscript") == 0) &&  iIndex > 32 )
         bRet &= wsGetWPDInfo(iIndex,szDrvRootName,szPrinterModel);
      else {
         bRet &= infGetProfileString(NULL,szNearIniProfile,szIndex,szPrtUpdData2,sizeof(szPrtUpdData2));

         /*  Now, we'll remove this old printer install information from win.ini
          *  and we'll add the new printer install information to the
          *  ghPrintersToInstall list so that control panel will do the new
          *  driver install work for us.
          */

         bRet &= infParseField(szPrtUpdData2,1,szPrinterModel,sizeof(szPrinterModel));  // Get Model name.

         /*  If successful upgrade then remove old printer entry from
          *  [printerports] and [devices] sections of win.ini. Otherwise
          *  we'll leave the old ones alone.
          */
      }
      if ( bRet ) {
         DPRINTF(("Upgrading 3.0 %s driver to %s printer on %s\n",szNearIniProfile,szPrinterModel,szPort))
         if ( wsAddPrinterToList(szPrinterModel,szPort) ) {
            WriteProfileString(szIniSectName,szIniProfile,NULL);  // [printerports]
            WriteProfileString("devices",szIniProfile,NULL);      // [devices]
            bRetVal |= TRUE;
            // Only need to set the default one time.
            if (! bDefSet )
               bDefSet = wsDefaultHandler(szDrvRootName,szDefault,szPort,szPrinterModel);
         }
      }
      szIniPrtSect[iLen] = '\0';  // Truncate previous printer port.
      iField += 3;                // Advance to next printer if installed.
      bRet = TRUE;                // Re-set failure flag.
   }
   return bRetVal;
}

/* BOOL PRIVATE wsAddPrinterToList(PSTR szPrinterModel, PSTR szPort);
 *
 * Function will add printer information to the global "ghPrintersToInstall"
 * list. The printer information to be added is contained in the string
 * szPrtData.
 *
 * ENTRY: szPrinterModel - Pointer to string containing printer model description.
 *
 *        szPort - Pointer to string containing the printer port.
 *
 *  NOTE: printer list looks like:
 *
 *     Printer1/0Port1/0Printer2/0Port2/0...PrinterN/0PortN/0/0
 *     Notice that the list is doubly NULL terminated.
 *
 * EXIT: BOOL - TRUE == SUCCESS  FALSE == FAILURE.
 *
 */
BOOL PRIVATE wsAddPrinterToList(szPrinterModel, szPort)
PSTR   szPrinterModel;
PSTR   szPort;
{
   LPSTR    lpPrinters;
   BOOL     bSeek = FALSE;
   BOOL     bRetVal = FALSE;       // Init to failure condition.
   BOOL     bGlobalAlloc = FALSE;  // Init to realloc condition.
   unsigned uLen;
   long     dwBufLen;


   /*  Allocate memory for the printer to be installed.
    *  This is MAX_PRNT_DESC + Port Description String (LPT1 or COM1)
    *  + 2 Nulls, since Control Panel is expecting All strings to
    *  be NULL terminated as well as the whole list to be NULL terminated.
    */

   if ( ghPrintersToInstall ) {
      dwBufLen = GlobalSize(ghPrintersToInstall) + MAX_PRNT_DESC+MAX_PORT_DESC+3;
      if (! (ghPrintersToInstall = GlobalReAlloc(ghPrintersToInstall,dwBufLen,
                                                 GMEM_SHARE|GMEM_MOVEABLE)) )
         return bRetVal;
      bSeek = TRUE;
   }
   else {
      dwBufLen = MAX_PRNT_DESC+MAX_PORT_DESC+3;
      if (! (ghPrintersToInstall = GlobalAlloc(GMEM_SHARE|GMEM_MOVEABLE,dwBufLen)) )
         return bRetVal;
      bGlobalAlloc = TRUE;
   }
   lpPrinters = GlobalLock(ghPrintersToInstall);

   if ( bSeek ) {    // We need to seek to the end of an existing list.
      while ( *lpPrinters || *(lpPrinters+1) )  // List is doubly NULL terminated.
         ++lpPrinters;
      ++lpPrinters;
   }
   // Now were ready to add the new printer model to the list.

   uLen = lstrlen(szPrinterModel);

   if ( (uLen > 0) && (uLen <= MAX_PRNT_DESC) )
      lstrcpy(lpPrinters,szPrinterModel);  // Add the model name.
   else
      goto fail_unlock;

   lpPrinters += uLen + 1;     // Lastly, add the port to the list.
   uLen = lstrlen(szPort);

   if ( (uLen > 0) && (uLen <= MAX_PORT_DESC) )
      lstrcpy(lpPrinters,szPort);
   else
      goto fail_unlock;

   DPRINTF(("Printer %s on %s added to update list\n",szPrinterModel,szPort))

   lpPrinters += uLen + 1;
   *lpPrinters = '\0';        // Terminate the list.
   bRetVal = TRUE;

fail_unlock:
   GlobalUnlock(ghPrintersToInstall);
   if ( bGlobalAlloc && bRetVal == FALSE ) {
      GlobalFree(ghPrintersToInstall);
      ghPrintersToInstall = 0;
   }
   return bRetVal;
}

/* HANDLE FAR PASCAL wsGetSectionProfiles(PSTR szSection);
 *
 * Function will return a pointer to a list of profile strings from the
 * win.ini section identified by the first argument.
 *
 * ENTRY: szSection - Pointer to win.ini section name
 *
 * EXIT: HANDLE - Memory handle to buffer containing profile string. NULL on
 *                failure.
 *
 */
HANDLE FAR PASCAL wsGetSectionProfiles(szSection)
PSTR  szSection;
{
   HANDLE   hBuf;
   HANDLE   hTemp;
   LPSTR    lpBuf;
   unsigned Amt = 1024;
   int      nSize;

   // Now, we need to allocate memory to facilitate reading all the profile
   // strings from the [oldfonts] section.

   if (! (hBuf = GlobalAlloc(GMEM_MOVEABLE,(DWORD)Amt)) )
      return NULL;

   if (! (lpBuf = GlobalLock(hBuf)) )
      goto err_free;

   if (! (nSize = GetProfileString(szSection,NULL,(LPSTR)"",lpBuf,Amt)) )
      goto err_unlock_free;

   while( nSize == (int)(Amt - 2) ) {

      /* If we enter this loop, then the original memory allocation above
         was not large enough to hold all the profile strings from the
         [old] section. Bummer !! We'll try for 1kb more. */

      GlobalUnlock(hBuf);
      Amt += 512;

      if (! (hTemp = GlobalReAlloc(hBuf,(DWORD)Amt,GMEM_MOVEABLE)) )
         goto err_free;
      else
         hBuf = hTemp;

      if (! (lpBuf = GlobalLock(hBuf)) )
         goto err_free;

      if (! (nSize = GetProfileString(szSection,NULL,(LPSTR)"",lpBuf,Amt)) )
         goto err_unlock_free;

   }
   GlobalUnlock(hBuf);
   DPRINTF(("Section rename succeded !!\n"))
   return hBuf;

err_unlock_free:
   DPRINTF(("GetProfileString(%s,NULL,(LPSTR),lpBuf,%i) failed !!\n",(LPSTR)szSection,Amt))
   GlobalUnlock(hBuf);

err_free:
   DPRINTF(("Global Lock Failed !!!\n"))
   GlobalFree(hBuf);
   return NULL;
}

/* BOOL PRIVATE wsGetWPDInfo(int iIndex, PSTR szWinIniSect, PSTR szPrinterModel);
 *
 * This function operates on pscript drivers utilizing WPD files. This
 * function is responsible for extracting the correct printer description
 * string from the WPD file.
 *
 * ENTRY: iIndex - Int, this is the printer index number.
 *
 *        szWinIniSect - Pointer to string containing win.ini section
 *                       from which we can get the name of the WPD file
 *                       were concerned with.
 *
 *        szPrinterModel - char* This is a pointer to a char buffer into
 *                         which the printer description will be placed.
 *
 * EXIT: BOOL As to success or failure. TRUE == Sucess FALSE == Failure.
 *
 */
BOOL PRIVATE wsGetWPDInfo(iIndex, szWinIniSect, szPrinterModel)
int  iIndex;
PSTR szWinIniSect;
PSTR szPrinterModel;
{
   int   iExtPrn;
   char  szNum[4];           // Plenty big.
   char  szProf[MAXSTR];
   char  szWPD[MAX_FILE_SPEC];

   iExtPrn = iIndex - 32;         // Calculate WPD lookup index.

   wsprintf(szNum,"%i",iExtPrn);  // Convert long to string.

   wsLoadSz(IDS_PRINTER,szProf,sizeof(szProf));
   
   lstrcat(szProf,szNum);   // Prease profile for lookup.

   GetProfileString(szWinIniSect,szProf,(LPSTR)"",szWPD,sizeof(szWPD));

   if ( szWPD[0] )
      lstrcat(szWPD,".WPD");
   else
      return FALSE;

   // Now, we have the name of the WPD file in szWPD, procede to suck out the description.

   return wsGetWPDDescription(szWPD,szPrinterModel);
}

/* BOOL PRIVATE wsGetWPDDescription(PSTR szWPDName, PSTR szPrinterModel);
 *
 * This function will extract the printer description from the WPD file
 * specified as the first argument. The Printer model name will be returned
 * in the buffer pointed to by the second argument.
 *
 * ENTRY: szWPDName - Pointer to string, WPD filename to be read.
 *
 *        szPrinterModel - Pointer to buffer of sufficent size to
 *                         hold a printer descritpion name (32 chars.)
 *
 * EXIT: BOOL as to success or failure.
 *       TRUE == Success, FALSE == Failure.
 *
 */
BOOL PRIVATE wsGetWPDDescription(szWPDName, szPrinterModel)
PSTR  szWPDName;
PSTR  szPrinterModel;
{
   OFSTRUCT      of;
   PPRINTER      pPrinter;
   PS_RES_HEADER header;
   int           fh;
   unsigned      cb;
   BOOL          bRetVal = FALSE;

   if( (fh = OpenFile(szWPDName, &of, OF_READ|OF_SHARE_DENY_NONE)) == -1 )
      return FALSE;

   DPRINTF(("Extracting Printer Description from %s\n",of.szPathName))

	if (_lread(fh, (LPSTR)&header, sizeof(header)) != sizeof(header))
      goto FAIL_CLOSE;

	cb = header.cap_len; 		        // get the cap size
	_llseek(fh, header.cap_loc, 0);	  // position the file pointer

	if (!(pPrinter = (PPRINTER)LocalAlloc(LPTR, cb)))
      goto FAIL_CLOSE;
	
	if ( _lread(fh, (LPSTR)pPrinter, cb) != cb )
      goto FAIL_FREE;

   if ( lstrlen(pPrinter->Name) <= 32 ) {       // Check length for safety.
      lstrcpy(szPrinterModel,pPrinter->Name);
      bRetVal = TRUE;
   }
   /*
    *  Ok, last thing we need to do is the nick name translation. We do this
    *  because some of the printer description string in WPD files are not
    *  really suitable for user level consumption.
    */
   PatchName(szPrinterModel);

FAIL_FREE:
   LocalFree((HANDLE)pPrinter);

FAIL_CLOSE:
   _lclose(fh);

   return bRetVal;
}

/* BOOL PRIVATE wsDefaultHandler(PSTR szPrtProf,PSTR szDefault,PSTR szPort, PSTR szPrinterModel);
 *
 * Function will take care of determining whether or not the printer identified
 * by the args szDefault and szPort is the default device and if so will update
 * the device= line in the [windows] section of win.ini.
 *
 * ENTRY: szPrtProf - char* to string describing the printer being
 *                    upgraded. This string will match the 2nd field
 *                    on the device= line in win.ini. It will be of
 *                    the form "HPPCL" or "PSCRIPT" ect.
 *
 *        szDefault - char* to RHS of device= line from the [windows] section
 *                    of win.ini.
 *
 *        szPort - char* to port description, ie "LPT1:" COM1:".
 *
 *        szPrinterModel - char* to new 3.1 model description.
 *
 * EXIT: BOOL - TRUE  == Printer was setup as the default.
 *              FALSE == Printer was not setup as the default.
 *
 */
BOOL PRIVATE wsDefaultHandler(szPrtProf,szDefault,szPort,szPrinterModel)
PSTR szPrtProf;
PSTR szDefault;
PSTR szPort;
PSTR szPrinterModel;
{
   char   szDef[256];

   DPRINTF(("Should %s be set as the default ?\n",szPrinterModel))
   infParseField(szDefault,3,szDef,sizeof(szDef));
   if (! lstrcmpi(szDef,szPort) ) {
      infParseField(szDefault,2,szDef,sizeof(szDef));
      if (! lstrcmpi(szDef,szPrtProf) ) {

         // Now we've determined we need to set this printer as the default.
         // Build the new default printer RHS string.

         lstrcpy(szDef,szPrinterModel);
         lstrcat(szDef,",");
         lstrcat(szDef,szPrtProf);
         lstrcat(szDef,",");
         lstrcat(szDef,szPort);

         WriteProfileString(szWindows,szDevice,NULL);    // Remove Old device=
         WriteProfileString(szWindows,szDevice,szDef);   // Add new device=
         DPRINTF(("Set %s to be the default printer\n",szPrinterModel))
         return TRUE;
      }
   }
   return FALSE;
}

/* BOOL PRIVATE PatchName(PSTR pszPrtName);
 *
 * PatchName: Searches the WPD_NickNames table in prtupd.inf for pszPrtName,
 * and replaces  pszPrtName with substituted name if found. The return value
 * indicates* whether the printer name was substituted.
 *
 * ENTRY: pszPrtName - Pointer to printer description string that is to
 *                     be patched.
 *
 * EXIT: BOOL - TRUE  indicates name was patched.
 *              FALSE indicates name was not patched.
 */
BOOL PRIVATE PatchName(PSTR pszPrtName)
{
   char szMatch[MAX_PRNT_DESC];
   char *pSrc,*pDst;
   PINF pinf;

   pinf = infFindSection(NULL,"WPD_NickNames");

   while( pinf ) {
      infParseField(pinf,1,szMatch,sizeof(szMatch));
      pSrc = szMatch;
      pDst = pszPrtName;

      /* find first non-matching character or EOS */
      while (*pSrc == *pDst && *pSrc) {
          ++pSrc;
          ++pDst;
      }
      /* if we hit end of source string then the prefix matched */

      if (!*pSrc) {
         infParseField(pinf,2,pszPrtName,MAX_PRNT_DESC);
         DPRINTF(("PatchName: %s translates to %s\n",szMatch,pszPrtName))
         return TRUE;
      }
      pinf = infNextLine(pinf);
   }
   return FALSE;
}











