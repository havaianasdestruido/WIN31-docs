/***************************************************************************

MODULE: wsuPIF.c

   This file contains procedures that create Program Information Files
   (PIFs) for DOS apps using information contained in the APPS.INF file.

   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/2/90     Created

   PAK               8/18/91     Major Clean-up, rewrite, and bug fixes.

***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "pro.h"
#include "frogman.h"
#include "wsuapps.h"

/* PRIVATE Definitions */
BOOL PRIVATE DeterminePIFName(HWND, PAPP, PSTR);
BOOL PRIVATE CreatePIF(PAPP, PSTR);
void PRIVATE ProcessStdModeInfo(PSTR, FPPIFNEWSTRUCT, FPPIF286EXT30);
void PRIVATE ProcessEnhaModeInfo(PSTR, FPPIF386EXT);
void PRIVATE ProcessCheckBoxSwitches(PINF, FPPIFNEWSTRUCT, FPPIF286EXT30);
int  PRIVATE GetExtOption(PINF);
void PRIVATE ExtractStrFromPIF(PSTR, int);

/* Globals (App Modules) */
HANDLE    hAllPIF = 0;
void far *fpAllPIF = NULL;
static char *pszDOTPIF = ".PIF";
static char *pszBASEPIFS = "base_pifs";

/* Globals (This Module) */
static BOOL bNoTrpHRGrfx = TRUE;

/* statics which are global to this module. */
static FPPIFNEWSTRUCT   fpDfltPIF = NULL;
static FPPIFNEWSTRUCT   fpCurrPIF = NULL;
static FPPIFEXTHEADER   fpStdExtHdr = NULL;
static FPPIF286EXT30    fpDfltStd = NULL;
static FPPIF286EXT30    fpCurrStd = NULL;
static FPPIFEXTHEADER   fpEnhaExtHdr = NULL;
static FPPIF386EXT      fpDfltEnha = NULL;
static FPPIF386EXT      fpCurrEnha = NULL;

/* Make New Long Pointer MACRO */
#define MKNLP(lp,w) MAKELONG((WORD)(DWORD)lp + w, HIWORD(lp));

/***************************************************************************

wsDuplicatePIFDlg
-----------------

DESCRIPTION:

   This dialog procedure will display a message stating that there is
   already a PIF of the name that setup is trying to create.  The user
   has the option to create a new PIF overwrite the old PIF, or do nothing
   at all (i.e. do not add item).

HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/31/91     Created

***************************************************************************/
BOOL EXPORT wsDuplicatePIFDlg(HWND hDlg, WORD wMsg, WORD wParam,
                              DWORD dwParam)
{
   switch (wMsg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_CREATE_PIF:
            case ID_REPLACE_PIF:
            case ID_CANCEL:
               EndDialog(hDlg, wParam);
               break;

            default:
               return FALSE;
         }
         break;

      case WM_INITDIALOG:
      {
         char  szStr[400];
         char  szBuf[400];
         PSTR  pszName;
         PSTR  pszPIF;

         pszName = (PSTR)LOWORD(dwParam);
         pszPIF = (PSTR)HIWORD(dwParam);

         wsDlgInit(hDlg);

         GetDlgItemText(hDlg, ID_STATUS0, szStr, sizeof(szStr));
         wsprintf(szBuf, szStr,(LPSTR)pszName,(LPSTR)pszPIF,(LPSTR)pszName);
         SetDlgItemText(hDlg, ID_STATUS0, szBuf);

         GetDlgItemText(hDlg, ID_STATUS1, szStr, sizeof(szStr));
         wsprintf(szBuf, szStr,(LPSTR)pszName,(LPSTR)pszName,(LPSTR)pszName);
         SetDlgItemText(hDlg, ID_STATUS1, szBuf);

         GetDlgItemText(hDlg, ID_STATUS2, szStr, sizeof(szStr));
         wsprintf(szBuf, szStr,(LPSTR)pszPIF,(LPSTR)pszName,(LPSTR)pszPIF);
         SetDlgItemText(hDlg, ID_STATUS2, szBuf);
         break;
      }

      default:
         return FALSE;
   }
   return TRUE;
}
/***************************************************************************

AddDosAppItem
-------------

DESCRIPTION:

   This Procedure parses a line of the [pif] section of setup.inf to
   extract information to be used in creating an item for a given DOS
   app.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/2/90     Created

   PAK               3/22/91     GenerateProgmanPath is no longer called
                                 since the PIFs all go in the same directory
                                 and will always be found.

***************************************************************************/
int PUBLIC AddDosAppItem(HWND hwnd, PAPP papp, BOOL bAddItem)
{
   char     szBuf[MAX_INF_LINE_LEN];
   char     szPIFPath[MAXPATHLEN + MAX_FILE_SPEC];
   char     szIconFile[FILEMAX];
   int      icon_num = 0; /* default icon */

   lstrcpy(szPIFPath, szSetupPath);

   /* Build the PIF fully qualified path name. */
   infParseField(papp->pinf, PF_PIFFILE, szBuf,sizeof(szBuf)); /* get the base name   */
   catpath(szPIFPath, szBuf);                    /* PIF's go in Win Dir */
   lstrcat(szPIFPath, pszDOTPIF);

   /* Build the PIF file from the inf line. */
   if (DeterminePIFName(hwnd, papp, szPIFPath) && CreatePIF(papp, szPIFPath))
   {
      DPRINTF(("PIF Created:%s\n", szPIFPath));

      if (bAddItem)
      {
         /*  write app to currently active Progman group */

         /* Get optional Icon File */
         if ( (!infParseField(papp->pinf, PF_ICONFILE, szIconFile,sizeof(szIconFile))) ||
                                                   (szIconFile[0] == 0))
            lstrcpy(szIconFile, DFLT_ICON_FILE);

         /* Get optional icon index field */
         if (infParseField(papp->pinf, PF_ICONNUM, szBuf,sizeof(szBuf)) && (*szBuf != 0))
            icon_num = atoi(szBuf);

         return (fmAddItem(papp->szName, FileName(szPIFPath), szIconFile,
                           icon_num + 666));
      }
   }
   return ADD_ITEM_DONTCARE;
}


