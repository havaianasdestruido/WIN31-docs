/*****************************************************************************
*                                                                            *
*  PRINTSET.H                                                                *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Program Description: Printer setup routines.                              *
*                                                                            *
******************************************************************************
*                                                                            *
*  Revision History:  Created 3/27/89 by Robert Bunney                       *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Known Bugs: None                                                          *
*                                                                            *
*                                                                            *
*                                                                            *
*****************************************************************************/
/******************
**
**  This include file exports the entry points for the printer setup library.
**  To use this library:
**  1) place DLGFNPRINTSETUP in the export section of your .DEF file
**  2) rcinclude this file (printset.h) in your .RC file
**  3) link with PRINTSET.LIB
**  4) call DlgPrintSetup() with your main window handle to evoke the
**     the printer setup routine.
**
**     c-kraigb: modified printset.c in DlgPrintSetup to take an LPSTR
**     to a buffer to receive the printer that gets selected.  This
**     string was being written to win.ini but is now instead returned
**     in this buffer.  The application can then parse out the printer
**     and ports.  There may be something in this routine to do that.
**
**
********************/

#define DLGPRINTSET_OK          101
#define DLGPRINTSET_CANCEL      IDCANCEL
#define DLGPRINTSET_SETUP       103
#define DLGPRINTSET_DUMMYTEXT   104
#define DLGPRINTSET_LISTBOX     105

#define IDS_NOTFINDPRN         9999
#define IDS_PRNSETUP           9998
#define IDS_PRNSYNTAX          9997

#ifdef RC_INVOKED

PRINTER_SETUP DIALOG LOADONCALL MOVEABLE DISCARDABLE 16, 16, 186, 82
STYLE WS_DLGFRAME | WS_POPUP
BEGIN
     CONTROL "", DLGPRINTSET_LISTBOX, "listbox", LBS_NOTIFY | LBS_SORT | LBS_STANDARD | WS_BORDER | WS_VSCROLL | WS_CHILD, 5, 15, 129, 56
     CONTROL "&Printer:", DLGPRINTSET_DUMMYTEXT, "static", SS_LEFT | WS_CHILD, 6, 4, 32, 9
     CONTROL "OK", DLGPRINTSET_OK, "button", BS_DEFPUSHBUTTON | WS_TABSTOP | WS_CHILD, 140, 8, 40, 14
     CONTROL "Cancel", DLGPRINTSET_CANCEL, "button", BS_PUSHBUTTON | WS_TABSTOP | WS_CHILD, 140, 26, 40, 14
     CONTROL "&Setup...", DLGPRINTSET_SETUP, "button", BS_PUSHBUTTON | WS_TABSTOP | WS_CHILD, 140, 59, 40, 14
END

#else

extern int far pascal DlgfnPrintSetup();
extern int far pascal DlgPrintSetup (HWND, LPSTR);

#endif
