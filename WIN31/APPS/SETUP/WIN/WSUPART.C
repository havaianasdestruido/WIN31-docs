/*----------------------------------------------------------------------------
 |   wsupart.c - New for 3.1 partial install option.
 |                                 
 |   History:                                                                  
 |    5/1/91   - mikecole       created for version 3.1
 |                                                                             
 |
 |   basic strategy:
 |     hwndWS and hwndDlg are
 |     two global window handle that many people use.  in maintain mode
 |     hwndDlg is the popup that has the menu on it.  in first time mode
 |     it is the first dialog that you see (that goes away after the
 |     first continue is hit).  hwndWS is used globaly as the dispatcher
 |     for messages.  in maintain mode there is no such global message
 |     queue and everything has to go through the dialog box.
 |
 *----------------------------------------------------------------------------*/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "wsudefs.h"

#define DEST_BEFORE  TRUE
#define SRC_AFTER    FALSE

// Local function prototypes. (functions that live here and are only called from here.)

void PRIVATE wsUpdateStatus(HWND, WORD, DWORD);
void PRIVATE wsUpdateCustomLB(HWND, WORD, HWND, BOOL);
void PRIVATE LBtoLB_Copy(HWND, HWND, BOOL);
void PRIVATE DoDoubleCLickMove(HWND, WORD, WORD);
WORD PRIVATE wsInitCustom(HWND, DWORD, DWORD *);
void PRIVATE wsDoCustomMoves(HWND, WORD);
void PRIVATE wsUpdateCongratsDlg(HWND, HWND, WORD);
WORD PRIVATE wsInitCustomListBoxes(char *, HWND, HWND, DWORD *);
BOOL PRIVATE wsFileInstalled(PINF);

// Make this global because we'll need to do the FreeProcInstance() on him.

FARPROC fpfnCustomize = NULL;

BOOL  gbDiskSpaceFreed;

