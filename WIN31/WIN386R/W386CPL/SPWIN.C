#include "winenv.h"

#define  BUILDDLL 1
#include "winnet.h"

#include "stdlib.h"
#include "memory.h"

#include "spartrc.h"
#include "cpw386.h"
#include "spart.h"
#include "spstup.h"

#define RGBSOLIDBLUE	0x00FF0000

/* Global Data
 *
 * WARNING WARNING DANGER DANGER!!!!!!! DO NOT DEFINE DATA IN HERE!!!!!
 *					       ======
 *	This is compiled -AL. The C compiler has VERY strange ideas
 *	about where DATA goes in a large model program! Define all data
 *	in the DATA segment in SP.ASM!
 */

/*
 * See SPART.C for what these things are.
 */
extern BOOL  near PermCorrupt;
extern BOOL  near fWin;
extern BOOL  near BogusDrivers;
extern BOOL  near ActiveCancel;
extern BOOL  near fInteract;
extern BOOL  near IsWIN386;
extern BOOL  near WIN386IsPerm;
extern BYTE  near PermExistDrv;
extern BOOL  near WIN386PermFast;
extern ULONG near CurPermMaxSizeByt;
extern BOOL  near IsValidPermSwap;
extern BOOL  near PagingOff;
extern BOOL  near IsTmpSwap;
extern ULONG near CurTmpMaxSizeByt;
extern unsigned char near CurTmpSwapFile[130];
extern PFileForm near PartSpecFileCont;
extern unsigned char near PartSpecFile[130];	/* full path for SPART.PAR */
extern unsigned char near PartSpecFileName[];	/* "\\spart.par" */
extern ULONG near MaxPartInterByt;
extern DWORD near WinFlags;
extern BYTE  near ReserveDrv;
extern ULONG near ReserveBytes;
extern unsigned char near PrmDriveArray[26];
extern unsigned char near TmpDriveArray[26];
extern unsigned char near Non13DriveArray[26];	/* Local hard drives removed
						 * from PrmDriveArray because
						 * they are not INT 13h drives
						 */
extern HANDLE near sphInst;
extern HWND near sphParentWnd;
extern HWND near spMyWnd;
extern unsigned char near szWin386Hlp[];
extern unsigned char near szSystemIni[];
extern unsigned char near szSection[];
extern unsigned char near szPermDrv[];
extern unsigned char near szPermSize[];
extern unsigned char near szTempDrv[];
extern unsigned char near szTempSize[];
extern unsigned char near szTempName[];
extern unsigned char near szPaging[];
extern unsigned char near szOverCom[];
extern unsigned char near szSpart[];
extern unsigned char near szNull[];
extern unsigned char near szIntl[];
extern unsigned char near szsThou[];
extern unsigned char near szTSep;
extern unsigned char near szEnableFastdisk[];
extern unsigned char near szEnableWarning[];
extern unsigned char near szOn[];
extern unsigned char near szOff[];
extern unsigned char near TmpDOSFile[];      /* "X:\\WIN386.SWP" */
extern OFSTRUCT near spfile;
extern int near spfilehandle;

/*
 * Instance handle set in library start up. See CPL.C
 */
extern HANDLE near hInst;

/*
 * Flags and values
 */
extern BOOL near f300SpartCopied;
extern BOOL near fFolded;
extern BOOL near InitDialDone;		/* True if POST WM_INITDIALOG */
extern BOOL near fSetup;		/* true if setup mode call */
extern BOOL near DlgDoCreate;		/* fCreate flag for PagingDlg */
extern ULONG near DlgSizeLim;		/* Size limit for PagingDlg */
extern BOOL near pNumChng;		/* true if user changed Size field */
extern BYTE near DlgCurTyp;		/* type in current settings */
#define CT_NONE 0			/* values for DlgCurTyp */
#define CT_TEMP 1
#define CT_PERM 2
extern BYTE near DlgCurDrv;		/* drive in current settings */
extern ULONG near DlgCurSzK;		/* size in current settings */
extern ULONG near RecommendedMaxSize;
/*
 * Arrays of values for permanent partition info on various drives.
 *  indexed by drive number (0 = A).
 */
extern PFileForm near ScanSpecFileCont[26];
extern ULONG near ScanMaxPartByt[26];

/*
 * The current selection indexes in the TYPE drop down.
 */
extern WORD near NonDrpIndx;
extern WORD near PrmDrpIndx;
extern WORD near TmpDrpIndx;

/*
 * Current colors for the drive icons
 */
extern LONG near rgbWindowColor;
extern LONG near rgbHiliteColor;

/*
 * Bitmaps for the drive ICONs
 */
extern HBITMAP near HardDrv;
extern HBITMAP near HiHardDrv;
extern HBITMAP near NetDrv;
extern HBITMAP near HiNetDrv;
/*
 * Drive bitmap dimensions
 */
extern WORD near dxDrive;	/* the actual ICON */
extern WORD near dyDrive;	/* the actual ICON */
extern WORD near dyItem;	/* max of dyDrive and dyText */
extern WORD near dyText;	/* text height for drive drop down */

/*
 * Routines in SPART.C that we call.
 */
extern void near  RecordPermIni(BOOL,PFileForm far *,ULONG);
extern void near  HourGlass(BOOL);
extern ULONG near GetDriveDefTmpMax(unsigned int);
extern int near   SearchDOSPart(PFileForm far *,unsigned char,ULONG,BOOL,
				BOOL,ULONG far *,BOOL);
extern int near   warning(int,WORD);
extern int near   warnspfchr(int,WORD,unsigned char);
extern int near   warnspfdrv(int,WORD,unsigned int);
extern ULONG near GetAdjDiskFreeBytes(int);
extern ULONG near GetPartSizeBytes(PFileForm far *);

extern WORD FAR PASCAL SwapFile(HWND,HANDLE,BOOL,BOOL,unsigned char,ULONG,
				BOOL,LPSTR,ULONG,unsigned char);

#ifdef WINAPP

char near szSect386[] = "cpwin386";
char near szIniFile[] = "control.ini";
char near szDelta[] = "PermSizeTolerance";

#ifdef DEBUG
extern void FAR PASCAL OutputDebugString(LPSTR);
void far cdecl DebugF(LPSTR msg,...)
{
    char sz[1024];

    wvsprintf(sz,msg,(LPSTR)(&msg+1));
#if 1
    OutputDebugString(sz);
#else
    MessageBox(GetActiveWindow(),sz,"Craig's Debugging Crap",0);
#endif
}
#endif

int near pascal GetFlag(LPSTR lpTag)
{
    char foo[10];

    GetPrivateProfileString(szSection,lpTag,szNull,foo,sizeof(foo),szSystemIni);
    DBG(("%s=%s\r\n",lpTag,(LPSTR)foo));
    if (!lstrcmpi(foo,"on"))
	return 1;
    if (!lstrcmpi(foo,"true"))
	return 1;
    if (!lstrcmpi(foo,"yes"))
	return 1;
    if (!lstrcmpi(foo,"1"))
	return 1;
    if (!lstrcmpi(foo,"off"))
	return 0;
    if (!lstrcmpi(foo,"no"))
	return 0;
    if (!lstrcmpi(foo,"0"))
	return 0;
    if (!lstrcmpi(foo,"false"))
	return 0;
    return -1;
}


/*
 * This routine does some checking around to see what sort of default
 * SwapFile we should set. It is assumed that if IsValidPermSwap is true,
 * SearchDOSPart has not been called, else SearchDOSPart has been called
 * with Req drv and Req size set to 0 and a reasonable default perm swap
 * setting has been obtained in *CurPrm.
 *
 * This returns TRUE if PERM setting is correct default, *CurPrm
 * contains the setting, and *CurPrmSzByt is set to the size of this
 * partition. NOTE that the size *CurPrmSzByt is set to may not match
 * the size of the partition specified at *CurPrm!
 *
 * This returns FALSE if TEMP setting is correct default, CurTmpNm
 * is set to name, and *CurTmpSzByt is set to its size.
 *
 */
BOOL near TempPermPartyTime(PFileForm far *CurPrm,ULONG far *CurPrmSzByt,
			    unsigned char far *CurTmpNm,ULONG far *CurTmpSzByt)
{
    PFileForm MyFileCont;
    ULONG MxSz;
    WORD i,j,k;
    ULONG TmpSz[26];
    ULONG uTmp = 0L;
    ULONG uTmp2;
    ULONG MMBytes;
    ULONG Delta10;
    ULONG LowLim;
    ULONG HighLim;
    WORD delta;

    /* default is 10% */
    delta = GetPrivateProfileInt(szSect386,szDelta,10,szIniFile);
    if (delta > 100)
	delta = 0;
    else if (delta > 90)
	delta = 90;
    else if (delta < 3)
	delta = 3;

    /*
     * Init frame vars and get desired part size
     */
    memset(&MyFileCont.OEMField,0,OEM_INFO_MAX);
    MyFileCont.PFileName[0] = '\0';
    MyFileCont.DOSEndOffset = 0L;
    MyFileCont.DOSStartOffset = 0L;
    MyFileCont.PFileVersion = PARTCURVERSION;
    MMBytes = SetMaxMMGRBytes();

    DBG(("TempPermPartyTime: MaxMMGRBytes = %lu\r\n",MMBytes));

    if (MMBytes < 3500000)
      {
	// never propose perm for small memory machines
	MyFileCont.PFileName[0] = 0;
	goto EvalTmpSwitch;
      }

    Delta10 = (MMBytes * (ULONG)delta) / 100L;
    HighLim = MMBytes + Delta10;
    LowLim = MMBytes - Delta10;
    /*
     * Call SearchDOSPart if not done already
     */
    if(IsValidPermSwap) {
	DBG(("TempPermPartyTime: Calling SearchDOSPart()\r\n"));
	if(!SearchDOSPart(&MyFileCont,0,0L,FALSE,FALSE,
			  &MxSz,FALSE)) {
	    MyFileCont.PFileName[0] = '\0';
	    DBG(("TempPermPartyTime: SearchDOSPart() failed\r\n"));
	}
    } else {
	memcpy(&MyFileCont,CurPrm,sizeof(PFileForm));
    }
    /*
     * If we got a perm swap, evaluate its size.
     */
    if(MyFileCont.PFileName[0]) {
	uTmp = GetPartSizeBytes(&MyFileCont);
	DBG(("TempPermPartyTime: PermSize = %lu\r\n",uTmp));

	if(f300SpartCopied || ((uTmp >= LowLim) && (uTmp <= HighLim))) {
	    /*
	     * Partition is within 10% tolerance of desired size.
	     * Or, spart.par copied from another setup... we always retain
	     * in that case because that's what the user wants.
	     */
	    DBG(("TempPermPartyTime: returning permanant swapfile...\r\n"));
	    *CurPrmSzByt = uTmp;
	    memcpy(CurPrm,&MyFileCont,sizeof(PFileForm));
	    return(TRUE);
	} else if(uTmp < LowLim) {
	    /*
	     * Partition is too small
	     */
	    goto EvalTmpSwitch;
	} else {
	    /*
	     * Partition is too big!!!!
	     */
	    DBG(("TempPermPartyTime: returning trimmed huge permanant swapfile...\r\n"));
	    *CurPrmSzByt = MMBytes;
	    return(TRUE);
	}
    }
EvalTmpSwitch:
    DBG(("TempPermPartyTime: Evaluating temporary swapfiles\r\n"));
    /*
     * Set default for TEMP on Windows drive.
     *	k = drive number of windows drive.
     */
    i = GetWindowsDirectory(CurTmpNm,
			    sizeof(CurTmpSwapFile));
    i--;	    /* point to char before NUL */
    if(*(CurTmpNm + i) != '\\')
	lstrcat(CurTmpNm, (LPSTR)&TmpDOSFile[2]);
    else
	lstrcat(CurTmpNm, (LPSTR)&TmpDOSFile[3]);
    k = (WORD)(((*CurTmpNm) & (unsigned char)(~(0x0020))) -
	       (unsigned char)'A');
    /*
     * Get the possible TEMP sizes on the TEMP capable drives
     */
    for(i = 0; i < 26; i++) {
	if(TmpDriveArray[i]) {
	    TmpSz[i] = GetDriveDefTmpMax(i);
	    DBG(("TempPermPartyTime: drive %d has %lu bytes free\r\n",i,TmpSz[i]));
	} else {
	    TmpSz[i] = 0L;
	}
    }

    /*
     * Pick drive for TEMP. Non net drive with most space
     *
     *	 if no non-net drives, set to windows drive
     */
    j = k;
    uTmp2 = 0L;
    for(i = 0; i < 26; i++) {
	if((TmpSz[i] > uTmp2) && (GetDriveType(i) != DRIVE_REMOTE)) {
	    uTmp2 = TmpSz[i];
	    j = i;
	}
    }
    i = j;

    /*
     * If no TEMP capable drives were better, stick with PERM
     */
    if((TmpSz[i] <= (uTmp + Delta10)) && MyFileCont.PFileName[0]) {
	DBG(("TempPermPartyTime: sticking with perm\r\n"));
	*CurPrmSzByt = uTmp;
	memcpy(CurPrm,&MyFileCont,sizeof(PFileForm));
	return(TRUE);
    }

    if(i != k) {
	/*
	 * Drive selected was not Windows drive. Change name.
	 */
	lstrcpy(CurTmpNm, TmpDOSFile);
	*CurTmpNm = (unsigned char)i + (unsigned char)'A';
    }
    *CurTmpSzByt = TmpSz[i];
    return(FALSE);
}

