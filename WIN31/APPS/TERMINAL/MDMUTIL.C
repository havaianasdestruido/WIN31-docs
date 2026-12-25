/*===========================================================================*/
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*===========================================================================*/

#define  NOGDICAPMASKS     TRUE
#define  NOICONS	         TRUE
#define  NOKEYSTATES       TRUE
#define  NOSYSCOMMANDS     TRUE
#define  NOATOM	         TRUE
#define  NOCLIPBOARD       TRUE
#define  NODRAWTEXT	      TRUE
#define  NOMINMAX	         TRUE
#define  NOOPENFILE	      TRUE
#define  NOSCROLL	         TRUE
#define  NOTEXTMETRIC      TRUE
#define  NOHELP            TRUE
#define  NOPROFILER	      TRUE
#define  NODEFERWINDOWPOS  TRUE
#define  NOPEN             TRUE
#define  NO_TASK_DEFINES   TRUE
#define  NOLSTRING         TRUE
#define  USECOMM

#include <windows.h>
#include "dcrc.h"
#include "dynacomm.h"
#include "task.h"
#include "connect.h"

/*---------------------------------------------------------------------------*/
/* mdmConnect() -                                                      [mbb] */
/*---------------------------------------------------------------------------*/

/* NOTE: PATCH until WIN COMM DRV is fixed!!! */

#define DEB_MSR_OFFSET           35          /* mbbx 1.10: carrier... */
#define DEB_MSR_RLSD             0x80

BOOL mdmConnect()                            /* mbbx 2.00: network... */
{
   BOOL     bCarrier = FALSE;
   LPBYTE   lpMSR;

   if(trmParams.fCarrier)
   {
      switch(trmParams.comDevRef)
      {
      case ITMWINCOM:
         lpMSR = ((LPBYTE) SetCommEventMask(sPort, 0)) + DEB_MSR_OFFSET;
         bCarrier = (*lpMSR & DEB_MSR_RLSD) ? TRUE : FALSE;
         break;

      default:
         bCarrier = TRUE;
         break;
      }

      if(mdmOnLine != bCarrier)
      {
         if(!(mdmOnLine = bCarrier))
         {
         }

         return(TRUE);
      }
   }

   return(FALSE);
}


/*---------------------------------------------------------------------------*/
/* modemReset() - Send XON character to the serial port.               [mbb] */
/*---------------------------------------------------------------------------*/

VOID modemReset()                            /* mbbx 2.00: network... */
{
   switch(trmParams.comDevRef)
   {
   case ITMWINCOM:
      switch(trmParams.flowControl)
      {
      case ITMXONFLOW:
         EscapeCommFunction(sPort, SETXON);
         break;
      case ITMHARDFLOW:
         EscapeCommFunction(sPort, SETRTS);
         break;
      }
      break;

   }
   
   sPortErr = FALSE;
}


/*---------------------------------------------------------------------------*/
/* modemBreak() - Send BREAK signal to the serial port.                [mbb] */
/*---------------------------------------------------------------------------*/

/* NOTE: units for modemSendBreak are approx. 1/9 secs ( = 7 ticks)          */
/*---------------------------------------------------------------------------*/
/* VT100 standards for BREAK signals are as follows:                         */
/*                                                                           */
/*       short break:         0.233 sec   =    2 units                       */
/*        long break:         3.500 sec   =   30 units                       */
/*                                                                           */

VOID modemSendBreak(nCount)                  /* mbbx 2.00: network... */
int   nCount;
{
   DCB      dcb;                             /* slc nova 051 */

   switch(trmParams.comDevRef)
   {
   case ITMWINCOM:
      if(nCount > 2)                         /* slc nova 051 moved... */
      {
         if(GetCommState(sPort, (DCB FAR *)&dcb) == 0)   /* slc nova 051 */
         {
            dcb.fRtsDisable = TRUE;
            dcb.fDtrDisable = TRUE;
            SetCommState((DCB FAR *)&dcb);
         }
      }

      SetCommBreak(sPort);
      delay(nCount*7, NULL);
      ClearCommBreak(sPort);

      if(nCount > 2)                         /* slc nova 051 moved... */
      {
         if(GetCommState(sPort, (DCB FAR *)&dcb) == 0)   /* slc nova 051 */
         {
            dcb.fRtsDisable  = FALSE;
            dcb.fDtrDisable  = FALSE;
            SetCommState((DCB FAR *)&dcb);
         }
      }
      break;

   case  ITMDLLCONNECT:                      /* rjs bug2 */
      DLL_modemSendBreak(ghCCB, nCount);
      break;

   }/* switch */

   resetSerial(&trmParams, FALSE, FALSE, NULL);
}