/***************************************************************************

wsExpressPrinterDlg
-------------------

DESCRIPTION:

   This dialog procedure handles all messages related to the Express
   Printer installation Dialog.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/2/91      Created

***************************************************************************/
BOOL EXPORT wsExpressPrinterDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   HWND     hLB;
   char     szTmp1[MAX_RES];
   char     szTmp2[MAX_RES];
   LPSTR    lpPrinter;
   DWORD    ulCurr;

   switch (wMsg)
   {
      case WM_SYSCOMMAND:      // suppress taskman
         if (wParam == SC_TASKLIST)
             return TRUE;
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_LB_PRINTERS:
            case ID_LB_PORTS:
               switch (HIWORD(dwParam))
               {
                  case LBN_SELCHANGE:
                     /* process Selection change msg for Printer LB only */
                     if (wParam == ID_LB_PORTS)
                        break;

                     /* Put current Printer selected on status line */
                     hLB = GetDlgItem(hDlg, ID_LB_PRINTERS);
                     ulCurr = SendMessage(hLB, LB_GETCURSEL, 0, 0);
                     SendMessage(hLB,LB_GETTEXT,(WORD)ulCurr,
                                 (long)(LPSTR)szTmp1);
                     wsLoadSz(IDS_CURRENT_PRINTER, szTmp2, sizeof(szTmp2));
                     lstrcat(szTmp2, szTmp1);
                     SetDlgItemText(hDlg, ID_CUR_PRINTER, szTmp2);
                     break;

                  case LBN_DBLCLK:
                     /* This is like ID_OK - Install Button */
                     goto FALL_THROUGH;

                  default:
                     break;
               }
               break;

FALL_THROUGH:
            case ID_OK:
               hLB = GetDlgItem(hDlg, ID_LB_PRINTERS);
               ulCurr = SendMessage(hLB, LB_GETCURSEL, 0, 0);

               /* if No printer attached exit */
               if (ulCurr == 0)
               {
                  EndDialog(hDlg,ID_CANCEL);
                  break;
               }
               /* if Printer LB visible display Ports LB */
               if (IsWindowVisible(hLB))
               {
                  /* Hide printer ListBox. */
                  ShowWindow(hLB, SW_HIDE);

                  /* Hide text windows relative to printer selection. */
                  ShowWindow(GetDlgItem(hDlg, ID_STATUS0), SW_HIDE);
                  ShowWindow(GetDlgItem(hDlg, ID_STATUS2), SW_HIDE);
                  ShowWindow(GetDlgItem(hDlg, ID_STATUS4), SW_HIDE);

                  /* Show ports ListBox. */
                  ShowWindow(GetDlgItem(hDlg, ID_LB_PORTS), SW_NORMAL);

                  /* Show text windows relative to port selection. */
                  ShowWindow(GetDlgItem(hDlg, ID_STATUS1), SW_NORMAL);
                  ShowWindow(GetDlgItem(hDlg, ID_STATUS3), SW_NORMAL);
                  ShowWindow(GetDlgItem(hDlg, ID_STATUS5), SW_NORMAL);

                  /* Set Focus to Ports LB so UP/DOWN arrow will work */
                  SetFocus(GetDlgItem(hDlg, ID_LB_PORTS));
               }
               else
               {
                  /* Ports LB is Visible, so format Automated Printer
                     installation string using selected Port and Printer
                     */
                  if (ghPrintersToInstall = GlobalAlloc(GMEM_SHARE |
                     GMEM_MOVEABLE, MAX_PRNT_DESC+MAX_PORT_DESC+2+1))
                  {
                     DPRINTF(("EXPRESS PRINTER INSTALL - Global Alloc SUCCEEDED\n"))
                     lpPrinter = GlobalLock(ghPrintersToInstall);
                     /* Get currently selected printer */
                     SendMessage(hLB,LB_GETTEXT,(WORD)ulCurr,(long)lpPrinter);

                     /* Move pointer to after printer description and NULL */
                     lpPrinter += lstrlen(lpPrinter) + 1;

                     /* Get currently selected port */
                     hLB = GetDlgItem(hDlg, ID_LB_PORTS);
                     ulCurr = SendMessage(hLB, LB_GETCURSEL, 0, 0);
                     SendMessage(hLB,LB_GETTEXT,(WORD)ulCurr,(long)lpPrinter);

                     /* Move pointer to after port description and NULL */
                     lpPrinter += lstrlen(lpPrinter) + 1;

                     /* Doubly NULL terminate */
                     *lpPrinter = '\0';

                     GlobalUnlock(ghPrintersToInstall);
                     EndDialog(hDlg,ID_OK);
                     break;
                  }
                  DPRINTF(("EXPRESS PRINTER INSTALL - Global Alloc FAILED\n"))
                  /* if Global Alloc Failed return FALSE */
                  EndDialog(hDlg,ID_CANCEL);
               }
               break;

            case ID_CANCEL:
               EndDialog(hDlg,ID_CANCEL);
               break;

            default:
               return(FALSE);
         }
         return TRUE;

      case WM_INITDIALOG:
      {
         OFSTRUCT ofs;
         PINF     pinf, ControlPinf;
         LPSTR    lpTmp;
         HWND     hLB;
         char     szPorts[200];
         int      iLen;
         BOOL     bFirstPass;
         int      iNumChars;

         /* Hide text windows relative to port selection */
         ShowWindow(GetDlgItem(hDlg, ID_STATUS1), SW_HIDE);
         ShowWindow(GetDlgItem(hDlg, ID_STATUS3), SW_HIDE);
         ShowWindow(GetDlgItem(hDlg, ID_STATUS5), SW_HIDE);

         /* Fill Ports LB from Win.ini - [ports] section */
         iNumChars = GetProfileString(wsLoadSz(IDS_PORTS,NULL,0),
                                      NULL,"",szPorts,sizeof(szPorts));
         if (iNumChars > 0)
         {
            hLB = GetDlgItem(hDlg, ID_LB_PORTS);
            iLen = 0;
            do
            {
               SendMessage(hLB,LB_ADDSTRING,0,(long)(LPSTR)&szPorts[iLen]);
               iLen += lstrlen(szPorts + iLen) + 1;
            } while (iLen < iNumChars);
         }
         else
         {
            EndDialog(hDlg, ID_CANCEL);
            break;
         }

         /* Hide Ports LB until printer is selected */
         ShowWindow(hLB, SW_HIDE);

         /* Set first Port as default - This should be LPT1: */
         SendMessage(hLB, LB_SETCURSEL, 0, 0);

         /* Load Control.inf */
         if (OpenFile(wsLoadSz(IDS_CONTROL_INF, NULL, 0), &ofs,
                      OF_EXIST | OF_SHARE_DENY_NONE) == -1)
         {
            EndDialog(hDlg, ID_CANCEL);
            break;
         }

         if ( (!(ControlPinf = infOpen(ofs.szPathName))) || (ControlPinf == (PINF)-1) )
         {
            EndDialog(hDlg, ID_CANCEL);
            break;
         }

         /* find [io.device] section */
         pinf = infFindSection(ControlPinf,
                               wsLoadSz(IDS_PRINTER_SECT,NULL,0));

         hLB = GetDlgItem(hDlg, ID_LB_PRINTERS);

         for ( bFirstPass = TRUE; pinf; pinf = infNextLine(pinf))
         {
            /* find first '"' (double quote) */
            while (*pinf && *pinf != '"')
               pinf = AnsiNext(pinf);

            if (!*pinf || !*(pinf + 1))
               continue;

            lpTmp = ++pinf; /* ++ is OK since we are pointing at '"' */

            /* find second '"' (double quote) */
            while (*pinf && *pinf != '"')
               pinf = AnsiNext(pinf);

            if (!*pinf) /* if we are pointing at NULL do next line */
               continue;

            /* replace second '"' with NULL, and point pinf to next
               char.  This should make infNextLine faster
               */
            *pinf++ = '\0';

            /* store first string in io.device section */
            if (bFirstPass)
            {
               lstrcpy(szTmp1, lpTmp);
               bFirstPass = FALSE;
            }
            else
               SendMessage(hLB, LB_ADDSTRING, 0, (long)lpTmp);
         }
         infClose(ControlPinf);

         /* Put Generic printer string at Top of ListBox */
         SendMessage(hLB, LB_INSERTSTRING, 0, (long)(LPSTR)szTmp1);

         /* Put No Printer Connected string at Top of List Box and
            select as default.
            */
         wsLoadSz(IDS_NOPRINTER, szTmp1, sizeof(szTmp1));
         SendMessage(hLB, LB_INSERTSTRING, 0, (long)(LPSTR)szTmp1);
         SendMessage(hLB, LB_SETCURSEL, 0, 0);

         /* Put current Printer selected on status line */
         wsLoadSz(IDS_CURRENT_PRINTER, szTmp2, sizeof(szTmp2));
         lstrcat(szTmp2, szTmp1);
         SetDlgItemText(hDlg, ID_CUR_PRINTER, szTmp2);

         /* Eat keystrokes from buffer. */
         wsDlgInit(hDlg);

         return TRUE;
      }
   }
   return FALSE;
}

/* wsUpdateDlgText
 *
 * This function is called when a checkbox is either checked or unchecked
 * in wsAddRemoveDlg().
 *
 * ENTRY: hDlg - Handle to parent dialog whose children are the checkboxes.
 *
 *        wChkBoxID - Resource ID for check-box that has either been checked
 *                    or unchecked.
 *
 *        wIsChecked - Word value that indicates the state of the check-box.
 *
 *        iSectID - Resource ID that identifies .inf section were dealing with.
 *
 *        hChildDlg - Pointer to dialog handle. If the user clicks on a grey
 *                    checkbox then we do away with the customizations they
 *                    have made by destroying the customize window for that
 *                    item and restoring the checkbox to the checked state.
 *
 * EXIT: None. Dialog text items are updated based on their global resource ID's.
 *
 */
