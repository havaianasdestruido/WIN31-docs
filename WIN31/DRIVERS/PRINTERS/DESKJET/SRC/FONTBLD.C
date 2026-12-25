/*
 *        File:   fontbld.c
 *
 * Description:   This module creates the font summary data used by realize
 *                and enumfonts to choose a font.
 *
 *   $Revision:   1.17  $
 *	   
 *       $Date:   06 Feb 1990 11:01:04  $
 *
 *     $Author:   steved  $
 *
 *    $Logfile:   V:/deskjet/src/vcs/fontbld.c_v  $
 *
 *        $Log:   V:/deskjet/src/vcs/fontbld.c_v  $
 * 
 *    Rev 1.17   06 Feb 1990 11:01:04   steved
 * 
 * 	Changed one call from lmemcpy to lstrncpy.
 * 
 *    Rev 1.16   18 Jan 1990 12:32:50   steved
 * 
 * 	Modifications for TypeDirector.  Pass flag in font summary structure
 * 	that indicates that no algorithmic font capabilities are present for
 * 	TypeDirector fonts, NO_ALG_CAPS.
 * 
 *    Rev 1.15   12 Jan 1990 14:40:48   steved
 * 
 * 	Multiple changes to support type director fonts.  The bulk of these
 * 	changes were in getNumPasses and algFonts.  gprofileString was 
 * 	expanded to acommodate larger entries for character set, pitch, point
 * 	size, style, stroke weight, and typeface.  Other areas effected were
 * 	changeSize, the resource file (deskjet.rc), and the PFM files that
 * 	make up the PCM files.  This was tedious and not much fun.  Next time,
 * 	lets make the escape string free format!!!
 * 
 *    Rev 1.14   27 Oct 1989 13:13:52   steved
 * 
 * 	Added debug code.
 * 
 *    Rev 1.13   05 Oct 1989 14:20:28   steved
 * 
 * 	Corrected calculation of lMax to use pcmheader.pcmSize instead of a
 * 	call to SizeofResource.  
 * 
 *    Rev 1.12   03 Oct 1989 16:40:54   steved
 * 
 * 	Changes to put cartridge fonts back in resource file as PCM files.
 * 
 *    Rev 1.11   26 Sep 1989  9:23:38   steved
 * 
 * 	Added support for soft fonts.  To compute the algorithmic fonts, we
 * 	require additional information beyond what laserjet needs.  In particular,
 * 	we need the number of passes and the escape string.  This information is
 * 	obtained from the softfont download file (DL file).  To accomplish this,
 * 	four routines were added:  readnum (which was borrowed from the font
 * 	installer), getNumPasses, fmtInteger, and fmtFraction.  A new include
 * 	file was also added, numpass.h, which contains structure information
 * 	about the download file.
 * 
 *    Rev 1.10   14 Sep 1989 23:12:22   steved
 * 
 * 	PCM filename and path were not getting loaded into the font summary
 * 	in the correct place.  This resulted because algFonts was being called
 * 	prior to loading the PCM name into the font name table.  Moved call to
 * 	algFonts to the end of the load routines (loadSoftFont, loadCartridgeFont,
 * 	and loadResourceFont).
 * 
 *    Rev 1.9   13 Sep 1989 17:16:52   steved
 * 
 * 	Added debugging info to DBGdumpFSItem.
 * 
 *    Rev 1.8   12 Sep 1989 13:47:22   steved
 * 
 * 	Added call to loadUniqueName in loadFontPFM
 * 
 *    Rev 1.7   07 Sep 1989 11:05:00   robinm
 * 
 * 	Changed LANDSCAPE constant to new DMORIENT_LANDSCAPE
 * 	Changed PORTRAIT constant to new DMORIENT_PORTRAIT
 * 
 *    Rev 1.6   05 Sep 1989 14:37:44   robinm
 * 
 * 	Changed structure member orient to dm.dmOrientation
 * 
 *    Rev 1.5   24 Aug 1989  9:14:04   steved
 * 
 * 	Started adding determination of passes from pfm file
 * 
 *    Rev 1.4   16 Aug 1989 16:03:58   steved
 * 
 * 	Created new routine to handle the algorithmic fonts.  Modified
 * 	loadFontPFM to obtain the font number of passes from the memory
 * 	usage fields in the PCM files.  This is a temporary HACK until
 * 	we can modify the pfmedit program that produces the PCM files.
 * 
 *    Rev 1.3   11 Aug 1989 17:27:42   steved
 * 
 * 	Rewrote parts of buildFontSummary.
 * 
 *    Rev 1.2   07 Jul 1989  7:38:00   robinm
 * 
 * 	Changed DEVMODE to DJDEVMODE
 * 
 *    Rev 1.1   01 Jun 1989 11:45:42   steved
 * 
 * 	Single character change to loadResourceFont routine.  The
 * 	font escape strings are read from the resource file and loaded
 * 	into the font summary file (FS____.DJ) by a call to 
 * 	loadUniqueName.  The font escape string resides in the character
 * 	array fontProfile.  The actual escape starts at fontProfile[8].
 * 	One call to loadUniqueName was incorrectly passing fontProfile[6]
 * 	as the starting point of the escape.  Since offsets 6 and 7 
 * 	contained "1%", each time a bolded half-height half-width selection
 * 	was made, a "1%" would get inserted into the users text.
 * 
 * 
 *    Rev 1.0   18 Feb 1989 18:08:28   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

/***************************************************************************\
 *							Include  Files
\***************************************************************************/

#include "generic.h"
#include "resource.h"
#include "fontman.h"
#include "fonts.h"
#include "strings.h"
#include "memoman.h"
#include "fontpriv.h"
#include "fntutils.h"
#include "utils.h"
#include "lclstr.h"
#include "numpass.h"


/***************************************************************************\
 *							Utilities
\***************************************************************************/

#include "getint.c"

/***************************************************************************\
 *							Debugging Definintions
\***************************************************************************/

/* Local debug structure (mediumdumpfs must be enabled to get longdumpfs) */

#ifdef DEBUG
	#undef LOCAL_DEBUG
	#undef DBGdumpfontsummary
	#undef DBGshortdumpfs
	#undef DBGmediumdumpfs
	#undef DBGlongdumpfs
	#undef DBGdumpescape
	#undef DBGdumpdevmode
#endif

#ifdef LOCAL_DEBUG
	#define DBGentry(msg)                 DBMSG(msg)
	#define DBGerr(msg)                   DBMSG(msg)
	#define DBGbuildfont(msg)             DBMSG(msg)
	#define DBGsoftfont(msg)              DBMSG(msg)
	#define DBGloadUniqueName(msg)        DBMSG(msg)
	#define DBGexpandLockFS(msg)          DBMSG(msg)
	#define DBGcartridge(msg)             DBMSG(msg)
	#define DBGLRF(msg)                   DBMSG(msg)
	#define DBGalgFonts(msg)              DBMSG(msg)
	#define DBGloadfontpfm(msg)           DBMSG(msg)
	#define DBGfmtfraction(msg)           DBMSG(msg)
	#define DBGgetnumpasses(msg)          DBMSG(msg)
	#define DBGfmtinteger(msg)            DBMSG(msg)
	#define DBGinitLRF(msg)               DBMSG(msg)
	#define DBGbuildfontsummary(msg)      DBMSG(msg)
	#define DBGloadfontentries(msg)       DBMSG(msg)
	#define DBGinsertfontitem(msg)        DBMSG(msg)
	#define DBGloadfontnametable(msg)     DBMSG(msg)
	#define DBGinitloadsoftfont(msg)      DBMSG(msg)
	#define DBGloadsoftfont(msg)          DBMSG(msg)
	#define DBGinitloadcartridgefont(msg) DBMSG(msg)
	#define DBGloadcartridgefont(msg)     DBMSG(msg)
	#define DBGinitloadresourcefont(msg)  DBMSG(msg)
	#define DBGloadresourcefont(msg)      DBMSG(msg)
	#define DBGdupescape(msg)             DBMSG(msg)
	#define DBGloaduniquename(msg)        DBMSG(msg)
	#define DBGssfromescape(msg)          DBMSG(msg)
	#define DBGadvancekeyname(msg)        DBMSG(msg)
	#define DBGexpandlockfontsum(msg)     DBMSG(msg)
	#define DBGchangesize(msg)            DBMSG(msg)
	#define DBGcallloaduniquename(msg)    DBMSG(msg)
	#define DBGcallinsertfontitem(msg)    DBMSG(msg)
	#define DBGalgfonts(msg)              DBMSG(msg)
#else
	#define DBGentry(msg)                 /* null */
	#define DBGerr(msg)                   /* null */
	#define DBGbuildfont(msg)             /* null */
	#define DBGsoftfont(msg)              /* null */
	#define DBGloadUniqueName(msg)        /* null */
	#define DBGexpandLockFS(msg)          /* null */
	#define DBGcartridge(msg)             /* null */
	#define DBGLRF(msg)                   /* null */
	#define DBGalgFonts(msg)              /* null */
	#define DBGloadfontpfm(msg)           /* null */
	#define DBGfmtfraction(msg)           /* null */
	#define DBGgetnumpasses(msg)          /* null */
	#define DBGfmtinteger(msg)            /* null */
	#define DBGinitLRF(msg)               /* null */
	#define DBGbuildfontsummary(msg)      /* null */
	#define DBGloadfontentries(msg)       /* null */
	#define DBGinsertfontitem(msg)        /* null */
	#define DBGloadfontnametable(msg)     /* null */
	#define DBGinitloadsoftfont(msg)      /* null */
	#define DBGloadsoftfont(msg)          /* null */
	#define DBGinitloadcartridgefont(msg) /* null */
	#define DBGloadcartridgefont(msg)     /* null */
	#define DBGinitloadresourcefont(msg)  /* null */
	#define DBGloadresourcefont(msg)      /* null */
	#define DBGdupescape(msg)             /* null */
	#define DBGloaduniquename(msg)        /* null */
	#define DBGssfromescape(msg)          /* null */
	#define DBGadvancekeyname(msg)        /* null */
	#define DBGexpandlockfontsum(msg)     /* null */
	#define DBGchangesize(msg)            /* null */
	#define DBGcallloaduniquename(msg)    /* null */
	#define DBGcallinsertfontitem(msg)    /* null */
	#define DBGalgfonts(msg)              /* null */
#endif


/***************************************************************************\
 *							Forward Procedures
\***************************************************************************/

LOCAL HANDLE loadFontEntries(LPHANDLE, HANDLE, LPDJDEVMODE, LPSTR, HANDLE);
LOCAL BOOL insertFontItem(LPHANDLE, LPFONTINFO, LPLFS, LPFNT, short, char);
LOCAL void loadFontNameTable(LPHANDLE, LPDJDEVMODE, LPLFS, LPFNT);
LOCAL void initLoadSoftFont(LPLFS, LPSTR, HANDLE);
LOCAL BOOL loadSoftFont(LPFONTINFO, HANDLE, short, LPLFS, LPFNT, LPHANDLE);
LOCAL void initLoadResourceFont(LPLFS, LPDJDEVMODE);
LOCAL BOOL loadFontPFM(int,LPFONTINFO,short,LPFNT,LPSTR,char);
LOCAL BOOL loadResourceFont(LPFONTINFO, HANDLE, short, LPLFS, LPFNT, LPHANDLE);
LOCAL BOOL loadUniqueName(LPSTR, LPFNT, FNTNameList);
LOCAL BOOL dupEscape(LPFNT, LPSTR);
LOCAL SYMBOLSET ssFromEscape(LPSTR);
LOCAL LPFONTSUMMARYHDR expandLockFontSum(LPHANDLE, LPLFS, DWORD);
LOCAL BOOL loadCartridgeFont(LPFONTINFO,HANDLE,short,LPLFS,LPFNT,LPHANDLE);
LOCAL void initLoadCartridgeFont(LPLFS, LPDJDEVMODE);
LOCAL void AdvanceKeyName(LPLFS);
LOCAL void changeSize(LPSTR, short);
LOCAL void callInsertFontItem(LPSTR, LPFNT, LPLFS, LPHANDLE, LPFONTINFO,
		char, short, short);
LOCAL void callLoadUniqueName(LPSTR, LPSTR, LPFNT, LPLFS, short);
LOCAL void algFonts(LPFNT, LPLFS, LPHANDLE, LPFONTINFO, char, BOOL);
LOCAL char getNumPasses(int, LPFNT, LPLFS, BOOL);
LOCAL void fmtInteger(int, LPSTR);
LOCAL void fmtFraction(long, LPSTR);
LOCAL BYTE readnum(int, int FAR *);

#ifdef DIALOG_MESSAGES
	LOCAL void UpdateLotsOfFontsDlg(HWND, LPFNT, LPFONTINFO, WORD,
	                                WORD, LPSTR, LPSTR, LPSTR);
	int  FAR PASCAL DlgLotsOfFonts (HWND, unsigned, WORD, LONG);
#endif

#ifdef DEBUG
	LOCAL void DBGdumpFSItem(LPFONTSUMMARYHDR, short);
	LOCAL void DBGdumpFontNameTable(LPFONTSUMMARYHDR);
	LOCAL void DBGprintEscape(char *);
	LOCAL void dumpDevMode(LPDJDEVMODE);
#endif

/***************************************************************************\
 *							Global Variables
\***************************************************************************/
LOCAL BOOL gAlreadyWorking = FALSE;
extern HANDLE hLibInst; 		/* module instance handle */

/*  gprofileString must match the format of the escape strings in the 
 *  resource file (deskjet.rc) and the PCM files (hpdja.pcm, hpdjb.pcm,
 *  etc).  Note:  pfmedit.exe is used to insert the escape strings into
 *  the PCM files.
 */
LOCAL char gprofileString[] = "\033(ddc\033(sdpddd.ddhddd.ddvdddsddbdddddT";
                       /* offset  01234   56789012345678901234567890123456 */
LOCAL char galgFlag;

/***************************************************************************\
 *							Local Definitions
\***************************************************************************/

#define NORMAL_SIZE    0
#define HALF_SIZE      1
#define DOUBLE_SIZE    2
#define BOLDING        1
#define MAX_HEADER     512

/*  Alogorithmic Flags
 */
#define HALF_PITCH       1
#define DOUBLE_PITCH     2
#define HALF_HEIGHT      4
#define ALG_BOLD         8

#ifdef DEBUG

LOCAL void
dumpDevMode(LPDJDEVMODE lpEnv) {

    short ind;

    DBMSG(("     dmDeviceName: %ls\n",(LPSTR)lpEnv->dm.dmDeviceName));
    DBMSG(("     dmSpecVersion: %4xh\n",lpEnv->dm.dmSpecVersion));
    DBMSG(("     dmDriverVersion: %4xh\n",lpEnv->dm.dmDriverVersion));
    DBMSG(("     dmSize: %d\n",lpEnv->dm.dmSize));
    DBMSG(("     dmDriverExtra: %d\n",lpEnv->dm.dmDriverExtra));
    DBMSG(("     dmFields: %8lxh\n",lpEnv->dm.dmFields));
    DBMSG(("     dmOrientation: %d\n",lpEnv->dm.dmOrientation));
    DBMSG(("     dmPaperSize: %d\n",lpEnv->dm.dmPaperSize));
    DBMSG(("     dmCopies: %d\n",lpEnv->dm.dmCopies));
    DBMSG(("     dmDefaultSource: %d\n",lpEnv->dm.dmDefaultSource));
    DBMSG(("     dmPrintQuality: %d\n",lpEnv->dm.dmPrintQuality));
    DBMSG(("     dmColor: %d\n",lpEnv->dm.dmColor));
    DBMSG(("     dmDuplex: %d\n",lpEnv->dm.dmDuplex));
    DBMSG(("     prtIndex: %d\n",lpEnv->prtIndex));
    DBMSG(("     romind: %d\n",lpEnv->romind));
    DBMSG(("     romcount: %d\n",lpEnv->romcount));
    DBMSG(("     prtCaps: %4xh\n",lpEnv->prtCaps));
    DBMSG(("     prtResFac: %d\n",lpEnv->prtResFac));
    DBMSG(("     availmem: %d KB\n",lpEnv->availmem));
    DBMSG(("     paperInd: %d\n",lpEnv->paperInd));
    DBMSG(("     maxPgSoft: %d KB\n",lpEnv->maxPgSoft));
    DBMSG(("     maxSoft: %d KB\n",lpEnv->maxSoft));
    DBMSG(("     numCartridges: %d\n", lpEnv->numCartridges));

    for (ind = 0; ind < DEVMODE_MAXCART; ++ind) {
        DBMSG(("%d:  cartIndex=%d, cartind=%d, cartcount=%d\n",
	    ind, lpEnv->cartIndex[ind], lpEnv->cartind[ind],
	    lpEnv->cartcount[ind]));
    }
}
#endif

/***************************************************************************/
/**************************   Global Procedures   **************************/


/* buildFontSummary
 *
 * Build the fontSummary data structure.
 */
