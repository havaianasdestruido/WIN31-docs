/****************************************************************************

    MODULE:  common.c

    PURPOSE: Contains routines which are generic enough that they can be used
	     in apps other then the tutorial

    COMMENTS:
	This module is NOT compiled with -Gw

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOMM
#define NODEFERWINDOWPOS
#define NODRAWTEXT
#define NOGDICAPMASKS
#define NOHELP
#define NOICONS
#define NOKANJI
#define NOKEYSTATES
#define NOMB
#define NOMENUS
#define NOMETAFILE
#define NOMINMAX
#define NOPROFILER
#define NORESOURCE
#define NOSCROLL
#define NOSHOWWINDOW
#define NOSOUND
#define NOSYSCOMMANDS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINMESSAGES
#define NOWINOFFSETS

/* End AddDef created defines */

#define STRICT

#include <windows.h>
#include "header.h"
#include "defines.h"

/***************************************************************************

    FUNCTION:   GetStringResource

    PURPOSE:	Gets a string resource from the resource file or from the
		Advisor database

    RETURNS:    Pointer to a static buffer containing the string

    COMMENTS:

    MODIFICATION DATES:
	02-Jun-1991 [ralphw]
	    Created
	04-Jul-1991 [ralphw]
	    Depending on the value of the constant, load from either the
	    Advisor database, or from the resource file.

***************************************************************************/

PSTR _pascal GetStringResource(UINT idString)
{
    static SZ szStringBuf[MAX_STRING_RESOURCE_LEN];

    if (idString < IDS_FIRST_STRING) {
	if (RetrieveAdvisorString(idString, szStringBuf, sizeof(szStringBuf)) == 0)
	    szStringBuf[0] = CHAR_NULL;
    }
    else if (LoadString(hinstApp, idString, szStringBuf,
	    sizeof(szStringBuf)) == 0)
	szStringBuf[0] = CHAR_NULL;
    wassert(strlen(szStringBuf) < MAX_STRING_RESOURCE_LEN);
    return szStringBuf;
}

/***************************************************************************

    FUNCTION:	lmemset

    PURPOSE:	Almost identical to C runtime memset, only it takes a far
		pointer to the destination, and a character for the fill
		value.

    RETURNS:

    COMMENTS:
	This is NOT the same as the C 6 memset. This version takes a
	character, not an int as the fill value.

	Note: this will have to be redone when this code is ported to NT.

    MODIFICATION DATES:
	20-Jun-1991 [ralphw]

***************************************************************************/
/*lint -e533 */ // ignore missing return value

LPBYTE _pascal lmemset(LPVOID lpvDst, BYTE bSetVal, UINT uCount)
{
    /*
     * We may get passed a huge pointer. The assembly code won't
     * handle crossing a segment, so if it looks like we're going to
     * cross a segment boundary, then do the move in C using a huge
     * pointer.
     */

    if (((UINT) 0xffff - ((UINT)(DWORD) lpvDst)) < uCount) {
	BYTE _huge *pb = lpvDst;
	while (uCount--)
	    *pb++ = bSetVal;
	return lpvDst;
    }

    _asm {
	mov	dx, di		; Preserve DI

	les	di, lpvDst	; ES:DI = dst
	mov	bx, di		; save offset to the destination

	mov	cx, uCount
	jcxz	toend		; if no work to do

	mov	al, bSetVal	; the byte value to be stored
	mov	ah, al		; duplicate in high word

	test	di, 1		; is destination address odd?
	jz	dowords 	;  yes: proceed

	stosb			;  no: store first byte to get word alignment
	dec	cx
dowords:
	shr	cx, 1
	rep	stosw		; store word at a time
	adc	cx, cx
	rep	stosb		; store final ("odd") byte if necessary
toend:
	mov	di, dx		; Restore DI

	xchg	ax, bx		; AX = dst
	mov	dx, es		; segment part of address
    }
}

