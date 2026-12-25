//-----------------------------------------------------------------------
// GDI spool routines
//
// why these funny PSP things you ask?  
//
//   OLE 2.0 wants to be able to let several apps print to the same
//   DC.  This would be fine (GDI objects can be shared) except
//   the temporary spool files that we create are created on behalf of
//   the current app (on his PSP).  If we switch to the second app
//   the file handle would be invalid.  so we keep track of the PSP of
//   the app that creates the print job (the one that calls OpenJob()!)
//   and switch back to it whenever we need to deal with the spool files.
//
//-----------------------------------------------------------------------

#define USECOMM
#define PRINTDRIVER
#include "print.h"
#include "spool.h"
#include "sp.h"
#include "winnet.h"
#include "testing.h"
#include "winexp.h"
#include "gdirc.inc"
#include "gdiobj.inc"

#ifndef DEBUG
#include "igdi.inc"
#endif

#define	USE_TT_ONLY	0x08	// these are define somewhere else as well...
extern WORD wRasterizerEnabled;

#define SP_REOPEN	(OF_WRITE | OF_REOPEN | OF_PROMPT | OF_CANCEL)

#if DEBUG
#define FATALEXIT(x)       FatalExit(x)
#else
#define FATALEXIT(x)
#endif

#define GMEM_BELOW_SHARE	(GMEM_SHARE | GMEM_NOT_BANKED | GMEM_MOVEABLE)

JCBQ ports[MAXPORTLIST];

int CommError;
short maxprinter;
unsigned long DiskAvail = 0;
HWND hwndSpooler = 0;
BOOL bSpoolInited = 0;
BOOL bUseSpooler;	/* the system will not use the spooler */
BOOL bSpoolNetPorts;
BOOL fCloseSpooler = 0;
BOOL bPrintWithDosCalls;

long dnsTimeout;
long txTimeout;

