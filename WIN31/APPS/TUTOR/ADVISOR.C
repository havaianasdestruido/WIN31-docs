/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOLOR
#define NOCOMM
#define NOCTLMGR
#define NODEFERWINDOWPOS
#define NOGDICAPMASKS
#define NOHELP
#define NOICONS
#define NOKANJI
#define NOKEYSTATES
#define NOMENUS
#define NOMETAFILE
#define NOMINMAX
#define NOPROFILER
#define NORASTEROPS
#define NORESOURCE
#define NOSCROLL
#define NOSHOWWINDOW
#define NOSOUND
#define NOSYSCOMMANDS
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINMESSAGES
#define NOWINOFFSETS
#define NOWINSTYLES

/* End AddDef created defines */

/*lint -e754 */ 	// structure member not used

/****************************************************************************

    MODULE:  advisor.c

    PURPOSE: Contains code used to retrieve and display topics from the
	     Advisor database. This includes callback routines needed by the
	     Advisor engine, as well as the decompression and retrieval
	     routines

    COMMENTS:
	This module is NOT compiled with -Gw

****************************************************************************/

#define STRICT

#include <windows.h>
#include "header.h"
#include "text.h"	// text typedefs and defines
#include "help.h"
#include "defines.h"
#include "sptag.h"
#include "screen.h"

#define HS_count	9	// number-1 of sections defined

#define MAX_PARAGRAPHS		50  // maximum paragraphs per topic
#define MAX_LINE		255

typedef struct {			// HH
	UINT wMagic;			// word indicating help file
	UINT wVersion;			// helpfile version
	UINT wFlags;			// flags
	UINT appChar;			// application specific char
	UINT cTopics;			// count of topics
	UINT cContexts; 		// count of context strings
	UINT cbWidth;			// fixed width
	UINT cPreDef;			// count of pre-defined contexts
	SZ  fname[14];			// base file name
	UINT reserved[2];		// unused
	DWORD tbPos[HS_count];		// positions for file sections
} HELPHEADER;

typedef struct {			// LA
	UINT attr;			// attribute index
	UINT cb;			// count of bytes
} LINEATTR;

// Macro to round off the given value to the closest byte

#define WIDTHBYTES(i)	((i + 31) /32 * 4)

// Advisor engine prototypes

HGLOBAL _pascal FAR HelpAlloc(UINT);
void	_pascal FAR HelpCloseFile(int);
void	_pascal FAR HelpDeAlloc(HGLOBAL);
FLAG	_pascal FAR HelpDecomp(LPBYTE, LPBYTE, NC);
int	_pascal FAR HelpGetLine(UINT, UINT, LPSTR, LPBYTE);
int	_pascal FAR HelpGetLineAttr(UINT, UINT, LINEATTR FAR *, LPBYTE);
LPSTR	_pascal FAR HelpLock(HGLOBAL);
UINT	_pascal FAR HelpLook(NC, LPBYTE);
NC	_pascal FAR HelpNc(LPSTR, NC);
UINT	_pascal FAR HelpNcCb(NC);
NC	_pascal FAR HelpOpen(LPSTR);
void	_pascal FAR HelpUnlock(HGLOBAL);
int	_pascal FAR OpenFileOnPath(PSTR, BOOL);
DWORD	_pascal FAR ReadHelpFile(int, DWORD, LPBYTE, UINT);

static BOOL fAdvisorError;
static UINT cbTopic;	// size of the uncompressed topic

static HGLOBAL _pascal NEAR DecompressTopic(UINT iTopicNumber);
static void _pascal NEAR DecompHugeBitmap(LPBYTE pb, int cMaxLines, LPBYTE lpbTopic, UINT uLine);
static void _pascal NEAR DecompBitmap(LPBYTE pb, int cMaxLines, LPBYTE lpbTopic, UINT uLine);
static UINT _pascal NEAR DibNumColors(LPBITMAPINFOHEADER lpbihd);
static void _pascal NEAR RemoveTrailingSpaces(PSTR npszString);
static int _pascal  NEAR SetFontChanges(FONTCHANGE *pFntChange, int iFntChangePos, LINEATTR *pla, int iCurParaChar);

#define FLAG_VALUE    1
#define RLE_FLAG_VALUE 2
#define FLAG_OFFSET_VALUE 33

