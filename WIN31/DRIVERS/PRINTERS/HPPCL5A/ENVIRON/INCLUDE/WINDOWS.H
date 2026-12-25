/****************************************************************************\
*									     *
*  WINDOWS.H - Windows APIs, types, and definitions			     *
*									     *
*	       Version 3.10 BETA II					     *
*									     *
******************************************************************************
*
* The following symbols control inclusion of various parts of this file:
*
*  #define:	       To include:
*
*  OEMRESOURCE	     - OEM Resource values
*  USECOMM	     - Include COMM driver routines
*
*  #define:	       To prevent inclusion of:
*
*  NOWIN31           - New Windows 3.1 APIs
*  NOGDICAPMASKS     - CC_*, LC_*, PC_*, CP_*, TC_*, RC_
*  NOVIRTUALKEYCODES - VK_*
*  NOWINMESSAGES     - WM_*, EM_*, LB_*, CB_*
*  NOWINSTYLES	     - WS_*, CS_*, ES_*, LBS_*, SBS_*, CBS_*
*  NOSYSMETRICS      - SM_*
*  NOMENUS	     - MF_*
*  NOICONS	     - IDI_*
*  NOKEYSTATES	     - MK_*
*  NOSYSCOMMANDS     - SC_*
*  NORASTEROPS	     - Binary and Tertiary raster ops
*  NOSHOWWINDOW      - SW_*
*  NOATOM	     - Atom Manager routines
*  NOCLIPBOARD	     - Clipboard routines
*  NOCOLOR	     - Screen colors
*  NOCTLMGR	     - Control and Dialog routines
*  NODRAWTEXT	     - DrawText() and DT_*
*  NOGDI	     - All GDI defines and routines
*  NOKERNEL	     - All KERNEL defines and routines
*  NOUSER	     - All USER defines and routines
*  NOMB 	     - MB_* and MessageBox()
*  NOMEMMGR	     - GMEM_*, LMEM_*, GHND, LHND, associated routines
*  NOMETAFILE	     - typedef METAFILEPICT
*  NOMINMAX	     - Macros min(a,b) and max(a,b)
*  NOMSG	     - typedef MSG and associated routines
*  NOOPENFILE	     - OpenFile(), OemToAnsi, AnsiToOem, and OF_*
*  NOSCROLL	     - SB_* and scrolling routines
*  NOSOUND	     - Sound driver routines
*  NOTEXTMETRIC      - typedef TEXTMETRIC and associated routines
*  NOWH 	     - SetWindowsHook and WH_*
*  NOWINOFFSETS      - GWL_*, GCL_*, associated routines
*  NOHELP	     - Help engine interface.
*  NOPROFILER	     - Profiler interface.
*  NODEFERWINDOWPOS  - DeferWindowPos routines
*  NODRIVERS	     - Installable driver defines
*  NODBCS	     - DBCS support stuff.
*  NOSYSPARAMSINFO   - SystemParameterInfo (SPI_*)
*  NOSCALABLEFONT    - Scalable font prototypes and data structures
*  NOGDIOBJ	     - GDI objects including pens, brushes and logfonts.
*  NOBITMAP	     - GDI bitmaps
*
\****************************************************************************/

#ifdef RC_INVOKED
/* Don't include things that RC.EXE can't parse */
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

/******* Common definitions and typedefs ***********************************/

#define VOID		    void

#define FAR		    _far
#define NEAR		    _near
#define PASCAL		    _pascal
#define CDECL		    _cdecl
#define CONST		    const
#define _HUGE		    _huge

#ifdef BUILDDLL 				/* ;Internal */
#define API		    _loadds _far _pascal  /* ;Internal */
#define CALLBACK	    _loadds _far _pascal  /* ;Internal */
#else						/* ;Internal */
#define API		    _far _pascal
#define CALLBACK	    _far _pascal
#endif						/* ;Internal */

/****** Simple types & common helper macros *********************************/

typedef int		    BOOL;
#define FALSE		    0
#define TRUE		    1

typedef unsigned char	    BYTE;
typedef unsigned int	    WORD;
typedef unsigned long	    DWORD;

typedef unsigned int	    UINT;

#ifdef STRICT
typedef signed long	    LONG;
#else
#define LONG long
#endif

#define LOBYTE(w)	    ((BYTE)(w))
#define HIBYTE(w)	    ((BYTE)(((WORD)(w) >> 8) & 0xFF))

#define LOWORD(l)	    ((WORD)(DWORD)(l))
#define HIWORD(l)	    ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))

#define MAKELONG(low, high) ((LONG)(((WORD)(low)) | ((DWORD)((WORD)(high))) << 16))

#ifndef NOMINMAX
#ifndef max
#define max(a,b)            (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a,b)            (((a) < (b)) ? (a) : (b))
#endif
#endif  /* NOMINMAX */

/* Types use for passing & returning polymorphic values */
#ifdef STRICT
typedef struct _WPARAM_ _near* WPARAM;
typedef struct _LPARAM_ _far*  LPARAM;
typedef struct _LRESULT_ _far* LRESULT;
#else
typedef WORD WPARAM;
typedef LONG LPARAM;
typedef LONG LRESULT;
#endif

#define MAKELPARAM(low, high)	((LPARAM)MAKELONG(low, high))
#define MAKELRESULT(low, high)	((LRESULT)MAKELONG(low, high))

/****** Common pointer types ************************************************/

#ifndef NULL
#define NULL		    0
#endif

#define SZ		    char

typedef SZ NEAR*	    PSTR;
typedef SZ NEAR*	    NPSTR;
typedef SZ FAR* 	    LPSTR;
typedef CONST SZ FAR*	    LPCSTR;

typedef BYTE NEAR*	    PBYTE;
typedef BYTE FAR*	    LPBYTE;

typedef int NEAR*	    PINT;
typedef int FAR*	    LPINT;

typedef WORD NEAR*	    PWORD;
typedef WORD FAR*	    LPWORD;

typedef long NEAR*	    PLONG;
typedef long FAR*	    LPLONG;

typedef DWORD NEAR*	    PDWORD;
typedef DWORD FAR*	    LPDWORD;

typedef VOID FAR*	    LPVOID;

#define MAKELP(sel, off)    ((VOID FAR*)MAKELONG(off, sel))
#define SELECTOROF(lp)	    HIWORD(lp)
#define OFFSETOF(lp)	    LOWORD(lp)

#define FIELDOFFSET(type, field)    ((WORD)(&((type NEAR*)1)->field)-1)

/****** Common handle types *************************************************/

#ifdef STRICT
typedef VOID NEAR*		HANDLE;
#define DECLARE_HANDLE(name)	typedef struct _##name##_ NEAR* name
#else	    /* STRICT */
typedef WORD			HANDLE;
#define DECLARE_HANDLE(name)	typedef WORD name
#endif	    /* !STRICT */

typedef HANDLE* 	    PHANDLE;
typedef HANDLE NEAR*	    SPHANDLE;
typedef HANDLE FAR*	    LPHANDLE;

typedef HANDLE		    HGLOBAL;
typedef HANDLE		    HLOCAL;

typedef HANDLE		    GLOBALHANDLE;
typedef HANDLE		    LOCALHANDLE;

typedef WORD                ATOM;

#ifdef STRICT
typedef VOID (FAR PASCAL*   FARPROC)(VOID);
typedef VOID (NEAR PASCAL*  NEARPROC)(VOID);
#else
typedef int (FAR PASCAL*    FARPROC)();
typedef int (NEAR PASCAL*   NEARPROC)();
#endif

DECLARE_HANDLE(HSTR);

/****** Common structures ***************************************************/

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

#define MAKEPOINT(l)	    (*((POINT FAR*)&(l)))

/****** KERNEL typedefs, structures, and functions **************************/

#ifndef NOKERNEL

/****** System Information **************************************************/

DWORD	API GetVersion(VOID);

DWORD	API GetFreeSpace(WORD);
WORD	API GetCurrentPDB(VOID);

WORD	API GetWindowsDirectory(LPCSTR, WORD);
WORD	API GetSystemDirectory(LPCSTR, WORD);

#ifndef NOWIN31
WORD	API GetFreeSystemResources(WORD);
#endif

DWORD	API GetWinFlags(VOID);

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
	   		   
LPSTR	API GetDOSEnvironment(VOID);

DWORD	API GetCurrentTime(VOID);
DWORD	API GetTickCount(VOID);
DWORD	API GetTimerResolution(VOID);

/****** Error handling ******************************************************/

#ifndef NOWIN31

VOID API LogError(WORD err, VOID FAR* lpInfo);
VOID API LogParamError(WORD err, FARPROC lpfn, VOID FAR* param);

/****** LogParamError/LogError values */

/* Error modifier bits */

#define ERR_WARNING		0x8000
#define ERR_PARAM		0x4000

/* Internal error value masks */	    /* ;Internal */
#define ERR_TYPE_MASK		0x0fff	    /* ;Internal */
#define ERR_FLAGS_MASK		0xc000	    /* ;Internal */
					    /* ;Internal */
#define ERR_SIZE_MASK		0x3000
#define ERR_SIZE_SHIFT		12
#define ERR_BYTE                0x1000
#define ERR_WORD                0x2000
#define ERR_DWORD               0x3000
					    /* ;Internal */
/* Error option flags (set by [kernel] ErrorOptions win.ini variable) *//* ;Internal */
					    /* ;Internal */
#define ERO_PARAM_ERROR_BREAK	0x0001	    /* ;Internal */
#define ERO_BUFFER_FILL 	0x0002	    /* ;Internal */

/****** LogParamError() values */

/* Generic parameter values */
#define ERR_BAD_VALUE           0x6001
#define ERR_BAD_FLAGS           0x6002
#define ERR_BAD_INDEX           0x6003
#define ERR_BAD_DVALUE		0x7004
#define ERR_BAD_DFLAGS		0x7005
#define ERR_BAD_DINDEX		0x7006
#define ERR_BAD_PTR		0x7007
#define ERR_BAD_FUNC_PTR	0x7008
#define ERR_BAD_SELECTOR        0x6009
#define ERR_BAD_STRING_PTR	0x700a
#define ERR_BAD_HANDLE          0x600b

/* KERNEL parameter errors */
#define ERR_BAD_HINSTANCE       0x6020
#define ERR_BAD_HMODULE         0x6021
#define ERR_BAD_GLOBAL_HANDLE   0x6022
#define ERR_BAD_LOCAL_HANDLE    0x6023
#define ERR_BAD_ATOM            0x6024
#define ERR_BAD_HFILE           0x6025

/* USER parameter errors */
#define ERR_BAD_HWND            0x6040
#define ERR_BAD_HMENU           0x6041
#define ERR_BAD_HCURSOR         0x6042
#define ERR_BAD_HICON           0x6043
#define ERR_BAD_HDWP            0x6044
#define ERR_BAD_CID             0x6045
#define ERR_BAD_HDRVR           0x6046

/* GDI parameter errors */
#define ERR_BAD_COORDS		0x7060
#define ERR_BAD_GDI_OBJECT      0x6061
#define ERR_BAD_HDC             0x6062
#define ERR_BAD_HPEN            0x6063
#define ERR_BAD_HFONT           0x6064
#define ERR_BAD_HBRUSH          0x6065
#define ERR_BAD_HBITMAP         0x6066
#define ERR_BAD_HRGN            0x6067
#define ERR_BAD_HPALETTE        0x6068
#define ERR_BAD_HMETAFILE       0x6069

/* Debug fill constants */

#define DBGFILL_ALLOC		0xfd
#define DBGFILL_FREE		0xfb
#define DBGFILL_BUFFER		0xf9
#define DBGFILL_STACK		0xf7

/**** LogError() values */

/* KERNEL errors */
#define ERR_GALLOC              0x0001  /* GlobalAlloc Failed */
#define ERR_GREALLOC            0x0002  /* GlobalReAlloc Failed */
#define ERR_GLOCK               0x0003  /* GlobalLock Failed */
#define ERR_LALLOC              0x0004  /* LocalAlloc Failed */
#define ERR_LREALLOC            0x0005  /* LocalReAlloc Failed */
#define ERR_LLOCK               0x0006  /* LocalLock Failed */
#define ERR_ALLOCRES            0x0007  /* AllocResource Failed */
#define ERR_LOCKRES             0x0008  /* LockResource Failed */
#define ERR_LOADMODULE          0x0009  /* LoadModule failed  */

/* USER errors */
#define ERR_CREATEDLG           0x0040  /* Create Dlg failure due to LoadMenu failure */
#define ERR_CREATEDLG2          0x0041  /* Create Dlg failure due to CreateWindow Failure */
#define ERR_REGISTERCLASS       0x0042  /* RegisterClass failure due to Class already registered */
#define ERR_DCBUSY              0x0043  /* DC Cache is full */
#define ERR_CREATEWND           0x0044  /* Create Wnd failed due to class not found */
#define ERR_STRUCEXTRA          0x0045  /* Unallocated Extra space is used */
#define ERR_LOADSTR             0x0046  /* LoadString() failed */
#define ERR_LOADMENU            0x0047  /* LoadMenu Failed     */
#define ERR_NESTEDBEGINPAINT    0x0048  /* Nested BeginPaint() calls */
#define ERR_BADINDEX            0x0049  /* Bad index to Get/Set Class/Window Word/Long */
#define ERR_CREATEMENU          0x004a  /* Error creating menu */

/* GDI errors */
#define ERR_CREATEDC            0x0080  /* CreateDC/CreateIC etc., failure */
#define ERR_CREATEMETA          0x0081  /* CreateMetafile failure */
#define ERR_DELOBJSELECTED      0x0082  /* Bitmap being deleted is selected into DC */
#define ERR_SELBITMAP           0x0083  /* Bitmap being selected is already selected elsewhere */

#endif	/* NOWIN31 */

VOID	API FatalExit(int);
VOID	API FatalAppExit(WORD, LPCSTR);

BOOL	API ExitWindows(DWORD dwReturnCode, WORD wReserved);

#define EW_RESTARTWINDOWS 0x42
#ifndef NOWIN31
#define EW_REBOOTSYSTEM   0x43
#endif /* NOWIN31 */

VOID	API DebugBreak(VOID);
VOID	API OutputDebugString(LPCSTR);

/* SetErrorMode() constants */
#define SEM_FAILCRITICALERRORS  0x0001
#define SEM_NOGPFAULTERRORBOX   0x0002
#define SEM_NOOPENFILEERRORBOX  0x8000

BOOL	API SetErrorMode(WORD);

/****** Profiling support ***************************************************/

#ifndef NOPROFILER

/* function declarations for profiler routines contained in Windows libraries */
int	API ProfInsChk(VOID);
VOID	API ProfSetup(int,int);
VOID	API ProfSampRate(int,int);
VOID	API ProfStart(VOID);
VOID	API ProfStop(VOID);
VOID	API ProfClear(VOID);
VOID	API ProfFlush(VOID);
VOID	API ProfFinish(VOID);

#endif /* NOPROFILER */

/****** Catch/Throw and stack management ************************************/

typedef WORD	  CATCHBUF[9];
typedef WORD FAR* LPCATCHBUF;

int	API Catch(WORD FAR*);
VOID	API Throw(CONST WORD FAR*, int);

VOID	API SwitchStackBack(VOID);
VOID	API SwitchStackTo(WORD, WORD, WORD);

/****** Module Management ***************************************************/

#endif	/* NOKERNEL */

DECLARE_HANDLE(HINSTANCE);

#ifndef NOKERNEL

#define HINSTANCE_ERROR ((HINSTANCE)32)

typedef HINSTANCE HMODULE;  /* HMODULEs can be used in place of HINSTANCEs */

LONG	API GetExpWinVer(HINSTANCE);  /* ;Internal */

HINSTANCE   API LoadModule(LPCSTR, LPVOID);
BOOL	    API FreeModule(HINSTANCE);

HINSTANCE   API LoadLibrary(LPCSTR);
VOID	    API FreeLibrary(HINSTANCE);

WORD	API WinExec(LPCSTR, WORD);

HMODULE API GetModuleHandle(LPCSTR);
#define     GetInstanceModule(hInstance) \
		GetModuleHandle((LPCSTR)MAKELP(NULL, hInstance))

int	API GetModuleUsage(HINSTANCE);
int	API GetModuleFileName(HINSTANCE, LPCSTR, int);

FARPROC API GetProcAddress(HINSTANCE, LPCSTR);

int	API GetInstanceData(HINSTANCE, NPSTR, int);

HGLOBAL API GetCodeHandle(FARPROC);

typedef struct tagSEGINFO
{
    WORD offSegment;
    WORD cbSegment;
    WORD flags;
    WORD cbAlloc;
    WORD reserved[4];
} SEGINFO;
typedef SEGINFO FAR* LPSEGINFO;

VOID	API GetCodeInfo(FARPROC lpProc, SEGINFO FAR* lpSegInfo);

FARPROC API MakeProcInstance(FARPROC, HINSTANCE);
VOID	API FreeProcInstance(FARPROC);

LONG	API SetSwapAreaSize(WORD);
VOID	API SwapRecording(WORD);
VOID	API ValidateCodeSegments(VOID);

/* Windows Exit Procedure flag values */
#define	WEP_SYSTEM_EXIT	1
#define	WEP_FREE_DLL	0

/****** Task Management *****************************************************/

#endif	/* NOKERNEL */

DECLARE_HANDLE(HTASK);

#ifndef NOKERNEL

WORD	API GetNumTasks(VOID);

#ifndef NOWIN31
BOOL	API IsTask(HTASK);
#endif

HTASK	API GetCurrentTask(VOID);
int	API SetPriority(HTASK, int);	 /* ;Internal */

VOID	API Yield(VOID);
VOID	API DirectedYield(HTASK);

/****** Global memory management ********************************************/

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

#define GlobalDiscard(h)    GlobalReAlloc(h, 0L, GMEM_MOVEABLE)

HGLOBAL API GlobalAlloc(WORD, DWORD);
HGLOBAL API GlobalReAlloc(HGLOBAL, DWORD, WORD);
HGLOBAL API GlobalFree(HGLOBAL);

DWORD	API GlobalDosAlloc(DWORD);
WORD	API GlobalDosFree(WORD);

#ifdef STRICT
VOID FAR* API GlobalLock(HGLOBAL);
#else
char FAR* API GlobalLock(HGLOBAL);
#endif

BOOL	API GlobalUnlock(HGLOBAL);

DWORD	API GlobalSize(HGLOBAL);
DWORD	API GlobalHandle(WORD);

/* GlobalFlags return flags (in addition to GMEM_DISCARDABLE) */
#define GMEM_DISCARDED	    0x4000
#define GMEM_LOCKCOUNT	    0x00FF
WORD	API GlobalFlags(HGLOBAL);

#ifdef STRICT
VOID FAR* API GlobalWire(HGLOBAL);
#else
char FAR* API GlobalWire(HGLOBAL);
#endif

BOOL	API GlobalUnWire(HGLOBAL);

WORD	API GlobalPageLock(HGLOBAL);
WORD	API GlobalPageUnlock(HGLOBAL);

VOID	API GlobalFix(HGLOBAL);
BOOL	API GlobalUnfix(HGLOBAL);

HGLOBAL API GlobalLRUNewest(HGLOBAL);
HGLOBAL API GlobalLRUOldest(HGLOBAL);

DWORD	API GlobalCompact(DWORD);

#ifdef STRICT
typedef BOOL (FAR PASCAL* GNOTIFYPROC)(HGLOBAL);
#else
typedef FARPROC GNOTIFYPROC;
#endif

VOID	API GlobalNotify(GNOTIFYPROC);

HGLOBAL API LockSegment(WORD);
VOID	API UnlockSegment(WORD);

#define LockData(dummy)     LockSegment(~0)
#define UnlockData(dummy)   UnlockSegment(~0)

#define     GlobalAllocPtr(flags, cb)	\
    (GlobalLock(GlobalAlloc((flags), (cb))))
#define     GlobalReAllocPtr(lp, cbNew, flags)	\
    (GlobalUnlockPtr(lp), GlobalLock(GlobalReAlloc((HGLOBAL)SELECTOROF(lp), (cbNew), (flags))))
#define     GlobalFreePtr(lp)		\
    (GlobalUnlockPtr(lp), (BOOL)GlobalFree((HGLOBAL)SELECTOROF(lp)))
#define     GlobalLockPtr(lp)		\
    ((BOOL)SELECTOROF(GlobalLock((HGLOBAL)SELECTOROF(lp))))
#define     GlobalUnlockPtr(lp) 	\
    GlobalUnlock((HGLOBAL)SELECTOROF(lp))

WORD	API AllocSelector(WORD);
WORD	API FreeSelector(WORD);
WORD	API AllocDStoCSAlias(WORD);
WORD	API ChangeSelector(WORD sourceSel, WORD destSel);
DWORD	API GetSelectorBase(WORD);
WORD	API SetSelectorBase(WORD, DWORD);
DWORD	API GetSelectorLimit(WORD);
WORD	API SetSelectorLimit(WORD, DWORD);

VOID	API LimitEmsPages(DWORD);

VOID	API ValidateFreeSpaces(VOID);

/* Low system memory notification message */
#define WM_COMPACTING       0x0041

/* VOID Cls_OnCompacting(HWND hwnd, WORD compactRatio); */
#define ON_WM_COMPACTING(fn, hwnd, wParam, lParam) \
    case WM_COMPACTING: (fn)((hwnd), (WORD)(wParam)); return 0L
#define FORWARD_WM_COMPACTING(fn, hwnd, compactRatio) \
    (VOID)(fn)((hwnd), WM_COMPACTING, (WPARAM)(WORD)(compactRatio), 0L)

/***** Local Memory Management */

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

extern WORD NEAR * PASCAL pLocalHeap;			/* ;Internal */
#define LocalFreeze(dummy)  (*(pLocalHeap+1) += 1)	/* ;Internal */
#define LocalMelt(dummy)    (*(pLocalHeap+1) -= 1)	/* ;Internal */

#define LocalDiscard(h)     LocalReAlloc(h, 0, LMEM_MOVEABLE)


HLOCAL	API LocalAlloc(WORD, WORD);
HLOCAL	API LocalReAlloc(HLOCAL, WORD, WORD);
HLOCAL	API LocalFree(HLOCAL);

#ifdef STRICT
VOID NEAR* API LocalLock(HLOCAL);
#else
char NEAR* API LocalLock(HLOCAL);
#endif

BOOL	API LocalUnlock(HLOCAL);

WORD	API LocalSize(HLOCAL);
HLOCAL	API LocalHandle(WORD);
WORD	API LocalHandleDelta(WORD);		 /* ;Internal */

/* LocalFlags return flags (in addition to LMEM_DISCARDABLE) */
#define LMEM_DISCARDED	    0x4000
#define LMEM_LOCKCOUNT	    0x00FF
WORD	API LocalFlags(HLOCAL);

BOOL	API LocalInit(HGLOBAL, WORD, WORD);
WORD	API LocalCompact(WORD);
WORD	API LocalShrink(HLOCAL, WORD);

/* LocalNotify callback */					    /* ;Internal */
#ifdef STRICT							    /* ;Internal */
typedef BOOL (FAR PASCAL* LNOTIFYPROC)(WORD, HLOCAL, VOID NEAR*);   /* ;Internal */
#else								    /* ;Internal */
typedef FARPROC LNOTIFYPROC;					    /* ;Internal */
#endif								    /* ;Internal */
								    /* ;Internal */
#define LNOTIFY_OUTOFMEM    0					    /* ;Internal */
#define LNOTIFY_MOVE	    1					    /* ;Internal */
#define LNOTIFY_DISCARD     2					    /* ;Internal */
								    /* ;Internal */
LNOTIFYPROC API LocalNotify(LNOTIFYPROC);			    /* ;Internal */
								    /* ;Internal */
#endif /* NOMEMMGR */

/****** File I/O ************************************************************/

#ifndef NOLFILEIO

#ifdef STRICT
DECLARE_HANDLE(HFILE);
#else
typedef int HFILE;
#endif

#define HFILE_ERROR ((HFILE)~0)

#ifndef NOOPENFILE

