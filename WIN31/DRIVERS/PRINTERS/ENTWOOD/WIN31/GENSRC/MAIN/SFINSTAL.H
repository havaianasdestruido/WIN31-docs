/**[f******************************************************************
 * sfinstal.h - 
 *
 * Copyright (C) 1988 Aldus Corporation.  All rights reserved.
 * Company confidential.
 *
 **f]*****************************************************************/

int FAR PASCAL SoftFontInstall(HANDLE, HWND, LPSTR, BOOL, int);

#define SF_NOABORT		0x0001
#define SF_CHANGES		0x0002
#define SF_PERMALRT		0x0004

extern int gSF_FLAGS;
extern int gFSvers;
