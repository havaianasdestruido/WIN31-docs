/*
 * dsucopy.c - Contains all the copy and related functions for the char mode
 *             portion of setup.
 *
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * March 15, 1989
 *
 *  Modification History:
 *
 *  11/12/91 AviB Added Comments
 *
 *  09/04/91 VS   60% new code, implementing new data management API
 *                and new Installation function
 *
 *  06/18/91 VS   Made all move-to-list operations conditional to allow
 *                check if we really copying particular file ( for preservation)
 *
 *  06/03/91 VS   Rewrote functions DoWeOverWrite and CheckForExistence
 *                to use new Version API.
 *
 *  20/18/90 MC   New module for setup 3.1. Will contain a new copy function
 *                that can be used for first time, maint mode, and OEM
 *                setup's. The CopyStatus function now lives here also.
 *
 *
 *  3/15/89  MC   This is mostly new code. Since I decided to have colors and
 *                popups.
 *
 */


/*--------------- INCLUDES SECTION ----------------------*/

#include <string.h>
#include <stdio.h>   /* for null def ect.             */
#include <stdlib.h>  /* For memory alloc/free stuff.  */
#include <fcntl.h>   /* For file I/O                  */
#include <dos.h>     /* for DOS calls. _dos_xxxx      */
#include <malloc.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>
#include <io.h>     /* access() */

#include "dsu_hdr.h" /* standard header for DOS setup */


#define LIB
#include <ver.h>     /* For Version API calls        */


/*-------------- DEFINES SECTION ------------------------*/

#define DATEMASK        0x001F
#define MONTHMASK       0x01E0

#define MAX_FILES_TO_COPY  60

#define MAX_OPTION_LEN     40

#define VER_MAX_OUT        10

/* This macro was devised only to make code more readable and shorter
 * It copies the file by:
 *  - Checking flags for the given structure to see if copying is allowed.
 *  - Checking flags to see if file name was translated.
 *  - Calling proc to add file object to the copy list, and passing correct
 *    inf handle.
 *  - Add to the file object's flags GLF_USE_INF_PATH because almost
 *    all files are copied from the same location that their .inf files.
 */

#define MOVE_STRUC_TO_LIST(pStruc,ohDest) \
          if (pStruc.uFlags & UPG_COPYFILE) \
            VirtualFileCopy(pStruc.szFile,ohDest, 0, \
               (pStruc.uFlags & UPG_TRANSLATED) ? gohSetupInf : 0, \
               GLF_USE_INF_PATH);

#define MOVE_FILE_TO_LIST(szFile,ohDest) \
          if (*szFile) \
            VirtualFileCopy(szFile,ohDest,0, 0,GLF_USE_INF_PATH);


/*-------------- IMPORT SECTION  ------------------------*/

BOOL fnTranslateName(PINF , char *,BOOL);
BOOL fnTranslateOldNames(PSYSINFTYPE, unsigned, PINF);

extern int giQMax;              //From DSU_MAIN.C
extern char gszQMaxVxD[];       //From DSU_MAIN.C
extern char *szCurrent;
extern char *szProposed;

/*-------------- PRIVATE SECTION ------------------------*/

int      iNumFilesToCopy ;      // Static counter to use in macro.
LHANDLE  lhFileList = 0;        // Handle to List of files to be copied

FILE_NODE_TAG GlobalFileStruct = {" ", " ", 0, 0, 0, 0, 0, 0, NULL, 0 };

BOOL     bTranslationIsOn = FALSE;      //Environment flag for turning
                                        //translation on/off during copying

// variables used to manipulate gas gauge
static int  giNumFilesSoFar;
static int  giTotalFilesToCopy;
static BOOL gbUseGasGauge = FALSE;

/* private prototypes */

PRIVATE void fnSectionToSystemList(char *,int);

PRIVATE void VirtualFileCopy(char *,OHANDLE,OHANDLE,OHANDLE,WORD);
#ifdef JANUS
PRIVATE void VirtualFileCopyRen(char *,char *,OHANDLE,OHANDLE,OHANDLE,WORD);
#endif

static void fnRename(char *, char *, char *);
static void fnFieldsToList(char *,OHANDLE);
static void UpdateGasGauge(void);
static void fnGetBootFiles(void);
static BOOL fnDoWeOverWrite(PDOUBLE_VERINF);
static BOOL fnCheckForExistence(char *, char *,char *);
static void fnAddDisplayFiles(PDISPLAYTYPE);
static void fnGetOptionalFiles(char *);
static BOOL SwitchTranslation(BOOL);
static void AddOldAppFonts(PDISPLAYTYPE pDisplay);
void FindUpdateTarget(char *, char *);
void CreateVerInfoStrings(PSTR ,VOID FAR *,DWORD , PSTR ,PSTR ,int );


/*------------ CODE : EXPORT FUNCTIONS ---------------------*/


/*
 * fnCopyFiles
 * -----------
 *
 * Function is called to do all file installations from the DOS portion
 * of setup.  The pointer to the global info structure (pGI) contains
 * the file specs to be copied. The uCopyFlags bitfield arg tells
 * fnCopyFiles which files from the GI are to be copied.
 *
 * ENTRY: pGI -        Pointer to global information structure. Contains
 *                     filespec information.
 *
 *        uCopyFlags - Word bitfield tells function what files to copy.
 *
 * Information as to the status of the copy taking place is returned
 * via the CopyStatus call back function. I pass a pointer to this
 * function when I call FileCopy and FileCopy in turn calls me back
 * with messages as to the status of the copy. i.e. Error, % complete,
 * file not found, and Insert a different disk, file presence info.
 */
