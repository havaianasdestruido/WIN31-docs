#include "cutout.h"

#define WIN31
#define USECOMM
#include "control.h"

#define PORTS 4

extern PSTR pszClose;

int iSetupPort = 1;

char sz386Enh[]		= "386Enh";
char szBase[]		= "COM%dBase";
char szIrq[]		= "COM%dIrq";
char szComPort[]	= "COM1:";

char *pszParitySuf[] = {",e",",o",",n",",m",",s"};
char *pszLenSuf[] = {",4",",5",",6",",7",",8"};
char *pszStopSuf[] = {",1",",1.5",",2"};
char *pszFlowSuf[] = {",x",",p"," "};

short nBaudRates[] = {110, 300, 600, 1200, 2400, 4800, 9600, 19200, 0};
short nDataBits[] = {4, 5, 6, 7, 8, 0};
char *pszParityOpts[] = {"Even","Odd","None","Mark","Space","\0"};
char *pszStopBits[] = {"1","1.5","2","\0"};
char *pszFlowCtl[] = {"Xon / Xoff","Hardware","None","\0"};

#define DEF_BAUD   3 /* 1200 */
#define DEF_WORD   4 /* 8 bits */
#define DEF_PARITY 2 /* None */
#define DEF_STOP   0 /* 1 */
#define DEF_PORT   0 /* Null Port */
#define DEF_SHAKE  2 /* None */
#define PAR_EVEN   0
#define PAR_ODD    1
#define PAR_NONE   2
#define PAR_MARK   3
#define PAR_SPACE  4
#define STOP_1     0
#define STOP_15    1
#define STOP_2     2
#define FLOW_XON   0
#define FLOW_HARD  1
#define FLOW_NONE  2


BOOL CALLBACK AdvancedPortDlg(HWND,unsigned,WORD,LONG);
BOOL CALLBACK CommDlg(HWND hDlg, unsigned message, WORD wParam,
      LONG lParam);
BOOL CALLBACK RestartDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam);


BOOL NEAR PASCAL ChkCommSettings(HWND hDlg)
{
  char szTest[133];
  LPSTR pszVerify;

  SendDlgItemMessage(hDlg,PORT_BAUDRATE, WM_GETTEXT, sizeof(szTest), (LONG)(LPSTR)szTest);
  for (pszVerify = szTest; *pszVerify != '\0'; pszVerify++)
    {
      if ((*pszVerify < '0') || (*pszVerify > '9'))
        {
          if (!LoadString(hInst, ERRORS, szTest, sizeof(szTest)) )
              ErrMemDlg(hDlg);
          else
              MessageBox(hDlg, szTest, szCtlPanel, MB_OK | MB_ICONINFORMATION);
          return(FALSE);                         /* ERROR EXIT */
        }
    }
  return(TRUE);
}


BOOL NEAR PASCAL CheckBaseIOSetting(LPSTR pszBaseIO)
{
  LPSTR pch;

  AnsiUpper(pszBaseIO);

  for (pch = pszBaseIO; *pch; pch++) 
      if ((*pch < '0' || *pch > '9') && (*pch < 'A' || *pch > 'F'))
	  return (FALSE);

  return (TRUE);
}

/* Set dialog items to defaults from win.ini for given port */
/* Port is zero based, 0 = com1, 1 = com2, etc. */

