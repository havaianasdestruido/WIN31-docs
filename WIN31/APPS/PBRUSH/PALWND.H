/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
HWND FAR PASCAL CreatePalWnd(HWND hwndParent, HPALETTE hpal);

#define PAL_SETFG    (WM_USER+100)
#define PAL_SETBG    (WM_USER+101)
#define PAL_SETPAL   (WM_USER+102)

#define PAL_GETBG    (WM_USER+110)
#define PAL_GETFG    (WM_USER+111)
#define PAL_GETPAL   (WM_USER+112)

#define PAL_FGCLK    (WM_USER+120)
#define PAL_BGCLK    (WM_USER+121)
#define PAL_FGDBLCLK (WM_USER+122)
#define PAL_BGDBLCLK (WM_USER+123)
