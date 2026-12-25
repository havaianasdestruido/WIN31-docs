/***********************************************************
 *
 * ginstal.c - Group file install function for use in Setup
 *
 * ----------------------------------------------------------
 *
 * This file contains one visible function:
 * 
 * InstallfileList - central function which takes list of file
 * objects and other installation parameters and installs all
 * files from this list, calling defined callback if necessary.
 *  
 * Modification history:
 *
 * 08/19/91 - VS - Wrote the first draft
 *
 ************************************************************
 */

/*-------- INCLUDE SECTION --------------------------------*/

#ifdef DOSONLY
   #include <malloc.h>
   #include <fcntl.h>
   #define LIB             /* for DOS version of VER.H and LZEXPAND.H */
#else
   #include <windows.h>
#endif

#include <ver.h>
#include <lzexpand.h>

#include <string.h>
#include <sys/types.h>

#include "sulib.h"
//#include "glist.h"


/*-------- DEFINES SECTION -------------------------------*/

#define MAX_COPY_ATTEMPTS  15
#define FORCEABLE_FLAGS  (VIF_MISMATCH + VIF_SRCOLD + VIF_DIFFLANG + VIF_DIFFTYPE + VIF_DIFFCODEPG )

#define SUCALLBACK(msg,n,pFile) \
   (fpfnUserCallback ? ((*fpfnUserCallback)((WORD)(msg),(int)(n),(LPSTR)(pFile))) : \
                FC_IGNORE)

#define SZ_DEFAULT_DISK   "1:"

#define ENGLISH_LANG_ID  0x0409

#define MAX_MEM_FOR_SCREENS 8020

/*-------- EXPORT SECTION --------------------------------*/

 char  szSetupInf[MAXPATHLEN];

/* We need to communicate somehow with our critical error handler
 * because after it returns ABORT DosExtenbdedError call returns
 * 0x53 which doesn't give us correct info.
 */

 PUBLIC int   giLastDOSHardError = 0;

#ifdef DEBUG
BOOL fDontCopy = FALSE;
BOOL __f;
#endif

/*-------- PRIVATE SECTION -------------------------------*/

 PRIVATE FPFNCOPY fpfnUserCallback = NULL;
 PRIVATE int      iDosError = 0;

 PRIVATE BOOL     bCopySemaphore = FALSE;

 PRIVATE BOOL     bUseRelativeOEMPath = TRUE;


/*------- PRIVATE PROTOTYPES ----------------------------*/

 int FAR      SortingCallback (LPFILE_NODE lpFile1, LPFILE_NODE lpFile2);
 BOOL         TranslateFileName(LPFILE_NODE lpFile);
 BOOL         RaiseInsertDisk(LPFILE_NODE , OHANDLE , char );
 BOOL         GetDiskPath(char cLogicalDisk, PSTR szPath);
 int          AnalyzeVerReturn(WORD , DWORD, LPFILE_NODE, PSTR ,PSTR ,PSTR ,PSTR);
 WORD         ConvertFlagToValue(DWORD dwFlags);
 BOOL         PostInstallProcessing(LPFILE_NODE, PSTR, PSTR);
 WORD NEAR    fnFileCat(int fhDst, LPSTR szSrcPath, LPSTR szFile);


/*-------- CODE : EXPORT FUNCTIONS -----------------------*/

/*
 * InstallFileList
 * ---------------
 *
 * Function takes created earlier list of files which we want to
 * install and perform installation.
 *
 * Major action steps:
 *
 *  - Parameter validation;
 *
 *  - Preliminary file list processing(names mapping, tuning
 *    inf and path objects handles etc.);
 *
 *  - Sort list of file objects in accordance to our criteria;
 *
 *  - Perform installation for each file from the list:
 *
 *    - Create parameters for ver API Install
 *    - Call VerInstall API
 *    - Analyze return and call appropriate callback;
 *    - if not successful - repeat step;
 *
 *  - Update or purge installed file objects;
 *
 *
 * ENTRY :
 *
 *   lhFileList - non-empty list of file descriptors
 *   lpDefaultSrcPath - path to use as a source if none was set for file
 *   lpDefaultDestPath - path to use as a destination if none was set for file
 *   fpfnCopy - callback function which is responsible for UI
 *   wInstallFlags - flags controlling our behaviour
 *
 *         GI_CALLBACK_VER - ask callback in case of version conflict
 *         GI_PURGE_LIST   - delete successfully copied files from list
 *
 * EXIT:
 *
 *   Number of files which were successfully copied
 *
 */


