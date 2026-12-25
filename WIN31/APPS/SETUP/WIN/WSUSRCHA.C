/***************************************************************************

MODULE: wsusrcha.c - Procedures to handle app searching (during app install)


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   Toddla            1/1/88      Created

   PAK               1/10/91     Fixed Bug #2123.  In cases where GetExeInfo
                                 tries to open a locked file, the system
                                 error dialog box was not being cleared
                                 because of the tight loop for finding apps.
                                 Now, when GetExeInfo returns failure for
                                 whatever reason a wsYield call will let
                                 DeskWndProc repaint the screen.

   PAK               2/27/91     Modifications to allow exe conflicts and
                                 pif file optimizations.  The search for
                                 apps has also been modified.  Both app types
                                 (Windows and Non-Windows) have been combined
                                 into a single group (Applications)

   PAK               7/23/91     Modifications to increase functionality of
                                 app searching.  Any combination of drives
                                 and Path can be selected for the purpose
                                 of being searched for applications.

***************************************************************************/
#include "winenv.h"
#include <winnet.h>
#include "sulib.h"
#include "ws.h"
#include "pro.h"
#include "newexe.h"
#include "frogman.h"
#include "wsuapps.h"

#ifdef WIN32S
#include "w32sys.h"
#endif

extern HWND ghWnd;

// Private Definitions

#define DSK2DIR_RATIO 2

void PRIVATE InitializeSearchDS(PDSDISK *, PDSPATH *);
BOOL PRIVATE AppSearchDir(HWND, PSTR, int, BOOL);
void PRIVATE FindExecutables(HWND, char *);
void PRIVATE RemoveTailFill(LPSTR lpsz);

/***************************************************************************

SpecifySearchPattern
--------------------

DESCRIPTION:

   This procedure will determine the disks/directories which will be
   searched for applications that can run with windows.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/20/91     Created

***************************************************************************/
BOOL PUBLIC SpecifySearchPattern(HWND hwnd, PDSDISK *ppdsDisk,
                                 PDSPATH *ppdsPath, BOOL *pbSearchPath,
                                 BOOL bInteractive)
{
   PDSDISK  pdsDisk;
   BOOL     bRetVal = TRUE;

   InitializeSearchDS(ppdsDisk, ppdsPath);

   /* If there are no disks and no path, then abort */
   if (!*ppdsDisk && !*ppdsPath)
      return FALSE;

   if (bInteractive)
   {
      if (fDialogWithlParam(DLG_APPSEARCH, hwnd, wsAppSearchDlg,
                            MAKELONG(*ppdsDisk,pbSearchPath)) != ID_OK)
         bRetVal = FALSE;
   }
   else
   {
      /* If Automated, search all Local Disks and PATH */
      for (pdsDisk = *ppdsDisk; pdsDisk; pdsDisk = pdsDisk->pNext)
      {
         if (pdsDisk->bLocal)
            pdsDisk->bSearch = TRUE;
         else
            /* Local disks are first in linked list, at first non-local
            disk, break */
            break;
      }
      *pbSearchPath = TRUE;
   }
   return bRetVal;
}

