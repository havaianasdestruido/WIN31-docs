#define WIN31
#include "windows.h"
#include "spool.h"
#include "spooler.h"
#include "testing.h"
#ifdef JUMBO
#include "spqp.h"
#endif


extern long near pascal ReadSystemClock( void );

#ifdef SWITCHBOX
BOOL bWarnSwitch = TRUE;
SERVER *lastserver = NULL;	// keep track of the last server accessed
#endif


// read the page data from the page files into the 
// server structure so it can be output
//
// returns:
//	FALSE	there is no more page data to get
//	TRUE	there is more page data, keep calling when needed


BOOL NEAR PASCAL GetMorePageData(SERVER *server)
{
    PAGE FAR *lpPage;
    HANDLE hPage;
    DIALOGMARK FAR *p;
    unsigned size;
    LPSTR pch1;
    LPSTR pch2;
    JCB FAR *jcb;
#ifdef JUMBO
    BOOL result = TRUE;
#else
    BOOL result;
#endif

    jcb = (JCB FAR *)GlobalLock(server->hJCB);

    // find a non-empty page, if one exists

    for (;;) {

        // if we have read all pages return

        if (server->pg >= jcb->pagecnt) {

	    // if all data has been queued up this job is done
	    if (jcb->type & JB_ENDDOC)
	    	result = FALSE;
	    else
	    	result = TRUE;	// more pages to be spooled

	    goto ExitNoPageUnlock;
	}

        hPage = jcb->page[server->pg];
        lpPage = (PAGE FAR *)GlobalLock(hPage);

	if (!lpPage) {

	    // this should never happen
	    _asm { int 3 };
#ifdef JUMBO
	    if (server->bQPActive)
		server->qpdata.bQPAbort = TRUE;
	    else
#endif
            ResetPort(server->portfn);
	    result = FALSE;
	    goto ExitNoPageUnlock;
        }

	// if there is still data in this page or there is still data
	// in the server buffer then we will continue doing output on
	// this page.  break out and start below with lpPage set

	if (lpPage->spoolsize || (server->buflen - server->bufstart))
		break;

	// we are done with this page, so now we free up all its resources

	if (lpPage->filenum != SP_ERROR)
            _lclose(lpPage->filenum);

	lpPage->filenum = SP_ERROR;

	// reset GDIs disk available variable... then delete the file
	// to free up the disk space

        GetSpoolJob(SP_DISKFREED, CalcDiskAvail());

        DeletePathname(lpPage->fileBuf.szPathName);
        jcb->page[server->pg] = 0;	// mark the page as done
	server->pg++;

        GlobalUnlock(hPage);
        GlobalFree(hPage);

	server->dlgptr = -1;
    }

    // lpPage now points to a page that needs to be output, hPage
    // needs to be unlocked when done

    /* open new page file */
    if (server->dlgptr <= 0) {

        lpPage->filenum = OpenFile(lpPage->fileBuf.szPathName, &lpPage->fileBuf, OF_REOPEN|OF_READWRITE|OF_PROMPT|OF_CANCEL);
	if (lpPage->filenum == -1)
		goto FileError;

        server->bufstart = server->buflen = 0;
        server->pglen    = 0;
        server->dlgptr   = 1;
#ifdef JUMBOBLOCKS
	if (server->pg == 0)
	    server->nBlockFlag = BLOCK_TEST;
#endif
    }

    p = lpPage->dialog + server->dlgptr;

    /* if the input buffer is empty, fill it */

    if (server->bufstart >= server->buflen) {

        if (lpPage->spoolsize < SPOOL_LEN)
    	    size = (short)lpPage->spoolsize;
        else
    	    size = SPOOL_LEN;


        if (_lread(lpPage->filenum, server->buffer, size) != size) {
FileError:
    	    server->type = EOF;
    	    SpoolerError(IDS_NAME, IDS_TEMPFILE, MB_ICONEXCLAMATION, 0);
	    result = FALSE;
	    goto Exit;
        }

        server->pglen     += size;
        lpPage->spoolsize -= size;	/* reduce remaining data */
        server->buflen    = size;	/* set buffer length */
        server->bufstart  = 0;		/* where buffer starts */
    }

    /* is a dialog mark starting inside this buffer */

    if ((server->dlgptr < lpPage->dlgptr) && (p->adr < (short)server->pglen))
    	server->bufend = server->buflen + p->adr - (short)server->pglen;
    else
    	server->bufend = server->buflen;

    if (server->bufstart == server->bufend) {

        server->type = DIALOG;
        server->dlgptr++;

/* IT IS ASSUMED THE STRING IS NOT LONGER THAN SPOOL_LEN/2 BYTES!!! */

    	/* copy the dialog string into the beginning of the buffer */
    	/* we have an extra bit of space "behind" the buffer so we
    	 * can add the zero terminator at the end of the string.
    	 */
        for (pch1 = server->buffer - DPCHDLG, 
    	     pch2 = server->buffer+server->bufstart;
    	     p->size && server->bufstart<server->buflen; 
    	     p->size--, server->bufstart++)
    	    *pch1++ = *pch2++;

        if (p->size) {
    	    /* exhausted the data, but don't have all the string. */
    	    if (lpPage->spoolsize < SPOOL_LEN/2)
    	        size = (short)lpPage->spoolsize;
    	    else
    	        size = SPOOL_LEN/2;

    	    if (_lread(lpPage->filenum, server->buffer + SPOOL_LEN/2, size) != size)
    	        goto FileError;

    	    lpPage->spoolsize -= size;
    	    server->pglen += size;
    	    server->buflen = SPOOL_LEN/2 + size;
    	    server->bufstart = SPOOL_LEN/2;

    	    for (pch2 = server->buffer + server->bufstart; p->size; p->size--, server->bufstart++)
    	        *pch1++ = *pch2++;
    	}
        *pch1=0;

    } else
        server->type = TEXT;

Exit:
    GlobalUnlock(hPage);

ExitNoPageUnlock:
    GlobalUnlock(server->hJCB);

    return result;
}

