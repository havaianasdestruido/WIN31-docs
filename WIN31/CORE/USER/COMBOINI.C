/* comboini.c - This file contains all the (one time)
 * initialization/destruction code used for combo boxes.  
 */

#include "user.h"
#include "combo.h"

LRESULT FAR PASCAL CBNcCreateHandler(hwnd, lpcreateStruct)

register HWND  hwnd;
LPCREATESTRUCT lpcreateStruct;
/* effects: Allocates space for the CBOX structure and sets the window to
 * point to it.  
 */
{
  register PCBOX pcbox;

  /* Allocate storage for the cbox structure */
  pcbox = (PCBOX) UserLocalAlloc(ST_CBOX, LPTR, sizeof(CBOX)); 

  if (!pcbox) 
      /* Error, no memory */
      return((long)NULL);

  SetWindowWord(hwnd, 0, (WPARAM)(WORD)pcbox);

  /* Save the style bits so that we have them when we create the client area
   * of the combo box window.  
   */
  pcbox->styleSave = lpcreateStruct->style;
  if (!(pcbox->styleSave & (CBS_OWNERDRAWFIXED | CBS_OWNERDRAWVARIABLE)))
      /* Be sure to add in the hasstrings style if the user didn't specify it
       * and it is implied.
       */
      pcbox->styleSave |= CBS_HASSTRINGS;



  /* Remove the scroll bar styles so that we create an empty parent window.
   * Otherwise, the parent window will be created with scroll bars...  
   */
  SetWindowLong(hwnd, GWL_STYLE, 
		(LPARAM)(DWORD)(pcbox->styleSave &
		~WS_VSCROLL & ~WS_HSCROLL & ~WS_BORDER));

  return((LRESULT)(DWORD)(WORD)hwnd);
}



LRESULT FAR PASCAL CBCreateHandler(pcbox, hwnd, lpcreateStruct)

register PCBOX pcbox;
HWND           hwnd;
LPCREATESTRUCT lpcreateStruct;
/* effects: Creates all the child controls within the combo box 
 */
{
  LONG           windowStyle = pcbox->styleSave;
  RECT           editRect;
  RECT           listRect;
  RECT           buttonRect;

  pcbox->hwnd       = hwnd;
  pcbox->hwndParent = lpcreateStruct->hwndParent;

  /* Break out the style bits so that we will be able to create the listbox
   * and editcontrol windows.  
   */
  pcbox->CBoxStyle = COMBOBOXSTYLE(windowStyle);

  if (!pcbox->CBoxStyle)
      pcbox->CBoxStyle = SSIMPLE;

  if (pcbox->CBoxStyle == SDROPDOWNLIST)
      pcbox->fNoEdit   = TRUE;

  if (windowStyle & CBS_OWNERDRAWVARIABLE)
      pcbox->OwnerDraw = OWNERDRAWVAR;

  if (windowStyle & CBS_OWNERDRAWFIXED)
      pcbox->OwnerDraw = OWNERDRAWFIXED;

  /* Get the size of the combo box rectangle.  
   */
  GetWindowRect(pcbox->hwnd,&pcbox->comboDownrc);
  CBCalcControlRects(pcbox, &editRect, 
                            &buttonRect,
                            &listRect);

  CopyRect(&pcbox->buttonrc, &buttonRect);

  /* Note that we have to create the listbox before the editcontrol since the
   * editcontrol code looks for and saves away the listbox hwnd and the
   * listbox hwnd will be NULL if we don't create it first. Also, hack in some
   * special +/- values for the listbox size due to the way we create
   * listboxes with borders.  
   */
  pcbox->listboxHwnd =
    CreateWindowEx((DWORD)0,
		 (LPSTR)"COMBOLBOX",(LPSTR)NULL,
                 WS_CHILD | WS_VISIBLE | LBS_NOTIFY | LBS_COMBOBOX |
		 WS_CLIPSIBLINGS | WS_BORDER |
		 (windowStyle & CBS_NOINTEGRALHEIGHT ? 
			  LBS_NOINTEGRALHEIGHT : 0) |
                 (pcbox->OwnerDraw == OWNERDRAWVAR ? 
                                      LBS_OWNERDRAWVARIABLE : 0) |
                 (pcbox->OwnerDraw == OWNERDRAWFIXED ? 
                                      LBS_OWNERDRAWFIXED : 0) |
                 (windowStyle & WS_VSCROLL ? WS_VSCROLL : 0) |
                 (windowStyle & CBS_SORT ? LBS_SORT : 0) |
                 (windowStyle & CBS_HASSTRINGS ? LBS_HASSTRINGS : 0) |
                 (windowStyle & CBS_DISABLENOSCROLL ? LBS_DISABLENOSCROLL : 0),
                 listRect.left + cxBorder,
	         listRect.top + cyBorder,
		 listRect.right-listRect.left - (cxBorder << 1),
		 listRect.bottom-listRect.top - (cyBorder << 1),
                 pcbox->hwnd, 
		 (HMENU)CBLISTBOXID,
                 pcbox->hwnd->hInstance,
                 NULL);

  if (!pcbox->listboxHwnd)
      return((LRESULT)-1L);

  /* Create either the edit control or the static text rectangle.  
   */
  if (pcbox->fNoEdit)
      /* No editcontrol so we will draw text directly into the combo box
       * window.  
       */
      pcbox->editHwnd = pcbox->hwnd;
  else
    {
      pcbox->editHwnd =
      CreateWindowEx((DWORD)0,
		   (LPSTR)"EDIT",(LPSTR)NULL, 
                   WS_CHILD|WS_VISIBLE|WS_BORDER|ES_COMBOBOX|ES_NOHIDESEL|
 	           (windowStyle & CBS_AUTOHSCROLL ? ES_AUTOHSCROLL : 0) |
                   (windowStyle & CBS_OEMCONVERT  ? ES_OEMCONVERT : 0),
                   editRect.left,
		   editRect.top,
		   editRect.right-editRect.left,
		   editRect.bottom-editRect.top,
                   pcbox->hwnd, 
		   (HMENU)CBEDITID,
                   pcbox->hwnd->hInstance,
                   NULL);
    }
  if (!pcbox->editHwnd)
      return((LRESULT)-1L);

  /* We need to save off the rectangle for the editcontrol/static.  In case
   * this combo box doesn't have an editcontrol, we don't really have a window
   * for the text to be drawn in (we draw in the combo box hwnd) so we save
   * this rectangle.  
   */
  CopyRect(&pcbox->editrc, &editRect);

  if (pcbox->CBoxStyle == SDROPDOWN || pcbox->CBoxStyle == SDROPDOWNLIST)
    {
      ShowWindow(pcbox->listboxHwnd, SW_HIDE);
      SetParent(pcbox->listboxHwnd, NULL);
#if 0
      pcbox->listboxHwnd->hwndOwner=GetTopLevelWindow(pcbox->hwndParent);
#endif
      pcbox->fLBoxVisible=TRUE;
      CBHideListBoxWindow(pcbox, FALSE, FALSE);
    }
#if 0
  else
      CBShowListBoxWindow(pcbox);
#endif

  return((LRESULT)(DWORD)(WORD)hwnd);
}


