/****************************************************************************/
/*									    */
/*  WINFILE.H - 							    */
/*									    */
/*	Include for WINFILE program					    */
/*									    */
/****************************************************************************/

#define NOCOMM
#define WIN31

#ifdef JAPAN
#define LoadString _LoadString
#endif

#include "windows.h"
#include "userproc.h"
#include "wfext.h"
#include "wfhelp.h"
#include "..\lstrfns.h"

typedef HWND NEAR *PHWND;

#define SIZENOMDICRAP	944

#define MAXDOSFILENAMELEN	12+1			// includes the NULL
#define MAXDOSPATHLEN		(68+MAXDOSFILENAMELEN)	// includes the NULL

#ifdef LFN

#define MAXLFNFILENAMELEN	260
#define MAXLFNPATHLEN		260

#define MAXFILENAMELEN	MAXLFNFILENAMELEN
#define MAXPATHLEN	MAXLFNPATHLEN

#else

#define MAXFILENAMELEN	MAXDOSFILENAMELEN
#define MAXPATHLEN	MAXDOSPATHLEN

#endif

#define MAXTITLELEN	32
#define MAXMESSAGELEN	(50 + MAXFILENAMELEN * 2)

#include "wfdisk.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  Function Templates							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL  FAR PASCAL FileCDR(FARPROC);
void  FAR PASCAL KernelChangeFileSystem(LPSTR,WORD);

/* WFCOMMAN.C */
void  FAR PASCAL RedoDriveWindows(HWND);

/* WFDOSDIR.ASM */
DWORD FAR PASCAL GetExtendedError(void);
void  FAR PASCAL DosGetDTAAddress(void);
void  FAR PASCAL DosResetDTAAddress(void);
WORD  FAR PASCAL DosFindFirst(LPDOSDTA, LPSTR, WORD);
WORD  FAR PASCAL DosFindNext(LPDOSDTA);
BOOL  FAR PASCAL DosDelete(LPSTR);
int   FAR PASCAL GetCurrentDirectory(int, LPSTR);
int   FAR PASCAL SetCurrentDirectory(LPSTR);
int   FAR PASCAL GetCurrentDrive(void);
int   FAR PASCAL SetCurrentDrive(int);
int   FAR PASCAL GetCurrentVolume(LPSTR);
int   FAR PASCAL UpdateDriveList(void);
WORD  FAR PASCAL GetFirstCDROMDrive(void);
WORD  FAR PASCAL GetFileAttributes(LPSTR);
WORD  FAR PASCAL SetFileAttributes(LPSTR, WORD);
DWORD FAR PASCAL GetFreeDiskSpace(WORD);
DWORD FAR PASCAL GetTotalDiskSpace(WORD);
int   FAR PASCAL ChangeVolumeLabel(int, LPSTR);
int   FAR PASCAL GetVolumeLabel(int, LPSTR, BOOL);
int   FAR PASCAL DeleteVolumeLabel(int);
int   FAR PASCAL CreateVolumeFile(LPSTR);
int   FAR PASCAL CreateVolumeLabel(int, LPSTR);
int   FAR PASCAL SetVolumeLabel(int, BOOL, LPSTR);

int   FAR PASCAL CreateDirectory(HWND, PSTR);
WORD  FAR PASCAL FileCopy(PSTR szSource, PSTR szDest);

/* WFDISK.ASM */
DWORD FAR PASCAL LongMult(WORD, WORD);
DWORD FAR PASCAL LongDiv(DWORD, WORD);
DWORD FAR PASCAL LongShift(DWORD dwValue, WORD wCount);
void  FAR PASCAL SetDASD(WORD, BYTE);
LPDBT FAR PASCAL GetDBT(void);
WORD  FAR PASCAL GetDOSVersion(void);
int   FAR PASCAL DeviceParameters(WORD, PDevPB, WORD);
HANDLE FAR PASCAL BuildDevPB(PDevPB);
void  FAR PASCAL DiskReset(void);
WORD  FAR PASCAL GetDPB(WORD, PDPB);
void  FAR PASCAL SetDPB(WORD, PBPB, PDPB);
int   FAR PASCAL ModifyDPB(WORD);
int   FAR PASCAL MyInt25(WORD, LPSTR, WORD, WORD);
int   FAR PASCAL MyInt26(WORD, LPSTR, WORD, WORD);
int   FAR PASCAL MyReadWriteSector(LPSTR, WORD, WORD, WORD, WORD, WORD);
int   FAR PASCAL GenericReadWriteSector(LPSTR, WORD, WORD, WORD, WORD, WORD);
void  FAR PASCAL lStrucCopy(LPSTR, LPSTR, WORD);
int   FAR PASCAL IOCTL_Functions(LPSTR, WORD, WORD);
int   FAR PASCAL FormatTrackHead(WORD, WORD, WORD, WORD, LPSTR);
int   FAR PASCAL GenericFormatTrack(WORD, WORD, WORD, WORD, LPSTR);
int   FAR PASCAL MyGetDriveType(WORD);
int   FAR PASCAL WriteBootSector(WORD, WORD, PBPB, LPSTR);
void  FAR PASCAL OpenFAT(WORD);
int   FAR PASCAL FlushFAT(PDPB, LPSTR);
int   FAR PASCAL PackFAT(PDPB, LPSTR, WORD, WORD);
int   FAR PASCAL UnpackFAT(PDPB, LPSTR, WORD);
BOOL  FAR PASCAL IsHPMachine(void);
WORD  FAR PASCAL GetDriveCapacity(WORD);
DWORD FAR PASCAL DreamUpSerialNumber(void);
DWORD FAR PASCAL GetClusterInfo(WORD);
DWORD FAR PASCAL ReadSerialNumber(int, LPSTR);
int   FAR PASCAL ModifyVolLabelInBootSec(int, LPSTR, DWORD, LPSTR);

