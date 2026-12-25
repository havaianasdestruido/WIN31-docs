/*****************************************************************************
*                                                                            *
*  PRINTSET.C                                                                *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Program Description: Printer setup code                                   *
*                                                                            *
******************************************************************************
*                                                                            *
*  Revision History:  Created 4/15/89 by Robert Bunney                       *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Known Bugs: None                                                          *
*                                                                            *
*                                                                            *
*                                                                            *
*****************************************************************************/

#define publicsw
#define NOCOMM
#include <windows.h>

LPSTR       far PASCAL lstrcpy( LPSTR, LPSTR );
LPSTR       far PASCAL lstrcat( LPSTR, LPSTR );
int         far PASCAL lstrlen( LPSTR );

#define ASSERT(x)
#define AssertF(x)

#include <string.h>
#include "printset.h"
#include "ll.h"


/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define PRIVATE static
#define QpstPrinterFromPrs(qprs) &(qprs)->grszPrs[0]
#define QpstDriverFromPrs(qprs) &(qprs)->grszPrs[(qprs)->ichSzDriver]
#define QpstPortFromPrs(qprs) &(qprs)->grszPrs[(qprs)->ichSzPort]


/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

int far pascal DlgfnPrintSetup(HWND, unsigned, WORD, LONG);
PRIVATE int   pascal near InitPrs(void);
PRIVATE BOOL  pascal near PrinterSetup(HWND, int);
PRIVATE LPSTR pascal near GetDefaultPrinter(LPSTR, int);
PRIVATE int   pascal near ParsePorts(char *, char *);
PRIVATE void  pascal near DecodePrs(HLLN, LPSTR, HWND);
PRIVATE void  pascal near FreePrs(void);
PRIVATE HLLN  pascal near PrinterExists(LPSTR);
PRIVATE BOOL  pascal near FInsertPrinter(LPSTR, LPSTR, LPSTR);
PRIVATE void  pascal near FillListBox(LL, HWND);
PRIVATE HLLN  pascal near HllnIthNode(int);
PRIVATE void  pascal near ChangePr(HLLN);

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

typedef struct prs
  {
  /* ichSzPrinter is always 0 */
  int ichSzDriver;                      /* ich to the drive name            */
  int ichSzPort;                        /* ich to the port name             */
  char grszPrs[2];                      /* followed by strings  (printer,   */
                                        /*   driver, port)                  */
  } PRS;                                /* PR inter S etup                  */

typedef PRS FAR * QPRS;



/*****************************************************************************
*                                                                            *
*                               Variables                                    *
*                                                                            *
*****************************************************************************/

static char * szNull = "";
LPSTR  szPrinterHold;
BOOL   bOKPressed=FALSE;
LL ll = nilLL;


/*******************
**
** Name:      DlgPrintSetup
**
** Purpose:   Sets up for and calls printer setup dialog
**
** Arguments: hWnd   - handle to calling application window handle.
**
** Returns:   Nothing.
**
*******************/

int far pascal DlgPrintSetup(hwnd, szPrinter)
  HWND     hwnd;
  LPSTR    szPrinter;
  {
  FARPROC lpProc;
  HANDLE  hInstance;

  szPrinterHold=szPrinter;

  hInstance = GetWindowWord(hwnd,GWW_HINSTANCE);
  lpProc = MakeProcInstance ((FARPROC)DlgfnPrintSetup, hInstance);
  (void)DialogBox (hInstance, "PRINTER_SETUP", hwnd, lpProc);
  FreeProcInstance(lpProc);

  return bOKPressed;
  }


/*******************
**
** Name:       DlgfnPrintSetup
**
** Purpose:    Dialog proc for printer setup
**
** Arguments:  Standard dialog proc
**
*******************/

