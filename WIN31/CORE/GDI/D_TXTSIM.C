//  This file is the DBCS version of TEXTSIMS.C.  It's a separate file
//  because the many #ifdefs would clutter up the English version too
//  much.
//
//  This particular version was produced by merging the English TEXTSIMS.C
//  as of 12/09/91 with the code from Japanese Win 3.0a.  Done by Takeshih
//  of MSKK.
//
//  The English TEXTSIMS.C has changed since 12/09/91.	The changes are NOT
//  reflected here yet because AmitC said there will be some major rewrites.
//  So we will wait until that settles down before updating this file.
//
//  -BenT   06-Jan-1992

/****************************Module*Header******************************\
*
* Module Name: textsims.c
*
* GDI text simulation routines.
*
* BOOL FAR PASCAL TextSimulations  (HDC hDC, INTEGER Simulations,
*				    LPCLIENTTEXTDATA lpClientData, 
*				    INTEGER FontHeight, INTEGER FontAscent,
*				    INTEGER FontIntLead)
* DWORD API	  ExtGetTextExtent (HDC hDC, LPSTR lpString, WORD nCount,
*				    LPSHORT lplogdx, LPSHORT lpdevdx)
* BOOL FAR PASCAL SimExtTextOut    (HDC hdc, INTEGER xPos, INTEGER yPos,
*			            WORD options, LPRECT lpRect, LPSTR lpString,
*			            INTEGER nCount, LPSHORT lpdx)
*
*
* Created: 1984
* Author: Ed Mills
*
* Copyright (c) 1984, 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
*
\***********************************************************************/

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gdixform.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdipfont.inc"
#include    "gdilfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdirgn.inc"
#include    "gdifeng.inc"
#include    "gdipal.inc"
#include    "gdi.h"

typedef struct {
    INTEGER x;                  /* order of these fields is             */
    INTEGER y;                  /* important                            */
    RECT    rtOpaque;
    LPRECT  lprtOpaque;
    WORD    options;
    INTEGER Count;
    RECT    outRect;
    LPSTR   lpString;
    LPSHORT lpdx;
#ifdef	DBCS_VERT
    INTEGER nAngle;
#endif
} CLIENTTEXTDATA;

typedef struct	{
    WORD    wCount;
    POINT   ptPts[5];
} POLYPOINTS;


typedef CLIENTTEXTDATA  *PCLIENTTEXTDATA;
typedef CLIENTTEXTDATA  FAR *LPCLIENTTEXTDATA;

DWORD FAR PASCAL GetBasicExtent(HDC, BYTE FAR *, INTEGER,INTEGER, LPSHORT);

DWORD FAR PASCAL GetNearestColor(HDC, DWORD);
DWORD FAR PASCAL EngineGetBasicExtentFar(DCTYPE *, LPSTR, LPSHORT, INTEGER);
DWORD FAR PASCAL EngineGetBasicExtent1to1(DCTYPE *, LPSTR, LPSHORT, INTEGER);
BOOL API ExtTextOut(HDC, INTEGER, INTEGER, WORD, LPRECT,
			LPSTR, INTEGER, LPSHORT);
WORD FAR PASCAL IsColorPaletteBased(HDC, DWORD);
short FAR PASCAL PolyLineGutsAlt(HDC,LPPOINT,INTEGER);
void FAR PASCAL TextOutput(HDC, DCTYPE *, LPRECT, LPCLIENTTEXTDATA);
VOID FAR PASCAL TextWalk(HDC, DCTYPE *, RGNSTATE FAR *, LPCLIENTTEXTDATA);
DWORD FAR PASCAL VectTextOutput(HDC hDC, INTEGER xPos, INTEGER yPos,
			LPSTR lpString, INTEGER Count, LPINT lpDX, BOOL bDraw);
INTEGER FAR PASCAL RSin(short, short);	    // in TRIG.ASM
INTEGER FAR PASCAL RCos(short, short);	    // in TRIG.ASM
INTEGER FAR XTrans(HDC hDC, INTEGER Xvalue);
INTEGER FAR YTrans(HDC hDC, INTEGER Yvalue);
#ifdef	DBCS
BOOL FAR PASCAL IsDBCSLeadByte(BYTE);
#endif
#ifdef	DBCS_VERT
DWORD FAR PASCAL GetSimExtent(HDC, LPSTR, INTEGER, INTEGER, LPSHORT);

#define ANGLE_0		0
#define ANGLE_90	1
#define ANGLE_180	2
#define ANGLE_270	3
#define ANGLE_VERT	0x01	// mask pattern
#endif

#define MAXVECTWIDTH 512	/* max width to use for vector font space */

/**************************Public*Routine*******************************\
*
* BOOL FAR PASCAL TextSimulations(HDC hDC, INTEGER Simulations,
*				  LPCLIENTTEXTDATA lpClientData, 
*				  INTEGER FontHeight, INTEGER FontAscent,
*				  INTEGER FontIntLead)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*     July 30, 1991	    -by-    Murray Sargent III [v-murrs]
* Redirected region references to a based segment and added comments...
*     17-Jul-1991 12:00:00  -by-    Jean-Francois Peyroux [jeanp]
* Get underline and strikout position from the t2 file if engine font.
*     19-Oct-1986 12:00:00  -by-    Rao Remala  [raor]
* Edited
*     10-Jan-1985 12:00:00  -by-    Scott McGregor
* Edited
*        1984 12:00:00  -by-    Ed Mills
* Creation
\***********************************************************************/

