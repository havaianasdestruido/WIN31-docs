/***************************************************************************\
*
*  HUNGARY.H
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description: Shorter names for stuff from windows.h
*
*  Dependencies:
*
*****************************************************************************
*
*  Revision History: Created 03/24/89 by JohnSc (copied and abridged)
*     02/04/91 Maha     changed ints to INT
*
*
*****************************************************************************
*
*  Known Bugs: Too much stuff in here: should be trimmed down to what is
*              actually used in WinHelp 3.0.
*
\***************************************************************************/

#define QWORD   WORD far *
#define QINT    LPINT
typedef long far *QLNG;
#define HND     HANDLE
#define HMEM    HANDLE          /* memory                               */
#define HINS	HINSTANCE
#define HICO    HICON
#define HMNU    HMENU
#define HFNT    HFONT
#define HBRS    HBRUSH
#define HBIT    HBITMAP
#define HCUR    HCURSOR
#define HPAL    HPALETTE
#define PHND    SPHANDLE
#define QHND    LPHANDLE
#define QPRC    FARPROC
#define PPRC    NEARPROC
#define BIT     BITMAP
#define PBIT    PBITMAP
#define QBIT    LPBITMAP
#define CLS     WNDCLASS
#define PCLS    PWNDCLASS
#define QCLS    LPWNDCLASS
#define QMSG    LPMSG
#define WST     WNDSTRUCT
#define QWST    LPWNDSTRUCT
#define PST     PAINTSTRUCT
#define PPST    PPAINTSTRUCT
#define QPST    LPPAINTSTRUCT
#define CST     CREATESTRUCT
#define QCST    LPCREATESTRUCT
#define BRS     LOGBRUSH
#define PBRS    PLOGBRUSH
#define QBRS    LPLOGBRUSH
#define PAT     PATTERN
#define PPAT    PPATTERN
#define QPAT    LPPATTERN
#define PEN     LOGPEN
#define PPEN    PLOGPEN
#define QPEN    LPLOGPEN
#define LF      LOGFONT
#define PLF     PLOGFONT
#define QLF     LPLOGFONT
#define MET     TEXTMETRIC
#define PMET    PTEXTMETRIC
#define QMET    LPTEXTMETRIC

/* definition of the arguments that go into a dialog box routine - no parens! */
#define DIALOGDEF       HWND, unsigned, INT, long

typedef INT     MNU;            /* menu type                            */
typedef INT     DLG;            /* dialog type                          */
typedef HDC     HGS;
typedef WORD    USHORT;

/* EOF */
