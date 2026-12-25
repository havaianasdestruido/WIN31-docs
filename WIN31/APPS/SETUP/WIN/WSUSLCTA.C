/***************************************************************************

MODULE: wsuslcta.c - Procedures that deal with app selection
                     (for App Install)


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   TL                1/1/88      Created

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

***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "pro.h"
#include "newexe.h"
#include "frogman.h"
#include "wsuapps.h"

extern HWND ghWnd;

// Private Definitions

#define CNG_FAILURE        0
#define CNG_SUCCESS        1
#define CNG_ALREADY_EXIST  2

void PRIVATE UpdateStatus(HWND, int, int);
WORD PRIVATE CreateNewGroup(PSTR, int *);
BOOL PRIVATE IsEnoughDiskSpace(unsigned);

/***************************************************************************

wsSelectAppsDlg
---------------

DESCRIPTION:

   This dialog procedure will ask the user to select the apps (from the
   list of found apps) which he wishes setup to install.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/28/91     Created

***************************************************************************/
BOOL EXPORT wsSelectAppsDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   HWND hLB;
   int  i, n;
   PAPP papp;
   int idSrc, idDst;
   LONG dw;

   switch (wMsg)
   {
      case WM_SYSCOMMAND:      // suppress taskman
         if (wParam != SC_TASKLIST)
            return FALSE;
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_LB_FOUND:
            case ID_LB_USE:
               n = (int)SendDlgItemMessage(hDlg, wParam, LB_GETSELCOUNT,0,0L);

               if (wParam == ID_LB_FOUND)
               {
                  if (n)
                     EnableWindow(GetDlgItem(hDlg,ID_ADD),TRUE);
                  else
                     EnableWindow(GetDlgItem(hDlg,ID_ADD),FALSE);
               }
               else // ID_LB_USE
               {
                  if (n)
                     EnableWindow(GetDlgItem(hDlg,ID_REMOVE),TRUE);
                  else
                     EnableWindow(GetDlgItem(hDlg,ID_REMOVE),FALSE);
               }

               switch (HIWORD(dwParam))
               {
                  case LBN_SELCHANGE:
                     n = (int)SendDlgItemMessage(hDlg, wParam,
                                                      LB_GETCURSEL, 0, 0L);
                     if (n >= 0)
                     UpdateStatus(hDlg, wParam, n);
                     break;

                  default:
                     return FALSE;
               }
               break;

            case ID_ADD:
            case ID_REMOVE:
            {
               #define MAXSEL 100       // should be big enough
               int sel[MAXSEL]; 
               int i;

               if (wParam == ID_ADD)
                  {
                  idSrc = ID_LB_FOUND;
                  idDst = ID_LB_USE;
                  }
               else
                  {
                  idSrc = ID_LB_USE;
                  idDst = ID_LB_FOUND;
                  }

               n = (int)SendDlgItemMessage(hDlg, idSrc, LB_GETSELITEMS,
                                                 MAXSEL, (LONG)(LPSTR)sel);
               if (n <= 0)
                  break;

               // dup everything over to the other list

               SendDlgItemMessage(hDlg, idSrc, WM_SETREDRAW, FALSE, 0L);
               SendDlgItemMessage(hDlg, idDst, WM_SETREDRAW, FALSE, 0L);

               for (i = 0; i < n; i++)
               {
                  SendDlgItemMessage(hDlg, idSrc, LB_GETTEXT, sel[i],
                                                         (LONG)(LPSTR)&dw);
                  SendDlgItemMessage(hDlg, idDst, LB_ADDSTRING, 0,
                                                         (LONG)(LPSTR)dw);
               }

               SendDlgItemMessage(hDlg, idDst, WM_SETREDRAW, TRUE, 0L);
               InvalidateRect(GetDlgItem(hDlg, idDst), NULL, TRUE);

               // and delete the source stuff (backwards to get order right)

               for (i = n - 1; i >= 0; i--)
                  SendDlgItemMessage(hDlg, idSrc, LB_DELETESTRING,
                                                                 sel[i], 0L);
               SendDlgItemMessage(hDlg, idSrc, WM_SETREDRAW, TRUE, 0L);
               InvalidateRect(GetDlgItem(hDlg, idSrc), NULL, TRUE);

               if (wParam == ID_ADD)
               {
                  if ((int)SendDlgItemMessage(hDlg, ID_LB_FOUND,
                                           LB_GETCOUNT, 0, 0L) <= 0)
                  {
                     EnableWindow(GetDlgItem(hDlg,ID_ADD_ALL),FALSE);
                  }
                  else
                     EnableWindow(GetDlgItem(hDlg,ID_ADD_ALL),TRUE);
               }
               else
                  EnableWindow(GetDlgItem(hDlg,ID_ADD_ALL),TRUE);

               if ((int)SendDlgItemMessage(hDlg, ID_LB_USE,
                                           LB_GETCOUNT, 0, 0L) <= 0)
               {
                  EnableWindow(GetDlgItem(hDlg,ID_OK),FALSE);
                  SetFocus(GetDlgItem(hDlg, ID_ADD_ALL));
                  SendMessage(hDlg, DM_SETDEFID, ID_ADD_ALL, 0L);
               }
               else
               {
                  EnableWindow(GetDlgItem(hDlg,ID_OK),TRUE);
                  SetFocus(GetDlgItem(hDlg, ID_OK));
                  SendMessage(hDlg, DM_SETDEFID, ID_OK, 0L);
               }

               /* Since we only can add/remove a hundred apps at one time,
                  we should not grey the add/remove button if there are
                  still selected apps in src list box. */
               if ( !SendDlgItemMessage(hDlg, idSrc, LB_GETSELCOUNT, 0, 0L) )
                  EnableWindow(GetDlgItem(hDlg,wParam),FALSE);

               return FALSE;
            }

            case ID_ADD_ALL:
               n = (int)SendDlgItemMessage(hDlg, ID_LB_FOUND, LB_GETCOUNT, 0, 0L);

               SendDlgItemMessage(hDlg, ID_LB_USE, WM_SETREDRAW, FALSE, 0L);

               for (i = 0; i < n; i++)
               {
                  SendDlgItemMessage(hDlg, ID_LB_FOUND, LB_GETTEXT, i,
                                                         (LONG)(LPSTR)&dw);
                  SendDlgItemMessage(hDlg, ID_LB_USE, LB_ADDSTRING, 0,
                                                         (LONG)(LPSTR)dw);
               }
               SendDlgItemMessage(hDlg, ID_LB_FOUND, LB_RESETCONTENT, 0, 0L);
               SendDlgItemMessage(hDlg, ID_LB_USE,   WM_SETREDRAW, TRUE, 0L);
               InvalidateRect(GetDlgItem(hDlg, ID_LB_USE), NULL, FALSE);

               EnableWindow(GetDlgItem(hDlg,ID_OK),TRUE);
               EnableWindow(GetDlgItem(hDlg,ID_ADD),FALSE);
               EnableWindow(GetDlgItem(hDlg,ID_ADD_ALL),FALSE);
               SetFocus(GetDlgItem(hDlg, ID_OK));
               SendMessage(hDlg, DM_SETDEFID, ID_OK, 0L);
               return FALSE;

            case ID_OK:
               hLB = GetDlgItem(hDlg, ID_LB_USE);
               WinAssert(hLB);

               n = (int)SendDlgItemMessage(hDlg, ID_LB_USE, LB_GETCOUNT, 0, 0L);

               WinAssert(n != LB_ERR);

               if (IsEnoughDiskSpace(n))
               {
                  for (i = 0; i < n; i++)
                  {
                     SendMessage(hLB, LB_GETTEXT, i, (LONG)(LPSTR)&dw);
                     papp = (PAPP)LOWORD(dw);
                     WinAssert(papp);
                     papp->bUsed = TRUE;   // mark as used
                  }

                  EndDialog(hDlg, TRUE);
               }
               break;

            case ID_CANCEL:
               EndDialog(hDlg,FALSE);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_COMPAREITEM:

         #define lpci ((LPCOMPAREITEMSTRUCT)dwParam)

         return lstrcmpi(((PAPP)lpci->itemData1)->szName, ((PAPP)lpci->itemData2)->szName);

      case WM_CHARTOITEM:
      {
         int cItems, i, j;
         DWORD dw;
         char szB[2];

         if ((char)wParam <= ' ')
            return -1;
         else
         {
            hLB = LOWORD(dwParam);

            szB[1] = 0;      // use this for lstrcmpi
            wParam &= 0xFF;   // and this as the other string

            i = HIWORD(dwParam);
            cItems = (int)SendMessage(hLB, LB_GETCOUNT, 0, 0L);

            for (j = 1; j < cItems; j++)
            {
               // get the data here
               SendMessage(hLB, LB_GETTEXT, (i + j) % cItems, (LONG)(LPSTR)&dw);

               // make a dummy string
               szB[0] = ((PAPP)LOWORD(dw))->szName[0];

               // do a case insensitive cmp of key and string 
               if (!lstrcmpi((LPSTR)&wParam, szB))
                  break;   // found, now get out
            }

            if (j == cItems)
               return -2;
            else
               return (i + j) % cItems;
         }
         break;
      }

      case WM_DRAWITEM:

         #define lpDrawItem ((LPDRAWITEMSTRUCT)dwParam)

         if (lpDrawItem->itemState & ODS_SELECTED)
         {
            SetTextColor(lpDrawItem->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
            SetBkColor(lpDrawItem->hDC, GetSysColor(COLOR_HIGHLIGHT));
         }
         else
         {
            SetTextColor(lpDrawItem->hDC, GetSysColor(COLOR_WINDOWTEXT));
            SetBkColor(lpDrawItem->hDC, GetSysColor(COLOR_WINDOW));
         }

         if (lpDrawItem->itemID != -1)
         {
            papp = (PAPP)lpDrawItem->itemData;

            ExtTextOut(lpDrawItem->hDC, 
                        lpDrawItem->rcItem.left, 
                        lpDrawItem->rcItem.top, 
                        ETO_OPAQUE, &lpDrawItem->rcItem, 
                        papp->szName, lstrlen(papp->szName), NULL);

            if (lpDrawItem->itemState & ODS_FOCUS)
               DrawFocusRect(lpDrawItem->hDC, &lpDrawItem->rcItem);
         }
         else
         {
            ExtTextOut(lpDrawItem->hDC, 
                        lpDrawItem->rcItem.left, 
                        lpDrawItem->rcItem.top, 
                        0, &lpDrawItem->rcItem, 
                        "", 0, NULL);
         }
         break;

      case WM_INITDIALOG:
         wsDlgInit(hDlg);

         /* fill list box with all apps found */

         hLB = GetDlgItem(hDlg, ID_LB_FOUND);

         for (papp = pAppsFound; papp; papp = papp->pNext)
         {
            papp->bUsed = FALSE;
            SendMessage(hLB, LB_ADDSTRING, 0, (LONG)(LPSTR)papp);
         }

         SendMessage(hLB, LB_SETCURSEL, 0, 0L);
         UpdateStatus(hDlg, ID_LB_FOUND, 0);

         EnableWindow(GetDlgItem(hDlg,ID_OK),FALSE);
         EnableWindow(GetDlgItem(hDlg,ID_ADD),FALSE);
         EnableWindow(GetDlgItem(hDlg,ID_REMOVE),FALSE);
         SetFocus(GetDlgItem(hDlg, ID_ADD_ALL));
         SendMessage(hDlg, DM_SETDEFID, ID_ADD_ALL, 0L);
         return FALSE;

      default:
         return FALSE;
   }
   return TRUE;
}


