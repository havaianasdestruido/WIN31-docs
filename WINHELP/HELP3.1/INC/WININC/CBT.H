/*****************************************************************************
*                                                                            *
*  CBT.H                                                                     *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Exports the CBT interface.                                                *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  RobertBu                                                  *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 11/16/89 by RobertBu
*  08/21/90  RobertBu  Added CBTSEM_BUTTON for button events.
*  10/30/90  RobertBu  Added CBTSEM_MACRO for button macro events
*  02/06/91  RobertBu  Added The CBT_LaunchByName and now pass a string in
*                      wParam to the application.
*  04/02/91  RobertBu  Removed most of the CBT support
*
*****************************************************************************/

VOID FAR PASCAL CBT_LaunchByName(QCH, QCH, QCH, LONG);
VOID FAR PASCAL CBT_Launch(QCH, QCH, LONG);
