/*****************************************************************************
*
*  SYSTEM.H
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*  This module reads in all of the tagged information from the |SYSTEM file.
*
******************************************************************************
*
*  Testing Notes
*
******************************************************************************
*
*  Current Owner:  w-bethf
*
******************************************************************************
*
*  Released by Development:  07/09/90
*
******************************************************************************
*
*  Revision History:
* 07-Sep-1990 w-BethF   Created
* 19-Oct-1990 LeoN      Added FWsmagFromHfsSz
* 15-Nov-1990 LeoN      FWsmagFromHfsSz becomes FWsmagFromHrgwsmagSz
* 03-Dec-1990 LeoN      PDB changes
* 01-Feb-1991 LeoN      FWsmagFromHrgwsmagNsz takes a near string
* 04-Feb-1991 LeoN      FWsmagFromHrgwsmagNsz becomes IWsmagFromHrgwsmagNsz
*
*****************************************************************************/

/*****************************************************************************
*
*                               Prototypes
*
*****************************************************************************/
BOOL FAR PASCAL FReadSystemFile       (HFS, PDB, WORD *);
BOOL FAR PASCAL IWsmagFromHrgwsmagNsz  (HRGWSMAG, NSZ, QWSMAG);
