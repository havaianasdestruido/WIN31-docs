/* ****************************************************************

NAME

    recordll.h -- shared between recorder and its dll

DESCRIPTION


CAUTIONS

    ---

AUTHOR

    Steve Squires

HISTORY

    By		Date		Description
    --------	----------	-----------------------------------------
    sds		6 Dec 88	Initial Coding
		15 Dec		flags byte now a word, added B_CAPS,
				SCROLL, NUMLOCK
		19 Dec		cMsgs is now in paramL of first msg
		30 Dec		added screen size to macro hdr
				added closetdyn
    sds		6 Jan 89	moved VERSION here
    sds		9 Jan 89	lmemcpy is now void far *
    sds		12 Jan 89	added BBOOL
    sds		1 Feb 89	added font name and size to filemacro struct
				bumped version to 0005
		2 Feb		changed font face storage
		1 March		font/face stuff removed
				version 0006
    sds		6 Apr 1989	RecordEvent now private to tdyn
				separate versions for tdyn and file
				ResumeRecord(void) now SuspendRecord(BOOL)
    sds		26 Apr 1989	B_FORCEACTIVE, B_RESTORE
    sds		5 May 1989	DESKTOPMODULE
    sds		16 May 1989	InitTDyn change, renamed from tdyn.h
    sds		23 May 1989	WM_PBDONE
    sds		9 Jun 1989	name change to recorder
    sds		28 Jul 1989	BreakPlayback for REMOTECTL
    sds		8 Aug 1989	MAXWAIT moved here
    sds		17 Aug 1989	TVERSION now 8, AddHotKey change
    sds		8 Jan 1990	extended MAXWAIT from 1 second to 10
    sds		26 Oct 1990	new arg to StopPlayback
*/

/* -------------------------------------------------------------------- */
/*	Copyright (c) 1990 Softbridge Ltd.				*/
/* -------------------------------------------------------------------- */

#define VERSION	0x0006		/* for file */
#define TVERSION 0x0008		/* for tdyn */
#define CCHCOMMENT 40		/* size of macro comment field */
#define VK_SCROLLLOCK 0x91	/* not in windows.h */

#define DESKTOPMODULE 0xd	/* funky module!desktop substitute */

typedef FARPROC FAR *LPFARPROC;
typedef char BBOOL;

#define WM_PBLOST WM_USER+2
#define WM_HOTKEY WM_USER+3
#define WM_JPACTIVATE WM_USER+4
#define WM_JPABORT  WM_USER+5
#define WM_JRBREAK WM_USER+6
#define WM_JRABORT WM_USER+7
#define WM_PBDONE WM_USER+8

#define CEVENTALLOC	25  /* allocate mem in chunks this size */
#define MAXWAIT (180*55)    /* max 10-sec timeout waiting for Recorder proper
			      - also implicitly is timeout waiting for
			      PB window to appear */

/* mouse record mode */
#define RM_DRAGS    0
#define RM_EVERYTHING 1
#define RM_NOTHING  2

/* for flags word */
#define B_SHIFT	    1
#define B_CONTROL   2
#define B_ALT	    4
#define B_WINRELATIVE 8  /* else screen relative */
#define B_PLAYTOWINDOW 0x10 /* else play to anyone */
#define B_RECSPEED 0x20  /* else full blast */
#define B_NESTS	    0x40    /* playback can nest into others */
#define B_LOOP	    0x80    /* autoloop */
#define B_CAPSLOCK  0x100   /* 1 if down when record began */
#define B_NUMLOCK   0x200   /* ditto */
#define B_SCRLOCK   0x400   /* ditto */

#if defined(DBCS_IME) && defined(KOREA)
#define B_HANGEUL   0x1000  /* Hangeul input mode(off: English) */
#define B_JUNJA     0x2000  /* Junja input mode(off: Banja) */
#define B_HANMNEMO  0x4000  /* Hangeul Mnemonic mode(off: English) */
#endif

typedef struct recordermsg {
    unsigned message;
    WORD paramL;
    WORD paramH;
    WORD time;
    union {
	char *szWindow;		/* offset into global playback segment */
	struct stringlist *ps;	/* contents during record mode */
    } u;
} RECORDERMSG;
/* first RECORDERMSG in playback block is for control.
    message is MAKEWORD(speed,flags)
*/
#define B_FORCEACTIVE 0x8000	/* OR'ed into message field on
				buttondown following trashed ALT/ESC/TAB */
#define B_RESTORE 0x4000	/* OR'ed in if should restore it too */

typedef RECORDERMSG far *LPRECORDERMSG;

/* macro structure in file */
struct filemacro {
    BYTE hotkey;
    WORD flags;		/* see bits above */
    WORD cchCode;
    long lPosCode;	/* 0 if not avail from file */
    WORD cchDesc;
    long lPosDesc;	/* 0 if not avail from file */
    WORD cxScreen;	/* screen size at record time, 0 if no mouse msgs */
    WORD cyScreen;
    char szComment[CCHCOMMENT + 1];
};

/* macro structure in memory */
struct macro {
    struct macro *pmNext;
    HANDLE hMemCode;	/* zero if code not loaded */
    HANDLE hMemDesc;	/* NULL if none */
    struct filemacro f;
    long lPosCodeT;	/* offset of code in output file */
    long lPosDescT;	/* offset of description in output file */
    BYTE id;		/* of playback */
};
typedef struct macro *PMACRO;

struct stringlist {
    struct stringlist *psNext;
    char sz[1];
};

/* functions in DLL */
BOOL far PASCAL AddHotKey(BYTE key,WORD flags,BYTE id);
#ifdef REMOTECTL
void far PASCAL BreakPlayback(void);
#endif
void far PASCAL CloseRDLL(void);
BOOL far PASCAL DelHotKey(BYTE key,WORD flags);
void far PASCAL EnableBreak(BOOL b);
void far PASCAL EnaHotKeys(BOOL b);
WORD far PASCAL InitRDLL(HWND hWnd,BOOL bProtected);
void far PASCAL lmemcpy(void far *,void far *,int);
void far PASCAL SetPBWindow(HWND hWnd);
int far PASCAL StartPlayback(HANDLE hMem,BYTE id);
void far PASCAL StopPlayback(BOOL bAbort,BOOL bWasBreak);
void far PASCAL StartRecord(HANDLE h,int mouMode,WORD recflags);
int far PASCAL StopRecord(struct macro far *, BOOL);
void far PASCAL SuspendRecord(BOOL b);
void far PASCAL Wait(BOOL b);
/* ------------------------------ EOF --------------------------------- */
