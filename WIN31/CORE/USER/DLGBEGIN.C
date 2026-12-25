/****************************************************************************/
/*									    */
/*  DLGBEGIN.C -							    */
/*									    */
/*	Dialog Initialization Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "dlgmgr.h"

#define CBGLOBALEDIT	256

#ifndef PMODE

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetEditDS() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This function is called to allocate a global block to use as an edit
 * control's DS.  In real mode, if the handle allocated is < 0x2000 we must
 * use a handle from our cache since DS handles cannot be larger than this
 * number.
 */

HGLOBAL GetEditDS()

{
  register HGLOBAL hresult;
  register int	  i;

  if (!(hresult = GlobalAlloc(GHND | GMEM_SHARE, (LONG)CBGLOBALEDIT)))
      return(NULL);

  if ((WORD)hresult >= 0x2000)
    {
      GlobalFree(hresult);
      for (i=0; i < MAXCACHEHANDLES; i++)
	{
	  if (DSCache.fDSinuse[i] == FALSE)
	    {
	      DSCache.fDSinuse[i] = TRUE;
	      hresult = DSCache.hDS[i];
	      GlobalReAlloc(hresult, (LONG)CBGLOBALEDIT, GMEM_ZEROINIT);
	      GlobalReAlloc(hresult, 0L, GMEM_MODIFY | GMEM_MOVEABLE);
	      return(hresult);
	    }
	}

      /* No Cache handles available, return NULL. */
      return(NULL);
    }

  return(hresult);
}

#else	// !PMODE

#define GetEditDS() \
	    GlobalAlloc(GHND | GMEM_SHARE, (LONG)CBGLOBALEDIT)

#endif	// PMODE

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateDialog() -                                                        */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API ICreateDialog(hInstance, lpszDlgName, hwndOwner, lpfnDialog)

HINSTANCE hInstance;
LPSTR  lpszDlgName;
HWND   hwndOwner;
BOOL   (FAR *lpfnDialog)();