/*
 * Clean up routine for failure of Interactive PERM SWAP creation
 */
void near Intclean_house(PFileForm far *PartContPtr)
{
    if(spfilehandle) {
	_lclose(spfilehandle);
    }

    /* Get rid of swapfile. */

    if(PartContPtr->PFileName[0] != '\0') {
	SetAttrib(PartContPtr->PFileName,0);
	unlink(PartContPtr->PFileName);
    }

    /* Get rid of the specification file. */

    SetAttrib(PartSpecFile,0);
    unlink(PartSpecFile);
    spfilehandle = 0;
    PartContPtr->PFileName[0] = 0xFF;
    FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
}

/*
 * The Windows proc for the Restart Dialog
 */
WORD FAR PASCAL _loadds RestartDlg(HWND hDlg, WORD message, WORD wParam,
				  LONG lParam)
{

    switch (message) {

	case WM_COMMAND:
	    switch (wParam) {

		case IDP_RESTRT:
		case IDP_CONTIN:
		    EndDialog(hDlg,wParam);
		    return(TRUE);
		    break;

		default:
		    return(FALSE);
		    break;
	    }

	default:
	    return(FALSE);
	    break;
    }
 /*   return(TRUE);  unreachable code at the momemnt */
}

/*
 * Check for a Windows restart. Interactive mode only. Does not restart
 * if in setup mode. Setup is responsible for that.
 */
void near CheckRestart(HWND hWnd)
{
    FARPROC lpproc;
    int i;

    if(!fSetup) {

	if(lpproc = MakeProcInstance((FARPROC)RestartDlg, sphInst)) {
	    i = DialogBox(sphInst,MAKEINTRESOURCE(DLG_RESTRT),sphParentWnd,lpproc);
	    FreeProcInstance(lpproc);
	    if(i == -1)
		i = IDP_RESTRT;
	} else {
	    warning(NOMEM,MB_OK | MB_ICONINFORMATION);
	    i = IDP_RESTRT;
	}
	if(i == IDP_RESTRT)
	    ExitWindows(EW_RESTARTWINDOWS, 0);
    }
}

/*
 * Little routine to invert the bitmap for the drive pull down
 */
LONG near RgbInvertRgb(LONG rgbOld)
{
    return((LONG) RGB(GetBValue(rgbOld), GetGValue(rgbOld), GetRValue(rgbOld)));
}

/*
 * Set up a drive ICON for the drive pull down
 */
HBITMAP near LoadAlterBitmap(int id, DWORD rgbReplace, DWORD rgbInstead)
{
    LPBITMAPINFOHEADER  qbihInfo;
    HDC                 hdcScreen;
    BOOL                fFound;
    HANDLE              hresLoad;
    HANDLE              hres;
    DWORD FAR *         qlng;
    LPBYTE              qbBits;
    HANDLE		hbmp = NULL;

    hresLoad = FindResource(sphInst, MAKEINTRESOURCE(id), RT_BITMAP);
    if (hresLoad == NULL)
	return(NULL);
    hres = LoadResource(sphInst, hresLoad);
    if (hres == NULL)
	return(NULL);

    rgbReplace = RgbInvertRgb(rgbReplace);
    rgbInstead = RgbInvertRgb(rgbInstead);
    qbihInfo = (LPBITMAPINFOHEADER) LockResource(hres);
    qlng = (LPLONG)((LPSTR)(qbihInfo) + qbihInfo->biSize);

    fFound = FALSE;
    while (!fFound) {
	if (*qlng == rgbReplace) {
            fFound = TRUE;
            *qlng = (LONG) rgbInstead;
	}
        qlng++;
    }
    UnlockResource(hres);

    qbihInfo = (LPBITMAPINFOHEADER) LockResource(hres);

    /* First skip over the header structure */
    qbBits = (LPBYTE)(qbihInfo + 1);

    /* Skip the color table entries, if any */
    qbBits += (1 << (qbihInfo->biBitCount)) * sizeof(RGBQUAD);

    /* Create a color bitmap compatible with the display device */
    hdcScreen = GetDC(NULL);
    if (hdcScreen != NULL) {
        hbmp = CreateDIBitmap(hdcScreen, qbihInfo, (LONG)CBM_INIT,
			      qbBits, (LPBITMAPINFO) qbihInfo,
			      DIB_RGB_COLORS);
	ReleaseDC(NULL, hdcScreen);
    }
    UnlockResource(hres);
    FreeResource(hres);

    return(hbmp);
}

/*
 * Clean up the non-hilight bitmaps
 */
void near DeleteWindowColorBitmaps()
{
    if(HardDrv) {
	DeleteObject(HardDrv);
	HardDrv = NULL;
    }
    if(NetDrv) {
	DeleteObject(NetDrv);
	NetDrv = NULL;
    }
    rgbWindowColor = 0xFF000000L;	/* invalid RGB color */
}

/*
 * Clean up the hilight bitmaps
 */
void near DeleteHiliteColorBitmaps()
{
    if(HiHardDrv) {
	DeleteObject(HiHardDrv);
	HiHardDrv = NULL;
    }
    if(HiNetDrv) {
	DeleteObject(HiNetDrv);
	HiNetDrv = NULL;
    }
    rgbHiliteColor = 0xFF000000L;	/* invalid RGB color */
}

/*
 * Possible change to bitmap colors, or initial load of bitmaps.
 * Evaluate change and set new bit maps.
 */
BOOL near LoadSysColorBitmaps(HWND hDlg,BOOL setdrvpnt)
{
    LONG rgbNew;
    HWND hDrv;
    int  nDrvCount;
    unsigned char buf1[80];
    WORD iDrv;
    HBITMAP HiDrv;
    HBITMAP Drv;
    BOOL bChg = FALSE;

    /* System color changes must be tracked for these bitmaps. */
    /* WM_SYSCOLORCHANGE should exist in each dialogproc       */
    /* associated with a dialog that uses these bitmaps.       */

    /* If the window color has not changed and all the bitmaps exist, exit */

    rgbNew = GetSysColor(COLOR_WINDOW);
    if (rgbNew != rgbWindowColor) {
	bChg = TRUE;
	if(setdrvpnt) {
	    hDrv = GetDlgItem(hDlg,IDP_DRVCOMB);
	    nDrvCount = (int)SendMessage(hDrv, CB_GETCOUNT, 0, 0L);
	    while(nDrvCount--) {
		SendMessage(hDrv, CB_SETITEMDATA, nDrvCount, 0L);
	    }
	}
	DeleteWindowColorBitmaps();	/* Get rid of them if they exist */
	if(!(HardDrv = LoadAlterBitmap(BMPHARDDRV,RGBSOLIDBLUE,rgbNew)))
	    return(FALSE);
	if(!(NetDrv  = LoadAlterBitmap(BMPNETDRV,RGBSOLIDBLUE,rgbNew)))
	    return(FALSE);
	rgbWindowColor = rgbNew;	/* set for above test in future calls */
    }

    rgbNew = GetSysColor(COLOR_HIGHLIGHT);
    if (rgbNew != rgbHiliteColor) {
	if((!bChg) && setdrvpnt) {
	    hDrv = GetDlgItem(hDlg,IDP_DRVCOMB);
	    nDrvCount = (int)SendMessage(hDrv, CB_GETCOUNT, 0, 0L);
	    while(nDrvCount--) {
		SendMessage(hDrv, CB_SETITEMDATA, nDrvCount, 0L);
	    }
	}
	bChg = TRUE;
	DeleteHiliteColorBitmaps();	/* Get rid of them if they exist */
	if(!(HiHardDrv = LoadAlterBitmap(BMPHARDDRV, RGBSOLIDBLUE, rgbNew)))
	    return(FALSE);
	if(!(HiNetDrv = LoadAlterBitmap(BMPNETDRV, RGBSOLIDBLUE, rgbNew)))
	    return(FALSE);
	rgbHiliteColor = rgbNew;	/* set for above test in future calls */
    }
    /*
     * If we changed any bitmaps, reset the painting data in IDP_DRVCOMB
     */
    if(bChg && setdrvpnt) {
	/*
	 * KNOW hDrv set above since both bChg and setdrvpnt are true
	 */
	nDrvCount = (int)SendMessage(hDrv, CB_GETCOUNT, 0, 0L);
	while(nDrvCount--) {
	    SendMessage(hDrv, CB_GETLBTEXT, nDrvCount, (LONG)(LPSTR)buf1);
	    iDrv = (WORD)((buf1[0] & (unsigned char)(~(0x20))) - (unsigned char)'A');
	    if(GetDriveType(iDrv) == DRIVE_REMOTE) {
		HiDrv = HiNetDrv;
		Drv = NetDrv;
	    } else {
		HiDrv = HiHardDrv;
		Drv = HardDrv;
	    }
	    SendMessage(hDrv, CB_SETITEMDATA, nDrvCount, MAKELONG(HiDrv,Drv));
	}
    }
    return(TRUE);
}

/*
 * Place thousands seperators in a numeric string
 */
void near PutCommas(unsigned char far *buf)
{
    int i,j;
    unsigned char far *bptr;

    i = lstrlen(buf);
    if(i <= 3)
       return;
    j = i / 3;
    if((i % 3) == 0)
	j--;
    bptr = buf;
    bptr += (i + j);
    buf += i;
    *bptr-- = *buf--;	/* copy the nul */
    for(;j > 0; j--) {
	*bptr-- = *buf--;
	*bptr-- = *buf--;
	*bptr-- = *buf--;
	*bptr-- = szTSep;
    }
}

/*
 * Delete thousands seperators in a numeric string
 */
void near StripCommas(unsigned char far *buf)
{
    unsigned char far *bptr;

    bptr = buf;
    while(*buf != '\0') {
	if(*buf == szTSep)
	    buf++;
	*bptr++ = *buf++;
    }
    *bptr = '\0';
}

/*
 * This sets up the TYPE drop down combo with the appropriate
 * types for the indicated drive and selects the indicated
 * type as the current selection
 */
void near SetTypeList(HWND hDlg, WORD cmb, BYTE drv, WORD CurSel)
{
    unsigned char buf1[80];
    WORD iCurrentDrive;
    WORD iSel;
    WORD ThisSel;
    HWND hCmb;

    hCmb = GetDlgItem(hDlg, cmb);
    SendMessage(hCmb, CB_RESETCONTENT, 0, 0L);
    PrmDrpIndx = 0xFFFF;
    TmpDrpIndx = 0xFFFF;
    if(!drv) {
	if(!LoadString(hInst,TYPNONE,(LPSTR)buf1,sizeof(buf1)))
	    return;
	SendMessage(hCmb, CB_INSERTSTRING,0xFFFF,(LONG)(LPSTR)buf1);
	NonDrpIndx = iSel = 0;
    } else {
	iCurrentDrive = (WORD)((drv & (unsigned char)(~(0x20))) -
			       (unsigned char)'A');
	ThisSel = 0;
	if(PrmDriveArray[iCurrentDrive]) {
	    if(!LoadString(hInst,TYPPERM,(LPSTR)buf1,sizeof(buf1)))
		return;
	    SendMessage(hCmb, CB_INSERTSTRING,0xFFFF,(LONG)(LPSTR)buf1);
	    if(CurSel == 0x0004)
		iSel = ThisSel;
	    PrmDrpIndx = ThisSel;
	    ThisSel++;
	}
	if(TmpDriveArray[iCurrentDrive]) {
	    if(!LoadString(hInst,TYPTEMP,(LPSTR)buf1,sizeof(buf1)))
		return;
	    SendMessage(hCmb, CB_INSERTSTRING,0xFFFF,(LONG)(LPSTR)buf1);
	    if(CurSel == 0x0002)
		iSel = ThisSel;
	    TmpDrpIndx = ThisSel;
	    ThisSel++;
	}
	if(!LoadString(hInst,TYPNONE,(LPSTR)buf1,sizeof(buf1)))
	    return;
	SendMessage(hCmb, CB_INSERTSTRING,0xFFFF,(LONG)(LPSTR)buf1);
	NonDrpIndx = ThisSel;
	if(CurSel == 0x0001)
	    iSel = ThisSel;
    }
    SendMessage(hCmb, CB_SETCURSEL, iSel, (LONG)NULL);
}

/*
 * This initializes the DRIVE drop down combo and selects the
 * indicated drive as the current selection
 */
