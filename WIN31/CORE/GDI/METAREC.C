//!!! Need to distinguish HRGN's from other handles
//!!! since they reside in a different segment
//!!! see assignments below like
//!!!
//!!!		pObject = (ILOBJHEAD *) LMHtoP(hObject);
//!!!
//!!! Need to call a subroutine that returns the write pointer and the
//!!! right object type.

#if 0
/*******************  START OF SOURCE FILE SPECIFICATION  ********************/
#ifdef COMMENT	HEADER

SOURCE FILE NAME:   metarec.c

DESCRIPTIVE NAME:   Metafile Recorder

FUNCTION:   Records GDI functions in memory and disk metafiles.

ENTRY POINTS:	RecordParms
		AttemptWrite
		MarkMetaFile
		RecordOther
		RecordObject
		ProbeSize
		AddToTable
		CreateMetaFile
		CloseMetaFile
		CopyMetaFile
		GetMetaFileBits
		SetMetaFileBits
		SetMetaFileBitsBetter

#endif
/*******************   END OF SOURCE FILE SPECIFICATION   ********************/
#endif

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gdixform.inc"
#include    "gditype.inc"
#include    "gdiobj.inc"
#include    "gdistock.inc"
#include    "gdiinfo.inc"
#include    "gdilfont.inc"
#include    "gdipfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdirgn.inc"
#include    "gdipal.inc"
#include    "gdi.h"
#include    "gdiio.inc"
#include    "gdiesc.inc"
#include    "gdimeta.inc"
#include    "gdimetas.inc"
typedef	     HANDLE HMODULE ;
typedef	     HANDLE HWND ;
#include    "drivinit.h"

#define SP_OUTOFDISK	(-4)    /* simply no disk to spool */


VOID API LogError(WORD err, VOID FAR* lpInfo);
WORD NEAR	 AddToTable(HANDLE hMF, HANDLE hObject, WORD FAR *position,
			BOOL bRealAdd);
HANDLE NEAR	 AllocateSpaceForDIB (IPBITMAP FAR *, BYTE FAR *, WORD FAR *,
			DWORD FAR *);
HANDLE FAR	 AllocBuffer(WORD FAR *);
DWORD FAR PASCAL AltMoveTo(HDC,short,short);
BOOL NEAR	 AttemptWrite(HANDLE, WORD, DWORD, BYTE huge *);
BOOL NEAR	 CopyFile(LPSTR lpSFilename, LPSTR lpDFilename);
LPMETARECORD FAR PASCAL DIIA(LPMETARECORD);
char FAR	 *FakePtrAdd(WORD FAR *, DWORD);
HANDLE FAR PASCAL farGDIFixedAlloc(short);
HANDLE FAR PASCAL farGDIGlobalReAlloc(HANDLE, DWORD);
HANDLE FAR PASCAL farGDIGlobalAlloc(DWORD);
HANDLE FAR PASCAL farGDILocalAlloc(short);
BOOL FAR PASCAL	 farLPtoSP(HDC,LPPOINT,short);
HANDLE FAR	 GetPMetaFile(HANDLE);
LPMETARECORD FAR GetEvent(LPMETAFILE, LPMETARECORD, BOOL);
DWORD FAR PASCAL GlobalHandle(WORD);
HANDLE API	 ICopyMetaFile(REGISTER HANDLE hSrcMF, LPSTR lpFileName);
int API		 IGetDIBits(HDC hDC, HBITMAP hBitmap, WORD nStartScan,
			    WORD nNumScans, LPSTR lpBits,
			    LPBITMAPINFO lpBitmapInfo, WORD wUsage);
WORD FAR	 *InitializeDIBHeader (LPBITMAPINFOHEADER, IPBITMAP FAR *,
				BYTE, WORD);
BOOL FAR PASCAL	 IsValidMetaFile(HANDLE);
char FAR	 *LongPtrAdd(WORD FAR *, DWORD);
WORD NEAR	 MakeLogPalette(HANDLE hMF, ILPALETTE *pPalette, WORD magic);
void NEAR	 MarkMetaFile(HANDLE hMF);
HANDLE NEAR	 ProbeSize(REGISTER PMETARECORDER pMF, DWORD length);
BOOL FAR	 RecordParms(HDC hDC, WORD magic, DWORD count,
			     WORD FAR *lpParm);
WORD NEAR	 RecordObject(HANDLE hMF, WORD magic, WORD count,
				WORD FAR *lpParm);
void FAR	 UnlistObjects(HANDLE hMF);

extern DWORD  diskAvail;
extern HANDLE  hStaticBitmap;
METACACHE MetaCache = { 0, 0, 0, 0 };

/****************************************************************************
*									    *
*   Routine: RecordParms						    *
*									    *
*   Parameters: 1.hMF handle to a metafile header.			    *
*		2.The magic number of the function being recorded.	    *
*		3.The number of parmmeter of the function (size of lpParm   *
*		    in words)						    *
*		4.A long pointer to parameters stored in reverse order	    *
*									    *
****************************************************************************/

BOOL FAR RecordParms(HDC hDC, WORD magic, DWORD count, WORD FAR *lpParm)
{
    BOOL			sts = FALSE;
    DWORD			i;
    DWORD			length;
    WORD huge			*lpSpace; 
    WORD huge			*lpHugeParm; 
    WORD			FAR *lpCache;
    HANDLE			hSpace;
    WORD			fileNumber;
    METARECORD			recPair;
    HANDLE			hMF;
    REGISTER PMETARECORDER	pMF;

    lpHugeParm = (WORD huge *)lpParm; 

    if ((hMF = GetPMetaFile(hDC))) {
	pMF = (PMETARECORDER) LMHtoP(hMF);
	if (!(pMF->recFlags & METAFILEFAILURE)) {
	    if (pMF->recordHeader.mtType == MEMORYMETAFILE) {
		if (hSpace = ProbeSize(pMF, length = count + RECHDRSIZE / 2)) {
		    lpSpace = (WORD huge *) GDIGLOBALLOCK(hSpace);


		    lpSpace = (WORD huge *) ((LPMETADATA) lpSpace)->metaDataStuff;
		    lpSpace = (WORD huge *) FakePtrAdd(((WORD FAR *) lpSpace),
		    				      pMF->recFilePosition << 1);

		/* write length out at a pair of words because we
		** are not DWORD aligned, so we can't use "DWORD huge *"
		*/
		    *lpSpace++ = LWORD(length);
		    *lpSpace++ = HWORD(length);

		    *lpSpace++ = magic;
		    for (i = 0; i < count; ++i)
			*lpSpace++ = *lpHugeParm++;
		    pMF->recFilePosition += length;
		    GDIGLOBALUNLOCK(hSpace);
		}
		else {
		    MarkMetaFile(hMF);
		    return FALSE;
		}
	    }
	    else if (pMF->recordHeader.mtType == DISKMETAFILE) {

		length = count + RECHDRSIZE / 2;
		if (pMF->recFileBuffer.fFixedDisk)
		    fileNumber = pMF->recFileNumber;
		else {
		    if ((fileNumber = 
		    		OpenFile((LPSTR)pMF->recFileBuffer.szPathName, 
		    			 (LPOFSTRUCT)&(pMF->recFileBuffer), 
		    			 OF_PROMPT|OF_REOPEN|READ_WRITE)) 
				== -1) {
			MarkMetaFile(hMF);
			return FALSE;
		    }
		    _llseek(fileNumber, (LONG) 0, 2);
		}

	    	if (hMF == MetaCache.hMF) 
		{
		    lpCache = (WORD FAR *) GDIGLOBALLOCK(MetaCache.hCache);
		    if (length + MetaCache.wCachePos >= MetaCache.wCacheSize) 
		    {
			if (!AttemptWrite(hDC, 
					  fileNumber, 
					  (DWORD)(MetaCache.wCachePos << 1), 
					  (BYTE huge *) lpCache)) 
			{
			    MarkMetaFile(hMF);
			    GDIGLOBALUNLOCK(MetaCache.hCache);
			    return FALSE;
			}
			MetaCache.wCachePos = 0;

			if (length >= MetaCache.wCacheSize) {
			    GDIGLOBALUNLOCK(MetaCache.hCache);
		    	    goto NOCACHE;
			}
		    }

		    lpCache += MetaCache.wCachePos;

		    *((DWORD FAR *) lpCache)++ = (DWORD) length;
		    *lpCache++ = magic;

		    for (i = 0; i < count; ++i)
		    	*lpCache++ = *lpParm++;

		    MetaCache.wCachePos += length;
		    GDIGLOBALUNLOCK(MetaCache.hCache);
		}
		else {
NOCACHE:;
		    recPair.rdSize = (DWORD) length;
		    recPair.rdFunction = magic;
		    if (!AttemptWrite(hDC, 
		    			fileNumber, 
					(DWORD)RECHDRSIZE, 
		    			(BYTE huge *) &recPair)) 
		    {
			MarkMetaFile(hMF);
			return FALSE;
		    }
		    if (count) {
		        if (!AttemptWrite(hDC, 
					    fileNumber, 
					    (DWORD)(count * sizeof(WORD)), 
					    (BYTE huge *) lpParm)) 
			{
			    MarkMetaFile(hMF);
			    return FALSE;
		        }
		    }
		}
		if (!(pMF->recFileBuffer.fFixedDisk))
		    _lclose(fileNumber);
	    }
	}

	if (pMF->recordHeader.mtMaxRecord < length)
	    pMF->recordHeader.mtMaxRecord = length;

	pMF->recordHeader.mtSize += length;
	sts = TRUE;
    }
    return(sts);
}