/***************************************************************************

RetryAddDosAppItem
------------------

DESCRIPTION:

   This procedure will be called if AddDosAppItem fails.  This should only
   happen if a group is full.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/31/91     Created

***************************************************************************/
int PUBLIC RetryAddDosAppItem(PAPP papp)
{
   char     szBuf[MAX_INF_LINE_LEN];
   char     szIconFile[FILEMAX];
   int      icon_num = 0; /* default icon */


   if ( (!infParseField(papp->pinf, PF_ICONFILE, szIconFile,sizeof(szIconFile))) ||
                                                (szIconFile[0] == 0))
      lstrcpy(szIconFile, DFLT_ICON_FILE);

   // look at optional icon index field
   if (infParseField(papp->pinf, PF_ICONNUM, szBuf,sizeof(szBuf)) && (*szBuf != 0))
      icon_num = atoi(szBuf);

   return (fmAddItem(papp->szName, papp->szPIF, szIconFile, icon_num + 666));
}


/***************************************************************************

DeterminePIFName
----------------

DESCRIPTION:

   This procedure will determine (possibly with user interaction) a name
   for the PIF which is to be created.  If the proposed PIF name already
   exists and the user does not wish to replace it, an alternative name
   will be sought.  The alternative name is obtained by adding 2 digits
   to the end of the file name (if possible) and assertaining whether the
   new PIF exists.  If the filename is already seven or eight characters
   in length the last two characters are replaced with digits.

   E.G. filename.PIF becomes filena00.PIF
        file.PIF     becomes file00.PIF

   The last two digits of the filename are incremented to 99 until a
   non-existant file is found.

   The user will be asked to replace the PIF if we determine that the PIF
   we are about to create is for the same EXE name and contains the same
   description string in the prexisting PIF.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/31/91     Created

***************************************************************************/
BOOL PRIVATE DeterminePIFName(HWND hwnd, PAPP papp, PSTR pszPIFPath)
{
   char     szStr[MAX_RES];
   char     szBuf[MAX_RES + (2*MAX_FILE_SPEC) + (2*PIFNAMESIZE)];
   int      i = 0, iResult = ID_CREATE_PIF, iLen;
   int      iFH = -1;
   char     sub_char1 = '0';
   char     sub_char2 = '0';
   char     szName[PIFNAMESIZE+1];
   char     szOrgPIF[MAX_FILE_SPEC];
   char     szExe[PIFSTARTLOCSIZE+1];
   BOOL     bConcat, bInitialConcat = TRUE;
   BOOL     bCouldntDelete = FALSE, bCouldntRead = FALSE;


   lstrcpy(szOrgPIF, FileName(pszPIFPath));

   SetErrorMode(TRUE);

   /* Is this a principal APP (from the [pif] section)
      and does Proposed PIF already exist?
      If No Create new PIF. */
   if (!papp->bDupDlg || !FindAnyFile(pszPIFPath))
      goto CREATE_PIF;

   /* The Proposed PIF already exists
      Can we extract the Description and Exe Name?
      If NO, create new PIF since if we cant read it we probably won't
      be able to replace it.
      */
   if (((iFH = _lopen(pszPIFPath, OF_READ | OF_SHARE_DENY_NONE)) == -1) ||
       (_llseek(iFH, 2, 0) != 2) ||
       (_lread(iFH, szName, PIFNAMESIZE) != PIFNAMESIZE) ||
       (_llseek(iFH, 4, 1) != PIFNAMESIZE + 6) ||
       (_lread(iFH, szExe, PIFSTARTLOCSIZE) != PIFSTARTLOCSIZE))
      bCouldntRead = TRUE;

   /* Close Preexisting PIF as we no longer require info from it. */
   if (iFH != -1)
      _lclose(iFH);

   SetErrorMode(FALSE);

   if (bCouldntRead)
      goto CREATE_PIF;

   /* Remove trailing spaces from description from PIF */
   ExtractStrFromPIF(szName, PIFNAMESIZE);

   /* Are EXE name and description identical (case insensitive) */
   if (!lstrcmpi(FileName(papp->szExe), FileName(szExe)) &&
       !lstrcmpi(szName, papp->szName))
   {
      /* YES */
      iResult = fDialogWithlParam(DLG_DUPLICATE_PIFS, hwnd, wsDuplicatePIFDlg,
                                  MAKELONG(papp->szName, FileName(pszPIFPath)));

      /* Since we have displayed the duplicate PIF dialog return Focus
         to Progress dialog */
      ProToTop();

      if (iResult == ID_CANCEL)
         return FALSE;
   }

   if (iResult == ID_REPLACE_PIF)
   {
      SetErrorMode(TRUE);
      /* Both these functions return non-zero error condition */
      if (DosSetFileNormal(pszPIFPath) || DosDelete(pszPIFPath))
         /* If we couldn't delete the PIF set a Flag here so that
            we can put up a message box later (after we have determined
            name for new PIF) stating that we were unable to delete,
            and will be creating a new PIF.
            */
         bCouldntDelete = TRUE;
      SetErrorMode(FALSE);
   }

CREATE_PIF:

   /* see if PIF specified in pszPIFPath already exists.  If it does 
      we change the name, looking for a name that doesn't exist.
      */
   if (lstrlen(FileName(pszPIFPath)) < 11)
      bConcat = TRUE;
   else
      bConcat = FALSE;

   iLen = lstrlen(pszPIFPath);

   while (FindAnyFile(pszPIFPath))
   {
      if (i == 100)
         return FALSE;

      if (bConcat)
      {
         if (bInitialConcat)
         {
            bInitialConcat = FALSE;
            pszPIFPath[iLen-2] = '.';
            pszPIFPath[iLen-1] = 'P';
            pszPIFPath[iLen]   = 'I';
            pszPIFPath[iLen+1] = 'F';
            pszPIFPath[iLen+2] = '\0';
         }
         pszPIFPath[iLen-4] = sub_char1;
         pszPIFPath[iLen-3] = sub_char2;
      }
      else
      {
         pszPIFPath[iLen-6] = sub_char1;
         pszPIFPath[iLen-5] = sub_char2;
      }

      if (sub_char2 == '9')
      {
         sub_char1++;
         sub_char2 = '0';
      }
      else
         sub_char2++;
      i++;
   }
   /* If we exit while loop then we have found a distinct PIF to use */

   if (bCouldntDelete || bCouldntRead)
   {
      if (bCouldntDelete)
         wsLoadSz(IDS_COULDNOT_DELETE_PIF, szStr, MAX_RES);
      else
         wsLoadSz(IDS_COULDNOT_READ_PIF, szStr, MAX_RES);

      wsprintf(szBuf, szStr, (LPSTR)szOrgPIF, (LPSTR)papp->szName,
               (LPSTR)papp->szName, (LPSTR)FileName(pszPIFPath));

      MessageBox(NULL, szBuf, szCaption, MB_OK | MB_ICONEXCLAMATION);
   }

   /* We need to store the name of the PIF file we will be creating in
      case the AddDosAppItem call fails.  We do not want to have to
      determine the name of the PIF twice. Also the PIF will be created
      upon return from this call. */
   lstrcpy(papp->szPIF, FileName(pszPIFPath));

   return TRUE;
}