/* WFUTIL.C */
int  FAR PASCAL GetBootDisk(void);
PSTR FAR PASCAL strncpy(PSTR pDest, PSTR pSrc, int count);
void FAR PASCAL FixAnsiPathForDos(PSTR szPath);
void FAR PASCAL RefreshWindow(HWND hwndActive);
BOOL FAR PASCAL IsLastWindow(void);
PSTR FAR PASCAL AddCommas(PSTR szBuf, DWORD dw);
void FAR PASCAL GetVolShare(WORD wDrive, PSTR szVolShare);
void FAR PASCAL InvalidateChildWindows(HWND hwnd);
BOOL FAR PASCAL IsValidDisk(int iDrive);
PSTR FAR PASCAL GetSelection(int iSelType);
PSTR FAR PASCAL GetNextFile(PSTR pCurSel, PSTR szFile, int size);
void FAR PASCAL SetWindowDirectory(void);
void FAR PASCAL SetDlgDirectory(HWND hDlg, PSTR pszPath);
void FAR PASCAL WritePrivateProfileBool(PSTR szKey, BOOL bParam);
void FAR PASCAL WritePrivateProfileInt(PSTR szKey, int wParam);
BOOL FAR PASCAL IsWild(LPSTR lpszPath);
void FAR PASCAL AddBackslash(LPSTR lpszPath);
void FAR PASCAL StripBackslash(LPSTR lpszPath);
void FAR PASCAL StripFilespec(LPSTR lpszPath);
void FAR PASCAL StripPath(LPSTR lpszPath);
PSTR FAR PASCAL GetExtension(PSTR pszFile);
BOOL FAR PASCAL FindExtensionInList(PSTR pszExt, PSTR pszList);
int  FAR PASCAL MyMessageBox(HWND hWnd, WORD idTitle, WORD idMessage, WORD wStyle);
WORD FAR PASCAL ExecProgram(LPSTR,LPSTR,LPSTR,BOOL);
BOOL FAR PASCAL IsProgram(LPSTR lpszPath);
BOOL FAR PASCAL IsDocument(LPSTR lpszPath);
BOOL FAR PASCAL IsRemovableDrive(int);
BOOL FAR PASCAL IsRemoteDrive(int);
int  FAR PASCAL atoi(LPSTR sz);
void FAR PASCAL SetMDIWindowText(HWND hWnd, LPSTR szTitle);
int  FAR PASCAL GetMDIWindowText(HWND hWnd, LPSTR szTitle, int size);
BOOL FAR PASCAL ResizeSplit(HWND hWnd, int dxSplit);
void FAR PASCAL lmemcpy(void FAR *lpdst, void FAR *lpsrc, WORD count);
void FAR PASCAL lmemset(void FAR *lpbuf, WORD val, WORD count);

/* WFDIRSRC.C */
HCURSOR FAR PASCAL GetMoveCopyCursor(void);
void FAR PASCAL SetLBFont(HWND hWnd, HWND hwndLB, HANDLE hFont);
void FAR PASCAL DrawItem(LPDRAWITEMSTRUCT lpLBItem, PSTR szLine, BYTE Attrib, int iBitmap, BOOL bHilight, WORD *pTabs);
void FAR PASCAL DSDragLoop(HWND hwndLB, WORD wParam, LPDROPSTRUCT lpds, BOOL bSearch);
void FAR PASCAL DSRectItem(HWND hwndLB, int iSel, BOOL bFocusOn, BOOL bSearch);
int  FAR PASCAL DSTrackPoint(HWND hWnd, HWND hwndLB, WORD wParam, LONG lParam, BOOL bSearch);
void FAR PASCAL DSSetSelection(HWND hwndLB, BOOL bSelect, PSTR szSpec, BOOL bSearch);
int FAR PASCAL FixTabsAndThings(HWND hwndLB, WORD *pwTabs, int iMaxWidthFileName, WORD wViewOpts);

void FAR PASCAL UpdateStatus(HWND hWnd);
BOOL FAR PASCAL CompactPath(HDC hdc, LPSTR szPath, WORD dx);
void FAR PASCAL SetActiveDirectory(void);
void FAR PASCAL GetInternational(void);
void FAR PASCAL BuildDocumentString(void);
BOOL FAR PASCAL LoadBitmaps(void);
BOOL FAR PASCAL InitFileManager(HANDLE hInstance, HANDLE hPrevInstance, LPSTR lpszCmdLine, int nCmdShow);
void FAR PASCAL InitDriveBitmaps(void);
void FAR PASCAL InitExtensions(void);
void FAR PASCAL FreeFileManager(void);
void FAR PASCAL DeleteBitmaps(void);
BOOL FAR PASCAL FormatFloppy(HWND hWnd, WORD nDestDrive, int iCapacity, BOOL bMakeSysDisk, BOOL bQuick);
BOOL FAR PASCAL MakeSystemDiskette(WORD nDestDrive, BOOL bEmptyDisk);
int  FAR PASCAL CopyDiskette(HWND hwnd, WORD nSrcDrive, WORD nDestDrive);
void FAR PASCAL ChangeFileSystem(WORD wOper, LPSTR lpPath, LPSTR lpTo);
WORD FAR PASCAL DMMoveCopyHelper(PSTR pFrom, PSTR pTo, BOOL bCopy);
WORD FAR PASCAL WFMoveCopyDriver(PSTR pFrom, PSTR pTo, WORD wFunc);
WORD FAR PASCAL IsTheDiskReallyThere(HWND hwnd, register PSTR pPath, WORD wFunc);
WORD FAR PASCAL WFPrint(PSTR szFile);
void FAR PASCAL GetSelectedDirectory(WORD iDrive, PSTR pszDir);
void FAR PASCAL SaveDirectory(PSTR pszDir);
int  FAR PASCAL GetSelectedDrive(void);
void FAR PASCAL GetTextStuff(HDC hdc);
int  FAR PASCAL GetHeightFromPointsString(PSTR szPoints);

