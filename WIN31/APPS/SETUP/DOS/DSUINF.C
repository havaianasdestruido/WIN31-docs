/*
 * dsuinf.c - does all the setup.inf parsing
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * March 15, 1989
 *
 *  Modification History:
 *
 *  06/19/91  VS  Changes to make smart upgrade
 *  04/02/91  MC  Serious changes for multiple .inf handling.
 *  03/15/89  MC  This is mostly new code.
 *
 */

/* Headers */

#include <sys\types.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <stdio.h>         // for NULL def., etc.
#include <search.h>

#include "dsu_hdr.h"       // standard header for DOS portion of setup
#include "hw_asm_c.inc"
#include "oeminf.h"
#ifdef WINBALL
#include "dsudnet.h"        // network detection
#endif

#define DO_WE_OVERRIDE(Driver) (!gbDiffLang && gbWin3to31 && !( gInstallMode==AUTO && pAI && pAI->Driver.bOverride))

#define MMSETUP_INF "mmsetup.inf"

extern char *szUnknownSetts;


void fnDescFromFilename(char*, char*, char*);

extern TEXTLINE OldNovellIPX[];
BOOL   gbIsOldNovellIPX = FALSE;

/* Local function prototypes */

static void fnChooseFonts(PINF szProf, PDISPLAYTYPE pDisplay);
static BOOL fnGetFont(char*, PDISPLAYTYPE, PWINSYSFILE_PROF_INF);
static int  fnGetAllInformation(char*,char **,char**,char**,OHANDLE *, OHANDLE, unsigned);
static BOOL fnIsValidDiskID(PSTR);
static void fnRefillStruct(PSYSINFTYPE, unsigned);
static void fnSetMachineDependentInf(char *, PMACHINETYPE, PHOS, char *);
static void fnGetKeyTypeInf(char *, PKEYBOARDTYPE, PHOS);
static void Sort3Lists(char *[],char *[],int [],int);


#ifdef JANUS
#include <install.h>
#endif


/* static void fnChooseFonts(PINF szProf, PDISPLAYTYPE pDisplay);
 *
 * Function will choose a correct (matching) set of system fonts given a
 * valid display profile string.
 *
 * Result of function is that all font fields in GI structure are filled
 * with filenames and (!) flags. Flags fiel is filled inside of getfont function.
 * If any of the fonts is not found we report to user and discard all
 * of them. ( sysfont,oemfont,fixfon).
 *
 * Nb : Whoever assigning values to flag fields - use assignment with care
 *      preferable operation is |= except of the case when you know that you
 *      are filling flags values for new display.
 *
 * ENTRY: DisplayProfString - Pointer to a VALID display section profile
 *                            string that will identify a given display.
 *
 *        pDisplay          - Pointer to display info structure. Font info
 *                            to be added.
 *
 * EXIT:  None.
 *
 */
static void fnChooseFonts(DisplayProfString, pDisplay)
PINF          DisplayProfString;
PDISPLAYTYPE  pDisplay;
{
   char  TmpBuff[MAX_INF_LINE_LEN];
   char  TmpProfBuff[MAX_INF_LINE_LEN];

   lstrcpy(TmpBuff, DisplayProfString);

   infGetProfileString(NULL, GPSZDISPLAY_SECT, TmpBuff, TmpProfBuff, sizeof(TmpProfBuff));

   /* We have the profile string for the display driver, now read the aspect
      ratio string.  It's always the third field. */

   infParseField(TmpProfBuff, 3, pDisplay->szAspect, sizeof(FILESPEC));

   /* And finally, lookup the corresponding system and OEM fonts using the
      aspect ratio string of the display driver. */

   /* Fill in OEM font entry.  If codepage other than 437, get the proper
      OEM font from the codepage section. */

   if (atoi(pDisplay->szCodepage) != 437)
   {
      OHANDLE ohOriginal;

      /* Switch to SETUP.INF. */
      ohOriginal = SetDefaultInfObject(gohSetupInf);

      fnGetInfStrings(pDisplay->szCodepage, GPSZCODEPAGE_SECT, NULL,
                      pDisplay->Oemfon.szFile, CP_OEMFONT_FIELD, 0);

      /* Restore original .inf file. */
      SetDefaultInfObject(ohOriginal);

      if (! *pDisplay->Oemfon.szFile)
         fnGetFont(OEMFONT_SECT, pDisplay, &pDisplay->Oemfon);
   }
   else
      fnGetFont(OEMFONT_SECT, pDisplay, &pDisplay->Oemfon);

   fnGetFont(SYSFONT_SECT, pDisplay, &pDisplay->Sysfon);
   fnGetFont(FIXEDFON_SECT, pDisplay, &pDisplay->Fixfon);
}

/* fnGetFont()
 *
 * Function will retrieve a matching font from the given setup.inf section
 * based upon the given aspect ratio string.
 *
 * ENTRY: font_sect - Pointer to string describing font section.  One of
 *                    three sections: oem, system, or fixed.
 *        pDisplay  - Pointer to display information structure.
 *        FileDest  - Pointer to buffer where structure of font will be
 *                    placed.  No bounds checking here.
 *
 * EXIT:  BOOL as to success or failure of func. TRUE = success.
 *        Filename in struct buffer is filled if font was determined
 *        Flags are set to UPG_FRESH and (!!!) UPG_TRANSLATED in the case if
 *        had to use SETUP.INF instead of current inf object. It means that
 *        OEM did not put their fonts sections and we took names and files
 *        from setup.inf.
 */
static BOOL fnGetFont(font_sect, pDisplay, pFileStruct)
char *font_sect;
PDISPLAYTYPE pDisplay;
PWINSYSFILE_PROF_INF pFileStruct;
{
   PINF    pinfSectP;
   char    AspectRatioF[MAX_ASPECT_STR_LEN]; /* Font Aspect Ratio String */
   BOOL    bSwitched = FALSE;
   OHANDLE ohOriginal;
   OHANDLE ohInfCurrent;

   /* Keep track of original .inf file. */
   ohOriginal = GetDefaultInfObject();

   /* Set up display's source .inf file before processing. */
   UseDisplaysInfFile(pDisplay);

   /* Now, run through the list of system fonts until we find the one with
      the correct (matching) aspect ratio */

   ohInfCurrent = GetDefaultInfObject();
   pinfSectP = infFindSection(NULL, font_sect);

   /* In case of OEM setup file doesn't have needed section we will
    * give them one more try - using setup.inf. If it succeeds,
    * we will mark name as translated.
    */
   if (! pinfSectP && ohInfCurrent != gohSetupInf)
   {
      bSwitched = TRUE;
      pinfSectP = infFindSection(gPinf, font_sect);
   }

   infParseField(pinfSectP, 3, AspectRatioF, sizeof(AspectRatioF));

   while ((strcmpi(pDisplay->szAspect, AspectRatioF)) && pinfSectP)
   {
      pinfSectP = infNextLine(pinfSectP);
      infParseField(pinfSectP, 3, AspectRatioF, sizeof(AspectRatioF));
   }

   /* Restore original default .inf file. */
   SetDefaultInfObject(ohOriginal);

   if (pinfSectP == NULL)   /* Font not found, problem in setup.inf !! */
      return FALSE;

   /* Ok, Great now fill in SystemInf structure with correct Font */

   infParseField(pinfSectP, 1, pFileStruct->szFile, sizeof(FILESPEC));

   /* Set appropriate flags because this is new file              */
   if ( *pFileStruct->szFile )
       pFileStruct->uFlags = UPG_FRESH;

   /* If name came from setup.inf - don't translate it anymore    */
   if (bSwitched)
      pFileStruct->uFlags |= UPG_TRANSLATED;

   return TRUE;
}

int DescCmp(char **pszDesc1, char **pszDesc2)
{
   return(strcmp(*pszDesc1, *pszDesc2));
}

/* static int fnGetAllInformation(char*, char **, char**, char**, LPSTR *,
 *                                LPSTR, unsigned);
 *
 * ENTRY:   Section        - section name to read from
 *          Desc_Strs_Base - base of cumulative array of description strings
 *                           from all .inf files processed (used to remove
 *                           duplicate entries); new entries added only if
 *                           their description string does not already exist
 *                           in the list; duplicates are not removed if this
 *                           parameter is NULL
 *          Desc_Strs      - description strings from section
 *          Prof_Strs      - profile strings from section (corresponding to
 *                           description strings)
 *          Inf_Files      - source .inf files (corresponding to description
 *                           strings); all entries added during a single call
 *                           to fnGetAllInformation() will have the same
 *                           source .inf file (matching the Cur_Inf_File
 *                           parameter)
 *          Cur_Inf_File   - name of source .inf file
 *          Func_ID        - description string field
 *
 * EXIT:    int - the number of description strings added
 *                (== the number of profile strings added
 *                 == the number of source .inf files added)
 *
 * N.b., depends upon Desc_Strs_Base list being sorted!
 *
 */