/***************************************************************************

InitializeSearchDS
------------------

DESCRIPTION:

   This procedure will initialize the search Data structures.  These data
   structures are used in the determination of where setup will be searching
   for applications, as well as the execution of the search.

   Some data structure initialization code need not be performed as the
   LocalAlloc is called with ZERO_INIT flag. (See definition for LPTR below)

   #define LPTR      (LMEM_FIXED | LMEM_ZEROINIT)


HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/20/91     Created

***************************************************************************/
void PRIVATE InitializeSearchDS(PDSDISK *ppdsDisk, PDSPATH *ppdsPath)
{
   int      aiDisks[26], iNumDisks, i;
   BOOL     abLocal[26] = {0,0,0,0,0,0,0,0,0,0,0,0,0,
                           0,0,0,0,0,0,0,0,0,0,0,0,0};
   PDSDISK  pdsDisk;
   PDSPATH  pdsPath, pdsp;
   char     szDesc[MAX_DRIVE_DESC], c;
   LPSTR    lpPath;
   WORD     wSize;
   BOOL     bFirstPass;

   iNumDisks = GetFixedDisks(aiDisks); /* Get LOCAL disks */

   if (iNumDisks > 0)
   {
      *ppdsDisk = pdsDisk = (PDSDISK)LocalAlloc(LPTR, sizeof(DSDISK));

      /* point to first local disk */
      i = 1;
      while (pdsDisk)
      {
         pdsDisk->bSearch = FALSE;
         pdsDisk->bLocal = TRUE;

         /* Set Drive index as Local */
         abLocal[aiDisks[i-1]] = TRUE;

         /* Set description string to "X: (Local Drive)" */
         pdsDisk->szDesc[0] = (char)(aiDisks[i-1] + 'A');
         pdsDisk->szDesc[1] = ':';
         pdsDisk->szDesc[2] = ' ';
         lstrcpy(&(pdsDisk->szDesc[3]), wsLoadSz(IDS_LOCAL_DRIVE,NULL,0));

         /* Have we done all disks? */
         if (i == iNumDisks)
            break;
         else
         {
            /* loop condition will verify success of LocalAlloc */
            pdsDisk->pNext = (PDSDISK)LocalAlloc(LPTR, sizeof(DSDISK));
            pdsDisk = pdsDisk->pNext;
         }
         /* Point to next local disk */
         i++;
      }
      /* Tie off list, although we might be adding remote disks */
      if (pdsDisk)
         pdsDisk->pNext = NULL;
   }

   lpPath = lgetenv("PATH");

   if (!lpPath || !(c = *lpPath))
      return;

   bFirstPass = TRUE;

   while (c)
   {
      /* lpPath is pointing at beginning of possible valid PATH element */
      while (c)
      {
         /* Is current PATH element Drive qualified */
         if (!c || (ISCHAR(c) && (*(lpPath+1) == ':')))
            break;

         /* Find Next ';' */
         while (c && (c != ';'))
         {
            lpPath = AnsiNext(lpPath);
            c = *lpPath;
         }

         /* Point to char following ';' */
         if (c)
            c = *(++lpPath);
      }

      if (!c)
         break;
      
      /* We have found a drive qualified element in PATH! */
      pdsp = (PDSPATH)LocalAlloc(LPTR, sizeof(DSPATH));

      /* If local Alloc Fails, no point in continuing */
      if (!pdsp)
         break;

      if (bFirstPass)
      {
         *ppdsPath = pdsp;
         bFirstPass = FALSE;
      }
      else
         /* Tie-off previous entry */
         pdsPath->pNext = pdsp;

      pdsPath = pdsp;

      pdsPath->bSearch = FALSE;

      /* Is drive part of list of Local disks?
         If not, add to list of remote drives */
      if (!abLocal[UPCASE(c) - 'A'])
      {
         /* Add to abLocal so we don't display remote drive more than
            once (if it is on Path more than once). */
         abLocal[UPCASE(c) - 'A'] = TRUE;

         /* Tie off previous entry of linked list */
         pdsDisk->pNext = (PDSDISK)LocalAlloc(LPTR, sizeof(DSDISK));

         /* Start Next entry */
         pdsDisk = pdsDisk->pNext;

         /* if LocalAlloc fails don't break, finish Path element */
         if (pdsDisk)
         {
            pdsDisk->bSearch = FALSE;
            pdsDisk->bLocal = FALSE;

            pdsDisk->szDesc[0] = (char)UPCASE(c);
            pdsDisk->szDesc[1] = ':';
            pdsDisk->szDesc[2] = '\0'; /* temporarily set to NULL */

            wSize = sizeof(szDesc);
            if (WNetGetConnection(pdsDisk->szDesc, szDesc, &wSize) !=
                                                               WN_SUCCESS)
               wsLoadSz(IDS_UNKNOWN_DRIVE, szDesc, sizeof(szDesc));

            pdsDisk->szDesc[2] = ' '; /* Replace NULL with ' ' */
            lstrcpy(&(pdsDisk->szDesc[3]), szDesc);
         }
      }

      /* Copy current path element to directory field of DSPATH */
      i = 0;
      while (c && (c != ';') && (!ISFILL(c)))
      {
         if (IsDBCSLeadByte(*lpPath))
         {
            pdsPath->szDir[i++] = *lpPath++;
            c = *lpPath;
         }
         pdsPath->szDir[i++] = *lpPath++;
         c = *lpPath;
      }
      pdsPath->szDir[i] = '\0';

      if (!c)
         break;

      /* lpPath is pointing at FILL or ';' */
      while ((c == ';') || ISFILL(c))
      {
         lpPath = AnsiNext(lpPath);
         c = *lpPath;
      }
      /* lpPath is pointing at beginning of possible valid PATH element */
   }

   /* Tie off both linked lists */
   if (pdsPath)
      pdsPath->pNext = NULL;

   if (pdsDisk)
      pdsDisk->pNext = NULL;
}

