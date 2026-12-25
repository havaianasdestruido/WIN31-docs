/****************************Module*Header******************************\
*
* Module Name: meta.c
*
* Routines:
*
* void NEAR	    AddToHandleTable(LPHANDLETABLE lpHandleTable,
*				    HANDLE hObject, WORD noObjs)
* HANDLE FAR	    AllocBuffer(WORD FAR *iBufferSize)
* DWORD NEAR PASCAL BigRead(WORD fileNumber, FARP lpRecord, DWORD dwSizeRec)
* HANDLE	    CreateBitmapForDC (HDC hMemDC,
*					LPBITMAPINFOHEADER lpDIBInfo) 
* LPMETARECORD FAR  GetEvent(LPMETAFILE lpMF, REGISTER LPMETARECORD lpMR,
*				BOOL bFree)
* WORD NEAR	    GetFileNumber(LPMETAFILE lpMF)
* WORD NEAR	    GetSizeOfColorTable (LPBITMAPINFOHEADER lpDIBInfo)
* BOOL API	    IEnumMetaFile(HDC hDC, LOCALHANDLE hMF,
*			 BOOL (FAR *lpCallbackFunc)(HDC, LPHANDLETABLE,
*					  LPMETARECORD, int, BYTE FAR *),
*			 BYTE FAR *lpClientData)
* void API	    IPlayMetaFileRecord(HDC hDC, LPHANDLETABLE lpHandleTable,
*			LPMETARECORD lpMR, WORD noObjs)
* BOOL NEAR PASCAL  IsDIBBlackAndWhite(LPBITMAPINFOHEADER lpDIBInfo)
* BOOL API	    IsValidMetaFile(HANDLE hMetaData)
* BOOL NEAR PASCAL  PlayIntoAMetafile(LPMETARECORD lpMR, HDC hDestDC)
* BOOL NEAR PASCAL  UseStretchDIB(HDC hDC, WORD magic, LPMETARECORD lpMR)
*
* Created:
* Author:
*
* Copyright (c) 1983, 1984, 1985, 1986, 1987  Microsoft Corporation
*
* History:
*
* July 30, 1991  -by-   Murray Sargent III
*	Redirected region references to based segment and added comments...
* 06-20-91 amitc  Modified GetEvent & GetFileNumber. For floppy based files,
*	fileNumber and lpMF->MetaFileNumber were not being maintained
*	properly. This would either lead to attempts to read a 
*	closed file or would simply leave the file open, thereby
*	loosing a handle.
*
\***********************************************************************/

#include    "gdimisc.h"

#include    "gdimacro.inc"
#include    "gdixform.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdilfont.inc"
#include    "gdipfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdixform.inc"
#include    "gdidc.inc"
#include    "gdirgn.inc"
#include    "gdipal.inc"
#include    "gdi.h"
#include    "gdiio.inc"
#include    "gdiesc.inc"
#include    "gdimeta.inc"
#include    "gdimetas.inc"

#define GDI_METAEXTENSIONS

#define	CVTLPTOH(p)	(LOWORD(GlobalHandle(HIWORD((DWORD) (p)))))

extern FARPROC metaFunction[];
extern	HANDLE	hGDIModule;

LPSTR AllocSelectorBlock(LPSTR);
void FreeSelectorBlock(LPSTR);

void NEAR		AddToHandleTable(LPHANDLETABLE lpHandleTable,
					 HANDLE hObject, WORD noObjs);
HANDLE FAR		AllocBuffer(WORD FAR *);
FAR PASCAL		CallMetaFunction(HDC, FARPROC, WORD, WORD FAR *);
LPMETARECORD FAR PASCAL DIIA(LPMETARECORD);
HPALETTE FAR PASCAL	GDISelectPalette(HDC hDC, HPALETTE hPalette,
					 BOOL bBackPal);
LPMETARECORD FAR	GetEvent(LPMETAFILE, LPMETARECORD, BOOL);
WORD NEAR		GetFileNumber(LPMETAFILE);
WORD NEAR		GetSizeOfColorTable (LPBITMAPINFOHEADER lpDIBInfo);
BOOL API		IEnumMetaFile(HDC,LOCALHANDLE,BOOL (FAR *)(HDC,LPHANDLETABLE,LPMETARECORD,int,BYTE FAR *),BYTE FAR *);
/* int API			ISetDIBits(HDC,HBITMAP,WORD,WORD,LPSTR,LPBITMAPINFO,WORD); */
char FAR		*LongPtrAdd(WORD FAR *, DWORD);
void API		IPlayMetaFileRecord(HDC, LPHANDLETABLE, LPMETARECORD,
				WORD);
UINT NEAR PASCAL	ReadMetaMagicList(UINT);
BOOL FAR PASCAL		RecordParms(HANDLE, WORD, DWORD, WORD FAR *);
WORD FAR PASCAL		StretchDIBits(HDC, WORD, WORD, WORD, WORD, WORD, 
			WORD, WORD, WORD, LPSTR, LPBITMAPINFO, WORD, DWORD);
HANDLE FAR PASCAL    GetStockFromType(HANDLE hObj);

extern METACACHE MetaCache;
extern	(FAR *lpfnRealizePal)(HDC);
extern	(FAR *lpfnSelectPal)(HDC,HANDLE,WORD);

#ifdef  GDI_METAEXTENSIONS

/*------------------------------------------------------------------*\
*
* BOOL NEAR PASCAL IsDIBBlackAndWhite(LPBITMAPINFOHEADER lpDIBInfo)
*
* Check to see if this DIB is a black and white DIB (and should be
* converted into a mono bitmap as opposed to a color bitmap).
* 
* Returns: TRUE 	it is a B&W bitmap
* 	   FALSE 	this sucker is for color
*
* Effects: ?
*
* Warnings: ?
*
* History:
\*------------------------------------------------------------------*/

BOOL NEAR PASCAL IsDIBBlackAndWhite(LPBITMAPINFOHEADER lpDIBInfo)
{
    DWORD FAR *lpRGB;

    // pointer color table
    lpRGB = (DWORD FAR *)((LPBITMAPINFO)lpDIBInfo)->bmiColors;
    return lpDIBInfo->biBitCount == 1 &&
	   lpDIBInfo->biPlanes == 1   &&
	   lpRGB[0] == 0L	      &&
	   lpRGB[1] == (DWORD)0xFFFFFF ;
}

/*------------------------------------------------------------------*\
*
* BOOL NEAR PASCAL PlayIntoAMetafile(LPMETARECORD lpMR, HDC hDestDC)
*
* if this record is being played into another metafile, simply record
* it into that metafile, without hassling with a real playing.
* 
* Returns: TRUE if record was played (copied) into another metafile
* 	   FALESE if destination DC was a real (non-meta) DC
*
* Effects: ?
*
* Warnings: ?
*
* History:
\*------------------------------------------------------------------*/

