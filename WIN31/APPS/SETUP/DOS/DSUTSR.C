/*******************************************************************
 *                                                                 *
 * FILE : dsutsr.c       PROJECT : Windows Setup Program (DOS part *
 * CREATED : 05/01/91 BY : VLADS , WINDEV                          *
 *                                                                 *
 * FUNCTIONS :                                                     *
 *   Contains one external function:                               *
 *                                                                 *
 * DetectBadTSR(Deadly, Danger) - returns two filenames list       *
 *   first - with deadly dangerous TSRs or drivers which are       *
 *   present in DOS configuration files and in setup.inf file      *
 *   and are not responsible to test broadcast call through INT 2F *
 *   Caller ( which will be DOS setup part of Win 3.x install      *
 *   can later make any decision concerning these two lists        *
 *                                                                 *
 * MODIFICATIONS :                                                 *
 *   05/01/91 Created VLADS                                        *
 *                                                                 *
 ******************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <dos.h>
#include <direct.h>
#include <string.h>
#include <errno.h>
#include <io.h>
#include <ctype.h>

#include "dsu_hdr.h"
#include "..\common\sudefs.h"

#ifndef DEADLY
#define DEADLY "incompTSR1"
#endif
#ifndef DANGER
#define DANGER "incompTSR2"
#endif


#define MAX_TSR_FOUND 30
#define MAX_NESTED_BATCH 3
#define EMPTY_STRING(s) (s[0]=='\0')
#define BARRIER_STRING "zzzzzzzz.zzz"

#define SUBST   0x1000
#define JOIN    0x2000


/*------ Externally visible entry points-------------------------*/

int DetectBadTSR(WORD uFlags);

BOOL IsNameInList(FILELIST List, FILESPEC szName);
BOOL AddNameToList(FILELIST List, int *n, FILESPEC szFname);


extern void FAR fnGetArenas(void *,FILELIST,FILELIST);
extern BOOL FAR IsAppendPresent(void);
extern BOOL FAR IsAssignPresent(void);
extern BOOL FAR IsSquished(int);

/*------- Private static variables and entry points -------------*/

/* Attn: All declarations here are made static intentionally to  *
 * hide realization details from outside. Changing declarations  *
 * can cause undesirable side effects if caller will have the    *
 * same global variable names or entry points                    */

static FILESPEC CallNames[150];

static int nLevel = 0;
static int iNamesIndex = 0;
static int iAutoBegin= 0, iConfBegin = 0, iRunBegin =  0;
static int iAutoTotal= 0, iConfTotal = 0, iRunTotal =  0;

void CheckSection(char *szSection, TEXTLINE szScreen[], char *szFileName);

static void StripBatchFile(char *FilePath, FILELIST CallNames);
static void StripConfigFile(char *FilePath, FILELIST CallNames);

static void DetectExtension(char *, char *,char *, char *);

static char* CutTail(char *line);
static BOOL IsInternalDOSCommand(char *szName);

static BOOL strallascii(char * string);


/* Following are some static variables which will be used in recursive */
/* function - so I can not declare them as automatic                   */


static BOOL   bFirstContin = TRUE;        /* Flag shows that we are in */
                                          /* first contiguous part of  */
                                          /* autoexec.bat( no goto, if */

static int    nCurrentDrive, nOriginalDrive ;
static char   szCurrentDir[_MAX_PATH], szOriginalDir[_MAX_PATH];         

#define MAX_INFO_SAVED 12                 /* Max # of drives saved     */
#define MAX_ARENA_SAVED 64

typedef struct                            /* We save current situation */
       {                                  /* about each used in batch  */
        int                 nDrive;       /* drive ( current path )    */
        char  szOrigDir[_MAX_PATH];
       } DRIVE_INFO;

typedef struct
        {
          unsigned   uAddress;
	  unsigned      uFlag;
	  char     szName[10];
        } ARENA_INFO;


static int  nDrivesSaved = 0, i = 0 ; 

static  DRIVE_INFO   *DriveInfo;
static  ARENA_INFO   *ArenaInfo;