/***************************************************************************

    FUNCTION:	BlitToDC

    PURPOSE:	Blits the specified bitmap to the specified screen DC

    RETURNS:	None

    COMMENTS:

    MODIFICATION DATES:
	25-Sep-1991 [ralphw]
	21-Jan-1992 [ralphw]
	    Offset the bitmap if we are drawing to hdcDesktop

***************************************************************************/

void _pascal BlitToDC(HDC hdc, HDC hdcTmp, HBITMAP hbmp, const PRECT prc)
{
    HBITMAP hbmpOld;

    hbmpOld = SelectObject(hdcTmp, hbmp);
    wassert(hbmpOld != NULL);
    BitBlt(hdc, prc->left, prc->top,
	PRECT_WIDTH(prc), PRECT_HEIGHT(prc), hdcTmp, 0, 0, SRCCOPY);
    SelectObject(hdcTmp, hbmpOld);
}

/***************************************************************************

    FUNCTION:	DitherBitmap

    PURPOSE:	Set every other pixel in the specified bitmap to

    PARAMETERS:
	hbmp	Bitmap to dither
	prc	NULL for entire bitmap, otherwise, contains the range to
		dither

    RETURNS:	FALSE if a fatal error occurs, otherwise TRUE

    COMMENTS:

    MODIFICATION DATES:
	07-Aug-1991 [ralphw]

***************************************************************************/

static void _fastcall NEAR SetPixelIndex(PBYTE pScanLine, int x);

BOOL _pascal DitherBitmap(HBITMAP hbmp, const PRECT prc)
{
    PBITMAPINFO pbmi;
    PBYTE pScanLine;
    int cbScan;
    int x, y;

    if ((pbmi = CreateBitmapInfoStruct(hbmp)) == NULL)
	return FALSE;

    cbScan = (int) SCANLINEWIDTH(pbmi->bmiHeader.biWidth,
	pbmi->bmiHeader.biBitCount);

    // The +50 is because GetDIBits returns more values then there are
    // bits. To prevent overwriting local memory, we add a fudge factor.

    pScanLine = (PBYTE) LocalAlloc(LMEM_FIXED, cbScan + 50);

    if (prc == NULL) {
	for (y = 0; y < (int) pbmi->bmiHeader.biHeight; y++) {
	    GetDIBits(hdcMemory, hbmp, y, 1, pScanLine, pbmi, DIB_RGB_COLORS);
	    for (x = ((y & 1) ? 0 : 1); x < (int) pbmi->bmiHeader.biWidth;
		    x += 2)
		SetPixelIndex(pScanLine, x);
	    SetDIBits(hdcMemory, hbmp, y, 1, pScanLine, pbmi, DIB_RGB_COLORS);
	}
    }
    else {
	for (y = (int) pbmi->bmiHeader.biHeight - prc->bottom;
		y < (int) pbmi->bmiHeader.biHeight - prc->top;
		y++) {
	    GetDIBits(hdcMemory, hbmp, y, 1, pScanLine, pbmi,
		DIB_RGB_COLORS);
	    for (x = prc->left + ((y & 1) ? 0 : 1); x < prc->right; x += 2) {
		SetPixelIndex(pScanLine, x);
	    }
	    SetDIBits(hdcMemory, hbmp, y, 1, pScanLine, pbmi,
		DIB_RGB_COLORS);
	}
    }

    LocalFree((HLOCAL) pbmi);
    LocalFree((HLOCAL) pScanLine);

    return TRUE;
}

/***************************************************************************

    FUNCTION:	SetPixelIndex

    PURPOSE:	Given a scan line and a pixel position, change the pixel
		to the specified color index.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	07-Aug-1991 [ralphw]

***************************************************************************/

#define INDEX_WHITE 15	// index of white in RGB table
#define INDEX_GRAY   8	// index of gray in RGB table

static void _fastcall NEAR SetPixelIndex(PBYTE pScanLine, int x)
{
    BYTE bVal;

    bVal = pScanLine[x / 2];

    if (x % 2)
	bVal = (bVal & (BYTE) 0xF0) | (BYTE) INDEX_WHITE;
    else
	bVal = (bVal & (BYTE) 0x0F) | (BYTE) (INDEX_WHITE << 4);

    pScanLine[x / 2] = bVal;
}