BOOL NEAR PASCAL PlayIntoAMetafile(LPMETARECORD lpMR, HDC hDestDC)
{
    DCTYPE *pDC;

    pDC = (DCTYPE *)LMHtoP(hDestDC);
    if (RealObjType(pDC->SayWhatBro.ilObjType) != OBJ_METAFILE)
	return FALSE;

    // size is same minus 3 words for record header
    RecordParms(hDestDC, lpMR->rdFunction, (DWORD) lpMR->rdSize - 3, 
		(WORD FAR *)&(lpMR->rdParm[0]));
    return TRUE;
}


/*------------------------------------------------------------------*\
*
*DWORD NEAR PASCAL BigRead(WORD fileNumber, FARP lpRecord, DWORD dwSizeRec)
* 
* Returns: 
*
* Effects: ?
*
* Warnings: ?
*
* History:
*
\*------------------------------------------------------------------*/

DWORD NEAR PASCAL BigRead(WORD fileNumber, FARP lpRecord, DWORD dwSizeRec)
{
    DWORD dwRead = dwSizeRec;
    BYTE huge *hpStuff;

    hpStuff = (BYTE huge *)lpRecord;

    while (dwRead > MAXFILECHUNK) {
	if (_lread(fileNumber, (LPSTR)hpStuff, MAXFILECHUNK) != MAXFILECHUNK)
		return 0L;
	dwRead -= MAXFILECHUNK;
	hpStuff += MAXFILECHUNK;
    }

    if (_lread(fileNumber, (LPSTR)hpStuff, (WORD)dwRead) != (WORD)dwRead)
	return 0L;

    return dwSizeRec;
}


typedef struct {
    short ScaleMode;
    short dx;
    short dy;
} DIBSCALE;


/*------------------------------------------------------------------*\
*
* BOOL NEAR PASCAL UseStretchDIB(HDC hDC, WORD magic, LPMETARECORD lpMR)
* 
* set this directly to the device using StretchDIBits.
* if DIB is black&white, don't do this.
* 
* Returns: 
*		TRUE --- operation successful
*		FALSE -- decided not to use StretchDIBits
*
* Effects: ?
*
* Warnings: ?
*
* History:
\*------------------------------------------------------------------*/

BOOL NEAR PASCAL UseStretchDIB(HDC hDC, WORD magic, LPMETARECORD lpMR)
{
    LPBITMAPINFOHEADER lpDIBInfo;
    int sExtX, sExtY;
    int sSrcX, sSrcY;
    int DstX, DstY, DstXE, DstYE;

    if (magic == METADIBBITBLT) {
	lpDIBInfo = (LPBITMAPINFOHEADER)&lpMR->rdParm[8];
	DstX = lpMR->rdParm[7];
	DstY = lpMR->rdParm[6];
	sSrcX = lpMR->rdParm[3];
	sSrcY = lpMR->rdParm[2];
	DstXE = sExtX = lpMR->rdParm[5];
	DstYE = sExtY = lpMR->rdParm[4];
    }
    else {
	lpDIBInfo = (LPBITMAPINFOHEADER)&lpMR->rdParm[10];
	DstX = lpMR->rdParm[9];
	DstY = lpMR->rdParm[8];
	DstXE = lpMR->rdParm[7];
	DstYE = lpMR->rdParm[6];
	sSrcX = lpMR->rdParm[5];
	sSrcY = lpMR->rdParm[4];
	sExtX = lpMR->rdParm[3];
	sExtY = lpMR->rdParm[2];
    }

    // if DIB is black&white, we don't really want to do this
    if (IsDIBBlackAndWhite(lpDIBInfo))
	return FALSE;	

    StretchDIBits(hDC, DstX, DstY, DstXE, DstYE, 
    			sSrcX, sSrcY, sExtX, sExtY,
			(LPSTR)((LPSTR)lpDIBInfo + lpDIBInfo->biSize 
				+ GetSizeOfColorTable(lpDIBInfo)),
			(LPBITMAPINFO)lpDIBInfo, DIB_RGB_COLORS,
			(MAKELONG(lpMR->rdParm[1], lpMR->rdParm[0])));
    return TRUE;
}

/*------------------------------------------------------------------*\
*
* BOOL API IEnumMetaFile(HDC hDC, LOCALHANDLE hMF,
*			 (FAR PASCAL *lpCallbackFunc)(HDC, LPHANDLETABLE,
*					  LPMETARECORD, int, BYTE FAR *),
*			 BYTE FAR *lpClientData)
* 
* SDK function to enumerate the GDI calls withint the metafile hMF.
* It retrieves each GDI call within the metafile and passes to the
* function lpCalbackFunc.  This callback function, an application-supplied
* function, can process each GDI call as desired.  Enumeration continues
* until there are no more GDI calls or the callback function returns
* zero.
*
* If DIB is black&white, don't do this.
* 
* Returns: 
*		TRUE --- operation successful
*		FALSE -- decided not to use StretchDIBits
*
* Effects: ?
*
* Warnings: ?
*
* History:
\*------------------------------------------------------------------*/

#pragma optimize("lge",off)	/* Eliminate "in-line asm..." warning. */

