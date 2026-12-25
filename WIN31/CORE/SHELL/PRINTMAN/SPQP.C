/***************************************************************************
 * spqp.c - Queue Processor (QP) routines.
 *
 * This file contains the routines that service the QP for devices that
 * want to post-process their data stream after it has been spooled.
 *
 * This module initially added for the JUMBO group, so everything is
 * ifdef'd for JUMBO.  This stuff will be superceded by the two pass
 * printing model in Win 4.0.
 *
 * msd 29aug91 Module created.
 ***************************************************************************/
#ifdef JUMBO
#define WIN31
#define USECOMM
#include "windows.h"
#include "spool.h"
#include "spooler.h"
#include "spoolids.h"
#include "spqp.h"
#include "qpdll.h"

static HANDLE NEAR PASCAL hPMConnect(SERVER *pServer,
   LPPMCONNECTDATA lpPMConnect);
static WORD NEAR PASCAL wPMRead(SERVER *pServer, LPPMRWDATA lpPMrw);
static WORD NEAR PASCAL wPMWrite(SERVER *pServer, LPPMRWDATA lpPMrw);
static void NEAR PASCAL vPMFlush(SERVER *pServer, HANDLE hPMPort);
static void NEAR PASCAL vPMDisconnect(SERVER *pServer, HANDLE hPMPort);
static JCB FAR * NEAR PASCAL lpQPMakeDummyJCB(HANDLE FAR *lphJCB);
static SPPORT * NEAR PASCAL pValidatePort(HANDLE hPMPort);
static SERVER * NEAR PASCAL pValidateServer(WORD wIndServer);

/***************************************************************************
 * FUNCTION: bQPTestLoad
 *
 * PURPOSE:  Examine the [spooler] section of the WIN.INI file to see if
 *           this driver has a queue processor associated with it.  If
 *           it does, then attempt to load and initialize the QP.
 *
 *           This routine may be called more than once for the same pQP
 *           record.  The port settings may change while the PM is active,
 *           in which case bQPTerminate() will be called, followed by a
 *           call to this routine.
 *
 * RETURNS:  Return TRUE if the queue processor is loaded, FALSE if
 *           it is not.
 ***************************************************************************/
BOOL FAR PASCAL bQPTestLoad(
   PQPDATA pQP,
   WORD wIndServer,
   LPSTR lpszPrinter,
   LPSTR lpszPort)
{
   QPINITDATA qpInit;
   char szQPKey[32];
   char szSection[32];
   char szQPLibName[128];

   /* Initialize critical variables.
    */
   pQP->hQPLib = 0;
   pQP->hQPPort = 0;
   pQP->hQPJob = 0;
   pQP->bQPAbort = FALSE;
   pQP->aQPMsg = 0;

   /* Read the name of the queue processor from the [spooler]
    * section in the WIN.INI file.
    */
   if (!wQPGetLibKey(lpszPrinter, szQPKey, sizeof(szQPKey)) ||
      !LoadString(hInst, IDS_SPOOLER, szSection, sizeof(szSection)) ||
      !GetProfileString(szSection, szQPKey, "", szQPLibName,
      sizeof(szQPLibName))) {
      goto errout0;
   }
   /* We got a name, so try to load it.  If it fails then
    * alert the user.
    */
   if ((pQP->hQPLib = LoadLibrary(szQPLibName)) < 32) {
      SpoolerError(IDS_NAME, IDS_ALERTQPINITFAIL,
         MB_ICONEXCLAMATION | MB_OK, lpszPort);
      goto errout1;
   }
   /* Load the action function from the library.  Fail (and
    * alert the user) if it may not be loaded.
    */
   if (!(pQP->fnQPAction = GetProcAddress(pQP->hQPLib,
      MAKEINTRESOURCE(ID_FN_QPACTION)))) {
      SpoolerError(IDS_NAME, IDS_ALERTQPINITFAIL,
         MB_ICONEXCLAMATION | MB_OK, lpszPort);
      goto errout2;
   }
   /* Build the init data struct we pass into the QP's
    * init function.
    */
   qpInit.wIndServer = wIndServer;
   qpInit.hwndPMWindow = hWnd;
   qpInit.fnPMAction = MakeProcInstance(iPMAction, hInst);
   qpInit.lpszPrinter = lpszPrinter;
   qpInit.lpszPort = lpszPort;
   qpInit.wErr = 0;

   /* Call the init function.  If it fails, then unload the
    * library.  This is not considered an error as the QP
    * may not be interested in processing data for this
    * particular printer or port.
    */
   if (!(pQP->hQPPort = fn_iQPAction(pQP->fnQPAction, QP_INIT,
      PMQP_VERS, &qpInit))) {
      goto errout2;
   }
   /* Library loaded and initialized, return success.
    */
   return (TRUE);

   /* Library not found, loaded, or initialized, unload it if
    * necessary and return failure.
    */
errout2:
   FreeLibrary(pQP->hQPLib);
errout1:
   pQP->hQPLib = 0;
errout0:
   return (FALSE);
}