/*lint -e715 */ 	// Ignore unreferenced function parameters

/***************************************************************************

    FUNCTION:	HelpAlloc

    PURPOSE:	Advisor callback to allocate memory

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

HGLOBAL FAR _pascal HelpAlloc(UINT uSize)
{
    return GlobalAlloc(GMEM_MOVEABLE, (DWORD) uSize);
}


/***************************************************************************

    FUNCTION:	HelpLock

    PURPOSE:	Advisor callback to lock allocated memory

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

LPSTR FAR _pascal HelpLock(HANDLE hmem)
{
    if (hmem == NULL)
	return NULL;

    return GlobalLock(hmem);
}


/***************************************************************************

    FUNCTION:	HelpDeAlloc

    PURPOSE:	Advisor callback to free memory

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

void FAR _pascal HelpDeAlloc(HGLOBAL hmem)
{
    if (hmem != NULL)
	GlobalFree(hmem);
}


/***************************************************************************

    FUNCTION:	HelpUnlock

    PURPOSE:	Advisor callback to unlock memory

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

void FAR _pascal HelpUnlock(HGLOBAL hmem)
{
    if (hmem != NULL)
	GlobalUnlock(hmem);
}


/***************************************************************************

    FUNCTION:	OpenFileOnPath

    PURPOSE:	Advisor callback to open a QuickHelp database

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

int FAR _pascal OpenFileOnPath(PSTR pszName, BOOL fWrite)
{
    OFSTRUCT of;
    HFILE hf, hfTmp;

    of.cBytes = sizeof(OFSTRUCT);	// Is this necessary?

    /*
     * Windows 3.1 will sometimes close STDIN with the result that you
     * can get a file handle of zero. The Advisor engine assumes that zero
     * means an error occurred, so if we get a file hand of zero, open file
     * file again, save the new handle (which is guarenteed not to be zero,
     * since zero is already open) and close the zero handle.
     */

    if ((hf = OpenFile(pszName, &of, OF_READ | OF_SHARE_DENY_WRITE)) == 0) {
	hfTmp = OpenFile(pszName, &of, OF_READ | OF_SHARE_DENY_WRITE);
	_lclose(hf);
	hf = hfTmp;
    }

    return ((int) ((hf == (HFILE) -1) ? 0 : hf));
}


/***************************************************************************

    FUNCTION:	HelpCloseFile

    PURPOSE:	Advisor callback to close a QuickHelp database

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

void FAR _pascal HelpCloseFile(int hf)
{
    _lclose((HFILE) hf);
}


/***************************************************************************

    FUNCTION:	ReadHelpFile

    PURPOSE:	Advisor callback to read a portion of a QuickHelp database

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

DWORD FAR _pascal ReadHelpFile(int hf, DWORD dwPos, LPBYTE pbData, UINT cb)
{
    if (cb == 0) {	// request for size of the file
#ifdef PRIVATE
	wErrorReport(IDS_REQUESTED_FILE_SIZE);
#endif
	fAdvisorError = TRUE;
	return 0;
    }

    _llseek((HFILE) hf, dwPos, 0);     // position from beginning of the file
    return _lread((HFILE) hf, pbData, cb);
}

/*lint +e715 */ 	// flag unreferenced function parameters

/***************************************************************************

    FUNCTION:	RetrieveTopic

    PURPOSE:	Given a topic ID, retrieve the topic and convert it
		into paragraph structures

    RETURNS:	A pointer to an array of PPARA pointers, one for each
		paragraph up to a maximum of MAX_PARAGRAPHS. The
		supplied rectangle will be updated such that the bottom
		will match the actual height of the rectangle used.

    COMMENTS:
	Note that a single memory block is allocated for the entire topic.
	This memory block gets divided up into PARA structures.

	A destination rectangle must be supplied. The paragraphs will be
	wrapped according to the width of this paragraph. An internal error
	will be generated if the height of the rectangle is insufficient --
	typically, the height of the rectangle should be the height of the
	window.

    MODIFICATION DATES:
	15-Jun-1991 [ralphw]
	17-Jul-1991 [ralphw]
	    Updated for new structure containing hyperlink and font change
	    information
	29-Oct-1991 [ralphw]
	    First character can be a larger point size

***************************************************************************/

