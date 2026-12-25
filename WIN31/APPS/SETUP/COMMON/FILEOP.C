#ifndef DOSONLY
   #include <windows.h>    // for lstr...() prototypes
#else
   #include <stdio.h>
   #include <malloc.h>
   #include <fcntl.h>
   #include <io.h>
   #define LIB             /* for DOS version of VER.H */
#endif

#include <dos.h>
#include <stdlib.h>
#include <string.h>

#include <ver.h>

#include "sulib.h"

#define CBSECTORSIZE   512
#define INT13_READ   2

#define IDLANG_GERMAN   1031
#define IDLANG_ENGLISH  1033



/*--------------------------------------------------------------------------
                               
  IsValidDiskette() -                       
                               
--------------------------------------------------------------------------*/

BOOL NEAR IsValidDiskette(int iDrive)
{
   char       buf[CBSECTORSIZE];

   iDrive |= 0x0020;   // make lower case

   iDrive -= 'a';   // A = 0, B = 1, etc. for BIOS stuff

   return MyReadWriteSector(buf, INT13_READ, iDrive, 0, 0, 1);
}



#ifdef CHECK_FLOPPY

/*  BOOL IsDiskInDrive(char cDisk)
 *
 *  Is the specifed disk in the drive
 *
 *  ENTRY:
 *
 *  cDisk        : what disk required to be in the drive (logical)
 *
 *  return TRUE if the specifed disk is in the drive
 *         FALSE if the wrong disk is in the drive or disk error
 *
 */
BOOL NEAR IsDiskInDrive(int iDisk)
{

   if ((iDisk  >= 'A' && iDisk <= 'Z') || 
      (iDisk  >= 'a' && iDisk <= 'z'))
      {
      if (DosRemoveable(iDisk))
         {
         if (!IsValidDiskette(iDisk))
            return FALSE;
         }
      return TRUE;
      }
   return TRUE;   // for non drive letters assume a path
                  // and thus always in.
}

#endif 

void FAR PASCAL catpath(LPSTR path, LPSTR sz)
{
   //
   // Remove any drive letters from the directory to append
   //
   if (sz[1] == ':')
      sz += 2;

   //
   // Remove any current directories ".\" from directory to append
   //
   while (sz[0] == '.' && SLASH(sz[1]))
      sz += 2;

   //
   // Dont append a NULL string or a single "."
   //
   if (*sz && ! (sz[0] == '.' && sz[1] == 0))
   {
      // Add a slash separator if necessary.
      if ((! SLASH(path[lstrlen(path) - 1])) &&    // slash at end of path
          ((path[lstrlen(path) - 1]) != ':') &&    // colon at end of path
          (! SLASH(sz[0])))                        // slash at beginning of file
         lstrcat(path, CHSEPSTR);

      lstrcat(path, sz);
   }
}


PSTR FAR PASCAL FileName(PSTR szPath)
{
   PSTR   sz;

   for (sz=szPath; *sz; sz++)
      ;

   for (; sz>=szPath && !SLASH(*sz) && *sz!=':'; sz--)
      ;
   
   return ++sz;
}

PSTR FAR PASCAL StripPathName(PSTR szPath)
{
   PSTR   sz;

   sz = FileName(szPath);

   if (sz > szPath+1 && SLASH(sz[-1]) && sz[-2] != ':')
      sz--;

   *sz = 0;
   return szPath;
}

/***************************************************************************

fnFindFile - FindAnyFile - FindNormalFile
-----------------------------------------

   These procedures will check for the existence of given file.

   fnFindFile will check for normal files as well as files with the
   SYSTEM and/or READONLY attributes set.

   FindNormalFile will check for normal files only.

   FindAnyFile will check for normal files as well as files with the
   SYSTEM, READONLY, and/or HIDDEN attributes set.

ENTRY: pszFile - Fully qualified path to file name.

EXIT: BOOL - TRUE if Files exists, FALSE otherwise.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/8/91     Created

***************************************************************************/
BOOL FAR PASCAL fnFindFile(char *pszFile)
{
   FCB fcb;
   return (DosFindFirst(&fcb, pszFile, ATTR_FILES));
}
BOOL FAR PASCAL FindAnyFile(char *pszFile)
{
   FCB   fcb;
   return (DosFindFirst(&fcb, pszFile, ATTR_ALL_FILES));
}
BOOL FAR PASCAL FindNormalFile(char *pszFile)
{
   FCB   fcb;
   return (DosFindFirst(&fcb, pszFile, 0));
}


BOOL TranslateFileName(LPFILE_NODE lpFile)
{
   return FALSE;
}


/***************************************************************************

PrivateDosCopy
--------------

DESCRIPTION:

   This procedure will copy the file specified as the src to the file
   (or directory) specified as the destination.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/25/91     Created

***************************************************************************/
BOOL FAR PASCAL PrivateDosCopy(char *pszSrc, char *pszDest,
                               BOOL bDestFileSpecified)
{
   BOOL  bRetVal = TRUE;
   char  cBuf[1024];
   char  szDestFile[MAXPATHLEN + MAX_FILE_SPEC];
   int   iSrcFH, iDestFH, iNum;


   strcpy(szDestFile, pszDest);

   if (!bDestFileSpecified)
      catpath(szDestFile, FileName(pszSrc));

   if ((iSrcFH = FOPEN(pszSrc)) == -1)
      return FALSE;

   if ((iDestFH = FCREATE(szDestFile)) == -1)
      return FALSE;


   while ((iNum = (int)FREAD(iSrcFH, cBuf, sizeof(cBuf))) > 0)
   {
      if ((int)FWRITE(iDestFH, cBuf, iNum) != iNum)
      {
         bRetVal = FALSE;
         break;
      }
   }

   FCLOSE(iSrcFH);
   FCLOSE(iDestFH);
   return (bRetVal);
}