static  char szTemp[164] = "";
static  FILESPEC  Deadly[2],Danger[2];


/*-------  Module body code part --------------------------------*/

int DetectBadTSR(WORD uFlags)
{


 char szFname[32]="";
 int  (*pfnCompare)(void *, void *);
 int  i = 0;
 unsigned   DriveList[26];
 int        CDS_Count;
 WORD       MsgBits = 0;

 char szAutoexecPath[_MAX_PATH] = "",
      szConfigPath[_MAX_PATH] = "";

 /*    Initialize internal and global variables                          */

 pfnCompare = stricmp;          /* Function pointer to pass to quicksort */
 
 nLevel = 0;                    /* Limit for nested batch calls variable */
 iNamesIndex = 0 ;              /* Collecting index                      */

 strcpy(CallNames[0], "");      /* Mark empty array in the beginning     */
 Deadly[0][0] = Danger[0][0] = '\0';

 fnDrawStandardFooter(STDFOOTERTEXTCOLOR,szSearchTSRs,NULL);

 /*----------------------------------------------------------------*
  * prepare to get all names both from autoexec.bat and config.sys *
  *----------------------------------------------------------------*/

 nOriginalDrive = _getdrive();  /* Save current system information (dr+path*/
 _getdcwd(nOriginalDrive, szOriginalDir, _MAX_PATH);


 // Allocate memory for information saving - if not available - 
 // BfirstContin will consists of FALSE from the beginning

 DriveInfo = (DRIVE_INFO *) 
             calloc( MAX_INFO_SAVED, sizeof(DRIVE_INFO));

 bFirstContin = ( DriveInfo == NULL ) ? FALSE : TRUE ;

 gbPathSearch = TRUE;                    /* For INT 24 handler                    */
 
 fnGetFilePath(szAutoexecPath, AUTOEXEC_BAT);


 // We are pretending that it is a BOOT time path . In order to perform
 // file search correctly we have to track current drive after drive 
 // switching commands in batch file. But I can do for sure only in first
 // continuos part of autoexec.bat i.e. before first control switching
 // command (goto, if ). 


 nCurrentDrive = toupper(szAutoexecPath[0]) - 'A' + 1;
 if ( nCurrentDrive <= 0 )
       nCurrentDrive = 3;

 // If boot drive is current - no save to avoid duplication. If not - 
 // save it as first entry in our table. After that - make boot drive 
 // current - reproducing boot process configuration                  
  

 if ( (nOriginalDrive != nCurrentDrive) &&
      bFirstContin )
   {
    DriveInfo[nDrivesSaved].nDrive = nCurrentDrive;
    _getdcwd(nCurrentDrive, szTemp, _MAX_PATH);
    strcpy(DriveInfo[nDrivesSaved++].szOrigDir, szTemp);  
   }

 // Set current directory to root directory of boot drive.

 _chdrive(nCurrentDrive);
 chdir("\\");


 // Call recursive procedure which can strip out all calls from batch file
 // and analog procedure for configuration file.

 if ( uFlags & TSR_SEARCH_BAT )
 {
   iAutoBegin = iNamesIndex;
   StripBatchFile(szAutoexecPath, CallNames);
   iAutoTotal = iNamesIndex - iAutoBegin;
 }

 if ( uFlags & TSR_SEARCH_SYS )
 {
    iConfBegin = iNamesIndex;
    fnGetFilePath(szConfigPath, CONFIG_SYS);
    StripConfigFile(szConfigPath, CallNames);
    iConfTotal = iNamesIndex - iConfBegin;
 } 

 // During execution of previous proc some drives can change their 
 // current directories. In these cases information about their original
 // state is stored in array. Now we have to restore it and free memory
 // allocated for this array.

 for( i=0 ; i < nDrivesSaved; i++)    
    chdir(DriveInfo[i].szOrigDir);

 free( DriveInfo );

 // After that we restore to the original current drive and its directory.

 _chdrive( nOriginalDrive);
 chdir(szOriginalDir);

 gbPathSearch = FALSE;


 if ( uFlags & TSR_SEARCH_MEM )
 {
    //
    // Add to the list names of actually running processes
    //
 
    // Allocate memory for information saving 
    //
 
 
    ArenaInfo = (ARENA_INFO *) 
                calloc( MAX_ARENA_SAVED, sizeof(ARENA_INFO));
 
    if ( ArenaInfo != NULL )
      {
 
        // Call function which creates array of arena descriptors
        // each of them shows name, flags and adress of arena
        // Last element of returned list is marked by zero address
        // Nb : Other 2 parameters are dummy because functions is used
        // in win386 and there they passed lists of TSR names to set flags
        // in return.

        fnGetArenas( ArenaInfo,Deadly,Danger);

        iRunBegin = iNamesIndex;
 
        for( i=0 ; i < MAX_ARENA_SAVED, ArenaInfo[i].uAddress != 0; i++)
        {
 
            strcpy(szFname,ArenaInfo[i].szName);
            strupr(szFname);
 
            //
            // We include name of arena in the list only if:
            //  - It is running process
            //  - Name was not corrupted ,i.e. consists of valid symbols
            //
 
 
    	      if ( (szFname[0] != '\0')  && (strallascii(szFname)) )
            {
 
                strcat(strcpy(szTemp,szFname),".com");        
                AddNameToList(CallNames, &iNamesIndex, szTemp);
 
                strcat(strcpy(szTemp,szFname),".exe");        
                AddNameToList(CallNames, &iNamesIndex, szTemp);
            }
       
        } /* End for */
 
        iRunTotal = iNamesIndex - iRunBegin;
        free( ArenaInfo);
 
      }

 }  /* Endif search memory */


 /*
  * Check for some special TSRs ( APPEND,ASSIGN,JOIN,SUBST)
  */

 for ( i = 0; i < CDS_Count ; i++ ) 
    DriveList[i] = 0;

 if (CDS_Count = GetDrvInfo((LPSTR) DriveList) )
   for ( i = 0; i < CDS_Count ; i++ ) 
      if ( DriveList[i] )
         if ( DriveList[i] & 0x1000 )        // Look through the list and see
            MsgBits |= SUBST;                // if any are joined or subst'd
         else if ( DriveList[i] & 0x2000 )
            MsgBits |= JOIN;

 if ( MsgBits & SUBST )
    AddNameToList(CallNames, &iNamesIndex, "subst.exe");

 if ( MsgBits & JOIN )
    AddNameToList(CallNames, &iNamesIndex, "join.exe");

 if ( IsAssignPresent() )
    AddNameToList(CallNames, &iNamesIndex, "assign.com");

 if ( IsAppendPresent() )
    AddNameToList(CallNames, &iNamesIndex, "append.exe");


 /* Now we have list of all program names found from autoexec.bat
    config.sys and memory. We will check all of them against two
   lists from setup.inf and display appropriate screen if at least
   one was found. Information is also written to the file.
   */
 
 if ( iNamesIndex >= 0  )
 {

    CheckSection(DEADLY,DoDeadTSR,"remove.txt");
 
    CheckSection(DANGER,DoDangerTSR,"problems.txt");
  
 }

return 0;


}

 /***********************************************************
  *
  * Function check our names list against given section and
  * if found common names display info screen.
  *
  ***********************************************************
  */