int far pascal DlgfnPrintSetup(hwndDlg, imsg, p1, p2 )
HWND hwndDlg;
unsigned imsg;
WORD p1;
LONG p2;
  {
  int i;
  static int cPrinters;

  switch( imsg )
    {
    case WM_COMMAND:
      switch( p1 )
        {
         case DLGPRINTSET_SETUP:
           i = (int)SendDlgItemMessage(hwndDlg, DLGPRINTSET_LISTBOX,
                                                LB_GETCURSEL, 0, 0L);
           if (i == LB_ERR)
             break;

           PrinterSetup(hwndDlg, i);
           break;
         case DLGPRINTSET_LISTBOX:
            if ((HIWORD(p2) == LBN_SELCHANGE))
              {
              i = (int)SendDlgItemMessage(hwndDlg, DLGPRINTSET_LISTBOX, LB_GETCURSEL, 0, 0L);
              if ((i == LB_ERR) || (i >= cPrinters))
                 {
                 EnableWindow( GetDlgItem( hwndDlg, DLGPRINTSET_OK ), FALSE);
                 EnableWindow( GetDlgItem( hwndDlg, DLGPRINTSET_SETUP ), FALSE);
                 }
              else
                 {
                 EnableWindow( GetDlgItem( hwndDlg, DLGPRINTSET_OK ), TRUE);
                 EnableWindow( GetDlgItem( hwndDlg, DLGPRINTSET_SETUP ), TRUE);
                 }
               break;
              }
            else if (HIWORD(p2) != LBN_DBLCLK)
               break;
            /* FALL THROUGH if Double Click */
        case DLGPRINTSET_OK:
           i = (int)SendDlgItemMessage(hwndDlg, DLGPRINTSET_LISTBOX,
                                                LB_GETCURSEL, 0, 0L);
           if ((i < cPrinters) && (i != LB_ERR))
             {
             ChangePr(HllnIthNode(i));
             bOKPressed=TRUE;
             }

            /* FALL THROUGH */
        case DLGPRINTSET_CANCEL:
           EndDialog( hwndDlg, TRUE );
           break;
         default:
           break;
         }
      break;
    case WM_SETFOCUS:
      break;
    case WM_INITDIALOG:
      cPrinters = InitPrs();
      if (cPrinters > 0)
        FillListBox(ll, GetDlgItem(hwndDlg, DLGPRINTSET_LISTBOX));
      else
        {
        EnableWindow( GetDlgItem( hwndDlg, DLGPRINTSET_OK ), FALSE);
        EnableWindow( GetDlgItem( hwndDlg, DLGPRINTSET_SETUP ), FALSE);
        }
      return(TRUE);     /* Set focus to first control */
      break;
    case WM_DESTROY:
      FreePrs();
      break;
    }
  return( FALSE );
}


/*******************
**
** Name:       FillListBox
**
** Purpose:    Dialog proc for printer setup
**
** Arguments:  Standard dialog proc
**
*******************/

PRIVATE void pascal near FillListBox(ll, hwndListbox)
LL ll;
HWND hwndListbox;
  {
  char sz[256];
  HLLN hlln = nilHLLN;
  QPRS qprs;
  char *pStr;
  int  index=0;

  AssertF(ll != nilLL);


  SendMessage( hwndListbox, WM_SETREDRAW, 0, 0L);
  SendMessage(hwndListbox, LB_RESETCONTENT, 0, 0L);

  while (hlln = WalkLL(ll, hlln))
    {
    qprs = (QPRS)QVLockHLLN(hlln);
    DecodePrs(hlln, sz, hwndListbox);
    UnlockHLLN(hlln);
    SendMessage(hwndListbox, LB_INSERTSTRING, -1, (LONG)((LPSTR)sz));
    }

  SendMessage( hwndListbox, WM_SETREDRAW, 1, 1L);

  if (GetProfileString("windows", "device", "", sz, 256)) {
    for (pStr = (LPSTR)sz; *pStr && *pStr != ','; pStr = AnsiNext(pStr))
        ;
    if (*pStr)
        *pStr = 0;
      
    index = SendMessage( hwndListbox, LB_FINDSTRING, -1, sz); 
    if (index == LB_ERR)
      index = 0;
  }

  SendMessage( hwndListbox, LB_SETCURSEL, index, 0L ); 
  }


/*******************
**
** Name:       PrinterSetup
**
** Purpose:    Calls the printer setup routine in the <DEVICE>.DRV DLL.
**
** Arguments:  hWnd - dialog box window handle
**             i    - index in LL of device to use
**
** Returns:    Nothing.
**
*******************/

