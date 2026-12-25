/****************************************************************************/
/*									    */
/*  WMSYSERR.C                                                              */
/*									    */
/*      System error box handling routine                                   */
/*									    */
/****************************************************************************/

#include "user.h"

VOID API GetBackFocusFromWinOldAp(void);

int FAR SoftModalMessageBox(HWND, LPCSTR, LPCSTR, WORD);
void _fastcall SetWindowQueue(HWND hwnd, HQ hq);

#define BTNTYPECOUNT	8

/* The following array is properly initialised by reading STR_ACCELERATORS
 * string at LoadWindows time, which contains the accelerator keys 
 * corresponding to each button in the message box; Localizers must modify 
 * this string also. Because, this array will be filled by loading a 
 * string we must have one more space for the null terminator.
 */
char rgAccel[BTNTYPECOUNT+1];

#ifdef JAPAN
// Katakana key mapping is hardware dependant. We need to get the
// correct virtual key from the keyboard driver.  See inloadw.c.
char rgAccelJapan[] = { '\000','\000', 0xca, 0xb2, 0xbb, 0xc1, 0xd1 };
#endif //				Ha    I     Sa	 Chi	Mu

/* This array contins the state information for the three possible buttons in
 * a SysErrorBox.  
 */
SEBBTN rgbtn[3];

static unsigned int rgStyles[BTNTYPECOUNT] =
			  { SEB_OK, SEB_CANCEL, SEB_YES, SEB_NO, SEB_RETRY,
                           SEB_ABORT, SEB_IGNORE, SEB_CLOSE };

extern unsigned int SEBbuttons[];
extern char mpTypeCcmd[];
extern char mpTypeIich[];
extern char rgReturn[];

extern PSTR AllMBbtnStrings[MAX_MB_STRINGS];

/*--------------------------------------------------------------------------*/
/*									    */
/*  BltColor() -							    */
/*   									    */
/*   Modification done by SANKAR  on 08-03-89:				    */
/*     The parameter hbm was used as a boolean only to determine whether to */
/*	use hdcBits or hdcGrey; Now hbm is replaced with hdcSrce, the source*/
/*	device context because, now hdcBits contains color bitmaps and      */
/*	hdcMonoBits contains monochrome bitmaps; If hdcSrce is NULL, then   */
/*	hdcGrey will be used, else whatever is passed thro hdcSrce will be  */
/*	used as the source device context;				    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR BltColor(hdc, hbr, hdcSrce, xO, yO, cx, cy, xO1, yO1, fInvert)

register HDC	hdc;
register HBRUSH hbr;
HDC		hdcSrce;
int		xO, yO;
int		cx, cy;
int		xO1, yO1;
BOOL		fInvert;

{
  HBRUSH hbrSave;
  DWORD  textColorSave;
  DWORD  bkColorSave;

#ifdef DEBUG
  if (!hdcGray && !hdcSrce)       /* Only test hdcGray if it will be used */
      FatalExit(RIP_BADDCGRAY);
#endif

  if (hbr == (HBRUSH)NULL)
      hbr = sysClrObjects.hbrWindowText;
  
  /*
   * Set the Text and Background colors so that bltColor handles the
   * background of buttons (and other bitmaps) properly.
   * Save the HDC's old Text and Background colors. This causes problems with
   * Omega (and probably other apps) when calling GrayString which uses this
   * routine...	   
   */
  textColorSave = SetTextColor(hdc, 0x00000000L);
  bkColorSave   = SetBkColor(hdc, 0x00FFFFFFL);

  hbrSave = SelectObject(hdc, hbr);

  BitBlt(hdc, xO, yO, cx, cy, hdcSrce ? hdcSrce : hdcGray, xO1, yO1, 
	 (fInvert ? 0x00B8074AL : 0x00E20746L));

  SelectObject(hdc, hbrSave);

  /* Restore saved colors */
  SetTextColor(hdc, textColorSave);
  SetBkColor(hdc, bkColorSave);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawFrame() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
#define DF_SHIFTMASK (DF_SHIFT0 | DF_SHIFT1 | DF_SHIFT2 | DF_SHIFT3)
#define DF_ROPMASK   (DF_PATCOPY | DF_PATINVERT)
#define DF_HBRMASK   ~(DF_SHIFTMASK | DF_ROPMASK)

/* Command bits:
 *    0000 0011 - (0-3): Shift count for cxBorder and cyBorder
 *    0000 0100 - 0: PATCOPY, 1: PATINVERT
 *    1111 1000 - (0-x): Brushes as they correspond to the COLOR_*
 *			 indexes, with hbrGray thrown on last.
 */