void NEAR PASCAL SetFromWin(HWND hDlg, int Port)
{
  char  szParms[81];               /* parms from win.ini for port */
  LPSTR pszCur, pszNext;
  int nIndex;
  int baud;

  szComPort[3] = (char) ('1' + Port);
  GetProfileString(szPorts, szComPort, MYNUL, szParms, sizeof(szParms));

  StripBlanks(szParms);
  pszCur = szParms;

  /* baud rate */
  pszNext = strscan(pszCur, szComma);
  if (*pszNext)
      *pszNext++ = 0;
  if (*pszCur)
    {
      baud = myatoi(pszCur);
      for (nIndex = 0; nBaudRates[nIndex]; nIndex++)
        {
          if (baud == nBaudRates[nIndex])
              break;
        }
      if (nBaudRates[nIndex] == 0)
          SendDlgItemMessage(hDlg, PORT_BAUDRATE, CB_ADDSTRING, 0, (LONG)(LPSTR)pszCur);
      SendDlgItemMessage(hDlg, PORT_BAUDRATE, CB_SETCURSEL, nIndex, 0L);
    }

  pszCur = pszNext;

  /* parity */
  pszNext = strscan(pszCur, szComma);
  if (*pszNext)
      *pszNext++ = 0;
  StripBlanks(pszCur);
  switch (*pszCur)
    {
      case 'o':
        nIndex = PAR_ODD;
        break;
      case 'e':
        nIndex = PAR_EVEN;
        break;
      case 'n':
        nIndex = PAR_NONE;
        break;
      case 'm':
        nIndex = PAR_MARK;
        break;
      case 's':
        nIndex = PAR_SPACE;
        break;
      default:
        nIndex = DEF_PARITY;
        break;
    }
  SendDlgItemMessage (hDlg,PORT_PARITY,CB_SETCURSEL,nIndex,0L);
  pszCur = pszNext;

  /* word length */
  pszNext = strscan(pszCur, szComma);
  if (*pszNext)
      *pszNext++ = 0;
  StripBlanks(pszCur);
  nIndex = (*pszCur - '4');
  if ( (nIndex >= 0) && (nIndex <= 4) )
     SendDlgItemMessage (hDlg,PORT_DATABITS,CB_SETCURSEL,nIndex,0L);
  else
     SendDlgItemMessage (hDlg,PORT_DATABITS,CB_SETCURSEL,DEF_WORD,0L);
  pszCur = pszNext;

  /* stop bits */
  pszNext = strscan(pszCur, szComma);
  if (*pszNext)
      *pszNext++ = 0;
  StripBlanks(pszCur);
  if (!lstrcmp(pszCur,"1"))
     SendDlgItemMessage (hDlg,PORT_STOPBITS,CB_SETCURSEL,STOP_1,0L);
  else if (!lstrcmp(pszCur,"1.5"))
     SendDlgItemMessage (hDlg,PORT_STOPBITS,CB_SETCURSEL,STOP_15,0L);
  else if (!lstrcmp(pszCur,"2"))
     SendDlgItemMessage (hDlg,PORT_STOPBITS,CB_SETCURSEL,STOP_2,0L);
  else
     SendDlgItemMessage (hDlg,PORT_STOPBITS,CB_SETCURSEL,DEF_STOP,0L);
  pszCur = pszNext;

  /* handshaking: Hardware, xon/xoff, or none */
  pszNext = strscan(pszCur, szComma);
  if (*pszNext)
      *pszNext++ = 0;
  StripBlanks(pszCur);
  if (*pszCur == 'p')
     SendDlgItemMessage (hDlg,PORT_FLOWCTL,CB_SETCURSEL,FLOW_HARD,0L);
  else if (*pszCur == 'x')
     SendDlgItemMessage (hDlg,PORT_FLOWCTL,CB_SETCURSEL,FLOW_XON,0L);
  else
     SendDlgItemMessage (hDlg,PORT_FLOWCTL,CB_SETCURSEL,FLOW_NONE,0L);
  return;
}


/* This routine reads off the settings from the dialog and writes them out to
win.ini
*/

void NEAR PASCAL CommPortsToWin(HWND hDlg)
{
   WORD wIndex;
   char szBuild[PATHMAX]; 

   /* Get the baud rate */

   SendDlgItemMessage (hDlg,PORT_BAUDRATE,WM_GETTEXT,18, (LONG)(LPSTR)szBuild);

   /* Get the parity setting */

   wIndex = (WORD) SendDlgItemMessage (hDlg,PORT_PARITY,CB_GETCURSEL,0,0L);
   lstrcat (szBuild,pszParitySuf[wIndex]);

   /* Get the word length */

   wIndex = (WORD) SendDlgItemMessage (hDlg,PORT_DATABITS,CB_GETCURSEL,0,0L);
   lstrcat (szBuild,pszLenSuf[wIndex]);

   /* Get the stop bits */

   wIndex = (WORD) SendDlgItemMessage (hDlg,PORT_STOPBITS,CB_GETCURSEL,0,0L);
   lstrcat (szBuild,pszStopSuf[wIndex]);

   /* Get the flow control */

   wIndex = (WORD) SendDlgItemMessage (hDlg,PORT_FLOWCTL,CB_GETCURSEL,0,0L);
   lstrcat (szBuild,pszFlowSuf[wIndex]);

   szComPort[3] = (char)('0' + iSetupPort);

   /* Write settings string to [ports] section in win.ini */

   WriteProfileString(szPorts, szComPort, szBuild);

   SendWinIniChange (WININIPORTS);
}


// iPort is a 1 based COM port number (1 == COM1:)

int FAR PASCAL SetupCommPort(HWND hDlg, int iPort)
{
	iSetupPort = iPort;

	return(DoDialogBoxParam(DLG_PORTS2, hDlg, CommDlg, IDH_DLG_PORTS2, 0L));
}