void near ListDrives(HWND hDlg, WORD cmb, BYTE seldrv)
{
    int  nDrvCount;
    unsigned char cBuffer[128];
    HWND hCmb;
    WORD iCurrentDrive;
    WORD iCurDrvSel = 0xFFFF;
    WORD iSel;
    HBITMAP HiDrv;
    HBITMAP Drv;

    hCmb = GetDlgItem(hDlg, cmb);

    DlgDirListComboBox(hDlg, "*.*", cmb, 0, 0xC000);

    /*
     * Delete the drives that are not valid swap drives
     */
    nDrvCount = (int)SendMessage(hCmb, CB_GETCOUNT, 0, 0L);
    while(nDrvCount--) {
	SendMessage(hCmb, CB_GETLBTEXT, nDrvCount, (LONG)(LPSTR)cBuffer);
	iCurrentDrive = (int)((cBuffer[2] & (unsigned char)(~(0x20))) -
			      (unsigned char)'A');

	if((!(PrmDriveArray[iCurrentDrive])) &&
	   (!(TmpDriveArray[iCurrentDrive]))) {
	    SendMessage(hCmb, CB_DELETESTRING, nDrvCount, 0L);
	}
    }
    /*
     * Change the name appropriately
     */
    nDrvCount = (int) SendMessage(hCmb, CB_GETCOUNT, 0, 0L);
    while(nDrvCount--) {
	SendMessage(hCmb, CB_GETLBTEXT, nDrvCount, (LONG)(LPSTR)cBuffer);
	cBuffer[0] = cBuffer[2] & (unsigned char)(~(0x20));
	cBuffer[1] = ':';
	SendMessage(hCmb, CB_DELETESTRING, nDrvCount, 0L);
	iCurrentDrive = (WORD)(cBuffer[0] - (unsigned char)'A');
	if(cBuffer[0] == seldrv)
	    iCurDrvSel = nDrvCount;
	if(GetDriveType(iCurrentDrive) == DRIVE_REMOTE) {
	    /*
	     * We excluded CD-ROM drives above, so we don't have to worry
	     *	 about them here.
	     */
	    iSel = 64;
	    cBuffer[2] = '\0';
	    cBuffer[3] = '\0';
	    /*
	     * The following is NOT checked for an error. The reason
	     *	 is stuff like disconnected drives. A disconnected drive
	     *	 will return an error on this call, but it will usually
	     *	 auto-re-connect when you touch it.
	     */
	    WNetGetConnection((LPSTR)cBuffer, (LPSTR)&cBuffer[3],
			      (LPWORD)&iSel);
	    cBuffer[2] = ' ';
	    HiDrv = HiNetDrv;
	    Drv = NetDrv;
	} else {
	    cBuffer[2] = ' ';
	    GetVolumeLabel(iCurrentDrive, (LPSTR)&cBuffer[3]);
	    HiDrv = HiHardDrv;
	    Drv = HardDrv;
	}
	AnsiLower((LPSTR)cBuffer);
	SendMessage(hCmb, CB_INSERTSTRING, nDrvCount, (LONG)(LPSTR)cBuffer);
	SendMessage(hCmb, CB_SETITEMDATA, nDrvCount, MAKELONG(HiDrv,Drv));
    }
    SendMessage(hCmb, CB_SETCURSEL, iCurDrvSel, (LONG)NULL);
}


/*
 *  Set the settings field for PERManent type. This will also
 *  initialize the drive list and type list if setlist is TRUE.
 */
BOOL near SettingsPerm(HWND hDlg,unsigned char far *kbbuf,
		       unsigned char curdrv,ULONG cursz,ULONG limsz,
		       BOOL setlist)
{
    unsigned char buf1[80];

    RecommendedMaxSize = cursz;

    if(!LoadString(hInst,PERMSETSZ,(LPSTR)buf1,sizeof(buf1)))
	return(FALSE);
    SetDlgItemText(hDlg,IDP_STSZ,buf1);
    if(!LoadString(hInst,PERMMAXSZ,(LPSTR)buf1,sizeof(buf1)))
	return(FALSE);
    SetDlgItemText(hDlg,IDP_ST1,buf1);
    if(!LoadString(hInst,PERMRECSZ,(LPSTR)buf1,sizeof(buf1)))
	return(FALSE);
    SetDlgItemText(hDlg,IDP_ST2,buf1);
    SetDlgItemText(hDlg,IDP_KB1,kbbuf);
    SetDlgItemText(hDlg,IDP_KB2,kbbuf);
    ultoa((cursz / 1024L),buf1,10);
    SetDlgItemText(hDlg,IDP_EDITSZ,buf1);
    PutCommas(buf1);
    SetDlgItemText(hDlg,IDP_SZ2,buf1);
    ultoa((limsz / 1024L),buf1,10);
    PutCommas(buf1);
    SetDlgItemText(hDlg,IDP_SZ1,buf1);
    EnableWindow(GetDlgItem(hDlg,IDP_STSZ),TRUE);
    EnableWindow(GetDlgItem(hDlg,IDP_EDITSZ),TRUE);
    EnableWindow(GetDlgItem(hDlg,IDP_SZKB),TRUE);
    if(setlist) {
	ListDrives(hDlg,IDP_DRVCOMB,curdrv);
	SetTypeList(hDlg,IDP_TYPCOMB,curdrv,0x0004);
    }
    return(TRUE);
}

/*
 *  Set the settings field for TEMPorary type. This will also
 *  initialize the drive list and type list if setlist is TRUE.
 */
BOOL near SettingsTemp(HWND hDlg,unsigned char far *kbbuf,
		       unsigned char curdrv,ULONG cursz,BOOL setlist)
{
    unsigned char buf1[80];

    RecommendedMaxSize = cursz;

    if(!LoadString(hInst,TEMPSETSZ,(LPSTR)buf1,sizeof(buf1)))
	return(FALSE);
    SetDlgItemText(hDlg,IDP_STSZ,buf1);
    if(!LoadString(hInst,TEMPRECMAXSZ,(LPSTR)buf1,sizeof(buf1)))
	return(FALSE);
    SetDlgItemText(hDlg,IDP_ST1,buf1);
    SetDlgItemText(hDlg,IDP_KB1,kbbuf);
    SetDlgItemText(hDlg,IDP_ST2,szNull);
    SetDlgItemText(hDlg,IDP_SZ2,szNull);
    SetDlgItemText(hDlg,IDP_KB2,szNull);
    ultoa((cursz / 1024L),buf1,10);
    SetDlgItemText(hDlg,IDP_EDITSZ,buf1);
    PutCommas(buf1);
    SetDlgItemText(hDlg,IDP_SZ1,buf1);
    EnableWindow(GetDlgItem(hDlg,IDP_STSZ),TRUE);
    EnableWindow(GetDlgItem(hDlg,IDP_EDITSZ),TRUE);
    EnableWindow(GetDlgItem(hDlg,IDP_SZKB),TRUE);
    if(setlist) {
	ListDrives(hDlg,IDP_DRVCOMB,curdrv);
	SetTypeList(hDlg,IDP_TYPCOMB,curdrv,0x0002);
    }
    return(TRUE);
}

/*
 *  Set the settings field for NONE type. This will also
 *  initialize the drive list and type list if setlist is TRUE.
 *  If curdrv is NULL, the drive list will be NULL and only the
 *  NONE type selection will be enabled.
 */
BOOL near SettingsNone(HWND hDlg,unsigned char curdrv,BOOL setlist)
{
    unsigned char buf1[80];

    RecommendedMaxSize = 0L;

    if(!LoadString(hInst,TEMPSETSZ,(LPSTR)buf1,sizeof(buf1)))
	return(FALSE);
    SetDlgItemText(hDlg,IDP_STSZ,buf1);
    SetDlgItemText(hDlg,IDP_EDITSZ,szNull);
    SetDlgItemText(hDlg,IDP_ST1,szNull);
    SetDlgItemText(hDlg,IDP_SZ1,szNull);
    SetDlgItemText(hDlg,IDP_KB1,szNull);
    SetDlgItemText(hDlg,IDP_ST2,szNull);
    SetDlgItemText(hDlg,IDP_SZ2,szNull);
    SetDlgItemText(hDlg,IDP_KB2,szNull);

    if (GetFocus() == GetDlgItem(hDlg,IDP_EDITSZ))
	SetFocus(GetDlgItem(hDlg,IDOK));

    EnableWindow(GetDlgItem(hDlg,IDP_STSZ),FALSE);
    EnableWindow(GetDlgItem(hDlg,IDP_EDITSZ),FALSE);
    EnableWindow(GetDlgItem(hDlg,IDP_SZKB),FALSE);
    if(setlist) {
	if(curdrv)
	    ListDrives(hDlg,IDP_DRVCOMB,curdrv);
	else
	    SendMessage(GetDlgItem(hDlg,IDP_DRVCOMB), CB_RESETCONTENT, 0, 0L);
	SetTypeList(hDlg,IDP_TYPCOMB,curdrv,0x0001);
    }
    return(TRUE);
}

/*
 * This is the paint routine for the owner draw drive pull down.
 */
WORD near MyDrawItem(HWND hDlg,WORD wParam,LPDRAWITEMSTRUCT lpdis)
{
    HDC hdcList;
    HWND hDrv;
    RECT rectHilite;
    char szText[80];
    HDC hdcMemory;
    int nBack;
    int nText;
    LONG rgbBack;
    LONG rgbText;
    LONG rgbOldBack;
    LONG rgbOldText;
    DWORD hBothBmps;
    HBITMAP hPntb;
    BOOL bSel;

    if(lpdis->CtlID != IDP_DRVCOMB)
	return(FALSE);

    /*
     * Init stuff for the drawing
     */
    hdcList = lpdis->hDC;
    hDrv = GetDlgItem(hDlg,IDP_DRVCOMB);

    nText = (int)SendMessage(hDrv,CB_GETLBTEXT,
			     lpdis->itemID,(LONG)(LPSTR)szText);

    if(nText < 0) {
	return((WORD)DefWindowProc(hDlg, WM_DRAWITEM, wParam, (LONG)lpdis));
    }
    AnsiLower((LPSTR)szText);

    CopyRect((LPRECT)&rectHilite, (LPRECT)&lpdis->rcItem);
    rectHilite.bottom = rectHilite.top + dyItem;

    if ((bSel = (lpdis->itemState & (ODS_SELECTED | ODS_FOCUS)))
				    == (ODS_SELECTED | ODS_FOCUS)) {

      nBack = COLOR_HIGHLIGHT;
      nText = COLOR_HIGHLIGHTTEXT;
    } else {
      nBack = COLOR_WINDOW;
      nText = COLOR_WINDOWTEXT;
    }
    rgbOldBack = SetBkColor(hdcList, rgbBack = GetSysColor(nBack));
    rgbOldText = SetTextColor(hdcList, rgbText = GetSysColor(nText));

    hdcMemory = CreateCompatibleDC(hdcList);

    hBothBmps = (DWORD)SendMessage(hDrv,CB_GETITEMDATA,lpdis->itemID,0L);

    if(bSel)
	hPntb = (HBITMAP)(LOWORD(hBothBmps));
    else
	hPntb = (HBITMAP)(HIWORD(hBothBmps));

    if(hPntb && hdcMemory)
	SelectObject(hdcMemory,hPntb);
    /*
     * Draw the text
     */
    ExtTextOut(hdcList, rectHilite.left+4+dxDrive + 4,
	       rectHilite.top + (dyItem - dyText)/2, ETO_OPAQUE | ETO_CLIPPED,
	       (LPRECT) &rectHilite, (LPSTR) szText, lstrlen((LPSTR) szText),
	       NULL);

    /*
     * Draw the drive ICON.
     */
    if(hPntb && hdcMemory)
	BitBlt(hdcList, rectHilite.left+4,
	       rectHilite.top + (dyItem - dyDrive)/2,
	       dxDrive, dyDrive, hdcMemory, 0, 0, SRCCOPY);

    if(hdcMemory)
	DeleteDC(hdcMemory);

    SetTextColor(hdcList, rgbOldText);
    SetBkColor(hdcList, rgbOldBack);

    /*
     * Draw the focus rect if approp.
     */
    if(lpdis->itemState & ODS_FOCUS)
	DrawFocusRect(hdcList, (LPRECT)&lpdis->rcItem);
    return(TRUE);
}

void near pascal EnableDlgItem(HWND hwnd, WORD id, BOOL fEnable)
{
   if (hwnd = GetDlgItem(hwnd,id))
       EnableWindow(hwnd,fEnable);
}

/* fold the dialog out when change is pressed or in setup mode
 */