/***************************************************************************

UpdateStatus
------------

DESCRIPTION:

   This procedure displays the executable name and the description of the
   currently selected app (from the listboxes of wsSelectAppsDlg).


HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/28/91     Created

***************************************************************************/
void PRIVATE UpdateStatus(HWND hDlg, int id, int n)
{
   char buf[MAXSTR];
   LONG dw;
   PAPP papp;

   SendDlgItemMessage(hDlg, id, LB_GETTEXT, n, (LONG)(LPSTR)&dw);
   papp = (PAPP)LOWORD(dw);

   WinAssert(papp);

   // assume app name is in ANSI
   SetDlgItemText(hDlg, ID_STATUS1, papp->szName);

   // file names are in OEM
   OemToAnsi(papp->szExe, buf);
   SetDlgItemText(hDlg, ID_STATUS2, buf);
}


/***************************************************************************

wsAppOptimizeDlg
----------------

DESCRIPTION:

   This dialog procedure will ask the user to select (from a list of
   versions/optimizations) the items which he wishes setup to install.

   This dialog procedure is called with one of two DLG resources, one
   with a single selection or a multiple selection listbox.  The single
   selection listbox is used when wsInstallApps is called from Progman
   because he is adding an item that requires a PIF.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/3/91      Created

***************************************************************************/
BOOL EXPORT wsAppOptimizeDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   int   iNum;
   PAPP  papp;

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
               if (GetWindowLong(GetDlgItem(hDlg, ID_APPLIST), GWL_STYLE) &
                                                           LBS_MULTIPLESEL)
               {
                  if (SendDlgItemMessage(hDlg, ID_APPLIST, LB_GETSELCOUNT,
                            0, 0L) <= 0)
                     EnableWindow(GetDlgItem(hDlg, ID_OK), FALSE);
                  else
                     EnableWindow(GetDlgItem(hDlg, ID_OK), TRUE);
               }
               else
               {
                  if (SendDlgItemMessage(hDlg, ID_APPLIST, LB_GETCURSEL,
                                                            0, 0L) != LB_ERR)
                     EnableWindow(GetDlgItem(hDlg,ID_OK),TRUE);
               }
               break;

            case ID_OK:
            {
               int  n;
               HWND hLB;

               hLB = GetDlgItem(hDlg, ID_APPLIST);
               
               n = (int)SendMessage(hLB, LB_GETSELCOUNT, 0, 0L);
               //
               // either n == LB_ERR (single selection list box)
               // or multiple selection list box and enough space
               //
               if ( (n == LB_ERR) || (n > 0 && IsEnoughDiskSpace(n)) )
               {
                  for ( papp = pAppsFound, iNum = 0;
                        papp;
                        papp = papp->pNext, iNum++ )
                  {
                     if (SendMessage(hLB, LB_GETSEL, iNum, 0L) > 0)
                        papp->bUsed = TRUE;
                  }
                  EndDialog(hDlg, TRUE);
               }
               break;
            }

            case ID_CANCEL:
               EndDialog(hDlg,FALSE);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
      {
         HWND hLB;

         hLB = GetDlgItem(hDlg, ID_APPLIST);

         for (papp = pAppsFound; papp ; papp = papp->pNext)
            SendMessage(hLB, LB_ADDSTRING, 0, (long)(LPSTR) papp->szName);

         SendMessage(hLB, LB_SETSEL, TRUE, 0L);

         SetFocus(hLB);

         wsDlgInit(hDlg);

         return FALSE;
      }

      default:
         return FALSE;
   }
   return TRUE;
}



