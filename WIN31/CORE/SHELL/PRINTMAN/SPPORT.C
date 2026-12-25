#include "nodefs.h"
#define USECOMM
#include "windows.h"
#include "winexp.h"
#include "spool.h"
#include "spoolids.h"
#include "spooler.h"

extern HWND hWnd;
extern HANDLE hInst;

void FAR PASCAL ClosePort(SPPORT*);
int NEAR PASCAL SetDCB(PSTR portname, DCB *pDCB);
int FAR PASCAL atoi(PSTR);

/*	WritePort -  Send charcters to given port.  Returns the number	    */
/*	of bytes written.  If the job should be canceled (the dialog	    */
/*	box posted because of an error, the most significant bit of	    */
/*	return value will be set, the lower order bits will contain	    */
/*	the count of characters written.				    */
/*									    */
/* this comment is bogus						    */
/*									    */
/*	If an error occurs during the write, the action taken will be	    */
/*	based on the following: 					    */
/*									    */
/*	    Error	Action						    */
/*									    */
/*	    CE_RXOVER	Flush input queue, no effect on retry count	    */
/*	    CE_OVERRUN	Flush input queue, no effect on retry count	    */
/*	    CE_RXPARITY Flush input queue, no effect on retry count	    */
/*	    CE_FRAME	Flush input queue, no effect on retry count	    */
/*									    */
/*	    CE_BREAK	Fatal, return -1 immediately			    */
/*									    */
/*	    CE_CTSTO	ignore, should not occur			    */
/*	    CE_DSRTO	ignore, should not occur			    */
/*	    CE_RLSDTO	ignore, should not occur			    */
/*									    */
/*	    CE_PTO	Fatal, return -1 immediately			    */
/*	    CE_IOE	Fatal, return -1 immediately			    */
/*	    CE_OOP	Fatal, return -1 immediately			    */
/*									    */
/*	    CE_DNS	Non-fatal, retry on minimum count		    */
/*									    */
/*	    CE_TXFULL	If no other errors, no effect on retry count	    */
/*			If fCTSHold | fDSRHold | fXOffHold, non-fatal,	    */
/*			retry on maximum count. 			    */

// 'JUMBONEARFAR' uses FAR if JUMBO defined, NEAR if it is not.
// 'JUMBOPSTR' uses far str ptr if JUMBO defined, near if it is not.
// These flags exist so the binary is compatible with previous
// print manager if JUMBO not defined.

int JUMBONEARFAR PASCAL WritePort(SERVER *server, SPPORT *port, JUMBOPSTR psz, unsigned cch, short *perr)
{
    int 	retval = 0;
    COMSTAT	comstat;
    long	CurTime;
    unsigned short CommError;

    /*	abs(retval) is the number of bytes written  */

    /* if it's a DOS device or a redirected port */
    if (port->type & SP_FILE_PORT) {
	/* write via DOS */
	if ((retval = _lwrite(port->fn, psz, cch)) != (int)cch)
	    {
	    /* for character device drivers, handle timeouts
	     */
	    if (retval < 0)
	      {
		/* we got -1 (error) rather than an incorrect byte
		 * count... say no bytes got wrote!  This fixes PSPORT
		 * Death!
		 */
		retval = 0;
	      }
	    /* this is a DOS file, so we may (probably) got an int 24 dialog
	     * or we're out of disk, either way, no point in waiting.
	     */
	    retval |= COMM_ERR_BIT;

	    *perr = IDS_COMMERROR;
	    }
	else
	    {
	    /* success, no timeout
	     */
	    port->retry = 0;
	    }

	return retval;

    // regular comm port.  note, USER implements character or buffered
    // IO based on the comm driver (3.1 supports buffered).

    } else if ((retval = WriteComm(port->fn, psz, cch)) <= 0) {

	/* reset timer when any character is sent */
	if (retval = - retval)
	    port->retry = 0;

	CommError = GetCommError(port->fn, &comstat);
#if 0
	{
	    char buf[100];
	    static WORD prev_err = 0;
	    if (prev_err != CommError) {
		prev_err = CommError;
		wsprintf(buf, "Comm Error %X\r\n", CommError);
		OutputDebugString(buf);
	    }
	}
#endif
	if (CommError & (CE_RXOVER | CE_OVERRUN | CE_RXPARITY | CE_FRAME))
	    FlushComm(port->fn, 1);

	// check for errors in this order

	if (CommError & CE_OOP) {		// out of paper

            *perr = IDS_OOP;
	    retval |= COMM_ERR_BIT;

	} else if (CommError & CE_TXFULL) {	// buffer full, wait for timeout

	    CurTime=GetCurrentTime();
	    if (port->retry) {
		if (((DWORD)CurTime - port->retry) >= port->txTimeout) {
	            *perr = IDS_TXTIMEOUT;
		    retval |= COMM_ERR_BIT;
		    port->retry = 0;
		}
	    } else
		port->retry = CurTime;

	} else if (CommError & CE_DNS) {	// printer not online, wait

	    CurTime=GetCurrentTime();
	    if (port->retry) {
		if (((DWORD)CurTime - port->retry) >= port->dnsTimeout) {
		    *perr = IDS_DNS;
		    retval |= COMM_ERR_BIT;
		    port->retry = 0;
		}
	    } else
		port->retry = CurTime;

	} else if (CommError & (CE_BREAK | CE_PTO | CE_IOE)) {

	    // other errors, generic message

	    *perr = IDS_COMMERROR;
	    retval |= COMM_ERR_BIT;
	}

    } else
	port->retry = 0;

#if 0
    // attempt to read the back channel.  we could use this for
    // status when talking to postscript printers

    {
    	char buf[COMM_INQUE + 1];
	int num;
	PSTR p;

    	num = ReadComm(port->fn, buf, sizeof(buf));

	if (num) {
	
	    // the status buffer was complete, now there is more data
	    // so start over

	    if (server->printer_status[0]) {
	        server->printer_status[0] = 0;
	        server->printer_status[1] = 0;
	    }

	    buf[num] = 0;
	    for (p = buf; *p; p++) {
	        if (*p == '\r' || *p == '\n') {
	    	    *p = 0;
		    server->printer_status[0] = ' ';	// now show the thing
	        }
	    }

	    lstrcat(server->printer_status + 1, buf);
	}
    }
#endif

    return (retval);
}


void NEAR PASCAL SetPortRaw(int fh)
{
	_asm {
        mov     ax,4400h                ;get device info
        mov     bx,fh
        int     21h                     ;get device info back in dx
        test    dx,80h                  ;a device?
        jz      exit
        xor     dh,dh
        or      dl,20h                  ;set raw mode bit
        mov     ax,4401h                ;
        int     21h                     ;set device info
exit:
	}
}

/*
 *  OpenPort
 *
 *  Opens a port or file handle and returns a structure containing the
 *  port handle, the port type, and a timeout value
 */
//  JUMBO's routine hPMConnect() in spqp.c may make a dummy JCB in
//  order to use this function to connect to a port when there are
//  no active jobs (to obtain status info from the printer).  If
//  you add a dependance to the contents of the JCB, make sure the
//  routine lpQPMakeDummyJCB() in spqp.c is updated.

SPPORT * FAR PASCAL OpenPort(SERVER *server, JCB FAR *jcb)
{
    int retval, errid;
    DCB dcb;
    SPPORT *port;
    WORD type;
    WORD iServer;

    /* is the port redirected? */
    if (server->remotename)
	{
	/* when we write the port, we'll act like a DOS file
	 */
	type = SP_FILE_PORT | SP_REMOTE_QUEUE;
	errid = WNetOpenJob(server->portname, jcb->jobName, 1, &retval);
        // Reconnect disconnected printers...
        if (errid == WN_BAD_QUEUE)
            {
            // Maybe network connection got disconnected - reconnect it now...
            errid = WNetRestoreConnection(GetLastActivePopup(hWnd), server->portname);
            if (errid == WN_SUCCESS)
	        {
                // Try to re-open the job...
	        errid = WNetOpenJob(server->portname, jcb->jobName, 1, &retval);
                if (errid == WN_SUCCESS)
                    {
                    // Restoration worked, refresh the display...
                    PostMessage(hWnd, WM_COMMAND, UPDATE, 0L);
                    }
                }
            }

        if (errid == WN_CONTINUE)
            {
            // Driver put up an error so ignore it...
            return SPP_CANCEL;
            }

	if (errid != WN_SUCCESS)
	    {
	    NetError(hWnd,errid);
	    return SPP_CANCEL;
	    }

        SetPortRaw(retval);
	goto SetupPort;
	}

    if (jcb->type & JB_FILE_SPOOL)
    	goto WriteThroughDos;

#ifdef JUMBO
    retval = OpenComm(server->portname, COMM_OUTQUEPMODE/4, COMM_OUTQUEPMODE);
#else
    retval = OpenComm(server->portname, COMM_INQUE, COMM_OUTQUEPMODE);
#endif
    if (retval == IE_MEMORY)
	    retval = OpenComm(server->portname, COMM_INQUE, COMM_OUTQUE);

    switch(retval)
    {
    case IE_OPEN:  /* device already open */
	    errid = COMM_OPEN;
	    break;

    case IE_HARDWARE:
	    errid = COMM_HARDWARE;
	    break;

    case IE_BADID:
WriteThroughDos:
	    if ((retval = _lcreat(server->portname, 0)) >= 0)
		    {
		    SetPortRaw(retval);
		    type = SP_FILE_PORT;
		    goto SetupPort;
		    }
	    errid = COMM_INVALIDPORT;
	    break;

    case IE_MEMORY:
	    HandleOutOfMemory();
	    return SPP_CANCEL;

    default:
	    if (retval < 0) {
		errid = IDS_COMMERROR;
		break;
	    }

	    GetCommState(retval, &dcb);
	    if (SetDCB(server->portname, &dcb)) {
		if (SetCommState(&dcb)) {
		    /* comm port setting not successful */
		    errid = COMM_SETTING;
		    goto openfail;
		}
	    }
	    type = SP_COMM_PORT;
SetupPort:
	    port = (SPPORT *)LocalAlloc(LPTR, sizeof(SPPORT));
	    if (!port) {
		HandleOutOfMemory();
		return SPP_CANCEL;
	    }
	    port->type  = type;
	    port->fn    = retval;
	    port->retry = 0;

	    /* find GDI index for this server */
	    for (iServer = 0; iServer < MAXPORT; iServer++)
		if (server == servers[iServer])
		    break;

	    port->dnsTimeout = GetSpoolJob(SP_DNSTIMEOUT,(LONG)iServer);
	    port->txTimeout = GetSpoolJob(SP_TXTIMEOUT,(LONG)iServer);

	    return port;
    }

openfail:
#ifdef WINBALL
    NotifyQueueError (server, errid);
#endif
    SpoolerError(IDS_NAME, errid, MB_SYSTEMMODAL | MB_ICONEXCLAMATION, server->portname);
    return SPP_CANCEL;
}

void FAR PASCAL ClosePort(SPPORT *port)
{
    WORD status;
    char szQueue[100];

    if ((HANDLE)port == SP_CANCEL || (HANDLE)port == SP_RETRY || !port)
	    return;

    if (port->type & SP_REMOTE_QUEUE)
	{
	status=WNetCloseJob(port->fn,&status,szQueue);
	if (status != WN_SUCCESS)
	    NetError(hWnd,status);
	}
    else if (port->type & SP_FILE_PORT)
	_lclose(port->fn);
    else
	CloseComm(port->fn);

    LocalFree((HANDLE)port);
}


void FAR PASCAL ResetPort(SPPORT *port)
{
    if (((short)port>0) && !(port->type & SP_FILE_PORT)) {
	FlushComm(port->fn,0);
	EscapeCommFunction(port->fn, RESETDEV);
    }
}



int NEAR PASCAL SetDCB(PSTR portname, DCB *pDCB)
{
	char buf[IDS_LENGTH];
	char buf2[NAME_LEN];
	char szPortsection[20];
	PSTR bufptr;
	short field = 0, i = 0;

	LoadString(hInst,IDS_PORTS,szPortsection,sizeof(szPortsection));
	lstrcpy(buf2, portname);
	while (buf2[i++]);	// make sure there is a ":" on the end
	buf2[i] = '\0';
	buf2[--i] = ':';

	if (!GetProfileString(szPortsection, buf2, "", buf, sizeof(buf)))
		return 0;

#ifdef DBCS
	for (bufptr = buf, field = 1; *bufptr; bufptr=AnsiNext(bufptr))	/* DBCS */
		if (*bufptr == ',')					/* DBCS */
			{						/* DBCS */
			*bufptr = '\0';					/* DBCS */
			field++;					/* DBCS */
			}						/* DBCS */
#else
	for (bufptr = buf, field = 1; *bufptr; bufptr++)
		if (*bufptr == ',')
			{
			*bufptr = '\0';
			field++;
			}
#endif

	pDCB->XonChar = 0x11;	    /* control Q */
	pDCB->XoffChar = 0x13;     /* control S */
	pDCB->fOutX = 1;
	bufptr = buf;
	for (i = 0; i < field; i++)
		{
		register short tmp;

		if (*bufptr)
			switch (i)
			{
			/* get baud rate */
			case BAUDRATE:
				if (tmp = atoi(bufptr))
					pDCB->BaudRate = tmp;
				break;
			case PARITY:
				pDCB->Parity = (char)(
				  (*bufptr == 'n'||*bufptr == 'N')? NOPARITY:
				  (*bufptr == 'o'||*bufptr == 'O')? ODDPARITY:
				  EVENPARITY);
				break;
			case BYTESIZE:
				if (tmp = atoi(bufptr))
					pDCB->ByteSize = (char)tmp;
				break;
			case STOPBITS:
				pDCB->StopBits =
				   (char)((*bufptr == '1')? ONESTOPBIT: TWOSTOPBITS);
				break;
			case REPEAT:
				pDCB->CtsTimeout = IGNORE;/*actually these are default*/
				pDCB->DsrTimeout = IGNORE;/*from the Opencomm call*/
				pDCB->RlsTimeout = IGNORE;
				pDCB->fOutxCtsFlow = 1;   /*pay attention to cts line */
				pDCB->fOutxDsrFlow = 1;   /*pay attention to dsr line */
				break;
			}
		while (*bufptr++);
		}
	return field;
}

#if 0
int FAR PASCAL atoi(lpnum)
LPSTR lpnum;
{
	short n = 0;

	while (*lpnum)
	    {
	    n *= 10;
	    n += *lpnum - '0';
	    lpnum++;
	    }
	return n;
}
#endif


#define ISDIGIT(c)  ((c) >= '0' && (c) <= '9')

int FAR PASCAL atoi(PSTR sz)
{
    int n = 0;
    BOOL bNeg = FALSE;

    if (*sz == '-') {
    	bNeg = TRUE;
	sz++;
    }

    while (ISDIGIT(*sz)) {
	n *= 10;
	n += *sz - '0';
	sz++;
    }
    return bNeg ? -n : n;
}
