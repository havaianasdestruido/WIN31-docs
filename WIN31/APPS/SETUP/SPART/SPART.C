/*
 *  Swapfile (formerly SPART) -- Scan fixed disks and make a swap partition
 *
 *
 * MODIFICATION HISTORY
 *
 * .01   12/8/86 ARR  Initial cut
 * .02   8/2/89   CHRISG   Made a windows app (note, I have
 *       touched as little as possible the code that
 *       does FAT munging.  stay away unless you are AARONR)
 *
 * this thing is big, thick and non moveable.
 *
 * NOTE: all dialogs are system modal. this is to avoid having
 *    any other app gain control and possibly do any file munging
 *    while we are holding a copy of the FAT in memory.
 *
 * WARNING: this app directly reads and writes your FAT!!!  use
 *    with caution.
 *
 * usage:
 * spart [-t]
 *    -t terse mode.  no questions are asked.  by default
 *       this always builds a new partition (deletes old,
 *       corrupt, if necessary).  gives the user a fixed
 *       value to accept or reject.
 *
 * suggestions for future versions:
 *
 * get rid of all clib stuff, including file io crap (use windows
 * io calls)
 *
 * put all text in resource strings (get rid of spmes.asm)
 *
 * clean up error checking and exit routes.
 *
 * re-enable the OEM spart stuff.  currently this is disabled.
 *
 * note, we don't support zenith dos 3.30 that implements bigfoot
 * (> 32M partitions)
 *
 *
 */

#define NOMINMAX

#include "winenv.h"

#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <string.h>
#include <sys\types.h>
#include <sys\stat.h>

#include "spartrc.h"
#include "spart.h"

extern BYTE _osminor;
extern BYTE _osmajor;

extern BOOL RegisterArrowClass(HANDLE hInst);

extern unsigned get_ext(void);

typedef unsigned long ULONG;

#define START_IND 2  // 2 == C:


/*
 * Messages in spmes.asm
 */

extern char ALRDYPART[], BADPFILE[], FATALMES[], NOPFILE[];
extern char DOSPART[], PROMPTDIR[], BADDOSVER[];
extern char INSUFFDISKF[], INSUFGOODDISKF[];
extern char FRAGDISK[], PARTINFO[], PARTPROMPT[], NEWSIZE[];
extern char NEWSIZETOOSMALL[], NEWSIZETOOBIG[];
extern char WRONGDIR[], RUNUNDWIN386[];
extern char INTRO[], INTROHELP[], INTROADVANCED[], HELP[], HELPADVANCED[];
extern char TOOMANYTASKS[], SPARTMSG[], RUNON286[];
extern char NO_EXT_MEMORY[], SIZEMSG[], BYTESMSG[], WINDOWSSETUP[], SWAPFILECOULDNOT[];
extern char ONDRIVE[], BOGUSDRIVER[], BADSECTSIZE[];


BOOL EXPORT HelpDlg(HWND hDlg, unsigned msg, WORD wParam, LONG lParam);
BOOL EXPORT CreateDeleteDlg(HWND hDlg, unsigned msg, WORD wParam, LONG lParam);

BOOL CheckNumTasks(void);

/*
 * Global Data
 */


BOOL bTerse = FALSE;    // give full messages

extern char szDeleteMsg[];
extern char szSpart[];
char szSystemIni[] = "system.ini";
HANDLE hInst;
ULONG FreeBlockSz;
ULONG MaxPartBytes;

char chDrive;
ULONG MaxPart;    // sizes in K bytes
ULONG MinPart;
ULONG FreeDisk;
ULONG MaxNeeded;
ULONG PartSize;
ULONG MaxUseful;  // largest useable value


BOOL bIsNextDrive = FALSE;

PSTR pText;

char PartDOSFileEnt[] = DOSPARTDIRNM;  // "386SPARTPAR"

// for the case where the partition is in the dos file system this
// file is the swapping file.  it is a large contigious file used
// by the 386 swapper.

char PartDOSFile[] = DOSPARTFILENM; // "X:\\386SPART.PAR"

// partition specification (pointer) file.  this either contains the
// name of the DOS partition file or pointers to the disk partition
// that is being used/created;

char PartSpecFileName[] = SPARTNAME;   // "\\spart.par"
char PartSpecFile[130];                // full path for SPART.PAR

PFileForm PartSpecFileCont;
FILE *pfile = 0;

ULONG MaxBytesExtMem = 0L;

char buf[1024];      // large global buffer for wsprintf() stuff


void PRIVATE ExitSpart(void)
{
    exit(0);
}


void clean_house(void)
{
   // Get rid of swapfile.
   if (pfile)
   {
      if ((fread(&PartSpecFileCont,sizeof(PartSpecFileCont),1,pfile) == 1) &&
       (PartSpecFileCont.PFileName[0] != '\0'))
      {
         chmod(PartSpecFileCont.PFileName,S_IWRITE);
         unlink(PartSpecFileCont.PFileName);
      }

      fclose(pfile);
   }

   // Get rid of the specification file.
   chmod(PartSpecFile,S_IWRITE);
   unlink(PartSpecFile);
}