/***************************************************************************

CreatePIF
---------

DESCRIPTION:

   This code creates the PIF file.

   For the 286 product only the 286 PIF extensions are added.
   For the 386 product both 286 and the 386 extension are added.

   The PIF file looks like this

        PIFNEWSTRUCT    +---------------+
                        |               |
                        |               |
                        |               |
                        | PIFEXTHEADER  |
                        +---------------+
        PIFEXTHEADER    +---------------+
                        | for Standard  |
                        |               |
                        +---------------+
        PIF286EXT30     +---------------+
                        |               |
                        |               |
                        +---------------+
        PIFEXTHEADER    +---------------+ this only present for 386 product
                        | for Enhanced  |                |
                        |               |                v
                        +---------------+
        PIF386EXT       +---------------+
                        |               |
                        |               |
                        +---------------+

HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/2/90     Created

***************************************************************************/
BOOL PRIVATE CreatePIF(PAPP papp, PSTR pszPIFPath)
{
   char  szSect[MAX_SECT_NAME_LEN];
   char  szBuf[MAXFILESPECLEN];
   char  szBuf2[MAX_RES];
   int   fh;
   
   DPRINTF(("Writing PIF: %s\n", pszPIFPath))
   OemToAnsi(pszPIFPath, szBuf);
   LoadString(hInstWS, IDS_WRITEPIF, szBuf2, sizeof(szBuf2));
   ProPrintf(ID_STATUS4, szBuf2, (LPSTR)szBuf);

   /* Create PIF, at this point it does not exist */
   fh = _lcreat(pszPIFPath, 0);
   if (fh == -1)
      return FALSE;

   /* Copy Default PIF to current PIF */
   BlockCopy((LPSTR)fpDfltPIF, (LPSTR)fpCurrPIF, sizeof(PIFNEWSTRUCT));
   BlockCopy((LPSTR)fpDfltStd, (LPSTR)fpCurrStd, sizeof(PIF286EXT30));
   if (bIs386)
      BlockCopy((LPSTR)fpDfltEnha, (LPSTR)fpCurrEnha, sizeof(PIF386EXT));

   /* Write information common to both standard and enhanced mode PIFs
      to Current PIF*/

   lstrcpy(fpCurrPIF->startfile, papp->szExe);
   lstrcpy(fpCurrPIF->name, papp->szName);
   infParseField(papp->pinf, PF_DEFPATH, fpCurrPIF->defpath, PIFDEFPATHSIZE);

   if ( fpCurrPIF->defpath[0] == 0 )
   {
      lstrcpy(szBuf, papp->szExe);
      StripPathName(szBuf);
      lstrcpy(fpCurrPIF->defpath, szBuf);
   }

   infParseField(papp->pinf, PF_CLOSE_ON_EXIT, szBuf,sizeof(szBuf));
   if (!lstrcmpi(szBuf, CLOSE_ON_EXIT))
      fpCurrPIF->MSflags |= EXITMASK;

   /* Write information particular to standard mode PIFs to Current PIF */
   if (infParseField(papp->pinf, PF_286SECT, szSect,sizeof(szSect)) || (*szSect != 0))
      ProcessStdModeInfo(szSect, fpCurrPIF, fpCurrStd);

   /* write PIF struct, and 286 extension header and extension. */
   _lwrite(fh, (LPSTR)fpCurrPIF, sizeof(PIFNEWSTRUCT));
   _lwrite(fh, (LPSTR)fpStdExtHdr, sizeof(PIFEXTHEADER));
   _lwrite(fh, (LPSTR)fpCurrStd, sizeof(PIF286EXT30));

   /* Write information particular to enhanced mode PIFs to Current PIF */
   if (bIs386)
   {
      if (infParseField(papp->pinf, PF_386SECT, szSect,sizeof(szSect)) || (*szSect != 0))
         ProcessEnhaModeInfo(szSect, fpCurrEnha);
      
      _lwrite(fh, (LPSTR)fpEnhaExtHdr, sizeof(PIFEXTHEADER));
      _lwrite(fh, (LPSTR)fpCurrEnha, sizeof(PIF386EXT));
   }
   _lclose(fh);
   return TRUE;
}