WORD InstallFileList(LHANDLE lhFileList,
                     LHANDLE lhPathList,  
                     OHANDLE ohDefaultSrcPath,
                     OHANDLE ohDefaultDestPath,
                     FPFNCOPY fpfnCopy,
                     WORD     wInstallFlags)
{
   OHANDLE        ohCurrentFile;
   OHANDLE        ohLastSrcInfFile;
   OHANDLE        ohDefaultInf;

   INF_NODE_TAG   InfObject;
   FILE_NODE_TAG  FileStruct, LastFileStruct;
   LPFILE_NODE    lpFile,lpFileLast = &LastFileStruct;
   INDEX          iFile, i;

   WORD           wVerFlags, wTmpLen;
   DWORD          dwRetFlags = 0;

   int            iTotalFiles = 0, iTotalSuccess = 0, iAttemptCount = 0;
   int            bRetVal;
   int            fLZOk;

   char           cLastDisk;
   char           szSrcPath[MAXPATHLEN+1];
   char           szDestPath[MAXPATHLEN+1];
   char           szFile[MAX_FILE_SPEC+1];
   char           szDestFile[MAX_FILE_SPEC+1];
   char           szTemp[128], szTempFile[64];

   void far       *lpPtr;


   /* Check if passed list handle is valid and list is not empty */

   if ( !(iTotalFiles = GLCountList(lhFileList)) )
      return 0;

   /* Check parameters validity                                  */
   if ( !ohDefaultSrcPath || !ohDefaultDestPath || !fpfnCopy )
      return 0;

   /* Save pointer to callback function in static memory         */

   fpfnUserCallback = fpfnCopy;

   ohDefaultInf = GetDefaultInfObject();

   /*----------------------------------------------------*/
   /* Preparational stuff                                */
   /*----------------------------------------------------*/


   /* At first we perform all preliminary processing for each file
    * in the list. That includes file name translation/mapping,fixing
    * .inf file reference if necessary and potentially other services
    *
    * This is a point where we can add any additional customization
    * for each file befory installation process begins.
    */

   ohCurrentFile = GLGetNextObject(lhFileList,0);

   for( i=0 ; i < iTotalFiles;
        i++, ohCurrentFile = GLGetNextObject(lhFileList,ohCurrentFile) )
   {
     if ( GLGetObject(lhFileList,ohCurrentFile,(LPSTR) &FileStruct) )
     {
       /* At first look if we want to map file to Windows disks */

       if ( FileStruct.wFlags & GLF_REMAP_FILE )
         TranslateFileName(&FileStruct);

       /* We want to have logical disk # always. If it was not set
        * - use #1 as default.
        */

       if ( ! IS_DRIVE_FIRST(FileStruct.szSourceFileName ) )
       {

         strcat(strcpy(szTemp,SZ_DEFAULT_DISK),FileStruct.szSourceFileName);
         strcpy(FileStruct.szSourceFileName,szTemp);
       }

       /* If file object has not inf handle - set to default    */

       if ( !FileStruct.ohInfFile )
         FileStruct.ohInfFile = ohDefaultInf;

       /* Set correct source and destination pathes             */

       if ( !FileStruct.ohSourcePath )
         if ( FileStruct.wFlags & GLF_USE_INF_PATH )
         {
           OBJECT2INF(FileStruct.ohInfFile,(LPSTR) &InfObject);
           FileStruct.ohSourcePath = InfObject.ohSourcePath;
         }
         else
           FileStruct.ohSourcePath = ohDefaultSrcPath;

       if ( !FileStruct.ohDestPath )
           FileStruct.ohDestPath = ohDefaultDestPath;


       /* Put file descriptor back to the list                  */

       GLUpdateObject(lhFileList,ohCurrentFile,(LPSTR) &FileStruct);

     }

   } /* End for GetNextObject */


   /* Now we sort our file list using specific sorting callback.
    * Sorting criteria is :
    *    - associated .inf file;
    *    - logical disk number inside .inf file;
    *    - file name;
    */

   GLSortList(lhFileList,(LPFN) SortingCallback);


   /* Check that default destination directory exists    */

   if ( ! GLGetObject(lhPathList,ohDefaultDestPath,(LPSTR)szTemp) ) {
      AssertF(FALSE);
      return 0;
   }
   else
      if ( !DosValidDir(szTemp) )
         if ( (iDosError = DosMkDir(szTemp)) != ERROR_OK )
         {
            SUCALLBACK(COPY_ERROR, iDosError, szTemp);
            return 0;

         };


   /*----------------------------------------------------*/
   /* Now we are ready to begin installation process     */
   /*----------------------------------------------------*/


   /* Some functions which used private statics can be used as externals .
    * So to distingiush that we are inside this routine - set entry semapgore */

   bCopySemaphore = TRUE;

   /* Notify caller that we are beginning installation   */

   SUCALLBACK(COPY_START, iTotalFiles, NULL);    

   ohCurrentFile = GLGetNextObject(lhFileList,0);
   lpFile = &FileStruct;
   lpFileLast = NULL;

   /* NOTE: We have to think about how to be sure that Windows disk is still
    *!  in drive. Because before installing file I will check change in associated
    *!  path and request disk change before file search.
    *!  Now I just ensure that first disk is not in the drive by
    *!  assigning initial value NULL.
    */

   ohLastSrcInfFile = 0;
   cLastDisk = '\0';

   /* NOTE :
    *  LZ allocates it's buffers in accordance to size of abvailable memory
    *  But we may need free memory inside of installation loop because
    *  of possibility of critical error or other error causing displaying
    *  error or prompt screen. It means that we will need approximately
    *  8K for 2 levels of nested screens available.
    *  So we allocate this memory before LZ performs its own allocation
    *  and then immideately free it.
    */

   lpPtr = FALLOC(MAX_MEM_FOR_SCREENS);

   /* Allocate file copy/expansion buffers. */
   fLZOk = LZStart();

   if ( lpPtr )
      FFREE(lpPtr);

   /* Were the buffers allocated successfully? */
   if (fLZOk <= 0)
   {
      /* No.  Bail out. */
      FileStruct.szDestFileName[0] = '\0';
      iDosError = ERROR_LZSTARTFAILED;
      SUCALLBACK(COPY_ERROR, iDosError, lpFile);
      goto LB_Exit;
   }

   for( iFile=0 ; iFile < iTotalFiles;
        iFile++, ohCurrentFile = GLGetNextObject(lhFileList,ohCurrentFile) )
   {

      /* If by some reasons object is not available - skip it     */

      if ( ! GLGetObject(lhFileList,ohCurrentFile,(LPSTR) &FileStruct) )
      {
         AssertF(FALSE);
         continue;
      }

      /* Peform switching of our context, i.e. current .inf file  */

      if ( !lpFileLast || lpFile->ohInfFile != lpFileLast->ohInfFile )
        SetDefaultInfObject(lpFile->ohInfFile);

      /* Ask callback if it really wants to perform installation
       * We also check here if cancellation of copy process was
       * choosen by user anytime during file copy.
       * Also by some reasons callback can decide that this
       * particular file should be avoided. 
       */

       bRetVal = SUCALLBACK(COPY_QUERYCOPY, iFile, lpFile);

       if ( bRetVal == FC_ABORT )
         break;
       else
         if ( bRetVal == FC_IGNORE ) {
           iTotalSuccess++;             // Count this file as "installed"
           goto Next_File;
         }

      /* If we need check existance before installing - do it     */

      if ( lpFile->wFlags & GLF_CHECK_EXISTANCE )
      {
         GLGetObject(lhPathList,lpFile->ohDestPath,(LPSTR) szTemp);
         catpath(szTemp,FileStruct.szDestFileName ); 
         if ( FindAnyFile(szTemp) ) {
           iTotalSuccess++;          // Count this file as "installed"
           goto Next_File;
         }
      }


      /* Perform number of attempts to install file.             */

      wVerFlags = 0;
      bUseRelativeOEMPath = TRUE;

      szTempFile[0] = '\0';

      for (iAttemptCount = 0; iAttemptCount <= MAX_COPY_ATTEMPTS;
           iAttemptCount++)
      {

          SUCALLBACK(COPY_STATUS, 0, lpFile);

          /* Create all parameters for calling VerInstall function   */

          GLGetObject(lhPathList,lpFile->ohSourcePath,(LPSTR) szSrcPath);
          GetDiskPath(lpFile->szSourceFileName[0],szSrcPath);


          GLGetObject(lhPathList,lpFile->ohDestPath,(LPSTR) szDestPath);
          strcpy(szFile,FileName(FileStruct.szSourceFileName));
          strcpy(szDestFile,FileName(FileStruct.szDestFileName));


          /* Before making install file operation we should try to
           * track if disk should be changed in the drive. Sometimes it
           * will cause innecessary question to user but it is better
           * than installing wrong files with the same name.
           * We imitate situation FILE NOT FOUND if we noticed that .inf
           * file associated with current file was changed. Also we will
           * check that path is based on removable media, because on a
           * network directory we can not have two files with the same
           * name and in list of path objects we will have different
           *  entries for different .inf files.

           * Nb. Creating list of files we have to ensure existance of
           * different entries for source pathes in the path objects list.
           */

           wTmpLen = MAX_FILE_SPEC - 1 ;

           if ( iAttemptCount == 1 &&
                RaiseInsertDisk(lpFile, ohLastSrcInfFile, cLastDisk) )
           {

                bRetVal = SUCALLBACK(COPY_INSERTDISK,
                                     lpFile->szSourceFileName[0],
                                     lpFile);

                dwRetFlags = VIF_CANNOTREADSRC;

           }
           else
           {

              /* Central operation - attempt to install file szFile in
               * directory pointed to by szPath from directory pointed by
               * szSrc.  If operation fails, there is still a possibility
               * to force install.  In last parameter buffer we will have
               * temporary file name ==> therefore we can avoid excessive
               * copying.
               *
               */
             #ifdef DEBUG
               if (!fDontCopy)
             #endif 
              dwRetFlags = VerInstallFile(wVerFlags, szFile, szDestFile,
                                          szSrcPath, szDestPath, szDestPath,
                                          szTempFile, &wTmpLen);


              /* Operation failed if at least one bit of return flags is set.
               * If it was succesful we break installing loop and go to next
               * from file the list.
               */

            
               if (! dwRetFlags)
               {
                 /*
                  * Now it's time to do post-processing.
                  * If file flag is set to SET_READ_ONLY we change attributes
                  * of successfully installed file to read-only.
                  * It is used in net admin setup procedure but can be used anywhere.
                  */
            
                  PostInstallProcessing((LPFILE_NODE) &FileStruct,
                                        szDestFile, szDestPath);
                  break;
               }

            
               /* Analyze return from VerInstall
                * Call back if needed.
                */
            
               bRetVal = AnalyzeVerReturn(wInstallFlags,dwRetFlags,
                                          lpFile,
                                          szFile, szSrcPath, szDestPath,
                                          szTempFile);

            }  /* End if RAISE FILE_NOT_FOUND */

            if ( bRetVal == FC_IGNORE ) {
               /*
                *  Special case situation here: If we get a file in use error AND the
                *  call back says IGNORE, we'll count the file as "installed" since it
                *  really is installed. This is needed by the Windows maintain mode code.
                */
               if ( (iDosError == ERROR_FILEINUSE) && dwRetFlags )
                  iTotalSuccess++; 
               break;
            }
            else
               if ( bRetVal == FC_ABORT )
               {
                  iDosError = GI_NOFILES;
                  goto LB_Exit;
               }
               else
                  {
                    wVerFlags |= VIFF_FORCEINSTALL;
                    continue;
                  }

      } /* End for Attempts */

      /* Notify callback about end of file installation */

      SUCALLBACK(COPY_STATUS, 100, lpFile);

      /* Save current file for next use                 */

      lpFileLast = &LastFileStruct;
      lmemcpy((LPSTR)lpFileLast,(LPSTR)lpFile,sizeof(FileStruct));

      /* Update or delete file node from the list only if operation was
       *  successful. Otherwise set unsuccess bit in file flags
       */

      if ( ! dwRetFlags )
      {
         iTotalSuccess++; 

         if ( !(wInstallFlags & GI_PURGE_LIST) )
         {
            FileStruct.wFlags |= GLF_COPY_SUCCESS;
            AssertE(GLUpdateObject(lhFileList, ohCurrentFile, (LPSTR) lpFile));
            
         }
         else
            AssertE(GLDeleteObject(lhFileList, ohCurrentFile));

      }
      else
      {
         FileStruct.wFlags |= GLF_COPY_FAIL;
         AssertE(GLUpdateObject(lhFileList, ohCurrentFile, (LPSTR) lpFile));
      }

Next_File:
      /* Notify callback about updating gas gauge */

      SUCALLBACK(COPY_NEXT_FILE, iFile, lpFile);

   } /* End for iFile */

   iDosError = ERROR_OK;

LB_Exit:

   /* Free file copy/expansion buffers if they were actually allocated. */
   if (fLZOk > 0)
      LZDone();

   SUCALLBACK(COPY_END, iDosError, lpFile);

   /* Function GetDestPath can be used outside of this
    *  file - so we have to restore default behaviour
    */
   bUseRelativeOEMPath = TRUE;

   bCopySemaphore = FALSE;

   SetDefaultInfObject(ohDefaultInf);

   return iTotalSuccess;


}  /* End proc InstallFileList */

