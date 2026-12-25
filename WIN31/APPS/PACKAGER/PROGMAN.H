/****************************************************************************/
/*									    */
/*  PROGMAN.H - 							    */
/*									    */
/*	Include for the Windows Program Manager 			    */
/*									    */
/****************************************************************************/
 /* 
     WARNING!!
     The Mail Group is currently writing code that depends on the
     structures and constants used by the Packager. Please refrain
     from making unecessary changes to the structure of Package Objects,
     and coordinate any changes with the Mail Group. A future release
     of the Packager will incorporate the OLE "object handler" code being
     written by the Mail Group.
  */


/*--------------------------------------------------------------------------*/
/*									    */
/*  External Functions							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* PMDOS.ASM */
int   FAR PASCAL GetCurrentDrive(void);
BOOL  FAR PASCAL IsRemoteDrive(int);
BOOL  FAR PASCAL IsRemovableDrive(int);
int   FAR PASCAL DosDelete(LPSTR);
DWORD FAR PASCAL FileTime(HANDLE);

int   FAR PASCAL MyMessageBox(HWND hWnd, WORD idTitle, WORD idMessage, PSTR psz, WORD wStyle);
void  FAR PASCAL SpiffUp(PSTR szString, BOOL bStripParms);
HICON NEAR PASCAL ReextractItemIcon(LPSTR lpIconPath, LPWORD lpiIcon);

WORD  FAR PASCAL MyDialogBox(WORD idDialog, HWND hwndOwner, FARPROC lpfnDlg);

LONG  FAR PASCAL ChooserDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL BrowseDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);
LONG  FAR PASCAL IconDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam);

/*--------------------------------------------------------------------------*/
/*									    */
/*  Defines								    */
/*									    */
/*--------------------------------------------------------------------------*/

#define MAXMESSAGELEN		256	/* Length of MessageBox messages */
#define MAXITEMNAMELEN		40
#define MAXITEMPATHLEN		64+16	/* Path + 8.3 + Drive(colon) */

/* Dialog IDs */
#define BROWSEDLG		2
#define CHOOSERDLG		3
#define ICONDLG 		6
#define ITEMDLG 		7

/* StringTable Defines */
#define IDS_APPTITLE            0x5000
#define IDS_PMCLASS             0x5001
#define IDS_GROUPCLASS          0x5003
#define IDS_ITEMCLASS           0x5004
#define IDS_DATAFILE            0x5005
#define IDS_INIFILE             0x5006
#define IDS_SETTINGS            0x5007
#define IDS_CONFIRMDELTITLE     0x5040      /* Must be > 32 */
#define IDS_CONFIRMDELITEMMSG   0x5041
#define IDS_CONFIRMDELGROUPMSG  0x5042
#define IDS_NOICONSTITLE        0x5050
#define IDS_NOICONSMSG          0x5051
#define IDS_BADPATHTITLE        0x5052
#define IDS_BADPATHMSG          0x5053
#define IDS_NETPATHTITLE        0x5054
#define IDS_REMOVEPATHTITLE     0x5055
#define IDS_PATHWARNING         0x5056
#define IDS_EXECERRTITLE        0x5060
#define IDS_UNKNOWNMSG          0x5061
#define IDS_NOMEMORYMSG         0x5062
#define IDS_FILENOTFOUNDMSG     0x5063
#define IDS_MANYOPENFILESMSG    0x5064
#define IDS_NOASSOCMSG          0x5065
#define IDS_MULTIPLEDSMSG       0x5066
#define IDS_COPYDLGTITLE        0x5070
#define IDS_COPYDLGTITLE1       0x5071
#define IDS_GROUPS              0x5072
#define IDS_NOGRPFILE           0x5073
#define IDS_LOWMEM              0x5074
#define IDS_BADFILE             0x5075
#define IDS_CANTWRITEGRP        0x5076
#define IDS_GROUPFILEERR        0x5077
#define IDS_GRPISRO             0x5078
#define IDS_EXTRACTERROR        0x5079
#define IDS_EEGROUPRO           0x5080
#define IDS_OOMEXITTITLE        0x5110
#define IDS_OOMEXITMSG          0x5111
#define IDS_GROUPRO             0x5112
#define IDS_CANTRENAMETITLE     0x5113
#define IDS_CANTRENAMEMSG       0x5114
#define IDS_TOOMANYITEMS        0x5115
#define IDS_OS2APPMSG           0x5116
#define IDS_NEWWINDOWSMSG       0x5117
#define IDS_PMODEONLYMSG        0x5118
#define IDS_ALREADYLOADED       0x5119
#define IDS_STARTUP             0x5120
#define IDS_PLUS                0x5121
#define IDS_GRPHASCHANGED       0x5122
#define IDS_NONE                0x5123
#define IDS_EXIT                0x5124
#define IDS_DUPHOTKEYTTL        0x5125
#define IDS_DUPHOTKEYMSG        0x5126
#define IDS_BROWSE              0x5127
#define IDS_NEWITEMPROGS        0x5128
#define IDS_PROPERTIESPROGS     0x5129
#define IDS_CHNGICONPROGS       0x5130
#define IDS_TOOMANYGROUPS       0x5131
#define IDS_INIFILEERROR        0x5132
#define IDS_ACCESSDENIED        0x5133
#define IDS_DDEFAIL             0x5134
#define IDS_LOWMEMONINIT        0x5135

/*--------------------------------------------------------------------------*/
/*									    */
/*  Global Externs							    */
/*									    */
/*--------------------------------------------------------------------------*/

extern char         szMessage[];
extern char         szPathField[];
extern char         szDirField[];