/***************************************************************************

wsAppSearchDlg
--------------

DESCRIPTION:

   This dialog procedure asks the user where he wants to search for
   applications.
                  

HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/28/91     Created

***************************************************************************/
BOOL EXPORT wsAppSearchDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   static PDSDISK pdsDisk;
   static BOOL    *pbSearchPath;
   PDSDISK        pds;
   HWND           hLB;
   int            i;

   switch (wMsg)
   {
      case WM_SYSCOMMAND:  // suppress taskman
         if (wParam != SC_TASKLIST)
            return FALSE;
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_LB_DISKS:
               if (SendDlgItemMessage(hDlg, wParam, LB_GETSELCOUNT, 0, 0L))
               {
                  EnableWindow(GetDlgItem(hDlg, ID_OK), TRUE);
                  SendMessage(hDlg, DM_SETDEFID, ID_OK, 0L);
               }
               else
               {
                  SendMessage(hDlg, DM_SETDEFID, ID_HELP, 0L);
                  EnableWindow(GetDlgItem(hDlg, ID_OK), FALSE);
               }
               break;

            case ID_OK:
               hLB = GetDlgItem(hDlg, ID_LB_DISKS);

               /* Do we want to search PATH? */
               *pbSearchPath = (BOOL)SendMessage(hLB, LB_GETSEL, 0, 0L);

               /* Which disks do we want to search? */
               for (pds = pdsDisk, i = 1; pds; pds = pds->pNext, i++)
                  pds->bSearch = (BOOL)SendMessage(hLB, LB_GETSEL, i, 0L);

               EndDialog(hDlg, ID_OK);
               break;

            case ID_CANCEL:
               EndDialog(hDlg, ID_CANCEL);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
         pdsDisk = (PDSDISK)LOWORD(dwParam);
         pbSearchPath = (BOOL *)HIWORD(dwParam);

         hLB = GetDlgItem(hDlg, ID_LB_DISKS);

         SendMessage(hLB, LB_ADDSTRING, 0,
                     (LONG)(LPSTR)wsLoadSz(IDS_SEARCHPATH, NULL, 0));

         for (pds = pdsDisk; pds; pds = pds->pNext)
            SendMessage(hLB, LB_ADDSTRING, 0, (LONG)(LPSTR)pds->szDesc);

         SendMessage(hLB, LB_SETSEL, 1, 0L);
         SetFocus(hLB);
         wsDlgInit(hDlg);
         return FALSE; /* Focus has been set to DISK LB */

      default:
         return FALSE;
   }
   return TRUE;
}

/***************************************************************************

SearchForApps
-------------

DESCRIPTION:

   This procedure will search the various drives for applications.
   The locations where the search is conducted is determined by the
   user in wsAppSearchDlg.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/13/91     Created

***************************************************************************/
void PUBLIC SearchForApps(HWND hwnd, PDSDISK pdsDisk, PDSPATH pdsPath,
                          BOOL bSearchPath)
{
   BOOL     abSrch[26] = {0,0,0,0,0,0,0,0,0,0,0,0,0,
                           0,0,0,0,0,0,0,0,0,0,0,0,0};
   int      iSrchElem = 0;
   PDSDISK  pdsDskTmp;
   PDSPATH  pdsPthTmp;


   gbProgressCancel = FALSE;
   wsStartWait();
   EnableHelp(FALSE);

   /* Determine how many disks we are going to search */
   for (pdsDskTmp = pdsDisk; pdsDskTmp; pdsDskTmp = pdsDskTmp->pNext)
   {
      if (pdsDskTmp->bSearch)
      {
         abSrch[pdsDskTmp->szDesc[0] - 'A'] = TRUE;
         /* Disks have a weight of 2 */
         iSrchElem += DSK2DIR_RATIO;
      }
   }

   /* Do we want to search path? If yes, find disks in path that are
      not currently being searched */
   /* Determine which elements of PATH we are going to search */
   if (bSearchPath)
   {
      for (pdsPthTmp = pdsPath; pdsPthTmp; pdsPthTmp = pdsPthTmp->pNext)
      {
         if (!abSrch[pdsPthTmp->szDir[0] - 'A'])
         {
            pdsPthTmp->bSearch = TRUE;
            /* Directories have a weight of 1 */
            iSrchElem++;
         }
      }
   }

   if (iSrchElem == 0)
      return;

   ProOpen(hwnd, DLG_PROGRESS_GENERIC, wsLoadSz(IDS_CANCELSEARCH, NULL, 0));
   ProSetBarPos(0);
   ProSetBarRange(RANGE);

   for (pdsDskTmp = pdsDisk; pdsDskTmp; pdsDskTmp = pdsDskTmp->pNext)
   {
      if (!pdsDskTmp->bSearch)
         continue;

      DPRINTF(("Searching %s\n", pdsDskTmp->szDesc))
      ProPrintf(ID_STATUS1, wsLoadSz(IDS_SEARCHINGDISK,NULL,0),
                pdsDskTmp->szDesc);

      /* Root qualify and Null termintate description string for passing
         to AppSearchDir */
      pdsDskTmp->szDesc[2] = '\\';
      pdsDskTmp->szDesc[3] = '\0';

      if (!AppSearchDir(hwnd, pdsDskTmp->szDesc,
                        (RANGE/iSrchElem)*DSK2DIR_RATIO, TRUE))
         break;
   }

   if (!gbProgressCancel)
   {
      ProPrintf(ID_STATUS1, wsLoadSz(IDS_SEARCHINGPATH,NULL,0));

      for (pdsPthTmp = pdsPath; pdsPthTmp; pdsPthTmp = pdsPthTmp->pNext)
      {
         if (pdsPthTmp->bSearch)
            if (!AppSearchDir(hwnd, pdsPthTmp->szDir,RANGE/iSrchElem,FALSE))
               break;
      }
   }

   ProSetBarPos(RANGE);
   ProClose();
   EnableHelp(TRUE);
   wsEndWait();
}