/***************************************************************************

ProcessStdModeInfo
------------------

DESCRIPTION:

   This procedure will set the Standard Mode PIF settings according to the
   information given in APPS.INF.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/2/90     Created

***************************************************************************/
void PRIVATE ProcessStdModeInfo (PSTR pszSect, FPPIFNEWSTRUCT fpPNS,
                                 FPPIF286EXT30 fpPStd)
{
   char  szStr[MAX_INF_SWITCH_LEN];
   PINF  pinfStd;
   int   iOption;

   pinfStd = infFindSection(NULL, pszSect);

   while (pinfStd)
   {
      iOption = GetExtOption(pinfStd);

      switch (iOption)
      {
         case PARAMS:
            infParseField(pinfStd, 1, fpPNS->params, PIFPARAMSSIZE);
            break;

         case MINCONVMEM:
            infParseField(pinfStd, 1, szStr,sizeof(szStr));
            if (!lstrcmp(szStr, "-1"))
               fpPNS->minmem = 0xFFFF;
            else
               fpPNS->minmem = atoi(szStr);
            break;

         case VIDEOMODE:
            infParseField(pinfStd, 1, szStr,sizeof(szStr));
            if (!lstrcmpi(szStr, TEXT))
            {
               fpPNS->MSflags &= TEXTMASK;
               fpPNS->sysmem = 7;
            }
            else if (!lstrcmpi(szStr, GRAF_MULTXT))
            {
               fpPNS->MSflags |= GRAPHMASK;
               fpPNS->sysmem = 23;
            }
            break;

         case XMSMEM:
            infParseField(pinfStd, 1, szStr,sizeof(szStr));
            fpPStd->PfMinXmsK = atoi(szStr);
            
            infParseField(pinfStd, 2, szStr,sizeof(szStr));
            if (!lstrcmp(szStr, "-1"))
               fpPStd->PfMaxXmsK = 0xFFFF;
            else
               fpPStd->PfMaxXmsK = atoi(szStr);

            break;

         case CHECKBOXES:
            ProcessCheckBoxSwitches(pinfStd, fpPNS, fpPStd);
            break;

      }
      pinfStd = infNextLine(pinfStd);
   }
}

/***************************************************************************

ProcessCheckBoxSwitches
-----------------------

DESCRIPTION:

   This procedure will process the "checkboxes = ..." line from the given 
   standard PIF section of APPS.INF.  The various fields of the line will
   affect the pif and pif286 structures.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/2/90     Created

***************************************************************************/
void PRIVATE ProcessCheckBoxSwitches(PINF pinfStd, FPPIFNEWSTRUCT fpPNS,
                                     FPPIF286EXT30 fpPStd)
{
   int            i;
   char           szStr[MAX_INF_SWITCH_LEN];

   /* If this gets called we are not using defaults for "checkboxes"
      so reset all bits that "checkboxes =" can set.
      */
   fpPNS->MSflags &= ~(PSMASK | SGMASK | COM1MASK | COM2MASK);
   fpPNS->behavior &= ~KEYMASK;
   fpPStd->PfW286Flags &= ~(fALTTABdis286 | fALTESCdis286 | fALTPRTSCdis286 |
                           fPRTSCdis286 | fCTRLESCdis286 | fNoSaveVid286 |
                           fCOM3_286 | fCOM4_286);

   for (i = 1; infParseField(pinfStd, i, szStr,sizeof(szStr)) && *szStr; i++)
   {
      if      (!lstrcmpi(szStr, COM1))
         fpPNS->MSflags |= COM1MASK;

      else if (!lstrcmpi(szStr, COM2))
         fpPNS->MSflags |= COM2MASK;

      else if (!lstrcmpi(szStr, COM3))
         fpPStd->PfW286Flags |= fCOM3_286;

      else if (!lstrcmpi(szStr, COM4))
         fpPStd->PfW286Flags |= fCOM4_286;

      else if (!lstrcmpi(szStr, NO_SCRN_EXCHANGE))
         fpPNS->MSflags |= SGMASK;

      else if (!lstrcmpi(szStr, KEYB))
         fpPNS->behavior |= KEYMASK;

      else if (!lstrcmpi(szStr, PREVENT_PROG_SW))
         fpPNS->MSflags |= PSMASK;

      else if (!lstrcmpi(szStr, ALT_TAB))
         fpPStd->PfW286Flags |= fALTTABdis286;

      else if (!lstrcmpi(szStr, ALT_ESC))
         fpPStd->PfW286Flags |= fALTESCdis286;

      else if (!lstrcmpi(szStr, CTRL_ESC))
         fpPStd->PfW286Flags |= fCTRLESCdis286;

      else if (!lstrcmpi(szStr, PRSCRN))
         fpPStd->PfW286Flags |= fPRTSCdis286;

      else if (!lstrcmpi(szStr, ALT_PRSCRN))
         fpPStd->PfW286Flags |= fALTPRTSCdis286;

      else if (!lstrcmpi(szStr, NO_SAVE_SCREEN))
         fpPStd->PfW286Flags |= fNoSaveVid286;
   }
}

