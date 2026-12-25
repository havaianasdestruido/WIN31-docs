;/*		gdimisc.h - miscellaneous stuff used by GDI


; Constants for the global memory manager 

GMEM_FIXED		equ	0
GMEM_MOVEABLE		equ	2
GMEM_NODISCARD      	equ	20h
GMEM_ZEROINIT	    	equ	40h
GMEM_MODIFY	    	equ	80h
GMEM_DISCARDABLE    	equ	0F00h
GMEM_SHAREALL	    	equ	2000h
GHND			equ	(GMEM_MOVEABLE or GMEM_ZEROINIT)
GPTR			equ	(GMEM_FIXED    or GMEM_ZEROINIT)
GMEM_SHAREALL_ABOVE     equ	(GMEM_MOVEABLE or GMEM_SHAREALL)


; Flags returned by GlobalFlags (in addition to GMEM_DISCARDABLE) 
GMEM_DISCARDED	equ	4000h
GMEM_SWAPPED	equ	8000h
GMEM_LOCKCOUNT	equ	0FFh


; Stock Logical Objects 
WHITE_BRUSH		equ	0
LTGRAY_BRUSH		equ	1
GRAY_BRUSH		equ	2
DKGRAY_BRUSH		equ	3
BLACK_BRUSH		equ	4
NULL_BRUSH		equ	5
HOLLOW_BRUSH		equ	NULL_BRUSH
WHITE_PEN		equ	6
BLACK_PEN		equ	7
NULL_PEN		equ	8
OEM_FIXED_FONT		equ	10
ANSI_FIXED_FONT		equ	11
ANSI_VAR_FONT		equ	12
SYSTEM_FONT		equ	13
DEVICEDEFAULT_FONT	equ	14

TRUE	equ	1
FALSE	equ	0

	if	0
*/

#define WINAPI _far _pascal _loadds
#define API WINAPI
#define CALLBACK _far _pascal _loadds
#define FASTCALL _fastcall
#define CONST const

#define PASCAL
#define LONG	   long
#define NULL	   0
#define FAR  far
#define NEAR near
#define VOID void
#define REGISTER    register

typedef int (FAR *     FARPROC)();
typedef int (NEAR *    NEARPROC)();
typedef unsigned LONG  DWORD;
typedef unsigned short WORD;
typedef unsigned int   UINT;
typedef unsigned char  BYTE;
typedef char	       CHAR;
typedef WORD	       ATOM;
typedef short	       INTEGER;
typedef short	       BOOL;
typedef short	       BOOLEAN;
typedef char	      *NEARP;
typedef char FAR      *FARP;

typedef WORD	       HANDLE;
typedef HANDLE	       GLOBALHANDLE;
typedef HANDLE	       LOCALHANDLE;
typedef HANDLE	       HRF;

// some os2 style defines to interface with IFI - LinS 12/3/91
typedef unsigned short	USHORT;
typedef unsigned long	ULONG;
typedef USHORT	    GLYPH; /* gi */
typedef GLYPH FAR * PGLYPH; /* pgi */
typedef LONG	    HFC;
typedef BYTE  FAR * PBYTE;

typedef char	    *PSTR;
typedef char far      *LPSTR;
typedef const char far *LPCSTR;
typedef short far     *LPSHORT;
typedef int FAR 	    *LPINT;
typedef VOID FAR      *LPVOID;
typedef BYTE FAR      *LPBYTE;

/* Exported procedures for KERNEL module */

extern BOOL	     far PASCAL IsBadHugeReadPtr (LPSTR, DWORD);
extern VOID	     far PASCAL FatalExit( int );

extern HANDLE	     far PASCAL LoadModule(LPSTR, LPSTR);
extern VOID	     far PASCAL FreeModule(HANDLE);
extern HANDLE	     far PASCAL GetModuleHandle(FARP);
extern FARPROC	     far PASCAL GetProcAddress(HANDLE, FARP);

extern HANDLE	     far PASCAL LoadLibrary( LPSTR );
extern HANDLE	     far PASCAL FreeLibrary( HANDLE );

extern HANDLE far PASCAL GlobalAlloc( WORD, DWORD );
extern HANDLE far PASCAL GlobalReAlloc( HANDLE, DWORD, WORD );
extern HANDLE far PASCAL GlobalFree( HANDLE );
extern FARP   far PASCAL GlobalLock( HANDLE );
extern BOOL   far PASCAL GlobalUnlock( HANDLE );
extern LONG   far PASCAL GlobalSize( HANDLE );
extern WORD   far PASCAL GlobalFlags( HANDLE );

extern HANDLE far PASCAL LocalAlloc( WORD, WORD );
extern HANDLE far PASCAL LocalReAlloc( HANDLE, WORD, WORD );
#ifdef DEBUG
extern HANDLE far PASCAL DebugLocalFree( HANDLE );
#define LocalFree   DebugLocalFree
#else
extern HANDLE far PASCAL LocalFree( HANDLE );
#endif
extern NEARP  far PASCAL LocalLock( HANDLE );
extern BOOL   far PASCAL LocalUnlock( HANDLE );
extern WORD   far PASCAL LocalSize( HANDLE );
extern WORD   far PASCAL LocalFlags( HANDLE );

/* Constants for the global memory manager */

#define GMEM_FIXED	    0x0000
#define GMEM_MOVEABLE	    0x0002
#define	GMEM_NODISCARD      0x0020
#define GMEM_ZEROINIT	    0x0040
#define GMEM_MODIFY	    0x80
#define GMEM_DISCARDABLE    0x0F00
#define GMEM_SHAREALL	    0x2000
#define GHND	(GMEM_MOVEABLE | GMEM_ZEROINIT)
#define GPTR	(GMEM_FIXED    | GMEM_ZEROINIT)
#define GMEM_SHAREALL_ABOVE     (GMEM_MOVEABLE | GMEM_SHAREALL)


