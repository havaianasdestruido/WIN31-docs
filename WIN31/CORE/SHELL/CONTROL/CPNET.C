#include "control.h"
#include <winnet.h>

#define OLDNETSPEC 1

BOOL CALLBACK PreviousDlgProc(HWND,unsigned,WORD,LONG); 
VOID FAR PASCAL MySetDefID(HWND hDlg, WORD wID);


char szTempField[128];
char szPrevious[] = "Previous";
char szNetwork[] = "Network";
BOOL bConnected;

/* returns:
 * 	1 if the port is connected
 *	2 if the port is closed or in error
 *	0 if it is something completely different
 */
WORD NEAR PASCAL IsNetPort(LPSTR szPort)
{
  char szConn[WNBD_MAX_LENGTH];
  WORD wLen = sizeof(szConn);

  switch (WNetGetConnection(szPort, szConn, (LPWORD)&wLen))
    {
      case WN_SUCCESS:
	return 1;

      case WN_CONNECTION_CLOSED:
      case WN_NOT_CONNECTED:
      case WN_DEVICE_ERROR:
	return 2;

      default:
	return 0;
    }
}


/*
 *  GetNetError
 *
 *  Copies text of network error into buffer
 */

int NEAR PASCAL GetNetError(WORD status, LPSTR lpsz, WORD cch)
{
    WORD error;

    /* use the driver's error code if it supplied one, else,
     * use the generic error text
     */
    if (status != WN_NET_ERROR || WNetGetError(&error) != WN_SUCCESS ||
	WNetGetErrorText(error,lpsz,&cch) != WN_SUCCESS)
	    cch=LoadString(hInst,IDS_NETERROR+status,lpsz,cch);

    return cch;
}

/*
 *  NetError
 *
 *  Reports a network error
 */

void FAR PASCAL NetError(HWND hwnd, WORD status)
{
    char sz[160];

    GetNetError(status, sz, 159);
    MessageBox(hwnd, sz, NULL, MB_OK|MB_ICONHAND);
}

BOOL NEAR PASCAL ListCurConns(HWND hDlg, HWND hLB)
{
  HWND hCB;
  WORD wLen, wErrLen;
  short nTotalEntries, i, j;
  char szLine[140], szPath[132];
  LPSTR szPort, pColon;
  BOOL bAnyEntries = FALSE;

  LoadString(hInst, ERRORS+5, szLine, sizeof(szLine));
  wErrLen = lstrlen(szLine);

  /* Set tab stops at 1.5 * the error string length */
  i = wErrLen * 6;
  SendMessage(hLB, LB_SETTABSTOPS, 1, (LONG)(LPINT)&i);

  EnableWindow(GetDlgItem(hDlg, NETPRN_DISCON), FALSE);

  hCB = GetDlgItem(hDlg, NETPRN_PORT);
  nTotalEntries = (short) SendMessage(hCB, CB_GETCOUNT, 0, 0L);
  for (i = 0; i < nTotalEntries; i++)
    {
      szPort = szLine + wErrLen;
      SendMessage(hCB, CB_GETLBTEXT, i, (LONG)(LPSTR)szPort);

      wLen = sizeof(szLine) - wErrLen;
      switch (WNetGetConnection(szPort, szPath, (LPWORD)&wLen))
	{
	  case WN_DEVICE_ERROR:
ListConnection:
	    /* Include the whole error string */
	    szPort = szLine;

	    /* Fall through */
	  case WN_CONNECTION_CLOSED:
	  case WN_SUCCESS:
	    lstrcat(szPort, "   ");
	    lstrcat(szPort, szPath);
	    j = (short) SendMessage(hLB, LB_ADDSTRING, 0, (LONG)(LPSTR)szPort);
	    switch (j)
	      {
		case LB_ERR:
		case LB_ERRSPACE:
		  break;

		default:
		  SendMessage(hCB, CB_DELETESTRING, i, 0L);
		  --i;
		  --nTotalEntries;
		  bAnyEntries = TRUE;
		  break;
	      }
	    break;

	  default:
	    if (pColon=StrChr(szPort, ':'))
	      {
		*pColon = '\0';

		if (GetProfileString(szNetwork, szPort, szNull,
		      szPath, sizeof(szPath)))
		  {
		    *pColon = ':';
		    goto ListConnection;
		  }
		*pColon = ':';
	      }
	    break;
	}
    }

  if (bAnyEntries)
      EnableWindow(GetDlgItem(hDlg, NETPRN_DISCON), TRUE);

  SendMessage(hLB, LB_SETCURSEL, 0, 0L);

  return(TRUE);
}