/***************************************************************************

ProcessEnhaModeInfo
-------------------

DESCRIPTION:

   This procedure will set the Standard Mode PIF settings according to the
   information given in APPS.INF.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/2/90     Created

***************************************************************************/
void PRIVATE ProcessEnhaModeInfo (PSTR pszSect, FPPIF386EXT fpPEnha)
{
   PINF           pinfEnha;
   char           szStr[MAX_INF_SWITCH_LEN];
   int            i, iOption;

   pinfEnha = infFindSection(NULL, pszSect);

   while (pinfEnha)
   {
      iOption = GetExtOption(pinfEnha);

      switch (iOption)
      {
         case PARAMS:
            infParseField(pinfEnha, 1, fpPEnha->params, PIFPARAMSSIZE);
            break;

         case CONVMEM:
            infParseField(pinfEnha, 1, szStr,sizeof(szStr));
            if (!lstrcmp(szStr, "-1"))
               fpPEnha->minmem = 0xFFFF;
            else
               fpPEnha->minmem = atoi(szStr);

            infParseField(pinfEnha, 2, szStr,sizeof(szStr));
            if (!lstrcmp(szStr, "-1"))
               fpPEnha->maxmem = 0xFFFF;
            else
               fpPEnha->maxmem = atoi(szStr);

            break;

         case DISPLAY_USAGE:
            infParseField(pinfEnha, 1, szStr,sizeof(szStr));
            if (!lstrcmpi(szStr, FULL_SCREEN))
               fpPEnha->PfW386Flags |= fFullScreen;
            else if (!lstrcmpi(szStr, WINDOWED))
               fpPEnha->PfW386Flags &= ~fFullScreen;
            break;

         case EXEC_FLAGS:
            /* Reset bits that this case addresses. */
            fpPEnha->PfW386Flags &= ~(fBackground | fExclusive);

            for (i = 1; infParseField(pinfEnha, i, szStr,sizeof(szStr)) && *szStr; i++)
            {
               if (!lstrcmpi(szStr, BACKGROUND))
                  fpPEnha->PfW386Flags |= fBackground;

               else if (!lstrcmpi(szStr, EXCLUSIVE))
                  fpPEnha->PfW386Flags |= fExclusive;
            }
            break;

         case MULTASK_OPT:
            infParseField(pinfEnha, 1, szStr,sizeof(szStr));
            fpPEnha->PfBPriority = atoi(szStr);

            infParseField(pinfEnha, 2, szStr,sizeof(szStr));
            fpPEnha->PfFPriority = atoi(szStr);

            break;

         case EMSMEM:
            infParseField(pinfEnha, 1, szStr,sizeof(szStr));
            fpPEnha->PfMinEMMK = atoi(szStr);
            
            infParseField(pinfEnha, 2, szStr,sizeof(szStr));
            if (!lstrcmp(szStr, "-1"))
               fpPEnha->PfMaxEMMK = 0xFFFF;
            else
               fpPEnha->PfMaxEMMK = atoi(szStr);

            break;

         case XMSMEM:
            infParseField(pinfEnha, 1, szStr,sizeof(szStr));
            fpPEnha->PfMinXmsK = atoi(szStr);
            
            infParseField(pinfEnha, 2, szStr,sizeof(szStr));
            if (!lstrcmp(szStr, "-1"))
               fpPEnha->PfMaxXmsK = 0xFFFF;
            else
               fpPEnha->PfMaxXmsK = atoi(szStr);

            break;

         case PROC_MEM_FLAGS:
            /* Reset bits that this case addresses. */
            fpPEnha->PfW386Flags |= fNoHMA;
            fpPEnha->PfW386Flags &= ~(fPollingDetect | fEMSLocked |
                                      fXMSLocked | fVMLocked);

            for (i = 1; infParseField(pinfEnha, i, szStr,sizeof(szStr)) && *szStr; i++)
            {
               if (!lstrcmpi(szStr, DETECT_IDLE_TIME))
                  fpPEnha->PfW386Flags |= fPollingDetect;

               else if (!lstrcmpi(szStr, EMS_LOCKED))
                  fpPEnha->PfW386Flags |= fEMSLocked;

               else if (!lstrcmpi(szStr, XMS_LOCKED))
                  fpPEnha->PfW386Flags |= fXMSLocked;

               else if (!lstrcmpi(szStr, USE_HIMEM_AREA))
                  fpPEnha->PfW386Flags &= ~fNoHMA;

               else if (!lstrcmpi(szStr, LOCK_APP_MEM))
                  fpPEnha->PfW386Flags |= fVMLocked;
            }
            break;

         case DISP_OPT_VIDEO:
            infParseField(pinfEnha, 1, szStr,sizeof(szStr));
            if (!lstrcmpi(szStr, TEXT))
            {
               fpPEnha->PfW386Flags2 |= fVidTextMd;
               fpPEnha->PfW386Flags2 &= ~(fVidLowRsGrfxMd | fVidHghRsGrfxMd);
            }
            else if (!lstrcmpi(szStr, LO_RES_GRAPH))
            {
               fpPEnha->PfW386Flags2 |= fVidLowRsGrfxMd;
               fpPEnha->PfW386Flags2 &= ~(fVidTextMd | fVidHghRsGrfxMd);
            }
            else if (!lstrcmpi(szStr, HI_RES_GRAPH))
            {
               fpPEnha->PfW386Flags2 |= fVidHghRsGrfxMd;
               fpPEnha->PfW386Flags2 &= ~(fVidLowRsGrfxMd | fVidTextMd);
            }
            break;

         case DISP_OPT_PORTS:
            /* Reset bits that this case addresses. */
            fpPEnha->PfW386Flags2 |= fVidNoTrpTxt | fVidNoTrpLRGrfx |
                                     fVidNoTrpHRGrfx;

            for (i = 1; infParseField(pinfEnha, i, szStr,sizeof(szStr)) && *szStr; i++)
            {
               if (!lstrcmpi(szStr, TEXT))
                  fpPEnha->PfW386Flags2 &= ~fVidNoTrpTxt;

               else if (!lstrcmpi(szStr, LO_RES_GRAPH))
                  fpPEnha->PfW386Flags2 &= ~fVidNoTrpLRGrfx;

               else if (!lstrcmpi(szStr, HI_RES_GRAPH))
                  fpPEnha->PfW386Flags2 &= ~fVidNoTrpHRGrfx;
            }
            break;

         case DISP_OPT_FLAGS:
            /* Reset bits that this case addresses. */
            fpPEnha->PfW386Flags2 &= ~(fVidTxtEmulate | fVidRetainAllo);

            for (i = 1; infParseField(pinfEnha, i, szStr,sizeof(szStr)) && *szStr; i++)
            {
               if (!lstrcmpi(szStr, EMULATE_TEXT_MODE))
                  fpPEnha->PfW386Flags2 |= fVidTxtEmulate;

               else if (!lstrcmpi(szStr, RETAIN_VIDEO_MEM))
                  fpPEnha->PfW386Flags2 |= fVidRetainAllo;
            }
            break;

         case OTHER_OPTIONS:
            /* Reset bits that this case addresses. */
            fpPEnha->PfW386Flags &= ~(fINT16Paste | fEnableClose |
                                      fALTTABdis | fALTESCdis |
                                      fCTRLESCdis | fPRTSCdis |
                                      fALTPRTSCdis | fALTSPACEdis |
                                      fALTENTERdis);

            for (i = 1; infParseField(pinfEnha, i, szStr,sizeof(szStr)) && *szStr; i++)
            {
               if (!lstrcmpi(szStr, ALLOW_FAST_PASTE))
                  fpPEnha->PfW386Flags |= fINT16Paste;

               else if (!lstrcmpi(szStr, ALLOW_CLOSE_ACTIVE))
                  fpPEnha->PfW386Flags |= fEnableClose;

               else if (!lstrcmpi(szStr, ALT_TAB))
                  fpPEnha->PfW386Flags |= fALTTABdis;

               else if (!lstrcmpi(szStr, ALT_ESC))
                  fpPEnha->PfW386Flags |= fALTESCdis;

               else if (!lstrcmpi(szStr, CTRL_ESC))
                  fpPEnha->PfW386Flags |= fCTRLESCdis;

               else if (!lstrcmpi(szStr, PRSCRN))
                  fpPEnha->PfW386Flags |= fPRTSCdis;

               else if (!lstrcmpi(szStr, ALT_PRSCRN))
                  fpPEnha->PfW386Flags |= fALTPRTSCdis;

               else if (!lstrcmpi(szStr, ALT_SPACE))
                  fpPEnha->PfW386Flags |= fALTSPACEdis;

               else if (!lstrcmpi(szStr, ALT_ENTER))
                  fpPEnha->PfW386Flags |= fALTENTERdis;
            }
            break;
      }
      pinfEnha = infNextLine(pinfEnha);
   }

   if (bNoTrpHRGrfx)
      fpPEnha->PfW386Flags2 |= fVidNoTrpHRGrfx;
}