WORD near FoldOut(HWND hDlg)
{
    PFileForm MyFileCont;
    ULONG cursz = 0L;
    ULONG MyPrmMaxSzByt;
    ULONG MyTmpMaxSzByt;
    ULONG uTmp;
    ULONG freesz = 0L;
    WORD i;
    HWND hEsz;
    BYTE settyp;
    unsigned char buf1[80];
    unsigned char kbbuf[10];
    BYTE MyCurTmp[256];
    unsigned char curdrv = '\0';
    RECT rc;
    HWND hwndBottom;

    if (f300SpartCopied)
      {
	if(!LoadString(hInst,SWAPFNAME,(LPSTR)buf1,sizeof(buf1)))
	    MyCurTmp[0] = '\0';
	if(!LoadString(hInst,SWAP300WARN,(LPSTR)MyCurTmp,sizeof(MyCurTmp)))
	    goto NoMem;
	i = MessageBox(hDlg,(LPSTR)MyCurTmp,(LPSTR)buf1,MB_OKCANCEL|MB_ICONEXCLAMATION);
	if (i == IDCANCEL)
	    return FALSE;
	else if (i == -1)
	    goto NoMem;
      }

    fFolded = TRUE;

    HourGlass(TRUE);

    if(!LoadString(hInst,KILOSTR,(LPSTR)&kbbuf[1],sizeof(kbbuf)-1))
	goto noMem3;

    kbbuf[0] = ' ';

    hwndBottom = GetDlgItem(hDlg,IDP_FASTDISK);

    i = GetFlag(szEnableFastdisk);

    if (i == -1)
      {
	/* fastdisk not enabled... use the group as the bottom of the
	 * dialog and get rid of the checkbox...
	 */
	DestroyWindow(hwndBottom);
	hwndBottom = GetDlgItem(hDlg,IDP_NEWGROUP);
      }
    else
      {
	/* enable the control and set its initial state
	 */
	EnableDlgItem(hDlg,IDP_FASTDISK,TRUE);
	CheckDlgButton(hDlg,IDP_FASTDISK,i);
      }

    GetWindowRect(hwndBottom,&rc);
    i = rc.bottom;
    GetWindowRect(GetDlgItem(hDlg,IDP_STSZ),&rc);
    i += rc.bottom - rc.top;
    GetWindowRect(hDlg,&rc);
    rc.bottom = i;
    i = GetSystemMetrics(SM_CYSCREEN);
    if (rc.bottom > i)
	OffsetRect(&rc,0,i - rc.bottom);
    SetWindowPos(hDlg, NULL,
		 rc.left, rc.top,
		 rc.right - rc.left,
		 rc.bottom - rc.top,
		 SWP_NOZORDER);

    memcpy(&MyFileCont,&PartSpecFileCont,sizeof(PFileForm));
    lstrcpy(MyCurTmp,CurTmpSwapFile);
    MyTmpMaxSzByt = CurTmpMaxSizeByt;
    MyPrmMaxSzByt = CurPermMaxSizeByt;

    EnableDlgItem(hDlg,IDP_EDITSZ,TRUE);
    EnableDlgItem(hDlg,IDP_DRVCOMB,TRUE);
    EnableDlgItem(hDlg,IDP_TYPCOMB,TRUE);
    EnableDlgItem(hDlg,IDP_CHANGE,FALSE);

    /* OK is really Change in setup mode and is in the bottom half, so
     * enable and hilite these things when we fold out
     */
    EnableDlgItem(hDlg,IDOK,TRUE);
    SendMessage(hDlg,DM_SETDEFID,IDOK,0L);

    /* cancel reads continue in setup; change it to No Change
     */
    if (fSetup && LoadString(hInst,NOCHANGE,buf1,sizeof(buf1)))
	SetDlgItemText(hDlg,IDCANCEL,buf1);

    /*
     * Set the stuff in the ScanSpecFileCont
     */
    if(!TempPermPartyTime(&MyFileCont,&MyPrmMaxSzByt,MyCurTmp,
			  &MyTmpMaxSzByt)) {
	MyFileCont.PFileName[0] = '\0';
    }
    if(MyFileCont.PFileName[0] != '\0') {
	curdrv = MyFileCont.PFileName[0] & (unsigned char)(~(0x0020));
	i = (int)(curdrv - (unsigned char)'A');
	if(ScanMaxPartByt[i] == 0xFFFFFFFFL) {
	    if(!SearchDOSPart(&MyFileCont,curdrv,0L,
			      FALSE,FALSE,&ScanMaxPartByt[i],TRUE)) {
		if(ActiveCancel) {
		    spMyWnd = 0;
		    EndDialog(hDlg,10);
		}
		ScanMaxPartByt[i] = 0L;
	    }
	}
	memcpy(&ScanSpecFileCont[i],&MyFileCont,
	       sizeof(PFileForm));
    }

    /*
     * Set the Settings fields.
     */
    if(MyFileCont.PFileName[0] != '\0') {
	curdrv = MyFileCont.PFileName[0] & (unsigned char)(~(0x0020));
	cursz = MyPrmMaxSzByt;
	/*
	 * Check the 2% limit on this relative to current setting (if perm).
	 * if it is different, but within 2%, set it to current size to
	 * prevent a bogus "change".
	 */
	freesz = cursz / 1024L;
	i = (int)(curdrv - (unsigned char)'A');
	if((DlgCurTyp == CT_PERM) && (DlgCurDrv == curdrv) &&
	   (DlgCurSzK != freesz)) {

	    uTmp = labs(DlgCurSzK - freesz) * 100L;
	    if (freesz != 0L)
		uTmp = uTmp / freesz;
	    else
		uTmp = 0L;
	    if(uTmp <= 2L) {
		cursz = DlgCurSzK * 1024L;
	    }
	}
	i = (int)(curdrv - (unsigned char)'A');
	DlgSizeLim = ScanMaxPartByt[i];
	if(!SettingsPerm(hDlg,&kbbuf[1],curdrv,cursz,DlgSizeLim,TRUE))
	    goto noMem3;
	settyp = CT_PERM;
	hEsz = GetDlgItem(hDlg,IDP_EDITSZ);
	SetFocus(hEsz);  /* Give focus to this guy */
	SendMessage(hEsz,EM_SETSEL,0,MAKELONG(0,0x7FFF));
    } else if(MyCurTmp[0] && MyTmpMaxSzByt) {
	curdrv = MyCurTmp[0] & (unsigned char)(~(0x0020));
	cursz = MyTmpMaxSzByt;
	DlgSizeLim = GetAdjDiskFreeBytes((int)(curdrv - 'A'));
	if(cursz > DlgSizeLim) {
	   cursz = DlgSizeLim;
	}
	if(!SettingsTemp(hDlg,&kbbuf[1],curdrv,cursz,TRUE))
	    goto noMem3;
	settyp = CT_TEMP;
	hEsz = GetDlgItem(hDlg,IDP_EDITSZ);
	SetFocus(hEsz); /* Give focus to this guy */
	SendMessage(hEsz,EM_SETSEL,0,MAKELONG(0,0x7FFF));
    } else {
	curdrv = '\0';
	for(i = 0;i < 26;i++) {
	    if(PrmDriveArray[i]) {
		curdrv = (unsigned char)i + (unsigned char)'A';
		break;
	    } else if((TmpDriveArray[i]) && (!curdrv)) {
		curdrv = (unsigned char)i + (unsigned char)'A';
	    }
	}
	if(!curdrv)
	    warning(SWAPNONE,MB_OK | MB_ICONINFORMATION);
	if(!SettingsNone(hDlg,curdrv,TRUE))
	    goto noMem3;
	settyp = CT_NONE;
	hEsz = GetDlgItem(hDlg,IDP_DRVCOMB);
	SetFocus(hEsz); /* Give focus to this guy */
	SendMessage(hEsz,EM_SETSEL,0,MAKELONG(0,0x7FFF));
    }
    if(curdrv) {
	freesz = GetAdjDiskFreeBytes((int)(curdrv - 'A'));
	ultoa((freesz / 1024L),buf1,10);
	PutCommas(buf1);
	SetDlgItemText(hDlg,IDP_FREESPC,buf1);
    } else {
	DlgSizeLim = 0L;
	SetDlgItemText(hDlg,IDP_FREESPC,"0");
    }
    pNumChng = FALSE;
    cursz = cursz / 1024L;
    if((DlgCurTyp != settyp) || (DlgCurDrv != curdrv)) {
	ShowWindow(hDlg,SW_SHOW);
	UpdateWindow(hDlg);
	PostMessage(hDlg,WM_USER+100,0,0L);
    } else if((settyp != CT_NONE) && (DlgCurSzK != cursz)) {
	if(settyp == CT_TEMP) {
	    ShowWindow(hDlg,SW_SHOW);
	    UpdateWindow(hDlg);
	    PostMessage(hDlg,WM_USER+100,0,0L);
	} else {
	    uTmp = labs(DlgCurSzK - cursz) * 100L;
	    uTmp = uTmp / cursz;
	    if(uTmp > 2L) {
		ShowWindow(hDlg,SW_SHOW);
		UpdateWindow(hDlg);
		PostMessage(hDlg,WM_USER+100,0,0L);
	    }
	}
    }
    InitDialDone = TRUE;
    HourGlass(FALSE);
    return(FALSE);     /* Do not set focus, we already did */

noMem3:
    HourGlass(FALSE);
NoMem:
    spMyWnd = 0;
    warning(NOMEM,MB_OK | MB_ICONINFORMATION);
    EndDialog(hDlg,1);
    return(TRUE);
}

/*
 * Handle the WM_INITDIALOG message for the paging dialog.
 * This is a separate routine to reduce stack size in the
 * windows proc.
 */
WORD near DoInitDial(HWND hDlg)
{

    PFileForm MyFileCont;
    ULONG cursz = 0L;
    ULONG MyPrmMaxSzByt;
    ULONG MyTmpMaxSzByt;
    ULONG uTmp;
    ULONG freesz = 0L;
    WORD i;
    unsigned char buf1[80];
    unsigned char buf2[80];
    unsigned char drvbuf[8];
    unsigned char kbbuf[10];
    BYTE MyCurTmp[128];
    unsigned char curdrv = '\0';

    /*
     * Init frame and global vars
     */
    memcpy(&MyFileCont,&PartSpecFileCont,sizeof(PFileForm));
    lstrcpy(MyCurTmp,CurTmpSwapFile);
    MyTmpMaxSzByt = CurTmpMaxSizeByt;
    MyPrmMaxSzByt = CurPermMaxSizeByt;
    pNumChng = FALSE;
    DlgSizeLim = 0L;
    if(GetProfileString((LPSTR)szIntl,(LPSTR)szsThou,
		       (LPSTR)szNull,(LPSTR)buf1,2))
	if(buf1[0])
	    szTSep = buf1[0];
    spMyWnd = hDlg;
    if(!LoadString(hInst,KILOSTR,(LPSTR)&kbbuf[1],sizeof(kbbuf)-1))
	goto noMem3;

    kbbuf[0] = ' ';

    for(i = 0;i < 26;i++) {
	ScanMaxPartByt[i] = 0xFFFFFFFFL;
	memset(&ScanSpecFileCont[i].OEMField,0,OEM_INFO_MAX);
	ScanSpecFileCont[i].PFileName[0] = 0xFF;
	ScanSpecFileCont[i].DOSEndOffset = 0L;
	ScanSpecFileCont[i].DOSStartOffset = 0L;
	ScanSpecFileCont[i].PFileVersion = PARTCURVERSION;
    }
    /*
     * Turn off "scroll select" mode and allow "pull down"
     * select only. This is because changing the selection
     * is often very time consuming and we only want the
     * user to get hit after he has made up his mind which
     * selection he really wants.
     */
    SendMessage(GetDlgItem(hDlg,IDP_TYPCOMB),CB_SETEXTENDEDUI,1,0L);
    SendMessage(GetDlgItem(hDlg,IDP_DRVCOMB),CB_SETEXTENDEDUI,1,0L);

    /*
     * Set the CURRENT Settings Fields. If info not already
     * set, determine it.
     */
    if(IsWIN386 && PagingOff) {
	DBG(("InitDialog: Paging off\r\n"));
	if(!LoadString(hInst,TYPNONE,(LPSTR)buf1,sizeof(buf1)))
	    goto noMem3;
	drvbuf[0] = '\0';
	cursz = 0L;
	DlgCurTyp = CT_NONE;
    } else if((IsValidPermSwap ||
	       (PartSpecFileCont.PFileName[0] != '\0')) &&
	      (!IsTmpSwap)) {
	DBG(("InitDialog: Permanant Swapfile\r\n"));
	cursz = GetPartSizeBytes(&PartSpecFileCont);
	if(!fSetup && (!WIN386IsPerm) && CurTmpSwapFile[0]) {
	     if(CurTmpMaxSizeByt > cursz) {
		 if(!cursz)
		     goto CtypTmp;
		uTmp = (CurTmpMaxSizeByt - cursz) * 100L;
		uTmp = uTmp / cursz;
		if(uTmp > 2L)
		    goto CtypTmp;
	    }
	}
	DlgCurDrv = PartSpecFileCont.PFileName[0] & (unsigned char)(~(0x0020));
	DlgCurTyp = CT_PERM;
	DlgCurSzK = cursz / 1024L;
	if(!LoadString(hInst,TYPPERM,(LPSTR)buf1,sizeof(buf1)))
	    goto noMem3;
	if(IsWIN386) {
	    if(WIN386PermFast) {
		if(!LoadString(hInst,USEFAST,(LPSTR)buf2,sizeof(buf2)))
		    goto noMem3;
	    } else {
		if(!LoadString(hInst,USEBIOS,(LPSTR)buf2,sizeof(buf2)))
		    goto noMem3;
	    }
	    lstrcat(buf1,buf2);
	}
	drvbuf[0] = PartSpecFileCont.PFileName[0];
    } else if(CurTmpSwapFile[0]) {
CtypTmp:
	DBG(("InitDialog: TempSwapfile\r\n"));
	DlgCurTyp = CT_TEMP;
	DlgCurDrv = CurTmpSwapFile[0] & (unsigned char)(~(0x0020));
	if(!LoadString(hInst,TYPTEMP,(LPSTR)buf1,sizeof(buf1)))
	    goto noMem3;
	if(!LoadString(hInst,USEDOS,(LPSTR)buf2,sizeof(buf2)))
	    goto noMem3;
	lstrcat(buf1,buf2);
	drvbuf[0] = CurTmpSwapFile[0] & (unsigned char)(~(0x0020));
	DBG(("CurTmpMaxSizeByt = %lu\r\n",CurTmpMaxSizeByt));
	cursz = CurTmpMaxSizeByt;
	DlgCurSzK = cursz / 1024L;
    } else {
	DBG(("InitDialog: No Swapfile\r\n"));
	if(!LoadString(hInst,TYPNONE,(LPSTR)buf1,sizeof(buf1)))
	    goto noMem3;
	drvbuf[0] = '\0';
	DlgCurTyp = CT_NONE;
	cursz = 0L;
    }
    SetDlgItemText(hDlg,IDP_CSTYP,buf1);
    drvbuf[1] = ':';
    drvbuf[2] = '\0';
    SetDlgItemText(hDlg,IDP_CSDRV,drvbuf);
    ultoa((cursz / 1024L),buf2,10);
    PutCommas(buf2);
    lstrcat(buf2,kbbuf);
    SetDlgItemText(hDlg,IDP_CSSZ,buf2);

    EnableDlgItem(hDlg,IDP_EDITSZ,FALSE);
    EnableDlgItem(hDlg,IDP_DRVCOMB,FALSE);
    EnableDlgItem(hDlg,IDP_TYPCOMB,FALSE);
    EnableDlgItem(hDlg,IDP_CHANGE,TRUE);
    EnableDlgItem(hDlg,IDP_FASTDISK,FALSE);

    /* in setup, the ok button is the "Change" button in the bottom half,
     * so disable it
     */
    if (fSetup)
	EnableDlgItem(hDlg,IDOK,FALSE);

    fFolded = FALSE;
    InitDialDone = TRUE;
    return TRUE;

noMem3:
    spMyWnd = 0;
    warning(NOMEM,MB_OK | MB_ICONINFORMATION);
    EndDialog(hDlg,1);
    return(TRUE);
}

