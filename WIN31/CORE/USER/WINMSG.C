/****************************************************************************/
/*									    */
/*  MSGBOX.C -								    */
/*									    */
/*	Message Box Handling Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "DlgMgr.h"

#ifdef LATER
// The following should be placed in the FFFE code segment to get them
// out of DS.
//
#endif

/* The following Arrays are used in WMSysErr.c and WinMsg.c */
/* Maps MessageBox type to number of buttons in the MessageBox */
char mpTypeCcmd[] = { 1, 2, 3, 3, 2, 2 };

/* Maps MessageBox type to index into SEBbuttons array */
char mpTypeIich[] = { 0, 0, 2, 5, 5, 8 };

/*
**  NOTE: There is one-to-one mapping between the elements of arrays 
**        SEBbuttons[] and rgReturn[]. So, any change in one array must be done
**        in the other also;
*/ 
unsigned int SEBbuttons[] =
    {
    SEB_OK, SEB_CANCEL, SEB_ABORT, SEB_RETRY,
    SEB_IGNORE, SEB_YES, SEB_NO, SEB_CANCEL,
    SEB_RETRY, SEB_CANCEL
    };

char rgReturn[] =
    {
    IDOK,  IDCANCEL, IDABORT, IDRETRY, IDIGNORE,
    IDYES, IDNO, IDCANCEL,IDRETRY, IDCANCEL
    };

/* This array has pointers to all the Button strings. 
** SEB_* - 1 value can be used as an index into this array to get the
** pointer to the corresponding string
*/

PSTR AllMBbtnStrings[MAX_MB_STRINGS] = { szOK, szCANCEL, szYYES, szNO, szRETRY,
                            szABORT, szIGNORE, szCLOSE };

//============================================================================

int   FAR SoftModalMessageBox(HWND, LPCSTR, LPCSTR, WORD);

BOOL  CALLBACK MB_DlgProc(HWND, WORD, WPARAM, LPARAM);

LPCSTR MB_GetIconOrdNum(WORD);
LPSTR MB_AddPushButtons(LPDLGITEMTEMPLATE, WORD, WORD, WORD);
LPSTR MB_UpdateDlgHdr(LPDLGTEMPLATE, LONG, BYTE, int, int, int, int,
			 LPCSTR, int);
LPSTR MB_UpdateDlgItem(LPDLGITEMTEMPLATE, int, LONG, int, int, int, int,
			  LPCSTR, WORD, int);
WORD  MB_FindDlgTemplateSize(LPCSTR, LPCSTR, WORD);