/* OpenFile() Structure */
typedef struct tagOFSTRUCT
{
    BYTE cBytes;
    BYTE fFixedDisk;
    WORD nErrCode;
    BYTE reserved[4];
    BYTE szPathName[128];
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
#define OF_SEARCH	    0x0400	/* Used without OF_REOPEN */
#define OF_CANCEL	    0x0800
#define OF_CREATE	    0x1000
#define OF_PROMPT	    0x2000
#define OF_EXIST	    0x4000
#define OF_REOPEN	    0x8000

HFILE	API OpenFile(LPCSTR, OFSTRUCT FAR*, WORD);
HFILE	API OpenSystemFile(LPCSTR, OFSTRUCT FAR*, WORD);

#endif /* NOOPENFILE */

/* _lopen() flags */
#define READ	    0
#define WRITE       1
#define READ_WRITE  2

HFILE	API _lopen(LPCSTR, int);
HFILE	API _lcreat(LPCSTR, int);

HFILE	API _lclose(HFILE);

LONG	API _llseek(HFILE, LONG, int);

WORD	API _lread(HFILE, VOID _HUGE*, WORD);
WORD	API _lwrite(HFILE, CONST VOID _HUGE*, WORD);

WORD	API DeletePathname(LPCSTR);   /* ;Internal */

#endif	/* NOLFILEIO */

/* GetTempFileName() Flags */
#define TF_FORCEDRIVE	    (BYTE)0x80

int	API GetTempFileName(BYTE, LPCSTR, WORD, LPSTR);
BYTE	API GetTempDrive(BYTE);

/* GetDriveType return values */
#define DRIVE_REMOVABLE 2
#define DRIVE_FIXED     3
#define DRIVE_REMOTE    4
WORD	API GetDriveType(int);

WORD	API SetHandleCount(WORD);

/****** Network support *****************************************************/
#ifndef NOWIN31
WORD API WNetAddConnection(LPSTR,LPSTR,LPSTR);
WORD API WNetGetConnection(LPSTR,LPSTR,LPWORD);
WORD API WNetCancelConnection(LPSTR,BOOL);
#endif

/****** Resource Management *************************************************/

DECLARE_HANDLE(HRSRC);

HRSRC	API FindResource(HINSTANCE, LPCSTR, LPCSTR);
HGLOBAL API LoadResource(HINSTANCE, HRSRC);
BOOL	API FreeResource(HGLOBAL);

#ifdef STRICT
VOID FAR* API LockResource(HGLOBAL);
#else
char FAR* API LockResource(HGLOBAL);
#endif

#define     UnlockResource(h)	    GlobalUnlock(h)

DWORD	API SizeofResource(HINSTANCE, HRSRC);

int	API AccessResource(HINSTANCE, HRSRC);

HGLOBAL API AllocResource(HINSTANCE, HRSRC, DWORD);

#ifdef STRICT
typedef HGLOBAL (FAR PASCAL* RSRCHDLRPROC)(HGLOBAL, HINSTANCE, HRSRC);
#else
typedef FARPROC RSRCHDLRPROC;
#endif

RSRCHDLRPROC API SetResourceHandler(HINSTANCE, LPCSTR, RSRCHDLRPROC);

#define MAKEINTRESOURCE(i)  ((LPCSTR)MAKELP(NULL, (i)))

#ifndef NORESOURCE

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

/* If any new types are added above this point, */  /* ;Internal */
/* DIFFERENCE must be changed.	The GROUP_*	*/  /* ;Internal */
/* values minus the non-GROUP values must be	*/  /* ;Internal */
/* equal to DIFFERENCE				*/  /* ;Internal */
#define DIFFERENCE	    11			    /* ;Internal */
#define RT_GROUP_CURSOR     MAKEINTRESOURCE(12)
#define RT_GROUP_ICON	    MAKEINTRESOURCE(14)

#endif /* NORESOURCE */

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
#ifndef NOWIN31
#define OBM_UPARROWI	    32737
#define OBM_DNARROWI	    32736
#define OBM_RGARROWI	    32735
#define OBM_LFARROWI	    32734
#endif /* NOWIN31 */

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

/****** Atom Management *****************************************************/

#define MAKEINTATOM(i)	    ((LPCSTR)MAKELP(NULL, (i)))

#ifndef NOATOM

BOOL	API InitAtomTable(int);
ATOM	API AddAtom(LPCSTR);
ATOM	API DeleteAtom(ATOM);
ATOM	API FindAtom(LPCSTR);
WORD	API GetAtomName(ATOM, LPSTR, int);
ATOM	API GlobalAddAtom(LPCSTR);
ATOM	API GlobalDeleteAtom(ATOM);
ATOM	API GlobalFindAtom(LPCSTR);
WORD	API GlobalGetAtomName(ATOM, LPSTR, int);
HLOCAL	API GetAtomHandle(ATOM);

#endif /* NOATOM */

/****** WIN.INI Support *****************************************************/

/* User Profile Routines */
WORD	API GetProfileInt(LPCSTR, LPCSTR, int);
int	API GetProfileString(LPCSTR, LPCSTR, LPCSTR, LPSTR, int);
BOOL	API WriteProfileString(LPCSTR, LPCSTR, LPCSTR);

WORD	API GetPrivateProfileInt(LPCSTR, LPCSTR, int, LPCSTR);
int	API GetPrivateProfileString(LPCSTR, LPCSTR, LPCSTR, LPSTR, int, LPCSTR);
BOOL	API WritePrivateProfileString(LPCSTR, LPCSTR, LPCSTR, LPCSTR);

#define WM_WININICHANGE	    0x001A

/* VOID Cls_OnWinIniChange(HWND hwnd, LPCSTR lpszSectionName); */
#define ON_WM_WININICHANGE(fn, hwnd, wParam, lParam) \
    case WM_WININICHANGE: (fn)((hwnd), (LPCSTR)(lParam)); return 0L
#define FORWARD_WM_WININICHANGE(fn, hwnd, lpszSectionName) \
    (VOID)(fn)((hwnd), WM_WININICHANGE, 0, (LPARAM)(LPCSTR)(lpszSectionName))

/****** International & Char Translation Support ****************************/

VOID	API AnsiToOem(CONST SZ _HUGE*, SZ _HUGE*);
VOID	API OemToAnsi(CONST SZ _HUGE*, SZ _HUGE*);

VOID	API AnsiToOemBuff(CONST char FAR*, char FAR*, WORD);
VOID	API OemToAnsiBuff(CONST char FAR*, char FAR*, WORD);

char FAR* API AnsiNext(const char FAR*);
char FAR* API AnsiPrev(const char FAR*, char FAR*);

char FAR* API AnsiUpper(char FAR*);
char FAR* API AnsiLower(char FAR*);

WORD	API AnsiUpperBuff(char FAR*, WORD);
WORD	API AnsiLowerBuff(char FAR*, WORD);

/* Language driver entry point ordinal */   /* ;Internal */
#define ORD_LANGDRIVER	  1		    /* ;Internal */

#ifndef  NOLANGUAGE
BOOL	API IsCharAlpha(char);
BOOL	API IsCharAlphaNumeric(char);
BOOL	API IsCharUpper(char);
BOOL	API IsCharLower(char);
#endif

#ifndef NOLSTRING
int	API lstrcmp(LPCSTR, LPCSTR);
int	API lstrcmpi(LPCSTR, LPCSTR);
LPSTR	API lstrcpy(LPSTR, LPCSTR);
LPSTR	API lstrcat(LPSTR, LPCSTR);
int	API lstrlen(LPCSTR);
#endif	/* NOLSTRING */

#ifndef NOWIN31
#ifndef NODBCS
BOOL	API IsDBCSLeadByte(BYTE);
#endif	/* NODBCS */
#endif	/* NOWIN31 */

int	API LoadString(HINSTANCE, WORD, LPSTR, int);

int	API wvsprintf(LPSTR lpszOut, LPCSTR lpszFmt, CONST VOID FAR* lpParams);

#ifdef __cplusplus
extern "C" {
#endif	/* __cplusplus */

int	FAR CDECL wsprintf(LPSTR lpszOut, LPCSTR lpszFmt, ...);

#ifdef __cplusplus
}
#endif	/* __cplusplus */

/****** Keyboard Driver Functions *******************************************/

#ifndef	NOKEYBOARDINFO

DWORD	API OemKeyScan(WORD);
WORD	API VkKeyScan(WORD);
int	API GetKeyboardType(int);
WORD	API MapVirtualKey(WORD, WORD);
int	API GetKBCodePage(VOID);
int	API GetKeyNameText(LONG, LPSTR, int);
int	API ToAscii(WORD wVirtKey, WORD wScanCode, BYTE FAR* lpKeyState, DWORD FAR* lpChar, WORD wFlags);

#endif

#endif /* NOKERNEL */

/****** GDI typedefs, structures, and functions *****************************/

DECLARE_HANDLE(HDC);

#ifndef NOGDI

#ifdef STRICT
typedef VOID NEAR* HGDIOBJ;
#else
DECLARE_HANDLE(HGDIOBJ);
#endif

#endif	/* NOGDI */

DECLARE_HANDLE(HBITMAP);
DECLARE_HANDLE(HPEN);
DECLARE_HANDLE(HBRUSH);
DECLARE_HANDLE(HRGN);
DECLARE_HANDLE(HPALETTE);
DECLARE_HANDLE(HFONT);

#ifndef NOGDI

/****** DC Management *******************************************************/

HDC	API CreateDC(LPCSTR, LPCSTR, LPCSTR, CONST VOID FAR*);
HDC	API CreateIC(LPCSTR, LPCSTR, LPCSTR, CONST VOID FAR*);
HDC	API CreateCompatibleDC(HDC);

BOOL	API DeleteDC(HDC);

DWORD	API GetDCOrg(HDC);
DWORD	API SetDCOrg(HDC, int, int);	/* ;Internal */

int	API SaveDC(HDC);
BOOL	API RestoreDC(HDC, int);

int	API SetEnvironment(LPCSTR, CONST VOID FAR*, WORD);
int	API GetEnvironment(LPCSTR, VOID FAR*, WORD);

int	API MulDiv(int, int, int);

#ifndef NOWIN31
/* Drawing bounds accumulation APIs */
WORD	API SetBoundsRect(HDC hDC, CONST RECT FAR* lprcBounds, WORD flags);
WORD	API GetBoundsRect(HDC hDC, RECT FAR* lprcBounds, WORD flags);

#define DCB_RESET       0x0001
#define DCB_ACCUMULATE  0x0002
#define DCB_DIRTY	DCB_ACCUMULATE
#define DCB_SET 	(DCB_RESET | DCB_ACCUMULATE)
#define DCB_ENABLE      0x0004
#define DCB_DISABLE     0x0008
#define DCB_WINDOWMGR	0x8000				/* ;Internal */
							/* ;Internal */
/* Internal SelectBitmap stuff */			/* ;Internal */
/*HBITMAP API SelectBitmap(HDC hDC, HBITMAP hbm);*/	/* ;Internal */

#endif	/* NOWIN31 */

/****** Device Capabilities *************************************************/

int API GetDeviceCaps(HDC, int);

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

/* GetDeviceCaps() return value masks */

/* TECHNOLOGY */
#define DT_PLOTTER	    0	/* Vector plotter		    */
#define DT_RASDISPLAY	    1	/* Raster display		    */
#define DT_RASPRINTER	    2	/* Raster printer		    */
#define DT_RASCAMERA	    3	/* Raster camera		    */
#define DT_CHARSTREAM	    4	/* Character-stream, PLP	    */
#define DT_METAFILE	    5	/* Metafile, VDM		    */
#define DT_DISPFILE	    6	/* Display-file 		    */

/* CURVECAPS */
#define CC_NONE 	    0	/* Curves not supported 	    */
#define CC_CIRCLES	    1	/* Can do circles		    */
#define CC_PIE		    2	/* Can do pie wedges		    */
#define CC_CHORD	    4	/* Can do chord arcs		    */
#define CC_ELLIPSES	    8	/* Can do ellipese		    */
#define CC_WIDE 	    16	/* Can do wide lines		    */
#define CC_STYLED	    32	/* Can do styled lines		    */
#define CC_WIDESTYLED	    64	/* Can do wide styled lines	    */
#define CC_INTERIORS	    128 /* Can do interiors		    */

/* LINECAPS */
#define LC_NONE 	    0	/* Lines not supported		    */
#define LC_POLYLINE	    2	/* Can do polylines		    */
#define LC_MARKER	    4	/* Can do markers		    */
#define LC_POLYMARKER	    8	/* Can do polymarkers		    */
#define LC_WIDE 	    16	/* Can do wide lines		    */
#define LC_STYLED	    32	/* Can do styled lines		    */
#define LC_WIDESTYLED	    64	/* Can do wide styled lines	    */
#define LC_INTERIORS	    128 /* Can do interiors		    */

/* POLYGONALCAPS */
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

/* TEXTCAPS */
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
#define TC_RA_ABLE	    0x2000  /* Can do RasterFontAble    ABLE           */
#define TC_VA_ABLE	    0x4000  /* Can do VectorFontAble	ABLE	       */
#define TC_RESERVED	    0x8000

/* CLIPCAPS */
#define CP_NONE 	    0	/* No clipping of output	    */
#define CP_RECTANGLE	    1	/* Output clipped to rects	    */

/* RASTERCAPS */
#define RC_BITBLT	    1	    /* Can do standard BLT.		*/
#define RC_BANDING	    2	    /* Device requires banding support	*/
#define RC_SCALING	    4	    /* Device requires scaling support	*/
#define RC_BITMAP64	    8	    /* Device can support >64K bitmap	*/
#define RC_GDI20_OUTPUT     0x0010  /* has 2.0 output calls	    */
#define RC_DI_BITMAP	    0x0080  /* supports DIB to memory	    */
#define RC_PALETTE	    0x0100  /* supports a palette	    */
#define RC_DIBTODEV	    0x0200  /* supports DIBitsToDevice	    */
#define RC_BIGFONT	    0x0400  /* supports >64K fonts	    */
#define RC_STRETCHBLT	    0x0800  /* supports StretchBlt	    */
#define RC_FLOODFILL	    0x1000  /* supports FloodFill	    */
#define RC_STRETCHDIB	    0x2000  /* supports StretchDIBits	    */

#endif /* NOGDICAPMASKS */

/****** Coordinate transformation support ***********************************/

int	API SetMapMode(HDC, int);
int	API GetMapMode(HDC);

/* Map modes */
#define MM_TEXT		    1
#define MM_LOMETRIC	    2
#define MM_HIMETRIC	    3
#define MM_LOENGLISH	    4
#define MM_HIENGLISH	    5
#define MM_TWIPS	    6
#define MM_ISOTROPIC	    7
#define MM_ANISOTROPIC	    8

DWORD	API SetWindowOrg(HDC, int, int);
DWORD	API GetWindowOrg(HDC);
DWORD	API SetWindowExt(HDC, int, int);
DWORD	API GetWindowExt(HDC);
DWORD	API OffsetWindowOrg(HDC, int, int);
DWORD	API ScaleWindowExt(HDC, int, int, int, int);

DWORD	API SetViewportOrg(HDC, int, int);
DWORD	API GetViewportOrg(HDC);
DWORD	API SetViewportExt(HDC, int, int);
DWORD	API GetViewportExt(HDC);
DWORD	API OffsetViewportOrg(HDC, int, int);
DWORD	API ScaleViewportExt(HDC, int, int, int, int);

BOOL	API DPtoLP(HDC, POINT FAR*, int);
BOOL	API LPtoDP(HDC, POINT FAR*, int);

int	API SetRelAbs(HDC, int);   /* ;Internal */
int	API GetRelAbs(HDC);	   /* ;Internal */

/* Coordinate Modes */
#define ABSOLUTE    1
#define RELATIVE    2

/****** Color support *******************************************************/

#define RGB(r,g,b)          ((DWORD)(((BYTE)(r)|((WORD)(g)<<8))|(((DWORD)(BYTE)(b))<<16)))

#define GetRValue(rgb)	    ((BYTE)(rgb))
#define GetGValue(rgb)	    ((BYTE)(((WORD)(rgb)) >> 8))
#define GetBValue(rgb)	    ((BYTE)((rgb)>>16))

DWORD	API GetNearestColor(HDC, DWORD);

#ifndef NOCOLOR

DWORD	API GetSysColor(int);
VOID	API SetSysColors(int, CONST int FAR*, CONST DWORD FAR*);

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
#ifndef NOWIN31
#define COLOR_INACTIVECAPTIONTEXT 19
#define COLOR_BTNHIGHLIGHT        20
#define COLOR_MAX		  20		/* ;Internal */
#else  /* NOWIN31 */				/* ;Internal */
#define COLOR_MAX		  18		/* ;Internal */
#endif	/* NOWIN31 */
#define COLOR_ENDCOLORS 	  COLOR_MAX	/* ;Internal */

#endif /* NOCOLOR */

#define WM_SYSCOLORCHANGE   0x0015

/* VOID Cls_OnSysColorChange(HWND hwnd); */
#define ON_WM_SYSCOLORCHANGE(fn, hwnd, wParam, lParam) \
    case WM_SYSCOLORCHANGE: (fn)(hwnd); return 0L
#define FORWARD_WM_SYSCOLORCHANGE(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_SYSCOLORCHANGE, 0, 0L)

/****** GDI Object Support **************************************************/

#ifndef NOGDIOBJ

HGDIOBJ API GetStockObject(int);

BOOL	API IsGDIObject(HGDIOBJ);

BOOL	API DeleteObject(HGDIOBJ);
HGDIOBJ API SelectObject(HDC, HGDIOBJ);
int	API GetObject(HGDIOBJ, int, VOID FAR*);
BOOL	API UnrealizeObject(HGDIOBJ);

#ifdef STRICT
typedef (FAR PASCAL* GOBJENUMPROC)(VOID FAR*, LPARAM);
#else
typedef FARPROC GOBJENUMPROC;
#endif

#ifdef STRICT
int	API EnumObjects(HDC, int, GOBJENUMPROC, LPARAM);
#else
int	API EnumObjects(HDC, int, GOBJENUMPROC, LPSTR);
#endif

/* Object types for EnumObjects() */
#define OBJ_PEN 	    1
#define OBJ_BRUSH	    2

/****** Pen support *********************************************************/

/* Logical Pen */
typedef struct tagLOGPEN
{
    WORD    lopnStyle;
    POINT   lopnWidth;
    DWORD   lopnColor;
} LOGPEN;
typedef LOGPEN		    *PLOGPEN;
typedef LOGPEN NEAR	    *NPLOGPEN;
typedef LOGPEN FAR	    *LPLOGPEN;

/* Pen Styles */
#define PS_SOLID	    0
#define PS_DASH		    1	    /* -------	*/
#define PS_DOT		    2	    /* .......	*/
#define PS_DASHDOT	    3	    /* _._._._	*/
#define PS_DASHDOTDOT	    4	    /* _.._.._	*/
#define PS_NULL 	    5
#define PS_INSIDEFRAME 	    6

HPEN	API CreatePen(int, int, DWORD);
HPEN	API CreatePenIndirect(LOGPEN FAR*);

#ifdef STRICT
#define     DeletePen(hpen)	    DeleteObject((HGDIOBJ)(HPEN)(hpen))

#define     SelectPen(hdc, hpen)    ((HPEN)SelectObject((hdc), (HGDIOBJ)(HPEN)(hpen)))

#define     GetStockPen(i)	    ((HPEN)GetStockObject(i))
#endif

/* Stock pens for use with GetStockObject(); */
#define WHITE_PEN	    6
#define BLACK_PEN	    7
#define NULL_PEN	    8

/****** Brush support *******************************************************/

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

/* Logical Brush (or Pattern) */
typedef struct tagLOGBRUSH
{
    WORD    lbStyle;
    DWORD   lbColor;
    int     lbHatch;
} LOGBRUSH;
typedef LOGBRUSH	    *PLOGBRUSH;
typedef LOGBRUSH NEAR	    *NPLOGBRUSH;
typedef LOGBRUSH FAR	    *LPLOGBRUSH;

typedef LOGBRUSH	    PATTERN;
typedef PATTERN 	    *PPATTERN;
typedef PATTERN NEAR	    *NPPATTERN;
typedef PATTERN FAR	    *LPPATTERN;

HBRUSH	API CreateSolidBrush(DWORD);
HBRUSH	API CreateHatchBrush(int,DWORD);
HBRUSH	API CreatePatternBrush(HBITMAP);
HBRUSH	API CreateDIBPatternBrush(HGLOBAL, WORD);
HBRUSH	API CreateBrushIndirect(LOGBRUSH FAR*);

#ifdef STRICT
#define     DeleteBrush(hbr)	    DeleteObject((HGDIOBJ)(HBRUSH)(hbr))

#define     SelectBrush(hdc, hbr)   ((HBRUSH)SelectObject((hdc), (HGDIOBJ)(HBRUSH)(hbr)))

#define     GetStockBrush(i)	    ((HBRUSH)GetStockObject(i))
#endif

/* Stock brushes for use with GetStockObject() */
#define WHITE_BRUSH	    0
#define LTGRAY_BRUSH	    1
#define GRAY_BRUSH	    2
#define DKGRAY_BRUSH	    3
#define BLACK_BRUSH	    4
#define NULL_BRUSH	    5
#define HOLLOW_BRUSH	    NULL_BRUSH


DWORD	API SetBrushOrg(HDC, int, int);
DWORD	API GetBrushOrg(HDC);
#endif	/* NOGDIOBJ */

/****** Region support ******************************************************/

HRGN	API CreateRectRgn(int, int, int, int);
HRGN	API CreateRectRgnIndirect(CONST RECT FAR*);
HRGN	API CreateEllipticRgnIndirect(CONST RECT FAR*);
HRGN	API CreateEllipticRgn(int, int, int, int);
HRGN	API CreatePolygonRgn(CONST POINT FAR*, int, int);
HRGN	API CreatePolyPolygonRgn(CONST POINT FAR*, CONST int FAR*, int, int);
HRGN	API CreateRoundRectRgn(int, int, int, int, int, int);

#ifdef STRICT
#define     DeleteRgn(hrgn)	    DeleteObject((HGDIOBJ)(HRGN)(hrgn))
#endif

/* Region type flags */
#define ERROR		    0
#define NULLREGION	    1
#define SIMPLEREGION	    2
#define COMPLEXREGION	    3

VOID	API SetRectRgn(HRGN, int, int, int, int);

int	API CombineRgn(HRGN, HRGN, HRGN, int);

/* CombineRgn() command values */
#define RGN_AND 	    1
#define RGN_OR		    2
#define RGN_XOR 	    3
#define RGN_DIFF	    4
#define RGN_COPY	    5

#define     CopyRgn(hrgnDst, hrgnSrc) \
		CombineRgn(hrgnDst, hrgnSrc, NULL, RGN_COPY)
#define     IntersectRgn(hrgnResult, hrgnA, hrgnB) \
		CombineRgn(hrgnResult, hrgnA, hrgnB, RGN_AND)
#define     SubtractRgn(hrgnResult, hrgnA, hrgnB) \
		CombineRgn(hrgnResult, hrgnA, hrgnB, RGN_DIFF)
#define     UnionRgn(hrgnResult, hrgnA, hrgnB) \
		CombineRgn(hrgnResult, hrgnA, hrgnB, RGN_OR)
#define     XorRgn(hrgnResult, hrgnA, hrgnB) \
		CombineRgn(hrgnResult, hrgnA, hrgnB, RGN_XOR)

BOOL	API EqualRgn(HRGN, HRGN);
int	API OffsetRgn(HRGN, int, int);

int	API GetRgnBox(HRGN, RECT FAR*);

BOOL	API RectInRegion(HRGN, CONST RECT FAR*);
BOOL	API PtInRegion(HRGN, int, int);

/****** Color palette Support ************************************************/

#define PALETTERGB(r,g,b)   (0x02000000 | RGB(r,g,b))
#define PALETTEINDEX(i)     ((DWORD)(0x01000000 | (WORD)(i)))

typedef struct tagPALETTEENTRY
{
    BYTE    peRed;
    BYTE    peGreen;
    BYTE    peBlue;
    BYTE    peFlags;
} PALETTEENTRY;
typedef PALETTEENTRY FAR* LPPALETTEENTRY;

/* Palette entry flags */
#define PC_RESERVED	0x01	/* palette index used for animation */
#define PC_EXPLICIT	0x02	/* palette index is explicit to device */
#define	PC_NOCOLLAPSE	0x04	/* do not match color to system palette */

/* Logical Palette */
typedef struct tagLOGPALETTE
{
    WORD	palVersion;
    WORD	palNumEntries;
    PALETTEENTRY	palPalEntry[1];
} LOGPALETTE;
typedef LOGPALETTE	*PLOGPALETTE;
typedef LOGPALETTE NEAR *NPLOGPALETTE;
typedef LOGPALETTE FAR	*LPLOGPALETTE;

HPALETTE API CreatePalette(CONST LOGPALETTE FAR*);

#ifdef STRICT
#define     DeletePalette(hpal) 	DeleteObject((HGDIOBJ)(HPALETTE)(hpal))
#endif

HPALETTE API SelectPalette(HDC, HPALETTE, BOOL);

WORD	API RealizePalette(HDC);

int	API UpdateColors(HDC);
VOID	API AnimatePalette(HPALETTE, WORD, WORD, CONST PALETTEENTRY FAR*);

WORD	API SetPaletteEntries(HPALETTE,WORD,WORD,CONST PALETTEENTRY FAR*);
WORD	API GetPaletteEntries(HPALETTE,WORD,WORD,PALETTEENTRY FAR*);

WORD	API GetNearestPaletteIndex(HPALETTE, DWORD);

BOOL	API ResizePalette(HPALETTE, WORD);

WORD	API GetSystemPaletteEntries(HDC,WORD,WORD,PALETTEENTRY FAR*);

WORD	API GetSystemPaletteUse(HDC);
WORD	API SetSystemPaletteUse(HDC, WORD);

/* Get/SetSystemPaletteUse() values */
#define	SYSPAL_STATIC	1
#define	SYSPAL_NOSTATIC 2

/* Palette window messages */
#define WM_QUERYNEWPALETTE  0x030F
#define WM_PALETTEISCHANGING 0x0310
#define WM_PALETTECHANGED   0x0311
#define WM_PALETTEGONNACHANGE	WM_PALETTEISCHANGING	/* ;Internal */
#define WM_CHANGEPALETTE	WM_PALETTECHANGED	/* ;Internal */

/* BOOL Cls_OnQueryNewPalette(HWND hwnd); */
#define ON_WM_QUERYNEWPALETTE(fn, hwnd, wParam, lParam) \
    case WM_QUERYNEWPALETTE: return MAKELRESULT((BOOL)(fn)(hwnd), 0)
#define FORWARD_WM_QUERYNEWPALETTE(fn, hwnd) \
    (BOOL)(DWORD)(fn)((hwnd), WM_QUERYNEWPALETTE, 0, 0L)

/* VOID Cls_OnPaletteIsChanging(HWND hwnd, HWND hwndPaletteChange); */
#define ON_WM_PALETTEISCHANGING(fn, hwnd, wParam, lParam) \
    case WM_PALETTEISCHANGING: (fn)((hwnd), (HWND)(wParam)); return 0L
#define FORWARD_WM_PALETTEISCHANGING(fn, hwnd, hwndPaletteChange) \
    (VOID)(fn)((hwnd), WM_PALETTEISCHANGING, (WPARAM)(HWND)(hwndPaletteChange), 0L)

/* VOID Cls_OnPaletteChanged(HWND hwnd, HWND hwndPaletteChange); */
#define ON_WM_PALETTECHANGED(fn, hwnd, wParam, lParam) \
    case WM_PALETTECHANGED: (fn)((hwnd), (HWND)(wParam)); return 0L
#define FORWARD_WM_PALETTECHANGED(fn, hwnd, hwndPaletteChange) \
    (VOID)(fn)((hwnd), WM_PALETTECHANGED, (WPARAM)(HWND)(hwndPaletteChange), 0L)

/****** Clipping support *****************************************************/

int	API SelectClipRgn(HDC, HRGN);
int	API GetClipBox(HDC, RECT FAR*);

int	API IntersectClipRect(HDC, int, int, int, int);
int	API OffsetClipRgn(HDC, int, int);
int	API ExcludeClipRect(HDC, int, int, int, int);

BOOL	API PtVisible(HDC, int, int);
BOOL	API RectVisible(HDC, CONST RECT FAR*);

#ifndef NOWIN31						/* ;Internal */
/* DC hook callback function */				/* ;Internal */
							/* ;Internal */
typedef WORD (API *DCHOOKPROC)(HDC hDC, WORD code, DWORD data, DWORD lParam); /* ;Internal */
							/* ;Internal */
BOOL	API SetDCHook(HDC hDC, DCHOOKPROC lpNewProc, DWORD data);   /* ;Internal */
DWORD	API GetDCHook(HDC hDC, DCHOOKPROC FAR* lplpproc);	   /* ;Internal */
							/* ;Internal */
/* Callback reason code values */			/* ;Internal */
							/* ;Internal */
#define DCHC_INVALIDVISRGN 0x0001			/* ;Internal */
#define DCHC_DELETEDC	   0x0002			/* ;Internal */
							/* ;Internal */
WORD API SetHookFlags(HDC hDC, WORD flags);		/* ;Internal */
							/* ;Internal */
#define DCHF_INVALIDATEVISRGN 0x0001			/* ;Internal */
#define DCHF_VALIDATEVISRGN   0x0002			/* ;Internal */
							/* ;Internal */
#endif	/* NOWIN31 */					/* ;Internal */

/****** General drawing support ********************************************/

DWORD	API MoveTo(HDC, int, int);
DWORD	API GetCurrentPosition(HDC);

BOOL	API LineTo(HDC, int, int);
BOOL	API Polyline(HDC, CONST POINT FAR*, int);

#ifdef STRICT
typedef VOID (FAR PASCAL* LINEDDAPROC)(int, int, LPARAM);
#else
typedef FARPROC LINEDDAPROC;
#endif

VOID	API LineDDA(int, int, int, int, LINEDDAPROC, LPARAM);

BOOL	API Rectangle(HDC, int, int, int, int);
BOOL	API RoundRect(HDC, int, int, int, int, int, int);

BOOL	API Ellipse(HDC, int, int, int, int);
BOOL	API Arc(HDC, int, int, int, int, int, int, int, int);
BOOL	API Chord(HDC, int, int, int, int, int, int, int, int);
BOOL	API Pie(HDC, int, int, int, int, int, int, int, int);

BOOL	API Polygon(HDC, CONST POINT FAR*, int);
BOOL	API PolyPolygon(HDC, CONST POINT FAR*, LPINT, int);

/* PolyFill Modes */
#define ALTERNATE   1
#define WINDING     2

int	API SetPolyFillMode(HDC, int);
int	API GetPolyFillMode(HDC);

BOOL	API FloodFill(HDC, int, int, DWORD);
BOOL	API ExtFloodFill(HDC, int, int, DWORD, WORD);

/* ExtFloodFill style flags */
#define  FLOODFILLBORDER   0
#define  FLOODFILLSURFACE  1

BOOL	API FillRgn(HDC, HRGN, HBRUSH);
BOOL	API FrameRgn(HDC, HRGN, HBRUSH, int, int);
BOOL	API InvertRgn(HDC, HRGN);
BOOL	API PaintRgn(HDC, HRGN);

/* Rectangle output routines */
int	API FillRect(HDC, CONST RECT FAR*, HBRUSH);
int	API FrameRect(HDC, CONST RECT FAR*, HBRUSH);
VOID	API InvertRect(HDC, CONST RECT FAR*);

VOID	API DrawFocusRect(HDC, CONST RECT FAR*);

BOOL	API FastWindowFrame(HDC, CONST RECT FAR*, WORD, WORD, DWORD); /* ;Internal */

/****** Text support ********************************************************/

BOOL	API TextOut(HDC, int, int, LPCSTR, int);
LONG	API TabbedTextOut(HDC, int, int, LPCSTR, int, int, LPINT, int);
BOOL	API ExtTextOut(HDC, int, int, WORD, CONST RECT FAR*, LPCSTR, WORD, LPINT);

#define ETO_GRAYED	0x0001
#define ETO_OPAQUE	0x0002
#define ETO_CLIPPED	0x0004

DWORD	API GetTextExtent(HDC, LPCSTR, int);
DWORD	API GetTabbedTextExtent(HDC, LPCSTR, int, int, LPINT);
#ifndef NOWIN31
DWORD	API GetTextExtentEx(HDC, LPCSTR, int, int, LPINT, LPINT);
#endif	/* NOWIN31 */

/* DrawText() Format Flags */
#ifndef NODRAWTEXT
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
#define DT_VALID	    0x1fff  /* ;Internal: Union of all those above */

int	API DrawText(HDC, LPCSTR, int, RECT FAR*, WORD);
#endif /* NODRAWTEXT */

#ifdef STRICT
typedef BOOL (FAR PASCAL* GRAYSTRINGPROC)(HDC, LPARAM, int);
#else
typedef FARPROC GRAYSTRINGPROC;
#endif

BOOL	API GrayString(HDC, HBRUSH, GRAYSTRINGPROC, LPARAM, int, int, int, int, int);

BOOL	API GetCharWidth(HDC, WORD, WORD, LPINT);

DWORD	API SetTextColor(HDC, DWORD);
DWORD	API GetTextColor(HDC);

DWORD	API SetBkColor(HDC, DWORD);
DWORD	API GetBkColor(HDC);

int	API SetBkMode(HDC, int);
int	API GetBkMode(HDC);

/* Background Modes */
#define TRANSPARENT 1
#define OPAQUE	    2

WORD	API SetTextAlign(HDC, WORD);
WORD	API GetTextAlign(HDC);

/* Text Alignment Options */
#define TA_NOUPDATECP		     0x0000
#define TA_UPDATECP		     0x0001
#define TA_LEFT 		     0x0000
#define TA_RIGHT		     0x0002
#define TA_CENTER		     0x0006
#define TA_TOP			     0x0000
#define TA_BOTTOM		     0x0008
#define TA_BASELINE		     0x0018

int	API SetTextCharacterExtra(HDC, int);
int	API GetTextCharacterExtra(HDC);

int	API SetTextJustification(HDC, int, int);

/****** Font support ********************************************************/
#ifndef NOGDIOBJ
/* Logical Font */
#define LF_FACESIZE	    32
typedef struct tagLOGFONT
{
    int     lfHeight;
    int     lfWidth;
    int     lfEscapement;
    int     lfOrientation;
    int     lfWeight;
    BYTE    lfItalic;
    BYTE    lfUnderline;
    BYTE    lfStrikeOut;
    BYTE    lfCharSet;
    BYTE    lfOutPrecision;
    BYTE    lfClipPrecision;
    BYTE    lfQuality;
    BYTE    lfPitchAndFamily;
    BYTE    lfFaceName[LF_FACESIZE];
} LOGFONT;
typedef LOGFONT 	    *PLOGFONT;
typedef LOGFONT NEAR	    *NPLOGFONT;
typedef LOGFONT FAR	    *LPLOGFONT;

/* weight values */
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

/* CharSet values */
#define ANSI_CHARSET		0
#define SYMBOL_CHARSET		2
#define SHIFTJIS_CHARSET	128
#define OEM_CHARSET		255

/* OutPrecision values */
#define OUT_DEFAULT_PRECIS	0
#define OUT_STRING_PRECIS	1
#define OUT_CHARACTER_PRECIS	2
#define OUT_STROKE_PRECIS	3

/* ClipPrecision values */
#define CLIP_DEFAULT_PRECIS	0
#define CLIP_CHARACTER_PRECIS	1
#define CLIP_STROKE_PRECIS	2

/* Quality values */
#define DEFAULT_QUALITY 	0
#define DRAFT_QUALITY		1
#define PROOF_QUALITY		2

/* PitchAndFamily pitch values */
#define DEFAULT_PITCH		0
#define FIXED_PITCH		1
#define VARIABLE_PITCH		2

/* PitchAndFamily family values */
#define FF_DONTCARE	    (0<<4)  /* Don't care or don't know. */
#define FF_ROMAN	    (1<<4)  /* Variable stroke width, serifed. */
				    /* Times Roman, Century Schoolbook, etc. */
#define FF_SWISS	    (2<<4)  /* Variable stroke width, sans-serifed. */
				    /* Helvetica, Swiss, etc. */
#define FF_MODERN	    (3<<4)  /* Constant stroke width, serifed or sans-serifed. */
				    /* Pica, Elite, Courier, etc. */
#define FF_SCRIPT	    (4<<4)  /* Cursive, etc. */
#define FF_DECORATIVE	    (5<<4)  /* Old English, etc. */

HFONT	API CreateFont(int, int, int, int, int, BYTE, BYTE, BYTE, BYTE, BYTE, BYTE, BYTE, BYTE, LPCSTR);
HFONT	API CreateFontIndirect(CONST LOGFONT FAR*);

#ifdef STRICT
#define     DeleteFont(hfont)	    DeleteObject((HGDIOBJ)(HFONT)(hfont))

#define     SelectFont(hdc, hfont)  ((HFONT)SelectObject((hdc), (HGDIOBJ)(HFONT)(hfont)))

#define     GetStockFont(i)	    ((HFONT)GetStockObject(i))
#endif

/* Stock fonts for use with GetStockObject() */
#define OEM_FIXED_FONT	    10
#define ANSI_FIXED_FONT     11
#define ANSI_VAR_FONT	    12
#define SYSTEM_FONT	    13
#define DEVICE_DEFAULT_FONT 14
#define DEFAULT_PALETTE     15
#define SYSTEM_FIXED_FONT   16


DWORD	API SetMapperFlags(HDC, DWORD);
#define ASPECT_FILTERING	     0x00000001L

int	API AddFontResource(LPCSTR);
BOOL	API RemoveFontResource(LPCSTR);

#define WM_FONTCHANGE	    0x001D

/* VOID Cls_OnFontChange(HWND hwnd); */
#define ON_WM_FONTCHANGE(fn, hwnd, wParam, lParam) \
    case WM_FONTCHANGE: (fn)(hwnd); return 0L
#define FORWARD_WM_FONTCHANGE(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_FONTCHANGE, 0, 0L)

DWORD	API GetAspectRatioFilter(HDC);

int	API GetTextFace(HDC, int, LPSTR);

#endif	/* NOGDIOBJ */

#ifndef NOSCALABLEFONT

/*  GDI scalable font API prototypes and data structures: */

typedef struct _PANOSE	/* panose */
{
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

typedef struct tagTEXTMETRIC
{
    int     tmHeight;
    int     tmAscent;
    int     tmDescent;
    int     tmInternalLeading;
    int     tmExternalLeading;
    int     tmAveCharWidth;
    int     tmMaxCharWidth;
    int     tmWeight;
    BYTE    tmItalic;
    BYTE    tmUnderlined;
    BYTE    tmStruckOut;
    BYTE    tmFirstChar;
    BYTE    tmLastChar;
    BYTE    tmDefaultChar;
    BYTE    tmBreakChar;
    BYTE    tmPitchAndFamily;
    BYTE    tmCharSet;
    int     tmOverhang;
    int     tmDigitizedAspectX;
    int     tmDigitizedAspectY;
} TEXTMETRIC;
typedef TEXTMETRIC	    *PTEXTMETRIC;
typedef TEXTMETRIC NEAR     *NPTEXTMETRIC;
typedef TEXTMETRIC FAR	    *LPTEXTMETRIC;

typedef struct tagNEWTEXTMETRIC
{
    int     tmHeight;
    int     tmAscent;
    int     tmDescent;
    int     tmInternalLeading;
    int     tmExternalLeading;
    int     tmAveCharWidth;
    int     tmMaxCharWidth;
    int     tmWeight;
    BYTE    tmItalic;
    BYTE    tmUnderlined;
    BYTE    tmStruckOut;
    BYTE    tmFirstChar;
    BYTE    tmLastChar;
    BYTE    tmDefaultChar;
    BYTE    tmBreakChar;
    BYTE    tmPitchAndFamily;
    BYTE    tmCharSet;
    int     tmOverhang;
    int     tmDigitizedAspectX;
    int     tmDigitizedAspectY;
    DWORD   ntmFlags;		    /* various flags (fsSelection) */
    WORD    ntmSizeEM;		    /* size of EM */
    WORD    ntmCellHeight;	    /* height of font in notional units */
    WORD    ntmAvgWidth;	    /* average with in notional units */
} NEWTEXTMETRIC;
typedef NEWTEXTMETRIC *PNEWTEXTMETRIC;
typedef NEWTEXTMETRIC NEAR* NPNEWTEXTMETRIC;
typedef NEWTEXTMETRIC FAR* LPNEWTEXTMETRIC;

/* ntmFlags field flags */
#define NTM_REGULAR	0x00000040L
#define NTM_BOLD	0x00000020L
#define NTM_ITALIC	0x00000001L

typedef struct _OUTLINETEXTMETRIC
{
    WORD    otmSize;		    /* size of this structure		    */
    TEXTMETRIC otmTextMetrics;	    /* regular text metrics		    */
    BYTE    otmFiller;		    /* want to be word aligned		    */
    PANOSE  otmPanoseNumber;	    /* Panose number of font		    */
    WORD    otmfsSelection;	    /* B Font selection flags (see #defines)*/
    WORD    otmfsType;		    /* B Type indicators  (see #defines)    */
    WORD    otmsCharSlopeRise;	    /* Slope angle Rise / Run	1 vertical  */
    WORD    otmsCharSlopeRun;	    /*				0 vertical  */
    WORD    otmEMSquare;	    /* N size of EM			    */
    WORD    otmAscent;		    /* D ascent above baseline		    */
    WORD    otmDescent; 	    /* D descent below baseline 	    */
    WORD    otmLineGap; 	    /* D				    */
    WORD    otmCapEmHeight;	    /* D height of upper case M 	    */
    WORD    otmXHeight; 	    /* D height of lower case chars in font */
    RECT    otmrcFontBox;	    /* D Font bounding box		    */
    WORD    otmMacAscent;	    /* D ascent above baseline for Mac	    */
    WORD    otmMacDescent;	    /* D descent below baseline for Mac     */
    WORD    otmMacLineGap;	    /* D				    */
    WORD    otmusMinimumPPEM;	    /* D Minimum point ppem		    */
    POINT   otmptSubscriptSize;     /* D Size of subscript		    */
    POINT   otmptSubscriptOffset;   /* D Offset of subscript		    */
    POINT   otmptSuperscriptSize;   /* D Size of superscript		    */
    POINT   otmptSuperscriptOffset; /* D Offset of superscript		    */
    WORD    otmsStrikeoutSize;	    /* D Strikeout size 		    */
    WORD    otmsStrikeoutPosition;  /* D Strikeout position		    */
    WORD    otmsUnderscoreSize;     /* D Underscore size		    */
    WORD    otmsUnderscorePosition; /* D Underscore position		    */
    PSTR    otmpFamilyName;	    /* offset to family name		    */
    PSTR    otmpFaceName;	    /* offset to face name		    */
    PSTR    otmpStyleName;	    /* offset to Style string		    */
    PSTR    otmpFullName;	    /* offset to full name		    */
} OUTLINETEXTMETRIC;
typedef OUTLINETEXTMETRIC FAR* LPOUTLINETEXTMETRIC;

BOOL	API GetTextMetrics(HDC, LPTEXTMETRIC);
DWORD	API GetOutlineTextMetrics(HDC, WORD, LPOUTLINETEXTMETRIC);

#ifdef STRICT
typedef int (FAR PASCAL* FONTENUMPROC)(LPLOGFONT, LPTEXTMETRIC, int, LPARAM);
#else
typedef FARPROC FONTENUMPROC;
#endif

#ifdef STRICT
int	API EnumFonts(HDC, LPCSTR, FONTENUMPROC, LPARAM);
int	API EnumFontFamilies(HDC, LPCSTR, FONTENUMPROC, LPARAM);
#else
int	API EnumFonts(HDC, LPCSTR, FONTENUMPROC, LPSTR);
int	API EnumFontFamilies(HDC, LPCSTR, FONTENUMPROC, LPSTR);
#endif

/* EnumFonts font type values */
#define RASTER_FONTTYPE     0x0001
#define DEVICE_FONTTYPE     0X0002
#define TRUETYPE_FONTTYPE   0x0004

#endif /* NOTEXTMETRIC */

DWORD	API ConvertOutlineFontFile(LPCSTR, LPCSTR, LPCSTR);
DWORD	API GetFontData(HDC, DWORD, DWORD, VOID FAR*, DWORD);
BOOL	API CreateScalableFontResource(HDC, LPCSTR, LPCSTR, LPCSTR);

typedef struct _GLYPHMETRICS
{
    WORD    gmBlackBoxX;
    WORD    gmBlackBoxY;
    POINT   gmptGlyphOrigin;
    short   gmCellIncX;
    short   gmCellIncY;
} GLYPHMETRICS;
typedef GLYPHMETRICS FAR* LPGLYPHMETRICS;

typedef struct _FIXED
{
    WORD    fract;
    short   value;
} FIXED;

typedef struct _MAT2
{
     FIXED  eM11;
     FIXED  eM12;
     FIXED  eM21;
     FIXED  eM22;
} MAT2;
typedef MAT2 FAR *LPMAT2;

DWORD	API GetGlyphOutline(HDC, WORD, WORD, LPGLYPHMETRICS, DWORD, POINT FAR*, LPMAT2);

typedef WORD FAR *LPFONTDIR;

DWORD	API EngineMakeFontDir(HDC, LPFONTDIR, LPCSTR);

typedef struct _ABC {
    short   abcA;
    WORD    abcB;
    short   abcC;
} ABC;
typedef ABC  FAR *LPABC;

BOOL	API GetCharABCWidths(HDC, WORD, WORD, LPABC);

typedef struct _RASTERIZER_STATUS
{
    short   nSize;
    short   wFlags;
    short   nLanguageID;
} RASTERIZER_STATUS;
typedef RASTERIZER_STATUS FAR *LPRASTERIZER_STATUS;

/* bits defined in wFlags of RASTERIZER_STATUS */
#define TT_AVAILABLE	0x0001
#define TT_ENABLED	0x0002

BOOL	API GetRasterizerCaps(LPRASTERIZER_STATUS, int);

#endif /* NOSCALABLEFONT */

/****** Bitmap support ******************************************************/

#ifndef NOBITMAP
typedef struct tagBITMAP
{
    int     bmType;
    int     bmWidth;
    int     bmHeight;
    int     bmWidthBytes;
    BYTE    bmPlanes;
    BYTE    bmBitsPixel;
    VOID FAR* bmBits;
} BITMAP;
typedef BITMAP		    *PBITMAP;
typedef BITMAP NEAR	    *NPBITMAP;
typedef BITMAP FAR	    *LPBITMAP;

/* Bitmap Header structures */
typedef struct tagRGBTRIPLE
{
    BYTE    rgbtBlue;
    BYTE    rgbtGreen;
    BYTE    rgbtRed;
} RGBTRIPLE;

typedef struct tagRGBQUAD
{
    BYTE    rgbBlue;
    BYTE    rgbGreen;
    BYTE    rgbRed;
    BYTE    rgbReserved;
} RGBQUAD;

/* structures for defining DIBs */
typedef struct tagBITMAPCOREHEADER
{
    DWORD   bcSize;		    /* used to get to color table */
    int     bcWidth;
    int     bcHeight;
    WORD    bcPlanes;
    WORD    bcBitCount;
} BITMAPCOREHEADER;
typedef BITMAPCOREHEADER FAR *LPBITMAPCOREHEADER;
typedef BITMAPCOREHEADER *PBITMAPCOREHEADER;

typedef struct tagBITMAPINFOHEADER
{
    DWORD   biSize;
    LONG    biWidth;
    LONG    biHeight;
    WORD    biPlanes;
    WORD    biBitCount;
    DWORD   biCompression;
    DWORD   biSizeImage;
    LONG    biXPelsPerMeter;
    LONG    biYPelsPerMeter;
    DWORD   biClrUsed;
    DWORD   biClrImportant;
} BITMAPINFOHEADER;
typedef BITMAPINFOHEADER FAR *LPBITMAPINFOHEADER;
typedef BITMAPINFOHEADER *PBITMAPINFOHEADER;

/* constants for the biCompression field */
#define BI_RGB      0L
#define BI_RLE8     1L
#define BI_RLE4     2L

typedef struct tagBITMAPINFO
{
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD	     bmiColors[1];
} BITMAPINFO;
typedef BITMAPINFO FAR *LPBITMAPINFO;
typedef BITMAPINFO *PBITMAPINFO;

typedef struct tagBITMAPCOREINFO
{
    BITMAPCOREHEADER bmciHeader;
    RGBTRIPLE	     bmciColors[1];
} BITMAPCOREINFO;
typedef BITMAPCOREINFO FAR *LPBITMAPCOREINFO;
typedef BITMAPCOREINFO *PBITMAPCOREINFO;

typedef struct tagBITMAPFILEHEADER
{
    WORD    bfType;
    DWORD   bfSize;
    WORD    bfReserved1;
    WORD    bfReserved2;
    DWORD   bfOffBits;
} BITMAPFILEHEADER;
typedef BITMAPFILEHEADER FAR *LPBITMAPFILEHEADER;
typedef BITMAPFILEHEADER *PBITMAPFILEHEADER;

/* Pel Array */ 			    /* ;Internal */
typedef struct tagPELARRAY		    /* ;Internal */
{					    /* ;Internal */
    int     paXCount;			    /* ;Internal */
    int     paYCount;			    /* ;Internal */
    int     paXExt;			    /* ;Internal */
    int     paYExt;			    /* ;Internal */
    BYTE    paRGBs;			    /* ;Internal */
} PELARRAY;				    /* ;Internal */
typedef PELARRAY	    *PPELARRAY;     /* ;Internal */
typedef PELARRAY NEAR	    *NPPELARRAY;    /* ;Internal */
typedef PELARRAY FAR	    *LPPELARRAY;    /* ;Internal */

HBITMAP API CreateBitmap(int, int, BYTE, BYTE, CONST VOID FAR*);
HBITMAP API CreateBitmapIndirect(BITMAP FAR *);
HBITMAP API CreateCompatibleBitmap(HDC, int, int);
HBITMAP API CreateDiscardableBitmap(HDC, int, int);
HBITMAP API CreateDIBitmap(HDC,LPBITMAPINFOHEADER,DWORD,CONST VOID FAR*,LPBITMAPINFO,WORD);

HBITMAP API LoadBitmap(HINSTANCE, LPCSTR);

#ifdef STRICT
#define     DeleteBitmap(hbm)		DeleteObject((HGDIOBJ)(HBITMAP)(hbm))

#define     SelectBitmap(hdc, hbm)	((HBITMAP)SelectObject((hdc), (HGDIOBJ)(HBITMAP)(hbm)))
#endif

/* DIB color table identifiers */
#define	DIB_RGB_COLORS	0	/* color table in RGBTriples */
#define	DIB_PAL_COLORS	1	/* color table in palette indices */

/* constants for CreateDIBitmap */
#define CBM_INIT	0x00000004L	/* initialize bitmap */
#endif	/* NOBITMAP */

#ifndef NORASTEROPS

/* Binary raster ops */
#define R2_BLACK	    1	/* 0	    */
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
#define R2_WHITE	    16	/* 1	    */

/* Ternary raster operations */
#define SRCCOPY 	    0x00CC0020L /* dest = source		   */
#define SRCPAINT	    0x00EE0086L /* dest = source OR dest	   */
#define SRCAND		    0x008800C6L /* dest = source AND dest	   */
#define SRCINVERT	    0x00660046L /* dest = source XOR dest	   */
#define SRCERASE	    0x00440328L /* dest = source AND (NOT dest )   */
#define NOTSRCCOPY	    0x00330008L /* dest = (NOT source)		   */
#define NOTSRCERASE	    0x001100A6L /* dest = (NOT src) AND (NOT dest) */
#define MERGECOPY	    0x00C000CAL /* dest = (source AND pattern)	   */
#define MERGEPAINT	    0x00BB0226L /* dest = (NOT source) OR dest	   */
#define PATCOPY 	    0x00F00021L /* dest = pattern		   */
#define PATPAINT	    0x00FB0A09L /* dest = DPSnoo		   */
#define PATINVERT	    0x005A0049L /* dest = pattern XOR dest	   */
#define DSTINVERT	    0x00550009L /* dest = (NOT dest)		   */
#define BLACKNESS	    0x00000042L /* dest = BLACK 		   */
#define WHITENESS	    0x00FF0062L /* dest = WHITE 		   */

#endif /* NORASTEROPS */

#ifndef NOBITMAP
BOOL	API BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);

BOOL	API PatBlt(HDC, int, int, int, int, DWORD);

BOOL	API StretchBlt(HDC, int, int, int, int, HDC, int, int, int, int, DWORD);
int	API StretchDIBits(HDC, WORD, WORD, WORD, WORD, WORD,
			WORD, WORD, WORD, CONST VOID FAR*, LPBITMAPINFO, WORD, DWORD);

DWORD	API SetPixel(HDC, int, int, DWORD);
DWORD	API GetPixel(HDC, int, int);

/* StretchBlt() Modes */
#define BLACKONWHITE	1
#define WHITEONBLACK	2
#define COLORONCOLOR	3

/* new StretchBlt() Modes (simpler names) */
#define STRETCH_ANDSCANS        1
#define STRETCH_ORSCANS         2
#define STRETCH_DELETESCANS     3

int	API SetStretchBltMode(HDC, int);
int	API GetStretchBltMode(HDC);

DWORD	API SetBitmapDimension(HBITMAP, int, int);
DWORD	API GetBitmapDimension(HBITMAP);

int	API SetROP2(HDC, int);
int	API GetROP2(HDC);

LONG	API SetBitmapBits(HBITMAP, DWORD, CONST VOID FAR*);
LONG	API GetBitmapBits(HBITMAP, LONG, VOID FAR*);

int	API SetDIBits(HDC,HANDLE,WORD,WORD, CONST VOID FAR*,LPBITMAPINFO,WORD);
int	API GetDIBits(HDC,HANDLE,WORD,WORD, VOID FAR*,LPBITMAPINFO,WORD);

int	API SetDIBitsToDevice(HDC,WORD,WORD,WORD,WORD,WORD,WORD,WORD,WORD,
		    VOID FAR*,LPBITMAPINFO,WORD);
#endif	/* NOBITMAP */

/****** Metafile support ****************************************************/

#ifndef NOMETAFILE

DECLARE_HANDLE(HMETAFILE);

HDC	API CreateMetaFile(LPCSTR);
HMETAFILE API CloseMetaFile(HDC);

HMETAFILE API GetMetaFile(LPCSTR);
BOOL	  API DeleteMetaFile(HMETAFILE);
HMETAFILE API CopyMetaFile(HMETAFILE, LPCSTR);

BOOL	API PlayMetaFile(HDC, HMETAFILE);

HGLOBAL API GetMetaFileBits(HMETAFILE);
HGLOBAL API SetMetaFileBits(HMETAFILE);
HGLOBAL API SetMetaFileBitsBetter(HMETAFILE);

/* Clipboard Metafile Picture Structure */
typedef struct tagMETAFILEPICT
{
    int     mm;
    int     xExt;
    int     yExt;
    HMETAFILE hMF;
} METAFILEPICT;
typedef METAFILEPICT FAR* LPMETAFILEPICT;

typedef struct tagMETAHEADER
{
    WORD    mtType;
    WORD    mtHeaderSize;
    WORD    mtVersion;
    DWORD   mtSize;
    WORD    mtNoObjects;
    DWORD   mtMaxRecord;
    WORD    mtNoParameters;
} METAHEADER;

typedef struct tagHANDLETABLE
{
    HGDIOBJ objectHandle[1];
} HANDLETABLE;
typedef HANDLETABLE	    *PHANDLETABLE;
typedef HANDLETABLE FAR     *LPHANDLETABLE;

typedef struct tagMETARECORD
{
    DWORD   rdSize;
    WORD    rdFunction;
    WORD    rdParm[1];
} METARECORD;
typedef METARECORD	    *PMETARECORD;
typedef METARECORD FAR	    *LPMETARECORD;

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

VOID	API PlayMetaFileRecord(HDC, LPHANDLETABLE, LPMETARECORD, WORD);

#ifdef STRICT
typedef int (FAR PASCAL* MFENUMPROC)(HDC, LPHANDLETABLE, LPMETARECORD, int, LPARAM);
#else
typedef FARPROC MFENUMPROC;
#endif

BOOL	API EnumMetaFile(HDC, HLOCAL, MFENUMPROC, LPARAM);

#endif /* NOMETAFILE */

/****** Printing support ****************************************************/

typedef struct
{
    short   cbSize;
    LPCSTR  lpszDocName;
    LPCSTR  lpszOutput;
}   DOCINFO;
typedef DOCINFO FAR* LPDOCINFO;

int	API StartDoc(HDC, LPDOCINFO);
int	API StartPage(HDC);
int	API EndPage(HDC);
int	API EndDoc(HDC);
int	API AbortDoc(HDC);

#ifdef STRICT
typedef BOOL (FAR PASCAL* ABORTPROC)(HDC, int);
#else
typedef FARPROC ABORTPROC;
#endif

int	API SetAbortProc(HDC, ABORTPROC);

HANDLE	API SpoolFile(LPSTR, LPSTR, LPSTR, LPSTR);
long	API QueryJob(HANDLE, short);
short	API QueryAbort(HDC, short);

/* Spooler Error Codes */
#define SP_NOTREPORTED		     0x4000
#define SP_ERROR		     (-1)
#define SP_APPABORT		     (-2)
#define SP_USERABORT		     (-3)
#define SP_OUTOFDISK		     (-4)
#define SP_OUTOFMEMORY		     (-5)

#define PR_JOBSTATUS		     0x0000

#endif   /* NOGDI  */

/* Spooler status notification message */
#define WM_SPOOLERSTATUS	    0x002A

/* VOID Cls_OnSpoolerStatus(HWND hwnd, WORD status, int cJobInQueue); */
#define ON_WM_SPOOLERSTATUS(fn, hwnd, wParam, lParam) \
    case WM_SPOOLERSTATUS: (fn)((hwnd), (WORD)(wParam), (int)LOWORD(lParam)); return 0L
#define FORWARD_WM_SPOOLERSTATUS(fn, hwnd, status, cJobInQueue) \
    (VOID)(fn)((hwnd), WM_SPOOLERSTATUS, (WPARAM)(status), MAKELPARAM((WORD)(cJobInQueue), 0))

#ifndef NOGDI

/******* GDI Escape support *************************************************/

int	API Escape(HDC, int, int, LPCSTR, VOID FAR*);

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

#endif /* NOGDI */

/****** USER typedefs, structures, and functions *****************************/

#ifndef NOUSER

#ifdef WIN_INTERNAL
typedef struct _HWND_ NEAR* HWND;
#else
DECLARE_HANDLE(HWND);
#endif

DECLARE_HANDLE(HMENU);

DECLARE_HANDLE(HICON);
typedef HICON HCURSOR;	    /* HICONs & HCURSORs are polymorphic */

/****** System Metrics *******************************************************/

#ifndef NOSYSMETRICS

int API GetSystemMetrics(int);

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

#ifndef NOWIN31
#define SM_CXDOUBLECLK       36
#define SM_CYDOUBLECLK       37
#define SM_CXICONSPACING     38
#define SM_CYICONSPACING     39
#define SM_MENUDROPALIGNMENT 40
#define SM_PENWINDOWS        41
#endif /* NOWIN31 */

#define SM_MAX		     41 	/* ;Internal */
#define SM_CMETRICS	     42

#endif /* NOSYSMETRICS */

WORD	API GetDoubleClickTime(VOID);
VOID	API SetDoubleClickTime(WORD);

#define WM_DEVMODECHANGE    0x001B
#define WM_TIMECHANGE	    0x001E
#define WM_FILESYSCHANGE    0x0034		/* ;Internal */

/* VOID Cls_OnDevModeChange(HWND hwnd, LPCSTR lpszDeviceName); */
#define ON_WM_DEVMODECHANGE(fn, hwnd, wParam, lParam) \
    case WM_DEVMODECHANGE: (fn)((hwnd), (LPCSTR)(lParam)); return 0L
#define FORWARD_WM_DEVMODECHANGE(fn, hwnd,lpszDeviceName ) \
    (VOID)(fn)((hwnd), WM_DEVMODECHANGE, 0,(LPARAM)(LPCSTR)(lpszDeviceName))

/* VOID Cls_OnTimeChange(HWND hwnd); */
#define ON_WM_TIMECHANGE(fn, hwnd, wParam, lParam) \
    case WM_TIMECHANGE: (fn)(hwnd); return 0L
#define FORWARD_WM_TIMECHANGE(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_TIMECHANGE, 0, 0L)

/****** System Parameters support ********************************************/

#ifndef NOWIN31
#ifndef NOSYSPARAMSINFO

BOOL	API SystemParametersInfo(WORD, WORD, LPVOID, WORD);

#define SPI_GETBEEP		    1
#define SPI_SETBEEP		    2
#define SPI_GETMOUSE		    3
#define SPI_SETMOUSE		    4
#define SPI_GETBORDER		    5
#define SPI_SETBORDER		    6
#define SPI_TIMEOUTS		    7
#define SPI_KANJIMENU		    8	/* ;Internal */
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
#define SPI_GETFASTTASKSWITCH       35
#define SPI_SETFASTTASKSWITCH       36
#define SPI_MAX 		    36	 /* ;Internal */

/* SystemParametersInfo flags */
#define SPIF_UPDATEINIFILE	    0x0001
#define SPIF_SENDWININICHANGE	    0x0002
#define SPIF_VALID		    0x0003  /* ;Internal */

#endif  /* NOSYSPARAMSINFO  */
#endif  /* NOWIN31 */

/****** Rectangle support ****************************************************/

VOID	API SetRect(RECT FAR*, int, int, int, int);
VOID	API SetRectEmpty(RECT FAR*);

VOID	API CopyRect(RECT FAR*, CONST RECT FAR*);

BOOL	API IsRectEmpty(CONST RECT FAR*);

BOOL	API EqualRect(CONST RECT FAR*, CONST RECT FAR*);

BOOL	API IntersectRect(RECT FAR*, CONST RECT FAR*, CONST RECT FAR*);
BOOL	API UnionRect(RECT FAR*, CONST RECT FAR*, CONST RECT FAR*);
BOOL	API SubtractRect(RECT FAR*, CONST RECT FAR*, CONST RECT FAR*);

VOID	API OffsetRect(RECT FAR*, int, int);
VOID	API InflateRect(RECT FAR*, int, int);
#define     InsetRect(lprc, dx, dy)	InflateRect(lprc, -(dx), -(dy))

BOOL	API PtInRect(CONST RECT FAR*, POINT);

/****** Window message support ***********************************************/

WORD API RegisterWindowMessage(LPCSTR);

#define WM_NULL		    0x0000

/* NOTE: All messages below 0x0400 are RESERVED by Windows */
#define WM_USER		    0x0400

#ifndef NOMSG

/* Queued message structure */
typedef struct tagMSG
{
    HWND	hwnd;
    WORD	message;
    WPARAM	wParam;
    LPARAM	lParam;
    DWORD	time;
    POINT	pt;
} MSG;
typedef MSG	 *PMSG;
typedef MSG NEAR *NPMSG;
typedef MSG FAR  *LPMSG;

BOOL	API GetMessage(MSG FAR*, HWND, WORD, WORD);
BOOL	API PeekMessage(MSG FAR*, HWND, WORD, WORD, WORD);

/* PeekMessage() options */
#define PM_NOREMOVE	0x0000
#define PM_REMOVE	0x0001
#define PM_NOYIELD	0x0002
#define PM_VALID	0x0003	     /* ;Internal */

VOID	API WaitMessage(VOID);

DWORD	API GetMessagePos(VOID);
LONG	API GetMessageTime(VOID);
#ifndef NOWIN31
LONG	API GetMessageExtraInfo(VOID);
#endif /* NOWIN31 */

BOOL	API TranslateMessage(CONST MSG FAR*);
LONG	API DispatchMessage(CONST MSG FAR*);

BOOL	API SetMessageQueue(int);

BOOL	API GetInputState(VOID);

#ifndef NOWIN31
DWORD	API GetQueueStatus(WORD flags);

/* GetQueueStatus flags */
#define QS_KEY		0x0001
#define QS_MOUSEMOVE	0x0002
#define QS_MOUSEBUTTON	0x0004
#define QS_MOUSE	(QS_MOUSEMOVE | QS_MOUSEBUTTON)
#define QS_POSTMESSAGE	0x0008
#define QS_TIMER	0x0010
#define QS_PAINT	0x0020
#define QS_SENDMESSAGE	0x0040
#define QS_VALID	0x007f	    /* ;Internal */
#endif	/* NOWIN31 */

#endif   /* NOMSG */

BOOL	API PostMessage(HWND, WORD, WPARAM, LPARAM);
LRESULT API SendMessage(HWND, WORD, WPARAM, LPARAM);

#ifndef NOMSG

BOOL	API PostAppMessage(HTASK, WORD, WPARAM, LPARAM);

VOID	API ReplyMessage(LRESULT);
BOOL	API InSendMessage(VOID);

/* Special HWND value for use with PostMessage() and SendMessage() */
#define HWND_BROADCAST	((HWND)0xffff)

BOOL API CallMsgFilter(CONST MSG FAR*, int);

#define WH_GETMESSAGE	    3

#define WH_CALLWNDPROC	    4

#define WH_MSGFILTER	    (-1)
#define WH_SYSMSGFILTER	    6

/* CallMsgFilter() and WH_SYS/MSGFILTER context codes */
#define MSGF_DIALOGBOX		 0
#define MSGF_MESSAGEBOX 	 1	    /* ;Internal */
#define MSGF_MENU		 2
#define MSGF_MOVE		 3
#define MSGF_SIZE		 4
#define MSGF_SCROLLBAR		 5
#define MSGF_NEXTWINDOW 	 6
#define MSGF_CBTHOSEBAGSUSEDTHIS 7	    /* ;Internal */
#define MSGF_MAX		 7	    /* ;Internal */
#endif /* NOMSG */

/* Standard window messages */
/* PenWindows specific messages */
#define WM_PENWINFIRST	    0x0380
#define WM_PENWINLAST	    0x038F

/* Coalescing messages */
#define WM_COALESCE_FIRST   0x0390
#define WM_COALESCE_LAST    0x039F

/* Reserved message ranges */			/* ;Internal */
#define WM_KANJIFIRST	    0x0280		/* ;Internal */
#define WM_KANJILAST	    0x029F		/* ;Internal */
						/* ;Internal */
						/* ;Internal */
#define WM_INTERNAL_COALESCE_FIRST  0x0390      /* ;Internal */
						/* ;Internal */
						/* ;Internal */
/* The following message range reserved  */     /* ;Internal */
/* for multi-media                       */     /* ;Internal */
#define WM_MM_RESERVED_FIRST 0x03A0             /* ;Internal */
#define WM_MM_RESERVED_LAST  0x03DF             /* ;Internal */
#define WM_INTERNAL_COALESCE_LAST  0x03b0	/* ;Internal */
						/* ;Internal */
#define WM_INTERNAL_DDE_FIRST 0x03E0            /* ;Internal */
#define WM_INTERNAL_DDE_LAST  0x03EF            /* ;Internal */
                                                /* ;Internal */
/* The following message range reserved  */     /* ;Internal */
/* for CBT                               */     /* ;Internal */
#define WM_CBT_RESERVED_FIRST 0x03F0            /* ;Internal */
#define WM_CBT_RESERVED_LAST  0x03FF            /* ;Internal */

#ifndef NOWIN31
/****** Power management ****************************************************/
#define WM_POWER	    0x0048

/* wParam for WM_POWER window message and DRV_POWER driver notification */
#define PWR_OK              1
#define PWR_FAIL            (-1)
#define PWR_SUSPENDREQUEST  1
#define PWR_SUSPENDRESUME   2
#define PWR_CRITIALRESUME   3
#endif	/* NOWIN31 */

/****** Application termination *********************************************/

#define WM_QUERYENDSESSION  0x0011
#define WM_ENDSESSION	    0x0016

/* BOOL Cls_OnQueryEndSession(HWND hwnd); */
#define ON_WM_QUERYENDSESSION(fn, hwnd, wParam, lParam) \
    case WM_QUERYENDSESSION: return MAKELRESULT((BOOL)(fn)(hwnd), 0)
#define FORWARD_WM_QUERYENDSESSION(fn, hwnd) \
    (BOOL)(DWORD)(fn)((hwnd), WM_QUERYENDSESSION, 0, 0L)

/* VOID Cls_OnEndSession(HWND hwnd, BOOL fEnding); */
#define ON_WM_ENDSESSION(fn, hwnd, wParam, lParam) \
    case WM_ENDSESSION: (fn)((hwnd), (BOOL)(wParam)); return 0L
#define FORWARD_WM_ENDSESSION(fn, hwnd, fEnding) \
    (VOID)(fn)((hwnd), WM_ENDSESSION, (WPARAM)(BOOL)(fEnding), 0L)

#define WM_QUIT		    0x0012

VOID	API PostQuitMessage(int);

#define WM_SYSTEMERROR	    0x0017

/****** Window class management *********************************************/

#ifdef STRICT
typedef LRESULT (FAR PASCAL* WNDPROC)(HWND, WORD, WPARAM, LPARAM);
#else
typedef FARPROC WNDPROC;
#endif

typedef struct tagWNDCLASS
{
    WORD	style;
#ifdef STRICT
    WNDPROC	lpfnWndProc;
#else
    LRESULT	(FAR PASCAL* lpfnWndProc)();
#endif
    int 	cbClsExtra;
    int 	cbWndExtra;
    HINSTANCE	hInstance;
    HICON	hIcon;
    HCURSOR	hCursor;
    HBRUSH	hbrBackground;
    LPCSTR	lpszMenuName;
    LPCSTR	lpszClassName;
} WNDCLASS;
typedef WNDCLASS	    *PWNDCLASS;
typedef WNDCLASS NEAR	    *NPWNDCLASS;
typedef WNDCLASS FAR	    *LPWNDCLASS;

ATOM	API RegisterClass(CONST WNDCLASS FAR*);
BOOL	API UnregisterClass(LPCSTR, HINSTANCE);

BOOL	API GetClassInfo(HINSTANCE, LPCSTR, WNDCLASS FAR*);
int	API GetClassName(HWND, LPSTR, int);

#ifndef NOWINSTYLES

/* Class styles */
#define CS_VREDRAW	    0x0001
#define CS_HREDRAW	    0x0002

#define CS_OWNDC	    0x0020
#define CS_CLASSDC	    0x0040
#define CS_PARENTDC	    0x0080

#define CS_SAVEBITS	    0x0800

#define CS_DBLCLKS	    0x0008

#define CS_BYTEALIGNCLIENT  0x1000
#define CS_BYTEALIGNWINDOW  0x2000

#define CS_NOCLOSE	    0x0200

#define CS_KEYCVTWINDOW     0x0004
#define CS_NOKEYCVT	    0x0100

#define CS_GLOBALCLASS	    0x4000
#define CS_VALID	    0x7fef  /* ;Internal */
#endif	/* NOWINSTYLES */

#ifndef NOWINOFFSETS

WORD	API GetClassWord(HWND, int);
WORD	API SetClassWord(HWND, int, WORD);
LONG	API GetClassLong(HWND, int);
LONG	API SetClassLong(HWND, int, LONG);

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

#endif	/* NOWINOFFSETS */

/****** Window creation/destroy *********************************************/

/* Window Styles */
#ifndef NOWINSTYLES

/* Basic window types */
#define WS_OVERLAPPED	    0x00000000L
#define WS_POPUP	    0x80000000L
#define WS_CHILD	    0x40000000L

/* Clipping styles */
#define WS_CLIPSIBLINGS     0x04000000L
#define WS_CLIPCHILDREN     0x02000000L

/* Generic window states */
#define WS_VISIBLE	    0x10000000L
#define WS_DISABLED	    0x08000000L

/* Main window states */
#define WS_MINIMIZE	    0x20000000L
#define WS_MAXIMIZE	    0x01000000L

/* Main window styles */
#define WS_CAPTION	    0x00C00000L     /* WS_BORDER | WS_DLGFRAME	*/
#define WS_BORDER	    0x00800000L
#define WS_DLGFRAME	    0x00400000L
#define WS_VSCROLL	    0x00200000L
#define WS_HSCROLL	    0x00100000L
#define WS_SYSMENU	    0x00080000L
#define WS_THICKFRAME	    0x00040000L
#define WS_MINIMIZEBOX	    0x00020000L
#define WS_MAXIMIZEBOX	    0x00010000L

/* Control window styles */
#define WS_GROUP	    0x00020000L
#define WS_TABSTOP	    0x00010000L

/* Common Window Styles */
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#define WS_POPUPWINDOW	    (WS_POPUP | WS_BORDER | WS_SYSMENU)
#define WS_CHILDWINDOW	    (WS_CHILD)

/* Extended Window Styles */
#define WS_EX_DLGMODALFRAME  0x00000001L
#define WS_EX_DRAGOBJECT     0x00000002L		/* ;Internal */
#define WS_EX_NOPARENTNOTIFY 0x00000004L

#ifndef NOWIN31
#define WS_EX_TOPMOST	     0x00000008L
#define WS_EX_ACCEPTFILES    0x00000010L
#define WS_EX_TRANSPARENT    0x00000020L
#define WS_EX_VALID	     0x0000003fL    /* ;Internal */
#endif /* NOWIN31 */

/* Obsolete style names */
#define WS_TILED	    WS_OVERLAPPED
#define WS_ICONIC	    WS_MINIMIZE
#define WS_SIZEBOX	    WS_THICKFRAME
#define WS_TILEDWINDOW	    WS_OVERLAPPEDWINDOW

#define WS_VALID	    0xffff0000L     /* ;Internal */

#endif /* NOWINSTYLES */

/* Special value for CreateWindow, et al. */
#define HWND_DESKTOP	    ((HWND)NULL)

BOOL	API IsWindow(HWND);

HWND	API CreateWindowEx(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, VOID FAR*);
HWND	API CreateWindow(LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, VOID FAR*);

#define WM_CREATE	    0x0001
#define WM_NCCREATE	    0x0081

/* WM_CREATE/WM_NCCREATE lParam struct */
typedef struct tagCREATESTRUCT
{
    VOID FAR*	lpCreateParams;
    HINSTANCE	hInstance;
    HMENU	hMenu;
    HWND	hwndParent;
    int 	cy;
    int 	cx;
    int 	y;
    int 	x;
    LONG	style;
    LPCSTR	lpszName;
    LPCSTR	lpszClass;
    DWORD	dwExStyle;
} CREATESTRUCT;
typedef CREATESTRUCT FAR    *LPCREATESTRUCT;

/* BOOL Cls_OnCreate(HWND hwnd, CREATESTRUCT FAR* lpCreateStruct) */
#define ON_WM_CREATE(fn, hwnd, wParam, lParam) \
    case WM_CREATE: return ((fn)((hwnd), (CREATESTRUCT FAR*)(lParam)) \
	? 0L : (LRESULT)-1L)
#define FORWARD_WM_CREATE(fn, hwnd, lpCreateStruct) \
    (BOOL)(DWORD)(fn)((hwnd), WM_CREATE, 0, (LPARAM)(CREATESTRUCT FAR*)(lpCreateStruct))

/* BOOL Cls_OnNCCreate(HWND hwnd, CREATESTRUCT FAR* lpCreateStruct) */
#define ON_WM_NCCREATE(fn, hwnd, wParam, lParam) \
    case WM_NCCREATE: return (LRESULT)(DWORD)(BOOL)(fn)((hwnd), (CREATESTRUCT FAR*)(lParam))
#define FORWARD_WM_NCCREATE(fn, hwnd, lpCreateStruct) \
    (BOOL)(DWORD)(fn)((hwnd), WM_NCCREATE, 0, (LPARAM)(CREATESTRUCT FAR*)(lpCreateStruct))

BOOL	API DestroyWindow(HWND);

#define WM_DESTROY	    0x0002
#define WM_NCDESTROY	    0x0082

/* VOID Cls_OnDestroy(HWND hwnd); */
#define ON_WM_DESTROY(fn, hwnd, wParam, lParam) \
    case WM_DESTROY: (fn)(hwnd); return 0L
#define FORWARD_WM_DESTROY(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_DESTROY, 0, 0L)

/* VOID Cls_OnNCDestroy(HWND hwnd); */
#define ON_WM_NCDESTROY(fn, hwnd, wParam, lParam) \
    case WM_NCDESTROY: (fn)(hwnd); return 0L
#define FORWARD_WM_NCDESTROY(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_NCDESTROY, 0, 0L)

/* Basic window attributes */

HTASK	API GetWindowTask(HWND);

#define     GetWindowInstance(hwnd) ((HINSTANCE)GetWindowWord(hwnd, GWW_HINSTANCE))

#define     GetWindowStyle(hwnd)    ((DWORD)GetWindowLong(hwnd, GWL_STYLE))
#define     GetWindowExStyle(hwnd)  ((DWORD)GetWindowLong(hwnd, GWL_EXSTYLE))

#define     GetWindowID(hwnd)	    GetDlgCtrlID(hwnd)

BOOL	API IsChild(HWND, HWND);

HWND	API GetParent(HWND);
HWND	API SetParent(HWND, HWND);

BOOL	API IsWindowVisible(HWND);

BOOL	API ShowWindow(HWND, int);

#define WM_SETVISIBLE	    0x0009		/* ;Internal */

#ifndef NOSHOWWINDOW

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
#define SW_MAX		    9	/* ;Internal */

/* Obsolete ShowWindow() command names */
#define HIDE_WINDOW	    0
#define SHOW_OPENWINDOW     1
#define SHOW_ICONWINDOW     2
#define SHOW_FULLSCREEN     3
#define SHOW_OPENNOACTIVATE 4

#define WM_SHOWWINDOW	    0x0018

/* WM_SHOWWINDOW wParam codes */
#define SW_PARENTCLOSING    1
#define SW_OTHERMAXIMIZED   2
#define SW_PARENTOPENING    3
#define SW_OTHERRESTORED    4

/* Obsolete constant names */
#define SW_OTHERZOOM	    SW_OTHERMAXIMIZED
#define SW_OTHERUNZOOM	    SW_OTHERRESTORED
#endif	/* NOSHOWWINDOW */

/* VOID Cls_OnShowWindow(HWND hwnd, BOOL fShow, WORD status); */
#define ON_WM_SHOWWINDOW(fn, hwnd, wParam, lParam) \
    case WM_SHOWWINDOW: (fn)((hwnd), (BOOL)(wParam), LOWORD(lParam)); return 0L
#define FORWARD_WM_SHOWWINDOW(fn, hwnd, fShow, status) \
    (VOID)(fn)((hwnd), WM_SHOWWINDOW, (WPARAM)(BOOL)(fShow), MAKELPARAM((WORD)(status), 0))

#define WM_SETREDRAW	    0x000B

#define     SetWindowRedraw(hwnd, fRedraw)  \
		    ((VOID)SendMessage(hwnd, WM_SETREDRAW, (WPARAM)(BOOL)(fRedraw), 0L))

/* Enabled state */
BOOL	API EnableWindow(HWND,BOOL);
BOOL	API IsWindowEnabled(HWND);

#define WM_ENABLE	    0x000A

/* VOID Cls_OnEnable(HWND hwnd, BOOL fEnable); */
#define ON_WM_ENABLE(fn, hwnd, wParam, lParam) \
    case WM_ENABLE: (fn)((hwnd), (BOOL)(wParam)); return 0L
#define FORWARD_WM_ENABLE(fn, hwnd, fEnable) \
    (VOID)(fn)((hwnd), WM_ENABLE, (WPARAM)(BOOL)(fEnable), 0L)

/* Window text */
VOID	API SetWindowText(HWND, LPCSTR);
int	API GetWindowText(HWND, LPSTR, int);
int	API GetWindowTextLength(HWND);

#define WM_SETTEXT	    0x000C
#define WM_GETTEXT	    0x000D
#define WM_GETTEXTLENGTH    0x000E

/* VOID Cls_OnSetText(HWND hwnd, LPCSTR lpszText); */
#define ON_WM_SETTEXT(fn, hwnd, wParam, lParam) \
    case WM_SETTEXT: (fn)((hwnd), (LPCSTR)(lParam)); return 0L
#define FORWARD_WM_SETTEXT(fn, hwnd, lpszText) \
    (VOID)(fn)((hwnd), WM_SETTEXT, 0, (LPARAM)(LPCSTR)(lpszText))

/* INT Cls_OnGetText(HWND hwnd, int cchTextMax, LPSTR lpszText) */
#define ON_WM_GETTEXT(fn, hwnd, wParam, lParam) \
    case WM_GETTEXT: return (LRESULT)(DWORD)(int)(fn)((hwnd), (int)(wParam), (LPSTR)(lParam))
#define FORWARD_WM_GETTEXT(fn, hwnd, cchTextMax, lpszText) \
    (int)(DWORD)(fn)((hwnd), WM_GETTEXT, (WPARAM)(int)(cchTextMax), (LPARAM)(LPSTR)(lpszText))

/* INT Cls_OnGetTextLength(HWND hwnd); */
#define ON_WM_GETTEXTLENGTH(fn, hwnd, wParam, lParam) \
    case WM_GETTEXTLENGTH: return (LRESULT)(DWORD)(int)(fn)(hwnd)
#define FORWARD_WM_GETTEXTLENGTH(fn, hwnd) \
    (int)(DWORD)(fn)((hwnd), WM_GETTEXTLENGTH, 0, 0L)

/* Window words */
#ifdef STRICT
WPARAM	API GetWindowWord(HWND, int);
WPARAM	API SetWindowWord(HWND, int, WPARAM);
LPARAM	API GetWindowLong(HWND, int);
LPARAM	API SetWindowLong(HWND, int, LPARAM);
#else
WORD	API GetWindowWord(HWND, int);
WORD	API SetWindowWord(HWND, int, WORD);
LONG	API GetWindowLong(HWND, int);
LONG	API SetWindowLong(HWND, int, LONG);
#endif

/* Window field offsets for GetWindowLong() and GetWindowWord() */
#ifndef NOWINOFFSETS
#define GWL_WNDPROC	    (-4)
#define GWW_HINSTANCE	    (-6)
#define GWW_HWNDPARENT	    (-8)
#define GWW_ID		    (-12)
#define GWL_STYLE	    (-16)
#define GWL_EXSTYLE	    (-20)
#endif /* NOWINOFFSETS */

/****** Window size, position, Z-order, and visibility **********************/

#define CW_USEDEFAULT	    ((int)0x8000)

VOID	API GetClientRect(HWND, RECT FAR*);
VOID	API GetWindowRect(HWND, RECT FAR*);


#ifndef NOWIN31
typedef struct tagWINDOWPLACEMENT
{
  WORD  length;
  WORD  showCmd;
  POINT ptMinPosition;
  POINT ptMaxPosition;
  RECT  rcNormalPosition;
} WINDOWPLACEMENT;
typedef WINDOWPLACEMENT     *PWINDOWPLACEMENT;
typedef WINDOWPLACEMENT FAR *LPWINDOWPLACEMENT;

BOOL    API GetWindowPlacement(HWND, LPWINDOWPLACEMENT);
BOOL    API SetWindowPlacement(HWND, LPWINDOWPLACEMENT);
#endif /* NOWIN31 */


BOOL	API SetWindowPos(HWND, HWND, int, int, int, int, WORD);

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

#define SWP_NOCLIENTSIZE    0x0800  /* Client didn't resize */  /* ;Internal */
#define SWP_NOCLIENTMOVE    0x1000  /* Client didn't move   */  /* ;Internal */
#define SWP_NOSENDCHANGING  0x0400  /* Don't send WM_WINDOWPOSCHANGING */ /* ;Internal */
#define SWP_DEFERDRAWING    0x2000  /* Don't do any drawing or erasing */ /* ;Internal */
								      /* ;Internal */
#define SWP_CHANGEMASK	    (SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | /* ;Internal */ \
			    SWP_FRAMECHANGED |			      /* ;Internal */ \
			    SWP_SHOWWINDOW | SWP_HIDEWINDOW |	      /* ;Internal */ \
			    SWP_NOCLIENTSIZE | SWP_NOCLIENTMOVE)      /* ;Internal */
								      /* ;Internal */
