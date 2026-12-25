/****************************************************************************/
/*									    */
/*  TASKMAN.H - 							    */
/*									    */
/*	Include for TASKMAN program					    */
/*									    */
/****************************************************************************/
#define WIN31
#include "windows.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  Function Templates							    */
/*									    */
/*--------------------------------------------------------------------------*/
LONG FAR PASCAL TaskmanDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);


/*--------------------------------------------------------------------------*/
/*									    */
/*  Defines								    */
/*									    */
/*--------------------------------------------------------------------------*/

#define LBS_MYSTYLE	    (LBS_NOTIFY | LBS_OWNERDRAWFIXED | WS_VSCROLL)

#define SHOVEIT(x)	    (MAKELONG((x),0))

#define MAXTASKNAMELEN	    80

#define TASKMANDLG	    10

#define IDD_TEXT	    99
#define IDD_TASKLISTBOX     100
#define IDD_TERMINATE	    101
#define IDD_CASCADE	    102
#define IDD_TILE	    103
#define IDD_ARRANGEICONS    104