/*---------------------------------------------------------------------------*/
/* modemBytes() -                                                      [mbb] */
/*---------------------------------------------------------------------------*/

VOID NEAR WIN_modemBytes()                   /* mbbx 2.00: network... */
{
   COMSTAT  serInfo;

   if((serCount = ReadComm(sPort, (LPSTR) serBytes+1, LOCALMODEMBUFSZ-1)) <= 0)
   {
      GetCommError(sPort, (COMSTAT FAR *) &serInfo);    /* reset after error */

      if(trmParams.flowControl == ITMHARDFLOW)     /* rjs bug2 003 */
      {
         if(serInfo.cbInQue < 100)
            modemReset();
      }

      if((serInfo.status & CSTF_XOFFSENT) || (serInfo.status & CSTF_CTSHOLD) || (serInfo.status & CSTF_DSRHOLD))
      {
         if(serInfo.cbInQue < 100)
            modemReset();
      }

      if(serCount < 0)
         serCount = -serCount;
   }
}


WORD modemBytes()                            /* mbbx 2.00: network... */
{
   LPCONNECTOR_CONTROL_BLOCK  lpCCB;         /* slc nova 031 */

   if(serNdx > 0)
      return(serCount - (serNdx-1));

   switch(trmParams.comDevRef)
   {
   case ITMWINCOM:
      WIN_modemBytes();
      break;

   case ITMDLLCONNECT:                       /* slc nova 012 bjw nova 002 */
      serCount = DLL_ConnectBytes(ghCCB);    /* slc nova 031 */
      if((lpCCB = (LPCONNECTOR_CONTROL_BLOCK)GlobalLock(ghCCB)) != NULL) /* slc nova 031 */
      {
         if(serCount == CONNECT_READ_ERROR)
            serCount = lpCCB->wReadBufferRead;

         lmovmem((LPSTR)lpCCB->lpReadBuffer, (LPSTR)(serBytes + 1), (WORD)serCount);
         GlobalUnlock(ghCCB);
      }
      break;
   }

   if(serCount > 0)
      serNdx = 1;                            /* indicates chars to process */

   return(serCount);
}


/*---------------------------------------------------------------------------*/
/* getMdmChar() - Get a modem character out of local buffer.           [mbb] */
/*---------------------------------------------------------------------------*/

/* NOTE:  modemBytes() must be called prior to this routine */

BYTE getMdmChar(bText)
BOOL  bText;                                 /* mbbx 1.06A: ics new xlate... */
{
   BYTE nextChar;

   nextChar = serBytes[serNdx++];
   if(serNdx > serCount)
      serNdx = 0;

   if(trmParams.parity != ITMNOPARITY)       /* mbbx 2.00: mask if parity used... */
      nextChar &= 0x7F;

   if(bText && (trmParams.language > ICS_NONE) && (termState == NULL))  /* mbbx 1.06A: ics new xlate... */
   {
      if(nextChar >= 0x80)                   /* slc swat */
      {
         if(trmParams.setIBMXANSI)
            nextChar = ansiXlateTable[nextChar];   /* IBM extended to ANSI */
      }
      else
      {
         if(trmParams.language > ICS_NONE)
            nextChar = icsXlateTable[nextChar];    /* ISO char to ANSI */
      }
   }

   return(nextChar);
}


/*---------------------------------------------------------------------------*/
/* getRcvChar() -                                                      [mbb] */
/*---------------------------------------------------------------------------*/

BOOL getRcvChar(theChar, charMask)
BYTE  *theChar;
BYTE  charMask;
{
   if(modemBytes())
   {
      *theChar = getMdmChar(FALSE);          /* mbbx 1.06A: ics new xlate */

      if(charMask != NULL)
         *theChar &= charMask;

      return(TRUE);
   }

   *theChar = 0;
   return(FALSE);
}


/*---------------------------------------------------------------------------*/
/* waitRcvChar() -                                                     [mbb] */
/*---------------------------------------------------------------------------*/

