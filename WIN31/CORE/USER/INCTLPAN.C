/****************************************************************************/
/*									    */
/*  INCTLPAN.C -							    */
/*									    */
/*	Init Routines which are also used by the Control Panel		    */
/*									    */
/****************************************************************************/

#include "user.h"

/*-------------------------------------------------------------------------*/
/*									   */
/*  SetMinMaxInfo() -							   */
/*									   */
/*-------------------------------------------------------------------------*/

void FAR SetMinMaxInfo(void)

{
  /* Set up WM_GETMINMAXINFO block:
   *
   * rgpt[0] = Minimized size
   * rgpt[1] = Maximized size
   * rgpt[2] = Maximized position
   * rgpt[3] = Minimum tracking size
   * rgpt[4] = Maximize tracking size
   */

  /* Minimum size */
  rgptMinMax[0].x = rgwSysMet[SM_CXICON] + (cxBorder * 4);
  rgptMinMax[0].y = rgwSysMet[SM_CYICON] + (cyBorder * 4);

  /* Minimum tracking size */
  rgptMinMax[3].x = rgwSysMet[SM_CXMINTRACK];
  rgptMinMax[3].y = rgwSysMet[SM_CYMINTRACK];

  /* Maximize size */
  rgptMinMax[1].x = cxScreen + (cxSzBorderPlus1 << 1);
  rgptMinMax[1].y = cyScreen + (cySzBorderPlus1 << 1);

  /* Maximize position */
  rgptMinMax[2].x = -cxSzBorderPlus1;
  rgptMinMax[2].y = -cySzBorderPlus1;

  /* Max tracking size */
  rgptMinMax[4].x = rgptMinMax[1].x;
  rgptMinMax[4].y = rgptMinMax[1].y;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetKeyboardSpeed() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD API SetSpeed(WORD speed);	     // imported from keyboard driver

BOOL FAR SetKeyboardSpeed(BOOL fInquire)
{
  BOOL	  fItsThere = TRUE;

  if (fInquire)
      nKeyboardSpeed = SetSpeed(nKeyboardSpeed);
  else
      /* See if the SetSpeed routine is really capable. 
       */
      fItsThere = (SetSpeed(-1) != -1);

  return(fItsThere);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InitSizeBorderDimensions() -					    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Initialize size of sizeable window borders. */

void FAR InitSizeBorderDimensions(void)

{
  cxSzBorderPlus1 = cxSzBorder = cxBorder * clBorder;
  cxSzBorderPlus1 += cxBorder;

  cySzBorderPlus1 = cySzBorder = cyBorder * clBorder;
  cySzBorderPlus1 += cyBorder;

  cxCWMargin = (((cxSzBorderPlus1 + 7) & 0xFFF8) - cxSzBorderPlus1);
  cyCWMargin = cxCWMargin * cyBorder / cxBorder;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetCaretBlinkTime() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void API SetCaretBlinkTime(WORD cms)

{
  caret.cmsBlink = cms;
  if (caret.hwnd)
    {
      KillSystemTimer(caret.hwnd, -1);
      caret.hTimer = SetSystemTimer(caret.hwnd, 
                                    -1, caret.cmsBlink, 
				    CaretBlinkProc);
    }

}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InitBorderSysMetrics() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Initialize all system metrics which depend on the value of clBorder. */

void FAR InitBorderSysMetrics(void)

{
  rgwSysMet[SM_CXFRAME]	   = cxSzBorderPlus1;
  rgwSysMet[SM_CYFRAME]	   = cySzBorderPlus1;
  rgwSysMet[SM_CXMINTRACK] = (cxSysFontChar * 5) + (cxSzBorderPlus1 * 2) + 
	                     (oemInfo.bmFull.cx * 3);
  rgwSysMet[SM_CYMINTRACK] = cyCaption + (cySzBorder * 2);

/*  if (rgwSysMet[SM_CYMINTRACK] < (cyMinIcon=oemInfo.cyIcon+(cyBorder * 4)))
	  rgwSysMet[SM_CYMINTRACK] = cyMinIcon;*/

  rgwSysMet[SM_CXMIN]	   = rgwSysMet[SM_CXMINTRACK];
  rgwSysMet[SM_CYMIN]	   = rgwSysMet[SM_CYMINTRACK];
}
