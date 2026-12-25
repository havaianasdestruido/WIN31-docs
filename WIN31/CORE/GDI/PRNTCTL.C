//----------------------------------------------------------------------------//
// Filename:	prntctl.c						      //
//									      //
// Segment:	ESC							       //
//									      //
// Print control routines
//									      //
// API:
//									      //
// StartDoc()
// EndDoc()
// AbortDoc()								      //
// StartPage()
// EndPage()								      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// History:								      //
// 9/20/90:	Created - Lin Shaw [LinS]				      //
//----------------------------------------------------------------------------//

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdipfont.inc"
#include    "gdiinfo.inc"
#include    "gdidc.inc"
#include    "gdiesc.inc"
#include    "gdiobj.inc"
#include    "gdimeta.inc"
#include    "gdipal.inc"
#include    "gdibitm.inc"
#include    "gdibrush.inc"
#include    "gdilfont.inc"
#include    "gdirgn.inc"
#include    "gdipen.inc"
#include    "gdi.h"

// Will think of a better place to put it
typedef struct {
    short   cbSize;
    LPSTR   lpszDocName;
    LPSTR   lpszOutput;
    }	DOCINFO, FAR * LPDOCINFO;


//----------------------------------*StartDoc*--------------------------------//
// Actions:	This routine replaces the STARTDOC escape		      //
//		Future home for Metafile spooling code
//
// Parameters:	hDC    Handle to Device Context
//		lpszDoc   Long pointer to null terminated document name string
//
// Histroy:	9/20/90 Created.  Lin Shaw [LinS]
//----------------------------------------------------------------------------//

short	API IStartDoc(hDC, lpDocInfo)
HDC	hDC;
LPDOCINFO   lpDocInfo;
{
    DCTYPE * pDC;

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE))
        return NULL;

    if (ISREALMETAFILE(hDC))
	return Escape(hDC, ESC_STARTDOC, lstrlen(lpDocInfo->lpszDocName), lpDocInfo->lpszDocName, (LPSTR)lpDocInfo);
    //	return CheckMetaFile(METASTARTDOC);

    pDC = (DCTYPE * )LMHtoP(hDC);

    (*(pDC->pLDevice->OEMControl))(pDC->lpPDevice, SETPRINTERDC, (LPSTR)&hDC, (LONG)NULL);
    return (*(pDC->pLDevice->OEMControl))(pDC->lpPDevice, ESC_STARTDOC, lpDocInfo->lpszDocName,
       (pDC->pPDeviceBlock->PhysGDIINFO.dpVersion <= 0x300 ? NULL: (LPSTR)lpDocInfo));
}


//----------------------------------*EndDoc*--------------------------------//
// Actions:	This routine replaces the ENDDOC escape 		    //
//
// Parameters:	hDC    Handle to Device Context
//
// Histroy:	9/20/90 Created.  Lin Shaw [LinS]
//----------------------------------------------------------------------------//

short	API IEndDoc(hDC)
HDC	hDC;
{
    DCTYPE * pDC;

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE))
        return NULL;

    if (ISREALMETAFILE(hDC))
	return CheckMetaFile(METAENDDOC);

    pDC = (DCTYPE * )LMHtoP(hDC);

    return (*(pDC->pLDevice->OEMControl))(pDC->lpPDevice, ESC_ENDDOC, (LONG)NULL, (LONG)NULL);
}

//----------------------------------*AbortDoc*------------------------------//
// Actions:	This routine replaces the AbortPic escape		    //
//
// Parameters:	hDC    Handle to Device Context
//
// Histroy:	9/20/90 Created.  Lin Shaw [LinS]
//----------------------------------------------------------------------------//

short	API IAbortDoc(hDC)
HDC	hDC;
{
    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE))
        return NULL;

    if (ISREALMETAFILE(hDC))
	return CheckMetaFile(METAABORTDOC);

    return Escape(hDC, ABORTPIC, 0, (LONG)NULL, (LONG)NULL);
}


//----------------------------------*StartPage*-------------------------------//
// Actions:	This is a new routine.	It should be called before any output //
//		call is made.
//
// Parameters:	hDC    Handle to Device Context
//
// Histroy:	9/20/90 Created.  Lin Shaw [LinS]
//----------------------------------------------------------------------------//

short	API IStartPage(hDC)
HDC	hDC;
{
    DCTYPE * pDC;

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE))
        return NULL;

    if (ISREALMETAFILE(hDC))
	return CheckMetaFile(METASTARTPAGE);

    pDC = (DCTYPE * )LMHtoP(hDC);

    pDC->DCFlags2 |= NORESETDC;

    return TRUE;
    // set up metafile spooling stuff.
}


//----------------------------------*ENDPAGE*--------------------------------//
// Actions:	This routine replaces the NEWFRAME escape		      //
//		Future home for Metafile spooling code
//
// Parameters:	hDC    Handle to Device Context
//
// Histroy:	9/20/90 Created.  Lin Shaw [LinS]
//----------------------------------------------------------------------------//

short	API IEndPage(hDC)
HDC	hDC;
{
    DCTYPE * pDC;
    short status = TRUE;

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE))
        return NULL;

    if (ISREALMETAFILE(hDC))
	return CheckMetaFile(METAENDPAGE);

    pDC = (DCTYPE * )LMHtoP(hDC);

    // double check - if the APP never called StartPage, return error
    if (!(pDC->DCFlags2 & NORESETDC))
	return -1;

    // App was not banding
    if (!(pDC->DCFlags2 & BANDINGFLAG))
	// playback metafile
	status = Escape(hDC, NEWFRAME, 0, (LONG)NULL, (LONG)NULL);

    pDC->DCFlags2 &= ~(NORESETDC | BANDINGFLAG);

    return status;
}


//----------------------------------*SetAbortProc*--------------------------------//
// Actions:	This routine replaces the SETABORTPROC escape		      //
//
// Parameters:	hDC    Handle to Device Context
//
// Histroy:	9/20/90 Created.  Lin Shaw [LinS]
//----------------------------------------------------------------------------//

short	API ISetAbortProc(hDC, lpFarProc)
HDC	hDC;
FARPROC lpFarProc;
{
#if 0
    DCTYPE * pDC;
#endif

    return Escape(hDC, ESC_SETABORTPROC, 0, (LPSTR)lpFarProc, (LONG)NULL);

#if 0
    (*(pDC->pLDevice->OEMControl))(pDC->lpPDevice, ESC_SETABORTPROC,
		    (HDC FAR *)&hDC, (LONG)NULL);
#endif
}

// really ugly.  the spooler routines include windows.h.  doing so
// it is basically impossible to build C code that dereferences the
// DC structure.  this code does that for us.

short FAR GiveMeThePrinterAtom(HDC hDC)
{
    DCTYPE * pDC;

    pDC = (DCTYPE * )LMHtoP(hDC);

    return pDC->DCPhysAtom;
}