{
    return(CreateDialogParam(hInstance, lpszDlgName,
                hwndOwner, lpfnDialog, 0L));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateDialogParam() -                                                   */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API ICreateDialogParam(hInstance, lpszDlgName, hwndOwner, lpfnDialog, lParam)

HINSTANCE hInstance;
LPCSTR	lpszDlgName;
HWND   hwndOwner;
DLGPROC lpfnDialog;
LPARAM lParam;

{
  register HRSRC hrDialog;
  register HRSRC hdTemplate;
  LPDLGTEMPLATE	  lpdt;
  HWND		  hwnd;

  if ((hrDialog = FindResource(hInstance, lpszDlgName, RT_DIALOG)) == NULL)
     {
      return(NULL);
     }

  hdTemplate = LoadResource(hInstance, hrDialog);

  if ((lpdt = (LPDLGTEMPLATE)LockResource(hdTemplate)) == NULL)
    {
      return(NULL);
    }

  hwnd = CreateDialogIndirectParam(hInstance,
	      (CONST BYTE FAR*)lpdt, hwndOwner, lpfnDialog, lParam);

  GlobalUnlock(hdTemplate);
  FreeResource(hdTemplate);

  return(hwnd);
}


#if defined(JAPAN) || defined(KOREA)
/*--------------------------------------------------------------------------*/
/*									    */
/*  KKGetIdealFont() -                                                      */
/*									    */
/*--------------------------------------------------------------------------*/

/* This function is used to get ideal font for Dialog Box */

short FAR PASCAL KKGetIdealFont(lpLogFont, lpTextMetric, FontType, lpDialogLogFont)

LPLOGFONT     lpLogFont;
LPTEXTMETRIC  lpTextMetric;
short         FontType;
LPLOGFONT     lpDialogLogFont;
{
    /* HACK! - Try get another system font if a font name is "System"
	       and "@System" and have fixed pitch. - yukini
    */
    if ((lpLogFont->lfPitchAndFamily & 3) == FIXED_PITCH) {
      if (!lstrcmpi((LPSTR)lpLogFont->lfFaceName,(LPSTR)"System") ||
          !lstrcmpi((LPSTR)lpLogFont->lfFaceName,(LPSTR)"@System"))
	return TRUE; // try to get another system font metric
    }
    lpDialogLogFont->lfCharSet = lpLogFont->lfCharSet;
    lpDialogLogFont->lfPitchAndFamily = lpLogFont->lfPitchAndFamily;
    return FALSE;
}
#endif //JAPAN || KOREA


/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateDialogIndirect() -                                                */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API ICreateDialogIndirect(hInstance, lpchDT, hwndOwner, lpfnDialog)

HINSTANCE hInstance;
CONST void FAR* lpchDT;
HWND   hwndOwner;
DLGPROC lpfnDialog;

{
    return(CreateDialogIndirectParam(hInstance, lpchDT,
                hwndOwner, lpfnDialog, 0L));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SkipDlgHdr() -                                           		    */
/*									    */
/*--------------------------------------------------------------------------*/

LPCSTR _fastcall SkipDlgHdr(LPDLGTEMPLATE lpchDT)
{
     int    i;
     LPCSTR  lpStr;

     /* Skip the MenuString, Class string and Caption string */

	 for(i = 0, lpStr = (LPCSTR)(lpchDT + 1); i < 3; i++)
	 lpStr = SkipSz(lpStr);

     return(lpStr);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateDialogIndirectParam() -                                           */
/*									    */
/*--------------------------------------------------------------------------*/
HWND API ICreateDialogIndirectParam(HINSTANCE hInstance,
                                          const void FAR* lpchDT,
                                          HWND   hwndOwner,
					  DLGPROC lpfnDialog,
					  LPARAM   lParam)
#define lpdt ((LPDLGTEMPLATE)lpchDT) /* Preprocessor games */

{
  HANDLE	hDataT;
  register HWND hwnd;
  HWND		hwnd2;
  HWND		hwndNewFocus;
  HWND		hwndEditFirst;
  HMENU		hMenu;
  RECT		rc;
  BYTE		b;
  CONST BYTE FAR *lpszClass;
  CONST BYTE FAR *lpszText;
  CONST BYTE FAR *lpCreateParams;
  int		x;
  int		y;
  int		cx;
  int		cy;
  int		ID;
  int		cdit;
  int		cxChar;
  int		cyChar;
  LONG		style;
  BOOL		fVisible;
  BOOL		fGlobalEdit;
  char		szTempBuffer[20];
  LPDLGITEMTEMPLATE lpdit;
  TEXTMETRIC    tm;
  HFONT		hNewFont  = NULL;
  HFONT		hOldFont;
  LONG		wVer;
  BOOL		bUserFont = FALSE; /* By default a stock font is used */
  LPCSTR	lpStr;
  LOGFONT	LogFont;
  int           fontheight;
  LPCSTR	lpStrOrig;
  LPSTR 	lpStrSubst;
  char static CODESEG szHelv[]	      = "Helv";
  char static CODESEG szTmsRmn[]      = "Tms Rmn";
  char static CODESEG szMSSerif[]     = "MS Serif";
  char static CODESEG szMSSansSerif[] = "MS Sans Serif";
  
  style = lpdt->style;

  // If the owner window is system modal, then make this dialog
  // system modal too.
  //
  if (hwndOwner && hwndOwner->hwndParent == hwndDesktop 
	&& hwndSysModal && IsDescendant(hwndSysModal, hwndOwner)) 
  {
      style |= DS_SYSMODAL;
  }

  /* Check the Expected Windows Version number for the module that creates the
   * DialogBox. 
   */
  wVer = GetExpWinVer(hInstance);
  if (LOWORD(wVer) < VER30 && !HIWORD(wVer))
    {
      /* It is an Old version for Fonts; Use the Fixed sys font */
      hNewFont = hFontSysFixed;
    }
  else
    {
      /* It is a new version; Check if the caller has mentioned a font in
       * Dialog template; 
       */
      if (style & DS_SETFONT)
        {
	  /* Yup! The dialog template contains a font description! Use it */
	  lpStr = SkipDlgHdr(lpdt);

	  /* Fill the LogFont with default values */
	  LFillStruct((LPSTR)&LogFont, sizeof(LOGFONT), 0);
	  
          fontheight = -MultDiv(*(short int FAR *)lpStr,
		               oemInfo.cyPixelsPerInch, 72);
	  LogFont.lfHeight = (short int)fontheight;

#if defined(JAPAN) || defined(KOREA)
	  // Forced emboldening is not allowed in Japan and Korea
	  if ((LogFont.lfCharSet != SHIFTJIS_CHARSET) &&
	      (LogFont.lfCharSet != SHIFTJIS_CHARSET+1))
#endif
          /* Dialog boxes use bold fonts */
	  LogFont.lfWeight = FW_BOLD;

	  /* bug 7928: Replace Helv and TmsRmn requests with MS Sans Serif
	     and MS Serif respectively.
	   */
	  if (lstrcmpi ((LPSTR)(lpStrOrig = lpStr+sizeof(short int)),
			(LPSTR)szHelv) == 0)
	      lstrcpy ((LPSTR)(LogFont.lfFaceName), lpStrSubst = (LPSTR)szMSSansSerif);

	  else if (lstrcmpi ((LPSTR)lpStrOrig, (LPSTR)szTmsRmn) == 0)
	      lstrcpy ((LPSTR)(LogFont.lfFaceName), lpStrSubst = (LPSTR)szMSSerif);
	  else
	      lstrcpy((LPSTR)(LogFont.lfFaceName), lpStrSubst = (LPSTR)lpStrOrig);
	  
#if defined(JAPAN) || defined(KOREA)
	  /*
	   * In order to display Kanji font for DialogBox, we should
	   * examine font information to obtain ideal font from GDI.
	   *
	   */
	  EnumFonts(hdcBits, (LPSTR)(lpStr+sizeof(short int)),
		    KKGetIdealFont, (LPSTR)&LogFont);
#endif
	  /* Create the font */
	  if (hNewFont = CreateFontIndirect((LPLOGFONT)&LogFont))
	    {
	      /* Create the Bold version of the font */
	      GetObject(hNewFont, sizeof(LOGFONT), (LPSTR)&LogFont);

              if (hNewFont && (hOldFont = SelectObject(hdcBits, hNewFont)))
                {
                  /* Get some info about the font. */
                  GetTextMetrics(hdcBits, &tm);
                  GetTextFace(hdcBits, sizeof(szTempBuffer),szTempBuffer);
                  SelectObject(hdcBits, hOldFont);

		  if (lstrcmpi((LPSTR)(szTempBuffer), (LPSTR)(lpStrSubst)) ||

                      /* This is a low res device. We need to check if the
                         font being asked for is smaller than the system
                         font and if so, just use the system font. */
                      ((oemInfo.cxIcon < 32 || oemInfo.cyIcon < 32) &&
                       tm.tmHeight < cySysFontChar))
                    {
                      /* Couldn't find a font with the height or facename the
		       * app wanted so use the system font instead. Note that
		       * need to make sure the app knows it is getting the
		       * system font via the WM_SETFONT message so we still
		       * need to act as if a new font is being sent to the
		       * dialog box. 
		       */
                      goto deletefont;
                    }
                }
              else
                {
deletefont:
                  DeleteObject(hNewFont);
                  hNewFont = NULL;
                }
	    }

	  /* User defined font is being used */
          bUserFont = TRUE;

	 }
    }

  /* Is it anything other than the default system font?  If we can't get
   * enough memory to select in the new font specified, just use the system
   * font. 
   */
  if (hNewFont && (hOldFont = SelectObject(hdcBits, hNewFont)))
    {
      /* Get the ave character width and height to be used */
      cxChar = GetCharDimensions(hdcBits, (TEXTMETRIC FAR *)&tm);
      cyChar = tm.tmHeight;
      SelectObject(hdcBits, hOldFont);
    }
  else
    {
      if (hNewFont || bUserFont)
          /* If the application requested a particular font and for some
	   * reason we couldn't find it, we just use the system font. BUT we
	   * need to make sure we tell him he got the system font.  Dialogs
	   * which never request a particular font, get the system font and we
	   * don't bother telling them this (via the WM_SETFONT message).  
	   */
          hNewFont = hFontSys;
      cxChar = cxSysFontChar;
      cyChar = cySysFontChar;
    }

  fVisible = ((style & WS_VISIBLE) ? TRUE : FALSE);

  fGlobalEdit = (!(style & DS_LOCALEDIT));

  x = (lpdt->x == CW_USEDEFAULT) ? 0 : lpdt->x;
  y = lpdt->y;

  cx = (lpdt->cx == CW_USEDEFAULT) ? 0 : lpdt->cx;
  cy = lpdt->cy;

  if (cx < 0)
      cx = 0;
  if (cy < 0)
      cy = 0;

  b = *(BYTE FAR *)(lpdt + 1);

  rc.left = rc.top = 0;

  if (!(style & DS_ABSALIGN) && hwndOwner != NULL )
    {
      if ((HIWORD(style) & MaskWF(WFTYPEMASK)) != MaskWF(WFCHILD))
	  ClientToScreen(hwndOwner, (LPPOINT)&rc.left);
    }

  rc.left += MultDiv(x, cxChar, 4);
  rc.top  += MultDiv(y, cyChar, 8);
  rc.right  = rc.left + MultDiv(cx, cxChar, 4);
  rc.bottom = rc.top  + MultDiv(cy, cyChar, 8);

  AdjustWindowRectEx(&rc, style, b, 
	          (DWORD)((style & DS_MODALFRAME) ? WS_EX_DLGMODALFRAME : 0));

  y = cyScreen - (4 + oemInfo.cSKanji);

  if (rc.bottom > y)
      OffsetRect((LPRECT)&rc, 0, y - rc.bottom);
  if (rc.top < 0)
      OffsetRect((LPRECT)&rc, 0, -rc.top);
  if (rc.right > (cxScreen - 4))
      OffsetRect((LPRECT)&rc, (cxScreen - 4) - rc.right, 0);
  if (rc.left < 0)
      OffsetRect((LPRECT)&rc, -rc.left, 0);

  x  = rc.left;
  y  = rc.top;
  cx = rc.right - rc.left;
  cy = rc.bottom - rc.top;

  hwnd = (HWND)(hMenu = NULL);

  /* If there's a menu name string, load it. */
  if (b != 0)
    {
      if ((hMenu = LoadMenu(hInstance, (b == 0xFF) ?
	       MAKEINTRESOURCE(*((WORD FAR *)(((BYTE FAR *)(lpdt+1))+1))) :
	       (LPSTR)(lpdt+1))) == NULL)
	{
          UserLogError(DBF_WARNING, ERR_CREATEDLG, "CreateDialog() failed: couldn't load menu");
          goto DeleteDialogFontAndReturnNull;
	}
    }

  /* Skip over menu name. */
  lpszClass = SkipSz((BYTE FAR *)(lpdt + 1));

  /* Skip class string. */
  lpszText = SkipSz(lpszClass);

  /* Skip over caption string. */
  lpStr = (LPSTR)SkipSz(lpszText);

  /* Skip over the font data if it exists */
  /* A word followed by a szString */
  if(style & DS_SETFONT)
	lpStr = (LPSTR)SkipSz((LPSTR)(lpStr + sizeof (short int)));

  lpdit = (LPDLGITEMTEMPLATE)lpStr;

  hwnd = CreateWindowEx(
		   (DWORD)((style & DS_MODALFRAME) ? WS_EX_DLGMODALFRAME : 0) |
                          ((style & DS_SYSMODAL) ? WS_EX_TOPMOST : 0),
		   (*lpszClass != 0 ? lpszClass : MAKEINTATOM(DIALOGCLASS)),
		   lpszText,
		   (style & ~WS_VISIBLE),
		   (lpdt->x == CW_USEDEFAULT ? CW_USEDEFAULT : x),
		   y,
		   (lpdt->cx == CW_USEDEFAULT ? CW_USEDEFAULT : cx),
		   cy,
		   hwndOwner,
		   hMenu,
		   hInstance,
		   (LPSTR)NULL);

  if (!hwnd)
    {
      UserLogError(DBF_WARNING, ERR_CREATEDLG2, "CreateDialog() failed: couldn't create window");
DeleteDialogFontAndReturnNull:
      if (hNewFont)
          DeleteObject(hNewFont);
      return(NULL);
    }
	   
  /* Is this a System modal dialog box? */
  /* If so, set this as the SysModal window and preserve the current one
   * in the dialog structure; When this dialog is terminated, the old sysmodal
   * window must be made the sysmodal window;
   * See comments for Bug #134; SANKAR -- 08-25-89 --;
   */
  ((PDLG)hwnd)->hwndSysModalSave = NULL;
  if (style & DS_SYSMODAL)
  {
      ((PDLG)hwnd)->hwndSysModalSave = SetSysModalWindow(hwnd);

      // If we weren't allowed to be system modal, clear all these bits.
      //
      if (hwndSysModal != hwnd)
      {
          style &= ~DS_SYSMODAL;
          hwnd->style &= ~DS_SYSMODAL;
      }
  }

  /* Set up the system menu on this dialog box if it has one. */
  if (TestWF(hwnd, WFSYSMENU))
    {
      /* If this framed dialog box has no system menu, get a fresh copy of its
       * own since we will be deleting items from it. Otherwise we will delete
       * items from the shared system menu and that wouldn't be a good idea...
       */
      hMenu = GetSystemMenu(hwnd, FALSE);

      if (hMenu)
	{
	  /* For a modal dialog box with a frame and caption, we want to
	   * delete the unselectable items from the system menu. 
	   */
	  if (!TestWF(hwnd, WFSIZEBOX) && 
              !TestWF(hwnd, WFMINBOX) &&
              !TestWF(hwnd, WFMAXBOX))
	    {
  	      /* Delete the two separators. */
	      DeleteMenu(hMenu, 7,  MF_BYPOSITION);
  	      DeleteMenu(hMenu, 5,  MF_BYPOSITION);
              DeleteMenu(hMenu, SC_SIZE, MF_BYCOMMAND);
 	      DeleteMenu(hMenu, SC_TASKLIST, MF_BYCOMMAND);
 	      DeleteMenu(hMenu, SC_MINIMIZE, MF_BYCOMMAND);
	      DeleteMenu(hMenu, SC_MAXIMIZE, MF_BYCOMMAND);
	      DeleteMenu(hMenu, SC_RESTORE,  MF_BYCOMMAND);
	    }
	}
    }

	
  cdit = lpdt->cdit;

  /* Set fDisabled to FALSE so EndDialog will Enable if dialog is ended
   *  before returning to DialogBox (or if modeless).
   */
  ((PDLG)hwnd)->fDisabled = FALSE;
  ((PDLG)hwnd)->cxChar = cxChar;
  ((PDLG)hwnd)->cyChar = cyChar;
  ((PDLG)hwnd)->lpfnDlg = lpfnDialog;
  ((PDLG)hwnd)->fEnd = FALSE;
  ((PDLG)hwnd)->result = IDOK;
  /* If a user defined font is used, save the handle, so that we can Delete it
   * when the Dialog is destroyed.  
   */
  if (bUserFont)
    {
      ((PDLG)hwnd)->hUserFont = hNewFont;
      if (lpfnDialog)
        {
	  /* Tell the dialog that it will be using this font... */
	  SendMessage(hwnd, WM_SETFONT, (WPARAM)hNewFont, 0L);
        }
    }
    
  /* Loop through the Dialog controls, doing a CreateWindowEx() for each of
   * them. 
   */
  while (cdit-- != 0)
    {
      x = MultDiv(lpdit->x, cxChar, 4);
      y = MultDiv(lpdit->y, cyChar, 8);
      cx = MultDiv(lpdit->cx, cxChar, 4);
      cy = MultDiv(lpdit->cy, cyChar, 8);
      style = lpdit->style;
      ID = lpdit->id;

      lpszClass = (BYTE FAR *)(lpdit+1);
      if (*lpszClass & CODEBIT)
	{
	  lpszText = lpszClass + 1;
	  lpszClass = MAKEINTATOM(atomSysClass[(WORD)(*lpszClass)-CODEBIT]);
	}
      else
	  lpszText = (BYTE FAR *)SkipSz(lpszClass);

      hDataT = hInstance;

      /* If control is edit control and caller wants global storage of edit
       * text, allocate object here and pass instance handle to
       * CreateWindow().  
       */
      if (fGlobalEdit &&
	  ((!HIWORD(lpszClass) && LOWORD(lpszClass) == atomSysClass[ICLS_EDIT]) ||
	   (FindAtom(lpszClass) == atomSysClass[ICLS_EDIT])))
	{
	  /* Allocate only one global object (first time we see editctl.) */
	  if (!((PDLG)hwnd)->hData)
	    {
	      if (!(((PDLG)hwnd)->hData = GetEditDS()))
		  goto NoCreate;
	    }

	  hDataT = ((PDLG)hwnd)->hData;
	}

      /* Get pointer to additional data. */
      lpCreateParams = (BYTE FAR *)SkipSz(lpszText);

      if ((hwnd2 = CreateWindowEx(WS_EX_NOPARENTNOTIFY,
				lpszClass,
				lpszText,
				style,
				x, y, cx, cy,
				hwnd,
				(HMENU)ID,
				hDataT,
				(LPSTR)lpCreateParams+1)) == NULL)
	{
	  /* Couldn't create the window -- return NULL. */
NoCreate:
          UserLogError(DBF_WARNING, ERR_CREATEDLG, "CreateDialog() failed: couldn't create control");

	  DestroyWindow(hwnd);
	  return(NULL);
	}
	    

      /* If it is a not a default system font, set the font for all the child
       * windows of the dialogbox 
       */
      if (hNewFont)
	  SendMessage(hwnd2, WM_SETFONT, (WPARAM)(WORD)hNewFont, 0L);

      /* Result gets ID of last (hopefully only) defpushbutton. */
      if ((DWORD)SendMessage(hwnd2, WM_GETDLGCODE, 0, 0L) & DLGC_DEFPUSHBUTTON)
	  ((PDLG)hwnd)->result = ID;

      /* Point at next item template */
      lpdit = (LPDLGITEMTEMPLATE)(lpCreateParams + 1 + *lpCreateParams);
    }

  hwndEditFirst = GetFirstTab(hwnd);

  if (lpfnDialog)
    {
      if ((BOOL)(DWORD)SendMessage(hwnd, WM_INITDIALOG, (WPARAM)(WORD)hwndEditFirst, lParam) &&
	  !((PDLG)hwnd)->fEnd)
        {
          /*
           * Don't GP in CheckDefPushButton if hwndEditFirst was destroyed
           * during the WM_INITDIALOG call above.
           */
          if (!IsWindow(hwndEditFirst))
              hwndEditFirst = NULL;
          /* Make sure they didn't disable it in WM_INITDIALOG.... */
          DlgSetFocus(hwndNewFocus = GetFirstTab(hwnd));
          CheckDefPushButton(hwnd, hwndEditFirst, hwndNewFocus);
        }
    }

  if (fVisible && !((PDLG)hwnd)->fEnd && (!TestWF(hwnd, WFVISIBLE)))
    {
      ShowWindow(hwnd, SHOW_OPENWINDOW);
      UpdateWindow(hwnd);

      /* Is this a System modal dialog box? */
      if (hwnd && (hwnd == hwndSysModal) && !fEndSession)
	  /* Then only allow this task to run. */
	  LockMyTask(TRUE);
    }

  return(hwnd);
}

#undef lpdt


/*--------------------------------------------------------------------------*/
/*									    */
/*  SkipSz() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

CONST BYTE FAR *SkipSz(CONST BYTE FAR* lpsz)
{
  /* If 0xFF, skip 3 bytes for ordinal menus. */
  if (*lpsz == 0xFF)
      return(lpsz + 3);

  while (*lpsz++ != 0)
      /*** Do Nothing ***/;

  return(lpsz);
}
