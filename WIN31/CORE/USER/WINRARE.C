/****************************************************************************/
/*									    */
/*  WINRARE.C -								    */
/*									    */
/*	Rarely Used Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"
#include "woahack.h"


BOOL FAR PASCAL LW_DesktopIconInit(LPLOGFONT);
#ifdef PRELOADFONT
BOOL GetValue(LPSTR FAR *, LPBYTE, int);
int  GetFont(LPLOGFONT, int);
int FAR PreLoadFont(int);
#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  RecursiveRecalc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void RecursiveRecalc(HWND hwndTop, int dx, int dy)

{
  register HWND hwnd;
  RECT		rc;
  RECT		rcParent;
  register CHECKPOINT *pcp;

  for (hwnd=hwndTop; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
      if (TestWF(hwnd, WFSIZEBOX))
	{
	  GetWindowRect(hwnd, &rc);

	  /* Maintain same client area dimensions. */
	  InflateRect(&rc, dx, dy);

	  if (TestWF(hwnd, WFICONIC))
	    {
              if ((dx == 0) && (dy == 0) && TestWF(hwnd, WFVISIBLE))
                {
                  /* Show and hide the icon title because we are changing the
		   * wrapping state.
		   */
                  ShowIconTitle(hwnd, FALSE);
                  ShowIconTitle(hwnd, TRUE);
                }
	      /* Reset checkpointed window location. */
	      pcp = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT, 
                                                  INTERNAL_PROP);
              if (pcp)
	          InflateRect(&pcp->rcNormal, dx, dy);
	    }
	  else
	    {
	      /* Recalc window location and move on screen */
	      /* SetWindowPos() expects child coordinates in parent client
	       * units.
	       */
	      InternalGetClientRect(hwnd->hwndParent, (LPRECT)&rcParent);
	      OffsetRect(&rc, -rcParent.left, -rcParent.top);
	      SetWindowPos(hwnd, NULL, rc.left, rc.top,
			   rc.right-rc.left, rc.bottom-rc.top,
			   SWP_NOZORDER | SWP_NOACTIVATE |
                           SWP_NOCOPYBITS | SWP_NOREDRAW);
	    }
	}

      RecursiveRecalc(hwnd->hwndChild, dx, dy);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RecalcAll() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void RecalcAll(int clBorderOld)