PRIVATE BOOL pascal near PrinterSetup(hWnd, i)
HWND hWnd;
int i;
  {
  HANDLE hDriver;                       /* Handle to Printer DLL for device */
  char szDriverFile[16];                /* File name of printer DLL         */
  char szDriver[16];                    /* Driver                           */
  char szDevice[64];                    /* Printer name                     */
  char szPort[16];                      /* Port used                        */
  char szNoPRNMsg[50];                  /* Message about no prn or prn drv. */
  char szMsgCaption[20];                /* Printer Setup Caption            */

  FARPROC lpfnDM;                       /* Long pointer to DLL function     */
  HLLN hlln;                            /* Handle to LL node of printer     */
  QPRS qprs;                            /* Pointer to printer data          */
  HANDLE  hInstance;

  hInstance = GetWindowWord(hWnd,GWW_HINSTANCE);

  LoadString(hInstance,IDS_NOTFINDPRN, szNoPRNMsg, 50);
  LoadString(hInstance,IDS_PRNSETUP, szMsgCaption, 20);


  if ((hlln = HllnIthNode(i)) == nilHLLN)
    {
    AssertF(FALSE);
    MessageBox(hWnd, szNoPRNMsg, szMsgCaption, MB_OK);
    return FALSE;
    }

  qprs = (QPRS)QVLockHLLN(hlln);        /* Parse out device and port        */

  lstrcpy(szDevice,     QpstPrinterFromPrs(qprs));
  lstrcpy(szDriver,     QpstDriverFromPrs(qprs));
  lstrcpy(szPort,       QpstPortFromPrs  (qprs));
  lstrcpy(szDriverFile, QpstDriverFromPrs(qprs));
  lstrcat(szDriverFile, ".DRV");
  UnlockHLLN(hlln);

  if ((hDriver = LoadLibrary((LPSTR)szDriverFile)) <= 32)
                                        /* If hDriver is 2, then the user   */
                                        /*   has cancelled an alert --       /
                                        /*   no need to pus up another      */
 if (hDriver != 2)
   {
   MessageBox(hWnd, szNoPRNMsg, szMsgCaption, MB_OK);
   return FALSE;
   }
                                        /*   entry point                    */
  if ((lpfnDM = GetProcAddress(hDriver, (LPSTR)"DEVICEMODE")) == NULL)
    {
    MessageBox(hWnd, szNoPRNMsg, szMsgCaption, MB_OK);
    FreeLibrary(hDriver);
    return FALSE;
    }
                                        /* Call the driver's DeviceMode     */
                                        /*   procedure                      */
  if (!(*lpfnDM)(hWnd, hDriver, (LPSTR)szDevice, (LPSTR)szPort))
    {
    FreeLibrary(hDriver);
    return(FALSE);
    }
  FreeLibrary(hDriver);
  return TRUE;
  }


/*******************
**
** Name:      HllnIthNode(i)
**
** Purpose:   Find the i'th node in the LL
**
** Arguments: i - index to node to find
**
** Returns:   handle to LL node, or nilHLLN if error
**
*******************/

PRIVATE HLLN pascal near HllnIthNode(ihlln)
int ihlln;
  {
  int i;
  HLLN hlln = nilHLLN;

  AssertF(i >= 0);

  for (i = 0; i <= ihlln; i++)
    {
    hlln = WalkLL(ll, hlln);
    if (hlln == nilHLLN)
      break;
    }
  return hlln;
  }

#ifdef DEADCODE

/*******************
**
** Name:      GetDefaultPrinter
**
** Purpose:   Places the name of the default printer in the passed
**            buffer.
**
** Arguments: lpstr - buffer in which to place string
**            cb    - size of buffer
**
** Returns:   The passed buffer.
**
*******************/

PRIVATE LPSTR pascal near GetDefaultPrinter(lpstr, cb)
LPSTR lpstr;
int cb;
  {
  LPSTR pchPrinter;
                                        /* Get default printer and port     */
  lpstr[GetProfileString((LPSTR)"windows", (LPSTR)"device",
               (LPSTR)szNull, (LPSTR)lpstr, cb)] = '\0';
  pchPrinter = lpstr;

                                        /* Find the next char that is a     */
                                        /*   comma, tab, or null.           */
  while (*pchPrinter != ',' && *pchPrinter != '\t' && *pchPrinter != '\0')
#ifdef DBCS
    pchPrinter = AnsiNext( pchPrinter );
#else
    pchPrinter++;
#endif

  *pchPrinter = '\0';                   /* Null terminate the printer name. */
  return lpstr;
  }