void NEAR PASCAL CBCalcControlRects(pcbox, lpeditrc, lpbuttonrc, lplistrc)
register PCBOX pcbox;
LPRECT         lpeditrc;
LPRECT         lpbuttonrc;
LPRECT         lplistrc;
{
   HDC               hdc;
   HANDLE            hOldFont;
   RECT              rc;
   int               editHeight, editWidth;
   int               buttonHeight = 0;
   int               buttonWidth  = 0;
   MEASUREITEMSTRUCT mis;

   CopyRect(&rc, &pcbox->comboDownrc);

   /* Determine height of the edit control. We can use this info to center
   ** the button with recpect to the edit/static text window.  For example
   ** this will be useful if owner draw and this window is tall.  
   */
   hdc = GetDC(pcbox->hwnd);
   if (pcbox->hFont)
       hOldFont = SelectObject(hdc, pcbox->hFont);

   editHeight = HIWORD(GetTextExtent(hdc,(LPSTR)szOneChar,1));
   editHeight = editHeight + min(cySysFontChar, editHeight)/4 + cyBorder*4;

   if (pcbox->hFont && hOldFont)
      SelectObject(hdc, hOldFont);
   ReleaseDC(pcbox->hwnd,hdc);

   if (pcbox->OwnerDraw)
   {
      /* This is an ownerdraw combo box. Send a message to determine the
      ** height of the static text box if we don't already have a height. 
      */
      int iOwnerEditHeight = pcbox->editrc.bottom-pcbox->editrc.top;

      if (iOwnerEditHeight)
          editHeight = iOwnerEditHeight;
      else
      {
         /*
         ** No height has been defined yet for the static text window.
         ** Send a measure item message to the parent using the calculated
         ** edit height for the font minus 6 (2 * border width)
         */
         mis.CtlType    = ODT_COMBOBOX;
         mis.CtlID      = (WORD)pcbox->hwnd->hMenu;
         mis.itemID     = -1;
         mis.itemHeight = editHeight - 6; 
         mis.itemData   = 0;
         SendMessage(pcbox->hwndParent, WM_MEASUREITEM, 
		               (WPARAM)mis.CtlID, (LPARAM)(LPMEASUREITEMSTRUCT)&mis);

         editHeight = mis.itemHeight + 6;
      }
  }

  /* Set the initial width to be the combo box rect. Later we will shorten it
   * if there is a dropdown button.  
   */
  editWidth  = rc.right-rc.left;

  /* Determine the rectangles for each of the windows... 1. Pop down button 2.
   * Edit control or generic window for static text or ownerdraw...  3. List
   * box 
   */

  /* Determine if there should be a pushbutton */
  if (pcbox->CBoxStyle == SDROPDOWN || pcbox->CBoxStyle == SDROPDOWNLIST)
    {
      /* There should be a dropdown button so determine its rectangle */
      buttonHeight = editHeight;
      buttonWidth  = rgwSysMet[SM_CXVSCROLL];

      /* Adjust the height of the editcontrol to be at least the height of the
       * button.  
       */
      editHeight = umax(buttonHeight, editHeight);

      if (buttonHeight < editHeight)
          /*
	   * If edit control is higher than button, center the button.
	   */
          lpbuttonrc->top= (editHeight-buttonHeight)/2;
      else
          lpbuttonrc->top= 0;

      lpbuttonrc->right  = rc.right-rc.left;
      lpbuttonrc->left   = lpbuttonrc->right-buttonWidth;
      lpbuttonrc->bottom = lpbuttonrc->top+buttonHeight;

      /* Reduce the width of the edittext window to make room for the button.
       */
      editWidth = max(editWidth - buttonWidth + cxBorder,0);
    }
  else
    {
      /* No button so make the rectangle 0 so that a point in rect will always
       * return false.  
       */
      SetRect(lpbuttonrc, 0, 0, 0, 0);
    }

  if (!pcbox->fNoEdit && buttonWidth && pcbox->CBoxStyle != SDROPDOWNLIST)
      /* If we have editable text and a dropdown button, then there should be
       * a space between the right edge of the edit control and the dropdown
       * button if we aren't a dropdownlistbox. (buttonWidth will be 0 if
       * there is no button) 
       */
      editWidth = max(editWidth-cxSysFontChar,0);

  /* Now determine the edit control (or static text) rectangle */
  SetRect(lpeditrc, 0, 0, editWidth, editHeight);

  /* Now do the list box rectangle. Use -1 for top coordinate so that listbox
   * overlaps bottom of edit control.  
   */
  SetRect(lplistrc, 
	  (pcbox->CBoxStyle == SDROPDOWNLIST ? 0 : 
		               cxSysFontChar /* indent 1 dialog unit */),
          lpeditrc->bottom-cyBorder,
          rc.right-rc.left,
          rc.bottom-rc.top-cyBorder);
}


