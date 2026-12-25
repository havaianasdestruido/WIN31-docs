/*===========================================================================*/
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*===========================================================================*/

#define  NOGDICAPMASKS     TRUE
#define  NOVIRTUALKEYCODES TRUE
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
#define  WIN31
#define  USECOMM


#include <windows.h>
#include "dcrc.h"
#include "dynacomm.h"
#include "connect.h"

/*---------------------------------------------------------------------------*/
/* exitSerial() -                                                  [mbb/rkh] */
/*---------------------------------------------------------------------------*/

VOID NEAR WIN_exitSerial()                   /* mbbx 2.00: network... */
{
   DCB   dcb;

   if(GetCommState(sPort, (DCB FAR *) &dcb) == 0)  /* mbbx 1.04: RTS/DTR disable... */
   {
      dcb.fRtsDisable = TRUE;
      dcb.fDtrDisable = TRUE;
      SetCommState((DCB FAR *) &dcb);
   }

   FlushComm(sPort, 1);
   FlushComm(sPort, 0);

   CloseComm(sPort);
   sPort = NULL;
}


VOID exitSerial()                            /* mbbx 2.00: network... */
{
   switch(trmParams.comDevRef)
   {
   case ITMWINCOM:
      WIN_exitSerial();
      break;

   case ITMDLLCONNECT:                       /* slc nova 012 bjw nova 02 */
      DLL_ExitConnector(ghCCB, &trmParams);  /* slc nova 031 */
      break;
   }

   trmParams.comDevRef = ITMNOCOM;
}


/*---------------------------------------------------------------------------*/
/* resetSerial() -                                                 [mbb/rkh] */
/*---------------------------------------------------------------------------*/

VOID NEAR WIN_resetSerial(trmParams, bLoad, errProc)  /* mbbx 2.00: network... */
recTrmParams   *trmParams;
BOOL           bLoad;
NEARPROC       errProc;                      /* NULL if bLoad == FALSE */
{
   int   attempts;
   BYTE  tmp1[TMPNSTR+1];
   BYTE  tmp2[MINRESSTR];
   DCB   dcb;

   modemReset();                             /* mbbx 0.72: avoid hang if XOFF-ed */

   if(bLoad)
   {
      for(attempts = 0; trmParams->comDevRef == ITMNOCOM; attempts += 1)
      {
         LoadString(hInst, STR_COM, (LPSTR) tmp2, MINRESSTR);
         sprintf(tmp1, tmp2, trmParams->comPortRef);

         if((sPort = OpenComm((LPSTR) tmp1, NINQUEUE, NOUTQUEUE)) < 0)
         {
            if(!(*errProc)(trmParams, attempts))
               return;
         }
         else
            trmParams->comDevRef = ITMWINCOM;
      }
   }

   if(GetCommState(sPort, (DCB FAR *) &dcb) == 0)
   {
      dcb.BaudRate = trmParams->speed;       /* mbbx 2.00: allow any baud... */

      dcb.ByteSize = 8 + (trmParams->dataBits - ITMDATA8);
      dcb.Parity = NOPARITY + (trmParams->parity - ITMNOPARITY);
      dcb.StopBits = ONESTOPBIT + (trmParams->stopBits - ITMSTOP1);

      dcb.RlsTimeout   = 0;
      dcb.CtsTimeout   = (trmParams->flowControl == ITMHARDFLOW) ? 5 : 0;  /* mbbx 1.10: CUA */
      dcb.DsrTimeout   = 0;

      dcb.fBinary      = TRUE;
      dcb.fRtsDisable  = FALSE;
      dcb.fParity      = trmParams->fParity;    /* mbbx 1.10: CUA */
      dcb.fOutxCtsFlow = (trmParams->flowControl == ITMHARDFLOW);    /* mbbx 1.10: CUA... */
      dcb.fOutxDsrFlow = FALSE;
      dcb.fDtrDisable  = FALSE;

      dcb.fOutX        = 
      dcb.fInX         = (trmParams->flowControl == ITMXONFLOW);
      dcb.fPeChar      = trmParams->fParity;    /* mbbx 1.10: CUA */
      dcb.fNull        = FALSE;
      dcb.fChEvt       = FALSE;
      dcb.fDtrflow     = FALSE;
      dcb.fRtsflow     = (trmParams->flowControl == ITMHARDFLOW);    /* mbbx 1.10: CUA... */

      dcb.XonChar      = XON;
      dcb.XoffChar     = XOFF;
      dcb.XonLim       = NINQUEUE / 4;       /* mbbx 1.04: these seem too low !!! */
      dcb.XoffLim      = NINQUEUE / 4;
      dcb.PeChar       = '?';
      dcb.EofChar      = CNTRLZ;
      dcb.EvtChar      = 0;
      dcb.TxDelay      = 0;

      if(SetCommState((DCB FAR *) &dcb) == 0)
      {
         mdmOnLine = FALSE;                  /* mbbx 1.10: carrier... */
         mdmConnect();
         return;
      }
   }

   LoadString(hInst, STR_COMMNOTREADY, (LPSTR) tmp1, TMPNSTR);    /* mbbx 1.00 */
   testMsg(tmp1);
}


