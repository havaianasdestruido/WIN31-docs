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
 * .02	 7/91 ARR Make a PM windows app designed to be run from
 *	 control panel.
 *
 * WARNING: this app directly reads and writes your FAT!!!  use
 *    with caution.
 *
 */

#define NOMINMAX

#include "winenv.h"

#include "stdlib.h"
#include "memory.h"

#include "spartrc.h"
#include "spart.h"

#define FALLOC(n)    (VOID FAR *)MAKELONG(0, GlobalAlloc(GPTR, (DWORD)n))
#define FFREE(n)     GlobalFree((HANDLE)HIWORD((LONG)n))


extern	WORD near WinInteractive(BOOL);
BOOL near CheckNumTasks(void);

#ifdef WINAPP
extern BOOL fSetup;
#endif

/* Global Data
 *
 * WARNING WARNING DANGER DANGER!!!!!!! DO NOT DEFINE DATA IN HERE!!!!!
 *					       ======
 *	This is compiled -AL. The C compiler has VERY strange ideas
 *	about where DATA goes in a large model program! Define all data
 *	in the DATA segment in SP.ASM!
 */

/*
 * DOS versions
 */
extern BYTE  near MYosminor;
extern BYTE  near MYosmajor;
extern WORD  near MYosversion;
extern WORD  near MYwinver;

/*
 * Windows versions
 */
extern BYTE  near WinVermajor;
extern BYTE  near WinVerminor;
extern BYTE  near DrvNum13Set;

/*
 * Global BOOLs
 */
extern BOOL  near fWin; 		/* true if windows app */
extern BOOL  near SwapInProg;		/* true if SwapFile is in progress */
extern BOOL  near BogusDrivers; 	/* true if bad partitioning schemes */
extern BOOL  near DidActiveWarn;	/* Only want to do this warning once */
extern BOOL  near TmpInUseWarn; 	/* Only want to do this warning once */
extern BOOL  near ActiveCancel; 	/* Interactive mode cancel in SearchDOSPart */
extern BOOL  near fInteract;		/* true if interactive */
extern DWORD near WinFlags;		/* so we only have to get them once */
extern HWND  near sphParentWnd; 	/* my parent window (windows mode only) */
extern HWND  near spMyWnd;		/* my main dialog window (windows mode only) */
extern WORD  near OverComVal;		/* SYSTEM.INI paging over commit value */

extern WORD  near PrevErrMd;		/* save for errormode setting */

/*
 * Stuff associated with the HourGlass routine
 */
extern BOOL  near bMouse;
extern HCURSOR near hOldCurs;
extern HCURSOR near hWaitCurs;

/*
 * What SwapFile was asked to do. These are GLOBALs set to SwapFile routine
 * parameters so we don't have to pass them around as arguments all over
 * the place.
 */
extern BYTE  near ReqDOSDrive;
extern ULONG near ReqPartSizeK;
extern BYTE  near ReserveDrv;
extern ULONG near ReserveBytes;

/*
 * SYSTEM.INI stuff
 */
extern unsigned char near szSystemIni[];
extern unsigned char near szSection[];
extern unsigned char near szPermDrv[];
extern unsigned char near szPermSize[];
extern unsigned char near szTempDrv[];
extern unsigned char near szTempSize[];
extern unsigned char near szTempName[];
extern unsigned char near szPaging[];
extern unsigned char near szOverCom[];
extern unsigned char near szNull[];

/*
 * My instance handle (windows mode)
 */
extern HANDLE near sphInst;

/*
 * Arrays of valid perm and temp drives. These arrays are indexed by the
 * the drive number (0=A).
 */
extern unsigned char near PrmDriveArray[26];
extern unsigned char near TmpDriveArray[26];

/*
 * The title, preload no memory message buffer, and the general message
 * buffers.
 */
extern unsigned char near szSpart[80];
extern unsigned char near NoMemMsg[256];
extern unsigned char near MsgBuf[256];
extern unsigned char near MsgBuf2[256];

/*
 * PartDOSFile is the default for the PERM case where the partition
 * is in the dos file system this file is the swapping file.  it is
 * a large contigious file used by the 386 swapper.
 *
 * PartDOSFileEnt is the directory entry form of PartDOSFile
 *
 * TmpDOSFile is the default TEMP partition name.
 */
extern unsigned char near PartDOSFile[];	/* "X:\\386SPART.PAR" */
extern unsigned char near TmpDOSFile[]; 	/* "X:\\WIN386.SWP" */
extern unsigned char near PartDOSFileEnt[];	/* "386SPARTPAR" */

/*
 * partition specification (pointer) file.  this either contains the
 * name of the DOS partition file or pointers to the disk partition
 * that is being used/created;
 */
extern unsigned char near PartSpecFileName[];	/* "\\spart.par" */
extern unsigned char near PartSpecFile[130];	/* full path for SPART.PAR */

/*
 * Name of current temp swap file
 */
extern unsigned char near CurTmpSwapFile[130];

/*
 * Flags and sizes about current state.
 */
extern BOOL  near IsWIN386;
extern BOOL  near PermCorrupt;
extern BOOL  near WIN386IsPerm;
extern BYTE  near PermExistDrv;
extern BOOL  near WIN386PermFast;
extern BOOL  near IsValidPermSwap;
extern BOOL  near PagingOff;
extern BOOL  near IsTmpSwap;
extern ULONG near CurPermMaxSizeByt;
extern ULONG near CurTmpMaxSizeByt;
/*
 * Limit on partition file size
 */
extern ULONG near MaxPartInterByt;
/*
 * The partition structure for the main/current partition selection
 */
extern PFileForm near PartSpecFileCont;

/*
 * OPENFILE stuff for SPART.PAR
 */
extern OFSTRUCT near spfile;
extern int near spfilehandle;

/*
 * Size we would LIKE to have for temp and perm. Based on phys mem size.
 */
extern ULONG near MaxBytesExtMem;

/*
 * Put up/down the waiting cursor
 */
void near HourGlass(BOOL bOn)
{
    if(fWin && fInteract) {

	/* toggle hourglass cursor */

	if(bOn && (!hOldCurs)) {
	    hOldCurs = SetCursor(hWaitCurs);
	    if(!bMouse)
		ShowCursor(TRUE);
	} else if((!bOn) && hOldCurs) {
	    if(!bMouse)
		ShowCursor(FALSE);
	    SetCursor(hOldCurs);
	    hOldCurs = 0;
	}
    }
}

/*
 * Clean up OK or error
 */
void near ExitSpart(void)
{
    if(spfilehandle) {
	_lclose(spfilehandle);
	spfilehandle = 0;
    }
    HourGlass(FALSE);
    SetErrorMode(PrevErrMd);
    SwapInProg = FALSE;
}

/*
 * Clean up error
 */
void near clean_house(void)
{
    /* Get rid of swapfile. */
    if(spfilehandle && WIN386IsPerm) {
	_lclose(spfilehandle);
	spfilehandle = 0;
	return;
    } else if(spfilehandle) {
	if ((_lread(spfilehandle,(LPSTR)&PartSpecFileCont,sizeof(PartSpecFileCont))
	       == sizeof(PartSpecFileCont)) &&
	    (PartSpecFileCont.PFileName[0] != '\0')) {
	    SetAttrib(PartSpecFileCont.PFileName,0);
	    unlink(PartSpecFileCont.PFileName);
	}
	_lclose(spfilehandle);
    }
    /* Get rid of the specification file. */
    if(!WIN386IsPerm) {
	SetAttrib(PartSpecFile,0);
	unlink(PartSpecFile);
    }
    spfilehandle = 0;
    FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
    ExitSpart();
}

/*
 * Get size of a DOS file
 */
ULONG near FileSize(char far *file)
{
   int fh;
   ULONG len;

   fh = _lopen(file, READ);

   if (fh == -1)
      return(0L);

   len = _llseek(fh, 0L, 2);

   _lclose(fh);

   return(len);
}

/*
 * put up warning message
 */
int near warning(int msgnum, WORD wType)
{
    HWND boxparent;
    int  retval;

    if(fWin && fInteract) {
	if(spMyWnd)
	    boxparent = spMyWnd;
	else
	    boxparent = sphParentWnd;
	if((msgnum == NOMEM) ||
	   (!LoadString(sphInst,msgnum,(LPSTR)MsgBuf,sizeof(MsgBuf)))) {
wnomem:
	    MessageBox(boxparent,(LPSTR)NoMemMsg,(LPSTR)szSpart,MB_OK | MB_ICONEXCLAMATION);
	    retval = IDCANCEL;
	} else {
	    retval = MessageBox(boxparent,(LPSTR)MsgBuf,(LPSTR)szSpart,wType);
	    if(retval == 0)
		goto wnomem;
	}
    } else {
	retval = IDCANCEL;
    }
    return(retval);
}

/*
 * Put up warning message with one %c in it
 */
int near warnspfchr(int msgnum,WORD wType,unsigned char chr)
{
    HWND boxparent;
    int  retval;

    if(fWin && fInteract) {
	if(spMyWnd)
	    boxparent = spMyWnd;
	else
	    boxparent = sphParentWnd;
	if((msgnum == NOMEM) ||
	   (!LoadString(sphInst,msgnum,(LPSTR)MsgBuf2,sizeof(MsgBuf2)))) {
wspnomem:
	    MessageBox(boxparent,(LPSTR)NoMemMsg,(LPSTR)szSpart,MB_OK | MB_ICONEXCLAMATION);
	    retval = IDCANCEL;
	} else {
	    wsprintf(MsgBuf, MsgBuf2, chr);
	    retval = MessageBox(boxparent,(LPSTR)MsgBuf,(LPSTR)szSpart,wType);
	    if(retval == 0)
		goto wspnomem;
	}
    } else {
	retval = IDCANCEL;
    }
    return(retval);
}

/*
 * Put up warning message with drive letter
 */
