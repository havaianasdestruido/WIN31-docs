/***************************************************************************

MODULE: BOOTMOD.c - This module contains the main functions for modifying
                    CONFIG.SYS and AUTOEXEC.BAT.


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/18/91    Created from old file.c

***************************************************************************/
#ifndef DOSONLY
   #include <windows.h>    // for lstr...() prototypes
#else
   #include <malloc.h>
   #include <fcntl.h>
   #include <io.h>
#endif
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "sulib.h"

#define SAFETY_DEPOSIT       256
#define LOAD_LOW_SWITCH      " /L"

/* Globally used pointers to non-translatable text strings. */

char *pszDEVICE_EQ   = "DEVICE=";
char *pszMOUSE       = "MOUSE";
char *pszMSCOM       = "MOUSE.COM";
char *pszHPCOM       = "MOUSEHP.COM";
char *pszMSSYS       = "MOUSE.SYS";
char *pszHPSYS       = "MOUSEHP.SYS";
char *pszADD_Y       = "ADD_Y";
char *pszSLASH_Y     = "/Y";
char *pszSYSEXT      = ".SYS";
char *pszCOMEXT      = ".COM";
char *pszPATH        = "PATH";
char *pszPATHtail    = ";%PATH%";
char *pszTEMP        = "TEMP";
char *pszSET         = "SET";
char *pszSPACE       = " ";
char *BAMBIBASE      = "SMARTDRV";
char *pszSHELL       = "SHELL";
char *pszSTACKS      = "STACKS";

BOOL bIsNetSetup     = FALSE;

/* Variables that are global to all of SETUP. */
LPSTR  lpConfigBuff = NULL;    /* pointer to CONFIG.SYS buffer.           */
LPSTR  lpAutoBuff = NULL;      /* pointer to AUTOEXEC.BAT buffer.         */

/* Variables that are global to this module ONLY. */
static BOOL   gbAutoMod = FALSE;      /* True if autoexec buffer is modified     */
static BOOL   gbSysMod = FALSE;       /* True if config buffer is modified       */
static BOOL   gbBufValid = FALSE;     /* Have boot files been succesfully opened?*/
static LPSTR  lpLastLineRemoved = NULL; /* lptr to the last line removed. */
static LPSTR  lpLastLineFound = NULL;   /* lptr to the last line found.   */

extern OHANDLE gohDevPath;
extern BOOL    gbFastDiskInstalled;

/* Functions resolved here that are only used here !! (Local Prototypes ) */

unsigned WriteBootFile(LPSTR, char*, char*);
LPSTR    CreateFileBuffer(unsigned);
BOOL     RemoveEmm386SlashY(char *);
#ifndef DOSONLY
BOOL     EditAutoexecBat(unsigned, PSTR, FPFNERR);
#endif

extern int  ExtractBaseFileName(LPSTR, LPSTR);
#ifndef DOSONLY
extern BOOL fnEditPath(char*,FPFNERR);
extern BOOL fnPathline(LPSTR);
extern char *fnMyStrPath(char*, char*);
extern BOOL fnTempLine(LPSTR);
extern BOOL IsFileLine(LPSTR, LPSTR);
#endif // !DOSONLY
extern void fnTerminate(char*);
extern BOOL StrHasMeat(PSTR);
extern BOOL IsValidConfigLine(LPSTR, LPSTR *, BOOL);
extern void ExtractFileSpec(LPSTR, LPSTR, LPSTR, BOOL, BOOL);
extern LPSTR MyExtractFileName(LPSTR);

extern DWORD FAR PASCAL GetVersion(void);
extern BOOL  FAR PASCAL DetermineDeviceExtent(char*, char*, char**, char**);
extern BOOL  FAR PASCAL GetROMSysDrv(int, unsigned*);

/* CODE begins HERE */

void FAR PASCAL ConfigIsDirty(void) { gbSysMod = TRUE; }
BOOL FAR PASCAL IsConfigDirty(void) { return (gbSysMod); }
BOOL FAR PASCAL IsAutoexecDirty(void) { return (gbAutoMod); }
BOOL FAR PASCAL IsAutoBufValid(void) { return (lpAutoBuff != NULL); }
BOOL FAR PASCAL IsConfigBufValid(void) { return (lpConfigBuff != NULL); }

void FAR PASCAL FreeConfigBuffer(void)
{
   if (lpConfigBuff)
   {
      FFREE(lpConfigBuff);    // Free the config buffer
      lpConfigBuff = NULL;
   }
   if (!lpAutoBuff)
      gbBufValid = FALSE;

   /* Don't reset this flag as we need it to determine what exit option
      we will offer the user at the end of setup. */
   /* gbSysMod = FALSE; */
}
   
void FAR PASCAL FreeAutoexecBuffer(void)
{
   if (lpAutoBuff)
   {
      FFREE(lpAutoBuff);    // Free the config buffer
      lpAutoBuff = NULL;
   }
   if (!lpConfigBuff)
      gbBufValid = FALSE;

   /* Don't reset this flag as we need it to determine what exit option
      we will offer the user at the end of setup. */
   /* gbAutoMod = FALSE; */
}
   

/***************************************************************************

OpenBootFiles
-------------

   This procedure will try and open CONFIG.SYS and AUTOEXEC.BAT and load
   them into global memory.

   If one or the other (or both) doesn't exist, a global buffer will be
   allocated, and global flag for that file will state that it has been
   modified indicating that it needs to be written out to disk.

ENTRY: void

EXIT: returns FALSE - if either file did not exist and we were unable
                      to allocate a global buffer for it.

      returns TRUE otherwise.

      SETS gbSysMod and/or gbAutoMod if respective file had to be created,
      indicating created file needs to be written.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/26/91    Created

***************************************************************************/
BOOL FAR PASCAL OpenBootFiles(void)
{
   char szConfigPath[MAXPATHLEN];    /* String buffer to hold fully qualified
                                        path to config.sys file.   */
   char szAutoexecPath[MAXPATHLEN];  /* String buffer to hold fully qualified
                                        path to autoexec.bat file. */

   unsigned uRealSize = 0;


   if (!gbBufValid)
   {  // If first call or buffer previously written
      fnGetFilePath(szConfigPath, CONFIG_SYS);
      fnGetFilePath(szAutoexecPath, AUTOEXEC_BAT);

      if (!(lpConfigBuff = fnLoadFile(szConfigPath,0,&uRealSize)))
      {
         lpConfigBuff = CreateFileBuffer(CONFIG); // Open failure so create
         if ( lpConfigBuff )
            gbSysMod = TRUE;
         else
            return FALSE;
      }

      if (!(lpAutoBuff = fnLoadFile(szAutoexecPath,0,&uRealSize)))
      {
         lpAutoBuff = CreateFileBuffer(AUTOEXEC); // Open failure so create
         if ( lpAutoBuff )
            gbAutoMod = TRUE;
         else
         {
            FFREE(lpConfigBuff);    // Free the config buffer
            return FALSE;
         }
      }
      gbBufValid = TRUE;                 // Ok, files loaded !
   }
   return TRUE;
}


#ifndef DOSONLY
/***************************************************************************

CheckCompatibility
------------------

DESCRIPTION:

   This procedure will remove any incompatable devices in config.sys by
   looking in the [compatibility] section of setup.inf

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/18/91    Created

***************************************************************************/
void FAR PASCAL CheckCompatibility(void)
{
   PINF  pinfSectP;

   pinfSectP = infFindSection(NULL,COMPATIBILITY);
   while ( pinfSectP != NULL )
   {
      if ( ConfigFindRemove(pinfSectP, NULL, CFR_REMOVE) )
         gbSysMod = TRUE;
      pinfSectP = infNextLine(pinfSectP);
   }
}


