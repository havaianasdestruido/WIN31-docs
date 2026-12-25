#ifndef DEBUG
#include "igdi.inc"
#endif


#define USECOMM
#define PRINTDRIVER
#include "print.h"
#include "spool.h"
#include "sp.h"

#define	CODESEG		_based(_segname("_CODE"))

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((y)==(x) ? (x) : (x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif



char szNil[]="";
char szUser[]="user";
char szDevices[]="devices";
char szWindows[]="Windows";
char szDNS[]="devicenotselectedtimeout";
char szTX[]="transmissionretrytimeout";
char szPorts[]="ports";
char szFile[]="file";
char szUntitled[]="Untitled";
char szSpl[]="spl";
char szTemp[]="temp";
char szSpooler[]="PrintMan";
char szPrinterPorts[]="PrinterPorts";
char szYes[]="yes";
char szNo[]="no";
char szSpoolerTag[]="spooler";

void NEAR PASCAL GetWinIniTimeouts(void);


LPSTR NEAR PASCAL InitPort(JCBQ *port, LPSTR lpData, LPSTR lpPrinterName)
{
	char buf[BUF_SIZE];

	// look for comma (skipping driver name or previous timeout value)

	while (*lpData && *lpData != '\,')
		lpData = AnsiNext(lpData);

	// is there a port here?

	if (*lpData++ == '\,') {

		copy_port_name(lpData, buf);
		// setup the atoms for this port/printer combo

		port->pnum        = GDIAddAtom(buf);
		port->printeratom = GDIAddAtom(lpPrinterName);
		port->dnstimeout  = (long)DNSTIMEOUT * 1000;
		port->txtimeout   = (long)TXTIMEOUT * 1000;

		while (*lpData && *lpData != '\,')
			lpData = AnsiNext(lpData);

		if (*lpData == '\,') {
			lpData++;
			port->dnstimeout = 1000 * (long)atoi(lpData);
		}

		while (*lpData && *lpData != '\,')
			lpData = AnsiNext(lpData);

		if (*lpData == '\,') {
			lpData++;
			port->txtimeout = 1000 * (long)atoi(lpData);
		}

		// leave lpData pointing at the last number
		if (*lpData)
			return lpData;	// more stuff to be had on this line

	}
	return NULL;
}


typedef int (FAR cdecl *FARCPROC)();

int FAR PASCAL SetupPortTable(short init)
{
    HANDLE hMd;
    short pnum, cprinter;
    LPSTR lpPrinterName, lpPrinterData;
    char buf[BUF_SIZE * 4];
    char buf2[BUF_SIZE * 2];

    if (init) {

	if (!(hMd = GetModuleHandle(szUser)))
	    FatalExit(0x08);

	PostMsg           = GetProcAddress(hMd, MAKEINTRESOURCE(110));
	MsgBox	          = GetProcAddress(hMd, MAKEINTRESOURCE(1));
	SendMsg           = (DWORDFARPROC)GetProcAddress(hMd, MAKEINTRESOURCE(111));
	GetCurTime        = (DWORDFARPROC)GetProcAddress(hMd, MAKEINTRESOURCE(15));

	OpenCom           = GetProcAddress(hMd, MAKEINTRESOURCE(200));
	SetComState       = GetProcAddress(hMd, MAKEINTRESOURCE(201));
	GetComState       = GetProcAddress(hMd, MAKEINTRESOURCE(202));
	GetComError       = GetProcAddress(hMd, MAKEINTRESOURCE(203));
	WriteCom          = GetProcAddress(hMd, MAKEINTRESOURCE(205));
	CloseCom          = GetProcAddress(hMd, MAKEINTRESOURCE(207));
	EscapeComFunction = GetProcAddress(hMd, MAKEINTRESOURCE(214));
	FlushCom          = GetProcAddress(hMd, MAKEINTRESOURCE(215));
	GetFilePortName   = GetProcAddress(hMd, MAKEINTRESOURCE(343));
	WNetOpen          = GetProcAddress(hMd, MAKEINTRESOURCE(501));
	WNetClose         = GetProcAddress(hMd, MAKEINTRESOURCE(502));

#ifdef DEBUG
	wsp               = (FARCPROC)GetProcAddress(hMd, MAKEINTRESOURCE(420));
#endif

	GetWinIniTimeouts();

	bPrintWithDosCalls = FALSE;
	bUseSpooler = TRUE;
	bSpoolNetPorts = FALSE;

	GetProfileString(szWindows, szSpoolerTag, szNil, buf, sizeof(buf));
	if (!lstrcmp(buf, szNo))
	    bUseSpooler = FALSE;

	GetProfileString(szWindows, "DosPrint", szNil, buf, sizeof(buf));
	if (!lstrcmp(buf, szYes))
	    bPrintWithDosCalls = TRUE;

	GetProfileString(szSpoolerTag, "netspool", szNil, buf, sizeof(buf));
	if (!lstrcmp(buf, szYes))
	    bSpoolNetPorts = TRUE;

    }

    // get rid of all the old printer and port atoms they may have changed

    for (pnum=0; pnum<MAXPORTLIST; pnum++) {

	if (ports[pnum].printeratom) {
	    GDIDeleteAtom(ports[pnum].printeratom);
	    ports[pnum].printeratom=0;
	}

	if (ports[pnum].pnum) {
	    GDIDeleteAtom(ports[pnum].pnum);
	    ports[pnum].pnum=0;
	}
    }

    GetProfileString(szPrinterPorts, NULL, szNil, buf, sizeof(buf));
    cprinter = 0;

    for (lpPrinterName = buf; *lpPrinterName; ) {

	if (GetProfileString(szPrinterPorts, lpPrinterName, szNil, buf2, sizeof(buf2))) {

	    // multiple ports are listed for each line in [PrinterPorts]

	    lpPrinterData = buf2;
	    while (lpPrinterData && *lpPrinterData) {

	        if (lpPrinterData = InitPort(&ports[cprinter], lpPrinterData, lpPrinterName))
			cprinter++;
	    }
	}
	while (*lpPrinterName++)
	    ;
    }

    return cprinter;
}


/*
 * get device timeout values from win.ini.  These are set at init time
 * but can also be changed by the control panel.  Since gdi rereads win.ini
 * everytime it prints a job (if spooler=no), there is no reason to have
 * control panel worry about notifying gdi that the timeouts have changed.
 */

void NEAR PASCAL GetWinIniTimeouts()
{
    /* 02-Mar-1987 davidhab. Try to read timeout values from win.ini.
    * If they don't exist, use defaults.  Values in win.ini are in
    * seconds, and get converted to milliseconds.
    */

    dnsTimeout = 1000L * (LONG)GetProfileInt(szWindows,	szDNS, (int)(DNSTIMEOUT / 1000));
    txTimeout = 1000L * (LONG)GetProfileInt(szWindows, szTX,(int)(TXTIMEOUT / 1000));
}


void FAR PASCAL FindPrinterNames(LPSTR buf)
{
    short	i, n, size;

    size = *(short far * )buf;	// size of the buffer is here
    n = 0;

    for (i = 0; i < MAXPORTLIST; i++)
    {
        if (ports[i].pnum)
	    n = GDIGetAtomName(ports[i].pnum, buf += n, size -= n);
	buf[n] = '\0';
	n++;
	if (ports[i].printeratom)
	    n = GDIGetAtomName(ports[i].printeratom, buf += n, size -= n);
	buf[n] = '\0';
	n++;
    }
    buf[n++]=0;
    buf[n]=0;
}


// copy a port name terminated by a null, space or comma and the remove colon

void FAR PASCAL copy_port_name(LPSTR ptr, LPSTR dst)
{
	LPSTR lpStart = dst;

	while (*ptr == ' ')		// skip blanks
		ptr++;

	while (*ptr && *ptr != '\,' && *ptr != ' ')
	{
		if (IsDBCSLeadByte(*ptr))
			*dst++ = *ptr++;
		*dst++ = *ptr++;
	}
	if (*AnsiPrev(lpStart, dst) == '\:')
		--dst;
	*dst = '\0';
}

// when we get into a case where a write fails due to an out of disk
// situation this routine is called to query the spooler to find out
// how much disk space will be recovered when all jobs currently printing
// are done.  we then loop until that much is recovered and we can
// print or the user cancels.
//
// in:
//	hJCB		current job
//	str		buffer of data to write
//	n		size of data to write
//	bWriteDialog	if this is a dialog write instead of actual data
//
// returns:
//	> 0		# of bytes written out (after disk freed)
//	< 0 including
//	SP_OUTOFDISK	no disk to be had, we are screwed
//	
//

short FAR PASCAL OutOfDiskHandler(HANDLE hJCB, LPSTR str, short n, BOOL bWriteDailog)
{
    HANDLE hDC;
    JCB FAR *jcb;
    short temp;
    long olddiskavail;

    jcb = (JCB FAR *) GlobalLock(hJCB);

    hDC = jcb->hDC;

    if ((jcb->type & JB_WAITFORDISK) || !hDC)
    {
	GlobalUnlock(hJCB);
	return SP_OUTOFDISK;
    }

    jcb->type |= JB_WAITFORDISK;

    GlobalUnlock(hJCB);

    DiskAvail = (*SendMsg)(hwndSpooler, SP_QUERYDISKAVAIL, 0, 0L);

    // there isn't enought

    if (DiskAvail < (DWORD)n) {

        // try ending this page to see if that helps

        if ((temp = EndSpoolPage(HToJCB(hJCB))) < 0)
            {
            return temp;
            }

	// still not enough

        if (DiskAvail < (DWORD)n)
        {
            jcb = (JCB FAR * )GlobalLock(hJCB);

            // have the spooler post the dialog box -- out of disk space to print
            if (hwndSpooler)
		(*SendMsg)(hwndSpooler, SP_DISKNEEDED, TRUE, (long)jcb->jobName);

            GlobalUnlock(hJCB);
            return SP_OUTOFDISK;
        }

	// that worked, start up a new spool page

        if ((temp = StartSpoolPage(HToJCB(hJCB))) < 0)
            {
            return temp;
            }
    }

    // hwndSpooler must be none-zero

    (*PostMsg)(hwndSpooler, SP_DISKNEEDED, TRUE, 0L);

    // is the spooler holding on to some disk space at the moment?

    if (DiskAvail)
    {
	// yes, wait till some disk is freed up before re-trying

	olddiskavail = DiskAvail;

	for (; (olddiskavail - DiskAvail < SP_DISK_BUFFER) && DiskAvail; )
	{
	    if (!QueryAbort(hDC, SP_OUTOFDISK))
                {
		return SP_OUTOFDISK;
                }
	    if (GlobalSize(hJCB) < sizeof(JCB))
                {
		return SP_USERABORT;
                }
	}
    }

    // we were successful, now continue writing to the disk


    (*PostMsg)(hwndSpooler, SP_DISKNEEDED, 0, 0L);

    if (bWriteDailog)
    	temp = WriteDialog(HToJCB(hJCB), str, n);
    else
    	temp = WriteSpool(HToJCB(hJCB), str, n);

    if (temp <= 0 && hwndSpooler)
        (*SendMsg)(hwndSpooler, SP_DISKNEEDED, TRUE, (long)jcb->jobName);

    jcb = (JCB FAR *)GlobalLock(hJCB);

    if (temp == n && jcb)
	jcb->type &= ~JB_WAITFORDISK;

    GlobalUnlock(hJCB);

    return temp;	// number of bytes written
}
