/*
 * dsuoem.c  Functions that support OEM driver installations under
 *           win 3.X. Setup for 3.X needs to deal with 2.X drivers as
 *           well as 3.X OEM drivers.
 *
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * March 6, 1989
 * 
 * Description:
 *
 * Use
 *
 * Special Information
 *
 * Modification History
 *
 *  09/09/91 VS Changes related to new .inf handling and copy code
 *
 *  3/6/89, Mike Colee initial coding.
 */

#include <dos.h>
#include <fcntl.h>
#include <sys\types.h>
#include <sys\stat.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <process.h>
#include <string.h>
//#include <direct.h>
#include <malloc.h>

#include "dsu_hdr.h" // standard header for DOS portion of setup
#include "oeminf.h"

/* Local function prototypes */

BOOL fnGetUserSelectedOEM(PSYSINFTYPE pGI,char *DiskInfStr, char *szInfSect, int iFunc_ID);

/* BOOL fnSelectThirdPartyDriver(unsigned Func_ID, PSYSINFTYPE  pGI);
 *
 * Function is called when user selects the (other OEM provided disk option)
 * from a windows driver selection menu. This function will determine which
 * OEM driver we need to prompt for and prepare for the function call that
 * Will allow the user to select an OEM driver.
 * 
 * 
 * ENTRY: Func_ID - Defines which windows module the OEM disk will
 *                  provide. Will be NEW_DISP, NEW_MOUSE, NEW_KEYB,
 *                  NEW_LANG,NEW_NET, or NEW_DLL.
 *
 *        pGI     - Pointer to global system information structure
 *                  (All system info is stored here.)
 * 
 * EXIT: No formal return value.
 * 
 *
 */
BOOL fnSelectThirdPartyDriver(Func_ID, pGI)
unsigned    Func_ID;
PSYSINFTYPE pGI;
{
   char     *DiskInfoStr;
   char     *szInfSect;

   switch(Func_ID) {
      case NEW_DISP:
         DiskInfoStr = OEM_DisplayDriver;
         szInfSect = GPSZDISPLAY_SECT;
         break;                             
      case NEW_MOUSE:                        
         DiskInfoStr = OEM_MouseDriver;                 
         szInfSect = MOUSE_SECT;
         break;                               
      case NEW_KEYB:                            
         DiskInfoStr = OEM_KeybDriver;
         szInfSect = GPSZKEYTYPE_SECT;
         break;
      case NEW_LANG:
         DiskInfoStr = OEM_LangDriver;
         szInfSect = LANGUAGE_SECT;
         break;
      case NEW_NET:
         DiskInfoStr = OEM_NetDriver;
         szInfSect = NETWORK_SECT;
         break;
      case NEW_DLL:
         DiskInfoStr = OEM_KeybDLL;
         szInfSect = GPSZKEYBOARD_TABLES_SECT;
         break;
   }

   /* Now, Allow user to define location of OEM drivers, Allow selection
      from list of drivers, return name of selected OEM driver. */
   
   return(fnGetUserSelectedOEM(pGI,DiskInfoStr,szInfSect,Func_ID));
}

/* BOOL fnGetUserSelectedOEM(PSYSINFTYPE pGI,char *DiskInfStr, char *szInfSect, int iFunc_ID);
 *
 * Function is called only from fnSelectThirdPartyDriver(). Function will
 * will prompt for the OEM diskette and display a list of drivers
 * available on that disk. The User may then select a driver from the
 * displayed list.
 * 
 * ENTRY: pGI          - Pointer to global information structure.
 *
 *        szDiskInfStr - Pointer to String describing what type of OEM driver
 *                       we're going to be selecting.
 *
 *        szInfSect    - Pointer to string describing the .inf section. ie
 *                       [display], [pointing.devices], etc.
 *
 *        iFunc_ID     - An integer value denoting the type of driver we
 *                       are selecting.
 *
 * EXIT: Returns TRUE is an OEM driver was successfully chosen, located,
 *       and installed. FALSE otherwise.
 *
 */