/***************************************************************************

    FUNCTION:	IsRectInRect

    PURPOSE:	Determines if any portion of one rectangle intersects
		with any portion of the other rectangle

    RETURNS:	TRUE if they intersect

    COMMENTS:
	Windows provides similary functionality with the RectInRegion()
	function, but unfortunately, this requires creating a region.
	This should be faster anyway since not only is it a near call (if
	we stick to small model), but the _fastcall calling convention
	means that the pointers will be in registers.

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

BOOL _pascal IsRectInRect(const PRECT prect1, const PRECT prect2)
{
    if (
	    prect2->left <= prect1->right && prect2->right >= prect1->left &&
	    prect2->top <= prect1->bottom && prect2->bottom >= prect1->top)
	return TRUE;

    else
	return FALSE;
}


/***************************************************************************

    FUNCTION:	IsRectWithinRect

    PURPOSE:	Determines if prect2 is completely contained by prect1

    PARAMETERS:
	prect1
	prect2

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	05-Feb-1992 [ralphw]

***************************************************************************/

BOOL _pascal IsRectWithinRect(const PRECT prect1, const PRECT prect2)
{
    if (
	    prect2->left <= prect1->right &&
	    prect2->left >= prect1->left &&
	    prect2->right >= prect1->left &&
	    prect2->right <= prect1->right &&
	    prect2->top <= prect1->bottom &&
	    prect2->top >= prect1->top &&
	    prect2->bottom >= prect1->top &&
	    prect2->bottom <= prect1->bottom)
	return TRUE;

    else
	return FALSE;
}



/***************************************************************************

    FUNCTION:	ScreenRectToClientRect

    PURPOSE:	Convert a rectangle in screen coordinates to a rectangle
		in client coordinates.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	01-Sep-1991 [ralphw]

***************************************************************************/

void _pascal ScreenRectToClientRect(HWND hwnd, RECT * prc)
{
    POINT pt;

    pt.x = prc->left;
    pt.y = prc->top;
    ScreenToClient(hwnd, &pt);
    OffsetRect(prc, -(prc->left - pt.x), -(prc->top - pt.y));
}

/***************************************************************************

    FUNCTION:	SetRectUsingWidths

    PURPOSE:	Similar to SetRect, only the last two parameters are the
		width and height rather then the position

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	05-Nov-1991 [ralphw]

***************************************************************************/

void _pascal SetRectUsingWidths(PRECT prc, int left, int top, int width,
    int height)
{
    prc->left = left;
    prc->top = top;
    prc->right = prc->left + width;
    prc->bottom = prc->top + height;
}

/***************************************************************************

    FUNCTION:	AllocateResourceString

    PURPOSE:	Allocate a local memory block and copy the specified resource
		string to it

    RETURNS:	A pointer to the memory block

    COMMENTS:

    MODIFICATION DATES:
	05-Nov-1991 [ralphw]

***************************************************************************/

PSTR _pascal AllocateResourceString(UINT idString)
{
    PSTR psz, pszAlloc;

    psz = GetStringResource(idString);
    pszAlloc = (PSTR) LocalAlloc(NONZEROLPTR, strlen(psz) + 1);
    wassert(pszAlloc != NULL);
    strcpy(pszAlloc, psz);
    return pszAlloc;
}


/***************************************************************************

    FUNCTION:	PostNextScreenMessage

    PURPOSE:	Post a message to the master window to move on to the
		next screen

    PARAMETERS:
	void

    RETURNS:	None

    COMMENTS:
	This function keeps track of whether the next-screen message has
	already been sent, and if so, returns without adding it to the
	queue. There are occasions where an action can cause several of
	these to be sent. This function prevents sending more then one
	without it being processed. The fNextMessageSent flag is cleared
	once the message gets processed.

    MODIFICATION DATES:
	31-Jan-1992 [ralphw]

***************************************************************************/

void _pascal PostNextScreenMessage(void)
{
    if (!fNextMessageSent) {
	PostMessage(hwndMaster, WMP_NEXT_SCREEN, 0, 0);
	fNextMessageSent = TRUE;
    }
}