int  FAR PASCAL GetDrive(HWND hwnd, POINT pt);

void FAR PASCAL CheckSlashies(LPSTR);
void FAR PASCAL SetSourceDir(LPDROPSTRUCT lpds);	// wfdir.c
void FAR PASCAL UpdateSelection(HWND hwndLB);
DWORD FAR PASCAL GetVolShareExtent(HWND hWnd);		// wfdrives.c


BOOL FAR PASCAL WFQueryAbort(void);

void FAR PASCAL EnableFSC( void );
void FAR PASCAL DisableFSC( void );

void FAR PASCAL ResizeWindows(HWND hwndParent,WORD dxWindow, WORD dyWindow);
BOOL FAR PASCAL CheckDrive(HWND hwnd, int nDrive);
LONG FAR PASCAL FrameWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
BOOL FAR PASCAL AppCommandProc(WORD wParam, LONG lParam);
LONG FAR PASCAL TreeWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
LONG FAR PASCAL DriveWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
LONG FAR PASCAL DrivesWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
LONG FAR PASCAL VolumeWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
LONG FAR PASCAL TreeChildWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
LONG FAR PASCAL TreeControlWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
LONG FAR PASCAL DirWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
LONG FAR PASCAL SearchWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);

int FAR PASCAL DrivesDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL AssociateDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL SearchDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL RunDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL SelectDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL FontDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL SuperDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL AttribsDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL MakeDirDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL ExitDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL DiskLabelDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL ChooseDriveDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL FormatDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL Format2DlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL ProgressDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL DiskCopyDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL DiskCopy2DlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL ConnectDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL PreviousDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL OtherDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL SortByDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL IncludeDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL ConfirmDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
int FAR PASCAL AboutDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
void FAR PASCAL SaveWindows(HWND hwndMain);
int FAR PASCAL PutDate(register WORD wDate, PSTR szStr);
int FAR PASCAL PutTime(register WORD wTime, PSTR szStr);
int FAR PASCAL PutSize(DWORD dwSize, PSTR szOutStr);
int FAR PASCAL PutAttributes(register WORD wAttribute, register PSTR szStr);
BOOL FAR PASCAL CreateSavedWindows(void);
HWND FAR PASCAL CreateDirWindow(register PSTR szPath, BOOL bReplaceOpen, HWND hwndActive);
HWND FAR PASCAL CreateTreeWindow(PSTR szDir, int x, int y, int dx, int dy, int dxSplit);
void FAR PASCAL GetTreeWindows(HWND hwnd, PHWND phwndTree, PHWND phwndDir, PHWND hwndDrives);
HWND FAR PASCAL GetTreeFocus(HWND hWnd);
void FAR PASCAL SetTreeCase(HWND hWnd);
int  FAR PASCAL GetSplit(HWND hwnd);
HWND FAR PASCAL GetMDIChildFromDecendant(HWND hwnd);
int  FAR PASCAL GetDrive(HWND hwnd, POINT pt);
WORD FAR PASCAL IsNetDrive(int iDrive);
WORD FAR PASCAL IsCDRomDrive(int iDrive);
BOOL FAR PASCAL IsRamDrive(int wDrive);
WORD FAR PASCAL WFGetConnection(LPSTR,LPSTR,BOOL);
WORD FAR PASCAL NetCheck(PSTR,WORD);

void FAR PASCAL InitExtensions(void);

void FAR PASCAL NewTree(int iDrive, HWND hWnd);
int  FAR PASCAL FormatDiskette(HWND hwnd);
void FAR PASCAL NewFont(void);
HWND FAR PASCAL GetRealParent(HWND hwnd);
void FAR PASCAL WFHelp(HWND hwnd);
int  FAR PASCAL MessageFilter(int nCode, WORD wParam, LPMSG lParam);
void FAR PASCAL UpdateConnections(void);
WORD FAR PASCAL WFCopy(PSTR,PSTR);
WORD FAR PASCAL StartCopy(void);
WORD FAR PASCAL EndCopy(void);
void FAR PASCAL CopyCleanup(void);
void FAR PASCAL QualifyPath(PSTR);
int  FAR PASCAL CheckMultiple(PSTR pInput);
void FAR PASCAL wfYield(void);

LONG FAR PASCAL lmul(WORD w1, WORD w2);


#ifdef DEBUG

void FAR cdecl DebugF(LPSTR,...);
#define DEBUGF(foo) DebugF foo

void far pascal StackCheck(void);
#define STKCHK() StackCheck()

#else

#define DEBUGF(foo)
#define STKCHK()

#endif

#define TA_LOWERCASE	0x01
#define TA_BOLD		0x02
#define TA_ITALIC	0x04

/*--------------------------------------------------------------------------*/
/*									    */
/*  Global Externs							    */
/*									    */
/*--------------------------------------------------------------------------*/

