/*
 * dsumaint.c new functions needed for dos portion of win3.0 setup utility.
 * These function check the system requirements for win 3.0
 *
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * March 6, 1989
 *
 * Description
 *
 * Use
 *
 * Special Information
 *
 * Modification History
 *  3/6/89, Mike Colee initial cut
 */

#include <sys\types.h>
#include <sys\stat.h>
#include <stdlib.h>
#include <fcntl.h>
#include <io.h>
#include <dos.h>
#include <string.h>
#include <process.h>
#include <errno.h>
#include <stdio.h>
//#include <direct.h>
#include "hw_asm_c.inc"
#include "dsu_hdr.h" // standard header for DOS portion of setup
#include "sustring.h"

/* Prototype for imported function                 */
BOOL fnTranslateName(PINF , char *, BOOL);

/* Functions resolved here that are only used here */

void fnReturnDescriptionStrings(PSYSINFTYPE, char**);
void fnWriteConfig(char *, BOOL);
BOOL fnChangeEGA_sys(char *, char *, BOOL *);
BOOL WarnAboutCodepageMismatch(PDISPLAYTYPE);
void fnDescFromFilename(char*, char*, char*);

/* long fnGetWinver(char *szPath);
 *
 * Function will look for winver.exe at the location pointed to by szPath.
 * if winver.exe is found, it's version information will be extracted and
 * returned.
 *
 * ENTRY: szPath - Pointer to path where winver search will take place.
 *
 * EXIT: long - hibyte of loword = Minor ver.
 *              lobyte of loword = Major ver.
 *              hiword           = Debug vs Retail/type info word.
 *
 *     on failure to find, open, or read winver.exe return value will be 0.
 *
 * Current info contained in the debug vs Retail/type word:
 *
 *              0  - Debug version.
 *              1  - Retail version.
 *             'A' - 3.00a Release version.
 *             'Z' - Application Enabler or Demo version of windows.
 *
 */
long fnGetWinver(szPath)
char    *szPath;
{
   int        hWinver;                 // Storage for file handle.
   char       cReadbuf[4];             // File read buffer.
   char       szBuf[MAXFILESPECLEN];   // Temp path construction area.
   long       *plResult;

   strcpy(cReadbuf,"   ");
   plResult = (long*)cReadbuf;
   strcpy(szBuf,szPath);
   catpath(szBuf,gszWinVer);           // stick on name of winver.exe.
   if ((hWinver = FOPEN(szBuf)) == -1)
      return 0L;                       // winver.exe does not exist.
   else {

      /* The 512 + 3 gets me past the exeheader and the long jump so that  */
      /* I can get to the binary winver bytes. These bytes are gauranteed  */
      /* to be at the location specified above, (past DOS exehdr and JMP). */

      /* DW   XXXX  Windows version     LOBYTE = major version  */
      /*                                HIBYTE = minor version  */

      if ( FSEEK(hWinver,(512+3),SEEK_SET) == (512+3) ) {
         if ( FREAD(hWinver,cReadbuf,4) != 4 )
            strcpy(cReadbuf,"   ");
      }
   }
   FCLOSE(hWinver);    // Close winver.exe
   return *plResult;   // Return long value.
}

/* void fnMaintain(void);
 *
 * Allows user to choose a new display, keyboard, mouse, machine, language
 * DLL, Keyboard type or Network driver.
 *
 * ENTRY: None.
 *
 * EXIT: None.
 *
 *
 */
