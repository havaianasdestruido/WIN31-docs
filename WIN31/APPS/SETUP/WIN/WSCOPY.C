/***************************************************************************

MODULE: wscopy.c

   This module does all the file object additions for first time install

   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   mikecole         9/34/91      Modo changes needed to wire in Vlads new
                                 object manager for keeping track of files
                                 to be copied.

***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "pro.h"
#include "logpro.h"

// *** Local function prototypes. (functions that live here and are only called from here.)

BOOL PUBLIC TweakNetworkSettings(PINF pinf, LPLOG_ENTRY *plplog);
WORD FAR PASCAL wsOptionsStatus(int msg, int n, LPSTR szFile);
void PRIVATE    wsSectToList(LPSTR szSect, WORD wFG, WORD wFlags);
void PRIVATE    wsSectIDtoString(int iSectID, PSTR szSect);
void PRIVATE    wsUpdateProgress(LPFILE_NODE  File);
BOOL PRIVATE    wsDoWeTranslate(PINF pinf, PSTR pszFN);
int  PRIVATE    wsRealStrLen(PSTR szBuf);
OHANDLE PRIVATE TranslateFileName(PSTR pszFN, WORD wFG);

extern unsigned giBootDriveDetected;
extern BOOL     gbDeviceFileCopyError;
extern BOOL     gbCopyDevToBoot;
extern OHANDLE  gohDevPath;
extern OHANDLE  gohRealBootPath;

// *** Local defines, externs, globals needed.

char szEGASYS[20];
extern char szMOUSE_SECT[];
extern char szMouseStr[];         // declared in wsinit.c
extern FARPROC  fpfnCustomize;    // declared in wsupart.c
extern HWND  ghWnd;               // declared in pro.c

/* void PUBLIC wsUpdateExistingFiles(void);
 *
 * This function updates files based upon their existance. Simple
 * if the file exists, we update it. If it does not exist, we do
 * not copy the new file. We also install any "dependents" of
 * existing files.
 *
 * this .inf section we parse should look like the following:
 *
 * [Update.Files]
 * 0:system,4:sndblst2.drv
 * 0:system,5:vtdapi.386
 *
 * ENTRY: None.
 *
 * EXIT: None.
 *
 */
void PUBLIC wsUpdateExistingFiles()
{
   char szSection[MAX_SECT_NAME_LEN];
   char szSource[MAXPATHLEN];
   char szFile[MAXPATHLEN];
   char szBuf[MAXPATHLEN];
   char szDependSect[MAX_SECT_NAME_LEN];
   char szDependents[MAX_INF_LINE_LEN];
   int  i;
   PINF pinf;
   OHANDLE ohDest;

   // Build section name for windows root core components and dependents.

   wsLoadSz(IDS_UPDATESECTION, szSection, sizeof(szSection));
   wsLoadSz(IDS_UPDATE_DEPENDENTS,szDependSect,sizeof(szDependSect));

   pinf = infFindSection(NULL, szSection);
     
   while (pinf) {
      DPRINTF(("inf line:%ls\n", (LPSTR)pinf))
      infParseField(pinf,1,szSource,sizeof(szSource));
      infParseField(pinf,2,szFile,sizeof(szFile));
      ExpandFileName(szSource, szBuf);
      catpath(szBuf, FileName(szFile));

      if (FindAnyFile(szBuf)) {

         DPRINTF(("updating :%ls\n", (LPSTR)szBuf))
         // hack to use system as dest if dest field is "0:"
         // else copy to root

         ohDest = gohDstSystem;        // System subdir by default.
         if (lstrlen(szSource) == 2)   // is this "0:"?
             ohDest = gohDstRoot;
         wsAddFileObject(szFile, FT_CORE, 0, ohDest, NULL, NULL);

         // Now get any required dependents.

         if ( infGetProfileString(NULL,szDependSect,FileName(szFile),
                                  szDependents,sizeof(szDependents)) ) {
            i = 1;
            while ( infParseField(szDependents,i,szFile,sizeof(szFile)) ) {
               wsAddFileObject(szFile, FT_CORE, 0, ohDest, NULL, NULL);
               i++;
            }
         }
      }
      pinf = infNextLine(pinf);
   }
}

/* void PUBLIC wsVirtualInstallCore(LPLOG_ENTRY *plplog);
 *
 * This function is responsible for adding all core windows files to
 * the file object list. The core windows files are: all fonts, system
 * files and non optional windows applets (progman, filenam, cp, ect.)
 *
 * ENTRY: LPLOG_ENTRY *plplog - Pointer to .ini log linked list.
 *
 * EXIT: No return value.
 *
 */
