/*
 * dsusrch.c - functions for searching for old Windows installations
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * August 9, 1990
 *
 *  Modification History:
 *
 *  8/9/90  MC  This is mostly new code added for windows 3.00a
 *
 */

#include <string.h>  /* str??? funcs. */
#include <stdlib.h>  /* for the _searchenv call */
#include "dsu_hdr.h" // standard header for DOS portion of setup

/* Functions that reside here and are only used here. ( Local Prototypes ) */

int fnSearchDisk(char *szPath);

/* int fnSearchForOldWin3(char *szWinPath);
 *
 * Function will search the given path for the file defined by gszWinCom.
 *
 * ENTRY: szWinPath - Pointer to buffer in which path will be returned.
 *
 * EXIT: int --> TRUE == gszWinCom found. FALSE == gszWinCom not found.
 *               ZOMBIE == zombie found.
 */
int fnSearchForOldWin3(szWinPath)
char *szWinPath;
{
   unsigned          Disks[26];
   unsigned          uNumDisks;
   register unsigned i;
   long              lVer;
   int               nRetVal = FALSE;  // Init to oldwin not found.
   int               nFoundType;

   /* Search rules:
    *    
    *    1) Search path first.
    *    2) Search each local fixed disk entirely (depth-wise search).
    */

   /* Tell int 24h handler were searching in case some bonehead puts a floppy
    * on the path or joins a floppy.
    */
   gbPathSearch = TRUE;

   /* Search path. */
   _searchenv(gszWinCom, "PATH", szWinPath);

   if (szWinPath[0])
   {
      fnTruncFN(szWinPath);
      if (DestIsZombie(szWinPath))
         return(ZOMBIE);

      lVer = fnGetWinver(szWinPath);
      if ((HIWORD(lVer) != DEB_VER_DEMO))
      {
         if ((LOWORD(lVer) == WINDOWS_300))
         {
            if (! fnIsPCWorldDemo(szWinPath))
               nRetVal = TRUE;
         }
         else
            nRetVal = TRUE;
      }
   }

   if (nRetVal)
   {
      /* Tell Int24h handler we're done searching. */
      gbPathSearch = FALSE;
      return nRetVal;
   }

   /* Search each local fixed disk entirely (depth-wise search). */

   uNumDisks = GetFixedDisks(Disks);

   for (i = 0; i < uNumDisks; i++)
   {
      szWinPath[0] = (char)(Disks[i] + 'A');
      szWinPath[1] = ':';
      szWinPath[2] = '\\';
      szWinPath[3] = '\0';
      if (nFoundType = fnSearchDisk(szWinPath))
      {
         nRetVal = nFoundType;
         break;
      }
   }

   /* Tell Int24h handler we're done searching. */
   gbPathSearch = FALSE;
   return nRetVal;
}

/* int fnSearchDisk(char *szPath);
 *
 * Function will search the given path for the file defined by gszWinCom.
 * the function will print out the first location where a valid gszWinCom
 * is found to exist.
 *
 * ENTRY: szPath - path to be searched.
 *
 * EXIT: int --> TRUE == Valid gszWinCom found.  FALSE == Valid gszWInCom not
 *               found.  ZOMBIE == Zombie found.
 */
int fnSearchDisk(szPath)
char *szPath;
{
   long lVer;
   FCB MyFCB;        /* Need an FCB for findfirst / findnext. */
   
   /* Try to locate the file. */

   if (strlen(szPath) >= MAXPATHLEN)
   {
      fnTruncFN(szPath);
      return FALSE;
   }
   catpath(szPath, gszWinCom);

   if (DosFindFirst(&MyFCB, szPath, ATTR_FILES))
   {
      fnTruncFN(szPath);
      if (DestIsZombie(szPath))
         return(ZOMBIE);

      lVer = fnGetWinver(szPath);
      if (HIWORD(lVer) != DEB_VER_DEMO)
      {   
         if (LOWORD(lVer) == WINDOWS_300)
         {
            if (! fnIsPCWorldDemo(szPath))
               return TRUE;
         }
         else
            return TRUE;
      }
   }
   else
      fnTruncFN(szPath);

   catpath(szPath, "*.*");
   if (! DosFindFirst(&MyFCB, (LPSTR)szPath, ATTR_DIR))
      return FALSE;
   else
   {
      fnTruncFN(szPath);
      while (TRUE)
      {
         while ((MyFCB.szName[0] == '.') || (! (MyFCB.Attr & ATTR_DIR)))
         {
            if (! DosFindNext(&MyFCB))
            {
               fnTruncFN(szPath);
               return FALSE;
            }
         }
         catpath(szPath, MyFCB.szName);
         if (fnSearchDisk(szPath))     // Recurse.
            return TRUE;
         MyFCB.szName[0] = '.';
      }       
   }
}

/* void fnTruncFN(PSTR);
 *
 * ENTRY: Pointer to string containing fully qualified file name.
 * EXIT:  Truncates the file name portion of the fully qualified filename.
 *
 * WARNING: Danger ! assumes NULL terminated string. Also assumes it can
 *          Write a NULL char into the buffer pointed to by the func arg.
 *
 */
void fnTruncFN(szPathStr)
PSTR    szPathStr;
{
   register char   *szFile    = szPathStr;
   register char   *BeginChar = szPathStr;

   while ( *szFile != '\0' )   /* Seek end of string. */
      szFile = OFFSET(AnsiNext(szFile));

   /* Ok, seek back till we hit a path char or the begining of the string */

   while ((*szFile != '\\') && (*szFile != '/') && (szFile != BeginChar) && (*szFile != ':'))
      szFile = OFFSET(AnsiPrev(BeginChar,szFile));

   /*  DBCS Note, This is a path were parsing and according to the DBCS ferry, the only
    *  place the character ':' may appear in a path is as a drive seperator. Therefore,
    *  this code will work correctly when DBCS is turned on.
    */
   if (*szFile == ':' || (*(szFile-1) == ':') )
      *(szFile+1) = '\0';
   else
      *szFile = '\0';

}

/* BOOL fnIsPCWorldDemo(char *szWinPath);
 *
 * Function will determine whether the path given by the function argument
 * points to a PCWorld demo version of windows. The way we make this
 * determination is by looking at the size of the COMM.DRV file.
 *
 * ENTRY: szWinPath - Pointer to path to suspected PCWorld demo version
 *                    of windows.
 *
 * EXIT: Boolean - TRUE == PCWorld Demo FALSE == Non PCWorld Demo version.
 *
 *
 */
BOOL fnIsPCWorldDemo(szWinPath)
char   *szWinPath;
{
   FCB           MyFCB;           /* Need a FCB for findfirst / findnext */
   BOOL          retval = FALSE;
   register int  len;

   len = strlen(szWinPath);
   catpath(szWinPath,"system\\comm.drv");

   if ( DosFindFirst(&MyFCB,(LPSTR)szWinPath,ATTR_FILES) ) { /* Now look */
      if ( MyFCB.Length < 3000 )
         retval = TRUE;
   }
   szWinPath[len] = '\0';
   return retval;
}



