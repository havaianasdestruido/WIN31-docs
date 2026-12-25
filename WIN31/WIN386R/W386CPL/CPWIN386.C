#include "cpwin386.h"
#include "cparrow.h"
#include "cpw386.h"
#include "spartrc.h"

#define SLICEMAX 10000
#define SLICEMIN 1
#define DELAYMAX 999
#define DELAYMIN 1
#define DEFAULT_DELAY 1
#define DEFAULT_MINSLICE 100
#define DEFAULT_FOREGRD  100
#define DEFAULT_BACKGRD   50
#define FOREBACKMAX 10000
#define FOREBACKMIN 1

#define APIVERSION        0

#define VCD_GETPORTARRAY  1
#define VCD_GETPORTBEHAV  2
#define VCD_SETPORTBEHAV  3

#define VPD_GETPORTARRAY  1
#define VPD_GETPORTBEHAV  2
#define VPD_SETPORTBEHAV  3

#define GET_SYSVMINFO     1
#define SET_SYSVMINFO     2

/* Global Data
 *
 * WARNING WARNING DANGER DANGER!!!!!!! DO NOT DEFINE DATA IN HERE!!!!!
 *					       ======
 *	This is compiled -AL. The C compiler has VERY strange ideas
 *	about where DATA goes in a large model program! Define all data
 *	in the DATA segment in SP.ASM!
 */
extern HANDLE near hInst;
extern WORD near wHelpMessage;
extern char near szSection[];
extern char near szSystemIni[];
extern char near szNull[];
extern BOOL near fSetup;

extern WORD near dosAX;
extern WORD near dosBX;
extern WORD near dosCX;
extern WORD near dosDX;
extern WORD near dosSI;

extern FARPROC near Win386ShellAddr;
extern FARPROC near VCDAPIAddr;
extern FARPROC near VPDAPIAddr;

extern RECT near rEditRect;
extern BOOL near bOKtoLeave;
extern int near nCurSel;

typedef struct {
    int nType, nDelay;
} DelayStruct;

extern DelayStruct near * near pDelay;

extern ARROWVSCROLL near avsTimeSlice;
extern ARROWVSCROLL near avsDelay;


extern WORD FAR PASCAL SwapFile(HWND,HANDLE,BOOL,BOOL,unsigned char,
				unsigned long,BOOL,LPSTR,unsigned long,
				unsigned char);


FARPROC NEAR PASCAL Get386Addr(WORD DevId)
{
/* Get the API entry point address */

_asm    xor     di, di
_asm    mov     es, di
_asm	mov	bx, DevId	/* Device ID */
_asm    mov     ax, 1684h
_asm    int     2Fh
_asm	mov	dx, es		/* Segment */
_asm	mov	ax, di		/* get out if no address returned */
  ;
}


void NEAR PASCAL Win386CallProc(FARPROC lpFunc)
{
_asm	mov	ax, dosAX		       /* SYS VM Flags		   */
_asm	mov	bx, dosBX		       /* SYS VM Background	   */
_asm	mov	cx, dosCX		       /* SYS VM Foreground	   */
_asm	mov	si, dosSI		       /* System Time Slice (msec) */
_asm	mov	dx, dosDX		       /* Entry Flag		   */
_asm	call		   lpFunc	       /* Call the function	   */
_asm    jc      CallFail
_asm	mov	dosAX, ax		       /* SYS VM Flags		   */
_asm	mov	dosBX, bx		       /* SYS VM Background	   */
_asm	mov	dosCX, cx		       /* SYS VM Foreground	   */
_asm	mov	dosSI, si		       /* System Time Slice (msec) */
_asm	mov	dosDX, 1		       /* Success		   */
_asm    jmp     CallExit
CallFail:
_asm    mov     dosDX, 0
CallExit:
  ;
}

