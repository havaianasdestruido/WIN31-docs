/*===========================================================================*/
/*                                                                           */
/*  Windows DynaComm version 1.x -- Dynamic Communications for Windows 2.x   */
/*                                                                           */
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*---------------------------------------------------------------------------*/
/* This material is an unpublished work containing trade secrets which are   */
/* the property of Future Soft Engineering, Inc., and is subject to a        */
/* license therefrom.  It may not be disclosed, reproduced, adapted, merged, */
/* translated, or used in any manner without prior written consent from FSE. */
/*===========================================================================*/

#define NOLSTRING    TRUE  /* jtf win3 mod */
#include <windows.h>
#include "dcrc.h"
#include "dynacomm.h"
#include "task.h"
#include "dcdata.h"
#include "video.h"
#include "printfil.h"


/*---------------------------------------------------------------------------*/
/* mainProcess() - main process loop; called from _INITCODE:WINMAIN    [mbb] */
/*---------------------------------------------------------------------------*/

VOID FAR mainProcess()
{
   doneFlag = FALSE;                         /* mbbx 1.04 */
   repeat
   {
      mainEventLoop();

      if(activTerm)
            termSpecial();

      if (xferFlag == XFRBSND) 
      {
         xSndBFile();
         xferEnd();
      }
      else if(xferFlag == XFRBRCV)
      {
         xRcvBFile();
         xferEnd();
      }

   }
   until(doneFlag);
}


/*---------------------------------------------------------------------------*/
/* mainEventLoop() - Main input from the application queue             [mbb] */
/*---------------------------------------------------------------------------*/

VOID FAR mainEventLoop()
{
   idleProcess();

#ifdef OLDCODE    /* rjs bug2 006 */
   if(checkInputBuffer(&msg) || PeekMessage((LPMSG) &msg, NULL, 0, 0, TRUE))
#else
   if(PeekMessage((LPMSG) &msg, NULL, 0, 0, TRUE))
#endif
   {
       if(!IsDialogMessage(hdbmyControls, (LPMSG) &msg) && 
          !IsDialogMessage(hdbXferCtrls, (LPMSG) &msg))   /* mbbx 1.04: fkeys */
            DispatchMessage((LPMSG) &msg);

   }
}


/*---------------------------------------------------------------------------*/
/* idleProcess() -                                                     [mbb] */
/*---------------------------------------------------------------------------*/

VOID FAR idleProcess()
{
   long  secs;
   long  finalTicks;
   HWND  hwnd;

   updateTimer();

   if((xferFlag != XFRBSND) && (xferFlag != XFRBRCV))
   {
      if(mdmConnect())                       /* mbbx 1.10: carrier... */
      {
         if(mdmOnLine)
            delay(6, NULL);                  /* mbbx: why ??? */

         modemReset();
         timerAction(mdmOnLine, mdmOnLine);  /* mbbx 1.03 */
      }

      cursorAdjust();
      if(activTerm)
         blinkCursor();
   }
}


/*---------------------------------------------------------------------------*/
/* updateTimer() -                                                     [mbb] */
/*---------------------------------------------------------------------------*/

VOID FAR updateTimer()                       /* mbbx 2.00: fkeys... */
{
/* rjs bug2 001 */
   if(GetCurrentTime() >= gIdleTimer)        
   {
      gIdleTimer = GetCurrentTime() + 900;

      if((hItWnd != NULL) && IsWindowVisible(hdbmyControls))
         updateFKeyButton(MAKELONG(GetDlgItem(hdbmyControls, IDTIMER), BN_PAINT), FKB_UPDATE_TIMER);
   }
/* end rjs bug2 001 */
#ifdef OLDCODE
   if ( (hItWnd != NULL) && (!doneFlag) )    /* jtf 3.20 3.14 */
      if(IsWindowVisible(hdbmyControls))
         updateFKeyButton(MAKELONG(GetDlgItem(hdbmyControls, IDTIMER), BN_PAINT), FKB_UPDATE_TIMER);
#endif
}

/*---------------------------------------------------------------------------*/
/* updateFKeyButton() -                                                [mbb] */
/*---------------------------------------------------------------------------*/

