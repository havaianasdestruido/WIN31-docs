/********************************************************************
 * extescs.h - GP 11-25-90
 *******************************************************************/

#define SELECTPAPERSOURCE   18
/* next define 11-26-90 GP */
#define	WM_DEVMODECHANGE	0x001B

#define ENABLEDUPLEX	    28
#ifndef GETSETPAPERBINS
#define GETSETPAPERBINS	    29
#endif
#ifndef GETSETPRINTORIENT
#define GETSETPRINTORIENT   30
#endif
#define ENUMPAPERBINS	    31

/*  Constants used by ChangeEnvironment().
 */
#define CHG_ORIENT   1
#define CHG_PAPERBIN 2

/*  set this bit to change current rather than default paper bin
 */
#define GSPB_CURRENT 0x8000
#define GSPB_DEFAULT 0x0000

/*  BinInfo data structures for GETSETPAPERBINS.
 */
typedef struct {
    short binNum;
    short numOfBins;
    short reserve1;
    short reserve2;
    short reserve3;
    short reserve4;
    } BININFO;
typedef BININFO FAR * LPBININFO;

#define MAXBINS ((DMBIN_LAST - DMBIN_FIRST) + 2)
#define BINSTRLEN 24

/* BINLIST struct typedef is in tables.h already !! */
typedef BINLIST FAR * LPBINLIST;

extern HANDLE hLibInst; 	/* driver's instance handle */

/*  Forward procs.
 */
void FAR PASCAL ChangeEnvironment(LPDEVICE, WORD, short,HANDLE);

/* from budevmod.c */
void FAR PASCAL GetWinIniEnv(LPSTR, LPGENDEVMODE, HANDLE,LPSTR);
short FAR PASCAL OldToNewDevmode( LPGENDEVMODE, HANDLE);
void FAR PASCAL MakeEnvironment(LPSTR, LPGENDEVMODE, HANDLE, LPSTR);
short FAR PASCAL GetTranslationTables( PAPER_TRANS far *, BIN_TRANS far *,
	RES_TRANS far *, RES_TRANS far *, LPBINLIST, short, short far *, HANDLE);
short FAR PASCAL NewToOldDevmode( LPGENDEVMODE, HANDLE);
void FAR PASCAL MergeEnvironment( LPGENDEVMODE, LPGENDEVMODE, HANDLE);
short FAR PASCAL WriteWinIniEnv( LPGENDEVMODE, HANDLE, LPSTR);

long FAR PASCAL SendMessage(HWND, unsigned, WORD, LONG);