extern BOOL	bNetAdmin;
extern BOOL	bMinOnRun;
extern BOOL	bReplace;
extern BOOL	wTextAttribs;
extern BOOL	bStatusBar;
extern BOOL	bExitWindows;
extern BOOL	bConfirmDelete;
extern BOOL	bConfirmSubDel;
extern BOOL	bConfirmReplace;
extern BOOL	bConfirmMouse;
extern BOOL	bConfirmFormat;
extern BOOL	bSaveSettings;
extern BOOL	bSearchSubs;
extern BOOL	bUserAbort;
extern BOOL	bConnect;
extern BOOL	bDisconnect;
extern BOOL	bFileSysChanging;
extern BOOL	fShowSourceBitmaps;
extern BOOL	bMultiple;
extern BOOL	bFSCTimerSet;
extern BOOL	bSaveSettings;


extern char	chFirstDrive;

extern char	szExtensions[];
extern char	szFrameClass[];
extern char	szTreeClass[];
extern char	szDriveClass[];
extern char	szDrivesClass[];
extern char	szVolumeClass[];
extern char	szTreeChildClass[];
extern char	szTreeControlClass[];
extern char	szDirClass[];
extern char	szSearchClass[];

extern char	szSaveSettings[];
extern char	szMinOnRun[];
extern char	szReplace[];
extern char	szLowerCase[];
extern char	szFaceWeight[];
extern char	szStatusBar[];
extern char	szCurrentView[];
extern char	szCurrentSort[];
extern char	szCurrentAttribs[];
extern char	szConfirmDelete[];
extern char	szConfirmSubDel[];
extern char	szConfirmReplace[];
extern char	szConfirmMouse[];
extern char	szConfirmFormat[];
extern char	szTreeKey[];
extern char	szDirKeyFormat[];
extern char	szWindow[];

extern char	szDefPrograms[];
extern char	szINIFile[];
extern char	szWindows[];
extern char	szPrevious[];
extern char	szSettings[];
extern char	szInternational[];
extern char	szStarDotStar[];
extern char	szNULL[];
extern char	szBlank[];
extern char	szEllipses[];
extern char	szReservedMarker[];
extern char	szNetwork[];

extern char	szDirsRead[32];
extern char	szCurrentFileSpec[];
extern char	szShortDate[];
extern char	szTime[];
extern char	sz1159[];
extern char	sz2359[];
extern char	szComma[2];
extern char	szDated[];
extern char	szListbox[];
extern char	szWith[];

extern char	szTheINIFile[64+12+3];
extern char	szTitle[128];
extern char	szMessage[MAXMESSAGELEN+1];
extern char	szSearch[MAXPATHLEN+1];
extern char	szStatusTree[80];
extern char	szStatusDir[80];
extern char	szOriginalDirPath[64+12+3];
extern char	szFace[];
extern char	szSize[];
extern char 	szAddons[];
extern char 	szUndelete[];
extern char	szWinfileHelp[];
extern char	szSaveSettings[];
extern char 	szBytes[10];
extern char 	szSBytes[10];


extern int	cKids;
extern int	cDrives;
extern int	dxDrive;
extern int	dyDrive;
extern int	dxDriveBitmap;
extern int	dyDriveBitmap;
extern int	dxEllipses;
extern int	dxBraces;
extern int	dxFolder;
extern int	dyFolder;
extern int	dyBorder;		/* System Border Width/Height	    */
extern int	dyBorderx2;		/* System Border Width/Height * 2   */
extern int	dyStatus;		/* Status Bar height		    */
extern int	dxStatusField;
extern int	dxText; 		/* System Font Width 'M'	    */
extern int	dyText; 		/* System Font Height		    */
extern int	dxFileName;
extern int	dyFileName;
extern int	dxFileDetails;
extern int	iFormatDrive;		/* Logical # of the drive to format */
extern int	iCurrentDrive;		/* Logical # of the drive to format */
extern int	nFloppies;		/* Number of Removable Drives	    */
extern int	rgiDrive[26];
extern int	rgiInt13Drive[26];
extern int	rgiDrivesOffset[26];
extern int	idViewChecked;
extern int	idSortChecked;
extern int	defTabStops[];
extern int	iSelHilite;
extern int	iTime;
extern int	iTLZero;
extern int	cDisableFSC;
extern int 	iReadLevel;
extern int	dxFrame;
extern int	dyTitle;
extern int	dxClickRect;
extern int	dyClickRect;
extern int	iNumWindows;

extern HANDLE	hAccel;
extern HANDLE	hAppInstance;

extern HBITMAP	hbmBitmaps;
extern HDC	hdcMem;

extern int 	iCurDrag;
extern HICON	hicoTree;
extern HICON	hicoTreeDir;
extern HICON	hicoDir;

extern HWND	hdlgProgress;
extern HWND	hwndFrame;
extern HWND	hwndLastActiveDir;
extern HWND	hwndMDIClient;
extern HWND	hwndSearch;
extern HWND	hwndDragging;		/* source window of DM */

extern PSTR	szPrograms;
extern PSTR	szDocuments;

extern WORD	wSuperDlgMode;
extern WORD	wCDROMIndex;
extern WORD	wDOSversion;
extern WORD	wHelpMessage;
extern WORD	wBrowseMessage;

extern WORD	wNewView;
extern WORD	wNewSort;
extern WORD	wNewAttribs;
extern WORD	xTreeMax; 

extern LONG lFreeSpace;
extern LONG lTotalSpace;