/* WORD FAR PASCAL fnBuildWinCom(LPSTR szLgo, LPSTR szRle, LPSTR szSrcPath, LPSTR szWinComName);
 *
 * This function builds win.com. Win.com is created by concatinating
 * Win.cnf + Logo code + Logo data. The logo code and data are dependent
 * upon display type.
 *
 * ENTRY: szLgo - Pointer to .lgo file name string.
 *
 *        szRle - Pointer to .rle file name string.
 *
 *        szSrcPath - Pointer to source path where the .lgo, .rle and
 *                    .cnf files can be found for buildin win.com.
 *
 *        szWinComName - Pointer to name of win.com file to create.
 *
 * EXIT:  WORD   return of 0 is success, otherwise return in error code.
 *
 */
WORD FAR PASCAL fnBuildWinCom(LPSTR szLgo, LPSTR szRle, LPSTR szSrcPath, LPSTR szWinComName)
{
   char    szTmpDst[MAXPATHLEN];
   int     fhDst;
   int     iRet;

   GLGetObject(glhPathList,gohSetupPath,szTmpDst); // Get setup path.

   catpath(szTmpDst,szWinComName);     // Cat on the win.com filename.

   DosSetFileNormal(szTmpDst);         // Ensure the old WIN.COM is not RO
                                       // (if it exists), so FCREATE() will
                                       // succeed.

   fhDst = FCREATE(szTmpDst);          // Create file handle to dest.

   if ( fhDst == -1 )                         // Make sure win.com created.
      return CREATE_FAIL;

   if ( iRet = fnFileCat(fhDst,szSrcPath,WIN_CNF) )  // Start with win.cnf ...
      return iRet;

   if ( iRet = fnFileCat(fhDst,szSrcPath,szLgo) )    // Cat logo code.
      return iRet;

   if ( iRet = fnFileCat(fhDst,szSrcPath,szRle) )    // Cat logo data.
      return iRet;

   FCLOSE(fhDst);                  // Close file handle to win.com
   return iRet;
}

