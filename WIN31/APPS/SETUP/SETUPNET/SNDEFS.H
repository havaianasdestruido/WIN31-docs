/* Maximums beyond our control. */
#define	MAXPATHLEN			129	//128 Chars + NULL

/* Various WinBall enforced maximums */
#define	COMPNAMELEN			17	//16 Chars + NULL
#define	DOMAINNAMELEN		17	//16 Chars + NULL
#define	SRVCOMMENTLEN		41  //40 Chars + NULL

/* Buffer size, and other SETUP.INF related defines */
#define READ_BUFFER_SIZE		1024
#define MAX_INF_LINE_LEN		180		//From ..\WIN\WBTYPES.H
#define MAX_NUM_PROFS       	100     //From ..\win\WBTYPES.H
#define NUM_REDIR_COPY_FIELDS	1
#define REDIR_COPY_SECT			"winball.redir.copy"
#define NUM_SERVER_COPY_FIELDS	1
#define SERVER_COPY_SECT		"winball.server.copy"
#define NUM_REDIR_MOD_FIELDS	4
#define REDIR_MOD_SECT			"winball.redir.mods"
#define NUM_SERVER_MOD_FIELDS	4
#define SERVER_MOD_SECT			"winball.server.mods"

/* Strings.  BUGBUG: Make global pre-defined strings */

/* file names */
#define	SYS_INI				"SYSTEM.INI"
#define SETUP_INF			"SETUP.INF"

/* *.INI section names */
#define	VREDIR_SECT			"vredir"
#define	VSERVER_SECT		"fileserver"

/* *.INI Tag names */
#define COMPNAME_TAG		"computername"
#define NAME_TAG			"name"
#define DOMAINNAME_TAG		"domain"

/* Formatting strings for wsprintf() */
#define	ROOT_FILE_FMT			"%s%s"
#define ROOT_SUBDIR_FILE_FMT	"%s%s\\%s"

/* Bit masks and various defines for deciding what to install */
#define	SN_ADD_REDIR		0x0001
#define SN_NO_ADD_REDIR		0x0000
#define SN_ADD_TRANSPORT	0x0002
#define SN_NO_ADD_TRANSPORT	0x0000
#define	SN_ADD_SERVER		0x0004
#define SN_NO_ADD_SERVER	0x0000

/* Transport Types */
#define	SN_TXTYPE_NONE		0x0000
#define SN_TXTYPE_VNETBEUI	0x0001
#define SN_TXTYPE_RNETBEUI  0x0002
#define SN_TXTYPE_XNS       0x0003
#define SN_TXTYPE_XNSMONO   0x0004
#define SN_TXTYPE_UNKNOWN   0xFFFF
