/* comm driver stuff */

#define IDS_LENGTH	    60

#define COMM_ERR_BIT        0x8000
#define BAUDRATE            0
#define PARITY              1
#define BYTESIZE            2
#define STOPBITS            3
#define REPEAT              4

#define SP_CANCEL   (-1)

#define IDS_NAME            0
#define IDS_NOPRINTER       1
#define IDS_MULTIPRINTER    2
#define IDS_TERMINATE       3
#define IDS_TERMALL         4
#define IDS_PAUSED          5
#define IDS_ACTIVE          6
#define IDS_ABOUT           7
#define IDS_TEMPFILE        8
#define IDS_MAXJOB          9
#define IDS_COMMERROR      11
#define IDS_OOP            12
#define IDS_DNS            13
#define IDS_CLASS	   14
#define IDS_TOOMANYPORTS   15
#define IDS_OUTOFDISK      16
// #define IDS_OUTOFMEMORY    17
#define IDS_NOSPOOLER      18
#define IDS_MERGE          19


#define COMM_OPEN          20
#define COMM_SETTING       21
#define COMM_HARDWARE      22
#define COMM_INVALIDPORT   23
#define IDS_RESOOM	   24
#define IDS_TXTIMEOUT	   25


#define IDS_SECTION	32
#define IDS_SPOOLER	33
#define IDS_PRIO	34
#define IDS_FILEPORT	35
#define IDS_NO		36
#define IDS_YES		37
#define IDS_PHIGH	38
#define IDS_PMEDIUM	39
#define IDS_PLOW	40

#define IDS_ALERT	50
#define IDS_ALERTALWAYS 51
#define IDS_ALERTFLASH	52
#define IDS_ALERTIGNORE	53
#define IDS_FIRSTALERT IDS_ALERTALWAYS

#define IDS_SERVERPAUSE 60
#define IDS_SERVEREOF 	61
#define IDS_SERVERTEXT	62
#define IDS_SERVERDIALOG 63
#define IDS_SERVERUNKNOWN 64
#define IDS_STATUS	65
#define IDS_PRINTING 	66
#define IDS_WAITINGJOBS	67
#define IDS_NOWAITING	68

#define IDS_PAUSEBTN	69
#define IDS_RESUMEBTN	70
#define IDS_ABORTBTN	71
#define IDS_TIMEFORMAT	73

#define IDS_SERVERSTALL 74

#define IDS_DISPSIZE	77
#define IDS_DISPTIME	78
#define IDS_SERVERWAITING 79

#define IDS_NETLOG	80
#define IDS_NETUPDATE	81
#define IDS_NETSPOOL	82
#define IDS_NETBITCH	83
#define IDS_SERVERNETERR 84

#define IDS_WINDOWS	96
#define IDS_DEVICES	97
#define IDS_PORTS	98
#define IDS_INTL	99

#define IDS_SERVERFMT	112
#define IDS_SIZEFMT1	113
#define IDS_SIZEFMT2	114
#define IDS_MDY		115
#define IDS_DMY		116
#define IDS_YMD		117
#define IDS_TIME24	118
#define IDS_TIME24A	119
#define IDS_TIME12	120
#define IDS_TIME12A	121
#define IDS_TIME12B	122
#define IDS_TIME12C	123

#define IDS_LOCALCOMMENT    128
#define IDS_LOCALPRINTING   129
#define IDS_LOCALWAITING    130
#define IDS_REMOTECOMMENT   131
#define IDS_REMOTESPOOLING  132
#define IDS_REMOTEWAITING   133
#define IDS_WINDOW   	    134
#define IDS_SWITCHWARN 	    135
#define IDS_WARN_SWITCH	    136

#define IDS_WHOLEQUEUEDELETED 137

#define IDS_NETQUEUEEMPTY   128+16

#define IDS_LISTTITLE	    256
#define IDS_LISTLINE	    257

#define IDS_PAUSEACCELCHAR  258
#define IDS_RESUMEACCELCHAR 259
#define IDS_ABORTACCELCHAR  260

