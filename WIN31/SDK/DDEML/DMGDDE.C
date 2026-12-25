/****************************** Module Header ******************************\
* Module Name: DMGDDE.C
*
* This module contains functions used for interfacing with DDE structures
* and such.
*
* Created:  12/23/88    sanfords
*
* Copyright (c) 1988, 1989  Microsoft Corporation
\***************************************************************************/
#include "ddemlp.h"

/***************************** Private Function ****************************\
* timeout()
*
* This routine creates a timer for hwndTimeout.  It then runs a modal loop
* which will exit once the pai->wTimeoutStatus word indicates things are
* either done (TOS_DONE), aborted (TOS_ABORT), or the system is shutting
* down (TOS_SHUTDOWN).  A values of TOS_TICK is used to support timouts
* >64K in length.
*
* Returns fSuccess, ie TRUE if TOS_DONE was received. before TOS_ABORT.
*
* PUBDOC START
* Synchronous client transaction modal loops:
*
* During Synchronous transactions, a client application will enter a modal
* loop while waiting for the server to respond to the request.  If an
* application wishes to filter messages to the modal loop, it may do so
* by setting a message filter tied to MSGF_DDEMGR.  Applications should
* be aware however that the DDEMGR modal loop processes private messages
* in the WM_USER range, WM_DDE messages, and WM_TIMER messages with timer IDs
* using the TID_ constants defined in ddeml.h.
* These messages must not be filtered by an application!!!
*
* PUBDOC END
*
* History:
*   Created     sanfords    12/19/88
\***************************************************************************/
BOOL timeout(
PAPPINFO pai,
DWORD ulTimeout,
HWND hwndTimeout)
{
    MSG msg;
    PAPPINFO paiT;

    SEMENTER();
    /*
     * We check all instances in this task (thread) since we cannot let
     * one thread enter a modal loop two levels deep.
     */
    paiT = NULL;
    while (paiT = GetCurrentAppInfo(paiT)) {
        if (paiT->hwndTimer) {
            SETLASTERROR(pai, DMLERR_REENTRANCY);
            AssertF(FALSE, "Recursive timeout call");
            SEMLEAVE();
            return(FALSE);
        }
    }
    pai->hwndTimer = hwndTimeout;
    SEMLEAVE();

    if (!SetTimer(hwndTimeout, TID_TIMEOUT,
            ulTimeout > 0xffffL ? 0xffff : (WORD)ulTimeout, NULL)) {
        SETLASTERROR(pai, DMLERR_SYS_ERROR);
        return(FALSE);
    }


    if (ulTimeout < 0xffff0000) {
        ulTimeout += 0x00010000;
    }

    //
    // We use this instance-wide global variable to note timeouts so that
    // we don't need to rely on PostMessage() to work when faking timeouts.
    //

    do {

        ulTimeout -= 0x00010000;
        if (ulTimeout <= 0xffffL) {
            // the last timeout should be shorter than 0xffff
            SetTimer(hwndTimeout, TID_TIMEOUT, (WORD)ulTimeout, NULL);
        }
        pai->wTimeoutStatus = TOS_CLEAR;

        /*
         * stay in modal loop until a timeout happens.
         */

        while (pai->wTimeoutStatus == TOS_CLEAR) {

            GetMessage(&msg, (HWND)NULL, 0, 0);

            if (!CallMsgFilter(&msg, MSGF_DDEMGR))
                DispatchMessage(&msg);
        }

    } while (pai->wTimeoutStatus == TOS_TICK && HIWORD(ulTimeout));

    KillTimer(hwndTimeout, TID_TIMEOUT);

    //
    // remove any remaining timeout message in the queue.
    //

    while (PeekMessage(&msg, hwndTimeout, WM_TIMER, WM_TIMER, PM_NOYIELD | PM_REMOVE))
        ;

    SEMENTER();
    pai->hwndTimer = 0;
    SEMLEAVE();
    /*
     * post a callback check incase we blocked callbacks due to being
     * in a timeout.
     */
    if (!PostMessage(pai->hwndDmg, UM_CHECKCBQ, 0, (DWORD)(LPSTR)pai)) {
        SETLASTERROR(pai, DMLERR_SYS_ERROR);
    }
    return(TRUE);
}


/***************************** Private Function ****************************\
* Allocates global DDE memory and fills in first two words with fsStatus
* and wFmt.
*
* History:  created     6/15/90 rich gartland
\***************************************************************************/
HANDLE AllocDDESel(fsStatus, wFmt, cbData)
WORD fsStatus;
WORD wFmt;
DWORD cbData;
{
    HANDLE hMem = NULL;
    DDEDATA FAR * pMem;

    SEMENTER();

    if (!cbData)
        cbData++; // fixes GlobalAlloc bug where 0 size object allocation fails

    if ((hMem = GlobalAlloc(GMEM_DDESHARE, cbData))) {
        pMem = (DDEDATA FAR * )GlobalLock(hMem);
        *(WORD FAR * )pMem = fsStatus;
        pMem->cfFormat = wFmt;
        GlobalUnlock(hMem);
    }

    SEMLEAVE();
    return(hMem);
}