void fnCopyFiles(PSYSINFTYPE pGI, unsigned *uCopyFlags)
{
   OHANDLE  ohOldInf, ohSavedInf;       // Handles to INF files
   PINF     pInf;                       // Pointer within an INF file.
   BOOL     bCopySetupInfExe = FALSE;   // BUGBUG: This variable not used.
   char     szTmpBuf[MAX_INF_LINE_LEN]; // Buffer for holding a line
                                        // from SETUP.INF
   BOOL     bReplace;                   // Return value from CheckForExistance.
                                        // BUGBUG: Not needed.
   char     *psz;                       // Temp var used for QMax name parsing.
   FILE_NODE_TAG  File;
   char     szQMax[MAX_FILE_SPEC];      // Used to get QMAX file info from
                                        // SETUP.INF

#ifdef DEBUG
   OHANDLE ohSave, ohCurrentFile;
   INF_NODE_TAG InfObject;
   char    szPath[MAXPATHLEN], szInfName[MAX_FILE_SPEC];
   int     iTotalFiles = 0,i;
#endif

/*------------------- CODE --------------------------*/

   /* Note:  The file copying is done by routines that
    *        use environment variables to determine what the behavior
    *        should be.  An example of this is setting the default
    *        INF file object, so the copy routines know which INF file
    *        to use.
    */

   /* Initialize list that will hold the info about what files to copy. */
   lhFileList = GLCreateList(MAX_FILES_TO_COPY,
                             sizeof(FILE_NODE_TAG), GL_FILES);
   AssertF(lhFileList);

   /* Save the original default .inf file.  We will put it back when finished */
   ohSavedInf = GetDefaultInfObject();

   /* NEW_SETUP means we are doing a non-maintenance install and hence have to
    * copy the core windows files these are contained in the [windows] section.
    */
   if ( *uCopyFlags & NEW_SETUP )
   {
      /*
       * For net setup copy only files marked with "net"
       *
       */

      for (pInf = infFindSection(NULL, "windows"); pInf;
           pInf = infNextLine(pInf))
      {
         infParseField(pInf, 2, szTmpBuf,sizeof(szTmpBuf));
         if (bIsNetSetup && (strnicmp(szTmpBuf, NET, 3) != 0))
            continue;

         infParseField(pInf, 1, szTmpBuf,sizeof(FILESPEC));

         VirtualFileCopy(szTmpBuf, gohSetupPath, 0, gohSetupInf, 0);
      }
   } /* End if NEW_SETUP */

   /* Take care of the QMax files if necessary */
   if ( giQMax == 0 )
   {
      strcpy(szQMax, FileName(gszQMaxVxD));

      psz = szQMax;

      while (*psz && (*psz != '.'))
         psz++;
      *psz = '\0';

      for (pInf = infFindSection(NULL, szQMax); pInf;
           pInf = infNextLine(pInf))
      {
         infParseField(pInf, 1, szTmpBuf,sizeof(FILESPEC));
         VirtualFileCopy(szTmpBuf, gohSetupPath, 0, gohSetupInf, 0);
      }
   }

   /* If ega.sys is required to copy it - do it always     */

   MOVE_FILE_TO_LIST(pGI->Display.szEgasys,gohSetupPath)

   /*
    * If we are doing non-network setup - fill our list with
    * the rest of the core windows files.
    */

   if (! bIsNetSetup)
   {
      /*
       * Add setup.exe and setup.inf files to list
       * Nb: we'll want to copy setup.exe and setup.inf from start path
       */

      if (*uCopyFlags & NEW_SETUP)
      {
#ifdef JANUS	/* Rename WINSETUP.EXE to SETUP.EXE during copy */
         VirtualFileCopyRen(FileName(gszSetupExe), "SETUP.EXE", gohSetupPath, gohStartPath,
                         gohSetupInf, 0);
#else
         VirtualFileCopy(FileName(gszSetupExe), gohSetupPath, gohStartPath,
                         gohSetupInf, 0);
#endif


/*         VirtualFileCopyRen(FileName(szInfFile), gohSetupSystemPath,
                         gohStartPath, gohSetupInf, 0);*/

         strcpy(GlobalFileStruct.szSourceFileName,"1:");

         /* Now we are filling structure of adding object and add it */

         strcat(GlobalFileStruct.szSourceFileName,FileName(szInfFile));
         strlwr(GlobalFileStruct.szSourceFileName);
         strcpy(GlobalFileStruct.szDestFileName,"setup.inf");

         GlobalFileStruct.ohDestPath =  gohSetupSystemPath;
         GlobalFileStruct.ohSourcePath = gohSetupInfPath;
         GlobalFileStruct.ohInfFile = gohSetupInf;
         GlobalFileStruct.wFlags = 0;

         AssertE(GLAddObject(lhFileList,(LPSTR) &GlobalFileStruct));

         /*
          *  Add "windows.system" to the list to copy.
          */

	 fnSectionToSystemList("windows.system", 1);
	 if (gbIs386)
	    fnSectionToSystemList("windows.system.386", 1);

         /* Lastly, depending on what type of setup were doing, we'll need
          * the correct kernel and possibly dosx.
          */

         fnGetBootFiles();
      }

      /*
       * GI substructures have been filled for each driver prior to calling
       * this routine.
       *
       * Our following actions are:
       *
       *  - Adjust handle to inf file if it's zero to Setup.inf
       *    (ie: if the INF information if not coming from an OEM INF file
       *     the substructure's info comes from the system SETUP.INF)
       *
       *  - If driver is OEM-supplied - translate all Windows related names
       *    in GI structure to have them for future references.
       *    Each translated name is marked to avoid duplicate translation.
       *    Nb : If upgrading is over 3.1 translation is not performed by design.
       *         this situation is checked inside TranslateOldNames but it relies
       *         on the fact that proper current inf object is set.
       *
       *  - In upgrade if at least one name was translated - reset flag
       *    NEW for this driver so we copy all files.
       *
       *  - If flag NEW is set in maintenance mode - check if driver already
       *    exists in directory. In this case we still will add all related
       *    files but with flag 'CHECK_FOR_EXISTANCE_BEFORE_INSTALL"
       *
       *  - If flag NEW is set for driver - add all files related to this
       *    driver to our install list. In case of upgrade && OEM_DRIVER
       *    add not all, but only translated names from GI and don't add
       *    other names. ie Add only the files that replace the Win 3.0
       *    files the OEM driver refers to.
       *
       *  - If installing OEM driver switch on translation mechanism after
       *    putting in the list names from GI (they are already translated)
       *    but before putting other names from oemsetup.inf.
       */

      /* Handle the Display Related Files                */

      /* Open a new .inf file if necessary.              */
      if (! pGI->Display.ohInfFile)
         pGI->Display.ohInfFile = gohSetupInf;

      /* Set the environment for copying                 */

      /* Nb: Important: This context switch should be before all other actions */

      ohOldInf = SetDefaultInfObject(pGI->Display.ohInfFile);

      GlobalFileStruct.wFlags = 0 ;

      /* If the OEM driver refers to file names that have been translated,
       * mark the substructure as new, so files will be copied. */

      if (pGI->Display.uFlags & UPG_OEM_DRIVER)
         if (TranslateOldNames(pGI, NEW_DISP, gPinf))
           *uCopyFlags |= NEW_DISP;

      if (*uCopyFlags & NEW_DISP)
      {
         if (gbIsMaint)
            if ( bReplace = fnCheckForExistence(pGI->Display.Drv.szFile,
                                                Display_choice[0],
                                                pGI->Display.Drv.szDesc) )
               GlobalFileStruct.wFlags |= GLF_CHECK_EXISTANCE;

         fnAddDisplayFiles(&pGI->Display);
      }

      /*
       * Repeat the same with machine substructure.
       */

      /* Open a new .inf file if necessary.         */

      if (! pGI->Machine.ohInfFile)
         pGI->Machine.ohInfFile = gohSetupInf;

      SetDefaultInfObject(pGI->Machine.ohInfFile);
      GlobalFileStruct.wFlags = 0 ;

      if (pGI->Machine.uFlags & UPG_OEM_DRIVER)
         if (TranslateOldNames(pGI, NEW_MACHINE, gPinf))
           *uCopyFlags |= NEW_MACHINE;

      if (*uCopyFlags & NEW_MACHINE)
      {
         if (gbIsMaint)
            if (bReplace = fnCheckForExistence(pGI->Machine.Sysdrv.szFile,
                                               Computer_choice[0],
                                               pGI->Machine.Sysdrv.szDesc) )
               GlobalFileStruct.wFlags |= GLF_CHECK_EXISTANCE;

         MOVE_STRUC_TO_LIST(pGI->Machine.Sysdrv, gohSetupSystemPath)
         MOVE_STRUC_TO_LIST(pGI->Machine.Keydrv, gohSetupSystemPath)
         MOVE_STRUC_TO_LIST(pGI->Machine.Comm,   gohSetupSystemPath)
         MOVE_STRUC_TO_LIST(pGI->Machine.Sound,  gohSetupSystemPath)
         /*
          *  Another hack. We need to copy mmsound.drv to sound.drv to fix a problem in
          *  the MM 1.0 setup program that will occur if MM 1.0 is setup over the top
          *  of windows 3.1.
          */
         File.ohInfFile = gohSetupInf;
         File.lpUserPtr = NULL;
         lstrcpy(File.szSourceFileName,"X:");
         if ( pGI->Machine.Sound.szFile[1] == ':' )
            lstrcat(File.szSourceFileName,(pGI->Machine.Sound.szFile+2));
         else
            lstrcat(File.szSourceFileName,pGI->Machine.Sound.szFile);
         lstrcpy(File.szDestFileName,pGI->Machine.Sound.szProf);
         File.ohDestPath = gohSetupSystemPath;      // Global obj handle to root.
         File.ohSourcePath = gohSetupSystemPath;    // Global obj handle to src path.
         File.wFlags = 0;                           // Passed flags.
         File.dwUserInfo = 0;                       // Don't need to use this.
         File.ohDescription = 0;                    // Handle to description string.
         File.wFileGroup = 0;                       // Assign a file group ID.

         AssertE(GLAddObject(lhFileList,(LPSTR)&File));

         if (gbIs386 && (pGI->Machine.uFlags & UPG_COPYFILE))
         {
            fnFieldsToList(pGI->Machine.Ebios.szFile, gohSetupSystemPath);
            fnSectionToSystemList(pGI->Machine.szCookies, COOKZ_FILE_FLD);
         }
      }

      /*
       * Repeat the same with mouse substructure.
       */

      /* Open a new .inf file if necessary.    */

      if (! pGI->Mouse.ohInfFile)
         pGI->Mouse.ohInfFile = gohSetupInf;

      SetDefaultInfObject(pGI->Mouse.ohInfFile);
      GlobalFileStruct.wFlags = 0 ;

      if (pGI->Mouse.uFlags & UPG_OEM_DRIVER)
         if (TranslateOldNames(pGI, NEW_MOUSE, gPinf))
            *uCopyFlags |= NEW_MOUSE;

      if (*uCopyFlags & NEW_MOUSE)
      {
         if (gbIsMaint)
            if ( bReplace = fnCheckForExistence(pGI->Mouse.Drv.szFile,
                                                Mouse_choice[0],
                                                pGI->Mouse.Drv.szDesc) )
               GlobalFileStruct.wFlags |= GLF_CHECK_EXISTANCE;

         MOVE_STRUC_TO_LIST(pGI->Mouse.Drv, gohSetupSystemPath)

         if (pGI->Mouse.uFlags & UPG_OEM_DRIVER)
            SwitchTranslation(TRUE);

         if (pGI->Mouse.szOptModSect[0])
            fnGetOptionalFiles(pGI->Mouse.szOptModSect);

         if (gbIs386 && (pGI->Mouse.Vdd.uFlags & UPG_COPYFILE))
            fnFieldsToList(pGI->Mouse.Vdd.szFile, gohSetupSystemPath);
      }

      /*
       * Repeat the same with network substructure.
       */

      /* Open a new .inf file if necessary.    */

      if (! pGI->Network.ohInfFile)
         pGI->Network.ohInfFile = gohSetupInf;

      SetDefaultInfObject(pGI->Network.ohInfFile);
      GlobalFileStruct.wFlags = 0 ;

      SwitchTranslation(FALSE);

      if (pGI->Network.uFlags & UPG_OEM_DRIVER)
         if (TranslateOldNames(pGI, NEW_NET, gPinf))
            *uCopyFlags |= NEW_NET;

      if (*uCopyFlags & NEW_NET)
      {
         if (gbIsMaint)
            if (bReplace = fnCheckForExistence(pGI->Network.Drv.szFile,
                                               Net_choice[0],
                                               pGI->Network.Drv.szDesc) )
               GlobalFileStruct.wFlags |= GLF_CHECK_EXISTANCE;

         MOVE_STRUC_TO_LIST(pGI->Network.Drv,gohSetupSystemPath)

         if (pGI->Network.uFlags & UPG_OEM_DRIVER)
            SwitchTranslation(TRUE);

         if (gbIs386 && pGI->Network.Vdd.szFile[0])
            if (pGI->Network.Vdd.uFlags & UPG_COPYFILE)
               fnFieldsToList(pGI->Network.Vdd.szFile,gohSetupSystemPath);

              if (pGI->Network.uFlags & UPG_COPYFILE)
              {
                 int iFile;

                 for (iFile = 0; iFile < MAX_NET_FILES; iFile++)
                   {
                     char * pPath;
                     char * pSep;
                     OHANDLE ohDest;
                     OHANDLE ohSrc;

                     pPath = pGI->Network.rgOptFiles[iFile].szFile;
                     if (!*pPath)
                        break;

                     switch (pGI->Network.rgOptFiles[iFile].where)
                       {
                         case NET_DEST_WINDIR:
                             ohDest = gohSetupPath;
                             goto NetworkCopy;

                         case NET_DEST_SYSDIR:
                             ohDest = gohSetupSystemPath;
                             goto NetworkCopy;

                         case NET_DEST_UPDATE:
			   {
			     char * p;

			     FindUpdateTarget(pGI->Network.rgOptFiles[iFile].szFile,szTmpBuf);

                             if (szTmpBuf[0])
                               {
                                 for (p = szTmpBuf + strlen(szTmpBuf);
                                     p > szTmpBuf && *p != '\\';
                                     p--)
                                   ;
                                 *p = 0;
                                 ohDest = GLAddObject(glhPathList,szTmpBuf);
                                 if (!ohDest)
                                    break;
                               }
			     else
			       {
				 // not found... need a warning?
				 ohDest = gohSetupPath;
			       }

NetworkCopy:
                             for (p = pPath, pSep = NULL; *p; p++)
                                if (*p == '\\')
                                    pSep = p;

                             if (pSep)
                               {
                                 *pSep = 0;
                                 p = pPath;
                                 pPath = pSep+1;
                                 ohSrc = GLAddObject(glhPathList,p);
                                 if (!ohSrc)
                                    break;
                               }
                             else
                                 ohSrc = 0;

                             VirtualFileCopy(pPath,ohDest,ohSrc,0,
                                             ohSrc ? 0 : GLF_USE_INF_PATH);
                             break;
                           }
                       }
                   }
               }
      } /* end if NEW_NET */

      /*
       * Repeat the same with keyboard substructures !!
       */

      /* Open a new .inf file if necessary.    */

      if (! pGI->Keyboard.ohInfFile)
         pGI->Keyboard.ohInfFile = gohSetupInf;

      SetDefaultInfObject(pGI->Keyboard.ohInfFile);

      GlobalFileStruct.wFlags = 0;
      SwitchTranslation(FALSE);

      if (pGI->Keyboard.uFlags & UPG_OEM_DRIVER)
         if (TranslateOldNames(pGI, NEW_KEYB, gPinf))
            *uCopyFlags |= NEW_KEYB;

      /* Process codepage related files                  */

      GlobalFileStruct.wFlags = 0;

      if (*uCopyFlags & NEW_CODEPAGE)
      {
         OHANDLE ohOriginal;

         ohOriginal = UseDisplaysInfFile(&(pGI->Display));

         /* For codepage 437, since there is no XLAT437.BIN, always check for
          * existance of fonts before copying.  For other codepages, set the
          * check for existance flag only if the associated XLAT???.BIN file
          * already exists, and the user elects to keep it.
          */

         /* In maintenance mode, set the check for existence flag based upon
          * the XLAT???.BIN file, if there is one.  If there is no
          * XLAT???.BIN file, set the check for existence based upon the OEM
          * font.
          */
         if (gbIsMaint)
         {
            if (pGI->Display.Oemansibin.szFile[0])
            {
#pragma message("The following function call may result in a poorly worded error message.")
#pragma message("Is version checking even a valid operation on the XLAT???.BIN files?")

               if (fnCheckForExistence(pGI->Display.Oemansibin.szFile,
                                       Codepage_choice[0],
                                       pGI->Display.WOAfon.szDesc))
                  GlobalFileStruct.wFlags |= GLF_CHECK_EXISTANCE;
            }
            else
            {
#pragma message("The following function call may result in a poorly worded error message.")
#pragma message("Is version checking even a valid operation on the XLAT???.BIN files?")

               if (fnCheckForExistence(pGI->Display.Oemfon.szFile,
                                       Codepage_choice[0],
                                       pGI->Display.WOAfon.szDesc))
                  GlobalFileStruct.wFlags |= GLF_CHECK_EXISTANCE;
            }
         }

         /* Add XLAT???.BIN file to list, if there is one.  Use SETUP.INF as
          * the source .inf file unconditionally since this entry can only
          * come from SETUP.INF.
          */
         if (pGI->Display.Oemansibin.szFile[0])
            VirtualFileCopy(pGI->Display.Oemansibin.szFile, gohSetupSystemPath,
                            0, gohSetupInf, GLF_USE_INF_PATH);

         /* Add DOS box font.   Use SETUP.INF as the source .inf file
          * unconditionally since this entry can only come from SETUP.INF.
          */
         VirtualFileCopy(pGI->Display.WOAfon.szFile, gohSetupSystemPath,
                         0, gohSetupInf, GLF_USE_INF_PATH);

         /* Don't add the OEM font and the old app fonts if we're preserving
          * the display during an upgrade.  They should be preserved as is.
          */
         if (! (gbWin3to31 && (pGI->Display.uFlags & UPG_OEM_PRESERVED)))
         {
            /* Add OEM font.  Use display's source .inf file, unless the OEM
             * font name has been translated.
             */
            MOVE_STRUC_TO_LIST(pGI->Display.Oemfon, gohSetupSystemPath)

            /* Add WOA fonts. */

            if (gbIs386)
            {
               BOOL bSwitchedTrans;

               /* We are adding files that aren't part of the GI structure.
                  * Only files in the GI structure have been translated.  So for OEM
                  * displays, we need to switch name translation on, and then
                  * restore it.
                  */

#pragma message("Do we really need to turn translation on here for old app fonts?")
#pragma message("AddOldAppFonts() will turn translation on itself.")

               if (pGI->Display.uFlags & UPG_OEM_DRIVER)
                  bSwitchedTrans = SwitchTranslation(TRUE);

               AddOldAppFonts(&(pGI->Display));

               if (pGI->Display.uFlags & UPG_OEM_DRIVER)
                  SwitchTranslation(bSwitchedTrans);
            }
         }

         SetDefaultInfObject(ohOriginal);
      }

      /*
       * Repeat the same with language substructure.
       */

      GlobalFileStruct.wFlags = 0;

      if (*uCopyFlags & NEW_DLL)
      {
         if (pGI->Keyboard.Dll.szFile[0])
         {
            if (gbIsMaint)
               if (bReplace = fnCheckForExistence(pGI->Keyboard.Dll.szFile,
                                                  Dll_choice[0],
                                                  pGI->Keyboard.Dll.szDesc) )
                  GlobalFileStruct.wFlags |= GLF_CHECK_EXISTANCE;

                 MOVE_STRUC_TO_LIST(pGI->Keyboard.Dll, gohSetupSystemPath)
         }
      }

      /*
       * Repeat the same with language substructure.
       */

      GlobalFileStruct.wFlags = 0;

      if (*uCopyFlags & NEW_LANG)
      {
         if (pGI->Language.LangDLL.szFile[0])
         {
            if (gbIsMaint)
               if (bReplace = fnCheckForExistence(pGI->Language.LangDLL.szFile,
                                                  Lang_choice[0],
                                                  pGI->Language.LangDLL.szDesc))
                  GlobalFileStruct.wFlags |= GLF_CHECK_EXISTANCE;

            MOVE_STRUC_TO_LIST(pGI->Language.LangDLL,gohSetupSystemPath)
         }
      }

      SetDefaultInfObject(ohOldInf);

   }  /* End if !NetworkSetup */

#ifdef DEBUG

   /* Print list of files on the debug terminal. */

   ohSave = GetDefaultInfObject();

   iTotalFiles = GLCountList(lhFileList);

   fprintf(stdaux,"\n\rList of files: number of objects = %d \n\r\n\r",iTotalFiles);

   ohCurrentFile = GLGetNextObject(lhFileList,0);

   for(i = 0; i < iTotalFiles;
       i++, ohCurrentFile = GLGetNextObject(lhFileList, ohCurrentFile))
   {
      if (GLGetObject(lhFileList, ohCurrentFile, (LPSTR)&File))
      {
         strcpy(szInfName, "Undefined");
         strcpy(szPath, szInfName);

         if (File.ohInfFile)
         {
            SetDefaultInfObject(File.ohInfFile);
            OBJECT2INF(File.ohInfFile, (LPSTR)&InfObject);
            strcpy(szInfName, InfObject.szInfFileName);
            if (InfObject.ohSourcePath )
               OBJECT2PATH(InfObject.ohSourcePath, szPath);
         }

         fprintf(stdaux, "%-15s| inffile:%-14s| infpath:%-30s\n\r",
                 File.szSourceFileName, szInfName, szPath);
      }
      else
         fprintf(stdaux, "Object not available: file index = %d\n\r", i);
   }

   SetDefaultInfObject(ohSave);

#endif

   /*
    * Do all file copying here.
    */

   CLEARSCREEN(STDWINDOWCOLOR);

   CLRSTDSTATUS(STDFOOTERCOLOR);

   fnDrawStandardFooter(STDFOOTERTEXTCOLOR, ExitOpt, NULL);
   fnDrawInfoText(WaitForCopy, NULL, &StdColors);
   /* Paint separator line between options/status area and file name area. */
   PutAxAyCh(STATUSX,24,SepChar,ISABLACKONWHITE);
   InitGasGauge(iNumFilesToCopy);

   /* if maintain mode and not a net setup, change the default source to
    * A:\
    */
   if (gbIsMaint && !bIsNetSetup)
     {
       PATH2OBJECT(gohDiskPath,"A:\\");
       gbWaitForDiskChange = TRUE;
     }

   /* This is where the files in the list of files actually get copied */
   InstallFileList(lhFileList,
                   GetPathListHandle(),
                   gohDiskPath,
                   gohSetupPath,
                   CopyStatus,
                   FC_CALLBACK_WITH_VER);

   /* Don't need the list anymore... */
   GLDestroyList(lhFileList);

   /* Ensure that WIN.INI and SYSTEM.INI exist on the machine being
    * set up.  If we are upgrading, keep the old versions.  If this
    * is a new install, rename *.SRC to *.INI
    */
   if (*uCopyFlags & NEW_SETUP)
   {
      fnRename(WINSRC, GPSZWININI, NULL);    // Rename win.src to win.ini.
      fnRename(SYSTEMSRC, GPSZSYSINI, NULL); // Rename system.src to system.ini.
   }

   CLRSTDSTATUS(STDFOOTERCOLOR);

   /* Set the default INF file back to what it was when we entered. */
   SetDefaultInfObject(ohSavedInf);

}  /* End proc Copyfiles */

