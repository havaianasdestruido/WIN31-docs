//---------------------------------------------------------------------------------
// File: DJFont.c
//
// Segment: DJFONT
//
//  These functions deal with DeskJet family font permutations.
//  and external cartridges. The interface routines are:
//	DJ_PermutateSoftFont();
//	DJ_PermutateResFont();
//
// Created: 04/01/91	by Zhanbing Wu (ZhanW)
//
//-------------------------------------------------------------------------------

#include "generic.h"
#include "djfont.h"

#define     DESKJET_FONT

#ifdef DESKJET_FONT
DSMAP gPermOpts[MAX_PERMS] = {
    {0, 			 {NORMAL_SIZE, NORMAL_SIZE, NORMAL_FACE}},
    {DOUBLE_PITCH,		 {HALF_SIZE,   NORMAL_SIZE, NORMAL_FACE}},
    {HALF_PITCH,		 {DOUBLE_SIZE, NORMAL_SIZE, NORMAL_FACE}},
    {HALF_HEIGHT ,		 {NORMAL_SIZE, HALF_SIZE,   NORMAL_FACE}},
    {HALF_PITCH | HALF_HEIGHT,	 {DOUBLE_SIZE, HALF_SIZE,   NORMAL_FACE}},
    {DOUBLE_PITCH | HALF_HEIGHT, {HALF_SIZE,   HALF_SIZE,   NORMAL_FACE}},
    {MAKE_BOLD, 		 {NORMAL_SIZE, NORMAL_SIZE, BOLD_FACE}},
    {DOUBLE_PITCH | MAKE_BOLD,	 {HALF_SIZE,   NORMAL_SIZE, BOLD_FACE}},
    {HALF_PITCH | MAKE_BOLD,	 {DOUBLE_SIZE, NORMAL_SIZE, BOLD_FACE}},
    {HALF_HEIGHT | MAKE_BOLD,	 {NORMAL_SIZE, HALF_SIZE,   BOLD_FACE}},
    {DOUBLE_PITCH | HALF_HEIGHT | MAKE_BOLD, {HALF_SIZE,   HALF_SIZE, BOLD_FACE}},
    {HALF_PITCH | HALF_HEIGHT | MAKE_BOLD,   {DOUBLE_SIZE, HALF_SIZE, BOLD_FACE}}
    };

//-------------------------------*DJ_PermutateResFont*------------------------------
// Action: permutate DeskJet fonts based on the given base resource font.
//	We assume all permutations are possible.
//	Note that the base font does NOT have a complete selection escape
//	yet.
//
// Return: total # of fonts derived (incl. the base font).
//
//-----------------------------------------------------------------------------

short FAR PASCAL DJ_PermutateResFont(lpdv, lpfm)
LPDV	    lpdv;
LPFONTMAP   lpfm;	    // pointer to the FONTMAP entry of the base font.
{
    LPFONTMAP	lpBaseFM;
    int 	count = 0;
    char	szEscPrefix[MAX_STRING_LENGTH];
    char	szFaceName[MAX_STRING_LENGTH];
    WORD	wPermFlags;
    int 	i;
    LPCD	lpcd;

    lpBaseFM = lpfm;
    if (lpBaseFM->iFontType != RES_FONT)
	return count;

    // get possible permutations
    wPermFlags = *((LPWORD)&lpBaseFM->u);

    if (!wPermFlags)
	// take the base font as it is.
	return 1;

    // extract the escape string prefix (symbol set, typeface, and italic)
    // from the base font's command descriptor which is already on the heap.
    if (lpBaseFM->oSelect == NOOCD)
	return count;
    lpcd = (LPCD) (GlobalLock(lpdv->hpCmd.hHeap) + lpBaseFM->oSelect);
    Copy((LPSTR)szEscPrefix, (LPSTR)lpcd->rgchCmd, lpcd->wLength);
    szEscPrefix[lpcd->wLength] = '\0';
    GlobalUnlock(lpdv->hpCmd.hHeap);

    if (!GlobalGetAtomName(lpBaseFM->aFaceName, (LPSTR)szFaceName, sizeof(szFaceName)))
	return count;
    GlobalDeleteAtom(lpBaseFM->aFaceName);

    // get info on pitch, point size, italic and bold from TEXTMETRIC
    // and compose the escape for the all duplicated fonts.
    for (i = 0; i < MAX_PERMS; i++)
	if ((gPermOpts[i].wPerm & wPermFlags) == gPermOpts[i].wPerm)
	    if (DJ_DuplicateFont(lpdv, lpBaseFM, lpfm, (LPSTR)szFaceName,
		    (LPSTR)szEscPrefix, (LPSTR)&gPermOpts[i].ds, count, wPermFlags))
		{
		lpfm++;
		count++;
		}
    return count;
}