#define MAX_FONT_CHANGES	30	// maximum per paragraph
#define MAX_HYPERLINKS		30	// maximum per paragraph
#define MAX_LINE_ATTRIBUTES	10	// maximum attribute changes per line
#define NORM_PARA_VSPACE	10
#define LIST_PARA_VSPACE	 7

PPARA * _pascal RetrieveTopic(UINT iTopicNumber, PRECT prectDest)
{
    UINT   uLine, index, uLeftIndent;
    FLAG   fParaType;
    FONTCHANGE aFntChange[MAX_FONT_CHANGES];
    HYPERLINK aHLink[MAX_HYPERLINKS];
    int    iFntChangePos, iHLinkPos, iCurParaChar;
    LINEATTR la[MAX_LINE_ATTRIBUTES];
    PPARA  *ppara;
    PSTR   pstr, pszTmp;
    BOOL   fEndOfTopic;
    RECT   rc;
    HANDLE hmemTopic;
    LPBYTE lpbTopic;
    DWORD  iCurPos;
    UINT   uDefaultIndent = 0;

    fAdjustRightMargin = (prectDest == &rcMainText);

    if ((hmemTopic = DecompressTopic(iTopicNumber)) == NULL)
	return NULL;

    lpbTopic = (LPBYTE) GlobalLock(hmemTopic);

    // Allocate more then adequate memory -- we'll resize it later

SizeFailure:
    fParaType = PARA_NORMAL;
    uLeftIndent = uDefaultIndent;
    fEndOfTopic = FALSE;

    ppara = (PPARA *) LocalAlloc(LMEM_FIXED, cbTopic + 4096);

    /*
     * Set the first paragraph structure at the end of the array of
     * paragraph pointers.
     */

    ppara[0] = (PPARA) ((PBYTE) ppara + (sizeof(PPARA) * MAX_PARAGRAPHS));
    CopyRect(&rc, prectDest);

    for (index = uLine = 0;;index++) {
	pstr = ppara[index]->szText;

	// Set the default paragraph attributes

	ppara[index]->fParaType = fParaType;
	ppara[index]->bPointSize = 10;
	ppara[index]->uLeftIndent = uLeftIndent;
	ppara[index]->uRightIndent = 0;
	ppara[index]->pszFaceName = txtHelv;
	ppara[index]->pHLink = NULL;
	ppara[index]->pFntChange = NULL;

	iCurParaChar = 0;      // current character position in the paragraph
	iFntChangePos = 0;
	iHLinkPos = 0;

	for (;;) {
	    if (HelpGetLine(++uLine, MAX_LINE, pstr, lpbTopic) < 1) {
		fEndOfTopic = TRUE;
		break;	// end of the topic
	    }
	    if (pstr[0] == '=') {
		switch(pstr[1]) {
		    case ADV_CLOSE_LIST:

			// Add space after end of simple list

			if (fParaType == PARA_LIST)
			    rc.top += nStandardCharHeight / 2;
			fParaType = PARA_NORMAL;
			uLeftIndent = uDefaultIndent;
			break;

		    case ADV_BLIST:
			if (fParaType != PARA_PROC_LIST) {
			    fParaType = PARA_BLIST;
			    uLeftIndent = uDefaultIndent + BLIST_INDENT;
			}
			break;

		    case ADV_PROC_LIST:
			fParaType = PARA_PROC_LIST;
			rc.top += 8;
			break;

		    case ADV_NLIST:
			fParaType = PARA_NLIST;
			uLeftIndent = uDefaultIndent + BLIST_INDENT;
			break;

		    case ADV_VLIST:
			fParaType = PARA_LIST;
			break;

		    case ADV_DROP_CAP:
			fParaType = PARA_DROP_CAP;
			break;

		    default:
#ifdef PRIVATE
			sprintf(szErrorBuf,
			    "\n\tUnknown paragraph type: =%c\n",
			    pstr[1]);
			AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#endif
			break;
		}
		ppara[index]->fParaType = fParaType;
		ppara[index]->uLeftIndent = uLeftIndent;
		continue;
	    }

	    if (HelpGetLineAttr(uLine, sizeof(la), la, lpbTopic) != 0) {
		if (la[0].cb != (UINT) -1)
		    iFntChangePos = SetFontChanges(aFntChange, iFntChangePos,
			la, iCurParaChar);
	    }
	    RemoveTrailingSpaces(pstr);
	    if (*pstr == CHAR_NULL) {
		SZ szBuf[2];

		/*
		 * Read the next line to find out if we are at the end of
		 * the topic.
		 */

		if (HelpGetLine(uLine + 1, 1, szBuf, lpbTopic) < 1)
		    fEndOfTopic = TRUE;

		break;
	    }

	    // Remove leading spaces

	    else if (*pstr == SPACE) {
		for (pszTmp = pstr + 1; *pszTmp == SPACE; *pszTmp++);
		strcpy(pstr, pszTmp);
	    }

	    strcat(pstr, txtSingleSpace);
	    iCurParaChar += strlen(pstr);
	    pstr += strlen(pstr);
	}

	RemoveTrailingSpaces(ppara[index]->szText);

	pstr += strlen(pstr) + sizeof(CHAR_NULL);

	if (iFntChangePos > 0) {
	    aFntChange[iFntChangePos].uType = FNTCHG_END_FONT_CHANGES;
	    ppara[index]->pFntChange = (FONTCHANGE *) pstr;

	    /*
	     * Copy the local array to the end of the paragraph
	     * buffer. Readjust pstr so that the realloc will include
	     * this array.
	     *
	     * Note that memcpy will need to be changed to a far
	     * version if we use GlobalAlloc instead of LocalAlloc.
	     */

	    memcpy(ppara[index]->pFntChange, aFntChange,
		sizeof(FONTCHANGE) * (iFntChangePos + 1));
	    pstr += sizeof(FONTCHANGE) * (iFntChangePos + 1);
	}

	if (iHLinkPos > 0) {
	    aHLink[iHLinkPos].offPara = (UINT) -1;
	    ppara[index]->pHLink = (HYPERLINK *) pstr;

	    memcpy(ppara[index]->pHLink, aHLink,
		sizeof(HYPERLINK) * (iHLinkPos + 1));
	    pstr += sizeof(HYPERLINK) * (iHLinkPos + 1);
	}

	/*
	 * DrawText will update the dimensions of the rect structure
	 * to match what is actually needed to display the text.
	 * We save this rectangle so that when a WM_PAINT message comes
	 * through, we can determine if this rectangle is in the portion
	 * of the screen that needs repainting.
	 */

	CopyRect(&ppara[index]->rc, &rc);
	DrawParagraph(ppara[index], hdcMemory);
	iCurPos = GetCurrentPosition(hdcMemory);
	rc.bottom = HIWORD(iCurPos) + nHelv10CharHeight;
	CopyRect(&ppara[index]->rc, &rc);

	if (fWordDidnotFit) {

	    /*
	     * The fWordDidnotFit gets set when we can't break a
	     * word. At that point, the right margin got moved out.
	     * We want to move the entire frame to the left if this
	     * happened.
	     */

	    LocalFree((HLOCAL) ppara);

	    if (prectDest->left > LEFT_FRAME_TO_TEXT_SPACING + 15 + 3)
		prectDest->left -= 15;
	    else if (prectDest->left > LEFT_FRAME_TO_TEXT_SPACING + 3)
		prectDest->left = LEFT_FRAME_TO_TEXT_SPACING + 3;
	    else
		prectDest->right += 10;

	    fWordDidnotFit = FALSE;
	    goto SizeFailure;
	}

	// Does the topic fit within the supplied rectangle?

	else if (rc.bottom + SHADOW_HEIGHT > prectDest->bottom) {

	    /*
	     * A nasty situation here -- the text doesn't fit in the supplied
	     * rectangle. This can happen when Internationalization of the
	     * text increases the size by too much. We expand the rectangle,
	     * and try again. This will continue until the text fits.
	     * Worse case scenario would be if the right side had to expand
	     * over the progman bitmap.
	     */

	    LocalFree((HLOCAL) ppara);

	    ShrinkTextRect(prectDest);

	    // Let other functions know that we overflowed

	    goto SizeFailure;
	}

	// Now update our rectangle to what's left

	rc.top = rc.bottom +
	    ((fParaType == PARA_BLIST || fParaType == PARA_NLIST) ?
	    LIST_PARA_VSPACE : NORM_PARA_VSPACE);

	rc.bottom = prectDest->bottom;

	if (fEndOfTopic) {
	    if (ppara[index]->szText[0] == '=') {
		index--;
		rc.top -= (2 * NORM_PARA_VSPACE);
	    }
	    ppara[index + 1] = NULL;
	    break;
	}
	else
	    ppara[index + 1] = (PPARA) pstr;

	if (fParaType == PARA_DROP_CAP)
	    fParaType = PARA_NORMAL;
    }

    GlobalUnlock(hmemTopic);
    GlobalFree(hmemTopic);

    /*
     * Resize the memory block to fit what we actually used. The '+ 10'
     * value that gets added is simply paranoia -- shouldn't be needed,
     * but will save a LOT of grief if our calculation is just a little
     * bit off...
     */

    LocalReAlloc((HANDLE) ppara, ((UINT) pstr - (UINT) ppara) + 10, 0);

    // In case the caller cares about how much we actually used

    prectDest->bottom = rc.top - NORM_PARA_VSPACE;

    return ppara;
}