/* WORD NEAR fnFileCat(int fhDst, LPSTR szSrcPath, LPSTR szFile);
 *
 * Function writes contents of file whose name is szFile and whose source path
 * is szSrcPath to file whose handle is fhDst.
 *
 * ENTRY: fhdst - Handle to destination file.
 *
 *        szSrcPath - pointer to file source path string.
 *
 *        szFile - pointer to file name string.
 *
 * EXIT:  int, Error code upon recept of error, 0 if everything OK.
 *
 */
WORD NEAR fnFileCat(fhDst, szSrcPath, szFile)
int    fhDst;
LPSTR   szSrcPath;
LPSTR   szFile;
{
   char       szTmpName[MAXPATHLEN+FILEMAX];
   LPSTR      lpBuf = NULL;             /* copy buffer pointer */
   unsigned   size;
   int        fhSrc;
   int        f = 0;

   lstrcpy(szTmpName,szSrcPath);
   lpBuf = FALLOC(4096*sizeof(char));  // 4kb on far heap for a copy buffer.
   if (! lpBuf )
      return ERROR_ALLOC;

   if ( szFile[1] == ':' && *szFile && !IsDBCSLeadByte(szFile[0]) )
      catpath(szTmpName,(szFile+2));       // Cat on the filename.
   else
      catpath(szTmpName,szFile);           // Cat on the filename.

   fhSrc = FOPEN(szTmpName);               // handle to source file.

   if ( fhSrc == -1 )                      // make sure file created.
      return ERROR_OPEN;

   while (size = FREAD(fhSrc,lpBuf,4096)) {
      if ((unsigned)FWRITE(fhDst,lpBuf,size) != size) {
	 /* write error? */
	 f = FERROR();
	      if (f == ERROR_OK)
	    f = WRITE_FAIL;
	 FCLOSE(fhDst);
	 break;
      }
   }
   FCLOSE(fhSrc);
   FFREE(lpBuf);
   return f;
}