void PUBLIC wsVirtualInstallCore(LPLOG_ENTRY *plplog)
{
   char szSection[MAX_PROF_LINE_LEN];
   char szDisplayInf[MAX_PROF_LINE_LEN];
   char szSource[MAX_PROF_LINE_LEN];
   char szInfName[MAX_FILE_SPEC];
   OHANDLE ohOemDisplayInf;
   PINF pinf;
   int  xFont = 0;
   int  yFont = 0;
   int  nop;

   // Build section name for windows root core components.
   wsLoadSz(IDS_WINCOPY,szSection,sizeof(szSection));

   if (bIsNetSetup)
      lstrcat(szSection, wsLoadSz(IDS_NET,NULL,0));

   if (bIs386)
   	lstrcat(szSection, wsLoadSz(IDS_WIN386,NULL,0));

   pinf = infFindSection(NULL,szSection);

   while( pinf ) {
      DPRINTF(("inf line:%ls\n", (LPSTR)pinf))
      infParseField(pinf,1,szSource,sizeof(szSource));

      if (szSource[0] == '#')
         /*
          *  wsSectToList() accepts a section name with the '#' sign prepended.
          */
         wsSectToList(pinf,FT_CORE,FF_NET_REQUIRED); // Get File objects.
      else
         wsAddFileObject(szSource,FT_CORE,FF_NET_REQUIRED,gohDstRoot,NULL,pinf);

      pinf = infNextLine(pinf);
   }
   /*
    *   Get aspect information for the system font were using so we can
    *   install the correct set of bitmap and vector fonts. We also have to
    *   chack to see if the display was installed from an OEM .inf file so
    *   that we can install the proper font set.
    */
   wsLoadSz(IDS_PARSLEY,szSection,sizeof(szSection));
   wsLoadSz(IDS_DISPLAYINF,szDisplayInf,sizeof(szDisplayInf));
   
   GetPrivateProfileString(szSection,szDisplayInf,"",szInfName,sizeof(szInfName),szSystemIni);

   if ( szInfName[0] ) {                                            // Did we install
      ohOemDisplayInf = AddOEMToList(szInfName,gohDstSystem,NULL);  // an OEM Display ?
      SetDefaultInfObject(ohOemDisplayInf);
   }
   DisplayEquFont(NULL,&nop,&nop,&xFont,&yFont);
   wsAddFonts(xFont,yFont,IDS_FONTS,FT_BMFONTS,0,plplog,TRUE);
   /*
    *  Now, remember to set the .inf file back and remove the diaplsyinf= line
    *  from the system.ini files so it can't confuse us on a future upgrade.
    */
   if ( szInfName[0] ) {
      SetDefaultInfObject(gohSetupInf);
      WritePrivateProfileString(szSection,szDisplayInf,NULL,szSystemIni);
   }
   wsAddTTFonts();                        // Add needed TT fonts to the file object list.
}

void PUBLIC VirtualInstallDevices(void)
{
   char     szSection[MAX_PROF_LINE_LEN];
   char     szSource[MAX_PROF_LINE_LEN];
   char     szDesc[MAX_DESC_LEN];
   PINF     pinf;
   OHANDLE  ohDesc = NULL;

   wsLoadSz(IDS_WINDEVICES, szSection, sizeof(szSection));

   if (bIs386)
      lstrcat(szSection, LOADSZRES(IDS_WIN386));

   pinf = infFindSection(NULL,szSection);

   /* Add all files in section to list of files to copy. */
   while( pinf )
   {
      DPRINTF(("inf line:%ls\n", (LPSTR)pinf));
      infParseField(pinf, 1, szSource, sizeof(szSource));
      if ( infParseField(pinf, 2, szDesc, sizeof(szDesc)) )
         ohDesc = GLAddObject(glhDescriptionList,szDesc);
      wsAddFileObject(szSource, FT_CORE, FF_NET_REQUIRED | FF_DEVICE_FILE,
                      gohDevPath, ohDesc, pinf);
      if ( gohRealBootPath )
         wsAddFileObject(szSource, FT_CORE, FF_NET_REQUIRED | FF_DEVICE_FILE,
                         gohRealBootPath, ohDesc, pinf);
      pinf = infNextLine(pinf);
   }

   /* Copy Mouse Driver if need to update.  TweekMouse will also make
      appropriate modification to boot files (if neccessary). */
   if ( *szMouseStr )
   {
      fnTweekMouse(szSource, szMouseStr);
      DPRINTF(("TweekMouse() -> %ls\n", (LPSTR)szSource))
      if ( *szSource )
      {
         wsAddFileObject(szSource, FT_CORE, FF_NET_REQUIRED | FF_DEVICE_FILE,
                         gohDevPath, NULL, NULL);
         if ( gohRealBootPath )
            wsAddFileObject(szSource, FT_CORE, FF_NET_REQUIRED | FF_DEVICE_FILE,
                           gohRealBootPath, NULL, NULL);
      }
   }
}

/* void PUBLIC wsInstallOptionalComponents(NPCUSTOMINFO CustomInfo);
 *
 * this guy will take the HWND's from each of the partial install dialog's so that
 * it can determine which of the option install components the user has chosen
 * and should therefore be copied. The hwnds and checkbox state values are contained
 * within the CustomInfo structure.
 *
 * ENTRY: Handles to each of the possible "custom" dialogs and the parent of the
 *        "custom" dialogs.
 *
 * EXIT: None.
 *
 */
void PUBLIC wsInstallOptionalComponents(CustomInfo)
NPCUSTOMINFO CustomInfo;
{
   unsigned  uFileCnt = 0;

   GetFileList(CustomInfo->Accessories.hDlg,IDS_APPS,
               CustomInfo->Accessories.wBox,INSTALLED);

   GetFileList(CustomInfo->Readme.hDlg,IDS_README,
               CustomInfo->Readme.wBox,INSTALLED);

   GetFileList(CustomInfo->Games.hDlg,IDS_GAMES,
               CustomInfo->Games.wBox,INSTALLED);

   GetFileList(CustomInfo->Savers.hDlg,IDS_SCRS,
               CustomInfo->Savers.wBox,INSTALLED);

   GetFileList(CustomInfo->Wallpaper.hDlg,IDS_BMPS,
               CustomInfo->Wallpaper.wBox,INSTALLED);

   /*  Now, run through the list of profiles and add any "app.dependents" to the list
    *  of files to be copied.
    */

   wsGetDependents();
}