void CheckSection(char *szSection, TEXTLINE szScreen[], char *szFileName)
{

   int iOut = 0, i = 0;
   int iKey;
   char szTmpBuf[MAX_INF_LINE_LEN];
   char pOutStrings[MAX_TSR_FOUND][128];
   char *pszSubs[MAX_TSR_FOUND];
   char szSource[MAX_FILE_SPEC];
   char szDescription[MAX_INF_LINE_LEN];

   for (i=0;i<MAX_TSR_FOUND; i++)
      strcpy(pOutStrings[i]," ");

   for(i=0; i< iNamesIndex; i++)
   {
      if ( infGetProfileString(NULL,szSection,CallNames[i],
                               szTmpBuf,sizeof(szTmpBuf)))
      {
        /* Read brief description from inf string */

        if (!infParseField(szTmpBuf,1,szDescription,sizeof(szDescription)))
         strcpy(szDescription,"");

        /* Create string with name of source where TSR was found */
        if ( ( i >= iAutoBegin ) && ( i < iAutoBegin+iAutoTotal ) )
         strcpy(szSource,szInAutoExec );
        else
        if ( ( i >= iConfBegin ) && ( i < iConfBegin+iConfTotal ) )
         strcpy(szSource,szInConfigSys   );
        else
        if ( ( i >= iRunBegin ) && ( i < iRunBegin+iRunTotal ) )
         strcpy(szSource,szRunning );
        else
         strcpy(szSource,szUnknown);

        *szTmpBuf = '\0';
        sprintf(szTmpBuf," %-12s  %-16s %-30s",CallNames[i],szSource,szDescription);
        strncpy(pOutStrings[iOut],szTmpBuf,127);
        pOutStrings[iOut][127] = '\0';
        iOut++;

      }
   } /* end for */

   /* if at least one was found - create dialog screen        */

   if ( iOut > 0 )
   {
   
     CLEARSCREEN(STDWINDOWCOLOR);   
     fnDrawStandardFooter(STDFOOTERTEXTCOLOR,
                          EnterToExit,ExitOpt,CtoContinue,NULL);
   
     for(i=0;i<MAX_TSR_FOUND;i++)
        pszSubs[i] = pOutStrings[i];
   
     fnDrawInfoText(szScreen,pszSubs,&StdColors);
   
     fnFlushKeys();

     iKey = fnMyGetc();   
   
     while ( TRUE  )    
     {   
        if ( toupper(iKey) == ContinueChar )   
           return ;   
   
        if ( iKey == F3 || iKey == ENTER )   
           fnPaintErrorText(WindowsNotInstalled,NULL,   
                          NON_FATAL,EnterOpt,ExitOpt,0);   
   
        iKey = fnMyGetc();   
     }
   }

}