/***************************************************************************

AddItemsToGroup
---------------

DESCRIPTION:

   This procedure will go through the list of Found Apps and add items
   (in the group specified) for the apps which are marked as "used".

   When the specified group has reach its item limit (Add Item fails),
   a new group is created with a modified name.

   This procedure will return failure if we run out of groups, or opening
   any group fails, TRUE otherwise.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/28/91     Created

***************************************************************************/
WORD PUBLIC AddItemsToGroup(HWND hwnd, int iGrpNum)
{
   char  szGrpName[MAXGROUPNAME];
   PAPP  papp;
   int   iNumItems = 0;
   int   iGroupCount;
   char  buf[MAXSTR];
   BOOL  bDosApp;
   int   wRetVal = AITG_SUCCESS;
   int   iAddItemStatus;
   WORD  wCNGStatus;
   PSTR  pszLoadStr;

   gbProgressCancel = FALSE;

   for (papp = pAppsFound; papp; papp = papp->pNext)
      {
      if (papp->bUsed)
         iNumItems++;
      }

   DPRINTF(("%d items to add to progman groups\n", iNumItems))

   ProOpen(hwnd, DLG_PROGRESS_GENERIC, wsLoadSz(IDS_CANCELINST, NULL, 0));
   ProSetBarRange(iNumItems);

   ProPrintf(ID_STATUS1, wsLoadSz(IDS_BUILDPMG, NULL, 0));

   if (!iGrpNum)
      wsLoadSz(IDS_APPLICATIONS, szGrpName, sizeof(szGrpName));
   else
      lstrcpy(szGrpName, gppszGroupNames[iGrpNum-1]);

   ProPrintf(ID_STATUS2, szGrpName);

   // open, don't delete

   if (!fmOpen(szGrpName, FALSE))
   {
      ProClose();
      return AITG_GROUP_FAILURE;
   }

   /* If we get to here, the group is opened. */
   fmMaximize(szGrpName);
   ProToTop();
   iGroupCount = 1;

   for (papp = pAppsFound;
        papp && (wRetVal == AITG_SUCCESS) && !gbProgressCancel;
        papp = papp->pNext, wsYield(ghWnd))
   {
      if (!(papp->bUsed))
         continue;

      /* Add the item starting here. */
      DPRINTF(("Adding App: %ls\n", (LPSTR)papp->szName))
      OemToAnsi(papp->szName, buf);
      ProPrintf(ID_STATUS3, wsLoadSz(IDS_ADDAPPLICATION, NULL, 0),(LPSTR)buf);
      ProPrintf(ID_STATUS4, (LPSTR)"");

      bDosApp = (BOOL)LOWORD(papp->pinf);

      if (bDosApp)
         /* Try to copy PIF and add item. */
         iAddItemStatus = AddDosAppItem(hwnd, papp, TRUE);
      else
         /* Just Add the item. */
         iAddItemStatus = fmAddItem(papp->szName, papp->szExe,
                              papp->szExe, 0 + 666);

      if (iAddItemStatus == ADD_ITEM_FAIL)
      {
         wCNGStatus = CNG_SUCCESS;

         while ((iAddItemStatus != ADD_ITEM_SUCCESS) &&
                  (wCNGStatus != CNG_FAILURE) &&
                  (wRetVal == AITG_SUCCESS))
         {
            wCNGStatus = CreateNewGroup(szGrpName, &iGroupCount);

            if (wCNGStatus == CNG_ALREADY_EXIST)
            {
               /* The new group which already exists might be
                  FULL.  Lets do the RetryAddItem.  If it fails
                  we will loop.
                  */
               if (bDosApp)
                  iAddItemStatus = RetryAddDosAppItem(papp);
               else
                  iAddItemStatus = fmAddItem(papp->szName, papp->szExe,
                                             papp->szExe, 0 + 666);
            }
            else if (wCNGStatus == CNG_SUCCESS)
            {
               /* Try again.  This second call is expected to
                  succeed. We have just created a NEW group.  It
                  is EMPTY.  If it fails it is most likely
                  because there is not enough memory.
                  */
               if (bDosApp)
                  iAddItemStatus = RetryAddDosAppItem(papp);
               else
                  iAddItemStatus = fmAddItem(papp->szName, papp->szExe,
                                             papp->szExe, 0 + 666);

               if (iAddItemStatus == ADD_ITEM_FAIL)
                  wRetVal = AITG_ITEM_FAILURE;
            }
            else /* The CreateNewGroup() call failed */
               wRetVal = AITG_GROUP_FAILURE;
         }
      }
      ProDeltaPos(1);
   }
   ProClose();

   fmRestore(szGrpName);
   fmMinimize(szGrpName);

   if (fFirstTime)
   {
      pszLoadStr = wsLoadSz(IDS_MAINGRP,NULL,0);
      fmActivate(pszLoadStr);
   }
   return wRetVal;
}


