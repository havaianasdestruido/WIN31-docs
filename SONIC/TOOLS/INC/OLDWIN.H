/****************************************************************************/
/*									    */
/*  WINDOWS.H - 							    */
/*									    */
/*	Include file for Windows 3.0 applications			    */
/*									    */
/****************************************************************************/

/*  If defined, the following flags inhibit definition
 *     of the indicated items.
 *
 *  NOGDICAPMASKS     - CC_*, LC_*, PC_*, CP_*, TC_*, RC_
 *  NOVIRTUALKEYCODES - VK_*
 *  NOWINMESSAGES     - WM_*, EM_*, LB_*, CB_*
 *  NOWINSTYLES       - WS_*, CS_*, ES_*, LBS_*, SBS_*, CBS_*
 *  NOSYSMETRICS      - SM_*
 *  NOMENUS	      - MF_*
 *  NOICONS	      - IDI_*
 *  NOKEYSTATES       - MK_*
 *  NOSYSCOMMANDS     - SC_*
 *  NORASTEROPS       - Binary and Tertiary raster ops
 *  NOSHOWWINDOW      - SW_*
 *  OEMRESOURCE       - OEM Resource values
 *  NOATOM	      - Atom Manager routines
 *  NOCLIPBOARD       - Clipboard routines
 *  NOCOLOR	      - Screen colors
 *  NOCTLMGR	      - Control and Dialog routines
 *  NODRAWTEXT	      - DrawText() and DT_*
 *  NOGDI	      - All GDI defines and routines
 *  NOKERNEL	      - All KERNEL defines and routines
 *  NOUSER	      - All USER defines and routines
 *  NOMB	      - MB_* and MessageBox()
 *  NOMEMMGR	      - GMEM_*, LMEM_*, GHND, LHND, associated routines
 *  NOMETAFILE	      - typedef METAFILEPICT
 *  NOMINMAX	      - Macros min(a,b) and max(a,b)
 *  NOMSG	      - typedef MSG and associated routines
 *  NOOPENFILE	      - OpenFile(), OemToAnsi, AnsiToOem, and OF_*
 *  NOSCROLL	      - SB_* and scrolling routines
 *  NOSOUND	      - Sound driver routines
 *  NOTEXTMETRIC      - typedef TEXTMETRIC and associated routines
 *  NOWH	      - SetWindowsHook and WH_*
 *  NOWINOFFSETS      - GWL_*, GCL_*, associated routines
 *  NOHELP            - Help engine interface.
 *  NOPROFILER	      - Profiler interface.
 *  NODEFERWINDOWPOS  - DeferWindowPos routines
 *  NODRIVERS         - Installable driver defines
 *  NODBCS            - DBCS support stuff.
 *  NOSYSPARAMSINFO   - SystemParameterInfo (SPI_*)
 *  NOSCALABLEFONT    - Scalable font prototypes and data structures
 *
 *  USECOMM           - Include COMM driver routines
 *
 *  Defining the following allows API's to be included
 *  PRINTING	      - include printing api's
 */

#ifdef RC_INVOKED

/* Turn off a bunch of stuff to ensure that RC files compile OK. */
#define NOATOM
#define NOGDI
#define NOGDICAPMASKS
#define NOMETAFILE
#define NOMINMAX
#define NOMSG
#define NOOPENFILE
#define NORASTEROPS
#define NOSCROLL
#define NOSOUND
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOWH
#define NODBCS
#define NOSYSPARAMSINFO

#endif /* RC_INVOKED */


/*--------------------------------------------------------------------------*/
/*  General Purpose Defines						    */
/*--------------------------------------------------------------------------*/

#define NULL		    0
#define FALSE		    0
#define TRUE		    1

#define FAR		    far
#define NEAR		    near
#define LONG		    long
#define VOID		    void
#define PASCAL		    pascal

#define API		    far pascal
#define CALLBACK	    far pascal

#ifndef NOMINMAX

#ifndef max
#define max(a,b)            (((a) > (b)) ? (a) : (b))
#endif

#ifndef min
#define min(a,b)            (((a) < (b)) ? (a) : (b))
#endif

#endif  /* NOMINMAX */

#define MAKELONG(a, b)	    ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define LOWORD(l)	    ((WORD)(l))
#define HIWORD(l)	    ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))
#define LOBYTE(w)	    ((BYTE)(w))
#define HIBYTE(w)	    ((BYTE)(((WORD)(w) >> 8) & 0xFF))
#define MAKELP(sel, off)    ((VOID FAR *)MAKELONG(off, sel))
#define SELECTOROF(lp)	    HIWORD(lp)
#define OFFSETOF(lp)	    LOWORD(lp)

typedef int		    BOOL;
typedef unsigned char	    BYTE;
typedef unsigned short	    WORD;
typedef unsigned long	    DWORD;
typedef char near	    *PSTR;
typedef char near	    *NPSTR;
typedef char far	    *LPSTR;
typedef BYTE near	    *PBYTE;
typedef BYTE far	    *LPBYTE;
typedef int near	    *PINT;
typedef int far 	    *LPINT;
typedef WORD near	    *PWORD;
typedef WORD far	    *LPWORD;
typedef long near	    *PLONG;
typedef long far	    *LPLONG;
typedef DWORD near	    *PDWORD;
typedef DWORD far	    *LPDWORD;
typedef void far	    *LPVOID;

#ifdef STRICT

#define DECLARE_HANDLE(name)		    \
typedef struct _##name##_ { int dummy; };   \
typedef struct _##name##_ near *name

typedef void near*	    HANDLE;

DECLARE_HANDLE(HWND);

#else	    /* STRICT */

#define DECLARE_HANDLE(name)	    \
typedef WORD name


typedef WORD HANDLE;

DECLARE_HANDLE(HWND);


#endif	    /* !STRICT */

/* Special value for CreateWindow, et al. */
#define HWND_DESKTOP	    ((HWND)NULL)

typedef HANDLE		    *PHANDLE;
typedef HANDLE NEAR	    *SPHANDLE;
typedef HANDLE FAR	    *LPHANDLE;
typedef HANDLE		    GLOBALHANDLE;
typedef HANDLE		    LOCALHANDLE;
typedef int (FAR PASCAL  *FARPROC)();
typedef int (NEAR PASCAL *NEARPROC)();

DECLARE_HANDLE(HSTR);
DECLARE_HANDLE(HICON);
DECLARE_HANDLE(HDC);
DECLARE_HANDLE(HMENU);
DECLARE_HANDLE(HPEN);
DECLARE_HANDLE(HFONT);
DECLARE_HANDLE(HBRUSH);
DECLARE_HANDLE(HBITMAP);
DECLARE_HANDLE(HCURSOR);
DECLARE_HANDLE(HRGN);
DECLARE_HANDLE(HPALETTE);

typedef DWORD		    COLORREF;

typedef struct tagRECT
  {
    int 	left;
    int 	top;
    int 	right;
    int 	bottom;
  } RECT;

typedef RECT		    *PRECT;
typedef RECT NEAR	    *NPRECT;
typedef RECT FAR	    *LPRECT;

typedef struct tagPOINT
  {
    int 	x;
    int 	y;
  } POINT;
typedef POINT		    *PPOINT;
typedef POINT NEAR	    *NPPOINT;
typedef POINT FAR	    *LPPOINT;


/*--------------------------------------------------------------------------*/
/*  KERNEL Section							    */
/*--------------------------------------------------------------------------*/

#ifndef NOKERNEL

/* Loader Routines */
DWORD	API GetVersion(void);
WORD	API GetNumTasks(void);
HANDLE	API GetCodeHandle(FARPROC);
void	API GetCodeInfo(FARPROC lpProc, LPVOID lpSegInfo);
HANDLE	API GetModuleHandle(LPSTR);
int	API GetModuleUsage(HANDLE);
int	API GetModuleFileName(HANDLE, LPSTR, int);
int	API GetInstanceData(HANDLE, NPSTR, int);
FARPROC API GetProcAddress(HANDLE, LPSTR);
FARPROC API MakeProcInstance(FARPROC, HANDLE);
void	API FreeProcInstance(FARPROC);
HANDLE	API LoadLibrary(LPSTR);
HANDLE	API LoadModule(LPSTR, LPVOID);
void	API FreeModule(HANDLE);
void	API FreeLibrary(HANDLE);
DWORD	API GetFreeSpace(WORD);
WORD	API WinExec(LPSTR, WORD);
void	API DebugBreak(void);
void	API OutputDebugString(LPSTR);
void	API SwitchStackBack(void);
void	API SwitchStackTo(WORD, WORD, WORD);
WORD	API GetCurrentPDB(void);
#ifdef WIN31
BOOL	API IsTask(HANDLE);
WORD	API GetFreeSystemResources(WORD);
#endif

#ifndef NOOPENFILE

/* OpenFile() Structure */
typedef struct tagOFSTRUCT
  {
    BYTE	cBytes;
    BYTE	fFixedDisk;
    WORD	nErrCode;
    BYTE	reserved[4];
    BYTE	szPathName[128];
  } OFSTRUCT;
typedef OFSTRUCT	    *POFSTRUCT;
typedef OFSTRUCT NEAR	    *NPOFSTRUCT;
typedef OFSTRUCT FAR	    *LPOFSTRUCT;

/* OpenFile() Flags */
#define OF_READ 	    0x0000
#define OF_WRITE	    0x0001
#define OF_READWRITE	    0x0002
#define OF_SHARE_COMPAT	    0x0000
#define OF_SHARE_EXCLUSIVE  0x0010
#define OF_SHARE_DENY_WRITE 0x0020
#define OF_SHARE_DENY_READ  0x0030
#define OF_SHARE_DENY_NONE  0x0040
#define OF_PARSE	    0x0100
#define OF_DELETE	    0x0200
#define OF_VERIFY	    0x0400      /* Used with OF_REOPEN */
#define OF_SEARCH       0x0400      /* Used without OF_REOPEN */
#define OF_CANCEL	    0x0800
#define OF_CREATE	    0x1000
#define OF_PROMPT	    0x2000
#define OF_EXIST	    0x4000
#define OF_REOPEN	    0x8000

int  API OpenFile(LPSTR, LPOFSTRUCT, WORD);
int  FAR PASCAL OpenSystemFile(LPSTR, LPOFSTRUCT, WORD);

/* GetTempFileName() Flags */
#define TF_FORCEDRIVE	    (BYTE)0x80

BYTE API GetTempDrive(BYTE);
int  API GetTempFileName(BYTE, LPSTR, WORD, LPSTR);
WORD API SetHandleCount(WORD);

WORD API GetDriveType(int);
/* GetDriveType return values */
#define DRIVE_REMOVABLE 2
#define DRIVE_FIXED     3
#define DRIVE_REMOTE    4

#endif /* NOOPENFILE */

#ifndef NOMEMMGR

/* Global Memory Flags */
#define GMEM_FIXED	    0x0000
#define GMEM_MOVEABLE	    0x0002
#define GMEM_NOCOMPACT	    0x0010
#define GMEM_NODISCARD	    0x0020
#define GMEM_ZEROINIT	    0x0040
#define GMEM_MODIFY	    0x0080
#define GMEM_DISCARDABLE    0x0100
#define GMEM_NOT_BANKED     0x1000
#define GMEM_SHARE	    0x2000
#define GMEM_DDESHARE	    0x2000
#define GMEM_NOTIFY	    0x4000
#define GMEM_LOWER	    GMEM_NOT_BANKED

#define GHND		    (GMEM_MOVEABLE | GMEM_ZEROINIT)
#define GPTR		    (GMEM_FIXED | GMEM_ZEROINIT)

#define GlobalDiscard(h) GlobalReAlloc(h, 0L, GMEM_MOVEABLE)

HANDLE API GlobalAlloc(WORD, DWORD);
DWORD  API GlobalCompact(DWORD);
HANDLE API GlobalFree(HANDLE);
DWORD  API GlobalHandle(WORD);
LPSTR  API GlobalLock(HANDLE);
HANDLE API GlobalReAlloc(HANDLE, DWORD, WORD);
DWORD  API GlobalSize(HANDLE);
BOOL   API GlobalUnlock(HANDLE);
WORD   API GlobalFlags(HANDLE);
LPSTR  API GlobalWire(HANDLE);
BOOL   API GlobalUnWire(HANDLE);
HANDLE API GlobalLRUNewest(HANDLE);
HANDLE API GlobalLRUOldest(HANDLE);
VOID   API GlobalNotify(FARPROC);
WORD   API GlobalPageLock(HANDLE);
WORD   API GlobalPageUnlock(HANDLE);
VOID   API GlobalFix(HANDLE);
BOOL   API GlobalUnfix(HANDLE);
DWORD  API GlobalDosAlloc(DWORD);
WORD   API GlobalDosFree(WORD);

/* Flags returned by GlobalFlags (in addition to GMEM_DISCARDABLE) */
#define GMEM_DISCARDED	    0x4000
#define GMEM_LOCKCOUNT	    0x00FF

#define LockData(dummy)     LockSegment(0xFFFF)
#define UnlockData(dummy)   UnlockSegment(0xFFFF)

HANDLE API LockSegment(WORD);
HANDLE API UnlockSegment(WORD);

#ifdef WIN31

#define GlobalAllocPtr(flags, cb)   \
    ((VOID FAR*)MAKELP(GlobalAlloc((flags), (cb)), 0))
#define GlobalReAllocPtr(lp, cbNew, flags)  \
    ((BOOL)GlobalReAlloc((HANDLE)SELECTOROF(lp), (cbNew), (flags)))
#define GlobalFreePtr(lp)	    \
    ((BOOL)GlobalFree((HANDLE)SELECTOROF(lp)))
#define GlobalLockPtr(lp)	    \
    ((BOOL)SELECTOROF(GlobalLock((HANDLE)SELECTOROF(lp))))
#define GlobalUnlockPtr(lp)	    \
    GlobalUnlock((HANDLE)SELECTOROF(lp))

#endif	/* WIN31 */

/* Local Memory Flags */
#define LMEM_FIXED	    0x0000
#define LMEM_MOVEABLE	    0x0002
#define LMEM_NOCOMPACT	    0x0010
#define LMEM_NODISCARD	    0x0020
#define LMEM_ZEROINIT	    0x0040
#define LMEM_MODIFY	    0x0080
#define LMEM_DISCARDABLE    0x0F00

#define LHND		    (LMEM_MOVEABLE | LMEM_ZEROINIT)
#define LPTR		    (LMEM_FIXED | LMEM_ZEROINIT)

#define NONZEROLHND	    (LMEM_MOVEABLE)
#define NONZEROLPTR	    (LMEM_FIXED)

#define LNOTIFY_OUTOFMEM    0
#define LNOTIFY_MOVE	    1
#define LNOTIFY_DISCARD     2


#define LocalDiscard(h)     LocalReAlloc(h, 0, LMEM_MOVEABLE)

HANDLE	API LocalAlloc(WORD, WORD);
WORD	API LocalCompact(WORD);
HANDLE	API LocalFree(HANDLE);
HANDLE	API LocalHandle(WORD);
BOOL	API LocalInit( WORD, WORD, WORD);
char NEAR * API LocalLock(HANDLE);
FARPROC API LocalNotify(FARPROC);
HANDLE	API LocalReAlloc(HANDLE, WORD, WORD);
WORD	API LocalSize(HANDLE);
BOOL	API LocalUnlock(HANDLE);
WORD	API LocalFlags(HANDLE);
WORD	API LocalShrink(HANDLE, WORD);
			       		  
/* Flags returned by LocalFlags (in addition to LMEM_DISCARDABLE) */
#define LMEM_DISCARDED	    0x4000
#define LMEM_LOCKCOUNT	    0x00FF

#endif /* NOMEMMGR */

LONG   API SetSwapAreaSize(WORD);
VOID   API ValidateFreeSpaces(void);
VOID   API LimitEmsPages(DWORD);
BOOL   API SetErrorMode(WORD);
VOID   API ValidateCodeSegments(void);

#define UnlockResource(h)   GlobalUnlock(h)

HANDLE	API FindResource(HANDLE, LPSTR, LPSTR);
HANDLE	API LoadResource(HANDLE, HANDLE);
BOOL	API FreeResource(HANDLE);
LPSTR	API LockResource(HANDLE);
FARPROC API SetResourceHandler(HANDLE, LPSTR, FARPROC);
HANDLE	API AllocResource(HANDLE, HANDLE, DWORD);
DWORD	API SizeofResource(HANDLE, HANDLE);
int	API AccessResource(HANDLE, HANDLE);

#define MAKEINTRESOURCE(i)  (LPSTR)((DWORD)((WORD)(i)))

#ifndef NORESOURCE

#define DIFFERENCE  11

/* Predefined Resource Types */
#define RT_CURSOR	    MAKEINTRESOURCE(1)
#define RT_BITMAP	    MAKEINTRESOURCE(2)
#define RT_ICON 	    MAKEINTRESOURCE(3)
#define RT_MENU 	    MAKEINTRESOURCE(4)
#define RT_DIALOG	    MAKEINTRESOURCE(5)
#define RT_STRING	    MAKEINTRESOURCE(6)
#define RT_FONTDIR	    MAKEINTRESOURCE(7)
#define RT_FONT 	    MAKEINTRESOURCE(8)
#define RT_ACCELERATOR	    MAKEINTRESOURCE(9)
#define RT_RCDATA	    MAKEINTRESOURCE(10)
/* NOTE: if any new resource types are introduced above this point, then the 
** value of DIFFERENCE must be changed. 
** (RT_GROUP_CURSOR - RT_CURSOR) must always be equal to DIFFERENCE
** (RT_GROUP_ICON - RT_ICON) must always be equal to DIFFERENCE
*/
#define RT_GROUP_CURSOR	    (RT_CURSOR + DIFFERENCE)
/* The value 13 is intentionally unused */
#define RT_GROUP_ICON	    (RT_ICON + DIFFERENCE)


#endif /* NORESOURCE */

void   API Yield(void);
HANDLE API GetCurrentTask(void);

WORD   API AllocSelector(WORD);
WORD   API FreeSelector(WORD);
WORD   API AllocDStoCSAlias(WORD);
WORD   API ChangeSelector(WORD sourceSel, WORD destSel);

#ifndef NOATOM
typedef WORD		    ATOM;

#define MAKEINTATOM(i)	    (LPSTR)((DWORD)((WORD)(i)))

BOOL   API InitAtomTable(int);
ATOM   API AddAtom(LPSTR);
ATOM   API DeleteAtom(ATOM);
ATOM   API FindAtom(LPSTR);
WORD   API GetAtomName(ATOM, LPSTR, int);
ATOM   API GlobalAddAtom(LPSTR);
ATOM   API GlobalDeleteAtom(ATOM);
ATOM   API GlobalFindAtom(LPSTR);
WORD   API GlobalGetAtomName(ATOM, LPSTR, int);
HANDLE API GetAtomHandle(ATOM);

#endif /* NOATOM */

/* User Profile Routines */
WORD API GetProfileInt(LPSTR, LPSTR, int);
int  API GetProfileString(LPSTR, LPSTR, LPSTR, LPSTR, int);
BOOL API WriteProfileString(LPSTR, LPSTR, LPSTR);
WORD API GetPrivateProfileInt(LPSTR, LPSTR, int, LPSTR);
int  API GetPrivateProfileString(LPSTR, LPSTR, LPSTR, LPSTR, int, LPSTR);
BOOL API WritePrivateProfileString(LPSTR, LPSTR, LPSTR, LPSTR);

WORD API GetWindowsDirectory(LPSTR,WORD);
WORD API GetSystemDirectory(LPSTR,WORD);

/* Catch() and Throw() */
typedef int		    CATCHBUF[9];
typedef int FAR 	    *LPCATCHBUF;

int  API Catch(LPCATCHBUF);
void API Throw(LPCATCHBUF, int);

void API SwapRecording(WORD);

#ifdef WIN31

void API LogError(WORD err, VOID FAR* lpInfo);
void API LogParamError(WORD err, FARPROC lpfn, VOID FAR* param);

/* LogError and LogParamError constants */

/* Error modifier bits */

#define ERR_WARNING		0x8000
#define ERR_PARAM		0x4000

/* Parameter error values */

#define ERR_BAD_VALUE		0x5001
#define ERR_BAD_FLAGS		0x5002
#define ERR_BAD_INDEX		0x5003
#define ERR_BAD_DVALUE		0x7004
#define ERR_BAD_DFLAGS		0x7005
#define ERR_BAD_DINDEX		0x7006
#define ERR_BAD_PTR		0x7007
#define ERR_BAD_FUNC_PTR	0x7008
#define ERR_BAD_SELECTOR	0x5009
#define ERR_BAD_STRING_PTR	0x700a
#define ERR_BAD_HANDLE		0x700b

/* KERNEL parameter errors */

#define ERR_BAD_HINSTANCE	0x5020
#define ERR_BAD_HMODULE 	0x5021
#define ERR_BAD_GLOBAL_HANDLE	0x5022
#define ERR_BAD_LOCAL_HANDLE	0x5023
#define ERR_BAD_ATOM		0x5024

/* USER parameter errors */

#define ERR_BAD_HWND		0x5040
#define ERR_BAD_HMENU		0x5041
#define ERR_BAD_HCURSOR 	0x5042
#define ERR_BAD_HICON		0x5043

/* GDI parameter errors */