int near warnspfdrv(int msgnum,WORD wType,unsigned int drv)
{
    return(warnspfchr(msgnum,wType,(unsigned char)((unsigned char)drv +
						   (unsigned char)'A')));
}

/*
 * Return size of PERM partition
 */
ULONG near GetPartSizeBytes(PFileForm far *PFileContPtr)
{

    if(PFileContPtr->PFileName[0] == '\0')
	return(0L);
    return(PFileContPtr->DOSEndOffset - PFileContPtr->DOSStartOffset + 512L);
}

ULONG near GetAdjDiskFreeBytes(unsigned int drv)
{
    ULONG DrvFreeBytes;

    if((DrvFreeBytes = GetDiskFreeBytes(drv)) != 0xFFFFFFFFL) {
	if(IsValidPermSwap && (PermExistDrv == (unsigned char)(drv + 'A')))
	    DrvFreeBytes += GetPartSizeBytes(&PartSpecFileCont);
	if(IsTmpSwap &&
	   ((WORD)((CurTmpSwapFile[0] & (unsigned char)(~(0x20))) -
		    (unsigned char)'A') == drv)) {

	    DrvFreeBytes += GetPageFileCurTmpSz();
	}
	if(ReserveDrv && (((unsigned int)(ReserveDrv - 'A')) == drv)) {
	    if(DrvFreeBytes >= ReserveBytes)
		DrvFreeBytes -= ReserveBytes;
	    else
		DrvFreeBytes = 0L;
	}
	return(DrvFreeBytes);
    } else {
	return(0L);
    }

}

/*
 * Determine the max TEMP size (in bytes) setting for a drive.
 */
ULONG near GetDriveDefTmpMax(unsigned int drv)
{
    ULONG DrvFreeBytes;
    ULONG MMGRBytes;

    DrvFreeBytes = GetAdjDiskFreeBytes(drv);
    DrvFreeBytes = DrvFreeBytes / 2L;
    MMGRBytes = SetMaxMMGRBytes();
    if(DrvFreeBytes > MMGRBytes)
	DrvFreeBytes = MMGRBytes;
    if(DrvFreeBytes >= TMPMINSIZE)
	return(DrvFreeBytes);
    else
	return(0L);
}

/*
 * RECORD approp SYSTEM.INI for permanent swap.
 * newsizebyt is != 0 to set that size instead of size speced by PFileContPtr
 */
void near RecordPermIni(BOOL fCreate,PFileForm far *PFileContPtr,ULONG nwsizebyt)
{
    char sysinibuf[40];
    ULONG dwSize;

#ifdef WINAPP
    if(fCreate) {
	sysinibuf[0] = PFileContPtr->PFileName[0] & (unsigned char)(~(0x0020));
	sysinibuf[1] = '\0';
	WritePrivateProfileString((LPSTR)szSection,
				  (LPSTR)szPermDrv,
				  (LPSTR)sysinibuf,
				  (LPSTR)szSystemIni);

	if(nwsizebyt)
	    dwSize = nwsizebyt;
	else
	    dwSize = GetPartSizeBytes(PFileContPtr);

	ultoa((dwSize / 1024L),sysinibuf,10);

	WritePrivateProfileString((LPSTR)szSection,
				  (LPSTR)szPermSize,
				  (LPSTR)sysinibuf,
				  (LPSTR)szSystemIni);

	WritePrivateProfileString((LPSTR)szSection,
				  (LPSTR)szPaging,
				  (LPSTR)NULL,
				  (LPSTR)szSystemIni);
	WritePrivateProfileString((LPSTR)szSection,
				  (LPSTR)szTempSize,
				  (LPSTR)NULL,
				  (LPSTR)szSystemIni);
	WritePrivateProfileString((LPSTR)szSection,
				  (LPSTR)szTempName,
				  (LPSTR)NULL,
				  (LPSTR)szSystemIni);
	WritePrivateProfileString((LPSTR)szSection,
				  (LPSTR)szTempDrv,
				  (LPSTR)NULL,
				  (LPSTR)szSystemIni);
    }
#endif

}

/*
 *  SearchDOSPart - Search for a partition in the DOS file system
 *
 * ENTRY:
 *	PFileContPtr - Pointer to PFileForm structure to fill in
 *		       with results
 *
 *	DOSDrive - specific drive to look at, == '\0' for all.
 *		   This is an UPPER CASE dos drive letter.
 *
 *	sPartSize - if(DOSDrive), is requsted partition size in K
 *		   == 0 to look for "best" size (use default).
 *
 *	fCreate - Set to true if partition should be created. If
 *		  this is false, all this does is evaluate the drive
 *		  and fill in PartSpecFileCont without actually
 *		  creating the partition file.
 *
 *	MyfInteract - Set to true if routine is to be "chatty" and tell
 *		  user what is going on. FALSE means do everything SILENT.
 *
 *	MaxSizePtr - Pointer to an unsigned long (may be NULL) that will
 *		     be filled in, if this routine returns TRUE, with the
 *		     MAX possible partition size IN BYTES possible on
 *		     the selected partition drive.
 *
 *		     NOTE that the above two value may be set even though
 *		     the routine returns FALSE. This "return" is only
 *		     VALID if the routine returns TRUE.
 *
 *	JustMax - TRUE if only desired output is the setting of MaxSizePtr.
 *		  DOSDrive must be != 0 if this is TRUE.
 *
 * NOTES:
 *	This routine is either called ONCE with DOSDrive = '\0' to
 *	grope for all. Or is called multiple times with specific
 *	drives specified.
 *
 * RETURNS:
 *     TRUE if partition found; PFileContPtr filed in with info
 *     FALSE if no partition found
 *
 */