BOOL updateFKeyButton(lParam, status)        /* mbbx 2.01.163 ... */
LONG  lParam;
WORD  status;
{
   BOOL     updateFKeyButton = FALSE;
   HDC      hDC;
   RECT     timerRect, saveRect;
   DOSTIME  time;
   LONG     delta;
   BYTE     text[80];
   HBRUSH   hBrush, hOldBrush;
   DWORD    textExtent;
   LONG     secs;       /* rjs bugs 004 */

   if(IsWindowVisible((HWND) LOWORD(lParam)))
   {
      hDC = GetWindowDC((HWND) LOWORD(lParam));

      GetClientRect((HWND) LOWORD(lParam), (LPRECT) &timerRect);
      CopyRect((LPRECT) &saveRect, (LPRECT) &timerRect);
      InflateRect((LPRECT) &timerRect, -1, -1);

      switch(HIWORD(lParam))
      {
      case BN_CLICKED:
         if(updateFKeyButton = !(status & FKB_DISABLE_CTRL))
         {
            InvertRect(hDC, (LPRECT) &timerRect);
            delay(6, NULL);
            InvertRect(hDC, (LPRECT) &timerRect);
         }
         else
            sysBeep();
         break;

      case BN_PAINT:
         if(status & FKB_UPDATE_TIMER)
         {
            readDateTime(&time);

            if(timerActiv)
            {
               date2secs(&time, &delta);              /* rjs bugs 004 */
               date2secs(startTimer, &secs);          /* rjs bugs 004 */

#ifdef OLDCODE /* rjs bugs 004 */
               delta = ((LONG) time.hour * 3600 + time.minute * 60 + time.second) - 
                       ((LONG) startTimer->hour * 3600 + startTimer->minute * 60 + startTimer->second);
#endif

               delta -= secs;                         /* rjs bugs 004 */
               time.hour = delta / 3600;
               delta -= (long) time.hour * 3600;
               time.minute = delta / 60;
               time.second = delta - time.minute * 60;
               sprintf(text, "%2.2d:%2.2d:%2.2d", time.hour, time.minute, time.second);
            }
            else
               getTimeString(text, &time);

            if(time.hour != lastTime.hour)
               status |= FKB_UPDATE_BKGD;
         }
         else
            SendMessage(LOWORD(lParam), WM_GETTEXT, 80, (LONG) ((LPSTR) text));

         if(status & FKB_UPDATE_BKGD)
         {
            hBrush = CreateSolidBrush(RGB(vidAttr[ANORMAL & AMASK].bkgd[VID_RED], 
                                          vidAttr[ANORMAL & AMASK].bkgd[VID_GREEN], 
                                          vidAttr[ANORMAL & AMASK].bkgd[VID_BLUE]));
            hOldBrush = (HBRUSH) SelectObject(hDC, hBrush);

            RoundRect(hDC, timerRect.left, timerRect.top, 
                      timerRect.right, timerRect.bottom, 10, 10);

            SelectObject(hDC, hOldBrush);
            DeleteObject(hBrush);
         }

         if((status & FKB_UPDATE_BKGD) || (time.second != lastTime.second))
         {
            InflateRect((LPRECT) &timerRect, -4, -1);
            textExtent = GetTextExtent(hDC, (LPSTR) text, strlen(text));

            SetBkColor(hDC, RGB(vidAttr[ANORMAL & AMASK].bkgd[VID_RED], 
                                vidAttr[ANORMAL & AMASK].bkgd[VID_GREEN], 
                                vidAttr[ANORMAL & AMASK].bkgd[VID_BLUE]));

            if(!(status & FKB_DISABLE_CTRL))
            {
               SetTextColor(hDC, RGB(vidAttr[ANORMAL & AMASK].text[VID_RED], 
                                     vidAttr[ANORMAL & AMASK].text[VID_GREEN], 
                                     vidAttr[ANORMAL & AMASK].text[VID_BLUE]));

               DrawText(hDC, (LPSTR) text, strlen(text), (LPRECT) &timerRect, 
                        (LOWORD(textExtent) < (timerRect.right - timerRect.left)) ? 
                        DT_CENTER | DT_SINGLELINE | DT_VCENTER : DT_LEFT | DT_SINGLELINE | DT_VCENTER);
            }
            else
            {
               if((timerRect.right -= timerRect.left) > LOWORD(textExtent))
               {
                  timerRect.left = (saveRect.right - LOWORD(textExtent)) / 2;
                  timerRect.right = LOWORD(textExtent);
               }

               if((timerRect.bottom -= timerRect.top) > HIWORD(textExtent))
               {
                  timerRect.top = (saveRect.bottom - HIWORD(textExtent)) / 2;
                  timerRect.bottom = HIWORD(textExtent);
               }

               hBrush = CreateSolidBrush(RGB(vidAttr[ANORMAL & AMASK].text[VID_RED], 
                                             vidAttr[ANORMAL & AMASK].text[VID_GREEN], 
                                             vidAttr[ANORMAL & AMASK].text[VID_BLUE]));

               GrayString(hDC, hBrush, NULL, (DWORD) ((LPSTR) text), strlen(text), 
                          timerRect.left, timerRect.top, timerRect.right, timerRect.bottom);

               DeleteObject(hBrush);
            }

            if(status & FKB_UPDATE_TIMER)
               lastTime = time;
         }
         break;
      }

      ReleaseDC((HWND) LOWORD(lParam), hDC);
   }

   return(updateFKeyButton);
}