extern BOOL bPaintBackground;
extern BOOL bCancelTree;

extern HFONT hFont;
extern HFONT hFontStatus;

extern EXTENSION extensions[MAX_EXTENSIONS];
extern int iDeltaStart;
extern int iNumExtensions;
extern DWORD (FAR PASCAL *lpfpUndelete)(HWND, LPSTR);

extern FARPROC lpfpNextHook;
extern DWORD dwContext;
extern HANDLE hModUndelete;
extern WORD fFormatFlags;
extern WORD nLastDriveInd;
extern int nCopyMaxQueue;



/*--------------------------------------------------------------------------*/
/*									    */
/*  Defines								    */
/*									    */
/*--------------------------------------------------------------------------*/

#define TABCHAR 	    '\t'

#define DO_LISTOFFILES	    1L

#define WS_MDISTYLE	(WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | WS_SYSMENU | WS_CAPTION | WS_THICKFRAME | WS_MAXIMIZEBOX)
#define WS_DIRSTYLE	(WS_CHILD | LBS_SORT | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_EXTENDEDSEL | LBS_NOINTEGRALHEIGHT | LBS_WANTKEYBOARDINPUT)
#define WS_SEARCHSTYLE	(WS_DIRSTYLE | LBS_HASSTRINGS | WS_VSCROLL)


/* Extra Window Word Offsets */
#define GWW_TYPE	    0	// on szTreeClass            szSearchClass
				// > 0 Tree, -1 = search
#define GWW_HDTA	    0	// on             szDirClass

#define GWW_TABARRAY    2	// on		  szDirClass

#define GWW_VIEW	    2	// on szTreeClass            szSearchClass 
#define GWW_SORT	    4	// on szTreeClass            szSearchClass 
#define GWW_ATTRIBS	    6	// on szTreeClass            szSearchClass 

#define GWW_FSCFLAG	    8	// on szTreeClass            szSearchClass

#define GWW_LASTFOCUS	    10	// on szTreeClass    
#define GWW_SPLIT	    12	// on szTreeClass

#define GWW_HDTASEARCH	     10	// on			        szSearchClass
#define GWW_TABARRAYSEARCH   12	// on		            szSearchClass
#define GWW_LASTFOCUSSEARCH	 14	// on                   szSearchClass


#define GWW_CURDRIVEIND	    0	// current selection in drives window
#define GWW_CURDRIVEFOCUS   2	// current focus in drives window
#define GWW_PSTRVOLUME	    4	// PSTR to Volume/Share string

#define GWW_READLEVEL	    0	// iReadLevel for each tree control window



// GWW_TYPE numbers

#define TYPE_TREE	0	// and all positive numbers (drive number)
#define TYPE_SEARCH	-1


/* WM_FILESYSCHANGE message wParam value */
#define FSC_CREATE	    0
#define FSC_DELETE	    1
#define FSC_RENAME	    2
#define FSC_ATTRIBUTES	    3
#define FSC_NETCONNECT	    4
#define FSC_NETDISCONNECT   5
#define FSC_REFRESH	    6
#define FSC_MKDIR	    7
#define FSC_RMDIR	    8

#define WM_LBTRACKPT	    0x131

#define TC_SETDRIVE	    0x944
#define TC_GETCURDIR	    0x945
#define TC_EXPANDLEVEL	    0x946
#define TC_COLLAPSELEVEL    0x947
#define TC_GETDIR	    0x948
#define TC_SETDIRECTORY	    0x949
#define TC_TOGGLELEVEL      0x950

#define FS_CHANGEDISPLAY    (WM_USER+0x100)
#define FS_CHANGEDRIVES     (WM_USER+0x101)
#define FS_GETSELECTION     (WM_USER+0x102)
#define FS_GETDIRECTORY     (WM_USER+0x103)
#define FS_GETDRIVE	    (WM_USER+0x104)
#define WM_OWNERDRAWBEGIN   (WM_USER+0x105)
#define WM_OWNERDRAWEND	    (WM_USER+0x106)
#define FS_SETDRIVE	    (WM_USER+0x107)
#define FS_GETFILESPEC	    (WM_USER+0x108)
#define FS_SETSELECTION	    (WM_USER+0x109)

#define ATTR_READWRITE	    0x0000
#define ATTR_READONLY	    0x0001
#define ATTR_HIDDEN	    0x0002
#define ATTR_SYSTEM	    0x0004
#define ATTR_VOLUME	    0x0008
#define ATTR_DIR	    0x0010
#define ATTR_ARCHIVE	    0x0020
#define ATTR_USED	    0x003F
#define ATTR_PARENT	    0x0040	// my hack DTA bits
#define ATTR_LFN	    0x0080	// my hack DTA bits
#define ATTR_RWA	    (ATTR_READWRITE | ATTR_ARCHIVE)
#define ATTR_ALL	    (ATTR_READONLY | ATTR_HIDDEN | ATTR_SYSTEM | ATTR_DIR | ATTR_ARCHIVE)
#define ATTR_PROGRAMS	    0x0100
#define ATTR_DOCS	    0x0200
#define ATTR_OTHER	    0x0400
#define ATTR_EVERYTHING     (ATTR_ALL | ATTR_PROGRAMS | ATTR_DOCS | ATTR_OTHER | ATTR_PARENT)
#define ATTR_DEFAULT	    (ATTR_EVERYTHING & ~(ATTR_HIDDEN | ATTR_SYSTEM))
#define ATTR_HS	(ATTR_HIDDEN | ATTR_SYSTEM)