/***************************************************************************

GetExtOption
------------

DESCRIPTION:

   This procedure will return an ID which defines the string switch
   from the APPS.INF line which was passed in.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/2/90     Created

***************************************************************************/
int PRIVATE GetExtOption(PINF pinf)
{
   char  szProf[MAX_PROF_LINE_LEN];

   infParseField(pinf, 0, szProf,sizeof(szProf));
   
   if (!lstrcmpi(szProf, "params"))
      return PARAMS;
   else if (!lstrcmpi(szProf, "minconvmem"))
      return MINCONVMEM;
   else if (!lstrcmpi(szProf, "videomode"))
      return VIDEOMODE;
   else if (!lstrcmpi(szProf, "xmsmem"))
      return XMSMEM;
   else if (!lstrcmpi(szProf, "checkboxes"))
      return CHECKBOXES;
   else if (!lstrcmpi(szProf, "emsmem"))
      return EMSMEM;
   else if (!lstrcmpi(szProf, "convmem"))
      return CONVMEM;
   else if (!lstrcmpi(szProf, "dispusage"))
      return DISPLAY_USAGE;
   else if (!lstrcmpi(szProf, "execflags"))
      return EXEC_FLAGS;
   else if (!lstrcmpi(szProf, "multaskopt"))
      return MULTASK_OPT;
   else if (!lstrcmpi(szProf, "procmemflags"))
      return PROC_MEM_FLAGS;
   else if (!lstrcmpi(szProf, "dispoptvideo"))
      return DISP_OPT_VIDEO;
   else if (!lstrcmpi(szProf, "dispoptports"))
      return DISP_OPT_PORTS;
   else if (!lstrcmpi(szProf, "dispflags"))
      return DISP_OPT_FLAGS;
   else if (!lstrcmpi(szProf, "otheroptions"))
      return OTHER_OPTIONS;
   else
      return UNKNOWN_OPTION;
}