BOOL NEAR AttemptWrite(hDC, fileNumber, dwBytes, lpParm)
HANDLE		hDC;
DWORD		dwBytes;
WORD		fileNumber;
BYTE huge	*lpParm;
{
    BOOL    sts = FALSE;
    BOOL    bRealDC;
    WORD    iShort, iWritten;
    DCTYPE  *pDC;
    WORD    iBytes;

    while(dwBytes > 0) {
        iBytes = (dwBytes > MAXFILECHUNK ? MAXFILECHUNK : (WORD) dwBytes);
	if ((iWritten = _lwrite(fileNumber, (FARP)lpParm, iBytes)) != iBytes) 
	{
	    iShort = iBytes - iWritten;
	    lpParm +=  iWritten;
	    pDC = (DCTYPE *) LMHtoP(hDC);
	    bRealDC = (RealObjType(pDC->SayWhatBro.ilObjType) < OBJ_METAFILE);
	    if (bRealDC && pDC->lpPrintProc && diskAvail >= (DWORD) iShort) { 
		while ((*pDC->lpPrintProc)(hDC, SP_OUTOFDISK) == TRUE)
		    if (!diskAvail)
			return _lwrite(fileNumber, (FARP)lpParm, iShort)
					== iShort;
	    }
	    else return FALSE;
	}
	dwBytes -= iBytes; 			// How many bytes are left?
	lpParm +=  iWritten;
    }
    return TRUE;
}

void NEAR MarkMetaFile(HANDLE hMF)
{
    REGISTER PMETARECORDER	pMF;

    pMF = (PMETARECORDER) LMHtoP(hMF);
    pMF->recFlags |= METAFILEFAILURE;
    if (pMF->hObjectTable)
    {
	UnlistObjects(hMF);
	LocalFree((HANDLE) pMF->hObjectTable);
    }

    if (pMF->recordHeader.mtType == MEMORYMETAFILE) {
	if (pMF->hMetaData)
	    GlobalFree(pMF->hMetaData);
    }
    else if (pMF->recordHeader.mtType == DISKMETAFILE) {
	if (pMF->recFileBuffer.fFixedDisk)
	    _lclose(pMF->recFileNumber);

	OpenFile((LPSTR) pMF->recFileBuffer.szPathName, 
		 (LPOFSTRUCT) &(pMF->recFileBuffer),
		 OF_PROMPT|OF_DELETE);
    }
}


WORD NEAR MakeLogPalette(HANDLE hMF, ILPALETTE *pPalette, WORD magic)
{
    WORD i;
    WORD sts = 0xFFFF;
    HANDLE hSpace;
    WORD	spacesize;
    WORD FAR * lpSpace;
    WORD FAR * lpHolder;
    PALETTEENTRY FAR * lpColors;
    PALETTEHEADER FAR * lpPalette;

    lpPalette = (PALETTEHEADER FAR *) GDIGLOBALLOCK(pPalette->ilphPal);

    /* NOTE: PALETTEINFO includes one PALETTECOLOR structure. We will thus
       add in the size for phNumEntries - 1 structures to the size of the
       header.
       -amitc- 10/9/91. */
    spacesize = sizeof(PALETTEINFO) + 
    	((lpPalette->phNumEntries - 1) * sizeof(PALETTECOLOR));

    if (hSpace = farGDIGlobalAlloc(spacesize)) {
    	lpHolder = lpSpace = (WORD FAR *)GDIGLOBALLOCK(hSpace);
	i = ((PALETTEINFO FAR *)lpSpace)->piNumEntries = lpPalette->phNumEntries;
	lpSpace = (WORD FAR *)(((PALETTEINFO FAR *)lpSpace)->piColors);
	lpColors = lpPalette->phColors;
	for (; i > 0 ; i--) {
	    *((PALETTECOLOR FAR *)lpSpace)++ = lpColors->peColor;
	    lpColors++;
	}

/********
assuming

   piVersion at 0
   piNumEntries at 2
   piColors at 4
**********/

	if (magic == (METACREATEPALETTE & 255)) {
	    ((PALETTEINFO FAR *)lpHolder)->piVersion = 0x300;
	    magic = METACREATEPALETTE;
	}
	else if (magic == (METASETPALENTRIES & 255)) {
	    lpHolder[0] = 0;		// "starting index"
	    magic = METASETPALENTRIES;
	}
	sts = RecordParms(hMF, magic, (DWORD)spacesize >> 1, lpHolder);

    	GDIGLOBALUNLOCK(hSpace);
    	GlobalFree(hSpace);
    }
    GDIGLOBALUNLOCK(pPalette->ilphPal);
    return sts;
}

/****************************************************************************
*									    *
*   Routine: RecordOther, records parmmters for certain "hard functions"    *
*									    *
*   Parameters: 1. hMF handle to a metafile header.			    *
*		2. The magic number of the function being recorded.	    *
*		3. The number of parmmeter of the function (size of lpParm  *
*		   in words)						    *
*		4. A long pointer to parameters stored in reverse order	    *
*									    *
****************************************************************************/