#define ATTR_RETURNED	    0x0080	/* used in DTA's by copy */

#define CD_PATH 	    0x0001
#define CD_VIEW 	    0x0002
#define CD_SORT 	    0x0003
#define CD_PATH_FORCE 	    0x0004
#define CD_SEARCHUPDATE	    0x0005
#define CD_ALLOWABORT	    0x8000

#define VIEW_NAMEONLY	    0x0000
#define VIEW_UPPERCASE	    0x0001
#define VIEW_SIZE	    0x0002
#define VIEW_DATE	    0x0004
#define VIEW_TIME	    0x0008
#define VIEW_FLAGS	    0x0010
#define VIEW_PLUSES	    0x0020
#define VIEW_EVERYTHING     (VIEW_SIZE | VIEW_TIME | VIEW_DATE | VIEW_FLAGS)

#define CBSECTORSIZE	    512

#define INT13_READ	    2
#define INT13_WRITE	    3

#define ERR_USER	    0xF000

/* Child Window IDs */
#define IDCW_DRIVES	    1
#define IDCW_DIR	    2
#define IDCW_TREELISTBOX    3
#define IDCW_TREECONTROL    5
#define IDCW_LISTBOX	    6	// list in search


#define HasDirWindow(hwnd)	GetDlgItem(hwnd, IDCW_DIR)
#define HasTreeWindow(hwnd)	GetDlgItem(hwnd, IDCW_TREECONTROL)
#define HasDrivesWindow(hwnd)	GetDlgItem(hwnd, IDCW_DRIVES)
#define GetSplit(hwnd) 		((int)GetWindowWord(hwnd, GWW_SPLIT))


/* Menu Command Defines */
#define IDM_FILE	    0
#define IDM_OPEN	    101
#define IDM_PRINT	    102
#define IDM_ASSOCIATE	    103
#define IDM_SEARCH	    104
#define IDM_RUN 	    105
#define IDM_MOVE	    106
#define IDM_COPY	    107
#define IDM_DELETE	    108
#define IDM_RENAME	    109
#define IDM_ATTRIBS	    110
#define IDM_MAKEDIR	    111
#define IDM_SELALL	    112
#define IDM_DESELALL	    113
#define IDM_UNDO	    114
#define IDM_EXIT	    115
#define IDM_SELECT	    116
#define IDM_UNDELETE	    117
#define IDM_DISK	    1
#define IDM_DISKCOPY	    201
#define IDM_LABEL	    202
#define IDM_FORMAT	    203
#define IDM_SYSDISK	    204
#define IDM_CONNECT	    205
#define IDM_DISCONNECT	    206
#define IDM_DRIVESMORE	    251
#define IDM_CONNECTIONS	    252
#define IDM_TREE	    2
#define IDM_EXPONE	    301
#define IDM_EXPSUB	    302
#define IDM_EXPALL	    303
#define IDM_COLLAPSE	    304
#define IDM_NEWTREE	    305
#define IDM_VIEW	    3
#define IDM_VNAME	    401
#define IDM_VDETAILS	    402
#define IDM_VOTHER	    403

#define IDM_BYNAME	    404
#define IDM_BYTYPE	    405
#define IDM_BYSIZE	    406
#define	IDM_BYDATE	    407

#define IDM_VINCLUDE	    409
#define IDM_REPLACE	    410

#define IDM_TREEONLY	    411
#define IDM_DIRONLY	    412
#define IDM_BOTH	    413
#define IDM_SPLIT	    414

#define IDM_OPTIONS	    4
#define IDM_CONFIRM	    501
#define IDM_LOWERCASE	    502
#define IDM_STATUSBAR	    503
#define IDM_MINONRUN	    504
#define IDM_ADDPLUSES	    505
#define IDM_EXPANDTREE	    506
#define IDM_FONT	    510
#define IDM_SAVESETTINGS    511

#define IDM_EXTENSIONS	    5
			      
#define IDM_WINDOW	    10		// IDM_EXTENSIONS + MAX_EXTENSIONS
#define IDM_CASCADE	    1001
#define IDM_TILE	    1002
#define IDM_REFRESH	    1003
#define IDM_ARRANGE	    1004
#define IDM_NEWWINDOW	    1005
#define IDM_CHILDSTART	    1006

#define IDM_HELP	    11		// IDM_WINDOW + 1
#define IDM_HELPINDEX	    1101
#define IDM_HELPKEYS	    0x001E
#define IDM_HELPCOMMANDS    0x0020
#define IDM_HELPPROCS	    0x0021
#define IDM_HELPHELP	    1102
#define IDM_ABOUT	    1103

#define BITMAPS		100
#define FILES_WIDTH	16
#define FILES_HEIGHT	16
#define DRIVES_WIDTH	27
#define DRIVES_HEIGHT	14

#define APPICON 	    200
#define TREEICON	    201
#define DIRICON 	    202
#define WINDOWSICON	    203
#define TREEDIRICON	    204

#define SINGLEMOVECURSOR	300	// move is even
#define MULTMOVECURSOR		302
#define SINGLECOPYCURSOR	301	// copy is odd
#define MULTCOPYCURSOR		303

#define APPCURSOR	    300
#define DIRCURSOR	    301
#define DOCCURSOR	    302
#define FILECURSOR	    304
#define FILESCURSOR	    305
#define SPLITCURSOR	    306

#define APPCURSORC	    310
#define DIRCURSORC	    311
#define DOCCURSORC	    312
#define FILECURSORC	    314
#define FILESCURSORC	    315

