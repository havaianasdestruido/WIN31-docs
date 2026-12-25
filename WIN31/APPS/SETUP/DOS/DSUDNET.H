

/* Following is a list of identifiler of Network type in integer */
#define  N_UNKNOWN_NET         	0
#define  N_MS_NET              	1
#define  N_NOVELL_NET          	2
#define  N_BANYAN_NET          	3
#define  N_PCLP_NET            	4
#define  N_LANMAN_BASIC        	5
#define  N_LANMAN_ENHANCED     	6
#define  N_LM_MSNET_BASIC      	7
#define  N_LM1X_ENHANCED       	8
#define  N_LANTASTIC_NET	9
#define  N_UBNET		10
#define  N_DEBUG		11
#define	 N_LANMAN11		12
#define	 N_MSNET11		13
#define	 N_3OPEN		14
#define	 N_3SHARE		15
#define	 N_IBMLAN		16

/*****************************************************************************/

/* Global Constant */
#define	EOL		'\0'
#define	MIN_BUF_SIZE	5000L
#define SEG_SIZE	0xff00L
#define	MAX_PATH_LEN	128
#define	FALSE		0
#define TRUE		1
#define	_A_FILE		_A_HIDDEN | _A_SYSTEM
#define	NO_MEMORY	-1
#define TCS_CTAB_COOKIE 0xF041
#define TCS_VER4_OFF	  -54
#define TCS_VER5_OFF	  36
#define DECNET_DNP        0x6E
#define DECNET_GETVEC     0x35

#ifdef WINBALL
#define IDNET_WINBALL   1               // index in NetType[] and NetDetect[]
#define NETWORK         "network"       // [386Enh] entry
#define WBVREDIR        "vredir.386"    // winball driver file
#define WBVSERVER       "vserver.386"   // winball driver file
#endif

/*****************************************************************************/

/*
 * Structure of Network name to be detected and the pointer to the detection
 * function
 */
typedef struct 
{
	char *szName;
	unsigned long (*pfnDetect)();
} KnownNet;

/* the redirector names and their existance in the current running system */
typedef struct 
{
	char szName[16];
	int  fExistance;
	int  fHimem; /* existance of the word "HIMEM :" in the redirector */
} RedirInfo;

/*****************************************************************************/

/* prototypes for all the detection functions */

unsigned long Detect3Com_3_Open 	(void);
unsigned long Detect3Com_3_Share 	(void);
unsigned long DetectLANtastic 		(void);
unsigned long DetectBanyan 		(void);
unsigned long DetectDOS_LAN_Requestor 	(void);
unsigned long DetectPC_LAN_Program 	(void);
unsigned long DetectLanMan 		(void);
unsigned long DetectMS_Network 		(void);
unsigned long DetectNovell_Netware 	(void);
unsigned long DetectDEC_Pathworks 	(void);
unsigned long DetectTCS_10Net 		(void);
#ifdef WINBALL
unsigned long DetectMS_Winball      (void);
#endif

/*****************************************************************************/

/* prototypes for all the utilities function */

int 	      IsUbnet(void);
int 	      IsIBMLan(void);
int 	      FindPath( char *szPathname );
int 	      ScanPath( char *szFullpath, char *szSubpath );
int 	      MultScanBuf( char far *Buf, char **apszText, unsigned uSize );
int 	      SearchRedir( int );
int 	      ScanHimemStr( int iRedir );
int 	      MultStrMatch( char *szPath, char **apszText );
unsigned      MaxStrLen( char **Strings );
unsigned long Bcd ( unsigned long lInput );
int 	      IFS_Present( void );
int           Find_3COM( void );
int           Find_3OPEN( void );
unsigned long TCSVersion( void );
int           IsLantistic( void );
int 	      ScanFile( int iFile, char **apszText, char far *Buf,
			unsigned BufSize );

/*****************************************************************************/

/* Function prototype for all of the assembly procedures */

extern int FindString( char far *Buf, char far *szString, unsigned usize );
extern int GetMS_Net_ID(unsigned long *MsVer);
extern int IFSFUNC_Present( void );
extern int banyan_chk(unsigned long *BanVer);
extern int Is10NetInstalled (void);
