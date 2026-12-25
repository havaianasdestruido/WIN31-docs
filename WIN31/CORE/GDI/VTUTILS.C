/****************************Module*Header******************************\
*
* Module Name: vtutils.c
*
* Routines: [General remark: crazy to have so many arguments! (MS3)]
*
* void NEAR PASCAL CalcBoundingPoly(INTEGER FirstXPos, INTEGER FirstYPos, 
*			LPRECT lpFirstCharBox, INTEGER LastXPos, 
*			INTEGER LastYPos, LPRECT lpLastCharBox, 
*			INTEGER ySize, LPRECT lpMaxCharBox,
*			INTEGER ExtraSpacing, INTEGER Embolden, 
*			INTEGER ftAccel, INTEGER Escapement, 
*			INTEGER Orientation, INTEGER LocalEscapement, 
*			LPPOINT lpBoundingPoly, INTEGER FAR *lpCount, 
*			LPRECT lpBoundingRect, BOOL bFlippedYs)
*
* INTEGER NEAR PASCAL	ConstrainOrientation(INTEGER Orientation,
*					   INTEGER LocalEscapement)
* void NEAR PASCAL	NextCharOrg(INTEGER xPos, INTEGER yPos,
*			    INTEGER LocalEscapement, INTEGER ThisxSize,
*			    INTEGER ThisUnderHang, INTEGER wGap,
*			    INTEGER NextxSize, INTEGER ySize,
*			    INTEGER ExtraSpacing, INTEGER Embolden,
*			    LPPOINT lpReturnPoint, LPRECT lpCharBox)
*
* INTEGER NEAR FASTCALL	NormalizeAngle(INTEGER Angle)
*
* void NEAR PASCAL	PlaceVectChar(LOCALHANDLE hDC,PHYSFONTTYPE FAR *PFont_Ptr,
*			    INTEGER xPos, INTEGER yPos, BYTE OutChar,
*			    INTEGER XNumerator, INTEGER XDenominator,
*			    INTEGER YNumerator, INTEGER YDenominator,
*			    INTEGER Orientation, INTEGER xSize,
*			    INTEGER Embolden, INTEGER ftAccel,
*			    INTEGER ExtraSpacing, BOOL RightExtend,
*			    LPPOINT LnBuf, LPSHORT lpLnPts,
*			    BOOL bFlippedXs, BOOL bFlippedYs)
*
* void NEAR PASCAL	RotBoundingRect(LPRECT lpBoundingRect,
*			INTEGER Orientation,INTEGER XPos,INTEGER YPos)
*
* Created: 1985
* Author: Ed Mills
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* History:
*
* July 29, 1991 - Murray Sargent III - removed gdirgn.inc and commented a bit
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
#include    "gdipal.inc"
#include    "gdi.h"
#include    "vecttext.h"		// redefines MoveTo and LineTo

INTEGER NEAR PASCAL LBMoveTo(HDC hDC, INTEGER x, INTEGER y,
				LPPOINT lpBuf, LPSHORT lpPts);
INTEGER NEAR PASCAL LBLineTo(HDC hDC, INTEGER x, INTEGER y,
				LPPOINT lpBuf, LPSHORT lpPts);

/**************************Public*Routine*******************************\
*
* void NEAR PASCAL NextCharOrg(INTEGER xPos, INTEGER yPos,
*			INTEGER LocalEscapement, INTEGER ThisxSize,
*			INTEGER ThisUnderHang, INTEGER wGap,
*			INTEGER NextxSize, INTEGER ySize,
*			INTEGER ExtraSpacing, INTEGER Embolden,
*			LPPOINT lpReturnPoint, LPRECT lpCharBox)
*
*  INTEGER	xPos;		// The coordinates in user 
*  INTEGER	yPos;		//  units of this char's start. 
*  INTEGER	LocalEscapement;    // The local escapement vector. 
*  INTEGER	ThisxSize;      // The size of this character after 
*				//  scaling but before rotating or 
*				//  adding extra spacing or overhang. 
*  INTEGER	ThisUnderHang	// portion of character going back 
*  INTEGER	wGap;		// amount by which right of bbox to be inced 
*  INTEGER	NextxSize;      // The size of the next character after 
*  INTEGER	ySize;		//  scaling but before rotating or 
*				//  adding extra spacing or overhang. 
*  INTEGER	ExtraSpacing;   // The amount of extra spacing to add 
*				//  in user units. 
*  INTEGER	Embolden;       // == 1 in user units if emboldening, 
*				//  else 0. 
*  LPPOINT	lpReturnPoint;
*  LPRECT	lpCharBox;      // The resultant bounding box of this 
*				//  character including emboldening and extra
*				//  space origined at the current position. 
* 
*  This procedure calculates the size of the bounding box around the
*  character and calculates the position of the next character.
*  The bounding box is stored in lpCharBox.  (0,0) is the upper left
*  corner of the character.
*
*  The position of the next character is returned in lpReturnPoint.
*
*  Effects:
*
*  Warnings: ?
*
*  Creation:
*	1985  -by-    Ed Mills
*
*  History:
*
*  Mar-17-1989 	  -by-  Amit Chatterjee [amitc] 08:55:15
*	  Added ThisUnderHang and wGap as parameters. The first parameter
*	  allows for the left edge of the bounding box to be extended by
*	  the specified amount to the left and the second one extendes the
*	  right edge of the bounding box further to the right.
*	  Use the first parameter to correctly allign the bounding box when
*	  the font vector has an underhang to the lft of what is top-left
*	  in the vector. Use the Second parameter only when user specifies a
*	  width vector and the textout is being done one character at a time.
*	  The extending of the right edge will fill up the space till the 
*	  start of the next character.
* August 1988 - Ken Shirriff [t-kens]
*	Removed unused bFlippedYs parameter 
* Mar 30 1989 -by- Amit Chatterjee [amitc]
*	Added 'ThisUnderHang' parameter to take care of portion of characters
*	going beyond the center.
*
\***********************************************************************/

