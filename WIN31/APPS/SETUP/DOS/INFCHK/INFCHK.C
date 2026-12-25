/*
 * infchk.c              Setup.inf checking tool dude
 * Copyright (C) Microsoft, 1989
 * March 15, 1989
 *
 *  Modification History:
 *
 *  11/27/90  TG  Fixed problem with " not found.
 *                use case insensitive search in fnInList().
 *                keep track of clusters used for disk size maintainance.
 *  08/01/89  MC  Wrote it.
 *
 */

#include <sys\types.h>
#include <io.h>           /* For file I/O  */
#include <sys\stat.h>     /* For file I/O  */
#include <fcntl.h>        /* For file I/O  */
#include <dos.h>          /* For file I/O  */
#include <stdlib.h>
#include <conio.h>
#include <string.h>
#include <stdio.h>                /* for null def ect. */
#include "sulib.h"                /* standard header for all of setup */

/* Global variable declarations. */

BOOL bIsNetType;
BOOL bIsFloppy;

char  szHimemSwitch[1];

struct diskentry 
{
   char      DiskNum;
   char      Description[50];
   char      Label[10];
} InfDiskList[20];

char  *pszDiskList[500];   /* List of pointers to files on the disk. */

char  *pszInfList[500];    /* List of pointers to files .inf files says are
                             on the disk. */

char  InfListBuf[500*15];    /* Buffer to hold list of files. */
char  DiskListBuf[500*15];   /* Buffer to hold list of files. */

#define  DISKS_SECT    "disks"
#define  WINSYS_SECT   "windows.system"
#define  ESC           0x001B             /* Escape key */
#define  LASTCOMPCHAR  '_'

int nClusterSize=512;                   // default cluster size for 1.2Mb disk
int nMaxClusters=2371;                  // number of clusters on 1.2Mb disk
BOOL bFormatSpecified=FALSE;

/* Function Prototypes */

void  fnGrab_Arguments(char**, int);
void  fnGetDiskList(void);
int   fnMakeDiskList(char*);
void  fnMakeInfList(PINF,char);
void  fnStrGet(char*,PINF);
BOOL  fnInList(char*,unsigned);
void  fnCompareLists(char, int);
int   sign(int);
void  printline(void);
void  DoHelp(void);

/* Main(argc,argv)
 *
 * Main, get command line parameters. Ininitilize, check hardware, software
 *       environment. dispatch to setup work functions, start winsetup.
 *
 * ENTRY: command line args
 * EXIT:  none.
 *
 */
void main(argc, argv)
int  argc;
char *argv[];
{
   PINF      pinf;
   char      szDiskPath[MAXPATHLEN];
   unsigned  i = 0;
   int         key;
   int          nClustersOnImage;

   /* First, grab args, will setup global bool vars. */
   
   fnGrab_Arguments(argv,argc);

   /* First get a path to the .inf file. */
   
   if ( bIsNetType ) 
   {
      fprintf(stderr,"Enter directory for Setup Disk: ");
      gets(szDiskPath);
      strcat(szDiskPath,"\\setup.inf");
   }
   else 
   {
      fprintf(stderr,"Enter Drive in which you will insert the disks: ");
      gets(szDiskPath);
      if ( szDiskPath[1] != ':' )
         strcat(szDiskPath,":\\setup.inf");
      else
         strcat(szDiskPath,"\\setup.inf");
      fprintf(stderr,"\nInsert Disk 1 into disk drive %c: and press any key \n", szDiskPath[0] );
      getch();
   }

   /* Now, open up the .inf file. */

   if (! (pinf = infOpen(szDiskPath)) ) 
   {
      fprintf(stderr,"Error opening the setup.inf file !");
      exit(1);
   }
   
   szDiskPath[2] = '\0';  /* Null off setup.inf part of path. */
   
   fnGetDiskList();       /* Get list of disks to be checked. */

   printline();
   while ( InfDiskList[i].DiskNum ) 
   {
      if ( bIsNetType ) 
      {
         fprintf(stderr,"\nEnter Path to %s : ",InfDiskList[i].Description);
         gets(szDiskPath);
      }
      else 
      {
         fprintf(stderr,"\nInsert %s and press any key \n",InfDiskList[i].Description);
         fprintf(stderr,"Press ESC key to quit.\n");
         key = getch();
      }
      if ( key == ESC ) 
      {                     /* esc key to quit. remember to flush stdout */
         fflush(stdout);    /* because it may be redirected. */
         exit(1);
      }
      nClustersOnImage=fnMakeDiskList(szDiskPath); // Make list of files on the disk

      /* Make complete list of files that .inf file says should be on disk */
      
      fnMakeInfList(pinf,InfDiskList[i].DiskNum);

      /* Now make sure the lists match and report errors if they don't */
      
      fnCompareLists(InfDiskList[i].DiskNum, nClustersOnImage); 
                                        
      ++i;
   }
}