/***************************************************************************

    FUNCTION:	RetrieveAdvisorString

    PURPOSE:	Given a topic ID, retrieve the topic and convert it
		into a single string.

    RETURNS:	TRUE if the string was loaded

    COMMENTS:
	This function is used when retrieving one-line topics from the
	database. It is similar to the Window's LoadString function, only
	the information is pulled from the database instead of the resource
	file.

    MODIFICATION DATES:
	15-Jun-1991 [ralphw]

***************************************************************************/

BOOL _pascal RetrieveAdvisorString(UINT iTopicNumber, PSTR pszDest,
    UINT cbDestMax)
{
    HGLOBAL hmemTopic;
    LPBYTE lpbTopic;

    if ((hmemTopic = DecompressTopic(iTopicNumber)) == NULL)
	return FALSE;

    lpbTopic = (LPBYTE) GlobalLock(hmemTopic);
    HelpGetLine(1, cbDestMax, pszDest, lpbTopic);
    GlobalUnlock(hmemTopic);
    GlobalFree(hmemTopic);

    return TRUE;
}

/***************************************************************************

    FUNCTION:	DecompressTopic

    PURPOSE:	Given a topic number, decompress the topic

    RETURNS:	A handle to the decompressed topic, or NULL if an error
		occurred.

    COMMENTS:
	Note that a topic number, not a context string is used

    MODIFICATION DATES:
	20-Jun-1991 [ralphw]

***************************************************************************/