/*  ExpandFileName
 *  --------------
 *
 *  This function will retrive the full path name for a file
 *  it will expand, logical disk letters to pyshical ones
 *  will use current disk and directory if non specifed.
 *
 *  if the drive specifed is 0-9, it will expand the drive into a
 *  full pathname using GetDiskPath()
 *
 *      1:foo.txt     a:\foo.txt
 *
 *  ENTRY:
 *
 *  szFile       : File name to expandwhat disk to find
 *  szPath       : buffer with given source path
 *
 */
BOOL FAR PASCAL ExpandFileName(PSTR szFile, PSTR szPath)
{
   char    szBuf[MAXPATHLEN*2];
   BOOL    bRetVal = FALSE;

   if (IS_DRIVE_FIRST(szFile))

   /*
    * At first check if it's a special drive name - 0
    * which defaults to Windows setup directory
    */

   if ( szFile[0] == '0' )
      bRetVal = OBJECT2PATH(gohSetupPath,szBuf);
   else {
      if ( OBJECT2PATH(gohDiskPath,szBuf) )
         bRetVal = GetDiskPath(szFile[0],szBuf);
   }

   if ( bRetVal )
   {
      if ( szFile[2] )
         catpath(szBuf,szFile + 2);
   }
   else
       strcpy(szPath,szFile);

   strcpy(szPath,szBuf);

   return bRetVal;
}


/*-------- CODE : PRIVATE FUNCTIONS ----------------------*/


/*
 * SortingCallback
 * ---------------
 *
 * Callback to sort file list in our order which is:
 *
 *  - inf file;
 *  - logical disk #;
 *  - physical file name
 */