long FileSize(char file[])
{
   int fh;
   long len;

   fh = _lopen(file, READ);

   if (fh == -1)
      return(0L);

   len = _llseek(fh, 0L, SEEK_END);

   _lclose(fh);

   return(len);
}


/*
 *  Fatal - Print Fatal exit
 *
 * ENTRY: Pointer to message to print as error (arg to %s printf spec)
 *
 * NOTES:
 *     Deletes partition files
 *
 */

void PRIVATE fatal(char *msgpt)
{
    if (!bTerse)
       MessageBox(NULL, msgpt, szSpart, MB_OK | MB_ICONEXCLAMATION);

    clean_house();

    ExitSpart();
}


int PRIVATE QueryRadioButton(HWND hDlg, int idLow, int idHigh)
{
    int id;

    for (id = idLow; id <= idHigh; id++)
    {
        if (IsDlgButtonChecked(hDlg,id))
            return(id);
    }

    return(-1);
}


int FAR Dialog(HWND hwnd, LPSTR szDlgName, FARPROC fpfn)
{
    int iRes;

    fpfn = MakeProcInstance(fpfn, hInst);
    iRes = DialogBox(hInst, szDlgName, hwnd, fpfn);
    FreeProcInstance(fpfn);

    return(iRes);
}


char cDrive;
long lLen;

int PRIVATE AlreadyExists(char drive, long len)
{
    cDrive = drive;
    lLen = len;

    return(Dialog(NULL, "DLG_ALREAYEXISTS", CreateDeleteDlg));
}


void PRIVATE InitDlg(HWND hDlg)
{
   RECT rc;

   SetWindowText(hDlg, szSpart);

   /*
   *   Center the dialog.
   */
   GetWindowRect(hDlg, &rc);
   SetWindowPos(hDlg, NULL,
         (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2,
         (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 3,
         0, 0, SWP_NOSIZE);
}


BOOL EXPORT HelpDlg(HWND hDlg, unsigned msg, WORD wParam, LONG lParam)
{
   switch (msg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case IDCANCEL:
            case IDOK:
               EndDialog(hDlg, wParam);
               break;
         }

         return(TRUE);

      case WM_INITDIALOG:
         InitDlg(hDlg);

         // ListLoadText(GetDlgItem(hDlg, ID_LIST), pText);

         SetDlgItemText(hDlg, ID_LIST, pText);

         return(TRUE);
   }

   return(FALSE);
}


/*
 *  CreateDeleteDlg - Get Create Delete Quit response to question
 *
 * ENTRY:
 *
 * NOTES:
 *
 * RETURNS:
 *
 */

BOOL EXPORT CreateDeleteDlg(HWND hDlg, unsigned msg, WORD wParam, LONG lParam)
{
   int res;
   char buf[100];

   switch (msg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_CREATE:
            case ID_DELETE:
               CheckRadioButton(hDlg, ID_CREATE, ID_DELETE, wParam);
               break;

            case IDOK:
               EndDialog(hDlg, QueryRadioButton(hDlg, ID_CREATE, ID_DELETE));
               break;

            case IDCANCEL:
               EndDialog(hDlg, IDCANCEL);
               break;
         }

         return(TRUE);

      case WM_INITDIALOG:
         InitDlg(hDlg);

         wsprintf(buf, SIZEMSG, lLen / 1024, cDrive);
         SetDlgItemText(hDlg, ID_TEXT, buf);

         CheckRadioButton(hDlg, ID_CREATE, ID_DELETE, ID_CREATE);
         return(TRUE);
   }

   return(FALSE);
}


void PRIVATE SetDlgItemDrive(HWND hDlg, int id, char ch)
{
   wsprintf(buf, ONDRIVE, ch);
   SetDlgItemText(hDlg, id, buf);
}


void PRIVATE SetDlgItemKBytes(HWND hDlg, int id, ULONG l)
{
   wsprintf(buf, BYTESMSG, l);
   SetDlgItemText(hDlg, id, buf);
}


void PRIVATE SetDlgItemLong(HWND hDlg, int id, ULONG l)
{
   wsprintf(buf, "%lu", l);
   SetDlgItemText(hDlg, id, buf);
}


