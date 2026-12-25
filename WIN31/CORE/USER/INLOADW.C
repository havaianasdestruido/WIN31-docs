/****************************************************************************/
/*									    */
/*  INLOADW.C - 							    */
/*									    */
/*	LoadWindows()							    */
/*									    */
/****************************************************************************/

#define OEMRESOURCE
#include "user.h"
#include "winmgr.h"
#include "dlgmgr.h"
#include "mdiwin.h"
#include "menu.h"

#include "dtbitmap.h"

#ifdef DBCS_IME
#include <winnls.h>
#endif

#ifdef DEBUG
#ifdef FASTFRAME
void FAR PASCAL DumpBitmapInfo(FRAMEBITMAP  *);
#endif  /* FASTFRAME */
#endif

#define DPO 0x00FA0089		  /* destination, pattern, or */

/* Default count of queue entries. Should go in user.h. */
#define CQENTRIES	120

#define FILENAME_LEN	130  /*	Max filename length, including full path and
                              * terminating 0. 
			      */

#define CFNNETDRIVER  22 	    /* number of winnet entrypoints */
#define CFNNETDRIVER2 31	    /* ... in Windows 3.1	    */

extern FARPROC NEAR* pNetInfo;	    /* pointer to list of WINNET entrypoints */

extern  char   rgAccel[];	    /* Accelerators for the Hard sysmodal msg box */