FAR RecordOther(HANDLE hMF, WORD magic, WORD count, WORD FAR *lpParm)
{
	PMETARECORDER	pMF;
	WORD		buffer[4];
	WORD		i, sts = FALSE;
	WORD		iChar;
	WORD		position;
	HANDLE		hSpace = NULL;
	WORD		iWords;
	WORD FAR	*lpSpace;
	WORD FAR	*lpTemp;

    if (hMF = GetPMetaFile(hMF)) {
	pMF = (PMETARECORDER) LMHtoP(hMF);
	if (!(pMF->recFlags & METAFILEFAILURE)) {

	switch (magic & 255) {
	    case (METAPAINTREGION & 255):
	    case (METAFILLREGION & 255):
	    case (METAINVERTREGION & 255):
	    case (METAFRAMEREGION & 255):
		buffer[0] = RecordObject(hMF, magic, count, (WORD FAR *)&(lpParm[count-1]));
		if (count > 1)		// Then there's a brush
		    buffer[1] = RecordObject(hMF, magic, count, (WORD FAR *)&(lpParm[count-2]));
		if (count > 2) {	// Then there are extents
		    buffer[2] = lpParm[0];
		    buffer[3] = lpParm[1];
		}
		sts = RecordParms(hMF, magic, (DWORD)count, (WORD FAR *)buffer);
		break;

	    case (METALINETO & 255):
		if (RealObjType(((DCTYPE *) LMHtoP(hMF))->SayWhatBro.ilObjType)
        		== OBJ_METADC)
		    AltMoveTo(hMF,lpParm[1], lpParm[0]);

		sts = RecordParms(hMF, magic, (DWORD)count, (WORD FAR *) lpParm);
		break;

	    case (METAESCAPE & 255):
		// record function number
	      {
		WORD		iBytes, count;
		LPSTR pSpace;
		LPSTR pTemp;
		LPSTR		lpInData;
		LPEXTTEXTDATA	lpTextData;
		WORD		function;
		HANDLE	hTemp = 0;

		*((WORD FAR * FAR *) lpParm)++;
		lpInData = (LPSTR) *((WORD FAR * FAR *) lpParm)++;
		lpTextData = (LPEXTTEXTDATA) lpInData;
		count = iBytes = *lpParm++;

		function = *lpParm++;

		// allocate temp space locally if possible.  otherwise
		// put the stuff in global memory.
		if (!(pTemp = pSpace = 
		     (LPSTR)(BYTE *)farGDIFixedAlloc((iBytes + (sizeof(WORD) * 2)))))
		{
		    hTemp = GlobalAlloc(GMEM_MOVEABLE, (iBytes + (sizeof(WORD) * 2)));
		    if (!hTemp)
			return FALSE;
		    pTemp = pSpace = GlobalLock(hTemp);
		    GlobalUnlock(hTemp);
		}

		*((WORD *) pTemp)++ = function;
		*((WORD *) pTemp)++ = count;

		for (i = 0; i < iBytes; ++i) 
		    *pTemp++ = *lpInData++;

		// info block + 2 words for function and count
		sts = RecordParms(hMF, magic, 
				  (DWORD)((iBytes + 1) >> 1) + 2, 
				  (WORD FAR *) pSpace);

		// free either local handle or global handle
		if (!hTemp)
		    LocalFree((HANDLE)LOWORD((DWORD)pSpace));
		else
		    GlobalFree(hTemp);
	      }
	      break;

	    case (METAPOLYLINE & 255):
	    case (METAPOLYGON & 255):
	      {
		WORD iPoints;
		REGISTER WORD *pSpace;
		REGISTER WORD *pTemp;
		WORD FAR *lpPoints;

		iPoints = *lpParm++;
		iWords = iPoints * 2;
		if (!(pTemp = pSpace = (WORD *) farGDIFixedAlloc(
				(iPoints * sizeof(PTTYPE)) + sizeof(WORD))))
			return FALSE;
		lpPoints = *((WORD FAR * FAR *) lpParm)++;
		*pTemp++ = iPoints;
		for (i = 0; i < iWords; ++i) *pTemp++ = *lpPoints++;
		sts = RecordParms(hMF, magic, (DWORD)iWords + 1, (WORD FAR *) pSpace);
		LocalFree((HANDLE) pSpace);
	      }
	      break;



	   case (METAPOLYPOLYGON & 255):
		{
		WORD iPoints, iPolys;
		REGISTER WORD *pSpace;
		REGISTER WORD *pTemp;
		WORD FAR *lpPoints;
		WORD FAR *lpNumPoints;

		/* get the number of polygons */
		iPolys = *lpParm++;

		/* get the pointers to Points and NumPoints */
		lpNumPoints = *((WORD FAR * FAR *) lpParm)++;
		lpPoints  =	*((WORD FAR * FAR *) lpParm)++;

		/* count the total number of points */
		iPoints = 0 ;
		for (i=0; i<iPolys; i++)
		    iPoints += *(lpNumPoints + i) ;

		/* allocate space needed for Points, NumPoints and Count */
		if (!(pTemp = pSpace = (WORD *) farGDIFixedAlloc(
				(iPoints * sizeof(PTTYPE)) + 
				 iPolys  * sizeof(WORD) +
				 sizeof(WORD))))
			return FALSE;

		/* save the Count parameter */
		*pTemp++ = iPolys;

		/* now copy the NumPoints array*/
		for (i = 0; i < iPolys; ++i)
		    *pTemp++ = *lpNumPoints++;

		/* finally copy the number of words in the Points array, remember
		   the number of words there are double the number of points */
		iWords = iPoints * 2;
		for (i = 0; i < iWords; ++i)
		    *pTemp++ = *lpPoints++;

		/* total number of words in the parameter list = 
		   iPoints*2(for Points) + iPolys(for NumPoints) + 1(for Count) 
			and iWords has already iPoints*2 */

		iWords += iPolys + 1 ;

		/* finally record all the parameters */
		sts = RecordParms(hMF, magic, (DWORD)iWords , (WORD FAR *) pSpace);
		LocalFree((HANDLE) pSpace);
		}
		break;

#ifdef	DEADCODE
	    case (METADRAWTEXT & 255):
		{
		WORD	wFormat;
		WORD	count;
		REGISTER    WORD *pSpace;
		REGISTER    WORD *pTemp;
		BYTE FAR *lpString;
		BYTE FAR *lpS;
		WORD FAR *lpRect;

		wFormat = *lpParm++;
		lpRect = *((WORD FAR * FAR *) lpParm)++;
		count = *lpParm++;
		lpString = (BYTE FAR *) *((WORD FAR * FAR *) lpParm)++;

		if(count == -1){    /* another null terminated string */
		    lpS = lpString;
		    for (count = 0 ; *lpS++ != 0; count++) ;
		}

		if (!(pTemp = pSpace = (WORD *) farGDIFixedAlloc(
			count + 6 * sizeof(WORD))))
		    return FALSE;

		*pTemp++ = wFormat;
		*pTemp++ = count;
		for (i = 0; i < 4; ++i)
		    *pTemp++ = *lpRect++;

		for (i = 0; i < count; ++i)
		    *((BYTE *) pTemp)++ = *lpString++;

		count = (count + 1) >> 1;
		sts = RecordParms(hMF, magic, (DWORD)count + 6, (WORD FAR *) pSpace);
		LocalFree((HANDLE) pSpace);
		}
		break;
#endif

	    case (METAEXTTEXTOUT & 255):
		{
		    WORD	    iBytes, count, options;
		    WORD	    *pTemp, *pSpace;
		    LPSHORT	    lpdx;
		    WORD FAR *	    lpString;
		    LPRECT	    lprt;
		    WORD   	    i;

		    lpdx = *((WORD FAR * FAR *) lpParm)++;
		    count = iBytes = *lpParm++;

		    lpString =	(WORD FAR *) *((LPSTR FAR *) lpParm)++;
		    lprt = (LPRECT) *((LPSTR FAR *) lpParm)++;
		    options = *lpParm++;

		    /* how much space do we need?
		    **	room for the char string
		    **  room for the 4 words that are the fixed parms
		    **	if there is a dx array, we need room for it
		    **  if the rectangle is being used, we need room for it
		    **  and we need extra byte for eventual word roundoff
		    */
		    iBytes = (count * (((lpdx) ? sizeof(WORD) : 0) 
		    	         + sizeof(BYTE)))
		    	      + ((options & (ETO_OPAQUE | ETO_CLIPPED))
			      	       			? sizeof(RECT) : 0)
			      + 1 + (sizeof(WORD) * 4);

		    if (!(pTemp = pSpace = (WORD *) farGDIFixedAlloc(iBytes)))
			return FALSE;


		    *pTemp++ = *lpParm++;	    // record YPos and XPos
		    *pTemp++ = *lpParm++;
		    *pTemp++ = count;
		    *pTemp++ = options;

		    // if there's an opaquing rect copy it
		    if (options & (ETO_OPAQUE|ETO_CLIPPED)) {
			*pTemp++ = lprt->left;
			*pTemp++ = lprt->top;
			*pTemp++ = lprt->right;
			*pTemp++ = lprt->bottom;
		    }

		    // need to copy bytes because it may not be even
		    for (i = 0; i < count; ++i)
			*((BYTE *)pTemp)++ = *((BYTE FAR *)lpString)++;
		    if (count & 1)		// word align
			*((BYTE *)pTemp)++;	
		    if (lpdx)
			for (i = 0; i < count; ++i)
			    *pTemp++ = *lpdx++;
		    sts = RecordParms(hMF, magic, (DWORD)iBytes >> 1, 
		    		      (WORD FAR *) pSpace);
		    LocalFree((HANDLE)pSpace);
		}
		break;

	    case (METATEXTOUT & 255):
		{
		WORD FAR * lpString;
		REGISTER    WORD *pSpace;
		REGISTER    WORD *pTemp;
		PTTYPE	    pt;
		DCTYPE	    *pDC;

		iChar = *lpParm++;
		if (!(pTemp = pSpace = (WORD *) farGDIFixedAlloc(
			iChar + (sizeof(WORD) * 4))))
		    return FALSE;
		*pTemp++ = iChar;
		lpString = (WORD FAR *) *((LPSTR FAR *) lpParm)++;

		for (i = 0; i < iChar; ++i)
		    *((BYTE *)pTemp)++ = *((BYTE FAR *)lpString)++;
		if (iChar & 1)		/* word align */
		    *((BYTE *)pTemp)++;	

		pt.ycoord = *pTemp++ = *lpParm++;
		pt.xcoord = *pTemp++ = *lpParm++;

		sts = RecordParms(hMF, magic, (DWORD)((iChar + 1) >> 1) + 3, 
		                  (WORD FAR *) pSpace);

		if (RealObjType((pDC = (DCTYPE *) LMHtoP(hMF))->SayWhatBro.ilObjType)
			== OBJ_METADC) {
		    if (pDC->phDrwMode.TBreakExtra) {
			farLockDataSegment();
			farLPtoSP(hMF, (LPPOINT) &pt, 1);

	/*!!!!!!!!!!!!!!!!!!!!!!!!!!!
	  taken out for fonts in EMS scheme.  does this really
	  do anything that we care about?

			(*(pDC->pLDevice->OEMStrblt))(pDC->lpPDevice,
						      pt.xcoord,
						      pt.ycoord,
						      (LPRECT)0L,
						      lpString,
						      -iChar,
						      pDC->lpPFont,
						      (DRAWMODE FAR *) (&pDC->phDrwMode),
						      (LPSTR) pDC->pPFontTrans);
	*!!!!!!!!!!!!!!!!!!!!!!!!!!!!!*/



			farUnlockDataSegment();

		    }
		}
		LocalFree((HANDLE) pSpace);
		}
		break;

	    case (METADIBBITBLT & 255):
	    case (METADIBSTRETCHBLT & 255):
		{
		    DWORD	iWords;
		    DWORD	iBits;
		    WORD	wColorTableSize ;
		    DCTYPE	*pDC;
		    BOOL	bSame=FALSE;
		    HANDLE	hSpace=FALSE;
		    HBITMAP	hBitmap;
		    IPBITMAP    FAR *lpBitmap;
		    LPBITMAPINFOHEADER lpDIBInfo ;
		    HDC 	hSDC;
		    BYTE bBitsPerPel ;

		    iWords = (WORD)count;
		    hSDC = lpParm[iWords - 5];
		    if (hMF == hSDC || hSDC == NULL)
		       bSame = TRUE;
		    else {
			WORD	iParms;
			pDC = (DCTYPE *) LMHtoP(hSDC);
			if (pDC->DCFlags & DCisMem) {
			    lpBitmap = (IPBITMAP FAR *) pDC->lpPDevice;

			    /* allocate space for the DIB header and bits */
			    if (!(hSpace = AllocateSpaceForDIB (lpBitmap,
			                        (BYTE FAR *)&bBitsPerPel,
						(WORD FAR *)&wColorTableSize,
						(DWORD FAR *)&iBits )))
			       return (FALSE) ;
			    lpTemp = lpSpace = (WORD FAR *) GDIGLOBALLOCK(hSpace);

/*--------------------------------------------------------------------------**
** copy the parameters from the end of the list (which is at the top of the **
** stack till the hSrcDC parameter,skip the hSrcDC parameter and copy the   **
** rest of the parameters.																    **
**--------------------------------------------------------------------------*/

			    iParms = (magic == METADIBBITBLT) ? 4 : 6;

			    for (i = 0; i < iParms; ++i)
				*lpSpace++ = *lpParm++;

				 /* skip the hSrcDC parameter and reduce parameter count */
			    *lpParm++;
			    iWords--;

				 /* copy the rest of the parameters in the call */
			    for ( ; i < (WORD)iWords; ++i)
			        *lpSpace++ = *lpParm++;


			    /* save the start of the bitmap info header field */
			    lpDIBInfo = (LPBITMAPINFOHEADER) lpSpace ;

			    /* preapare the header and return lpSpace pointing to area
				    for thr bits */
			    lpSpace = InitializeDIBHeader (lpDIBInfo,
			    		lpBitmap, bBitsPerPel,wColorTableSize) ;

			    /* lpSpace now points to the area to hold DIB bits */

			}
			else
			    return FALSE;
		    }

		    if (bSame)
		       sts = RecordParms(hMF, magic, (DWORD)count, lpParm);
		    else
		    {
		    	/* get the bits into the DIB */
			hBitmap = SelectObject (hSDC,hStaticBitmap) ;
			GetDIBits(hSDC, hBitmap, 0,
			    lpBitmap->ilBitmapOverhead.bmHeight,
			    (BYTE FAR *) lpSpace, (LPBITMAPINFO)lpDIBInfo, 0);
			SelectObject (hSDC,hBitmap) ;

				 /* finally record the parameters into the file*/
			sts = RecordParms(hMF, magic, (DWORD)(iWords 
				       + (iBits >> 1)) , (WORD FAR *) lpTemp ) ;

			if (hSpace) 
			{
			    GDIGLOBALUNLOCK(hSpace);
			    GlobalFree(hSpace);
		        }
		    } 
		}
		break;

	    case (METASETDIBTODEV & 255):
		{
		    HANDLE hSpace;
		    WORD FAR *lpSpace;
		    WORD FAR *lpHolder;
		    DWORD SpaceSize;
		    WORD ColorSize;
		    DWORD BitmapSize;
		    LPBITMAPINFOHEADER lpBitmapInfo;
		    WORD huge *lpBits;
		    WORD wUsage;
		    LPBITMAPCOREHEADER lpBitmapCore;	/* used for old DIBs */
		    DWORD dwi;
		    WORD huge *lpHugeSpace;

		    wUsage = *lpParm++;

		    lpBitmapInfo = (LPBITMAPINFOHEADER) *((WORD FAR * FAR *) lpParm)++;
		    lpBits = (WORD huge *) *((WORD FAR * FAR *) lpParm)++;

		    /* old style DIB header */
		    if (lpBitmapInfo->biSize == sizeof(BITMAPCOREHEADER))
		    {
			lpBitmapCore = (LPBITMAPCOREHEADER)lpBitmapInfo;

			if (lpBitmapCore->bcBitCount == 24)
		            ColorSize = 0;
			else
		            ColorSize = (1 << lpBitmapCore->bcBitCount) *
		    		  (wUsage == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : 
		    			sizeof(WORD));

			/* bits per scanline */
			BitmapSize = lpBitmapCore->bcWidth * 
		    			lpBitmapCore->bcBitCount;

		    	/* bytes per scanline (rounded to DWORD boundary) */
			BitmapSize = ((BitmapSize + 31) & (~31)) >> 3;
		    	/* bytes for the NumScans of the bitmap */
			BitmapSize *= lpParm[0];
		    }
		    /* new style DIB header */
		    else
		    {
			if (lpBitmapInfo->biClrUsed)
			{
			    ColorSize = ((WORD)lpBitmapInfo->biClrUsed) *
					(wUsage == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : 
		    			sizeof(WORD));
			}
			else if (lpBitmapInfo->biBitCount == 24)
		            ColorSize = 0;
			else
		            ColorSize = (1 << lpBitmapInfo->biBitCount) *
		    		  (wUsage == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : 
		    			sizeof(WORD));

			/* if biSizeImage is already there and we are
			** getting a full image, there is no more work
			** to be done.
			** !!!!!! what about partial RLEs? !!!!!
			*/
			if (!(BitmapSize = lpBitmapInfo->biSizeImage) ||
				(lpBitmapInfo->biHeight != lpParm[0]))
			{
			    /* bits per scanline */
			    BitmapSize = lpBitmapInfo->biWidth * 
		    			lpBitmapInfo->biBitCount;
		    	    /* bytes per scanline (rounded to DWORD boundary) */
			    BitmapSize = ((BitmapSize + 31) & (~31)) >> 3;
		    	    /* bytes for the NumScans of the bitmap */
			    BitmapSize *= lpParm[0];
			}
		    }

		    SpaceSize = (DWORD)sizeof(BITMAPINFOHEADER) + (DWORD)ColorSize + 
		    				(DWORD)BitmapSize + 
		    				(DWORD)(9*sizeof(WORD));

		    if ((hSpace = farGDIGlobalAlloc(SpaceSize)))
		    {
			lpHolder = lpSpace = (WORD FAR *) GDIGLOBALLOCK(hSpace);

			/* copy over call parameters */
			*lpSpace++ = wUsage;
			for (i=0; i<8; i++)
			    *lpSpace++ = *lpParm++;

			/* copy the bitmap header */
			if (lpBitmapInfo->biSize == sizeof(BITMAPCOREHEADER))
			{
			    LPBITMAPINFOHEADER lpDIBInfo;

			    lpDIBInfo = (LPBITMAPINFOHEADER) lpSpace;

			    lpDIBInfo->biSize = sizeof (BITMAPINFOHEADER);
			    lpDIBInfo->biWidth = (DWORD)lpBitmapCore->bcWidth;
			    lpDIBInfo->biHeight = (DWORD)lpBitmapCore->bcHeight;
			    lpDIBInfo->biPlanes = lpBitmapCore->bcPlanes;
			    lpDIBInfo->biBitCount = lpBitmapCore->bcBitCount;

			    lpDIBInfo->biCompression = 0;
			    lpDIBInfo->biSizeImage = 0;
			    lpDIBInfo->biXPelsPerMeter = 0;
			    lpDIBInfo->biYPelsPerMeter = 0;
			    lpDIBInfo->biClrUsed = 0;
			    lpDIBInfo->biClrImportant = 0;

			    /* get lpSpace to point at color table location */
			    ((LPBITMAPINFOHEADER)lpSpace)++;

			    /* copy the color table */

			    lpBitmapCore++;	/* get to color table */
			    if (wUsage == DIB_RGB_COLORS)
			    {
				for (i=0; i< (ColorSize/(sizeof(RGBQUAD))); i++)
				{
					/* copy the triple */
				    *((RGBTRIPLE FAR *)lpSpace)++ = 
				    	*((RGBTRIPLE FAR *)lpBitmapCore)++;
					/* zero out reserved byte */
				    *((BYTE FAR *)lpSpace)++ = 0;
				}
			    }
			    else
			    {
			    	/* copy over indices */
				for (i=0; i< (ColorSize/2); i++)
				    *lpSpace++ = *((WORD FAR *)lpBitmapCore)++;
			    }
			}
			else
			{
			    *((LPBITMAPINFOHEADER)lpSpace)++ = *lpBitmapInfo++;

			    /* copy the color table */
			    for (i=0; i< (ColorSize/2); i++)
				*lpSpace++ = *((WORD FAR *)lpBitmapInfo)++;
			}

			/* copy the actual bits */
			lpHugeSpace = (WORD huge *) lpSpace;
			for (dwi=0; dwi < (BitmapSize/2); dwi++)
			    *lpHugeSpace++ = *lpBits++;

			sts = RecordParms(hMF, magic, (DWORD) (SpaceSize >> 1), 
		                  (WORD FAR *) lpHolder);

			GDIGLOBALUNLOCK(hSpace);
			GlobalFree(hSpace);
		    }
		}
	        break;

/* !!!! this should be combined with the above, but to eliminate possible
** !!!! breakage right before shipping, keep it separate.
*/
	    case (METASTRETCHDIB & 255):
		{
		    HANDLE hSpace;
		    WORD FAR *lpSpace;
		    WORD FAR *lpHolder;
		    DWORD SpaceSize;
		    WORD ColorSize;
		    DWORD BitmapSize;
		    LPBITMAPINFOHEADER lpBitmapInfo;
		    WORD huge *lpBits;
		    WORD wUsage;
		    LPBITMAPCOREHEADER lpBitmapCore;	/* used for old DIBs */
		    DWORD dwi;
		    WORD huge *lpHugeSpace;
		    DWORD dwROP;

		    dwROP = *((DWORD FAR *)lpParm)++;
		    wUsage = *lpParm++;

		    lpBitmapInfo = (LPBITMAPINFOHEADER) *((WORD FAR * FAR *) lpParm)++;
		    lpBits = (WORD huge *) *((WORD FAR * FAR *) lpParm)++;

		    /* old style DIB header */
		    if (lpBitmapInfo->biSize == sizeof(BITMAPCOREHEADER))
		    {
			lpBitmapCore = (LPBITMAPCOREHEADER)lpBitmapInfo;

			if (lpBitmapCore->bcBitCount == 24)
		            ColorSize = 0;
			else
		            ColorSize = (1 << lpBitmapCore->bcBitCount) *
		    		  (wUsage == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : 
		    			sizeof(WORD));

			/* bits per scanline */
			BitmapSize = lpBitmapCore->bcWidth * 
		    			lpBitmapCore->bcBitCount;

		    	/* bytes per scanline (rounded to DWORD boundary) */
			BitmapSize = ((BitmapSize + 31) & (~31)) >> 3;
		    	/* bytes for the height of the bitmap */
			BitmapSize *= lpBitmapCore->bcHeight;
		    }
		    /* new style DIB header */
		    else
		    {
			if (lpBitmapInfo->biClrUsed)
			{
			    ColorSize = ((WORD)lpBitmapInfo->biClrUsed) *
					(wUsage == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : 
		    			sizeof(WORD));
			}
			else if (lpBitmapInfo->biBitCount == 24)
		            ColorSize = 0;
			else
		            ColorSize = (1 << lpBitmapInfo->biBitCount) *
		    		  (wUsage == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : 
		    			sizeof(WORD));

			/* if biSizeImage is already there and we are
			** getting a full image, there is no more work
			** to be done.
			*/
			if (!(BitmapSize = lpBitmapInfo->biSizeImage))
			{
			    /* bits per scanline */
			    BitmapSize = lpBitmapInfo->biWidth * 
		    			lpBitmapInfo->biBitCount;
		    	    /* bytes per scanline (rounded to DWORD boundary) */
			    BitmapSize = ((BitmapSize + 31) & (~31)) >> 3;
		    	    /* bytes for the height of the bitmap */
			    BitmapSize *= (WORD)lpBitmapInfo->biHeight;
			}

		    }

		    SpaceSize = (DWORD)sizeof(BITMAPINFOHEADER) + (DWORD)ColorSize + 
		    				(DWORD)BitmapSize + 
		    				(DWORD)(11*sizeof(WORD));

		    if ((hSpace = farGDIGlobalAlloc(SpaceSize)))
		    {
			lpHolder = lpSpace = (WORD FAR *) GDIGLOBALLOCK(hSpace);

			/* copy over call parameters */
			*((DWORD FAR *)lpSpace)++ = dwROP;
			*lpSpace++ = wUsage;
			for (i=0; i<8; i++)
			    *lpSpace++ = *lpParm++;

			/* copy the bitmap header */
			if (lpBitmapInfo->biSize == sizeof(BITMAPCOREHEADER))
			{
			    LPBITMAPINFOHEADER lpDIBInfo;

			    lpDIBInfo = (LPBITMAPINFOHEADER) lpSpace;

			    lpDIBInfo->biSize = sizeof (BITMAPINFOHEADER);
			    lpDIBInfo->biWidth = (DWORD)lpBitmapCore->bcWidth;
			    lpDIBInfo->biHeight = (DWORD)lpBitmapCore->bcHeight;
			    lpDIBInfo->biPlanes = lpBitmapCore->bcPlanes;
			    lpDIBInfo->biBitCount = lpBitmapCore->bcBitCount;

			    lpDIBInfo->biCompression = 0;
			    lpDIBInfo->biSizeImage = 0;
			    lpDIBInfo->biXPelsPerMeter = 0;
			    lpDIBInfo->biYPelsPerMeter = 0;
			    lpDIBInfo->biClrUsed = 0;
			    lpDIBInfo->biClrImportant = 0;

			    /* get lpSpace to point at color table location */
			    ((LPBITMAPINFOHEADER)lpSpace)++;

			    /* copy the color table */

			    lpBitmapCore++;	/* get to color table */
			    if (wUsage == DIB_RGB_COLORS)
			    {
				for (i=0; i< (ColorSize/(sizeof(RGBQUAD))); i++)
				{
					/* copy the triple */
				    *((RGBTRIPLE FAR *)lpSpace)++ = 
				    	*((RGBTRIPLE FAR *)lpBitmapCore)++;
					/* zero out reserved byte */
				    *((BYTE FAR *)lpSpace)++ = 0;
				}
			    }
			    else
			    {
			    	/* copy over indices */
				for (i=0; i< (ColorSize/2); i++)
				    *lpSpace++ = *((WORD FAR *)lpBitmapCore)++;
			    }
			}
			else
			{
			    *((LPBITMAPINFOHEADER)lpSpace)++ = *lpBitmapInfo++;

			    /* copy the color table */
			    for (i=0; i< (ColorSize/2); i++)
				*lpSpace++ = *((WORD FAR *)lpBitmapInfo)++;
			}

			/* copy the actual bits */
			lpHugeSpace = (WORD huge *) lpSpace;
			for (dwi=0; dwi < (BitmapSize/2); dwi++)
			    *lpHugeSpace++ = *lpBits++;

			sts = RecordParms(hMF, magic, (DWORD) (SpaceSize >> 1), 
		                  (WORD FAR *) lpHolder);

			GDIGLOBALUNLOCK(hSpace);
			GlobalFree(hSpace);
		    }
		}
	        break;

	    case (METAANIMATEPALETTE & 255):
	        {
		    HANDLE hSpace;
		    LPSTR  lpSpace;
		    LPSTR  lpHolder;
		    WORD   SpaceSize;
		    PALETTECOLOR FAR * lpColors;

		    SpaceSize = 4 + (lpParm[2] * sizeof(PALETTECOLOR));
		    if ((hSpace = farGDIGlobalAlloc((LONG) SpaceSize)))
		    {
		    	lpHolder = lpSpace = GDIGLOBALLOCK(hSpace);

			*((WORD FAR *)lpSpace)++ = lpParm[3];
			*((WORD FAR *)lpSpace)++ = lpParm[2];
			lpColors = (PALETTECOLOR FAR *)lpParm;

			for (i=0; i<lpParm[2]; i++)
			    *((PALETTECOLOR FAR *)lpSpace)++ = *lpColors++;

			sts = RecordParms(hMF, magic, (DWORD)(SpaceSize >> 1), 
		                  (WORD FAR *) lpHolder);

			GDIGLOBALUNLOCK(hSpace);
			GlobalFree(hSpace);
		    }
		}
	        break;

	    case (METARESIZEPALETTE & 255):
	        {
		    sts = RecordParms(hMF, magic, (DWORD)1, 
		    			(WORD FAR *)& lpParm[0]);
		}
	        break;

	    case (METAREALIZEPALETTE & 255):
	    	{
		    ILPALETTE * pPal;

		    /* we need to see if the palette has changed since 
		    ** it was selected into the DC.  if so, we need to 
		    ** adjust things with a SetPaletteEntries call
		    */
		    pPal = (ILPALETTE *)LMHtoP(pMF->recCurObjects[(OBJ_PALETTE - MIN_OBJ + 1)-1]);

		    if (pPal->ilpFlags == PR_CHANGED)
			sts = MakeLogPalette(hMF, pPal, METASETPALENTRIES);
		    else
		    	sts = TRUE;

		    if (sts)
			sts = RecordParms(hMF, METAREALIZEPALETTE, (DWORD)0, (WORD FAR *) NULL);
		}
	        break;

	    case (METADELETEOBJECT & 255):
		if (AddToTable(hMF, *lpParm, (WORD FAR *) &position, FALSE) == 1)
		{
		
		    sts = RecordParms(hMF, METADELETEOBJECT, (DWORD)1, 
					  (WORD FAR *) &position);
		}
		break;

	    case (METASELECTPALETTE & 255):
	    	lpParm++;		/* skip over fore/back flag */
		pMF->recCurObjects[(OBJ_PALETTE - MIN_OBJ + 1) -1] = *lpParm; /* pal used in this DC */
		if ((position = RecordObject(hMF, magic, count, lpParm)) != -1)
		    sts = RecordParms(hMF, METASELECTPALETTE, (DWORD)1, 
					  (WORD FAR *) &position);
		break;

	    case (METASELECTOBJECT & 255):
		if (*lpParm) {
		    if ((position = RecordObject(hMF, magic, count, lpParm)) 
	    		== -1)
			return FALSE;
		    else {
		        HANDLE hObject, hOldObject, *pCurEntry;
			ILOBJHEAD *pObject;

			sts = RecordParms(hMF, METASELECTOBJECT, (DWORD)1, 
					  (WORD FAR *) &position);

			// maintain new selection in CurObject table
			hObject = *lpParm;

//!!! Need to distinguish HRGN's from other handles
//!!! since they reside in a different segment

			pObject = (ILOBJHEAD *) LMHtoP(hObject);
                        pCurEntry = &pMF->recCurObjects[RealObjType(pObject->ilObjType)-MIN_OBJ];
                        hOldObject = *pCurEntry;
			*pCurEntry = hObject;

                        /* return the previously selected object or 1 if
                         * it is a region (for compatibility)
                         */
                        return (RealObjType(pObject->ilObjType) == OBJ_RGN) ? 1 : hOldObject;
		    }
		}
		break;

	    case (METARESETDC & 255):
		sts = RecordParms
			(
			hMF,
			magic,
			((LPDEVMODE)lpParm)->dmSize +
			    ((LPDEVMODE)lpParm)->dmDriverExtra,
			lpParm
			);
		break;

	    case (METASTARTDOC & 255):
		{
		short iBytes;
		char *pSpace;
		LPSTR	lpsz;
		short	n;

		lpsz = *(LPSTR FAR*)lpParm;     // point to lpDoc
		n = lstrlen((LPSTR)lpsz + 2) + 1;
		iBytes = n + lstrlen((LPSTR)lpsz + 6) + 1;

		pSpace = (char *) farGDIFixedAlloc(iBytes);
		lstrcpy((LPSTR)pSpace, (LPSTR)lpsz + 2);
		lstrcpy((LPSTR)pSpace + n + 1, (LPSTR)lpsz + 6);
		sts = RecordParms(hMF, magic, (DWORD)(iBytes >> 1), (WORD FAR *)pSpace);
		LocalFree((HANDLE)pSpace);
		}
// #endif
		break;
	    }
	    return sts;
	}
    }
}