void NEAR PASCAL FreeAll(HANDLE hJCB)
{
        short i;
        short hPage;
        PAGE FAR *lpPage;
	JCB FAR *jcb;
	HANDLE hcur;

	hcur = SetCursor(LoadCursor(NULL,IDC_WAIT));
	ShowCursor(TRUE);

        jcb = (JCB FAR *)GlobalLock(hJCB);

	// look at all pages including one that may not be
	// complete (<= jcb->pagecnt) for the chance to free them

        for (i = 0; i <= jcb->pagecnt; i++) {

            if (!(hPage = jcb->page[i]))
                    continue;

            lpPage = (PAGE FAR *)GlobalLock(hPage);

	    if (lpPage->filenum != SP_ERROR)
	        _lclose(lpPage->filenum);

	    lpPage->filenum = SP_ERROR;
            DeletePathname(lpPage->fileBuf.szPathName);

            GlobalUnlock(hPage);
	    GlobalFree(hPage);

	    jcb->page[i] = NULL;
        }

        jcb->size = 0;
        GetSpoolJob(SP_DISKFREED, CalcDiskAvail());
        jcb->type |= JB_INVALIDDOC;
        GlobalUnlock(hJCB);

        /* don't free it if the app doesn't know it is deleted */
        if (jcb->type & JB_ENDDOC)
            GlobalFree(hJCB);
        else
            // realloc to smaller object, need not check */
	    // GDI will check for this and free it
	    GlobalReAlloc(hJCB, 10L, GMEM_SHARE);

	ShowCursor(FALSE);
	SetCursor(hcur);

}



#ifdef SWITCHBOX

void NEAR PASCAL WarnSwitchBox(SERVER *server)
{
	// check for switch box users.  if they are printing to a new
	// server (or printing the first time) we warn them to make sure
	// they have the switch setting set properly

	if (!lastserver)
		lastserver = server;

	if (bWarnSwitch && (lastserver != server) &&
	    !(server->pause & (SP_USERPAUSE | SP_PAUSE_SAMEPORT))) {

		lastserver = server;
		// tell them to switch the printer

	        server->pause |= SP_SYSTEMPAUSE;
		SpoolerError(IDS_NAME, IDS_SWITCHWARN, MB_OK | MB_SYSTEMMODAL | MB_ICONEXCLAMATION, server->printername);
	        server->pause &= ~SP_SYSTEMPAUSE;
	}

}
#endif