/*------------- CODE : PRIVATE FUNCTIONS ---------------*/

/*
 * FindUpdateTarget
 * ---------------
 *
 * Locates a network file that needs to be updated.  Avoids readonly files
 * and the source directory
 */

void FindUpdateTarget(char * name, char * buffer)
{
    char szFile[MAXPATHLEN];
    char szSource[MAXPATHLEN];
    char * p, *q;

    buffer[0] = 0;

    p = getenv("PATH");
    if (!p)
	return;

    OBJECT2PATH(gohDiskPath,szFile);

    _fullpath(szSource,szFile,sizeof(szSource));

    /* skip drive specifiers, or if non, \
     */
    if (name[0] && name[1] == ':' && name[2] != '\\')
	name += 2;

    while (*p)
      {
	while (*p == ' ' || *p == ';' || *p == '\t')
	    p++;

	q = szFile;
	while (*p && *p != ' ' && *p != ';' && *p != '\t')
	    *q++ = *p++;

	if (q == szFile)
	    continue;

	*q = 0;

	if (!_fullpath(buffer,szFile,MAXPATHLEN))
	    continue;

	if (!strcmpi(buffer,szSource))
	    continue;

	if (DosIsRemote(31 & (buffer[0] - 'A')))
	    continue;

	catpath(buffer,name);

	// look for one that has **write** permission
	// this return -1 fail 0 success
	if (!access(buffer,6))
	  {
	    return;
	  }
      }
    buffer[0] = 0;
}