/***************************************************************************

ModifyAutoexec
--------------

   This procedure will determine and affect neccessary changes to the
   AUTOEXEC.BAT file in the area of SMARTDRV.EXE, MOUSE.COM, TEMP environment
   variable,and PATH environment variable.

ENTRY: bDoBambi - Boolean indicating whether setup needs to insert a
                  SMARTDRV.EXE line in AUTOEXEC.BAT.

       fpfnPathTooLong - FAR pointer to PathTooLong error display routine.

EXIT: void

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/18/91    Created

***************************************************************************/
void FAR PASCAL ModifyAutoexec(BOOL bDoBambi, FPFNERR fpfnPathTooLong)
{
   int      iNewPathLen = 0;
   char     *pszEnvPath;
   char     szSetupPath[MAXPATHLEN];
   char     szDiskPath[MAXPATHLEN];
   unsigned AutoExecWork = 0;

   if (bDoBambi)
      AutoExecWork |= DO_SMARTDRV;

   if (! getenv(pszTEMP) )        // If no temp environment var, argg !...
      AutoExecWork |= DO_TEMP;

   /* Set iNewPathLen to the length of increased PATH statement */
   ExpandFileName("0:",szSetupPath);
   pszEnvPath = getenv(pszPATH);
   if (! fnMyStrPath(pszEnvPath,szSetupPath) )
      iNewPathLen += lstrlen(szSetupPath) + 1;

   if ( bIsNetSetup )
   {
      ExpandFileName("1:",szDiskPath);
      if (! fnMyStrPath(pszEnvPath,szDiskPath) )
         iNewPathLen += lstrlen(szDiskPath) + 1;
   }

   if (iNewPathLen > 0)
   {
      if ((lstrlen(pszEnvPath) + iNewPathLen) > 127)
      {
         iNewPathLen = 0;
         fpfnPathTooLong();     /* Tell user PATH not updated */
      }
      else
         AutoExecWork |= DO_PATH;
   }

   if (EditAutoexecBat(AutoExecWork, NULL, fpfnPathTooLong))    // Now munge away !!
      gbAutoMod = TRUE;
}

#endif // !DOSONLY

/***************************************************************************

UpdateBootFile
--------------

   This procedure will save the proposed changes to the specified bootfile.
   The proposed changes will either be written back to the original file or
   an alternate file will be created.

ENTRY: pszAltFile - Near pointer to alternate filename description which
                    will be used as a backup file name or as alternate file
                    in which to write the proposed changes to the specified
                    boot file.

       bDoConfig - TRUE means use CONFIG.SYS buffer (lpConfigBuff).
                   FALSE meand use AUTOEXEC.BAT buffer (lpAutoBuff).

       bWriteOriginal - TRUE means write back to original boot file,
                        pszAltFile will be used to save old version of
                        boot file.  FALSE means write proposed changes
                        to boot file in pszAltFile.

EXIT: int - Error code from the following:

   UBF_ERROR_OK - Performed as expected.

   UBF_ERROR_READONLY - Specified boot file was read-only, proposed
                        changes to boot file were saved in pszAltFile.

   UBF_ERROR_UNKNOWN - Unable to delete/open/create a file which should
                       have been not read-only or non-existent.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/18/91    Created

***************************************************************************/
int FAR PASCAL UpdateBootFile(PSTR pszAltFile, BOOL bDoConfig,
                              BOOL bWriteOriginal)
{
   char  szBootName[MAXPATHLEN];
   int   iFH, iLen;
   int   iErr = UBF_ERROR_OK;
   LPSTR lpBuff, lpPtr;
   char  *pszFile;

   if ( bDoConfig )
      lpPtr = lpBuff = lpConfigBuff;
   else
      lpPtr = lpBuff = lpAutoBuff;

   /* Before writing the buffer we have to eliminate all inserted
      characters such as ADDED_LINE_SIGN , which we used to
      synchronize contents of old and new buffers.
      */
   /* This is terribly inefficient - Think about it!!! */
   while (!ISEOF(*lpPtr))
   {
      if (*lpPtr == ADDED_LINE_SIGN)
         lstrcpy(lpPtr,lpPtr+1);

      lpPtr = fnNextConfigLine(lpPtr);
   }

   iLen = lstrlen(lpBuff);

   if ( bWriteOriginal )
   {
      if ( bDoConfig )
         fnGetFilePath(szBootName, CONFIG_SYS);
      else
         fnGetFilePath(szBootName, AUTOEXEC_BAT);

      /* Delete alternate file although this should be a
         non-existant file. */
      DosDelete(pszAltFile);

      if ( FindAnyFile(szBootName) )
      {
         if ( IsFileWritable(szBootName) )
         {
            /* Rename BootFile to pszAltFile.
               DosRename returns 0 (FALSE) if successful.
               */
            if ( !DosRename(szBootName, pszAltFile) )
               pszFile = szBootName;
            else
            {
               pszFile = pszAltFile;
               iErr = UBF_ERROR_UNKNOWN;
            }
         }
         else
         {
            pszFile = pszAltFile;
            iErr = UBF_ERROR_READONLY;
         }
      }
      else
         pszFile = szBootName;
   }
   else
      pszFile = pszAltFile;
      
   if ( _dos_creat(pszFile, _A_NORMAL, &iFH) != 0 ) /* Create file */
      return UBF_ERROR_UNKNOWN;

   if ( (int)FWRITE(iFH, lpBuff, iLen) != iLen )   /* Write Error ! */
      iErr = UBF_ERROR_UNKNOWN;

   FCLOSE(iFH);

   return iErr;
}


/* fnGetFilePath
 *
 * Function returns fully qualified path for either autoexec.bat or
 * config.sys. Pretty simple assumption here. Get list of fixed diskes,
 * assume first in list is boot drive ???
 *
 * ENTRY: pszDestBuff  String pointer to buffer large enough to contain fully
 *                     qualified path to file.
 *
 *        pszFileName  Pointer to file name to be path qualified.
 *
 * EXIT:  TRUE - we can not detect boot drive
 *
 */
   char     szSetupPath[MAXPATHLEN];

/*
 * variable which is equal to Boot Drive if it was detected
 * or == 0 if we don't know yet or -1 if use setup dir.
 * NOTE: Should be int.
 */

unsigned giBootDriveDetected = 0;


#ifndef DOSONLY
 #define CHECK_DOS_VER_400  (HIWORD(GetVersion()) >= 0x400) 
#else
 #define CHECK_DOS_VER_400  (_osmajor >= 4) 
#endif

#define GETSYSDRIVE 0
#define GETCONFIGDRIVE 1
#define GETAUTOEXECDRIVE 2

BOOL FAR PASCAL fnGetFilePath(char *pszDestBuff, char *pszFileName)
{

   unsigned          auDisks[26];
   BOOL     bUseSetupDir = FALSE;

   if ( !giBootDriveDetected )
   {
     /* If Boot not yet detected - try to detect it:
         For Dos 4 and above, detect boot drive using DOS,
         else use first fixed disk */

     if ( CHECK_DOS_VER_400 )
       giBootDriveDetected = GetBootDrive();
     else
       if ( GetFixedDisks(auDisks) )
         giBootDriveDetected = auDisks[0]+1;
   }

   auDisks[0] = giBootDriveDetected;

   if ( (giBootDriveDetected) && (giBootDriveDetected != -1) )
   {
   /* If ROM drive, need to adjust loc'n of AUTOEXEC.BAT and CONFIG.SYS */
     if ( GetROMSysDrv(GETSYSDRIVE, auDisks) )
     {
       if (lstrcmpi(pszFileName,CONFIG_SYS)==0)
       {
         GetROMSysDrv(GETCONFIGDRIVE,auDisks);
       } else
       {
         if (lstrcmpi(pszFileName,AUTOEXEC_BAT)==0)
           GetROMSysDrv(GETAUTOEXECDRIVE,auDisks);
       }
     }
   }

   /* If we cannot detect boot drive - use setup directory */
   if ( (!giBootDriveDetected) || (giBootDriveDetected == -1) )
   {
        ExpandFileName("0:",szSetupPath);
        auDisks[0] = UPCASE(*szSetupPath) - 64;
        bUseSetupDir = TRUE;   
        /* once we use setup dir, always use setup dir */
        giBootDriveDetected == -1;
   }
   /* Create path of detected drive + "\"                    */
   pszDestBuff[0] = (char)(auDisks[0] + 64);
   pszDestBuff[1] = ':';
   pszDestBuff[2] = '\\';
   pszDestBuff[3] = '\0';

   if (pszFileName)
      catpath(pszDestBuff, pszFileName);

   /* return TRUE only if we can not use boot drive          */
   return (bUseSetupDir);

}


/* CreateFileBuffer
 *
 * This function is called in the cases where the user does not have either
 * an autoexec.bat or config.sys file. In these cases we create a buffer on
 * the far heap and build the appropiate file and return a long pointer to
 * the buffer.
 *
 * ENTRY: fType - This is a flag value specifing which file buffer to create
 *                must be either AUTOEXEC or CONFIG.
 *
 * EXIT:  LPSTR - Returns long pointer to newly created buffer.
 *
 */