#define ERR_BAD_COORDS		0x7060
#define ERR_BAD_GDI_OBJECT	0x5061
#define ERR_BAD_HDC		0x5062
#define ERR_BAD_HPEN		0x5063
#define ERR_BAD_HFONT		0x5064
#define ERR_BAD_HBRUSH		0x5065
#define ERR_BAD_HBITMAP 	0x5066
#define ERR_BAD_HRGN		0x5067
#define ERR_BAD_HPALETTE	0x5068

#define ERR_SIZE_MASK		0x3000
#define ERR_SIZE_SHIFT		12
#define ERR_BYTE		0x0000
#define ERR_WORD		0x1000
#define ERR_DWORD		0x3000

/* Debug fill constants */

#define DBGFILL_ALLOC		0xfd
#define DBGFILL_FREE		0xfb
#define DBGFILL_BUFFER		0xf9
#define DBGFILL_STACK		0xf7

#endif	/* WIN31 */

void API FatalExit(int);
void API FatalAppExit(WORD, LPSTR);

/* Character Translation Routines */
int   API AnsiToOem(LPSTR, LPSTR);
BOOL  API OemToAnsi(LPSTR, LPSTR);
void  API AnsiToOemBuff(LPSTR, LPSTR, int);
void  API OemToAnsiBuff(LPSTR, LPSTR, int);
LPSTR API AnsiUpper(LPSTR);
WORD  API AnsiUpperBuff(LPSTR, WORD);
LPSTR API AnsiLower(LPSTR);
WORD  API AnsiLowerBuff(LPSTR, WORD);
LPSTR API AnsiNext(LPSTR);
LPSTR API AnsiPrev(LPSTR, LPSTR);

#ifdef WIN31
#ifndef NODBCS
BOOL API IsDBCSLeadByte( BYTE );
#endif	/* NODBCS */
#endif	/* WIN31 */

/* Keyboard Information Routines */
#ifndef	NOKEYBOARDINFO
DWORD API OemKeyScan(WORD);
WORD  API VkKeyScan(WORD);
int   API GetKeyboardType(int);
int   API GetKBCodePage(void);
int   API GetKeyNameText(LONG, LPSTR, int);
int   API ToAscii(WORD wVirtKey, WORD wScanCode, LPSTR lpKeyState, LPVOID lpChar, WORD wFlags);
#endif

#ifndef  NOLANGUAGE
/* Language dependent Routines */
BOOL  FAR  PASCAL IsCharAlpha(char);
BOOL  FAR  PASCAL IsCharAlphaNumeric(char);
BOOL  FAR  PASCAL IsCharUpper(char);
BOOL  FAR  PASCAL IsCharLower(char);
#endif

LONG API GetWinFlags(void);

#define WF_PMODE	0x0001
#define WF_CPU286	0x0002
#define WF_CPU386	0x0004
#define WF_CPU486	0x0008
#define WF_STANDARD	0x0010
#define WF_WIN286	0x0010
#define WF_ENHANCED	0x0020
#define WF_WIN386	0x0020
#define WF_CPU086	0x0040
#define WF_CPU186	0x0080
#define WF_LARGEFRAME	0x0100
#define WF_SMALLFRAME	0x0200
#define WF_80x87	0x0400
#define WF_PAGING	0x0800
#define WF_WLO          0x8000
	   		   
/* WEP fSystemExit flag values */
#define	WEP_SYSTEM_EXIT	1
#define	WEP_FREE_DLL	0

LPSTR API GetDOSEnvironment(void);

#ifdef OEMRESOURCE

/* OEM Resource Ordinal Numbers */
#define OBM_CLOSE	    32754
#define OBM_UPARROW         32753
#define OBM_DNARROW         32752
#define OBM_RGARROW         32751
#define OBM_LFARROW         32750
#define OBM_REDUCE          32749
#define OBM_ZOOM            32748
#define OBM_RESTORE         32747
#define OBM_REDUCED         32746
#define OBM_ZOOMD           32745
#define OBM_RESTORED        32744
#define OBM_UPARROWD        32743
#define OBM_DNARROWD        32742
#define OBM_RGARROWD        32741
#define OBM_LFARROWD        32740
#define OBM_MNARROW         32739
#define OBM_COMBO           32738
#ifdef WIN31
#define OBM_UPARROWI	    32737
#define OBM_DNARROWI	    32736
#define OBM_RGARROWI	    32735
#define OBM_LFARROWI	    32734
#endif /* WIN31 */

#define OBM_OLD_CLOSE       32767
#define OBM_SIZE            32766
#define OBM_OLD_UPARROW     32765
#define OBM_OLD_DNARROW     32764
#define OBM_OLD_RGARROW     32763
#define OBM_OLD_LFARROW     32762
#define OBM_BTSIZE          32761
#define OBM_CHECK           32760
#define OBM_CHECKBOXES      32759
#define OBM_BTNCORNERS      32758
#define OBM_OLD_REDUCE      32757
#define OBM_OLD_ZOOM        32756
#define OBM_OLD_RESTORE     32755

#define OCR_NORMAL	    32512
#define OCR_IBEAM	    32513
#define OCR_WAIT	    32514
#define OCR_CROSS	    32515
#define OCR_UP		    32516
#define OCR_SIZE	    32640
#define OCR_ICON	    32641
#define OCR_SIZENWSE	    32642
#define OCR_SIZENESW	    32643
#define OCR_SIZEWE	    32644
#define OCR_SIZENS	    32645
#define OCR_SIZEALL	    32646
#define OCR_ICOCUR	    32647

#define OIC_SAMPLE	    32512
#define OIC_HAND	    32513
#define OIC_QUES	    32514
#define OIC_BANG	    32515
#define OIC_NOTE	    32516

#endif /* OEMRESOURCE */

#endif /* NOKERNEL */

/*--------------------------------------------------------------------------*/
/*  GDI Section 							    */
/*--------------------------------------------------------------------------*/

#ifndef NOGDI

#ifndef NORASTEROPS

/* Binary raster ops */
#define R2_BLACK	    1	/*  0	    */
#define R2_NOTMERGEPEN	    2	/* DPon	    */
#define R2_MASKNOTPEN	    3	/* DPna	    */
#define R2_NOTCOPYPEN	    4	/* PN	    */
#define R2_MASKPENNOT	    5	/* PDna	    */
#define R2_NOT		    6	/* Dn	    */
#define R2_XORPEN	    7	/* DPx	    */
#define R2_NOTMASKPEN	    8	/* DPan	    */
#define R2_MASKPEN	    9	/* DPa	    */
#define R2_NOTXORPEN	    10	/* DPxn     */
#define R2_NOP		    11	/* D	    */
#define R2_MERGENOTPEN	    12	/* DPno     */
#define R2_COPYPEN	    13	/* P	    */
#define R2_MERGEPENNOT	    14	/* PDno     */
#define R2_MERGEPEN	    15	/* DPo	    */
#define R2_WHITE	    16	/*  1	    */

/*  Ternary raster operations */
#define SRCCOPY 	    (DWORD)0x00CC0020 /* dest = source			 */
#define SRCPAINT	    (DWORD)0x00EE0086 /* dest = source OR dest		 */
#define SRCAND		    (DWORD)0x008800C6 /* dest = source AND dest 	 */
#define SRCINVERT	    (DWORD)0x00660046 /* dest = source XOR dest 	 */
#define SRCERASE	    (DWORD)0x00440328 /* dest = source AND (NOT dest )	 */
#define NOTSRCCOPY	    (DWORD)0x00330008 /* dest = (NOT source)		 */
#define NOTSRCERASE	    (DWORD)0x001100A6 /* dest = (NOT src) AND (NOT dest) */
#define MERGECOPY	    (DWORD)0x00C000CA /* dest = (source AND pattern)	 */
#define MERGEPAINT	    (DWORD)0x00BB0226 /* dest = (NOT source) OR dest	 */
#define PATCOPY 	    (DWORD)0x00F00021 /* dest = pattern 		 */
#define PATPAINT	    (DWORD)0x00FB0A09 /* dest = DPSnoo			 */
#define PATINVERT	    (DWORD)0x005A0049 /* dest = pattern XOR dest	 */
#define DSTINVERT	    (DWORD)0x00550009 /* dest = (NOT dest)		 */
#define BLACKNESS	    (DWORD)0x00000042 /* dest = BLACK			 */
#define WHITENESS	    (DWORD)0x00FF0062 /* dest = WHITE			 */

#endif /* NORASTEROPS */

/* StretchBlt() Modes */
#define BLACKONWHITE		     1
#define WHITEONBLACK		     2
#define COLORONCOLOR		     3

/* PolyFill() Modes */
#define ALTERNATE		     1
#define WINDING 		     2

/* Text Alignment Options */
#define TA_NOUPDATECP		     0x0000
#define TA_UPDATECP		     0x0001

#define TA_LEFT 		     0x0000
#define TA_RIGHT		     0x0002
#define TA_CENTER		     0x0006

#define TA_TOP			     0x0000
#define TA_BOTTOM		     0x0008
#define TA_BASELINE		     0x0018

#define ETO_GRAYED		     1
#define ETO_OPAQUE		     2
#define ETO_CLIPPED		     4

#define ASPECT_FILTERING	     0x0001

#ifndef NOMETAFILE

/* Metafile Functions */
#define META_SETBKCOLOR		     0x0201
#define META_SETBKMODE		     0x0102
#define META_SETMAPMODE		     0x0103
#define META_SETROP2		     0x0104
#define META_SETRELABS		     0x0105
#define META_SETPOLYFILLMODE	     0x0106
#define META_SETSTRETCHBLTMODE	     0x0107
#define META_SETTEXTCHAREXTRA	     0x0108
#define META_SETTEXTCOLOR	     0x0209
#define META_SETTEXTJUSTIFICATION    0x020A
#define META_SETWINDOWORG	     0x020B
#define META_SETWINDOWEXT	     0x020C
#define META_SETVIEWPORTORG	     0x020D
#define META_SETVIEWPORTEXT	     0x020E
#define META_OFFSETWINDOWORG	     0x020F
#define META_SCALEWINDOWEXT	     0x0400
#define META_OFFSETVIEWPORTORG	     0x0211
#define META_SCALEVIEWPORTEXT	     0x0412
#define META_LINETO		     0x0213
#define META_MOVETO		     0x0214
#define META_EXCLUDECLIPRECT	     0x0415
#define META_INTERSECTCLIPRECT	     0x0416
#define META_ARC		     0x0817
#define META_ELLIPSE		     0x0418
#define META_FLOODFILL		     0x0419
#define META_PIE		     0x081A
#define META_RECTANGLE		     0x041B
#define META_ROUNDRECT		     0x061C
#define META_PATBLT		     0x061D
#define META_SAVEDC		     0x001E
#define META_SETPIXEL		     0x041F
#define META_OFFSETCLIPRGN	     0x0220
#define META_TEXTOUT		     0x0521
#define META_BITBLT		     0x0922
#define META_STRETCHBLT		     0x0B23
#define META_POLYGON		     0x0324
#define META_POLYLINE		     0x0325
#define META_ESCAPE		     0x0626
#define META_RESTOREDC		     0x0127
#define META_FILLREGION		     0x0228
#define META_FRAMEREGION	     0x0429
#define META_INVERTREGION	     0x012A
#define META_PAINTREGION	     0x012B
#define META_SELECTCLIPREGION	     0x012C
#define META_SELECTOBJECT	     0x012D
#define META_SETTEXTALIGN	     0x012E
#define META_DRAWTEXT		     0x062F

#define	META_CHORD		     0x0830
#define	META_SETMAPPERFLAGS	     0x0231
#define	META_EXTTEXTOUT		     0x0a32 
#define	META_SETDIBTODEV	     0x0d33
#define	META_SELECTPALETTE	     0x0234
#define	META_REALIZEPALETTE	     0x0035
#define	META_ANIMATEPALETTE	     0x0436
#define	META_SETPALENTRIES	     0x0037
#define	META_POLYPOLYGON	     0x0538
#define	META_RESIZEPALETTE	     0x0139

#define	META_DIBBITBLT		     0x0940
#define	META_DIBSTRETCHBLT	     0x0b41
#define	META_DIBCREATEPATTERNBRUSH   0x0142
#define	META_STRETCHDIB		     0x0f43

#define	META_DELETEOBJECT	     0x01f0

#define	META_CREATEPALETTE	     0x00f7
#define META_CREATEBRUSH	     0x00F8
#define META_CREATEPATTERNBRUSH	     0x01F9
#define META_CREATEPENINDIRECT	     0x02FA
#define META_CREATEFONTINDIRECT	     0x02FB
#define META_CREATEBRUSHINDIRECT     0x02FC
#define META_CREATEBITMAPINDIRECT    0x02FD
#define META_CREATEBITMAP	     0x06FE
#define META_CREATEREGION	     0x06FF

#endif /* NOMETAFILE */

/* GDI Escapes */
#define NEWFRAME		     1
#define ABORTDOC		     2
#define NEXTBAND		     3
#define SETCOLORTABLE		     4
#define GETCOLORTABLE		     5
#define FLUSHOUTPUT		     6
#define DRAFTMODE		     7
#define QUERYESCSUPPORT 	     8
#define SETABORTPROC		     9
#define STARTDOC		     10
#define ENDDOC			     11
#define GETPHYSPAGESIZE 	     12
#define GETPRINTINGOFFSET	     13
#define GETSCALINGFACTOR	     14
#define MFCOMMENT		     15
#define GETPENWIDTH		     16
#define SETCOPYCOUNT		     17
#define SELECTPAPERSOURCE	     18
#define DEVICEDATA		     19
#define PASSTHROUGH		     19
#define GETTECHNOLGY		     20
#define GETTECHNOLOGY		     20
#define SETENDCAP		     21
#define SETLINEJOIN		     22
#define SETMITERLIMIT		     23
#define BANDINFO		     24
#define DRAWPATTERNRECT 	     25
#define GETVECTORPENSIZE	     26
#define GETVECTORBRUSHSIZE	     27
#define ENABLEDUPLEX		     28
#define GETSETPAPERBINS 	     29
#define GETSETPRINTORIENT	     30
#define ENUMPAPERBINS		     31
#define SETDIBSCALING		     32
#define EPSPRINTING        	     33
#define ENUMPAPERMETRICS   	     34
#define GETSETPAPERMETRICS 	     35
#define POSTSCRIPT_DATA		     37
#define POSTSCRIPT_IGNORE	     38
#define MOUSETRAILS		     39

#define GETEXTENDEDTEXTMETRICS	     256
#define GETEXTENTTABLE		     257
#define GETPAIRKERNTABLE	     258
#define GETTRACKKERNTABLE	     259
#define EXTTEXTOUT		     512
#define ENABLERELATIVEWIDTHS	     768
#define ENABLEPAIRKERNING	     769
#define SETKERNTRACK		     770
#define SETALLJUSTVALUES	     771
#define SETCHARSET		     772

#define GETSETSCREENPARAMS           800

#define STRETCHBLT		     2048
#define BEGIN_PATH		     4096
#define CLIP_TO_PATH		     4097
#define END_PATH		     4098
#define EXT_DEVICE_CAPS		     4099
#define RESTORE_CTM		     4100
#define SAVE_CTM	             4101
#define SET_ARC_DIRECTION	     4102
#define SET_BACKGROUND_COLOR	     4103
#define SET_POLY_MODE		     4104
#define SET_SCREEN_ANGLE	     4105
#define SET_SPREAD		     4106
#define TRANSFORM_CTM		     4107
#define SET_CLIP_BOX		     4108
#define SET_BOUNDS                   4109

/* Spooler Error Codes */
#define SP_NOTREPORTED		     0x4000
#define SP_ERROR		     (-1)
#define SP_APPABORT		     (-2)
#define SP_USERABORT		     (-3)
#define SP_OUTOFDISK		     (-4)
#define SP_OUTOFMEMORY		     (-5)

#define PR_JOBSTATUS		     0x0000

/* Object Definitions for EnumObjects() */
#define OBJ_PEN 		     1
#define OBJ_BRUSH		     2

/* Bitmap Header Definition */
typedef struct tagBITMAP
  {
    int 	bmType;
    int 	bmWidth;
    int 	bmHeight;
    int 	bmWidthBytes;
    BYTE	bmPlanes;
    BYTE	bmBitsPixel;
    LPSTR	bmBits;
  } BITMAP;
typedef BITMAP		    *PBITMAP;
typedef BITMAP NEAR	    *NPBITMAP;
typedef BITMAP FAR	    *LPBITMAP;

typedef struct tagRGBTRIPLE {
	BYTE	rgbtBlue;
	BYTE	rgbtGreen;
	BYTE	rgbtRed;
} RGBTRIPLE;

typedef struct tagRGBQUAD {
	BYTE	rgbBlue;
	BYTE	rgbGreen;
	BYTE	rgbRed;
	BYTE	rgbReserved;
} RGBQUAD;

/* structures for defining DIBs */
typedef struct tagBITMAPCOREHEADER {
	DWORD	bcSize;			/* used to get to color table */
	WORD	bcWidth;
	WORD	bcHeight;
	WORD	bcPlanes;
	WORD	bcBitCount;
} BITMAPCOREHEADER;
typedef BITMAPCOREHEADER FAR *LPBITMAPCOREHEADER;
typedef BITMAPCOREHEADER *PBITMAPCOREHEADER;


typedef struct tagBITMAPINFOHEADER{
  	DWORD	   biSize;
  	DWORD	   biWidth;
  	DWORD	   biHeight;
  	WORD	   biPlanes;
  	WORD	   biBitCount;

	DWORD	   biCompression;
	DWORD	   biSizeImage;
	DWORD	   biXPelsPerMeter;
	DWORD	   biYPelsPerMeter;
	DWORD	   biClrUsed;
	DWORD	   biClrImportant;
} BITMAPINFOHEADER;

typedef BITMAPINFOHEADER FAR *LPBITMAPINFOHEADER;
typedef BITMAPINFOHEADER *PBITMAPINFOHEADER;

/* constants for the biCompression field */
#define BI_RGB      0L
#define BI_RLE8     1L
#define BI_RLE4     2L

typedef struct tagBITMAPINFO { 
    BITMAPINFOHEADER	bmiHeader;
    RGBQUAD		bmiColors[1];
} BITMAPINFO;
typedef BITMAPINFO FAR *LPBITMAPINFO;
typedef BITMAPINFO *PBITMAPINFO;

typedef struct tagBITMAPCOREINFO { 
    BITMAPCOREHEADER	bmciHeader;
    RGBTRIPLE		bmciColors[1];
} BITMAPCOREINFO;
typedef BITMAPCOREINFO FAR *LPBITMAPCOREINFO;
typedef BITMAPCOREINFO *PBITMAPCOREINFO;

typedef struct tagBITMAPFILEHEADER {
	WORD	bfType;
	DWORD	bfSize;
        WORD    bfReserved1;
        WORD    bfReserved2;
	DWORD	bfOffBits;
} BITMAPFILEHEADER;
typedef BITMAPFILEHEADER FAR *LPBITMAPFILEHEADER;
typedef BITMAPFILEHEADER *PBITMAPFILEHEADER;


#define MAKEPOINT(l)	    (*((POINT FAR *)&(l)))

#ifndef NOMETAFILE

/* Clipboard Metafile Picture Structure */
typedef struct tagHANDLETABLE
  {
    HANDLE	objectHandle[1];
  } HANDLETABLE;
typedef HANDLETABLE	    *PHANDLETABLE;
typedef HANDLETABLE FAR     *LPHANDLETABLE;

typedef struct tagMETARECORD
  {
    DWORD	rdSize;
    WORD	rdFunction;
    WORD	rdParm[1];
  } METARECORD;
typedef METARECORD	    *PMETARECORD;
typedef METARECORD FAR	    *LPMETARECORD;

typedef struct tagMETAFILEPICT
  {
    int 	mm;
    int 	xExt;
    int 	yExt;
    HANDLE	hMF;
  } METAFILEPICT;
typedef METAFILEPICT FAR    *LPMETAFILEPICT;

typedef struct tagMETAHEADER
{
    WORD	mtType;
    WORD	mtHeaderSize;
    WORD	mtVersion;
    DWORD	mtSize;
    WORD	mtNoObjects;
    DWORD	mtMaxRecord;
    WORD	mtNoParameters;
} METAHEADER;

#endif /* NOMETAFILE */

#ifndef NOTEXTMETRIC

typedef struct tagTEXTMETRIC
  {
    int 	tmHeight;
    int 	tmAscent;
    int 	tmDescent;
    int 	tmInternalLeading;
    int 	tmExternalLeading;
    int 	tmAveCharWidth;
    int 	tmMaxCharWidth;
    int 	tmWeight;
    BYTE	tmItalic;
    BYTE	tmUnderlined;
    BYTE	tmStruckOut;
    BYTE	tmFirstChar;
    BYTE	tmLastChar;
    BYTE	tmDefaultChar;
    BYTE	tmBreakChar;
    BYTE	tmPitchAndFamily;
    BYTE	tmCharSet;
    int 	tmOverhang;
    int 	tmDigitizedAspectX;
    int 	tmDigitizedAspectY;
  } TEXTMETRIC;
typedef TEXTMETRIC	    *PTEXTMETRIC;
typedef TEXTMETRIC NEAR     *NPTEXTMETRIC;
typedef TEXTMETRIC FAR	    *LPTEXTMETRIC;