/*
 * CopyStatus
 * ----------
 *
 * Copy Status function. Call back function, is called by FileCopy
 * functions and returns messages indicating status, errors, disk number
 * needed, ect.
 *
 * ENTRY: msg, status message. n, percenatge done during file copys.
 *        szFile, file presently being copied.
 *
 * EXIT:  None
 *
 */
BOOL FAR PASCAL CopyStatus(int msg, int n, LPSTR lpszFile)
{
   char szFileBuf[MAXPATHLEN+MAX_FILE_SPEC];
   char szPath[MAXPATHLEN];
   char szName[MAX_FILE_SPEC];
   char *szFile;
   char szErrCode[10];
   char *rpszSubst[2];
   BOOL bRv;
   LPFILE_NODE lpFile;

   /* Assign passed pointer to our FileObject pointer     */
   lpFile = (LPFILE_NODE) lpszFile;

   switch (msg)
   {
      /* Get total # files for update gas gauge   */

      case COPY_START:

         giTotalFilesToCopy = n;
         break;

      /* File was not found message */

      case COPY_INSERTDISK:


         /* Get path associated with this file into near buffer*/
         OBJECT2PATH(lpFile->ohSourcePath,(LPSTR) &szPath);
         szFile = szPath;

         /* Allow user to change path  .                      */
         gbWaitForDiskChange = FALSE;
         fnPromptDisk(n, szFile);

         /*  Update global path.                              */
         PATH2OBJECT(lpFile->ohSourcePath,(LPSTR) szPath);

         return FC_RETRY;
         break;

      /*
       * QUERYCOPY message comes always just before we get next
       * file object to install. Returns FALSE if we decided to
       * avoid this file from installing and TRUE otherwise.
       */

      case COPY_QUERYCOPY:

         /*  Copy string to a near buffer.                    */
         lstrcpy(szFileBuf, lpFile->szSourceFileName);
         szFile = szFileBuf;

         /* If a win386 internal file marked with * - skip it */
         if (szFile[2] == '*' && ! IsDBCSLeadByte(szFile[1]))
            return FC_IGNORE;

         return FC_RETRY;
         break;

      /*
       * COPYERROR message comes always if VerInstall returns
       * flags showing unsuccessful attempt to install file.
       * n consists of code of error happened.
       */


      case COPY_ERROR:

         sprintf(szErrCode,"%-4d",n);
         rpszSubst[0] = szErrCode;

         switch(n)
         {
            case ERROR_WRITE:
            case ERROR_OUTOFSPACE:

               OBJECT2PATH(lpFile->ohDestPath,(LPSTR) &szFileBuf);
               lstrcpy(szName,lpFile->szDestFileName);
               szFile=FileName(szName);
               catpath(szFileBuf,szFile);
               rpszSubst[1] = szFileBuf;

               fnPaintErrorText(WriteErrMsg, rpszSubst, FATAL, ExitOpt, 0);
               break;

            case ERROR_WRITEPROT:

               OBJECT2PATH(lpFile->ohDestPath,(LPSTR) &szFileBuf);
               lstrcpy(szName,lpFile->szDestFileName);
               szFile=FileName(szName);
               catpath(szFileBuf,szFile);
               rpszSubst[1] = szFileBuf;

               fnPaintErrorText(ErrDestReadOnly, rpszSubst, FATAL, ExitOpt, 0);
               break;

            case ERROR_CANTREADFILE:
            case ERROR_ACCESSDENIED:

               OBJECT2PATH(lpFile->ohSourcePath,(LPSTR) &szFileBuf);
               lstrcpy(szName,lpFile->szSourceFileName);
               szFile=FileName(szName);
               catpath(szFileBuf,szFile);
               rpszSubst[1] = szFileBuf;

               fnPaintErrorText(ErrAccessDenied, rpszSubst, FATAL, ExitOpt, 0);
               break;

            case ERROR_NETWORK_BUSY:

               OBJECT2PATH(lpFile->ohSourcePath,(LPSTR) &szPath);
               strncpy(szFileBuf,szPath,2);
               szFileBuf[3] = '\0';
               rpszSubst[1] = szFileBuf;

               fnPaintErrorText(NetError, rpszSubst, NON_FATAL, EnterOpt,ExitOpt, 0);

               break;

            case ERROR_LZSTARTFAILED:

               /* This is fatal.  Bail out. */
               fnPaintErrorText(StrallocFailed, NULL, FATAL, ExitOpt, 0);

               break;

            default:

               lstrcpy(szName,lpFile->szDestFileName);
               szFile=FileName(szName);

               rpszSubst[1] = szFile;

               fnPaintErrorText(UnknownErrMsg, rpszSubst, NON_FATAL, EnterOpt,
                                ExitOpt, 0);

         }

         return FC_RETRY;
         break;

      /*
       * COPYSTATUS message comes always if we know we are installing
       * file object and notifying callback about it.
       * That can be used primarily for updating gas gauge and checking
       * user request for termination.
       * This message comes twice - one before copying the given file
       * (0% complete)  and the second just after copying the file
       * (100% complete).
       */

      case COPY_STATUS:

         /* user want to abort installation ??? */
         if (fnMyLookc() == F3)
         {
            if ( gbIsNetAdministrator ) 
               fnPaintErrorText(CopyNotComplete, NULL, NON_FATAL, EnterOpt,
                                 ExitOpt, 0);
            else
               fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, EnterOpt,
                                 ExitOpt, 0);
         }

         /*  Copy string to a near buffer.                    */
         lstrcpy(szFileBuf, lpFile->szSourceFileName);
         szFile = FileName(szFileBuf);

         /* Initial status message - 0% done, return file name only */

         strupr(szFile);

         if (n == 0)
            fnDisplayStatus(szCopyPreamble, szFile);
         else
            fnDisplayStatus(szCopyPreamble, " ");

         break;

      /*
       * COPY_NEXT message comes always for each next file we are copying.
       */


      case COPY_NEXT_FILE:
          if ( gbUseGasGauge )
             UpdateGasGauge();

          break;

      /*
       * COPYEND message comes always after end of the file list.
       */

      case COPY_END:
         if (gbUseGasGauge && (giNumFilesSoFar == giTotalFilesToCopy))
         {
            gbUseGasGauge = FALSE;
            CLEARGASGAUGE(STDWINDOWCOLOR);
         }

         break;

      /*
       * COPYEXISTS message comes in case if VerInstall detects
       * that version conflict happened.
       * returns FALSE - not overwrite existed fiel, TRUE - otherwise.
       */

      case COPY_EXISTS:

         bRv = fnDoWeOverWrite((PDOUBLE_VERINF)lpszFile);

         return bRv;

         break;
   }

   return FC_IGNORE;
}