BOOL FAR PASCAL PartDataDlg(HWND hDlg, unsigned msg, WORD wParam, DWORD lParam)
{
   int res;
   ULONG val;
   char buf[20];
   BOOL bTrans;

   switch (msg)
   {
      case WM_VSCROLL:
         GetDlgItemText(hDlg, ID_SWAPSIZE, buf, sizeof(buf));

         val = atol(buf);

         if (val)
         {
            switch (wParam)
            {
               case SB_PAGEUP:
                  val += 90;

               case SB_LINEUP:
                  val += 10;
                  break;

               case SB_PAGEDOWN:
                  val -= 90;

               case SB_LINEDOWN:
                  val -= 10;
                  break;
            }

            // do range checking here

            if (val < MinPart)
               val = MinPart;
            else if (val > MaxUseful)
               val = MaxUseful;

            SetDlgItemLong(hDlg, ID_SWAPSIZE, val);
         }

         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case IDOK:
               val = GetDlgItemInt(hDlg, ID_SWAPSIZE, &bTrans, FALSE);

               if (bTrans)
               {
                  // adjust for any bogus user input

                  if (val < MinPart)
                     val = MinPart;
                  else if (val > MaxUseful)
                     val = MaxUseful;

                  MaxPartBytes = val * 1024L;
               }

               // fall through

            case IDCANCEL:
            case ID_NEXT:
               EndDialog(hDlg,wParam);
               break;

            case ID_HELP:
               pText = HELP;
               Dialog(hDlg, MAKEINTRESOURCE(DLG_HELPBIG), HelpDlg);
               break;
         }

         break;

      case WM_INITDIALOG:
         InitDlg(hDlg);

#if 0
         MaxUseful = min(MaxPart, MaxNeeded);
#else
         MaxUseful = MaxPart;
#endif

         SetDlgItemDrive(hDlg, ID_DRIVE, chDrive);
         SetDlgItemKBytes(hDlg, ID_MAXSIZE, MaxUseful);
         SetDlgItemKBytes(hDlg, ID_FREEDISK, FreeDisk);
         SetDlgItemLong(hDlg, ID_SWAPSIZE, PartSize);

         EnableWindow(GetDlgItem(hDlg, ID_NEXT), bIsNextDrive);

         break;

      default:
         return(FALSE);
   }

   return(TRUE);
}


BOOL FAR PASCAL TersePartDataDlg(HWND hDlg, unsigned msg, WORD wParam, DWORD lParam)
{
   int res;
   unsigned int val;
   BOOL bTrans;

   switch (msg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case IDOK:
               MaxPartBytes = PartSize * 1024L;

            case IDCANCEL:
               EndDialog(hDlg,wParam);
               break;
         }

         break;

      case WM_INITDIALOG:
         InitDlg(hDlg);

         SetDlgItemDrive(hDlg, ID_DRIVE, chDrive);
         SetDlgItemInt(hDlg, ID_SWAPSIZE, (WORD)PartSize, FALSE);

         break;

      default:
         return(FALSE);
   }

   return(TRUE);
}


int PRIVATE ShowPartData(char drive, ULONG maxpart, ULONG minpart,
                         ULONG freedisk, ULONG maxneeded, ULONG partsize)
{
   chDrive = drive;
   MaxPart = maxpart;
   MinPart = minpart;
   FreeDisk = freedisk;
   MaxNeeded = maxneeded;
   PartSize = partsize;

   if (bTerse)
   {
      wsprintf(buf, SPARTMSG, PartSize, drive);

      if (MessageBox(NULL, buf, WINDOWSSETUP, MB_YESNO) == IDNO)
         return(IDCANCEL);
      else
         return(IDOK);
   }
   else
      return(Dialog(NULL, "DLG_PARTDATA", PartDataDlg));
}


unsigned char huge *FATBuf = 0L;
unsigned int huge *FirstClusOff;

/*
 *  SearchDOSPart - Search for a partition in the DOS file system
 *
 * ENTRY: Pointer to 26 element array of "valid" drives to look on.
 *
 * NOTES:
 *
 * RETURNS:
 *     TRUE if partition found; PartSpecFileCont filed in with info
 *     FALSE if no partition found
 *
 */

#define FALLOC(n)    (VOID FAR *)MAKELONG(0, GlobalAlloc(GPTR, (DWORD)n))
#define FFREE(n)     GlobalFree((HANDLE)HIWORD((LONG)n))