BOOL NEAR PASCAL ResetNetPrnDlg(HWND hDlg)
{
  HWND hCB, hLB;
  BOOL bRet = FALSE;

  hCB = GetDlgItem(hDlg, NETPRN_PORT);
  hLB = GetDlgItem(hDlg, NETPRN_LPT1);
  SendMessage(hCB, CB_RESETCONTENT, FALSE, 0L);
  SendMessage(hLB, WM_SETREDRAW, FALSE, 0L);
  SendMessage(hLB, LB_RESETCONTENT, FALSE, 0L);

  if (!FillLBWithPorts(hCB, LPTPORTS|CBPORT) || !ListCurConns(hDlg, hLB))
    {
      ErrMemDlg(hDlg);
      goto Error1;
    }

  PostMessage(hDlg, WM_COMMAND, NETPRN_PATH,
	MAKELONG(GetDlgItem(hDlg, NETPRN_PATH), EN_UPDATE));

  /* Determine whether or not to enable Previous button */
  EnableWindow(GetDlgItem(hDlg, NETPRN_PREV), 
	GetPrivateProfileString(szPrevious, NULL, szNull, szTempField, 127,
	pszCtlIni));

  bRet = TRUE;
Error1:
  SendMessage(hLB, WM_SETREDRAW, TRUE, 0L);
  InvalidateRect(hLB, NULL, TRUE);
  SendMessage(hCB, CB_SETCURSEL, 0, 0L);
  return(bRet);
}


VOID NEAR PASCAL NetGetPortName(HWND hLB, int i, LPSTR szPort)
{
  LPSTR psz;

  SendMessage(hLB, LB_GETTEXT, i, (LONG)(LPSTR)szPort);
  if (psz = StrChr(szPort, ':'))
      *psz = '\0';
  if (psz = StrChr(szPort, '\t'))
      lstrcpy(szPort, psz+1);
}