void FAR PASCAL CBNcDestroyHandler(hwnd, pcbox, wParam, lParam)
HWND           hwnd;
register PCBOX pcbox;
WPARAM	       wParam;
LPARAM	       lParam;
/* effects: Destroys the combobox and frees up all memory used by it 
 */
{

  if (pcbox->listboxHwnd)
      DestroyWindow(pcbox->listboxHwnd);

  if (pcbox)
    {
      /* Since a pointer and a handle to a fixed local object are the same.  
       */
      LocalFree((HANDLE)pcbox);
    }

  /* In case rogue messages float through after we have freed the pcbox, set
   * the handle in the window structure to FFFF and test for this value at the
   * top of the WndProc 
   */
  SetWindowWord(hwnd, 0, (WPARAM)-1);

  /* Call DefWindowProc to free all little chunks of memory such as szName and
   * rgwScroll.  
   */
  DefWindowProc(hwnd, WM_NCDESTROY, wParam, lParam);
}



void FAR PASCAL CBSetFontHandler(pcbox, hFont, fRedraw)
register PCBOX pcbox;
HANDLE         hFont;
BOOL           fRedraw;
{
  RECT editrc;
  RECT listrc;
  RECT buttonrc;

  pcbox->hFont = hFont;

  if (!pcbox->fNoEdit)
      SendMessage(pcbox->editHwnd, WM_SETFONT, (WPARAM)hFont, (LPARAM)FALSE);

  SendMessage(pcbox->listboxHwnd, WM_SETFONT, (WPARAM)hFont, (LPARAM)FALSE);

  /* Calc the rects for the combo box using the current size.  
   */
  CBCalcControlRects(pcbox, &editrc, 
                            &buttonrc, 
                            &listrc);
  CopyRect(&pcbox->editrc,&editrc);
  CopyRect(&pcbox->buttonrc, &buttonrc);

  if (!pcbox->fNoEdit)
      MoveWindow(pcbox->editHwnd, editrc.left, editrc.top,
                                  editrc.right-editrc.left,
                                  editrc.bottom-editrc.top,
                                  FALSE);

  MoveWindow(pcbox->listboxHwnd, listrc.left, listrc.top,
                                 listrc.right-listrc.left,
                                 listrc.bottom-listrc.top,
                                 FALSE);
  pcbox->fLBoxVisible = TRUE;  
  CBHideListBoxWindow(pcbox, FALSE, FALSE);

  if (fRedraw)
    {
      InvalidateRect(pcbox->hwnd, NULL, TRUE);
      //UpdateWindow(pcbox->hwnd);
    }

}