#define SWP_NOCHANGE	    (SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | /* ;Internal */ \
			    SWP_NOCLIENTSIZE | SWP_NOCLIENTMOVE)      /* ;Internal */
#define SWP_VALID	    0x27ff  /* ;Internal */

/* SetWindowPos() hwndInsertAfter field values */
#define HWND_TOP	    ((HWND)NULL)
#define HWND_BOTTOM	    ((HWND)1)
#define HWND_GROUPTOTOP     ((HWND)~0)

#ifndef NODEFERWINDOWPOS

DECLARE_HANDLE(HDWP);

HDWP	API BeginDeferWindowPos(int);
HDWP	API DeferWindowPos(HDWP, HWND, HWND, int, int, int, int, WORD);
BOOL	API EndDeferWindowPos(HDWP);

#endif /* NODEFERWINDOWPOS */

BOOL	API MoveWindow(HWND, int, int, int, int, BOOL);
BOOL	API BringWindowToTop(HWND);

#ifndef NOWIN31

#define WM_WINDOWPOSCHANGING 0x0046
#define WM_WINDOWPOSCHANGED 0x0047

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
#endif /* NOWIN31 */

/* BOOL Cls_OnWindowPosChanging(HWND hwnd, WINDOWPOS FAR* lpwpos); */
#define ON_WM_WINDOWPOSCHANGING(fn, hwnd, wParam, lParam) \
    case WM_WINDOWPOSCHANGING: return (LRESULT)(DWORD)(BOOL)(fn)((hwnd), (WINDOWPOS FAR*)(lParam))