//-------------------------------*DJ_PermutateSoftFont*------------------------------
// Action: permutate DeskJet fonts based on the given base SOFT font.
//	Hints for permutation are in the font descriptor which is at the
//	beginning of the download file.
//	Note that the base font does not have the selection escape yet.
//
// Return: total # of fonts derived (incl. the base font).
//
//-----------------------------------------------------------------------------

short FAR PASCAL DJ_PermutateSoftFont(lpdv, lpfm, lpDLFileName)
LPDV	    lpdv;
LPFONTMAP   lpfm;	    // pointer to the FONTMAP entry of the base font.
LPSTR	    lpDLFileName;   // download file name
{
    LPFONTMAP	lpBaseFM;
    int 	count = 0;
    char	szFaceName[MAX_STRING_LENGTH];
    char	szEscPrefix[MAX_FILE_PATHNAME];
    int 	hDLFile;
    WORD	wPermFlags;
    int 	i;

    lpBaseFM = lpfm;
    if (lpBaseFM->iFontType != SOFT_FONT)
	return count;

    if (!GlobalGetAtomName(lpBaseFM->aFaceName, (LPSTR)szFaceName, sizeof(szFaceName)))
	return count;
    GlobalDeleteAtom(lpBaseFM->aFaceName);

    // read the download file header to extract the permutation info.
    if (!lpDLFileName ||
	(hDLFile = _lopen(lpDLFileName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
	return 0;

    // skip to the beginning of the font descriptor and extract the
    // symbol set value and the typeface number. Also, the permutation
    // flag.
    wPermFlags = DJ_GetPermInfo(hDLFile, (LPSTR)szEscPrefix);

    // get info on pitch, point size, italic and bold from TEXTMETRIC
    // and compose the escape for the base font and duplicate fonts.
    // Note that the font installer doesn't construct the selection escape.

    for (i = 0; i < MAX_PERMS; i++)
	if ((gPermOpts[i].wPerm & wPermFlags) == gPermOpts[i].wPerm)
	    if (DJ_DuplicateFont(lpdv, lpBaseFM, lpfm, (LPSTR)szFaceName,
		    (LPSTR)szEscPrefix, (LPSTR)&gPermOpts[i].ds, count, wPermFlags))
		{
		lpfm++;
		count++;
		}

    _lclose(hDLFile);
    return count;
}

//-------------------------*DJ_DuplicateFont*-----------------------------------
// Action: make a duplicate copy of the base font with the requested changes.
//
// Side Effect: the new selection escape is copied to lpdv->hpCmd.
// Return:  TRUE if the duplication is successful. Otherwise, return FALSE.
//-----------------------------------------------------------------------------

BOOL NEAR PASCAL DJ_DuplicateFont(lpdv, lpBase, lpNew, lpFacePrefix, lpEscPrefix,
			       lpIn, index, wBoldFlags)
LPDV	    lpdv;
LPFONTMAP   lpBase, lpNew;
LPSTR	    lpFacePrefix, lpEscPrefix;
LPSTR	    lpIn;
int	    index;		    // index relative to the base font.
WORD	    wBoldFlags;
{
    LPTEXTMETRIC    lptm;
    LPDUPSTRUCT     lpds = (LPDUPSTRUCT)lpIn;
    LPDUPSTRUCT     lpDupStruct = NULL;
    char    szFaceName[MAX_STRING_LENGTH];
    int     mul = 1;
    int     div = 1;
    char    szEscStr[MAX_STRING_LENGTH];
    int     i, size;
    LPCD    lpcd;
    int     pitch100 = 0;
    char    szPitchStr[8];
    int     pitchLen = 0;

    //.......................................................................
    // Check the requested variation is legal.
    //.......................................................................
    if (lpBase->tm.tmPitchAndFamily & 0x01)
	// half-pitch must be in conjunction with half-height. No double.
	if (lpds->width != lpds->height || lpds->width == DOUBLE_SIZE)
	    return FALSE;
    if (lpBase->tm.tmWeight == FW_BOLD)
	// cannot further enbolden
	if (lpds->face == BOLD_FACE)
	    return FALSE;
#if 0	// assume info from PFM or download file is correct.
    // for the special 17cpi Courier font (ID = 1), do not change the width
    // any more because it's derived from the base 10cpi font. But do apply
    // half-height and enboldening transformation. For other real BASE 17cpi
    // font, apply all permutations possible.
    if (lpBase->rcID == 1 && lpds->width != NORMAL_SIZE)
	return FALSE;
#endif

    // have confirmed that the requested duplication is legal.
    if (lpNew != lpBase)
	{
	Copy((LPSTR)lpNew, (LPSTR)lpBase, sizeof(FONTMAP));
	// mark that this is a duplicated font.
	lpNew->rcID = - index;
	// steal the 4 WORD's of the union field for duplication info.
	lpDupStruct = (LPDUPSTRUCT)((LPSTR)lpNew + sizeof(lpNew->iFontType)
				    + sizeof(lpNew->rcID));
	}

    // calculate the pitch, including 2 decimal digits after the period.
    // Using round-off instead of truncating.
    if (!(lpBase->tm.tmPitchAndFamily & 0x01))
	pitch100 = MulDiv(lpBase->tm.tmDigitizedAspectX, 100,
			  lpBase->tm.tmAveCharWidth);

    //.......................................................................
    // Scale the font metrics: width, height, weight.
    //.......................................................................
    lptm = (LPTEXTMETRIC)&lpNew->tm;

    // width:
    if (lpds->width == HALF_SIZE)
	div = 2;
    else if (lpds->width == DOUBLE_SIZE)
	mul = 2;
    lptm->tmAveCharWidth = MulDiv(lptm->tmAveCharWidth, mul, div);
    lptm->tmMaxCharWidth = MulDiv(lptm->tmMaxCharWidth, mul, div);

    pitch100 = MulDiv(pitch100, div,  mul);
    // convert it into a string, including the decimal point.
    pitchLen = ConvertFontSizeToStr(pitch100, (LPSTR)szPitchStr);

    // height:
    mul = div = 1;
    if (lpds->height == HALF_SIZE)
	div = 2;
    else if (lpds->height == DOUBLE_SIZE)
	mul = 2;
    lptm->tmHeight	    = MulDiv(lptm->tmHeight, mul, div);
    lptm->tmAscent	    = MulDiv(lptm->tmAscent, mul, div);
    lptm->tmDescent	    = lptm->tmHeight - lptm->tmAscent;
    lptm->tmExternalLeading = MulDiv(lptm->tmExternalLeading, mul, div);
    lptm->tmInternalLeading = MulDiv(lptm->tmInternalLeading, mul, div);

    // face:
    if (lpds->face == BOLD_FACE)
	lptm->tmWeight = FW_BOLD;

    //.......................................................................
    // Append the pitch to compose the face name and atomize it, if fix-pitch
    //.......................................................................
    lstrcpy((LPSTR)szFaceName, lpFacePrefix);
    if (pitch100)
	{
	// fix-pitch font
	i = lstrlen(szFaceName);
	szFaceName[i++] = ' ';
	Copy((LPSTR)&szFaceName[i], (LPSTR)szPitchStr, pitchLen);
	i += pitchLen;
	lstrcpy(&szFaceName[i], " Pitch");
	lpNew->sFontSize += lstrlen(szFaceName) + 1;
	}
    if (!(lpNew->aFaceName = GlobalAddAtom(szFaceName)))
	return FALSE;

    //.......................................................................
    // Compose the selection escape and copy it to lpdv->hpCmd.
    // Append info on: pitch, point-size, weight
    //.......................................................................
    lstrcpy((LPSTR)szEscStr, lpEscPrefix);
    i = lstrlen(szEscStr);
    szEscStr[i++] = pitch100 ? '0' : '1';
    szEscStr[i++] = 'p';
    if (pitch100)
	{
	Copy((LPSTR)&szEscStr[i], (LPSTR)szPitchStr, pitchLen);
	i += pitchLen;
	szEscStr[i++] = 'h';
	}
    // make point size to be multiples of 0.25. First multiply by 100.
    size = (lptm->tmHeight - lptm->tmInternalLeading) *
				       (7200 / lptm->tmDigitizedAspectY);
    i += ConvertFontSizeToStr(25 * MulDiv(size, 1, 25), &szEscStr[i]);
    szEscStr[i++] = 'v';

    szEscStr[i++] = lptm->tmWeight == FW_BOLD ? '3' : '0';
    szEscStr[i++] = 'B';
    szEscStr[i] = '\0';

    // make a command descriptor.
    size = i + sizeof(CD) - 2;
    lpNew->oSelect = HeapAlloc((LPHEAP) &lpdv->hpCmd, size);
    lpcd = (LPCD)(GlobalLock(lpdv->hpCmd.hHeap) + lpNew->oSelect);
    lpcd->fType = 0;
    lpcd->sCount = 0;
    lpcd->wLength = i;
    Copy((LPSTR)lpcd->rgchCmd, (LPSTR)szEscStr, i);
    GlobalUnlock(lpdv->hpCmd.hHeap);
    lpNew->oUnSelect = NOOCD;

    // remember the duplication info so later we can retrieve FONTINFO.
    if (lpDupStruct)
	{
	if (lpds->face == BOLD_FACE)
	    {
	    if (lpds->height == NORMAL_SIZE)
		lpNew->bAddBold = (wBoldFlags & BASE_BOLD_MASK) >> BASE_BOLD_SHIFT;
	    else
		lpNew->bAddBold = (wBoldFlags & HALF_BOLD_MASK) >> HALF_BOLD_SHIFT;
	    }
	Copy((LPSTR)lpDupStruct, lpIn, sizeof(DUPSTRUCT));
	}
    return TRUE;
}

//-----------------------------*ReadNum*-------------------------------------
//  Action: read an integer from the given file.
//	Adapted from the HP/PCL soft font installer.
//
// Return: the next character following the integer.
//----------------------------------------------------------------------------

BYTE NEAR PASCAL ReadNum(hFile, lpNum)
int   hFile;
LPINT lpNum;
{
    BYTE ch;

    *lpNum = 0;

    // DBCS Alert!!! this piece of code may need to be changed. It seems
    // that we have to read from the file one byte at a time so we don't
    // advance the file pointer too much.

    while (_lread(hFile,(LPSTR)&ch,1) > 0 && ch >= '0' && ch <= '9')
	{
	*lpNum *= 10;
	*lpNum += (int)ch - (int)'0';
	}

    if (*lpNum == 0)
	ch = '\0';

    return (ch);
}

//------------------------*DJ_GetPermInfo*-----------------------------------
// Action: extract permutation options and the other information (italic?
//	symbol set, typeface) from the DeskJet family soft font download
//	file.
// Return:  the permutation flags.
//----------------------------------------------------------------------------

WORD NEAR PASCAL DJ_GetPermInfo(hDLFile, lpEsc)
int	hDLFile;	// handle to the download file
LPSTR	lpEsc;		// return: partial selection escape (prefix)
{
    WORD    wPermFlags = 0;
    char    esc, tmpc, ch;
    int     num, rem, length;
    long    lnum;
    char    buf[MAX_HEADER];
    LPFD    lpfd;
    char    tmpbuf[7];
    LPSTR lptmpbuf;
    int   i;

    // DBCS Alert!!! this piece of code may need to be changed. It seems
    // that we have to read from the file one byte at a time so we don't
    // advance the file pointer too much.

    // search for the font descriptor escape sequence.
    while (_lread(hDLFile, (LPSTR)&esc, 1) > 0)
	if (esc == '\033' &&
	    _lread(hDLFile, (LPSTR)&ch, 1) > 0 && ch == ')' &&
	    _lread(hDLFile, (LPSTR)&tmpc, 1) > 0 && tmpc == 's' &&
	    (tmpc = ReadNum(hDLFile, (LPINT)&num)) && tmpc == 'W')
	    {
	    // found the escape for defining a font header.
	    _lread(hDLFile, (LPSTR)buf, (num > MAX_HEADER ? MAX_HEADER : num));
	    lpfd = (LPFD)buf;

	    //	Setup the algorithmic flags for use in algFonts
	    if (!lpfd->no_half_pitch)
		wPermFlags |= HALF_PITCH;
	    if (!lpfd->no_double_pitch)
		wPermFlags |= DOUBLE_PITCH;
	    if (!lpfd->no_half_height)
		wPermFlags |= HALF_HEIGHT;
	    if (!lpfd->no_bold)
		wPermFlags |= MAKE_BOLD;
	    // set up enboldening width change
	    if (lpfd->bold_method)
		wPermFlags |= (BASE_BOLD_ADD_2 | HALF_BOLD_ADD_2);
	    else
		wPermFlags |= (BASE_BOLD_ADD_1 | HALF_BOLD_ADD_1);

	    // construct the font selection prefix including: the symbol
	    // set, italic, and typeface. Ex. "\033(8U\0330s4t"
	    i = 0;
	    lpEsc[i++] = '\033';
	    lpEsc[i++] = '(';
	    switch (swab(lpfd->symbol_set))
		{
		case (0*32)+'N'-64:  /* ECMA-94 */
		case 529:	     /* DeskJet8 */
		    lpEsc[i++] = '0';
		    lpEsc[i++] = 'N';
		    break;
		default:
		    /*	compute escape sequence value field.  See PCL
		     *	Implementor's Guide for formula.
		     */
		    num = swab(lpfd->symbol_set) / 32;
		    lptmpbuf = tmpbuf;
		    length = itoa(lptmpbuf, num);
		    switch (length)
			{
			case 1:
			    lpEsc[i++] = ' ';
			    lpEsc[i++] = tmpbuf[0];
			    break;
			case 2:
			    lpEsc[i++] = tmpbuf[0];
			    lpEsc[i++] = tmpbuf[1];
			    break;
			default:
			    /*	This should never happen, the escape sequence value
			     *	field should never be greater than 2 digits.
			     *	Default to ECMA-94
			     */
			    lpEsc[i++] = '0';
			    break;
			}
		     //  Compute the escape sequence termination character
		    rem = swab(lpfd->symbol_set) % 32;
		    if (length > 2)
			lpEsc[i++] = 'N';
		    else
			lpEsc[i++] = (char)(64 + rem);
		    break;
		}   // switch ...

	    // append italic attribute etc.
	    lpEsc[i++] = '\033';
	    lpEsc[i++] = '(';
	    lpEsc[i++] = 's';
	    lpEsc[i++] = lpfd->style == 1 ? '1': '0';
	    lpEsc[i++] = 's';

	    // determine typeface.
	    i += itoa((LPSTR)&lpEsc[i], (int)lpfd->typeface);
	    lpEsc[i++] = 't';
	    lpEsc[i] = '\0';

	    // jump out of the while loop.
	    break;
	    }	// if esc == '\033'...

    return wPermFlags;
}

//--------------------------------*ConvertFontSizeToStr*------------------------
// Action: Convert the given font size, pitch or point size which has been
//	multiplied by 100, into the corresponding ASCII string and insert
//	the decimal point in the string if needed. There should be no
//	trailing zeros. If the fractional part is zero, do not insert
//	the decimal point either. For example: 1000 ==> "10",
//	950 ==> "9.5", and 475 ==> "4.75".
//	Return the length of the final string (not counting the null terminator).
//-----------------------------------------------------------------------------

short NEAR PASCAL ConvertFontSizeToStr(size, lpStr)
short	size;
LPSTR	lpStr;
{
    short count;

    if (size % 100 == 0)
	count = itoa(lpStr, size / 100);
    else if (size % 10 == 0)
	{
	count = itoa(lpStr, size / 10);
	lpStr[count] = lpStr[count - 1];
	lpStr[count - 1] = '.';
	lpStr[++count]	 = '\0';
	}
    else
	{
	count = itoa(lpStr, size);
	lpStr[count]	 = lpStr[count - 1];
	lpStr[count - 1] = lpStr[count - 2];
	lpStr[count - 2] = '.';
	lpStr[++count]	 = '\0';
	}
    return count;
}

#endif	// DESKJET_FONT