/***************************************************************************

InitializePIFstructs
--------------------

DESCRIPTION:

   This procedure will allocate and initialize all PIF structures required
   to set up DOS applications.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               8/18/91     Created

***************************************************************************/
BOOL PUBLIC InitializePIFstructs(void)
{
   HDC   hdc;


   /* Allcate a BIG block to contain all necessary PIF structures. This
      block will be freed during ExitProcessing */
   if (bIs386)
      hAllPIF = GlobalAlloc(GPTR, 2*sizeof(PIFNEWSTRUCT) +
                                  2*sizeof(PIF286EXT30)  +
                                  2*sizeof(PIFEXTHEADER) +
                                  2*sizeof(PIF386EXT));
   else
      hAllPIF = GlobalAlloc(GPTR, 2*sizeof(PIFNEWSTRUCT) +
                                  2*sizeof(PIF286EXT30)  +
                                  sizeof(PIFEXTHEADER));

   /* If GlobalAlloc failed return FALSE, this will exit wsInstallApps. */
   if (!hAllPIF)
      return FALSE;

   fpAllPIF = GlobalLock(hAllPIF);

   /* Initialize pointers to PIF structures from globally alloced block. */
   fpDfltPIF   = (FPPIFNEWSTRUCT)(fpAllPIF);
   fpCurrPIF   = (FPPIFNEWSTRUCT)MKNLP(fpDfltPIF, sizeof(PIFNEWSTRUCT));
   fpStdExtHdr = (FPPIFEXTHEADER)MKNLP(fpCurrPIF, sizeof(PIFNEWSTRUCT));
   fpDfltStd   = (FPPIF286EXT30)MKNLP(fpStdExtHdr, sizeof(PIFEXTHEADER));
   fpCurrStd   = (FPPIF286EXT30)MKNLP(fpDfltStd, sizeof(PIF286EXT30));

   if (bIs386)
   {
      fpEnhaExtHdr = (FPPIFEXTHEADER)MKNLP(fpCurrStd, sizeof(PIF286EXT30));
      fpDfltEnha   = (FPPIF386EXT)MKNLP(fpEnhaExtHdr, sizeof(PIFEXTHEADER));
      fpCurrEnha   = (FPPIF386EXT)MKNLP(fpDfltEnha, sizeof(PIF386EXT));
   }

   /* Intialize PIF structure headers, these will be used by all created
      PIFs. */
   lstrcpy(fpDfltPIF->stdpifext.extsig, STDHDRSIG);
   fpDfltPIF->stdpifext.extfileoffset = 0;
   fpDfltPIF->stdpifext.extsizebytes = sizeof(PIFNEWSTRUCT) -
                                       sizeof(PIFEXTHEADER);
   fpDfltPIF->stdpifext.extnxthdrfloff = sizeof(PIFNEWSTRUCT);

   lstrcpy(fpStdExtHdr->extsig, W286HDRSIG30);
   fpStdExtHdr->extfileoffset = sizeof(PIFNEWSTRUCT) + sizeof(PIFEXTHEADER);
   fpStdExtHdr->extsizebytes = sizeof(PIF286EXT30);

   if (!bIs386)
      fpStdExtHdr->extnxthdrfloff = LASTHEADERPTR;
   else
   {
      fpStdExtHdr->extnxthdrfloff = sizeof(PIFNEWSTRUCT) +
                                    sizeof(PIFEXTHEADER) +
                                    sizeof(PIF286EXT30);

      fpEnhaExtHdr->extfileoffset  = sizeof(PIFNEWSTRUCT) +
                                     sizeof(PIFEXTHEADER) +
                                     sizeof(PIF286EXT30)  +
                                     sizeof(PIFEXTHEADER);

      lstrcpy(fpEnhaExtHdr->extsig, W386HDRSIG);
      fpEnhaExtHdr->extsizebytes = sizeof(PIF386EXT);
      fpEnhaExtHdr->extnxthdrfloff = LASTHEADERPTR;
   }
 
   /* Initialize values that will never change and are probably obsolete.
      These values cannot be changed by the PIF editor, but probably have
      some historical significance. */
   fpDfltPIF->maxmem = 640;
   fpDfltPIF->screen = 0x7f;
   fpDfltPIF->cPages = 1;
   fpDfltPIF->highVector = 0xff;
   fpDfltPIF->rows = 25;
   fpDfltPIF->cols = 80;

   /* Set default standard and enhanced mode PIF settings from the
      appropriate default sections contained in APPS.INF. */
   ProcessStdModeInfo(DFLT_STD_SECT, fpDfltPIF, fpDfltStd);
   if (bIs386)
      ProcessEnhaModeInfo(DFLT_ENHA_SECT, fpDfltEnha);

   /* Special case hack for VGA & 8514:

      - Always disable hires graphics trapping
     
      This is code from 3.0. This code means that if APPS.INF contains an
      entry that enables Hires graphics trapping, this portion of code
      will set a flag that will cause it to be disabled if a VGA or 8514
      are present.
      */
   hdc = GetDC(NULL);
   if ( GetDeviceCaps(hdc,VERTRES) == 350 )
      bNoTrpHRGrfx = FALSE;
   ReleaseDC(NULL,hdc);
   return TRUE;
}


