/*
 * install.c               install utility for new VPICD.386
 * MC
 * Copyright (C) Microsoft, 1990
 * May 8, 1990
 *
 *  Modification History:
 *
 *  5/8/90  MC  Wrote it.
 *
 */

#include <sys\types.h>
#include <fcntl.h>
#include <string.h>
#include <stdio.h>                /* for null def ect. */
#include <io.h>
#include <process.h>
#include <stdlib.h>
#include <dos.h>
#include <direct.h>

#define ISEOL(c)    ((c) == '\n' || (c) == '\r' || (c) == '\0')
#define TRUE        1
#define FALSE       0
#define OLD_DEVICE  "*vpicd"       /* Name of device to be replaced */
#define NEW_DEVICE  "vpicda.386"   /* Name of new device and file */
#define MAJOR_VER   0x0003         /* Expected major version number  */
#define MINOR_VER   0x0000         /* Expected minor version number  */
#define SYSTEM_SRC  "system.src"   /* Name of system.ini on net install */
#define WINVER_EXE  "winver."      /* Name of winver.exe on net install */

/* Macros for file I/O operations. */

int         _ret;
unsigned    _error;

#define FOPEN(sz)          ((_ret=-1),(_error=_dos_open(sz,O_RDONLY,&_ret)),_ret)
#define FCLOSE(fh)         ((_error=_dos_close(fh)))
#define FREAD(fh,buf,len)  ((_error=_dos_read(fh,buf,len,&_ret)),_ret)
#define FSEEK(fh,off,i)    lseek(fh,(long)(off),i)
#define SEEK_SET           0

/* Global Variables */

char  *gszINIFILE = "SYSTEM.INI";  /* Name of file to edit. */
char  *gszVERFILE = "winver.exe";  /* Name of windows version check file. */
typedef int    BOOL;
BOOL  bIsNetUPD    = FALSE;         /* becomes true for /n option */

/* Function prototypes */

void fnGrab_Arguments(char *szStartPath ,char* args[] ,int arg_count);
BOOL fnMystrstr(char *szSrcStr, char *szSearchStr);
void fnTruncFileName(char *szFile);
BOOL fnCheckWinVer(char *szLook);

/* Main(argc,argv)
 *
 * Main
 *
 * ENTRY: command line args
 * EXIT:  none.
 *
 */