/* void PUBLIC wsVirtualInstallOptionals(LHANDLE glhFileList, DWORD dwAIFlag, unsigned fOptions
 *                                       NPCUSTOMINFO CustomInfo);
 *
 * This function may be called during maintain mode or first-time install.
 * This function is responsible for adding any optionaly installable
 * components to the filecopy object list. Some of the arguments make
 * sense only for certian install modes but I thouht it would be
 * better to hide the install mode logic here.
 *
 * ENTRY: lhFileList - Logical file list handle.
 *
 *        dwAIFlag - Automated install flags. This is the bit field
 *                   that tells this function which optional components
 *                   are to be installed in the case of an auto install.
 *
 *        CustomInfo - Pointer to data structure which will contain
 *                     information on installed components if user
 *                     has chosen CUSTOM install.
 *
 * EXIT: None
 *
 */
void PUBLIC wsVirtualInstallOptionals(glhFileList, dwAIFlag, fOptions, CustomInfo)
LHANDLE       glhFileList;
DWORD         dwAIFlag;
unsigned      fOptions;
NPCUSTOMINFO  CustomInfo;
{
   DWORD  dwOptions;

   if ( gInstallMode == FULL ) {
      if ( fOptions & OPT_CUSTOMIZE )
         wsInstallOptionalComponents(CustomInfo);
      else {
         if ( glPassedOptions >= 0L )
           dwOptions = (DWORD) glPassedOptions;
         else
           dwOptions = AIF_ACCESSORIES|AIF_READMES|AIF_GAMES|AIF_SCREEN_SAVERS|AIF_BITMAPS;
         wsCopySelectedOptions(dwOptions);
      }
   }
   else {
      if ( gInstallMode == AUTO )
         /* If there are passed in options, there was not enough disk space
            to install all the Windows Optional Components.  Therefore we
            only want to install Components that are:

               1) dictated in the Auto Install File, and
               2) for which the DOS half has determined there is enough
                  space.
            */
         dwOptions = dwAIFlag & glPassedOptions;
      else {
         if ( glPassedOptions >= 0L )
           dwOptions = (DWORD) glPassedOptions;
         else
           dwOptions = AIF_ACCESSORIES|AIF_READMES|AIF_GAMES|AIF_SCREEN_SAVERS|AIF_BITMAPS;
      }
      wsCopySelectedOptions(dwOptions);
   }
}

/* VOID PUBLIC NukeCustomizeDlgs(NPCUSTOMINFO CustomInfo)
 *
 * Destroy any windows created during customization, and free the
 * fpfnCustomize procedure instance.
 *
 * ENTRY:   npCustomInfo - pointer to struct of customization dialog handles
 *
 * EXIT:    VOID
 */
VOID PUBLIC NukeCustomizeDlgs(NPCUSTOMINFO npCustomInfo)
{
   if (npCustomInfo->Readme.hDlg)
   {
      DestroyWindow(npCustomInfo->Readme.hDlg);
      npCustomInfo->Readme.hDlg = NULL;
   }

   if (npCustomInfo->Accessories.hDlg)
   {
      DestroyWindow(npCustomInfo->Accessories.hDlg);
      npCustomInfo->Accessories.hDlg = NULL;
   }

   if (npCustomInfo->Games.hDlg)
   {
      DestroyWindow(npCustomInfo->Games.hDlg);
      npCustomInfo->Games.hDlg = NULL;
   }

   if (npCustomInfo->Savers.hDlg)
   {
      DestroyWindow(npCustomInfo->Savers.hDlg);
      npCustomInfo->Savers.hDlg = NULL;
   }

   if (npCustomInfo->Wallpaper.hDlg)
   {
      DestroyWindow(npCustomInfo->Wallpaper.hDlg);
      npCustomInfo->Wallpaper.hDlg = NULL;
   }

   if (fpfnCustomize)
   {
      FreeProcInstance(fpfnCustomize);
      fpfnCustomize = NULL;
   }
}

/* VOID PUBLIC GetFileList(HWND hDlg, int SectID, WORD wDlgBoxChecked, WORD LBID);
 *
 * Function will create a list of files to be copied by looking at the items
 * that are in the "installed" listbox. The description string that live in
 * the list box are corrilated to file names by comparing them to description
 * string from the the .inf file.
 *
 * ENTRY: hDlgCustom - Handle to the "customize" dialog that were processing.
 *
 *        SectID - Int that allows us to grab the .inf section name from our
 *                 resource string table.
 *
 *        wDlgBoxChecked - WORD NO_CHECK
 *                              CHECKED 
 *                              GREY_OUT
 *
 *        LBID - Word value that identifies which listbox we'll process, either
 *               the DELETED or INSTALLED listbox.
 *
 * EXIT: None.
 *
 */