HANDLE FAR PASCAL buildFontSummary(lpEnviron, hLS, lpPortNm, hMd)
LPDJDEVMODE lpEnviron;
HANDLE      hLS;
LPSTR       lpPortNm;
HANDLE      hMd;
	{
	HANDLE           hFontSummary = 0;
	LPFONTSUMMARYHDR lpFontSummary = 0L;
	short            err = 0;

	DBGbuildfontsummary(("buildFontSummary(): ENTER\n"));

#ifdef DBGdumpdevmode
	dumpDevMode(lpEnviron);
#endif

	DBGentry(("BuildFontSummary(%lp,%lp,%d): %ls, %ls\n",
		lpEnviron, lpPortNm, (HANDLE)hMd, (LPSTR)lpEnviron, lpPortNm));

	DBGbuildfont(("BuildFontSummary(): gAlreadyWorking=%s\n",
		gAlreadyWorking ? "TRUE" : "FALSE"));

	DBGbuildfont(
		("BuildFontSummary(): Attempting to allocate hFontSummary\n"));

	/* Initially allocate fontSummary header.
	 */
	if (hFontSummary =
		GlobalAlloc(GMEM_MOVEABLE | GMEM_LOWER | GMEM_DDESHARE | GMEM_ZEROINIT,
		(DWORD)(sizeof(FONTSUMMARYHDR) - sizeof(FONTSUMMARY))))
		{
		/* Memory successfully allocated, build fontSummary.
		 */
		DBGbuildfont(("BuildFontSummary(): Loading hFontSummary\n"));

		/*  Load up the fontSummary struct -- after this call, hLS
		 *  is invalid.
		 */
		if (err = loadFontEntries(&hFontSummary, hLS, lpEnviron, lpPortNm, hMd))
			{
			/* Could not load fontSummary data.
			 *
			 * Error alert here if you so desire (some apps don't
			 * have a window up at this point).
			 */
			DBGerr(("BuildFontSummary(): *failed* to load lpFontSummary\n"));
			goto backout0;
			}
		}
	else
		{
		DBGerr(("BuildFontSummary(): *failed* to alloc hFontSummary\n"));
		goto backout1;
		}

	/* Font summary information successfully located.
	 */
	DBGbuildfont(("buildFontSummary(): fontSummary built, size=%ld bytes\n",
		GlobalSize(hFontSummary)));

	lpFontSummary = 0L;
	goto backout2;

backout0:
	GlobalFree(hFontSummary);

backout1:
	hFontSummary = 0;
	lpFontSummary = 0L;

	DBGbuildfont(("BuildFontSummary(): FontSummary *not* located\n"));

backout2:
	DBGbuildfont(("...end of BuildFontSummary, return %d\n", hFontSummary));

	DBGbuildfontsummary(("buildFontSummary(): EXIT\n"));

	return (hFontSummary);
	}

#ifdef DEBUG
/* DBGdumpFontSummary
 *
 * Dump font summary information.
 */
void FAR PASCAL DBGdumpFontSummary(lpFontSummary, ind)
	LPFONTSUMMARYHDR lpFontSummary;
	short            ind;
	{
	if (ind < 0)
		{
		/* Dump all items in the font summary.
		 */
		DBMSG(("numOpenDC=%d, len=%d, tblSz=%d, 1stSft=%d, softfonts=%d\n",
			lpFontSummary->numOpenDC, lpFontSummary->len,
			lpFontSummary->fnmTblSize, lpFontSummary->firstSoft,
			lpFontSummary->softfonts));
		for (ind = 0; ind < lpFontSummary->len; ++ind)
			DBGdumpFSItem(lpFontSummary, ind);
		DBMSG(("Font Name Table:\n"));
		DBGdumpFontNameTable(lpFontSummary);
		}
	else if (ind < lpFontSummary->len)
		{
		DBGdumpFSItem(lpFontSummary, ind);
		}
	else if (ind == lpFontSummary->len)
		{
		DBGdumpFontNameTable(lpFontSummary);
		}
	else
		{
		DBMSG(("DBGdumpFontSummary(): no valid index (%d) specified\n", ind));
		}
	}
#endif

/***************************************************************************/
/**************************   Local Procedures   ***************************/


/* loadFontEntries
 *
 * Fill in the fontSummary data structure, it looks like this:
 *
 *       HEADER
 *       font 1
 *       font 2
 *       .
 *       .
 *       font n
 *       fontNameTable
 *
 * The header contains the length (# fonts), version, and # open DC's for
 * the structure.  Each font contains just enough information for proc
 * RealizeObject() to select a font without loading in any resources.
 *
 * The font name table contains the names of all the fonts -- each font has
 * an index into this table (it was done this way to compact the amount
 * of space used by the names, many fonts also share the same name).
 */
LOCAL HANDLE loadFontEntries(lpHFS, hLS, lpEnviron, lpPortNm, hMd)
	LPHANDLE    lpHFS;
	HANDLE      hLS;
	LPDJDEVMODE lpEnviron;
	LPSTR       lpPortNm;
	HANDLE      hMd;
	{
	HANDLE     hFT;
	HANDLE     hFontInfo;
	LPLFS      lpLS;
	LPFNT      lpFT;
	LPFONTINFO lpFontInfo;
	short      status = 0;
	short      fontCount = 0;
	short      orient = PORTRAIT;
#ifdef DIALOG_MESSAGES
    HWND hWnd=0;
    char point[16];
    char bold[16];
    char italic[16];
#endif

	DBGloadfontentries(("loadFontEntries(): ENTER\n"));

	DBGentry(("loadFontEntries(%lp,%d,%lp,%lp,%d)\n",
		lpHFS, (WORD)hLS, lpEnviron, lpPortNm, (unsigned)hMd));

	/* Make sure the LoadFontState struct was previously allocated.
	 */
	if (!hLS)
		{
		status = FM_MEMALLOC_FAIL;
		goto backout6;
		}

	/* Lock down LoadFontState struct (created in getFileFontSummary()).
	 */
	if (!(lpLS = (LPLFS)GlobalLock(hLS)))
		{
		DBGerr(("loadFontEntries(): Could *not* lock LoadFontState\n"));
		status = FM_MEMLOCK_FAIL;
		goto backout5;
		}

	/* Count total number of key words if not already done.
	 */
	if (!gKeyCount)
		gKeyCount = countKeyWords(lpLS->keyNames);

	/*  Load the list of soft fonts from the Font Installer's section
	 *  of the win.ini file.
	 */
	if (!(lpLS->hWinSF = InitWinSF(lpLS->appName)))
		{
		DBGerr(("loadFontEntries(): Missing key names from win.ini\n"));
		status = FM_MEMALLOC_FAIL;
		goto backout4;
		}

	/* Allocate FontNameTable struct.
	 */
	if (!(hFT = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT,
		(DWORD)sizeof(FONTNAMETABLE))))
		{
		DBGerr(("loadFontEntries(): Could *not* alloc FontNameTable\n"));
		status = FM_MEMALLOC_FAIL;
		goto backout3a;
		}

	if (!(lpFT = (LPFNT)GlobalLock(hFT)))
		{
		DBGerr(("loadFontEntries(): Could *not* lock FontNameTable\n"));
		status = FM_MEMLOCK_FAIL;
		goto backout3;
		}

	/* Allocate (but don't lock) font name table.
	 */
	if (!(lpFT->hNMTBL = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT,
		(DWORD)FNTBL_LEN)))
		{
		DBGerr(("loadFontEntries(): Could *not* alloc font name table\n"));
		status = FM_MEMALLOC_FAIL;
		goto backout2;
		}
	lpFT->availMem = FNTBL_LEN;

	/* Allocate FontInfo struct.
	 */
	if (!(hFontInfo = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT,
		(DWORD)sizeof(FONTINFO))))
		{
		DBGerr(("loadFontEntries(): Could *not* alloc FontInfo\n"));
		status = FM_MEMALLOC_FAIL;
		goto backout1a;
		}

	if (!(lpFontInfo = (LPFONTINFO)GlobalLock(hFontInfo)))
		{
		DBGerr(("loadFontEntries(): Could *not* lock FontInfo\n"));
		status = FM_MEMLOCK_FAIL;
		goto backout1;
		}

	/* Set orientation based upon the printer's capabilities.
	 */
	orient = lpEnviron->dm.dmOrientation;
	if (lpEnviron->prtCaps & BOTHORIENT)
		orient = 0;

	/*  Setup the algorithmic flags for use in algFonts.  The assumption
	 *  here is that resource fonts and cartridge fonts will have all the
	 *  algorithmic properties applied.  Presently we have to make this 
	 *  assumption because these properties are not available in the resource
	 *  file and PCM files.  For softfonts, we look at the font
	 *  descriptor to determine which algorithmic properties to apply.  In
	 *  the future, we should add the algorithmic properties to the resource
	 *  file for resource fonts and to the PCM file for cartridge fonts.
	 *  Actually, we only use resource fonts for the internal fonts.  All the
	 *  cartridges are now handled as PCM files which are compiled into the
	 *  resource file.
	 */
	galgFlag = 0;
	galgFlag |= HALF_PITCH;
	galgFlag |= DOUBLE_PITCH;
	galgFlag |= HALF_HEIGHT;
	galgFlag |= ALG_BOLD;

#ifdef LOCAL_DEBUG
	DBGloadfontentries(("loadFontEntries(fontbld.c): galgFlag = %d", galgFlag));
	if (galgFlag & HALF_PITCH)
		DBGloadfontentries((", HALF_PITCH"));
	if (galgFlag & DOUBLE_PITCH)
		DBGloadfontentries((", DOUBLE_PITCH"));
	if (galgFlag & HALF_HEIGHT)
		DBGloadfontentries((", HALF_HEIGHT"));
	if (galgFlag & ALG_BOLD)
		DBGloadfontentries((", ALG_BOLD"));
	DBGloadfontentries(("\n"));
#endif		

	/* Load fonts info (ROM and cartridge) from resource file.
	 */
	initLoadResourceFont(lpLS, lpEnviron);

	while ((fontCount++ <= MAX_FONTS) &&
		loadResourceFont(lpFontInfo, hMd, orient, lpLS, lpFT, lpHFS))
		;

	/*  load 3rd party cartridge fonts remaining after 
	 *  load of resource fonts
	 */
	initLoadCartridgeFont(lpLS, lpEnviron);

	while ((fontCount++ <= MAX_FONTS) &&
		loadCartridgeFont(lpFontInfo, hMd, orient, lpLS, lpFT, lpHFS))
		;

	/*  gAlreadyWorking == TRUE when we've been enabled once already
	 *  and we tried to put up an informative dialog.  This causes
	 *  Write to re-enable the driver...so, on this recursive call
	 *  we build a fontSummary structure which lacks soft fonts.  It
	 *  contains enough information to realize fonts.
	 */
	if (gAlreadyWorking)
		lpEnviron->prtCaps |= NOSOFT;

	/*  Load soft fonts (only if printer can handle them).
	 */
	if (!(lpEnviron->prtCaps & NOSOFT))
		{
		initLoadSoftFont(lpLS, lpPortNm, hMd);

#ifdef DIALOG_MESSAGES
		/*  If we have a lot of fonts to load and the PageMaker startup
		 *  screen is up, then put up a message informing the user what
		 *  is happening.
		 */
		if ((lpLS->softfonts > LOTSOF_FONTS) && !gAlreadyWorking &&
			LoadString(hMd, IDS_POINT, point, sizeof(point)) &&
			LoadString(hMd, IDS_BOLD, bold, sizeof(bold)) &&
			LoadString(hMd, IDS_ITALIC, italic, sizeof(italic)) &&
			(hWnd = CreateDialog(hMd, (LPSTR)((DWORD)LOTSOF_FONTSDLG), 0,
				DlgLotsOfFonts)))
			{
			WORD sfcount = 0;

			gAlreadyWorking = TRUE;
			ShowWindow(hWnd, SHOW_OPENWINDOW);
			UpdateWindow(hWnd);

				{
				char captionText[64];
				short len;

				len = GetWindowText(hWnd, captionText, sizeof(captionText));
				if (sizeof(captionText) > len+1)
					lstrncpy(&captionText[len], lpPortNm, sizeof(captionText)-len-1);
				captionText[sizeof(captionText)-1] = '\0';
				SetWindowText(hWnd, captionText);
				}

			while ((fontCount++ <= MAX_FONTS) &&
				loadSoftFont(lpFontInfo, hMd, orient, lpLS, lpFT, lpHFS))
				{
				UpdateLotsOfFontsDlg(hWnd, lpFT, lpFontInfo, ++sfcount,
					lpLS->softfonts, point, bold, italic);
				}

			if (sfcount < lpLS->softfonts)
				{
				UpdateLotsOfFontsDlg(hWnd, lpFT, lpFontInfo, lpLS->softfonts,
					lpLS->softfonts, point, bold, italic);
				}
			DestroyWindow(hWnd);

			gAlreadyWorking = FALSE;
			}
		else
			{
#endif
			while ((fontCount++ <= MAX_FONTS) &&
				loadSoftFont(lpFontInfo, hMd, orient, lpLS, lpFT, lpHFS))
				;

#ifdef DIALOG_MESSAGES
			}
#endif
		}

	/* Copy in the font table, plus initialize all the variables
	 * in the fontSummary header.
	 */
	loadFontNameTable(lpHFS, lpEnviron, lpLS, lpFT);

	status = lpLS->status;

	GlobalUnlock(hFontInfo);
backout1:
	GlobalFree(hFontInfo);
backout1a:
	GlobalFree(lpFT->hNMTBL);
backout2:
	GlobalUnlock(hFT);
backout3:
	GlobalFree(hFT);
backout3a:
	EndWinSF(lpLS->hWinSF);
backout4:
	GlobalUnlock(hLS);
backout5:
	GlobalFree(hLS);
	hLS = 0;
backout6:

	DBGloadfontentries(("loadFontEntries(): EXIT\n"));

	return (status);
	}

/* insertFontItem
 *
 * Drop the font item into the fontSummary data structure.  The fonts
 * are placed in order of ascending face name, pixel height.
 */
