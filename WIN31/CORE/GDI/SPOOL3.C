#ifndef DEBUG
#include "igdi.inc"
#endif


#define USECOMM
#define	INT int
#include "windows.h"
#include "spool.h"
#include "sp.h"

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((y)==(x) ? (x) : (x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

DWORD (FAR PASCAL *GetCurTime)(void);
DWORD (FAR PASCAL *SendMsg)(HWND, WORD, WORD, DWORD);
int   (FAR PASCAL *MsgBox)(HWND, LPSTR, LPSTR, WORD);
int   (FAR PASCAL *PostMsg)(HWND, WORD, WORD, DWORD);
int   (FAR PASCAL *WNetOpen)(LPSTR, LPSTR, WORD, WORD FAR *);
int   (FAR PASCAL *WNetClose)(WORD, LPSTR, LPSTR);
int   (FAR PASCAL *GetFilePortName)(LPSTR);
int   (FAR PASCAL *WriteCom)(int, LPSTR, int);
int   (FAR PASCAL *GetComError)(WORD, COMSTAT FAR *);
int   (FAR PASCAL *OpenCom)(LPSTR, WORD, WORD);
int   (FAR PASCAL *CloseCom)(WORD);
int   (FAR PASCAL *GetComState)(WORD, DCB FAR *);
int   (FAR PASCAL *SetComState)(DCB FAR *);
int   (FAR PASCAL *FlushCom)(WORD, WORD);
int   (FAR PASCAL *EscapeComFunction)(WORD, WORD);
#ifdef DEBUG
int   (FAR cdecl  *wsp)(LPSTR, LPSTR, ...);
#endif

int NEAR PASCAL SpoolSetDCB(LPSTR, DCB far *);



// this routine matches a similar routine in the print manager (spport.c)
// any bugs/fetaures that are added here should go there as well...

int FAR PASCAL WritePort(PORT *port, LPSTR lpsz, unsigned cch)
{
    int	retval;
    COMSTAT     comstat;
    long	CurTime;

    if ((retval = (*WriteCom)(port->fn, lpsz, cch)) <= 0) {

	// reset timer when any character is sent

	if (retval = -retval)
	    port->retry = 0;

	CommError = (*GetComError)(port->fn, &comstat);

	if (CommError & (CE_RXOVER | CE_OVERRUN | CE_RXPARITY | CE_FRAME))
	    (*FlushCom)(port->fn, 1);

	if (CommError & CE_OOP) {

	    retval |= COMM_ERR_BIT;

	} else if (CommError & CE_TXFULL) {

		CurTime = (*GetCurTime)();
		if (port->retry) {
		    if ((CurTime - port->retry) >= txTimeout) {
			retval |= COMM_ERR_BIT;
			port->retry = 0;
		    }
		} else
		    port->retry = CurTime;

	} else if (CommError & CE_DNS) {

	    CurTime = (*GetCurTime)();
	    if (port->retry) {
		if ((CurTime - port->retry) >= dnsTimeout) {
		    retval |= COMM_ERR_BIT;
		    port->retry = 0;
		}
	    } else
		port->retry = CurTime;

	} else if (CommError & (CE_BREAK | CE_PTO | CE_IOE))
	    retval |= COMM_ERR_BIT;

    } else
	port->retry = 0;

    return retval;
}


/* gets passed a port name, returns a COMM id or -1 on error */

int FAR PASCAL OpenPort(LPSTR lpsz)
{
    int	retval;
    DCB dcb;

    /* Try a larger allocation for output buffer. If success (especially in
     * pmode), we are golden, else try the smaller value.
     */
    retval = (*OpenCom)(lpsz, COMM_INQUE, COMM_OUTQUEPMODE);
    if (retval == IE_MEMORY)
        retval = (*OpenCom)(lpsz, COMM_INQUE, COMM_OUTQUE);

    switch (retval) {
    case IE_OPEN:
    case IE_NOPEN:
    case IE_MEMORY:
    case IE_DEFAULT:
    case IE_HARDWARE:
    case IE_BYTESIZE:
    case IE_BAUDRATE:
	return -1;
    }

    (*GetComState)(retval, &dcb);
    if (SpoolSetDCB(lpsz, &dcb))
	if ((*SetComState)(&dcb))
        	return -1;

    return retval;

}


BOOL FAR PASCAL ClosePort(PORT *port)
{
    if (((short)port == SP_ERROR) || !port)
	return(SP_ERROR);
    (*CloseCom)(port->fn);
    LocalFree((HANDLE)port);
    return(TRUE);
}


void FAR PASCAL ResetPort(PORT *port)
{
    (*FlushCom)(port->fn, 0);
    (*EscapeComFunction)(port->fn, RESETDEV);
}


/*
9600,n,8,1
*/

int NEAR PASCAL SpoolSetDCB(LPSTR portname, DCB FAR *lpDCB)
{
    char	buf[IDS_LENGTH];
    char	buf2[BUF_SIZE+1];
    LPSTR 	bufptr;
    short	field = 0, i = 0;

    lstrcpy(buf2, portname);
    while (buf2[i++])
	;
    buf2[i] = '\0';
    buf2[--i] = ':';
    if (!GetProfileString(szPorts, buf2, szNil, buf, sizeof(buf)))
    {
	return 0;
    }
    for (bufptr = buf, field = 1; *bufptr; bufptr=AnsiNext(bufptr))
	if (*bufptr == ',')
	{
	    *bufptr = '\0';
	    field++;
	}

    lpDCB->XonChar = 0x11;      /* control Q */
    lpDCB->XoffChar = 0x13;     /* control S */
    lpDCB->fOutX = 1;
    bufptr = buf;

    for (i = 0; i < field; i++)
    {
	register short	tmp;

	if (*bufptr)
	    switch (i)
	    {
		case BAUDRATE:
		    if (tmp = atoi(bufptr))
			lpDCB->BaudRate = tmp;
		    break;
		case PARITY:
		    lpDCB->Parity = (*bufptr == 'n' || *bufptr == 'N') ? (BYTE)NOPARITY : 
		    	            (*bufptr == 'o' || *bufptr == 'O') ? (BYTE)ODDPARITY : (BYTE)EVENPARITY;
		    break;
		case BYTESIZE:
		    if (tmp = atoi(bufptr))
			lpDCB->ByteSize = (BYTE)tmp;
		    break;
		case STOPBITS:
		    lpDCB->StopBits = (*bufptr == '1') ? (BYTE)ONESTOPBIT : (BYTE)TWOSTOPBITS;
		    break;
		case REPEAT:
		    lpDCB->CtsTimeout = IGNORE;/*actually these are default*/
		    lpDCB->DsrTimeout = IGNORE;/*from the Opencomm call*/
		    lpDCB->fOutxCtsFlow =
		    lpDCB->fOutxDsrFlow = 1;
		    break;
	    }
	while (*bufptr++)
	    ;
    }
    return 1;
}


int FAR PASCAL atoi(LPSTR lpnum)
{
    short   n = 0;

    while (*lpnum && *lpnum >= '0' && *lpnum <= '9')
    {
	n *= 10;
	n += *lpnum - '0';
	lpnum++;
    }
    return(n);
}