#endif /* DEADCODE */

/*******************
**
** Name:      InitPrs
**
** Purpose:   Initializes data needed for printer setup
**
** Arguments: hWnd   - handle to calling application window handle.
**
** Returns:   Nothing.
**
*******************/

PRIVATE int pascal near InitPrs(void)
  {
  int cch, cPorts, iPort, cchPrinter;
  char *pchPrinters, *pchDriver;
  BYTE szDrv[10];
  BYTE szPrinters[512];
  BYTE szDriver[128];
  int cPrinters = 0;
                                        /* Get a string that holdall of the */
                                        /*   printer names.                 */
  GetProfileString("devices", (LPSTR)NULL,
      (LPSTR)szNull, (LPSTR)szPrinters, sizeof(szPrinters));
  pchPrinters = szPrinters;

  while (*pchPrinters != '\0')
    {
    cchPrinter = lstrlen(pchPrinters);
                                        /* Get the cooresponding printer    */
                                        /*   driver and port(s)             */
    GetProfileString("devices", (LPSTR)pchPrinters,
       (LPSTR)szNull, (LPSTR)szDriver, sizeof(szDriver));
    cPorts = ParsePorts(pchDriver = szDriver, szDrv);
    for (iPort = 0; iPort < cPorts; iPort++)
      {
      while (!*pchDriver)               /* Skip over nulls                  */
        pchDriver++;
      cch = lstrlen(pchDriver);
                                        /* Add the printer/port pair to list*/

      FInsertPrinter(pchPrinters, szDrv, pchDriver);
      cPrinters++;

      while (*pchDriver)                /* Skip over port name              */
#ifdef DBCS
        pchDriver = AnsiNext( pchDriver );
#else
        pchDriver++;
#endif
      }

#ifdef DBCS
    /* Skip to the next printer in list */
    while( *pchPrinters )
        pchPrinters = AnsiNext( pchPrinters );
#else
    while (*pchPrinters++);             /* Skip to the next printer in list */
#endif
    }
  return cPrinters;
  }


/*******************
**
** Name:      ParsePorts
**
** Purpose:
**
** Arguments:
**
** Returns:
**
*******************/

PRIVATE int pascal near ParsePorts(szDriver, pchDrv)
char *szDriver;
char *pchDrv;
  {
  int cPorts = 0;
                                        /* Find comma and copy driver name  */
  while (*szDriver != ',' && *szDriver != '\0')
    {
#ifdef DBCS
    if( IsDBCSLeadByte(*szDriver) ){
        *pchDrv++ = *szDriver;
        *szDriver++ = '\0';
        *pchDrv++ = *szDriver;
        *szDriver++ = '\0';
    } else {
        if( *szDriver != ' ' )
            *pchDrv++ = *szDriver;
        *szDriver++ = '\0';
    }
#else
    if (*szDriver != ' ')
      *pchDrv++ = *szDriver;
    *szDriver++ = '\0';
#endif
    }
  *pchDrv = '\0';

  while (*szDriver != '\0')
    {
                                        /* Find the next char that is a     */
                                        /*   comma, tab, or space           */
    while (*szDriver == ',' || *szDriver == ' ' || *szDriver == '\t')
      *szDriver++ = '\0';

    if (*szDriver != '\0')
      cPorts++;
                                        /* Find the next char that is a     */
                                        /*   comma, tab, or null.           */
    while (*szDriver != ' ' && *szDriver != ',' && *szDriver != '\t' && *szDriver != '\0')
#ifdef DBCS
      szDriver = AnsiNext( szDriver );
#else
      szDriver++;
#endif
    }
  return(cPorts);
  }


/*******************
**
** Name:      ChangePr
**
** Purpose:   Changes the default printer
**
** Arguments: hlln - handle to a LL node containing printer information
**
** Returns:   Nothing.
**
*******************/