VOID resetSerial(trmParams, bLoad, bInit, byFlowFlag) /* slc swat */
recTrmParams   *trmParams;
BOOL           bLoad;
BOOL           bInit;
BYTE           byFlowFlag;                   /* slc swat */
{
   LPCONNECTOR_CONTROL_BLOCK  lpCCB;         /* slc nova 031 */

   if(bLoad)
   {
      if(!trmParams->fResetDevice)
         trmParams->newDevRef = trmParams->comDevRef;

      exitSerial();
   }

   switch(bLoad ? trmParams->newDevRef : trmParams->comDevRef)
   {
   case ITMWINCOM:
      WIN_resetSerial(trmParams, bLoad, bInit ? resetSerialError0 : resetSerialError1, byFlowFlag); /* slc swat */
      break;

   case ITMDLLCONNECT:                       /* slc nova 012 bjw nova 002 */
      if((lpCCB = (LPCONNECTOR_CONTROL_BLOCK)GlobalLock(ghCCB)) != NULL)   /* slc nova 031 */
      {
         if(lpCCB->hConnectorInst == NULL)   /* first time? */
            if(!loadConnector(NULL, ghCCB, (LPSTR)trmParams->szConnectorName, FALSE))
               return;
         GlobalUnlock(ghCCB);

         trmParams->comDevRef = ITMDLLCONNECT;
         DLL_SetupConnector(ghCCB, FALSE);   /* slc nova 031 */
      }
      break;
   }

   trmParams->fResetDevice = FALSE;
}


/*---------------------------------------------------------------------------*/
/* resetSerialError0 - called during initialization;                   [mbb] */
/*                     auto attempt other COM port, then fail                */
/*---------------------------------------------------------------------------*/

BOOL PASCAL NEAR resetSerialError0(trmParams, count)
recTrmParams   *trmParams;
WORD           count;
{
   BYTE  tmp1[TMPNSTR+1];
   BYTE  tmp2[TMPNSTR+1];

   LoadString(hInst, STR_OTHERCOM, (LPSTR) tmp1, TMPNSTR);
   LoadString(hInst, STR_ERRCAPTION, (LPSTR) tmp2, TMPNSTR);
   MessageBox(NULL, (LPSTR) tmp1, (LPSTR)tmp2, MB_OK | MB_TASKMODAL);

#ifdef OLDCODE
   trmParams->comPortRef = ITMNOCOM;       /* mbbx 1.10: CUA */
#else
   doSettings(IDDBCOMM, dbComm);
#endif

   return(FALSE);
}


/*---------------------------------------------------------------------------*/
/* resetSerialError1 - default case (e.g., after loading settings)     [mbb] */
/*                     prompt to attempt other COM port, then fail           */
/*---------------------------------------------------------------------------*/

BOOL PASCAL NEAR resetSerialError1(trmParams, count)
recTrmParams   *trmParams;
WORD           count;
{
   BYTE  tmp1[TMPNSTR+1];
   BYTE  tmp2[TMPNSTR+1];

   if(count > 0)
   {
      LoadString(hInst, STR_NOCOMMPORTS, (LPSTR) tmp1, TMPNSTR);    /* mbbx 1.00 */
      testMsg(tmp1);
   }
   else
   {
      LoadString(hInst, STR_OTHERCOM, (LPSTR) tmp1, TMPNSTR);
      LoadString(hInst, STR_ERRCAPTION, (LPSTR) tmp2, TMPNSTR);
      MessageBox(NULL, (LPSTR) tmp1, (LPSTR)tmp2, MB_OK | MB_TASKMODAL);

      trmParams->comPortRef = ITMNOCOM;       /* mbbx 1.10: CUA */
   }
   return(FALSE);
}