void fnMaintain(void)
{
   int      i;
   int      choice = -1;
   int      last;
   char     *szSysDesc[MM_NUM_DESC_STRS + 1];
   char     szCwd_buffer[MAXPATHLEN];
   char     szRoot[MAXPATHLEN];
   BOOL     bFoundBootDrive;
   char     szRHS[MAX_INF_LINE_LEN];
   unsigned StatusSysIni = 0;
   unsigned StatusConfig = 0;

   gbIsMaint = TRUE;
   DosCwd(szCwd_buffer);               /* Check to see if we're going to */
   catpath(szCwd_buffer,GPSZSYS);      /* maintain a net setup or not.  */
   if (DosChDir(szCwd_buffer)) {
      /*
       *  Now, if were maintaining a net setup we need to update szDiskPath and
       *  gohSetupPath to point to CWD since this is the local setup were going
       *  to be maintaining.
       */
      fnTruncFN(szCwd_buffer);
      strcpy(szSetupPath,szCwd_buffer);
      GLDeleteObject(glhPathList,gohSetupPath);             // Delete old SetupPath obj.
      gohSetupPath = GLAddObject(glhPathList,szSetupPath);  // Add new SetupPath obj.
      bIsNetSetup = TRUE;
   }
   else {
      bIsNetSetup = FALSE;
      fnTruncFN(szCwd_buffer);            /* Change back to setup root dir. */
   }

   DosChDir(szCwd_buffer);

   for (i = 0; i <= MM_NUM_DESC_STRS; i++)
      szSysDesc[i] = fnStralloc(MAX_DESC_LEN);

   last = MM_OK_DESC_POS;                 /* (exit choice) */
   szSysDesc[MM_NUM_DESC_STRS] = NULL;    /* Tie off string list. */

   /* Get description strings for all info to be displayed. */

   fnReturnDescriptionStrings(&GI, szSysDesc);

   // ##### BEGIN_HACK #######

   /* Facelift hack - change profile for DISPLAY.DRV if facelift active */
   fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI, GI.Display.Drv.szProf, szRHS);
   if (stricmp(FileName(szRHS), GPSZFLFILE) == 0)
      GI.Display.Drv.szProf = GPSZFLPROF;

   /* ATM hack - change profile for SYSTEM.DRV if ATM installed */
   fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI, GI.Machine.Sysdrv.szProf, szRHS);
   if (stricmp(FileName(szRHS),GPSZATMFILE) == 0)
      GI.Machine.Sysdrv.szProf = GPSZATMPROF;

   // ###### END_HACK ########

   /* Fill in GI's codepage information fields. */
   ReadOEMFontSettings(&GI.Display);

   /* Now, Display the system information and allow changes */

   while (choice != last && choice != F3)
   {

CHOOSE_AGAIN:

      CLEARSCREEN(STDWINDOWCOLOR);
      choice = fnChooseOption(MaintScreen, NULL, MaintModeHelp, szSysDesc,
                              NULL);
      CLRSTDFOOTER(STDFOOTERCOLOR);
      switch (choice)
      {
         case MM_MACHINE_POS:
            StatusSysIni |= fnChooseAltMachine(&GI, OEM_CHOICE);
            strcpy(szSysDesc[MM_MACHINE_DESC_POS], GI.Machine.Sysdrv.szDesc);
            //
            // because of detection override possibility, we need
            // to update display, keyboard and mouse description
            // strings as well as machine description string
            //
            strcpy(szSysDesc[MM_DISP_DESC_POS], GI.Display.Drv.szDesc);
            strcpy(szSysDesc[MM_MOUSE_DESC_POS], GI.Mouse.Drv.szDesc);
            strcpy(szSysDesc[MM_KEYB_DESC_POS], GI.Keyboard.szDrvdesc);
            break;

         case MM_DISPLAY_POS:
            StatusSysIni |= fnChooseAltDevice(&GI, Display_choice,
                                              Device_Choice,
                                              MaintDeviceHelp, NEW_DISP,
                                              GPSZDISPLAY_SECT, OEM_CHOICE);
            strcpy(szSysDesc[MM_DISP_DESC_POS], GI.Display.Drv.szDesc);
            break;

         case MM_MOUSE_POS:
            StatusSysIni |= fnChooseAltDevice(&GI, Mouse_choice,
                                              Device_Choice,
                                              MaintMouseHelp, NEW_MOUSE,
                                              MOUSE_SECT, OEM_CHOICE);
            strcpy(szSysDesc[MM_MOUSE_DESC_POS], GI.Mouse.Drv.szDesc);
            break;

         case MM_KEYB_POS:
            StatusSysIni |= fnChooseAltDevice(&GI, Keyb_choice,
                                              Device_Choice,
                                              MaintDeviceHelp, NEW_KEYB,
                                              GPSZKEYTYPE_SECT, OEM_CHOICE);
            strcpy(szSysDesc[MM_KEYB_DESC_POS], GI.Keyboard.szDrvdesc);
            break;

         case MM_LANG_POS:
            StatusSysIni |= fnChooseAltDevice(&GI, Lang_choice,
                                              Device_Choice,
                                              MaintDeviceHelp, NEW_LANG,
                                              LANGUAGE_SECT, OEM_CHOICE);
            strcpy(szSysDesc[MM_LANG_DESC_POS], GI.Language.LangDLL.szDesc);
            break;

         case MM_CP_POS:
            StatusSysIni |= fnChooseAltDevice(&GI, Codepage_choice,
                                              Codepage_Choice_Screen,
                                              CodepageHelp, NEW_CODEPAGE,
                                              GPSZCODEPAGE_SECT, NO_OEM);
            strcpy(szSysDesc[MM_CP_DESC_POS], GI.Display.WOAfon.szDesc);
            break;

         case MM_NET_POS:
            StatusSysIni |= fnChooseAltDevice(&GI, Net_choice,
                                              Net_Computer_Choice,
                                              Net_Computer_Help, NEW_NET,
                                              NETWORK_SECT, OEM_CHOICE);
            strcpy(szSysDesc[MM_NET_DESC_POS], GI.Network.Drv.szDesc);
            break;

         case MM_KEYBDLL_POS:
            StatusSysIni |= fnChooseAltDevice(&GI, Dll_choice,
                                              Device_Choice,
                                              MaintDeviceHelp, NEW_DLL,
                                              GPSZKEYBOARD_TABLES_SECT, OEM_CHOICE);
            strcpy(szSysDesc[MM_KEYBDLL_DESC_POS], GI.Keyboard.Dll.szDesc);
            break;

         default:
            break;
      }
   }

   /* Warn about mismatched codepages. */
   if (WarnAboutCodepageMismatch(&GI.Display))
      goto CHOOSE_AGAIN;

   // Have any changes been made without cancelling?
   if (StatusSysIni && choice != F3)
   {
      // Copy any files that may be needed.
      fnCopyFiles(&GI, &StatusSysIni);

      CLEARSCREEN(STDWINDOWCOLOR);

      // The display driver change is a special case.  If this happens, we
      // may or may not have to install ega.sys, depending upon the status of
      // szEgaSys.
      if ( (StatusSysIni & NEW_DISP) &&
           fnChangeEGA_sys(GI.Display.szEgasys, szRoot, &bFoundBootDrive) )
      {
         fnWriteConfig(szRoot, bFoundBootDrive);
         FreeAutoexecBuffer();
         FreeConfigBuffer();
      }

      if (! fnUpdateSysIni(StatusSysIni, &GI))
      {  
         char *sptr = SERR_021;
         fnPaintErrorText(SysIniErr, &sptr, FATAL, ExitOpt, 0);
      }

      // do lanman hacks...
      fnFinalLanmanActions();
   }

   // Free temporarily allocated memory.
   for (i = 0; i <= MM_NUM_DESC_STRS; i++)
      free(szSysDesc[i]);

   /* Exit Setup if requested. */
   if (choice == F3)
      fnFinished();
}