void NEAR PASCAL NextCharOrg(INTEGER xPos, INTEGER yPos,
		    INTEGER LocalEscapement, INTEGER ThisxSize,
		    INTEGER ThisUnderHang, INTEGER wGap,
		    INTEGER NextxSize, INTEGER ySize,
		    INTEGER ExtraSpacing, INTEGER Embolden,
		    LPPOINT lpReturnPoint, LPRECT lpCharBox)

/* We work in a local coordinate system which is rotated about the starting
   position of the string such that the local character orientation is zero.
   All rotations occur about xPos, yPos, which may not be the corner of the
   cell if there is extra spacing. */


/* ASSUMUPTIONS:
    */

/* NOTES:
    Must slide the position to allow for the extra spacing.

    Extra space is added by putting a border of that width around one of the chars.
    */

{

/* ???????????????????????????????????????????????????????????????????????? */
/* Here we assume the LocalEscapement is a multiple of
       90 degrees. Some day that will change.
    /* ???????????????????????????????????????????????????????????????????????? */

    lpCharBox->top    = 0;
    lpCharBox->left   = -ThisUnderHang ;
    lpCharBox->right  = ThisxSize + Embolden + wGap;
    lpCharBox->bottom = ySize;
    lpReturnPoint->xcoord =  xPos + wGap;
    lpReturnPoint->ycoord =  yPos;

    switch (LocalEscapement)
    {

    case 0:
        lpReturnPoint->xcoord += ThisxSize + ExtraSpacing;
        lpCharBox->right  += ExtraSpacing;
        break;

    case 1800:
        lpReturnPoint->xcoord -= NextxSize + ExtraSpacing;
        lpCharBox->left   -= ExtraSpacing;
        break;

    case 900:
        lpReturnPoint->ycoord -= ySize + ExtraSpacing;
        lpCharBox->top    = -ExtraSpacing;
        break;

    case 2700:
        lpReturnPoint->ycoord +=  ySize + ExtraSpacing;
        lpCharBox->bottom += ExtraSpacing;
        break;
    }
}

