/****************************Module*Header******************************\
*
* Module Name: vtoutput.c
*
* Routine to stroke out vector fonts.
*
* Routine:
* DWORD FAR PASCAL VectTextOutput(HDC hDC, INTEGER xPos, INTEGER yPos,
*			LPSTR lpString, INTEGER nCount, LPINT lpDX, BOOL bDraw)
*
* Created: 1985
* Author: Ed Mills
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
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
#include    "gdistock.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdipfont.inc"
#include    "gdilfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdipal.inc"
#include    "gdi.h"
#include    "vecttext.h"

void NEAR PASCAL    CalcBoundingPoly(INTEGER FirstXPos, INTEGER FirstYPos, 
			LPRECT lpFirstCharBox, INTEGER LastXPos, 
			INTEGER LastYPos, LPRECT lpLastCharBox, 
			INTEGER ySize, LPRECT lpMaxCharBox,
			INTEGER ExtraSpacing, INTEGER Embolden, 
			INTEGER ftAccel, INTEGER Escapement, 
			INTEGER Orientation, INTEGER LocalEscapement, 
			LPPOINT lpBoundingPoly, INTEGER FAR *lpCount, 
			LPRECT lpBoundingRect, BOOL bFlippedYs);
INTEGER NEAR PASCAL ConstrainOrientation(INTEGER Orientation,
			INTEGER LocalEscapement);
DWORD FAR PASCAL    GetNearestColor(HDC, DWORD);
BOOL FAR PASCAL	    farLPtoSP(HDC,LPPOINT,short);
DWORD FAR PASCAL    farPalIndexToPhysical(HDC, DWORD);
void NEAR PASCAL    NextCharOrg(INTEGER xPos, INTEGER yPos,
			INTEGER LocalEscapement, INTEGER ThisxSize,
			INTEGER ThisUnderHang, INTEGER wGap,
			INTEGER NextxSize, INTEGER ySize,
			INTEGER ExtraSpacing, INTEGER Embolden,
			LPPOINT lpReturnPoint, LPRECT lpCharBox);
INTEGER NEAR FASTCALL NormalizeAngle(INTEGER Angle);
void NEAR PASCAL    PlaceVectChar(LOCALHANDLE hDC,PHYSFONTTYPE FAR *PFont_Ptr,
			    INTEGER xPos, INTEGER yPos, BYTE OutChar,
			    INTEGER XNumerator, INTEGER XDenominator,
			    INTEGER YNumerator, INTEGER YDenominator,
			    INTEGER Orientation, INTEGER xSize,
			    INTEGER Embolden, INTEGER ftAccel,
			    INTEGER ExtraSpacing, BOOL RightExtend,
			    LPPOINT LnBuf, LPSHORT lpLnPts,
			    BOOL bFlippedXs, BOOL bFlippedYs);
short FAR PASCAL    PolyLineGutsAlt(HDC,LPPOINT,INTEGER);
void NEAR PASCAL    RotBoundingRect(LPRECT lpBoundingRect,
			INTEGER Orientation,INTEGER XPos,INTEGER YPos);
INTEGER FAR	    XTrans(HDC hDC, INTEGER Xvalue);
INTEGER FAR	    YTrans(HDC hDC, INTEGER Yvalue);


/**************************Public*Routine*******************************\
*
* DWORD FAR PASCAL VectTextOutput(HDC hDC, INTEGER xPos, INTEGER yPos,
*			LPSTR lpString, INTEGER nCount, LPINT lpDX, BOOL bDraw)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*
*  Mar-18-1989 - Amit Chatterjee [amitc]
*	VextTextOutput can ow handle user specified width vectors, a
*	long pointer to the width vector is now an additional parameter
*
*  Aug, 1988 - Ken Shirriff [t-kens] 
*	Modified this routine so it could replace VectTextExtent
*
*  Dec 30, 1986 by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
*
\***********************************************************************/

DWORD FAR PASCAL VectTextOutput(HDC hDC, INTEGER xPos, INTEGER yPos,
			LPSTR lpString, INTEGER nCount, LPINT lpDX, BOOL bDraw)