/***************************************************************************
 * FUNCTION: wQPGetLibKey
 *
 * PURPOSE:  Construct the WIN.INI key we need to obtain the name of the
 *           queue processor.  Its format is "qp.<driver>" where <driver>
 *           is the name of the printer driver associated with the QP.
 *           To get the driver name, we have to read the [devices] line
 *           from the WIN.INI associated with the passed in printer name.
 *
 * RETURNS:  Return the length of the string, 0 if it could not be created.
 ***************************************************************************/
WORD FAR PASCAL wQPGetLibKey(
   LPSTR lpszPrinter,
   LPSTR lpszKey,
   WORD wSizeKey)
{
   WORD i;
   LPSTR s;
   char szSection[32];

   if (!(i = LoadString(hInst, IDS_QPKEYPREFIX, lpszKey, wSizeKey)) ||
      !LoadString(hInst, IDS_DEVICES, szSection, sizeof(szSection)) ||
      !GetProfileString(szSection, lpszPrinter, "", &lpszKey[i],
      wSizeKey - i)) {
      return (0);
   }
   lpszKey[wSizeKey - 1] = '\0';

   for (s = &lpszKey[i]; *s && *s != '.' && *s != ','; ++s)
      ;
   *s = '\0';

   return (lstrlen(lpszKey));
}

/***************************************************************************
 * FUNCTION: bQPOutput
 *
 * PURPOSE:  Transfer data to the queue processor.  We also open the
 *           print job from this routine upon the first call.  We only
 *           handle server data of type TEXT.  For type DIALOG, we
 *           let the regular Output() routine handle it.
 *
 *           This routine and wPMWrite() are basically clones of the
 *           function Output() in spooler.c.
 *
 * RETURNS:  TRUE if data was output and the spool buffer has not been
 *           emptied, FALSE if the output buffer is empty (need more data)
 *           or an error occurred.
 ***************************************************************************/
BOOL FAR PASCAL bQPOutput(
   PQPDATA pQP,
   SERVER *pServer)
{
   WORD wLen;
   WORD wBytesSent;
   QPBEGINDATA qpBegin;
   QPWRITEDATA qpWrite;

   /* Assume success until changed.
    */
   qpBegin.wErr = qpWrite.wErr = PM_PORT_READY;

   /* Sanity check, if there is no data, no port, or the job has
    * been aborted then stop now.
    */
   if (!(wLen = pServer->bufend - pServer->bufstart) ||
      !pQP->hQPPort || (pServer->type == EOF)) {
      return (FALSE);
   }
   /* If the server type is DIALOG, then call the regular Output()
    * routine to handle it.
    */
   if (pServer->type == DIALOG)
      return (Output(pServer));

   /* If we have no active job then attempt to open one.
    */
   if (!pQP->hQPJob) {
      qpBegin.wFlags = 0;
      if (!(pQP->hQPJob = fn_iQPAction(pQP->fnQPAction,
         QP_BEGINJOB, pQP->hQPPort, &qpBegin))) {
         return (qpBegin.wErr == PM_PORT_BUSY);
      }
   }
   /* Send the data to the queue processor.
    */
#ifdef JUMBOBLOCKS
   /* Sending blocked data may be tricky -- we may learn from the
    * header that a different queue processor should be used, so
    * during the course of this function the current queue processor
    * will be shut down and the new one started.  The function will
    * fail and the next time around we'll be talking to a different
    * queue processor.
    */
   if (pServer->nBlockFlag != BLOCK_INACTIVE) {
      if (!(wBytesSent = wBLOCKBufferQPWrite(pServer, pQP, &qpWrite)))
         return (qpWrite.wErr == PM_PORT_BUSY);
   } else
#endif
   {
      qpWrite.wCount = wLen;
      qpWrite.lpData = &pServer->buffer[pServer->bufstart];
      if (!(wBytesSent = fn_iQPAction(pQP->fnQPAction,
         QP_WRITE, pQP->hQPJob, &qpWrite))) {
         return (qpWrite.wErr == PM_PORT_BUSY);
      }
   }
   pServer->bufstart += wBytesSent;
   pServer->cchSent += wBytesSent;

   return (wBytesSent < wLen ? TRUE : FALSE);
}

