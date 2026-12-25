/*****************************************************************************
*                                                                            *
*  winonly.h								    *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent  defines some types used across the WinHelp that are
*		  used when building windows-specific code not intended      *
*		  to be ported to PM.  Such code includes windows.h	     *
*		  instead of winhelp.h, and winhelp.h may define some	     *
*		  types not found in windows.h. 			     *
*		  Currently, shed and hdrv are build with H_WINONLY.	     *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Revision history:							     *
*	      21-Jun-1990 RussPJ  Created, defined HINSTANCE
*	      22-Jun-1990 RussPJ  Changed BITMAPINFOHEADER to BMIH, since
*				  the former is defined differently in PM
*				  and Windows.
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/


typedef HANDLE	HINSTANCE;
typedef HANDLE	HACCEL;
typedef WORD	PARAM1;
typedef LONG	PARAM2;


typedef struct tagBMIH{
  	DWORD	   biSize;
  	DWORD	   biWidth;
  	DWORD	   biHeight;
  	WORD	   biPlanes;
  	WORD	   biBitCount;

	DWORD	   biCompression;
	DWORD	   biSizeImage;
	DWORD	   biXPelsPerMeter;
	DWORD	   biYPelsPerMeter;
	DWORD	   biClrUsed;
	DWORD	   biClrImportant;
} BMIH;

typedef BMIH FAR *LPBMIH;
typedef BMIH *PBMIH;