void PUBLIC wsUpdateDlgText(HWND hDlg, WORD wChkBoxID, WORD wIsChecked,
                            int iSectID, HWND *hChildDlg)
{
   char szBuf[MAXSTR];
   char szTotal[MAXSTR];
   long lSum;

   GetDlgItemText(hDlg,wChkBoxID+SIZE_PARAM,szBuf,MAXSTR); // Get check-box total.
   GetDlgItemText(hDlg,ID_REQUIRED_KB,szTotal,MAXSTR);     // Get space required total.

   // Initialize total.
   if ( gbDiskSpaceFreed )
      lSum = -atol(szTotal);
   else
      lSum = atol(szTotal);

   switch( wIsChecked )
   {
      case CHECKED:
         lSum -= atol(szBuf);                      // Subtract amount from total.
         CheckDlgButton(hDlg,wChkBoxID,NO_CHECK);  // Remove the check mark.
         SetDlgItemText(hDlg,wChkBoxID+SIZE_PARAM,"0");
         break;

      case NO_CHECK:
      case GREY_OUT:
         lSum -= atol(szBuf);                       // space required - check box total.
         wsLoadSz(IDS_SIZE_PROFILE,szTotal,MAXSTR); // Same profile for all size lookup's
         wsGetSizeInfo(hDlg,iSectID,szTotal,szBuf); // Get the sections size total.
         lSum += atol(szBuf);                       // This will update the space required.
         wsNumericFormat(szBuf,szTotal);            // Format string for display.
         SetDlgItemText(hDlg,wChkBoxID+SIZE_PARAM,  
                        szTotal);                   // This will update check box total.
         CheckDlgButton(hDlg,wChkBoxID,CHECKED);    // Place check mark in box.
         break;
   }

   if (lSum < 0)
   {
      if ( !fFirstTime )
         SetDlgItemText(hDlg, ID_STATUS0, wsLoadSz(IDS_DISKSPACE_FREED,NULL,0));
      gbDiskSpaceFreed = TRUE;
      lSum = -lSum;
   }
   else
   {
      if ( !fFirstTime )
         SetDlgItemText(hDlg, ID_STATUS0, wsLoadSz(IDS_DISKSPACE_EXTRA,NULL,0));
      gbDiskSpaceFreed = FALSE;
   }

   wsprintf(szTotal,"%lu",lSum);                  // Convert long to string.
   wsNumericFormat(szTotal,szBuf);                // Format string for display.

   SetDlgItemText(hDlg,ID_REQUIRED_KB,szBuf);  // Output to DlgItem ID.
}

/* wsCustomize
 *
 * Function will handle customization of any of the partial install options.
 * Mostly this function acts as a dispatcher to the worker functions that
 * implement the customize option in partial install.
 *
 * ENTRY: hDlg - Handle to parent dialog. Needed to communicate with child
 *               controls.
 *
 *        wItemID - ID value of option that were to customize.
 *
 *        phWnd - Windows handle pointer for the given "customize" dialog.
 *
 *        pulSum - If this pointer to an unsigned long is valid then it will
 *                 be initialized to the disk space summation for all items
 *                 in the installed listbox and the customize dialog will be
 *                 initialized only. It will not receive the focus and will
 *                 not be visible. If the pointer is NULL the customize
 *                 dialog will be drawn and will receive the focus.
 *
 * EXIT:  -1       - Failure to init "customize dialog"
 *        PARTIAL  - Items are partialy installed.
 *        COMPLETE - Items are completely installed.
 *        NONE     - Items are completely uninstalled.
 *
 */
WORD PUBLIC wsCustomize(HWND hDlg, WORD wItemID, HWND *phWnd, DWORD *pulSum)
{

#pragma message ("Remember to init hwndWS to maint dialog handle in maint mode.")   
   
   MSG msg;

   if (! fpfnCustomize)
   {
      // Only make procedure instance one time for all customize dialogs.
      if (! (fpfnCustomize = MakeProcInstance(wsCustomizeDlg, hInstWS)))
         return(-1);
   }

   if (! *phWnd)
   {
      *phWnd = CreateDialogParam(hInstWS, MAKEINTRESOURCE(DLG_CUSTOMIZE),
                                 hwndWS, fpfnCustomize,
                                 MAKELONG(hDlg, wItemID - CUSTOM_PARAM));
      if (! *phWnd)
         return(-1);
   }
   else if (! pulSum)
   {
      wsUpdateCustomLB(hDlg, wItemID - CUSTOM_PARAM, *phWnd, TRUE);
      /* Make the customize dialog visible. */
      ShowWindow(*phWnd, SW_SHOWNORMAL);
      BringWindowToTop(*phWnd);
   }

   while (GetMessage(&msg, NULL, 0, 0))
   {
      switch(msg.message)
      {
         case WS_CUSTOMIZE_OK:
            // Hide the customize dialog.
            ShowWindow(*phWnd, SW_HIDE);

            wsUpdateCustomLB(hDlg, wItemID - CUSTOM_PARAM, *phWnd, FALSE);

            // Update this dialog's parent's values.
            wsUpdateCongratsDlg(*phWnd, hDlg, wItemID);
            return(0);

         case WS_CUSTOMIZE_CANCEL:
            ShowWindow(*phWnd, SW_HIDE);
            return(0);

         case WS_CUSTOMIZE_INIT:
            if (pulSum)
            {
               *pulSum = msg.lParam;
               return(msg.wParam);
            }
            else
            {
               wsUpdateCustomLB(hDlg, wItemID - CUSTOM_PARAM, *phWnd, TRUE);
               /* Make the customize dialog visible. */
               ShowWindow(*phWnd, SW_SHOWNORMAL);
               BringWindowToTop(*phWnd);
            }
            break;

         default:
            if ( !IsDialogMessage(*phWnd, &msg) )
            {
               TranslateMessage(&msg);
               DispatchMessage(&msg);
            }
            break;
      }
   }
}