BOOL waitRcvChar(theChar, timeOut, charMask, charFirst, ...)
BYTE  *theChar;
WORD  timeOut;                               /* units = 1/10th sec */
BYTE  charMask;
BYTE  charFirst;
{
   LONG  waitTicks = 0L;
   WORD  *charList;

   repeat
   {
      if(timeOut & 0x8000)
      {
         mainEventLoop(FALSE);               /* slc */
         if(xferStopped)
            break;
      }

      if(getRcvChar(theChar, charMask))
      {
         if(charFirst == NULL)
            return(TRUE);

         for(charList = (WORD *) &charFirst; *charList != NULL; charList += 1)
            if((BYTE) *charList == *theChar)
               return(TRUE);
      }

      if(waitTicks == 0L)
      {
         waitTicks = tickCount() + ((timeOut & 0x7FFF) * 6);
         timeOut |= 0x8000;
      }
   }
   until(tickCount() >= waitTicks);          /* ... mbbx 2.00: fix slow receives */

   *theChar = 0;
   return(FALSE);
}


/*---------------------------------------------------------------------------*/
/* flushRBuf() -                                                       [mbb] */
/*---------------------------------------------------------------------------*/

VOID flushRBuff()
{
   if(modemBytes())
      delay(6, NULL);                        /* mbbx: wtf??? */

   while(modemBytes())
      serNdx = 0;                            /* mbbx: dump serBytes data */
}


/*---------------------------------------------------------------------------*/
/* checkUserAbort() -                                                  [mbb] */
/*---------------------------------------------------------------------------*/
BOOL checkUserAbort()
{
   BOOL checkUserAbort = FALSE;


   if(PeekMessage((LPMSG) &msg, hdbXferCtrls, 0, 0, PM_REMOVE))
   {
      if((msg.hwnd != xferCtlStop) || (msg.message < WM_MOUSEFIRST) || (msg.message > WM_MOUSELAST))
         IsDialogMessage(hdbXferCtrls, (LPMSG) &msg);
   }

   while(PeekMessage((LPMSG) &msg, NULL, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE))
   {
      if((msg.message == WM_KEYDOWN) && (msg.wParam == VK_CANCEL))
         checkUserAbort = TRUE;
   }

   return(checkUserAbort);
}


/*---------------------------------------------------------------------------*/
/* modemWrite() - Send data to comm port (no special processing here)  [mbb] */
/*---------------------------------------------------------------------------*/

BOOL NEAR WIN_modemWrite(lpData, nSize)
LPSTR    lpData;
int      nSize;
{
   BOOL     modemWrite = TRUE;
   int      nRemain, nBytes, nSent;
   COMSTAT  serInfo;
   BYTE     str[80];

   

   for(nRemain = nSize; nRemain > 0; nRemain -= nSent)
   {
      nBytes = nRemain;

      if((nSent = WriteComm(sPort, (LPSTR) lpData+(nSize-nRemain), nBytes)) <= 0)
      {
         GetCommError(sPort, (COMSTAT FAR *) &serInfo);
         nSent = -nSent;

         if((serInfo.status & CSTF_XOFFHOLD) || (serInfo.status & CSTF_CTSHOLD) || (nBytes==0))    /* mbbx 1.10: CUA... */
         {
            if((serInfo.status & CSTF_CTSHOLD))
            {
               sPortErr = TRUE;
               return(FALSE);
            }

            rxEventLoop();

            if ((xferStopped == TRUE) && (xferFlag != XFRNONE))
            {
               modemWrite = TRUE;
               return(modemWrite);
            } 
            if(checkUserAbort())
            {
               switch(trmParams.flowControl)
               {
               case ITMXONFLOW:
                  modemReset();
                  break;

               case ITMHARDFLOW:
                  trmParams.flowControl = ITMNOFLOW;
                  resetSerial(&trmParams, FALSE, FALSE, NULL);
                  break;
               }
               modemWrite = FALSE;
               break;
            }/* if checkUserAbort */
         }/* if serInfo.hold */
      }/* if writeComm */
   }/* for */

   if(xferBreak)                             /* mbbx 2.00: xfer ctrls... */
   {
      setXferCtrlButton(IDSTOP, STR_STOP);
      xferBreak = FALSE;
   }

   return(modemWrite);
}/* WIN_modemWrite */


/* ----------------------------------------------------------------------- */

BOOL  bgOutStandingWrite = FALSE;   /* slc swat */