/* void fnReturnDescriptionStrings(PSYSINFTYPE pGI, char** szDesc);
 *
 * Function will return description strings for: machine, display, mouse,
 * keyboard type, language driver, network, and keyboard DLL.
 *
 * ENTRY: pGI - Pointer to Global information structure. Needed because we
 *              need profile string information in order to lookup
 *              description strings from system.ini
 *
 *        szDesc - Pointer to string array. This is where the description
 *                 strings will be saved too.
 *
 * EXIT: None.
 *
 * CALLS: fnGetSysIniDescString(), fnDescFromFilename()
 *
 */
void fnReturnDescriptionStrings(pGI, szDesc)
PSYSINFTYPE  pGI;
char**       szDesc;
{
   char     szTmpBuff[MAX_INF_LINE_LEN];
   char     szDescBuf[MAX_INF_LINE_LEN];


   /* Now get needed information from system.ini */

   fnGetSysIniDescString(szDesc[MM_MACHINE_DESC_POS],pGI->Machine.Sysdrv.szDProf);
   fnGetSysIniDescString(szDesc[MM_DISP_DESC_POS],pGI->Display.Drv.szDProf);
   fnGetSysIniDescString(szDesc[MM_MOUSE_DESC_POS],pGI->Mouse.Drv.szDProf);
   fnGetSysIniDescString(szDesc[MM_KEYB_DESC_POS],pGI->Keyboard.szDescprof);
   fnGetSysIniDescString(szDesc[MM_LANG_DESC_POS],pGI->Language.LangDLL.szDProf);
   fnGetSysIniDescString(szDesc[MM_CP_DESC_POS],pGI->Display.WOAfon.szDProf);
   fnGetSysIniDescString(szDesc[MM_NET_DESC_POS],pGI->Network.Drv.szDProf);

   fnGetIniRHS(GPSZSYSINI,"keyboard",pGI->Keyboard.Dll.szDProf,szTmpBuff);
   strcpy(szDescBuf,szTmpBuff);

   fnDescFromFilename(szDescBuf,szTmpBuff,GPSZKEYBOARD_TABLES_SECT);
   strcpy(szDesc[MM_KEYBDLL_DESC_POS],szDescBuf);

   strcpy(szDesc[MM_OK_DESC_POS],szAcceptconfig);

   /* Lastly, I need to put the description strings into the GI structure
      because if a user chooses to change a driver, then chooses not to
      change the driver by hitting the esc key in the "choose driver" list
      box the .szDesc string will be copied into the array of strings which
      would cause a blank line to be displayed. */

   strcpy(pGI->Machine.Sysdrv.szDesc,szDesc[MM_MACHINE_DESC_POS]);
   strcpy(pGI->Display.Drv.szDesc ,szDesc[MM_DISP_DESC_POS]);
   strcpy(pGI->Mouse.Drv.szDesc,szDesc[MM_MOUSE_DESC_POS]);
   strcpy(pGI->Keyboard.szDrvdesc,szDesc[MM_KEYB_DESC_POS]);
   strcpy(pGI->Language.LangDLL.szDesc,szDesc[MM_LANG_DESC_POS]);
   strcpy(pGI->Display.WOAfon.szDesc,szDesc[MM_CP_DESC_POS]);
   strcpy(pGI->Network.Drv.szDesc,szDesc[MM_NET_DESC_POS]);
   strcpy(pGI->Keyboard.Dll.szDesc,szDesc[MM_KEYBDLL_DESC_POS]);
}

/* void fnDescFromFilename(char *szDescBuf,char *szProfileStr,char *szSect);
 *
 * Function will return a description string for a given filename. To do
 * this we first use the profile string index to get the name of the profile
 * string. Next, using the profile string, we get the filename from
 * system.ini, finaly, we look into setup.inf to get the description string
 * for that file name.
 *
 * ENTRY: szDescBuf  - Buffer, this is where the description string
 *                     will be placed.
 *        szFileName - File Name.
 *        szSect     - Setup.inf section string.
 *
 * EXIT: szDescBuf will be filled with the description string.
 *
 */