void API DrawFrame(hdc, lprc, clFrame, cmd)
HDC    hdc;
LPRECT lprc;
int    clFrame;
int    cmd;
{
    register int x;
    register int y;
    int 	 cx;
    int 	 cy;
    int 	 cxWidth;
    int 	 cyWidth;
    int 	 ibr;
    HBRUSH	 hbrSave;
    LONG	 rop;

    x = lprc->left;
    y = lprc->top;

    cxWidth = cxBorder * clFrame;
    cyWidth = cyBorder * clFrame;

    if (cmd == DF_ACTIVEBORDER || cmd == DF_INACTIVEBORDER)
    {
	/* We are drawing the inside colored part of a sizing border. We
	 * subtract 1 from the width and height because we come back and draw
	 * another frame around the inside. This avoids a lot of flicker when
	 * redrawing a frame that already exists.
	 */
	cxWidth--;
	cyWidth--;
    }

    cx = lprc->right - x - cxWidth;
    cy = lprc->bottom - y - cyWidth;

    rop = ((cmd & DF_ROPMASK) ? PATINVERT : PATCOPY);

    ibr = (cmd & DF_HBRMASK) >> 3;
    if (ibr == (DF_GRAY >> 3))
    {
	hbrSave = hbrGray;
    }
    else
    {
	hbrSave = ((HBRUSH *)&sysClrObjects)[ibr];
    }

    // We need to unrealize the object in order to ensure it gets realigned.
    //
    UnrealizeObject(hbrSave);
    hbrSave = SelectObject(hdc, hbrSave);

    /* Time to call the new driver supported fast draw frame stuff. */
    /* We must call FastWindowFrame only if the co-ordinates are in the
     * sorted order.
     * Fix for Bug #8911 -- SANKAR -- 06/12/91 --
     */
    if (lprc->top >= lprc->bottom || lprc->left >= lprc->right ||
	!FastWindowFrame(hdc, lprc, cxWidth, cyWidth, rop))
    {
	/* The driver can't do it so we have to. */
	PatBlt(hdc, x, y, cxWidth, cy, rop);		      /* Left	*/
	PatBlt(hdc, x + cxWidth, y, cx, cyWidth, rop);	      /* Top	*/
	PatBlt(hdc, x, y + cy, cx, cyWidth, rop);	      /* Bottom */
	PatBlt(hdc, x + cx, y + cyWidth, cxWidth, cy, rop);   /* Right	*/
    }

    if (hbrSave)
	SelectObject(hdc, hbrSave);
}



/*--------------------------------------------------------------------------*/
/*  DrawPushButton() -							    */
/*									    */
/*    lprc    : The rectangle of the button				    */
/*    style   : Style of the push button				    */
/*    fInvert : FALSE  if pushbutton is in NORMAL state			    */
/*              TRUE   if it is to be drawn in the "down" or inverse state  */
/*    hbrBtn  : The brush with which the background is to be wiped out.	    */
/*    hwnd    : NULL   if no text is to be drawn in the button;		    */
/*		Contains window handle, if text and focus is to be drawn;   */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DrawPushButton(hdc, lprc, style, fInvert, hbrBtn, hwnd)

register HDC hdc;
RECT FAR     *lprc;
WORD	     style;
BOOL	     fInvert;
HBRUSH	     hbrBtn;
HWND	     hwnd;

{
    RECT	rcInside;
    HBRUSH	hbrSave;
    HBRUSH      hbrShade = 0;
    HBRUSH      hbrFace = 0;
    int		iBorderWidth;
    int		i;
    int         dxShadow;
    int         cxShadow;
    int         cyShadow;


    if (style == LOWORD(BS_DEFPUSHBUTTON))
        iBorderWidth = 2;
    else
        iBorderWidth = 1;

    hbrSave = SelectObject(hdc, hbrBtn);

    CopyRect(&rcInside, lprc);
    InflateRect(&rcInside, -iBorderWidth*cxBorder,
			   -iBorderWidth*cyBorder);

    /* Draw a frame */
    DrawFrame(hdc, lprc, iBorderWidth, (COLOR_WINDOWFRAME << 3));

    /* Notch the corners (except don't do this for scroll bar thumb (-1) or 
       for combo box buttons (-2)) */
    if (style != -1 && style != -2)
      {
        /* Cut four notches at the four corners */
        /* Top left corner */
        PatBlt(hdc, lprc->left, lprc->top, cxBorder, cyBorder, PATCOPY);
        /* Top right corner */
        PatBlt(hdc, lprc->right - cxBorder, lprc->top, cxBorder, cyBorder, 
	       PATCOPY);
        /* bottom left corner */
        PatBlt(hdc, lprc->left, lprc->bottom - cyBorder, cxBorder, cyBorder, 
               PATCOPY);
        /* bottom right corner */
        PatBlt(hdc, lprc->right - cxBorder, lprc->bottom - cyBorder, cxBorder,
               cyBorder, PATCOPY);
      }

    /* Draw the shades */
    if (sysColors.clrBtnShadow != 0x00ffffff)
      {
        hbrShade = sysClrObjects.hbrBtnShadow;
        if (fInvert)
          {
            /* Use shadow color */
            SelectObject(hdc, sysClrObjects.hbrBtnShadow);
            dxShadow = 1;
          }
        else
          {
            /* Use hilite color */
	    SelectObject(hdc, sysClrObjects.hbrBtnHilite);
            dxShadow = (style == -1 ? 1 : 2);
          }

        cxShadow = cxBorder * dxShadow;
        cyShadow = cyBorder * dxShadow;

        /* Draw the shadow (if depressed)/highlight in the left and top edges 
	 */
        PatBlt(hdc, rcInside.left, rcInside.top, cxShadow,
                                (rcInside.bottom - rcInside.top), PATCOPY);
        PatBlt(hdc, rcInside.left, rcInside.top,
                        (rcInside.right - rcInside.left), cyShadow, PATCOPY);

        if (!fInvert)
          {
            /* Use shadow color */
            SelectObject(hdc, hbrShade);

            /* Draw the shade in the bottom and right edges */
            rcInside.bottom -= cyBorder;
            rcInside.right -= cxBorder;

            for(i = 0; i <= dxShadow; i++)
              {
                PatBlt(hdc, rcInside.left, rcInside.bottom,
                       rcInside.right - rcInside.left + cxBorder, cyBorder, 
                       PATCOPY);
                PatBlt(hdc, rcInside.right, rcInside.top, cxBorder,
                            rcInside.bottom - rcInside.top, PATCOPY);
                if (i == 0)
                    InflateRect(&rcInside, -cxBorder, -cyBorder);
              }
          }
      }
    else
      {
        /* Don't move text down if no shadows */
        fInvert = FALSE;
	/* The following are added as a fix for Bug #2784; Without these 
	 * two lines, cxShadow and cyShadow will be un-initialised when
	 * running under a CGA resulting in this bug;
	 *  Bug #2784 -- 07-24-89 -- SANKAR
	 */
	cxShadow = cxBorder;
	cyShadow = cyBorder;
      }

    /* Draw the button face color pad. If no clrBtnFace, use white to clear
     * it. 
     */
    /* if fInvert we don't subtract 1 otherwise we do because up above we do
     * an inflate rect if not inverting for the shadow along the bottom
     */
    rcInside.left += cxShadow - (fInvert ? 0 : cxBorder);
    rcInside.top  += cyShadow - (fInvert ? 0 : cyBorder);
    if (sysColors.clrBtnFace != 0x00ffffff)
        hbrFace = sysClrObjects.hbrBtnFace;		
    else
	hbrFace = hbrWhite;

    SelectObject(hdc, hbrFace);
    PatBlt(hdc, rcInside.left, rcInside.top, rcInside.right - rcInside.left,
                rcInside.bottom - rcInside.top, PATCOPY);

    if (hbrSave)
        SelectObject(hdc, hbrSave);
}
    