LPSTR CreateFileBuffer(unsigned fType)
{
   LPSTR          lpBuf;  /* far pointer to buffer. */
   LPSTR            pTo;  /* Used to keep pointer into new buffer. */
   unsigned         len;  /* used to calculate length of buff for autoexec */
   char   TmpWork1[128];  /* temp work buffers for string construction. */
   char   TmpWork2[128];
   char   szSetupPath[MAXPATHLEN];

   if ( fType == CONFIG )
   {
      /* First, create files= line */
      lstrcpy(TmpWork1,FILES NUM_FILES);
      /* Now, create buffers= line */
      lstrcpy(TmpWork2,BUFFERS NUM_FILES);
   }
   else
   {
      ExpandFileName("0:",szSetupPath);
      TmpWork1[0] = '\0';
      lstrcpy(TmpWork2,pszPATH);
      lstrcat(TmpWork2,pszSPACE);
      lstrcat(TmpWork2,szSetupPath);
   }

   /* Now calculate length of buffer required for new file and place newly
      created strings into new buffer. Finaly return pointer to buffer     */

   len = (lstrlen(TmpWork1) + lstrlen(TmpWork2) + 8 );
   lpBuf = FALLOC(len);                      /* Allocate buffer */

   if (!lpBuf)
      return NULL;  /* if allocation fails, return null pointer. */

   /* Now, write newly constructed strings into buffer ! */
   pTo = lpBuf;

   if (TmpWork1[0])
   {
      pTo = fnCopyBuf(TmpWork1,pTo,REMAINDER);
      *pTo = CR, ++pTo, *pTo = LF, ++pTo;       /* attach a cr,lf pair. */
   }

   if (TmpWork2[0])
   {
      pTo = fnCopyBuf(TmpWork2,pTo,REMAINDER);
      *pTo = CR, ++pTo, *pTo = LF, ++pTo;       /* attach a cr,lf pair. */
   }

   *pTo = '\0';                                 /* terminate new buffer.    */
   return lpBuf;                                /* return pointer to buffer */
}

/***************************************************************************

ModifyDeviceEntry
-----------------

DESCRIPTION:

   This procedure will create or replace an entry for a device in
   CONFIG.SYS.  All new or replacement devices will have been copied
   to the Windows directory.

ENTRY:

   pszDeviceName: Name of device to add or replace. E.g. RAMDRIVE.SYS

   pszRenameTo: New name of pszDeviceName if pszDeviceName is the old
                name of the device. E.g. if pszDeviceName is
                SMARTDRV.SYS pszRenameTo could be SMARTDRV.EXE.

   pszLHS: Left hand side to use before device. E.g. "DEVICE=" or
           "DEVICEHIGH SIZE=0800 "

   pszRHS: Right hand side to use after device (parameter string).
           E.g. "/double_buffer+"

   wFlags: Bit flags used to denote special consideration for a given
           device. E.g. CM_HIMEM


HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/25/91    Created

***************************************************************************/
void FAR PASCAL ModifyDeviceEntry(PSTR pszDeviceName, PSTR pszRenameTo,
                                  PSTR pszLHS, PSTR pszRHS,
                                  WORD wFlags)
{
   char szOldLine[MAXPATHLEN];
   char szNewLine[MAXPATHLEN];
   char szDevicePath[MAXPATHLEN];
   PSTR pszDevicePresent, pszNewDeviceName;
   char *pszStart, *pszEnd;
   int  iAction;
   BOOL bRemovedY = FALSE;

   szOldLine[0] = '\0';

   /* If we are doing EGA.SYS processing we need to reference the
      Windows dir since that is where EGA.SYS will have been copied. */
   if ( wFlags & CM_EGASYS )
      GLGetObject(glhPathList, gohSetupPath, szDevicePath);
   else
      GLGetObject(glhPathList, gohDevPath, szDevicePath);

   pszNewDeviceName = (pszRenameTo ? pszRenameTo : pszDeviceName);

   /* First, look for old device to update.  If none is found, look for
      new device to update.  If neither is found, add a new line. */
   
   /* (N.b., we depend upon the order of evaluation of the following
      clause to set pszDevicePresent to the name of the device actually
      found.) */

   if ( ConfigFindRemove(pszDevicePresent = pszDeviceName, szOldLine, CFR_FIND) ||
        (pszRenameTo && ConfigFindRemove(pszDevicePresent = pszRenameTo,
                                         szOldLine, CFR_FIND)) )
   {
      if ( wFlags & CM_EMM386 )
         bRemovedY = RemoveEmm386SlashY(szOldLine);

      /* We know device is present, we do not need to check return
         value from DetermineDeviceExtent(). */
      DetermineDeviceExtent(szOldLine, pszDevicePresent,
                            &pszStart, &pszEnd);

      /* Construct device entry with new device.  Device
         will already have been copied to Windows directory. */

      /* Do we have a new LHS? */
      if (pszLHS)
         /* YES */
         lstrcpy(szNewLine, pszLHS);
      else
         /* Copy beginning of old config line (up to device). */
         MyLstrcpyn(szNewLine, szOldLine, pszStart - szOldLine);

      /* Append new device. */
      catpath(szDevicePath, pszNewDeviceName);
      lstrcat(szNewLine, szDevicePath);

      /* Do we have a new RHS?
         Also, if we are replacing HIMEM we need to preserve the old RHS
         if one was present (regardless of whether a new RHS was passed in.
         */
      if ( pszRHS && !((wFlags & CM_HIMEM) && StrHasMeat(pszEnd)) )
      {
         /* YES */
         if ( *pszRHS )
         {
            lstrcat(szNewLine, pszSPACE);
            lstrcat(szNewLine, pszRHS);
         }
      }
      else
         /* Copy remainder of old config line. */
         lstrcat(szNewLine, pszEnd);

      /* Replace old line only if it is different than proposed one. */
      if ( !bRemovedY && !lstrcmpi(szOldLine, szNewLine) )
         iAction = MCS_NO_ACTION;
      else
      {
         /* Remove old line */
         ConfigFindRemove(pszDevicePresent, NULL, CFR_REMOVE_LAST_FIND);

         /* Use REPLACE_DEVICE to keep the list boxes in sync. */
         iAction = MCS_REPLACE_DEVICE;
      }
   }
   /* No old or new device to update.  Add new load line. */
   else
   {
      if (pszLHS)
         lstrcpy(szNewLine, pszLHS);
      else
         lstrcpy(szNewLine, pszDEVICE_EQ);

      /* Append new device. */
      catpath(szDevicePath, pszNewDeviceName);
      lstrcat(szNewLine, szDevicePath);

      if ( pszRHS && *pszRHS )
      {
         lstrcat(szNewLine, pszSPACE);
         lstrcat(szNewLine, pszRHS);
      }

      if (wFlags & CM_HIMEM)
         iAction = MCS_ADD_DEVICE_FIRST;
      else
         iAction = MCS_ADD_DEVICE;
   }

   if ( iAction != MCS_NO_ACTION )
   {
      ModifyConfigSys(szNewLine, iAction);
      gbSysMod = TRUE;
   }
}

/***************************************************************************

RemoveEmm386SlashY
------------------

   This procedure will remove the "/Y=X:\foo\bar" switch from an existing
   EMM386 load line.  The string will be stripped in place so that further
   processing on the line can continue as if this were a standard Config
   line.

ENTRY: pszEmmLine - near pointer to buffer which contains an existing
                    EMM386 load line.

EXIT:  contents of pszEmmLine will be stripped of /Y switch if it is present.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               1/23/92     Created

***************************************************************************/
BOOL RemoveEmm386SlashY(char *pszEmmLine)
{
   char  *pszStartY, *pszEndY, c;

   if ( pszStartY = (PSTR)(WORD)(DWORD)fnMystrstr(pszEmmLine, "/Y=") )
      pszEndY = pszStartY + 3;
   else if ( pszStartY = (PSTR)(WORD)(DWORD)fnMystrstr(pszEmmLine, "Y=") )
      pszEndY = pszStartY + 2;
   else
      return FALSE;

   c = *pszEndY;

   while ( c && !ISFILL(c) )
      c = *++pszEndY;

   lstrcpy(pszStartY, pszEndY);

   return TRUE;
}

/* fnLoadFile
 *
 *  Reads the entire file into a far malloc'd buffer and returns a pointer
 *  to the buffer. End of lines are indicated by cr,lf pairs. EOF, or in
 *  this case, the end of the buffer is indacated by a single NULL byte.
 *
 *  ENTRY: szFile   - File name to load, null terminated string required.
 *
 *
 *  RETURNS: Far pointer to loaded buffer or NULL on Failure.
 *
 */