#define FORWARD_WM_WINDOWPOSCHANGING(fn, hwnd, lpwpos) \
    (BOOL)(DWORD)(fn)((hwnd), WM_WINDOWPOSCHANGING, 0, (LPARAM)(WINDOWPOS FAR*)(lpwpos))

/* VOID Cls_OnWindowPosChanged(HWND hwnd, CONST WINDOWPOS FAR* lpwpos); */
#define ON_WM_WINDOWPOSCHANGED(fn, hwnd, wParam, lParam) \
    case WM_WINDOWPOSCHANGED: (fn)((hwnd), (CONST WINDOWPOS FAR*)(lParam)); return 0L
#define FORWARD_WM_WINDOWPOSCHANGED(fn, hwnd, lpwpos) \
    (VOID)(fn)((hwnd), WM_WINDOWPOSCHANGED, 0, (LPARAM)(CONST WINDOWPOS FAR*)(lpwpos))

#define WM_MOVE		    0x0003
#define WM_SIZEWAIT         0x0004      /* ;Internal */
#define WM_SIZE		    0x0005

/* WM_SIZE message wParam values */
#define SIZE_RESTORED	    0
#define SIZE_MINIMIZED	    1
#define SIZE_MAXIMIZED	    2
#define SIZE_MAXSHOW	    3
#define SIZE_MAXHIDE	    4

/* Obsolete constant names */
#define SIZENORMAL	    SIZE_RESTORED
#define SIZEICONIC	    SIZE_MINIMIZED
#define SIZEFULLSCREEN	    SIZE_MAXIMIZED
#define SIZEZOOMSHOW	    SIZE_MAXSHOW
#define SIZEZOOMHIDE	    SIZE_MAXHIDE

/* VOID Cls_OnMove(HWND hwnd, int x, int y); */
#define ON_WM_MOVE(fn, hwnd, wParam, lParam) \
    case WM_MOVE: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam)); return 0L
#define FORWARD_WM_MOVE(fn, hwnd, x, y) \
    (VOID)(fn)((hwnd), WM_MOVE, 0, MAKELPARAM((int)(x), (int)(y)))

/* VOID Cls_OnSize(HWND hwnd, WORD state, int cx, int cy); */
#define ON_WM_SIZE(fn, hwnd, wParam, lParam) \
    case WM_SIZE: (fn)((hwnd), (WORD)(wParam), (int)LOWORD(lParam), (int)HIWORD(lParam)); return 0L
#define FORWARD_WM_SIZE(fn, hwnd, state, cx, cy) \
    (VOID)(fn)((hwnd), WM_SIZE, (WPARAM)(WORD)(state), MAKELPARAM((int)(cx), (int)(cy)))

/****** Window proc implementation & subclassing support *********************/

LRESULT API DefWindowProc(HWND, WORD, WPARAM, LPARAM);

LRESULT API CallWindowProc(WNDPROC, HWND, WORD, WPARAM, LPARAM);

#ifdef STRICT
#define     SubclassWindow(hwnd, lpfn)	\
		((WNDPROC)SetWindowLong((hwnd), GWL_WNDPROC, (LPARAM)(WNDPROC)(lpfn)))
#else
#define     SubclassWindow(hwnd, lpfn)	\
		((WNDPROC)SetWindowLong((hwnd), GWL_WNDPROC, (LONG)(WNDPROC)(lpfn)))
#endif

/****** Main window support **************************************************/

VOID	API AdjustWindowRect(RECT FAR*, LONG, BOOL);
VOID	API AdjustWindowRectEx(RECT FAR*, LONG, BOOL, DWORD);

#define WM_QUERYOPEN	    0x0013
#define WM_CLOSE	    0x0010

/* VOID Cls_OnClose(HWND hwnd); */
#define ON_WM_CLOSE(fn, hwnd, wParam, lParam) \
    case WM_CLOSE: (fn)(hwnd); return 0L
#define FORWARD_WM_CLOSE(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_CLOSE, 0, 0L)

/* BOOL Cls_OnQueryOpen(HWND hwnd); */
#define ON_WM_QUERYOPEN(fn, hwnd, wParam, lParam) \
    case WM_QUERYOPEN: return MAKELRESULT((BOOL)(fn)(hwnd), 0)
#define FORWARD_WM_QUERYOPEN(fn, hwnd) \
    (BOOL)(DWORD)(fn)((hwnd), WM_QUERYOPEN, 0, 0L)

#define     IsMinimized(hwnd)	IsIconic(hwnd)
#define     IsMaximized(hwnd)	IsZoomed(hwnd)
#define     IsRestored(hwnd)	((GetWindowLong(hwnd, GWL_STYLE) & (WS_MINIMIZED | WS_MAXIMIZED)) == 0L)

/* Struct pointed to by WM_GETMINMAXINFO lParam */
typedef struct tagMINMAXINFO
{
    POINT ptReserved;
    POINT ptMaxSize;
    POINT ptMaxPosition;
    POINT ptMinTrackSize;
    POINT ptMaxTrackSize;
} MINMAXINFO;
#define WM_GETMINMAXINFO    0x0024

/* VOID Cls_OnGetMinMaxInfo(HWND hwnd, MINMAXINFO FAR* lpMinMaxInfo); */
#define ON_WM_GETMINMAXINFO(fn, hwnd, wParam, lParam) \
    case WM_GETMINMAXINFO: (fn)((hwnd), (MINMAXINFO FAR*)(lParam)); return 0L;
#define DefOnGetMinMaxInfo(hwnd, lpMinMaxInfo)	((VOID)DefWindowProc((hwnd), WM_GETMINMAXINFO, 0, (LPARAM)(MINMAXINFO FAR*)(lpMinMaxInfo)))
#define FORWARD_WM_GETMINMAXINFO(fn, hwnd, lpMinMaxInfo) \
    (VOID)(fn)((hwnd), WM_GETMINMAXINFO, 0, (LPARAM)(MINMAXINFO FAR*)(lpMinMaxInfo))

#define WM_ENTERSIZEMOVE    0x0231		/* ;Internal */
#define WM_EXITSIZEMOVE     0x0232		/* ;Internal */
#define WM_ISACTIVEICON     0x0035		/* ;Internal */
#define WM_UNUSED0036       0x0036		/* ;Internal */
#define WM_TESTING	    0x0040		/* ;Internal */

BOOL	API FlashWindow(HWND, BOOL);

VOID	API ShowOwnedPopups(HWND, BOOL);

/* Obsolete functions */
BOOL	API OpenIcon(HWND);
VOID	API CloseWindow(HWND);
BOOL	API AnyPopup(VOID);
BOOL	API IsIconic(HWND);
BOOL	API IsZoomed(HWND);

/****** Window coordinate mapping and hit-testing ***************************/

VOID	API ClientToScreen(HWND, POINT FAR*);
VOID	API ScreenToClient(HWND, POINT FAR*);

#ifndef NOWIN31
VOID	API MapWindowPoints(HWND hwndFrom, HWND hwndTo, POINT FAR* lppt, WORD cpt);
#define     MapWindowRect(hwndFrom, hwndTo, lprc) \
		    MapWindowPoints(hwndFrom, hwndTo, (POINT FAR*)&lprc, 2)
#endif	/* NOWIN31 */

HWND	API WindowFromPoint(POINT);
HWND	API ChildWindowFromPoint(HWND, POINT);

/****** Window query and enumeration ****************************************/

HWND	API GetDesktopWindow(VOID);

HWND	API FindWindow(LPCSTR, LPCSTR);

#ifdef STRICT
typedef BOOL (FAR PASCAL* WNDENUMPROC)(HWND, LPARAM);
#else
typedef FARPROC WNDENUMPROC;
#endif

BOOL	API EnumWindows(WNDENUMPROC, LPARAM);
BOOL	API EnumChildWindows(HWND, WNDENUMPROC, LPARAM);
BOOL	API EnumTaskWindows(HTASK, WNDENUMPROC, LPARAM);

HWND	API GetTopWindow(HWND);

HWND	API GetWindow(HWND, WORD);
HWND	API GetNextWindow(HWND, WORD);

/* GetWindow() constants */
#define GW_HWNDFIRST	0
#define GW_HWNDLAST	1
#define GW_HWNDNEXT	2
#define GW_HWNDPREV	3
#define GW_OWNER	4
#define GW_CHILD	5
#define GW_MAX		5	/* ;Internal */

#define GetWindowOwner(hwnd)	GetWindow(hwnd, GW_OWNER)
#define SetWindowOwner(hwnd)	SetWindowWord(hwnd, GWW_HWNDPARENT, (WPARAM)(hwnd))

#define GetFirstChild(hwnd)	GetTopWindow(hwnd)
#define GetFirstSibling(hwnd)	GetWindow(hwnd, GW_HWNDFIRST)
#define GetLastSibling(hwnd)	GetWindow(hwnd, GW_HWNDLAST)
#define GetNextSibling(hwnd)	GetWindow(hwnd, GW_HWNDNEXT)
#define GetPrevSibling(hwnd)	GetWindow(hwnd, GW_HWNDPREV)

HWND	API GetNextQueueWindow(HWND, int); /* ;Internal */

/****** Window property support *********************************************/

BOOL	API SetProp(HWND, LPCSTR, HANDLE);
HANDLE	API GetProp(HWND, LPCSTR);
HANDLE	API RemoveProp(HWND, LPCSTR);