// this routine is called when jobs are added or removed
//
// this allows multiple queues with the same port.  this
// tries to alternate between ports (should work well for
// just 2 ports)
//
// check to see if there are any servers that have the same name
// if any exist with active print jobs we pause this new job
// it will be unpaused when any job on this port get freed
// after we remove a job from a queue we scan to make sure there
// aren't any other jobs in other queues that share the same port
// if we find one we wake it up

void NEAR PASCAL PauseResumeSamePort(SERVER *server, BOOL bAdd)
{
	int i;

	for (i = 0; i < MAXPORT; i++) {

		if (!servers[i] || servers[i] == server)
			continue;

		if (servers[i]->hJCB && !lstrcmpi(servers[i]->portname, server->portname)) {

			// servers[i] is on the same port and has
			// stuff to print (it may be paused)

			if (bAdd) {
				// if the other guy was paused by the user
				// or is waiting for this same port don't
				// pause this job, go ahead and print it

				if (!(servers[i]->pause & (SP_PAUSE_SAMEPORT | SP_USERPAUSE)))
					server->pause |= SP_PAUSE_SAMEPORT;
			} else {
				// startup the other job
				// and pause this one if we have
				// more jobs (alternate)
				servers[i]->pause &= ~SP_PAUSE_SAMEPORT;
				if (server->jobcnt && !(servers[i]->pause & SP_USERPAUSE)) {
#ifdef SWITCHBOX
					WarnSwitchBox(servers[i]);
#endif
					server->pause |= SP_PAUSE_SAMEPORT;
				}
			}
			break;
		}
	}
}


// this starts up jobs in the queue for this server
// returns:
// 	TRUE	a job was started
//	FALSE 	no jobs started

BOOL FAR PASCAL StartWaitingJobs(SERVER *server)
{
    JCB FAR *jcb;
    BOOL result;

    if (!server->jobcnt)	// no jobs waiting
    	return FALSE;

    if (server->hJCB)		// we already have a printing job
    	return FALSE;

    result = FALSE;

    // we wait till the job has completed spooling or if we are in
    // a low disk space situation before we start printing

    jcb = (JCB FAR *)GlobalLock(server->queue[0]);

    if (jcb->type & (JB_ENDDOC | JB_WAITFORDISK)) {

	if (!server->buffer) {
	    server->buffer = (PSTR)LocalAlloc(LPTR, SPOOL_LEN + DPCHDLG);
	    if (server->buffer)
	        server->buffer += DPCHDLG;
	}

	if (!server->buffer) {
            HandleOutOfMemory();
	} else {

    	    // we now will make this the current printing job

            server->hJCB = server->queue[0];
	    server->pg = 0;
	    server->bufstart = server->bufend = server->buflen = 0;
	    server->dlgptr = -1;
	    server->type = TEXT;

	    SendMessage(-1, WM_TESTING, TEST_PRINTMAN, MAKELONG(TEST_PRINTJOB_START, server->hJCB));

	    result = TRUE;
	}
    }
    GlobalUnlock(server->queue[0]);

    return result;
}



// this adds a job to the server queue.  if jobs need to be
// started up they will be
//
// in:
//	server			queue we are working on
//	hJCB			job to add
//
// returns:
//	TRUE	the job was started
//	FALSE	job not stated, too many jobs, etc.

BOOL FAR PASCAL AddSpoolJob(SERVER *server, HANDLE hJCB)
{
    JCB FAR *jcb;

    // unstall the queue so we report an error for each new job
    server->pause &= ~SP_QUEUESTALL;

    // too many jobs?

    if (server->jobcnt >= MAXSPOOL) {
        server->pause |= SP_SYSTEMPAUSE;
        SpoolerError(IDS_NAME, IDS_MAXJOB, MB_OK | MB_SYSTEMMODAL | MB_ICONEXCLAMATION, 0);
        server->pause &= ~SP_SYSTEMPAUSE;
        return FALSE;
    }

    server->queue[server->jobcnt++] = hJCB;

    // mark the time spooled
    jcb = (JCB FAR *)GlobalLock(hJCB);
    jcb->timeSpooled = ReadSystemClock();
    GlobalUnlock(hJCB);

    PauseResumeSamePort(server, TRUE);

#ifdef SWITCHBOX
    WarnSwitchBox(server);
#endif

    StartWaitingJobs(server);

    ActiveJobs++;
#ifdef JUMBO
    bRetryAutoShutdown = FALSE;
#endif

    SendMessage((HWND)-1, WM_SPOOLERSTATUS, 0, (DWORD)ActiveJobs);

    MakeScreen();

    return TRUE;
}