/***************************************************************************

    FUNCTION:	RemoveObject

    PURPOSE:	Unlike DeleteObject (which this function calls), this
		function not only deletes the object, but zeros-out the
		handle of the object.

    PARAMETERS:
	phobj

    RETURNS:

    COMMENTS:
	It's perfectly fine to call this with a NULL handle -- the function
	will return immediately without attempting to delete the object.

	When compiling the debugging version, this function will confirm
	that the object was deleted.

    MODIFICATION DATES:
	05-Feb-1992 [ralphw]

***************************************************************************/

void _pascal RemoveObject(HGDIOBJ *phobj)
{
    if (*phobj == NULL)
	return; 	// object has already been deleted

#ifdef DEBUG
    wassert(DeleteObject(*phobj));
#else
    DeleteObject(*phobj);
#endif
    *phobj = NULL;
}

#ifdef PRIVATE

void _pascal debugRemoveObject(HGDIOBJ *phobj, UINT wLine, PSTR pszFile)
{
    if (*phobj == NULL)
	return; 	// object has already been deleted

    if (!DeleteObject(*phobj))
	AssertErrorReport("DeleteObject failed", wLine, pszFile);

    *phobj = NULL;
}

#endif

#ifdef USED

/***************************************************************************

    FUNCTION:	CombineBitmapWithScreen

    PURPOSE:	Creates a new bitmap consisting of the combination of the
		hbmpSource bitmap and the area on the screen that it would
		cover.

    RETURNS:	Handle to the new combined bitmap

    COMMENTS:
	hmbpSrc - Original bitmap
	phbmpScreen - bitmap with the same dimensions as the hbmpSrc
	    bitmap. The bits will be replace when the current screen is
	    blitted into this bitmap. This bitmap can be used to restore
	    the screen.
	prc - Contains the dimensions on the screen where the hbmpSrc
	    bitmap is to be combined with the screen.
	iBackgroundClrIndex - contains the index (0-15) of the color that
	    is to be used as the transparent color.

	All bits in the source bitmap are copied unchanged into the
	destination bitmap except for the bits with the color specified by
	the iBackgroundClrIndex parameter. When this color is encountered,
	the bit in the same position on the screen will be copied to the
	destination bitmap instead. This provides for an opaque bitmap with
	"windows" that allow the underlying screen bitmap to come through.
	Normally the transparent color would be black, however, if any black
	in the source bitmap needs to be copied to the destination, then
	another color can be used to indicate what screen bits to combine
	with the source bitmap.

	Note: this only works on 16-color bitmaps

    MODIFICATION DATES:
	25-Sep-1991 [ralphw]

***************************************************************************/