/***************************************************************************

wsUpdateCustomLB
----------------

DESCRIPTION:

   This procedure will initilaize the viewed and invisible LB's accordingly.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               9/23/91     Created

***************************************************************************/
void PRIVATE wsUpdateCustomLB(HWND hwndP, WORD wButtonID, HWND hwndC,
                              BOOL bInit)
{
   WORD  wState;
   HWND  hSrcLB, hDstLB;
   char  szBuf[MAXSTR];

   if (bInit)
   {
      wState = IsDlgButtonChecked(hwndP, wButtonID);

      if (wState == CHECKED)
      {
         hSrcLB = GetDlgItem(hwndC, ID_LB_UNINSTALLED);
         hDstLB = GetDlgItem(hwndC, ID_LB_INSTALLED);
         GetDlgItemText(hwndP, wButtonID+SIZE_PARAM, szBuf, MAXSTR);
         SetDlgItemText(hwndC, ID_REQUIRED_KB, szBuf);
         LBtoLB_Copy(hSrcLB, hDstLB, SRC_AFTER);
      }
      else if (wState == NO_CHECK)
      {
         hSrcLB = GetDlgItem(hwndC, ID_LB_INSTALLED);
         hDstLB = GetDlgItem(hwndC, ID_LB_UNINSTALLED);
         SetDlgItemText(hwndC, ID_REQUIRED_KB, "0");
         LBtoLB_Copy(hSrcLB, hDstLB, SRC_AFTER);
      }

      hSrcLB = GetDlgItem(hwndC, ID_LB_INSTALLED);
      hDstLB = GetDlgItem(hwndC, ID_LB_INSTALLED_VIEW);
      LBtoLB_Copy(hSrcLB, hDstLB, DEST_BEFORE);

      GetDlgItemText(hwndC, ID_REQUIRED_KB, szBuf, MAXSTR);
      SetDlgItemText(hwndC, ID_REQUIRED_KB_VIEW, szBuf);

      hSrcLB = GetDlgItem(hwndC, ID_LB_UNINSTALLED);
      hDstLB = GetDlgItem(hwndC, ID_LB_UNINSTALL_VIEW);
      LBtoLB_Copy(hSrcLB, hDstLB, DEST_BEFORE);

      /* If "Do Not Install" LB is empty disable "Add All" button. */
      if ( (int)SendDlgItemMessage(hwndC, ID_LB_UNINSTALL_VIEW,
                                   LB_GETCOUNT, 0, 0L) <= 0)
         EnableWindow(GetDlgItem(hwndC, ID_ADD_ALL),FALSE);

      /* Set focus on OK button, as user may have cancelled from
         previous incarnation of this dialog.
         */
      SetFocus(GetDlgItem(hwndC, ID_OK));
      SendMessage(hwndC, DM_SETDEFID, ID_OK, 0L);
   }
   else
   {
      hSrcLB = GetDlgItem(hwndC, ID_LB_INSTALLED_VIEW);
      hDstLB = GetDlgItem(hwndC, ID_LB_INSTALLED);
      LBtoLB_Copy(hSrcLB, hDstLB, DEST_BEFORE);

      GetDlgItemText(hwndC, ID_REQUIRED_KB_VIEW, szBuf, MAXSTR);
      SetDlgItemText(hwndC, ID_REQUIRED_KB, szBuf);

      hSrcLB = GetDlgItem(hwndC, ID_LB_UNINSTALL_VIEW);
      hDstLB = GetDlgItem(hwndC, ID_LB_UNINSTALLED);
      LBtoLB_Copy(hSrcLB, hDstLB, DEST_BEFORE);
   }
}



/***************************************************************************

LBtoLB_Copy
-----------

DESCRIPTION:

   This procedure 



HISTORY:

   Modified by:      Date:       Comment:

   PAK               9/23/91     Created

***************************************************************************/
void PRIVATE LBtoLB_Copy(HWND hSrcLB, HWND hDstLB, BOOL bDelDest)
{
   char  szBuf[MAXSTR];
   DWORD dwCount, dwSpace;
   int   i, iDst;

   if (bDelDest)
      SendMessage(hDstLB, LB_RESETCONTENT, 0, 0L);

   dwCount = SendMessage(hSrcLB, LB_GETCOUNT, 0, 0L);

   for (i = 0; (DWORD)i < dwCount; i++)
   {
      /* Get LB entries from Source. */
      SendMessage(hSrcLB, LB_GETTEXT, i, (DWORD)(LPSTR)szBuf);
      dwSpace = SendMessage(hSrcLB, LB_GETITEMDATA, i, 0L);

      /* Copy LB entries to Dest. */
      iDst = (int)SendMessage(hDstLB, LB_ADDSTRING, 0, (DWORD)(LPSTR)szBuf);
      SendMessage(hDstLB, LB_SETITEMDATA, iDst, dwSpace);
   }

   if (!bDelDest)
      SendMessage(hSrcLB, LB_RESETCONTENT, 0, 0L);
}


/* wsUpdateCongratsDlg
 *
 * This function will update the "space required:" and proper "KB Used:"
 * fields in the "congratulations" dialog box after the user has chosen
 * to "customize" a particular windows component group.
 *
 * ENTRY: hDlgCustom - Handle to the "customize" dialog.
 *
 *        hDlgParent - Handle to parent dialog to be updated.
 *
 *        wItemID    - Word value that tells us which "KB" fields to update.
 *
 * EXIT: None
 *
 */
void PRIVATE wsUpdateCongratsDlg(HWND hDlgCustom, HWND hDlgParent,
                                 WORD wItemID)
{
   char  szPrevUsed[MAXSTR];
   char  szNewReq[MAXSTR];
   char  szSpaceUsed[MAXSTR];
   long  lResult, lOldReq;
   DWORD ulNewReq;
   DWORD dwNumItemsUninstalled;

   GetDlgItemText(hDlgParent,wItemID-SIZE_PARAM,szPrevUsed,MAXSTR); // Old KB Used: (parent).
   GetDlgItemText(hDlgCustom,ID_REQUIRED_KB,szNewReq,MAXSTR);       // Space required (child).

   if (! lstrcmpi(szPrevUsed,szNewReq) )     // Check the nothing moved condition.
      return;

   ulNewReq = atol(szNewReq);

   GetDlgItemText(hDlgParent,ID_REQUIRED_KB,szSpaceUsed,MAXSTR);// Space Used: (parent).
   SetDlgItemText(hDlgParent,wItemID-SIZE_PARAM,szNewReq);      // Set KB Used: (parent).

   if ( gbDiskSpaceFreed )
      lOldReq = -atol(szSpaceUsed);
   else
      lOldReq = atol(szSpaceUsed);

   // Calculate new "Space Used" for parent. This = Space Used - (Old KB Used - New KB Used)

   lResult = lOldReq - atol(szPrevUsed) + ulNewReq;

   if (lResult < 0)
   {
      SetDlgItemText(hDlgParent, ID_STATUS0,
                     wsLoadSz(IDS_DISKSPACE_FREED,NULL,0));
      gbDiskSpaceFreed = TRUE;
      lResult = -lResult;
   }
   else
   {
      SetDlgItemText(hDlgParent, ID_STATUS0,
                     wsLoadSz(IDS_DISKSPACE_EXTRA,NULL,0));
      gbDiskSpaceFreed = FALSE;
   }

   wsprintf(szSpaceUsed,"%lu",lResult);               // Convert long to string.
   wsNumericFormat(szSpaceUsed,szNewReq);             // Format string for display.

   SetDlgItemText(hDlgParent,ID_REQUIRED_KB,szNewReq);// Output to DlgItem ID.

   dwNumItemsUninstalled = SendDlgItemMessage(hDlgCustom, ID_LB_UNINSTALLED,
                                              LB_GETCOUNT, 0, 0L);

   /* If None installed */
   if (ulNewReq == 0)
      CheckDlgButton(hDlgParent, wItemID - CUSTOM_PARAM, NO_CHECK);
   /* If All installed */
   else if (dwNumItemsUninstalled == 0)
      CheckDlgButton(hDlgParent, wItemID - CUSTOM_PARAM, CHECKED);
   /* If Partially installed */
   else
      CheckDlgButton(hDlgParent, wItemID - CUSTOM_PARAM, GREY_OUT);
}

