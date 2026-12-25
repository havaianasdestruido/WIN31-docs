/* **************************************************************
NAME

    globals.c -- global variables for recorder

SYNOPSIS



DESCRIPTION


RETURNS


CAUTIONS

    ---

AUTHOR

    Steve Squires

HISTORY

    By		Date		Description
    --------    ----------      -----------------------------------------
    sds		2 Dec 88	Initial Coding
		14 Dec		New strings
		19 Dec		now using PMACRO typedef
		20 Dec		added bCenterDlg
		30 Dec		added cxScreen, cyScreen
    sds		3 Jan 89	added szWinOldApp, globalized common strings
				  so won't reload (slowly) all the time
		10 Jan		added lpfnEnum
		1 Feb 89	added SysFontFace,size
		1 Mar 89	removed SysFontFace,size
		14 Mar 89	timer stuff
		15 Mar 89	DefFlags now a WORD
		16 Mar 89	added szErrArg
		25 Mar 89	added szErrResource
		28 Mar 1989	szTempDir
		30 Mar 1989	szNomem
		5 Apr 1989	bRecording
		27 Apr 1989	fBreakType, szDeskInt
		5 May 1989	szDeskInt deleted
		9 May 1989	hWndKey
		16 May 1989	bProtMode
		18 May 1989	REMOTECTL stuff
		18 May 1989	massive user intfc changes
		12 Jun 1989	bProtMode now bNotBanked, bNoFlash, WIN2 stuff
		27 Jul 1989	.hlp now loaded in szDothlp
		17 Aug 1989	fBreakType now a word
		18 Sep 1989	bSuspended
		26 Oct 1990	bBreakCheck
		08 Jan 1992	changed szDotHlp to szHelpfile
*/
/* -------------------------------------------------------------------- */
/*	Copyright (c) 1990 Softbridge, Ltd.				*/
/* -------------------------------------------------------------------- */

/* INCLUDE FILES */

#include <windows.h>
#include "recordll.h"
#include "recorder.h"

/* PREPROCESSOR DEFINITIONS */

/* FUNCTIONS DEFINED */

/* VARIABLES DEFINED */
char szRecorder[]="Recorder";	/* class name, icon name, WIN.INI section */
char szPlayback[]="playback";	/* for WIN.INI */
char szRecord[]="record";	/* for WIN.INI */

char szNull[]="";
char *szStarExt=NULL;
char szDirSeparator[]="\\";
char szScratch[CCHSCRATCH];
char *rgszMsg[CMSGTEXT];
char *szMouseCmd=NULL;
char *szKeyCmd=NULL;
char *szTempFile=NULL;
char *szTempDir=NULL;
char *szCaption=NULL;
char *szDesktop=NULL; 	/* class name for display */
char *szDlgInt=NULL;	    /* #int class name */
char *szDialogBox=NULL;	    /* class name for display */ 
#ifdef WIN2
char *szMsgInt=NULL;	    /* #int class name */
char *szMessageBox=NULL;    /* class name for display */
char *szWin200=NULL;
char *szMSDOS=NULL;
#endif
char *szWindows=NULL;
char *szWinOldApp=NULL;
char *szAlt=0;
char *szControl=0;
char *szShift=0;
char *szScreen=NULL;
char *szWindow=NULL;
char *szNothing=NULL;
char *szEverything=NULL;
char *szClickDrag=NULL;
char *szAnyWindow=NULL;
char *szSameWindow=NULL;
char *szFast=NULL;
char *szRecSpeed=NULL;
char *szErrResource=NULL;
char *szErrArg=NULL;	/* set by whomever, for ErrMsgArg */
char *szNoMem=NULL;
char *szError=NULL;
char *szWarning=NULL;
char *szHelpFile=NULL;

HWND hWndKey;
HWND hWndRecorder;
HWND hWndPrevActive=0;
HWND hWndList;
HANDLE hMenuRecorder;
HANDLE hInstRecorder;
HANDLE hCurWait;
HANDLE hCurNormal;
WORD cxScreen;
WORD cyScreen;
FARPROC lpfnEnum;
#ifdef REMOTECTL
WORD wm_bridge=0;
BOOL bNoFlash=FALSE;
#endif

FARPROC lpfnWndProc;
WORD wTimerID=0;

BOOL bHotKeys=TRUE;
BOOL bFileChanged=FALSE;
BOOL bRecording=FALSE;
BOOL bMinimize=TRUE;
WORD fBreakType=0;
BOOL bSuspended=FALSE;
BOOL bNotBanked=FALSE;
BOOL bBreakCheck=TRUE;
BOOL bCenterDlg=FALSE;

/* current file data */
char *szFileName=0;
char *szUntitled=0;
OFSTRUCT ofCurrent;
HANDLE hFileIn=-1;
HANDLE hFileOut=-1;
PMACRO pmFirst=0;
PMACRO pmNew=0;
PMACRO pmEdit=0;

/* trace control flags */
BYTE MouseMode;
WORD DefFlags;
BYTE DefMouseMode;
struct pberror pbe;

/* FUNCTIONS REFERENCED */


/* VARIABLES REFERENCED */


/* -------------------------------------------------------------------- */

/* ------------------------------ EOF --------------------------------- */