/***************************************************************************

AppSearchDir
------------

DESCRIPTION:

   This procedure will look for executables in the specified directory.  If
   the recursion paramater is set to TRUE,  the subdirectories of the
   specified directory will be searched in the same way.  If the user has
   clicked the Cancel Search button the global gbProgressCancel will be set
   and the search for apps will be terminated.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/28/91     Created

***************************************************************************/
BOOL PRIVATE AppSearchDir(HWND hwnd, PSTR szDir, int range, BOOL fRecurse)
{
   BOOL     f;
   int      n;
   FCB      fcb;
   char     szPath[MAXPATHLEN + MAX_FILE_SPEC];

   /*
    * Look for escape key or other critical things.
    */
   wsYield(ghWnd); // Has User Tried to Cancel Search

   if (gbProgressCancel)
      return FALSE;

   OemToAnsi(szDir, szPath);
   ProPrintf(ID_STATUS2, szPath);

   /* Make sure there is room for a short filename on the tail of szDir.
      i.e ......\x.exe. */
   if (lstrlen(szDir) > (PIFSTARTLOCSIZE - (1+1+1+3+1)))
   {
      DPRINTF(("Dir TOO LONG: %s\n",szDir));
      ProDeltaPos(range);
      return TRUE;
   }

   DPRINTF(("Searching Dir: %s\n", szDir));

   /* Look for .EXE's .COM's and .BAT's */
   FindExecutables(hwnd, szDir);

   if (!fRecurse)
   {
      ProDeltaPos(range);
      return TRUE;
   }

   /*
    *  recurse down all other directories
    */
   lstrcpy(szPath, szDir);
   catpath(szPath, "*.*");
   f = DosFindFirst(&fcb, szPath, ATTR_DIR);

   /*
    * count directories
    */
   for (n=0; f; f = DosFindNext(&fcb))
   {
      if ((fcb.Attr & ATTR_DIR) && fcb.szName[0] != '.')
         n++;
   }

   if (n == 0)
      ProDeltaPos(range);
   else
   {
      range /= n;
      f = DosFindFirst(&fcb,szPath,ATTR_DIR);
      while (f)
      {
         if ((fcb.Attr & ATTR_DIR) && fcb.szName[0] != '.')
         {
            lstrcpy(szPath, szDir);
            catpath(szPath, fcb.szName);
            if (!AppSearchDir(hwnd, szPath, range, fRecurse))
               return FALSE;
         }
         f = DosFindNext(&fcb);
      }
   }
   return TRUE;
}