int FAR SortingCallback(LPFILE_NODE lpFile1, LPFILE_NODE lpFile2)
{

  /* All fully specified files are going to the top */

  if ( lpFile1->ohInfFile != lpFile2->ohInfFile )
  {
    if ( ! lpFile1->ohInfFile )
      return -1;
  
    if ( ! lpFile2->ohInfFile )
      return +1;
  
    if ( lpFile1->ohInfFile < lpFile2->ohInfFile )
     return -1;
    else
     if ( lpFile1->ohInfFile > lpFile2->ohInfFile )
      return +1;
  
   }

  /* If files belong to the same .inf file compare their names
     which includes logical disk always !
   */

  return ( lstrcmpi(lpFile1->szSourceFileName,lpFile2->szSourceFileName) );

}


/*
 * RaiseInsertDisk
 * ---------------
 *
 * This function returns TRUE if we need to raise signal FILE_NOT_FOUND
 * before actual installation attempt. It happens only if we are not sure
 * that correct disk is in the drive.
 *
 * Logic when we detect possible disk warning:
 *
 *   - .inf file associated with file changed from previous
 *   - source path is based on removable media and logical disk
 *     changed from previous file
 *
 */


BOOL RaiseInsertDisk(LPFILE_NODE lpFile, OHANDLE ohLastSrcInfFile, char cLastDisk)
{

   char szPath[MAXPATHLEN+1];

  /* If at least one of the .inf file objects is NULL it means that
   * file is copied independently from .inf files. For this case we
   * are not trying to detect disk change.
   */

  if ( !lpFile || !ohLastSrcInfFile || !lpFile->ohInfFile )
    return FALSE;
  

  /* If file doesn't have source path associated with it - we have to
   *  raise condition file not found and !!!! upfate this path with
   * default content
   */

  OBJECT2PATH(lpFile->ohSourcePath,(LPSTR) szPath);
  if ( ! *szPath )
  {
    strcpy(szPath,OEM_DEFAULT_PATH);
    PATH2OBJECT(lpFile->ohSourcePath,(LPSTR) szPath);
    return TRUE;
  }

  return FALSE;

}

/*
 * AnalyzeVerReturn
 * ----------------
 *
 * Here we analyze all nit combinations returned from verInstallFile and
 * return one of the values RETRY, IGNORE or ABORT.
 *
 */