void NEAR PASCAL ChangePortSelection(HWND hDlg, int iNewPort, BOOL bOldOnly)
{
	HWND hwnd;
	hwnd = GetDlgItem(hDlg, iSetupPort + PORT_COM1RECT - 1);
	iSetupPort = iNewPort;
	InvalidateRect(hwnd, NULL, TRUE);
	if (!bOldOnly)
	    InvalidateRect(GetDlgItem(hDlg, iNewPort + PORT_COM1RECT - 1), NULL, TRUE);
}


void NEAR PASCAL DrawPortButton(HWND hDlg, LPDRAWITEMSTRUCT lpdis)
{
	int x, y;
	RECT rc;
	HBRUSH hbr;

	x = (lpdis->rcItem.left + (lpdis->rcItem.right -  (int)GSM(SM_CXICON))) / 2;
	y = (lpdis->rcItem.top  + (lpdis->rcItem.bottom - (int)GSM(SM_CYICON))) / 2;
	rc.left = x;
	rc.right = x + (int)GSM(SM_CXICON);
	rc.top  = y;
	rc.bottom  = y + (int)GSM(SM_CYICON);

	DrawIcon(lpdis->hDC, x, y, LoadIcon(hInst, MAKEINTRESOURCE(PORTSICON)));

	if (lpdis->itemAction == ODA_FOCUS)
		ChangePortSelection(hDlg, lpdis->CtlID - PORT_COM1RECT + 1, TRUE);

	if (lpdis->CtlID == (WORD)(PORT_COM1RECT + iSetupPort - 1))
		hbr = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT));
	else
		hbr = CreateSolidBrush(GetSysColor(COLOR_WINDOW));

	if (hbr) {
		InflateRect(&rc, 2, 2);
		FrameRect(lpdis->hDC, &rc, hbr);
	 	DeleteObject(hbr);
	}

}

BOOL CALLBACK ShortCommDlg(HWND hDlg, unsigned message, WORD wParam,
      LONG lParam)
{

  switch (message)
    {

      case WM_INITDIALOG:
        return TRUE;

      case WM_DRAWITEM:
	DrawPortButton(hDlg, (LPDRAWITEMSTRUCT)lParam);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	    	goto DoHelp;

            case IDOK:
            case IDCANCEL:
	      EndDialog(hDlg, wParam);
              break;

	    case PORT_COM1RECT:
	    case PORT_COM2RECT:
	    case PORT_COM3RECT:
	    case PORT_COM4RECT:
	      ChangePortSelection(hDlg, wParam - PORT_COM1RECT + 1, FALSE);
	      SendMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, PORT_SETTING), 1L);

	      if (HIWORD(lParam) != BN_DOUBLECLICKED)
	      	  break;

	      // fall through...

            case PORT_SETTING:
	      if (SetupCommPort(hDlg, iSetupPort) == IDOK)
                SetDlgItemText(hDlg, IDOK, pszClose);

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
  return TRUE;
}


VOID NEAR PASCAL SetCBFromRes(HWND hCB, WORD wRes, WORD wDef)
{
  char szTemp[258], cSep;
  LPSTR pThis, pThat;

  if (!LoadString(hInst, wRes, szTemp, sizeof(szTemp)))
      return;

  for (pThis=szTemp, cSep=*pThis++; pThis; pThis=pThat)
    {
      if (pThat=StrChr(pThis, cSep))
	  *pThat++ = '\0';
      SendMessage(hCB, CB_ADDSTRING, 0, (LONG)pThis);
    }
  SendMessage(hCB, CB_SETCURSEL, wDef, 0L);
}


/* CommDlg
   This is the communications ports setup dialog.  It just reads all the
   items, munges them all together into a string, and then writes it out
   to win.ini.  This routine does not interact with the comm driver.  It
   is the responsibility of each app that uses the comm ports to go first
   to win.ini, read the appropriate line, and then set up the comm port
   accordingly
*/