/***************************************************************************

FindExecutables
---------------

DESCRIPTION:

   This procedure will search the specified directory for files with
   ".exe", ".com", or ".bat" extensions.  If such a file is found and is
   determined to be a Windows App (only .exe files can be Windows Apps)
   or a DOS app contained in the APPS.INF file it is added to the list of
   Found Applications.  If the user has clicked the Cancel Search button
   the global gbProgressCancel will be set and the search for executables
   will be terminated.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/26/91     Created

***************************************************************************/
void PRIVATE FindExecutables(HWND hwnd, char *szDir)
{
   FCB   fcb;
   char  szExeName[MAXPATHLEN + MAX_FILE_SPEC];
   PINF  pinf;
   int   i;
   BOOL  bFound;


   for (i = 0; i < NUM_EXE_TYPES ; i++)
   {
      lstrcpy(szExeName, szDir);
      catpath(szExeName, gszExeType[i]);

      if (bFound = DosFindFirst(&fcb, szExeName, ATTR_FILES))
      {
         while (bFound)
         {
            wsYield(ghWnd); // has user tried to Cancel Search
            if (gbProgressCancel)
               return;

            lstrcpy(szExeName,szDir);
            catpath(szExeName,fcb.szName);

            /* Make sure app fits in PAPP.szExe field */
            if (lstrlen(szExeName) < PIFSTARTLOCSIZE)
            {
               if ((i == EXE) && IsWinApp(szExeName))
               {
                  if (!OnDontFindList(szExeName))
                     FoundApp(hwnd, szExeName, NULL);
               }
               else if (InAppsInf(fcb.szName, &pinf, i))
               {
                  if (FoundApp(hwnd, szExeName, pinf))
                     ProToTop();  // Conflict dialog was up, return Focus
                                 // to DLG_PROGRESS_APPSEARCH
               }
            }
            bFound = DosFindNext(&fcb);
         }
      }
   }
}

/***************************************************************************

IsWinApp
--------

DESCRIPTION:

   This procedure will read the exe header to determine if the Application is
   a Windows App.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               1/12/91     Fixed Bug #2123

***************************************************************************/
BOOL PUBLIC IsWinApp(PSTR szExe)
{
   struct new_exe newexe;
   WORD    fFAPI;

   if (GetExeInfo(szExe,&newexe,sizeof(newexe),GEI_EXEHDR))
      {
      if (!(newexe.ne_flags & NENOTP))
         {
         switch (NE_TYPE(newexe))
            {
            case 0:             // Unknown EXE type, may be a windows exe
               /*
                * Assume this file is a Windows App iff:
                *     it has a "expected windows version" value or
                *     it test's FALSE as a FAPI app
                */
               if (newexe.ne_expver != 0)
                  return TRUE;
               GetExeInfo(szExe,&fFAPI,sizeof(fFAPI),GEI_FAPI);
               return !fFAPI;

            case 2:             // Windows EXE type
               return TRUE;

            default:            // Definitly NOT a windows EXE (DOS4 or OS/2)
               return FALSE;
            }
         }
      return FALSE;
      }
#ifdef WIN32S
   if (IsPEFormat(szExe, NULL))
      return TRUE;
#endif
   return FALSE;
}

/***************************************************************************

OnDontFindList
--------------

DESCRIPTION:

   This procedure will determine if the specified Windows App is contained
   in the [dontfind] section of APPS.INF.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/28/91     Created

***************************************************************************/
BOOL PUBLIC OnDontFindList(char path[])
{
   PINF pinf;
   char *file;

   file = FileName(path);

   for (pinf = infFindSection(NULL, wsLoadSz(IDS_DONTFINDAPPS, NULL, 0));
        pinf; pinf = infNextLine(pinf))
      if (!lstrcmpi(file, pinf))
         return TRUE;

   return FALSE;      // not on this list
}



/***************************************************************************

InAppsInf
---------

DESCRIPTION:

   This procedure will do a binary search for the specified application in
   the previously generated table (gppszTable) of applications found in
   APPS.INF.  If found, the line from the inf file corresponding to the
   specified app is retruned in ppinf.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/1/91      Created

***************************************************************************/
BOOL PUBLIC InAppsInf(char *pszName, PINF *ppinf, int iExeType)
{
   char  szExeName[MAX_FILE_SPEC];
   char  *pszExeName = pszName;
   BOOL  bFound = FALSE;
   int   iCurr, iFirst, iLast, iCmpRes;
   

   if (lstrlen(pszName) < 5)
      return FALSE;

   pszExeName = FileName(pszName);
   lstrcpy(szExeName, pszExeName);
   pszExeName = szExeName;

   if (lstrlen(pszExeName) < 5)
      return FALSE;

   while (*pszExeName++)
      ;

   pszExeName -= 5;
   if (*pszExeName != '.')
      return FALSE;

   // replace '.' with NULL
   *pszExeName = '\0';

   iFirst = 0;
   iLast = giExeNum[iExeType] - 1;
   iCurr = (iLast - iFirst) / 2;

   while (iLast >= iFirst)
      {
      iCmpRes = lstrcmpi(szExeName, gpprTable[iExeType][iCurr].pszName);

      if (iCmpRes < 0)
         {
         iLast = iCurr - 1;
         iCurr = (iLast + iFirst) / 2;
         }
      else if (iCmpRes > 0)
         {
         iFirst = iCurr + 1;
         iCurr  = (iLast + iFirst) / 2;
         }
      else 
         {
         bFound = TRUE;
         break;
         }
      }
   if (bFound)
      {
      *ppinf = gpprTable[iExeType][iCurr].pInf;
      return TRUE;
      }
   else
      return FALSE;
}