LOCAL BOOL insertFontItem(lpHFS, lpFont, lpLS, lpFT, method, num_passes)
	LPHANDLE   lpHFS;
	LPFONTINFO lpFont;
	LPLFS      lpLS;
	LPFNT      lpFT;
	short      method;
	char       num_passes;
	{
	LPFONTSUMMARYHDR lpFontSummary;
	LPFONTSUMMARY    lpSummary;
	LPSTR            lpSource, lpDest, lpNMTBL;
	short            ind, last, ind2;

	DBGinsertfontitem(("insertFontItem(): ENTER\n"));

	DBGentry(("insertFontItem(%lp,%lp,%lp,%lp,%d,%d)\n",
		lpHFS, lpFont, lpLS, lpFT, method, num_passes));

	if (lpLS->status)
		{
		DBGinsertfontitem(("insertFontItem(): EXIT, returning FALSE, status\n"));
		return FALSE;
		}

	/* Make space for the font information (and lock fontSummary).
	 */
	if (!(lpFontSummary =
		expandLockFontSum(lpHFS, lpLS, (DWORD)sizeof(FONTSUMMARY))))
		{
		DBGerr(("insertFontItem(): failed to expand fontSummary\n"));
		lpLS->status = FM_MEMALLOC_FAIL;
		DBGinsertfontitem(("insertFontItem(): EXIT, returning FALSE, expand\n"));
		return FALSE;
		}

	/* New space created and locked.  Increment count of fonts.
	 */
	last = lpLS->numFontsLoaded;
	++lpLS->numFontsLoaded;

	/* Lock down font name table.
	 */
	if (!(lpNMTBL = GlobalLock(lpFT->hNMTBL)))
		{
		DBGerr(("insertFontItem(): failed to lock name table\n"));
		lpLS->status = FM_MEMLOCK_FAIL;
		DBGinsertfontitem(("insertFontItem(): EXIT, returning FALSE, name table\n"));
		return FALSE;
		}

	/* Locate the position in the fontSummary where this new font
	 * should be inserted.
	 */	      
	lpSummary = &lpFontSummary->f[0];
	lpSource = &lpNMTBL[lpFT->indName];

	for (ind = 0; ind < last; ++ind, ++lpSummary)
		{
		lpDest = &lpNMTBL[lpSummary->indName];

		if (lstrcmp(lpSource,lpDest) < 0)
			break;
		}

	/* Unlock font name table.
	 */
	GlobalUnlock (lpFT->hNMTBL);
	lpNMTBL = 0L;

	/* Bump all fonts after the insertion point.
	 */
	for (ind2 = last; ind2 > ind; --ind2)
		lpFontSummary->f[ind2] = lpFontSummary->f[ind2-1];

	/* Load/initialize non-metric data;
	 */
	lpSummary->offset          = lpFT->offset;
	lpSummary->symbolSet       = lpFT->symbolSet;
	lpSummary->fontID          = lpFT->fontID;
	lpSummary->indName         = lpFT->indName;
	lpSummary->indEscape       = lpFT->indEscape;
	lpSummary->indPFMPath      = lpFT->indPFMPath;
	lpSummary->indDLPath       = lpFT->indDLPath;
	lpSummary->indPFMName      = lpFT->indPFMName;
	lpSummary->indDLName       = lpFT->indDLName;
	lpSummary->lPCMOffset      = lpFT->lPCMOffset;
	lpSummary->LRUcount        = -1;
	lpSummary->memUsage        = lpFT->memUsage;
	lpSummary->onPage          = 0;
	lpSummary->indPrevSoft     = -1;
	lpSummary->indNextSoft     = -1;
	lpSummary->hExtMetrics     = 0;
	lpSummary->hWidthTable     = 0;
	lpSummary->hPairKernTable  = 0;
	lpSummary->hTrackKernTable = 0;
	lpSummary->num_passes      = num_passes;

	/* Load metric data.
	 */
	lpSummary->dfType           = lpFont->dfType;
	lpSummary->dfVertRes        = lpFont->dfVertRes;
	lpSummary->dfHorizRes       = lpFont->dfHorizRes;
	lpSummary->dfItalic         = lpFont->dfItalic;
	lpSummary->dfUnderline      = lpFont->dfUnderline;
	lpSummary->dfStrikeOut      = lpFont->dfStrikeOut;
	lpSummary->dfCharSet        = lpFont->dfCharSet;
	lpSummary->dfPitchAndFamily = lpFont->dfPitchAndFamily;
	lpSummary->dfFirstChar      = lpFont->dfFirstChar;
	lpSummary->dfLastChar       = lpFont->dfLastChar;
	lpSummary->dfDefaultChar    = lpFont->dfDefaultChar;
	lpSummary->dfBreakChar      = lpFont->dfBreakChar;

	/*  Modify weight if we have an algorithmic bolded font
	 */
	if (method % 10 == 1)
		{
		method -= 1; /* Clean up method so that the case statements work */
		if (lpFont->dfWeight == 400)
			lpSummary->dfWeight = 700;
		else if (lpFont->dfWeight == 401)
			lpSummary->dfWeight = 800;
		else lpSummary->dfWeight = lpFont->dfWeight;
		}
	else
		lpSummary->dfWeight = lpFont->dfWeight;

	switch (method)
		{
		case  HHEIGHT_WIDTH:
		case  HHEIGHT_HWIDTH:
		case  HHEIGHT_DHWIDTH:
			lpSummary->dfPoints           = lpFont->dfPoints / 2;
			lpSummary->dfAscent           = lpFont->dfAscent / 2;
			lpSummary->dfInternalLeading  = lpFont->dfInternalLeading / 2;
			lpSummary->dfExternalLeading  = lpFont->dfExternalLeading / 2;
			lpSummary->dfPixHeight        = lpFont->dfPixHeight / 2;
			break;
		default:
			lpSummary->dfPoints           = lpFont->dfPoints;
			lpSummary->dfAscent           = lpFont->dfAscent;
			lpSummary->dfInternalLeading  = lpFont->dfInternalLeading;
			lpSummary->dfExternalLeading  = lpFont->dfExternalLeading;
			lpSummary->dfPixHeight        = lpFont->dfPixHeight;
			break;
		}

	switch (method)
		{
		case HEIGHT_HWIDTH:
		case HHEIGHT_HWIDTH:
			lpSummary->dfPixWidth  = lpFont->dfPixWidth / 2;
			lpSummary->dfAvgWidth  = lpFont->dfAvgWidth / 2;
			lpSummary->dfMaxWidth  = lpFont->dfMaxWidth / 2;
			break;
		case HEIGHT_DHWIDTH:
		case HHEIGHT_DHWIDTH:
			lpSummary->dfPixWidth  = lpFont->dfPixWidth * 2;
			lpSummary->dfAvgWidth  = lpFont->dfAvgWidth * 2;
			lpSummary->dfMaxWidth  = lpFont->dfMaxWidth * 2;
			break;
		default:
			lpSummary->dfPixWidth  = lpFont->dfPixWidth;
			lpSummary->dfAvgWidth  = lpFont->dfAvgWidth;
			lpSummary->dfMaxWidth  = lpFont->dfMaxWidth;
			break;
		}

	switch (method)
		{
		case HHEIGHT_HWIDTH:
			lpSummary->algfont  = HHEIGHT_HWIDTH;
			break;
		default:
			if (galgFlag == 0)
				lpSummary->algfont = NO_ALG_CAPS;
			else
				lpSummary->algfont = 0;
			break;
		}

	/* Unlock fontSummary.
	 */
	GlobalUnlock (*lpHFS);

	DBGinsertfontitem(("insertFontItem(): EXIT, returning TRUE\n"));
	return TRUE;
	}

/* loadFontNameTable
 *
 * Append the font name table to the end of the fontSummary struct.  Also
 * fill in the header info for the fontSummary struct.
 */
LOCAL void loadFontNameTable(lpHFS, lpEnviron, lpLS, lpFT)
	LPHANDLE    lpHFS;
	LPDJDEVMODE lpEnviron;
	LPLFS       lpLS;
	LPFNT       lpFT;
	{
	LPFONTSUMMARYHDR lpFontSummary;
	LPSTR            lpNMTBL;
	short            len;

	DBGloadfontnametable(("loadFontNameTable(): ENTER\n"));

	DBGentry(("loadFontNameTable(%lp,%lp,%lp,%lp)\n",
		lpHFS, lpEnviron, lpLS, lpFT));

	if (lpLS->status)
		{
		DBGloadfontnametable(("loadFontNameTable(): EXIT, status\n"));
		return;
		}

	/* Add more memory to fontSummary struct.
	 */
	if (!(lpFontSummary =
		expandLockFontSum(lpHFS, lpLS, (DWORD)lpFT->tblSize)))
		{
		DBGerr(("loadFontNameTable(): failed to expand fontSummary\n"));
		lpLS->status = FM_MEMALLOC_FAIL;
		DBGloadfontnametable(("loadFontNameTable(): EXIT, expand\n"));
		return;
		}

	/* Lock down font name table.
	 */
	if (!(lpNMTBL = GlobalLock(lpFT->hNMTBL)))
		{
		DBGerr(("loadFontNameTable(): failed to lock name table\n"));
		lpLS->status = FM_MEMLOCK_FAIL;
		DBGloadfontnametable(("loadFontNameTable(): EXIT, name table\n"));
		return;
		}

	/* Copy the font name table to the end of the fontSummary struct.
	 */
	len = lpLS->numFontsLoaded;
	lmemcpy((LPSTR)&lpFontSummary->f[len], lpNMTBL, lpFT->tblSize);

	/* Unlock font name table.
	 */
	GlobalUnlock (lpFT->hNMTBL);
	lpNMTBL = 0L;

	/* Load fontSummary header.
	 */
	lpFontSummary->numOpenDC = 1;
	lpFontSummary->len       = len;
	lpFontSummary->firstSoft = -1;
	lpFontSummary->newFS     = TRUE;
	lpFontSummary->softfonts = lpLS->softfonts;
	lmemcpy((LPSTR) &lpFontSummary->environ, (LPSTR)lpEnviron,
		sizeof(DJDEVMODE));
#ifdef DEBUG
	lpFontSummary->fnmTblSize = lpFT->tblSize;
#endif

	/* Debug stuff: dump the whole damn thing.
	 */
#ifdef DBGdumpfontsummary
	DBMSG(("\n"));
	DBMSG(("BuildFontSummary(): New font summary structure created\n"));
	DBGdumpFontSummary(lpFontSummary, -1);
#endif

	/* Unlock fontSummary.
	 */
	GlobalUnlock (*lpHFS);

	DBGloadfontnametable(("loadFontNameTable(): EXIT\n"));

	}

/*  initLoadSoftFont
 *
 */
LOCAL void initLoadSoftFont(lpLS, lpPortName, hModule)
	LPLFS lpLS;
	LPSTR lpPortName;
	HANDLE hModule;
	{

	DBGinitloadsoftfont(("initLoadSoftFont(): ENTER\n"));

	DBGentry(("initLoadSoftFont(%lp,%lp,%d)\n", lpLS, lpPortName, hModule));

	if (lpLS->status)
		{
		DBGinitloadsoftfont(("initLoadSoftFont(): EXIT, status\n"));
		return;
		}

	DBGinitloadsoftfont(("initLoadSoftFont(): EXIT\n"));

	}

/*
 *  loadFontPFM
 *
 *  This function is used by loadSoftFont and loadCartridgeFont as the
 *  operation of the two are very similar.  Management of soft fonts is
 *  on a font-by-font basis, so PFM's appear in individual files with
 *  no seek offsets.  PCM files, however, contain a number of PFMs and
 *  specify a seek offset to the beginning of the PFM.
 *
 *  The seek offset should already be in lpFT->lPCMOffset, and should
 *  be zero for SF pfm files.
 *
 *
 */

LOCAL BOOL
loadFontPFM(hFile, lpFontInfo, orient, lpFT, lpDL, num_passes)
	int        hFile;
	LPFONTINFO lpFontInfo;
	short      orient;
	LPFNT      lpFT;
	LPSTR      lpDL;
	char       num_passes;
	{

	int   err;
	short emOrientation;
	long  lPCM=lpFT->lPCMOffset;
	DWORD seek, extMOffset, drvInfo;
	LPSTR lpBuf = (LPSTR) lpFT->workBuf;
	BOOL  fontLoaded = FALSE, hasEsc = FALSE;
	long  lmem;
	int   imem;
	char  passes[6];

	DBGloadfontpfm(("loadFontPFM(): ENTER\n"));

	DBGentry(("loadFontPFM(%x,%lp,%x,%lp) (seeks offset by %ld)\n",
		hFile,lpFontInfo,orient,lpFT,lPCM));

	DBGloadfontpfm(("loadFontPFM(): ENTER\n"));

	/* read header stuff
	 */
	err = _lread(hFile, (LPSTR) lpFontInfo, sizeof(FONTINFO));

	/*  Move file pointer to after width table in file.
	 *  (for fixed pitch fonts the table does not exist)
	 */
	seek = sizeof(PFMHEADER) - 2;
	if (lpFontInfo->dfPitchAndFamily & 0x1)
		{
		seek += (lpFontInfo->dfLastChar - lpFontInfo->dfFirstChar + 2) * 2;
		DBGloadfontpfm(("loadFontPFM(): proportional"));
		}
	else
		DBGloadfontpfm(("loadFontPFM(): fixed"));

	DBGloadfontpfm((" font, seek offset %ld (relative to %ld = %ld)\n",
		seek, lPCM, lPCM+seek));

	_llseek(hFile, lPCM+seek, 0);
	err += _lread(hFile, lpBuf, sizeof(PFMEXTENSION));

	/*  Get offsets to struct in file we want to read.
	 */
	extMOffset = ((LPPFMEXTENSION)lpBuf)->dfExtMetricsOffset;
	drvInfo = ((LPPFMEXTENSION)lpBuf)->dfDriverInfo;

	DBGloadfontpfm((
		"loadFontPFM(): extMOffset=%ld, drvInfo=%ld\n",extMOffset,drvInfo));

	if (extMOffset)
		{
		/*  Extended text metrics: orientation.
		 */
		_llseek(hFile, lPCM+extMOffset, 0);
		err += _lread(hFile, lpBuf, sizeof(EXTTEXTMETRIC));

		emOrientation = ((LPEXTTEXTMETRIC)lpBuf)->emOrientation;

		err -= sizeof(EXTTEXTMETRIC);
		}
	else
		{
		/*  No extended text metrics, allow any orientation.
		 */
		DBGerr(("loadFontPFM(): no extTextMetric, making default\n"));
		emOrientation = 0;
		}

	lpFT->indEscape = -1;

	if (drvInfo)
		{
		int terr = 0;

		_llseek(hFile, lPCM+drvInfo, 0);
		terr = _lread(hFile, lpBuf, sizeof(DRIVERINFO)) - sizeof(DRIVERINFO);

		/*  HACK:  Until pfmedit is modified to contain the number of passes
		 *  for DeskJet fonts, use the memory usage field to track number of
		 *  passes.  pfmedit stuffs memory usage into driverinfo.epMemUsage.
		 */
		lmem = ((LPDRIVERINFO)lpBuf)->epMemUsage;
		imem = (int)lmem;
		DBGloadfontpfm(("loadFontPFM(): num_passes = %d\n", imem));
		imem = itoa(imem, (LPSTR)passes);
		num_passes = passes[0];

#ifdef MEMORY_MANAGER
		lpFT->memUsage = ((LPDRIVERINFO)lpBuf)->epMemUsage;
#else
		lpFT->memUsage = 0L;
#endif
		lpFT->symbolSet = ((LPDRIVERINFO)lpBuf)->xtbl.symbolSet;

		/*  If an escape string exists and the file is permanently downloaded,
		 *  then load the escape string so we'll treat it like a ROM/cartridge
		 *  font.
		 */
		if (!terr && ((LPDRIVERINFO)lpBuf)->epEscape && (!lpDL || !*lpDL))
			{
			int i = -1;
			terr = 0;
			_llseek(hFile, lPCM+((LPDRIVERINFO)lpBuf)->epEscape, 0);

			do
				{
				++i;
				terr += _lread(hFile, (LPSTR)&lpBuf[i], 1) - 1;
				}
			while (!terr && lpBuf[i] && (i < WBUF_LEN-1));

			lpBuf[i+1] = '\0';

			DBGloadfontpfm(("loadFontPFM(): PFM file contains an escape string"
				" (%ls)\n", lpBuf));

			/* Remember if lpBuf contains an escape string, used later */

			hasEsc = (!terr && i);
			}

		if (terr)
			{
			/* If we detected an err while trying to read driver info, then
			 * zero drvInfo ptr so we'll use the defaults.
			 */
			DBGerr(("loadFontPFM(): could *not* load driver info at %ld\n",
				drvInfo));
			drvInfo = 0L;
			}
		}

	if (!drvInfo)
		{

		/*  No driver info, make best guess.
		 */
		DBGerr(("loadFontPFM(): no driverInfo, making default\n"));

#ifdef MEMORY_MANAGER
		lpFT->memUsage =
			FontMEM((lpFontInfo->dfLastChar - lpFontInfo->dfFirstChar),
			lpFontInfo->dfAvgWidth, lpFontInfo->dfPixHeight);
#else
		lpFT->memUsage = 0L;
#endif

		if (lpFontInfo->dfLastChar < 255)
			lpFT->symbolSet = epsymGENERIC7;
		else
			lpFT->symbolSet = epsymGENERIC8;

		lpFT->indEscape = -1;
		}

	/* err == 0 if we read all the bytes we were supposed to read.
	 */
	err -= sizeof(PFMEXTENSION) + sizeof(FONTINFO) ;

	DBGloadfontpfm(("loadFontPFM(): err=%d, extMOffset=%ld, drvInfo=%ld, "
		"indEscape=%d\n", err, extMOffset, drvInfo, lpFT->indEscape));
	DBGloadfontpfm(("               emOrientation=%d, memUsage=%ld, "
		"symbolSet=%d\n", emOrientation, lpFT->memUsage, lpFT->symbolSet));

	/* Continue if no errs so far and this font has a face name and
	 * the right orientation.
	 */

	if (!err && lpFontInfo->dfFace && ((orient == 0) || (emOrientation == 0) ||
		((orient == DMORIENT_PORTRAIT)	&& (emOrientation == 1)) ||
		((orient == DMORIENT_LANDSCAPE) && (emOrientation == 2))))
		{
		/* lpBuf might contain the font escape string, load into font
		 * summary if it does (after we decide we want the font, but before
		 * we overwrite lpBuf).
		 */

		DBGloadfontpfm((
			"loadFontPFM(): Just before loadUniqueName for escape\n"));

		if (hasEsc)
			{
			loadUniqueName(lpBuf, lpFT, fnt_escape);

			DBGloadfontpfm(("loadFontPFM(): Escape %ls present and loaded\n",
				lpBuf));
			}
	
		_llseek(hFile, lPCM+(long)lpFontInfo->dfFace, 0);
		lmemset(lpBuf, 0, WBUF_LEN);

		/*  Read font name, 'err' counts number of chars read. */

		do
			{
			_lread(hFile, lpBuf, 1);
			}
		while (*(lpBuf++) && (++err < WBUF_LEN));

		*lpBuf = '\0';
		lpBuf = (LPSTR) lpFT->workBuf;

		fontLoaded = loadUniqueName(lpBuf, lpFT, fnt_fontname);

		DBGloadfontpfm(("loadFontPFM(): Fontname %ls loaded\n", lpBuf));
		}

	DBGloadfontpfm(("loadFontPFM(): EXIT\n"));

	return fontLoaded;
	}

