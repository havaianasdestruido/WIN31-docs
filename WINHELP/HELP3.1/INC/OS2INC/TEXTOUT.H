/***************************************************************************
*
*  TEXTOUT.H
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description:	TextOut window specific layer.
*
*****************************************************************************
*
*  Revision History: Created 02/23/89 by Maha
*
*
*****************************************************************************
*
*  Known Bugs:
*		Created by Maha on 02/23/89
*		HDS's in these macro made as QDE as suggested by matt on 
*		03/05/89
****************************************************************************/

/* Win 2.x */
//BOOL  FAR PASCAL TextOut(HDS, short, short, QCH, short);
//DWORD FAR PASCAL GetTextExtent( HDS, QCH, short );

/* Win 3.0 */
BOOL  FAR PASCAL TextOut(HDS, int, int, QCH, int);
DWORD FAR PASCAL GetTextExtent( HDS, QCH, int );

/**************************************************************************
1. WORD FindTextWidth( qde, qchBuf, iIdx, iCount)
   Input:
          qde    - Pointer to displaye environment.
	  qchBuf - pointer to text string
          iIdx   - index to the first byte from where on width is to be
                   calculated.
          iCount - No. of characters to be considered from iIdx position
                   onwards.
   Output:
	  Returns the width of the string.
***************************************************************************/
#define FindTextWidth( qde, qchBuf, iIdx, iCount ) \
      (WORD)GetTextExtent( qde -> hds, qchBuf+iIdx, iCount )

/**************************************************************************
1. WORD FindTextHeight( qde, qchBuf, iIdx, iCount)
   Input:
          qde    - Pointer to displaye environment.
	  qchBuf - pointer to text string
          iIdx   - index to the first byte from where on width is to be
                   calculated.
          iCount - No. of characters to be considered from iIdx position
                   onwards.
   Output:
    Returns the height of the string.
***************************************************************************/
#define FindTextHeight( qde, qchBuf, iIdx, iCount ) \
      HIWORD(GetTextExtent( qde -> hds, qchBuf+iIdx, iCount ))

        
/**************************************************************************
2. WORD FindStringWidth( qde, qchBuf )
  Input: 
         qde    - Pointer to displaye environment.
	 qchBuf - pointer to null terminated string.
  Output:
         Returns the width of the whole string.
***************************************************************************/
#define FindStringtWidth( qde, qchBuf) \
   		(WORD)GetTextExtent( qde -> hds, qchBuf, cbString( qchBuf ) )


/**************************************************************************
3.BOOL DisplayText( qde, qchBuf, iIdx, iCount, ix, iy )
   Input:
          qde    - Pointer to displaye environment.
	  qchBuf   - pointer to text string
          iIdx   - index to the first byte from where on width is to be
                   calculated.
          iCount - No. of characters to be considered from iIdx position
                   onwards.
          ix     - x position where text is to be displayed. 
          iy	 - y position

   Output:
	  NULL
   Displays count no. of characters starting from iIdx position from the 
   text buffer at (ix,iy) location.
***************************************************************************/
#define DisplayText( qde, qchBuf, iIdx, iCount, ix, iy) \
		(BOOL)TextOut( qde -> hds, ix, iy, qchBuf + iIdx, iCount )	

/**************************************************************************
4.BOOL DisplayString( qde, qchBuf, ix, iy )
   Input:
          qde    - Pointer to displaye environment.
	  qchBuf   - pointer to null terminated  string.
          ix     - x position where text is to be displayed. 
          iy	 - y position
   Output:
	  fTrue/fFalse
   Displays the string at the (ix, iy) postion.
***************************************************************************/

#define DisplayString( qde, qchBuf, ix, iy ) \
		(BOOL)TextOut( qde -> hds, ix, iy, qchBuf, cbString( qchBuf ) )	

/**************************************************************************
5. BOOL GetFontInfo(qde, qMet)
   Input:
          qde    - Pointer to displaye environment.
          qMet   - pointer to the font metrics structure.
          
   Output:
	  fTrue/fFalse
***************************************************************************/
#define GetFontInfo( qde, qtm ) \
  		(BOOL)GetTextMetrics( qde->hds, qtm )

typedef struct {
    short int tmHeight;
    short int tmAscent;
    short int tmDescent;
    short int tmInternalLeading;
    short int tmExternalLeading;
    short int tmAveCharWidth;
    short int tmMaxCharWidth;
    short int tmWeight;
    BYTE      tmItalic;
    BYTE      tmUnderlined;
    BYTE      tmStruckOut;
    BYTE      tmFirstChar;
    BYTE      tmLastChar;
    BYTE      tmDefaultChar;
    BYTE      tmBreakChar;
    BYTE      tmPitchAndFamily;
    BYTE      tmCharSet;
    short int tmOverhang;
    short int tmDigitizedAspectX;
    short int tmDigitizedAspectY;
} TM, FAR *QTM;