/***************************************************************************

FoundApp
--------

DESCRIPTION:

   This procedure will add the specified application to the linked list of
   Found Applications (pAppsFound). THe app will be added at the end of the
   list.

   If the application is a DOS app, and is a name which is known to be
   ambiguous, a dialog will ask the user to identify the app which the
   specified name corresponds to.

   If the application is a DOS app which has several PIF files (various
   versions and/or optimizations), an entry for each version/optimization
   is made in the list of Found Apps.

   This procedure will return TRUE if the Conflict Dialog has been
   called, FALSE otherwise.  This is needed to know when to call ProToTop
   to bring the Progress Dialog back to the Top.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/27/91     Added Conflict resolution and DOS app
                                 optimizations.

***************************************************************************/
BOOL PUBLIC FoundApp(HWND hwnd, PSTR szExe, PINF pinf)
{
   PAPP  papp;
   char  buf[MAXSTR];
   char  bufTmp[MAXSTR];
   char  szInfEntry[MAX_PROF_LINE_LEN];
   char  szTmp[MAX_INF_LINE_LEN];
   PINF  pinfLine;
   int   iNumOptimizations;
   BOOL  bDlgCall = FALSE;

   papp = (PAPP)LocalAlloc(LPTR, sizeof(APP));
   WinAssert(papp);

   if (!papp)
      return bDlgCall;

   lstrcpy(papp->szExe, szExe);

#ifdef DO_PATCH
   papp->szPatch[0] = 0;   // no patch for DOS Apps, no patch by default
#endif

   // did we find a DOS app ?
   if (pinf)
   {
      // determine if there is a conflict
      *szInfEntry = 0;
      infParseField(pinf,PF_CONFLICT,szInfEntry,sizeof(szInfEntry));

      // Temporarily assign name and pinf to papp
      papp->pinf = pinf;
      // if anything written in conflict field than there is a conflict
      if (*szInfEntry)
      {
         bDlgCall = TRUE;
         if (!fDialogWithlParam(DLG_APP_CONFLICT, hwnd, wsAppConflictDlg,
                                                   (long)(WORD)papp))
         {
            LocalFree((HANDLE)papp);
            return bDlgCall;
         }
      }

      papp->bDupDlg = TRUE;

      // either No Conflict or it has been resolved.
      // pinf is no longer valid, papp->pinf is pinf chosen in conflict dlg.
      infParseField(papp->pinf, PF_NAME, szTmp,sizeof(szTmp));
      DBCS_Truncate(szTmp, MAXDESCRIPTION);
      lstrcpy(papp->szName, szTmp);

      DPRINTF(("Found App: exe:%s name:%s\n", papp->szExe, papp->szName))
      OemToAnsi(papp->szName, buf);

      LoadString(hInstWS, IDS_FOUNDAPP, bufTmp, MAXSTR);
      ProPrintf(ID_STATUS3, (LPSTR)bufTmp, (LPSTR)buf);

      // determine if there are optimizations
      *szInfEntry = 0;
      infParseField(papp->pinf, PF_OPTIMIZE, szInfEntry,sizeof(szInfEntry));
      if (*szInfEntry)
      {
         pinfLine = infFindSection(NULL,szInfEntry);
         iNumOptimizations = 0;
         do
         {
            // Finish up the previous papp
            if (pAppsFound) // There is at least one App on the linked list
            {
               pPrevApp->pNext = papp;
               papp->pNext = NULL;
            }
            else
               pAppsFound = papp;  // This is the first App to be found

            pPrevApp = papp;
            papp->pNext = NULL;

            // Start a new one (papp)
            papp = (PAPP)LocalAlloc(LPTR, sizeof(APP));
            WinAssert(papp);
            if (!papp)
               return bDlgCall;

            lstrcpy(papp->szExe, szExe);

#ifdef DO_PATCH
            papp->szPatch[0] = 0;
#endif

            papp->pinf = pinfLine;
            infParseField(pinfLine, PF_NAME, szTmp,sizeof(szTmp));
            DBCS_Truncate(szTmp, MAXDESCRIPTION);
            lstrcpy(papp->szName, szTmp);

            iNumOptimizations++;

            if (iNumOptimizations == MAX_NUM_OPTIMIZATIONS)
               break;

         } while (pinfLine = infNextLine(pinfLine));
      }
   }
   else // we Found a Win app
   {
      char szName[MAXSTR];
      char *pszTmp;
      WORD wLen;

      /* Determine what to use as the title for the Progman Icon.
       * Some EXE files have LONG exe descriptions.  if the 
       * description in the EXE is too long use the MODULE name 
       * instead
       */

      WinAssert(MAXDESCRIPTION < MAXSTR);

#ifdef WIN32S
      if (!GetExeInfo(szExe, szName, sizeof(szName), GEI_DESCRIPTION))
      {
         //
         // The only reason for failing the GetExeInfo call is if the
         // exe is PE format.  In that case, call the w32sys api to extract
         // the description.  Initialize szName to the empty string ahead of
         // time in case the second call fails.
         //
         szName[0] = '\0';
         GetPEExeInfo(szExe, szName, sizeof(szName), GPEI_DESCRIPTION);
      }
#else
      GetExeInfo(szExe, szName, sizeof(szName), GEI_DESCRIPTION);
#endif

      //
      // 25 is the limit that was imposed in win3.0.  Progman can actually 
      // handle 40 characters, but since there are some pretty rude comments
      // in some of these headers, we will use the module name if the
      // description string in the exe hdr is greater than 25 chars.
      // Unless of course, both the Module Name and the Description are Null
      // strings, in which case we will use the Exe name (less the extension).
      //
      RemoveTailFill(szName);
      wLen = lstrlen(szName);
      if (wLen > 25 || wLen == 0)
      {
#ifdef WIN32S
         if (!GetExeInfo(szExe, papp->szName, sizeof(papp->szName), GEI_MODNAME))
         {
             //
             // Again, the only reason for failing the GetExeInfo call is if
             // the exe is PE format.  In that case, call the w32sys api to 
             // extract the module name.  Initialize szName to the empty string
             // ahead of time in case the second call fails.
             //
             (papp->szName)[0] = '\0';
             GetPEExeInfo(szExe, papp->szName, sizeof(papp->szName), GPEI_MODNAME);
         }
#else
         GetExeInfo(szExe, papp->szName, sizeof(papp->szName), GEI_MODNAME);
#endif
         RemoveTailFill(papp->szName);
         wLen = lstrlen(papp->szName);
         if (wLen == 0)
         {
            lstrcpy(papp->szName, FileName(papp->szExe));
            pszTmp = papp->szName;
            while (*pszTmp != '.' && *pszTmp)
               pszTmp = OFFSET(AnsiNext(pszTmp));
            *pszTmp = '\0';
         }
      }
      else
         lstrcpy(papp->szName, szName);

#ifdef DO_PATCH
      FindPatch(papp);      // add the patch info if necessary
#endif
      DPRINTF(("Found App: exe:%s name:%s\n", papp->szExe, papp->szName))
      OemToAnsi(papp->szName, buf);

      LoadString(hInstWS, IDS_FOUNDAPP, bufTmp, MAXSTR);
      ProPrintf(ID_STATUS3, (LPSTR)bufTmp, (LPSTR)buf);

   }

   /* link this guy in the list of found apps */

   if (pAppsFound) // There is at least one App on the linked list
   {
      pPrevApp->pNext = papp;
      papp->pNext = NULL;
   }
   else
      pAppsFound = papp;  // This is the first App to be found

   pPrevApp = papp;
   papp->pNext = NULL;

   return bDlgCall;
}