BOOL fnGetUserSelectedOEM(pGI,DiskInfStr,szInfSect,iFunc_ID)
PSYSINFTYPE   pGI;
char          *DiskInfStr;
char          *szInfSect;
int           iFunc_ID;
{
   char       szOEMPath[MAXPATHLEN], szOEMFilePath[MAXPATHLEN+MAX_FILE_SPEC+1];
   char       szSavePath[MAXPATHLEN];
   char       szNewOEMInfFileName[MAX_NET_PATH];
   char       szInfFileName[MAX_FILE_SPEC];
   PINF       OEMinf;
   BOOL       bRetVal = FALSE, bNewFile ;
   OHANDLE    ohOEM, ohOEMPath, ohOldInf;
   unsigned   *puFlags = NULL;

   strcpy(szOEMPath, OEM_DEFAULT_PATH);
   strcpy(szSavePath, szDiskPath);  // Save old disk path for future restore.

   while (! bRetVal)
   {
      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawInfoText(PromptOEMDisk, &DiskInfStr, &StdColors);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR, EnterOpt, HelpOpt, ExitOpt,
                           EscOpt, NULL);
      if (!fnEditor(PromptOEMDisk, PromptDiskHelp, szOEMPath, ESC_OPT, TRUE, FALSE))
         break;

      strcpy(szDiskPath, szOEMPath);   // Update global path buffer.

      CLRSTDFOOTER(STDFOOTERTEXTCOLOR);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR, szDiskReadStatus, NULL);
      
      /* Now, let's see if they have provided us with an oemsetup.inf file. */

      strcpy(szOEMFilePath, szOEMPath);
      catpath(szOEMFilePath, OEMINFFILE);

      if ( (OEMinf = infOpen(szOEMFilePath)) && (OEMinf != (PINF)-1) )
      {
         /*
          *  If an oemsetup.inf file exists, open it.
          */

         gbIsOEMInf = TRUE;

         /* Copy the new OEM .inf file                            */

         if (!( ohOEM = CopyNewOEMInfFile(szOEMFilePath, szNewOEMInfFileName) ))
         {
            fnPaintErrorText(OEMInfCopyFailed, NULL,
                             NON_FATAL, ExitOpt,EnterOpt, 0);
            gbIsOEMInf = FALSE;

            continue;
         }

         strcpy(szInfFileName,FileName(szNewOEMInfFileName));

         /* If returned buffer contains fully qualified name - then
          * file was copied and not found in system directory.
          * In this case we want to create new object and new path
          */

         bNewFile = ( *szNewOEMInfFileName != '\0');

         if ( bNewFile )
         {

            /* Add new path to the our list                       */
            ohOEMPath = GLAddObject(GetPathListHandle(),(LPSTR) szOEMPath);

            /* Add newly copied file to our global list           */
            ohOEM = AddOEMToList(szInfFileName,ohOEMPath, OEMinf);
            AssertE(ohOEM);

         }

         /* Set loaded inf object as default for ChooseAltDevice  */
         ohOldInf = SetDefaultInfObject(ohOEM);

         if (fnChooseAltDevice(pGI, &DiskInfStr, OEMDriverChoice,
                               OEMDeviceHelp, iFunc_ID, szInfSect, NO_OEM))
         {
            /* Store the new OEM .inf handle.                     */

            switch (iFunc_ID)
            {
               case NEW_MACHINE:
                  pGI->Machine.ohInfFile = ohOEM;
                  puFlags = &pGI->Machine.uFlags ;
                  break;

               case NEW_DISP:
                  pGI->Display.ohInfFile = ohOEM;
                  puFlags = &pGI->Display.uFlags;
                  break;

               case NEW_MOUSE:
                  pGI->Mouse.ohInfFile = ohOEM;
                  puFlags = &pGI->Mouse.uFlags;
                  break;

               case NEW_KEYB:
                  pGI->Keyboard.ohInfFile = ohOEM;
                  puFlags = &pGI->Keyboard.uFlags;
                  break;

               case NEW_LANG:
                  pGI->Language.ohInfFile = ohOEM;
                  break;

               case NEW_NET:
                  pGI->Network.ohInfFile = ohOEM;
                  puFlags = &pGI->Network.uFlags;
                  break;

               default:
                  break;
            }

            bRetVal = TRUE;

            if (puFlags)
            {
               *puFlags &= ~UPG_OEM_PRESERVED;
               *puFlags |= UPG_OEM_DRIVER;
            }
         }

         /* Reset previous defult inf object                      */
         SetDefaultInfObject(ohOldInf);

         gbIsOEMInf = FALSE;

         /* Only now we can check if we really used this new object
          * we created . If not - delete it from the list of inf objects
          */

         if ( !bRetVal && bNewFile )
         {
            GLDeleteObject(GetInfListHandle(), ohOEM);
            GLDeleteObject(GetPathListHandle(), ohOEMPath);

            DosDelete(szNewOEMInfFileName);
         }

      }
      else
         fnPaintErrorText(OemInfNotFound, NULL, NON_FATAL, ExitOpt, EnterOpt, 0);
   }

   strcpy(szDiskPath, szSavePath);  
   return(bRetVal);
}