int SearchDOSPart(char *DrvArray)
{
   unsigned int i;
   unsigned int j;
   unsigned int k;
   unsigned int l;
   ULONG TmpPartMax;
   unsigned int MaxPartClus;
   unsigned int FirstClus;
   unsigned int ClusCnt;
   unsigned int huge *FATPt;
   unsigned int huge *FATPtSv;
   ULONG FirstDataSec;
   ULONG FatSize;
   ULONG uTmp;
   DParms DrvParms;
   FILE *pDfile;
   int  ch;
   int DriveCount;

   DriveCount = 0;

   for (i = START_IND; i < 26; i++)
   {
      if (DrvArray[i] && (GetDrvParms(i, &DrvParms) != -1))
         DriveCount++;
   }

   if (DriveCount < 1)
   {
      if (!bTerse)
         MessageBox(NULL, SWAPFILECOULDNOT, szSpart,
                    MB_OK | MB_ICONINFORMATION);

      return(0);
   }

   bIsNextDrive = (DriveCount > 1);

   // loop through all drives (A - Z) (acutally, START_IND drive, through Z)
   // until:
   //   if (only one drive || terse mode) we hit the last drive
   //  if more than one drive when the user finally hits
   //   cancel or creates a swapfile

   i = START_IND;

   while (TRUE)
   {
      if (DrvArray[i] && (GetDrvParms(i,&DrvParms) != -1))
      {
         if (DrvParms.BytesPerSect != 512)
         {
            wsprintf(buf, BADSECTSIZE, (char)i + 'A');
            MessageBox(NULL, buf, szSpart, MB_OK | MB_ICONINFORMATION);
            DriveCount--;
            goto SkipDrive;
         }

         FatSize = (ULONG)DrvParms.SectPerFat;

         /* NOTE less than or = here!!!!
          *   This is because we are
          *   using # clusters on drive
          *   instead of # clusters on
          *   drive + 1 which is what
          *   is in the DPB.
          */ 
         if (DrvParms.TotalClus <= 4096 - 10)
            /*
             * 12 bit fat, adjust size up for expansion
             *
             * 4096 * 1.5 = 6144 bytes for FAT
             * 4096 * 2   = 8192 bytes for expanded FAT
             *
             * 6144 + (6144 / 3) = 8192
             *
             */
            FatSize += (FatSize + 2L) / 3L;

         if (DrvParms.FreeBytes < FREEMIN)
         {
            if (!bTerse)
            {
               wsprintf(buf, INSUFFDISKF, (char)i + 'A');
               MessageBox(NULL, buf, szSpart, MB_OK | MB_ICONINFORMATION);
               DriveCount--;  // No longer a candidate.
            }

         }
         else
         {
            uTmp = GlobalCompact(0); // Try to help FALLOC below work !!!

#ifdef DEBUG
            wsprintf(buf, "GlobalCompact reports: %lu",uTmp);
            MessageBox(NULL,buf,WINDOWSSETUP,MB_OK);
#endif

            uTmp = (LONG)(FatSize * DrvParms.BytesPerSect);

            if (!(FATBuf = FALLOC(uTmp)))
            {
               wsprintf(buf, "Unable to allocate memory for:\n"
                        "FAT read buffer size = %lu\n"
                        "FatSize = %lu\n"
                        "BytesPerSect = %i",
                        uTmp,FatSize,DrvParms.BytesPerSect);
               MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);
            }
            else
            {
               FirstDataSec = ReadFAT(i, FATBuf, &DrvParms);
#ifdef DEBUG
               wsprintf(buf, "FAT buffer size = %lu",uTmp);
               MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);

//               wsprintf(buf, "GlobalSize(FAT buffer) = %lu",
//                        GlobalSize(HIWORD(FATBuf)));
//               MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);

#endif

#ifdef DEBUG
               wsprintf(buf,
               "FreeClus %u\n"
               "TotalClus %u\n"
               "BytesPerSect %u\n"
               "SectPerClus %u\n"
               "RootDirSect %lu\n"
               "RootDirSize %u\n"
               "FreeBytes %lu\n"
               "SectPerFat %u",

               DrvParms.FreeClus,
               DrvParms.TotalClus,
               DrvParms.BytesPerSect,
               DrvParms.SectPerClus,
               DrvParms.RootDirSect,
               DrvParms.RootDirSize,
               DrvParms.FreeBytes,
               DrvParms.SectPerFat);

               MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);
#endif

               //////////////////////////////////////////////////////////////
               // WARNING.... From here on we can't allow any file I/O
               // that could result in a WRITE.  We have a copy of the FAT
               // in memory and and messing with the real FAT will cause
               // serious problems.
               //////////////////////////////////////////////////////////////

               #define START_CLUST  4

               FATPt = (unsigned int huge *)FATBuf;
               FATPt += START_CLUST;
               ClusCnt = 0;
               FreeBlockSz = 0L;

               // Calc FreeBlockSz here by running around the FAT data.

               // Search for largest consecutive block.

               // Start at cluster 4 to avoid any problems with
               // DOS 4 doing a SYS command and moving the clusters
               // around.

               for (j = START_CLUST; j < DrvParms.TotalClus + 2; j++)
               {
                  // look for unused clusters

                  if (*FATPt == 0)
                  {
                     FATPtSv = FATPt;
                     k = j;
                     l = 0;
                     while((*FATPt++ == 0)&&(j++ < DrvParms.TotalClus+2))
                        l++;

                     // Is this larger than the largest so far?

                     if (l > ClusCnt)
                     {

                        // save the largest block info

                        ClusCnt = l;
                        FirstClus = k;
                        FirstClusOff = FATPtSv;
                        FreeBlockSz = (ULONG)ClusCnt *
                           (ULONG)DrvParms.BytesPerSect *
                           (ULONG)DrvParms.SectPerClus;
                  }
                     } else {
                  FATPt++;
                     }
               }

#ifdef DEBUG
               wsprintf(buf, "FirstClus %u\nClusCnt %u\nFirstClusOff %lu", FirstClus, ClusCnt, FirstClusOff);
               MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);
#endif

               // Is this a possible canidate?

               if (FreeBlockSz >= PARTMIN)
               {
                  k = FirstClus;

                  // compute the max possible size of the partition

                  // no more than half the drive

                  MaxPartBytes = DrvParms.FreeBytes / 2L;

                  // no bigger than PARTMAX

                  if (MaxPartBytes > PARTMAX)
                     MaxPartBytes = PARTMAX;

                  // no bigger than MaxBytesExtMem

                  if (MaxPartBytes > MaxBytesExtMem)
                     MaxPartBytes = MaxBytesExtMem;

                  // warn them that they have a fragged disk but they
                  // sill can spart.

                  if (FreeBlockSz < (MaxPartBytes / 4L)  && ! bTerse)
                  {
                        wsprintf(buf, FRAGDISK, (char)i + 'A');
                        MessageBox(NULL, buf, szSpart,
                                   MB_OK | MB_SYSTEMMODAL | MB_ICONINFORMATION);
                  }

                  if (MaxPartBytes <= FreeBlockSz)
                  {
                     // size is limited by MaxPartBytes

                     // humm?? max size is FreeBlockSz, does this mean
                     // we can make a swapfile that is larger than
                     // can actually be used? -- Yes.

                     ch = ShowPartData((char)(i + 'A'),
                                       (FreeBlockSz/1024L),       // max
                                       (PARTMIN/1024L),           // min
                                       (DrvParms.FreeBytes/1024L),// free disk
                                       (MaxBytesExtMem/1024L),    // max needed
                                       (MaxPartBytes/1024L));     // suggested part size
                  }
                  else
                  {
                     // size is limited by FreeBlockSz

                     ch = ShowPartData((char)(i + 'A'),
                                       (FreeBlockSz/1024L),       // max
                                       (PARTMIN/1024L),           // min
                                       (DrvParms.FreeBytes/1024L),// free disk
                                       (MaxBytesExtMem/1024L),    // max needed
                                       (FreeBlockSz/1024L));      // suggested part size
                  }

                  if (ch == ID_NEXT)
                     goto SkipDrive;
                  else if (ch == IDCANCEL)
                  {
                     if (FATBuf != 0L)
                     {
                        FFREE(FATBuf);
                        FATBuf = 0L;
                     }

                     return(0);
                  }

                  // else... do it!

                  MaxPartClus = (unsigned int)(MaxPartBytes /
                                               (ULONG)DrvParms.BytesPerSect /
                                               (ULONG)DrvParms.SectPerClus);

                  // Sanity check here.  Is the selected size large enough?

                  if (MaxPartBytes < PARTMIN)
                  {
                     wsprintf(buf, INSUFFDISKF, (char)i + 'A');
                     MessageBox(NULL, buf, szSpart,
                                MB_OK | MB_ICONINFORMATION);
                     DriveCount--;  // no longer a canidate
                     goto SkipDrive;
                  }

                  // Check here for DavidDS stupidity.

                  if (! CheckNumTasks())
                  {
                     goto SkipDrive;
                  }

                  // Align all the params, may make partition smaller.

                  if (SetOEMDOSPart(i, &DrvParms, &FirstClus, &ClusCnt,
                                    FirstDataSec, MaxPartClus))
                  {

#ifdef DEBUG
                     wsprintf(buf, "After SetOEMDOSPart()\n\nFirstClus %u\nClusCnt %u",
                              FirstClus, ClusCnt);
                     MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);
#endif

                     // Recalc the size based on adjusted params.
                     FreeBlockSz = (ULONG)ClusCnt *
                                 (ULONG)DrvParms.BytesPerSect *
                                 (ULONG)DrvParms.SectPerClus;

#ifdef DEBUG
                     if (k > FirstClus)
                        MessageBox(NULL, "Oh no! k > FirstClus", WINDOWSSETUP,
                                 MB_OK);
#endif

#ifdef DEBUG
                     wsprintf(buf, "before adjust FirstClusOff %lu",
                              FirstClusOff);
                     MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);
#endif

                     FirstClusOff += FirstClus - k;
                     PartDOSFile[0] = (char)i + 'A';

#ifdef DEBUG
                     wsprintf(buf, "after adjust FirstClusOff %lu",
                              FirstClusOff);
                     MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);
