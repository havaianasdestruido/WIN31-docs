/****************************************************************************/
/*									    */
/*  PROGMAN.H - 							    */
/*									    */
/*	Include for the Windows Program Manager 			    */
/*									    */
/****************************************************************************/

#ifdef JAPAN
// See routine in progman.c
#define LoadString _LoadString
#endif

#define WIN31
#include "windows.h"
#include "userproc.h"
#include "pmhelp.h"
#include <shellapi.h>
#include "commdlg.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  Typedefs								    */
/*									    */
/*--------------------------------------------------------------------------*/

typedef struct tagITEM
  {
    struct tagITEM *pNext;		/* link to next item */
    int 	    iItem;		/* index in group */
    HANDLE	    hLastRun;		/* most recent instance run */
    RECT	    rcIcon;		/* icon rectangle */
    RECT	    rcTitle;		/* title rectangle */
  } ITEM, *PITEM;

typedef struct tagGROUP
  {
    struct tagGROUP *pNext;		/* link to next group		 */
    HWND	    hwnd;		/* hwnd of group window 	 */
    HANDLE	    hGroup;		/* global handle of group object */
    PITEM	    pItems;		/* pointer to first item	 */
    char	    *szPath;		/* path of group file		 */
    WORD	    wIndex;		/* index in PROGMAN.INI of group */
    BOOL	    fRO;		/* group file is readonly	 */
    LONG	    dwTime;		/* timestamp of the group file	 */
    HBITMAP	    hbm;		/* bitmap 'o icons               */
  } GROUP;
typedef GROUP *PGROUP;

/* .GRP File format structures -
 */
typedef struct tagGROUPDEF
  {
    DWORD	  dwMagic;	      /* magical bytes 'PMCC' */
    WORD	  wCheckSum;	      /* adjust this for zero sum of file */
    WORD	  cbGroup;	      /* length of group segment */
    WORD	  nCmdShow;	      /* min, max, or normal state */
    RECT	  rcNormal;	      /* rectangle of normal window */
    POINT	  ptMin;	      /* point of icon */
    WORD	  pName;	      /* name of group */
				    /* these four change interpretation */
    WORD	  cxIcon;	      /* width of icons */
    WORD	  cyIcon;	      /* hieght of icons */
    WORD	  wIconFormat;	      /* planes and BPP in icons */
    WORD	  wReserved;	      /* This word is no longer used. */

    WORD	  cItems;	      /* number of items in group */
    WORD	  rgiItems[1];	      /* array of ITEMDEF offsets */
  } GROUPDEF;
typedef GROUPDEF FAR	*LPGROUPDEF;

typedef struct tagITEMDEF
  {
    POINT	  pt;		      /* location of item icon in group */
                                      // NB This is read when a group is
                                      // loaded and updated when a group is
                                      // written.  All painting/moving is
                                      // done using the icon and title rects
                                      // in an ITEM.  So if you want to know
                                      // where an item is use it's icon rect
                                      // not it's point.
    WORD	  iIcon;	      /* index of item icon */
    WORD	  cbHeader;	      /* size of icon header */
    WORD	  cbANDPlane;	      /* size of and part of icon */
    WORD	  cbXORPlane;	      /* size of xor part of icon */
    WORD	  pHeader;	      /* file offset of icon header */
    WORD	  pANDPlane;	      /* file offset of AND plane */
    WORD	  pXORPlane;	      /* file offset of XOR plane */
    WORD	  pName;	      /* file offset of name string */
    WORD	  pCommand;	      /* file offset of command string */
    WORD	  pIconPath;	      /* file offset of icon path */
  } ITEMDEF;
typedef ITEMDEF FAR	*LPITEMDEF;

/* the pointers in the above structures are short pointers relative to the
 * beginning of the segments.  This macro converts the short pointer into
 * a long pointer including the proper segment/selector value.	It assumes
 * that its argument is an lvalue somewhere in a group segment, for example,
 * PTR(lpgd->pName) returns a pointer to the group name, but k=lpgd->pName;
 * PTR(k) is obviously wrong as it will use either SS or DS for its segment,
 * depending on the storage class of k.
 */
