/***************************************************************************

MODULE: wsuUVCD.c -- User Verification / Copy Disincentive Module

   
   This file contains procedures that handles the calls associated with
   the user verification and copy disincentive scheme.


   Copyright (C) Microsoft, 1990


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/7/90     Created

***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "frogman.h"

/* PRIVATE Definitions */

typedef struct {
   char *pszUser;
   char *pszOrg;
} USERINFO, NEAR *PUSERINFO;

typedef struct {
   char *pszStr1;
   char *pszStr2;
} COPYWARN, NEAR *PCOPYWARN;

void     PRIVATE  PromptForSetupIniDisk(char, char *);
unsigned PRIVATE  OpenSetupIni(char *, int *);
BOOL     PRIVATE  wsWarnCopyInfringe(unsigned, char *, char *);

/***************************************************************************

UserVerification
----------------

DESCRIPTION:

   This procedure implements the User Verifcation / Copy Discincentive
   scheme as proposed by International.

   This portion of UV/CD handles all cases of install except for Net Admin
   install which is done in the dos half of setup (as windows is not invoked).
   
   For Install from floppy we copy everything, and modify setup.ini
   on Installation diskettes.  The modifications to SHELL.DLL are done
   after it has been copied to the installed Windows directory
   (in wsinst.c).

   For install from net or hard disk (Non-removable media), the user is
   prompted for his name only and the company name is taken to be the name
   that comes with shell.dll.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/5/90     Created

   PAK               12/31/90    Redesigned

***************************************************************************/
unsigned PUBLIC UserVerification(char *pszUserName, char *pszOrgName,
                                 DWORD dwAIFlag)
{
   WORD     wDrvType;
   int      iDrvNum, iFH;
   PINF     pinf;
   char     szSourcePath[MAXPATHLEN];
   char     szSetupIni[MAX_FILE_SPEC]; // MAX_FILE_SPEC = 15
   unsigned uRetVal = IS_ORIGINAL_INI;
   USERINFO UsrInf;
   char     szFullPathSetupIni[MAXPATHLEN + MAX_FILE_SPEC];
   BOOL     bMungeSetupIni = FALSE;
   char     szText[MAX_RES * 2];

   DPRINTF(("szDiskPath = %s\n",szDiskPath))

   iDrvNum = (int)(UPCASE(*szDiskPath) - 'A');
   wDrvType = GetDriveType(iDrvNum);

   DPRINTF(("wDrvType=%d - Removable=2, Fixed=3, Remote=4\n",wDrvType))

   /*
   if not floppy install, user verification has been done during net 
   administrator setup; so don't ask for company name unless floppy
   install.
   */

   if (wDrvType == DRIVE_REMOVABLE) 
   {
      /*
      get setup.ini name and location
      
      [user] section looks like this --> 2:setup.ini
      */
      if ( ((pinf = infFindSection(NULL,USER_SECT)) == 0) ||
           (*pinf == 0) || (*(pinf+2) == 0)
         )
      {
         wsLoadSz(IDS_CORRUPT_INF1, szText,MAX_RES);
         lstrcat(szText,wsLoadSz(IDS_CORRUPT_INF2, NULL,0));
         MessageBox(NULL, szText,szCaption, MB_OK | MB_ICONEXCLAMATION);
         // The conditions are all fatal; Return Exit Code
         return INI_FAILURE_EXIT;
      }

      /* If there is a second field on [user] line in setup.inf do not
         munge setup.ini. Use szSetupIni it's convenient. */
      *szSetupIni = '\0';
      infParseField(pinf, 2, szSetupIni, sizeof(szSetupIni));
      if ( lstrlen(szSetupIni) == 0 )
         bMungeSetupIni = TRUE;

      if ( bMungeSetupIni )
      {
         PromptForSetupIniDisk(*pinf, szSourcePath);

         /* Build fully qualified pathname of where SETUP.INI should be */
         lstrcpy(szFullPathSetupIni, szSourcePath);
         infParseField(pinf+2, 1, szSetupIni, sizeof(szSetupIni));
         catpath(szFullPathSetupIni, szSetupIni);
 
         uRetVal = OpenSetupIni(szFullPathSetupIni, &iFH);

         if (uRetVal == INI_FAILURE_EXIT || uRetVal == CONSCIENTIOUS_EXIT ||
            uRetVal == MISSING_INI_FILE)
            return uRetVal;
      
         uRetVal = IsOriginalSetupIni(iFH, pszUserName, pszOrgName, TRUE);
      }
  
      if (uRetVal == IS_ORIGINAL_INI)
      {
         /* Is this an Automated Install ? */
         if (dwAIFlag & AIF_USER_INFO)
         {
            lstrcpy(pszUserName, gszAIUserName);
            lstrcpy(pszOrgName, gszAIOrgName);
         }
         else
         {
            /* if not specified for automated install, prompt user */
            UsrInf.pszUser = pszUserName;
            UsrInf.pszOrg = pszOrgName;

            // Prompt For User Info
            if (!fDialogWithlParam(DLG_USER_INFO, hwndWS, wsUserInfoDlg,
                                   MAKELONG(&UsrInf,0)))
            {
               if ( bMungeSetupIni )
                  _lclose(iFH);
               return NORMAL_EXIT;
            }
         }

         if ( bMungeSetupIni )
         {
            SetErrorMode(TRUE);

            while (!MungeSetupIni(szFullPathSetupIni,&iFH,pszUserName,pszOrgName))
            {
               if (MessageBox(NULL, wsLoadSz(IDS_WRITE_PROTECT, NULL, 0), szCaption,
                              MB_RETRYCANCEL | MB_ICONEXCLAMATION) == ID_CANCEL)
               {
                  _lclose(iFH);
                  SetErrorMode(FALSE);
                  return NORMAL_EXIT;
               }
            }
            SetErrorMode(FALSE);
            _lclose(iFH);           
         }
      }
      else
      {
         // close setup.ini now since nothing further will be done with it
         if ( bMungeSetupIni )
            _lclose(iFH);

         // setup.ini file is either missing, corrupted, or floppys
         //  have been previously used
         if (!wsWarnCopyInfringe(uRetVal, pszUserName, pszOrgName))
            uRetVal = CONSCIENTIOUS_EXIT;
      }
   }
   else if (dwAIFlag & AIF_USER_INFO)
   {
      /* Automated Install not from floppy. From remote or fixed drive */
      lstrcpy(pszUserName, gszAIUserName);
      lstrcpy(pszOrgName, gszAIOrgName);
      uRetVal = PREV_USE_INI_FILE;
   }
   else
   {
      /* Not Automated install from remote or fixed drive
         Not install from floppy
         Must be from remote or fixed drive
      */
      UsrInf.pszUser = pszUserName;

      /* Prompt For User Name Only */
      if (!fDialogWithlParam(DLG_USER_NAME, hwndWS, wsUserNameDlg,
                                          MAKELONG(&UsrInf,0)))
         uRetVal = NORMAL_EXIT;
      else
         uRetVal = NOT_FLOPPY_INSTALL;
   }
   return uRetVal;
}