/**************************Public*Routine*******************************\
*
* void NEAR PASCAL PlaceVectChar(hDC, PFont_Ptr, xPos, yPos, OutChar,
*		XNumerator, XDenominator, YNumerator, YDenominator,
*		Orientation, xSize, Embolden, ftAccel,ExtraSpacing,
*		RightExtend, LnBuf, lpLnPts, bFlippedXs, bFlippedYs)
*
* LOCALHANDLE	hDC;
* PHYSFONTTYPE	FAR *PFont_Ptr;
* INTEGER	xPos;		// The coordinates user 
* INTEGER	yPos;		//  units of the char's start. 
* BYTE		OutChar;	//The character to place based at FirstChar &
*				//  guaranteed in range FirstChar to LastChar 
* INTEGER	XNumerator;     // The factors by which to scale the 
* INTEGER	XDenominator;   //  font in X. 
* INTEGER	YNumerator;     // The factors by which to scale the 
* INTEGER	YDenominator;   //  font in Y. YNumerator is assumed to be the
*				//  Y equivalent of xSize. 
* INTEGER	Orientation;    // Character orientation vector
* INTEGER	xSize;		// Scaled character size but w/o rotation or
*				//  adding extra spacing or overhang
* INTEGER	Embolden;       // == 1 in user units if emboldening, else 0
* INTEGER	ftAccel;        // TRUE if underlining. 
* INTEGER	ExtraSpacing;
* BOOL		RightExtend;    // TRUE if Underline and Strikeout 
*				//  should be extended to the right 
*				//  (In the char cell) vs to the left. 
* LPPOINT	LnBuf;
* LPSHORT	lpLnPts;
* BOOL		bFlippedXs;
* BOOL		bFlippedYs;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*        1985 12:00:00  -by-    Ed Mills
* Creation
*
\***********************************************************************/

void NEAR PASCAL PlaceVectChar(LOCALHANDLE hDC, PHYSFONTTYPE FAR *PFont_Ptr,
			INTEGER xPos, INTEGER yPos, BYTE OutChar,
			INTEGER XNumerator, INTEGER XDenominator,
			INTEGER YNumerator, INTEGER YDenominator,
			INTEGER Orientation, INTEGER xSize,
			INTEGER Embolden, INTEGER ftAccel,
			INTEGER ExtraSpacing, BOOL RightExtend,
			LPPOINT LnBuf, LPSHORT lpLnPts,
			BOOL bFlippedXs, BOOL bFlippedYs)
/* ASSUMUPTIONS:
    The device is in MM_TEXT mode.
    The current pen is nominal width of the current text color.
    Moves and draws are in ABS mode.
    */