void main(argc, argv)
int  argc;
char *argv[];
{
   char      szInstallPath[128],szTempPath[128],szScratch[256];
   char      szStartPath[128],szDestPath[128];
   FILE      *Ini_Stream,*Temp_Stream;
   BOOL      bFound = FALSE;
   int       fh;

   /*  First, grab args, print instructions, will setup global bool vars.
    *  And return path to where install was started from.
    */

   fnGrab_Arguments(szStartPath,argv,argc);
   strcat(szStartPath,"\\"NEW_DEVICE);

   system("cls");  /* Clear screen */

   printf("\nThis utility will install a new file for use by Windows\n");
   printf("in standard mode. The file, named DOSX.EXE, allows a Novell\n");
   printf("network card configured for IRQ 2 to operate with\n");
   printf("Windows in 386 enhanced mode.\n\n");
   if(! bIsNetUPD )
        {
        printf("The file will be copied to your Windows directory, and\n");
        printf("your SYSTEM.INI file will be modified to tell Windows\n");
        printf("about the new file.\n\n");
        }
   else
        {
        printf( "You have selected the Network option. The file will be\n");
        printf( "copied to your shared Windows directory and your SYSTEM.SRC\n");
        printf( "file will be modified so that individual copies of Windows\n");
        printf( "set up from this directory will receive SYSTEM.INI files\n");
        printf( "that load this new file.\n\n");
        }
   printf("Press the ENTER key to install the file.\n");
   printf("Press Ctrl+C to exit.\n");

   /* Wait for the ENTER key. */

   gets(szScratch);
   
   /*  Second, get a path to the winver.exe file. First we'll look for
    *  winver.exe on the path. If we don't find it use default "c:\windows"
    *  Regaurdless of weather we find it or not, we'll allow person to edit.
    */

   _searchenv(gszVERFILE,"PATH",szInstallPath);
   if (! *szInstallPath )
      strcpy(szInstallPath,"C:\\WINDOWS");
   else
      fnTruncFileName(szInstallPath);

   printf("Enter a complete path to your Windows 3.0 directory or accept the\n");
   printf("path shown below by pressing the ENTER key.\n\n");
   printf("[%s] \n",szInstallPath);

   gets(szScratch);
   if ( *szScratch ) {
      int i;

      i = strlen(szScratch)-1;
      if (szScratch[i] == '\\') szScratch[i] = 0;
      strcpy(szInstallPath,szScratch);
   }

   strcpy(szTempPath,szInstallPath);
   strcpy(szDestPath,szInstallPath);
   strcat(szInstallPath,"\\");
   strcat(szInstallPath,gszINIFILE);

   /* Ok, let's make sure we are looking at a Windows 3.0 installation */

   if (! fnCheckWinVer(szTempPath) ) {
      fprintf(stderr,"\nWindows 3.00 installation not found.\n");
      exit(1);
   }

   /* Now, open up the system.ini file for reading only. */

   if (! (Ini_Stream = fopen(szInstallPath,"r")) ) {
      fprintf(stderr,"Cannot open the %s file\n",gszINIFILE);
      exit(1);
   }

   /* Open a temporary file for reading and writing. */
   
   strcat(szTempPath,"\\32759721.245");
   if (! (Temp_Stream = fopen(szTempPath,"w+")) ) {
      fprintf(stderr,"\nCannot open temporary file\n");
      exit(1);
   }

   /* Now that we have opened system.ini we need to look for the line:
    *
    * device=*vpicd
    *
    * We will replace this line with:
    *
    * device=vpicd.386
    *
    */

   while (TRUE) {
      if (! fgets(szScratch,255,Ini_Stream) ) {
         if (feof(Ini_Stream))
            break;
         else {
            fprintf(stderr,"\nCannot read %s file\n",gszINIFILE);
            goto clean;
         }
      }
      if (! fnMystrstr(szScratch,OLD_DEVICE) ) {
         if ( fputs(szScratch,Temp_Stream) ) {
            fprintf(stderr,"\nCannot write to temporary file\n");
            goto clean;
         }
      }
      else if (! bFound ) {
         if ( fputs("device="NEW_DEVICE"\n",Temp_Stream) ) {
            fprintf(stderr,"\nCannot write to temporary file\n");
            goto clean;
         }
         bFound = TRUE;
      }
   }

   /* Close both system.ini and the temp file. */

   fclose(Temp_Stream);
   fclose(Ini_Stream);

   /*  Now, we need to make sure we can copy the new VPIC device to the
    *  system directory.
    */

   /* before we attempt the copy let's make sure the file exists. */

   if ( fh = open(szStartPath,O_RDONLY) == -1 ) {
      fprintf(stderr,"\nCannot find the VPICDA.386 file;\nmake sure it is in the same directory as INSTALL.EXE.\n");
      goto clean;
   }
   else
      close(fh);

   /* Lets also make sure the destination directory exists. */

   /*  If /n switch was not given we attempt to copy to the system subdirectory.
    *  If there isn't one or the /n switch was given we copy to the directory
    *  given.
    */

   if (!bIsNetUPD) {
      strcpy(szScratch, szDestPath);
      strcat(szScratch,"\\system");
      if ( !chdir(szScratch) )
	strcpy(szDestPath, szScratch);
   }

   /* Now go ahead and create a command line and to the copy. */

   strcpy(szScratch,"copy ");
   strcat(szScratch,szStartPath);
   strcat(szScratch," ");
   strcat(szScratch,szDestPath);

   if ( system(szScratch) ) {
      fprintf(stderr,"\nCannot copy file\n");
      goto clean;
   }

   /*  Lastly, we need to delete the old system.ini and rename the temporary
    *  file to system.ini.
    */

   if ( unlink(szInstallPath) ) {
      fprintf(stderr,"\nCannot delete original %s file\n",gszINIFILE);
      goto clean;
   }
   if ( rename(szTempPath,szInstallPath) ) {
      fprintf(stderr,"\nCannot rename temporary file to %s\n",gszINIFILE);
      goto clean2;
   }
   printf("\nInstallation complete\n");   /* All done !! */
   exit(0);

clean:
   unlink(szTempPath);
clean2:
   fclose(Temp_Stream);  /* close files and remove temp file. */
   fclose(Ini_Stream);
   exit(1);

}

/* void fnGrab_Arguments(szStartPath ,args, arg_count)
 *
 * command line switches have been given, this module will parse these
 * switches and will set the appropiate global flags.
 *
 * ENTRY:
 * EXIT:
 *
 */