/***************************************************************************

CreateNewGroup
--------------

DESCRIPTION:

   This procedure will create a new Program Group that will have a name that
   will be created by appending a numeral to the specified name (szName).



HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/12/91     Created

***************************************************************************/
WORD PRIVATE CreateNewGroup(PSTR szGrpName, int *piGrpCnt)
{
   int   iLen;
   char  *pszTmp;

   if (*piGrpCnt == 9)  // if this is the tenth group, we have had enough
      return CNG_FAILURE;

   fmRestore(szGrpName);
   fmMinimize(szGrpName);

   iLen = lstrlen(szGrpName);

   (*piGrpCnt)++;
   pszTmp = szGrpName + iLen;
   pszTmp = OFFSET(AnsiPrev(szGrpName, pszTmp)); // point to last character

   if (*piGrpCnt == 2)
      {
      if (iLen == MAXGROUPNAME)
         pszTmp = OFFSET(AnsiPrev(szGrpName, pszTmp)); // point to before last char
      else if (iLen < (MAXGROUPNAME - 1))
         pszTmp = OFFSET(AnsiNext(pszTmp)); // point to NULL
      }
   else
      pszTmp = OFFSET(AnsiPrev(szGrpName, pszTmp)); // point to next to last char

   *pszTmp++ = ' ';
   *pszTmp++ = (char)((int)'0' + *piGrpCnt);
   *pszTmp = '\0';

   if (fmMaximize(szGrpName))
      return CNG_ALREADY_EXIST;

   if (!fmOpen(szGrpName, FALSE))
      return CNG_FAILURE;

   ProPrintf(ID_STATUS2, szGrpName);
   fmMaximize(szGrpName);
   ProToTop();

   return CNG_SUCCESS;
}



