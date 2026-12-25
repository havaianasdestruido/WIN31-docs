/*----------------------------------------------------------------------------*\
|  CreatePrintfWindow (hWnd, pcText,bTiled, iMaxLines)                         |
|                                                                              |
|   Description:                                                               |
|     Creates a tiled window for the depositing of debuging messages.          |
|                                                                              |
|   Arguments:                                                                 |
|     hWnd      - Window handle of the parent window.                          |
|     pcText    - String to appear in the caption bar of the debuging window   |
|     bTiled    - FALSE => window is a popup,  Tiled otherwise.                |
|     iMaxLines - The maximum number of text lines to display in the window    |
|                                                                              |
|   Returns:                                                                   |
|     A window handle of the debuging window, or NULL if a error occured.      |
|                                                                              |
\*----------------------------------------------------------------------------*/

HWND FAR PASCAL CreatePrintfWindow (HWND,LPSTR,BOOL,int);

/*----------------------------------------------------------------------------*\
|  CreatePrintfWin (hParent, lpchName, dwStyle, x, y, dx, dy, iMaxLines)       |
|                                                                              |
|   Description:                                                               |
|     Creates a window for the depositing of debuging messages.                |
|                                                                              |
|   Arguments:                                                                 |
|     hWnd      - Window handle of the parent window.                          |
|     pcName    - String to appear in the caption bar of the debuging window   |
|     dwStyle   - Window style                                                 |
|     x,y       - Location of window                                           |
|     dx,dy     - Size of the window                                           |
|     iMaxLines - The maximum number of text lines to display in the window    |
|                                                                              |
|   Returns:                                                                   |
|     A window handle of the debuging window, or NULL if a error occured.      |
|                                                                              |
\*----------------------------------------------------------------------------*/

HWND FAR PASCAL CreatePrintfWin (HWND,HANDLE,LPSTR,DWORD,WORD,WORD,WORD,WORD,int);

/*----------------------------------------------------------------------------*\
|   wprintf (hWnd,str,...)                                                     |
|                                                                              |
|   Description:                                                               |
|       Writes data into the window hWnd (hWnd must be created with            |
|       CreateDebugWindow ())                                                  |
|       follows the normal C printf definition.                                |
|                                                                              |
|   Arguments:                                                                 |
|       hWnd            window handle for the Degubing window                  |
|       str             printf control string                                  |
|       ...             extra parameters as required by the contol string      |
|                                                                              |
|   NOTE: if hWnd == NULL text will be printed in the window used in the last  |
|	  call to wprintf.						       |
\*----------------------------------------------------------------------------*/

int FAR cdecl wprintf  (HWND,LPSTR,...);
int FAR cdecl vwprintf (HWND,LPSTR,LPSTR);

/*-------------------------------------------------------------------------*\
|   WinPrintf (str,...) 						    |
|                                                                           |
|   Description:                                                            |
|	Writes formated string to either window or com1 		    |
|       follows the normal C printf definition.                             |
|                                                                           |
|   special string format:						    |
|	%W	- Enable output to window				    |
|	%C	- Enable output to COM1:				    |
|	%!	- Turn off output					    |
|	%>file	- Write output to file					    |
|	%>>file - Append output to file 				    |
|	%2	- Output to secondary Monitor (ingnored if none)	    |
|                                                                           |
|       %M      - place output in a Message Box                             |
|       %A      - place output in a Assert Box                              |
|                                                                           |
|   Arguments:                                                              |
|       hWnd            window handle for the Degubing window               |
|       str             printf control string                               |
|       ...             extra parameters as required by the contol string   |
|                                                                           |
|   Return Value:							    |
|	Number of chars output (IDOK/IDCANCEL, for %M)			    |
|                                                                           |
\*-------------------------------------------------------------------------*/

int FAR cdecl WinPrintf(LPSTR,...);
int FAR cdecl vWinPrintf(LPSTR,LPSTR);

/*
 *  WPF_CHARQUE
 *
 *  window style used to get char queing
 */
#define WPF_CHARQUE	0x00000001L

/*
 *  Custom Messages reconized or send by printf windows.
 *
 *  WPF_NTEXT
 *
 *  sent to the parent of a printf window when the user enters a string
 *  and presses return.
 *
 *	wParam = windows handle of printf window.
 *	lParam = LPSTR to newly entered text.
 *
 *
 *  WPF_NCHAR
 *
 *  sent to the parent of a printf window when the user types a new char
 *
 *	wParam = windows handle of printf window.
 *      lParam = LOWORD = vir key code of key pressed
 *
 */

#define WPF_NTEXT     (WM_USER + 100)
#define WPF_NCHAR     (WM_USER + 101)
#define WPF_SETFONT   (WM_USER + 102)
#define WPF_GETFONT   (WM_USER + 103)
#define WPF_SETTABS   (WM_USER + 104)
#define WPF_CLEAR     (WM_USER + 105)
#define WPF_SETNLINES (WM_USER + 106)
#define WPF_GETNLINES (WM_USER + 107)

/*
 *  WinPrintf menu id's
 */
#define WPF_FONT_FIXED      0xE100
#define WPF_FONT_SYSTEM     0xE200

#define WPF_OUTPUT_COM1     0xE300
#define WPF_OUTPUT_WIN      0xE400
#define WPF_OUTPUT_FILE     0xE500
#define WPF_OUTPUT_MONITOR  0xE600
#define WPF_OUTPUT_NONE     0xE700

#define WPF_CLEAR_WIN       0xE800

/* flags for _lseek */
#define  SEEK_CUR 1
#define  SEEK_END 2
#define  SEEK_SET 0

#ifdef DEBUG
        extern  int FAR PASCAL __WinAssert(LPSTR,int);
        #define WinAssert(exp)((exp) ? 0 : __WinAssert((LPSTR)__FILE__,__LINE__))
#else
        #define WinAssert(exp) 0
        #define WinEval(exp) (exp)
#endif

#ifdef DEBUG
        #define dprintf(x)   WinPrintf x
#else
        #define dprintf(x)   0
#endif