LRESULT FAR PASCAL CBSetEditItemHeight(PCBOX pcbox, int editHeight)
/* effects: Sets the height of the edit/static item of a combo box.
 */
{
  int  buttonHeight;
  RECT listrc;


  if (editHeight > 255)
      return((LRESULT)(LONG)CB_ERR);

  if (pcbox->CBoxStyle == SDROPDOWN || pcbox->CBoxStyle == SDROPDOWNLIST)
    {
      /* Fix the button if present. 
       */
      buttonHeight = editHeight;
      pcbox->buttonrc.top= 0;
      pcbox->buttonrc.bottom = pcbox->buttonrc.top+buttonHeight;
    }

  /* Now size the edit */
  SetRect(&pcbox->editrc, 
          0, 0, 
          pcbox->editrc.right-pcbox->editrc.left, editHeight);

  /* Now do the list box rectangle. Use -1 for top coordinate so that listbox
   * overlaps bottom of edit control.  
   */
  SetRect(&listrc,
	  (pcbox->CBoxStyle == SDROPDOWNLIST ? 0 : 
		               cxSysFontChar /* indent 1 dialog unit */),
          pcbox->editrc.bottom-cyBorder,
          pcbox->comboDownrc.right-pcbox->comboDownrc.left-
                    (pcbox->CBoxStyle == SDROPDOWNLIST ? 0 : cxSysFontChar),
          pcbox->comboDownrc.bottom-pcbox->comboDownrc.top-cyBorder-editHeight);


  if (!pcbox->fNoEdit)
      MoveWindow(pcbox->editHwnd, pcbox->editrc.left, pcbox->editrc.top,
                                  pcbox->editrc.right-pcbox->editrc.left,
                                  pcbox->editrc.bottom-pcbox->editrc.top,
                                  FALSE);

  if (pcbox->CBoxStyle == SSIMPLE)
    {
      MoveWindow(pcbox->listboxHwnd, 
                 listrc.left, 
                 listrc.top,
                 listrc.right,
                 listrc.bottom,
                 FALSE);

      SetWindowPos(pcbox->hwnd, (HWND)NULL, 0, 0, 
                   pcbox->hwnd->rcWindow.right-pcbox->hwnd->rcWindow.left,
                   pcbox->listboxHwnd->rcWindow.bottom-pcbox->listboxHwnd->rcWindow.top+editHeight,
                   SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
  else
    {
      MoveWindow(pcbox->listboxHwnd, 
                 pcbox->hwnd->rcWindow.left+listrc.left, 
                 pcbox->hwnd->rcWindow.top+listrc.top,
                 listrc.right,
                 listrc.bottom,
                 FALSE);

      SetWindowPos(pcbox->hwnd, (HWND)NULL, 0, 0, 
                   pcbox->hwnd->rcWindow.right-pcbox->hwnd->rcWindow.left,
                   editHeight, 
                   SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

  InvalidateRect(pcbox->hwnd, (LPRECT)NULL, FALSE);
  return(0);
}


void FAR PASCAL CBSizeHandler(pcbox)
register PCBOX pcbox;
/* effects: Recalculates the sizes of the internal controls in response to a
 * resizing of the combo box window.  The app must size the combo box to its
 * maximum open/dropped down size.  
 */
{
  RECT editrc;
  RECT listrc;
  RECT buttonrc;

  /* Assume listbox is visible since the app should size it to its maximum
   * visible size.  
   */
  pcbox->fLBoxVisible = TRUE;

  GetWindowRect(pcbox->hwnd, &pcbox->comboDownrc);
  
  CBCalcControlRects(pcbox, &editrc, 
                            &buttonrc, 
                            &listrc);

  CopyRect(&pcbox->editrc,   &editrc);
  CopyRect(&pcbox->buttonrc, &buttonrc);

  if (!pcbox->fNoEdit)
      MoveWindow(pcbox->editHwnd, editrc.left, editrc.top,
                                  editrc.right-editrc.left,
                                  editrc.bottom-editrc.top,
                                  FALSE);

  MoveWindow(pcbox->listboxHwnd, listrc.left, listrc.top,
                                 listrc.right-listrc.left,
                                 listrc.bottom-listrc.top-cyBorder,
                                 FALSE);

  /* Now hide the listbox window if needed.  
   */
  CBHideListBoxWindow(pcbox, FALSE, FALSE);
}