void NEAR PASCAL GiveEditFocus(HWND hDlg, int nID)
{
  SetFocus(GetDlgItem(hDlg, nID));
  SendDlgItemMessage(hDlg, nID, EM_SETSEL, 0, MAKELONG(0, 32767));
}

void NEAR PASCAL EnableAndSetDelay(HWND hDlg, int nID, int nDev)
{
  BOOL bDelay;
  DelayStruct near *pDevDelay;

  pDevDelay = pDelay + nDev;
  pDevDelay->nType = nID - WIN386_NEVER;

/* Set the edit control if this is DELAY;
 * clear otherwise
 */
  if (bDelay = (nID == WIN386_DELAY))
    {
      if (pDevDelay->nDelay > DELAYMAX)
          pDevDelay->nDelay = DELAYMAX;
      SetDlgItemInt(hDlg, WIN386_DELAYSEC, pDevDelay->nDelay, 0);
    }
  else
    {
      SetDlgItemText(hDlg, WIN386_DELAYSEC, szNull);
    }

  CheckRadioButton(hDlg, WIN386_ALWAYS, WIN386_DELAY, nID);
  EnableWindow(GetDlgItem(hDlg, WIN386_DELAYSEC), bDelay);
}

void NEAR SetDelay(HWND hDlg, int nSel)
{
  EnableAndSetDelay(hDlg, WIN386_NEVER + (pDelay + nSel)->nType, nSel);
}

BOOL NEAR PASCAL GetDelayVal(HWND hDlg)
{
  BOOL bOK;
  int nVal;

  if (IsDlgButtonChecked(hDlg, WIN386_DELAY))
    {
      nVal = GetDlgItemInt(hDlg, WIN386_DELAYSEC, &bOK, FALSE);
      if (!bOK)
          return(FALSE);

      (pDelay + nCurSel)->nDelay = nVal;
    }

  return(TRUE);
}

int NEAR PASCAL GetNumCOrPPorts(FARPROC lpProc)
{
  int nLBIndex = 0;

  if (lpProc)
    {
      dosDX = VCD_GETPORTARRAY;
      Win386CallProc(lpProc);
      while (dosAX)
          nLBIndex++, dosAX >>= 1;
    }
  return(nLBIndex);
}

int NEAR PASCAL GetCOrPPorts(FARPROC lpProc, HWND hLB, char near *pForm,
      int nLBIndex)
{
  char szItem[6];
  int port, nPortBits;
  long lDelay;

  if (lpProc)
    {
      dosDX = VCD_GETPORTARRAY;
      Win386CallProc(lpProc);
      nPortBits = dosAX;
      for (port = 0; nPortBits; port++, nPortBits >>= 1)
        {
          if (nPortBits & 0x01)
            {
              wsprintf(szItem, pForm, port+1);
              if (SendMessage(hLB, LB_ADDSTRING, NULL, (LONG)(LPSTR)szItem)
                    == LB_ERR)
                  continue;

              dosDX = VCD_GETPORTBEHAV;
              dosCX = port;
              Win386CallProc(lpProc);
              if ((lDelay = MAKELONG(dosAX, dosBX)) > 0)
                {
                  (pDelay + nLBIndex)->nType = 1;
                  lDelay /= 1000;
                }
              else
                {
                  (pDelay + nLBIndex)->nType = lDelay < 0 ? -1 : 0;
                  lDelay = DEFAULT_DELAY;
                }
	      (pDelay + nLBIndex)->nDelay = (int)lDelay;

              ++nLBIndex;
            }
        }
    }

  return(nLBIndex);
}

BOOL NEAR FillLBWith386Ports(HANDLE hLB)
{
  int nLBIndex;

  nLBIndex = GetNumCOrPPorts(VCDAPIAddr) + GetNumCOrPPorts(VPDAPIAddr);
  if (!nLBIndex)
      nLBIndex = 1;
  pDelay = (DelayStruct near *)LocalAlloc(LMEM_FIXED,
	nLBIndex * sizeof(DelayStruct));

  nLBIndex = GetCOrPPorts(VCDAPIAddr, hLB, "Com%d", 0);
  nLBIndex = GetCOrPPorts(VPDAPIAddr, hLB, "LPT%d", nLBIndex);

  return(nLBIndex);
}