#ifdef STRICT
typedef BOOL (PASCAL FAR* PROPENUMPROC)(HWND, LPCSTR, HANDLE);
#else
typedef FARPROC PROPENUMPROC;
#endif

int	API EnumProps(HWND, PROPENUMPROC);

/****** Window drawing support **********************************************/

HDC	API GetDC(HWND);
int	API ReleaseDC(HWND, HDC);

HDC	API GetWindowDC(HWND);

#ifndef NOWIN31
HDC	API GetDCEx(register HWND hwnd, HRGN hrgnClip, DWORD flags);

#define DCX_WINDOW	    0x00000001L
#define DCX_CACHE	    0x00000002L
#define DCX_NORESETATTRS    0x00000004L
#define DCX_CLIPCHILDREN    0x00000008L
#define DCX_CLIPSIBLINGS    0x00000010L
#define DCX_PARENTCLIP	    0x00000020L

#define DCX_EXCLUDERGN	    0x00000040L
#define DCX_INTERSECTRGN    0x00000080L

#define DCX_EXCLUDEUPDATE   0x00000100L /* ;Internal (for now) */
#define DCX_INTERSECTUPDATE 0x00000200L /* ;Internal (for now) */

#define DCX_LOCKWINDOWUPDATE 0x00000400L

#define DCX_INVALID	    0x00000800L /* ;Internal */
#define DCX_INUSE	    0x00001000L /* ;Internal */
#define DCX_SAVEDRGNINVALID 0x00002000L /* ;Internal */

#define DCX_USESTYLE	    0x00010000L
#define DCX_NEEDFONT	    0x00020000L /* ;Internal */
#define DCX_NODELETERGN     0x00040000L /* ;Internal */
#define DCX_NOCLIPCHILDREN  0x00080000L /* ;Internal */
#define DCX_NORECOMPUTE     0x00100000L
#define DCX_VALIDATE	    0x00200000L

#define DCX_MATCHMASK		(DCX_WINDOW | DCX_CACHE |		  /* ;Internal */ \
				 DCX_CLIPCHILDREN | DCX_CLIPSIBLINGS |	  /* ;Internal */ \
				 DCX_NORESETATTRS | DCX_LOCKWINDOWUPDATE  /* ;Internal */ \
				)					  /* ;Internal */
#define DCX_VALID	    0x003147ffL /* ;Internal */
#endif	/* NOWIN31 */

/****** Window repainting ***************************************************/

#define WM_PAINT	    0x000F
#define WM_ERASEBKGND	    0x0014
#define WM_PAINTICON	    0x0026		/* ;Internal */
#define WM_ICONERASEBKGND   0x0027		/* ;Internal */
#define WM_SYNCPAINT	    0x0088		/* ;Internal */
#define WM_SYNCTASK         0x0089	        /* ;Internal */

/* VOID Cls_OnPaint(HWND hwnd); */
#define ON_WM_PAINT(fn, hwnd, wParam, lParam) \
    case WM_PAINT: (fn)(hwnd); return 0L
#define FORWARD_WM_PAINT(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_PAINT, 0, 0L)

/* BOOL Cls_OnEraseBkgnd(HWND hwnd, HDC hdc); */
#define ON_WM_ERASEBKGND(fn, hwnd, wParam, lParam) \
    case WM_ERASEBKGND: return (LRESULT)(DWORD)(BOOL)(fn)((hwnd), (HDC)(wParam))
#define FORWARD_WM_ERASEBKGND(fn, hwnd, hdc) \
   (BOOL)(DWORD)(fn)((hwnd), WM_ERASEBKGND, (WPARAM)(HDC)(hdc), 0L)

/* BeginPaint() return structure */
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

HDC	API BeginPaint(HWND, PAINTSTRUCT FAR*);
VOID	API EndPaint(HWND, CONST PAINTSTRUCT FAR*);

VOID	API UpdateWindow(HWND);

int	API ExcludeUpdateRgn(HDC, HWND);

#ifndef NOWIN31
BOOL	API LockWindowUpdate(HWND hwndLock);
#endif

BOOL	API GetUpdateRect(HWND, RECT FAR*, BOOL);
int	API GetUpdateRgn(HWND, HRGN, BOOL);

VOID	API InvalidateRect(HWND, CONST RECT FAR*, BOOL);
VOID	API ValidateRect(HWND, CONST RECT FAR*);

VOID	API InvalidateRgn(HWND, HRGN, BOOL);
VOID	API ValidateRgn(HWND, HRGN);

#ifndef NOWIN31
BOOL	API RedrawWindow(HWND hwnd, CONST RECT FAR* lprcUpdate, HRGN hrgnUpdate, WORD flags);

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

#define RDW_FRAME		0x0400	/* Set WFSENDNCPAINT   */	/* ;Internal */
#define RDW_NOFRAME		0x0800	/* Clear WFSENDNCPAINT */	/* ;Internal */
									/* ;Internal */
#define RDW_REDRAWWINDOW	0x1000	/* Called from RedrawWindow()*/ /* ;Internal */
#define RDW_SUBTRACTSELF	0x2000	/* Subtract self from hrgn   */	/* ;Internal */
									/* ;Internal */
#define RDW_COPYRGN		0x4000	/* Copy the passed-in region */	/* ;Internal */
									/* ;Internal */
#define RDW_VALIDMASK		(RDW_INVALIDATE | RDW_INTERNALPAINT |	/* ;Internal */ \
				RDW_ERASE | RDW_VALIDATE |		/* ;Internal */ \
				RDW_NOINTERNALPAINT | RDW_NOERASE |	/* ;Internal */ \
				RDW_NOCHILDREN | RDW_ALLCHILDREN |	/* ;Internal */ \
				RDW_UPDATENOW | RDW_ERASENOW | RDW_COPYRGN) /* ;Internal */
#define RDW_VALID		0x03ff	/* ;Internal */

#endif /* NOWIN31 */

/****** Window scrolling ****************************************************/

VOID	API ScrollWindow(HWND, int, int, CONST RECT FAR*, CONST RECT FAR*);
BOOL	API ScrollDC(HDC, int, int, CONST RECT FAR*, CONST RECT FAR*, HRGN, RECT FAR*);

#ifndef NOWIN31

int	API ScrollWindowEx(HWND hwnd, int dx, int dy,
		CONST RECT FAR* prcScroll, CONST RECT FAR* prcClip,
		HRGN hrgnUpdate, RECT FAR* prcUpdate, WORD flags);

#define SW_SCROLLCHILDREN   0x0001  /* Scroll children within *lprcScroll. */
#define SW_INVALIDATE	    0x0002  /* Invalidate after scrolling */
#define SW_ERASE	    0x0004  /* If SW_INVALIDATE, don't send WM_ERASEBACKGROUND */

#define SW_SCROLLWINDOW     0x8000  /* Called from ScrollWindow() */  /* ;Internal */
#define SW_VALID	    0x8007  /* ;Internal */

#endif /* NOWIN31 */

/****** Non-client window area management ************************************/

#define WM_NCPAINT	    0x0085

/* VOID Cls_OnNCPaint(HWND hwnd, HRGN hrgn); */
#define ON_WM_NCPAINT(fn, hwnd, wParam, lParam) \
    case WM_NCPAINT: (fn)((hwnd), (HRGN)(wParam)); return 0L
#define FORWARD_WM_NCPAINT(fn, hwnd, hrgn) \
    (VOID)(fn)((hwnd), WM_NCPAINT, (WPARAM)(HRGN)(hrgn), 0L)

#define WM_NCCALCSIZE	    0x0083

/* WORD Cls_OnNCCalcSize(HWND hwnd, BOOL fCalcValidRects, NCCALCSIZE_PARAMS FAR* lpcsp) */
#define ON_WM_NCCALCSIZE(fn, hwnd, wParam, lParam) \
    case WM_NCCALCSIZE: return (LRESULT)(DWORD)(WORD)(fn)((hwnd), (BOOL)(wParam), (NCCALCSIZE_PARAMS FAR*)(lParam))
#define FORWARD_WM_NCCALCSIZE(fn, hwnd, fCalcValidRects, lpcsp) \
    (WORD)(DWORD)(fn)((hwnd), WM_NCCALCSIZE, (WPARAM)(fCalcValidRects), (LPARAM)(NCCALCSIZE_PARAMS FAR*)(lpcsp))

#ifndef NOWIN31
/* WM_NCCALCSIZE return flags */
#define WVR_ALIGNTOP	    0x0010
#define WVR_ALIGNLEFT	    0x0020
#define WVR_ALIGNBOTTOM     0x0040
#define WVR_ALIGNRIGHT	    0x0080
#define WVR_HREDRAW	    0x0100
#define WVR_VREDRAW	    0x0200
#define WVR_REDRAW	    (WVR_HREDRAW | WVR_VREDRAW)
#define WVR_VALIDRECTS	    0x0400

#define WVR_MINVALID	    WVR_ALIGNTOP	/* ;Internal */
#define WVR_MAXVALID	    WVR_VALIDRECTS	/* ;Internal */

/* WM_NCCALCSIZE parameter structure */
typedef struct tagNCCALCSIZE_PARAMS
{
    RECT	   rgrc[3];
    WINDOWPOS FAR* lppos;
} NCCALCSIZE_PARAMS;
#else	/* NOWIN31 */
typedef struct tagNCCALCSIZE_PARAMS
{
    RECT    rgrc[2];
} NCCALCSIZE_PARAMS;
#endif	/* NOWIN31 */
typedef NCCALCSIZE_PARAMS FAR* LPNCCALCSIZE_PARAMS;

#define WM_NCHITTEST	    0x0084

/* WORD Cls_OnNCHitTest(HWND hwnd, int x, int y); */
#define ON_WM_NCHITTEST(fn, hwnd, wParam, lParam) \
    case WM_NCHITTEST: return (LRESULT)(DWORD)(WORD)(fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam))
#define FORWARD_WM_NCHITTEST(fn, hwnd, x, y) \
    (WORD)(DWORD)(fn)((hwnd), WM_NCHITTEST, 0, MAKELPARAM((int)(x), (int)(y)))

/* WM_NCHITTEST return codes */
#define HTERROR 	    (-2)
#define HTTRANSPARENT	    (-1)
#define HTNOWHERE	    0
#define HTCLIENT	    1
#define HTCAPTION	    2
#define HTSYSMENU	    3
#define HTSIZE		    4
#define HTMENU		    5
#define HTHSCROLL	    6
#define HTVSCROLL	    7
#define HTMINBUTTON	    8
#define HTMAXBUTTON	    9
#define HTLEFT		    10
#define HTRIGHT 	    11
#define HTTOP		    12
#define HTTOPLEFT	    13
#define HTTOPRIGHT	    14
#define HTBOTTOM	    15
#define HTBOTTOMLEFT	    16
#define HTBOTTOMRIGHT	    17
#define HTBORDER	    18
#define HTGROWBOX	    HTSIZE
#define HTREDUCE	    HTMINBUTTON
#define HTZOOM		    HTMAXBUTTON
#define HTSIZEFIRST	    HTLEFT		/* ;Internal */
#define HTSIZELAST	    HTBOTTOMRIGHT	/* ;Internal */

/****** Drag-and-drop support ***********************************************/

#define WM_DROPOBJECT	    0x022A		/* ;Internal */
#define WM_QUERYDROPOBJECT  0x022B		/* ;Internal */
#define WM_BEGINDRAG	    0x022C		/* ;Internal */
#define WM_DRAGLOOP	    0x022D		/* ;Internal */
#define WM_DRAGSELECT	    0x022E		/* ;Internal */
#define WM_DRAGMOVE	    0x022F		/* ;Internal */
#define WM_QUERYDRAGICON    0x0037
#define WM_DROPFILES	    0x0233

/* HICON Cls_OnQueryDragIcon(HWND hwnd); */
#define ON_WM_QUERYDRAGICON(fn, hwnd, wParam, lParam) \
    case WM_QUERYDRAGICON: return (LRESULT)(DWORD)(WORD)(fn)(hwnd)
#define FORWARD_WM_QUERYDRAGICON(fn, hwnd) \
    (HICON)(DWORD)(fn)((hwnd), WM_QUERYDRAGICON, 0, 0L)

/****** Window activation ***************************************************/

HWND	API SetActiveWindow(HWND);
HWND	API GetActiveWindow(VOID);

HWND	API GetLastActivePopup(HWND);

/* WM_ACTIVATE state values */
#define WA_INACTIVE	    0
#define WA_ACTIVE	    1
#define WA_CLICKACTIVE	    2

#define WM_ACTIVATE	    0x0006
#define WM_ACTIVATEAPP	    0x001C
#define WM_NCACTIVATE	    0x0086

/* VOID Cls_OnActivate(HWND hwnd, WORD state, HWND hwndActDeact, BOOL fMinimized); */
#define ON_WM_ACTIVATE(fn, hwnd, wParam, lParam) \
    case WM_ACTIVATE: (fn)((hwnd), (WORD)(wParam), (HWND)LOWORD(lParam), (BOOL)HIWORD(lParam)); return 0L
#define FORWARD_WM_ACTIVATE(fn, hwnd, state, hwndActDeact, fMinimized) \
    (VOID)(fn)((hwnd), WM_ACTIVATE, (WPARAM)(WORD)(state), MAKELPARAM((WORD)(HWND)(hwndActDeact), (WORD)(BOOL)(fMinimized)))

/* VOID Cls_OnActivateApp(HWND hwnd, BOOL fActivate, HTASK htaskActDeact); */
#define ON_WM_ACTIVATEAPP(fn, hwnd, wParam, lParam) \
    case WM_ACTIVATEAPP: (fn)((hwnd), (BOOL)(wParam), (HTASK)LOWORD(lParam)); return 0L
#define FORWARD_WM_ACTIVATEAPP(fn, hwnd, fActivate, htaskActDeact) \
    (VOID)(fn)((hwnd), WM_ACTIVATEAPP, (WPARAM)(BOOL)(fActivate), MAKELPARAM((htaskActDeact),0))

/* BOOL Cls_OnNCActivate(HWND hwnd, BOOL fActive, HWND hwndActDeact, BOOL fMinimized); */
#define ON_WM_NCACTIVATE(fn, hwnd, wParam, lParam) \
    case WM_NCACTIVATE: return (LRESULT)(DWORD)(BOOL)(fn)((hwnd), (BOOL)(wParam), (HWND)LOWORD(lParam), (BOOL)HIWORD(lParam))
#define FORWARD_WM_NCACTIVATE(fn, hwnd, fActive, hwndActDeact, fMinimized) \
    (BOOL)(DWORD)(fn)((hwnd), WM_NCACTIVATE, (WPARAM)(BOOL)(fActive), MAKELPARAM((WORD)(HWND)(hwndActDeact), (WORD)(BOOL)(fMinimized)))

/****** Keyboard input support **********************************************/

HWND	API SetFocus(HWND);
HWND	API GetFocus(VOID);

int	API GetKeyState(int);
int	API GetAsyncKeyState(int);

VOID	API GetKeyboardState(BYTE FAR *);
VOID	API SetKeyboardState(BYTE FAR *);

#define WM_SETFOCUS	    0x0007
#define WM_KILLFOCUS	    0x0008

/* VOID Cls_OnSetFocus(HWND hwnd, HWND hwndOldFocus) */
#define ON_WM_SETFOCUS(fn, hwnd, wParam, lParam) \
    case WM_SETFOCUS: (fn)((hwnd), (HWND)(wParam)); return 0L
#define FORWARD_WM_SETFOCUS(fn, hwnd, hwndOldFocus) \
    (VOID)(fn)((hwnd), WM_SETFOCUS, (WPARAM)(HWND)(hwndOldFocus), 0L)

/* VOID Cls_OnKillFocus(HWND hwnd, HWND hwndNewFocus); */
#define ON_WM_KILLFOCUS(fn, hwnd, wParam, lParam) \
    case WM_KILLFOCUS: (fn)((hwnd), (HWND)(wParam)); return 0L
#define FORWARD_WM_KILLFOCUS(fn, hwnd, hwndNewFocus) \
    (VOID)(fn)((hwnd), WM_KILLFOCUS, (WPARAM)(HWND)(hwndNewFocus), 0L)

#define WM_KEYDOWN	    0x0100
#define WM_KEYUP	    0x0101

#define WM_CHAR		    0x0102
#define WM_DEADCHAR	    0x0103

#define WM_SYSKEYDOWN	    0x0104
#define WM_SYSKEYUP	    0x0105

#define WM_SYSCHAR	    0x0106
#define WM_SYSDEADCHAR	    0x0107

#define WM_YOMICHAR	    0x0108		/* ;Internal */
#define WM_CONVERTREQUEST   0x010A		/* ;Internal */
#define WM_CONVERTRESULT    0x010B		/* ;Internal */

/* Keyboard message range */
#define WM_KEYFIRST	    0x0100
#define WM_KEYLAST	    0x0108

/* VOID Cls_OnKey(HWND hwnd, WORD vk, BOOL fDown, int cRepeat, WORD flags); */
#define ON_WM_KEYDOWN(fn, hwnd, wParam, lParam) \
    case WM_KEYDOWN: (fn)((hwnd), (WORD)(wParam), TRUE, (int)LOWORD(lParam), (WORD)HIWORD(lParam)); return 0L
#define FORWARD_WM_KEYDOWN(fn, hwnd, vk, cRepeat, flags) \
    (VOID)(fn)((hwnd), WM_KEYDOWN, (WPARAM)(WORD)(vk), MAKELPARAM((WORD)(cRepeat), (WORD)(flags)))

/* VOID Cls_OnKey(HWND hwnd, WORD vk, BOOL fDown, int cRepeat, WORD flags); */
#define ON_WM_KEYUP(fn, hwnd, wParam, lParam) \
    case WM_KEYUP: (fn)((hwnd), (WORD)(wParam), FALSE, (int)LOWORD(lParam), (WORD)HIWORD(lParam)); return 0L
#define FORWARD_WM_KEYUP(fn, hwnd, vk, cRepeat, flags) \
    (VOID)(fn)((hwnd), WM_KEYUP, (WPARAM)(WORD)(vk), MAKELPARAM((WORD)(cRepeat), (WORD)(flags)))

/* VOID Cls_OnChar(HWND hwnd, WORD ch, int cRepeat); */
#define ON_WM_CHAR(fn, hwnd, wParam, lParam) \
    case WM_CHAR: (fn)((hwnd), (WORD)(wParam), (int)LOWORD(lParam)); return 0L
#define FORWARD_WM_CHAR(fn, hwnd, ch, cRepeat) \
    (VOID)(fn)((hwnd), WM_CHAR, (WPARAM)(WORD)(ch), MAKELPARAM((WORD)(cRepeat),0))

/* VOID Cls_OnDeadChar(HWND hwnd, WORD ch, int cRepeat); */
#define ON_WM_DEADCHAR(fn, hwnd, wParam, lParam) \
    case WM_DEADCHAR: (fn)((hwnd), (WORD)(wParam), (int)LOWORD(lParam)); return 0L
#define FORWARD_WM_DEADCHAR(fn, hwnd, ch, cRepeat) \
    (VOID)(fn)((hwnd), WM_DEADCHAR, (WPARAM)(WORD)(ch), MAKELPARAM((WORD)(cRepeat),0))

/* VOID Cls_OnSysKey(HWND hwnd, WORD vk, BOOL fDown, int cRepeat, WORD flags); */
#define ON_WM_SYSKEYDOWN(fn, hwnd, wParam, lParam) \
    case WM_SYSKEYDOWN: (fn)((hwnd), (WORD)(wParam), TRUE, (int)LOWORD(lParam), (WORD)HIWORD(lParam)); return 0L
#define FORWARD_WM_SYSKEYDOWN(fn, hwnd, vk, cRepeat, flags) \
    (VOID)(fn)((hwnd), WM_SYSKEYDOWN, (WPARAM)(WORD)(vk), MAKELPARAM((WORD)(cRepeat), (WORD)(flags)))

/* VOID Cls_OnSysKey(HWND hwnd, WORD vk, BOOL fDown, int cRepeat, WORD flags); */
#define ON_WM_SYSKEYUP(fn, hwnd, wParam, lParam) \
    case WM_SYSKEYUP: (fn)((hwnd), (WORD)(wParam), FALSE, (int)LOWORD(lParam), (WORD)HIWORD(lParam)); return 0L
#define FORWARD_WM_SYSKEYUP(fn, hwnd, vk, cRepeat, flags) \
    (VOID)(fn)((hwnd), WM_SYSKEYUP, (WPARAM)(WORD)(vk), MAKELPARAM((WORD)(cRepeat), (WORD)(flags)))

/* VOID Cls_OnSysChar(HWND hwnd, WORD ch, int cRepeat); */
#define ON_WM_SYSCHAR(fn, hwnd, wParam, lParam) \
    case WM_SYSCHAR: (fn)((hwnd), (WORD)(wParam), (int)LOWORD(lParam)); return 0L
#define FORWARD_WM_SYSCHAR(fn, hwnd, ch, cRepeat) \
    (VOID)(fn)((hwnd), WM_SYSCHAR, (WPARAM)(WORD)(ch), MAKELPARAM((WORD)(cRepeat), 0))

/* VOID Cls_OnSysDeadChar(HWND hwnd, WORD ch, int cRepeat); */
#define ON_WM_SYSDEADCHAR(fn, hwnd, wParam, lParam) \
    case WM_SYSDEADCHAR: (fn)((hwnd), (WORD)(wParam), (int)LOWORD(lParam)); return 0L
#define FORWARD_WM_SYSDEADCHAR(fn, hwnd, ch, cRepeat) \
    (VOID)(fn)((hwnd), WM_SYSDEADCHAR, (WPARAM)(WORD)(ch), MAKELPARAM((WORD)(cRepeat), 0))

/* WM_KEYUP/DOWN/CHAR HIWORD(lParam) flags */
#define KF_EXTENDED	    0x0100
#define KF_DLGMODE	    0x0800
#define KF_MENUMODE	    0x1000
#define KF_ALTDOWN	    0x2000
#define KF_REPEAT	    0x4000
#define KF_UP		    0x8000

/* Virtual key codes */
#ifndef NOVIRTUALKEYCODES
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
#define VK_INSERT	    0x2D
#define VK_DELETE	    0x2E
#define VK_HELP 	    0x2F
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
#define VK_F17		    0x80
#define VK_F18		    0x81
#define VK_F19		    0x82
#define VK_F20		    0x83
#define VK_F21		    0x84
#define VK_F22		    0x85
#define VK_F23		    0x86
#define VK_F24		    0x87
#define VK_NUMLOCK	    0x90
#define VK_SCROLL           0x91

/* VK_A thru VK_Z are the same as their ASCII equivalents: 'A' thru 'Z' */
/* VK_0 thru VK_9 are the same as their ASCII equivalents: '0' thru '0' */

#endif /* NOVIRTUALKEYCODES */

BOOL API IsTwoByteCharPrefix(char);	 /* ;Internal */

/* SetWindowsHook() keyboard hook */
#define WH_KEYBOARD	    2

/****** Mouse input support *************************************************/

HWND	API SetCapture(HWND);
VOID	API ReleaseCapture(VOID);
HWND	API GetCapture(VOID);

BOOL	API SwapMouseButton(BOOL);

#define     IsLButtonDown()	(GetKeyState(VK_LBUTTON) < 0)
#define     IsRButtonDown()	(GetKeyState(VK_RBUTTON) < 0)
#define     IsMButtonDown()	(GetKeyState(VK_MBUTTON) < 0)

/* Mouse input messages */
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

/* Mouse input message range */
#define WM_MOUSEFIRST	    0x0200
#define WM_MOUSELAST	    0x0209

/* VOID Cls_OnMouseMove(HWND hwnd, int x, int y, WORD keyFlags); */
#define ON_WM_MOUSEMOVE(fn, hwnd, wParam, lParam) \
    case WM_MOUSEMOVE: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_MOUSEMOVE(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_MOUSEMOVE, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnLButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD keyFlags); */
#define ON_WM_LBUTTONDOWN(fn, hwnd, wParam, lParam) \
    case WM_LBUTTONDOWN: (fn)((hwnd), FALSE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_LBUTTONDOWN(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_LBUTTONDOWN, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnLButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD keyFlags); */
#define ON_WM_LBUTTONDBLCLK(fn, hwnd, wParam, lParam) \
    case WM_LBUTTONDBLCLK: (fn)((hwnd), TRUE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_LBUTTONDBLCLK(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_LBUTTONDBLCLK, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnLButtonUp(HWND hwnd, int x, int y, WORD keyFlags); */
#define ON_WM_LBUTTONUP(fn, hwnd, wParam, lParam) \
    case WM_LBUTTONUP: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_LBUTTONUP(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_LBUTTONUP, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnRButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD keyFlags); */
#define ON_WM_RBUTTONDOWN(fn, hwnd, wParam, lParam) \
    case WM_RBUTTONDOWN: (fn)((hwnd), FALSE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_RBUTTONDOWN(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_RBUTTONDOWN, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnRButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD keyFlags); */
#define ON_WM_RBUTTONDBLCLK(fn, hwnd, wParam, lParam) \
    case WM_RBUTTONDBLCLK: (fn)((hwnd), TRUE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_RBUTTONDBLCLK(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_RBUTTONDBLCLK, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnRButtonUp(HWND hwnd, int x, int y, WORD flags); */
#define ON_WM_RBUTTONUP(fn, hwnd, wParam, lParam) \
    case WM_RBUTTONUP: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_RBUTTONUP(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_RBUTTONUP, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnMButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD keyFlags); */
#define ON_WM_MBUTTONDOWN(fn, hwnd, wParam, lParam) \
    case WM_MBUTTONDOWN: (fn)((hwnd), FALSE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_MBUTTONDOWN(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_MBUTTONDOWN, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnMButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD keyFlags); */
#define ON_WM_MBUTTONDBLCLK(fn, hwnd, wParam, lParam) \
    case WM_MBUTTONDBLCLK: (fn)((hwnd), TRUE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_MBUTTONDBLCLK(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_MBUTTONDBLCLK, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* VOID Cls_OnMButtonUp(HWND hwnd, int x, int y, WORD flags); */
#define ON_WM_MBUTTONUP(fn, hwnd, wParam, lParam) \
    case WM_MBUTTONUP: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_MBUTTONUP(fn, hwnd, x, y, keyFlags) \
    (VOID)(fn)((hwnd), WM_MBUTTONUP, (WPARAM)(WORD)(keyFlags), MAKELPARAM((x), (y)))

/* Mouse message wParam key states */
#ifndef NOKEYSTATES
#define MK_LBUTTON	    0x0001
#define MK_RBUTTON	    0x0002
#define MK_SHIFT	    0x0004
#define MK_CONTROL	    0x0008
#define MK_MBUTTON	    0x0010
#endif /* NOKEYSTATES */

/* Non-client mouse messages */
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

/* VOID Cls_OnNCMouseMove(HWND hwnd, int x, int y, WORD codeHitTest); */
#define ON_WM_NCMOUSEMOVE(fn, hwnd, wParam, lParam) \
    case WM_NCMOUSEMOVE: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCMOUSEMOVE(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCMOUSEMOVE, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)))

/* VOID Cls_OnNCLButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD codeHitTest); */
#define ON_WM_NCLBUTTONDOWN(fn, hwnd, wParam, lParam) \
    case WM_NCLBUTTONDOWN: (fn)((hwnd), FALSE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCLBUTTONDOWN(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCLBUTTONDOWN, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)))

/* VOID Cls_OnNCLButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD codeHitTest); */
#define ON_WM_NCLBUTTONDBLCLK(fn, hwnd, wParam, lParam) \
    case WM_NCLBUTTONDBLCLK: (fn)((hwnd), TRUE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCLBUTTONDBLCLK(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCLBUTTONDBLCLK, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)))

/* VOID Cls_OnNCLButtonUp(HWND hwnd, int x, int y, WORD codeHitTest); */
#define ON_WM_NCLBUTTONUP(fn, hwnd, wParam, lParam) \
    case WM_NCLBUTTONUP: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCLBUTTONUP(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCLBUTTONUP, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)) )

/* VOID Cls_OnNCRButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD codeHitTest); */
#define ON_WM_NCRBUTTONDOWN(fn, hwnd, wParam, lParam) \
    case WM_NCRBUTTONDOWN: (fn)((hwnd), FALSE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCRBUTTONDOWN(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCRBUTTONDOWN, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)) )

/* VOID Cls_OnNCRButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD codeHitTest); */
#define ON_WM_NCRBUTTONDBLCLK(fn, hwnd, wParam, lParam) \
    case WM_NCRBUTTONDBLCLK: (fn)((hwnd), TRUE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCRBUTTONDBLCLK(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCRBUTTONDBLCLK, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)) )

/* VOID Cls_OnNCRButtonUp(HWND hwnd, int x, int y, WORD codeHitTest); */
#define ON_WM_NCRBUTTONUP(fn, hwnd, wParam, lParam) \
    case WM_NCRBUTTONUP: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCRBUTTONUP(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCRBUTTONUP, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)) )

/* VOID Cls_OnNCMButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD codeHitTest); */
#define ON_WM_NCMBUTTONDOWN(fn, hwnd, wParam, lParam) \
    case WM_NCMBUTTONDOWN: (fn)((hwnd), FALSE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCMBUTTONDOWN(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCMBUTTONDOWN, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)) )

/* VOID Cls_OnNCMButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, WORD codeHitTest); */
#define ON_WM_NCMBUTTONDBLCLK(fn, hwnd, wParam, lParam) \
    case WM_NCMBUTTONDBLCLK: (fn)((hwnd), TRUE, (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCMBUTTONDBLCLK(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCMBUTTONDBLCLK, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)) )

/* VOID Cls_OnNCMButtonUp(HWND hwnd, int x, int y, WORD codeHitTest); */
#define ON_WM_NCMBUTTONUP(fn, hwnd, wParam, lParam) \
    case WM_NCMBUTTONUP: (fn)((hwnd), (int)LOWORD(lParam), (int)HIWORD(lParam), (WORD)(wParam)); return 0L