#endif

                     // Create the file.
                     // Since this is in the root dir this will not
                     // cause the FAT to change.  This is required since
                     // we have the FAT in memory.

                     if ((pDfile = fopen(PartDOSFile,"w")) != NULL)
                     {
                        // File created, close it and adjust things to make
                        // it big.

                        fclose(pDfile);
                        lstrcpy(PartSpecFileCont.PFileName, PartDOSFile);

                        // Patch up the directory entry, set the size and
                        // location.

                        if (FixPartFile(i, PartDOSFileEnt, &DrvParms,
                                       FirstClus, FreeBlockSz))
                        {
                           // Mark cluster #s consecutively.

                           FirstClus++;

#ifdef DEBUG
                           wsprintf(buf, "FirstClusOff %lu", FirstClusOff);
                           MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);
#endif

                           for (j = 0; j < ClusCnt-1; j++)
                              *FirstClusOff++ = FirstClus++;

                           *FirstClusOff = 0xFFFF;

#ifdef DEBUG
                           wsprintf(buf, "After FAT patch\n\nFirstClusOff %lu",
                                    FirstClusOff);
                           MessageBox(NULL, buf, WINDOWSSETUP, MB_OK);
#endif

                           //////////////////////////////////////////
                           // Here it is -- possible death.
                           // Gulp!  Ok, let's do it!
                           //////////////////////////////////////////

                           if (WriteFAT(i, FATBuf, &DrvParms))
                           {
                              if (! bTerse)
                              {
                                 // Tell user we were successful.

                                 wsprintf(buf, DOSPART,
                                          (WORD)(FreeBlockSz / 1024),
                                          (char)i + 'A');

                                 MessageBox(NULL, buf, szSpart,
                                          MB_OK | MB_ICONINFORMATION);
                              }

                              FFREE(FATBuf);
                              FATBuf = 0L;
                              return(1);     // Success.
                           }
                        }