VOID PUBLIC GetFileList(hDlg, SectID, wDlgBoxChecked, LBID)
HWND         hDlg;
int          SectID;
WORD         wDlgBoxChecked;
WORD         LBID;
{
   int       n = 0,i;
   int       iCnt;
   HWND      hLB;
   PINF      pinf;
   PINF      pinfH;
   char      szBuf[MAX_DESC_LEN];
   char      szInfDesc[MAX_DESC_LEN];
   char      szSect[MAX_SECT_NAME_LEN];

   wsSectIDtoString(SectID,szSect);   // Translate SectID to .inf sect string.

   if ( wDlgBoxChecked == GREY_OUT ) {
      if ( LBID == INSTALLED )
         hLB = GetDlgItem(hDlg,ID_LB_INSTALLED);    // Handle to "installed" listbox.
      else
         hLB = GetDlgItem(hDlg,ID_LB_UNINSTALLED);  // Handle to "uninstalled" listbox.
   }
   else {
      if ( LBID == INSTALLED ) {
         if ( wDlgBoxChecked == CHECKED )
            wsSectToList(szSect,FT_OPTIONAL,0);
      }
      else {
         if ( wDlgBoxChecked == NO_CHECK )
            wsSectToList(szSect,FT_OPTIONAL,0);
      }
      return;
   }
   iCnt = (int)SendMessage(hLB,LB_GETCOUNT,0,0);   // Get count of installed items.

   // Get a pinf to the .inf section were dealing with and pass by the "diskspace=" line.

   pinfH = pinf = infFindSection(NULL,szSect);

   while ( n < iCnt ) {
      SendMessage(hLB,LB_GETTEXT,n,(DWORD)(LPSTR)szBuf);  // Get Installed LB string.
      infParseField(pinf,2,szInfDesc,sizeof(szInfDesc));  // Get .inf string.

      /*  We have tacked on " (XXK)" to the desc. so only look at i bytes.
       *  Problem is, we can't just use the length of the .inf description
       *  because we have strings like "Windows Solitare" and "Windows Solitare Help"
       *  so we have to get the length up to the first '(' open bracket char.
       */

      i = wsRealStrLen(szBuf);
      szBuf[i] = '\0';

      while ( lstrcmpi(szBuf,szInfDesc) && pinf )
      {  // loop until we find the .inf line.
         pinf = infNextLine(pinf);
         infParseField(pinf,2,szInfDesc,sizeof(szInfDesc));
      }
      // Now add the file object for this file.

      if ( pinf ) {
         if ( infParseField(pinf,1,szBuf,sizeof(szBuf)) )
            wsAddFileObject(szBuf,FT_OPTIONAL,0,gohDstRoot,NULL,pinf);
      }
      ++n;
      pinf = pinfH;
   }
}

/* int PRIVATE wsRealStrLen(PSTR szBuf);
 *
 * A totaly special case function that returns the length of a file description
 * string minus the length of the (XXK) that gets tacked onto the end of it
 * we it gets put into the listbox.
 *
 * ENTRY: szBuf - String whos lenght is to be calculated.
 *
 * EXIT: int - Length of the string minus the (XXK) part.
 *
 */
int PRIVATE wsRealStrLen(PSTR szBuf)
{
   int i = 0;

   while( szBuf[i] && szBuf[i] != '(' )  // Find the end or the '('
      i++;

   if ( i > 0 )
      i--;                  // Back up one char to remove whitespace.
   else
      return 0;

   if (! szBuf[i] )         // We hit the end and never found '('
      return i;

   while( szBuf[i] == ' ' ) // Now remove whitespace between '(' and the string.
      i--;

   return i+1;
}

/* void PRIVATE wsSectToList(LPSTR szSect, WORD wFG, WORD wFlags);
 *
 * Function will add all files listed in the given .inf section the the
 * file object list given.
 *
 * ENTRY: szSect - Section name from setup.inf. May be prepended with '#' sign
 *                 which indicates a file destination needs to be parsed.
 *
 *        wFG - Word used to define a file group type. Example file group
 *              types are FT_OPTIONAL and FT_TTFONT.
 *
 *        wFlags - Flags to be added along with the file.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsSectToList(szSect, wFG, wFlags)
LPSTR     szSect;
WORD      wFG;
WORD      wFlags;
{
   PINF           pinf;
   char           szFile[MAX_FILE_SPEC];
   char           szDst[MAXPATHLEN];
   char           szDesc[MAX_DESC_LEN];
   char           szLocalSect[MAX_SECT_NAME_LEN];
   PSTR           pszSectPtr = szLocalSect;
   OHANDLE        ohDst;
   OHANDLE        ohDesc = NULL;

   // Get a pinf to the .inf section were dealing with.

   if ( szSect[0] == '#' ) {
      if ( (infParseField(szSect,2,szDst,sizeof(szDst))) && (! lstrcmpi(szDst,szSystem)) )
         ohDst = gohDstSystem;
      else
         ohDst = gohDstRoot;

      infParseField(szSect,1,pszSectPtr,MAX_SECT_NAME_LEN);  // Parse out section name.
      pszSectPtr += 1;                     // Skip past the '#'

      // Parse and add object for section description.

      pinf = infFindSection(NULL,pszSectPtr); // Pointer to beginning of section.
      if ( infParseField(pinf,2,szDesc,sizeof(szDesc)) )
         ohDesc = GLAddObject(glhDescriptionList,szDesc);
   }
   else {
      ohDst = gohDstRoot;
      lstrcpy(szLocalSect,szSect);
      pinf = infFindSection(NULL,szLocalSect); // Pointer to beginning of section.
   }
   while ( pinf ) {
      if ( infParseField(pinf,1,szFile,sizeof(szFile)) )
         if ( szFile[1] == ':' )         // Validate filename has been parsed.
            wsAddFileObject(szFile,wFG,wFlags,ohDst,ohDesc,pinf);
      pinf = infNextLine(pinf);
   }
}

/* BOOL PUBLIC wsAddFileObject(PSTR szFile,WORD wFG, WORD wFlags,
 *                             OHANDLE ohDst, OHANDLE ohDesc, PINF pinf);
 *
 * This function recieves information about a file that is to be copied and
 * compiles this information into a file object. This file object is then
 * added to the object list.
 *
 * ENTRY: szFile - Name of file to be added to object list.
 *
 *        wFG - Word used to define a file group type. Example file group
 *              types are FT_OPTIONAL and FT_FONT.
 *
 *        wFlags - Flags to be added along with the file.
 *
 *        ohDst - Destination path object handle.
 *
 *        ohDesc - Description object handle.
 *
 *        pinf - Optional pointer into setup.inf buffer. May be NULL.
 *
 * EXIT: BOOL - FALSE  == File added, No translation occured.
 *              TRUE   == File added, Translation occured.
 *
 */