BOOL API IEnumMetaFile(HDC hDC, LOCALHANDLE hMF,
		       BOOL (FAR *lpCallbackFunc)(HDC,LPHANDLETABLE,
						LPMETARECORD,int,BYTE FAR *),
		       BYTE FAR *lpClientData)
{
    WORD	    i;
    WORD	    noObjs;
    BOOL	    bPrint=TRUE;
    HANDLE	    hObject;
    HANDLE	    hLBrush;
    HANDLE	    hLPen;
    HANDLE	    hLFont;
    HANDLE	    hRegion;
    HANDLE	    hPalette;
    DCTYPE	    *pDC;
    LPMETAFILE	    lpMF;
    LPMETARECORD    lpMR = NULL;
    LPHANDLETABLE   lpHandleTable = NULL;
    GLOBALHANDLE    hHandleTable = NULL;

/*
** 8/17/87  Ron Gery.  Made the handle table global to get rid of memory
** swapping problems

** Use GlobalFix() instead of GlobalLock() to insure that the
** memory never moves, keeping our aliased selector pointing to the
** right place
*/
    if (!Valid( hDC, OBJ_DC, OBJ_METAFILE ))
        return FALSE;

    if (hMF && (lpMF = (LPMETAFILE)(0xFFFF0000 & (DWORD)GlobalFix(hMF)))){
	if ((noObjs = lpMF->MetaFileHeader.mtNoObjects) > 0){
	    if (!(hHandleTable = 
		    GlobalAlloc((WORD)(GMEM_ZEROINIT | GMEM_MOVEABLE), (LONG)
			((sizeof(HANDLE) * lpMF->MetaFileHeader.mtNoObjects) + 
			 sizeof(WORD))))){
		goto ABRRT2;
	    }
	    lpHandleTable = (LPHANDLETABLE)GDIGLOBALLOCK(hHandleTable);
	}
	pDC = (DCTYPE *)LMHtoP(hDC);

	// only do object save/reselect for real DC's
	if (hDC && RealObjType(pDC->SayWhatBro.ilObjType) != OBJ_METAFILE) {
	    hLPen = pDC->hLPen;		    // save the old objects so
	    hLBrush = pDC->hLBrush; 	    // we can put them back
	    hLFont = pDC->hLFont;
	    hRegion = pDC->hClipRgn;
	    hPalette = pDC->dchPal;
	}

	while (lpMR = GetEvent(lpMF, lpMR, FALSE)) {

            /* If executing RestoreDC see if the current clipping region is
            ** the same as hRegion.  If so we need to clear hRegion because
            ** RestoreDC is going to throw it away. [kensy]
            */
            if (lpMR->rdFunction == METARESTOREDC) {
                pDC = (DCTYPE*)LMHtoP(hDC);
                if (hRegion == pDC->hClipRgn)
                        hRegion = 0;
            }


	    // Make sure ES & DS don't point to GDI's data segment,
	    // to ensure that callee can't diddle the GDI's DS.

	    _asm {
		push	ds
		mov	ax,ss
		mov	ds,ax
		mov	es,ax
	    }

	    bPrint = (*lpCallbackFunc)(hDC, lpHandleTable, lpMR, noObjs, lpClientData);

	    _asm {
		pop	ds
	    }

	    if (!bPrint) {
		GetEvent(lpMF,lpMR,TRUE);
		break;
	    }
	}

	pDC = (DCTYPE *)LMHtoP(hDC);	// DC may have moved during callback
	if (hDC && RealObjType(pDC->SayWhatBro.ilObjType) != OBJ_METAFILE) {
	    SelectObject(hDC, hLPen);
	    SelectObject(hDC, hLBrush);
	    SelectObject(hDC, hLFont);
	    if (hRegion) SelectObject(hDC, hRegion);
	    (*lpfnSelectPal)(hDC, hPalette, 0);
	}

	for (i = 0; i < lpMF->MetaFileHeader.mtNoObjects; ++i)
	    if (hObject = lpHandleTable->objectHandle[i])
		DeleteObject(hObject);

	if (hHandleTable) {
	    GDIGLOBALUNLOCK(hHandleTable);
	    GlobalFree(hHandleTable);
	}
ABRRT2:
	GlobalUnFix(hMF);
    }
    return bPrint;
}
#endif

#pragma optimize("",on)		/* Turn all optimizations back on. */


/*------------------------------------------------------------------*\
*
* LPMETARECORD FAR   GetEvent(LPMETAFILE lpMF, REGISTER LPMETARECORD lpMR,
*				BOOL bFree)
* Returns: 
*		non-zero ==> done with metafile
* Effects: ?
*
* Warnings: ?
*
* History:
*  06/19/91 [amitc]
*	This routine will now open a disk metafile in READ_ONLY mode.
*	This will allow us to play read-only metafiles or to share such file.
*
\*------------------------------------------------------------------*/

LPMETARECORD FAR   GetEvent(LPMETAFILE lpMF, REGISTER LPMETARECORD lpMR,
				BOOL bFree)
{
    WORD    fileNumber = 0, i;
    WORD FAR *lpCache = NULL;
    WORD FAR *lpMRbuf;
    HANDLE  hMF;
    DWORD   ir, rdSize;
    WORD    ClarksConstant;

    hMF = CVTLPTOH(lpMF);

    if (lpMF->MetaFileHeader.mtType == MEMORYMETAFILE) {

        // LF 10/7/87 Added check for lpMR being null before lpMR was used
        if (lpMR && lpMR->rdFunction == 0)	// we're at end of metafile
	    return (LPMETARECORD)0;

	if (bFree) {     // done with metafile, so free up the temp selector
	    if (lpMR) FreeSelectorBlock((LPSTR)lpMR);
	    return (LPMETARECORD)0;
	}

	if (lpMR == NULL)  // if we don't already have a selector, get one
	    lpMR=(LPMETARECORD)AllocSelectorBlock((LPSTR)&lpMF->MetaFileNumber);
	else lpMR = (LPMETARECORD) LongPtrAdd((WORD FAR *) lpMR, 
						 lpMR->rdSize << 1);
	// If we do have a bugus value in the rdSize field of a record, 
	// LongPtrAdd may fail and return NULL. We will check for this 
	// case and stop playing
	//
	// -amitc- 10/17/21
	if (!lpMR)
	   return (LPMETARECORD)0;
	if (lpMR->rdFunction == 0) { // Metafile end: free its selector
	     FreeSelectorBlock((LPSTR)lpMR);
	     return (LPMETARECORD)0;
	}
	return lpMR;
    }

    if (lpMF->MetaFileHeader.mtType == DISKMETAFILE) {
	if (bFree) goto errGetEvent;   // never TRUE on first call to GetEvent
	if (lpMR == NULL) {
	    if ((fileNumber = OpenFile((LPSTR)lpMF->MetaFileBuffer.szPathName,
					(LPOFSTRUCT)&(lpMF->MetaFileBuffer),
					OF_PROMPT|OF_REOPEN|READ)) != -1) {
		if (lpMF->MetaFileRecordHandle = farGDIGlobalAlloc(
			lpMF->MetaFileHeader.mtMaxRecord*sizeof(WORD))) {
		    lpMR = (LPMETARECORD)GDIGLOBALLOCK(
						lpMF->MetaFileRecordHandle);
		    lpMF->MetaFilePosition = _lread(
					    lpMF->MetaFileNumber=fileNumber,
					    (FARP)&lpMF->MetaFileHeader,
					    sizeof(METAHEADER)   );
		    lpMF->MetaFileHeader.mtType = DISKMETAFILE;
		    if (!MetaCache.hCache) {
		    	MetaCache.hCache = AllocBuffer(&MetaCache.wCacheSize);
			MetaCache.wCacheSize >>= 1;
			MetaCache.hMF = hMF;

			// force cache fill on first access
			MetaCache.wCachePos = MetaCache.wCacheSize;
		    }
		    if (!(lpMF->MetaFileBuffer.fFixedDisk)) {
			_lclose(fileNumber);
			// need to update following for floppy files -- amitc
			fileNumber = 0 ;
			lpMF->MetaFileNumber = 0 ;
		    }
		}
	    }
	    else return (LPMETARECORD)0;
	}

	/* update fileNumber, this is so that floppy based files can be closed
	   and not left open -- amitc */

	fileNumber = lpMF->MetaFileNumber ;
	if (lpMR) {
	   if (MetaCache.hMF == hMF) {
		lpCache = (WORD FAR *) GDIGLOBALLOCK(MetaCache.hCache);
		lpMRbuf = (WORD FAR *) lpMR;
	    	if (MetaCache.wCachePos >= MetaCache.wCacheSize - 2) {
		    if (!fileNumber)
			if ((fileNumber = GetFileNumber(lpMF)) == -1)
			    goto errGetEvent;
		    ClarksConstant = MetaCache.wCacheSize - MetaCache.wCachePos;
		    for (i = 0; i < ClarksConstant; i++)
			lpCache[i] = lpCache[MetaCache.wCacheSize-(ClarksConstant-i)];
		    lpMF->MetaFilePosition += _lread(fileNumber, 
		     		(FARP) (lpCache + ClarksConstant), 
				(MetaCache.wCacheSize-ClarksConstant) << 1);
		    MetaCache.wCachePos = 0;
		}
		lpCache += MetaCache.wCachePos;
		rdSize = *((DWORD FAR *) lpCache);

		if (!lpCache[2])		// Check for end
		    goto errGetEvent;

		if (rdSize + MetaCache.wCachePos > MetaCache.wCacheSize) {
		    if (!fileNumber)
			if ((fileNumber = GetFileNumber(lpMF)) == -1)
			    goto errGetEvent;
			for (i = MetaCache.wCachePos; i < MetaCache.wCacheSize;
				     ++i)
			    *lpMRbuf++ = *lpCache++;
			lpMF->MetaFilePosition += 
			    BigRead(fileNumber, (FARP) lpMRbuf, (DWORD)(rdSize 
				   + (DWORD)MetaCache.wCachePos 
				   - (DWORD)MetaCache.wCacheSize) << 1);
			MetaCache.wCachePos = MetaCache.wCacheSize;
		}
		else {
		    for (ir = rdSize; ir--; *lpMRbuf++ = *lpCache++);
		    MetaCache.wCachePos += rdSize;
		}
		GDIGLOBALUNLOCK(MetaCache.hCache);
		return lpMR;
	    }
	    if ((fileNumber = GetFileNumber(lpMF)) == -1)
	    	goto errGetEvent;
	    lpMF->MetaFilePosition += _lread(fileNumber, (FARP)&lpMR->rdSize, sizeof(DWORD));
	    lpMF->MetaFilePosition += BigRead(fileNumber, (FARP)&lpMR->rdFunction, (DWORD)(lpMR->rdSize * sizeof(WORD)) - sizeof(DWORD));
	    if (!(lpMF->MetaFileBuffer.fFixedDisk)) {
		_lclose(fileNumber);
		lpMF->MetaFileNumber = 0 ;
		fileNumber = 0 ;
	    }
	    if (lpMR->rdFunction == 0) {
errGetEvent:
		if (lpMF->MetaFileBuffer.fFixedDisk || fileNumber) 
		    _lclose(lpMF->MetaFileNumber);
		GDIGLOBALUNLOCK(lpMF->MetaFileRecordHandle);
		GlobalFree(lpMF->MetaFileRecordHandle);
		lpMF->MetaFileNumber = 0;

		if (MetaCache.hMF == hMF) {
		    if (lpCache) GDIGLOBALUNLOCK(MetaCache.hCache);
		    GlobalFree(MetaCache.hCache);
		    MetaCache.hCache = MetaCache.hMF = 0;
		}
		return (LPMETARECORD)0;
	    }
	}			// lpMR
	return lpMR;
    }				// lpMF->MetaFileHeader.mtType == DISKMETAFILE
    return (LPMETARECORD)0;
}


