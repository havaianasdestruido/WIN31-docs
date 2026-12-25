/*
**  Copyright (c) 1991 Microsoft Corporation
*/
//===========================================================================
// FILE                         qpdll.h
//
// MODULE                       Print Manager / Queue Processor interface
//
// PURPOSE                      This file declares the interface between
//                              the Windows Print Manager and queue processors
//
// DESCRIBED IN                 Jumbo Queue Processor Interface Spec
//
// EXTERNAL INTERFACES          n/a
//
// INTERNAL INTERFACES          n/a
//
// MNEMONICS                    n/a
//
// HISTORY  ??/??/91 v-benb     (Mike DeLaurentis, ElseWare) created
//          12/25/91 steveflu   various changes, reformatted
//
//===========================================================================

//
// ERROR VALUES
//
// Error constants associated with writing to a port.
//

#define PM_PORT_READY           0
#define PM_PORT_GENERROR        1
#define PM_PORT_BUSY            2
#define PM_PORT_PAUSED          3


/*
** PMQP_VERS
**
** Version number of print manager/queue processor interface.
*/

#define PMQP_VERS               0x0023




/*
** Messages the queue processor (QP) may send to the print manager (PM).
**
** WMSP_QPUPDATE - Update the display with the status message.
**        wParam - Index to print manager server number.
**        lParam - low word: atom for string to be displayed or zero
**                 if a generic string should be used, high word: 0.
**
** WMSP_QPPOSTUPD - Set the time to the next update call to the queue
**                 processor.  This overrides the print manager's default
**                 10 second period.  The print manager may ignore the
**                 message if this device is not currently being displayed.
**        wParam - Index to print manager server number.
**        lParam - The timer ticks to the next call are in the low word,
**                 a value of 0 means call immediately and a value of -1
**                 means use the default delay.  The max tick count is
**                 32768.  A zero in the high word means the print manager
**                 should return to its default delay period after one call.
**                 A one in the high word means the print manager should
**                 use the new delay period until another WMSP_QPPOSTUPD
**                 message is sent.
*/

#ifndef NOWINMESSAGES
#define WMSP_QPUPDATE          (WM_USER+2)
#define WMSP_QPPOSTUPD         (WM_USER+3)
#endif


/*
** CALLBACK routines
**
** The action routine is passed from the print manager (PM) to the queue
** processor (QP) during its init function.  The QP may call the action
** routine at any time before the print manager calls its QP_CLOSE function.
**
** These routines are provided by the print manager to the QP.  The QP
** should use the fn_iPMAction() macro.
**
**
** PM_CONNECT - Open a communications port for printing.
**
** wParam -> The server index number passed to the queue processor during
**           its QP_INIT function.
** lParam -> Far pointer to PMCONNECTDATA struct.
** return <- The function returns a non zero handle to the print manager's
**           port data structure if succesful, or zero if the port could not
**           be opened.  It also fills the wErr word of PMCONNECTDATA with
**           a PM_PORT_* status constant.
**
**
** PM_READ - Attempt to read data from the port.
**
** wParam -> The server index number passed to the queue processor during
**           its QP_INIT function.
** lParam -> Far pointer to PMRWDATA struct.
** return <- The function returns the number of bytes read, and fills in
**           the wErr word in PMRWDATA with a PM_PORT_* status constant.
**
**
** PM_WRITE - Attempt to write data to the port.
**
** wParam -> The server index number passed to the queue processor during
**           its QP_INIT function.
** lParam -> Far pointer to PMRWDATA struct.
** return <- The function returns the number of bytes written, and fills in
**           the wErr word in PMRWDATA with a PM_PORT_* status constant.
**
**
** PM_FLUSH - Empty the current output port without transmitting it to
**           the device.
**
** wParam -> The server index number passed to the queue processor during
**           its QP_INIT function.
** lParam -> A far pointer to the handle to the PM port data.
** return <- Zero.
**
**
** PM_DISCONNECT - Transmit any queued up data to the port and close it.
**
** wParam -> The server index number passed to the queue processor during
**           its QP_INIT function.
** lParam -> A far pointer to the handle to the PM port data, which becomes
**           invalid after this call.
** return <- Zero.
*/