#define FORWARD_WM_NCMBUTTONUP(fn, hwnd, x, y, codeHitTest) \
    (VOID)(fn)((hwnd), WM_NCMBUTTONUP, (WPARAM)(WORD)(codeHitTest), MAKELPARAM((x), (y)) )

/* Mouse click activation support */
#define WM_MOUSEACTIVATE    0x0021

/* int Cls_OnMouseActivate(HWND hwnd, HWND hwndTopLevel, WORD codeHitTest, WORD msg); */
#define ON_WM_MOUSEACTIVATE(fn, hwnd, wParam, lParam) \
    case WM_MOUSEACTIVATE: return (LRESULT)(DWORD)(int)(fn)((hwnd), (HWND)(wParam), (WORD)LOWORD(lParam), (WORD)HIWORD(lParam))
#define FORWARD_WM_MOUSEACTIVATE(fn, hwnd, hwndTopLevel, codeHitTest, msg) \
    (int)(DWORD)(fn)((hwnd), WM_MOUSEACTIVATE, (WPARAM)(HWND)(hwndTopLevel), MAKELPARAM((codeHitTest), (msg)))

/* WM_MOUSEACTIVATE return codes */
#define MA_ACTIVATE	    1
#define MA_ACTIVATEANDEAT   2
#define MA_NOACTIVATE	    3
#ifndef NOWIN31
#define MA_NOACTIVATEANDEAT 4
#endif /* NOWIN31 */

/* SetWindowsHook() mouse hook */
#ifndef NOWH
#define WH_MOUSE	    7

typedef struct tagMOUSEHOOKSTRUCT
{
    POINT   pt;
    HWND    hwnd;
    WORD    wHitTestCode;
    DWORD   dwExtraInfo;
} MOUSEHOOKSTRUCT;
typedef MOUSEHOOKSTRUCT  FAR *LPMOUSEHOOKSTRUCT;
#endif	/* NOWH */

/****** Mode control ********************************************************/

#define WM_CANCELMODE	    0x001F

/****** System modal window support *****************************************/

HWND	API GetSysModalWindow(VOID);
HWND	API SetSysModalWindow(HWND);

/****** Timer support *******************************************************/

#ifdef STRICT
typedef VOID (FAR PASCAL* TIMERPROC)(HWND, WORD, WORD, DWORD);
#else
typedef FARPROC TIMERPROC;
#endif

WORD	API SetTimer(HWND, WORD, WORD, TIMERPROC);

BOOL	API KillTimer(HWND, WORD);

#define WM_TIMER	    0x0113
#define WM_SYSTIMER	    0x0118		/* ;Internal */

/* VOID Cls_OnTimer(HWND hwnd, WORD id); */
#define ON_WM_TIMER(fn, hwnd, wParam, lParam) \
    case WM_TIMER: (fn)((hwnd), (WORD)(wParam)); return 0L
#define FORWARD_WM_TIMER(fn, hwnd, id) \
    (VOID)(fn)((hwnd), WM_TIMER, (WPARAM)(WORD)(id), 0L)

/****** Accelerator support *************************************************/

DECLARE_HANDLE(HACCEL);

HACCEL	API LoadAccelerators(HINSTANCE, LPCSTR);

#ifndef NOMSG
int	API TranslateAccelerator(HWND, HACCEL, MSG FAR*);
#endif

/****** Menu support ********************************************************/

#ifndef NOMENUS

/* Menu template header */
typedef struct 
{
    WORD    versionNumber;
    WORD    offset;
} MENUITEMTEMPLATEHEADER;

/* Menu template item struct */
typedef struct
{
    WORD    mtOption;
    WORD    mtID;
    LPSTR   mtString;
} MENUITEMTEMPLATE;

#ifndef NOWIN31
BOOL	API IsMenu(HMENU);
#endif /* NOWIN31 */

HMENU	API CreateMenu(VOID);
HMENU	API CreatePopupMenu(VOID);
HMENU	API LoadMenu(HINSTANCE, LPCSTR);
#ifdef STRICT
HMENU	API LoadMenuIndirect(CONST MENUITEMTEMPLATEHEADER FAR*);
#else
HMENU	API LoadMenuIndirect(CONST char FAR*);
#endif

BOOL	API DestroyMenu(HMENU);

HMENU	API GetMenu(HWND);
BOOL	API SetMenu(HWND, HMENU);

HMENU	API GetSystemMenu(HWND, BOOL);
BOOL	API SetSystemMenu(HWND, HMENU);    /* ;Internal */

VOID	API DrawMenuBar(HWND);

BOOL	API HiliteMenuItem(HWND, HMENU, WORD, WORD);

BOOL	API InsertMenu(HMENU, WORD, WORD, WORD, LPCSTR);
BOOL	API AppendMenu(HMENU, WORD, WORD, LPCSTR);
BOOL	API ModifyMenu(HMENU, WORD, WORD, WORD, LPCSTR);
BOOL	API RemoveMenu(HMENU, WORD, WORD);
BOOL	API DeleteMenu(HMENU, WORD, WORD);

BOOL	API ChangeMenu(HMENU, WORD, LPCSTR, WORD, WORD);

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

#define MF_VALID	    0x4fff  /* ;Internal */
#define MF_CHANGE_VALID     0x5fff  /* ;Internal */

#define MF_END		    0x0080   /* ;Internal */

BOOL	API EnableMenuItem(HMENU, WORD, WORD);
BOOL	API CheckMenuItem(HMENU, WORD, WORD);

HMENU	API GetSubMenu(HMENU, int);

WORD	API GetMenuItemCount(HMENU);
WORD	API GetMenuItemID(HMENU, int);

int	API GetMenuString(HMENU, WORD, LPSTR, int, WORD);
WORD	API GetMenuState(HMENU, WORD, WORD);

BOOL	API SetMenuItemBitmaps(HMENU, WORD, WORD, HBITMAP, HBITMAP);
DWORD	API GetMenuCheckMarkDimensions(VOID);

BOOL	API TrackPopupMenu(HMENU, WORD, int, int, int, HWND, CONST RECT FAR*);

/* Flags for TrackPopupMenu */
#define TPM_LEFTBUTTON  0x0000
#ifndef NOWIN31
#define TPM_RIGHTBUTTON 0x0002
#define TPM_LEFTALIGN   0x0000
#define TPM_CENTERALIGN 0x0004
#define TPM_RIGHTALIGN  0x0008
#define TPM_VALID	0x000f	/* ;Internal */
#endif /* NOWIN31 */

#endif  /* NOMENUS */

/* Menu messages */
#define WM_INITMENU	    0x0116
#define WM_INITMENUPOPUP    0x0117

/* VOID Cls_OnInitMenu(HWND hwnd, HMENU hMenu); */
#define ON_WM_INITMENU(fn, hwnd, wParam, lParam) \
    case WM_INITMENU: (fn)((hwnd), (HMENU)(wParam)); return 0L
#define FORWARD_WM_INITMENU(fn, hwnd, hMenu) \
    (VOID)(fn)((hwnd), WM_INITMENU, (WPARAM)(HMENU)(hMenu), 0L)

/* VOID Cls_OnInitMenuPopup(HWND hwnd, HMENU hMenu, int item, BOOL fSystemMenu); */
#define ON_WM_INITMENUPOPUP(fn, hwnd, wParam, lParam) \
    case WM_INITMENUPOPUP: (fn)((hwnd), (HMENU)(wParam), (int)LOWORD(lParam), (BOOL)HIWORD(lParam)); return 0L
#define FORWARD_WM_INITMENUPOPUP(fn, hwnd, hMenu, item, fSystemMenu) \
    (VOID)(fn)((hwnd), WM_INITMENUPOPUP, (WPARAM)(HMENU)(hMenu), MAKELPARAM((item),(fSystemMenu)))

#ifndef NOMENUS

#define WM_MENUSELECT	    0x011F
#define WM_MENUCHAR	    0x0120
#define WM_ENTERMENULOOP    0x0211		/* ;Internal */
#define WM_EXITMENULOOP     0x0212		/* ;Internal */
#define WM_NEXTMENU         0x0213		/* ;Internal */

/* VOID Cls_OnMenuSelect(HWND hwnd, HMENU hmenu, int item, HMENU hmenuPopup, WORD flags); */
#define ON_WM_MENUSELECT(fn, hwnd, wParam, lParam) \
    case WM_MENUSELECT: (fn)((hwnd), (HMENU)HIWORD(lParam), (LOWORD(lParam) & MF_POPUP) ? 0 : (int)(wParam), \
			    (LOWORD(lParam) & MF_POPUP) ? (HMENU)(wParam) : NULL, LOWORD(lParam))
#define FORWARD_WM_MENUSELECT(fn, hwnd, hmenu, item, hmenuPopup, flags) \
    (VOID)(fn)((hwnd), WM_MENUSELECT, ((flags) & MF_POPUP) ? (WPARAM)(HMENU)(hmenuPopup) : (WPARAM)(int)(item), MAKELPARAM((flags), (hmenu)))

/* DWORD Cls_OnMenuChar(HWND hwnd, WORD ch, WORD flags, HMENU hmenu); */
#define ON_WM_MENUCHAR(fn, hwnd, wParam, lParam) \
    case WM_MENUCHAR: return (LRESULT)(DWORD)(fn)((hwnd), (WORD)(wParam), LOWORD(lParam), (HMENU)HIWORD(lParam));
#define FORWARD_WM_MENUCHAR(fn, hwnd, ch, flags, hmenu) \
    (DWORD)(fn)((hwnd), WM_MENUCHAR, (WPARAM)(WORD)(ch), MAKELPARAM((flags), (WORD)(hmenu)))

#endif /* NOMENUS */

/* Menu and control command messages */
#define WM_COMMAND	    0x0111

/* VOID Cls_OnCommand(HWND hwnd, int id, HWND hwndCtl, WORD codeNotify); */
#define ON_WM_COMMAND(fn, hwnd, wParam, lParam) \
    case WM_COMMAND: (fn)((hwnd), (int)(wParam), (HWND)LOWORD(lParam), (WORD)HIWORD(lParam)); return 0L
#define FORWARD_WM_COMMAND(fn, hwnd, id, hwndCtl, codeNotify) \
    (VOID)(fn)((hwnd), WM_COMMAND, (WPARAM)(int)(id), MAKELPARAM((WORD)(hwndCtl), (codeNotify)))

/****** Scroll bar support **************************************************/

#ifndef NOSCROLL

#define WM_HSCROLL	    0x0114
#define WM_VSCROLL	    0x0115

/* VOID Cls_OnHScroll(HWND hwnd, HWND hwndCtl, WORD code, int pos); */
#define ON_WM_HSCROLL(fn, hwnd, wParam, lParam) \
    case WM_HSCROLL: (fn)((hwnd), (HWND)HIWORD(lParam), (WORD)(wParam), (int)LOWORD(lParam)); return 0L
#define FORWARD_WM_HSCROLL(fn, hwnd, hwndCtl, code, pos) \
    (VOID)(fn)((hwnd), WM_HSCROLL, (WPARAM)(WORD)(code), MAKELPARAM((pos), (WORD)(hwndCtl)))

/* VOID Cls_OnVScroll(HWND hwnd, HWND hwndCtl, WORD code,  int pos); */
#define ON_WM_VSCROLL(fn, hwnd, wParam, lParam) \
    case WM_VSCROLL: (fn)((hwnd), (HWND)HIWORD(lParam), (WORD)(wParam),  (int)LOWORD(lParam)); return 0L
#define FORWARD_WM_VSCROLL(fn, hwnd, hwndCtl, code, pos) \
    (VOID)(fn)((hwnd), WM_VSCROLL, (WPARAM)(WORD)(code), MAKELPARAM((pos), (hwndCtl)))

/* WM_H/VSCROLL commands */
#define SB_LINEUP	    0
#define SB_LINELEFT	    0
#define SB_LINEDOWN	    1
#define SB_LINERIGHT	    1
#define SB_PAGEUP	    2
#define SB_PAGELEFT	    2
#define SB_PAGEDOWN	    3
#define SB_PAGERIGHT	    3
#define SB_THUMBPOSITION    4
#define SB_THUMBTRACK	    5
#define SB_TOP		    6
#define SB_LEFT 	    6
#define SB_BOTTOM	    7
#define SB_RIGHT	    7
#define SB_ENDSCROLL	    8
#define SB_MSGCMD_MAX	    8	    /* ;Internal */

/* Scroll bar selection constants */
#define SB_HORZ		    0
#define SB_VERT		    1
#define SB_CTL		    2
#define SB_BOTH		    3
#define SB_MAX		    3	    /* ;Internal */

int	API SetScrollPos(HWND, int, int, BOOL);
int	API GetScrollPos(HWND, int);
VOID	API SetScrollRange(HWND, int, int, int, BOOL);
VOID	API GetScrollRange(HWND, int, int FAR*, int FAR*);
VOID	API ShowScrollBar(HWND, int, BOOL);
BOOL	API EnableScrollBar(HWND, int, WORD);

/* EnableScrollBar() flags */
#define ESB_ENABLE_BOTH     0
#define ESB_DISABLE_LTUP    1
#define ESB_DISABLE_RTDN    2
#define ESB_DISABLE_BOTH    3
#define ESB_MAX 	    3	    /* ;Internal */
#define SB_DISABLE_MASK 	ESB_DISABLE_BOTH    /* ;Internal */

#endif

/******* Clipboard manager **************************************************/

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
#define CF_RIFF             11
#define CF_WAVE             12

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

/* Clipboard Manager Functions */
BOOL	API OpenClipboard(HWND);
BOOL	API CloseClipboard(VOID);
BOOL	API EmptyClipboard(VOID);

#ifndef NOWIN31
HWND	API GetOpenClipboardWindow(VOID);
#endif /* NOWIN31 */

HWND	API GetClipboardOwner(VOID);

HWND	API SetClipboardViewer(HWND);
HWND	API GetClipboardViewer(VOID);

HANDLE	API SetClipboardData(WORD, HANDLE);
HANDLE	API GetClipboardData(WORD);

BOOL	API IsClipboardFormatAvailable(WORD);
int	API GetPriorityClipboardFormat(WORD  FAR *, int);

WORD	API RegisterClipboardFormat(LPCSTR);
int	API CountClipboardFormats(VOID);
WORD	API EnumClipboardFormats(WORD);
int	API GetClipboardFormatName(WORD, LPSTR, int);

BOOL	API ChangeClipboardChain(HWND, HWND);

/* Clipboard command messages */
#define WM_CUT		    0x0300
#define WM_COPY		    0x0301
#define WM_PASTE	    0x0302
#define WM_CLEAR	    0x0303
#define WM_UNDO		    0x0304

/* VOID Cls_OnCut(HWND hwnd); */
#define ON_WM_CUT(fn, hwnd, wParam, lParam) \
    case WM_CUT: (fn)(hwnd); return 0L
#define FORWARD_WM_CUT(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_CUT, 0, 0L)

/* VOID Cls_OnCopy(HWND hwnd); */
#define ON_WM_COPY(fn, hwnd, wParam, lParam) \
    case WM_COPY: (fn)(hwnd); return 0L
#define FORWARD_WM_COPY(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_COPY, 0, 0L)

/* VOID Cls_OnPaste(HWND hwnd); */
#define ON_WM_PASTE(fn, hwnd, wParam, lParam) \
    case WM_PASTE: (fn)(hwnd); return 0L
#define FORWARD_WM_PASTE(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_PASTE, 0, 0L)

/* VOID Cls_OnClear(HWND hwnd); */
#define ON_WM_CLEAR(fn, hwnd, wParam, lParam) \
    case WM_CLEAR: (fn)(hwnd); return 0L
#define FORWARD_WM_CLEAR(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_CLEAR, 0, 0L)

/* VOID Cls_OnUndo(HWND hwnd); */
#define ON_WM_UNDO(fn, hwnd, wParam, lParam) \
    case WM_UNDO: (fn)(hwnd); return 0L
#define FORWARD_WM_UNDO(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_UNDO, 0, 0L)

/* Clipboard owner messages */
#define WM_RENDERFORMAT	    0x0305
#define WM_RENDERALLFORMATS 0x0306
#define WM_DESTROYCLIPBOARD 0x0307

/* HANDLE Cls_OnRenderFormat(HWND hwnd, WORD fmt); */
#define ON_WM_RENDERFORMAT(fn, hwnd, wParam, lParam) \
    case WM_RENDERFORMAT: return (LRESULT)(DWORD)(WORD)(HANDLE)(fn)((hwnd), (WORD)(wParam))
#define FORWARD_WM_RENDERFORMAT(fn, hwnd, fmt) \
    (HANDLE)(DWORD)(fn)((hwnd), WM_RENDERFORMAT, (WPARAM)(WORD)(fmt), 0L)

/* VOID Cls_OnRenderAllFormats(HWND hwnd); */
#define ON_WM_RENDERALLFORMATS(fn, hwnd, wParam, lParam) \
    case WM_RENDERALLFORMATS: (fn)(hwnd); return 0L
#define FORWARD_WM_RENDERALLFORMATS(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_RENDERALLFORMATS, 0, 0L)

/* VOID Cls_OnDestroyClipboard(HWND hwnd); */
#define ON_WM_DESTROYCLIPBOARD(fn, hwnd, wParam, lParam) \
    case WM_DESTROYCLIPBOARD: (fn)(hwnd); return 0L
#define FORWARD_WM_DESTROYCLIPBOARD(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_DESTROYCLIPBOARD, 0, 0L)

/* Clipboard viewer messages */
#define WM_DRAWCLIPBOARD    0x0308
#define WM_PAINTCLIPBOARD   0x0309
#define WM_SIZECLIPBOARD    0x030B
#define WM_VSCROLLCLIPBOARD 0x030A
#define WM_HSCROLLCLIPBOARD 0x030E
#define WM_ASKCBFORMATNAME  0x030C
#define WM_CHANGECBCHAIN    0x030D

/* VOID Cls_OnDrawClipboard(HWND hwnd); */
#define ON_WM_DRAWCLIPBOARD(fn, hwnd, wParam, lParam) \
    case WM_DRAWCLIPBOARD: (fn)(hwnd); return 0L
#define FORWARD_WM_DRAWCLIPBOARD(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_DRAWCLIPBOARD, 0, 0L)

/* VOID Cls_OnPaintClipboard(HWND hwnd, HWND hwndCBViewer, CONST PAINTSTRUCT FAR* lpPaintStruct) */
#define ON_WM_PAINTCLIPBOARD(fn, hwnd, wParam, lParam) \
    case WM_PAINTCLIPBOARD: (fn)((hwnd), (HWND)(wParam), (CONST PAINTSTRUCT FAR*)GlobalLock((HGLOBAL)LOWORD(lParam))); return 0L
#define FORWARD_WM_PAINTCLIPBOARD(fn, hwnd, hwndCBViewer, lpPaintStruct) \
    (VOID)(fn)((hwnd), WM_PAINTCLIPBOARD, (WPARAM)(HWND)(hwndCBViewer), (LPARAM)(lpPaintStruct))

/* VOID Cls_OnSizeClipboard(HWND hwnd, HWND hwndCBViewer, CONST RECT FAR* lprc); */
#define ON_WM_SIZECLIPBOARD(fn, hwnd, wParam, lParam) \
    case WM_SIZECLIPBOARD: (fn)((hwnd), (HWND)(wParam), (CONST RECT FAR*)GlobalLock((HGLOBAL)LOWORD(lParam))); return 0L
#define FORWARD_WM_SIZECLIPBOARD(fn, hwnd, hwndCBViewer, lprc) \
    (VOID)(fn)((hwnd), WM_SIZECLIPBOARD, (WPARAM)(HWND)(hwndCBViewer), (LPARAM)(lprc))

/* VOID Cls_OnVScrollClipboard(HWND hwnd, HWND hwndCBViewer, WORD code, int pos); */
#define ON_WM_VSCROLLCLIPBOARD(fn, hwnd, wParam, lParam) \
    case WM_VSCROLLCLIPBOARD: (fn)((hwnd), (HWND)(wParam), LOWORD(lParam), (int)HIWORD(lParam)); return 0L
#define FORWARD_WM_VSCROLLCLIPBOARD(fn, hwnd, hwndCBViewer, code, pos) \
    (VOID)(fn)((hwnd), WM_VSCROLLCLIPBOARD, (WPARAM)(HWND)(hwndCBViewer), MAKELPARAM((code), (pos)))

/* VOID Cls_OnHScrollClipboard(HWND hwnd, HWND hwndCBViewer, WORD code, int pos); */
#define ON_WM_HSCROLLCLIPBOARD(fn, hwnd, wParam, lParam) \
    case WM_HSCROLLCLIPBOARD: (fn)((hwnd), (HWND)(wParam), LOWORD(lParam), (int)HIWORD(lParam)); return 0L
#define FORWARD_WM_HSCROLLCLIPBOARD(fn, hwnd, hwndCBViewer, code, pos) \
    (VOID)(fn)((hwnd), WM_HSCROLLCLIPBOARD, (WPARAM)(HWND)(hwndCBViewer), MAKELPARAM((code), (pos)))

/* VOID Cls_OnAskCBFormatName(HWND hwnd, int cchMax, LPSTR rgchName); */
#define ON_WM_ASKCBFORMATNAME(fn, hwnd, wParam, lParam) \
    case WM_ASKCBFORMATNAME: (fn)((hwnd), (int)(wParam), (LPSTR)(lParam)); return 0L
#define FORWARD_WM_ASKCBFORMATNAME(fn, hwnd, cchMax, rgchName) \
    (VOID)(fn)((hwnd), WM_ASKCBFORMATNAME, (WPARAM)(int)(cchMax), (LPARAM)(rgchName))

/* VOID Cls_OnChangeCBChain(HWND hwnd, HWND hwndRemove, HWND hwndNext); */
#define ON_WM_CHANGECBCHAIN(fn, hwnd, wParam, lParam) \
    case WM_CHANGECBCHAIN: (fn)((hwnd), (HWND)(wParam), (HWND)LOWORD(lParam)); return 0L
#define FORWARD_WM_CHANGECBCHAIN(fn, hwnd, hwndRemove, hwndNext) \
    (VOID)(fn)((hwnd), WM_CHANGECBCHAIN, (WPARAM)(HWND)(hwndRemove), MAKELPARAM((WORD)(hwndNext), 0))

#endif /* NOCLIPBOARD */

/****** Mouse cursor support *************************************************/

HCURSOR API LoadCursor(HINSTANCE, LPCSTR);
HCURSOR API CreateCursor(HINSTANCE, int, int, int, int, CONST VOID FAR*, CONST VOID FAR*);
BOOL	API DestroyCursor(HCURSOR);

#ifndef NOWIN31
HCURSOR API CopyCursor(HINSTANCE, HCURSOR);
#endif /* NOWIN31 */

int	API ShowCursor(BOOL);

VOID	API SetCursorPos(int, int);
VOID	API GetCursorPos(POINT FAR*);

HCURSOR API SetCursor(HCURSOR);

#ifndef NOWIN31
HCURSOR API GetCursor(VOID);
#endif /* NOWIN31 */

VOID	API ClipCursor(CONST RECT FAR*);
#ifndef NOWIN31
VOID	API GetClipCursor(RECT FAR*);
#endif

/* Standard cursor resource IDs */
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

#define WM_SETCURSOR	    0x0020

/* BOOL Cls_OnSetCursor(HWND hwnd, HWND hwndCursor, WORD codeHitTest, WORD msg); */
#define ON_WM_SETCURSOR(fn, hwnd, wParam, lParam) \
    case WM_SETCURSOR: return (LRESULT)(DWORD)(BOOL)(fn)((hwnd), (HWND)(wParam), (WORD)LOWORD(lParam), (WORD)HIWORD(lParam));
#define FORWARD_WM_SETCURSOR(fn, hwnd, hwndCursor, codeHitTest, msg) \
    (BOOL)(DWORD)(fn)((hwnd), WM_SETCURSOR, (WPARAM)(HWND)(hwndCursor), MAKELPARAM((codeHitTest), (msg)))

/****** Icon support *********************************************************/

HICON	API LoadIcon(HINSTANCE, LPCSTR);
HICON	API CreateIcon(HINSTANCE, int, int, BYTE, BYTE, CONST VOID FAR*, CONST VOID FAR*);
BOOL	API DestroyIcon(HICON);

#ifndef NOWIN31
HICON	API CopyIcon(HINSTANCE, HICON);
#endif /* NOWIN31 */

BOOL	API DrawIcon(HDC, int, int, HICON);

#ifndef NOICONS

/* Standard icon resource IDs */
#define IDI_APPLICATION     MAKEINTRESOURCE(32512)
#define IDI_HAND	    MAKEINTRESOURCE(32513)
#define IDI_QUESTION	    MAKEINTRESOURCE(32514)
#define IDI_EXCLAMATION     MAKEINTRESOURCE(32515)
#define IDI_ASTERISK	    MAKEINTRESOURCE(32516)

#endif /* NOICONS */

/****** Message Box support *************************************************/

#ifndef NOMB

int	API MessageBox(HWND, LPCSTR, LPCSTR, WORD);
VOID	API MessageBeep(WORD);

#define MB_OK		    0x0000
#define MB_OKCANCEL	    0x0001
#define MB_ABORTRETRYIGNORE 0x0002
#define MB_YESNOCANCEL	    0x0003
#define MB_YESNO	    0x0004
#define MB_RETRYCANCEL	    0x0005
#define MB_TYPEMASK	    0x000F

#define MB_ICONHAND	    0x0010
#define MB_ICONQUESTION	    0x0020
#define MB_ICONEXCLAMATION  0x0030
#define MB_ICONASTERISK     0x0040
#define MB_ICONMASK	    0x00F0

#define MB_ICONINFORMATION  MB_ICONASTERISK
#define MB_ICONSTOP	    MB_ICONHAND

#define MB_DEFBUTTON1	    0x0000
#define MB_DEFBUTTON2	    0x0100
#define MB_DEFBUTTON3	    0x0200
#define MB_DEFMASK	    0x0F00

#define MB_APPLMODAL	    0x0000
#define MB_SYSTEMMODAL	    0x1000
#define MB_TASKMODAL	    0x2000

#define MB_NOFOCUS	    0x8000

#define MB_TYPEMASK	    0x000F	/* ;Internal */
#define MB_ICONMASK	    0x00F0	/* ;Internal */
#define MB_DEFMASK	    0x0F00	/* ;Internal */
#define MB_MODEMASK	    0x3000	/* ;Internal */
#define MB_MISCMASK	    0xC000	/* ;Internal */
#define MB_VALID	    0xb377	/* ;Internal */


#endif /* NOMB */

/****** Caret support ********************************************************/

VOID	API CreateCaret(HWND, HBITMAP, int, int);
VOID	API DestroyCaret(VOID);

VOID	API SetCaretPos(int, int);
VOID	API GetCaretPos(POINT FAR*);

VOID	API HideCaret(HWND);
VOID	API ShowCaret(HWND);

WORD	API GetCaretBlinkTime(VOID);
VOID	API SetCaretBlinkTime(WORD);

/****** WM_SYSCOMMAND support ***********************************************/

#define WM_SYSCOMMAND	0x0112

/* VOID Cls_OnSysCommand(HWND hwnd, WORD cmd, int x, int y); */
#define ON_WM_SYSCOMMAND(fn, hwnd, wParam, lParam) \
    case WM_SYSCOMMAND: (fn)((hwnd), (WORD)(wParam), (int)LOWORD(lParam), (int)HIWORD(lParam)); return 0L
#define FORWARD_WM_SYSCOMMAND(fn, hwnd, cmd, x, y) \
    (VOID)(fn)((hwnd), WM_SYSCOMMAND, (WPARAM)(WORD)(cmd), MAKELPARAM((x), (y)))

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

/* Obsolete names */
#define SC_ICON		SC_MINIMIZE
#define SC_ZOOM 	SC_MAXIMIZE

/* SC_HOTKEY support messages */
#define WM_SETHOTKEY	0x0032
#define WM_GETHOTKEY	0x0033

#endif /* NOSYSCOMMANDS */

/****** MDI Support *********************************************************/

#ifndef NOMDI

/* CreateWindow lpParams structure for creating MDI client */
typedef struct tagCLIENTCREATESTRUCT
{
    HANDLE hWindowMenu;
    WORD idFirstChild;
} CLIENTCREATESTRUCT;
typedef CLIENTCREATESTRUCT FAR* LPCLIENTCREATESTRUCT;

/* MDI client style bits */
#ifndef NOWIN31
#define MDIS_ALLCHILDSTYLES 0x0001
#endif	/* NOWIN31 */

/* MDI messages */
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

/* WM_MDICREATE message structure */
typedef struct tagMDICREATESTRUCT
{
    LPCSTR  szClass;
    LPCSTR  szTitle;
    HINSTANCE hOwner;
    int     x,y;
    int     cx,cy;
    LONG    style;
    LPARAM  lParam;	   /* app-defined stuff */
} MDICREATESTRUCT;
typedef MDICREATESTRUCT FAR * LPMDICREATESTRUCT;

#ifndef NOWIN31
/* wParam values for WM_MDITILE and WM_MDICASCADE messages. */
#define MDITILE_VERTICAL	0x0000
#define MDITILE_HORIZONTAL	0x0001
#define MDITILE_SKIPDISABLED	0x0002
#endif /* NOWIN31 */

#define WM_CHILDACTIVATE    0x0022

/* VOID Cls_OnChildActivate(HWND hwnd); */
#define ON_WM_CHILDACTIVATE(fn, hwnd, wParam, lParam) \
    case WM_CHILDACTIVATE: (fn)(hwnd); return 0L
#define FORWARD_WM_CHILDACTIVATE(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_CHILDACTIVATE, 0, 0L)