/*  loadSoftFont
 *
 *  Load the next soft font listed in the WIN.INI file.  The format of
 *  the names in the file are as follows:
 *
 *      SoftFont1=myfont1.pfm,cuor7nm.usp
 *      SoftFont2=thefont.pfm,ccmnu8.usp
 *      SoftFont3=permfont.pfm
 *      SoftFont4=lefont.pfm
 *
 *  The key names are SoftFont1, SoftFont2, etc.  The .pfm files are the
 *  first argument following each key name, and the download font files are
 *  the files following the .pfm file.  If no download font is listed,
 *  then the file is permanently downloaded to the printer, so we still read
 *  the .pfm but we never attempt to download it.
 */
LOCAL BOOL loadSoftFont(lpFontInfo, hModule, orient, lpLS, lpFT, lpHFS)
	LPFONTINFO lpFontInfo;
	HANDLE     hModule;
	short      orient;
	LPLFS      lpLS;
	LPFNT      lpFT;
	LPHANDLE   lpHFS;
	{
	HANDLE hWinSF = lpLS->hWinSF;
	LPSTR  lpBuf = (LPSTR) lpFT->workBuf;
	LPSTR  lpPFM, lpDL;
	BOOL   fontLoaded = FALSE;
	int    hFile, err;
	char   num_passes = '1';
	char   szDLName[64];

	DBGloadsoftfont(("loadSoftFont(): ENTER\n"));

	DBGentry(("loadSoftFont(%lp,%d,%lp,%lp)\n",
		lpFontInfo, orient, lpLS, lpFT));

	if (lpLS->status)
		{
		DBGloadsoftfont(("loadSoftFont(): EXIT, status\n"));
		return FALSE;
		}

	lpFT->lPCMOffset=0L;            /* not in PCM; don't offset */

	lpPFM = lpFT->softFontBuf;
	lpDL = 0L;

	DBGsoftfont(("loadSoftFont():  softFontBuf = %ls\n", lpFT->softFontBuf));

	while (!fontLoaded && (lpFT->fontID =
		NextWinSF(hWinSF,lpPFM,sizeof(lpFT->softFontBuf))) > -1)
		{
		/*  lpPFM points to file.pfm, advance lpDL to next name (download
		 *  font) or end of string (permanently downloaded font).
		 */
		for (lpDL=lpPFM; *lpDL && *lpDL != ','; ++lpDL)
			;

		/*  Turn comma (if found) into NULL.
		 */
		if (*lpDL == ',')
			*(lpDL++) = '\0';

		DBGsoftfont(("loadSoftFont(): id=%d, pfm=%ls, dl=%ls\n",
			lpFT->fontID, lpPFM, lpDL));

		/*  Open PFM file.
		 */
		if ((hFile = _lopenp(lpPFM, OF_READ)) > 0)
			{
			/*  File successfully opened.  Read FONTINFO.
			 */

			/* make sure seeks go right
			 */
			lpFT->lPCMOffset=0L;

			/* grab the header stuff
			 */
			err = _lread(hFile, lpBuf, sizeof(PFMSHORTHEADER));

			/* if no error, grab the PFM!
			 */
			if (err==sizeof(PFMSHORTHEADER))
				fontLoaded=loadFontPFM(hFile,lpFontInfo,orient,lpFT,lpDL,
					num_passes);
			else
				fontLoaded=FALSE;

			DBGsoftfont(("loadSoftFont(): %ls: fontLoaded=%s\n",
				lpPFM, fontLoaded ? "TRUE" : "FALSE"));

			_lclose (hFile);
			}
#ifdef LOCAL_DEBUG
		else
			{
			DBGerr(("loadSoftFont(): *failed* to open %ls\n", lpPFM));
			}
#endif
		}

	lpFT->offset     = -1;
	lpFT->indPFMPath = -1;
	lpFT->indDLPath  = -1;
	lpFT->indPFMName = -1;
	lpFT->indDLName  = -1;

	if (fontLoaded && loadUniqueName(lpPFM, lpFT, fnt_pfmname))
		{
		if (*lpDL && !loadUniqueName(lpDL, lpFT, fnt_dlname))
			{
			DBGerr(("loadSoftFont(): failed to load download file name\n"));
			lpLS->status = FM_STRINGALLOC_FAIL;
			fontLoaded = FALSE;
			}
		}
	else if (fontLoaded)
			{
			DBGerr(("loadSoftFont(): failed to load pfm file name\n"));
			lpLS->status = FM_STRINGALLOC_FAIL;
			fontLoaded = FALSE;
			}

	/*  Before we can call algFonts, we must have the escape string and
	 *  the number of passes required to print the font.  Both of these
	 *  pieces of information are only available from the download file
	 *  (DL file).  For permanent soft fonts, the code above does not
	 *  obtain the download file name, so get it here:
	 */
	if (fontLoaded && !*lpDL)
		{
		DBGsoftfont(("loadSoftFont(): appName = %ls\n", lpLS->appName));

		GetProfileString(lpLS->appName, lpPFM, szDLName, szDLName, 
			sizeof(szDLName));

		DBGsoftfont(("loadSoftFont(): workBuf = %ls\n", (LPSTR)szDLName));

		lpDL=szDLName;

		DBGsoftfont(("loadSoftFont(): dl = %ls\n", lpDL));

		if (!loadUniqueName(lpDL, lpFT, fnt_dlname))
			{
			DBGerr(("loadSoftFont(): failed to load download file name\n"));
			lpLS->status = FM_STRINGALLOC_FAIL;
			fontLoaded = FALSE;
			}
		}

	if(fontLoaded)
		{
		/*  Now that we have the name of the download file, obtain the number
		 *  of passes and the escape string by reading the download file.
		 */
		hFile = -1;
		if ((hFile = _lopenp(lpDL, OF_READ)) > 0)
			{
			num_passes = getNumPasses(hFile, lpFT, lpLS, fontLoaded);
			_lclose(hFile);
			}
		else
			{
			DBGerr(("loadSoftFont():  Unable to open download file\n"));
			}

		/*  Handle the algorithmic fonts.
		 */
		algFonts(lpFT, lpLS, lpHFS, lpFontInfo, num_passes, FALSE);
	 
		}

	DBGloadsoftfont(("loadSoftFont(): EXIT\n"));

	return (fontLoaded);
	}

/*
 *  initLoadCartridgeFont
 *
 *  initializes loading a font from a cartridge defined by a PCM file.
 *
 *  PCM file names appear in cartridgen entries in WIN.INI.
 *
 */
LOCAL void initLoadCartridgeFont(lpLS, lpEnviron)
	LPLFS        lpLS;
	LPDJDEVMODE lpEnviron;
	{
	int i,j;

	DBGinitloadcartridgefont(("initLoadCartridgeFont(): ENTER\n"));

	DBGentry(("initLoadCartridge(%lp,%lp)\n",lpLS,lpEnviron));

	if (lpLS->status)
		{
		DBGinitloadcartridgefont(("initLoadCartridgeFont(): EXIT, status\n"));
		return;
		}

	lpLS->currentCart=0;
	for (i=j=0; i<DEVMODE_MAXCART && i<lpEnviron->numCartridges; i++)
		lpLS->nextCFont[j++] = lpEnviron->cartIndex[i];

	lpLS->numCartridges=j;

	lpLS->currentCart=-1;       /* fh of PCM file */

	lpLS->lastRFont=lpLS->nextRFont=-1;     /* use for name indices */

	DBGcartridge((
		"initLoadCartridgeFont(): number of 3rd party carts=%d\n",j));

	DBGinitloadcartridgefont(("initLoadCartridgeFont(): EXIT\n"));

	}

/*
 *  loadCartridgeFont
 *
 *  loads a font from a cartridge PCM file
 */
LOCAL BOOL loadCartridgeFont(lpFontInfo, hModule, orient, lpLS, lpFT, lpHFS)
	LPFONTINFO lpFontInfo;
	HANDLE     hModule;
	short      orient;
	LPLFS      lpLS;
	LPFNT      lpFT;
	LPHANDLE   lpHFS;
	{
	long        err;
	int         hF,iT;
	long        lSeek;
	char        *pch, *pch2;
	char        szPCMName[64];
	PCMHEADER   pcmheader;
	BOOL        fontLoaded=FALSE;
	LPSTR       lpBuf=(LPSTR) lpFT->workBuf;
	static char szVar[sizeof(CART_LABEL)+6]=CART_LABEL;
	HANDLE      hPCM;
	static long lMax;
	char        num_passes = '1';

	DBGloadcartridgefont(("loadCartridgeFont(): ENTER\n"));
	
	DBGentry(("loadCartridgeFont(%lp,%d,%lp,%lp)\n",
		lpFontInfo,orient,lpLS,lpFT));

	DBGcartridge(("loadCartridgeFont(): ENTER\n"));

	if (lpLS->status)
		{
		DBGloadcartridgefont(("loadCartridgeFont(): EXIT, status\n"));
		return FALSE;
		}

GetNextCartridge:

	DBGcartridge(("loadCartridgeFont(): at label GetNextCartridge:\n"));
	DBGcartridge(("loadCartridgeFont(): lpLS->currentCart = %d\n",
		lpLS->currentCart));

	/* do we have an open PCM file?
	 */
	while (lpLS->currentCart==-1)
		{
		DBGcartridge(("loadCartridgeFont(): at start of main while loop\n"));
		DBGcartridge(("loadCartridgeFont(): lpLS->numCartridges = %d\n",
			lpLS->numCartridges));

		if (lpLS->numCartridges)
			{
			/* try opening next cartridge.
			 * get the cartindex
			 */
			iT=lpLS->nextCFont[--lpLS->numCartridges];

			DBGcartridge((
				"loadCartridgeFont(): loading file for cartindex %d\n",iT));

			if (iT<0)
				iT=-iT;

			DBGcartridge(("loadCartridgeFont(): iT = %d\n", iT));
			DBGcartridge(("loadCartridgeFont(): PCMFILE = %d\n", PCMFILE));

			if (hPCM = FindResource(hLibInst,(LPSTR)(DWORD)(WORD)iT,
				(LPSTR)(DWORD)PCMFILE))
				{
				/* use the driver as the PCM file!!!  Since we store the
				 * offset of the PFM it's ok that the PCM header is not
				 * at the beginning of the file...
				 */
				GetModuleFileName(hLibInst,szPCMName,sizeof(szPCMName));

				DBGcartridge(("loadCartridgeFont(): szPCMName = %ls\n",
					(LPSTR)szPCMName));

				hF = AccessResource(hLibInst,hPCM);

				DBGcartridge(("loadCartridgeFont(): file handle = %d\n", hF));

				if (hF < 0)
					continue;
				}
			else
				{
				/* cartridge not in resources, get PCM filename from
				 * WIN.INI and use that file
				 */
				/* I do believe we must have cartindex > 0 since
				 * 0 is used for "None", so do a semi-brain-dead conversion.
				 */
				for (pch=szVar+sizeof(CART_LABEL)-1; iT; iT/=10,pch++)
					*pch = (char)(iT%10) + '0';

				/* null terminate
				 */
				*pch--=0;

				/* reverse the integer string if necessary (loop above does things
				 * a little backwards...
				 */
				for (pch2=szVar+sizeof(CART_LABEL)-1; pch2<pch; pch2++,pch--)
					{
					(char)iT = *pch2;
					*pch2 = *pch;
					*pch = (char)iT;
					}

				/* read the PCM filename from the font installer's WIN.INI setting
				 */

				GetProfileString(lpLS->appName,szVar,"",szPCMName,sizeof(szPCMName));

				DBGcartridge((
					"loadCartridgeFont(): [%ls] %ls = %ls\n",(LPSTR)lpLS->appName,
					(LPSTR)szVar,(LPSTR)szPCMName));

				/* did we get anything?
				 */
				if (!szPCMName[0])
					continue;

				/* try opening the file.  If it didn't work, blow it off and try
				 * for the next one.
				 */
				hF = _lopenp(szPCMName, OF_READ);
				if (hF<=0)
					{
					DBGerr(("failed to open %ls",(LPSTR)szPCMName));
					continue;
					}
				}

			/* try reading the header
			 */
			if (_lread(hF,(LPSTR)&pcmheader,sizeof(PCMHEADER))
				!= sizeof(PCMHEADER)
				|| pcmheader.pcmMagic != PCM_MAGIC          /* vfy its a PCM */
				|| pcmheader.pcmVersion != PCM_VERSION)
				{
				DBGerr(("header read failure\n"));
				_lclose(hF);
				continue;
				}

			/* figure out when we are out of PFM's by defining an
			 * offset we know will greater than the beginning of the
			 * last PFM
			 */

			DBGcartridge(("loadCartridgeFont(): current position = %ld\n",
				_llseek(hF,0L,1)));
			DBGcartridge(("loadCartridgeFont(): SizeofResource = %d\n",
				pcmheader.pcmSize));
			DBGcartridge(("loadCartridgeFont(): sizeof(PFMHEADER) = %d\n",
				sizeof(PFMHEADER)));

			lMax = _llseek(hF,0L,1) + pcmheader.pcmSize - sizeof(PFMHEADER);

			DBGcartridge(("loadCartridgeFont(): lMax = %ld\n", lMax));


			DBGcartridge((
				"loadCartridgeFont(): PFMList=%ld\n",pcmheader.pcmPFMList));

			/*  Seek to first PFM in file.  i.e. skip over the cartridge title
			 *  string.
			 */
			_llseek(hF,pcmheader.pcmPFMList-(long)sizeof(PCMHEADER),1);

			lpLS->currentCart=hF;
            
			}
		else
			{
			DBGcartridge((
				"loadCartridgeFont(): no more 3rd party cartridges\n"));
			DBGloadcartridgefont(("loadCartridgeFont(): EXIT, no more\n"));
			return FALSE;
			}
		} /* end while (lpLS->currentCart==-1)
		   */

	/* get PCM file handle
	 */
	hF=lpLS->currentCart;

	/* get the file offset of the beginning of this PFM
	 */
	lSeek=lpFT->lPCMOffset=_llseek(hF,0L,1);

	DBGcartridge((
		"loadCartridgeFont(): beginning of this PFM is %ld\n",lSeek));

	err=_lread(hF,lpBuf,sizeof(PFMSHORTHEADER));

	/* an error? close this cartridge and look for the next one...
	 */
	if (err!=sizeof(PFMSHORTHEADER))
		{
		DBGcartridge(("loadCartridgeFont(): failed to read PFM header\n"));
		_lclose(hF);

		/* remember to get a new file name
		 */
		lpLS->nextRFont=lpLS->lastRFont=lpLS->currentCart=-1;
		goto GetNextCartridge;
		}

	/* remember where the end of the PFM is
	 */
	lSeek+=((PFMSHORTHEADER FAR *)lpBuf)->dfSize;
	  
	DBGcartridge((
		"loadCartridgeFont(): beginning of next PFM is %ld\n",lSeek));

	/* load the PFM from the file
	 */
	fontLoaded = loadFontPFM(hF,lpFontInfo,orient,lpFT,(LPSTR)0L,num_passes);

	DBGcartridge(("loadCartridgeFont(): %s returned from loadFontPFM\n",
		fontLoaded ? "TRUE" : "FALSE"));

	/* if we don't want this font, go see if there is another
	 */
	if (fontLoaded)
		{
		lpFT->indDLPath = -1;
		lpFT->indDLName = -1;
		lpFT->offset    = -1;

		if (lpLS->nextRFont == -1)
			{
			/* first font in a given PCM, need to add the name in szPCMName.
			 * initialize name indices...
			 */
			lpFT->indPFMPath = -1;
			lpFT->indPFMName = -1;

			/* allocate space for the name of PCM file
			 */
			if (loadUniqueName(szPCMName,lpFT,fnt_pfmname))
				{
				lpLS->nextRFont = lpFT->indPFMName;
				lpLS->lastRFont = lpFT->indPFMPath;
				}
			else
				{
				lpLS->status = FM_STRINGALLOC_FAIL;
				fontLoaded   = FALSE;
				}
			}
		else
			{
			/* szPCMName does not contain a valid filename, so we'll use the
			 * indices stored in lpLS
			 */
			lpFT->indPFMName = lpLS->nextRFont;
			lpFT->indPFMPath = lpLS->lastRFont;
			}
		}

	if (lMax && lMax <= lSeek)
		{
		/* get a new file next time around
		 */
		_lclose(hF);
		lpLS->nextRFont=lpLS->lastRFont=lpLS->currentCart=-1;
		}
	else
		{
		/* find the next PFM
		 */
		_llseek(hF,lSeek,0);
		}

	if (!fontLoaded)
		goto GetNextCartridge;

	/*  Handle the algorithmic fonts.
	 */

	DBGcartridge(("loadCartridgeFont(): calling algFonts\n"));

	algFonts(lpFT, lpLS, lpHFS, lpFontInfo, num_passes, FALSE);

	DBGcartridge(("loadCartridgeFont(): EXIT - returning %s...\n",
		fontLoaded?"TRUE":"FALSE"));

	DBGloadcartridgefont(("loadCartridgeFont(): EXIT\n"));

	return fontLoaded;
	}