/*
 * VirtualFileCopy
 * ---------------
 *
 * Function imitates file copy. really just puts next object to
 * the global file list and sets its flags.
 * N.b.: Passed flags are ORed to allow common settings
 *       Not all fields are filled. Some are preserved.
 *
 */
void VirtualFileCopy(char *szFileName,OHANDLE ohDest,OHANDLE ohSrc,
                     OHANDLE ohInfFile, WORD wFlags)
{
   OHANDLE ohInf = ohInfFile;
   WORD    wOldFlags = GlobalFileStruct.wFlags;

   if ( !*szFileName )
     return;

   strlwr(szFileName);

   /* If translation layer is on - translate file name    */

   if ( bTranslationIsOn )
      if ( fnTranslateName(gPinf,szFileName,TRUE) )
         ohInf = gohSetupInf;

   /* We are not going to copy internal Win386 names which begins
    * with * as first letter of filename
    */

   if (szFileName[2] == '*' && ! IsDBCSLeadByte(szFileName[1]))
     return;

   /* For majority of files we pass zero as Inf handle, here we convert
    * it to the current handle of inf object
    */

   if ( !ohInf )
      ohInf = GetDefaultInfObject();

   /* If logical disk drive was not set - add default one */

   if (! IS_DRIVE_FIRST(szFileName) )
     strcpy(GlobalFileStruct.szSourceFileName,"1:");
   else
     strcpy(GlobalFileStruct.szSourceFileName,"");

   /* Now we are filling structure of adding object and add it */

   strcat(GlobalFileStruct.szSourceFileName,szFileName);
   strcpy(GlobalFileStruct.szDestFileName,FileName(szFileName));

   GlobalFileStruct.ohDestPath = ohDest;
   GlobalFileStruct.ohSourcePath = ohSrc;

   GlobalFileStruct.ohInfFile = ohInf;

   GlobalFileStruct.wFlags |= wFlags;

   AssertE(GLAddObject(lhFileList,(LPSTR) &GlobalFileStruct));

   GlobalFileStruct.wFlags = wOldFlags;

   return;
}

#ifdef JANUS
/*
 * VirtualFileCopyRen
 * ------------------
 *
 * Identical to VirtualFileCopy, but allows file to be renamed as well.
 * Function imitates file copy and rename. really just puts next object to
 * the global file list and sets its flags.
 * N.b.: Passed flags are ORed to allow common settings
 *       Not all fields are filled. Some are preserved.
 *
 */
void VirtualFileCopyRen(char *szSrcFileName,char *szDestFileName,
								OHANDLE ohDest,OHANDLE ohSrc,
                     	OHANDLE ohInfFile, WORD wFlags)
{

   OHANDLE ohInf = ohInfFile;


   if ( !*szSrcFileName )
     return;

	if ( !*szDestFileName )
		szDestFileName = szSrcFileName;

   strlwr(szSrcFileName);
   strlwr(szDestFileName);

   /* If translation layer is on - translate file name    */

   if ( bTranslationIsOn )
      if ( fnTranslateName(gPinf,szSrcFileName,TRUE) )
         ohInf = gohSetupInf;

   /* We are not going to copy internal Win386 names which begins
    * with * as first letter of filename
    */

   if (szSrcFileName[2] == '*' && ! IsDBCSLeadByte(szFile[1]))
     return;

   /* For majority of files we pass zero as Inf handle, here we convert
    * it to the current handle of inf object
    */

   if ( !ohInf )
      ohInf = GetDefaultInfObject();

   /* If logical disk drive was not set - add default one */

   if (! IS_DRIVE_FIRST(szSrcFileName) )
     strcpy(GlobalFileStruct.szSourceFileName,"1:");
   else
     strcpy(GlobalFileStruct.szSourceFileName,"");

   /* Now we are filling structure of adding object and add it */

   strcat(GlobalFileStruct.szSourceFileName,szSrcFileName);
   strcpy(GlobalFileStruct.szDestFileName,szDestFileName);

   GlobalFileStruct.ohDestPath = ohDest;
   GlobalFileStruct.ohSourcePath = ohSrc;

   GlobalFileStruct.ohInfFile = ohInf;

   GlobalFileStruct.wFlags |= wFlags;

   AssertE(GLAddObject(lhFileList,(LPSTR) &GlobalFileStruct));

   return;

}
#endif														

/*
 * fnGetBootFiles
 * --------------
 *
 * Function will place the filenames of the needed boot files into the
 * file copy list. The boot files needed depend on whether we're setting up
 * on a 286 or 386 machine.
 *
 * EXIT: None.
 *
 */
void fnGetBootFiles()
{
   char   szTmpBuf[MAX_FILE_SPEC];

   /* We need the appropriate kernel and dosx. */

   if ( fnGetProcessor() >= 0x386 )
   {
      if (! infGetProfileString(NULL,"winexec","krnl386",
                                szTmpBuf,sizeof(szTmpBuf)) )
      {
         char *sptr = SERR_004;
         fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
      }

      MOVE_FILE_TO_LIST(szTmpBuf,gohSetupSystemPath)
   }

   if (! infGetProfileString(NULL,"winexec","krnl286",
                             szTmpBuf,sizeof(szTmpBuf)) )
      {
         char *sptr = SERR_005;
         fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
      }

   MOVE_FILE_TO_LIST(szTmpBuf,gohSetupSystemPath)

   if (! infGetProfileString(NULL,"winexec","dosx",
                             szTmpBuf,sizeof(szTmpBuf)) )
      {
         char *sptr = SERR_006;
         fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
      }

   MOVE_FILE_TO_LIST(szTmpBuf,gohSetupSystemPath)

   /*  If we find that the CD-ROM extensions are installed we'll need to
    *  copy lanman10.386
    */

   if ( IsCDROMDriverInstalled() ) {
      if (! infGetProfileString(NULL,"special_adapter","cdrom",
                                szTmpBuf,sizeof(szTmpBuf)) )
      {
         char *sptr = SERR_007;
         fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
      }

      MOVE_FILE_TO_LIST(szTmpBuf,gohSetupSystemPath)
   }

}

/* AddOldAppFonts()
 *
 * Adds the old app fonts to the list of files to be copied.  First looks in
 * display's source .inf file, then looks in SETUP.INF.
 *
 * ENTRY:   pDisplay - Pointer to display information structure.
 *
 * EXIT:    void
 *
 * N.b., this function's behavior must match the behavior of
 * dsumaint.c!fnGetOldAppFonts().
 */
