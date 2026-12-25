
/*
 *	Windows/Network Interface
 *	Copyright (C) Microsoft 1989
 *
 *	Print Manager Administration APIs
 *	for later inclusion into WINNET.H once they settle down
 */


/*
    Codes for WNetPrintMgrSelNotify's "type" variable, indicating
    what's selected:  a queue, a job, or nothing.
*/

#define WNPMSEL_NOTHING	0
#define WNPMSEL_QUEUE	1
#define WNPMSEL_JOB	2

#define PRIORITY        10		/* menu uses 10, 11, 12, 13 */
#define ABOUT	       24
#define EXIT            25
#define PRINT_LOG       28
#define NETWORK         29
#define HELP_NDEX       30
#define HELP_HELP       31
#define HELP_SEARCH     32

#define PRT_SETUP       8001   // These have to match the stuff in control
#define NETWK_CONNECTIONS 8021  // panel

#define SHOW_TIME   51
#define SHOW_SIZE   52
#define SHOW_DETAIL 53
#define UPDATE      54
#define SHOW_LOCAL  55
#define SHOW_NET    56
#define SHOW_QUEUE  57
#define SHOW_OTHER  58

#define ALERT_ALWAYS	100
#define ALERT_FLASH	101
#define ALERT_IGNORE	102
#define WARN_SWITCH	103

#ifdef JUMBO
#define IDM_QP_SETUP 104

// WM_USER+2 == WMSP_QPUPDATE reserved for JUMBO
// WM_USER+3 == WMSP_QPPOSTUPD reserved for JUMBO
#endif

#define PM_REFRESH	WM_USER + 100  // BUGBUG: Need to define proper manifest
#define PM_SELQUEUE	WM_USER + 101
#define PM_QUERYSEL	WM_USER + 102

typedef struct _wnpmsel {	/* structure returned by PM_QUERYSEL */
    WORD wJobID;
    char szQueueName [260];
} WNPMSEL, far *LPWNPMSEL;

#define IDM_NEW_PRINTER		200
#define IDM_NEW_SHARE		201
#define IDM_PROPERTIES		202
#define IDM_DELETE		203
#define IDM_DELETE_ALL		204
#define IDM_SET_FOCUS		205
#define IDM_FIND			206
#define IDM_CONFIRMATION		207
#define IDM_REFRESH_INTERVAL	208
#define IDM_REFRESH		209
#define IDM_ADMIN_MENUS    	210
#define IDM_STANDARD_MENUS    	211
#define IDM_CHANGE_MENUS    	212

#define SEP_COMMAND    		220  // Admin Menu Seperator ID

/*
 *	added JONN 2/26/91
 *	Print Manager Extensions
 */

typedef struct _queuestruct2
{
    WORD pq2Name;		/* offset to queue name */
    WORD pq2Comment;		/* offset to queue comment */
    WORD pq2Driver;		/* offset to driver name */
    WORD pq2Status;		/* status flags */
    WORD pq2Jobcount;		/* number of jobs in this queue */    

} QUEUESTRUCT2, FAR *LPQS2;

#define QNAME(buf,qs)	((LPSTR)(buf) + (qs).pq2Name)
#define QCOMMENT(buf,qs) ((LPSTR)(buf) + (qs).pq2Comment)
#define QDRIVER(buf,qs)	((LPSTR)(buf) + (qs).pq2Driver)

typedef struct _jobstruct2 {
	WORD	pj2Id;		// job ID
	WORD	pj2Username;	// name of owner (offset to string)
//	WORD	pj2Parms;
	WORD	pj2Position;	// 0-based position in queue
	WORD	pj2Status;	// status flags (WNPRJ_XXXXX)
	DWORD	pj2Submitted;	// date/time submitted
	DWORD	pj2Size;		// size of job in bytes
//	WORD	pj2Copies;
	WORD	pj2Comment;	// comment/app name (offset to string)
	WORD	pj2Document;	// document name (offset to string)
	WORD	pj2StatusText;	// verbose status (offset to string)
	WORD	pj2PrinterName;	// name of port job is printing on (offs to str)
} JOBSTRUCT2;

typedef JOBSTRUCT2 far * LPJOBSTRUCT2;

#define JOBNAME(buf,job)	((LPSTR)(buf) + (job).pj2Username)
#define JOBCOMMENT(buf,job)	((LPSTR)(buf) + (job).pj2Comment)
#define JOBDOCUMENT(buf,job)	((LPSTR)(buf) + (job).pj2Document)
#define JOBSTATUS(buf,job)	((LPSTR)(buf) + (job).pj2StatusText)
#define JOBPRINTER(buf,job)	((LPSTR)(buf) + (job).pj2PrinterName)

// new Print Manager Extensions APIs
extern void (far pascal * WNetPrintMgrSelNotify) (BYTE, LPQS2, LPQS2,
	LPJOBSTRUCT2, LPJOBSTRUCT2, LPWORD, LPSTR, WORD);
extern WORD (far pascal * WNetPrintMgrPrinterEnum) (LPSTR lpszQueueName,
	LPSTR lpBuffer, LPWORD pcbBuffer, LPWORD cAvail, WORD usLevel);
extern WORD (far pascal * WNetPrintMgrChangeMenus) (HWND, HANDLE FAR *,
			BOOL FAR *);
extern WORD (far pascal * WNetPrintMgrCommand) (HWND, WORD);
extern void (far pascal * WNetPrintMgrExiting) (void);
extern BOOL (far pascal * WNetPrintMgrExtHelp) (DWORD);
extern void (far pascal * WNetPrintMgrMoveJob) (HWND, LPSTR, WORD, int);

