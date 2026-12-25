/*****************************************************************************
*                                                                            *
*  NAVPRIV.H                                                                 *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989-1991.                            *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This module contains private defines and prototypes for the NAV           *
*  subsystem.                                                                *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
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
*  Revision History:  Created 04/02/91 by RobertBu
*
*****************************************************************************/


#define FSEARCHABLE     1               /* Can we search this book?         */
#define FINDEX          4               /* index usable from this topic?    */
#define FBROWSEABLE     8               /* browse keys function here?       */
#define FCOPYBMCACHE   64               /* Is the bm cache a copy           */

#define FHasIndex(qde) (qde->FFlags & FINDEX)
#define FSearchableQde(qde) ((qde)->FFlags & FSEARCHABLE)
#define FBrowseableQde(qde) ((qde)->FFlags & FBROWSEABLE)