extern HDC hScreenDC ;

WORD NEAR RecordObject(HANDLE hMF, WORD magic, WORD count, WORD FAR *lpParm)
{
    WORD	sts;
    WORD	position;
    IPBITMAP	FAR *lpBitmap;
    HANDLE	hObject;
    HANDLE	hPatBits;		       
    HBITMAP	hTempBitmap;
    BYTE	bBitsPerPel;
    WORD	wColorTableSize; 
    DWORD	iBits;
    REGISTER ILOBJHEAD	*pObject;
    WORD	i;
    HANDLE	hSpace = NULL;
    WORD FAR	*lpSpace;
    WORD FAR	*lpTemp;
    BITMAPINFOHEADER FAR * lpDIBInfo ;
    WORD	nDIBSize;
    WORD FAR	*lpPackedDIB;
    HANDLE	hMetaList;
    OBJMETALIST *pMetaList;

    hObject = *lpParm;				       
    if (sts = AddToTable(hMF, hObject, (WORD FAR *) &position, TRUE))
	return (sts == TRUE) ? position : -1;

    LLock(hObject);
    farLockDataSegment();

//!!! Need to distinguish HRGN's from other handles
//!!! since they reside in a different segment
//!!! Make function that returns object offset and object type (for switch{})

    pObject = (ILOBJHEAD *) LMHtoP(hObject);

/* if the object is not a stock object, add this metafileDC to the 
** object's DC list.
*/
    if (!(pObject->ilObjType & Stock)) {
        if (hMetaList = pObject->ilObjMetaList) {
	    if (LocalReAlloc(hMetaList, 
			LocalSize(hMetaList) + sizeof(HANDLE), 0)) {
    	    pMetaList = (OBJMETALIST *)LMHtoP(hMetaList);
    	    pMetaList->omlMetaDC[pMetaList->omlCount++] = hMF;
	    }
	    else goto RecordObj10;
        }
	else {
            if (hMetaList = pObject->ilObjMetaList = 
    		LocalAlloc(LMEM_MOVEABLE | LMEM_ZEROINIT, sizeof(OBJMETALIST)))
	    {
		pMetaList = (OBJMETALIST *)LMHtoP(hMetaList);
		pMetaList->omlCount = 1;
		pMetaList->omlMetaDC[0] = hMF;
	    }
	    else goto RecordObj10;
	}
    }

    switch (RealObjType(pObject->ilObjType)) {
        case OBJ_PEN:
	    sts = RecordParms(hMF, METACREATEPENINDIRECT, 
			  (DWORD)((sizeof(LOGPEN) + 1) >> 1), 
			  (WORD FAR *) &((ILPENBLK *) pObject)->ilPenOverhead);
    	break;

        case OBJ_FONT:
	    sts = RecordParms(hMF, METACREATEFONTINDIRECT, 
	    // size of LOGFONT adjusted based on facename length
			(DWORD)((1 + lstrlen((LPSTR) ((LOGFONTTYPE *)&((ILFONTBLK *) pObject)->ilFontOverhead)->lfFaceName) 
    			      + sizeof(LOGFONT) + 1) >> 1), 
			(WORD FAR *) &((ILFONTBLK *) pObject)->ilFontOverhead);
    	break;
    
/*  In win2, METACREATEREGION records contained an entire region object, 
!!! including the full header.  This header changed in win3.  
!!!
!!! To remain compatible, the region records will be saved with the
!!! win2 header.  Here we save our region with a win2 header.
*/

/* 
!!! OBJECT numbers have changed in 3.1. A region object had a number of 6 and
!!! that has been changed to 4F4CH in 3.1. To maintain backward compatibility,
!!! METACREATEREGION records will still be created with the old object number.
!!! -amitc- 9/5/91.
*/

        case OBJ_RGN:
	{
	    WORD  wCount = ((BPRGN)pObject)->rgnSize ;
	    REGISTER BPINT pWord = (BPINT)pObject;   // WORD _based(rgndta) *

	    if (hSpace = farGDIGlobalAlloc(wCount)) {
		lpPackedDIB = lpSpace = (WORD FAR *) GDIGLOBALLOCK (hSpace) ;
		// Copy the win2 header
		for (i = sizeof(WIN2OBJHEAD)>>1; i--; *lpSpace++ = *pWord++);

		/* set the ObjType to 6 for compaitibility with 3.0 - amitc*/
		((WIN2OBJHEAD huge *)lpPackedDIB)->w2ObjType = OBJ_RGN-MIN_OBJ+1;

		wCount -= sizeof(ILOBJHEAD);   // get to actual meat of region
		pWord = (BPINT)((BYTE *)pObject + sizeof(ILOBJHEAD));

		// copy the meat (slow compared to rep movsw !!!!)
		for (i = wCount >> 1; i--; *lpSpace++ = *pWord++) ;
		sts = RecordParms(hMF, METACREATEREGION, 
				(DWORD)((wCount + sizeof(WIN2OBJHEAD)) >> 1),
				(WORD FAR *) lpPackedDIB);
		GDIGLOBALUNLOCK(hSpace);	    // release allocated space
		GlobalFree(hSpace);
	    }
	    break;
	}

	case OBJ_BRUSH:
	    if (((ILBRUSHBLK *) pObject)->ilBrushOverhead.lbStyle 
			== BS_DIBPATTERN) {
		hPatBits = (HANDLE)((ILBRUSHBLK *)pObject)->ilBrushOverhead.lbHatch;
		nDIBSize = (WORD) GlobalSize(hPatBits);
		if ((hSpace = farGDIGlobalAlloc((LONG)(nDIBSize + 4)))) {
		    lpTemp = lpSpace = (WORD FAR *) GDIGLOBALLOCK (hSpace) ;
		    *lpSpace++ = BS_DIBPATTERN; // mark this DIB pattern brush
			/* set the usage word */
		    *lpSpace++ = (WORD)((ILBRUSHBLK *)pObject)->ilBrushOverhead.lbColor;
		    lpPackedDIB = (WORD FAR *)GDIGLOBALLOCK(hPatBits);
		    for (i = 0; i < (nDIBSize >> 1); i++)
			*lpSpace++ = *lpPackedDIB++;
		    GDIGLOBALUNLOCK(hPatBits);
		    sts = RecordParms (hMF,METADIBCREATEPATTERNBRUSH,
			      (DWORD)(nDIBSize >> 1) + 2, (WORD FAR *)lpTemp);

		    GDIGLOBALUNLOCK (hSpace) ;	// release allocated space
		    GlobalFree (hSpace) ;
		}
	    }
	    else if (((ILBRUSHBLK *) pObject)->ilBrushOverhead.lbStyle 
			== BS_PATTERN) {
		hPatBits = (HANDLE)((ILBRUSHBLK *)pObject)->ilBrushOverhead.lbHatch;
		if (lpBitmap = (IPBITMAP FAR *) GDIGLOBALLOCK(hPatBits)) {
			// allocate space for device independent bitmap
		    if (hSpace = AllocateSpaceForDIB (lpBitmap, 
					(BYTE FAR *)&bBitsPerPel,
					(WORD FAR *) &wColorTableSize ,
					(DWORD FAR *) &iBits)) {
			// get pointer to allocated space
			lpTemp = lpSpace = (WORD FAR *) GDIGLOBALLOCK (hSpace) ;
			*lpSpace++ = BS_PATTERN;// mark as normal pattern brush
			*lpSpace++ = DIB_RGB_COLORS;    // use RGB colors
			// this also will be a pointer to DIB header
			lpDIBInfo = (BITMAPINFOHEADER FAR *) lpSpace ;

			    /* prepare the header of the bitmap and get a pointer to the
				start of the area which is to hold the bits */
			lpSpace = InitializeDIBHeader (lpDIBInfo,
				    lpBitmap, bBitsPerPel, wColorTableSize);

			if (hTempBitmap = CreateBitmapIndirect((BITMAP FAR *)lpBitmap))
			{
			    // convert bits into DIB format
			    GetDIBits (hScreenDC,hTempBitmap,0,
				lpBitmap->ilBitmapOverhead.bmHeight,
				(BYTE FAR *)lpSpace,(LPBITMAPINFO)lpDIBInfo,0);

			    // Now record Header and Bits as parameters
			    sts = RecordParms (hMF,METADIBCREATEPATTERNBRUSH,
				(DWORD)(iBits >> 1) + 2, (WORD FAR *) lpTemp);
			    DeleteObject(hTempBitmap);
			}
			GDIGLOBALUNLOCK (hSpace) ;  // release allocated space
			GlobalFree (hSpace) ;

			GDIGLOBALUNLOCK (hPatBits); // unlock handle to Bitmap
		    }
		}
	    }
	    else		// non-pattern brush
		sts = RecordParms(hMF, METACREATEBRUSHINDIRECT, 
    		        (DWORD)((sizeof(LOGBRUSH) + 1) >> 1), 
		        (WORD FAR *)&((ILBRUSHBLK *)pObject)->ilBrushOverhead);
	    break;

	case OBJ_PALETTE:
	    {
		sts = MakeLogPalette(hMF, (ILPALETTE *)pObject, METACREATEPALETTE);

		/* as though brand new (for recording realize) */
		if (((ILPALETTE *)pObject)->ilpFlags == PR_CHANGED)
		    ((ILPALETTE *)pObject)->ilpFlags = PR_BRANDNEW;
	    }
	    break;
    }
RecordObj10:
    LUnlock(hObject);
    farUnlockDataSegment();

    return (sts == TRUE) ? position : -1;
}