BOOL PUBLIC wsAddFileObject(szFile,wFG,wFlags,ohDst,ohDesc,pinf)
PSTR    szFile;
WORD    wFG;
WORD    wFlags;
OHANDLE ohDst;
OHANDLE ohDesc;
PINF    pinf;
{
   FILE_NODE_TAG  File;
   OHANDLE        ohCurrent;
   BOOL           bRetVal;

   File.ohInfFile = TranslateFileName(szFile,wFG);

   /*  If the current .inf file is not the same as the .inf file handle we
    *  added with the file object then translation occured.
    */

   ohCurrent = GetDefaultInfObject();

   if ( ohCurrent != File.ohInfFile ) {
      bRetVal = TRUE;                   // Translation occured.
      File.lpUserPtr = NULL;            // Passed .inf pointer invalid.
   }
   else {
      bRetVal = FALSE;                  // No translation occured.
      File.lpUserPtr = pinf;            // Save .inf pointer.
   }

   AnsiUpper((LPSTR) szFile);

   // Assure that a logical disk drive is always set.

   if (! IS_DRIVE_FIRST(szFile) ) {        // Fill in source filename.
     lstrcpy(File.szSourceFileName,"1:");
     lstrcat(File.szSourceFileName,szFile);
   }
   else
     lstrcpy(File.szSourceFileName,szFile);

   // Destination filename without the logical disk number.

   lstrcpy(File.szDestFileName,FileName(szFile));
   File.ohDestPath = ohDst;       // Global obj handle to root.
   File.ohSourcePath = gohSrc;    // Global obj handle to src path.
   File.wFlags = wFlags;          // Passed flags.
   File.dwUserInfo = 0;           // Don't need to use this.
   File.ohDescription = ohDesc;   // Handle to description string.
   File.wFileGroup = wFG;         // Assign a file group ID.

   DPRINTF(("AddFileObject: %s\n",File.szSourceFileName));

   WinAssertE(GLAddObject(glhFileList,(LPSTR) &File));

   return bRetVal;
}

/* void PUBLIC wsGetDependents(void);
 *
 * Function will run through the list of FT_OPTIONAL file objects that reside
 * in the list and add any dependents from the "win.dependents" section of
 * setup.inf to the list that may be required.
 *
 * ENTRY: None.
 *
 * EXIT: None.
 *
 */
void PUBLIC wsGetDependents(void)
{
   OHANDLE        ohCurFile;
   FILE_NODE_TAG  File;
   char           szBuf[MAX_PROF_LINE_LEN];
   char           szSect[MAX_SECT_NAME_LEN];
   char           szProfile[MAX_PROF_LINE_LEN];
   char           szDependent[MAX_PROF_LINE_LEN];
   int            i;
   
   wsSectIDtoString(IDS_DEPENDENTS,szSect);   // Translate SectID to .inf sect string.

   // Get handle to first file object.

   ohCurFile = GLGetNextObject(glhFileList,0);

   // Loop through all file objects, check and see if they have dependents.
   // If they do, add dependents to the file object list.

   if ( !ohCurFile )
      return;

   do {
      if ( GLGetObject(glhFileList,ohCurFile,(LPSTR) &File) ) {

         if ( File.wFileGroup == FT_OPTIONAL ) {

            // !!! Assumes setup.inf will be the current .inf file !!!

            if ( infParseField(File.lpUserPtr,4,szProfile,sizeof(szProfile)) ) {

               // szDependent line looks like prof=file1,file2,fileN...

               if ( infGetProfileString(NULL,szSect,szProfile,szDependent,sizeof(szDependent)) ) {
                  i = 1;
                  while ( infParseField(szDependent,i,szBuf,sizeof(szBuf)) ) {
                     wsAddFileObject(szBuf,FT_DEPENDENT,0,gohDstRoot,NULL,NULL);
                     i++;
                  }
               }
            }
         }
      }
   } while ( ohCurFile = GLGetNextObject(glhFileList,ohCurFile));
}

/* void PUBLIC wsCopySelectedOptions(DWORD dwOptions)
 *
 * Function is called when we are doing an "Expresso" install and we want
 * to install all or some subsetthe optional windows components.
 *
 * ENTRY: dwOptions - DWORD of flags used to indicate which optional
 *                    components should be added to the file list.
 *
 * EXIT: None.
 *
 */