/* wsCustomizeDlg
 *
 * Dialog proc that handles the "customize" dialog.
 *
 */
BOOL EXPORT wsCustomizeDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   static   WORD  wCurrSel;
   int      nSel;

   switch (wMsg)
   {
      case WM_SYSCOMMAND:           // suppress taskman
         if (wParam == SC_TASKLIST)
             return(TRUE);
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_LB_INSTALLED_VIEW:
            case ID_LB_UNINSTALL_VIEW:
            {
               WORD wButtonID;

               switch (HIWORD(dwParam))
               {
                  case LBN_SELCHANGE:
                     wCurrSel = (WORD)SendDlgItemMessage(hDlg, wParam,
                                                         LB_GETCARETINDEX,
                                                         0, 0);
                     break;

                  case LBN_DBLCLK:
                     DoDoubleCLickMove(hDlg, wParam, wCurrSel);
                     if ( (int)SendDlgItemMessage(hDlg,ID_LB_UNINSTALL_VIEW,
                                                  LB_GETCOUNT, 0, 0L) <= 0)
                        EnableWindow(GetDlgItem(hDlg, ID_ADD_ALL),FALSE);
                     else
                        EnableWindow(GetDlgItem(hDlg, ID_ADD_ALL),TRUE);
                     break;

                  default:
                     break;
               }
               wsUpdateStatus(hDlg, wParam, dwParam);

               nSel = (int)SendDlgItemMessage(hDlg, wParam, LB_GETSELCOUNT,0,0L);

               if (wParam == ID_LB_UNINSTALL_VIEW)
                  wButtonID = ID_ADD;
               else // ID_LB_INSTALLED_VIEW
                  wButtonID = ID_REMOVE;

               if (nSel)
                  EnableWindow(GetDlgItem(hDlg,wButtonID),TRUE);
               else
                  EnableWindow(GetDlgItem(hDlg,wButtonID),FALSE);
               break;
            }

            case ID_OK:
               PostMessage(hDlg, WS_CUSTOMIZE_OK, 0, 0);
               break;

            case ID_CANCEL:
               PostMessage(hDlg, WS_CUSTOMIZE_CANCEL, 0, 0);
               break;

            case ID_ADD:
            case ID_ADD_ALL:
               wsDoCustomMoves(hDlg, wParam);
               SetDlgItemText(hDlg, ID_U_NUMSELECTED, "0");
               SetDlgItemText(hDlg, ID_U_SELECTEDKB, "0");

               if ( (int)SendDlgItemMessage(hDlg, ID_LB_UNINSTALL_VIEW,
                                            LB_GETCOUNT, 0, 0L) <= 0)
                  EnableWindow(GetDlgItem(hDlg,ID_ADD_ALL),FALSE);

               EnableWindow(GetDlgItem(hDlg,ID_ADD),FALSE);
               PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg,ID_OK), 1L);
               break;

            case ID_REMOVE:
               wsDoCustomMoves(hDlg, wParam);
               SetDlgItemText(hDlg, ID_I_NUMSELECTED, "0");
               SetDlgItemText(hDlg, ID_I_SELECTEDKB, "0");
               EnableWindow(GetDlgItem(hDlg,ID_ADD_ALL), TRUE);
               EnableWindow(GetDlgItem(hDlg,ID_REMOVE), FALSE);
               PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg,ID_OK), 1L);
               break;

            default:
               return(FALSE);
         }
         return(TRUE);

         case WM_ACTIVATE:
            if (! wParam && IsWindowVisible(hDlg) ) {
//               SetFocus(GetDlgItem(hDlg, ID_HELP));
               SendMessage(hDlg, DM_SETDEFID, ID_OK, 0L);
               SetFocus(GetDlgItem(hDlg, ID_OK));
            }
            break;

      case WM_INITDIALOG:
      {
         WORD  wInstalledState;
         DWORD ulSumUsed = 0;

         wInstalledState = wsInitCustom(hDlg, dwParam, &ulSumUsed);
         PostMessage(hDlg, WS_CUSTOMIZE_INIT, wInstalledState, ulSumUsed);
         EnableWindow(GetDlgItem(hDlg,ID_ADD),FALSE);
         EnableWindow(GetDlgItem(hDlg,ID_REMOVE),FALSE);
         wsDlgInit(hDlg);
         return(TRUE);
      }
   }
   return(FALSE);
}