#define PTR(wd) ((LPSTR)MAKELONG((wd),HIWORD((LPSTR)&wd)))

/* PTR2 is used for those cases where a variable already contains an offset
 * (The "case that doesn't work", above)
 */
#define PTR2(lp,offset) ((LPSTR)MAKELONG(offset,HIWORD(lp)))

/* this macro is used to retrieve the i-th item in the group segment.  Note
 * that this pointer will NOT be NULL for an unused slot.
 */
#define ITEM(lpgd,i) ((LPITEMDEF)PTR(lpgd->rgiItems[i]))

/*--------------------------------------------------------------------------*/
/*									    */
/*  Tag Stuff								    */
/*									    */
/*--------------------------------------------------------------------------*/

typedef struct _tag
  {
    WORD wID;			// tag identifier
    WORD wItem; 		// item the tag belongs to
    WORD cb;			// size of record, including id and count
    BYTE rgb[1];
  } TAG, FAR * LPTAG;

#define TAG_MAGIC GROUP_MAGIC

    /* range 8000 - 80FF > global
     * range 8100 - 81FF > per item
     * all others reserved
     */

#define ID_MAINTAIN		0x8000
    /* bit used to indicate a tag that should be kept even if the writer
     * doesn't recognize it.
     */

#define ID_MAGIC		0x8000
    /* data: the string 'TAGS'
     */

#define ID_WRITERVERSION	0x8001
    /* data: string in the form [9]9.99[Z].99
     */

#define ID_APPLICATIONDIR	0x8101
    /* data: ASCIZ string of directory where application may be
     * located.
     * this is defined as application dir rather than default dir
     * since the default dir is explicit in the 3.0 command line and
     * must stay there.  The true "new information" is the application
     * directory.  If not present, search the path.
     */

#define ID_HOTKEY		0x8102
    /* data: WORD hotkey index
     */

#define ID_MINIMIZE		0x8103
    /* data none
     */

#define ID_LASTTAG		0xFFFF
    /* the last tag in the file
     */

/*--------------------------------------------------------------------------*/
/*									    */
/*  External Functions							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* KERNEL */
DWORD FAR PASCAL GetCurPID(WORD, WORD);
DWORD FAR PASCAL GetEMSFree();

/* USER */
WORD  FAR PASCAL GetInternalWindowPos(HWND, LPRECT, LPPOINT);
BOOL  FAR PASCAL SetInternalWindowPos(HWND, WORD, LPRECT, LPPOINT);
DWORD FAR PASCAL DumpIcon(LPSTR lpIcon, WORD FAR *lpHeaderSize, LPSTR FAR *lplpANDplane, LPSTR FAR *lplpXORplane);

#ifdef DEBUG
void FAR cdecl	DebugF(LPSTR,...);
#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  Function Templates							    */
/*									    */
/*--------------------------------------------------------------------------*/


/* PMDOS.ASM */
BOOL  FAR PASCAL IsReadOnly(LPSTR);
BOOL  FAR PASCAL PathType(LPSTR);
LONG  FAR PASCAL GetDOSErrorCode( void );
int   FAR PASCAL GetCurrentDrive(void);
int   FAR PASCAL GetCurrentDirectory(WORD, LPSTR);
int   FAR PASCAL SetCurrentDirectory(LPSTR);
BOOL  FAR PASCAL IsRemoteDrive(int);
BOOL  FAR PASCAL IsRemovableDrive(int);
int   FAR PASCAL DosDelete(LPSTR);
int   FAR PASCAL DosRename(LPSTR, LPSTR);
LPSTR FAR PASCAL lmemmove(LPSTR, LPSTR, WORD);
DWORD FAR PASCAL FileTime(HANDLE);