{
  register int dx;
  register int dy;
  int	       dl;

  dl = clBorder - clBorderOld;
  dx = cxBorder * dl;
  dy = cyBorder * dl;

  RecursiveRecalc(hwndDesktop->hwndChild, dx, dy);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  WinOldAppHackoMatic() -					            */
/*									    */
/*--------------------------------------------------------------------------*/
LONG API WinOldAppHackoMatic(LONG flags)
/* effects: This exported procedure is called by 386 winoldapp wheneven it
 * needs some hack in user.  Different flags can be set so that user will do
 * whatever is needed. 
 */
{

   if (flags == WOAHACK_CHECKALTKEYSTATE)
       winOldAppHackoMaticFlags = WOAHACK_CHECKALTKEYSTATE;

   return(0L);
}



BOOL UpdateWinIni(WORD	wSectionStrId,
		  LPSTR lpszSection, 
		  WORD  wKeyNameId,
		  LPSTR lpszValue)
{
  char	szKeyName[40];

  LoadString(hInstanceWin, wSectionStrId, lpszSection, 40);
  LoadString(hInstanceWin, wKeyNameId,    szKeyName, sizeof(szKeyName));
  return(WriteProfileString(lpszSection,  szKeyName, lpszValue));
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  SystemParametersInfo() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/*
 * SPI_GETBEEP:	 wParam is not used. lParam is long pointer to a boolean which
 *		 gets true if beep on, false if beep off.
 *
 * SPI_SETBEEP:	 wParam is a bool which sets beep on (true) or off (false).
 *		 lParam is not used.
 *
 * SPI_GETMOUSE:	 wParam is not used. lParam is long pointer to an integer
 *		 array where rgw[0] gets xMouseThreshold, rgw[1] gets 
 *               yMouseThreshold, and rgw[2] gets MouseSpeed.
 *
 * SPI_SETMOUSE:	 wParam is not used. lParam is long pointer to an integer 
 *               array as described above.  User's values are set to values 
 *               in array.
 *
 * SPI_GETBORDER: wParam is not used. lParam is long pointer to an integer 
 *               which gets the value of clBorder (border multiplier factor).
 *
 * SPI_SETBORDER: wParam is an integer which sets clBorder.  
 *               lParam is not used.
 *
 * SPI_GETKEYBOARDDELAY: wParam is not used. lParam is a long pointer to an int
 *		 which gets the current keyboard repeat delay setting.
 *
 * SPI_SETKEYBOARDDELAY: wParam is the new keyboard delay setting. 
 *		 lParam is not used.
 *
 * SPI_GETKEYBOARDSPEED: wParam is not used.  lParam is a long pointer 
 *		 to an int which gets the current keyboard repeat 
 *		 speed setting.
 *
 * SPI_SETKEYBOARDSPEED: wParam is the new keyboard speed setting. 
 *		 lParam is not used.
 *
 * SPI_KANJIMENU: wParam contains:
 *		     1 - Mouse accelerator
 *		     2 - ASCII accelerator
 *		     3 - Kana accelerator
 *		 lParam is not used.  The wParam value is stored in the global
 *		 KanjiMenuMode for use in accelerator displaying & searching.
 *
 * SPI_LANGDRIVER: wParam is not used.
 *		  lParam contains a LPSTR to the new language driver filename.
 *
 * SPI_ICONHORIZONTALSPACING: wParam is the width in pixels of an icon cell.
 *
 * SPI_ICONVERTICALSPACING: wParam is the height in pixels of an icon cell.
 *
 * SPI_GETSCREENSAVETIMEOUT: wParam is not used
 *                lParam is a pointer to an int which gets the screen saver
 *                    timeout value.
 *
 * SPI_SETSCREENSAVETIMEOUT: wParam is the time in seconds for the system
 *                to be idle before screensaving.
 *
 * SPI_GETSCREENSAVEACTIVE: lParam is a pointer to a BOOL which gets TRUE
 *                if the screensaver is active else gets false.
 *
 * SPI_SETSCREENSAVEACTIVE: if wParam is TRUE, screensaving is activated
 *                else it is deactivated.
 * 
 * SPI_GETGRIDGRANULARITY: wParam is not used; lParam is a long ptr to an
 *		 an integer that receives the current value of grid granulaity.
 *
 * SPI_SETGRIDGRANULARITY: wParam is the new value of grid granularity;
 *		 lParam is not used.
 *
 * SPI_SETDESKWALLPAPER: wParam is not used; lParam is a long ptr to a string
 *		 that holds the name of the bitmap file to be used as the
 *		 desktop wall paper.
 *		
 * SPI_SETDESKPATTERN: If wParam == -1, USER will read the
 *		 "pattern=" from WIN.INI and make it as the current desktop
 *		  pattern; If lParam is NULL, the pattern is set to none.
 *               Otherwise the desktop patter is set to the hex bytes in
 *               pattern string.
 *
 * SPI_GETICONTITLEWRAP: lParam is LPINT which gets 0 if wrapping if off
 *			else gets 1.
 *
 * SPI_SETICONTITLEWRAP: wParam specifies TRUE to turn wrapping on else false
 *
 * SPI_GETMENUDROPALIGNMENT: lParam is LPINT which gets 0 specifies if menus
 *                          drop left aligned else 1 if drop right aligned.
 *
 * SPI_SETMENUDROPALIGNMENT: wParam 0 specifies if menus drop left aligned else
 *                 the drop right aligned.
 *
 * SPI_SETDOUBLECLKWIDTH: wParam specifies the width of the rectangle 
 *                 within which the second click of a double click must fall
 *                 for it to be registered as a double click.
 *
 * SPI_SETDOUBLECLKHEIGHT: wParam specifies the height of the rectangle 
 *                 within which the second click of a double click must fall
 *                 for it to be registered as a double click.
 *
 * SPI_GETICONTITLELOGFONT: lParam is a pointer to a LOGFONT struct which
 *                 gets the logfont for the current icon title font. wParam
 *                 specifies the size of the logfont struct.
 *
 * SPI_SETICONTITLELOGFONT: wParam specifies sizeof(LOGFONT). lParam is a
 *                 pointer to a logfont which we want to use for the icon
 *                 titles. If wParam 0 and lParam NULL, we will use the
 *                 default icon title font and spacings we used from boot
 *                 up time.
 *
 * SPI_SETDOUBLECLICKTIME: wParm specifies the double click time
 *
 * SPI_SETMOUSEBUTTONSWAP: if wParam is 1, swap mouse buttons else if wParam
 *                 is 0, don't swap buttons
 *
 * SPI_SETFASTTASKSWITCH: wParam specifies state of fast alt tab
 *
 * SPI_GETFASTTASKSWITCH: lParam is long pointer to a boolean which gets
 *                 true if on, false if off
 *
 */

BOOL API ISystemParametersInfo(register WORD wFlag, /* Item to change */
                               register WORD wParam,
                               LPVOID        lParam,
                               WORD          flags)
{
  int         clBorderOld;
  static char CODESEG szd[] = "%d";
  char        szSection[40]; /* Size must be same as in UpdateWinIni */
  char        szTemp[40];
  char        szSystemIni[20];
  BOOL        fWinIniChanged = FALSE;
  BOOL        fAlterWinIni = ((flags & SPIF_UPDATEINIFILE) != 0);
  BOOL        fSendWinIniChange = ((flags & SPIF_SENDWININICHANGE) != 0);

  switch (wFlag)
    {
      case SPI_GETBEEP:
	  (*(BOOL FAR *)lParam) = fBeep;
	  break;

      case SPI_SETBEEP:
	  fBeep = wParam;
	  if (fAlterWinIni)
	    {
              LoadString(hInstanceWin, (fBeep ? STR_BEEPYES : STR_BEEPNO), szTemp, sizeof(szTemp));
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection, 
	      				    STR_BEEP,    szTemp);
	    }
	  break;

      case SPI_GETMOUSE:
          ((LPINT)lParam)[0] = MouseThresh1;
          ((LPINT)lParam)[1] = MouseThresh2;
	  ((LPINT)lParam)[2] = MouseSpeed;
	  break;

      case SPI_SETMOUSE:
          MouseThresh1 = ((LPINT)lParam)[0];
          MouseThresh2 = ((LPINT)lParam)[1];
	  MouseSpeed = ((LPINT)lParam)[2];
	  if (fAlterWinIni)
	    {
	      BOOL    bWritten1, bWritten2, bWritten3;

	      wsprintf((LPSTR)szTemp, szd, MouseThresh1);
	      bWritten1 = UpdateWinIni(STR_WINDOWS, szSection, 
	      				STR_MOUSETHRESH1, szTemp);
	      wsprintf((LPSTR)szTemp, szd, MouseThresh2);
	      bWritten2 = UpdateWinIni(STR_WINDOWS, szSection, 
	      				STR_MOUSETHRESH2, szTemp);
	      wsprintf((LPSTR)szTemp, szd, MouseSpeed);
	      bWritten3 = UpdateWinIni(STR_WINDOWS, szSection, 
	      				STR_MOUSESPEED, szTemp);

	      if (bWritten1 || bWritten2 || bWritten3)
	          fWinIniChanged = TRUE;
	    }
	  break;

      case SPI_GETBORDER:
	  (*(LPINT)lParam) = clBorder;
	  break;

      case SPI_SETBORDER:
	  clBorderOld = clBorder;
	  clBorder = wParam;
	  if (clBorder < 1)
	      clBorder = 1;
	  else if (clBorder > 50)
	      clBorder = 50;

          if (clBorderOld == clBorder)
              /* If border size doesn't change, don't waste time. 
	       */
              break;

	  /* Must change any values set at init which have dependency! */
	  InitSizeBorderDimensions();

	  /* rcSysMenuInvert */
	  rcSysMenuInvert.left = cxSzBorderPlus1;
	  rcSysMenuInvert.top = cySzBorderPlus1;
	  rcSysMenuInvert.right = rcSysMenuInvert.left + cxSize;
	  rcSysMenuInvert.bottom = rcSysMenuInvert.top + cySize;

	  /* Recalculate the border width dependent system metrics. */
	  InitBorderSysMetrics();

	  /* MinMaxInfo structure. */
	  SetMinMaxInfo();

#ifdef FASTFRAME
	  /* Recreate all the bitmaps required for frame drawing and
	   * dependending on the border width;
	   */
	  fFastFrame = RecreateFrameBitmaps();
#endif  /* FASTFRAME */

	  /* Then repaint the whole screen. */
	  RecalcAll(clBorderOld);
	  RedrawScreen();
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				     STR_BORDER, szTemp);
	    }
	  break;

#if defined(JAPAN) || defined(KOREA)
      case SPI_KANJIMENU:
	  //
	  // User has changed the mnemonic key mode from the control
	  // panel.  The mode can be either English or Kanji/Hangeul.
	  //
	  KanjiMenuMode = wParam;
	  RedrawScreen();
	  break;
#endif

      case SPI_GETKEYBOARDSPEED:
          (*(WORD FAR *)lParam) = (nKeyboardSpeed & KSPEED_MASK);
	  break;

      case SPI_SETKEYBOARDSPEED:
	  nKeyboardSpeed = (nKeyboardSpeed & ~KSPEED_MASK) | wParam;
	  SetKeyboardSpeed(TRUE);
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_KEYSPEED, szTemp);
	    }
	  break;
      
      case SPI_GETKEYBOARDDELAY:
          (*(WORD FAR *)lParam) = (nKeyboardSpeed & KDELAY_MASK) >> KDELAY_SHIFT;
	  break;

      case SPI_SETKEYBOARDDELAY:
	  nKeyboardSpeed = (nKeyboardSpeed & ~KDELAY_MASK) | (wParam << KDELAY_SHIFT);
	  SetKeyboardSpeed(TRUE);
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_KEYDELAY, szTemp);
	    }
	  break;

      case SPI_LANGDRIVER:
	  if (LW_ReloadLangDriver((LPSTR)lParam))
            {
	      if (fAlterWinIni)
	        {
                  LoadString(hInstanceWin, STR_SYSTEMINI, szSystemIni, sizeof(szSystemIni));
                  LoadString(hInstanceWin, STR_BOOT, szSection, sizeof(szSection));
                  LoadString(hInstanceWin, STR_LANGDRIVER, szTemp, sizeof(szTemp));
                  WritePrivateProfileString(szSection, szTemp,
                                            (hLangDrv ? (LPSTR)lParam : szNullString),
				                                szSystemIni);
                }
	    }
          else
              return(FALSE);
	  break;

      case SPI_ICONHORIZONTALSPACING:
	  if (HIWORD(lParam))
	      *(LPINT)lParam = rgwSysMet[SM_CXICONSPACING];
	  else
	    {
	      if (wParam)
	        {
                  /* Make sure icon spacing is reasonable. 
		   */
	          rgwSysMet[SM_CXICONSPACING] = umax(wParam,
                                                     rgwSysMet[SM_CXICON]);

		  if (fAlterWinIni)
		    {
		      wsprintf((LPSTR)szTemp, szd, rgwSysMet[SM_CXICONSPACING]);
	      	      fWinIniChanged = UpdateWinIni(STR_DESKTOP, szSection,
	      				            STR_ICONHORZSPACING, szTemp);
		    }
		}
	    }
	  break;

      case SPI_ICONVERTICALSPACING:
	  if (HIWORD(lParam))
	      *(LPINT)lParam = rgwSysMet[SM_CYICONSPACING];
	  else
	    {
	      if (wParam)
	        {
	          rgwSysMet[SM_CYICONSPACING] = umax(wParam,
                                                     rgwSysMet[SM_CYICON]);

		  if (fAlterWinIni)
		    {
		      wsprintf((LPSTR)szTemp, szd, rgwSysMet[SM_CYICONSPACING]);
	      	      fWinIniChanged = UpdateWinIni(STR_DESKTOP, szSection,
	      				            STR_ICONVERTSPACING, szTemp);
		    }
		}
	    }
	  break;

      case SPI_GETSCREENSAVETIMEOUT:
          /* If the screen saver is disabled, I store this fact as a negative
	   * time out value. So, we give the Control Panel the absolute value
	   * of the screen save time out.
	   */
          if (iScreenSaveTimeOut < 0)
   	      (*(WORD FAR *)lParam) = -iScreenSaveTimeOut;
          else
   	      (*(WORD FAR *)lParam) = iScreenSaveTimeOut;
          break;

      case SPI_SETSCREENSAVETIMEOUT:
          /* Maintain the screen save active/inactive state when setting the
	   * time out value.  Timeout value is given in seconds.
	   */
          timeLastInputMessage = GetCurrentTime();
          if (iScreenSaveTimeOut < 0)
              iScreenSaveTimeOut = -wParam;
          else
              iScreenSaveTimeOut = wParam;
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_SCREENSAVETIMEOUT, szTemp);
	    }
          break;

      case SPI_GETSCREENSAVEACTIVE:
          (*(BOOL FAR *)lParam) = (iScreenSaveTimeOut>0);
          break;

      case SPI_SETSCREENSAVEACTIVE:
          timeLastInputMessage = GetCurrentTime();

          if ((wParam && iScreenSaveTimeOut < 0) ||
              (!wParam && iScreenSaveTimeOut > 0))
              iScreenSaveTimeOut = -iScreenSaveTimeOut;

          if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, szd, (wParam ? 1 : 0));
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	 			            STR_SCREENSAVEACTIVE, szTemp);
  	    }
          break;
      
      case SPI_GETGRIDGRANULARITY:
          *((int FAR *)lParam) = cxyGranularity / 8;
	  break;

      case SPI_SETGRIDGRANULARITY:
          cxyGranularity = max(wParam * 8, 1);
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, (LPSTR)szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_DESKTOP, szSection,
	      				    STR_GRID, szTemp);
	    }
	  break;

      case SPI_SETDESKWALLPAPER:
      	  if (SetDeskWallpaper((LPSTR)lParam))
	    {
	      if ((fAlterWinIni) && ((LONG)lParam != -1))
	        {
		  // Check if "(None)" is to stored for the wall paper
		  if((LPSTR)lParam == NULL)
		      LoadString(hInstanceWin, STR_NONE, szTemp, sizeof(szTemp));
		  // Else, lParam points to the bitmap file name;
	      	  fWinIniChanged = UpdateWinIni(STR_DESKTOP, szSection, 
		  			        STR_DTBITMAP, 
		  			        (lParam ? (LPSTR)lParam : szTemp));
		}
	      RedrawScreen();
	    }
          else
              return(FALSE);
	  break;
       
      case SPI_SETDESKPATTERN:
          if (wParam == -1 && lParam)
              return(FALSE);

      	  if (!SetDeskPattern(wParam == -1 ? (LPSTR)-1 : (LPSTR)lParam))
              return(FALSE);

          if (fAlterWinIni && wParam != -1L)
	    {
              /* Check for -1 since we don't write to win.ini if app simply
	       * asked us to restore pattern from win.ini.
	       */
	      fWinIniChanged = UpdateWinIni(STR_DESKTOP, szSection,
	      				    STR_DESKPATTERN, (LPSTR)lParam);
	    }
	  break;

      case SPI_GETICONTITLEWRAP:
          *((int FAR *)lParam) = fIconTitleWrap;
	  break;

      case SPI_SETICONTITLEWRAP:
          wParam = (wParam != 0);
          if (fIconTitleWrap && wParam)
              break;

          fIconTitleWrap = wParam;
          RecursiveRecalc(hwndDesktop, 0, 0);
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, (LPSTR)szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_DESKTOP, szSection,
	      				    STR_ICONTITLEWRAP, szTemp);
	    }
	  break;

      case SPI_GETMENUDROPALIGNMENT:
          (*(int FAR *)lParam) = (rgwSysMet[SM_MENUDROPALIGNMENT]);
          break;

      case SPI_SETMENUDROPALIGNMENT:
          rgwSysMet[SM_MENUDROPALIGNMENT] = (BOOL)(wParam!=0);
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, (LPSTR)szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_MENUDROPALIGNMENT, szTemp);
	    }
	  break;

      case SPI_SETDOUBLECLKWIDTH:
          rgwSysMet[SM_CXDOUBLECLK] = wParam;
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, (LPSTR)szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_DOUBLECLICKWIDTH, szTemp);
	    }
	  break;

      case SPI_SETDOUBLECLKHEIGHT:
          rgwSysMet[SM_CYDOUBLECLK] = wParam;
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, (LPSTR)szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_DOUBLECLICKHEIGHT, szTemp);
	    }
	  break;

      case SPI_GETICONTITLELOGFONT:
          LCopyStruct((LPSTR)&iconTitleLogFont, (LPSTR)lParam, wParam);
          break;

      case SPI_SETICONTITLELOGFONT:
          {
            if (lParam && wParam != sizeof(LOGFONT))
                return(FALSE);

            if (!lParam && wParam != 0)
                return(FALSE);

            if (!LW_DesktopIconInit((LPLOGFONT)lParam))
                return(FALSE);

            RecursiveRecalc(hwndDesktop, 0, 0);

            if (fAlterWinIni)
	      {
                if (lParam)
                  {
	            fWinIniChanged = UpdateWinIni(STR_DESKTOP, 
                                                  szSection,
	      				          STR_ICONTITLEFACENAME,
                                                  iconTitleLogFont.lfFaceName);

     	            wsprintf((LPSTR)szTemp, (LPSTR)szd, iconTitleLogFont.lfHeight);
	            fWinIniChanged = UpdateWinIni(STR_DESKTOP, 
                                                  szSection,
	      				          STR_ICONTITLESIZE,
                                                  szTemp);

                    if (iconTitleLogFont.lfWeight == FW_BOLD)
                        wParam = 1;
                    else
                        wParam = 0;
     	            wsprintf((LPSTR)szTemp, (LPSTR)szd, wParam);
	            fWinIniChanged = UpdateWinIni(STR_DESKTOP, 
                                                  szSection,
	      				          STR_ICONTITLESTYLE,
                                                  szTemp);
                  }
                else
                    /* else !lParam so go back to current win.ini settings so
		     */
                    fWinIniChanged = TRUE;
	      }
          }
          break;

      case SPI_SETDOUBLECLICKTIME:
          SetDoubleClickTime(wParam);
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, (LPSTR)szd, wParam);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_DBLCLKSPEED, szTemp);
	    }
          break;

      case SPI_SETMOUSEBUTTONSWAP:
          SwapMouseButton((wParam != 0));
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, (LPSTR)szd, ((wParam == 1) ? 1 : 0));
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_SWAPBUTTONS, szTemp);
	    }
	  break;

      case SPI_SETFASTTASKSWITCH:
          fFastAltTab = (wParam == 1);
	  if (fAlterWinIni)
	    {
	      wsprintf((LPSTR)szTemp, (LPSTR)szd, fFastAltTab);
	      fWinIniChanged = UpdateWinIni(STR_WINDOWS, szSection,
	      				    STR_FASTALTTAB, szTemp);
	    }
	  break;

      case SPI_GETFASTTASKSWITCH:
          (*(int FAR *)lParam) = fFastAltTab;
	  break;

      default:
          DebugErr(DBF_ERROR, "Invalid SPI_* parameter");
          return(FALSE);
    }

  if (fWinIniChanged && fSendWinIniChange)
      SendMessage((HWND)-1, WM_WININICHANGE, NULL, (LPARAM)(LPSTR)szSection);

  return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ControlPanelInfo() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void API ControlPanelInfo(register WORD wFlag,
                                register WORD wParam, 
                                LPVOID        lParam)