static int fnGetAllInformation(char *Section, char *Desc_Strs_Base[],
                               char *Desc_Strs[], char *Prof_Strs[],
                               OHANDLE Inf_Files[], OHANDLE Cur_Inf_File,
                               unsigned Func_ID)
{
   unsigned dField = GENERAL_DESCRIPTION_FIELD;
   PINF pinfSectP,pinfSectP2;
   char szTmpBuf[MAX_INF_LINE_LEN],
	szNetBuf[MAX_INF_LINE_LEN],
	szNetSec[MAX_PROF_LINE_LEN],
        szDescBuf[MAX_INF_LINE_LEN];
   char *pszCurDesc = szDescBuf;
   int i = 0;
   unsigned int uNum;
   int fBreakOnNet;

   szTmpBuf[0] = '1';         // This must be initialized for test.

   // Set description field for devices that don't use the
   // GENERAL_DESCRIPTION_FIELD position.
   if (Func_ID == NEW_KEYB)
      dField = KEYB_DESCRIPTION_FIELD;
   else if (Func_ID == NEW_CODEPAGE)
      dField = CP_DESC_FIELD;

   pinfSectP = infFindSection(NULL, Section);	// Read .inf section.

   if (Func_ID == NEW_NET)
     {
       pinfSectP2 = pinfSectP;
NextNetwork:
       infParseField(pinfSectP2,0,szNetSec,sizeof(szNetSec));
       infParseField(pinfSectP2,2,szNetBuf,sizeof(szNetBuf));
       strcpy(szTmpBuf,szNetSec);
       strcat(szTmpBuf,".versions");
       pinfSectP = infFindSection(NULL, szTmpBuf);
       if (!pinfSectP)
	 {
	   // if we don't find versions at all, list it once
	   pinfSectP = pinfSectP2;
	   fBreakOnNet = TRUE;
	   dField = 2;
	 }
       else
	 {
	   fBreakOnNet = FALSE;
	   dField = 1;
	 }
     }

   // Munge through the whole requested section.
   while (pinfSectP != NULL)
   {
      // Get the VDD field to determine if we're dealing with a 286-specific
      // display.
      if (Func_ID == NEW_DISP)
         infParseField(pinfSectP, VDD_FIELD, szTmpBuf,sizeof(szTmpBuf));

      // If we're on a 386 box, don't list the 286-specific displays as
      // choices.
      if ((Func_ID != NEW_DISP) || ! gbIs386 || szTmpBuf[0])
      {
	 // Get the description string.
	 if (Func_ID == NEW_NET && szNetBuf[0] && !fBreakOnNet)
	   {
	     infParseField(pinfSectP, 1, szTmpBuf,sizeof(szTmpBuf));
	     strcpy(szDescBuf,szNetBuf);
	     strcat(szDescBuf," (");
	     strcat(szDescBuf,szTmpBuf);
	     strcat(szDescBuf,")");
	   }
	 else
	     infParseField(pinfSectP, dField, szDescBuf,sizeof(szDescBuf));

         // Should we add this choice to the list?  I.e., if we were asked to
         // remove duplicates, is this a new entry?
         uNum = Desc_Strs - Desc_Strs_Base;
         if (! Desc_Strs_Base ||
             ! (memsearch(&pszCurDesc, Desc_Strs_Base,
                           uNum,sizeof(char *), DescCmp)))
         {
            // Add this entry to the list of choices.

            // Allocate memory for description string.
            Desc_Strs[i] = fnStralloc(MAX_INF_LINE_LEN);
            // Allocate memory for profile string.
            Prof_Strs[i] = fnStralloc(MAX_PROF_LINE_LEN);

            // Add current source.inf file to list.
            Inf_Files[i] = Cur_Inf_File;

	         // Get profile string.
	         if (Func_ID == NEW_NET && !fBreakOnNet)
	           {
                 int n;

		           infParseField(pinfSectP, 0, szTmpBuf,sizeof(szTmpBuf));
            	  strcpy(Prof_Strs[i],szNetSec);
		           strcat(Prof_Strs[i],"/");
                 n = MAX_PROF_LINE_LEN - strlen(Prof_Strs[i]) - 1;
		           strncat(Prof_Strs[i],szTmpBuf,n);
	           }
	         else
   	      	infParseField(pinfSectP, 0, Prof_Strs[i],MAX_PROF_LINE_LEN);

            // Copy description string.
            strcpy(Desc_Strs[i], szDescBuf);

            // If we're allowing changing keyboard or keyboard dll (layout),
            // we need to exclude one of the US dll options.  Which one to
            // exclude is dependent upon the keyboard type.  If the user has
            // a type 2 keyboard, we should offer the usadll choice for "US".
            // If the user has any other type, we should offer the nodll choice
            // for "US".

            if (Func_ID == NEW_DLL)
            {
               if (! strcmpi(Prof_Strs[i], "nodll") &&
                  GI.Keyboard.szTypesubtype[1] == '2' )
                  --i;
               else if (! strcmpi(Prof_Strs[i], "usadll") &&
                        GI.Keyboard.szTypesubtype[1] != '2' )
                  --i;
            }

            ++i;
         }
      }

      if (Func_ID == NEW_NET && fBreakOnNet)
	  break;

      // Advance to next line in section.
      pinfSectP = infNextLine(pinfSectP);
   }

   if (Func_ID == NEW_NET)
     {
       if (pinfSectP2 = infNextLine(pinfSectP2))
	  goto NextNetwork;
     }

   return(i);
}

/* static BOOL fnIsValidDiskID(PSTR szID);
 *
 * Function looks at a string and determines if that string could be a
 * valid machine ID.
 *
 * ENTRY: szID - Pointer to possible Machine ID String.
 *
 * EXIT: Boolean - TRUE = Valid Machine ID. FALSE = Invalid as Machine ID.
 *
 */
static BOOL fnIsValidDiskID(szID)
PSTR   szID;
{
   unsigned   uTmp;


   if ( *szID && strlen(szID) <= 2 ) {
      uTmp = atoi(szID);
      if ( uTmp > 0 && uTmp < 100 )
         return TRUE;
   }
   return FALSE;
}

/* fnSetMachineDependentInf
 *
 * Function will fill some global data areas (setup information) based
 * upon the default profile strings given in the machine section for each
 * machine listed.
 *
 * ENTRY: pMachine  - Pointer to Machine Info structure where system
 *                    dependent information will be stored.
 *
 * EXIT:  None
 *
 */
static void fnSetMachineDependentInf(char *szProf, PMACHINETYPE pMachine,
                                     PHOS pAI, char *szRetInf)
{
   char  szInfSect[MAX_PROF_LINE_LEN];
   char  szInfStr[MAX_INF_LINE_LEN];
   BOOL  bReplaceGInf;
   char  szTemp[MAX_INF_LINE_LEN], *pStr;

   if (pAI && gInstallMode==AUTO &&
				    (strlen(pAI->Machine.szProf) != 0))
      infGetProfileString(NULL,MACHINE_SECT,pAI->Machine.szProf,
                          szInfStr,sizeof(szInfStr));
   else if (!(infGetProfileString(NULL,MACHINE_SECT,szProf,
                                  szInfStr,sizeof(szInfStr))))
      // Error if problem getting string
        {
          char *sptr = SERR_012;
          fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
        }

   strcpy(szRetInf, szInfStr);

   // Get machine description
   infParseField(szInfStr,MACH_DESC_FLD,pMachine->Sysdrv.szDesc,MAX_DESC_LEN);

   //
   // Get system drv info
   //
   if ( DO_WE_OVERRIDE(Machine) )
   {
      strcpy(szTemp,pMachine->Sysdrv.szProf);

      // #####BEGIN_HACK#######
      // This is a hack for ATM system.drv replacement.
      // They put our system.drv as a layer between them and hardware.
      // So we have to find our native profile name before calling
      // function.
      //

      // ***** replace below with new GetIniRHS call ******

      fnIniEdit(GPSZSYSINI, BOOT_SECT_INI, RETURN, szTemp);
      pStr = szTemp;
      while( *pStr != '=' )
           pStr = OFFSET(AnsiNext(pStr));
      pStr = OFFSET(AnsiNext(pStr));

      strcpy(pMachine->Sysdrv.szFile, FileName(pStr));
      if ( stricmp(pMachine->Sysdrv.szFile,GPSZATMFILE) == 0 )
	      pMachine->Sysdrv.szProf=GPSZATMPROF;

      //######END_HACK########

      bReplaceGInf = fnDoWeUpgradeFile(pMachine->Sysdrv.szProf, NULL,
                                       GPSZSYSTEM_SECT, szInfSect);
   }
   else
   {
      infParseField(szInfStr,MACH_SYS_FLD,szInfSect,sizeof(szInfSect));
      bReplaceGInf = TRUE;

      pMachine->uFlags |= UPG_OEM_DRIVER;
   }

   //
   // We have to maintain special flag in each drivers structure because
   // global flag NEW_MACHINE is not specific to the special cases
   //

   if (bReplaceGInf)
   {
      infGetProfileString(NULL,GPSZSYSTEM_SECT,szInfSect,
                          pMachine->Sysdrv.szFile, sizeof(FILESPEC));
      pMachine->Sysdrv.uFlags |= UPG_FRESH;
   }
   else
      pMachine->Sysdrv.uFlags &= ~UPG_FRESH;

   //
   // Get Keyboard drv info (file spec but no desc string)
   // I will leave it with copy but no edit for now.
   //
   infParseField(szInfStr,MACH_KBD_FLD,szInfSect,sizeof(szInfSect));
   infGetProfileString(NULL,KEYBOARD_DRV_SECT,szInfSect,
                       pMachine->Keydrv.szFile, sizeof(FILESPEC));

   pMachine->Keydrv.uFlags |= UPG_COPYFILE;

   if ( DO_WE_OVERRIDE(Machine) )
      pMachine->Keydrv.uFlags &= ~UPG_EDITSYS;
   else
      pMachine->Keydrv.uFlags |= UPG_EDITSYS;

   //
   // Get sound drv info (file spec but no desc string)
   // Nb : We always want to put our sound driver independently of
   // whatever they have installed

   infParseField(szInfStr,MACH_SOUND_FLD,szInfSect,sizeof(szInfSect));

   pMachine->Sound.uFlags |= UPG_FRESH;
   infGetProfileString(NULL,GPSZSYSTEM_SECT,szInfSect,
                          pMachine->Sound.szFile, sizeof(FILESPEC));

#if 0

   if ( DO_WE_OVERRIDE(Machine) ) {
       strcpy(szTemp,pMachine->Sound.szProf);
       fnIniEdit(GPSZSYSINI,BOOT_SECT_INI,RETURN,szTemp);
       infParseField(szTemp,1,szFile,sizeof(szFile));

       if ( !strcmpi(szFile,"mmsound.drv") || !strcmpi(szFile,"sound.drv") ) {
          infParseField(szInfStr,MACH_SOUND_FLD,szInfSect,sizeof(szInfSect));
          bReplaceGInf = TRUE;
       }
       else
          bReplaceGInf = fnDoWeUpgradeFile(pMachine->Sound.szProf, NULL,
                                           GPSZSYSTEM_SECT, szInfSect);
   }
   else
   {
      infParseField(szInfStr,MACH_SOUND_FLD,szInfSect,sizeof(szInfSect));
      bReplaceGInf = TRUE;
   }

   if (bReplaceGInf)
   {
      pMachine->Sound.uFlags |= UPG_FRESH;
      infGetProfileString(NULL,GPSZSYSTEM_SECT,szInfSect,
                          pMachine->Sound.szFile, sizeof(FILESPEC));
   }
   else
      pMachine->Sound.uFlags &= ~UPG_FRESH;
#endif


   //
   // Get comm drv info (file spec but no desc string)
   //
   if ( DO_WE_OVERRIDE(Machine) )
      bReplaceGInf = fnDoWeUpgradeFile(pMachine->Comm.szProf, NULL,
                                       GPSZSYSTEM_SECT, szInfSect);
   else
   {
      infParseField(szInfStr,MACH_COMM_FLD,szInfSect,sizeof(szInfSect));
      bReplaceGInf = TRUE;
   }

   if (bReplaceGInf)
   {
      pMachine->Comm.uFlags |= UPG_FRESH;
      infGetProfileString(NULL,GPSZSYSTEM_SECT,szInfSect,
                          pMachine->Comm.szFile, sizeof(FILESPEC));
   }
   else
      pMachine->Comm.uFlags &= ~UPG_FRESH;

   // This flags is responsible for the rest of machine structure.
   // So we always update machine-dependent information

   pMachine->uFlags |= UPG_COPYFILE;

   if ( gbWin3to31 )
      pMachine->uFlags &= ~UPG_EDITSYS;

   // Get Hi Mem Info
   infParseField(szInfStr,MACH_HIMEM_FLD,pMachine->szHimemswitch,sizeof(FILESPEC));

   // *** Think about how we'll upgrade ebios, do we need to ? ***
   if ( gbIs386 )
   {
      // Get the EBIOS info from the machine section
      infParseField(szInfStr,MACH_EBIOS_FLD,szInfSect,sizeof(szInfSect));
      infGetProfileString(NULL,EBIOS_SECT,szInfSect,
                          pMachine->Ebios.szFile,MAX_VDD_LEN);

      /* We assume that editing of ebios virtual driver info is allowed
         only if it is not upgrade. Doing that we will never
         change ebios vdd settings
         */

      pMachine->Ebios.uFlags |= UPG_FRESH;

      if ( gbWin3to31 )
        pMachine->Ebios.uFlags &= ~UPG_EDITSYS;

      // Get Cookie Info
      infParseField(szInfStr,MACH_COOKZ_FLD,pMachine->szCookies,sizeof(FILESPEC));
   }
}