// this removes a job from the server queue.  if there are other
// jobs waiting they get started up

BOOL FAR PASCAL DeleteSpoolJob(SERVER *server, HANDLE hJCB)
{
    short job_num;

    /* find this job in the server queue */
    for (job_num = 0; job_num < server->jobcnt; job_num++)
        if (hJCB == server->queue[job_num])
    	    break;

    server->jobcnt--;

    // if the first job on the list this is also the currently
    // printing job.  so kill that one too

    if (!job_num) {
        server->hJCB = 0;	// this is the same as the first in the queu

        SendMessage(-1, WM_TESTING, TEST_PRINTMAN, MAKELONG(TEST_PRINTJOB_END,server->hJCB));
#ifdef JUMBOBLOCKS
	if (server->block.hBlockBuf) {
	    GlobalFree(server->block.hBlockBuf);
	    server->block.hBlockBuf = 0;
	    server->block.wBlockSize = 0;
	}
#endif
#ifdef JUMBO
	if (server->bQPActive)
	    vQPCloseJob(&server->qpdata);
	else
#endif
        if (server->portfn != SPP_RETRY && server->portfn != SPP_CANCEL) {
    	    ClosePort(server->portfn);
    	    server->portfn = SPP_RETRY;
        }
    }

    // move all other jobs up in the list

    while (job_num < server->jobcnt) {
    	server->queue[job_num] = server->queue[job_num + 1];
        job_num++;
    }

    PauseResumeSamePort(server, FALSE);

    FreeAll(hJCB);
    
    StartWaitingJobs(server);

    // free up the buffer if this was the last job

    if (!server->jobcnt && server->buffer) {
	LocalFree((HANDLE)server->buffer-DPCHDLG);
	server->buffer = 0;
    }

    ActiveJobs--;

    SendMessage((HWND)-1, WM_SPOOLERSTATUS, 0, (DWORD)ActiveJobs);

    if (ActiveJobs == 0) {
	SendMessage(-1, WM_TESTING, TEST_PRINTMAN, (LONG)TEST_QUEUE_EMPTY);
	TryAutoShutdown();
    }

    MakeScreen();

    return TRUE;
}



// this calcualtes how much disk space the spooler will give back
// when all the current printing jobs are done.
// 
// when GDI hits an out of disk situation it asks us how much
// disk we could give up and spins in a loop waiting for that
// to become available

long FAR PASCAL CalcDiskAvail()
{
    short i, j;
    DWORD diskavail, size;
    HANDLE hJCB;
    FJCB jcb;
    PAGE FAR *lpPage;
    WORD type;

    diskavail = 0;

    for (i = 0; i < MAXPORT; i++) {

	if (!servers[i])
	    continue;

	// skip paused queues (should we warn the user instead?)
	if (servers[i]->pause)
	    continue;

	// count all the space used by printing jobs

	if (hJCB = servers[i]->hJCB) {

	    // here is a printing job
	    // count up those pages that haven't yet been printed

	    jcb = (FJCB)GlobalLock(hJCB);

	    for (j = 0; j < jcb->pagecnt; j++) {
		if (!jcb->page[j])
		    continue;

		lpPage = (PAGE FAR *)GlobalLock(jcb->page[j]);
		diskavail += lpPage->spoolsize;
		GlobalUnlock(jcb->page[j]);
	    }

	    type = jcb->type;

	    GlobalUnlock(hJCB);

	    // if this job hasn't finished spooling, jobs after it can't
	    // print, so skip 'em

	    if (!(type & JB_ENDDOC))
		continue;
	}

	// count up space used in waiting jobs

	for (j = 1; j < servers[i]->jobcnt; j++) {

	    hJCB = servers[i]->queue[j];
	    jcb = (JCB FAR *)GlobalLock(hJCB);
	    type = jcb->type;
	    size = jcb->size;
	    GlobalUnlock(hJCB);

	    // they don't count if they haven't completed

	    if (!(type & JB_ENDDOC))
		break;

	    diskavail += jcb->size;
	}
    }
    return diskavail;
}