{
    REGISTER BOOL        WideFormat;
    CHAR        FAR * StrokePtr, FAR * LocalStrokePtr;
    WORD        Offset;
    INTEGER     NumStrokeBytes, LocalNumStrokeBytes;
    INTEGER     LocalX, LocalY;
    INTEGER     TransdLocalX, TransdLocalY;
    INTEGER     BoldShift;
    INTEGER     Left, Right;
    INTEGER     Ascent, IntLeading;
    INTEGER     LineOffset;
    INTEGER     ItalicShift;
    INTEGER     TwoPixels;
    BOOL	bMove;


/* Walk through the font stroking out the vectors. */

    if ((PFont_Ptr->dfPitchAndFamily) & 1) {
        REGISTER DWORD FAR * OffsetPtr; 

// Variable pitch

        OffsetPtr = ((DWORD FAR *)(PFont_Ptr->dfMaps)) + OutChar; 
        Offset = (WORD)*OffsetPtr;
        NumStrokeBytes = (INTEGER)(*(OffsetPtr + 1) - Offset);	  
    }
    else {
        REGISTER WORD FAR * OffsetPtr;

/* Fixed pitch. */
        OffsetPtr = ((WORD FAR * )(PFont_Ptr->dfMaps)) + OutChar;
        Offset = *OffsetPtr;
        NumStrokeBytes = *(OffsetPtr + 1) - Offset;
    }

    StrokePtr = ((CHAR FAR * )(PFont_Ptr->dfBitsPointer)) + Offset;
    WideFormat = ((PFont_Ptr->dfPixHeight > 128) ||
			(PFont_Ptr->dfMaxWidth > 128));


/* !!! translating this code into assembly would probably be a big speed gain
   Ken Shirriff [t-kens]  August 1988 */
/* Run through the strokes. */

    for (BoldShift = Embolden; BoldShift >= 0;
	 BoldShift -= (Embolden ? Embolden : 1)) {

        LocalNumStrokeBytes = NumStrokeBytes;
        LocalStrokePtr = StrokePtr;
        LocalX = LocalY = 0;
        while (LocalNumStrokeBytes) {
            REGISTER INTEGER   DX, XP;
	    DX = GetNextStroke(LocalStrokePtr);
            if (bMove = (DX == (WideFormat ? (INTEGER)0x8000 : (INTEGER)0xFF80)) )
		DX = GetNextStroke(LocalStrokePtr);
	    LocalX += DX;
	    LocalY += (!bFlippedYs ? GetNextStroke(LocalStrokePtr) :
				      -GetNextStroke(LocalStrokePtr));
	    TransdLocalX = MulDiv(LocalX, XNumerator, XDenominator);
	    TransdLocalY = MulDiv(LocalY, YNumerator, YDenominator);
	    if (TransdLocalY == YNumerator) TransdLocalY--;
	    XP = TransdLocalX + BoldShift + ((ftAccel & TC_IA_ABLE) ? 
		    (YNumerator - (bFlippedYs ? -TransdLocalY
		      : TransdLocalY))>>1 : 0); 

	    if (bFlippedXs) XP = -XP;
	    if (bMove) {
	        MoveTo(hDC,
                    xPos + RotatedX(XP, TransdLocalY, Orientation),
                    yPos + RotatedY(XP, TransdLocalY, Orientation));
                LocalNumStrokeBytes -= (WideFormat ? 6 : 3);
            }
            else {
                LineTo(hDC,
                    xPos + RotatedX(XP, TransdLocalY, Orientation),
                    yPos + RotatedY(XP, TransdLocalY, Orientation));
                LocalNumStrokeBytes -= (WideFormat ? 4 : 2);
            }
        }
    }

    if ((ftAccel & TC_UA_ABLE) || (ftAccel & TC_SO_ABLE)) {
        if (RightExtend) {
            Left = 0;
            Right = xSize + Embolden + ExtraSpacing;
        }
        else {
            Left = -ExtraSpacing;
            Right = xSize + Embolden;
        }
	if (bFlippedXs) {
	    Left = -Left;
	    Right = -Right;
	}

        Ascent = MulDiv(PFont_Ptr->dfAscent, YNumerator, YDenominator);
        if (ftAccel & TC_UA_ABLE) {
            TwoPixels = MulDiv(2, YNumerator, YDenominator);
            if (TwoPixels < 2) 
                TwoPixels = 2;
            LineOffset = ((YNumerator >= Ascent + TwoPixels) ? 
                Ascent + TwoPixels : 
                YNumerator);

            ItalicShift = (ftAccel & TC_IA_ABLE) ?
				(YNumerator-LineOffset+1)>>1 : 0;
	    if (bFlippedYs)	       // move in opposite direction if needed
	        LineOffset = -LineOffset;
	    if (bFlippedXs)
		ItalicShift = -ItalicShift;

            MoveTo(hDC,
                xPos + RotatedX(Left + ItalicShift, LineOffset, Orientation),
                yPos + RotatedY(Left + ItalicShift, LineOffset, Orientation));

            LineTo(hDC,
                xPos + RotatedX(Right + ItalicShift, LineOffset, Orientation),
                yPos + RotatedY(Right + ItalicShift, LineOffset, Orientation));
        }

        if (ftAccel & TC_SO_ABLE) {
            IntLeading = MulDiv(PFont_Ptr->dfInternalLeading, YNumerator, YDenominator);
            LineOffset = (((Ascent - IntLeading) * 2) / 3) + IntLeading;
            ItalicShift = ((ftAccel & TC_IA_ABLE) ? (YNumerator - LineOffset + 1) >>1 : 0);
	    if (bFlippedYs)	/* move the opposite direction if needed */
	        LineOffset = (-LineOffset);
	    if (bFlippedXs)
		ItalicShift = -ItalicShift;
            MoveTo(hDC,
                xPos + RotatedX(Left + ItalicShift, LineOffset, Orientation),
                yPos + RotatedY(Left + ItalicShift, LineOffset, Orientation));
            LineTo(hDC,
                xPos + RotatedX(Right + ItalicShift, LineOffset, Orientation),
                yPos + RotatedY(Right + ItalicShift, LineOffset, Orientation));
        }
    }
}