PRIVATE void pascal near ChangePr(hlln)
HLLN hlln;
  {
  QPRS qprs;
  char sz[128];
                                        /* Create string of the form        */
                                        /*   <pringer>,<driver>,<port>      */
  if (hlln == nilHLLN)
    return;
  qprs = (QPRS)QVLockHLLN(hlln);
  lstrcpy(sz, QpstPrinterFromPrs(qprs));
  lstrcat(sz, ",");
  lstrcat(sz, QpstDriverFromPrs(qprs));
  lstrcat(sz, ",");
  lstrcat(sz, QpstPortFromPrs(qprs));
  UnlockHLLN(hlln);
                                        /* Place in [WINDOWS] section of    */
                                        /*   WIN.INI                        */
  /*WriteProfileString((LPSTR)"windows", "device", sz);
   * SendMessage(0xffff, WM_WININICHANGE, 0, 0L);*/

  /* Instead, let's copy it to the string passed to DlgPrinterSetup */
  lstrcpy(szPrinterHold, sz);
  }



/*******************
**
** Name:       DecodePrs
**
** Purpose:    Creates strings of the form "<printer> on <port>"
**
** Arguments:  hlln - handle to a link list node containing printer info
**             sz   - pointer to buffer to build string
**
** Returns:    Nothing.
**
*******************/

PRIVATE void pascal near DecodePrs(hlln, sz, hWnd)
HLLN hlln;
LPSTR sz;
HWND hWnd;
  {
  QPRS qprs;
  char    szSyntax[15];
  HANDLE  hInstance;

  hInstance = GetWindowWord(hWnd,GWW_HINSTANCE);

  LoadString(hInstance, IDS_PRNSYNTAX, szSyntax, 15);

  qprs = (QPRS)QVLockHLLN(hlln);
  wsprintf(sz, szSyntax, QpstPrinterFromPrs(qprs), QpstPortFromPrs(qprs));
  UnlockHLLN(hlln);
  }


/*******************
**
** Name:       FreePrs
**
** Purpose:    Frees the printer list.
**
** Arguments:  None.
**
** Returns:    Nothing.
**
*******************/

PRIVATE void pascal near FreePrs(void)
  {
  if (ll != nilLL)
    {
    DestroyLL(ll);
    ll = nilLL;
    }
  }

#if DEAD_CODE
/*******************
**
** Name:       PrinterExists
**
** Purpose:    Finds out if a particular printer exists
**
** Arguments:  sz - pointer to string "<printer> on <port>"
**
** Returns:    Node conting printer or nilHLLN if printer does
**             not exist.
**
*******************/

PRIVATE HLLN pascal near PrinterExists(szFind)
LPSTR szFind;
  {
  char sz[256];
  HLLN hlln = nilHLLN;
  QPRS = qprs;


  while (hlln = WalkLL(ll, hlln))
    {
    qprs = (QPRS)QVLockHLLN(hlln);
    DecodePrs(hlln, sz);
    UnlockHLLN(hlln);
    if (!lstrcmp(sz, szFind)
      return hlln;
    }
  return nilHLLN;
  }
#endif


/*******************
**
** Name:       FInsertPrinter
**
** Purpose:    If necessary, initialized the link list and inserts the
**             printer data into that linked list.
**
** Arguments:  szPrinter - printer name
**             szDriver  - driver for the printer
**             szPort    - port for the printer
**
** Returns:    fTrue iff insertion is successful.
**
*******************/

#define maxPRS 256

PRIVATE BOOL pascal near FInsertPrinter(szPrinter, szDriver, szPort)
LPSTR szPrinter;
LPSTR szDriver;
LPSTR szPort;
  {
  int cchPrinter, cchDriver, cchPort;
  long cb;
  char buffer[maxPRS];
  QPRS qprs = (QPRS)buffer;

  if (ll == nilLL)
  if ((ll = LLCreate()) == nilLL)
    return FALSE;

  cchPrinter = lstrlen(szPrinter) + 1;  /* Plus 1 for '\0'                  */
  cchDriver = lstrlen(szDriver) + 1;
  cchPort = lstrlen(szPort) + 1;
  cb= sizeof(PRS) + cchPrinter + cchDriver + cchPort;
  if (cb > maxPRS)
    return FALSE;

  qprs->ichSzDriver = cchPrinter;
  qprs->ichSzPort = cchPrinter + cchDriver;

  lstrcpy(QpstPrinterFromPrs(qprs), szPrinter);
  lstrcpy(QpstDriverFromPrs(qprs), szDriver);
  lstrcpy(QpstPortFromPrs(qprs), szPort);
  if (!InsertLL(ll, qprs, cb))
    return FALSE;
  return TRUE;
  }

