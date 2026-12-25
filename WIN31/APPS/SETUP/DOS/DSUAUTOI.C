/***************************************************************************

MODULE: dsuautoi.c - Automated Install

   This module replaces dsubatch which was the Batch Install


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/27/91     Created

***************************************************************************/
#include <string.h>  
#include <dos.h>
#include <fcntl.h>
#include "dsu_hdr.h" // standard header for DOS portion of setup

/***************************************************************************

ValidateAIFile
--------------

DESCRIPTION:

   This procedure will verify the existence of the file specfied on the
   command line.  If the file is not fully qualified it must be in the
   installed windows directory.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/28/91     Created

***************************************************************************/
BOOL ValidateAIFile(PHOS pAI)
{
   int   iFH;
   char  szTmp[MAXPATHLEN + MAX_FILE_SPEC];

   /* Is Winmatic fully qualified ? */
   if ((pAI->szWinmaticAif[1] != ':') || (pAI->szWinmaticAif[2] != '\\'))
   {
      /* Make it fully qualified from szDiskPath */
      strcpy(szTmp, szDiskPath);
      catpath(szTmp, pAI->szWinmaticAif);
      strcpy(pAI->szWinmaticAif, szTmp);
   }

   /* Try and open it */
   if ((iFH = FOPEN(pAI->szWinmaticAif)) != -1)
   {
      FCLOSE(iFH);
      pAI->uFlags |= DAIF_AUTO_INSTALL;
      gInstallMode = AUTO; /* Can't be FULL */
      return TRUE;
   }
   else
      return FALSE;
}



/***************************************************************************

InitializeAI
------------

DESCRIPTION:

   This procedure will parse the specified AI file for the information
   required for the DOS portion of setup.

   Opening the file cannot fail since we have already tried to open it once
   during ValidateAIFile.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/28/91     Created

***************************************************************************/
BOOL InitializeAI(PHOS pAI)
{
   PINF     pinf, pinfPrev, pinfLine;
   char     szInf[MAX_INF_LINE_LEN];
   unsigned uLen;

   *pAI->szDestDir       = '\0';

   *pAI->Machine.szProf  = '\0';
   *pAI->Display.szProf  = '\0';
   *pAI->Mouse.szProf    = '\0';
   *pAI->Network.szProf  = '\0';

   *pAI->szKbdProf       = '\0';
   *pAI->szLangProf      = '\0';
   *pAI->szKbdLProf      = '\0';

   pAI->Machine.bOverride  = FALSE;
   pAI->Display.bOverride  = FALSE;
   pAI->Mouse.bOverride    = FALSE;
   pAI->Network.bOverride  = FALSE;

   pinf = infOpen(pAI->szWinmaticAif);
   if ( !pinf || pinf == (PINF)-1 )
   {
      pAI->uFlags &= ~DAIF_AUTO_INSTALL;
      return FALSE;
   }

   pinfPrev = infSetDefault(pinf);

   if (pinfLine = infFindSection(NULL, WIN_DIR))
   {
      uLen = _fstrlen(pinfLine);
      if ((uLen > 0) && (uLen < sizeof(pAI->szDestDir)))
      {
         _fstrcpy(pAI->szDestDir, pinfLine);
         pAI->uFlags |= DAIF_WINDIR_SPECIFIED;
      }
   }

   if (infLookup(SYS_INFO, szInf, sizeof(szInf) ) && !strcmpi(szInf, YES))
      pAI->uFlags |= DAIF_DISPLAY_SYSINFO;

   if (infLookup(DEV_MACHINE, szInf, sizeof(szInf) ))
   {
      uLen = strlen(szInf);
      if ((uLen > 0) && (uLen <= sizeof(pAI->Machine.szProf)))
      {
         if (*szInf == UPGRADE_OVERRIDE_CHAR)
         {
            strcpy(pAI->Machine.szProf, szInf+1);
            pAI->Machine.bOverride = TRUE;
         }
         else
            strcpy(pAI->Machine.szProf, szInf);
      }
   }

   if (infLookup(DEV_DISPLAY, szInf, sizeof(szInf) ))
   {
      uLen = strlen(szInf);
      if ((uLen > 0) && (uLen <= sizeof(pAI->Display.szProf)))
      {
         if (*szInf == UPGRADE_OVERRIDE_CHAR)
         {
            strcpy(pAI->Display.szProf, szInf+1);
            pAI->Display.bOverride = TRUE;
         }
         else
            strcpy(pAI->Display.szProf, szInf);
      }
   }

   if (infLookup(DEV_MOUSE, szInf, sizeof(szInf) ))
   {
      uLen = strlen(szInf);
      if ((uLen > 0) && (uLen <= sizeof(pAI->Mouse.szProf)))
      {
         if (*szInf == UPGRADE_OVERRIDE_CHAR)
         {
            strcpy(pAI->Mouse.szProf, szInf+1);
            pAI->Mouse.bOverride = TRUE;
         }
         else
            strcpy(pAI->Mouse.szProf, szInf);
      }
   }

   if (infLookup(DEV_NETWORK, szInf, sizeof(szInf) ))
   {
      uLen = strlen(szInf);
      if ((uLen > 0) && (uLen <= sizeof(pAI->Network.szProf)))
      {
         if (*szInf == UPGRADE_OVERRIDE_CHAR)
         {
            strcpy(pAI->Network.szProf, szInf+1);
            pAI->Network.bOverride = TRUE;
         }
         else
            strcpy(pAI->Network.szProf, szInf);
      }
   }

   if (infLookup(DEV_KEYBOARD, szInf, sizeof(szInf) ))
   {
      uLen = strlen(szInf);
      if ((uLen > 0) && (uLen <= sizeof(pAI->szKbdProf)))
         strcpy(pAI->szKbdProf, szInf);
   }

   if (infLookup(DEV_LANGUAGE, szInf, sizeof(szInf) ))
   {
      uLen = strlen(szInf);
      if ((uLen > 0) && (uLen < sizeof(pAI->szLangProf)))
         strcpy(pAI->szLangProf, szInf);
   }

   if (infLookup(DEV_LAYOUT, szInf, sizeof(szInf) ))
   {
      uLen = strlen(szInf);
      if ((uLen > 0) && (uLen < sizeof(pAI->szKbdLProf)))
         strcpy(pAI->szKbdLProf, szInf);
   }

   infClose(pinf);
   infSetDefault(pinfPrev);

   return TRUE;

}



