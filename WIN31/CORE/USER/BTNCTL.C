/****************************************************************************/
/*									    */
/*  BTNCTL.C -								    */
/*									    */
/*	Radio Button and Check Box Handling Routines			    */
/*									    */
/****************************************************************************/

#include "user.h"

typedef struct tagBUTN
  {
    WND    wnd;
    BYTE   buttonState;
    HANDLE hFont;
#ifdef DBCS_IME
    // Backup previous IME status - Yukini
    BYTE   bImeStatus;
#endif
  } BUTN;

typedef BUTN *PBUTN;

/* CalcBtnRect codes */
#define CBR_CLIENTRECT	    0
#define CBR_CHECKBOX	    1
#define CBR_CHECKTEXT	    2
#define CBR_GROUPTEXT	    3
#define CBR_GROUPFRAME	    4
#define CBR_PUSHBUTTON	    5

/* These values are assumed for bit shifting operations */
#define BFCHECK	    0x0003
#define BFSTATE	    0x0004
#define BFFOCUS	    0x0008
#define BFINCLICK   0x0010	/* Inside click code */
#define BFCAPTURED  0x0020	/* We have mouse capture */
#define BFMOUSE	    0x0040	/* Mouse-initiated */
#define BFDONTCLICK 0x0080	/* Don't check on get focus */

/* #define BUTTONSTATE(hwnd)   (*((BYTE *)(hwnd + 1)))*/
#define BUTTONSTATE(hwnd)   (((PBUTN)hwnd)->buttonState)
#define WBUTTONSTYLE(hwnd)  ((LOBYTE(hwnd->style)) & (LOWORD(~BS_LEFTTEXT)))
#define BUTTONSTYLE(hwnd)   ((LOBYTE(hwnd->style)) & (LOBYTE(~BS_LEFTTEXT)))

HBRUSH hbrBtn;

/* Put into code segment since we only access this as read-only from this
 * segment.
 */
char CODESEG mpStyleCbr[] =
  {
    CBR_PUSHBUTTON,	/* BS_PUSHBUTTON      */
    CBR_PUSHBUTTON,	/* BS_DEFPUSHBUTTON   */
    CBR_CHECKTEXT,	/* BS_CHECKBOX	      */
    CBR_CHECKTEXT,	/* BS_AUTOCHECKBOX    */
    CBR_CHECKTEXT,	/* BS_RADIOBUTTON     */
    CBR_CHECKTEXT,	/* BS_3STATE	      */
    CBR_CHECKTEXT,	/* BS_AUTO3STATE      */
    CBR_GROUPTEXT,	/* BS_GROUPBOX	      */
    CBR_CLIENTRECT,	/* BS_USERBUTTON      */
    CBR_CHECKTEXT,	/* BS_AUTORADIOBUTTON */
    CBR_CLIENTRECT,	/* BS_PUSHBOX	      */
    CBR_CLIENTRECT,	/* BS_OWNERDRAW	      */
  };


/*--------------------------------------------------------------------------*/
/*									    */
/*  BtnInitDC() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR _fastcall BtnInitDC(HWND hwnd, HDC hdc)
{
  RECT rectClient;

  /* Set BkMode before getting brush so that the app can change it to
   * transparent if it wants.  
   */
  SetBkMode(hdc, OPAQUE);

  hbrBtn = GetControlBrush(hwnd, hdc, CTLCOLOR_BTN);

  /* Select in the user's font if set, and save the old font so that we can
   * restore it when we release the dc.  
   */
  if (((PBUTN)hwnd)->hFont)
      SelectObject(hdc, ((PBUTN)hwnd)->hFont);

  /* Clip output to the window rect if needed.
   */
  if (BUTTONSTYLE(hwnd) != BS_PUSHBUTTON &&
      BUTTONSTYLE(hwnd) != BS_DEFPUSHBUTTON &&
      BUTTONSTYLE(hwnd) != BS_GROUPBOX)
    {
      GetClientRect(hwnd, &rectClient);
      IntersectClipRect(hdc,rectClient.left, rectClient.top,
                        rectClient.right, rectClient.bottom);
    }
}