/***************************************************************************

DoDoubleCLickMove
-----------------

DESCRIPTION:

   This procedure 



HISTORY:

   Modified by:      Date:       Comment:

   PAK               9/24/91     Created

***************************************************************************/
void PRIVATE DoDoubleCLickMove(HWND hDlg, WORD wLBID, WORD wLBItem)
{
   HWND  hSrcLB, hDstLB;
   BOOL  bAdd;
   char  szBuf[MAXSTR];
   char  szBuf2[MAXSTR];
   DWORD dwSpace;
   WORD  wDstIndex;

   bAdd = (wLBID == ID_LB_UNINSTALL_VIEW);

   hSrcLB = GetDlgItem(hDlg, wLBID);

   if (bAdd)
      hDstLB = GetDlgItem(hDlg, ID_LB_INSTALLED_VIEW);
   else
      hDstLB = GetDlgItem(hDlg, ID_LB_UNINSTALL_VIEW);

   /* Get text and data. */
   SendMessage(hSrcLB, LB_GETTEXT, wLBItem, (DWORD)(LPSTR)szBuf);
   dwSpace = SendMessage(hSrcLB, LB_GETITEMDATA, wLBItem, 0);

   /* Copy to other List Box. */
   wDstIndex = (WORD)SendMessage(hDstLB, LB_ADDSTRING, 0, (DWORD)(LPSTR)szBuf);
   SendMessage(hDstLB, LB_SETITEMDATA, wDstIndex, dwSpace);

   /* Delete item from source List Box. */
   SendMessage(hSrcLB, LB_DELETESTRING, wLBItem, 0);

   /* Get current KB required. */
   GetDlgItemText(hDlg, ID_REQUIRED_KB_VIEW, szBuf, MAXSTR);

   if (bAdd)
      dwSpace = atol(szBuf) + dwSpace;
   else
      dwSpace = atol(szBuf) - dwSpace;

   /* Update KB required. */
   wsprintf(szBuf2, "%lu", dwSpace);
   wsNumericFormat(szBuf2,szBuf);
   SetDlgItemText(hDlg, ID_REQUIRED_KB_VIEW, szBuf);
}


/***************************************************************************

wsUpdateStatus
--------------

DESCRIPTION:

   This procedure will update the status line at the bottom of the Dialog
   which states the number of files which are selected in the uninstall
   LB plus the number of bytes these files add up to.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               9/20/91     Created

***************************************************************************/
void PRIVATE wsUpdateStatus(HWND hDlg, WORD wParam, DWORD dwParam)
{
#define MAX_CUSTOM 80

   HWND  hLB;
   char  szBuf2[15],szBuf[15];
   int   aiIndex[MAX_CUSTOM], i;
   DWORD ulNumSel, ulSpace = 0;
   WORD  wText1ID, wText2ID;

   hLB = GetDlgItem(hDlg, wParam);

   ulNumSel = SendMessage(hLB, LB_GETSELITEMS, MAX_CUSTOM,
                          (DWORD)(LPSTR)aiIndex);

   for (i = 0; (DWORD)i < ulNumSel; i++)
      ulSpace += SendMessage(hLB, LB_GETITEMDATA, aiIndex[i], 0);

   if (wParam == ID_LB_UNINSTALL_VIEW)
   {
      wText1ID = ID_U_NUMSELECTED;
      wText2ID = ID_U_SELECTEDKB;
   }
   else
   {
      wText1ID = ID_I_NUMSELECTED;
      wText2ID = ID_I_SELECTEDKB;
   }

   wsprintf(szBuf2,"%lu",ulNumSel); // Convert long to string.
   wsNumericFormat(szBuf2,szBuf);   // Format string for display.
   SetDlgItemText(hDlg, wText1ID, szBuf);

   wsprintf(szBuf2,"%lu",ulSpace); // Convert long to string.
   wsNumericFormat(szBuf2,szBuf);  // Format string for display.
   SetDlgItemText(hDlg, wText2ID, szBuf);
}

/* void PRIVATE wsDoCustomMoves(HWND hDlg, WORD wFuncID );
 *
 * Function handles the "Add", "Remove" and "Add All" user responces to the
 * customize dialog. This basicly consists of adding and removing items from
 * the "Installed" and "Uninstalled" listboxes and calculating the space
 * required value depending on items chosen to be "uninstalled"
 *
 * ENTRY: hDlg - Handle to "customize" dialog. (contins the listboxes were
 *               interested in.)
 *
 *        wFuncID - Word that tells us which function were responding to.
 *                  (Add, Remove, or Add All.)
 *
 * EXIT: None.
 *
 */
void PRIVATE wsDoCustomMoves(hDlg,wFuncID)
HWND hDlg;
WORD wFuncID;
{
   char  szBuf[MAXSTR];
   char  szBuf2[MAXSTR];
   HWND  hSrcLB;
   HWND  hDstLB;
   DWORD ulSpace;
   DWORD ulSum = 0;
   int   iSelected;
   int   *piSelected = NULL;
   int   iIndex;
   int   iDstIndex;
   int   i = 0;
   int   iDelCnt = 0;

   /*
    *  First, establish the "source" and "destination" listboxes since this
    *  codes job is to move selected items from one listbox to the other.
    */
   if ( wFuncID == ID_REMOVE ) {
      hDstLB = GetDlgItem(hDlg,ID_LB_UNINSTALL_VIEW);  // Dst = Handle to "uninstalled" listbox.
      hSrcLB = GetDlgItem(hDlg,ID_LB_INSTALLED_VIEW);    // Src = Handle to "installed" listbox.
   }
   else {
      hSrcLB = GetDlgItem(hDlg,ID_LB_UNINSTALL_VIEW);  // Src = Handle to "uninstalled" listbox.
      hDstLB = GetDlgItem(hDlg,ID_LB_INSTALLED_VIEW);    // Dst = Handle to "installed" listbox.
   }
   /*
    *  Now, move the items from the source list box to the dest listbox. First
    *  we need to find out how many items to move.
    */
   if ( wFuncID == ID_ADD_ALL )
      iSelected = (int)SendMessage(hSrcLB,LB_GETCOUNT,0,0);
   else {
      if ( iSelected =(int)SendMessage(hSrcLB,LB_GETSELCOUNT,0,0) ) {
         piSelected = (int*)LocalAlloc(LPTR,(iSelected*sizeof(int)));
         SendMessage(hSrcLB,LB_GETSELITEMS,iSelected,(DWORD)(int far*)piSelected);
      }       
   }
   /*
   *  Ok, now we'll move the strings! We have to keep track of the deleted string
   *  count because each time we delete a string we have to decrement the next index
   *  by the total number of deleted strings. Also, do the diskspace calculations.
   */
   while ( i < iSelected ) {
      if ( wFuncID == ID_ADD_ALL )
         iIndex = i - iDelCnt;
      else
         iIndex = piSelected[i] - iDelCnt;

      SendMessage(hSrcLB,LB_GETTEXT,iIndex,(DWORD)(LPSTR)szBuf); // Get SrcLB string.
      ulSpace = SendMessage(hSrcLB,LB_GETITEMDATA,iIndex,0);     // Get Src disk space.
      iDstIndex = (int)SendMessage(hDstLB,LB_ADDSTRING,0,        // String to DstLB.
                                 (DWORD)(LPSTR)szBuf);
      SendMessage(hDstLB,LB_SETITEMDATA,iDstIndex,ulSpace);      // Set Dst disk space.
      SendMessage(hSrcLB,LB_DELETESTRING,iIndex,0);              // Delete string from Src.
      ++iDelCnt;
      ++i;
      ulSum += ulSpace;           // Sumation of total disk space.
   }
   // Update the "Space Required:" value.

   GetDlgItemText(hDlg,ID_REQUIRED_KB_VIEW,szBuf,MAXSTR);  // Get current space required.

   ulSpace = atol(szBuf);

   if ( wFuncID == ID_REMOVE )    // Calculate new space required.
      ulSpace -= ulSum;
   else
      ulSpace += ulSum;

   wsprintf(szBuf2,"%lu",ulSpace);               // Convert long to string.
   wsNumericFormat(szBuf2,szBuf);                // Format string for display.
   SetDlgItemText(hDlg,ID_REQUIRED_KB_VIEW,szBuf);    // Output to DlgItem ID.

   if ( piSelected )                 // Only free it if we allocated it!
      LocalFree((HANDLE)piSelected);
}