/* fnGrab_Arguments(args, arg_count)
 *
 * command line switches have been given, this module will parse these
 * switches and will set the appropiate global flags.
 *
 * ENTRY:
 * EXIT:
 *
 */
void fnGrab_Arguments(args, arg_count)
char*     args[];
int    arg_count;
{
   register int     i = 1;
   register char       *p;

   char      szStartPath[MAXPATHLEN];
   
   if ( arg_count <= 1 )
      DoHelp();
   
  /* 
   * Switches accepted: 
   *
   *       -n  --> Network type disk image check. Will prompt for
   *               paths to each disk image.
   * 
   *       -f  --> Floppy disk type check. Will prompt for each
   *               disk as it is needed.
   */
   
   /* check for switches on the command line */

   while ( i < arg_count ) 
   {
      p = args[i];
      if (*p == '/' || *p == '-') 
      {
            ++p;                       /* check char after switchar */
            switch (*p) 
            {
                case 'n':
                case 'N':
                   bIsNetType = TRUE;
                   break;
                case 'f':
                case 'F':
                   bIsFloppy = TRUE;
                   break;
                case 'l':
                case 'L':
                   {
                       char *t;
                       t=p;
                       t++;
                       if ((*t != ':') || (bFormatSpecified))
                       {
                           fprintf(stderr,"Bad Switch: %s",p);   /* else an error */
                           exit(3);
                           break;
                       }
                       else
                           t++;
                       
                       switch(*t)
                       {
                           case '1':               // 1.2Mb disk option
                              nClusterSize=512;
                              nMaxClusters=2371;
                              break;
                           case '3':               // 360Kb disk option
                              nClusterSize=1024;
                              nMaxClusters=354;
                              break;
                           case '7':               // 720Kb disk option
                              nClusterSize=1024;
                              nMaxClusters=713;
                              break;
                           default:
                              fprintf(stderr,"Bad Switch: %s",p);   /* else an error */
                              exit(3);
                              break;
                       }
                   }
                   bFormatSpecified=TRUE;
                   break;
                case '?':
                   DoHelp();
                   break;
                default:
                   fprintf(stderr,"Bad Switch: %s",p);   /* else an error */
                   exit(3);
                   break;
            }
      }
      else
      {
         fprintf(stderr,"Bad Switch: %s",p);          /* else an error */
         exit(3);
      }
   ++i;
   }
}

/* void fnGetDiskList(void);
 *
 * Function returns a list of pointers to char strings for each of the
 * disks listed in setup.inf. The list will be terminated with a NULL
 * pointer.
 *
 * ENTRY: InfDiskList  - An array of char pointers containing enough elements
 *                       to hold pointers to description strings for each
 *                       disk in the set.
 *
 * EXIT: None.
 *
 * GLOBALS: None.
 *
 */
void fnGetDiskList(void)
{
   unsigned    i = 0;
   char       buf[3];
   PINF         pinf;
   
   pinf = infFindSection(NULL,DISKS_SECT); /* Read .inf section */

   while ( pinf ) 
   {
      infParseField(pinf,0,buf);                        /* Get disk Number  */
      InfDiskList[i].DiskNum = buf[0];
      infParseField(pinf,2,InfDiskList[i].Description); /* Get disk Desc    */
      infParseField(pinf,3,InfDiskList[i].Label);       /* Get disk Label   */
      pinf = infNextLine(pinf);             /* Advance pointer to next disk */
      ++i;
   }
   InfDiskList[i].DiskNum = '\0';
}

/* void fnMakeDiskList(char *szPath);
 *
 * Function makes a complete list of files on the disk whose path is given
 * in the function argument.
 *
 * ENTRY: szPath - path pointing to location where we will create the
 *                 list of files from.
 *
 * EXIT: None
 *
 * GLOBALS: Uses the pszDiskList array of char pointers. This is a global
 *          array that will be filled with pointers to the file names on
 *          the disk.
 *
 */