/*
 *
 * The main Windows proc for the Virtual Memory Dialog.
 *
 */
WORD FAR PASCAL _loadds PagingDlg(HWND hDlg, WORD message, WORD wParam,
				  LONG lParam)
{
    unsigned char buf1[80];
    unsigned char kbbuf[10];
    unsigned char curdrv = '\0';
    HWND hSel;
    HWND hDrv;
    HWND hEsz;
    ULONG cursz = 0L;
    ULONG prvsz = 0L;
    ULONG uTmp;
    ULONG freesz = 0L;
    WORD i;
    WORD j;
    WORD k;
    BOOL result;
    BITMAP bmp;
    HDC hDC;
    TEXTMETRIC TM;
    HANDLE hFont;
    LPMEASUREITEMSTRUCT mis;
    BOOL fCheckRestart;

    switch (message) {

	case WM_USER+100:
#ifdef UNFASHIONABLE_MESSAGES
	    warning(INITISCHNG,MB_OK | MB_ICONINFORMATION);
#endif
	    break;

	case WM_DRAWITEM:
	    return(MyDrawItem(hDlg, wParam, (LPDRAWITEMSTRUCT)lParam));
	    break;

	case WM_COMMAND:
	    switch (wParam) {

		case IDCANCEL:
		    spMyWnd = 0;
		    EndDialog(hDlg,10);
		    break;

		case IDP_CHANGE:
		    FoldOut(hDlg);
		    break;

		case IDP_FASTDISK:
		    CheckDlgButton(hDlg,IDP_FASTDISK,
			    ! IsDlgButtonChecked(hDlg,IDP_FASTDISK));
		    break;

		/*
		 * Set up data, and dismiss the dialog if approp.
		 */
		case IDOK:
		    if (!fFolded)
		      {
			spMyWnd = 0;
			EndDialog(hDlg,10);
			break;
		      }

		    fCheckRestart = FALSE;

		    DBG(("IDOK when folded out:\r\n"));
		    DBG(("DlgSizLim: %ld\r\n",DlgSizeLim));

		    hDrv = GetDlgItem(hDlg,IDP_DRVCOMB);
		    hSel = GetDlgItem(hDlg,IDP_TYPCOMB);
		    /*
		     * Get the selected drive
		     */
		    i = (int)SendMessage(hDrv, CB_GETCURSEL, 0, 0L);
		    SendMessage(hDrv,CB_GETLBTEXT,i,(LONG)(LPSTR)buf1);
		    curdrv = buf1[0] & (unsigned char)(~(0x0020));
		    j = (int)(curdrv - (unsigned char)'A');
		    /*
		     * Get the selected type
		     */
		    i = (int)SendMessage(hSel, CB_GETCURSEL, 0, 0L);
		    /*
		     * Get the selected size and check it for 0 which == None
		     */
		    if((i == PrmDrpIndx) || (i == TmpDrpIndx)) {
			DBG(("PrmDrpIndx || TmpDrpIndex\r\n"));

			k = GetDlgItemText(hDlg, IDP_EDITSZ, (LPSTR)buf1,
					   sizeof(buf1));
			GetDlgItemInt(hDlg,IDP_EDITSZ,(BOOL FAR *)&result,TRUE);
			if(!((!result) && (k == 0))) {
			    cursz = atol(buf1);
			} else {
			    cursz = 0L;
			}

			DBG(("cursz = %ld\r\n",cursz));
			if((i == PrmDrpIndx) && (!cursz)) {
			    k = (WORD)warning(SIZEIS0P,MB_YESNO | MB_DEFBUTTON2 | MB_ICONEXCLAMATION);
			    goto LowVal;
			} else if((i == TmpDrpIndx) &&
				  (cursz < (TMPMINSIZE / 1024L))) {
			    k = (WORD)warning(SIZEIS0T,MB_YESNO | MB_DEFBUTTON2 | MB_ICONEXCLAMATION);
LowVal:
			    if(k == IDYES) {
				i = NonDrpIndx;
			    } else {
				/*
				 * Set the focus back to size, select it, and
				 *   continue.
				 */
valnotright:
				hEsz = GetDlgItem(hDlg,IDP_EDITSZ);
				SetFocus(hEsz);
				SendMessage(hEsz,EM_SETSEL,0,MAKELONG(0,0x7FFF));
				return(TRUE);
			    }
			}
			if (i == PrmDrpIndx || i == TmpDrpIndx)
			  {
			    if (cursz*1024L > RecommendedMaxSize)
			      {
				if (warning(BADSIZE3,MB_OKCANCEL|MB_DEFBUTTON2|MB_ICONEXCLAMATION)
				    != IDOK)
				  {
				    ultoa((unsigned long)RecommendedMaxSize/1024L,buf1,10);
				    SetDlgItemText(hDlg,IDP_EDITSZ,buf1);
				    goto valnotright;
				  }
			      }
			  }

		    } else {
			cursz = 0L;
		    }

		    if (warning(VFYCHANGE,MB_YESNO|MB_ICONEXCLAMATION) == IDNO)
			return TRUE;

		    f300SpartCopied = FALSE;

		    /*
		     * Set the data for the the indicated setting
		     */
		    if(i == PrmDrpIndx) {
			if((ScanSpecFileCont[j].PFileName[0] == 0xFF) ||
			   (ScanSpecFileCont[j].PFileName[0] == '\0') ||
			   (ScanMaxPartByt[j] == 0L)) {

			    if(warning(NOPARTODD,MB_YESNO | MB_DEFBUTTON2 | MB_ICONEXCLAMATION)
				== IDYES) {
				goto SetNoPart;
			    } else {
				hDrv = GetDlgItem(hDlg,IDP_DRVCOMB);
				SetFocus(hDrv);
				SendMessage(hDrv,EM_SETSEL,0,MAKELONG(0,0x7FFF));
				return(TRUE);
			    }
			}
			HourGlass(TRUE);
			/*
			 * Check out the new size to see how it compares
			 *  to the existing size (if any)
			 */
			if(IsValidPermSwap || PermCorrupt) {
			    if(!PermCorrupt) {
				if(DlgCurTyp == CT_PERM)
				    prvsz = DlgCurSzK;
				else
				    prvsz = GetPartSizeBytes(&PartSpecFileCont)
					    / 1024L;
			    } else {
				prvsz = cursz;
			    }

			    if((prvsz != cursz) && (DlgCurDrv == curdrv)) {
				/* check tolerance */
				uTmp = labs(prvsz - cursz) * 100L;
				uTmp = uTmp / cursz;
				if(uTmp <= 2L) {
				    if(pNumChng) {
					HourGlass(FALSE);
					if(DlgDoCreate) {
					    RecordPermIni(TRUE,&ScanSpecFileCont[j],cursz * 1024L);
					} else {
					    memcpy(&PartSpecFileCont,
					       &ScanSpecFileCont[j],
					       sizeof(PFileForm));
					    CurPermMaxSizeByt = cursz * 1024L;
					}
					goto OKEndDialog;
				    } else {
					/*
					 * We are within 2% and the USER didn't
					 * change anything. DONE.
					 */
					HourGlass(FALSE);
					goto OKEndDialog;
				    }
				}
			    } else if((!PermCorrupt) && (DlgCurTyp == CT_PERM) &&
				      (DlgCurDrv == curdrv)) {

				/*
				 * No size change apparently.
				 */
				if(pNumChng) {
				    HourGlass(FALSE);
				    warning(NOPDIFF,MB_OK | MB_ICONEXCLAMATION);
				    hEsz = GetDlgItem(hDlg,IDP_EDITSZ);
				    SetFocus(hEsz);
				    SendMessage(hEsz,EM_SETSEL,0,MAKELONG(0,0x7FFF));
				    pNumChng = FALSE;
				    return(TRUE);
				} else {
				    HourGlass(FALSE);
				    if(!DlgDoCreate) {
					memcpy(&PartSpecFileCont,
					       &ScanSpecFileCont[j],
					       sizeof(PFileForm));
					CurPermMaxSizeByt = cursz * 1024L;
				    }
				    goto OKEndDialog;
				}
			    }
			    if(WIN386IsPerm || PermCorrupt) {
				if(DlgDoCreate) {
				    ChangePageFileInfo();
				    RecordPermIni(TRUE,&ScanSpecFileCont[j],cursz * 1024L);
				} else {
				    memcpy(&PartSpecFileCont,
					   &ScanSpecFileCont[j],
					   sizeof(PFileForm));
				    CurPermMaxSizeByt = cursz * 1024L;
				}
				HourGlass(FALSE);
				fCheckRestart = TRUE;
				goto OKEndDialog;
			    } else {
				if(DlgDoCreate) {
				    SetAttrib(PartSpecFileCont.PFileName,0);
				    unlink(PartSpecFileCont.PFileName);
				    SetAttrib(PartSpecFile,0);
				    unlink(PartSpecFile);
				    FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
				}
				/*
				 * the next statement makes sure that the if
				 * after next down below will not evaluate
				 * to TRUE.
				 */
				DlgCurSzK = 0L;
			    }
			}
			if(WIN386IsPerm || (IsTmpSwap &&
					     ((CurTmpSwapFile[0] &
					      (unsigned char)(~(0x20)))
					    == curdrv))) {
			    /*
			     * The first check if(WIN386IsPerm) should
			     * not happen because IsValidPermSwap should
			     * also be true which means we went to one
			     * of the inner returns in the above if.
			     */
			    if(DlgDoCreate) {
				RecordPermIni(TRUE,&ScanSpecFileCont[j],cursz * 1024L);
				ChangePageFileInfo();
			    } else {
				memcpy(&PartSpecFileCont,
				       &ScanSpecFileCont[j],
				       sizeof(PFileForm));
				CurPermMaxSizeByt = cursz * 1024L;
			    }
			    HourGlass(FALSE);
			    fCheckRestart = TRUE;
			    goto OKEndDialog;
			}
			if((DlgCurTyp == CT_PERM) && (cursz == DlgCurSzK) &&
			   (DlgCurDrv == curdrv)) {

			    if(DlgDoCreate) {
				RecordPermIni(TRUE,&ScanSpecFileCont[j],cursz * 1024L);
			    } else {
				memcpy(&PartSpecFileCont,
				       &ScanSpecFileCont[j],
				       sizeof(PFileForm));
				CurPermMaxSizeByt = cursz * 1024L;
			    }
			    HourGlass(FALSE);
			    goto OKEndDialog;
			}
			/*
			 * If we aren't creating just set the partition
			 * return and done, else keep going.
			 */
			if(!DlgDoCreate) {
			    memcpy(&PartSpecFileCont,
				   &ScanSpecFileCont[j],
				   sizeof(PFileForm));
			    CurPermMaxSizeByt = cursz * 1024L;
			    HourGlass(FALSE);
			    goto OKEndDialog;
			}
			/*
			 * Know we are not WIN386IsPerm or PermCorrupt
			 * if we get here. Also if IsValidPermSwap was true,
			 * we deleted the existing partition file(s) up
			 * above.
			 */
			k = GetWindowsDirectory((LPSTR)PartSpecFile,
						sizeof(PartSpecFile));
			k--;		/* point to char before NUL */
			if(PartSpecFile[k] != '\\')
			    lstrcat(PartSpecFile, PartSpecFileName);
			else
			    lstrcat(PartSpecFile, &PartSpecFileName[1]);

			if((spfilehandle = OpenFile((LPSTR)PartSpecFile,
						   (LPOFSTRUCT)&spfile,
						   (OF_READWRITE | OF_CREATE |
						    OF_SHARE_EXCLUSIVE))) != -1) {

			    if(!SearchDOSPart(&ScanSpecFileCont[j],
					      curdrv,cursz,TRUE,TRUE,
					      (ULONG far *)NULL,FALSE)) {
				if(ActiveCancel) {
				    Intclean_house(&ScanSpecFileCont[j]);
				    HourGlass(FALSE);
				    goto OKEndDialog;
				} else {
				    /*
				     * The above was an interactive call
				     * to SearchDOSPart so it should have
				     * told us what happened.
				     */
				    Intclean_house(&ScanSpecFileCont[j]);
				    HourGlass(FALSE);
				    return(TRUE);
				}
			    }
			    _llseek(spfilehandle,0L,0);
			    if (_lwrite(spfilehandle,(LPSTR)&ScanSpecFileCont[j],
					sizeof(PFileForm))
				!= sizeof(PFileForm)) {
				HourGlass(FALSE);
				warning(CANTWRITE,MB_OK | MB_ICONEXCLAMATION);
				Intclean_house(&ScanSpecFileCont[j]);
				return(TRUE);
			    }
			    if (_lclose(spfilehandle) == -1) {
				HourGlass(FALSE);
				warning(CANTWRITE,MB_OK | MB_ICONEXCLAMATION);
				Intclean_house(&ScanSpecFileCont[j]);
				return(TRUE);
			    }
			    spfilehandle = 0;
			    SetAttrib(PartSpecFile, 0x0001);   /* set file as READ ONLY */
			    RecordPermIni(TRUE,&ScanSpecFileCont[j],0L);
			    FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
			    HourGlass(FALSE);
			} else {
			    /*
			     * Create of SPART.PAR failed
			     */
			    spfilehandle = 0;
			    HourGlass(FALSE);
			    if((spfile.nErrCode == 5) || (spfile.nErrCode == 32))
				warning(CANTCREATEACC,MB_OK | MB_ICONEXCLAMATION);
			    else
				warning(CANTCREATE,MB_OK | MB_ICONEXCLAMATION);
			    Intclean_house(&ScanSpecFileCont[j]);
			    return(TRUE);
			}
			fCheckRestart = TRUE;
		    } else if(i == TmpDrpIndx) {
			HourGlass(TRUE);
			cursz = atol(buf1);
			if((WIN386IsPerm || PermCorrupt) && DlgDoCreate) {
			    ChangePageFileInfo();
			    /*
			     * the following makes sure the if two down
			     * does evaluate to TRUE.
			     */
			    cursz = 0L;
			} else if(IsValidPermSwap && DlgDoCreate) {
			    SetAttrib(PartSpecFileCont.PFileName,0);
			    unlink(PartSpecFileCont.PFileName);
			    SetAttrib(PartSpecFile,0);
			    unlink(PartSpecFile);
			    FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
			    /*
			     * the following makes sure the if after next
			     * does evaluate to TRUE.
			     */
			    cursz = 0L;
			}
			if((CurTmpSwapFile[0] & (unsigned char)(~(0x20)))
			   != curdrv) {
			    lstrcpy(CurTmpSwapFile, (LPSTR)TmpDOSFile);
			    CurTmpSwapFile[0] = curdrv;
			}
			if(DlgDoCreate) {
			    WritePrivateProfileString((LPSTR)szSection,
						      (LPSTR)szTempName,
						      (LPSTR)CurTmpSwapFile,
						      (LPSTR)szSystemIni);
			    WritePrivateProfileString((LPSTR)szSection,
						      (LPSTR)szTempSize,
						      (LPSTR)buf1,
						      (LPSTR)szSystemIni);
			    WritePrivateProfileString((LPSTR)szSection,
						      (LPSTR)szPaging,
						      (LPSTR)NULL,
						      (LPSTR)szSystemIni);
			    WritePrivateProfileString((LPSTR)szSection,
						      (LPSTR)szPermSize,
						      (LPSTR)NULL,
						      (LPSTR)szSystemIni);
			    WritePrivateProfileString((LPSTR)szSection,
						      (LPSTR)szPermDrv,
						      (LPSTR)NULL,
						      (LPSTR)szSystemIni);
			} else {
			    CurTmpMaxSizeByt = cursz * 1024L;
			    PartSpecFileCont.PFileName[0] = '\0';
			    HourGlass(FALSE);
			    goto OKEndDialog;
			}
			if((DlgCurTyp != CT_TEMP) || (cursz != DlgCurSzK) ||
			   (DlgCurDrv != curdrv)) {

			    HourGlass(FALSE);
			    fCheckRestart = TRUE;
			} else {
			    HourGlass(FALSE);
			}
		    } else if(i == NonDrpIndx) {
SetNoPart:
			if(!DlgDoCreate) {
			    PartSpecFileCont.PFileName[0] = '\0';
			    CurTmpSwapFile[0] = '\0';
			    goto OKEndDialog;
			}
			HourGlass(TRUE);
			WritePrivateProfileString((LPSTR)szSection,
						  (LPSTR)szPaging,
						  (LPSTR)"0",
						  (LPSTR)szSystemIni);
			WritePrivateProfileString((LPSTR)szSection,
						  (LPSTR)szTempSize,
						  (LPSTR)NULL,
						  (LPSTR)szSystemIni);
			WritePrivateProfileString((LPSTR)szSection,
						  (LPSTR)szPermSize,
						  (LPSTR)NULL,
						  (LPSTR)szSystemIni);
			WritePrivateProfileString((LPSTR)szSection,
						  (LPSTR)szPermDrv,
						  (LPSTR)NULL,
						  (LPSTR)szSystemIni);
			WritePrivateProfileString((LPSTR)szSection,
						  (LPSTR)szTempDrv,
						  (LPSTR)NULL,
						  (LPSTR)szSystemIni);
			WritePrivateProfileString((LPSTR)szSection,
						  (LPSTR)szTempName,
						  (LPSTR)NULL,
						  (LPSTR)szSystemIni);
			if(WIN386IsPerm || PermCorrupt) {
			    ChangePageFileInfo();
			    /*
			     * The following makes sure the if after next
			     * evaluates to TRUE
			     */
			    DlgCurTyp = CT_TEMP;
			}
			if(IsValidPermSwap && (!WIN386IsPerm)) {
			    SetAttrib(PartSpecFileCont.PFileName,0);
			    unlink(PartSpecFileCont.PFileName);
			    SetAttrib(PartSpecFile,0);
			    unlink(PartSpecFile);
			    FlushDOS();  /* MAKE BLOODY DAMN SHURE!!!!! */
			    /*
			     * The following makes sure the next if
			     * evaluates to TRUE
			     */
			    DlgCurTyp = CT_TEMP;
			}
			if(DlgCurTyp != CT_NONE) {
			    HourGlass(FALSE);
			    fCheckRestart = TRUE;
			} else {
			    HourGlass(FALSE);
			}
			goto OKEndDialog;
		    } else {
			/*
			 * This shouldn't happen, ignore if it does
			 */
			return(TRUE);
		    }

OKEndDialog:
		    j = GetFlag(szEnableFastdisk);
		    if (j != -1)
		      {
			/* if the checkbox is enabled, see if it has been
			 * changed...
			 */
			i = IsDlgButtonChecked(hDlg,IDP_FASTDISK);
			if (i != j)
			  {
			    /* it's been changed.  If it has been turned on,
			     * do the optional warning.
			     */
			    if (i && !j
				&& (GetFlag(szEnableWarning) != 0)
				&& (warning(FASTDISK,MB_YESNO | MB_ICONEXCLAMATION) == IDNO))
			      {
				/* the user wimped out... skip setting the
				 * fastdisk on
				 */
				goto OKReallyEndDialog;
			      }

			    /* write out the new setting.  we need to restart
			     * if we do so...
			     */
			    fCheckRestart = TRUE;
			    WritePrivateProfileString(szSection,szEnableFastdisk,
				    i ? szOn : szOff, szSystemIni);
			  }
		      }

OKReallyEndDialog:
		    if (fCheckRestart)
			CheckRestart(hDlg);
		    spMyWnd = 0;
		    EndDialog(hDlg,0);
		    break;

		case IDP_DRVCOMB:
		    hDrv = (HWND)LOWORD(lParam);
		    switch(HIWORD(lParam)) {

			case CBN_CLOSEUP:
			    /*
			     * USER has selected new drive, check it out.
			     */
			    if(!LoadString(hInst,KILOSTR,(LPSTR)&kbbuf[1],
					   sizeof(kbbuf)-1)) {
noMem2:
				spMyWnd = 0;
				warning(NOMEM,MB_OK | MB_ICONINFORMATION);
				EndDialog(hDlg,1);
				return(TRUE);
			    }
			    i = (int)SendMessage(hDrv, CB_GETCURSEL, 0, 0L);
			    SendMessage(hDrv,CB_GETLBTEXT,i,(LONG)(LPSTR)buf1);
			    curdrv = buf1[0] & (unsigned char)(~(0x0020));
			    j = (int)(curdrv - (unsigned char)'A');
			    if(Non13DriveArray[j] && InitDialDone) {
				warnspfdrv(NON13DRV,MB_OK | MB_ICONINFORMATION,j);
				Non13DriveArray[j] = '\0';
			    }
			    if(PrmDriveArray[j]) {
				HourGlass(TRUE);
				if(ScanSpecFileCont[j].PFileName[0] == 0xFF) {
				    if(!SearchDOSPart(&ScanSpecFileCont[j],
						      curdrv,0L,FALSE,TRUE,
						      &ScanMaxPartByt[j],FALSE)) {
					if(ActiveCancel) {
					    spMyWnd = 0;
					    EndDialog(hDlg,10);
					}
					ScanSpecFileCont[j].PFileName[0] = '\0';
					ScanMaxPartByt[j] = 0L;
				    }
				}
				DlgSizeLim = ScanMaxPartByt[j];
				cursz = GetPartSizeBytes(&ScanSpecFileCont[j]);

				/* if the partition is 0 size, look for a
				 * temporary
				 */
				if (!cursz)
				    goto DefDrvTmp;

				/*
				 * Do we want to select TEMP as the default
				 * setting for this drive instead?
				 */
				freesz = GetDriveDefTmpMax(j);
				if((freesz > cursz) &&
				   (TmpDriveArray[j])) {
				    uTmp = (freesz - cursz) * 100L;
				    uTmp = uTmp / cursz;
				    if(uTmp > 2L)
					goto DefDrvTmp; /* switch to TEMP */
				}
				/*
				 * Check the 2% limit on the size relative
				 * to current setting (if perm). If it is
				 * different, but within 2%, set it to
				 * current size to prevent a bogus "change".
				 */
				freesz = cursz / 1024L;
				if((DlgCurTyp == CT_PERM) &&
				   (DlgCurDrv == curdrv) &&
				   (DlgCurSzK != freesz)) {

				    uTmp = labs(DlgCurSzK - freesz) * 100L;
				    if (freesz != 0L)
					uTmp = uTmp / freesz;
				    else
					uTmp = 0L;
				    if(uTmp <= 2L) {
					cursz = DlgCurSzK * 1024L;
				    }
				}
				if(!SettingsPerm(hDlg,&kbbuf[1],curdrv,
					   cursz,DlgSizeLim,FALSE)) {
				    HourGlass(FALSE);
				    goto noMem2;
				}
				SetTypeList(hDlg,IDP_TYPCOMB,curdrv,0x0004);
				freesz = GetAdjDiskFreeBytes(j);
				HourGlass(FALSE);
			    } else if(TmpDriveArray[j]) {
				HourGlass(TRUE);
DefDrvTmp:
				cursz = GetDriveDefTmpMax(j);
				freesz = DlgSizeLim = GetAdjDiskFreeBytes(j);
				HourGlass(FALSE);
				if(!SettingsTemp(hDlg,&kbbuf[1],curdrv,cursz,
				    FALSE))
				    goto noMem2;
				SetTypeList(hDlg,IDP_TYPCOMB,curdrv,0x0002);
			    } else {
				if(!SettingsNone(hDlg,curdrv,FALSE))
				    goto noMem2;
				SetTypeList(hDlg,IDP_TYPCOMB,curdrv,0x0001);
			    }
			    ultoa((freesz / 1024L),buf1,10);
			    PutCommas(buf1);
			    SetDlgItemText(hDlg,IDP_FREESPC,buf1);
			    pNumChng = FALSE;
			    break;

		    }
		    return(FALSE);
		    break;

		case IDP_TYPCOMB:
		    hSel = (HWND)LOWORD(lParam);
		    switch(HIWORD(lParam)) {

			case CBN_CLOSEUP:
			    /*
			     * USER has selected a new type, check it out
			     */
			    if(!LoadString(hInst,KILOSTR,(LPSTR)&kbbuf[1],
					   sizeof(kbbuf)-1))
				goto noMem2;
			    hDrv = GetDlgItem(hDlg,IDP_DRVCOMB);
			    i = (int)SendMessage(hDrv, CB_GETCURSEL, 0, 0L);
			    SendMessage(hDrv,CB_GETLBTEXT,i,(LONG)(LPSTR)buf1);
			    curdrv = buf1[0] & (unsigned char)(~(0x0020));
			    j = (int)(curdrv - (unsigned char)'A');
			    if(Non13DriveArray[j] && InitDialDone) {
				warnspfdrv(NON13DRV,MB_OK | MB_ICONINFORMATION,j);
				Non13DriveArray[j] = '\0';
			    }
			    i = (int)SendMessage(hSel, CB_GETCURSEL, 0, 0L);
			    if(i == PrmDrpIndx) {
				if(ScanSpecFileCont[j].PFileName[0] == 0xFF) {
				    HourGlass(TRUE);
				    if(!SearchDOSPart(&ScanSpecFileCont[j],
						      curdrv,0L,FALSE,TRUE,
						      &ScanMaxPartByt[j],FALSE)) {
					if(ActiveCancel) {
					    spMyWnd = 0;
					    EndDialog(hDlg,10);
					}
					ScanSpecFileCont[j].PFileName[0] = '\0';
					ScanMaxPartByt[j] = 0L;
				    }
				    HourGlass(FALSE);
				}
				cursz = GetPartSizeBytes(&ScanSpecFileCont[j]);
				DlgSizeLim = ScanMaxPartByt[j];
				if(!SettingsPerm(hDlg,&kbbuf[1],curdrv,
					   cursz,DlgSizeLim,FALSE))
				    goto noMem2;
			    } else if(i == TmpDrpIndx) {
				HourGlass(TRUE);
				cursz = GetDriveDefTmpMax(j);
				DlgSizeLim = GetAdjDiskFreeBytes(j);
				HourGlass(FALSE);
				if(!SettingsTemp(hDlg,&kbbuf[1],curdrv,cursz,
				    FALSE))
				    goto noMem2;
			    } else if(i == NonDrpIndx) {
				if(!SettingsNone(hDlg,curdrv,FALSE))
				    goto noMem2;
			    } else {
				/*
				 * This shouldn't happen, ignore if it does
				 */
			    }
			    pNumChng = FALSE;
			    break;
		    }
		    return(FALSE);
		    break;

		case IDP_EDITSZ:
		    hEsz = (HWND)LOWORD(lParam);
		    if (HIWORD(lParam) == EN_CHANGE) {
			/*
			 * USER has changes the size
			 */
			i = GetDlgItemText(hDlg, wParam, (LPSTR)buf1,
					   sizeof(buf1));
			j = GetDlgItemInt(hDlg, wParam, (BOOL FAR *)&result, TRUE);
			if(!((!result) && (i == 0))) {
			    for(j = 0; j < i; j++) {
				if((buf1[j] < (unsigned char)'0') ||
				   (buf1[j] > (unsigned char)'9')) {
				    MessageBeep(0);
				    i = (WORD)SendMessage(GetDlgItem(hDlg,IDP_TYPCOMB),
							  CB_GETCURSEL,
							  0, 0L);
				    if(i == PrmDrpIndx) {
					GetDlgItemText(hDlg,IDP_SZ2,(LPSTR)buf1,
						       sizeof(buf1));
					warning(BADSIZE1P,MB_ICONEXCLAMATION | MB_OK);
				    } else {
					GetDlgItemText(hDlg,IDP_SZ1,(LPSTR)buf1,
						       sizeof(buf1));
					warning(BADSIZE1T,MB_ICONEXCLAMATION | MB_OK);
				    }
				    StripCommas(buf1);
				    SetDlgItemText(hDlg,wParam,(LPSTR)buf1);
				    SetFocus(hEsz);
				    /*
				     * The following is not actually setting
				     *	a selection, it is moving the caret
				     *	to the right side of the number
				     */
				    SendMessage(hEsz,EM_SETSEL,0,
						MAKELONG(0x7FFF,0x7FFF));
				    pNumChng = FALSE;
				    return(TRUE);
				}
			    }
			    cursz = atol(buf1);
			    freesz = DlgSizeLim / 1024L;
			    if(cursz > freesz) {
				ultoa(freesz,buf1,10);
				SetDlgItemText(hDlg,wParam,(LPSTR)buf1);
				SetFocus(hEsz);
				MessageBeep(0);
				warning(BADSIZE2,MB_ICONEXCLAMATION | MB_OK);
				/*
				 * The following is not actually setting
				 *  a selection, it is moving the caret
				 *  to the right side of the number
				 */
				SendMessage(hEsz,EM_SETSEL,0,
					    MAKELONG(0x7FFF,0x7FFF));
				pNumChng = FALSE;
			    } else {
				pNumChng = TRUE;
			    }
			} else {
			    /*
			     * Deleted entry
			     */
			    pNumChng = TRUE;
			}
		    }
		    break;

		case IDH_DLG_VIRTUAL_MEM:
		    WinHelp(hDlg,szWin386Hlp,HELP_CONTEXT,IDH_DLG_VIRTUAL_MEM);
		    break;

		default:
		    return(FALSE);
		    break;
	    }
	    return(TRUE);
	    break;

	case WM_MEASUREITEM:
	    mis = (LPMEASUREITEMSTRUCT)lParam;
	    /*
	     * Why isn't all this GOO in WM_INITDIALOG I hear you ask.
	     * Well THIS rude little message comes in BEFORE
	     * WM_INITDIALOG does, that's why!!!!!!!!!!
	     *
	     */
	    if(!HardDrv) {
		if(!LoadSysColorBitmaps(hDlg,FALSE))
		    goto noMem;
		GetObject(HardDrv, sizeof(BITMAP), (LPSTR)&bmp);
		dyDrive = bmp.bmHeight;
		dxDrive = bmp.bmWidth;
		if(!(hDC = GetDC(hDlg))) {
noMem:
		    spMyWnd = 0;
		    warning(NOMEM,MB_OK | MB_ICONINFORMATION);
		    EndDialog(hDlg,1);
		    return(TRUE);
		}
		hFont = (WORD)SendMessage(hDlg, WM_GETFONT, 0, 0L);
		if(!hFont)
		   hFont = GetStockObject(SYSTEM_FONT);
		hFont = SelectObject(hDC, hFont);
		GetTextMetrics(hDC, &TM);
		SelectObject(hDC, hFont);
		ReleaseDC(hDlg, hDC);
		dyText = TM.tmHeight;
		dyItem = max(dyDrive,dyText);
	    }
	    mis->itemHeight = dyItem;
	    break;

	case WM_SYSCOLORCHANGE:
	    /*
	     * NOTE that from control panel it is difficult to get this
	     *	as we are a modal child of control panel which means you
	     *	cannot access COLORS while we are up. But if we are run
	     *	from SETUP, then this can occur.
	     *
	     * If this fails, oh well, the bitmaps don't get changed...
	     */
	    LoadSysColorBitmaps(hDlg,TRUE);
	    InvalidateRect(hDlg,(LPRECT)NULL,TRUE);
	    break;

	case WM_INITDIALOG:
	    return(DoInitDial(hDlg));
	    break;

	default:
	    return(FALSE);
	    break;
    }
 /*   return(TRUE);  unreachable code at the momemnt */
}