BOOL FAR PASCAL TextSimulations(HDC hDC, INTEGER Simulations,
				LPCLIENTTEXTDATA lpClientData, 
				INTEGER FontHeight, INTEGER FontAscent,
				INTEGER FontIntLead)
{
    INTEGER		Embolden;
    INTEGER             BasicWidth, BasicHeight;
    INTEGER             StrikeSize;
    DWORD               BasicExtent;
    INTEGER		BoldCount;
    INTEGER             IRow;
    INTEGER             iPass;
    INTEGER             OldbkMode;
    INTEGER		OldCount;
    INTEGER             Ascent, ScaleAscent, LineOffset, IntLeading;
    INTEGER             OldRop2;
    HANDLE              OldPen = NULL;
    HANDLE              NewPen = NULL;
    INTEGER             XPos;
    INTEGER             YPos;
    REGISTER DCTYPE     * pDC;
    RGNSTATE            State;
    BPRGN		pRaoClip;
    POINT               LineBuffer[2];
    LPSTR		lpOldString;
#ifdef	DBCS_VERT
    INTEGER             nAngle;
    INTEGER             IEnd;
    INTEGER		RelPosH0, RelPosH1, RelPosW0, RelPosW1;
#endif

    pDC = (DCTYPE *)LMHtoP(hDC);
    pRaoClip = LMHtoBP(pDC->hRaoClip);

#ifdef	DBCS_VERT
#ifdef	DBCS_WIFE
	// check device capability of rotation
	if (lpClientData->nAngle != ANGLE_0) {
	    if ((((GDIINFO *)pDC->pPDeviceBlock)->dpText & TC_CR_ANY ) == 0 
	      && !(((PHYSFONTTYPE FAR *)pDC->lpPFont)->dfType
						    & PF_EXTERNAL_FONT) 
	      &&  (((PHYSFONTTYPE FAR *)pDC->lpPFont)->dfType & 3)
						    != PF_VECTOR_TYPE) {
		// need to simulation
		return( FALSE );
	    }
	}
#endif	// DBCS_WIFE
#endif	// DBCS_VERT

    //	Find out what we need to simulate
    //	We make raster characters one pel wider when we embolden them 
    //  But not if the user specifies the distance for us

    Embolden  = (Simulations & TC_EA_DOUBLE ? 1 : 0);
    if (Embolden && !(lpClientData->lpdx)) pDC->phDrwMode.CharExtra++;

    // Find out how high and wide basic string is
    if (pDC->DCFlags2 & deFont) {     // Find out how big the basic string is
	BasicExtent=EngineGetBasicExtent1to1(pDC,
			lpClientData->lpString, lpClientData->lpdx,
			lpClientData->Count);
	BasicWidth  = LWORD(BasicExtent);
	BasicHeight = HWORD(BasicExtent);
    }
    else {
	BasicExtent = GetBasicExtent(hDC, lpClientData->lpString,
				  lpClientData->Count, 0, lpClientData->lpdx);
	BasicWidth  = LWORD(BasicExtent) >> pDC->PostScaleX;
	BasicHeight = HWORD(BasicExtent) >> pDC->PostScaleY;
    }

#ifdef	DBCS_VERT
    // if it was errored, need to rotate simulation
    if (BasicExtent == 0x80000000L) {
	--pDC->phDrwMode.CharExtra;
	return(FALSE);
    }

    // set escapement direction
    nAngle = (((FONTTRANSTYPE*)pDC->pPFontTrans)->ftEscapement / 900 % 4);

    if (nAngle & ANGLE_VERT) {
	INTEGER	t;

	t = BasicWidth;
	BasicWidth = BasicHeight;
	BasicHeight = t;
    }
#endif	// DBCS_VERT

#if 0
// If width is only because of extra we added for emboldening,
// then it's not really there.
    if ((BasicWidth == lpClientData->Count) && Embolden) BasicWidth = 0;
#endif

    OldbkMode = pDC->phDrwMode.bkMode;     // Save current background mode
    XPos = lpClientData->x;
    YPos = lpClientData->y;

    // Till before 10/22/91, we would do the opaquing rectangle in a 
    // completely separate pass at this point and do the textsimualtion
    // later. This caused much flashing. Now this extra pass has been 
    // elliminated. We will do opaquing while doing the first pass through
    // the string. We need an extra pass for emboldenig, and, this pass will
    // be done without the ETO_OPAQUE option
    //
    // -amitc- 10/22/91.

/* 
** if we are emboldening, we need to clean up the leftmost column from the
** second strinke which will be done in transparent mode.  basically, we
** need to fill in the column in opaque mode.  we do this without loading
** up the code that does lines by writing out a single space starting at
** that point.
*/
    if (Embolden && (OldbkMode == OPAQUE) && BasicWidth) {
	OldCount = lpClientData->Count;
	lpClientData->Count = 1;
	lpOldString = lpClientData->lpString;
	lpClientData->lpString = (LPSTR)" ";		// the filler

	    // we need to do an italic space if italics being done
	TextSimulations(hDC, ((Simulations & TC_IA_ABLE) ? TC_IA_ABLE : 0),
			lpClientData, FontHeight, FontAscent, FontIntLead);
	lpClientData->lpString = lpOldString;
	lpClientData->Count = OldCount;
    }

// now do the actual emboldening and italicizing
    for (BoldCount = Embolden; BoldCount >= 0; BoldCount--) {
	/* If this is the second strike of an emboldened string,
	   we want to make sure the bkMode is transparent. 
	   Also, we will reset the ~ETO_OPAQUE bit for the
	   second pass. See comments by -amitc-, above. */
	if (BoldCount != Embolden)			    // second strike
	{
            pDC->phDrwMode.bkMode = TRANSPARENT;
	    lpClientData->options &= ~ETO_OPAQUE;
	}
	if ((Simulations & TC_IA_ABLE)) 
	{
	    // If there is an opaquing rectangle, we will be drawing it 
	    // now (there will be no opaquing rectangle for the second
	    // emboldening pass). To do this, we will be shearing the 
	    // 2 scan italic slices by seting the cliprect for all inside
	    // slices to 2 scans. For the very first slice, the bottom of
	    // intersection rect would be set to rgnBBOX.bottom and for the
	    // very first slice, the top would be set to rgnBBOX.top. The 
	    // left and right of the intersection rect would always be 
	    // rgnBBOX.left and rgnBBOX.right respectively.
	    //
	    // -amitc- 10/23/91.

#ifdef	DBCS_VERT
            State.rgsInterRect        = pRaoClip->rgnBBox ;
#else
            State.rgsInterRect.left   = pRaoClip->rgnBBox.left ;
            State.rgsInterRect.right  = pRaoClip->rgnBBox.right;
#endif

            for (IRow = 0; IRow < BasicHeight; IRow += 2) 
	    {
#ifdef	DBCS_VERT
		if (nAngle & ANGLE_VERT) {
		    lpClientData->y = YPos +
				(nAngle == ANGLE_90 ? -BoldCount : BoldCount) +
				(BasicHeight-IRow-1) / 2;
		    State.rgsInterRect.left   = XPos +
				(nAngle == ANGLE_90 ? IRow : - IRow - 1);
		    State.rgsInterRect.right  = XPos +
				(nAngle == ANGLE_90 ? IRow + 2: - IRow + 1);
		} else {
		    lpClientData->x = XPos +
				(nAngle == ANGLE_0 ? BoldCount : -BoldCount) +
				(BasicHeight-IRow-1) / 2;
		    if (IRow)
		       State.rgsInterRect.top    = YPos +
				(nAngle == ANGLE_0 ? IRow : - IRow - 1);
		    else
		       State.rgsInterRect.top    = pRaoClip->rgnBBox.top ;
		    if (IRow+2 < BasicHeight)
		       State.rgsInterRect.bottom = YPos +
				(nAngle == ANGLE_0 ? IRow + 2: - IRow + 1);
		    else
		       State.rgsInterRect.bottom = pRaoClip->rgnBBox.bottom ;
		}
#else	// DBCS_VERT
		lpClientData->x = XPos+BoldCount + (BasicHeight-IRow-1) / 2;
		if (IRow)
                   State.rgsInterRect.top    = YPos + IRow;
		else
                   State.rgsInterRect.top    = pRaoClip->rgnBBox.top ;
		if (IRow+2 < BasicHeight)
                   State.rgsInterRect.bottom = YPos + IRow + 2;
		else
                   State.rgsInterRect.bottom = pRaoClip->rgnBBox.bottom ;
#endif	// DBCS_VERT

                State.rgsFlags = DOINTERSECTION;
		TextWalk(hDC, pDC, (RGNSTATE FAR * ) & State,
			 (LPCLIENTTEXTDATA)lpClientData);
            }
        }
        else 
	{
#ifdef	DBCS_VERT
	    if (nAngle & ANGLE_VERT)
		lpClientData->y = YPos + (nAngle == ANGLE_90 ? -BoldCount
							    :  BoldCount);
	    else
		lpClientData->x = XPos + (nAngle == ANGLE_0 ?  BoldCount
							   : -BoldCount);
#else
	    lpClientData->x = XPos + BoldCount;
#endif

	    // The driver does the italicizing. We will modify the 
	    // clipping region at all. This will make sure that, if
	    // there is an opaquing rectangle, it will get drawn in 
	    // the first pass.
	    //
	    // -amitc- 10/23/91.

	    State.rgsFlags = DOINTERSECTION;
            State.rgsInterRect = pRaoClip->rgnBBox;

	    if (pRaoClip->rgnSize != sizeof(RGN))
		TextWalk(hDC, pDC, (RGNSTATE FAR * ) & State,
			 (LPCLIENTTEXTDATA)lpClientData);
	    else TextOutput(hDC, (DCTYPE * )pDC, (BPRECT)&(pRaoClip->rgnBBox),
			    lpClientData);
        }

	if (BoldCount != Embolden)		/* second strike */
            pDC->phDrwMode.bkMode = OldbkMode;
    }

    // Now we deal with underline and strikeout

    if ((Simulations & (TC_UA_ABLE | TC_SO_ABLE)) && BasicWidth) {
	BOOL bTrueType = pDC->DCFlags2 & deFont;
	short wEscapement;
	if((pDC->DCFlags2 & dfFont) &&
#ifdef	DBCS_WIFE
	    ((((PHYSFONTTYPE FAR *)pDC->lpPFont)->dfType & 0x03) == 0x03))
#else
	    (((PHYSFONTTYPE FAR *)pDC->lpPFont)->dfType & 0x03 == 0x03))
#endif
	    bTrueType=TRUE;
	if(bTrueType)
	    wEscapement=((EREALIZEDFONT FAR *)pDC->lpPFont)->erEscapement;
        StrikeSize = ((BasicHeight > 12) ? BasicHeight / 12 : 1);
        if (!(NewPen = CreatePen(0, 0, pDC->phDrwMode.LTextColor)))
            goto NOPEN;
        if (!(OldPen = SelectObject(hDC, NewPen)))
            goto NOSELECTPEN;
	OldRop2 = SetROP2(hDC, R2_COPYPEN);
        Ascent = MulDiv(FontAscent,
                ((FONTTRANSTYPE * )pDC->pPFontTrans)->ftHeight,
                FontHeight);
#ifdef	DBCS_VERT
        ScaleAscent = (Ascent >>
		(nAngle & ANGLE_VERT ? pDC->PostScaleX : pDC->PostScaleY));
#else
        ScaleAscent = (Ascent >> pDC->PostScaleY);
#endif

	/* since strikeout and underline share a lot of code, they were
	** put in this ugly loop.  one of the lines is done per pass, if
	** there is anything to do in that pass.  on the proper pass, we
	** set up the needed LineOffset, and then the shared drawing code
	** gets executed.
	*/
	for (iPass = 0; iPass < 2; iPass++) {
	    if (iPass == 0 && (Simulations & TC_UA_ABLE)) {
                if (bTrueType) {
		    StrikeSize = ((EREALIZEDFONT FAR *)pDC->lpPFont)->erUnderlineThick;
		    LineOffset = StrikeSize/2+((EREALIZEDFONT FAR *)pDC->lpPFont)->erUnderlinePos;
                }
                else
                  LineOffset = ((ScaleAscent + 1 + StrikeSize <= BasicHeight) ?
                    		ScaleAscent + 1 + (StrikeSize / 2) : 
                    		BasicHeight - ((StrikeSize + 1) / 2));
	    }

	    else if (iPass == 1 && (Simulations & TC_SO_ABLE)) {
                if (bTrueType) {
		    StrikeSize = ((EREALIZEDFONT FAR *)pDC->lpPFont)->erStrikeoutThick;
		    LineOffset = StrikeSize/2+((EREALIZEDFONT FAR *)pDC->lpPFont)->erStrikeoutPos;
              }
              else {
                  IntLeading = MulDiv(FontIntLead,
                   		((FONTTRANSTYPE *)pDC->pPFontTrans)->ftHeight,
                    		FontHeight);

		/* ((Ascent-IntLeading)*2)/3 + IntLeading is the offset
                   from the top of the cell to the strikeout line.
                   (BasicHeight - (IRow-YPos))/2 is the offset to the
                   right of the strikeout line for italic text. */

#ifdef	DBCS_VERT
                  LineOffset = ((((Ascent-IntLeading)*2)/3) + IntLeading)
				>> (nAngle & ANGLE_VERT ? pDC->PostScaleX
							: pDC->PostScaleY);
#else
                  LineOffset = ((((Ascent-IntLeading)*2)/3) + IntLeading)
				>> pDC->PostScaleY;
#endif
              }
	    }

	    else	// draw no lines this pass
	        continue;

	    // There is a line being drawn.  Do it
#ifdef	DBCS_VERT
	    RelPosH0 = LineOffset - (StrikeSize / 2);
	    RelPosH1 = LineOffset + (StrikeSize + 1) / 2;
	    RelPosW0 = ((Simulations & TC_IA_ABLE) ?
			(BasicHeight - RelPosH0) / 2 : 0);
	    RelPosW1 = RelPosW0 + Embolden + BasicWidth;

	    if (nAngle & ANGLE_VERT) {
		if (nAngle == ANGLE_90) {
		    IRow = XPos + RelPosH0;	// ANGLE_90
		    IEnd = XPos + RelPosH1;
		    LineBuffer[0].xcoord = YPos - RelPosW1 - 1;
		    LineBuffer[1].xcoord = YPos - RelPosW0 - 1;
		} else {
		    IRow = XPos - RelPosH1 - 1;	// ANGLE_270
		    IEnd = XPos - RelPosH0 - 1;
		    LineBuffer[0].xcoord = YPos + RelPosW0;
		    LineBuffer[1].xcoord = YPos + RelPosW1;
		}
		if (lpClientData->options & ETO_CLIPPED) {
		    LineBuffer[0].xcoord = MAX(LineBuffer[0]. xcoord,
					       lpClientData->rtOpaque.top);
		    LineBuffer[1].xcoord = MIN(LineBuffer[1]. xcoord,
					       lpClientData->rtOpaque.bottom);
		}
	    } else {
		if (nAngle == ANGLE_0) {
		    IRow = YPos + RelPosH0;	// ANGLE_0	
		    IEnd = YPos + RelPosH1;
		    LineBuffer[0].xcoord = XPos + RelPosW0;
		    LineBuffer[1].xcoord = XPos + RelPosW1;
		} else {
		    IRow = YPos - RelPosH1 - 1;	// ANGLE_180
		    IEnd = YPos - RelPosH0 - 1;
		    LineBuffer[0].xcoord = XPos - RelPosW1 - 1;
		    LineBuffer[1].xcoord = XPos - RelPosW0 - 1;
		}
		if (lpClientData->options & ETO_CLIPPED) {
		    LineBuffer[0].xcoord = MAX(LineBuffer[0]. xcoord,
					       lpClientData->rtOpaque.left);
		    LineBuffer[1].xcoord = MIN(LineBuffer[1]. xcoord,
					       lpClientData->rtOpaque.right);
		}
	    }
#else	// DBCS_VERT
	    IRow = YPos + LineOffset - (StrikeSize / 2);
	    LineBuffer[0].xcoord = XPos + ((Simulations & TC_IA_ABLE) ?
				   (BasicHeight - (IRow - YPos)) / 2 : 0);
	    LineBuffer[1].xcoord = Embolden+BasicWidth+LineBuffer[0].xcoord;
	    if (lpClientData->options & ETO_CLIPPED) {
	        LineBuffer[0].xcoord = MAX(LineBuffer[0]. xcoord,
					   lpClientData->rtOpaque.left);
	        LineBuffer[1].xcoord = MIN(LineBuffer[1]. xcoord,
					   lpClientData->rtOpaque.right);
	    }
#endif	// DBCS_VERT

	    // draw underline/strikeout.  Make sure it's not clipped first
	    if (LineBuffer[0].xcoord < LineBuffer[1].xcoord) {
		if (bTrueType && wEscapement) {
		    short nOffset=IRow-YPos;
		    int nExtX=LineBuffer[1].xcoord-LineBuffer[0].xcoord;
		    POLYPOINTS ppPts;
		    HANDLE hTextColoredBrush;
		    DWORD dwTextColor=GetTextColor(hDC);

		    if(!IsColorPaletteBased(hDC, dwTextColor))
			dwTextColor=GetNearestColor(hDC, dwTextColor);
		    hTextColoredBrush=SelectObject(hDC, CreateSolidBrush(dwTextColor));

		    if((--StrikeSize) < 0)
			StrikeSize=0;
		    ppPts.wCount=4;
		    ppPts.ptPts[2].xcoord = ppPts.ptPts[3].xcoord =
			RSin(MulDiv(StrikeSize,
			((EREALIZEDFONT FAR *)pDC->lpPFont)->erHorizRes,
			((EREALIZEDFONT FAR *)pDC->lpPFont)->erVertRes), wEscapement);
		    ppPts.ptPts[2].ycoord = ppPts.ptPts[3].ycoord =
			RCos(StrikeSize, wEscapement);
		    ppPts.ptPts[1].ycoord = -(RSin(MulDiv(nExtX,
			((EREALIZEDFONT FAR *)pDC->lpPFont)->erVertRes,
			((EREALIZEDFONT FAR *)pDC->lpPFont)->erHorizRes),
			wEscapement));
		    ppPts.ptPts[1].xcoord = RCos(nExtX, wEscapement);
		    ppPts.ptPts[0].xcoord =
			LineBuffer[0].xcoord+RSin(MulDiv(nOffset,
			((EREALIZEDFONT FAR *)pDC->lpPFont)->erHorizRes,
			((EREALIZEDFONT FAR *)pDC->lpPFont)->erVertRes), wEscapement);
		    ppPts.ptPts[0].ycoord =
			YPos+RCos(nOffset, wEscapement);
		    ppPts.ptPts[1].xcoord += ppPts.ptPts[0].xcoord;
		    ppPts.ptPts[1].ycoord += ppPts.ptPts[0].ycoord;
		    ppPts.ptPts[2].xcoord += ppPts.ptPts[1].xcoord;
		    ppPts.ptPts[2].ycoord += ppPts.ptPts[1].ycoord;
		    ppPts.ptPts[3].xcoord += ppPts.ptPts[0].xcoord;
		    ppPts.ptPts[3].ycoord += ppPts.ptPts[0].ycoord;
		    PolygonGuts2(hDC, (LPPOLY)&ppPts, (LPINT)NULL, WINDING);
		    DeleteObject(SelectObject(hDC, hTextColoredBrush));
		}
		else
#ifdef	DBCS_VERT
		    if (nAngle & ANGLE_VERT) {
			LineBuffer[0].ycoord = LineBuffer[0].xcoord;
			LineBuffer[1].ycoord = LineBuffer[1].xcoord;
			for (;IRow < IEnd; IRow++) {
			    LineBuffer[0].xcoord = LineBuffer[1].xcoord = IRow;
			    if (lpClientData->options & ETO_CLIPPED)
				if (LineBuffer[0].xcoord < 
				    lpClientData->rtOpaque.left
				|| (LineBuffer[0].xcoord >= 
				    lpClientData->rtOpaque.right))
					continue;
			    PolyLineGutsAlt(hDC, (LPPOINT)LineBuffer, 2);
			}
		    } else {
			for (;IRow < IEnd; IRow++) {
			    LineBuffer[0].ycoord = LineBuffer[1].ycoord = IRow;
			    if (lpClientData->options & ETO_CLIPPED)
				if (LineBuffer[0].ycoord < 
				    lpClientData->rtOpaque.top
				|| (LineBuffer[0].ycoord >= 
				    lpClientData->rtOpaque.bottom))
					continue;
			    PolyLineGutsAlt(hDC, (LPPOINT)LineBuffer, 2);
			}
		    }
#else	// DBCS_VERT
		    for (;IRow < YPos+LineOffset+((StrikeSize+1) / 2); IRow++) {
			LineBuffer[0].ycoord = LineBuffer[1].ycoord = IRow;
			if (lpClientData->options & ETO_CLIPPED)
			    if (LineBuffer[0].ycoord < lpClientData->rtOpaque.top
				||(LineBuffer[0].ycoord >= lpClientData->rtOpaque.bottom))
				continue;
			PolyLineGutsAlt(hDC, (LPPOINT)LineBuffer, 2);
		    }
#endif	// DBCS_VERT
            }
	}
    }

    if (NewPen) {
	SetROP2(hDC, OldRop2);
	SelectObject(hDC, OldPen);
NOSELECTPEN:
	DeleteObject(NewPen);
    }

