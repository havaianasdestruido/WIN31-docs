/*
 * Battlow.c
 *
 * (C) Copyright Intel Corporation. 1991-92
 *
 * Functions releated to displaying a blinking icon when
 * battery is low.
 */

#include <windows.h>
#include "power.h"

char *szClass = "BatteryLowClass";		// BatteryLowClass Window
static WORD	onFlag;

extern char cBatteryLowMsg[];
extern char cWarningString[];
extern struct BatteryInfoStruct BatteryInfo;
extern HANDLE hThisInstance;

/*
 * ShowFlashingIcon
 *
 * Description:
 *	This function displays a flashing battery-plug icon to
 * indicate the battery low condition.
 *
 * Returns:
 *	None
 */

void far
ShowFlashingIcon ()
{
	HWND	hwnd;
	char	cBattLowTitle[SIZEOFBATTLOWICONTITLE+1];

	LoadString (hThisInstance, IDS_BATTLOWICONTITLE,
		    cBattLowTitle, SIZEOFBATTLOWICONTITLE);

	RegisterBatteryLowWndClass();
	hwnd = CreateWindow (szClass,
			(LPSTR) cBattLowTitle,
			WS_OVERLAPPED,
			CW_USEDEFAULT,
			CW_USEDEFAULT,
			CW_USEDEFAULT,
			CW_USEDEFAULT,
			NULL,
			NULL,
			hThisInstance,
			NULL);

	/* Assume that it always succeeds		*/
	onFlag = 1;
	SetTimer (hwnd, ID_TIMER, 1000, NULL);

	ShowWindow (hwnd, SW_SHOWMINNOACTIVE);
	UpdateWindow (hwnd);
}

void
RegisterBatteryLowWndClass()
{
	WNDCLASS	wndclass;

	wndclass.style 		= CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wndclass.lpfnWndProc	= BatteryLowWndProc;
	wndclass.cbClsExtra	= 0;
	wndclass.cbWndExtra	= 0;
	wndclass.hInstance	= hThisInstance;
	wndclass.hIcon		= LoadIcon (hThisInstance, 
					(LPSTR) MAKEINTRESOURCE (PMICON));
	wndclass.hCursor	= LoadCursor (NULL, IDC_ARROW);
	wndclass.hbrBackground	= COLOR_WINDOW;
	wndclass.lpszMenuName	= NULL;
	wndclass.lpszClassName	= szClass;

	RegisterClass (&wndclass);
}

long FAR PASCAL BatteryLowWndProc (HWND hwnd, WORD message, WORD wParam,
				 LONG lParam)
{
	char 		szBatteryLowMsg [SIZEOFBATTERYLOWMSG];	
	char 		szBattLowWndTitle [SIZEOFTITLESTRING];

	switch (message) {
		case WM_QUERYOPEN:
		case WM_LBUTTONDBLCLK:
			/*
	 		 * Read the battery low message from the string
	 		 * table
	 		 */
			LoadString (hThisInstance, IDS_BATTERYLOWMSG,
			 	(LPSTR)	szBatteryLowMsg, SIZEOFBATTERYLOWMSG);
			LoadString (hThisInstance, IDS_BATTLOWICONTITLE,
	    			(LPSTR)	szBattLowWndTitle, SIZEOFTITLESTRING);

			/* Show Message box		   */
			MessageBox (hwnd,
				    (LPSTR) szBatteryLowMsg,
				    (LPSTR) szBattLowWndTitle,
				    MB_OK|MB_ICONEXCLAMATION|MB_APPLMODAL);
			return (0);
		case WM_TIMER:
			if (onFlag)
				onFlag = 0;
			else
				onFlag = 1;

			FlashWindow (hwnd, onFlag);
			
	    		if (GetPowerStatus() != 0xff) {
				if (BatteryInfo.ACLineStatus != ONLINE) {
					if ((BatteryInfo.BatteryStatus !=
								BATT_HIGH &&
				    		BatteryInfo.BatteryStatus !=
							 BATT_UNKNOWN)||
				    		BatteryInfo.BatteryLife < 40)
						return (0);
				}
			}
			KillTimer (hwnd, ID_TIMER);
			DestroyWindow (hwnd);
			return (0);
		case WM_DESTROY:
			break;
		default:
			break;
	}

	return (DefWindowProc (hwnd, message, wParam, lParam));
}
