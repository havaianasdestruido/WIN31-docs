/*
 * $Revision:   1.2  $
 *
 *     $Date:   27 Oct 1989 13:15:12  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/neededh.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/neededh.h_v  $
 * 
 *    Rev 1.2   27 Oct 1989 13:15:12   steved
 * 
 * 	Removed _l... prototypes.  They now reside in windows.h.
 * 
 *    Rev 1.1   16 Aug 1989 16:43:00   steved
 * 
 * 	Modified file to make prototypes for _llseek, _lread, _lwrite,
 * 	and _lclose available.
 *
 * neededh.h - 
 *
 * Copyright (C) 1988,1989 Aldus Corporation.  All rights reserved.
 * Copyright (C) 1989 Microsoft Corporation.
 * Copyright (C) 1989 Hewlett-Packard Corporation.
 * Company confidential.
 *
 *
 *	This file contains the needed header file information that is
 *	going to differ based upon which application the soft font installer
 *	is being compiled with.
 */

#ifdef SF_TRANSMIN
#define SFINSTAL_NEEDEDH
#include "device.h"
#endif

#define NO_OUTUTIL
#include "utils.h"
#include "debug.h"

LPSTR FAR PASCAL lmemcpy(LPSTR, LPSTR, WORD);
LPSTR FAR PASCAL lmemset(LPSTR, BYTE, WORD);
LPSTR FAR PASCAL lstrcpy(LPSTR, LPSTR);
LPSTR FAR PASCAL lstrcat( LPSTR, LPSTR );
int FAR PASCAL lstrcmp(LPSTR, LPSTR);
int FAR PASCAL lstrlen(LPSTR);
LPSTR FAR PASCAL lstrncpy(LPSTR, LPSTR, WORD);