int near SearchDOSPart(PFileForm far *PFileContPtr,
		       unsigned char DOSDrive,ULONG sPartSize,BOOL fCreate,
		       BOOL MyfInteract,ULONG far *MaxSizePtr,BOOL JustMax)
{
    unsigned int i;
    unsigned int PermExtDrive = 64;
    unsigned int TempExtDrive = 64;
    unsigned int j;
    unsigned int k;
    unsigned int l;
    unsigned int m;
    unsigned int MaxPartClus;
    unsigned int FirstClus;
    unsigned int ClusCnt;
    unsigned int ResClus;
    unsigned int ResClusSav;
    unsigned int huge *FATPt;
    unsigned int huge *FATPtSv;
    unsigned char huge *FATBuf;
    unsigned int huge *FirstClusOff;
    ULONG FirstDataSec;
    ULONG FatSize;
    ULONG uTmp;
    ULONG FreeBlockSz;
    ULONG MaxPartBytes;
    DParms DrvParms;
    OFSTRUCT pDfile;
    BOOL CrtReEnt = FALSE;
    int  pDfilehand;
    unsigned char chr;
    int DriveCount = 0;
    HWND boxparent;
    PFileForm PrevFileCont;
    unsigned int PrevFirstClus;
    ULONG PrevFreeBlockSz;
    unsigned int huge *PrevFirstClusOff;
    unsigned int PrevClusCnt;


    FATBuf = 0L;
    PrevFileCont.PFileName[0] = '\0';
    PrevFileCont.DOSEndOffset = 0L;
    PrevFileCont.DOSStartOffset = 0L;
    PrevFileCont.PFileVersion = PARTCURVERSION;
    memset(&PrevFileCont.OEMField,0,OEM_INFO_MAX);

    if(IsTmpSwap) {
	chr = CurTmpSwapFile[0];
	chr &= ~(0x0020);
	TempExtDrive = (unsigned int)(chr - 'A');
    }

    if((!JustMax) && IsTmpSwap && fCreate) {
	if((!DOSDrive) || ((unsigned int)(DOSDrive - 'A') == TempExtDrive)) {
	    if(MyfInteract)
		warning(CANTCRTWAC,MB_OK | MB_ICONEXCLAMATION);
	    return(FALSE);
	}
    } else if((!JustMax) && PermExistDrv && fCreate) {
	if(MyfInteract)
	    warning(CANTCRTWAC,MB_OK | MB_ICONEXCLAMATION);
	return(FALSE);
    }

    if(PermExistDrv)
	PermExtDrive = (unsigned int)(PermExistDrv - 'A');

    if(sPartSize)
	sPartSize = sPartSize * 1024L;	      /* convert to bytes */

    if(DOSDrive) {
	i = (unsigned int)(DOSDrive - 'A');
	if ((!PrmDriveArray[i]) || (GetDrvParms(i, &DrvParms) == -1)) {
	    if(MyfInteract)
		warnspfdrv(SWAPFILECOULDNT,MB_OK | MB_ICONINFORMATION,i);
	    return(FALSE);
	}
	DriveCount++;
    } else {
	for (i = 0; i < 26; i++) {
	    if (PrmDriveArray[i] && (GetDrvParms(i, &DrvParms) != -1))
		DriveCount++;
	}
	i = 0;
    }

    if(DriveCount < 1) {
	if(DOSDrive && MyfInteract)	/* don't whine in scan mode, just skip */
	    warnspfdrv(SWAPFILECOULDNT,MB_OK | MB_ICONINFORMATION,i);
	return(FALSE);
    }
    /*
     * WARN user about other apps running risks
     */
    if((!CheckNumTasks()) && fCreate && (!WIN386IsPerm) && (!PermCorrupt)) {
	/*
	 * NOTE that we IGNORE MyfInteract here. These
	 *  messages are too important.
	 */
	if(warning(DYNFILESYSCRT,
		   MB_YESNO | MB_DEFBUTTON2 | MB_ICONHAND)
		   != IDYES) {
	    ActiveCancel = TRUE;
	    return(FALSE);
	}
	if(!CheckNumTasks()) {
	    if(warning(DYNFILESYSCRT2,
		       MB_YESNO | MB_DEFBUTTON2 | MB_ICONHAND)
		       != IDYES) {
		ActiveCancel = TRUE;
		return(FALSE);
	    }
	}
    }

    /*
     * loop through all drives (A - Z)
     * unless DOSDrive is true
     *
     * i was set to 0 or DOSDrive above.
     *
     */
    for(; i < 26; i++) {
	if(PrmDriveArray[i] && (GetDrvParms(i,&DrvParms) != -1)) {
	    if(DrvParms.BytesPerSect != 512) {
		if(DOSDrive && MyfInteract)   /* don't whine in scan mode, just skip */
		    warnspfdrv(BADSECTSIZE,MB_OK | MB_ICONINFORMATION,i);
		DriveCount--;
		PrmDriveArray[i] = 0;
		DBG(("Bad sector size, skipping drive %d\r\n",i));
		goto SkipDrive;
	    }

	    FatSize = (ULONG)DrvParms.SectPerFat;

	    /* NOTE less than or = here!!!!
	     *	 This is because we are
	     *	 using # clusters on drive
	     *	 instead of # clusters on
	     *	 drive + 1 which is what
	     *	 is in the DPB.
	     */
	    if (DrvParms.TotalClus <= 4096 - 10) {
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
	    }

	    if((!JustMax) && (i != PermExtDrive) &&
	       (DrvParms.FreeBytes < FREEMIN)) {

		if(DOSDrive && MyfInteract)   /* don't whine in scan mode, just skip */
		    warnspfdrv(INSUFFDISKF,MB_OK | MB_ICONINFORMATION,i);
		DBG(("Insufficient disk space drive %d\r\n",i));
	    } else {

		uTmp = GlobalCompact(0); /* Try to help FALLOC below work !!! */

		uTmp = FatSize * (ULONG)DrvParms.BytesPerSect;

		if(!(FATBuf = FALLOC(uTmp))) {
		    if(MyfInteract)
			warning(NOMEM,MB_OK | MB_ICONINFORMATION);
		} else if((FirstDataSec = ReadFAT(i, FATBuf, &DrvParms))) {

		    FATPt = (unsigned int huge *)FATBuf;
		    FATPt += START_CLUST;
		    ClusCnt = 0;
		    FreeBlockSz = 0L;

		    if(ReserveDrv && (((unsigned int)(ReserveDrv - 'A')) == i)) {
			uTmp = (ULONG)DrvParms.BytesPerSect *
			       (ULONG)DrvParms.SectPerClus;
			ResClusSav = ResClus = (unsigned int)((ReserveBytes
							       + uTmp - 1L)/uTmp);
		    } else {
			ResClusSav = ResClus = 0;
		    }
		    /*
		     * Calc FreeBlockSz here by running around the FAT data.
		     *
		     * Search for largest consecutive block.
		     */
		    for (j = START_CLUST; j < DrvParms.TotalClus + 2; j++) {

			/* look for unused clusters */

			if (*FATPt == 0) {

			    FATPtSv = FATPt;
			    k = j;
			    l = 0;
			    while((j < DrvParms.TotalClus+2)&&(*FATPt++ == 0))
				l++,j++;

			    /* Is this larger than the largest so far? */

			    if (l > ClusCnt) {
				if(ResClus) {
				    if(ClusCnt >= ResClus)
					ResClus = 0;
				    else
					ResClus = ResClus - ClusCnt;
				}
				/* save the largest block info */
				ClusCnt = l;
				FirstClus = k;
				FirstClusOff = FATPtSv;
				FreeBlockSz = (ULONG)ClusCnt *
					      (ULONG)DrvParms.BytesPerSect *
					      (ULONG)DrvParms.SectPerClus;
			    } else {
				if(ResClus) {
				    if(l >= ResClus)
					ResClus = 0;
				    else
					ResClus = ResClus - l;
				}
			    }
			} else {
			    FATPt++;
			}
		    }
		    if(ResClus) {
			/*
			 * Have to reduce the size of this free block by
			 *  the number of reserved clusters left.
			 */
			if(ResClus >= ClusCnt) {
			    ClusCnt = 0;
			    FreeBlockSz = 0L;
			} else {
			    ClusCnt = ClusCnt - ResClus;
			    FreeBlockSz = (ULONG)ClusCnt *
					  (ULONG)DrvParms.BytesPerSect *
					  (ULONG)DrvParms.SectPerClus;
			}

		    }
		    DBG(("FreeBlockSz(%d) == %ld\r\n",i,FreeBlockSz));

		    /* compute the max possible size of the partition
		     * only relevant if explicit sPartSize not given
		     */
		    if(!sPartSize) {

			DBG(("DrvParms.FreeBytes: %lu\r\n",DrvParms.FreeBytes));
			DBG(("MaxBytesExtMem: %lu\r\n",MaxBytesExtMem));
			DBG(("FreeBlockSz: %lu\r\n",FreeBlockSz));

			/* no more than half the drive free space */

			MaxPartBytes = DrvParms.FreeBytes / 2L;

			/* no bigger than MaxBytesExtMem */

			if(MaxPartBytes > MaxBytesExtMem)
			    MaxPartBytes = MaxBytesExtMem;

			/*
			 * warn them that they have a fragged disk but they
			 * sill can spart. We check to see our possible
			 * size differs from the limit just computed by
			 * more than a factor of 4.
			 *
			 * We put up this whine even in scan mode
			 *
			 * NOTE that we don't do this if this drive is the
			 * ReserveDrv (ResClusSav != 0). FRAG may be a lie
			 * on the ReserveDrv because of the space reservation.
			 */
			if(FreeBlockSz < (MaxPartBytes / 4L)) {
			    if(MyfInteract && (!ResClusSav)) {
				warnspfdrv(FRAGDISK,MB_OK | MB_ICONINFORMATION,
					   i);
			    }
			}
		    } else {
			MaxPartBytes = sPartSize;
		    }

		    DBG(("(1) MaxPartBytes: %lu\r\n",MaxPartBytes));

		    /*
		     * Check for existing partition file on this drive.
		     * If there is an existing partition, we may be able to
		     * "grow in place" if there are free clusters immediately
		     * before or after the existing partition.
		     *
		     * Note that if fCreate is set, there isn't anything
		     * we can/should do so we just go on.
		     *
		     */
		    if((i == PermExtDrive) && (!fCreate)) {
			/*
			 * Need to check if existing perm swap file can
			 *  be grown in place, or whether it is already
			 *  the biggest hunk of free space.
			 */
			if(GetPartFileClus(i,PartDOSFileEnt,&DrvParms,&j)) {
			    ResClus = ResClusSav;
			    l= 0;
			    /*
			     * Count free clusters in front of partition.
			     * Set start cluster # k to start of partition,
			     * or start of free cluster block in front of
			     * partition.
			     *
			     * FATPtSv -> cluster # k
			     */
			    FATPt = (unsigned int huge *)FATBuf;
			    FATPt += (j - 1);	/* Cluster before partition */
			    k = (j - 1);
			    while((k >= START_CLUST) && (*FATPt == 0)) {
				l++;
				FATPt--;
				k--;
			    }
			    FATPt++;
			    k++;
			    FATPtSv = FATPt;
			    /*
			     * If reserved clusters, look for free guys before
			     * start of block we are looking at and use them
			     * to satisfy the required reserved count.
			     */
			    if(ResClus) {
				FATPt = (unsigned int huge *)FATBuf;
				for (m = START_CLUST;m < k; m++) {
				    if (*FATPt++ == 0) {
					ResClus--;
					if(!ResClus)
					    break;
				    }
				}

			    }
			    /*
			     * Count clusters of existing partition
			     */
			    FATPt = (unsigned int huge *)FATBuf;
			    FATPt += j;
			    while((*FATPt++ < 0xFFF8) &&
				  (j++ < DrvParms.TotalClus+2))
				l++;
			    l++;	    /* count last cluster too */
			    j++;
			    /*
			     * Count free clusters after end of partition.
			     */
			    if(j < DrvParms.TotalClus+2) {
				while((j < DrvParms.TotalClus+2) && (*FATPt++ == 0))
				    l++,j++;
				/*
				 * If still reserved, apply any remaining free
				 * clusters to reserved count.
				 */
				if(ResClus) {
				    for (;j < DrvParms.TotalClus + 2;j++) {
					if (*FATPt++ == 0) {
					    ResClus--;
					    if(!ResClus)
						break;
					}
				    }
				}
			    }
			    /*
			     * If still reserved clusters, have no choise, must
			     * decrease the max partition size by the reserved
			     * count.
			     */
			    if(ResClus) {
				if(l <= ResClus)
				    l = 0;
				else
				    l = l - ResClus;
			    }
			    /*
			     * Is this new block surrounding and including the
			     * existing partition the new largest block?
			     */
			    if (l > ClusCnt) {
				/* save the new largest block info */
				ClusCnt = l;
				FirstClus = k;
				FirstClusOff = FATPtSv;
				FreeBlockSz = (ULONG)ClusCnt *
					      (ULONG)DrvParms.BytesPerSect *
					      (ULONG)DrvParms.SectPerClus;
				if(!sPartSize) {
				    if(FreeBlockSz > MaxBytesExtMem)
					MaxPartBytes = MaxBytesExtMem;
				    else
					MaxPartBytes = FreeBlockSz;
				    DBG(("(2) MaxPartBytes: %lu\r\n",MaxPartBytes));
				}
			    }
			}
		    }
		    if((i == TempExtDrive) && (FreeBlockSz < MaxBytesExtMem) &&
		       GetPageFileCurTmpSz() && (!fCreate)) {
			/*
			 * Hmmmmmmmm.... well unfortunately there isn't
			 *  much we can do here except warn mr. USER that
			 *  our results may not be very acurate.
			 *
			 * We put up this whine even in scan mode
			 *
			 */
			if((!TmpInUseWarn) && MyfInteract) {
			    warnspfdrv(TMPSWPINUSE,MB_OK | MB_ICONINFORMATION,i);
			    TmpInUseWarn = TRUE;
			}
		    }

		    /*
		     * FreeBlockSz is set to partition limit. Set return value
		     *	and done if this is all we're supposed to do.
		     */
		    if(MaxSizePtr) {
			*MaxSizePtr = FreeBlockSz;
		    }
		    if(JustMax) {
			FFREE(FATBuf);
			FATBuf = 0L;
			return(TRUE);
		    }

		    /*
		     * Is this a possible canidate?
		     */
		    if(sPartSize)  {
			if(FreeBlockSz >= sPartSize) {
			    goto SizeOk;
			} else {
			    /*
			     * check if we got close enough or not. If we are
			     * within 2% of the requested size, we're OK.
			     */
			    uTmp = (sPartSize - FreeBlockSz) * 100L;
			    uTmp = uTmp / sPartSize;
			    if(uTmp > 2L) {
				if(DOSDrive && MyfInteract)   /* don't whine in scan mode */
				    warnspfdrv(INSUFFDISKFREQ,MB_OK | MB_ICONINFORMATION,
					       i);
				goto SkipDrive;
			    } else {
				goto SizeOk;
			    }
			}
		    }

		    if(FreeBlockSz >= PARTMIN) {
SizeOk:
			MaxPartClus = (unsigned int)(MaxPartBytes /
						     (ULONG)DrvParms.BytesPerSect /
						     (ULONG)DrvParms.SectPerClus);

			DBG(("SizeOK: MaxPartClus = %d\r\n",MaxPartClus));

			/* Check here again in case the picture has changed */

			if(!CheckNumTasks()) {
			    if(!DidActiveWarn) {
				if(warning(DYNFILESYS,
					   MB_YESNO | MB_ICONINFORMATION)
					   != IDYES) {
				    ActiveCancel = TRUE;
				    FFREE(FATBuf);
				    FATBuf = 0L;
				    return(FALSE);
				}
				DidActiveWarn = TRUE;
			    }
			}

			/* Align all the params, may make partition smaller. */

			k = FirstClus;	/* remember what it was */

			DBG(("Before SetOEMDOSPart: FirstClus %u, ClusCnt %u\r\n",FirstClus,ClusCnt));

			if(SetOEMDOSPart(PFileContPtr, i, &DrvParms,
					  &FirstClus, &ClusCnt, FirstDataSec,
					  MaxPartClus)) {

			    DBG(("After SetOEMDOSPart:  FirstClus %u, ClusCnt %u\r\n",FirstClus,ClusCnt));

			    /* Recalc the size based on adjusted params. */
			    FreeBlockSz = (ULONG)ClusCnt *
					(ULONG)DrvParms.BytesPerSect *
					(ULONG)DrvParms.SectPerClus;


			    FirstClusOff += FirstClus - k;
			    PartDOSFile[0] = (unsigned char)((LOBYTE(i)) + 'A');

			    if((!DOSDrive) && (DriveCount > 1)) {
				/*
				 * In scan mode, more than one PERM drive,
				 *  check this one out and keep going
				 */
				if(PrevFileCont.PFileName[0]) {
				    lstrcpy(PFileContPtr->PFileName, PartDOSFile);
				    if(GetPartSizeBytes(PFileContPtr) <=
				       GetPartSizeBytes(&PrevFileCont)) {

					PFileContPtr->PFileName[0] = '\0';
					goto SkipDrive;
				    }
				    PFileContPtr->PFileName[0] = '\0';
				}
				memcpy(&PrevFileCont,PFileContPtr,sizeof(PFileForm));
				lstrcpy(PrevFileCont.PFileName, PartDOSFile);
				PrevFirstClus = FirstClus;
				PrevFreeBlockSz = FreeBlockSz;
				PrevFirstClusOff = FirstClusOff;
				PrevClusCnt = ClusCnt;
				goto SkipDrive;
			    }
CreateIt:
			    if((!fCreate) || WIN386IsPerm || PermCorrupt) {
CantDo:
				/*
				 * If not creating done.
				 * If enhanced perm or currupt, cannot create,
				 *	done
				 */
				lstrcpy(PFileContPtr->PFileName, PartDOSFile);
				FFREE(FATBuf);
				FATBuf = 0L;
				return(TRUE);	  /* Success. */
			    }
			    /*
			     * NOTE CAREFULLY that it is ASSUMED that if
			     * we get to here fCreate is TRUE and we are
			     * NOT in a case where a valid permanent swap file
			     * exists on this drive. This means that our FAT
			     * manipulation does not have to check for conflict
			     * with an exisiting partition file.
			     *
			     * If(WIN386IsPerm || PermCorrupt) we went into the
			     * if above. If IsValidPermSwap WAS true, the
			     * partition file(s) have been deleted before
			     * calling this with fCreate TRUE.
			     */
			    if(!LockMeDown(HIWORD(FATBuf))) {
				if(MyfInteract)
				    warnspfdrv(CANTLOCKDWN,MB_OK | MB_ICONEXCLAMATION,
					       i);
				goto CantDo;
			    } else if(fWin && IsWIN386) {
				/*
				 * We re-read the FAT and check it
				 * again if Enh Mode. The reason for
				 * this is that the ReadFAT we did above
				 * was done without being locked down.
				 * we want to read again now that we
				 * are locked down to make sure
				 * we have good data.
				 */
				if(!(ReadFAT(i, FATBuf, &DrvParms))) {
				    UnLockMeDown(HIWORD(FATBuf));
				    if(MyfInteract)
					warnspfdrv(COULDNTREAD,
						   MB_OK | MB_ICONEXCLAMATION,
						   i);
				    goto CantDo;
				}
				FATPtSv = FirstClusOff;
				for (j = 0; j < ClusCnt; j++) {
				    if(*FirstClusOff++ != 0) {
					UnLockMeDown(HIWORD(FATBuf));
					if(MyfInteract) {
					    warnspfdrv(DYNFILESYSCRT3,
						       MB_OK | MB_ICONEXCLAMATION,
						       i);
					}
					goto CantDo;
				    }
				}
				FirstClusOff = FATPtSv;
			    }

			    /*
			     * Create the file.
			     * Since this is in the root dir this will not
			     * cause the FAT to change.  This is required since
			     * we have the FAT in memory.
			     */
			    if ((pDfilehand = OpenFile((LPSTR)PartDOSFile,
						       (LPOFSTRUCT)&pDfile,
						       (OF_CREATE |
							OF_READWRITE |
							OF_SHARE_EXCLUSIVE)))
						       != -1) {
				/*
				 * File created, close it and adjust things to make
				 * it big.
				 */
				_lclose(pDfilehand);
				lstrcpy(PFileContPtr->PFileName, PartDOSFile);
				/*
				 * Patch up the directory entry, set the size and
				 * location.
				 */
				if (FixPartFile(i, PartDOSFileEnt, &DrvParms,
					       FirstClus, FreeBlockSz)) {

				    /* Mark cluster #s consecutively. */
				    FirstClus++;
				    for (j = 0; j < ClusCnt-1; j++)
					*FirstClusOff++ = FirstClus++;

				    *FirstClusOff = 0xFFFF; /* End of file */

				    /*
				     * Here it is -- possible death.
				     * Gulp!  Ok, let's do it!
				     */

				    if (WriteFAT(i, FATBuf, &DrvParms)) {

					UnLockMeDown(HIWORD(FATBuf));
					FFREE(FATBuf);
					FATBuf = 0L;

					/* Tell user we were successful. */

					if(MyfInteract && fInteract) {
					    if(spMyWnd)
						boxparent = spMyWnd;
					    else
						boxparent = sphParentWnd;
					    if(!LoadString(sphInst,DOSPART,
							   (LPSTR)MsgBuf2,
							   sizeof(MsgBuf2))) {
Finnomem:
						MessageBox(boxparent,
							   (LPSTR)NoMemMsg,
							   (LPSTR)szSpart,
							   MB_OK | MB_ICONEXCLAMATION);
					    } else {
						wsprintf(MsgBuf, MsgBuf2,
							 (ULONG)(FreeBlockSz / 1024L),
							 (char)i + 'A');
						if(MessageBox(boxparent,(LPSTR)MsgBuf,
							      (LPSTR)szSpart,
							      MB_OK | MB_ICONINFORMATION) == 0)
						    goto Finnomem;
					    }
					}
					return(TRUE);	  /* Success. */
				    } else {

					/* WriteFAT failed */

					UnLockMeDown(HIWORD(FATBuf));
					if(MyfInteract)
					    warning(COULDNTMAKE,
						    MB_OK | MB_ICONINFORMATION);
					if(CrtReEnt)
					    return(FALSE);
				    }
				} else {

				    /* FixPartFile failed */

				    UnLockMeDown(HIWORD(FATBuf));
				    if(MyfInteract)
					warning(COULDNTMAKE,
						MB_OK | MB_ICONINFORMATION);
				    if(CrtReEnt)
					return(FALSE);
				}
			    } else {

				/* OpenFile to create partition file failed
				 *
				 * Note that we really don't give a hoot about
				 * the exact reason for the failure
				 */

				UnLockMeDown(HIWORD(FATBuf));
				if(MyfInteract)
				    warning(COULDNTMAKE,
					    MB_OK | MB_ICONINFORMATION);
				if(CrtReEnt)
				    return(FALSE);
			    }
			} else {

			    /* SetOEMDOSPart failed */

			    if(MyfInteract)
				warning(COULDNTMAKE,
					MB_OK | MB_ICONINFORMATION);
			}
		    } else {

			/* This disk does not have enough space. */

			if(MyfInteract)
			    warnspfdrv(INSUFGOODDISKF,
				       MB_OK | MB_ICONINFORMATION,i);
		    }
		} else {
		    /*
		     * ReadFAT failed
		     */
		    if(MyfInteract)
			warnspfdrv(COULDNTREAD,MB_OK | MB_ICONINFORMATION,i);
		}
	    }
	}

SkipDrive:
	if (FATBuf != 0L) {
	   FFREE(FATBuf);
	   FATBuf = 0L;
	}

	if(DOSDrive) {		/* if particular drive, done */
	    return(FALSE);
	}

    }
    if((!DOSDrive) && (PrevFileCont.PFileName[0])) {
	memcpy(PFileContPtr,&PrevFileCont,sizeof(PFileForm));
	if(fCreate) {
	    FirstClus = PrevFirstClus;
	    FreeBlockSz = PrevFreeBlockSz;
	    FirstClusOff = PrevFirstClusOff;
	    ClusCnt = PrevClusCnt;
	    PartDOSFile[0] = PrevFileCont.PFileName[0] &
			     (unsigned char)(~(0x20));
	    i = (WORD)(PartDOSFile[0] - (unsigned char)'A');
	    if(GetDrvParms(i,&DrvParms) == -1) {
		if(MyfInteract)
		    warnspfdrv(COULDNTREAD,MB_OK | MB_ICONINFORMATION,i);
		return(FALSE);
	    }
	    FatSize = (ULONG)DrvParms.SectPerFat;
	    if (DrvParms.TotalClus <= 4096 - 10) {
		FatSize += (FatSize + 2L) / 3L;
	    }
	    uTmp = GlobalCompact(0);
	    uTmp = FatSize * (ULONG)DrvParms.BytesPerSect;
	    if(!(FATBuf = FALLOC(uTmp))) {
		if(MyfInteract)
		    warning(NOMEM,MB_OK | MB_ICONINFORMATION);
		return(FALSE);
	    }
	    if(!(FirstDataSec = ReadFAT(i, FATBuf, &DrvParms))) {
		FFREE(FATBuf);
		FATBuf = 0L;
		if(MyfInteract)
		    warnspfdrv(COULDNTREAD,MB_OK | MB_ICONINFORMATION,i);
		return(FALSE);
	    }
	    CrtReEnt = TRUE;
	    goto CreateIt;
	}
	return(TRUE);
    }
    if(MyfInteract)
	warning(PRMSWAPNONE,MB_OK | MB_ICONINFORMATION);
    return(FALSE);	/* Failed. */
}


