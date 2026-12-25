/*****************************************************************************
*                                                                            *
*  FONT.H                                                                    *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Export for FONTLYR.C                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created by Neelmah
*     02/04/91 Maha     changed ints to INT
*
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

BOOL FAR PASCAL FLoadFontTable   ( QDE );
BOOL FAR PASCAL DestroyFontTable ( QDE );
BOOL FAR PASCAL DelSFontInfo     ( QDE );
VOID FAR PASCAL SelFont          ( QDE, INT );
BOOL FAR PASCAL SelSplAttrFont   ( QDE, INT, INT );
VOID FAR PASCAL FindDevType      ( HDS );
VOID FAR PASCAL DeSelectFont     ( HDS );