int NEAR PASCAL ReportError(JCB FAR *lpJcb, int err, int iErrID)
{
	char buf[255];
	int Err;

        if (iErrID)
                Err = iErrID;
        else {
	        if (err & CE_OOP)
		        Err = SP_ERROROOP;
	        else if (err & CE_TXFULL)
		        Err = SP_ERRORTX;
	        else if (err & CE_DNS)
		        Err = SP_ERRORDNS;
	        else
		        Err = SP_ERRORGENERAL;
        }

   *buf = 0; /* null string in case LoadString fails (unlikely) */
   (*lpfnLoadString)(hGDIModule, Err, buf, sizeof(buf));

	return (*MsgBox)(0, buf, lpJcb->jobName, MB_RETRYCANCEL | MB_SYSTEMMODAL | MB_ICONEXCLAMATION);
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


WORD NEAR PASCAL GetPSP()
{
	if (0)	return 0;	// Avoid "no return value" compiler warning.
				// Gets optimized out.

	_asm {
	mov	ah, 62h		; DOS get PSP (returns BX = current PSP)
	int	21h
	mov	ax, bx
	}
}

WORD NEAR PASCAL SetPSP(WORD psp)
{
	if (0)	return 0;	// Avoid "no return value" compiler warning.
				// Gets optimized out.

	_asm {
	mov	bx, psp		; DOS set PSP (returns BX = current PSP)
	mov	ah, 50h
	int	21h
	mov	ax, bx
	}
}

int NEAR PASCAL GetExtendedError(void)
{
/* GetExtendedError trashes CL, DX, SI, DI, BP, DS, and ES.
 * We don't care about CL, DX, or ES.
 * The xchg so that the C compiler will save si and di for us
 */
    _asm {
        xchg	si,di
        push	bp
        push	ds

        mov	ah, 59h
        xor	bx, bx
        int	0x21
        mov	dx, bx

        pop	ds
        pop	bp
    }
    if(0) return(0);
}

int NEAR PASCAL SpoolWrite(WORD psp, int fh, LPSTR lp, WORD size)
{
	WORD psp_save;
	WORD ret;

	psp_save = GetPSP();
	SetPSP(psp);

	ret = _lwrite(fh, lp, size);

	SetPSP(psp_save);

	return ret;
}


int NEAR PASCAL SpoolClose(WORD psp, int fh)
{
	WORD psp_save;
	int ret;

	psp_save = GetPSP();
	SetPSP(psp);

	ret = _lclose(fh);

	SetPSP(psp_save);

	return ret;
}

LONG NEAR PASCAL SpoolSeek(WORD psp, int fh, LONG pos, int mode)
{
	WORD psp_save;
	LONG ret;

	psp_save = GetPSP();
	SetPSP(psp);

	ret = _llseek(fh, pos, mode);

	SetPSP(psp_save);

	return ret;
}


int NEAR PASCAL SpoolOpenFile(WORD psp, LPSTR lpszName, LPOFSTRUCT lpof, WORD flags)
{
	WORD psp_save;
	int ret;

	psp_save = GetPSP();
	SetPSP(psp);

	ret = OpenFile(lpszName, lpof, flags);

	SetPSP(psp_save);

	return ret;
}


void NEAR PASCAL SpoolSetPortRaw(WORD psp, int fh)
{
	WORD psp_save;

	psp_save = GetPSP();
	SetPSP(psp);

	SetPortRaw(fh);

	SetPSP(psp_save);
}


/* 
   if no spooler is load and we need to go to the port directly
   the open port number will be stored at jcb->page[1]
   and the port name will be stored at jcb->jobName[]

   for the FILE: port, net jobs and direct dos writes
   jcb->page[1] is a page handle

   in:
   	lpszPort	port/file to print to.  (ie. "COM1:", "LPT1:",
			"FILE:", "c:\foo\bar\file.prn")
	lpszJobName	job name provided by the app
	hDC		DC of the printing job used for calling back
			the abort proc and getting the printer modle
			name (from the model atom).

   returns:
   	(< 0)	error case including all of the possible SP_ error
		conditions
	> 0	valid JCB handle to be passed back to other spool routines

   note:

   since all printer drivers are coded assuming negative returns
   are errors, we can't simply pass back the global handle for the
   JCB.  instead we shift it right by one, ensuring that it is always
   positive (yes, a slimmy hack).  all spool routines must undo this
   by shifting it back to make it into a valid handle/selector (the low
   bit is lost but this is ok!).
   
*/

HANDLE API OpenJob(LPSTR lpszPort, LPSTR lpszJobName, HDC hDC)
{
    HANDLE hJCB;
    JCB FAR *jcb;
    char szPortNoColon[BUF_SIZE];
    short pnum,printer;
    PORT * pPort;
    int i, fh;
    HANDLE hT;
    PAGE FAR * lppage;
    WORD hJob, save;
    BOOL fFilePort;     // True if printing to FILE: port.

    if (!lpszPort || !*lpszPort)
        return SP_ERROR;

    // if we haven't inited

    if (!bSpoolInited) {
        bSpoolInited++;
        maxprinter = SetupPortTable(TRUE);
    }

    if (maxprinter == SP_ERROR)
        return SP_ERROR;

    copy_port_name(lpszPort, szPortNoColon);
    printer = GiveMeThePrinterAtom(hDC);
    pnum = FindPort(GDIFindAtom(szPortNoColon), printer);

    // this is the FILE: port.  we special case that below
    // lstrcmp in kernel is case insensitive.
    if (!lstrcmp(szPortNoColon, szFile))
        fFilePort = TRUE;
    else
        fFilePort = FALSE;

    hJCB = GlobalAlloc(GMEM_BELOW_SHARE | GHND, sizeof(JCB));
    if (!hJCB)
        return SP_OUTOFMEMORY;

    jcb = (JCB FAR *)GlobalLock(hJCB);

    jcb->psp     = GetPSP();
    jcb->type    = 0;
    jcb->chBuf   = 0;
    jcb->size    = 0;
    jcb->pagecnt = 0;
    jcb->page[0] = jcb->page[1] = jcb->page[2] = 0;
    jcb->maxpage = MAXPAGE;
    jcb->hDC     = hDC;
    jcb->portnum = pnum;

    lstrncpy(jcb->jobName, szPortNoColon, sizeof(jcb->jobName));
    jcb->jobName[sizeof(jcb->jobName)-1] = 0;

    if (fFilePort || pnum == SP_ERROR) {

treat_as_FILE:

	// user wants to print to the FILE: or specified file port...

	hT = GlobalAlloc(GHND, sizeof(PAGE));
	if (!hT) {
FilePortError:
	    GlobalUnlock(hJCB);
	    GlobalFree(hJCB);
	    return SP_OUTOFMEMORY;
	}
	lppage = (PAGE FAR *)GlobalLock(hT);
	lppage->dlgptr      = 1;
	lppage->maxdlg      = SP_DLGINIT;
	lppage->dialog->adr = 0;
	lppage->spoolsize   = 0;
	lppage->filenum     = SP_ERROR;	    /* will be reopened later */

        if (fFilePort) {

		// prompt the user for the file name

	        save = SetErrorMode(1);
		i = (*GetFilePortName)((LPSTR)&lppage->fileBuf);
	        SetErrorMode(save);
		if (i < 1) {
	    	    GlobalUnlock(hT);
	    	    GlobalFree(hT);
	    	    GlobalUnlock(hJCB);
	    	    GlobalFree(hJCB);
	    	    return i;
	  	}
		lstrncpy(jcb->jobName, lppage->fileBuf.szPathName, sizeof(jcb->jobName));
		jcb->jobName[sizeof(jcb->jobName)-1] = 0;

	} else {
	    // fill in the OFSTRUCT for the REOPEN call later
	    save = SetErrorMode(1);
	    // LinS 7/25/91 - Remove the check for OF_EXIST.  Use OF_CREATE to
	    // truncate the file if already exists
	    fh = OpenFile(jcb->jobName, &lppage->fileBuf, OF_WRITE | OF_CREATE);
	    if (fh != -1)
		    _lclose(fh);
#if 0
	    if (OpenFile(jcb->jobName, &lppage->fileBuf, OF_EXIST) == -1) {
		fh = OpenFile(jcb->jobName, &lppage->fileBuf, OF_WRITE | OF_CREATE);
		if (fh != -1)
			_lclose(fh);
	    }
#endif
	    SetErrorMode(save);
	}

	GlobalUnlock(hT);

	jcb->type |= JB_FILE_PORT;
	jcb->pagecnt = 1;
	jcb->page[1] = hT;

     } else if (!bSpoolNetPorts || !bUseSpooler) {
     
        // check to see if this is a redirected net device...

	i = (*WNetOpen)(szPortNoColon, lpszJobName, 1, &hJob);

	if (i != WN_SUCCESS && i != WN_CANT_SET_COPIES) {
	    switch (i) {
	    case WN_NOT_SUPPORTED:
	    case WN_BAD_QUEUE:
	    case WN_NOT_CONNECTED:
		goto IsALocalPort;	// try as a local port

	    default:
		GlobalUnlock(hJCB);
		GlobalFree(hJCB);
		return SP_ERROR;
	    }
	}

	// it worked!  Make a page for it

	hT = GlobalAlloc(GHND, sizeof(PAGE));
	if (!hT)
	    goto FilePortError;

	lppage = (PAGE FAR *)GlobalLock(hT);
	lppage->dlgptr      = 1;
	lppage->maxdlg      = SP_DLGINIT;
	lppage->dialog->adr = 0;
	lppage->spoolsize   = 0;
	lppage->filenum     = hJob;
	lppage->fileBuf.fFixedDisk = TRUE;

	GlobalUnlock(hT);

	/* we'll do DOS _lwrite()'s to do output */
	jcb->type |= JB_FILE_PORT | JB_NET_SPOOL;
	jcb->pagecnt = 1;
	jcb->page[1] = hT;

    } else {

IsALocalPort:

        if (!LoadSpooler()) {

            // no spooler...

	    if (bPrintWithDosCalls) {
	        pnum = SP_ERROR;
	    	goto treat_as_FILE;
	    }

	    i = OpenPort(szPortNoColon);
	    if (i == -1) {
	        pnum = SP_ERROR;
	    	goto treat_as_FILE;
	    }

	    // this is a real port... we will do WriteComm() to it

	    pPort = (PORT * )LocalAlloc(LPTR, sizeof(PORT));
	    if (!pPort)
	    	goto FilePortError;

	    pPort->fn = i;
	    pPort->retry = 0;

	    jcb->page[1] = (HANDLE)pPort;	// store the PORT info here
            jcb->type |= JB_DIRECT_SPOOL;

        } else {

            // spooler running... normal spool job

	    lstrncpy(jcb->jobName, (lpszJobName && *lpszJobName ? lpszJobName: szUntitled), sizeof(jcb->jobName));
	    jcb->jobName[sizeof(jcb->jobName)-1] = 0;
            jcb->type |= JB_VALID_SPOOL;

	    if (bPrintWithDosCalls)
                jcb->type |= JB_FILE_SPOOL;	// tell the spooler to use _lwrite()
	}
    }

    GlobalUnlock(hJCB);

    (*SendMsg)(-1,WM_TESTING,TEST_GDI,MAKELONG(TEST_START_DOC,hJCB));

    return HToJCB(hJCB);
}

// several bogus printer drivers pass us error codes instead of
// valid job handles.  this checks for those so we don't fuck ourselves

BOOL NEAR FASTCALL IsValidJCB(HJCB hJCB)
{
    switch ((int)hJCB) {
    case SP_ERROR:
    case SP_USERABORT:
    case SP_APPABORT:
    case SP_OUTOFDISK:
    case SP_OUTOFMEMORY:
	return FALSE;

    default:
    	return TRUE;
    }
}

// File couldn't be opened, we could be out of dir space.  If we are then
// let spooler print some stuff to free up space for printing.
BOOL NEAR FASTCALL OutOfDirSpaceHandler(HANDLE hJCB)
{
    int iExtErr;    
    HANDLE hDC;
    long olddiskavail;
    JCB FAR *jcb;

    iExtErr = GetExtendedError();
    if (iExtErr == 0x52)
      {
        // Can't create a new file, probably out of directory space...
        // Try and wait for the spooler to free up files....
        
        jcb = (JCB FAR *) GlobalLock(hJCB);
        hDC = jcb->hDC;
        if ((jcb->type & JB_WAITFORDISK) || !hDC)
          {
	    GlobalUnlock(hJCB);
	    return FALSE;
          }

        jcb->type |= JB_WAITFORDISK;

        GlobalUnlock(hJCB);

        // Here we wait for some space to be freed up - actually we
        // want a *file* to be freed up but there's no easy way to
        // determine that.
        if (hwndSpooler)
            DiskAvail = (*SendMsg)(hwndSpooler, SP_QUERYDISKAVAIL, 0, 0L);
        if (DiskAvail)
          {
    	    // yes, wait till some disk is freed up before re-trying
    
            // Spooler may go to sleep so keep kicking it...
            if (hwndSpooler)
                (*PostMsg)(hwndSpooler, SP_QUERYDISKAVAIL, TRUE, 0L);
 
            olddiskavail = DiskAvail;
    	    for (; (olddiskavail - DiskAvail < SP_DISK_BUFFER) && DiskAvail; )
    	      {
                if (!QueryAbort(hDC, SP_OUTOFDISK))
                  {
                    return FALSE;
                  }
    	        if (GlobalSize(hJCB) < sizeof(JCB))
                  {
    	            return FALSE;
                  }
	      }
          }
        else
          {
            return FALSE;
          }      
      }
    return TRUE;
}

/**********************************Public*Routine*****************************\
*  StartSpoolPage(HJCB hJCB)						     *
*   Start new spool page.						     *
*									     *
*  Histroy: LinS    6/27/91 Add jcb->iLastPage for JB_FILE_PORT 	     *
*			    use hPage and lpPage instead of *phPage, page    *
\*****************************************************************************/

short API StartSpoolPage(HJCB hJCB)
{
    JCB FAR * jcb;
    PAGE FAR * lpPage;
    HANDLE  hPage;
    short result = TRUE;
    char filename[BUF_SIZE];
    WORD save;
    short temp;

    if (!IsValidJCB(hJCB))
    	return hJCB;

    hJCB = JCBToH(hJCB);

    if (GlobalSize(hJCB) < sizeof(JCB))
        return SP_USERABORT;

    if (!hwndSpooler)
	return result;

    jcb = (JCB FAR *)GlobalLock(hJCB);

    // we don't need to create new page files when not spooling
    if (jcb->type & JB_FILE_PORT)
	{
	// remember pointer for recovery during DeletePage - LinS 6/27/91
	hPage = jcb->page[jcb->pagecnt];
	lpPage = (PAGE FAR *)GlobalLock(hPage);
	jcb->iLastPage = lpPage->spoolsize;
	GlobalUnlock(hPage);
        goto UNLOCKJCB;
	}

    // check maximum page count in the page array and grow if necessary
    if (jcb->pagecnt + 1 == jcb->maxpage) {
        GlobalUnlock(hJCB);
        if (!GlobalReAlloc(hJCB,(long)(GlobalSize(hJCB) + INC_PAGE * sizeof(short)), GMEM_MOVEABLE))
            return SP_OUTOFMEMORY;
        jcb = (JCB FAR *)GlobalLock(hJCB);
        jcb->maxpage += INC_PAGE;
    }

    // mark the end of the page array with zero

    jcb->page[jcb->pagecnt + 1] = 0;

    if (!(hPage = GlobalAlloc(GMEM_BELOW_SHARE, sizeof(PAGE)))) {
        result = SP_OUTOFMEMORY;
        goto UNLOCKJCB;
    }

    jcb->page[jcb->pagecnt] = hPage;

    lpPage = (PAGE FAR *)GlobalLock(hPage);

    GetTempFileName(0, szSpl, 0, filename);

    save = SetErrorMode(1);
OpenFile:
    lpPage->filenum = SpoolOpenFile(jcb->psp, filename, &lpPage->fileBuf, OF_WRITE | OF_CREATE);

    if (lpPage->filenum == -1) {
        // We could have run out of space for the files...
        if (OutOfDirSpaceHandler(hJCB))
            goto OpenFile;

	GlobalUnlock(hPage);
	GlobalFree(hPage);
        /* file I/O error, cannot spool any more */
        jcb->type &= ~JB_VALID_SPOOL;
	jcb->page[jcb->pagecnt] = 0;
        result = SP_OUTOFDISK;
        goto RestoreErrorMode;
    }

    SpoolSetPortRaw(jcb->psp, lpPage->filenum);   // for binary writes!

    SpoolWrite(jcb->psp, lpPage->filenum, szNil, 0);
    if (!lpPage->fileBuf.fFixedDisk)
	SpoolClose(jcb->psp, lpPage->filenum);

    lpPage->dlgptr = 1;
    lpPage->maxdlg = SP_DLGINIT;
    lpPage->dialog->adr = 0;
    lpPage->spoolsize = 0;

    GlobalUnlock(hPage);

RestoreErrorMode:

    SetErrorMode(save);

UNLOCKJCB:

    GlobalUnlock(hJCB);

    return result;
}


short API WriteSpool(HJCB hJCB, LPSTR str, short n)
{
  JCB FAR *jcb;
  PAGE FAR *page;
  HANDLE hPage;
  int retVal, status, charleft;

  if (!IsValidJCB(hJCB))
      return hJCB;

  hJCB = JCBToH(hJCB);

  if (GlobalSize(hJCB) < sizeof(JCB))
      return SP_USERABORT;

  jcb = (JCB FAR *)GlobalLock(hJCB);

  if (jcb->type & JB_VALID_SPOOL || jcb->type & JB_FILE_PORT)
    {
      register short temp;

      hPage = jcb->page[jcb->pagecnt];

      if (!hPage)
	{
	  GlobalUnlock(hJCB);
	  return SP_ERROR;
	}

      page = (PAGE FAR *)GlobalLock(hPage);

      temp = WriteFile(jcb, page, str, n);

      if (temp != SP_USERABORT)
	  GlobalUnlock(hPage);

      if (temp != n && temp >= 0 && (jcb->type & JB_VALID_SPOOL))
        {
	  GlobalUnlock(hJCB);
          temp = OutOfDiskHandler(hJCB, str, n, 0);
        }
      else
	  GlobalUnlock(hJCB);

      return temp;
    }

  if (jcb->type & JB_DIRECT_SPOOL)
    {
      charleft = n;

      while ((!jcb->hDC || QueryAbort(jcb->hDC, 0)) && charleft) {

	  status = WritePort((PORT *)jcb->page[1], str, charleft);
	  if (status & COMM_ERR_BIT) {

	        status &= ~COMM_ERR_BIT;

	        retVal = ReportError(jcb, CommError, 0);

	        if (retVal == IDRETRY) {
		    goto KeepGoing;
		} else {
		    n = SP_USERABORT;
		    goto UNLOCKJCB;
		}
	  } 
KeepGoing:
	  charleft -= status;
	  str += status;
      }

      if (charleft)
	  n = SP_APPABORT;
    }
  else
    {
      FATALEXIT(jcb->type);
      n = SP_ERROR;
    }

UNLOCKJCB:
  GlobalUnlock(hJCB);

  return n;
}


int NEAR PASCAL SendToFile(JCB FAR *lpJcb, short fn, LPSTR lpStr, short cch)
{
  int          status;
  int          chLeft;
  long         time;
  long         curtime;
  int          retVal;
  int          iPrtErrID = 0;
  WORD save;

  time = 0;
  chLeft = cch;

  save = SetErrorMode(1);

  while (chLeft) {

      if (lpJcb->hDC && !QueryAbort(lpJcb->hDC,0)) {
          SetErrorMode(save);
	  return SP_APPABORT;
      }

      status = SpoolWrite(lpJcb->psp, fn, lpStr, chLeft);
      if (status > 0) {
	  time = 0;
	  chLeft -= status;
	  lpStr += status;
      } else {

	  // if this is a block of device or net printer
	  // it must be out of space

	  if (!IsCharDevice(fn) || (lpJcb->type & JB_NET_SPOOL)) {
                iPrtErrID = SP_ERROROUTOFDISK;
                goto ReportPrintError;
          }

	  curtime = (*GetCurTime)();
	  if (!time)
	      time = curtime;
	  else {
	      if ((curtime-time) >=  txTimeout) {
ReportPrintError:
		  retVal = ReportError(lpJcb, CE_TXFULL, iPrtErrID);

		  if (retVal == IDRETRY) {
		      time = 0;
		      continue;
		  }else {
		      SetErrorMode(save);
		      return SP_USERABORT;
		  }
	      }
	  }
      }
  }

  SetErrorMode(save);

  if (chLeft)
      return SP_ERROR;
  else
      return cch;
}



void NEAR PASCAL lmemcpy(LPSTR lpDest, LPSTR lpSrc, WORD cnt)
{
	_asm {
		push	ds
		les     di,lpDest
		lds     si,lpSrc
		mov     cx,cnt
		cld
		repne   movsb
		pop	ds
	}
}


short NEAR PASCAL WriteFile(JCB FAR *lpJcb, PAGE FAR *lpPg, LPSTR lpStr, short n)
{
    short fn, tmp, i, j;
    LPSTR lpt;
    WORD save;

    tmp = 0;

    fn = lpPg->filenum;

    if (!lpPg->fileBuf.fFixedDisk || fn == SP_ERROR)
      {
        save = SetErrorMode(1);
        fn = SpoolOpenFile(lpJcb->psp, lpPg->fileBuf.szPathName, &lpPg->fileBuf, SP_REOPEN);
	SetErrorMode(save);

        if (fn == -1)
            return SP_ERROR;

	SpoolSetPortRaw(lpJcb->psp, fn);
        lpPg->filenum = fn;
        SpoolSeek(lpJcb->psp, fn, lpPg->spoolsize, 0);
      }

    if (lpJcb->type & JB_FILE_PORT)
      {
        while(n > 0)
	  {
            i = JCBBUF_LEN - lpJcb->chBuf;

            if (n <= i)
                i = n;
            lpt = lpJcb->buffer+lpJcb->chBuf;
            tmp += i;
            lpJcb->chBuf += i;
            n -= i;

            lmemcpy(lpt, lpStr, i);
	    lpStr += i;

            if (lpJcb->chBuf == JCBBUF_LEN)
	      {

		j = SendToFile(lpJcb, fn, lpJcb->buffer, JCBBUF_LEN);
		if (j < 0)
		  {
		    tmp = j;
		    break;
		  }
                lpJcb->chBuf = 0;
		lpPg->spoolsize += j;
	      }
	  }
      }
    else
      {
	if (!lpJcb->hDC || QueryAbort(lpJcb->hDC,0))
	  {
	    if (GlobalSize(HIWORD(lpJcb)) < sizeof (JCB))
	      {
		/* QueryAbort() yields to the spooler.	If the job gets
		 * aborted from the spooler (not the app) the pages will
		 * be freed and the jcb will be realloc'd smaller than
		 * the size of the structure.  Have to check this here
		 * or great pain occurs...
		 */
		tmp = SP_USERABORT;
		goto exit;
	      }
	    tmp += SpoolWrite(lpJcb->psp, fn, lpStr, n);
	    lpPg->spoolsize += tmp;
	  }
	else
	    tmp = SP_APPABORT;
      }

    if (!lpPg->fileBuf.fFixedDisk)
	SpoolClose(lpJcb->psp, fn);

exit:

    return(tmp);
}


void NEAR PASCAL FlushFile(JCB FAR *lpJcb)
{
    short fn;
    PAGE FAR *lpPg;
    HANDLE hPg;
    int i;
    WORD save;

    hPg = lpJcb->page[lpJcb->pagecnt];
    if (lpPg = (PAGE FAR * )GlobalLock(hPg)) {

        if (lpJcb->chBuf) {

	    fn = lpPg->filenum;

	    if (!lpPg->fileBuf.fFixedDisk || fn == SP_ERROR) {

	        save = SetErrorMode(1);
                fn = SpoolOpenFile(lpJcb->psp, lpPg->fileBuf.szPathName, &lpPg->fileBuf, SP_REOPEN);
		SetErrorMode(save);

                if (fn == -1)
                    return;

		SpoolSetPortRaw(lpJcb->psp, fn);
                lpPg->filenum = fn;
                SpoolSeek(lpJcb->psp, fn, lpPg->spoolsize, 0);
            }

            i = SendToFile(lpJcb, fn, lpJcb->buffer, lpJcb->chBuf);
	    if (i > 0)
                lpPg->spoolsize += i;

            lpJcb->chBuf = 0;
            if (!lpPg->fileBuf.fFixedDisk)
                SpoolClose(lpJcb->psp, fn);
        }
        GlobalUnlock(hPg);
    }
}


short API WriteDialog(HJCB hJCB, LPSTR str, short n)
{
    JCB FAR *jcb;
    PAGE FAR * page;
    HANDLE hPage;

    if (!IsValidJCB(hJCB))
        return hJCB;

    hJCB = JCBToH(hJCB);

    if (GlobalSize(hJCB) < sizeof(JCB))
        return SP_USERABORT;

    jcb = (JCB FAR *)GlobalLock(hJCB);

    /* output to a file, ignore dialog calls */

    if (jcb->type & JB_FILE_PORT)
    {
        FlushFile(jcb);
        n = 0;
        goto UNLOCKJCB;
    }

    if (jcb->type & JB_VALID_SPOOL)
    {
        register short temp;

        hPage = jcb->page[jcb->pagecnt];
        page = (PAGE FAR *)GlobalLock(hPage);
        if (page->dlgptr == page->maxdlg)
        {
            GlobalUnlock(hPage);
            if (!GlobalReAlloc(hPage, (long)(page->maxdlg * sizeof(DIALOGMARK) + sizeof(PAGE)),GMEM_MOVEABLE))
            {
                n = SP_OUTOFMEMORY;
                goto UNLOCKJCB;
            }
            page = (PAGE FAR *)GlobalLock(hPage);
            page->maxdlg += SP_DLGINC;
        }
        if ((temp = WriteFile(jcb, page, str, n)) == n)
        {
            page->dialog[page->dlgptr].adr = (short)(page->spoolsize - n);
            page->dialog[page->dlgptr++].size = n;
        }
        GlobalUnlock(hPage);
        GlobalUnlock(hJCB);

        if (temp >= 0 && n != temp)
            temp = OutOfDiskHandler(hJCB, str, n, 1);
        return(temp);
    }

    if (jcb->type & JB_DIRECT_SPOOL)
	(*MsgBox)(0, str, jcb->jobName, MB_OK | MB_SYSTEMMODAL | MB_ICONEXCLAMATION);
    else
        FATALEXIT(jcb->type);
UNLOCKJCB:

    GlobalUnlock(hJCB);

    return(n);
}

/**********************************Public*Routine*****************************\
*  DeleteSpoolPage(HJCB hJCB)						     *
*   Removes the currently spooling page.				     *
*									     *
*  Return:  FALSE   if printing to a file or printing across the network     *
*	    TRUE    if spool page is deleted.				     *
*	    SP_ERROR							     *
*	    SP_USERABORT						     *
*  Histroy: LinS    6/27/91 Wrote it.					     *
\*****************************************************************************/

short API DeleteSpoolPage(HJCB hJCB)
{
    JCB FAR *jcb;
    short result = FALSE;
    HANDLE hPage;
    PAGE FAR * lpPage;

    if (!IsValidJCB(hJCB))
        return hJCB;

    hJCB = JCBToH(hJCB);

    if (GlobalSize(hJCB) < sizeof(JCB))
        return SP_USERABORT;

    jcb = (JCB FAR *)GlobalLock(hJCB);

    if (jcb->type & (JB_DIRECT_SPOOL | JB_NET_SPOOL))
        goto UNLOCKJCB;

    // clear spool data buffer, things which have not been written to disk yet
    jcb->chBuf = 0;

    // no page outstanding
    if (!(hPage = jcb->page[jcb->pagecnt]))
	{
	result = SP_ERROR;
	goto UNLOCKJCB;
	}

    lpPage = (PAGE FAR *)GlobalLock(hPage);

    // file port, need to back up pointer.
    // do not delete the page structure
    if (jcb->type & JB_FILE_PORT)
	{
	lpPage->spoolsize = jcb->iLastPage;

	// seek back to the beginning of the page
	SpoolSeek(jcb->psp, lpPage->filenum, lpPage->spoolsize, 0);

	GlobalUnlock(hPage);
	}
    else
	{
	if (lpPage->fileBuf.fFixedDisk)
	    SpoolClose(jcb->psp, lpPage->filenum);

	// delete that temporary file file
	DeletePathName(lpPage->fileBuf.szPathName);
	GlobalUnlock(hPage);
	GlobalFree(hPage);
	jcb->page[jcb->pagecnt] = 0;
	}

    result = TRUE;

UNLOCKJCB:

    GlobalUnlock(hJCB);

    return(result);
}

short API EndSpoolPage(HJCB hJCB)
{
    JCB FAR *jcb;
    short result = TRUE;
    HANDLE hPage;
    PAGE FAR * page;

    if (!IsValidJCB(hJCB))
        return hJCB;

    hJCB = JCBToH(hJCB);

    if (GlobalSize(hJCB) < sizeof(JCB))
        return SP_USERABORT;

    jcb = (JCB FAR *)GlobalLock(hJCB);

    if (jcb->type & JB_DIRECT_SPOOL)
        goto UNLOCKJCB;

    if (jcb->type & JB_FILE_PORT)
        goto UNLOCKJCB;

    FlushFile(jcb);

    if (!(hPage = jcb->page[jcb->pagecnt])) {
	result = SP_ERROR;
	goto UNLOCKJCB;
    }

    page = (PAGE FAR *)GlobalLock(hPage);
    if (page->fileBuf.fFixedDisk) {
        if (!(jcb->type & JB_FILE_PORT)) {
            SpoolClose(jcb->psp, page->filenum);
	    page->filenum = SP_ERROR;	// file no longer open
        }
    }

    jcb->size += page->spoolsize;
    GlobalUnlock(hPage);

    if (jcb->type & JB_VALID_SPOOL) {

        // we loaded in the spooler but the user closed it
        if (!hwndSpooler && !LoadSpooler()) {
            result = SP_ERROR;
            goto UNLOCKJCB;
        }

        jcb->pagecnt++;
        jcb->page[jcb->pagecnt] = 0;

        if (!(jcb->type & JB_NOTIFIED_SPOOLER)) {
	    if ((*SendMsg)(hwndSpooler, SP_NEWJOB, hJCB, (long)jcb->portnum) == SP_ERROR) {
                result = SP_ERROR;
                goto UNLOCKJCB;
            }
            jcb->type |= JB_NOTIFIED_SPOOLER;
        }


        if (hwndSpooler) {
	    DiskAvail = (*SendMsg)(hwndSpooler,  SP_QUERYDISKAVAIL, 0, 0L);
            // does nothing but wake up the spooler
	    (*PostMsg)(hwndSpooler, SP_QUERYDISKAVAIL, TRUE, 0L);
        }
    }

UNLOCKJCB:

    GlobalUnlock(hJCB);

    return(result);
}

short API CloseJob(HJCB hJCB)
{
    JCB FAR *jcb;
    HANDLE hPage;
    PAGE FAR *page;

    if (!IsValidJCB(hJCB))
        return hJCB;

    hJCB = JCBToH(hJCB);

    if (!(jcb = (JCB FAR *)GlobalLock(hJCB)))
        return SP_ERROR;

    /* job has been canceled from the spooler window */
    if (GlobalSize(hJCB) < sizeof(JCB))
    {
	GlobalUnlock(hJCB);
        GlobalFree(hJCB);
        return SP_USERABORT;
    }

    /* print directly to the printer without the spooler, close the port */
    if (jcb->type & JB_DIRECT_SPOOL)
	ClosePort((PORT *)jcb->page[1]);
    else if (jcb->type & JB_FILE_PORT)
      {
	// print directly to a file, free the OpenFile Struct

        hPage = jcb->page[jcb->pagecnt];

	if (hPage) {
            FlushFile(jcb);
	    page = (PAGE FAR *)GlobalLock(hPage);
	    if (jcb->type & JB_NET_SPOOL)
	        (*WNetClose)(page->filenum, NULL, NULL);
	    else
	        SpoolClose(jcb->psp, page->filenum);

	    // zero out the filenum to indicate file not open
	    page->filenum = SP_ERROR;

            GlobalUnlock(hPage);
            GlobalFree(hPage);
	    jcb->page[jcb->pagecnt] = 0;
	}
      }
    else
      {
        jcb->type |= JB_ENDDOC;
        if (hwndSpooler)
	  {
            GlobalUnlock(hJCB);
	    DiskAvail = (*SendMsg)(hwndSpooler, SP_QUERYDISKAVAIL, 0, 0L);

	    // wake up spooler in case it is waiting for ENDDOC
	    (*PostMsg)(hwndSpooler, SP_QUERYDISKAVAIL, TRUE, 0L);
	  }

	// don't free the JCB... let spooler access it...
	goto EndJobExit;
      }
    GlobalUnlock(hJCB);
    GlobalFree(hJCB);

EndJobExit:

    (*SendMsg)((HANDLE)-1,WM_TESTING,TEST_GDI,MAKELONG(TEST_END_DOC,hJCB));

    return(TRUE);
}

short API DeleteJob(HJCB hJCB, short flag)
{
    JCB FAR *jcb;
    HANDLE hPage;
    PAGE FAR * page;

    if (!IsValidJCB(hJCB))
        return hJCB;

    hJCB = JCBToH(hJCB);

    if (!(jcb = (JCB FAR *)GlobalLock(hJCB)))
        return SP_ERROR;

    /* this job has been terminated by the spooler */
    if (GlobalSize(hJCB) < sizeof(JCB)) {
	GlobalUnlock(hJCB);
        GlobalFree(hJCB);
        return TRUE;
    }

    /* close the printing port */
    if (jcb->type & JB_DIRECT_SPOOL) {
        ResetPort((PORT *)jcb->page[1]);
        ClosePort((PORT *)jcb->page[1]);
    }

    if (jcb->type & JB_FILE_PORT) {
	hPage = jcb->page[jcb->pagecnt];

	if (hPage) {
	    page = (PAGE FAR *)GlobalLock(hPage);

	    if (jcb->type & JB_NET_SPOOL)
	        (*WNetClose)(page->filenum, NULL, NULL);
	    else
		{
	        SpoolClose(jcb->psp, page->filenum);
		DeletePathname(page->fileBuf.szPathName);
		}

//	    page->filenum = SP_ERROR;

            GlobalUnlock(hPage);
	    GlobalFree(hPage);
//	    jcb->page[jcb->pagecnt] = 0;
	}
	GlobalUnlock(hJCB);
	GlobalFree(hJCB);
	return TRUE;
    }

    /* a new page has been started, need to close it up */
    jcb->type &= ~JB_VALID_SPOOL;

    if (jcb->page[jcb->pagecnt])
        EndSpoolPage(HToJCB(hJCB));

    if (jcb->type & JB_NOTIFIED_SPOOLER) {
        long l;

        jcb->type |= JB_ENDDOC;        // spooler has the job

        l = (long)jcb->portnum;
        GlobalUnlock(hJCB);
	(*SendMsg)(hwndSpooler, SP_DELETEJOB, hJCB, l);
    } else 
        FreeAll(hJCB, jcb);	// this will free hJCB

    return(TRUE);
}



DWORD NEAR PASCAL FileSize(LPSTR lpszFile, LPOFSTRUCT lpos)
{
    int fh;
    DWORD dw;

    fh = OpenFile(lpszFile, lpos, OF_READ);

    if (fh >= 0) {
    	dw = _llseek(fh, 0, 2);	// seek to end of file
	_lclose(fh);
        return dw;
    }
    return 0L;
}

//
// SpoolFile()
//
// in:
//	lpszPrinter	printer name to spool to "HP LaserJet IIP"
//	lpszPort	port, must be a local port (not redirected) "LPT1:"
//	lpszJobName	name of print job to appear in spooler
//			NAME_LEN (32) chars max
//	lpszFileName	fully qualified file to spool (raw printer data)
//
// returns:
//	< 0		SP_ error code
//	hJCB		(not an HJCB!) this is the global handle
//			passed to the spooler
//

HANDLE API SpoolFile(LPSTR lpszPrinter, LPSTR lpszPort, LPSTR lpszJobName, LPSTR lpszFile)
{
    JCB FAR *jcb;
    PAGE FAR * page;
    HANDLE hPage, hJCB;
    short pnum;
    char szPortNoColon[BUF_SIZE];

    // if we haven't inited

    if (!bSpoolInited) {
        bSpoolInited++;
        maxprinter = SetupPortTable(TRUE);
    }

    if (maxprinter == SP_ERROR)
        return SP_ERROR;

    // we loaded in the spooler but the user closed it
    if (!hwndSpooler && !LoadSpooler()) {
        return SP_ERROR;
    }

    // get the port number

    copy_port_name(lpszPort, szPortNoColon);
    pnum = FindPort(GDIFindAtom(szPortNoColon), GDIFindAtom(lpszPrinter));

    if (pnum == SP_ERROR)
    	return SP_ERROR;

    hJCB = GlobalAlloc(GMEM_BELOW_SHARE | GHND, sizeof(JCB));
    if (!hJCB)
        return SP_OUTOFMEMORY;

    hPage = GlobalAlloc(GHND, sizeof(PAGE));
    if (!hPage) {
        GlobalUnlock(hJCB);
        GlobalFree(hJCB);
        return SP_OUTOFMEMORY;
    }

    page = (PAGE FAR *)GlobalLock(hPage);
    jcb = (JCB FAR *)GlobalLock(hJCB);
    jcb->psp     = 0;
    jcb->chBuf   = 0;
    jcb->hDC     = 0;
    jcb->pagecnt = 1;
    jcb->page[1] = jcb->page[2] = 0;
    jcb->maxpage = MAXPAGE;
    jcb->portnum = pnum;
    lstrncpy(jcb->jobName, lpszJobName, sizeof(jcb->jobName));

    page->dlgptr      = 1;
    page->maxdlg      = SP_DLGINIT;
    page->dialog->adr = 0;
    page->filenum     = SP_ERROR;

    jcb->size = page->spoolsize = FileSize(lpszFile, &page->fileBuf);
    jcb->page[0] = hPage;

    // check the lpszFile to see if it is a net port, if so
    // set some bits so prinman uses DOS writes?

    jcb->type = JB_ENDDOC;	// so the spooler will start printing

    GlobalUnlock(hJCB);
    GlobalUnlock(hPage);

    if ((*SendMsg)(hwndSpooler, SP_NEWJOB, hJCB, (long)pnum) == SP_ERROR) {
    	GlobalFree(hJCB);
        return SP_ERROR;
    }

    return hJCB;
}


void NEAR PASCAL FreeAll(HANDLE hJCB, JCB FAR *jcb)
{
    short i;
    short hPage;
    PAGE FAR *page;

    for (i = 0; i <= jcb->pagecnt; i++) {
        if (!(hPage = jcb->page[i]))
            continue;
        page = (PAGE FAR *)GlobalLock(hPage);
        DeletePathname(page->fileBuf.szPathName);
        GlobalUnlock(hPage);
        GlobalFree(hPage);
//	jcb->page[i] = 0;
    }
    GlobalUnlock(hJCB);
    GlobalFree(hJCB);
}


char API GetSpoolTempDrive()
{
    char buf[MAX_PROFILE];
    short i;

    if (!TempDrive) {
	if (GetProfileString(szDevices, szTemp, szNil, buf, sizeof(buf))) {
            for (i = 0; buf[i] == ' '; i++);
            TempDrive = buf[i];
	} else
	    TempDrive = GetTempDrive(0);
    }

    return(TempDrive);
}

// looks for a port and printer name pair in the port list.
// if the exact combo is not found the port alone is used.
//
// returns:
//	index into the printer/port list
//	SP_ERROR if not found
//

short FAR PASCAL FindPort(short pnum, short printername)
{
    register short i;

    if (!pnum)
        return SP_ERROR;	// null atom

    // try match on port and printer name

    for (i = 0; i < MAXPORTLIST; i++) {
        if (ports[i].pnum == pnum && ports[i].printeratom == printername)
            return i;
    }

    // that failed, try port name alone

    for (i = 0; i < MAXPORTLIST; i++) {
        if (ports[i].pnum == pnum)
            return i;
    }

    return SP_ERROR;
}


/*
 *	Special Spooler and Control Panel entry point
 */

LONG API GetSpoolJob(short id, long lparam)
{
    switch(id) {
        case SP_LISTEDPORTCNT:
            return maxprinter;

        case SP_CONNECTEDPORTCNT:
            if (!bSpoolInited) {
	    	bSpoolInited++;
                maxprinter = SetupPortTable(TRUE);
	    }
            return maxprinter;

	// spooler wants the Port,Printer Name list
	// convert our atoms into strings and return them to
	// the spooler

        case SP_PRINTERNAME:
            FindPrinterNames((LPSTR)lparam);
            break;

	// this is where the spooler registers and unregisters himself

        case SP_REGISTER:
	    hwndSpooler = LWORD(lparam);
            if (!hwndSpooler)
                DiskAvail = 0;
	    return fCloseSpooler;

        case SP_DISKFREED:
            DiskAvail = lparam;
            break;

        case SP_INIT:
	    maxprinter = SetupPortTable(TRUE);
	    break;

	case SP_TXTIMEOUT:
	    return ports[(WORD)lparam].txtimeout;

	case SP_DNSTIMEOUT:
	    return ports[(WORD)lparam].dnstimeout;

	// control panel and spooler call in here to force us to reread 
	// our variables and port table on the next print job

	case CP_REINIT:
	    bSpoolInited = FALSE;
	    break;

	// returns TRUE if spooler can be turned on or off

	case CP_CHECKSPOOLER:
	    return !hwndSpooler;   	// if spooler is running, no

	// this is where control panel turns on/off the TT only state

	case CP_SET_TT_ONLY:
		if (lparam)
			wRasterizerEnabled |= USE_TT_ONLY;
		else
			wRasterizerEnabled &= ~USE_TT_ONLY;
		break;
    }
    return 0L;
}


BOOL API QueryJob(HJCB hJCB, int id)
{
    HANDLE h;

    switch(id) {
    case SP_QUERYVALIDJOB:
    	h = hJCB;
        hJCB = JCBToH(hJCB);
        return IsValidJCB(h) && GlobalSize(hJCB) >= sizeof(JCB);

    case SP_QUERYDISKAVAIL:
        return (DiskAvail ? TRUE : FALSE);
    }
    return FALSE;
}


/* The destination buffer is assumed to have room for n chars
 * Note that we don't account for n <= 0
 */
void NEAR PASCAL lstrncpy(LPSTR dst, LPSTR src, int n)
{
    while (--n > 0)
      {
#ifdef DBCS
	if (IsDBCSLeadByte(*src))
	  {
	    *dst++ = *src++;
	    --n;
	  }
#endif
	if (!(*dst++ = *src++))
	    return;
      }

#ifdef DBCS
    /* n < 0 implies we ended on a lead byte.  Notice we still don't overflow
     * the buffer.
     */
    if (n < 0)
	dst -= 2;
#endif
    *dst = '\0';
}

HWND NEAR PASCAL LoadSpooler()
{
    char szFPSpooler[256];      // Full path to spooler.

    if (!bUseSpooler)
        return 0;

    // No spooler running, we'd better start one...
    if (!GetModuleHandle(szSpooler)) {
	fCloseSpooler = 1;
        GetWindowsDirectory(szFPSpooler, sizeof(szFPSpooler));
        if (lstrlen(szFPSpooler) > 3)
	    lstrcat(szFPSpooler, "\\");
        lstrcat(szFPSpooler, szSpooler);
         
 	if (WinExec(szFPSpooler, SW_SHOWMINNOACTIVE) < 32) {
            // Can't find spooler in windows dir, try system.
            GetSystemDirectory(szFPSpooler, sizeof(szFPSpooler));
            if (lstrlen(szFPSpooler) > 3)
            lstrcat(szFPSpooler, "\\");
            lstrcat(szFPSpooler, szSpooler);
         
            // If this one fails then just give up...
            WinExec(szFPSpooler, SW_SHOWMINNOACTIVE);
        }
        fCloseSpooler = 1;
    }
    // the spooler registers his hWnd by calling back into
    // GetSpoolJob().  so hwndSpooler will be set here if he made it in

    return hwndSpooler;
}