static HGLOBAL _pascal NEAR DecompressTopic(UINT iTopicNumber)
{
    SZ szLocal[4];
    NC ncRequest;
    UINT cb;
    HANDLE hmemComp;
    FLAG fError;
    LPBYTE lpb;
    HANDLE hmemTopic;
    LPBYTE lpbTopic;

    if (ncDatabase == 0) {
	if ((ncDatabase =
		HelpOpen(GetStringResource(IDS_TXT_DATABASE))) == 0) {
	    wErrorReport(IDS_CANT_OPEN_DATABASE);
	    return NULL;
	}
    }

    wassert(iTopicNumber <= IDH_LAST_CONTEXT);

    /*
     * A local context number is indicated to the Advisor engine by a
     * string starting with a null character, and followed by the
     * 2-byte context number.
     */

    szLocal[0] = CHAR_NULL;
    *(UINT *)(szLocal + 1) = iTopicNumber;

    fAdvisorError = FALSE;

    if ((ncRequest = HelpNc((LPSTR) szLocal, ncDatabase)) == 0 ||
	    fAdvisorError) {
#ifdef PRIVATE
	sprintf(szErrorBuf, "\n\tTopic #%d not found\n", iTopicNumber);
	AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#else
	wErrorReport(IDS_FATAL_ERROR);
#endif
	return NULL;
    }

    // Find out how much memory we need for the compressed topic

    if ((cb = HelpNcCb(ncRequest)) == 0 || fAdvisorError) {
#ifdef PRIVATE
	sprintf(szErrorBuf,
	    "\n\tError decompressing topic #%d\n\tcb: %d    fAdvisorError: %d\n",
	    iTopicNumber, cb, fAdvisorError);
	AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#else
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
#endif
	return NULL;
    }

    hmemComp = GlobalAlloc(GMEM_FIXED, cb);
    lpb = (LPBYTE) GlobalLock(hmemComp);

    // Gets compressed topic, returns size needed for compressed topic

    cbTopic = HelpLook(ncRequest, lpb);

    // Only likely error is to run out of memory

    if (cbTopic == 0 || fAdvisorError) {
	GlobalFree(hmemComp);
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	return NULL;
    }

    hmemTopic = GlobalAlloc(GMEM_MOVEABLE, cbTopic);
    lpbTopic = (LPBYTE) GlobalLock(hmemTopic);

    fError = HelpDecomp(lpb, lpbTopic, ncRequest);

    GlobalFree(hmemComp);

    if (fError) {	// occurs when we run out of memory
	GlobalFree(hmemTopic);
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	return NULL;
    }

    GlobalUnlock(hmemTopic);

    return hmemTopic;
}