typedef struct tagNEWTEXTMETRIC
  {
    int 	tmHeight;
    int 	tmAscent;
    int 	tmDescent;
    int 	tmInternalLeading;
    int 	tmExternalLeading;
    int 	tmAveCharWidth;
    int 	tmMaxCharWidth;
    int 	tmWeight;
    BYTE	tmItalic;
    BYTE	tmUnderlined;
    BYTE	tmStruckOut;
    BYTE	tmFirstChar;
    BYTE	tmLastChar;
    BYTE	tmDefaultChar;
    BYTE	tmBreakChar;
    BYTE	tmPitchAndFamily;
    BYTE	tmCharSet;
    int 	tmOverhang;
    int 	tmDigitizedAspectX;
    int 	tmDigitizedAspectY;
    DWORD	ntmFlags;		/* various flags (fsSelection) */
    WORD	ntmSizeEM;		/* size of EM */
    WORD	ntmCellHeight;		/* height of font in notional units */
    WORD	ntmAvgWidth;		/* average with in notional units */
  } NEWTEXTMETRIC;
typedef NEWTEXTMETRIC *PNEWTEXTMETRIC;
typedef NEWTEXTMETRIC NEAR *NPNEWTEXTMETRIC;
typedef NEWTEXTMETRIC FAR *LPNEWTEXTMETRIC;

#define NTM_REGULAR	0x00000040	/* possible ntmFlags bits */
#define NTM_BOLD	0x00000020
#define NTM_ITALIC	0x00000001

#endif /* NOTEXTMETRIC */

/* GDI Logical Objects: */

/* Pel Array */
typedef struct tagPELARRAY
  {
    int 	paXCount;
    int 	paYCount;
    int 	paXExt;
    int 	paYExt;
    BYTE	paRGBs;
  } PELARRAY;
typedef PELARRAY	    *PPELARRAY;
typedef PELARRAY NEAR	    *NPPELARRAY;
typedef PELARRAY FAR	    *LPPELARRAY;

/* Logical Brush (or Pattern) */
typedef struct tagLOGBRUSH
  {
    WORD	lbStyle;
    DWORD	lbColor;
    int       lbHatch;
  } LOGBRUSH;
typedef LOGBRUSH	    *PLOGBRUSH;
typedef LOGBRUSH NEAR	    *NPLOGBRUSH;
typedef LOGBRUSH FAR	    *LPLOGBRUSH;

typedef LOGBRUSH	    PATTERN;
typedef PATTERN 	    *PPATTERN;
typedef PATTERN NEAR	    *NPPATTERN;
typedef PATTERN FAR	    *LPPATTERN;

/* Logical Pen */
typedef struct tagLOGPEN
  {
    WORD	lopnStyle;
    POINT	lopnWidth;
    DWORD	lopnColor;
  } LOGPEN;
typedef LOGPEN		    *PLOGPEN;
typedef LOGPEN NEAR	    *NPLOGPEN;
typedef LOGPEN FAR	    *LPLOGPEN;



typedef struct tagPALETTEENTRY {
    BYTE	peRed;
    BYTE	peGreen;
    BYTE	peBlue;
    BYTE	peFlags;
} PALETTEENTRY;
typedef PALETTEENTRY FAR  *LPPALETTEENTRY;

/* Logical Palette */
typedef struct tagLOGPALETTE {
    WORD	palVersion;
    WORD	palNumEntries;
    PALETTEENTRY	palPalEntry[1];
} LOGPALETTE;
typedef LOGPALETTE	    *PLOGPALETTE;
typedef LOGPALETTE NEAR	    *NPLOGPALETTE;
typedef LOGPALETTE FAR	    *LPLOGPALETTE;


/* Logical Font */
#define LF_FACESIZE	    32

typedef struct tagLOGFONT
  {
    int       lfHeight;
    int       lfWidth;
    int       lfEscapement;
    int       lfOrientation;
    int       lfWeight;
    BYTE      lfItalic;
    BYTE      lfUnderline;
    BYTE      lfStrikeOut;
    BYTE      lfCharSet;
    BYTE      lfOutPrecision;
    BYTE      lfClipPrecision;
    BYTE      lfQuality;
    BYTE      lfPitchAndFamily;
    BYTE      lfFaceName[LF_FACESIZE];
  } LOGFONT;
typedef LOGFONT 	    *PLOGFONT;
typedef LOGFONT NEAR	    *NPLOGFONT;
typedef LOGFONT FAR	    *LPLOGFONT;

#define OUT_DEFAULT_PRECIS	0
#define OUT_STRING_PRECIS	1
#define OUT_CHARACTER_PRECIS	2
#define OUT_STROKE_PRECIS	3

#define CLIP_DEFAULT_PRECIS	0
#define CLIP_CHARACTER_PRECIS	1
#define CLIP_STROKE_PRECIS	2

#define DEFAULT_QUALITY 	0
#define DRAFT_QUALITY		1
#define PROOF_QUALITY		2

#define DEFAULT_PITCH		0
#define FIXED_PITCH		1
#define VARIABLE_PITCH		2

#define ANSI_CHARSET		0
#define SYMBOL_CHARSET		2
#define SHIFTJIS_CHARSET	128
#define OEM_CHARSET		255

/* Font Families */
#define FF_DONTCARE	    (0<<4)  /* Don't care or don't know. */
#define FF_ROMAN	    (1<<4)  /* Variable stroke width, serifed. */
				    /* Times Roman, Century Schoolbook, etc. */
#define FF_SWISS	    (2<<4)  /* Variable stroke width, sans-serifed. */
				    /* Helvetica, Swiss, etc. */
#define FF_MODERN	    (3<<4)  /* Constant stroke width, serifed or sans-serifed. */
				    /* Pica, Elite, Courier, etc. */
#define FF_SCRIPT	    (4<<4)  /* Cursive, etc. */
#define FF_DECORATIVE	    (5<<4)  /* Old English, etc. */

/* Font Weights */
#define FW_DONTCARE	    0
#define FW_THIN 	    100
#define FW_EXTRALIGHT	    200
#define FW_LIGHT	    300
#define FW_NORMAL	    400
#define FW_MEDIUM	    500
#define FW_SEMIBOLD	    600
#define FW_BOLD 	    700
#define FW_EXTRABOLD	    800
#define FW_HEAVY	    900

#define FW_ULTRALIGHT	    FW_EXTRALIGHT
#define FW_REGULAR	    FW_NORMAL
#define FW_DEMIBOLD	    FW_SEMIBOLD
#define FW_ULTRABOLD	    FW_EXTRABOLD
#define FW_BLACK	    FW_HEAVY

/* EnumFonts Masks */
#define RASTER_FONTTYPE     0x0001
#define DEVICE_FONTTYPE     0X0002
#define SCALABLE_FONTTYPE   0x0004

#define RGB(r,g,b)          ((DWORD)(((BYTE)(r)|((WORD)(g)<<8))|(((DWORD)(BYTE)(b))<<16)))
#define PALETTERGB(r,g,b)   (0x02000000 | RGB(r,g,b))
#define PALETTEINDEX(i)     ((DWORD)(0x01000000 | (WORD)(i)))

#define GetRValue(rgb)	    ((BYTE)(rgb))
#define GetGValue(rgb)	    ((BYTE)(((WORD)(rgb)) >> 8))
#define GetBValue(rgb)	    ((BYTE)((rgb)>>16))

/* Background Modes */
#define TRANSPARENT	    1
#define OPAQUE		    2

/* Mapping Modes */
#define MM_TEXT		    1
#define MM_LOMETRIC	    2
#define MM_HIMETRIC	    3
#define MM_LOENGLISH	    4
#define MM_HIENGLISH	    5
#define MM_TWIPS	    6
#define MM_ISOTROPIC	    7
#define MM_ANISOTROPIC	    8

/* Coordinate Modes */
#define ABSOLUTE	    1
#define RELATIVE	    2

/* Stock Logical Objects */
#define WHITE_BRUSH	    0
#define LTGRAY_BRUSH	    1
#define GRAY_BRUSH	    2
#define DKGRAY_BRUSH	    3
#define BLACK_BRUSH	    4
#define NULL_BRUSH	    5
#define HOLLOW_BRUSH	    NULL_BRUSH
#define WHITE_PEN	    6
#define BLACK_PEN	    7
#define NULL_PEN	    8
#define OEM_FIXED_FONT	    10
#define ANSI_FIXED_FONT     11
#define ANSI_VAR_FONT	    12
#define SYSTEM_FONT	    13
#define DEVICE_DEFAULT_FONT 14
#define DEFAULT_PALETTE     15
#define SYSTEM_FIXED_FONT   16

/* Brush Styles */
#define BS_SOLID	    0
#define BS_NULL		    1
#define BS_HOLLOW	    BS_NULL
#define BS_HATCHED	    2
#define BS_PATTERN	    3
#define BS_INDEXED	    4
#define	BS_DIBPATTERN	    5

/* Hatch Styles */
#define HS_HORIZONTAL	    0	    /* ----- */
#define HS_VERTICAL	    1	    /* ||||| */
#define HS_FDIAGONAL	    2	    /* \\\\\ */
#define HS_BDIAGONAL	    3	    /* ///// */
#define HS_CROSS	    4	    /* +++++ */
#define HS_DIAGCROSS	    5	    /* xxxxx */

/* Pen Styles */
#define PS_SOLID	    0
#define PS_DASH		    1	    /* -------	*/
#define PS_DOT		    2	    /* .......	*/
#define PS_DASHDOT	    3	    /* _._._._	*/
#define PS_DASHDOTDOT	    4	    /* _.._.._	*/
#define PS_NULL 	    5
#define PS_INSIDEFRAME 	    6

/* Device Parameters for GetDeviceCaps() */
#define DRIVERVERSION 0     /* Device driver version			*/
#define TECHNOLOGY    2     /* Device classification			*/
#define HORZSIZE      4     /* Horizontal size in millimeters		*/
#define VERTSIZE      6     /* Vertical size in millimeters		*/
#define HORZRES       8     /* Horizontal width in pixels		*/
#define VERTRES       10    /* Vertical width in pixels 		*/
#define BITSPIXEL     12    /* Number of bits per pixel 		*/
#define PLANES	      14    /* Number of planes 			*/
#define NUMBRUSHES    16    /* Number of brushes the device has 	*/
#define NUMPENS       18    /* Number of pens the device has		*/
#define NUMMARKERS    20    /* Number of markers the device has 	*/
#define NUMFONTS      22    /* Number of fonts the device has		*/
#define NUMCOLORS     24    /* Number of colors the device supports	*/
#define PDEVICESIZE   26    /* Size required for device descriptor	*/
#define CURVECAPS     28    /* Curve capabilities			*/
#define LINECAPS      30    /* Line capabilities			*/
#define POLYGONALCAPS 32    /* Polygonal capabilities			*/
#define TEXTCAPS      34    /* Text capabilities			*/
#define CLIPCAPS      36    /* Clipping capabilities			*/
#define RASTERCAPS    38    /* Bitblt capabilities			*/
#define ASPECTX       40    /* Length of the X leg			*/
#define ASPECTY       42    /* Length of the Y leg			*/
#define ASPECTXY      44    /* Length of the hypotenuse 		*/

#define LOGPIXELSX    88    /* Logical pixels/inch in X 		*/
#define LOGPIXELSY    90    /* Logical pixels/inch in Y 		*/

#define SIZEPALETTE  104    /* Number of entries in physical palette	*/
#define NUMRESERVED  106    /* Number of reserved entries in palette	*/
#define COLORRES     108    /* Actual color resolution 			*/

#ifndef NOGDICAPMASKS

/* Device Capability Masks: */

/* Device Technologies */
#define DT_PLOTTER	    0	/* Vector plotter		    */
#define DT_RASDISPLAY	    1	/* Raster display		    */
#define DT_RASPRINTER	    2	/* Raster printer		    */
#define DT_RASCAMERA	    3	/* Raster camera		    */
#define DT_CHARSTREAM	    4	/* Character-stream, PLP	    */
#define DT_METAFILE	    5	/* Metafile, VDM		    */
#define DT_DISPFILE	    6	/* Display-file 		    */

/* Curve Capabilities */
#define CC_NONE 	    0	/* Curves not supported 	    */
#define CC_CIRCLES	    1	/* Can do circles		    */
#define CC_PIE		    2	/* Can do pie wedges		    */
#define CC_CHORD	    4	/* Can do chord arcs		    */
#define CC_ELLIPSES	    8	/* Can do ellipese		    */
#define CC_WIDE 	    16	/* Can do wide lines		    */
#define CC_STYLED	    32	/* Can do styled lines		    */
#define CC_WIDESTYLED	    64	/* Can do wide styled lines	    */
#define CC_INTERIORS	    128 /* Can do interiors		    */

/* Line Capabilities */
#define LC_NONE 	    0	/* Lines not supported		    */
#define LC_POLYLINE	    2	/* Can do polylines		    */
#define LC_MARKER	    4	/* Can do markers		    */
#define LC_POLYMARKER	    8	/* Can do polymarkers		    */
#define LC_WIDE 	    16	/* Can do wide lines		    */
#define LC_STYLED	    32	/* Can do styled lines		    */
#define LC_WIDESTYLED	    64	/* Can do wide styled lines	    */
#define LC_INTERIORS	    128 /* Can do interiors		    */

/* Polygonal Capabilities */
#define PC_NONE 	    0	/* Polygonals not supported	    */
#define PC_POLYGON	    1	/* Can do polygons		    */
#define PC_RECTANGLE	    2	/* Can do rectangles		    */
#define PC_WINDPOLYGON	    4	/* Can do winding polygons	    */
#define PC_TRAPEZOID	    4	/* Can do trapezoids		    */
#define PC_SCANLINE	    8	/* Can do scanlines		    */
#define PC_WIDE 	    16	/* Can do wide borders		    */
#define PC_STYLED	    32	/* Can do styled borders	    */
#define PC_WIDESTYLED	    64	/* Can do wide styled borders	    */
#define PC_INTERIORS	    128 /* Can do interiors		    */

/* Polygonal Capabilities */
#define CP_NONE 	    0	/* No clipping of output	    */
#define CP_RECTANGLE	    1	/* Output clipped to rects	    */

/* Text Capabilities */
#define TC_OP_CHARACTER     0x0001  /* Can do OutputPrecision	CHARACTER      */
#define TC_OP_STROKE	    0x0002  /* Can do OutputPrecision	STROKE	       */
#define TC_CP_STROKE	    0x0004  /* Can do ClipPrecision	STROKE	       */
#define TC_CR_90	    0x0008  /* Can do CharRotAbility	90	       */
#define TC_CR_ANY	    0x0010  /* Can do CharRotAbility	ANY	       */
#define TC_SF_X_YINDEP	    0x0020  /* Can do ScaleFreedom	X_YINDEPENDENT */
#define TC_SA_DOUBLE	    0x0040  /* Can do ScaleAbility	DOUBLE	       */
#define TC_SA_INTEGER	    0x0080  /* Can do ScaleAbility	INTEGER        */
#define TC_SA_CONTIN	    0x0100  /* Can do ScaleAbility	CONTINUOUS     */
#define TC_EA_DOUBLE	    0x0200  /* Can do EmboldenAbility	DOUBLE	       */
#define TC_IA_ABLE	    0x0400  /* Can do ItalisizeAbility	ABLE	       */
#define TC_UA_ABLE	    0x0800  /* Can do UnderlineAbility	ABLE	       */
#define TC_SO_ABLE	    0x1000  /* Can do StrikeOutAbility	ABLE	       */
#define TC_RA_ABLE	    0x2000  /* Can do RasterFontAble	ABLE	       */
#define TC_VA_ABLE	    0x4000  /* Can do VectorFontAble	ABLE	       */
#define TC_RESERVED	    0x8000

#endif /* NOGDICAPMASKS */

/* Raster Capabilities */
#define RC_BITBLT	    1	    /* Can do standard BLT.		*/
#define RC_BANDING	    2	    /* Device requires banding support	*/
#define RC_SCALING	    4	    /* Device requires scaling support	*/
#define RC_BITMAP64	    8	    /* Device can support >64K bitmap	*/
#define	RC_GDI20_OUTPUT	    0x0010	/* has 2.0 output calls	 	*/
#define	RC_DI_BITMAP	    0x0080	/* supports DIB to memory	*/
#define	RC_PALETTE	    0x0100	/* supports a palette		*/
#define	RC_DIBTODEV	    0x0200	/* supports DIBitsToDevice	*/
#define	RC_BIGFONT	    0x0400	/* supports >64K fonts		*/
#define	RC_STRETCHBLT	    0x0800	/* supports StretchBlt		*/
#define	RC_FLOODFILL	    0x1000	/* supports FloodFill		*/
#define	RC_STRETCHDIB	    0x2000	/* supports StretchDIBits	*/


/* palette entry flags */

#define PC_RESERVED	0x01	/* palette index used for animation */
#define PC_EXPLICIT	0x02	/* palette index is explicit to device */
#define	PC_NOCOLLAPSE	0x04	/* do not match color to system palette */

/* DIB color table identifiers */

#define	DIB_RGB_COLORS	0	/* color table in RGBTriples */
#define	DIB_PAL_COLORS	1	/* color table in palette indices */

/* constants for Get/SetSystemPaletteUse() */

#define	SYSPAL_STATIC	1
#define	SYSPAL_NOSTATIC 2

/* constants for CreateDIBitmap */
#define	CBM_INIT	0x04L	/* initialize bitmap */

#ifndef NODRAWTEXT

/* DrawText() Format Flags */
#define DT_TOP		    0x0000
#define DT_LEFT 	    0x0000
#define DT_CENTER	    0x0001
#define DT_RIGHT	    0x0002
#define DT_VCENTER	    0x0004
#define DT_BOTTOM	    0x0008
#define DT_WORDBREAK	    0x0010
#define DT_SINGLELINE	    0x0020
#define DT_EXPANDTABS	    0x0040
#define DT_TABSTOP	    0x0080
#define DT_NOCLIP	    0x0100
#define DT_EXTERNALLEADING  0x0200
#define DT_CALCRECT	    0x0400
#define DT_NOPREFIX	    0x0800
#define DT_INTERNAL	    0x1000


int  API DrawText(HDC, LPSTR, int, LPRECT, WORD);
BOOL API DrawIcon(HDC, int, int, HICON);

#endif /* NODRAWTEXT */

/* ExtFloodFill style flags */
#define  FLOODFILLBORDER   0
#define  FLOODFILLSURFACE  1

HDC   API GetWindowDC(HWND);
HDC   API GetDC(HWND);
int   API ReleaseDC(HWND, HDC);

#ifdef WIN31

HDC API GetDCEx(register HWND hwnd, HRGN hrgnClip, DWORD flags);

/* GetDCEx() flags */
#define DCX_WINDOW	    0x00000001L
#define DCX_CACHE	    0x00000002L
#define DCX_NORESETATTRS    0x00000004L
#define DCX_CLIPCHILDREN    0x00000008L
#define DCX_CLIPSIBLINGS    0x00000010L
#define DCX_PARENTCLIP	    0x00000020L

#define DCX_EXCLUDERGN	    0x00000040L
#define DCX_INTERSECTRGN    0x00000080L

#define DCX_EXCLUDEUPDATE   0x00000100L
#define DCX_INTERSECTUPDATE 0x00000200L

#define DCX_LOCKWINDOWUPDATE 0x00000400L


#define DCX_USESTYLE	    0x00010000L
#define DCX_NORECOMPUTE     0x00100000L
#define DCX_VALIDATE	    0x00200000L



#endif	/* WIN31 */


HDC   API CreateDC(LPSTR, LPSTR, LPSTR, LPVOID);
HDC   API CreateIC(LPSTR, LPSTR, LPSTR, LPVOID);
HDC   API CreateCompatibleDC(HDC);
BOOL  API DeleteDC(HDC);
int   API SaveDC(HDC);
BOOL  API RestoreDC(HDC, int);
DWORD API MoveTo(HDC, int, int);
DWORD API GetCurrentPosition(HDC);
BOOL  API LineTo(HDC, int, int);
DWORD API GetDCOrg(HDC);

int   API MulDiv(int, int, int);

BOOL API ExtTextOut(HDC, int, int, WORD, LPRECT, LPSTR, WORD, LPINT);

BOOL API Polyline(HDC, LPPOINT, int);
BOOL API Polygon(HDC, LPPOINT, int);
BOOL API PolyPolygon(HDC, LPPOINT, LPINT, int);

BOOL  API Rectangle(HDC, int, int, int, int);
BOOL  API RoundRect(HDC, int, int, int, int, int, int);
BOOL  API Ellipse(HDC, int, int, int, int);
BOOL  API Arc(HDC, int, int, int, int, int, int, int, int);
BOOL  API Chord(HDC, int, int, int, int, int, int, int, int);
BOOL  API Pie(HDC, int, int, int, int, int, int, int, int);
BOOL  API PatBlt(HDC, int, int, int, int, DWORD);
BOOL  API BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);
BOOL  API StretchBlt(HDC, int, int, int, int, HDC, int, int, int, int, DWORD);
BOOL  API TextOut(HDC, int, int, LPSTR, int);
LONG  API TabbedTextOut(HDC, int, int, LPSTR, int, int, LPINT, int);
BOOL  API GetCharWidth(HDC, WORD, WORD, LPINT);
DWORD API SetPixel( HDC, int, int, DWORD);
DWORD API GetPixel( HDC, int, int);
BOOL  API FloodFill( HDC, int, int, DWORD);
BOOL  API ExtFloodFill(HDC, int, int, DWORD, WORD);
void  API LineDDA(int, int, int, int, FARPROC, LPSTR);

