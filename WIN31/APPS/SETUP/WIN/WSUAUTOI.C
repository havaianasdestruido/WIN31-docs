/***************************************************************************

MODULE: wsuautoi - Automated install


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/25/91     Created

***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"

void PRIVATE ReadInstallInfo(DWORD *);
BOOL PRIVATE ReadPrinterInfo(DWORD *);
void PRIVATE ReadTerminationInfo(DWORD *);


/***************************************************************************

InitializeAutoInstMode
----------------------

DESCRIPTION:

   This procedure will parse the Automated install file (winmatic.aif).
   After reading the file into memory it will be deleted as it is no longer
   needed.

   This procedure will return FALSE if something really BAD happens, TRUE
   otherwise.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/26/91     Created

   PAK               7/8/91      Removed Winmatic.AIF deletion

***************************************************************************/
BOOL PUBLIC InitializeAutoInstMode(DWORD *pdwAIFlag)
{
   OFSTRUCT ofs;
   PINF     pinfAuto;

   *pdwAIFlag = AIF_AUTO_INSTALL | AIF_ACCESSORIES | AIF_READMES |
               AIF_GAMES | AIF_SCREEN_SAVERS | AIF_BITMAPS;

   gInstallMode = AUTO;

   /* infOpen WinMatic.AIF */
   if (OpenFile(wsLoadSz(IDS_WINMATIC_AIF, NULL, 0), &ofs,
                           OF_EXIST | OF_SHARE_DENY_NONE) == -1)
      return FALSE;

   if ( (!(pinfAuto = infOpen(ofs.szPathName))) || (pinfAuto == (PINF)-1) )
      return FALSE;

   infSetDefault(pinfAuto);

   ReadInstallInfo(pdwAIFlag);

   if (!ReadPrinterInfo(pdwAIFlag))
      return FALSE;

   ReadTerminationInfo(pdwAIFlag);

   infClose(pinfAuto); /* Get rid of the Winmatic.Aif and it's buffer. */

   return TRUE;
}


/***************************************************************************

ReadInstallInfo
---------------

DESCRIPTION:

   This procedure will read the user information (Name & Company), the
   partial install options, as well as the optional procedures (reading
   on-line documents or setting up applications) contained in the various
   sections of the automated install file (Winmatic.aif).  These sections
   are respectively: [userinfo], [partial], & [options].



HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/27/91     Created

***************************************************************************/
void PRIVATE ReadInstallInfo(DWORD *pdwAIFlag)
{
   PINF     pinf;
   unsigned uLen;
   char     szInf[MAX_INF_LINE_LEN];

   /* Read User Info */
   if (pinf = infFindSection(NULL,wsLoadSz(IDS_USERINFO,NULL,0)))
   {
      /* First Get User Name */
      infParseField(pinf,1,szInf,sizeof(szInf));
      uLen = lstrlen(szInf);
      /* infFindSection will return NULL if section is empty, so we
         know that uLen is greater than zero, but let's check anyway
         */
      *pdwAIFlag |= AIF_USER_INFO;
      if (uLen > 0 && uLen <= NAME_LENGTH)
         lstrcpy(gszAIUserName, szInf);
      else if (uLen > NAME_LENGTH)
      {
         DBCS_Truncate(szInf, NAME_LENGTH);
         lstrcpy(gszAIUserName, szInf);
      }
      else /* uLen was zero */
         *pdwAIFlag &= ~AIF_USER_INFO;

      if (*pdwAIFlag & AIF_USER_INFO) /* Was User Name present */
      {
         /* Now get Company Name (if there is one) */
         if (pinf = infNextLine(pinf))
         {
            infParseField(pinf,1,szInf,sizeof(szInf));
            uLen = lstrlen(szInf);
            if (uLen <= NAME_LENGTH)
               lstrcpy(gszAIOrgName, szInf);
            else if (uLen > NAME_LENGTH)
            {
               DBCS_Truncate(szInf, NAME_LENGTH);
               lstrcpy(gszAIOrgName, szInf);
            }
         }
         else
            *gszAIOrgName = '\0';
      }
   }

   /* Read Partial Install Information - DONT install options */
   if (pinf = infFindSection(NULL,wsLoadSz(IDS_PARTIAL,NULL,0)))
   {
      do
      {
         if (!lstrcmpi(pinf, wsLoadSz(IDS_ACCESSORIES,NULL,0)))
            *pdwAIFlag &= ~AIF_ACCESSORIES;
         else if (!lstrcmpi(pinf, wsLoadSz(IDS_READMES,NULL,0)))
            *pdwAIFlag &= ~AIF_READMES;
         else if (!lstrcmpi(pinf, wsLoadSz(IDS_GAMES,NULL,0)))
            *pdwAIFlag &= ~AIF_GAMES;
         else if (!lstrcmpi(pinf, wsLoadSz(IDS_SCREENSAVERS,NULL,0)))
            *pdwAIFlag &= ~AIF_SCREEN_SAVERS;
         else if (!lstrcmpi(pinf, wsLoadSz(IDS_BITMAPS,NULL,0)))
            *pdwAIFlag &= ~AIF_BITMAPS;
      } while (pinf = infNextLine(pinf));
   }

   /* Read Options */
   if (pinf = infFindSection(NULL,wsLoadSz(IDS_OPTIONS,NULL,0)))
   {
      do
      {
         if (!lstrcmpi(pinf, wsLoadSz(IDS_SETUPAPPS,NULL,0)))
            *pdwAIFlag |= AIF_SETUP_APPS;
         else if (!lstrcmpi(pinf, wsLoadSz(IDS_AUTOSETUPAPPS,NULL,0)))
            *pdwAIFlag |= AIF_SETUP_APPS_AUTO;
         else if (!lstrcmpi(pinf, wsLoadSz(IDS_TUTORIAL,NULL,0)))
            *pdwAIFlag |= AIF_EXEC_TUTORIAL;
      } while (pinf = infNextLine(pinf));
   }
}