/*************************************************************
 *                                                           *   
 * Function recursively reads  batch file and strips calls   *
 *                                                           *
 *************************************************************/ 

static char szDrive[3], szDir[65], szFname[MAX_FILE_SPEC], szExt[4];
static char     szSeps[]=" /,;=";


void StripBatchFile(char *FilePath, FILELIST CallNames)

{
  
  FILE                     *fh;    /* File handler to read open */
  char             szLine[129];
  char *szCommand, *szArgument;
  char            *pszFileName;
  BOOL   bLookOnlyLocalHD = FALSE; /* Look only into local HD references */
  int                   iDrive;
  

  if ( (fh = fopen(FilePath, "r")) == NULL )
    return;

/*------------------------------------------------------------------*
 * Read all containing in autoexec.bat and <children>.bat files     *
 * lines and take all executables calls from them.                  *
 *                                                                  *
 * Possibilities:                                                   * 
 *                                                                  *
 *  rem line  - cut off                                             *
 *                                                                  *
 *  switching current drive - save current path for new drive if it *
 *     was not saved already. This is done only for first continuos *
 *     part of batch file ( before first if or goto). Goal is to    *
 *     restore current system configuration after function end.     *
 *                                                                  *
 *  internal DOS command - if call - process child, if not - skip   *
 *                                                                  *
 *  fully qualified call ( with path ) - take and put into list     *
 *                                                                  *
 *  only name - try to determine extension looking for files on PATH*
 *              and put into list if not batch file. Otherwise make *
 *              recursion ( now the same as call command ).         *
 *              If extension is unclear - put two entries into list *
 *              ( one for .exe, one for .com )                      *
 *------------------------------------------------------------------*/

 // Check if drive is compressed using Stacker or Squish software
 // For these cases we want to avoid checking remote drive references
 // innside of bacth files analysis

 iDrive = IS_DRIVE_FIRST(FilePath) ? toupper(*FilePath) - 'A' :
                                     GetCurrentDrive();

 if ( IsSquished( iDrive) )
      bLookOnlyLocalHD = TRUE;

  while ( fgets(szLine, 128 , fh) )
   {
     CutTail(szLine);                         /* Cut off all trailing garbage */

     if ( ( strlen(szLine) == 0 ) || ( szLine[0] == ':') )
             continue;

     strlwr(szLine);
     
     if (strnicmp(szLine,"rem",3) == 0)       /* Don't look into comments     */
          continue;

     szCommand = strtok( szLine, szSeps);     /* Take the command name        */


     // In first continuos part of autoexec.bat and possibly its children
     //	we track drive and directory switching. Every time when drive is
     // is switched we save state of target drive ( its current dir) only
     // it is not saved yet in array. In this way we will be able to restore
     // original state of directories after proc ends.

    if ( (strlen(szCommand) == 2 ) &&     /* If drive switching - save    */
         ( szCommand[1] == ':' ) )        /* info about new drive         */
       {

         if ( bFirstContin ) 
           {
          
             nCurrentDrive = toupper(szCommand[0]) - 'A' +1;
             _chdrive(toupper(szCommand[0]) - 'A' +1 ); 
              

             // Look for drive in the table
             for (i = 0; i < nDrivesSaved; i++)
               if ( nCurrentDrive = DriveInfo[i].nDrive)
                 break;


             // If it's not saved yet - save its dir and set to root because
             // when we processing autoexec.bat we are imitating boot process. 
             if ( i >= nDrivesSaved )
                {     
                  _getdcwd(nCurrentDrive, szCurrentDir, _MAX_PATH);
                  DriveInfo[nDrivesSaved].nDrive = nCurrentDrive;
                  strcpy(DriveInfo[nDrivesSaved].szOrigDir, szCurrentDir);
                  nDrivesSaved++;

                  chdir("\\");
	  
                }       

           }

        continue;                         /* Doesn't make a sense to process*/
                                          /* it more                       */

       }
     
     /* Now we parse command line and perform some processing */

     _splitpath(szCommand, szDrive, szDir, szFname, szExt);
                    
     /* Check if we can just skip first token ( loadhi, lh)   */
              
     if ( strstr("loadhigh,lh",szFname) != NULL )          
     {          
        if ( ! (szArgument = strtok(NULL, szSeps) ) )
          continue;
        _splitpath(szArgument, szDrive, szDir, szFname, szExt);

     }          
     else

      // Check if this is only name without other attributes - it can be
      // DOS internal command and we don't need them in the list.

      if ( EMPTY_STRING(szDrive) &&          /* DOS internal commands can't  */
           EMPTY_STRING(szDir)   &&          /* have path or extension       */
           strlen(szExt) <= 1 ) 		         /* But ext can be '.' f.e echo. */
        
         if(IsInternalDOSCommand(szFname) )
           {
     
            // If it is "call" command - invoke ourself. But to avoid 
            // excessive memory use - do it only in nested level is less than MAX 
            // First argument of call command is name of the batch file.

            if ( (stricmp(szFname,"call") == 0 ) &&
                 ( nLevel < MAX_NESTED_BATCH ) ) 
              {
                nLevel++;
                szArgument = strtok(NULL, szSeps);

                //
                // Look for extension and if not exist - add ".bat"
                //

                pszFileName = FileName(szArgument);
                while ( *pszFileName != '.' )
                {
                  if ( !*pszFileName )
                  {
                    strcat(szArgument,".bat");
                    break;
                  }
                  pszFileName++;
                }

                // Apply our stripping to this file

                StripBatchFile(szArgument, CallNames);
                nLevel--;
     
                // If third argument present - it can be label of returning 
                // line ( DOS 3.30 and later). This case is the same as "goto"
                // after "call" - we have to reset continuity flag.

                if ( (szArgument = strtok(NULL, szSeps)) != NULL )
                  bFirstContin = FALSE ;
     
               }
            else 
               /* All commands changing control (goto etc.) reset flag */

               if ( strstr("goto,if,for",szFname) != NULL )
                  bFirstContin = FALSE ;
       
            continue;
     
         } /* endif Internal command */
     
     // If drive is pointed and is not local HD and boolean OnlyLocalHD
     // is set - stop here analyzing
     if ( bLookOnlyLocalHD && *szDrive )
     {
        strupr(szDrive);

        if ( DosRemoveable(*szDrive) ||
             DosIsRemote(*szDrive-'A') )
           continue;

     }

     // If we don't have an extension in command line - we try to detect 
     // default extension looking into searching path for executables with
     // differebt extensions.

     if ( !szExt[0] )
         DetectExtension(szDrive, szDir, szFname, szExt); 

     // If this file is batch file - do the same processing as "call" command
     // passing full name of this file.

     if ( stricmp(szExt,".bat") == 0 )     
       {                                   
          nLevel++;
          StripBatchFile(szCommand, CallNames);
          nLevel--;
          continue;
       }

     // If extension is determined - concatenate it with file name and add
     // to the list of found names. If not - add both .exe and .com
     // extensions to avoid missing files
           
     if ( strlen(szExt) > 0 )                 
       {                                     
          strcat(szFname,szExt);        
          AddNameToList(CallNames, &iNamesIndex, szFname);
       }
     else
       {
          strcat(strcpy(szTemp,szFname),".com");        
          AddNameToList(CallNames, &iNamesIndex, szTemp);
          strcat(strcpy(szTemp,szFname),".exe");        
          AddNameToList(CallNames, &iNamesIndex, szTemp);

       }

   }  /* while eof */

   fclose(fh);


}