#define WIN386VMMSIZE	200   /* Also defined in SPART.INC. */

/*
 * Given memory size in kilobytes, return the overcommit count in bytes
 * that win386 needs.  This value is (free_mem - 386size) * 4Kbytes
 * rounded up to 4 meg.
 */
ULONG near MungeMem(WORD free_mem)
{
    ULONG ulSize;

    if(free_mem <= WIN386VMMSIZE) {
	return(0L);
    }
    free_mem -= WIN386VMMSIZE;

    /* take the size, multiply by overcommit, round to next 4MB
     */
    ulSize = 0xFFC00000L & (((ULONG)free_mem * 1024L * (ULONG)OverComVal)
			 + 0x003FFFFFL);

    /* never more than 252MB
     */
    if (ulSize > 0xFC00000L)
	ulSize = 0xFC00000L;

    return ulSize;
}

/*
 * Check for too many apps.
 */
BOOL near CheckNumTasks()
{
#ifdef UNFASHIONABLE_MESSAGES
    if(GetNumTasks() > MAX_TASKS) {
      return(FALSE);
    }
#endif
    return(TRUE);
}

/*
 * Basic INIT stuff
 */
BOOL near InitSpart(BOOL DelFlg)
{
    DWORD wOSver;
    WORD winver;
    WORD dosver;

    /*
     * Support dos 3.1 and higher, dos 4 and dos 5, nothing else!
     */
    wOSver = GetVersion();
    dosver = HIWORD(wOSver);
    winver = LOWORD(wOSver);

    /*
     * MYosmajor and minor USUALLY overlap MYosversion. But we'll set everything
     * just to make REAL sure.
     */
    MYosversion = dosver;
    MYosmajor = HIBYTE(dosver);
    MYosminor = LOBYTE(dosver);
    /*
     * The following 2 set MYwinver too.
     */
    WinVermajor = LOBYTE(winver);
    WinVerminor = HIBYTE(winver);

    if(dosver < 0x030A) {
	HourGlass(FALSE);
	warning(BADDOSVER,MB_OK | MB_ICONINFORMATION);
	return(FALSE);
    }

    if(MYwinver < 0x030A) {
	HourGlass(FALSE);
	warning(BADWINVER,MB_OK | MB_ICONINFORMATION);
	return(FALSE);
    }

    if(IsWIN386) {			 /* always false in DOS version */
	if(!GetPageFileInfo(PartSpecFile,CurTmpSwapFile,&CurTmpMaxSizeByt,
			    &CurPermMaxSizeByt,&PermCorrupt,&WIN386IsPerm,
			    &WIN386PermFast,&IsTmpSwap,&PagingOff)) {
	    HourGlass(FALSE);
	    warning(NOPAGEINFO,MB_OK | MB_ICONEXCLAMATION);
	    return(FALSE);
	}
    }

    /*
     * Warn Mr. USER about other apps if approp.
     */
    if(!CheckNumTasks()) {
	if(!fWin) {
	    return(FALSE);
	} else if((!DidActiveWarn) && fInteract) {
	    HourGlass(FALSE);
	    if(warning(DYNFILESYS,MB_YESNO | MB_ICONINFORMATION) != IDYES)
		return(FALSE);
	    DidActiveWarn = TRUE;
	    HourGlass(TRUE);
	}
    }

#if 0
    /*
     * Check for imcompatible partitioning schemes.
     */
    if(AnyRiskyPartitions()) {
	HourGlass(FALSE);
	warning(BOGUSDRIVER,MB_OK | MB_ICONINFORMATION);
	if((!fWin) || (!fInteract))
	    return(FALSE);
	else
	    BogusDrivers = TRUE;
	HourGlass(TRUE);
    }
#endif

    /*
     * Set MaxBytesExtMem, desired size of partition.
     */
    if(!DelFlg) {
	if((!fWin) || ReqPartSizeK)  /* was system.ini setting if fWin */
	    MaxBytesExtMem = ReqPartSizeK * 1024L;
	else
	    MaxBytesExtMem = SetMaxMMGRBytes();

	/* if we still don't have any report the error */

	if (!MaxBytesExtMem) {
	    HourGlass(FALSE);
	    if(warning(NO_EXT_MEMORY,MB_YESNO | MB_ICONINFORMATION) != IDYES)
		return(FALSE);
	    HourGlass(TRUE);
	    /* Assume this much memory (1Meg machine). */
	    MaxBytesExtMem = MungeMem(384);
	}
    }
    return(TRUE);
}