/**************************Public*Routine*******************************\
*
* INTEGER NEAR FASTCALL NormalizeAngle(INTEGER Angle)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*        1985 12:00:00  -by-    Ed Mills
* Creation
\***********************************************************************/

INTEGER NEAR FASTCALL NormalizeAngle(INTEGER Angle)
{
    while (Angle >= 360 * 10) Angle -= 360 * 10;
    while (Angle < 0) Angle += 360 * 10;

#if 0		// Forces all angles to lie on the axes
    if ((Angle >= 3150) || (Angle < 450)) Angle = 0;
    else if (Angle < 1350) Angle = 900;
    else if (Angle < 2250) Angle = 1800;
    else Angle = 2700;
#endif

    return Angle;
}


/**************************Public*Routine*******************************\
* #if 0
* BOOL NEAR PASCAL VectorRound(X, Y, Escapement, lpRoundedPoint)
* INTEGER         X;
* INTEGER         Y;
* INTEGER         Escapement;
* LPPOINT         lpRoundedPoint;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*        1985 12:00:00  -by-    Ed Mills
* Creation
\***********************************************************************/

#if 0
BOOL NEAR PASCAL VectorRound(X, Y, Escapement, lpRoundedPoint)
INTEGER         X;
INTEGER         Y;
INTEGER         Escapement;
LPPOINT         lpRoundedPoint;
{
/* ??????????????????????????????????????? To be implemented. ????????????? */
    lpRoundedPoint->xcoord = X;
    lpRoundedPoint->ycoord = Y;
}
#endif

/**************************Public*Routine*******************************\
*
* void NEAR PASCAL CalcBoundingPoly(INTEGER FirstXPos, INTEGER FirstYPos, 
*			LPRECT lpFirstCharBox, INTEGER LastXPos, 
*			INTEGER LastYPos, LPRECT lpLastCharBox, 
*			INTEGER ySize, LPRECT lpMaxCharBox,
*			INTEGER ExtraSpacing, INTEGER Embolden, 
*			INTEGER ftAccel, INTEGER Escapement, 
*			INTEGER Orientation, INTEGER LocalEscapement, 
*			LPPOINT lpBoundingPoly, INTEGER FAR *lpCount, 
*			LPRECT lpBoundingRect, BOOL bFlippedYs)
*
* lpFirstCharBox, lpLastCharBox, and lpMaxCharBox include embolden and
* extraSpacing
* 
* Here we calculate the bounding polygon and rectangle for the string.
*
* Effects: ?
*
* Warnings: ?
*
* History:
* 17-Mar-1989  -by- Amit Chatterjee [amitc] 
*	The left edge of the bounding box need not necessarily
*	be at the startposition (for top left allignment), it should
*	be offset be the relative position of the left edge of the 
*	first character. Other alignments are to be treated similarly.
*
\***********************************************************************/

void NEAR PASCAL CalcBoundingPoly(FirstXPos, FirstYPos, lpFirstCharBox,
		LastXPos,  LastYPos,  lpLastCharBox, ySize, lpMaxCharBox,
		ExtraSpacing, Embolden, ftAccel, Escapement, Orientation,
		LocalEscapement, lpBoundingPoly, lpCount, lpBoundingRect,
		bFlippedYs)
INTEGER     FirstXPos;
INTEGER     FirstYPos;
LPRECT      lpFirstCharBox;   /* Includes Embolden and ExtraSpacing. */
INTEGER     LastXPos;
INTEGER     LastYPos;
LPRECT      lpLastCharBox;    /* Includes Embolden and ExtraSpacing. */
INTEGER     ySize;
LPRECT      lpMaxCharBox;     /* Includes Embolden and ExtraSpacing. */
INTEGER     ExtraSpacing;
INTEGER     Embolden;
INTEGER     ftAccel;
INTEGER     Escapement;
INTEGER     Orientation;
INTEGER     LocalEscapement;
LPPOINT     lpBoundingPoly;
INTEGER     FAR *lpCount;
LPRECT      lpBoundingRect;
BOOL  	    bFlippedYs;

