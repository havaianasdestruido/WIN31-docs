#define PRINT_ADMIN

#include "spoolids.h"
#include "winnet.h"


#ifdef PRINT_ADMIN

#include "spl_wnt.h"

#endif // PRINT_ADMIN


#define MAX_PROF_LEN	120	/* Max length of profile strings (INTL) */

#define BEEPFREQ    10		/* beep on every 10th flash */

#define SPOOL_LEN   2048	/* buffer spool files by this much */
#define DPCHDLG     2		/* "extra" buffer for dialog messages */

#define TIME_REPAINT	10000	/* repaint every ten seconds if printing */

#ifdef JUMBO
#define WMSP_QPUPDATE  (WM_USER+2)   /* status update message for QP */
#define WMSP_QPPOSTUPD (WM_USER+3)   /* status update message for QP */
#endif

#define CB_STATUS	80	// size of status return


#ifdef PRINT_ADMIN
/* Menu messages now defined in spl_wnt.h */
#else


/* NB If you alter any of these make sure you check spl_wnt.h too.


#define PRIORITY    10		/* menu uses 10, 11, 12, 13 */
#define ABOUT	    24
#define EXIT        25
#define PRINT_LOG   28
#define NETWORK     29
#define HELP_NDEX   30
#define HELP_HELP   31
#define HELP_SEARCH 32

#define PRT_SETUP   8001        // This is to match the stuff in control
#define NETWK_CONNECTIONS 8021  // panel which use this dlg.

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

#endif // PRINT_ADMIN

#define SPACCELS        200

/* debug only, of course */
#define INT3	999

#define CHAR_TRANS  8
#define INIT_TRANS  1000
#define MESSAGE_LEN 9

/* server.valid bit flags... */

#define SRV_VALID	0x01
#define SRV_JCBLOCKED	0x02
#define SRV_NETDEVICE	0x04	// not used...

#define BUFFERLENGTH    512

#define EOF     (-1)

#define MAXPORTLEN  80
#define DIALOG  0
#define TEXT    1

#define MAXTRY  8

#define CCHWININI 32

// these are the pause bits for the server->pause field
// if any of these are set the job is paused (stalled)

#define SP_USERPAUSE		0x01
#define SP_SYSTEMPAUSE		0x02
#define SP_ATTENTIONPAUSE	0x04
#define SP_QUEUESTALL		0x08
#define SP_PAUSE_SAMEPORT	0x10
#define SP_RMVJOB		(~(SP_SYSTEMPAUSE|SP_ATTENTIONPAUSE|SP_QUEUESTALL|SP_PAUSE_SAMEPORT))

#define SPP_RETRY ((SPPORT*)SP_RETRY)
#define SPP_CANCEL ((SPPORT*)SP_CANCEL)

#ifdef JUMBO
typedef struct _tagQPDATA
{
	HANDLE	hQPLib;		/* handle to queue processor DLL */
	HANDLE	hQPPort;	/* handle to QP port info */
	HANDLE	hQPJob;		/* handle to current QP print job */
	BOOL	bQPAbort;	/* TRUE if print job should be aborted */
	WORD	aQPMsg;		/* atom for printer status string */
	FARPROC	fnQPAction;	/* far pointer to QP action function */
} QPDATA, *PQPDATA;
#endif

#ifdef JUMBOBLOCKS
#define BLOCK_INACTIVE	0
#define BLOCK_TEST	1
#define BLOCK_GETCOUNT	2
#define BLOCK_ACTIVE	3

// public part of spblocks
#include "spblock.h"

typedef struct _tagBLOCKDATA {
	WORD wSize;		/* # bytes we need to collect */
	WORD wLeft;		/* # bytes left to collect */
	WORD wQPSent;		/* # bytes sent to the queue processor */
	WORD wBlockSize;	/* size in bytes of hBlockBuf */
	HANDLE hBlockBuf;	/* handle to big block buffer */
	union {
	    char szTmp[2];	/* temp buffer to collect block size */
	    WORD wTmp;
	} tmp;
} BLOCKDATA, *PBLOCKDATA;
#endif