/***************************************************************************

ReadPrinterInfo
---------------

DESCRIPTION:

   This procedure will read the information contained in the printers
   section of winmatic.aif.  The information is in the following form:

      [printers]
      Printer Description,Port Descritpion
      Printer Description,Port Descritpion
      .
      .
      .

   The information is copied to global memory to be passed to Control Panel
   for automated printer installation.  The format for storing the
   descritpion strings in global memory is as follows:

      Printer1/0Port1/0Printer2/0Port2/0...PrinterN/0PortN/0/0

   Notice that the list is doubly NULL terminated.

   This procedure returns FALSE if the Global Alloc or Lock Fails, TRUE
   otherwise.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/27/91     Created

***************************************************************************/
BOOL PRIVATE ReadPrinterInfo(DWORD *pdwAIFlag)
{
   PINF     pinf, pinfPrinters;
   char     szInfEntry[MAX_INF_LINE_LEN];
   unsigned uNumPrinters, uLen, u;
   LPSTR    lpPrinters, lpTmp1, lpTmp2;
   BOOL     bRetVal = TRUE;

   /* Read Printer Strings - ghInstallPrintersStr */
   if (pinfPrinters = infFindSection(NULL,wsLoadSz(IDS_PRINTERS,NULL,0)))
   {
      *pdwAIFlag |= AIF_PRINTERS;

      /* Determine number of printers user wants to install.
         No more than 20 may be set up.
         */
      for (pinf = pinfPrinters, uNumPrinters = 0;
           pinf && (uNumPrinters < MAX_NUM_PRINTERS);
           pinf = infNextLine(pinf), uNumPrinters++)
         ;

      DPRINTF(("Num Printers = %d\n",uNumPrinters))
      /* Allocate memory for each printer to be installed.
         This is MAX_PRNT_DESC + Port Description String (LPT1 or COM1)
         + 2 Nulls, since Control Panel is expecting All strings to
         be NULL terminated as well as the whole list to be NULL terminated.
         */
      if (ghPrintersToInstall = GlobalAlloc(GMEM_SHARE | GMEM_MOVEABLE,
                                (uNumPrinters *
                                 (MAX_PRNT_DESC+MAX_PORT_DESC+2)) + 1))
      {
         lpPrinters = GlobalLock(ghPrintersToInstall);
         lpTmp1 = lpTmp2 = lpPrinters;
         for (pinf = pinfPrinters, u = 0; pinf && (u < MAX_NUM_PRINTERS);
              pinf = infNextLine(pinf), u++)
         {
            if (infParseField(pinf, PRINTER_FLD, szInfEntry,sizeof(szInfEntry)))
            {
               uLen = lstrlen(szInfEntry);
               if ((uLen > 0) && (uLen <= MAX_PRNT_DESC))
               {
                  DPRINTF((szInfEntry));
                  DPRINTF(("\n"));
                  lstrcpy(lpTmp1, szInfEntry);
                  lpTmp1 += uLen + 1;
                  if (infParseField(pinf, PORT_FLD, szInfEntry,sizeof(szInfEntry)))
                  {
                     uLen = lstrlen(szInfEntry);
                     if ((uLen > 0) && (uLen <= MAX_PORT_DESC))
                     {
                        DPRINTF((szInfEntry));
                        DPRINTF(("\n"));
                        lstrcpy(lpTmp1, szInfEntry);
                        lpTmp1 += uLen + 1;
                        lpTmp2 = lpTmp1; /* point to where next printer
                                             goes */
                     }
                     else
                     {
                        lpTmp1 = lpTmp2; /* reset lpTmp1 */
                        continue;
                     }
                  }
                  else
                  {
                     lpTmp1 = lpTmp2; /* reset lpTmp1 */
                     continue;
                  }
               }
               else
                  continue;
            }
         }
         *lpTmp1 = '\0';

         /* if No printers have been added doubly terminate lpPrinters */
         if (lpTmp1 == lpPrinters)
         {
            GlobalUnlock(ghPrintersToInstall);
            GlobalFree(ghPrintersToInstall);
            ghPrintersToInstall = 0;
         }
         else
            GlobalUnlock(ghPrintersToInstall);

         /* We could maybe realloc to remove bad printer descriptions */
      }
      else
      {
         *pdwAIFlag &= ~AIF_PRINTERS;
         bRetVal = FALSE;
      }
   }
   return bRetVal;
}