#endif


/*
 * WinInteractive() routine to put up interactive swap file dialog.
 *
 * If there is currently a permanent swap file either exists or in use
 *   IsValidPermSwap is TRUE
 *   PartSpecFile     contains its SPART.PAR name
 *   PartSpecFileCont is set to contents of this SPART.PAR
 *   PermExistDrv is set to the Ucase DOS drive letter the partition file is on
 *   If this permanent swap file is "in use" WIN386IsPerm is TRUE
 *     CurPermMaxSizeByt is size of partition
 *     WIN386PermFast is TRUE if FastDisk is being used for paging
 *   else
 *     CurPermMaxSizeByt is size of partition
 * else
 *   IsValidPermSwap is FALSE
 *   PartSpecFile contains correct WFP name for creation of SPART.PAR
 *   If PartSpecFileCont.PFileName[0] != '\0'
 *     PartSpecFileCont filled in with default perm setup
 *     CurPermMaxSizeByt is size of partition
 *   else
 *     no valid perm default
 *   if IsTmpSwap is TRUE (IsWIN386 also TRUE)
 *     CurTmpSwapFile contains WFP name of temp swap file in use
 *     CurTmpMaxSizeByt is its max size bound
 *   if PagingOff is TRUE (IsWIN386 also TRUE)
 *     Paging is off, no tmp file or perm file in use
 *
 * fCreate TRUE if to actually RECORD a setting
 * PrmDriveArray contains the list of valid permanent swapfile drives
 * TmpDriveArray contains the list of valid temporary swapfile drives
 *
 * RETURNS
 *
 *	== 0 = OK
 *	    If PartSpecFileCont.PFileName[0] != '\0'
 *	      PartSpecFileCont contains perm partition file info
 *	    else
 *	      If CurTmpMaxSizeByt != 0L this is set to tmp swap file max lim
 *	      else must compute and check default value
 *	      If CurTmpSwapFile[0] != 0 this is set to tmp swap file name
 *	      else must build default name
 *
 *	!= 0   == 1 if problem, value consistant with return value of the
 *		    SwapFile routines.
 *
 *	       == 9 if USER selected PAGING OFF
 *
 */