void fnGrab_Arguments(szStartPath, args, arg_count)
char   *szStartPath;
char   *args[];
int    arg_count;
{

   register int     i = 1;
   register char       *p;

   strcpy(szStartPath,args[0]);
   fnTruncFileName(szStartPath);

   /* check for switches on the command line */

   while ( i < arg_count ) {
      p = args[i];
      if (*p == '/' || *p == '-') {
         ++p;                             /* check char after switchar */
         switch (*p) {
            case 'N':
            case 'n':
               bIsNetUPD = TRUE;
               strcpy(gszINIFILE,SYSTEM_SRC);
               strcpy(gszVERFILE,WINVER_EXE);
            break;
         default:
            printf("Bad Switch: %c",*p);   /* else an error */
            exit(1);
            break;
         }
      }
   ++i;
   }
}

/* BOOL fnMystrstr(char *szSrcStr, char *szSearchStr);
 *
 * Function will return BOOL value as to weather the Search string exists
 * any where within the source string. The difference between this func
 * the C run time func is that this one is simpler and is also not case
 * sensitive.
 *
 * ENTRY: szSrcStr    - Char buffer to be searched.
 *
 *        szSearchStr - String that will be searched for.
 *
 * EXIT:  BOOL value as to weather or not string was found.
 *
 *
 * WARNING: Source and search strings MUST be null terminated.
 *          
 *
 */
BOOL fnMystrstr(szSrcStr, szSearchStr)
char       *szSrcStr;
char       *szSearchStr;
{
   unsigned      len;             // Get length of search string.

   len = strlen(szSearchStr);

   while ( !ISEOL(*szSrcStr) ) {
      if ( ! strnicmp(szSrcStr,szSearchStr,len))
         return TRUE;
      ++szSrcStr;
   }
   return FALSE;

}

/* void fnTruncFileName(char*);
 *
 * ENTRY: Pointer to string containing fully qualified file name.
 * EXIT:  Truncates the file name portion of the fully qualified filename.
 *
 * WARNING: Danger ! assumes NULL terminated string. Also assumes it can
 *          Write a NULL char into the buffer pointed to by the func arg.
 *
 */
void fnTruncFileName(szFile)
char    *szFile;
{

   char   *BeginChar = szFile;

   szFile = (strlen(szFile) + szFile);  /* Seek end of string. */

   /* Ok, seek back till we hit a path char or the begining of the string */

   while ((*szFile != '\\') && (*szFile != '/') && (szFile != BeginChar) && (*szFile != ':'))
      --szFile;

   if (*szFile == ':')
      *(szFile+1) = '\0';
   else
      *szFile = '\0';

}

/* BOOL fnCheckWinVer(char *);
 *
 * Function will look for winver.exe at the location given as function arg.
 * If winver.exe is found it's version will be subject to a strict version
 * check aginst MAJOR_VER and MINOR_VER. 
 *
 *
 * ENTRY:    Path where winver may be found.
 * EXIT:     Booleen as to match or mismatch aginst version check.
 * CALLS:    None
 * WARNING:
 * EFFECTS:  No global data effected.
 *
 */
BOOL fnCheckWinVer(szLook)
char   *szLook;
{
   char  cReadbuf[2];         // Space for version string from winver.exe
   char  szStrBuf[255];
   int   hWinver;
   BOOL  Result = FALSE;

   strcpy(szStrBuf,szLook);
   strcat(szStrBuf,"\\");
   strcat(szStrBuf,gszVERFILE);            /* stick on name of winver.exe */
   if ((hWinver = FOPEN(szStrBuf)) == -1)
      return FALSE;                        /* winver.exe does not exist. */
   else {                

      /* The 512 + 3 gets me past the exeheader and the long jump so that  */
      /* I can get to the binary winver bytes. These bytes are gaurneteed  */
      /* to be at the location specified above, (past DOS exehdr and JMP). */

      /* DW   XXXX  Windows version     LOBYTE = major version  */
      /*                                HIBYTE = minor version  */

      if ( FSEEK(hWinver,(512+3),SEEK_SET) == (512+3) ) {
         if ( FREAD(hWinver,cReadbuf,2) == 2 ) {
            if (((int)cReadbuf[0] == MAJOR_VER) && ((int)cReadbuf[1] == MINOR_VER)) 
               Result = TRUE;
         }
      }
   }
   FCLOSE(hWinver);
   return Result;
}
