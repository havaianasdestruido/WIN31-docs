/* combo.c - The WndProc for combo boxes and other often used combo routines.
 */
#include "user.h"
#include "combo.h"


/****************************************************************************/
/* ComboWndProc()                                                           */
/****************************************************************************/
LRESULT CALLBACK ComboBoxCtlWndProc(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
  register PCBOX pcbox;

  /* Get the pcbox for the given window now since we will use it a lot in
   * various handlers. This was stored using SetWindowWord(hwnd,0,pcbox) when
   * we initially created the combo box control.  
   */
  pcbox = (PCBOX) GetWindowWord(hwnd,0);
  if (message != WM_NCCREATE && (WORD)pcbox == (WORD)-1)
      /* The pcbox was destroyed and this is a rogue message to be ignored.  
       */
      return(0L);

  /* Dispatch the various messages we can receive */
  switch (message)
  {
    case CBEC_KILLCOMBOFOCUS:
      /* Private message comming from editcontrol informing us that the combo
       * box is losing the focus to a window which isn't in this combo box.  
       */
      CBKillFocusHelper(pcbox);
      break;

    case WM_COMMAND:
      /* So that we can handle notification messages from the listbox and edit
       * control 
       */
      return(CBCommandHandler(pcbox, message, wParam, lParam));
      break;

#if 0
/* Seems to cause compatability problems 
 */
    case WM_CTLCOLOR:
      /* Send CTLCOLOR messages from children up to the parent. 
       */
      return(SendMessage(hwnd->hwndParent, message, wParam, lParam));
      break;
#endif
      
    case WM_GETTEXT:
      if (pcbox->fNoEdit)
        {
	  return(CBGetTextHelper(pcbox, (int)wParam, (LPSTR)lParam));
        }
      else
          goto CallEditSendMessage;
      break;
      
    case WM_CLEAR:
    case WM_CUT:
    case WM_PASTE:
    case WM_COPY:
    case WM_GETTEXTLENGTH:
    case WM_SETTEXT:
          goto CallEditSendMessage;
      break;

    case WM_CREATE:
      /* wParam - not used
         lParam - Points to the CREATESTRUCT data structure for the window.
       */
      return(CBCreateHandler(pcbox, hwnd, (LPCREATESTRUCT)lParam));
      break;

    case WM_ERASEBKGND:
      /* Just return 1L so that the background isn't erased */
      return((LRESULT)(LONG)TRUE);
      break;

    case WM_GETFONT:
      return((LRESULT)(LONG)(WORD)(pcbox->hFont));
      break;

    case WM_PAINT:
      /* wParam - perhaps a hdc */
      CBPaintHandler(pcbox, (HDC)wParam);
      break;

    case WM_GETDLGCODE:
      /* wParam - not used
         lParam - not used */
      return((LRESULT)(LONG)(DLGC_WANTCHARS | DLGC_WANTARROWS));
      break;

    case WM_SETFONT:
      CBSetFontHandler(pcbox, (HANDLE)wParam, LOWORD(lParam));
      break;

    case WM_SYSKEYDOWN:
      if ((DWORD)lParam & 0x20000000L)	/* Check if the alt key is down */
        {
          /* Handle Combobox support. We want alt up or down arrow to behave
	   * like F4 key which completes the combo box selection 
	   */
	  if ((DWORD)lParam & 0x1000000)
            {
              /* This is an extended key such as the arrow keys not on the
	       * numeric keypad so just drop the combobox. 
	       */
	      if ((WORD)wParam == VK_DOWN || (WORD)wParam == VK_UP)
                  goto DropCombo;
              /* else */
              goto CallDWP;
            }

          if (GetKeyState(VK_NUMLOCK) & 0x0001)
              /* If numlock down, just send all system keys to dwp */
              goto CallDWP;
          else
            {
              /* We just want to ignore keys on the number pad... */
	      if (!((WORD)wParam == VK_DOWN || (WORD)wParam == VK_UP))
                  goto CallDWP;
            }
DropCombo:
	  if (!pcbox->fLBoxVisible)
	      /* If the listbox isn't visible, just show it */
	      CBShowListBoxWindow(pcbox);
	  else
	    {
	      /* Ok, the listbox is visible.  So hide the listbox window.
	       */
	      CBHideListBoxWindow(pcbox, TRUE, TRUE);
	    }
	}
      goto CallDWP;
      break;

    case WM_KEYDOWN:
    case WM_CHAR:
#ifdef KOREA
    case WM_INTERIM:
#endif
      if (pcbox->fNoEdit)
          goto CallListSendMessage;
      else
          goto CallEditSendMessage;
      break;


    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
      /* Set the focus to the combo box if we get a mouse click on it.  
       */
      if (!pcbox->fFocus)
        {
          SetFocus(pcbox->hwnd);
          if (!pcbox->fFocus)
              /* Don't do anything if we still don't have the focus.  
	       */
              break;
        }
      /* If user clicked in button rect and we are a combobox with edit, then
       * drop the listbox. (The button rect is 0 if there is no button so the
       * ptinrect will return false.) If a drop down list (no edit), clicking
       * anywhere on the face causes the list to drop.
       */
      if (pcbox->CBoxStyle == SDROPDOWN && PtInRect(&pcbox->buttonrc, MAKEPOINT(lParam)) ||
          pcbox->CBoxStyle == SDROPDOWNLIST)
//          pcbox->fExtendedUI)
        {
          /* Set the fButtonDownClicked flag so that we can handle clicking on
	   * the popdown button and dragging into the listbox (when it just
	   * dropped down) to make a selection.  
	   */
          pcbox->fButtonInverted = TRUE;
          if (pcbox->fLBoxVisible)
            {
              CBHideListBoxWindow(pcbox, TRUE, TRUE);
              // Make sure window still exists.
              if (!IsWindow(hwnd))
                  break;
              if (pcbox->fButtonDownClicked)
                {
                  ReleaseCapture();
		  pcbox->fButtonDownClicked = FALSE;
                }
              pcbox->fButtonInverted = FALSE;
              goto InvalButtonRect;
            }
          else
            {
              pcbox->fButtonDownClicked = TRUE;
              CBShowListBoxWindow(pcbox);
              SetCapture(pcbox->hwnd);
            }
        }
      break;

    case WM_LBUTTONUP:
      /* Clear this flag so that mouse moves aren't sent to the listbox 
       */
      if (pcbox->fButtonDownClicked)
        {
          pcbox->fButtonDownClicked = FALSE;
	  if (pcbox->CBoxStyle == SDROPDOWN)
	    {
	      /* If an item in the listbox matches the text in the edit
	       * control, scroll it to the top of the listbox. Select the item
	       * only if the mouse button isn't down otherwise we will select
	       * the item when the mouse button goes up. 
	       */
	      CBUpdateListBoxWindow(pcbox, TRUE);
              CBCompleteEditWindow(pcbox);
	    }
          ReleaseCapture();
        }
      if (pcbox->fButtonInverted)
	{
InvalButtonRect:		
	  pcbox->fButtonInverted = FALSE;
     /* Invalidate the button rect so that the arrow is drawn. */
	  InvalidateRect(pcbox->hwnd, &pcbox->buttonrc, TRUE);
          UpdateWindow(pcbox->hwnd);
	}
      break;

    case WM_MOUSEMOVE:
      if (pcbox->fButtonDownClicked)
        {
	  if (PtInRect(&pcbox->buttonrc, MAKEPOINT(lParam)) != 
	      (BOOL)pcbox->fButtonInverted)
	    {
	      pcbox->fButtonInverted = !pcbox->fButtonInverted;
	      /* Invalidate the button rect so that the arrow is drawn. */
	      InvalidateRect(pcbox->hwnd, &pcbox->buttonrc, TRUE);
              UpdateWindow(pcbox->hwnd);
	    }

          ClientToScreen(pcbox->hwnd, (LPPOINT)&MAKEPOINT(lParam));
          if (PtInRect(&pcbox->listboxHwnd->rcClient, 
	               MAKEPOINT(lParam)))
            { 
              /* This handles dropdown comboboxes/listboxes so that clicking
	       * on the dropdown button and dragging into the listbox window
	       * will let the user make a listbox selection.  
	       */
              pcbox->fButtonDownClicked = FALSE;
              ReleaseCapture();
              if (pcbox->CBoxStyle == SDROPDOWN)
	        {
	          /* If an item in the listbox matches the text in the edit
		   * control, scroll it to the top of the listbox. Select the
		   * item only if the mouse button isn't down otherwise we
		   * will select the item when the mouse button goes up. 
		   */
	          /* We need to select the item which matches the editcontrol
		   * so that if the user drags out of the listbox, we don't
		   * cancel back to his origonal selection 
		   */
	          CBUpdateListBoxWindow(pcbox, TRUE);
	        }	      
              /* Convert point to listbox coordinates and send a buttondown
	       * message to the listbox window.  
	       */
              ScreenToClient(pcbox->listboxHwnd, (LPPOINT)&MAKEPOINT(lParam));
              message = WM_LBUTTONDOWN;
              goto CallListSendMessage;
            }
        }
      break;

    case WM_NCDESTROY:
      /* wParam - used by DefWndProc called within CBNcDestroyHandler
         lParam - used by DefWndProc called within CBNcDestroyHandler */
      CBNcDestroyHandler(hwnd, pcbox, wParam, lParam);
      break;

    case WM_SETFOCUS:
      if (pcbox->fNoEdit) {
          /*
	   * There is no editcontrol so set the focus to the combo box itself.
	   */
          CBGetFocusHelper(pcbox);
#ifdef KOREA
          EnableIME( NULL, FALSE );     // Disable IME
#endif
      } else
          /*
	   * Set the focus to the edit control window if there is one
	   */
          SetFocus(pcbox->editHwnd);
      break;

    case WM_KILLFOCUS:
      /* wParam has the new focus hwnd */
#ifdef KOREA
      if( pcbox->fNoEdit )
	  EnableIME( NULL, TRUE );	// Enable IME
#endif
      if (!IsChild(pcbox->hwnd, (HWND)wParam))
          /*
	   * We only give up the focus if the new window getting the focus
	   * doesn't belong to the combo box.
	   */
          CBKillFocusHelper(pcbox);
      break;

    case WM_SETREDRAW:
      /* wParam - specifies state of the redraw flag. nonzero = redraw
         lParam - not used */
      /*
       * effects: Sets the state of the redraw flag for this combo box and its
       * children.
       */
      pcbox->fNoRedraw = !((BOOL)wParam);
      if (!pcbox->fNoEdit)
          SendMessage(pcbox->editHwnd, message, wParam, lParam);
      goto CallListSendMessage;
      break;

    case WM_ENABLE:
      /* Invalidate the rect to cause it to be drawn in grey for its disabled
       * view or ungreyed for non-disabled view.
       */
      InvalidateRect(pcbox->hwnd, NULL, FALSE);
      if (pcbox->CBoxStyle == SSIMPLE || pcbox->CBoxStyle == SDROPDOWN)
        {
          /* Enable/disable the edit control window 
	   */
          EnableWindow(pcbox->editHwnd, 
                       (TestWF(pcbox->hwnd, WFDISABLED) == 0));
        }
      /* Enable/disable the listbox window 
       */
      EnableWindow(pcbox->listboxHwnd, 
                   (TestWF(pcbox->hwnd, WFDISABLED) == 0));
      break;

    case WM_SIZE:
      /* wParam - defines the type of resizing fullscreen, sizeiconic, 
                  sizenormal etc.
         lParam - new width in LOWORD, new height in HIGHWORD of client area */
      if (!LOWORD(lParam) || !HIWORD(lParam) || !pcbox->listboxHwnd)
          /* If being sized to a zero width or to a zero height or we aren't
	   * fully initialized, just return.  
	   */
          return(0);

      if ((pcbox->comboDownrc.right-pcbox->comboDownrc.left ==
            hwnd->rcWindow.right-hwnd->rcWindow.left) &&
           (pcbox->comboDownrc.bottom-pcbox->comboDownrc.top ==
            hwnd->rcWindow.bottom-hwnd->rcWindow.top) &&
           pcbox->fLBoxVisible)
          /* Ignore this size message since we just turning into our full
           * size.
	   */
          return(0L);

      if ((pcbox->comboDownrc.right-pcbox->comboDownrc.left ==
            hwnd->rcWindow.right-hwnd->rcWindow.left) &&
           (pcbox->editrc.bottom-pcbox->editrc.top ==
            hwnd->rcWindow.bottom-hwnd->rcWindow.top) &&
           !pcbox->fLBoxVisible)
          /* Ignore this size message since we just made ourselves small.  
	   */
          return(0L);

      CBSizeHandler(pcbox);
      break;

    case CB_GETDROPPEDSTATE:
      /* returns 1 if combo is dropped down else 0 */
      /* wParam - not used
         lParam - not used */
      return((LRESULT)(DWORD)pcbox->fLBoxVisible);
      break;

    case CB_GETDROPPEDCONTROLRECT:
      /* wParam - not used
         lParam - lpRect which will get the dropped down window rect in
                  screen coordinates. */
      CopyRect((LPRECT)lParam, &pcbox->comboDownrc);
      SetRect((LPRECT)lParam, pcbox->hwnd->rcWindow.left,
                              pcbox->hwnd->rcWindow.top,
                              pcbox->hwnd->rcWindow.left + 
                                    (pcbox->comboDownrc.right-
                                     pcbox->comboDownrc.left),
                              pcbox->hwnd->rcWindow.top + 
                                    (pcbox->comboDownrc.bottom-
                                     pcbox->comboDownrc.top));
      break;

    case CB_DIR:
      /* wParam - Dos attribute value. 
         lParam - Points to a file specification string */
      return((LRESULT)(DWORD)CBDir(pcbox, (WORD)wParam, (LPSTR)lParam));
      break;

    case CB_SETEXTENDEDUI:
      /* wParam - specifies state to set extendui flag to. Currently only 1 is
       * allowed. Return CB_ERR (-1) if failure else 0 if success.
       */
      if (pcbox->CBoxStyle == SDROPDOWNLIST ||
          pcbox->CBoxStyle == SDROPDOWN)
        {
          if (!wParam)
            {
              pcbox->fExtendedUI = 0;
              return(0);
            }

	  if ((WORD)wParam == 1)
            {
              pcbox->fExtendedUI = 1;
              return(0);
            }
        }

      return((LRESULT)(DWORD)CB_ERR);
      break;

    case CB_GETEXTENDEDUI:
      if (pcbox->CBoxStyle == SDROPDOWNLIST ||
          pcbox->CBoxStyle == SDROPDOWN)
        {
          if (pcbox->fExtendedUI)
	      return((LRESULT)(DWORD)TRUE);
        }
      return(FALSE);
      break;

    case CB_GETEDITSEL:
      /* wParam - not used
         lParam - not used */
      /* effects: Gets the selection range for the given edit control.  The
       * starting position is in the low order word.  It contains the position
       * of the first nonselected character after the end of the selection in
       * the high order word.  Returns CB_ERR if no editconrtol.  
       */
      message = EM_GETSEL;
      goto CallEditSendMessage;
      break;


    case CB_LIMITTEXT:
      /* wParam - max number of bytes that can be entered
         lParam - not used 
       */
      /* effects: Specifies the maximum number of bytes of text the user may
       * enter. If maxLength is 0, we may enter MAXINT number of characters.  
       */
      message = EM_LIMITTEXT;
      goto CallEditSendMessage;
      break;


    case CB_SETEDITSEL:
      /* wParam - not used
         lParam - starting and ending position to set the selection to in 
                  each word */
      message = EM_SETSEL;
      goto CallEditSendMessage;
      break;

    case CB_ADDSTRING:
      /* wParam - not used
         lParam - Points to a null terminated string to be added to the listbox
       */
      message = LB_ADDSTRING;
      goto CallListSendMessage;
      break;

    case CB_DELETESTRING:
      /* wParam - index to string to be deleted
         lParam - not used
       */
      message = LB_DELETESTRING;
      goto CallListSendMessage;
      break;

    case CB_GETCOUNT:
      /* wParam - not used
         lParam - not used
       */
      message = LB_GETCOUNT;
      goto CallListSendMessage;
      break;

    case CB_GETCURSEL:
      /* wParam - not used
         lParam - not used
       */
      message = LB_GETCURSEL;
      goto CallListSendMessage;
      break;

    case CB_GETLBTEXT:
      /* wParam - index of string to be copied
         lParam - buffer that is to receive the string
       */
      message = LB_GETTEXT;
      goto CallListSendMessage;
      break;

    case CB_GETLBTEXTLEN:
      /* wParam - index to string
         lParam - not used
       */
      message = LB_GETTEXTLEN;
      goto CallListSendMessage;
      break;

    case CB_INSERTSTRING:
      /* wParam - position to receive the string
         lParam - points to the string
       */
      message = LB_INSERTSTRING;
      goto CallListSendMessage;
      break;

    case CB_RESETCONTENT:
      /* wParam - not used
         lParam - not used
       */
      SendMessage(pcbox->listboxHwnd, LB_RESETCONTENT, 0, 0L);
      CBUpdateEditWindow(pcbox);
      break;

    case CB_FINDSTRING:
      /* wParam - index of starting point for search
         lParam - points to prefix string
       */
      message = LB_FINDSTRING;
      goto CallListSendMessage;
      break;

    case CB_FINDSTRINGEXACT:
      /* wParam - index of starting point for search
         lParam - points to a exact string
       */
      message = LB_FINDSTRINGEXACT;
      goto CallListSendMessage;
      break;


   case CB_SELECTSTRING:
      /* wParam - index of starting point for search
         lParam - points to prefix string
       */
      lParam = (LPARAM)SendMessage(pcbox->listboxHwnd, LB_SELECTSTRING,
	                   wParam, lParam);
      CBUpdateEditWindow(pcbox);
      return((LRESULT)lParam);
      break;

    case CB_SETCURSEL:
      /* wParam - Contains index to be selected
         lParam - not used
       */
      lParam = (LPARAM)SendMessage(pcbox->listboxHwnd, LB_SETCURSEL, wParam, lParam);
      if ((LONG)lParam != -1)
	  SendMessage(pcbox->listboxHwnd, LB_SETTOPINDEX, wParam, 0L);
      CBUpdateEditWindow(pcbox);
      return((LRESULT)lParam);
      break;

    case CB_GETITEMDATA:
      message = LB_GETITEMDATA;
      goto CallListSendMessage;
      break;
      
    case CB_SETITEMDATA:
      message = LB_SETITEMDATA;
      goto CallListSendMessage;
      break;

    case CB_SETITEMHEIGHT:
      if ((int)wParam == -1)
        {
          if (HIWORD(lParam))
	      return((LRESULT)(LONG)CB_ERR);
	  return(CBSetEditItemHeight(pcbox, (int)LOWORD(lParam)));
        }

      message = LB_SETITEMHEIGHT;
      goto CallListSendMessage;
      break;

    case CB_GETITEMHEIGHT:
      if ((int)wParam == -1)
	  return((LRESULT)(LONG)(pcbox->editrc.bottom-pcbox->editrc.top));

      message = LB_GETITEMHEIGHT;
      goto CallListSendMessage;
      break;
      
    case CB_SHOWDROPDOWN:
      /* wParam - True then drop down the listbox if possible else hide it 
         lParam - not used 
       */
      if (wParam && !pcbox->fLBoxVisible)
          CBShowListBoxWindow(pcbox);
      else
      if (!wParam && pcbox->fLBoxVisible)	      
          CBHideListBoxWindow(pcbox, TRUE, FALSE);
      break;

    case WM_MEASUREITEM:
    case WM_DELETEITEM:
    case WM_DRAWITEM:
    case WM_COMPAREITEM:
      return(CBMessageItemHandler(pcbox, message, (LPSTR)lParam));
      break;

    case WM_NCCREATE:
      /* wParam - Contains a handle to the window being created 
         lParam - Points to the CREATESTRUCT data structure for the window.
       */
      return(CBNcCreateHandler(hwnd, (LPCREATESTRUCT)lParam));
      break;

    default:
CallDWP:
      if (rgwSysMet[SM_PENWINDOWS] && 
          (message >= WM_PENWINFIRST && message <= WM_PENWINLAST))
          goto CallEditSendMessage;

      return(DefWindowProc(hwnd,message,wParam,lParam));

  } /* switch (message) */

  return((LRESULT)(LONG)TRUE);

/*
 * The following forward messages off to the child controls.
 */
CallEditSendMessage:
   if (pcbox->fNoEdit)
       return((LRESULT)(LONG)CB_ERR);
   else
#ifndef DBCS
       return(SendMessage(pcbox->editHwnd, message, wParam, lParam));
#else
   {
   extern int FAR DBCSCombine();

   /* send two WM_CHAR messages in case of DBCS character input
    * so DBCS Combo box item selection work fine.
    */
#ifdef KOREA
   extern int FAR InterimCombine();

   if ((message == WM_INTERIM || message == WM_CHAR) && IsDBCSLeadByte(wParam)) {
       WORD wCh;
       if( message == WM_INTERIM )
	   wCh = InterimCombine(hwnd, wParam);
       else
	   wCh = DBCSCombine(hwnd, wParam);
#else
   if (message == WM_CHAR && IsDBCSLeadByte(wParam)) {
       WORD wCh = DBCSCombine(hwnd,wParam);
#endif
       if (wCh) {
	  PostMessage(pcbox->editHwnd, message, wCh >> 8, lParam);
	  return SendMessage(pcbox->editHwnd, message, wCh, lParam);
       } else
	  return CB_ERR; // Fail to assemble DBCS
   } else
       return(SendMessage(pcbox->editHwnd, message, wParam, lParam));
   }
#endif

CallListSendMessage:
#ifndef DBCS
   return(SendMessage(pcbox->listboxHwnd, message, wParam, lParam));
#else
   /* send two WM_CHAR messages in case of DBCS character input
    */
#ifdef KOREA
   if ((message == WM_INTERIM || message == WM_CHAR) && IsDBCSLeadByte(wParam)) {
       WORD wCh;
       if( message == WM_INTERIM )
           wCh = InterimCombine(hwnd, wParam);
       else
           wCh = DBCSCombine(hwnd, wParam);
#else
   if (message == WM_CHAR && IsDBCSLeadByte(wParam)) {
       WORD wCh = DBCSCombine(hwnd,wParam);
#endif
       if (wCh) {
	  PostMessage(pcbox->listboxHwnd, message, wCh >> 8, lParam);
	  return SendMessage(pcbox->listboxHwnd, message, wCh, lParam);
       } else
	  return CB_ERR; // Fail to assemble DBCS
   } else
       return(SendMessage(pcbox->listboxHwnd, message, wParam, lParam));
#endif
} /* ComboBoxCtlWndProc */



LRESULT NEAR PASCAL CBMessageItemHandler(pcbox, message, lpfoo)
register PCBOX     pcbox;
register WORD      message;
LPSTR              lpfoo; /* Actually can be any of the structs below */
/*
 * effects: Handles WM_DRAWITEM,WM_MEASUREITEM,WM_DELETEITEM,WM_COMPAREITEM
 * messages from the listbox.
 */
{
  /*
   * Send the <foo>item message back to the application after changing some
   * parameters to their combo box specific versions.
   */
  ((LPMEASUREITEMSTRUCT)lpfoo)->CtlType = ODT_COMBOBOX;
  ((LPMEASUREITEMSTRUCT)lpfoo)->CtlID   = (WORD)pcbox->hwnd->hMenu;
  if (message == WM_DRAWITEM)
      ((LPDRAWITEMSTRUCT)lpfoo)->hwndItem    = pcbox->hwnd;
  else
  if (message == WM_DELETEITEM)
      ((LPDELETEITEMSTRUCT)lpfoo)->hwndItem  = pcbox->hwnd;
  else
  if (message == WM_COMPAREITEM)
      ((LPCOMPAREITEMSTRUCT)lpfoo)->hwndItem  = pcbox->hwnd;

  return(SendMessage(pcbox->hwndParent, message, (WPARAM)(WORD)pcbox->hwnd->hMenu,
		    (LPARAM)lpfoo));
}


void NEAR PASCAL CBArrowDrawer(register PCBOX pcbox, HDC hdc)
/* Draws the combo box dropdown arrow. */
{
  int            x;
  int            y;
  int            cbArrowWidth = 7;
  int            cbArrowHeight= 9;
  HBRUSH         hbr;

  /* use -1 for style which is the same as scroll bars (ie. 1 pixel shadow
   * instead of 2 as with buttons. 
   */
  DrawPushButton(hdc, 
                 &pcbox->buttonrc, 
                 -1, 
                 (BOOL)pcbox->fButtonInverted,
                 hbrWhite,
                 NULL);

  cbArrowHeight = oemInfo.bmComboArrow.cy;
  cbArrowWidth = oemInfo.bmComboArrow.cx;
  
  /* Find coords to center arrow in button rectangle. */
  x = pcbox->buttonrc.left+(pcbox->fButtonInverted ? cxBorder : 0) +
      (pcbox->buttonrc.right-pcbox->buttonrc.left-cbArrowWidth)/2;
  y = pcbox->buttonrc.top+(pcbox->fButtonInverted ? cyBorder : 0) +
      (pcbox->buttonrc.bottom-pcbox->buttonrc.top-cbArrowHeight)/2;

  if (TestWF(pcbox->hwnd, WFDISABLED))
    {
      if (sysClrObjects.hbrGrayText &&
          sysColors.clrBtnFace != sysColors.clrGrayText)
          hbr = sysClrObjects.hbrGrayText;
      else
          hbr = hbrGray;
    }
  else
      hbr = sysClrObjects.hbrBtnText;

  BltColor(hdc,
	   hbr,
	   hdcBits,	/* hbmComboArrow is now merged with hbmBits */
           x,
           y,
           cbArrowWidth,
           cbArrowHeight,
           resInfo.dxComboArrow,
           0,
           TRUE);
}


void NEAR PASCAL CBPaintHandler(pcbox, hdc)
register PCBOX pcbox;
HDC            hdc;
{
  BOOL		althdc = (BOOL)hdc;
  PAINTSTRUCT   paintstruct;
  RECT          rc;
  HBRUSH        hbrSave;
  HBRUSH        hbrControl;

  if (!hdc)
      /*
       * The wParam could contain an hdc if this is a subclassed paint.
       */
      hdc = BeginPaint(pcbox->hwnd,(LPPAINTSTRUCT)&paintstruct);

  if (IsComboVisible(pcbox))
    {
      SetBkMode(hdc, OPAQUE);
      hbrControl = GetControlBrush(pcbox->hwnd, hdc, CTLCOLOR_LISTBOX);
      hbrSave    = (HBRUSH) SelectObject(hdc, (HANDLE) hbrControl);

      /* Paint the button if needed.
       */
      if (pcbox->buttonrc.left != 0)
        {
          /* Fill the blank space between the editcontrol and button with the
	   * window background color. Note that when the listbox is visible,
	   * we don't paint this area because the frame of the listbox is
	   * there and we don't want to erase it. 
	   */
          if (!pcbox->fLBoxVisible)
            {
              CopyRect(&rc, &pcbox->buttonrc);
              rc.left   = pcbox->editrc.right;
              rc.top    = pcbox->editrc.top;
              rc.bottom = max(pcbox->editrc.bottom,rc.bottom);
              FillRect(hdc, &rc, hbrControl);
            }

          /* Draw in the arrow icon.
	   */
          CBArrowDrawer(pcbox, hdc);
        }


      if (pcbox->fNoEdit)
        {
          /* If there is no editcontrol, let's redraw the static text based on
	   * the selection in the listbox.
	   */

          /* Draw the rectangle for the static text */
          if (!pcbox->fLBoxVisible)		
              DrawFrame(hdc, &pcbox->editrc, 1, DF_WINDOWFRAME);

          CBInternalUpdateEditWindow(pcbox,hdc);
        }

      if (hbrSave)
          SelectObject(hdc, (HANDLE) hbrSave);
    }

  if (!althdc)
      EndPaint(pcbox->hwnd,(LPPAINTSTRUCT)&paintstruct);
}



LRESULT NEAR PASCAL CBCommandHandler(pcbox, message, wParam, lParam)
register PCBOX pcbox;
WORD           message;
WPARAM	       wParam;
LPARAM	       lParam;
/*
 * effects: Check the various notification codes from the controls and do the
 * proper thing.
 */
{
  HWND hwndSave = pcbox->hwnd;  // Used for validation.

  /* Check the edit control notification codes. Note that currently, edit
   * controls don't send EN_KILLFOCUS messages to the parent.  
   */
  if (!pcbox->fNoEdit && (HWND)LOWORD(lParam)==pcbox->editHwnd)
    {
      /* Edit control notification codes */
      if (HIWORD(lParam) == EN_SETFOCUS)
        {
          if (!pcbox->fFocus)
            {
              /* The edit control has the focus for the first time which means
	       * this is the first time the combo box has received the focus
	       * and the parent must be notified that we have the focus.  
	       */
              CBGetFocusHelper(pcbox);
              // Make sure window still exists.
              if (!IsWindow(hwndSave))
                  return (0L);
            }
        }

      if (HIWORD(lParam) == EN_CHANGE)
        {
          CBNotifyParent(pcbox, CBN_EDITCHANGE);
          // Make sure window still exists.
          if (!IsWindow(hwndSave))
              return (0L);
	  CBUpdateListBoxWindow(pcbox, FALSE);
        }

      if (HIWORD(lParam) == EN_UPDATE)
        {
          CBNotifyParent(pcbox, CBN_EDITUPDATE);      
          // Make sure window still exists.
          if (!IsWindow(hwndSave))
              return (0L);
        }

      if (HIWORD(lParam) == EN_ERRSPACE) {
          CBNotifyParent(pcbox, CBN_ERRSPACE);
          // Make sure window still exists.
          if (!IsWindow(hwndSave))
              return (0L);
      }
    }


  /* Check listbox control notification codes */
  if ((HWND)LOWORD(lParam)==pcbox->listboxHwnd)
    {
      /* Listbox control notification codes */
      if (HIWORD(lParam) == LBN_DBLCLK)
          CBNotifyParent(pcbox, CBN_DBLCLK);

      if (HIWORD(lParam) == LBN_ERRSPACE)
          CBNotifyParent(pcbox, CBN_ERRSPACE);

      if (HIWORD(lParam) == LBN_SELCHANGE || HIWORD(lParam)==LBN_SELCANCEL)
         {
            if (!pcbox->fKeyboardSelInListBox)
               /* If the selchange is caused by the user keyboarding through,
               ** we don't want to hide the listbox. 
               */
               CBHideListBoxWindow(pcbox, TRUE, TRUE);
            else
               pcbox->fKeyboardSelInListBox = FALSE;

            // Must notify after ListBox has dropped and edit is updated - VB 14093.
            CBNotifyParent(pcbox, CBN_SELCHANGE);
            CBUpdateEditWindow(pcbox);
         }
    }

  return(0L);
}



void FAR PASCAL CBNotifyParent(pcbox, notificationCode)
register PCBOX pcbox;
short          notificationCode;
/*
 * effects: Sends the notification code to the parent of the combo box control
 */
{
  /* Lowword contains handle to window highword has the notification code.  
   */
  SendMessage(pcbox->hwndParent, WM_COMMAND,
	      (WPARAM)(WORD)pcbox->hwnd->hMenu,
	      MAKELPARAM(pcbox->hwnd, notificationCode));
}


void NEAR PASCAL CBCompleteEditWindow(register PCBOX pcbox)
/* effects: Completes the text in the edit box with the closest match from the
 * listbox.  If a prefix match can't be found, the edit control text isn't
 * updated. Assume a DROPDOWN style combo box.
 */
{
  int           textLength;
  int           itemTextLength;
  int           itemNumber;
  PSTR          pText;

  /* +1 for null terminator */
  textLength = GetWindowTextLength(pcbox->editHwnd);
  if (textLength++)
    {
      if (!(pText = (PSTR)UserLocalAlloc(ST_STRING, LPTR, textLength)))
          return;

      GetWindowText(pcbox->editHwnd, (LPSTR)pText, textLength);
      itemNumber = (int)(DWORD)SendMessage(pcbox->listboxHwnd,
				           LB_FINDSTRINGEXACT, 
				           (WPARAM)-1,
				           (LPARAM)((LPSTR)pText));
      if (itemNumber == -1)
          itemNumber = (int)(DWORD)SendMessage(pcbox->listboxHwnd,
	  			               LB_FINDSTRING, 
				               (WPARAM)-1,
				               (LPARAM)((LPSTR)pText));
      LocalFree((HANDLE)pText);
      if (itemNumber == -1)
	{ 
          /* No close match. Blow off.
	   */
	  return;
	}

      itemTextLength = (int)(DWORD)SendMessage(pcbox->listboxHwnd,
                                        LB_GETTEXTLEN,
					(WPARAM)itemNumber,
                                        0L);

      if (itemTextLength++)
        {
          if (!(pText = (PSTR)UserLocalAlloc(ST_STRING, LPTR, itemTextLength)))
              return;
          SendMessage(pcbox->listboxHwnd, LB_GETTEXT, 
		      (WPARAM)itemNumber, (LPARAM)(LPSTR)pText);
          SetWindowText(pcbox->editHwnd, pText);

          LocalFree((HANDLE)pText);

	  SendMessage(pcbox->editHwnd, EM_SETSEL, 0, MAKELPARAM(0, 0xffff));
        }
    }
}


void FAR PASCAL CBHideListBoxWindow(register PCBOX pcbox, BOOL fNotifyParent, BOOL fSelEndOK)
/* effects: Hides the dropdown listbox window if it is a dropdown style. If
 * fNotifyParent, we tell the parent the combo has popped up (currently needed
 * so that we don't notify the parent at combo box initialization time). 
 */
{
   RECT  rc;
   HWND hwndSave = pcbox->hwnd; // Used for validation.
   
   if (fNotifyParent &&
       TestWF(pcbox->hwnd, WFWIN31COMPAT)) {  // Don't break PowerBuilder - 14903.
      CBNotifyParent(pcbox, (fSelEndOK) ? CBN_SELENDOK : CBN_SELENDCANCEL);
      // Make sure window still exists.
      if (!IsWindow(hwndSave))
          return;
   }

   if (pcbox->CBoxStyle == SSIMPLE)
   {
      /*
      ** Just return since we don't hide these combo boxes.
      */
      return;
   }

   /* Send a faked buttonup message to the listbox so that it can release the
   ** capture and all.
   */
   SendMessage(pcbox->listboxHwnd, WM_LBUTTONUP, 0, MAKELPARAM(0xffff, 0xffff));

   if (pcbox->fLBoxVisible)
   {
        WORD swpFlags = SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE;

        if (!TestWF(pcbox->hwnd, WFWIN31COMPAT))
            swpFlags |= SWP_FRAMECHANGED;

        pcbox->fLBoxVisible = FALSE;

        /* Hide the listbox window */
        ShowWindow(pcbox->listboxHwnd, SW_HIDE);

        SetWindowPos(pcbox->hwnd, NULL, 0, 0,
                     pcbox->comboDownrc.right-pcbox->comboDownrc.left,
                     pcbox->editrc.bottom-pcbox->editrc.top, swpFlags);

      /* Cause the button to be depressed 
      */
      GetClientRect(pcbox->hwnd, &rc);
      rc.left   = pcbox->buttonrc.left;
      rc.right  = pcbox->buttonrc.right;
      InvalidateRect(pcbox->hwnd, &rc, TRUE);

      if (pcbox->CBoxStyle == SDROPDOWNLIST)
         /* Cause the focus rect to be drawn in the text box part for
	      ** Tandy...
	      */
         InvalidateRect(pcbox->hwnd, &pcbox->editrc, TRUE);

      if (pcbox->CBoxStyle == SDROPDOWN)
         CBCompleteEditWindow(pcbox);

      // Refresh the entire combo box now.
      //
      UpdateWindow(pcbox->hwnd);

      if (fNotifyParent && 
          (pcbox->CBoxStyle == SDROPDOWN || pcbox->CBoxStyle == SDROPDOWNLIST))
      {
         /* Notify parent we will be popping up the combo box.  
	      */
         CBNotifyParent(pcbox, CBN_CLOSEUP);
      }
   }
}


void FAR PASCAL CBShowListBoxWindow(pcbox)
register PCBOX pcbox;
/* effects: Lowers the dropdown listbox window.  
 */
{
  RECT listboxrc;
  RECT editrc;
  int  itemNumber;

  if (pcbox->CBoxStyle == SDROPDOWN || pcbox->CBoxStyle == SDROPDOWNLIST) 
    {
      /* Notify parent we will be dropping down the combo box.  
       */
      CBNotifyParent(pcbox, CBN_DROPDOWN);
    }

  /* Invalidate the button rect so that the depressed arrow is drawn.
   */
  InvalidateRect(pcbox->hwnd, &pcbox->buttonrc, TRUE);    

  pcbox->fLBoxVisible = TRUE;

  if (pcbox->CBoxStyle == SDROPDOWN)
    {
      /* If an item in the listbox matches the text in the edit control,
       * scroll it to the top of the listbox. Select the item only if the
       * mouse button isn't down otherwise we will select the item when the
       * mouse button goes up. 
       */
      CBUpdateListBoxWindow(pcbox, !pcbox->fButtonDownClicked);
      if (!pcbox->fButtonDownClicked)
          CBCompleteEditWindow(pcbox);
    } 
  else
  if (pcbox->CBoxStyle == SDROPDOWNLIST)
    {
      /* Scroll the currently selected item to the top of the listbox. 
       */
      itemNumber = (int)(DWORD)SendMessage(pcbox->listboxHwnd, LB_GETCURSEL, 0, 0L);
      if (itemNumber == -1)
          itemNumber = 0;
      SendMessage(pcbox->listboxHwnd, LB_SETTOPINDEX, (WPARAM)itemNumber, 0L);
      SendMessage(pcbox->listboxHwnd, LBCB_CARETON, 0, 0L);

      /* We need to invalidate the edit rect so that the focus frame/invert
       * will be turned off when the listbox is visible. Tandy wants this for
       * his typical reasons... 
       */
      InvalidateRect(pcbox->hwnd, &pcbox->editrc, TRUE);
    }

  /* Show the listbox window */
  GetWindowRect(pcbox->listboxHwnd, &listboxrc);
  GetWindowRect(pcbox->editHwnd, &editrc);
  /* -cyBorder so that we overlap the bottom border of the edit control
   * window. +cxSysFontChar is for the indent of listbox for simple and
   * dropdown combos as per Tandy's wishes...  
   */
  if ((editrc.bottom - cyBorder + listboxrc.bottom - listboxrc.top) <=
      rcScreen.bottom)
    {
      SetWindowPos(pcbox->listboxHwnd, HWND_TOPMOST,
               editrc.left+
                     (pcbox->CBoxStyle == SDROPDOWNLIST ? 0 : cxSysFontChar), 
               editrc.bottom-cyBorder,
               0, 0,
               SWP_NOACTIVATE | SWP_NOSIZE);
    }
  else
    {
      /* Listbox would extend below screen bottom. Pop it upwards. And pin
       * against top of screen.  
       */
      SetWindowPos(pcbox->listboxHwnd, HWND_TOPMOST,
               editrc.left+
                     (pcbox->CBoxStyle == SDROPDOWNLIST ? 0 : cxSysFontChar), 
               max(editrc.top-(listboxrc.bottom-listboxrc.top)+cyBorder,0),
               0, 0,
               SWP_NOACTIVATE | SWP_NOSIZE);
    }

  // Get any drawing in the combo box window out of the way so it doesn't
  // invalidate any of the SPB underneath the list window.
  UpdateWindow(pcbox->hwnd);

  ShowWindow(pcbox->listboxHwnd, SW_SHOWNA);

  if (hwndSysModal)
      /* If this combo is in a system modal dialog box, we need to explicitly
       * call update window otherwise we won't automatically send paint
       * messages to the toplevel listbox window. This is especially
       * noticeable in the File Open/Save sys modal dlgs which are put up at
       * ExitWindows time.
       */
      UpdateWindow(pcbox->listboxHwnd);
}



void FAR PASCAL CBUpdateEditWindow(pcbox)
register PCBOX pcbox;
/* effects: Updates the editcontrol/statictext window so that it contains the
 * text given by the current selection in the listbox.  If the listbox has no
 * selection (ie. -1), then we erase all the text in the editcontrol.  
 */
{
  register HDC hdc;

  if (pcbox->fNoEdit)
      hdc = GetDC(pcbox->hwnd);
  else 
      hdc = NULL;

  CBInternalUpdateEditWindow(pcbox, hdc);

  if (hdc)
      ReleaseDC(pcbox->hwnd,hdc);
}


void NEAR PASCAL CBInternalUpdateEditWindow(pcbox,hdcPaint)
register PCBOX pcbox;
HDC            hdcPaint;
/* effects: Updates the editcontrol/statictext window so that it contains the
 * text given by the current selection in the listbox.  If the listbox has no
 * selection (ie. -1), then we erase all the text in the editcontrol.  
 */
/* hdcPaint is from WM_PAINT messages Begin/End Paint hdc. If null, we should
 * get our own dc. 
 */
{
  int            textLength = 0;
  register PSTR  pText      = NULL;
  int            itemNumber;
  HDC            hdc;
  RECT           rc;
  HBRUSH         hbrSave;
  HBRUSH         hbrControl;
  HANDLE         hOldFont;
  DRAWITEMSTRUCT dis;
  
//  if (!IsComboVisible(pcbox))
//      return;

  itemNumber = (int)(DWORD)SendMessage(pcbox->listboxHwnd, LB_GETCURSEL, 0, 0L);

  if (itemNumber != -1)
    {
      textLength = (int)(DWORD)SendMessage(pcbox->listboxHwnd, LB_GETTEXTLEN,
				    (WPARAM)itemNumber, 0L);
      if ((pText = (PSTR)UserLocalAlloc(ST_STRING, LPTR, textLength+1)))
           SendMessage(pcbox->listboxHwnd, LB_GETTEXT, 
					   (WPARAM)itemNumber, (LPARAM)(LPSTR)pText);
    }

  if (pcbox->fNoEdit && IsComboVisible(pcbox))
    {
      if (hdcPaint)
          hdc = hdcPaint;
      else
          hdc = GetDC(pcbox->hwnd);

      CopyRect(&rc, &pcbox->editrc);
      SetBkMode(hdc, OPAQUE);
      hbrControl = GetControlBrush(pcbox->hwnd, hdc, CTLCOLOR_LISTBOX);
      hbrSave    = (HBRUSH) SelectObject(hdc, (HANDLE) hbrControl);

      /* Shrink the edit rect so that we don't paint on the window frame
       * border. 
       */
      InflateRect(&rc, -cxBorder, -cyBorder);

      if (pcbox->fFocus && !pcbox->fLBoxVisible)
        {
           /* Fill the rect with the window background color.
	    */
           FillRect(hdc, &rc, hbrControl);
           /* Shrink a bit more so that the text is placed nicely within it.
	    */
           InflateRect(&rc, -1, -1);

           /* Use the global text selection colors to hilite the static text
	    * item in dropdown listboxes. No need to save these colors since
	    * we will be releasing this dc soon anyway...  
	    */
      	   FillRect(hdc, &rc, sysClrObjects.hbrHiliteBk);
      	   SetTextColor(hdc, sysColors.clrHiliteText);
	   SetBkColor(hdc, sysColors.clrHiliteBk);
        }
      else
        {
          /* No selection so just fill the control with the standard
	   * control color.  
	   */
          FillRect(hdc, &rc, hbrControl);
          /* Shrink a bit more so that the text is placed nicely within it.
           */
          InflateRect(&rc, -1, -1);
        }



      if (pcbox->hFont)
          hOldFont = SelectObject(hdc, pcbox->hFont);

      if (pcbox->OwnerDraw)
	{
          /* Let the app draw the stuff in the static text box. */
          dis.CtlType    = ODT_COMBOBOX;
          dis.CtlID      = (WORD)pcbox->hwnd->hMenu;
	  dis.itemID     = itemNumber;
          dis.itemAction = ODA_DRAWENTIRE;
          dis.itemState  = (pcbox->fFocus && !pcbox->fLBoxVisible ? 
		                       ODS_SELECTED : 0) |
                           (TestWF(pcbox->hwnd,WFDISABLED) ? ODS_DISABLED:0) |
                           (pcbox->fFocus && !pcbox->fLBoxVisible ? ODS_FOCUS:
                                                                    0);
	  dis.hwndItem   = pcbox->hwnd;
          dis.hDC        = hdc;
          CopyRect(&dis.rcItem, &pcbox->editrc);
	  /* Reduce the rect so that the border isn't written over. */
          InflateRect(&dis.rcItem, -3, -3);
	  dis.itemData = (DWORD)SendMessage(pcbox->listboxHwnd, LB_GETITEMDATA,
				     (WPARAM)itemNumber, 0L);
          SendMessage(pcbox->hwndParent,
                      WM_DRAWITEM,
		      (WPARAM)dis.CtlID,
		      (LPARAM)(LPDRAWITEMSTRUCT)&dis);
        }
      else
        {
          /* Start the text one pixel within the rect so that we leave a nice
	   * hilite border around the text.
	   */
          ExtTextOut(hdc, rc.left+1, rc.top+1,
                     ETO_CLIPPED|ETO_OPAQUE,
                     &rc,
                     (LPSTR)pText,
                     textLength,
                     NULL);
          if (pcbox->fFocus && !pcbox->fLBoxVisible)
   	      DrawFocusRect(hdc, &rc);
        }

      if (pcbox->hFont && hOldFont)
          SelectObject(hdc, hOldFont);

      if (hbrSave)
          SelectObject(hdc, (HANDLE) hbrSave);

      if (!hdcPaint)
          ReleaseDC(pcbox->hwnd,hdc);
    }
  else if (!pcbox->fNoEdit)
      {
         if (pcbox->styleSave & CBS_HASSTRINGS)
         {
            if (pText)  SetWindowText(pcbox->editHwnd, pText);
            else        SetWindowText(pcbox->editHwnd, szNullString);
         }

      if (pcbox->fFocus)
          /* Only hilite the text if we have the focus.
	   */
	  SendMessage(pcbox->editHwnd, EM_SETSEL, 0, MAKELPARAM(0, 0xFFFF));
    }

  if (pText)
      LocalFree((HANDLE)pText);
}


void NEAR PASCAL CBInvertStaticWindow(pcbox, fNewSelectionState, hdc)
register PCBOX pcbox;
BOOL           fNewSelectionState; /* True if inverted else false */
HDC            hdc;
/* effects: Inverts the static text/picture window associated with the combo
 * box.  Gets its own hdc, if the one given is null.  
 */
{
  BOOL focusSave = pcbox->fFocus;

  pcbox->fFocus = fNewSelectionState;
  CBInternalUpdateEditWindow(pcbox,hdc);
  pcbox->fFocus = focusSave;
}



void NEAR PASCAL CBUpdateListBoxWindow(pcbox, fSelectionAlso)
register PCBOX pcbox;
BOOL           fSelectionAlso;
/* effects: If fSelectionAlso is true, then we select the listbox item which
 * matches the text in the editcontrol. If fSelectionAlso is false, then we
 * unselect the current listbox selection and just move the caret to the item
 * which is the closest match to the text in the editcontrol.  
 */
{
  int           textLength;
  int           itemNumber;
  int           selectionNumber;
  PSTR          pText;

  /* +1 for null terminator */
  textLength = GetWindowTextLength(pcbox->editHwnd);
  if (textLength++)
    {
      if (!(pText = (PSTR)UserLocalAlloc(ST_STRING, LPTR, textLength)))
        {
          itemNumber = 0;
        }
      else
        {
          GetWindowText(pcbox->editHwnd, (LPSTR)pText, textLength);
	  itemNumber = (int)(DWORD)SendMessage(pcbox->listboxHwnd,
   	                                LB_FINDSTRING, 
					(WPARAM)-1,
					(LPARAM)(LPSTR)pText);
          if (itemNumber == -1)
	      itemNumber = 0;
          LocalFree((HANDLE)pText);
       }
    }
  else
      itemNumber = 0;

  if (fSelectionAlso)
      selectionNumber = itemNumber;
  else
      selectionNumber = -1;

  SendMessage(pcbox->listboxHwnd, LB_SETCURSEL, (WPARAM)selectionNumber, 0L);
  SendMessage(pcbox->listboxHwnd, LB_SETCARETINDEX, (WPARAM)itemNumber, 0L);

  SendMessage(pcbox->listboxHwnd, LB_SETTOPINDEX, (WPARAM)itemNumber, 0L);
}


void NEAR PASCAL CBGetFocusHelper(pcbox)
register PCBOX pcbox;
/* effects: Handles getting the focus for the combo box 
 */
{
  if (!pcbox->fFocus)
    {
      /* The combo box has gotten the focus for the first time.  
       */
      /* First turn on the listbox caret for drop down listboxes so that when
       * the user drags the mouse through a drop down list, the dotted caret
       * is visible.  
       */
      if (pcbox->CBoxStyle == SDROPDOWNLIST)
          SendMessage(pcbox->listboxHwnd, LBCB_CARETON, 0, 0L);

      /* and select all the text in the editcontrol or static text rectangle.
       */
      if (pcbox->fNoEdit)
	  /* Invert the static text rectangle */
          CBInvertStaticWindow(pcbox, TRUE, (HDC)NULL);
      else
	  SendMessage(pcbox->editHwnd, EM_SETSEL, 0, MAKELPARAM(0, 0xFFFF));

      pcbox->fFocus = TRUE;

      /* Notify the parent we have the focus */
      CBNotifyParent(pcbox, CBN_SETFOCUS);
    }
}


void NEAR PASCAL CBKillFocusHelper(pcbox)
register PCBOX pcbox;
/* effects: Handles losing the focus for the combo box.  
 */
{

  if (pcbox->fFocus && pcbox->listboxHwnd)
    {
      HWND hwndSave = pcbox->hwnd;  // Used for validation.

      /* The combo box is losing the focus. Send buttonup clicks so that
       * things release the mouse capture if they have it...  If the
       * listboxHwnd is null, don't do anything. This occurs if the combo box
       * is destroyed while it has the focus.
       */
      SendMessage(pcbox->hwnd, WM_LBUTTONUP, 0, MAKELPARAM(0xFFFF, 0xFFFF));

      // Make sure window still exists.
      if (!IsWindow(hwndSave))
          return;

      CBHideListBoxWindow(pcbox, TRUE, FALSE);

      // Make sure window still exists.
      if (!IsWindow(hwndSave))
          return;

      /* Turn off the listbox caret */
      if (pcbox->CBoxStyle == SDROPDOWNLIST)
          SendMessage(pcbox->listboxHwnd, LBCB_CARETOFF, 0, 0L);

      if (pcbox->fNoEdit)
          /* Invert the static text rectangle */
          CBInvertStaticWindow(pcbox, FALSE, (HDC)NULL);
      else
          SendMessage(pcbox->editHwnd, EM_SETSEL, 0, 0x0000L);

      pcbox->fFocus = FALSE;
      CBNotifyParent(pcbox, CBN_KILLFOCUS);
    }
}

LRESULT NEAR PASCAL CBGetTextHelper(PCBOX pcbox, int len, LPSTR lpstr)
/* effects: For the combo box without an edit control, copies len bytes of the
 * string in the static text box to the buffer given by lpstr.
 */
{
  int  item;
  int  lblength;
  PSTR pText;

  if (!len || !lpstr)
      return(0);

#ifdef DEBUG
  /* In debug, zap the buffer to catch bugs early. 
   */
  DebugFillStruct(lpstr, len);
#endif


  item = (int)(DWORD)SendMessage(pcbox->listboxHwnd, LB_GETCURSEL, 0, 0L);

  /* Null the buffer to be nice. 
   */
  *lpstr=0;

  if (item == LB_ERR)
    {
      /* No selection so no text.
       */
      return(0);
    }

  lblength = (int)(DWORD)SendMessage(pcbox->listboxHwnd, LB_GETTEXTLEN, (WPARAM)item, 0L);

  if ((lblength+1 <= len) || (!TestWF(pcbox->hwnd, WFWIN31COMPAT) && len==2))
      /* Just do the copy if the given buffer size is large enough to hold
       * everything. Or if old 3.0 app. (Norton used to pass 2 & expect 3
       * chars including the \0 in 3.0; Bug #7018 win31: vatsanp) 
       */
      return((LRESULT)SendMessage(pcbox->listboxHwnd, LB_GETTEXT, 
                                  (WPARAM)item, (LPARAM)lpstr));

  if (!(pText = (PSTR)UserLocalAlloc(ST_STRING, LPTR, lblength+1)))
    {
      /* Bail. Not enough memory to chop up the text.
       */
      return(0);
    }
  else
    {
      SendMessage(pcbox->listboxHwnd, LB_GETTEXT, (WPARAM)item, (LPARAM)(LPSTR)pText);
      LCopyStruct((LPSTR)pText, lpstr, len);
      lpstr[len-1]=0;
      LocalFree((HANDLE)pText);
      return((LRESULT)(LONG)len);
    }
}