/*------------------------------------------------------------------*\
*
* void API IPlayMetaFileRecord(HDC hDC, LPHANDLETABLE lpHandleTable,
*			LPMETARECORD lpMR, WORD noObjs)
*
* SDK function to play the metafile record lpMR by executing the GDI
* function call contained within the metafile record.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  July 30, 1991 -by- Murray Sargent III
*	Redirected region references into separate segment and
*	added this comment block, etc.
*
\*------------------------------------------------------------------*/

#pragma optimize("lge",off)	/* Eliminate "in-line asm..." warning. */

void API IPlayMetaFileRecord(HDC hDC, LPHANDLETABLE lpHandleTable,
			LPMETARECORD lpMR, WORD noObjs)
{
    WORD    i;
    WORD    magic;
    HANDLE  hObject;
    HANDLE  hOldObject;
    HBRUSH  hBrush;
    HRGN    hRgn;
    HANDLE  hPal;
    DCTYPE  *pDC;
    BOOL    bExtraSel = FALSE;

    if (!Valid( hDC, OBJ_DC, OBJ_METAFILE )) return;
    pDC = (DCTYPE *)LMHtoP(hDC);
    magic = lpMR->rdFunction;

    /* make sure that lpMR points to a buffer which is big enough */
    if 	( IsBadHugeReadPtr ((LPSTR) lpMR, (lpMR->rdSize) << 1))
	return ;

    /* being safe, make sure that the lp will give us full access to 
    ** the record header without overstepping a segment boudary.
    */
    if ((unsigned)(LWORD((DWORD)lpMR)) > 0x7000) {
	lpMR = (LPMETARECORD)AllocSelectorBlock((LPSTR)lpMR);
	lpMR = (LPMETARECORD)LongPtrAdd((WORD FAR *)lpMR, 0L);
	bExtraSel = TRUE;
    }

    switch (magic & 255) {
	case	(METABITBLT & 255):
	case	(METASTRETCHBLT & 255):
	    {
		HDC	    hSDC;
		HANDLE	    hBitmap;
		REGISTER    BITMAP FAR * lpBitmap;
		int	    delta = 0;

		// if playing into another metafile, do direct copy
		if (PlayIntoAMetafile(lpMR, hDC))
		    goto errPlayMetaFileRecord20;

		if ((lpMR->rdSize - 3) == (magic >> 8)) {
		    hSDC = hDC;
		    delta = 1;
		}
		else {
		    if (hSDC = CreateCompatibleDC(hDC)){
			if (magic == METABITBLT)
			    lpBitmap = (BITMAP FAR *)&lpMR->rdParm[8];
			else
			    lpBitmap = (BITMAP FAR *)&lpMR->rdParm[10];

			if (hBitmap  = CreateBitmap(lpBitmap->bmWidth,
						   lpBitmap->bmHeight,
						   lpBitmap->bmPlanes,
						   lpBitmap->bmBitsPixel,
						   (LPSTR)&lpBitmap->bmBits))
			    hOldObject = SelectObject(hSDC, hBitmap);
			else goto errPlayMetaFileRecord10;
		    }
		    else goto errPlayMetaFileRecord20;
		}

			/* Pass 0 if the hSDC was originally 0.  Fixes a
			   printer driver bug.  2 Dec 91 [rayen]  */
		if (hSDC) {
		    if (magic == METABITBLT)
			BitBlt(hDC, lpMR->rdParm[7 + delta],
				    lpMR->rdParm[6 + delta],
				    lpMR->rdParm[5 + delta],
				    lpMR->rdParm[4 + delta],
				    (delta)?(0):(hSDC),
				    lpMR->rdParm[3],
				    lpMR->rdParm[2],
				    MAKELONG(lpMR->rdParm[1], lpMR->rdParm[0]));
		    else StretchBlt(hDC, lpMR->rdParm[9 + delta],
					lpMR->rdParm[8 + delta],
					lpMR->rdParm[7 + delta],
					lpMR->rdParm[6 + delta],
					(delta)?(0):(hSDC),
					lpMR->rdParm[5],
					lpMR->rdParm[4],
					lpMR->rdParm[3],
					lpMR->rdParm[2],
					MAKELONG(lpMR->rdParm[1], lpMR->rdParm[0]));
		}
		if (hSDC != hDC){
		    if (SelectObject(hSDC, hOldObject))	DeleteObject(hBitmap);
errPlayMetaFileRecord10:
		    DeleteDC(hSDC);
errPlayMetaFileRecord20:;
		}
	    }
	    break;

	case	(METADIBBITBLT & 255):
	case	(METADIBSTRETCHBLT & 255):
	    {
		HANDLE CreateBitmapForDC (HDC,BITMAPINFOHEADER FAR *) ;
		HDC	    hSDC;
		HANDLE	    hBitmap;
		REGISTER    BITMAPINFOHEADER FAR * lpDIBInfo ;
		int	    delta = 0;
		HPALETTE    hOldPal;

		// if playing into another metafile, do direct copy
		if (PlayIntoAMetafile(lpMR, hDC))
		    goto errPlayMetaFileRecord40;

		if ((lpMR->rdSize - 3) == (magic >> 8)) {
		    hSDC = hDC;
		    delta = 1;
		}
		else {
		    if (((GDIINFO * )pDC->pPDeviceBlock)->dpRaster & RC_STRETCHDIB)
			if (UseStretchDIB(hDC, magic, lpMR))
			    goto errPlayMetaFileRecord40;
		    if (hSDC = CreateCompatibleDC(hDC)) {
		    	/* set up the memDC to have the same palette */
			hOldPal = GDISelectPalette(hSDC, pDC->dchPal, TRUE);
			if (magic == METADIBBITBLT)
			    lpDIBInfo = (BITMAPINFOHEADER FAR *)&lpMR->rdParm[8];
			else
			    lpDIBInfo = (BITMAPINFOHEADER FAR *)&lpMR->rdParm[10];

			// Now create bitmap for MemDC and fill in bits
			// Processing for old and new format of metafiles is
			// different here (till hBitmap is obtained)

			// New metafile version
			if (hBitmap = CreateBitmapForDC (hDC,lpDIBInfo))
			    hOldObject = SelectObject (hSDC, hBitmap) ;
			else goto errPlayMetaFileRecord30 ;
		    }
		    else goto errPlayMetaFileRecord40;
		}

			/* Pass 0 if the hSDC was originally 0.  Fixes a
			   printer driver bug.  2 Dec 91 [rayen]  */
		if (hSDC) {
		    if (magic == METADIBBITBLT)
			BitBlt(hDC, lpMR->rdParm[7 + delta],
				    lpMR->rdParm[6 + delta],
				    lpMR->rdParm[5 + delta],
				    lpMR->rdParm[4 + delta],
				    (delta)?(0):(hSDC),
				    lpMR->rdParm[3],
				    lpMR->rdParm[2],
				    MAKELONG(lpMR->rdParm[1], lpMR->rdParm[0]));
		    else StretchBlt(hDC, lpMR->rdParm[9 + delta],
					lpMR->rdParm[8 + delta],
					lpMR->rdParm[7 + delta],
					lpMR->rdParm[6 + delta],
					(delta)?(0):(hSDC),
					lpMR->rdParm[5],
					lpMR->rdParm[4],
					lpMR->rdParm[3],
					lpMR->rdParm[2],
					MAKELONG(lpMR->rdParm[1], lpMR->rdParm[0]));
		}
		if (hSDC != hDC) {
				// deselect hDC's palette from memDC
		    GDISelectPalette(hSDC, hOldPal, TRUE);
		    if (SelectObject(hSDC, hOldObject))
			DeleteObject(hBitmap);
errPlayMetaFileRecord30:
		    DeleteDC(hSDC);
errPlayMetaFileRecord40:;
		}
	    }
	    break;

	case	(METASELECTOBJECT & 255):
	    {
		HANDLE	hObject;

		if (hObject = lpHandleTable->objectHandle[lpMR->rdParm[0]]) {
		    if (!SelectObject(hDC, hObject))
                        SelectObject(hDC, GetStockFromType(hObject));
                }
	    }
	    break;

	case	(METACREATEPENINDIRECT & 255):

		if (hObject = CreatePenIndirect((LOGPEN FAR *)&lpMR->rdParm[0]))
		    AddToHandleTable(lpHandleTable, hObject, noObjs);
		break;

	case	(METACREATEFONTINDIRECT & 255):

		if (hObject = CreateFontIndirect((LOGFONT FAR *)&lpMR->rdParm[0]))
		    AddToHandleTable(lpHandleTable, hObject, noObjs);
		break;

	case	(METACREATEPATTERNBRUSH & 255):
	    {
		HANDLE	  hBitmap;
		IPBITMAP  FAR *lpBitmap;

		lpBitmap = (IPBITMAP FAR *)lpMR->rdParm;
		lpBitmap->ilBitmapOverhead.bmBits = lpBitmap->ipBits;
		if (hBitmap = CreateBitmapIndirect((BITMAP FAR *)lpBitmap)) {
		    if (hObject = CreatePatternBrush(hBitmap))
			AddToHandleTable(lpHandleTable, hObject, noObjs);
		    DeleteObject(hBitmap);
		}
	    }
	    break;

	case	(METADIBCREATEPATTERNBRUSH & 255):
	    {
		extern HDC hScreenDC ;
		HDC hMemDC ;
		HANDLE	  hBitmap;
		BITMAPINFOHEADER FAR * lpDIBInfo ;
		WORD nDIBSize;		// number of WORDs in packed DIB
		HANDLE hDIB;
		WORD FAR *lpDIB;
		WORD FAR *lpSourceDIB;
		WORD i;

		if (lpMR->rdParm[0] == BS_PATTERN) {
		    // address of second paramter is address of DIB header
		    // extract it
		    lpDIBInfo = (BITMAPINFOHEADER FAR *) &lpMR->rdParm[2];

	    /* Now create a device dependend bitmap compatible to the default
	       screen DC - hScreenDC and extract the bits from the DIB into it.
	       The following function does all these, and returns a HANDLE
	       to the device dependent BItmap.
	       We will use a dummy memory DC compatible to the screen DC.  */

		    hMemDC = CreateCompatibleDC (hScreenDC) ;
		    if (hBitmap = CreateBitmapForDC (hScreenDC,lpDIBInfo)) {
		        if (hObject = CreatePatternBrush(hBitmap))
			    AddToHandleTable(lpHandleTable, hObject, noObjs);
		        DeleteObject(hBitmap);
		    }
		    // delete dummy memory DC for new version Metafiles
		    DeleteDC (hMemDC) ;
		}
		else {			// this is a DIBPattern brush
					// get size of just the packed DIB
		    nDIBSize = (WORD) (lpMR->rdSize - 4);
		    if (hDIB = farGDIGlobalAlloc((LONG)(nDIBSize << 1))) {
			lpDIB = (WORD FAR *) GDIGLOBALLOCK (hDIB);
			lpSourceDIB = (WORD FAR *)&lpMR->rdParm[2];

			// copy DIB into our new memory block
			for (i = 0; i < nDIBSize; i++)
			    *lpDIB++ = *lpSourceDIB++;
			GDIGLOBALUNLOCK (hDIB);
		        if (hObject = CreateDIBPatternBrush(hDIB, lpMR->rdParm[1]))
			    AddToHandleTable(lpHandleTable, hObject, noObjs);
			GlobalFree(hDIB);
		    }
		}
	    }
	    break;

	case	(METACREATEBRUSHINDIRECT & 255):
	    if (hObject = CreateBrushIndirect((LOGBRUSH FAR *)&lpMR->rdParm[0]))
		AddToHandleTable(lpHandleTable, hObject, noObjs);
	    break;

	case	(METAPOLYLINE & 255):
	    Polyline(hDC, (LPPOINT)&lpMR->rdParm[1], lpMR->rdParm[0]);
	    break;

	case	(METAPOLYGON & 255):
	    Polygon(hDC, (LPPOINT)&lpMR->rdParm[1], lpMR->rdParm[0]);
	    break;

	case	(METAPOLYPOLYGON & 255):
	    PolyPolygon(hDC,(LPPOINT)((LPINT)&lpMR->rdParm[1] + lpMR->rdParm[0]),
		         (LPINT)&lpMR->rdParm[1],
		         lpMR->rdParm[0]);
	    break;

        case    (METAEXTTEXTOUT & 255):
            {
		LPSHORT lpdx;
		LPSTR	lpch;
		LPRECT	lprt;

		lprt = (lpMR->rdParm[3] & (ETO_OPAQUE|ETO_CLIPPED)) ? (LPRECT)&lpMR->rdParm[4] : 0;
		lpch = (LPSTR)&lpMR->rdParm[4] + ((lprt) ?  sizeof(RECT) : 0);

		// dx array starts at next word boundary after char string
		lpdx = (LPSHORT)(lpch + ((lpMR->rdParm[2] + 1) & 0xFFFE));

		/* check to see if there is a Dx array by seeing if 
		   structure ends after the string itself
		*/
		if ((DWORD)((LPSHORT)lpdx - (LPSHORT)(lpMR)) >= lpMR->rdSize)
		    lpdx = NULL;	
		    ExtTextOut(hDC, lpMR->rdParm[1], lpMR->rdParm[0],
				lpMR->rdParm[3], lprt, (LPSTR)lpch,
				lpMR->rdParm[2], lpdx);
                break;
            }

	case	(METATEXTOUT & 255):
	    TextOut(hDC, lpMR->rdParm[lpMR->rdSize-4], lpMR->rdParm[lpMR->rdSize-5], (LPSTR)&lpMR->rdParm[1], lpMR->rdParm[0]);
	    break;

	case	(METAESCAPE & 255):

	    if (!PlayIntoAMetafile(lpMR, hDC))
	    {
		if (lpMR->rdParm[0] != MFCOMMENT) 
		    Escape(hDC, lpMR->rdParm[0], lpMR->rdParm[1], 
				(LPSTR)&lpMR->rdParm[2], (LPSTR) NULL);
	    }
	  break;

	case	(METAFRAMEREGION & 255):
	    if ((hRgn = lpHandleTable->objectHandle[lpMR->rdParm[0]])
	        && (hBrush = lpHandleTable->objectHandle[lpMR->rdParm[1]]))
		FrameRgn(hDC, hRgn, hBrush, lpMR->rdParm[3], lpMR->rdParm[2]);
	    break;

	case	(METAPAINTREGION & 255):
	    if (hRgn = lpHandleTable->objectHandle[lpMR->rdParm[0]])
		PaintRgn(hDC, hRgn);
	    break;

	case	(METAINVERTREGION & 255):
	    if (hRgn = lpHandleTable->objectHandle[lpMR->rdParm[0]])
		InvertRgn(hDC, hRgn);
	    break;

	case	(METAFILLREGION & 255):
	    if ((hRgn = lpHandleTable->objectHandle[lpMR->rdParm[0]])
		   && (hBrush = lpHandleTable->objectHandle[lpMR->rdParm[1]]))
		FillRgn(hDC, hRgn, hBrush);
	    break;

#ifdef DEADCODE
#ifdef GDI104
	case	(METADRAWTEXT & 255):
	    MFDrawText(hDC, (LPPOINT)&lpMR->rdParm[6], lpMR->rdParm[1],
			(LPPOINT)&lpMR->rdParm[2], lpMR->rdParm[0]);
	    break;
#endif
#endif

/*
!!! in win2, METACREATEREGION records contained an entire region object, 
!!! including the full header.  this header changed in win3.  
!!!
!!! to remain compatible, the region records will be saved with the
!!! win2 header.  here we read a win2 header with region, and actually
!!! create a win3 header with same region internals
*/

/* 
!!! OBJECT numbers have changed in 3.1. A region object had a number of 6 and
!!! that has been changed to 4F4CH in 3.1. To maintain backward compatibility,
!!! METACREATEREGION records will still be created with the old object number.
!!! Here, we will convert the object number back to 4F4CH.
!!! -amitc- 9/5/91.
*/

	case	(METACREATEREGION & 255):
	    {
		HANDLE		hRgn;
		RGN		*pRgn;
		REGISTER INTEGER *pWord;
		WORD		iChar;
		WORD FAR	*lpTemp;

		iChar = LOWORD(lpMR->rdSize)*2 - sizeof(WIN2OBJHEAD)
				- RECHDRSIZE;		// rdSize is DWORD...
// Fix alloc for rgndata
		_asm {
		    push ds
		    mov  ds,rgn_data
		}
		if (hRgn = LocalAlloc(LMEM_MOVEABLE | LMEM_ZEROINIT,
						iChar + sizeof(ILOBJHEAD))) {
		    pRgn = (RGN *)LMHtoP(hRgn);
		    pWord = (INTEGER *)pRgn;

		    lpTemp = (WORD FAR *)&lpMR->rdParm[0];
		    for (i = sizeof(WIN2OBJHEAD) >> 1; i--;
				     *pWord++ = *lpTemp++);

		    /* change the object number back to the new value -amitc.*/
		    ((WIN2OBJHEAD *)((BYTE *)pWord - sizeof (WIN2OBJHEAD)))->w2ObjType
		    	= OBJ_RGN ;

		    pRgn->rgnHead.ilObjMetaList = 0;

		    pWord = (INTEGER *)((BYTE *)pRgn + sizeof(ILOBJHEAD));
		    for (i = iChar >> 1; i--; *pWord++ = *lpTemp++) ;
		    _asm {
			pop  ds
			push ds
		    }
		    AddToHandleTable(lpHandleTable, hRgn, noObjs);
		}
		_asm {
		    pop  ds
		}
	    }
	    break;

	case (METADELETEOBJECT & 255):
	    {
		HANDLE h;

		if (h = lpHandleTable->objectHandle[lpMR->rdParm[0]]) {
		    DeleteObject(h);
		    lpHandleTable->objectHandle[lpMR->rdParm[0]] = NULL;
		}
	    }
	    break;

	case (METACREATEPALETTE & 255):
	    if (hObject = CreatePalette((LPLOGPALETTE)&lpMR->rdParm[0]))
		AddToHandleTable(lpHandleTable, hObject, noObjs);
	    break;

	case (METASELECTPALETTE & 255):
	    if (hPal = lpHandleTable->objectHandle[lpMR->rdParm[0]])
		(*lpfnSelectPal)(hDC, hPal, 0);
	    break;

	case (METAREALIZEPALETTE & 255):
	    (*lpfnRealizePal)(hDC);
	    break;

	case (METASETPALENTRIES & 255):
		// We know palette being set is current palette
	    SetPaletteEntries(pDC->dchPal, lpMR->rdParm[0], lpMR->rdParm[1], 
	    				(LPPALETTEENTRY)&lpMR->rdParm[2]);
	    break;

	case (METAANIMATEPALETTE & 255):
	    AnimatePalette(pDC->dchPal, lpMR->rdParm[0], lpMR->rdParm[1],
	    				(LPPALETTEENTRY)&lpMR->rdParm[2]);
	    break;

	case (METARESIZEPALETTE & 255):
	    ResizePalette(pDC->dchPal, lpMR->rdParm[0]);
	    break;

	case (METASETDIBTODEV & 255):
	    {
	    	LPBITMAPINFOHEADER lpBitmapInfo;
		WORD ColorSize;

		// If playing into another metafile, do direct copy
		if (PlayIntoAMetafile(lpMR, hDC))
		    goto DontReallyPlay;

	    	lpBitmapInfo = (LPBITMAPINFOHEADER)&(lpMR->rdParm[9]);
		if (lpBitmapInfo->biClrUsed) {
		    ColorSize = ((WORD)lpBitmapInfo->biClrUsed) *
		    		  (lpMR->rdParm[0] == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : 
		    			sizeof(WORD));
		}
		else if (lpBitmapInfo->biBitCount == 24) ColorSize = 0;
		else ColorSize = (1 << lpBitmapInfo->biBitCount) *
		    		  (lpMR->rdParm[0] == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : 
		    			sizeof(WORD));

		ColorSize += sizeof(BITMAPINFOHEADER);

	    	SetDIBitsToDevice(hDC, lpMR->rdParm[8], lpMR->rdParm[7],
	    			lpMR->rdParm[6], lpMR->rdParm[5],
	    			lpMR->rdParm[4], lpMR->rdParm[3],
	    			lpMR->rdParm[2], lpMR->rdParm[1],
				(BYTE FAR *)(((BYTE FAR *)lpBitmapInfo) + ColorSize),
				(LPBITMAPINFO) lpBitmapInfo,
	    			lpMR->rdParm[0]);
DontReallyPlay:;
	    }
	    break;

	case (METASTRETCHDIB & 255):
	    {
	    	LPBITMAPINFOHEADER lpBitmapInfo;
		WORD ColorSize;

		// if playing into another metafile, do direct copy
		if (PlayIntoAMetafile(lpMR, hDC))
		    goto DontReallyPlay2;
	    	lpBitmapInfo = (LPBITMAPINFOHEADER)&(lpMR->rdParm[11]);
		if (lpBitmapInfo->biClrUsed)
		    ColorSize = ((WORD)lpBitmapInfo->biClrUsed) *
		    		  (lpMR->rdParm[2] == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : sizeof(WORD));
		else if (lpBitmapInfo->biBitCount == 24) ColorSize = 0;
		else ColorSize = (1 << lpBitmapInfo->biBitCount) *
		    		  (lpMR->rdParm[2] == DIB_RGB_COLORS ? 
		    	  		sizeof(RGBQUAD) : sizeof(WORD));
		ColorSize += sizeof(BITMAPINFOHEADER);
	    	StretchDIBits(hDC, lpMR->rdParm[10], lpMR->rdParm[9],
	    			lpMR->rdParm[8], lpMR->rdParm[7],
	    			lpMR->rdParm[6], lpMR->rdParm[5],
	    			lpMR->rdParm[4], lpMR->rdParm[3],
				(BYTE FAR *)(((BYTE FAR *)lpBitmapInfo) + ColorSize),
				(LPBITMAPINFO) lpBitmapInfo,
	    			lpMR->rdParm[2],
				MAKELONG(lpMR->rdParm[1], lpMR->rdParm[0]));
DontReallyPlay2:;
	    }
	    break;

	/***************************************************************
	  The metaFunction table now contains 3 possible values:
		0    = Case not resolved yet
		-1   = Windows 3.0 does not recognize this magic #
		addr = Address of function is already here
	****************************************************************/
	default:
	    {
		FARPROC lpProc;
		UINT newMagic;

		if (!(lpProc = metaFunction[magic & 0x00ff])) {
			newMagic = magic & 0x00ff;
			if (newMagic >= (METASETTEXTALIGN & 0x00ff))
				newMagic += 300;
			if (ReadMetaMagicList(magic & 0x00ff)) {
				lpProc = metaFunction[magic & 0x00ff] = 
					GetProcAddress(hGDIModule,
						(FARP)((DWORD)newMagic));
			}
			else {
				metaFunction[magic & 0x00ff] = (FARPROC) -1;
				lpProc = (FARPROC) -1;
			}
		}
		if (lpProc != (FARPROC) -1) {
			CallMetaFunction(hDC, lpProc, magic>>8,
					(WORD FAR*)lpMR->rdParm);
		}
	    }
	    break;

    } /* Switch */
    if (bExtraSel) FreeSelectorBlock((LPSTR)lpMR);
}

