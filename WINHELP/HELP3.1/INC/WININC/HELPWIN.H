/*****************************************************************************
*
*  helpwin.h
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Front end for including windows.h
*
******************************************************************************
*
*  Revision History:
* 22-Jun-1990 RussPJ    Changed  BITMAPINFOHEADER to BMIH, since the former is
*                       defined differently in PM and Windows.
*
* 06-Jul-1990 leon      Add DT_RASDISPLAY
* 01-Oct-1990 Maha      Added WM_PAINTICON, WM_ICONERASEBACKGROUND, GCW_HICON
* 02-Nov-1990 RobertBu  Added more Windows specific routines for palette
*                       support (unported)
* 04-Nov-1990 RobertBu  Added CreatePopupMenu and TrackPopupMenu (unported)
* 07-Nov-1990 LeoN      Changed to a front end for the real windows.h
* 17-Apr-1991 LeoN      Added window flag set/test/clear macros
* 24-Apr-1991 LeoN      HELP31 #1019: Add SM_PENWINDOWS
* 03-May-1991 LeoN      Move wHOT_WIN_VERNUM here.
* 15-May-1991 LeoN      Add wBASE_WIN_VERNUM
*
*****************************************************************************/

#define NOCOMM
#include <windows.h>

/* Window Messages */
#define WM_ENTERMENULOOP    0x0211		/* ;Internal */
#define WM_EXITMENULOOP     0x0212		/* ;Internal */
#define WM_NEXTMENU         0x0213		/* ;Internal */
#define WM_DROPOBJECT	    0x022A		/* ;Internal */
#define WM_QUERYDROPOBJECT  0x022B		/* ;Internal */
#define WM_BEGINDRAG	    0x022C		/* ;Internal */
#define WM_DRAGLOOP	    0x022D		/* ;Internal */
#define WM_DRAGSELECT	    0x022E		/* ;Internal */
#define WM_DRAGMOVE	    0x022F		/* ;Internal */
#define WM_ENTERSIZEMOVE    0x0231		/* ;Internal */
#define WM_EXITSIZEMOVE     0x0232		/* ;Internal */

// Strings used for creating windows of pre-defined calsses.
#define WC_BUTTON      "button"
#define WC_STATIC      "static"
#define WC_LISTBOX     "listbox"
#define WC_ENTRYFIELD  "edit"

/* Macros to set, test and clear bits in arbitrary window words.
 */
#define SetWWF(hwnd,ww,wf)  SetWindowWord(hwnd, ww, GetWindowWord(hwnd,ww) | (wf))
#define ClrWWF(hwnd,ww,wf)  SetWindowWord(hwnd, ww, GetWindowWord(hwnd,ww) &~(wf))
#define TestWWF(hwnd,ww,wf) (GetWindowWord(hwnd,ww) & (wf))

#define SetWLF(hwnd,ww,wf)  SetWindowLong(hwnd, ww, GetWindowLong(hwnd,ww) | (wf))
#define ClrWLF(hwnd,ww,wf)  SetWindowLong(hwnd, ww, GetWindowLong(hwnd,ww) &~(wf))
#define TestWLF(hwnd,ww,wf) (GetWindowLong(hwnd,ww) & (wf))

/* Base windows version we run on
 */
#define wBASE_WIN_VERNUM  0x0003        /* Windows 3.00                     */

/* The first version of windows which supports the TOPMOST attribute
 */
#define wHOT_WIN_VERNUM   0x0A03        /* Windows 3.10                     */

/*
 * Windows flags & access macros. We didle with this stuff when playing
 * our own games drawing the non-client area (border & such).
 */
#define WF_ACTIVE	0x0001

#define WS_EX_TOPMOST        0x00000008L
/*------------------------------------------------------------*\
| Used by SetWindowPos()
\*------------------------------------------------------------*/
#define HWND_TOPMOST    ((HWND)-1)
#define HWND_NOTOPMOST  ((HWND)-2)

#define SetStyleF(hwnd,wf)  SetWLF(hwnd,GWL_STYLE,wf)
#define ClrStyleF(hwnd,wf)  ClrWLF(hwnd,GWL_STYLE,wf)
#define TestStyleF(hwnd,wf) TestWLF(hwnd,GWL_STYLE,wf)

#define SetExStyleF(hwnd,wf)  SetWLF(hwnd,GWL_EXSTYLE,wf)
#define ClrExStyleF(hwnd,wf)  ClrWLF(hwnd,GWL_EXSTYLE,wf)
#define TestExStyleF(hwnd,wf) TestWLF(hwnd,GWL_EXSTYLE,wf)

/* Win 3.1 specific items, used with win 3.0 include file.
 */
#define SM_PENWINDOWS        41