/***************************************************************************
 * FUNCTION: vQPPublishDetailedUpdate
 *
 * PURPOSE:  Request detailed status from the queue processor associated
 *           with this server index.
 *
 * RETURNS:  Nothing.
 ***************************************************************************/
void FAR PASCAL vQPPublishDetailedUpdate(
   WORD wIndServer)
{
   PQPDATA pQP;
   SERVER *pServer;
   QPCONFIGDATA qpConfig;

   /* Make sure we have a window, a server, and an active queue processor.
    */
   if (hWnd && (pServer = pValidateServer(wIndServer)) &&
      pServer->bQPActive && (pQP = &pServer->qpdata)->hQPPort) {

      /* Send the update message.
       */
      qpConfig.hWnd = hWnd;
      qpConfig.wReserved = 0;
      fn_iQPAction(pQP->fnQPAction, QP_CONFIGURE, pQP->hQPPort, &qpConfig);
   }
}

/***************************************************************************
 * FUNCTION: vQPPublishUpdates
 *
 * PURPOSE:  Zip through the list of queue processors calling each with
 *           an update request.
 *
 * RETURNS:  Nothing.
 ***************************************************************************/
void FAR PASCAL vQPPublishUpdates()
{
   WORD i;
   PQPDATA pQP;
   register SERVER *pServer;
   QPCONFIGDATA qpConfig;

   /* Do not update if we do not have a window handle.
    */
   if (!hWnd)
      return;

   /* Init hWnd.
    */
   qpConfig.hWnd = hWnd;
   qpConfig.wReserved = 0;

   /* Walk each of the ports and make the update call to ports with
    * queue processors attached to them.
    */
   for (i = 0; i < MAXPORT; ++i) {
      if ((pServer = servers[i]) && pServer->bQPActive && !pServer->pause) {
         if ((pQP = &pServer->qpdata)->hQPPort) {
            fn_iQPAction(pQP->fnQPAction, QP_IDLE,
               pQP->hQPPort, &qpConfig);
         }
      }
   }
}

/***************************************************************************
 * FUNCTION: vQPRecieveUpdateString
 *
 * PURPOSE:  Add the atom for the update string to the qpdata structure.
 *           SetupSelection() draws the string.
 *
 * RETURNS:  Nothing.
 ***************************************************************************/
void FAR PASCAL vQPRecieveUpdateString(
   WORD wIndServer,
   WORD aMsg)
{
   SERVER *pServer;
   PQPDATA pQP;

   /* Make sure we recieved a valid server number.
    */
   if (!(pServer = pValidateServer(wIndServer)) || !pServer->bQPActive)
      return;
   pQP = &pServer->qpdata;

   /* Free the existing atom.
    */
   if (pQP->aQPMsg)
      GlobalDeleteAtom(pQP->aQPMsg);

   pQP->aQPMsg = aMsg;
}

/***************************************************************************
 * FUNCTION: vQPCloseJob
 *
 * PURPOSE:  Close the current print job if one is active.
 *
 * RETURNS:  Nothing.
 ***************************************************************************/
void FAR PASCAL vQPCloseJob(
   PQPDATA pQP)
{
   if (pQP->hQPJob) {
      fn_iQPAction(pQP->fnQPAction, pQP->bQPAbort ? QP_ABORTJOB : QP_ENDJOB,
         pQP->hQPJob, 0L);
      pQP->hQPJob = 0;
      pQP->bQPAbort = FALSE;
   }
}