#pragma optimize("",on)		/* Turn all optimizations back on. */

/*------------------------------------------------------------------*\
*
* void NEAR AddToHandleTable(LPHANDLETABLE lpHandleTable, HANDLE hObject,
*			WORD noObjs)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  July 30, 1991 -by- Murray Sargent III
*	added this comment block, etc.
*
\*------------------------------------------------------------------*/

void NEAR AddToHandleTable(LPHANDLETABLE lpHandleTable, HANDLE hObject,
			WORD noObjs)
{
    REGISTER	WORD	i;

// linear search through table for first open slot
    for (i = 0; ((lpHandleTable->objectHandle[i] != NULL) && (i < noObjs));
	    ++i);
    if (i < noObjs) lpHandleTable->objectHandle[i] = hObject;	// OK index
    else FatalExit(METAEXITCODE);	// Why can't we store the handle?
}


/*------------------------------------------------------------------*\
*
* WORD NEAR GetFileNumber(LPMETAFILE lpMF)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  July 30, 1991 -by- Murray Sargent III
*	added this comment block, etc.
*
\*------------------------------------------------------------------*/

WORD NEAR GetFileNumber(LPMETAFILE lpMF)
{
    WORD	fileNumber;

    if (!(fileNumber = lpMF->MetaFileNumber)) {
	if ((fileNumber = OpenFile((LPSTR) lpMF->MetaFileBuffer.szPathName,
				   (LPOFSTRUCT) &(lpMF->MetaFileBuffer),
				   OF_PROMPT | OF_REOPEN | READ)
		    ) != -1) {
	    _llseek(fileNumber, lpMF->MetaFilePosition, 0);
		// need to update MetaFileNumber for floppy files -- amitc
	    lpMF->MetaFileNumber = fileNumber ;
	}
    }
    return fileNumber;
}