#ifdef JUMBO
#define JUMBONEARFAR FAR
#define JUMBOPSTR LPSTR
#else
#define JUMBONEARFAR NEAR
#define JUMBOPSTR char *
#endif

typedef struct _port
{
	short type;
	short fn;
	DWORD retry;
	DWORD dnsTimeout;
	DWORD txTimeout;
} SPPORT;

typedef struct  server
{
        char    portname[NAME_LEN];
        char    printername[NAME_LEN];
	LONG	cchSent;
        short   pause;      /* server state */
        SPPORT *  portfn;
        short   type;	    /* DIALOG, TEXT, or EOF */
        short   valid;      /* printer has been removed from this port */
        HANDLE  hJCB;	    /* job handle */
        HANDLE  queue[MAXSPOOL];
        short   jobcnt;
        short   pg;         /* page number */
        short   dlgptr;     /* dialog index */
	long	pglen;		/* page length */
        short   bufstart;	/* start of valid output data */
        short   bufend;		/* end of valid output data */
	short   buflen;		/* length of data including dialogs */
	char	*buffer;	/* pointer to buffer */
	char	*remotename;	/* remote name (NULL if not redirected) */
	HANDLE	hRemoteJobs;	/* list of remote jobs */
	BOOL    bDupePort;	// if this port is a duplicate
#ifdef JUMBOBLOCKS
	short	nBlockFlag;	/* block state */
	BLOCKDATA block;	/* block data */
#endif
#ifdef JUMBO
	BOOL	bQPActive;	/* TRUE if QP is active */
	QPDATA	qpdata;		/* private data to QP */
#endif
	// char	printer_status[CB_STATUS];
}	SERVER;

typedef struct _remoteserver
    {
    WORD wStatus;
    WORD wJobCount;
    } REMOTESERVER, FAR * LPRS;

typedef struct _remotejob
    {
    WORD wJobid;
    WORD wStatus;
    WORD wPosition;
    DWORD dwSubmitted;
    DWORD dwSize;
    char szComment[32];
    } REMOTEJOB, FAR * LPRJ;


#ifdef PRINT_ADMIN

/*  MAXPATHLEN is the maximum length of a print queue name.

    MAXLINELEN is the maximum length of an admin-mode job line,
    containing a username, job comment, and document name, plus
    a few glue characters.

    NO_JOBS is the special job count that indicates an uncached queue.
*/
#define MAXPATHLEN	260
#define MAXLINELEN	(MAXPATHLEN + 48 + 48 + 4)
#define NO_JOBS		-1

#define SCREENSIZE	(MAXPORT * (MAXSPOOL+2))

#define LINE_JOB	0x2000
#define LINE_PORT	0x4000
#define LINE_REMOTE	0x8000
#define LINE_BLANK	0x0000
#define LINE_INDEX	0x1FFF

#endif


	/* structure stores intl settings for datetime format */
typedef struct _timeformat
    {
    short iDate;
    short iTime;
#ifdef DBCS
    char s1159[7];
    char s2359[7];
#else
    char s1159[4];
    char s2359[4];
#endif
    char sDate[4];
    char sTime[4];
    } TIMEFORMAT ;

typedef JCB FAR *FJCB;

BOOL FAR PASCAL StartWaitingJobs(SERVER *server);
BOOL FAR PASCAL AddSpoolJob(SERVER *server, HANDLE hJCB);
BOOL FAR PASCAL DeleteSpoolJob(SERVER *server, HANDLE hJCB);

short  NEAR PASCAL SpoolRead(PAGE FAR *, SERVER *, short);

BOOL   NEAR PASCAL GetMorePageData(SERVER *server);
short  JUMBONEARFAR PASCAL Output(register SERVER *server);

/*  Spooler task routines */