/***************************************************************************

ValidateAI
----------

DESCRIPTION:

   This procedure will validate the information parsed from the AI file
   during InitializeAI.  Any invalid information will be deleted.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/28/91     Created

***************************************************************************/
void ValidateAI(PHOS pAI)
{
   char szJunk[MAX_INF_LINE_LEN];
   char szTemp[MAX_INF_LINE_LEN];
   char szTemp2[MAX_INF_LINE_LEN];
   char * p;

   if (!infGetProfileString(NULL, MACHINE_SECT, pAI->Machine.szProf,
                            szJunk,sizeof(szJunk)))
   {
      *pAI->Machine.szProf = '\0';
      pAI->Machine.bOverride = FALSE;
   }

   if (!infGetProfileString(NULL, GPSZDISPLAY_SECT, pAI->Display.szProf,
                            szJunk,sizeof(szJunk)))
   {
      *pAI->Display.szProf = '\0';
      pAI->Display.bOverride = FALSE;
   }

   if (!infGetProfileString(NULL, MOUSE_SECT, pAI->Mouse.szProf,
                            szJunk,sizeof(szJunk)))
   {
      *pAI->Mouse.szProf = '\0';
      pAI->Mouse.bOverride = FALSE;
   }

   strcpy(szTemp,pAI->Network.szProf);
   for (p = szTemp; *p && *p != '/'; p++)
       ;

   if (*p)
   {
      /* the slash implies a network version number.  Make sure there is
       * a [netname.versions]vernumber= line
       */
      strcpy(szTemp2,p+1);
      strcpy(p,".versions");
      if (!infGetProfileString(NULL,szTemp,szTemp2,szJunk,sizeof(szJunk)))
	  goto BadNetwork;
      *p=0;
   }

   /* make sure the netname is in [networks]
    */
   if (!infGetProfileString(NULL,NETWORK_SECT,szTemp,szJunk,sizeof(szJunk)))
   {
BadNetwork:
      *pAI->Network.szProf = '\0';
      pAI->Network.bOverride = FALSE;
   }

   if (!infGetProfileString(NULL, GPSZKEYTYPE_SECT, pAI->szKbdProf,
                            szJunk,sizeof(szJunk)))
      *pAI->szKbdProf = '\0';

   if (!infGetProfileString(NULL, LANGUAGE_SECT, pAI->szLangProf,
                            szJunk,sizeof(szJunk)))
      *pAI->szLangProf = '\0';

   if (!infGetProfileString(NULL, GPSZKEYBOARD_TABLES_SECT, pAI->szKbdLProf,
                            szJunk,sizeof(szJunk)))
      *pAI->szKbdLProf = '\0';
}


/***************************************************************************

CopyWinmaticAif
---------------

DESCRIPTION:

   This procedure copy the specified AI file into the installed windows
   directory and rename it to winmatic.aif.  This is done because the
   AI filename is not passed to the Windows half of setup.  The windows
   half knows which file to look for if we are doing an automated install.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/29/91     Created

***************************************************************************/
void CopyWinmaticAif(PHOS pAI)
{
   char  szFrom[MAXPATHLEN + MAX_FILE_SPEC];
   char  szTo[MAXPATHLEN + MAX_FILE_SPEC];
   BOOL  bInWinDir = FALSE;

   /* Is the specified AI file already in the installed windows
      directory? If Yes, DELETE
      */
   strcpy(szFrom, szSetupPath);
   catpath(szFrom, FileName(pAI->szWinmaticAif));

   /* Do not copy if specified AI file is already in the installed
      windows directory.
      */
   if (strcmpi(szFrom, pAI->szWinmaticAif))
   {
      if ( FindAnyFile(szFrom) )
      {
         DosSetFileNormal(szFrom); /* help the deletion */
         DosDelete(szFrom);
      }

      /* Copy the specified AI file to the installed windows Directory */
      PrivateDosCopy(pAI->szWinmaticAif, szSetupPath, FALSE);
   }
   else
      /* Do not rename AI file, use copy instead */
      bInWinDir = TRUE;

   /* Is the specified AI file already named "winmatic.aif"? */
   if (strcmpi(WINMATIC_AIF, FileName(pAI->szWinmaticAif)))
   {
      /* No, then if winmatic.aif already exists in the installed
         windows directory, delete it before renaming specified
         AI file to "winmatic.aif"
         */
      strcpy(szTo, szSetupPath);
      catpath(szTo, WINMATIC_AIF);
      if (FindAnyFile(szTo))
      {
         DosSetFileNormal(szTo); /* help the deletion */
         DosDelete(szTo);
      }
      if (!bInWinDir)
         DosRename(szFrom, szTo);
      else
         /* copy, do not rename, if file was originally in windows dir */
         PrivateDosCopy(pAI->szWinmaticAif, szTo, TRUE);
   }
}