/*------------------------------------------------------------------*\
*
* BOOL FAR PASCAL IsValidMetaFile(HANDLE);
*
* if this is a valid metafile we will save version in a global variable
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  July 30, 1991 -by- Murray Sargent III
*	added this comment block, etc.
*
\*------------------------------------------------------------------*/

BOOL FAR PASCAL	IsValidMetaFile(HANDLE hMetaData)
{
    LPMETADATA	    lpMetaData;
    BOOL            sts = FALSE;

    if (hMetaData && (lpMetaData = (LPMETADATA) GDIGLOBALLOCK(hMetaData))) {
        sts = (lpMetaData->dataHeader.mtType == MEMORYMETAFILE ||
		   lpMetaData->dataHeader.mtType == DISKMETAFILE) &&
              (lpMetaData->dataHeader.mtHeaderSize == HEADERSIZE) &&
              ((lpMetaData->dataHeader.mtVersion ==METAVERSION) ||
		   (lpMetaData->dataHeader.mtVersion ==METAVERSION100)) ;
        GDIGLOBALUNLOCK(hMetaData);
    }
    return sts;
}

#define	INITIALBUFFERSIZE	16384

/*------------------------------------------------------------------*\
*
* HANDLE FAR AllocBuffer(WORD FAR *iBufferSize)
*
* Allocates a buffer as "large" as possible
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  July 30, 1991 -by- Murray Sargent III
*	added this comment block, etc.
*
\*------------------------------------------------------------------*/