void fnDescFromFilename(szDescBuf,szSearchFileName,szSect)
char *szDescBuf;
char *szSearchFileName;
char *szSect;
{
   PINF pinfSectP;
   char *pStr;
   char *szFN;
   char szFileName[MAX_INF_LINE_LEN];

   pStr = FileName(szSearchFileName);

   pinfSectP = infFindSection(NULL, szSect);
   infParseField(pinfSectP, GENERAL_DRIVER_FIELD, szFileName,sizeof(FILESPEC));

   /* Now, run through the list and find the one with the correct
    * (matching) filename so we can grab the description string. */

   while (pinfSectP)
   {
      if (szFileName[1] == ':' && !IsDBCSLeadByte(*szFileName) && szFileName[0])
         szFN = szFileName + 2;
      else
         szFN = szFileName;
      if (! strcmpi(szFN, pStr))
      {
         infParseField(pinfSectP, GENERAL_DESCRIPTION_FIELD, szDescBuf,MAX_DESC_LEN);
         break;
      }

      pinfSectP = infNextLine(pinfSectP);
      infParseField(pinfSectP, GENERAL_DRIVER_FIELD, szFileName,sizeof(FILESPEC));
   }
}

/* void fnGetSysIniDescString(char *szDesc, char *szDescProf);
 *
 * Function will return a description string in the buffer provided (szDesc)
 * given a description profile string. Description strings are read from the
 * system.ini file.
 *
 * ENTRY: szDesc - Pointer to buffer in which description string will be
 *                 returned.
 *
 *        szDescProf - Pointer to profile string used to lookup description
 *                     string.
 *
 * EXIT:  BOOL - TRUE if description string found.  FALSE if not.
 *
 * CALLS: fnIniEdit()
 *
 */
BOOL fnGetSysIniDescString(szDesc,szDescProf)
char *szDesc;
char *szDescProf;
{
   char pTmpBuf[MAX_INF_LINE_LEN];  /* temp storage for strings    */
   char *pDescStr;                  /* point past profile string = */

   strcpy(pTmpBuf, szDescProf);

   if (! fnIniEdit(GPSZSYSINI, GPSZBOOT_DESC_INI, RETURN, pTmpBuf))
   {
      if (! fnIniEdit(GPSZSYSINI, BOOT_SECT_INI, RETURN, pTmpBuf))
      {
         strcpy(szDesc, szDescProf);
         return(FALSE);
      }
   }

   pDescStr = pTmpBuf;
   while (*pDescStr != '=')               /* point past profile = str */
      pDescStr = OFFSET(AnsiNext(pDescStr));

   strcpy(szDesc, pDescStr + 1);
   return(TRUE);
}

/*
 * BOOL WarnAboutCodepageMismatch(PDISPLAYTYPE pDisplay);
 *
 * Warn the user about a possible mismatch between the current DOS codepage
 * and the codepage they have selected for Windows.
 *
 * ENTRY:   szDisplay - Pointer to display information structure.
 *
 * EXIT:    BOOL - TRUE if there is a codepage mismatch and the user wants to
 *                 change their codepage selection.  FALSE if the codepages
 *                 match, or the user does not wish to change their codepage
 *                 selection.
 */
BOOL WarnAboutCodepageMismatch(PDISPLAYTYPE pDisplay)
{
   unsigned iKey;
   char szDOSCodepage[MAX_INF_LINE_LEN];
   char *rgpszCodepages[2];

   /* Get current DOS codepage. */
   fnGetCodepage(szDOSCodepage);

   /* Does the user's codepage selection match the current DOS codepage? */
   if (! strcmpi(pDisplay->szCodepage, szDOSCodepage))
      /* Yes.  No mismatch. */
      return(FALSE);

   /* Ask the user if they wish to change their codepage selection. */

   rgpszCodepages[0] = szDOSCodepage;
   rgpszCodepages[1] = pDisplay->szCodepage;

   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawInfoText(CodepageMismatch, rgpszCodepages, &StdColors);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR, EnterOpt, ExitOpt, HelpOpt,
                        NULL);

   fnFlushKeys();

   iKey = fnMyGetc();

   while (TRUE)
   {
      if (iKey == ENTER)
         return(TRUE);
      else if (iKey == F3)
         return(FALSE);
      else if (iKey == F1)
         fnHelp(CodepageHelp, Codepage_choice);

      iKey = fnMyGetc();
   }
}

/* fnChangeEGA_sys
 *
 * ENTRY:  pszEgasys - pointer to string that will either be NULL or will
 *                    point to an EGA.SYS driver name.
 *
 * EXIT: BOOL - Returns TRUE is we added ega.sys to config.sys, false
 *              otherwise.
 * CALLS: None.
 *
 */