int AnalyzeVerReturn(WORD wInstallFlags, DWORD dwRetFlags,
                     LPFILE_NODE lpFile,
                     PSTR szFile,PSTR szSrcPath, PSTR szDestPath,
                     PSTR szTempFile)
{
   DOUBLE_VERINF Ver;
   WORD   wVerFlags;

   char   szErrFile[MAXPATHLEN+MAX_FILE_SPEC+1];

   int    bRetVal = 0;
   int    lzh = 0;
               
    /*
     * If flag MISMATCH is set - install can be forced and we have            
     * temporary file in destination subdirectory.
     *
     */

    if (dwRetFlags  &  VIF_MISMATCH)           
    {           
       if (wInstallFlags & FC_CALLBACK_WITH_VER )           
       {           
          /*
           * Now we have two files in app directory - old and           
           * temporary.  We can fill out double version info           
           * structure to pass it to callback function.
           */
               
          strcpy(Ver.szFileName, szFile);           
          strcpy(Ver.szPathExisting, szDestPath);           
          strcpy(Ver.szNewFileName, szTempFile);           
          Ver.dwErrorFlags = dwRetFlags;
               
          strcpy(szErrFile, szDestPath);           
          catpath(szErrFile, szFile);
               
          Ver.lpVersionOld = NULL;

          LoadVersion(szErrFile,&Ver.lpVersionOld,&Ver.dwLangCPOld);

          Ver.lpVersionNew = NULL;
               
          if (dwRetFlags & VIF_TEMPFILE)           
          {
             strcpy(szErrFile, szDestPath);           
             catpath(szErrFile, szTempFile);

             LoadVersion(szErrFile,&Ver.lpVersionNew,&Ver.dwLangCPNew);

          }
               
          bRetVal = SUCALLBACK(COPY_EXISTS, wVerFlags, (LPSTR)&Ver);     
               
          if (Ver.lpVersionOld)           
             FFREE(Ver.lpVersionOld);
               
          if (Ver.lpVersionNew)           
             FFREE(Ver.lpVersionNew);
               
          if (! bRetVal)           
          {           
             /*
              * If callback returns FALSE - delete temporary file and           
              * return FC_IGNORE  
              */
               
             DosDelete(szErrFile);            
             return FC_IGNORE;           
          }
               
       }  /* End if CALLBACK with VER  */
               
       /* If we need not call back with question - automatically           
        * force install with same parameters.
        */
       
       return FC_RETRY;

    }  /* End if MISMATCH... */
               

    /* If source path or file is not readable    */
         
    if (dwRetFlags & VIF_CANNOTREADSRC)           
    {

#ifdef DOSONLY
      /* We don't really use OF here             */
      char OF[8];
#else
      OFSTRUCT OF;
#endif

      /* VerInstall doesn't return correct reason to us in this case.
       * We only know that LZCopy failed because of source file problems
       * So repeat LZOpen with only check for existance to set correct
       * extended error flag.
       */

      strcpy(szErrFile, szSrcPath);           
      catpath(szErrFile, szFile);

      lzh = LZOpenFile(szErrFile, &OF, 0);

      if ( lzh == LZERROR_BADINHANDLE )
      {
         /* File really is absent on source path.   */

         iDosError = DosExtError();
      
#ifdef DOSONLY
      
         /* In DOS we look if extended error shows that critical error handler
          *  failed - we will take "real" DOS error from shared global
          * where that handler put it before it failed.
          */
      
         if ( iDosError == ERROR_CRIT_FAILED )
            if ( giLastDOSHardError )
               iDosError = giLastDOSHardError;
#endif
      
         /* We want to process path not found situation specially .
          * Reason : Some OEMs wrongly used relative reference for logical disks
          * and physically put their files in root subdirectory.
          * For these boneheads we want to apply one more try to find file -
          * without appending relative subdirectory to the search path.
          * N.b. : To mark that we already applied this hack I used
          *        same boolean that we used as flag use or not relative subdir.
          *        If it is FALSE - then hack was already applied.
          */
      
         if ( iDosError == ERROR_PATHNOTFOUND )
      
           if ( bUseRelativeOEMPath )
           {
              /* For the next attempt - don't append relative subdir */
              bUseRelativeOEMPath = FALSE;
              return FC_RETRY;
           }
           else
              bUseRelativeOEMPath = TRUE;


      
         if ( ( iDosError == ERROR_FILENOTFOUND ) ||
              ( iDosError == ERROR_PATHNOTFOUND ) ||
              ( iDosError == ERROR_NOFILES )      ||
              ( iDosError == ERROR_DISKINVALID )  ||
              ( iDosError == ERROR_DRIVE_NOT_RDY) )
         {      
           /* We rely on the fact that source file name always has logical drive */
      
           bRetVal = SUCALLBACK(COPY_INSERTDISK, lpFile->szSourceFileName[0],
                                                lpFile);
                  
           if (bRetVal == FC_ABORT )           
                 iDosError = ERROR_NOFILES;
      
           return bRetVal;
         }
      }
      else
      {
         /* Confusion - Ver reports that source is not readable, but
          * LZOpenFile was able to find file. It can happen if file was
          * corrupted or compressed by wrong algorithm
          */
         if ( lzh >= 0 )
            LZClose(lzh);
         iDosError = ERROR_CANTREADFILE;
      }

    }
    else
      /*
       * If "real" error occured - call back with error file info.           
       * In all dialogs we use our error codes - so I will           
       * convert flags returned from Ver API to ours.
       */
               
       iDosError = ConvertFlagToValue(dwRetFlags);
               
               
    bRetVal = SUCALLBACK(COPY_ERROR, iDosError, lpFile);
               
    if (bRetVal ==  FC_ABORT)           
       iDosError = ERROR_NOFILES;

    return bRetVal;

} /* End proc VerAnalyze */


/*
 * PostInstallProcessing
 * ---------------------
 *
 * This function is called only if file object was successfully installed.
 * We perform here some specific post-processing.
 * Such as:
 *
 * - If file object flag is set to SET_READ_ONLY we change attributes of
 *   destination file to read-only.
 */
BOOL  PostInstallProcessing(LPFILE_NODE lpFile, PSTR szFile, PSTR szPath)
{
   char  szTmp[MAXPATHLEN+MAX_FILE_SPEC];

   if ( lpFile->wFlags & GLF_SET_READ_ONLY )
   {
      strcpy(szTmp,szPath);
      catpath(szTmp,szFile);
      AddReadOnlyAttribute(szTmp);
   }
   return TRUE;
}


/*
 * GetDiskPath
 * ----------
 *
 *  Function takes logical file disk and source path string and updates
 *  given source path in according to logical source drive #.
 *  The code reads the [disks] section of SETUP.INF and looks for
 *  n = path where n is the disk char.  
 *
 *  ENTRY:
 *
 *  cDisk        : what disk to find 0-9,A-Z
 *  szPath       : buffer to hold disk path
 *
 */