/*************************************************************
 *                                                                                                                         *
 * Function consequently reads configuration file and strips *
 * device drivers names from it                                                             *
 *                                                                                                                         *
 *************************************************************/ 

void StripConfigFile(char *FilePath, FILELIST CallNames)

{
  FILE                  *fh;    /* File handler to read open */
  char          szLine[129];
  char           *szCommand;
  char     szSeps[]=" /,;=";
  char              *pcToken;

  if ( (fh = fopen(FilePath, "r")) == NULL )
    return;

  while ( fgets(szLine, 128 , fh) )
   {
     CutTail(szLine);    
     if ( strlen(szLine) == 0 )
        continue;
     

     // Skip comment lines
     if (strnicmp(szLine,"rem",3) == 0)
        continue;

     // Take first part of command line before equal sign .
     if ( (pcToken = strtok(szLine, "=")) == NULL)   
        continue;

     strlwr(pcToken);

     // Check if it is device driver line.
     if ( ( strstr(pcToken,"device") == NULL ) &&
          ( strstr(pcToken,"install") == NULL ) )
        continue;

     // if size keyword is present - skip one token after = sign.
     if ( strstr(pcToken,"size") != NULL )
      strtok(NULL, szSeps);

     // Take out the first argument after equal sign - should be
     // calling path of device driver and split it by components.

     szCommand = strtok(NULL,szSeps);
     _splitpath(szCommand, szDrive, szDir, szFname, szExt);


     /* Don't know for sure but think that if extension of driver name
      * was not given it is .sys by default
      */
     if ( strlen(szExt) <= 0 )
       strcpy(szExt, ".sys"); 

     strcat(szFname,szExt);


     // Add file name to the list.
     AddNameToList(CallNames, &iNamesIndex, szFname);

   }  /* while eof */

  fclose(fh);


}