/* Flags returned by GlobalFlags (in addition to GMEM_DISCARDABLE) */
#define GMEM_DISCARDED	    0x4000
#define GMEM_SWAPPED	    0x8000
#define GMEM_LOCKCOUNT	    0x00FF

#define FIXEDOBJECTHANDLE(Handle)   (Handle&1)
#define GLOBALOBJECTHANDLE(Handle)  (!FIXEDOBJECTHANDLE(Handle))

/* Local memory management constants */

#define LMEM_FIXED	    0x0000
#define LMEM_MOVEABLE	    0x0002
#define LMEM_NOCOMPACT	    0x0010
#define LMEM_NODISCARD	    0x0020
#define LMEM_ZEROINIT	    0x0040
#define LMEM_MODIFY	    0x0080
#define LMEM_DISCARDABLE    0x0F00

#define     LLock(handle)   ((*(((BYTE *)(handle))+3))++)
#define     LMHtoP(handle)  (*((char * *)(handle)))
#define     LUnlock(handle) ((*(((BYTE *)(handle))+3))--)
#define	   LLockCount(handle)      *(((BYTE *)(handle))+3)

extern DWORD   far PASCAL LockSegment( WORD );
extern VOID   far PASCAL UnlockSegment( WORD );
#define dummy 0
#define LockData( dummy ) (void)LockSegment( 0xFFFF )
#define UnlockData( dummy ) UnlockSegment( 0xFFFF )

extern void	     far PASCAL Yield(void);
extern BOOL	     far PASCAL WaitEvent(HANDLE);
extern BOOL	     far PASCAL PostEvent(HANDLE);
extern HANDLE	     far PASCAL GetCurrentTask(void);

extern ATOM	     far PASCAL GDIFindAtom(FARP);
extern ATOM	     far PASCAL GDIAddAtom(FARP);
extern ATOM	     far PASCAL GDIDeleteAtom(ATOM);
extern WORD	     far PASCAL GDIGetAtomName(ATOM, FARP, int );

#define MAKEINTATOM(i) (FARP)((unsigned long)((WORD)(i) & 0x3FFF))

extern int	     far PASCAL GetProfileInt(FARP, FARP, int);
extern int	     far PASCAL GetProfileString(FARP, FARP, FARP, FARP, int);
extern void	     far PASCAL WriteProfileString(FARP, FARP, FARP);

HANDLE	far PASCAL FindResource( HANDLE, LPSTR, LPSTR );
HANDLE	far PASCAL LoadResource( HANDLE, HANDLE );
BOOL	far PASCAL FreeResource( HANDLE );

FARP	far PASCAL LockResource( HANDLE );
FARPROC far PASCAL SetResourceHandler( HANDLE, LPSTR, FARPROC );
DWORD	far PASCAL SizeofResource( HANDLE, HANDLE );
int	far PASCAL AccessResource( HANDLE, HANDLE );
HANDLE	far PASCAL AllocResource( HANDLE, HANDLE, DWORD );

#define MAKEINTRESOURCE(i)  (LPSTR)((unsigned long)((WORD)i))

/* Predefined resource types */
#define RT_CURSOR	MAKEINTRESOURCE( 1 )
#define RT_BITMAP	MAKEINTRESOURCE( 2 )
#define RT_ICON 	MAKEINTRESOURCE( 3 )
#define RT_MENU 	MAKEINTRESOURCE( 4 )
#define RT_DIALOG	MAKEINTRESOURCE( 5 )
#define RT_IT		MAKEINTRESOURCE( 6 )
#define RT_FONTDIR	MAKEINTRESOURCE( 7 )
#define RT_FONT 	MAKEINTRESOURCE( 8 )

/* Stock Logical Objects */
#define  WHITE_BRUSH	     0
#define  LTGRAY_BRUSH	     1
#define  GRAY_BRUSH	     2
#define  DKGRAY_BRUSH	     3
#define  BLACK_BRUSH	     4
#define  NULL_BRUSH	     5
#define  HOLLOW_BRUSH	     NULL_BRUSH
#define  WHITE_PEN	     6
#define  BLACK_PEN	     7
#define  NULL_PEN	     8
#define  OEM_FIXED_FONT     10
#define  ANSI_FIXED_FONT    11
#define  ANSI_VAR_FONT	    12
#define  SYSTEM_FONT	    13
#define  DEVICEDEFAULT_FONT 14


extern int	     far PASCAL lstrcmp(FARP, FARP);
extern FARP	     far PASCAL lstrcpy(FARP, FARP);
extern FARP	     far PASCAL lstrcat(FARP, FARP);
extern int	     far PASCAL lstrlen(FARP);
extern FARP	     far PASCAL lstrbscan(FARP, FARP);
extern FARP	     far PASCAL lstrbskip(FARP, FARP);

extern WORD	     far PASCAL _lclose(int);
extern WORD	     far PASCAL _lread(int, FARP, int);
extern WORD	     far PASCAL _lcreat(FARP, int);
extern DWORD	     far PASCAL _llseek(int, DWORD, int);
extern WORD	     far PASCAL _lopen(FARP, int);
extern WORD	     far PASCAL _lwrite(int, FARP, int);
extern WORD	     far PASCAL _ldelete(FARP);
extern WORD	     far PASCAL _ldup(int);


/*	Stuff that was in GDITYPE.INC	*/

typedef HANDLE	HDC;
typedef HANDLE	HPEN;
typedef HANDLE	HFONT;
typedef HANDLE	HBRUSH;
typedef HANDLE	HBITMAP;
typedef HANDLE	HRGN;


#define TRUE	1
#define FALSE	0

/*
	endif
;*/