LRESULT API DefFrameProc(HWND, HWND, WORD, WPARAM, LPARAM);
LRESULT API DefMDIChildProc(HWND, WORD, WPARAM, LPARAM);

#ifndef NOMSG
BOOL	API TranslateMDISysAccel(HWND, MSG FAR*);
#endif

WORD	API ArrangeIconicWindows(HWND);

#endif /* NOMDI */

/****** Dialog and Control Management ***************************************/

#ifndef NOCTLMGR

/* Dialog window class */
#define WC_DIALOG	(MAKEINTATOM(0x8002))

/* cbWndExtra bytes needed by dialog manager for dialog classes */
#define DLGWINDOWEXTRA	30

/* Dialog styles */
#define DS_ABSALIGN	    0x01L
#define DS_SYSMODAL	    0x02L
#define DS_LOCALEDIT	    0x20L   /* Edit items get Local storage. */
#define DS_SETFONT	    0x40L   /* User specified font for Dlg controls */
#define DS_MODALFRAME	    0x80L   /* Can be combined with WS_CAPTION  */
#define DS_NOIDLEMSG	    0x100L  /* WM_ENTERIDLE message will not be sent */

/* Dialog messages */
#define DM_GETDEFID	    (WM_USER+0)
#define DM_SETDEFID	    (WM_USER+1)

/* Returned in HIWORD() of DM_GETDEFID result if msg is supported */
#define DC_HASDEFID	    0x534B

#endif /* NOCTLMGR */

/* Dialog notification messages */
#define WM_INITDIALOG	    0x0110
#define WM_NEXTDLGCTL	    0x0028
#define WM_ALTTABACTIVE     0x0029		/* ;Internal */

/* BOOL Cls_OnInitDialog(HWND hwnd, HWND hwndFocus, LPARAM lParam); */
#define ON_WM_INITDIALOG(fn, hwnd, wParam, lParam) \
    case WM_INITDIALOG: return (LRESULT)(DWORD)(WORD)(BOOL)(fn)((hwnd), (HWND)(wParam), lParam);
#define FORWARD_WM_INITDIALOG(fn, hwnd, hwndFocus, lParam) \
    (BOOL)(DWORD)(fn)((hwnd), WM_INITDIALOG, (WPARAM)(HWND)(hwndFocus), (lParam))

/* HWND Cls_OnNextDlgCtl(HWND hwnd, HWND hwndSetFocus, BOOL fNext) */
#define ON_WM_NEXTDLGCTL(fn, hwnd, wParam, lParam) \
    case WM_NEXTDLGCTL: return (LRESULT)(DWORD)(WORD)(HWND)(fn)((hwnd), (HWND)(wParam), (BOOL)LOWORD(lParam))
#define FORWARD_WM_NEXTDLGCTL(fn, hwnd, hwndSetFocus, fNext) \
    (HWND)(DWORD)(fn)((hwnd), WM_NEXTDLGCTL, (WPARAM)(HWND)(hwndSetFocus), MAKELPARAM((fNext), 0))

#define WM_PARENTNOTIFY     0x0210

/* VOID Cls_OnParentNotify(HWND hwnd, WORD msg, HWND hwndChild, int idChild); */
#define ON_WM_PARENTNOTIFY(fn, hwnd, wParam, lParam) \
    case WM_PARENTNOTIFY: (fn)((hwnd), (WORD)(wParam), (HWND)LOWORD(lParam), (WORD)HIWORD(lParam)); return 0L
#define FORWARD_WM_PARENTNOTIFY(fn, hwnd, msg, hwndChild, idChild) \
    (VOID)(fn)((hwnd), WM_PARENTNOTIFY, (WPARAM)(WORD)(msg), MAKELPARAM((WORD)(HWND)(hwndChild), (WORD)(idChild)))

#define WM_ENTERIDLE	    0x0121

/* VOID Cls_OnEnterIdle(HWND hwnd, WORD source, HWND hwndSource); */
#define ON_WM_ENTERIDLE(fn, hwnd, wParam, lParam) \
    case WM_ENTERIDLE: (fn)((hwnd), (WORD)(wParam), (HWND)LOWORD(lParam)); return 0L
#define FORWARD_WM_ENTERIDLE(fn, hwnd, source, hwndSource) \
    (VOID)(fn)((hwnd), WM_ENTERIDLE, (WPARAM)(WORD)(source), MAKELPARAM((WORD)(HWND)(hwndSource), 0))


#ifndef NOCTLMGR

#ifdef STRICT
typedef BOOL (FAR PASCAL* DLGPROC)(HWND, WORD, WPARAM, LPARAM);
#else
typedef FARPROC DLGPROC;
#endif

/* Get/SetWindowWord/Long offsets for use with WC_DIALOG windows */
#define DWL_MSGRESULT	0
#define DWL_DLGPROC	4
#define DWL_USER	8

#ifdef STRICT
#define     SubclassDialog(hwndDlg, lpfn) \
		((DLGPROC)SetWindowLong(hwndDlg, DWL_DLGPROC, (LPARAM)(DLGPROC)(lpfn)))

#define     SetDlgMsgResult(hwnd, msg, result)	 \
    (((msg) == WM_CTLCOLOR || (msg) == WM_COMPAREITEM || (msg) == WM_VKEYTOITEM ||  \
    (msg) == WM_CHARTOITEM || (msg) == WM_QUERYDRAGICON || (msg) == WM_INITDIALOG)  \
    ? (BOOL)LOWORD(result) : (SetWindowLong((hwnd), DWL_MSGRESULT, (LPARAM)(LRESULT)(result)), TRUE))

#else
#define     SubclassDialog(hwndDlg, lpfn) \
		((DLGPROC)SetWindowLong(hwndDlg, DWL_DLGPROC, (LONG)(DLGPROC)(lpfn)))

#define     SetDlgMsgResult(hwnd, msg, result)	 \
    (((msg) == WM_CTLCOLOR || (msg) == WM_COMPAREITEM || (msg) == WM_VKEYTOITEM ||  \
    (msg) == WM_CHARTOITEM || (msg) == WM_QUERYDRAGICON || (msg) == WM_INITDIALOG)  \
    ? (BOOL)LOWORD(result) : (SetWindowLong((hwnd), DWL_MSGRESULT, (LONG)(LRESULT)(result)), TRUE))

#endif

#ifndef NOMSG
BOOL	API IsDialogMessage(HWND, CONST MSG FAR*);
#endif

LRESULT API DefDlgProc(HWND, WORD, WPARAM, LPARAM);

HWND	API CreateDialog(HINSTANCE, LPCSTR, HWND, DLGPROC);
HWND	API CreateDialogIndirect(HINSTANCE, CONST BYTE FAR*, HWND, DLGPROC);
HWND	API CreateDialogParam(HINSTANCE, LPCSTR, HWND, DLGPROC, LPARAM);
HWND	API CreateDialogIndirectParam(HINSTANCE, CONST BYTE FAR*, HWND, DLGPROC, LPARAM);

int	API DialogBox(HINSTANCE, LPCSTR, HWND, DLGPROC);
int	API DialogBoxIndirect(HINSTANCE, HGLOBAL, HWND, DLGPROC);
int	API DialogBoxParam(HINSTANCE, LPCSTR, HWND, DLGPROC, LPARAM);
int	API DialogBoxIndirectParam(HINSTANCE, HGLOBAL, HWND, DLGPROC, LPARAM);

VOID	API EndDialog(HWND, int);

int	API GetDlgCtrlID(HWND);
HWND	API GetDlgItem(HWND, int);
LRESULT API SendDlgItemMessage(HWND, int, WORD, WPARAM, LPARAM);

VOID	API SetDlgItemInt(HWND, int, WORD, BOOL);
WORD	API GetDlgItemInt(HWND, int, BOOL FAR *, BOOL);

VOID	API SetDlgItemText(HWND, int, LPCSTR);
int	API GetDlgItemText(HWND, int, LPSTR, int);

VOID	API CheckDlgButton(HWND, int, WORD);
VOID	API CheckRadioButton(HWND, int, int, int);
WORD	API IsDlgButtonChecked(HWND, int);

HWND	API GetNextDlgGroupItem(HWND, HWND, BOOL);
HWND	API GetNextDlgTabItem(HWND, HWND, BOOL);

VOID	API MapDialogRect(HWND, RECT FAR*);
DWORD	API GetDialogBaseUnits(VOID);

#define WM_GETDLGCODE	    0x0087

/* WORD Cls_OnGetDlgCode(HWND hwnd); */
#define ON_WM_GETDLGCODE(fn, hwnd, wParam, lParam) \
    case WM_GETDLGCODE: return (LRESULT)(DWORD)(WORD)(fn)(hwnd)
#define FORWARD_WM_GETDLGCODE(fn, hwnd) \
    (WORD)(DWORD)(fn)((hwnd), WM_GETDLGCODE, 0, 0L)

/* dialog codes */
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

#define WM_CTLCOLOR	    0x0019

/* HBRUSH Cls_OnCtlColor(HWND hwnd, HWND hwndChild, HDC hdc, int type); */
#define ON_WM_CTLCOLOR(fn, hwnd, wParam, lParam) \
    case WM_CTLCOLOR: return (LRESULT)(DWORD)(WORD)(HBRUSH)(fn)((hwnd), (HWND)(wParam), (HDC)LOWORD(lParam), (int)(HIWORD(lParam)))
#define FORWARD_WM_CTLCOLOR(fn, hwnd, hwndChild, hdc, type) \
    (HBRUSH)(DWORD)(fn)((hwnd), WM_CTLCOLOR, (WPARAM)(HDC)(hdc), MAKELPARAM((WORD)(HWND)(hwndChild), (WORD)(int)(type)))

/* WM_CTLCOLOR control IDs */
#define CTLCOLOR_MSGBOX     0
#define CTLCOLOR_EDIT	    1
#define CTLCOLOR_LISTBOX    2
#define CTLCOLOR_BTN	    3
#define CTLCOLOR_DLG	    4
#define CTLCOLOR_SCROLLBAR  5
#define CTLCOLOR_STATIC     6
#define CTLCOLOR_MAX	    8	  /* three bits max */

#define WM_SETFONT          0x0030
#define WM_GETFONT	    0x0031

/* VOID Cls_OnSetFont(HWND hwndCtl, HFONT hfont, BOOL fRedraw); */
#define ON_WM_SETFONT(fn, hwnd, wParam, lParam) \
    case WM_SETFONT: (fn)((hwnd), (HFONT)(wParam), (BOOL)LOWORD(lParam)); return 0L
#define FORWARD_WM_SETFONT(fn, hwnd, hfont, fRedraw) \
    (VOID)(fn)((hwnd), WM_SETFONT, (WPARAM)(HFONT)(hfont), MAKELPARAM((WORD)(BOOL)(fRedraw), 0))
#define     SetWindowFont(hwnd, hfont, fRedraw) FORWARD_WM_SETFONT(SendMessage, (hfont), (fRedraw))

/* HFONT Cls_OnGetFont(HWND hwnd); */
#define ON_WM_GETFONT(fn, hwnd, wParam, lParam) \
    case WM_GETFONT: return (LRESULT)(DWORD)(WORD)(HFONT)(fn)(hwnd)
#define FORWARD_WM_GETFONT(fn, hwnd) \
    (HFONT)(DWORD)(fn)((hwnd), WM_GETFONT, 0, 0L)
#define     GetWindowFont(hwnd) 		FORWARD_WM_GETFONT(SendMessage, (hwnd))

#endif /* NOCTLMGR */

/* Standard dialog button IDs */
#define IDOK		    1
#define IDCANCEL	    2
#define IDABORT 	    3
#define IDRETRY 	    4
#define IDIGNORE	    5
#define IDYES		    6
#define IDNO		    7


/****** Owner draw control support ******************************************/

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

#define WM_DRAWITEM         0x002B

/* VOID Cls_OnDrawItem(HWND hwnd, CONST DRAWITEMSTRUCT FAR* lpDrawItem); */
#define ON_WM_DRAWITEM(fn, hwnd, wParam, lParam) \
    case WM_DRAWITEM: (fn)((hwnd), (CONST DRAWITEMSTRUCT FAR*)(lParam)); return 0L
#define FORWARD_WM_DRAWITEM(fn, hwnd, lpDrawItem) \
    (VOID)(fn)((hwnd), WM_DRAWITEM, 0, (LPARAM)(CONST DRAWITEMSTRUCT FAR*)(lpDrawItem))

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

#define WM_MEASUREITEM      0x002C

/* VOID Cls_OnMeasureItem(HWND hwnd, MEASUREITEMSTRUCT FAR* lpMeasureItem); */
#define ON_WM_MEASUREITEM(fn, hwnd, wParam, lParam) \
    case WM_MEASUREITEM: (fn)((hwnd), (MEASUREITEMSTRUCT FAR*)(lParam)); return 0L
#define FORWARD_WM_MEASUREITEM(fn, hwnd, lpMeasureItem) \
    (VOID)(fn)((hwnd), WM_MEASUREITEM, 0, (LPARAM)(MEASUREITEMSTRUCT FAR*)(lpMeasureItem))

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

#define WM_DELETEITEM       0x002D

/* VOID Cls_OnDeleteItem(HWND hwnd, CONST DELETEITEMSTRUCT FAR* lpDeleteItem) */
#define ON_WM_DELETEITEM(fn, hwnd, wParam, lParam) \
    case WM_DELETEITEM: (fn)((hwnd), (CONST DELETEITEMSTRUCT FAR*)(lParam))
#define FORWARD_WM_DELETEITEM(fn, hwnd, lpDeleteItem) \
    (VOID)(fn)((hwnd), WM_DELETEITEM, 0, (LPARAM)(CONST DELETEITEMSTRUCT FAR*)(lpDeleteItem))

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

#define WM_COMPAREITEM	    0x0039

/* int Cls_OnCompareItem(HWND hwnd, CONST COMPAREITEMSTRUCT FAR* lpCompareItem); */
#define ON_WM_COMPAREITEM(fn, hwnd, wParam, lParam) \
    case WM_COMPAREITEM: return (LRESULT)(DWORD)(int)(fn)((hwnd), (CONST COMPAREITEMSTRUCT FAR*)(lParam))
#define FORWARD_WM_COMPAREITEM(fn, hwnd, lpCompareItem) \
    (int)(DWORD)(fn)((hwnd), WM_COMPAREITEM, 0, (LPARAM)(CONST COMPAREITEMSTRUCT FAR*)(lpCompareItem))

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

/****** Static control ******************************************************/

#ifndef NOCTLMGR

/* Static Control Styles */
#define SS_LEFT 	    0x00000000L
#define SS_CENTER	    0x00000001L
#define SS_RIGHT	    0x00000002L
#define SS_ICON 	    0x00000003L
#define SS_BLACKRECT	    0x00000004L
#define SS_GRAYRECT	    0x00000005L
#define SS_WHITERECT	    0x00000006L
#define SS_BLACKFRAME	    0x00000007L
#define SS_GRAYFRAME	    0x00000008L
#define SS_WHITEFRAME	    0x00000009L
#define SS_USERITEM	    0x0000000AL    /* ;Internal */
#define SS_SIMPLE	    0x0000000BL
#define SS_LEFTNOWORDWRAP   0x0000000CL
#define SS_NOPREFIX	    0x00000080L    /* Don't do "&" character translation */

#ifndef NOWIN31
#ifndef NOWINMESSAGES
/* Static Control Mesages */
#define STM_SETICON	    (WM_USER+0)
#define STM_GETICON	    (WM_USER+1)
#define STM_MSGMAX	    (WM_USER+2)     /* ;Internal */
#endif /* NOWINMESSAGES */
#endif /* NOWIN31 */

#ifdef CTLAPIS
#define Static_Enable(hwnd, fEnable)	    EnableWindow((hwnd), (fEnable))

#define Static_GetText(hwnd, lpch, cchMax)  GetWindowText((hwnd), (lpch), (cchMax))
#define Static_GetTextLength(hwnd)	    GetWindowTextLength(hwnd)
#define Static_SetText(hwnd, lpsz)	    SetWindowText((hwnd), (lpsz))

#define Static_SetIcon(hwnd, hIcon)	    ((HICON)(DWORD)SendMessage((hwnd), STM_SETICON, (WPARAM)(HICON)(hIcon), 0L))
#define Static_GetIcon(hwnd, hIcon)	    ((HICON)(DWORD)SendMessage((hwnd), STM_GETICON, 0, 0L))
#endif /* CTLAPIS */

#endif /* NOCTLMGR */

/****** Button control *****************************************************/

#ifndef NOCTLMGR

/* Button Control Styles */
#define BS_PUSHBUTTON	    0x00000000L
#define BS_DEFPUSHBUTTON    0x00000001L
#define BS_CHECKBOX	    0x00000002L
#define BS_AUTOCHECKBOX     0x00000003L
#define BS_RADIOBUTTON	    0x00000004L
#define BS_3STATE	    0x00000005L
#define BS_AUTO3STATE	    0x00000006L
#define BS_GROUPBOX	    0x00000007L
#define BS_USERBUTTON	    0x00000008L
#define BS_AUTORADIOBUTTON  0x00000009L
#define BS_PUSHBOX	    0x0000000AL  /* ;Internal */
#define BS_OWNERDRAW	    0x0000000BL
#define BS_LEFTTEXT	    0x00000020L

/* Button Control Messages  */
#define BM_GETCHECK	    (WM_USER+0)
#define BM_SETCHECK	    (WM_USER+1)
#define BM_GETSTATE	    (WM_USER+2)
#define BM_SETSTATE	    (WM_USER+3)
#define BM_SETSTYLE	    (WM_USER+4)

#ifdef CTLAPIS
#define Button_Enable(hwnd, fEnable)	    EnableWindow((hwnd), (fEnable))

#define Button_GetText(hwnd, lpch, cchMax)  GetWindowText((hwnd), (lpch), (cchMax))
#define Button_GetTextLength(hwnd)	    GetWindowTextLength(hwnd)
#define Button_SetText(hwnd, lpsz)	    SetWindowText((hwnd), (lpsz))

#define Button_GetCheck(hwnd)		((int)(DWORD)SendMessage((hwnd), BM_GETCHECK, 0, 0L))
#define Button_SetCheck(hwnd, check)	((VOID)SendMessage((hwnd), BM_SETCHECK, (WPARAM)(int)(check), 0L))

#define Button_GetState(hwnd)		((int)(DWORD)SendMessage((hwnd), BM_GETSTATE, 0, 0L))
#define Button_SetState(hwnd, state)	((WORD)(DWORD)SendMessage((hwnd), BM_SETSTATE, (WPARAM)(int)(state), 0L))

#define Button_SetStyle(hwnd, style, fRedraw)	((WORD)SendMessage((hwnd), BM_SETSTYLE, (WPARAM)LOWORD(style), MAKELPARAM(((fRedraw) ? TRUE : FALSE), 0)))
#endif /* CTLAPIS */

/* User Button Notification Codes */
#define BN_CLICKED	    0
#define BN_PAINT	    1
#define BN_HILITE	    2
#define BN_UNHILITE	    3
#define BN_DISABLE	    4
#define BN_DOUBLECLICKED    5

#endif /* NOCTLMGR */

/****** Edit control *******************************************************/

#ifndef NOCTLMGR

/* Edit control styles */
#ifndef NOWINSTYLES
#define ES_LEFT 	    0x00000000L
#define ES_CENTER	    0x00000001L
#define ES_RIGHT	    0x00000002L
#define ES_MULTILINE	    0x00000004L
#define ES_UPPERCASE	    0x00000008L
#define ES_LOWERCASE	    0x00000010L
#define ES_PASSWORD	    0x00000020L
#define ES_AUTOVSCROLL	    0x00000040L
#define ES_AUTOHSCROLL	    0x00000080L
#define ES_NOHIDESEL	    0x00000100L
#define ES_OEMCONVERT	    0x00000400L
#ifndef NOWIN31
#define ES_READONLY	    0x00000800L
#define ES_WANTRETURN       0x00001000L
#endif	/* NOWIN31 */
#endif /* NOWINSTYLES */

/* Edit control messages */
#ifndef NOWINMESSAGES
#define EM_GETSEL	        (WM_USER+0)
#define EM_SETSEL	        (WM_USER+1)
#define EM_GETRECT	        (WM_USER+2)
#define EM_SETRECT	        (WM_USER+3)
#define EM_SETRECTNP	        (WM_USER+4)
#define EM_SCROLL	        (WM_USER+5)     /* ;Internal */
#define EM_LINESCROLL	        (WM_USER+6)
#define EM_GETMODIFY	        (WM_USER+8)
#define EM_SETMODIFY	        (WM_USER+9)
#define EM_GETLINECOUNT         (WM_USER+10)
#define EM_LINEINDEX	        (WM_USER+11)
#define EM_SETHANDLE	        (WM_USER+12)
#define EM_GETHANDLE	        (WM_USER+13)
#define EM_GETTHUMB	        (WM_USER+14)
#define EM_LINELENGTH	        (WM_USER+17)
#define EM_REPLACESEL	        (WM_USER+18)
#define EM_SETFONT	        (WM_USER+19)
#define EM_GETLINE	        (WM_USER+20)
#define EM_LIMITTEXT	        (WM_USER+21)
#define EM_CANUNDO	        (WM_USER+22)
#define EM_UNDO 	        (WM_USER+23)
#define EM_FMTLINES	        (WM_USER+24)
#define EM_LINEFROMCHAR         (WM_USER+25)
#define EM_SETWORDBREAK         (WM_USER+26)	/* NOT IMPLEMENTED: use EM_SETWORDBREAK */
#define EM_SETTABSTOPS	        (WM_USER+27)
#define EM_SETPASSWORDCHAR      (WM_USER+28)
#define EM_EMPTYUNDOBUFFER      (WM_USER+29)
#ifndef NOWIN31
#define EM_GETFIRSTVISIBLELINE	(WM_USER+30)
#define EM_SETREADONLY	        (WM_USER+31)
#define EM_SETWORDBREAKPROC     (WM_USER+32)
#define EM_GETWORDBREAKPROC     (WM_USER+33)
#define EM_GETPASSWORDCHAR      (WM_USER+34)
#endif /* NOWIN31 */
#define EM_MSGMAX	        (WM_USER+35)	/* ;Internal */
#endif /* NOWINMESSAGES */


#ifndef NOWIN31

typedef int   (FAR PASCAL *EDITWORDBREAKPROC)(LPSTR lpch, int ichCurrent, int cch, int code);

/* EDITWORDBREAKPROC code values */
#define WB_LEFT		   0
#define WB_RIGHT	   1
#define WB_ISDELIMITER     2
#endif

#ifdef CTLAPIS
#define Edit_Enable(hwnd, fEnable)	    EnableWindow((hwnd), (fEnable))

#define Edit_GetText(hwnd, lpch, cchMax)    GetWindowText((hwnd), (lpch), (cchMax))
#define Edit_GetTextLength(hwnd)	    GetWindowTextLength(hwnd)
#define Edit_SetText(hwnd, lpsz)	    SetWindowText((hwnd), (lpsz))

#define Edit_LimitText(hwnd, cchMax)	    ((VOID)SendMessage((hwnd), EM_LIMITTEXT, (WPARAM)(cchMax), 0L))

#define Edit_GetLineCount(hwnd) 	    ((int)SendMessage((hwnd), EM_GETLINECOUNT, 0, 0L))
#define Edit_GetLine(hwnd, line, lpch, cchMax) ((*((LPINT)(lpch)) = (cchMax)), ((int)SendMessage((hwnd), EM_GETLINE, (WPARAM)(int)(line), (LPARAM)(LPSTR)(lpch))))

#define Edit_GetRect(hwnd, lprc)	    ((VOID)SendMessage((hwnd), EM_GETRECT, 0, (LPARAM)(RECT FAR*)(lprc)))
#define Edit_SetRect(hwnd, lprc)	    ((VOID)SendMessage((hwnd), EM_SETRECT, 0, (LPARAM)(CONST RECT FAR*)(lprc)))
#define Edit_SetRectNoPaint(hwnd, lprc)     ((VOID)SendMessage((hwnd), EM_SETRECTNP, 0, (LPARAM)(CONST RECT FAR*)(lprc)))

#define Edit_GetSel(hwnd)		    ((DWORD)SendMessage((hwnd), EM_GETSEL, 0, 0L))
#define Edit_SetSel(hwnd, ichStart, ichEnd) ((VOID)SendMessage((hwnd), EM_SETSEL, 0, MAKELPARAM((ichStart), (ichEnd))))
#define Edit_ReplaceSel(hwnd, lpszReplace)  ((VOID)SendMessage((hwnd), EM_REPLACESEL, 0, (LPARAM)(LPCSTR)(lpszReplace)))

#define Edit_GetModify(hwnd)		    ((BOOL)(DWORD)SendMessage((hwnd), EM_GETMODIFY, 0, 0L))
#define Edit_SetModify(hwnd, fModified)     ((VOID)SendMessage((hwnd), EM_SETMODIFY, (WPARAM)(WORD)(fModified), 0L))

#define Edit_LineFromChar(hwnd, ich)	    ((int)SendMessage((hwnd), EM_LINEFROMCHAR, (WPARAM)(int)(ich), 0L))
#define Edit_LineIndex(hwnd, line)	    ((int)SendMessage((hwnd), EM_LINEINDEX, (WPARAM)(int)(line), 0L))
#define Edit_LineLength(hwnd, line)	    ((int)SendMessage((hwnd), EM_LINELENGTH, (WPARAM)(int)(line), 0L))

#define Edit_Scroll(hwnd, dv, dh)	    ((VOID)SendMessage((hwnd), EM_LINESCROLL, 0, MAKELPARAM((dv), (dh))))

#define Edit_CanUndo(hwnd)		    ((BOOL)(DWORD)SendMessage((hwnd), EM_CANUNDO, 0, 0L))
#define Edit_Undo(hwnd) 		    ((BOOL)(DWORD)SendMessage((hwnd), EM_UNDO, 0, 0L))
#define Edit_EmptyUndoBuffer(hwnd)	    ((VOID)SendMessage((hwnd), EM_EMPTYUNDOBUFFER, 0, 0L))

#define Edit_SetPasswordChar(hwnd, ch)	    ((VOID)SendMessage((hwnd), EM_SETPASSWORDCHAR, (WPARAM)(WORD)(ch), 0L))
#define Edit_SetTabStops(hwnd, cTabs, lpTabs) ((VOID)SendMessage((hwnd), EM_SETTABSTOPS, (WPARAM)(int)(cTabs), (LPARAM)(CONST int FAR*)(lpTabs)))
#define Edit_SetWordBreak(hwnd, lpfnWordBreak)((VOID)SendMessage((hwnd), EM_SETWORDBREAK, 0, (LPARAM)(EDITWORDBREAKPROC)(lpfnWordBreak)))

#define Edit_FmtLines(hwnd, fAddEOL)	    ((BOOL)(DWORD)SendMessage((hwnd), EM_FMTLINES, (WPARAM)(BOOL)(fAddEOL), 0L))

#define Edit_GetHandle(hwnd)		    ((HLOCAL)SendMessage((hwnd), EM_GETHANDLE, 0, 0L))
#define Edit_SetHandle(hwnd, h) 	    ((VOID)SendMessage((hwnd), EM_SETHANDLE, (WORD)(HLOCAL)(h), 0L))

#define Edit_GetFirstVisibleLine(hwnd)	    ((int)SendMessage((hwnd), EM_GETFIRSTVISIBLELINE, 0, 0L))
#endif /* CTLAPIS */

/* Edit control notification codes */
#define EN_SETFOCUS	    0x0100
#define EN_KILLFOCUS	    0x0200
#define EN_CHANGE	    0x0300
#define EN_UPDATE	    0x0400
#define EN_ERRSPACE	    0x0500
#define EN_MAXTEXT	    0x0501
#define EN_HSCROLL	    0x0601
#define EN_VSCROLL	    0x0602

#endif /* NOCTLMGR */

/****** Scroll bar control *************************************************/
/* Also see scrolling support */

#ifndef NOCTLMGR

#ifndef NOWINSTYLES

/* Scroll bar styles */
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

/* NOTE: flags parameter is a collection of ESB_* values, NOT a boolean! */
#ifdef CTLAPIS
#define ScrollBar_Enable(hwnd, flags)		EnableScrollBar((hwnd), SB_CTL, (flags))

#define ScrollBar_Show(hwnd, fShow)		ShowWindow((hwnd), (fShow) ? SW_SHOWNORMAL : SW_HIDE)

#define ScrollBar_SetPos(hwnd, pos, fRedraw)	SetScrollPos((hwnd), SB_CTL, (pos), (fRedraw))
#define ScrollBar_GetPos(hwnd)			GetScrollPos((hwnd), SB_CTL)

#define ScrollBar_SetRange(hwnd, posMin, posMax, fRedraw)   SetScrollRange((hwnd), SB_CTL, (posMin), (posMax), (fRedraw))
#define ScrollBar_GetRange(hwnd, lpposMin, lpposMax)	    GetScrollRange((hwnd), SB_CTL, (lpposMin), (lpposMax))
#endif /* CTLAPIS */

#endif /* NOCTLMGR */

/****** Listbox control ****************************************************/

#ifndef NOCTLMGR

/* Listbox styles */
#ifndef NOWINSTYLES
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
#ifndef NOWIN31
#define LBS_DISABLENOSCROLL   0x1000L
#endif /* NOWIN31 */
#define LBS_STANDARD	      (LBS_NOTIFY | LBS_SORT | WS_VSCROLL | WS_BORDER)
#endif /* NOWINSTYLES */

/* Listbox messages */
#ifndef NOWINMESSAGES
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
#define LB_ADDFILE	       (WM_USER+23)	/* ;Internal */
#define LB_SETTOPINDEX	       (WM_USER+24)
#define LB_GETITEMRECT	       (WM_USER+25)
#define LB_GETITEMDATA         (WM_USER+26)
#define LB_SETITEMDATA         (WM_USER+27)
#define LB_SELITEMRANGE        (WM_USER+28)
#define LB_SETANCHORINDEX      (WM_USER+29)	/* ;Internal */
#define LB_GETANCHORINDEX      (WM_USER+30)	/* ;Internal */
#define LB_SETCARETINDEX       (WM_USER+31)
#define LB_GETCARETINDEX       (WM_USER+32)