/***************************************************************************

    FUNCTION:	GetBmpFromTopic

    PURPOSE:	Convert the specified topic into a bitmap.

    RETURNS:	A handle to the bitmap data.

    COMMENTS:

    MODIFICATION DATES:
	20-Jun-1991 [ralphw]

***************************************************************************/

static LPBITMAPINFOHEADER lpbihd;

BOOL _pascal GetBmpFromTopic(UINT iTopicNumber, BMPDATA *pbmpdata)
{
    HGLOBAL hmemTopic;
    LPBYTE lpbTopic;
    UINT cColors;
    HANDLE hmemBmpData;

    BITMAPFILEHEADER bfhd;
    BITMAPINFOHEADER bihd;
    RGBQUAD FAR *pRgb;
    LPWORD lpcColors;
    LPBYTE lpBits;

    wassert(pbmpdata->hbmp == NULL || iScreen == SCREEN_CONNECT_DOTS);

    if ((hmemTopic = DecompressTopic(iTopicNumber)) == NULL)
	return FALSE;

    lpbTopic = (LPBYTE) GlobalLock(hmemTopic);

    DecompBitmap((LPBYTE) &bfhd, 1, lpbTopic, 1);
    DecompBitmap((LPBYTE) &bihd, 1, lpbTopic, 2);

    cColors = DibNumColors(&bihd);

    // Fill in some default values if they are zero

    if (bihd.biSizeImage == 0) {
	bihd.biSizeImage = WIDTHBYTES(bihd.biWidth * (DWORD) bihd.biBitCount)
	    * bihd.biHeight;
    }
    if (bihd.biClrUsed == 0)
	bihd.biClrUsed = DibNumColors(&bihd);

    // Allocate for the BITMAPINFO structure and the color table.

    hmemBmpData = GlobalAlloc(GMEM_FIXED, bihd.biSize +
	cColors * sizeof(RGBQUAD) + bihd.biSizeImage + sizeof(UINT) + 20000);
    if (hmemBmpData == NULL) {
	GlobalUnlock(hmemTopic);
	GlobalFree(hmemTopic);
	return FALSE;
    }

    lpcColors = (LPWORD) GlobalLock(hmemBmpData);
    *lpcColors = cColors;
    lpbihd = (LPBITMAPINFOHEADER) (((LPBYTE) lpcColors) + sizeof(UINT));
    *lpbihd = bihd;

    // Get a pointer to the color table

    pRgb = (RGBQUAD FAR *) (((LPBYTE) lpbihd) + bihd.biSize);

    DecompBitmap((LPBYTE) pRgb, 1, lpbTopic, 3);

    lpBits = ((LPBYTE) pRgb) + cColors * sizeof(RGBQUAD);

    if (bihd.biSizeImage > (DWORD) 63 * 1024)
	DecompHugeBitmap((LPBYTE) lpBits, -1, lpbTopic, 4);
    else
	DecompBitmap((LPBYTE) lpBits, -1, lpbTopic, 4);

    // Do we really have to unlock before freeing?

    GlobalUnlock(hmemTopic);
    GlobalFree(hmemTopic);

    pbmpdata->hbmp = CreateDIBitmap(hdcClient, lpbihd, CBM_INIT, lpBits,
	(LPBITMAPINFO) lpbihd, DIB_RGB_COLORS);

    if (pbmpdata->hbmp == NULL) {
	GlobalFree(hmemBmpData);
	return FALSE;
    }

    // setup the dimensions of the bitmap rectangle

    pbmpdata->rc.left = 0;
    pbmpdata->rc.top = 0;
    pbmpdata->rc.right = (int) lpbihd->biWidth;
    pbmpdata->rc.bottom = (int) lpbihd->biHeight;

    GlobalUnlock(hmemBmpData);
    GlobalFree(hmemBmpData);

    return TRUE;
}