HANDLE API GetStockObject(int);

HPEN API CreatePen(int, int, DWORD);
HPEN API CreatePenIndirect(LOGPEN FAR *);

HBRUSH API CreateSolidBrush(DWORD);
HBRUSH API CreateHatchBrush(int,DWORD);
DWORD  API SetBrushOrg(HDC, int, int);
DWORD  API GetBrushOrg(HDC);
HBRUSH API CreatePatternBrush(HBITMAP);
HBRUSH API CreateBrushIndirect(LOGBRUSH FAR *);

HBITMAP API CreateBitmap(int, int, BYTE, BYTE, LPSTR);
HBITMAP API CreateBitmapIndirect(BITMAP FAR *);
HBITMAP API CreateCompatibleBitmap(HDC, int, int);
HBITMAP API CreateDiscardableBitmap(HDC, int, int);

LONG  API SetBitmapBits(HBITMAP, DWORD, LPSTR);
LONG  API GetBitmapBits(HBITMAP, LONG, LPSTR);
DWORD API SetBitmapDimension(HBITMAP, int, int);
DWORD API GetBitmapDimension(HBITMAP);

HFONT API CreateFont(int, int, int, int, int, BYTE, BYTE, BYTE, BYTE, BYTE, BYTE, BYTE, BYTE, LPSTR);
HFONT API CreateFontIndirect(LOGFONT FAR *);

int  API SelectClipRgn(HDC, HRGN);
HRGN API CreateRectRgn(int, int, int, int);
void API SetRectRgn(HRGN, int, int, int, int);
HRGN API CreateRectRgnIndirect(LPRECT);
HRGN API CreateEllipticRgnIndirect(LPRECT);
HRGN API CreateEllipticRgn(int, int, int, int);
HRGN API CreatePolygonRgn(LPPOINT, int, int);
HRGN API CreatePolyPolygonRgn(LPPOINT, LPINT, int, int);
HRGN API CreateRoundRectRgn(int, int, int, int, int, int);

BOOL   API IsGDIObject(HANDLE);

int    API GetObject(HANDLE, int, LPVOID);
BOOL   API DeleteObject(HANDLE);
HANDLE API SelectObject(HDC, HANDLE);
BOOL   API UnrealizeObject(HBRUSH);

DWORD API SetBkColor(HDC, DWORD);
DWORD API GetBkColor(HDC);
int   API SetBkMode(HDC, int);
int   API GetBkMode(HDC);
DWORD API SetTextColor(HDC, DWORD);
DWORD API GetTextColor(HDC);
WORD  API SetTextAlign(HDC, WORD);
WORD  API GetTextAlign(HDC);
DWORD API SetMapperFlags(HDC, DWORD);
DWORD API GetAspectRatioFilter(HDC);
DWORD API GetNearestColor(HDC, DWORD);
int   API SetROP2(HDC, int);
int   API GetROP2(HDC);
int   API SetStretchBltMode(HDC, int);
int   API GetStretchBltMode(HDC);
int   API SetPolyFillMode(HDC, int);
int   API GetPolyFillMode(HDC);
int   API SetMapMode(HDC, int);
int   API GetMapMode(HDC);
DWORD API SetWindowOrg(HDC, int, int);
DWORD API GetWindowOrg(HDC);
DWORD API SetWindowExt(HDC, int, int);
DWORD API GetWindowExt(HDC);
DWORD API SetViewportOrg(HDC, int, int);
DWORD API GetViewportOrg(HDC);
DWORD API SetViewportExt(HDC, int, int);
DWORD API GetViewportExt(HDC);
DWORD API OffsetViewportOrg(HDC, int, int);
DWORD API ScaleViewportExt(HDC, int, int, int, int);
DWORD API OffsetWindowOrg(HDC, int, int);
DWORD API ScaleWindowExt(HDC, int, int, int, int);

int  API GetClipBox(HDC, LPRECT);
int  API IntersectClipRect(HDC, int, int, int, int);
int  API OffsetClipRgn(HDC, int, int);
int  API ExcludeClipRect(HDC, int, int, int, int);
BOOL API PtVisible(HDC, int, int);
int  API CombineRgn(HRGN, HRGN, HRGN, int);
BOOL API EqualRgn(HRGN, HRGN);
int  API OffsetRgn(HRGN, int, int);
int  API GetRgnBox(HRGN, LPRECT);

#ifdef WIN31

/* Drawing bounds accumulation APIs */
WORD API SetBoundsRect(HDC hDC, LPRECT lprcBounds, WORD flags);
WORD API GetBoundsRect(HDC hDC, LPRECT lprcBounds, WORD flags);

#define DCB_RESET       0x0001
#define DCB_ACCUMULATE  0x0002
#define DCB_DIRTY	DCB_ACCUMULATE
#define DCB_SET 	(DCB_RESET | DCB_ACCUMULATE)
#define DCB_ENABLE      0x0004
#define DCB_DISABLE     0x0008

#endif	/* WIN31 */

int   API SetTextJustification(HDC, int, int);
DWORD API GetTextExtent(HDC, LPSTR, int);
DWORD API GetTabbedTextExtent(HDC, LPSTR, int, int, LPINT);
int   API SetTextCharacterExtra(HDC, int);
int   API GetTextCharacterExtra(HDC);

#ifdef WIN31
DWORD API GetTextExtentEx(HDC, LPSTR, int, int, LPINT, LPINT);
#endif	/* WIN31 */

HANDLE API GetMetaFile(LPSTR);
BOOL   API DeleteMetaFile(HANDLE);
HANDLE API CopyMetaFile(HANDLE, LPSTR);

#ifndef NOMETAFILE
void API PlayMetaFileRecord(HDC, LPHANDLETABLE, LPMETARECORD, WORD);
BOOL API EnumMetaFile(HDC, LOCALHANDLE, FARPROC, BYTE FAR *);
#endif

BOOL API PlayMetaFile(HDC, HANDLE);
int API Escape(HDC, int, int, LPSTR, LPSTR);
int API EnumFonts(HDC, LPSTR, FARPROC, LPSTR);
int API EnumFontFamilies(HDC, LPSTR, FARPROC, LPSTR);
int API EnumObjects(HDC, int, FARPROC, LPSTR);
int API GetTextFace(HDC, int, LPSTR);


#ifndef NOTEXTMETRIC
BOOL API GetTextMetrics(HDC, LPTEXTMETRIC );
#endif

int API GetDeviceCaps(HDC, int);

int API SetEnvironment(LPSTR, LPSTR, WORD);
int API GetEnvironment(LPSTR, LPSTR, WORD);

BOOL API DPtoLP(HDC, LPPOINT, int);
BOOL API LPtoDP(HDC, LPPOINT, int);

HANDLE API CreateMetaFile(LPSTR);
HANDLE API CloseMetaFile(HANDLE);
HANDLE API GetMetaFileBits(HANDLE);
HANDLE API SetMetaFileBits(HANDLE);

int API SetDIBits(HDC,HANDLE,WORD,WORD,LPSTR,LPBITMAPINFO,WORD);
int API GetDIBits(HDC,HANDLE,WORD,WORD,LPSTR,LPBITMAPINFO,WORD);
int API SetDIBitsToDevice(HDC,WORD,WORD,WORD,WORD,
					WORD,WORD,WORD,WORD,
					LPSTR,LPBITMAPINFO,WORD);
HBITMAP API CreateDIBitmap(HDC,LPBITMAPINFOHEADER,DWORD,LPSTR,
						LPBITMAPINFO,WORD);
HBRUSH API CreateDIBPatternBrush(HANDLE,WORD);
int API StretchDIBits(HDC, WORD, WORD, WORD, WORD, WORD,
			WORD, WORD, WORD, LPSTR, LPBITMAPINFO, WORD, DWORD);

HPALETTE API CreatePalette (LPLOGPALETTE);
HPALETTE  API SelectPalette (HDC,HPALETTE, BOOL) ;
WORD API RealizePalette (HDC) ;
int  API UpdateColors (HDC) ;
void API AnimatePalette(HPALETTE, WORD, WORD, LPPALETTEENTRY);
WORD API SetPaletteEntries(HPALETTE,WORD,WORD,LPPALETTEENTRY);
WORD API GetPaletteEntries(HPALETTE,WORD,WORD,LPPALETTEENTRY);
WORD API GetNearestPaletteIndex(HPALETTE, DWORD);
BOOL API ResizePalette(HPALETTE, WORD);

WORD API GetSystemPaletteEntries(HDC,WORD,WORD,LPPALETTEENTRY);
WORD API GetSystemPaletteUse(HDC);
WORD API SetSystemPaletteUse(HDC, WORD);

#ifndef NOSCALABLEFONT

/*  GDI scalable font API prototypes and data structures: */

typedef struct _PANOSE { /* panose */
    BYTE    bFamilyType;
    BYTE    bSerifStyle;
    BYTE    bWeight;
    BYTE    bProportion;
    BYTE    bContrast;
    BYTE    bStrokeVariation;
    BYTE    bArmStyle;
    BYTE    bLetterform;
    BYTE    bMidline;
    BYTE    bXHeight;
} PANOSE;

#ifndef NOTEXTMETRIC

typedef struct _OUTLINETEXTMETRIC {
    WORD otmSize;		  /* I size of this structure		     */
    TEXTMETRIC otmTextMetrics;	  /* regular text metrics		     */
    BYTE otmFiller;		  /* want to be word aligned		     */
    PANOSE otmPanoseNumber;	  /* Panose number of font		     */
    WORD otmfsSelection;	  /* B Font selection flags (see #defines)   */
    WORD otmfsType;		  /* B Type indicators	(see #defines)	     */
    WORD otmsCharSlopeRise;	  /* Slope angle Rise / Run   1 vertical     */
    WORD otmsCharSlopeRun;	  /*			      0 vertical     */
    WORD otmEMSquare;		  /* N size of EM			     */
    WORD otmAscent;		  /* D ascent above baseline		     */
    WORD otmDescent;		  /* D descent below baseline		     */
    WORD otmLineGap;		  /* D					     */
    WORD otmCapEmHeight;	  /* D height of upper case M		     */
    WORD otmXHeight;		  /* D height of lower case chars in font    */
    RECT otmrcFontBox;		  /* D Font bounding box		     */
    WORD otmMacAscent;		  /* D ascent above baseline for Mac	     */
    WORD otmMacDescent; 	  /* D descent below baseline for Mac	     */
    WORD otmMacLineGap; 	  /* D					     */
    WORD otmusMinimumPPEM;	  /* D Minimum point ppem		     */
    POINT otmptSubscriptSize;	  /* D Size of subscript		     */
    POINT otmptSubscriptOffset;   /* D Offset of subscript		     */
    POINT otmptSuperscriptSize;   /* D Size of superscript		     */
    POINT otmptSuperscriptOffset; /* D Offset of superscript		     */
    WORD otmsStrikeoutSize;	  /* D Strikeout size			     */
    WORD otmsStrikeoutPosition;   /* D Strikeout position		     */
    WORD otmsUnderscoreSize;	  /* D Underscore size			     */
    WORD otmsUnderscorePosition;  /* D Underscore position		     */
    PSTR otmpFamilyName;	  /* offset to family name		     */
    PSTR otmpFaceName;		  /* offset to face name		     */
    PSTR otmpStyleName; 	  /* offset to Style string		     */
    PSTR otmpFullName;		  /* offset to full name		     */
} OUTLINETEXTMETRIC;

typedef OUTLINETEXTMETRIC   FAR *LPOUTLINETEXTMETRIC;

#endif /* NOTEXTMETRIC */

typedef struct _FIXED {
    WORD    fract;
    short   value;
} FIXED;

typedef struct _MAT2 {
     FIXED eM11;
     FIXED eM12;
     FIXED eM21;
     FIXED eM22;
} MAT2;

typedef MAT2		FAR *LPMAT2;

typedef struct _GLYPHMETRICS {
    WORD    gmBlackBoxX;
    WORD    gmBlackBoxY;
    POINT   gmptGlyphOrigin;
    short   gmCellIncX;
    short   gmCellIncY;
} GLYPHMETRICS;

typedef GLYPHMETRICS	FAR *LPGLYPHMETRICS;

typedef struct _ABC {
    short   abcA;
    WORD    abcB;
    short   abcC;
} ABC;

typedef ABC		FAR *LPABC;
typedef WORD		FAR *LPFONTDIR;

typedef struct	_RASTERIZER_STATUS {
    short   nSize;
    short   wFlags;
    short   nLanguageID;
} RASTERIZER_STATUS;

typedef RASTERIZER_STATUS   FAR *LPRASTERIZER_STATUS;

/* bits defined in wFlags of RASTERIZER_STATUS */

#define TT_AVAILABLE	0x0001
#define TT_ENABLED	0x0002

DWORD API ConvertOutlineFontFile(LPSTR, LPSTR, LPSTR);
DWORD API GetFontData(HDC, DWORD, DWORD, LPSTR, DWORD);
DWORD API GetGlyphOutline(HDC, WORD, WORD, LPGLYPHMETRICS, DWORD, LPSTR, LPMAT2);
DWORD API EngineMakeFontDir(HDC, LPFONTDIR, LPSTR);
BOOL  API CreateScalableFontResource(HDC, LPSTR, LPSTR, LPSTR);
BOOL  API GetCharABCWidths(HDC, WORD, WORD, LPABC);
BOOL  API GetRasterizerCaps(LPRASTERIZER_STATUS, int);

#ifndef NOTEXTMETRIC

DWORD API GetOutlineTextMetrics(HDC, WORD, LPOUTLINETEXTMETRIC);

#endif /* NOTEXTMETRIC */
#endif /* NOSCALABLEFONT */
#endif /* NOGDI */


/*--------------------------------------------------------------------------*/
/*	USER Section							    */
/*--------------------------------------------------------------------------*/

#ifndef NOUSER

int API wvsprintf(LPSTR,LPSTR,LPSTR);


#ifdef __cplusplus
extern "C"
{
#endif	/* __cplusplus */

int FAR cdecl wsprintf(LPSTR,LPSTR,...);

#ifdef __cplusplus
}
#endif	/* __cplusplus */

#ifndef NOSCROLL

/* Scroll Bar Constants */
#define SB_HORZ		    0
#define SB_VERT		    1
#define SB_CTL		    2
#define SB_BOTH		    3

#define SB_MAX		    3

#define ESB_ENABLE_BOTH     0
#define ESB_DISABLE_LTUP    1
#define ESB_DISABLE_RTDN    2
#define ESB_DISABLE_BOTH    3

#define ESB_MAX 	    3


/* Scroll Bar Commands */
#define SB_LINEUP	    0
#define SB_LINEDOWN	    1
#define SB_PAGEUP	    2
#define SB_PAGEDOWN	    3
#define SB_THUMBPOSITION    4
#define SB_THUMBTRACK	    5
#define SB_TOP		    6
#define SB_BOTTOM	    7
#define SB_ENDSCROLL	    8


#endif /* NOSCROLL */

#ifndef NOSHOWWINDOW

/* ShowWindow() Commands */
#define SW_HIDE		    0
#define SW_SHOWNORMAL	    1
#define SW_NORMAL	    1
#define SW_SHOWMINIMIZED    2
#define SW_SHOWMAXIMIZED    3
#define SW_MAXIMIZE	    3
#define SW_SHOWNOACTIVATE   4
#define SW_SHOW		    5
#define SW_MINIMIZE	    6
#define SW_SHOWMINNOACTIVE  7
#define SW_SHOWNA	    8
#define SW_RESTORE          9


/* Old ShowWindow() Commands */
#define HIDE_WINDOW	    0
#define SHOW_OPENWINDOW     1
#define SHOW_ICONWINDOW     2
#define SHOW_FULLSCREEN     3
#define SHOW_OPENNOACTIVATE 4

/* Identifiers for the WM_SHOWWINDOW message */
#define SW_PARENTCLOSING    1
#define SW_OTHERZOOM	    2
#define SW_PARENTOPENING    3
#define SW_OTHERUNZOOM	    4

#endif /* NOSHOWWINDOW */

/* Region Flags */
#define ERROR		    0
#define NULLREGION	    1
#define SIMPLEREGION	    2
#define COMPLEXREGION	    3

/* CombineRgn() Styles */
#define RGN_AND 	    1
#define RGN_OR		    2
#define RGN_XOR 	    3
#define RGN_DIFF	    4
#define RGN_COPY	    5

#ifndef NOVIRTUALKEYCODES

/* Virtual Keys, Standard Set */
#define VK_LBUTTON	    0x01
#define VK_RBUTTON	    0x02
#define VK_CANCEL	    0x03
#define VK_MBUTTON	    0x04    /* NOT contiguous with L & RBUTTON */
#define VK_BACK 	    0x08
#define VK_TAB		    0x09
#define VK_CLEAR	    0x0C
#define VK_RETURN	    0x0D
#define VK_SHIFT	    0x10
#define VK_CONTROL	    0x11
#define VK_MENU 	    0x12
#define VK_PAUSE	    0x13
#define VK_CAPITAL	    0x14
#define VK_ESCAPE	    0x1B
#define VK_SPACE	    0x20
#define VK_PRIOR	    0x21
#define VK_NEXT 	    0x22
#define VK_END		    0x23
#define VK_HOME 	    0x24
#define VK_LEFT 	    0x25
#define VK_UP		    0x26
#define VK_RIGHT	    0x27
#define VK_DOWN 	    0x28
#define VK_SELECT	    0x29
#define VK_PRINT	    0x2A
#define VK_EXECUTE	    0x2B
#define VK_SNAPSHOT	    0x2C
/* #define VK_COPY 	    0x2C not used by keyboards. */
#define VK_INSERT	    0x2D
#define VK_DELETE	    0x2E
#define VK_HELP 	    0x2F

/* VK_A thru VK_Z are the same as their ASCII equivalents: 'A' thru 'Z' */
/* VK_0 thru VK_9 are the same as their ASCII equivalents: '0' thru '0' */

#define VK_NUMPAD0	    0x60
#define VK_NUMPAD1	    0x61
#define VK_NUMPAD2	    0x62
#define VK_NUMPAD3	    0x63
#define VK_NUMPAD4	    0x64
#define VK_NUMPAD5	    0x65
#define VK_NUMPAD6	    0x66
#define VK_NUMPAD7	    0x67
#define VK_NUMPAD8	    0x68
#define VK_NUMPAD9	    0x69
#define VK_MULTIPLY	    0x6A
#define VK_ADD		    0x6B
#define VK_SEPARATOR	    0x6C
#define VK_SUBTRACT	    0x6D
#define VK_DECIMAL	    0x6E
#define VK_DIVIDE	    0x6F
#define VK_F1		    0x70
#define VK_F2		    0x71
#define VK_F3		    0x72
#define VK_F4		    0x73
#define VK_F5		    0x74
#define VK_F6		    0x75
#define VK_F7		    0x76
#define VK_F8		    0x77
#define VK_F9		    0x78
#define VK_F10		    0x79
#define VK_F11		    0x7A
#define VK_F12		    0x7B
#define VK_F13		    0x7C
#define VK_F14		    0x7D
#define VK_F15		    0x7E
#define VK_F16		    0x7F

#define VK_NUMLOCK	    0x90
#define VK_SCROLL           0x91

#endif /* NOVIRTUALKEYCODES */

typedef struct tagWNDCLASS
  {
    WORD	style;
    LONG	(API *lpfnWndProc)(HWND, unsigned, WORD, LONG);
    int 	cbClsExtra;
    int 	cbWndExtra;
    HANDLE	hInstance;
    HICON	hIcon;
    HCURSOR	hCursor;
    HBRUSH	hbrBackground;
    LPSTR	lpszMenuName;
    LPSTR	lpszClassName;
  } WNDCLASS;
typedef WNDCLASS	    *PWNDCLASS;
typedef WNDCLASS NEAR	    *NPWNDCLASS;
typedef WNDCLASS FAR	    *LPWNDCLASS;

#ifndef NOMSG

/* Message structure */
typedef struct tagMSG
  {
    HWND	hwnd;
    WORD	message;
    WORD	wParam;
    LONG	lParam;
    DWORD	time;
    POINT	pt;
  } MSG;
typedef MSG		    *PMSG;
typedef MSG NEAR	    *NPMSG;
typedef MSG FAR 	    *LPMSG;

#endif /* NOMSG */

#ifndef NOWINOFFSETS

/* Window field offsets for GetWindowLong() and GetWindowWord() */
#define GWL_WNDPROC	    (-4)
#define GWW_HINSTANCE	    (-6)
#define GWW_HWNDPARENT	    (-8)
#define GWW_ID		    (-12)
#define GWL_STYLE	    (-16)
#define GWL_EXSTYLE	    (-20)

/* Class field offsets for GetClassLong() and GetClassWord() */
#define GCL_MENUNAME	    (-8)
#define GCW_HBRBACKGROUND   (-10)
#define GCW_HCURSOR	    (-12)
#define GCW_HICON	    (-14)
#define GCW_HMODULE	    (-16)
#define GCW_CBWNDEXTRA	    (-18)
#define GCW_CBCLSEXTRA	    (-20)
#define GCL_WNDPROC	    (-24)
#define GCW_STYLE	    (-26)


#endif /* NOWINOFFSETS */

#ifndef NOWINMESSAGES