/***************************** Private Function ****************************\
* This routine institutes a callback directly if psi->fEnableCB is set
* and calls QReply to complete the transaction,
* otherwise it places the data into the queue for processing.
*
* Since hData may be freed by the app at any time once the callback is
* issued, we cannot depend on it being there for QReply.  Therefore we
* save all the pertinant data in the queue along with it.
*
* Returns fSuccess.
*
* History:
*   Created     9/12/89    Sanfords
\***************************************************************************/
BOOL MakeCallback(
PCOMMONINFO pci,
HCONV hConv,
HSZ hszTopic,
HSZ hszItem,
WORD wFmt,
WORD wType,
HDDEDATA hData,
DWORD dwData1,
DWORD dwData2,
WORD msg,
WORD fsStatus,
HWND hwndPartner,
HANDLE hMemFree)
{
    PCBLI pcbli;

    SEMENTER();

    pcbli = (PCBLI)NewLstItem(pci->pai->plstCB, ILST_LAST);
    if (pcbli == NULL) {
        SETLASTERROR(pci->pai, DMLERR_MEMORY_ERROR);
        SEMLEAVE();
        return(FALSE);
    }
    pcbli->hConv = hConv;
    pcbli->hszTopic = hszTopic;
    pcbli->hszItem = hszItem;
    pcbli->wFmt = wFmt;
    pcbli->wType = wType;
    pcbli->hData = hData;
    pcbli->dwData1 = dwData1;
    pcbli->dwData2 = dwData2;
    pcbli->msg = msg;
    pcbli->fsStatus = fsStatus;
    pcbli->hwndPartner = hwndPartner;
    pcbli->hMemFree = hMemFree;
    pcbli->pai = pci->pai;

    SEMLEAVE();

    if (!(pci->fs & ST_BLOCKED))
        if (!PostMessage(pci->pai->hwndDmg, UM_CHECKCBQ, 0, (DWORD)(LPSTR)pci->pai)) {
            SETLASTERROR(pci->pai, DMLERR_SYS_ERROR);
        }

    return(TRUE);
}


#define MAX_PMRETRIES 3


//
// This routine extends the size of the windows message queue by queueing
// up failed posts on the sender side.  This avoids the problems of full
// client queues and of windows behavior of giving DDE messages priority.
//
BOOL PostDdeMessage(
PCOMMONINFO pci,    // senders COMMONINFO
WORD msg,
HWND hwndFrom,      // == wParam
LONG lParam)
{
    PPMQI ppmqi;
    int cTries;
    HANDLE hTask;

    if (!IsWindow((HWND)pci->hConvPartner)) {
        return(FALSE);
    }

    if (pci->pPMQ && pci->pPMQ->cItems) {

        if (msg == WM_DDE_TERMINATE) {

            // blow off any posts waiting

            DestroyQ(pci->pPMQ);
            pci->pPMQ = NULL;

        } else {

            // add the latest post attempt

            ppmqi = (PPMQI)Addqi(pci->pPMQ);

            if (ppmqi == NULL) {
                SETLASTERROR(pci->pai, DMLERR_MEMORY_ERROR);
                return(FALSE);      // out of memory
            }

            ppmqi->msg = msg;
            ppmqi->lParam = lParam;
        }
    }

    if (pci->pPMQ == NULL || pci->pPMQ->cItems == 0) {

        // just post the given message - no queue involved.

        cTries = 0;
        hTask = GetWindowTask(hwndFrom);
        while (!PostMessage((HWND)pci->hConvPartner, msg, hwndFrom, lParam)) {
            if (!IsWindow((HWND)pci->hConvPartner)) {
                return(FALSE);
            }
            if (GetWindowTask((HWND)pci->hConvPartner) != hTask) {
                Yield();
            }
            if (cTries++ > MAX_PMRETRIES) {

                // give up on post attempt, put into queue, try later.

                if (pci->pPMQ == NULL) {
                    pci->pPMQ = CreateQ(sizeof(PMQI));
                }

                if (pci->pPMQ == NULL) {
                    SETLASTERROR(pci->pai, DMLERR_MEMORY_ERROR);
                    return(FALSE);
                }

                ppmqi = (PPMQI)Addqi(pci->pPMQ);

                if (ppmqi == NULL) {
                    SETLASTERROR(pci->pai, DMLERR_MEMORY_ERROR);
                    return(FALSE);      // out of memory
                }

                ppmqi->msg = msg;
                ppmqi->lParam = lParam;

                return(TRUE);
            }
        }
        return(TRUE);
    }


    // come here if the queue exists - empty it as far as we can.

    return(EmptyDDEPostQ(hwndFrom, pci));
}


//
// EmptyDDEPost
//
// This function checks the DDE post queue for the given conversation and
// emptys it as far as possible.  If it cannot empty its queue, it yields
// and posts a UM_EMPTYDDEPOSTQ message to the window associated with the
// conversation so this will be called again promptly.
//
BOOL EmptyDDEPostQ(
HWND hwndFrom,
PCOMMONINFO pci)
{
    PPMQI ppmqi;

    while (pci->pPMQ && pci->pPMQ->cItems) {
        ppmqi = (PPMQI)Findqi(pci->pPMQ, QID_OLDEST);
        while (!PostMessage((HWND)pci->hConvPartner, ppmqi->msg, hwndFrom,
                ppmqi->lParam)) {
            if (!IsWindow((HWND)pci->hConvPartner)) {
                DestroyQ(pci->pPMQ);
                pci->pPMQ = NULL;
                return(FALSE);
            }
            //
            // Hosed state - start a timer and wait awhile to retry posts.
            //
            SetTimer(hwndFrom, TID_EMPTYPOSTQ, 200, NULL);
            return(TRUE);       // can't post right now, try again later.
        }
        Deleteqi(pci->pPMQ, QID_OLDEST);
    }
    return(TRUE);
}