BOOL CALLBACK NetPrnDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  HWND hLB;
  char szPath[128], szPassword[32];
  char szPort[150];
  int i, nRetVal, nIsNet;
  BOOL bColonStripped;

  switch (message)
    {
      case WM_INITDIALOG:
        hwndNetPrnDlg = hDlg;
        
        bConnected = FALSE;

        nRetVal = WNetGetCaps(WNNC_CONNECTION);
        if ((nRetVal & WNNC_CON_All) != WNNC_CON_All)
          {
            MyMessageBox(hDlg, NETWORK+14, INITS+1, MB_OK|MB_ICONINFORMATION);
            goto Error1_1;
          }

	if (!ResetNetPrnDlg(hDlg))
	  {
Error1_1:
	    EndDialog(hDlg, WN_CANCEL);
	    break;
	  }

        if ((i=(int)SendDlgItemMessage(hDlg, NETPRN_PORT, CB_FINDSTRING, -1,
	      lParam)) >= 0)
	    SendDlgItemMessage(hDlg, NETPRN_PORT, CB_SETCURSEL, i, 0L);

        EnableWindow(GetDlgItem(hDlg, NETPRN_BROWSE),
	      nRetVal&WNNC_CON_BrowseDialog);

        SendDlgItemMessage(hDlg, NETPRN_PATH, EM_LIMITTEXT, 127, 0L);
        SendDlgItemMessage(hDlg, NETPRN_PASSWD, EM_LIMITTEXT, 31, 0L);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	    	goto DoHelp;

            /* The following case added to allow the user to select from
               a history of connections.  Added by C. Stevens, Oct. 90 */

            case NETPRN_PREV: {
	       i = DoDialogBoxParam(DLG_PREVIOUSCON, hDlg, PreviousDlgProc,
		     IDH_DLG_PREVIOUSCON, 0L);

	       if (i > 0) 
	            SetDlgItemText (hDlg,NETPRN_PATH,szTempField);

               /* Determine whether or not to enable Previous button */

	       if (GetPrivateProfileString (szPrevious,NULL,szNull, szTempField,127,pszCtlIni) != 0)
                  EnableWindow (GetDlgItem (hDlg,NETPRN_PREV),TRUE);
               else
                  EnableWindow (GetDlgItem (hDlg,NETPRN_PREV),FALSE);
	       break;
            }

            case NETPRN_DISCON:

              hLB = GetDlgItem(hDlg, NETPRN_LPT1);
              i = (short) SendMessage(hLB, LB_GETCURSEL, 0, 0L);
	      NetGetPortName(hLB, i, szPort);

	      nIsNet = IsNetPort(szPort);
              nRetVal = WNetCancelConnection(szPort, FALSE);

	      /* Delete port from Network section of WIN.INI (if it
		 exists).  Added by C. Stevens, Oct. 90 */
	      WriteProfileString(szNetwork, szPort, NULL);

TriedToClose:
              switch (nRetVal)
                {
                  case WN_SUCCESS:
                  case WN_NOT_CONNECTED:
DoReset:
	      	    bConnected = TRUE;

		    if (!ResetNetPrnDlg(hDlg))
		      {
			EndDialog(hDlg, WN_SUCCESS);
			break;
		      }

		    SendMessage(hDlg, WM_NEXTDLGCTL,
			  GetDlgItem(hDlg, NETPRN_PATH), 1L);
		    if (i >= (int)SendMessage(hLB, LB_GETCOUNT, 0, 0L))
			--i;
		    SendMessage(hLB, LB_SETCURSEL, i, 0L);
                    break;

                  case WN_OPEN_FILES:
                    LoadString(hInst, NETWORK+15, szGenErr, 132);
                    if (IDYES == MessageBox(hDlg, szGenErr, szCtlPanel, MB_YESNO | MB_ICONEXCLAMATION))
                      {
                        nRetVal = WNetCancelConnection(szPort, TRUE);
                        goto TriedToClose;
                      }
                    break;

                  case WN_CANCEL:
                    break;

                  case WN_NET_ERROR:
                  case WN_BAD_POINTER:
                  case WN_BAD_VALUE:
                  default:
		    if (nIsNet == 2)
			goto DoReset;
		    NetError(hDlg, nRetVal);
                    break;
                }
              break;

            case NETPRN_PATH:
              if (HIWORD(lParam) == EN_UPDATE)
                {
                  if (SendDlgItemMessage(hDlg, NETPRN_PATH, WM_GETTEXTLENGTH, 0,
			0L) && SendDlgItemMessage(hDlg, NETPRN_PORT,
			CB_GETCOUNT, 0, 0L)>0)
                    {
                      EnableWindow(GetDlgItem(hDlg, NETPRN_CONNECT), TRUE);
		      MySetDefID(hDlg, NETPRN_CONNECT);
                    }
                  else
                    {
		      MySetDefID(hDlg, PUSH_OK);
                      EnableWindow(GetDlgItem(hDlg, NETPRN_CONNECT), FALSE);
                    }
                }
	      else if (HIWORD(lParam) == EN_SETFOCUS)
		  goto AdjustDefault;

            case NETPRN_PORT:
              if (HIWORD(lParam) == CBN_SETFOCUS)
		  goto AdjustDefault;
	      break;

            case NETPRN_PASSWD:
              if (HIWORD(lParam) == EN_SETFOCUS)
                {
AdjustDefault:
                  if (IsWindowEnabled(GetDlgItem(hDlg,NETPRN_CONNECT)))
                      SendMessage(hDlg, DM_SETDEFID, NETPRN_CONNECT, 0L);
		  else
                      SendMessage(hDlg, DM_SETDEFID, PUSH_OK, 0L);
                }
              break;

            case NETPRN_LPT1:
		if (HIWORD(lParam) == LBN_SETFOCUS)
		    SendMessage(hDlg, DM_SETDEFID, PUSH_OK, 0L);
		break;

            case NETPRN_CONNECT:
	    {
	      int nCurSel;

              hLB = GetDlgItem(hDlg, NETPRN_PORT);
              nCurSel = (int)SendMessage(hLB, CB_GETCURSEL, 0, 0L);
              i = (short) SendMessage(hLB, CB_GETLBTEXT, nCurSel,
		    (LONG)(LPSTR)szPort);
              if (bColonStripped = (szPort[lstrlen(szPort) - 1] == ':'))
                  szPort[lstrlen(szPort) - 1] = '\0';
              SendDlgItemMessage(hDlg, NETPRN_PATH, WM_GETTEXT, 128,
		    (LONG)(LPSTR)szPath);
              SendDlgItemMessage(hDlg, NETPRN_PASSWD, WM_GETTEXT, 32,
		    (LONG)(LPSTR)szPassword);
              i = WNetAddConnection(szPath, szPassword, szPort);
              switch (i)
                {
                  case WN_SUCCESS:
	      	    bConnected = TRUE;

                    SendMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, PUSH_OK),
			  1L);

                    // don't write permanent connection if net supports this
		    if (!(WNetGetCaps(WNNC_CONNECTION) & WNNC_CON_RestoreConnection) &&
		        (GetKeyState(VK_SHIFT) >= 0))
                       WriteProfileString(szNetwork,szPort,szPath);

                    // add to previous list
                    WritePrivateProfileString(szPrevious,szPath, szNull,
			  pszCtlIni);

		    if (!ResetNetPrnDlg(hDlg))
		      {
			EndDialog(hDlg, WN_SUCCESS);
			break;
		      }
                    break;

                  case WN_CANCEL:
                    break;

                  case WN_BAD_NETNAME:
                  case WN_NET_ERROR:
                  case WN_BAD_POINTER:
                  case WN_NOT_CONNECTED:
                  case WN_ACCESS_DENIED:
                  case WN_BAD_PASSWORD:
                  case WN_ALREADY_CONNECTED:
                  default:
                    NetError(hDlg, i);
                    break;
                }
              break;
	    }

            case NETPRN_BROWSE:
              switch (i=WNetBrowseDialog(hDlg, WNBD_CONN_PRINTQ, szPath))
                {
                  case WN_SUCCESS:
                    SetDlgItemText(hDlg, NETPRN_PATH, szPath);
                    break;

                  case WN_CANCEL:
                    break;

                  case WN_NET_ERROR:
                  default:
                    NetError(hDlg, i);
                    break;
                }
              break;

            case PUSH_OK:
            case PUSH_CANCEL:
              EndDialog(hDlg, bConnected ? WN_SUCCESS : WN_CANCEL);
              hwndNetPrnDlg = 0;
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