int   FAR PASCAL MyMessageBox(HWND hWnd, WORD idTitle, WORD idMessage, PSTR psz, WORD wStyle);
BOOL  FAR PASCAL AppInit(HANDLE hInstance, HANDLE hPrevInstance, LPSTR lpszCmdLine, int nCmdShow);
void  FAR PASCAL SpiffUp(PSTR szString, BOOL bStripParms);
void  FAR PASCAL BuildDescription(LPSTR szName, LPSTR szPath);
WORD  FAR PASCAL ExecProgram(LPSTR szCmd, LPSTR szPath, BOOL bLoad);
void  FAR PASCAL ExecItem(PGROUP,PITEM,BOOL, BOOL);
WORD  FAR PASCAL SelectionType(void);
BOOL  FAR PASCAL ProgmanCommandProc(HWND hWnd, WORD wParam, LONG lParam);
void  FAR PASCAL WriteINIFile(void);
void  FAR PASCAL ArrangeItems(HWND);
void  FAR PASCAL WriteGroupsSection(void);
void  FAR PASCAL DDEMsgProc(HWND, WORD, WORD, LONG);

void NEAR PASCAL WritePrivateProfileWord(LPSTR lpszKey, WORD wParam);
LPGROUPDEF FAR PASCAL LockGroup(HWND);
void  FAR PASCAL UnlockGroup(HWND);
BOOL  FAR PASCAL SaveGroup(HWND);
LPITEMDEF FAR PASCAL LockItem(PGROUP, PITEM);
HICON FAR PASCAL GetItemIcon(HWND, PITEM);
HWND  FAR PASCAL LoadGroupWindow(PSTR pGroupFile, WORD wIndex);
PITEM FAR PASCAL CreateNewItem(HWND,LPSTR,LPSTR,LPSTR,LPSTR,WORD,BOOL,WORD,HICON,LPPOINT,BOOL);
HWND  FAR PASCAL CreateNewGroup(PSTR,PSTR);
void  FAR PASCAL DeleteItem(PGROUP, PITEM);
void  FAR PASCAL DeleteGroup(HWND hwndGroup);
void  FAR PASCAL ChangeGroupTitle(HWND hwndGroup, LPSTR lpName);
void  FAR PASCAL ForceUniqueFilename(PSTR);
void  FAR PASCAL CreateItemIcons(HWND hwndGroup);
void  FAR PASCAL GetItemText(PGROUP,PITEM,LPSTR,int);
void  FAR PASCAL InvalidateIcon(PGROUP,PITEM);
void  FAR PASCAL ComputeIconPosition(PGROUP,POINT,LPRECT,LPRECT,LPSTR);
void  FAR PASCAL CalcGroupScrolls(HWND);
BOOL  FAR PASCAL GroupCheck(PGROUP);
void  FAR PASCAL UnloadGroupWindow(HWND);
void  FAR PASCAL NukeIconBitmap(PGROUP pGroup);

WORD  FAR PASCAL GroupFlag(PGROUP,PITEM,WORD);
WORD  FAR PASCAL FlagGroup(PGROUP,PITEM,WORD,WORD);
WORD  FAR PASCAL GetGroupTag(PGROUP,PITEM,WORD,LPSTR,WORD);

void  FAR PASCAL LoadAllGroups(void);

PITEM FAR PASCAL DuplicateItem(PGROUP,PITEM,PGROUP,LPPOINT);

void  FAR PASCAL GetItemCommand(PGROUP,PITEM,LPSTR,LPSTR);

BOOL  FAR PASCAL RegisterHotKey(HANDLE);

LONG  FAR PASCAL GroupWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL ProgmanWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);

WORD  FAR PASCAL MyDialogBox(WORD idDialog, HWND hwndOwner, FARPROC lpfnDlg);

LONG  FAR PASCAL ChooserDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL BrowseDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL RunDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL ExitDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL IconDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL NewItemDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL NewGroupDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL MoveItemDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL CopyItemDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL EditItemDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL EditGroupDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
BOOL  FAR PASCAL HotKeyDlgProc(HWND, WORD, WORD, DWORD);
void  FAR PASCAL HandleDosApps
    (
    PSTR sz  // Full path sans arguments.
    );
BOOL  FAR PASCAL ValidatePath
    (
    HWND hDlg, 
    PSTR szPath,        // Path to item
    PSTR szExePath,     // Path to associated exe.
    PSTR szDir          // Path to working directory.
    );      
VOID FAR PASCAL GetDirectoryFromPath
    (
    PSTR szFilePath,    // Full path to a file.
    PSTR szDir          // Directory returned in here, the buffer is assumed 
                        // to be as big as szFilePath.
    );   