#ifdef DEBUG
                        else
                           MessageBox(NULL, "Dred!  FixPartFile() failed.",
                                    szSpart, MB_OK | MB_ICONINFORMATION);
#endif
                     }
                  }
#ifdef DEBUG
                  else
                     MessageBox(NULL, "Dred!  SetOEMDOSPart() failed.",
                                szSpart, MB_OK | MB_ICONINFORMATION);
#endif


               }
               else
               {
                  // This disk does not have enough space.

                  if (!bTerse)
                  {
                     wsprintf(buf, INSUFGOODDISKF, (char)i + 'A');
                     MessageBox(NULL, buf, szSpart,
                                MB_OK | MB_ICONINFORMATION);
                  }

                  DriveCount--;  // No longer a candidate.
               }
            }
         }
      }

SkipDrive:
      if (FATBuf != 0L)
      {
         FFREE(FATBuf);
         FATBuf = 0L;
      }

      // Wrap around back to the first drive.

      i++;

      // Have we looked at all drives?  If so,
      // and terse mode or only one drive, we are out!

      if (i >= 26)
      {
         if (bTerse || (DriveCount <= 1))
            return(0);

         i = START_IND;
      }
   }

   return(0);      // Failed.
}


#define WIN386VMMSIZE   200   // Also defined in SPART.INC.

// Given memory size in kilobytes, return the overcommit count in bytes
// that win386 needs.  This value is (free_mem - 386size) * 4Kbytes
// rounded up to 4 meg.

ULONG MungeMem(int free_mem)
{
   free_mem -= WIN386VMMSIZE;

   if (free_mem < 0)
      return(0);
   else
      return(0xFFC00000 & (free_mem * 4096L + 0x003FFFFF));
}


BOOL CheckNumTasks()
{
    #define MAX_TASKS   2  // Shell and spart.

    if (GetNumTasks() > MAX_TASKS)
    {
      if (! bTerse)
         MessageBox(NULL, TOOMANYTASKS, szSpart, MB_OK | MB_ICONEXCLAMATION);

      return(FALSE);
    }

    return(TRUE);
}


char *nasty_drivers[] =
{
   "dmdrvr.bin",     // Disk Manager
   "evdisk.sys",
   "hardrive.sys",   // SpeedStor
   "edvr.sys",       // Priam
   "fixt_drv.sys",
   "sstor.sys",      // another SpeedStor
   NULL
};


/************************

char config_sys[] = "X:/config.sys";

// NOTE: we also check for sector sizes != 512 bytes down in GetDrvParms().
// That should save us from these bad partitioning schemes, but we will
// still do this check here anyway.

BOOL GrovelForStupidDrivers(void)
{
   FILE *f;
   char **ptr, *p;
   char drive;

   for (drive = 'A'; drive <= 'Z'; drive++)
   {
      if (IsPartDrv(drive - 'A'))
      {
         config_sys[0] = drive;

         if (f = fopen(config_sys, "r"))
            break;
      }
   }

   if (! f)
      return(1);  // Failed to open a config.sys, assume no bogosities.

   while (!feof(f))
   {
      fgets(buf, sizeof(buf), f);
      strlwr(buf);

      for (ptr = nasty_drivers; *ptr; ptr++)
      {
         // If line contains "device" and something from
         // the nasty_drivers this guy is hosed.

         if (strstr(buf, "device") && (p = strstr(buf, *ptr)))
         {
            fclose(f);
            return(0);
         }
      }
   }

   fclose(f);

   return(1);     // This guy is ok.
}

************************/