/* void fnRefillStruct(pGI, Func_ID )
 *
 * Function refills part of GI structure from system.ini
 *
 */

static void fnRefillStruct(PSYSINFTYPE pGI, unsigned Func_ID )
{
   char szTemp[MAX_INF_LINE_LEN];

   switch ( Func_ID )
   {
      case NEW_DISP :

         /* Because we are refilling - that is preserved OEM driver */
         pGI->Display.uFlags = UPG_OEM_DRIVER | UPG_EDITSYS | UPG_OEM_PRESERVED;

	      fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,
                     pGI->Display.Drv.szProf, szTemp);
 	      strcpy(pGI->Display.Drv.szFile, FileName(szTemp));
 	      pGI->Display.Drv.uFlags = UPG_NONE;

         fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,     // [boot]
		     pGI->Display.Grb286.szProf, szTemp);
         strcpy(pGI->Display.Grb286.szFile, FileName(szTemp));
         pGI->Display.Grb286.uFlags = UPG_NONE;

         fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,
		     pGI->Display.Grb386.szProf, szTemp);
         strcpy(pGI->Display.Grb386.szFile, FileName(szTemp));
         pGI->Display.Grb386.uFlags = UPG_NONE;

         strcpy(pGI->Display.szOldAppFontsSect, pGI->Display.Grb386.szFile);

         fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,
		     pGI->Display.Fixfon.szProf, szTemp);
         strcpy(pGI->Display.Fixfon.szFile, FileName(szTemp));
         pGI->Display.Fixfon.uFlags = UPG_NONE;

         fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,
		     pGI->Display.Oemfon.szProf, szTemp);
         strcpy(pGI->Display.Oemfon.szFile, FileName(szTemp));

         pGI->Display.Oemfon.uFlags = UPG_NONE;

         fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,
		     pGI->Display.Sysfon.szProf, szTemp);
         strcpy(pGI->Display.Sysfon.szFile, FileName(szTemp));
         pGI->Display.Sysfon.uFlags = UPG_NONE;

         fnGetIniRHS(GPSZSYSINI, GPSZSYSTEM_SECT_INI,  // [386enh]
		     pGI->Display.Vdd.szProf, szTemp);
         strcpy(pGI->Display.Vdd.szFile, FileName(szTemp));
         pGI->Display.Vdd.uFlags = UPG_NONE;

         pGI->Display.szOptModSect[0] = '\0';

         /* Hack in display settings needed for OEM font installation. */
         ReadOEMFontSettings(&pGI->Display);

         break;

      case NEW_NET :

         /* Because we are refilling - that is preserved OEM driver */
         pGI->Network.uFlags  = UPG_OEM_DRIVER | UPG_EDITSYS| UPG_OEM_PRESERVED;

         fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,
		     pGI->Network.Drv.szProf, szTemp);
         strcpy(pGI->Network.Drv.szFile, FileName(szTemp));
         pGI->Network.Drv.uFlags = UPG_NONE;

         fnGetIniRHS(GPSZSYSINI, GPSZSYSTEM_SECT_INI,  // [386enh]
		     pGI->Network.Vdd.szProf, szTemp);
         strcpy(pGI->Network.Vdd.szFile,FileName(szTemp));
         pGI->Network.Vdd.uFlags = UPG_NONE;

         break;

      case NEW_MOUSE :

         /* Because we are refilling - that is preserved OEM driver */
         pGI->Mouse.uFlags  = UPG_OEM_DRIVER | UPG_EDITSYS| UPG_OEM_PRESERVED;

         fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,
		     pGI->Mouse.Drv.szProf, szTemp);
         strcpy(pGI->Mouse.Drv.szFile, FileName(szTemp));

         pGI->Mouse.Drv.uFlags = UPG_NONE;
         fnGetIniRHS(GPSZSYSINI, GPSZSYSTEM_SECT_INI,  // [386enh]
		     pGI->Mouse.Vdd.szProf, szTemp);
         strcpy(pGI->Mouse.Vdd.szFile, FileName(szTemp));

         pGI->Mouse.szOptModSect[0] = '\0';

         pGI->Mouse.Vdd.uFlags = UPG_NONE;

         break;

      case NEW_LANG :

         /* Because we are refilling - that is preserved OEM driver */
         pGI->Language.uFlags  = UPG_OEM_DRIVER | UPG_OEM_PRESERVED;

         fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI,
		     pGI->Language.LangDLL.szProf, szTemp);
         strcpy(pGI->Language.LangDLL.szFile, FileName(szTemp));
         pGI->Language.LangDLL.uFlags = UPG_NONE;

         fnGetSysIniDescString(pGI->Language.LangDLL.szDesc,
                               pGI->Language.LangDLL.szDProf);
         /* Now remember the language itself */
         fnGetIniRHS(GPSZSYSINI, INTL_SECT,
                     S_LANG,szTemp);
         MyLstrcpyn(pGI->Language.szLang,szTemp,MAX_LANG_LEN);
         break;

      case NEW_DLL :

         pGI->Keyboard.uFlags = UPG_NONE | UPG_OEM_PRESERVED;

         fnGetIniRHS(GPSZSYSINI, GPSZBOOT_DESC_INI,
                     pGI->Keyboard.szDescprof, pGI->Keyboard.szDrvdesc);

         strcpy(szTemp,pGI->Keyboard.Dll.szDProf);
         fnGetIniRHS(GPSZSYSINI,"keyboard",pGI->Keyboard.Dll.szDProf,szTemp);

         fnDescFromFilename(pGI->Keyboard.Dll.szDesc,szTemp,GPSZKEYBOARD_TABLES_SECT);

         fnGetIniRHS(GPSZSYSINI,GPSZKEYB_SECT_INI,pGI->Keyboard.Dll.szProf,
                    pGI->Keyboard.Dll.szFile);

         break;


      default:
         break;
   }
}

/* fnFillInfStruct
 *
 * function will fill in the SystemInf structure with the proper system
 * files to be copied. This function will also fill an array
 * of string pointers to the machine configuration description strings
 * for machine, display, mouse, and keyboard.
 *
 * ENTRY: pGI - pointer to GlobalInfo structure.
 *
 *
 * EXIT:  In case of 3.x --> 3.x+i upgrade returns binary flags, showing
 *        which drivers should be upgraded over.
 *        In case of new install returns all flags set.
 *
 * N.b., leaves lpszInfFileName in GI sub-structs as is.
 *
 */