/*
 *---------------------------------------------------------------------------
 * SEB_InitBtnInfo() -
 *  This function fills in the button info structure (SEBBTN) for the
 *  specified button.
 *---------------------------------------------------------------------------
 */
void SEB_InitBtnInfo(
   HDC           hdc,            /* DC to be used in dispplaying the button */
   unsigned int  style,          /* one of the SEB_* styles */
   int           xBtn, 
   int           yBtn,           /* center the button on this (x, y) pixel */
   int           cxBtn, 
   int           cyBtn,          /* make the button this size */
   int           index)          /* index of the rgbtn entry to initialize */

{
    long    Extent;
    int     i;
    int     temp1, temp2;
#ifdef DEBUG
    BOOL    fFound = FALSE;
#endif

    rgbtn[index].finvert = FALSE;
    if ((rgbtn[index].style = style) == NULL)
        return;

    /* Calc the button text and accelerator */
    for (i = 0; i < MAX_MB_STRINGS; i++)
      {
        if (rgStyles[i] == (style & ~SEB_DEFBUTTON))
          {
            rgbtn[index].psztext = AllMBbtnStrings[i];
#ifdef JAPAN
	    // Replace accelarator table if shortcut key definition changes
	    rgbtn[index].chaccel =
		(KanjiMenuMode==KMM_KANJI) ? rgAccelJapan[i] : rgAccel[i];
#else
            rgbtn[index].chaccel = rgAccel[i];
#endif
#ifdef DEBUG
            fFound = TRUE;
#endif
            break;
          }
      }
#ifdef DEBUG
    if (!fFound)
      {
        /* RIP city */
        return;
      }
#endif

    /* Calc the button rectangle */
    SetRect(&rgbtn[index].rcbtn,
                (temp1 = xBtn - (cxBtn >> 1)),
                (temp2 = yBtn - (cyBtn >> 1)),
                temp1 + cxBtn,
                temp2 + cyBtn);

    /* Calc the text position */
    Extent = PSMGetTextExtent(hdc, 
			      rgbtn[index].psztext,
			      lstrlen(rgbtn[index].psztext));
    rgbtn[index].pttext.x = xBtn - (LOWORD(Extent) >> 1);
    rgbtn[index].pttext.y = yBtn - (HIWORD(Extent) >> 1);
/*    rgbtn[index].pttext.y = yBtn - (cySysFontAscent >> 1);*/
}

/*
 *---------------------------------------------------------------------------
 * SEB_DrawFocusRect() -
 *  This function draws the Focus frame.
 *---------------------------------------------------------------------------
 */

 void SEB_DrawFocusRect(HDC    hdc,
                                    LPRECT lprcBtn,
				    LPCSTR  lpszBtnStr,
                                    int	   iLen,
                                    BOOL   fPressed)

 {
     DWORD	dwExtents;
     RECT	rc;

     dwExtents = PSMGetTextExtent(hdc, lpszBtnStr, iLen);

     rc.left = lprcBtn->left + ((lprcBtn->right - lprcBtn->left - LOWORD(dwExtents)) >> 1) - (cxBorder << 1);
     rc.right = rc.left + (cxBorder << 2) + LOWORD(dwExtents);
     rc.top = lprcBtn->top + ((lprcBtn->bottom - lprcBtn->top - HIWORD(dwExtents)) >> 1) - cyBorder;
     rc.bottom = rc.top + (cyBorder << 1) + HIWORD(dwExtents) + cyBorder;

     if(fPressed)
         OffsetRect(&rc, 1, 1);

     /* NOTE: I know you will be tempted to use DrawFocusRect(); But this
      * uses PatBlt() with PATINVERT! This causes instant death in int24
      * SysErrBoxes! So, I am calling FrameRect() which calls PatBlt() with
      * PATCOPY. This works fine in int24 cases also!
      * --SANKAR--
      */
     FrameRect(hdc, &rc, hbrGray);
}