/***************************************************************************

PromptForSetupIniDisk
---------------------

DESCRIPTION:

   This procedure first checks to see if the disk which contains setup.ini
   is currently in the drive.  If yes it just returns, if not it just keeps
   prompting until the correct disk is inserted.  The disk is identified by
   means of a label file contained on each disk. e.g. DISK2


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/30/90    Created

***************************************************************************/
void PRIVATE PromptForSetupIniDisk(char cDisk, char *szPath)
{
   char     szDisk[2];
   char     szInf[MAX_INF_LINE_LEN];
   BOOL     bCorrectDisk = FALSE;
   FCB      fcb;
   char     szLabelFullPath[MAXPATHLEN + MAX_FILE_SPEC]; // 64 + 15
   char     szLabelFile[MAX_FILE_SPEC];   // 15


   szDisk[0] = (char)UPCASE(cDisk);
   szDisk[1] = '\0';

   infGetProfileString(NULL,wsLoadSz(IDS_DISKS,NULL,0),szDisk,szInf,sizeof(szInf));

   infParseField(szInf, DISKS_LABEL_FLD, szLabelFile,sizeof(szLabelFile));

   /* szDiskPath is global */
   lstrcpy(szPath, szDiskPath);

   while (TRUE)
   {
      lstrcpy(szLabelFullPath, szPath);
      catpath(szLabelFullPath, szLabelFile);

      bCorrectDisk = DosFindFirst(&fcb, szLabelFullPath, ATTR_FILES);
      
      if (bCorrectDisk)
         break;

      EnableExit(TRUE);
      wsInsertDisk(cDisk, szPath);
      EnableExit(FALSE);
   }
}



