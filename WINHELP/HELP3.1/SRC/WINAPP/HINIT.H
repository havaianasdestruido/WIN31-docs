/*----------------------------------------------------------------------------*\
* hinit.h
*
*   Some function prototypes for the hinit module of winhelp, which handles
*   Windows initialization when the program is launched.
*
* 26-Dec-1989 rp-j      Created.
* 04-Oct-1990 LeoN      Added fReg2ndClass FCreate2ndHwnd
* 19-Oct-1990 LeoN      Added initial size parameter to fCreate2ndHwnd.
* 21-Dec-1990 LeoN      Remove fReg2ndClass
* 03-May-1991 LeoN      FCreate2ndHwnd takes additional BOOL
* 29-Jul-1991 RussPJ    Fixed 3.1 #1236 - added FCleanupWindows()
* 31-Jul-1991 RussPJ    3.1 #1347 - Added hpalSystemCopy init and term.
*
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
* Function prototypes exported from hinit
\*----------------------------------------------------------------------------*/

BOOL FAR PASCAL FInitialize(HINS  hinsThis,
                            HINS  hinsPrev,
                            SZ    szCmdLine,
                            int   wCmdShow
                           );

BOOL FAR PASCAL FTerminate( void );

_public BOOL FAR PASCAL FCleanupForWindows( void );

BOOL FAR PASCAL FInitButtons( HWND hwndParent );

void FAR PASCAL SaveWndTut(void);
void FAR PASCAL RestoreWndTut(void);

BOOL FAR PASCAL FCreate2ndHwnd (QCH, LPRECT, BOOL);


extern BOOL fButtonsBusy;      /* Used in hwproc.c, helper.c */
extern HPAL hpalSystemCopy;