/***************************************************************************

IsEnoughDiskSpace
-----------------

DESCRIPTION:

   This procedure will determine if there is enough disk space (on the disk
   which contains the windows directory) to install the number of
   applications the user wishes to install.  An app requires approximately
   1K for the item information and 500 bytes for the PIF (if a DOS app).
   To be safe we decide to ask for 2K bytes per app.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               5/6/91      Created

***************************************************************************/
BOOL PRIVATE IsEnoughDiskSpace(unsigned uNumApps)
{
   WORD           wDriveNum;
   unsigned long  ulFree;
   char           szTmpBuf[MAX_RES];
   char           szTooManyAppsMsg[2*MAX_RES];

   wDriveNum = UPCASE(*szSetupPath) - 'A' + 1;
   ulFree = (unsigned long)DosDiskFreeSpace(wDriveNum) >> 11;  // # of 2 KByte Slices
   DPRINTF(("%ld X 2 KB Available on drive %c\n",ulFree, *szSetupPath))

   // We better have at least 2K
   if (ulFree < (unsigned long)uNumApps)
      {
      wsLoadSz(IDS_APPSU_2MANY_1, szTmpBuf, sizeof(szTmpBuf));
      wsprintf(szTooManyAppsMsg, szTmpBuf, ulFree);

      wsLoadSz(IDS_APPSU_2MANY_2, szTmpBuf, sizeof(szTmpBuf));
      lstrcat(szTooManyAppsMsg, szTmpBuf);

      MessageBox(NULL, szTooManyAppsMsg,
                              szCaption, MB_OK | MB_ICONEXCLAMATION);
      return FALSE;
      }

   return TRUE;
}