/*************************************************************
 *                                                           *
 * Function creates extension for filename if noone was set  *
 * in calling path. If no drive and directory was set also   *
 * search is performing through default system path,otherwise*
 * in directory set in path                                  *
 *                                                           *
 *************************************************************/


static  char szPath[_MAX_PATH]   = "";


void DetectExtension(char *szDrive, char *szDir, char *szFname, char *szExt)
{


 if ( strlen(szExt) != 0 )
    return ;

 /* If extension was not recognized - perform more complicated analysis */

 if (  EMPTY_STRING(szDrive) && EMPTY_STRING(szDir ) )
   {
     /* If no path given look through PATH variable in system
      *  environment and current path for current drive.
      */

      strcpy(szTemp, szFname);
      _searchenv(strcat(szTemp,".com"), "PATH", szPath);
      if ( szPath[0] )
         strcpy(szExt, ".com");
      else    
       {
         strcpy(szTemp, szFname);
         _searchenv(strcat(szTemp,".exe"), "PATH", szPath);
         if ( szPath[0] )
            strcpy(szExt, ".exe");
         else
            {
              strcpy(szTemp, szFname);
              _searchenv(strcat(szTemp,".bat"), "PATH", szPath);
              if ( szPath[0] )
                 strcpy(szExt, ".bat");      
            
            }
       }
   }
 else
   {
      // If path is present in command line - we will try to find 
      // this file name combined with different extensions at first
      // on this path . Order of ifs is important and it is the same
      // as DOS looks for executables if extension is not set.

      strcat(strcat(strcpy(szPath, szDrive), szDir), szFname);

      strcpy(szTemp,szPath);
      strcat(szTemp,".com");

      if (access( szTemp, 0 ) != -1 )

        strcpy(szExt, ".com");

      else    
        {
         strcpy(szTemp,szPath);
         strcat(szTemp,".exe");
         if (access(szTemp, 0 ) != -1 )
            strcpy(szExt, ".exe");
        
          else
           {
             strcpy(szTemp,szPath);
             strcat(szTemp,".bat");
             if (access(szTemp, 0 ) != -1 )
                strcpy(szExt, ".bat");      
           }
	}
           
   }

  
}