/***************************************************************************

ExtractStrFromPIF
-----------------

DESCRIPTION:

   This procedure will remove trailing spaces from a descritpion string.
   It is needed because PIFs created with the PIF editor have their
   description string padded with spaces (' ').

HISTORY:

   Modified by:      Date:       Comment:

   PAK               8/6/91      Created

***************************************************************************/
void PRIVATE ExtractStrFromPIF(PSTR psz, int n)
{
   int   i = 0;
   int   iSpace = 0;
   BOOL  bSpaceFound = FALSE;

   while ((i < n) && (psz[i] != '\0'))
   {
      if (psz[i] == ' ')
      {
         if (!bSpaceFound)
         {
            bSpaceFound = TRUE;
            iSpace = i;
         }
      }
      else
         bSpaceFound = FALSE;

      if (IsDBCSLeadByte(psz+i))
         i++;
      i++;
   }

   if (bSpaceFound)
      psz[iSpace] = '\0';
   else
      psz[i] = '\0';
}

/***************************************************************************

CreateBasePifs
--------------

   This procedure will create base pifs (_default.pif & dosprmpt.pif)
   and put them in the windows directory.

ENTRY: void

EXIT: void - But will put up message box if something goes wrong

HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/10/91    Created

***************************************************************************/
void PUBLIC CreateBasePifs(void)
{
   PINF     AppsPinf = NULL, OldPinf = NULL;
   OFSTRUCT ofs;
   APP      app;
   char     szEntry[MAX_INF_LINE_LEN];
   char     szPIF[MAXPATHLEN + MAX_FILE_SPEC];

   /* Is APPS.INF around? */
   if (OpenFile(wsLoadSz(IDS_APPLICATION_INF, NULL, 0), &ofs,
                           OF_EXIST | OF_SHARE_DENY_NONE) == -1)
   {
      MessageBox(NULL, LOADSZRES(IDS_NOAPPINF_BASE), szCaption,
                 MB_OK | MB_ICONEXCLAMATION);
      goto ExitReturn;
   }

   /* Can we load APPS.INF into memmory? */
   if ( (!(AppsPinf = infOpen(ofs.szPathName))) || (AppsPinf == (PINF)-1) )
   {
      MessageBox(NULL, LOADSZRES(IDS_CANTOPENAPPINF_BASE), szCaption,
                 MB_OK | MB_ICONEXCLAMATION);
      goto ExitReturn;
   }

   /* Set APPS.INF as default INF. */
   OldPinf = infSetDefault(AppsPinf);

   if ( !InitializePIFstructs() )
   {
      MessageBox(NULL, LOADSZRES(IDS_CANTOPENAPPINF_BASE), szCaption,
                 MB_OK | MB_ICONEXCLAMATION);
      goto ExitReturn;
   }

   for ( app.pinf = infFindSection(NULL, pszBASEPIFS); app.pinf ;
         app.pinf = infNextLine(app.pinf) )
   {
      infParseField(app.pinf, PF_PIFFILE, szEntry, sizeof(szEntry));

      /* If PIF name is too long to fit in szPIF do next line of
         section. */
      if ( lstrlen(szEntry) + lstrlen(szSetupPath) + 6 > sizeof(szPIF) )
         continue;

      lstrcpy(szPIF, szSetupPath);
      catpath(szPIF, szEntry);
      lstrcat(szPIF, pszDOTPIF);

      /* If PIF already exists do not replace. */
      if ( FindAnyFile(szPIF) && !FindNormalFile(szPIF) )
      {
         wsprintf(szEntry, LOADSZRES(IDS_PIFEXISTS), (LPSTR)szPIF);
         if ( MessageBox(NULL, szEntry, szCaption,
                         MB_YESNO | MB_ICONQUESTION) == IDNO )
            continue;
      }
      /* If we get to here szPIF is either Non-existent, does not have
         any special attributes (in which case we will replace it), or
         has special attributes but user has given us premission to
         replace it. */
      DosSetFileNormal(szPIF);
      DosDelete(szPIF);

      *szEntry = '\0';
      infParseField(app.pinf, PF_NAME, szEntry, sizeof(szEntry));
      DBCS_Truncate(szEntry, MAXDESCRIPTION);
      lstrcpy(app.szName, szEntry);

      *szEntry = '\0';
      infParseField(app.pinf, PF_EXEFILE, szEntry, sizeof(szEntry));
      DBCS_Truncate(szEntry, PIFSTARTLOCSIZE-1);
      lstrcpy(app.szExe, szEntry);

      CreatePIF(&app, szPIF);
   }
      
ExitReturn:

   if (hAllPIF)
   {
      GlobalUnlock(hAllPIF);
      GlobalFree(hAllPIF);
      hAllPIF = 0;
      fpAllPIF = NULL;
   }

   if ( OldPinf )
      infSetDefault(OldPinf);  // Reset default .inf to original .inf

   if ( AppsPinf )
      infClose(AppsPinf);     // Get rid of the Apps.inf and it's buffer.
}