void FAR PASCAL TagExtension
    (
    PSTR szPath,
    WORD cbPath
    );
PSTR FAR PASCAL GetFilenameFromPath
    (
    PSTR szPath
    );    
void FAR PASCAL StripArgs
    (
    PSTR szCmmdLine     // A command line.
    );
BOOL FAR PASCAL ValidPathDrive
    // Check the drive letter of the given path (if it has one).
    (
    LPSTR lpstr
    );
VOID FAR PASCAL StartupGroup(HWND hwnd);
void FAR PASCAL PMHelp(HWND hwnd);
int FAR PASCAL MessageFilter(int nCode, WORD wParam, LPMSG lpMsg);
VOID FAR PASCAL RemoveLeadingSpaces(PSTR sz);
VOID FAR PASCAL BringItemToTop(PGROUP pGroup, PITEM pItem, BOOL fUpdate);

int FAR PASCAL atoi(LPSTR lp);


/*--------------------------------------------------------------------------*/
/*									    */
/*  Defines								    */
/*									    */
/*--------------------------------------------------------------------------*/

#define CITEMSMAX 50

/* magic number for .GRP file validation
 */
#define GROUP_EVIL_MAGIC	0x43434D50L  /* 'PMCC' */
// #define GROUP_MAGIC		   0x31334D50L	/* 'PM31' */
#define GROUP_MAGIC		GROUP_EVIL_MAGIC

#define SHOVEIT(x)		(MAKELONG((x),0))

#define LBS_MYSTYLE		(LBS_NOTIFY | LBS_OWNERDRAWFIXED | WS_VSCROLL)

#ifdef JAPAN
#define MAXTITLELEN		42	/* Length of MessageBox titles */
#else
#define MAXTITLELEN		50	/* Length of MessageBox titles */
#endif
#define MAXMESSAGELEN		256	/* Length of MessageBox messages */
#define MAXITEMNAMELEN		40
#define MAXITEMPATHLEN		64+16+48 /* Path + 8.3 + Drive(colon) + arguments */
#define MAXGROUPNAMELEN 	30

#define NSLOTS			1	/* initial number of items entries */

#define FIO_READ		0
#define FIO_WRITE		1
#define FIO_READWRITE		2

#define PATH_INVALID		0
#define PATH_FILE		1
#define PATH_DIR		2

#define CCHGROUP		5 // length of the string "Group"

#define CGROUPSMAX              40      // The max number of groups allowed.

#define TYPE_ITEM		0
#define TYPE_GROUP		1

/* Resource Numbers */
#define GROUPICON		1
#define ITEMICON		2
#define PROGMANICON		3
#define PMACCELS		4
#define PROGMANMENU		5
#define DOSAPPICON		6
#define WORDICON		7
#define WINDOWSICON		31944		/* Should be large */

#define ITEMLISTBOX		1

#define GWW_PGROUP		0

#define OBJ_ITEM		1

#define DRAG_SWP		1
#define DRAG_COPY		2

/* DDE Messaging Stuff */
#define ACK_POS 		0x8000
#define ACK_NEG 		0x0000

// message sent to indicate another instance has been exec'd
#define WM_EXECINSTANCE 	(WM_USER+100)

// message sent to reload a group
#define WM_RELOADGROUP		(WM_USER+101)
// message sent to delete a group
#define WM_UNLOADGROUP		(WM_USER+102)

// Lock errors
#define LOCK_LOWMEM             1
#define LOCK_FILECHANGED        2

/* Menu Command Defines */
#define IDM_FILE		0
#define IDM_NEW 		101
#define IDM_OPEN		102
#define IDM_MOVE		103
#define IDM_COPY		104
#define IDM_DELETE		105
#define IDM_PROPS		106
#define IDM_RUN 		107
#define IDM_EXIT		108
#define IDM_SAVE		109
#define IDM_OPTIONS		1
#define IDM_AUTOARRANGE 	201
#define IDM_MINONRUN		202
#define IDM_HOTKEY		203
#define IDM_SAVESETTINGS	204
#define IDM_WINDOW		2
#define IDM_CASCADE		301
#define IDM_TILE		302
#define IDM_ARRANGEICONS	303
#define IDM_HELP		3
#define IDM_HELPINDEX		401
#define IDM_HELPHELP		402
#define IDM_ABOUT		403
#define IDM_HELPSEARCH          404
#define IDM_HELPTUTORIAL        405
#define IDM_CHILDSTART		500