/* BOOL fnSelectOEMmachine(PSYSINFTYPE  pGI);
 *
 * Function is called only from fnChooseAltMachine(). Function will
 * will prompt for the OEM diskette and display a list of machine entries
 * available on that disk. The User may then select a machine from the
 * displayed list.
 * 
 * ENTRY: npszSysDescript - List of string pointers. These will be
 *                          updated with the description strings of the
 *                          drivers that are associated with machine
 *                          that is chosen.
 *
 * EXIT: Returns TRUE is an OEM Machine was successfully chosen, located,
 *       and installed. FALSE otherwise.
 *
 */
BOOL fnSelectOEMmachine(pGI)
PSYSINFTYPE  pGI;
{
   char  szOEMPath[MAXPATHLEN];
   char  szSavePath[MAXPATHLEN];
   PINF  OldInf;
   PINF  OEMinf;
   BOOL  bRetVal = FALSE;
   char  szNewOEMInfFileName[MAX_NET_PATH];

   OHANDLE ohOEM, ohNewPath;

   strcpy(szOEMPath, OEM_DEFAULT_PATH);
   strcpy(szSavePath, szDiskPath);  // Save old disk path for future restore.

   while (! bRetVal)
   {
      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawInfoText(PromptOEMDisk, &OEM_Machine, &StdColors);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR, EnterOpt, HelpOpt, ExitOpt,
                           EscOpt, NULL);
      if (!fnEditor(PromptOEMDisk, PromptDiskHelp, szOEMPath, ESC_OPT, TRUE, FALSE))
         break;

      CLRSTDFOOTER(STDFOOTERTEXTCOLOR);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR, szDiskReadStatus, NULL);

      strcpy(szDiskPath, szOEMPath);   // Update global path buffer.
      
      /* Now, let's see if they have provided us with an oemsetup.inf file. */

      catpath(szOEMPath, OEMINFFILE);

      if ( (OEMinf = infOpen(szOEMPath)) && (OEMinf != (PINF)-1) )
      {
         // If an oemsetup.inf file exists, open it.
         OldInf = infSetDefault(OEMinf);  // Make new .inf file the default.
         gbIsOEMInf = TRUE;

         if (fnChooseAltMachine(pGI, NO_OEM) == NEW_MACHINE)
         {
            // Copy the new OEM .inf file also.
            if (! CopyNewOEMInfFile(szOEMPath, szNewOEMInfFileName))
               fnPaintErrorText(OEMInfCopyFailed, NULL, FATAL, ExitOpt, 0);

            /* Add new path to the our list                */

            fnTruncFN(szOEMPath);
            ohNewPath = GLAddObject(GetPathListHandle(),(LPSTR) szOEMPath);

            /* Add newly copied file to our global list    */

            ohOEM = AddOEMToList(FileName(szNewOEMInfFileName),
                                 ohNewPath,OEMinf);

            /* Store the new OEM .inf file name.           */

            pGI->Machine.ohInfFile = ohOEM;
            pGI->Machine.uFlags   |= UPG_OEM_DRIVER;
            pGI->Machine.uFlags   &= UPG_OEM_PRESERVED;

            bRetVal = TRUE;
         }

         infSetDefault(OldInf);     // Reset default .inf to original .inf
         gbIsOEMInf = FALSE;
      }
      else
         fnPaintErrorText(OemInfNotFound, NULL, NON_FATAL, ExitOpt, EnterOpt, 0);


      if ( !bRetVal )
         fnTruncFN(szOEMPath);


   }

   strcpy(szDiskPath, szSavePath);  // Save old disk path for future restore.
   return(bRetVal);

}