/*
 *---------------------------------------------------------------------------
 * SEB_DrawButton() -
 *  This function draws the button specified.  The pbtninfo parameter is
 *  a pointer to a structure of type SEBBTN.
 *---------------------------------------------------------------------------
 */
void SEB_DrawButton(HDC hdc,  /* HDC to use for drawing */
                                int i)    /* index of the rgbtn to draw */

  {
    DWORD colorSave;
    int	  iLen;

    if (rgbtn[i].style == NULL)
        return;

    /* DrawPushButton() wipes out the background also */
    DrawPushButton(hdc,
		   &rgbtn[i].rcbtn,
                   (WORD)((rgbtn[i].style & SEB_DEFBUTTON) ? BS_DEFPUSHBUTTON:
                                                             BS_PUSHBUTTON),
                   rgbtn[i].finvert, 
		   hbrWhite,
                   (HWND)NULL);
    colorSave = SetTextColor(hdc, sysColors.clrBtnText);
    SetBkMode(hdc, TRANSPARENT);
    /* Preserve the button color for vga systems */
    PSMTextOut(hdc,
               rgbtn[i].pttext.x + (rgbtn[i].finvert ? 1 : 0),
               rgbtn[i].pttext.y + (rgbtn[i].finvert ? 1 : 0),
	       rgbtn[i].psztext,
	       (iLen = lstrlen(rgbtn[i].psztext)));
    /* Only the default button can have the focus frame */
    if(rgbtn[i].style & SEB_DEFBUTTON)
        SEB_DrawFocusRect(hdc, 
			&rgbtn[i].rcbtn,
			rgbtn[i].psztext,
			iLen, 
			rgbtn[i].finvert);
    SetTextColor(hdc, colorSave);
    SetBkMode(hdc, OPAQUE);    
  }


/*
 *---------------------------------------------------------------------------
 * SEB_BtnHit(pt)
 *  Return the index of the rgbtn that the point is in.  If not in any button
 *  then return -1.
 *---------------------------------------------------------------------------
 */


int SEB_BtnHit(int x, int y)
{
    POINT pt;
    register int i;

    pt.x = x;
    pt.y = y;

    for (i = 0; i <= 2; i++)
      {
        if (rgbtn[i].style != NULL)
	    if (PtInRect(&rgbtn[i].rcbtn, pt))
                return(i);
      }
    return(-1);
}



/*
 *---------------------------------------------------------------------------
 *  SysErrorBox()
 *
 * This function is used to display a system error type message box.  No
 * system resources (other than the stack) is used to display this box.
 * Also, it is guarenteed that all code needed to complete this function
 * will be memory at all times.  This will allow the calling of this
 * funtion by the INT24 handler.
 *
 * Paramerers:
 *      lpszText    Text string of the message itself.  This message is
 *                  assumed to be only one line in length and short enough
 *                  to fit in the box.  The box will size itself horizontally
 *                  to center the string, but will not be sized beyond the
 *                  size of the physical screen.
 *
 *      lpszCaption Text of the caption of the box.  This caption will be
 *                  displayed at the top of the box, centered.  The same
 *                  restrictions apply.
 *
 *      Btn1
 *      Btn2
 *      Btn3        One of the following:
 *                      NULL        No button in this position.
 *                      SEB_OK      Button with "OK".
 *                      SEB_CANCEL  Button with "Cancel"
 *                      SEB_YES     Button with "Yes"
 *                      SEB_NO      Button with "No"
 *                      SEB_RETRY   Button with "Retry"
 *                      SEB_ABORT   Button with "Abort"
 *                      SEB_IGNORE  Button with "Ignore"
 *                      SEB_CLOSE   Button with "Close"
 *
 *                  Also, one of the parameters may have the value
 *                      SEB_DEFBUTTON
 *                  OR'ed with any of the SEB_* valued above.  This draws
 *                  this button as the default button and sets the initial
 *                  "focus" to this button.  Only one button should have
 *                  this style.  If no buttons have this style, the first
 *                  button whose value is not NULL will be the default button.
 *
 * Return Value:
 *      This funtion returns one of the following values:
 *
 *		SEB_ERROR	Couldn't bring up the dialog.  Value: 0
 *              SEB_BTN1        Button 1 was selected
 *              SEB_BTN2        Button 2 was selected
 *              SEB_BTN3        Button 3 was selected
 *
 *---------------------------------------------------------------------------
 */

/* Maximum number of lines allowed in a system error box. 
 */
#define MAXSYSERRLINES 3
/* Struct allocated on stack for max lines. 
 */
typedef struct tagSysErr
{
  int iStart;
  int cch;
  int cxText;
} SYSERRSTRUCT;