BOOL CALLBACK CommDlg(HWND hDlg, unsigned message, WORD wParam, LONG lParam)
{
  char  szTitle[81];
  char  szTitleFormat[81];
  short nIndex;
  HWND hParent;

  switch (message)
    {
      case WM_INITDIALOG:
        /* init to defaults */

        for (nIndex = 0; nBaudRates[nIndex]; nIndex++)
          {
            itoa(nBaudRates[nIndex], szTitle);
            SendDlgItemMessage(hDlg, PORT_BAUDRATE, CB_ADDSTRING, 0, (LONG)(LPSTR) szTitle);
          }
        SendDlgItemMessage(hDlg, PORT_BAUDRATE, CB_SETCURSEL, DEF_BAUD, 0L);

        for (nIndex = 0; nDataBits[nIndex]; nIndex++)
          {
            itoa(nDataBits[nIndex], szTitle);
            SendDlgItemMessage (hDlg,PORT_DATABITS,CB_ADDSTRING,0, 
                                (LONG)(LPSTR) szTitle);
          }
        SendDlgItemMessage (hDlg,PORT_DATABITS,CB_SETCURSEL,DEF_WORD,0L);

	SetCBFromRes(GetDlgItem(hDlg, PORT_PARITY), MYPORT+1, DEF_PARITY);
	SetCBFromRes(GetDlgItem(hDlg, PORT_STOPBITS), MYPORT+2, DEF_STOP);
	SetCBFromRes(GetDlgItem(hDlg, PORT_FLOWCTL), MYPORT+3, DEF_SHAKE);

        LoadString(hInst, MYPORT + 5, szTitleFormat, sizeof(szTitleFormat));
        wsprintf(szTitle, szTitleFormat, iSetupPort);
        SetWindowText(hDlg, szTitle);

	/* The high word is the IRQ; 0 means this is not supported,
	 * so we don't even allow the advanced settings dialog
	 */
	if (!HIWORD(EscapeCommFunction(iSetupPort - 1, GETBASEIRQ)))
	    EnableWindow(GetDlgItem(hDlg, PORT_ADVANCED), FALSE);
        SetFromWin(hDlg, iSetupPort - 1);

          /* center and make visible */
        ShowWindow(hDlg,SHOW_OPENWINDOW);  

        return(TRUE);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	    	goto DoHelp;

            case PORT_ADVANCED:
	       if (DoDialogBoxParam(DLG_PORTS3, hDlg, AdvancedPortDlg,
		     IDH_DLG_PORTS3, 0L) == 1) {
                  SetDlgItemText (hDlg,PUSH_CANCEL,pszClose);
                  hParent = GetParent (hDlg);
                  SetDlgItemText (hParent,IDOK,pszClose);
               }
               break;

            case PUSH_OK:
              if (ChkCommSettings(hDlg))
                {
                  HourGlass(TRUE);

                  CommPortsToWin(hDlg);

                  HourGlass(FALSE);
                }
              else
                {
                  SetFocus(GetDlgItem(hDlg, PORT_BAUDRATE));
                  SendDlgItemMessage(hDlg, PORT_BAUDRATE, EM_SETSEL, 0, 0xFFFF0000);
                  break;
                }

            /* fall through */

            case PUSH_CANCEL:
              EndDialog(hDlg, wParam);
              break;

            default:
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
  return TRUE;
}

#define IRQMIN 2
#define IRQMAX 15
#define IRQDEF 2
#define BASEIODEF 1 /* A000 */

char * pszBaseIO[] = {"03F8","02F8","03E8","02E8","02E0","\0"};

BOOL CALLBACK AdvancedPortDlg(HWND hDlg, unsigned nMsg, WORD wParam,
      LONG lParam)
{
   char szFormat[200];
   char szTitle[120];
   char szDef[20];
   char szBaseIO[8];
   int nVal;
   int nIndex;
   static int nStartIndex;
   static char szStartString[5];
   DWORD dwBaseIrq;
   BOOL bNone;
   HWND hParent;

   switch (nMsg) {

      case WM_INITDIALOG:
         HourGlass (TRUE);

         /* Set up window title */

         LoadString(hInst, MYPORT + 9, szFormat, sizeof(szFormat));
         wsprintf(szTitle, szFormat, iSetupPort);
         SetWindowText(hDlg, szTitle);

         /* Limit length of edit boxes */

         SendDlgItemMessage(hDlg,PORT_BASEIO,CB_LIMITTEXT,4,0L);

	 /* Fill combo box; add "(None)" and numbers
	  */
         LoadString(hInst, MYPORT, szDef, sizeof(szDef));
         SendDlgItemMessage(hDlg, PORT_BASEIO, CB_ADDSTRING, 0,
	       (LONG)(LPSTR)szDef);
         for (nIndex = 0; *pszBaseIO[nIndex]; nIndex++)
            SendDlgItemMessage(hDlg, PORT_BASEIO, CB_ADDSTRING, 0,
		  (LONG)(LPSTR)pszBaseIO[nIndex]);

         /* Put initial values in edit boxes; note that szDef still
	  * contains "(None)"
	  */
	 dwBaseIrq = EscapeCommFunction(iSetupPort - 1, GETBASEIRQ);
	 if ((int)LOWORD(dwBaseIrq) >= 0)
	     wsprintf(szTitle, "%04X", LOWORD(dwBaseIrq));
	 else
	     lstrcpy(szTitle, szDef);
	 SetDlgItemText(hDlg, PORT_BASEIO, szTitle);

         SendDlgItemMessage(hDlg, PORT_IRQ, CB_ADDSTRING, 0,
	       (LONG)(LPSTR)szDef);
         for (nIndex=IRQMAX; nIndex>=IRQMIN; --nIndex) {
	    wsprintf(szTitle, "%d", nIndex);
            SendDlgItemMessage(hDlg, PORT_IRQ, CB_ADDSTRING, 0,
		  (LONG)(LPSTR)szTitle);
	 }
	 SendDlgItemMessage(hDlg, PORT_IRQ, CB_SETCURSEL,
	       (HIWORD(dwBaseIrq)>=IRQMIN && HIWORD(dwBaseIrq)<=IRQMAX) ?
	       IRQMAX+1-HIWORD(dwBaseIrq) : 0, 0L);

         /* Store away the initial settings so we can warn the user if
            they need to reboot */

         nStartIndex = (int) SendDlgItemMessage (hDlg,PORT_IRQ,CB_GETCURSEL,
                                                 0,0L);
         GetDlgItemText (hDlg,PORT_BASEIO,szStartString,4);

	 /* Show the window and reset the cursor
	  */
         ShowWindow (hDlg,SW_SHOW);
         UpdateWindow (hDlg);
         HourGlass (FALSE);
         break;

      case WM_COMMAND:
         
         switch (wParam) {

	    case IDD_HELP:
	    	goto DoHelp;

            case IDOK:

            /* Check IRQ line is valid
	     */
            nVal = (int)SendDlgItemMessage(hDlg, PORT_IRQ, CB_GETCURSEL, 0, 0L);

            /* Check Base I/O Address is valid
	     */
            GetDlgItemText(hDlg, PORT_BASEIO, szBaseIO, 8);
	    LoadString(hInst, MYPORT, szDef, sizeof(szDef));
	    bNone = !lstrcmpi(szDef, szBaseIO);
            if (!bNone && !CheckBaseIOSetting (szBaseIO)) {
               LoadString(hInst, MYPORT + 11, szFormat, sizeof(szFormat));
	       GetWindowText(hDlg, szTitle, sizeof(szTitle));
               MessageBox(hDlg, szFormat, szTitle, MB_OK | MB_ICONINFORMATION);
               break;
            }

            /* Output IRQ line and Base I/O to SYSTEM.INI */
     
            HourGlass (TRUE);
	    wsprintf(szTitle, szIrq, iSetupPort);
            itoa(IRQMAX+1-nVal, szFormat);
            WritePrivateProfileString (sz386Enh, szTitle,
		  nVal > 0 ? (LPSTR)szFormat : (LPSTR)NULL, szSYSTEMINI);

	    wsprintf(szTitle, szBase, iSetupPort);
            WritePrivateProfileString(sz386Enh, szTitle,
		  bNone ? (LPSTR)NULL : (LPSTR)szBaseIO, szSYSTEMINI);

            /* Check to see if we've changed anything.  If so, check and
               save the stuff in the parent dialog, and issue a restart
               warning. */

            GetDlgItemText (hDlg,PORT_BASEIO,szTitle,4);
            if (SendDlgItemMessage (hDlg,PORT_IRQ,CB_GETCURSEL,0,0L) !=
                nStartIndex || lstrcmp (szTitle,szStartString)) {
             
               hParent = GetParent (hDlg);
               if (!ChkCommSettings (hParent)) {
                  SetFocus (hDlg);
                  break;
               }

               /* Output normal comm settings to SYSTEM.INI */

               CommPortsToWin (hParent);

               /* Issue a restart warning */

               DialogBoxParam (hInst,MAKEINTRESOURCE (DLG_RESTART),hDlg,
		     RestartDlg, MAKELONG(IDS_COMCHANGE, 0));
               EndDialog (hDlg,1);
               break;
            }

            /* Fall through */

            case IDCANCEL:
               EndDialog (hDlg,0);
               break;

            default:
               return FALSE;
         }
         break;

      default:
       	  if (nMsg == wHelpMessage) {
DoHelp:
	     CPHelp(hDlg);

	     return TRUE;
	  } else
	     return FALSE;
   }
   
   return TRUE;
}