/* Here we calculate the bounding polygon and rectangle for the string.
   We need to take into account any extra spacing.
   We need to check if there is only one character in the string.
   */

{
    RECT        AltBoundingRect;
    INTEGER     i;

/* ???????????????????????????????????????????????????????????????????????? */
/* Here we assume the LocalEscapement is a multiple of
       90 degrees. Some day that will change.
    /* ???????????????????????????????????????????????????????????????????????? */
    switch (LocalEscapement)
    {

    case 0:
        lpBoundingRect->left = FirstXPos + lpFirstCharBox->left ;
        lpBoundingRect->right = 
            LastXPos + lpLastCharBox->right + ((ftAccel & TC_IA_ABLE) ? ySize>>1 : 0);
        lpBoundingRect->top  = FirstYPos;
        lpBoundingRect->bottom = FirstYPos + (!bFlippedYs ? ySize : -ySize);
        break;

    case 1800:
        lpBoundingRect->left = 
            FirstXPos + lpFirstCharBox->right + ((ftAccel & TC_IA_ABLE) ? ySize>>1 : 0);
        lpBoundingRect->right = LastXPos + lpLastCharBox->left;
        lpBoundingRect->top  = FirstYPos;
        lpBoundingRect->bottom = FirstYPos + (!bFlippedYs ? ySize : -ySize);
        break;

    case 900:
        lpBoundingRect->top  = FirstYPos + ySize;
        lpBoundingRect->bottom = LastYPos + lpLastCharBox->top;
        lpBoundingRect->left = FirstXPos;
        lpBoundingRect->right = 
            FirstXPos + lpMaxCharBox->right + ((ftAccel & TC_IA_ABLE) ? ySize>>1 : 0);
        break;

    case 2700:
        lpBoundingRect->top  = FirstYPos;
        lpBoundingRect->bottom = LastYPos + lpLastCharBox->bottom;
        lpBoundingRect->left = FirstXPos;
        lpBoundingRect->right = 
            FirstXPos + lpMaxCharBox->right + ((ftAccel & TC_IA_ABLE) ? ySize>>1 : 0);
        break;
    }

    AltBoundingRect.top    = lpBoundingRect->bottom;
    AltBoundingRect.bottom = lpBoundingRect->top;
    AltBoundingRect.left   = lpBoundingRect->left;
    AltBoundingRect.right  = lpBoundingRect->right;

    RotBoundingRect(lpBoundingRect, Orientation, FirstXPos, FirstYPos);
    RotBoundingRect((LPRECT) & AltBoundingRect, Orientation, FirstXPos, FirstYPos);

/* ???????????????????????????????????????????????????????????????????????? */
/* Here we assume the LocalEscapement is a multiple of
       90 degrees. Some day that will change.
    /* ???????????????????????????????????????????????????????????????????????? */
    lpBoundingPoly[0].xcoord = lpBoundingRect->left;
    lpBoundingPoly[0].ycoord = lpBoundingRect->top;
    lpBoundingPoly[1].xcoord = AltBoundingRect.right;
    lpBoundingPoly[1].ycoord = AltBoundingRect.bottom;
    lpBoundingPoly[2].xcoord = lpBoundingRect->right;
    lpBoundingPoly[2].ycoord = lpBoundingRect->bottom;
    lpBoundingPoly[3].xcoord = AltBoundingRect.left;
    lpBoundingPoly[3].ycoord = AltBoundingRect.top;

    /* special case for non-rotated, italicized font */
    if ((LocalEscapement == 0) && (Orientation == 0) && (ftAccel & TC_IA_ABLE))
    {
	lpBoundingPoly[0].xcoord += (ySize >> 1);
	lpBoundingPoly[2].xcoord -= (ySize >> 1);
    }

    *lpCount = 4;

/* ???????????????????????????????????????????????????????????????????????? */
/* For the angled case we're just going to have to punt and give the positive
       length bounding box. */
    if ((Escapement % 900) || (Orientation % 900))
    {
/* We search through looking for the mins and maxs in each direction. */
        lpBoundingRect->left   = 
            lpBoundingRect->top    = MAXINT;
        lpBoundingRect->right  = 
            lpBoundingRect->bottom = MININT;
        for (i = 0; i < 4; i++)
        {

            if (lpBoundingRect->left   > lpBoundingPoly[i].xcoord)
                lpBoundingRect->left   = lpBoundingPoly[i].xcoord;
            if (lpBoundingRect->right  < lpBoundingPoly[i].xcoord)
                lpBoundingRect->right  = lpBoundingPoly[i].xcoord;
            if (lpBoundingRect->top    > lpBoundingPoly[i].ycoord)
                lpBoundingRect->top    = lpBoundingPoly[i].ycoord;
            if (lpBoundingRect->bottom < lpBoundingPoly[i].ycoord)
                lpBoundingRect->bottom = lpBoundingPoly[i].ycoord;
        }
    }
}