/*--------------------------------------------------------------------------*/
/*									    */
/*  BtnGetDC() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HDC NEAR _fastcall BtnGetDC(HWND hwnd)
{
  register HDC hdc;

  if (TestWF(hwnd, WFVISIBLE))
    {
      hdc = GetDC(hwnd);
      BtnInitDC(hwnd, hdc);

      return(hdc);
    }

  return(NULL);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  BtnReleaseDC() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
void NEAR _fastcall BtnReleaseDC(HWND hwnd, HDC hdc)
{
   if (((PBUTN)hwnd)->hFont)
       SelectObject(hdc, hFontSys);

   ReleaseDC(hwnd, hdc);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  BtnGetTextExtent() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

DWORD NEAR PASCAL BtnGetTextExtent(HDC hdc, LPSTR lpstr, int cch)
/* Best code savings with no reg vars */
{
  /* For old apps, we need to compute the length as if the "&" characters
   * were not there, since we strip them out in BtnTextOut.  So, just use
   * PSMGetTextExtent for both.
   */

  return(PSMGetTextExtent(hdc, lpstr, cch));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CalcBtnRect() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL CalcBtnRect(register HWND hwnd, register HDC hdc, 
                             LPRECT lprc, int code)
{
  int  cch;
  LONG extent;
  LPSTR lpName;

  GetClientRect(hwnd, lprc);

  switch (code)
    {
      case CBR_PUSHBUTTON:
	  /* Account for the shades in the bottom and right edges of buttons 
	   */
	  lprc->right -= (cxBorder << 1);
	  lprc->bottom -= (cyBorder << 1);
	  break;

      case CBR_CHECKBOX:
	  lprc->top += ((lprc->bottom - lprc->top - oemInfoMono.cybmpChk) / 2);
	  if (hwnd->style & (LOWORD(BS_LEFTTEXT)))
	      lprc->left = lprc->right - oemInfoMono.cxbmpChk;
	  break;

      case CBR_CHECKTEXT:
	  if (!(hwnd->style & (LOWORD(BS_LEFTTEXT))))
	      lprc->left += oemInfoMono.cxbmpChk + 4;
	  else
	      lprc->left += cxBorder;
	  break;

      case CBR_GROUPTEXT:
	  if (!hwnd->hName)
	      goto EmptyRect;

#ifndef PMODE
	  GlobalLock(hWinAtom);
#endif
	  lpName = TextPointer(hwnd->hName);
	  cch = lstrlen(lpName);
	  if (!cch)
	    {
#ifndef PMODE
	      GlobalUnlock(hWinAtom);
#endif
EmptyRect:
	      SetRectEmpty(lprc);
	      break;
	    }

	  extent = BtnGetTextExtent(hdc, lpName, cch);
	  lprc->left  += cxSysFontChar - cxBorder;
	  lprc->right  = lprc->left + LOWORD(extent) + 4;
	  lprc->bottom = lprc->top  + HIWORD(extent) + 4;
#ifndef PMODE
	  GlobalUnlock(hWinAtom);
#endif
	  break;

      case CBR_GROUPFRAME:
	  extent = BtnGetTextExtent(hdc, (LPSTR)szOneChar, 1);
	  lprc->top += ((int)HIWORD(extent) / 2);
	  break;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetBtnCapture() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR _fastcall SetBtnCapture(register HWND hwnd, WORD codeMouse)
{
  BUTTONSTATE(hwnd) |= codeMouse;

  if (!(BUTTONSTATE(hwnd) & BFCAPTURED))
    {
      BUTTONSTATE(hwnd) |= BFCAPTURED;
      SetCapture(hwnd);

      /* To prevent redundant CLICK messages, we set the INCLICK bit so
       * the WM_SETFOCUS code will not do a NotifyParent(BN_CLICKED).
       */
      BUTTONSTATE(hwnd) |= BFINCLICK;
      SetFocus(hwnd);
      BUTTONSTATE(hwnd) &= ~BFINCLICK;
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  BtnOwnerDrawNotify() -	  				            */
/*									    */
/*--------------------------------------------------------------------------*/
void NEAR PASCAL BtnOwnerDrawNotify(register HWND hwnd, HDC hdc,
                                    WORD itemAction, WORD itemState)
{
  DRAWITEMSTRUCT drawItemStruct;

  drawItemStruct.CtlType    = ODT_BUTTON;
  drawItemStruct.CtlID      = (WORD)hwnd->hMenu;
  drawItemStruct.itemAction = itemAction;
  drawItemStruct.itemState  = itemState |
                               (TestWF(hwnd, WFDISABLED) ? ODS_DISABLED : 0);
  drawItemStruct.hwndItem   = hwnd;
  drawItemStruct.hDC        = hdc;
  GetClientRect(hwnd, (LPRECT)(&drawItemStruct.rcItem));
  drawItemStruct.itemData   = 0L;

  /* Send a WM_DRAWITEM message to the parent */
  SendMessage(hwnd->hwndParent, WM_DRAWITEM, (WPARAM)(WORD)hwnd->hMenu,
	      (LPARAM)((LPDRAWITEMSTRUCT)&drawItemStruct));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NotifyParent() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
//Removed _fastcall keyword. Coreldraw 2.0 and 2.01L corrupt return
//address of SendMessage call if _fastcall used. Bug #11018 win31.bug

void NEAR PASCAL NotifyParent(register HWND hwnd, register WORD code)

{
  SendMessage(hwnd->hwndParent, 
	      WM_COMMAND, 
	      (WPARAM)(WORD)hwnd->hMenu,
	      MAKELPARAM(hwnd, code));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ReleaseBtnCapture() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ReleaseBtnCapture(HWND hwnd, BOOL fCheck)
{
  register HWND hwndT;
  WORD		check;
  BOOL          fNotifyParent = FALSE;
  
  if (BUTTONSTATE(hwnd) & BFSTATE)
    {
      SendMessage(hwnd, BM_SETSTATE, FALSE, 0L);
      if (fCheck)
	{
	  switch (BUTTONSTYLE(hwnd))
	    {
	      case BS_AUTOCHECKBOX:
	      case BS_AUTO3STATE:
		  check = (BUTTONSTATE(hwnd) & BFCHECK) + 1;

		  if (check > (WORD)(BUTTONSTYLE(hwnd) == BS_AUTO3STATE ? 2 : 1))
		      check = 0;

		  SendMessage(hwnd, BM_SETCHECK, (WPARAM)check, 0L);
		  break;

	      case BS_AUTORADIOBUTTON:
		  hwndT = hwnd;
		  do
		    {
		      if ((WORD)(DWORD)SendMessage(hwndT, WM_GETDLGCODE, 0, 0L) &
			        DLGC_RADIOBUTTON)
			  SendMessage(hwndT, BM_SETCHECK, (WPARAM)(BOOL)(hwnd==hwndT), 0L);

		      hwndT = GetNextDlgGroupItem(hwndT->hwndParent, 
			                          hwndT, FALSE);
		    }
		  while (hwndT != hwnd);
	    }

	  fNotifyParent = TRUE;
	}
    }

  if (BUTTONSTATE(hwnd) & BFCAPTURED)
    {
      BUTTONSTATE(hwnd) &= ~(BFCAPTURED | BFMOUSE);
      ReleaseCapture();
    }

  if (fNotifyParent) {
      DONTREVALIDATE();
      /* We have to do the notification after setting the buttonstate bits
       * because an app may destroy the window/button in response to the btn
       * click and we would overwrite some memory... GP Fault city. 
       */
      NotifyParent(hwnd, BN_CLICKED);    
  }

}


/*--------------------------------------------------------------------------*/
/*									    */
/*  BtnTextOut() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL BtnTextOut(HDC hdc, int xLeft, int yTop, 
                            LPSTR lpsz, int cch)
{
  /* Best code savings with no register variables.*/
  PSMTextOut(hdc, xLeft, yTop, lpsz, cch);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  BtnGrayStringTextOut() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK BtnGrayStringTextOut(register HDC hdc, LPSTR lpstr, int cch)
/*  effects: This function is used as the target of the function called by
 *  GrayString.	 It simply does a BtnTextOut into the hdc specified.
 *  This function handles strings with a prefix character.
 */
{

  BtnTextOut(hdc, 0, 0, lpstr, cch);

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawBtnText() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DrawBtnText(HDC hdc, register HWND hwnd, 
                            BOOL dbt, BOOL fDepress)
{
  RECT	       rc;
  RECT	       rcClient;
  int	       cbr;
  int	       cch;
  HBRUSH       hbr = NULL;
  register int x;
  int	       y;
  int	       temp;
  LONG	       extent;
  DWORD        textColorSave;
  DWORD        bkColorSave;
  LPSTR        lpName;
  TEXTMETRIC   textMetric;
  BOOL         fPushButton = (BUTTONSTYLE(hwnd) == BS_PUSHBUTTON ||
                              BUTTONSTYLE(hwnd) == BS_DEFPUSHBUTTON);
  
  if (dbt == DBT_FOCUS && BUTTONSTYLE(hwnd) == BS_GROUPBOX)
      return;

  if (!hwnd->hName && BUTTONSTYLE(hwnd)!=BS_OWNERDRAW)
      return;

  if (BUTTONSTYLE(hwnd) > sizeof(mpStyleCbr))
      DebugErr(DBF_ERROR, "Invalid button style");
  
  if (BUTTONSTYLE(hwnd) != BS_OWNERDRAW)
    {
      lpName = TextPointer(hwnd->hName);
      cch = lstrlen(lpName);
      extent = BtnGetTextExtent(hdc, lpName, cch);
    }
  else
      lpName = NULL;

  cbr = mpStyleCbr[BUTTONSTYLE(hwnd)];

  CalcBtnRect(hwnd, hdc, &rc, cbr);

   x = rc.left;
   if (cbr != CBR_CHECKTEXT)
   {
      x += (int) (rc.right - rc.left - LOWORD(extent)) / 2;

      if (  (x < rc.left) && ((BUTTONSTYLE(hwnd) == BS_PUSHBUTTON)   ||
                              (BUTTONSTYLE(hwnd) == BS_DEFPUSHBUTTON)   )  )
         /*
         ** The text is too long for the button, clip it so no text
         ** is written outside the button
         */
         IntersectClipRect(hdc,rc.left, rc.top, rc.right, rc.bottom);
   }

  GetTextMetrics(hdc, (LPTEXTMETRIC)&textMetric);
  y = rc.top + (int)(rc.bottom - rc.top - textMetric.tmAscent) / 2;

  /* Draw Button Text. */
  if (dbt & DBT_TEXT)
    {
      /* Note that this isn't called for OWNERDRAW or USERDRAWBUTTONS (since
       * the draw message is trapped earlier) so we don't worry about telling
       * the parent to do any drawing here.  
       */

      if (fDepress)
        {
          x += 1;
          y += 1;
        }

      if (TestWF(hwnd, WFDISABLED) && 
	     (!sysColors.clrGrayText || 
              (sysColors.clrGrayText == sysColors.clrBtnFace)))
        {
          /* If we are disabled and there is no solid gray we need to use
	   * GrayString to show a disabled button. Also, if the button face
	   * color is the same as a solid gray color, we need to use gray
	   * string. This occurs on vga... 
	   */

          if (fPushButton)
	    {
              textColorSave = SetTextColor(hdc, sysColors.clrBtnText);
	      bkColorSave   = SetBkColor(hdc, sysColors.clrBtnFace);
              hbr = sysClrObjects.hbrBtnText;
            }

	  /* Use GrayString for buttons if there is no solid gray or if the
	   * button face and grayed button text colors are the same. 
	   */
	  IGrayString(hdc, hbr, (GRAYSTRINGPROC)BtnGrayStringTextOut,
		     (LPARAM)lpName, cch, x, y, 0, 0);

	  if (fPushButton)
            {
              SetTextColor(hdc, textColorSave);
	      SetBkColor(hdc, bkColorSave);
            }
        }
      else
	{
	  if (TestWF(hwnd, WFDISABLED))
              textColorSave = SetTextColor(hdc, sysColors.clrGrayText);

          if (fPushButton)
            {
	      if (!TestWF(hwnd, WFDISABLED))		    
                  textColorSave = SetTextColor(hdc, sysColors.clrBtnText);
              SetBkMode(hdc, TRANSPARENT);
            }

	  BtnTextOut(hdc, x, y, lpName, cch);

	  if (TestWF(hwnd, WFDISABLED) || fPushButton)
              SetTextColor(hdc, textColorSave);

          SetBkMode(hdc, OPAQUE);
	}
    }


  /* Draw Button Focus. */
  /* 
   * This can get called for OWNERDRAW and USERDRAW buttons. However, only
   * OWNERDRAW buttons let the owner change the drawing of the focus button.
   */
  if (dbt & DBT_FOCUS)
      if (BUTTONSTYLE(hwnd) == BS_OWNERDRAW)
        {
          /* For ownerdraw buttons, this is only called in response to a
	   * WM_SETFOCUS or WM_KILL FOCUS message.  So, we can check the new
	   * state of the focus by looking at the BUTTONSTATE bits which are
	   * set before this procedure is called.  
	   */
          BtnOwnerDrawNotify(hwnd, hdc, ODA_FOCUS,
                            (BUTTONSTATE(hwnd) & BFFOCUS ? ODS_FOCUS : 0) |
                            (BUTTONSTATE(hwnd) & BFSTATE ? ODS_SELECTED : 0));
        }
      else
        {
          GetClientRect(hwnd, &rcClient);

          if ((rc.top = y - cyBorder) < 0)
              rc.top = 0;
          if ((rc.bottom = rc.top + (cyBorder << 1) + 
		  HIWORD(extent) + cyBorder) > rcClient.bottom)
	      rc.bottom = rcClient.bottom;

          /* Don't draw the grey frame in the push button outline. */
          if (fPushButton)
            {
              /* Check value of fHires so that things look ok on cga display
	       * and focus rect doesn't overwrite the button text 
	       */
	      if(rc.top < (temp = cyBorder * (fHires ? 3: 2)))
		  rc.top = temp;
              if ((temp = rcClient.bottom - (cyBorder << 2)) < rc.bottom)
	          rc.bottom = temp;
            }

          if ((rc.left = x - (cxBorder << 1)) < 0)
              rc.left = 0;
          rc.right = rc.left + (cxBorder << 2) + LOWORD(extent);

          if (rc.right > rcClient.right)
              rc.right = rcClient.right;
          
          if (fDepress)
              OffsetRect(&rc, 1, 1);

          DrawFocusRect(hdc, (BUTTONSTYLE(hwnd) == BS_USERBUTTON) ?
		                  (LPRECT)&rcClient :
			          (LPRECT)&rc);
        }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawCheck() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL DrawCheck(HDC hdc, register HWND hwnd)

{
  RECT          rc;
  int           ibm;
  register int  cxOff;
  HBRUSH        hbr;
  LOGBRUSH      logbrush;
  LONG          textColor;

  CalcBtnRect(hwnd, hdc, (LPRECT)&rc, CBR_CHECKBOX);

  ibm = 0;
  switch (BUTTONSTYLE(hwnd))
    {
      case BS_AUTORADIOBUTTON:
      case BS_RADIOBUTTON:
	  ibm = 1;
	  break;

      case BS_3STATE:
      case BS_AUTO3STATE:
	  if ((BUTTONSTATE(hwnd) & BFCHECK) == 2)
	      ibm = 2;
    }

  cxOff = (((BUTTONSTATE(hwnd) & BFCHECK) ? 1 : 0) |
            ((BUTTONSTATE(hwnd) & BFSTATE) ? 2 : 0) ) * oemInfoMono.cxbmpChk;

  /* Button bitmap now stored as one long row. */
  cxOff += (ibm * oemInfoMono.bmbtnbmp.cx);

  /* Fill in this area with background brush. */
  rc.right = rc.left + oemInfoMono.cxbmpChk;
  rc.bottom = rc.top + oemInfoMono.cybmpChk;

  PaintRect(hwnd->hwndParent, hwnd, hdc, hbrBtn, (LPRECT)&rc);

  if ((textColor = GetTextColor(hdc)) != sysColors.clrWindowText)
    {
      /* In case the app changed the text color in the CTLCOLOR message, we
       * need to draw the check box using the new foreground color. 
       */
      logbrush.lbStyle = BS_SOLID;
      logbrush.lbColor = textColor;
      logbrush.lbHatch = 0;
      hbr = CreateBrushIndirect(&logbrush);
    }
  else
      hbr = NULL;

  BltColor(hdc, hbr, hdcMonoBits, rc.left, rc.top,
	   oemInfoMono.cxbmpChk, oemInfoMono.cybmpChk,
	   resInfoMono.dxCheckBoxes+cxOff, 0, TRUE);
  if (hbr)
      DeleteObject(hbr);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawNewState() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL DrawNewState(register HDC hdc, register HWND hwnd, BOOL sOld)
{
  RECT rc;

  if (sOld != (BOOL)(BUTTONSTATE(hwnd) & BFSTATE))
    {
      switch (BUTTONSTYLE(hwnd))
	{
	  case BS_GROUPBOX:
	      break;

	  case BS_PUSHBUTTON:
	  case BS_DEFPUSHBUTTON:
	  case BS_PUSHBOX:
	      GetClientRect(hwnd, &rc);
	      DrawPushButton(hdc, (LPRECT)&rc, WBUTTONSTYLE(hwnd), 
				 (BUTTONSTATE(hwnd) & BFSTATE), hbrBtn, hwnd);
              DrawBtnText(hdc, hwnd, DBT_TEXT, BUTTONSTATE(hwnd) & BFSTATE);
              if (BUTTONSTATE(hwnd)&BFFOCUS)
                  DrawBtnText(hdc, hwnd, DBT_FOCUS,
                              BUTTONSTATE(hwnd) & BFSTATE);
	      break;

	  default:
	      DrawCheck(hdc, hwnd);
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ButtonPaint() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ButtonPaint(register HWND hwnd, register HDC hdc)
{
  WORD	 bsWnd;
  RECT	 rc;
  HBRUSH hbrBtnSave;

  /* Don't do all this if the control isn't visible. */
  if (!TestWF(hwnd, WFVISIBLE))
      return;

  GetClientRect(hwnd, &rc);
  
  if ((bsWnd=BUTTONSTYLE(hwnd)) != BS_GROUPBOX &&
       bsWnd != BS_OWNERDRAW)
      PaintRect(hwnd->hwndParent, hwnd, hdc, hbrBtn, (LPRECT)&rc);

  UnrealizeObject(hbrBtn);
  hbrBtnSave = SelectObject(hdc, hbrBtn);

  switch (bsWnd)
    {
      case BS_PUSHBUTTON:
      case BS_DEFPUSHBUTTON:
          /* GetClientRect(hwnd, &rc);*/
	  DrawPushButton(hdc, 
		         (LPRECT)&rc, 
			 TestWF(hwnd, WFDISABLED) ? LOWORD(BS_PUSHBUTTON) : 
				                    bsWnd, 
			 (BUTTONSTATE(hwnd)&BFSTATE), hbrBtn, hwnd);
           DrawBtnText(hdc, hwnd, DBT_TEXT, BUTTONSTATE(hwnd) & BFSTATE);
           if (BUTTONSTATE(hwnd)&BFFOCUS)
               DrawBtnText(hdc, hwnd, DBT_FOCUS,
                              BUTTONSTATE(hwnd) & BFSTATE);
	  break;

      case BS_PUSHBOX:
          DrawBtnText(hdc, hwnd, 
    	              DBT_TEXT | 
                      (BUTTONSTATE(hwnd) & BFFOCUS ? DBT_FOCUS : 0),
                      FALSE);
	  DrawNewState(hdc, hwnd, 0);
	  break;

      case BS_CHECKBOX:
      case BS_RADIOBUTTON:
      case BS_AUTORADIOBUTTON:
      case BS_3STATE:
      case BS_AUTOCHECKBOX:
      case BS_AUTO3STATE:
          DrawBtnText(hdc, hwnd, 
		      DBT_TEXT | 
                      (BUTTONSTATE(hwnd) & BFFOCUS ? DBT_FOCUS : 0),
                      FALSE);
	  DrawCheck(hdc, hwnd);
	  break;

      case BS_USERBUTTON:
	  NotifyParent(hwnd, BN_PAINT);

	  if (BUTTONSTATE(hwnd) & BFSTATE)
	      NotifyParent(hwnd, BN_HILITE);
	  if (TestWF(hwnd, WFDISABLE))
	      NotifyParent(hwnd, BN_DISABLE);
	  if (BUTTONSTATE(hwnd) & BFFOCUS)
              DrawBtnText(hdc, hwnd, DBT_FOCUS, FALSE);

	  break;

      case BS_OWNERDRAW:
          BtnOwnerDrawNotify(hwnd, hdc, ODA_DRAWENTIRE,
                             (BUTTONSTATE(hwnd) & BFFOCUS ? ODS_FOCUS : 0) |
                             (BUTTONSTATE(hwnd) & BFSTATE ? ODS_SELECTED : 
				                            0));
          break;

      case BS_GROUPBOX:
	  CalcBtnRect(hwnd, hdc, (LPRECT)&rc, CBR_GROUPFRAME);
	  DrawFrame(hdc, (LPRECT)&rc, 1, DF_WINDOWFRAME);
	  CalcBtnRect(hwnd, hdc, (LPRECT)&rc, CBR_GROUPTEXT);
	  PaintRect(hwnd->hwndParent, hwnd, hdc, hbrBtn, (LPRECT)&rc);
          /* FillRect(hdc, (LPRECT)&rc, hbrBtn);*/
          DrawBtnText(hdc, hwnd, DBT_TEXT, FALSE);
	  break;
    }

  if (hbrBtnSave)
      SelectObject(hdc, hbrBtnSave);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ButtonWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* WndProc for buttons, check boxes, etc. */

LRESULT CALLBACK ButtonWndProc(register HWND hwnd, WORD message,
			     register WPARAM wParam, LPARAM lParam)

{
  WORD	      bsWnd;
  BOOL	      sOld;
  RECT	      rc;
  HDC	      hdc;
  PAINTSTRUCT ps;

  bsWnd = BUTTONSTYLE(hwnd);

  switch (message)
    {
      case WM_NCCREATE:
          if (bsWnd == BS_USERBUTTON && TestWF(hwnd, WFWIN31COMPAT))
            {
              /* BS_USERBUTTON is no longer allowed for 3.1 and beyond. Just
	       * turn to normal push button
	       */
              hwnd->style &= ~BS_USERBUTTON;

              DebugErr(DBF_WARNING, "BS_USERBUTTON no longer supported");
            }
          goto CallDWP;

      case WM_NCHITTEST:
	  if (bsWnd == BS_GROUPBOX)
	      return((LRESULT)(LONG)-1);       /* HTTRANSPARENT */
	  else
	      goto CallDWP;

      case WM_ERASEBKGND:
          if (bsWnd == BS_OWNERDRAW)
            {
              /* Handle erase background for owner draw buttons. 
	       */
              GetClientRect(hwnd, &rc);
              PaintRect(hwnd->hwndParent, 
                        hwnd, (HDC)wParam, NULL, (LPRECT)&rc);
            }
	  /* Do nothing for other buttons, but don't let DefWndProc() do it
	   * either.  It will be erased in ButtonPaint().  
	   */
	  return((LRESULT)(LONG)TRUE);

      case WM_PAINT:
	  /* If wParam != NULL, then this is a subclassed paint. */
	  if ((hdc = (HDC)wParam) == NULL)
	      hdc = BeginPaint(hwnd, (PAINTSTRUCT FAR *)&ps);

          /*
           * Make sure old display drivers don't get paints if the rectangle
           * is empty - they may not clip correctly.  Breaks MSMONEY (9897).
           */
	  if ((oemInfo.DispDrvExpWinVer > VER30) ||
              !IsRectEmpty(&ps.rcPaint)) {

              BtnInitDC(hwnd, hdc);
              ButtonPaint(hwnd, hdc);

              // Release the font which may have been loaded by BtnInitDC.
              if (((PBUTN)hwnd)->hFont)
                  SelectObject(hdc, hFontSys);
          }

	  if (wParam == NULL)
	      EndPaint(hwnd, (PAINTSTRUCT FAR *)&ps);
	  break;

      case WM_SETFOCUS:
#ifdef DBCS_IME
#ifdef JAPAN
	  CheckKatanaInstalled(hwnd);  // detect old version of Katana
	  /* when button gets focus,IME should be INACTIVE */
	  ((PBUTN)hwnd)->bImeStatus = EnableIME( NULL, FALSE );
#endif
#ifdef KOREA
	/* when button gets focus,IME should be INACTIVE */
        EnableIME( NULL, FALSE );       /* set IME to be enabled */
#endif
// TAIWAN doesn't need this
#endif
	  BUTTONSTATE(hwnd) |= BFFOCUS;
	  if ((hdc = BtnGetDC(hwnd)) != NULL)
	    {
              DrawBtnText(hdc, hwnd, DBT_FOCUS, FALSE);
	      BtnReleaseDC(hwnd, hdc);
	    }

	  if (!(BUTTONSTATE(hwnd) & BFINCLICK))
	    {
	      switch (bsWnd)
		{
		  case BS_RADIOBUTTON:
		  case BS_AUTORADIOBUTTON:
		      if (!(BUTTONSTATE(hwnd) & BFDONTCLICK))
			{
			  if (!(BUTTONSTATE(hwnd) & BFCHECK)) {
			      NotifyParent(hwnd, BN_CLICKED);
                              // Make sure window still exists.
                              if (!IsWindow(hwnd))
                                  return (0L);
                          }
			  break;
			}
		      /*** FALL THRU ***/

		  default:
		      break;
		}
	    }
	  break;

      case WM_KILLFOCUS:
#if defined(DBCS_IME) && !defined(TAIWAN)
	  /* if button lose focus, restore IME state */
	  EnableIME( NULL, ((PBUTN)hwnd)->bImeStatus );
#endif
	  if (BUTTONSTATE(hwnd) & BFMOUSE)
              /* If for some reason we are killing the focus, and we have the
	       * mouse captured, don't notify the parent we got clicked.  This
	       * breaks Omnis Quartz otherwise. 
	       */
              SendMessage(hwnd, BM_SETSTATE, FALSE, 0L);

	  ReleaseBtnCapture(hwnd, TRUE);
          // Make sure window still exists.
          if (!IsWindow(hwnd))
              break;
	  BUTTONSTATE(hwnd) &= ~BFFOCUS;
	  if ((hdc = BtnGetDC(hwnd)) != NULL)
	    {
              DrawBtnText(hdc, hwnd, DBT_FOCUS, FALSE);
	      BtnReleaseDC(hwnd, hdc);
	    }
#if 0
          if (BUTTONSTYLE(hwnd) == BS_PUSHBUTTON ||
              BUTTONSTYLE(hwnd) == BS_DEFPUSHBUTTON)
#endif
              /* Since the bold border around the defpushbutton is done by
                 someone else, we need to invalidate the rect so that the
                 focus rect is repainted properly. */
              InvalidateRect(hwnd, NULL, FALSE);
	  break;

      /* Double click messages are recognized for BS_RADIOBUTTON,
       * BS_USERBUTTON, and BS_OWNERDRAW sytles. For all other buttons, 
       * double click is handled like a normal button down.
       */
      case WM_LBUTTONDBLCLK:
	  switch (bsWnd)
	    {
	      case BS_USERBUTTON:
	      case BS_RADIOBUTTON:
	      case BS_OWNERDRAW:
		  NotifyParent(hwnd, BN_DOUBLECLICKED);
		  break;

	      default:
		  goto btnclick;
	    }
	  break;

      case WM_LBUTTONUP:
	  if (BUTTONSTATE(hwnd) & BFMOUSE)
              // WARNING: hwnd is history after this call!
	      ReleaseBtnCapture(hwnd, TRUE);
	  break;

      case WM_MOUSEMOVE:
	  if (!(BUTTONSTATE(hwnd) & BFMOUSE))
	      break;
	  /*** FALL THRU ***/

      case WM_LBUTTONDOWN:
btnclick:
	  SetBtnCapture(hwnd, BFMOUSE);
	  GetClientRect(hwnd, &rc);
	  SendMessage(hwnd, 
		      BM_SETSTATE, 
		      (WPARAM)PtInRect((LPRECT)&rc, MAKEPOINT(lParam)), 0L);
	  break;

      case WM_CHAR:
	  if (BUTTONSTATE(hwnd) & BFMOUSE)
              goto CallDWP;

          if (bsWnd != BS_CHECKBOX && bsWnd != BS_AUTOCHECKBOX)
              goto CallDWP;

	  switch ((WORD)wParam)
            {
               case '+':
               case '=':
                  SetBtnCapture(hwnd, 0);
		  SendMessage(hwnd, BM_SETCHECK, (WPARAM)TRUE, 0L);
                  // WARNING: hwnd is history after this call!
	          ReleaseBtnCapture(hwnd, TRUE);
                  break;

               case '-':
                  SetBtnCapture(hwnd, 0);
	          SendMessage(hwnd, BM_SETCHECK, FALSE, 0L);
                  // WARNING: hwnd is history after this call!
	          ReleaseBtnCapture(hwnd, TRUE);
                  break;

               default:
                  goto CallDWP;
            }
          break;

      case BM_CLICK:
	  SendMessage(hwnd, WM_LBUTTONDOWN, 0, 0L);
	  SendMessage(hwnd, WM_LBUTTONUP, 0, 0L);
	  /*** FALL THRU ***/

      case WM_KEYDOWN:
	  if (BUTTONSTATE(hwnd) & BFMOUSE)
	      break;

	  switch ((WORD)wParam)
            {
               case VK_SPACE:
      	          SetBtnCapture(hwnd, 0);
		  SendMessage(hwnd, BM_SETSTATE, (WPARAM)TRUE, 0L);
                  break;

               default:
                  // WARNING: hwnd is history after this call!
	          ReleaseBtnCapture(hwnd, FALSE);
            }
	  break;

      case WM_KEYUP:
      case WM_SYSKEYUP:
	  if (BUTTONSTATE(hwnd) & BFMOUSE)
	      goto CallDWP;

	  /* Don't cancel the capture mode on the up of the tab in case the
	   * guy is overlapping tab and space keys.
	   */
	  if ((WORD)wParam == VK_TAB)
	      goto CallDWP;

          // WARNING: hwnd is history after this call!
	  ReleaseBtnCapture(hwnd, ((WORD)wParam == VK_SPACE));

	  if (message == WM_SYSKEYUP && IsWindow(hwnd))
	      goto CallDWP;

	  break;

      case BM_GETSTATE:
	  return((LRESULT)(LONG)BUTTONSTATE(hwnd));

      case BM_SETSTATE:
	  sOld = (BUTTONSTATE(hwnd) & BFSTATE);
	  if (wParam)
	      BUTTONSTATE(hwnd) |= BFSTATE;
	  else
	      BUTTONSTATE(hwnd) &= ~BFSTATE;

	  if ((hdc = BtnGetDC(hwnd)) != NULL)
	    {
	      if (bsWnd == BS_USERBUTTON)
		  NotifyParent(hwnd, (wParam ? BN_HILITE : BN_UNHILITE));
              else if (bsWnd == BS_OWNERDRAW)
	             {
		       if (sOld != (BOOL)(BUTTONSTATE(hwnd) & BFSTATE))
                           /* Only notify for drawing if state has changed..*/
                           BtnOwnerDrawNotify(hwnd, hdc, ODA_SELECT, 
                                 (BUTTONSTATE(hwnd)&BFFOCUS ? ODS_FOCUS : 0) |
                                 (wParam ? ODS_SELECTED : 0));
                     }
	      else
		  DrawNewState(hdc, hwnd, sOld);

	      BtnReleaseDC(hwnd, hdc);
	    }
	  break;

      case BM_GETCHECK:
	  return((LRESULT)(LONG)(BUTTONSTATE(hwnd) & BFCHECK));

      case BM_SETCHECK:
	  switch (bsWnd)
	    {
	      case BS_RADIOBUTTON:
	      case BS_AUTORADIOBUTTON:
		  if (wParam)
		      hwnd->style |= WS_TABSTOP;
		  else
		      hwnd->style &= ~WS_TABSTOP;
		  /*** FALL THRU ***/

	      case BS_CHECKBOX:
	      case BS_AUTOCHECKBOX:
		  if (wParam)
		      wParam = (WPARAM)1;
		  goto CheckIt;

	      case BS_3STATE:
	      case BS_AUTO3STATE:
		  if ((WORD)wParam > 2)
		      wParam = (WPARAM)2;
CheckIt:
		  if ((WORD)(BUTTONSTATE(hwnd) & BFCHECK) != (WORD)wParam)
		    {
		      BUTTONSTATE(hwnd) = (BYTE)((BUTTONSTATE(hwnd) & ~BFCHECK)
					   | (WORD)wParam);
		      if ((hdc = BtnGetDC(hwnd)) != NULL)
			{
			  DrawCheck(hdc, hwnd);
			  BtnReleaseDC(hwnd, hdc);
			}
		    }
		  break;
	    }
	  break;

      case BM_SETSTYLE:
	  LOWORD(hwnd->style) = (WORD)wParam;
	  if (lParam)
	      InvalidateRect(hwnd, (LPRECT)NULL, TRUE);
	  break;

      case WM_GETDLGCODE:
	      switch (bsWnd)
	      {
	      case BS_DEFPUSHBUTTON:
		  wParam = (WPARAM)DLGC_DEFPUSHBUTTON;
		  break;

	      case BS_PUSHBUTTON:
	      case BS_PUSHBOX:
		  wParam = (WPARAM)DLGC_UNDEFPUSHBUTTON;
		  break;

	      case BS_AUTORADIOBUTTON:
	      case BS_RADIOBUTTON:
		  wParam = (WPARAM)DLGC_RADIOBUTTON;
		  break;

	      case BS_GROUPBOX:
		  return((LRESULT)(LONG)DLGC_STATIC);

	      case BS_CHECKBOX:
	      case BS_AUTOCHECKBOX:
		  /*
		  ** If this is a char that is either '=/+' or '-', we want it
		  */
		  if ((lParam && ((LPMSG)lParam)->message == WM_CHAR) &&
			((WORD)wParam == '=' || (WORD)wParam == '+' || (WORD)wParam == '-')  )
		     wParam = (WPARAM)DLGC_WANTCHARS;
		  else
		     wParam = 0;
		  break;

	      default:
		  wParam = 0;
	      }

	 return((LRESULT)(LONG)((WORD)wParam | DLGC_BUTTON));

      case WM_SETTEXT:
	  /*
	  ** In case the new group box name is longer than the old
	  ** name, this paints over the old name before repainting 
	  ** the group box with the new name
	  */      
	  if ((bsWnd == BS_GROUPBOX) && ((hdc = BtnGetDC(hwnd)) != NULL))
	  {
	      CalcBtnRect(hwnd, hdc, &rc, CBR_GROUPTEXT);
	      InvalidateRect(hwnd, &rc, TRUE);
	      PaintRect(hwnd->hwndParent, hwnd, hdc, NULL, &rc);

	      BtnReleaseDC(hwnd, hdc);
	  }
	  DefSetText(hwnd, (LPSTR)lParam);
		  
	  
	  /** FALL THRU **/

      case WM_ENABLE:
	  if ((hdc = BtnGetDC(hwnd)) != NULL)
	    {
	      ButtonPaint(hwnd, hdc);
	      BtnReleaseDC(hwnd, hdc);
	    }
	  break;

      case WM_SETFONT:
          /* wParam - handle to the font 
             lParam - if true, redraw else don't */
	  ((PBUTN)hwnd)->hFont = (HFONT)wParam;
	  if ((BOOL)LOWORD(lParam) && IsVisible(hwnd, TRUE))
            {
              InvalidateRect(hwnd, NULL, TRUE);
	      /*UpdateWindow(hwnd);*/
            }
          break;

      case WM_GETFONT:
          return((LRESULT)(DWORD)(WORD)((PBUTN)hwnd)->hFont);

      default:
CallDWP:
	  return(DefWindowProc(hwnd, message, wParam, lParam));
    }

  return(0L);
}