/***************************************************************************

OpenSetupIni
------------

DESCRIPTION:

   This procedure will attempt to open the user information file setup.ini.
   It will return various error codes, one of which is fatal( when setup.ini
   is present but not modifiable).  It should be noted that this case
   indicates serious foul-play.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/30/90    Created

***************************************************************************/
unsigned PRIVATE OpenSetupIni(char *pszSetupIni, int *piFH)
{
   unsigned uError;
   char        szText[MAX_RES * 2];


   // Try and open SETUP.INI
   *piFH = _lopen(pszSetupIni, OF_READ | OF_SHARE_DENY_WRITE);

   if (*piFH == -1)
   {
      if (!wsWarnCopyInfringe(MISSING_INI_FILE, NULL, NULL))
         return CONSCIENTIOUS_EXIT;
      else
         return MISSING_INI_FILE;
   }
   else
   {
      // Now try and open setup.ini for writing,  we might as well
      // find out now if setup.ini is read_only. this does not
      // determine whether the diskette that setup.ini is on, is
      // write protected
      //
      _lclose(*piFH);

      *piFH = _lopen (pszSetupIni, OF_READWRITE | OF_SHARE_EXCLUSIVE);

      if (*piFH == -1)
      {
         uError = DosSetFileNormal(pszSetupIni);

         if (uError)
         {
            wsLoadSz(IDS_CANT_OPEN_SI_BASE , szText,MAX_RES);
            lstrcat(szText,wsLoadSz(IDS_PSS_TAIL, NULL,0));
            MessageBox(NULL, szText, szCaption, MB_OK | MB_ICONEXCLAMATION);
            return INI_FAILURE_EXIT;
         }

         // Now that we've changed the mode we should be able to open
         *piFH = _lopen (pszSetupIni, OF_READWRITE | OF_SHARE_EXCLUSIVE);
         // But if we can't : I GIVE UP
         if (*piFH == -1)
         {
            wsLoadSz(IDS_CANT_OPEN_SI_BASE , szText,MAX_RES);
            lstrcat(szText,wsLoadSz(IDS_PSS_TAIL, NULL,0));
            MessageBox(NULL, szText, szCaption, MB_OK | MB_ICONEXCLAMATION);
            return INI_FAILURE_EXIT;
         }
      }
   }

   //
   // if we make it to here setup.ini is open for writing; piFH should point
   // to valid File Handle.  Return anything but a return code which would
   // cause setup to exit
   //
   return IS_ORIGINAL_INI;
}


/***************************************************************************

wsUserInfoDlg
-------------

DESCRIPTION:

   This dialog procedure prompts the user to enter his name and organization.
   Once these are entered the user is asked to verify there correctness.

   The user has the option of exiting setup from this dialog.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/31/90    Created

***************************************************************************/
BOOL EXPORT wsUserInfoDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   static            bFocusOnCompany;
   static PUSERINFO  pUserInf;
   static char      *pszUser;
   static char      *pszOrg;
   int               iRetVal;

   switch(wMsg)
   {
      case WM_SYSCOMMAND:    // suppress taskman
         if (wParam != SC_TASKLIST)
            return FALSE;
         break;

      case WM_COMMAND:
         switch(wParam)
         {
            case ID_EDIT1:
               if (HIWORD(dwParam) == EN_SETFOCUS)
                  bFocusOnCompany = FALSE;
               break;

            case ID_EDIT2:
               if (HIWORD(dwParam) == EN_SETFOCUS)
                  bFocusOnCompany = TRUE;
               break;

            case ID_OK:
               if (!bFocusOnCompany)
               {
                  SetFocus(GetDlgItem(hDlg, ID_EDIT2));
                  break;
               }

               GetDlgItemText(hDlg, ID_EDIT1, pszUser, MAX_NAME_LENGTH);
               GetDlgItemText(hDlg, ID_EDIT2, pszOrg, MAX_NAME_LENGTH);

               StripSpaces(pszUser);
               StripSpaces(pszOrg);

               if (!lstrlen(pszUser))
               {
                  MessageBox(hDlg, wsLoadSz(IDS_NAME_NULL, NULL, 0), szCaption,
                             MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);
                  SetFocus(GetDlgItem(hDlg, ID_EDIT1));
                  break;
               }

               ShowWindow(hDlg,SW_HIDE);

               iRetVal = fDialogWithlParam(DLG_USR_INF_VERIFY, hDlg,
                                           wsUsrInfVerifyDlg,
                                           MAKELONG(pUserInf,0));
               switch (iRetVal)
               {
                  case ID_OK:
                     EndDialog(hDlg, TRUE);
                     break;

                  case ID_EDIT:
                     ShowWindow(hDlg,SW_SHOWNORMAL);
                     SetFocus(GetDlgItem(hDlg,ID_EDIT1));
                     break;

                  case ID_CANCEL:
                     EndDialog(hDlg, FALSE);
                     break;

                  default:
                     return FALSE;
               }
               break;

            case ID_CANCEL:
               if (QueryExit(hDlg))
                  EndDialog(hDlg, FALSE);
               else
                  PostMessage(hDlg, WM_MYSETFOCUS, 0, 0L);
               break;

            default:
               return FALSE;
         }
         break;

      case WM_MYSETFOCUS:
         if (bFocusOnCompany)
            SetFocus(GetDlgItem(hDlg, ID_EDIT2));
         else
            SetFocus(GetDlgItem(hDlg, ID_EDIT1));
         SendMessage(hDlg, DM_SETDEFID, ID_OK, 0L);
         break;

      case WM_INITDIALOG:
         pUserInf = (PUSERINFO)LOWORD(dwParam);
         pszUser = pUserInf->pszUser;
         pszOrg = pUserInf->pszOrg;

         bFocusOnCompany = FALSE;
         SendDlgItemMessage(hDlg, ID_EDIT1, EM_LIMITTEXT, NAME_LENGTH, 0L);
         SendDlgItemMessage(hDlg, ID_EDIT2, EM_LIMITTEXT, NAME_LENGTH, 0L);
         SetFocus(GetDlgItem(hDlg, ID_EDIT1));
         wsDlgInit(hDlg);
         return FALSE;          // Focus has been set, don't change it.

      default:
         return FALSE;
   }
   return TRUE;
}