BOOL fnChangeEGA_sys(char *pszEgasys, char *pszRoot, BOOL *pbFoundBootDrive)
{
   char  szConfigLine[MAXPATHLEN];
   BOOL  bEgaSysPresent = FALSE;
   BOOL  bConfigPresent;

   /* OpenBootFiles will only return FALSE if there is no config.sys file
      present and it cannot create one in memory. */
   bConfigPresent = OpenBootFiles();

   /* We need this call to determine if we can find the boot drive.
      If we are unable to locate the boot drive, fnGetFilePath will return
      TRUE and will insert the Windows directory into pszRoot.
      */
   *pbFoundBootDrive = !fnGetFilePath(pszRoot, NULL);

   /* Get current status of EGA.SYS usage? */
   if ( bConfigPresent &&
        ConfigFindRemove(EGASYS, szConfigLine, CFR_FIND) )
      bEgaSysPresent = TRUE;

#pragma message ("Why are we looking for *pszEgaSys == OEM_ID ????")

   /* Now do we need to change config.sys? */
   if ( *pszEgasys == OEM_ID && pszEgasys[1] == ':' )
      return FALSE;

   /* If we need to install EGA.SYS and it is not present in Config.sys
      we will add it.  If EGA.SYS is present in config.sys and we need
      to remove it we will.
      */
   if ( (*pszEgasys && !bEgaSysPresent) || (!*pszEgasys && bEgaSysPresent) )
   {
      if ( bEgaSysPresent )
         ConfigFindRemove(EGASYS, NULL, CFR_REMOVE);
      else
      {
         if ( !bConfigPresent )
         {
            fnPaintErrorText(ModifyConfigErr,NULL,NON_FATAL,
                             ExitOpt,EnterOpt,0);
            return FALSE;
         }
         else
         {
            /* pszEgasys may be defined w/ a logical disk. E.g. "2:ega.sys" */
            if ( pszEgasys[1] == ':' )
               ModifyDeviceEntry(EGASYS, pszEgasys+2, NULL, NULL, CM_EGASYS);
            else
               ModifyDeviceEntry(EGASYS, pszEgasys, NULL, NULL, CM_EGASYS);
         }
      }
      /* We have modified Config.sys if we get to here. */
      return TRUE;
   }
   /* return FALSE to indicate that we have not modified config.sys. */
   return FALSE;
}

/* fnWriteConfig
 *
 * Function presents a text seceen explaning options for saving changes
 * to config.sys file. User then selects option and config will be
 * processed accordingly.
 *
 * ENTRY: pszConfigSys: contains path frome where ConfigSys was open.
 *                      We will use this path to construct a name for
 *                      writing config.win or config.old.
 *
 */
void fnWriteConfig(char *pszConfig, BOOL bFoundBootDrive)
{
   int      choice;
   unsigned uRet;


choose_again:
   if ( bFoundBootDrive )
      choice = fnChooseOption(WriteConfig,NULL,SystemInfHelp,
                              ConfigSys_choices,NULL);
   else
      choice = WRITE_CONFIG_WIN;

   switch (choice)
   {
      case WRITE_CONFIG_SYS:
         catpath(pszConfig, CONFIG_OLD);
         GetUnusedName(pszConfig, pszConfig);

         uRet = UpdateBootFile(pszConfig, DO_CONFIG, UPDATE_ORIGINAL);

         if ( uRet == UBF_ERROR_READONLY )
            fnPaintErrorText(ModifyConfigROErr, &pszConfig, NON_FATAL,
                             EnterOpt, 0);
         else
            fnPaintErrorText(ModifyConfigOK, &pszConfig, NON_FATAL,
                             EnterOpt, 0);
         break;

      case WRITE_CONFIG_WIN:
         strcpy(pszConfig, szSetupPath);

         if ( bFoundBootDrive )
            catpath(pszConfig, CONFIG_WIN);
         else
            catpath(pszConfig, CONFIG_SYS);

         GetUnusedName(pszConfig, pszConfig);
         UpdateBootFile(pszConfig, DO_CONFIG, WRITE_ALTERNATE);
         fnPaintErrorText(ModifyConfigAltOK, &pszConfig, NON_FATAL,
                          EnterOpt, 0);
         break;

      case WRITE_CONFIG_NONE:
         FreeAutoexecBuffer();
         FreeConfigBuffer();
         break;

      case F3:
         fnPaintErrorText(MaintExit,NULL,NON_FATAL,ExitOpt,EnterOpt,0);
         goto choose_again;
   }
}

/* BOOL fnUpdateSysIni(unsigned uStatus, PSYSINFTYPE  pGI);
 *
 * ENTRY:    uStatus - bit field will identify any of five conditions. The
 *                     conditions are:
 *
 *                       NEW_DISP
 *                       NEW_MOUSE
 *                       NEW_KEYB
 *                       NEW_NET
 *                       NEW_LANG
 *
 *                     These are the five possible areas in system.ini that
 *                     may or my not need to be updated.
 *
 *           pGI - Pointer to Global information structure. Contains all info
 *                 specific to installing windows on any particular machine.
 *
 * EXIT:     function returns Boolean status as to sucess or failure of the
 *           update process.
 *
 * CALLS:    fnUpdateSysIniLines(); To update individual system.ini lines.
 *
 *
 */