/* StringTable Defines */
#define IDS_APPTITLE		1
#define IDS_PMCLASS		2
#define IDS_GROUPCLASS		3
#define IDS_ITEMCLASS		4
#define IDS_DATAFILE		5
#define IDS_INIFILE		6
#define IDS_SETTINGS		7
#define IDS_CONFIRMDELTITLE	40	/* Must be > 32 */
#define IDS_CONFIRMDELITEMMSG	41
#define IDS_CONFIRMDELGROUPMSG	42
#define IDS_NOICONSTITLE	50
#define IDS_NOICONSMSG		51
#define IDS_BADPATHTITLE	52
#define IDS_BADPATHMSG		53
#define IDS_NETPATHTITLE	54
#define IDS_REMOVEPATHTITLE	55
#define IDS_PATHWARNING 	56
#define IDS_EXECERRTITLE	60
#define IDS_UNKNOWNMSG		61
#define IDS_NOMEMORYMSG 	62
#define IDS_FILENOTFOUNDMSG	63
#define IDS_MANYOPENFILESMSG	64
#define IDS_NOASSOCMSG		65
#define IDS_MULTIPLEDSMSG	66
#define IDS_ASSOCINCOMPLETE	67
#define IDS_COPYDLGTITLE	70
#define IDS_COPYDLGTITLE1	71
#define IDS_GROUPS		72
#define IDS_NOGRPFILE		73
#define IDS_LOWMEM		74
#define IDS_BADFILE		75
#define IDS_CANTWRITEGRP	76
#define IDS_GROUPFILEERR	77
#define IDS_GRPISRO		78
#define IDS_EXTRACTERROR	79
#define IDS_EEGROUPRO		80
#define IDS_OOMEXITTITLE	110
#define IDS_OOMEXITMSG		111
#define IDS_GROUPRO		112
#define IDS_CANTRENAMETITLE	113
#define IDS_CANTRENAMEMSG	114
#define IDS_TOOMANYITEMS	115
#define IDS_OS2APPMSG		116
#define IDS_NEWWINDOWSMSG	117
#define IDS_PMODEONLYMSG	118
#define IDS_ALREADYLOADED	119
#define IDS_STARTUP		120
#define IDS_PLUS		121
#define IDS_GRPHASCHANGED	122
#define IDS_NONE		123
#define IDS_EXIT		124
#define IDS_DUPHOTKEYTTL	125
#define IDS_DUPHOTKEYMSG	126
#define IDS_BROWSE		127
#define IDS_NEWITEMPROGS        128
#define IDS_PROPERTIESPROGS     129
#define IDS_CHNGICONPROGS       130
#define IDS_TOOMANYGROUPS       131
#define IDS_INIFILEERROR        132
#define IDS_ACCESSDENIED	133
#define IDS_DDEFAIL		134
#define IDS_LOWMEMONINIT        135
#define IDS_PIFINIFILE          136
#define IDS_PIFSECTION          137
#define IDS_EXECSETUP           138
#define IDS_WINHELPERR          139

#define IDS_BADPATHMSG2		141
#define IDS_BADPATHMSG3		142
#define IDS_LOWMEMONEXIT        143
#define IDS_WININIERR           144
#define IDS_STARTUPERR          145
#define IDS_CMDLINEERR          146
#define IDS_ITEMINGROUP         147
#define IDS_LOWMEMONEXTRACT     148
#define IDS_DEFICONSFILE        149
#define IDS_COMPRESSEDEXE       150
#define IDS_INVALIDDLL          151
#define IDS_SHAREERROR          152
#define IDS_CANTWRITEGRPDISK	153
#define IDS_COMMDLGLOADERR      154
#define IDS_NOICONSMSG1		155
#define IDS_NOGRPFILE2          156
#define IDS_TUTORNOTFOUND	157

#ifdef JAPAN
// This is for "copy program" dialog box
#define IDS_COPYFROMSTRING	1100
#define IDS_COPYTOSTRING	1101
#endif