unsigned fnFillInfStruct(PSYSINFTYPE pGI, PHOS pAI)
{
   char  szInfStr[MAX_INF_LINE_LEN];
   char  szTemp[MAX_INF_LINE_LEN];

   char  szProfile[25], szOldProfile[25];
   BOOL  bReplaceGInf;
   unsigned uFlags = 0;
   char  *pStr;
   char  szRHS[MAX_INF_LINE_LEN];
   char  szNetTmp[MAX_INF_LINE_LEN];
   int	 i;

   static BOOL bFirstEntry = TRUE;

   uFlags |= NEW_MACHINE;
   fnSetMachineDependentInf(szMachineType[ID.Machine], &pGI->Machine,
                            pAI, szInfStr);
   if (gbIsOEMInf)
      return uFlags;

   /* Hack in display settings needed for OEM font installation. */
   ReadOEMFontSettings(&pGI->Display);

   // Get all the keyboard setup information, this includes:
   // Type, subtype info, and DLL.

   // if ( DO_WE_OVERRIDE(Keyboard))
   if ( gbWin3to31 && !gbDiffLang)
   {
      /* Move one info line to boot section and add another one */

      strcpy(szTemp,pGI->Keyboard.Dll.szProf);

      fnIniEdit(GPSZSYSINI, BOOT_SECT_INI, REMOVE, szTemp) ;
      strcpy(szTemp,pGI->Keyboard.Dll.szProf);

      fnIniEdit(GPSZSYSINI, "keyboard", RETURN, szTemp);
      fnIniEdit(GPSZSYSINI, BOOT_SECT_INI, ADD, szTemp);

      bReplaceGInf = fnDoWeUpgradeFile(pGI->Keyboard.Dll.szProf,NULL,
                                       GPSZKEYBOARD_TABLES_SECT,szOldProfile);

      fnRefillStruct(&GI, NEW_DLL);

      pGI->Keyboard.Dll.uFlags &= ~UPG_FRESH;

      if ( bReplaceGInf )
      {
          fnGetInfStrings(szOldProfile,GPSZKEYBOARD_TABLES_SECT,
                          pGI->Keyboard.Dll.szDesc,
                          pGI->Keyboard.Dll.szFile,1,2);
          pGI->Keyboard.Dll.uFlags |= UPG_COPYFILE;
      }
   }
   else
   {
      bReplaceGInf = TRUE;
      uFlags |= NEW_KEYB;
      pGI->Keyboard.Dll.uFlags |= UPG_FRESH;

      infParseField(szInfStr, MACH_KEYTYPES_FLD, szProfile,MAX_PROF_LINE_LEN);

      if (pAI && (pAI->uFlags & DAIF_AUTO_INSTALL) &&
          (strlen(pAI->szKbdProf) != 0))
         pStr = pAI->szKbdProf;
      else if (*szProfile == DETECT_OVERRIDE_CHAR)
         pStr = szProfile+1;
      else if (ID.Keybrd)
         pStr = KeyboardType[ID.Keybrd];
      else
         pStr = szProfile;

      pGI->Keyboard.ohInfFile = gohSetupInf;

      fnGetKeyTypeInf(pStr,&pGI->Keyboard, pAI);
   }

   if ( bReplaceGInf )
      uFlags |= NEW_DLL;
   else
   {
      pGI->Keyboard.Dll.uFlags &= ~UPG_FRESH;
      strcat(strcpy(pGI->Keyboard.Dll.szDesc,szTemp),szUnknownSetts);
   }

   /*
    * Get Mouse information and description string.
    */

   *szOldProfile = '\0';

   if (DO_WE_OVERRIDE(Mouse))
      bReplaceGInf = fnDoWeUpgradeFile(pGI->Mouse.Drv.szProf,
		                                 pGI->Mouse.Drv.szProf, MOUSE_SECT,
                                       szOldProfile);
   else
      bReplaceGInf = TRUE;

   if (bReplaceGInf)
   {
      uFlags |= NEW_MOUSE;

      infParseField(szInfStr,MACH_MOUSE_FLD,szProfile,MAX_PROF_LINE_LEN);

      if (pAI && (gInstallMode == AUTO) && (strlen(pAI->Mouse.szProf) != 0))
         pStr = pAI->Mouse.szProf;
      else if ( *szOldProfile )
         pStr = szOldProfile;
      else if (*szProfile == DETECT_OVERRIDE_CHAR)
         pStr = szProfile+1;
      else if (ID.Mouse != UNKNOWN_MOUSE && ID.Mouse != NO_MOUSE)
         pStr = MouseType[ID.Mouse];
      else
         pStr = szProfile;

      pGI->Mouse.ohInfFile = gohSetupInf;

      fnGetMouseFiles(pStr, &pGI->Mouse);
   }
   else
   {
      fnRefillStruct(&GI, NEW_MOUSE);

      fnGetSysIniDescString(pGI->Mouse.Drv.szDesc, pGI->Mouse.Drv.szDProf);
   }

   /*
    * Get Display information and description string.
    */

   // At first we have to fill display structure from setup.inf for
   // detected hardware because there is no other way to fill such
   // fields as logodata and logoname. For them and some others we
   // don't have information in system.ini but they are needed later.

   infParseField(szInfStr, MACH_DISP_FLD, szProfile,MAX_PROF_LINE_LEN);

   if (pAI && (gInstallMode == AUTO) &&
	      (strlen(pAI->Display.szProf) != 0))
      pStr = pAI->Display.szProf;
   else if (*szProfile == DETECT_OVERRIDE_CHAR)
      if ((ID.Machine == ATT_PC)   &&
          (ID.Display != EGA_128K) &&
          (ID.Display != EGA_192K) &&
          (ID.Display != EGA_256K))
         pStr = DisplayType[ID.Display];
      else
         pStr = szProfile + 1;
   else if (ID.Display)
      pStr = DisplayType[ID.Display];
   else
      pStr = szProfile;

   if (! gbIsMaint)
      pGI->Display.ohInfFile = gohSetupInf;

   fnUpdateDisplayFiles(pStr, &pGI->Display);

   //
   // Now we look if we are doing upgrade. If NO - set NEW_DISP flag
   // and nothing more ==> Setup will act in old way.
   // If YES we decide if we replace display files .
   //  And if we replace we have to fill GI again. Doing so we will get
   //  right information for cases when user installed display driver
   //  which is different from detected and he wants to preserve it in spite
   //  of the fact we can override his settings
   //  Right setup.inf profile for installed display if we will replace
   //  is returned by DoWeUpgrade function.
   //
   if (DO_WE_OVERRIDE(Display))
   {
      /* For facelift, get current DISPLAY.DRV and if it is facelift driver
         change profile LHS to DISPLAY.ORG the LHS for the display driver
         when facelift is active.
      */

      fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI, pGI->Display.Drv.szProf, szRHS);
      if ( stricmp(szRHS, GPSZFLFILE) == 0 )
         pGI->Display.Drv.szProf=GPSZFLPROF;

      bReplaceGInf = fnDoWeUpgradeFile(pGI->Display.Drv.szProf,
			  pGI->Display.Drv.szProf, GPSZDISPLAY_SECT, szOldProfile);

      if (bReplaceGInf)
      {

         pGI->Display.ohInfFile = gohSetupInf;

         // We are checking if user has installed driver different from
         // detected and we can upgrade his installed driver .
         // Note that in pStr we have detected profile, in szOldProfile - installed

         if ( *szOldProfile && (stricmp(szOldProfile, pStr) != 0 ) )
            fnUpdateDisplayFiles(szOldProfile, &pGI->Display);
      }
      else
      {
         // If we are not replacing display files - we have to
         // perform translating/mapping function. For that we refill
         // GI structure by information from system.ini

         fnRefillStruct(&GI, NEW_DISP);

         fnGetSysIniDescString(pGI->Display.Drv.szDesc,
                               pGI->Display.Drv.szDProf);
      }
   }

   /*
    * Nb : We have to always consider display driver as new because of
    *      logo files. This files will be copied always in all cases.
    *      definition of new flag is that at least one file will be copied
    *      so display is always "new"
    */

    uFlags |= NEW_DISP;

   /*
    * Get Codepage information and description string.
    */

   uFlags |= NEW_CODEPAGE;
   fnUpdateCodepageFiles(pGI->Display.szCodepage, &pGI->Display);


   /* If we came into this function not the first time ( it can happen only
    * if altenative machine was selected - avoid dealing with evcerything except
    * display, mouse, keyboard because they can be overriden by machine settings.
    */
   if ( !bFirstEntry )
      goto LB_RETURN;


   /* for networks, get everything all set up, but don't turn the flag on
    * unless things match.  networks are a little different, we figure out
    * what we want and then decide if the user's selection is compatible...
    */
   if (( gInstallMode == AUTO ) && pAI && pAI->Network.szProf[0] )
     {
       pStr = pAI->Network.szProf;
       while (*pStr && *pStr != '/')
	  pStr++;
       if (!*pStr && !strcmpi(NetType[ID.Net],pAI->Network.szProf))
	 {
	   /* the network has been specified, but not the version, and
	    * the AIF file specifies what we detected.
	    * get the version from the ID structure
	    */
	   goto UseDetectedNet;
	 }
       pStr = pAI->Network.szProf;
     }
   else
     {
UseDetectedNet:
       pStr = szNetTmp;
       for (i = 0; *pStr = NetType[ID.Net][i++]; pStr++)
	 ;
       *pStr++ = '/';
       for (i = 0; i < 8; i++)
	   *pStr++ = (char)('0' + (0x000F & (ID.NetVer >> (4*(7-i)))));
       *pStr++ = 0;
       pStr = szNetTmp;
     }

   fnGetNetFiles(pStr,&pGI->Network);

   pStr = pGI->Network.Drv.szFile;

   /* point to filename (not including disk number) */
   if (pStr[0] && pStr[1] == ':')
       pStr += 2;

   // to override a network, it must have a different driver, unless the
   // driver is lanman.drv.  if it is we always use the detected network
   if (DO_WE_OVERRIDE(Network)
       && fnGetIniRHS(GPSZSYSINI,BOOT_SECT_INI,pGI->Network.Drv.szProf,szOldProfile)
       && strcmpi(szOldProfile,pStr)
       && strcmpi(szOldProfile,"lanman.drv")
#ifdef WINBALL
       // Always use Winball if detected
       // NB: Nonet on a 386 defaults to Winball
       && (ID.Net != IDNET_WINBALL)
#endif
      )
     {
       bReplaceGInf = FALSE;
       fnRefillStruct(&GI, NEW_NET);
       fnGetSysIniDescString(pGI->Network.Drv.szDesc,pGI->Network.Drv.szDProf);
     }
   else
     {
       uFlags |= NEW_NET;
       bReplaceGInf = TRUE;
       pGI->Network.ohInfFile = gohSetupInf;
     }

   /* Look up country information */

   bReplaceGInf = FALSE;

   if ( gbWin3to31 && !gbDiffLang)
     bReplaceGInf = fnDoWeUpgradeFile(pGI->Language.LangDLL.szProf,
                                      pGI->Language.LangDLL.szDProf,
                                      "language", szProfile);
   else

     if (ID.Country)
     {
       bReplaceGInf = TRUE;

      /* get default country info. */

      infGetProfileString(NULL,DATA,DEFLANG,szProfile,sizeof(szProfile));
     }

   if ( bReplaceGInf )
   {
      uFlags |= NEW_LANG;

      if ((gInstallMode == AUTO) &&
          pAI &&
          (strlen(pAI->szLangProf) != 0))
         pStr = pAI->szLangProf;
#ifdef JANUS
		else if (pDosData && _fstrlen(((INSTALL far *)pDosData)->szLanguage) != 0)
		{
  			char  szTmp[MAXLINELEN];
			_fstrcpy(szTmp,((INSTALL far *)pDosData)->szLanguage);
			pStr = szTmp;
		}
#endif
      else
         pStr = szProfile;

      fnGetInfStrings(pStr,LANGUAGE_SECT,pGI->Language.LangDLL.szDesc,
                      pGI->Language.LangDLL.szFile,1,2);

      /* Now remember the language itself */
      MyLstrcpyn(pGI->Language.szLang,pStr,MAX_LANG_LEN);
   }
   else
      fnRefillStruct(&GI, NEW_LANG);

LB_RETURN :

   /* We have to discard loaded *.ini files        */

   fnIniEdit(GPSZSYSINI, NULL, DISCARD_FIRST, NULL);

   bFirstEntry = FALSE;

   return(uFlags);
}

/* fnGetKeyTypeInf
 *
 * Function will return a keyboard DLL description string, a Keyboard type
 * description string, and will fill in the global keybinf and gKeybTypeInfo
 * variables given a profile string with which to look up this information
 * from setup.inf.
 *
 * ENTRY: szProfile    - Profile string, this is the key used to look up all
 *                       needed information from setup.inf.
 *
 *        pKeyb        - Pointer to keyboard information structure.
 *
 * EXIT: BOOL - TRUE == Success,  FALSE == Failure.
 *
 */
static void fnGetKeyTypeInf(char *szProfile, PKEYBOARDTYPE pKeyb, PHOS pAI)
{
   char   szDefDllProfile[25];
   char   szTmpProf[25];
   char   szJunk[MAX_INF_LINE_LEN];

   if (strlen(szProfile) < MAX_FILE_SPEC)
      strcpy(pKeyb->szTypesubtype,szProfile);
   else
      return;

   // First, verify profile string that was passed in !
   if (!infGetProfileString(NULL,GPSZKEYTYPE_SECT,pKeyb->szTypesubtype,
                            szJunk,sizeof(szJunk)) )
      return;

   /* Now we get all the keyboard setup information, this includes:
      Type, subtype info, and DLL. */

   fnGetInfStrings(pKeyb->szTypesubtype,GPSZKEYTYPE_SECT,pKeyb->szDrvdesc,
                   szTmpProf,2,1);

   /* Get default DLL information.
      If default DLL is usadll use dll from keyboard.types (since most
      keyboards in US do not require a dll (i.e. nodll)
      */
   infGetProfileString(NULL,DATA,DEFKEYDLL,szDefDllProfile,
                       sizeof(szDefDllProfile));

   if (pAI && (pAI->uFlags & DAIF_AUTO_INSTALL) &&
       (strlen(pAI->szKbdLProf) != 0))
      fnGetInfStrings(pAI->szKbdLProf,GPSZKEYBOARD_TABLES_SECT,pKeyb->Dll.szDesc,
                      pKeyb->Dll.szFile,1,2);
#ifdef JANUS
	else if (pDosData && _fstrlen(((INSTALL far *)pDosData)->szKeyLayout) != 0)
	{
		char  szTmp[MAXLINELEN];
		_fstrcpy(szTmp,((INSTALL far *)pDosData)->szKeyLayout);
      fnGetInfStrings(szTmp,GPSZKEYBOARD_TABLES_SECT,pKeyb->Dll.szDesc,
                      pKeyb->Dll.szFile,1,2);
	}
#endif
   else if ( strcmpi(szDefDllProfile,USADLL) == 0 )
      fnGetInfStrings(szTmpProf,GPSZKEYBOARD_TABLES_SECT,pKeyb->Dll.szDesc,
                      pKeyb->Dll.szFile,1,2);
   else
      fnGetInfStrings(szDefDllProfile,GPSZKEYBOARD_TABLES_SECT,pKeyb->Dll.szDesc,
                      pKeyb->Dll.szFile,1,2);
}