/*---------------------------------------------------------------------------*/
/* getTimeString() -                                                   [mbb] */
/*---------------------------------------------------------------------------*/

VOID getTimeString(str, time)                /* mbbx 2.00: intl date/time... */
BYTE     *str;
DOSTIME  *time;
{
   BYTE  work[16];

   work[0] = 0;

   if(!intlData.iTime)                       /* 12 Hour Clock */
   {
      if(time->hour < 12)
      {
         if(intlData.s1159[0] != 0)
            sprintf(work, " %s", intlData.s1159);
      }
      else
      {
         time->hour -= 12;

         if(intlData.s2359[0] != 0)
            sprintf(work, " %s", intlData.s2359);
      }

      if(time->hour == 0)
         time->hour = 12;
   }

   sprintf(str, "%02d%s%02d%s%02d%s", time->hour, intlData.sTime, time->minute, intlData.sTime, time->second, work);
}


/*---------------------------------------------------------------------------*/
/* cursorAdjust() - Catch terminal paint up with received characters.  [scf] */
/*---------------------------------------------------------------------------*/

VOID FAR cursorAdjust ()
{
   if(termDirty || (nScroll != 0))           /* mbbx: termLine -> termDirty */
      termCleanUp();
}


/*---------------------------------------------------------------------------*/
/* blinkCursor() -                                                      [scf]*/
/*---------------------------------------------------------------------------*/

VOID NEAR blinkCursor()
{
   RECT  rect;

   if(activTerm && (cursorOn > 0) && (GetCurrentTime() >= cursorTick))  /* mbbx 1.10: use msec... */
   {
      rectCursor(&rect);
      if(cursBlinkOn && memcmp(&cursorRect, &rect, sizeof(RECT)))
         toggleCursor(&cursorRect);

      cursorRect = rect;
      if(!cursBlinkOn || trmParams.cursorBlink)    /* mbbx 1.10: CUA */
         toggleCursor(&cursorRect);
      cursorTick = GetCurrentTime() + GetCaretBlinkTime();  /* mbbx 1.10: lilly... */
   }
}


/*---------------------------------------------------------------------------*/
/* checkInputBuffer() - support keystroke buffering (type-ahead)       [mbb] */
/*---------------------------------------------------------------------------*/

#define MAX_INPUT_BUFFER         64          /* allows 32 keystrokes */

WORD  inputBufferItems = 0;
MSG   inputBuffer[MAX_INPUT_BUFFER];

BOOL NEAR checkInputBuffer(msg)              /* mbbx: support type-ahead */
MSG   *msg;
{
   WORD  ndx;

   if((kbdLock == KBD_BUFFER) || ((kbdLock == KBD_WAIT) ) || 
      ((inputBufferItems > 0) ))   /* mbbx 2.00 ... */
   {
      while(PeekMessage((LPMSG) msg, NULL, WM_KEYFIRST, WM_KEYLAST, TRUE))
      {
         if((msg->message == WM_KEYUP) && (inputBufferItems == 0))
            return(TRUE);
         else if(((msg->message == WM_KEYDOWN) || (msg->message == WM_KEYUP)) && 
                 (((msg->wParam >= '0') && (msg->wParam <= 'Z')) || (msg->wParam >= 0x80)))
         {
                                             /* mbbx 2.00: new xlate scheme... */
            if(!TranslateMessage((LPMSG) msg) || !PeekMessage((LPMSG) msg, NULL, WM_CHAR, WM_CHAR, TRUE))
               continue;
         }

         if(inputBufferItems < MAX_INPUT_BUFFER)
            inputBuffer[inputBufferItems++] = *msg;
         else
            sysBeep();
      }
   }
   else if(PeekMessage((LPMSG) msg, NULL, WM_CHAR, WM_CHAR, TRUE))   /* mbbx 2.00: xlated keydowns are posted!!! */
   {
      return(TRUE);
   }
   else if(inputBufferItems > 0)
   {
      *msg = inputBuffer[0];
      msg->hwnd = GetFocus();

      inputBufferItems -= 1;
      for(ndx = 0; ndx < inputBufferItems; ndx++)
         inputBuffer[ndx] = inputBuffer[ndx+1];

      return(TRUE);
   }

   return(FALSE);
}