LPSTR fnLoadFile(PSTR szFile,unsigned uAddSize, unsigned *puRealSize)
{
   LPSTR    lpBuf = NULL, lpsz, lpszPrev;
   WORD     fh = -1;
   unsigned len, uSize;
   char     c;

   /* First off, Open the file */
   /* first try to open passed parameter as is */

   fh = FOPEN(szFile);

   if (fh == -1)
      return(NULL);

   /* Find size of file and allocate buffer in far heap */

   len = (WORD)FSEEK(fh,0L,SEEK_END); /* find File size in Bytes */
   FSEEK(fh,0L,SEEK_SET);

   /* File size constraint by fiat.  We better not add more than 1534 bytes
    * to this, or the buffer will overflow a segment!
    */

   if ( len  >= 64000 )     /* limit on size of files we can load. */
      goto LOADFILE_EXIT;

   /* uSize = MIN(len+uAddSize+3,64000) */

   if ( len + uAddSize + 3 >= 64000 )
      uSize = 64000;
   else
      uSize = len + uAddSize + 3;

   lpBuf = FALLOC(uSize);  /* Allocate buffer plus one 1 for 0 terminator */

   if (!lpBuf)
      goto LOADFILE_EXIT;

   /*   Read ALL of the file into memory, Including comments, ect. */

   if ( (unsigned)FREAD(fh,lpBuf,len) != len )
   {
      FFREE(lpBuf);
      lpBuf = NULL;
      goto LOADFILE_EXIT;
   }
   else
      lpBuf[len] = '\0';

   /* Go through file and terminate buffer at any EOF marker: ^Z or NULL.
      This will effectively truncate the file at the first (if any) ^Z
      encountered in the file. The buffer is already NULL terminated. */
   lpszPrev = lpsz = lpBuf;
   c = *lpsz;
   while ( !ISEOF(c) )
   {
      lpszPrev = lpsz;
      lpsz = AnsiNext(lpsz);
      c = *lpsz;
   }

   /* Append a CR/LF if last character of file is neither. */
   if ( (*lpszPrev != CR) && (*lpszPrev != LF) )
   {
      *lpsz++ = CR;
      *lpsz++ = LF;
   }
   *lpsz = '\0';

LOADFILE_EXIT:

   *puRealSize = uSize;

   FCLOSE(fh);
   return lpBuf;
}

/***************************************************************************

ModifyConfigSys
---------------

   This procedure will add/replace a device line in CONFIG.SYS. 

ENTRY: pszConfigLine - Line to insert in CONFIG.SYS.

       iAction - Action to perform with given line.  Can be one of the
                 following:

          MCS_ADD_DEVICE - Add given line at end of CONFIG.SYS.
          MCS_REPLACE_DEVICE - Insert given line in location of last line
                               which was removed. If there is no record
                               of previously removed line, behavior defaults
                               to MCS_ADD_DEVICE.
          MCS_ADD_DEVICE_FIRST - Add given line just before the first
                                 DEVICE line in CONFIG.SYS.

EXIT: BOOL - Returns FALSE if couldn't allocate memory for new buffer,
             TRUE otherwise.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/20/91    Created

***************************************************************************/
BOOL FAR PASCAL ModifyConfigSys(PSTR pszConfigLine, int iAction)
{
   LPSTR lpNewCurr, lpOldCurr, lpsz = lpConfigBuff;
   LPSTR lpNew, lpOld = lpConfigBuff;

   /* Allocate new buffer large enough for old + new device + CR,LF,NULL
      + another possible CR,LF,NULL + some for safety. */
   lpNew = FALLOC(lstrlen(lpOld) + lstrlen(pszConfigLine) + 10);

   if ( !lpNew )
      return FALSE;

   lpNewCurr = lpConfigBuff = lpNew;  // Save pointer to head of new buffer.

   /* If we are supposed to insert the new line into a recently vacated
      location but have lost the pointer to this location than we
      will just insert the new line at the end of the newly allocated
      CONFIG.SYS buffer. */
   if ( (iAction == MCS_REPLACE_DEVICE) && !lpLastLineRemoved )
      iAction = MCS_ADD_DEVICE;

   if (iAction == MCS_REPLACE_DEVICE)
   {
      /* Copy old CONFIG.SYS buffer to newly allocated buffer up to
         lpLastLineRemoved. */
      lpNewCurr = fnCopyBuf(lpOld, lpNew, lpLastLineRemoved - lpOld);

      /* Insert replacement string here. */
      lpNewCurr = fnCopyBuf(pszConfigLine, lpNewCurr, lstrlen(pszConfigLine));

      /* lpLastLineRemoved will point to a CR/LF in the old CONFIG.SYS
         buffer, as the line which pszConfigLine should replace will
         already have been removed. This call to fnCopyBuf will essentially
         append a CR/LF to the new Config line as well as copy the
         remainder of the old CONFIG.SYS buffer. */
      fnCopyBuf(lpLastLineRemoved, lpNewCurr, REMAINDER);

      /* Don't need this global anymore, reset it. */
      lpLastLineRemoved = NULL;
   }
   else
   {  /* iAction == MCS_ADD_DEVICE or MCS_ADD_DEVICE_FIRST. */

      /* initialize all pointers to point to beginning of old CONFIG.SYS
         buffer. */
      lpOldCurr = lpsz = lpOld;

      /* Find first DEVICE line. */
      while ( !ISEOF(*lpsz) )
      {
         /* Skip FILL at beginning of line. */
         while ( ISFILL(*lpsz) )
            lpsz++;

         /* If line is a valid DEVICE line or INSTALL line, we have found
            the first DEVICE/INSTALL line. This is OK since lpsz will
            not be modified if the first call to IsValidConfigLine
            fails. */
         if ( IsValidConfigLine(lpsz, &lpsz, TRUE) ||
              IsValidConfigLine(lpsz, &lpsz, FALSE) )
            break;
         
         lpNewCurr = fnCopyBuf(lpOldCurr, lpNewCurr, fnLinelenl(lpOldCurr));
         lpsz = lpOldCurr = fnNextConfigLine(lpOldCurr);
      }

      /* lpOldCurr now points to first DEVICE= line in CONFIG.SYS or
         to EOF. lpNewCurr points to location in newly allocated buffer
         where new configline will be inserted or where remainder of
         old CONFIG.SYS will be copied (depending on iAction). */
      if ( iAction == MCS_ADD_DEVICE_FIRST )
      {
         /* Insert new line here. */
         *lpNewCurr++ = ADDED_LINE_SIGN;
         lpNewCurr = fnCopyBuf(pszConfigLine, lpNewCurr,
                               lstrlen(pszConfigLine));

         *lpNewCurr++ = CR;
         *lpNewCurr++ = LF;

         /* Copy remainder of old CONFIG.SYS. */
         fnCopyBuf(lpOldCurr, lpNewCurr, REMAINDER);
      }
      else /* iAction == MCS_ADD_DEVICE */
      {
         BOOL bExtraCRLFLines = FALSE;
         LPSTR lpCRLFLine;

         /* Add new line at end of buffer. */
         while ( !ISEOF(*lpOldCurr) )
         {
            if ( (*lpOldCurr == CR) && (*(lpOldCurr+1) == LF) )
            {
               /* Keep pointer to first CRLF line among the extraneous
                  CRLF lines at the end of the file. */
               if ( !bExtraCRLFLines )
                  lpCRLFLine = lpOldCurr;
               bExtraCRLFLines = TRUE;
            }
            else
               bExtraCRLFLines = FALSE;

            lpNewCurr = fnCopyBuf(lpOldCurr, lpNewCurr,
                                  fnLinelenl(lpOldCurr));
            lpOldCurr = fnNextConfigLine(lpOldCurr);
         }

         if ( bExtraCRLFLines )
         {
            lpOldCurr = lpCRLFLine;
            lpsz = lpNew + (lpCRLFLine - lpOld);
         }
         else
         {
            /* If there are no extra CRLF lines then lpOldCurr already
               points to correct location (EOF). */
            lpsz = lpNewCurr;
         }
         /* Insert new line before extraneous CRLF lines at end of file. */
         *lpsz++ = ADDED_LINE_SIGN;
         lpsz = fnCopyBuf(pszConfigLine, lpsz, lstrlen(pszConfigLine));
         *lpsz++ = CR;
         *lpsz++ = LF;

         /* Copy remainder of old file (this may be just EOF ,at most it
            will contain several CR/LF lines). It is neccessary
            to copy these lines so the edit controls will stay in sync
            during viewing of modifications. */
         fnCopyBuf(lpOldCurr, lpsz, REMAINDER);
      }
   }
   FFREE(lpOld);  // Free the old buffer.
   return TRUE;   // Return success.
}