static void AddOldAppFonts(PDISPLAYTYPE pDisplay)
{
   int iField;
   int nCodepage;
   OHANDLE ohOriginal;
   BOOL bTranslTemporary;
   BOOL bContextSwitched = FALSE;
   PINF pinfSectP;
   char szSectName[MAX_SECT_NAME_LEN];
   char szTmpBuf[128];

   /* Use display's source .inf file, and keep track of original default .inf
    * file.
    */
   ohOriginal = UseDisplaysInfFile(pDisplay);

   /* Calculate field number based on codepage value. */
   nCodepage = atoi(pDisplay->szCodepage);

   /* Codepages 850, 861, and 865 use xxx850.FON, and codepages 437, 860, and
    * 863 use xxxWOA.FON.
    */
   if (nCodepage == 850 || nCodepage == 861 || nCodepage == 865)
      iField = 2;
   else
      iField = 1;

   strcpy(szSectName, FileName(pDisplay->szOldAppFontsSect));

   if (! (pinfSectP = infFindSection(NULL, szSectName)))
   {
      /* Try to go to setup.inf if possible, but before - translate grabber
       * name.
       */
      if (pDisplay->uFlags & UPG_OEM_DRIVER)
      {
         fnTranslateName(gPinf, szSectName, TRUE);

         SetDefaultInfObject(gohSetupInf);
         bContextSwitched = TRUE;
         bTranslTemporary = SwitchTranslation(FALSE);
         pinfSectP = infFindSection(gPinf, szSectName);
      }

      /* Now we tried correct section name in oemsetup.inf and setup.inf and
       * failed.  Use VGA section name as default.
       */
      if (! pinfSectP)
      {
         /*
          * N.b., notice that the current .inf object should be setup.inf,
          * because even if it was oemsetup.inf, we switched back.
          */
         strcpy(szSectName, VGA_WOA_SECTION);
         pinfSectP = infFindSection(NULL, FileName(szSectName));
      }
   }

   while (pinfSectP)
   {
      if (infParseField(pinfSectP, iField, szTmpBuf, sizeof(FILESPEC))
          && szTmpBuf[0])
         MOVE_FILE_TO_LIST(szTmpBuf, gohSetupSystemPath)

      pinfSectP = infNextLine(pinfSectP);
   }

   /* Restore .inf object context if was switched. */
   if (bContextSwitched)
      SwitchTranslation(bTranslTemporary);

   /* Restore the original default .inf file. */
   SetDefaultInfObject(ohOriginal);
}


/*
 * fnAddDisplayFiles
 * -----------------
 *
 * Function will add all needed display related files to the approtiate file copy lists
 * depending on whether the file is to be copied to the windows root or system sub-dir.
 * Information about the particular display were setting up is contained in the
 * pGI->Display data structure.
 *
 * ENTRY:
 *
 *        pDisplay        - pointer to display information structure
 *
 * EXIT: None.
 *
 * N.b., fnAddDisplayFiles() avoids adding the OEM font and the old app fonts
 * if a new codepage is being installed.  These fonts will be added during
 * new codepage processing in fnCopyFiles().
 */
void fnAddDisplayFiles(pDisplay)
PDISPLAYTYPE pDisplay;
{
   OHANDLE  ohInfLogocode, ohInfLogodata, ohInfTemporary;
   PINF     pinfSectP;
   char     AspectRatioF[15];
   char     szTmpBuf[128];
   BOOL     bTranslTemporary;
   BOOL     bNewCodepage;

   /*
    * At first put to the list files which we always want to copy
    *
    * N.b.: if we use MOVE_STRUC - we are using flag which can show that
    *   name was translated. We don't want to use translation again so
    *   flag in GlobalFileStruct is set to not remap.
    */

   MOVE_STRUC_TO_LIST(pDisplay->Drv,gohSetupSystemPath)
   MOVE_STRUC_TO_LIST(pDisplay->Fixfon,gohSetupSystemPath)
   MOVE_STRUC_TO_LIST(pDisplay->Sysfon,gohSetupSystemPath)
   MOVE_STRUC_TO_LIST(pDisplay->Grb286,gohSetupSystemPath)

   /* Here's an awful side-effect.  We depend upon the file name of the
    * windowed DOS box font only being filled in when the codepage is
    * changed.
    */
   bNewCodepage = pDisplay->WOAfon.szFile[0];

   if (! bNewCodepage)
       MOVE_STRUC_TO_LIST(pDisplay->Oemfon,gohSetupSystemPath)

   if (gbIs386)
   {
      MOVE_STRUC_TO_LIST(pDisplay->Vdd,gohSetupSystemPath)
      MOVE_STRUC_TO_LIST(pDisplay->Grb386,gohSetupSystemPath)
   }

   /*
    * Logo files are handled specially.
    * --------------------------------
    * We always copy them, but from different sources and with different names.
    *
    * - If we have non-OEM display - just copy them from source disks
    *   using filenames from GI structure.
    *
    * - The same thing is happening with preserved OEM display. Only note
    *   that name in GI structure are from hdwr detection in this case.
    *
    * - If we have OEM display and copying it - we always(!) want to translate
    *   logo names used there. To achieve it we pass FALSE as last parameter
    *   to translation function. Doing so we processed correctly OEMs who
    *   put logo in their disks. Only these OEMs will be hosed who renamed
    *   their logo files in special way. We will use them intact.
    *
    */

   ohInfLogodata = ohInfLogocode = 0;
   if ( pDisplay->uFlags & UPG_OEM_DRIVER )
     if ( gbWin3to31 && (pDisplay->uFlags & UPG_OEM_PRESERVED) )
       ohInfLogodata = ohInfLogocode = gohSetupInf;
     else
     {
        if ( fnTranslateName(gPinf,pDisplay->szLogodata,FALSE) )
           ohInfLogodata = gohSetupInf;

        if ( fnTranslateName(gPinf,pDisplay->szLogocode,FALSE) )
           ohInfLogocode = gohSetupInf;
     }

   VirtualFileCopy(pDisplay->szLogodata,gohSetupSystemPath, 0,
                        ohInfLogodata,0);
   VirtualFileCopy(pDisplay->szLogocode,gohSetupSystemPath, 0,
                        ohInfLogocode, 0);


   /*
    * If we are upgrading Windows and display driver is preserved
    * we need to copy only (!) translated files and don't need to copy
    * all others.
    * in this case we will return at that point
    * If it's OEM driver installation - switch on translation in VirtualCopy
    *
    */
   if ( pDisplay->uFlags & UPG_OEM_DRIVER )
     if ( gbWin3to31 && (pDisplay->uFlags & UPG_OEM_PRESERVED) )
        return;
      else
        SwitchTranslation(TRUE);

   if (pDisplay->szOptModSect[0])
      fnGetOptionalFiles(pDisplay->szOptModSect);

   /*
    * Now, let's get oldapp fonts.
    * N.b. : We have to use saved earlier section name, because grabber
    * name can be translated at this point.
    */

   if (gbIs386 && ! bNewCodepage)
      AddOldAppFonts(pDisplay);

   /*
    * Add user fonts to the list of files to copy if we're in
    * maintenance mode.
    *
    * Complication is in that if OEMSETUP.INF doesn't contain [fonts] section
    * we want to take it from setup.inf .
    * To achieve that we have to be really careful, performing following:
    * - If section not found in current .inf object - switch to setup.inf and
    *   save handle of current object.
    * - Switch translation off and save current state of switch
    * - Perform fonts retrieving
    * - restore context
    */

   if (gbIsMaint)
   {
      ohInfTemporary = 0;
      pinfSectP = infFindSection(NULL, GPSZUSER_FONTS_SECT);

      /* If section not found in OEM inf object - temporarily switch to ours */
      if ( ! pinfSectP && pDisplay->uFlags & UPG_OEM_DRIVER )
      {
         ohInfTemporary = SetDefaultInfObject(gohSetupInf);
         pinfSectP = infFindSection(NULL, GPSZUSER_FONTS_SECT);
         bTranslTemporary = SwitchTranslation(FALSE);
      }

      /*
       * Now, run through fonts section and add fonts with matching aspect
       * ratios.
       */

      while (pinfSectP)
      {
         infParseField(pinfSectP, ASPECT_RATIO_FIELD,
                       AspectRatioF,sizeof(AspectRatioF));

         if ((! strcmpi(pDisplay->szAspect, AspectRatioF)) ||
             (! strcmpi(CSCALE,AspectRatioF)))
         {
            if (infParseField(pinfSectP, GENERAL_DRIVER_FIELD,
                              szTmpBuf,sizeof(FILESPEC)))
               MOVE_FILE_TO_LIST(szTmpBuf,gohSetupSystemPath)
         }

         pinfSectP = infNextLine(pinfSectP);
      }
      /* If we switched temporarily to setup.inf - switch back */
      if ( ohInfTemporary )
      {
         SetDefaultInfObject(ohInfTemporary);
         SwitchTranslation(bTranslTemporary);
         ohInfTemporary = 0;
      }

      /* Finally, if we're in maintenance mode, we need win.cnf from disk 1.
       * We 'll set flag check for existance - so if win.cnf presents
       * avoid excessive copying
       */

      VirtualFileCopy("1:win.cnf",gohSetupSystemPath,
                      0, gohSetupInf, GLF_CHECK_EXISTANCE);

   } /* End if Maint */

   /* Switch back translation layer        */

   if ( pDisplay->uFlags & UPG_OEM_DRIVER )
      SwitchTranslation(FALSE);

} /* End proc fnAddDisplayFiles */