static HBITMAP _pascal NEAR CombineBitmapWithScreen(HBITMAP hbmpSrc,
    HBITMAP hbmpScreen, HDC hdcWindow, HDC hdcTmp, PRECT prc,
    UINT iBackgroundClrIndex)
{
    HBITMAP hbmpNew, hbmpOld;
    PBITMAPINFO pbmi;
    PBYTE pSrcScanLine, pScreenScanLine;
    int cbScan;
    int x, y, yScreen;
    BYTE bVal;
    BYTE lowClrIndex = (BYTE) (iBackgroundClrIndex & 0x0f);
    BYTE highClrIndex = (BYTE) (iBackgroundClrIndex << 4);

    if ((hbmpNew = CreateCompatibleBitmap(hdcWindow, PRECT_WIDTH(prc),
	    PRECT_HEIGHT(prc))) == NULL) {
#ifdef PRIVATE
	sprintf(szErrorBuf, "\n\tWidth: %d\tHeight %d\n", PRECT_WIDTH(prc),
	    PRECT_HEIGHT(prc));
	AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#else
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
#endif
	return NULL;
    }

    hbmpOld = SelectObject(hdcTmp, hbmpScreen);
    BitBlt(hdcTmp, 0, 0, PRECT_WIDTH(prc),
	PRECT_HEIGHT(prc), hdcWindow, prc->left, prc->top, SRCCOPY);
    SelectObject(hdcTmp, hbmpOld);

    if ((pbmi = CreateBitmapInfoStruct(hbmpSrc)) == NULL) {
	wErrorReport(IDS_FATAL_ERROR);
	return NULL;
    }

    cbScan = (int) SCANLINEWIDTH(pbmi->bmiHeader.biWidth,
	pbmi->bmiHeader.biBitCount);

    // The +50 is because GetDIBits returns more values then there are
    // bits. To prevent overwriting local memory, we add a fudge factor.

    pSrcScanLine = (PBYTE) LocalAlloc(LMEM_FIXED, cbScan + 50);
    pScreenScanLine = (PBYTE) LocalAlloc(LMEM_FIXED, cbScan + 50);
    wassert(pSrcScanLine != NULL);
    wassert(pScreenScanLine != NULL);

    for (y = 0, yScreen = -1; y < (int) pbmi->bmiHeader.biHeight; y++) {
	GetDIBits(hdcWindow, hbmpSrc, y, 1, pSrcScanLine, pbmi, DIB_RGB_COLORS);

	for (x = 0; x < (int) pbmi->bmiHeader.biWidth; x++) {

	    bVal = pSrcScanLine[x / 2];
	    if ((bVal & (BYTE) 0x0F) == lowClrIndex) {
		if (yScreen != y)
		    GetDIBits(hdcWindow, hbmpScreen, yScreen = y, 1,
			pScreenScanLine, pbmi, DIB_RGB_COLORS);
		pSrcScanLine[x / 2] = (pSrcScanLine[x / 2] & (BYTE) 0xF0) |
		    (pScreenScanLine[x / 2] & (BYTE) 0x0F);
	    }

	    x++;
	    bVal = pSrcScanLine[x / 2];
	    if ((bVal & (BYTE) 0xF0) == highClrIndex) {
		if (yScreen != y)
		    GetDIBits(hdcWindow, hbmpScreen, yScreen = y, 1,
			pScreenScanLine, pbmi, DIB_RGB_COLORS);
		pSrcScanLine[x / 2] = (pSrcScanLine[x / 2] & (BYTE) 0x0F) |
		    (pScreenScanLine[x / 2] & (BYTE) 0xF0);
	    }
	}
	SetDIBits(hdcWindow, hbmpNew, y, 1, pSrcScanLine, pbmi, DIB_RGB_COLORS);
    }

    LocalFree((HLOCAL) pbmi);
    LocalFree((HLOCAL) pSrcScanLine);
    LocalFree((HLOCAL) pScreenScanLine);

    return hbmpNew;
}

#endif

#ifdef PRIVATE

/***************************************************************************

    FUNCTION:	SaveAllScreens

    PURPOSE:	Step through every screen, saving it as a .pcx file

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	26-Jan-1992 [ralphw]

***************************************************************************/

#include "menu.h"
#include "screen.h"

static void _pascal NEAR DumpPCXFile(PSTR pszFile, PBITMAPINFO pbmi, HBITMAP hbmp);

