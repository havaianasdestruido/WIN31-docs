/**************************************************************************/
/*** SCICALC Scientific Calculator for Windows 3.00.12                  ***/
/*** By Kraig Brockschmidt, Microsoft Co-op, Contractor, 1988-1989      ***/
/*** (c)1989 Microsoft Corporation.  All Rights Reserved.               ***/
/***                                                                    ***/
/*** sciproc.c                                                          ***/
/***                                                                    ***/
/*** Functions contained:                                               ***/
/***    CalcWndProc--Main window procedure.                             ***/
/***                                                                    ***/
/*** Functions called:                                                  ***/
/***    DrawTheStupidThing, GetKey, FlipThePuppy, SetRadix,             ***/
/***    ProcessCommands.                                                ***/
/***                                                                    ***/
/*** Last modification Fri  08-Dec-1989                                 ***/
/*** -by- Amit Chatterjee. [amitc]												   ***/
/***                                                                    ***/
/*** Modified WM_PAINT processing to display fpLastNum rather than      ***/
/*** fpNum if the last key hit was an operator.                         ***/
/***                                                                    ***/
/**************************************************************************/

#include "scicalc.h"

extern HWND        hStatBox, hgWnd;
extern HANDLE      hInst;
extern HBRUSH      hBrushBk;
extern BOOL        bFocus, bFirstPaint, bError;
extern short       nCalc, nLastChar;
extern KEY         keys[NUMKEYS];
extern char        szDec[5], *rgpsz[CSTRINGS];
extern double      fpNum, fpLastNum ;
extern short		 nTempCom ;
extern short		 nPendingError ;

long FAR PASCAL CalcWndProc (hWnd, iMessage, wParam, lParam)
    HWND           hWnd;
    unsigned       iMessage;
    WORD           wParam;
    LONG           lParam;
    {
    short          nID, nTemp;       /* Return value from GetKey & temp.  */
	 double			 fpLocal ;			 /* to save fpNum in paint */

    switch (iMessage)
        {
        case WM_PAINT:
            /* Draw the keys and indicator boxes.                         */
            DrawTheStupidThing();

				/* if an error is pending, then redisplay the error message */
				if  (bError)
				{
					 DisplayError (nPendingError) ;
					 break ;
				}

				/* if the last key hit was an operator then display fpLastNum */
            if  (nTempCom >=AND && nTempCom <=PWR)
				{
                fpLocal = fpNum;
				    fpNum = fpLastNum ;
				    DisplayNum () ;
				    fpNum = fpLocal ;
				}
				else
					 DisplayNum () ;
            break;

        case WM_INITMENUPOPUP:
            /* Gray out the PASTE option if CF_TEXT is not available.     */
            /* nTemp is used here so we only call EnableMenuItem once.    */
	    if (!IsClipboardFormatAvailable(CF_TEXT))
		nTemp=MF_GRAYED | MF_DISABLED;
	    else
		nTemp=MF_ENABLED;

	    EnableMenuItem(GetMenu(hWnd),IDM_PASTE, nTemp);
	    break;

        case WM_LBUTTONDOWN:
            /* Pass the coordinates of the mouse click to GetKey.         */
            nID=GetKey(LOWORD(lParam), HIWORD(lParam));

            /* If nID!=0, a key was hit, so flicker it and do the command */
            if (nID)
                {
                FlipThePuppy(nID);
                ProcessCommands (nID);
                }
            break;


        case WM_COMMAND: /* Interpret all buttons on calculator.          */
            nTemp=0;
            if (HIWORD(lParam)==1 && wParam<=120)
		{
		if (wParam==MOD && nCalc==1)
		    wParam=PERCENT;

                for (;nTemp <NUMKEYS; nTemp++)
                    if (keys[nTemp].id==wParam && keys[nTemp].type!=nCalc)
                        {
                        FlipThePuppy(wParam);
                        break;
			}
		}

            if (nTemp <NUMKEYS)
                ProcessCommands(wParam);
            break;

        case WM_CLOSE:
            DestroyWindow(hgWnd);
            break;

        case WM_DESTROY:
            WinHelp(hgWnd, rgpsz[IDS_HELPFILE], HELP_QUIT, 0L);
            PostQuitMessage(0);
            break;

        case WM_WININICHANGE:
            if (lParam!=0)
                {
                if (lstrcmp((LPSTR)lParam, "colors") &&
                        lstrcmp((LPSTR)lParam, "intl"))
                    break;
                }

            /* Always call if lParam==0 */
            InitSciCalc (FALSE);
            break;

        case WM_SIZE:
            nTemp=SW_SHOW;
            if (wParam==SIZEICONIC)
                nTemp=SW_HIDE;

            if (hStatBox!=0 && (wParam=SIZEICONIC || wParam==SIZENORMAL))
                ShowWindow(hStatBox, nTemp);

            /* Fall through.                                              */


        default:
            return(DefWindowProc(hWnd, iMessage, wParam, lParam));
            //return DefDlgProc(hWnd, iMessage, wParam, lParam);
        }
    return 0L;
    }