WORD near WinInteractive(BOOL fCreate)
{
#ifdef WINAPP
    int i;
    FARPROC lpproc;
    LPSTR lpTemplate;

    if (fSetup)
	lpTemplate = MAKEINTRESOURCE(DLG_PAGING_SETUP);
    else
	lpTemplate = MAKEINTRESOURCE(DLG_PAGING);

    DlgDoCreate = fCreate;
    InitDialDone = FALSE;
    if(lpproc = MakeProcInstance((FARPROC)PagingDlg, sphInst)) {
	i = DialogBox(sphInst,lpTemplate,sphParentWnd,lpproc);
	FreeProcInstance(lpproc);
	DeleteWindowColorBitmaps();
	DeleteHiliteColorBitmaps();
	if(i == -1)
	    i = 1;
    } else {
	i = 1;
    }
    return(i);
#else
    return(1);
#endif
}

#ifdef WINAPP


/*
 *  This is the current setting SETUP entry point into swapfile.
 *
 *  This returns information about the current swap file setting.
 *  This routine is silent, it puts up no messages or dialog boxes.
 *
 *  The return from this routine indicates the result of the processing.
 *
 *	== 0 = OK  Contents of SprtSetData are set
 *
 *	!= 0 = Invalid setting. Contents of SprtSetData are NOT set.
 *	       SETUP should indicate an invalid current setting.
 *
 */
BOOL FAR PASCAL _loadds SetupGetCurSetting(SprtSetData far *SetData)
{
    unsigned  char file1[128];
    unsigned  char file2[128];
    OFSTRUCT  myOf;
    int       myfhand;
    PFileForm MyFileCont;
    ULONG     TmpSz = 0L;
    ULONG     PrmSz = 0L;
    BOOL      PCorrupt = FALSE;
    BOOL      WIsPrm = FALSE;
    BOOL      WIsTmp = FALSE;
    BOOL      WPgOff = FALSE;
    BOOL      WPrmFast = FALSE;

    if(CheckW386()) {
	if(!GetPageFileInfo(file1,file2,&TmpSz,
			    &PrmSz,&PCorrupt,&WIsPrm,
			    &WPrmFast,&WIsTmp,&WPgOff)) {
	    return(1);
	}
	if(WIsPrm) {
	    SetData->PartFlags = PART_IS_PERM;
	    if(WPrmFast)
		SetData->PartFlags |= PART_FAST;
	    SetData->PartCurSizeBytes = PrmSz;
	    if((myfhand = OpenFile((LPSTR)file1,(LPOFSTRUCT)&myOf,
					(OF_READ|OF_SHARE_EXCLUSIVE))) != -1) {

		_lread(myfhand,(LPSTR)&MyFileCont,sizeof(MyFileCont));
		_lclose(myfhand);
	    } else {
		return(1);
	    }
	    SetData->PartDrv = MyFileCont.PFileName[0] & (unsigned char)(~(0x0020));
	} else if(WIsTmp) {
	    SetData->PartFlags = PART_IS_TEMP;
	    SetData->PartCurSizeBytes = TmpSz;
	    SetData->PartDrv = file2[0] & (unsigned char)(~(0x0020));
	} else {
	    SetData->PartFlags = PART_OFF;
	    SetData->PartCurSizeBytes = 0L;
	    SetData->PartDrv = '\0';
	}
	return(0);
    } else {
	/*
	 * If there is SYSTEM.INI setting, we will return that.
	 */
	if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szPaging,
				   (LPSTR)szNull,(LPSTR)file1,sizeof(file1),
				   (LPSTR)szSystemIni)) {

	    AnsiUpper(file1);
	    if(lstrcmp(file1,"0") == 0) {
		SetData->PartFlags = PART_OFF;
		SetData->PartCurSizeBytes = 0L;
		SetData->PartDrv = '\0';
		return(0);
	    }
	}
	if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szPermDrv,
				   (LPSTR)szNull,(LPSTR)file1,sizeof(file1),
				   (LPSTR)szSystemIni)) {

	    SetData->PartDrv = file1[0] & (unsigned char)(~(0x0020));
	    if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szPermSize,
				       (LPSTR)szNull,(LPSTR)file1,
				       sizeof(file1),(LPSTR)szSystemIni)) {

		SetData->PartCurSizeBytes = atol(file1);
	    } else {
		SetData->PartCurSizeBytes = 0L;
	    }
	    if(SetData->PartCurSizeBytes && (SetData->PartDrv >= 'A') &&
	       (SetData->PartDrv <= 'Z')) {

		SetData->PartFlags = PART_IS_PERM;
		return(0);
	    }
	}
	if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szTempName,
				   (LPSTR)szNull,(LPSTR)file1,
				   sizeof(file1),
				   (LPSTR)szSystemIni)) {

	    SetData->PartDrv = file1[0] & (unsigned char)(~(0x0020));
	    if(GetPrivateProfileString((LPSTR)szSection,(LPSTR)szTempSize,
				       (LPSTR)szNull,(LPSTR)file1,
				       sizeof(file1),(LPSTR)szSystemIni)) {

		SetData->PartCurSizeBytes = atol(file1);
	    } else {
		SetData->PartCurSizeBytes = 0L;
	    }
	    if(SetData->PartCurSizeBytes && (SetData->PartDrv >= 'A') &&
	       (SetData->PartDrv <= 'Z')) {

		SetData->PartFlags = PART_IS_TEMP;
		return(0);
	    }
	}
	/*
	 * Hmm, none, or incomplete, SYSTEM.INI setting, yucko. Just
	 * say BAD.
	 */
	return(1);
    }
}