void _pascal SaveAllScreens(void)
{
    int nScreenNumber = iScreen;
    SZ szFileName[40];
    HBITMAP hbmpOldMemory, hbmp;
    PBITMAPINFO pbmi;
    HCURSOR hcurHourGlass = LoadCursor(NULL, IDC_WAIT);

    fCapturing = TRUE;

    // Change yellow and grey dither brushes into white

    RemoveObject(&hbrDGray);
    RemoveObject(&hbrDYellow);
    hbrDYellow = hbrDGray = GetStockObject(WHITE_BRUSH);
    InvalidateRect(hwndClient, NULL, TRUE);
    UpdateWindow(hwndClient);

    if ((hbmp = CreateBitmap(640, 480,
	    (BYTE) GetDeviceCaps(hdcClient, PLANES),
	    (BYTE) GetDeviceCaps(hdcClient, BITSPIXEL),
	    NULL)) == NULL) {
	wassert(hbmp != NULL);
	return;
    }

    while (iScreen <= SCREEN_TUTOR_END) {
	SetCursor(hcurHourGlass);
	sprintf(szFileName, "c:\\tutor\\tutor%d.pcx", nScreenNumber++);

	// Blit the window into the bitmap

	hbmpOldMemory = SelectObject(hdcMemory, hbmp);
	wassert(hbmpOldMemory != NULL);
	BitBlt(hdcMemory, 0, 0, 640, 480, hdcDesktop,
	    offXDesktop, offYDesktop, SRCCOPY);
	SelectObject(hdcMemory, hbmpOldMemory);
	pbmi = CreateBitmapInfoStruct(hbmp);
	DumpPCXFile(szFileName, pbmi, hbmp);
	LocalFree((HLOCAL) pbmi);

	SetCursor(hcurArrow);

	// In the mouse section, it is impossible to go forward

	if (iScreen < SCREEN_WIN_SECTION_INTRO)
	    break;

	if (hwndContinue != NULL && IsWindowVisible(hwndContinue))
	    doButtonCommand(IDBTN_CONTINUE);
	else if (hwndDemo != NULL && IsWindowVisible(hwndDemo)) {
	    doShowMe();
	    while (!IsWindowVisible(hwndContinue))
		NextShowMe();
	}
	else {
	    if (iScreen < SCREEN_WIN_SECTION_INTRO)
		NextScreen();
	    else
		GoForward();
	}

	if (fAsserted)
	    break;

	// Process any outstanding messages

	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
	    ProcessMessage(&msg);

	if (fAsserted || !fCapturing)	// CTRL+W was pressed again?
	    break;
    }
    RemoveObject(&hbmp);
    fCapturing = FALSE;
    hbrDGray = CreatePatternBrush(hbmpDGray);
    hbrDYellow = CreatePatternBrush(hbmpDYellow);
}

typedef struct dhdr {
	BYTE manuf;
	BYTE hard;
	BYTE encod;
	BYTE bitpx;
	int x1;
	int y1;
	int x2;
	int y2;
	int hRes;
	int vRes;
	BYTE clrma[48];
	BYTE vMode;
	BYTE nPlanes;
	int bplin;
	BYTE xtra[60];
} DHDR;

#define BUFFER_SIZE 1024
#define CB_OUTPUT_BUFFER 2 * 1024

// run length encoding equates

#define MINcount 2
#define MAXcount 63
#define ESCbits  0xC0

#define BiToByAl(bi, al) (((bi) + (al) * 8 - 1) / ((al) * 8) * (al))

// file buffer vars.

static PSTR pStreamBuf;
static PBYTE pbFile;
static int cbScanLine;

static BOOL _pascal NEAR PackBuff(PBYTE buff, int fh);

/***************************************************************************

    FUNCTION:	DumpPCXFile

    PURPOSE:	Save the bitmap in PCX format (Paintbrush compressed)

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	10-Jul-1991 [ralphw] - created
	11-Nov-1991 [ralphw]
	26-Jan-1992 [ralphw]
	    Taken from WinDump -- this version only saves compressed PCX
	    files

***************************************************************************/