/* Window Messages */
#define WM_NULL		    0x0000
#define WM_CREATE	    0x0001
#define WM_DESTROY	    0x0002
#define WM_MOVE		    0x0003
#define WM_SIZE		    0x0005
#define WM_ACTIVATE	    0x0006
#define WM_SETFOCUS	    0x0007
#define WM_KILLFOCUS	    0x0008
#define WM_ENABLE	    0x000A
#define WM_SETREDRAW	    0x000B
#define WM_SETTEXT	    0x000C
#define WM_GETTEXT	    0x000D
#define WM_GETTEXTLENGTH    0x000E
#define WM_PAINT	    0x000F
#define WM_CLOSE	    0x0010
#define WM_QUERYENDSESSION  0x0011
#define WM_QUIT		    0x0012
#define WM_QUERYOPEN	    0x0013
#define WM_ERASEBKGND	    0x0014
#define WM_SYSCOLORCHANGE   0x0015
#define WM_ENDSESSION	    0x0016
#define WM_SHOWWINDOW	    0x0018
#define WM_CTLCOLOR	    0x0019
#define WM_WININICHANGE	    0x001A
#define WM_DEVMODECHANGE    0x001B
#define WM_ACTIVATEAPP	    0x001C
#define WM_FONTCHANGE	    0x001D
#define WM_TIMECHANGE	    0x001E
#define WM_CANCELMODE	    0x001F
#define WM_SETCURSOR	    0x0020
#define WM_MOUSEACTIVATE    0x0021
#define WM_CHILDACTIVATE    0x0022
#define WM_QUEUESYNC        0x0023
#define WM_GETMINMAXINFO    0x0024
#define WM_PAINTICON	    0x0026
#define WM_ICONERASEBKGND   0x0027
#define WM_NEXTDLGCTL	    0x0028
#define WM_SPOOLERSTATUS    0x002A
#define WM_DRAWITEM         0x002B
#define WM_MEASUREITEM      0x002C
#define WM_DELETEITEM       0x002D
#define WM_VKEYTOITEM       0x002E
#define WM_CHARTOITEM       0x002F
#define WM_SETFONT          0x0030
#define WM_GETFONT	    0x0031
#define WM_SETHOTKEY        0x0032
#define WM_GETHOTKEY        0x0033
#define WM_QUERYDRAGICON    0x0037

#define WM_COMPAREITEM	    0x0039
#define WM_COMPACTING       0x0041

#ifdef WIN31
#define WM_OTHERWINDOWCREATED   0x0042
#define WM_OTHERWINDOWDESTROYED 0x0043
#define WM_COMMNOTIFY		0x0044

#define WM_WINDOWPOSCHANGING	0x0046
#define WM_WINDOWPOSCHANGED	0x0047
#define WM_POWER                0x0048
#endif	/* WIN31 */

#define WM_NCCREATE	    0x0081
#define WM_NCDESTROY	    0x0082
#define WM_NCCALCSIZE	    0x0083
#define WM_NCHITTEST	    0x0084
#define WM_NCPAINT	    0x0085
#define WM_NCACTIVATE	    0x0086
#define WM_GETDLGCODE	    0x0087
#define WM_NCMOUSEMOVE	    0x00A0
#define WM_NCLBUTTONDOWN    0x00A1
#define WM_NCLBUTTONUP	    0x00A2
#define WM_NCLBUTTONDBLCLK  0x00A3
#define WM_NCRBUTTONDOWN    0x00A4
#define WM_NCRBUTTONUP	    0x00A5
#define WM_NCRBUTTONDBLCLK  0x00A6
#define WM_NCMBUTTONDOWN    0x00A7
#define WM_NCMBUTTONUP	    0x00A8
#define WM_NCMBUTTONDBLCLK  0x00A9

#define WM_KEYFIRST	    0x0100
#define WM_KEYDOWN	    0x0100
#define WM_KEYUP	    0x0101
#define WM_CHAR		    0x0102
#define WM_DEADCHAR	    0x0103
#define WM_SYSKEYDOWN	    0x0104
#define WM_SYSKEYUP	    0x0105
#define WM_SYSCHAR	    0x0106
#define WM_SYSDEADCHAR	    0x0107
#define WM_KEYLAST	    0x0108

#define WM_INITDIALOG	    0x0110
#define WM_COMMAND	    0x0111
#define WM_SYSCOMMAND	    0x0112
#define WM_TIMER	    0x0113
#define WM_HSCROLL	    0x0114
#define WM_VSCROLL	    0x0115
#define WM_INITMENU	    0x0116
#define WM_INITMENUPOPUP    0x0117
#define WM_MENUSELECT	    0x011F
#define WM_MENUCHAR	    0x0120
#define WM_ENTERIDLE	    0x0121


#define WM_MOUSEFIRST	    0x0200
#define WM_MOUSEMOVE	    0x0200
#define WM_LBUTTONDOWN	    0x0201
#define WM_LBUTTONUP	    0x0202
#define WM_LBUTTONDBLCLK    0x0203
#define WM_RBUTTONDOWN	    0x0204
#define WM_RBUTTONUP	    0x0205
#define WM_RBUTTONDBLCLK    0x0206
#define WM_MBUTTONDOWN	    0x0207
#define WM_MBUTTONUP	    0x0208
#define WM_MBUTTONDBLCLK    0x0209
#define WM_MOUSELAST	    0x0209

#define WM_PARENTNOTIFY     0x0210
#define WM_MDICREATE	    0x0220
#define WM_MDIDESTROY	    0x0221
#define WM_MDIACTIVATE	    0x0222
#define WM_MDIRESTORE	    0x0223
#define WM_MDINEXT	    0x0224
#define WM_MDIMAXIMIZE	    0x0225
#define WM_MDITILE	    0x0226
#define WM_MDICASCADE	    0x0227
#define WM_MDIICONARRANGE   0x0228
#define WM_MDIGETACTIVE     0x0229
#define WM_MDISETMENU	    0x0230
#define WM_DROPFILES	    0x0233


#define WM_CUT		    0x0300
#define WM_COPY		    0x0301
#define WM_PASTE	    0x0302
#define WM_CLEAR	    0x0303
#define WM_UNDO		    0x0304
#define WM_RENDERFORMAT	    0x0305
#define WM_RENDERALLFORMATS 0x0306
#define WM_DESTROYCLIPBOARD 0x0307
#define WM_DRAWCLIPBOARD    0x0308
#define WM_PAINTCLIPBOARD   0x0309
#define WM_VSCROLLCLIPBOARD 0x030A
#define WM_SIZECLIPBOARD    0x030B
#define WM_ASKCBFORMATNAME  0x030C
#define WM_CHANGECBCHAIN    0x030D
#define WM_HSCROLLCLIPBOARD 0x030E
#define WM_QUERYNEWPALETTE  0x030F
#define WM_PALETTEISCHANGING 0x0310
#define WM_PALETTECHANGED   0x0311

#ifdef WIN31
#define WM_PENWINFIRST      0x0380
#define WM_PENWINLAST       0x038F


#define WM_COALESCE_FIRST   0x0390
#define WM_COALESCE_LAST    0x039F


#endif	/* WIN31 */



/* NOTE: All Message Numbers below 0x0400 are RESERVED. */

/* Private Window Messages Start Here: */
#define WM_USER		    0x0400

/* WM_SIZE message wParam values */
#define SIZENORMAL	    0
#define SIZEICONIC	    1
#define SIZEFULLSCREEN	    2
#define SIZEZOOMSHOW	    3
#define SIZEZOOMHIDE	    4

#ifdef WIN31

/* WM_WINDOWPOSCHANGING/CHANGED struct pointed to by lParam */
typedef struct tagWINDOWPOS
{
    HWND    hwnd;
    HWND    hwndInsertAfter;
    int     x;
    int     y;
    int     cx;
    int     cy;
    WORD    flags;
} WINDOWPOS;
typedef WINDOWPOS FAR *LPWINDOWPOS;

#endif /* WIN31 */

#ifndef NONCMESSAGES

/* WM_SYNCTASK Commands */
#define ST_BEGINSWP	    0
#define ST_ENDSWP	    1

/* WinWhere() Area Codes */
#define HTERROR 	    (-2)
#define HTTRANSPARENT	    (-1)
#define HTNOWHERE	    0
#define HTCLIENT	    1
#define HTCAPTION	    2
#define HTSYSMENU	    3
#define HTGROWBOX	    4
#define HTSIZE		    HTGROWBOX
#define HTMENU		    5
#define HTHSCROLL	    6
#define HTVSCROLL	    7
#define HTREDUCE	    8
#define HTZOOM		    9
#define HTLEFT		    10
#define HTRIGHT 	    11
#define HTTOP		    12
#define HTTOPLEFT	    13
#define HTTOPRIGHT	    14
#define HTBOTTOM	    15
#define HTBOTTOMLEFT	    16
#define HTBOTTOMRIGHT	    17

#ifdef WIN31

/* WM_NCCALCSIZE parameter structure */
typedef struct tagNCCALCSIZE_PARAMS
{
    RECT	   rgrc[3];
    WINDOWPOS FAR* lppos;
} NCCALCSIZE_PARAMS;
typedef NCCALCSIZE_PARAMS FAR* LPNCCALCSIZE_PARAMS;

/* WM_NCCALCSIZE "window valid rect" return values */
#define WVR_ALIGNTOP	    0x0010
#define WVR_ALIGNLEFT	    0x0020
#define WVR_ALIGNBOTTOM     0x0040
#define WVR_ALIGNRIGHT	    0x0080
#define WVR_HREDRAW	    0x0100
#define WVR_VREDRAW	    0x0200
#define WVR_REDRAW	    (WVR_HREDRAW | WVR_VREDRAW)
#define WVR_VALIDRECTS	    0x0400


#endif	/* WIN31 */

#endif /* NONCMESSAGES */

/* WM_MOUSEACTIVATE Return Codes */
#define MA_ACTIVATE	    1
#define MA_ACTIVATEANDEAT   2
#define MA_NOACTIVATE	    3

#ifdef WIN31
#define MA_NOACTIVATEANDEAT 4
#endif /* WIN31 */

WORD API RegisterWindowMessage(LPSTR);

#ifndef NOKEYSTATES

/* Key State Masks for Mouse Messages */
#define MK_LBUTTON	    0x0001
#define MK_RBUTTON	    0x0002
#define MK_SHIFT	    0x0004
#define MK_CONTROL	    0x0008
#define MK_MBUTTON	    0x0010

#endif /* NOKEYSTATES */

#endif /* NOWINMESSAGES */

#ifndef NOWINSTYLES

/* Window Styles */
#define WS_OVERLAPPED	    0x00000000L
#define WS_POPUP	    0x80000000L
#define WS_CHILD	    0x40000000L
#define WS_MINIMIZE	    0x20000000L
#define WS_VISIBLE	    0x10000000L
#define WS_DISABLED	    0x08000000L
#define WS_CLIPSIBLINGS     0x04000000L
#define WS_CLIPCHILDREN     0x02000000L
#define WS_MAXIMIZE	    0x01000000L
#define WS_CAPTION	    0x00C00000L     /* WS_BORDER | WS_DLGFRAME	*/
#define WS_BORDER	    0x00800000L
#define WS_DLGFRAME	    0x00400000L
#define WS_VSCROLL	    0x00200000L
#define WS_HSCROLL	    0x00100000L
#define WS_SYSMENU	    0x00080000L
#define WS_THICKFRAME	    0x00040000L
#define WS_GROUP	    0x00020000L
#define WS_TABSTOP	    0x00010000L

#define WS_MINIMIZEBOX	    0x00020000L
#define WS_MAXIMIZEBOX	    0x00010000L

#define WS_TILED	    WS_OVERLAPPED
#define WS_ICONIC	    WS_MINIMIZE
#define WS_SIZEBOX	    WS_THICKFRAME

/* Common Window Styles */
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#define WS_POPUPWINDOW	    (WS_POPUP | WS_BORDER | WS_SYSMENU)
#define WS_CHILDWINDOW	    (WS_CHILD)

#define WS_TILEDWINDOW	    (WS_OVERLAPPEDWINDOW)


/* Extended Window Styles */
#define WS_EX_DLGMODALFRAME  0x00000001L
#define WS_EX_NOPARENTNOTIFY 0x00000004L

#ifdef WIN31
#define WS_EX_TOPMOST	     0x00000008L
#define WS_EX_ACCEPTFILES    0x00000010L
#define WS_EX_TRANSPARENT    0x00000020L


#endif /* WIN31 */

/* Class styles */
#define CS_VREDRAW	    0x0001
#define CS_HREDRAW	    0x0002
#define CS_KEYCVTWINDOW     0x0004
#define CS_DBLCLKS	    0x0008

#define CS_OWNDC	    0x0020
#define CS_CLASSDC	    0x0040
#define CS_PARENTDC	    0x0080
#define CS_NOKEYCVT	    0x0100
#define CS_NOCLOSE	    0x0200
#define CS_SAVEBITS	    0x0800
#define CS_BYTEALIGNCLIENT  0x1000
#define CS_BYTEALIGNWINDOW  0x2000
#define CS_GLOBALCLASS	    0x4000  /* Global window class */


#endif /* NOWINSTYLES */

#ifndef NOCLIPBOARD

/* Predefined Clipboard Formats */
#define CF_TEXT 	     1
#define CF_BITMAP	     2
#define CF_METAFILEPICT      3
#define CF_SYLK 	     4
#define CF_DIF		     5
#define CF_TIFF 	     6
#define CF_OEMTEXT	     7
#define CF_DIB		     8
#define CF_PALETTE	     9
#define CF_PENDATA          10

#define CF_OWNERDISPLAY     0x0080
#define CF_DSPTEXT	    0x0081
#define CF_DSPBITMAP	    0x0082
#define CF_DSPMETAFILEPICT  0x0083

/* "Private" formats don't get GlobalFree()'d */
#define CF_PRIVATEFIRST     0x0200
#define CF_PRIVATELAST	    0x02FF

/* "GDIOBJ" formats do get DeleteObject()'d */
#define CF_GDIOBJFIRST	    0x0300
#define CF_GDIOBJLAST	    0x03FF

#endif /* NOCLIPBOARD */

typedef struct tagPAINTSTRUCT
  {
    HDC 	hdc;
    BOOL	fErase;
    RECT	rcPaint;
    BOOL	fRestore;
    BOOL	fIncUpdate;
    BYTE	rgbReserved[16];
  } PAINTSTRUCT;
typedef PAINTSTRUCT	    *PPAINTSTRUCT;
typedef PAINTSTRUCT NEAR    *NPPAINTSTRUCT;
typedef PAINTSTRUCT FAR     *LPPAINTSTRUCT;

typedef struct tagCREATESTRUCT
  {
    LPSTR	lpCreateParams;
    HANDLE	hInstance;
    HANDLE	hMenu;
    HWND	hwndParent;
    int 	cy;
    int 	cx;
    int 	y;
    int 	x;
    LONG	style;
    LPSTR	lpszName;
    LPSTR	lpszClass;
    DWORD	dwExStyle;
  } CREATESTRUCT;
typedef CREATESTRUCT FAR    *LPCREATESTRUCT;


/* Owner draw control types */
#define ODT_MENU	1
#define ODT_LISTBOX	2
#define ODT_COMBOBOX	3
#define ODT_BUTTON	4

/* Owner draw actions */
#define ODA_DRAWENTIRE	0x0001
#define ODA_SELECT	0x0002
#define ODA_FOCUS	0x0004

/* Owner draw state */
#define ODS_SELECTED	0x0001
#define ODS_GRAYED	0x0002
#define ODS_DISABLED	0x0004
#define ODS_CHECKED	0x0008
#define ODS_FOCUS	0x0010

/* MEASUREITEMSTRUCT for ownerdraw */
typedef struct tagMEASUREITEMSTRUCT
  {
    WORD	CtlType;
    WORD	CtlID;
    WORD	itemID;
    WORD	itemWidth;
    WORD	itemHeight;
    DWORD       itemData;
  } MEASUREITEMSTRUCT;
typedef MEASUREITEMSTRUCT NEAR *PMEASUREITEMSTRUCT;
typedef MEASUREITEMSTRUCT FAR  *LPMEASUREITEMSTRUCT;


/* DRAWITEMSTRUCT for ownerdraw */
typedef struct tagDRAWITEMSTRUCT
  {
    WORD	CtlType;
    WORD	CtlID;
    WORD	itemID;
    WORD	itemAction;
    WORD	itemState;
    HWND	hwndItem;
    HDC		hDC;
    RECT	rcItem;
    DWORD	itemData;
  } DRAWITEMSTRUCT;
typedef DRAWITEMSTRUCT NEAR *PDRAWITEMSTRUCT;
typedef DRAWITEMSTRUCT FAR  *LPDRAWITEMSTRUCT;

/* DELETEITEMSTRUCT for ownerdraw */
typedef struct tagDELETEITEMSTRUCT
  {
    WORD       CtlType;
    WORD       CtlID;
    WORD       itemID;
    HWND       hwndItem;
    DWORD      itemData;
  } DELETEITEMSTRUCT;
typedef DELETEITEMSTRUCT NEAR *PDELETEITEMSTRUCT;
typedef DELETEITEMSTRUCT FAR  *LPDELETEITEMSTRUCT;

/* COMPAREITEMSTUCT for ownerdraw sorting */
typedef struct tagCOMPAREITEMSTRUCT
  {
    WORD	CtlType;
    WORD	CtlID;
    HWND	hwndItem;
    WORD	itemID1;
    DWORD	itemData1;
    WORD	itemID2;
    DWORD	itemData2;
  } COMPAREITEMSTRUCT;
typedef COMPAREITEMSTRUCT NEAR *PCOMPAREITEMSTRUCT;
typedef COMPAREITEMSTRUCT FAR  *LPCOMPAREITEMSTRUCT;

#ifndef NOMSG

/* Message Function Templates */
BOOL API GetMessage(LPMSG, HWND, WORD, WORD);
BOOL API TranslateMessage(LPMSG);
LONG API DispatchMessage(LPMSG);
BOOL API PeekMessage(LPMSG, HWND, WORD, WORD, WORD);

/* PeekMessage() Options */
#define PM_NOREMOVE	    0x0000
#define PM_REMOVE	    0x0001
#define PM_NOYIELD	    0x0002

#endif /* NOMSG */


#ifndef NOLSTRING
int	    API lstrcmp( LPSTR, LPSTR );
int	    API lstrcmpi( LPSTR, LPSTR );
LPSTR	    API lstrcpy( LPSTR, LPSTR );
LPSTR	    API lstrcat( LPSTR, LPSTR );
int	    API lstrlen( LPSTR );
#endif	/* NOLSTRING */

#ifndef NOLFILEIO
int	    API _lopen( LPSTR, int );
int	    API _lclose( int );
int	    API _lcreat( LPSTR, int );
LONG	    API _llseek( int, long, int );
WORD	    API _lread( int, LPSTR, int );
WORD	    API _lwrite( int, LPSTR, int );

#define READ        0   /* Flags for _lopen */
#define WRITE       1
#define READ_WRITE  2
#endif	/* NOLFILEIO */

BOOL  API ExitWindows(DWORD dwReturnCode, WORD wReserved);
#define EW_RESTARTWINDOWS 0x42
#ifdef WIN31
#define EW_REBOOTSYSTEM   0x43
#endif /* WIN31 */


BOOL  API SwapMouseButton(BOOL);
DWORD API GetMessagePos(void);
LONG  API GetMessageTime(void);

#ifdef WIN31
LONG  API GetMessageExtraInfo(void);
#endif /* WIN31 */

HWND  API GetSysModalWindow(void);
HWND  API SetSysModalWindow(HWND);

LONG  API SendMessage(HWND, WORD, WORD, LONG);
BOOL  API PostMessage(HWND, WORD, WORD, LONG);
BOOL  API PostAppMessage(HANDLE, WORD, WORD, LONG);
void  API ReplyMessage(LONG);
void  API WaitMessage(void);
LONG  API DefWindowProc(HWND, WORD, WORD, LONG);
void  API PostQuitMessage(int);
LONG  API CallWindowProc(FARPROC, HWND, WORD, WORD, LONG);
BOOL  API InSendMessage(void);

WORD  API GetDoubleClickTime(void);
void  API SetDoubleClickTime(WORD);

BOOL  API RegisterClass(LPWNDCLASS);
BOOL  API UnregisterClass(LPSTR, HANDLE);
BOOL  API GetClassInfo(HANDLE, LPSTR, LPWNDCLASS);

BOOL  API SetMessageQueue(int);

#define CW_USEDEFAULT	    ((int)0x8000)
HWND  API CreateWindow(LPSTR, LPSTR, DWORD, int, int, int, int, HWND, HMENU, HANDLE, LPSTR);
HWND  API CreateWindowEx(DWORD, LPSTR, LPSTR, DWORD, int, int, int, int, HWND, HMENU, HANDLE, LPSTR);

BOOL API IsWindow(HWND);
BOOL API IsChild(HWND, HWND);
BOOL API DestroyWindow(HWND);

BOOL API ShowWindow(HWND, int);
BOOL API FlashWindow(HWND, BOOL);
void API ShowOwnedPopups(HWND, BOOL);

BOOL API OpenIcon(HWND);
void API CloseWindow(HWND);
void API MoveWindow(HWND, int, int, int, int, BOOL);
void API SetWindowPos(HWND, HWND, int, int, int, int, WORD);