/***************************************************************************

RemoveTailFill
--------------

   This procedure will replace the first fill character among the sequence
   of fill characters present at the tail end of the input string with a
   NULL character.

   This procedure assumes that the input string is null terminated.

ENTRY: lpsz - NULL terminated string.

EXIT: The input string will be terminated at the first fill character
      in a sequence of fill characters at the tail end of the string.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/19/91    Created

***************************************************************************/
void PRIVATE RemoveTailFill(LPSTR lpsz)
{
   LPSTR lpszTailFill = NULL;
   char  c;

   c = *lpsz;
   while ( c )
   {
      if ( ISFILL(c) )
      {
         if ( lpszTailFill == NULL )
            lpszTailFill = lpsz;
      }
      else
         lpszTailFill = NULL;

      lpsz = AnsiNext(lpsz);
      c = *lpsz;
   }

   if ( lpszTailFill != NULL )
      *lpszTailFill = '\0';
}


/***************************************************************************

wsAppConflictDlg
----------------

DESCRIPTION:

   This dialog procedure will ask the user to identify (from a list) the
   application which corresponds to the executable name which will be
   displayed.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/3/91      Created

***************************************************************************/
BOOL EXPORT wsAppConflictDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   static PAPP papp;
   static PINF apinf[MAX_NUM_CONFLICTS + 1];
   int iChoice, iNumChoices;

   switch (wMsg)
   {
      case WM_SYSCOMMAND:      // suppress taskman
         if (wParam != SC_TASKLIST)
            return FALSE;
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_APPLIST:
               if (SendDlgItemMessage(hDlg, ID_APPLIST, LB_GETCURSEL,
                                      0, 0L) != LB_ERR)
                  EnableWindow(GetDlgItem(hDlg, ID_OK), TRUE);
               break;

            case ID_OK:
               iNumChoices = (int)SendDlgItemMessage(hDlg, ID_APPLIST,
                                                LB_GETCOUNT, 0, 0L);
               iChoice = (int)SendDlgItemMessage(hDlg, ID_APPLIST,
                                                 LB_GETCURSEL, 0, 0L);
               /* If user chooses "None of the above", this is the same as
                  Cancel. */
               if (iChoice == iNumChoices - 1)
               {
                  EndDialog(hDlg, FALSE);
               }
               /* Else, we assume LB_GETCURSEL returned a correct number. */
               else
               {
                  papp->pinf = apinf[iChoice];
                  EndDialog(hDlg, TRUE);
               }
               break;

            case ID_CANCEL:
               EndDialog(hDlg, FALSE);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
      {
         PINF pinfLine;
         char szExeDesc[MAX_INF_LINE_LEN];
         char szInfEntry[MAX_PROF_LINE_LEN];
         int  iState = 1;

         papp = (PAPP)dwParam;

         wsDlgInit(hDlg);

         SetDlgItemText(hDlg, ID_STATUS0, papp->szExe);
         apinf[0] = papp->pinf;
         infParseField(papp->pinf, PF_CONFLICT, szInfEntry,sizeof(szInfEntry));

         pinfLine = infFindSection(NULL, szInfEntry);
         /* If an Ambiguous section is defined but does not exist, Setup
            will put a Conflict dialog box that will have 2 choices:
            "This App" and "NOT this App". */ 
         if ( pinfLine )
         {
            /* Ambiguous Section is non-empty. */
            do
            {
               apinf[iState] = pinfLine;
               iState++;
               if (iState == MAX_NUM_CONFLICTS)
                  break;
            } while (pinfLine = infNextLine(pinfLine));

            apinf[iState] = NULL;

            iState = 0;
            while (apinf[iState])
            {
               infParseField(apinf[iState], PF_NAME, szExeDesc,sizeof(szExeDesc));
               SendDlgItemMessage(hDlg, ID_APPLIST, LB_ADDSTRING, 0,
                                 (DWORD)(LPSTR)szExeDesc);
               iState++;
            }
         }
         else
         {
            /* Ambiguous section is empty. */
            infParseField(papp->pinf, PF_NAME, szExeDesc,sizeof(szExeDesc));
            SendDlgItemMessage(hDlg, ID_APPLIST, LB_ADDSTRING, 0,
                              (DWORD)(LPSTR)szExeDesc);
         }
         SendDlgItemMessage(hDlg, ID_APPLIST, LB_ADDSTRING, 0,
                        (DWORD)(LPSTR)wsLoadSz(IDS_NONEOFABOVE,NULL,0));

         EnableWindow(GetDlgItem(hDlg, ID_OK), FALSE);
         SendDlgItemMessage(hDlg, ID_APPLIST, LB_SETCURSEL, 0, 0L);
         SetFocus(GetDlgItem(hDlg, ID_APPLIST));
         return FALSE;
      }

      default:
         return FALSE;
   }
   return TRUE;
}



/***************************************************************************

DBCS_Truncate
-------------

DESCRIPTION:

   This procedure will truncate the given string to the specified number of
   bytes.  This procedure is DBCS aware.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/19/91     Created

***************************************************************************/
void PUBLIC DBCS_Truncate(LPSTR lpszStr, WORD wMaxBytes)
{
   LPSTR lpszTmp;

   if (lstrlen(lpszStr) <= (int)wMaxBytes)
      return;

   lpszTmp = lpszStr;
   while ((lpszTmp - lpszStr) < (int)wMaxBytes)
      lpszTmp = AnsiNext(lpszTmp);

   if ((lpszTmp - lpszStr) == (int)wMaxBytes)
      *lpszTmp = '\0';
   else
      *(lpszTmp-2) = '\0';
}