HANDLE FAR AllocBuffer(WORD FAR *iBufferSize)
{
    register int	iCurBufferSize = INITIALBUFFERSIZE;
    HANDLE		hBuffer;

    while (!(hBuffer = GlobalAlloc(GMEM_MOVEABLE |
			       GMEM_NODISCARD, (LONG) iCurBufferSize)) 
		&& iCurBufferSize)
	iCurBufferSize >>= 1;
    *iBufferSize = iCurBufferSize;
    return (iCurBufferSize) ? hBuffer : NULL;
}


/*------------------------------------------------------------------*\
*
* HANDLE CreateBitmapForDC (HDC hMemDC, LPBITMAPINFOHEADER lpDIBInfo) 
*
* This routine takes a memory device context and a DIB bitmap, creates a
* compatible bitmap for the DC and fills it with the bits from the DIB
* converting to the device dependent format). The pointer to the DIB bits
* start immediately after the color table in the INFO header.				    **
* 													                                  **
* The routine returns the handle to the bitmap with the bits filled in if
* everything goes well else it returns NULL.									    **
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  July 30, 1991 -by- Murray Sargent III
*	added this comment block, etc.
*
\*------------------------------------------------------------------*/

HANDLE CreateBitmapForDC (HDC hMemDC, LPBITMAPINFOHEADER lpDIBInfo) 
{
    HBITMAP	hBitmap  ;
    BYTE FAR *lpDIBits ;

	/* preserve monochrome if it started out as monochrome
	** and check for REAL Black&white monochrome as opposed 
	** to a 2-color DIB
	*/
    if (IsDIBBlackAndWhite(lpDIBInfo))
	hBitmap = CreateBitmap ((WORD)lpDIBInfo->biWidth, 
				(WORD)lpDIBInfo->biHeight,
				1,1, (LPSTR) NULL);
    else			// otherwise, make a compatible bitmap
	hBitmap = CreateCompatibleBitmap (hMemDC,
	                (WORD)lpDIBInfo->biWidth, 
			(WORD)lpDIBInfo->biHeight);
    if (!hBitmap) goto CreateBitmapForDCErr ;

	// take a pointer past DIB header to start of color table
    lpDIBits = (BYTE FAR *) lpDIBInfo + sizeof (BITMAPINFOHEADER) ;
	// take pointer past color table
    lpDIBits += GetSizeOfColorTable (lpDIBInfo) ;

	// get bits from DIB into Bitmap
    if (!SetDIBits(hMemDC, hBitmap, 0, (WORD)lpDIBInfo->biHeight, lpDIBits,
	                (LPBITMAPINFO)lpDIBInfo, 0)) {
	DeleteObject(hBitmap);
	goto CreateBitmapForDCErr ;
    }
    return (hBitmap) ;

CreateBitmapForDCErr:
	return NULL ;				// returm failure for function
}

/*------------------------------------------------------------------*\
*
* WORD NEAR GetSizeOfColorTable (LPBITMAPINFOHEADER lpDIBInfo)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  July 30, 1991 -by- Murray Sargent III
*	added this comment block, etc.
*
\*------------------------------------------------------------------*/

WORD NEAR GetSizeOfColorTable (LPBITMAPINFOHEADER lpDIBInfo)
{
    if (lpDIBInfo->biClrUsed)		// Could biClrUsed be > 32K
	return (WORD)lpDIBInfo->biClrUsed * sizeof(RGBQUAD);

    switch (lpDIBInfo->biBitCount)
	{
	    case 1:
		return (2 * sizeof (RGBQUAD)) ;

	    case 4:
		return (16 * sizeof (RGBQUAD)) ;

	    case 8:
		return (256 * sizeof (RGBQUAD)) ;

	    default:
		return 0 ;
	}
}