BOOL fnUpdateSysIni(uStatus, pGI)
unsigned      uStatus;
PSYSINFTYPE   pGI;
{
   char      szTmpBuff[256];
   char      szTmpSrc[MAXPATHLEN];
   BOOL      bRetVal = TRUE;

#if 0
   char      *pCurrent;
   char      szProfList[32][MAX_NAME_LENGTH];
   char      szSpec[MAX_INF_LINE_LEN];
#endif

   if ( gbIsMaint ) {
      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,ExitOpt,NULL); /* exit Option */
      fnDrawInfoText(WaitForMaint,NULL,&StdColors);
   }
   if ( uStatus & NEW_DISP ) {
      if (! fnUpdDisplay(&pGI->Display) ) // Go update display.
         return FALSE;
   }
   if ( uStatus & NEW_CODEPAGE ) {
      if (! fnUpdCodepage(&pGI->Display) )   // Go update codepage.
         return FALSE;
   }
   if ( uStatus & NEW_MACHINE ) {
      if (! fnUpdMachine(&pGI->Machine) )    // Go update machine.
         return FALSE;
   }
   if ( uStatus & NEW_LANG ) {
      if (! fnUpdLanguage(&pGI->Language) )  // Go update language.
         return FALSE;
   }
   if ( uStatus & NEW_DLL ) {                // Stay here and update Keyb DLL.
      if (!fnUpdSysIniLine(GPSZKEYB_SECT_INI,pGI->Keyboard.Dll.szProf,pGI->Keyboard.Dll.szFile,STRIP))
         return FALSE;
   }
   if ( uStatus & NEW_NET ) {
      if (! fnUpdNetwork(&pGI->Network) )   // Go update network.
         return FALSE;
   }
   if ( uStatus & NEW_MOUSE ) {
      if (! fnUpdMouse(&pGI->Mouse) )       // Go update mouse.
         return FALSE;
   }
   if ( uStatus & NEW_KEYB ) {
      if (! fnUpdKeyboard(&pGI->Keyboard) ) // Go update keyboard.
         return FALSE;
   }
   if ( gbIsMaint ) {   // Only do this if were in maintain mode dude !
      if ( uStatus & NEW_DISP ) {
         if ( bIsNetSetup )
            GLGetObject(glhPathList,gohDiskPath,szTmpSrc);
         else
            GLGetObject(glhPathList,gohSetupSystemPath,szTmpSrc);

         GLGetObject(glhPathList,gohSetupPath,szTmpBuff);  // Location of win.com
         catpath(szTmpBuff,gszWinCom);
         DosDelete(szTmpBuff);                             // Delete old win.com.

         fnBuildWinCom(pGI->Display.szLogocode,pGI->Display.szLogodata,szTmpSrc,gszWinCom);
      }
   }

   // Add CLD fix-up VxD to system.ini if the user has a CD ROM driver
   // installed.

   if ((uStatus & NEW_SETUP) && IsCDROMDriverInstalled())
   {
      fnConstructSysIniLine(szTmpBuff, SYSINF_DEVICE, LANMAN10VXD, TRUE);
      if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, RETURN, szTmpBuff))
      {
         if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, ADD, szTmpBuff))
            return(FALSE);
      }
   }

   // Add FastDisk VxD if the system's hard drives can support it.

   if ((uStatus & NEW_SETUP) && ID.HardDisk == HD_WDCTRL)
   {

      strcpy(szTmpBuff,ENABLEWDCTRLNAME);
      if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, RETURN, szTmpBuff))
      {
         fnConstructSysIniLine(szTmpBuff, SYSINF_DEVICE, WDCTRLNAME, TRUE);
         if (fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, RETURN, szTmpBuff))
         {
            fnConstructSysIniLine(szTmpBuff, ENABLEWDCTRLNAME, SZON, TRUE);
            if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, ADD, szTmpBuff))
               return(FALSE);
         }
         else
         {
            /* Add DEVICE=*WDCTRL */
            if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, ADD, szTmpBuff))
               return(FALSE);

            fnConstructSysIniLine(szTmpBuff, SYSINF_DEVICE, INT13NAME, TRUE);
            if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, RETURN, szTmpBuff))
               if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, ADD, szTmpBuff))
                  return(FALSE);

            fnConstructSysIniLine(szTmpBuff, ENABLEWDCTRLNAME, SZOFF, TRUE);
            if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, RETURN, szTmpBuff))
               if (! fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, ADD, szTmpBuff))
                  return(FALSE);
         }
      }
   }

   // Last but not least. Special case for SHELL line in system.ini but only
   // do this if were doing a first time install.

   /* Special case situations will be handled here. See func for details */

   if ( uStatus & NEW_SETUP ) {
      fnSpecial_Processing();
      if (! fnUpdSysIniLine(BOOT_SECT_INI,SYSINF_SHELL,EXENAME,STRIP) )
         return FALSE;
   }



#if 0
   // I commented it out for beta VS

   //
   // Now because of performance considerations we want to have fully
   // qualified path for each entry in boot section of system.ini
   //

   fnIniEdit(GPSZSYSINI,BOOT_SECT_INI,PROF_LIST,szProfList[0]);

   for( pCurrent = szProfList[0]; *pCurrent ; pCurrent+=MAX_NAME_LENGTH)
    {
      // Take out whole line from file
      strcpy(szTmpBuff,pCurrent);
      if ( !fnIniEdit(GPSZSYSINI,BOOT_SECT_INI,RETURN,szTmpBuff) )
         continue;

      // Take out RHS from that line
      if ( !infParseField(szTmpBuff,1,szSpec,sizeof(szSpec)) )
         continue;
      strcpy(szTmpBuff,szSpec);

      // Check if path already presents - don't change it
      StripPathName(szTmpBuff);
      if ( *szTmpBuff )
         continue;

      // Try to find file at first in system subdir, then in win.
      strcpy(szTmpBuff,szSetupPath);
      catpath(szTmpBuff,GPSZSYS);
      catpath(szTmpBuff,szSpec);
      if ( !fnFindFile(szTmpBuff) )
       {
        strcpy(szTmpBuff,szSetupPath);
        catpath(szTmpBuff,szSpec);
        if ( !fnFindFile(szTmpBuff) )
         continue;
       }

      // Update entry in system.ini with found full path
      fnUpdSysIniLine(BOOT_SECT_INI,pCurrent,szTmpBuff,FALSE);
    }