/***************************************************************************

    FUNCTION:	DecompHugeBitmap

    PURPOSE:	Decompress a portion of the bitmap from the help topic

    RETURNS:

    COMMENTS:
	The first three lines of the topic contain the structures
	BITMAPFILEHEADER, BITMAPINFOHEADER, and RGBQUAD.

	The data is run-length-encoded. For more details on how the data
	is encoded, see the source to the bmptoref.exe program that converts
	the bitmap into strings which helpmake can compress.

	This function is for use with bitmaps larger then 64K. Smaller
	bitmaps should use the DecompBitmap which uses a far pointer instead
	of a huge pointer.

    MODIFICATION DATES:
	20-Jun-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DecompHugeBitmap(LPBYTE pb, int cMaxLines,
    LPBYTE lpbTopic, UINT uLine)
{
    BYTE szLine[MAX_LINE];
    BYTE _huge *phbDst = (BYTE _huge *) pb;
    UINT iSrcPos;
    UINT cRle;
    BYTE bVal;

    for(;;) {
	if (HelpGetLine(uLine++, sizeof(szLine), (LPSTR) szLine, lpbTopic) < 1)
	    break;  // end of the topic

	for (iSrcPos = 0; szLine[iSrcPos] != CHAR_NULL; iSrcPos++) {
	    switch (szLine[iSrcPos]) {
		case FLAG_VALUE:
		    *phbDst++ = szLine[++iSrcPos] -
			(BYTE) FLAG_OFFSET_VALUE;
		    break;

		case RLE_FLAG_VALUE:
		    cRle = (UINT) szLine[++iSrcPos];
		    if ((bVal = szLine[++iSrcPos]) == FLAG_VALUE)
			bVal = szLine[++iSrcPos] - (BYTE) FLAG_OFFSET_VALUE;
		    lmemset(phbDst, bVal, cRle);
		    phbDst += cRle;
		    break;

		default:
		    *phbDst++ = szLine[iSrcPos];
		    break;
	    }
	}

	if (cMaxLines == -1)
	    continue;
	else if (--cMaxLines == 0)
	    return;
    }
}


/***************************************************************************

    FUNCTION:	DecompBitmap

    PURPOSE:	Decompresses bitmap data from a decompressed advisor topic

    RETURNS:

    COMMENTS:
	This function is identical to DecompHugeBitmap only it uses
	a far pointer instead of a huge pointer.

    MODIFICATION DATES:
	20-Jun-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DecompBitmap(LPBYTE pb, int cMaxLines,
    LPBYTE lpbTopic, UINT uLine)
{
    BYTE szLine[MAX_LINE];
    UINT iSrcPos;
    UINT cRle;
    BYTE bVal;

    for(;;) {
	if (HelpGetLine(uLine++, sizeof(szLine), (LPSTR) szLine, lpbTopic) < 1)
	    break;  // end of the topic

	for (iSrcPos = 0; szLine[iSrcPos] != CHAR_NULL; iSrcPos++) {
	    switch (szLine[iSrcPos]) {
		case FLAG_VALUE:
		    *pb++ = szLine[++iSrcPos] -
			(BYTE) FLAG_OFFSET_VALUE;
		    break;

		case RLE_FLAG_VALUE:
		    cRle = (UINT) szLine[++iSrcPos];
		    if ((bVal = szLine[++iSrcPos]) == FLAG_VALUE)
			bVal = szLine[++iSrcPos] - (BYTE) FLAG_OFFSET_VALUE;
		    lmemset(pb, bVal, cRle);
		    pb += cRle;
		    break;

		default:
		    *pb++ = szLine[iSrcPos];
		    break;
	    }
	}

	if (cMaxLines == -1)
	    continue;
	else if (--cMaxLines == 0)
	    return;
    }
}

/***************************************************************************

    FUNCTION:	DibNumColors

    PURPOSE:	Determine the number of colors in a Device Independent
		Bitmap

    RETURNS:	the number of colors (0, 2, 16, 256)

    COMMENTS:

    MODIFICATION DATES:
	19-Jun-1991 [ralphw]

***************************************************************************/