void PRIVATE InitSpart(void)
{
   LONG fWin;
   unsigned extended_mem;
   WORD wOSver;

   // Support dos 3.1 and higher, dos 4 and dos 5, nothing else!

   // Something changed between C5 and C6 and the init code were running
   // is not initializing __osversion like it's supposed to.  Well, ok,
   // I'm going to init it right now !!   Mikecole 2/1/91

   if ((wOSver = HIWORD(GetVersion())) < 0x310)
      fatal(BADDOSVER);

   _osmajor = HIBYTE(wOSver);
   _osminor = LOBYTE(wOSver);

/*
   if (! GrovelForStupidDrivers())
      fatal(BOGUSDRIVER);
*/

#if 0
   if (_osmajor == 3)
   {
      if (_osminor < 10)
         fatal(BADDOSVER);
   }
   else if (_osmajor == 4)
   {
      if (_osminor >= 10)
         fatal(BADDOSVER);
   }
   else
      fatal(BADDOSVER);
#endif

   fWin = GetWinFlags();

   if (!(fWin & (WF_CPU386 | WF_CPU486)))
      fatal(RUNON286);

   if ((fWin & WF_PMODE) || CheckW386())
      fatal(RUNUNDWIN386);

   if (! CheckNumTasks())
      ExitSpart();

   // Check for imcompatible partitioning schemes.
   // N.b., this must be run in real mode!
   if (AnyRiskyPartitions())
      fatal(BOGUSDRIVER);

   // This asks himem (XMS driver) how much memory he thinks is free
   // and does all the appropriate rounding crap (and compensates
   // for the size of win386).

   MaxBytesExtMem = SetMaxMMGRBytes();

   // 0 no mem, 1 no XMS, 2 XMS version bogus.

   if (MaxBytesExtMem <= 2)
   {
      // No, so use the CMOS ram extended memory number here.

      // Old XMS driver or no XMS driver:
      // Note, in this case we assumes that all extended memory will
      // be available to 386.  This may not be the case for RAMDRIVE,
      // but we configure based on this assumption.  Remeber, 386 will
      // steal memory from SMARTDRV if possible.

      extended_mem = get_ext();

      if (extended_mem == 0xFFFF)
         extended_mem = 0;

      MaxBytesExtMem = MungeMem(extended_mem);
   }

   // if we still don't have any report the error

   if (! MaxBytesExtMem)
   {
      if (bTerse)
         fatal(NO_EXT_MEMORY);         // Insufficient memory.

      if (MessageBox(NULL, NO_EXT_MEMORY, szSpart,
                     MB_YESNO | MB_ICONINFORMATION) == IDNO)
         ExitSpart();

      MaxBytesExtMem = MungeMem(384);  // Assume this much memory.
   }
}


/*
 *
 * Switches accepted:
 *
 * -t:   Terse mode.  Don't complain if we can't spart the disk.
 *
 */

void PRIVATE ParseCmdLine(LPSTR szCmdLine)
{
   char *ptr;

   lstrcpy(buf, szCmdLine);

   ptr = buf;

   while (*ptr)
   {
      if (*ptr == '-' || *ptr == '/')
      {
         ptr++;

         switch (*ptr)
         {
            case 't':
            case 'T':
               bTerse = TRUE;
               ptr++;
               break;
         }
      }

#ifdef DBCS
      ptr = AnsiNext(ptr);
#else
      ptr++;
#endif

   }
}


/*
 *  Spart
 *
 * ENTRY:   Std
 *     NOTE:   This manipulates the file "spart.par" in the specified
 *             directory of the specified drive.
 *             FORMAT: spart x:\foo\bar\win386
 *
 *             If the argument is not present, or string does not start at
 *             the root, or does not have a drive letter user is prompted for
 *             WIN386 start-up directory.
 *
 * NOTES:
 *
 */