/* wsInitCustom
 *
 * Function will handle all the initialization needed for a "customize" dialog.
 * this consists of initializing the "installed" listbox with the appropiate items
 * from setup.inf.
 *
 * ENTRY: hDlg - Handle to the parent dialog (the customize dialog).
 *
 *        HIWORD(lParam) - Hwnd to the "partial install" dialog. We need this
 *                         because were going to scam some text from the appropiate
 *                         checkbox for use the the "customize" dialog window
 *                         caption.
 *
 *        LOWORD(lParam) - Item ID from the "partial install" dialog that tells
 *                         us which of the partial install components were
 *                         "customizing".
 *
 *        ulSumUsed      - Pointer to unsigned long where we'll put the disk space
 *                         summation of all items placed into Installed listbox.
 *
 * EXIT: WORD:
 *       PARTIAL  - Items are partially installed.
 *       COMPLETE - Items are completely installed.
 *       NONE -     Items are completely uninstalled.
 *
 */
WORD PRIVATE wsInitCustom(HWND hDlg, DWORD dwParam, DWORD *ulSumUsed)
{
   char  szDisp[MAXSTR];
   char  szBuf[MAXSTR];
   char  *szPtr = szBuf;
   int   iID;
   HWND  hInstLB;
   HWND  hUninstLB;
   WORD  wState;

   GetDlgItemText(LOWORD(dwParam),HIWORD(dwParam),szBuf,MAXSTR);  // Get dialog caption.

   while( *szPtr != '&' )       // Rip out the Acclerator ampersand '&'.
      szPtr = AnsiNext(szPtr);
   *szPtr = '\0';
   lstrcat(szBuf,szPtr+1);

   SetWindowText(hDlg,szBuf);  // Set Dialog caption.

   switch(HIWORD(dwParam)) {
      case ID_README:
         iID = IDS_README;
         break;
      case ID_ACCESSORIES:
         iID = IDS_APPS;
         break;
      case ID_GAMES:
         iID = IDS_GAMES;
         break;
      case ID_SAVERS:
         iID = IDS_SCRS;
         break;
      case ID_WALLPAPER:
         iID = IDS_BMPS;
         break;
   }
   wsLoadSz(IDS_WIN,szBuf,MAXSTR);                 // Get "win."
   lstrcat(szBuf,wsLoadSz(iID,NULL,0));            // Now Cat on section name.
   hInstLB = GetDlgItem(hDlg,ID_LB_INSTALLED);     // Get handle to "installed" listbox.
   hUninstLB = GetDlgItem(hDlg,ID_LB_UNINSTALLED); // Get handle to "uninstalled" listbox.

   wState = wsInitCustomListBoxes(szBuf,hInstLB,hUninstLB,ulSumUsed);

   wsprintf(szBuf,"%lu",*ulSumUsed);            // Convert long to string.
   wsNumericFormat(szBuf,szDisp);               // Format numeric string for display.
   SetDlgItemText(hDlg,ID_REQUIRED_KB,szDisp);  // Output to DlgItem ID.

   return wState;
}

/* wsInitCustomListBoxes
 *
 * This function will initialize the listboxes in the "customize" dialogs for both
 * first time install and maint mode "add/remove" operations.
 *
 * ENTRY: szInfSect - Pointer to inf section that is to be processed into the
 *                    "customize" dialog.
 *
 *        hInstLB   - Handle to "Installed" Listbox.
 *
 *        hUninstLB - Handle to "Uninstalled" Listbox.
 *
 *        ulSumUsed - Pointer to location for storage of summation of disk
 *                    space used for all items in the "installed" listbox.
 *
 * EXIT: WORD:
 *       PARTIAL  - Items are partialy installed.
 *       COMPLETE - Items are completely installed.
 *       NONE -     Items are completely uninstalled.
 *
 *
 */