void PUBLIC wsCopySelectedOptions(dwOptions)
DWORD   dwOptions;
{
   char  szSect[MAX_SECT_NAME_LEN];

   if (dwOptions & AIF_ACCESSORIES) {
      wsSectIDtoString(IDS_APPS,szSect);   // Xlat SectID to .inf sect name.
      wsSectToList(szSect,FT_OPTIONAL,0);
   }
   if (dwOptions & AIF_READMES) {
      wsSectIDtoString(IDS_README,szSect); // Xlat SectID to .inf sect name.
      wsSectToList(szSect,FT_OPTIONAL,0);
   }
   if (dwOptions & AIF_GAMES) {
      wsSectIDtoString(IDS_GAMES,szSect);  // Xlat SectID to .inf sect name.
      wsSectToList(szSect,FT_OPTIONAL,0);
   }
   if (dwOptions & AIF_SCREEN_SAVERS) {
      wsSectIDtoString(IDS_SCRS,szSect);   // Xlat SectID to .inf sect name.
      wsSectToList(szSect,FT_OPTIONAL,0);
   }
   if (dwOptions & AIF_BITMAPS) {
      wsSectIDtoString(IDS_BMPS,szSect);   // Xlat SectID to .inf sect name.
      wsSectToList(szSect,FT_OPTIONAL,0);
   }
   wsGetDependents();
}

/* void PRIVATE wsSectIDtoString(int iSectID, PSTR szSect);
 *
 * function extracts a given string resource and builds a .inf section
 * name by concatinating the string with "win.".
 *
 * ENTRY: iSectID - Int value equates to string resource.
 *
 *        szSect - PSTR to buffer into which newly created section name will
 *                 be placed.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsSectIDtoString(iSectID, szSect)
int iSectID;
PSTR szSect;
{
   wsLoadSz(IDS_WIN,szSect,MAX_SECT_NAME_LEN);
   lstrcat(szSect,wsLoadSz(iSectID,NULL,0));
}

/* BOOL PUBLIC wsPhysicalFileInstall(int iDlgID, PSTR szProButtonText);
 *
 * This function will handle setting up the progress dialog and calling
 * the file install function.
 *
 * ENTRY: iDlgID - Dialog template ID to be used as the progress Dlg.
 *
 *        szProButtonText - Button text for use in progress dialog.
 *
 * EXIT: BOOL - returns TRUE if all files successfully copied.
 *              returns FALSE if some files were not copied.
 *
 */
BOOL PUBLIC wsPhysicalFileInstall(int iDlgID,PSTR szProButtonText)
{
   int  iCnt;
   int  iCopied;
   char buf[MAX_PROF_LINE_LEN];

   if ( iCnt = GLCountList(glhFileList) ) {
      ProOpen(hwndWS,iDlgID,szProButtonText);  // Prepare progress dialog.
      ProClear(NULL);
      ProSetBarPos(0);

      ProSetBarRange(iCnt);

      if ( fFirstTime ) {
         wsDisplayStatus(DLG_STATUS_COPY);
         wsLoadSz(IDS_STATUS_COPYWAIT,buf,sizeof(buf));
         wsUpdateStatusWnd(buf);
      }
      // Ok, lets actually copy the files !

      iCopied = InstallFileList(glhFileList,glhPathList,gohSrc,gohDstRoot,wsCopyStatus,
                                FC_CALLBACK_WITH_VER);
      ProClose();

      if ( fFirstTime )
         wsDestroyStatus();

      return(iCopied == iCnt);
   }
   else
      return TRUE;
}

/*
 ******************* Copy callback functions live here *******************
 */

/* WORD PUBLIC wsCopyStatus(int msg, int wParam, LPSTR lParam);
 * 
 * Function is called during file copy operations. Function parameters
 * are message dependent.
 *
 * ENTRY: msg - COPY_START       file install process beginning.
 *              COPY_NEXT_FILE   individual copy install start.
 *              COPY_QUERYCOPY   allows cancel of indivdual file copy.
 *              COPY_STATUS      copy status info.
 *              COPY_END         all files copied.
 *              COPY_ERROR       file copy error information.
 *              COPY_EXISTS      file exists.
 *              COPY_INSERTDISK  change disk message.
 *
 *       wParam - message dependent.
 *
 *       lParam - message dependent.
 *
 * EXIT: message dependent.
 *
 */