/* initLoadResourceFont
 *
 * Setup to load font information from the resource files.  These fonts
 * are the ROM and cartridge fonts.  We will load in a directory file
 * that contains only top-level FONTINFO for all the available fonts.
 */
LOCAL void initLoadResourceFont(lpLS, lpEnviron)
	LPLFS       lpLS;
	LPDJDEVMODE lpEnviron;
	{
	short ind;

	DBGinitloadresourcefont(("initLoadResourceFont(): ENTER\n"));

	DBGentry(("initLoadResourceFont(%lp,%lp)\n", lpLS, lpEnviron));

	if (lpLS->status)
		{
		DBGinitloadresourcefont(("initLoadResourceFont(): EXIT, status\n"));
		return;
		}

	lpLS->nextRFont = lpEnviron->romind;
	lpLS->lastRFont = lpEnviron->romind + lpEnviron->romcount - 1;

#if defined(CARTS_IN_RESOURCE)	/*--------------------------------------*/

	for (ind = 0;
		(ind < DEVMODE_MAXCART) && (ind < lpEnviron->numCartridges);
		++ind)
		{
		lpLS->nextCFont[ind] = lpEnviron->cartind[ind];
		lpLS->lastCFont[ind] =
			lpEnviron->cartind[ind] + lpEnviron->cartcount[ind] - 1;

		DBGinitLRF(("initLRF(): nextCFont[%d] = %d\n", ind, lpLS->nextCFont[ind]));
		DBGinitLRF(("initLRF(): lastCFont[%d] = %d\n", ind, lpLS->lastCFont[ind]));

		}
	lpLS->numCartridges = ind;
	lpLS->currentCart   = 0;

#endif	/*-- defined(CARTS_IN_RESOURCE) --------------------------------*/

	DBGinitloadresourcefont(("initLoadResourceFont(): EXIT\n"));

	}

/* loadResourceFont
 *
 * Load the next resource font.  If we've loaded them all, return false.
 */
LOCAL BOOL loadResourceFont(lpFontInfo, hModule, orient, lpLS, lpFT, lpHFS)
	LPFONTINFO lpFontInfo;
	HANDLE     hModule;
	short      orient;
	LPLFS      lpLS;
	LPFNT      lpFT;
	LPHANDLE   lpHFS;
	{
	LPPFMHEADER lpPFM;
	HANDLE      hResInfo, hResData;
	LPSTR       lpFontProfile, lpFaceName;
	BOOL        loadit = FALSE;
	int         thisFont = -1, len;
	short       i;
	char        sepchar;
	char        fontProfile[256];
	char        tmpfontProfile[256];
	char        pitch[10];
	char        facename[80];
	char        tmpfacename[80];
	char        point[10];
	int         index = 0;
	int         no_alg = 0;
	char        num_passes;

	DBGloadresourcefont(("loadResourceFont(): ENTER\n"));

	DBGentry(("\nloadResourceFont(%lp,%d,%d,%lp,%lp,%lp)\n",
		lpFontInfo, (HANDLE)hModule, orient, lpLS, lpFT, lpHFS));

	if (lpLS->status)
		{
		DBGloadresourcefont(("loadResourceFont(): EXIT, status\n"));
		return FALSE;
		}

	lpFT->lPCMOffset = 0L;        /* don't offset; not in PCM */

	do
		{
		/* Determine next font to load.
		 */
		DBGLRF(("\nloadResourceFont():\n"));
		DBGLRF(("   ... currentCart   = %d\n",lpLS->currentCart));
		DBGLRF(("   ... numCartridges = %d\n",lpLS->numCartridges));
		DBGLRF(("   ... nextRFont     = %d\n",lpLS->nextRFont));
		DBGLRF(("   ... lastRFont     = %d\n",lpLS->lastRFont));
		DBGLRF(("   ... nextCFont[0]  = %d\n",lpLS->nextCFont[0]));
		DBGLRF(("   ... lastCFont[0]  = %d\n",lpLS->lastCFont[0]));
		DBGLRF(("   ... nextCFont[1]  = %d\n",lpLS->nextCFont[1]));
		DBGLRF(("   ... lastCFont[1]  = %d\n",lpLS->lastCFont[1]));

		DBGLRF(("LRF(): lpLS->currentCart = %d\n", lpLS->currentCart));
		DBGLRF(("LRF(): lpLS->numCartridges = %d\n", lpLS->numCartridges));
		DBGLRF(("LRF(): lpLS->nextCFont[%d] = %d\n", lpLS->currentCart,
			lpLS->nextCFont[lpLS->currentCart]));
		DBGLRF(("LRF(): lpLS->lastCFont[%d] = %d\n", lpLS->currentCart,
			lpLS->lastCFont[lpLS->currentCart]));

#if defined(CARTS_IN_RESOURCE)	/*--------------------------------------*/

		if (((i = lpLS->currentCart) < lpLS->numCartridges &&
			lpLS->nextCFont[i] <= lpLS->lastCFont[i]) ||
			((i = ++lpLS->currentCart) < lpLS->numCartridges &&
			lpLS->nextCFont[i] <= lpLS->lastCFont[i]))
			{
			DBGLRF(("... Cartridge Font\n"));
			/* Load cartridge font.
			 */
			thisFont = lpLS->nextCFont[lpLS->currentCart];
			len = LoadString(hModule, CART_ESC_BASE+thisFont,
				fontProfile, sizeof(fontProfile));
			++lpLS->nextCFont[lpLS->currentCart];
			}
		else

#endif	/*-- defined(CARTS_IN_RESOURCE) --------------------------------*/

		if (lpLS->nextRFont <= lpLS->lastRFont)
			{
			DBGLRF(("... ROM Font\n"));
			/* Load memory resident font.
			 */
			thisFont = lpLS->nextRFont;
			len = LoadString(hModule, ROM_ESC_BASE+thisFont,
				fontProfile, sizeof(fontProfile));
			++lpLS->nextRFont;
			}
		else
			{
			/* No more font resources to load.
			 */
			DBGloadresourcefont(("loadResourceFont(): EXIT, no more\n"));
			return FALSE;
			}

		DBGLRF(("... thisFont      = %d\n",thisFont));
		DBGLRF(("... len           = %d\n",len));

		if (!len)
			{
			DBGerr(("loadResourceFont(): could *not* load profile string %d\n",
				thisFont));
			lpLS->status = FM_RESOURCE_FAIL;
			DBGloadresourcefont(("loadResourceFont(): EXIT, profile string\n"));
			return FALSE;
			}

		/* Extract the number of the resource from the font profile.
		 */
		lpFontProfile = (LPSTR) fontProfile;
		sepchar       = *lpFontProfile++;
		thisFont      = GetInt((LPSTR FAR *)&lpFontProfile, sepchar);
		lpFT->offset  = thisFont;

		if (*lpFontProfile != sepchar)
			{
			DBGerr(("loadResourceFont(): fontProfile short or out of sync\n"));
			lpLS->status = FM_RESOURCE_FAIL;
			DBGloadresourcefont(("loadResourceFont(): EXIT, bad profile string\n"));
			return FALSE;
			}

		/* Extract "portrait" or "landscape" from the font profile.
		 */
		while ((*(++lpFontProfile) != sepchar) && (*lpFontProfile))
			{
			if ((*lpFontProfile == 'p') || (*lpFontProfile == 'P'))
				{
				if (orient == DMORIENT_PORTRAIT)
					loadit = TRUE;
				}
			else if ((*lpFontProfile == 'l') || (*lpFontProfile == 'L'))
				{
				if (orient == DMORIENT_LANDSCAPE)
					loadit = TRUE;
				}
			}

		/* Load font if orientation == dontcare.
		 */
		if (orient == 0)
			loadit = TRUE;

		/* Advance lpFontProfile so it points to the escape string
		 * in the profile string, and extract the symbol set from
		 * the escape string.  If this escape string already exists
		 * in the fontSummary struct, then DO NOT load the font.
		 */
		if (loadit)
			{
			if (*lpFontProfile++ != sepchar)
				{
				DBGerr(
					("loadResourceFont(): fontProfile short or out of sync\n"));
				lpLS->status = FM_RESOURCE_FAIL;
				DBGloadresourcefont(("loadResourceFont(): EXIT, bad profile string\n"));
				return FALSE;
				}

			num_passes = *lpFontProfile++;
			DBGLRF(("num_passes = %c\n", num_passes));
			if (*lpFontProfile++ != sepchar)
				{
				DBGerr(
					("loadResourceFont(): fontProfile short or out of sync\n"));
				lpLS->status = FM_RESOURCE_FAIL;
				DBGloadresourcefont(("loadResourceFont(): EXIT, bad profile string\n"));
				return FALSE;
				}

			if (!(*lpFontProfile) || dupEscape(lpFT, lpFontProfile))
				loadit = FALSE;

			if (loadit)
				lpFT->symbolSet = ssFromEscape(lpFontProfile);
			}
		}
	while (!loadit);

	/* Find the font resource.
	 */
	if (!(hResInfo = FindResource(hModule, (LPSTR)(long)thisFont,
		(LPSTR)(long)MYFONT)))
		{
		DBGerr(("loadResourceFont(): Could not *find* resource %d\n",
			thisFont));
		lpLS->status = FM_RESOURCE_FAIL;
		DBGloadresourcefont(("loadResourceFont(): EXIT, no resource\n"));
		return FALSE;
		}

	/* Load (actually, only locate) font resource.
	 */
	if (!(hResData = LoadResource(hModule, hResInfo)))
		{
		DBGerr(("loadResourceFont(): Could not *load* resource\n"));
		lpLS->status = FM_RESOURCE_FAIL;
		DBGloadresourcefont(("loadResourceFont(): EXIT, load resource failed\n"));
		return FALSE;
		}

	/* Lock (and load) font resource.
	 */
	if (!(lpPFM = (LPPFMHEADER)LockResource(hResData)))
		{
		DBGerr(("loadResourceFont(): Could not *lock* resource\n"));
		FreeResource(hResData);
		lpLS->status = FM_RESOURCE_FAIL;
		DBGloadresourcefont(("loadResourceFont(): EXIT, lock resource failed\n"));
		return FALSE;
		}

	/* Load into caller's copy.
	 */
	lmemcpy((LPSTR)lpFontInfo, (LPSTR)&lpPFM->dfType, sizeof(FONTINFO));

	if (!lpPFM->dfFace)
		{
		DBGerr(("loadResourceFont(): font does not have a name\n"));
		lpLS->status = FM_STRINGALLOC_FAIL;
		}
	else
		{
		/* Get font face name.
		 */
		lpFaceName = (LPSTR)lpPFM + lpPFM->dfFace;

		/*  Load name of font and the escape sequence for invoking the font
		 *  into font name table.  Do this here so we can pass the facename
		 *  and fontprofile via lpFT (loadUniqueName will put these entries
		 *  into the font name table).
		 */
		if (!loadUniqueName(lpFaceName, lpFT, fnt_fontname) ||
			!loadUniqueName(lpFontProfile, lpFT, fnt_escape))
			{
			DBGerr(("loadResourceFont(): could *not* load font name or escape sequence\n"));
			lpLS->status = FM_STRINGALLOC_FAIL;
			}
		}

	/* Free up the font resource.
	 */
	GlobalUnlock(hResData);
	FreeResource(hResData);

	/* ROM and cartridge fonts do not use soft fonts.
	 */
	lpFT->indPFMPath = -1;					     
	lpFT->indDLPath  = -1;
	lpFT->indPFMName = -1;
	lpFT->indDLName  = -1;
	lpFT->fontID     = -1;
	lpFT->memUsage   = 0L;

	/* Handle the algorithmic fonts.
	 */
	algFonts(lpFT, lpLS, lpHFS, lpFontInfo, num_passes, TRUE);

	if (lpLS->status)
		{
		DBGloadresourcefont(("loadResourceFont(): EXIT, FALSE\n"));
		return FALSE;
		}
	else
		{
		DBGloadresourcefont(("loadResourceFont(): EXIT, TRUE\n"));
		return TRUE;
		}
	}

/* dupEscape
 *
 * Traverse the existing fonts looking for an escape which matches
 * the passed-in escape string.  Return TRUE if a match is found.
 */
LOCAL BOOL dupEscape(lpFT, lpEscape)
	LPFNT lpFT;
	LPSTR lpEscape;
	{
	LPSTR lpNMTBL;
	BOOL dupFound = FALSE;
	short ind, len;

	DBGdupescape(("dupEscape(): ENTER\n"));

	DBGentry(("dupEscape(%lp,%lp)\n", lpFT, lpEscape));

	len = lpFT->numExistingNames;

	/* Lock down name table.
	 */
	if (!(lpNMTBL = GlobalLock(lpFT->hNMTBL)))
		{
		DBGerr(("dupEscape(): failed to lock name table\n"));
		DBGdupescape(("dupEscape(): EXIT, FALSE, lock name table\n"));
		return FALSE;
		}

	/* Traverse the name table looking for a duplicate escape.  Note
	 * that this is not completely accurate -- if a font had a name
	 * identical to an escape string (probability of happening??) we
	 * would erroneously consider this a valid match.
	 */
	for (ind = 0; ind < len; ++ind)
		{
		if (!lstrcmp(lpEscape, &lpNMTBL[lpFT->indExistingName[ind]]))
			{
			dupFound = TRUE;
			break;
			}
		}

	GlobalUnlock (lpFT->hNMTBL);
	lpNMTBL = 0L;

	DBGdupescape(("dupEscape(): EXIT\n"));

	return (dupFound);
	}

/* loadUniqueName
 *
 * Locate an existing copy of the name or load a new one.
 */
LOCAL BOOL loadUniqueName(lpName, lpFT, whoseName)
	LPSTR       lpName;
	LPFNT       lpFT;
	FNTNameList whoseName;
	{
	LPSTR lpNMTBL, s;
	short ind, len, indName;
	char  savechar;

#ifdef LOCAL_DEBUG
	LPSTR pEsc = lpName;
#endif

	DBGloaduniquename(("loadUniqueName(): ENTER\n"));

#ifdef LOCAL_DEBUG
	DBGentry(("loadUniqueName(%lp,%lp,%d): ",	lpName, lpFT, whoseName ));
	while (*pEsc != '\000')
		{
		if (*pEsc == '\033')
			DBMSG((" ESC "));
		else
			DBMSG(("%c", *pEsc));
		pEsc++;
		}
	DBMSG(("\n"));
#endif

	/* Initialize index.  For file names (PFM and DL), strip off the
	 * path and call loadUniqueName() again to load the path name
	 * separately.
	 */
	switch (whoseName)
		{
		default:
			DBGloaduniquename(("loadUniqueName(): EXIT, FALSE\n"));
			return FALSE;
		case fnt_fontname: lpFT->indName = -1;    break;
		case fnt_escape:   lpFT->indEscape = -1;  break;
		case fnt_pfmpath:  lpFT->indPFMPath = -1; break;
		case fnt_dlpath:   lpFT->indDLPath = -1;  break;
		case fnt_pfmname:
			lpFT->indPFMPath = -1;
			lpFT->indPFMName = -1;
			goto strip_path;
		case fnt_dlname:
			lpFT->indDLPath = -1;
			lpFT->indDLName = -1;
strip_path:
			/* Strip the path off of the file name and store it
			 * separately -- do this because the path is normally
			 * the same, so why repeat it?
			 */
			for (s = lpName + lstrlen(lpName);
				(s > lpName) && (s[-1] != ':') && (s[-1] != '\\'); --s)
				;

			if (s > lpName)
				{
				savechar = *s;
				*s = '\0';
				if (!loadUniqueName(lpName, lpFT,
					(whoseName == fnt_pfmname) ? fnt_pfmpath : fnt_dlpath))
					{
					DBGerr(("loadUniqueName(): could not load path %ls\n",lpName));
					*s = savechar;
					DBGloaduniquename(("loadUniqueName(): EXIT, load path failed\n"));
					return FALSE;
					}
				*s = savechar;
				lpName = s;
				}
		}

	len = lpFT->numExistingNames;

	/* Lock down name table.
	 */
	if (!(lpNMTBL = GlobalLock(lpFT->hNMTBL)))
		{
		DBGerr(("loadUniqueName(): failed to lock name table\n"));
		DBGloaduniquename(("loadUniqueName(): EXIT, lock name table failed\n"));
		return FALSE;
		}

	/* Traverse the table looking for a duplicate name -- if it exists,
	 * then we will not add a new name.
	 */
	for (ind = 0; ind < len; ++ind)
		{
		if (!lstrcmp(lpName, &lpNMTBL[lpFT->indExistingName[ind]]))
			{
			indName = lpFT->indExistingName[ind];
			break;
			}
		}

	if (ind == len)
		{
		/* Name does not yet exist in font name table.
		 */
		if (len < FNTBL_MAXNM)
			{
			/* There is room in the array of indices to names.
			 */
			if ((ind = lstrlen(lpName) + 1) > lpFT->availMem)
				{
				/* Not enough room in table for name, we have
				 * to allocate more space.
				 */
				HANDLE tmp;

				/* Unlock the table for realloc.
				 */
				GlobalUnlock (lpFT->hNMTBL);
				lpNMTBL = 0L;

				/* Limit checks.
				 */
				if ((ind > lpFT->availMem + MEM_BLOCK) ||
					(lpFT->tblSize > FNTBL_MAXLEN))
					{
					DBGerr(("loadUniqueName(): name or table too large!\n"));
					DBGloaduniquename(("loadUniqueName(): EXIT, too large\n"));
					return FALSE;
					}

				if (tmp = GlobalReAlloc(lpFT->hNMTBL,
					GlobalSize(lpFT->hNMTBL) + (DWORD)MEM_BLOCK,
					GMEM_MOVEABLE))
					{
					lpFT->hNMTBL = tmp;
					lpFT->availMem += MEM_BLOCK;
					DBGloadUniqueName(("loadUniqueName() %d allocated, %d free\n",
						MEM_BLOCK, lpFT->availMem));
					}
				else
					{
					DBGerr(("loadUniqueName(): failed to ReAlloc name table\n"));
					DBGloaduniquename(("loadUniqueName(): EXIT, realloc name table\n"));
					return FALSE;
					}

				if (!(lpNMTBL = GlobalLock(lpFT->hNMTBL)))
					{
					DBGerr(("loadUniqueName(): failed to lock name table\n"));
					DBGloaduniquename(("loadUniqueName(): EXIT, lock name table\n"));
					return FALSE;
					}
				}

			/* Add new name.
			 */
			indName = lpFT->indExistingName[len] = lpFT->tblSize;
			lmemcpy((LPSTR) &lpNMTBL[indName], lpName, ind);
			lpFT->tblSize += ind;
			lpFT->availMem -= ind;
			++lpFT->numExistingNames;

			/* Unlock table.
			 */
			GlobalUnlock (lpFT->hNMTBL);
			lpNMTBL = 0L;
			}
		else
			{
			/* Not enough room in the array of indices to names.
			 */
			GlobalUnlock (lpFT->hNMTBL);
			lpNMTBL = 0L;
			DBGerr(("loadUniqueName(): array of name ptrs overflow\n"));
			DBGloaduniquename(("loadUniqueName(): EXIT, ptrs overflow\n"));
			return FALSE;
			}
		}
	else
		{
		/* We didn't add a new name, so just unlock the table.
		 */
		GlobalUnlock (lpFT->hNMTBL);
		lpNMTBL = 0L;
		}

	switch (whoseName)
		{
		case fnt_fontname: lpFT->indName    = indName; break;
		case fnt_escape:   lpFT->indEscape  = indName; break;
		case fnt_pfmpath:  lpFT->indPFMPath = indName; break;
		case fnt_dlpath:   lpFT->indDLPath  = indName; break;
		case fnt_pfmname:  lpFT->indPFMName = indName; break;
		case fnt_dlname:   lpFT->indDLName  = indName; break;
		}

	DBGloaduniquename(("loadUniqueName(): EXIT\n"));

	return TRUE;
	}