#include "pmdlg.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  Global Externs							    */
/*									    */
/*--------------------------------------------------------------------------*/

extern BOOL	    bLoadIt;
extern BOOL	    bMinOnRun;
extern BOOL	    bArranging;
extern BOOL	    bAutoArrange;
extern BOOL	    bAutoArranging;
extern BOOL	    bExitWindows;
extern BOOL	    bSaveSettings;
extern BOOL	    bIconTitleWrap;
extern BOOL	    bScrolling;
extern BOOL	    bLoadEvil;
extern BOOL	    bMove;
extern BOOL	    bInDDE;
extern BOOL	    fInExec;
extern BOOL	    fNoRun;
extern BOOL	    fNoClose;
extern BOOL	    fNoSave;
extern BOOL         fNoFileMenu;
extern BOOL         fLowMemErrYet;
extern BOOL         fExiting;
extern BOOL         fErrorOnExtract;

extern char	    szNULL[];
extern char	    szStarDotEXE[];
extern char	    szDefPrograms[];
extern char	    szGroups[];
extern char	    szProgman[];
extern char         szProgmanExe[];
extern char	    szWindows[];
extern char	    szAutoArrange[];
extern char	    szSaveSettings[];
extern char	    szMinOnRun[];
//extern char	      szShortcut[];
extern char	    szSettings[];
extern char	    szINIFile[13];
extern char	    szOrder[];
extern char	    szTitle[];
extern char	    szRestrict[];
extern char	    szNoFileMenu[];
extern char	    szNoRun[];
extern char	    szNoSave[];
extern char	    szNoClose[];
extern char	    szEditLevel[];
extern char         szSystemBoot[];
extern char         szSystemDisplay[];
extern char	    szMessage[MAXMESSAGELEN+1];
extern char	    szNameField[MAXITEMPATHLEN+1];
extern char	    szPathField[MAXITEMPATHLEN+1];
extern char	    szIconPath[MAXITEMPATHLEN+1];
extern char	    szDirField[];
extern char	    szOriginalDirectory[];
extern char	    szWindowsDirectory[];
extern char	    szSystemIni[];
extern char	    szRegisterPenApp[];

extern char	    szOOMExitMsg[64];
extern char	    szOOMExitTitle[32];

extern HANDLE	    hAccel;
extern HANDLE	    hAppInstance;
extern HANDLE       hCommdlg;

extern HICON	    hDlgIcon;
extern HICON	    hItemIcon;
extern HANDLE	    hIconGlobal;
extern DWORD	    dwIconGlobalSize;


extern HWND	    hwndProgman;
extern HWND	    hwndMDIClient;

extern int	    nGroups;
extern int	    dyBorder;
extern int	    iDlgIcon;
extern int	    cxIcon;
extern int	    cyIcon;
extern int	    cxIconSpace;
extern int	    cyIconSpace;
extern int	    cxArrange;
extern int	    cyArrange;
extern int	    cxOffset;
extern int	    cyOffset;

extern WORD	    wPendingInstance;
extern WORD	    wPendingHotKey;
extern WORD	    wPendingWindow;
extern WORD	    wEditLevel;
extern WORD         wLockError;
extern WORD         wOtherWindowCreatedMessage;
extern WORD         wActivateShellWindowMessage;
        
extern PGROUP	    pGSave;
extern PGROUP	    pFirstGroup;
extern PGROUP	    pCurrentGroup;
extern PGROUP	    *pLastGroup;
extern PGROUP	    pExecingGroup;

extern PITEM	    pExecingItem;

extern PSTR	    szPrograms;

extern RECT	    rcDrag;
extern HWND         hwndDrag;

extern WORD	    wNewSelection;

extern HFONT hFontTitle;

extern WORD	wHelpMessage;		// stuff for help
extern WORD	wBrowseMessage;		// stuff for help
extern WORD	wMenuID;
extern DWORD	dwMenuBits;
extern DWORD	dwContext;
extern FARPROC	lpfpNextHook;
extern BOOL (FAR PASCAL *lpfnGOFN)(LPOPENFILENAME);      // Commdlgs GetOpenFileName routine.
extern char	szProgmanHelp[];


#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif
