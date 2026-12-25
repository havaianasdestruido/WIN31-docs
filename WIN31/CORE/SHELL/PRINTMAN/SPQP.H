/***************************************************************************
 * spqp.h - Spooler queue processor declarations.
 *
 * For proper compilation, this file must be preceded by windows.h,
 * spool.h, and spooler.h.
 ***************************************************************************/

extern BOOL FAR PASCAL bQPTestLoad(PQPDATA pQP, WORD wIndServer,
   LPSTR lpszPrinter, LPSTR lpszPort);
extern WORD FAR PASCAL wQPGetLibKey(LPSTR lpszPrinter, LPSTR lpszKey,
   WORD wSizeKey);
extern BOOL FAR PASCAL bQPOutput(PQPDATA pQP, SERVER *pServer);
extern void FAR PASCAL vQPPublishDetailedUpdate(WORD wIndServer);
extern void FAR PASCAL vQPPublishUpdates(void);
extern void FAR PASCAL vQPRecieveUpdateString(WORD wIndServer, WORD aMsg);
extern void FAR PASCAL vQPCloseJob(PQPDATA pQP);
extern BOOL FAR PASCAL bQPTerminate(PQPDATA pQP);
extern BOOL FAR PASCAL bQPTryTermAll(void);

#ifdef JUMBOBLOCKS
extern WORD FAR PASCAL wBLOCKHandleBlocks(SERVER *pServer);
extern void FAR PASCAL vBLOCKIgnoreBlocks(SERVER *pServer, WORD wBytesSent);
extern WORD FAR PASCAL wBLOCKBufferQPWrite(SERVER *pServer, PQPDATA pQP,
   VOID FAR *lpvWrite);
#endif