/*
 *  This is the main entry point.
 *
 *  hWnd - Window handle to use for parent of dialogs, may be NULL.
 *	   Will be NULL if called in "DOS mode"
 *
 *	   This is used only as the hWndParent passed to MessageBox
 *	   and DialogBox.
 *
 *  hInstance - Instance handle to use for resource loading, may not be
 *		NUL if called in "windows mode", WILL be NUL if called
 *		in "DOS mode".
 *
 *		This is used in only two different ways, the hInstance
 *		passed to LoadString, and the hInstance passed to DialogBox.
 *
 *  Interact - TRUE if windows mode to be run in interactive. FALSE
 *	       for "silent do everything default" mode (used by SETUP).
 *
 *  fCreate - TRUE if to DO the swap file thing and actually CREATE a
 *	       swapfile, FALSE if do not create, do not write in
 *	       system.ini (used by SETUP).
 *
 *  Drive - For DOS mode, drive to create permanent swap file on.
 *	    This is an UPPER CASE drive letter (A-Z).
 *
 *
 *  RSize - For DOS mode, size in K for create of permanent swap file.
 *
 *  fDelete - For DOS mode, set if this is a "delete" call.
 *
 *  delfile - if(fDelete), pointer to WFP name of SPART.PAR to delete
 *
 *  ResBytes - Bytes to "reserve", for SETUP mode.
 *
 *  ResDrv - drive letter that ResBytes applies to.
 *
 *  NOTE that in windows mode this is NOT an exported function!!!!! It
 *	 must, therefore, be called with DS set to DGROUP. In Windows
 *	 mode, this function should only be called by other routines
 *	 in the 386 Enhanced Mode control panel CPL extension.
 *
 *	 There is an EXPORT routine in SPWIN.C which is what setup
 *	 should call.
 *
 *  The return from this routine is the exit code to exit with.
 *
 *	== 0 = OK
 *	!= 0 = Problem
 *
 *	       == 1 if problem was couldn't get inited (low mem, wrong mode
 *							bad parms)
 *	       == 2  if problem was attempt to re-enter
 *	       == 3  if no perm part capable drives around Interact FALSE
 *	       == 4  if bogus partitioning schemes present Interact FALSE
 *	       == 5  if corrupt perm swap present prevented action
 *	       == 6  if a Perm swap file access error occured (perm swap
 *			seems to exist, but it could not be accesed)
 *	       == 7  if not running in valid windows environ (no WINDIR)
 *	       == 8  if no perm swap file. Were capable drives, just
 *			couldn't find a suitable one Interact FALSE
 *	       == 9  if USER selected PAGING OFF in interactive mode
 *	       == 10 if USER selected CANCEL in interactive mode
 *
 *	If == 2 || == 4 || == 8
 *	  If CurTmpMaxSizeByt != 0L this is set to tmp swap file max lim
 *	  else must compute and check default value
 *	  If CurTmpSwapFile[0] != 0 this is set to tmp swap file name
 *	  else must build default name
 *	If == 0 && PartSpecFileCont.PFileName[0] != '\0'
 *	  PartSpecFileCont contains perm partition file info
 *	else If == 0
 *	  If CurTmpMaxSizeByt != 0L this is set to tmp swap file max lim
 *	  else must compute and check default value
 *	  If CurTmpSwapFile[0] != 0 this is set to tmp swap file name
 *	  else must build default name
 *
 */