/***************************************************************************
 * FUNCTION: bQPTerminate
 *
 * PURPOSE:  Shut down the queue processor associated with this port.
 *
 * RETURNS:  The function returns TRUE if the queue processor is ready
 *           to shut down, or FALSE if it is not.
 ***************************************************************************/
BOOL FAR PASCAL bQPTerminate(
   PQPDATA pQP)
{
   BOOL bAbort = pQP->bQPAbort;

   /* If the library is loaded, call its shutdown routines and
    * then free it.
    */
   if (pQP->hQPLib) {
      if (pQP->hQPJob)
         vQPCloseJob(pQP);
      if (pQP->hQPPort) {
         if (!fn_iQPAction(pQP->fnQPAction, QP_CLOSE,
            pQP->hQPPort, &bAbort) && !bAbort) {
            return (FALSE);
         }
         pQP->hQPPort = 0;
      }
      FreeLibrary(pQP->hQPLib);
      pQP->hQPLib = 0;
   }
   /* Free the atom containing the status message string if one
    * exists.
    */
   if (pQP->aQPMsg) {
      GlobalDeleteAtom(pQP->aQPMsg);
      pQP->aQPMsg = 0;
   }
   return (TRUE);
}

/***************************************************************************
 * FUNCTION: bQPTryTermAll
 *
 * PURPOSE:  Attempt a 'soft' shutdown of all the queue processors.  This
 *           means we'll try closing but will not close if they are still
 *           sending data.
 *
 * RETURNS:  The function returns TRUE if all the queue processors were
 *           shut down, or FALSE if at least one is still active.
 ***************************************************************************/
BOOL FAR PASCAL bQPTryTermAll()
{
   WORD i;
   BOOL bCanTerm = TRUE;
   SERVER *pServer;

   for (i = 0; i < MAXPORT; ++i) {
      if ((pServer = servers[i]) && pServer->bQPActive &&
         !bQPTerminate(&pServer->qpdata)) {
         bCanTerm = FALSE;
      }
   }
   return (bCanTerm);
}

/***************************************************************************
 ***************************** ACTION ROUTINE ******************************
 ***************************************************************************/

/***************************************************************************
 * FUNCTION: iPMAction
 *
 * PURPOSE:  Action routine to service i/o requests by the queue processors.
 *
 * RETURNS:  The return value is dependant upon the action requested.
 ***************************************************************************/
int FAR PASCAL iPMAction(
   WORD wAction,
   WORD wParam,
   LPSTR lParam)
{
   SERVER *pServer;

   if (!lParam || !(pServer = pValidateServer(wParam)))
      return (0);

   switch (wAction) {
      case PM_CONNECT:
         return (hPMConnect(pServer, (LPPMCONNECTDATA)lParam));
      case PM_READ:
         return (wPMRead(pServer, (LPPMRWDATA)lParam));
      case PM_WRITE:
         return (wPMWrite(pServer, (LPPMRWDATA)lParam));
      case PM_FLUSH:
         vPMFlush(pServer, *(HANDLE FAR *)lParam);
         break;
      case PM_DISCONNECT:
         vPMDisconnect(pServer, *(HANDLE FAR *)lParam);
         break;
   }
   return (0);
}

/***************************************************************************
 ******************************* LOCAL PROCS *******************************
 ***************************************************************************/

/***************************************************************************
 * FUNCTION: hPMConnect
 *
 * PURPOSE:  Connect to the output port.
 *
 * RETURNS:  Returns a handle to the SPPORT data structure if the port
 *           is successfully opened, or ZERO if an error occurred.  The
 *           lpPMConnect->wErr variable will contain the reason for the
 *           error.
 ***************************************************************************/