/*
** iPMAction - The action routine the queue processor calls, its behavior
** depends upon the action value, as described above.
*/

extern int FAR PASCAL iPMAction(WORD wAction, WORD wParam, LPVOID lParam);

typedef int (FAR PASCAL *PMACTION)(WORD wAction, WORD wParam, LPVOID lParam);

#define fn_iPMAction(lpfnPMAction, wAction, wParam, lParam) \
                    ((*(PMACTION)(lpfnPMAction))((wAction),(wParam),(lParam)))


/*
** Action numbers.
*/

#define PM_CONNECT          1
#define PM_READ             2 
#define PM_WRITE            3
#define PM_FLUSH            4
#define PM_DISCONNECT       6

/*
** Parameter data for individual action routines.
*/

typedef struct _PMCONNECTDATA
{
    WORD    wErr;           // RETURN error status word
    LPSTR   lpszPort;       // far pointer to port name
} PMCONNECTDATA, *PPMCONNECTDATA, FAR *LPPMCONNECTDATA;

typedef struct _PMRWDATA
{
    WORD    wErr;           // RETURN error status word
    HANDLE  hPMPort;        // handle to PM port data
    WORD    wLen;           // count/max size of bytes in the buffer
    LPSTR   lpszBuf;        // far pointer to buffer
} PMRWDATA, *PPMRWDATA, FAR *LPPMRWDATA;


/*
** QUEUE PROCESSOR interface
**
** These are the declarations for the services provided by the queue
** processor (QP) to the Print Manager (PM).
**
**
** QP_INIT - Initialize the queue processor.
**
** wParam -> Version number of interface expected, should equal PMQP_VERS.
** lParam -> Far pointer to QPINITDATA struct.
** return <- The function returns a non zero handle to its internal port
**           data structure if successful, or zero if there was an error or
**           the specified printer/port combination is not supported.
**           If zero is returned, wErr in the QPINITDATA structure
**           will be set by the QP.
**
**
** QP_BEGINJOB - Start a new print job.
**
** wParam -> The handle to the port data returned from QP_INIT.
** lParam -> Far pointer to QPBEGINDATA struct.
** return <- The function returns a non-zero handle to its internal per-job
**           data, or zero if the job could not be started in which
**           case, the wErr field of the QPBEGINDATA structure will be set.
**
**
** QP_WRITE - Write data to the queue processor.
**
** wParam -> The handle to the job data returned from QP_BEGINJOB.
** lParam -> Far pointer to QPWRITEDATA struct.
** return <- The function returns the number of bytes or blocks consumed
**           and fills in the wErr word of the QPWRITEDATA struct with
**           the PM_PORT_* device status constant.
**
**
** QP_ENDJOB - End the print job, the PM has no more data for this job.
**
** wParam -> The handle to the job data returned from QP_BEGINJOB, which
**           becomes invalid after this call.
** lParam -> Zero.
** return <- One if job closed, zero if the QP wants the PM to keep calling
**           this function because it's not ready to accept another job.
**           Note if the QP is just waiting for a page to clear the printer
**           or something, it would be smart to return 1 and start receiving
**           data for the next job. If there is no next job, the QP will
**           get a chance to fail on the QP_CLOSE call.
**
**
** QP_ABORTJOB - Terminate the print job immediately, flush all buffers.
**
** wParam -> The handle to the job data returned from QP_BEGINJOB, which
**           becomes invalid after this call.
** lParam -> Zero.
** return <- Zero.
**
**
** QP_CONFIGURE - Instruct the queue processor to pull up its configuration
**           dialog as the user has selected 'Queue Processor' from the
**           Print Manager's Options menu.
**
** wParam -> The handle to the port data returned from QP_INIT.
** lParam -> Far pointer to QPCONFIGDATA struct.
** return <- Zero.
**
**
** QP_IDLE - Gives the QP a chance to run when there are no jobs
**          in the queue. The QP should send a WMSP_QPUPDATE message
**          to the print manager with the current printer status.
**          (The QP may send an update message at any time, independent
**          of when and how often the print manager calls this function).
**
** wParam -> The handle to the port data returned from QP_INIT.
** lParam -> Zero.
** return <- Zero.
**
**
** QP_CLOSE - End communications with the queue processor.
**
** wParam -> The handle to the port data returned from QP_INIT, which
**           becomes invalid if this call succeeds.
** lParam -> Zero means 'soft close,' i.e., fail if there still is data.
**           Non-zero means close regardless of state.
** return <- The function returns non-zero if it is okay to close, or zero
**           if the queue processor is still working.
*/

