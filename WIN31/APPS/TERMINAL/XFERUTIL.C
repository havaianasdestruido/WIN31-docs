/*===========================================================================*/
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*===========================================================================*/

#define NOLSTRING    TRUE  /* jtf win3 mod */
#include <windows.h>
#include "dcrc.h"
#include "dynacomm.h"
#include "task.h"


/*---------------------------------------------------------------------------*/
/* xferPauseResume() -                                                 [mbb] */
/*---------------------------------------------------------------------------*/

VOID xferPauseResume(bPause, bResume)        /* mbbx 2.00: xfer ctrls... */
BOOL  bPause;
BOOL  bResume;
{
   setXferCtrlButton(IDPAUSE, !(xferPaused = bPause) ? STR_PAUSE : STR_RESUME);

   if(bResume)
   {
      if(xferViewPause > 0)

      xferEndTimer = 0;
      xferWaitEcho = FALSE;
   }
}


/*---------------------------------------------------------------------------*/
/* xferStopBreak() -                                                   [mbb] */
/*---------------------------------------------------------------------------*/

VOID xferStopBreak(bStop)
BOOL  bStop;
{
   if(bStop)
   {
      xferBytes = 0;
      xferEndTimer = 0;
      xferWaitEcho = FALSE;
      xferStopped = TRUE;
   }
   else
      PostMessage(hTermWnd, WM_KEYDOWN, VK_CANCEL, 0L);
}


/*---------------------------------------------------------------------------*/
/* xferEnd() - Termination processing for file transfers.              [scf] */
/*---------------------------------------------------------------------------*/

VOID xferEnd()
{
   BYTE     OEMname[STR255];            /* jtf 3.20 */
   LPSTR lpBuffer;                              /* rjs bugs 016 */

   if (xferFlag == XFRRCV)                         /* rjs bugs 016 */
   {
      lpBuffer = GlobalLock(xferBufferHandle);  /* rjs bugs 016 */
      if (xferBufferCount > 0)                  /* rjs bugs 016 */
         _lwrite((int)xferRefNo, (LPSTR)lpBuffer,(WORD) xferBufferCount); /* rjs bugs 016 */
      GlobalUnlock(xferBufferHandle);           /* rjs bugs 016 */
      xferBufferCount = 0;                      /* rjs bugs 016 */
      GlobalFree(xferBufferHandle);             /* rjs bugs 016 */
   }

   if(xferViewPause > 0)
   {
      xferViewPause = 0;
      xferViewLine  = 0;
   }

   xferFlag = XFRNONE;
   xferWaitEcho = FALSE;
   xferStopped = FALSE;
   chrHeight = stdChrHeight;
   chrWidth = stdChrWidth;

   showXferCtrls(NULL);                      /* mbbx 2.00: xfer ctrls... */
   xferPauseResume(FALSE, FALSE);

   *strRXErrors =
   *strRXBytes =
   *strRXFname =
   *strRXFork = 0;

   if(xferRefNo)
      close(xferRefNo);
   LoadString(hInst, STR_TEMPFILE, (LPSTR) xferVRefNum+(*xferVRefNum)+1, 16);
   AnsiToOem((LPSTR) (xferVRefNum+1), (LPSTR) OEMname); /* jtf 3.20 */
   if(fileExist(OEMname)) /* jtf 3.20 */
      unlink(xferVRefNum+1);
   KER_getflag = FALSE;

   flashIcon(TRUE, TRUE);

}


/*---------------------------------------------------------------------------*/
/* rxEventLoop() -                                              [scf]        */
/*---------------------------------------------------------------------------*/

/* mbbx 1.04: moved from RXEVNTLP.C ... */

VOID rxEventLoop()
{
   MSG msg;

/* changed if to while to handle all stacked messages. tss 5/26/87*/
   while(PeekMessage((LPMSG) &msg, NULL, 0, 0, FALSE))
      mainEventLoop ();
}