static UINT _pascal NEAR DibNumColors(LPBITMAPINFOHEADER lpbihd)
{
    int nBits;

    if (lpbihd->biClrUsed != 0)
	return (UINT) lpbihd->biClrUsed;
    nBits = lpbihd->biBitCount;

    switch (nBits)  {
	case 1:
	    return 2;

	case 4:
	    return 16;

	case 8:
	    return 256;

	default:

	    // A 24 bitcount DIB has no color table

	    return 0;
    }
}

/***************************************************************************

    FUNCTION:	RemoveTrailingSpaces

    PURPOSE:	Remove all trailing spaces from a line

    RETURNS:

    COMMENTS:
	Help compiler will return lines containing only a single space.

    MODIFICATION DATES:
	15-Jun-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR RemoveTrailingSpaces(PSTR pszString)
{
    PSTR psz;

    if (pszString == NULL)
	return;

    psz = pszString + (strlen(pszString) - 1);
    while (*psz == SPACE && psz > pszString)
	psz--;
    if (*psz == SPACE)
	*psz = 0;
    else
	psz[1] = 0;
}


/***************************************************************************

    FUNCTION:	SetFontChanges

    PURPOSE:	Set up the array of font change structures based on the
		line attributes returned by HelpGetLineAttr

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	31-Jul-1991 [ralphw]

***************************************************************************/

static int _pascal NEAR SetFontChanges(FONTCHANGE *pFntChange,
    int iFntChangePos, LINEATTR *pla, int iCurParaChar)
{
    int i;

    for (i = 0; pla[i].cb != (UINT) -1; i++) {
	switch (pla[i].attr) {
	    case FNTCHG_BOLD:
		pFntChange[iFntChangePos].uType = FNTCHG_BOLD;
		break;

	    case FNTCHG_ITALICS:
		pFntChange[iFntChangePos].uType = FNTCHG_ITALICS;
		break;

	    case FNTCHG_SMALLCAPS:
		pFntChange[iFntChangePos].uType = FNTCHG_SMALLCAPS;
		break;

	    case FNTCHG_BOLD_SMALLCAPS:
		pFntChange[iFntChangePos].uType = FNTCHG_BOLD_SMALLCAPS;
		break;

	    default:
		pFntChange[iFntChangePos].uType = FNTCHG_NORMAL;
		break;
	}
	iCurParaChar += ((i == 0) ? 0 : pla[i - 1].cb);
	if (pla[i].attr > 0 && pla[i].attr <= 5) {

	    // update the offset to the current character

	    pFntChange[iFntChangePos].offPara = iCurParaChar;

	    // save the number of characters to font change

	    pFntChange[iFntChangePos].cch = pla[i].cb;
	    iFntChangePos++;
	}
    }
    return iFntChangePos;
}


/***************************************************************************

    FUNCTION:	ShrinkTextRect

    PURPOSE:	Reduce the size of the text box

    PARAMETERS:
	prc

    RETURNS:

    COMMENTS:
	Called when Internationaliztion or oversized fonts (8514) cause
	the text not to fit in the requested frame.

    MODIFICATION DATES:
	06-Feb-1992 [ralphw]

***************************************************************************/

void _pascal ShrinkTextRect(PRECT prc)
{
    if (prc->top > TOP_FRAME_TO_TEXT_SPACING + 3 + 15)
	prc->top -= 15;
    else if (prc->top > TOP_FRAME_TO_TEXT_SPACING + 3)
	prc->top = TOP_FRAME_TO_TEXT_SPACING + 3;
    else if (prc->left > LEFT_FRAME_TO_TEXT_SPACING + 15 + 3)
	prc->left -= 15;
    else if (prc->left > LEFT_FRAME_TO_TEXT_SPACING + 3)
	prc->left = LEFT_FRAME_TO_TEXT_SPACING + 3;
    else
	prc->right += 10;
}