#ifndef NODEFERWINDOWPOS

HANDLE API BeginDeferWindowPos(int nNumWindows);
HANDLE API DeferWindowPos(HANDLE hWinPosInfo, HWND hWnd, HWND hWndInsertAfter, int x, int y, int cx, int cy, WORD wFlags);
void API EndDeferWindowPos(HANDLE hWinPosInfo);

#endif /* NODEFERWINDOWPOS */

BOOL API IsWindowVisible(HWND);
BOOL API IsIconic(HWND);
BOOL API AnyPopup(void);
void API BringWindowToTop(HWND);
BOOL API IsZoomed(HWND);

/* Special HWND values for SetWindowPos() hwndInsertAfter */
#define HWND_TOP	((HWND)NULL)
#define HWND_BOTTOM	((HWND)1)
#define HWND_GROUPTOTOP ((HWND)-1)


/* SetWindowPos() and WINDOWPOS flags */
#define SWP_NOSIZE	    0x0001
#define SWP_NOMOVE	    0x0002
#define SWP_NOZORDER	    0x0004
#define SWP_NOREDRAW	    0x0008
#define SWP_NOACTIVATE	    0x0010
#define SWP_FRAMECHANGED    0x0020  /* The frame changed: send WM_NCCALCSIZE */
#define SWP_SHOWWINDOW	    0x0040
#define SWP_HIDEWINDOW	    0x0080
#define SWP_NOCOPYBITS	    0x0100
#define SWP_NOOWNERZORDER   0x0200  /* Don't do owner Z ordering */

#define SWP_DRAWFRAME	    SWP_FRAMECHANGED
#define SWP_NOREPOSITION    SWP_NOOWNERZORDER



#ifndef NOCTLMGR

HWND API CreateDialog(HANDLE, LPSTR, HWND, FARPROC);
HWND API CreateDialogIndirect(HANDLE, LPSTR, HWND, FARPROC);
HWND API CreateDialogParam(HANDLE, LPSTR, HWND, FARPROC, LONG);
HWND API CreateDialogIndirectParam(HANDLE, LPSTR, HWND, FARPROC, LONG);
int  API DialogBox(HANDLE, LPSTR, HWND, FARPROC);
int  API DialogBoxIndirect(HANDLE, HANDLE, HWND, FARPROC);
int  API DialogBoxParam(HANDLE, LPSTR, HWND, FARPROC, LONG);
int  API DialogBoxIndirectParam(HANDLE, HANDLE, HWND, FARPROC, LONG);
void API EndDialog(HWND, int);
HWND API GetDlgItem(HWND, int);
void API SetDlgItemInt(HWND, int, WORD, BOOL);
WORD API GetDlgItemInt(HWND, int, BOOL FAR *, BOOL);
void API SetDlgItemText(HWND, int, LPSTR);
int  API GetDlgItemText(HWND, int, LPSTR, int);
void API CheckDlgButton(HWND, int, WORD);
void API CheckRadioButton(HWND, int, int, int);
WORD API IsDlgButtonChecked(HWND, int);
LONG API SendDlgItemMessage(HWND, int, WORD, WORD, LONG);
HWND API GetNextDlgGroupItem(HWND, HWND, BOOL);
HWND API GetNextDlgTabItem(HWND, HWND, BOOL);
int  API GetDlgCtrlID(HWND);
long API GetDialogBaseUnits(void);
LONG API DefDlgProc(HWND, WORD, WORD, LONG);
#define DLGWINDOWEXTRA   30     /* Window extra byted needed for private dialog classes */

#endif /* NOCTLMGR */

#ifndef NOMSG
BOOL API CallMsgFilter(LPMSG, int);
#endif

#ifndef NOCLIPBOARD

/* Clipboard Manager Functions */
BOOL   API OpenClipboard(HWND);
BOOL   API CloseClipboard(void);

#ifdef WIN31
HWND   API GetOpenClipboardWindow(void);
#endif /* WIN31 */

HWND   API GetClipboardOwner(void);
HWND   API SetClipboardViewer(HWND);
HWND   API GetClipboardViewer(void);
BOOL   API ChangeClipboardChain(HWND, HWND);
HANDLE API SetClipboardData(WORD, HANDLE);
HANDLE API GetClipboardData(WORD);
WORD   API RegisterClipboardFormat(LPSTR);
int    API CountClipboardFormats(void);
WORD   API EnumClipboardFormats(WORD);
int    API GetClipboardFormatName(WORD, LPSTR, int);
BOOL   API EmptyClipboard(void);
BOOL   API IsClipboardFormatAvailable(WORD);
int    API GetPriorityClipboardFormat(WORD  FAR *, int);

#endif /* NOCLIPBOARD */

HWND API SetFocus(HWND);
HWND API GetFocus(void);
HWND API GetActiveWindow(void);
int  API GetKeyState(int);
int  API GetAsyncKeyState(int);
void API GetKeyboardState(BYTE FAR *);
void API SetKeyboardState(BYTE FAR *);
BOOL API EnableHardwareInput(BOOL);
BOOL API GetInputState(void);
HWND API GetCapture(void);
HWND API SetCapture(HWND);
void API ReleaseCapture(void);

#ifdef WIN31

DWORD API GetQueueStatus(WORD flags);

/* GetQueueStatus flags */
#define QS_KEY		0x0001
#define QS_MOUSEMOVE	0x0002
#define QS_MOUSEBUTTON	0x0004
#define QS_MOUSE	(QS_MOUSEMOVE | QS_MOUSEBUTTON)
#define QS_POSTMESSAGE	0x0008
#define QS_TIMER	0x0010
#define QS_PAINT	0x0020
#define QS_SENDMESSAGE	0x0040


#endif	/* WIN31 */

/* Windows Functions */
WORD API SetTimer(HWND, int, WORD, FARPROC);
BOOL API KillTimer(HWND, int);

BOOL API EnableWindow(HWND,BOOL);
BOOL API IsWindowEnabled(HWND);

HANDLE API LoadAccelerators(HANDLE, LPSTR);

#ifndef NOMSG
int  API TranslateAccelerator(HWND, HANDLE, LPMSG);
#endif

#ifndef NOSYSMETRICS

/* GetSystemMetrics() codes */
#define SM_CXSCREEN	     0
#define SM_CYSCREEN	     1
#define SM_CXVSCROLL	     2
#define SM_CYHSCROLL	     3
#define SM_CYCAPTION	     4
#define SM_CXBORDER	     5
#define SM_CYBORDER	     6
#define SM_CXDLGFRAME	     7
#define SM_CYDLGFRAME	     8
#define SM_CYVTHUMB	     9
#define SM_CXHTHUMB	     10
#define SM_CXICON	     11
#define SM_CYICON	     12
#define SM_CXCURSOR	     13
#define SM_CYCURSOR	     14
#define SM_CYMENU	     15
#define SM_CXFULLSCREEN      16
#define SM_CYFULLSCREEN      17
#define SM_CYKANJIWINDOW     18
#define SM_MOUSEPRESENT      19
#define SM_CYVSCROLL	     20
#define SM_CXHSCROLL	     21
#define SM_DEBUG	     22
#define SM_SWAPBUTTON	     23
#define SM_RESERVED1	     24
#define SM_RESERVED2	     25
#define SM_RESERVED3	     26
#define SM_RESERVED4	     27
#define SM_CXMIN	     28
#define SM_CYMIN	     29
#define SM_CXSIZE	     30
#define SM_CYSIZE	     31
#define SM_CXFRAME	     32
#define SM_CYFRAME	     33
#define SM_CXMINTRACK	     34
#define SM_CYMINTRACK	     35

#ifdef WIN31
#define SM_CXDOUBLECLK       36
#define SM_CYDOUBLECLK       37
#define SM_CXICONSPACING     38
#define SM_CYICONSPACING     39
#define SM_MENUDROPALIGNMENT 40
#define SM_PENWINDOWS        41
#endif /* WIN31 */


int API GetSystemMetrics(int);

#endif /* NOSYSMETRICS */

#ifndef NOMENUS

BOOL  API IsMenu(HMENU);

HMENU API LoadMenu(HANDLE, LPSTR);
HMENU API LoadMenuIndirect(LPSTR);
HMENU API GetMenu(HWND);
BOOL  API SetMenu(HWND, HMENU);
BOOL  API ChangeMenu(HMENU, WORD, LPSTR, WORD, WORD);
BOOL  API HiliteMenuItem(HWND, HMENU, WORD, WORD);
int   API GetMenuString(HMENU, WORD, LPSTR, int, WORD);
WORD  API GetMenuState(HMENU, WORD, WORD);
void  API DrawMenuBar(HWND);
HMENU API GetSystemMenu(HWND, BOOL);
HMENU API CreateMenu(void);
HMENU API CreatePopupMenu(void);
BOOL  API DestroyMenu(HMENU);
BOOL  API CheckMenuItem(HMENU, WORD, WORD);
BOOL  API EnableMenuItem(HMENU, WORD, WORD);
HMENU API GetSubMenu(HMENU, int);
WORD  API GetMenuItemID(HMENU, int);
WORD  API GetMenuItemCount(HMENU);

BOOL  API InsertMenu(HMENU, WORD, WORD, WORD, LPSTR);
BOOL  API AppendMenu(HMENU, WORD, WORD, LPSTR);
BOOL  API ModifyMenu(HMENU, WORD, WORD, WORD, LPSTR);
BOOL  API RemoveMenu(HMENU, WORD, WORD);
BOOL  API DeleteMenu(HMENU, WORD, WORD);
BOOL  API SetMenuItemBitmaps(HMENU, WORD, WORD, HBITMAP, HBITMAP);
LONG  API GetMenuCheckMarkDimensions(void);

BOOL  API TrackPopupMenu(HMENU, WORD, int, int, int, HWND, LPRECT);
/* Flags for TrackPopupMenu */
#define TPM_LEFTBUTTON  0x0000

#ifdef WIN31
#define TPM_RIGHTBUTTON 0x0002
#define TPM_LEFTALIGN   0x0000
#define TPM_CENTERALIGN 0x0004
#define TPM_RIGHTALIGN  0x0008


#endif /* WIN31 */

#endif /* NOMENUS */

BOOL API GrayString(HDC, HBRUSH, FARPROC, DWORD, int, int, int, int, int);
void API UpdateWindow(HWND);
HWND API SetActiveWindow(HWND);

HDC  API BeginPaint(HWND, LPPAINTSTRUCT);
void API EndPaint(HWND, LPPAINTSTRUCT);
BOOL API GetUpdateRect(HWND, LPRECT, BOOL);
int  API GetUpdateRgn(HWND, HRGN, BOOL);

int  API ExcludeUpdateRgn(HDC, HWND);

void API InvalidateRect(HWND, LPRECT, BOOL);
void API ValidateRect(HWND, LPRECT);

void API InvalidateRgn(HWND, HRGN, BOOL);
void API ValidateRgn(HWND, HRGN);

#ifdef WIN31

BOOL API RedrawWindow(HWND hwnd,
	LPRECT lprcUpdate, HRGN hrgnUpdate, WORD flags);

/* RedrawWindow() flags */
#define RDW_INVALIDATE		0x0001
#define RDW_INTERNALPAINT	0x0002
#define RDW_ERASE		0x0004

#define RDW_VALIDATE		0x0008
#define RDW_NOINTERNALPAINT	0x0010
#define RDW_NOERASE		0x0020

#define RDW_NOCHILDREN		0x0040
#define RDW_ALLCHILDREN 	0x0080

#define RDW_UPDATENOW		0x0100
#define RDW_ERASENOW		0x0200



/* LockWindowUpdate API */
BOOL API LockWindowUpdate(HWND hwndLock);

#endif /* WIN31 */

void API ScrollWindow(HWND, int, int, LPRECT, LPRECT);
BOOL API ScrollDC(HDC, int, int, LPRECT, LPRECT, HRGN, LPRECT);

#ifdef WIN31

int API ScrollWindowEx(
	HWND hwnd,
	int dx,
	int dy,
	LPRECT prcScroll,
	LPRECT prcClip,
	HRGN hrgnUpdate,
	LPRECT prcUpdate,
	WORD flags);

#define SW_SCROLLCHILDREN   0x0001  /* Scroll children within *lprcScroll. */
#define SW_INVALIDATE	    0x0002  /* Invalidate after scrolling */
#define SW_ERASE	    0x0004  /* If SW_INVALIDATE, don't send WM_ERASEBACKGROUND */



#endif /* WIN31 */

#ifndef NOSCROLL
int  API SetScrollPos(HWND, int, int, BOOL);
int  API GetScrollPos(HWND, int);
void API SetScrollRange(HWND, int, int, int, BOOL);
void API GetScrollRange(HWND, int, LPINT, LPINT);
void API ShowScrollBar(HWND, WORD, BOOL);
BOOL API EnableScrollBar(HWND, WORD, WORD);
#endif

BOOL   API SetProp(HWND, LPSTR, HANDLE);
HANDLE API GetProp(HWND, LPSTR);
HANDLE API RemoveProp(HWND, LPSTR);
int    API EnumProps(HWND, FARPROC);
void   API SetWindowText(HWND, LPSTR);
int    API GetWindowText(HWND, LPSTR, int);
int    API GetWindowTextLength(HWND);

void API GetClientRect(HWND, LPRECT);
void API GetWindowRect(HWND, LPRECT);
void API AdjustWindowRect(LPRECT, LONG, BOOL);
void API AdjustWindowRectEx(LPRECT, LONG, BOOL, DWORD);

#ifndef NOMB

/* MessageBox() Flags */
#define MB_OK		    0x0000
#define MB_OKCANCEL	    0x0001
#define MB_ABORTRETRYIGNORE 0x0002
#define MB_YESNOCANCEL	    0x0003
#define MB_YESNO	    0x0004
#define MB_RETRYCANCEL	    0x0005

#define MB_ICONHAND	    0x0010
#define MB_ICONQUESTION	    0x0020
#define MB_ICONEXCLAMATION  0x0030
#define MB_ICONASTERISK     0x0040

#define MB_ICONINFORMATION  MB_ICONASTERISK
#define MB_ICONSTOP	    MB_ICONHAND

#define MB_DEFBUTTON1	    0x0000
#define MB_DEFBUTTON2	    0x0100
#define MB_DEFBUTTON3	    0x0200

#define MB_APPLMODAL	    0x0000
#define MB_SYSTEMMODAL	    0x1000
#define MB_TASKMODAL	    0x2000

#define MB_NOFOCUS	    0x8000



int  API MessageBox(HWND, LPSTR, LPSTR, WORD);
void API MessageBeep(WORD);

#endif /* NOMB */

int	API ShowCursor(BOOL);
void	API SetCursorPos(int, int);

#ifdef WIN31
HCURSOR API GetCursor(void);
#endif /* WIN31 */

HCURSOR API SetCursor(HCURSOR);
void	API GetCursorPos(LPPOINT);
void	API ClipCursor(LPRECT);
#ifdef WIN31
void	API GetClipCursor(LPRECT);
#endif


void API CreateCaret(HWND, HBITMAP, int, int);
WORD API GetCaretBlinkTime(void);
void API SetCaretBlinkTime(WORD);
void API DestroyCaret(void);
void API HideCaret(HWND);
void API ShowCaret(HWND);
void API SetCaretPos(int, int);
void API GetCaretPos(LPPOINT);

void API ClientToScreen(HWND, LPPOINT);
void API ScreenToClient(HWND, LPPOINT);

#ifdef WIN31

void API MapWindowPoints(HWND hwndFrom, HWND hwndTo, LPPOINT lppt, WORD cpt);

#define MapWindowRect(hwndFrom, hwndTo, lprc) \
    MapWindowPoints(hwndFrom, hwndTo, (LPPOINT)&lprc, 2)

#endif	/* WIN31 */

HWND API WindowFromPoint(POINT);
HWND API ChildWindowFromPoint(HWND, POINT);

#ifndef NOCOLOR

/* Color Types */
#define CTLCOLOR_MSGBOX		0
#define CTLCOLOR_EDIT		1
#define CTLCOLOR_LISTBOX	2
#define CTLCOLOR_BTN		3
#define CTLCOLOR_DLG		4
#define CTLCOLOR_SCROLLBAR	5
#define CTLCOLOR_STATIC		6
#define CTLCOLOR_MAX		8     /* three bits max */

#define COLOR_SCROLLBAR		   0
#define COLOR_BACKGROUND	   1
#define COLOR_ACTIVECAPTION	   2
#define COLOR_INACTIVECAPTION	   3
#define COLOR_MENU		   4
#define COLOR_WINDOW		   5
#define COLOR_WINDOWFRAME	   6
#define COLOR_MENUTEXT		   7
#define COLOR_WINDOWTEXT	   8
#define COLOR_CAPTIONTEXT  	   9
#define COLOR_ACTIVEBORDER	  10
#define COLOR_INACTIVEBORDER	  11
#define COLOR_APPWORKSPACE	  12
#define COLOR_HIGHLIGHT		  13
#define COLOR_HIGHLIGHTTEXT	  14
#define COLOR_BTNFACE             15
#define COLOR_BTNSHADOW           16
#define COLOR_GRAYTEXT            17
#define COLOR_BTNTEXT		  18
#ifdef WIN31
#define COLOR_INACTIVECAPTIONTEXT 19
#define COLOR_BTNHIGHLIGHT        20
#endif	/* WIN31 */

DWORD API GetSysColor(int);
void  API SetSysColors(int, LPINT, LONG FAR *);

#endif /* NOCOLOR */

BOOL API FillRgn(HDC, HRGN, HBRUSH);
BOOL API FrameRgn(HDC, HRGN, HBRUSH, int, int);
BOOL API InvertRgn(HDC, HRGN);
BOOL API PaintRgn(HDC, HRGN);
BOOL API PtInRegion(HRGN, int, int);

void API DrawFocusRect(HDC, LPRECT);
int  API FillRect(HDC, LPRECT, HBRUSH);
int  API FrameRect(HDC, LPRECT, HBRUSH);
void API InvertRect(HDC, LPRECT);
void API SetRect(LPRECT, int, int, int, int);
void API SetRectEmpty(LPRECT);
int  API CopyRect(LPRECT, LPRECT);
void API InflateRect(LPRECT, int, int);
int  API IntersectRect(LPRECT, LPRECT, LPRECT);
int  API UnionRect(LPRECT, LPRECT, LPRECT);
BOOL API SubtractRect(LPRECT, LPRECT, LPRECT);
void API OffsetRect(LPRECT, int, int);
BOOL API IsRectEmpty(LPRECT);
BOOL API EqualRect(LPRECT, LPRECT);
BOOL API PtInRect(LPRECT, POINT);
BOOL API RectVisible(HDC, LPRECT);
BOOL API RectInRegion(HRGN, LPRECT);

DWORD API GetCurrentTime(void);
DWORD API GetTickCount(void);

#ifndef NOWINOFFSETS

WORD API GetWindowWord(HWND, int);
WORD API SetWindowWord(HWND, int, WORD);
LONG API GetWindowLong(HWND, int);
LONG API SetWindowLong(HWND, int, LONG);
WORD API GetClassWord(HWND, int);
WORD API SetClassWord(HWND, int, WORD);
LONG API GetClassLong(HWND, int);
LONG API SetClassLong(HWND, int, LONG);
HWND API GetDesktopHwnd(void);
HWND API GetDesktopWindow(void);

#endif /* NOWINOFFSETS */

HWND   API GetParent(HWND);
HWND   API SetParent(HWND, HWND);
BOOL   API EnumChildWindows(HWND, FARPROC, LONG);
HWND   API FindWindow(LPSTR, LPSTR);
BOOL   API EnumWindows(FARPROC, LONG);
BOOL   API EnumTaskWindows(HANDLE, FARPROC, LONG);
int    API GetClassName(HWND, LPSTR, int);
HWND   API GetTopWindow(HWND);
HWND   API GetNextWindow(HWND, WORD);
HANDLE API GetWindowTask(HWND);
HWND   API GetLastActivePopup(HWND);

/* GetWindow() Constants */
#define GW_HWNDFIRST	    0
#define GW_HWNDLAST	    1
#define GW_HWNDNEXT	    2
#define GW_HWNDPREV	    3
#define GW_OWNER	    4
#define GW_CHILD	    5


HWND API GetWindow(HWND, WORD);

#ifndef NOWH

FARPROC API SetWindowsHook(int, FARPROC);
BOOL	API UnhookWindowsHook(int, FARPROC);
DWORD	API DefHookProc(int, WORD, DWORD, FARPROC FAR *);

#ifdef WIN31

typedef DWORD HHOOK;
typedef DWORD (API *HOOKPROC)(int code, WORD wParam, LONG lParam);

HHOOK API SetWindowsHookEx(int idHook, HOOKPROC lpfn, HANDLE hModule, HANDLE hTask);
BOOL  API UnhookWindowsHookEx(HHOOK hHook);
DWORD API CallNextHookEx(HHOOK hHook, int code, WORD wParam, LONG lParam);

#endif	/* WIN31 */

/* SetWindowsHook() codes */
#define WH_MSGFILTER	    (-1)
#define WH_JOURNALRECORD    0
#define WH_JOURNALPLAYBACK  1
#define WH_KEYBOARD	    2
#define WH_GETMESSAGE	    3
#define WH_CALLWNDPROC	    4

#ifdef WIN31