/* void fnGetInfStrings(char*, char*, char*, char*, unsigned, unsigned)
 *
 * This function will get the file name and description strings for the
 * given pinfsectP pointer and section name. The DestBuffFile is assumed
 * to point to a buffer of sufficent size to hold the file name / drive.
 * The pDestDesc need only be a pointer as space will be allocated here
 * for the description string.
 *
 * ENTRY: pinfSectP    - Pointer to profile string to be retrieved from the
 *                       .inf file.
 *
 *        Section      - Pointer to string describing the .inf section from
 *                       which the string will be pulled from.
 *
 *        pDestDesc    - Optional pointer to buffer of sufficent size to hold
 *                       the file description string. If the pointer is NULL
 *                       the field will not be parsed.
 *
 *        DestBuffFile - Optional pointer to buffer of sufficent size to hold
 *                       the filename string. If the pointer is NULL the
 *                       field will not be parsed.
 *
 *        nfield       - The .inf line field from which the filename will be
 *                       parsed from.
 *
 *        dfield       - The .inf line field from which the description
 *                       string will be parsed from.
 *
 * EXIT:  None.
 *
 */
void fnGetInfStrings(pinfSectP,Section,pDestDesc,DestBuffFile,nfield,dfield)
PINF      pinfSectP;
char      *Section;
char      *pDestDesc;
char far  *DestBuffFile;
unsigned  nfield;
unsigned  dfield;
{
   char  TmpBuff[MAX_INF_LINE_LEN];
   char  TmpProfBuff[MAX_INF_LINE_LEN];

   lstrcpy(TmpBuff,pinfSectP);
   infGetProfileString(NULL,Section,TmpBuff,TmpProfBuff,sizeof(TmpProfBuff));
   if ( DestBuffFile != NULL )
      infParseField(TmpProfBuff,nfield,DestBuffFile,MAX_FILE_SPEC); /* Get file name.*/
   if ( pDestDesc != NULL )
      infParseField(TmpProfBuff,dfield,pDestDesc,MAX_DESC_LEN);    /* get description */

}

/* void ReadOEMFontSettings(PDISPLAYTYPE pDisplay);
 *
 * Hack to read current codepage, display aspect ratio, and 386 grabber name
 * from SYSTEM.INI so the OEM font may be changed when changing codepage or
 * when changing display.  Plunks in reasonable default values if the
 * SYSTEM.INI entries are missing.
 *
 * ENTRY:   pDisplay - Pointer to display information structure.
 *
 * EXIT:    void
 *
 * N.b., default settings are current DOS codepage and VGA display aspect
 * ratio.
 */
void ReadOEMFontSettings(PDISPLAYTYPE pDisplay)
{
   char szProfileBuf[MAX_INF_LINE_LEN];

   /* Fill in codepage. */

   /* Get the current codepage.  Try to read it from SYSTEM.INI if we're in
    * maintenance mode.  If we're not in maintenance mode or there is no
    * codepage entry in SYSTEM.INI, use the current DOS codepage.
    */
   if (! gbIsMaint ||
       ! fnGetIniRHS(GPSZSYSINI, GPSZBOOT_DESC_INI, CODEPAGE_PROF, szProfileBuf))
      /* No codepage entry in SYSTEM.INI.  Default to the current DOS
       * codepage.
       */
      fnGetCodepage(szProfileBuf);

   MyLstrcpyn(pDisplay->szCodepage, szProfileBuf,
            sizeof(pDisplay->szCodepage) - 1);

   /* Fill in display aspect ratio. */

   /* Try to read current display aspect ratio from SYSTEM.INI. */

   if ( gbWin3to31 &&
        fnGetIniRHS(GPSZSYSINI, GPSZBOOT_DESC_INI, ASPECT_PROF, szProfileBuf))
      MyLstrcpyn(pDisplay->szAspect, szProfileBuf,
               sizeof(pDisplay->szAspect) - 1);
   else
      /* No display aspect ratio entry in SYSTEM.INI.  Use VGA by default. */
      MyLstrcpyn(pDisplay->szAspect, DEFAULT_ASPECT,
               sizeof(pDisplay->szAspect) - 1);

   /* Fill in old app font section name.  Fill it in with the name of the
    * current 386 grabber from SYSTEM.INI.
    */
   if ( gbWin3to31 &&
      fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI, pDisplay->Grb386.szProf,
                   szProfileBuf))
      MyLstrcpyn(pDisplay->szOldAppFontsSect, szProfileBuf,
               sizeof(pDisplay->szOldAppFontsSect) - 1);
   else
      /* No 386 grabber entry in SYSTEM.INI.  Use VGA by default. */
      MyLstrcpyn(pDisplay->szOldAppFontsSect, VGA_WOA_SECTION,
               sizeof(pDisplay->szOldAppFontsSect) - 1);
}

/* BOOL fnUpdateDisplayFiles(char far *szDispProfile, PDISPLAYTYPE pDisplay);
 *
 * Function will lookup and record all display related files for a given
 * display profile string.
 *
 * ENTRY:  szDispProfile - Pointer to a VALID display section profile
 *                         string that will uniquely identify a given display.
 *
 *         pDisplay      - Pointer to display information structure.
 *
 * EXIT: BOOL - TRUE == Success, FALSE == Failure.
 *
 */
BOOL fnUpdateDisplayFiles(szDispProfile, pDisplay)
char far     *szDispProfile;
PDISPLAYTYPE  pDisplay;
{
   char   szTmpStr[MAX_INF_LINE_LEN];

   // Verify valid profile was passed in dude !

   lstrcpy(pDisplay->szDisplayprofile,szDispProfile);

   if (! infGetProfileString(NULL,GPSZDISPLAY_SECT,pDisplay->szDisplayprofile,
                             szTmpStr, sizeof(szTmpStr)) )
      {
      pDisplay->uFlags = UPG_NONE;
      return FALSE;
      }

   pDisplay->uFlags = UPG_FRESH;

   // Get driver name and description string

   fnGetInfStrings(szDispProfile,GPSZDISPLAY_SECT,
                   pDisplay->Drv.szDesc,pDisplay->Drv.szFile,1,2);

   if (pDisplay->Drv.szFile[0])
      pDisplay->Drv.uFlags = UPG_FRESH;
   else
      pDisplay->Drv.uFlags = UPG_NONE;

   fnGetInfStrings(szDispProfile,GPSZDISPLAY_SECT,NULL,    // Get grabber name
                   pDisplay->Grb286.szFile,4,0);
   if (*pDisplay->Grb286.szFile)
      pDisplay->Grb286.uFlags = UPG_FRESH;
   else
      pDisplay->Grb286.uFlags = UPG_NONE;

   fnGetInfStrings(szDispProfile,GPSZDISPLAY_SECT,         // Grab logo data
                   NULL,pDisplay->szLogodata,
                   LOGO_DATA_FIELD,0);

   fnGetInfStrings(szDispProfile,GPSZDISPLAY_SECT,         // Grab logo code
                   NULL,pDisplay->szLogocode,
                   LOGO_CODE_FIELD,0);

   /* Grab ega.sys field to determine if ega.sys is required */

   fnGetInfStrings(szDispProfile,GPSZDISPLAY_SECT,NULL,pDisplay->szEgasys,8,0);

   fnChooseFonts(szDispProfile,pDisplay);   // Choose correct fonts.

   /* Get optional information field for display driver installation. */

   infParseField(szTmpStr,DISP_OPT_FIELD,pDisplay->szOptModSect,MAX_FILE_SPEC);

   /* Get Win386 VDD device and Grabber if we're setting up win386 */

   if ( gbIs386 )  {
      fnGetInfStrings(szDispProfile,GPSZDISPLAY_SECT,NULL,
                      pDisplay->Vdd.szFile,6,0);
      if (*pDisplay->Vdd.szFile)
         pDisplay->Vdd.uFlags = UPG_FRESH;
      else
         pDisplay->Vdd.uFlags = UPG_NONE;

      fnGetInfStrings(szDispProfile,GPSZDISPLAY_SECT,NULL,   // Get grabber name
                      pDisplay->Grb386.szFile,7,0);
      if (*pDisplay->Grb386.szFile)
         pDisplay->Grb386.uFlags = UPG_FRESH;
      else
         pDisplay->Grb386.uFlags = UPG_NONE;

      // We need to remember the "untranslated" grabber name so that we can later
      // install the correct set of oldappfonts.

      strcpy(pDisplay->szOldAppFontsSect, FileName(pDisplay->Grb386.szFile));
   }
   return TRUE;
}

/* BOOL fnUpdateCodepageFiles(char far *szCodepageProfile, PDISPLAYTYPE pDisplay);
 *
 * Function will lookup and record all codepage-related files for a given
 * codepage profile string.
 *
 * ENTRY:  szCodepageProfile - Pointer to a VALID codepage section profile
 *                             string that will uniquely identify a given
 *                             codepage (LHS).
 *
 *         pDisplay          - Pointer to display information structure.
 *
 * EXIT: BOOL - TRUE == Success, FALSE == Failure.
 *
 * N.b., SETUP.INF's [codepage] section is always used.  All other sections
 * are read from the current display's source .inf file (by fnGetFont()).
 */
BOOL fnUpdateCodepageFiles(szCodepageProfile, pDisplay)
char far     *szCodepageProfile;
PDISPLAYTYPE  pDisplay;
{
   OHANDLE ohOriginal;
   BOOL bRetVal = FALSE;
   char szCodepage[MAX_CP_LEN];
   char szTmpStr[MAX_INF_LINE_LEN];

   /* Use SETUP.INF as the default .inf file.  fnGetFont() will change the
    * default .inf file to the current display's source .inf file when
    * necessary.
    */
   ohOriginal = SetDefaultInfObject(gohSetupInf);

   /* Keep a copy of the original codepage string in case the new one is
    * bogus.
    */
   MyLstrcpyn(szCodepage, pDisplay->szCodepage, sizeof(szCodepage) - 1);

   // Save codepage string, e.g. "437".
   MyLstrcpyn(pDisplay->szCodepage, szCodepageProfile,
            sizeof(pDisplay->szCodepage) - 1);

   // Verify profile string.
   if (! infGetProfileString(NULL, GPSZCODEPAGE_SECT, pDisplay->szCodepage,
                             szTmpStr, sizeof(szTmpStr)))
   {
      /* Bogus new codepage.  Restore the original codepage. */
      MyLstrcpyn(pDisplay->szCodepage, szCodepage,
               sizeof(pDisplay->szCodepage) - 1);
      goto UPDATE_CP_EXIT;
   }

   /* Get codepage description string. */

   infParseField(szTmpStr, CP_DESC_FIELD, pDisplay->WOAfon.szDesc,
                 MAX_DESC_LEN);

   /* Fill in XLAT???.BIN file. */

   fnGetInfStrings(pDisplay->szCodepage, GPSZCODEPAGE_SECT, NULL,
                   pDisplay->Oemansibin.szFile, GENERAL_DRIVER_FIELD, 0);
   pDisplay->Oemansibin.uFlags = UPG_FRESH;

   /* Fill in WOA Font entry. */

   if (gbIs386)
   {
      fnGetInfStrings(szCodepageProfile, GPSZCODEPAGE_SECT, NULL,
		                pDisplay->WOAfon.szFile, CP_WOAFONT_FIELD, 0);
      pDisplay->WOAfon.uFlags = UPG_FRESH;
   }

   /* Done if preserving display.  We don't want to fill in the OEM font
    * since it should be preserved.
    */
   if (gbWin3to31 && (pDisplay->uFlags & UPG_OEM_PRESERVED))
   {
      bRetVal = TRUE;
      goto UPDATE_CP_EXIT;
   }

   /* Fill in OEM font entry.  If codepage other than 437, get the proper
    * OEM font from the codepage section.  For codepage 437, get the OEM font
    * from the [oemfonts] section.
    */
   if (atoi(pDisplay->szCodepage) != 437)
   {
      fnGetInfStrings(pDisplay->szCodepage, GPSZCODEPAGE_SECT, NULL,
                      pDisplay->Oemfon.szFile, CP_OEMFONT_FIELD, 0);

      /* Did we find the desired font file in SETUP.INF? */
      if (*pDisplay->Oemfon.szFile)
         /* Yes.  Mark SETUP.INF as the source .inf file. */
         pDisplay->Oemfon.uFlags |= UPG_TRANSLATED;
   }
   else
      fnGetFont(OEMFONT_SECT, pDisplay, &pDisplay->Oemfon);

   /* If did not find OEM font, don't change it. */

   if (*pDisplay->Oemfon.szFile)
      /* N.b., don't explicitly assign any value to uFlags except UPG_NONE. */
      pDisplay->Oemfon.uFlags |= UPG_FRESH;
   else
   {
      pDisplay->Oemfon.uFlags = UPG_NONE;

#pragma message("In this case, tell the user they can fix the problem by reinstalling their")
#pragma message("current display driver.")

      fnPaintErrorText(CPNotUpdatedErr, NULL, NON_FATAL, EnterOpt, 0);
   }

   /* Processed all codepage entries. */
   bRetVal = TRUE;

UPDATE_CP_EXIT:
   /* Restore the original default .inf file. */
   SetDefaultInfObject(ohOriginal);
   return(bRetVal);
}

/* fnGetMouseFiles
 *
 * Function will lookup and record all mouse related files for a given
 * mouse profile string. This includes the mouse driver, a mouse vdd and
 * a mouse description string.
 *
 * ENTRY: szMouseProf - Pointer to mouse profile string used to uniquely
 *                      identify a mouse type in the .inf file.
 *
 *        pMouse
 *                      description string.
 *
 * EXIT: BOOL, False == Bad,   True = Good.
 *
 */
void fnGetMouseFiles(char *szMouseProf, PMOUSETYPE pMouse)
{
   char    szTmpBuff[MAX_INF_LINE_LEN];

   pMouse->uFlags |= UPG_FRESH;

   if (! infGetProfileString(NULL,MOUSE_SECT,szMouseProf,szTmpBuff,
                             sizeof(szTmpBuff)) )
      return;

   infParseField(szTmpBuff,GENERAL_DRIVER_FIELD,pMouse->Drv.szFile,MAX_FILE_SPEC);
   pMouse->Drv.uFlags = UPG_FRESH;
   infParseField(szTmpBuff,GENERAL_DESCRIPTION_FIELD,pMouse->Drv.szDesc,MAX_DESC_LEN);
   infParseField(szTmpBuff,MOUSE_OPT_FIELD,pMouse->szOptModSect,MAX_FILE_SPEC);

   if ( gbIs386 )
   {
      infParseField(szTmpBuff,MOUSE_VDD_FIELD,pMouse->Vdd.szFile,MAX_VDD_LEN);
      pMouse->Vdd.uFlags=UPG_FRESH;
   }
}

/* fnAddANetVXD
 *
 * adds a VXD to a NETWORKTYPE structure
 */
BOOL fnAddANetVXD(PNETWORKTYPE pNet, char * pVXD)
{
    if (!*pVXD)
	return TRUE;

    if (strlen(pNet->Vdd.szFile) + strlen(pVXD) + 2 >= sizeof(pNet->Vdd.szFile))
	return FALSE;

    if (pNet->Vdd.szFile[0])
	strcat(pNet->Vdd.szFile,",");
    strcat(pNet->Vdd.szFile,pVXD);
    return TRUE;
}

/* fnAddANetFile
 *
 * adds an optional file to a NETWORKTYPE structure
 */
BOOL fnAddANetFile(PNETWORKTYPE pNet, char * pFile, int where)
{
    int i;

    if (!*pFile)
	return TRUE;

    for (i = 0; i < MAX_NET_FILES; i++)
      {
	if (!pNet->rgOptFiles[i].where)
	    goto foundslot;
      }
    return FALSE;

foundslot:
    pNet->rgOptFiles[i].where = where;
    strcpy(pNet->rgOptFiles[i].szFile,pFile);
    return TRUE;
}

/*  fnNetInfoScreen
 *
 *  Does that stupid network screen
 */

void fnNetInfoScreen(LPTEXTLINE lptl)
{
   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,0);
   fnDrawInfoText(lptl,NULL,&StdColors);

   fnFlushKeys();

   while (fnMyGetc() != ENTER)
     ;
}


/*  fnDoNetworkSection
 *
 *  This function executes the setup scriptlet for installing network support
 *  in the new Terrib/CraigC scheme.
 *
 *  ENTRY:
 *	      pNet points to NETWORKTYPE structure to fill
 *	      szSection points to section name to read from
 *
 *  EXIT:
 *	      pNet filled with filenames to copy
 *
 */

void fnDoNetworkSection(PNETWORKTYPE pNet, char * szSection)
{
  PINF pinfVer;
  char szTmp[MAX_INF_LINE_LEN];
  int i;

  for (pinfVer = infFindSection(NULL,szSection);
       pinfVer;
       pinfVer = infNextLine(pinfVer))
    {
      infParseField(pinfVer,0,szTmp,sizeof(szTmp));
      if (!strcmpi(szTmp,"vxd"))
	   {
	      for (i = 1; i <= MAX_NET_FIELDS; i++)
	      {
	         infParseField(pinfVer,i,szTmp,sizeof(szTmp));
	         fnAddANetVXD(pNet,szTmp);
	      }
	   }
      else if (!strcmpi(szTmp,"driver"))
	   {
	      infParseField(pinfVer,1,pNet->Drv.szFile,MAX_FILE_SPEC);
	   }
      else if (!strcmpi(szTmp,"windir"))
	   {
	      for (i = 1; i <= MAX_NET_FIELDS; i++)
	      {
	         infParseField(pinfVer,i,szTmp,sizeof(szTmp));
	         fnAddANetFile(pNet,szTmp,NET_DEST_WINDIR);
	      }
	   }
      else if (!strcmpi(szTmp,"sysdir"))
	   {
	      for (i = 1; i <= MAX_NET_FIELDS ; i++)
	      {
	         infParseField(pinfVer,i,szTmp,sizeof(szTmp));
	         fnAddANetFile(pNet,szTmp,NET_DEST_SYSDIR);
	      }
	   }
      else if (!strcmpi(szTmp,"update"))
	   {
	      for (i = 1; i <= MAX_NET_FIELDS; i++)
	      {
	         infParseField(pinfVer,i,szTmp,sizeof(szTmp));
	         fnAddANetFile(pNet,szTmp,NET_DEST_UPDATE);
	      }
	   }
#ifndef JANUS
      else if (!strcmpi(szTmp,"warning") && gInstallMode != AUTO)
#else
      else if (!strcmpi(szTmp,"warning") && gInstallMode != AUTO && !pDosData)
#endif
	   {

	      infParseField(pinfVer,1,szTmp,sizeof(szTmp));
	      i = atoi(szTmp);
	      switch (i)
	        {
	          case 1:
	      	  fnPaintErrorText(NetworkIncompatible,NULL,NON_FATAL,ExitOpt,EnterOpt,0);
	      	  break;

	          case 2:
	      	  fnNetInfoScreen(NetworkUpgrade);
	      	  break;

	          case 3:
	      	  fnNetInfoScreen(WinNetUpgrade);
	      	  break;

	          default:
	      	 continue;
	        }
	   }
    }

}  /* End proc fnDoNetworkSection */

/* fnGetNetFiles
 *
 * Function will lookup and record all network related files for a given
 * network profile string. This includes the network driver, network vdd's
 * and a network description string.
 *
 * ENTRY: szNetProf - Pointer to network profile string used to uniquely
 *                    identify a network type in the .inf file.
 *
 *        pNet      - Pointer to Network information structure. This is
 *                    where all network related info and files are kept.
 *
 * EXIT: returns FALSE if failed to find profile string in section given.
 *       TRUE otherwise.
 *
 */

unsigned near LocateFile(char * name)
{
    char szTmp[128];

    gbPathSearch=TRUE;
    _searchenv(name,"PATH",szTmp);
    gbPathSearch=FALSE;
    return (szTmp[0] != 0);
}

void fnGetNetFiles(char *szNetProf, PNETWORKTYPE pNet)
{
   unsigned char      szNetName[MAX_INF_LINE_LEN];
   unsigned char      szTmpBuff[MAX_INF_LINE_LEN];
   unsigned char      szTmp[MAX_INF_LINE_LEN];
   unsigned  i;
   PINF      pinfT;
   PINF      pinfVer;
   unsigned  char *pVersion;
   unsigned  long verSoFar, ver, verT;

   pNet->uFlags |= UPG_FRESH;
   strcpy(szNetName,szNetProf);
   for (pVersion = szNetName; *pVersion && *pVersion != '/'; pVersion++)
      ;
   if (*pVersion)
       *pVersion++ = 0;
   else
       *++pVersion = 0;
   if (!pVersion[0] || !pVersion[1])
       strcpy(pVersion,"00000000");

   pNet->Vdd.szFile[0] = 0;
   pNet->szVersionSection[0] = 0;

   for (i = 0; i < MAX_NET_FILES; i++)
       pNet->rgOptFiles[i].where = 0;

   if (!infGetProfileString(NULL,NETWORK_SECT,szNetName,szTmpBuff,
                            sizeof(szTmpBuff)) )
      return;

   infParseField(szTmpBuff,GENERAL_DRIVER_FIELD,pNet->Drv.szFile,MAX_FILE_SPEC);
   infParseField(szTmpBuff,GENERAL_DESCRIPTION_FIELD,pNet->Drv.szDesc,MAX_DESC_LEN);
   pNet->Drv.uFlags = UPG_FRESH;

   infParseField(szTmpBuff,NET_HELP_FIELD,szTmp,sizeof(szTmp));
   fnAddANetFile(pNet,szTmp,2);
   infParseField(szTmpBuff,NET_OPT_FIELD,szTmp,sizeof(szTmp));
   fnAddANetFile(pNet,szTmp,2);
   infParseField(szTmpBuff,NET_WINSECT_FIELD,pNet->szWininisect,MAX_PROF_LINE_LEN);
   infParseField(szTmpBuff,NET_SYSSECT_FIELD,pNet->szSysinisect,MAX_PROF_LINE_LEN);

   if ( gbIs386 )
   {
      for (i = NET_VDD_FIELD;i<=(NET_VDD_FIELD+5);i++)
	{
	  infParseField(szTmpBuff,i,szTmp,sizeof(szTmp));
	  fnAddANetVXD(pNet,szTmp);
	}
      pNet->Vdd.uFlags = UPG_FRESH;
   }

   /* Now we have all the version 3.0 compatible crap... look to see if there
    * is 3.1 version information.  First, check for version number... if none
    * found, return...
    */
   ver = atol(pVersion+2);

   strcpy(szTmpBuff,szNetName);
   strcat(szTmpBuff,".versions");

   for (pinfT = infFindSection(0,szTmpBuff), pinfVer = NULL, verSoFar = 0L;
	pinfT;
	pinfT = infNextLine(pinfT))
     {
       infParseField(pinfT,0,szTmp,sizeof(szTmp));

       // found exact match -- could be anything...
       if (!strcmpi(szTmp,pVersion))
	 {
	   pinfVer = pinfT;
	   break;
	 }

       if (!szTmp[0] || !szTmp[1])
	  continue;
       if (szTmp[0] != 'x' && pVersion[0] != szTmp[0])
	  continue;
       if (szTmp[1] != 'x' && pVersion[1] != szTmp[1])
	  continue;
       verT = atol(szTmp+2);
       if (verT <= ver && verT >= verSoFar)
	 {
	   pinfVer = pinfT;
	   verSoFar = verT;
	 }
      }

  /* now pinfVer points to version information
   * what situation are we in???
   *
   * vnumber=descr,file,newstd,newoem,updstd,updoem
   *	0	1   2	  3	4	 5     6
   */
  if (pinfVer)
    {
      infParseField(pinfVer,1,szTmp,sizeof(szTmp));
      if (szTmp[0])
	{
	  strcat(pNet->Drv.szDesc," (");
	  strcat(pNet->Drv.szDesc,szTmp);
	  strcat(pNet->Drv.szDesc,")");
	}
      infParseField(pinfVer,2,szTmp,sizeof(szTmp));
      if (!szTmp[0] || !LocateFile(szTmp))
	{
DoStdFiles:
	  infParseField(pinfVer,5,szTmp,sizeof(szTmp));
	  if (!gbWin3to31 || !szTmp[0])
	    {
	      infParseField(pinfVer,3,szTmp,sizeof(szTmp));
	    }
	}
      else
	{
	  infParseField(pinfVer,6,szTmp,sizeof(szTmp));
	  if (!gbWin3to31 || !szTmp[0])
	    {
	      infParseField(pinfVer,4,szTmp,sizeof(szTmp));
	      if (!szTmp[0])
		  goto DoStdFiles;
	    }
	}
    }

  fnDoNetworkSection(pNet,pNet->szSysinisect);
  fnDoNetworkSection(pNet,pNet->szWininisect);


  if (szTmp[0])
  {
    strcpy(pNet->szVersionSection,szTmp);
    fnDoNetworkSection(pNet,szTmp);
  }

  /* Now warn the user if this is a Novell net with old IPX support */
  if (gbIsOldNovellIPX)
    fnPaintErrorText(OldNovellIPX, NULL,NON_FATAL,ExitOpt,EnterOpt,0);
}

/* unsigned fnChooseAltMachine(PSYSINFTYPE  pGI, unsigned uOEMChoice);
 *
 * Function will display all machine entries in the machine section of
 * setup.inf and allow the user to choose one from the displayed list.
 *
 * Nb : For political reasons in first time install we want to display
 *      first machine in the list as detected machine.
 *
 * ENTRY: pGI        - Pointer to global system information structure.
 *                     All machine-related information is kept here.
 *
 *        uOEMChoice - Flag word used to specify whether or not an OEM choice
 *                     should be offered.
 *
 * EXIT:  unsigned - bit flags indicating change status
 *
 */
unsigned fnChooseAltMachine(pGI,uOEMChoice)
PSYSINFTYPE pGI;
unsigned uOEMChoice;
{
   unsigned RetVal = NO_CHANGE;        // initialize return value
   PINF     pinfSectP;
   char     *MachineDescr[MAXCHOICES]; // machine description strings
   char     *MachineType[MAXCHOICES];  // machine tag names
   char     szInfStr[MAX_INF_LINE_LEN];
   char     szProfile[MAX_PROF_LINE_LEN];
   int      InitialID = ID.Machine;
   int      iFoundOff = 1;
   register i = 0;
   register c;
   int      choice;
   int      OEM_Choice;

   pinfSectP = infFindSection(NULL, MACHINE_SECT); 

   if (! pinfSectP )
   {
      fnPaintErrorText(EmptyOEMInf, NULL, NON_FATAL, ExitOpt, EnterOpt, 0);
      CLEARSCREEN(STDWINDOWCOLOR);
      return(RetVal);
   }


   /* For first time we implement offset logic ( leave first empty ) */
   iFoundOff = gbIsMaint ? 0 : 1;

   /* Read info from machines section in current inf file and create
    * array of description strings for the selection list
    */

   while (pinfSectP) 
   {
     if ( ! gbIsMaint  &&
          (i + 1) == InitialID)      // If current ID, put description first.
      {
	      MachineDescr[0] = fnStralloc(MAX_INF_LINE_LEN);
	      MachineType[0] = fnStralloc(MAX_PROF_LINE_LEN);
         infParseField(pinfSectP, MACH_DESC_FLD, MachineDescr[0],MAX_DESC_LEN);
	      infParseField(pinfSectP, 0, MachineType[0], MAX_PROF_LINE_LEN);
         iFoundOff = 0;
      }
      else
      {
         MachineDescr[i + iFoundOff] = fnStralloc(MAX_INF_LINE_LEN);
	      MachineType[i + iFoundOff] = fnStralloc(MAX_PROF_LINE_LEN);
         infParseField(pinfSectP, MACH_DESC_FLD,
                       MachineDescr[i + iFoundOff],MAX_DESC_LEN);
	      infParseField(pinfSectP, 0, MachineType[i+iFoundOff], MAX_PROF_LINE_LEN);
      }

      pinfSectP = infNextLine(pinfSectP);
      i++;
   }

   /* If OEM choice should be displayed - add it to the list      */
   if (uOEMChoice)
   {
      MachineDescr[i] = fnStralloc(MAX_INF_LINE_LEN);
      strcpy(MachineDescr[i], OEM_Description);
      OEM_Choice = i++;
   }

   MachineDescr[i] = NULL;       /* Terminate list of strings.    */
   CLEARSCREEN(STDWINDOWCOLOR);

   do
   {
      choice = fnChooseOption(Net_Computer_Choice, Computer_choice,
                              Net_Computer_Help, MachineDescr, EscOpt);

      CLRSTDFOOTER(STDFOOTERCOLOR);

      if (choice == F3)
         fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, ExitOpt,
                          EnterOpt, 0);
      else if (choice == ESC_KEY)
         break;
      else if (choice == OEM_Choice)
      {
         fnSelectOEMmachine(pGI);
         RetVal = NEW_MACHINE;
         break;
      }
      else  
      {
         /* If user did not make a selection ( in first time install it
          * means that his choice is 0 ) we want to return immideately but
          * also update description string on the screen . Before call it
          * was generic MSDOS ,but machine may be was detected as other.
          */

         if ( choice == 0 && !gbIsMaint )
         {
            RetVal = NEW_MACHINE;
            break;
         }

         /* User chose different machine than one selected. We want to
    	    * find the machine in the list of detectable machines.
          * And if not there - use "invalid" entry
          */
	      for (ID.Machine = 0; szMachineType[ID.Machine]; ID.Machine++)
	      {
	         if (!strcmpi(szMachineType[ID.Machine],MachineType[choice]))
		         break;
	      }

	      /* If it's not there... replace the "invalid"
	       * machine type with the one selected...
	       * in dsuglbls.c we make sure it is long enough!
          */

	      if (!szMachineType[ID.Machine])
	      {
	         ID.Machine = 0;
	         strcpy(szMachineType[0],MachineType[choice]);
	      }

         /* Machine was selected - fill info structure for machine dependent
          * fields always.
          */

         fnSetMachineDependentInf(szMachineType[ID.Machine],&pGI->Machine,
                                  NULL, szInfStr);

         RetVal = NEW_MACHINE;

         /* If we are doing very first time installation we should consider
          * possibility of display, keyboard, mouse overriding by machine
          * settings. We don't do it in upgrade, automatic install, OEM
          * machine selection and maintenance mode
          * Nb : User should change machine first and then everything else
          *      what he needs.
          */

         if ( !gbWin3to31 && !gbIsMaint && !gbIsOEMInf && gInstallMode != AUTO )
         {

           infParseField(szInfStr, MACH_KEYTYPES_FLD, szProfile,MAX_PROF_LINE_LEN);

           if (*szProfile == DETECT_OVERRIDE_CHAR)
           {
              RetVal |= (NEW_KEYB | NEW_DLL);
              pGI->Keyboard.Dll.uFlags |= UPG_FRESH;

              pGI->Keyboard.ohInfFile = gohSetupInf;

              fnGetKeyTypeInf(szProfile+1,&pGI->Keyboard, NULL);
           }

           infParseField(szInfStr,MACH_MOUSE_FLD,szProfile,MAX_PROF_LINE_LEN);
           if (*szProfile == DETECT_OVERRIDE_CHAR)
           {
              RetVal |= NEW_MOUSE;
              pGI->Mouse.ohInfFile = gohSetupInf;

              fnGetMouseFiles(szProfile+1, &pGI->Mouse);
           }
          
           infParseField(szInfStr, MACH_DISP_FLD, szProfile,MAX_PROF_LINE_LEN);

           if (*szProfile == DETECT_OVERRIDE_CHAR)
            if ( ! ((ID.Machine == ATT_PC)   &&
               (ID.Display != EGA_128K) &&
               (ID.Display != EGA_192K) &&
               (ID.Display != EGA_256K)) )
            {
              RetVal |= NEW_DISP;
              pGI->Display.ohInfFile = gohSetupInf;

              fnUpdateDisplayFiles(szProfile+1, &pGI->Display);
            }

         } /* End if not upgrade .... */

         break;

      } /* End else selected different machine */

   } while (TRUE);   /* Break loop via ESC or valid selection. */

   /*  Free memory allocated for description strings.          */
   for (c = 0; c < i; c++)
      free(MachineDescr[c]);

   return(RetVal);
}

/* unsigned fnChooseAltDevice(PSYSINFTYPE pGI, char **szDevStrings,
 *                            LPTEXTLINE Choice_Text, HELPSCREENS Help,
 *                            unsigned Func_ID, char *szSect,
 *                            unsigned OEMChoice);
 *
 * Function allows users to choose from a list of devices. This allows
 * users to overide setup's coice of display, mouse, keyboard, net driver,
 * language driver, or keyboard DLL.
 *
 * ENTRY: The description string that may be modified. The choice screen.
 *        the help screen for the choice screen. The Device ID of the
 *        device being chosen. The section name in setup.inf, and finaly an
 *        alternate description string for modification, used only in the
 *        case of keyboard type modification.
 *
 *        pGI           - Pointer to global system information structure
 *                        (All system info is stored here.)
 *
 *        szDevStrings  - String that will be sprintf'd into the displayed
 *                        text. (describes the item being chosen.)
 *
 *        Choice_Text   - Pointer to text screen in which the choices will
 *                        appear.
 *
 *        Help          - Pointer to help information text.
 *
 *        Func_ID       - Value that identifies the particular driver being
 *                        chosen.
 *
 *        szSect        - Setup.inf section string pointer.
 *
 *        OEMChoice     - If non zero the OEM provided driver option will
 *                        be provided and all oem*.inf files will be
 *                        processed for choices.  If zero, no OEM driver
 *                        option will be provided.
 *
 * EXIT:  Returns Boolean value as to whether or not an alternate driver
 *        was chosen.
 *
 */