/*--------------------------------------------------------------------------*/
/*									    */
/*  UserDiagOutput() -						            */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR PASCAL UserDiagOutput(int code, LPCSTR lpstr)
{
  char string[128];
  char static  * CODESEG szStrings[] = {"INIT=", "INITDONE=", "STATUS="};
  char static  CODESEG szCRLF[] = "\r\n";

#ifdef DEBUG
  Assert(lstrlen(lpstr)<sizeof(string));
#endif
  
  lstrcpy(string, szStrings[code]);
  lstrcat(string, lpstr);
  lstrcat(string, szCRLF);
  DiagOutput(string);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_GetIntFromProfile() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int UT_GetIntFromProfile(int KeyID, int def)
{
  char	  temp[3];
  char	  szWindows[20];
  char	  szKey[40];

  LoadString(hInstanceWin, STR_WINDOWS, szWindows, sizeof(szWindows));
  LoadString(hInstanceWin, KeyID, szKey, sizeof(szKey));

  temp[0] = NULL;
  if (GetProfileString(szWindows, szKey, temp, temp, 2))
      return(GetProfileInt(szWindows, szKey, def));
  return(def);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DI_EventInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void DI_EventInit(void)

{
  void FAR PASCAL OEMCheckCursor(void);

  TimerTableMax = (BYTE *)(WORD)(LONG)TimerTable;
  InitSysQueue();
  CreateSystemTimer(0, (TIMERPROC)OEMCheckCursor);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_DriversInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_DriversInit(void)

{
  MOUSEINFO   msInfo;
  HMODULE     hModule;
  char        szString[128];
  char static CODESEG szDiagKeyboard[]     = "Keyboard";
  char static CODESEG szDiagMouse[]        = "Mouse";
  char static CODESEG szDiagHasMouse[]     = "Mouse driver installed";
  char static CODESEG szDiagNoMouse[]      = "No mouse driver installed";

  /*------------------------------------------------------------------------*/
  /*	System and Timer Initialization 				    */
  /*------------------------------------------------------------------------*/
  DI_EventInit();

  /* The timer resolution maps ticks to msecs nowadays. */

  timerInfo.resolution = 1000;

  /*------------------------------------------------------------------------*/
  /*	Keyboard Initialization 					    */
  /*------------------------------------------------------------------------*/

  UserDiagOutput(UDO_INIT, szDiagKeyboard);
  if (InquireKeyboard((LPSTR)&keybdInfo) != sizeof(KBINFO))
      FatalExit(RIP_INVALKEYBOARD);
  UserDiagOutput(UDO_INITDONE, szDiagKeyboard);

  /* Can the driver change the keyboard speed? */
  if (SetKeyboardSpeed(FALSE))
    {
      int         keybddelay;

      /* Get the speed setting from WIN.INI. */
      if ((nKeyboardSpeed = UT_GetIntFromProfile(STR_KEYSPEED, -1)) == -1)
        {
          /* No key speed specified so set it to a nice default just in case
	   * user changes it from control panel. 
	   */
	  nKeyboardSpeed = 15;
          /* But don't actually call the keyboard driver to set it now. ie we
	   * leave the user's settings alone.
	   */
        }
      else
        {
	  keybddelay = UT_GetIntFromProfile(STR_KEYDELAY, -1);
	  if (keybddelay != -1)
	      nKeyboardSpeed |= ((keybddelay << KDELAY_SHIFT) & KDELAY_MASK);

	  SetKeyboardSpeed(TRUE);
        }
    }
  else
      nKeyboardSpeed = -1;	/* Remember we can't do it. */

  /*------------------------------------------------------------------------*/
  /*	Mouse Initialization						    */
  /*------------------------------------------------------------------------*/

  iLevelCursor = 0;
  oemInfo.fMouse = TRUE;

  /* Zero out the mouse info struct so that we can detect if this is a new
   * driver which fills in the reserve comm port entry or not.
   */
  LFillStruct(&msInfo, sizeof(msInfo), 0);
  UserDiagOutput(UDO_INIT, szDiagMouse);
  InquireMouse((LPSTR)&msInfo);


  if (!msInfo.fExist)
    {
      UserDiagOutput(UDO_STATUS, szDiagNoMouse);
      iLevelCursor = 0xFFFF;
      oemInfo.fMouse = FALSE;
    }
  else
    {
      UserDiagOutput(UDO_STATUS, szDiagHasMouse);

      /* If non-zero, we shouldn't allow OpenComm on this port because the
       * mouse is using it.
       */
      if (msInfo.mouseCommPort)
	  rgcinfo[msInfo.mouseCommPort-1].fReservedHardware = TRUE;

      msInfo.yThreshold = msInfo.xThreshold =
                    UT_GetIntFromProfile(STR_MOUSETHRESH1, msInfo.xThreshold);

      /* Set the icon and cursor resource handlers for the mouse driver so
       * that the SPAG guys can have their own mouse icons etc.
       */
      LoadString(hInstanceWin, STR_MOUSEMODULENAME, szString, sizeof(szString));
      hModule = GetModuleHandle(szString);
      SetResourceHandler((HINSTANCE)hModule, RT_CURSOR, LoadDIBCursorHandler);
      SetResourceHandler((HINSTANCE)hModule, RT_ICON, LoadDIBIconHandler);
    }

  rgwSysMet[SM_MOUSEPRESENT] = oemInfo.fMouse;
  UserDiagOutput(UDO_INITDONE, szDiagMouse);


  MouseThresh1 = msInfo.xThreshold;
  MouseSpeed = UT_GetIntFromProfile(STR_MOUSESPEED, 1);

  /* See if we are doing dual accel.  If so we have a second threshold value. */
  if (MouseSpeed == 2)
    {
      MouseThresh2 = UT_GetIntFromProfile(STR_MOUSETHRESH2, 10);
    }

  if (InquireCursor((LPSTR)&cursInfo) != sizeof(CURSORINFO))
      FatalExit(RIP_INVALCURSOR);

  /*------------------------------------------------------------------------*/
  /*	Comm Initialization						    */
  /*------------------------------------------------------------------------*/
  /* Find out if the poor user is running with a 3.0 comm driver. Do this by
   * checking for the 3.1 function WriteCommString.  Also, save off the
   * addresses of these functions so we don't rip had we imported them
   * directly.
   */
  LoadString(hInstanceWin, STR_COMMMODULENAME, szString, sizeof(szString));
  hModule = GetModuleHandle(szString);
  LoadString(hInstanceWin, STR_COMMWRITESTRING, szString, sizeof(szString));
  (FARPROC)lpCommWriteString = GetProcAddress((HINSTANCE)hModule, szString);
  LoadString(hInstanceWin, STR_COMMREADSTRING, szString, sizeof(szString));
  (FARPROC)lpCommReadString = GetProcAddress((HINSTANCE)hModule, szString);
  LoadString(hInstanceWin, STR_COMMENABLENOTIFICATION, szString, sizeof(szString));
  (FARPROC)lpCommEnableNotification = GetProcAddress((HINSTANCE)hModule, szString);
}

HRGN _fastcall InitCreateRgn(void)
{
    HRGN hrgn = CreateRectRgn(0, 0, 0, 0);
    SetObjectOwner(hrgn, hInstanceWin);
    MakeObjectPrivate(hrgn, TRUE);
    return hrgn;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_DCInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_DCInit(void)

{
  register HDC hdc;
  register int i;
  char static CODESEG szDisp[]       = "Display";
  char static CODESEG szDispDCFail[] = "Display failed createdc";

  hrgnNull	= InitCreateRgn();

  // Init InternalInvalidate globals

  hrgnInv0      = InitCreateRgn();
  hrgnInv1      = InitCreateRgn();
  hrgnInv2      = InitCreateRgn();

  // Initialize SPB globals

  hrgnSPB1	= InitCreateRgn();
  hrgnSPB2	= InitCreateRgn();
  hrgnSCR	= InitCreateRgn();

  // Initialize ScrollWindow/ScrollDC globals

  hrgnSW	 = InitCreateRgn();
  hrgnScrl1	 = InitCreateRgn();
  hrgnScrl2	 = InitCreateRgn();
  hrgnScrlVis	 = InitCreateRgn();
  hrgnScrlSrc	 = InitCreateRgn();
  hrgnScrlDst	 = InitCreateRgn();
  hrgnScrlValid  = InitCreateRgn();
  hrgnScrlUpdate = InitCreateRgn();

  // Initialize SetWindowPos()

  hrgnInvalidSum  = InitCreateRgn();
  hrgnVisNew	  = InitCreateRgn();
  hrgnSWP1	  = InitCreateRgn();
  hrgnValid	  = InitCreateRgn();
  hrgnValidSum	  = InitCreateRgn();
  hrgnInvalid	  = InitCreateRgn();

  // Initialize DC cache

  hrgnGDC = InitCreateRgn();
  hrgnEWL = InitCreateRgn();
  hrgnDCH = InitCreateRgn();

  UserDiagOutput(UDO_INIT, szDisp);

  for (i = CACHESIZE; --i >= 0; )
    {
      hdc = CreateCacheDC(NULL, DCX_INVALID | DCX_CACHE);
      if (!hdc)
        {
          UserDiagOutput(UDO_STATUS, szDispDCFail);
          FatalExit(0x666);
        }
    }

  hdcsReset   = GetDCState(hdc);

  hdcBits     = CreateCompatibleDC(hdc);
  hdcMonoBits = CreateCompatibleDC(hdc);


  UserDiagOutput(UDO_INITDONE, szDisp);


  SetObjectOwner(hdcBits,     hInstanceWin);
  MakeObjectPrivate(hdcBits, TRUE);
  SetObjectOwner(hdcMonoBits, hInstanceWin);
  MakeObjectPrivate(hdcMonoBits, TRUE);

  hFontSys = (HFONT)GetStockObject(SYSTEM_FONT);
  hFontSysFixed = (HFONT)GetStockObject(SYSTEM_FIXED_FONT);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CI_GetClrVal() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns the RGB value of a color string from WIN.INI. */

DWORD CI_GetClrVal(LPSTR p)

{
  LPSTR 	pl;
  register char val;
  register int	i;
  DWORD 	clrval;

  /* Initialize the pointer to the LONG return value.  Set to MSB. */
  pl = (LPSTR)&clrval;

  /* Get three goups of numbers seprated by non-numeric characters. */
  for (i=0; i < 3; i++)
    {
      val = 0;

      /* Skip over any non-numeric characters. */
      while (!(*p >= '0' && *p <= '9'))
	  p++;

      /* Get the next series of digits. */
      while (*p >= '0' && *p <= '9')
	  val = (char)(val*10) + *p++ - (char)'0';

      /* HACK! Store the group in the LONG return value. */
      *pl++ = val;
    }

  /* Force the MSB to zero for GDI. */
  *pl = 0;

  return(clrval);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ODI_ColorInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL ODI_ColorInit(void)

{
  register int	  i;
  register HANDLE *ph;
  DWORD 	  rgbTemp;
  DWORD 	  *lprgbTemp;
  char		  rgchValue[25];
  HDC		  hdc;
  char		  szColors[20];
  char		  szObjectName[40];

  /* Get "Colors" out of USER's STRINGTABLE resource. */
  LoadString(hInstanceWin, STR_COLORS, szColors, sizeof(szColors));

  ph = (HANDLE *)&sysClrObjects;
  lprgbTemp = (LONG *)&sysColors;

  hdc = GetScreenDC();

  for (i=0; i < CSYSCOLORS; i++, lprgbTemp++, ph++)
    {
      /* Set rgbTemp to the current RGB value for the object. */
      rgbTemp = *lprgbTemp;

      /* Get the object's WIN.INI name. */
      LoadString(hInstanceWin, (STR_COLORSTART+i), 
                 szObjectName, sizeof(szObjectName));

      /* Try to find a WIN.INI entry for this object. */
      GetProfileString(szColors,
		       szObjectName,
		       szNullString,
		       rgchValue, sizeof(rgchValue));

      /* Did we find one? */
      if (*rgchValue != NULL)
	{
	  /* Convert the string into an RGB value. */
	  rgbTemp = CI_GetClrVal((LPSTR)rgchValue);
	}


      /* Force solid colors for certain window elements. */
      switch (i)
	{
	  case COLOR_WINDOWFRAME:
	  case COLOR_WINDOWTEXT:
	  case COLOR_MENU:
	  case COLOR_MENUTEXT:
	  case COLOR_CAPTIONTEXT:
          case COLOR_BTNTEXT:
          case COLOR_WINDOW:
          case COLOR_HIGHLIGHT:
          case COLOR_HIGHLIGHTTEXT:
          case COLOR_INACTIVECAPTIONTEXT:
	      rgbTemp = GetNearestColor(hdc, rgbTemp);
              break;
          case COLOR_SCROLLBAR:
              if (rgbTemp == RGB(224,224,224))
                  rgbTemp |= 0x10000000;      /* Slime hack - FIX 3.1 */
	}

      /* Store the solid result in sysColors[]. */
      *lprgbTemp = rgbTemp;

      /* Save time and space with black and white objects. */
      if (rgbTemp == 0L)
	  *ph = GetStockObject(BLACK_BRUSH);
      else if (rgbTemp == 0xFFFFFFL)
	  *ph = GetStockObject(WHITE_BRUSH);
      else
        {
	  *ph = CreateSolidBrush(rgbTemp);
          SetObjectOwner(*ph, hInstanceWin);
          MakeObjectPrivate(*ph, TRUE);
        }
    }

  InternalReleaseDC(hdc);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ODI_CreateBits() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL  ODI_CreateBits(int id,
                     register OEMBITMAPINFO *pOemBitmapInfo,
                     register BMPDIMENSION  *pBmpDimension)

{
  register HBITMAP hBitmap;
  BITMAP	   bitmap;

  if(!(hBitmap = pOemBitmapInfo->hBitmap = LoadBitmap(NULL, MAKEINTRESOURCE(id))))
      return(FALSE);	// Indicates that LoadBitmap() has failed

  SetObjectOwner(hBitmap, hInstanceWin);

  GetObject(hBitmap, sizeof(BITMAP), (LPSTR)&bitmap);
  pOemBitmapInfo->cy = bitmap.bmHeight;
  pOemBitmapInfo->cx = bitmap.bmWidth;

  /* The checkboxes are originally stored in 3 rows of 3 on top of each other.
   * When we create bmBits, we will string them out into one row 9
   * checkboxes long.  Adjust the sizes accordingly.
   */
  if (id == OBM_CHECKBOXES)
    {
      bitmap.bmHeight /= 3;
      bitmap.bmWidth *= 3;
    }

  if (bitmap.bmHeight > pBmpDimension->cyBits)
      pBmpDimension->cyBits = bitmap.bmHeight;

  pBmpDimension->cxBits += bitmap.bmWidth;

  return(TRUE);		// Indicates that LoadBitmap() has succeeded
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ODI_BmBitsInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This routine sets up bmBits. bmBits is a large horizontal bitmap which
 * contains all of the device driver bitmaps like buttons, arrows, and
 * title bar figures.  By having all of these bitmaps in bmBits, and having
 * bmBits always selected into hdcBits, USER no longer has to call
 * SelectObject() everytime it needs to blt one of these bitmaps.  Thus,
 * things are speeded up.
 *
 *	Note: Similarly the monochrome bitmaps are merged into a single
 * bitmap which is always selected in hdcMonoBits; Bitmaps which are color
 * in the new disp drivers and mono in old disp drivers are merged into
 * the color bitmap(hbmBits);  --SANKAR--
 *
 * NOTE: This routine assumes the order of structures in oemInfo.  If
 * oemInfo is changed at all, or the layout of the bitmaps we receive
 * from the driver is changed, this routine will have to be modified.
 */

void ODI_BmBitsInit(void)

{
  register OEMBITMAPINFO *pOem;
  register int		 *pRes;
  int			 i;
  HDC			 hdcTemp;
  int			 x;
  int			 dx;
  int			 dy;
  HBITMAP		 hOldBitmap;
  int			 iCountOfBitmaps;
  HBRUSH		 hbrSave;

  /* Note: Maximum height and total width computed in ODI_CreateBits(). */

  /* Create bmBits to hold all of the device driver color bitmap resources. */
  /*
   * If you use CreateCompatibleBitmap(), a monochrome bitmap is created,
   * because a 1 X 1 monochrome bitmap is selected into hdcBits by GDI when
   * it was created! That is why CreateBitmap() is used here instead of 
   * CreateCompatibleBitmap();
   */
  resInfo.hbmBits = CreateBitmap(resInfo.bmpDimension.cxBits, 
				 resInfo.bmpDimension.cyBits,
				 (BYTE)GetDeviceCaps(hdcBits, PLANES),
				 (BYTE)GetDeviceCaps(hdcBits, BITSPIXEL),
				 (LPSTR)NULL);
  SetObjectOwner(resInfo.hbmBits, hInstanceWin);
  MakeObjectPrivate(resInfo.hbmBits, TRUE);

  /* Select in bmBits. */
  hOldBitmap = SelectObject(hdcBits, resInfo.hbmBits);

  /* Add the Color bitmaps in oemInfo to bmBits and record the offsets. */
  hdcTemp = CreateCompatibleDC(hdcBits);
  x = 0;
  pOem = (OEMBITMAPINFO *)&oemInfo;
  pRes = (int *)&resInfo;

  // Check if this version of DispDrv has seperate bitmaps for Inactive arrows
  if(oemInfo.bmUpArrowI.hBitmap == oemInfo.bmUpArrow.hBitmap)
      iCountOfBitmaps = 17;	  // No! They use normal arrow bitmaps.
  else
      iCountOfBitmaps = 21;	  // Yes! They have special Inactive arrow bitmaps.

   // Initialize bitmap to black to get rid of random colored bits
   PatBlt(hdcBits, 0, 0, pOem->cx * iCountOfBitmaps, pOem->cy, BLACKNESS);

  for (i=1; i <= iCountOfBitmaps; i++)
    {
      /* Select and Blit the bitmap from oemInfo into bmBits. */
      SelectObject(hdcTemp, pOem->hBitmap);
      BitBlt(hdcBits, x, 0, pOem->cx, pOem->cy, hdcTemp, 0, 0, SRCCOPY);

      /* Store the offset. */
      *(pRes++) = x;

      /* Move on to the next oemInfo bitmap. */
      x += pOem->cx;
      pOem++;
    }

  if (iCountOfBitmaps < 21)    // No Inactive Arrow bitmaps available!
    {
      pOem = (OEMBITMAPINFO *)&(oemInfo.bmUpArrowI);
      hbrSave = SelectObject(hdcBits, hbrGray);
      for(i = 1; i <= (21 - 17); i++)
        {
      	  /* Select and Blit the bitmap from oemInfo into bmBits. */
      	  SelectObject(hdcTemp, pOem->hBitmap);
      	  BitBlt(hdcBits, x, 0, pOem->cx, pOem->cy, hdcTemp, 0, 0, SRCCOPY);

	  // We need to leave a black line border around the bitmaps; 
	  // So, use cxBoder, cyBorder.
      	  PatBlt(hdcBits, x+cxBorder, 0+cyBorder, 
	  	 pOem->cx-2*cxBorder, pOem->cy-2*cyBorder, DPO);

      	  /* Store the offset. */
      	  *(pRes++) = x;

      	  /* Move on to the next oemInfo bitmap. */
      	  x += pOem->cx;
      	  pOem++;
	}
      SelectObject(hdcBits, hbrSave);
    }

  /* De-select the hbmBits so that it does not get locked up in high memory. */
  SelectObject(hdcBits, hOldBitmap);

  /* Well! We have to merge all the Monochrome bitmaps also into a huge one.
   * And here we go!
   */
  resInfoMono.hbmBits = CreateBitmap(resInfoMono.bmpDimensionMono.cxBits, resInfoMono.bmpDimensionMono.cyBits, 1, 1, (LPSTR)NULL);
  SetObjectOwner(resInfoMono.hbmBits, hInstanceWin);
  MakeObjectPrivate(resInfoMono.hbmBits, TRUE);

  hOldBitmap = SelectObject(hdcMonoBits, resInfoMono.hbmBits);
  x = 0;
  pOem = (OEMBITMAPINFO *)&oemInfoMono;
  pRes = (int *)&resInfoMono;

  /* Add the first Four mono bitmaps only */
  for (i=1; i <= 4; i++)
    {
      /* Select and Blit the bitmap from oemInfo into bmBits. */
      SelectObject(hdcTemp, pOem->hBitmap);
      BitBlt(hdcMonoBits, x, 0, pOem->cx, pOem->cy, hdcTemp, 0, 0, SRCCOPY);

      /* Store the offset. */
      *(pRes++) = x;

      /* Move on to the next oemInfo bitmap. */
      x += pOem->cx;
      pOem++;
    }

  /* The fifth mono bitmap is very huge; So, split into three rows */
  /* Add the CheckBoxes. Blit 3 rows seperately, to reduce height of bmBits. */
  SelectObject(hdcTemp, oemInfoMono.bmbtnbmp.hBitmap);
  resInfoMono.dxCheckBoxes = x;
  dy = oemInfoMono.bmbtnbmp.cy / 3;
  dx = oemInfoMono.bmbtnbmp.cx;
  BitBlt(hdcMonoBits, x, 	0, dx, dy, hdcTemp, 0, 0,	SRCCOPY);
  BitBlt(hdcMonoBits, x += dx, 	0, dx, dy, hdcTemp, 0, dy,	SRCCOPY);
  BitBlt(hdcMonoBits, x += dx, 	0, dx, dy, hdcTemp, 0, dy * 2, 	SRCCOPY);

  /* Clean up any mess. */
  DeleteDC(hdcTemp);

  /* Now delete ALL the seperate bitmaps, whether the driver marked them
   * discardable or not.
   */
  pOem = (OEMBITMAPINFO *)&oemInfo;
  for (i=0; i < iCountOfBitmaps; i++, pOem++)
      DeleteObject(pOem->hBitmap);

  pOem = (OEMBITMAPINFO *)&oemInfoMono;
  for (i=0; i < 5; i++, pOem++)
      DeleteObject(pOem->hBitmap);

  /* De-select the hbmMonoBits so that it does not get locked up in high memory. */
  SelectObject(hdcMonoBits, hOldBitmap);
}

void LW_OEMCursorInit(void)
{
  int    	iWidthInBytes;
  DWORD  	dwSize;
  LPCURSORSHAPE lpCursor;

  // Check if the display driver wants huge icons and cursors
  if((oemInfo.cxCursor > STD_CURSORWIDTH) || (oemInfo.cyCursor > STD_CURSORHEIGHT))
    {
      hbmCursorBitmap = CreateBitmap(oemInfo.cxCursor, oemInfo.cyCursor << 1, 1, 1, NULL);
      SetObjectOwner(hbmCursorBitmap, hInstanceWin);
      MakeObjectPrivate(hbmCursorBitmap, TRUE);

      iWidthInBytes = ((oemInfo.cxCursor + 0x0F) & ~0x0F) >> 3;
      // Calculate the size of XOR and AND bitmaps.
      dwSize = iWidthInBytes * oemInfo.cyCursor * 2;
      hPermanentCursor = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT | GMEM_SHARE, 
      				     (DWORD)(dwSize + sizeof(CURSORSHAPE)));
      lpCursor = (LPCURSORSHAPE)GlobalLock(hPermanentCursor);
      lpCursor->cx = oemInfo.cxCursor;
      lpCursor->cy = oemInfo.cyCursor;
      lpCursor->cbWidth = iWidthInBytes;
      lpCursor->Planes = 1;
      lpCursor->BitsPixel = 1;
      GlobalUnlock(hPermanentCursor);
    }
  else
    {
      hbmCursorBitmap = NULL;
      hPermanentCursor = NULL;
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_OEMDependentInit() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_OEMDependentInit(void)

{
  int			 i;
  register OEMBITMAPINFO *pOemBitmapInfo;
  register OEMBITMAPINFO *pOemBitmapInfoMono;
  OEMBITMAPINFO		 *pOemArrows;
  LPINT			 lp;
  LONG			 *pclr;
  TEXTMETRIC		 TextMetrics;
  HANDLE		 hRL;
  HANDLE		 hfig;
  HDC			 hdc;
  BMPDIMENSION		 *pBmpDimension;
  BMPDIMENSION		 *pBmpDimensionMono;
  int			 iNewOEMBIN;
  char static CODESEG szDispInit[]     = "Display Resources";

  UserDiagOutput(UDO_INIT, szDispInit);

  hInstanceDisplay = (HINSTANCE)GetModuleHandle(szDISPLAY);

  // Get the address of GetDriverResourceId() and save it
  lpfnGetDriverResourceId = (FARGETDRIVERPROC)GetProcAddress(hInstanceDisplay, MAKEINTATOM(450));

  hdc = GetScreenDC();

  /* Get the logical pixels per inch in X and Y directions */
  oemInfo.cxPixelsPerInch = GetDeviceCaps(hdc, LOGPIXELSX);
  oemInfo.cyPixelsPerInch = GetDeviceCaps(hdc, LOGPIXELSY);

  cxScreen = cxScreenCS = GetDeviceCaps(pdceFirst->hdc, HORZRES);
  cyScreen = cyScreenCS = GetDeviceCaps(pdceFirst->hdc, VERTRES);
  SetRect(&rcScreen, 0, 0, cxScreen, cyScreen);

  hrgnScreen = CreateRectRgn(0, 0, cxScreen, cyScreen);
  SetObjectOwner(hrgnScreen, hInstanceWin);
  MakeObjectPrivate(hrgnScreen, TRUE);

  fHires = (GetDeviceCaps(pdceFirst->hdc, VERTRES) > 300 ? TRUE : FALSE);
  fPaletteDisplay = GetDeviceCaps(pdceFirst->hdc, RASTERCAPS) & RC_PALETTE;
  hPalDefaultPalette = GetStockObject(DEFAULT_PALETTE);

  /* Get the (Planes * BitCount) for the current device */
  oemInfo.ScreenBitCount = GetDeviceCaps(hdc, PLANES) * GetDeviceCaps(hdc, BITSPIXEL);

  oemInfo.DispDrvExpWinVer = LOWORD(GetExpWinVer(hInstanceDisplay));
  /* We save away the default resource handler so that we can use it when
   * loading cursors and icons. 
   */
  lpDefaultResourceHandler = SetResourceHandler(hInstanceDisplay, RT_CURSOR, LoadDIBCursorHandler);
  SetResourceHandler(hInstanceDisplay, RT_ICON, LoadDIBIconHandler);

  // If the disp driver has 'GetDriverResourceId()' function, then allow it
  // to map the resource Id onto something else.
  if (lpfnGetDriverResourceId)
      iNewOEMBIN = (*lpfnGetDriverResourceId)(1, (LPSTR)szOEMBIN);
  else
      iNewOEMBIN = 1;
  hRL = FindResource(hInstanceDisplay, MAKEINTRESOURCE(iNewOEMBIN), (LPSTR)szOEMBIN);
  hfig = LoadResource(hInstanceDisplay, hRL);
  lp = (LPINT)LockResource(hfig);
  oemInfo.cybmpVThumb = *lp++;
  oemInfo.cxbmpHThumb  = *lp++;
  if(*lp > 10)
    {
      // If so, the actual dimensions of icons and cursors are kept in OEMBIN
      oemInfo.cxIcon = *lp++;
      oemInfo.cyIcon = *lp++;
      oemInfo.cxCursor = *lp++;
      oemInfo.cyCursor = *lp++;
    }
  else
    {
      // Else, only the ratio of (64/icon dimensions) is kept there.
      oemInfo.cxIcon = (64 / *lp++);
      oemInfo.cyIcon = (64 / *lp++);
      oemInfo.cxCursor = (32 / *lp++);
      oemInfo.cyCursor = (32 / *lp++);
    }

  oemInfo.cyIconSlot = oemInfo.cyIcon + 2;
  oemInfo.cxIconSlot = oemInfo.cxIcon + 8;
  oemInfo.cSKanji = *lp++;

  /* Get border thicknesses */
  cxBorder = *lp++;
  cyBorder = *lp++;

  /* Now set up default color values... The first 19 colors (CSYSCOLORS-2) are
   * in all display drivers. 
   */
  pclr = (LONG *)&sysColors;
  for (i= CSYSCOLORS-2; i != 0; i--)
    {
      *pclr++ = *((LONG FAR *)lp);
      lp += 2;
    }


  /* Color 20 (Inactive caption text) and color 21 (btn hilite) aren't in any
   * display driver. 
   */
  *pclr++     = RGB(000, 000, 000); /* inactive caption text */
  *pclr       = RGB(255, 255, 255); /* button hilite */


  GlobalUnlock(hfig);
  FreeResource(hfig);

  /* Create the desk colors, pattern, and/or wallpaper. */
  ODI_ColorInit();

  InternalReleaseDC(hdc);

  /* Store the System Font metrics info. */
  cxSysFontChar = GetCharDimensions(hdcBits, (TEXTMETRIC FAR *)&TextMetrics);
  cxSysFontOverhang = TextMetrics.tmOverhang;
#ifdef KOREA
  cySysFontChar = TextMetrics.tmHeight - TextMetrics.tmInternalLeading + 2;
#else
  cySysFontChar = TextMetrics.tmHeight;
#endif

  cySysFontAscent = TextMetrics.tmAscent;
  cySysFontExternLeading = TextMetrics.tmExternalLeading;

  resInfo.bmpDimension.cyBits = 0;
  resInfo.bmpDimension.cxBits = 0;
  resInfoMono.bmpDimensionMono.cyBits = 0;
  resInfoMono.bmpDimensionMono.cxBits = 0;

  pOemBitmapInfo = (OEMBITMAPINFO *)&oemInfo;
  pBmpDimension = (BMPDIMENSION *)&(resInfo.bmpDimension);

  ODI_CreateBits(OBM_CLOSE,      pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_UPARROW,    pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_DNARROW,    pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_RGARROW,    pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_LFARROW,    pOemBitmapInfo++, pBmpDimension);


  /* Rope in  the monochrome bitmaps */
  pOemBitmapInfoMono = (OEMBITMAPINFO *)&oemInfoMono;
  pBmpDimensionMono = (BMPDIMENSION *)(&resInfoMono.bmpDimensionMono);

  ODI_CreateBits(OBM_SIZE,       pOemBitmapInfoMono++, pBmpDimensionMono);
  ODI_CreateBits(OBM_BTSIZE,     pOemBitmapInfoMono++, pBmpDimensionMono);
  ODI_CreateBits(OBM_CHECK,      pOemBitmapInfoMono++, pBmpDimensionMono);
  ODI_CreateBits(OBM_CHECKBOXES, pOemBitmapInfoMono++, pBmpDimensionMono);
  ODI_CreateBits(OBM_BTNCORNERS, pOemBitmapInfoMono++, pBmpDimensionMono);

  /* Code below loads bitmaps for window mgr.  
   */
  ODI_CreateBits(OBM_REDUCE,	pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_ZOOM,	pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_RESTORE,	pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_MNARROW,	pOemBitmapInfo++, pBmpDimension);      
  ODI_CreateBits(OBM_COMBO,	pOemBitmapInfo++, pBmpDimension);

  ODI_CreateBits(OBM_REDUCED,  pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_ZOOMD,    pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_RESTORED, pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_UPARROWD, pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_DNARROWD, pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_RGARROWD, pOemBitmapInfo++, pBmpDimension);
  ODI_CreateBits(OBM_LFARROWD, pOemBitmapInfo++, pBmpDimension);


  // Check if this display driver has the bitmaps for the inactive arrows.
  if(ODI_CreateBits(OBM_UPARROWI, pOemBitmapInfo, pBmpDimension))
    {
      pOemBitmapInfo++;
      // Yes! It has the bitmap for the inactive up arrow; So, must have the
      // others also; Load tham one by one;
      ODI_CreateBits(OBM_DNARROWI, pOemBitmapInfo++, pBmpDimension);
      ODI_CreateBits(OBM_RGARROWI, pOemBitmapInfo++, pBmpDimension);
      ODI_CreateBits(OBM_LFARROWI, pOemBitmapInfo++, pBmpDimension);
    }
  else
    {
      // Use normal arrow bitmaps to show inactive arrows also;
      // NOTE: This assumes that bmUpArrow, bmDnArrow, bmRgArrow, bmLfArrow
      // are exactly in the same order in oemInfo structure;

      pOemArrows = &oemInfo.bmUpArrow;
      for(i = 1; i <= 4; i++)
        {
      	  pBmpDimension->cxBits += pOemArrows->cx;
      	  *pOemBitmapInfo++ = *pOemArrows++;
	}
    }

  // If the bitmaps are not present for the inactive arrows, only the normal
  // arrows will be used in their place; This is done in ODI_BmBitsInit();

  /* Pack all of the driver's bitmaps into one large bitmap. */
  ODI_BmBitsInit();

  /* Store the height of the caption bar. */
  cyCaption = max(oemInfo.bmFull.cy + cyBorder, cySysFontChar) + cyBorder;

  oemInfoMono.cxbmpChk = oemInfoMono.bmbtnbmp.cx >> 2;
  oemInfoMono.cybmpChk = oemInfoMono.bmbtnbmp.cy / 3;
  oemInfo.bmFull.cx >>= 1;

  /*
   * Rectangle used for inverting the system menu icon.
   */
  rcSysMenuInvert.left = cxBorder * (clBorder+1);
  rcSysMenuInvert.top = cyBorder * (clBorder+1);
  rcSysMenuInvert.right = rcSysMenuInvert.left + oemInfo.bmFull.cx;
  rcSysMenuInvert.bottom = rcSysMenuInvert.top + oemInfo.bmFull.cy;

  UserDiagOutput(UDO_INITDONE, szDispInit);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_LoadResources() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_LoadResources(void)

{
#ifdef JAPAN
  static char szKanjiMenu[] = "KanjiMenu";
  static char szEnglishMode[] = "r";	// Romaji mode;
  static char szKanjiMode[]   = "k";	// Kanji mode;
#endif
#ifdef KOREA
  static char szKanjiMenu[] = "HangeulMenu";
  static char szEnglishMode[] = "e";	// English mode;
  static char szKanjiMode[]   = "h";	// Hangeul mode;
#endif

  char		  rgch[2];
  char		  szBeep[20];
  char		  szWindows[20];
  char		  szSwapMouseButtons[20];
#ifdef FASTFRAME
  char            szFastFrameDraw[40];
#endif  /* FASTFRAME */

  LoadString(hInstanceWin, STR_WINDOWS, szWindows, sizeof(szWindows));
  LoadString(hInstanceWin, STR_SWAPBUTTONS, szSwapMouseButtons, sizeof(szSwapMouseButtons));
  LoadString(hInstanceWin, STR_BEEP, szBeep, sizeof(szBeep));
#ifdef FASTFRAME
  LoadString(hInstanceWin, STR_FASTFRAME, szFastFrameDraw, sizeof(szFastFrameDraw));
#endif  /* FASTFRAME */

  /* Get Caret parms from WIN.INI */
  SetCaretBlinkTime(UT_GetIntFromProfile(STR_BLINK, 500));
  SetDoubleClickTime(UT_GetIntFromProfile(STR_DBLCLKSPEED, 0));
  rgwSysMet[SM_CXDOUBLECLK] = UT_GetIntFromProfile(STR_DOUBLECLICKWIDTH, 4);
  rgwSysMet[SM_CYDOUBLECLK] = UT_GetIntFromProfile(STR_DOUBLECLICKHEIGHT, 4);


#ifdef FASTFRAME
  /* See if we should use off screen bitmaps for fast window frame drawing.
   * If "FastFrame=0" then, we should not attempt to create bitmaps for fast
   * frame stuff
   */
  if (GetProfileInt(szWindows, szFastFrameDraw, 1) == 0)
      Frame.clBorderWidth = -1;  /* Don't create bitmaps */
  else
      Frame.clBorderWidth = 0;   /* Attempt to create bitmaps later */
#endif  /* FASTFRAME */


  /* What direction do we favor aligning menus (right or left) when they drop 
   */
  rgwSysMet[SM_MENUDROPALIGNMENT] = 
                              UT_GetIntFromProfile(STR_MENUDROPALIGNMENT, 0);

  /* Set menu delay times */
  iDelayMenuShow = UT_GetIntFromProfile(STR_MENUSHOWDELAY, 
                                        (WinFlags & WF_CPU286 ? 400 : 0));
  iDelayMenuHide = UT_GetIntFromProfile(STR_MENUHIDEDELAY, 
                                        (WinFlags & WF_CPU286 ? 300 : 0));
  /* See if the Mouse buttons need swapping. */
  GetProfileString(szWindows,
		   szSwapMouseButtons,
		   szNullString,
		   rgch, 2);

  fSwapButtons = (rgch[0] == *szYes ||
		  rgch[0] == (char)(WORD)(DWORD)AnsiLower((LPSTR)((DWORD)(BYTE)*szYes)));

  /* See if we should beep. */
  GetProfileString(szWindows,
		   szBeep,
                   szYes,
		   rgch, sizeof(rgch));

  fBeep = (rgch[0] == *szYes) ||
	  (rgch[0] == (char)(WORD)(DWORD)AnsiLower((LPSTR)((DWORD)(BYTE)*szYes)));

#if defined(JAPAN) || defined(KOREA)
  //
  // See if we should go into Kanji/Hangeul menu mode.	Default to English.
  //
  GetProfileString((LPSTR)szWindows, (LPSTR)szKanjiMenu, (LPSTR)szEnglishMode,
      (LPSTR)rgch, 2);

  rgch[0] = AnsiLower(rgch[0]);
  if (rgch[0] == *((LPSTR)szEnglishMode))
      KanjiMenuMode = KMM_ENGLISH;
  else
  if (rgch[0] == *((LPSTR)szKanjiMode))
      KanjiMenuMode = KMM_KANJI;
#endif

  fDragFullWindows = UT_GetIntFromProfile(STR_DRAGFULLWINDOWS, 0);
  fFastAltTab      = UT_GetIntFromProfile(STR_FASTALTTAB, 1);

  /* Get the Desktop Grid Granularity. */
  LoadString(hInstanceWin, STR_DESKTOP, (LPSTR)szWindows, 20);
  LoadString(hInstanceWin, STR_GRID, (LPSTR)szBeep, 20);
  cxyGranularity = GetProfileInt((LPSTR)szWindows, (LPSTR)szBeep, 0) * 8;
  if (cxyGranularity == 0)
      cxyGranularity++;

  /* Load the Arrow, I-Beam, Up Arrow, and Blank Icon. */
  hCursNormal  = LoadCursor(NULL, IDC_ARROW);
  hCursIBeam   = LoadCursor(NULL, IDC_IBEAM);
  hCursUpArrow = LoadCursor(NULL, IDC_UPARROW);
  hIconSample  = LoadIcon(NULL, IDI_APPLICATION);

  /* Must set USER's resource handler to be USER's routine if we
   * end up loading any default resources out of USER's exe.
   */
  SetResourceHandler(hInstanceWin, RT_CURSOR, LoadDIBCursorHandler);
  SetResourceHandler(hInstanceWin, RT_ICON,   LoadDIBIconHandler);

  hIconWindows = LoadIcon(hInstanceWin, MAKEINTRESOURCE(OCR_ICOCUR));

  /* Code below loads the sizing arrow cursors.  If running with an
   * old display driver, the cursors do not exist and must be loaded
   * from USER's exe.
   */
  rghCursor[MVKEYSIZE] = NULL;

  rghCursor[MVBOTTOMRIGHT] =
  rghCursor[MVTOPLEFT]     = LoadCursor(NULL, MAKEINTRESOURCE(OCR_SIZENWSE));
  rghCursor[MVTOPRIGHT]    =
  rghCursor[MVBOTTOMLEFT]  = LoadCursor(NULL, MAKEINTRESOURCE(OCR_SIZENESW));
  rghCursor[MVTOP]	   =
  rghCursor[MVBOTTOM]      = LoadCursor(NULL, MAKEINTRESOURCE(OCR_SIZENS));
  rghCursor[MVLEFT]	   =
  rghCursor[MVRIGHT]       = LoadCursor(NULL, MAKEINTRESOURCE(OCR_SIZEWE));

  /* Load the new style message box icons. */
  hIconHand = LoadIcon(NULL, MAKEINTRESOURCE(OIC_HAND));
  hIconQues = LoadIcon(NULL, MAKEINTRESOURCE(OIC_QUES));
  hIconBang = LoadIcon(NULL, MAKEINTRESOURCE(OIC_BANG));
  hIconNote = LoadIcon(NULL, MAKEINTRESOURCE(OIC_NOTE));

  /* Load new 4-way sizing cursor.  Really should be in the display driver. */
  hCursSizeAll = LoadCursor(hInstanceWin, MAKEINTRESOURCE(OCR_SIZEALL));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_BrushInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_BrushInit(void)

{
  register int	   i;
  register HBITMAP hbmGray;
  WORD		   patGray[8];

  hbrWhite = (HBRUSH)GetStockObject(WHITE_BRUSH);
  hbrBlack = (HBRUSH)GetStockObject(BLACK_BRUSH);

  for (i=0; i < 8; i++)
      patGray[i] = (0x55 << (i & 1));

  /* Create a gray brush to be used with GrayString */
  hbmGray = CreateBitmap(8, 8, 1, 1, (LPSTR)patGray);
  hbrGray = CreatePatternBrush(hbmGray);
  DeleteObject(hbmGray);

  SetObjectOwner(hbrGray, hInstanceWin);
  MakeObjectPrivate(hbrGray, TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_InitSysMetrics() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_InitSysMetrics(void)

{
  rgwSysMet[SM_CXSCREEN]      = cxScreen;
  rgwSysMet[SM_CYSCREEN]      = cyScreen;
  rgwSysMet[SM_CXVSCROLL]     = oemInfo.bmUpArrow.cx;
  rgwSysMet[SM_CYHSCROLL]     = oemInfo.bmLfArrow.cy;
  rgwSysMet[SM_CYCAPTION]     = cyCaption;
  rgwSysMet[SM_CXBORDER]      = cxBorder;
  rgwSysMet[SM_CYBORDER]      = cyBorder;
  rgwSysMet[SM_CXDLGFRAME]    = cxBorder * CLDLGFRAME;
  rgwSysMet[SM_CYDLGFRAME]    = cyBorder * CLDLGFRAME;
  rgwSysMet[SM_CYVTHUMB]      = oemInfo.cybmpVThumb;
  rgwSysMet[SM_CXHTHUMB]      = oemInfo.cxbmpHThumb;
  rgwSysMet[SM_CXICON]	      = oemInfo.cxIcon;
  rgwSysMet[SM_CYICON]	      = oemInfo.cyIcon;
  rgwSysMet[SM_CXCURSOR]      = oemInfo.cxCursor;
  rgwSysMet[SM_CYCURSOR]      = oemInfo.cyCursor;

  /* Make menu bar height same as caption height so the system/restore etc.
   * bitmaps fit properly when put into the menu bar. 
   */
  if (oemInfo.bmFull.cy > cySysFontChar)
      rgwSysMet[SM_CYMENU]    = oemInfo.bmFull.cy;
  else
      rgwSysMet[SM_CYMENU]    = cySysFontChar + cySysFontExternLeading + 1;

  rgwSysMet[SM_CXFULLSCREEN]  = rcScreen.right;
  rgwSysMet[SM_CYFULLSCREEN]  = rcScreen.bottom - cyCaption;
  rgwSysMet[SM_CYKANJIWINDOW] = oemInfo.cSKanji;
  rgwSysMet[SM_CYVSCROLL]     = oemInfo.bmUpArrow.cy;
  rgwSysMet[SM_CXHSCROLL]     = oemInfo.bmLfArrow.cx;

#ifdef DEBUG
  rgwSysMet[SM_DEBUG]	      = TRUE;
#else
  rgwSysMet[SM_DEBUG]	      = FALSE;
#endif

#ifdef DBCS
  /* Set sys metric if we are DBCS enabled. 
   */
  rgwSysMet[SM_DBCSENABLED]   = TRUE;
#endif

  rgwSysMet[SM_SWAPBUTTON]    = fSwapButtons;

  rgwSysMet[SM_CXSIZE]	      = oemInfo.bmFull.cx;
  rgwSysMet[SM_CYSIZE]	      = oemInfo.bmFull.cy;



  InitBorderSysMetrics();
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterMenus() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterMenus(void)

{
  WNDCLASS wndcls;

  wndcls.style	         = CS_SAVEBITS;
  wndcls.lpfnWndProc	 = MenuWindowProc;
  wndcls.cbClsExtra      = 0;
  wndcls.cbWndExtra	 = CBMENUEXTRA;
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;
  wndcls.hCursor         = NULL;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;
  wndcls.lpszClassName   = MAKEINTATOM(MENUCLASS);

  atomSysClass[ICLS_MENU] = RegisterClass(&wndcls);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterDlg() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterDlg(void)

{
  WNDCLASS wndcls;

  wndcls.style	         = CS_DBLCLKS | CS_SAVEBITS | CS_BYTEALIGNWINDOW;  
  wndcls.lpfnWndProc     = DefDlgProc;
  wndcls.cbClsExtra      = 0;  
  wndcls.cbWndExtra	 = sizeof(DLG) - sizeof(WND);  
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;  
  wndcls.hCursor	 = hCursNormal;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;  
  wndcls.lpszClassName   = (LPSTR)MAKEINTATOM(DIALOGCLASS);

  atomSysClass[ICLS_DIALOG] = RegisterClass(&wndcls);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterMDIClient() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
void RW_RegisterMDIClient(void)
{
  WNDCLASS wndcls;
  char     szClass[10];

  LoadString(hInstanceWin,STR_MDICLASS,szClass,sizeof(szClass));

  wndcls.style		 = 0;
  wndcls.lpfnWndProc	 = MDIClientWndProc;
  wndcls.cbClsExtra      = 0;
  wndcls.cbWndExtra	 = sizeof(MDIWND) - sizeof(WND);
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;
  wndcls.hCursor         = hCursNormal;
  wndcls.hbrBackground   = (HBRUSH)(COLOR_APPWORKSPACE+1);
  wndcls.lpszMenuName    = NULL;  
  wndcls.lpszClassName   = szClass;

  atomSysClass[ICLS_MDICLIENT] = RegisterClass((LPWNDCLASS)&wndcls);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterButton() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterButton(void)

{
  WNDCLASS wndcls;
  char     szButton[10];

  LoadString(hInstanceWin, STR_BUTTONCLASS, szButton, sizeof(szButton));

  wndcls.style		 = CS_DBLCLKS | CS_PARENTDC | CS_HREDRAW | CS_VREDRAW;
  wndcls.lpfnWndProc     = ButtonWndProc;
  wndcls.cbClsExtra      = 0;  
  wndcls.cbWndExtra	 = CBBUTTONEXTRA;
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;
  wndcls.hCursor         = hCursNormal;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;
  wndcls.lpszClassName   = (LPSTR)szButton;

  atomSysClass[ICLS_BUTTON] = RegisterClass(&wndcls);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterStatic() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterStatic(void)

{
  WNDCLASS wndcls;
  char	   szStatic[10];

  LoadString(hInstanceWin, STR_STATICCLASS, szStatic, sizeof(szStatic));

  wndcls.style	         = CS_PARENTDC;
  wndcls.lpfnWndProc     = StaticWndProc;  
  wndcls.cbClsExtra      = 0;
  wndcls.cbWndExtra	 = CBSTATICEXTRA;
  wndcls.hInstance	 = hInstanceWin;  
  wndcls.hIcon           = NULL;  
  wndcls.hCursor	 = hCursNormal;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;  
  wndcls.lpszClassName   = (LPSTR)szStatic;

  atomSysClass[ICLS_STATIC] = RegisterClass(&wndcls);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterEdit() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterEdit(void)

{
  WNDCLASS wndcls;
  char	   szEdit[10];

  LoadString(hInstanceWin, STR_EDITCLASS, szEdit, sizeof(szEdit));

  wndcls.style		 = CS_DBLCLKS | CS_PARENTDC;
  wndcls.lpfnWndProc	 = EditWndProc;
  wndcls.cbClsExtra      = 0;
  wndcls.cbWndExtra	 = CBEDITEXTRA;  
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;
  wndcls.hCursor         = hCursIBeam;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;
  wndcls.lpszClassName   = (LPSTR)szEdit;  
  
  atomSysClass[ICLS_EDIT] = RegisterClass(&wndcls);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterLBoxCtl() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterLBoxCtl(void)

{
  WNDCLASS wndcls;
  char	   szListBox[10];

  LoadString(hInstanceWin, STR_LISTBOXCLASS, szListBox, sizeof(szListBox));

  wndcls.style	         = CS_DBLCLKS|CS_PARENTDC;
  wndcls.lpfnWndProc     = LBoxCtlWndProc;
  wndcls.cbClsExtra      = 0;
  wndcls.cbWndExtra	 = sizeof(HANDLE);
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;
  wndcls.hCursor	 = hCursNormal;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;
  wndcls.lpszClassName   = (LPSTR)szListBox;

  atomSysClass[ICLS_LISTBOX] = RegisterClass(&wndcls);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterSB() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterSB(void)

{
  WNDCLASS wndcls;
  char	   szScrollBar[10];

  LoadString(hInstanceWin, STR_SCROLLBARCLASS, szScrollBar, sizeof(szScrollBar));

  sbiVert.cpxThumb = oemInfo.cybmpVThumb;
  sbiHorz.cpxThumb = oemInfo.cxbmpHThumb;
  sbiVert.cpxArrow = oemInfo.bmUpArrow.cy;
  sbiHorz.cpxArrow = oemInfo.bmRgArrow.cx;
  sbiVert.cxBorder = sbiHorz.cyBorder = cxBorder;
  sbiVert.cyBorder = sbiHorz.cxBorder = cyBorder;

  wndcls.style	         = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS | CS_PARENTDC;
  wndcls.lpfnWndProc	 = (WNDPROC)SBWndProc;
  wndcls.cbClsExtra      = 0;
  wndcls.cbWndExtra	 = sizeof(SB) - sizeof(WND);
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;
  wndcls.hCursor	 = hCursNormal;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;
  wndcls.lpszClassName   = (LPSTR)szScrollBar;

  atomSysClass[ICLS_SCROLLBAR] = RegisterClass(&wndcls);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterComboLBoxCtl() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterComboLBoxCtl(void)
/* effects: Special internal class which is a listbox with the save bits style
 * for use with combo boxes. 
 */
{
  WNDCLASS wndcls;
  char	   szComboListBox[10];

  LoadString(hInstanceWin, STR_COMBOLISTBOXCLASS, szComboListBox, 10);

  wndcls.style		 = CS_DBLCLKS|CS_SAVEBITS;
  wndcls.lpfnWndProc     = LBoxCtlWndProc;
  wndcls.cbClsExtra      = 0;
  wndcls.cbWndExtra	 = sizeof(HANDLE);
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;
  wndcls.hCursor	 = hCursNormal;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;
  wndcls.lpszClassName   = (LPSTR)szComboListBox;

  atomSysClass[ICLS_COMBOLISTBOX] = RegisterClass((LPWNDCLASS)&wndcls);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RW_RegisterCBoxCtl() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void RW_RegisterCBoxCtl(void)

{
  WNDCLASS wndcls;
  char	   szComboBox[10];

  LoadString(hInstanceWin, STR_COMBOBOXCLASS, szComboBox, sizeof(szComboBox));

  wndcls.style	         = CS_DBLCLKS | CS_PARENTDC;
  wndcls.lpfnWndProc     = ComboBoxCtlWndProc;
  wndcls.cbClsExtra      = 0;
  wndcls.cbWndExtra	 = sizeof(HANDLE);
  wndcls.hInstance	 = hInstanceWin;
  wndcls.hIcon           = NULL;
  wndcls.hCursor         = hCursNormal;
  wndcls.hbrBackground   = NULL;
  wndcls.lpszMenuName    = NULL;
  wndcls.lpszClassName   = (LPSTR)szComboBox;
  
  atomSysClass[ICLS_COMBOBOX] = RegisterClass(&wndcls);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_RegisterWindows() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_RegisterWindows(void)

{
  RW_RegisterMenus();
  RW_RegisterButton();
  RW_RegisterStatic();
  RW_RegisterDlg();
  RW_RegisterEdit();
  RW_RegisterLBoxCtl();
  RW_RegisterSB();
  RW_RegisterComboLBoxCtl();
  RW_RegisterCBoxCtl();
  RW_RegisterMDIClient();
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_MouseInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_MouseInit(void)

{
  x_mickey_rate = cursInfo.csXRate;
  y_mickey_rate = cursInfo.csYRate;

  ClipCursor((LPRECT)NULL);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_InitWndMgr() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_InitWndMgr(HINSTANCE hInst)

{
  register PWNDCLASS pwndcls;

  /* Set up these measurement globals. */
  cxSize = rgwSysMet[SM_CXSIZE];
  cySize = rgwSysMet[SM_CYSIZE];
  cyCaption = rgwSysMet[SM_CYCAPTION];
  cxBorder = rgwSysMet[SM_CXBORDER];
  cyBorder = rgwSysMet[SM_CYBORDER];
  cyHScroll = rgwSysMet[SM_CYHSCROLL];
  cxVScroll = rgwSysMet[SM_CXVSCROLL];

  /* Set User's values for min/max window size/tracking/positions. */
  SetMinMaxInfo();

  /* Register the desktop window class. */
  pwndcls = (PWNDCLASS)UserLocalAlloc(ST_CLASS, LPTR, sizeof(WNDCLASS));

  pwndcls->lpszClassName = (LPSTR)MAKEINTRESOURCE(DESKTOPCLASS);
  pwndcls->hCursor	 = LoadCursor(NULL, IDC_ARROW);
  pwndcls->lpfnWndProc	 = DesktopWndProc;
  pwndcls->hInstance	 = hInst;
  pwndcls->style	 = CS_DBLCLKS;

  pwndcls->hbrBackground = (HBRUSH)(COLOR_BACKGROUND + 1);

  atomSysClass[ICLS_DESKTOP] = RegisterClass((LPWNDCLASS)pwndcls);

  /* Register the Switch popup window class */
  pwndcls->lpszClassName = (LPSTR)MAKEINTATOM(SWITCHWNDCLASS);
  pwndcls->hCursor	 = LoadCursor(NULL, IDC_ARROW);
  pwndcls->lpfnWndProc	 = SwitchWndProc;
  pwndcls->hInstance	 = hInst;
  pwndcls->style	 = CS_VREDRAW | CS_HREDRAW | CS_SAVEBITS;
  pwndcls->hbrBackground = (HBRUSH)(COLOR_BACKGROUND + 1);

  atomSysClass[ICLS_SWITCH] = RegisterClass((LPWNDCLASS)pwndcls);

  /* Register the Title popup window class */
  pwndcls->lpszClassName = (LPSTR)MAKEINTATOM(ICONTITLECLASS);
  pwndcls->hCursor	 = LoadCursor(NULL, IDC_ARROW);
  pwndcls->lpfnWndProc	 = TitleWndProc;
  pwndcls->hInstance	 = hInst;
  pwndcls->style	 = NULL;
  pwndcls->hbrBackground = (HBRUSH)NULL;

  atomSysClass[ICLS_ICONTITLE] = RegisterClass((LPWNDCLASS)pwndcls);

  LocalFree((HANDLE)pwndcls);

  hwndDesktop = CreateWindowEx((DWORD)0,
			     (LPSTR)MAKEINTATOM(DESKTOPCLASS),
			     (LPSTR)NULL,
			     (WS_POPUP | WS_CLIPCHILDREN),
			     0, 0, cxScreen, cyScreen,
			     NULL, NULL, hInst, (LPSTR)NULL);

  hwndSwitch = CreateWindowEx((DWORD)0,
			    (LPSTR)MAKEINTATOM(SWITCHWNDCLASS),
			    (LPSTR)NULL,
			    WS_POPUP | WS_DISABLED,
			    0, 0, 10, 10,
			    NULL, NULL, hInst, (LPSTR)NULL);

  /* Make the switch window a topmost window because it looks much better that
   * way and it is needed so that we can alt-tab to topmost windows...  
   */
  SetWindowPos(hwndSwitch, HWND_TOPMOST, 0,0,0,0,
               SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOMOVE | SWP_NOREDRAW);

  hwndRealPopup = CreateWindowEx((DWORD)0,
			       MAKEINTATOM(MENUCLASS),
			       (LPSTR)NULL,
                               WS_POPUP,
			       0, 0, 100, 100,
			       NULL, NULL, hInstanceWin, (LPSTR)NULL);

  /* Is there a desktop pattern, or bitmap name in WIN.INI? 
   */
  SetDeskPattern((LPSTR)-1);
  /* Pass in -1 so that the wallpaper is read from win.ini settings. 
   */
  SetDeskWallpaper((LPSTR)-1);

  /* Initialize the system colors before we show the desktop window. */
  SendMessage(hwndDesktop, WM_SYSCOLORCHANGE, 0, 0L);

  SetWF(hwndDesktop, WFVISIBLE);

  // Now that the desktop window has been created and made visible,
  // invalidate all the DCs in the cache.
  //
  InvalidateDCCache(hwndDesktop, 0);

  InvalidateRect(hwndDesktop,(LPRECT)NULL, TRUE);
  UpdateWindow(hwndDesktop);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_LoadFonts() -							    */
/*									    */
/*--------------------------------------------------------------------------*/


void LW_LoadFonts(void)

{
  register PSTR pchKeys;
  register PSTR pchSrch;
  LPSTR		lpchT;
  int		cchBuf;
  int		cchReal;
  char		filename[FILENAME_LEN];
  BOOL		fDone;
  char		szFonts[20];
  static char CODESEG  szInitFonts[] = "Fonts";

  UserDiagOutput(UDO_INIT, szInitFonts);

  LoadString(hInstanceWin, STR_FONTS, szFonts, sizeof(szFonts));

  fDone = FALSE;
  cchBuf = 300;

  while (!fDone)
    {
      pchKeys = (PSTR)UserLocalAlloc(ST_STRING, LPTR, cchBuf);

      cchReal = GetProfileString(szFonts,
				 NULL,
				 szNullString,
				 pchKeys, 
                                 cchBuf);

      /* See if the string fit into the buffer. */
      if (cchReal < cchBuf-2)
	  fDone = TRUE;
      else
	{
	  LocalFree((HANDLE)pchKeys);
	  cchBuf += 100;
	}
    }

  /* Now we have all the key names in pchKeys. */
  if (cchReal != 0)
    {
      pchSrch = pchKeys;
      do
	{
	  if (GetProfileString(szFonts, pchSrch,
			       szNullString,  filename, 
                               sizeof(filename) - 5))
	    {
	      /* If no extension, append ".FON" */
	      for (lpchT=(LPSTR)filename; *lpchT != '.'; lpchT++)
		{
		  if (*lpchT == 0)
		    {
		      *lpchT++ = '.';
		      *lpchT++ = 'F';
		      *lpchT++ = 'O';
		      *lpchT++ = 'N';
		      *lpchT   =  NULL;
		      break;
		    }
		}

	      AddFontResource((LPSTR)filename);
	    }

	  /* Skip to the next key. */
	  while (*pchSrch++);

	} while (pchSrch < pchKeys + cchReal);
    }

  LocalFree((HANDLE)pchKeys);

  UserDiagOutput(UDO_INITDONE, szInitFonts);
}


#ifdef JAPAN
/*--------------------------------------------------------------------------*/
/*									    */
/*  KKCreateIconFont() - Creates a font icon title.			    */
/*									    */
/*  Font facename/size/boldness information taken from win.ini. 	    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL KKCreateEnumFont(lpLF, lpTM, nFT, lpData)
LPLOGFONT lpLF;
LPTEXTMETRIC lpTM;
short nFT;
LPSTR lpData;
{
    LPLOGFONT lpLogFont = (LPLOGFONT)lpData;
    lpLogFont->lfCharSet = lpLF->lfCharSet;
    return 0;
}

HANDLE KKCreateIconFont()
{
    char szDesktop[16];
    char szIconEtc[32];
    LOGFONT logFont;
    int fontheight;
    int style;
    HANDLE hFont;

    // Get Application name for desktop. Usually "Desktop"
    LoadString(hInstanceWin, STR_DESKTOP, szDesktop, sizeof(szDesktop));

    LFillStruct((LPSTR)&logFont, sizeof(LOGFONT),0);

    // Get facename from WIN.INI - If no facename defined, back to caller
    // with NULL - no font created.

    // Usually, keyname is "IconTitleFaceName"
    LoadString(hInstanceWin,STR_ICONTITLEFACENAME,szIconEtc,sizeof(szIconEtc));
    GetProfileString(szDesktop,szIconEtc,"!@#",(LPSTR)logFont.lfFaceName,
				LF_FACESIZE);
    if (!lstrcmp((LPSTR)logFont.lfFaceName,"!@#"))
	return NULL;  // no keyname defined - return as no font created

    // Get size from WIN.INI - default size is 8 points. This is according
    // to Windows 3.1 specification.
    LoadString(hInstanceWin,STR_ICONTITLESIZE, szIconEtc, sizeof(szIconEtc));
    fontheight = GetProfileInt(szDesktop,szIconEtc,8); // get Point size
    // convert point size to physical pixel units
    logFont.lfHeight = -MultDiv(fontheight, oemInfo.cyPixelsPerInch, 72);

    // Get Bold info from WIN.INI - default is No Bold.
    LoadString(hInstanceWin,STR_ICONTITLESTYLE, szIconEtc, sizeof(szIconEtc));
    style = GetProfileInt(szDesktop, szIconEtc, 0);
    // make font weight
    logFont.lfWeight = (style & 1) ? FW_BOLD : FW_NORMAL;

    // get CHARSET priot to create the font
    EnumFonts(hdcBits, (LPSTR)logFont.lfFaceName, KKCreateEnumFont, (LPSTR)&logFont);

    logFont.lfOutPrecision = OUT_DEFAULT_PRECIS;
    logFont.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    logFont.lfQuality = DEFAULT_QUALITY;

    if ((hFont = CreateFontIndirect(&logFont)) == NULL)
	return NULL;

    return hFont;
}
#endif //JAPAN


/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_OnBoardBitmapInit() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void LW_DisplayDriverInit(void)

{
  register HDC	 hdc;

  /* Get the screen DC. */
  hdc = GetScreenDC();

  /* If the Display device is capable of saving bits, save the ProcInstance of
   * the routine which does it.  HACK: The driver routine which saves bits has
   * an ordinal number of 92.  
   */
  if (fOnBoardBitmap = GetDeviceCaps(hdc, RASTERCAPS) & 0x040)
      (FARPROC)lpSaveBitmap = GetProcAddress(hInstanceDisplay, MAKEINTATOM(92));

  InternalReleaseDC(hdc);


  /* Second Hack!  The display driver can call RepaintScreen() when switched
   * back from a full screen old app.  This call is made at interrupt level.
   * For 3.0 there is an entry point in the display driver to disable/enable
   * this call since calling while inside EndDeferWindowPos can really screw
   * things up.  When calling to enable, any request to repaint the screen
   * will happen then.  
   */
  (FARPROC)lpDisplayCriticalSection = GetProcAddress(hInstanceDisplay,
                                            MAKEINTATOM(500));
}


BOOL FAR PASCAL LW_DesktopIconInit(LPLOGFONT lplf)
/* Initializes stuff dealing with icons on the desktop. If lplf is NULL, we do
 * a first time, default initialization.  Otherwise, lplf is a pointer to the
 * logfont we will use for getting the icon title font.
 */
{
  int		fontheight;
  char		szDesktop[16];
  char		szIconGrid[35];
  DWORD 	dwExtent;
  int           cyCharTitle;
  int           style;
  LOGFONT       logFont;
  HFONT         hFont;
  HFONT         hIconTitleFontLocal;

  LoadString(hInstanceWin,STR_DESKTOP,szDesktop,sizeof(szDesktop));

  /* Find out what font to use for icon titles. 
   */
  if (lplf)
      LCopyStruct(lplf, &iconTitleLogFont, sizeof(LOGFONT));
  else
      LFillStruct(&iconTitleLogFont, sizeof(LOGFONT), 0);

  if (!lplf)
    {
      /* Get default face name. MS Sans Serif is the default.
       */
      LoadString(hInstanceWin,STR_ICONTITLEFACENAME,szIconGrid, sizeof(szIconGrid));
      GetProfileString(szDesktop, szIconGrid,
		       "MS Sans Serif",
		       (LPSTR)&iconTitleLogFont.lfFaceName,
		       LF_FACESIZE);
      /* Get default size.
       */
      LoadString(hInstanceWin,STR_ICONTITLESIZE, szIconGrid, sizeof(szIconGrid));
      fontheight = GetProfileInt(szDesktop, szIconGrid, 8);
      iconTitleLogFont.lfHeight = -MultDiv(fontheight, oemInfo.cyPixelsPerInch, 72);
      LoadString(hInstanceWin,STR_ICONTITLESTYLE,szIconGrid, sizeof(szIconGrid));
      /* Get bold or not style 
       */
      style = GetProfileInt(szDesktop, szIconGrid, 0);

      if (style & 1)
	  iconTitleLogFont.lfWeight = FW_BOLD;
      else
	  iconTitleLogFont.lfWeight = FW_NORMAL;
    }

  iconTitleLogFont.lfCharSet = ANSI_CHARSET;
  iconTitleLogFont.lfOutPrecision = OUT_DEFAULT_PRECIS;
  iconTitleLogFont.lfClipPrecision = CLIP_DEFAULT_PRECIS;
  logFont.lfQuality = DEFAULT_QUALITY;

  hIconTitleFontLocal = CreateFontIndirect(&iconTitleLogFont);

  if (hIconTitleFontLocal)
    {
      GetObject(hIconTitleFontLocal, sizeof(LOGFONT), &logFont);
      if (logFont.lfHeight != iconTitleLogFont.lfHeight ||
	  lstrcmpi((LPSTR)(logFont.lfFaceName), 
		  (LPSTR)iconTitleLogFont.lfFaceName))
	{
	  /* Couldn't find a font with the height or facename that we wanted
	   * so use the system font instead. 
	   */
	  DeleteObject(hIconTitleFontLocal);
	  goto NoIconFont;
	}
      SetObjectOwner(hIconTitleFontLocal, hInstanceWin);
    }

#ifdef JAPAN
  /* Now user can use desired font for Icon title string. This is compatible
   * with win 3.1 (as of 3/11/91)
   */
  {
  hIconTitleFontLocal = KKCreateIconFont();
  }
#endif

  if (!hIconTitleFontLocal)
    {
NoIconFont:
      if (lplf)
          /* Tell the app we couldn't get the font requested and don't change
	   * the current one. 
	   */
          return(FALSE);

      /* Use the system font 
       */
      hIconTitleFontLocal = hFontSys;
      GetObject(hIconTitleFontLocal, sizeof(LOGFONT), &iconTitleLogFont);
    }

  hFont = SelectObject(hdcBits, hIconTitleFontLocal);
  dwExtent = GetTextExtent(hdcBits, szOneChar, 1);
  if (hFont)
      SelectObject(hdcBits, hFont);

  cyCharTitle = HIWORD(dwExtent);

  if (lplf)
    {
      /* Delete old font, switch fonts to the newly requested one and return
       * success.
       */
      if (hIconTitleFont)
          DeleteObject(hIconTitleFont);
      hIconTitleFont = hIconTitleFontLocal;
      return(TRUE);
    }

  hIconTitleFont = hIconTitleFontLocal;

  /* default icon spacing.  The target is 75 pixels on a VGA.  Also will get
   * 75 on CGA, Herc, EGA.  8514 will be 93 pixels 
   */
  rgwSysMet[SM_CXICONSPACING] = (GetDeviceCaps(hdcBits, LOGPIXELSX) * 75) / 96;

  cxHalfIcon = rgwSysMet[SM_CXICON] >> 1;
  cyHalfIcon = rgwSysMet[SM_CYICON] >> 1;
  rgwSysMet[SM_CYICONSPACING] = cyCharTitle + (cyBorder << 1) + 
                                rgptMinMax[0].y + rgwSysMet[SM_CYICON]/4;


  if (LoadString(hInstanceWin,STR_ICONTITLEWRAP,
		 szIconGrid,sizeof(szIconGrid)))
      fIconTitleWrap = GetProfileInt(szDesktop,szIconGrid,1);

  if (LoadString(hInstanceWin,STR_ICONHORZSPACING,
		 szIconGrid,sizeof(szIconGrid)))
      rgwSysMet[SM_CXICONSPACING] = GetProfileInt(szDesktop,szIconGrid,
					      rgwSysMet[SM_CXICONSPACING]);

  /* make sure its reasonable
   */
  if (rgwSysMet[SM_CXICONSPACING] < rgwSysMet[SM_CXICON])
      rgwSysMet[SM_CXICONSPACING] = rgwSysMet[SM_CXICON];

  if (fIconTitleWrap)
      /* If we are doing icon title wrapping, assume a default of three
       * lines for icon titles. 
       */
      rgwSysMet[SM_CYICONSPACING] = cyCharTitle*2 + (cyBorder << 1) + 
			       rgptMinMax[0].y + rgwSysMet[SM_CYICON]/4;

  if (LoadString(hInstanceWin,STR_ICONVERTSPACING,
		 szIconGrid,sizeof(szIconGrid)))
      rgwSysMet[SM_CYICONSPACING] = GetProfileInt(szDesktop,szIconGrid,
					      rgwSysMet[SM_CYICONSPACING]);

  if (rgwSysMet[SM_CYICONSPACING] < rgwSysMet[SM_CYICON])
      rgwSysMet[SM_CYICONSPACING] = rgwSysMet[SM_CYICON];


  return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_DrawIconInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
void LW_DrawIconInit(void)
/* effects: Initializes some bitmaps for icons. These are used by drawicon so
 * that we don't have to create bitmaps all the time.  This will prevent black
 * icons in low memory conditions and it will speed up icon drawing.  This
 * will also help apps which are heavily depenent on icons. 
 */
{
  HDC hdc;

  /* Create a monochrome bitmap for the and-mask and for monochrome icons's
   * xor mask. 
   */
  hbmDrawIconMono =
     CreateBitmap(rgwSysMet[SM_CXICON],rgwSysMet[SM_CYICON], 1,1, NULL);
 
  hdc = GetScreenDC();

  hbmDrawIconColor = CreateCompatibleBitmap(hdc, 
	                                    rgwSysMet[SM_CXICON],
					    rgwSysMet[SM_CYICON]);
  InternalReleaseDC(hdc);

  SetObjectOwner(hbmDrawIconMono,  hInstanceWin);
  SetObjectOwner(hbmDrawIconColor, hInstanceWin);
}


/*----------------------------------------------------------------------*/
/*									*/
/*  LW_ReloadLangDriver							*/
/*									*/
/*	Given a lang driver file name, this function frees the existing */
/*	language library, if any, and loads the new one			*/
/*									*/
/*	if lpLangDriver is NULL, then the built-in US driver usage is   */
/*	assumed, so, no lang driver is loaded.				*/
/*									*/
/*----------------------------------------------------------------------*/

BOOL FAR PASCAL LW_ReloadLangDriver(LPSTR lpLangDriver)

{
    char szFileName[130];
    BOOL fLangDriverExists;

    /* Check if already a language driver is loaded */
    if ((fLangDriverExists = (BOOL)hLangDrv))
      {
        GetModuleFileName(hLangDrv, szFileName, sizeof(szFileName));
	FreeLibrary(hLangDrv);
	hLangDrv = NULL;
      }

    /* Check if a new driver is to be loaded. Use english if NULL. 
     */
    if (!lpLangDriver || !*lpLangDriver)
	return(TRUE);

    /* Load the new library */
    if ((WORD)(hLangDrv = LoadLibrary((LPSTR)lpLangDriver)) >= 32)
      {
	if (!((FARPROC)fpLangProc = GetProcAddress(hLangDrv, MAKEINTRESOURCE(ORD_LANGDRIVER))))
	  {
	    FreeLibrary(hLangDrv);
	    hLangDrv = NULL;
	  }
        else
            return(TRUE);
      }
    else
      {
	hLangDrv = NULL;
      }

    if (fLangDriverExists)
      {
        /* Ack! We couldn't load the specified driver. Try to reload the
	 * original driver. 
	 */
	if ((WORD)(hLangDrv = LoadLibrary(szFileName)) >= 32)
          {
	    if (!((FARPROC)fpLangProc = GetProcAddress(hLangDrv, MAKEINTRESOURCE(ORD_LANGDRIVER))))
	      {
	        FreeLibrary(hLangDrv);
	        hLangDrv = NULL;
              }
          }
        else
             hLangDrv = NULL;
      }

    return(FALSE);
}
    

/*----------------------------------------------------------------------*/
/*									*/
/*  LW_LoadLangDriver()							*/
/*									*/
/*	This loads the language driver mentioned in the [boot] section  */
/*	of the WIN.INI file and stores the module handle of the driver  */
/*	and the proc address of the entry point in the driver		*/
/*									*/
/*----------------------------------------------------------------------*/

void LW_LoadLangDriver(void)

{
    char    szBoot[10];
    char    szLangDriver[20];
    char    szDriverName[FILENAME_LEN];
    char    szSystemINI[20];
    char static CODESEG szDiagLang[] = "Lang Driver";

    UserDiagOutput(UDO_INIT, szDiagLang);

    /* Load the strings "boot", "Lang Driver" from the resources */
    LoadString(hInstanceWin, STR_BOOT, szBoot, sizeof(szBoot));
    LoadString(hInstanceWin, STR_LANGDRIVER, 
               szLangDriver, sizeof(szLangDriver));
    LoadString(hInstanceWin, STR_SYSTEMINI, 
               szSystemINI,  sizeof(szSystemINI));

    /* Load the language driver name from WIN.INI */
    if (GetPrivateProfileString(szBoot, 
                                szLangDriver,
                                szNullString,
		 	        szDriverName, FILENAME_LEN - 1, 
			        szSystemINI))
      {
	LW_ReloadLangDriver((LPSTR)szDriverName);
      }

    UserDiagOutput(UDO_INITDONE, szDiagLang);
}


/*----------------------------------------------------------------------*/
/*									*/
/*  LW_LoadTaskmanAndScreenSaver()					*/
/*                                                                      */
/*  Load the strings we will be using for taskman and ScreenSaver.	*/
/*									*/
/*----------------------------------------------------------------------*/

void LW_LoadTaskmanAndScreenSaver(void)

{
    char    szBoot[10];
    char    szTaskman[13];
    char    szSystemINI[20];

    /* Load the strings "boot", "Taskman.exe" from the resources */
    LoadString(hInstanceWin, STR_BOOT, szBoot, sizeof(szBoot));
    LoadString(hInstanceWin, STR_TASKMAN, szTaskman, sizeof(szTaskman));
    LoadString(hInstanceWin, STR_SYSTEMINI, szSystemINI, sizeof(szSystemINI));

    pTaskManName = (PSTR)UserLocalAlloc(ST_STRING,  LPTR, FILENAME_LEN);
    /* Load the taskman.exe name from SYSTEM.INI */
    GetPrivateProfileString(szBoot, szTaskman, szTaskman,
			    pTaskManName, FILENAME_LEN,
			    szSystemINI);
    /* Shrink it down to the size of the text.
     */
    LocalReAlloc((HANDLE)pTaskManName, lstrlen(pTaskManName)+1, 0);

    /* Load the screen saver timeout variable name. */
    iScreenSaveTimeOut = UT_GetIntFromProfile(STR_SCREENSAVETIMEOUT, 0);

    /* Load the is screen saver active variable name and turn on/off
     * screensaver. 
     */
    if (!UT_GetIntFromProfile(STR_SCREENSAVEACTIVE, 0))
      {
        if (iScreenSaveTimeOut>0)
            iScreenSaveTimeOut = -iScreenSaveTimeOut;
      }
}

/*----------------------------------------------------------------------*/
/*									*/
/*  LW_LoadSomeStrings                                                  */
/*      This function loads a bunch of strings from the string table    */
/*      into DS or INTDS.  This is done to keep all localizable strings */
/*      in the .RC file.                                                */
/*									*/
/*----------------------------------------------------------------------*/

void LW_LoadSomeStrings(void)

{
    LoadString(hInstanceWin, STR_SYSERR,   szSysError, 20);
    LoadString(hInstanceWin, STR_DIVBYZERO,szDivZero,  50);
    LoadString(hInstanceWin, STR_UNTITLED, szUNTITLED, 15);
    LoadString(hInstanceWin, STR_ERROR,    szERROR,    10);
    LoadString(hInstanceWin, STR_OK,       szOK,       10);
    LoadString(hInstanceWin, STR_CANCEL,   szCANCEL,   15);
#ifndef DBCS
    LoadString(hInstanceWin, STR_ABORT,    szABORT,    15);
    LoadString(hInstanceWin, STR_RETRY,    szRETRY,    15);
    LoadString(hInstanceWin, STR_IGNORE,   szIGNORE,   15);
    LoadString(hInstanceWin, STR_YES,      szYYES,     10);
    LoadString(hInstanceWin, STR_NO,       szNO,       10);
    LoadString(hInstanceWin, STR_CLOSE,    szCLOSE,    15);
#else
    /* DBCS translations require more room */
    LoadString(hInstanceWin, STR_ABORT,    szABORT,    20);
    LoadString(hInstanceWin, STR_RETRY,    szRETRY,    20);
    LoadString(hInstanceWin, STR_IGNORE,   szIGNORE,   20);
    LoadString(hInstanceWin, STR_YES,	   szYYES,     20);
    LoadString(hInstanceWin, STR_NO,	   szNO,       20);
    LoadString(hInstanceWin, STR_CLOSE,    szCLOSE,    20);
#endif


    /* rgAccel[0] and rgAccel[1] are already zero; Read in other values */
    LoadString(hInstanceWin, STR_ACCELERATORS, (LPSTR)&rgAccel[2], 7);
    LoadString(hInstanceWin, STR_AM,       szAM,       10);
    LoadString(hInstanceWin, STR_PM,       szPM,       10);

#ifdef JAPAN
    /* Loads Japanese word breaking characters - see user.rc for more info */
    LoadString(hInstanceWin, STR_JWORDBREAK, (LPSTR)szJWordBreak, 64);

    /* Accelerator fixup. Katakana key mapping is hardware dependant.
     * (ex. Fujitsu oya-yubi shift keyboard) So we get correct virtual
     * key from keyboard driver. - yukini
     */
    {
    int i;
    extern char rgAccelJapan[]; // in WMSYSERR.C
    for (i = 2; i <= 6; i++)
       rgAccelJapan[i] = (BYTE)VkKeyScan((BYTE)rgAccelJapan[i]);
    }
#endif
}


#ifdef DBCS_WIFE
/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_LoadWIFE() - Loads Kanji font driver manager module		    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL LW_LoadWIFE()
{
    HINSTANCE hFDM;
    FARPROC lpWifemanInit;

    /* Call initialization routine in WIFEMAN.DLL */
    if( hFDM = GetModuleHandle( "wifeman.dll" ) )
	if( lpWifemanInit = GetProcAddress( hFDM, MAKEINTRESOURCE(151) ))
	    (*lpWifemanInit)();
}
#endif //DBCS_WIFE


#ifdef DBCS_IME
/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_LoadWinnls() - Loads DBCS input method manager module		    */
/*									    */
/*--------------------------------------------------------------------------*/
void NEAR PASCAL LW_LoadWinnls()
{
    char    szBoot[10];
    char    szWinnls[13];
    char    szWinnlsName[FILENAME_LEN];
    char    szSystemINI[20];
    int (FAR PASCAL *lpInquireWinnls)(void);
    int (FAR PASCAL *lpWinnlsSetKeyboardHook)(BOOL);

    /* Load the strings "boot", "winnls.dll" from the resources */
    LoadString(hInstanceWin, STR_BOOT, szBoot, sizeof(szBoot));
    LoadString(hInstanceWin, STR_WINNLS, szWinnls, sizeof(szWinnls));
    LoadString(hInstanceWin, STR_SYSTEMINI, szSystemINI, sizeof(szSystemINI));

    /* Load the winnls.dll name from WIN.INI */
    GetPrivateProfileString(szBoot, szWinnls, szWinnls, szWinnlsName,
	FILENAME_LEN, szSystemINI);

#ifdef TAIWAN
    //
    // The WINNLS.DLL in Chinese Windows 3.0 differs from the other
    // two Far East version in that it spawns the IMEs when InquireWINNLS
    // is called.  That wouldn't work here because USER.EXE is not ready
    // at this point to execute other programs.  So the calling of
    // InquireWINNLS and WINNLSSetKeyboardHook are pushed off into
    // LW_LoadFirstIME, which is called from TMINIT.C.
    //
    if( ( hWinnls = LoadLibrary( szWinnlsName ) ) < 32 )
	hWinnls = 0;
#else
    if ((WORD)(hWinnls = LoadLibrary(szWinnlsName)) >= 32) {
	/* Call InquireWINNLS to initialize WINNLS.DLL */
	lpInquireWinnls = GetProcAddress( hWinnls, MAKEINTRESOURCE(1) );
	(*lpInquireWinnls)();
	/* Call WINNLSSetKeyboardHook to set up keyboard hook */
	lpWinnlsSetKeyboardHook = GetProcAddress( hWinnls, MAKEINTRESOURCE(10) );
	(*lpWinnlsSetKeyboardHook)( TRUE );
    }
#endif
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LW_LoadFirstIME() - Loads initial IME configuration 		    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL LW_LoadFirstIME()
{
    BOOL (FAR PASCAL* lpproc)(HWND, LPIMEPRO);
    IMEPRO imepro;

    if( hWinnls ) {

#ifdef TAIWAN
	/* Call InquireWINNLS in WINNLS.DLL */
        lpproc = GetProcAddress( hWinnls, MAKEINTRESOURCE(1) );
        (*lpproc)();
	/* Call WINNLSSetKeyboardHook in WINNLS.DLL */
        lpproc = GetProcAddress( hWinnls, MAKEINTRESOURCE(10) );
        (*lpproc)( TRUE );
#else
	/* Call IMPGetIME and IMPSetIME in WINNLS.DLL */
	if( lpproc = GetProcAddress( hWinnls, MAKEINTRESOURCE(23) ) )
	    if( (*lpproc)( NULL, (LPIMEPRO)&imepro ) )
		if( lpproc = GetProcAddress( hWinnls, MAKEINTRESOURCE(24) ) )
		    (*lpproc)( NULL, (LPIMEPRO)&imepro );
#endif
    }
}
#endif //DBCS_IME


/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadWindows() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL LoadWindows(HANDLE hInstance)

{
  /* Save User's instance handle and module handle. */
  hInstanceWin = hInstance;
  hModuleWin = GetModuleHandle(MAKEINTATOM(hInstanceWin));

  /* See if Edsun stuff is around. 
   */
  fEdsunChipSet = GetProfileInt("Windows","Edsun",0);

  /* Load some strings */
  LW_LoadSomeStrings();

  /* Get the number of queue entries from WIN.INI. */
  cQEntries = UT_GetIntFromProfile(STR_TYPEAHEAD, (CQENTRIES / 2)) * 2;

  /* Get the default app queue size from WIN.INI. */
  defQueueSize = UT_GetIntFromProfile(STR_QSIZE, 8);

  /* Create an app queue for use during initialization. */
  CreateQueue(defQueueSize);

  /* Get the border width from WIN.INI. */
  clBorder = UT_GetIntFromProfile(STR_BORDER, 3);
  if (clBorder < 1)
      clBorder = 1;
  else if (clBorder > 50)
      clBorder = 50;

  /* Initialize User in a specific order. */
  /* Initialize the mouse and keyboard drivers first. */
  LW_DriversInit();

  LW_DCInit();

  LW_BrushInit();

  LW_OEMDependentInit();

  LW_OEMCursorInit();

  InitSizeBorderDimensions();

  LW_LoadResources();

  /* Initialize the focus. */
  hwndFocus = NULL;

  /* Initialize the SysMetrics array. */
  LW_InitSysMetrics();

  /* Register all internal window classes. */
  LW_RegisterWindows();

  /* Allocate space for ToAscii state info (plus some breathing room). */
  pState = (BYTE *)UserLocalAlloc(ST_STRING, LPTR, keybdInfo.stateSize + 16);

  /* Initialize the input devices. */
  LW_MouseInit();
  EnableInput();

  /* Move the cursor to the middle of the screen and set it to be the hour
   * glass. 
   */
  SetCursorPos(rcScreen.right / 2, rcScreen.bottom / 2);
  SetCursor(LoadCursor(NULL, IDC_WAIT));
  /* SetCursor(hCursNormal); */

  /* Initialize the Window Manager. */
  LW_InitWndMgr(hInstance);

  /* Now, GlobalWire USER's bitmaps to keep them out of the way. */
  GDIMoveBitmap(resInfo.hbmBits);
  GDIMoveBitmap(resInfoMono.hbmBits);

  /* Select USER's bitmaps into its DCs. */
  SelectObject(hdcBits, resInfo.hbmBits);
  SelectObject(hdcMonoBits, resInfoMono.hbmBits);

  /* Find the length of the biggest MessageBox string */
  wMaxBtnSize = MB_FindLongestString();

  /* Initialize the Atom manager. */
  GlobalInitAtom();

  // Initialize the integer atoms for our magic window properties
  //
  atomCheckpointProp = GlobalAddAtom(CHECKPOINT_PROP_NAME);
  atomBwlProp = GlobalAddAtom(WINDOWLIST_PROP_NAME);

  {
    /* Register private WinHelp message for communicating to WinHelp via
     * WinHelp api. 
     */
    char static CODESEG szWM_WINHELP[] = "WM_WINHELP";
    msgWinHelp = RegisterWindowMessage(szWM_WINHELP);
  }

#define CBMENUHEAPINIT	1048

  // To avoid filling up USER's DS, we set up a separate heap to store the
  // just the menu structures.	LocalInit the heap so that we can use
  // Kernel's local memory functions on the heap.
  //
  hMenuHeap = (HGLOBAL)GlobalAlloc(GMEM_SHARE | GMEM_MOVEABLE | GMEM_ZEROINIT,
	  (LONG)CBMENUHEAPINIT);
  menuBase = (_segment)(WORD)hMenuHeap;

  /* Allocate a heap for menu strings */
  hMenuStringHeap = (HGLOBAL)GlobalAlloc(GMEM_SHARE | GMEM_MOVEABLE | GMEM_ZEROINIT,
	  (LONG)CBMENUHEAPINIT);
  menuStringBase = (_segment)(WORD)hMenuStringHeap;

  // Initialize the local heap.  Reserve room at the beginning of
  // the heap for the menu heap header structure (initialized to 0 by GlobalAlloc)
  //
  LocalInit((WORD)hMenuHeap, sizeof(MENUHEAPHEADER), CBMENUHEAPINIT-1);
  LocalInit((WORD)hMenuStringHeap, sizeof(MENUHEAPHEADER), CBMENUHEAPINIT-1);

  /* Load the default System Menu. We need to load the system menu here, after
   * the atom table is available since menu strings get alloced in the atom
   * ds.  
   */
  hSysMenu = LoadMenu(hInstanceWin, MAKEINTRESOURCE(ID_SYSMENU));

  LW_DisplayDriverInit();

  /* Load the standard fonts. */
  LW_LoadFonts();

  /* Initialize the Icon Parking Lot. */
  LW_DesktopIconInit(NULL);

  /* Initialize empty bitmaps for use by DrawIcon() */
  LW_DrawIconInit();
  
  LW_LoadLangDriver();

  LW_LoadTaskmanAndScreenSaver();

#ifdef FASTFRAME
  /* Try to create the Bitmaps required for Fast Frame drawing 
   */
  fFastFrame = RecreateFrameBitmaps();
#endif  /* FASTFRAME */

#ifdef DBCS_IME
  /* Load the DBCS input method manager
   */
  LW_LoadWinnls();
  InitIME();
#endif

  return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  MB_FindLongestString() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD  FAR  PASCAL MB_FindLongestString()

{
    int	   i;
    int    iMaxLen = 0;
    int    iNewMaxLen;
    PSTR   *pszCurStr;
    PSTR   szMaxStr;
    HDC	   hdc;
    WORD   wRetVal;
    extern PSTR FAR AllMBbtnStrings[MAX_MB_STRINGS];	// in segment _FFFE

    hdc = (HDC)GetScreenDC();

    for(i = 0, pszCurStr = AllMBbtnStrings; i < MAX_SEB_STYLES; i++, pszCurStr++)
    {
	if((iNewMaxLen = lstrlen((LPSTR)*pszCurStr)) > iMaxLen)
	{
	   iMaxLen = iNewMaxLen;
	   szMaxStr = *pszCurStr;
	}
    }

    /* Find the longest string */
    
    wRetVal = ((WORD)PSMGetTextExtent(hdc, (LPSTR)szMaxStr, lstrlen((LPSTR)szMaxStr))
	   + ((int)PSGetTextExtent(hdc, (LPSTR)szOneChar, 1) << 1));

    InternalReleaseDC(hdc);

    return(wRetVal);
}