/*
 * fnGetOptionalFiles
 * ------------------
 *
 * Function takes an OptionalModSection identifier and parses the section for any files that
 * need to be copied.
 *
 * ENTRY: szOptModSect - Pointer to string identifing section to be parsed.
 *
 * EXIT: None.
 *
 */
void fnGetOptionalFiles(szOptModSect)
char     *szOptModSect;
{
   PINF pinf;
   char szFileBuf[MAX_SYS_INF_LEN];
   char szDstBuf[MAX_SYS_INF_LEN];
   OHANDLE ohDest;

   pinf = infFindSection(NULL,szOptModSect);
   while( pinf)
   {

      if ( infParseField(pinf,1,szFileBuf,sizeof(FILESPEC)) && szFileBuf[0] )
      {

         ohDest = gohSetupSystemPath;

         if ( infParseField(pinf,2,szDstBuf,sizeof(szDstBuf)) )
            if (! strcmpi(szDstBuf,GPSZROOT) )
               ohDest = gohSetupPath;

         MOVE_FILE_TO_LIST(szFileBuf,ohDest)

      }

      pinf = infNextLine(pinf);

    }

}

/*
 * fnFieldsToList
 * --------------
 *
 * Function will take a list of files of the form foo1,foo2,foo3 ect.
 * and will put them into the list of the type defined by the first
 * function argument.
 *
 * ENTRY:szFileName-This is a char to the file list of the form foo1,foo2,foo3 ect.
 *
 * EXIT: None.
 *
 */
void fnFieldsToList(char *szFileLine,OHANDLE ohDest)
{
   register unsigned  n = 1;
   PINF               pInf = szFileLine;
   FILESPEC           szFileBuf;

   while (infParseField(pInf, n++, szFileBuf,sizeof(FILESPEC)))
         MOVE_FILE_TO_LIST(szFileBuf,ohDest)

}


/*
 * fnSectionToSystemList
 * ---------------------
 *
 * Function will take a section with filenames and will put them
 * into the list of files.
 *
 * ENTRY:szFileName-This is a char to the file list of the form foo1,foo2,foo3 ect.
 *
 * EXIT: None.
 *
 */
void fnSectionToSystemList(char *szSection,int iField)
{
   register unsigned  n = 1;
   PINF               pInf;
   char               szFileBuf[64];

   pInf = infFindSection(NULL,szSection);
   while (pInf)
   {
     if (infParseField(pInf, iField, szFileBuf,sizeof(FILESPEC)) && szFileBuf[0])
         MOVE_FILE_TO_LIST(szFileBuf,gohSetupSystemPath)
     pInf = infNextLine(pInf);
   }

   return;

}


/*
 * SwitchTranslation
 * -----------------
 *
 * Switch functioning of translation layer on/off
 *
 */
 BOOL SwitchTranslation(BOOL bNew)
 {

   BOOL bOld;
   bOld = bTranslationIsOn ;
   bTranslationIsOn = bNew;

   return bOld;

 }



/* void fnRename(char *szOrig, char *szNew, char *szSub);
 *
 * The system.ini and win.ini files are called win.src and system.src. This
 * is needed so that network setup will work properly. This function will
 * rename these files to their correct filenames, ie. system.ini and
 * win.ini.
 *
 * ENTRY: szOrig - Original or present name of the file.
 *
 *        szNew  - New name of file. What it will be renamed to.
 *
 *        szSub  - Name of system subdirectory if applicable.
 *
 * EXIT:  None.
 *
 * SPECIAL NOTE: In the case of a win 2.X upgrade a win.ini will already
 *               exist. for this reason, I'm checking to see if a win.ini
 *               does exist and if it does, I'm just going to delete the
 *               win.src
 *
 */
void fnRename(szOrig, szNew, szSub)
char   *szOrig;
char   *szNew;
char   *szSub;
{
   char      szFrom[MAXPATHLEN];
   char      szTo[MAXPATHLEN];

   ExpandFileName(GPSZROOT,szFrom);
   if ( szSub )
      catpath(szFrom,szSub);

   strcpy(szTo,szFrom);
   catpath(szFrom,szOrig);
   catpath(szTo,szNew);

   // If were dealing with win.ini or system.ini and they already exists then
   // we'll just delete the .src file and use the old win.ini or system.ini.

   if ((! stricmp(szNew,GPSZWININI)) || (! stricmp(szNew,GPSZSYSINI))) {
      if ( gbWin3to31 || gbIsUpgrade ) {
         if ( FindAnyFile(szTo) ) {
            DosDelete(szFrom);
            return;
         }
      }
   }
   DosRename(szFrom,szTo);
}

/*
 *  GAS_GAUGE manipulating functions
 *
 */
void InitGasGauge(int iFilesToCopy)
{
   int   i;

   // if Maintenance mode don't use gas gauge
   if (gbIsMaint)
      return;

   //
   // Init globals used for gas gauge
   //
   giTotalFilesToCopy = iFilesToCopy;
   giNumFilesSoFar = 0;
   gbUseGasGauge = TRUE;

   //
   // Draw Gas gauge window
   //
   for ( i=0 ; i < GG_WIN_HEIGHT ; i++ )
      TextOutAbs(GG_WIN_LEFT,(BYTE)(GG_WIN_TOP+i),GG_Window[i],
                                       GG_WIN_LENGTH,STDWINDOWCOLOR);
   //
   // Write "Copying Files..." message
   //
      TextOutAbs(GG_WIN_LEFT+3,GG_WIN_TOP+1,szCopyingFiles,
                                    strlen(szCopyingFiles),STDWINDOWCOLOR);

   //
   // Write "0" in percent field
   //
   TextOutAbs(GG_PRCNT_FLD_X, GG_PRCNT_FLD_Y, "  0", 3, STDWINDOWCOLOR);
}


void UpdateGasGauge(void)
{
   static int iCP = 0;
   int        iHalfChar = 0;
   int        iWholeChars = 0;
   long       iPercent;
   int        i = 0;
   char       szPercent[3+1]; // 3 digits + NULLCHAR
   char       szGasGauge[GG_GAUGE_LENGTH+1];
   char       *pszGasGauge = szGasGauge;

   if (! iCP )
      iCP = GetCodePage();

   // Another file has been copied
   giNumFilesSoFar++;

   // This does not check that giTotalFilesToCopy is NOT equal to 0,
   // but it should never be.
   iPercent = ((long)giNumFilesSoFar * 1000L) / (long)giTotalFilesToCopy;
   if ((iPercent % 10) >= 5)
      iPercent += 5;
   iPercent /= 10;

   if (iPercent < 100)
      {
      i++;
      szPercent[0] = ' ';
      if (iPercent < 10)
         {
         i++;
         szPercent[1] = ' ';
         }
      }
   itoa ((int)iPercent,&szPercent[i],10);

   TextOutAbs(GG_PRCNT_FLD_X, GG_PRCNT_FLD_Y, szPercent, strlen(szPercent),
      STDWINDOWCOLOR);

   iWholeChars = ((int)iPercent) / 2;
   iHalfChar = ((int)iPercent) % 2;

   for ( ; iWholeChars > 0 ; iWholeChars-- )
      *pszGasGauge++ = TWO_PERCENT_BAR;

   if ( (iCP != 850) && (iCP != 852) ) {
      if (iHalfChar)                       // Intl folks say we cannot use for 850/852
         *pszGasGauge++ = ONE_PERCENT_BAR;
   }

   *pszGasGauge = NULLCHAR;

   TextOutAbs(GG_GAUGE_POS_X, GG_GAUGE_POS_Y, szGasGauge, strlen(szGasGauge),
      GASGAUGECOLOR);

}

/* BOOL fnDoWeOverWrite(PDOUBLE_VERINF  lpVer);
 *
 * When setup in installing drivers in maint mode or is doing an upgrade of an older
 * version of windows this function can be called to query the user as to which
 * version of a file should be used (copied.) From maint mode, this function is called
 * if a new driver to be installed already exists in the users windows installation.
 * During an upgrade, this function is only called if setup determines that a newer
 * version of a driver already exists in the users windows directory.
 *
 * ENTRY: lpVer - Pointer to version information structure. This structure
 *                contains all version information on the existing file
 *                being replaced and the new file being installed.
 *
 * EXIT: BOOL - TRUE if user choose "Yes replace my driver."
 *              FALSE if user said "No don't replace my driver."
 *
 */