int fnMakeDiskList(szPath)
char   *szPath;
{
   unsigned             i = 0;
   FCB                  MyFCB;    /* Need a FCB for findfirst / findnext */
   PFCB     FileInfo = &MyFCB;    /* initilize a pointer to an FCB */
   char              *BufOfst;    /* offset pointer into file list buf */
   int          nClusters = 0;    // number of clusters on image (no subdirs)

   BufOfst = DiskListBuf;         /* initilize the offset pointer */

   if (! strstr(szPath,"*.*"))  /* if not already qualified with filespec */
      strcat(szPath,"\\*.*");   /* Do it, make list for ALL files ! */
   
   /* Find the first file */

   if ( DosFindFirst(FileInfo,(LPSTR)szPath,ATTR_FILES) ) // if file found...
   {
      pszDiskList[i] = BufOfst;                // allocate a string buffer.
      strcpy(pszDiskList[i],FileInfo->szName); // save qualified filename.
      BufOfst += 14;                           // Increment the offset ptr.
      ++i;
      
      nClusters += (FileInfo->Length / nClusterSize) +
                   sign((int)(FileInfo->Length % nClusterSize));

      /* Now, find all the rest of the matching files. */
   
      while ( DosFindNext(FileInfo) )             // find next matching file.
      {
         pszDiskList[i] = BufOfst;                // allocate a string buffer.
         strcpy(pszDiskList[i],FileInfo->szName); // save qualified filename.
         BufOfst += 14;                           // Increment the offset ptr.
         ++i;
         nClusters += (FileInfo->Length / nClusterSize) +
                       sign((int)(FileInfo->Length % nClusterSize));
      }
   }
   pszDiskList[i] = NULL;  // Terminate the list !
   return(nClusters);
}

//***************************************************************************

/* void fnMakeInfList(PINF pinf, char cDiskNum)
 *
 * Function will make a complete list of files that the .inf file says
 * should be on the disk.
 *
 * ENTRY: pinf - Near pointer to head if .inf buffer. 
 *
 * EXIT: None
 *
 * GLOBALS: Fills the global pszInfList[] array of pointers.
 *
 */
void fnMakeInfList(pinf,cDiskNum)
PINF   pinf;
char   cDiskNum;
{
   unsigned     i = 0;
   char        szNameBuf[17];
   char        *BufOfst;          /* offset pointer into file list buf */

   BufOfst = InfListBuf;          /* initilize the offset pointer */

   while ( *pinf != CNT_Z ) 
   {
   
      while ( *pinf != ':' && *(pinf+1) != CNT_Z )
         ++pinf;

      /* Ok good, we have found something interesting */

      if ((*pinf == ':') && (*(pinf+1) != '"')) 
      {
         if ( *(pinf-1) == cDiskNum )   /* Here we've found a file entry ! */
         {
            ++pinf;                     /* increment pointer to filename */
            fnStrGet(szNameBuf,pinf);   /* grab the file name. */
            
            if (! fnInList(szNameBuf,i) ) 
            {
               pszInfList[i] = BufOfst;          /* Point into the buffer */
               strcpy(pszInfList[i],szNameBuf);
               ++i;
               BufOfst += 14;                    /* Increment offset ptr. */
            }
         }
      }
      ++pinf;
   }
   pszInfList[i] = NULL;  /* Terminate List */
}

//***************************************************************************

/* void fnCompareLists(char DiskNum, int nClusters)
 *
 * Function will compare two lists of filenames and report any differences
 * between the two lists.
 *
 * ENTRY: DiskNum - This is the disk number of the setup disk were checking.
 *
 * EXIT: None
 *
 * GLOBALS: This function utilizes the global files lists: pszDiskList and
 *          pszInfList. These lists have been filled by the MakeInfList and
 *          MakeDiskList functions. These are the lists that must match.
 *
 */