#define ORD_WNPM_CHANGEMENUS	130
#define ORD_WNPM_EXITING	131
#define ORD_WNPM_COMMAND	132
#define ORD_WNPM_MOVEJOB	133
#define ORD_WNPM_SELNOTIFY	134
#define ORD_WNPM_PRINTERENUM	135
#define ORD_WNPM_EXTHELP	136

#ifdef WINBALL

#define ORD_WNPM_STATUSCHG	137

#define WNNC_PRINTMGRNOTIFY	0x000C

extern void (far pascal * WNetPrintMgrStatusChange) (LPSTR lpszQueueName,
	LPSTR lpszPortName, WORD wQueueStatus, WORD cJobsLeft, HANDLE hJCB,
	BOOL fDeleted);

#define PM_QUERYQDATA		WM_USER + 104

typedef struct _PMQUEUE {
    WORD dchPortName;		/* offset to port name string */
    WORD dchPrinterName;	/* offset to printer name string */
    WORD dchRemoteName;		/* offset to remote name string */
    WORD cJobs;			/* count of jobs */
    WORD fwStatus;		/* queue status */
} PMQUEUE, FAR *LPPMQUEUE;

#define PMQPORTNAME(buf,queue)		((LPSTR)(buf) + (queue).dchPortName)
#define PMQPRINTERNAME(buf,queue)	((LPSTR)(buf) + (queue).dchPrinterName)
#define PMQREMOTENAME(buf,queue)	((LPSTR)(buf) + (queue).dchRemoteName)

typedef struct _PMJOB {
    DWORD dwTime;		/* date/time job was spooled */
    DWORD cbJob;		/* job size in bytes */
    WORD dchJobName;		/* offset to job name (doc name) string */
    HANDLE hJCB;		/* hJCB to refer to the job */
} PMJOB, FAR *LPPMJOB;

#define PMJOBNAME(buf,job)	((LPSTR)(buf) + (job).dchJobName)

#define ERROR_PATH_NOT_FOUND	3
#define ERROR_MORE_DATA		234
#define NERR_RedirectedPath	2117

#endif

// new values for WNetGetCaps()
#define WNNC_PRINTMGREXT		0x000B
// returns extensions version number, re: GetVersion(),
//   or 0 if not supported

#define WNPRS_CANPAUSE	0x0001
#define WNPRS_CANRESUME	0x0002
#define WNPRS_CANDELETE	0x0004
#define WNPRS_CANMOVE	0x0008

// help contexts, were previously in sphelp.h
#define IDH_HELPFIRST		5000
#define IDH_SYSMENU	(IDH_HELPFIRST + 2000)
#define IDH_MBFIRST	(IDH_HELPFIRST + 2001)
#define IDH_MBLAST	(IDH_HELPFIRST + 2099)
#define IDH_DLGFIRST	(IDH_HELPFIRST + 3000)


#define IDH_PRIORITY	(IDH_HELPFIRST + PRIORITY )
#define IDH_PRIORITY1 	(IDH_HELPFIRST + PRIORITY + 1)
#define IDH_PRIORITY2 	(IDH_HELPFIRST + PRIORITY + 2)
#define IDH_ABOUT	(IDH_HELPFIRST + ABOUT	)
#define IDH_EXIT 	(IDH_HELPFIRST + EXIT)
#define IDH_NETWORK 	(IDH_HELPFIRST + NETWORK)
#define IDH_HELP_NDEX 	(IDH_HELPFIRST + HELP_NDEX)
#define IDH_HELP_HELP 	(IDH_HELPFIRST + HELP_HELP)
#define IDH_HELP_SEARCH 	(IDH_HELPFIRST + HELP_SEARCH)
#define IDH_SHOW_TIME 	(IDH_HELPFIRST + SHOW_TIME)
#define IDH_SHOW_SIZE 	(IDH_HELPFIRST + SHOW_SIZE)
#define IDH_UPDATE 	(IDH_HELPFIRST + UPDATE)
#define IDH_SHOW_QUEUE 	(IDH_HELPFIRST + SHOW_QUEUE)
#define IDH_SHOW_OTHER 	(IDH_HELPFIRST + SHOW_OTHER)
#define IDH_ALERT_ALWAYS 	(IDH_HELPFIRST + ALERT_ALWAYS)
#define IDH_ALERT_FLASH 	(IDH_HELPFIRST + ALERT_FLASH)
#define IDH_ALERT_IGNORE 	(IDH_HELPFIRST + ALERT_IGNORE)


// was in spoolids.h

#define IDS_A_BASE	4096

#define IDS_A_PRINTCOMPL	(IDS_A_BASE+1)
#define IDS_A_INTERV		(IDS_A_BASE+2)
#define IDS_A_ERROR		(IDS_A_BASE+3)
#define IDS_A_DESTOFFLINE	(IDS_A_BASE+4)
#define IDS_A_DESTPAUSED	(IDS_A_BASE+5)
#define IDS_A_NOTIFY		(IDS_A_BASE+6)
#define IDS_A_NOPAPER		(IDS_A_BASE+7)
#define IDS_A_FORMCHG		(IDS_A_BASE+8)
#define IDS_A_CRTCHG		(IDS_A_BASE+9)
#define IDS_A_PENCHG		(IDS_A_BASE+10)

#define IDS_A_NOQUEUES		(IDS_A_BASE+11)
#define IDS_A_JOBQUEUED		(IDS_A_BASE+12)
#define IDS_A_JOBPAUSED		(IDS_A_BASE+13)
#define IDS_A_JOBSPOOLING	(IDS_A_BASE+14)
#define IDS_A_JOBPRINTING	(IDS_A_BASE+15)

/* also used as button IDs */
#define ID_ABORT	4
#define ID_PAUSE	2
#define ID_RESUME	3
#define ID_EXPLAIN	5