static void _pascal NEAR DumpPCXFile(PSTR pszFile, PBITMAPINFO pbmi, HBITMAP hbmp)
{
    int 	hf;
    int 	i, bpp; 	// bpp is bits per pixel
    DHDR	dhdr;
    PBYTE	pBuf;
    PBYTE	pDst, pSrc, pFileBuff = NULL;
    OFSTRUCT	of;
    BITMAP	bmp;

    if ((hf = OpenFile(pszFile, &of, OF_CREATE | OF_WRITE)) == -1) {
	wassert("Cannot open output file" == NULL);
	return;
    }

    GetObject(hbmp, sizeof(BITMAP), &bmp);
    bpp = bmp.bmPlanes * bmp.bmBitsPixel;		// set bits-per-pixel
    cbScanLine = BiToByAl(bpp * bmp.bmWidth, 4);	// scan line length

    // Set all elements of the structure to zero

    memset(&dhdr, 0, sizeof(DHDR));

    dhdr.manuf = 10;
    dhdr.hard = (BYTE) ((bpp > 1) ? 5 : 3);
    dhdr.encod = 1;
    dhdr.x2 = (int) pbmi->bmiHeader.biWidth - 1;
    dhdr.y2 = (int) pbmi->bmiHeader.biHeight - 1;
    dhdr.hRes = GetSystemMetrics(SM_CXSCREEN);
    dhdr.vRes = GetSystemMetrics(SM_CYSCREEN);
    dhdr.bplin = cbScanLine;
    dhdr.bitpx = (BYTE) bpp;
    dhdr.nPlanes = 1;

    // Get the color information

    GetDIBits(hdcMemory, hbmp, 0, 1, NULL, pbmi, DIB_RGB_COLORS);

    // For reasons unknown, PCX files swap RED and BLUE color components

    pDst = dhdr.clrma;
    pSrc = (PBYTE) pbmi->bmiColors;
    if (bpp == 4) {
	for (i = (1 << 4); i; --i) {
	    *pDst++ = pSrc[2];		// swap RED and BLUE components
	    *pDst++ = pSrc[1];
	    *pDst++ = pSrc[0];		// swap RED and BLUE components
	    pSrc += 4;
	}
    }

    // Write the PCX header

    _lwrite(hf, (LPSTR) &dhdr, sizeof(DHDR));

    if ((pBuf = (PBYTE) LocalAlloc(LMEM_FIXED, 5 * dhdr.bplin)) == NULL) {
	goto Error;
    }

    if ((pbFile = (PBYTE) LocalAlloc(LMEM_FIXED,
	    CB_OUTPUT_BUFFER)) == NULL) {
	goto Error;
    }

    for (i = 0; i <= (int) pbmi->bmiHeader.biHeight; i++) {

	GetDIBits(hdcMemory, hbmp,
	    (WORD) (pbmi->bmiHeader.biHeight - 1) - i,
	    1, (LPSTR) pBuf, pbmi, DIB_RGB_COLORS);

	if (!PackBuff(pBuf, hf)) {
	    break;
	}
    }

Error:
    if (pBuf != NULL)
	LocalFree((HLOCAL) pBuf);
    if (pFileBuff != NULL)
	LocalFree((HLOCAL) pFileBuff);
    if (pbFile != NULL) {
	LocalFree((HLOCAL) pbFile);
	pbFile = NULL;
    }

    _lclose(hf);
}

/***************************************************************************

    FUNCTION:	PackBuff

    PURPOSE:	Compress the bits as they are sent to the file

    RETURNS:

    COMMENTS:
	There is no checking for overflow of the output buffer. Since we
	are doing a scan line at a time, the CB_OUTPUT_BUFFER size should
	be more then sufficient for any possible scan line.

	Unlike the original PaintBrush source, this version only allows
	one file plane.

    MODIFICATION DATES:
	10-Jul-1991 [ralphw]

***************************************************************************/

static BOOL _pascal NEAR PackBuff(PBYTE pBuf, int hf)
{
    PBYTE pEndBuf, pOutPos;
    BYTE runChar, runCount;

    pOutPos = pbFile;
    pEndBuf = pBuf + cbScanLine;

    for (runCount = 1, runChar = *pBuf++; pBuf <= pEndBuf;
	    pBuf++) {
	if (pBuf != pEndBuf && *pBuf == runChar
		&& runCount < MAXcount)
	    runCount++;
	else if (*pBuf != runChar && runCount < MINcount
		 && (runChar & ESCbits) != (BYTE) ESCbits) {

	    while (runCount--)
		*pOutPos++ = runChar;

	    runCount = 1;
	    runChar = *pBuf;
	}
	else {
	    runCount |= ESCbits;

	    *pOutPos++ = runCount;
	    *pOutPos++ = runChar;

	    runCount = 1;
	    runChar = *pBuf;
	}
    }

    if (pOutPos > pbFile) {
	if (_lwrite(hf, pbFile, pOutPos - pbFile) !=
		(WORD) (pOutPos - pbFile))
	    return FALSE;
    }
    return TRUE;
}

#endif