#ifndef NOWIN31
#define LB_SETITEMHEIGHT       (WM_USER+33)
#define LB_GETITEMHEIGHT       (WM_USER+34)
#endif	/* NOWIN31 */
#define LB_MSGMAX	       (WM_USER+35)	/* ;Internal */

#ifdef CTLAPIS
#define ListBox_Enable(hwnd, fEnable)	       EnableWindow((hwnd), (fEnable))

#define ListBox_GetCount(hwnd)			((int)(DWORD)SendMessage((hwnd), LB_GETCOUNT, 0, 0L))
#define ListBox_ResetContent(hwnd)		((void)SendMessage((hwnd), LB_RESETCONTENT, 0, 0L))

#define ListBox_AddString(hwnd, lpsz)		((int)(DWORD)SendMessage((hwnd), LB_ADDSTRING, 0, (LPARAM)(LPCSTR)(lpsz)))
#define ListBox_InsertString(hwnd, lpsz, index) ((int)(DWORD)SendMessage((hwnd), LB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpsz)))

#define ListBox_AddItemData(hwnd, data) 	((int)(DWORD)SendMessage((hwnd), LB_ADDSTRING, 0, (LPARAM)(data)))
#define ListBox_InsertItemData(hwnd, lpsz, index) ((int)(DWORD)SendMessage((hwnd), LB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(data)))

#define ListBox_DeleteString(hwnd, index)	((int)(DWORD)SendMessage((hwnd), LB_DELETESTRING, (WPARAM)(int)(index), 0L))

#define ListBox_GetTextLen(hwnd, index) 	((int)(DWORD)SendMessage((hwnd), LB_GETTEXTLEN, (WPARAM)(int)(index), 0L))
#define ListBox_GetText(hwnd, index, lpszBuffer) ((int)(DWORD)SendMessage((hwnd), LB_GETTEXT, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpszBuffer)))

#define ListBox_GetItemData(hwnd, index)	((LRESULT)(DWORD)SendMessage((hwnd), LB_GETITEMDATA, (WPARAM)(int)(index), 0L))
#define ListBox_SetItemData(hwnd, index, data)	((int)(DWORD)SendMessage((hwnd), LB_SETITEMDATA, (WPARAM)(int)(index), (LPARAM)(data)))

#define ListBox_FindString(hwnd, indexStart, lpszFind) ((int)(DWORD)SendMessage((hwnd), LB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define ListBox_FindItemData(hwnd, indexStart, data) ((int)(DWORD)SendMessage((hwnd), LB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define ListBox_SetSel(hwnd, fSelect, index)	((int)(DWORD)SendMessage((hwnd), LB_SETSEL, (WPARAM)(BOOL)(fSelect), MAKELPARAM((index), 0)))
#define ListBox_SelItemRange(hwnd, fSelect, first, last)    ((int)(DWORD)SendMessage((hwnd), LB_SELITEMRANGE, (WPARAM)(BOOL)(fSelect), MAKELPARAM((first), (last))))

#define ListBox_GetCurSel(hwnd) 		((int)(DWORD)SendMessage((hwnd), LB_GETCURSEL, 0, 0L))
#define ListBox_SetCurSel(hwnd, index)		((int)(DWORD)SendMessage((hwnd), LB_SETCURSEL, (WPARAM)(int)(index), 0L))

#define ListBox_SelectString(hwnd, indexStart, lpszFind)   ((int)(DWORD)SendMessage((hwnd), LB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define ListBox_SelectItemData(hwnd, indexStart, data)	 ((int)(DWORD)SendMessage((hwnd), LB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define ListBox_GetSel(hwnd, index)		((int)(DWORD)SendMessage((hwnd), LB_GETSEL, (WPARAM)(int)(index), 0L))
#define ListBox_GetSelCount(hwnd)		((int)(DWORD)SendMessage((hwnd), LB_GETSELCOUNT, 0, 0L))
#define ListBox_GetTopIndex(hwnd)		((int)(DWORD)SendMessage((hwnd), LB_GETTOPINDEX, 0, 0L))
#define ListBox_GetSelItems(hwnd, cItems, lpItems)    ((int)(DWORD)SendMessage((hwnd), LB_GETSELITEMS, (WPARAM)(int)(cItems), (LPARAM)(int FAR*)(lpItems)))

#define ListBox_SetTopIndex(hwnd, indexTop)	((int)(DWORD)SendMessage((hwnd), LB_SETTOPINDEX, (WPARAM)(int)(indexTop), 0L))

#define ListBox_SetColumnWidth(hwnd, cxColumn)	((void)SendMessage((hwnd), LB_SETCOLUMNWIDTH, (WPARAM)(int)(cxColumn), 0L))
#define ListBox_GetHorizontalExtent(hwnd)	((int)(DWORD)SendMessage((hwnd), LB_GETHORIZONTALEXTENT, 0, 0L))
#define ListBox_SetHorizontalExtent(hwnd, cxExtent)	((void)SendMessage((hwnd), LB_SETHORIZONTALEXTENT, (WPARAM)(int)(cxExtent), 0L))

#define ListBox_SetTabStops(hwnd, cTabs, lpTabs) ((BOOL)(DWORD)SendMessage((hwnd), LB_SETTABSTOPS, (WPARAM)(int)(cTabs), (LPARAM)(int FAR*)(lpTabs)))

#define ListBox_GetItemRect(hwnd, index, lprc)	((int)(DWORD)SendMessage((hwnd), LB_GETITEMRECT, (WPARAM)(int)(index), (LPARAM)(RECT FAR*)(lprc)))

#define ListBox_SetCaretIndex(hwnd, index)	((int)SendMessage((hwnd), LB_SETCARETINDEX, (WPARAM)(int)(index), 0L))
#define ListBox_GetCaretIndex(hwnd)		((int)SendMessage((hwnd), LB_GETCARETINDEX, 0, 0L))

#define ListBox_SetAnchorIndex(hwnd, index)	((void)SendMessage((hwnd), LB_SETANCHORINDEX, (WPARAM)(int)(index), 0L))	    /* ;Internal */
#define ListBox_GetAnchorIndex(hwnd)		((int)(DWORD)SendMessage((hwnd), LB_GETANCHORINDEX, 0, 0L))			    /* ;Internal */

#ifndef NOWIN31
#define ListBox_SetItemHeight(hwnd, index, cy)	((int)SendMessage((hwnd), LB_SETITEMHEIGHT, (WPARAM)(int)(index), MAKELPARAM((cy), 0)))
#define ListBox_GetItemHeight(hwnd, index)	((int)SendMessage((hwnd), LB_GETITEMHEIGHT, (WPARAM)(int)(index), 0L))
#endif	/* NOWIN31 */

#define ListBox_Dir(hwnd, attrs, lpszFileSpec)	((int)(DWORD)SendMessage((hwnd), LB_DIR, (WPARAM)(WORD)(attrs), (LPARAM)(LPCSTR)(lpszFileSpec)))
#define ListBox_AddFile(hwnd, lpszFilename)	((int)(DWORD)SendMessage((hwnd), LB_ADDFILE, 0, (LPARAM)(LPCSTR)(lpszFilename)))    /* ;Internal */
#endif /* CTLAPIS */

#endif /* NOWINMESSAGES */

/* Listbox notification codes */
#define LBN_ERRSPACE	    (-2)
#define LBN_SELCHANGE	    1
#define LBN_DBLCLK	    2
#define LBN_SELCANCEL       3
#define LBN_SETFOCUS        4
#define LBN_KILLFOCUS       5

/* Listbox notification messages */
#define WM_VKEYTOITEM       0x002E
#define WM_CHARTOITEM       0x002F
#define WM_LBTRACKPOINT     0x0131		/* ;Internal */

/* int Cls_OnVkeyToItem(HWND hwnd, HWND hwndListbox, WORD vk, int iCaret); */
#define ON_WM_VKEYTOITEM(fn, hwnd, wParam, lParam) \
    case WM_VKEYTOITEM: return (LRESULT)(DWORD)(int)(fn)((hwnd), (HWND)(wParam), (WORD)LOWORD(lParam), (int)HIWORD(lParam))
#define FORWARD_WM_VKEYTOITEM(fn, hwnd, vk, hwndListBox, iCaret) \
    (int)(DWORD)(fn)((hwnd), WM_VKEYTOITEM, (WPARAM)(WORD)(vk), MAKELPARAM((WORD)(hwndListBox), (WORD)(iCaret)))

/* int Cls_OnCharToItem(HWND hwnd, HWND hwndListbox, WORD ch, int iCaret); */
#define ON_WM_CHARTOITEM(fn, hwnd, wParam, lParam) \
    case WM_CHARTOITEM: return (LRESULT)(DWORD)(int)(fn)((hwnd), (HWND)(wParam), (WORD)LOWORD(lParam), (int)HIWORD(lParam))
#define FORWARD_WM_CHARTOITEM(fn, hwnd, ch, hwndListBox, iCaret) \
    (int)(DWORD)(fn)((hwnd), WM_CHARTOITEM, (WPARAM)(WORD)(ch), MAKELPARAM((WORD)(hwndListBox), (WORD)(iCaret)))

/* Listbox message return values */
#define LB_OKAY 	    0
#define LB_ERR		    (-1)
#define LB_ERRSPACE	    (-2)

#define LB_CTLCODE	    0L

/****** Dialog directory support ********************************************/

int  API DlgDirList(HWND, LPSTR, int, int, WORD);
BOOL API DlgDirSelect(HWND, LPSTR, int);
int  API DlgDirListComboBox(HWND, LPSTR, int, int, WORD);
BOOL API DlgDirSelectComboBox(HWND, LPSTR, int);

/*
 * The idStaticPath parameter to DlgDirList can have the following values
 * ORed if the list box should show other details of the files along with
 * the name of the files;
 */
#define LBD_UPPERCASE  	0x8001    /* Should the file name be in upper case */	/* ;Internal */
#define LBD_SIZE	0x8002	  /* Should the file size be shown 	   */	/* ;Internal */
#define LBD_DATE	0x8004	  /* Date stamp of the file to be shown ?  */	/* ;Internal */
#define LBD_TIME	0x8008    /* Time stamp of the file to be shown ?  */	/* ;Internal */
#define LBD_ATTRIBUTE	0x8010	  /* The dos attributes of the file ?	   */	/* ;Internal */
#define LBD_FULLDETAILS 0x801E	  /* Name, size, date and time		   */	/* ;Internal */
#define LBD_SENDDETAILS 0x8020	  /* In DlgDirSelect(), along with file name */	/* ;Internal */
				  /* all other details also will be returned */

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
#define DDL_VALID	    0xe03f	/* ;Internal */

#endif /* NOCTLMGR */

/****** Combo box control **************************************************/

#ifndef NOCTLMGR

/* Combo box styles */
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
#ifndef NOWIN31
#define CBS_DISABLENOSCROLL   0x0800L
#endif	/* NOWIN31 */
#endif  /* NOWINSTYLES */

/* Combo box messages */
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
#ifndef NOWIN31
#define CB_GETDROPPEDCONTROLRECT (WM_USER+18)
#define CB_SETITEMHEIGHT         (WM_USER+19)
#define CB_GETITEMHEIGHT         (WM_USER+20)
#define CB_SETEXTENDEDUI         (WM_USER+21)
#define CB_GETEXTENDEDUI         (WM_USER+22)
#define CB_GETDROPPEDSTATE       (WM_USER+23)
#endif	/* NOWIN31 */
#define CB_MSGMAX		 (WM_USER+24)	    /* ;Internal */

#ifdef CTLAPIS
#define ComboBox_Enable(hwnd, fEnable)	    EnableWindow((hwnd), (fEnable))

#define ComboBox_GetText(hwnd, lpch, cchMax) GetWindowText((hwnd), (lpch), (cchMax))
#define ComboBox_GetTextLength(hwnd)	    GetWindowTextLength(hwnd)
#define ComboBox_SetText(hwnd, lpsz)	    SetWindowText((hwnd), (lpsz))

#define ComboBox_LimitText(hwnd, cchLimit)  ((int)(DWORD)SendMessage((hwnd), CB_LIMITTEXT, (WPARAM)(int)(cchLimit)))

#define ComboBox_GetEditSel(hwnd)	    ((DWORD)SendMessage((hwnd), CB_GETEDITSEL, 0, 0L))
#define ComboBox_SetEditSel(hwnd, ichStart, ichEnd) ((int)(DWORD)SendMessage((hwnd), CB_SETEDITSEL, 0, MAKELPARAM((ichStart), (ichEnd))))

#define ComboBox_GetCount(hwnd) 	    ((int)(DWORD)SendMessage((hwnd), CB_GETCOUNT, 0, 0L))
#define ComboBox_ResetContent(hwnd)		((VOID)SendMessage((hwnd), CB_RESETCONTENT, 0, 0L))

#define ComboBox_AddString(hwnd, lpsz)		((int)(DWORD)SendMessage((hwnd), CB_ADDSTRING, 0, (LPARAM)(LPCSTR)(lpsz)))
#define ComboBox_InsertString(hwnd, index, lpsz)    ((int)(DWORD)SendMessage((hwnd), CB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpsz)))

#define ComboBox_AddItemData(hwnd, data)	((int)(DWORD)SendMessage((hwnd), CB_ADDSTRING, 0, (LPARAM)(data)))
#define ComboBox_InsertItemData(hwnd, index, data)  ((int)(DWORD)SendMessage((hwnd), CB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(data)))

#define ComboBox_DeleteString(hwnd, index)	((int)(DWORD)SendMessage((hwnd), CB_DELETESTRING, (WPARAM)(int)(index), 0L))

#define ComboBox_GetLBTextLen(hwnd, index)	    ((int)(DWORD)SendMessage((hwnd), CB_GETLBTEXTLEN, (WPARAM)(int)(index), 0L))
#define ComboBox_GetLBText(hwnd, index, lpszBuffer) ((int)(DWORD)SendMessage((hwnd), CB_GETLBTEXT, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpszBuffer)))

#define ComboBox_GetItemData(hwnd, index)	((int)(DWORD)SendMessage((hwnd), CB_GETITEMDATA, (WPARAM)(int)(index), 0L))
#define ComboBox_SetItemData(hwnd, index, data) ((int)(DWORD)SendMessage((hwnd), CB_SETITEMDATA, (WPARAM)(int)(index), (LPARAM)(data)))

#define ComboBox_FindString(hwnd, indexStart, lpszFind)     ((int)(DWORD)SendMessage((hwnd), CB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define ComboBox_FindItemData(hwnd, indexStart, data)	    ((int)(DWORD)SendMessage((hwnd), CB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define ComboBox_GetCurSel(hwnd)		((int)(DWORD)SendMessage((hwnd), CB_GETCURSEL, 0, 0L))
#define ComboBox_SetCurSel(hwnd, index) 	((int)(DWORD)SendMessage((hwnd), CB_SETCURSEL, (WPARAM)(int)(index), 0L))

#define ComboBox_SelectString(hwnd, indexStart, lpszSelect) ((int)(DWORD)SendMessage((hwnd), CB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszSelect)))
#define ComboBox_SelectItemData(hwnd, indexStart, data)     ((int)(DWORD)SendMessage((hwnd), CB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define ComboBox_Dir(hwnd, attrs, lpszFileSpec) ((int)(DWORD)SendMessage((hwnd), CB_DIR, (WPARAM)(WORD)(attrs), (LPARAM)(LPCSTR)(lpszFileSpec)))

#define ComboBox_ShowDropdown(hwnd, fShow)	((int)(DWORD)SendMessage((hwnd), CB_SHOWDROPDOWN, (WPARAM)(BOOL)(fShow), 0L))

#ifndef NOWIN31
#define ComboBox_GetDroppedState(hwnd)		((BOOL)(DWORD)SendMessage((hwnd), CB_GETDROPPEDSTATE, 0, 0L))
#define ComboBox_GetDroppedControlRect(hwnd, lprc)  ((VOID)SendMessage((hwnd), CB_GETDROPPEDCONTROLRECT, 0, (LPARAM)(RECT FAR*)(lprc)))

#define ComboBox_GetItemHeight(hwnd)		((int)(DWORD)SendMessage((hwnd), CB_GETITEMHEIGHT, 0, 0L))
#define ComboBox_SetItemHeight(hwnd, cyItem)	((int)(DWORD)SendMessage((hwnd), CB_SETITEMHEIGHT, (WPARAM)(int)(index), 0L))

#define ComboBox_GetExtendedUI(hwnd)		((WORD)(DWORD)SendMessage((hwnd), CB_GETEXTENDEDUI, 0, 0L))
#define ComboBox_SetExtendedUI(hwnd, flags)	((int)(DWORD)SendMessage((hwnd), CB_SETEXTENDEDUI, (WPARAM)(WORD)(flags), 0L))
#endif	/* NOWIN31 */
#endif	/* CTLAPIS */
#endif  /* NOWINMESSAGES */

/* Combo box notification codes */
#define CBN_ERRSPACE	    (-1)
#define CBN_SELCHANGE	    1
#define CBN_DBLCLK	    2
#define CBN_SETFOCUS	    3
#define CBN_KILLFOCUS	    4
#define CBN_EDITCHANGE      5
#define CBN_EDITUPDATE      6
#define CBN_DROPDOWN        7
#ifndef NOWIN31
#define CBN_CLOSEUP         8
#define CBN_SELENDOK        9
#define CBN_SELENDCANCEL    10
#endif /* NOWIN31 */

/* Combo box message return values */
#define CB_OKAY 	    0
#define CB_ERR		    (-1)
#define CB_ERRSPACE	    (-2)

#endif	/* NOCTLMGR */

/******* Windows hook support **********************************************/

#ifndef NOWH

#ifdef STRICT
typedef LRESULT (API *HOOKPROC)(int code, WPARAM wParam, LPARAM lParam);
#else
typedef FARPROC HOOKPROC;
#endif

HOOKPROC API SetWindowsHook(int, HOOKPROC);
BOOL	API UnhookWindowsHook(int, HOOKPROC);
DWORD	API DefHookProc(int, WORD, DWORD, HOOKPROC FAR *);

#ifndef NOWIN31
typedef DWORD HHOOK;

HHOOK	API SetWindowsHookEx(int idHook, HOOKPROC lpfn, HINSTANCE hInstance, HTASK hTask);
BOOL	API UnhookWindowsHookEx(HHOOK hHook);
LRESULT API CallNextHookEx(HHOOK hHook, int code, WPARAM wParam, LPARAM lParam);

#endif	/* NOWIN31 */

#ifndef NOWIN31

/* Hook debug support */
#define WH_DEBUG	    9

typedef struct tagDEBUGHOOKINFO
{
    HMODULE	hModuleHook;
    LPARAM	reserved;
    LPARAM	lParam;
    WPARAM	wParam;
    int 	code;
} DEBUGHOOKINFO;
#endif	/* NOWIN31 */

#define WH_MIN		    (-1)			    /* ;Internal */
#define WH_MAX		    10				    /* ;Internal */
#define WH_MINHOOK	    WH_MIN			    /* ;Internal */
#define WH_MAXHOOK	    WH_MAX			    /* ;Internal */
#define WH_CHOOKS	    (WH_MAXHOOK - WH_MINHOOK + 1)   /* ;Internal */

/* Standard hook code */
#define HC_ACTION	    0

/* Obsolete hook codes */
#define HC_GETLPLPFN	    (-3)
#define HC_LPLPFNNEXT	    (-2)
#define HC_LPFNNEXT	    (-1)

#endif	/* NOWH */

/****** Computer-based-training (CBT) support *******************************/

#define WM_QUEUESYNC        0x0023

/* VOID Cls_OnQueueSync(HWND hwnd); */
#define ON_WM_QUEUESYNC(fn, hwnd, wParam, lParam) \
    case WM_QUEUESYNC: (fn)(hwnd); return 0L
#define FORWARD_WM_QUEUESYNC(fn, hwnd) \
    (VOID)(fn)((hwnd), WM_QUEUESYNC, 0, 0L)

#ifndef NOWH

/* SetWindowsHook() code */
#define WH_CBT		    5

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

#ifndef NOWIN31
/* HCBT_CREATEWND parameters pointed to by lParam */
typedef struct tagCBT_CREATEWND
{
    CREATESTRUCT FAR* lpcs;
    HWND    hwndInsertAfter;
} CBT_CREATEWND;
typedef CBT_CREATEWND FAR* LPCBT_CREATEWND;

/* HCBT_ACTIVATE structure pointed to by lParam */
typedef struct tagCBTACTIVATESTRUCT
{
    BOOL    fMouse;
    HWND    hWndActive;
} CBTACTIVATESTRUCT;

#endif	/* NOWIN31 */
#endif	/* NOWH */

/****** Hardware hook support ***********************************************/

#ifndef NOWH
#ifndef NOWIN31
#define WH_HARDWARE	    8

typedef struct tagHARDWAREHOOKSTRUCT
{
    HWND    hWnd;
    WORD    wMessage;
    WPARAM  wParam;
    LPARAM  lParam;
} HARDWAREHOOKSTRUCT;
#endif /* NOWIN31 */
#endif /* NOWH */

/****** Shell support *******************************************************/

#ifndef NOWH
#ifndef NOWIN31
/* SetWindowsHook() Shell hook code */
#define WH_SHELL           10

#define HSHELL_WINDOWCREATED       1
#define HSHELL_WINDOWDESTROYED     2
#define HSHELL_ACTIVATESHELLWINDOW 3

#endif /* NOWIN31 */
#endif /* NOWH */

/****** Journalling support *************************************************/

#ifndef NOWH
#define WH_JOURNALRECORD    0
#define WH_JOURNALPLAYBACK  1

/* Journalling hook codes */
#define HC_GETNEXT	    1
#define HC_SKIP 	    2
#define HC_NOREMOVE	    3
#define HC_NOREM	    HC_NOREMOVE
#define HC_SYSMODALON       4
#define HC_SYSMODALOFF	    5

/* Journalling message structure */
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

BOOL	API EnableHardwareInput(BOOL);

#endif	/* NOWH */

/****** Help support ********************************************************/

#ifndef NOHELP

BOOL API WinHelp(HWND hwndMain, LPCSTR lpszHelp, WORD usCommand, DWORD ulData);

/* WinHelp() commands */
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

typedef struct tagMULTIKEYHELP
{
    WORD    mkSize;
    BYTE    mkKeylist;
    BYTE    szKeyphrase[1];
} MULTIKEYHELP;


typedef struct
{
    int wStructSize;
    int x;
    int y;
    int dx;
    int dy;
    int wMax;
    char rgchMember[2];
} HELPWININFO;
typedef HELPWININFO NEAR *PHELPWININFO;
typedef HELPWININFO FAR  *LPHELPWININFO;


#endif /* NOHELP */

/****** Sound support ******************************************************/

#ifndef NOSOUND

int	API OpenSound(VOID);
VOID	API CloseSound(VOID);

int	API StartSound(VOID);
int	API StopSound(VOID);

int	API SetVoiceQueueSize(int, int);
int	API SetVoiceNote(int, int, int, int);
int	API SetVoiceAccent(int, int, int, int, int);
int	API SetVoiceEnvelope(int, int, int);
int	API SetVoiceSound(int, DWORD, int);

int	API SetVoiceThreshold(int, int);
int FAR* API GetThresholdEvent(VOID);
int	API GetThresholdStatus(VOID);

int	API SetSoundNoise(int, int);

/* SetSoundNoise() Sources */
#define S_PERIOD512   0     /* Freq = N/512 high pitch, less coarse hiss  */
#define S_PERIOD1024  1     /* Freq = N/1024				  */
#define S_PERIOD2048  2     /* Freq = N/2048 low pitch, more coarse hiss  */
#define S_PERIODVOICE 3     /* Source is frequency from voice channel (3) */
#define S_WHITE512    4     /* Freq = N/512 high pitch, less coarse hiss  */
#define S_WHITE1024   5     /* Freq = N/1024				  */
#define S_WHITE2048   6     /* Freq = N/2048 low pitch, more coarse hiss  */
#define S_WHITEVOICE  7     /* Source is frequency from voice channel (3) */

int	API WaitSoundState(int);

/* WaitSoundState() Constants */
#define S_QUEUEEMPTY	    0
#define S_THRESHOLD	    1
#define S_ALLTHRESHOLD	    2

int	API SyncAllVoices(VOID);
int	API CountVoiceNotes(int);

/* Accent Modes */
#define S_NORMAL      0
#define S_LEGATO      1
#define S_STACCATO    2

/* Error return values */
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

/****** Comm support ******************************************************/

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
#define EV_VALID	    0x3fff  /* ;Internal */

/* Escape Functions */
#define SETXOFF 	    1	    /* Simulate XOFF received	    */
#define SETXON		    2	    /* Simulate XON received	    */
#define SETRTS		    3	    /* Set RTS high		    */
#define CLRRTS		    4	    /* Set RTS low		    */
#define SETDTR		    5	    /* Set DTR high		    */
#define CLRDTR		    6	    /* Set DTR low		    */
#define RESETDEV	    7	    /* Reset device if possible     */

#define LPTx		    0x80    /* Set if ID is for LPT device  */

#ifndef NOWIN31

/* new escape functions */
#define GETMAXLPT	    8	    /* Max supported LPT id	    */
#define GETMAXCOM	    9	    /* Max supported COM id	    */
#define GETBASEIRQ	    10	    /* Get port base & irq for a port */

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
#define CBR_38400    0xFF1B
#define CBR_56000    0xFF1F
#define CBR_128000   0xFF23
#define CBR_256000   0xFF27

/* notifications passed in low word of lParam on WM_COMMNOTIFY messages */
#define CN_RECEIVE  0x01      /* bytes are available in the input queue */
#define CN_TRANSMIT 0x02      /* fewer than wOutTrigger bytes still	*/
			      /* remain in the output queue waiting	*/
			      /* to be transmitted.			*/
#define CN_EVENT    0x04      /* an enabled event has occurred		*/
#endif /* NOWIN31 */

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
typedef DCB FAR* LPDCB;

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

int	API BuildCommDCB(LPCSTR, DCB FAR*);

int	API OpenComm(LPCSTR, WORD, WORD);
int	API CloseComm(int);

int	API ReadComm(int, VOID FAR*, int);
int	API WriteComm(int, CONST VOID FAR*, int);
int	API UngetCommChar(int, char);
int	API FlushComm(int, int);
int	API TransmitCommChar(int, char);

int	API SetCommState(CONST DCB FAR*);
int	API GetCommState(int, DCB FAR*);
int	API GetCommError(int, COMSTAT FAR *);

int	API SetCommBreak(int);
int	API ClearCommBreak(int);

WORD FAR* API SetCommEventMask(int, WORD);
WORD	API GetCommEventMask(int, int);

LONG	API EscapeCommFunction(int, int);

#ifndef NOWIN31
BOOL	API EnableCommNotification(int, HWND, int, int);

#define WM_COMMNOTIFY		0x0044
#endif	/* NOWIN31 */

#endif /* USECOMM */

/****** Driver support ******************************************************/

#ifndef NOWIN31

#ifndef NODRIVERS

DECLARE_HANDLE(HDRVR);

/* Driver messages */
#define DRV_LOAD		0x0001
#define DRV_ENABLE		0x0002
#define DRV_OPEN		0x0003
#define DRV_CLOSE		0x0004
#define DRV_DISABLE		0x0005
#define DRV_FREE		0x0006
#define DRV_CONFIGURE		0x0007
#define DRV_QUERYCONFIGURE	0x0008
#define DRV_INSTALL		0x0009
#define DRV_REMOVE		0x000A
#define DRV_EXITSESSION         0x000B
#define DRV_POWER		0x000F
#define DRV_RESERVED		0x0800
#define DRV_USER		0x4000


/* LPARAM of DRV_CONFIGURE message */
typedef struct tagDRVCONFIGINFO {
    DWORD   dwDCISize;
    LPSTR   lpszDCISectionName;
    LPSTR   lpszDCIAliasName;
} DRVCONFIGINFO;
typedef DRVCONFIGINFO  NEAR *PDRVCONFIGINFO;
typedef DRVCONFIGINFO  FAR  *LPDRVCONFIGINFO;
/* Supported return values for DRV_CONFIGURE message */
#define DRVCNF_CANCEL		0x0000
#define DRVCNF_OK		0x0001
#define DRVCNF_RESTART		0x0002

LRESULT API DefDriverProc(DWORD dwDriverIdentifier, HDRVR driverID, WORD message, LPARAM lParam1, LPARAM lParam2);

HDRVR	API OpenDriver(LPCSTR szDriverName, LPCSTR szSectionName, LPARAM lParam2);
LRESULT API CloseDriver(HDRVR hDriver, LPARAM lParam1, LPARAM lParam2);

LRESULT API SendDriverMessage(HDRVR hDriver, WORD message, LPARAM lParam1, LPARAM lParam2);

HINSTANCE API GetDriverModuleHandle(HDRVR hDriver);

HDRVR	API GetNextDriver(HDRVR, DWORD);

/* GetNextDriver flags */
#define GND_FIRSTINSTANCEONLY	0x00000001
#define GND_REVERSE		0x00000002
#define GND_VALID		0x00000003  /* ;Internal */

typedef struct tagDRIVERINFOSTRUCT
{
    WORD    length;
    HDRVR   hDriver;
    HINSTANCE hModule;
    char    szAliasName[128];
} DRIVERINFOSTRUCT;
typedef DRIVERINFOSTRUCT FAR *LPDRIVERINFOSTRUCT;

BOOL	API GetDriverInfo(HDRVR, DRIVERINFOSTRUCT FAR*);

#endif /* !NODRIVERS */
#endif /* NOWIN31 */
#endif /* NOUSER */
