/****************************************************************************/
/*									    */
/*  INFINAL.C -								    */
/*									    */
/*	Final User Initialization					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "dtbitmap.h"

#define GRAY_STRLEN	40



/*--------------------------------------------------------------------------*/
/*									    */
/*  FinalUserInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void CALLBACK FinalUserInit(void)

{
  register HBITMAP hbm;
  char static CODESEG szFinalInit[] = "Final USER";

  UserDiagOutput(UDO_INIT, szFinalInit);

  hdcGray = CreateCompatibleDC(pdceFirst->hdc);
  SetObjectOwner(hdcGray, hInstanceWin);

  cxGray = cxSysFontChar * GRAY_STRLEN;
  cyGray = cySysFontChar + 2;
  hbmGray = CreateBitmap(cxGray, cyGray, 1, 1, 0L);
  SetObjectOwner(hbmGray, hInstanceWin);
  GDIMoveBitmap(hbmGray);
  hbm = SelectObject(hdcGray, hbmGray);
  SetTextColor(hdcGray, 0x00000000L);
  SelectObject(hdcGray, hbrGray);
  SetBkMode(hdcGray, OPAQUE);
  SetBkColor(hdcGray, 0x00FFFFFFL);

  /* Wire the bitmap down again to get it even lower in memory. */
  hbm = SelectObject(hdcBits, hbm);
  GDIMoveBitmap(hbm);
  hbm = SelectObject(hdcBits, hbm);

  hbm = SelectObject(hdcMonoBits, hbm);
  GDIMoveBitmap(hbm);
  hbm = SelectObject(hdcMonoBits, hbm);

  FinalGDIInit(hbrGray);

  UserDiagOutput(UDO_INITDONE, szFinalInit);
}


/*--------------------------------------------------------------------------*/
/*									    */
/* Load drivers from win.ini                                                */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR PASCAL LoadDrivers(void)
{
  char		szBuffer[150];
  BOOL		bFinished;
  int           iStart;
  int           iEnd;
  char	        szSystemIni[20];
  char          szBoot[20];
  /* Module name for PenWindows detection.
   */
  char static CODESEG szPenWin[] = "PENWIN";
  char static CODESEG szDriverInit[] = "Installable Drivers";
  char static CODESEG szPenInit[]    = "Windows for Pens installed";
  char static CODESEG szPenFnName[]  = "RegisterPenApp";

  UserDiagOutput(UDO_INIT, szDriverInit);

  LoadString(hInstanceWin, STR_SYSTEMINI, szSystemIni, sizeof(szSystemIni));
  LoadString(hInstanceWin, STR_DRIVERS,   szBuffer,    sizeof(szBuffer));
  LoadString(hInstanceWin, STR_BOOT,      szBoot,      sizeof(szBoot));

  /* Load DDL's from DRIVERS section in system.ini
   */
  GetPrivateProfileString(szBoot,      /* [Boot] section */
                          szBuffer,    /* Drivers= */
                          "",          /* Default if no match */
                          szBuffer,    /* Return buffer */
                          sizeof(szBuffer),
                          szSystemIni);

  if (!*szBuffer)
      goto Done;

  bFinished = FALSE;
  iStart    = 0;
  while (!bFinished)
    {
      iEnd = iStart;
      while (szBuffer[iEnd] && (szBuffer[iEnd] != ' ') && 
             (szBuffer[iEnd] != ','))
	  iEnd++;

      if (szBuffer[iEnd] == NULL)
	  bFinished = TRUE;
      else
	  szBuffer[iEnd] = NULL;

      /* Load and enable the driver. 
       */
      InternalLoadDriver(&(szBuffer[iStart]), NULL, NULL, 0, TRUE);

      if (!rgwSysMet[SM_PENWINDOWS])
        {
          /* Check for pen windows being loaded and set the system metric. 
	   */
	  if (rgwSysMet[SM_PENWINDOWS] = (WORD)GetModuleHandle(szPenWin))
              UserDiagOutput(UDO_STATUS, szPenInit);
        }

      iStart = iEnd+1;
    }

Done:
  UserDiagOutput(UDO_INITDONE, szDriverInit);

  if (rgwSysMet[SM_PENWINDOWS])
      (FARPROC)lpRegisterPenAwareApp = GetProcAddress((HINSTANCE)rgwSysMet[SM_PENWINDOWS], szPenFnName);

}