int API SysErrorBox(lpszText, lpszCaption, btn1, btn2, btn3)
LPCSTR lpszText;
LPCSTR lpszCaption;
unsigned int btn1, btn2, btn3;
{
    register int cx, cy;
    SYSERRSTRUCT sysErr[MAXSYSERRLINES];
    int   temp;
    int   cchCaption;
    int   cxText, cxCaption, cxButtons;
    int   cxCenter, cxQuarter;
    int   cxBtn, cyBtn;
    int   xBtn, yBtn;
    int   iTextLines;
    HDC   hdc;
    RECT  rcBox;
    RECT  rcTemp;
    int   far *pbtn;
    int   i;
    MSG   msg;
    BOOL  fBtnDown;
    BOOL  fKeyBtnDown = FALSE;
    int   BtnReturn;
    int   btnhit;
    int   defbtn;
    RECT  rcInvalidDesktop;   /* Keep union of invalid desktop rects */
    LPCSTR lptemp;
    HQ	  hqCurrent;
    BOOL  fMessageBoxSave;
    HQ	  hqDesktopSave;
    HWND  hwndSysModalSave;
    HQ	  hqSysModalSave;
    HWND  hwndFocusSave;
    HWND  hwndCaptureSave;
    int   codeCaptureSave;
    RECT  rcCursorClipSave;
    BOOL  fEHISave;
    BYTE  ksLButton;
    BYTE  ksRButton;
    BYTE  ksMButton;

    // If we're in initialization, or if there is not yet a current queue,
    // we can't put up the dialog, so just return an error.
    //
    if (!GetCurrentTask() || !(hqCurrent = HqCurrent()))
      {
#ifdef DEBUG
        if (lpszText)
        {
            OutputDebugString(lpszText);
            OutputDebugString("\r\n");
        }
        DebugErr(DBF_WARNING, "Can't post system error dialog: app not initialized");
#endif        
	return 0;
      }

    // Set the flag indicating we're in SysErrorBox().
    // If fMessageBox is TRUE, none of the following are allowed:
    //
    //	  Switch tasks
    //	  Allocate memory (unless the msg box is still usable)
    //	  Cause any swapping (by calling nonres code or accessing nonres data)
    //	  Call application code or hooks
    //
    fMessageBoxSave  = fMessageBox;
    fMessageBox = TRUE;

    // Lock other tasks, EXCEPT when we're in an end session situation.
    //
    LockMyTask(TRUE);

    // Save current mouse button states.
    //
    ksLButton = rgbKeyState[VK_LBUTTON];
    ksRButton = rgbKeyState[VK_RBUTTON];
    ksMButton = rgbKeyState[VK_MBUTTON];

    // If we're running Win386 in protect mode, then we have to make
    // sure that the Windows screen is made visible.
    // Fix for Bug #5272  --SANKAR--  10-12-89
    //
    if ((WinFlags & (WF_WIN386 | WF_PMODE)) == (WF_WIN386 | WF_PMODE))
	GetBackFocusFromWinOldAp();

    // Adopt the desktop window to avoid task switch attempts
    // in ScanSysQueue() and elsewhere.
    //
    hqDesktopSave = hwndDesktop->hq;
    SetWindowQueue(hwndDesktop, hqCurrent);

    // Temporarily make the desktop the system modal window.
    // Note that this disables journalling.
    //
    hwndSysModalSave = hwndSysModal;
    hwndSysModal     = hwndDesktop;
    hqSysModalSave   = hqSysModal;
    hqSysModal	     = hwndDesktop->hq;

    // Capture the mouse to the desktop.
    //
    hwndCaptureSave = hwndCapture;
    codeCaptureSave = codeCapture;
    Capture(hwndDesktop, CLIENT_CAPTURE);

    // Grab the focus
    //
    hwndFocusSave = hwndFocus;
    hwndFocus	  = hwndDesktop;      // So things don't come down in flames.

    // Make sure the cursor is visible and arrow-shaped.
    //
    GetClipCursor(&rcCursorClipSave);
    ClipCursor(NULL);

    // Set the arrow cursor.  Note that we can't save away
    // the current cursor because dealing with it might force in some
    // nonresident code or data, which would be bad.
    //
    OEMSetCursor(GlobalLock(hCursNormal));

    // Ensure that hardware input is enabled...
    //
    fEHISave = EnableHardwareInput(TRUE);


    // Clear this flag to indicate that an INT24 error has occured.  This flag
    // is tested inside MouseActivate() to deal with the fact that mouse will
    // have gone up by the time the code gets control back.
    //
    fInt24 = TRUE;

    //***************************************************************

    // Initialize this very important global...
    //
    LFillStruct((LPSTR)rgbtn, sizeof(rgbtn), 0);

#ifdef LATER
    // Need to temporarily borrow an entry in the cache, in-use or not.
    // We must allow this routine to work even if the DC cache is full.
    //
#endif
    // Get a DC from the cache to use.	If they're all in use, tough:
    // just grab any old one and reset its state.
    //
    hdc = GetScreenDC();

    // Calculate the extents of the error box.	Then set the rectangle that
    //	we will use for drawing.
    //
    //	The x extent of the box is the maximin of the the folowing items:
    //	   - The text for the box (padded with 3 chars on each end).
    //	   - The caption for the box (also padded).
    //	   - 3 maximum sized buttons (szCANCEL).
    //
    //	The y extent is 10 times the height of the system font.
    //
    cy = cySysFontChar * 10;

    // How many lines in the box text and their extents etc?
    //
    iTextLines = 0;
    sysErr[0].iStart = 0;
    sysErr[0].cch    = 0;
    sysErr[0].cxText = 0;
    cxText = 0;
    for (lptemp = lpszText; lptemp; )
    {
	if (*lptemp == '\n' || *lptemp==0)
	{
	    sysErr[iTextLines].cxText = LOWORD(GetTextExtent(hdc,
				lpszText + sysErr[iTextLines].iStart,
				sysErr[iTextLines].cch));

	    /* Keep track of length of longest line
	     */
	    cxText = max(sysErr[iTextLines].cxText,cxText);

	    if (*lptemp && *(lptemp+1) !=0 && iTextLines < MAXSYSERRLINES-1)
	    {
		/* Another line exists
		 */
		iTextLines++;
		sysErr[iTextLines].iStart = sysErr[iTextLines-1].iStart +
					    sysErr[iTextLines-1].cch+1;
		sysErr[iTextLines].cch = 0;
		sysErr[iTextLines].cxText = 0;

		lptemp++;
	    }
	    else
		break;
	}
	else
	{
	    sysErr[iTextLines].cch++;
	    lptemp++;
	}
    }

    cx = cxText + (6 * cxSysFontChar);

    // Get the extent of the box caption
    //
    cxCaption = LOWORD(GetTextExtent(hdc,
				     lpszCaption,
				     (cchCaption = lstrlen(lpszCaption))));
    temp = cxCaption + (6 * cxSysFontChar);

    if (cx < temp)
	cx = temp;

    // Get the extent of 3 maximum sized buttons
    //
    cxBtn = wMaxBtnSize + (cySysFontChar << 1);
    cxButtons = (cxBtn + (cySysFontChar << 2)) * 3;

    if (cx < cxButtons)
	cx = cxButtons;

    // Center the box on the screen.  Bound to left edge if too big.
    //
    rcBox.top = (cyScreen >> 1) - (cy >> 1);
    rcBox.bottom = rcBox.top + cy;
    rcBox.left = (cxScreen >> 1) - (cx >> 1);
    if (rcBox.left < 0)
	rcBox.left = 0;
    rcBox.right = rcBox.left + cx;
    cxCenter = (rcBox.left + rcBox.right) >> 1;

    PatBlt(hdc, rcBox.left, rcBox.top, cx, cy, WHITENESS);

    rcTemp = rcBox;

    DrawFrame(hdc, &rcTemp, 1, DF_WINDOWFRAME);
    InflateRect(&rcTemp, -(cxBorder * (CLDLGFRAMEWHITE + 1)),
			 -(cyBorder * (CLDLGFRAMEWHITE + 1)));
    DrawFrame(hdc, &rcTemp, CLDLGFRAME, DF_ACTIVECAPTION);

    TextOut(hdc,
	    cxCenter - (cxCaption >> 1),
	    rcBox.top + cySysFontChar,
	    lpszCaption,
	    cchCaption);

    // First line of text starts at what y offset ?
    //
    if (iTextLines == 0)
	temp = (cySysFontChar << 2);
    else
	temp = (cySysFontChar << 1)+(cySysFontChar * (MAXSYSERRLINES-iTextLines));

    for (i = 0; i <= iTextLines; i++)
    {
	TextOut(hdc,
		cxCenter - (sysErr[i].cxText >> 1),
		rcBox.top + temp+(i*cySysFontChar),
		lpszText + sysErr[i].iStart,
		sysErr[i].cch);
    }

    pbtn = &btn1;
    xBtn = (cxQuarter = cx >> 2) + rcBox.left;
    yBtn = rcBox.bottom - (cySysFontChar << 1);
    cyBtn = cySysFontChar << 1;

    for (i=0; i <= 2; i++, pbtn--)
    {
	SEB_InitBtnInfo(hdc, *pbtn, xBtn, yBtn, cxBtn, cyBtn, i);
	SEB_DrawButton(hdc, i);
	xBtn += cxQuarter;
    }

    fBtnDown = FALSE;
    BtnReturn = 0;
    btnhit = -1;  /* -1 if not on a button, else index into rgbtn[] */
    defbtn = -1;
    for (i = 0; i <= 2; i++)
    {
	if (rgbtn[i].style & SEB_DEFBUTTON)
	{
	    defbtn = i;
	    break;
	}
    }

    // Initially, only invalidate desktop where the sys error box was.
    //
    rcInvalidDesktop = rcBox;

    while (BtnReturn == 0)
    {
	if (!PeekMessage(&msg, hwndDesktop, 0, 0, PM_REMOVE | PM_NOYIELD))
	    continue;

	// Since TranslateMessage() calls ToAscii() which refers to tables
	// in a non-resident segment, we can't call it here.
	// But it doesn't matter, since we don't need
	// WM_CHAR messages anyway.
	//
	// TranslateMessage(&msg);
	//
	if (msg.hwnd == hwndDesktop)
	{
	    switch (msg.message)
	    {
	    case WM_LBUTTONDOWN:
		fBtnDown = TRUE;
		if ((btnhit = SEB_BtnHit(LOWORD(msg.lParam),
					 HIWORD(msg.lParam))) != -1)
		{
		    /* Move the default button to the next button.
		     */
		    if ((defbtn != -1) && (btnhit != defbtn))
		    {
			/* Draw the current def button as not default.
			 */
			rgbtn[defbtn].style &= ~SEB_DEFBUTTON;
			SEB_DrawButton(hdc, defbtn);
			/* Draw the new button as default.
			 */
			defbtn = btnhit;
			rgbtn[btnhit].style |= SEB_DEFBUTTON;
		    }
		    rgbtn[btnhit].finvert = TRUE;
		    SEB_DrawButton(hdc, btnhit);
		}
		break;

	    case WM_LBUTTONUP:
		fBtnDown = FALSE;
		/* Was the mouse hitting on a button?  If so, terminate the
		 * loop and return the button index.
		 */
		if (btnhit != -1)
		    BtnReturn = btnhit + 1;
		break;

	    case WM_MOUSEMOVE:
		/* Only look at mouse moves if the button is down.
		 */
		if (fBtnDown)
		{
		    /* Hitting on a button?
		     */
		    if ((i = SEB_BtnHit(LOWORD(msg.lParam), HIWORD(msg.lParam))) != -1)
		    {
			/* Mouse moved and we are on a button.	First test
			 * to see if we are on the same button as before.
			 */
			if ((i != btnhit) && (btnhit != -1))
			{
			    rgbtn[btnhit].finvert = FALSE;
			    SEB_DrawButton(hdc, btnhit);
			}
			/* Verify that the new button is
			 * inverted and that btnhit is current.
			 */
			btnhit = i;
			if (rgbtn[btnhit].finvert == FALSE)
			{
			    rgbtn[btnhit].finvert = TRUE;
			    SEB_DrawButton(hdc, btnhit);
			}
		    }
		    else
		    {
			/* button down, but not hitting on a button. Check
			 * for drag off a button.
			 */
			if (btnhit != -1)
			{
			    rgbtn[btnhit].finvert = FALSE;
			    SEB_DrawButton(hdc, btnhit);
			    btnhit = -1;
			}
		    }
		}
		break;
	    case WM_KEYUP:
		if(fKeyBtnDown)
		{
		    switch((WORD)msg.wParam)
		    {
		    case VK_SPACE:
		    case VK_RETURN:
			/* Select the current default button and return.
			 */
			if (defbtn != -1)
			    BtnReturn = defbtn + 1;
			break;
		    }
		}
		break;

	    case WM_PAINT:
		GetUpdateRect(msg.hwnd, &rcTemp, FALSE);
		ValidateRect(msg.hwnd, NULL);
		UnionRect(&rcInvalidDesktop, &rcInvalidDesktop, &rcTemp);
		break;

	    case WM_SYSKEYDOWN:
		/* Look for accelerator keys
		 */
LookForAccelerators:
		for (i = 0; i <= 2; i++)
		{
		    /* Convert to lower case and test for a match */
#ifdef JAPAN
		    if ((BYTE)msg.wParam == rgbtn[i].chaccel)
#else
		    if (((BYTE)msg.wParam | (BYTE)0x20) == rgbtn[i].chaccel)
#endif
		    {
			 BtnReturn = i + 1;
			 break;
		    }
		}
		break;

	    case WM_KEYDOWN:
		switch ((WORD)msg.wParam)
		{
		case VK_SPACE:
		case VK_RETURN:
		    /* Just keep the button pressed */
		    /* If already pressed, ignore the rest sothat we
		     * won't flicker horribly
		     */
		    if((defbtn != -1) && (!fKeyBtnDown))
		    {
			fKeyBtnDown = TRUE;
			rgbtn[defbtn].finvert = TRUE;
			SEB_DrawButton(hdc, defbtn);
		    }
		    break;

		case VK_TAB:
		    /* Move the default button to the next button.
		     */
		    if (defbtn != -1)
		    {
			/* Draw the current def button as not default.
			 */
			rgbtn[defbtn].style &= ~SEB_DEFBUTTON;
			SEB_DrawButton(hdc, defbtn);
			/* Calc the next def button.  Inc defbtn, but
			 * wrap from btn 3 to btn 1.  Also, don't stop
			 * on a button that isn't defined.
			 */
			if (defbtn == 2)
			    defbtn = 0;
			else
			    ++defbtn;
			while (rgbtn[defbtn].style == NULL)
			{
			    if (++defbtn > 2)
			      defbtn = 0;
			}

			/* Draw the new default button as default.
			 */
			rgbtn[defbtn].style |= SEB_DEFBUTTON;
			SEB_DrawButton(hdc, defbtn);
		    }
		    break;

		case VK_ESCAPE:
		    /* See if there is a button with SEB_CANCEL.  If there
		     * is, return it's id.
		     */
		    for (i = 0; i <= 2; i++)
		      {
			if ((rgbtn[i].style & ~SEB_DEFBUTTON)
							  == SEB_CANCEL)
			{
			    BtnReturn = ++i;
			    break;
			}
		    }
		    break;

		default:
		    goto LookForAccelerators;
		}
		break;
	    }
	}
    }

    // We're done with the DC now: give it up.
    //
    InternalReleaseDC(hdc);

    // Restore globals we altered...
    //
    hwndFocus = hwndFocusSave;

    SetWindowQueue(hwndDesktop, hqDesktopSave);

    EnableHardwareInput(fEHISave);

    hwndSysModal = hwndSysModalSave;
    hqSysModal	 = hqSysModalSave;

    Capture(hwndCaptureSave, codeCaptureSave);

    // This could swap: we can't restore this.
    //
    // SetCursor(hCursSave);

    // If the cursor was previously hidden, hide the cursor now.
    //
    if (iLevelCursor < 0)
	OEMSetCursor(NULL);

    ClipCursor(&rcCursorClipSave);

    // Post "up" messages for any buttons that were down when this
    // message box was posted.
    //
    if ((ksLButton & 0x80) && !(rgbKeyState[VK_LBUTTON] & 0x80))
	PostButtonUp(VK_LBUTTON);
    if ((ksRButton & 0x80) && !(rgbKeyState[VK_RBUTTON] & 0x80))
	PostButtonUp(VK_RBUTTON);
    if ((ksMButton & 0x80) && !(rgbKeyState[VK_MBUTTON] & 0x80))
	PostButtonUp(VK_MBUTTON);

    // Set this flag indicating that another window was activate so that if we
    // were in menu mode when the sys error box came up, we know we should get
    // out because the actual mouse button/keyboard state may be different than
    // what the menu state thinks it is.
    //
    iActivatedWindow++;

    // Finally invalidate everything under the message box so it eventually
    // gets repainted.	We don't call InvalidateRect() or pass any RDW_*NOW
    // flag, because we still can't send any messages.
    //
    IRedrawWindow(hwndDesktop, &rcInvalidDesktop, NULL,
	    RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);

    // Let other applications run again.
    //
    LockMyTask(FALSE);

    // And restore fMessageBox before we return...
    //
    fMessageBox = fMessageBoxSave;

    return(BtnReturn);
}