/* Place holder for the previously exported ControlPanelInfo in case anyone
 * called it.
 */
{
  DebugErr(DBF_ERROR, "Obsolete function ControlPanelInfo() called");
  SystemParametersInfo(wFlag, wParam, lParam, FALSE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  OldSetDeskWallPaper() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
void API OldSetDeskWallPaper(LONG lParam)
/* Place holder for the previously exported SetDeskWallPaper in case anyone
 * called it.
 */
{
  DebugErr(DBF_ERROR, "Obsolete function SetDeskWallPaper() called");
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  GetFreeSystemResources() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
WORD API GetFreeSystemResources(WORD resource)
{
  DWORD     cbFree;
  WORD	    wFreeK;
  WORD	    wHeapK;
  WORD	    wGDIPercent;
  WORD	    wUserPercent;
  WORD	    wUserMenuPercent;
  WORD	    wUserMenuStringPercent;
  char      szGDI[]="GDI";

  /* Calc USER resources */
  cbFree = GetHeapSpaces(hInstanceWin);
  wFreeK = LOWORD(cbFree) / 1024;
  wHeapK = HIWORD(cbFree) / 1024;
  wUserPercent = (wFreeK*100) / wHeapK;

  /* Calc menu heap */
  cbFree = GetHeapSpaces(hMenuHeap);
  wFreeK = LOWORD(cbFree) / 1024;
  wHeapK = HIWORD(cbFree) / 1024;
  wUserMenuPercent = (wFreeK*100) / wHeapK;

  /* Calc menu string heap */
  cbFree = GetHeapSpaces(hMenuStringHeap);
  wFreeK = LOWORD(cbFree) / 1024;
  wHeapK = HIWORD(cbFree) / 1024;
  wUserMenuStringPercent = (wFreeK*100) / wHeapK;

  wUserMenuPercent = umin(wUserMenuPercent, wUserMenuStringPercent);


  /* Calc GDI resources */
  cbFree = GetHeapSpaces(GetModuleHandle(szGDI));
  wFreeK = LOWORD(cbFree) / 1024;
  wHeapK = HIWORD(cbFree) / 1024;
  wGDIPercent = (wFreeK*100) / wHeapK;

  switch (resource) 
    {
      case GFSR_SYSTEMRESOURCES:
        return(umin(wUserMenuPercent,umin(wUserPercent, wGDIPercent)));

      case GFSR_GDIRESOURCES:
        return(wGDIPercent);

      case GFSR_USERRESOURCES:
        return(umin(wUserMenuPercent, wUserPercent));

      default:
        return(0);
    }
}


#ifdef PRELOADFONT
/*--------------------------------------------------------------------------
*
*  BOOL GetValue(lplpstr, lpVal, cBytes)
*
*  Purpose:
*  GetValue is called by GetFont, it is used to parse the PreLoadFont
*  string obtained from win.ini.
*
*  Parameters:
*  lplpstr - Address of pointer to the string.  It is updated to point after
*  the part of the string that is translated to an integer.
*  lpVal - Address where translated string integer is returned.
*  cBytes - Specifies whether a byte or word return value is required.
*
*  Returns:
*  TRUE if parsing went as expected, FALSE otherwise.
*
*  Comments:
*  See GetFont, PreLoadFont below.
*
*  A valid win.ini entry is as follows:
*
*  [PreLoadFonts]
*  Fontx=Height,Width,Escapement,Orientation,Weight,Italic,Charset,PitchAndFamily,FaceName
*  ...
*
*  Where these values correspond to like entries in a LogFont structure.  All
*  values are required, and each font entry must be contiguous starting with
*  Font0, Font1, Font2, etc.
*
*  e.g.
*  [PreLoadFonts]
*  Font0=20,0,0,0,400,0,0,0,Arial
*  Font1=16,0,0,0,700,0,0,0,Times Roman
*
*---------------------------------------------------------------------------*/

BOOL GetValue (lplpstr, lpVal, cBytes)
LPSTR FAR * lplpstr;
LPBYTE lpVal;
int cBytes;
{
    LPSTR p;
    int val = 0;

    if ((p = *lplpstr) == NULL)
        return (FALSE);

    // Go through the digits.
    while (*p != ',') {
           // Don't walk off the end.
           if (*p == '\0')
               break;

           // Ignore spaces.
           if (*p == ' ') {
               p++;
               continue;
           }

           // Bogus string.
           if (*p < '0' || *p > '9')
               return (FALSE);

           // Accumulate value.
           val = (val*10) + *p++ - (char)'0';
    }

    // Store the correct amount of data.
    if (sizeof(BYTE) == cBytes)
        *lpVal = (BYTE)val;
    else if (sizeof(int) == cBytes)
             (*(LPINT)lpVal) = val;
         else
             return (FALSE);

    // Setup string for next call.
    *lplpstr = ((*p == '\0') ? NULL : (LPSTR)(p + 1));

    return (TRUE);
}

/*--------------------------------------------------------------------------
*
*  int GetFont(lpLF, iFont)
*
*  Purpose:
*  GetFont is called by PreLoadFont, it is used to fill the LOGFONT structure
*  passed in with the parameters gained from the next win.ini PreLoadFont
*  entry.
*
*  Parameters:
*  lplF - Address of logical font structure to be filled.
*  iFont - Specifies the particular entry in win.ini.
*
*  Returns:
*  1 if a font entry is found in win.ini and lpLF was filled successfully.
*  0 if a font entry was found, but lpLF was not filled.
*  -1 if no font entry was found.
*
*  Comments:
*  See GetFont, PreLoadFont.
*---------------------------------------------------------------------------*/

int GetFont(lpLF, iFont)
LPLOGFONT lpLF;
int iFont;
{
#ifdef DEBUG
    char szString[100];
#else
    char szString[10];
#endif
    char szFont[80];
    LPSTR lpstr;

    char static CODESEG szPreLoad[] = "PreLoadFonts";
    char static CODESEG szKeyName[] = "Font%d";

    // Append the font number to the keyname.
    wsprintf(szString, szKeyName, iFont);

    // Try to get the font info from the ini file.
    if (GetProfileString(szPreLoad, szString, szNullString,
                         szFont, sizeof(szFont))) {
#ifdef DEBUG
        lstrcpy(szString, "PreLoading Font-");
        lstrcat(szString, szFont);

        UserFatalExit(RIP_ASSERTFAILED, szString, 3);
#endif
        lpstr = szFont;

        // Get all the numerical values.
        if (GetValue(&lpstr, (LPBYTE)&lpLF->lfHeight, sizeof(int)) &&
            GetValue(&lpstr, (LPBYTE)&lpLF->lfWidth, sizeof(int)) &&
            GetValue(&lpstr, (LPBYTE)&lpLF->lfEscapement, sizeof(int)) &&
            GetValue(&lpstr, (LPBYTE)&lpLF->lfWeight, sizeof(int)) &&
            GetValue(&lpstr, &lpLF->lfItalic, sizeof(BYTE)) &&
            GetValue(&lpstr, &lpLF->lfCharSet, sizeof(BYTE)) &&
            GetValue(&lpstr, &lpLF->lfPitchAndFamily, sizeof(BYTE))) {

            // Copy the facename.
            lstrcpy(lpLF->lfFaceName, lpstr);

            // Setup the rest of the LOGFONT structure.
            lpLF->lfOrientation = lpLF->lfEscapement;
            lpLF->lfUnderline = lpLF->lfStrikeOut = lpLF->lfOutPrecision =
            lpLF->lfClipPrecision = lpLF->lfQuality = 0;

            return (1);
        } else
            return (0);
    } else {
        return (-1);
    }
}

/*--------------------------------------------------------------------------
*
*  int PreLoadFont(iFont)
*
*  Purpose:
*  PreLoadFont is called at idle time.  It is used to load fonts present
*  in the PreLoadFont win.ini entry for improved perceived performance
*  of using TT fonts.
*
*  Parameters:
*  iFont - An index to the font to be loaded in win.ini
*
*  Comments:
*  Currently, we implement the preload by creating the font, and then calling
*  GetCharABCWidths for CHARSPERCALL characters each time we are called until
*  all the characters have been used.  We then get the next font, create it,
*  and continue until done.
*
*  Return:
*  -1 if there are no more font entries to try and load, or an index to the
*  next font to preload if we're not done.
*---------------------------------------------------------------------------*/

int FAR PreLoadFont(iFont)
int iFont;
{
    LOGFONT LogFont;
    static HFONT hFont = NULL; // This is the current font we are working with.
    static int iCurChar = 32;  // Tells us which character we are currently at.
    ABC aABC[256];
    #define CHARSPERCALL 16    // Should be a multiple of 256.
#ifdef RASTERIZEFONT
    HDC hdc;
    HBITMAP hbm;
    int x;
    char szOut[256-32];  // The first 32 chars in a font have no glyph.
#endif

    // Don't do anything if there is input in the queue.
    if (GetInputState())
        return (iFont);

    if (hFont) {
        // Call GDI with the font so that it gets initialized.
        hFont = SelectObject(hdcScreen, hFont);
        GetCharABCWidths(hdcScreen, iCurChar, iCurChar + CHARSPERCALL - 1, aABC);
        hFont = SelectObject(hdcScreen, hFont);

        // Set up for next call.
        iCurChar += CHARSPERCALL;
        if (iCurChar == 256) {
            /*
             * We're done with this font, so delete it. Set hFont to NULL
             * so that we will load a new font the next time we are called.
             * Set iCurChar back to the beginning, and increment iFont.
             */
            DeleteObject(hFont);
            hFont = NULL;
            iCurChar = 32;
            iFont++;
#ifdef DEBUG
         UserFatalExitSz(RIP_ASSERTFAILED, "Preload done.", 3);
#endif
        }
#ifdef RASTERIZEFONT
        if ((hdc = CreateCompatibleDC(hdcScreen)) &&
            (hbm = CreateBitmap(1, 1, (BYTE)GetDeviceCaps(hdc, PLANES),
                                (BYTE)GetDeviceCaps(hdc, BITSPIXEL),
                                (LPSTR)NULL))) {
            // Create a string with all the displayable characters.
            for (x=0; x < 256-32; x++)
                 szOut[x]=(char)(x+32);

            // Displaying the string causes GDI to rasterize the font.
            hbm = SelectObject(hdc, hbm);
            hFont = SelectObject(hdc, hFont);
            TextOut(hdc, 0, 0, szOut, 256-32);

            // Cleanup.
            DeleteObject(SelectObject(hdc, hbm));
            DeleteObject(SelectObject(hdc, hFont));
            DeleteDC(hdc);
        } else {
            DeleteObject(hFont);
            if (hdc)
               DeleteDC(hdc);
        }
#endif
    } else {
        switch (GetFont(&LogFont, iFont)) {
            case 1:
                if (hFont = CreateFontIndirect(&LogFont)) {
                    /*
                     * The first SelectObject takes a while for a newly created
                     * font, so just do that and return without doing the
                     * GetCharABCWidths, which takes awhile too.
                     */
                    SelectObject(hdcScreen, SelectObject(hdcScreen, hFont));
                    break;
                }
                // Else fall through...
            case 0:
                /*
                 * Either we couldn't parse the font, or couldn't create it, so
                 * try the next one.  This implies that either GDI is messed
                 * up, or the user modified the win.ini entry, so spit out
                 * a big rip on debug since this shouldn't happen.
                 */
                iFont++;
                UserFatalExitSz(RIP_ASSERTFAILED, "PreLoadFont - Create Font Failed!", 0);
                break;
            case -1:
                // No more fonts to preload.
                iFont = -1;
                break;
        }
    }

    return (iFont);
}
#endif //PRELOADFONT