static HANDLE NEAR PASCAL hPMConnect(
   SERVER *pServer,
   LPPMCONNECTDATA lpPMConnect)
{
   HANDLE hDummyJCB;
   SPPORT *pPort;
   JCB FAR *lpJCB;

   /* Init return error code.
    */
   lpPMConnect->wErr = PM_PORT_GENERROR;

   /* For now, only allow a port to be opened for which this
    * server is supposed to support.
    */
   if (lstrcmpi(pServer->portname, lpPMConnect->lpszPort) != 0)
      return (0);

   /* Open the port.
    */
   if (pServer->hJCB) {

      /* If there is an active job then use its JCB to open
       * the port.  This is the normal way to do it.
       */
      if (lpJCB = (JCB FAR *)GlobalLock(pServer->hJCB)) {
         pPort = OpenPort(pServer, lpJCB);
         GlobalUnlock(pServer->hJCB);
      } else
         return (0);

   } else if (lpJCB = lpQPMakeDummyJCB(&hDummyJCB)) {

      /* Open the port using a dummied JCB.
       */
      pPort = OpenPort(pServer, lpJCB);
      GlobalUnlock(hDummyJCB);
      GlobalFree(hDummyJCB);

   } else
      return (0);

   /* If the port could not be accessed then indicate it is
    * stalled and abort.
    */
   if (pPort == SPP_CANCEL) {
      pServer->pause |= SP_QUEUESTALL;
      if (fDisplay)
         MakeScreen();
      lpPMConnect->wErr = PM_PORT_PAUSED;
      return (0);
   }
   /* If the port is busy then set the 'busy' error code
    * and return.
    */
   if (pPort == SPP_RETRY) {
      lpPMConnect->wErr = PM_PORT_BUSY;
      return (0);
   }
   /* Return successfully opened port.
    */
   lpPMConnect->wErr = PM_PORT_READY;
   return (LocalHandle((WORD)pPort));
}

/***************************************************************************
 * FUNCTION: wPMRead
 *
 * PURPOSE:  Read data from the output port.
 *
 * RETURNS:  The function returns the count of bytes recieved from
 *           the port.  Variable lpPMrw->wErr recieves the status of the
 *           port.
 ***************************************************************************/
static WORD NEAR PASCAL wPMRead(
   SERVER *pServer,
   LPPMRWDATA lpPMrw)
{
   short nRead;
   SPPORT *pPort;

   /* Init error state.
    */
   lpPMrw->wErr = PM_PORT_READY;

   /* Get port struct.
    */
   if (!(pPort = pValidatePort(lpPMrw->hPMPort)))
      return (0);

   /* Read from file or comm port.  If we get an error just
    * set a generic 'busy' flag rather than interpret the
    * error.  The write routine handles errors.
    */
   if (pPort->type & SP_FILE_PORT) {
      if ((nRead = _lread(pPort->fn, lpPMrw->lpszBuf, lpPMrw->wLen)) < 0) {
         lpPMrw->wErr = PM_PORT_BUSY;
         nRead = 0;
      }
   } else if ((nRead = ReadComm(pPort->fn, lpPMrw->lpszBuf,
      lpPMrw->wLen)) <= 0) {
      GetCommError(pPort->fn, NULL);
      nRead = -nRead;
      lpPMrw->wErr = PM_PORT_BUSY;
   }
   return (nRead);
}

/***************************************************************************
 * FUNCTION: wPMWrite
 *
 * PURPOSE:  Write data to the output port.
 *
 * RETURNS:  The function returns the count of bytes transmitted to
 *           the port.  Variable lpPMrw->wErr recieves the status of the
 *           port.
 ***************************************************************************/
static WORD NEAR PASCAL wPMWrite(
   SERVER *pServer,
   LPPMRWDATA lpPMrw)
{
   short nCharSent;
   short nErr = 0;
   short nRes;
   WORD wLen;
   SPPORT *pPort;

   /* Init return error code.
    */
   lpPMrw->wErr = PM_PORT_GENERROR;

   /* Get port.
    */
   if (!(pPort = pValidatePort(lpPMrw->hPMPort)))
      return (0);

   /* Determine count of characters to send.
    */
   if (!diskneeded && !(pPort->type & SP_FILE_PORT) &&
      ((short)lpPMrw->wLen > cbTrans)) {
      wLen = cbTrans;
   } else
      wLen = lpPMrw->wLen;

   /* Write the data to the port the same way Output() does.
    */
TryAgain:
   if ((nCharSent = WritePort(pServer, pPort, lpPMrw->lpszBuf, wLen,
      &nErr)) & COMM_ERR_BIT) {
      /* Notify the user of the i/o error and request a cancel
       * or retry.  This is where all errors are trapped, including
       * timeouts, off-line, and out of paper.
       */
#ifdef WINBALL
      NotifyQueueError(pServer, nErr);
#endif
      pServer->pause |= SP_SYSTEMPAUSE;
      nRes = SpoolerError(IDS_NAME, nErr, MB_RETRYCANCEL | MB_ICONHAND,
         (LPSTR)pServer->portname);
      pServer->pause &= ~SP_SYSTEMPAUSE;
      if (nRes == IDRETRY)
         goto TryAgain;

      /* Handle a cancel request from the user.  The job is
       * stalled but not removed from the queue.
       */
      pServer->pause |= SP_QUEUESTALL;
      nCharSent &= ~COMM_ERR_BIT;
      if (fDisplay)
         MakeScreen();
      lpPMrw->wErr = PM_PORT_PAUSED;

   } else if ((nCharSent < (short)wLen) || (pPort->retry > 0)) {
      /* If a non-destructive error occurred (like the COMM
       * buffer is full), then report an error so the queue
       * processor will stop sending data.
       */
      lpPMrw->wErr = PM_PORT_BUSY;
   } else
      lpPMrw->wErr = PM_PORT_READY;

   return (nCharSent);
}

