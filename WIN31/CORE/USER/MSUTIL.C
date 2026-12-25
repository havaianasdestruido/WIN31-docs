/****************************************************************************/
/*									    */
/*  MSUTIL.C -								    */
/*									    */
/*	Miscellaneous Messaging Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  CancelMode() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL CancelMode(hwnd)

register HWND hwnd;

{
  if (hwnd != NULL)
    {
      if (hwnd != hwndCapture)
	  CancelMode(hwndCapture);
      SendMessage(hwnd, WM_CANCELMODE, 0, 0L);
    }
}

/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  SendSizeMessages() -                                                    */
/*                                                                          */
/*--------------------------------------------------------------------------*/

void FAR PASCAL SendSizeMessage(hwnd, cmdSize)
register HWND hwnd;
WORD          cmdSize;
{
  SendMessage(hwnd, WM_SIZE, (WPARAM)cmdSize,
	MAKELPARAM(hwnd->rcClient.right - hwnd->rcClient.left,
	hwnd->rcClient.bottom - hwnd->rcClient.top));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  AdjustWindowRect() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IAdjustWindowRect(lprc, style, fMenu)

LPRECT lprc;
LONG   style;
BOOL   fMenu;

{
    AdjustWindowRectEx(lprc, style, fMenu, (DWORD)0);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  AdjustWindowRectEx() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IAdjustWindowRectEx(lprc, style, fMenu, dwExStyle)

LPRECT lprc;
DWORD  style;
BOOL   fMenu;
DWORD  dwExStyle;

{
  register int cx;
  register int cy;

  cx = cxBorder;
  cy = cyBorder;

  if (fMenu)
      lprc->top -= rgwSysMet[SM_CYMENU];

  /* Let us first decide if it is no-border, single border or dlg border */
  
  /* Check if the WS_EX_DLGMODALFRAME bit is set, if so Dlg border */
  if(dwExStyle & WS_EX_DLGMODALFRAME)
  {
	cx *= (CLDLGFRAME + 2*CLDLGFRAMEWHITE + 1);
	cy *= (CLDLGFRAME + 2*CLDLGFRAMEWHITE + 1);
  }
  else
  {
    /* C6.0 will not generate jump table for this switch because of the
     * range of values tested in case statemts;
     */
    switch (HIWORD(style) & HIWORD(WS_CAPTION))
    {
      case HIWORD(WS_CAPTION):
      case HIWORD(WS_BORDER):
	  break;	/* Single border */

      case HIWORD(WS_DLGFRAME):
	  cx *= (CLDLGFRAME + 2*CLDLGFRAMEWHITE + 1);
	  cy *= (CLDLGFRAME + 2*CLDLGFRAMEWHITE + 1);
	  break;	/* Dlg Border */

      default:		/* case 0 */
	  cx = 0;	/* No border */
	  cy = 0;
	  break;
    }
  }


  if((HIWORD(style) & HIWORD(WS_CAPTION)) == HIWORD(WS_CAPTION))
      lprc->top -= (cyCaption - cyBorder);
	
  if(cx || cy)
	InflateRect(lprc, cx, cy);

  /* Shouldn't we check if it has DLG frame and if so skip the following ?? */
  if (style & WS_SIZEBOX)
      InflateRect(lprc, cxSzBorder, cySzBorder);
}

/*----------------------------------------------------------------------*/
/*									*/
/*    GetCharDimensions(hDC, lpTextMetrics)				*/
/*									*/
/*	This function loads the Textmetrics of the font currently	*/
/*    selected into the hDC and returns the Average char width of the   */
/*    font; Pl Note that the AveCharWidth value returned by the Text    */
/*    metrics call is wrong for proportional fonts. So, we compute them */
/*	On return, lpTextMetrics contains the text metrics of the 	*/
/*	currently selected font.					*/
/*									*/
/*----------------------------------------------------------------------*/

int  FAR  PASCAL  GetCharDimensions(HDC hDC, LPTEXTMETRIC lpTextMetrics)
{
  int  cxWidth;
  int  i;
  char AveCharWidthData[52];

  /* Store the System Font metrics info. */
  GetTextMetrics(hDC, lpTextMetrics);

  if (!(lpTextMetrics -> tmPitchAndFamily & 1)) /* If !variable_width font */
      cxWidth = lpTextMetrics -> tmAveCharWidth;
  else
    {
      /* Change from tmAveCharWidth.  We will calculate a true average as
         opposed to the one returned by tmAveCharWidth. This works better 
         when dealing with proportional spaced fonts. */

      for (i=0;i<=25;i++)
           AveCharWidthData[i] = (char)(i+(int)'a');
      for (i=0;i<=25;i++)
           AveCharWidthData[i+26] = (char)(i+(int)'A');
      cxWidth = LOWORD(GetTextExtent(hDC,AveCharWidthData,52)) / 26;

      cxWidth = (cxWidth + 1) / 2;	// round up

#if 0
      {
      char buf[80];
      wsprintf(buf, "cxWidth = %d tmAveCharWidth %d\r\n", cxWidth, lpTextMetrics -> tmAveCharWidth);
      OutputDebugString(buf);
      }
#endif

    }

  return(cxWidth);
}

/*----------------------------------------------------------------------*/
/*									*/
/*    GetAveCharWidth(hDC)						*/
/*									*/
/*	This function loads the Textmetrics of the font currently	*/
/*    selected into the hDC and returns the Average char width of the   */
/*    font; Pl Note that the AveCharWidth value returned by the Text    */
/*    metrics call is wrong for proportional fonts. So, we compute them */
/*	On return, lpTextMetrics contains the text metrics of the 	*/
/*	currently selected font.					*/
/*									*/
/*----------------------------------------------------------------------*/

int  FAR GetAveCharWidth(hDC)

HDC  hDC;

{
  TEXTMETRIC   TextMetric;

  return(GetCharDimensions(hDC, &TextMetric));
}

BOOL _fastcall IsSharedClassBrush(CLS* pclsCheck)
{
    CLS* pcls;

    for (pcls = pclsList; pcls != NULL; pcls = pcls->pclsNext)
    {
        if (pcls != pclsCheck && pcls->hbrBackground == pclsCheck->hbrBackground)
            return TRUE;
    }
    return FALSE;
}

// Called by SetClassWord to do the actual work of changing the class brush.
//
HBRUSH SetClassBrush(HWND hwnd, HBRUSH hbrNew)
{
    CLS* pcls = hwnd->pcls;

    HBRUSH hbrOld = pcls->hbrBackground;

    if ((hbrNew > (HBRUSH)COLOR_ENDCOLORS) && IsGDIObject(hbrNew) != GDIOBJ_BRUSH)
    {
        DebugErr(DBF_ERROR, "SetClassWord: Invalid class brush");
        return NULL;
    }

    if (hbrNew != hbrOld)
    {
        // Make the old brush public again if possible.
        //
        if (hbrOld > (HBRUSH)COLOR_ENDCOLORS)
        {
            CLS* pclsT;

            // If this brush is still in use in another class, then it must
            // remain public...
            //
            for (pclsT = pclsList; pclsT != NULL; pclsT = pclsT->pclsNext)
            {
                if (pclsT != pcls && pclsT->hbrBackground == hbrOld)
                    break;
            }
            if (!pclsT)
                MakeObjectPrivate(hbrOld, FALSE);
        }

        // Make the new brush private
        //
        if (hbrNew > (HBRUSH)COLOR_ENDCOLORS)
            MakeObjectPrivate(hbrNew, TRUE);

        pcls->hbrBackground = hbrNew;
    }
    return hbrOld;
}