unsigned fnChooseAltDevice(pGI,szDevStrings,Choice_Text,Help,Func_ID,szSect,OEMChoice)
PSYSINFTYPE   pGI;
char          **szDevStrings;
LPTEXTLINE    Choice_Text;
HELPSCREENS   Help;
unsigned      Func_ID;
char          *szSect;
unsigned      OEMChoice;
{
   unsigned  uNewChoice = NO_CHANGE;   // initialize return value

#pragma message("The option string lists in fnChooseAltDevice() should be")
#pragma message("dynamically allocated, not automatically allocated!")
   char  *cDescriptions[100];          // description strings
   char  *cProfStrings[100];           // profile strings
   OHANDLE rohInfFiles[100];           // .inf file names
   OHANDLE ohSearchPath;
   OHANDLE ohInf, ohOld = 0;
   INF_NODE_TAG InfObject;
   char    *pStr[1];

   register  c;
   int       iNext;
   int       choice;
   int       Oem_Choice;
   char      szInfFile[MAX_FILE_SPEC];

   unsigned  *puFlagsPtr = NULL;

   /* Save the old default .inf file.                              */
   ohInf = ohOld = GetDefaultInfObject();


   // Get all the device description strings from setup.inf.
   // NULL .inf file name signifies the default .inf file, setup.inf.
   // NULL description string list base means don't remove duplicates.
   if (! (iNext = fnGetAllInformation(szSect, NULL, cDescriptions,
                                      cProfStrings, rohInfFiles, ohInf,
                                      Func_ID)))
   {
      fnPaintErrorText(EmptyOEMInf, NULL, NON_FATAL, ExitOpt, EnterOpt, 0);
      return(uNewChoice);
   }

   if (OEMChoice)
   {
      /* Munge through all the oem*.inf files, and add an OEM choice.
       *
       * If we were asked to give an OEM choice, then we also munge through
       * all the other oem*.inf files in the user's Windows (network) or
       * System (non-network) directory.  Use bIsNetSetup to decide where to
       * look.
       */

      /* Where should we be looking for the .inf file?              */

      ohSearchPath = bIsNetSetup ? gohSetupPath : gohSetupSystemPath;

      /* Create objects for each oem*.inf file in our directory.
       * N.b. : This function just adds objects, doesn't open files.
       */
      AddAllOEMToList(ohSearchPath);

      /* Setup.inf always is first inf object - so begin with next  */
      ohInf = GLGetNextObject(GetInfListHandle(),gohSetupInf);

      /* Process all the oem*.inf files, included in our list       */
      while (ohInf)
      {

         /* Get inf object in order to extract some info about it   */
         AssertE(OBJECT2INF(ohInf,(LPSTR)&InfObject));
         strcpy(szInfFile,InfObject.szInfFileName);
         strupr(szInfFile);

#if 0

         /* Special hack for MMSETUP.INF - we want to avoid getting info
          * from it unless we are looking into display drivers
          */
         if ( ( stricmp(szInfFile,MMSETUP_INF) == 0 ) &&
              ( Func_ID != NEW_DISP ) )
            continue;

#endif

         if ( !SetDefaultInfObject(ohInf) )
         {  /* Can't read this .INF file! or out of memory!         */

            pStr[0] = szInfFile;
            fnPaintErrorText(OEMInfOpenFailure, pStr, NON_FATAL,
                             ExitOpt, EnterOpt, 0);
         }
         else
            // Munge through this .inf file.
            iNext += fnGetAllInformation(szSect, cDescriptions,
                                      &(cDescriptions[iNext]),
                                      &(cProfStrings[iNext]),
                                      &(rohInfFiles[iNext]),ohInf,
                                      Func_ID);

         ohInf = GLGetNextObject(GetInfListHandle(),ohInf);
      }

      /* Initialize the "Other OEM provided disk" option.      */
      cDescriptions[iNext] = fnStralloc(MAX_INF_LINE_LEN);

      switch(Func_ID)
      {
         case NEW_NET:
            strcpy(cDescriptions[iNext], OEM_Net_Description);
            break;

         case NEW_LANG:
            strcpy(cDescriptions[iNext], OEM_Lang_Description);
            break;

         default:
            strcpy(cDescriptions[iNext], OEM_Description);
            break;
      }

      Oem_Choice = iNext;
      cDescriptions[iNext + 1] = NULL;    // Terminate list of choices.

      // Restore the old default .inf file.
      SetDefaultInfObject(ohOld);
   }
   else
   {
      // No OEM choice.

      Oem_Choice = -1;
      cDescriptions[iNext] = NULL;        // Terminate list of choices.
   }

   /* Now sort created lists to get better looking     */
   Sort3Lists(cDescriptions,cProfStrings,rohInfFiles,iNext);

   CLEARSCREEN(STDWINDOWCOLOR);           // Clear screen.

   /*
    * Now we are looping , while user requests changes in GI
    * and until he will hit ENTER or F3
    */

   do
   {
      // Present options.
      choice = fnChooseOption(Choice_Text, szDevStrings, Help, cDescriptions,
                              EscOpt);
      CLRSTDFOOTER(STDFOOTERCOLOR);
      if (choice == F3)
      {
         if (gbIsMaint)
            fnFinished();
         else
            fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, ExitOpt,
                             EnterOpt, 0);
      }
      else if (choice == ESC_KEY)
         break;
      else if (choice == Oem_Choice)
      {
         if (fnSelectThirdPartyDriver(Func_ID, pGI))
            uNewChoice = Func_ID;
         break;
      }
      else
      {
         /*
          *  Select a different driver from existed list.
          *  our actions in this case :
          *   - reset current .inf object;
          *   - set reference to associated .inf object;
          *   - if .inf object differenbt from main - set OEM flag;
          *   - fill GI structure with needed info for selected driver;
          */

         ohOld = (ohInf = rohInfFiles[choice]) ? SetDefaultInfObject(ohInf) : 0;

         switch(Func_ID)
         {
            case NEW_KEYB:
               pGI->Keyboard.ohInfFile = ohInf;
               fnGetKeyTypeInf(cProfStrings[choice], &pGI->Keyboard, NULL);
               puFlagsPtr = &pGI->Keyboard.uFlags;
               break;

            case NEW_MOUSE:
               pGI->Mouse.ohInfFile = ohInf;
               fnGetMouseFiles(cProfStrings[choice], &pGI->Mouse);
               puFlagsPtr = &pGI->Mouse.uFlags;
               break;

            case NEW_NET:
               pGI->Network.ohInfFile = ohInf;
               fnGetNetFiles(cProfStrings[choice], &pGI->Network);
               puFlagsPtr = &pGI->Network.uFlags;
               break;

            case NEW_DISP:
               pGI->Display.ohInfFile = ohInf;
               fnUpdateDisplayFiles(cProfStrings[choice], &pGI->Display);
               puFlagsPtr =&pGI->Display.uFlags;
               break;

            case NEW_CODEPAGE:
               fnUpdateCodepageFiles(cProfStrings[choice], &pGI->Display);
               break;

            case NEW_LANG:
               pGI->Language.ohInfFile = ohInf;
               ID.Country = 0;
               puFlagsPtr =&pGI->Language.uFlags;
               fnGetInfStrings(cProfStrings[choice], szSect,
                               pGI->Language.LangDLL.szDesc,
                               pGI->Language.LangDLL.szFile, 1, 2);

               /* Now remember the language itself */
               MyLstrcpyn(pGI->Language.szLang,cProfStrings[choice],MAX_LANG_LEN);
               break;

            case NEW_DLL:
               pGI->Language.ohInfFile = ohInf;
               puFlagsPtr =&pGI->Language.uFlags;
               fnGetInfStrings(cProfStrings[choice], szSect,
                               pGI->Keyboard.Dll.szDesc,
                               pGI->Keyboard.Dll.szFile, 1, 2);
               break;
         }

         /* Correct flag field if OEM selection was made      */

         if ( puFlagsPtr )
         {
            *puFlagsPtr &= ~UPG_OEM_PRESERVED;

            if ( ohInf != gohSetupInf )
               *puFlagsPtr |= UPG_OEM_DRIVER;
            else
               *puFlagsPtr &= ~UPG_OEM_DRIVER;
         }

         /* Restore default inf object                        */
         if ( ohOld )
            SetDefaultInfObject(ohOld);

         uNewChoice = Func_ID;
         break;

      } /* End else if choice */

   } while (TRUE);

   for (c = 0; c < iNext; c++)
   {
      // Free memory allocated for description strings.
      free(cDescriptions[c]);

      // Free memory allocated for profile strings.
      free(cProfStrings[c]);
   }

   // Free OEM choice.
   if (OEMChoice)
      free(cDescriptions[iNext]);

   return(uNewChoice);
}  /* End proc ChooseAltDevice */

/*
 * Sort3Lists
 * ----------
 *
 * Sorts 3 parallel lists ( char *, char *, int ) by first character
 * Last parameter consists of number of entries > 0.
 *
 * Employs simplest sorting methof of direct insertions
 * The size of the list is typically so small that quick sort will only
 * introduce more overhead.
 *
 */
static void Sort3Lists(char *cDescriptions[], char *cProfStrings[],
                       int rohInfFiles[], int iTotal)
{
   int i , iSave, j;
   char *pSaveD, *pSaveP;

   for ( i = 1 ; i < iTotal ; i++)
   {
     j = i - 1 ;
     pSaveD = cDescriptions[i];
     pSaveP = cProfStrings[i];
     iSave = rohInfFiles[i];

     while ( j >= 0 && strcmpi(pSaveD, cDescriptions[j]) < 0 )
     {
       cDescriptions[j+1] = cDescriptions[j];
       cProfStrings[j+1]  = cProfStrings[j];
       rohInfFiles[j+1]   = rohInfFiles[j];

       j--;

     }
     j++;

     cDescriptions[j] = pSaveD;
     cProfStrings[j]  = pSaveP;
     rohInfFiles[j]   = iSave;
   }

   return;
}

/* int fnGetCodepage(char *CPbuff);
 *
 * Function will return Codepage information in both integer and string form.
 *
 * ENTRY: CPbuff - Pointer to buffer of sufficent size to hold the code page
 *                 string. 4 chars min.
 *
 * EXIT: int - function returns an integer value code page.
 *
 */
int fnGetCodepage(CPbuff)
char *CPbuff;
{
   int CodePage;

   if ((_osmajor > 3 || (_osmajor == 3 && _osminor >= 30)))
   {
      CodePage = GetCodePage();
      if (CodePage != -1)
         itoa(CodePage, CPbuff, 10);                 /* Convert CP to string. */
      else
      {
         infLookup(DEFXLAT, CPbuff,MAX_INF_LINE_LEN); /* Else, get default codepage info. */
         CodePage = atoi(CPbuff);
      }
   }
   else
   {
      infLookup(DEFXLAT, CPbuff,MAX_INF_LINE_LEN);   /* Else, get default codepage info. */
      CodePage = atoi(CPbuff);
   }

   return(CodePage);
}