HANDLE NEAR ProbeSize(REGISTER PMETARECORDER pMF, DWORD length)
{
    DWORD   nWords;
    DWORD   totalWords;
    BOOL    sts = FALSE;
    HANDLE  hand;

    if (pMF->hMetaData == NULL) {
	nWords = (DATASIZE > length) ? DATASIZE : length;
	totalWords = (nWords * sizeof(WORD)) + sizeof(METAHEADER);
            if (pMF->hMetaData = GlobalAlloc(GMEM_SHAREALL_ABOVE, 
	    				     totalWords)) {
#if 0
	    if (pMF->hMetaData = farGDIGlobalAlloc(totalWords)) {
#endif
		pMF->sizeBuffer = nWords;
		pMF->recFilePosition = 0;
		sts = TRUE;
	    }
    }
    else if(pMF->sizeBuffer < (pMF->recFilePosition + length)){
	nWords = (DATASIZE > length) ? DATASIZE : length;
	nWords += pMF->sizeBuffer;
	totalWords = (nWords * sizeof(WORD)) + sizeof(METAHEADER);
	    if (hand = GlobalReAlloc(pMF->hMetaData, 
	    				       (DWORD)totalWords, 
					       GMEM_MOVEABLE)) {
		pMF->hMetaData = hand;
		pMF->sizeBuffer = nWords;
		sts = TRUE;
	    }
    }
    else {
	sts = TRUE;
    }
    return ((sts) ? pMF->hMetaData : NULL);
}

WORD NEAR AddToTable(HANDLE hMF, HANDLE hObject, WORD FAR *position,
			BOOL bRealAdd)
{
    WORD	iEmptySpace = -1;
    WORD	i;
    WORD	sts = -1;
    HANDLE	hTable;
    ILOBJHEAD	*pObjHead;
    REGISTER	PMETARECORDER  pMF;
    REGISTER	OBJECTTABLE   *pHandleTable;

    if ((hMF = GetPMetaFile(hMF))) {
	LLock(hMF);
	pMF = (PMETARECORDER) LMHtoP(hMF);
	pObjHead = (ILOBJHEAD *) LMHtoP(hObject);
	if (hTable = pMF->hObjectTable) {
	    pHandleTable = (POBJECTTABLE) LMHtoP(hTable);
	    for (i = 0; i < pMF->recordHeader.mtNoObjects; ++i)
	    {
		if ((DWORD)pObjHead->ilObjCount == pHandleTable[i].objectIndex) {
		    *position = i;
		    sts = TRUE;
    /* we are doing a METADELETEOBJECT.  delete object from table */
		    if (!bRealAdd)
		    {
			pHandleTable[i].objectIndex = NULL;
			pHandleTable[i].objectCurHandle = NULL;
			pHandleTable[i].objectFlags = 0;
		    }
		    goto AddToTable10;
		}
    /* if the entry has been deleted, we want to add a new object 
    ** in its place.  iEmptySpace will tell us where that place is.
    */
		else if ((pHandleTable[i].objectIndex == NULL) && (iEmptySpace == -1))
		    iEmptySpace = i;
	    }
	}
	if (bRealAdd)
	{
	    if (hTable == NULL) {
		pMF->hObjectTable = hTable = farGDILocalAlloc(sizeof(OBJECTTABLE));
	    }
	    else if (iEmptySpace == -1)
		hTable = LocalReAlloc(hTable, (pMF->recordHeader.mtNoObjects + 1) 
					  * sizeof(OBJECTTABLE), LMEM_MOVEABLE);

	    if (hTable) {
		pHandleTable = (POBJECTTABLE) LMHtoP(hTable);
		if (iEmptySpace == -1)
		    *position = pMF->recordHeader.mtNoObjects++;
		else
		    *position = iEmptySpace;
		pHandleTable[*position].objectIndex = pObjHead->ilObjCount;
		pHandleTable[*position].objectCurHandle = hObject;
		pHandleTable[*position].objectFlags = 0;
		sts = FALSE;
	    }
	}
AddToTable10:;
	LUnlock(hMF);
    }

    return(sts);
}

HDC	API ICreateMetaFile(lpFileName)
LPSTR	lpFileName;
{
    BOOL	    sts=FALSE;
    GLOBALHANDLE    hMF;
    REGISTER	    PMETARECORDER   pMF;

    if (hMF = LocalAlloc(LMEM_MOVEABLE | LMEM_ZEROINIT, sizeof(METARECORDER))) {
	farLockDataSegment();
	pMF = (PMETARECORDER) LMHtoP(hMF);
	pMF->metaDCHeader.ilObjType    = OBJ_METAFILE;

#ifdef  DEBUG
	pMF->metaDCHeader.ilObjTask    = GetCurrentTask();
#endif

	pMF->recordHeader.mtHeaderSize = HEADERSIZE;
	pMF->recordHeader.mtVersion    = METAVERSION;
	pMF->recordHeader.mtSize       = HEADERSIZE;

	if (lpFileName) {
	    pMF->recordHeader.mtType = DISKMETAFILE;
	    if (((pMF->recFileNumber = OpenFile(lpFileName, 
	    					(LPOFSTRUCT) &(pMF->recFileBuffer), 
						OF_CREATE|READ_WRITE)) 
					!= -1)
	    && (_lwrite(pMF->recFileNumber, (FARP)pMF, sizeof(METAHEADER)) 
	    		== sizeof(METAHEADER)))
	    {
		sts = TRUE;
	    }
	    if (pMF->recFileNumber != -1) {
		if (!(pMF->recFileBuffer.fFixedDisk))
		    _lclose(pMF->recFileNumber);
	    }

	    if (!MetaCache.hCache) {
	    	MetaCache.hCache = AllocBuffer(&MetaCache.wCacheSize);
		MetaCache.wCacheSize >>= 1;
		MetaCache.hMF = hMF;
		MetaCache.wCachePos = 0;
		}
	}

	else {
	    pMF->recordHeader.mtType = MEMORYMETAFILE;
	    sts = TRUE;
	}

        /* initialize the recCurObjects array to the stock objects */
        pMF->recCurObjects[OBJ_PEN - MIN_OBJ]    = GetStockObject(BLACK_PEN);
        pMF->recCurObjects[OBJ_BRUSH - MIN_OBJ]  = GetStockObject(WHITE_BRUSH);
        pMF->recCurObjects[OBJ_FONT - MIN_OBJ]   = GetStockObject(DEFAULT_FONT);
        pMF->recCurObjects[OBJ_BITMAP - MIN_OBJ] = hStaticBitmap;
        pMF->recCurObjects[OBJ_RGN - MIN_OBJ]    = NULL;
	farUnlockDataSegment();
    }
    if(!sts)
    {
        GdiLogError(DBF_WARNING, ERR_CREATEMETA, "CreateMetafile: Can't create metafile");  /* Error in creating Metafile */
	return FALSE ;
    }
    else
    	return hMF ;
}

HANDLE	API ICloseMetaFile(hMRec)
REGISTER	HANDLE	hMRec;
{
    BOOL	    sts = FALSE;
    HANDLE	    hMetaFile=NULL;
    LPMETADATA	    lpMetaData;
    LPMETAFILE	    lpMF;
    WORD	    fileNumber;
    REGISTER	    PMETARECORDER   pMRec;
    DWORD	    metafileSize;
    WORD FAR	    *lpCache;
    int		    rc;


    if (hMRec && RecordParms(hMRec, 0, (DWORD)0, (LONG)0)) {
	LLock(hMRec);
	pMRec = (PMETARECORDER) LMHtoP(hMRec);
	if (!(pMRec->recFlags & METAFILEFAILURE)) {

	    if (pMRec->recordHeader.mtType == MEMORYMETAFILE) {
		lpMetaData = (LPMETADATA) GDIGLOBALLOCK(pMRec->hMetaData);
		lpMetaData->dataHeader = pMRec->recordHeader;
		metafileSize = (pMRec->recordHeader.mtSize * sizeof(WORD)) 
				+ sizeof(METAHEADER);
		GDIGLOBALUNLOCK(hMetaFile = pMRec->hMetaData);
		if (!(sts = (BOOL) GlobalReAlloc(hMetaFile, 
						 (LONG)metafileSize, 
						 GMEM_MOVEABLE)))
		    GlobalFree(hMetaFile);


	    }
	    else
		/* rewind the file and write the header out */
		if (hMetaFile = farGDIGlobalAlloc((LONG) sizeof(METAFILE))) { 
		    lpMF = (LPMETAFILE) GDIGLOBALLOCK(hMetaFile);
		    lpMF->MetaFileHeader = pMRec->recordHeader;
		    pMRec->recordHeader.mtType = MEMORYMETAFILE;
		    if (pMRec->recFileBuffer.fFixedDisk)
			fileNumber = pMRec->recFileNumber;
		    else {
			if ((fileNumber = OpenFile((LPSTR) pMRec->recFileBuffer.szPathName, 
						  (LPOFSTRUCT) &(pMRec->recFileBuffer), 
						  OF_PROMPT | OF_REOPEN | READ_WRITE)) 
						== -1) {
			    GDIGLOBALUNLOCK(hMetaFile);
			    GlobalFree(hMetaFile);
			    LUnlock(hMRec);

			    if (MetaCache.hMF == hMRec)
			    {
				GlobalFree(MetaCache.hCache);
				MetaCache.hCache = MetaCache.hMF = 0;
			    }

			    goto errCloseMetaFile;
			}
		    }

		    if (MetaCache.hCache && MetaCache.hMF == hMRec)
		    {
		    	_llseek(fileNumber, (LONG) 0, 2);
		        lpCache = (WORD FAR *) GDIGLOBALLOCK(MetaCache.hCache);
			rc = (MetaCache.wCachePos) ?
 			     AttemptWrite(hMRec,
					  fileNumber, 
					  (DWORD)(MetaCache.wCachePos << 1), 
					  (FARP) lpCache)
			     : TRUE;
			GDIGLOBALUNLOCK(MetaCache.hCache);
			GlobalFree(MetaCache.hCache);
			MetaCache.hCache = MetaCache.hMF = 0;

			if (!rc) {
			    MarkMetaFile(hMRec);
			    goto errCloseMetaFile;
			    }
		    }

		    _llseek(fileNumber, (LONG) 0, 0);
		    if(_lwrite(fileNumber, 
		    	       (FARP) (&pMRec->recordHeader), 
			       sizeof(METAHEADER)) 
			   == sizeof(METAHEADER))
		    {
			sts = TRUE;
		    }
		    lpMF->MetaFileBuffer = pMRec->recFileBuffer;
		    _lclose(fileNumber);
		    GDIGLOBALUNLOCK(hMetaFile);
		}

	    if (pMRec->hObjectTable)
	    {
		UnlistObjects(hMRec);
		LocalFree((HANDLE) pMRec->hObjectTable);
	    }
	}
	LUnlock(hMRec);
	LocalFree(hMRec);
    }
errCloseMetaFile:;
    return (sts) ? hMetaFile : FALSE;
}

#if 0
/********************** START OF SPECIFICATION *******************************/
#ifdef COMMENT GLOBAL

CopyMetaFile(hSrcMF, lpFileName)
    Copies the metafile (hSrcMF) to a new metafile with name lpFileName. The
    function then returns a handle to this new metafile if the function was
    successful.

LINKAGE: DYNLINK PLM

ENTRY:	WORD	hSrcMF - a handle to a metafile (a global object)
	BYTE	@lpFileName - a long pointer to a file name (or a long null)

EXIT:	    AX = a handle to a metafile

EXIT-ERROR: AX = 0 if we failed to create the metafile

EFFECTS:    AX, BX, CX, DX, ES.

INTERNAL:   CreateMetaFile
	    CloseMetaFile
	    MarkMetaFile
	    RecordParms

EXTERNAL:   GetEvent
	    farGDIGlobalAlloc
	    GlobalLock
	    GlobalUnlock
	    GlobalSize
	    LocalFree

WARNINGS:

REVISION HISTORY:
    April 23/86 		    : Fixed the function (it never worked) Paulk

IMPLEMENTATION:
    The source and target metafiles are checked to see if they are both memory
    metafile and if so a piece of global memory is allocated and the metafile
    is simply copied.
    If this is not the case CreateMetaFile is called with lpFileName and then
    records are pulled out of the source metafile (using GetEvent) and written
    into the destination metafile one at a time (using RecordParms).

    Lock the source
    if source is a memory metafile and the destination is a memory metafile
	alloc the same size global memory as the source
	copy the bits directly
    else
	get a metafile handle by calling CreateMetaFile
	while GetEvent returns records form the source
	    record the record in the new metafile

	close the metafile

    return the new metafile handle



#endif
/********************** END OF SPECIFICATION *********************************/
#endif


HANDLE API ICopyMetaFile(REGISTER HANDLE hSrcMF, LPSTR lpFileName)
{
    DWORD	    i, iBytes;
    LPMETAFILE	    lpMF;
    LPMETAFILE	    lpDstMF;
    LPMETARECORD    lpMR = NULL;
    HANDLE	    hTempMF;
    REGISTER	    HANDLE  hDstMF;
    REGISTER	    PMETARECORDER   pDstMF;
    WORD            state;

#if 0	    // checked by validation layer
    if (!IsValidMetaFile(hSrcMF))
        return NULL;
#endif

    if (hSrcMF && (lpMF = (LPMETAFILE) GDIGLOBALLOCK(hSrcMF))) {
    	state = (lpMF->MetaFileHeader.mtType == MEMORYMETAFILE) ? 0 : 2;
	state |= (lpFileName) ? 1 : 0;

	switch (state) {
		case 0: /* memory -> memory */
	    	   iBytes = GlobalSize(hSrcMF);
            	   if (hDstMF = GlobalAlloc(GMEM_SHAREALL_ABOVE, 
		   			    (DWORD) iBytes)) {
			   lpDstMF = (LPMETAFILE) GDIGLOBALLOCK(hDstMF);
			   iBytes = iBytes/2;	/* get WORD count */
			   for (i = 0; i < iBytes; ++i)
			      *((WORD huge *) lpDstMF)++ = *((WORD huge *) lpMF)++;

			   GDIGLOBALUNLOCK(hDstMF);
			   }
		   break;

		case 3: /* disk -> disk */
		   hDstMF = CopyFile(lpMF->MetaFileBuffer.szPathName,
		   		     lpFileName)
				? GetMetaFile(lpFileName) : NULL;
		   break;

		case 1:
		case 2:
		   if (hDstMF = CreateMetaFile(lpFileName)) {
		      while (lpMR = GetEvent(lpMF, lpMR, FALSE))
		         if (!RecordParms(hDstMF, lpMR->rdFunction, 
		        		  lpMR->rdSize - 3, 
					  (WORD FAR *) lpMR->rdParm)) {
				MarkMetaFile(hDstMF);
				LocalFree(hDstMF);
				hDstMF = 0;  // return 0 in case of an error
					     // -amitc-
				goto CopyMetaFile10;
			    }
		      pDstMF = (PMETARECORDER) LMHtoP(hDstMF);
		      pDstMF->recordHeader = lpMF->MetaFileHeader;

		      pDstMF->recordHeader.mtType = (lpFileName) ? DISKMETAFILE 
		        					 : MEMORYMETAFILE;

		      hDstMF = (hTempMF = CloseMetaFile(hDstMF)) ? hTempMF 
		      						 : NULL;
		      }
		   break;
		}

CopyMetaFile10:;
	GDIGLOBALUNLOCK(hSrcMF);
    }
    return hDstMF;
}			    


HANDLE API IGetMetaFileBits(hMF)
REGISTER    HANDLE  hMF;
{
/*  6/3/88 t-kensy: This code does nothing, except make sure hMF is valid 
    BOOL	sts = FALSE;
    LPMETAFILE	lpMF;

    if (hMF && (lpMF = (LPMETAFILE) GDIGLOBALLOCK(hMF))) {
	if (lpMF->MetaFileHeader.mtType == MEMORYMETAFILE) {
	    if (hMF = GlobalReAlloc(hMF, GlobalSize(hMF), 
				    GMEM_MOVEABLE))
		sts = TRUE;
	}
	GDIGLOBALUNLOCK(hMF);
    }
    return(sts ? hMF : sts);
*/
	return (GlobalHandle(hMF) & 0xffff) ? hMF : FALSE;
}

HANDLE API ISetMetaFileBits(hBits)
REGISTER    HANDLE  hBits;
{
    // Just return the handle back for backwards compatibility.
    return (hBits);
}

HANDLE API ISetMetaFileBitsBetter(hBits)
REGISTER    HANDLE  hBits;
{
    // Realloc so that the metafile becomes a global object owned by GDI.
    return (GlobalReAlloc(hBits, 0L, GMEM_MODIFY | GMEM_SHAREALL));
}

// CopyFile - copies a file

BOOL NEAR CopyFile(LPSTR lpSFilename, LPSTR lpDFilename)
{
	int		ihSrc, ihDst, iBufferSize;
	register int	iBytesRead;
	OFSTRUCT	ofStruct;
	HANDLE		hBuffer;
	register char	FAR *lpBuffer;
	BOOL		fUnlink = FALSE;

	/* Open the source file for reading */
	if ((ihSrc = OpenFile(lpSFilename, &ofStruct, READ)) == -1)
		goto CopyError10;

	/* Open the destination file for writing */
	if ((ihDst = OpenFile(lpDFilename, &ofStruct, OF_CREATE |
						      WRITE)) 
				== -1) 
		goto CopyError20;

	/* Get a buffer to transfer the file with */
	if (!(hBuffer = AllocBuffer((WORD FAR *)&iBufferSize))) 
		goto CopyError30;

	/* Lock the buffer and get a pointer to the storage */
	if (!(lpBuffer = GlobalLock(hBuffer))) 
		goto CopyError40;

	/* Copy the file, reading chunks at a time into the buffer */
	do {
		if ((iBytesRead = _lread(ihSrc, lpBuffer, iBufferSize))
			== -1)
			goto CopyError40;

		if (_lwrite(ihDst, lpBuffer, iBytesRead) != (WORD)iBytesRead)
			goto CopyError40;
	} while (iBytesRead == iBufferSize);

#ifdef	FIREWALL
	/*  if we are able to read anything from the source file at this
	 *  point, then something is wrong!
	 */
	if (_lread(ihSrc, lpBuffer, iBufferSize)) {
		fUnlink = TRUE;
		goto CopyError40;
	}
#endif

	// Everything's fine.  Close up and exit successfully
	if (_lclose(ihSrc) == -1 || _lclose(ihDst) == -1)
		goto CopyError40;
	GlobalUnlock(hBuffer);
	GlobalFree(hBuffer);
	return TRUE;


// Error exit points
CopyError40:
		GlobalUnlock(hBuffer);
		GlobalFree(hBuffer);
CopyError30:
		_lclose(ihDst);
		if (fUnlink)
			OpenFile(lpDFilename, &ofStruct, OF_DELETE);
CopyError20:
		_lclose(ihSrc);
CopyError10:
		return FALSE;
}

/*--------------------------------------------------------------------------**
** The following routine takes as input a device dependent bitmap structure **
** and calculates the size needed to store the corresponding DIB structure  **
** including the DIB bits. It then proceeds to allocate space for it and    **
** returns a HANDLE to the caller (HANDLE could be NULL if allocation fails)**
**--------------------------------------------------------------------------*/


HANDLE NEAR AllocateSpaceForDIB (lpBitmap, PtrToBitsPerPel,
				 PtrToColorTableSize, PtrToiBits ) 
IPBITMAP FAR *lpBitmap ;
BYTE FAR *PtrToBitsPerPel ;
WORD FAR *PtrToColorTableSize;
DWORD FAR *PtrToiBits ;
{
    int InputPrecision ;
    DWORD iBits ;

    /* calculate the number of bits per pel that we are going to have in
       the DIB format. This value should correspond to the number of planes
       and bits per pel in the device dependent bitmap format */


    /* multiply the number of planes and the bits pel pel in the device
       dependent bitmap */

    InputPrecision = lpBitmap->ilBitmapOverhead.bmPlanes *
    	                 lpBitmap->ilBitmapOverhead.bmBitsPixel ;

   /* DIB precision should be more than or equal this precison, though
	   the limit is 24 bits per pel */

    if (InputPrecision == 1)
    {
	*(PtrToBitsPerPel) = 1 ;
	*(PtrToColorTableSize) = 2 * sizeof (RGBQUAD) ;
    }
    else if (InputPrecision <= 4)
    {
	*(PtrToBitsPerPel) = 4 ;
	*(PtrToColorTableSize) = 16 * sizeof (RGBQUAD) ;
    }
    else if (InputPrecision <= 8)
    {
	*(PtrToBitsPerPel) = 8 ;
	*(PtrToColorTableSize) = 256 * sizeof (RGBQUAD) ;
    }
    else
    {
	*(PtrToBitsPerPel) = 24 ;
	*(PtrToColorTableSize) = 0 ;
    }

/*--------------------------------------------------------------------------**
** Calculate size of DIB. Each scan line is going to be a mutiple of	    **
** a DWORD. Also we shall need to allocate space for the color table.       **
**--------------------------------------------------------------------------*/

    /* get the number of bits we need for a scanline */
    iBits = lpBitmap->ilBitmapOverhead.bmWidth * (*(PtrToBitsPerPel));
    iBits = (iBits + 31) & (~31) ;

    /* convert to number of bytes and get the size of the DIB */
    iBits = (iBits >> 3) * lpBitmap->ilBitmapOverhead.bmHeight ;

    /* add the space needed for the color table */
    iBits += *(PtrToColorTableSize) ;

    /* add the size for the BITMAPINFOHeader */
    iBits += sizeof(BITMAPINFOHEADER) ;

    /* return back the value for iBits */
    *PtrToiBits = iBits ;

    /* actually allocate about 100 bytes more for params */
    iBits += 100 ;

/*--------------------------------------------------------------------------**
** alocate space for the bitmap info header, the color table and the bits   **
** Return the value of the HANDLE.					    **
**--------------------------------------------------------------------------*/

    return farGDIGlobalAlloc(iBits) ;
}

/*--------------------------------------------------------------------------**
** This function takes as input a pointer to a BITMAPINFO header structure  **
** and a pointer to a device dependendent bitmap pointer together with the  **
** number of bitsperpel requested for the DIB and the color table size. It  **
** initializes the DIB header and returns a pointer pointing to the first   **
** word after the color table.						    **
**--------------------------------------------------------------------------*/

WORD FAR *InitializeDIBHeader (LPBITMAPINFOHEADER lpDIBInfo,
	       IPBITMAP FAR *lpBitmap, BYTE bBitsPerPel, WORD wColorTableSize)
{
   BYTE FAR *lpSpace ;

	// Initialize fields till start of color table
	lpDIBInfo->biSize = sizeof (BITMAPINFOHEADER) ;
	lpDIBInfo->biWidth = (DWORD)lpBitmap->ilBitmapOverhead.bmWidth ;
	lpDIBInfo->biHeight = (DWORD)lpBitmap->ilBitmapOverhead.bmHeight ;
	lpDIBInfo->biPlanes = 1 ;
	lpDIBInfo->biBitCount = (WORD) bBitsPerPel ;

	lpDIBInfo->biCompression =
	lpDIBInfo->biSizeImage =
	lpDIBInfo->biXPelsPerMeter =
	lpDIBInfo->biYPelsPerMeter =
	lpDIBInfo->biClrUsed =
	lpDIBInfo->biClrImportant = 0;

	// take pointer past HEADER and cast it to a BYTE ptr
	lpDIBInfo ++ ;
	lpSpace = (BYTE FAR *) lpDIBInfo ;

	// take pointer past color table structure
	lpSpace += wColorTableSize ;

	// return this pointer as a WORD pointer
	return (WORD FAR *) lpSpace ;
}