BOOL modemWrite(lpData, nSize)               /* mbbx 2.00: network... */
LPSTR    lpData;
int      nSize;
{
   LPCONNECTOR_CONTROL_BLOCK  lpCCB;         /* slc nova 031 */
   BOOL  bResult = FALSE;                    /* slc swat */

   if (nSize == 0)    /* mbbx 2.00.04: check outgoing buffer... */
   {
      switch(trmParams.comDevRef)
      {
      case ITMDLLCONNECT:                       /* slc nova 028 */
         if((lpCCB = (LPCONNECTOR_CONTROL_BLOCK)GlobalLock(ghCCB)) != NULL)
         {
            lpCCB->wWriteBufferUsed = nSize;    /* slc nova 031 */
            GlobalUnlock(ghCCB);
            DLL_WriteConnector(ghCCB);
         }
         break;
      }
      return(TRUE);
   }


   /* We cannot allow recursive calls to the modemWrite() sub,
      cuz we stack overflow!  Design issue: caller should check
      this return value and re-call with same data!
   */
   if(bgOutStandingWrite)                    /* slc swat */
   {
      sysBeep();
      return(FALSE);
   }
   else
      bgOutStandingWrite = TRUE;



   switch(trmParams.comDevRef)
   {
   case ITMWINCOM:
      bResult = WIN_modemWrite(lpData, nSize);
      break;

   case ITMDLLCONNECT:                       /* slc nova 012 bjw nova 002 */
      if((lpCCB = (LPCONNECTOR_CONTROL_BLOCK)GlobalLock(ghCCB)) != NULL) /* slc nova 031 */
      {
         if(lpCCB->lpWriteBuffer)               /* seh nova 005 */
         {
            lmovmem((LPSTR)lpData, (LPSTR)lpCCB->lpWriteBuffer, (WORD)nSize);  /* seh nova 005 */
            lpCCB->wWriteBufferUsed = nSize;    /* seh nova 005 */
   
            GlobalUnlock(ghCCB);                /* slc nova 031 */
            bResult = DLL_WriteConnector(ghCCB);
         }
      }
      break;

   }/* switch */

   bgOutStandingWrite = FALSE;               /* slc swat */

   return(bResult);
}


/*---------------------------------------------------------------------------*/
/* modemWr() - Send character to the windows serial port driver.       [mbb] */
/*---------------------------------------------------------------------------*/

VOID modemWr(theByte)                        /* mbbx 1.06A: ics new xlate... */
BYTE  theByte;
{
   BYTE  saveByte = theByte;
   BYTE  ISOByte;

   if((theByte >= 0x80) && (xferFlag < XFRBSND))   /* mbbx 1.10: VT220 8BIT... */
   {
      if(trmParams.language > ICS_NONE)   
         ISOByte = icsXlateTable[theByte];
      else
         ISOByte = theByte;
   
      if(trmParams.setIBMXANSI)
      {
         if(ISOByte >= 0x80)  /* was not ISO */
            theByte = ansiXlateTable[theByte & 0x7F]; /* ANSI to IBM extended */
      }
      else
         theByte = ISOByte;
   }
   else if((theByte == CR) && (trmParams.emulate == ITMDELTA))
      theByte = XOFF;

   if(!modemWrite((LPSTR) &theByte, 1))
      return;

   if(trmParams.localEcho && (xferFlag < XFRTYP))
   {
      modemInp(saveByte, FALSE);
      if((theByte == CR) && (xferFlag == XFRSND))
         modemInp(LF, FALSE);
   }

   if(trmParams.outCRLF && (theByte == CR) && (xferFlag == XFRNONE))    /* mbbx 2.00: heed outCRLF... */
      modemWr(LF);                           /* yikes!  it's recursive!!! */
}


/*---------------------------------------------------------------------------*/
/* termStr() - Send pascal character string to the modem.              [mbb] */
/*---------------------------------------------------------------------------*/

VOID termStr(tStr, nDelay, crFlag)
STRING   *tStr;
int      nDelay;
BOOL     crFlag;
{
   WORD  ndx;

   for(ndx = 1; ndx <= *tStr; ndx++)
   {
      modemWr(tStr[ndx]);
      if(nDelay > 0)
         delay(nDelay, NULL);
      if(!dialing)
         idleProcess();
   }

   if(crFlag)
      modemWr(CR);
}