/* ssFromEscape
 *
 * Parse the escape string (the string we send to the printer to invoke
 * the font) looking for the symbol set evocation.  If it exists, then
 * translate it and return our internal SYMBOLSET representation -- if
 * it does not exist, return Roman8.
 */
LOCAL SYMBOLSET ssFromEscape(lpEscape)
	LPSTR lpEscape;
	{
	SYMBOLSET ss;
	BOOL      ssLocated = FALSE;
	LPSTR     c = lpEscape;
#ifdef LOCAL_DEBUG
	LPSTR     pEsc = lpEscape;
#endif
	short     num, letter;

	DBGssfromescape(("ssFromEscape(): ENTER\n"));

#ifdef LOCAL_DEBUG
	DBGentry(("ssFromEscape(%lp): ", lpEscape ));
	while (*pEsc != '\000')
		{
		if (*pEsc == '\033')
			DBMSG((" ESC "));
		else
			DBMSG(("%c", *pEsc));
		pEsc++;
		}
	DBMSG(("\n"));
#endif

	do
		{
		/* Advance to start of escape.
		 */
		for (; *c && (*c != '\033'); ++c)
			;

		/* Open paren indicates possible start of
		 * symbol set definition.
		 */
		if (*c && *(++c) && (*c == '('))
			{
            /*  To support Type Director, we had to expand some    A.03.01
             *  fields in the escape string.  Of particular        A.03.01
             *  interest is the symbol set field, we added a       A.03.01
             *  space between the open paren and the symbol set    A.03.01
             *  designator.  Skip over the space here.             A.03.01
             */                                                 /* A.03.01 */
            if (*c && *(++c) && (*c == ' '))                    /* A.03.01 */
                ++c;                                            /* A.03.01 */
			/* Look for number and/or letter.
			 */
			if (*c && (*c >= '0') && (*c <= '9'))               /* A.03.01 */
				{
				/* First thing is a number, second should be
				 * a letter.
				 */
				for (num = 0; *c && (*c >= '0') && (*c <= '9'); ++c)
					num = (num * 10) + (*c - '0');
				if (*c && (*c >= 'A') && (*c <= 'Z'))
					ssLocated = TRUE;
				}
			else
				{
				/* The first thing was not a number (zero may
				 * be implied), look for a letter.
				 */
				num = 0;
				if (*c && (*c >= 'A') && (*c <= 'Z'))
					ssLocated = TRUE;
				}
			letter = *c;
			}

		if (!ssLocated && *c)
			++c;

		}
	while (!ssLocated && *c);

	/* Convert values and translate to character set.
	 * (formula from HP Technical Documentation)
	 */
	if (ssLocated)
		{
		num = (num * 32) + letter - 64;
		switch (num)
		{
		case (8*32)+'U'-64: ss=epsymRoman8;      break; /* Roman-8 */
		case (8*32)+'M'-64: ss=epsymMath8;       break; /* Math-8 */
		case (0*32)+'U'-64: ss=epsymUSASCII;     break; /* USASCII */
		case (0*32)+'L'-64: ss=epsymLineDraw;    break; /* Line Draw */
		case (0*32)+'A'-64: ss=epsymMathSymbols; break; /* Math Symbols */
		case (1*32)+'U'-64: ss=epsymUSLegal;     break; /* US Legal */
		case (0*32)+'E'-64: ss=epsymRomanExt;    break; /* Roman Extension */
		case (0*32)+'D'-64: ss=epsymISO_DenNor;  break; /* ISO Denmark/Norway */
		case (1*32)+'E'-64: ss=epsymISO_UK;      break; /* ISO United Kingdon */
		case (1*32)+'F'-64: ss=epsymISO_France;  break; /* ISO France */
		case (1*32)+'G'-64: ss=epsymISO_German;  break; /* ISO German */
		case (0*32)+'I'-64: ss=epsymISO_Italy;   break; /* ISO Italy */
		case (0*32)+'S'-64: ss=epsymISO_SwedFin; break; /* ISO Sweden/Finland */
		case (2*32)+'S'-64: ss=epsymISO_Spain;   break; /* ISO Spain */
		case (0*32)+'N'-64: ss=epsymECMA94;      break; /* ECMA-94 */
		default:            ss=epsymGENERIC7;    break;
		}
		}
	else
		ss = epsymGENERIC7;

	DBGssfromescape(("ssFromEscape(): EXIT\n"));

	return (ss);
	}

/* AdvanceKeyName
 *
 * Advance to the next soft font key name in the list, making sure that
 * we do not duplicate any name -- GetProfile string will always return
 * us the file names associated with the first occurance of the keyname
 * in the win.ini file (so if we ask for files associated with the same
 * keyname more than once, we will get back the same files and consequently
 * have duplicate entries in the fontSummary struct).
 *
 * This proc makes sure that we never choose the same keyname more than
 * once.
 */
LOCAL void AdvanceKeyName(lpLS)
	LPLFS lpLS;
	{
	BOOL  dupKeyName;
	LPSTR prevKeyName;

	DBGadvancekeyname(("AdvanceKeyName(): ENTER\n"));

	DBGentry(("AdvanceKeyName(%lp)\n", lpLS));

	do
		{
		/* Advance our pointer to the next key name in the list.
		 */
		while (*(lpLS->lpKeyName))
			++lpLS->lpKeyName;

		++lpLS->lpKeyName;

		/* If at end of list, return.
		 */
		if (!(*(lpLS->lpKeyName)))
			{
			DBGadvancekeyname(("AdvanceKeyName(): EXIT, end of list\n"));
			return;
			}

		/* Traverse all key names up to this one looking for any
		 * duplicates.
		 */
		for (dupKeyName = FALSE, prevKeyName = (LPSTR) lpLS->keyNames;
			(prevKeyName < lpLS->lpKeyName); )
			{
			if (!lstrcmp(prevKeyName, lpLS->lpKeyName))
				{
				DBGerr(("loadSoftFont(): duplicate key name %ls, skipping\n",
					prevKeyName));
				dupKeyName = TRUE;
				}

			while (*prevKeyName)
				++prevKeyName;
			++prevKeyName;
			}

		/* Only advance to legitimate soft font labels.
		 */
		if (!dupKeyName && *(lpLS->lpKeyName) )
			{
			dupKeyName = TRUE;
			}

		}
	while (*(lpLS->lpKeyName) && dupKeyName);

	DBGadvancekeyname(("AdvanceKeyName(): EXIT\n"));

	}

/* expandLockFontSum
 *
 * Add dSize bytes to the fontSummary struct.
 */
LOCAL LPFONTSUMMARYHDR expandLockFontSum(lpHFS, lpLS, dSize)
	LPHANDLE lpHFS;
	LPLFS    lpLS;
	DWORD    dSize;
	{
	LPFONTSUMMARYHDR lpFontSummary;
	HANDLE           hFontSummary = *lpHFS;
	DWORD            dAlloc;

	DBGexpandlockfontsum(("expandLockFontSum(): ENTER\n"));

	DBGentry(("expandLockFontSum(%lp,%lp,%ld): freemem=%ld, handle=%d\n",
		lpHFS, lpLS, dSize, lpLS->freemem, (WORD)hFontSummary));

	if (dSize <= lpLS->freemem)
		{
		/* Enough space in the structure right now, we don't
		 * have to do a memalloc.
		 */
		lpLS->freemem -= dSize;
		}
	else
		{
		/* Allocate memory in blocks so we won't call GlobalReAlloc
		 * so much when we're loading lots of fonts.
		 */
		dAlloc = MEM_BLOCK - lpLS->freemem;

		if (dAlloc < dSize)
			dAlloc = dSize;

		lpLS->freemem = 0;

		DBGexpandLockFS(("expandLockFontSum(): allocating %ld bytes\n",
			(DWORD) dAlloc));

		if (!(hFontSummary = GlobalReAlloc(hFontSummary,
			GlobalSize(hFontSummary) + dAlloc,
			GMEM_MOVEABLE | GMEM_LOWER | GMEM_DDESHARE)))
			{
			DBGerr(("expandLockFontSum(): could *not* realloc fontSummary\n"));
			DBGexpandlockfontsum(("expandLockFontSum(): EXIT, realloc failed\n"));
			return (0L);
			}

		lpLS->freemem = dAlloc - dSize;
		}

	/* Assign new handle.
	 */
	*lpHFS = hFontSummary;

	/* Lock down the fontSummary struct.
	 */
	if (!(lpFontSummary = (LPFONTSUMMARYHDR)GlobalLock(hFontSummary)))
		{
		DBGerr(("expandLockFontSum(): could *not* lock fontSummary\n"));
		DBGexpandlockfontsum(("expandLockFontSum(): EXIT, lock failed\n"));
		return (0L);
		}

	DBGexpandlockfontsum(("expandLockFontSum(): EXIT\n"));

	return (lpFontSummary);
	}

/*  changeSize
 *
 *  Change the size of the pitch or point size (based on start position)
 *  in the escape string.
 */
LOCAL void changeSize(start, method)
	LPSTR start;
	short method;
	{
	char  tmpstring[7];
	int   n,intgr,decml;
	short length,intlength,declength;
	LPSTR tmppointer = start;

	DBGchangesize(("changeSize(): ENTER\n"));

	n = 0;
	declength = 0;

	while((tmpstring[n] = *tmppointer++) != '.')
		n++;
	intlength = n ;

	while ((tmpstring[n] = *tmppointer++) &&
		tmpstring[n] >= '0' && tmpstring[n] <= '9')
		{
		n++;
		declength++;
		}

	tmpstring[n] = 0;
	n = atoi((LPSTR)tmpstring);

	if (method == HALF_SIZE)
		n = (n+1) / 2;
	else if (method == DOUBLE_SIZE)
		n *= 2;

	intgr = n / 100; 
	decml = n % 100;

	tmppointer = start;
	length = itoa(intgr, (LPSTR)tmpstring);
	switch (length)
		{
		case 1:
			tmpstring[2] = tmpstring[0];
			tmpstring[1] = '0';
			tmpstring[0] = '0';
			break;
		case 2:
			tmpstring[2] = tmpstring[1];
			tmpstring[1] = tmpstring[0];
			tmpstring[0] = '0';
			break;
		}
	tmpstring[3] = '\0';  /* null terminate */

	for (n=0;n<intlength;n++)
		*tmppointer++ = tmpstring[n];
	*tmppointer++ ;

	if (decml != 0)
		{
		length = itoa(decml, (LPSTR)tmpstring);
		if (length < declength)
			{
			tmpstring[2] = 0;
			tmpstring[1] = tmpstring[0];
			tmpstring[0] = '0';
			}
		for (n=0;n<declength;n++)
			*tmppointer++ = tmpstring[n];
		}
	else 
		{
		*tmppointer++ = '0';
		*tmppointer++ = '0';
		}
	DBGchangesize(("changeSize(): EXIT\n"));
	}

/*  callLoadUniqueName
 *
 *  Build up the <facename> <pitch> string and call loadUniqueName.
 *  e.g. Courier 10 Pitch
 */
LOCAL void callLoadUniqueName(lpfontProfile, lpfacename, lpFT, lpLS, sizing)
	LPSTR lpfontProfile;
	LPSTR lpfacename;
	LPFNT lpFT;
	LPLFS lpLS;
	short sizing;
	{
	char  pitch[10];
	int   index = 0;

	DBGcallloaduniquename(("callLoadUniqueName(): ENTER\n"));

	/* Alter the pitch
	 */
	if (sizing != NORMAL_SIZE)
		changeSize(lpfontProfile+10, sizing);
	pitch[index++] = ' ';
	if (*(lpfontProfile+10) != '0')
		pitch[index++] = *(lpfontProfile+10);
	if (*(lpfontProfile+11) != '0')
		pitch[index++] = *(lpfontProfile+11);
	pitch[index++] = *(lpfontProfile+12);
	if (*(lpfontProfile+14) != '0' || *(lpfontProfile+15) != '0')
		{
		pitch[index++] = *(lpfontProfile+13);
		pitch[index++] = *(lpfontProfile+14);
		}
	if (*(lpfontProfile+15) != '0')
		pitch[index++] = *(lpfontProfile+15);

	/* null terminate
	 */
	pitch[index] = 0;
	lstrcat(lpfacename, (LPSTR)pitch);
	lstrcat(lpfacename, (LPSTR)" Pitch");
	if (!loadUniqueName(lpfacename, lpFT, fnt_fontname))
		{
		DBGerr(("callLoadUniqueName(): could *not* load font name\n"));
		lpLS->status = FM_STRINGALLOC_FAIL;
		}

	DBGcallloaduniquename(("callLoadUniqueName(): EXIT\n"));

	} /* callLoadUniqueName */

/*  callInsertFontItem
 *
 *  Modify the escape string and call insertFontItem.
 */
LOCAL void callInsertFontItem(lpfontProfile, lpFT, lpLS, lpHFS,
		lpFontInfo, num_passes, method, sizing)
	LPSTR      lpfontProfile;
	LPFNT      lpFT;
	LPLFS      lpLS;
	LPHANDLE   lpHFS;
	LPFONTINFO lpFontInfo;
	char       num_passes;
	short      method;
	short      sizing;
	{

	DBGcallinsertfontitem(("callInsertFontItem(): ENTER\n"));

	/* Alter the point size.
	 */
	if (sizing != NORMAL_SIZE)
		changeSize(lpfontProfile+17, sizing);
	if (!loadUniqueName(lpfontProfile, lpFT, fnt_escape))
		{				
		DBGerr(("callInsertFontItem(): could *not* load escape sequence\n"));
		lpLS->status = FM_STRINGALLOC_FAIL;
		}
	insertFontItem(lpHFS, lpFontInfo, lpLS, lpFT, method, num_passes);

	DBGcallinsertfontitem(("callInsertFontItem(): EXIT\n"));

	}

/*  algFonts
 *
 *  Handle the algorithmic fonts.
 */