NOPEN:
    if (Embolden && !(lpClientData->lpdx)) pDC->phDrwMode.CharExtra--;

    return TRUE;
}

/**************************Public*Routine*******************************\
*
* DWORD FAR PASCAL ExtGetTextExtent(HDC hDC, LPSTR lpString, WORD nCount,
*				    LPSHORT lplogdx, LPSHORT lpdevdx)
* 
* given a string and a DX array, calculate the extent of the string.
* all coordinates coming in and out are in LOGICAL systems.
*
* basically if the device driver can do this, let it.  otherwise
* compute the width of the string by "walking" it using the character
* widths combined with the DX array values.  if there is no DX array,
* things are even easier.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Monday 11-December-1989 18:21   -by-   Ron Gery [rong]
* Wrote it.
\***********************************************************************/

DWORD FAR PASCAL ExtGetTextExtent(HDC hDC, LPSTR lpString, WORD nCount,
				  LPSHORT lplogdx, LPSHORT lpdevdx)
{
    DCTYPE *pDC;
    TEXTMETRIC MrTM;
    WORD i, DxWidth, RealWidth, CharWidth;
    DWORD extent;
#ifdef	DBCS_VERT
    WORD QuoterAngle;
#endif

//---------------------------------------------------------------------
// IF there is no DX array, THEN call GetTextExtent           
//---------------------------------------------------------------------
    if (!lplogdx) {
	    return(GetTextExtent(hDC,lpString,nCount));
    }

    pDC = (DCTYPE *)LMHtoP(hDC);
    GetTextMetrics(hDC, (TEXTMETRIC FAR *) & MrTM);

#ifdef	DBCS_VERT
    QuoterAngle = ((((FONTTRANSTYPE * )pDC->pPFontTrans)->ftEscapement) / 900)
									    % 4;
#endif

//---------------------------------------------------------------------
// IF the device can't do ExtTextOut OR is a Vector Font THEN
//   COMPUTE extent one character at a time.
// ELSE 
//   IF this is an engine font THEN
//     call EngineGetBasicExtent to get the basic extent of the string.
//   ELSE
//     call GetBasicExtent to get the basic extent of the string.
//   ENDIF
//   CONVERT extent to logical coordinates.
// ENDIF
//---------------------------------------------------------------------        
    
    if ( (!((GDIINFO * )pDC->pPDeviceBlock)->dpRaster & RC_GDI20_OUTPUT) ||
	 (pDC->DCFlags2 & SimVectFont) ) {	    
	 
#ifdef	DBCS
      for (DxWidth = RealWidth = i = 0; i < nCount; ) {
	if (IsDBCSLeadByte(lpString[i])) {
#ifdef	DBCS_VERT
          extent = GetTextExtent(hDC,(LPSTR)&(lpString[i]), 2);
#else
          CharWidth = LWORD(GetTextExtent(hDC,(LPSTR)&(lpString[i]), 2));
#endif
	  DxWidth += lplogdx[i] + lplogdx[i+1];
	  i += 2;
        } else {
#ifdef	DBCS_VERT
          extent = GetTextExtent(hDC,(LPSTR)&(lpString[i]), 1);
#else
          CharWidth = LWORD(GetTextExtent(hDC,(LPSTR)&(lpString[i]), 1));
#endif
	  DxWidth += lplogdx[i];
	  i += 1;
	}
#ifdef	DBCS_VERT
	RealWidth += (QuoterAngle & ANGLE_VERT ? HWORD(extent)
					       : LWORD(extent))
		   - (i < nCount ? MrTM.tmOverhang : 0);
#else
	RealWidth += CharWidth - (i < nCount ? MrTM.tmOverhang : 0);
#endif
	if (DxWidth > RealWidth) RealWidth = DxWidth;
      }
#else	// DBCS
      for (DxWidth = RealWidth = i = 0; i < nCount-1; i++) {
	if (pDC->DCFlags2 & SimVectFont) {
	  CharWidth = LWORD(VectTextOutput(hDC,0,0,
	              (LPSTR)&(lpString[i]),1,(LPSHORT)NULL,FALSE));
        } else {
          CharWidth = LWORD(GetTextExtent(hDC,(LPSTR)&(lpString[i]), 1));
        }
	DxWidth += lplogdx[i];
	RealWidth += CharWidth - MrTM.tmOverhang;
	if (DxWidth > RealWidth) RealWidth = DxWidth;
      }
      if (pDC->DCFlags2 & SimVectFont) {
      extent = VectTextOutput(hDC,0,0,
	                      (LPSTR)&(lpString[i]),1,(LPSHORT)NULL,FALSE);
      } else {
	extent = GetTextExtent(hDC,(LPSTR)&(lpString[i]), 1);
      }
      DxWidth += lplogdx[i];
      RealWidth += LWORD(extent);
      if (DxWidth > RealWidth) RealWidth = DxWidth;
#endif	// DBCS
	

    } else {
	    
        if(pDC->DCFlags2 & deFont) {
	  extent = EngineGetBasicExtentFar(pDC, lpString, lpdevdx, nCount);
	} else {
#ifdef	DBCS_VERT
#ifdef	DBCS_WIFE
	  if( (QuoterAngle != ANGLE_0) 
	  && !(((GDIINFO *)pDC->pPDeviceBlock)->dpText & TC_CR_ANY)
	  && !(((PHYSFONTTYPE FAR *)pDC->lpPFont)->dfType & PF_EXTERNAL_FONT)
	  && (((PHYSFONTTYPE FAR *)pDC->lpPFont)->dfType & 3)
							!= PF_VECTOR_TYPE ) {
	    extent = GetSimExtent(hDC, lpString, nCount, 0, lpdevdx);
	  } else
#endif	// DBCS_WIFE
	  {
	    extent = GetBasicExtent(hDC, lpString, nCount, 0, lpdevdx);
	    if (extent == 0x80000000L)
	      extent = GetSimExtent(hDC, lpString, nCount, 0, lpdevdx);
	  }
#else	// DBCS_VERT
	  extent = GetBasicExtent(hDC, lpString,nCount, 0, lpdevdx);
#endif	// DBCS_VERT
        }
	/* convert things back to logical coordinates */
	RealWidth = XTrans(hDC, LWORD(extent));
	/* don't forget adding on possible overhang */
#ifdef	DBCS_VERT
	extent = MAKELONG(YTrans(hDC, HWORD(extent)),RealWidth);      
	RealWidth += MrTM.tmOverhang;
#else
	RealWidth += MrTM.tmOverhang;
	extent = MAKELONG(YTrans(hDC, HWORD(extent)),0);      
#endif
    }
#ifdef	DBCS_VERT
    if (QuoterAngle & ANGLE_VERT)
      return MAKELONG (RealWidth,LWORD(extent));    
    else
      return MAKELONG (HWORD(extent),RealWidth);    
#else
    return MAKELONG (HWORD(extent),RealWidth);    
#endif
}