BOOL FAR PASCAL _loadds Win386Dlg(HWND hDlg, WORD message, WORD wParam,
				  LONG lParam)
{

  switch (message)
    {
      case WM_INITDIALOG:
        {
          HWND hLBPort;
          HWND hDelayEdit;
	  int nMinSlice, nForeGnd, nBackGnd;
          BOOL bExclusive;

	  TxHourGlass(TRUE);
          if (Win386ShellAddr = Get386Addr(0x17))
            {
              dosDX = APIVERSION;
              Win386CallProc(Win386ShellAddr);
            }
          if (VPDAPIAddr = Get386Addr(0x0F))
            {
              dosDX = APIVERSION;
              Win386CallProc(VPDAPIAddr);
            }
          if (VCDAPIAddr = Get386Addr(0x0E))
            {
              dosDX = APIVERSION;
              Win386CallProc(VCDAPIAddr);
            }

          hLBPort = GetDlgItem(hDlg, WIN386_PORTS);
          if (!FillLBWith386Ports(hLBPort))
              MyMessageBox(hDlg, STR386, MB_OK | MB_ICONEXCLAMATION);
          else
              SendMessage(hLBPort, LB_SETCURSEL, 0, 0L);
          nCurSel = 0;

          hDelayEdit = GetDlgItem(hDlg, WIN386_DELAYSEC);
          GetWindowRect(hDelayEdit, (LPRECT)&rEditRect);
          SendMessage(hDelayEdit, EM_LIMITTEXT, 3, 0L);

          SetDelay(hDlg, 0);

          dosDX = 0;
          if (Win386ShellAddr)
            {
              dosDX = GET_SYSVMINFO;
              Win386CallProc(Win386ShellAddr);
              if (dosDX)
                {
                  bExclusive = dosAX & 0x01;
                  nBackGnd   = dosBX;
                  nForeGnd   = dosCX;
                  nMinSlice  = dosSI;
                }
            }
          if (!dosDX)
            {
              bExclusive = 0;
              nBackGnd   = DEFAULT_BACKGRD;
              nForeGnd   = DEFAULT_FOREGRD;
              nMinSlice  = DEFAULT_MINSLICE;
            }
          SetDlgItemInt(hDlg, WIN386_MINSLICE, nMinSlice, FALSE);
          SetDlgItemInt(hDlg, WIN386_BACKGRD, nBackGnd, FALSE);
          SetDlgItemInt(hDlg, WIN386_FOREGRD, nForeGnd, FALSE);
          CheckDlgButton(hDlg, WIN386_EXCLUSIVE, bExclusive);

          OddArrowWindow(GetDlgItem(hDlg, WIN386_DLYSCROLL));
          OddArrowWindow(GetDlgItem(hDlg, WIN386_SLICESCROLL));
          OddArrowWindow(GetDlgItem(hDlg, WIN386_FGSCROLL));
          OddArrowWindow(GetDlgItem(hDlg, WIN386_BGSCROLL));
	  TxHourGlass(FALSE);
          break;
        }

      case WM_VSCROLL:
        {
	  int nVal, nOldVal;
          LPARROWVSCROLL lpAVS;
          BOOL bOK;

          LOWORD(lParam) -= WIN386_FGSCROLL - WIN386_FOREGRD;
          if (wParam == SB_ENDSCROLL)
            {
              SendDlgItemMessage(hDlg, LOWORD(lParam), EM_SETSEL,
                    0, MAKELONG(0, 32767));
              break;
            }
          if (LOWORD(lParam) == WIN386_DELAYSEC)
            {
              lpAVS = (LPARROWVSCROLL) &avsDelay;
              SendMessage(hDlg, WM_COMMAND, WIN386_DELAY, 0L);
            }
          else
            {
              lpAVS = (LPARROWVSCROLL) &avsTimeSlice;
            }

          nOldVal = nVal = GetDlgItemInt(hDlg, LOWORD(lParam), &bOK, FALSE);
          if (!bOK && ((nVal < lpAVS->bottom) || (nVal > lpAVS->top)))
            {
              nVal = (LOWORD(lParam) == WIN386_DELAYSEC) ? DEFAULT_DELAY
                                                         : DEFAULT_FOREGRD;
            }
          else
              nVal = ArrowVScrollProc(wParam, nVal, lpAVS);
        
          if ((nOldVal != nVal) || !bOK)
            {
              SetDlgItemInt(hDlg, LOWORD(lParam), nVal, FALSE);
            }
          SetFocus(GetDlgItem(hDlg, LOWORD(lParam)));
          break;
        }

      case WM_LBUTTONDOWN:
        ClientToScreen(hDlg, (LPPOINT)&lParam);
        if (PtInRect((LPRECT)&rEditRect, MAKEPOINT(lParam)))
          {
            SendMessage(hDlg, WM_COMMAND, WIN386_DELAY, 0L);
            SendMessage(hDlg, WM_NEXTDLGCTL,
                  GetDlgItem(hDlg, WIN386_DELAYSEC), 1L);
          }
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDH_CHILD_WIN386:
	      goto DoHelp;

	    case IDD_PAGING:
	      fSetup = FALSE;
	      if(SwapFile(hDlg,hInst,TRUE,TRUE,'\0',0L,FALSE,(LPSTR)NULL,0L,
			  '\0') == 2) {
		MyMessageBox(hDlg, SECINSTAN, MB_OK | MB_ICONEXCLAMATION);
	      }
	      break;

            case WIN386_PORTS:
              if (HIWORD(lParam) != LBN_SELCHANGE)  /* Did selection change? */
                  break;
              if (bOKtoLeave = GetDelayVal(hDlg))
                {
		  nCurSel = (int) SendDlgItemMessage(hDlg, WIN386_PORTS,
                        LB_GETCURSEL, 0, 0L);
                  SetDelay(hDlg, nCurSel);
                }
              else
                {
                  MyMessageBox(hDlg, STR386 + 1,
                        MB_OK | MB_ICONEXCLAMATION);
                  SendDlgItemMessage(hDlg, WIN386_PORTS,
                        LB_SETCURSEL, nCurSel, 0L);
                  GiveEditFocus(hDlg, WIN386_DELAYSEC);
                }
              break;

            case WIN386_ALWAYS:
            case WIN386_NEVER:
            case WIN386_DELAY:
              GetDelayVal(hDlg);
              EnableAndSetDelay(hDlg, wParam, nCurSel);
              break;

            case WIN386_EXCLUSIVE:
              CheckDlgButton(hDlg, WIN386_EXCLUSIVE,
                           !IsDlgButtonChecked(hDlg, WIN386_EXCLUSIVE));
              break;

IDOK_ERROR:
	      TxHourGlass(FALSE);
              break;

            case IDOK:
              {
		int nMinSlice, nForeGnd, nBackGnd;
                BOOL bExclusive;
                char szTemp[81];
                char szPort[81];
		int nPorts, nTemp;
                long lDelay;
                BOOL bOK;

		TxHourGlass(TRUE);
                SendMessage(hDlg, WM_COMMAND, WIN386_PORTS,
                      MAKELONG(0, LBN_SELCHANGE));
                if (!bOKtoLeave)
                    goto IDOK_ERROR;

                nMinSlice = GetDlgItemInt(hDlg, WIN386_MINSLICE, &bOK, FALSE);
                if (!bOK || (nMinSlice<SLICEMIN) || (nMinSlice>SLICEMAX))
                  {
                    MyMessageBox(hDlg, STR386 + 2,
                          MB_OK | MB_ICONEXCLAMATION);
                    GiveEditFocus(hDlg, WIN386_MINSLICE);
                    goto IDOK_ERROR;
                  }

                nForeGnd = GetDlgItemInt(hDlg, WIN386_FOREGRD, &bOK, FALSE);
                if (!bOK || (nForeGnd<FOREBACKMIN) || (nForeGnd>FOREBACKMAX))
                  {
                    MyMessageBox(hDlg, STR386 + 3,
                          MB_OK | MB_ICONEXCLAMATION);
                    GiveEditFocus(hDlg, WIN386_FOREGRD);
                    goto IDOK_ERROR;
                  }

                nBackGnd = GetDlgItemInt(hDlg, WIN386_BACKGRD, &bOK, FALSE);
                if (!bOK || (nBackGnd<FOREBACKMIN) || (nBackGnd>FOREBACKMAX))
                  {
                    MyMessageBox(hDlg, STR386 + 4,
                          MB_OK | MB_ICONEXCLAMATION);
                    GiveEditFocus(hDlg, WIN386_BACKGRD);
                    goto IDOK_ERROR;
                  }

                GetDlgItemText(hDlg, WIN386_MINSLICE, szTemp, 80);
		bOK = WritePrivateProfileString(szSection,
                        "MinTimeslice", szTemp, szSystemIni);

                nTemp = GetDlgItemText(hDlg, WIN386_FOREGRD, szTemp, 80);
                szTemp[nTemp++] = ',';
                GetDlgItemText(hDlg, WIN386_BACKGRD, szTemp + nTemp, 80-nTemp);
		bOK = bOK && WritePrivateProfileString(szSection, "WinTimeslice",
                      szTemp, szSystemIni);

                bExclusive = IsDlgButtonChecked(hDlg, WIN386_EXCLUSIVE);
		bOK = bOK && WritePrivateProfileString(szSection, "WinExclusive",
                      (LPSTR)(bExclusive ? "1" : "0"), szSystemIni);

		nPorts = (int)SendDlgItemMessage(hDlg, WIN386_PORTS,
                      LB_GETCOUNT, 0, 0L);
                for (nTemp = 0; nTemp < nPorts; nTemp++)
                  {
                    SendDlgItemMessage(hDlg, WIN386_PORTS, LB_GETTEXT,
                          nTemp, (LONG)(LPSTR)szPort);

                    if ((lDelay = (LONG)(pDelay + nTemp)->nType) > 0)
                        lDelay = (LONG)(pDelay + nTemp)->nDelay;
                    wsprintf(szTemp, "%d", lDelay);
                    if (lDelay > 0)
                        lDelay *= 1000;

                    dosAX = LOWORD(lDelay);
                    dosBX = HIWORD(lDelay);
                    dosCX = myatoi((LPSTR)(szPort+3)) - 1;
                    dosDX = VCD_SETPORTBEHAV;
                    Win386CallProc((szPort[0] == 'C') ? VCDAPIAddr:VPDAPIAddr);

                    lstrcat(szPort, "AutoAssign");
		    bOK = bOK && WritePrivateProfileString(szSection, szPort,
                          szTemp, szSystemIni);
                  }

                if (Win386ShellAddr)
                  {
                    dosDX = SET_SYSVMINFO;
                    dosAX = bExclusive & 0x01;
                    dosBX = nBackGnd;
                    dosCX = nForeGnd;
                    dosSI = nMinSlice;
                    Win386CallProc(Win386ShellAddr);
                    if (!dosDX) /* Failure */
                      {
                      }
                  }
                if (!bOK)
		    MyMessageBox(hDlg, ERRORS+1,
			  MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
		TxHourGlass(FALSE);
              }

            case IDCANCEL:
              if (pDelay)
                  LocalFree((HANDLE)pDelay);
              EndDialog(hDlg, NULL);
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