/**************************Public*Routine*******************************\
*
* void NEAR PASCAL RotBoundingRect(LPRECT lpBoundingRect, INTEGER Orientation,
*				   INTEGER XPos, INTEGER YPos)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*        1985 12:00:00  -by-    Ed Mills
* Creation
\***********************************************************************/

void NEAR PASCAL RotBoundingRect(LPRECT lpBoundingRect, INTEGER Orientation,
				 INTEGER XPos, INTEGER YPos)
{

    INTEGER left;
    INTEGER top;
    INTEGER right;
    INTEGER bottom;

#if 0
/* Switch the box around to the proper rotation assuming 90 degree angles. */
    switch (Orientation)
    {
    case 0:
/* It's already where we need it. */
        left   = lpBoundingRect->left;
        top    = lpBoundingRect->top;
        right  = lpBoundingRect->right;
        bottom = lpBoundingRect->bottom;
        break;

    case 1800:
/* Flop it over. */
        left   = 2 * XPos - lpBoundingRect->left;
        top    = 2 * YPos - lpBoundingRect->top;
        right  = 2 * XPos - lpBoundingRect->right;
        bottom = 2 * YPos - lpBoundingRect->bottom;
        break;

    case 900:
/* Rotate it. */
        left   = XPos + lpBoundingRect->top - YPos;
        top    = YPos + XPos - lpBoundingRect->left;
        right  = XPos + lpBoundingRect->bottom - YPos;
        bottom = YPos + XPos - lpBoundingRect->right;
        break;

    case 2700:
/* Rotate and flop it over. */
        left   = XPos + YPos - lpBoundingRect->top;
        top    = YPos + lpBoundingRect->left - XPos;
        right  = XPos + YPos - lpBoundingRect->bottom;
        bottom = YPos + lpBoundingRect->right - XPos;
        break;
    }
#endif

/* Rotate the whole thing back into screen space.
       We make sure to rotate about the origin of the string. */
    left   = RotatedX(lpBoundingRect->left - XPos,
        lpBoundingRect->top - YPos,
        Orientation) + XPos;
    top    = RotatedY(lpBoundingRect->left - XPos,
        lpBoundingRect->top - YPos,
        Orientation) + YPos;
    right  = RotatedX(lpBoundingRect->right - XPos,
        lpBoundingRect->bottom - YPos,
        Orientation) + XPos;
    bottom = RotatedY(lpBoundingRect->right - XPos,
        lpBoundingRect->bottom - YPos,
        Orientation) + YPos;

    lpBoundingRect->left   = left;
    lpBoundingRect->top    = top;
    lpBoundingRect->right  = right;
    lpBoundingRect->bottom = bottom;

}


/**************************Public*Routine*******************************\
*
* INTEGER NEAR PASCAL ConstrainOrientation(INTEGER Orientation,
*					   INTEGER LocalEscapement)
*
* Make sure the angle between the escapement and orientation (LocalEscapement)
* is a multiple of 90 degrees.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*        1985  -by-    Ed Mills
*		Creation
\***********************************************************************/

INTEGER NEAR PASCAL ConstrainOrientation(INTEGER Orientation,
					 INTEGER LocalEscapement)
{
    REGISTER INTEGER    Remainder;

    if ((Remainder = (LocalEscapement % 900)) > 450)
        return NormalizeAngle(Orientation - (900 - Remainder));
    return Orientation + Remainder;
}