/***************************************************************************

wsUserNameDlg
-------------

DESCRIPTION:

   This dialog procedure prompts the user to enter his name.

   The user has the option of exiting setup from this dialog.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               1/30/91     Pasted and modified wsUserInfoDlg

***************************************************************************/
BOOL EXPORT wsUserNameDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   static PUSERINFO pUserInf;
   static char      *pszUser;
   int              iRetVal;

   switch(wMsg)
   {
      case WM_SYSCOMMAND:    // suppress taskman
         if (wParam != SC_TASKLIST)
            return FALSE;
         break;

      case WM_COMMAND:
         switch(wParam)
         {
            case ID_OK:
               GetDlgItemText(hDlg, ID_EDIT1, pszUser, MAX_NAME_LENGTH);
               StripSpaces(pszUser);
               if (!lstrlen(pszUser))
               {
                  MessageBox(hDlg, wsLoadSz(IDS_NAME_NULL, NULL, 0), szCaption,
                             MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);
                  SetFocus(GetDlgItem(hDlg, ID_EDIT1));
                  break;
               }

               ShowWindow(hDlg,SW_HIDE);

               iRetVal = fDialogWithlParam(DLG_USR_NAME_VERIFY, hDlg,
                                           wsUsrNameVerifyDlg,
                                           MAKELONG(pUserInf,0));
               switch (iRetVal)
               {
                  case ID_OK:
                     EndDialog(hDlg, TRUE);
                     break;

                  case ID_EDIT:
                     ShowWindow(hDlg,SW_SHOWNORMAL);
                     SetFocus(GetDlgItem(hDlg, ID_EDIT1));
                     break;

                  case ID_CANCEL:
                     EndDialog(hDlg, FALSE);
                     break;

                  default:
                     return FALSE;
               }
               break;

            case ID_CANCEL:
               if (QueryExit(hDlg))
                  EndDialog(hDlg, FALSE);
               else
                  PostMessage(hDlg, WM_MYSETFOCUS, 0, 0L);
               break;

            default:
               return FALSE;
         }
         break;

      case WM_MYSETFOCUS:
         SetFocus(GetDlgItem(hDlg, ID_EDIT1));
         SendMessage(hDlg, DM_SETDEFID, ID_OK, 0L);
         break;

      case WM_INITDIALOG:
         pUserInf = (PUSERINFO)LOWORD(dwParam);
         pszUser = pUserInf->pszUser;

         SendDlgItemMessage(hDlg,ID_EDIT1,EM_LIMITTEXT,NAME_LENGTH,0L);
         SetFocus(GetDlgItem(hDlg,ID_EDIT1));
         wsDlgInit(hDlg);
         return FALSE;          // Focus has been set, don't change it.

      default:
         return FALSE;
   }
   return TRUE;
}