/*
 *  This is the main SETUP entry point into swapfile.
 *
 *  hWnd - Window handle to use for parent of dialogs, may be NULL.
 *
 *	   This is used only as the hWndParent passed to MessageBox
 *	   and DialogBox.
 *
 *  Interact - TRUE if to be run in interactive. FALSE for "silent
 *	       do everything default" mode. This is TRUE for maint
 *	       mode setup customize, and FALSE for Quick Install
 *	       auto setup mode.
 *
 *	       NOTE that if Interact is false, this thing NEVER puts
 *	       up anything, and will not fiddle the cursor to the
 *	       hour glass. The caller should put up some sort of
 *	       statement about what is going on, and change the cursor
 *	       to the hourglass until this call returns.
 *
 *	       NOTE that in either case, this call does not return until
 *	       it is finished.
 *
 *	       if Interact, the Message/Dialogs put up are all MB_APPLMODAL
 *	       relative to the hWnd parameter.
 *
 *  fCreate - if FALSE do ANALYSIS ONLY, do not create, delete, or write in
 *	      system.ini, just do the analysis and fill in SetupData.
 *
 *  SetupData - LPSTR pointer to a SprtData structure (see spstup.h)
 *
 *		If fCreate is FALSE, only the StpResBytes and StpResDrv fields
 *		  need be set, the call fills in the PartDrv PartFlags and
 *		  PartFileSizeBytes fields.
 *
 *		If fCreate is TRUE
 *		    Entire struc filled in from prev fCreate FALSE call
 *
 *		    the call fills in the PartDrv PartFlags and
 *		    PartFileSizeBytes fields with the results of what it did.
 *
 *  Setup will typically operate as follows:
 *
 *	call with Interact FALSE, fCreate FALSE to obtain default/current setting
 *
 *	Now if user presses the Customize button
 *
 *	    call with Interact TRUE, fCreate FALSE to allow adjustment
 *
 *	When OK is selected
 *
 *	    call with Interact FALSE, fCreate TRUE PartDrv,PartFlags,
 *	    PartFileSizeBytes left set from previous fCreate FALSE call.
 *
 *  The return from this routine indicates the result of the processing.
 *
 *	== 0 = OK  NOTE that user CANCEL is defined as OK
 *
 *	!= 0 = Problem, something prevented succesful operation. This
 *	       return is really only interesting when Interact is FALSE.
 *	       if Interact, then a message box will be presented indicating
 *	       the precise nature of the problem.
 *
 */

BOOL FAR PASCAL _loadds SetupSwapFile(HWND hWnd,BOOL Interact,BOOL fCreate,
				      SprtData far *SetupData)
{
    unsigned char drv = '\0';
    unsigned char ch;
    ULONG dwSzK = 0L;
    ULONG prtszsv;
    unsigned int prtflgsv;
    unsigned char prtdrvsv;
    BOOL retval;
    unsigned int i;
    char msgbuf[256];
    char Title[40];
    DWORD bestsize = 0L;
    DWORD size;
    int bestdrive = -1;

    DBG(("\r\n\n*********************** SETUP SWAP FILE ****************************\r\n"));

    /* if the memory size works out to 0, don't do it...
     * HACK WinFlags here so that it gets reinitialized...
     */
    WinFlags = GetWinFlags();
    if (!SetMaxMMGRBytes())
      {
	WinFlags = 0;
	DBG(("EEK!  SetMaxMMGRBytes() returned 0...\r\n"));
	return 1;
      }
    WinFlags = 0;

    if (Interact && fCreate)
      {
	DBG(("Doing express mode check hack\r\n"));
	Interact = FALSE;

	if (!WinFlags)
	    WinFlags = GetWinFlags();

	i = GetWindowsDirectory(Title,sizeof(Title)) - 1;
	if (Title[i] == '\\')
	    lstrcat(Title,PartSpecFileName+1);
	else
	    lstrcat(Title,PartSpecFileName);
	if (OpenFile(Title,(OFSTRUCT FAR *)msgbuf,OF_EXIST) != -1)
	  {
	    // spart.par is here from copy or upgrade... leave it alone
	    return 0;
	  }

	ReserveDrv = SetupData->StpResDrv;
	ReserveBytes = SetupData->StpResBytes;
	IsValidPermSwap = IsTmpSwap = FALSE;

	for (i = 0; i < 26; i++)
	  {
	    if (GetDriveType(i) != DRIVE_REMOTE && IsPartDrv(i,FALSE))
	      {
		size = GetDriveDefTmpMax(i);
		if (i == 31&(Title[0] - 'A'))
		  {
		    bestsize = size;
		    bestdrive = i;
		    break;
		  }
		if (size > bestsize)
		  {
		    bestdrive = i;
		    bestsize = size;
		  }
	      }
	  }

	if (bestdrive == -1)
	  {
	    SetupData->PartFlags = PART_OFF;
	  }
	else
	  {
	    SetupData->PartFlags = PART_IS_TEMP;
	    SetupData->PartDrv = (char)bestdrive + 'A';
	    SetupData->PartFileSizeBytes = bestsize;
	  }

	SetupData->Win300SpCopied = FALSE;
      }

    prtszsv = SetupData->PartFileSizeBytes;
    prtflgsv = SetupData->PartFlags;
    prtdrvsv = SetupData->PartDrv;

    if(SetupData->Win300SpCopied) {
	f300SpartCopied = TRUE;
	SetupData->Win300SpCopied = FALSE;
    }

    if(fCreate) {
	DBG(("Create swapfile...\r\n"));
	if(SetupData->PartFlags & PART_IS_PERM) {
	    drv = SetupData->PartDrv;
	    dwSzK = SetupData->PartFileSizeBytes / 1024L;
	    fSetup = TRUE;
	    if(SwapFile(hWnd,hInst,Interact,fCreate,drv,dwSzK ,FALSE,
			(LPSTR)NULL,SetupData->StpResBytes,
			SetupData->StpResDrv)) {
		return(1);
	    } else {
		return(0);
	    }
	} else if(SetupData->PartFlags & PART_IS_TEMP) {
	    drv = SetupData->PartDrv;
	    dwSzK = SetupData->PartFileSizeBytes / 1024L;
	    i = GetWindowsDirectory((LPSTR)CurTmpSwapFile,
				    sizeof(CurTmpSwapFile));
	    i--;	    /* point to char before NUL */
	    if(CurTmpSwapFile[i] != '\\')
		lstrcat(CurTmpSwapFile, (LPSTR)&TmpDOSFile[2]);
	    else
		lstrcat(CurTmpSwapFile, (LPSTR)&TmpDOSFile[3]);
	    ch = CurTmpSwapFile[0] & (unsigned char)(~(0x0020));
	    if(ch != drv) {
		lstrcpy(CurTmpSwapFile, TmpDOSFile);
		CurTmpSwapFile[0] = drv;
	    }
	    ultoa((dwSzK),Title,10);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szTempName,
				      (LPSTR)CurTmpSwapFile,
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szTempSize,
				      (LPSTR)Title,
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szPaging,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szPermSize,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szPermDrv,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    return(0);
	} else if(SetupData->PartFlags & PART_OFF) {
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szPaging,
				      (LPSTR)"0",
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szTempSize,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szPermSize,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szPermDrv,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szTempDrv,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    WritePrivateProfileString((LPSTR)szSection,
				      (LPSTR)szTempName,
				      (LPSTR)NULL,
				      (LPSTR)szSystemIni);
	    return(0);
	} else if(SetupData->PartFlags & PART_NO_SPACE) {
	    if(Interact && LoadString(hInst,NODISKSPACE,(LPSTR)msgbuf,
				      sizeof(msgbuf))) {
		if(!LoadString(hInst,SWAPFNAME,(LPSTR)Title,sizeof(Title)))
		    Title[0] = '\0';
		/*
		 * if this MessageBox fails, so what
		 */
		MessageBox(hWnd,(LPSTR)msgbuf,(LPSTR)Title,MB_OK |
							   MB_ICONEXCLAMATION);
	    }
	    return(1);
	} else {
	    SetupData->PartFlags = 0;
	    SetupData->PartDrv = '\0';
	    SetupData->PartFileSizeBytes = 0L;
	    return(1);
	}
    } else {
	/*
	 * NOT fCreate
	 */
	DBG(("NOT fCreate\r\n"));
	SetupData->PartFlags = 0;
	fSetup = TRUE;
	if((retval = SwapFile(hWnd,hInst,Interact,fCreate,drv,dwSzK,FALSE,
			      (LPSTR)NULL,SetupData->StpResBytes,
			      SetupData->StpResDrv))) {
	    SetupData->PartFlags = 0;
	    SetupData->PartDrv = '\0';
	    SetupData->PartFileSizeBytes = 0L;

	    DBG(("SWAPFILE ERROR %d\r\n",retval));

	    switch(retval) {

		case 2: /* re-entrant */
		    /*
		     * We cannot call warning here, must do this manually
		     */
		    if(Interact && LoadString(hInst,SECINSTAN,(LPSTR)msgbuf,sizeof(msgbuf))) {
			if(!LoadString(hInst,SWAPFNAME,(LPSTR)Title,sizeof(Title)))
			    Title[0] = '\0';
			/*
			 * if this MessageBox fails, so what
			 */
			MessageBox(hWnd,(LPSTR)msgbuf,(LPSTR)Title,MB_OK |
								   MB_ICONEXCLAMATION);
		    }
		    retval = 1;
		    break;

		case 1: /* couldn't init */
		case 3: /* no perm capable drives */
		case 4: /* Bogus partitioning scheme */
		case 8: /* Couldn't (probably no disk space or frag disk) */
		    PartSpecFileCont.PFileName[0] = '\0';
		    goto ChkMkTemp;
		    break;

		case 9: /* USER selected Paging off in interactive mode */
		    SetupData->PartFlags |= PART_OFF;
		    retval = 0;
		    break;

		case 10: /* USER selected CANCEL in interactive mode */
		    SetupData->PartFileSizeBytes = prtszsv;
		    SetupData->PartFlags = prtflgsv;
		    SetupData->PartDrv = prtdrvsv;
		    SetupData->PartFlags |= PART_UCANCEL;
		    retval = 0;
		    break;

		case 5: /* corrupt perm present */
		case 6: /* access error */
		case 7: /* no WINDIR */
		default:
		    retval = 1;
		    break;
	    }
	} else {
	    /*
	     * call to SwapFile returned 0, note that retval == 0.
	     */
	    if(!Interact) {
		DBG(("Noninteractive...\r\n"));
		/*
		 * The above call to SwapFile was non-interactive. The
		 * non interactive mode does not do a particularly good
		 * job of evaluating TEMP vs. PERM and will set only
		 * a PERM. We will review this selection here.
		 */
		if (IsValidPermSwap && !fCreate)
		    goto UseCurrentPerm;
ChkMkTemp:
		if(Interact)		/* can be true if we jump here */
		    HourGlass(TRUE);
		DBG(("Evaluate temp v. perm\r\n"));
		if(!TempPermPartyTime(&PartSpecFileCont,&CurPermMaxSizeByt,
				      CurTmpSwapFile,&CurTmpMaxSizeByt)) {
		    if(Interact)
			HourGlass(FALSE);
		    if(!CurTmpMaxSizeByt) {
			goto NoSpace;
		    }
		    CurTmpSwapFile[0] &= ~(0x0020);
		    SetupData->PartFlags |= PART_IS_TEMP;
		    SetupData->PartDrv = CurTmpSwapFile[0];
		    SetupData->PartFileSizeBytes = CurTmpMaxSizeByt;
		    DBG(("SetupSwapFile returning temporary\r\n"));
		    DBG(("Size = %lu\r\n",CurTmpMaxSizeByt));
		    return(0);
		} else {
UseCurrentPerm:
		    if(Interact)
			HourGlass(FALSE);
		    SetupData->PartFlags |= PART_IS_PERM;
		    SetupData->PartDrv = PartSpecFileCont.PFileName[0] &
					 (unsigned char)(~(0x0020));
		    SetupData->PartFileSizeBytes = CurPermMaxSizeByt;
		    DBG(("SetupSwapFile returning PERMANANT\r\n"));
		    return(0);
		}
	    }
	    if(PartSpecFileCont.PFileName[0]) {
		DBG(("Filling structure with permanant\r\n"));
		SetupData->PartFlags |= PART_IS_PERM;
		SetupData->PartDrv = PartSpecFileCont.PFileName[0] &
				     (unsigned char)(~(0x0020));
#if 0
		SetupData->PartFileSizeBytes = GetPartSizeBytes(&PartSpecFileCont);
#else
		SetupData->PartFileSizeBytes = CurPermMaxSizeByt;
#endif
		DBG(("size = %ld\r\n",SetupData->PartFileSizeBytes));
	    } else if(CurTmpSwapFile[0]) {
		CurTmpSwapFile[0] &= ~(0x0020);
		if(!CurTmpMaxSizeByt){
		    i = (unsigned int)(CurTmpSwapFile[0] - 'A');
		    if(Interact)
			HourGlass(TRUE);
		    CurTmpMaxSizeByt = GetDriveDefTmpMax(i);
		    if(Interact)
			HourGlass(FALSE);
		    if(!CurTmpMaxSizeByt) {
NoSpace:
			SetupData->PartFlags |= PART_NO_SPACE;
			SetupData->PartDrv = '\0';
			SetupData->PartFileSizeBytes = 0L;
			return(0);
		    }
		}
		DBG(("Filling structure with temporary\r\n"));
		DBG(("size = %lu\r\n",CurTmpMaxSizeByt));
		SetupData->PartFlags |= PART_IS_TEMP;
		SetupData->PartDrv = CurTmpSwapFile[0];
		SetupData->PartFileSizeBytes = CurTmpMaxSizeByt;
	    } else {
		DBG(("Filling structure with none\r\n"));
		SetupData->PartFlags |= PART_OFF;
		SetupData->PartDrv = '\0';
		SetupData->PartFileSizeBytes = 0L;
	    }
	}
	return(retval);
    }
}
#endif