#endif


   /* All that remains is to write the new system.ini file. We are now sure
      that it's ok to write out the new file because all the copy and .inf
      operations have been successful. */

   if (! fnIniEdit(GPSZSYSINI,NULL,WRITE,NULL) ) // Write out new system.ini
      return FALSE;

   if (! fnIniEdit(GPSZWININI,NULL,WRITE,NULL) ) // Write out new win.ini
      return FALSE;

   /* All is well if we made it this far ! */

   return TRUE;
}

/* void fnStripList(char *szFileList, char *szStripedBuff);
 *
 * This function is only called to strip the network and ebios VDD's. The
 * network and ebios VDD's are in a list form of, X:file1,X:file2,
 * X:file3,ect.
 *
 * ENTRY: szFileList - Pointer to list of files to be striped.
 *
 *        szStripedBuff - Pointer to buffer of sufficent size to hold
 *                        the list of copied filenames minus the logical
 *                        drive specifications.
 *
 * EXIT: None.
 *
 */
void fnStripList(szFileList,szStripedBuff)
char    *szFileList;
char    *szStripedBuff;
{

   char     *BeginPtr;
   unsigned uLen;

   BeginPtr = szFileList;     // Initialize pointer to first file.
   strcpy(szStripedBuff,"");  // Initialize stripped buffer.
   uLen = strlen(szFileList);

   while ( uLen ) {
      while ( *szFileList != ',' && *szFileList )
         {
         szFileList = OFFSET(AnsiNext(szFileList));
         --uLen;
         }

      *szFileList = '\0';                   // NULL where the comma was.
      if ( !IsDBCSLeadByte(*BeginPtr) && BeginPtr[1] == ':' )
         strcat(szStripedBuff,BeginPtr+2);
      else
         strcat(szStripedBuff,BeginPtr);

      if ( uLen ) {
         szFileList = OFFSET(AnsiNext(szFileList));
         --uLen;
         BeginPtr = szFileList;
         strcat(szStripedBuff,",");
      }
   }
}

/* fnGetOldAppFonts()
 *
 * Function will update system.ini with the appropiate winoldap font
 * entries for win386.
 *
 * Nb : We are doing some corrective work for OEMs who don't have section
 *      with WOA fonts in their .inf file.
 *      - Look for section with grabber name in current .inf object
 *      - If not found - translate this name and switch to setup.inf object
 *      - Look there for WOA section
 *      - If not found - look in setup.inf for VGA WOA section
 *
 * ENTRY: pDisplay - Pointer to display information structure.
 *
 * EXIT:  Returns boolean result indicating success or failure of function.
 */
BOOL fnGetOldAppFonts(PDISPLAYTYPE pDisplay)
{
   int     i = 0;
   int     iField;
   int     nCodepage;
   char    szOldAppFont[MAX_INF_LINE_LEN];
   char    szOldAppProf[MAX_INF_LINE_LEN];
   char    szSectName[MAX_PROF_LINE_LEN];
   char    *szFntPtr;
   char    *szProfPtr;
   PINF    pinfSectP;
   BOOL    bSwitched = FALSE, bRetVal = FALSE;
   OHANDLE ohInfCurrent = 0;

   /* Calculate field number based on codepage value. */
   nCodepage = atoi(pDisplay->szCodepage);

   /* Codepages 850, 861, and 865 use xxx850.FON, and codepages 437, 860, and
    * 863 use xxxWOA.FON.
    */
   if (nCodepage == 850 || nCodepage == 861 || nCodepage == 865)
      iField = 2;
   else
      iField = 1;

   /* Set a ponter to correct section name                      */
   strcpy(szSectName,FileName(pDisplay->szOldAppFontsSect));

   /*  Read .inf section with the list of oldapp fonts          */
   if (! (pinfSectP = infFindSection(NULL, szSectName)))
   {
      /* Try to go to setup.inf if possible , but before - translate grabber name */
      if (pDisplay->uFlags & UPG_OEM_DRIVER )
      {
         fnTranslateName(gPinf,szSectName,TRUE);

         bSwitched = TRUE;
         ohInfCurrent = SetDefaultInfObject(gohSetupInf);
         pinfSectP = infFindSection(gPinf,szSectName);
      }

      /* Now we tried correct section name in oemsetup.inf and setup.inf
         * and failed . We want to use VGA section name.
         * Nb: Notice that current inf object at this point should be setup.inf
         *    because even if it was OEMs - we switched already
         */
      if ( ! pinfSectP )
      {
         strcpy(szSectName,VGA_WOA_SECTION);
         pinfSectP = infFindSection(NULL,FileName(szSectName));
      }
   }

   if ( pinfSectP )
   {
      /* Get rid of any and all existing oldapp font entries in system.ini */
      while ( WOA_Prof_Strings[i] ) {
         fnIniEdit(GPSZSYSINI,GPSZSYSTEM_SECT_INI,REMOVE,WOA_Prof_Strings[i]);
         ++i;
      }
   
      /* Go through all entries in section and write appropriate lines     */
   
      while ( pinfSectP ) {
         infParseField(pinfSectP,iField,szOldAppFont,sizeof(FILESPEC));

         /* if OEM display - translate font name                           */
   
         if (pDisplay->uFlags & UPG_OEM_DRIVER )
             fnTranslateName(gPinf,szOldAppFont,TRUE);
   
         szFntPtr = szOldAppFont;
         if ( IS_DRIVE_FIRST(szOldAppFont))
            szFntPtr = szOldAppFont + 2;
   
         /*  Get correct Profile field as a first file name                */
   
         infParseField(pinfSectP,1,szOldAppProf,sizeof(FILESPEC));
         szProfPtr = szOldAppProf;
         if ( IS_DRIVE_FIRST(szOldAppProf) )
            szProfPtr = szOldAppProf + 2;
   
         /* Write line to system.ini                                       */
   
         if (!fnUpdSysIniLine(GPSZSYSTEM_SECT_INI,szProfPtr,szFntPtr,STRIP))
            return FALSE;

         /* Take next line from the old app fonts section                  */
         pinfSectP = infNextLine(pinfSectP);
      }

      bRetVal = TRUE;
   }
   else
      bRetVal = FALSE;

   /* Restore inf object context if was switched                    */
   if ( bSwitched )
     SetDefaultInfObject(ohInfCurrent);

   return bRetVal;

}  /* End func GetOldApp fonts */