#define WFACCELTABLE	    400

#define FRAMEMENU	    500

/* Indexes into the mondo bitmap */
#define BM_IND_APP		0	
#define BM_IND_DOC		1
#define BM_IND_FIL		2
#define BM_IND_RO		3
#define BM_IND_DIRUP		4
#define BM_IND_CLOSE		5
#define BM_IND_CLOSEPLUS	6
#define BM_IND_OPEN		7
#define BM_IND_OPENPLUS		8
#define BM_IND_OPENMINUS	9
#define BM_IND_CLOSEMINUS	10
#define BM_IND_CLOSEDFS		11
#define BM_IND_OPENDFS		12

#define IDS_ENDSESSION		40	/* Must be > 32 */
#define IDS_ENDSESSIONMSG	41
#define IDS_COPYDISK		50
#define IDS_INSERTDEST		51
#define IDS_INSERTSRC		52
#define IDS_INSERTSRCDEST	53
#define IDS_FORMATTINGDEST	54
#define IDS_COPYDISKERR 	55
#define IDS_COPYDISKERRMSG	56
#define IDS_COPYDISKSELMSG	57
#define IDS_COPYSRCDESTINCOMPAT 58
#define IDS_PERCENTCOMP 	60
#define IDS_CREATEROOT		61
#define IDS_COPYSYSFILES	62
#define IDS_FORMATERR		63
#define IDS_FORMATERRMSG	64
//#define IDS_FORMATCURERR	65
#define IDS_FORMATCOMPLETE	66
#define IDS_FORMATANOTHER	67
#define IDS_FORMATCANCELLED	68
#define IDS_SYSDISK		70
#define IDS_SYSDISKRUSURE	71
#define IDS_SYSDISKERR		72
#define IDS_SYSDISKNOFILES	73
#define IDS_SYSDISKSAMEDRIVE	74
#define IDS_SYSDISKADDERR	75
#define IDS_NETERR		80
#define IDS_NETCONERRMSG	81
#define IDS_NETDISCONCURERR	82
#define IDS_NETDISCONWINERR	83
#define IDS_NETDISCON		84
#define IDS_NETDISCONRUSURE	85
#define IDS_NETDISCONERRMSG	86
#define IDS_FILESYSERR		90
#define IDS_ATTRIBERR		91
#define IDS_MAKEDIRERR		92
#define IDS_LABELDISKERR	93
#define IDS_SEARCHERR		94
#define IDS_SEARCHNOMATCHES	95
#define IDS_MAKEDIREXISTS	96
#define IDS_SEARCHREFRESH	97
#define IDS_ASSOCFILE		100
#define IDS_DRIVETEMP		101
#define IDS_EXECERRTITLE	110
#define IDS_UNKNOWNMSG		111
#define IDS_NOMEMORYMSG 	112
#define IDS_FILENOTFOUNDMSG	113
#define IDS_BADPATHMSG		114
#define IDS_MANYOPENFILESMSG	115
#define IDS_NOASSOCMSG		116
#define IDS_MULTIPLEDSMSG	117
#define IDS_ASSOCINCOMPLETE	118
#define IDS_MOUSECONFIRM	120
#define IDS_COPYMOUSECONFIRM	121
#define IDS_MOVEMOUSECONFIRM	122
#define IDS_EXECMOUSECONFIRM	123
#define IDS_WINFILE		124
#define IDS_ONLYONE		125
#define IDS_TREETITLE		126
#define IDS_SEARCHTITLE 	127
#define IDS_NOFILESTITLE	130
#define IDS_NOFILESMSG		131
#define IDS_TOOMANYTITLE	132
#define IDS_OOMTITLE		133
#define IDS_OOMREADINGDIRMSG	134
#define IDS_CURDIRIS		140
#define IDS_COPY		141
#define IDS_ANDCOPY		142
#define IDS_RENAME		143
#define IDS_ANDRENAME		144
#define IDS_FORMAT		145
#define IDS_FORMATSELDISK	146
//#define IDS_MAKESYSDISK 	147
#define IDS_DISCONNECT		148
#define IDS_DISCONSELDISK	149
#define IDS_CREATINGMSG 	150
#define IDS_REMOVINGMSG 	151
#define IDS_COPYINGMSG		152
#define IDS_RENAMINGMSG 	153
#define IDS_MOVINGMSG		154
#define IDS_DELETINGMSG 	155
#define IDS_PRINTINGMSG 	156
#define IDS_NOSUCHDRIVE 	160
#define IDS_MOVEREADONLY	161
#define IDS_RENAMEREADONLY	162
#define IDS_CONFIRMREPLACE	163
#define IDS_CONFIRMREPLACERO	164	/* Confirm/readonly */
#define IDS_CONFIRMRMDIR	165	/* Must be confirm + 1 */
#define IDS_CONFIRMRMDIRRO	166
#define IDS_CONFIRMDELETE	167
#define IDS_CONFIRMDELETERO	168
#define IDS_COPYINGTITLE	169
#define IDS_REMOVINGDIRMSG	170
#define IDS_STATUSMSG		180
#define IDS_DIRSREAD		181
#define IDS_DRIVEFREE		182
#define IDS_SEARCHMSG		183
#define IDS_DRIVE		184
#define IDS_SELECTEDFILES	185
#define IDS_NETDISCONOPEN	186
#define IDS_STATUSMSG2		187
#define IDS_DRIVENOTREADY	188
#define IDS_UNFORMATTED		189