LOCAL void algFonts(lpFT, lpLS, lpHFS, lpFontInfo, num_passes,	resource_font)
	LPFNT       lpFT;
	LPLFS       lpLS;
	LPHANDLE    lpHFS;
	LPFONTINFO  lpFontInfo;
	char        num_passes;
	BOOL        resource_font;
	{
	char        facename[80];
	char        fontProfile[256];
	char        savefacename[80];
	char        savefontProfile[256];
	LPSTR       lpNMTBL;
	LPSTR       lpfontProfile = (LPSTR)fontProfile;

	DBGalgfonts(("algFonts(): ENTER\n"));

	DBGentry(("\nalgFonts(%lp,%lp,%lp,%lp\n,%c\n,%s)\n",
		lpFT, lpLS, lpHFS, lpFontInfo, num_passes,
		resource_font ? "TRUE" : "FALSE"));

	/* Lock down font name table.
	 */
	if (!(lpNMTBL = GlobalLock(lpFT->hNMTBL)))
		{
		DBGerr(("insertFontItem(): failed to lock name table\n"));
		lpLS->status = FM_MEMLOCK_FAIL;
		DBGalgfonts(("algFonts(): EXIT, lock name table\n"));
		return;
		}

	lstrcpy((LPSTR)savefacename, &lpNMTBL[lpFT->indName]);
	lstrcpy((LPSTR)savefontProfile, &lpNMTBL[lpFT->indEscape]);

	DBGalgFonts(("algFonts(): facename = %ls\n", (LPSTR)savefacename));
	DBGalgFonts(("algFonts(): escape   = %ls\n", (LPSTR)savefontProfile));
	
	/* Unlock font name table.
	 */
	GlobalUnlock (lpFT->hNMTBL);
	lpNMTBL = 0L;

	lstrcpy((LPSTR)facename, savefacename);
	lstrcpy((LPSTR)fontProfile, savefontProfile);

	/* Load name of font and the escape sequence for invoking the font
	 * into font name table.
	 */

	DBGalgFonts(("algFonts(): lpFT->offset is %d\n",lpFT->offset));
	DBGalgFonts(("algFonts(): lpFontInfo->dfPixWidth is %d\n",
		lpFontInfo->dfPixWidth));

	if (lpFontInfo->dfPixWidth)
		{
		/* The following are the Fixed Pitch Fonts.
		 *
		 * Skip the first resource font since it has no algorithmic
		 * fonts except bold.
		 */
		if ((!resource_font) || (resource_font && (lpFT->offset != 1)))
			{
			if (galgFlag & HALF_PITCH)
				{
				/* Half pitch algorithmic fonts.
				 */
				callLoadUniqueName((LPSTR)fontProfile, (LPSTR)facename,
					lpFT, lpLS, HALF_SIZE);

				/* Is this font already bolded?
				 */
				if ((fontProfile[28] != '-') && (fontProfile[29] > '0'))
					{
					callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
					                   lpHFS, lpFontInfo, num_passes,
					                   HEIGHT_DHWIDTH+BOLDING,
					                   NORMAL_SIZE);
					if (galgFlag & HALF_HEIGHT)
						{
						callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
						                   lpHFS, lpFontInfo, num_passes,
						                   HHEIGHT_DHWIDTH+BOLDING,
						                   HALF_SIZE);
						}
					}
				else
					{
					callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
					                   lpHFS, lpFontInfo, num_passes,
					                   HEIGHT_DHWIDTH,
					                   NORMAL_SIZE);
					if (galgFlag & HALF_HEIGHT)
						{
						callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
						                   lpHFS, lpFontInfo, num_passes,
						                   HHEIGHT_DHWIDTH,
						                   HALF_SIZE);
						/*  return to normal size
						 */
						changeSize(lpfontProfile+17, DOUBLE_SIZE);
						}

					if (galgFlag & ALG_BOLD)
						{
						/*  Force algorithmic bold
						 */
						fontProfile[28] = ' ';
						fontProfile[29] = '1';
						callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
						                   lpHFS, lpFontInfo, num_passes,
						                   HEIGHT_DHWIDTH+BOLDING,
						                   NORMAL_SIZE);
						if (galgFlag & HALF_HEIGHT)
							{
							callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
							                   lpHFS, lpFontInfo, num_passes,
							                   HHEIGHT_DHWIDTH+BOLDING,
							                   HALF_SIZE);
							}
						}
					}

				/* Reset facename and profile string for next set of
				 * fonts.
				 */		     
				lstrcpy((LPSTR)fontProfile, savefontProfile);
				lstrcpy((LPSTR)facename, savefacename);
			}
			if (galgFlag & DOUBLE_PITCH)
				{
				/* Double pitch algorithmic fonts.
				 */
				callLoadUniqueName((LPSTR)fontProfile, (LPSTR)facename,
					lpFT, lpLS, DOUBLE_SIZE);

				/* Is this font already bolded?
				 */
				if ((fontProfile[28] != '-') && (fontProfile[29] > '0'))
					{
					callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
					                   lpHFS, lpFontInfo, num_passes,
					                   HEIGHT_HWIDTH+BOLDING,
					                   NORMAL_SIZE);
					if (galgFlag & HALF_HEIGHT)
						{
						callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
						                   lpHFS, lpFontInfo, num_passes,
						                   HHEIGHT_HWIDTH+BOLDING,
						                   HALF_SIZE);
						}
					}
				else
					{
					callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
					                   lpHFS, lpFontInfo, num_passes,
					                   HEIGHT_HWIDTH,
					                   NORMAL_SIZE);
					if (galgFlag & HALF_HEIGHT)
						{
						callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
						                   lpHFS, lpFontInfo, num_passes,
						                   HHEIGHT_HWIDTH,
						                   HALF_SIZE);
						/*  return to normal size
						 */
						changeSize(lpfontProfile+17, DOUBLE_SIZE);
						}

					if (galgFlag & ALG_BOLD)
						{
						/* Force algorithmic bolding
						 */
						fontProfile[28] = ' ';
						fontProfile[29] = '1';
						callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
						                   lpHFS, lpFontInfo, num_passes,
						                   HEIGHT_HWIDTH+BOLDING,
						                   NORMAL_SIZE);
						if (galgFlag & HALF_HEIGHT)
							{
							callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
							                   lpHFS, lpFontInfo, num_passes,
							                   HHEIGHT_HWIDTH+BOLDING,
							                   HALF_SIZE);
							}
						}
					}
				}

			/* Reset facename and profile string for next set of
			 * fonts.
			 */		     
			lstrcpy((LPSTR)fontProfile, savefontProfile);
			lstrcpy((LPSTR)facename, savefacename);
			}

		/* Normal pitch algorithmic fonts.
		 */
		callLoadUniqueName((LPSTR)fontProfile, (LPSTR)facename,
			lpFT, lpLS, NORMAL_SIZE);

		/* Is this font already bolded?
		 */
		if ((fontProfile[28] != '-') && (fontProfile[29] > '0'))
			{
			callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
			                   lpHFS, lpFontInfo, num_passes,
			                   HEIGHT_WIDTH+BOLDING,
			                   NORMAL_SIZE);
			if (galgFlag & HALF_HEIGHT)
				{
				callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
				                   lpHFS, lpFontInfo, num_passes,
				                   HHEIGHT_WIDTH+BOLDING,
				                   HALF_SIZE);
				}
			}
		else
			{
			callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
			                   lpHFS, lpFontInfo, num_passes,
			                   HEIGHT_WIDTH,
			                   NORMAL_SIZE);
			if (galgFlag & HALF_HEIGHT)
				{
				callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
				                   lpHFS, lpFontInfo, num_passes,
				                   HHEIGHT_WIDTH,
				                   HALF_SIZE);
				/*  return to normal size
				 */
				changeSize(lpfontProfile+17, DOUBLE_SIZE);
				}

			if (galgFlag & ALG_BOLD)
				{
				/*  Force algorithmic bold
				 */
				fontProfile[28] = ' ';
				fontProfile[29] = '1';
				callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
				                   lpHFS, lpFontInfo, num_passes,
				                   HEIGHT_WIDTH+BOLDING,
				                   NORMAL_SIZE);
				if (galgFlag & HALF_HEIGHT)
					{
					callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
					                   lpHFS, lpFontInfo, num_passes,
					                   HHEIGHT_WIDTH+BOLDING,
					                   HALF_SIZE);
					}
				}
			}
		}
	else
		{
		/* The following are the PS fonts
		 */
		if (!loadUniqueName(facename, lpFT, fnt_fontname))
			{
			DBGerr(("algFonts(): could *not* load font name\n"));
			lpLS->status = FM_STRINGALLOC_FAIL;
			}

		/* Is this font already bolded?
		 */
		if ((fontProfile[28] != '-') && (fontProfile[29] > '0'))
			{
			callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
			                   lpHFS, lpFontInfo, num_passes,
			                   HEIGHT_WIDTH+BOLDING,
			                   NORMAL_SIZE);
			if (galgFlag & HALF_HEIGHT)
				{
				callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
				                   lpHFS, lpFontInfo, num_passes,
				                   HHEIGHT_HWIDTH+BOLDING,
				                   HALF_SIZE);
				}
			}
		else
			{
			callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
			                   lpHFS, lpFontInfo, num_passes,
			                   HEIGHT_WIDTH,
			                   NORMAL_SIZE);
			if (galgFlag & HALF_HEIGHT)
				{
				callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
				                   lpHFS, lpFontInfo, num_passes,
				                   HHEIGHT_HWIDTH,
				                   HALF_SIZE);
				/*  return to normal size
				 */
				changeSize(lpfontProfile+17, DOUBLE_SIZE);
				}

			if (galgFlag & ALG_BOLD)
				{
				/* Force algorithmic bolding
				 */
				fontProfile[28] = ' ';
				fontProfile[29] = '1';
				callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
				                   lpHFS, lpFontInfo, num_passes,
				                   HEIGHT_WIDTH+BOLDING,
				                   NORMAL_SIZE);
				if (galgFlag & HALF_HEIGHT)
					{
					callInsertFontItem((LPSTR)fontProfile, lpFT, lpLS,
					                   lpHFS, lpFontInfo, num_passes,
					                   HHEIGHT_HWIDTH+BOLDING,
					                   HALF_SIZE);
					}
				}
			}
		}

	DBGalgfonts(("algFonts(): EXIT\n"));

	} /* algFonts */

/*  getNumPasses
 *
 *  Read the passed in download file and extract the escape string and
 *  the number of passes.  Load the escape string into the FONTNAMETABLE
 *  structure and return the number of passes.
 */
LOCAL char getNumPasses(hFile, lpFT, lpLS, fontLoaded)
	int   hFile;
	LPFNT lpFT;
	LPLFS lpLS;
	BOOL  fontLoaded;
	{
	int   num;
	int   rem;
	int	length;
	char  esc, tmpc, ch;
	char  num_passes = '1';
	long  lnum;
	char  buf[MAX_HEADER];
	char  tmpbuf[7];
	LPSTR lptmpbuf;
	LPFD  lpBuf;
	int   i;

	DBGgetnumpasses(("getNumPasses(): ENTER\n"));

	lptmpbuf = tmpbuf;

	while (_lread(hFile, (LPSTR)&esc, 1) > 0)
		{
		if ((esc == '\033') &&
			(_lread(hFile,(LPSTR)&ch,1) > 0) &&
			(ch == ')') &&
			(_lread(hFile,(LPSTR)&tmpc,1) > 0) &&
			(tmpc == 's') &&
			(tmpc = readnum(hFile, &num)) &&
			(tmpc == 'W'))
			{

			DBGgetnumpasses(("getNumPasses(): found a font header\n"));
			DBGgetnumpasses(("getNumPasses(): header size = %d\n", num));

			/*  Escape for defining a font header.
			 */
			_lread(hFile, (LPSTR)buf, (num > MAX_HEADER ? MAX_HEADER : num));
			lpBuf = (LPFD)buf;

#ifdef DBGdumpescape
			DBGprintEscape(gprofileString);
#endif

			/*  Setup the algorithmic flags for use in algFonts
			 */
			galgFlag = 0;
			if (!lpBuf->no_half_pitch)
				galgFlag |= HALF_PITCH;
			if (!lpBuf->no_double_pitch)
				galgFlag |= DOUBLE_PITCH;
			if (!lpBuf->no_half_height)
				galgFlag |= HALF_HEIGHT;
			if (!lpBuf->no_bold)
				galgFlag |= ALG_BOLD;

#ifdef LOCAL_DEBUG
	DBGgetnumpasses(("getNumPasses(fontbld.c): galgFlag = %d", galgFlag));
	if (galgFlag & HALF_PITCH)
		DBGgetnumpasses((", HALF_PITCH"));
	if (galgFlag & DOUBLE_PITCH)
		DBGgetnumpasses((", DOUBLE_PITCH"));
	if (galgFlag & HALF_HEIGHT)
		DBGgetnumpasses((", HALF_HEIGHT"));
	if (galgFlag & ALG_BOLD)
		DBGgetnumpasses((", ALG_BOLD"));
	DBGgetnumpasses(("\n"));
#endif		

			/*  Fill in gprofileString using header information.  First, get
			 *  the character set number.
			 */
			DBGgetnumpasses(("getNumPasses(): getting character set\n"));

			switch (swab(lpBuf->symbol_set))
				{
				case (0*32)+'N'-64:  /* ECMA-94 */
				case 529:            /* DeskJet8 */
					gprofileString[2] = ' ';
					gprofileString[3] = '0';
					gprofileString[4] = 'N';
					break;
				default:
					/*  compute escape sequence value field.  See PCL
					 *  Implementor's Guide for formula.
					 */
					num = swab(lpBuf->symbol_set) / 32;
					length = itoa(num, lptmpbuf);
					switch (length)
						{
						case 1:
							gprofileString[2] = ' ';
							gprofileString[3] = tmpbuf[0];
							break;
						case 2:
							gprofileString[2] = tmpbuf[0];
							gprofileString[3] = tmpbuf[1];
							break;
						default:
							/*  This should never happen, the escape sequence value
							 *  field should never be greater than 2 digits.
							 *  Default to ECMA-94
							 */
							gprofileString[2] = ' ';
							gprofileString[3] = '0';
							break;
						}
					/*  Compute the escape sequence termination character
					 */
					rem = swab(lpBuf->symbol_set) % 32;
					if (length > 2)
						gprofileString[4] = 'N';
					else
						gprofileString[4] = (char)(64 + rem);
					break;
				}

#ifdef DBGdumpescape
			DBGprintEscape(gprofileString);
#endif

			/*  Determine spacing and print pitch.  Multiply value passed
			 *  to fmtFraction by 1000 to avoid having to work with reals.
			 */
			DBGgetnumpasses(("getNumPasses(): getting spacing & pitch\n"));

			if (lpBuf->proportional)
				{
				gprofileString[8]  = '1';
				gprofileString[10] = '0';
				gprofileString[11] = '0';
				gprofileString[12] = '0';
				gprofileString[13] = '.';
				gprofileString[14] = '0';
				gprofileString[15] = '0';
				}
			else
				{
				gprofileString[8] = '0';
				lnum = labdivc(1200L, 1000L, (long)(swab(lpBuf->pitch)));
				fmtFraction(lnum, lptmpbuf);
				for (i = 0; i < (sizeof(tmpbuf)-1); ++i)
					gprofileString[i+10] = tmpbuf[i];
				}

#ifdef DBGdumpescape
			DBGprintEscape(gprofileString);
#endif

			/*  Determine point size.  Multiply value passed
			 *  to fmtFraction by 1000 to avoid having to work with reals.
			 * 
			 *  height (qtr dots) * 72 points * 1 inch * 1000
          *                      ---------   ------          = points * 1000
			 *                       1 inch   1200 qtr dots
			 */
			DBGgetnumpasses(("getNumPasses(): getting point size\n"));

			lnum = lmul((long)(swab(lpBuf->height)), 72L);
			lnum = labdivc(lnum, 1000L, 1200L);
			fmtFraction(lnum, lptmpbuf);

			DBGgetnumpasses(("getNumPasses(): point size = %ls\n", (LPSTR)tmpbuf));

			for (i = 0; i < (sizeof(tmpbuf)-1); ++i)
				gprofileString[i+17] = tmpbuf[i];

#ifdef DBGdumpescape
			DBGprintEscape(gprofileString);
#endif

			/*  Determine style and weight.
			 */
			DBGgetnumpasses(("getNumPasses(): getting style & weight\n"));

			gprofileString[24] = ' ';
			gprofileString[25] = ' ';
			gprofileString[26] = ' ';
			length = itoa(lpBuf->style, lptmpbuf);
			switch (length)
				{
				case 3:  gprofileString[24] = tmpbuf[length-3];
				case 2:  gprofileString[25] = tmpbuf[length-2];
				case 1:  gprofileString[26] = tmpbuf[length-1];
				}

			gprofileString[28] = ' ';
			gprofileString[29] = ' ';
			length = itoa(lpBuf->stroke_weight, lptmpbuf);
			switch (length)
				{
				case 2:  gprofileString[28] = tmpbuf[length-2];
				case 1:  gprofileString[29] = tmpbuf[length-1];
				}

#ifdef DBGdumpescape
			DBGprintEscape(gprofileString);
#endif

			/*  Determine typeface.
			 */
			DBGgetnumpasses(("getNumPasses(): getting typeface\n"));

			fmtInteger((int)lpBuf->typeface, lptmpbuf);
			gprofileString[31] = tmpbuf[0];
			gprofileString[32] = tmpbuf[1];
			gprofileString[33] = tmpbuf[2];
			gprofileString[34] = tmpbuf[3];
			gprofileString[35] = tmpbuf[4];

#ifdef DBGdumpescape
			DBGprintEscape(gprofileString);
#endif

			/*  Load the escape string into the font name table.
			 */
			DBGgetnumpasses(("getNumPasses(): loading escape into font name table\n"));

			if (!loadUniqueName((LPSTR)gprofileString, lpFT, fnt_escape))
				{
				DBGerr(("getNumPasses(): failed to load softfont escape\n"));
				lpLS->status = FM_STRINGALLOC_FAIL;
				fontLoaded = FALSE;
				break;
				}
				
			/*  Determine number of passes required to print this font.
			 */
			DBGgetnumpasses(("getNumPasses(): getting number of passes\n"));

			if (swab(lpBuf->pass_4_baseline))
				num_passes = '4';
			else if (swab(lpBuf->pass_3_baseline))
				num_passes = '3';
			else if (swab(lpBuf->pass_2_baseline))
				num_passes = '2';
			else if (swab(lpBuf->baseline))
				num_passes = '1';
			else
				{
				DBGerr(("getNumPasses(): assuming num_passes = 1\n"));
				num_passes = '1';
				}
				
			/*  Jump out of while loop.
			 */
			break;

			} /* if */

		} /* while */

	DBGgetnumpasses(("getNumPasses(): EXIT\n"));

	return(num_passes);

	} /* getNumPasses */