/*--------------------------------------------------------------------------*/
/*									    */
/*  StartTaskModalDialog() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR StartTaskModalDialog( HWND hwndDlg )
{
    PBWL pbwl;
    register HWND *phwnd;
    register HWND hwnd;
    HQ hq;

    pbwl = BuildHwndList(hwndDesktop->hwndChild,BWL_ENUMLIST);
    if (!pbwl)
	return;

    hq = HqCurrent();

    for (phwnd = pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
    {
	if (!(hwnd = *phwnd))
	    continue;

	/* if the window belongs to the current task and is enabled, disable
	 * it.	All other windows are NULL'd out, to prevent their being
	 * enabled later
	 */
	if (hwnd->hq == hq && !TestWF(hwnd,WFDISABLE) && hwnd != hwndDlg)
	    EnableWindow(hwnd,FALSE);
	else
	    *phwnd = NULL;
    }

    InternalSetProp(hwndDlg, MAKEINTATOM(atomBwlProp), (HANDLE)pbwl, INTERNAL_PROP);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  EndTaskModalDialog() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR EndTaskModalDialog(HWND hwndDlg)
{
    PBWL pbwl;
    register HWND *phwnd;
    register HWND hwnd;

    pbwl = (PBWL)InternalGetProp(hwndDlg, MAKEINTATOM(atomBwlProp), INTERNAL_PROP);
    if (!pbwl)
	return;

    InternalRemoveProp(hwndDlg, MAKEINTATOM(atomBwlProp), INTERNAL_PROP);
    for (phwnd = pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
    {
	if (hwnd = *phwnd)
	    EnableWindow(hwnd, TRUE);
    }

    FreeHwndList(pbwl);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  MB_GetIconOrdNum() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

LPCSTR MB_GetIconOrdNum(rgBits)

WORD rgBits;

{
  switch(rgBits & MB_ICONMASK)
    {
      case MB_ICONHAND:
	  return(IDI_HAND);
      case MB_ICONQUESTION:
	  return(IDI_QUESTION);
      case MB_ICONEXCLAMATION:
	  return(IDI_EXCLAMATION);
      case MB_ICONASTERISK:
	  return(IDI_ASTERISK);
    }
  return((LPSTR)NULL);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  MB_DlgProc() -					 		    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK MB_DlgProc(hDlg, wMsg, wParam, lParam)
HWND hDlg;
WORD wMsg;
WPARAM wParam;
LPARAM lParam;
{
    HWND   hWnd;
    WORD   iCount;
    HANDLE hMenu;

    switch(wMsg)
    {
        case WM_INITDIALOG:
		/* Check if the Dialog box is a Sys Modal Dialog Box */
		if ((DWORD)GetWindowLong(hDlg, GWL_STYLE) & DS_SYSMODAL)
		    SetSysModalWindow(hDlg);

		if (!HIWORD(lParam) &&
		    ((LOWORD(lParam) & MB_MODEMASK) == MB_TASKMODAL))
		  {
		    StartTaskModalDialog(hDlg);
		  }

		/* Set focus on the default button */
		hWnd = hDlg -> hwndChild;
		iCount = wDefButton;
		while(iCount--)
		    hWnd = hWnd -> hwndNext;

		SetFocus(hWnd);
      		/* If this dialogbox does not contain a IDCANCEL button, then remove
   		 * the CLOSE command from the system menu.
   		 * Bug #4445, --SANKAR-- 09-13-89 --
   		 */
  		if(!GetDlgItem(hDlg, IDCANCEL))
		  {
		    if(hMenu = GetSystemMenu(hDlg, FALSE))
      		    	DeleteMenu(hMenu, SC_CLOSE, MF_BYCOMMAND);
		  }
		if((LOWORD(lParam) & MB_TYPEMASK) == MB_OK)
		  {
		    /* Make the ID of OK button to be CANCEL, because we want
		     * the ESC to terminate the dialogbox; GetDlgItem() will
		     * not fail, because this is MB_OK messagebox!
		     */
		    (GetDlgItem(hDlg, IDOK))->hMenu = (HMENU)IDCANCEL;
		  }
		return(FALSE);   /* We have changed the input focus */
		break;

	case WM_COMMAND:
	    switch((int)wParam)
	    {
		case IDOK:
		case IDCANCEL:
			/* Check if a control exists with the given ID; This
			 * check is needed because DlgManager returns IDCANCEL
			 * blindly when ESC is pressed even if a button with 
			 * IDCANCEL is not present.
			 * Bug #4445 --SANKAR--09-13-1989--
			 */
			if(!GetDlgItem(hDlg, (int)wParam))
			    return(FALSE);
			/* else FALL THRO....This is intentional. */
		case IDABORT:
		case IDIGNORE:
		case IDNO:
		case IDRETRY:
		case IDYES:
			EndTaskModalDialog(hDlg);
			EndDialog(hDlg, (int)wParam);
			break;
		default:
			return(FALSE);
			break;
	    }
	    break;
	
	default:
	    return(FALSE);
	    break;
    }

    return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  MB_AddPushButtons() -				 		    */
/*									    */
/*--------------------------------------------------------------------------*/
LPSTR	MB_AddPushButtons(lpDlgTmp, wType, wLEdge, wBEdge)

LPDLGITEMTEMPLATE  lpDlgTmp;
WORD   wType;
WORD   wLEdge;
WORD   wBEdge;
{
    WORD	wYValue;
    WORD	i;
    WORD  	wBtnBeg;
    LPSTR 	lpszButton;
    WORD  	wHeight;
    WORD	wCount;

    wCount = mpTypeCcmd[wType];		/* The number of buttons in MsgBox */
    wHeight = (cySysFontChar * 14) >> 3; 
    wYValue = wBEdge - wHeight;		/* Y co-ordinate for push buttons */
    wBtnBeg = mpTypeIich[wType];

    /* Process all push buttons one by one */
    for(i = 0; i < wCount; i++)
    {
	/* Pickup the string for the button */
	lpszButton = (LPSTR)AllMBbtnStrings[SEBbuttons[wBtnBeg + i] - SEB_OK];

	/* Add the Push button to the Dlg template */
	lpDlgTmp = (LPDLGITEMTEMPLATE)MB_UpdateDlgItem(
			lpDlgTmp,   	/* Ptr to template */
			rgReturn[wBtnBeg + i],		/* Control Id */
			WS_TABSTOP | WS_CHILD | WS_VISIBLE |
		            ((i == 0) ? WS_GROUP : 0) | 
			    ((i == wDefButton) ? BS_DEFPUSHBUTTON : 
				                 BS_PUSHBUTTON),
			wLEdge,				/* X co-ordinate */
			wYValue,			/* Y co-ordinate */
			wMaxBtnSize,			/* CX  */
			wHeight,			/* CY  */
			lpszButton,			/* String for button */
			(WORD)lstrlen(lpszButton),	/* Length */
			BUTTONCODE
				   );
	
	/* Get the X co-ordinate for the next Push button */
	wLEdge += (wMaxBtnSize + oemInfo.bmFull.cx);
    }

    return((LPSTR)lpDlgTmp);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MB_UpdateDlgHdr() -					 		    */
/*									    */
/*--------------------------------------------------------------------------*/

LPSTR	 MB_UpdateDlgHdr(lpDlgTmp, lStyle, bItemCount, iX, iY, iCX, iCY,
			 lpszCaption, iCaptionLen)

LPDLGTEMPLATE    lpDlgTmp;
long    lStyle;
BYTE	bItemCount;
int	iX;
int	iY;
int	iCX;
int	iCY;
LPCSTR	 lpszCaption;
int	iCaptionLen;

{
    LPSTR   lpStr;
    RECT    rc;

    /* Adjust the Rectangle dimensions */
    SetRect((LPRECT)&rc, iX, iY, (iX + iCX), (iY + iCY));
    InflateRect((LPRECT)&rc, -cxBorder, -cyBorder);
    
    /* Adjust for the caption */
    rc.top += (cyCaption - cyBorder);
    
    lpDlgTmp -> style = lStyle;
    lpDlgTmp -> cdit  = bItemCount;
    lpDlgTmp -> x = MultDiv(rc.left, 4, cxSysFontChar);
    lpDlgTmp -> y = MultDiv(rc.top, 8, cySysFontChar);
    lpDlgTmp -> cx = MultDiv(rc.right - rc.left, 4, cxSysFontChar);
    lpDlgTmp -> cy = MultDiv(rc.bottom - rc.top, 8, cySysFontChar);

    lpStr = (LPSTR)(lpDlgTmp + 1); /* Move ptr to the variable fields */
    *lpStr++ = 0;  /* No Menu resource for Message Box */
    *lpStr++ = 0;  /* No Class name for MessageBox */

    /* NOTE: iCaptionLen may be less than the length of the
    ** Caption string; So, DO NOT USE lstrcpy(); 
    */
    LCopyStruct(lpszCaption, lpStr, iCaptionLen);
    lpStr += iCaptionLen;
    *lpStr++ = '\0';  /* Null terminate the caption str */

    return(lpStr);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MB_UpdateDlgItem() -				 		    */
/*									    */
/*--------------------------------------------------------------------------*/

LPSTR	  MB_UpdateDlgItem(lpDlgItem, iCtrlId, lStyle, iX, iY, iCX, iCY,
			  lpszText, wTextLen, iControlClass)

LPDLGITEMTEMPLATE    lpDlgItem;
int	iCtrlId;
long	lStyle;
int	iX;
int	iY;
int	iCX;
int	iCY;
LPCSTR	 lpszText;
WORD	wTextLen;
int	iControlClass;

{
    LPSTR  lpStr;
    BOOL   fIsOrdNum;

    lpDlgItem -> x = MultDiv(iX, 4, cxSysFontChar);
    lpDlgItem -> y = MultDiv(iY, 8, cySysFontChar);
    lpDlgItem -> cx = MultDiv(iCX, 4, cxSysFontChar);
    lpDlgItem -> cy = MultDiv(iCY, 8, cySysFontChar);
    lpDlgItem -> id = iCtrlId;
    lpDlgItem -> style = lStyle;

    /* We have to avoid the following nasty rounding off problem:
     * (e.g) If iCX=192 and cxSysFontChar=9, then cx becomes 85; When the 
     * static text is drawn, from 85 dlg units we get 191 pixels; So, the text
     * is truncated; 
     * So, to avoid this, check if this is a static text and if so, 
     * add one more dialog unit to cx and cy;
     * --Fix for Bug #4481 --SANKAR-- 09-29-89--
     */
    /* Also, make sure we only do this to static text items. davidds */
    /* Now static text uses SS_NOPREFIX = 0x80;
     * So, test the lStyle field only with 0x0F instead of 0xFF;
     * Fix for Bugs #5933 and 5935 --SANKAR-- 11-28-89
     */
    if (iControlClass == STATICCODE && (lStyle & 0x0F) == SS_LEFT)
      {
        /* This is static text */
	(lpDlgItem -> cx)++;
	(lpDlgItem -> cy)++;
      }

    /* Move ptr to the variable fields */
    lpStr = (LPSTR)(lpDlgItem + 1);

    /* Store the Control Class value */
    *lpStr++ = (BYTE)iControlClass;

    /* Check if the String contains Ordinal number or not */
    fIsOrdNum = ((*(BYTE FAR *)lpszText == 0xFF) && (wTextLen == 3));

    /* NOTE: wTextLen may be less than the length of lpszText. So,
    ** DO NOT USE lstrcpy() for the copy 
    */

    LCopyStruct(lpszText, lpStr, wTextLen);
    lpStr += wTextLen;
    if(!fIsOrdNum) 
        *lpStr++ = '\0';   /* NULL terminate the string */
    
    *lpStr++ = 0;      /* Length byte for ExtraBytes field */

    return(lpStr);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MB_FindDlgTemplateSize() -				 		    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD   MB_FindDlgTemplateSize(lpszText, lpszCaption, wStyle)

LPCSTR	 lpszText;
LPCSTR	 lpszCaption;
WORD	 wStyle;

{
    WORD	wLen;
    WORD	wCount;
    WORD	wType;
    WORD	i;
    WORD	wBtnBeg;
    
    /* Fixed portions of DLG template header */
    wLen = sizeof(DLGTEMPLATE);  /* Template header : Portions of fixed len */

    /* Variable portions of DLG template header */
    wLen += 2;   /* One null byte for menu name and one for class name */
    wLen += lstrlen(lpszCaption);  /* Caption text */
    wLen++;      /* One byte for NULL termination of caption text */

    /* Calculate the sizes required for all elements of Dlg box */
    /* Check if an Icon is present */
    if(wStyle & MB_ICONMASK)
    {
	wLen += sizeof(DLGITEMTEMPLATE);  /* Portions of fixed length */
	wLen += 5;   /* 1byte for control class.
		     ** 1byte for 0xFF. 
		     ** 2bytes for Ordinal number of Icon.
		     ** 1 null byte as length byte */
    }

    /* Find the number of buttons in the msg box */
    wType = wStyle & MB_TYPEMASK;
    wCount = mpTypeCcmd[wType];
    wLen += (sizeof(DLGITEMTEMPLATE) + 3) * wCount; /* 1 control class byte. 
						    ** 1 null byte,1 len byte */
    
    wBtnBeg = mpTypeIich[wType];
    for(i = 0; i < wCount; i++)
    {
	wLen += lstrlen((LPSTR)AllMBbtnStrings[SEBbuttons[wBtnBeg + i] - SEB_OK]);
    }

    /* Check the space reqd for the text message */
    if(lpszText)
    {
	wLen += (sizeof(DLGITEMTEMPLATE) + 3); /*  1 byte for control class.
					       **  1 null byte + 1 len byte */
	wLen += lstrlen(lpszText);
    }

    return(wLen);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MessageBox() -					 		    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR SoftModalMessageBox(hwndOwner, lpszText, lpszCaption, wStyle)

HWND  hwndOwner;
LPCSTR lpszText;
LPCSTR lpszCaption;
WORD  wStyle;

{
    int         MBbtnCnt;
    int         cyIcon, cxIcon;
    int         cxCaption;
    int         cxButtons;
    int         cxMBMax;
    int         cxTextMax;
    int         cxText, cyText;
    int         cxBox, cyBox;
    int         xMB, yMB;

    HICON       hIcon = NULL;

    HDC         hdc;
   
    WORD	wIconOrdNum;
    WORD	wCaptionLen;
    WORD	wTextLen;
    WORD	wMemReq;
    int		iRetVal;
    char	OrdNum[3];
    WORD	wLEdge;
    WORD	wBEdge;
    WORD	wType;
    int		cxCapBtn;
    RECT	rc;
    HANDLE	hDlgTemplate;
    LPSTR	lpDlgTmp;
    int		YMsgText;
    LONG	style;
    HCURSOR     hCursorOld;

    if (!CheckHwndNull(hwndOwner))
        /* Fix. For compatability reasons we still allow the message box to
	 * come up.
	 */
        hwndOwner = NULL;

    
    /* Get a DC for calculating extents */
    hdc = (HDC)GetScreenDC();

    /* Get count of buttons */
    MBbtnCnt = mpTypeCcmd[(wType = wStyle & MB_TYPEMASK)];

    /* Get Icon dimensions. Remember that cxIcon and cyIcon are 0 if
     * there is no icon.
     */
    cyIcon = cxIcon = 0;
    if (wIconOrdNum = (WORD)(DWORD)MB_GetIconOrdNum(wStyle))
      {
        cxIcon = oemInfo.cxIcon + oemInfo.bmFull.cx;
        cyIcon = oemInfo.cyIcon;
      }

    /* Get the width of the caption text. */
    cxCaption = (int)PSGetTextExtent(hdc, lpszCaption, 
					(wCaptionLen = lstrlen(lpszCaption)));

    /* Find size of buttons. */
    cxButtons = (MBbtnCnt * wMaxBtnSize) + 
	        ((MBbtnCnt - 1) * oemInfo.bmFull.cx);

    /* Find the max between the caption text and the buttons. */
    cxCapBtn = max(cxCaption + (oemInfo.bmFull.cx << 1), cxButtons);

    /* Compute the maximum width that we will allow the dialog to be.  This
     * number is 5/8 the screen width.
     */
    cxMBMax = (rcScreen.right >> 3) * 5;

#if defined(JAPAN) || defined(KOREA)
ReSize:
#endif

    /* This is the max width we will allow the text to be. */
    cxTextMax = cxMBMax - ((cyBorder << 1)+(oemInfo.bmFull.cx << 1) + cxIcon);

    /* Max size of text is max box or max size of caption so that things look
     * nicer with long captions and short text.
     */
    cxTextMax = max(cxTextMax, cxCapBtn-(oemInfo.bmFull.cx<<1)-cxIcon-(cyBorder << 1));

    /* Ask DrawText for the right cx and cy */
    SetRect((LPRECT)&rc, 0, 0, cxTextMax, cxTextMax);
    cyText = DrawText(hdc, lpszText, -1, (LPRECT)&rc,
                         DT_CALCRECT | DT_WORDBREAK |
                         DT_EXPANDTABS | DT_NOPREFIX);
    InternalReleaseDC((HDC)hdc);

    /* DrawText has modified rc. */
    cxText = rc.right - rc.left;

    /* Find the window size. */
    cxBox = max(cxCapBtn, cxText) + (oemInfo.bmFull.cx << 1) + cxIcon;
    cyBox = (6 * cySysFontChar) + max(cyText, cyIcon);

#if defined(JAPAN) || defined(KOREA)
    if (cyBox >= rcScreen.bottom) {
	/* Dialog Box won't fit in current screen. So we re-create
	   a Dialog box frame and try again.... */
	if (cxMBMax == (rcScreen.right >> 3) * 5) {
	   // Try 6/8 of screen...
	   cxMBMax = (rcScreen.right >> 3) * 6;
	   goto ReSize;
	} else {
	    // Try 7/8 of screen.....
	    if (cxMBMax == (rcScreen.right >> 3) * 6) {
		cxMBMax = (rcScreen.right >> 3) * 7;
		goto ReSize;
	    }
	}
    }
#endif

    /* Find the window position. */
    xMB = ((rcScreen.right - cxBox) >> 1) + (cntMBox * oemInfo.bmFull.cx);
    yMB = ((rcScreen.bottom - cyBox) >> 1) + (cntMBox * oemInfo.bmFull.cy);

    if(xMB + cxBox > cxScreen)
	xMB = cxScreen - (cxBorder << 1) - cxBox;

    if(yMB + cyBox > cyScreen)
	yMB = cyScreen - (cyBorder << 1) - cyBox;

    wLEdge = ((cxBox - cxButtons) >> 1) - cxBorder;
    wBEdge = cyBox - (cySysFontChar >> 1) - cyCaption - (cyBorder << 1);   

    wTextLen = lstrlen(lpszText);
    YMsgText = cySysFontChar + ((max(cyText, cyIcon) - cyText) >> 1);
    
    /* Find out the memory required for the Dlg template */
    wMemReq = MB_FindDlgTemplateSize(lpszText, lpszCaption, wStyle);

    /* Allocate global memory for the Dlg Template structure */
    if (!(hDlgTemplate = GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,
	                             (DWORD)wMemReq)))
      {
	return(NULL);
      }

    /* Lock the Global Handle */
#ifdef PMODE
    lpDlgTmp = (LPSTR)MAKELONG(0, hDlgTemplate);
#else
    lpDlgTmp = (LPSTR)GlobalLock(hDlgTemplate);
#endif


    /* Compute style */
    style = WS_POPUPWINDOW | WS_CAPTION | DS_ABSALIGN | DS_NOIDLEMSG;
    if ((wStyle & MB_MODEMASK) == MB_SYSTEMMODAL)
        style |= DS_SYSMODAL;
    else
        style |= DS_MODALFRAME | WS_SYSMENU;

    /* Add the Header of the Dlg Template */
    
    lpDlgTmp = MB_UpdateDlgHdr(
		(LPDLGTEMPLATE)lpDlgTmp,
                style,
	        (BYTE)(MBbtnCnt + (wIconOrdNum != 0) + (lpszText != NULL)),
		xMB,
		yMB,
		cxBox,
		cyBox,
		lpszCaption,
		wCaptionLen
			      );

    lpDlgTmp = MB_AddPushButtons((LPDLGITEMTEMPLATE)lpDlgTmp, 
	                         wType, wLEdge, wBEdge);

    /* Add Icon, if any, to the Dlg template */
    if (wIconOrdNum)
      {
	OrdNum[0] = 0xFF;  /* This indicates that an Ordinal no follows */
	*((WORD FAR *)(&OrdNum[1])) = wIconOrdNum;
	lpDlgTmp = MB_UpdateDlgItem(
			(LPDLGITEMTEMPLATE)lpDlgTmp,
			-1,			       /* Control Id        */
			SS_ICON | WS_GROUP | WS_CHILD | WS_VISIBLE,
			oemInfo.bmFull.cx,	       /* X co-ordinate     */
			YMsgText + ((cyText - cyIcon) >> 1),
			0,
			0, /* For Icons, CX and CY are ignored, can be zero */
			(LPSTR)OrdNum,		       /* Ordinal no of Icon*/
			3,			       /* Length of OrdNum  */
			STATICCODE
		       		   );
      }

    /* Add the Text of the Message to the Dlg Template */
    MB_UpdateDlgItem(
			(LPDLGITEMTEMPLATE)lpDlgTmp,
			-1,				/* Control Id 	*/
			SS_LEFT | SS_NOPREFIX | WS_GROUP | WS_CHILD | WS_VISIBLE, /* Style */
			(cxIcon + oemInfo.bmFull.cx),	/* X */
			YMsgText,			/* Y */
			cxText,				/* CX */
			cyText,				/* CY */
			lpszText,
			wTextLen,
			STATICCODE
		    );

#ifndef PMODE
    GlobalUnlock(hDlgTemplate);
#endif

    /* The dialog template is ready */
    cntMBox++;

    /* Set the arrow cursor and save the old one. 
     */
    hCursorOld = SetCursor(hCursNormal);

    if((iRetVal = DialogBoxIndirectParam(
			hInstanceWin,
			hDlgTemplate,
			hwndOwner,
			MB_DlgProc,
			MAKELPARAM(wStyle,hwndOwner)
		         )) == -1)  /* If dialogbox returns Error */
        iRetVal = 0;                /* Messagebox should also return error */

    /* If the messagebox contains only OK button, then its ID is changed as
     * IDCANCEL in MB_DlgProc; So, we must change it back to IDOK irrespective
     * of whether ESC is pressed or Carriage return is pressed; 
     */
    if((wType == MB_OK) && iRetVal)
        iRetVal = IDOK;

    if(cntMBox)
	cntMBox--;

    GlobalFree(hDlgTemplate);

    if (hCursorOld)
        /* restore the old cursor */
        SetCursor(hCursorOld);

    return(iRetVal);
}