/***************************************************************************

ConfigFindRemove
----------------

   This procedure will locate a given device within the CONFIG.SYS file.
   If the device is found, the line containing the device will be returned
   or removed depending on iAction parameter.

ENTRY: pszDevice - Near pointer to string containing description of device
                   which will be search for in CONFIG.SYS.

       pszConfigLine - Near pointer to a buffer of sufficient size to hold
                       the requested line from CONFIG.SYS (MAXCMDLINELEN).

       iAction - Action to perform if and when specified device line
                 is located.  Can be one of following:

         CFR_FIND - Locate line containing pszDevice. If found return line
                    in pszConfigLine.
         CFR_REMOVE_LAST_FIND - Remove last line which was found with
                                CFR_FIND.
         CFR_REMOVE      - Locate pszDevice and replace line with CR/LF.
         CFR_FIND_SHELL  - Locate "SHELL=" line (pszDevice is ignored).
         CRF_FIND_STACKS - Locate "STACKS" line (pszDevice is ignored).

EXIT: BOOL - TRUE if line containing pszDevice was found or if a
             line was removed. FALSE if a line containing pszDevice
             was not found.

      If iAction == CFR_FIND and pszDevice was found, the line containing
      pszDevice will be copied to pszConfigLine.  In all other cases,
      *pszConfigLine will not be modified.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/20/91    Created

***************************************************************************/
BOOL FAR PASCAL ConfigFindRemove(LPSTR lpszDevice, PSTR pszConfigLine,
                                 int iAction)
{
   PSTR  pszSearchItem;
   LPSTR lpsz, lpCurr;
   int   iLen;

   lpsz = lpCurr = lpConfigBuff;

   if ( iAction == CFR_REMOVE_LAST_FIND )
   {
      if ( lpLastLineFound )
      {
         lpLastLineRemoved = lpsz = lpCurr = lpLastLineFound;
         lpLastLineFound = NULL;

         *lpCurr++ = CR;
         *lpCurr++ = LF;

         lpsz = fnNextConfigLine(lpCurr);
         fnCopyBuf(lpsz, lpCurr, REMAINDER);
         return(TRUE);
      }
      else
         iAction = CFR_REMOVE;
   }

   if ( iAction == CFR_FIND_SHELL )
      pszSearchItem = pszSHELL;
   else if ( iAction == CFR_FIND_STACKS )
      pszSearchItem = pszSTACKS;

   /* While we have not hit the end of the buffer, search for desired item. */
   for ( ; !ISEOF(*lpsz); lpsz = fnNextConfigLine(lpsz) )
   {
      /* lpCurr will be used as pointer to beginning of current line. */
      lpCurr = lpsz;

      /* Skip FILL at beginning of line. */
      while ( ISFILL(*lpsz) )
         lpsz++;

      /* lpsz now points to first meaty portion of config line. This
         may be CR/LF if line was blank. */
      if ( (iAction == CFR_FIND_SHELL) || (iAction == CFR_FIND_STACKS) )
      {
         /* Is the initial part of lpsz == "SHELL"? */
         if ( !lstrcmpni(lpsz, pszSearchItem, lstrlen(pszSearchItem)) )
         {
            /* Since we don't remove the SHELL line reset lpLastLineFound
               to avoid removing it by coding accident. */
            
            if ( iAction == CFR_FIND_SHELL )
               lpLastLineFound = NULL;
            else
               lpLastLineFound = lpCurr;

            /* Use lpsz as it points to meat (skipped over fill).
               Normally we would use lpCurr. */
            fnCopyBuf(lpsz, pszConfigLine, fnLinelenl(lpsz));
            fnTerminate(pszConfigLine);
            return(TRUE);
         }
      }
      else  /* We are searching for a given device or install line. */
      {
         char szFile[MAXCMDLINELEN];

         /* For this to be the line we are searching for,
            the given device (lpszDevice) must be contained in lpsz and
            the line must be a valid DEVICE line. */
         if ( !fnMystrstr(lpsz, lpszDevice) )
            continue;

         if ( iAction == CFR_FIND_INSTALL )
         {
            if ( !IsValidConfigLine(lpsz, &lpsz, FALSE) )
               continue;
         }
         else /* CFR_FIND or CFR_REMOVE */
         {
            if ( !IsValidConfigLine(lpsz, &lpsz, TRUE) )
               continue;
         }

         /* As a result of IsValidDevice/InstallLine, lpsz now points to
            first meaty portion after DEVICE/INSTALL specification.
            I.e X in the following lines:
               DEVICE = X... or
               DEVICEHIGH SIZE=1234 X... or
               INSTALL = X...

            ExtractFileSpec will now determine if the remainder
            of the line pointed to by lpsz contains lpszDevice
            in an appropriate location.  See the definition of
            ExtractFileSpec for a definition of "appropriate location".
            */

         ExtractFileSpec(lpsz, lpszDevice, szFile, DO_CONFIG,
                         (iAction == CFR_FIND_INSTALL));

         if ( !*szFile )
            continue;

         if ( lstrcmpni(szFile, lpszDevice, lstrlen(lpszDevice)) )
            continue;

         /* We have found the device line we were looking for. */
         if ( (iAction == CFR_FIND) || (iAction == CFR_FIND_INSTALL) )
         {
            /* If the line containing the device is too long
               to fit in pszConfigLine we will assume we haven't
               found the device and keep searching. Otherwise
               we will copy it and return TRUE. */
            iLen = fnLinelenl(lpCurr);
            if ( iLen < MAXCMDLINELEN )
            {
               lpLastLineFound = lpCurr;
               fnCopyBuf(lpCurr, pszConfigLine, fnLinelenl(lpCurr));
               fnTerminate(pszConfigLine);
               return(TRUE); /* lpszDevice was found, line containing
                                 it is returned in pszConfigLine. */
            }
         }
         else /* must be CFR_REMOVE since we already handled
                  CFR_REMOVE_LAST_FIND. */
         {
            lpLastLineRemoved = lpCurr;
            lpLastLineFound = NULL;

            *lpCurr++ = CR;
            *lpCurr++ = LF;

            /* Skip over line for which we have just replaced
               first two characters with CR/LF. */
            lpsz = fnNextConfigLine(lpCurr);
            fnCopyBuf(lpsz, lpCurr, REMAINDER);
            return(TRUE); /* Device was found and removed. */
         }
      }
   }
   return(FALSE);
}

#ifndef DOSONLY

BOOL gbQMaxError = FALSE;

BOOL FAR PASCAL QMaxError()
{
    return gbQMaxError;
}

/***************************************************************************

DoQMAXLimMunging
----------------

DESCRIPTION:

   This is a procedure.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/2/91     Created

***************************************************************************/
void FAR PASCAL DoQMAXLimMunging(char *pszDevPath)
{

   static char szDotSys[] = ".SYS";
   static char szPro[] = "PRO";
   char  szQMaxPath[81];
   char  szQMaxSys[15];
   char  szConfigLine[MAXCMDLINELEN];
   char  szNewConfigLine[MAXCMDLINELEN];
   char  szWinLod[MAXCMDLINELEN];
   char  *pszOCL = szConfigLine;
   char  *pszNCL = szNewConfigLine;
   char  *psz;
   LPSTR lpsz;
   int    fh;
   OFSTRUCT of;
   int fEol;

   /* Construct name of limulator (either BlueMax or 386Max). */
   psz = FileName(pszDevPath);

   if (lstrlen(psz) >= sizeof(szQMaxSys))
      return;

   lstrcpy(szQMaxSys, psz);

   psz = szQMaxSys;

   /* Look for '.' in filename - There HAS to be one. */
   while (*psz && (*psz != '.'))
      psz++;

   if (psz - szQMaxSys + 4 >= sizeof(szQMaxSys))
      return;

   /* replace .VXD extension with .SYS extension. */
   lstrcpy(psz, szDotSys);

   /* if we can't find the device driver, nothing to do
    */
   if ( !ConfigFindRemove(szQMaxSys, szConfigLine, CFR_FIND) )
      return;

   /* if windows.lod already in there, nothing to do
    */
   if (fnMystrstr(szConfigLine, WINLOD))
      return;

   /* Construct QMAX Path. */
   lstrcpy(szQMaxPath, pszDevPath);
   StripPathName(szQMaxPath);

   lstrcpy(szWinLod,"LOAD=");
   lstrcat(szWinLod,szQMaxPath);
   catpath(szWinLod,WINLOD);

   for (lpsz = fnMystrstr(szConfigLine, szPro) ;
        lpsz ; lpsz = fnMystrstr(lpsz,szPro))
   {
      lpsz += lstrlen(szPro);         // skip the string
      while (*lpsz && ISFILL(*lpsz))      // skip whitespace
         lpsz++;
      if (*lpsz != '=')          // if not = not it
         continue;

      lpsz++;               // skip =
      while (*lpsz && ISFILL(*lpsz))      // skip white
         lpsz++;

      if (!*lpsz)            // no filename?
         break;

      lstrcpy(szNewConfigLine,lpsz);
      for (lpsz = szNewConfigLine; *lpsz && !ISFILL(*lpsz); lpsz++)
         ;
      *lpsz = 0;

      fh = OpenFile(szNewConfigLine,&of,OF_READWRITE);
      if (fh == -1)
         goto QMaxFileError;

      fEol = 1;
      lpsz = szNewConfigLine;
      while (_lread(fh,lpsz,1) == 1)
      {
         if (*lpsz == 26)
         {
            // read a ^Z... back up one byte, truncate the file, and break
            _llseek(fh,-1L,1);
            _lwrite(fh,NULL,0);
            break;
         }
         else if (*lpsz == '\n')
         {
            // got a linefeed... buffer contains a line
            // reset everything
            fEol = 1;
            *lpsz = 0;
            lpsz = szNewConfigLine;

            // if the file already contains the windows.lod line,
            // we're done
            if (fnMystrstr(szNewConfigLine,WINLOD))
               goto DoneWithQMaxFile;
         }
         else
         {
            // ACK... on really long lines we may miss a duplicate entry
            if (lpsz - (LPSTR)szNewConfigLine < MAXCMDLINELEN)
               lpsz++;
            fEol = 0;
         }
      }

      if (!fEol)
         if (_lwrite(fh,"\r\n",2) != 2)
            goto QMaxWriteError;

      if ((unsigned)_lwrite(fh,szWinLod,lstrlen(szWinLod)) !=
          (unsigned)lstrlen(szWinLod))
         goto QMaxWriteError;

      if (_lwrite(fh,"\r\n",2) != 2)
         goto QMaxWriteError;

DoneWithQMaxFile:
      _lclose(fh);
      return;

QMaxWriteError:
      _lclose(fh);

QMaxFileError:
      gbQMaxError = 1;
      return;
   }

   /* Copy initial part of Old Config Line to New Config Line:
      DEVICE = C:\386MAX\386MAX.SYS */

   for (lpsz = fnMystrstr(szConfigLine, szDotSys) ;
   lpsz ; lpsz = fnMystrstr(lpsz, szDotSys))
   {
      char c;

      c = *(lpsz+lstrlen(szDotSys));

      if (ISFILL(c) || !c)
      {
         lpsz += lstrlen(szDotSys);
         break;
      }
   }

   if (lpsz)
   {
      /* lpsz points at NULL or white space (tab or ' ') */

      /* Copy old config line up to end of .SYS to New Config Line. */
      /* MyLstrcpyn will null terminate szNewConfigLine. */
      MyLstrcpyn(szNewConfigLine, szConfigLine, lpsz - (LPSTR)szConfigLine);

      /* Concat "LOAD = " into New Config Line. */
      lstrcat(szNewConfigLine, pszSPACE);
      lstrcat(szNewConfigLine,szWinLod);

      /* Concat remainder of OldConfigLine. */
      lstrcat(szNewConfigLine, lpsz);

      ConfigFindRemove(szQMaxSys, NULL, CFR_REMOVE_LAST_FIND);
      ModifyConfigSys(szNewConfigLine, MCS_REPLACE_DEVICE);

      gbSysMod = TRUE;
   }

}