#if 0
/****************************************************************************
 * BOOL PRIVATE IsFoundApp(PSTR szFile)
 *
 * checks list of currently found apps to see if szFile has already
 * been found in this directory.
 *
 * returns:
 *   TRUE   szFile in szDir has already been found as a windows app
 *   FALSE   not an already found windows app
 *
 ***************************************************************************/

BOOL PRIVATE IsFoundApp(PSTR szFile)
{
   PAPP papp;

   for (papp = pAppsFound; papp; papp = papp->pNext)
      {
      if ((papp->pinf == NULL) && !lstrcmpi(szFile, papp->szExe))
         return TRUE;
      }

   return FALSE;      // not found
}
#endif

#ifdef DO_PATCH

// look throught the [patches] section and tag the patch exe onto this
// app if it apears in the list

BOOL PRIVATE FindPatch(PAPP papp)
{
   PINF pinf;
   char buf[MAXSTR];

   for (pinf = infFindSection(NULL, "patches"); pinf; pinf = infNextLine(pinf))
      {
      infParseField(pinf, PF_NAME, buf,sizeof(buf));

      if (!lstrcmpi(buf, FileName(papp->szExe)))
         {
         // this is the progam that will be run to patch this guy

         infParseField(pinf, PF_STARTFILE, papp->szPatch, sizeof(papp->szPatch));

         DPRINTF(("patch found %s %s\n", (PSTR)papp->szExe, (PSTR)papp->szPatch))

         return TRUE;
         }
      }
   return FALSE;
}


/*
 * this runs through all apps that were found in the search of the users
 * disk (not just those selected) and runs the associated patch program
 * (if there is a patch file associated with the found file).  the
 * patch program is assumed to be a windows exe and will be invoked with
 * one parameter, the full path name of the found file.
 * (ie. "xlpatch.exe c:\win\excel\excel.exe")
 *
 * effects:
 *   this routine also frees all storage allocated when the disk
 *   was searched for apps.
 *
 * yes, this is sick
 */

BOOL PUBLIC wsRunPatches()
{
   PAPP papp, ptr;
   char buf[MAXSTR];

   for (papp = pAppsFound; papp; papp = papp->pNext)
      {
      if (papp->szPatch[0])
         {
         BOOL bRes;

         lstrcpy(buf, papp->szPatch);
         lstrcat(buf, pszSPACE);
         lstrcat(buf, papp->szExe);

         DPRINTF(("running patch %s\n", (PSTR)buf))

         bRes = WinExecWait(buf, SW_SHOWNORMAL);

         WinAssert(bRes);   // did exec fail?
         }
      }

   // now free all these things up

   // this must be done here to keep the patch data around
   // till the end of setup.

   papp = pAppsFound;
   while (papp)
      {
      ptr = papp;
      papp = papp->pNext;
      LocalFree((HANDLE)ptr);
      }

   return TRUE;
}

#endif