/***************************************************************************

ReadTerminationInfo
-------------------

DESCRIPTION:

   This procedure will read the automated install information regarding
   the modification of the config files (autoexec.bat and config.sys) and
   whether or not to bring up the end Dialog. If the user enters an end
   option (in Winmatic.aif) that option will be carried out and the
   end dialog will not be presented. If he doesn't the Dilog will be
   presented.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/27/91     Created

***************************************************************************/
void PRIVATE ReadTerminationInfo(DWORD *pdwAIFlag)
{
   char     szBuf[MAX_INF_LINE_LEN];

   /* Read End Install */
   if (infLookup(AI_END_CONFIG, szBuf,sizeof(szBuf)))
   {
      if (!lstrcmpi(szBuf,wsLoadSz(IDS_SAVE,NULL,0)))
         *pdwAIFlag |= AIF_SAVE_CONFIG;
      else if (!lstrcmpi(szBuf,wsLoadSz(IDS_DONTSAVE,NULL,0)))
         ; /* do nothing - don't set either bit */
      else
         *pdwAIFlag |= AIF_MODIFY_CONFIG;
   }
   else
      *pdwAIFlag |= AIF_MODIFY_CONFIG;

   if (infLookup(AI_END_DIALOG, szBuf,sizeof(szBuf)))
   {
      if (!lstrcmpi(szBuf,wsLoadSz(IDS_RESTART,NULL,0)))
         *pdwAIFlag |= AIF_RESTART;
      else if (!lstrcmpi(szBuf,wsLoadSz(IDS_REBOOT,NULL,0)))
         *pdwAIFlag |= AIF_REBOOT;
      else if (!lstrcmpi(szBuf,wsLoadSz(IDS_EXIT,NULL,0)))
         *pdwAIFlag |= AIF_EXIT_TO_DOS;
   }
}