/************************************************************
 *                                                                             *
 * Function adds new name to the list if it is not already  *
 * there and increments index. Current indec always points  *
 * to the last element in the array                         *
 *                                                                                                                        *
 ************************************************************/

BOOL AddNameToList(FILELIST CallNames, int *piNamesIndex, FILESPEC szFname) 
{
  int  i = 0;
  BOOL bRetCode = TRUE;     
  int  nLimit = *piNamesIndex;

  bRetCode = TRUE;
  strupr(szFname);


  // Look for this name in the list - if found - break loop.
  for ( i=0; i < nLimit; i++)
    if ( stricmp(CallNames[i], szFname) == 0 ) 
       break;
    
  // If name was not found - add it to the first free space and increment 
  // current line number. bReturnCode consists of result of operation.

  if ( i >= iNamesIndex)
    {
     strncpy(CallNames[nLimit], szFname, MAX_FILE_SPEC);
     strcpy(CallNames[++nLimit],"");
     *piNamesIndex = nLimit;
    }
  else
    
     bRetCode = FALSE;
    
  return(bRetCode);

}


// Function returns TRUE if name already present in the list.

BOOL IsNameInList(FILELIST List, FILESPEC szName)
{
 int   i = 0;

 for(i=0; (strlen(List[i]) > 0) ; i++)
   if ( stricmp(List[i], szName) == 0 ) 
     return TRUE;

 return FALSE;
 
}

/* Function cuts tailing control character and hard spaces if present */

char* CutTail(char *line)
{
 static int l,i;


 l = strlen(line) - 1;
 for ( i=l ; i>=0 ;i-- )
    if (line[i] <= 0x20 )
        line[i] = '\0';
    else
        break; 
 return(line);
}

char     *DOSCommands[]={ "call", "dir", "ren", "delete", "erase",
                    "type", "echo", "@echo", "erase", "copy",
                    "set", "path", "if", "goto", "go", "for",
                    "pause", "shift", "ver", "verify","prompt",
                    "cd", "md", "rd", "break","loadhigh","lh",NULL};
                     

// Function returns TRUE if passed string is a name of DOS internal command.
BOOL IsInternalDOSCommand(char *szName)
{
 int    i;

 for ( i=0; DOSCommands[i] != NULL; i++)
   if ( stricmp( DOSCommands[i], szName) == 0 )
      return(TRUE);
 return FALSE;

}


BOOL strallascii(char * string)
{

  int l,i;

  l = strlen(string);
  for ( i=0 ; i < l; i++)
   if ( !isalnum(string[i] ) )
     return FALSE;

  return TRUE;

}