WORD PUBLIC wsCopyStatus(int msg, int wParam, LPSTR lParam)
{
   char         szPath[MAXPATHLEN];
   WORD         res;
   LPFILE_NODE  File;
   char         buf[256+FILEMAX+10];
   char         szText[500];
   char         cDisk[2];
   LPSTR        lpMessageText, lpszLoadStr;
   OFSTRUCT     of;

   File = (LPFILE_NODE)lParam;
   switch (msg) {
      case COPY_INSERTDISK:
         GLGetObject(glhPathList,File->ohSourcePath,szPath);
         res = wsInsertDisk(wParam,szPath);
         GLUpdateObject(glhPathList,File->ohSourcePath,szPath);
         /*
          *  Change the status message if we need to.
          */
         cDisk[0] = (BYTE)wParam;
         cDisk[1] = 0;
         wsLoadSz(IDS_STATUS_COPYWAIT,buf,sizeof(buf));
         lstrcat(buf,cDisk);
         wsUpdateStatusWnd(buf);
         return res;
         break;

	   case COPY_ERROR:

         /* Error during copy */
         if ( File->wFlags & FF_DEVICE_FILE )
         {
            gbDeviceFileCopyError = TRUE;
            return FC_IGNORE;
         }
         else if ( (wParam == ERROR_FILEINUSE) && (!fFirstTime) )
         {
            if ( File->wFlags & FF_FONT )
               break;
            wsLoadSz(IDS_USE_DOS_MAINT,buf,sizeof(buf));
            wsprintf(szText,buf,File->szDestFileName);
            MessageBox(GetFocus(),szText,szCaption,MB_OK|MB_ICONEXCLAMATION);
            return FC_ABORT;
         }
         else
         {
            lpszLoadStr = wsLoadSz((wParam+IDS_ERROR),NULL,0);
            if ( ! *lpszLoadStr )
                lpszLoadStr = wsLoadSz(IDS_ERROR,NULL,0);

	         wsprintf(buf, lpszLoadStr , File->szDestFileName, wParam );
            lpMessageText = (LPSTR) buf;
            res = fDialogWithlParam(DLG_COPYERROR, GetActiveWindow(),
                                    wsErrorDlg, (DWORD)lpMessageText);
            return res;
         }

      case COPY_EXISTS:

         // We are forced to check the very special case.
         // MM folks acciodentally put the wrong language stamp in ver 1.0
         // We have to ignore that.
         if ( IsSpecialVerMismatch((PDOUBLE_VERINF) lParam) )
            return TRUE;

	      res = fDialogWithlParam(DLG_VERCONFLICT, GetActiveWindow(),
		                           wsVersionConflictDlg, (DWORD)lParam);
	      return(res == FC_RETRY);

	   case COPY_QUERYCOPY:
         if ( bIsNetSetup ) {                          // Check for netsetup.
            if (! (File->wFlags & FF_NET_REQUIRED) ) {
               /*
                *  If execution falls here it means we are doing a net install
                *  and we do not need to copy this file. However, we do have
                *  some work to do.
                *
                *  1.) Install fonts.
                *  2.) If were in maint mode, assure the file is acccessible
                *      of the path.
                */
               if ( (!fFirstTime) && (File->szDestFileName[0] != '*') ) {
                  if ( OpenFile(File->szDestFileName,&of,OF_EXIST|OF_SHARE_DENY_NONE) == -1 ) {
                     wsLoadSz(IDS_NET_FILE_MISSING,buf,sizeof(buf));
                     wsprintf(szText,buf,File->szDestFileName);
                     wsLoadSz(IDS_NET_FILE_MISSING2,buf,sizeof(buf));
                     lstrcat(szText,buf);
                     if ( MessageBox(NULL,szText,szCaption,
                                     MB_OKCANCEL|MB_ICONEXCLAMATION|MB_TASKMODAL) == IDOK )
                        return FC_IGNORE;
                     else
                        return FC_ABORT;
                  }
               }
               return FC_IGNORE;
            }
         }
	      // special case hack for .386 files built into win386.exe

	      if ( File->szDestFileName[0] == '*' )
	    	   return FC_IGNORE;	        	      // don't copy, lives in win386.exe
         return FC_RETRY;

      case COPY_NEXT_FILE:
		    ProDeltaPos(1);
          break;

	   case COPY_END:
	   case COPY_START:
	      SetErrorMode(msg == COPY_START);	// don't crit error on us
	      break;

      case COPY_STATUS:
	      if (wParam == 0) {
            AnsiUpper(File->szSourceFileName);
	    	   DPRINTF(("%ls\n", (LPSTR)File->szSourceFileName))
            wsUpdateProgress(File);
         }
         wsYield(ghWnd);
	      break;
    }
    return FC_IGNORE;
}

/* void PRIVATE wsUpdateProgress(LPFILE_NODE  File);
 *
 * This function is responsible for updating the status fields in the progress
 * dialog. A file description and file name will be updated.
 *
 * ENTRY: File - pointer to file object that is currently being copied.
 *
 * EXIT: None
 *
 */
void PRIVATE wsUpdateProgress(LPFILE_NODE File)
{
   char         szDesc[MAX_INF_LINE_LEN];

   szDesc[0] = '\0'; // Init to NULL string.

   if ( File->wFileGroup == FT_WOAFONT )
      wsLoadSz(IDS_COPYWOAFONTS,szDesc,sizeof(szDesc));
   else {
      if ( !(File->lpUserPtr) || !(infParseField(File->lpUserPtr,2,szDesc,sizeof(szDesc))) ) {
         if ( File->ohDescription )
            GLGetObject(glhDescriptionList,File->ohDescription,szDesc);
      }
   }
   if ( szDesc[0] )
      ProPrintf(ID_STATUS1, wsLoadSz(IDS_COPYING,NULL,0),(LPSTR)szDesc);
   
   ProPrintf(ID_STATUS2,wsLoadSz(IDS_FILE,NULL,0),(LPSTR)File->szDestFileName);
}

/* OHANDLE PRIVATE TranslateFileName(PSTR pszFN, WORD wFG);
 *
 * Functon will translate a filename given in szFN to an appropiate Win 3.1
 * filename as defined in the [translate] section of setup.inf.
 *
 * ENTRY: pszFN - Pointer to filename to be translated. The buffer pointer to
 *                pszFN will also be filled with the translated filename if
 *                translation is necessary.
 *               
 *
 * EXIT: OHANDLE - Returns an object handle that identifies the .inf file from
 *                 which the file is sources from. If the filename has been
 *                 translated, the return value will be gohSetupInf, other wise
 *                 it will be the the original .inf file the file came from.
 *
 *        wFG    - Word used to define a file group type. Example file group
 *                 types are FT_OPTIONAL and FT_FONT.
 *
 */