#define WH_CBT		    5
#define WH_SYSMSGFILTER	    6
#define WH_MOUSE	    7
#define WH_HARDWARE	    8
#define WH_DEBUG	    9


#endif	/* WIN31 */

/* Hook Codes */

#define HC_GETLPLPFN	    (-3)
#define HC_LPLPFNNEXT	    (-2)
#define HC_LPFNNEXT	    (-1)
#define HC_ACTION	    0
#define HC_GETNEXT	    1
#define HC_SKIP 	    2
#define HC_NOREM	    3
#define HC_NOREMOVE	    3
#define HC_SYSMODALON       4
#define HC_SYSMODALOFF	    5

#ifdef WIN31

/* CBT Hook Codes */
#define HCBT_MOVESIZE	    0
#define HCBT_MINMAX	    1
#define HCBT_QS 	    2
#define HCBT_CREATEWND	    3
#define HCBT_DESTROYWND	    4
#define HCBT_ACTIVATE	    5
#define HCBT_CLICKSKIPPED   6
#define HCBT_KEYSKIPPED     7
#define HCBT_SYSCOMMAND	    8
#define HCBT_SETFOCUS	    9

/* HCBT_CREATEWND parameters pointed to by lParam */
typedef struct tagCBT_CREATEWND
{
    LPCREATESTRUCT lpcs;
    HWND	   hwndInsertAfter;
} CBT_CREATEWND;
typedef CBT_CREATEWND FAR* LPCBT_CREATEWND;

#endif	/* WIN31 */

/* WH_MSGFILTER Filter Proc Codes */
#define MSGF_DIALOGBOX		 0
#define MSGF_MENU		 2
#define MSGF_MOVE		 3
#define MSGF_SIZE		 4
#define MSGF_SCROLLBAR		 5
#define MSGF_NEXTWINDOW 	 6


/* Window Manager Hook Codes */
#define WC_INIT		    1
#define WC_SWP		    2
#define WC_DEFWINDOWPROC    3
#define WC_MINMAX	    4
#define WC_MOVE		    5
#define WC_SIZE		    6
#define WC_DRAWCAPTION	    7

#ifdef WIN31
typedef struct tagMOUSEHOOKSTRUCT
  {
    POINT   pt;
    HWND    hwnd;
    WORD    wHitTestCode;
    DWORD   dwExtraInfo;
  } MOUSEHOOKSTRUCT;
typedef MOUSEHOOKSTRUCT  FAR *LPMOUSEHOOKSTRUCT;

typedef struct tagCBTACTIVATESTRUCT
  {
    BOOL    fMouse;
    HWND    hWndActive;
  } CBTACTIVATESTRUCT;

typedef struct tagHARDWAREHOOKSTRUCT
  {
    HWND    hWnd;
    WORD    wMessage;
    WORD    wParam;
    DWORD   lParam;
  } HARDWAREHOOKSTRUCT;

#endif /* WIN31 */

/* Message Structure used in Journaling */
typedef struct tagEVENTMSG
  {
    WORD    message;
    WORD    paramL;
    WORD    paramH;
    DWORD   time;
  } EVENTMSG;
typedef EVENTMSG	    *PEVENTMSGMSG;
typedef EVENTMSG NEAR	    *NPEVENTMSGMSG;
typedef EVENTMSG FAR	    *LPEVENTMSGMSG;

#endif	/* NOWH */

#ifndef NOMENUS

#define MF_INSERT	    0x0000
#define MF_CHANGE	    0x0080
#define MF_APPEND	    0x0100
#define MF_DELETE	    0x0200
#define MF_REMOVE	    0x1000

/* Menu flags for Add/Check/EnableMenuItem() */
#define MF_BYCOMMAND	    0x0000
#define MF_BYPOSITION	    0x0400


#define MF_SEPARATOR	    0x0800

#define MF_ENABLED	    0x0000
#define MF_GRAYED	    0x0001
#define MF_DISABLED	    0x0002

#define MF_UNCHECKED	    0x0000
#define MF_CHECKED	    0x0008
#define MF_USECHECKBITMAPS  0x0200

#define MF_STRING	    0x0000
#define MF_BITMAP	    0x0004
#define MF_OWNERDRAW	    0x0100

#define MF_POPUP	    0x0010
#define MF_MENUBARBREAK     0x0020
#define MF_MENUBREAK	    0x0040

#define MF_UNHILITE	    0x0000
#define MF_HILITE	    0x0080

#define MF_SYSMENU	    0x2000
#define MF_HELP 	    0x4000
#define MF_MOUSESELECT	    0x8000


/* Menu item resource format */
typedef struct 
  {
    WORD versionNumber;
    WORD offset;
  } MENUITEMTEMPLATEHEADER;

typedef struct
  {
    WORD  mtOption;
    WORD  mtID;
    LPSTR mtString;
  } MENUITEMTEMPLATE;

#define MF_END             0x0080

#endif /* NOMENUS */

#ifndef NOSYSCOMMANDS

/* System Menu Command Values */
#define SC_SIZE		0xF000
#define SC_MOVE		0xF010
#define SC_MINIMIZE	0xF020
#define SC_MAXIMIZE	0xF030
#define SC_NEXTWINDOW	0xF040
#define SC_PREVWINDOW	0xF050
#define SC_CLOSE	0xF060
#define SC_VSCROLL	0xF070
#define SC_HSCROLL	0xF080
#define SC_MOUSEMENU	0xF090
#define SC_KEYMENU	0xF100
#define SC_ARRANGE	0xF110
#define SC_RESTORE	0xF120
#define SC_TASKLIST	0xF130
#define SC_SCREENSAVE   0xF140
#define SC_HOTKEY       0xF150

#define SC_ICON		SC_MINIMIZE
#define SC_ZOOM 	SC_MAXIMIZE

#endif /* NOSYSCOMMANDS */

/* Resource Loading Routines */
HBITMAP API LoadBitmap(HANDLE, LPSTR);
HCURSOR API LoadCursor(HANDLE, LPSTR);
HCURSOR API CreateCursor(HANDLE, int, int, int, int, LPSTR, LPSTR);
BOOL	API DestroyCursor(HCURSOR);

/* Standard Cursor IDs */
#define IDC_ARROW	    MAKEINTRESOURCE(32512)
#define IDC_IBEAM	    MAKEINTRESOURCE(32513)
#define IDC_WAIT	    MAKEINTRESOURCE(32514)
#define IDC_CROSS	    MAKEINTRESOURCE(32515)
#define IDC_UPARROW	    MAKEINTRESOURCE(32516)
#define IDC_SIZE	    MAKEINTRESOURCE(32640)
#define IDC_ICON	    MAKEINTRESOURCE(32641)
#define IDC_SIZENWSE	    MAKEINTRESOURCE(32642)
#define IDC_SIZENESW	    MAKEINTRESOURCE(32643)
#define IDC_SIZEWE	    MAKEINTRESOURCE(32644)
#define IDC_SIZENS	    MAKEINTRESOURCE(32645)

HICON API LoadIcon(HANDLE, LPSTR);
HICON API CreateIcon(HANDLE, int, int, BYTE, BYTE, LPSTR, LPSTR);
BOOL  API DestroyIcon(HICON);


#define ORD_LANGDRIVER    1	/* The ordinal number for the entry point of
				** language drivers.
				*/

#ifndef NOICONS

/* Standard Icon IDs */
#define IDI_APPLICATION     MAKEINTRESOURCE(32512)
#define IDI_HAND	    MAKEINTRESOURCE(32513)
#define IDI_QUESTION	    MAKEINTRESOURCE(32514)
#define IDI_EXCLAMATION     MAKEINTRESOURCE(32515)
#define IDI_ASTERISK	    MAKEINTRESOURCE(32516)

#endif /* NOICONS */

int  API LoadString(HANDLE, WORD, LPSTR, int);

int  API AddFontResource(LPSTR);
BOOL API RemoveFontResource(LPSTR);



/* Dialog Box Command IDs */
#define IDOK		    1
#define IDCANCEL	    2
#define IDABORT 	    3
#define IDRETRY 	    4
#define IDIGNORE	    5
#define IDYES		    6
#define IDNO		    7

#ifndef NOCTLMGR

/* Control Manager Structures and Definitions */

#ifndef NOWINSTYLES

/* Edit Control Styles */
#define ES_LEFT             0x0000L
#define ES_CENTER           0x0001L
#define ES_RIGHT            0x0002L
#define ES_MULTILINE        0x0004L
#define ES_UPPERCASE        0x0008L
#define ES_LOWERCASE        0x0010L
#define ES_PASSWORD         0x0020L
#define ES_AUTOVSCROLL      0x0040L
#define ES_AUTOHSCROLL      0x0080L
#define ES_NOHIDESEL        0x0100L
#define ES_OEMCONVERT       0x0400L

#ifdef WIN31
#define ES_READONLY         0x0800L
#endif	/* WIN31 */


#endif /* NOWINSTYLES */

/* Edit Control Notification Codes */
#define EN_SETFOCUS	    0x0100
#define EN_KILLFOCUS	    0x0200
#define EN_CHANGE	    0x0300
#define EN_UPDATE	    0x0400
#define EN_ERRSPACE	    0x0500
#define EN_MAXTEXT	    0x0501
#define EN_HSCROLL	    0x0601
#define EN_VSCROLL	    0x0602

#ifndef NOWINMESSAGES

/* Edit Control Messages */
#define EM_GETSEL	   (WM_USER+0)
#define EM_SETSEL	   (WM_USER+1)
#define EM_GETRECT	   (WM_USER+2)
#define EM_SETRECT	   (WM_USER+3)
#define EM_SETRECTNP	   (WM_USER+4)
#define EM_SCROLL	   (WM_USER+5)
#define EM_LINESCROLL	   (WM_USER+6)
#define EM_GETMODIFY	   (WM_USER+8)
#define EM_SETMODIFY	   (WM_USER+9)
#define EM_GETLINECOUNT    (WM_USER+10)
#define EM_LINEINDEX	   (WM_USER+11)
#define EM_SETHANDLE	   (WM_USER+12)
#define EM_GETHANDLE	   (WM_USER+13)
#define EM_GETTHUMB	   (WM_USER+14)
#define EM_LINELENGTH	   (WM_USER+17)
#define EM_REPLACESEL	   (WM_USER+18)
#define EM_SETFONT	   (WM_USER+19)
#define EM_GETLINE	   (WM_USER+20)
#define EM_LIMITTEXT	   (WM_USER+21)
#define EM_CANUNDO	   (WM_USER+22)
#define EM_UNDO 	   (WM_USER+23)
#define EM_FMTLINES	   (WM_USER+24)
#define EM_LINEFROMCHAR    (WM_USER+25)
#define EM_SETWORDBREAK    (WM_USER+26)
#define EM_SETTABSTOPS	   (WM_USER+27)
#define EM_SETPASSWORDCHAR (WM_USER+28)
#define EM_EMPTYUNDOBUFFER (WM_USER+29)

#ifdef WIN31
#define EM_GETFIRSTVISIBLE (WM_USER+30)
#define EM_SETREADONLY     (WM_USER+31)
#endif /* WIN31 */
#define EM_MSGMAX          (WM_USER+32)

#endif /* NOWINMESSAGES */

/* Button Control Styles */
#define BS_PUSHBUTTON	   0x00L
#define BS_DEFPUSHBUTTON   0x01L
#define BS_CHECKBOX	   0x02L
#define BS_AUTOCHECKBOX    0x03L
#define BS_RADIOBUTTON	   0x04L
#define BS_3STATE	   0x05L
#define BS_AUTO3STATE	   0x06L
#define BS_GROUPBOX	   0x07L
#define BS_USERBUTTON	   0x08L
#define BS_AUTORADIOBUTTON 0x09L
#define BS_OWNERDRAW	   0x0BL
#define BS_LEFTTEXT	   0x20L


/* User Button Notification Codes */
#define BN_CLICKED	   0
#define BN_PAINT	   1
#define BN_HILITE	   2
#define BN_UNHILITE	   3
#define BN_DISABLE	   4
#define BN_DOUBLECLICKED   5

/* Button Control Messages */
#define BM_GETCHECK	   (WM_USER+0)
#define BM_SETCHECK	   (WM_USER+1)
#define BM_GETSTATE	   (WM_USER+2)
#define BM_SETSTATE	   (WM_USER+3)
#define BM_SETSTYLE	   (WM_USER+4)

/* Static Control Constants */
#define SS_LEFT 	   0x00L
#define SS_CENTER	   0x01L
#define SS_RIGHT	   0x02L
#define SS_ICON 	   0x03L
#define SS_BLACKRECT	   0x04L
#define SS_GRAYRECT	   0x05L
#define SS_WHITERECT	   0x06L
#define SS_BLACKFRAME	   0x07L
#define SS_GRAYFRAME	   0x08L
#define SS_WHITEFRAME	   0x09L
#define SS_USERITEM	   0x0AL
#define SS_SIMPLE	   0x0BL
#define SS_LEFTNOWORDWRAP  0x0CL
#define SS_NOPREFIX	   0x80L    /* Don't do "&" character translation */

#ifdef WIN31
#ifndef NOWINMESSAGES
/* Static Control Mesages */
#define STM_SETICON        (WM_USER+0)
#define STM_GETICON        (WM_USER+1)
#define STM_MSGMAX         (WM_USER+2)
#endif /* NOWINMESSAGES */
#endif /* WIN31 */

/* Dialog Manager Routines */

#ifndef NOMSG
BOOL API IsDialogMessage(HWND, LPMSG);
#endif

void API MapDialogRect(HWND, LPRECT);

int  API DlgDirList(HWND, LPSTR, int, int, WORD);
BOOL API DlgDirSelect(HWND, LPSTR, int);
int  API DlgDirListComboBox(HWND, LPSTR, int, int, WORD);
BOOL API DlgDirSelectComboBox(HWND, LPSTR, int);

/* DlgDirList, DlgDirListComboBox flags values */

#define DDL_READWRITE	    0x0001
#define DDL_READONLY	    0x0002
#define DDL_HIDDEN	    0x0004
#define DDL_SYSTEM	    0x0008
#define DDL_DIRECTORY	    0x0010
#define DDL_ARCHIVE	    0x0020

#define DDL_POSTMSGS	    0x2000
#define DDL_DRIVES	    0x4000
#define DDL_EXCLUSIVE	    0x8000


/* Dialog Styles */
#define DS_ABSALIGN	    0x01L
#define DS_SYSMODAL	    0x02L
#define DS_LOCALEDIT	    0x20L   /* Edit items get Local storage. */
#define DS_SETFONT	    0x40L   /* User specified font for Dlg controls */
#define DS_MODALFRAME	    0x80L   /* Can be combined with WS_CAPTION  */
#define DS_NOIDLEMSG	    0x100L  /* WM_ENTERIDLE message will not be sent */

#define DM_GETDEFID	    (WM_USER+0)
#define DM_SETDEFID	    (WM_USER+1)
#define DC_HASDEFID	    0x534B

/* Dialog Codes */
#define DLGC_WANTARROWS     0x0001	/* Control wants arrow keys	    */
#define DLGC_WANTTAB	    0x0002	/* Control wants tab keys	    */
#define DLGC_WANTALLKEYS    0x0004	/* Control wants all keys	    */
#define DLGC_WANTMESSAGE    0x0004	/* Pass message to control	    */
#define DLGC_HASSETSEL	    0x0008	/* Understands EM_SETSEL message    */
#define DLGC_DEFPUSHBUTTON  0x0010	/* Default pushbutton		    */
#define DLGC_UNDEFPUSHBUTTON 0x0020	/* Non-default pushbutton	    */
#define DLGC_RADIOBUTTON    0x0040	/* Radio button 		    */
#define DLGC_WANTCHARS	    0x0080	/* Want WM_CHAR messages	    */
#define DLGC_STATIC	    0x0100	/* Static item: don't include	    */
#define DLGC_BUTTON	    0x2000	/* Button item: can be checked	    */

#define LB_CTLCODE	    0L

/* Listbox Return Values */
#define LB_OKAY 	    0
#define LB_ERR		    (-1)
#define LB_ERRSPACE	    (-2)

/*
**  The idStaticPath parameter to DlgDirList can have the following values
**  ORed if the list box should show other details of the files along with
**  the name of the files;
*/
				  /* all other details also will be returned */


/* Listbox Notification Codes */
#define LBN_ERRSPACE	    (-2)
#define LBN_SELCHANGE	    1
#define LBN_DBLCLK	    2
#define LBN_SELCANCEL       3
#define LBN_SETFOCUS        4
#define LBN_KILLFOCUS       5



#ifndef NOWINMESSAGES

/* Listbox messages */
#define LB_ADDSTRING	       (WM_USER+1)
#define LB_INSERTSTRING        (WM_USER+2)
#define LB_DELETESTRING        (WM_USER+3)
#define LB_RESETCONTENT        (WM_USER+5)
#define LB_SETSEL	       (WM_USER+6)
#define LB_SETCURSEL	       (WM_USER+7)
#define LB_GETSEL	       (WM_USER+8)
#define LB_GETCURSEL	       (WM_USER+9)
#define LB_GETTEXT	       (WM_USER+10)
#define LB_GETTEXTLEN	       (WM_USER+11)
#define LB_GETCOUNT	       (WM_USER+12)
#define LB_SELECTSTRING        (WM_USER+13)
#define LB_DIR		       (WM_USER+14)
#define LB_GETTOPINDEX	       (WM_USER+15)
#define LB_FINDSTRING	       (WM_USER+16)
#define LB_GETSELCOUNT	       (WM_USER+17)
#define LB_GETSELITEMS	       (WM_USER+18)
#define LB_SETTABSTOPS         (WM_USER+19)
#define LB_GETHORIZONTALEXTENT (WM_USER+20)
#define LB_SETHORIZONTALEXTENT (WM_USER+21)
#define LB_SETCOLUMNWIDTH      (WM_USER+22)
#define LB_SETTOPINDEX	       (WM_USER+24)
#define LB_GETITEMRECT	       (WM_USER+25)
#define LB_GETITEMDATA         (WM_USER+26)
#define LB_SETITEMDATA         (WM_USER+27)
#define LB_SELITEMRANGE        (WM_USER+28)
#define LB_SETCARETINDEX       (WM_USER+31)
#define LB_GETCARETINDEX       (WM_USER+32)

#ifdef WIN31
#define LB_SETITEMHEIGHT       (WM_USER+33)
#define LB_GETITEMHEIGHT       (WM_USER+34)
#endif /* WIN31 */
#define LB_MSGMAX	       (WM_USER+35)

#endif /* NOWINMESSAGES */

#ifndef NOWINSTYLES

/* Listbox Styles */
#define LBS_NOTIFY	      0x0001L
#define LBS_SORT	      0x0002L
#define LBS_NOREDRAW	      0x0004L
#define LBS_MULTIPLESEL       0x0008L
#define LBS_OWNERDRAWFIXED    0x0010L
#define LBS_OWNERDRAWVARIABLE 0x0020L
#define LBS_HASSTRINGS        0x0040L
#define LBS_USETABSTOPS       0x0080L
#define LBS_NOINTEGRALHEIGHT  0x0100L
#define LBS_MULTICOLUMN       0x0200L
#define LBS_WANTKEYBOARDINPUT 0x0400L
#define LBS_EXTENDEDSEL	      0x0800L
#ifdef WIN31
#define LBS_DISABLENOSCROLL   0x1000L
#endif /* WIN31 */
#define LBS_STANDARD	      (LBS_NOTIFY | LBS_SORT | WS_VSCROLL | WS_BORDER)

#endif /* NOWINSTYLES */


/* Combo Box return Values */
#define CB_OKAY 	    0
#define CB_ERR		    (-1)
#define CB_ERRSPACE	    (-2)


/* Combo Box Notification Codes */
#define CBN_ERRSPACE	    (-1)
#define CBN_SELCHANGE	    1
#define CBN_DBLCLK	    2
#define CBN_SETFOCUS	    3
#define CBN_KILLFOCUS	    4
#define CBN_EDITCHANGE      5
#define CBN_EDITUPDATE      6
#define CBN_DROPDOWN        7
#ifdef WIN31
#define CBN_CLOSEUP         8
#endif /* WIN31 */

/* Combo Box styles */
#ifndef NOWINSTYLES
#define CBS_SIMPLE	      0x0001L
#define CBS_DROPDOWN	      0x0002L
#define CBS_DROPDOWNLIST      0x0003L
#define CBS_OWNERDRAWFIXED    0x0010L
#define CBS_OWNERDRAWVARIABLE 0x0020L
#define CBS_AUTOHSCROLL       0x0040L
#define CBS_OEMCONVERT        0x0080L
#define CBS_SORT              0x0100L
#define CBS_HASSTRINGS        0x0200L
#define CBS_NOINTEGRALHEIGHT  0x0400L
#ifdef WIN31
#define CBS_DISABLENOSCROLL   0x0800L
#endif	/* WIN31 */
#endif  /* NOWINSTYLES */