BOOL fnDoWeOverWrite(lpVer)
PDOUBLE_VERINF  lpVer;
{
   register int   iKey = 0;
   char           szType[VER_MAX_OUT][TWINLENGTH];
   char           *apszType[VER_MAX_OUT];
   char           szPath[MAXPATHLEN+MAX_FILE_SPEC+1];
   char           szTemp[128];
   int            i,iOut;
   DWORD          dwFlags;
   LPSTR          lpszSrc = NULL;

   if ( gbWin3to31 )
     {

	   dwFlags = lpVer->dwErrorFlags;

      /* If this is Express or Auto setup - we never come up with dialog
       * Logic is :
       * If conflict was caused by version - no retry, otherwise - replace
       */

      if ( gInstallMode != FULL )
         return (dwFlags & VIF_SRCOLD ? FALSE : TRUE);

      // We are forced to check the very special case.
      // MM folks acciodentally put the wrong language stamp in ver 1.0
      // We have to ignore that.
      if ( IsSpecialVerMismatch(lpVer) )
         return TRUE;

      for(i=0;i<10;i++)
      {
         szType[i][0] = '\0';
         apszType[i] = szType[i];
      }

      // We have pointers to version information structures in DOUBLE-VERSION
      // structure. Memory was allocated by caller - so we don't worry about it.
      // In first element of array we put version of new file
      // In second - of existing file which will be replaced ( or not )

      lstrcpy(szPath,lpVer->szPathExisting);
      catpath(szPath,lpVer->szFileName);

      CreateVerInfoStrings(szPath,lpVer->lpVersionOld,lpVer->dwLangCPOld,
                           szTemp,szType[2],TWINLENGTH);

      strncat(strcpy(szType[1],szCurrent),szTemp,TWINLENGTH-strlen(szCurrent));

      lstrcpy(szPath,lpVer->szPathExisting);
      catpath(szPath,lpVer->szNewFileName);

      CreateVerInfoStrings(szPath,lpVer->lpVersionNew,lpVer->dwLangCPNew,
                           szTemp,szType[4],TWINLENGTH);
      strncat(strcpy(szType[3],szProposed),szTemp,TWINLENGTH-strlen(szProposed));

      lstrcpy(szType[0],lpVer->szFileName);

      // Now we can fill screen fields with reasons for conflict
      // Nb : it can be up to 5 possible output strings

      iOut = 5; i = 0;
	   dwFlags = lpVer->dwErrorFlags;

      while ( VerErrTable[i].dwFlag)
      {
        if ( dwFlags & VerErrTable[i].dwFlag)
        {
          lpszSrc = VerErrTable[i].lpszMessage;
          MyLstrcpyn((LPSTR)szType[iOut],lpszSrc,TWINLENGTH-1);
          *(szType[iOut]+TWINLENGTH) = '\0';
          iOut++;
          if ( iOut > VER_MAX_OUT)
            break;

        }
        i++;
      }

      fnSaveScreen();       

      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawInfoText(DoWeOverWriteUpgrade,apszType,&StdColors);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,ReplaceOpt,ExistingOpt,ExitOpt,NULL);

      fnFlushKeys();

      while ( iKey != ENTER && iKey != ESC )
      {
         if (iKey == F3)
         {
            if ( gbIsNetAdministrator ) 
               fnPaintErrorText(CopyNotComplete, NULL, NON_FATAL, EnterOpt,
                                 ExitOpt, 0);
            else
               fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, ExitOpt,
                                 EnterOpt, 0);
         }
         iKey = fnMyGetc();
      }

      fnRestoreScreen();            // Restore stuff underneath.

      if ( iKey == ENTER )
         return FALSE;
      else
         return TRUE;
     }
    else
     return TRUE;
}


/* BOOL fnCheckForExistence(char *szFile, char *szFileType, char *szDesc);
 *
 * This function will check for the existence of a given file. If it is found to exist,
 * the user will be prompted as to whether or not the file should be replaced.
 *
 * ENTRY: szFile - pointer to filename whose existence will be checked
 *        szFileType - pointer to string describing filetype (display, mouse,
 *                     etc.)
 *
 * EXIT: Function returns FALSE if the driver either does not exist or
 *       is to be replaced. TRUE if driver exists and is not to be replaced.
 *
 */
BOOL fnCheckForExistence(szFile,szFileType,szDesc)
char   *szFile;
char   *szFileType;
char   *szDesc;
{
   extern char    *szUnknown;
   char    szExisting[MAXFILESPECLEN];
   char    szType[7][MAX_OPTION_LEN+1];
   char    szVer[8] = "", szSubVer[8] = "";
   char    *apszType[7] ;
   register int   iKey = 0;
   VOID FAR *lpVer;
   DWORD    dwLangCP;

   int      i;
   struct   stat  FileInfo;
   struct   tm    *ptm;

   /* Clean output array                                         */
   for ( i=0; i < 7; i++)
   {
      *szType[i] = '\0';
      apszType[i] = szType[i];
   }

   /* Create fully qualified file name in system subdirectory    */
   OBJECT2PATH(gohSetupSystemPath,szExisting);

   if ( IS_DRIVE_FIRST(szFile) )
      catpath(szExisting,szFile+2);
   else
      catpath(szExisting,szFile);

   if ( !FindAnyFile(szExisting) )
      return FALSE;

   /* OK - file already exists - fill out options text           */

   strcpy(szType[0],szFileType);

   /* Now we use Version API call to extract version from file   */

   strcpy(szType[1],szUnknown);
   strcpy(szType[2],FileName(szFile));

   /* Get file version field from stamp                          */
   if ( LoadVersion(szExisting,&lpVer,&dwLangCP) )
   {
      ExtractVerField(lpVer,"FileVersion",dwLangCP,szType[1],MAX_OPTION_LEN);
      FFREE(lpVer);
   }

   strncpy(szType[3],szDesc,MAX_OPTION_LEN);
   szType[3][MAX_OPTION_LEN] = '\0';

   /* Get file size and date of creation                         */
   if ( stat(szExisting,&FileInfo) == 0 )
   {
     sprintf(szType[4],"%-8ld",FileInfo.st_size);

     ptm = localtime(&FileInfo.st_atime);
     sprintf(szType[5],"%02d/%02d/%02d",ptm->tm_mon+1,ptm->tm_mday,ptm->tm_year % 100 );

   }

   /* Now we have information in array and can ask user what to do*/

   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawInfoText(DoWeOverWriteMaint,apszType,&StdColors);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,ReplaceOpt,ExistingOpt,NULL);

   fnFlushKeys();

   while ( iKey != ENTER && iKey != ESC )
      iKey = fnMyGetc();

   CLRSTDFOOTER(STDFOOTERCOLOR);
   CLRSTDSTATUS(STDFOOTERCOLOR);

   if ( iKey == ENTER )    // Enter to keep existing driver. else replace.
      return TRUE;
   else
      return FALSE;

}

/*
 * CreateVerInfoStrings
 * --------------------
 * Routine creates two file info lines with following format:
 * file : Version XXXXXXXXX  Language : XXXXXXXXXXXX
 *        nnnnnnnn  bytes    dd/mm/yy hh:mm PM
 *
 * Is used for creating screen displaying info about two files in
 * conflict during upgrade
 *
 * ENTRY :
 *       pszFile - fully qualified file name
 *       lpVer   - pointer to loaded Ver info block for the file
 *       dwLangCP- Language/CodePage code which is used for retrieving
 *       pszStr1,2 - line buffers
 *       iMaxLength - Limit for line length
 *
 */

void CreateVerInfoStrings(PSTR pszFile,VOID FAR *lpVer,DWORD dwLangCP,
                          PSTR pszStr1,PSTR pszStr2,int iMaxLength)
{
   char  szLanguage[32], szVersion[32], szTemp[128];
   int   iLang;
   DWORD dwLangs[64];
   struct   stat  FileInfo;
   struct   tm    *ptm;
//   char     *pszAMPM[2]={"am","pm"};
   int      iAMPM, hr;

   szTemp[0] = '\0';

   /* Extract version name for the file                        */
   ExtractVerField(lpVer,"FileVersion",dwLangCP,szVersion,31);

   /* extract array of languages                               */
   iLang = ExtractVerLanguages(lpVer,dwLangs);

   strcpy(szLanguage,szUnknown);

   /* If file supports more than 1 language - put "multiple"   */
   if ( iLang > 1 )
      strcpy(szLanguage,szMultiple);
   else
      {
       if ( iLang == 1 )
         VerLanguageName(LOWORD(dwLangs[0]),(LPSTR)szLanguage,(sizeof(szLanguage)-1));
      }

   /* Create first line using external format specification    */
   sprintf(szTemp,szFileVerFormat,szVersion, szLanguage);
   strncpy(pszStr1,szTemp,iMaxLength);

   szTemp[0] = '\0';

   /* Get file size and date of creation                       */
   if ( stat(pszFile,&FileInfo) == 0 )
   {
     ptm = localtime(&FileInfo.st_atime);

     hr = ptm->tm_hour;
     iAMPM = hr / 12 ;
     if ( ! (hr = hr - 12*iAMPM ))
        hr = 12;

     /* Create second line using external format specification */
     sprintf(szTemp,szFileSizeTmFormat,
             FileInfo.st_size,ptm->tm_mon+1,ptm->tm_mday,ptm->tm_year % 100,
             hr,ptm->tm_min
             ,""
//             ,pszAMPM[iAMPM]
            );

     strncpy(pszStr2,szTemp,iMaxLength);

   }

}