//lpDX = width vector
//bDraw is true if we're really drawing rather than finding extent
{
    REGISTER DCTYPE  *pDC;
    PHYSFONTTYPE   FAR *PFont_Ptr;
    REGISTER FONTTRANSTYPE  *pFTrans;
    BYTE        FAR *pThisChar;
    BYTE        ThisChar;
    BYTE        NextChar;
    INTEGER     LocalxPos;		// Current position in rotated system
    INTEGER     LocalyPos;		//   based at start of string
    INTEGER     xPosOffset;		// Current position in user system
    INTEGER     yPosOffset;		//   based at start of string
    INTEGER     Escapement;
    INTEGER     Orientation;
    INTEGER     LocalEscapement;
    INTEGER     XNumerator;
    INTEGER     XDenominator;
    INTEGER     YNumerator;
    INTEGER     YDenominator;
    INTEGER     ThisxSize;
    INTEGER     ThisUnderHang ;
    INTEGER     NextxSize;
    RECT        ThisCharBox;
    RECT        FirstCharBox;
    RECT        MaxCharBox;
    BOOL        FirstCharBoxSet;
    INTEGER     ExtraSpacing;
    INTEGER     Embolden;
    BYTE        FirstChar;
    BYTE        LastChar;
    BYTE        DefaultChar;
    BYTE        BreakChar;
    BOOL        VariablePitch;
    POINT       ReturnPoint;
    INTEGER     bkMode;
    INTEGER     BreakErr;
    INTEGER     OldRop2;
    HANDLE      NewPen, OldPen;
    HANDLE      NewBrush, OldBrush;
    INTEGER     ThisCount;
    POINT       BoundingPoly[8];
    INTEGER     PolyCount;
    RECT        BoundingRect;
    POINT       LnBuf[LNBUFSZ];
    INTEGER     LnPts;
    DWORD       extents = FALSE;
    BOOL	bFlippedXs;
    BOOL	bFlippedYs;
    BOOL        bsigned;
    DWORD	dwBkRGB;
    INTEGER	FAR *lpTempDX;
    INTEGER	wGap;
    INTEGER	wExtraOffset;

    pDC = (DCTYPE *)LMHtoP(hDC);
    PFont_Ptr = (PHYSFONTTYPE FAR *) pDC->lpPFont;
    pFTrans = (FONTTRANSTYPE *)pDC->pPFontTrans;

    XNumerator   = pFTrans->ftWidth;
    XDenominator = PFont_Ptr->dfAvgWidth;
    YNumerator   = pFTrans->ftHeight;
    YDenominator = PFont_Ptr->dfPixHeight;

    bFlippedXs = ((pDC->WndExtX ^ pDC->VprtExtX) < 0 ); 
    bFlippedYs = ((pDC->WndExtY ^ pDC->VprtExtY) < 0 ); 

    if (Embolden = (pFTrans->ftAccelerator & TC_EA_DOUBLE)) {
        Embolden = MulDiv(1, XNumerator, XDenominator);
        if (Embolden < 1) Embolden = 1;
    }

    Escapement = pFTrans->ftEscapement ;    
    Orientation = pFTrans->ftOrientation ;

// The ftEscapement and ftOrientation values in the pFTrans structure have
// been fudged at font mapping time to setup the angles for a right handed
// coordinate system. This was done so that the rotation would always be
// in one direction in the devices coordinate space irrespctive of the 
// mapping mode. This routine, however, can deal with the mapping mode itself
// and we need to undo the transformations done on the angles.
//
// -amitc- 9/10/91.

    if (bFlippedXs^bFlippedYs)
    {
    	Escapement = -Escapement ;
	Orientation = -Orientation ;
    }

// We maintain a local coordinate system which is rotated about the starting
// position of the string such that the local character orientation is zero.

    Escapement = NormalizeAngle(Escapement+(bFlippedXs ? 1800 : 0));
    Orientation = NormalizeAngle(Orientation);

    LocalEscapement = NormalizeAngle(Escapement - Orientation);

// Make sure the angle between the escapement and orientation
// is a multiple of 90 degrees.

    Orientation = ConstrainOrientation(Orientation, LocalEscapement);
    LocalEscapement = NormalizeAngle(Escapement - Orientation);

// Pretend we have a real short string if there is no string.
/* I think the calling routines check for nCount=0, so this is probably
   unnecessary, but it was in VectTextExtent, so I'm leaving it in for
   now.  [t-kens, Aug/88] */

    if (!nCount) {
	BoundingRect.top = BoundingRect.right = BoundingRect.left = 0;
	BoundingRect.bottom = YNumerator;
	RotBoundingRect((LPRECT) &BoundingRect, Orientation, 0, 0);
	goto ExitThisPuppy;
    }
    FirstCharBoxSet = FALSE;
    MaxCharBox.left = MaxCharBox.top = MaxCharBox.right = MaxCharBox.bottom = 0;
    LnPts = 0;
    FirstChar    = PFont_Ptr->dfFirstChar;
    LastChar     = PFont_Ptr->dfLastChar;
    DefaultChar = PFont_Ptr->dfDefaultChar + FirstChar;
    BreakChar    = PFont_Ptr->dfBreakChar;
    VariablePitch = ((PFont_Ptr->dfPitchAndFamily) & 1);

    if (bDraw) {	// Set up the DC as we need it
/*
!!! To do wideline vector fonts, change the second parameter of CreatePen
    to the desired width.  Ken Shirriff [t-kens] August 1988 
*/
	    if (!(NewPen = CreatePen(0, 0, pDC->phDrwMode.LTextColor)))
		goto NOPEN;

	    if (!(OldPen = SelectObject(hDC, NewPen)))
		goto NOPENSELECT;
	    OldRop2 = SetROP2(hDC, R2_COPYPEN);
	    bkMode = pDC->phDrwMode.bkMode;
	    if (bkMode == OPAQUE) {
		dwBkRGB = pDC->phDrwMode.LbkColor;
		if (HWORD(dwBkRGB) & 0xFF00) {   // if doing RGB palette stuff
		    // for non-palette device, map to real RGB
		    if (!(((GDIINFO * )pDC->pPDeviceBlock)->dpRaster & RC_PALETTE))
		    {
		        dwBkRGB = farPalIndexToPhysical(hDC, dwBkRGB);
			dwBkRGB = GetNearestColor(hDC, dwBkRGB);
		    }
		}
		else dwBkRGB = GetNearestColor(hDC, dwBkRGB);
		if (!(NewBrush = CreateSolidBrush(dwBkRGB)))
		    goto NOBRUSH;
		if (!(OldBrush = SelectObject(hDC, NewBrush)))
		    goto NOBRUSHSELECT;
	    }
	    extents = TRUE;
	    // If we're drawing in OPAQUE mode, we do things twice
    }
    // If we're just finding the extent, we want to do OPAQUE once
    else bkMode = OPAQUE;
				// LoopThroughString
    do {			// Set up for each pass through the string
        LocalxPos = LocalyPos = xPosOffset = yPosOffset = 0;
	lpTempDX	= lpDX ;
	wExtraOffset = 0 ;
        BreakErr = (pDC->phDrwMode.BreakErr);
        ThisCount = nCount;
        pThisChar = lpString;
        ThisChar = *pThisChar;

// Set the start of the loop. Translate out of range characters

        if ((ThisChar < FirstChar) || (ThisChar > LastChar))
            ThisChar = DefaultChar;
        ThisChar -= FirstChar;
        ThisxSize = MulDiv(CharWidth(ThisChar), XNumerator, XDenominator);

/*---------------------------------------------------------------------------*
* Currently the vector format in the font file has insufficient information. *
* the width of a character is actually the extent from the center of the char*
* to the right edge, and this leaves out the underhang of some character like*
* f,j,p etc in script font. To take care of this the font file header entry  *
* for each character should have a width of the underhang specified. This has*
* been tested out and works, but we still have not decided whether the format*
* be enhanced or not, if it is done, the underhang is to be calculated by the*
* following statement:																		  *
																	
        ThisUnderHang = MulDiv(UnderHang(ThisChar), XNumerator, XDenominator);

* till then we will set it to zero.													     *
* Amit Chatterjee.   30th March 1989.												     *
*----------------------------------------------------------------------------*/

	ThisUnderHang = 0 ;  
        while (ThisCount--) {		// Run through the string

// Find out how CharExtra and justification affect the extra spacing

            ExtraSpacing = (pDC->phDrwMode.CharExtra);
            if (pDC->phDrwMode.TBreakExtra) {		// Justify
                if (ThisChar == BreakChar) {

// Move over by (pDC->phDrwMode.BreakExtra)
                    ExtraSpacing += (pDC->phDrwMode.BreakExtra);
                    BreakErr -= (pDC->phDrwMode.BreakRem);
                    if (BreakErr <= 0) {		// Move over by 1
                        ExtraSpacing++;
                        BreakErr += (pDC->phDrwMode.BreakCount);
                    }
                }
            }

/* -------------------------------------------------------------
        This is a gross and disgusting hack to make up for the fact that
        vector stuff is all done in user units while every thing else is
        in device units. We are effectively transforming from user to
        device to user to device units as we SetTextJustification, run
        the DDA here, output the strokes. It probably isn't going to come
        out right.
        ------------------------------------------------------------- */
	    bsigned = ExtraSpacing < 0;
	    ExtraSpacing = XTrans(hDC, ExtraSpacing);
	    if (bsigned != bFlippedXs)
		ExtraSpacing = -ExtraSpacing;

// If there are more characters in the string, we find out about the next one

            if (ThisCount) {
                NextChar = *(pThisChar + 1);
					// Translate out of range characters
                if ((NextChar < FirstChar) || (NextChar > LastChar))
                    NextChar = DefaultChar;
                NextChar -= FirstChar;
                NextxSize = MulDiv(CharWidth(NextChar), XNumerator, XDenominator);
            }
            else NextxSize = 0;
		// If width vector specified, we may have to extend right edge
	    wGap = (lpDX) ? (*lpTempDX++) - ThisxSize : 0 ;

		// Find out where next character goes
            NextCharOrg(LocalxPos, LocalyPos, LocalEscapement,
                ThisxSize,ThisUnderHang,wGap,NextxSize, YNumerator,
                ExtraSpacing, Embolden,
                (LPPOINT) &ReturnPoint,
                (LPRECT) &ThisCharBox);
            if (bkMode == TRANSPARENT) {    // In TRANSPARENT mode we place
		if (ThisxSize + Embolden + ExtraSpacing)   // this character
		    PlaceVectChar(hDC, PFont_Ptr,
			    xPos+xPosOffset, yPos+yPosOffset, ThisChar,
			    XNumerator, XDenominator,
			    YNumerator, YDenominator,
			    Orientation, ThisxSize,
			    Embolden, pFTrans->ftAccelerator,
			    ExtraSpacing,
			    (ThisCharBox.left >= 0),
			    (LPPOINT)LnBuf, (LPSHORT) &LnPts,
			    bFlippedXs,bFlippedYs);
            }
            else {	// In OPAQUE mode we're just looking for the maximum
			// width and the position of the final character
                if (ThisCharBox.left   < MaxCharBox.left)
                    MaxCharBox.left    = ThisCharBox.left;
                if (ThisCharBox.top    < MaxCharBox.top)
                    MaxCharBox.top     = ThisCharBox.top;
                if (ThisCharBox.right  > MaxCharBox.right)
                    MaxCharBox.right   = ThisCharBox.right;
                if (ThisCharBox.bottom > MaxCharBox.bottom)
                    MaxCharBox.bottom  = ThisCharBox.bottom;

                if (!FirstCharBoxSet) {
		    FirstCharBox = ThisCharBox;
                    FirstCharBoxSet = TRUE;
                }
            }

// If there are more characters in string, we find out where next one goes

            if (ThisCount) {
#if 0
// This case might be useful when LocalEscapement is not a mult of 90
                POINT           RoundedOffset;
// Transform the next char's position back into the device angle space and
// round its position to the nearest point on the escapement vector
                VectorRound(RotatedX(ReturnPoint.xcoord,
                    ReturnPoint.ycoord,
                    Orientation),
                    RotatedY(ReturnPoint.xcoord,
                    ReturnPoint.ycoord,
                    Orientation),
                    Escapement,
                    (LPPOINT) & RoundedOffset);
                xPosOffset = RoundedOffset.xcoord;
                yPosOffset = RoundedOffset.ycoord;

// Transform the rounded position back into the rotated space
                LocalxPos = RotatedX(xPosOffset, yPosOffset, 3600 - Orientation);
                LocalyPos = RotatedY(xPosOffset, yPosOffset, 3600 - Orientation);
#else
// Find the user coordinate by rotating the local coordinate
                LocalxPos = ReturnPoint.xcoord;
                LocalyPos = ReturnPoint.ycoord;

// Transform the rounded position back into the rotated space
                xPosOffset = RotatedX(LocalxPos, LocalyPos, Orientation);
                yPosOffset = RotatedY(LocalxPos, LocalyPos, Orientation);
#endif

                ThisChar = NextChar;		// Move on to next character
                ThisxSize = NextxSize;
            }
            pThisChar++;
	    wExtraOffset = wGap ;
        }					// while (ThisCount)

        if (bkMode == OPAQUE) {		// Put out the bounding polygon
            CalcBoundingPoly(xPos, yPos, (LPRECT) &FirstCharBox,
                xPos + LocalxPos, yPos + LocalyPos,
                (LPRECT) & ThisCharBox,
                YNumerator, (LPRECT) & MaxCharBox,
                ExtraSpacing, Embolden, pFTrans->ftAccelerator,
                Escapement, Orientation, LocalEscapement,
                (LPPOINT)BoundingPoly, (INTEGER FAR *) &PolyCount,
                (LPRECT) &BoundingRect,
		bFlippedYs);
            if (bDraw && (BoundingRect.left != BoundingRect.right) &&
		(BoundingRect.top != BoundingRect.bottom))
            {
                SelectObject(hDC, GetStockObject(NULL_PEN));
                Polygon(hDC, (LPPOINT)BoundingPoly, PolyCount);
                SelectObject(hDC, NewPen);
            }
        }
        else 		// Flush anything we buffered up into a polyline
            LBFLUSHBUF(hDC, (LPPOINT)LnBuf, LnPts);
						// Assume TRANSPARENT < OPAQUE
    } while (bDraw && (bkMode -= (OPAQUE-TRANSPARENT)) >= TRANSPARENT);
    // This will go through again for TRANSPARENT if we go through for opaque

// Restore the things we changed in the DC
    if (bDraw) {
	if ((pDC->phDrwMode.bkMode) == OPAQUE) {
	    SelectObject(hDC, OldBrush);
    NOBRUSHSELECT:
	    DeleteObject(NewBrush);
    NOBRUSH:	;
	}
	SetROP2(hDC, OldRop2);
	SelectObject(hDC, OldPen);

    NOPENSELECT:
	DeleteObject(NewPen);
    NOPEN:	;
    }

ExitThisPuppy:
    if (!bDraw)			// if doing extent calculation, return extent
    	extents = (DWORD)(ABS(BoundingRect.bottom - BoundingRect.top )) << 16
    		 | (WORD)(ABS(BoundingRect.right  - BoundingRect.left));
    return extents;
}

/*
	Bugs I've found in vector fonts:
	Ken Shirriff [t-kens] August, 1988

If SetTextCharacterExtra is given a negative value, the bounding box doesn't
enclose the characters.

If the coordinate system is set up so X directions are reversed, text is
printed with the letters in the wrong order.  Italics and strikeout are
messed up.

With ExtendTextOut, if a delta array is given, the bounding box is printed
around each character individually instead of around the whole string.
The bounding box around a character can wipe out the previous character.

If text has a non-zero orientation, the bounding box is wrong.

There are lots of problems with italics, underlining, and strikeout if
X direction is reversed or an escapement or orientation != 0 is used.

The bounding box isn't made italic if italics are selected.

(I am basing these comments on the assumption that raster fonts Do The
Right Thing).
*/