/*
** iQPAction - The action routine the print manager calls, its behavior
** depends upon the action value, as described above.
*/

extern int FAR PASCAL iQPAction(WORD wAction, WORD wParam, LPVOID lParam);

typedef int (FAR PASCAL *QPACTION)(WORD wAction, WORD wParam, LPVOID lParam);

#define fn_iQPAction(lpfnQPAction, wAction, wParam, lParam) \
                    ((*(QPACTION)(lpfnQPAction))((wAction),(wParam),(lParam)) )


/*
** Ordinal for loading proc address from QP dll.
*/

#define ID_FN_QPACTION      100


/*
** Action numbers.
*/

#define QP_INIT             1
#define QP_BEGINJOB         2
#define QP_WRITE            3
#define QP_ENDJOB           4
#define QP_ABORTJOB         5
#define QP_CONFIGURE        6
#define QP_IDLE             7
#define QP_CLOSE            8


/*
** Parameter data for individual action routines.
*/

typedef struct _QPINITDATA
{
    WORD        wIndServer;     // index to PM server associated with QP
    HWND        hwndPMWindow;   // window QP should post to and use as parent
    PMACTION    fnPMAction;     // print manager action proc
    LPSTR       lpszPrinter;    // far pointer to printer name
    LPSTR       lpszPort;       // far pointer to port name
    WORD        wErr;           // If QP_INIT returns zero, shows reason
} QPINITDATA, *PQPINITDATA, FAR *LPQPINITDATA;

typedef struct _QPBEGINDATA
{
    WORD        wErr;           // RETURN error status word
    WORD        wFlags;         // info flags for queue processor
} QPBEGINDATA, *PQPBEGINDATA, FAR *LPQPBEGINDATA;

typedef struct _QPCONFIGDATA
{
    HWND        hWnd;           // handle window to use as parent window
    WORD        wReserved;      // reserved
} QPCONFIGDATA, *PQPCONFIGDATA, FAR *LPQPCONFIGDATA;

typedef struct _QPWRITEDATA
{
    WORD        wErr;           // RETURN error status word
    WORD        wCount;         // count of bytes or blocks (depends on wFlags)
    LPVOID      lpData;         // far pointer to buffer or array of QPSCATTERDATAs
    WORD        wFlags;         // flags word
    WORD        wReserved;      // reserved
} QPWRITEDATA, *PQPWRITEDATA, FAR *LPQPWRITEDATA;

typedef struct _QPSCATTERDATA
{
    WORD        wReserved;
    WORD        wLen;           // Number of bytes pointed to by lpBytes
    LPBYTE      lpBytes;        // pointer to the data to be written
} QPSCATTERDATA, *PQPSCATTERDATA, FAR *LPQPSCATTERDATA;


/*
** Constants for wFlags and wErr
*/

// wErr in QPINITDATA

#define QP_INITERR_WRONGVERSION     0x0001  // wParam doesn't match PMQP_VERS
#define QP_INITERR_DRVNOTSUPPORTED  0x0002  // QP doesn't support printer driver/port
#define QP_INITERR_INITFAILED       0x0003  // general initialization failure


// wFlags in QPBEGINDATA

#define QP_BEGINDATA_NOHURRY    0x0001
/* If set, QP is being called from a task that doesn't care how long
** things take (within reason), like a printer driver when spooling is
** disabled.
** If not set, QP is being called from spooler which wants QP to always
** return as quickly as possible.
*/                                    


// wFlags in QPWRITEDATA

#define QP_WRITE_SCATTERED      0x0001
/* If not set, lpData points directly to wLen bytes of data.
** If set, lpData points to an array of wCount QPBLOCK structures.
*/                                    