/***************************************************************************

IsSpecialVerMismatch
--------------------

DESCRIPTION:
   Looks if version mismatch is something special, what we don't want
   to report to user.
   1) Upgrading MM extensions over Win 3.0.
      Criteria:
      - File installed belongs to MM extensions 1.0
      - Mismatch is " Language mismatch"
      - Installed file is marked as English+German, but new file is
        marked as English.

      In this case we want to ignore mismatch and force installation.

 
   ENTRY: 
 
   EXIT: True  = 
         False = 
 
 

MODIFICATION HISTORY:

   Modified by:      Date:       Comment:

   VLADS             10/28/91    Created

***************************************************************************/

BOOL FAR PASCAL  IsSpecialVerMismatch(PDOUBLE_VERINF lpDVer)
{
 WORD  i ,wLen;
 DWORD  adwLangs[64];
 LPSTR lpInfoPtr;
 BOOL  bRetCode;
 char  szGetName[128];

 int   nLangs;

  /* Chech for special case #1 - MM extensions 1.0 upgrading   */

   if ( lpDVer->dwErrorFlags & VIF_DIFFLANG )
   {

      /* Check validity of parameters                          */
	   if ( !lpDVer->lpVersionOld ||  !lpDVer->lpVersionOld )
         return FALSE;

      /* Check that we are dealing with MM Extensions 1.0 file */
      wLen = 0;
      lpInfoPtr = NULL;
            
      strcpy(szGetName,"\\StringFileInfo\\04090000\\");
      strcat(szGetName,"ProductName");
       
      bRetCode = VerQueryValue(lpDVer->lpVersionOld,
	                             szGetName,     
		                          &lpInfoPtr,     
		                          (WORD FAR *)&wLen);	   
            
	   if ( ! bRetCode || ! wLen || ! lpInfoPtr ||
           ! fnMystrstr(lpInfoPtr,"Multimedia Extensions 1.0") )
         return FALSE;

      for ( i=0; i< 15; i++)
         adwLangs[i] = 0;

      nLangs = ExtractVerLanguages(lpDVer->lpVersionOld,adwLangs);

      if ( nLangs != 2 )
         return FALSE;

      if ( (LOWORD(adwLangs[0]) == IDLANG_GERMAN &&
            LOWORD(adwLangs[1]) == IDLANG_ENGLISH ) ||
           (LOWORD(adwLangs[1]) == IDLANG_GERMAN &&
            LOWORD(adwLangs[0]) == IDLANG_ENGLISH ) )
         return TRUE;

   }


   return FALSE;
}

/* Function extracts array of language IDs assigned to version stamp */


int FAR PASCAL ExtractVerLanguages(LPSTR lpVer,DWORD *adwLangs)
{

 LPSTR lpInfoPtr;
 WORD  wLen;
 int   i, iItems;
 BOOL  bRetCode;
 DWORD FAR *lpdwItem;

      wLen = 0;      
      lpInfoPtr = NULL;   
         
      bRetCode = VerQueryValue(lpVer,      
	                            "\\VarFileInfo\\Translation",	    
	                            &lpInfoPtr, 	     
		                         (WORD FAR *)&wLen);	   
		   
	   if (! bRetCode || ! wLen || ! lpInfoPtr)      
	     return -1;

      iItems = (int) (wLen / sizeof(DWORD) );
      lpdwItem = (DWORD FAR *)lpInfoPtr;

      for ( i=0 ; i < iItems ; i++,lpdwItem++ )
        *adwLangs++ = *lpdwItem;

      return iItems;

}

/*
 * ExtractVerField
 * ---------------
 *
 * Get one version stamp field from fixed area
 *
 * ENTRY :
 *         lpVer - pointer to loaded version info segment
 *         lpszFieldName - field name without prefix
 *         dwlangCP - Language/Codepage code
 *         lpszResult - Buffer for result
 *         iDestSize - maximum size
 */

BOOL FAR PASCAL ExtractVerField(LPSTR lpVer, LPSTR lpszFieldName,
                                DWORD dwLangCP, LPSTR lpszResult,int iDestSize)
{
  char szGetName[128], szTemp[16];
  WORD wVersionLen = 0;
  BOOL bRetCode = FALSE;
  LPSTR lpVersionPtr;

  MyLstrcpyn(lpszResult,"(Unknown)",iDestSize);

  if ( lpVer )    
  {    

     SPRINTF(szTemp,"%04x%04x\\",LOWORD(dwLangCP),HIWORD(dwLangCP));    
     STRUPR(szTemp);

     lstrcpy(szGetName,"\\StringFileInfo\\");
     lstrcat(szGetName,szTemp);
     lstrcat(szGetName,lpszFieldName);

     // Get data item from Ver structure    
     wVersionLen = 0;           
     lpVersionPtr = NULL;           

     bRetCode =  VerQueryValue(lpVer,szGetName,&lpVersionPtr,(WORD FAR *) &wVersionLen);           
     if ( bRetCode && wVersionLen && lpVersionPtr )           
        MyLstrcpyn(lpszResult, lpVersionPtr,iDestSize);           
  }

 return TRUE;

}