#define IDS_CANTPRINTTITLE	190
#define IDS_PRINTFNF		191
#define IDS_PRINTDISK		192
#define IDS_PRINTMEMORY 	193
#define IDS_PRINTERROR		194
#define IDS_TREEABORT		195
#define IDS_TREEABORTTITLE	196
#define IDS_DESTFULL		197
#define	IDS_WRITEPROTECTFILE	198
#define IDS_FORMATQUICKFAILURE	199

#define IDS_OS2APPMSG		200
#define IDS_NEWWINDOWSMSG	201
#define IDS_PMODEONLYMSG	202

#define IDS_DDEFAIL		203

#define IDS_FORMATCONFIRM	210
#define IDS_FORMATCONFIRMTITLE	211
#define IDS_DISKCOPYCONFIRM	212
#define IDS_DISKCOPYCONFIRMTITLE	213
#define IDS_CLOSE		214
#define IDS_UNDELETE		215
#define IDS_CONNECT		216
#define IDS_CONNECTIONS		217
#define IDS_PATHNOTTHERE	218
#define IDS_PROGRAMS		219
#define IDS_ASSOCIATE		220
#define IDS_RUN                 221
#define IDS_PRINTERRTITLE       222
#define IDS_WINHELPERR          223
#define IDS_NOEXEASSOC          224
#define IDS_ASSOCNOTEXE         225
#define IDS_ASSOCNONE           226
#define IDS_NOFILES             227
#define IDS_PRINTONLYONE        228
#define IDS_COMPRESSEDEXE       229
#define IDS_INVALIDDLL	        230
#define IDS_SHAREERROR	        231
#define IDS_CREATELONGDIR       232
#define IDS_CREATELONGDIRTITLE  233
#define IDS_BYTES		234
#define IDS_SBYTES		235
#define IDS_NOCOPYTOCLIP	236

#define IDS_DRIVEBASE		300
#define IDS_12MB		(300 + DS96)
#define IDS_360KB		(300 + DS48)
#define IDS_144MB		(300 + DS144M)
#define IDS_720KB		(300 + DS720KB)
#define IDS_288MB		(300 + DS288M)
#define IDS_DEVICECAP		(300 + DS288M + 1)


#define IDS_FFERR_MEM		400
#define IDS_FFERR_USERABORT	401
#define IDS_FFERR_SRCEQDST	402
#define IDS_FFERR_SECSIZE	403
#define IDS_FFERR_DRIVETYPE	404
//#define IDS_FFERR_BADTRACK	405
//#define IDS_FFERR_WRITEBOOT 	406
//#define IDS_FFERR_WRITEFAT	407
//#define IDS_FFERR_WRITEROOT	408
#define IDS_FFERR_SYSFILES	409
#define IDS_FFERR_MEDIASENSE	410
#define IDS_FFERR		411

#define IDS_OPENINGMSG          420
#define IDS_CLOSINGMSG          421
#define IDS_TOOMANYWINDOWS      422


#define IDS_COPYERROR	    1000
#define IDS_VERBS	    1010
#define IDS_ACTIONS	    1020
#define IDS_REPLACING	    1030
#define IDS_CREATING	    1031
#define IDS_REASONS	    1040	// error codes strings (range += 255)

#ifdef JAPAN
#define IDS_KKCOPYFROM	    2000
#define IDS_KKCOPYTO	    2001
#define IDS_KKRENAMEFROM    2002
#define IDS_KKRENAMETO	    2003
#define IDS_KKCOPYFROMNSC   2004
#endif

#define DE_INVFUNCTION	    0x01	// DOS error codes (int21 returns)
#define DE_FILENOTFOUND     0x02
#define DE_PATHNOTFOUND     0x03
#define DE_NOHANDLES	    0x04
#define DE_ACCESSDENIED     0x05
#define DE_INVHANDLE	    0x06
#define DE_INSMEM	    0x08
#define DE_INVFILEACCESS    0x0C
#define DE_DELCURDIR	    0x10
#define DE_NOTSAMEDEVICE    0x11
#define DE_NODIRENTRY	    0x12

#define DE_WRITEPROTECTED   0x13	// extended error start here
#define DE_CRCDATAERROR     0x17
#define DE_SEEKERROR        0x19
#define DE_SECTORNOTFOUND   0x1b
#define DE_WRITEFAULT       0x1d
#define DE_READFAULT        0x1e
#define DE_GENERALFAILURE   0x1f
#define DE_SHARINGVIOLATION 0x20
#define DE_ACCESSDENIEDNET  0x41

#define DE_NODISKSPACE	    0x70	// our own error codes
#define DE_SAMEFILE	    0x71
#define DE_MANYSRC1DEST     0x72
#define DE_DIFFDIR	    0x73
#define DE_ROOTDIR	    0x74
#define DE_OPCANCELLED	    0x75
#define DE_DESTSUBTREE	    0x76
#define DE_WINDOWSFILE	    0x77
#define DE_ACCESSDENIEDSRC  0x78
#define DE_PATHTODEEP       0x79
#define DE_MANYDEST         0x7A
#define DE_RENAMREPLACE     0x7B
#define DE_HOWDIDTHISHAPPEN 0xFF	// internal error

#define ERRORONDEST	    0x80	// indicate error on destination file


#include "wfdlgs.h"

// struct for save and restore of window positions

typedef struct {
	char szDir[MAXPATHLEN];
	RECT rc;
	POINT pt;
	WORD sw;
	WORD view;
	WORD sort;
	WORD attribs;
	WORD split;
} SAVE_WINDOW, NEAR *PSAVE_WINDOW;


#define SC_SPLIT	100