void fnCompareLists(cDiskNum, nClusters)
char    cDiskNum;
int     nClusters;
{
   unsigned   o = 0;
   unsigned   i = 0;
   char szTemp[13];

   while ( pszInfList[o] ) 
   {
      while ( pszDiskList[i] ) 
      {
         if (strcmpi(pszInfList[o],pszDiskList[i]))
         {
             char *pch;
             strcpy (szTemp, pszInfList[o]);
             pch=strstr(szTemp, (const char *)".");
             if (!pch)
                 strcat(szTemp, "._");
             else
             {
                 ++pch;
                 if (strlen(pch) < 3)
                     strcat(szTemp, "_");
                 else
                     szTemp[strlen(szTemp) - 1] = LASTCOMPCHAR;
             }
             if (strcmpi(szTemp,pszDiskList[i]))
                 ++i;
             else
                 goto RemoveList;       // don't you just hate goto statements
         }
         else 
         {
RemoveList:
             pszInfList[o][0] = '\0';
             pszDiskList[i][0] = '\0';
             break;
         }
      }
      ++o;
      i = 0;
   }
   printf("\nStatistics for Disk %c:\n", cDiskNum);
   if (bFormatSpecified)
      if (nClusters <= nMaxClusters)
      {
           printf("\nThe image will fit on the target format.");
           printf("\nThere are %i free clusters on Disk %c.\n", 
                  nMaxClusters - nClusters, cDiskNum);
      }
      else
      {
           printf("\nThe image will not fit on the target format.");
           printf("\nThere are %i excess clusters in image Disk %c.\n", 
                  nClusters - nMaxClusters, cDiskNum);
      }
   printf("\nFiles Not Found On Disk %c \n",cDiskNum);
   printf("----------------------------\n");

   i = 0;
   while ( pszInfList[i] ) 
   {
      if ( pszInfList[i][0] )
         printf("   %s \n",pszInfList[i]);
      ++i;
   }

   printf("\nExtra Files Found On Disk %c \n",cDiskNum);
   printf("----------------------------\n");

   i = 0;
   while ( pszDiskList[i] ) 
   {
      if ( pszDiskList[i][0] )   
         printf("   %s \n",pszDiskList[i]);   
      ++i;   
   }
   printline();
}

//***************************************************************************

/* void fnStrGet(char *szNameBuf,char *pinf);
 *
 * This function will retrieve a string terminated by NULL or a comma from
 * the setup.inf file.
 *
 * ENTRY: szNameBuf - Buffer that will be filled with the filename.
 *
 *        pinf      - Pointer into the setup.inf buffer.
 *
 * EXIT: None
 *
 * GLOBALS: None
 *
 */
void fnStrGet(szNameBuf,pinf)
char     *szNameBuf;
PINF     pinf;
{
   while (*pinf && (*pinf != ',') && (*pinf != 0x20))
      *szNameBuf++ = *pinf++;
   *szNameBuf = '\0';
}

//***************************************************************************

/* BOOL fnInList(char *szNameBuf,unsigned i);
 *
 * Function determines if a given filename already exist in the list of
 * filenames.
 *
 * ENTRY: szNameBuf - pointer to filename for which we will check for a
 *                    previous entry.
 *
 *        i         - Current number of filenames presently in the list.
 *
 * EXIT: BOOL - Returns TRUE if filename already exists in the list or
 *              FALSE in the filename does not exist in the list.
 *
 * GLOBALS: None.
 *
 */
BOOL fnInList(szNameBuf,i)
char     *szNameBuf;
unsigned          i;
{

   unsigned   c = 0;
   
   while ( c < i ) 
   {
      if (! strcmpi(szNameBuf,pszInfList[c]) )
         return TRUE;
      ++c;
   }
   return FALSE;
}

#ifdef DEBUG

//***************************************************************************

/* FAR _Assert(char*,int);
 *
 * Called as a result of an assertion failure. Will print out an error
 * dialog containing the file and line number of where the assertion failure
 * occured.
 *
 * ENTRY: Only from an assertion failure.
 * EXIT : Fatal Error (exit to dos).
 *
 */
FAR _Assert(char *szFile, int line)
{
   char  PrintableBuff[80];

   sprintf(PrintableBuff,"%s : %d",szFile,line);
   fprintf(stderr,"Assert Failure: %s",PrintableBuff);
   return 0;
}

#endif

//***************************************************************************

int sign(int nNumber)
{
    if (nNumber > 0)
        return 1;
    if (nNumber < 0)
        return -1;
    return 0;
}

//***************************************************************************

void printline(void)
{
    printf("\n-------------------------------------------------------------------------------\n");
}

//***************************************************************************

void DoHelp(void)
{
    printf("\nUSAGE:  INFCHK [-?] [-f x:] [-n] [-l:{1|3|7}]");
    printf("\nWHERE:      -? -- display this help screen.");
    printf("\n            -f -- prompt for floppy disks in drive x:.");
    printf("\n            -n -- prompt for network paths for images.");
    printf("\n            -l -- select target format:");
    printf("\n                  :1 -- 1.2Mb floppy drive (default).");
    printf("\n                  :3 -- 360Kb floppy drive.");
    printf("\n                  :7 -- 720Kb floppy drive.\n");
    exit(0);
}