/* BOOL fnUpdateUserFonts(char *szAspect);
 *
 * Function update the user fonts. This process involves updating the win.ini
 * file.
 *
 * ENTRY: szAspect - Pointer to display aspect ratio string for this display.
 *
 * EXIT: Boolean, Returns TRUE if update is successfull. Returns FALSE
 *                if function is not successfull.
 *
 */
BOOL fnUpdateUserFonts(szAspect)
char  *szAspect;
{
   PINF     pinfSectP;
   char     szFontDesc[MAX_INF_LINE_LEN];
   char     szFontName[MAX_FILE_SPEC];
   char     AspectRatioF[25];
   BOOL     bSwitched = FALSE;
   OHANDLE  ohInfCurrent;

   pinfSectP = infFindSection(NULL,GPSZUSER_FONTS_SECT);
   ohInfCurrent = GetDefaultInfObject();

   /* In case of OEM setup file doesn't have needed section we will
    * give them one more try - using setup.inf. If it will be suuccess
    * we will mark name as translated
    */
   if ( ! pinfSectP && (ohInfCurrent != gohSetupInf ) )
   {
    bSwitched = TRUE;
    pinfSectP = infFindSection(gPinf,GPSZUSER_FONTS_SECT);
   }

   /* Now, run through the list of fonts and find the ones with
      the correct (matching) aspect ratios */

   while ( pinfSectP ) {
      infParseField(pinfSectP,ASPECT_RATIO_FIELD,AspectRatioF,sizeof(AspectRatioF));
      if ( (!strcmpi(szAspect,AspectRatioF)) || (!strcmpi(CSCALE,AspectRatioF)) ) {

         // Now, make the change to win.ini.

         infParseField(pinfSectP,GENERAL_DESCRIPTION_FIELD,szFontDesc,MAX_DESC_LEN);
         infParseField(pinfSectP,GENERAL_DRIVER_FIELD,szFontName,MAX_FILE_SPEC);

         /*
          * If we use OEM display -- all names of files were translated
          * when copying. Do it again
          */

         if ( ( GI.Display.uFlags & UPG_OEM_DRIVER ) && !bSwitched )
           fnTranslateName(gPinf,szFontName,TRUE);

         fnUpdateWinIniLine(GPSZUSER_FONTS_SECT,szFontDesc,szFontName,STRIP);
      }
      else {
         infParseField(pinfSectP,GENERAL_DESCRIPTION_FIELD,szFontDesc,MAX_DESC_LEN);
         fnIniEdit(WININI,GPSZUSER_FONTS_SECT,REMOVE,szFontDesc);
      }
      pinfSectP = infNextLine(pinfSectP);
   }
   return TRUE;
}

/* BOOL fnExplainProcedure(LPTEXTLINE ScreenText, HELPSCREENS Help, PHOS pAI);
 *
 * Function will display a text panel explaining the upgrade procedure and
 * what actions the user may take. Function returns TRUE if the user wishes
 * to procede with the upgrade. Function returns FALSE if the user wishes to
 * leave his win 2.X setup intact and enter a new destination path.
 *
 * ENTRY: ScreenText - Screen text panel to be displayed.
 *
 *        Help - Optional help panel pointer. May be NULL if no help required.
 *
 *        pAI - Auto install flags.
 *
 * EXIT : Boolean, TRUE  = Do upgrade at given path.
 *                 FALSE = Abort upgrade, allow new path entry.
 *
 */
BOOL fnExplainProcedure(LPTEXTLINE ScreenText, HELPSCREENS Help, PHOS pAI)
{
   BOOL      bRetVal;
   unsigned  iKey;

   /* if automated install, DON'T ASK, Just Do It. */
   if (pAI->uFlags & DAIF_WINDIR_SPECIFIED)
      return TRUE;

   CLEARSCREEN(STDWINDOWCOLOR);

   if ( Help )
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,EscOpt,HelpOpt,0);
   else
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,EscOpt,0);

   fnDrawInfoText(ScreenText,NULL,&StdColors);

   fnFlushKeys();

   while (TRUE)
   {
      iKey = fnMyGetc();
      if (iKey == ESC)
      {
         bRetVal = FALSE;
         break;
      }
      if (iKey == ENTER)
      {
         bRetVal = TRUE;
         break;
      }
      if ( (iKey == F1) && Help )
         fnHelp(Help,NULL);
   }
   return bRetVal;
}
