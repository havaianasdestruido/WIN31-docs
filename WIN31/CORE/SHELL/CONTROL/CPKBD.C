/*

cpmouse.c
contained in Control Panel

This file holds all the code for the items concerning the keyboard:

*/

#define WIN31
#include "cutout.h"
#include "control.h"

#define KSPEED_MIN      0
#define KSPEED_MAX      31
#define KSPEED_RANGE    (KSPEED_MAX - KSPEED_MIN + 1)

/* The following added for keyboard delay control by C. Stevens, Oct. 90 */

#define KDELAY_MIN 0
#define KDELAY_MAX 3
#define KDELAY_RANGE (KDELAY_MAX - KDELAY_MIN + 1)


int nSpeedScrollPos;    /* current keyboard speed scroll bar position */
int nDelayScrollPos;    /* current keyboard delay scroll bar position */

BOOL NEAR PASCAL KeyboardSpeedSupported(void);


BOOL CALLBACK KeyboardDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  char szTemp[81];
  HWND hCtrl;
  BOOL bErrMem;
  static int nKbdOrig;
  int *pnScrollPtr;
  int nMin,nMax,nRange;
  static WORD wOriginalDelay, wOriginalSpeed;

  switch (message) 
    {
      case WM_INITDIALOG:
        HourGlass(TRUE);

        if (!KeyboardSpeedSupported())
          {
            HourGlass(FALSE);
            bErrMem = !LoadString(hInst, KBD, szTemp, sizeof(szTemp));
            if (bErrMem)
                ErrMemDlg(hDlg);
            else
                MessageBox(hDlg, szTemp, szCtlPanel, MB_OK|MB_ICONINFORMATION);

            goto KEYBOARDENDDLG;
          }

   /* Get initial settings and set up scroll bars.  The keyboard delay
      scroll bar logic added by C. Stevens, Oct. 90 */

        SystemParametersInfo(SPI_GETKEYBOARDSPEED, NULL, &wOriginalSpeed, FALSE);
        SystemParametersInfo(SPI_GETKEYBOARDDELAY, NULL, &wOriginalDelay, FALSE);

        nSpeedScrollPos = wOriginalSpeed;
        nDelayScrollPos = KDELAY_MAX - wOriginalDelay + KDELAY_MIN;

        SetScrollRange(GetDlgItem(hDlg, KSPEED_SCROLL), SB_CTL, KSPEED_MIN, KSPEED_MAX, FALSE);
        SetScrollPos(GetDlgItem(hDlg, KSPEED_SCROLL), SB_CTL, nSpeedScrollPos, FALSE);

        SetScrollRange(GetDlgItem(hDlg, KDELAY_SCROLL), SB_CTL,KDELAY_MIN,KDELAY_MAX,FALSE);
        SetScrollPos(GetDlgItem(hDlg, KDELAY_SCROLL), SB_CTL,nDelayScrollPos,FALSE);

        HourGlass(FALSE);
        break;

      case WM_HSCROLL:

        /* Determine which scroll bar is being used.  Copy its attributes
           into nKbdOrig,nMin,nMax,nRange,pnScrollPtr, and hCtrl.  This
           code added to process keyboard speed AND delay scrollbars.
           C. Stevens, Oct. 90 */

        if (HIWORD(lParam) == GetDlgItem(hDlg, KSPEED_SCROLL)) {
           if (wParam != SB_ENDSCROLL)
              nKbdOrig = nSpeedScrollPos;
           nMin = KSPEED_MIN;
           nMax = KSPEED_MAX;
           nRange = KSPEED_RANGE;
           pnScrollPtr = &nSpeedScrollPos;
           hCtrl = GetDlgItem(hDlg, KSPEED_SCROLL);
        } else {
           if (wParam != SB_ENDSCROLL)
              nKbdOrig = nDelayScrollPos;
           nMin = KDELAY_MIN;
           nMax = KDELAY_MAX;
           nRange = KDELAY_RANGE;
           pnScrollPtr = &nDelayScrollPos;
           hCtrl = GetDlgItem(hDlg, KDELAY_SCROLL);
        }

        switch(wParam) 
          {
            case SB_LINEUP:
              if (--(*pnScrollPtr) < nMin)
                  *pnScrollPtr = nMin;
              break;

            case SB_LINEDOWN:
              if (++(*pnScrollPtr) > nMax)
                  *pnScrollPtr = nMax;
              break;

            case SB_PAGEUP:
              if ((*pnScrollPtr -= (nRange / 4)) < nMin)
                  *pnScrollPtr = nMin;
              break;

            case SB_PAGEDOWN:
              if ((*pnScrollPtr += (nRange / 4)) > nMax)
                  *pnScrollPtr = nMax;
              break;

            case SB_THUMBPOSITION:
              *pnScrollPtr = LOWORD(lParam);
              break;

            case SB_TOP:
              *pnScrollPtr = nMin;
              break;

            case SB_BOTTOM:
              *pnScrollPtr = nMax;
              break;

            case SB_ENDSCROLL:

              /* Form keyboard driver byte from keyboard delay and speed.
                 Added by C. Stevens, Oct. 90 */

              if (nKbdOrig != *pnScrollPtr) {
                 SystemParametersInfo (SPI_SETKEYBOARDSPEED,nSpeedScrollPos,
                                       0L,FALSE);
                 SystemParametersInfo (SPI_SETKEYBOARDDELAY,KDELAY_MAX - 
                                       nDelayScrollPos + KDELAY_MIN,0L,FALSE);
              }
              SetDlgItemText(hDlg, KSPEED_EDIT , MYNUL);
              break;
          } 

        if (nKbdOrig != *pnScrollPtr && wParam != SB_ENDSCROLL)
          {
            SetScrollPos(hCtrl, SB_CTL, *pnScrollPtr, TRUE);
          }
        break;

      case WM_COMMAND:
        switch (wParam) 
          {
	    case IDD_HELP:
	      goto DoHelp;

            case IDOK:
              HourGlass(TRUE);

              /* Form keyboard driver byte from keyboard delay and speed.
                 Added by C. Stevens, Oct. 90 */

              SystemParametersInfo (SPI_SETKEYBOARDSPEED,nSpeedScrollPos,
                                    0L,TRUE);
              SystemParametersInfo (SPI_SETKEYBOARDDELAY,
                                    KDELAY_MAX - nDelayScrollPos + KDELAY_MIN,
                                    0L,TRUE);

              SendWinIniChange(WININIWINDOWS);
              EndDialog(hDlg,NULL);
              HourGlass(FALSE);
              break;

            case IDCANCEL:

            /* restore original keyboard speed */

              SystemParametersInfo (SPI_SETKEYBOARDSPEED,wOriginalSpeed,
                                    0L,FALSE);
              SystemParametersInfo (SPI_SETKEYBOARDDELAY,wOriginalDelay,
                                    0L,FALSE);

KEYBOARDENDDLG:
              EndDialog(hDlg,NULL);
              break;
          }
        break;

      default:
       	  if (message == wHelpMessage) {
DoHelp:
	     CPHelp(hDlg);

	     return TRUE;
	  } else
	     return FALSE;
        break;
    }
  return(TRUE);
}


BOOL NEAR PASCAL KeyboardSpeedSupported()
{
    HANDLE hKeyboardModule;

    hKeyboardModule = GetModuleHandle("KEYBOARD");

    if (!hKeyboardModule)
    	return FALSE;

    if (GetProcAddress(hKeyboardModule, "SetSpeed"))
	return TRUE;
    else
    	return FALSE;
}