/*  routines to output to the port */
short NEAR PASCAL line_out(short, char *, short, short);
short NEAR PASCAL PostDialog(JCB FAR *, DIALOGMARK FAR *);

SPPORT * FAR PASCAL OpenPort(SERVER *, JCB FAR *);
void FAR PASCAL ResetPort(SPPORT *);
int JUMBONEARFAR PASCAL WritePort(SERVER *, SPPORT *, JUMBOPSTR, unsigned, short *);
void FAR PASCAL ClosePort(SPPORT *);

long FAR PASCAL SpoolerWndProc(HWND, unsigned, WORD, LONG);
int  FAR PASCAL SpoolerError(short, short, short, LPSTR);
BOOL FAR PASCAL About(HWND, unsigned, WORD, LONG);
extern void FAR PASCAL HandleOutOfMemory( void );
extern int  FAR PASCAL IsWinIni(short,short,LPSTR);
extern void FAR PASCAL SetWinIni(short,short,LPSTR);
extern BOOL FAR PASCAL MainInit(HANDLE,short);
extern void FAR PASCAL FreePort(short);
extern void FAR PASCAL TryAutoShutdown( void );
extern void FAR PASCAL GetWinIniSettings(void);
extern long FAR PASCAL CalcDiskAvail(void);
extern long FAR PASCAL GetFileTime(short);
extern long FAR PASCAL GetUnixTime(long);
extern void FAR PASCAL GetDateTimeFormat(TIMEFORMAT FAR *);
extern long FAR PASCAL multiply(short,short);
extern short FAR PASCAL divide(long,short);
extern short FAR PASCAL lpercent(long,long);
#ifndef PRINT_ADMIN
extern void FAR PASCAL memcpy(LPSTR,LPSTR,WORD);
#endif
extern void FAR PASCAL MakeScreen( void );
extern void FAR PASCAL InvalidateStatus( HWND );
extern void FAR PASCAL InvalidateAllJobs( HWND );
extern void FAR PASCAL InvalidateJob( HWND, short );
extern void FAR PASCAL NetError(HWND,WORD);

int FAR PASCAL atoi(PSTR);
int FAR PASCAL IsWinIni(short, short, LPSTR);
void FAR PASCAL SetCBTrans(void);
void FAR PASCAL UnwatchAllQueues(void);
void FAR PASCAL WatchAllQueues(void);
void FAR PASCAL SPHelp(HWND hwnd);

#ifdef WINBALL
void FAR PASCAL NotifyQueueStatusChange (LPSTR, LPSTR, WORD, WORD, HANDLE, BOOL);
void FAR PASCAL NotifyQueueError (SERVER *, WORD);
LONG FAR PASCAL QueryQueueData (WORD, LONG);
#endif


extern short maxline;
extern short maxport;
extern HWND   hWnd, hInst;
extern SERVER *servers[];
extern short ActiveJobs;
extern char OutOfMemString[256];
extern short fDisplay;			/* is display active */
extern short iAlertMode;
extern short wPrio;
extern FARPROC TimerProc;
extern short fSize,fTime;
extern short fDisplay;
extern short fNetwork;
extern BOOL fWatchNetQueues;
extern BOOL fWatchingQueues;
extern BOOL fCloseSpooler;

extern char OutOfMemString[];

extern TIMEFORMAT tf;
extern WORD wHelpMessage;
extern DWORD dwContext;
extern FARPROC lpfnNextHook;
extern char szHelpFile[];
extern BOOL bWarnSwitch;

extern char chAbort;
extern char chPause;
extern char chResume;
extern HANDLE	    hAccel;
extern BOOL fExiting;
extern HANDLE hcurNormal, hcurPoint;

extern LONG menuBits;
extern WORD menuId;
#ifdef JUMBO
extern short diskneeded;
extern short cbTrans;
extern short iPort;
extern WORD wUpdTicks;
extern BOOL bRetryAutoShutdown;
#endif