/* EditAutoexecBat
 *
 * This function can add the windows installation path to the user's path
 * statement in autoexec.bat.  This function will add a temp environment
 * variable to the user's autoexec.bat file if specified.  It will also munge
 * in a mouse driver line and a SmartDrv line, if requested.
 *
 * ENTRY: WorkNeeded - bit field that will specify any combination of the
 *        following options:
 *
 *        DO_PATH  : This option tells the function to munge the users path.
 *             The wsPathTooLong Parameter is included, otherwise NULL.
 *
 *        DO_MOUSE : This option will search for a mouse driver installation
 *                   and replace it with a new installation line which will
 *                   install the new mouse driver from the windows
 *                   installation directory.
 *             The pszMouseName parameter is included, otherwise NULL.
 *
 *        DO_SMARTDRV : This option causes the function to replace an
 *                      existing SmartDrv line in, or add a new one to,
 *                      AUTOEXEC.BAT.  Replacement occurs in place to the
 *                      first SmartDrv occurrence.  If no old SmartDrv line
 *                      is found, SmartDrv is added as the first line.
 *
 * EXIT : Function returns a boolean indicating success or failure.
 *
 */
BOOL EditAutoexecBat(unsigned WorkNeeded, PSTR pszMouseName, FPFNERR fpfnPathTooLong)
{
   LPSTR    lpFileOffset = lpAutoBuff;
   LPSTR    lpTempVarOffset;
   LPSTR    pHead = lpAutoBuff;
   LPSTR    pTo, pSmartDrvInsert, pTmp;
   char     TmpWorkSpace[2*MAXPATHLEN];   // large enough to hold env. path
   unsigned uLen;                         // used to calc size of new buffer.
   BOOL     bNew         = FALSE;
   BOOL     bMouseFnd    = TRUE;
   BOOL     bPathFnd     = TRUE;
   BOOL     bTempFnd     = TRUE;
   BOOL     bSmartDrvFnd = TRUE;
   BOOL     bBufMod      = FALSE;
   char     szSetupPath[MAXPATHLEN];
   char     szDiskPath[MAXPATHLEN];
   char     szOldLine[MAXPATHLEN];
   char     szNewLine[MAXPATHLEN];
   char     szDevPath[MAXPATHLEN];
   char     szMouseCom[MAX_FILE_SPEC];
   char     szMouseBase[MAX_FILE_SPEC];
   PSTR     pszStart, pszEnd;
   BOOL     bIsAddY;

   if (! WorkNeeded)
      return bBufMod;

   if (WorkNeeded & DO_PATH)
      bPathFnd = FALSE;

   if (WorkNeeded & DO_MOUSE)
   {
      /* If DO_MOUSE then pszMouseName points to a valid string. */
      bMouseFnd = FALSE;
      if ( !lstrcmpi(pszMouseName, pszADD_Y) )
      {
         /* if /m:add_y was passed in then we know that we have found
            a MS mouse driver - i.e. NOT an HP MS mouse driver. */
         bIsAddY = TRUE;
         lstrcpy(szMouseCom, pszMSCOM);
      }
      else
      {
         bIsAddY = FALSE;
         lstrcpy(szMouseCom, pszMouseName);
         lstrcat(szMouseCom, pszCOMEXT);
      }
   }

   if (WorkNeeded & DO_TEMP)
      bTempFnd = FALSE;

   if (WorkNeeded & DO_SMARTDRV)
      bSmartDrvFnd = FALSE;

   /* Allocate new buffer big enough for the following new items: */

   ExpandFileName("0:", szSetupPath);
   uLen = (lstrlen(lpFileOffset) +   /* Length of current autoexec.bat    */
          (lstrlen(szSetupPath)) +   /* path, 1 for path.                 */
          7                     +   /* 2 CR, 2 LF, 2 NULL chars, 1 ';'   */
          SAFETY_DEPOSIT);

   if (bIsNetSetup)                 // If we're adding a net source dir to the
   {                                // path allocate space for it, too.
      ExpandFileName("1:", szDiskPath);
      uLen += lstrlen(szDiskPath);
   }

   if (WorkNeeded & DO_PATH)        // In case we need to add a new path line.
      uLen += MAXPATHLEN;

   if (WorkNeeded & DO_MOUSE)       // If we have to add a mouse install.
      uLen += MAXPATHLEN;

   if (WorkNeeded & DO_TEMP)              // lstrlen of installation dir +
      uLen += (lstrlen(szSetupPath) + 16);  // length of "set temp=tempCR,LF,NULL"

   /* Add space for the SmartDrv installation line. */

   if (WorkNeeded & DO_SMARTDRV)
      uLen += MAXPATHLEN;

   pTo = FALLOC(uLen);
   if (! pTo)
      return FALSE;

   // Save pointer to head of new buffer.  Set TEMP variable line default
   // position as first line in AUTOEXEC.BAT.
   pSmartDrvInsert = lpTempVarOffset = lpAutoBuff = pTo;

   /* Now, start looking through the autoexec.bat file for relevant info. */

   while (! ISEOF(*lpFileOffset))   // While not at end of AUTOEXEC.BAT.
   {
      bTempFnd |= fnTempLine(lpFileOffset);  // Check if line is TEMP.

      if ((WorkNeeded & DO_PATH) && ! bPathFnd )
      {
         // Check if path.
         if (fnPathline(lpFileOffset))
         {
            bPathFnd = TRUE;

            /* If path too long, just msg and don't add Windows to path */
            if ( (uLen = fnLinelenl(lpFileOffset)) > 127 )
               fpfnPathTooLong();
            else
            {
               fnCopyBuf(lpFileOffset, (LPSTR)TmpWorkSpace,uLen);
               fnTerminate(TmpWorkSpace);       // Find end, NULL terminate.

               // Edit the path.  If fail (too long) warn user
               if (fnEditPath(TmpWorkSpace,fpfnPathTooLong))
               {
                  pTo = fnCopyBuf(TmpWorkSpace, pTo, lstrlen(TmpWorkSpace));
                  *pTo++ = CR;
                  *pTo++ = LF;

                  // Keep track of line after first PATH statement for TEMP
                  // variable line.
                  lpTempVarOffset = pTo;

                  bNew = TRUE;
                  bBufMod = TRUE;
               }
            }
         }
      }

      if ( (WorkNeeded & DO_MOUSE) && ! bMouseFnd )
      {
         // Mouse line?
         if ( IsFileLine(lpFileOffset, szMouseCom) )
         {
            BOOL bYPresent;

            MyLstrcpyn(szOldLine, lpFileOffset, fnLinelenl(lpFileOffset));

            /* Is there already a '/Y' on the existing line? */
            if ( fnMystrstr(szOldLine, pszSLASH_Y) )
               bYPresent = TRUE;
            else
               bYPresent = FALSE;

            /* If we are only going to add a /y and there is already one
               present then we are done. */
            if ( !(bIsAddY && bYPresent) )
            {
               ExtractBaseFileName(szMouseCom, szMouseBase);
               DetermineDeviceExtent(szOldLine, szMouseBase,
                                     &pszStart, &pszEnd);

               if ( bIsAddY )
               {
                  lstrcpy(szNewLine, szOldLine);
                  szNewLine[pszEnd - szOldLine] = '\0';
                  lstrcat(szNewLine, pszSPACE);
                  lstrcat(szNewLine, pszSLASH_Y);
                  lstrcat(szNewLine, pszEnd);
               }
               else
               {
                  lstrcpy(szNewLine, szOldLine);
                  szNewLine[pszStart - szOldLine] = '\0';

                  /* concatenate MouseX.com fully qualified path. */
                  GLGetObject(glhPathList, gohDevPath, szDevPath);
                  catpath(szDevPath, szMouseCom);
                  lstrcat(szNewLine, szDevPath);

                  /* Add /Y switch if neccessary. */
                  if ( !bYPresent )
                  {
                     lstrcat(szNewLine, pszSPACE);
                     lstrcat(szNewLine, pszSLASH_Y);
                  }

                  /* Tack on remaining text from old mouse line. */
                  lstrcat(szNewLine, pszEnd);
               }

               /* Are the lines different? */
               if ( lstrcmpi(szNewLine, szOldLine) )
               {
                  /* YES, Replace old line with new mouse line. */
                  pTo = fnCopyBuf(szNewLine, pTo, lstrlen(szNewLine));
                  bBufMod = TRUE;
                  bNew = TRUE;
               }
               else
               {
                  /* We need a way to tell fnTweekMouse that we have found
                     a mouse line but that it did not need updating.
                     This is how we do it. */
                  *pszMouseName = DONT_SET_BUFMOD;
               }
            }
            else
               *pszMouseName = DONT_SET_BUFMOD;

            bMouseFnd = TRUE;
         }
      }

      if ((WorkNeeded & DO_SMARTDRV) && ! bSmartDrvFnd)
      {
         // SmartDrv line?
         if (IsFileLine(lpFileOffset, BAMBI))
         {
            /* Copy Line with BAMBI to near data area. */
            MyLstrcpyn(szOldLine, lpFileOffset, fnLinelenl(lpFileOffset));

            DetermineDeviceExtent(szOldLine, BAMBIBASE, &pszStart, &pszEnd);

            /* Effectively copy old Line up to pszStart. */
            lstrcpy(szNewLine, szOldLine);
            szNewLine[pszStart - szOldLine] = '\0';

            /* concatenate BAMBI fully qualified path. */
            GLGetObject(glhPathList, gohDevPath, szDevPath);
            catpath(szDevPath, BAMBI);
            lstrcat(szNewLine, szDevPath);

            if ( (! gbFastDiskInstalled) && (! fnMystrstr(szOldLine,"/L")) )
               lstrcat(szNewLine,LOAD_LOW_SWITCH);

            /* Tack on remaining text from old bambi line. */
            lstrcat(szNewLine, pszEnd);

            /* Are the lines different? */
            if (lstrcmpi(szNewLine, szOldLine))
            {
               /* YES, Replace old line with new Bambi line. */
               pTo = fnCopyBuf(szNewLine, pTo, lstrlen(szNewLine));
               bBufMod = TRUE;
               bNew = TRUE;
            }
            bSmartDrvFnd = TRUE;
         }
      }

      if (! bNew)
         pTo = fnCopyBuf(lpFileOffset, pTo, fnLinelenl(lpFileOffset));

      if (lpTempVarOffset == lpAutoBuff && fnPathline(lpFileOffset))
         lpTempVarOffset = pTo;

      bNew = FALSE;
      lpFileOffset = fnNextConfigLine(lpFileOffset);

      // If all work is done...
      if (bPathFnd && bMouseFnd && bTempFnd && bSmartDrvFnd)
      {
         fnCopyBuf(lpFileOffset, pTo, REMAINDER);
         break;                                    // ...then we're done.
      }
   }

   // Now if a path was not found, add one to end of AUTOEXEC.BAT.
   if (! bPathFnd)
   {
      // Only add CR / LF if there are actually any characters in
      // AUTOEXEC.BAT.
      if (ISEOF(*lpFileOffset) &&
          (lpFileOffset > pHead) &&
          ! ISCRLF(*(lpFileOffset - 1)))
      {
         // We only need to do this when we know lpFileOffset is at the end
         // of the original AUTOEXEC.BAT, and there are any characters in
         // AUTOEXEC.BAT.
         *pTo++ = CR;
         *pTo++ = LF;
      }

      
      TmpWorkSpace[0] = ADDED_LINE_SIGN;
      lstrcpy(TmpWorkSpace+1, pszPATH);
      lstrcat(TmpWorkSpace, "=");
      lstrcat(TmpWorkSpace, szSetupPath);
      lstrcat(TmpWorkSpace, pszPATHtail);

      pTo = fnCopyBuf(TmpWorkSpace, pTo, lstrlen(TmpWorkSpace));
      *pTo++ = CR;
      *pTo++ = LF;

      // Keep track of line immediately after first PATH line as position for
      // TEMP variable line.
      lpTempVarOffset = pTo;

      bBufMod = TRUE;
      pTo = fnCopyBuf(lpFileOffset, pTo, REMAINDER);
   }

   // And if a temp was not found add one immediately after the last path
   // statement found.
   if (! bTempFnd)
   {
      if (ISEOF(*lpFileOffset) && ! ISCRLF(*(lpFileOffset - 1)) && bPathFnd)
      {
         // We only need to do this when we know lpFileOffset is at the end
         // of the original AUTOEXEC.BAT, and it hasn't been done in the path
         // clause immediately above.
         *pTo++ = CR;
         *pTo++ = LF;
      }

      // Don't leave extraneous null characters or control-Zs before the TEMP
      // variable line...
      if (ISEOF(*lpTempVarOffset))
      {
         while (ISEOF(*lpTempVarOffset))
            lpTempVarOffset--;

         lpTempVarOffset++;
      }

      // Create the TEMP variable line.
      TmpWorkSpace[0] = ADDED_LINE_SIGN;
      lstrcpy(TmpWorkSpace+1, pszSET);
      lstrcat(TmpWorkSpace, pszSPACE);
      lstrcat(TmpWorkSpace, pszTEMP);
      lstrcat(TmpWorkSpace, "=");
      lstrcat(TmpWorkSpace, szSetupPath);
      catpath(TmpWorkSpace, pszTEMP);

      // We could do this as a lstrcat(TmpWorkSpace, "\r\n"), but we'll code
      // it out explicitly to be consistent with the rest of the function.
      pTmp = TmpWorkSpace + lstrlen(TmpWorkSpace);
      *pTmp++ = CR;
      *pTmp++ = LF;
      *pTmp = '\0';

      // Make room in the autoexec.bat buffer for the new "SET TEMP=" line,
      // and insert it into the buffer.  Use lpTempVarOffset as pointer to
      // insertion point for TEMP variable line.
      pTo = Insert(lpTempVarOffset, TmpWorkSpace);

      // Make sure the TEMP directory exists.
      lstrcpy(TmpWorkSpace,szSetupPath);
      catpath(TmpWorkSpace,pszTEMP);

      DosMkDir(TmpWorkSpace);
      bBufMod = TRUE;
   }

   /* And if a SmartDrv line was not found, add one as the first line. */
   if (! bSmartDrvFnd)
   {
      /* Add cookie indicating that this is a line Setup has added to
         AUTOEXEC.BAT. */
      szNewLine[0] = ADDED_LINE_SIGN;

      GLGetObject(glhPathList, gohDevPath, szDevPath);
      lstrcpy(szNewLine+1, szDevPath);
      catpath(szNewLine, BAMBI);

      uLen = lstrlen(szNewLine);
      szNewLine[uLen] = CR;
      szNewLine[uLen+1] = LF;
      szNewLine[uLen+2]   = '\0';

      if ( ISEOF(*lpFileOffset) && ! ISCRLF(*(lpFileOffset - 1)) &&
           bPathFnd && bTempFnd )
      {
         /* We only need to do this when we know lpFileOffset is at the end
          * of the original AUTOEXEC.BAT, and it hasn't been done in the path
          * clause immediately above. */
         *pTo++ = CR;
         *pTo++ = LF;
      }

      /* Make room at the start of the AUTOEXEC.BAT buffer for the new
       * SmartDrv line, and insert it into the buffer. */
      pTo = Insert(pSmartDrvInsert, szNewLine);

      bBufMod = TRUE;
   }

   if (ISEOF(*lpFileOffset))
      *pTo = '\0';                  // Assure buffer is terminated.

   FFREE(pHead);                    // Free the old buffer.
   return bBufMod;                  // Return state of buffer
}