int HardSysModalMessageBox(LPCSTR  lpszText,
			   LPCSTR  lpszCaption,
			   WORD   wBtnCnt,
			   WORD   wType)
{
    WORD  wBegBtn;
    int   iCurIndex;
    int   iCurButton;
    WORD  iButtonNo;
    int   iRetVal;
    WORD  wTemp;
    struct	
    {
	unsigned int InVal;
	char	     RetVal;
    } Param[3];

    /* If we're trying to bring up a hard sys modal message box
     * while another one is up, wait till the first one is through.
     * This protects our static save globals.  I'm not actually
     * sure this can ever happen (at least under DOS 3).
     */
#ifdef DEBUG
    if (fMessageBox)
        DebugErr(DBF_ERROR, "System message box already up");
#endif

    while (fMessageBox)
    {
	Yield();
    }

    fMessageBox = TRUE;

    wBegBtn = mpTypeIich[wType];   /* Index of Begining button */
    
    Param[0].InVal = Param[1].InVal = Param[2].InVal = 0;

    iCurIndex = 0;
    for (iButtonNo = 0; iButtonNo < wBtnCnt; iButtonNo++)
    {
	iCurButton = iCurIndex;
	switch (wBtnCnt)
	{
	case 1:     /* One button; Put it in Param[1] */
	    Param[1].InVal = SEBbuttons[wBegBtn];
	    Param[1].RetVal = rgReturn[wBegBtn];
	    iCurButton = 1;
	    break;

	case 2:     /* 2 Buttons; Put them in Param[0] and Param[2] */
	    Param[iCurIndex].InVal = SEBbuttons[wTemp = wBegBtn + iButtonNo];
	    Param[iCurIndex].RetVal = rgReturn[wTemp];
	    iCurIndex += 2;
	    break;

	case 3:     /* 3 Buttons; Put them in Param[0], [1] and [2] */
	    Param[iCurIndex].InVal = SEBbuttons[wTemp = wBegBtn + iButtonNo];
	    Param[iCurIndex].RetVal = rgReturn[wTemp];
	    iCurIndex++;
	    break;
	}

	/* Check for the default button */
	if (wDefButton == iButtonNo)
	    Param[iCurButton].InVal |= SEB_DEFBUTTON;
    }

    iRetVal = SysErrorBox(lpszText, lpszCaption,
	    Param[0].InVal, Param[1].InVal, Param[2].InVal);

    fMessageBox = FALSE;

    return((int)Param[iRetVal - SEB_BTN1].RetVal);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  MessageBox() -					 		    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IMessageBox(HWND hwndOwner, LPCSTR lpszText, LPCSTR lpszCaption, WORD wStyle)
{
    WORD    wBtnCnt;
    WORD    wType;
    WORD    wIcon;

#ifdef DEBUG
    if (!HqCurrent())
    {
	/* There is no task queue: Don't put up message boxes.
	 */
        if (lpszText)
        {
            OutputDebugString(lpszText);
            OutputDebugString("\r\n");
        }
        DebugErr(DBF_ERROR, "MessageBox failed: app not initialized");
	return 0;
    }
#endif

    /* If lpszCaption is NULL, then use "Error!" string as the caption 
       string */
    if (!lpszCaption)
	lpszCaption = szERROR;

    wBtnCnt = mpTypeCcmd[(wType = wStyle & MB_TYPEMASK)];
    
    /* Set the default button value */
    wDefButton = (wStyle & MB_DEFMASK) / (MB_DEFMASK & (MB_DEFMASK >> 3));
    
    if (wDefButton >= wBtnCnt)	 /* Check if valid */
	wDefButton = 0;		 /* Set the first button if error */

    /* Check if this is a hard sys modal message box */
    wIcon = wStyle & MB_ICONMASK;

    if(((wStyle & MB_MODEMASK) == MB_SYSTEMMODAL) &&
       ((wIcon == NULL) || (wIcon == MB_ICONHAND)))
    {
	/* It is a hard sys modal message box */
	return(HardSysModalMessageBox(lpszText, lpszCaption, wBtnCnt, wType));
    }
    else
    {
	return(SoftModalMessageBox(hwndOwner, lpszText, lpszCaption, wStyle));
    }
}

BOOL FAR IsSysFontAndDefaultMode(hdc)
register HDC hdc;
/* effects: Returns TRUE if font selected into DC is the system font AND
   the current mapping mode of the DC is MM_TEXT (Default mode); else
   returns false. This is called by interrupt time code so it needs to be
   in the fixed code segment. */
/* This function is the fix for Bug #8717 --02-01-90-- SANKAR  */
{
    return(GetCurLogFont(hdc) == hFontSys && (GetMapMode(hdc) == MM_TEXT));
}

void _fastcall SetWindowQueue(HWND hwnd, HQ hq)
{
    if (hwnd->hq != hq)
    {
	if (NEEDSPAINT(hwnd))
	    DecPaintCount(hwnd);
	hwnd->hq = hq;
	if (NEEDSPAINT(hwnd))
	    IncPaintCount(hwnd);
    }
}