/**************************Public*Routine*******************************\
*
* BOOL FAR PASCAL SimExtTextOut(HDC hdc, INTEGER xPos, INTEGER yPos,
*			        WORD options, LPRECT lpRect, LPSTR lpString,
*			        INTEGER nCount, LPSHORT lpdx)
*
* Simulate extended text out for old drivers
*
* Effects: ?
*
* Warnings: ?
*
* History:
*     19-Oct-1986 12:00:00  -by-    Rao Remala  [raor]
* Edited
*     10-Jan-1985 12:00:00  -by-    Scott McGregor
* Edited
*        1984 12:00:00  -by-    Ed Mills
* Creation
\***********************************************************************/

BOOL FAR PASCAL SimExtTextOut(HDC hdc, INTEGER xPos, INTEGER yPos,
			      WORD options, LPRECT lpRect, LPSTR lpString,
			      INTEGER nCount, LPSHORT lpdx)
{
#define PATCOPY     (DWORD)0x00F00021 		// dest = pattern

    REGISTER DCTYPE  *pDC;	/* pointer to the DC */
    HANDLE hbr;     /* The brush handle */
    HANDLE hbrold;	/* old brush handle */
    HANDLE hrgn = NULL;    /* region to save old clip region */

    CHAR Space = ' ';
    signed int CharWidth;
    signed int SpaceWidth;
    TEXTMETRIC MrTM;
    WORD oldBkMode;
    signed int leftover, nCurPosX, nCurPosY;
    WORD i;
    WORD wOldTransWidth;
    FONTTRANSTYPE *pTrans;
    signed int DxWidth, RealWidth;
    DWORD dwBkRGB;
    WORD Simulations;

    pDC = (DCTYPE *)LMHtoP(hdc);
    pTrans = (FONTTRANSTYPE *)pDC->pPFontTrans;
    if ((options & ETO_OPAQUE) && lpRect) {	// Do the blanking rectangle
	dwBkRGB = GetBkColor(hdc);
	// if not palette-based color, map to nearest solid
	if (!IsColorPaletteBased(hdc, dwBkRGB))
	    dwBkRGB = GetNearestColor(hdc, dwBkRGB);

	if (!(hbr = CreateSolidBrush(dwBkRGB)))
	    goto ERROREXIT;

	if ((hbrold = SelectObject(hdc, hbr)) == NULL) {
	    DeleteObject(hbr);				// clean up
	    goto ERROREXIT;
	}

	// Fill blanking box with background color
	// Added NULL for SrcDC since it's using PATCOPY ROP
	BitBlt(hdc, lpRect->left, lpRect->top,
		    lpRect->right - lpRect->left,
		    lpRect->bottom - lpRect->top,
		    (HDC)NULL, 0, 0, PATCOPY);

	// Restore old brush
	if ((SelectObject(hdc, hbrold)) == NULL)
	    goto ERROREXIT;
	DeleteObject(hbr);	// Say bye to temp brush we made
    }
    if (nCount > 0) {

/* 
** if the given rectangle also defines a clipping rectangle, the text needs
** to be clipped to it.  The easiest way to do this is to intersect the current
** clipping region with this rectangle.  The current region has to be saved.
*/
	if (lpRect && (options & ETO_CLIPPED)) {
	    if (pDC->hClipRgn) {	// save curent clip if there is one
		if (!(hrgn = CreateRectRgn(0, 0, 1, 1)))
		    goto ERROREXIT;
		if ((CombineRgn(hrgn, pDC->hClipRgn, hrgn, RGN_COPY)) == ERROR)
		    goto CLEANUP_ERROR_EXIT;

		/* we need to "un-offset" the region from the DC so that
		** when it is re-selected, it will be offset back to the
		** original position.	
		*/
		OffsetRgn(hrgn, -(pDC->DCOrgX), -(pDC->DCOrgY));
	    }

	    /* define the new clipping region by intersecting the old one
	    ** with the given clipping rectangle.
	    */
	    if (IntersectClipRect(hdc, lpRect->left, lpRect->top,
				    lpRect->right, lpRect->bottom) == ERROR)
	        goto CLEANUP_ERROR_EXIT;
	}

/* If there is a delta vector then break the line into 1 char pieces.
**
** BUT we also have to take care of the "empty space" created between
** characters...  This is done by first filling the string's extent
** with spaces (last space is lined up to end at the proper place) 
** and then outputting the actual string's characters in TRANSPARENT
** mode.  The spaces ensure that things like underlining are continuous
** throughout the string, and using transparent mode on the characters
** ensures that overlapping characters will not overwrite each other.
*/

	Simulations = (((FONTTRANSTYPE *)pDC->pPFontTrans)->ftAccelerator) &
	    ~(((GDIINFO *)pDC->pPDeviceBlock)->dpText);

	if (lpdx) {
	    short nEsc=pTrans->ftEscapement;
	    short nDpiX=pDC->pPDeviceBlock->PhysGDIINFO.dpLogPixelsX;
	    short nDpiY=pDC->pPDeviceBlock->PhysGDIINFO.dpLogPixelsY;

	    /* only need to do crazy space thing if OPAQUE or we are
	    ** simulating underlines or strikethrough.
	    */
	    if ((pDC->phDrwMode.bkMode == OPAQUE) || 
			(Simulations & (TC_UA_ABLE | TC_SO_ABLE))) {
	        /* for T2 fonts, 0x20 may not be the space, so use the special
	        ** blank character that we KNOW will be sitting at 0x1E
	        */
	        if (pDC->DCFlags2 & deFont) Space = 0x1E;
	        GetTextMetrics(hdc, (TEXTMETRIC FAR *) & MrTM);
	        for (DxWidth = RealWidth = i = 0; i < (WORD)nCount-1; i++) {
		    CharWidth = LWORD(GetTextExtent(hdc,
				(LPSTR)&(lpString[i]), 1)) - MrTM.tmOverhang;
		    DxWidth += lpdx[i];
		    RealWidth += CharWidth;
		    if (DxWidth > RealWidth) RealWidth = DxWidth;
	        }
	        CharWidth = LWORD(GetTextExtent(hdc, (LPSTR)&(lpString[i]), 1));
	        DxWidth += lpdx[i];
	        RealWidth += CharWidth;
	        if (DxWidth > RealWidth) RealWidth = DxWidth;

	/*
	** for vector fonts we can get really tricky and fill the whole line
	** with ONE space, by setting the font to be wide enough to cover the
	** whole line.  of course, we reset the width for the actual characters.
	** this can be done because vector fonts are extremely scalable.
	*/
		if (pDC->DCFlags2 & SimVectFont) {
		    wOldTransWidth = pTrans->ftWidth;

		    // set our own width... must be careful of overflow
		    pTrans->ftWidth = MIN(RealWidth, MAXVECTWIDTH);
		}

		SpaceWidth = LWORD(GetTextExtent(hdc, (LPSTR)&Space, 1)) - 
						MrTM.tmOverhang;
		nCurPosX = xPos; nCurPosY=yPos;
		for (leftover = RealWidth; leftover > SpaceWidth; 
						leftover -= SpaceWidth) {
		    ExtTextOut(hdc, nCurPosX, nCurPosY, 0, (LPSTR) 0L,
					(LPSTR)&Space, 1, (LPSTR) 0L);
		    nCurPosX += RCos(SpaceWidth, nEsc);
		    nCurPosY -= RSin(MulDiv(SpaceWidth, nDpiY, nDpiX), nEsc);
		}

		// line up last filler to go to end of extent
		if (leftover) {
		    nCurPosX -= RCos(SpaceWidth - leftover, nEsc);
		    nCurPosY += RSin(MulDiv(SpaceWidth-leftover, nDpiX, nDpiY), nEsc);
		    ExtTextOut(hdc, nCurPosX, nCurPosY,
			0, (LPSTR) 0L, (LPSTR)&Space, 1, (LPSTR) 0L);
		}
		if (pDC->DCFlags2 & SimVectFont)    // restore to real width
		    pTrans->ftWidth = wOldTransWidth;
	    }					    // crazy space filling

			    // output the actual characters
	    oldBkMode = SetBkMode(hdc, TRANSPARENT);
	    nCurPosX = xPos; nCurPosY=yPos;
	    while (nCount--) {
		if (!ExtTextOut(hdc, nCurPosX, nCurPosY, 0, (LPSTR) 0L, lpString, 1,
			(LPSTR) 0L))  goto RESET_ERROR_EXIT;
#if DBCS
		lpString = AnsiNext(lpString);
#else
		lpString++;
#endif
		nCurPosX += RCos(*lpdx, nEsc);
		nCurPosY -= RSin(MulDiv(*lpdx, nDpiY, nDpiX), nEsc);
		lpdx++;
	    }
	    SetBkMode(hdc, oldBkMode);
	}
	else
	    if (!ExtTextOut(hdc, xPos, yPos, 0, (LPSTR) 0L, lpString, nCount,
			(LPSTR) 0L)) goto RESET_ERROR_EXIT;

    // Reset clipping region if we were doing clipping
	if (lpRect && (options & ETO_CLIPPED)) {  // hrgn = old region or NULL
	    if ((SelectClipRgn(hdc, hrgn)) == ERROR)
		goto CLEANUP_ERROR_EXIT;
	    if (hrgn) DeleteObject(hrgn);
	}
    }

    return TRUE;			// successful return

RESET_ERROR_EXIT:
    if (lpRect && (options & ETO_CLIPPED))
        SelectClipRgn(hdc, hrgn);	// restore the old clipping region

CLEANUP_ERROR_EXIT:
    if (hrgn) DeleteObject(hrgn);

ERROREXIT:
    return FALSE;
}