BOOL CALLBACK PreviousDlgProc(HWND hDlg, unsigned nMsg,WORD wParam, LONG lParam)
{
  HWND hwndLB;
  int iSel;

  hwndLB = GetDlgItem(hDlg,NETPRN_PREV);

  switch (nMsg) {
     case WM_INITDIALOG: {
        WORD nSize;
        PSTR pstrT;
        PSTR szBuffer;
        nSize = 512;

        if (!(szBuffer = (PSTR) LocalAlloc (LPTR, nSize))) {
           PreviousDlgExit:
           EndDialog(hDlg, FALSE);
           break;
        }

        while (GetPrivateProfileString (szPrevious,NULL,szNull,szBuffer,nSize,
                                        pszCtlIni) == (int) nSize-2) {
           nSize += 512;
           LocalFree ((HANDLE) szBuffer);
           if (!(szBuffer = (PSTR) LocalAlloc (LPTR, nSize)))
              goto PreviousDlgExit;
        }

        /* Put the connections into the list box. */

         pstrT = szBuffer;
         while (*pstrT) {
            SendMessage (hwndLB,LB_ADDSTRING,0,(DWORD)(LPSTR) pstrT);
            while (*pstrT)
               pstrT++;
            pstrT++;
         }
         LocalFree ((HANDLE) szBuffer);
         SendMessage(hwndLB, LB_SETCURSEL, 0, 0L);
         break;
      }

      case WM_COMMAND:
         switch (wParam) {
     	      case NETPRN_DELPREV:
               iSel = (int) SendMessage (hwndLB,LB_GETCURSEL,0,0L);
               if (iSel == LB_ERR)
                  break;
               SendMessage (hwndLB,LB_GETTEXT,iSel,(LONG)(LPSTR)szTempField);
               SendMessage (hwndLB,LB_DELETESTRING,iSel,0L);
               SendMessage (hwndLB,LB_SETCURSEL,0,0L);
               WritePrivateProfileString (szPrevious,szTempField,NULL,
                                          pszCtlIni);
               break;

            case NETPRN_PREV:
               if (HIWORD(lParam) != LBN_DBLCLK)
                  return FALSE;

            /*** FALL THRU ***/
 
            case IDOK:
               *szTempField = NULL;
               iSel = (int) SendMessage (hwndLB,LB_GETCURSEL,0,0L);
               if (iSel != LB_ERR)
                  SendMessage (hwndLB,LB_GETTEXT,iSel,(LONG)(LPSTR)
                               szTempField);
               EndDialog(hDlg, TRUE);
               break;

            case IDCANCEL:
               EndDialog(hDlg, FALSE);
               break;

	    case IDD_HELP:
	    	goto DoHelp;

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
