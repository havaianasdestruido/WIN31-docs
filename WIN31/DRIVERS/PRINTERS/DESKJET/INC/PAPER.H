/**[f******************************************************************
 * paper.h - 
 *
 * Copyright (C) 1988,1989 Aldus Corporation, Microsoft Corporation.
 * All rights reserved.  Company confidential.
 *
 **f]*****************************************************************/

BOOL FAR PASCAL GetPaperFormat(PAPERFORMAT FAR *, HANDLE, short, short, short);
BOOL FAR PASCAL GetPaperBits(HANDLE, WORD FAR *);
WORD FAR PASCAL Paper2Bit(short);
#ifndef NO_PAPERBANDCRAP
WORD FAR PASCAL ComputeBandBitmapSize(PAPERFORMAT FAR *, LPDJDEVMODE);
void FAR PASCAL ComputeBandingParameters (LPDEVICE, short);
void FAR PASCAL ComputeBandStartPosition(LPPOINT, LPDEVICE, short);
BOOL FAR PASCAL ComputeNextBandRect(LPDEVICE, short, LPRECT);
#endif