OHANDLE PRIVATE TranslateFileName(PSTR pszFN, WORD wFG)
{
   char         *pName;
   INF_NODE_TAG InfObject;
   char         szTemp[MAX_INF_LINE_LEN];
   char         szBuf[MAX_PROF_LINE_LEN];
   PINF         pinfSetupInf;
   OHANDLE      ohCurrent;

   ohCurrent = GetDefaultInfObject();

   if ( gohSetupInf == ohCurrent )
      return gohSetupInf;            // Easy out !! No Translation needed.

   /*  Ok, were dealing with a .inf file thats not setup.inf so translation
    *  may be needed. Get a pointer to setup.inf using the global handle.
    */
   GLGetObject(glhInfList,gohSetupInf,(LPSTR)&InfObject);
   pinfSetupInf = InfObject.pinfLocation;

   /*  the first thing we need to check out is the version stamp inside the
    *  oemsetup.inf file. We don't translate file information taken from 3.1
    *  oemsetup.inf files.
    */
   *szTemp = '\0';

   wsLoadSz(IDS_INF_VERSION_SECT,szBuf,sizeof(szBuf));
   infLookup(szBuf,szTemp,sizeof(szTemp));
   if ( lstrcmpni(szTemp,INF_VERSION,3) == 0 )
      return ohCurrent;  // No translation occured.

   /* Find out if we need to translate this filename. */

   if ((wFG == FT_LOGO_LGO || wFG == FT_LOGO_RLE) || (wsDoWeTranslate(pinfSetupInf,pszFN)) ) {

      if ( pszFN[1] == ':' )   // Skip logical disk ID for xlat.
         pName = pszFN+2;
      else
         pName = pszFN;

      if ( infGetProfileString(pinfSetupInf,TRANSLATE_SECTION,pName,szTemp,sizeof(szTemp)) ) {
         DPRINTF(("File: %s Translated to: %s\n",pszFN,szTemp))
         lstrcpy(pszFN, szTemp);
         return gohSetupInf;      // Translation occured !!
      }
   }
   return ohCurrent;  // No translation occured.
}

/* BOOL PRIVATE wsDoWeTranslate(PINF pinf, PSTR pszFN);
 *
 * Function decides if filename translation is necessary by looking at the
 * disk name listed in the [disks] section of setup.inf.
 *
 * ENTRY: pinf - Far pointer to memory buffer containing setup.inf
 *
 *        pszFN - Near pointer to buffer containing filename.
 *
 * EXIT: BOOL - TRUE  == Filename should be translated.
 *              FALSE == No translation necessary.
 *
 */
BOOL PRIVATE wsDoWeTranslate(PINF pinf, PSTR pszFN)
{
   char         szLogicalDisk[2];
   char         szDiskName[MAX_DESC_LEN];
   static char  szCompDiskName[5][MAX_DESC_LEN];    // five translation strings allowed.
   char         *pszComp;
   char         *pszActual;
   static int   cnt = 0;
   PINF         Lpinf;
   int          n = 0;

   /*  Get the comparison Disk names from the translation section of setup.inf.
    *  We only need to do this one time man!
    */
   if (! cnt ) {
      WinAssertE(Lpinf = infFindSection(pinf,TRANSLATE_SECTION));
      if (! Lpinf )     // What! no xlat section! return no xlat!
         return FALSE;
      while ( (n < 5) && Lpinf ) {
         infParseField(Lpinf,0,szDiskName,sizeof(szDiskName));
         if (! lstrcmpi(szDiskName,"WinDiskName")) {
            infParseField(Lpinf,2,szCompDiskName[n],MAX_DESC_LEN);
            cnt = ++n;
         }
         Lpinf = infNextLine(Lpinf);
      }
   }
   WinAssert(cnt);
   if (! cnt )        // Be safe, do the translation.
      return TRUE;

   /*  Now, decide if we need to translate this filename. We only need
    *  to translate if the file is referenced from the Win 3.0 disk set.
    *  or if the filename doesn't have logical disk number or it is a
    *  reference to internal Win386 file - we always translate it.
    */
   if ( pszFN[2] == '*' || pszFN[1] != ':' )
      return TRUE;

   szLogicalDisk[0] = pszFN[0];
   szLogicalDisk[1] = '\0';

   if ( infGetProfileString(NULL,wsLoadSz(IDS_DISKS,NULL,0),szLogicalDisk,szDiskName,sizeof(szDiskName)) ) {
      infParseField(szDiskName,2,szDiskName,sizeof(szDiskName));
      n = 0;
      while( n < cnt ) {
         pszActual = szDiskName;
         pszComp = szCompDiskName[n];
         while( (UPCASE(*pszComp) == UPCASE(*pszActual)) && *pszComp ) {
            ++pszComp;
            ++pszActual;
         }
         if (! *pszComp )
            return TRUE;   // Strings comapare, translate.
         ++n;
      }
      return FALSE;       // No comparisons. No translation!
   }
   return TRUE;  // Be safe, do the translation.
}