/*  fmtInteger
 *
 *  Convert an integer into a five character ASCII string.
 */
LOCAL void fmtInteger(num, tmpstr)
	int  num;
	LPSTR tmpstr;
	{
	short length;
	char  str[7];
	char  tmpstring[6];

	DBGfmtinteger(("fmtInteger(): ENTER\n"));

	length = itoa(num, (LPSTR)str);

	tmpstring[0] = '0';
	tmpstring[1] = '0';
	tmpstring[2] = '0';
	tmpstring[3] = '0';
	tmpstring[4] = '0';
	tmpstring[5] = '\0';

	switch (length)
		{
		case 5:   tmpstring[0] = str[length-5];
		case 4:   tmpstring[1] = str[length-4];
		case 3:   tmpstring[2] = str[length-3];
		case 2:   tmpstring[3] = str[length-2];
      case 1:   tmpstring[4] = str[length-1]; break;
		default:
			{
			/*  Return courier as default
			 */
			tmpstring[4] = '3';
			break;
			}
		}

	tmpstr = lstrcpy(tmpstr, (LPSTR)tmpstring);

	DBGfmtinteger(("fmtInteger(): EXIT\n"));

	} /* fmtInteger */

/*  fmtFraction
 *
 *  value passed in has been multiplied by 1000.  Transform value into
 *  nnn.nn format.
 */
LOCAL void fmtFraction(lnum, tmpstring)
	long  lnum;
	LPSTR tmpstring;
	{
	char  buf[20];
	char  str[7];

	DBGfmtfraction(("fmtFraction(): ENTER\n"));

	/*  Round number to two decimal places.
	 */
	lnum += 5;
	lnum = ldiv(lnum, 10L);
	
	DBGfmtfraction(("fmtFraction(): lnum = %d\n", lnum));

	if (lnum >= 100000L)
		DBGerr(("fmtFraction(): lnum >= 100000, truncation will occur\n"));

	/*  Convert the integer number to an ASCII string.
	 */
	lnum = convert(lnum, (LPSTR)buf);
	
	DBGfmtfraction(("fmtFraction(): lnum = %d\n", lnum));
	DBGfmtfraction(("fmtFraction(): buf = %ls\n", (LPSTR)buf));

	str[0] = '0';
	str[1] = '0';
	str[2] = '0';
	str[3] = '.';
	str[4] = '0';
	str[5] = '0';
	str[6] = '\0';

	switch ((int)lnum)
		{
		case 5:
		default:  str[0] = buf[lnum-5];
		case 4:   str[1] = buf[lnum-4];
		case 3:   str[2] = buf[lnum-3];
		case 2:   str[4] = buf[lnum-2];
      case 1:   str[5] = buf[lnum-1];
		case 0:   tmpstring = lstrcpy(tmpstring, (LPSTR)str);
		}

	DBGfmtfraction(("fmtFraction(): EXIT\n"));

	} /* fmtFraction */

/*  readnum.  This code was borrowed from the font installer.
 */
LOCAL BYTE readnum(hFile, lpNum)
    int hFile;
    int FAR *lpNum;
    {
    BYTE ch;

    *lpNum = 0;

    while (_lread(hFile,(LPSTR)&ch,1) > 0 && ch >= '0' && ch <= '9')
	{
	*lpNum *= 10;
	*lpNum += (int)ch - (int)'0';
	}

    if (*lpNum == 0)
	ch = '\0';

    return (ch);
    }

#ifdef DIALOG_MESSAGES
/*  DlgLotsOfFonts
 *
 *  Stub dialog proc for displaying messages when we're loading lots
 *  of soft fonts.
 */
int FAR PASCAL DlgLotsOfFonts(hWnd, wMsg, wParam, lParam)
    HWND hWnd;
    unsigned wMsg;
    WORD wParam;
    LONG lParam;
    {
    DBGentry(("DlgLotsOfFonts(%d,%d,%d,%ld)\n",
	(HWND)hWnd, (unsigned)wMsg, (WORD)wParam, lParam));

    return FALSE;
    }


/*  UpdateLotsOfFontsDlg
 *
 *  Update the dialog on the screen informing the user how many soft fonts
 *  have been loaded.
 */
LOCAL void UpdateLotsOfFontsDlg(hWnd, lpFT, lpFont, count, totCount,
	lpPoint, lpBold, lpItalic)
    HWND hWnd;
    LPFNT lpFT;
    LPFONTINFO lpFont;
    WORD count;
    WORD totCount;
    LPSTR lpPoint;
    LPSTR lpBold;
    LPSTR lpItalic;
    {
    LPSTR lpName;
    WORD percent;
    char str[80];

    DBGentry(("UpdateLotsOfFontsDlg(%d,%lp,%lp,%d,%ls,%ls,%ls)\n",
	(HWND)hWnd, lpFT, lpFont, count, lpPoint, lpBold, lpItalic));
    DBGentry(("                    %ls, %ls, %ls\n",
	lpPoint, lpBold, lpItalic));

    if ((percent = count * 100 / totCount) > 100)
	percent = 100;

    SetDlgItemInt(hWnd, LOTSFONT_PCNT, percent, FALSE);

    /*  Locate name from font name table.
     */
    if (!(lpName = GlobalLock(lpFT->hNMTBL)))
	{
	DBGerr(("UpdateLotsOfFontsDlg(): failed to lock name table\n"));
	return;
	}
    lpName = &lpName[lpFT->indName];

    if (lstrlen(lpName) < sizeof(str) - 1)
	{
	lstrcpy(str, lpName);
	lstrcat(str, (LPSTR)" ");
	}

    GlobalUnlock(lpFT->hNMTBL);
    lpName = 0L;

    if ((lstrlen(str) < sizeof(str) - 10) &&
	itoa((((lpFont->dfPixHeight - lpFont->dfInternalLeading)*72 +150)/VDPI),
	    &str[lstrlen(str)]) &&
	(lstrlen(str) < sizeof(str) - lstrlen(lpPoint)) &&
	lstrcat(str, lpPoint))
	{
	if ((lpFont->dfWeight > FW_NORMAL) &&
	    (lstrlen(str) < sizeof(str) - lstrlen(lpBold)))
	    {
	    lstrcat(str, lpBold);
	    }

	if ((lpFont->dfItalic) &&
	    (lstrlen(str) < sizeof(str) - lstrlen(lpItalic)))
	    {
	    lstrcat(str, lpItalic);
	    }

	SetDlgItemText(hWnd, LOTSFONT_FONT, str);
	}
    }
#endif

/***************************************************************************/
/**************************   Debug Procedures   ***************************/

#ifdef DEBUG
/* DBGnameofPitch
 *
 * Return name of pitch.
 */
LOCAL char *DBGnameofPitch(pitch)
unsigned pitch;
{
   switch (pitch)
   {
   case 0:  
      return "default/fixed";
   case 1:  
      return "variable";
   default: 
      return "unknown";
   }
}


/* DBGnameofFamily
 *
 * Return name of family.
 */
LOCAL char *DBGnameofFamily(family)
unsigned family;
{
   switch (family)
   {
   case FF_DONTCARE:   
      return "dont care";
   case FF_ROMAN:      
      return "roman";
   case FF_SWISS:      
      return "swiss";
   case FF_MODERN:     
      return "modern";
   case FF_SCRIPT:     
      return "script";
   case FF_DECORATIVE: 
      return "decorative";
   default:            
      return "unknown";
   }
}


/* DBGnameofSymbolSet
 *
 * Return name of symbol set.
 */
LOCAL char *DBGnameofSymbolSet(ss)
SYMBOLSET ss;
{
   switch (ss)
   {
   case epsymUserDefined:  
      return "UserDefined";
   case epsymRoman8:    
      return "Roman8";
   case epsymKana8:     
      return "Kana8";
   case epsymMath8:     
      return "Math8";
   case epsymUSASCII:      
      return "USASCII";
   case epsymLineDraw:     
      return "LineDraw";
   case epsymMathSymbols:  
      return "MathSymbols";
   case epsymUSLegal:      
      return "USLegal";
   case epsymRomanExt:     
      return "RomanExt";
   case epsymISO_DenNor:   
      return "ISO_DenNor";
   case epsymISO_UK:    
      return "ISO_UK";
   case epsymISO_France:   
      return "ISO_France";
   case epsymISO_German:   
      return "ISO_German";
   case epsymISO_Italy: 
      return "ISO_Italy";
   case epsymISO_SwedFin:  
      return "ISO_SwedFin";
   case epsymISO_Spain: 
      return "ISO_Spain";
   case epsymGENERIC7:     
      return "GENERIC7";
   case epsymGENERIC8:     
      return "GENERIC8";
   case epsymECMA94:    
      return "ECMA94";
   default:             
      return "unknown";
   }
}


/* DBGnameofWeight
 *
 * Return name of weight.
 */
LOCAL char *DBGnameofWeight(weight)
short weight;
{
   switch (weight)
   {
   case FW_DONTCARE:   
      return "dont care";
   case FW_THIN:       
      return "thin";
   case FW_EXTRALIGHT: 
      return "extralight";
   case FW_LIGHT:      
      return "light";
   case FW_NORMAL:     
      return "normal";
   case FW_MEDIUM:     
      return "medium";
   case FW_SEMIBOLD:   
      return "semibold";
   case FW_BOLD:       
      return "bold";
   case FW_EXTRABOLD:  
      return "extrabold";
   case FW_HEAVY:      
      return "heavy";
   default:            
      return "unknown";
   }
}


/* DBGdumpFSItem
 *
 * Dump the contents of the font summary item.
 */
LOCAL void DBGdumpFSItem(lpFontSummary, ind)
LPFONTSUMMARYHDR lpFontSummary;
short ind;
{
   LPFONTSUMMARY lpSummary = &lpFontSummary->f[ind];
   LPSTR fontNameTable = (LPSTR) &lpFontSummary->f[lpFontSummary->len];

#ifdef DBGshortdumpfs
	DBMSG(("  font index  = %d\n", ind));
	DBMSG(("  indName     = [%d] %ls\n", lpSummary->indName, &fontNameTable[lpSummary->indName]));
	DBMSG(("  indEscape   = [%d] %ls\n", lpSummary->indEscape, &fontNameTable[lpSummary->indEscape]));
	DBMSG(("  indPFMPath  = [%d] %ls\n", lpSummary->indPFMPath, &fontNameTable[lpSummary->indPFMPath]));
	DBMSG(("  indDLPath   = [%d] %ls\n", lpSummary->indDLPath, &fontNameTable[lpSummary->indDLPath]));
	DBMSG(("  indPFMName  = [%d] %ls\n", lpSummary->indPFMName, &fontNameTable[lpSummary->indPFMName]));
	DBMSG(("  indDLName   = [%d] %ls\n", lpSummary->indDLName, &fontNameTable[lpSummary->indDLName]));
	DBMSG(("  indPrevSoft = [%d] %ls\n", lpSummary->indPrevSoft, &fontNameTable[lpSummary->indPrevSoft]));
	DBMSG(("  indNextSoft = [%d] %ls\n", lpSummary->indNextSoft, &fontNameTable[lpSummary->indNextSoft]));

#ifdef DBGmediumdumpfs
   DBMSG(("  dfPitchAndFamily = %d: %s, %s\n",
       lpSummary->dfPitchAndFamily,
       DBGnameofPitch(lpSummary->dfPitchAndFamily & 0x0f),
       DBGnameofFamily(lpSummary->dfPitchAndFamily & 0xf0)));
   DBMSG(("  dfPixHeight      = %d\n", lpSummary->dfPixHeight));
   DBMSG(("  dfAvgWidth       = %d\n", lpSummary->dfAvgWidth));
   DBMSG(("  dfWeight         = %d: %s\n", lpSummary->dfWeight,
       DBGnameofWeight(lpSummary->dfWeight)));
   DBMSG(("  dfItalic         = %d\n", (BYTE)lpSummary->dfItalic));

#ifdef DBGlongdumpfs
   DBMSG(("  dfType = %d\n", lpSummary->dfType));
   DBMSG(("  dfPoints = %d\n", lpSummary->dfPoints));
   DBMSG(("  dfVertRes = %d\n", lpSummary->dfVertRes));
   DBMSG(("  dfHorizRes = %d\n", lpSummary->dfHorizRes));
   DBMSG(("  dfAscent = %d\n", lpSummary->dfAscent));
   DBMSG(("  dfUnderline = %d\n", (BYTE)lpSummary->dfUnderline));
   DBMSG(("  dfStrikeOut = %d\n", (BYTE)lpSummary->dfStrikeOut));
   DBMSG(("  dfCharSet = %d\n", (BYTE)lpSummary->dfCharSet));
   DBMSG(("  dfPixWidth = %d\n", lpSummary->dfPixWidth));
   DBMSG(("  dfInternalLeading = %d\n", lpSummary->dfInternalLeading));
   DBMSG(("  dfExternalLeading = %d\n", lpSummary->dfExternalLeading));
   DBMSG(("  dfMaxWidth = %d\n", lpSummary->dfMaxWidth));
   DBMSG(("  dfFirstChar = %d: %c\n",
       (BYTE)lpSummary->dfFirstChar, lpSummary->dfFirstChar));
   DBMSG(("  dfLastChar = %d: %c\n",
       (BYTE)lpSummary->dfLastChar, lpSummary->dfLastChar));
   DBMSG(("  dfDefaultChar = %d: %c\n",
       (BYTE)lpSummary->dfDefaultChar, lpSummary->dfDefaultChar));
   DBMSG(("  dfBreakChar = %d: %c\n",
       (BYTE)lpSummary->dfBreakChar, lpSummary->dfBreakChar));
#endif
#endif
#endif
}


/* DBGdumpFontNameTable
 *
 * Dump the contents of the font name table that resides at the end of
 * the font summary data structure.
 */
LOCAL void DBGdumpFontNameTable(lpFontSummary)
LPFONTSUMMARYHDR lpFontSummary;
{
   LPSTR fontNameTable = (LPSTR) &lpFontSummary->f[lpFontSummary->len];
   short len = lpFontSummary->fnmTblSize - 1;
   short ind, count;

   DBMSG(("   0: "));

   for (ind = 0; ind < len; ++ind)
      if (fontNameTable[ind] == '\0')
      {
         count = ind + 1;
         DBMSG(("\n%c%c%c%d: ",
             ((count / 1000 > 0) ? '\0' : ' '),
             ((count / 100 > 0) ? '\0' : ' '),
             ((count / 10 > 0) ? '\0' : ' '),
             count));
      }
      else
      {
         if (fontNameTable[ind] == '\033')
            DBMSG(("(ESC)"));
         else
            DBMSG(("%c", fontNameTable[ind]));
      }
   DBMSG(("\n"));
}

LOCAL void DBGprintEscape(buf)
	char *buf;
	{
	int i;

	for (i = 0; buf[i]; ++i)
		if (buf[i] == '\033')
			DBMSG(("<ESC>"));
		else
			DBMSG(("%c", buf[i]));
	DBMSG(("\n"));
	} /* DBGprintEscape */
#endif