WORD PRIVATE wsInitCustomListBoxes(char *szInfSect, HWND hInstLB,
                                   HWND hUninstLB, DWORD *ulSumUsed)
{
   char  szBuf[MAXSTR];
   char  szBuf2[MAXSTR];
   DWORD *ulSum;
   DWORD ulVal, ulVal2;
   DWORD ulSumFree = 0;
   HWND  hLB;
   int   iIndex;
   PINF  pinf;

   pinf = infFindSection(NULL,szInfSect);

   // Add the string and also use the itemdata lparam for the disk space value.

   while( pinf )
   {
      if ( !wsFileInstalled(pinf) )
      {
         ulSum = &ulSumFree;
         hLB = hUninstLB;
      }
      else
      {
         ulSum = ulSumUsed;
         hLB = hInstLB;
      }

      if ( infParseField(pinf,2,szBuf,sizeof(szBuf)) && infParseField(pinf,3,szBuf2,sizeof(szBuf2)) )
      {
         ulVal = atol(szBuf2);
         ulVal2 = ulVal >> 10;

         if (ulVal & 1023)
            ulVal2++;

         wsprintf(szBuf2,"%lu",ulVal2);
         lstrcat(szBuf, " (");
         lstrcat(szBuf, szBuf2);
         lstrcat(szBuf, "K)");

         iIndex = (int)SendMessage(hLB,LB_ADDSTRING,0,(DWORD)((LPSTR)szBuf));

         if ( iIndex >= 0 )
         {
            *ulSum += ulVal;
            SendMessage(hLB,LB_SETITEMDATA,iIndex,ulVal);
         }
      }
      pinf = infNextLine(pinf);
   }
   if ( *ulSumUsed && ulSumFree )
      return PARTIAL;
   else if ( *ulSumUsed )
      return COMPLETE;
   else
      return NONE;
}

/* wsFileInstalled
 *
 * Function will determine if the file identified by pinf is installed
 * or not. Note that during first time install we identify all files
 * as "installed".
 *
 * ENTRY: pinf - Pointer to .inf line that contains filename information.
 *
 * EXIT: BOOL - TRUE:  indicates file is installed.
 *              FALSE: indicates file is not installed.
 *
 */
BOOL PRIVATE wsFileInstalled(PINF pinf)
{
   char szWinDir[MAXPATHLEN];
   char szBuf[MAXSTR];
   FCB  MyFCB;            /* Need an FCB for findfirst/findnext */

   if ( fFirstTime )
      return TRUE;

   if ( infParseField(pinf,1,szBuf,sizeof(szBuf)) ) {
      lstrcpy(szWinDir,szSetupPath);
      if ( szBuf[1] == ':' ) 
         catpath(szWinDir,szBuf+2);
      else
         catpath(szWinDir,szBuf);
      return (DosFindFirst(&MyFCB,(LPSTR)szWinDir,ATTR_FILES));
   }
   else
      return FALSE;
}

/* wsGetSizeInfo
 * 
 * Function will return size information for the section name identified by
 * wResID and szProfile in the szDstBuf provided. Size information is returned
 * as a string.
 *
 * ENTRY: hDlg - handle to parent dialog box
 *
 *        wResID - Resource ID used to lookup the string that is used to create
 *                 the .inf "section name/profile"
 *
 *        szProfile - Profile string used to create the .inf "section name/profile"
 *
 *        szDestBuf - Destination for size info that we get from the .inf file.
 *
 * EXIT: None.
 *
 */
void PUBLIC wsGetSizeInfo(HWND hDlg, WORD wResID, PSTR szProfile, PSTR szDstBuf)
{
   char szBuf[MAXSTR];

   wsLoadSz(IDS_WIN,szBuf,MAXSTR);           // Get "win."
   lstrcat(szBuf,wsLoadSz(wResID,NULL,0));   // Cat on section name.
   lstrcat(szBuf,".");
   lstrcat(szBuf,szProfile);                 // Cat on profile string.

   if (! infLookup(szBuf,szDstBuf,MAX_NUMERIC_STRING) )   // Get size info from .inf file.
      szDstBuf[0] = '\0';
}

/* wsNumericFormat
 *
 * This function will format a numeric string using comma seperators for
 * the thousands. The seperator used will be one specified in win.ini in
 * the [intl] section via the sThousand=, profile.
 *
 * ENTRY: szSrcBuf - Pointer to string in it's "raw" form.
 *
 *        szDispBuf - Pointer to buffer that will be returned with the thousands
 *                    seperated numeric string.
 *
 * EXIT: None.
 *
 */
void PUBLIC wsNumericFormat(PSTR szSrcBuf,PSTR szDispBuf)
{
#define INTL   "intl"
#define THOU   "sThousand"
#define WININI "win.ini"

   PSTR  szIndex = szSrcBuf;
   PSTR  szDispBufHead = szDispBuf;
   int   i = 0;
   char  szThouSep[2];
   char  cThouSep;

   if ( !szSrcBuf || !szSrcBuf[0] )
      return;

   GetPrivateProfileString(INTL, THOU, ",", szThouSep, 2, WININI);
   cThouSep = szThouSep[0];

   /* if thousand seperator is NULL, just return szSrcBuf. */
   if (!cThouSep)
   {
      lstrcpy(szDispBuf, szSrcBuf);
      return;
   }

   while( *szIndex ) {    // seek end of string and increment the display buffer
      szIndex++;          // because were going to fill it up in reverse order.
      szDispBuf++;
   }
   szIndex--;                     // Back up to last digit of src.

   i = (lstrlen(szSrcBuf) / 3);          // This code calculates how many thousand
   if (! (lstrlen(szSrcBuf) % 3) && i )  // seperators will be needed.
      szDispBuf += (i-1);
   else
      szDispBuf += i;

   *szDispBuf-- = '\0';           // Terminate display buffer and back up.

   i = 0;
   while( TRUE ) {
      while( (szIndex != szSrcBuf) && (i < 3) ) {
         *szDispBuf-- = *szIndex--;
         ++i;
      }
      if ( szDispBuf != szDispBufHead ) {
         *szDispBuf-- = cThouSep;
         i=0;
      }
      else {
         *szDispBuf = *szIndex;      // Last char.
         break;
      }
   }
}

/* atol
 *
 * Function will convert a string to an unsigned long. This function
 * will also need to deal with strings containing thousands seperators.
 *
 * ENTRY: szBuf - Buffer containing string to be converted.
 *
 * EXIT: unsigned LONG.
 *
 */
DWORD PUBLIC atol(LPSTR szBuf)
{
   DWORD n = 0;

   while (*szBuf)
   {
      if (ISDIGIT(*szBuf))
      {
         n *= 10;
         n += *szBuf - '0';
      }
      szBuf++;
   }
   return(n);
}