/***************************************************************************

wsUsrInfVerifyDlg
-------------------

DESCRIPTION:

   This dialog procedure asks the user to verify the user information he has
   just entered.

   The user has the option of accepting the user info as is, going back to
   UsrInfo dialog to change the info, or exiting Setup



HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/31/90    Created

***************************************************************************/
BOOL EXPORT wsUsrInfVerifyDlg(HWND hDlg,WORD wMsg,WORD wParam,DWORD dwParam)
{
   static PUSERINFO pUserInf;

   switch(wMsg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
            case ID_EDIT:
               EndDialog(hDlg, wParam);
               break;

            case ID_CANCEL:
               if (QueryExit(hDlg))
                  EndDialog(hDlg, ID_CANCEL);
               break;

            default:
               return FALSE;
         }
         break;

      case WM_INITDIALOG:
         pUserInf = (PUSERINFO)LOWORD(dwParam);
         
         SetDlgItemText(hDlg, ID_EDIT1, pUserInf->pszUser);
         SetDlgItemText(hDlg, ID_EDIT2, pUserInf->pszOrg);
         wsDlgInit(hDlg);
         break;

      default:
         return FALSE;
   }
   return TRUE;
}



int EXPORT wsUsrNameVerifyDlg(HWND hDlg,WORD wMsg,WORD wParam,DWORD dwParam)
{
   static PUSERINFO pUserInf;

   switch(wMsg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
            case ID_EDIT:
               EndDialog(hDlg, wParam);
               break;

            case ID_CANCEL:
               if (QueryExit(hDlg))
                  EndDialog(hDlg, ID_CANCEL);
               break;

            default:
               return FALSE;
         }
         break;

      case WM_INITDIALOG:
         pUserInf = (PUSERINFO)LOWORD(dwParam);
         
         wsDlgInit(hDlg);
   
         SetDlgItemText(hDlg, ID_EDIT1, pUserInf->pszUser);
         break;

      default:
         return FALSE;
   }
   return TRUE;
}



/***************************************************************************

wsWarnCopyInfringe
------------------

DESCRIPTION:

   This procedure determines the cause of the Copyright Violation and invokes
   the Copyright Warning Dialog.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/31/90    Created

***************************************************************************/
BOOL PRIVATE wsWarnCopyInfringe(unsigned uInfringeType, char *pszUser,
                                char *pszOrg)
{
   char        szStr[MAX_RES * 2];
   USERINFO    UserInf = {NULL, NULL};

   switch (uInfringeType)
   {
      case MISSING_INI_FILE:
         wsLoadSz(IDS_INI_MISSING_BASE, szStr, MAX_RES);
         lstrcat(szStr,wsLoadSz(IDS_PSS_TAIL, NULL, 0));
         break;

      case CORRUPT_INI_FILE:
         wsLoadSz(IDS_INI_CORRUPT_BASE, szStr, MAX_RES);
         lstrcat(szStr,wsLoadSz(IDS_PSS_TAIL, NULL, 0));
         break;

      case PREV_USE_INI_FILE:
         /* Don't change the Warning string as it is "Already used" by
            default. */
         *szStr = '\0';

         /* Pass the User and Company Name to Warning Dialog. */
         UserInf.pszUser = pszUser;
         UserInf.pszOrg = pszOrg;
         break;

      default:
         /* This better not happen. If it does we will return FALSE
            which will cause Setup to exit. */
         return FALSE; 
   }
   return (fDialogWithlParam(DLG_COPY_WARN, hwndWS,
                             wsCopyWarnDlg, MAKELONG(szStr,&UserInf)));
}


/***************************************************************************

wsCopyWarnDlg
-------------

DESCRIPTION:

   This is the Copyright warning dialog procedure.  Once warned the user
   has the option of exiting Setup or continuing.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               1/3/91      Created

***************************************************************************/
BOOL EXPORT wsCopyWarnDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   switch(wMsg)
   {
      case WM_SYSCOMMAND:    // suppress taskman
         if (wParam != SC_TASKLIST)
            return FALSE;
         break;

      case WM_COMMAND:
         switch(wParam)
         {
            case ID_OK:
               EndDialog(hDlg, TRUE);
               break;

            case ID_CANCEL:
               EndDialog(hDlg, FALSE);
               break;

            default:
               return FALSE;
         }
         break;

      case WM_INITDIALOG:
      {
         PUSERINFO pUserInf;
         PSTR      pszWarn;

         pUserInf = (PUSERINFO)HIWORD(dwParam);
         pszWarn = (PSTR)LOWORD(dwParam);

         /* Set warning text, if other than default ( either setup.ini
            missing or corrupted).  Previously used setup.ini is default. */
         if (*pszWarn)
            SetDlgItemText(hDlg, ID_STATUS0, pszWarn);

         /* Set user and company name that are passed in. */
         if (pUserInf->pszUser)
            SetDlgItemText(hDlg, ID_STATUS1, pUserInf->pszUser);
         if (pUserInf->pszOrg)
            SetDlgItemText(hDlg, ID_STATUS2, pUserInf->pszOrg);

         wsDlgInit(hDlg);
         break;
      }

      default:
         return FALSE;
   }
   return TRUE;
}
