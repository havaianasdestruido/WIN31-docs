1,59c1,7
< /****************************************************************************\
< *									     *
< *  WINDOWS.H - Windows APIs, types, and definitions			     *
< *									     *
< *	       Version 3.10 BETA II					     *
< *									     *
< ******************************************************************************
< *
< * The following symbols control inclusion of various parts of this file:
< *
< *  #define:	       To include:
< *
< *  OEMRESOURCE	     - OEM Resource values
< *  USECOMM	     - Include COMM driver routines
< *
< *  #define:	       To prevent inclusion of:
< *
< *  NOWIN31           - New Windows 3.1 APIs
< *  NOGDICAPMASKS     - CC_*, LC_*, PC_*, CP_*, TC_*, RC_
< *  NOVIRTUALKEYCODES - VK_*
< *  NOWINMESSAGES     - WM_*, EM_*, LB_*, CB_*
< *  NOWINSTYLES	     - WS_*, CS_*, ES_*, LBS_*, SBS_*, CBS_*
< *  NOSYSMETRICS      - SM_*
< *  NOMENUS	     - MF_*
< *  NOICONS	     - IDI_*
< *  NOKEYSTATES	     - MK_*
< *  NOSYSCOMMANDS     - SC_*
< *  NORASTEROPS	     - Binary and Tertiary raster ops
< *  NOSHOWWINDOW      - SW_*
< *  NOATOM	     - Atom Manager routines
< *  NOCLIPBOARD	     - Clipboard routines
< *  NOCOLOR	     - Screen colors
< *  NOCTLMGR	     - Control and Dialog routines
< *  NODRAWTEXT	     - DrawText() and DT_*
< *  NOGDI	     - All GDI defines and routines
< *  NOKERNEL	     - All KERNEL defines and routines
< *  NOUSER	     - All USER defines and routines
< *  NOMB 	     - MB_* and MessageBox()
< *  NOMEMMGR	     - GMEM_*, LMEM_*, GHND, LHND, associated routines
< *  NOMETAFILE	     - typedef METAFILEPICT
< *  NOMINMAX	     - Macros min(a,b) and max(a,b)
< *  NOMSG	     - typedef MSG and associated routines
< *  NOOPENFILE	     - OpenFile(), OemToAnsi, AnsiToOem, and OF_*
< *  NOSCROLL	     - SB_* and scrolling routines
< *  NOSOUND	     - Sound driver routines
< *  NOTEXTMETRIC      - typedef TEXTMETRIC and associated routines
< *  NOWH 	     - SetWindowsHook and WH_*
< *  NOWINOFFSETS      - GWL_*, GCL_*, associated routines
< *  NOHELP	     - Help engine interface.
< *  NOPROFILER	     - Profiler interface.
< *  NODEFERWINDOWPOS  - DeferWindowPos routines
< *  NODRIVERS	     - Installable driver defines
< *  NODBCS	     - DBCS support stuff.
< *  NOSYSTEMPARAMSINFO- SystemParameterInfo (SPI_*)
< *  NOSCALABLEFONT    - Scalable font prototypes and data structures
< *  NOGDIOBJ	     - GDI objects including pens, brushes and logfonts.
< *  NOBITMAP	     - GDI bitmaps
< *
< \****************************************************************************/
---
> /****************************************************************************/
> /*									    */
> /*  WINDOWS.H -  INTERNAL MICROSOFT CONFIDENTIAL VERSION        	    */
> /*									    */
> /*	Include file for Windows 3.0 applications			    */
> /*									    */
> /****************************************************************************/
60a9,49
> /*  If defined, the following flags inhibit definition
>  *     of the indicated items.
>  *
>  *  NOGDICAPMASKS     - CC_*, LC_*, PC_*, CP_*, TC_*, RC_
>  *  NOVIRTUALKEYCODES - VK_*
>  *  NOWINMESSAGES     - WM_*, EM_*, LB_*, CB_*
>  *  NOWINSTYLES       - WS_*, CS_*, ES_*, LBS_*, SBS_*, CBS_*
>  *  NOSYSMETRICS      - SM_*
>  *  NOMENUS	      - MF_*
>  *  NOICONS	      - IDI_*
>  *  NOKEYSTATES       - MK_*
>  *  NOSYSCOMMANDS     - SC_*
>  *  NORASTEROPS       - Binary and Tertiary raster ops
>  *  NOSHOWWINDOW      - SW_*
>  *  OEMRESOURCE       - OEM Resource values
>  *  NOATOM	      - Atom Manager routines
>  *  NOCLIPBOARD       - Clipboard routines
>  *  NOCOLOR	      - Screen colors
>  *  NOCTLMGR	      - Control and Dialog routines
>  *  NODRAWTEXT	      - DrawText() and DT_*
>  *  NOGDI	      - All GDI defines and routines
>  *  NOKERNEL	      - All KERNEL defines and routines
>  *  NOUSER	      - All USER defines and routines
>  *  NOMB	      - MB_* and MessageBox()
>  *  NOMEMMGR	      - GMEM_*, LMEM_*, GHND, LHND, associated routines
>  *  NOMETAFILE	      - typedef METAFILEPICT
>  *  NOMINMAX	      - Macros min(a,b) and max(a,b)
>  *  NOMSG	      - typedef MSG and associated routines
>  *  NOOPENFILE	      - OpenFile(), OemToAnsi, AnsiToOem, and OF_*
>  *  NOSCROLL	      - SB_* and scrolling routines
>  *  NOSOUND	      - Sound driver routines
>  *  NOTEXTMETRIC      - typedef TEXTMETRIC and associated routines
>  *  NOWH	      - SetWindowsHook and WH_*
>  *  NOWINOFFSETS      - GWL_*, GCL_*, associated routines
>  *  NOCOMM	      - COMM driver routines
>  *  NOKANJI	      - Kanji support stuff.
>  *  NOHELP            - Help engine interface.
>  *  NOPROFILER	      - Profiler interface.
>  *  NODEFERWINDOWPOS  - DeferWindowPos routines
>  */
> 
62c51,52
< /* Don't include things that RC.EXE can't parse */
---
> 
> /* Turn off a bunch of stuff to ensure that RC files compile OK. */
76,77c66,68
< #define NODBCS
< #define NOSYSTEMPARAMSINFO
---
> #define NOCOMM
> #define NOKANJI
> 
80d70
< /******* Common definitions and typedefs ***********************************/
82c72,74
< #define VOID		    void
---
> /*--------------------------------------------------------------------------*/
> /*  General Purpose Defines						    */
> /*--------------------------------------------------------------------------*/
84,101c76
< #define FAR		    _far
< #define NEAR		    _near
< #define PASCAL		    _pascal
< #define CDECL		    _cdecl
< #define CONST		    const
< #define _HUGE		    _huge
< 
< #ifdef BUILDDLL 				/* ;Internal */
< #define API		    _loadds _far _pascal  /* ;Internal */
< #define CALLBACK	    _loadds _far _pascal  /* ;Internal */
< #else						/* ;Internal */
< #define API		    _far _pascal
< #define CALLBACK	    _far _pascal
< #endif						/* ;Internal */
< 
< /****** Simple types & common helper macros *********************************/
< 
< typedef int		    BOOL;
---
> #define NULL		    0
105,107c80,84
< typedef unsigned char	    BYTE;
< typedef unsigned int	    WORD;
< typedef unsigned long	    DWORD;
---
> #define FAR		    far
> #define NEAR		    near
> #define LONG		    long
> #define VOID		    void
> #define PASCAL		    pascal
109,124d85
< typedef unsigned int	    UINT;
< 
< #ifdef STRICT
< typedef signed long	    LONG;
< #else
< #define LONG long
< #endif
< 
< #define LOBYTE(w)	    ((BYTE)(w))
< #define HIBYTE(w)	    ((BYTE)(((WORD)(w) >> 8) & 0xFF))
< 
< #define LOWORD(l)	    ((WORD)(DWORD)(l))
< #define HIWORD(l)	    ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))
< 
< #define MAKELONG(low, high) ((LONG)(((WORD)(low)) | ((DWORD)((WORD)(high))) << 16))
< 
125a87
> 
128a91
> 
131a95
> 
134,143c98,102
< /* Types use for passing & returning polymorphic values */
< #ifdef STRICT
< typedef struct _WPARAM_ _near* WPARAM;
< typedef struct _LPARAM_ _far*  LPARAM;
< typedef struct _LRESULT_ _far* LRESULT;
< #else
< typedef WORD WPARAM;
< typedef LONG LPARAM;
< typedef LONG LRESULT;
< #endif
---
> #define MAKELONG(a, b)	    ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
> #define LOWORD(l)	    ((WORD)(l))
> #define HIWORD(l)	    ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))
> #define LOBYTE(w)	    ((BYTE)(w))
> #define HIBYTE(w)	    ((BYTE)(((WORD)(w) >> 8) & 0xFF))
145,146c104,121
< #define MAKELPARAM(low, high)	((LPARAM)MAKELONG(low, high))
< #define MAKELRESULT(low, high)	((LRESULT)MAKELONG(low, high))
---
> typedef int		    BOOL;
> typedef unsigned char	    BYTE;
> typedef unsigned int	    WORD;
> typedef unsigned long	    DWORD;
> typedef char near	    *PSTR;
> typedef char near	    *NPSTR;
> typedef char far	    *LPSTR;
> typedef BYTE near	    *PBYTE;
> typedef BYTE far	    *LPBYTE;
> typedef int near	    *PINT;
> typedef int far 	    *LPINT;
> typedef WORD near	    *PWORD;
> typedef WORD far	    *LPWORD;
> typedef long near	    *PLONG;
> typedef long far	    *LPLONG;
> typedef DWORD near	    *PDWORD;
> typedef DWORD far	    *LPDWORD;
> typedef void far	    *LPVOID;
148,151c123,125
< /****** Common pointer types ************************************************/
< 
< #ifndef NULL
< #define NULL		    0
---
> #ifndef WIN_INTERNAL
> typedef WORD		    HANDLE;
> typedef HANDLE		    HWND;
154,200c128,130
< #define SZ		    char
< 
< typedef SZ NEAR*	    PSTR;
< typedef SZ NEAR*	    NPSTR;
< typedef SZ FAR* 	    LPSTR;
< typedef CONST SZ FAR*	    LPCSTR;
< 
< typedef BYTE NEAR*	    PBYTE;
< typedef BYTE FAR*	    LPBYTE;
< 
< typedef int NEAR*	    PINT;
< typedef int FAR*	    LPINT;
< 
< typedef WORD NEAR*	    PWORD;
< typedef WORD FAR*	    LPWORD;
< 
< typedef long NEAR*	    PLONG;
< typedef long FAR*	    LPLONG;
< 
< typedef DWORD NEAR*	    PDWORD;
< typedef DWORD FAR*	    LPDWORD;
< 
< typedef VOID FAR*	    LPVOID;
< 
< #define MAKELP(sel, off)    ((VOID FAR*)MAKELONG(off, sel))
< #define SELECTOROF(lp)	    HIWORD(lp)
< #define OFFSETOF(lp)	    LOWORD(lp)
< 
< #define FIELDOFFSET(type, field)    ((WORD)(&((type NEAR*)1)->field)-1)
< 
< /****** Common handle types *************************************************/
< 
< #ifdef STRICT
< typedef VOID NEAR*		HANDLE;
< #define DECLARE_HANDLE(name)	typedef struct _##name##_ NEAR* name
< #else	    /* STRICT */
< typedef WORD			HANDLE;
< #define DECLARE_HANDLE(name)	typedef WORD name
< #endif	    /* !STRICT */
< 
< typedef HANDLE* 	    PHANDLE;
< typedef HANDLE NEAR*	    SPHANDLE;
< typedef HANDLE FAR*	    LPHANDLE;
< 
< typedef HANDLE		    HGLOBAL;
< typedef HANDLE		    HLOCAL;
< 
---
> typedef HANDLE		    *PHANDLE;
> typedef HANDLE NEAR	    *SPHANDLE;
> typedef HANDLE FAR	    *LPHANDLE;
202a133,134
> typedef int (FAR PASCAL *FARPROC)();
> typedef int (NEAR PASCAL *NEARPROC)();
204c136,146
< typedef WORD                ATOM;
---
> typedef HANDLE		    HSTR;
> typedef HANDLE		    HICON;
> typedef HANDLE		    HDC;
> typedef HANDLE		    HMENU;
> typedef HANDLE		    HPEN;
> typedef HANDLE		    HFONT;
> typedef HANDLE		    HBRUSH;
> typedef HANDLE		    HBITMAP;
> typedef HANDLE		    HCURSOR;
> typedef HANDLE		    HRGN;
> typedef HANDLE		    HPALETTE;
206,217d147
< #ifdef STRICT
< typedef VOID (FAR PASCAL*   FARPROC)(VOID);
< typedef VOID (NEAR PASCAL*  NEARPROC)(VOID);
< #else
< typedef int (FAR PASCAL*    FARPROC)();
< typedef int (NEAR PASCAL*   NEARPROC)();
< #endif
< 
< DECLARE_HANDLE(HSTR);
< 
< /****** Common structures ***************************************************/
< 
219a150
> #ifndef WIN_INTERNAL
221c152
< {
---
>   {
226c157,159
< } RECT;
---
>   } RECT;
> #endif
> 
232c165
< {
---
>   {
235c168
< } POINT;
---
>   } POINT;
240d172
< #define MAKEPOINT(l)	    (*((POINT FAR*)&(l)))
242c174,176
< /****** KERNEL typedefs, structures, and functions **************************/
---
> /*--------------------------------------------------------------------------*/
> /*  KERNEL Section							    */
> /*--------------------------------------------------------------------------*/
246c180,202
< /****** System Information **************************************************/
---
> /* Loader Routines */
> WORD	FAR PASCAL GetVersion(void);
> WORD	FAR PASCAL GetNumTasks(void);
> HANDLE	FAR PASCAL GetCodeHandle(FARPROC);
> void    FAR PASCAL GetCodeInfo(FARPROC lpProc, LPVOID lpSegInfo);
> HANDLE	FAR PASCAL GetModuleHandle(LPSTR);
> int	FAR PASCAL GetModuleUsage(HANDLE);
> int	FAR PASCAL GetModuleFileName(HANDLE, LPSTR, int);
> int	FAR PASCAL GetInstanceData(HANDLE, NPSTR, int);
> FARPROC FAR PASCAL GetProcAddress(HANDLE, LPSTR);
> FARPROC FAR PASCAL MakeProcInstance(FARPROC, HANDLE);
> void	FAR PASCAL FreeProcInstance(FARPROC);
> HANDLE	FAR PASCAL LoadLibrary(LPSTR);
> HANDLE  FAR PASCAL LoadModule(LPSTR, LPVOID);
> BOOL    FAR PASCAL FreeModule(HANDLE);
> void	FAR PASCAL FreeLibrary(HANDLE);
> DWORD   FAR PASCAL GetFreeSpace(WORD);
> WORD	FAR PASCAL WinExec(LPSTR, WORD);
> void    FAR PASCAL DebugBreak();
> void    FAR PASCAL OutputDebugString(LPSTR);
> void    FAR PASCAL SwitchStackBack();
> void    FAR PASCAL SwitchStackTo(WORD, WORD, WORD);
> WORD    FAR PASCAL GetCurrentPDB(void);
248c204
< DWORD	API GetVersion(VOID);
---
> #ifndef NOOPENFILE
250,251c206,217
< DWORD	API GetFreeSpace(WORD);
< WORD	API GetCurrentPDB(VOID);
---
> /* OpenFile() Structure */
> typedef struct tagOFSTRUCT
>   {
>     BYTE	cBytes;
>     BYTE	fFixedDisk;
>     WORD	nErrCode;
>     BYTE	reserved[4];
>     BYTE	szPathName[128];
>   } OFSTRUCT;
> typedef OFSTRUCT	    *POFSTRUCT;
> typedef OFSTRUCT NEAR	    *NPOFSTRUCT;
> typedef OFSTRUCT FAR	    *LPOFSTRUCT;
253,254c219,235
< WORD	API GetWindowsDirectory(LPSTR, WORD);
< WORD	API GetSystemDirectory(LPSTR, WORD);
---
> /* OpenFile() Flags */
> #define OF_READ 	    0x0000
> #define OF_WRITE	    0x0001
> #define OF_READWRITE	    0x0002
> #define OF_SHARE_COMPAT	    0x0000
> #define OF_SHARE_EXCLUSIVE  0x0010
> #define OF_SHARE_DENY_WRITE 0x0020
> #define OF_SHARE_DENY_READ  0x0030
> #define OF_SHARE_DENY_NONE  0x0040
> #define OF_PARSE	    0x0100
> #define OF_DELETE	    0x0200
> #define OF_VERIFY	    0x0400
> #define OF_CANCEL	    0x0800
> #define OF_CREATE	    0x1000
> #define OF_PROMPT	    0x2000
> #define OF_EXIST	    0x4000
> #define OF_REOPEN	    0x8000
256,258c237
< #ifndef NOWIN31
< WORD	API GetFreeSystemResources(WORD);
< #endif
---
> int  FAR PASCAL OpenFile(LPSTR, LPOFSTRUCT, WORD);
260c239,240
< DWORD	API GetWinFlags(VOID);
---
> /* GetTempFileName() Flags */
> #define TF_FORCEDRIVE	    (BYTE)0x80
262,278c242,244
< #define WF_PMODE	0x0001
< #define WF_CPU286	0x0002
< #define WF_CPU386	0x0004
< #define WF_CPU486	0x0008
< #define WF_STANDARD	0x0010
< #define WF_WIN286	0x0010
< #define WF_ENHANCED	0x0020
< #define WF_WIN386	0x0020
< #define WF_CPU086	0x0040
< #define WF_CPU186	0x0080
< #define WF_LARGEFRAME	0x0100
< #define WF_SMALLFRAME	0x0200
< #define WF_80x87	0x0400
< #define WF_PAGING	0x0800
< #define WF_WLO          0x8000
< 	   		   
< LPSTR	API GetDOSEnvironment(VOID);
---
> BYTE FAR PASCAL GetTempDrive(BYTE);
> int  FAR PASCAL GetTempFileName(BYTE, LPSTR, WORD, LPSTR);
> WORD FAR PASCAL SetHandleCount(WORD);
280,282c246,250
< DWORD	API GetCurrentTime(VOID);
< DWORD	API GetTickCount(VOID);
< DWORD	API GetTimerResolution(VOID);
---
> WORD FAR PASCAL GetDriveType(int);
> /* GetDriveType return values */
> #define DRIVE_REMOVABLE 2
> #define DRIVE_FIXED     3
> #define DRIVE_REMOTE    4
284c252
< /****** Error handling ******************************************************/
---
> #endif /* NOOPENFILE */
286,524d253
< #ifndef NOWIN31
< 
< VOID API LogError(WORD err, VOID FAR* lpInfo);
< VOID API LogParamError(WORD err, FARPROC lpfn, VOID FAR* param);
< 
< /****** LogParamError/LogError values */
< 
< /* Error modifier bits */
< 
< #define ERR_WARNING		0x8000
< #define ERR_PARAM		0x4000
< 
< /* Internal error value masks */	    /* ;Internal */
< #define ERR_TYPE_MASK		0x0fff	    /* ;Internal */
< #define ERR_FLAGS_MASK		0xc000	    /* ;Internal */
< 					    /* ;Internal */
< #define ERR_SIZE_MASK		0x3000
< #define ERR_SIZE_SHIFT		12
< #define ERR_BYTE                0x1000
< #define ERR_WORD                0x2000
< #define ERR_DWORD               0x3000
< 					    /* ;Internal */
< /* Error option flags (set by [kernel] ErrorOptions win.ini variable) *//* ;Internal */
< 					    /* ;Internal */
< #define ERO_PARAM_ERROR_BREAK	0x0001	    /* ;Internal */
< #define ERO_BUFFER_FILL 	0x0002	    /* ;Internal */
< 
< /****** LogParamError() values */
< 
< /* Generic parameter values */
< #define ERR_BAD_VALUE           0x6001
< #define ERR_BAD_FLAGS           0x6002
< #define ERR_BAD_INDEX           0x6003
< #define ERR_BAD_DVALUE		0x7004
< #define ERR_BAD_DFLAGS		0x7005
< #define ERR_BAD_DINDEX		0x7006
< #define ERR_BAD_PTR		0x7007
< #define ERR_BAD_FUNC_PTR	0x7008
< #define ERR_BAD_SELECTOR        0x6009
< #define ERR_BAD_STRING_PTR	0x700a
< #define ERR_BAD_HANDLE          0x600b
< 
< /* KERNEL parameter errors */
< #define ERR_BAD_HINSTANCE       0x6020
< #define ERR_BAD_HMODULE         0x6021
< #define ERR_BAD_GLOBAL_HANDLE   0x6022
< #define ERR_BAD_LOCAL_HANDLE    0x6023
< #define ERR_BAD_ATOM            0x6024
< #define ERR_BAD_HFILE           0x6025
< 
< /* USER parameter errors */
< #define ERR_BAD_HWND            0x6040
< #define ERR_BAD_HMENU           0x6041
< #define ERR_BAD_HCURSOR         0x6042
< #define ERR_BAD_HICON           0x6043
< #define ERR_BAD_HDWP            0x6044
< #define ERR_BAD_CID             0x6045
< #define ERR_BAD_HDRVR           0x6046
< 
< /* GDI parameter errors */
< #define ERR_BAD_COORDS		0x7060
< #define ERR_BAD_GDI_OBJECT      0x6061
< #define ERR_BAD_HDC             0x6062
< #define ERR_BAD_HPEN            0x6063
< #define ERR_BAD_HFONT           0x6064
< #define ERR_BAD_HBRUSH          0x6065
< #define ERR_BAD_HBITMAP         0x6066
< #define ERR_BAD_HRGN            0x6067
< #define ERR_BAD_HPALETTE        0x6068
< #define ERR_BAD_HMETAFILE       0x6069
< 
< /* Debug fill constants */
< 
< #define DBGFILL_ALLOC		0xfd
< #define DBGFILL_FREE		0xfb
< #define DBGFILL_BUFFER		0xf9
< #define DBGFILL_STACK		0xf7
< 
< /**** LogError() values */
< 
< /* KERNEL errors */
< #define ERR_GALLOC              0x0001  /* GlobalAlloc Failed */
< #define ERR_GREALLOC            0x0002  /* GlobalReAlloc Failed */
< #define ERR_GLOCK               0x0003  /* GlobalLock Failed */
< #define ERR_LALLOC              0x0004  /* LocalAlloc Failed */
< #define ERR_LREALLOC            0x0005  /* LocalReAlloc Failed */
< #define ERR_LLOCK               0x0006  /* LocalLock Failed */
< #define ERR_ALLOCRES            0x0007  /* AllocResource Failed */
< #define ERR_LOCKRES             0x0008  /* LockResource Failed */
< #define ERR_LOADMODULE          0x0009  /* LoadModule failed  */
< 
< /* USER errors */
< #define ERR_CREATEDLG           0x0040  /* Create Dlg failure due to LoadMenu failure */
< #define ERR_CREATEDLG2          0x0041  /* Create Dlg failure due to CreateWindow Failure */
< #define ERR_REGISTERCLASS       0x0042  /* RegisterClass failure due to Class already registered */
< #define ERR_DCBUSY              0x0043  /* DC Cache is full */
< #define ERR_CREATEWND           0x0044  /* Create Wnd failed due to class not found */
< #define ERR_STRUCEXTRA          0x0045  /* Unallocated Extra space is used */
< #define ERR_LOADSTR             0x0046  /* LoadString() failed */
< #define ERR_LOADMENU            0x0047  /* LoadMenu Failed     */
< #define ERR_NESTEDBEGINPAINT    0x0048  /* Nested BeginPaint() calls */
< #define ERR_BADINDEX            0x0049  /* Bad index to Get/Set Class/Window Word/Long */
< #define ERR_CREATEMENU          0x004a  /* Error creating menu */
< 
< /* GDI errors */
< #define ERR_CREATEDC            0x0080  /* CreateDC/CreateIC etc., failure */
< #define ERR_CREATEMETA          0x0081  /* CreateMetafile failure */
< #define ERR_DELOBJSELECTED      0x0082  /* Bitmap being deleted is selected into DC */
< #define ERR_SELBITMAP           0x0083  /* Bitmap being selected is already selected elsewhere */
< 
< #endif	/* NOWIN31 */
< 
< VOID	API FatalExit(int);
< VOID	API FatalAppExit(WORD, LPCSTR);
< 
< BOOL	API ExitWindows(DWORD dwReturnCode, WORD wReserved);
< 
< #define EW_RESTARTWINDOWS 0x42
< #ifndef NOWIN31
< #define EW_REBOOTSYSTEM   0x43
< #endif /* NOWIN31 */
< 
< VOID	API DebugBreak(VOID);
< VOID	API OutputDebugString(LPCSTR);
< 
< /* SetErrorMode() constants */
< #define SEM_FAILCRITICALERRORS  0x0001
< #define SEM_NOGPFAULTERRORBOX   0x0002
< #define SEM_NOOPENFILEERRORBOX  0x8000
< 
< WORD	API SetErrorMode(WORD);
< 
< /****** Profiling support ***************************************************/
< 
< #ifndef NOPROFILER
< 
< /* function declarations for profiler routines contained in Windows libraries */
< int	API ProfInsChk(VOID);
< VOID	API ProfSetup(int,int);
< VOID	API ProfSampRate(int,int);
< VOID	API ProfStart(VOID);
< VOID	API ProfStop(VOID);
< VOID	API ProfClear(VOID);
< VOID	API ProfFlush(VOID);
< VOID	API ProfFinish(VOID);
< 
< #endif /* NOPROFILER */
< 
< /****** Catch/Throw and stack management ************************************/
< 
< typedef WORD	  CATCHBUF[9];
< typedef WORD FAR* LPCATCHBUF;
< 
< int	API Catch(WORD FAR*);
< VOID	API Throw(CONST WORD FAR*, int);
< 
< VOID	API SwitchStackBack(VOID);
< VOID	API SwitchStackTo(WORD, WORD, WORD);
< 
< /****** Module Management ***************************************************/
< 
< #endif	/* NOKERNEL */
< 
< DECLARE_HANDLE(HINSTANCE);
< 
< #ifndef NOKERNEL
< 
< #define HINSTANCE_ERROR ((HINSTANCE)32)
< 
< typedef HINSTANCE HMODULE;  /* HMODULEs can be used in place of HINSTANCEs */
< 
< LONG	API GetExpWinVer(HINSTANCE);  /* ;Internal */
< 
< HINSTANCE   API LoadModule(LPCSTR, LPVOID);
< BOOL	    API FreeModule(HINSTANCE);
< 
< HINSTANCE   API LoadLibrary(LPCSTR);
< VOID	    API FreeLibrary(HINSTANCE);
< 
< WORD	API WinExec(LPCSTR, WORD);
< 
< HMODULE API GetModuleHandle(LPCSTR);
< #define     GetInstanceModule(hInstance) \
< 		GetModuleHandle((LPCSTR)MAKELP(NULL, hInstance))
< 
< int	API GetModuleUsage(HINSTANCE);
< int	API GetModuleFileName(HINSTANCE, LPSTR, int);
< 
< FARPROC API GetProcAddress(HINSTANCE, LPCSTR);
< 
< int	API GetInstanceData(HINSTANCE, NPSTR, int);
< 
< HGLOBAL API GetCodeHandle(FARPROC);
< 
< typedef struct tagSEGINFO
< {
<     WORD offSegment;
<     WORD cbSegment;
<     WORD flags;
<     WORD cbAlloc;
<     WORD reserved[4];
< } SEGINFO;
< typedef SEGINFO FAR* LPSEGINFO;
< 
< VOID	API GetCodeInfo(FARPROC lpProc, SEGINFO FAR* lpSegInfo);
< 
< FARPROC API MakeProcInstance(FARPROC, HINSTANCE);
< VOID	API FreeProcInstance(FARPROC);
< 
< LONG	API SetSwapAreaSize(WORD);
< VOID	API SwapRecording(WORD);
< VOID	API ValidateCodeSegments(VOID);
< 
< /* Windows Exit Procedure flag values */
< #define	WEP_SYSTEM_EXIT	1
< #define	WEP_FREE_DLL	0
< 
< /****** Task Management *****************************************************/
< 
< #endif	/* NOKERNEL */
< 
< DECLARE_HANDLE(HTASK);
< 
< #ifndef NOKERNEL
< 
< WORD	API GetNumTasks(VOID);
< 
< #ifndef NOWIN31
< BOOL	API IsTask(HTASK);
< #endif
< 
< HTASK	API GetCurrentTask(VOID);
< int	API SetPriority(HTASK, int);	 /* ;Internal */
< 
< VOID	API Yield(VOID);
< VOID	API DirectedYield(HTASK);
< 
< /****** Global memory management ********************************************/
< 
528d256
< 
545c273
< #define GlobalDiscard(h)    GlobalReAlloc(h, 0L, GMEM_MOVEABLE)
---
> #define GlobalDiscard(h) GlobalReAlloc(h, 0L, GMEM_MOVEABLE)
547,549c275,293
< HGLOBAL API GlobalAlloc(WORD, DWORD);
< HGLOBAL API GlobalReAlloc(HGLOBAL, DWORD, WORD);
< HGLOBAL API GlobalFree(HGLOBAL);
---
> HANDLE FAR PASCAL GlobalAlloc(WORD, DWORD);
> DWORD  FAR PASCAL GlobalCompact(DWORD);
> HANDLE FAR PASCAL GlobalFree(HANDLE);
> DWORD  FAR PASCAL GlobalHandle(WORD);
> LPSTR  FAR PASCAL GlobalLock(HANDLE);
> HANDLE FAR PASCAL GlobalReAlloc(HANDLE, DWORD, WORD);
> DWORD  FAR PASCAL GlobalSize(HANDLE);
> BOOL   FAR PASCAL GlobalUnlock(HANDLE);
> WORD   FAR PASCAL GlobalFlags(HANDLE);
> LPSTR  FAR PASCAL GlobalWire(HANDLE);
> BOOL   FAR PASCAL GlobalUnWire(HANDLE);
> BOOL   FAR PASCAL GlobalUnlock(HANDLE);
> HANDLE FAR PASCAL GlobalLRUNewest(HANDLE);
> HANDLE FAR PASCAL GlobalLRUOldest(HANDLE);
> VOID   FAR PASCAL GlobalNotify(FARPROC);
> WORD   FAR PASCAL GlobalPageLock(HANDLE);
> WORD   FAR PASCAL GlobalPageUnlock(HANDLE);
> VOID   FAR PASCAL GlobalFix(HANDLE);
> BOOL   FAR PASCAL GlobalUnfix(HANDLE);
551,565c295
< DWORD	API GlobalDosAlloc(DWORD);
< WORD	API GlobalDosFree(WORD);
< 
< #ifdef STRICT
< VOID FAR* API GlobalLock(HGLOBAL);
< #else
< char FAR* API GlobalLock(HGLOBAL);
< #endif
< 
< BOOL	API GlobalUnlock(HGLOBAL);
< 
< DWORD	API GlobalSize(HGLOBAL);
< DWORD	API GlobalHandle(WORD);
< 
< /* GlobalFlags return flags (in addition to GMEM_DISCARDABLE) */
---
> /* Flags returned by GlobalFlags (in addition to GMEM_DISCARDABLE) */
568d297
< WORD	API GlobalFlags(HGLOBAL);
570,574c299,300
< #ifdef STRICT
< VOID FAR* API GlobalWire(HGLOBAL);
< #else
< char FAR* API GlobalWire(HGLOBAL);
< #endif
---
> #define LockData(dummy)     LockSegment(0xFFFF)
> #define UnlockData(dummy)   UnlockSegment(0xFFFF)
576c302,303
< BOOL	API GlobalUnWire(HGLOBAL);
---
> HANDLE FAR PASCAL LockSegment(WORD);
> HANDLE FAR PASCAL UnlockSegment(WORD);
578,637d304
< WORD	API GlobalPageLock(HGLOBAL);
< WORD	API GlobalPageUnlock(HGLOBAL);
< 
< VOID	API GlobalFix(HGLOBAL);
< BOOL	API GlobalUnfix(HGLOBAL);
< 
< HGLOBAL API GlobalLRUNewest(HGLOBAL);
< HGLOBAL API GlobalLRUOldest(HGLOBAL);
< 
< DWORD	API GlobalCompact(DWORD);
< 
< #ifdef STRICT
< typedef BOOL (FAR PASCAL* GNOTIFYPROC)(HGLOBAL);
< #else
< typedef FARPROC GNOTIFYPROC;
< #endif
< 
< VOID	API GlobalNotify(GNOTIFYPROC);
< 
< HGLOBAL API LockSegment(WORD);
< BOOL	API UnlockSegment(WORD);
< 
< #define LockData(dummy)     LockSegment(~0)
< #define UnlockData(dummy)   UnlockSegment(~0)
< 
< #define     GlobalAllocPtr(flags, cb)	\
<     (GlobalLock(GlobalAlloc((flags), (cb))))
< #define     GlobalReAllocPtr(lp, cbNew, flags)	\
<     (GlobalUnlockPtr(lp), GlobalLock(GlobalReAlloc((HGLOBAL)SELECTOROF(lp), (cbNew), (flags))))
< #define     GlobalFreePtr(lp)		\
<     (GlobalUnlockPtr(lp), (BOOL)GlobalFree((HGLOBAL)SELECTOROF(lp)))
< #define     GlobalLockPtr(lp)		\
<     ((BOOL)SELECTOROF(GlobalLock((HGLOBAL)SELECTOROF(lp))))
< #define     GlobalUnlockPtr(lp) 	\
<     GlobalUnlock((HGLOBAL)SELECTOROF(lp))
< 
< WORD	API AllocSelector(WORD);
< WORD	API FreeSelector(WORD);
< WORD	API AllocDStoCSAlias(WORD);
< WORD	API ChangeSelector(WORD sourceSel, WORD destSel);
< DWORD	API GetSelectorBase(WORD);
< WORD	API SetSelectorBase(WORD, DWORD);
< DWORD	API GetSelectorLimit(WORD);
< WORD	API SetSelectorLimit(WORD, DWORD);
< 
< VOID	API LimitEmsPages(DWORD);
< 
< VOID	API ValidateFreeSpaces(VOID);
< 
< /* Low system memory notification message */
< #define WM_COMPACTING       0x0041
< 
< /* VOID Cls_OnCompacting(HWND hwnd, WORD compactRatio); */
< #define ON_WM_COMPACTING(fn, hwnd, wParam, lParam) \
<     case WM_COMPACTING: (fn)((hwnd), (WORD)(wParam)); return 0L
< #define FORWARD_WM_COMPACTING(fn, hwnd, compactRatio) \
<     (VOID)(fn)((hwnd), WM_COMPACTING, (WPARAM)(WORD)(compactRatio), 0L)
< 
< /***** Local Memory Management */
< 
653c320,326
< extern WORD NEAR * PASCAL pLocalHeap;			/* ;Internal */
---
> #define LNOTIFY_OUTOFMEM    0
> #define LNOTIFY_MOVE	    1
> #define LNOTIFY_DISCARD     2
> 
> WORD NEAR * PASCAL pLocalHeap;
> 
> #define LocalDiscard(h)     LocalReAlloc(h, 0, LMEM_MOVEABLE)
654a328
> #define LocalHandleDelta(d) ((d) ? (*(pLocalHeap+9) = (d)) : *(pLocalHeap+9))	/* ;Internal */
657c331,342
< #define LocalDiscard(h)     LocalReAlloc(h, 0, LMEM_MOVEABLE)
---
> HANDLE	FAR PASCAL LocalAlloc(WORD, WORD);
> WORD	FAR PASCAL LocalCompact(WORD);
> HANDLE	FAR PASCAL LocalFree(HANDLE);
> HANDLE	FAR PASCAL LocalHandle(WORD);
> BOOL    FAR PASCAL LocalInit( WORD, WORD, WORD);
> char NEAR * FAR PASCAL LocalLock(HANDLE);
> FARPROC FAR PASCAL LocalNotify(FARPROC);
> HANDLE	FAR PASCAL LocalReAlloc(HANDLE, WORD, WORD);
> WORD	FAR PASCAL LocalSize(HANDLE);
> BOOL	FAR PASCAL LocalUnlock(HANDLE);
> WORD	FAR PASCAL LocalFlags(HANDLE);
> WORD	FAR PASCAL LocalShrink(HANDLE, WORD);
659,676c344
< 
< HLOCAL	API LocalAlloc(WORD, WORD);
< HLOCAL	API LocalReAlloc(HLOCAL, WORD, WORD);
< HLOCAL	API LocalFree(HLOCAL);
< 
< #ifdef STRICT
< VOID NEAR* API LocalLock(HLOCAL);
< #else
< char NEAR* API LocalLock(HLOCAL);
< #endif
< 
< BOOL	API LocalUnlock(HLOCAL);
< 
< WORD	API LocalSize(HLOCAL);
< HLOCAL	API LocalHandle(WORD);
< WORD	API LocalHandleDelta(WORD);		 /* ;Internal */
< 
< /* LocalFlags return flags (in addition to LMEM_DISCARDABLE) */
---
> /* Flags returned by LocalFlags (in addition to LMEM_DISCARDABLE) */
679d346
< WORD	API LocalFlags(HLOCAL);
681,697d347
< BOOL	API LocalInit(HGLOBAL, WORD, WORD);
< WORD	API LocalCompact(WORD);
< WORD	API LocalShrink(HLOCAL, WORD);
< 
< /* LocalNotify callback */					    /* ;Internal */
< #ifdef STRICT							    /* ;Internal */
< typedef BOOL (FAR PASCAL* LNOTIFYPROC)(WORD, HLOCAL, VOID NEAR*);   /* ;Internal */
< #else								    /* ;Internal */
< typedef FARPROC LNOTIFYPROC;					    /* ;Internal */
< #endif								    /* ;Internal */
< 								    /* ;Internal */
< #define LNOTIFY_OUTOFMEM    0					    /* ;Internal */
< #define LNOTIFY_MOVE	    1					    /* ;Internal */
< #define LNOTIFY_DISCARD     2					    /* ;Internal */
< 								    /* ;Internal */
< LNOTIFYPROC API LocalNotify(LNOTIFYPROC);			    /* ;Internal */
< 								    /* ;Internal */
700c350,354
< /****** File I/O ************************************************************/
---
> LONG   FAR PASCAL SetSwapAreaSize(WORD);
> LPSTR  FAR PASCAL ValidateFreeSpaces(void);
> VOID   FAR PASCAL LimitEmsPages(DWORD);
> BOOL   FAR PASCAL SetErrorMode(WORD);
> VOID   FAR PASCAL ValidateCodeSegments(void);
702c356
< #ifndef NOLFILEIO
---
> #define UnlockResource(h)   GlobalUnlock(h)
704,708c358,365
< #ifdef STRICT
< DECLARE_HANDLE(HFILE);
< #else
< typedef int HFILE;
< #endif
---
> HANDLE FAR PASCAL FindResource(HANDLE, LPSTR, LPSTR);
> HANDLE FAR PASCAL LoadResource(HANDLE, HANDLE);
> BOOL   FAR PASCAL FreeResource(HANDLE);
> LPSTR  FAR PASCAL LockResource(HANDLE);
> FARPROC FAR PASCAL SetResourceHandler(HANDLE, LPSTR, FARPROC);
> HANDLE FAR PASCAL AllocResource(HANDLE, HANDLE, DWORD);
> WORD   FAR PASCAL SizeofResource(HANDLE, HANDLE);
> int    FAR PASCAL AccessResource(HANDLE, HANDLE);
710c367
< #define HFILE_ERROR ((HFILE)~0)
---
> #define MAKEINTRESOURCE(i)  (LPSTR)((DWORD)((WORD)(i)))
712c369
< #ifndef NOOPENFILE
---
> #ifndef NORESOURCE
714,725c371
< /* OpenFile() Structure */
< typedef struct tagOFSTRUCT
< {
<     BYTE cBytes;
<     BYTE fFixedDisk;
<     WORD nErrCode;
<     BYTE reserved[4];
<     BYTE szPathName[128];
< } OFSTRUCT;
< typedef OFSTRUCT	    *POFSTRUCT;
< typedef OFSTRUCT NEAR	    *NPOFSTRUCT;
< typedef OFSTRUCT FAR	    *LPOFSTRUCT;
---
> #define DIFFERENCE  11
727,744c373,391
< /* OpenFile() Flags */
< #define OF_READ 	    0x0000
< #define OF_WRITE	    0x0001
< #define OF_READWRITE	    0x0002
< #define OF_SHARE_COMPAT	    0x0000
< #define OF_SHARE_EXCLUSIVE  0x0010
< #define OF_SHARE_DENY_WRITE 0x0020
< #define OF_SHARE_DENY_READ  0x0030
< #define OF_SHARE_DENY_NONE  0x0040
< #define OF_PARSE	    0x0100
< #define OF_DELETE	    0x0200
< #define OF_VERIFY	    0x0400      /* Used with OF_REOPEN */
< #define OF_SEARCH	    0x0400	/* Used without OF_REOPEN */
< #define OF_CANCEL	    0x0800
< #define OF_CREATE	    0x1000
< #define OF_PROMPT	    0x2000
< #define OF_EXIST	    0x4000
< #define OF_REOPEN	    0x8000
---
> /* Predefined Resource Types */
> #define RT_CURSOR	    MAKEINTRESOURCE(1)
> #define RT_BITMAP	    MAKEINTRESOURCE(2)
> #define RT_ICON 	    MAKEINTRESOURCE(3)
> #define RT_MENU 	    MAKEINTRESOURCE(4)
> #define RT_DIALOG	    MAKEINTRESOURCE(5)
> #define RT_STRING	    MAKEINTRESOURCE(6)
> #define RT_FONTDIR	    MAKEINTRESOURCE(7)
> #define RT_FONT 	    MAKEINTRESOURCE(8)
> #define RT_ACCELERATOR	    MAKEINTRESOURCE(9)
> #define RT_RCDATA	    MAKEINTRESOURCE(10)
> /* NOTE: if any new resource types are introduced above this point, then the 
> ** value of DIFFERENCE must be changed. 
> ** (RT_GROUP_CURSOR - RT_CURSOR) must always be equal to DIFFERENCE
> ** (RT_GROUP_ICON - RT_ICON) must always be equal to DIFFERENCE
> */
> #define RT_GROUP_CURSOR	    (RT_CURSOR + DIFFERENCE)
> /* The value 13 is intentionally unused */
> #define RT_GROUP_ICON	    (RT_ICON + DIFFERENCE)
746,747d392
< HFILE	API OpenFile(LPCSTR, OFSTRUCT FAR*, WORD);
< HFILE	API OpenSystemFile(LPCSTR, OFSTRUCT FAR*, WORD);
749c394
< #endif /* NOOPENFILE */
---
> #endif /* NORESOURCE */
751,754c396,398
< /* _lopen() flags */
< #define READ	    0
< #define WRITE       1
< #define READ_WRITE  2
---
> void   FAR PASCAL Yield(void);
> HANDLE FAR PASCAL GetCurrentTask(void);
> int    FAR PASCAL SetPriority(HANDLE, int);	/* ;Internal */
756,757c400,401
< HFILE	API _lopen(LPCSTR, int);
< HFILE	API _lcreat(LPCSTR, int);
---
> #ifndef NOATOM
> typedef WORD		    ATOM;
759c403
< HFILE	API _lclose(HFILE);
---
> #define MAKEINTATOM(i)	    (LPSTR)((DWORD)((WORD)(i)))
761c405,414
< LONG	API _llseek(HFILE, LONG, int);
---
> BOOL   FAR PASCAL InitAtomTable(int);
> ATOM   FAR PASCAL AddAtom(LPSTR);
> ATOM   FAR PASCAL DeleteAtom(ATOM);
> ATOM   FAR PASCAL FindAtom(LPSTR);
> WORD   FAR PASCAL GetAtomName(ATOM, LPSTR, int);
> ATOM   FAR PASCAL GlobalAddAtom(LPSTR);
> ATOM   FAR PASCAL GlobalDeleteAtom(ATOM);
> ATOM   FAR PASCAL GlobalFindAtom(LPSTR);
> WORD   FAR PASCAL GlobalGetAtomName(ATOM, LPSTR, int);
> HANDLE FAR PASCAL GetAtomHandle(ATOM);
763,764c416
< WORD	API _lread(HFILE, VOID _HUGE*, WORD);
< WORD	API _lwrite(HFILE, CONST VOID _HUGE*, WORD);
---
> #endif /* NOATOM */
766c418,424
< WORD	API DeletePathname(LPCSTR);   /* ;Internal */
---
> /* User Profile Routines */
> WORD FAR PASCAL GetProfileInt(LPSTR, LPSTR, int);
> int  FAR PASCAL GetProfileString(LPSTR, LPSTR, LPSTR, LPSTR, int);
> BOOL FAR PASCAL WriteProfileString(LPSTR, LPSTR, LPSTR);
> WORD FAR PASCAL GetPrivateProfileInt(LPSTR, LPSTR, int, LPSTR);
> int  FAR PASCAL GetPrivateProfileString(LPSTR, LPSTR, LPSTR, LPSTR, int, LPSTR);
> BOOL FAR PASCAL WritePrivateProfileString(LPSTR, LPSTR, LPSTR, LPSTR);
768c426,427
< #endif	/* NOLFILEIO */
---
> WORD FAR PASCAL GetWindowsDirectory(LPSTR,WORD);
> WORD FAR PASCAL GetSystemDirectory(LPSTR,WORD);
770,771c429,431
< /* GetTempFileName() Flags */
< #define TF_FORCEDRIVE	    (BYTE)0x80
---
> /* Catch() and Throw() */
> typedef int		    CATCHBUF[9];
> typedef int FAR 	    *LPCATCHBUF;
773,774c433,434
< int	API GetTempFileName(BYTE, LPCSTR, WORD, LPSTR);
< BYTE	API GetTempDrive(BYTE);
---
> int  FAR PASCAL Catch(LPCATCHBUF);
> void FAR PASCAL Throw(LPCATCHBUF, int);
776,780c436
< /* GetDriveType return values */
< #define DRIVE_REMOVABLE 2
< #define DRIVE_FIXED     3
< #define DRIVE_REMOTE    4
< WORD	API GetDriveType(int);
---
> void FAR PASCAL FatalExit(int);
782c438
< WORD	API SetHandleCount(WORD);
---
> void FAR PASCAL SwapRecording(WORD);
784,789c440,450
< /****** Network support *****************************************************/
< #ifndef NOWIN31
< WORD API WNetAddConnection(LPSTR,LPSTR,LPSTR);
< WORD API WNetGetConnection(LPSTR,LPSTR,LPWORD);
< WORD API WNetCancelConnection(LPSTR,BOOL);
< #endif
---
> /* Character Translation Routines */
> int   FAR PASCAL AnsiToOem(LPSTR, LPSTR);
> BOOL  FAR PASCAL OemToAnsi(LPSTR, LPSTR);
> void  FAR PASCAL AnsiToOemBuff(LPSTR, LPSTR, int);
> void  FAR PASCAL OemToAnsiBuff(LPSTR, LPSTR, int);
> LPSTR FAR PASCAL AnsiUpper(LPSTR);
> WORD  FAR PASCAL AnsiUpperBuff(LPSTR, WORD);
> LPSTR FAR PASCAL AnsiLower(LPSTR);
> WORD  FAR PASCAL AnsiLowerBuff(LPSTR, WORD);
> LPSTR FAR PASCAL AnsiNext(LPSTR);
> LPSTR FAR PASCAL AnsiPrev(LPSTR, LPSTR);
791,802c452,460
< /****** Resource Management *************************************************/
< 
< DECLARE_HANDLE(HRSRC);
< 
< HRSRC	API FindResource(HINSTANCE, LPCSTR, LPCSTR);
< HGLOBAL API LoadResource(HINSTANCE, HRSRC);
< BOOL	API FreeResource(HGLOBAL);
< 
< #ifdef STRICT
< VOID FAR* API LockResource(HGLOBAL);
< #else
< char FAR* API LockResource(HGLOBAL);
---
> /* Keyboard Information Routines */
> #ifndef	NOKEYBOARDINFO
> DWORD FAR PASCAL OemKeyScan(WORD);
> WORD  FAR PASCAL VkKeyScan(WORD);
> int   FAR PASCAL GetKeyboardType(int);
> WORD  FAR PASCAL MapVirtualKey(WORD, WORD);	/* ;Internal */
> int   FAR PASCAL GetKBCodePage();
> int   FAR PASCAL GetKeyNameText(LONG, LPSTR, int);
> int   FAR PASCAL ToAscii(WORD wVirtKey, WORD wScanCode, LPSTR lpKeyState, LPVOID lpChar, WORD wFlags);
805,816c463,468
< #define     UnlockResource(h)	    GlobalUnlock(h)
< 
< DWORD	API SizeofResource(HINSTANCE, HRSRC);
< 
< int	API AccessResource(HINSTANCE, HRSRC);
< 
< HGLOBAL API AllocResource(HINSTANCE, HRSRC, DWORD);
< 
< #ifdef STRICT
< typedef HGLOBAL (FAR PASCAL* RSRCHDLRPROC)(HGLOBAL, HINSTANCE, HRSRC);
< #else
< typedef FARPROC RSRCHDLRPROC;
---
> #ifndef  NOLANGUAGE
> /* Language dependent Routines */
> BOOL  FAR  PASCAL IsCharAlpha(char);
> BOOL  FAR  PASCAL IsCharAlphaNumeric(char);
> BOOL  FAR  PASCAL IsCharUpper(char);
> BOOL  FAR  PASCAL IsCharLower(char);
819c471
< RSRCHDLRPROC API SetResourceHandler(HINSTANCE, LPCSTR, RSRCHDLRPROC);
---
> LONG FAR PASCAL GetWinFlags(void);
821c473,485
< #define MAKEINTRESOURCE(i)  ((LPCSTR)MAKELP(NULL, (i)))
---
> #define WF_PMODE	0x0001
> #define WF_CPU286	0x0002
> #define WF_CPU386	0x0004
> #define WF_CPU486	0x0008
> #define WF_STANDARD	0x0010
> #define WF_WIN286	0x0010
> #define WF_ENHANCED	0x0020
> #define WF_WIN386	0x0020
> #define WF_CPU086	0x0040
> #define WF_CPU186	0x0080
> #define WF_LARGEFRAME	0x0100
> #define WF_SMALLFRAME	0x0200
> #define WF_80x87	0x0400
823c487,489
< #ifndef NORESOURCE
---
> /* WEP fSystemExit flag values */
> #define	WEP_SYSTEM_EXIT	1
> #define	WEP_FREE_DLL	0
825,835d490
< /* Predefined Resource Types */
< #define RT_CURSOR	    MAKEINTRESOURCE(1)
< #define RT_BITMAP	    MAKEINTRESOURCE(2)
< #define RT_ICON 	    MAKEINTRESOURCE(3)
< #define RT_MENU 	    MAKEINTRESOURCE(4)
< #define RT_DIALOG	    MAKEINTRESOURCE(5)
< #define RT_STRING	    MAKEINTRESOURCE(6)
< #define RT_FONTDIR	    MAKEINTRESOURCE(7)
< #define RT_FONT 	    MAKEINTRESOURCE(8)
< #define RT_ACCELERATOR	    MAKEINTRESOURCE(9)
< #define RT_RCDATA	    MAKEINTRESOURCE(10)
837,846d491
< /* If any new types are added above this point, */  /* ;Internal */
< /* DIFFERENCE must be changed.	The GROUP_*	*/  /* ;Internal */
< /* values minus the non-GROUP values must be	*/  /* ;Internal */
< /* equal to DIFFERENCE				*/  /* ;Internal */
< #define DIFFERENCE	    11			    /* ;Internal */
< #define RT_GROUP_CURSOR     MAKEINTRESOURCE(12)
< #define RT_GROUP_ICON	    MAKEINTRESOURCE(14)
< 
< #endif /* NORESOURCE */
< 
867,872d511
< #ifndef NOWIN31
< #define OBM_UPARROWI	    32737
< #define OBM_DNARROWI	    32736
< #define OBM_RGARROWI	    32735
< #define OBM_LFARROWI	    32734
< #endif /* NOWIN31 */
910,1016d548
< /****** Atom Management *****************************************************/
< 
< #define MAKEINTATOM(i)	    ((LPCSTR)MAKELP(NULL, (i)))
< 
< #ifndef NOATOM
< 
< BOOL	API InitAtomTable(int);
< ATOM	API AddAtom(LPCSTR);
< ATOM	API DeleteAtom(ATOM);
< ATOM	API FindAtom(LPCSTR);
< WORD	API GetAtomName(ATOM, LPSTR, int);
< ATOM	API GlobalAddAtom(LPCSTR);
< ATOM	API GlobalDeleteAtom(ATOM);
< ATOM	API GlobalFindAtom(LPCSTR);
< WORD	API GlobalGetAtomName(ATOM, LPSTR, int);
< HLOCAL	API GetAtomHandle(ATOM);
< 
< #endif /* NOATOM */
< 
< /****** WIN.INI Support *****************************************************/
< 
< /* User Profile Routines */
< WORD	API GetProfileInt(LPCSTR, LPCSTR, int);
< int	API GetProfileString(LPCSTR, LPCSTR, LPCSTR, LPSTR, int);
< BOOL	API WriteProfileString(LPCSTR, LPCSTR, LPCSTR);
< 
< WORD	API GetPrivateProfileInt(LPCSTR, LPCSTR, int, LPCSTR);
< int	API GetPrivateProfileString(LPCSTR, LPCSTR, LPCSTR, LPSTR, int, LPCSTR);
< BOOL	API WritePrivateProfileString(LPCSTR, LPCSTR, LPCSTR, LPCSTR);
< 
< #define WM_WININICHANGE	    0x001A
< 
< /* VOID Cls_OnWinIniChange(HWND hwnd, LPCSTR lpszSectionName); */
< #define ON_WM_WININICHANGE(fn, hwnd, wParam, lParam) \
<     case WM_WININICHANGE: (fn)((hwnd), (LPCSTR)(lParam)); return 0L
< #define FORWARD_WM_WININICHANGE(fn, hwnd, lpszSectionName) \
<     (VOID)(fn)((hwnd), WM_WININICHANGE, 0, (LPARAM)(LPCSTR)(lpszSectionName))
< 
< /****** International & Char Translation Support ****************************/
< 
< VOID	API AnsiToOem(CONST SZ _HUGE*, SZ _HUGE*);
< VOID	API OemToAnsi(CONST SZ _HUGE*, SZ _HUGE*);
< 
< VOID	API AnsiToOemBuff(CONST char FAR*, char FAR*, WORD);
< VOID	API OemToAnsiBuff(CONST char FAR*, char FAR*, WORD);
< 
< char FAR* API AnsiNext(const char FAR*);
< char FAR* API AnsiPrev(const char FAR*, char FAR*);
< 
< char FAR* API AnsiUpper(char FAR*);
< char FAR* API AnsiLower(char FAR*);
< 
< WORD	API AnsiUpperBuff(char FAR*, WORD);
< WORD	API AnsiLowerBuff(char FAR*, WORD);
< 
< /* Language driver entry point ordinal */   /* ;Internal */
< #define ORD_LANGDRIVER	  1		    /* ;Internal */
< 
< #ifndef  NOLANGUAGE
< BOOL	API IsCharAlpha(char);
< BOOL	API IsCharAlphaNumeric(char);
< BOOL	API IsCharUpper(char);
< BOOL	API IsCharLower(char);
< #endif
< 
< #ifndef NOLSTRING
< int	API lstrcmp(LPCSTR, LPCSTR);
< int	API lstrcmpi(LPCSTR, LPCSTR);
< LPSTR	API lstrcpy(LPSTR, LPCSTR);
< LPSTR	API lstrcat(LPSTR, LPCSTR);
< int	API lstrlen(LPCSTR);
< #endif	/* NOLSTRING */
< 
< #ifndef NOWIN31
< #ifndef NODBCS
< BOOL	API IsDBCSLeadByte(BYTE);
< #endif	/* NODBCS */
< #endif	/* NOWIN31 */
< 
< int	API LoadString(HINSTANCE, WORD, LPSTR, int);
< 
< int	API wvsprintf(LPSTR lpszOut, LPCSTR lpszFmt, CONST VOID FAR* lpParams);
< 
< #ifdef __cplusplus
< extern "C" {
< #endif	/* __cplusplus */
< 
< int	FAR CDECL wsprintf(LPSTR lpszOut, LPCSTR lpszFmt, ...);
< 
< #ifdef __cplusplus
< }
< #endif	/* __cplusplus */
< 
< /****** Keyboard Driver Functions *******************************************/
< 
< #ifndef	NOKEYBOARDINFO
< 
< DWORD	API OemKeyScan(WORD);
< WORD	API VkKeyScan(WORD);
< int	API GetKeyboardType(int);
< WORD	API MapVirtualKey(WORD, WORD);
< int	API GetKBCodePage(VOID);
< int	API GetKeyNameText(LONG, LPSTR, int);
< int	API ToAscii(WORD wVirtKey, WORD wScanCode, BYTE FAR* lpKeyState, DWORD FAR* lpChar, WORD wFlags);
< 
< #endif
< 
1019d550
< /****** GDI typedefs, structures, and functions *****************************/
1021c552,554
< DECLARE_HANDLE(HDC);
---
> /*--------------------------------------------------------------------------*/
> /*  GDI Section 							    */
> /*--------------------------------------------------------------------------*/
1025,2185d557
< #ifdef STRICT
< typedef VOID NEAR* HGDIOBJ;
< #else
< DECLARE_HANDLE(HGDIOBJ);
< #endif
< 
< #endif	/* NOGDI */
< 
< DECLARE_HANDLE(HBITMAP);
< DECLARE_HANDLE(HPEN);
< DECLARE_HANDLE(HBRUSH);
< DECLARE_HANDLE(HRGN);
< DECLARE_HANDLE(HPALETTE);
< DECLARE_HANDLE(HFONT);
< 
< #ifndef NOGDI
< 
< /****** DC Management *******************************************************/
< 
< HDC	API CreateDC(LPCSTR, LPCSTR, LPCSTR, CONST VOID FAR*);
< HDC	API CreateIC(LPCSTR, LPCSTR, LPCSTR, CONST VOID FAR*);
< HDC	API CreateCompatibleDC(HDC);
< 
< BOOL	API DeleteDC(HDC);
< 
< DWORD	API GetDCOrg(HDC);
< DWORD	API SetDCOrg(HDC, int, int);	/* ;Internal */
< 
< int	API SaveDC(HDC);
< BOOL	API RestoreDC(HDC, int);
< 
< int	API SetEnvironment(LPCSTR, CONST VOID FAR*, WORD);
< int	API GetEnvironment(LPCSTR, VOID FAR*, WORD);
< 
< int	API MulDiv(int, int, int);
< 
< #ifndef NOWIN31
< /* Drawing bounds accumulation APIs */
< WORD	API SetBoundsRect(HDC hDC, CONST RECT FAR* lprcBounds, WORD flags);
< WORD	API GetBoundsRect(HDC hDC, RECT FAR* lprcBounds, WORD flags);
< 
< #define DCB_RESET       0x0001
< #define DCB_ACCUMULATE  0x0002
< #define DCB_DIRTY	DCB_ACCUMULATE
< #define DCB_SET 	(DCB_RESET | DCB_ACCUMULATE)
< #define DCB_ENABLE      0x0004
< #define DCB_DISABLE     0x0008
< #define DCB_WINDOWMGR	0x8000				/* ;Internal */
< 							/* ;Internal */
< /* Internal SelectBitmap stuff */			/* ;Internal */
< /*HBITMAP API SelectBitmap(HDC hDC, HBITMAP hbm);*/	/* ;Internal */
< 
< #endif	/* NOWIN31 */
< 
< /****** Device Capabilities *************************************************/
< 
< int API GetDeviceCaps(HDC, int);
< 
< /* Device Parameters for GetDeviceCaps() */
< #define DRIVERVERSION 0     /* Device driver version			*/
< #define TECHNOLOGY    2     /* Device classification			*/
< #define HORZSIZE      4     /* Horizontal size in millimeters		*/
< #define VERTSIZE      6     /* Vertical size in millimeters		*/
< #define HORZRES       8     /* Horizontal width in pixels		*/
< #define VERTRES       10    /* Vertical width in pixels 		*/
< #define BITSPIXEL     12    /* Number of bits per pixel 		*/
< #define PLANES	      14    /* Number of planes 			*/
< #define NUMBRUSHES    16    /* Number of brushes the device has 	*/
< #define NUMPENS       18    /* Number of pens the device has		*/
< #define NUMMARKERS    20    /* Number of markers the device has 	*/
< #define NUMFONTS      22    /* Number of fonts the device has		*/
< #define NUMCOLORS     24    /* Number of colors the device supports	*/
< #define PDEVICESIZE   26    /* Size required for device descriptor	*/
< #define CURVECAPS     28    /* Curve capabilities			*/
< #define LINECAPS      30    /* Line capabilities			*/
< #define POLYGONALCAPS 32    /* Polygonal capabilities			*/
< #define TEXTCAPS      34    /* Text capabilities			*/
< #define CLIPCAPS      36    /* Clipping capabilities			*/
< #define RASTERCAPS    38    /* Bitblt capabilities			*/
< #define ASPECTX       40    /* Length of the X leg			*/
< #define ASPECTY       42    /* Length of the Y leg			*/
< #define ASPECTXY      44    /* Length of the hypotenuse 		*/
< 
< #define LOGPIXELSX    88    /* Logical pixels/inch in X 		*/
< #define LOGPIXELSY    90    /* Logical pixels/inch in Y 		*/
< 
< #define SIZEPALETTE  104    /* Number of entries in physical palette	*/
< #define NUMRESERVED  106    /* Number of reserved entries in palette	*/
< #define COLORRES     108    /* Actual color resolution 			*/
< 
< #ifndef NOGDICAPMASKS
< 
< /* GetDeviceCaps() return value masks */
< 
< /* TECHNOLOGY */
< #define DT_PLOTTER	    0	/* Vector plotter		    */
< #define DT_RASDISPLAY	    1	/* Raster display		    */
< #define DT_RASPRINTER	    2	/* Raster printer		    */
< #define DT_RASCAMERA	    3	/* Raster camera		    */
< #define DT_CHARSTREAM	    4	/* Character-stream, PLP	    */
< #define DT_METAFILE	    5	/* Metafile, VDM		    */
< #define DT_DISPFILE	    6	/* Display-file 		    */
< 
< /* CURVECAPS */
< #define CC_NONE 	    0	/* Curves not supported 	    */
< #define CC_CIRCLES	    1	/* Can do circles		    */
< #define CC_PIE		    2	/* Can do pie wedges		    */
< #define CC_CHORD	    4	/* Can do chord arcs		    */
< #define CC_ELLIPSES	    8	/* Can do ellipese		    */
< #define CC_WIDE 	    16	/* Can do wide lines		    */
< #define CC_STYLED	    32	/* Can do styled lines		    */
< #define CC_WIDESTYLED	    64	/* Can do wide styled lines	    */
< #define CC_INTERIORS	    128 /* Can do interiors		    */
< 
< /* LINECAPS */
< #define LC_NONE 	    0	/* Lines not supported		    */
< #define LC_POLYLINE	    2	/* Can do polylines		    */
< #define LC_MARKER	    4	/* Can do markers		    */
< #define LC_POLYMARKER	    8	/* Can do polymarkers		    */
< #define LC_WIDE 	    16	/* Can do wide lines		    */
< #define LC_STYLED	    32	/* Can do styled lines		    */
< #define LC_WIDESTYLED	    64	/* Can do wide styled lines	    */
< #define LC_INTERIORS	    128 /* Can do interiors		    */
< 
< /* POLYGONALCAPS */
< #define PC_NONE 	    0	/* Polygonals not supported	    */
< #define PC_POLYGON	    1	/* Can do polygons		    */
< #define PC_RECTANGLE	    2	/* Can do rectangles		    */
< #define PC_WINDPOLYGON	    4	/* Can do winding polygons	    */
< #define PC_TRAPEZOID	    4	/* Can do trapezoids		    */
< #define PC_SCANLINE	    8	/* Can do scanlines		    */
< #define PC_WIDE 	    16	/* Can do wide borders		    */
< #define PC_STYLED	    32	/* Can do styled borders	    */
< #define PC_WIDESTYLED	    64	/* Can do wide styled borders	    */
< #define PC_INTERIORS	    128 /* Can do interiors		    */
< 
< /* TEXTCAPS */
< #define TC_OP_CHARACTER     0x0001  /* Can do OutputPrecision	CHARACTER      */
< #define TC_OP_STROKE	    0x0002  /* Can do OutputPrecision	STROKE	       */
< #define TC_CP_STROKE	    0x0004  /* Can do ClipPrecision	STROKE	       */
< #define TC_CR_90	    0x0008  /* Can do CharRotAbility	90	       */
< #define TC_CR_ANY	    0x0010  /* Can do CharRotAbility	ANY	       */
< #define TC_SF_X_YINDEP	    0x0020  /* Can do ScaleFreedom	X_YINDEPENDENT */
< #define TC_SA_DOUBLE	    0x0040  /* Can do ScaleAbility	DOUBLE	       */
< #define TC_SA_INTEGER	    0x0080  /* Can do ScaleAbility	INTEGER        */
< #define TC_SA_CONTIN	    0x0100  /* Can do ScaleAbility	CONTINUOUS     */
< #define TC_EA_DOUBLE	    0x0200  /* Can do EmboldenAbility	DOUBLE	       */
< #define TC_IA_ABLE	    0x0400  /* Can do ItalisizeAbility	ABLE	       */
< #define TC_UA_ABLE	    0x0800  /* Can do UnderlineAbility	ABLE	       */
< #define TC_SO_ABLE	    0x1000  /* Can do StrikeOutAbility	ABLE	       */
< #define TC_RA_ABLE	    0x2000  /* Can do RasterFontAble    ABLE           */
< #define TC_VA_ABLE	    0x4000  /* Can do VectorFontAble	ABLE	       */
< #define TC_RESERVED	    0x8000
< 
< /* CLIPCAPS */
< #define CP_NONE 	    0	/* No clipping of output	    */
< #define CP_RECTANGLE	    1	/* Output clipped to rects	    */
< 
< /* RASTERCAPS */
< #define RC_BITBLT	    1	    /* Can do standard BLT.		*/
< #define RC_BANDING	    2	    /* Device requires banding support	*/
< #define RC_SCALING	    4	    /* Device requires scaling support	*/
< #define RC_BITMAP64	    8	    /* Device can support >64K bitmap	*/
< #define RC_GDI20_OUTPUT     0x0010  /* has 2.0 output calls	    */
< #define RC_DI_BITMAP	    0x0080  /* supports DIB to memory	    */
< #define RC_PALETTE	    0x0100  /* supports a palette	    */
< #define RC_DIBTODEV	    0x0200  /* supports DIBitsToDevice	    */
< #define RC_BIGFONT	    0x0400  /* supports >64K fonts	    */
< #define RC_STRETCHBLT	    0x0800  /* supports StretchBlt	    */
< #define RC_FLOODFILL	    0x1000  /* supports FloodFill	    */
< #define RC_STRETCHDIB	    0x2000  /* supports StretchDIBits	    */
< 
< #endif /* NOGDICAPMASKS */
< 
< /****** Coordinate transformation support ***********************************/
< 
< int	API SetMapMode(HDC, int);
< int	API GetMapMode(HDC);
< 
< /* Map modes */
< #define MM_TEXT		    1
< #define MM_LOMETRIC	    2
< #define MM_HIMETRIC	    3
< #define MM_LOENGLISH	    4
< #define MM_HIENGLISH	    5
< #define MM_TWIPS	    6
< #define MM_ISOTROPIC	    7
< #define MM_ANISOTROPIC	    8
< 
< DWORD	API SetWindowOrg(HDC, int, int);
< DWORD	API GetWindowOrg(HDC);
< DWORD	API SetWindowExt(HDC, int, int);