WORD FAR PASCAL SwapFile(HWND hWnd,HANDLE hInstance,BOOL Interact,BOOL fCreate,
			  unsigned char Drive, ULONG RSize, BOOL fDelete,
			  LPSTR delfile,ULONG ResBytes,unsigned char ResDrv)
{
    unsigned int i;
    char sysinibuf[30];
    unsigned int ch;
    unsigned char drvlet;
    OFSTRUCT prtfile;
    int prtfilehnd = 0;
    ULONG dwSize;
    ULONG SizeDelt;
    ULONG DeltLim;

    /*
     * ONLY ONE OF ME IS ALLOWED. It is possible to get more than one
     * of me by starting CONTROL...386-Enh then starting SETUP..Maint
     * or doing vice versa.
     */
    if(!SwapInProg)
	SwapInProg = TRUE;
    else
	return(2);

    DBG(("]]]]]]]]]]]]]]]]]]]]]]] SWAP FILE [[[[[[[[[[[[[[[[[[[[[[[[[[\r\n"));
    DBG(("Drive = %d, RSize = %ld\r\n",(unsigned)Drive,RSize));

    sphInst = hInstance;
    fInteract = Interact;
    sphParentWnd = hWnd;
    ReqDOSDrive = Drive;
    ReqPartSizeK = RSize;

    if(ResDrv) {
	ReserveBytes = ResBytes;
	ReserveDrv = ResDrv & (unsigned char)(~(0x20));
    } else {
	ReserveBytes = 0L;
	ReserveDrv = '\0';
    }

    PrevErrMd = SetErrorMode(1);
#ifdef WINAPP
    /*
     * Since we can get called multiple times on a single load, we
     * have to re-init all of these global data sorts of things.
     */
    PagingOff = FALSE;
    IsTmpSwap = FALSE;
    ActiveCancel = FALSE;
    IsWIN386 = FALSE;
    PermCorrupt = FALSE;
    WIN386IsPerm = FALSE;
    spfilehandle = 0;
    PermExistDrv = '\0';
    PartSpecFileCont.PFileName[0] = '\0';
    CurTmpSwapFile[0] = '\0';
    DidActiveWarn = FALSE;
    TmpInUseWarn = FALSE;
    ActiveCancel = FALSE;
    WIN386PermFast = FALSE;
    CurPermMaxSizeByt = 0L;
    CurTmpMaxSizeByt = 0L;
    MaxPartInterByt = 0L;
    IsValidPermSwap = FALSE;
    BogusDrivers = FALSE;
    DrvNum13Set = 0;

    if(fInteract && (!hWaitCurs)) {
	bMouse = GetSystemMetrics(SM_MOUSEPRESENT);
	hWaitCurs = LoadCursor((HANDLE)NULL,(LPSTR)IDC_WAIT);
	if(!LoadString(sphInst,NOMEM,(LPSTR)NoMemMsg,sizeof(NoMemMsg))) {
	    ExitSpart();
	    return(1);
	}
	if(!LoadString(sphInst,SWAPFNAME,(LPSTR)szSpart,sizeof(szSpart))) {
	    szSpart[0] = '\0';
	    warning(NOMEM,MB_OK | MB_ICONEXCLAMATION);
	    ExitSpart();
	    return(1);
	}
    }
    if(!WinFlags) {
	WinFlags = GetWinFlags();
	OverComVal = GetPrivateProfileInt((LPSTR)szSection,(LPSTR)szOverCom,
					  OverComVal,(LPSTR)szSystemIni);
	if(!OverComVal)
	    OverComVal = 4;
    }
    HourGlass(TRUE);
    if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szPermDrv,
			       (LPSTR)szNull,(LPSTR)sysinibuf,sizeof(sysinibuf),
			       (LPSTR)szSystemIni)) {
	if(!ReqPartSizeK) {
	    ReqDOSDrive = sysinibuf[0];
	    ReqDOSDrive &= ~(0x0020);
	    if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szPermSize,
				       (LPSTR)szNull,(LPSTR)sysinibuf,
				       sizeof(sysinibuf),(LPSTR)szSystemIni))
		ReqPartSizeK = atol(sysinibuf);
	}
	if((!ReqPartSizeK) || (ReqDOSDrive < 'A') || (ReqDOSDrive > 'Z')) {		  /* 0 setting is invalid */
	    ReqDOSDrive = '\0';
	    ReqPartSizeK = 0L;
	}
    }
    CurTmpSwapFile[0]= '\0';
    if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szTempSize,
			       (LPSTR)szNull,(LPSTR)sysinibuf,
			       sizeof(sysinibuf),(LPSTR)szSystemIni))
	CurTmpMaxSizeByt = atol(sysinibuf) * 1024L;
    else
	CurTmpMaxSizeByt = 0L;

    if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szTempName,
			       (LPSTR)szNull,(LPSTR)CurTmpSwapFile,
			       sizeof(CurTmpSwapFile),
			       (LPSTR)szSystemIni)) {
	sysinibuf[0] = CurTmpSwapFile[0];
	sysinibuf[0] &= ~(0x0020);
	if((CurTmpSwapFile[1] != ':') || (sysinibuf[0] < 'A') ||
	   (sysinibuf[0] > 'Z')) {
	    CurTmpSwapFile[0]= '\0';
	}
    }
    if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szTempDrv,
			       (LPSTR)szNull,(LPSTR)sysinibuf,
			       sizeof(sysinibuf),
			       (LPSTR)szSystemIni)) {

	sysinibuf[0] &= ~(0x0020);
	lstrcpy((LPSTR)&sysinibuf[1],(LPSTR)&TmpDOSFile[1]);
	if(fInteract && (!(CurTmpSwapFile[0]))) {
	    HourGlass(FALSE);
	    if(warning(DELTPGDRV,MB_YESNO | MB_ICONINFORMATION) == IDYES) {
		HourGlass(TRUE);
		goto FixIni;
	    }
	    HourGlass(TRUE);
	} else {
FixIni:
	    WritePrivateProfileString((LPSTR)szSection,(LPSTR)szTempDrv,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    if(!(CurTmpSwapFile[0])) {
		WritePrivateProfileString((LPSTR)szSection,(LPSTR)szTempName,
					  (LPSTR)sysinibuf,
					  (LPSTR)szSystemIni);
		lstrcpy((LPSTR)CurTmpSwapFile,(LPSTR)sysinibuf);
	    }
	}
    }
#else
    if(fInteract) {
	ExitSpart();
	return(1);
    }
    WinFlags = WF_CPU386 | WF_CPU486;
    InitDOSSpart();
    if((!fDelete) && ((!ReqPartSizeK) || (ReqDOSDrive < 'A') ||
		      (ReqDOSDrive > 'Z'))) {
	ExitSpart();
	return(1);
    }
#endif

#ifdef WINAPP
    if(CheckW386()) {
	IsWIN386 = TRUE;
    }
#else
    if(CheckW386()) {
	ExitSpart();
	return(1);
    }
#endif

    if(fWin && (!(WinFlags & WF_PMODE))) {
	ExitSpart();
	warning(PMDONLY,MB_OK | MB_ICONEXCLAMATION);
	return(1);
    }
    if(WinFlags & (WF_CPU286 | WF_CPU086 | WF_CPU186)) {
	/*
	 * In theory, this should never happen as we checked the
	 * WF_PMODE bit above.
	 */
	ExitSpart();
	warning(WRONGCPU,MB_OK | MB_ICONEXCLAMATION);
	return(1);
    }
    /*
     * Set just spart.par all by itself so we will grope around for it in
     * OpenFile
     */
    if((!fWin) && fDelete) {
	lstrcpy(PartSpecFile, delfile);
    } else {
	lstrcpy(PartSpecFile, &PartSpecFileName[1]);
    }

    /*
     * Do other common init stuff.
     */
    if(!InitSpart(fDelete)) {
	ExitSpart();
	return(1);
    }

    /*
     * Set up the drive arrays.
     */
    for (i = 0; i < 26; i++) {
	if(BogusDrivers)
	    PrmDriveArray[i] = 0;
	else
	    PrmDriveArray[i] = IsPartDrv(i,TRUE);
	TmpDriveArray[i] = IsPartDrv(i,FALSE);
    }
    if(!BogusDrivers) {
	if((!SearchOEMPart()) && ((!fWin) || (!fInteract))) {
	    ExitSpart();
	    return(3);
	}
    } else {
	if((!fWin) || (!fInteract)) {
	    ExitSpart();
	    return(4);
	}
    }

    if (AnyRiskyPartitions())
      {
	HourGlass(FALSE);
	warning(BOGUSDRIVER,MB_OK | MB_ICONINFORMATION);
	if((!fWin) || (!fInteract))
	  {
	    ExitSpart();
	    return(1);
	  }
	else
	  {
	    BogusDrivers = TRUE;
	    for (i = 0; i < 26; i++)
		PrmDriveArray[i] = 0;
	  }
	HourGlass(TRUE);
      }

    /*
     * see if partition pointer file already exists
     *
     * Note that if we are running under Enhanced mode OPENing the partition
     *	pointer file isn't a problem because PageFile.386 doesn't hold that
     *	file open. We might have trouble trying to open the actual partition
     *	file though because PageFile does hold that open.
     */
    if ((spfilehandle = OpenFile((LPSTR)PartSpecFile,(LPOFSTRUCT)&spfile,
				 (OF_READ|OF_SHARE_EXCLUSIVE))) != -1) {

	/* Copy the full file name back into PartSpecFile */

	lstrcpy(PartSpecFile,spfile.szPathName);

	if(PermCorrupt) {
	    /*
	     * In the case where PageFile detected a corrupt perm swapfile
	     *	it has already marked the file as "delete on exit". This
	     *	means we CANNOT create a new one because WIN386 will just
	     *	delete it on exit! In this case, if we are not fWin
	     *	we are just DONE. Else, what we will do
	     *	is truncate the partition file to zero length (but leave
	     *	the file around) which will allow the FAT analysis to
	     *	function properly.
	     *
	     * NOTE that we can write new SYSTEM.INI entries, but we
	     *	cannot create a new partition file in this case.
	     *
	     */
	    if((!fWin) || WIN386IsPerm) {
		ExitSpart();
		return(5);
	    }
	    if (_lread(spfilehandle,(LPSTR)&PartSpecFileCont,
		       sizeof(PartSpecFileCont)) == sizeof(PartSpecFileCont)) {
		_lclose(spfilehandle);
		spfilehandle = 0;     /* File is not open anymore. */
		if(fInteract) {
		    i = (WORD)((PartSpecFileCont.PFileName[0] & (BYTE)(~(0x0020)))
			       - (BYTE)'A');
		    HourGlass(FALSE);
		    if(warnspfdrv(CORRUPTSWAP,MB_YESNO | MB_ICONEXCLAMATION,i)
		       != IDYES) {
			ExitSpart();
			return(5);
		    }
		    HourGlass(TRUE);
		}
		/*
		 * If we get an error on this OpenFile, we will just ignore it.
		 * If somebody else has this file open in any mode we do not
		 * want to do this.
		 */
		if((prtfilehnd = OpenFile((LPSTR)PartSpecFileCont.PFileName,
					   (LPOFSTRUCT)&prtfile,
					   (OF_WRITE|OF_SHARE_DENY_NONE)))
					    != -1) {
		    /* truncate file to zero length */
		    _lwrite(prtfilehnd,(LPSTR)&PartSpecFileCont,0);
		    _lclose(prtfilehnd);
		    FlushDOS();  /* make sure this gets written NOW */
		}
		goto DoneDel;
	    } else {
		goto DoneDel;
	    }
	} else {

	    /* Is it valid? */
	    if (_lread(spfilehandle,(LPSTR)&PartSpecFileCont,
		       sizeof(PartSpecFileCont)) != sizeof(PartSpecFileCont)) {
		goto BadPart;
	    }

	    if (PartSpecFileCont.PFileVersion != PARTCURVERSION) {
		goto BadPart;
	    }

	    if(GetAttrib(PartSpecFileCont.PFileName) == 0xFFFF) {
BadPart:
		_lclose(spfilehandle);
		spfilehandle = 0;     /* File is not open anymore. */
		HourGlass(FALSE);
		warning(BADPFILE,MB_OK | MB_ICONEXCLAMATION);
		if(WIN386IsPerm) {
		    ExitSpart();
		    return(5);		 /* YIPE!!!!! */
		}
		HourGlass(TRUE);
		SetAttrib(PartSpecFile,0);
		unlink(PartSpecFile);
		FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
		goto DoneDel;
	    } else {
		_lclose(spfilehandle);
		spfilehandle = 0;     /* File is not open anymore. */
		IsValidPermSwap = TRUE;
		if(PartSpecFileCont.PFileName[1] == ':') {
		    PermExistDrv = PartSpecFileCont.PFileName[0];
		    PermExistDrv &= ~(0x0020);
		}
	    }
	}
    } else {
	/*
	 * OpenFile to open existing perm swap failed.
	 *
	 * NOTE that we opened in a SHARING mode. If we got a SHARING
	 *	violation (error 32), we DO NOT want to re-try this
	 *	open in compatibility mode. If somebody else has
	 *	this file open, we do not want to continue.
	 *
	 */
	spfilehandle = 0;
	if((spfile.nErrCode == 4) || (spfile.nErrCode == 5) ||
	   (spfile.nErrCode == 12) || (spfile.nErrCode == 32)) {
	    HourGlass(FALSE);
	    if(warning(SPNOACC,MB_YESNO | MB_DEFBUTTON2 | MB_ICONEXCLAMATION) != IDOK) {
		ExitSpart();
		return(6);
	    }
	}
DoneDel:
	/*
	 * SPART.PAR not around or was invalid, if DOS mode delete, DONE.
	 */
	if((!fWin) && fDelete) {
	    PartSpecFileCont.PFileName[0] = '\0';
	    ExitSpart();
	    return(0);
	}
	/*
	 *  Set up proper default SPART.PAR location.
	 */
	if(!(i = GetWindowsDirectory((LPSTR)PartSpecFile,
				     sizeof(PartSpecFile)))) {
	    HourGlass(FALSE);
	    warning(NOWINDIR,MB_OK | MB_ICONEXCLAMATION);
	    ExitSpart();
	    return(7);
	}

	i--;		/* point to char before NUL */
	if(PartSpecFile[i] != '\\')
	    lstrcat(PartSpecFile, PartSpecFileName);
	else
	    lstrcat(PartSpecFile, &PartSpecFileName[1]);
    }

    /*
     * PrmDriveArray contains the list of valid permanent swapfile drives
     * TmpDriveArray contains the list of valid temporary swapfile drives
     *
     * If there is currently a permanent swap file either exists or in use
     *	 IsValidPermSwap is TRUE
     *	 PartSpecFile	  contains its SPART.PAR name
     *	 PartSpecFileCont is set to contents of this SPART.PAR
     *	 PermExistDrv is set to the DOS drive the partition file is on
     *	 If this permanent swap file is "in use" WIN386IsPerm is TRUE
     *	   CurPermMaxSizeByt is size of partition
     *	   WIN386PermFast is TRUE if FastDisk is being used for paging
     *	 else
     *	   CurPermMaxSizeByt is size of partition
     * else
     *	 IsValidPermSwap is FALSE
     *	 PartSpecFile contains correct WFP name for creation of SPART.PAR
     *	 if IsTmpSwap is TRUE (IsWIN386 also TRUE)
     *	   CurTmpSwapFile contains WFP name of temp swap file in use
     *	   CurTmpMaxSizeByt is its max size bound
     *	 if PagingOff is TRUE (IsWIN386 also TRUE)
     *	   Paging is off, no tmp file or perm file in use
     */

    /*
     * If this is a DOS mode run and IsValidPermSwap is true, either
     * this is a delete, or all we need to do is"sanity check" that
     * ReqDOSDrive and ReqPartSizeK are OK.
     *
     * Shouldn't hit the second case because WIN386 will not run us in
     * that situation.
     */
    if(IsValidPermSwap && (!WIN386IsPerm))
	CurPermMaxSizeByt = GetPartSizeBytes(&PartSpecFileCont);

#ifdef WINAPP
    if (IsValidPermSwap && fSetup && !fInteract && !fCreate && !fDelete)
      {
	/* if this is the first call setup makes, and there is a valid
	 * permanant swapfile, return it regardless
	 */
	ExitSpart();
	return 0;
      }
#endif

    if(IsValidPermSwap) {
	DBG(("SwapFile: IsValidPermSwap\r\n"));
	if(fDelete && (!fWin)) {
	    SetAttrib(PartSpecFileCont.PFileName,0);
	    unlink(PartSpecFileCont.PFileName);
	    SetAttrib(PartSpecFile,0);
	    unlink(PartSpecFile);
	    FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
	    ExitSpart();
	    PartSpecFileCont.PFileName[0] = '\0';
	    return(0);
	}
	drvlet = PartSpecFileCont.PFileName[0];
	drvlet &= ~(0x0020);		/* Make sure it is upper case */
	if(ReqDOSDrive) {
	    i = (int)(ReqDOSDrive - 'A');
	    if(!PrmDriveArray[i]) {
		if(!fInteract) {
		    ExitSpart();
		    return(1);		/* to hell with you SCUM */
		} else {
		    goto PartEvalDone;
		}
	    }
	}
	if((PartSpecFileCont.PFileName[1] != ':') ||
	   (ReqDOSDrive && (ReqDOSDrive != drvlet))) {
	    goto DOSUndo;
	} else if (ReqDOSDrive && ReqPartSizeK) {
	    /*
	     * Evaluate the existing partition to see if it satisfies
	     *	the request if not interactive. If interactive, let the
	     *	user deside what to do.
	     */
	    if(fInteract)
		goto PartEvalDone;
	    dwSize = (FileSize(PartSpecFileCont.PFileName) + 1023L) / 1024L;
	    SizeDelt = labs(dwSize-ReqPartSizeK);
	    DeltLim = (ReqPartSizeK / 100L) * 5L;    /* allow a 5% error */
	    if(SizeDelt <= DeltLim) {
		/*
		 * Existing partition satisfies request (know we are !fInteract)
		 */
		RecordPermIni(fCreate,&PartSpecFileCont,0L);
		ExitSpart();
		return(0);
	    }
	} else {
	    /*
	     * ReqDOSDrive == ReqPartSizeK = 0
	     */
	    if(!fInteract) {
		DBG(("... && !fInteract... returning...\r\n"));
		RecordPermIni(fCreate,&PartSpecFileCont,0L);
		ExitSpart();
		return(0);
	    }
	    goto PartEvalDone;
	}
	/*
	 * Part content looks bad (no drive at start of PFileName) or
	 * existing partition is incorrect size.
	 */
DOSUndo:
	if((!WIN386IsPerm) && (!PermCorrupt) && fCreate) {
	    SetAttrib(PartSpecFileCont.PFileName,0);
	    unlink(PartSpecFileCont.PFileName);
	    PermExistDrv = '\0';
	    SetAttrib(PartSpecFile,0);
	    unlink(PartSpecFile);
	    FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
	} else if(fCreate) {
	    ChangePageFileInfo();
	}
	if(!(i = GetWindowsDirectory((LPSTR)PartSpecFile,
				     sizeof(PartSpecFile)))) {
	    ExitSpart();
	    return(7);
	}

	i--;		/* point to char before NUL */
	if(PartSpecFile[i] != '\\')
	    lstrcat(PartSpecFile, PartSpecFileName);
	else
	    lstrcat(PartSpecFile, &PartSpecFileName[1]);
	IsValidPermSwap = FALSE;
    }
PartEvalDone:
    if((!fWin) || (!fInteract)) {
	/*
	 * DOS or SETUP mode no perm swap around
	 */
	if(IsValidPermSwap || fDelete || WIN386IsPerm) {
	     /*
	      *  should never happen, should only be able to get here with
	      *  IsValidPermSwap, fDelete, WIN386IsPerm all being FALSE
	      */
	    ExitSpart();
	    return(1);
	}

	if(fCreate && ((spfilehandle = OpenFile((LPSTR)PartSpecFile,
					       (LPOFSTRUCT)&spfile,
					       (OF_READWRITE | OF_CREATE |
						OF_SHARE_EXCLUSIVE))) != -1)) {
	   /*
	    * Check all root directories for the existence of the spart file
	    * and let people know that it is there.  We don't want swapfiles
	    * to proliferate on multiple drive systems after multiple
	    * installations.
	    *
	    * NOTE that in this case we DO NOT actually warn the user because
	    * either we are !fWin or we are !fInteract in here.
	    */
	    for (i = 0; i < 26; i++) {
		if(PrmDriveArray[i]) {

		    PartDOSFile[0] = (unsigned char)((LOBYTE(i)) + 'A');

		    if ((prtfilehnd = OpenFile((LPSTR)PartDOSFile,
					       (LPOFSTRUCT)&prtfile,
					       (OF_READ|OF_SHARE_EXCLUSIVE)))
						!= -1) {
			_lclose(prtfilehnd);
			SetAttrib(PartDOSFile, 0);
			unlink(PartDOSFile);
		    /*
		     * Attempt to OpenFile an exisiting partition file failed.
		     * Note that if we got a sharing error we DO NOT want to
		     * retry compatibility mode. If somebody else has the file
		     * open we are very unhappy.
		     */
		    } else if((prtfile.nErrCode == 4) ||
			      (prtfile.nErrCode == 5) ||
			      (prtfile.nErrCode == 12) ||
			      (prtfile.nErrCode == 32)) {
			HourGlass(FALSE);
			warnspfdrv(CDNTCHECK,MB_OK | MB_ICONEXCLAMATION,i);
			HourGlass(TRUE);
		    }
		}
	    }
	} else if(fCreate) {
	    /*
	     * Attempt to OpenFile create new partition
	     * file failed. Note that if we got a sharing error we DO NOT
	     * want to retry compatibility mode. If somebody else has the
	     * file open we are very unhappy.
	     */
	    spfilehandle = 0;
	    ExitSpart();
	    if((spfile.nErrCode == 5) || (spfile.nErrCode == 32))
		warning(CANTCREATEACC,MB_OK | MB_ICONEXCLAMATION);
	    else
		warning(CANTCREATE,MB_OK | MB_ICONEXCLAMATION);
	    return(6);
	}

	/*
	 * Create NULL partition info
	 */
	PartSpecFileCont.PFileName[0] = '\0';
	PartSpecFileCont.DOSEndOffset = 0L;
	PartSpecFileCont.DOSStartOffset = 0L;
	PartSpecFileCont.PFileVersion = PARTCURVERSION;
	memset(&PartSpecFileCont.OEMField,0,OEM_INFO_MAX);

	/*
	 * Create NULL partition file.
	 */
	if(fCreate && spfilehandle) {
	    if (_lwrite(spfilehandle,(LPSTR)&PartSpecFileCont,
			sizeof(PartSpecFileCont)) != sizeof(PartSpecFileCont)) {
		warning(CANTWRITE,MB_OK | MB_ICONEXCLAMATION);
		clean_house();
		return(6);
	    }
	    /*
	     *	COMMIT the file
	     */
	    if (!commit(spfilehandle)) {
		warning(CANTWRITE,MB_OK | MB_ICONEXCLAMATION);
		clean_house();
		return(6);
	    }
	}
	/*
	 * Look for partitions.
	 */

	if(SearchDOSPart(&PartSpecFileCont,ReqDOSDrive,
			 ReqPartSizeK,fCreate,fInteract,(ULONG far *)NULL,
			 FALSE)) {
	    if(fCreate && spfilehandle) {
		_llseek(spfilehandle,0L,0);
		if (_lwrite(spfilehandle,(LPSTR)&PartSpecFileCont,
			    sizeof(PartSpecFileCont))
		    != sizeof(PartSpecFileCont)) {
		    warning(CANTWRITE,MB_OK | MB_ICONEXCLAMATION);
		    clean_house();
		    return(6);
		}
		if (_lclose(spfilehandle) == -1) {
		    warning(CANTWRITE,MB_OK | MB_ICONEXCLAMATION);
		    clean_house();
		    return(6);
		}
		spfilehandle = 0;
		SetAttrib(PartSpecFile, 0x0001);   /* set file as READ ONLY */
		RecordPermIni(fCreate,&PartSpecFileCont,0L);
		ChangePageFileInfo();
		FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
	    }
	    ExitSpart();
	    return(0);
	} else {
	    /* Failed to make any partitions. */
	    clean_house();
	    return(8);
	}
    } else {
	/*
	 * Windows Interactive Mode. Before starting, check for "orphaned"
	 *  permanent partition files. Exclude the drive with the valid
	 *  paerm swap file.
	 */
	if(IsValidPermSwap || PermCorrupt) {
	    if(ch = (int)(PartSpecFileCont.PFileName[0])) {
		ch &= ~(0x0020);	    /* Make sure it is upper case */
		if((ch >= (int)'A') && (ch <= (int)'Z')) {
		    ch = ch - (int)'A';
		} else {
		    ch = 63;	    /* a random number ! < 26 */
		}
	    } else {
		ch = 63;	    /* a random number ! < 26 */
	    }
	} else {
	    ch = 63;		    /* a random number ! < 26 */
	}
	for (i = 0; i < 26; i++) {
	    if(PrmDriveArray[i] && (i != ch)) {

		PartDOSFile[0] = (unsigned char)((LOBYTE(i)) + 'A');

		if ((prtfilehnd = OpenFile((LPSTR)PartDOSFile,
					   (LPOFSTRUCT)&prtfile,
					   (OF_READ|OF_SHARE_DENY_NONE)))
					  != -1) {
		    _lclose(prtfilehnd);
		    HourGlass(FALSE);
		    if(warnspfdrv(DELORPHPRM,MB_YESNO | MB_ICONEXCLAMATION,i)
			       == IDYES) {
			HourGlass(TRUE);
			SetAttrib(PartDOSFile, 0);
			unlink(PartDOSFile);
			FlushDOS(); /* As Aaron would say, MAKE BLOODY DAMN SURE!!! */
		    } else {
			HourGlass(TRUE);
		    }
		/*
		 * Attempt to OpenFile an exisiting partition file failed.
		 * Note that if we got a sharing error we DO NOT want to
		 * retry compatibility mode. If somebody else has the file
		 * open we are very unhappy.
		 */
		} else if((prtfile.nErrCode == 4) ||
			  (prtfile.nErrCode == 5) ||
			  (prtfile.nErrCode == 12) ||
			  (prtfile.nErrCode == 32)) {
		    HourGlass(FALSE);
		    warnspfdrv(CDNTCHECK,MB_OK | MB_ICONEXCLAMATION,i);
		    HourGlass(TRUE);
		}
	    }
	}
	/*
	 * Windows Interactive Mode. If no valid perm swap file, set up
	 * default.
	 */
	if(!IsValidPermSwap) {
	    /*
	     * Create NULL partition info
	     */
	    for (i = 0; i < OEM_INFO_MAX; i++) {
	       PartSpecFileCont.OEMField[i] = 0;
	    }

	    PartSpecFileCont.PFileName[0] = '\0';
	    PartSpecFileCont.DOSEndOffset = 0L;
	    PartSpecFileCont.DOSStartOffset = 0L;
	    PartSpecFileCont.PFileVersion = PARTCURVERSION;
	    /*
	     * Look for partitions. We want this call non-Interactive
	     * because we are just looking for a default set up. Also
	     * not-fCreate because we aren't ready to create yet.
	     */
	    DBG(("Look for default perm\r\n"));
	    if(!SearchDOSPart(&PartSpecFileCont,'\0',
			      0L,FALSE,FALSE,&MaxPartInterByt,FALSE)) {
		PartSpecFileCont.PFileName[0] = '\0';
		MaxPartInterByt = 0L;
	    }
	} else if(!MaxPartInterByt) {
	    if(!SearchDOSPart(&PartSpecFileCont,PermExistDrv,0L,
			      FALSE,FALSE,&MaxPartInterByt,TRUE))
		MaxPartInterByt = 0L;
	}
	/*
	 * Windows Interactive Mode. Before starting, set up proper tmp
	 *  swapfile default if not set.
	 */
	if(!(CurTmpSwapFile[0])) {
	    DBG(("Find default temp dir\r\n"));
	    i = GetWindowsDirectory((LPSTR)CurTmpSwapFile,128);
	    i--;	    /* point to char before NUL */
	    if(CurTmpSwapFile[i] != '\\')
		lstrcat(CurTmpSwapFile, (LPSTR)&TmpDOSFile[2]);
	    else
		lstrcat(CurTmpSwapFile, (LPSTR)&TmpDOSFile[3]);
	}
	CurTmpSwapFile[0] &= ~(0x0020);
	if(!CurTmpMaxSizeByt){
	    i = (unsigned int)(CurTmpSwapFile[0] - 'A');
	    CurTmpMaxSizeByt = GetDriveDefTmpMax(i);
	}
	HourGlass(FALSE);
	DBG(("About to call interactive: PartSpecFileCont.PFileName = %s, CurTmpSwapFile = %s\r\n",(LPSTR)PartSpecFileCont.PFileName,(LPSTR)CurTmpSwapFile));
	i = WinInteractive(fCreate);
	ExitSpart();
	return(i);
    }
}