/* Combo Box messages */
#ifndef NOWINMESSAGES
#define CB_GETEDITSEL	         (WM_USER+0)
#define CB_LIMITTEXT	         (WM_USER+1)
#define CB_SETEDITSEL	         (WM_USER+2)
#define CB_ADDSTRING	         (WM_USER+3)
#define CB_DELETESTRING	         (WM_USER+4)
#define CB_DIR                   (WM_USER+5)
#define CB_GETCOUNT	         (WM_USER+6)
#define CB_GETCURSEL	         (WM_USER+7)
#define CB_GETLBTEXT	         (WM_USER+8)
#define CB_GETLBTEXTLEN	         (WM_USER+9)
#define CB_INSERTSTRING          (WM_USER+10)
#define CB_RESETCONTENT	         (WM_USER+11)
#define CB_FINDSTRING	         (WM_USER+12)
#define CB_SELECTSTRING	         (WM_USER+13)
#define CB_SETCURSEL	         (WM_USER+14)
#define CB_SHOWDROPDOWN          (WM_USER+15)
#define CB_GETITEMDATA           (WM_USER+16)
#define CB_SETITEMDATA           (WM_USER+17)
#ifdef WIN31
#define CB_GETDROPPEDCONTROLRECT (WM_USER+18)
#define CB_SETITEMHEIGHT         (WM_USER+19)
#define CB_GETITEMHEIGHT         (WM_USER+20)
#define CB_SETEXTENDEDUI         (WM_USER+21)
#define CB_GETEXTENDEDUI         (WM_USER+22)
#define CB_GETDROPPEDSTATE       (WM_USER+23)
#endif	/* WIN31 */
#define CB_MSGMAX                (WM_USER+24)
#endif  /* NOWINMESSAGES */



#ifndef NOWINSTYLES

/* Scroll Bar Styles */
#define SBS_HORZ		    0x0000L
#define SBS_VERT		    0x0001L
#define SBS_TOPALIGN		    0x0002L
#define SBS_LEFTALIGN		    0x0002L
#define SBS_BOTTOMALIGN		    0x0004L
#define SBS_RIGHTALIGN		    0x0004L
#define SBS_SIZEBOXTOPLEFTALIGN	    0x0002L
#define SBS_SIZEBOXBOTTOMRIGHTALIGN 0x0004L
#define SBS_SIZEBOX		    0x0008L

#endif /* NOWINSTYLES */

#endif /* NOCTLMGR */

#ifndef NOSOUND

int   API OpenSound(void);
void  API CloseSound(void);
int   API SetVoiceQueueSize(int, int);
int   API SetVoiceNote(int, int, int, int);
int   API SetVoiceAccent(int, int, int, int, int);
int   API SetVoiceEnvelope(int, int, int);
int   API SetSoundNoise(int, int);
int   API SetVoiceSound(int, LONG, int);
int   API StartSound(void);
int   API StopSound(void);
int   API WaitSoundState(int);
int   API SyncAllVoices(void);
int   API CountVoiceNotes(int);
LPINT API GetThresholdEvent(void);
int   API GetThresholdStatus(void);
int   API SetVoiceThreshold(int, int);

/* WaitSoundState() Constants */
#define S_QUEUEEMPTY	    0
#define S_THRESHOLD	    1
#define S_ALLTHRESHOLD	    2

/* Accent Modes */
#define S_NORMAL      0
#define S_LEGATO      1
#define S_STACCATO    2

/* SetSoundNoise() Sources */
#define S_PERIOD512   0     /* Freq = N/512 high pitch, less coarse hiss  */
#define S_PERIOD1024  1     /* Freq = N/1024				  */
#define S_PERIOD2048  2     /* Freq = N/2048 low pitch, more coarse hiss  */
#define S_PERIODVOICE 3     /* Source is frequency from voice channel (3) */
#define S_WHITE512    4     /* Freq = N/512 high pitch, less coarse hiss  */
#define S_WHITE1024   5     /* Freq = N/1024				  */
#define S_WHITE2048   6     /* Freq = N/2048 low pitch, more coarse hiss  */
#define S_WHITEVOICE  7     /* Source is frequency from voice channel (3) */

#define S_SERDVNA     (-1)  /* Device not available */
#define S_SEROFM      (-2)  /* Out of memory	    */
#define S_SERMACT     (-3)  /* Music active	    */
#define S_SERQFUL     (-4)  /* Queue full	    */
#define S_SERBDNT     (-5)  /* Invalid note	    */
#define S_SERDLN      (-6)  /* Invalid note length  */
#define S_SERDCC      (-7)  /* Invalid note count   */
#define S_SERDTP      (-8)  /* Invalid tempo	    */
#define S_SERDVL      (-9)  /* Invalid volume	    */
#define S_SERDMD      (-10) /* Invalid mode	    */
#define S_SERDSH      (-11) /* Invalid shape	    */
#define S_SERDPT      (-12) /* Invalid pitch	    */
#define S_SERDFQ      (-13) /* Invalid frequency    */
#define S_SERDDR      (-14) /* Invalid duration     */
#define S_SERDSR      (-15) /* Invalid source	    */
#define S_SERDST      (-16) /* Invalid state	    */

#endif /* NOSOUND */

#ifdef USECOMM

#define NOPARITY	    0
#define ODDPARITY	    1
#define EVENPARITY	    2
#define MARKPARITY	    3
#define SPACEPARITY	    4

#define ONESTOPBIT	    0
#define ONE5STOPBITS	    1
#define TWOSTOPBITS	    2

#define IGNORE		    0	    /* Ignore signal	*/
#define INFINITE	    0xFFFF  /* Infinite timeout */

/* Error Flags */
#define CE_RXOVER	    0x0001  /* Receive Queue overflow	    */
#define CE_OVERRUN	    0x0002  /* Receive Overrun Error	    */
#define CE_RXPARITY	    0x0004  /* Receive Parity Error	    */
#define CE_FRAME	    0x0008  /* Receive Framing error	    */
#define CE_BREAK	    0x0010  /* Break Detected		    */
#define CE_CTSTO	    0x0020  /* CTS Timeout		    */
#define CE_DSRTO	    0x0040  /* DSR Timeout		    */
#define CE_RLSDTO	    0x0080  /* RLSD Timeout		    */
#define CE_TXFULL	    0x0100  /* TX Queue is full 	    */
#define CE_PTO		    0x0200  /* LPTx Timeout		    */
#define CE_IOE		    0x0400  /* LPTx I/O Error		    */
#define CE_DNS		    0x0800  /* LPTx Device not selected     */
#define CE_OOP		    0x1000  /* LPTx Out-Of-Paper	    */
#define CE_MODE 	    0x8000  /* Requested mode unsupported   */

#define IE_BADID	    (-1)    /* Invalid or unsupported id    */
#define IE_OPEN 	    (-2)    /* Device Already Open	    */
#define IE_NOPEN	    (-3)    /* Device Not Open		    */
#define IE_MEMORY	    (-4)    /* Unable to allocate queues    */
#define IE_DEFAULT	    (-5)    /* Error in default parameters  */
#define IE_HARDWARE	    (-10)   /* Hardware Not Present	    */
#define IE_BYTESIZE	    (-11)   /* Illegal Byte Size	    */
#define IE_BAUDRATE	    (-12)   /* Unsupported BaudRate	    */

/* Events */
#define EV_RXCHAR	    0x0001  /* Any Character received	    */
#define EV_RXFLAG	    0x0002  /* Received certain character   */
#define EV_TXEMPTY	    0x0004  /* Transmitt Queue Empty	    */
#define EV_CTS		    0x0008  /* CTS changed state	    */
#define EV_DSR		    0x0010  /* DSR changed state	    */
#define EV_RLSD 	    0x0020  /* RLSD changed state	    */
#define EV_BREAK	    0x0040  /* BREAK received		    */
#define EV_ERR		    0x0080  /* Line status error occurred   */
#define EV_RING 	    0x0100  /* Ring signal detected	    */
#define EV_PERR 	    0x0200  /* Printer error occured	    */
#define EV_CTSS             0x0400  /* CTS state                    */
#define EV_DSRS             0x0800  /* DSR state                    */
#define EV_RLSDS            0x1000  /* RLSD state                   */
#define EV_RingTe           0x2000  /* Ring trailing edge indicator */
#define EV_RINGTE	    EV_RingTe


/* Escape Functions */
#define SETXOFF 	    1	    /* Simulate XOFF received	    */
#define SETXON		    2	    /* Simulate XON received	    */
#define SETRTS		    3	    /* Set RTS high		    */
#define CLRRTS		    4	    /* Set RTS low		    */
#define SETDTR		    5	    /* Set DTR high		    */
#define CLRDTR		    6	    /* Set DTR low		    */
#define RESETDEV	    7	    /* Reset device if possible     */

#define LPTx		    0x80    /* Set if ID is for LPT device  */

#ifdef WIN31

/* new escape functions
#define GETMAXLPT	    8	    /* Max supported LPT id	    */
#define GETMAXCOM	    9	    /* Max supported COM id	    */
#define GETBASEIRQ	   10	    /* Get port base & irq for a port */

/* Comm Baud Rate indices */
#define CBR_110	     0xFF10
#define CBR_300      0xFF11
#define CBR_600      0xFF12
#define CBR_1200     0xFF13
#define CBR_2400     0xFF14
#define CBR_4800     0xFF15
#define CBR_9600     0xFF16
#define CBR_14400    0xFF17
#define CBR_19200    0xFF18
/* #define CBR_RESERVED 0xFF19
   #define CBR_RESERVED 0xFF1A */
#define CBR_38400    0xFF1B
/* #define CBR_RESERVED 0xFF1C
   #define CBR_RESERVED 0xFF1D
   #define CBR_RESERVED 0xFF1E */
#define CBR_56000    0xFF1F
/* #define CBR_RESERVED 0xFF20
   #define CBR_RESERVED 0xFF21
   #define CBR_RESERVED 0xFF22 */
#define CBR_128000   0xFF23
/* #define CBR_RESERVED 0xFF24
   #define CBR_RESERVED 0xFF25
   #define CBR_RESERVED 0xFF26 */
#define CBR_256000   0xFF27

/* notifications passed in low word of lParam on WM_COMMNOTIFY messages */
#define CN_RECEIVE  0x01      /* bytes are available in the input queue */
#define CN_TRANSMIT 0x02      /* fewer than wOutTrigger bytes still	*/
			      /* remain in the output queue waiting	*/
			      /* to be transmitted.			*/
#endif /* WIN31 */


typedef struct tagDCB
  {
    BYTE Id;		  /* Internal Device ID		     */
    WORD BaudRate;	  /* Baudrate at which runing	     */
    BYTE ByteSize;	  /* Number of bits/byte, 4-8	     */
    BYTE Parity;	  /* 0-4=None,Odd,Even,Mark,Space    */
    BYTE StopBits;	  /* 0,1,2 = 1, 1.5, 2		     */
    WORD RlsTimeout;	  /* Timeout for RLSD to be set	     */
    WORD CtsTimeout;	  /* Timeout for CTS to be set	     */
    WORD DsrTimeout;	  /* Timeout for DSR to be set	     */

    BYTE fBinary: 1;	  /* Binary Mode (skip EOF check     */
    BYTE fRtsDisable:1;   /* Don't assert RTS at init time   */
    BYTE fParity: 1;	  /* Enable parity checking	     */
    BYTE fOutxCtsFlow:1;  /* CTS handshaking on output	     */
    BYTE fOutxDsrFlow:1;  /* DSR handshaking on output	     */
    BYTE fDummy: 2;	  /* Reserved			     */
    BYTE fDtrDisable:1;   /* Don't assert DTR at init time   */

    BYTE fOutX: 1;	  /* Enable output X-ON/X-OFF	     */
    BYTE fInX: 1;	  /* Enable input X-ON/X-OFF	     */
    BYTE fPeChar: 1;	  /* Enable Parity Err Replacement   */
    BYTE fNull: 1;	  /* Enable Null stripping	     */
    BYTE fChEvt: 1;	  /* Enable Rx character event.      */
    BYTE fDtrflow: 1;	  /* DTR handshake on input	     */
    BYTE fRtsflow: 1;	  /* RTS handshake on input	     */
    BYTE fDummy2: 1;

    char XonChar;	  /* Tx and Rx X-ON character	     */
    char XoffChar;	  /* Tx and Rx X-OFF character	     */
    WORD XonLim;	  /* Transmit X-ON threshold	     */
    WORD XoffLim;	  /* Transmit X-OFF threshold	     */
    char PeChar;	  /* Parity error replacement char   */
    char EofChar;	  /* End of Input character	     */
    char EvtChar;	  /* Recieved Event character	     */
    WORD TxDelay;	  /* Amount of time between chars    */
  } DCB;
typedef DCB FAR * LPDCB;

typedef struct tagCOMSTAT
  {
    BYTE fCtsHold: 1;	/* Transmit is on CTS hold	   */
    BYTE fDsrHold: 1;	/* Transmit is on DSR hold	   */
    BYTE fRlsdHold: 1;	/* Transmit is on RLSD hold	   */
    BYTE fXoffHold: 1;	/* Received handshake		   */
    BYTE fXoffSent: 1;	/* Issued handshake		   */
    BYTE fEof: 1;	/* End of file character found	   */
    BYTE fTxim: 1;	/* Character being transmitted	   */
    WORD cbInQue;	/* count of characters in Rx Queue */
    WORD cbOutQue;	/* count of characters in Tx Queue */
  } COMSTAT;

int  API OpenComm(LPSTR, WORD, WORD);
#ifdef WIN31
BOOL API EnableCommNotification(int, HWND, int, int);
#endif	/* WIN31 */
int  API SetCommState(LPDCB);
int  API GetCommState(int, LPDCB);
int  API ReadComm(int, LPSTR, int);
int  API UngetCommChar(int, char);
int  API WriteComm(int, LPSTR, int);
int  API CloseComm(int);
int  API GetCommError(int, COMSTAT FAR *);
int  API BuildCommDCB(LPSTR, LPDCB);
int  API TransmitCommChar(int, char);
WORD FAR * API SetCommEventMask(int, WORD);
WORD API GetCommEventMask(int, int);
int  API SetCommBreak(int);
int  API ClearCommBreak(int);
int  API FlushComm(int, int);
LONG API EscapeCommFunction(int, int);

#endif /* USECOMM */

#ifdef WIN31
#ifndef NODRIVERS
#define DRV_LOAD               0x0001
#define DRV_ENABLE             0x0002
#define DRV_OPEN               0x0003
#define DRV_CLOSE              0x0004
#define DRV_DISABLE            0x0005
#define DRV_FREE               0x0006
#define DRV_CONFIGURE          0x0007
#define DRV_QUERYCONFIGURE     0x0008
#define DRV_INSTALL            0x0009
#define DRV_REMOVE             0x000A
#define DRV_POWER              0x000F
#define DRV_RESERVED           0x0800
#define DRV_USER               0x4000

/* Supported return values for DRV_CONFIGURE message */
#define DRVCNF_CANCEL          0x0000
#define DRVCNF_OK              0x0001
#define DRVCNF_RESTART         0x0002

HANDLE API OpenDriver(LPSTR szDriverName, LPSTR szSectionName, LONG lParam2);
LONG   API CloseDriver(HANDLE hDriver, LONG lParam1, LONG lParam2);
HANDLE API GetDriverModuleHandle(HANDLE hDriver);
LONG   API SendDriverMessage(HANDLE hDriver, WORD message, LONG lParam1, LONG lParam2);
LONG   API DefDriverProc(DWORD dwDriverIdentifier, HANDLE driverID, WORD message, LONG lParam1, LONG lParam2);
HANDLE API GetNextDriver(HANDLE, DWORD);

/* GetNextDriver flags */
#define GND_FIRSTINSTANCEONLY	0x00000001
#define GND_REVERSE		0x00000002


typedef struct tagDRIVERINFOSTRUCT
{
  WORD   length;
  HANDLE hDriver;
  HANDLE hModule;
  char   szAliasName[128];
} DRIVERINFOSTRUCT;
typedef DRIVERINFOSTRUCT FAR *LPDRIVERINFOSTRUCT;
BOOL API GetDriverInfo(HANDLE, LPDRIVERINFOSTRUCT);

#endif /* !NODRIVERS */
#endif /* WIN31 */

#ifndef NOMDI
#ifdef WIN31
/* MDI client style bits */
#define MDIS_ALLCHILDSTYLES    0x0001

/* wParam Flags for WM_MDITILE and WM_MDICASCADE messages. */
#define MDITILE_VERTICAL       0x0000
#define MDITILE_HORIZONTAL     0x0001
#define MDITILE_SKIPDISABLED   0x0002
#endif /* WIN31 */

typedef struct tagMDICREATESTRUCT
  {
    LPSTR szClass;
    LPSTR szTitle;
    HANDLE hOwner;
    int x,y;
    int cx,cy;
    LONG style;
    LONG lParam;	/* app-defined stuff */
  } MDICREATESTRUCT;

typedef MDICREATESTRUCT FAR * LPMDICREATESTRUCT;

typedef struct tagCLIENTCREATESTRUCT
  {
    HANDLE hWindowMenu;
    WORD idFirstChild;
  } CLIENTCREATESTRUCT;

typedef CLIENTCREATESTRUCT FAR * LPCLIENTCREATESTRUCT;

LONG API DefFrameProc(HWND,HWND,WORD,WORD,LONG);
LONG API DefMDIChildProc(HWND,WORD,WORD,LONG);

#ifndef NOMSG
BOOL API TranslateMDISysAccel(HWND,LPMSG);
#endif

WORD API ArrangeIconicWindows(HWND);

#endif /* NOMDI */

#ifdef WIN31
#ifndef NOSYSPARAMSINFO
/* Parameter for SystemParametersInfo() */

#define SPI_GETBEEP		    1
#define SPI_SETBEEP		    2
#define SPI_GETMOUSE		    3
#define SPI_SETMOUSE		    4
#define SPI_GETBORDER		    5
#define SPI_SETBORDER		    6
#define SPI_TIMEOUTS		    7
#define SPI_GETKEYBOARDSPEED	    10
#define SPI_SETKEYBOARDSPEED	    11
#define SPI_LANGDRIVER		    12
#define SPI_ICONHORIZONTALSPACING   13
#define SPI_GETSCREENSAVETIMEOUT    14
#define SPI_SETSCREENSAVETIMEOUT    15
#define SPI_GETSCREENSAVEACTIVE     16
#define SPI_SETSCREENSAVEACTIVE     17
#define SPI_GETGRIDGRANULARITY	    18
#define SPI_SETGRIDGRANULARITY	    19
#define SPI_SETDESKWALLPAPER	    20
#define SPI_SETDESKPATTERN	    21
#define SPI_GETKEYBOARDDELAY	    22
#define SPI_SETKEYBOARDDELAY	    23
#define SPI_ICONVERTICALSPACING     24
#define SPI_GETICONTITLEWRAP	    25
#define SPI_SETICONTITLEWRAP	    26
#define SPI_GETMENUDROPALIGNMENT    27
#define SPI_SETMENUDROPALIGNMENT    28
#define SPI_SETDOUBLECLKWIDTH	    29
#define SPI_SETDOUBLECLKHEIGHT	    30
#define SPI_GETICONTITLELOGFONT     31
#define SPI_SETDOUBLECLICKTIME	    32
#define SPI_SETMOUSEBUTTONSWAP	    33
#define SPI_SETICONTITLELOGFONT     34


BOOL API SystemParametersInfo(WORD, WORD, LPVOID, WORD);
/* Flags */
#define SPIF_UPDATEINIFILE	    0x0001
#define SPIF_SENDWININICHANGE	    0x0002

#define SPIF_VALID		    0x0003

#endif  /* NOSYSPARAMSINFO  */
#endif  /* WIN31 */

#endif /* NOUSER */

#ifndef NOHELP

/*  Help engine section.  */

/* Commands to pass WinHelp() */
#define HELP_CONTEXT	  0x0001 /* Display topic in ulTopic */
#define HELP_QUIT	  0x0002 /* Terminate help */
#define HELP_INDEX	  0x0003 /* Display index */
#define HELP_CONTENTS     0x0003
#define HELP_HELPONHELP   0x0004 /* Display help on using help */
#define HELP_SETINDEX	  0x0005 /* Set the current Index for multi index help */
#define HELP_SETCONTENTS  0x0005
#define HELP_CONTEXTPOPUP 0x0008
#define HELP_FORCEFILE    0x0009
#define HELP_KEY	  0x0101 /* Display topic for keyword in offabData */
#define HELP_COMMAND      0x0102
#define HELP_PARTIALKEY   0x0105 /* call the search engine in winhelp */
#define HELP_MULTIKEY     0x0201
#define HELP_SETWINPOS    0x0203

BOOL API WinHelp(HWND hwndMain, LPSTR lpszHelp, WORD usCommand, DWORD ulData);

typedef struct tagMULTIKEYHELP
  {
    WORD    mkSize;
    BYTE    mkKeylist;
    BYTE    szKeyphrase[1];
  } MULTIKEYHELP;

#endif /* NOHELP */

#ifndef NOPROFILER

/* function declarations for profiler routines contained in Windows libraries */
int  API ProfInsChk(void);
void API ProfSetup(int,int);
void API ProfSampRate(int,int);
void API ProfStart(void);
void API ProfStop(void);
void API ProfClear(void);
void API ProfFlush(void);
void API ProfFinish(void);

#endif /* NOPROFILER */


#ifdef	PRINTING
typedef struct {
    short   cbSize;
    LPSTR   lpszDocName;
    LPSTR   lpszOutput;
    }	DOCINFO, FAR * LPDOCINFO;

int API StartDoc(HDC, LPDOCINFO);
int API StartPage(HDC);
int API EndPage(HDC);
int API EndDoc(HDC);
int API SetAbortProc(HDC, FARPROC);
int API AbortDoc(HDC);
#endif