BOOL GetDiskPath(char cLogicalDisk, PSTR szPath)
{
   char    ach[2];
   char    szLineBuf[MAX_INF_LINE_LEN];
   char    szBuf[MAXPATHLEN];


   /*
    * now look in the [disks] section for a full path name
    */
   ach[0] = cLogicalDisk;
   ach[1] = 0;
   if ( !infGetProfileString(NULL,DISK_SECT,ach,szLineBuf,MAX_INF_LINE_LEN) &&
        !infGetProfileString(NULL,OEMDISK_SECT,ach,szLineBuf,MAX_INF_LINE_LEN) )
      return FALSE;

   infParseField(szLineBuf,1,szBuf,sizeof(szBuf));

   /* This is a special hack which allows us to ignore relative subdir
    * if static boolean is set to false.
    * We also have to be sure that we are inside of GINSTAL to apply that.
    */

   if ( ! bUseRelativeOEMPath && bCopySemaphore )
      strcpy(szBuf,".");

   /*
    *  Is the path relative? is so prepend the szDiskPath
    *  NOTE : If OEM is stupid enough to put explicit disk reference
    *         in here we should ignore that. I changed previous behaviour
    *         which was replacing path by OEM defined path. VS
    */
   if ( *szBuf )
      if ( szBuf[0] == '.' )                   /* Q : Is Path Relative  */        
        catpath(szPath,szBuf);                 /* Y - append to the end */
      else
        if ( IS_DRIVE_FIRST(szBuf) )           /* Q : Is drive present  */
         /* strcpy(szPath,szBuf)*/ ;           /* Y : don't replace total path*/
        else
          if ( ! IS_DRIVE_FIRST(szPath) )      /* Q : was drive in our path */
             strcpy(szPath,szBuf);             /* N : Replace path      */
          else
          {
            szPath[2]='\0';                    /* Y : Use it and add new path*/
            catpath(szPath,szBuf);
          }

   return TRUE;

}

/*
*
* This function converts returned flags from Ver API to the numerical
* error codes used in SETUP.
*
**/

WORD ConvertFlagToValue(DWORD dwFlags)
{
  if ( ! dwFlags  )
     return(ERROR_OK);

  if ( dwFlags & VIF_CANNOTREADSRC )
     return(ERROR_FILENOTFOUND);

  if ( dwFlags & VIF_FILEINUSE )
     return(ERROR_FILEINUSE);

  if ( dwFlags & ( VIF_OUTOFMEMORY + VIF_BUFFTOOSMALL ) )
     return(ERROR_NOMEMORY);

  if ( dwFlags & VIF_ACCESSVIOLATION )
     return(ERROR_ACCESSDENIED);

  if ( dwFlags & VIF_SHARINGVIOLATION )
     return(ERROR_SHARE);

  if ( dwFlags & VIF_OUTOFSPACE )
     return(ERROR_OUTOFSPACE  );

  if ( dwFlags & VIF_WRITEPROT )
     return(ERROR_WRITEPROT);

  if ( dwFlags & ( VIF_CANNOTCREATE + VIF_CANNOTDELETE +
                   VIF_CANNOTRENAME	+ VIF_CANNOTDELETECUR + VIF_CANNOTREADDST ) )
     return(ERROR_WRITEPROT);

  return(ERROR_UNKNOWN); 

}


/*
 * LoadVersion
 * -----------
 *
 * Function loads version stamp into far heap and returns address of it
 * and approximate language for access data items
 * Language heuristic is:
 * English if present, first available if not
 *
 * ENTRY : Fully specified file name
 *
 * EXIT  : TRUE if successful, FALSE if not
 *
 */

BOOL FAR PASCAL LoadVersion(LPSTR lpszFileName,LPSTR *lpVer,DWORD *dwLangCP)
{
   LPSTR lpVerPtr;
   DWORD dwVerLen, dwVerHandle;
   int   i,iLang;
   DWORD dwLangs[64];
           
   lpVerPtr = NULL;
   *lpVer = NULL;
   *dwLangCP = 0;

   dwVerLen = GetFileVersionInfoSize(lpszFileName,&dwVerHandle);       
               
   if (! dwVerLen)
      return FALSE;
      
   lpVerPtr = FALLOC(LOWORD(dwVerLen));   
   if ( ! lpVerPtr )   
      return FALSE;          
                       
   if (GetFileVersionInfo(lpszFileName, dwVerHandle,        
                          dwVerLen, lpVerPtr))             
      *lpVer = lpVerPtr;   
   else
      return FALSE;

         
   /* extract array of languages                               */
   iLang = ExtractVerLanguages(lpVerPtr,dwLangs);
         
   /* Go thhrough all languages and find English if exist      
    * If not put first available language id in wLang
    */
   for (i=iLang-1; i >= 0; i--)      
   {      
      *dwLangCP = dwLangs[i];      
      if ( LOWORD(dwLangs[i]) == ENGLISH_LANG_ID )      
         break;      
   }

   return TRUE;

}