int PASCAL WinMain(HANDLE hInstance, HANDLE hPrevInstance, LPSTR szCmdLine,
                   int sw)
{
   int i;
   int size;
   char DriveArray[26];
   int ch;
   FILE *prtfile;
   PSTR ptr;
   ULONG dwSize;

   Yield();         // Let ProgMan drop the File.Run dialog.

   hInst = hInstance;

   if (! RegisterArrowClass(hInst))
      return(0);

   ParseCmdLine(szCmdLine);

   InitSpart();

   GetWindowsDirectory(PartSpecFile, sizeof(PartSpecFile));

   // Build complete path name.
   lstrcat(PartSpecFile, PartSpecFileName);

//   OutputDebugString(PartSpecFile);

   /*
    * Set up the drive array.
    */
   for (i = 0; i < 26; i++)
      DriveArray[i] = IsPartDrv(i);

   /*
    * Check for partition file that already exists.
    * Prompt user if it does to see what he wants.
    */
   chmod(PartSpecFile, S_IWRITE);

   // see if partition pointer file exists

   if ((pfile = fopen(PartSpecFile,"r+b")) != NULL)
   {
      // Is it valid?

      if (fread(&PartSpecFileCont, sizeof(PartSpecFileCont), 1, pfile) != 1)
         fatal(BADPFILE);

      if (PartSpecFileCont.PFileVersion != PARTCURVERSION)
         fatal(BADPFILE);

      fclose(pfile);

      pfile = NULL;     // File is not open anymore.

      // Even in terse mode we let them know a SwapFile already exists.

      ch = AlreadyExists(PartSpecFileCont.PFileName[0],
                         FileSize(PartSpecFileCont.PFileName));

      if (ch == ID_CREATE)
      {
         // First delete the old one.

         if (PartSpecFileCont.PFileName[0] != '\0')
         {
            chmod(PartSpecFileCont.PFileName,S_IWRITE);
            unlink(PartSpecFileCont.PFileName);
         }
         else
         {
            // ClearOEMPart();
         }

         if (! bTerse)
          MessageBox(NULL, szDeleteMsg, szSpart, MB_OK | MB_ICONINFORMATION);

         // Now continue and spart away...

      }
      else if (ch == ID_DELETE)
      {
         // delete partition and stop

         if (PartSpecFileCont.PFileName[0] != '\0')
         {
            chmod(PartSpecFileCont.PFileName,S_IWRITE);
            unlink(PartSpecFileCont.PFileName);
         }

         chmod(PartSpecFile,S_IWRITE);
         unlink(PartSpecFile);

         MessageBox(NULL, szDeleteMsg, szSpart, MB_OK | MB_ICONINFORMATION);

         ExitSpart();

      }
      else
      {
         // Do nothing, quit spart.

         chmod(PartSpecFile,S_IREAD);
         ExitSpart();
      }
   }

   // Now we create the spec file (open for writing).

   if ((pfile = fopen(PartSpecFile,"w+b")) != NULL)
   {
      // Check all root dirextories for the existence of the spart file
      // and let people know that it is there.  We don't want swapfiles
      // to proliferate on multiple drive systems after multiple
      // installations.

      for (i = 0; i < 26; i++)
      {
         if (DriveArray[i])
         {
            PartDOSFile[0] = (char)i + 'A';

            if ((prtfile = fopen(PartDOSFile,"r")) != NULL)
            {
               fclose(prtfile);

               dwSize = FileSize(PartDOSFile);

               wsprintf(buf, WRONGDIR, dwSize / 1024, PartDOSFile[0]);

               if (MessageBox(NULL, buf, szSpart,
                              MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
               {
                  // delete the partion file and continue

                  chmod(PartDOSFile, S_IWRITE);
                  unlink(PartDOSFile);
               }
               else
                  DriveArray[i] = FALSE;  // Exclude this drive.
            }
         }
      }
   }
   else
      fatal(NOPFILE);

   /*
    * Create NULL partition info
    */
   for (i = 0; i < OEM_INFO_MAX; i++)
      PartSpecFileCont.OEMField[i] = 0;

   lstrcpy(PartSpecFileCont.PFileName, "NullPart");

   PartSpecFileCont.DOSEndOffset = PartSpecFileCont.DOSStartOffset = 0L;
   PartSpecFileCont.PFileVersion = PARTCURVERSION;

   /*
    * Create NULL partition file.
    */
   if (fwrite(&PartSpecFileCont,sizeof(PartSpecFileCont),1,pfile) != 1)
      fatal(NOPFILE);

   if (fflush(pfile))
      fatal(NOPFILE);

   /*
    * Look for partitions.
    */

   // This must be called to set the DriveArray stuff,
   // but it has been disabled internally.

   if (SearchOEMPart(DriveArray))
   {
      // Try for OEM partition.

#ifdef DEBUG
      MessageBox(NULL, "internal error", szSpart, MB_OK | MB_ICONEXCLAMATION);
#endif

#if 0
      // Don't create partitions on OEM part stuff.

      for (i = 0; i < WFP_MAX; i++)
         PartSpecFileCont.PFileName[i] = '\0';

      PartSpecFileCont.DOSEndOffset = PartSpecFileCont.DOSStartOffset = 0L;
      PartSpecFileCont.PFileVersion = PARTCURVERSION;

      rewind(pfile);

      if (fwrite(&PartSpecFileCont, sizeof(PartSpecFileCont), 1, pfile) != 1)
         fatal(NOPFILE);

      if (fclose(pfile))
         fatal(NOPFILE);

      chmod(PartSpecFile, S_IREAD);
#endif

      ExitSpart();

   }
   else if (SearchDOSPart(DriveArray))
   {
      // Try for DOS partition.

      rewind(pfile);

      if (fwrite(&PartSpecFileCont, sizeof(PartSpecFileCont), 1, pfile) != 1)
         fatal(NOPFILE);

      if (fclose(pfile))
         fatal(NOPFILE);

      chmod(PartSpecFile, S_IREAD);    // And make it read only.
   }
   else
   {
      // Failed to make any partitions.

      if (pfile && (fread(&PartSpecFileCont, sizeof(PartSpecFileCont), 1,
                          pfile) == 1) &&
          (PartSpecFileCont.PFileName[0] != '\0'))
      {
         chmod(PartSpecFileCont.PFileName,S_IWRITE);
         unlink(PartSpecFileCont.PFileName);
      }

      fclose(pfile);

      chmod(PartSpecFile, S_IWRITE);
      unlink(PartSpecFile);
   }

   return(1);
}