/* fnTweekMouse
 *
 * Function will look into the autoexec.bat and config.sys files and
 * replace an existing mouse.com/mouse.sys file installation entry with
 * a new entry line which will install a new mouse driver from the windows
 * installation directory.
 *
 *  ENTRY: pszMouseDrv  - Buffer of sufficent size to hold the name of the
 *                        mouse driver + the logocal drive volume.
 *
 *         pszMouseName - Name of mouse driver to be upgraded. One of:
 *                        hpmouse,mouse.
 *
 *  RETURNS: No formal return, fills buffer provided with name of DOS
 *                             mouse driver.
 *
 */
void FAR PASCAL fnTweekMouse(PSTR pszMouseDrv, PSTR pszMouseName)
{
   char  szOldLine[MAXCMDLINELEN];
   char  szNewLine[MAXCMDLINELEN];
   char  szInfLine[MAX_INF_LINE_LEN];
   char  szProf[MAX_INF_LINE_LEN];
   char  *pszMsToInstall, *pszMsFnd, *pszStart, *pszEnd;
   BOOL  bIsAddY = FALSE, bSlashYPresent = FALSE;
   BOOL  bMStoInstall = FALSE, bMSInstalled = FALSE;
   BOOL  bHPtoInstall = FALSE, bHPInstalled = FALSE;
   BOOL  bDeviceFnd = FALSE, bInstallFnd = FALSE;
   BOOL  bMsLineFnd = FALSE, bInstallSame = FALSE;

   /* Make sure config files are open and read into global memory. */
   if ( !OpenBootFiles() )
      return;

   *pszMouseDrv = '\0';
   szProf[0] = '\0';

   if (! lstrcmpi(pszMouseName, pszADD_Y) )
      bIsAddY = TRUE;

   /* EditAutoexecBat will modify *pszMouseName if there was a Mouse line
      present but it did not need to modify it.  The reason for doing this
      is that EditAutoexecBat will return FALSE if it does not need to
      Modify AUTOEXEC.BAT regardless of whether it found a mouse line
      or not. */
   if ( EditAutoexecBat(DO_MOUSE, pszMouseName, NULL) ||
        *pszMouseName == DONT_SET_BUFMOD )
   {
      if ( *pszMouseName != DONT_SET_BUFMOD )
         gbAutoMod = TRUE;

      if ( !bIsAddY )
      {
         lstrcpy(szProf, pszMouseName);
         lstrcat(szProf, pszCOMEXT);
      }
   }
   else
   {
      /* First, find out what mouse driver if any is in config.sys. */
      if ( ConfigFindRemove(pszMSSYS, szOldLine, CFR_FIND) )
      {
         pszMsFnd = pszMSSYS;
         bMSInstalled = TRUE;
         bDeviceFnd = TRUE;
      }
      else if ( ConfigFindRemove(pszHPSYS, szOldLine, CFR_FIND) )
      {
         pszMsFnd = pszHPSYS;
         bHPInstalled = TRUE;
         bDeviceFnd = TRUE;
      }
      else if ( ConfigFindRemove(pszMSCOM, szOldLine, CFR_FIND_INSTALL) )
      {
         pszMsFnd = pszMSCOM;
         bMSInstalled = TRUE;
         bInstallFnd = TRUE;
      }
      else if ( ConfigFindRemove(pszHPCOM, szOldLine, CFR_FIND_INSTALL) )
      {
         pszMsFnd = pszHPCOM;
         bHPInstalled = TRUE;
         bInstallFnd = TRUE;
      }

      /* We want to add a MOUSE(HP).SYS to CONFIG.SYS
         if one isn't present, since we found a DOS level mouse
         driver was loaded and we didn't find a mouseX.com in
         AUTOEXEC.BAT. */
      if ( bIsAddY || !lstrcmpi(pszMouseName, pszMOUSE) )
      {
         bMStoInstall = TRUE;
         if ( bInstallFnd )
            pszMsToInstall = pszMSCOM;
         else 
            pszMsToInstall = pszMSSYS;
      }
      else
      {
         bHPtoInstall = TRUE;
         if ( bInstallFnd )
            pszMsToInstall = pszHPCOM;
         else
            pszMsToInstall = pszHPSYS;
      }
      
      bMsLineFnd = (bDeviceFnd || bInstallFnd);

      if ( bMsLineFnd )
         bSlashYPresent = (fnMystrstr(szOldLine, pszSLASH_Y) != NULL);

      bInstallSame = ((bHPInstalled && bHPtoInstall) ||
                      (bMSInstalled && bMStoInstall));

      /* If Mouse found in config.sys is the same as the one we would add
         AND it does have a /y switch and all we are doing is adding
         the Y switch then just return. */
      if ( bIsAddY && bMsLineFnd && bSlashYPresent && bInstallSame )
         return;

      /* If we get to here we need to do something to the mouse line.
         If we found a mouse line replace it with new one we will build.
         If not, build one from scratch. */
      if ( bMsLineFnd )
      {
         DetermineDeviceExtent(szOldLine, pszMsFnd, &pszStart, &pszEnd);

         if ( bIsAddY && bInstallSame )
            MyLstrcpyn(szNewLine, szOldLine, pszEnd - szOldLine);
         else
         {   
            MyLstrcpyn(szNewLine, szOldLine, pszStart - szOldLine);
      
            /* Append new mouse. Use szInfLine as tmp buffer
               (it's convenient). */
            GLGetObject(glhPathList, gohDevPath, szInfLine);
            catpath(szInfLine, pszMsToInstall);
            lstrcat(szNewLine, szInfLine);
         }

         /* Append /Y (if neccessary). */
         if ( !bSlashYPresent )
         {
            lstrcat(szNewLine, pszSPACE);
            lstrcat(szNewLine, pszSLASH_Y);
         }

         /* Copy remainder of old line. */
         lstrcat(szNewLine, pszEnd);

         /* If lines are different, replace old line. */
         if ( lstrcmpi(szOldLine, szNewLine) )
         {
            ConfigFindRemove(pszMsFnd, NULL, CFR_REMOVE_LAST_FIND);
            ModifyConfigSys(szNewLine, MCS_REPLACE_DEVICE);
            gbSysMod = TRUE;
         }
      }
      else
      {
         /* We need to add a DEVICE=(C:\WINDOWS)\MOUSE(HP).SYS /Y line to
            config.sys. */
         lstrcpy(szNewLine, pszDEVICE_EQ);

         /* Append new mouse and /Y. Use szInfLine as tmp buffer
            (it's convenient). */
         GLGetObject(glhPathList, gohDevPath, szInfLine);
         catpath(szInfLine, pszMsToInstall);
         lstrcat(szNewLine, szInfLine);
         lstrcat(szNewLine, pszSPACE);
         lstrcat(szNewLine, pszSLASH_Y);

         ModifyConfigSys(szNewLine, MCS_ADD_DEVICE);
         gbSysMod = TRUE;
      }

      /* If we are not just doing an Add Y OR we did not find a mouse
         line in Config.sys OR we are not installing the same mouse
         which we found then we will have to copy a new mouse driver. */
      if ( !bIsAddY || !bMsLineFnd || !bInstallSame )
      {
         if ( bHPtoInstall )
         {
            if ( bInstallFnd )
               lstrcpy(szProf, pszHPCOM);
            else
               lstrcpy(szProf, pszHPSYS);
         }
         else
         {
            if ( bInstallFnd )
               lstrcpy(szProf, pszMSCOM);
            else
               lstrcpy(szProf, pszMSSYS);
         }
      }
   }

   /* Last thing to do, get name of DOS mouse driver to copy. */
   if ( *szProf )
   {
      infGetProfileString(NULL, DOS_MOUSE_SECT, szProf, szInfLine,
                          sizeof(szInfLine));
      infParseField(szInfLine, 1, pszMouseDrv, MAX_FILE_SPEC);
   }
}
#endif // !DOSONLY