#ifdef JUMBO
#define IDS_QPKEYPREFIX     261
#define IDS_ALERTQPINITFAIL 262
#define IDS_QPTERMALL       263
#endif

#define IDS_NETERROR	1024
#define NET_NOTSUPP	1025
#define NET_ERROR	1026
#define NET_MORE	1027
#define NET_POINTER	1028
#define NET_VALUE	1029
#define NET_PASSWORD	1030
#define NET_ACCESS	1031
#define NET_BUSY	1032
#define NET_WINDOWS	1033
#define NET_BADUSER	1034
#define NET_OOM 	1035
#define NET_NOTRUNNING	1036
#define NET_BADCANCEL	1037

#define NET_JOBID	IDS_NETERROR+0x40
#define NET_JNF 	IDS_NETERROR+0x41
#define NET_JNH 	IDS_NETERROR+0x42
#define NET_BADQ	IDS_NETERROR+0x43
#define NET_BFH 	IDS_NETERROR+0x44
#define NET_COPIES	IDS_NETERROR+0x45

#define IDS_REMOTEJOB	    2048
#define IDS_REMJOBSTATUS    2049
				    /* leave room for a bunch of
				     * ORDER DEPENDANT strings for statuses
				     */
#define IDS_QSTAT   IDS_REMOTEJOB+256

/* network dialog ids */
#define IDD_NETSPOOL	IDS_NETSPOOL
#define IDD_NETUPDATE	IDS_NETUPDATE
#define IDD_QUEUE	90
#define IDD_LIST	91
#define IDD_NETSETUP	92
#define IDD_HELP	93

#ifndef PRINT_ADMIN	/* these are shared if PRINT_ADMIN */
/* also used as button IDs */
#define ID_ABORT	4
#define ID_PAUSE	2
#define ID_RESUME	3
#define ID_EXPLAIN	5
#endif

#define IDB_PAUSE	100
#define IDB_PAUSECGA	100
#define IDB_PAUSEEGA	101
#define IDB_PAUSEVGA	102
#define IDB_PAUSE8514	103
#define IDB_PAUSEHUGE	104

#define IDB_PRINTING	200
#define IDB_PRINTCGA	200
#define IDB_PRINTEGA	201
#define IDB_PRINTVGA	202
#define IDB_PRINT8514	203
#define IDB_PRINTHUGE	204

/* accelerator IDs */
#define ID_UP		121
#define ID_DOWN		123
#define ID_HOME		125
#define ID_END		126
#define ID_MOVENEXT	127
#define ID_MOVEPREV	128
#define ID_SWAPUP	129
#define ID_SWAPDOWN	130

#define SP_ABOUT          999

/****************** get these out of the common file spool.h from \inc
    #define TXTIMEOUT           45000                milliseconds
    #define DNSTIMEOUT          15000               milliseconds
*********************************************/

#define O_RDONLY        0x0000
#define O_WRONLY        0x0001
#define O_RDWR          0x0002
#define O_APPEND        0x0008  /* writes done at eof */

#define O_CREAT         0x0100  /* create and open file */
#define O_TRUNC         0x0200  /* open with truncation */
#define O_EXCL          0x0400  /* exclusive open */


#define CONTEXT_KEYBOARD    0x001EL
#define CONTEXT_COMMANDS    0x0020L
#define CONTEXT_PROCEDURES  0x0021L
#define SZHELPFILE	    "PRINTMAN.HLP"

#define IDS_NOHELPTITLE     512
#define IDS_NOHELPMSG	    513

#define IDS_NOTITLE	    514
#define IDS_PARMFMT	    515
#define IDS_TITLEFMT	    516

#ifdef PRINT_ADMIN	/* define string IDs for net-mode code */

#define IDS_A_ONEJOB		(IDS_A_BASE+16)
#define IDS_A_NJOBS		(IDS_A_BASE+17)

#endif  /* PRINT_ADMIN */