/***************************************************************************
 * FUNCTION: vPMFlush
 *
 * PURPOSE:  Clear and reset the output port.
 *
 * RETURNS:  Nothing.
 ***************************************************************************/
static void NEAR PASCAL vPMFlush(
   SERVER *pServer,
   HANDLE hPMPort)
{
   SPPORT *pPort;

   /* Get pointer to port struct.
    */
   if (!(pPort = pValidatePort(hPMPort)))
      return;

   /* Call the reset function.
    */
   ResetPort(pPort);
}

/***************************************************************************
 * FUNCTION: vPMDisconnect
 *
 * PURPOSE:  Disconnect from the output port.
 *
 * RETURNS:  Nothing.
 ***************************************************************************/
static void NEAR PASCAL vPMDisconnect(
   SERVER *pServer,
   HANDLE hPMPort)
{
   SPPORT *pPort;

   /* Get pointer to port struct.
    */
   if (!(pPort = pValidatePort(hPMPort)))
      return;

   /* Close the port.
    */
   ClosePort(pPort);
}

/***************************************************************************
 * FUNCTION: lpQPMakeDummyJCB
 *
 * PURPOSE:  Create a dummy JCB containing just enough information for
 *           the OpenPort() function to open a port.
 *
 * RETURNS:  Returns a far pointer to the dummy JCB structure if created,
 *           and lphJCB recieve the handle, or NULL if the dummy JCB could
 *           not be created.
 ***************************************************************************/
static JCB FAR * NEAR PASCAL lpQPMakeDummyJCB(
   HANDLE FAR *lphJCB)
{
   HANDLE hJCB;
   JCB FAR *lpJCB;

   if (hJCB = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(JCB))) {
      if (lpJCB = (JCB FAR *)GlobalLock(hJCB)) {
         lstrcpy(lpJCB->jobName, "Queue Processor - Status");
         lpJCB->type = JB_VALID_SPOOL;
         *lphJCB = hJCB;
         return (lpJCB);
      } else
         GlobalFree(hJCB);
   }
   *lphJCB = 0;
   return (0L);
}

/***************************************************************************
 * FUNCTION: pValidatePort
 *
 * PURPOSE:  Get the near pointer to the passed in port handle.  We
 *           call LocalLock() to get the pointer, but then unlock
 *           again because we expect that the structure is already
 *           locked.
 *
 * RETURNS:  Returns a near pointer to the port if successful, zero
 *           if it is not.
 ***************************************************************************/
static SPPORT * NEAR PASCAL pValidatePort(
   HANDLE hPMPort)
{
   SPPORT *pPort;

   if (!hPMPort || !(pPort = (SPPORT *)LocalLock(hPMPort)))
      return (0);
   LocalUnlock(hPMPort);
   return (pPort);
}

/***************************************************************************
 * FUNCTION: pValidateServer
 *
 * PURPOSE:  Make sure the server record associated with the passed in
 *           index exists and is valid.
 *
 * RETURNS:  Returns a handle to the server record if it is valid, NULL
 *           if it is not.
 ***************************************************************************/
static SERVER * NEAR PASCAL pValidateServer(
   WORD wIndServer)
{
   SERVER *pServer;

   if ((wIndServer > MAXPORT) ||
      !(pServer = servers[wIndServer]) ||
      !pServer->bQPActive) {
      return (0);
   }
   return (pServer);
}
#endif

